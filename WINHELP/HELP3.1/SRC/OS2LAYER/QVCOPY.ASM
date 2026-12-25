;:ts=8 
; qvcopy.asm:
;
; Copyright (C) Microsoft Corporation 1987, 1988.
; All Rights reserved.
;
; History
;   16-Sep-1990 RussPJ  Renamed QvCopy to QvAsmCopy, and replaced QvCopy
;                       with a C routine.  This is dead code and could
;                       be eliminated.


	;
	; Macro to replace popf instruction which can cause obscure bug
	; in i286 processors if interrupt flag is cleared both before
	; and after the instruction (ints are enabled *during* the popf)
	;
POPFF	macro
	push	cs
	call	iret_ins1
endm

_TEXT	SEGMENT  BYTE PUBLIC 'CODE'
_TEXT	ENDS
_DATA	SEGMENT  WORD PUBLIC 'DATA'
_DATA	ENDS
CONST	SEGMENT  WORD PUBLIC 'CONST'
CONST	ENDS
_BSS	SEGMENT  WORD PUBLIC 'BSS'
_BSS	ENDS
DGROUP	GROUP	CONST,	_BSS,	_DATA
	ASSUME  CS: _TEXT, DS: DGROUP, SS: DGROUP, ES: DGROUP

_TEXT	SEGMENT
        PUBLIC  _QvAsmCopy

stk_fm3	STRUC 
	bp3	dw	?
	retadr3 dd			?
	s_dst dd	?
	s_src	dd	?
	s_cnt	dw	?
stk_fm3	ENDS

iret_ins1:
	iret

_QvAsmCopy PROC            FAR
	push	bp
	mov	bp,sp

	pushf
	cld
	push	si
	push	di
	push	ds
	push	es

	mov	cx,[bp].s_cnt
	les	di,[bp].s_dst
	lds	si,[bp].s_src

	mov	ax,es
	mov	dx,ds
	cmp	ax,dx
	jne	move_forward
	cmp	di,si
	je	done
	jb	move_forward
	std
	add	di,cx
	add	si,cx
	dec	di
	dec	si
	test	cl,1
	jz	nobyte
	movsb
nobyte:
	dec	di
	dec	si
	jmp	short domove

move_forward:
	test	cl,1
	jz	domove
	movsb
domove:
	shr	cx,1
	jz	done
rep	movsw
done:
	cld
	pop	es
	pop	ds
	pop	di
	pop	si
	POPFF

	pop	bp
	ret

_QvAsmCopy ENDP

_TEXT	ENDS
	END
