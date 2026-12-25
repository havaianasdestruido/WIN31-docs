PAGE 58,132
;******************************************************************************
TITLE VMINFO.ASM - Dumps information on current VM status
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	VMINFO.ASM -
;
;   Version:	1.00
;
;   Date:	18-Jul-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   18-Jul-1988 RAL
;   26-Apr-1989 RAL Don't try to print VM's instruction if not present page
;
;==============================================================================


	.386p

;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************

	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc
	INCLUDE DebugSys.Inc



IFDEF DEBUG	; THIS ENTIRE FILE IS DEBUGGING ONLY CODE

VMM_DATA_SEG
	Extrn	Debug_Installed:BYTE
	EXTRN	VMM_Reenter_Count:WORD
VMM_DATA_ENDS


VMM_CODE_SEG
	EXTRN	_DEBUG_SelectorMapFlat:NEAR

;******************************************************************************
;
;   Test_PMode_Entry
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

BeginProc Test_PMode_Entry

	cmp	[VMM_Reenter_Count], 0		; 0 FROM debugger INT to us!!!
	ja	SHORT TPE_Exit			; If 1 then fault from Virt Mode
	Trace_Out "Stopped while VM executing"
	xor	al, al				; Make sure ZF is set
TPE_Exit:
	ret

EndProc Test_PMode_Entry



;******************************************************************************
;
;   Show_VM_Debug_Info
;
;   DESCRIPTION:
;
;   ENTRY:	    EBX = VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================



BeginProc Show_VM_Debug_Info, PUBLIC

	pushad
	pushfd
	cli
	push	ebx
	mov	ax, [VMM_Reenter_Count]
	Trace_Out "Windows/386 kernel reentered #AX times"
	VMMcall Get_Crit_Status_No_Block
	jecxz	SHORT SVDI_No_Crit_Owner
	Trace_Out "Critical section claim count = #ECX"
	jmp	SHORT SVDI_Dump_Reg
SVDI_No_Crit_Owner:
	Trace_Out "The critical section is currently unowned"
SVDI_Dump_Reg:
	Trace_Out " "
	pop	ebx
	mov	esi, [ebx.CB_Client_Pointer]
	Trace_Out "VM handle      = #EBX"
	Trace_Out "Client pointer = #ESI"
	Trace_Out "VM Status      = ", NO_Eol
	call	Show_VM_Stat_Flags
	Trace_Out " "
	Trace_Out " "

	call	Test_PMode_Entry
	jz	SHORT SVDI_Exit

	call	Chain_Dump_VM_Regs
	Trace_Out " "
	call	Chain_Dump_VM_Stack

SVDI_Exit:
	popfd
	popad
	ret

EndProc Show_VM_Debug_Info

;******************************************************************************
;
;   Show_VM_Stat_Flags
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

VMM_DATA_SEG

Stat_Bit_Table LABEL BYTE
	db "Excl   ", 0
	db "Back   ", 0
	db "Creat  ", 0
	db "Susp   ", 0
	db "Not_Ex ", 0
	db "PM_Exe ", 0
	db "PM_App ", 0
	db "PM_U32 ", 0
	db "VxD_Ex ", 0
	db "HPriBk ", 0
	db "Block  ", 0
	db "Awake  ", 0
	db "PgV86  ", 0
	db "V86ILk ", 0
	db "TSSched", 0

.erre  VMStat_Exclusive_Bit	    EQ	    0
.erre  VMStat_Background_Bit	    EQ	    1
.erre  VMStat_Creating_Bit	    EQ	    2
.erre  VMStat_Suspended_Bit	    EQ	    3
.erre  VMStat_Not_Executeable_Bit   EQ	    4
.erre  VMStat_PM_Exec_Bit	    EQ	    5
.erre  VMStat_PM_App_Bit	    EQ	    6
.erre  VMStat_PM_Use32_Bit	    EQ	    7
.erre  VMStat_VxD_Exec_Bit	    EQ	    8
.erre  VMStat_High_Pri_Back_Bit     EQ	    9
.erre  VMStat_Blocked_Bit	    EQ	    0Ah
.erre  VMStat_Awakening_Bit	    EQ	    0Bh
.erre  VMStat_PageableV86Bit	    EQ	    0Ch
.erre  VMStat_V86IntsLockedBit	    EQ	    0Dh
.erre  VMStat_TS_Sched_Bit	    EQ	    0Eh

