	title	Get PFont
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: getpfont.asm
;
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include	fontdefs.inc
	include	gdipfont.inc
	include	gdilfont.inc
	include gdidc.inc
	include	gdiinfo.inc
	include gdiobj.inc
	include gdifeng.inc
	include gdimem.inc
	.286p
	.list

	externFP GlobalAlloc
	externFP GlobalReAlloc
	externFP GlobalSize
	externFP GlobalLock
	externFP GlobalUnlock
	externFP GlobalFree
	externFP GlobalWire
	externFP GlobalUnWire
	externFP GlobalPageLock
	externFP GlobalFlags
	externFP LocalLock
	externFP LocalUnlock
	externFP LockResource

	externFP LoadPfont		; loadpfon.asm
	externFP FindPfont		; findpfon.asm
	externFP CleanupStockInst	; delfont.asm

	externFP MakePFont		;in FONTENG3.ASM
	externFP CleanPFI		;in FONTENG3.ASM
	externFP CleanEFT		;in FONTENG3.ASM
	externNP UpdateEFTNewFont	;in FONTENG3.ASM
	externNP UpdateEFTOldFont	;in FONTENG3.ASM

sBegin data

	externW  SystemFontIndex	; index of system font

	externW  Res_Table
	externW  PF_Inst_Tab
	externD  lpPFont_Table

	externW  Num_Resources
	externW  Num_Phys_Fonts
	externW  Num_PF_Instances


	externW  DeviceFontVersion ; 0200h => 2.0 fonts, 0300h => big fonts

	GlobalW  fSystemFontLoaded,0	; track first loading of system font

sEnd data

sBegin  code
assumes cs,code
assumes ds,data

;-------------------------Private-Routine-------------------------------;
; MakeBigFont
;
; Entry:	
;		hFont	-- handle to the font
;		ES	-- selector of font, currently
;
; Returns:
;		DX:AX --> font
;
; Error Returns:
;		DX = AX = 0
;
; Registers Destroyed: 
;
; Registers Preserved:
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	MakeBigFont,<FAR,PUBLIC>,<si,di,ds>

	ParmW	hFont
	ParmW	FontSel

	LocalW	oldSize
	LocalW	newSize
	LocalW	nNumChars

cBegin
	mov	es,FontSel
	mov	al,es:[0].fhLastChar
	sub	al,es:[0].fhFirstChar
	xor	ah,ah
	inc	ax
	inc	ax			; account for WaltM's NULL character
	mov	nNumChars,ax		; number of characters in file

	cCall	GlobalUnlock,<hFont>

; make font non-discardable for reallocation

	xor	ax,ax
	farptr	dwNULL,ax,ax
	cCall	GlobalReAlloc,<hFont,dwNULL,GMEM_MODIFY>

; calculate the growth

	cCall	GlobalSize,<hFont>
	mov	oldSize,ax

	mov	cx,nNumChars
	shl	cx,1
	add	ax,cx
	adc	dx,0			; we will need numchar more bytes

; make room for new font structure additions
;***************

	add	ax,(fsCharOffset-fsFlags)
	adc	dx,0

	mov	newSize,ax

; reallocate it to grow
	farptr	dwSize,dx,ax
	cCall	GlobalReAlloc,<hFont, dwSize, GMEM_MOVEABLE>
	or	ax,ax
	jnz	font_realloced
	jmp	BigFont_error

font_realloced:
ifdef IDEBUG
	cmp	ax,hFont
	je	realloc_ok

	int	3			; BAD news!!!  handle has changed
realloc_ok:
endif

