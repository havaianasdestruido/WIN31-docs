	page	,132
	title	lrem - signed long remainder routine
;***
;lrem.asm - signed long remainder routine
;
;	Copyright (c) 1985-1988, Microsoft Corporation.  All rights reserved.
;
;Purpose:
;	defines the signed long remainder routine
;	the following routines are created:
;	    __aFlrem	(large, medium models)
;	    __aNlrem	(small, compact models)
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
;lrem - signed long remainder
;
;Purpose:
;	Does a signed long remainder of the arguments.	Arguments are
;	not changed.
;
;Entry:
;	Arguments are passed on the stack:
;		1st pushed: divisor (DWORD)
;		2nd pushed: dividend (DWORD)
;
;Exit:
;	DX:AX contains the remainder (dividend%divisor)
;	NOTE: this routine removes the parameters from the stack.
;
;Uses:
;	CX
;
;Exceptions:
;
;*******************************************************************************

    cProc   lrem, <PUBLIC,NODATA>,<di>

	parmD	DVND
	parmD	DVSR

    cBegin

; Determine sign of the result (di = 0 if result is positive, non-zero
; otherwise) and make operands positive.

	xor	di,di		; result sign assumed positive

	mov	ax,HIWORD(DVND)	; hi word of a
	or	ax,ax		; test to see if signed
	jge	L1		; skip rest if a is already positive
	inc	di		; complement result sign flag bit
	mov	dx,LOWORD(DVND)	; lo word of a
	neg	ax		; make a positive
	neg	dx
	sbb	ax,0
	mov	HIWORD(DVND),ax	; save positive value
	mov	LOWORD(DVND),dx
L1:
	mov	ax,HIWORD(DVSR)	; hi word of b
	or	ax,ax		; test to see if signed
	jge	L2		; skip rest if b is already positive
	mov	dx,LOWORD(DVSR)	; lo word of b
	neg	ax		; make b positive
	neg	dx
	sbb	ax,0
	mov	HIWORD(DVSR),ax	; save positive value
	mov	LOWORD(DVSR),dx
L2:

;
; Now do the divide.  First look to see if the divisor is less than 64K.
; If so, then we can use a simple algorithm with word divides, otherwise
; things get a little more complex.
;
; NOTE - ax currently contains the high order word of DVSR
;

	or	ax,ax		; check to see if divisor < 64K
	jnz	L3		; nope, gotta do this the hard way
	mov	cx,LOWORD(DVSR)	; load divisor
	mov	ax,HIWORD(DVND)	; load high word of dividend
	xor	dx,dx
	div	cx		; dx <- remainder
	mov	ax,LOWORD(DVND)	; dx:ax <- remainder:lo word of dividend
	div	cx		; dx <- final remainder
	mov	ax,dx		; dx:ax <- remainder
	xor	dx,dx
	dec	di		; check result sign flag
	jns	L4		; negate result, restore stack and return
	jmp	short L8	; result sign ok, restore stack and return

;
; Here we do it the hard way.  Remember, ax contains the high word of DVSR
;

L3:
	mov	bx,ax		; bx:cx <- divisor
	mov	cx,LOWORD(DVSR)
	mov	dx,HIWORD(DVND)	; dx:ax <- dividend
	mov	ax,LOWORD(DVND)
L5:
	shr	bx,1		; shift divisor right one bit
	rcr	cx,1
	shr	dx,1		; shift dividend right one bit
	rcr	ax,1
	or	bx,bx
	jnz	L5		; loop until divisor < 64K
	div	cx		; now divide, ignore remainder

;
; We may be off by one, so to check, we will multiply the quotient
; by the divisor and check the result against the orignal dividend
; Note that we must also check for overflow, which can occur if the
; dividend is close to 2**32 and the quotient is off by 1.
;

	mov	cx,ax		; save a copy of quotient in CX
	mul	word ptr HIWORD(DVSR)
	xchg	cx,ax		; save product, get quotient in AX
	mul	word ptr LOWORD(DVSR)
	add	dx,cx		; DX:AX = QUOT * DVSR
	jc	L6		; carry means Quotient is off by 1

;
; do long compare here between original dividend and the result of the
; multiply in dx:ax.  If original is larger or equal, we are ok, otherwise
; subtract the original divisor from the result.
;

	cmp	dx,HIWORD(DVND)	; compare hi words of result and original
	ja	L6		; if result > original, do subtract
	jb	L7		; if result < original, we are ok
	cmp	ax,LOWORD(DVND)	; hi words are equal, compare lo words
	jbe	L7		; if less or equal we are ok, else subtract
L6:
	sub	ax,LOWORD(DVSR)	; subtract divisor from result
	sbb	dx,HIWORD(DVSR)
L7:

;
; Calculate remainder by subtracting the result from the original dividend.
; Since the result is already in a register, we will do the subtract in the
; opposite direction and negate the result if necessary.
;

	sub	ax,LOWORD(DVND)	; subtract dividend from result
	sbb	dx,HIWORD(DVND)

;
; Now check the result sign flag to see if the result is supposed to be positive
; or negative.	It is currently negated (because we subtracted in the 'wrong'
; direction), so if the sign flag is set we are done, otherwise we must negate
; the result to make it positive again.
;

	dec	di		; check result sign flag
	jns	L8		; result is ok, restore stack and return
L4:
	neg	dx		; otherwise, negate the result
	neg	ax
	sbb	dx,0

;
; Just the cleanup left to do.	dx:ax contains the quotient.
; Restore the saved registers and return.
;

L8:
cEnd

sEnd

	end
