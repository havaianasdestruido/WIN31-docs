;***
;mm.inc - macros to write memory model dependent code
;
;	Copyright (c) 1987, Microsoft Corporation.  All rights reserved.
;
;Purpose:
;	This file contains definitions of a number of macros which
;	make the writing of memory model dependent code for the
;	8086 a little easier and more portable.
;
;*******************************************************************************

; the macro below is used by the assigning long arithmetic routines (almul,
; etc) to handle the model dependent data addressing - in small and middle
; models data addresses default to short (2 byte) addresses. in large model,
; data address are long (4 bytes).

LOAD	macro	to,from
if	sizeD
	les	to,from
else
	mov	to,from
endif
	endm


; the macro below is used by the odd address assigning long arithmetic routines
; (blmul, etc) which are used to handle data addresses which are the opposite
; of the model specified data address size - in short model this means data
; with long (4 byte) addresses. likewise for middle model. for long model this
; means short (2 byte) data addresses. The leading 'B' stands for Bizarre.

BLOAD	macro	to,from
if	sizeD
	mov	to,from
else
	les	to,from
endif
	endm


; general code & data size constants & macros

if	sizeD			; 4 byte data addresses
DAT_ADDR_SZ =	4
BDAT_ADDR_SZ =	2
else				; 2 byte data addresses
DAT_ADDR_SZ =	2
BDAT_ADDR_SZ =	4
endif

if	sizeC			; 4 byte code addresses
TXT_ADDR_SZ =	4
else				; 2 byte code addresses
TXT_ADDR_SZ =	2
endif


segpush	macro	object
if	sizeD
	push	es:(object)
else
	push	object
endif
	endm


bsegpush macro	object
if	sizeD
	push	object
else
	push	es:(object)
endif
	endm


segmov1	macro	to,from
if	sizeD
	mov	es:(to),from
else
	mov	to,from
endif
	endm


segmov2	macro	to,from
if	sizeD
	mov	to,es:(from)
else
	mov	to,from
endif
	endm


bsegmov1 macro	to,from
if	sizeD
	mov	to,from
else
	mov	es:(to),from
endif
	endm


bsegmov2 macro	to,from
if	sizeD
	mov	to,from
else
	mov	to,es:(from)
endif
	endm


; Big/Little Endian Definitions for Long Integers

ifdef	bigend			; Big Endian (hi word at low address)
LOWORD	equ	[2]
HIWORD	equ	[0]
else				; Little Endian (low word at low address)
LOWORD	equ	[0]
HIWORD	equ	[2]
endif


; All Model Definitions

BPARGBAS equ	TXT_ADDR_SZ+2	; offset from BP to first argument


; macro for windows fixup with retf #

return	macro	n
	org	$-1
if	sizeC
	db	0cah
else
	db	0c2h
endif
	dw	n
	endm
