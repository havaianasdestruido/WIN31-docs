        page    ,132
;---------------------------Module-Header-------------------------------;
; Module Name: MATH.ASM
;
; Contains FIXED point math routines.
;
; Created:  Sun 30-Aug-1987 19:28:30
; Author: Charles Whitmer [chuckwh]
;
;   Wed 14-Sep-1988 09:43:25 -by- Kirk Olynyk [kirko]
; Added header stuff for the PostScript people.
;
;         IBM/Microsoft Confidential
;
;         Copyright (c) IBM Corporation 1987, 1989
;         Copyright (c) Microsoft Corporation 1987, 1989
;
;         All Rights Reserved
;-----------------------------------------------------------------------;

        .286

ifdef   WINDOWS
  SEG_TEXT_NAME equ _TEXT_T2
  SEG_DATA_NAME equ _DATA_T2
  CLASS_DATA    equ 'FAR_DATA'
else
  SEG_TEXT_NAME equ _TEXT
  SEG_DATA_NAME equ _DATA
  CLASS_DATA    equ 'DATA'
endif



UQUAD	struc
uq0	dw	?
uq1	dw	?
uq2	dw	?
uq3	dw	?
UQUAD	ends

LONG	struc
lo	dw	?
hi	dw	?
LONG	ends

_FIXED286 segment word public 'CODE'
_FIXED286 ends

_FIXED286 segment word public 'CODE'
_FIXED286 ends

_FD_FILL  segment word public 'CODE'
_FD_FILL  ends

SEG_TEXT_NAME segment word public 'CODE'
        assume cs:SEG_TEXT_NAME
        assume ds:nothing
        assume es:nothing

;---------------------------Public-Routine------------------------------;
; Mul26Dot6                                                             ;
;									;
; Multiplies two 32 bit fixed point numbers.  F26Dot6 is a signed 32 bit;
; number with 26 bits of integer and 6 bits of fraction.                ;
;									;
; Entry:								;
;       F26Dot6 AX                                                      ;
;       F26Dot6 DX                                                      ;
; Returns:								;
;       AX = F26Dot6 x*y                                                ;
; Registers destroyed:							;
;       DX                                                              ;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;


@Mul26Dot6 proc pascal public

;       Setup the register

	or	ax, ax		    ; does, X is null
        jz      f26m_end

        cmp     dx, 40h             ; does Y is 1.0
        jz      f26m_end

	xchg	dx, ax
	or	ax, ax		    ; does, Y is null
        jz      f26m_end

	imul	dx
        add     ax, 020h            ; Add for rounding
        adc     dx, 0

        shr     ax, 6               ; setup to the right place
        shl     dx, 10
	or	ax, dx
f26m_end:
	ret
@Mul26Dot6 endp


;---------------------------Public-Routine------------------------------;
; Div26Dot6                                                             ;
;									;
; Divides two 32 bit fixed point numbers.  F26Dot6 is a signed 32 bit   ;
; number with 26 bits of integer and 6 bits of fraction.                ;
;									;
; Entry:								;
;       F26Dot6 AX                                                      ;
;       F26Dot6 DX                                                      ;
; Returns:								;
;       AX = F26Dot6 x/y                                                ;
; Registers destroyed:							;
;       DX, BX, CX                                                      ;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;


@Div26Dot6 proc pascal public uses si

        mov     bx, dx                      ;Save D
        cwd                                 ;N = N >=0 ? N : -N
        xor     ax, dx
        sub     ax, dx                      ;DX == -1 if negative

        mov     si, bx                      ;D = D >=0 ? D : -D
        sar     si, 15                      ;Sign extension
        xor     bx, si                      ;D > 0 ? D : -D/2
        sub     bx, si                      ;SI == -1 if negative
        xor     si, dx                      ;SI == -1 if N/D < 0

	mov	dx, ax
        sar     dx, 10
        shl     ax, 6
        mov     cx, bx                      ;Round the div N/D
        sar     cx, 1                       ;D/2
        add     ax, cx                      ;(N + D/2)
        adc     dx, 0

        div     bx                          ;Result in ax

        xor     ax, si                      ;Neg the result if necessary
        sub     ax, si

	ret

@Div26Dot6 endp

;---------------------------Public-Routine------------------------------;
; ShortFracMul                                                          ;
;									;
; Multiplies two 16 bit frac point numbers.  FRAC is a signed 16 bit	;
; number with 2 bits of integer and 14 bits of fraction.		;
;									;
; Entry:								;
;	FRAC AX 							;
;	FRAC DX 							;
; Returns:								;
;	EAX = FRAC x*y							;
; Registers destroyed:							;
;	EDX								;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;


@ShortFracMul proc pascal public

