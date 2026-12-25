	title	Font Enumeration
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: enumfont.asm
;
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; Font enumeration routines.
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include	gdidc.inc
	include	gdiobj.inc
	include	gdiinfo.inc
	include	gdixform.inc
	include gdimem.inc

	include	gdilfont.inc
	include	gdipfont.inc
	include	fontdefs.inc
	include	gdifeng.inc
	.list

	externFP LocalAlloc
	externFP GetAppCompatFlags
ifdef DEBUG
	externFP DebugLocalFree 	;Free a local handle
        LocalFree   equ <DebugLocalFree>
else
        ExternFP LocalFree
endif
	externFP GDIFindAtom		; helper.asm
	externFP GDIGetAtomName 	; helper.asm
	externFP farGDILocalAlloc
	externFP XTrans 		; gettexte.asm
	externFP YTrans 		; gettexte.asm
	externFP FontResourceIndex
	externFP GetSubstituteNameAtomFar ; findpfon.asm

sBegin data

	externW 	Res_Table
	externD 	lpPFont_Table
	externW 	Num_Phys_Fonts
	externW 	SystemFontIndex
	externW 	hCurrentDC
	externW 	wRasterizerEnabled
	externW 	hEngineHeap
	externW		MS_Sans_Serif_atom
	externW		SmallSerif_atom	


	GlobalW 	wEnumType, 0

sEnd data


createSeg _FONTINQ,FONTINQ,byte,public,CODE
sBegin	FONTINQ
assumes cs,FONTINQ
assumes ds,data

	externNP	EnumerateEngineFonts	;in fonteng1.asm

;--------------------------Public-Routine-------------------------------;
; EnumerateFont
;
; Entry: 
;		ES:DI --> PFT entry being enumerated
;
; Returns:	
;		AX = return value of callback function
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved: 	ES,SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	EnumerateFont,<NEAR,PUBLIC>,<es,si,di>

	ParmW	hDC
	ParmW	Mapping
	ParmD	lpFaceName
	ParmD	lpfnCallBack
	ParmD	lpClientData

	LocalW	sel_PFT
	LocalV	MrLogFont,%((SIZE LogFont)+LF_FACESIZE)
	LocalV	MrTextMetric,%(size NEWTEXTMETRIC)
cBegin
	mov	sel_PFT,es		; ParmR

	push	ds			; don't lose data segment
	mov	ds,sel_PFT
	assumes	ds,nothing

	mov	si,di			; DS:SI --> PFT entry of font

	lea	di,MrLogFont
	smov	es,ss			; ES:DI --> start of logfont

	mov	ax,[si].PixHeight
	stosw
	.errnz	lfHeight

	mov	ax,[si].AvgWidth
	stosw
	.errnz	lfWidth - lfHeight - 2

	cmp	Mapping,MM_TEXT
	je	fill_rest_of_logical

; transform height and width to logical coords

	sub	di,4			; ES:DI --> start of logfont
	.errnz	lfWidth - lfHeight - 2

	pop	ds			; retore data seg for transform
	assumes	ds,data

	cCall	YTrans,<hDC,es:[di]>
	stosw
	.errnz	lfHeight
	cCall	XTrans,<hDC,es:[di]>
	stosw
	.errnz	lfWidth - lfHeight - 2

	push	ds			; don't lose data segment
	mov	ds,sel_PFT
	assumes	ds,nothing

fill_rest_of_logical:
	xor	ax,ax
	stosw
	.errnz	lfEscapement - lfWidth - 2
	stosw
	.errnz	lfOrientation - lfEscapement - 2

	mov	ax,[si].Weight
	stosw
	.errnz	lfWeight - lfOrientation - 2

	mov	ax,word ptr [si].Italic
	stosw
	.errnz	lfItalic - lfWeight - 2
	.errnz	lfUnderline - lfItalic - 1
	.errnz	Underline - Italic - 1

	mov	al,[si].StrikeOut
	mov	ah,[si].CharSet
	stosw	
	.errnz	lfStrikeOut - lfUnderline - 1
	.errnz	lfCharSet - lfStrikeOut - 1

	mov	al,OUT_STRING_PRECIS	; assume raster font
	mov	cx,[si].pfType
	and	cx,PF_TYPE_MASK		; get the font type
	cmp	cx,PF_VECTOR_TYPE
	jne	logical_outprecis

	mov	al,OUT_STROKE_PRECIS	; looks like vector font

logical_outprecis:
	mov	ah,CLIP_STROKE_PRECIS
	stosw	
	.errnz	lfOutPrecision - lfCharSet - 1
	.errnz	lfClipPrecision - lfOutPrecision - 1

        mov     al,DRAFT_QUALITY
				; assume draft quality and variable pitch

        mov     cl,[si].PitchAndFamily
        mov     ah, cl
        and     ah, 1
        inc     ah
	and	cl,0f0h
	or	ah,cl			; get family of font

        .errnz  FIXED_PITCH-1
        .errnz  VARIABLE_PITCH-2

	stosw	
	.errnz	lfQuality - lfClipPrecision - 1
	.errnz	lfPitchAndFamily - lfQuality - 1


