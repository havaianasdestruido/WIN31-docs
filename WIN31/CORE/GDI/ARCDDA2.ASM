; arcdda2.asm
;	SetupEllipse in this program called from arcdda1.c
;	This routine generate same curve with old one (arcdda.asm),
;	 but works well with ellipse whose center is not on pixel.
;					16 Mar. 1987 (SatoN MSKK)

	Title	ArcDDA
	%out	ArcDDA
	page	,132

;FIREWALLS	=	1

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdisim.inc
ifdef	FIREWALLS
	externFP	FatalExit
endif
	.list

createSeg _ARCDDA,nres,byte,public,CODE
.286p
sBegin	nres
assumes cs,nres
page

cProc	ArcMoveBlock,<PUBLIC>,<si,di,ds>
	parmD	lpSource
	parmD	lpDest
	parmW	SizeInPoint
cBegin
	lds	si,lpSource
	les	di,lpDest	
	mov	cx,SizeInPoint
	shl	cx,1
	cld
	rep	movsw
cEnd
	
	
cProc	UpsideDown,<PUBLIC>,<si,di,ds>
	parmD	lpStart
	parmD	lpEnd
cBegin
	lds	si,lpStart
	mov	di,word ptr (lpEnd)
Upside10:
	sub	di,4
	cmp	si,di
	jnc	UpsideRet
	mov	ax,[si]
	xchg	[di],ax
	mov	[si],ax
	mov	ax,[si+2]
	xchg	[di+2],ax
	mov	[si+2],ax
	add	si,4
	jmp	Upside10
UpsideRet:
cEnd		

cProc	UpsideDownCoord,<PUBLIC>,<si,di,ds>
	parmD	lpStart
	parmD	lpEnd
cBegin
	lds	si,lpStart
	mov	di,word ptr (lpEnd)
UpsideC10:
	sub	di,4
	cmp	si,di
	jnc	UpsideCRet
	mov	ax,[si]
	xchg	[di+2],ax
	mov	[si],ax
	mov	ax,[si+2]
	xchg	[di],ax
	mov	[si+2],ax
	add	si,4
	jmp	UpsideC10
UpsideCRet:
	jne	UpsideCEnd
	mov	ax,[si]
	xchg	[si+2],ax
	mov	[si],ax
UpsideCEnd:
cEnd		

;****************************************************************************
; main point generation loop
;****************************************************************************
;
;	short NEAR SetupEllipse(lpTable,lpTableMax,Xaxis,Yaxis);
;

cProc	SetupEllipse,<PUBLIC>,<si,di,ds>
	parmD	lpTable
	parmD	lpTableMax
	parmW	B
	parmW	A
	localW	pTableCur

	localV	Asquared,4
	localV	Bsquared,4
	localV	AsquaredB,8
	localV	TwoAsquared,4
	localV	TwoBsquared,4
	localV	D,8
	localV	DiffX,8
	localV	DiffY,8
	localV	Temp,8
	localV	Temp1,8

cBegin
	mov	ax,ss			;make it easy to work in stack segment
	mov	ds,ax

	; initialize local variables

	xor	bx,bx			;clear bx to use many times

	mov	ax,A			;Asquared = (long) A*A
	mul	ax
	mov	Asquared,ax
	mov	Asquared+2,dx
	shl	ax,1			;TwoAsquared = (long) 2*A*A
	rcl	dx,1
	mov	TwoAsquared,ax
	mov	TwoAsquared+2,dx

	mov	ax,B
	mul	word ptr Asquared	;AsquaredB = (dlong) A*A*B
	lea	si,AsquaredB
	call	dlong_mov
	mov	ax,B
	mul	word ptr Asquared+2
	add	AsquaredB+4,ax
	adc	AsquaredB+2,dx

	mov	di, si			;DiffY = (dlong) 2*A*A*B
	lea	si, DiffY
	call	dlong_cpy
	call	dlong_add

	mov	[DiffX],bx		;DiffX=(dlong)0
	mov	[DiffX+2],bx
	mov	[DiffX+4],bx
	mov	[DiffX+6],bx

	mov	ax,B			;Bsquared = (long) B*B
	mul	ax
	mov	Bsquared,ax
	mov	Bsquared+2,dx
	shl	ax,1			;TwoBsquared = (long) 2*B*B
	rcl	dx,1
	mov	TwoBsquared,ax
	mov	TwoBsquared+2,dx

	mov	ax,Asquared		;D = (dlong) A*A/4
	mov	dx,Asquared+2
	lea	si,D
	call	dlong_mov
	call	dlong_sar
	call	dlong_sar
	lea	di,Bsquared		;D += Bsquared
	call	dlong_ladd
	lea	di,AsquaredB		;D -= AsquaredB
	call	dlong_sub

	mov	ax,Asquared		;Temp = (Asquared-Bsquared)*3/2
	mov	dx,Asquared+2
	lea	si,Temp1
	call	dlong_mov		;first, Temp1 = Asquared-Bsquared
	lea	di,Bsquared
	call	dlong_lsub
	mov	di,si
	lea	si,Temp
	call	dlong_cpy		;now Temp = Temp1/2 + Temp1
	call	dlong_sar
	call	dlong_add


	; initialize registers
	; In this loop,	bx keeps relative position y
	;		dx keeps relative position x
	; bx = 0
	; dx = B