; make font discardable again before locking

	xor	ax,ax
	farptr	dwNULL,ax,ax
	cCall	GlobalReAlloc,<hFont,dwNULL,GMEM_MODIFY+GMEM_DISCARDABLE>

	cCall	GlobalLock,<hFont>	; need to get possibly new location

	mov	ds,dx
	assumes	ds,nothing
	mov	es,dx

	mov	bx,fhType		; DS:BX --> DeviceFont

	mov	si,oldSize		; DS:SI --> end of old font
	mov	di,newSize		; ES:DI --> end of new font

	mov	cx,si
	sub	cx,fhType.dfCharOffset

	dec	si
	dec	si			; line things up for an std copy
	dec	di
	dec	di

	mov	ax,nNumChars
	shl	ax,2			; AX = size of char offset block
	sub	cx,ax			; CX = # bytes following offset block

; all copying is done with reversed direction

	std

; copy everything following the char offset block

	shr	cx,1
	rep	movsw
	rcl	cx,1
	rep	movsb

; convert into BIGFONT the offset table

	mov	cx,nNumChars
	mov	dx,cx
	shl	dx,1			; # bytes that we are bigger

;***************
	add	dx,(fsCharOffset-fsFlags)

bigefy_offsets_loop:
	xor	ax,ax			; high word of offset is 0
	stosw
	lodsw				; old offset
	add	ax,dx			; new offset is adjusted
	stosw
	movsw				; width stays the same
	loop	bigefy_offsets_loop

; add in the new font information
;***************
	
	mov	cx,((fsCharOffset-fsFlags)/2)
	xor	ax,ax
	rep	stosw
	mov	word ptr [di+2],FSF_PROPORTIONAL	; mark as proportional

; copy the rest of the stuff

	mov	cx,fhType.dfCharOffset
	shr	cx,1
	rep	movsw
	rcl	cx,1
	rep	movsb

	cld				; restore direction

; some offsets still need to be adjusted.

  	mov	ax,fhType.dfCharOffset
	cmp	ax,[bx].dfDevice.off	; (we know < 64K)
	jg	device_offset_ok

	add	[bx].dfDevice.off,dx	; end of offset table has moved

device_offset_ok:
	cmp	ax,[bx].dfFace.off	; (we know < 64K)
	ja	face_offset_ok

	add	[bx].dfFace.off,dx	; end of offset table has moved

face_offset_ok:
	add	[bx].dfBitsPointer.off,dx
	add	[bx].dfBitsOffset.off,dx

	mov	ds:[0].fhVersion,0300h	; mark as an official BIGFONT

; return the font to its discardable state of being

	mov	dx,ds
	xor	ax,ax			; DX:AX --> font for return
	jmps	BigFont_exit

BigFont_error:
	xor	ax,ax
	cwd				; zero out dx as well...

BigFont_exit:
cEnd

assumes	ds,data

;-------------------------Private-Routine-------------------------------;
; GetPFont
;
; Given a DC handle, sets up the proper physical font and font transform
; to match the selected logical font.
;
; First check the instance list for an already existing instance of the
; desired font.  if it's there, we are happy.  If not, FindPFont is used
; to make the desired font instance from scratch.
;
; Now, having a handle to the desired font, we lock it down and set up
; all the corresponding pointers in the DC structure (to the font and its
; transform and to the actual bits).  if the font was discarded, we 
; resurrect it.
;
; Entry:	
;
; Returns:
;		AX != 0
;
; Error Returns:
;		AX = 0
;
; Registers Destroyed: 
;
; Registers Preserved: SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc   GetPFont,<FAR,PUBLIC>,<si,di>

	parmW	hDC
	parmW	hOldLFont

	localW	hGotFont
	localW	hGotFontTrans
	localD	LFObjCount
	localD	DCObjCount
	localW	hOldPFont
	localW	iNewPFTIndex
	localB	fNewDCFlags2
	localW	pPFI
	localW	hPFnt
	localD	lpEFnt
cBegin
	mov	di,hDC
	LMHtoP	di			; DI --> DC
	mov	si,[di].hLFont
	LMHtoP	si			; SI --> logical font
	mov	dx,[si].ilFontHead.ilObjCount.hi
	mov	LFObjCount.hi,dx
	mov	dx,[si].ilFontHead.ilObjCount.lo
	mov	LFObjCount.lo,dx