; we still need to copy the face name to the LogFont
	
	push	ds
	push	si

	lds	si,lpFaceName
	assumes	ds,nothing
	mov	cx,LF_FACESIZE - 1

get_facename_loop:
	lodsb
	stosb
	or	al,al
	jz	fill_in_textmetric	; finished full copy, with NULL
	loop	get_facename_loop

	xor	ax,ax
	stosb				; truncate long string with NULL

;
; with the logical font structure all filled in, we need to fill in the
; font's text metric
;

fill_in_textmetric:
	pop	si
	pop	ds			; DS:SI --> PFont entry
	assumes	ds,nothing

	lea	di,MrTextMetric		; ES:DI --> text metric

	mov	ax,MrLogFont[lfHeight]
	stosw				; height.  possible transformed
	.errnz	tmHeight

	mov	ax,[si].Ascent
	stosw
	.errnz	tmAscent - tmHeight - 2

	sub	ax,[si].PixHeight
	neg	ax
	stosw
	.errnz	tmDescent - tmAscent - 2

	mov	ax,[si].InternalLeading
	stosw
	.errnz	tmInternalLeading - tmDescent - 2

	mov	ax,[si].ExternalLeading
	stosw
	.errnz	tmExternalLeading - tmInternalLeading - 2

	mov	ax,MrLogFont[lfWidth]
	stosw				; width.  possible transformed
	.errnz	tmAveCharWidth - tmExternalLeading - 2

	mov	ax,[si].MaxWidth
	stosw
	.errnz	tmMaxCharWidth - tmAveCharWidth - 2

	cmp	Mapping,MM_TEXT
	je	fill_rest_of_text_metric

; transform appropriate fields of the text metric into logical
; coordinates.  Height and AveWidth have already been done.

	pop	ds			; retore data seg for transform
	assumes	ds,data

	lea	di,MrTextMetric.tmAscent	; ES:DI --> tmAscent

	mov	cx,4	  		; 4 words worth of Y stuff

tm_transform_y_stuff_loop:
	cCall	YTrans,<hDC,es:[di]>	; transform in Y
	stosw				; save logical value
	loop	tm_transform_y_stuff_loop

	.errnz	tmDescent - tmAscent -2 
	.errnz	tmInternalLeading - tmDescent - 2 
	.errnz	tmExternalLeading - tmInternalLeading - 2 

	inc	di
	inc	di
	.errnz	tmAveCharWidth - tmExternalLeading - 2 

	cCall	XTrans,<hDC,es:[di]>	; transform in X
	stosw				; save logical value
	.errnz	tmMaxCharWidth - tmAveCharWidth - 2 

	push	ds			; don't lose data segment
	mov	ds,sel_PFT
	assumes	ds,nothing

fill_rest_of_text_metric:
	mov	ax,[si].Weight
	stosw
	.errnz	tmWeight - tmMaxCharWidth - 2

	mov	ax,word ptr [si].Italic
	stosw
	.errnz	tmItalic - tmWeight - 2
	.errnz	tmUnderlined - tmItalic - 1
	.errnz	Underline - Italic - 1

	mov	al,[si].StrikeOut
	stosb
	.errnz	tmStruckOut - tmUnderlined - 1

	mov	ax,word ptr [si].FirstChar
	stosw					; AL = first char, AH = last
	.errnz	tmFirstChar - tmStruckOut - 1
	.errnz	tmLastChar - tmFirstChar - 1
	.errnz	LastChar - FirstChar - 1

	mov	ah,al
	add	al,[si].DefaultChar
	add	ah,[si].BreakChar
	stosw					; AL = default, AH = break
	.errnz	tmDefaultChar - tmLastChar - 1
	.errnz	tmBreakChar - tmDefaultChar - 1 

	mov	al,[si].PitchandFamily
	and	al,0F1h

	cmp	[si].DN_Index,0
	jz	tm_not_device_font	; device bit is not set

        or      al,PF_DEVICE_REALIZED   ; set the device bit

tm_not_device_font:	
	mov	cx,[si].pfType
	and	cl,PF_TYPE_MASK
	shl	cl,PANDFTYPESHIFT	; align bits for flag setting

	or	al,cl			; set the type bits

	mov	ah,[si].CharSet
	stosw
	.errnz	tmPitchAndFamily - tmBreakChar - 1
	.errnz	tmCharSet - tmPitchAndFamily - 1

	xor	ax,ax
	stosw				; no overhang for base fonts
	.errnz	tmOverhang - tmCharSet - 1

	mov	ax,[si].VertRes
	stosw
	.errnz	tmDigitizedAspectX - tmOverhang - 2

	mov	ax,[si].HorizRes
	stosw
	.errnz	tmDigitizedAspectY - tmDigitizedAspectX - 2
	sub	ax, ax
	mov	cx, 5