ifdef FIREWALLS
;-----------------------------------------------;
; Make sure bx is zero at this point		;
	or	bx,bx				;
	jz	bxzero				;
	cCall FatalExit,<bx>			;
bxzero:						;
endif						;
;-----------------------------------------------;

	mov	dx,B	
	les	ax,lpTable		;es = (HIWORD)lpTable
	mov	pTableCur,ax		;pTableCur = (LOWORD)lpTable

	; *** main point generation ***
loop1:	
	call	AddPoint		;plot point
	test	byte ptr D+1,80h 	;is D >= 0 ?
	jnz	up_x1			;jump if no

	dec	dx			;y--
	lea	si,DiffY		;dy -= TwoAsquared
	lea	di,TwoAsquared
	call	dlong_lsub
	mov	di,si			;D -= dy
	lea	si,D
	call	dlong_sub

up_x1:
	inc	bx			;x++
	lea	si,DiffX		;Diffx += TwoBsquared
	lea	di,TwoBsquared
	call	dlong_ladd
	mov	di,si			;D += bx + Bsquared
	lea	si,D
	call	dlong_add
	lea	di,Bsquared
	call	dlong_ladd

loop1test:

	lea	si,DiffX		;compare DiffX and DiffY
	lea	di,DiffY
	push	es			;save es and set to ds
	mov	ax,ds
	mov	es,ax
	mov	cx,4			;compare 4 words
	cld
	repe	cmpsw
	pop	es			;restore ds
	jb	loop1			;loop if DiffX < DiffY


loop1out:

	or	dx,dx
	js	quit

	lea	si,Temp			;Temp = (Temp-Diffx-Diffy)/2
	lea	di,DiffX
	call	dlong_sub
	lea	di,DiffY
	call	dlong_sub
	call	dlong_sar
	mov	di,si			;D += Temp
	lea	si,D
	call	dlong_add

	;Take care of a special case that sometimes adds an extra
	;pixel at 45 degrees

	test	byte ptr D+1,80h	;if D negative, okay
	jnz	loop2
	mov	di,pTableCur
	cmp	es:[di-4],dx		;check if y[-1]==y
	jz	up_x2			;skip pixel if yes

loop2:
	call	AddPoint		;plot point
	test	byte ptr D+1,80h 	;is D >= 0 ?
	jz	up_x2			;jump if yes

	inc	bx
	lea	si,DiffX		;DiffX += TwoBsquared
	lea	di,TwoBsquared
	call	dlong_ladd
	mov	di,si			;D += DiffX
	lea	si,D
	call	dlong_add

up_x2:
	dec	dx
	lea	si,DiffY		;DiffY -= TwoAsquared
	lea	di,TwoAsquared
	call	dlong_lsub
	mov	di,si
	lea	si,D			;D += Asquared - Diffy
	call	dlong_sub
	lea	di,Asquared
	call	dlong_ladd

	or	dx,dx
	jns	loop2

quit:

ifdef FIREWALLS
;-----------------------------------------------;
; Make sure last point is correct		;
	mov	di,pTableCur			;
	cmp	word ptr es:[di-4],0		;
	je	ok1				;
; x is not 0 at end				;
	cCall FatalExit,<1>			;
ok1:						;
	mov	ax,es:[di-2]			;
	cmp	ax,A				;
	je	ok2				;
; y is not A at end				;
	cCall FatalExit,<2>			;
ok2:						;
; Make sure first point is correct		;
	mov	di,word ptr (lpTable)		;
	mov	ax,es:[di]			;
	cmp	ax,B				;
	je	ok3				;
; x is not B at beginning			;
	cCall FatalExit,<4>			;
ok3:						;
	cmp	word ptr es:[di+2],0		;
	je	ok4				;
; y is not 0 at beginning			;
	cCall FatalExit,<8>			;
ok4:						;
endif						;
;-----------------------------------------------;


	mov	ax,pTableCur		;return number of points generated.
	sub	ax,word ptr (lpTable)
	shr	ax,1			;convert bytes to POINTs
	shr	ax,1