; always use count of base DC, not that of memory DC

	mov	ax,[di].MrDCHead.ilObjCount.lo
	mov	cx,[di].MrDCHead.ilObjCount.hi
	test	[di].DCFlags,DCisMem	; is DC memory DC?
	jz	not_mem_dc
	dec	ax			; count of base is 1 less than mem
	sbb	cx,0
not_mem_dc:
	mov	DCObjCount.lo,ax
	mov	DCObjCount.hi,cx

	mov	bx,PF_Inst_Tab
	LLock	bx
	LMHtoP	bx			; BX --> instance list
	mov	pPFI, bx

	mov	cx,Num_PF_Instances
	jcxz	not_in_instance_list

;!!!! for future reference, we might want to think about re-arranging
;!!!! the instance structure to reduce size of comparison code...

check_instance_list_loop:
	cmp	dx,[bx].LogFontObjCount.lo
	jne	try_next_instance

	mov	ax,LFObjCount.hi
	cmp	ax,[bx].LogFontObjCount.hi
	jne	try_next_instance

	lea	si,[bx].WndExtX
	lodsw
	cmp	ax,[di].WindowExtX
	jne	try_next_instance

	lodsw
	cmp	ax,[di].WindowExtY
	.errnz	WndExtY - WndExtX - 2
	jne	try_next_instance

	lodsw
	cmp	ax,[di].ViewportExtX
	.errnz	VprtExtX - WndExtY - 2
	jne	try_next_instance

	lodsw
	cmp	ax,[di].ViewportExtY
	.errnz	VprtExtY - VprtExtX - 2
	jne	try_next_instance

	mov	ax,DCObjCount.lo
	cmp	ax,[bx].PDeviceObjCount.lo	; device's object count
	jne	try_next_instance
	mov	ax,DCObjCount.hi
	cmp	ax,[bx].PDeviceObjCount.hi
	jne	try_next_instance

	jmp	instance_found

try_next_instance:
	add	bx,SIZE PFInst
	loop	check_instance_list_loop

;-----------------------------------------------------------------------;
; we don't have an instance for this font.  yet.  so make one.
;-----------------------------------------------------------------------;

not_in_instance_list:
	sub	ax,ax			; ask FE as well
find_phys_font:
	push	ax			;"don't ask font engine" flag
	push	hDC
	
	push	DCObjCount.hi		; device's object count
	push	DCObjCount.lo

	push	LFObjCount.hi
	push	LFObjCount.lo		; logical font's object count

	lea	bx,hGotFont
	push	ss
	push	bx			; SS:BX --> hGotFont

	lea	bx,hGotFontTrans
	push	ss
	push	bx			; SS:BX --> hGotFontTrans

	push	0			; EMS stuff that should die!

; This will fill in hGotFont and hGotFontTrans.

	cCall	FindPFont		; find our font
	mov	si,ax			; SI = new PFont index
	sub	ax,BAD_PFT_INDEX	; did we succeed?
	je	exit_bad_like
	jmp	return_handle		; yes.	return handle

exit_bad_like:
	xor	ax,ax
	jmp	GPF_exit		; error return.  AX=0

EngineFontFailed:
	cCall	CleanEFT, <hGotFont>	;remove this EFont from EFT
	cCall	CleanPFI,<hGotFont,pPFI>;PF instance table and go realize a
	cCall	GlobalUnlock, <hGotFont>
	cCall	GlobalFree, <hGotFont>	;get rid of E-font and remove it from
	mov	ax, -1			;new font.  Don't ask FE in FindPFont!
	jmps	find_phys_font		;go find some other font.

public	CheckIfPFontLoaded
CheckIfPFontLoaded:
	cCall	GlobalLock, <hGotFont>	;DX:AX-->EFont object
	push	dx			;save ptr to EFont
	push	ax
	mov	lpEFnt.sel, dx
	mov	lpEFnt.off, ax
	mov	es, dx
	assumes es, nothing
	mov	bx, ax			;ES:BX-->EFont
	mov	ax, es:[bx].erhPFont
	mov	hPFnt, ax		;save handle to PFont for later
	cCall	GlobalFlags, <ax>
	test	ax, GMEM_DISCARDED	;is PFont still around?
	jz	PreparePFont		;PFont is okay

