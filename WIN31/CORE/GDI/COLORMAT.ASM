;*************************Module*Header****************************************
;Module Name:	COLORMAT.ASM
;Created By:	GunterZ 	[Gunter Zieber]
;History:	Second Half of November '88 Created.
;		Later that month:   Debugging
;
; Copyright (c) 1985-1988 Microsoft Corporation
;
;Color matching routines.  With select SelectColorMatcher the app can select
;which color matcher is going to be used: ColorMatchRGB or ColorMatchHSV.
;RonHatesThis, SelectColorMatcher, and ColorMatch are exported.
;******************************************************************************

.xlist
include cmacros.inc
include	gdimacro.inc
include gdimisc.h
include gditype.inc
include gdipal.inc
.list

createSeg   _PALETTE, PaletteStuff, byte, public, CODE
sBegin	PaletteStuff

	assumes cs, PaletteStuff
	assumes ds, data
	assumes es, nothing

;******************************Public*Routine**********************************
;Given the device's physical palette and the RGB that is to be matched to that
;palette, this routine returns the index of first closest match that was found.
;Color matching is performed by minimizing the geometric distance (in RGB
;euclidian space) between the RGB to be matched and the RGB values in the
;palette.  The color matching weights are R=G=B=1. (isotropic)
;******************************************************************************

cProc	RonHatesThis, <FAR, PUBLIC>, <si, di, ds>
	parmD	dwRGB
	parmD	lpLogPal

	localW	lMinLo
	localB	lMinHi
	localW	wIndex
	localW	nNumEntries
cBegin
	xor	ax, ax
	dec	ax
	mov	lMinLo, ax		; initialize error term to some
	mov	lMinHi, al		; hideously large value (00ffffffh)
	mov	bx, off_dwRGB		; red->bl, green->bh
	mov	dx, seg_dwRGB		; blue->dl
	lds	si, lpLogPal		; now get the logical color table

	mov	cx, [si].phNumEntries	; cx is our loop counter

	add	si, phColors		; move pointer to index/color table

LetsBoogy:
	sub	dh, dh
	mov	al, [si].peColor.pcRed	; get logical red
	sub	al, bl			; subtract red we want
	jnc	SquareRed		; if the result was negative change
	neg	al			; the sign of the difference
SquareRed:
	mul	al			; square differnce now
	mov	di, ax			; and save it in di

	mov	al, [si].peColor.pcGreen ; now do the same thing with green
	sub	al, bh
	jnc	SquareGreen		; if the result was negative change
	neg	al			; the sign of the difference
SquareGreen:
	mul	al
	add	di, ax
	adc	dh, dh

	mov	al, [si].peColor.pcBlue	; now compute delta B squared
	sub	al, dl
	jnc	SquareBlue		; if the result was negative change
	neg	al			; the sign of the difference
SquareBlue:
	mul	al
	add	di, ax
	adc	dh, 0

	or	di, di			; look for exact match
	jnz	NotExactMatch

	or	dh, dh
	jnz	NotExactMatch
	mov	wIndex, cx
	jmps	RonHatesThis_exit	; done with search.

NotExactMatch:
	cmp	lMinHi, dh		; colors.  Compare current error term
	jb	MatchLoopBottom 	; with minimal error found previously
	ja	SetNewlMin		; and swap them if necessary
	cmp	lMinLo, di
	jbe	MatchLoopBottom

SetNewlMin:
	mov	wIndex, cx
	mov	lMinHi, dh
	mov	lMinLo, di

MatchLoopBottom:
	add	si, (size PaletteEntry) ; update pointer to next entry
	loop	LetsBoogy

RonHatesThis_exit:
	mov	ax, ds:[0].phNumEntries
	sub	ax, wIndex

cEnd

