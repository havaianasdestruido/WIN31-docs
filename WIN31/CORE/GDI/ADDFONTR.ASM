	title	Add Font Resource
	%out	Add Font Resource
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: addfontr.asm
;
; Routines for adding font resources
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;-----------------------------------------------------------------------;

	.286p
	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include fontdefs.inc
	include gdipfont.inc
	include gdilfont.inc
	include gdimem.inc
	include gdifeng.inc
	.list

	ExternFP	LoadLibrary
	ExternFP	GetModuleHandle
	ExternFP	FindResource
	ExternFP	LoadResource
	ExternFP	FreeResource
	ExternFP	FreeLibrary
	externFP	SetErrorMode
	ExternFP	GlobalLock
	ExternFP	GlobalUnlock
	ExternFP	GlobalReAlloc
	ExternFP	LocalLock
	ExternFP	LocalUnlock
	ExternFP	LocalReAlloc

	ExternFP	GDIAddAtom
	externFP	GDIFindAtom

	ExternNP	AddEngineFont	;in FONTENG1.ASM

SEM_NOOPENFILEERRORBOX	equ 8000h

sBegin data
	externW 	hEngineHeap
	ExternW		Res_Table
	ExternW 	PFont_Table
	ExternD 	lpPFont_Table

	ExternW		Size_Res_Tab
	ExternW		Size_PFont_Tab

	ExternW		Num_Resources
	ExternW		Num_Phys_Fonts

	ExternW 	DeviceFontVersion

	ExternW 	Symbol_atom
	ExternW 	ZapfDingbats_atom
sEnd data

createSeg _INIT,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

szfontdir	db	"fontdir",0	; string for FindResource

cProc	GetTTFontIndexFar, <FAR, PUBLIC>
cBegin	nogen
	cCall	GetTTFontIndex
	retf
cEnd	nogen

cProc	GetTTFontIndex, <NEAR, PUBLIC>
cBegin					;DS:DI-->res_table
	assumes ds, Data		;ES:SI-->rhf
	sub	ax, ax			;in case we fail
	mov	dx, es:[si].rfhHeader.fhType
	and	dl, PF_TYPE_MASK
	cmp	dl, PF_ENGINE_TYPE	;is it an engine font?
	jnz	GTIExit

	push	di
	mov	di, es:[si].rfhHeader.fhFace.lo
	sub	ax, ax
	mov	cx, LF_FACESIZE
repne	scasb				;leaves ES:DI-->face name of font
	push	es
	cCall	GDIFindAtom, <es, di>
	pop	es
	pop	di
	or	ax, ax
	jz	GTIExit 		;no atom found-->font not yet added

	push	es			;save selector to resource
	mov	cx, hEngineHeap 	;handle may be zero
	jcxz	GTINoEntries
	mov	es, cx
	mov	cx, es:[efhNumEntries]
	jcxz	GTINoEntries

	mov	cx, es:[efhMaxEntries]
	mov	bx, size EFontFEHeader
GTIScanLoop:
	cmp	es:[bx].efbFaceAtom, ax ;AX has face name atom!=0
	je	GTIHaveThisFont
	add	bx, size EFontBasicData
	loop	GTIScanLoop
	jmps	GTINoEntries

GTIFoundIndex:
	mov	ax, 1			;show success
	mov	dx, Num_Resources
	sub	dx, cx
	jmps	GTIRestoreES

GTIHaveThisFont:
	mov	bx, di
	mov	ax, es:[efhMaxEntries]
	sub	ax, cx			;AX: TT font index
	mov	cx, Num_Resources	;must be non-zero
	jcxz	GTINoEntries
GTIScanIndexLoop:
	test	[bx].rtFlags, RT_ENGINE
	jz	GTINextIndex
	cmp	[bx].rtFirst, ax
	je	GTIFoundIndex
GTINextIndex:
	add	bx, SIZE FontRes
	loop	GTIScanIndexLoop

GTINoEntries:
	sub	ax, ax
GTIRestoreES:
	pop	es
GTIExit:
cEnd

cProc	LoadFontLibFar, <FAR, PUBLIC>
	parmD	lpRetAdx
	parmD	lpResName
