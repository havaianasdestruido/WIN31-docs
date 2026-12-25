	title	Find PFont
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: findpfon.asm
;
; Find a physical font and make an instance of it.  Set up the necessary
; entry in the triples table.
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

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include gdidc.inc
	include	fontdefs.inc
	include	gdilfont.inc
	include	gdipfont.inc
	include gdiobj.inc
	include gdiinfo.inc
	include gdimem.inc
	include gdifeng.inc
	include gdimem.inc
ifdef	JAPAN		;support NEC_HACK mode Jan.9,1990 AkiraK
	include	mapper.inc
endif
	.286p
	.list

ifdef DEBUG
        ExternFP DebugLocalFree              ;Free a local handle
        LocalFree   equ <DebugLocalFree>
else
        ExternFP LocalFree
endif
	externFP LocalAlloc
	externFP LocalReAlloc
	externFP GlobalAlloc
	externFP GlobalLock
	externFP GlobalUnlock
	externFP GlobalFree
	externFP FatalExit
	externFP FindResource
	externFP LoadResource
	externFP LockResource
	externFP lstrcmpi
	externFP GetCurrentTask

	externNP MapScalableFont	; fonteng2.asm
	externNP MapFont		; mapfont.asm
	externFP LoadSynthFont		; synthfon.c
	externFP LPtoDP 		; xlate.asm
	externFP GetAtom		; helper.asm
	externFP GDIAddAtom		; helper.asm
	externFP GDIDeleteAtom		; helper.asm
	externFP GDIGetAtomName 	; helper.asm

sBegin data

	externW Res_Table
	externW PF_Inst_Tab
	externD lpPFont_Table

	externW Size_Res_Tab
	externW Size_PFont_Tab
	externW Size_PF_Inst_Tab

	externW Num_Resources
	externW Num_Phys_Fonts
	externW Num_PF_Instances

	externW hCurrentDC		; fonteng2.asm
	externW wRasterizerEnabled	; fonteng1.asm

	externW hSubstTable		; initfont.asm
	externW nSubstTableEntries
	externW hEngineHeap

	externW TNR_atom
	externW Arial_atom
	externW Courier_atom
	externW SmallSan_atom
	externW SmallSerif_atom
	externW ZapfDingbats_atom
	externW Zapf_Dingbats_atom
	externW System_atom
	externW FixedSys_atom

sEnd data

createSeg _FONTLOAD,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; LoadPfont
;
; Entry: 	
;
; Returns: 	
;	AX = handle of loaded font
;
; Error Returns: 
;	AX = 0
;
; Registers Destroyed:
;
; Registers Preserved: SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc   LoadPFont,<FAR,PUBLIC>,<si,di>
	
	ParmW	nFontIndex
	ParmW	pFTrans
cBegin
	mov	es,lpPFont_Table.sel

	mov	ax,SIZE PFont
	mul	nFontIndex
	mov	di,ax			; ES:DI --> PFont being loaded

	mov	si,es:[di].ResHandle
	or	si,si
	jnz	non_synth_load

; synthesized font.  it gets loaded elsewhere

	push	es
	cCall	LoadSynthFont,<nFontIndex,pFTrans>
	pop	es
	or	ax,ax
	jz	return_hpfont		; failure.  return NULL

	mov	ax,es:[di].PF_Handle	; return the loaded pfont's handle
	jmps	return_hpfont

; non-synthesized font.  let's load the resource

non_synth_load:
	
	push	es
	mov	cx,low_RT_FONT
	mov	ax,es:[di].ResIndex
	xor	dx,dx

	farptr	dwRT_FONT,dx,cx
	.errnz	hi_RT_FONT
	farptr	dwResIndex,dx,ax

	cCall	FindResource,<si, dwResIndex, dwRT_FONT>
	or	ax,ax
	jz	resource_loaded		; error.  return with NULL

; LoadResource will return either a proper handle or a NULL.  in either
; case, we set the PFont entry with the result and return it to the caller.
; so this could be either an actual handle or an error

	cCall	LoadResource,<si,ax>

resource_loaded:
	pop	es
	mov	es:[di].PF_Handle,ax	; set the handle

return_hpfont:				; either actual handle or NULL

cEnd

cProc	GetSubstituteNameAtomFar, <FAR, PUBLIC>
	parmW	aAtom
cBegin
	mov	ax, aAtom
	cCall	GetSubstituteNameAtom
cEnd

;-------------------------Private-Routine-------------------------------;
;
;This is a little helper function that will find the atom for a face
;name that can be used as a substitute for the face name atom given.
;On entry:
;   AX	    atom of face name for which a substitute is to be found
;On exit:
;   AX	    atom of face name for which a substitute is to be found
;   CX	    atom of substitute face name or 0 if none was found.
;
;-----------------------------------------------------------------------;

cProc	GetSubstituteNameAtom, <NEAR, PUBLIC>
cBegin
	assumes ds, Data
	mov	cx, [nSubstTableEntries];CX: # of enties in name subst table
	jcxz	GSAExit 		;no enties, no search!

	mov	bx, [hSubstTable]	;no look if there is a substitute
	LLock	bx			;name for this face name
	LMHtoP	bx			;DS:BX-->face name atom subst table
GSAScanSubstTable:
	cmp	[bx].nsdGivenName, ax
	je	GSAHaveMatch
	add	bx, size NameSubstData
	loop	GSAScanSubstTable
	mov	bx, [hSubstTable]
	LUnlock bx
	jmps	GSAExit 		;no match found

GSAHaveMatch:
	mov	cx, [bx].nsdReplacementName
	mov	bx, [hSubstTable]
	LUnlock bx
GSAExit:
cEnd

cProc	MakeLH, <NEAR, PUBLIC>
	parmW	pLogFont
cBegin
	assumes ds, Data		;DS:DI-->DC
	mov	ax, [di].WindowExtX	;now check for right handedness of
	xor	ax, [di].ViewPortExtX	;the current coordinate system
	xor	ax, [di].WindowExtY
	xor	ax, [di].ViewPortExtY
	jns	MLHReallyHaveMapLogFont ;no sign==>left handed coordinate sys

	mov	bx, pLogFont		;SS:BX-->map log font
	neg	ss:[bx].mlfEscapement
	neg	ss:[bx].mlfOrientation

MLHReallyHaveMapLogFont:
cEnd

;--------------------------Public-Routine-------------------------------;
; FindPFont
;
; FindPFont does loads more than simply try to find a corresponding
; physical font. It chooses among raster, bloated raster, vector,
; device, and scalable fonts. The meat of the matter is the font
; mapper, a conclomeration of subroutines. If it picks a raster,
; or derivative, further code loads the raster and bloats as necessary.
;
; Entry: 	
;
; Returns:
;	AX = PFT index of matched font
;	lphPFont  --> handle of found PFont
;	lphFTrans --> handle of corresponding font transform
;
; Error Returns: 
;	AX = BAD_PFT_INDEX
;
; Registers Destroyed: 
;
; Registers Preserved: SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc   FindPFont,<FAR,PUBLIC>,<si,di>

	parmW	wDontAskFontEngineFlag
	parmW	hDC
	parmD	dwDeviceObjCount
	parmD	dwLogFontObjCount
	parmD	lphPFont
	parmD	lphFTrans
	parmW	hPID

	localW	pDC
	localW	OldHeight
	localW	hFTrans
	localW	pFTrans
	localW	hDevPFont
	localD	lpDevPfont
	localW	hRealDevPFont
	localD	lpRealDevPfont
	localD	lpFontEntry
	localW	newPFontIndex
	localW	newRPFontIndex
	localW	newTPFontIndex
	localW	nCount
	localB	bClipPrec
	localW	aTempAtom
	localB	TTpf
	localB	TTcharset
	localW	wRetVal
	localW	fshortcircuit		; bit flags for short circuiting
	localW	devResX
	localW	devResY
	localW	SquarePixels
	localW	hCurTask
	localV	TransPts,8		; two pairs of integers
	localV	LocalSubstName,LF_TT_FACESIZE
	localV	LocalFTrans,%(SIZE FontTrans)
	localV	LocalLogFont,%(SIZE MapLogFont)
cBegin
	xor	ax,ax
	mov	hDevPFont,ax		; start out with no device pfont
	mov	hRealDevPFont,ax	; start out with no real device pfont
	mov	lpDevPFont.sel,ax
	mov	lpDevPFont.off,ax
	mov	lpRealDevPFont.sel,ax
	mov	lpRealDevPFont.off,ax
	mov	lpFontEntry.off,ax
	mov	lpFontEntry.sel,ax
	mov	aTempAtom,ax		; assume requested facename atom exists
	mov	TTpf,al
	mov	TTcharset,al
	mov	fshortcircuit,ax
	call	GetCurrentTask		; just in case embedded font is wanted
	mov	hCurTask,ax

