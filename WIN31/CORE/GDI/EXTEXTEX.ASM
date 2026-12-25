	title	TextExtentEx
	%out	TextExtentEx
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: extextex.asm
;
; the 3.1 function GetTextExtentEx
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; GetTextExtentEx, and supporting cast
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include	gdimacro.inc
	include	gditype.inc
	include	gdiobj.inc
	include	gdidc.inc
	include gdifeng.inc		;e-font related definitions
	.list

	ExternFP	GetTextExtent
	ExternFP	GetPFont
	ExternFP	DPtoLP


sBegin	code
assumes cs,code
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; XTransArray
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

cProc	XTransArray,<FAR,PUBLIC>,<si,di,ds>

	ParmW	hDC
	ParmW	nHowMany
	ParmD	lpNums

	LocalW	StackSpace

cBegin
	mov	cx,nHowMany
	jcxz	nada
	mov	ax,cx
	inc	ax			; make room for (0,0)
	shl	ax,1
	shl	ax,1			; bytes for array with X's and Y's
	mov	StackSpace,ax
	sub	sp,ax

;!!!!!!!!
;!!!!!!!!
; what if there is not enough room on the stack here?
; we should probably break it up, eh?
;!!!!!!!!
;!!!!!!!!

	mov	di,sp
	smov	es,ss
	lds	si,lpNums

	xor	ax,ax
	stosw	
	stosw				; (0,0) as first coordinate

copy_array:
	movsw
	stosw
	loop	copy_array


	mov	si,sp			; --> coordinate array

	mov	ax,nHowMany
	inc	ax		
	farptr	lpTransPts,ss,si
	cCall	DPtoLP,<hDC, lpTransPts, ax>

	smov	ds,ss			; DS:SI --> converted numbers
	lodsw				; get transformed (0,0) X
	mov	dx,ax
	inc	si
	inc	si			; DS:SI --> index 1 of array

	les	di,lpNums
	mov	cx,nHowMany

vectorize_trans_loop:
	lodsw
	sub	ax,dx

;!!!!!!!!
;!!!!!!!!
; need to get absolute value of the number...
;
; AND not overflow during calculation (pin at 0x7fff) -- see GetTextExtent
;!!!!!!!!
;!!!!!!!!

	stosw
	inc	si
	inc	si
	loop	vectorize_trans_loop

	add	sp,StackSpace		; restore stack

nada:
cEnd




;--------------------------Public-Routine-------------------------------;
; GetTextExtentEx
;
; Entry: 
;
; Returns:
;	DX = height of string
;	AX = length of string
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

cProc	GetTextExtentEx,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hDC
	ParmD	lpString
	ParmW	nCount
	ParmW	nMaxExtent
	ParmD	lpnFit
	ParmD	lpDx

	LocalW	nDxFilled
	LocalW	Flags
      	LocalW	FitLimit		; nMaxExtent in device units
	LocalW	LastWidth

GTEE_dx		equ	01h
GTEE_fit	equ	02h

cBegin
        Valid?  hDC,GTEE_Exit,OBJ_DC,OBJ_METADC
	VNotifyPtr? bx,hDC

	xor	ax,ax
	mov	nDxFilled,ax
	mov	Flags,ax
	mov	LastWidth,ax

	cmp	nCount,ax		; are there any characters?
	je	GTEE_error_exit

	mov	bx,hDC
	LMHtoP	si,bx			; SI --> DC

	test	[si].DCFlags,FontDirty	; to we need to get new font?
	jz	get_extended_extent

	cCall	GetPFont,<bx,ax>	; get new PFont
	or	ax,ax
	jnz	get_extended_extent

GTEE_error_exit:
	cwd				; DX:AX = 0
	jmp	GTEE_exit


get_extended_extent:
	or	Flags,GTEE_fit

	mov	ax,lpnFit.off
	or	ax,lpnFit.sel
	jnz	yes_fit
	and	Flags,(NOT GTEE_fit)	; not doing fit == fit everything
	mov	nMaxExtent,07fffh	; maximum possible value
;!!!!!!!!!!!!!!!
; is this right?  can we do something like this?  what if app
; really expects to get repeated 0x7fff's???
;!!!!!!!!!!!!!!!
yes_fit:
	mov	ax,lpDx.off
	or	ax,lpDx.sel
	jz	no_dx
	or	Flags,GTEE_dx