cBegin	nogen
	pop	ax			;AX: return address offset
	pop	dx			;DX: return address selector
	mov	bx, sp
	mov	ss:[bx][4], ax
	mov	ss:[bx][6], dx
	cCall	LoadFontLib
	retf
cEnd	nogen

cProc	LoadFontLib, <NEAR, PUBLIC>
	parmD	lpResourceName
cBegin
	cCall	SetErrorMode, <SEM_NOOPENFILEERRORBOX>
	push	ax			;AX: previous error mode
	cCall	LoadLibrary,<lpResourceName>	; get the resource
	mov	si, ax			;save handle in SI for now
	cCall	SetErrorMode		;arg on stack; restore current mode
	cmp	si, 32
	jbe	library_not_loaded

; we need to do a GetModuleHandle call and work with the module handle. 
; This is because RemoveFontResource will search the table based on a 
; module handle and the handle returned from LoadLibrary will not be the
; same as the handle returned from GetModuleHandle if the module has a 
; a data segment (not very likely for font resources)
;
; -amitc- 11/05/91.
; a font should NEVER have code or data, if it does then it is an error
;
; -davidw- 10 nov 91

	xor	bx,bx
	farptr	lpModule,bx,si
	cCall	GetModuleHandle,<lpModule>
	cmp	si, ax			;resets CY if equal
	jz	LFExit

	cCall	FreeLibrary, <si>
library_not_loaded:
	stc
LFExit:
cEnd

cProc	LoadFontDirFar, <FAR, PUBLIC>
cBegin	nogen
	cCall	LoadFontDir
	retf
cEnd	nogen

cProc	LoadFontDir, <NEAR, PUBLIC>
cBegin
	push	si
	push	cs
	push	nresOFFSET szfontdir
	push	hi_RT_FONTDIR
	push	low_RT_FONTDIR
	cCall	FindResource
	cCall	LoadResource, <si, ax>	; get handle to res info
cEnd

;--------------------------Public-Routine-------------------------------;
; AddFontResource
;
; Add all the fonts in a font library into the font manager scheme.
; In this case "the scheme" means the PFont table and the resource table.
;
; Entry: 	LPSTR	lpResourceName
;
; Returns: 	AX = number of fonts added
;
; Error Returns: 
;		AX = 0 if can't add resource
;
; Registers Destroyed: 
;
; Registers Preserved: SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	IAddFontResource,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmD	lpResourceName		; name of font resource

	LocalW	hResource		; handle of font resource
	LocalW	hResLoad		; handle to loaded resource
	LocalW	nFonts			; number of fonts registered
	LocalW	seg_resource
cBegin
	assumes ds, Data
	cCall	LoadFontLib, <lpResourceName>
	jnc	font_loaded
	jmp	AFR_error_exit

font_loaded:
	cld

; check to see if resource has already been added (ie in resource table)

	mov	hResource, si
	mov	di,Res_Table
	LMHtoP	di			; DI --> Res_Table
	mov	bx,di			; BX --> Res_Table
	mov	cx,Num_Resources
	jcxz	not_in_res_table	; if empty table, don't check

check_res_table_loop:			; SI = res handle of new resource
	cmp	si,[bx].rtResHandle	; is handle same as in table?
	je	res_in_table

	add	bx,SIZE FontRes		; BX --> next res entry in table
	loop	check_res_table_loop
	jmps	not_in_res_table

; BX --> resource table entry matching this resource

res_in_table:
	inc	[bx].rtAdd_Count	; show it's been added once more

;!!! what about use_count?  do we wand to inc that, too?

	mov	di,[bx].rtLast
	sub	di,[bx].rtFirst
	inc	di			; DI = number of fonts in resource
	test	[bx].rtFlags, RT_ENGINE ;in case of TT font free resource!
	jz	@f
	cCall	TTExitCleanup
@@:
	xchg	ax, di
	jmp	AFR_exit


; resource is not a duplicate, so we add it for real
; SI = hResource

not_in_res_table:
	cCall	LoadFontDir
	mov	hResLoad,ax

;!!!! maybe we want a LockResource here?
	cCall	GlobalLock,<ax>		; lock down the resource
	or	ax,dx			; lock successful?
	jnz	resource_locked
	jmp	AFR_error_exit1

