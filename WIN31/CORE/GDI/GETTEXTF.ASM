	title	GetTextFace
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: gettextf.asm
;
; InitFonts.
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; GetTextFace, the routine, the legend.
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include	gdidc.inc
	include gdiobj.inc
	include gdilfont.inc
	include gdipfont.inc
	include gdifeng.inc
	include fontdefs.inc
	.list

	externFP GetExpWinVer
	externFP GDIGetAtomName
	externFP GDIFindAtom

ifdef   DEBUG
	externFP DebugFillBuffer
endif;  DEBUG

	externFP GetPFont		; getpfont.asm
	externNP GetSubstituteNameAtom	; findpfon.asm

sBegin data

	externW Helv_atom
	externW TmsRmn_atom
	externW Tms_Rmn_atom
	externW hEngineHeap
	externD lpPFont_Table

sEnd data

createSeg _FONTLOAD,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; GetTextFace
;
; Entry: 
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

;----------------------------Pseudo-Code--------------------------------;
; GetTextFace
; {
; }
;-----------------------------------------------------------------------;
cProc	IGetTextFace,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hDC
	ParmW	nBufLen
	ParmD	lpBufferette

	localW	aLogAtom
	localW	aSubstAtom
	localW	pFaceName
cBegin
ifdef   DEBUG
	cCall	DebugFillBuffer,<lpBufferette,nBufLen>
endif;  DEBUG

	mov	di,hDC
        Valid?  di,GTF_exit,OBJ_DC,OBJ_METADC

	xor	ax,ax			; nothing copied so far...
	mov	si,bx			; SI --> DC

	test	[si].DCFlags,FontDirty	; to we need to get new font?
	jz	copy_facename		; no.

	cCall	GetPFont,<di,ax>	; get new PFont
	or	ax,ax
	jnz	copy_facename
GTF_exit_node:
	jmp	GTF_exit

; two ways that we can get the face name.  if the font is NOT a device
; font, we go to its PFT entry and use the facename atom to get the name.
; if the font is a device font, we need to go to the actual physical
; font to copy out the face name.

copy_facename:
	mov	bx, [si].hLFont
	LMHtoP	bx			;DS:BX-->current logical font
	add	bx, ilFontOverhead	;DS:BX-->the actual logical font object
	lea	bx, [bx].lfFaceName	;DS:BX-->log font's face name
	mov	pFaceName, bx		;save offset to face name locally
	cCall	GDIFindAtom, <ds, bx>	;atom for this name MUST exist now
	mov	aLogAtom, ax		;save locally
	cCall	GetSubstituteNameAtom	;CX: substitute face atom or zero
	mov	aSubstAtom, cx		;save locally

	test	[si].DCFlags2,dfFont or deFont	 ; device or engine font?
	jnz	d_or_e_facename			 ; yes.

	mov	es,lpPFont_Table.sel

;	mov	ax,SIZE PFont
;	mul	[si].nPFTIndex		; get offset into PFT of font
;	mov	bx,ax			; ES:BX --> PFT entry of font
	imul	bx, [si].nPFTIndex, SIZE PFont	; get offset into PFT of font

ifdef	DBCS_VERT	; KenjiK : '90-08-28
	push	ds
	push	si
	push	bx

	mov	ax,[bx].pfType
	and	ax,PF_TYPE_MASK		; ax = device type
	cmp	ax,PF_VECTOR_TYPE	; vector font?
	je	not_append_vertical_symbol

	mov	si,[si].hLFont		; get DC's logical font
	LMHtoP	si			; DS:SI --> logical font object
	add	si,ilFontOverhead
	cmp	[si].lfFaceName,VERT_SYMBOL
	jne	not_append_vertical_symbol

	lds	bx,lpBufferette
	mov	byte ptr [bx],VERT_SYMBOL
	inc	lpBufferette.off
	dec	nBufLen

not_append_vertical_symbol:
	pop	bx
	pop	si
	pop	ds
endif ; DBCS_VERT

	mov	ax, es:[bx].FN_Index	;PFont's face name atom
	cCall	SearchSubstitute	;returns AX num bytes copied
	jmps	GTF_exit

d_or_e_facename:
	les	di,[si].lpPFont	    	;ES:DI --> device or engine font
	assumes es,nothing

	test	[si].DCFlags2,deFont	; engine font?
	jnz	@F

	cmp	byte ptr es:[di].dfType, PF_ENGINE_TYPE
	jnz	device_facename