;       Setup the register

	or	ax, ax		    ; does, X is null
        jz      sfm_end

	cmp	dx, 4000h	    ; does Y is 1.0
        jz      sfm_end

	xchg	dx, ax
	or	ax, ax		    ; does, Y is null
        jz      sfm_end

	imul	dx
        add     ax, 02000h; Add for rounding
        adc     dx, 0

	shr	ax, 14	   ; setup to the right place
	shl	dx, 2
	or	ax, dx
sfm_end:
	ret
@ShortFracMul endp
;---------------------------Public-Routine------------------------------;
; ShortFracDiv                                                          ;
;									;
; Divides two 16 bit frac point numbers.  FRAC is a signed 16 bit	;
; number with 2 bits of integer and 14 bits of fraction.		;
;									;
; Entry:								;
;       FRAC AX                                                         ;
;       FRAC DX                                                         ;
; Returns:								;
;	AX = FRAC x/y							;
; Registers destroyed:							;
;       DX, CX                                                          ;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

@ShortFracDiv proc pascal public uses si

        mov     bx, dx                      ;Save D
        cwd                                 ;N = N >=0 ? N : -N
        xor     ax, dx
        sub     ax, dx                      ;DX == -1 if negative

        mov     si, bx                      ;D = D >=0 ? D : -D
        sar     si, 15                      ;Sign extension
        xor     bx, si                      ;D > 0 ? D : -D/2
        sub     bx, si                      ;SI == -1 if negative
        xor     si, dx                      ;SI == -1 if N/D < 0

	mov	dx, ax
        sar     dx, 2
        shl     ax, 14
        mov     cx, bx                      ;Round the div N/D
        sar     cx, 1                       ;D/2
        add     ax, cx                      ;(N + D/2)
        adc     dx, 0

        div     bx                          ;Result in ax

        xor     ax, si                      ;Neg the result if necessary
        sub     ax, si

	ret

@ShortFracDiv endp

;---------------------------Public-Routine------------------------------;
; MulDivShorts                                                          ;
;									;
; X * Y / Z of 3 16 bit numbers.                                        ;
;									;
; Entry:								;
;       signed AX                                                       ;
;       signed DX                                                       ;
;       signed BX                                                       ;
; Returns:								;
;       AX = FRAC x*y/z                                                 ;
; Registers destroyed:							;
;	DX								;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

@MulDivShorts proc pascal public uses si

        mov     cx, ax                      ;A = A >=0 ? A : -A
        sar     cx, 15                      ;
        xor     ax, cx                      ;
        sub     ax, cx                      ;CX == -1 if negative

        mov     si, dx                      ;A = A >=0 ? A : -A
        sar     si, 15                      ;
        xor     dx, si                      ;
        sub     dx, si                      ;CX == -1 if negative
        xor     cx, si

        imul    dx

        mov     si, bx                      ;D = D >=0 ? D : -D
        sar     si, 15                      ;Sign extension
        xor     bx, si                      ;D > 0 ? D : -D/2
        sub     bx, si                      ;SI == -1 if negative
        xor     si, cx                      ;SI == -1 if N/D < 0

        mov     cx, bx                      ;Round the div N/D
        sar     cx, 1                       ;D/2
        add     ax, cx                      ;(N + D/2)
        adc     dx, 0

        div     bx                          ;Result in ax

        xor     ax, si                      ;Neg the result if necessary
        sub     ax, si

	ret

@MulDivShorts endp


SEG_TEXT_NAME ENDS

_FIXED286 SEGMENT

        assume cs:_FIXED286
        assume ds:nothing
        assume es:nothing


;---------------------------Public-Routine------------------------------;
; ulNormalize
;
; Normalizes a ULONG so that the highest order bit is 1.  Returns the
; number of shifts done.  Also returns ZF=1 if the ULONG was zero.
;
; Entry:
;	DX:AX = ULONG
; Returns:
;	DX:AX = normalized ULONG
;	CX    = shift count
;	ZF    = 1 if the ULONG is zero, 0 otherwise
; Registers Destroyed:
;	none
; History:
;  Mon 25-Jan-1988 22:07:03  -by-  Charles Whitmer [chuckwh]
; Wrote it.
;-----------------------------------------------------------------------;

ulNormalize proc

; shift by words

	xor	cx,cx
	or	dx,dx
	js	ulNormalize_exit
	jnz	top_word_ok
	xchg	ax,dx
	or	dx,dx
	jz	ulNormalize_exit	; the zero exit
	mov	cl,16
	js	ulNormalize_exit
top_word_ok:

; shift by bytes

	or	dh,dh
	jnz	top_byte_ok
	mov	dh,dl
	mov	dl,ah
	mov	ah,al
	xor	al,al
	add	cl,8
	or	dh,dh
	js	ulNormalize_exit
top_byte_ok:

; do the rest by bits

	inc	cx
	add	ax,ax
	adc	dx,dx
	js	ulNormalize_exit
	inc	cx
	add	ax,ax
	adc	dx,dx
	js	ulNormalize_exit
	inc	cx
	add	ax,ax
	adc	dx,dx
	js	ulNormalize_exit
	inc	cx
	add	ax,ax
	adc	dx,dx
	js	ulNormalize_exit
	inc	cx
	add	ax,ax
	adc	dx,dx
	js	ulNormalize_exit
	inc	cx
	add	ax,ax
	adc	dx,dx
	js	ulNormalize_exit
	inc	cx
	add	ax,ax
	adc	dx,dx
ulNormalize_exit:
        ret

ulNormalize endp

;---------------------------Public-Routine------------------------------;
; idmul
;
; This is an extended precision multiply routine, intended to emulate
; 80386 imul instruction.
;
; Entry:
;	DX:AX = LONG
;	CX:BX = LONG
; Returns:
;	DX:CX:BX:AX = QUAD product
; Registers Destroyed:
;	none
; History:
;  Tue 26-Jan-1988 23:47:02  -by-  Charles Whitmer [chuckwh]
; Wrote it.
;-----------------------------------------------------------------------;

idmul  proc pascal public uses si di
        local   qTemp:UQUAD

; put one argument in safe registers

	mov	si,dx
	mov	di,ax

; do the low order unsigned product

	mul	bx
	mov	qTemp.uq0,ax
	mov	qTemp.uq1,dx

; do the high order signed product

	mov	ax,si
	imul	cx
	mov	qTemp.uq2,ax
	mov	qTemp.uq3,dx

; do a mixed product

	mov	ax,si
	cwd
	and	dx,bx
	sub	qTemp.uq2,dx		; adjust for sign bit
	sbb	qTemp.uq3,0
	mul	bx
	add	qTemp.uq1,ax
	adc	qTemp.uq2,dx
	adc	qTemp.uq3,0

; do the other mixed product

	mov	ax,cx
	cwd
	and	dx,di
	sub	qTemp.uq2,dx
	sbb	qTemp.uq3,0
	mul	di

; pick up the answer

	mov	bx,ax
	mov	cx,dx
	xor	dx,dx
	mov	ax,qTemp.uq0
	add	bx,qTemp.uq1
	adc	cx,qTemp.uq2
        adc     dx,qTemp.uq3
        ret
idmul   endp

;---------------------------Public-Routine------------------------------;
; iqdiv
;
; This is an extended precision divide routine which is intended to
; emulate the 80386 64 bit/32 bit IDIV instruction.  We don't have the
; 32 bit registers to work with, but we pack the arguments and results
; into what registers we do have.  We will divide two signed numbers
; and return the quotient and remainder.  We will do INT 0 for overflow,
; just like the 80386 microcode.  This should ease conversion later.
; Unlike the 80386 64 bit/32 bit IDIV instruction, this routine will
; return an overflow (or do an INT 0) if the quotient is negative infinity.
;
; This routine just keeps track of the signs and calls qdiv to do the
; real work.
;
; Warning:  This routine uses BP as a local variable.
;
; Entry:
;	DX:CX:BX:AX = QUAD Numerator
;	SI:DI	    = LONG Denominator
; Returns:
;	DX:AX = quotient
;	CX:BX = remainder
; Registers Destroyed:
;	DI,SI
; History:
;  Thu 04-Aug-1988 14:57:01 -by-  Lee A. Newberg [leen]
; Uses BP to store the flags instead of a local variable.
;
;  Tue 26-Jan-1988 02:49:19  -by-  Charles Whitmer [chuckwh]
; Wrote it.
;-----------------------------------------------------------------------;

WIMP	equ	1

IQDIV_RESULT_SIGN	equ	1
IQDIV_REM_SIGN		equ	2

iqdiv  proc pascal uses BP

; BP will store bits indicating if the quotient and remainder need to be
; negated.

	xor	bp,bp

; take the absolute value of the denominator

	or	si,si
	jns	denominator_is_cool
	xor	bp,IQDIV_RESULT_SIGN
	not	si
	neg	di
	sbb	si,-1

; SI:DI is now unsigned so possible overflow is unimportant.

denominator_is_cool:

; take the absolute value of the numerator

	or	dx,dx
	jns	numerator_is_cool
	xor	bp,IQDIV_RESULT_SIGN + IQDIV_REM_SIGN
	not	dx
	not	cx
	not	bx
	neg	ax
	sbb	bx,-1
	sbb	cx,-1
	sbb	dx,-1

; DX:CX:BX:AX is now unsigned so possible overflow is unimportant.

numerator_is_cool:

; do the unsigned division

	call	qdiv
ifdef WIMP
	jo	iqdiv_exit
endif

; check for overflow

	or	dx,dx
	jns	have_a_bit_to_spare