rep	stosw				;set flags to zero
	.errnz	ntmFlags-tmDigitizedAspectY-2
	.errnz	ntmSizeEM-ntmFlags-4
	.errnz	ntmCellHeight-ntmSizeEM-2
	.errnz	ntmAvgWidth-ntmCellHeight-2

; get font type

	sub	di, di
	cmp	[si].DN_Index,cx
	jz	fonttype_not_device	; not a device font

	or	di,DEVICE_FONTTYPE	; a device font

fonttype_not_device:
	mov	ax,[si].pfType
	and	ax,PF_TYPE_MASK		; get out font type bits
	cmp	ax,PF_RASTER_TYPE	; is it a vector font
	jne	fonttype_set		; not a raster font

	or	di,RASTER_FONTTYPE	; raster font
	
;
; now actually call back the supplied user routine.  it gets passed all
; of the information that we just collected.
;

fonttype_set:
	pop	ds			; restore data segment
	assumes ds,data

	lea	ax,MrLogFont
	push	ss
	push	ax
	lea	ax,MrTextMetric
	push	ss
	push	ax

	push	di			; font type
	
	push	lpClientData.sel
	push	lpClientData.off
	
	cCall	lpfnCallBack
cEnd


;--------------------------Public-Routine-------------------------------;
; EnumFonts
;		This baby is exported!
; Entry: 
;
; Returns:	
;		AX = last value returned by callback function
;
; Error Returns:
;		AX = 0
;
; Registers Destroyed:
;
; Registers Preserved: 
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

;!!!! WARNING !!!! WARNING !!!!
;!!!! the prologs below are not combined in an interesting way because
;!!!! changing the prolog will break ATM for 3.1.
;!!!! WARNING !!!! WARNING !!!!

cProc	IEnumFonts,<FAR,PUBLIC,LOADDS>
	ParmW	hDC
	ParmD	lpFaceName
	ParmD	lpfnCallBack
	ParmD	lpClientData
cBegin
	cCall	EnumFontsInternal,<hDC,lpFaceName,lpfnCallBack,lpClientData,0>
cEnd

cProc	IEnumFontFamilies,<FAR,PUBLIC,LOADDS>

	parmW	hDC
	parmD	lpFaceName
	parmD	lpfnCallBack
	parmD	lpClientData
cBegin
	cCall	EnumFontsInternal,<hDC,lpFaceName,lpfnCallBack,lpClientData,1>
cEnd

cProc	EnumFontsInternal,<NEAR,PUBLIC>,<si,di>

	parmW	hDC
	parmD	lpFaceName
	parmD	lpfnCallBack
	parmD	lpClientData
	parmW	nEnumTypeFlag		;how to enumerate families

	localW	LatestReturnValue
	localW	DevTextCaps
	localW	DevNameAtom

	localW	iFont
	localW	NumFaceAtoms
	localW	<FaceAtom, SubstFaceAtom>
	localW	hFaceArray
	localW	sel_FaceArray
	localD	lpLocFaceName

	localV	DevStuff,%(SIZE DeviceData)
	localV	szFace,LF_FACESIZE	; name buffer for faces enumeration

cBegin
        Valid?  hDC,EF_early_exit,OBJ_DC,OBJ_METADC
	VNotifyPtr? bx,hDC

	mov	LatestReturnValue, 1	; start with no return value

; first, deal with the device's fonts...
;
	lea	di,DevStuff
	smov	es,ss			; ES:DI --> our data for device enum

	mov	ax,hDC
	mov	[hCurrentDC], ax	;device may call back GDI--need a DC
	stosw
	.errnz	ddhDC
;	mov	bx,ax

	push	ds

	lea	si,lpClientData
	smov	ds,ss
	assumes	ds,nothing

; copy the app's call back function and client data to our client data for
; the device enumeration

	movsw
	movsw				
	movsw
	movsw				

	pop	ds
	assumes	ds,data

	.errnz	ddlpClientData - ddhDC - 2
	.errnz	ddlpfnCallback - ddlpClientData - 4

	xor	ax, ax
	stosw				; not called back yet
	.errnz	ddCalledBack - ddlpfnCallBack - 4

	mov	si,bx
	mov	ax,[si].MapMode
	stosw
	.errnz	ddMapMode - ddCalledBack - 2

	mov	ax,lpFaceName.sel	; 0 --> no facename, else yes face
	stosw
	.errnz	ddFaceName - ddMapMode - 2

	cCall	GetAppCompatFlags,<0>
	stosw
	.errnz	ddAppHacks - ddFaceName - 2

	mov	ax, nEnumTypeFlag	;copy type of enumeration into global
	mov	[wEnumType], ax 	; variable for DDI support

; call the device for its font enumeration

	push	[si].lpPDevice.hi
	push	[si].lpPDevice.lo

	push	lpFacename.sel
	push	lpFacename.off

	push	cs
	push	FONTINQoffset EnumCallBack ; our call back routine

	lea	di,DevStuff
	push	ss
	push	di

	mov	bx,[si].pLDevice
	cCall	[bx].OEMEnumDFonts

	or	ax,ax
	jnz	end_device_enumeration

EF_early_exit:
	jmp	EF_exit			; return with error

