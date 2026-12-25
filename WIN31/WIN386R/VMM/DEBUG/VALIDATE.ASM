PAGE 58,132
;******************************************************************************
TITLE validate.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	validate.asm -
;
;   Version:	1.00
;
;   Date:	13-Oct-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   13-Oct-1988 RAL Original
;
;==============================================================================

;==============================================================================
;	       THIS ENTIRE MODULE IS DEBUGGING ONLY CODE
;==============================================================================

	.386p


;******************************************************************************
;			       I N C L U D E S
;******************************************************************************

	INCLUDE VMMSYS.Inc
	INCLUDE VTD.Inc
	INCLUDE Debug.Inc

IFDEF DEBUG

VMM_DATA_SEG
	EXTRN	VMM_PD_Base:DWORD
	EXTRN	Cur_VM_Handle:DWORD
	EXTRN	VMM_Reenter_Count:WORD
VMM_DATA_ENDS


VMM_CODE_SEG
	EXTRN	Validate_VM_Handle_Debug:NEAR

;******************************************************************************
;
;   Debug_Test_Valid_Handle
;
;   DESCRIPTION:
;	This procedure is normally called by using the Assert_VM_Handle macro
;	since it must always be called only in the debugging kernel.
;
;   ENTRY:
;	EBX = Handle of VM to validate
;
;   EXIT:
;	Returns to caller ONLY IF HANDLE VALID (else fatal error)
;
;   USES:
;	NOTHING!  Flags preserved!
;
;==============================================================================


BeginProc Debug_Test_Valid_Handle, High_Freq, Async_Service, NO_LOG

	pushfd
	call	Validate_VM_Handle_Debug
	jnc	SHORT VH_Valid_Handle

	Trace_Out "ERROR:  Invalid VM handle #EBX"
	popfd
	pop	ebx
	Trace_Out "EIP:#EBX, EAX:#EAX "
	pop	ebx
	pop	eax
	pop	ebx
	pop	ecx
	pop	edx
	pop	esi
	pop	edi
	Debug_Out "Stack: #EAX #EBX #ECX #EDX #ESI #EDI"
	VMMcall Crash_Cur_VM

VH_Valid_Handle:
	popfd
	ret

EndProc Debug_Test_Valid_Handle


;******************************************************************************
;
;   Debug_Test_Cur_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Debug_Test_Cur_VM, High_Freq, Async_Service, NO_LOG

	pushfd
	cmp	ebx, [Cur_VM_Handle]
	jne	short DTCV_Error
	popfd
	ret

DTCV_Error:
	Debug_Out "ASSERTION ERROR:  #EBX is not the current VM handle"
	VMMcall Crash_Cur_VM

EndProc Debug_Test_Cur_VM


;******************************************************************************
;
;   Test_Reenter
;
;   DESCRIPTION:
;	This procedure will be called for any procedure declared with the
;	"Service" attribute.  Note that it is important for this procedure
;	to be declared as an "Async_Service" since it would recurse forever
;	if it was declared as a "Service".  If the
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Test_Reenter, High_Freq, Async_Service, NO_LOG    ; (* See note *)

	pushfd
	push	eax
	cmp	[VMM_Reenter_Count], 0
	je	SHORT TR_Not_Re_Enter
	Trace_Out "ERROR:  Synchronous service called from a nested interrupt."
	jmp	SHORT TR_Error

TR_Not_Re_Enter:
	mov	ax, ds
	cmp	ax, VMM_DSEL
	je	SHORT TR_DS_OK
	Debug_Out "ERROR:  Selector DS = #AX when serivce called"
	jmp	SHORT TR_Error
TR_DS_OK:
	mov	ax, ES
	cmp	ax, VMM_DSEL
	je	SHORT TR_ES_OK
	Debug_Out "ERROR:  Selector ES = #AX when serivce called"
	jmp	SHORT TR_Error
TR_ES_OK:
	mov	ax, SS
	cmp	ax, VMM_DSEL
	je	SHORT TR_SS_OK
	Debug_Out "ERROR:  Selector SS = #AX when serivce called"
	jmp	SHORT TR_Error
TR_SS_OK:
TR_Exit:
	pop	eax
	popfd
	ret

TR_Error:
	mov	eax, DWORD PTR [esp+8]		; Get return address from stack
	Debug_Out "        Return address = ?EAX (#EAX)"
	jmp	TR_Exit

EndProc Test_Reenter


;******************************************************************************
;
;   Validate_Client_Ptr
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Validate_Client_Ptr, Async_Service, High_Freq, NO_LOG

	pushfd
	cmp	[VMM_Reenter_Count], 0
	jne	SHORT VCP_Exit
	push	ebx
	mov	ebx, [Cur_VM_Handle]
	cmp	ebp, [ebx.CB_Client_Pointer]
	je	SHORT VCP_OK
	Debug_Out "ERROR: EBP = #EBX not current client pointer for VM #EBX"
	Fatal_Error
VCP_OK:
	pop	ebx
VCP_Exit:
	popfd
	ret

EndProc Validate_Client_Ptr


VMM_CODE_ENDS

ENDIF

	END