resource_locked:
	mov	es,dx
	mov	seg_resource,dx		; save this for later on
	xor	si,si			; ES:SI --> actual resource

	lods	word ptr es:[si]	; AX = number of fonts in res
	mov	nFonts,ax		;ES:SI-->rfhResIndex

	cCall	GetTTFontIndex		;get rt Index for this font if any
	or	ax, ax			;found index?
	jnz	res_in_table		;yes!

	add	ax,Num_Phys_Fonts
	cmp	ax,MAX_PFT_INDEX	; enough room in PFont table?
	ja	jmpAFR_error_exit2	; no. bag out.

	mov	ax,Size_Res_Tab
	cmp	ax,Num_Resources	; resource table big enough?
	ja	res_table_big_enough	; yes. don't need to realloc

; resource table needs to be enlarged to have room for this new resource

	add	ax,RT_GROW_SIZE		; new total entries in table
	mov	dx,SIZE FontRes
	mul	dx			; new total size for table

	cCall	LocalReAlloc,<Res_Table, ax, LMEM_MOVEABLE>
	or	ax,ax			; did realloc succeed?
	jnz	res_table_realloced	; yup. do the filling thing

jmpAFR_error_exit2:
	jmp	AFR_error_exit2		; no.  bag out.

res_table_realloced:
	add	Size_Res_Tab,RT_GROW_SIZE	; size of table increased

; get the pointer again.  the table could have moved

	mov	di,Res_Table
	LMHtoP	di			; DI --> Res_Table

; actually add the resource to the table
; DI --> Res_Table

res_table_big_enough:
	mov	ax,Num_Resources
	inc	Num_Resources		; one more resource added
	imul	ax, ax, size FontRes

	add	di,ax			; DI --> newest resource entry
	smov	es,ds			; ES:DI --> resource entry
	assumes es, Data

; fill the entry

	mov	ax,hResource
	stosw				; associated resource handle
	.errnz	rtResHandle

	xor	ax,ax
	stosw				; use count = 0
	inc	ax
	stosw				; add count = 1
	.errnz	rtUse_Count - rtResHandle - 2
	.errnz	rtAdd_Count - rtUse_Count - 2

;now check if we're dealing with an engine font.  If so, skip dealing with
;that PFontTable and add it to the FE data base instead.

	push	es
	mov	es, seg_resource	;ES:SI-->font directory
	assumes es, nothing
	mov	dx, es:[si].rfhHeader.fhType
	and	dl, PF_TYPE_MASK
	cmp	dl, PF_OTHER2_TYPE	;is it an engine font?
	jne	AFRNormalGDIFont	;no

	cCall	AddEngineFont, <nFonts, hResource>
	pop	es			; restore RT segment
	cmp	ax,-1
	je	AFR_error_exit3
	stosw				; index of "first" font
	.errnz	rtFirst - rtAdd_Count - 2
	stosw				; index of "last" font
	.errnz	rtLast - rtFirst - 2
	mov	es:[di][rtResHandle-rtFlags], -2
	
	mov	ax,RT_ENGINE
	stosw
	.errnz	rtFlags - rtLast - 2

	cCall	TTExitCleanup
	mov	ax,nFonts
	jmp	AFR_exit

AFRNormalGDIFont:
; now add the appropriate entry to the PFont table; enlarge if needed
	pop	es			; restore RT segment
	assumes es, Data
	mov	ax,Num_Phys_Fonts
	stosw				; first font
	.errnz	rtFirst - rtAdd_Count - 2

	add	ax,nFonts
	dec	ax
	stosw				; last font
	.errnz	rtLast - rtFirst - 2

	mov	word ptr es:[di],RT_RASTER	; mark as raster font
	.errnz	rtFlags - rtLast - 2

	inc	ax			; actual number of fonts
	cmp	ax,Size_PFont_Tab	; enough room for all the fonts
	jbe	PFont_table_big_enough	; table is not big enough

; enlarge the PFont table as needed
					    
