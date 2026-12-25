	page	,132
	title	lmul - long multiply routine
;***
;lmul.asm - long multiply routine
;
;	Copyright (c) 1985-1988, Microsoft Corporation.  All rights reserved.
;
;Purpose:
;	Defines long multiply routines
;	Both signed and unsigned routines are the same, since multiply's
;	work out the same in 2's complement
;	creates the following routines:
;	    __aFlmul, __aFulmul (large, medium model)
;	    __aNlmul, __aNulmul (small, compact model)
;
;*******************************************************************************

include	version.inc
.xlist
include	cmacros.inc
include mm.inc
include header.inc
.list

sBegin	code
	assumes	cs,code
	assumes	ds,data

page
;***
;lmul - long multiply routine
;
;Purpose:
;	Does a long multiply (same for signed/unsigned)
;	Parameters are not changed.
;
;Entry:
;	Parameters are passed on the stack:
;		1st pushed: multiplier (DWORD)
;		2nd pushed: multiplicand (DWORD)
;
;Exit:
;	DX:AX - product of multiplier and multiplicand
;	NOTE: parameters are removed from the stack
;
;Uses:
;	BX, CX
;
;Exceptions:
;
;*******************************************************************************

cProc	ulmul,<PUBLIC>,<>
cBegin <nogen>
cEnd <nogen>

cProc	lmul,<PUBLIC,NODATA>,<>

	parmD	A
	parmD	B

cBegin

;
;	AHI, BHI : upper 16 bits of A and B
;	ALO, BLO : lower 16 bits of A and B
;
;	      ALO * BLO
;	ALO * BHI
; +	BLO * AHI
; ---------------------
;
	mov	ax,HIWORD(A)
	mov	bx,HIWORD(B)
	or	bx,ax		;test for both hiwords zero.
	mov	bx,LOWORD(B)
	jnz	hard		;both are zero, just mult ALO and BLO

	mov	ax,LOWORD(A)
	mul	bx

	jmp	short lmul_exit

hard:
	mul	bx		;ax has AHI, bx has BLO, so AHI * BLO
	mov	cx,ax		;save result

	mov	ax,LOWORD(A)
	mul	word ptr HIWORD(B) ;ALO * BHI
	add	cx,ax		;cx = ((ALO * BHI) + (AHI * BLO))

	mov	ax,LOWORD(A)	;bx = BLO
	mul	bx		;so dx:ax = ALO*BLO
	add	dx,cx		;now dx has all the LO*HI stuff

lmul_exit:

cEnd
sEnd

	end
