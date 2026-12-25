	page	,132
	title	lshr - signed long shift right
;***
;lshr.asm - signed long shift right
;
;	Copyright (c) 1985-1988, Microsoft Corporation.  All rights reserved.
;
;Purpose:
;	define signed long shift right routines
;	defines the following routines:
;	    __aFlshr	(medium, large model)
;	    __aNlshr	(small, compact model)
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
;lshr - signed long shift right
;
;Purpose:
;	Does a Signed Long Shift Right
;	Shifts a signed long right any number of bits.
;
;Entry:
;	DX:AX - long value to be shifted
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

	SHIFTER lshr

;
; Ensure 1 <= shift count (cx) <= 255
;

	xor	ch,ch		; clear hi byte of shift count
	jcxz	L2		; return if shift count is zero

;
; The shift loop.
;

L1:
	sar	dx,1		; hi word; propagate sign bit; carry <- lo bit
	rcr	ax,1		; lo word; hi bit <- carry; lo bit is lost
	loop	L1		; decrement shift count (cx) and loop if not 0

;
; Execute correct return
;

L2:
	ret
cEnd <nogen>

sEnd

	end