; Bad news:  the PFont for the Efont that is selected has been discarded and
; needs to get re-realized.

	cCall	GlobalFree, <hPFnt>	;free selector for PFont
	cCall	MakePFont		;returns handle to PFont in AX
	or	ax, ax			;did allocation of PFont succeed?
	jz	EngineFontFailed	;no. baaad news.
	mov	hPFnt, ax		;save handle to PFont locally
	cCall	GlobalUnlock, <ax>	;unlock PFont we just created
	push	lpEFnt.sel		;restore stack frame
	push	lpEFnt.off
	sub	ax, ax			;PFont is not discardable now.

PreparePFont:
	cCall	UpdateEFTNewFont, <hGotFont, lpEFnt, ax>
	pop	ax
	pop	dx			;DX:AX-->EFont
	jmp	font_fully_loaded

exit_bad_like_10:
	jmp	exit_bad_like

;-----------------------------------------------------------------------;
; we found our instance.  set up local variables with found info
;-----------------------------------------------------------------------;

instance_found:
	mov	ax,[bx].PFont_Handle
	mov	hGotFont,ax
	mov	ax,[bx].FTrans_Handle
	mov	hGotFontTrans,ax
	mov	si,[bx].PFont_Index

; At this point we have a handle to the font we were looking for.
; It's time to set it up in the DC.  But first, we must actually load
; it and make sure it has not been discarded. Device fonts cannot
; be discarded, it one has been that's an error. Non-synthesized
; raster fonts the LockResource will reload the font. If LockResource
; fails then the select fails and the font in the DC stays there.
; For a synthesized font we do the reloading ourselves.
;
; SI = PFont index of font

public	return_handle			;make public for debugging
return_handle:
	cmp	si,ENGINE_FONT		;if an engine font was selected make
	je	CheckIfPFontLoaded	;sure the corresponding PFont exists

	cCall	LockResource,<hGotFont>
	or	dx,dx			; did it succeed (AX always 0)
	jnz	font_fully_loaded	; yes.  party.

	cmp	si,DEVICE_FONT		; device fonts are not discardable
	je	exit_bad_like_10	; error.  AX=0 from lock

	mov	es,lpPFont_Table.sel

	mov	ax,SIZE PFont
	mul	si
	mov	bx,ax			; ES:BX --> corresponding pfont entry
	mov	ax,es:[bx].ResHandle

; if the font's ResHandle == 0, then it is synthesized and legitimately
; discarded.  else, error.

	or	ax,ax			; was the font synthesized?
	jnz	exit_bad_like_10	; no.  should not be discarded...

; legitimate font was discarded.  so reload it. this also means that 
; we need to update any instances that referred to the old font handle!

	mov	bx,hGotFontTrans
	cCall	LoadPFont,<si,[bx]>
	or	ax,ax
	jz	exit_bad_like_10	; loading failed.  can't get font.

; free the old hPFont, since it is no longer valid

	xchg	ax,hGotFont		; replace old with new
	push	ax			; we need to remember old one
	cCall	GlobalFree,<ax>
	pop	dx			; DX = old hGotFont

; go through instance list.  any instance that referenced the old 
; hGotFont should now reference the new.

	mov	bx,PF_Inst_Tab
	LMHtoP	bx
	mov	cx,Num_PF_Instances	; cannot be 0
	mov	ax,hGotFont

instance_replace_loop:
	cmp	dx,[bx].PFont_Handle	; reference old?
	jne	next_instance		; no.  move on

	mov	[bx].PFont_Handle,ax	; replace with new