end_device_enumeration:

	cmp	DevStuff.ddCalledBack,0 ; were we ever called back?
	jz	enumerate_disk_fonts	; no.  no new return

	mov	LatestReturnValue,ax	; save device's return

enumerate_disk_fonts:

; time for enumeration of the fonts that we are maintaining...
; when the code says 'disk fonts,' it is really only talking about
; fonts that have been AddFontResource'd into the system.
;
; this is exciting, isn't it?

	mov	ax,lpFaceName.off	;make copy of face name passed by
	mov	lpLocFaceName.off, ax	;caller
	mov	dx, lpFaceName.sel
	mov	lpLocFaceName.sel, dx
	or	ax, dx			; is there a facename given?
	jz	no_facename_given

ifdef DBCS_VERT

; if top of font facename is Vertical Symbol,
; searching facename is from 2nd character.

	push	es
	push	di
	les	di,lpFaceName
	cmp	byte ptr es:[di],VERT_SYMBOL	; VERTICAL font ?
	jne	not_vertical_font
	inc	di
not_vertical_font:
	farptr	lpTmpFaceName,es,di
	cCall	GDIFindAtom,<lpTmpFaceName>	; get atom for name
	pop	di
	pop	es
else
	cCall	GDIFindAtom,<lpFaceName>   ; get atom for name
endif ; DBCS_VERT

	or	ax,ax
	jnz	get_subst_face_atom

; if the atom is not found, that means we don't have ANY fonts
; that will match it, since all fonts are added to the atom list
; at load time.

jmpEF_normal_exit:
	jmp	EF_normal_exit

; this means we have to enumerate all the faces.  we need to make
; an array for remembering which faces we enumerated.  use maximum
; possible size, which is Num_Phys_Fonts
;
; since there is no facename, if USE_TT_ONLY is set, or if the device is
; TT font capable but not raster font capable, we do not want
; to enumerate any of the raster fonts.  so we are done.

no_facename_given:
	mov	si,hDC
	LMHtoP	si			;DS:SI-->DC

	test	wRasterizerEnabled,USE_TT_ONLY
	jnz	jmpEF_normal_exit

	mov	bx, [si].pPDeviceBlock
	test	[bx].PhysGDIINFO.dpCaps1, TC_TT_ABLE
	jz	enum_disk_fonts
	test	[bx].PhysGDIINFO.dpText, TC_RA_ABLE
	jz	jmpEF_normal_exit
enum_disk_fonts:
	mov	ax,Num_Phys_Fonts
	shl	ax,1			; number of bytes

	cCall	LocalAlloc,<LMEM_MOVEABLE,ax>
	or	ax,ax			; successful alloc?
	jz	jmpEF_normal_exit

	mov	hFaceArray,ax
	xor	ax,ax
	mov	NumFaceAtoms,ax		; no names yet

; set up things so that lpFaceName points to our buffer on the stack

	lea	cx,szFace
	mov	lpFaceName.off,cx
	mov	lpFaceName.sel,ss
	jmps	set_new_face_atom
get_subst_face_atom:
	cCall	GetSubstituteNameAtomFar, <ax>
	mov	SubstFaceAtom, cx
set_new_face_atom:
	mov	FaceAtom,ax		; 0 if name enum, else actual atom

	mov	bx,[si].pPDeviceBlock
	mov	ax,[bx].PhysGDIINFO.dpText
	mov	DevTextCaps,ax		; get text caps

	mov	ax,[bx].PDevAtom
	or	ax,ax			; atom in physical device block?
	jnz	set_device_atom

	mov	bx,[si].pLDevice	; no.  get it from logical device
	mov	ax,[bx].LDevAtom

set_device_atom:
	mov	DevNameAtom,ax

;
; time for the actual enumeration.  we walk through the PFont table.
; if the given font matches our enumeration needs, the client app is 
; called appropriately.
;

	les	di,lpPFont_Table	; ES:DI --> current PFont

	mov	iFont,di		; start with 0

PFont_enumeration_loop:
	mov	ax,iFont
	cmp	ax,Num_Phys_Fonts	; are we done with all the fonts?
	jb	is_it_enumerable
	jmp	EF_cleanup_exit

; don't enumerate synthesized fonts

is_it_enumerable:
	mov	ax,es:[di].ResHandle	
	or	ax,ax			; is it a synthesized font?
	jz	jmptry_next_PFont	; yes.  we don't enumerate them

; check if this font is from a resource which has an add count > 0
;!!!!!! is this really needed?  if not, can shrink above

	cCall	FontResourceIndex,<ax>
	mov	bx,Res_Table
	LMHtoP	bx
	
	mov	cx,SIZE FontRes
	mul	cx
	add	bx,ax			; BX --> font's resource

	cmp	[bx].rtAdd_Count,0
	jbe	jmptry_next_PFont
	
; if device-specific font, is it the right device?
; if it is proper font-device match, we don't even check type or aspect
; ratio, we just assume they are right.

	mov	ax,es:[di].DN_Index
	or	ax,ax			; is it device-specific
	jz	check_device_font_caps	; no.  go on

	cmp	ax,DevNameAtom		; yes.  does it match this device?
	je	accept_current_PFont	; proper device-specific font