VMM_DATA_ENDS



BeginProc Show_VM_Stat_Flags

	pushad

	mov	eax, [ebx.CB_VM_Status]
	VMMcall Debug_Convert_Hex_Binary
	Trace_Out "#EAX "
	Trace_Out "        ", NO_EOL

	mov	eax, [ebx.CB_VM_Status]
	mov	ecx, 0Dh
	mov	esi, OFFSET32 Stat_Bit_Table
SVSF_Bit_Loop:
	shr	eax, 1
	jnc	SHORT SVSF_Next_Bit
	pushad
	VMMcall Out_Debug_String
	popad
SVSF_Next_Bit:
	add	esi, 8
	loopd	SVSF_Bit_Loop

	popad
	ret

EndProc Show_VM_Stat_Flags


;******************************************************************************
;
;   Dump_VM_Regs
;
;   DESCRIPTION:
;
;   ENTRY:	    EBX = VM handle
;		    Carry set, if called from Show_VM_Debug_Info
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Dump_VM_Regs, PUBLIC

	Trace_Out "VM Registers for #ebx"

Chain_Dump_VM_Regs:

	pushfd
	pushad
	cli

	call	Test_PMode_Entry
	jz	DVR_Exit

	mov	esi, [ebx.CB_Client_Pointer]

	mov	eax, [esi.Client_EAX]
	mov	bx,  [esi.Client_CS]
	mov	ecx, [esi.Client_EIP]
	mov	dx,  [esi.Client_FS]
	Trace_Out "AX=#EAX  CS=#BX  IP=#ECX  FS=#DX"

	mov	eax, [esi.Client_EBX]
	mov	bx,  [esi.Client_SS]
	movzx	ecx, [esi.Client_SP]
	mov	dx,  [esi.Client_GS]
	Trace_Out "BX=#EAX  SS=#BX  SP=#ECX  GS=#DX"

	mov	eax, [esi.Client_ECX]
	mov	bx,  [esi.Client_DS]
	mov	ecx, [esi.Client_ESI]
	mov	edx, [esi.Client_EBP]
	Trace_Out "CX=#EAX  DS=#BX  SI=#ECX  BP=#EDX  VR NioODITSZ A P C"

	mov	eax, [esi.Client_EDX]
	mov	bx,  [esi.Client_ES]
	mov	ecx, [esi.Client_EDI]
	Trace_Out "DX=#EAX  ES=#BX  DI=#ECX         Flags=", NO_EOL

	movzx	eax, BYTE PTR [esi.Client_EFlags+2]
	VMMcall Debug_Convert_Hex_Binary
	Trace_Out "#AL", NO_EOL
	movzx	eax, BYTE PTR [esi.Client_EFlags+1]
	VMMcall Debug_Convert_Hex_Binary
	Trace_Out "#EAX", NO_EOL
	movzx	eax, BYTE PTR [esi.Client_EFlags]
	VMMcall Debug_Convert_Hex_Binary
	Trace_Out "#EAX"

	mov	ebx, [esp.Pushad_EBX]
	movzx	eax, [esi.Client_CS]
	mov	edi, [esi.Client_EIP]
	call	Check_Ptr
	jc	SHORT DVR_Next_Mode

	movzx	ebx, [esi.Client_CS]
	Trace_Out "#BX:", No_EOL
	Trace_Out "#EDI  ", No_EOL
	mov	esi, eax

	mov	ecx, 16
	call	DEBUG_ValidateLinear
	jnc	SHORT DVR_Range_OK
	Trace_Out "Memory not available"
	jmp	SHORT DVR_Next_Mode

DVR_Range_OK:
	cmp	[Debug_Installed], 1	;Q: debugger installed?
	jne	short SkipDebInt	;   N:
	mov	eax, DS_Disasm_ins
	int	Debug_Serv_Int
SkipDebInt:

	Trace_Out " "

DVR_Next_Mode:
	mov	ebx, [esp.Pushad_EBX]
	test	[ebx.CB_VM_Status], VMStat_PM_App
	jz	SHORT DVR_Exit

	Trace_Out " "
	mov	esi, [ebx.CB_Client_Pointer]
	test	[esi.Client_EFlags], VM_Mask
	jnz	SHORT DVR_In_V86
	Trace_Out "Current execution mode is protected mode.  Virtual 8086 mode registers are:"
	jmp	SHORT DVR_Dump_Alt_Cli