next_instance:
	add	bx,SIZE PFInst		; BX --> next instance
	loop	instance_replace_loop

	cCall	GlobalLock,<ax>		; lock down new font
	or	dx,dx			; did it succeed?  (AX always 0)
	jnz	font_fully_loaded
	jmp	GPF_exit		; no.  error return (AX=0)

; Font is legitimately loaded. Unlock the old, set the new.
;
; DI --> DC
; SI = index of new font
; DX:AX --> font

public	font_fully_loaded
font_fully_loaded:
	mov	iNewPFTIndex,si		; save PFT index of font

; before we actually establish the font in the DC, we might need to grow
; it to make a bigfont.  this operation CAN fail.  so let's do it early on
; so that error recovery (ie failing the font selection) is a possibility.

; pointers to the font info get set up a bit differently for device fonts
; and our standard fonts.  our fonts are of type FFH, which is exactly
; the same as a DeviceFont with a header attached.  to compensate, in the
; non-device case, we skip over the header.

	mov	al,[di].DCFlags2
	and	al,NOT (dfFont OR deFont OR SimVectFont)

	mov	cx,si			; AX = font's index
	xor	si,si			; ES:SI --> font
	cmp	cx, DEVICE_FONT
	jne	see_if_engine_font
	or	al,dfFont		; it's a device font
	jmp	analyze_new_font

see_if_engine_font:
	cmp	cx, ENGINE_FONT 	;treat engine fonts like device fonts
	jne	is_ordinary_font
	or	al,deFont
	jmps	analyze_new_font

is_ordinary_font:
	add	si,fhType		; skip over header.  look like device
	mov	es,dx			; selector for font's bits

; is the font a simulated vector font?  if so, mark it in the DC
;
; the original C-code macros being replaced:
;
;    /* Vector font.  Not device specific. */
;    #define SIMVECTFONT1(xPFont_Ptr)\
;    	((((xPFont_Ptr)->dfType&3) == PF_VECTOR_TYPE) &&\
;     	(!(xPFont_Ptr)->dfDevice))
;
;	/* Device can't do vector fonts. */
;	/* OR the device can't do vector fonts at the precision we want. */
;    #define SIMVECTFONT2(xdpText, xlfOutPrecision)\
;    	((!((xdpText)&TC_VA_ABLE)) ||\
;     	  (((xlfOutPrecision) == OUT_STROKE_PRECIS) &&\
;      	  (!((xdpText)&TC_OP_STROKE))))

	mov	cx,es:[si].dfType
	and	cx,PF_TYPE_MASK		; get out font type bits
	cmp	cx,PF_VECTOR_TYPE	; is it a vector font
	jne	check_bigfontness	; no...  sure ain't simulated vector

	cmp	es:[si].dfDevice.lo,0	; device specific font?
	jne	check_bigfontness	; yes.  we don't simulate

	mov	bx,[di].pPDeviceBlock
	mov	cx,[bx].PhysGDIINFO.dpText ; CX = device text caps

	test	cx,TC_VA_ABLE		; can device deal with vector fonts?
	jz	simvect_it_is		; no.  do device simulations

	test	cx,TC_OP_STROKE
	jnz	check_bigfontness

	mov	bx,[di].hLFont
	LMHtoP	bx			; BX --> logical font

	cmp	[bx].ilFontOverHead.lfOutPrecision,OUT_STROKE_PRECIS
	jne	check_bigfontness

simvect_it_is:
	or	al,SimVectFont		; mark it as a vector font
	jmps	analyze_new_font

; ordinary raster font.  check to see if it needs to be made into a bigfont

check_bigfontness:

; make sure that the default and break character values (these should be  
; biased with respect to the first character value) are in range. If either 
; is invalid, set it to 0. Almanac ships fonts which does not have
; the correct value for the default character and causes a GPV.
;
; -amitc- 11/07/91.

	mov	bx,word ptr es:[0].fhDefaultChar;DL = def char, DH = break char
	.errnz	fhBreakChar - fhDefaultChar - 1
	mov	cx,word ptr es:[0].fhFirstChar	;AL = first char, AH = last char
	.errnz	fhLastChar - fhFirstChar - 1
	sub	ch,cl			;CH = limit on valid indexes
	xor	cl,cl			;use if a value is illegal
	cmp	bl,ch			;default character OK ?
	jbe	check_brk_char		;yes.
	mov	es:[0].fhDefaultChar,cl	;invalid value. set it to 0.