ifdef WIMP
	mov	ah,80h
	dec	ah
	jmp	short iqdiv_exit
else
	int	0			; You're toast, Jack!
endif
have_a_bit_to_spare:

; negate the result, if required

	test	bp,IQDIV_RESULT_SIGN
	jz	result_is_done
	not	dx
	neg	ax
	sbb	dx,-1
result_is_done:

; negate the remainder, if required

	test	bp,IQDIV_REM_SIGN
	jz	remainder_is_done
	not	cx
	neg	bx
	sbb	cx,-1

; Can't overflow because this number is closer to zero than the
; denominator.

remainder_is_done:
iqdiv_exit:
        ret

iqdiv   endp

;---------------------------Public-Routine------------------------------;
; qdiv
;
; This is an extended precision divide routine which is intended to
; emulate the 80386 64 bit/32 bit DIV instruction.  We don't have the
; 32 bit registers to work with, but we pack the arguments and results
; into what registers we do have.  We will divide two unsigned numbers
; and return the quotient and remainder.  We will do INT 0 for overflow,
; just like the 80386 microcode.  This should ease conversion later.
;
; Entry:
;	DX:CX:BX:AX = UQUAD Numerator
;	SI:DI	    = ULONG Denominator
; Returns:
;	DX:AX = quotient
;	CX:BX = remainder
; Registers Destroyed:
;	none
; History:
;  Tue 26-Jan-1988 00:02:09  -by-  Charles Whitmer [chuckwh]
; Wrote it.
;-----------------------------------------------------------------------;

qdiv    proc pascal    public uses si di
        local   uqNumerator:UQUAD
        local   ulDenominator:LONG
        local   ulQuotient:LONG
        local   cShift:word

; stuff the quad word into local memory

	mov	uqNumerator.uq0,ax
	mov	uqNumerator.uq1,bx
	mov	uqNumerator.uq2,cx
	mov	uqNumerator.uq3,dx

; check for overflow

qdiv_restart:
	cmp	si,dx
	ja	qdiv_no_overflow
	jb	qdiv_overflow
	cmp	di,cx
	ja	qdiv_no_overflow
qdiv_overflow:
ifdef WIMP
	mov	ah,80h
	dec	ah
	jmp	qdiv_exit
else
	int	0			; You're toast, Jack!
	jmp	qdiv_restart
endif
qdiv_no_overflow:

; check for a zero Numerator

	or	ax,bx
	or	ax,cx
	or	ax,dx
	jz	qdiv_exit_relay 	; quotient = remainder = 0

; handle the special case when the denominator lives in the low word

	or	si,si
	jnz	qdiv_not_that_special

; calculate (DX=0):CX:BX:uqNumerator.uq0 / (SI=0):DI

	cmp	di,1			; separate out the trivial case
	jz	qdiv_by_one
	xchg	dx,cx			; CX = remainder.hi = 0
	mov	ax,bx
	div	di
	mov	bx,ax			; BX = quotient.hi
	mov	ax,uqNumerator.uq0
	div	di			; AX = quotient.lo
	xchg	bx,dx			; DX = quotient.hi, BX = remainder.lo
ifdef WIMP
	or	ax,ax		; clear OF
endif
qdiv_exit_relay:
	jmp	qdiv_exit

; calculate (DX=0):(CX=0):BX:uqNumerator.uq0 / (SI=0):(DI=1)

qdiv_by_one:
	xchg	dx,bx			; DX = quotient.hi, BX = remainder.lo = 0
	mov	ax,uqNumerator.uq0	; AX = quotient.lo
	jmp	qdiv_exit
qdiv_not_that_special:

; handle the special case when the denominator lives in the high word

	or	di,di
	jnz	qdiv_not_this_special_either

; calculate DX:CX:BX:uqNumerator.uq0 / SI:(DI=0)

	cmp	si,1			; separate out the trivial case
	jz	qdiv_by_10000h
	mov	ax,cx
	div	si
	mov	cx,ax			; CX = quotient.hi
	mov	ax,bx
	div	si			; AX = quotient.lo
	xchg	cx,dx			; DX = quotient.hi, CX = remainder.hi
	mov	bx,uqNumerator.uq0	; BX = remainder.lo
ifdef WIMP
	or	ax,ax		; clear OF
endif
	jmp	qdiv_exit

; calculate (DX=0):CX:BX:uqNumerator.uq0 / (SI=1):(DI=0)

qdiv_by_10000h:
	xchg	cx,dx			; DX = quotient.hi, CX = remainder.hi = 0
	mov	ax,bx			; AX = quotient.lo
	mov	bx,uqNumerator.uq0	; BX = remainder.lo
	jmp	qdiv_exit
qdiv_not_this_special_either:

; normalize the denominator

	mov	dx,si
	mov	ax,di
        call    ulNormalize          ; DX:AX = normalized denominator
	mov	cShift,cx		; CX < 16
	mov	ulDenominator.lo,ax
	mov	ulDenominator.hi,dx


; shift the Numerator by the same amount

	jcxz	qdiv_numerator_is_shifted
	mov	si,-1
	shl	si,cl
	not	si			; SI = mask
	mov	bx,uqNumerator.uq3
	shl	bx,cl
	mov	ax,uqNumerator.uq2
	rol	ax,cl
	mov	di,si
	and	di,ax
	or	bx,di
	mov	uqNumerator.uq3,bx
	xor	ax,di
	mov	bx,uqNumerator.uq1
	rol	bx,cl
	mov	di,si
	and	di,bx
	or	ax,di
	mov	uqNumerator.uq2,ax
	xor	bx,di
	mov	ax,uqNumerator.uq0
	rol	ax,cl
	mov	di,si
	and	di,ax
	or	bx,di
	mov	uqNumerator.uq1,bx
	xor	ax,di
	mov	uqNumerator.uq0,ax
qdiv_numerator_is_shifted:

; set up registers for division

	mov	dx,uqNumerator.uq3
	mov	ax,uqNumerator.uq2
	mov	di,uqNumerator.uq1
	mov	cx,ulDenominator.hi
	mov	bx,ulDenominator.lo

; check for case when Denominator has only 16 bits

	or	bx,bx
	jnz	qdiv_must_do_long_division
	div	cx
	mov	si,ax
	mov	ax,uqNumerator.uq1
	div	cx
	xchg	si,dx			; DX:AX = quotient
	mov	di,uqNumerator.uq0	; SI:DI = remainder (shifted)
	jmp	short qdiv_unshift_remainder
qdiv_must_do_long_division:

; do the long division, part I

	cmp	dx,cx			; we only know that DX:AX < CX:BX!
	jb	qdiv_first_division_is_safe
	mov	ulQuotient.hi,0 	; i.e. 10000h, our guess is too big
	mov	si,ax
	sub	si,bx			; ... remainder is negative
	jmp	short qdiv_first_adjuster
qdiv_first_division_is_safe:
	div	cx
	mov	ulQuotient.hi,ax
	mov	si,dx
	mul	bx			; fix remainder for low order term
	sub	di,ax
	sbb	si,dx
	jnc	qdiv_first_adjuster_done ; The remainder is UNSIGNED!  We have
qdiv_first_adjuster:			; to use the carry flag to keep track
	dec	ulQuotient.hi		; of the sign.	The adjuster loop
	add	di,bx			; watches for a change to the carry
	adc	si,cx			; flag which would indicate a sign
	jnc	qdiv_first_adjuster	; change IF we had more bits to keep
qdiv_first_adjuster_done:		; a sign in.

; do the long division, part II

	mov	dx,si
	mov	ax,di
	mov	di,uqNumerator.uq0
	cmp	dx,cx			; we only know that DX:AX < CX:BX!
	jb	qdiv_second_division_is_safe
	mov	ulQuotient.lo,0 	; i.e. 10000h, our guess is too big
	mov	si,ax
	sub	si,bx			; ... remainder is negative
	jmp	short qdiv_second_adjuster
qdiv_second_division_is_safe:
	div	cx
	mov	ulQuotient.lo,ax
	mov	si,dx
	mul	bx			; fix remainder for low order term
	sub	di,ax
	sbb	si,dx
	jnc	qdiv_second_adjuster_done
qdiv_second_adjuster:
	dec	ulQuotient.lo
	add	di,bx
	adc	si,cx
	jnc	qdiv_second_adjuster
qdiv_second_adjuster_done:
	mov	ax,ulQuotient.lo
	mov	dx,ulQuotient.hi

; unshift the remainder in SI:DI

qdiv_unshift_remainder:
	mov	cx,cShift
	jcxz	qdiv_remainder_unshifted
	mov	bx,-1
	shr	bx,cl
	not	bx
	shr	di,cl
	ror	si,cl
	and	bx,si
	or	di,bx
	xor	si,bx
qdiv_remainder_unshifted:
	mov	cx,si
	mov	bx,di
ifdef WIMP
	or	ax,ax		; clear OF
endif
qdiv_exit:
        ret
qdiv    endp

;---------------------------Public-Routine------------------------------;
; FixMul								;
;									;
; Multiplies two FIXED numbers by multiplying them as LONGs, and then	;
; making sure the result is all in the middle 32 bits.			;
;									;
; Entry:								;
;       FIXED x                                                         ;
;	FIXED y 							;
; Returns:								;
;	DX.AX,BX = FIXED and 16 more bits of precision			;
; Error returns:							;
;	OF = 1								;
; Registers Destroyed:							;
;	CX								;
; History:								;
;  Tue 24-May-1988 01:28:18  -by-  Charles Whitmer [chuckwh]		;
; Modified idmul to get this.  The old multiply_fixed, as clever as it	;
; was, could not multiply 7FFF.FFF9 x 1.0000.  The 7FFF would overflow	;
; on the conversion to SPLIT.						;
;-----------------------------------------------------------------------;

