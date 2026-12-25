PAGE 58,132
;******************************************************************************
TITLE BIOSHOOK.ASM -- Interrupt Hook Services
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	BIOSHOOK.ASM -- Interrupt Hook Services
;
;   Version:	1.00
;
;   Date:	14-Aug-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   14-Aug-1990 RAL
;
;==============================================================================


	.386p

	.XLIST
	INCLUDE VMM.INC
	INCLUDE DEBUG.INC
	INCLUDE OPTTEST.INC
	INCLUDE BHREF.INC

	Create_BiosHook_Service_Table EQU TRUE

	INCLUDE BiosHook.Inc

	.LIST


;******************************************************************************

Declare_Virtual_Device BIOSHOOK, 3, 0, BIOSHOOK_Control, BIOSHOOK_Device_ID, BIOSHOOK_Init_Order



BH_Int_Info_Struc STRUC
BH_IIS_List_Handle	dd	?
BH_IIS_Orig_Vector	dd	?
BH_IIS_Orig_Inst	db	?
BH_IIS_Int_Number	db	?
BH_IIS_Flags		dw	?
BH_Int_Info_Struc ENDS


BH_Int_Callback_Struc STRUC
BH_ICS_Proc_Addr	dd	?
BH_Int_Callback_Struc ENDS

;******************************************************************************

VxD_DATA_SEG

BH_Ref_Data_Ptr dd	?
BH_Int_Info_List dd	?


VxD_DATA_ENDS

;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   BiosHook_Sys_Critical_Init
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

BeginProc BiosHook_Sys_Critical_Init

	movzx	eax, dx
	shr	edx, 16
	shl	edx, 4
	add	edx, eax
	mov	[BH_Ref_Data_Ptr], edx

	mov	eax, LF_Async OR LF_Alloc_Error
	mov	ecx, SIZE BH_Int_Info_Struc
	VMMcall List_Create			; If carry set then we'll fail!
	mov	[BH_Int_Info_List], esi

	ret

EndProc BiosHook_Sys_Critical_Init

VxD_ICODE_ENDS

VxD_CODE_SEG

;******************************************************************************
;
;   BiosHook_Control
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

BeginProc BiosHook_Control

	int 1
	Control_Dispatch Sys_Critical_Init, BiosHook_Sys_Critical_Init

	clc
	ret

EndProc BiosHook_Control


;******************************************************************************
;
;   BiosHook_Get_Version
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

BeginProc BiosHook_Get_Version, Service

	mov	eax, 100h
	clc
	ret

EndProc BiosHook_Get_Version


;******************************************************************************
;
;   BiosHook_Get_Int_Info
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Interrupt number
;
;   EXIT:
;	If carry clear then
;	    ECX = Flags
;		  Bit 0 = 1 if interrupt has been hooked before Win386 boot
;		  Bit 1 = 1 if interrupt can be hooked
;		  Bit 2 = 1 if interrupt hooked by another VxD
;	else
;	    ERROR:  Invalid interrupt number
;
;   USES:
;
;==============================================================================

BeginProc BiosHook_Get_Int_Info, Service

	push	edx
	push	esi
	mov	edx, [BH_Ref_Data_Ptr]
	movzx	ecx, [edx.BH_Last_Int_Hook]
	cmp	eax, ecx
	ja	SHORT BH_GII_Error

	lea	ecx, [eax][eax*4]
	lea	edx, [edx.BH_Int_Hooks][ecx]

	xor	ecx, ecx

	mov	esi, DWORD PTR [edx+1]
	cmp	esi, DWORD PTR [eax*4]
	je	SHORT BH_GII_Test_Hookable
	or	ecx, 1


BH_GII_Test_Hookable:
	cmp	BYTE PTR [edx], -1
	je	SHORT BH_GII_Exit
	or	ecx, 10b


BH_GII_Test_VxD_Hook:
	mov	edx, eax
	call	BiosHook_Find_Int_Info
	mov	eax, edx
	jc	SHORT BH_GII_Exit
	or	ecx, 100b
	%OUT Test for a VxD hook here


BH_GII_Exit:
	pop	esi
	pop	edx
	clc
	ret

BH_GII_Error:
	pop	esi
	pop	edx
	stc
	ret


EndProc BiosHook_Get_Int_Info


;******************************************************************************
;
;   BiosHook_Set_Vector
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

;BeginProc BiosHook_Set_Vector, Service
;
%OUT DONT WORK
;	 debug_out "Stupid person!!!!"
;	 stc
;	 ret
;
;EndProc BiosHook_Set_Vector


