         page    ,132
;---------------------------Module-Header-------------------------------;
; Module Name: VTABLE.ASM
;
; Contains Code moved from C to assembly to speed up the VDMX look up
; routine, Em2FontHeight.
;
; Created: Mon 18 Nov 91
; Author:  Raymond E. Endres	[rayen]
;
;         Copyright (c) Microsoft Corporation 1987, 1989, 1991
;
;         All Rights Reserved
;-----------------------------------------------------------------------;

	.xlist
        .286
	.list

ifdef   WINDOWS
  SEG_TEXT_NAME equ _TEXT_T2
  SEG_DATA_NAME equ _DATA_T2
  CLASS_DATA    equ WORD PUBLIC 'FAR_DATA'
else
  SEG_TEXT_NAME equ _TEXT
  SEG_DATA_NAME equ _DATA
  CLASS_DATA    equ WORD PUBLIC 'DATA'
endif

ifdef       IN_ASM

SEG_TEXT_NAME    segment word public 'CODE'

            assume cs:SEG_TEXT_NAME
            assume es:nothing

jmps		equ	jmp short
numVtable	equ	WORD PTR [bp+10]
EM		equ	WORD PTR [bp+8]
pVtableOff	equ	DWORD PTR [bp+4]

SearchVtable proc NEAR PASCAL

	push	bp			;manual enter
	mov	bp,sp
	push	di

	les	bx,pVtableOff		;load segment & offset
	mov	di,numVtable		;load numVtable
	xor	dx,dx			;zero the counter
	mov	ax,EM			;load EM
	or	ax,ax			;is EM > 0?
	jle	NegEMLp
PosEMLp:
	cmp	di,dx			;is numVtable >= counter
	jle	FailedSearch
	mov	cx,WORD PTR es:[bx+2]	;yMax
	xchg	cl,ch
	sub	cl,BYTE PTR es:[bx+5]	;lo yMin
	sbb	ch,BYTE PTR es:[bx+4]	;hi yMin
	cmp	cx,ax			;(yMax - yMin) == EM
	je	DonePosEM
	jg	FailedSearch		;used ascending order to trap hole
	add	bx,6			;size of Vtable
	inc	dx
	jmps	PosEMLp
DonePosEM:
	mov	dx,WORD PTR es:[bx+2]	;yMax
	xchg	dl,dh
	mov	ax,WORD PTR es:[bx]	;yPelHeight
	xchg	al,ah
	jmps	DoneEM	
NegEMLp:
	cmp	di,dx			;is numVtable >= counter?
	jle	FailedSearch
	mov	cx,WORD PTR es:[bx]	;yPelHeight
	xchg	cl,ch
	add	cx,ax			;yPelHeight + EM
	je	DoneNegEM
	jg	FailedSearch		;used ascending order to trap hole
	add	bx,6			;size of Vtable
	inc	dx
	jmps	NegEMLp
DoneNegEM:
	mov	dx,WORD PTR es:[bx+2]	;yMax
	xchg	dl,dh
	mov	ax,WORD PTR es:[bx+4]	;yMin
	xchg	al,ah
	neg	ax			;wants a positive yMin
	jmps	DoneEM	
FailedSearch:
	xor	ax,ax			;return 0 ptr
	xor	dx,dx
DoneEM:		
	pop	di			;manual leave
	mov	sp,bp
	pop	bp
	ret	8
SearchVtable	endp

SEG_TEXT_NAME ends

endif	;IN_ASM

        end