FixMul16 proc far pascal public, ulX:dword, ulY:dword

;       Setup the register

        mov     ax, word ptr ulX
        mov     dx, word ptr ulX+2
        mov     bx, word ptr ulY
	mov	cx, word ptr ulY+2

        call    idmul
        add     ax, 8000h       ;do rounding
        adc     bx, 0           ;propagate the carry
        adc     cx, 0           ;propagate the carry

        mov     dx, cx          ;setup the register
        mov     ax, bx
        ret
FixMul16 endp

;---------------------------Public-Routine------------------------------;
; FixMulDiv                                                             ;
;									;
; Multiplies two 32 bit fixed point numbers.  FIXED is a signed 32 bit	;
; number with 16 bits of integer and 16 bits of fraction.		;
;									;
; Entry:								;
;	FIXED x 							;
;	FIXED y 							;
;       FIXED z                                                         ;
; Returns:								;
;	EAX = FIXED x*y 						;
; Registers destroyed:							;
;	EDX								;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

FixMulDiv16 proc far pascal public uses si di bp, ulX:dword, ulY:dword, ulD:dword

;       Setup the register

        mov     ax, word ptr ulX
        mov     dx, word ptr ulX+2
        mov     bx, word ptr ulY
	mov	cx, word ptr ulY+2

        call    idmul

        mov     di,word ptr ulD
        mov     si,word ptr ulD+2       ; SI:DI = denominator

        mov     bp, dx                      ;N = N >=0 ? N : -N
        sar     bp, 16                      ;BP sign -
        xor     ax, bp
        xor     bx, bp
        xor     cx, bp
        xor     dx, bp
        sub     ax, bp                      ;
        sbb     bx, bp                      ;   DX:CX:BX:AX  |N|
        sbb     cx, bp                      ;BP == -1 if Neg else 0
        sbb     dx, bp                      ;
        push    ax

        mov     ax, si
        sar     ax, 16                      ;AX == -1
        xor     si, ax
        xor     di, ax
        sub     di, ax                      ;   SI:DI  |D|
        sbb     si, ax

        xor     bp, ax                      ;BP == -1 if N/D < 0
        pop     ax

        push    si
        push    di                          ;Round the div N/D
        sar     si, 1                       ;D/2
        rcr     di, 1
        add     ax, di                      ;(N + D/2)
        adc     bx, si
        adc     cx, 0
        adc     dx, 0
        pop     di
        pop     si
                                            ; DX:CX:BX:AX = |numerator| << 16
        call    iqdiv                       ; SI:DI       = |denominator|

        xor     ax, bp                      ;neg the result if necessary
        xor     dx, bp
        sub     ax, bp
        sbb     dx, bp

        ret

FixMulDiv16 endp


;---------------------------Public-Routine------------------------------;
; FixDiv
;
; Computes the FIXED quotient of two SIGNED longs.  Works by noting
; that all we want is 16 bits of fraction tacked onto the quotient.
; To get this, we multiply the numerator by 10000h, and let iqdiv do the
; rest.
;
; Entry:
;       ulN   = SIGNED long or (SIGNED) FIXED numerator
;	ulD   = SIGNED long or (SIGNED) FIXED denominator
; Returns:
; 	OF = 0
;	  DX:AX = (SIGNED) FIXED quotient
; Error Returns:
;	OF = 1		;!!! for now !!!
; Registers Destroyed:
;	BX,CX
; History:
;  Mon 02-May-1988 19:43:47  -by-  Charles Whitmer [chuckwh]
; !!! We should put proper rounding in here.  I would do it now, but I
; !!! can't think of a method involving less than 10 more instructions.
;
;  Tue 26-Jan-1988 03:24:56  -by-  Charles Whitmer [chuckwh]
; Gutted it to put it out of its misery.  The qdiv/iqdiv routines
; seem much more supportable, and less of a special case hack.
;
;  Thu 8-Jan-88 18:50 Mike Harrington [mikehar]
; Changed this to a routine and removed temp entry points.
;
;  Sun 30-Aug-1987 20:00:06  -by-  Charles Whitmer [chuckwh]
; Fixed the overflow problem with the last division for the lower
; 16 bits of the answer.  See description below.
;
;  Fri 14-Aug-1987 15:28:14  -by-  Charles Whitmer [chuckwh]
; Added check for SPLIT.
;
;  Thu 30-Jul-1987 14:59:20  -by-  Charles Whitmer [chuckwh]
; Negate the FIXED instead of the SPLIT at the end.
;
;  Wed 29-Jul-1987		-by-   Martin Picha	   [martinpi]
; Added check for negation of xxxx.8000 (this is an exception).
;
;  Sat May 16, 1987 00:34:17a  -by-  Charles Whitmer [chuckwh]
; Wrote it.
;-----------------------------------------------------------------------;

