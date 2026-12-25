;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Title:    REALSEG.INC - Segment Ordering and attributes for VDMM
;
;   Module:   VDMM - Virtual DOS Machine Monitor
;
;   Version:  *
;
;   Date:     September 30, 1986
;
;   Author:
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   09/30/86  Original
;   12-Jul-1988 RAP	removed old debugger segment declarations
;
;******************************************************************************

;
;  SEGMENT definitions and order
;

;*	The code comprising the system.  Must be READ-ONLY in real mode.
_TEXT		SEGMENT BYTE PUBLIC use16 'CODE'
_TEXT		ENDS

;*	Contains initialized variables and variables used at startup.
_DATA		SEGMENT WORD PUBLIC use16 'DATA'
_DATA		ENDS

;*
STACK		SEGMENT PARA STACK use16 'STACK'
STACK		ENDS

DGROUP	GROUP	_DATA,STACK


;******************************************************************************
Error	MACRO	msg, nameptr
IFNB <msg>
IFNB <nameptr>
IFDIFI <nameptr>, <bx>
	mov	bx, OFFSET DGROUP:nameptr
ENDIF
ELSE
	xor	bx, bx
ENDIF
	EXTRN	msg:byte
IF2
IFNDEF error_w_msg
	EXTRN	error_w_msg:NEAR
ENDIF
ENDIF
	mov	dx, OFFSET DGROUP:msg
	jmp	error_w_msg
ELSE
IF2
IFNDEF error_exit
	EXTRN	error_exit:NEAR
ENDIF
ENDIF
	jmp	error_exit
ENDIF
	ENDM


;******************************************************************************
Warning MACRO	msg, nameptr
	push	dx
	EXTRN	msg:byte
	mov	dx, OFFSET DGROUP:msg
	mov	ah, 9
	int	21h
	pop	dx
IFNB <nameptr>
IFDIFI <nameptr>, <bx>
	mov	bx, OFFSET DGROUP:nameptr
ENDIF
IF2
IFNDEF show_dev_name
	EXTRN	show_dev_name:NEAR
ENDIF
ENDIF
	call	show_dev_name
ENDIF
IF2
IFNDEF PressToContinue
	EXTRN	PressToContinue:BYTE
ENDIF
ENDIF
	mov	dx, OFFSET DGROUP:PressToContinue
	mov	ah, 9
	int	21h
	mov	ah, 8
	int	21h
	ENDM