cEnd


AddPoint	proc	near
	mov	di,pTableCur
	mov	ax,word ptr (lpTable)	;is it first point or second point ?
	add	ax,8
	cmp	di,ax
	jc	AddNewPoint		;must be new point.
	cmp	es:[di-4],dx		;check if x[-1]==x 
	jz	ReplaceY		;replace y, if yes
	cmp	es:[di-2],bx		;check if y[-1]==y
	jz	ReplaceX		;replace x, if yes

	mov	si,es:[di-8]		;get x[-2]
	mov	ax,es:[di-4]		;get x[-1]
	sub	si,ax			;check if (x[-2]==x[-1])
	jz	AddNewPoint		;add new point if yes.
	sub	ax,dx			;get x[-1]-x
	xor	ax,si			;check if same direction
	js	AddNewPoint		;add new point, if no

	mov	si,es:[di-6]		;get y[-2]
	mov	ax,es:[di-2]		;get y[-1]
	sub	si,ax			;check if (y[-2]==y[-1])
	jz	AddNewPoint		;add new point if yes.
	sub	ax,bx			;get y[-1]-y
	xor	ax,si			;check if same direction
	jns	ReplaceXY		;replace X&Y, if yes
	
AddNewPoint:
	cmp	di,word ptr (lpTableMax);Check table overflow 
	jnc	AddRet			;return if overflow
	mov	es:[di],dx		;add new point
	mov	es:[di+2],bx
	add	di,4
	mov	pTableCur,di		;update pTableCur
AddRet:
	ret
ReplaceXY:
	mov	es:[di-4],dx		;replace x
	mov	es:[di-2],bx		;replace y
	ret
ReplaceY:
	cmp	es:[di-8],dx		;all 3 points has same Y ?
	jnz	AddNewPoint		;no.
	mov	es:[di-2],bx		;replace y
	ret
ReplaceX:
	cmp	es:[di-6],bx		;all 3 points has same X ?
	jnz	AddNewPoint		;no.
	mov	es:[di-4],dx		;replace x
	ret
AddPoint	endp

;******************************************************************************
; math support
; This module provides for double long arithmetic.
; When examining the equation for an ellipse it can easily be seen that
; the numbers involved can be quite large.
;
;	  X^2 * B^2 + Y^2 * A^2 = A^2 * B^2
;
; A & B represent the major and minor axis.
; Even a relatively small ellipse where A & B are equal to 300 will overflow
; a long variable in the equation. These routines provide for ellipses where
; A or B can be up to 32767.
;
; Note: Although this equation is not explicitly used to plot the arc or
;	ellipse, it does represent effective magnitudes.
;******************************************************************************

; add (dlong)[di] to (dlong)[si]

dlong_add:
	mov	ax,[di+6]
	add	[si+6],ax
	mov	ax,[di+4]
	adc	[si+4],ax
	mov	ax,[di+2]
	adc	[si+2],ax
	mov	ax,[di]
	adc	[si],ax
	ret

; add (long)[di] to (dlong)[si]

dlong_ladd:
	mov	ax,[di]
	add	[si+6],ax
	mov	ax,[di+2]
	adc	[si+4],ax
	adc	word ptr [si+2],0
	adc	word ptr [si],0
	ret

; subtract (dlong)[di] from (dlong)[si]

dlong_sub:
	mov	ax,[di+6]
	sub	[si+6],ax
	mov	ax,[di+4]
	sbb	[si+4],ax
	mov	ax,[di+2]
	sbb	[si+2],ax
	mov	ax,[di]
	sbb	[si],ax
	ret

; subtract (long)[di] from (dlong)[si]

dlong_lsub:
	mov	ax,[di]
	sub	[si+6],ax
	mov	ax,[di+2]
	sbb	[si+4],ax
	sbb	word ptr [si+2],0
	sbb	word ptr [si],0
	ret

; shift right [si]

dlong_sar:
	sar	word ptr [si],1
	rcr	word ptr [si+2],1
	rcr	word ptr [si+4],1
	rcr	word ptr [si+6],1
	ret

; copy (dlong)[di] to (dlong)[si]


dlong_cpy:
	mov	ax,[di]
	mov	[si],ax
	mov	ax,[di+2]
	mov	[si+2],ax
	mov	ax,[di+4]
	mov	[si+4],ax
	mov	ax,[di+6]
	mov	[si+6],ax
	ret

; mov dx:ax to [si]

dlong_mov:
	mov	word ptr [si],0
	mov	word ptr [si+2],0
	mov	[si+4],dx
	mov	[si+6],ax
	ret

sEnd	nres
end