FixDiv16 proc far pascal public uses di si bp, ulN:dword, ulD:dword

;       Setup the register

        xor     ax, ax
        mov     bx, word ptr ulN
        mov     cx, word ptr ulN+2
        mov     dx, cx
        sar     dx, 16                      ;DX:CX:BX:CX N as 32.32
        mov     di, word ptr ulD            ; SI:DI = denominator
        mov     si, word ptr ulD+2

;
;       Perform DX:CX:BX:AX div SI:DI
;

FixDiv_1 label near
        mov     bp, dx                      ;N = N >=0 ? N : -N
        sar     bp, 16                      ;BP sign -
        xor     ax, bp
        xor     bx, bp
        xor     cx, bp
        xor     dx, bp
        sub     ax, bp                      ;
        sbb     bx, bp                      ;   DX:CX:BX:AX  |N|
        sbb     cx, bp                      ;BP == -1 if Neg else 0
        sbb     dx, bp                      ;
        push    ax

        mov     ax, si
        sar     ax, 16                      ;AX == -1
        xor     si, ax
        xor     di, ax
        sub     di, ax                      ;   SI:DI  |D|
        sbb     si, ax

        xor     bp, ax                      ;BP == -1 if N/D < 0
        pop     ax

        push    si
        push    di                          ;Round the div N/D
        sar     si, 1                       ;D/2
        rcr     di, 1
        add     ax, di                      ;(N + D/2)
        adc     bx, si
        adc     cx, 0
        adc     dx, 0
        pop     di
        pop     si
                                            ; DX:CX:BX:AX = |numerator| << 16
        call    iqdiv                       ; SI:DI       = |denominator|

        xor     ax, bp                      ;neg the result if necessary
        xor     dx, bp
        sub     ax, bp
        sbb     dx, bp

        ret

FixDiv16 endp

;---------------------------Public-Routine------------------------------;
; FracDiv                                                               ;
;									;
; Divides two 16 bit frac point numbers.  FRAC is a signed 16 bit	;
; number with 2 bits of integer and 14 bits of fraction.		;
;									;
; Entry:								;
;       FRAC AX                                                         ;
;       FRAC DX                                                         ;
; Returns:								;
;	AX = FRAC x/y							;
; Registers destroyed:							;
;       DX, CX                                                          ;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

FracDiv16 proc far pascal public uses di si bp, ulN:dword, ulD:dword

        mov     dx, word ptr ulN+2      ;Take a 2.30 and makes it a 4.60
        mov     cx, word ptr ulN
        xor     bx, bx
        sar     dx, 1
        rcr     cx, 1
        rcr     bx, 1
        sar     dx, 1
        rcr     cx, 1
        rcr     bx, 1
        xor     ax, ax                  ;4.60 in DX:CX:BX:AX

        mov     di,word ptr ulD
        mov     si,word ptr ulD+2       ;SI:DI = denominator
        jmp     short FixDiv_1          ;doit

FracDiv16 endp

;---------------------------Public-Routine------------------------------;
; FracMul								;
;									;
; Multiplies two 16 bit frac point numbers.  FRAC is a signed 16 bit	;
; number with 2 bits of integer and 14 bits of fraction.		;
;									;
; Entry:								;
;	FRAC AX 							;
;	FRAC DX 							;
; Returns:								;
;	EAX = FRAC x*y							;
; Registers destroyed:							;
;	EDX								;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

FracMul16 proc far pascal public, ulX:dword, ulY:dword

;       Setup the register


        mov     ax, word ptr ulX
        mov     dx, word ptr ulX+2
        mov     bx, word ptr ulY
	mov	cx, word ptr ulY+2

        call    idmul
        add     bx, 02000h; Add for rounding
        adc     cx, 0
        adc     dx, 0

        shl     bx, 1      ; setup to the right place
        rcl     cx, 1
        rcl     dx, 1
        shl     bx, 1
        rcl     cx, 1
        rcl     dx, 1
        mov     ax, cx
        ret

FracMul16 endp