jmptry_next_PFont:
	jmp	try_next_PFont		; not right device. don't enumerate

; is device capable of doing this type of font?

check_device_font_caps:
	mov	ax,es:[di].pfType
	and	ax,PF_TYPE_MASK

	cmp	ax,PF_VECTOR_TYPE
	je	accept_current_PFont	; take all vector fonts

not_vector_type_font:
	cmp	ax,PF_RASTER_TYPE
	jne	jmptry_next_PFont	; "OTHER" font type.

; if the enumeration is with a NULL face name, we will not enumerate rater
; fonts that have the same face name as the face or family name of a Truetype
; font (and truetype is enabled). 
;
; We will also ignore duplicate raster fonts when enumerating for a requested
; face name (non null enumeration) if the app hack bit APP_HACK_IGNORE_DUPE_RASTER 
; is set. (WordPerfect and VisualBasic currently need the app hack).
;
; -amitc- 01/15/92

	cmp	FaceAtom,0		; enumerating specific face ?
	jz	EFF_IgnoreDupes		; no, we will ignore raster dupes.
	test	DevStuff.ddAppHacks,APP_HACK_IGNORE_DUPE_RASTER
	jz	@f			; above app hack bit is not set.

EFF_IgnoreDupes:
	mov	ax,es:[di].FN_Index	; get the face name atom
	call	IsThereADupeTTFont	; search list of TT fonts for name match
	jnz	jmptry_next_PFont	; there is a dupe, ignore this one.
@@:

; for raster fonts, we need to make sure the device can do raster fonts,
; and if aspect ratio filtering is to be done, we need to make sure the
; aspect ratio is proper.

	test	DevTextCaps,TC_RA_ABLE
	jz	jmptry_next_PFont	; not raster capable
	
	mov	cx,[si].FontAspectX
	jcxz 	accept_current_PFont	; no aspect ratio mapping
	
	mov	ax,[si].FontAspectY
	or	ax,ax
	jz 	accept_current_PFont	; no aspect ratio mapping

; system font never gets filtered out

	mov	dx,iFont
	cmp	dx,SystemFontIndex	; is this the system font?
	je	accept_current_PFont	; yes.  enumerate it

	cmp	cx,es:[di].HorizRes
	jne	jmptry_next_PFont	; improper ratio

	cmp	ax,es:[di].VertRes
	jne	jmptry_next_PFont	; improper ratio

; 
; we have found a font that we think should be enumerated.  but we
; still need to check on the face name.  if no face name was passed in,
; we need to send only one font of each available face, so we need to
; track that.  if a face name WAS passed in, we only enumerate this
; font if it is of the proper face.
;

accept_current_PFont:
	mov	ax,FaceAtom
	or	ax,ax
	jnz	single_face_enumeration

	mov	bx,hFaceArray
	LMHtoP	bx			; DS:BX --> array of face atoms

	mov	ax,es:[di].FN_Index	; atom of this font's face name

	mov	cx,NumFaceAtoms
	jcxz	do_this_face		; no faces enumerated yet.

multi_face_check_loop:
	cmp	ax,[bx]			; face already enumerated?
	je	duplicate_face_name

	inc	bx			
	inc	bx			; DS:BX --> name face atom
	loop	multi_face_check_loop

do_this_face:
	inc	NumFaceAtoms		; one more added
	mov	[bx],ax			; add newest member

; get the face name to our buffer on the stack

	mov	cx,LF_FACESIZE - 1
	push	es
	cCall	GDIGetAtomName,<ax, lpFaceName, cx>
	pop	es

; APP_HACK_ENUM_HELV_N_TMS_RMN
; This puppy sits here, in the pfont enumeration loop, in the "enumerate
; multiple face names" section, and waits for a font to get accepted while
; the AppHack bit says go.  It calls EnumHelvNTms to make a Helv or a Tms Rmn
; call to the app.  It then checks if this call was made (cx==0), and if so,
; deals with the app's return value (ax).  Finally, this font is passed on
; to prepare_for_callback as if nothing ever happened.  So, when "MS Serif"
; comes along, "Tms Rmn" is enumerated with it's font structure, and then
; "MS Serif" is enumerated with the same structure.     20 Jan 91   [rayen]

	push	di
	lea	di, DevStuff		;App Hack flags located in here
	test	ss:[di].ddAppHacks, APP_HACK_ENUM_HELV_N_TMS_RMN
	pop	di
	jz	AppHackNotNeeded
	call	EnumHelvNTms		;Stack Frame Dependent!!!
	or	cx, cx			;was font enumerated?
	jnz	AppHackNotNeeded	;No. didn't go through
	or	ax,ax			;client wants to continue?
	jz	EF_cleanup_exit		;no. call it quits
AppHackNotNeeded:
	jmps	prepare_for_callback

duplicate_face_name:
ifdef DBCS_VERT
jmptry_next_PFont2:
	jmp	try_next_PFont
