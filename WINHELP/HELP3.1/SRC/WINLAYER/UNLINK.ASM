;:ts=8
; io.asm:
;
; Copyright (C) Microsoft Corporation 1987, 1988.
; All Rights reserved.
;

UNLINK EQU 41h

COMMENT *
:ts=8
*

DGROUP	GROUP	CONST,	_BSS,	_DATA
	ASSUME  CS: _TEXT, DS: DGROUP, SS: DGROUP, ES: DGROUP
_TEXT	SEGMENT  BYTE PUBLIC 'CODE'
_TEXT	ENDS
_DATA	SEGMENT  WORD PUBLIC 'DATA'
_DATA	ENDS
CONST	SEGMENT  WORD PUBLIC 'CONST'
CONST	ENDS
_BSS	SEGMENT  WORD PUBLIC 'BSS'
_BSS	ENDS

_TEXT	SEGMENT

extrn DOS3Call : far     ; Win 3.0 interface to dos calls, supported by WLO

PUBLIC	__lunlink,

o_frm	STRUC
	o_bp	dw	?
	o_ds	dw	?
	o_es	dw	?
	o_ret	dd	?
	o_foff	dw	?
	o_fseg	dw	?
	o_mode	dw	?
o_frm	ENDS

__lunlink PROC FAR
	push	es
	push	ds
	push	bp
	mov	bp, sp
	mov 	ah, UNLINK
	mov 	dx, [bp].o_fseg
	mov 	ds, dx
	mov 	dx, [bp].o_foff
	;;int 21h
        call    DOS3Call
  mov ax, 0
  jnc  no_error
  mov   ax, -1
no_error:
	pop	bp
	pop	ds
	pop	es
	cld
	ret
__lunlink ENDP

_TEXT	ENDS

	END