;!!!! note that PFT_GROW_SIZE is never used here.  it isn't needed.

	mov	di,ax			; remember total number of fonts
	mov	dx,SIZE PFont
	mul	dx			; number of bytes needed
	farptr	NewSize,dx,ax
	cCall	GlobalReAlloc,<PFont_Table, NewSize, GMEM_MOVEABLE>
	or	ax,ax
	jz	AFR_error_exit3		; failure.  clean up

;
; we are ready to make the entries into the PFont table out of the 
; resource.  proceed with caution
;

PFont_table_enlarged:
	mov	Size_PFont_Tab,di	; total num of fonts is bigger

PFont_table_big_enough:
	les	di,lpPFont_Table

	mov	ax,SIZE PFont
	mul	Num_Phys_Fonts
	add	di,ax			; ES:DI --> first new PFont entry

; go through every font in the resource, and add it to the PFont table
; If the font in question is an engine font, call rasterizer to load this
; font file and add it to our engine font data base instead of loading it
; as a normal font resource.
;At this point: seg_resource:SI-->font directory, ES:DI-->1st new PFont entry

	cCall	AddResPFonts,<nFonts,hResource,seg_resource>
	
	or	ax,ax			; did we succeed in adding?
	jz	AFR_error_exit3 	; no.  get out without a trace

; all the fonts in the resource have been added

	add	Num_Phys_Fonts,ax	; latest actual number of PFonts

; clean up and exit successfully

AFRExitCleanup:
	cCall	GlobalUnlock,<hResLoad>
	cCall	FreeResource,<hResLoad>
	mov	ax,nFonts
	jmps	AFR_exit

; pretend nothing ever happened

AFR_error_exit3:
	dec	Num_Resources		; resource never added
AFR_error_exit2:
	cCall	GlobalUnlock,<hResLoad>
AFR_error_exit1:
	cCall	FreeResource,<hResLoad>
	cCall	FreeLibrary,<hResource>
AFR_error_exit:
	xor	ax,ax			; error return

AFR_exit:
cEnd

cProc	TTExitCleanup, <NEAR, PUBLIC>
cBegin
	cCall	GlobalUnlock,<hResLoad>
	cCall	FreeResource,<hResLoad>
	cCall	FreeLibrary,<hResource> ; don't forget to free this resource!
cEnd

;--------------------------Public-Routine-------------------------------;
; AddResPFonts
;
; Go through the fonts in the resource one by one and add them to the
; PFont table
;
; Entry: 	seg_resource:SI --> first font resource (ResFFH struc)
;		ES:DI --> first new PFont entry
;
; Returns: 	AX = number of fonts added (== nFonts)
;
; Error Returns: 
;		AX = 0 
;
; Registers Destroyed: 
;
; Registers Preserved: none
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	AddResPFonts,<NEAR,PUBLIC>,<ds>

	ParmW	nFonts
	ParmW	hResource
	ParmW	seg_resource

	LocalW	nFontsAdded
	LocalW	DevFontVer		;font version supported by display

cBegin
	assumes	es,nothing

	mov	ax,DeviceFontVersion	;get the device font version capability
	mov	DevFontVer,ax		;save it before changing DS
	mov	ds,seg_resource		; remember GDI's DS.  get resource's
	assumes	ds,nothing

	cld
	xor	ax,ax
	mov	nFontsAdded,ax		; start with nothing added

add_another_font:

; make sure version number is legit

	cmp	[si].rfhHeader.fhVersion,SMART_FONT_VERSION
	je	good_version_number
	cmp	[si].rfhHeader.fhVersion,FONT_MAN_VERSION
	je	good_version_number

; if the font version number is more than what the display can handle, we
; must fail the call.

	mov	dx,DevFontVer		;get what the display supports
	cmp	dx,[si].rfhHeader.fhVersion
	jae	ARPF_display_capable	;display can handle this
	jmps	ARPF_Exit		;display is less capable.

ARPF_display_capable:

; copy the numerical data over in a big block

good_version_number:
	push	si
	push	di		; remember the beginnings

	add	si,rfhHeader.fhType	; --> start of font numerical info
	add	di,pfType
	mov	cx,(((SIZE PFont) - pfType) / 2)	; chunk of font data

	rep	movsw