else
	jmps	try_next_PFont
endif

single_face_enumeration:
	cmp	ax,es:[di].FN_Index	; is it the right face name?
	je	prepare_for_callback	; yes. enumerate it
	mov	ax, SubstFaceAtom	; check if there is substitute
	cmp	ax,es:[di].FN_Index	; is it the right face name?
ifdef DBCS_VERT
	jne	jmptry_next_PFont2	; no.  don't enumerate
else
	jne	try_next_PFont		; no.  don't enumerate
endif

;
; the font is ready to be enumerated.  'EnumerateFont' does all of the
; structure filling and actual callback.
;

prepare_for_callback:

	Arg	<hDC, [si].MapMode, lpFaceName, lpfnCallBack, lpClientData>
	cCall	EnumerateFont
	mov	LatestReturnValue,ax	; remember last return value
	or	ax,ax			; client wants to continue?
	jz	EF_cleanup_exit		; no. call it quits

ifdef DBCS_VERT
		;; we must enumerate '@'+facename
	cmp	FaceAtom,0		; is FaceName given ?
	jnz	try_next_PFont		; Yes,then continue
ifdef JAPAN
	cmp	es:[di].CharSet,SHIFTJIS_CHARSET
	jne	try_next_PFont
endif
	push	es
	push	di
	les	di,lpFaceName
	cmp	byte ptr es:[di],VERT_SYMBOL
	pop	di
	pop	es
	je	try_next_PFont

	push	cx
	irp	reg,<si,di,es,ds>
		push	reg
	endm
	push	ss
	pop	es
	lea	di,szFace
	mov	si,lpFaceName.off
	mov	ax,lpFaceName.sel
	mov	ds,ax

	sub	cx,cx
FindFaceNameEndLoop:
	lodsb
	inc	di
	inc	cx
	test	al,al
	jnz	FindFaceNameEndLoop
	dec	si

	; if length of facename is too long, vertical font is not reported
	cmp	cx,LF_FACESIZE-1
	jb	@F
	
	irp	reg,<ds,es,di,si>
		pop	reg
	endm
	pop	cx
	jmp	short try_next_PFont
@@:
	std
	rep	movsb
	mov	al,VERT_SYMBOL
	stosb
	cld

	irp	reg,<ds,es,di,si>
		pop	reg
	endm

	lea	cx,szFace
	farptr	lpTmpFaceName,ss,cx
	Arg	<hDC, [si].MapMode, lpTmpFaceName, lpfnCallBack, lpClientData>
	cCall	EnumerateFont
	pop	cx
	or	ax,ax			; client wants to continue?
	jz	EF_cleanup_exit		; no. call it quits

	mov	LatestReturnValue,ax	; remember last return value
endif ; DBCS_VERT

try_next_PFont:
	add	di,SIZE PFont		; ES:DI --> next font in table
	inc	iFont			; one more font done
	jmp	PFont_enumeration_loop

EF_cleanup_exit:
	cmp	FaceAtom,0		; was it a multi-face enumeration
	jne	EF_normal_exit

	cCall	LocalFree,<hFaceArray>

EF_normal_exit:

;done with raster/vecor font enumeration
; At last enumerate all scalable fonts:

	mov	cx, LatestReturnValue	;did caller ask to quit enumerating?
	jcxz	EFSetRetVal		;yes.  Stop enum
	mov	DevStuff.ddCalledBack,0 ;reset called-back flag

	push	si			;SI->pDC

	push	lpLocFaceName.sel	;un-munged face name, if any
	push	lpLocFaceName.off

	push	cs			;ptr to callback function
	push	FONTINQoffset EnumCallBack

	lea	di,DevStuff
	push	ss			;device data structure
	push	di

	push	0			;pass device font type flag (this is
	push	nEnumTypeFlag		; not a device font, so this is 0)
	cCall	EnumerateEngineFonts

	or	ax,ax
	jz	EF_exit
	cmp	DevStuff.ddCalledBack,0 ;did we enumerate ANY scalable font?
	jnz	EF_exit 		;yes.  return what we got back
EFSetRetVal:
	mov	ax,LatestReturnValue	;no scalable fonts--return prev ret val
EF_exit:
	mov	[hCurrentDC],0		;LINS
cEnd	 

;----------------------------------------------------------------------------
; EnumHelvNTms
;
; This function HAS THE SAME STACK FRAME as the caller!  It enumerates 
; "MS Serif" as "Tms Rmn" and "MS Sans Serif" as "Helv."
;
; Returns:  cx == 0  font was enumerated, ax is the callback return
;	    cx != 0  font not enuemrated
;
;----------------------------------------------------------------------------

szTms_Rmn	db	"Tms Rmn",0
szHelv		db	"Helv",0