;!!!! should deal with GetPFont to not have this locked on entry

	mov	bx,PF_Inst_Tab
	LUnlock	bx			; unlock for now (undo caller)

; Now we make room to add a new triple to the instance list.
; We do this up here because we know we'll have to later and error
; recovery is easier up here. If we can't make room we fail.

	mov	ax,Size_PF_Inst_Tab
	cmp	ax,Num_PF_Instances	; is there enough room?
	jg	inst_table_big_enough	; yup.	fill it.

	add	ax,PFI_GROW_SIZE	; enlarge the table
	mov	dx,SIZE PFInst
	mul	dx			; size for larger table
	cCall	LocalRealloc,<bx, ax, LMEM_MOVEABLE>
	or	ax,ax
	jnz	inst_table_realloced
	jmp	FPF_error_exit_0
	
inst_table_realloced:
	add	Size_PF_Inst_Tab,PFI_GROW_SIZE	; table size did increase

inst_table_big_enough:

; Get space for the new font transforms.
; We do this up here because we know we'll have to later and error
; recovery is easier up here. If we can't get room we fail.

	EHH	equ <SIZE FontTrans>
	cCall	LocalAlloc,<LMEM_MOVEABLE, EHH>
	mov	hFTrans,ax		; remember the handle
	or	ax,ax		
	jnz	dev_fonttrans_alloc_ok
	jmp	FPF_error_exit_0	; alloc failed.  leave
		
dev_fonttrans_alloc_ok:
	mov	bx,ax	
	LLock	bx			; lock down the font transform
	LMHtoP	bx
	mov	pFtrans,bx

; Increment the count here and decrement later for an error
; for structured cleanup. Same for locking DC.

	inc	Num_PF_Instances	; one more font instance

	mov	si,hDC
	LLock	si
	LMHtoP	si			; SI --> DC
	mov	pDC,si
	
;-----------------------------------------------------------------------;
; Since of course we're about to go to a device we have to convert
; to device coordinates. We copy the LogFont to the stack and dork
; on it there.
;-----------------------------------------------------------------------;

	mov	si,[si].hLFont		; get DC's logical font
	LMHtoP	si			; DS:SI --> logical font object
	mov	dx, [si].ilFontHead.ilObjType ;save ObjType flags
	add	si,ilFontOverhead	; DS:SI --> the actual logical font
	
	lea	di,LocalLogFont
	smov	es,ss			; ES:DI --> local copy of log font

; copy the log font structure to local storage

	mov	cx,((lfFaceName)/2)	
	.errnz	lfFaceName AND 01h
	rep	movsw			; structure minus facename

	mov	cx,LF_TT_FACESIZE - 1
log_facename_loop:
	lodsb				
	stosb				; the face name
	or	al,al
	jz	@F			; finished full copy, with NULL
	loop	log_facename_loop

	xor	ax,ax
	stosb				; truncate long string with NULL
@@:

; Transform the sizes to device coordinates
;
;  in order to avoid rounding problems that may be caused by the
;  WindowOrg inside LPtoDP, we counteract things by pre-adding the
;  origin (it is subracted out during transformation).

	mov	al,LocalLogFont.lfClipPrecision
	and	LocalLogFont.lfClipPrecision,CLIP_MASK
	mov	bClipPrec,al
	mov	bx,hDC
	test	wRasterizerEnabled,NO_DC ;okay to load this DC into
	jnz	FPFHaveDC		;GDIs save place for DDI support?
	mov	[hCurrentDC],bx 	;yes. copy DC
FPFHaveDC:
	test	dx,Stock		;is this a stock font?
	jnz	FPFHaveLogFont		;yes.  Don't transform this log font

	LMHtoP	bx
	mov	cx,[bx].WindowOrgX
	mov	dx,[bx].WindowOrgY

	lea	di,TransPts		; ES:DI --> TransPts
	mov	ax,cx
	stosw
	mov	ax,dx
	stosw

	mov	ax,LocalLogFont.lfWidth
	add	ax,cx
	stosw				; TransPts[2] = lfWidth
	mov	ax,LocalLogFont.lfHeight
	mov	OldHeight,ax		; remember height for later sign test
	add	ax,dx
	stosw				; TransPts[3] = lfHeight

	sub	di,8			; SS:DI --> TransPts
	farptr	lpTransPts,ss,di
	mov	ax,2			; two sets of points
	cCall	LPtoDP,<hDC, lpTransPts, ax>