check_brk_char:
	cmp	bh,ch			;break character valid ?
	jbe	brk_n_def_checked	;yes
	mov	es:[0].fhBreakChar,cl	;invalid value. set it to 0.

brk_n_def_checked:
	cmp	DeviceFontVersion,0300h
	jne	analyze_new_font

	cmp	es:[0].fhVersion,0300h	; already in BigFont form?
	je	analyze_new_font

; note that SI set up above still applies after making bigfont

	push	ax			; save DCFlags setting
	cCall	MakeBigFont,<hGotFont,es>
	pop	ax
	or	dx,dx			; did it succeed?
	jnz	analyze_new_font
	xor	ax,ax
	jmp	GPF_exit		; no.  error return (AX=0)


; full knowledge of font is now available.  it also has been converted
; to a bigfont if that was necessary.
;
; NOW it can actually be set into the DC.
;
; DX = selector of font (could be new from bigefication)
; SI = offset to font's DeviceFont structure
; AL = DCFlags2 to set in DC

public analyze_new_font
analyze_new_font:
	mov	fNewDCFlags2,al

; set the LP to the font

	mov	ax, si
	xchg	[di].lpPFont.sel,dx
	xchg	[di].lpPFont.off,ax	;DX:AX-->previous font
	test	[di].DCFlags2, deFont	;was old font engine realized?
	jz	@f			;no.  Keep going
	cCall	UpdateEFTOldFont, <[di].hPFont, dx, ax>
@@:
	mov	bx,[di].hPFontTrans
	or	bx,bx
	jz	no_hpfonttrans_in_dc

	LUnlock	bx

no_hpfonttrans_in_dc:  
	xchg	bx,hGotFontTrans	; new trans (hGotTrans now has old)
	mov	[di].hPFontTrans,bx	; stuff it in DC

	LLock	bx
	LMHtoP	bx
	mov	[di].pPFontTrans,bx	; --> font transform

	mov	es,lpPFont_Table.sel	;ES:0-->base of PFont table

	test	fNewDCFlags2, deFont or dfFont
	jnz	replace_old_font

	mov	ax,SIZE PFont
	mul	iNewPFTIndex
	mov	bx,ax			; ES:BX --> this fon't PFT entry

; this font is being used by one more DC, fer sher

	inc	es:[bx].DC_Use_Count

replace_old_font:
	mov	cx,hGotFont		; new PFont
	xchg	[di].hPFont,cx		; stuff it in DC
	jcxz	finish_new_font		; no previous font

; here is a tricky bug fix.  in the past one could end up with a 
; stock object that had an instance made for it for a strange mapping
; mode.  since the font could not be deleted, the instance (and
; its transform) would stay around and never go away.
;
; how do we prevent this?  the method chosen was to get rid of the
; instance and transform as soon as the DC starts using another pair:
;
; if the old logical font is a stock object
;   AND its transform has a 0 lock count (no other font is based
;		on this transform-instance pair).
; {
; 	find the matching instance (1-to-1 correspondence)
;	if instance is NOT 1-to-1 mapping (wnd and view extents != 1)
;	{
;		remove instance
;		free the transform
;	}
; }

	mov	hOldPFont,cx

	push	es
	cCall	GlobalUnlock,<cx>
	pop	es

	mov	bx,hGotFontTrans	; this is the old transform
	LLocked? bx			; is the transform locked?
	jnz	old_font_not_stock	;   yes.  someone else is using it

	mov	bx,hOldLFont
	or	bx,bx			; was there an old font?
	jnz	test_old_font		;   yes.
	mov	bx,[di].hLFont		;   no.  re-getting current font