DVR_In_V86:
	Trace_Out "Current execution mode is virtual 8086 mode.  Protected mode registers are:"
DVR_Dump_Alt_Cli:
	mov	ax, [esi.Client_Alt_CS]
	mov	ebx, [esi.Client_Alt_EIP]
	mov	cx, [esi.Client_Alt_SS]
	mov	edx, [esi.Client_Alt_ESP]
	Trace_Out "CS:IP=#AX:#EBX  SS:SP=#CX:#EDX"

	mov	ax, [esi.Client_Alt_DS]
	mov	bx, [esi.Client_Alt_ES]
	mov	cx, [esi.Client_Alt_FS]
	mov	dx, [esi.Client_Alt_GS]
	Trace_Out "   DS=#AX  ES=#BX  FS=#CX  GS=#DX"


DVR_Exit:
	popad
	popfd
	ret

EndProc Dump_VM_Regs


;******************************************************************************
;
;   Dump_VM_Stack
;
;   DESCRIPTION:
;
;   ENTRY:	    EBX = VM handle
;		    Carry set, if called from Show_VM_Debug_Info
;
;   EXIT:
;
;   USES:
;
;==============================================================================

EXTRN	Out_Hex_Word:NEAR

BeginProc Dump_VM_Stack, PUBLIC

	Trace_Out "VM Stack #ebx"

Chain_Dump_VM_Stack:

	pushfd
	pushad
	cli

	call	Test_PMode_Entry
	jz	DVS_Exit

	mov	esi, [ebx.CB_Client_Pointer]

	movzx	eax, [esi.Client_SS]
	movzx	edi, [esi.Client_SP]
	call	Check_Ptr
	jc	SHORT DVS_Exit

	sub	eax, edi
	mov	ebx, eax

	mov	ecx, 6
DVS_Row_Loop:
	movzx	eax, [esi.Client_SS]
	call	Out_Hex_Word
	mov	al, ":"
	VMMcall Out_Debug_Chr
	mov	eax, edi
	call	Out_Hex_Word
	mov	al, " "
	VMMcall Out_Debug_Chr
	push	ecx
	mov	ecx, 8
DVS_Col_Loop:
	mov	al, " "
	cmp	di, [esi.Client_BP]
	jne	SHORT DVS_Not_BP
	mov	al, ">"
DVS_Not_BP:
	VMMcall Out_Debug_Chr

	push	ecx
	push	esi
	mov	esi, ebx
	add	esi, edi
	mov	ecx, 2
EXTRN	DEBUG_ValidateLinear:NEAR
	call	DEBUG_ValidateLinear
	pop	esi
	pop	ecx
	jc	SHORT DVS_no_more
	mov	ax, WORD PTR [ebx+edi]
	call	Out_Hex_Word
	add	edi, 2
	loopd	DVS_Col_Loop
	Trace_Out " "				; End of line
	pop	ecx
	loopd	DVS_Row_Loop

DVS_Exit:
	popad
	popfd
	ret

DVS_no_more:
	Trace_Out "Page not present"
	pop	ecx
	jmp	DVS_Exit

EndProc Dump_VM_Stack


;******************************************************************************
;
;   Check_Ptr
;
;   DESCRIPTION:
;
;   ENTRY:	    EBX = VM handle
;		    ESI = VM's client ptr
;		    EAX = segment/selector
;		    EDI = offset
;
;   EXIT:	    Carry clear
;		       EAX = linear address
;		    Carry set - memory not available
;
;   USES:	    EAX, ECX, EDX, Flags
;
;==============================================================================

BeginProc Check_Ptr

	test	[esi.Client_EFlags], VM_Mask
	jnz	SHORT CHKP_Valid_segment
	push	eax
EXTRN Debug_Get_LDT_Addr:NEAR
	call	Debug_Get_LDT_Addr	; edx = addr, eax = limit
	mov	ecx, [esp]		; ecx = selector
	and	cl, NOT (TABLE_MASK OR RPL_MASK)
	sub	eax, SIZE SEG_Desc_struc
	cmp	ecx, eax		;Q: within limit of LDT?
	ja	SHORT CHKP_Invalid	;   N: invalid selector
	add	ecx, edx
	mov	cl, [ecx.RIGHTS]
	and	cl, D_PRES OR D_SEG
	cmp	cl, D_PRES OR D_SEG
	pop	eax
	je	SHORT CHKP_Valid_selector

	Trace_Out "Selector #AX is invalid"
	jmp	SHORT CHKP_Error