no_dx:

	les	di,lpDx
	mov	si,1			; starting num of characters (base 1)

extended_loop:
	push	es
	cCall	GetTextExtent,<hDC,lpString,si>
	pop	es

	test	Flags,GTEE_dx
	jz	dx_filled
	stosw				; width for this SI-1 guy

dx_filled:
	cmp	ax,nMaxExtent		; gone over maximum extent?
	jg	fitted_string		;   yes.  calculated enough

	mov	LastWidth,ax		; new latest width
	inc	si			; move on to next substring
	cmp	si,nCount		; seen them all?
	jg	fitted_string
	jmps	extended_loop

fitted_string:
	test	Flags,GTEE_fit
	jz	GTEE_exit

	les	di,lpnFit
	dec	si			; the SIth char didn't fit...
	mov	es:[di],si		; last character within the fit

	mov	ax,LastWidth		; latest width to fully fit

if 0
;-----------------------------------------------------------------------
;-----------------------------------------------------------------------

;  cases:
;	1) raster, normal
;	2) engine
;	3) vector
;	4) device
;	    a) supports call
;	    b) needs simulation
;







; we now have an array of widths in device units.  no simulation 
; compensation has taken place.  this needs to be fixed.

adjust_array:
	mov	di,hDC
	LMHtoP	di


	xor	ax,ax			; assume no overhang excitement
	cwd				; (DX=0) assume no bold accumulation

	mov	bx,[di].pPDeviceBlock
	mov	cx,[bx].PhysGDIINFO.dpText
	not	cx			; what device can't do

	mov	bx,[di].pPFontTrans
	and	cx,[bx].ftAccelerator	; CX = what we need to do

; for certain simulations, the width of the extent increases
; AX = width

	test	cx,TC_EA_DOUBLE		; emboldening?
	jz	no_emboldening

	inc	ax			; emboldening overhang
	inc	dx			; plus an per-char accumulation

no_emboldening:
	test	cx,TC_IA_ABLE		; italics?
	jz	no_italics

	mov	cx,[bx].ftHeight
	dec	cx
	shr	cx,1			; overhang of italics
	add	ax,cx			; wider by italicizing

no_italics:
	or	ax,ax
	jz	no_simulation_fixup	; nothing to simulate
	mov	accum,dx		; don't forget this 
	test	Flags,GTEE_dx
	jz	no_sim_array_fixup

	mov	cx,nDxFilled
	les	bx,lpDx

sim_fixup_loop:
	add	es:[bx],ax		; add end-of-string overhang
	add	es:[bx],dx		; add per-character growth
	add	dx,dx			; per-character info grows
	inc	bx
	inc	bx			; get to next with
	loop	sim_fixup_loop

no_sim_array_fixup:
	add	FullWidth,ax
	mov	ax,nDxFilled
	mul	accum			; full per-char not calced if no Dx
	add	FullWidth,ax		; sim-adjusted full width

; if we are doing a fitted operation, we need to make sure that the
; simulation adjustment did not throw us beyond the fit.

	test	Flags,GTEE_fit
	jz	no_simulation_fixup	; no fit adjustment

	mov	ax,FullWidth
	cmp	ax,FitLimit
	jle	no_simulation_fixup

;!!!!!!!!!!!!!!!!!
;!!!!!!!!!!!!!!!!!
;!!!! just blew past fit limit with simulation adjust
;!!!! what do we do now?
;!!!!!!!!!!!!!!!!!
;!!!!!!!!!!!!!!!!!

no_simulation_fixup:
	cmp	[bx].MapMode,MM_TEXT	; strange mapping?
	jz	no_mapmode_adjust
	
	test	Flags,GTEE_dx
	jz	no_map_dx
	cCall	XTransArray,<hDC,nDxFilled,lpDx>
no_map_dx:
	cCall	XTrans,<hDC,FullWidth>
	mov	FullWidth,ax
	cCall	YTrans,<hDC,Height>
	mov	Height,ax

no_mapmode_adjust:
	mov	dx,Height
	mov	ax,FullWidth

;-----------------------------------------------------------------------
;-----------------------------------------------------------------------
endif


GTEE_exit:
cEnd

sEnd	code
end