;******************************************************************************
;
;   BiosHook_Hook_Int_Chain
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Interrupt to hook
;	ESI = Address of procedure to call when interrupt occurs
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc BiosHook_Hook_Int_Chain, Service

	pushad

	mov	edx, [BH_Ref_Data_Ptr]
	movzx	ecx, [edx.BH_Last_Int_Hook]
	cmp	eax, ecx
	ja	SHORT BH_GII_Error



	mov	edi, esi
	mov	ecx, eax
	call	BiosHook_Find_Int_Info
	jnc	SHORT BH_HIC_Have_Hook



	VMMcall List_Allocate
	jc	SHORT BH_HIC_Error
	VMMcall List_Attach
	mov	[eax.BH_IIS_Int_Number], cl
	mov	[eax.BH_IIS_Flags], 0

	mov	ebx, eax
	mov	esi, OFFSET32 BiosHook_Int_Hook
	mov	edx, eax
	VMMcall Allocate_V86_Call_Back
	%OUT error checking!
	;;;;;jc      ~~~~~



	lea	ecx, [ecx][ecx*4]
	lea	edx, [edx.BH_Int_Hooks][ecx]
	xchg	eax, [edx+1]
	mov	[ebx.BH_IIS_Orig_Vector], eax
	mov	al, Jmp_Inst
	xchg	BYTE PTR [edx], al
	mov	[ebx.BH_IIS_Orig_Inst], al







	mov	eax, LF_Async OR LF_Alloc_Error
	mov	ecx, SIZE BH_Int_Callback_Struc
	VMMcall List_Create
	jc	SHORT BH_HIC_Error
	mov	eax, ebx
	mov	[eax.BH_IIS_List_Handle], esi

BH_HIC_Have_Hook:
	mov	esi, [eax.BH_IIS_List_Handle]
	VMMcall List_Allocate
	jc	SHORT BH_HIC_Error
	mov	[eax.BH_ICS_Proc_Addr], edi
	VMMcall List_Attach

	popad
	clc
	ret

BH_HIC_Error:
	popad
	stc
	ret

EndProc BiosHook_Hook_Int_Chain



;******************************************************************************
;******************************************************************************
;******************************************************************************

;******************************************************************************
;
;   BiosHook_Int_Hook
;
;   DESCRIPTION:
;
;   ENTRY:
;	EDX -> Int Info Structure
;
;   EXIT:
;
;   USES:
;
;   CALL-BACK:
;	EBX = Current VM handle
;	EBP -> Client register structure
;	(Note: EAX is NOT the interrupt number)
;
;   CALL-BACK EXIT:
;	Can modify EAX, EBX, ECX, EDX, ESI, EDI, Flags
;	If carry clear then
;	    Handled interupt.
;	    NOTE: Call-back is responsible for calling Simulate_Iret
;	else
;	    Caller did not handle interrupt
;
;
;==============================================================================

BeginProc BiosHook_Int_Hook, High_Freq

	mov	esi, [edx.BH_IIS_List_Handle]
	push	[edx.BH_IIS_Orig_Vector]
	VMMcall List_Get_First
	push	ebx
	push	esi
BH_IH_Call_Loop:
	push	eax
	call	[eax.BH_ICS_Proc_Addr]
	Assert_Client_Ptr ebp
	jnc	SHORT BH_IH_Ate_It
	pop	eax
	mov	esi, DWORD PTR [esp]
	mov	ebx, DWORD PTR [esp+4]
	VMMcall List_Get_Next
	jnz	BH_IH_Call_Loop
	add	esp, 8
	pop	eax
	mov	[ebp.Client_IP], ax
	shr	eax, 16
	mov	[ebp.Client_CS], ax
	ret

BH_IH_Ate_It:
	add	esp, 10h
	ret

EndProc BiosHook_Int_Hook



;******************************************************************************
;
;   BiosHook_Find_Int_Info
;
;   DESCRIPTION:
;
;   ENTRY:
;	EDX = Interrupt number to find
;
;   EXIT:
;	ESI = BH_Int_Info_List
;	If carry clear then
;	    EAX = Node for interrupt
;	else
;	    EAX garbage
;
;   USES:
;	ESI, EAX, Flags
;
;==============================================================================

BeginProc BiosHook_Find_Int_Info

	mov	esi, [BH_Int_Info_List]
	VMMcall List_Get_First
	jz	SHORT BH_FII_Not_Found
BH_FII_Find_Loop:
	cmp	[eax.BH_IIS_Int_Number], dl
	je	SHORT BH_FII_Found_It
	VMMcall List_Get_Next
	jnz	BH_FII_Find_Loop

BH_FII_Not_Found:
	stc
	ret

BH_FII_Found_It:
	clc
	ret

EndProc BiosHook_Find_Int_Info


VxD_CODE_ENDS



VxD_REAL_INIT_SEG

;******************************************************************************
;
;   BiosHook_Real_Mode_Init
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

BeginProc BiosHook_Real_Mode_Init

	test	bx, Loading_From_INT2F
	jz	SHORT BiosHook_RMI_Error

	xor	bx, bx
	xor	si, si
	mov	ax, Device_Load_Ok
	ret

;
;   Not loaded from Int 2Fh -- Can't do this!
;
BiosHook_RMI_Error:
	mov	dx, OFFSET Error_Message
	mov	ah, 9
	int	21h

	xor	bx, bx
	xor	si, si
	mov	ax, Abort_Win386_Load + No_Fail_Message
	ret


Error_Message	db  "ERROR:  You can not load BiosHook from SYSTEM.INI.  You should add it to your", 0Ah, 0Dh
		db  '        CONFIG.SYS file as "DEVICE=BIOSHOOK.386" and reboot your computer.', 0Ah, 0Dh, "$"

EndProc BiosHook_Real_Mode_Init

VxD_REAL_INIT_ENDS

;------------------------------------------------------------------------------

	END BiosHook_Real_Mode_Init