;--------------------------Private-Routine-----------------------------;
; ColorMatch
;
;Given the device's physical palette and the logical palette to be matched to
;the physical palette, this routine returns an array of color mapping values
;and an array of error terms.  The values returned have the same meaning as
;for ColorMatchHSV.  Color matching is done in the same manner as in
;RonHatesThis.
;
; Entry: 	
;
; Returns: 	
;
; Error Returns: 
;
; Registers Destroyed:
;
; Registers Preserved: SI,DI
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	ColorMatch, <FAR, PUBLIC>, <si,di,ds>
	ParmD	dwRGB
	parmD	lpPhysPal

	localW	lMinLo
	localB	lMinHi
	localW	wIndex
	LocalW	nNumEntries
cBegin
	mov	ax,seg_dwRGB
	test	ah,PC_EXPLICIT
	jz	non_explicit_match

	mov	ax,off_dwRGB		; explicit index to use
	xor	dx,dx			; no error
	jmp	colormatch_exit		; we are matched and done

non_explicit_match:
	test	ah,PC_RESERVED
	jz	non_reserved_match

	xor	ax,ax			; match to black for now
	mov	dx,07FFFh		; really bad error
	jmp	colormatch_exit		; we are matched and done

; do the real RGB color matching

non_reserved_match:
	xor	ax, ax
	dec	ax
	mov	lMinLo, ax		; initialize error term to some
	mov	lMinHi, al		; hideously large value (00ffffffh)
	mov	bx, off_dwRGB		; red->bl, green->bh
	mov	dx, seg_dwRGB		; blue->dl
	lds	si, lpPhysPal		; DS:SI --> physical palette
	mov	cx, [si].ldpNumEntries	; cx is our loop counter
	mov	nNumEntries, cx
	add	si, ldpColors		; on to colors

RGBmatch_loop:
	test	[si].pcFlags,PC_USED	; is entry used?
	jz	xMatchLoopBottom	;   no.  skip it

	test	[si].pcFlags,PC_RESERVED
	jnz	xMatchLoopBottom	; do not match to reserved entry

	sub	dh, dh
	mov	al, [si].pcRed		; get logical red
	sub	al, bl			; subtract red we want
	jnc	xSquareRed		; if the result was negative change
	neg	al			; the sign of the difference
xSquareRed:
	mul	al			; square differnce now
	mov	di, ax			; and save it in di

	mov	al, [si].pcGreen	; now do the same thing with green
	sub	al, bh
	jnc	xSquareGreen
	neg	al
xSquareGreen:
	mul	al
	add	di, ax
	adc	dh, dh

	mov	al, [si].pcBlue 	; now compute delta B squared
	sub	al, dl
	jnc	xSquareBlue
	neg	al
xSquareBlue:
	mul	al
	add	di, ax
	adc	dh, 0

	or	di, di			; look for exact match
	jnz	xNotExactMatch
	or	dh, dh
	jnz	xNotExactMatch
	mov	lMinLo,di		; perfect match found
	mov	lMinHi,dh
	mov	wIndex, cx
	jmps	RGBmatch_exit		; done with search.

xNotExactMatch:
	cmp	lMinHi, dh		; colors.  Compare current error term
	jb	xMatchLoopBottom 	; with minimal error found previously
	ja	xSetNewlMin		; and swap them if necessary
	cmp	lMinLo, di
	jbe	xMatchLoopBottom

xSetNewlMin:
	mov	wIndex, cx
	mov	lMinHi, dh
	mov	lMinLo, di

xMatchLoopBottom:
	add	si, (size PaletteColor) ; update pointer to next entry
	loop	RGBmatch_loop

RGBmatch_exit:
	mov	ax, nNumEntries
	sub	ax, wIndex

; need to get the error down to 1 WORD, but we also want to be sure to not
; claim identical matches for matches that are simply really close.

	mov	dx,lMinLo
	mov	cl,lMinHi
	shr	cl,1
	rcr	dx,1
	adc	dx,0		; don't claim false exactness

	shr	cl,1
	rcr	dx,1
	adc	dx,0		; don't claim false exactness

; if using non-collapsing entries, make it look like there was no match
; to be found, BUT use the match that was found if necessary

	test	byte ptr dwRGB.hi[1],PC_NOCOLLAPSE
	jz	colormatch_exit

	mov	dx,07FFFh		; really bad error

colormatch_exit:
cEnd

sEnd	PaletteStuff
end