CHKP_Valid_selector:
	cCall	_Debug_SelectorMapFlat, <ebx, eax, 0>
	jmp	SHORT CHKP_add_offset

CHKP_Valid_segment:
	shl	eax, 4
	add	eax, [ebx.CB_High_Linear]

CHKP_add_offset:
	add	eax, edi		; eax = linear address
	clc
	ret

CHKP_Invalid:
	pop	eax
CHKP_Error:
	stc
	ret

EndProc Check_Ptr


;******************************************************************************
;
;   Dump_VM_Control_Block
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

Dump_CB MACRO Title, Size, CBOff
	mov	edx,CBOff
IF Size EQ 1
	movzx	eax, BYTE PTR [ebx+edx]
	Trace_Out "#EDX  &Title  #AX"
ELSE
IF Size EQ 2
	mov	ax, WORD PTR [ebx+edx]
	Trace_Out "#EDX  &Title  #AX"
ELSE
.ERRNZ Size-4
	mov	eax, DWORD PTR [ebx+edx]
	Trace_Out "#EDX  &Title  #EAX"
ENDIF
ENDIF
	ENDM


BeginProc Dump_VM_Control_Block, PUBLIC

	pushad
	Trace_Out "Dump of VM control block for VM handle #EBX"

	Dump_CB <Flags		    >,4,CB_Flags
	Dump_CB <High Linear Addr   >,4,CB_RHigh_Linear
	Dump_CB <PgTable_ptr	    >,4,CB_PgTable_ptr
	Dump_CB <VM_List_Link	    >,4,CB_VM_List_Link
	Dump_CB <Next		    >,4,CB_Next
	Dump_CB <Queue		    >,4,CB_Queue
	Dump_CB <Priority	    >,4,CB_Priority
	Dump_CB <Sched_Status	    >,4,CB_Sched_Status
	Dump_CB <Stack_Pointer	    >,4,CB_Stack_Pointer
	Dump_CB <TSS_ESP0	    >,4,CB_TSS_ESP0
	Dump_CB <Stack_Mem_Handle   >,4,CB_Stack_Mem_Handle
	Dump_CB <Suspend_Count	    >,4,CB_Suspend_Count
	Dump_CB <Client_Pointer     >,4,CB_Client_Pointer
	Dump_CB <PT_Phys_ptr	    >,4,CB_PT_Phys_ptr
	Dump_CB <Inst_Buf_ptr	    >,4,CB_Inst_Buf_ptr
	Dump_CB <CB_Hand	    >,4,CB_CB_Hand
	Dump_CB <Inst_Hand	    >,4,CB_Inst_Hand
	Dump_CB <MMGR_Flags	    >,4,CB_MMGR_Flags
	Dump_CB <MMGR_HandHd	    >,4,CB_MMGR_HandHd
	Dump_CB <LDTSel 	    >,2,CB_LDTSel
	Dump_CB <LDTHandle	    >,4,CB_LDTHandle
	Dump_CB <AE_Count	    >,2,CB_AE_Count
	Dump_CB <Int_Enable_Count   >,4,CB_Int_Enable_Count
	Dump_CB <VM_Exec_Time	    >,4,CB_VM_Exec_Time

	popad
	ret

EndProc Dump_VM_Control_Block

;******************************************************************************
;
;   Dump_VM_List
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

BeginProc Dump_VM_List, PUBLIC

	pushad

	VMMcall Get_Sys_VM_Handle
DVL_Loop:
	mov	ecx, [ebx.CB_VMID]
	mov	edx, [ebx.CB_Priority]
	Trace_Out "#EBX, id #cx, priority #EDX, status ", No_EOL
	call	Show_VM_Stat_Flags
	Trace_Out " "
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Sys_VM_Handle
	jne	SHORT DVL_Loop

	popad
	ret


EndProc Dump_VM_List


VMM_CODE_ENDS

ENDIF		; END OF DEBUGGING ONLY CODE

	END
