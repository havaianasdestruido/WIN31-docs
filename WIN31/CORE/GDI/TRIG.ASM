	.xlist
	include cmacros.inc
        include gditype.inc
	.list

	ExternFP MulDiv


NormalizeAngleAX        macro
	xor	cx,cx			;; assume positive angle
        or      ax, ax
        jns     @F
	inc	cx			;; angle is negative
        neg     ax
@@:
        mov     bx,3600
	cmp	ax,bx			;; do we need to do MOD ?
	jb	@f			;; no.
        cwd                             ;; clear dx (we know ax is positive)
        div     bx                      ;; remainder in dx
	mov	ax,dx			;; get remainder
@@:
	jcxz	@f			;; for positive angle mod is enough
        sub     bx,ax                   ;; angle is 360 - angle
        mov     ax,bx                   ;; put result in ax
@@:
        endm
        

createSeg _TRIG,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,nothing


	include vecttext.h
	include vttable.inc

;--------------------------Public-Routine-------------------------------;
; INTEGER FAR PASCAL RSin(short,short)
; short R;
; short Angle;
;
; Given an angle in tenths of a degree, the sin of the angle is
; approximated and R * sin(Angle) is returned.
;
; Entry: per parameters.
;
; Returns: AX = R * sin(Angle)
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 10:59:00	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	RSin,<FAR,PUBLIC,NODATA>

	parmw	R
	parmw	Angle

cBegin

	mov	ax,Angle
        NormalizeAngleAX

	xor	dx,dx			;Don't want result negated
	mov	bx,ax			;If Angle <= 900
	sub	bx,900			;  return RTable(R,Angle)
	jle	RCos20

	sub	ax,1800 		;If Angle <= 1800
	jle	RCos10			;  return RTable(R,1800-Angle)

	dec	dx			;Want result negated
	sub	bx,1800 		;If Angle <= 2700
	jle	RCos20			;  return -RTable(R,Angle-1800)
	sub	ax,1800 		;Return -RTable(R,3600-Angle)

	neg	ax
        call    RTable    
cEnd

;--------------------------Public-Routine-------------------------------;
; INTEGER FAR PASCAL RCos(short,short)
; short R;
; short Angle;
;
; Given an angle in tenths of a degree, the cos of the angle is
; approximated and R * cos(Angle) is returned.
;
; Entry: per parameters.
;
; Returns: AX = R * cos(Angle)
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 10:59:00	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	RCos,<FAR,PUBLIC,NODATA>

	parmw	R
	parmw	Angle

cBegin

	mov	ax,Angle		;If Angle <= 900
        NormalizeAngleAX
	xor	dx,dx			;Don't want result negated

	sub	ax,900			;  return RTable(R,900-Angle)
	jle	RCos10

	dec	dx			;Want result negated
	mov	bx,ax			;If Angle <= 1800
	sub	bx,900			;  return -RTable(R,Angle-900)
	jle	RCos20

	sub	ax,1800 		;If Angle < 2700
	jl	RCos10			;  return -RTable(R,2700-Angle)

	inc	dx			;Don't want result negated
	jmp	short RCos20		;  return RTable(R,Angle-2700)


RCos10:
	neg	ax

RCos20:
        call    RTable    
cEnd


;--------------------------Public-Routine-------------------------------;
; RTable
;
; Compute (R * vttable[index]) / (10000).
;
; Entry: AX = index into vttable (Angle).
;	 DX = negate flag.
;
; Returns: AX = (R * vttable[index]) / (10000).
;
; Error Returns: None.
;
; Registers Destroyed: BX, CX, DX, flags.
;
; Registers Preserved: None.
;
; Calls: MulDiv
;
; History:
;  Thu 29-Jan-1987 11:23:57	-by-	Kent Settle	    [kentse]
; Added headers, comments and pseudo-code.
;-----------------------------------------------------------------------;

RTable	proc	near

	push	dx			;Save negation flag

	ifdef	INTERPOLATEDANGLES	;If interpolation

	push	di			;Interpolation
	cwd				;Compute Index/10
	mov	cx,10
	div	cx			; find 10th of degree in DX.
	mov	bx,ax
	shl	bx,1			; make it a word index.
	mov	di,vttable[bx]		;Get base value
	mov	ax,vttable+2[bx]	; find (difference between adjacent
	sub	ax,di			; index values) * (DX / 10).
	cCall	MulDiv,<dx,ax,cx>
	add	ax,di			; AX = interpolated sine value.
	mov	cx,10000
	cCall	MulDiv,<R,ax,cx>
	pop	di

	else

	mov	bx,ax
	shl	bx,1			;Make it a word index
	mov	cx,10000
	cCall	MulDiv,<R,vttable[bx],cx>

	endif


	pop	dx			;Negate result if needed
	xor	ax,dx
	sub	ax,dx
        ret
RTable	endp

sEnd	nres
end