EnumHelvNTms	proc	near	

	mov	ax, SmallSerif_atom	;same as MS_Serif_atom
	mov	cx, FONTINQoffset szTms_Rmn
	farptr	lpYuck,cs,cx
	cmp	ax, es:[di].FN_Index	;is this MS Serif?
	jz	AppHackGo
	mov	ax, MS_Sans_Serif_atom
	mov	cx,FONTINQoffset szHelv
	cmp	ax, es:[di].FN_Index	;is this MS_Sans_Serif?
	jnz	AppHackDone
AppHackGo:
	Arg	<hDC, [si].MapMode, lpYuck, lpfnCallBack, lpClientData>
	cCall	EnumerateFont
	mov	LatestReturnValue,ax	; remember last return value
	xor	cx, cx
AppHackDone:
	ret

EnumHelvNTms	endp

;----------------------------------------------------------------------------;
; IsThereADupeTTFont:							     ;
;								             ;
; This routine tries to determine whether there is a TT font with the same   ;
; face or family name matching the name of a raster font. If there is one    ;
; we do not want to enumerate the raster font.			             ;
;									     ;
; Input: 	AX - FN_Index of of pFont (Face Name Atom)		     ;
;		DS - GDI's data segment.			             ;
;								             ;
; Return:	NZ (zero reset) if AX matches any face or family name in TT  ;
;               font table.						     ;
;									     ;
; State:        All registers but for flags will stay the same.		     ;
;									     ;
; History:								     ;
;		[amitc]	 Created. 01/15/92.				     ;
;----------------------------------------------------------------------------;

public IsThereADupeTTFont
IsThereADupeTTFont proc near

; If Truetype is disabled, we will not look for a match.

	test	[wRasterizerEnabled], 1	;is Truetype enabled ?
	.errnz	RASTERIZER_ENABLED-1
        jz      ITADTT_Ret		;no. return no match.

	push	ds			;save registers that will get trashed
	push	si
	push	cx

	mov	ds, [hEngineHeap]
	xor	si,si			;ds:si -> engine font data base
	assumes	ds,nothing

	mov	cx,[si].efhNumEntries	;load number of fonts in table
	jcxz	ITADTT_Done		;no fonts in table. Zero bit set.

; search the table  looking for matches.

	add	si, size EFontFEHeader	;ds:si ->1st entry in FE data base

ITADTT_Loop:

	inc	cx			;assume entry is invalid
	cmp	[si].efbSizeEM, 0	;is this a valid entry?
	jz	ITADTT_Continue		;no, skip it.
	dec	cx			;this is a valid entry. 

; see if either the face name or the family name match.

	cmp	ax,[si].efbFamilyAtom
	jz	ITADTT_SetFlag		;found a matching family name
	cmp	ax,[si].efbFaceAtom
	jz	ITADTT_SetFlag		;found a matching face atom

ITADTT_Continue:
	
	add	si, size EFontBasicData ;get next font
	loop	ITADTT_Loop		;keep looking

ITADTT_SetFlag:

	or	cx,cx			;ZR set if no match, NZ if match found

ITADTT_Done:

	pop	cx			;restore registers
	pop	si
	pop	ds
	assumes	ds,Data

ITADTT_Ret:

	ret

IsThereADupeTTFont endp

;--------------------------Public-Routine-------------------------------;
; EnumCallBack
;
; Entry: 
;
; Returns:	
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved: 	SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	EnumCallBack,<FAR,PUBLIC,LOADDS>,<si,di>

	parmD	lpLFont
	parmD	lpMetrics
	parmW	FontType
	parmD	lpDeviceData

	localV	pNtm, %(size NEWTEXTMETRIC)
cBegin
	assumes ds, Data

; horrible sleaze.  we know that this structure is sitting on the
; stack because we put it there in EnumFonts.  so we will use
; an SS override, and spare overuse of ES.

	mov	di,lpDeviceData.off	; SS:DI --> our DeviceData block

; need to do checking for USE_TT_ONLY and enumerate only engine fonts
; if the bit is set.  but, if the enumeration is being done on a specific
; face name, let it go on.

	cmp	ss:[di].ddFaceName,0	; doing a facename enumeration?
	jnz	enum_this	    	;   yes.  we want to enumerate

	test	wRasterizerEnabled,USE_TT_ONLY
	jz	enum_this		; non-restricted enumeration
	test	FontType,ENGINE_FONTTYPE ; engine font?
	jnz	enum_this		;   yes.  enumerate
	mov	ax,1			;   no. skip this font
	jmp	ECB_exit		;     and return "continue"

enum_this:

; transform all units to logical units, if not MM_TEXT mapping mode

	cmp	ss:[di].ddMapMode,MM_TEXT
	je	real_device_callback

	mov	si,ss:[di].ddhDC	; SI = hDC of device

	push	di
	
; height and widht of logical font

	les	di,lpLFont

	cCall	YTrans,<si, es:[di]>
	stosw
	.errnz	lfHeight

	cCall	XTrans,<si, es:[di]>
	stosw
	.errnz	lfWidth - lfHeight - 2

; various stuff in metrics

	les	di,lpMetrics

	mov	cx,5	  		; 5 words worth of Y stuff

