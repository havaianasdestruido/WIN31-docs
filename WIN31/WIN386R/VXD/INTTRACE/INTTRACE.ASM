PAGE 58,132
;******************************************************************************
TITLE inttrace.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	inttrace.asm -
;
;   Version:	1.00
;
;   Date:	19-Dec-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   19-Dec-1989 RAL Interrupt tracer for debugging
;
;==============================================================================


	.386p

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	.LIST


Declare_Virtual_Device INTTRACE, 3, 0, IntTrace_Control


VxD_DATA_SEG

Owner_Table dd	100h dup (0)

VxD_DATA_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;   IntTrace_Init_Complete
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

BeginProc IntTrace_Init_Complete

	Trace_Out "Interrupt tracing device installed"

	xor	eax, eax
	mov	esi, OFFSET32 Int_Trace_Hook

Hook_Em_All:
	VMMcall Hook_V86_Int_Chain
	inc	eax
	cmp	eax, 100h
	jb	SHORT Hook_Em_All

	clc
	ret

EndProc IntTrace_Init_Complete


VxD_ICODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   IntTrace_Control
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

BeginProc IntTrace_Control

	Control_Dispatch Init_Complete, IntTrace_Init_Complete
	Control_Dispatch Debug_Query, IntTrace_Dump_Owner
	clc
	ret

EndProc IntTrace_Control



;******************************************************************************
;
;   Int_Trace_Hook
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

BeginProc Int_Trace_Hook

	cmp	eax, 5Ch
	jne	SHORT Not_5C

	pushad
	movzx	eax, [ebp.Client_ES]
	movzx	ebx, [ebp.Client_BX]
	Queue_Out "Int 5Ch.  NCB = #AX:#BX"
	shl	eax, 4
	add	eax, ebx
	mov	al, BYTE PTR [eax]
	Queue_Out "Command=#AL"
	popad
Not_5C:


	cmp	eax, 8
	jne	SHORT Not_8
	push	eax
	VMMcall Get_System_Time
	Queue_Out "Start timer int... #EAX"
	pop	eax
Not_8:

	cmp	eax, 0Bh
	jne	SHORT Not_0B
	Queue_Out "Network interrupt start"
Not_0B:


	cmp	eax, 10h
	je	ITH_Exit
	cmp	eax, 29h
	je	ITH_Exit
	cmp	eax, 20h
	je	SHORT ITH_Exit
	cmp	eax, 27h
	je	SHORT ITH_Exit
	cmp	eax, 21h
	jne	SHORT ITH_Hook_Iret
	cmp	[ebp.Client_AH], 4Bh
	je	SHORT ITH_Exit
	cmp	[ebp.Client_AH], 4Ch
	je	SHORT ITH_Exit
	cmp	[ebp.Client_AH], 00h
	je	SHORT ITH_Exit

ITH_Hook_Iret:
	mov	ecx, Owner_Table[eax*4]
	test	ecx, ecx
	jnz	SHORT Is_Owned
	mov	Owner_Table[eax*4], ebx
	mov	dh, al
	mov	dl, BYTE PTR [ebx.CB_VMID]
	mov	esi, OFFSET32 Int_Hook_End
	xor	eax, eax
	VMMcall Call_When_VM_Returns

	cmp	dh, 2Ah
	je	SHORT GoIntoCrit
	cmp	dh, 5Ch
	jne	SHORT ITH_Exit
GoIntoCrit:
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	jmp	SHORT ITH_Exit

Is_Owned:
	cmp	ecx, ebx
	je	SHORT ITH_Mine

	Queue_Out "that was owned by VM #EAX", ecx
	Queue_Out "VM #EBX entered int #AL"
	jmp	SHORT ITH_Exit

ITH_Mine:
	;;;Queue_Out "VM #EBX entered int #AL while it was already in it!"

ITH_Exit:
	stc
	ret

EndProc Int_Trace_Hook


;******************************************************************************
;
;   Int_Hook_End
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

BeginProc Int_Hook_End


	cmp	dl, BYTE PTR [ebx.CB_VMID]
	je	SHORT IHE_VM_OK
	Debug_Out "IRET IN WRONG VM!  Cur = #EBX, Int/Source=#DX"

IHE_VM_OK:

	movzx	edx, dh
	cmp	edx, 5Ch
	jne	SHORT IHE_Not_5C
	Queue_Out "Int 5C returned"
IHE_Not_5C:

	cmp	edx, 8
	jne	SHORT IHE_Not_8
	push	eax
	VMMcall Get_System_Time
	Queue_Out "End 'o timer int.. #EAX"
	pop	eax
IHE_Not_8:


	cmp	edx, 0Bh
	jne	SHORT IHE_Not_0B
	Queue_Out "Network interrupt start"
IHE_Not_0B:


	mov	Owner_Table[edx*4], 0
	cmp	edx, 2Ah
	je	SHORT IHE_End_Crit
	cmp	edx, 5Ch
	jne	SHORT IHE_Exit
IHE_End_Crit:
	VMMcall End_Critical_Section
IHE_Exit:
	ret

EndProc Int_Hook_End


;******************************************************************************
;
;   IntTrace_Dump_Owner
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

BeginProc IntTrace_Dump_Owner

	xor	eax, eax
DumpLoop:
	mov	ebx, Owner_Table[eax*4]
	Trace_Out "#AL  #EBX"
	inc	eax
	test	eax, 1111b
	jnz	SHORT DontStop
	pushad
	VMMcall In_Debug_Chr
	popad
	jz	SHORT Bye
DontStop:
	cmp	eax, 100h
	jb	SHORT DumpLoop
Bye:
	ret

EndProc IntTrace_Dump_Owner



VxD_CODE_ENDS

	END










;joe
;karl hunter
;tom
;
;david hartsough (US Postal Service)
