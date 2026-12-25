
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Trace_Out
;
;------------------------------------------------------------------------------

Trace_Out MACRO S, nocrlf
	LOCAL	Str_Off
	LOCAL	SkipStr
IFDEF DEBUG
	pushf
	pusha
	push	ds
	push	es
	push	cs
	pop	es
	mov	si, OFFSET _TEXT:Str_Off
IF2
IFNDEF Out_String
EXTRN Out_String:NEAR
ENDIF
ENDIF
	call	Out_String
	jmp	short SkipStr

Str_Off db	S
IFB <nocrlf>
	db	0Ah,0Dh
ENDIF
	db	0

SkipStr:
	pop	es
	pop	ds
	popa
	popf
ENDIF
	ENDM


;******************************************************************************
;
;   Debug_Out
;
;------------------------------------------------------------------------------

Debug_Out MACRO S
IFDEF DEBUG
	Trace_Out   <S>
	int	1
ENDIF
	ENDM

IFDEF DEBUG
DebFar	EQU	NEAR PTR
ELSE
DebFar	EQU	SHORT
ENDIF
