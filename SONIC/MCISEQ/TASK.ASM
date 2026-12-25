        page    ,132
;-----------------------------Module-Header-----------------------------;
; Module Name:  TASK.ASM - Some task functions
;
; Copyright (c) 1984-1991 Microsoft Corporation
;
;-----------------------------------------------------------------------;

        ?PLM    = 1
        ?WIN    = 0
        PMODE	= 1

	.xlist
	include cmacros.inc
        include windows.inc
        .list

	externFP	PostAppMessage
	externFP	GetMessage
	externFP	DispatchMessage

ifndef SEGNAME
	SEGNAME equ <_TEXT>
endif

;-----------------------------------------------------------------------;

createSeg %SEGNAME, CodeSeg, word, public, CODE

sBegin  CodeSeg
	assumes cs,CodeSeg
	assumes ds,nothing
	assumes es,nothing

;-----------------------------------------------------------------------;
;
; @doc     MCISEQ
;
; @func    WORD | TaskBlock |  This function blocks the current
;          task context if its event count is 0.
;
; @rdesc   Returns the message value of the signal sent.
;
;-----------------------------------------------------------------------;
cProc	TaskBlock, <FAR, PUBLIC, PASCAL, NODATA>, <>
	LocalV	msg, %(SIZE MSGSTRUCT)
cBegin
TaskBlock_GetMessage:
	lea	ax, msg
	cCall	GetMessage, <ss, ax, NULL, 0, 0>; Retrieve any message for task
	cmp	msg.msHWND, 0			; Message sent to a window?
	je	TaskBlock_ReturnMessage		; If so, dispatch it
	lea	ax, msg
	cCall	DispatchMessage, <ss, ax>	; Probably a TaskMan message
	jmp	TaskBlock_GetMessage
TaskBlock_ReturnMessage:
	mov	ax, msg.msMESSAGE		; Return the message retrieved
cEnd

;-----------------------------------------------------------------------;
;
; @doc     MCISEQ
;
; @func    BOOL | TaskSignal |  This function signals the specified
;          task, incrementing its event count and unblocking
;          it.
;
; @parm    HTASK | hTask | Task handle. For predictable results, get the
;          task handle from <f mmGetCurrentTask>. 
;
; @parm    WORD | wMsg | Signal message to send.
;
; @rdesc   Returns TRUE if the signal was sent, else FALSE if the message
;          queue was full.
;
; @xref    mmTaskBlock  mmTaskCreate
;
; @comm    Must be callable at interrupt time! WARNING : For
;          predictable results, must only be called from a task
;          created with <f mmTaskCreate>.
;
;-----------------------------------------------------------------------;
cProc	TaskSignal, <FAR, PUBLIC, PASCAL>, <>
;	ParmW	hTask
;	ParmW	wMsg
cBegin <nogen>
	pop	bx			; Fetch the return address
	pop	dx
	xor	ax, ax
	push	ax			; wParam
	push	ax			; lParam
	push	ax
	push	dx			; Put return address back
	push	bx
	jmp	FAR PTR PostAppMessage	; Jump directly to avoid returning to here
cEnd <nogen>

sEnd

;-----------------------------------------------------------------------;

END