; now get back a scalar value
; lfWidth =  ABS(TransPts[2] - ABS(TransPts[0])
; lfHeight = ABS(TransPts[3] - ABS(TransPts[1])

	mov	ax,ss:[di][4]
	sub	ax,ss:[di][0]
	jns	non_neg_width
	neg	ax

non_neg_width:
	mov	LocalLogFont.lfWidth,ax	

	mov	ax,ss:[di][6]
	sub	ax,ss:[di][2]
	jns	non_neg_height
	neg	ax

; if original height was non-zero, and it transformed into 0
; maintain a non-zero value (say 1) as the height

non_neg_height:
	jnz	non_zero_p_height	; physical height non-zero
	cmp	OldHeight,0		; was original 0?
	jz	dont_negate_height	;   yes.  0 it is
	inc	ax			;   no.  force non-zero 1
	jmps	dont_negate_height

non_zero_p_height:
	cmp	OldHeight,0		; if original height was negative,
	jns	dont_negate_height
	neg	ax			; we need to negate new one
dont_negate_height:
	mov	LocalLogFont.lfHeight,ax	
FPFHaveLogFont:

;-----------------------------------------------------------------------;
; Imbue the LocalLogFont with MapLogFontness by filling in the
; additional fields.
;-----------------------------------------------------------------------;

	mov	bx,pDC
	mov	bx,[bx].hLFont
	LMHtoP	bx
	mov	ax,[bx].ilFontOverHead.lfHeight ; original lfHeight
	mov	LocalLogFont.mlfLogicalHeight,ax

;!!!!! why do we need an ABS of the width?
	mov	ax,[bx].ilFontOverHead.lfWidth
	or	ax,ax
	jns	map_positive_width
	neg	ax

map_positive_width:
	mov	LocalLogFont.mlfLogicalWidth,ax ; ABS (original lfWidth)

	xor	ax,ax
	xor	cx,cx
	lea	si,[bx].ilFontOverHead.lfFaceName
	cmp	[si],al
	jz	set_map_face_atom	; no face name.  atom = 0

ifdef	DBCS_VERT	;Feb.5,1991 AkiraK
					;get ptr to face name
	xor	ax,ax			;clear vertical flag
	cmp	byte ptr ds:[si],'@'	;is it vertical font?
	jnz	@F			;no, nothing to do else
	inc	si			;skip 1st char of face
	inc	ax			;vertical flag = TRUE
@@:
	mov	LocalLOgFont.mlfVerticalFlag,ax     ;store vertical flag
endif ; DBCS_VERT

	farptr	lpFaceName,ds,si
	cCall	GetAtom,<lpFaceName>	; AX = an atom for the face name
	cmp	ax,System_atom		; bug fix for apps asking for fixed
	jnz	@F
	test	LocalLogFont.mlfPitchAndFamily,1
	jz	@F
	mov	ax,FixedSys_atom
@@:	or	ax,ax			; does an atom already exist?
	jnz	@F
	cCall	GDIAddAtom,<lpFaceName> ;  no, get an atom
	mov	aTempAtom,ax
@@:	cCall	GetSubstituteNameAtom	;  yes
set_map_face_atom:
	mov	LocalLogFont.mlfFaceAtom,ax
	mov	LocalLogFont.mlfSubstAtom,cx

	mov	di,pDC			; DS:DI-->DC
	test	bClipPrec, CLIP_LH_ANGLES ;if bit is set, we want LH angles
	jz	@f			; for all fonts (device and other)
	lea	ax, LocalLogFont
	cCall	MakeLH, <ax>
@@:

;-----------------------------------------------------------------------;
; can the device realize a font for us? if so, have it do so
;-----------------------------------------------------------------------;

	les	bx,[di].lpPDevice

	push	[di].lpPDevice.sel
	push	[di].lpPDevice.off

	push	OBJ_FONT-MIN_OBJ+1	; OEM object ID

	lea	si,LocalLogFont
	push	ss			; SS:SI --> LocalLogFont
	push	si

ifdef	JAPAN	;support NEC_HACK mode Jan.9,1990 AkiraK
	and	byte ptr ss:[si].lfPitchAndFamily,not PF_SPECIALFLAG_IGNORE_DESCENT
	test	word ptr [di].dcMapperFlags,MAPFLG_NEC_HACK
	jz	@F
	or	byte ptr ss:[si].lfPitchAndFamily,PF_SPECIALFLAG_IGNORE_DESCENT
@@:
endif ; JAPAN

	xor	ax,ax
	push	ax
	push	ax
	push	ax
	push	ax

	mov	di,[di].pLDevice
	cCall	[di].OEMRealizeO

; if the device can realize a font, we make room for it and realize 
; it for real.
;
; AX = size of device-realized font

	or	ax,ax			; can device realize?
	jnz	@F

ifdef	JAPAN
jmp_device_cant_realize:
endif
	jmp	device_cant_realize
@@:
	add	ax,SIZE FontHeader	; size = device's pfont + header

	push	GMEM_SHARE+GMEM_MOVEABLE+GMEM_ZEROINIT
	push	0
	push	ax
	cCall	GlobalAlloc
	or	ax,ax
	jnz	pfont_alloc_ok
	jmp	FPF_error_exit

pfont_alloc_ok:
	mov	hDevPFont,ax
	cCall	GlobalLock,<ax> 	; lock down the buffer for bits
	mov	lpDevPFont.sel,dx
	mov	lpDevPFont.off,ax

; have the device actually realize the font
;
; DI --> (pDC->pLDevice)		

	mov	si,pDC
	les	bx,[si].lpPDevice
	push	es
	push	bx			; lpPdevice of DC

	push	OBJ_FONT-MIN_OBJ+1	; OEM object ID, realizing a font

	lea	cx,LocalLogFont

ifdef	JAPAN	;support NEC_HACK mode Jan.9,1990 AkiraK
	xchg	cx,di
	and	byte ptr ss:[di].lfPitchAndFamily,not PF_SPECIALFLAG_IGNORE_DESCENT
	test	word ptr [si].dcMapperFlags,MAPFLG_NEC_HACK
	jz	@F
	or	byte ptr ss:[di].lfPitchAndFamily,PF_SPECIALFLAG_IGNORE_DESCENT
@@:
	xchg	cx,di
endif ; JAPAN

	push	ss
	push	cx			; lpLogFont 

	push	dx			; lpDevPFont
	push	ax			; --> room for device's PFont

	push	ds
	push	pFTrans 		; lpFTrans

	cCall	[di].OEMRealizeO	; realize the font, Mr. Device

	mov	bx,pFTrans		; for ease of compares later on
	mov	cx, 3			;  force to 0 and -1
fix_ft_loop:
	mov	al,[bx].ftItalic
	neg	al
	sbb	al,al
	mov	[bx].ftItalic,al
	inc	bx
	loop	fix_ft_loop
	.errnz	ftUnderline-ftItalic-1
	.errnz	ftStrikeOut-ftUnderline-1

; Is there a round worm in the system?

	mov	ax,[di].OEMRealizeO.hi
	cmp	ax,[di].RealOEMRealizeO.hi
	jnz	round_worm
	mov	ax,[di].OEMRealizeO.lo
	cmp	ax,[di].RealOEMRealizeO.lo
ifdef	JAPAN
	jz	jmp_device_cant_realize
else
	jz	device_cant_realize
endif

round_worm:
	or	fshortcircuit,FSC_ASCARI_INFESTATION

;-----------------------------------------------------------------------;
; can the real device realize a font for us? if so, have it do so
;-----------------------------------------------------------------------;

	mov	di,pDC			; DS:DI-->DC
	les	bx,[di].lpPDevice

	push	[di].lpPDevice.sel
	push	[di].lpPDevice.off

	push	OBJ_FONT-MIN_OBJ+1	; OEM object ID

	lea	si,LocalLogFont
	push	ss			; SS:SI --> LocalLogFont
	push	si

ifdef	JAPAN	;support NEC_HACK mode Jan.9,1990 AkiraK
	and	byte ptr ss:[si].lfPitchAndFamily,not PF_SPECIALFLAG_IGNORE_DESCENT
	test	word ptr [di].dcMapperFlags,MAPFLG_NEC_HACK
	jz	@F
	or	byte ptr ss:[si].lfPitchAndFamily,PF_SPECIALFLAG_IGNORE_DESCENT
@@:
endif ; JAPAN

	xor	ax,ax
	push	ax
	push	ax
	push	ax
	push	ax

	mov	di,[di].pLDevice
	cCall	[di].RealOEMRealizeO

; if the device can realize a font, we make room for it and realize 
; it for real.
;
; AX = size of device-realized font

	or	ax,ax			; can device realize?
	jz	real_device_cant_realize

	add	ax,SIZE FontHeader	; size = device's pfont + header

	push	GMEM_SHARE+GMEM_MOVEABLE+GMEM_ZEROINIT
	push	0
	push	ax
	cCall	GlobalAlloc
	or	ax,ax
	jnz	real_pfont_alloc_ok
	jmp	FPF_error_exit

real_pfont_alloc_ok:
	mov	hRealDevPFont,ax
	cCall	GlobalLock,<ax> 	; lock down the buffer for bits
	mov	lpRealDevPFont.sel,dx
	mov	lpRealDevPFont.off,ax

; have the device actually realize the font
;
; DI --> (pDC->pLDevice)		

	mov	si,pDC
	les	bx,[si].lpPDevice
	push	es
	push	bx			; lpPdevice of DC

	push	OBJ_FONT-MIN_OBJ+1	; OEM object ID, realizing a font

	lea	cx,LocalLogFont
	push	ss
	push	cx			; lpLogFont 

	push	dx			; lpDevPFont
	push	ax			; --> room for device's PFont

	lea	cx,LocalFTrans

ifdef	JAPAN	;support NEC_HACK mode Jan.9,1990 AkiraK
	xchg	cx,di
	and	byte ptr ss:[di].lfPitchAndFamily,not PF_SPECIALFLAG_IGNORE_DESCENT
	test	word ptr [si].dcMapperFlags,MAPFLG_NEC_HACK
	jz	@F
	or	byte ptr ss:[di].lfPitchAndFamily,PF_SPECIALFLAG_IGNORE_DESCENT
@@:
	xchg	cx,di
endif ; JAPAN

	push	ss
	push	cx			; lpFTrans

	cCall	[di].realOEMRealizeO	; realize the font, Mr. Device

	lea	bx,LocalFTrans		; for ease of compares later on
	mov	cx, 3			;  force to 0 and -1
fix_real_ft_loop:
	mov	al,ss:[bx].ftItalic
	neg	al
	sbb	al,al
	mov	ss:[bx].ftItalic,al
	inc	bx
	loop	fix_real_ft_loop
	.errnz	ftUnderline-ftItalic-1
	.errnz	ftStrikeOut-ftUnderline-1

real_device_cant_realize:


device_cant_realize:

	lea	di,LocalLogFont.mlfItalic ; do this here because intellifont
	mov	cx, 3			; don't work if the italic bool in
fix_LogFont_loop:			; the lf ain't 1!
	mov	al,ss:[di]
	neg	al
	sbb	al,al
	mov	ss:[di],al
	inc	di
	loop	fix_LogFont_loop
	.errnz	mlfUnderline-mlfItalic-1
	.errnz	mlfStrikeOut-mlfUnderline-1

	mov	di,pDC			  ;DS:DI-->DC
	test	bClipPrec, CLIP_LH_ANGLES ;if this bit is set angles are
	jnz	@f			  ; already LH
	lea	ax, LocalLogFont
	cCall	MakeLH, <ax>
@@:
ifdef	DBCS_WIFE
	; short_circuit is not enabled for WIFE yet.
else
	call	short_circuit
	or	ax,ax
	jnz	successful_map
endif ; DBCS_WIFE

;-----------------------------------------------------------------------;
; At this point, either the device has realized a font or it hasn't.
; We can tell based on hDevPFont and/or lpDevPFont.
;
; It is now time to call MapFont to do some font mapping. On exit,
; we get a pointer to the first byte in the row for the matched entry,
; and the returned value is an index to that row.
;-----------------------------------------------------------------------;

	push	hDC			; hDC

	lea	bx,LocalLogFont
	push	ss
	push	bx			; lpLogFont

	push	lpDevPFont.sel
	push	lpDevPFont.off		; lpPFont (0 if no device pfont)

	push	pFTrans 		; pFTrans

	lea	bx,lpFontEntry
	push	ss
	push	bx			; (FAR *) &((FAR *) return)

	push	0			; font's PID
	push	wDontAskFontEngineFlag	; FE disable flag
	cCall	MapFont			; finally call Mapfont

; MapFont has done its deed.  did it succeed?  did it find something to
; supplant the device-realized font?  we will find out soon
; AX = best index in PFont_Table, lpFontEntry = lp to entry in PFont_Table

	mov	newPFontIndex,ax
	cmp	ax,BAD_PFT_INDEX	; successful mapping?
	jne	successful_map		; yes.  deal with it.

; Mapfont has failed.  clean up and error exit

	jmp	FPF_error_exit

;-----------------------------------------------------------------------;
; Mapfont succeeded.  What about that device realized PFont?  First
; we need to unlock it.  If Mapfont found a GDI raster font or
; engine font that it liked better than the device's font, throw
; away the device font.  If the device font was chosen, set it
; up for the return to caller.
;-----------------------------------------------------------------------;

public	successful_map
successful_map:
	cmp	newPFontIndex,DEVICE_FONT ; did we choose device?
	jz	device_font_was_chosen	  ; yes.

	cCall	LoseDeviceFont		; free up device font
	jmps	no_device_realized_font	; pretend like never happened

device_font_was_chosen:
	cCall	GlobalUnlock,<hDevPFont> ; don't need it locked

	mov	ax,hDevPFont
final_font_processing_10:
	les	bx,lphPFont
	mov	es:[bx],ax		; return device's PFont
	jmps	final_font_processing

; when we get to this point any device realized font (if it ever existed)
;  has been de-allocated.

public	no_device_realized_font
no_device_realized_font:
	cmp	newPFontIndex, ENGINE_FONT	;is it a scalable font?
	jne	no_engine_realized_font
	mov	ax, dx				;AX: handle to EFont
ifdef	IDEBUG
	or	dx, dx
	jnz	@F
	int	3				;something went very wrong
@@:
endif
	jmps	final_font_processing_10	;yes.  just patch up FPInstT

; We chose a GDI raster font, or a derivative.	It's
;  time to load it up.

no_engine_realized_font:
	les	si,lpFontEntry
	cmp	es:[si].PF_Handle,0	; is font already loaded
	jne	pfont_already_loaded

; we don't have the font yet.  load it up.  this will also set
; the corresponding PFont table handle.

	push	es
	cCall	LoadPFont,<newPFontIndex,pFTrans> ; load it!
	pop	es
	or	ax,ax
	jnz	@F			; unable to load.  bag out.
	jmp	FPF_error_exit
@@:

pfont_already_loaded:
	inc	es:[si].Use_Count	; one more user of this font

	push	ds
	lds	bx,lphPFont
	mov	ax,es:[si].PF_Handle
	mov	ds:[bx],ax		; return the handle
	pop	ds

; increment the resource's count.  this would be either the current 
; font's resource, or, if the font is synthesized, the base font's 
; resource.
	
	mov	ax,es:[si].ResHandle
	or	ax,ax			; is this a synthesized font?
	jnz	got_resource_handle

; this assumes that MapFont will never synthesize from a synth'ed font

	mov	ax,SIZE PFont
	mul	es:[si].ResIndex	; index of base font

; assume global block starts at 0 offset

	mov	bx,ax			; ES:BX --> base font
	mov	ax,es:[bx].ResHandle

got_resource_handle:
	cCall	<far ptr FontResourceIndex>,<ax> ; get resource index

; increment the resource's use count
; AX = font's resource index

decent_font_index:
	mov	bx,Res_Table
	LMHtoP	bx			; BX --> resource table
	mov	dx,SIZE FontRes
	mul	dx
	add	bx,ax			; BX --> found font's resource
	inc	[bx].rtUse_Count	; one more user...

;-----------------------------------------------------------------------;
; the font is all ready, now add a new instance to the instance list
;-----------------------------------------------------------------------;

final_font_processing:
	mov	di,PF_Inst_Tab
	LMHtoP	di			; DI --> instance table

	push	ds
	pop	es			; ES:DI --> instance table
	assumes	es,data
	
	mov	ax,Num_PF_Instances
	dec	ax			; zero-base the index
	mov	dx,SIZE PFInst
	mul	dx

	add	di,ax			; ES:DI --> new instance entry

	mov	si,pDC			; DS:SI-->DC
	mov	ax,dwDeviceObjCount.off
	stosw				;ID for Pdevice selected into DC
	mov	ax,dwDeviceObjCount.sel
	stosw				; object count for device
	.errnz	PDeviceObjCount
	add	si,WindowExtX
	movsw				; window X extent of DC
	.errnz	WndExtX - PDeviceObjCount - 4

	movsw				; window Y extent of DC
	.errnz	WndExtY - WndExtX - 2
	.errnz	WindowExtY - WindowExtX - 2

	add	si,ViewportExtX - WindowExtY - 2
	movsw				; viewport X extent of DC
	.errnz	VprtExtX - WndExtY - 2

	movsw				; viewport Y extent of DC
	.errnz	VprtExtY - VprtExtX - 2
	.errnz	ViewportExtY - ViewportExtX - 2

	mov	ax,dwLogFontObjCount.off
	stosw
	mov	ax,dwLogFontObjCount.sel
	stosw				; object count for font
	.errnz	LogFontObjCount - VprtExtY - 2

	xor	ax,ax			; !!!EMS stuff that should die!!!
	stosw				; creator's PID
	.errnz	ProcID_Handle - LogFontObjCount - 4

	push	ds
	lds	si,lphPFont
	assumes	es,nothing
	movsw				; PFont handle of font
	.errnz	PFont_Handle - ProcID_Handle - 2
	pop	ds

	mov	ax,hFTrans
	stosw				; handle to the transform
	.errnz	FTrans_Handle - PFont_Handle - 2

	mov	ax,newPFontIndex
	stosw				; font's PFont table index	
	.errnz	PFont_Index - FTrans_Handle - 2

; if device font, remember the LDevice for eventual deletion

	mov	bx,pDC			; DS:SI-->DC
	cmp	ax,DEVICE_FONT
	mov	ax,0			; don't change flags
	jnz	@F
	mov	ax,[bx].hLDevice	; get font's LDevice
@@:	stosw
	.errnz	LogDev_Handle-PFont_Index-2

	jnz	@F
	mov	ax,[bx].hPDevice	; get font's PDevice
@@:	stosw
	.errnz	PhysDev_Handle-LogDev_Handle-2

;-----------------------------------------------------------------------;
; final cleanup before exit
;-----------------------------------------------------------------------;

	mov	bx,hDC
	LUnlock	bx
	mov	bx,hFTrans
	LUnlock	bx			; unlock the font transform
	les	si,lphFTrans
	mov	es:[si],bx		; return handle to transform
	mov	ax,newPFontIndex	; return the found font's index
	jmps	FPF_exit

FPF_error_exit:
	cCall	LoseDeviceFont		; be rid of device-realized font
	mov	bx,hDC
	LUnlock	bx
	mov	bx,hFTrans
	LUnlock	bx
	cCall	LocalFree,<bx>
	dec	Num_PF_Instances	; error.  didn't really add instance

FPF_error_exit_0:
	mov	ax,BAD_PFT_INDEX	; error return

FPF_exit:
	push	ax
	cmp	hRealDevPFont,0 	; did real device realize a font?
	jz	@F
	cCall	LoseRealDeviceFont	; be rid of real device-realized font
@@:	mov	ax,aTempAtom		; is there a temp atom to delete?
	or	ax,ax
	jz	@F
	cCall	GDIDeleteAtom,<ax>	;  yes, delete it
@@:	pop	ax
	mov	bx,PF_Inst_Tab
	LLock	bx			; restore locked situation
	mov	[hCurrentDC],0		; LinS
cEnd

;-----------------------------------------------------------------------;
; short_circuit
;
; This routine basically will find exact matches to fonts
; much faster than the 3.0 font mapper. It also implements
; the ability to mediate facename conflicts. Three new
; lfOutPrecision values are used, OUT_TT_PRECIS,
; OUT_RASTER_PRECIS, and OUT_DEVICE_PRECIS. If OUT_TT_PRECIS
; is passed in in the logical font then *only* a TrueType
; font will be returned, *even if* a device or raster font
; has the requested name and the returned TrueType font does
; not. OUT_RASTER_PRECIS and OUT_DEVICE_PRECIS are not so
; powerful, they are only tie breakers in the case of both
; raster and device fonts being exact matches. It is expected
; that apps will only use the last two flags if doing their
; own font enumeration, which is why it is ignored for
; substituted names.
;
; Entry: 	
;	uses frame variables from above
;
; Returns: 	
;	AX = 0 no sparks due to a short, drop through to mapper
;
; Error Returns: 
;	AX = 0
;	   = 1 raster wins ES:DI => pfont entry
;	   = 2 device font wins
;	   = 3 TT font wins
;
; Registers Destroyed:
;
; Registers Preserved: SI,DI
;
; History:
;  Wed 25-Dec-1991 12:12:07  -by-  David N. Weise  [davidw]
; Added the check for orientation and escapement. The 3.0 fontfit
; does not take this into consideration! This means that if bitmap
; and TT matched on all other criteria then the bitmap would be
; picked, although the TT would be the right pick because it can
; rotate. So this is fixed, but if an app uses a raster facename
; with non-zero escapement and orientation it will get that
; raster, even though a TT with a different name is probably
; the right thing to do.
;
;  Mon 21-Oct-1991 23:18:48  -by-  David N. Weise  [davidw]
; Beefing it up to fix reported bugs. This routine really
;  shouldn't be using the stack frame of the caller, but
;  hey, no time to think about form. It could also be a bit
;  faster if there were a data structure to get directly to
;  a font entry from the name atom. Oh well.
;
;  Thu 03-Oct-1991 09:43:40  -by-  David N. Weise  [davidw]
; Wrote it!
;-----------------------------------------------------------------------;

FSC_DEVICE		equ	01h
FSC_TT			equ	02h
FSC_RASTER		equ	04h
FSC_ASCARI		equ	08h

NUM_TECHNOLOGIES	equ	4

FSC_SUBST_SHIFT 	equ	NUM_TECHNOLOGIES

FSC_DEVICE_SUBST	equ	FSC_DEVICE SHL FSC_SUBST_SHIFT
FSC_TT_SUBST		equ	FSC_TT	   SHL FSC_SUBST_SHIFT
FSC_RASTER_SUBST	equ	FSC_RASTER SHL FSC_SUBST_SHIFT
FSC_ASCARI_SUBST	equ	FSC_ASCARI SHL FSC_SUBST_SHIFT

FSC_THIS_SHIFT		equ	2 * NUM_TECHNOLOGIES

FSC_THIS_DEVICE_SUBST	equ	FSC_DEVICE SHL FSC_THIS_SHIFT
FSC_THIS_TT_SUBST	equ	FSC_TT	   SHL FSC_THIS_SHIFT
FSC_THIS_RASTER_SUBST	equ	FSC_RASTER SHL FSC_THIS_SHIFT
FSC_THIS_ASCARI_SUBST	equ	FSC_ASCARI SHL FSC_THIS_SHIFT

FSC_ASCARI_INFESTATION	equ	4000h
FSC_SOME_NAME_MATCHED	equ	8000h

	assumes ds,data
	assumes es,nothing

cProc	short_circuit,<PUBLIC,NEAR>

cBegin nogen

	xor	ax,ax			; assume no sparks
	test	wRasterizerEnabled,RASTERIZER_ENABLED
	jz	no_short_circuit
	mov	bx,[di].pPDeviceBlock
	test	[bx].PhysGDIINFO.dpText,TC_RA_ABLE
	jnz	@F
	test	[bx].PhysGDIINFO.dpCaps1,TC_TT_ABLE
	jz	no_short_circuit
@@:	cmp	wDontAskFontEngineFlag,ax
	jnz	no_short_circuit
	cmp	LocalLogFont.lfHeight,ax
	jz	no_short_circuit

	mov	di,pDC			; need for raster fonts
	mov	di,[di].hPDeviceBlock	;  aspect ratios must match
	LMHtoP	di			;  we sub small raster fonts
	mov	cx,[di].dpLogPixelsX	;  for TT fonts
	mov	DevResX,cx
	mov	dx,[di].dpLogPixelsY
	mov	DevResY,dx
	sub	cx,dx
	mov	SquarePixels,cx 	; device has square pixels?

	cmp	LocalLogFont.mlfOutPrecision,OUT_TT_ONLY_PRECIS
	jz	TT_it			;  yes, jump to find TT font
	test	bClipPrec,CLIP_EMBEDDED
	jnz	TT_it
	cmp	LocalLogFont.mlfFaceAtom,ax ; for compatibility
	jnz	short_circuit_it
;	 jz	 no_short_circuit
;	 cmp	 LocalLogFont.lfEscapement,ax
;	 jnz	 no_short_circuit
;	 cmp	 LocalLogFont.lfOrientation,ax
;	 jz	 short_circuit_it

no_short_circuit:
	jmp	sc_outta_here		; AX already 0

TT_it:	jmp	TT_font_p

short_circuit_it:

;-----------------------------------------------------------------------;
; First check to see if there is a raster font with the right name.
;-----------------------------------------------------------------------;

	cmp	aTempAtom,0		; did the facename already exist?
	jz	@F
	jmp	device_font_p
@@:	mov	ax,LocalLogFont.mlfFaceAtom
	mov	dx,LocalLogFont.mlfSubstAtom
	mov	cx,Num_Phys_Fonts
	les	si,lpPFont_Table
bark:	and	fshortcircuit,NOT FSC_THIS_RASTER_SUBST
	cmp	es:[si].FN_Index,ax	; CHECK NAME ...
	jz	@F
	cmp	es:[si].FN_Index,dx
	jnz	nrmy
	or	fshortcircuit,FSC_THIS_RASTER_SUBST ; mark as subst match
@@:	or	fshortcircuit,FSC_SOME_NAME_MATCHED
	cmp	es:[si].ResHandle,0
	jz	no_raster_match_yet	; no synthesized fonts
	mov	bl,LocalLogFont.lfCharSet ; CHARSET ...
	cmp	bl,DEFAULT_CHARSET
	jz	@F
	cmp	es:[si].CharSet,bl
	jnz	no_raster_match_yet
@@:	mov	bx,LocalLogFont.mlfHeight
	or	bx,bx
	jns	cell_height
	neg	bx
	add	bx,es:[si].InternalLeading
cell_height:
	cmp	es:[si].PixHeight,bx	;  RANK ...
nrmy:	jnz	no_raster_match_yet
	mov	bx,LocalLogFont.lfWidth
	or	bx,bx
	jz	@F
	cmp	es:[si].AvgWidth,bx
	jnz	no_raster_match_yet
@@:	cmp	LocalLogFont.lfItalic,0 ;  AND SERIAL ...
	jnz	no_raster_match_yet	; raster fonts can't be italic!
	mov	bx,LocalLogFont.lfWeight
	or	bx,bx
	.errnz	FW_DONTCARE
	jnz	@F
	mov	bx,FW_NORMAL
@@:	cmp	es:[si].Weight,bx	;  NUMBERS ...
	jnz	no_raster_match_yet

	mov	bx,es:[si].HorizRes
	sub	bx,es:[si].VertRes
	jnz	@F			; if font has square pixels
	cmp	bx,SquarePixels 	;  and target has square pixels
	jz	check_rotations 	;  then no need to check resolution

@@:	mov	bx,DevResX
	cmp	bx,es:[si].HorizRes
	jnz	no_raster_match_yet
	mov	bx,DevResY
	cmp	bx,es:[si].VertRes
	jnz	no_raster_match_yet

check_rotations:
	cmp	LocalLogFont.mlfEscapement,0
	jnz	no_raster_match_yet
	cmp	LocalLogFont.mlfOrientation,0
	jz	raster_match

no_raster_match_yet:
	add	si,SIZE PFont
	loop	a_ouu_gah
	jmp	device_font_p

a_ouu_gah:
	jmp	bark

raster_match:
	mov	bx,cx
	sub	bx,Num_Phys_fonts
	neg	bx
	mov	newRPFontIndex,bx
	mov	lpFontEntry.off,si
	mov	lpFontEntry.sel,es
	test	fshortcircuit,FSC_THIS_RASTER_SUBST ; was this an exact match?
	jz	@F				    ;
	or	fshortcircuit,FSC_RASTER_SUBST	    ;  no, keep looking
	jmp	no_raster_match_yet

@@:	and	fshortcircuit,NOT FSC_RASTER_SUBST  ;  yes, mark as real
	or	fshortcircuit,FSC_RASTER

;-----------------------------------------------------------------------;
; Now check to see if there is a device font with the right name.
;-----------------------------------------------------------------------;

device_font_p:
	les	di,lpDevPFont
	mov	ax,es
	or	ax,ax			; is there a device font?
	jnz	@F
	jmp	no_device_match
@@:	or	fshortcircuit,FSC_DEVICE ; assume match
	lea	cx,LocalLogFont.lfFaceName
	mov	bx,es:[di].dfFace.off
	push	es
	cCall	lstrcmpi,<ss,cx, es,bx> ; CHECK NAME ...
	pop	es
	or	ax,ax
	jz	@F

	xor	fshortcircuit,FSC_DEVICE or FSC_DEVICE_SUBST ; assume subst
	mov	dx,LocalLogFont.mlfSubstAtom		     ;	match
	or	dx,dx
	jz	no_device_match
	lea	si,LocalSubstName
	push	es
	cCall	GDIGetAtomName,<dx,ss,si,LF_TT_FACESIZE>
	pop	es
	mov	bx,es:[di].dfFace.off
	push	es
	cCall	lstrcmpi,<ss,si, es,bx> ; CHECK SUBST NAME ...
	pop	es
	or	ax,ax
	jz	@F
	jmp	no_device_match

@@:	or	fshortcircuit,FSC_SOME_NAME_MATCHED
	mov	al,LocalLogFont.lfCharSet ; CHARSET ...
	cmp	al,DEFAULT_CHARSET
	jz	@F
	mov	dx,LocalLogFont.mlfFaceAtom	; bug fix ignore charset for ZD
	cmp	dx,ZapfDingbats_atom
	jz	@F
	cmp	dx,Zapf_Dingbats_atom
	jz	@F
	cmp	es:[di].dfCharSet,al
	jnz	no_device_match
@@:	mov	ax,LocalLogFont.mlfHeight
	or	ax,ax
	jns	cell_height_1
	neg	ax
	add	ax,es:[di].dfInternalLeading
cell_height_1:
	mov	di,pFTrans
	cmp	[di].ftHeight,ax	;  RANK ...
	jnz	no_device_match
	mov	al,LocalLogFont.lfItalic
	xor	al,[di].ftItalic	;  AND SERIAL
	jnz	no_device_match
	mov	ax,LocalLogFont.lfWeight
	or	ax,ax
	.errnz	FW_DONTCARE
	jnz	@F
	mov	ax,FW_NORMAL
@@:	cmp	[di].ftWeight,ax	;  NUMBERS ...
	jz	real_device_font_p

no_device_match:
	and	fshortcircuit,NOT (FSC_DEVICE or FSC_DEVICE_SUBST)


;-----------------------------------------------------------------------;
; Now check to see if there is a real device font with the right name.
;-----------------------------------------------------------------------;

real_device_font_p:
	mov	ax,fshortcircuit
	test	ax,FSC_ASCARI_INFESTATION
	jnz	@F
	jmp	TT_font_p
@@:	mov	bx,ax
	and	bx,FSC_DEVICE or FSC_DEVICE_SUBST
	shl	bx,3
	.errnz	FSC_ASCARI - (FSC_DEVICE SHL 3)
	or	ax,bx
	and	ax,NOT (FSC_DEVICE OR FSC_DEVICE_SUBST)
	mov	fshortcircuit,ax

	les	di,lpRealDevPFont
	mov	ax,es
	or	ax,ax			; is there a real device font?
	jnz	@F
	jmp	no_real_device_match
@@:	or	fshortcircuit,FSC_DEVICE ; assume match
	lea	cx,LocalLogFont.lfFaceName
	mov	bx,es:[di].dfFace.off
	push	es
	cCall	lstrcmpi,<ss,cx, es,bx> ; CHECK NAME ...
	pop	es
	or	ax,ax
	jz	@F

	xor	fshortcircuit,FSC_DEVICE or FSC_DEVICE_SUBST ; assume subst
	mov	dx,LocalLogFont.mlfSubstAtom		     ;	match
	or	dx,dx
	jz	no_real_device_match
	lea	si,LocalSubstName
	push	es
	cCall	GDIGetAtomName,<dx,ss,si,LF_TT_FACESIZE>
	pop	es
	mov	bx,es:[di].dfFace.off
	push	es
	cCall	lstrcmpi,<ss,si, es,bx> ; CHECK SUBST NAME ...
	pop	es
	or	ax,ax
	jz	@F
	jmp	no_real_device_match

@@:	or	fshortcircuit,FSC_SOME_NAME_MATCHED
	mov	al,LocalLogFont.lfCharSet ; CHARSET ...
	cmp	al,DEFAULT_CHARSET
	jz	@F
	mov	dx,LocalLogFont.mlfFaceAtom	; bug fix ignore charset for ZD
	cmp	dx,ZapfDingbats_atom
	jz	@F
	cmp	dx,Zapf_Dingbats_atom
	jz	@F
	cmp	es:[di].dfCharSet,al
	jnz	no_real_device_match
@@:	mov	ax,LocalLogFont.mlfHeight
	or	ax,ax
	jns	cell_height_2
	neg	ax
	add	ax,es:[di].dfInternalLeading
cell_height_2:
	mov	di,pFTrans
	cmp	[di].ftHeight,ax	;  RANK ...
	jnz	no_real_device_match
	mov	al,LocalLogFont.lfItalic
	xor	al,[di].ftItalic	;  AND SERIAL
	jnz	no_real_device_match
	mov	ax,LocalLogFont.lfWeight
	or	ax,ax
	.errnz	FW_DONTCARE
	jnz	@F
	mov	ax,FW_NORMAL
@@:	cmp	[di].ftWeight,ax	;  NUMBERS ...
	jz	TT_font_p

no_real_device_match:
	and	fshortcircuit,NOT (FSC_DEVICE or FSC_DEVICE_SUBST)

;-----------------------------------------------------------------------;
; Now check to see if there is a TT font with the right name.
;-----------------------------------------------------------------------;

TT_font_p:
	push	ds
	mov	ds,hEngineHeap		; handle to FE data base
	assumes ds, nothing
	cmp	aTempAtom,0		; did the facename already exist?
	jnz	no_TT_match
@@:	mov	ax,LocalLogFont.mlfFaceAtom
	mov	dx,LocalLogFont.mlfSubstAtom
	mov	cx,ds:[efhNumEntries]	; CX = # of TT fonts installed
	jcxz	no_TT_match		; don't scan FE if there are no fonts
	mov	si,SIZE EFontFEHeader	; DS:BX-->1st entry in FE data base

	mov	nCount,1		;want one based index
meow:	and	fshortcircuit,NOT FSC_THIS_TT_SUBST
	cmp	[si].efbSizeEM,0	; is this a valid entry?
	jz	invalid_TT_entry

	mov	bx,[si].efbType 	; embedded bits must match
	mov	bh,bClipPrec
	and	bx,(CLIP_EMBEDDED SHL 8) OR PF_ENCAPSULATED
	xor	bl,bh
	jnz	no_TT_match_yet
	or	bh,bh			; did they want embedded?
	jz	@F
	mov	bx,hCurTask
	cmp	[si].efbPixWidth,bx	; tasks must match
	jnz	no_TT_match_yet
@@:

	cmp	ax,[si].efbFamilyAtom	; CHECK NAME ...
	jz	@F
	cmp	dx,[si].efbFamilyAtom	; CHECK NAME ...
	jnz	no_TT_match_yet
	or	fshortcircuit,FSC_THIS_TT_SUBST ; mark as subst match
@@:	or	fshortcircuit,FSC_SOME_NAME_MATCHED
	mov	bl,LocalLogFont.lfCharSet ; CHARSET ...
	cmp	bl,DEFAULT_CHARSET
	jz	@F
	cmp	[si].efbCharSet,bl
	jnz	no_TT_match_yet
@@:
	mov	bl,LocalLogFont.lfItalic; height matches by default!
	xor	bl,[si].efbItalic	;  AND SERIAL
	jnz	no_TT_match_yet

	mov	bx,LocalLogFont.lfWeight
	or	bx,bx
	.errnz	FW_DONTCARE
	jnz	@F
	mov	bx,FW_NORMAL
@@:	cmp	[si].efbWeight,bx	;  NUMBERS ...
	jz	TT_match
no_TT_match_yet:
	add	si,SIZE EFontBasicData	; get next font
	inc	nCount			;bump up to next entry
	loop	meow
no_TT_match:
	pop	ds
	assumes ds,data
	jmps	use_your_kopf

invalid_TT_entry:			; efhNumEntries is NOT number of
	inc	cx			;  entries in the TT table!
	jmps	no_TT_match_yet

TT_match:
	mov	bx,nCount
	mov	newTPFontIndex,bx
	mov	bl,[si].efbPitchAndFamily
	mov	TTpf,bl
	mov	bl,[si].efbCharSet
	mov	TTcharset,bl
	test	fshortcircuit,FSC_THIS_TT_SUBST ; was this an exact match?
	jz	@F				;
	or	fshortcircuit,FSC_TT_SUBST	;  no, keep looking
	jmps	no_TT_match_yet

@@:	and	fshortcircuit,NOT FSC_TT_SUBST	;  yes, mark as real
	or	fshortcircuit,FSC_TT
	pop	ds
	jmps	use_your_kopf

;-----------------------------------------------------------------------;
; we now know what matches and what doesn't match,
; figure out what to pick!
;-----------------------------------------------------------------------;

pick_a_font equ this word		;  ASCARI RASTER  TT  DEVICE

	dw	pick_your_friends	;
	dw	pick_device		;			 x
	dw	pick_TT 		;		   x
	dw	pick_TT_or_device	;		   x	 x
	dw	pick_raster		;	    x
	dw	pick_raster_or_device	;	    x		 x
	dw	pick_raster_or_TT	;	    x	   x
	dw	pick_r_or_TT_or_d	;	    x	   x	 x

	dw	pick_device		;    x
	dw	pick_device		;    x			 x
	dw	pick_TT 		;    x		   x
	dw	pick_TT_or_device	;    x		   x	 x
	dw	pick_raster_or_device	;    x	    x
	dw	pick_raster_or_device	;    x	    x		 x
	dw	pick_raster_or_TT	;    x	    x	   x
	dw	pick_r_or_TT_or_d	;    x	    x	   x	 x

pick_a_subst_font equ this word 	;  ASCARI RASTER  TT  DEVICE

	dw	pick_your_nose		;
	dw	pick_device		;			 x
	dw	pick_TT 		;		   x
	dw	pick_TT 		;		   x	 x
	dw	pick_raster		;	    x
	dw	pick_device		;	    x		 x
	dw	pick_TT 		;	    x	   x
	dw	pick_TT 		;	    x	   x	 x

	dw	pick_device		;    x
	dw	pick_device		;    x			 x
	dw	pick_TT 		;    x		   x
	dw	pick_TT 		;    x		   x	 x
	dw	pick_device		;    x	    x
	dw	pick_device		;    x	    x		 x
	dw	pick_TT 		;    x	    x	   x
	dw	pick_TT 		;    x	    x	   x	 x

public use_your_kopf
use_your_kopf:				; here to pick exact match
	mov	al,LocalLogFont.mlfOutPrecision
	mov	di,fshortcircuit
	and	di,0FFFFh SHR (16 - NUM_TECHNOLOGIES)
	shl	di,1
	jmp	pick_a_font[di]

pick_your_friends:			; here to pick a substituted name
	mov	di,fshortcircuit
	shr	di,FSC_SUBST_SHIFT
	and	di,0FFFFh SHR (16 - NUM_TECHNOLOGIES)
	shl	di,1
	jmp	pick_a_subst_font[di]

pick_your_nose: 			; here to default to a TrueType font
	test	fshortcircuit,FSC_SOME_NAME_MATCHED
	jz	no_name

	xor	ax,ax			; let the full font mapper decide
	jmp	sc_outta_here

;-----------------------------------------------------------------------;
; if here then there is no name match anywhere
;  if requested font height =< 11 force the small fonts
;  else force a truetype font
;-----------------------------------------------------------------------;

no_name:
	xor	cx,cx
	mov	cl,LocalLogFont.lfCharSet
	mov	ax,LocalLogFont.mlfHeight
	cmp	LocalLogFont.mlfEscapement,0
	jnz	force_TT

	cmp	ax,11			; small font requested?
	jbe	@F
	cmp	ax,-10
	jb	force_TT
@@:	cmp	cl,DEFAULT_CHARSET
	jz	@F
	or	cl,cl
	.errnz	ANSI_CHARSET
	jnz	no_mind_gold
@@:	mov	cl,LocalLogFont.lfPitchandFamily
	and	cl,FF_MASK
	mov	bx,DevResX
	mov	dx,DevResY
	cmp	cl,FF_SWISS
	jz	try_swiss
	mov	ax,SmallSerif_atom
	call	find_named_raster
	jcxz	try_swiss
	jmps	lets_get_small

try_swiss:
	mov	ax,SmallSan_atom
	call	find_named_raster
	jcxz	no_mind_gold

lets_get_small:
	mov	newRPFontIndex,cx
	mov	lpFontEntry.off,si
	mov	lpFontEntry.sel,es
	jmp	pick_raster

force_TT:
	cmp	cl,DEFAULT_CHARSET
	jz	@F
	cmp	cl,ANSI_CHARSET
	jnz	no_mind_gold
@@:	mov	cl,LocalLogFont.lfPitchandFamily
	mov	bx,LocalLogFont.lfWeight
	mov	dl,LocalLogFont.lfItalic
	mov	ax,Courier_atom
	test	cl,FIXED_PITCH
	jnz	@F
	shr	cl,4
	mov	ax,TNR_atom
	jcxz	@F
	.errnz	FF_DONTCARE
	dec	cl
	jz	@F
	.errnz	FF_ROMAN - 10h
	mov	ax,Arial_atom
	dec	cl
	jz	@F
	.errnz	FF_SWISS - 20h
	mov	ax,Courier_atom
	dec	cl
	jnz	no_mind_gold		; for script and modern let full decide
	.errnz	FF_MODERN - 30h

@@:	call	find_named_TT
	mov	newTPFontIndex,cx
	jcxz	no_mind_gold
	jmp	pick_TT

no_mind_gold:
	xor	ax,ax			; let the full font mapper decide
	jmp	sc_outta_here

pick_raster_or_device:
	cmp	al,OUT_RASTER_PRECIS
	jz	pick_raster
	jmp	pick_device		; for compatibility default to device

pick_raster_or_TT:
	test	wRasterizerEnabled,TTF_COLLISION_TO_TT
	jnz	pickTT
	cmp	al,OUT_TT_PRECIS
	jz	pickTT
	jmps	pick_raster		; for compatibility default to raster

pick_TT_or_device:
	test	wRasterizerEnabled,TTF_COLLISION_TO_TT
	jnz	pickTT
	cmp	al,OUT_TT_PRECIS
	jz	pickTT
	jmp	pick_device		; for compatibility default to device

pick_r_or_TT_or_d:
	test	wRasterizerEnabled,TTF_COLLISION_TO_TT
	jnz	pickTT
	cmp	al,OUT_RASTER_PRECIS
	jz	pick_raster
	cmp	al,OUT_TT_PRECIS
	jz	pickTT
	jmp	pick_device		; for compatibility default to device

pickTT: jmp	pick_TT

pick_raster:

;-----------------------------------------------------------------------;
; setup the font transform (I HATE THE WAY FONTS WORK IN WINDOWS!!!)
;-----------------------------------------------------------------------;

	mov	ax,newRPFontIndex
	mov	newPFontIndex,ax
	les	di,lpFontEntry
	mov	bx,pFTrans
	mov	ax,es:[di].PixHeight
	mov	[bx].ftHeight,ax
	mov	ax,es:[di].AvgWidth
	mov	[bx].ftWidth,ax
	mov	[bx].ftEscapement,0
	mov	[bx].ftOrientation,0
	mov	ax,es:[di].Weight
	mov	[bx].ftWeight,ax
	xor	dx,dx
	mov	dl,LocalLogFont.mlfItalic	; due to small font subst
	mov	[bx].ftItalic,dl		;  must pay attention to italic
	mov	ax,word ptr LocalLogFont.mlfUnderline
	mov	word ptr [bx].ftUnderline,ax
	.errnz	mlfStrikeOut - mlfUnderLine - 1
	.errnz	ftStrikeOut - ftUnderLine - 1
	or	dl,dl
	jz	@F
	mov	dx,TC_IA_ABLE
@@:	mov	[bx].ftAccelerator,dx
	or	al,al
	jz	@F
	or	[bx].ftAccelerator,TC_UA_ABLE	; need to simulate underline
@@:	or	ah,ah
	jz	@F
	or	[bx].ftAccelerator,TC_SO_ABLE	; need to simulate strikeout
@@:	or	dx,dx
	jz	@F
	mov	dx,es:[di].PixHeight		; overhang = (PixHeight-1)/2
	dec	dx
	shr	dx,1
@@:	mov	[bx].ftOverhang,dx
	cmp	[bx].ftHeight,11		; due to small font subst must
	jnz	@F				;  pay attenttion to weight
	cmp	LocalLogFont.mlfWeight,(FW_BOLD + FW_NORMAL)/2
	jb	@F
	or	[bx].ftAccelerator,TC_EA_DOUBLE
	add	[bx].ftWeight,(FW_BOLD - FW_NORMAL)
	inc	[bx].ftOverhang
@@:	jmp	sc_gotta_font

pick_device:
	mov	newPFontIndex,DEVICE_FONT
	jmp	sc_gotta_font

pick_TT:
	cmp	LocalLogFont.mlfEscapement,0
	jnz	pick_TT_still
	cmp	LocalLogFont.mlfWidth,0
	jnz	pick_TT_still
	mov	ax,LocalLogFont.mlfHeight
	cmp	TTcharset,ANSI_CHARSET
	jnz	@F

check_pitch:
	test	TTpf,PF_VARIABLE_PITCH	; (TTpf not set in one path
	jnz	there			;  but that's ok)
@@:	cmp	ax,2			; i wish we had small fixed
	jg	pick_TT_still		;  pitched fonts!
	cmp	ax,-2
	jge	@F
	jmps	pick_TT_still

there:	cmp	ax,11			; if the requested size is
	jbe	@F			;  too small for legible fonts
	cmp	ax,-10			;  we force small fonts!
	jb	pick_TT_still
@@:	jmp	no_name

pick_TT_still:
	push	newTPFontIndex		; FEIndex
	push	ax			; near ptr to mapper weights
	push	ds			; far ptr to font X form to fill
	push	pFTrans
	xor	ax,ax
	push	ax			; far ptr to output object (NULL)
	push	ax
	push	ax			; mapped font penalty bias (ignored)
	push	ax
	lea	bx,LocalLogFont 	; near ptr to maplogfont
	push	bx
	lea	bx,wRetVal		; SS:AX->return value for this function
	push	bx
	push	ax			; fit value (ignored)
	push	ax
	push	pDC
	cCall	MapScalableFont
	cmp	wRetVal,ENGINE_FONT	; DX = handle to engine realized font
	jz	@F
	xor	ax,ax
	jmps	sc_outta_here

;-----------------------------------------------------------------------;
; setup the font transform (I HATE THE WAY FONTS WORK IN WINDOWS!!!)
;-----------------------------------------------------------------------;

@@:	mov	newPFontIndex,ENGINE_FONT
	mov	bx,pFTrans
	mov	ax,LocalLogFont.mlfEscapement
	mov	[bx].ftEscapement,ax
	mov	ax,LocalLogFont.mlfOrientation
	mov	[bx].ftOrientation,ax
	mov	ax,es:[di].Weight
	mov	[bx].ftWeight,ax
	mov	al,es:[di].Italic
	mov	[bx].ftItalic,al
	mov	ax,word ptr LocalLogFont.mlfUnderline
	mov	word ptr [bx].ftUnderline,ax
	.errnz	mlfStrikeOut - mlfUnderLine - 1
	.errnz	ftStrikeOut - ftUnderLine - 1
	mov	[bx].ftAccelerator,0
	or	al,al
	jz	@F
	or	[bx].ftAccelerator,TC_UA_ABLE	; need to simulate underline
@@:	or	ah,ah
	jz	@F
	or	[bx].ftAccelerator,TC_SO_ABLE	; need to simulate strikeout
@@:	mov	[bx].ftOverhang,0

sc_gotta_font:
	mov	ax,1

sc_outta_here:
	ret

cEnd nogen


;-------------------------Private_Routine-------------------------------;
; LoseDeviceFont
;
; unrealize a device font that was not used.
; unlock and free the handle, too.
;
; code uses frame variables from above
;
; Returns: 	
;
; Error Returns: 
;
; Registers Destroyed: 
;
; Registers Preserved: 
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc LoseDeviceFont,<PUBLIC,NEAR>

cBegin nogen
	cmp	hDevPFont,0
	jz	ldf_exit

	push	dx
	mov	si,pDC
	les	bx,[si].lpPDevice
	push	es
	push	bx			; lpPdevice of DC

	push	-(OBJ_FONT-MIN_OBJ+1); OEM object id (neg -> delete)

	push	lpDevPFont.sel		; pass the PFont as both parameters
	push	lpDevPFont.off		; due to 3.0 bug

	push	lpDevPFont.sel
	push	lpDevPFont.off		; the device's font

	push	ds
	push	pFTrans 		; lpFTrans

	mov	bx,[si].pLDevice
	cCall	[bx].OEMRealizeO	; unrealize the font, Mr. Device

	cCall	GlobalUnlock,<hDevPFont>
	cCall	GlobalFree,<hDevPFont>
	mov	hDevPFont,0
	pop	dx
ldf_exit:
	ret

cEnd nogen

;-------------------------Private_Routine-------------------------------;
; LoseRealDeviceFont
;
; unrealize a real device font that was not used.
; unlock and free the handle, too.
;
; code uses frame variables from above
;
; Returns: 	
;
; Error Returns: 
;
; Registers Destroyed: 
;
; Registers Preserved: 
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc LoseRealDeviceFont,<PUBLIC,NEAR>

cBegin nogen
	mov	si,pDC
	les	bx,[si].lpPDevice
	push	es
	push	bx			; lpPdevice of DC

	push	-(OBJ_FONT-MIN_OBJ+1); OEM object id (neg -> delete)

	push	lpRealDevPFont.sel	; pass the PFont as both parameters
	push	lpRealDevPFont.off	; due to 3.0 bug

	push	lpRealDevPFont.sel
	push	lpRealDevPFont.off	; the device's font

	lea	bx,LocalFTrans
	push	ss
	push	bx			; lpFTrans

	mov	bx,[si].pLDevice
	cCall	[bx].RealOEMRealizeO	; unrealize the font, Mr. Device

	cCall	GlobalUnlock,<hRealDevPFont>
	cCall	GlobalFree,<hRealDevPFont>
	ret

cEnd nogen

;-----------------------------------------------------------------------;
; find_named_TT
;
;
; Entry:
;	AX = atom of name we wish to find
;	BX = weight
;	DL = italic
;
; Returns:
;	CX = efh index
;
; Registers Destroyed:
;
; History:
;  Wed 23-Oct-1991 21:04:20  -by-  David N. Weise  [davidw]
; Wrote it!
;-----------------------------------------------------------------------;

	assumes ds,data
	assumes es,nothing

cProc	find_named_TT,<PUBLIC,NEAR>

cBegin
	push	ds
	mov	ds,hEngineHeap		; handle to FE data base
	assumes ds,nothing
	mov	cx,ds:[efhNumEntries]	; CX = # of TT fonts installed
	jcxz	no_named_TT_match	; don't scan FE if there are no fonts
	mov	si,SIZE EFontFEHeader	; DS:SI-->1st entry in FE data base

oink:	cmp	[si].efbSizeEM,0	; is this a valid entry?
	jz	invalid_named_TT_entry

	cmp	ax,[si].efbFamilyAtom	; CHECK NAME ...
	jnz	no_named_TT_match_yet

	mov	dh,dl			; CHECK ITALIC
	xor	dh,[si].efbItalic
	jnz	no_named_TT_match_yet

	cmp	[si].efbWeight,bx	; CHECK WEIGHT
	jz	named_TT_match

no_named_TT_match_yet:
	add	si,SIZE EFontBasicData	; get next font
	loop	oink
	jmps	no_named_TT_match

invalid_named_TT_entry: 		; efhNumEntries is NOT number of
	inc	cx			;  entries in the TT table!
	jmp	no_named_TT_match_yet

named_TT_match:
	sub	cx,ds:[efhNumEntries]
	neg	cx
	inc	cx			; make it 1-based so jcxz will work!
no_named_TT_match:
	pop	ds
cEnd

;-----------------------------------------------------------------------;
; find_named_raster
;
;
; Entry:
;	AX = atom of name we wish to find
;	BX = device X resolution
;	DX = device Y resolution
;
; Returns:
;	CX = pFont_Table index
;
; Registers Destroyed:
;	DI,SI
;
; History:
;  Mon 28-Oct-1991 21:45:39  -by-  David N. Weise  [davidw]
; Wrote it!
;-----------------------------------------------------------------------;

	assumes ds,data
	assumes es,nothing

cProc	find_named_raster,<PUBLIC,NEAR>

cBegin
	mov	cx,Num_Phys_Fonts
	les	si,lpPFont_Table
moo:	cmp	es:[si].FN_Index,ax	; CHECK NAME ...
	jnz	no_fnr_match_yet
	cmp	es:[si].ResHandle,0
	jz	no_fnr_match_yet     ; no synthesized fonts
	mov	di,LocalLogFont.mlfHeight
	or	di,di
	jns	fnr_cell_height
	neg	di
	add	di,es:[si].InternalLeading
fnr_cell_height:
	cmp	es:[si].PixHeight,di	;  RANK ...
	jnz	no_fnr_match_yet

	cmp	bx,es:[si].HorizRes	; check device resolutions
	jnz	no_fnr_match_yet
	cmp	dx,es:[si].VertRes
	jz	fnr_match

no_fnr_match_yet:
	add	si,SIZE PFont
	loop	moo
	jmps	fnr_exit

fnr_match:
	sub	cx,Num_Phys_fonts
	neg	cx

fnr_exit:

cEnd


;--------------------------Public-Routine-------------------------------;
; FontResourceIndex
;
; Entry: 	
;
; Returns: 	
;		AX = index of the resource
;
; Error Returns: 
;		AX = -1		(RIPs, too...)
;
; Registers Destroyed: BX, CX
;
; Registers Preserved: 
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc   FontResourceIndex,<FAR,PUBLIC>
	
	ParmW	hResource

cBegin
	assumes	ds,data

	mov	ax,hResource
	mov	bx,Res_Table
	LMHtoP	bx

; walk through table, looking for resource handle.  note we are walking
; forward while counting backward

	mov	cx,Num_Resources	; this can't be 0

look_for_index_loop:
	cmp	ax,[bx].ResHandle	; is this the resource
	je	resource_index_found	; yes!  we found it

	add	bx,SIZE FontRes
	loop	look_for_index_loop

; not found.  bad news... this should NEVER happen

; Actually, now we can call this routine from RemoveFontResource and get
; passed in the handle of a module which has no fonts in it. In this case
; we really can fail. We will check for failure from FontResourceIndex 
; only when called from RemoveFontResource (DELFONT.ASM). In all the other
; cases where we call this routine, we will not check for failure, as it
; should never fail unless something is badly messed up earlier.
;
; Also, we will RIP only in debug mode
;
; -amitc- 11/05/91

;IFDEF	 DEBUG
;	 cCall	 FatalExit,<FONTFATALEXITCODE>	 ; We're hosed at this point
;ENDIF	 ;DEBUG

	mov	ax,-1			; error return.  resource not found
	jmps	FRI_exit

resource_index_found:
	mov	ax,Num_Resources
	sub	ax,cx			; return index

FRI_exit:
cEnd

sEnd	nres
end
