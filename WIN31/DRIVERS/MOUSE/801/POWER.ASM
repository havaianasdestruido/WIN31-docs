	page	,132
;-----------------------------Module-Header-----------------------------;
; Module Name:	POWER.ASM
;
; Definition of PowerEventProc() procedure and supporting routines.
;
; Copyright (c) 1990	Microsoft Corporation
;
; Exported Functions:
;	PowerEventProc
; Public Functions:
;	None
; Public Data:
;	None
; General Description:
;	This module contains the PowerEventProc subroutine.
;-----------------------------------------------------------------------;


	title	PowerEventProc() code

	.xlist
	include cmacros.inc
	include windefs.inc
	include mouse.inc
	.list

PWR_SUSPENDREQUEST	EQU	1
PWR_SUSPENDRESUME	EQU	2
PWR_CRITICALRESUME	EQU	3

PWR_OK			EQU	0
PWR_FAIL		EQU	-1

IFDEF	DBGCODE
	externFP OutputDebugString
	externFP GetProfileInt
	externFP GetModuleHandle
	externFP GetProcAddress
	externFP GlobalAlloc
	externFP GlobalFree
	externFP GlobalLock
	externFP GlobalUnlock
ENDIF	;DBGCODE

sBegin	Data
externB mouse_flags			;Various flags, including existence!
externW ResetRoutine			;Mouse specific reset routine.
sEnd	Data

sBegin	Code
assumes cs,Code

;--------------------------Exported-Routine-----------------------------;
; DWORD PowerEventProc(WORD wMsg, DWORD lParam);
;
; Process power event notifications.
;
; Entry:
;	wMsg	PWR_ message
;	lParam	Message specific data
;
; Possible PWR_ message are:
;	PWR_SUSPENDREQUEST	-sent to query the driver if OK to suspend
;				-returns PWR_OK if OK, else PWR_FAIL
;	PWR_SUSPENDRESUME	-sent to notify driver of a normal resume
;				-no return value
;	PWR_CRITICALRESUME	-sent to notify driver of a critical resume
;				-no return value
;
; Returns:
;	DX:AX	return code based on wMsg
;		PWR_SUSPENDREQUEST - PWR_OK, indicating OK to suspend system
;				   - PWR_FAIL, indicating not to suspend system
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,ES,BP
; Registers Destroyed:
;	AX,BX,CX,DX,FLAGS
; Calls:
;	Mouse specific harwdare initialization routine
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

IFDEF	DBGCODE
UserModuleName	db	'USER',0
PrintProcName	db	'_WSPRINTF',0
APMName		db	'APM',0
MyModuleName	db	'MOUSE.DRV',0
FormatString	db	'%-20s%-10u%-10lu%-6u',10,13,0
ENDIF	;DBGCODE

cProc	PowerEventProc,<FAR,PUBLIC,WIN,PASCAL>,<si,di,es>
	parmW	wMsg
	parmD	lParam

IFDEF	DBGCODE
	localW	wRetValue
	localW	HMem
	localD	lpBuffer
	localD	lpfnWsprintf
ENDIF	;DBGCODE

cBegin	PowerEventProc
	mov	ax,[wMsg]		;Get message being sent to us.
	cmp	ax,PWR_SUSPENDRESUME	;Process appropriate message. If we
	je	pep_resume		; don't get a resume message, we
	cmp	ax,PWR_CRITICALRESUME	; assume it is a SUSPEND message, which
	jne	pep_leave		; only returns PWR_OK.

; Process RESUME messages.

pep_resume:
	mov	al,[mouse_flags]		;The mouse must exist and be
	and	al,MF_ENABLED+MF_MOUSE_EXISTS	; enabled or else we will do
	cmp	al,MF_ENABLED+MF_MOUSE_EXISTS	; nothing.
	jne	pep_leave			; ...
	call	[ResetRoutine]			;Call mouse specific routine.

pep_leave:				;Always return PWR_OK for now.
	mov	ax,PWR_OK		;...

IFDEF	DBGCODE				;Print debug line and get return value.
	mov	[wRetValue],PWR_OK

; Allocate a block of memory to be used for debug purposes.

	mov	bx,GMEM_MOVEABLE	;Allocation flags.
	mov	ax,128
	cwd				;Size to allocate as a long.
	cCall	GlobalAlloc,<bx,dx,ax>
	or	ax,ax			;NULL handle returned?
	jnz	@F
	jmp	pep_dbgdone		;Yes, leave with error.
@@:
	mov	[HMem],ax		;Save handle.

	cCall	GlobalLock,<ax>		;Lock memory and get pointer to block.
	mov	cx,dx			;If lock failed, free the memory and
	or	cx,ax			; leave with an error.
	jz	pep_dbgdone_free	; ...
	mov	[seg_lpBuffer],dx	;Save pointer to memory block.
	mov	[off_lpBuffer],ax	;...

	mov	bx,CodeOFFSET UserModuleName
	cCall	GetModuleHandle,<cs,bx>
	or	ax,ax			;Error?
	jz	pep_dbgdone_unlock_free	;Yes, just leave.
	mov	bx,CodeOFFSET PrintProcName
	cCall	GetProcAddress,<ax,cs,bx>
	mov	[seg_lpfnWsprintf],dx
	mov	[off_lpfnWsprintf],ax
	or	ax,dx			;Error?
	jz	pep_dbgdone_unlock_free	;Yes, just leave

	mov	ax,0
	mov	bx,CodeOFFSET APMName
	mov	cx,CodeOFFSET MyModuleName
	cCall	GetProfileInt,<cs,bx,cs,cx,ax>
	mov	[wRetValue],ax

	push	[wRetValue]		;C calling convention!
	push	[seg_lParam]
	push	[off_lParam]
	push	[wMsg]
	mov	ax,CodeOFFSET MyModuleName
	push	cs
	push	ax
	mov	ax,CodeOFFSET FormatString
	push	cs
	push	ax
	push	[seg_lpBuffer]
	push	[off_lpBuffer]
	call	[lpfnWsprintf]
	add	sp,20

	cCall	OutputDebugString,<lpBuffer>

pep_dbgdone_unlock_free:
	cCall	GlobalUnlock,<HMem>	;Unlock memory block.

pep_dbgdone_free:
	cCall	GlobalFree,<HMem>	;Free allocated memory.

pep_dbgdone:
	mov	ax,[wRetValue]		;Get return value.
ENDIF	;DBGCODE

	cwd				;Return value is a doubleword.

cEnd	PowerEventProc

sEnd	Code

end