test_old_font:
	LMHtoP	bx
	test	ilObjType[bx],Stock	; old font a stock font?
	jz	old_font_not_stock	;   no.  no special cleanup

	cCall	CleanupStockInst,<hGotFontTrans>

; this DC no longer needs the older font.  if there are no other DCs that
; are using it, then we can mark the memory block as discardable,
	
old_font_not_stock:
	test	[di].DCFlags2,dfFont or deFont ; was this a dev or E font?
	jnz	finish_new_font 	; yes, don't make discardable

	mov	ax,SIZE PFont
	mul	[di].nPFTIndex
	mov	bx,ax			; ES:BX --> previous font's PFT entry

	dec	es:[bx].DC_Use_Count
	jnz	finish_new_font

	mov	ax,[di].nPFTIndex	
	cmp	ax,SystemFontIndex	; is this the system font?
	je	finish_new_font		;   if so, don't discard

        xor     ax,ax
	farptr	dwNull,ax,ax		; doesn't matter
	cCall	GlobalReAlloc,<hOldPFont,dwNull,GMEM_MODIFY+GMEM_DISCARDABLE>

public	finish_new_font
finish_new_font:

; if this is the first time we are loading a font, then it means that 
; this is the system font, and we need to PageLock it for use during
; int24 processing
	
	cmp	fSystemFontLoaded,0	; is this the first font
	jne	no_pagelocking		; no.  nothing special

	cCall	GlobalUnlock,<[di].hPFont>	; unlock for wiring
	cCall	GlobalWire,<[di].hPFont>
	push	dx			; remember new selector
	cCall	GlobalPageLock,<[di].hPFont>
	cCall	GlobalUnWire,<[di].hPFont>	; unwire...
	pop	dx			; new, wired selector of font

	mov	fSystemFontLoaded,1	; let's not do this again

; we now need to patch up the bits pointer in the font
; and other odd settings

no_pagelocking:
	mov	ax,iNewPFTIndex
	mov	[di].nPFTIndex,ax	; index of new font
	mov	al,fNewDCFlags2
	mov	[di].dcFlags2,al	; flags defining new font

	test	al,deFont
	jnz	font_is_in

; YOU connect the dots, YOU pick up the pieces

	mov	es,[di].lpPFont.sel	; ES:SI --> font

	mov	ax,es:[si].dfBitsOffset.lo
	mov	es:[si].dfBitsPointer.lo,ax

	mov	ax,es:[si].dfBitsOffset.hi
	mov	es:[si].dfBitsPointer.hi,ax

	test	es:[si].dfType,PF_BITS_IS_ADDRESS	; need to set up lp?
	jnz	font_is_in

;
; need to set up a full long pointer to the bits.  do this by making 
; the high word of the pointer = segment of font.  voila!  we don't need 
; mess with the low word because it is already set to the proper offset
; in the segment.
;
;!!!!! we actually do this patch in LockAFont.... needed here?

	mov	es:[si].dfBitsPointer.hi,es

public	font_is_in
font_is_in:
	and	[di].DCFlags,NOT FontDirty ; DC is font clean and ready
	mov	ax,1			; success is great

GPF_exit:
	mov	bx,PF_Inst_Tab
	LUnlock bx

if	0				;sanity check for debug version only
public	GPFSanityCheck			;public label so we know where we are
GPFSanityCheck: 			;in case of trouble!
	les	si, [di].lpPFont	;ES:SI-->physical font just selected
	or	si, si			;check if raster font
	jnz	GPFExit 		;it's a raster font
	cmp	es:[si].dfFace.lo, erFacename
	jne	GPFExit 		;it's not an engine font
	test	[di].DCFlags2, deFont	;is it marked as such?
	jz	GPFError		;no?  Error!!
	cmp	[di].nPFTIndex, ENGINE_FONT
	je	GPFExit 		;everything checks out
GPFError:
	int	3			;bad selection!  Error!
GPFExit:
endif
cEnd

sEnd	code
end
