	page	,132
	title	ulshr - unsigned long shift right
;***
;ulshr.asm - unsigned long shift right
;
;	Copyright (c) 1985-1988, Microsoft Corporation.  All rights reserved.
;
;Purpose:
;	define unsigned long shift right routines
;	defines the following routines:
;	    __aFulshr	 (medium, large model)
;	    __aNulshr	 (small, compact model)
;
;*******************************************************************************

include	version.inc
.xlist
include	cmacros.inc
include	mm.inc
include header.inc
.list

sBegin	code
	assumes	cs,code
	assumes	ds,data

page
;***
;ulshr - unsigned long shift right
;
;Purpose:
;	Does a Unsigned Long Shift Right
;	Shifts a unsigned long right any number of bits.
;
;Entry:
;	DX:AX - unsigned long value to be shifted
;	CX    - number of bits to shift by
;
;Exit:
;	DX:AX - shifted value
;
;Uses:
;	CX is destroyed.
;
;Exceptions:
;
;*******************************************************************************

	SHIFTER ulshr

;
; Ensure 1 <= shift count (cx) <= 255
;

	xor	ch,ch		; clear hi byte of shift count
	jcxz	L2		; return if shift count is zero

;
; The shift loop.
;

L1:
	shr	dx,1		; hi word; propagate 0 (zero); carry <- lo bit
	rcr	ax,1		; lo word; hi bit <- carry; lo bit is lost
	loop	L1		; decrement shift count (cx) and loop if not 0

;
; Execute correct return
;

L2:
	ret
cEnd	<nogen>

sEnd
	end