@@:	imul	di,es:[di].erEFontIndex,SIZE eFontBasicData
	mov	es,hEngineHeap
	cmp	ax,es:[di][+ SIZE EFontFEHeader].efbFaceAtom
	jz	@F
	mov	ax,es:[di][+ SIZE EfontFEHeader].efbFamilyAtom
@@:	cCall	SearchSubstitute
	jmps	GTF_exit

device_facename:
	mov	di,es:[di].dfFace.lo	;ES:DI --> face name
	cCall	GDIFindAtom, <es, di>	;find atom for face name
	or	ax, ax			;Does GDI have that atom?
	jz	GTFCopyFaceName 	;no.  No need to look for substitute

	cCall	SearchSubstitute
	jmps	GTF_exit

GTFCopyFaceName:

; now we have a pointer to the facename for real.  so do the copy

	mov	ds, [si].lpPFont.sel
	assumes ds, nothing
	mov	si, di			;DS:SI-->face name of dev or eng font
	xor	ax,ax			; assume no chars copied
	mov	cx,nBufLen
	dec	cx			; leave room for NULL terminate
	jle	GTF_exit		; exit with no copy (AX=0)

	les	di,lpBufferette 	; ES:DI --> desination buffer

facename_loop:
	lodsb	
	stosb
	or	al,al			; did we copy the final source NULL?
	jz	copied_up_to_null	; yes. stop copy
	loop	facename_loop

	mov	es:[di],cl		; NULL-terminate

copied_up_to_null:
	mov	ax,nBufLen
	sub	ax,cx			; AX = number of bytes copied
	dec	ax			; don't count the NULL terminate

GTF_exit:
cEnd

;*******************************Private*Routine********************************
;if PFont's face name==log name: return log font's face name
;else if  ((PFont's name==subst face name)
;	&& (subst == TMS RMN || TMSRMN || HELV)): return log font's face name
;else return PFont's face name
;On entry:
;   AX	    PFont's face atom
;On exit:
;   AX      number of bytes copied.
;******************************************************************************

	assumes ds,data
	assumes es,nothing

cProc	SearchSubstitute, <NEAR, PUBLIC>
cBegin
	mov	cx, aLogAtom
	cmp	ax, cx			;If PFont's and LFont's face atoms
	je	SUBUsePFontName 	; match, return PFont's face name.
	cmp	ax, aSubstAtom		; If they don't match, and Subst and
	jne	SUBUsePFontName		; PFont's atoms match, return log font's
					; face name, else return PFont's name
;	test	[si].DCFlags2, deFont	; engine font?
;	jz	SUBUsePFontName
;
;	les	di,[si].lpPFont
;	imul	di,es:[di].erEFontIndex,SIZE eFontBasicData
;	mov	es,hEngineHeap
;	cmp	cx,es:[di][+ SIZE EFontFEHeader].efbFaceAtom
;	jnz	SUBUsePFontName
;	mov	ax,cx
;	jmps	SUBUsePFontName
;
;SUBCheckLie:
	cmp	cx, Helv_atom
	jz	SUBHaveAtom
	cmp	cx, TmsRmn_atom
	jz	SUBHaveAtom
	cmp	cx, Tms_Rmn_atom
	jz	SUBHaveAtom

	push	ax
	push	cx
	cCall	GetExpWinVer,<ss:[bp+4]>
	cmp	ax,300h
	pop	cx
	pop	ax
	jb	SUBHaveAtom

SUBUsePFontName:
	cCall	GDIGetAtomName,<ax, lpBufferette, nBufLen>
	jmps	SUBExit

SUBHaveAtom:
	les	di, lpBufferette	;ES:DI-->where to copy facename to
	mov	si, pFaceName		;DS:SI-->logical face name
	mov	cx, nBufLen		;CX: size of dest buffer
SUBCopyNameLoop:
	lodsb
	stosb
	or	al, al
	jz	SUBGetLength
	loop	SUBCopyNameLoop
	mov	es:[di][-1], cl 	;always NULL terminate strings

SUBGetLength:
	sub	cx, nBufLen		;to get number of bytes copied
	neg	cx			;cx has number of bytes copied
	mov	ax,cx			;return it in ax

SUBExit:
cEnd

sEnd	nres
end