transform_y_stuff_loop:
	cCall	YTrans,<si,es:[di]>	; transform in Y
	stosw				; save logical value
	loop	transform_y_stuff_loop

	.errnz	tmHeight
	.errnz	tmAscent - tmHeight -2 
	.errnz	tmDescent - tmAscent -2 
	.errnz	tmInternalLeading - tmDescent - 2 
	.errnz	tmExternalLeading - tmInternalLeading - 2 


	mov	cl,2	  		; 2 words worth of X stuff

transform_x_stuff_loop:
	cCall	XTrans,<si,es:[di]>	; transform in X
	stosw				; save logical value
	loop	transform_x_stuff_loop

	.errnz	tmAveCharWidth - tmExternalLeading - 2 
	.errnz	tmMaxCharWidth - tmAveCharWidth - 2 

	cCall	XTrans,<si,es:[di][tmOverhang-tmWeight]>
	mov	es:[di][tmOverhang - tmWeight],ax	; logical tmOverhang
	.errnz	tmWeight - tmMaxCharWidth - 2
	.erre	tmOverhang GT tmWeight

	pop	di			; SS:DI --> device data

; next thing to do is to actually call the client's call back routine
; with all of the information that we have gathered about this font.

real_device_callback:
	les	si,lpMetrics		;ES:SI-->engine/device font metrics
	mov	ss:[di].ddCalledBack,1	; device enumeration has been done
	mov	ax, FontType
	test	ax, ENGINE_FONTTYPE	;if engine font, leave it alone!!!
	jnz	callback_now
	or	FontType,DEVICE_FONTTYPE	; it's a device font

ifdef DBCS_WIFE     ;force WIFE font is not device font.  AkiraK
	test	FontType,EXTERNAL_FONTTYPE
	jz	really_device_font
	and	FontType,not DEVICE_FONTTYPE	; it's not a device font
really_device_font:
endif

; the device does not fully fill in things like we like.  so we need
; to provide the app with a bit more information.

	mov	al,es:[si].tmPitchandFamily
	and	al,FF_MASK or PF_VARIABLE_PITCH
ifdef DBCS_WIFE       ;force WIFE font is not device font
	test	FontType,EXTERNAL_FONTTYPE
	jnz	common_way2
endif
        or      al,PF_DEVICE_REALIZED   ; set the device bit

common_way2:
	xor	cx,cx
	test	FontType,RASTER_FONTTYPE
	jnz	set_pitch_and_family	; raster font

	inc	cx			; vector font
	.errnz	PF_RASTER_TYPE
	.errnz	PF_VECTOR_TYPE - 1

set_pitch_and_family:
	shl	cx,PANDFTYPESHIFT	; align bits for flag setting

	or	al,cl			; set the type bits
	mov	es:[si].tmPitchandFamily,al
callback_now:
	push	lpLFont.sel		;pass log font to callback
	push	lpLFont.off
	test	FontType, ENGINE_FONTTYPE
	jz	ECBPadTM
	test	ss:[di].ddAppHacks,APP_HACK_CALL_TT_DEVICE
	jz	@F
	or	FontType, DEVICE_FONTTYPE
@@:	test	ss:[di].ddAppHacks, APP_HACK_ENUM_TT_NOT_DEVICE
	jz	DoneAppHacks
	mov	si, ss:[di].ddhDC
	LMHtoP	si			;SI-->DC
	mov	si, [si].pPDeviceBlock	;DS:SI-->device's GDIINFO block
	test	[si].dpText, TC_SA_CONTIN	;can device scale fonts?
	jnz	DoneAppHacks		;yes, so no problem.
	and	FontType, NOT DEVICE_FONTTYPE
DoneAppHacks:
	push	lpMetrics.sel
	push	lpMetrics.off
	jmps	ECBCallBack

ECBPadTM:
	lds	si, lpMetrics
	lea	di, pNtm
	smov	es, ss			;ES:DI-->where to put NEWTEXTMETRIC
	push	ss
	push	di			;pass NEWTEXTMETRIC to callback
	mov	cx, (size TEXTMETRIC) shr 1
rep	movsw				;copy text metrics from device
if (size TEXTMETRIC) and 1
	movsb
endif
	sub	ax, ax			;pad with zeros to be same size as
	mov	cx, 5			; NEWTEXTMETRIC
rep	stosw				;set flags to zero
	.errnz	ntmFlags-tmDigitizedAspectY-2
	.errnz	ntmSizeEM-ntmFlags-4
	.errnz	ntmCellHeight-ntmSizeEM-2
	.errnz	ntmAvgWidth-ntmCellHeight-2
ECBCallBack:
	mov	di,lpDeviceData.off	; SS:DI --> our DeviceData block

	mov	ax,ss			; Zap segment registers so callee
	mov	es,ax			; can't diddle GDI's DS
	mov	ds,ax

assumes ds,NOTHING

	Arg	<FontType,ss:[di].ddlpClientData.hi, ss:[di].ddlpClientData.lo>
	cCall	ss:[di].ddlpfnCallBack	; call client
ECB_exit:
cEnd
assumes ds,DATA


sEnd	FONTINQ
end