if (((SIZE PFont) - pfType) AND 01h)
	movsb			; the odd byte if there is one
endif

	pop	di		; ES:DI --> start of PFont
	pop	si		; DS:SI --> start of font resource entry

	mov	ax,hResource
	stosw			; resource handle
	.errnz	ResHandle

	mov	ax,[si]
	stosw			; resource index
	.errnz	ResIndex - ResHandle - 2
	.errnz	rfhResIndex

	xor	ax,ax
	stosw			; start out with no physical font handle
	.errnz	PF_Handle - ResIndex - 2

	stosw			; !!!EMS stuff that should die!!!
	.errnz	PID_Handle - PF_Handle - 2

	stosw			; !!!EMS stuff that should die!!!
	.errnz	AboveLineCopy - PID_Handle - 2

	stosw				; no DCs using this yet.
	stosw				; no use_count yet
	.errnz	DC_Use_Count - AboveLineCopy - 2
	.errnz	Use_Count - DC_Use_Count - 2

; 
; now we need to get out the device name and the font face name.
; this gets a bit tricky.  both of these strings sit just past the
; FFH structure, first the device name and then the face name.
; if there is no device (device-independent font), there is still a
; NULL-terminator before the face name starts
;

	mov	bx,si			; DS:BX --> start of ResFFH
	add	si,SIZE ResFFH		; DS:SI --> end of ResFFH

	cmp	ax,word ptr [bx].rfhHeader.fhDevice
					; is there a device? (AX=0)
	je	set_DN_index		; no device.  set to 0

;;	  push	  ds
;;	  push	  es			  ; need to save this
;;	  push	  ds			  ; lpDevice, arg to GDIAddAtom
;;	  push	  si
;;	  mov	  ax,_DATA
;;	  mov	  ds,ax
;;	  cCall   GDIAddAtom		  ;,<lpDevice>
;;	  pop	  es			  ; restore PFont segment
;;	  pop	  ds

set_DN_index:
	stosw				; store device index (0 or real)
	.errnz	DN_Index - Use_Count - 2

device_name_loop:
	lodsb
	or	al,al			; look for NULL termination
	jz	device_name_over
	jmp	device_name_loop

device_name_over:

ifdef DBCS_VERT
	push	ax
	sub	ax,ax			;
	cmp	byte ptr [si],VERT_SYMBOL ; is it a vertical writing font ?
	jne	store_vertical_info	;
	inc	ax			;
store_vertical_info:
					; store vertical information
	mov	byte ptr es:[di+Vertical-FN_Index],al
	pop	ax
endif;DBCS_VERT

; DS:SI --> font face name

	push	ds
	push	es			; need to save this
	push	ds			; lpFace, arg to GDIAddAtom
	push	si
	mov	ax,_DATA
	mov	ds,ax			; get atom for face name
	assumes ds,data
	cCall	GDIAddAtom		;,<lpFace>
	pop	es			; restore PFont segment

	stosw	
	.errnz	FN_Index - DN_Index - 2

	cmp	ax,Symbol_atom		; Symbol and Zapf Dingbats may
	jz	@F			;  have the wrong charset, so
	cmp	ax,ZapfDingbats_atom	;  we force them to symbol charset
	jnz	no_force
@@:	mov	byte ptr es:[di].[Charset-pfType],SYMBOL_CHARSET
no_force:

	pop	ds
	assumes ds,nothing
;
; PFont is all set up.  now we need to see if there is anything left
; to do.  if so, our pointers need to be advanced to the next structure
; in the block.
;

	inc	nFontsAdded
	mov	ax,nFontsAdded
	cmp	ax,nFonts
	je	ARPF_exit		; we are done.  ax = num fonts

; advance the pointers

face_name_loop:
	lodsb
	or	al,al			; look for NULL termination
	jz	face_name_over
	jmp	face_name_loop

face_name_over:
	add	di,(SIZE PFont) - pfType	; ES:DI --> next Pfont entry
	.errnz pfType - FN_Index - 2
	xor	ax,ax			; need AX=0 at start of big loop
	jmp	add_another_font
	
ARPF_exit:

cEnd

public end_of_initfonts
end_of_initfonts:

sEnd	nres
end