;---------------------------Public-Routine------------------------------;
; FracSqrt16
;
; Computes the Fract square root of a Fract using Newton's method.
;
; This routine will occasionally give a different result from
; the old_square_root routine.	This is caused by a very small lack of
; precission.  For instance, the square root of 1.0001h is approximately
; 1.00007FFh.  This routine calculates it to be 1.0000800.  Hence when
; we round it off and put it in a fixed point we get 1.0001 instead
; of 1.0000.
;
; Entry:
;	DX:AX = number to square root
; Returns:
;	DX:AX = square root of input
;	Zero flag set if the output (and the input) are zero.
; Error Returns:
;	OF = 1, DX:AX = 0	if input is negative
; Registers Destroyed:
;	BX,CX
; Registers Preserved:
;	DS,ES,SI,DI
; History:
;  Tue 02-Aug-1988 12:50:30 -by-  Lee A. Newberg [leen]
; Wrote it.
;-----------------------------------------------------------------------;

FracSqrt16 proc far pascal public uses si di, ulX:dword

        mov     ax, word ptr ulX
        mov     dx, word ptr ulX+2
        call    ulNormalize
        jz      lee_root_exit

input_non_zero:
	shr	cx,1
	jc	even_shifts
	dec	cx
	shr	dx,1
	rcr	ax,1
even_shifts:
	shr	dx,1
	rcr	ax,1

; Let SI:DI = the normalized square

	push	cx		; Save the number of shifts
	mov	di,ax
	mov	si,dx		; SI:DI = the input

; First find the square root of the *integer* DX:AX.
; We will use Newton's method.

; Zeroth guess is 8000

	mov	bx,dx
	add	bh,40h

; SI:DI = the normalized square
; BX = first guess = ((square / zeroth_guess) + zeroth_guess) / 2

; second_guess = ((square / first_guess) + first_guess) / 2

	div	bx
	add	bx,ax
	rcr	bx,1

; SI:DI = the normalized square
; BX = second guess
; third_guess = ((square / second_guess) + second_guess) / 2

	mov	ax,di
	mov	dx,si
	div	bx
	add	bx,ax
	rcr	bx,1

; SI:DI = the normalized square
; BX = third guess.  Now we'll go for some more precision.
; That is, we'll remember that we're working with fixed point
; numbers rather than integers.

	mov	ax,di
	mov	dx,si
	div	bx
	mov	cx,ax		; CX = high part of quotient
	xor	ax,ax
	div	bx		; AX = low part of quotient
	mov	dx,cx		; DX = high part of quotient

; Now average BX:0000 and DX:AX

	add	dx,bx
	rcr	dx,1
	rcr	ax,1

unnormalize:
	pop	cx		; Restore the number of shifts.

; 0 = half the number of bits in the integer part of a fract - 1

;       add     cl,0
	test	cl,10h
	jz	@F
	mov	ax,dx
	xor	dx,dx
@@:
	test	cl,8
	jz	@F
	mov	al,ah
	mov	ah,dl
	mov	dl,dh
	xor	dh,dh
@@:
	and	cl,7
	jz	@F
	mov	bx,-1
	shr	bx,cl
	not	bx
	shr	ax,cl
	ror	dx,cl
	and	bx,dx
	xor	dx,bx
	or	ax,bx
@@:

; DX:AX = double our answer.  Half it with round off

	rcr	dx,1
	rcr	ax,1
	adc	ax,0
	adc	dx,0
lee_root_exit:
        ret
FracSqrt16 endp

_FIXED286 ENDS

_FD_FILL  segment word public 'CODE'
        assume cs:_FD_FILL

;---------------------------Public-Routine------------------------------;
; MulDivShortsCV                                                        ;
;									;
; X * Y / Z of 3 16 bit numbers.                                        ;
;									;
; Entry:								;
;       signed AX                                                       ;
;       signed DX                                                       ;
;       signed BX                                                       ;
; Returns:								;
;       AX = FRAC x*y/z                                                 ;
; Registers destroyed:							;
;	DX								;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

@MulDivShortsCV proc pascal public

        push    si

        mov     cx, ax                      ;A = A >=0 ? A : -A
        sar     cx, 15                      ;
        xor     ax, cx                      ;
        sub     ax, cx                      ;CX == -1 if negative

        mov     si, dx                      ;A = A >=0 ? A : -A
        sar     si, 15                      ;
        xor     dx, si                      ;
        sub     dx, si                      ;CX == -1 if negative
        xor     cx, si

        imul    dx

        mov     si, bx                      ;D = D >=0 ? D : -D
        sar     si, 15                      ;Sign extension
        xor     bx, si                      ;D > 0 ? D : -D/2
        sub     bx, si                      ;SI == -1 if negative
        xor     si, cx                      ;SI == -1 if N/D < 0

        mov     cx, bx                      ;Round the div N/D
        sar     cx, 1                       ;D/2
        add     ax, cx                      ;(N + D/2)
        adc     dx, 0

        div     bx                          ;Result in ax

        xor     ax, si                      ;Neg the result if necessary
        sub     ax, si

        pop     si
	ret

@MulDivShortsCV endp

_FD_FILL  ends

        end
