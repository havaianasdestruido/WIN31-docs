PAGE 58,132
;******************************************************************************
TITLE SCHEDULE.ASM - Low level schedule services
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	SCHEDULE.ASM - Low level schedule services
;
;   Version:	2.01
;
;   Date:	09-Mar-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   09-Mar-1988 RAL Original
;   26-Jul-1988 RAL Added Init, Create, and Destroy, Validate_Handle
;   03-Aug-1988 RAL VM termination break point
;   05-Aug-1988 RAL Priority change for current VM works
;   08-Aug-1988 RAL Added Claim/Release critical section
;   11-Aug-1988 RAL Fixed Begin_Critical_Section invalid VM handle bug
;   17-Sep-1988 RAL Version 2.0 -- Crit section = Exclusive VM
;   21-Sep-1988 RAL Added call when task switched
;   03-Oct-1988 RAL Debugging code
;   13-Oct-1988 RAL Won't yield if VM has interrupts disabled
;   13-Oct-1988 RAL Moved Validate_VM_Handle to DEBUG\VALIDATE.ASM
;   27-Oct-1988 RAL Changed Get_Next_VM_Handle to an ASYNC service
;   30-Oct-1988 RAL Changed Walk_VM_List to ASYNC service
;   29-Nov-1988 RAL Added Call_When_Not_Crit & calls Time-slicer at task switch
;   18-Jan-1989 RAL Fixed bug so EBP -> Client frame NOT EBX!
;   31-Jan-1989 RAL Directed_Yield loads LDT when VM installed
;   17-Feb-1989 RAL Suspend and Resume now make control calls
;   21-Feb-1989 RAL Don't call _MMGR_Suspend_VM on multiple suspend calls
;   03-Mar-1989 RAL Fix for resume that fails
;   20-Apr-1989 RAL Masive documentation
;   25-May-1989 RAL Suspend VM will not call devices in same VM
;   25-May-1989 RAL Call_When_Task_Switched uses list services
;   06-Jun-1989 RAL Destroy_VM calls time-slicer to reset it's state
;   17-Jul-1989 RAL Unlock locked PM stack when VM is suspended
;   18-Jul-1989 RAL Fixed bug for suspending VMs that are blocked waiting
;		    for the critical section.
;   21-Aug-1989 RAL Made task switching faster
;   07-Sep-1989 RAL Call Nest_Exec_Suspend VM if VxD fails to resume
;   15-Sep-1989 RAL Put semaphores back in
;   02-Oct-1989 RAL Added Wake_Up_Queue
;   22-Dec-1989 RAP Switch IDT in Directed_Yield & add calls to
;		    VMInt_Suspend_VM, VMInt_Resume_VM
;   13-Aug-1990 RAL Fixed bug in unblocking VMs
;   03-Oct-1990 RAL Fixed bug in directed_yield so EBX won't be trashed
;   07-Aug-1991 RAL Fixed semaphores
;
;==============================================================================

	.386p


;******************************************************************************
;				P U B L I C S
;******************************************************************************

	PUBLIC Cur_VM_Handle
	PUBLIC Sys_VM_Handle
	PUBLIC VM_List_Head
	PUBLIC V86_Crit_State_Ptr


;******************************************************************************
;			       I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMMSYS.Inc
	INCLUDE VTD.Inc
	INCLUDE Debug.Inc
	INCLUDE ListMacs.Inc
	INCLUDE OptTest.Inc
	.LIST


VMM_CODE_SEG
	EXTRN	VMM_Sys_VM_Terminate:NEAR
	EXTRN	VMM_VM_Terminate:NEAR
	EXTRN	VMM_VM_Not_Executeable:NEAR
	EXTRN	VMM_VM_Init:NEAR
	EXTRN	Time_Slice_Check_Block:NEAR
	EXTRN	Time_Slice_Create_VM:NEAR
	EXTRN	Time_Slice_State_Change:NEAR
	EXTRN	Time_Slice_Task_Switch:NEAR
	EXTRN	TS_Sched_Wake_Up_Event:NEAR
	EXTRN	Task_Switch_IOPM:NEAR
	EXTRN	Return_To_VM:NEAR
	EXTRN	_MMGR_Suspend_VM:NEAR
	EXTRN	_MMGR_Resume_VM:NEAR
	EXTRN	Nest_Exec_Suspend_VM:NEAR
	EXTRN	Nest_Exec_Resume_VM:NEAR
	EXTRN	VMInt_Suspend_VM:NEAR
	EXTRN	VMInt_Resume_VM:NEAR
	EXTRN	Task_Switch_Fast_Instance:NEAR

VMM_CODE_ENDS

;******************************************************************************
;			 D A T A   S T R U C T U R E S
;******************************************************************************

Priority_Queue STRUC
PQ_Head 	dd	0
Priority_Queue ENDS


Semaphore STRUC
Sem_Token_Count     dd	    ?
Sem_Unblock_Count   dd	    ?
Sem_Wait_Queue	    db	    SIZE Priority_Queue dup (?)
Semaphore ENDS


;******************************************************************************
;			    L O C A L	D A T A
;******************************************************************************

;
;   This "fake" current VM handle is just used for booting.  The VMTRAP
;   interrupt handlers need to use Cur_VM_Handle and it's CB_Client_Pointer
;   to determine that an interrupt has come from protected mode during boot.
;
VMM_IDATA_SEG
	PUBLIC	Boot_Fake_Cur_VM_Handle

Boot_Fake_Cur_VM_Handle LABEL DWORD
	dd	3 dup (0)
	.ERRNZ CB_Client_Pointer - 8


VMM_IDATA_ENDS



VMM_DATA_SEG

EXTRN VMM_PD_Base:DWORD
EXTRN Local_AE_Count:WORD
EXTRN Scheduled_AE_Counts:DWORD
EXTRN TSSstart:DWORD
EXTRN VMM_Reenter_Count:DWORD
EXTRN V86_IDT:FWORD
EXTRN Crit_Poll_Ptr:DWORD



Cur_VM_Handle		dd	OFFSET32 Boot_Fake_Cur_VM_Handle   ; VM Handle of Current VM
Sys_VM_Handle		dd	0   ; Linear address of VM1's CB


VM_List_Head	dd	0			; Ptr to list of VM handles
Crit_Block_Sem	dd	?

Ready_Queue		Priority_Queue <>
Wake_Up_Queue		Priority_Queue <>


	PUBLIC	GC_Claim_Count
GC_Claim_Count	dd	0
	PUBLIC	GC_Owner
GC_Owner	dd	0

VM_Terminate_BP dd	?

Crit_Free_Call_List	dd	?		; List handle
Waiting_For_Crit_Free	dd	0


Task_Switch_Call_List	dd	?

Task_Switch_Call_Struc STRUC
TSC_Proc_Addr	dd	?
Task_Switch_Call_Struc ENDS

;
;   This pointer points to a byte that will be set to 0 when the critical
;   section is unowned, and !=0 when the critical section is owned.  It is
;   used by the DOSMGR to determine if it needs to switch to ring 0 when
;   entering a DOS critical seciton.  The Dummy_Byte that it initially points
;   to is used until the DOSMGR registers it's address.
;
V86_Crit_State_Ptr	dd	OFFSET32 Dummy_Crit_Byte
Dummy_Crit_Byte 	db	0

Wake_Up_Event_Sched	db	False

IFDEF DEBUG
DY_Enter_Count		dw	0
	PUBLIC	Ready_Queue
	PUBLIC	Wake_Up_Queue
ENDIF


VMM_DATA_ENDS



VMM_ICODE_SEG

;******************************************************************************
;
;   Scheduler_Init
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

BeginProc Scheduler_Init, PUBLIC

	pushad

	mov	ebx, [Sys_VM_Handle]
	mov	[VM_List_Head], ebx

	mov	[ebx.CB_Client_Pointer], ebp
	mov	[ebx.CB_Task_ESP], ebp
	mov	[ebx.CB_Priority], 1

	mov	esi, OFFSET32 VM_Exit_BP_Hit
	VMMcall Allocate_V86_Call_Back
	mov	[VM_Terminate_BP], eax

	mov	[ebp.Client_IP], ax
	shr	eax, 16
	mov	[ebp.Client_CS], ax

	mov	eax, OFFSET32 Ready_Queue
	call	Init_Pri_Queue

	mov	eax, OFFSET32 Wake_Up_Queue
	call	Init_Pri_Queue

	mov	ecx, 1
	VMMcall Create_Semaphore
	mov	[Crit_Block_Sem], eax

	mov	eax, 0				; No flags
	mov	ecx, SIZE Async_Event_Node	; ECX = Size of each node
	VMMcall List_Create			; Make a new list
	mov	[Crit_Free_Call_List], esi	; Save the list handle

	mov	eax, 0				; No flags
	mov	ecx, SIZE Task_Switch_Call_Struc
	VMMcall List_Create
	mov	[Task_Switch_Call_List], esi

	popad

	ret

EndProc Scheduler_Init


VMM_ICODE_ENDS


VMM_CODE_SEG


;******************************************************************************
;
;   VM_Exit_BP_Hit
;
;   DESCRIPTION:
;	This procedure will be called whenever the VM termination break point
;	is hit.  If it is the system VM then Windows/386 is terminated.  If it
;	is another VM then that VM is destroyed.
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, Flags
;
;==============================================================================

BeginProc VM_Exit_BP_Hit

	cmp	ebx, [Sys_VM_Handle]
	je	VMM_Sys_VM_Terminate		; Jump to exit code

	call	VMM_VM_Terminate		; Tell everyone about this

	cmp	[GC_Claim_Count], 0
	je	SHORT VMEBH_Not_In_Crit
	cmp	ebx, [GC_Owner]
	jne	SHORT VMEBH_Not_In_Crit
	Debug_Out "WIERD!  Terminated VM owns critical section"
	mov	[GC_Claim_Count], 1
	VMMcall End_Critical_Section
VMEBH_Not_In_Crit:
	mov	edx, ebx
	mov	esi, OFFSET32 VM_Normal_Term_Event
	mov	ebx, [Sys_VM_Handle]
	mov	eax, Low_Pri_Device_Boost	; Boost this much
	mov	ecx, PEF_Wait_For_STI OR PEF_Wait_Not_Crit
	VMMcall Call_Priority_VM_Event		; This can return!
	mov	ebx, edx
	VMMcall Suspend_VM			; This CAN'T!
	Debug_Out "FATAL ERROR:  VM executed after terminated!!!"
	Fatal_Error

EndProc VM_Exit_BP_Hit


;******************************************************************************
;
;   VM_Normal_Term_Event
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

BeginProc VM_Normal_Term_Event

	xor	ecx, ecx
	CallRet VMM_VM_Not_Executeable

EndProc VM_Normal_Term_Event


;******************************************************************************
;
;   Scheduler_Create_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Handle of new VM
;
;   EXIT:
;	If carry is set then
;	    ERROR -- Could not intialize VM
;	else
;	    VM has been added to ready queue
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Scheduler_Create_VM, PUBLIC

	pushad

	pushfd
	cli
	mov	esi, ebx			; ESI -> New VM handle
	xchg	esi, [VM_List_Head]		; Put VM at head of list
	mov	[ebx.CB_VM_List_Link], esi	; Set next pointer to old head
	or	[ebx.CB_VM_Status], VMStat_Creating OR VMStat_Suspended
	mov	[ebx.CB_Suspend_Count], 1	; Suspended once
	mov	[ebx.CB_Suspend_Queue], OFFSET32 Ready_Queue
	popfd

;
;   Allocate a stack for the VM to run on.  It will be locked when the VM
;   is resumed.
;
	VMMcall _PageAllocate, <1,PG_VM,ebx,0,0,0,0,PageZeroInit>
	test	eax, eax			; Q: Did we get the memory
	jnz	SHORT SCV_Got_Stack_Mem 	;    Y: Continue
						;    N: Can't create the VM
	mov	[VM_List_Head], esi		; Remove dead VM from list
	popad					; and return with error
	stc
	ret

;
;   Set up the ring 0 stack for this VM.  Note that we leave a gap of size
;   Alt_Cli_Reg_Size at the bottom of the stack that is used for fast mode
;   switching.
;
SCV_Got_Stack_Mem:
	mov	[ebx.CB_Stack_Mem_Handle], eax	; Save handle of stack memory
	add	edx, 1000h-SIZE Client_Reg_Struc-Alt_Cli_Reg_Size
	lea	eax, [edx+Client_Alt_EIP]	; This is where stack switch
	mov	[ebx.CB_TSS_ESP0], eax		; must happen
	mov	[ebx.CB_Client_Pointer], edx	; Set the client pointer
	mov	[ebx.CB_Task_ESP], edx		; And task stack pointer
	sub	edx, Ring0_Stack_Reserve
	sub	edx, 4
	mov	DWORD PTR [edx], OFFSET32 Scheduler_VM_Init
	sub	edx, 8				; Make hole for FS & GS
	mov	[ebx.CB_Stack_Pointer], edx	; Set stack pointer

	call	Time_Slice_Create_VM		; Tell Mr. Time slicer

	popad
	clc
	ret

EndProc Scheduler_Create_VM


;******************************************************************************
;
;   Scheduler_Create_Succeeded
;
;   DESCRIPTION:
;	SysCtrl will call this procedure when a VM has been successfully
;	created.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Scheduler_Create_Succeeded, PUBLIC

IFDEF Debug
	Assert_VM_Handle ebx
	TestMem [ebx.CB_VM_Status], VMStat_Creating
	jnz	SHORT SCS_State_OK
	Debug_Out "ERROR: Schedule_Create_VM_Succeeded called with invalid VM_Status"
SCS_State_OK:
ENDIF
	and	[ebx.CB_VM_Status], NOT VMStat_Creating
	CallRet Time_Slice_State_Change

EndProc Scheduler_Create_Succeeded


;==============================================================================

BeginProc Scheduler_VM_Init

	Assert_Cur_VM_Handle ebx

	xor	ecx, ecx			; BLOCK & DONT PROCESS EVENTS
	VMMcall Begin_Critical_Section		; UNTIL WE GET CRIT SECTION

	mov	ebp, [ebx.CB_Client_Pointer]

	mov	[ebp.Client_EFlags], VM_Mask OR IOPL_Mask

	mov	eax, [VM_Terminate_BP]
	mov	[ebp.Client_IP], ax
	shr	eax, 16
	mov	[ebp.Client_CS], ax

	call	VMM_VM_Init

	VMMcall End_Critical_Section

	jmp	Return_To_VM

EndProc Scheduler_VM_Init


;******************************************************************************
;
;   Scheduler_Destroy_VM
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

BeginProc Scheduler_Destroy_VM, PUBLIC

	Assert_VM_Handle ebx

	pushad

	VMMcall Suspend_VM			; Make sure it's off our queue
						; This forces the time-slicer
						; to stop scheduling it
IFDEF DEBUG
	jnc	SHORT SDV_Suspended_OK
	Debug_Out "ERROR:  Could not suspend VM we are about to destroy"
SDV_Suspended_OK:
ENDIF

	VMMcall _PageFree, <[ebx.CB_Stack_Mem_Handle], 0>

	mov	ecx, [VM_List_Head]		; ECX -> First VM in list
	cmp	ecx, ebx			; Q: Is dead VM first?
	jne	SHORT SDV_Remove_From_List	;    N: Remove from middle
						;    Y: Remove from head
	mov	ecx, [ebx.CB_VM_List_Link]	; ECX = Ptr to next VM in list
	mov	[VM_List_Head], ecx		; Set the new head
	jmp	SHORT SDV_Exit			; DONE!

SDV_Remove_From_List:
	cmp	[ecx.CB_VM_List_Link], ebx	; Q: Next VM = Dead VM?
	je	SHORT SDV_Found_VM		;    Y: Remove it
	mov	ecx, [ecx.CB_VM_List_Link]	;    N: Move down list
	jmp	SDV_Remove_From_List

SDV_Found_VM:
	mov	edx, [ebx.CB_VM_List_Link]	; EDX -> VM past dead VM
	mov	[ecx.CB_VM_List_Link], edx	; Point past dead VM

SDV_Exit:
	call	Time_Slice_State_Change

	popad
	ret

EndProc Scheduler_Destroy_VM




;******************************************************************************
;	  V M M   E X T E R N A L   S E R V I C E   P R O C E D U R E S
;******************************************************************************

BeginDoc
;******************************************************************************
;
;   Adjust_Exec_Priority
;
;   DESCRIPTION:
;	This service is used to raise or lower the execution priority of
;	the specified VM.  Since the non-suspended VM with the highest
;	execution priority is always the current VM, this service will
;	cause a task switch under two circumstances:
;
;	    1.	The execution priority of the current VM is lowered (EAX is
;		negative) and there is another VM with a higher priority
;		that is not suspended.
;	    2.	The execution of a non-suspended VM which is not the current
;		VM is raised (EAX is positive) higher than the current VM's
;		exectuion priority.
;
;	Note that even if the current VM is in a critical section, a task
;	switch will still occur if the priority of another non-suspended VM
;	is raised higher than the current VM's priority.  However, this
;	will only happen when a VM is given a time-critical boost, for
;	example, to simulate a hardware interrupt.
;
;	There are equates defined in VMM.INC that should be used when adjusting
;	a VM's priority.  They are listed below in order from lowest to highest.
;
;	    EQUATE NAME 	    DESCRIPTION
;	    ----------------------  ----------------------------------------
;	    Reserved_Low_Boost	    Reserved for use by system.
;	    Cur_Run_VM_Boost	    Time-slice scheduler boosts each VM in turn
;					by this value to force them to run
;					for their alloted time-slice.
;	    Low_Pri_Device_Boost    Used by VxDs that want need an event to
;					be processed in a timely fashion but
;					that are not extremely time critical.
;	    High_Pri_Device_Boost   Time critical operations that should not
;					circumvent the critical section boost
;					should use this boost.
;	    Critical_Section_Boost  VM priority is boosted by this value when
;					Begin_Critical_Section is called.
;	    Time_Critical_Boost     Events that must be processed even when
;					another VM is in a critical section
;					should use this boost.	For example,
;					VPICD uses this when simulating
;					hardware interrupts.
;	    Reserved_High_Boost     Reserved for use by system.
;
;	It is often more convienient to call Call_Priority_VM_Event than
;	to call this service directly.
;
;   ENTRY:
;	EAX = + or - priority boost (signed long integer)
;	EBX = VM handle
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Adjust_Exec_Priority, High_Freq, Service

IFDEF DEBUG
	Assert_VM_Handle ebx

	test	eax, eax
	jnz	SHORT APB_Non_Zero
	Trace_Out "WARNING: Attempt to adjust priority boost of VM #EBX by 0"
APB_Non_Zero:
	push	eax
	add	eax, [ebx.CB_Priority]
	jge	SHORT APB_Pri_Not_Negative
	Debug_Out "ERROR: Adjusted priority boost of VM #EBX negative!"
APB_Pri_Not_Negative:
	pop	eax

;------------------------------------------------------------------------------
;
;   Debugging code to trace all priority changes


NUM_PRI_CHANGES EQU	100

VxD_DATA_SEG

ALIGN	4

Trc_EIP 	dd	NUM_PRI_CHANGES dup (0)
Trc_VM		dd	NUM_PRI_CHANGES dup (0)
Trc_ADJ 	dd	NUM_PRI_CHANGES dup (0)

Trc_Next_EIP	dd	offset32 Trc_EIP
Trc_Next_VM	dd	offset32 Trc_VM
Trc_Next_ADJ	dd	offset32 Trc_ADJ

Trc_Flg 	db	0

VxD_DATA_ENDS

	cmp	[Trc_Flg],0
	jne	short Log_Trc
Log_Trc_Done:

ENDIF

;------------------------------------------------------------------------------
;
;   Start of non-debug code
;
;------------------------------------------------------------------------------

	cmp	ebx, [Cur_VM_Handle]
	jne	SHORT AEP_Not_Cur_VM
	add	[ebx.CB_Priority], eax		; Q: Increased priority?
	jnc	SHORT AEP_Exit			;    Y: Won't task switch
	cli
	CallRet Yield

AEP_Not_Cur_VM:
	add	[ebx.CB_Priority], eax
	cli
	cmp	[ebx.CB_Queue], 0		; Q: Attached to a queue?
	je	SHORT AEP_Sti_Exit		;    N: No need to yield
						;    Y: Move it around
	push	eax
	mov	eax, [ebx.CB_Queue]		; EAX = Queue VM attached to
	call	Remove_VM_From_Queue		; Change the priority
	call	Insert_VM_In_Queue
	cmp	eax, OFFSET32 Ready_Queue
	pop	eax
	jne	SHORT AEP_Sti_Exit
	test	eax, eax
	jns	Yield

AEP_Sti_Exit:
	sti
AEP_Exit:
	ret


IFDEF DEBUG
Log_Trc:
	push	edi
	push	eax
	cld

	Queue_Out "Adjust VM #EBX by #EAX"


	mov	edi,[Trc_Next_EIP]
	mov	eax,dword ptr [esp+8]
	stosd
	cmp	edi,offset32 Trc_EIP + (NUM_PRI_CHANGES * 4)
	jb	short Log_Trc_NoWrp1
	mov	edi, offset32 Trc_EIP
Log_Trc_NoWrp1:
	mov	[Trc_Next_EIP],edi

	push	ebx
	mov	ebx, [ebx.CB_Priority]
	add	ebx, eax
	Queue_Out "Called from ?EAX making new pri #EBX"
	pop	ebx


	mov	edi,[Trc_Next_VM]
	mov	eax,ebx
	stosd
	cmp	edi,offset32 Trc_VM + (NUM_PRI_CHANGES * 4)
	jb	short Log_Trc_NoWrp2
	mov	edi, offset32 Trc_VM
Log_Trc_NoWrp2:
	mov	[Trc_Next_VM],edi

	mov	edi,[Trc_Next_ADJ]
	mov	eax,dword ptr [esp]
	stosd
	cmp	edi,offset32 Trc_ADJ + (NUM_PRI_CHANGES * 4)
	jb	short Log_Trc_NoWrp3
	mov	edi, offset32 Trc_ADJ
Log_Trc_NoWrp3:
	mov	[Trc_Next_ADJ],edi

	pop	eax
	pop	edi
	jmp	Log_Trc_Done
ENDIF

EndProc Adjust_Exec_Priority

IFDEF DEBUG

BeginProc Debug_PLog_Exec_Priority, PUBLIC

	pushfd
	cli
	inc	[Trc_Flg]
	and	[Trc_Flg], 00000001B
	popfd
	mov	edi, [Trc_Next_EIP]
	mov	esi, [Trc_Next_VM]
	mov	edx, [Trc_Next_ADJ]
	mov	ecx, NUM_PRI_CHANGES + 1
	jmp	short DEPNext

DEPShow:
	mov	eax, dword ptr [edx]
	or	eax, dword ptr [edi]
	or	eax, dword ptr [esi]
	je	short DEPNext
	push	ecx
	sub	ecx, NUM_PRI_CHANGES
	neg	ecx
	trace_out "#CL ",NO_EOL
	mov	ebx,[esi]
	mov	eax,[edi]
	mov	ecx,[edx]
	trace_out "Adjust #ECX, VM #EBX, from (#EAX) ?EAX"
	pop	ecx
DEPNext:
	sub	edx,4
	sub	edi,4
	sub	esi,4
	cmp	edx, offset32 Trc_ADJ
	jae	short DEPLoop
	mov	edi, offset32 Trc_EIP + ((NUM_PRI_CHANGES-1) * 4)
	mov	esi, offset32 Trc_VM  + ((NUM_PRI_CHANGES-1) * 4)
	mov	edx, offset32 Trc_ADJ + ((NUM_PRI_CHANGES-1) * 4)
DEPLoop:
	loop	DEPShow
PrintLogState:
	cmp	[Trc_Flg], 0
	jne	short Log_ON
Log_OFF:
	trace_out "Adjust_Exec_Priority LOGGING is OFF"
	jmp	short DEPDone

Log_ON:
	trace_out "Adjust_Exec_Priority LOGGING is ON"
DEPDone:
	ret

EndProc Debug_PLog_Exec_Priority

BeginProc Reset_PLog_Exec_Priority, PUBLIC

	Trace_Out "Are you sure you want to reset Adjust_Exec_Priority LOGGING info (Y/N)? ", NO_EOL
	EXTRN	Debug_Confirm:NEAR
	call	Debug_Confirm
	jc	SHORT ResetDone
	xor	eax,eax
	cld
	mov	edi, offset32 Trc_EIP
	mov	[Trc_Next_EIP], edi
	mov	ecx,NUM_PRI_CHANGES
	rep	stosd
	mov	edi, offset32 Trc_VM
	mov	[Trc_Next_VM], edi
	mov	ecx,NUM_PRI_CHANGES
	rep	stosd
	mov	edi, offset32 Trc_ADJ
	mov	[Trc_Next_ADJ], edi
	mov	ecx,NUM_PRI_CHANGES
	rep	stosd
ResetDone:
	call	PrintLogState
	ret

EndProc Reset_PLog_Exec_Priority

ENDIF

BeginDoc
;******************************************************************************
;
;   Suspend_VM
;
;   DESCRIPTION:
;	This service will suspend the execution of a specified Virtual Machine.
;	Any VM except the system VM that is not in a critical section can be
;	suspended.  This service will fail if the specified VM is the critical
;	section owner or the specified VM is the system VM.  The system VM can
;	never be suspended.
;
;	This service maintains a count that is incremented each time a VM
;	suspended.  Therefore, if this service is called N times for a given
;	VM, Resume_VM must be called N times before the VM will be executed.
;
;	When a VM is begin suspended for the first time (its suspend count
;	is incremented from 0 to 1), all devices will receive a control
;	call with EAX = VM_Suspend.  Devices may NOT refuse to suspend
;	a VM.  However, VxD are allowed to fail the "VM_Resume" control
;	call.  Subsequent calls to Suspend_VM will not result in a
;	VM_Suspend control call until the VM has been resumed.
;
;	When a VM is suspended the CB_VM_Status field in the control block
;	will have the VMStat_Suspended bit set.  When a VM is suspended,
;	VxDs should not touch any memory owned by that VM unless the VxD
;	has previously locked the memory.  You MAY examine or modify the
;	contents of a suspended VM's control block.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	If carry flag clear then
;	    VM suspended
;	else
;	    Error:  Could not suspend VM (VM is in a critical section or
;		    is the system VM)
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Suspend_VM, Service

	Assert_VM_Handle ebx

	pushad
	cli

	cmp	ebx, [Sys_VM_Handle]		; Q: Suspending system VM?
	je	SHORT SV_Failed 		;    Y: Can't do it.
	cmp	ebx, [GC_Owner]
	jne	SHORT SV_OK_To_Suspend
SV_Failed:
	Debug_Out "Failed to suspend VM #EBX"
	stc
	jmp	DEBFAR SV_Exit

SV_OK_To_Suspend:
	or	[ebx.CB_VM_Status], VMStat_Suspended
	inc	[ebx.CB_Suspend_Count]
	cmp	[ebx.CB_Suspend_Count], 1
	ja	DEBFAR SV_Worked

	cmp	ebx, [Cur_VM_Handle]
	je	SHORT SV_Cur_VM

	mov	eax, [ebx.CB_Queue]
IFDEF DEBUG
	test	eax, eax
	jnz	SHORT SV_On_A_Queue
	Debug_Out "ERROR:  VM is not current VM and is NOT on a queue at suspend VM!"
SV_On_A_Queue:
ENDIF


	call	Remove_VM_From_Queue		; Remove it from queue
	cmp	eax, OFFSET32 Wake_Up_Queue	; Q: Was it about to run?
	jne	SHORT SV_Save_Queue		;    N: Leave on this queue
	mov	eax, OFFSET32 Ready_Queue	;    Y: On ready queue at resume

SV_Save_Queue:
	mov	[ebx.CB_Suspend_Queue], eax
	mov	eax, [ebx.CB_Semaphore]
	mov	[ebx.CB_Suspend_Sem], eax
	and	[ebx.CB_VM_Status], NOT VMStat_Blocked
	test	eax, eax
	jz	SHORT SV_Tell_Devices
	inc	[eax.Sem_Token_Count]
SV_Tell_Devices:
	sti
	call	Suspend_Call_Devices
	jmp	SHORT SV_Worked

SV_Cur_VM:
	mov	[ebx.CB_Suspend_Queue], OFFSET32 Ready_Queue
	mov	[ebx.CB_Suspend_Sem], 0
	mov	edx, ebx
	mov	esi, OFFSET32 Suspend_Event
	VMMcall Schedule_Global_Event
	mov	[ebx.CB_Suspend_Event], esi

SV_Run_Next_VM:
	call	Run_Next_Ready_VM

SV_Worked:
	clc
SV_Exit:
	sti
	popad
	ret

EndProc Suspend_VM


;******************************************************************************
;
;   Suspend_Event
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

BeginProc Suspend_Event

	mov	ebx, edx
	mov	[ebx.CB_Suspend_Event], 0

Suspend_Call_Devices:
	mov	eax, VM_Suspend
	VMMcall System_Control
	call	Time_Slice_State_Change

	call	VMInt_Suspend_VM
	call	Nest_Exec_Suspend_VM
	VMMcall _PageUnlock, <[ebx.CB_Stack_Mem_Handle], 1, 0, 0>
	CallRet _MMGR_Suspend_VM

EndProc Suspend_Event


BeginDoc
;******************************************************************************
;
;   Resume_VM
;
;   DESCRIPTION:
;	This service is used to resume the execution of a VM that was
;	previously suspended by a call to Suspend_VM.  If the suspend count
;	is decremented to 0, the VM will be placed on the queue of ready
;	processes.  A task switch will occur to the resumed VM if it has
;	a higher priority than the current VM.
;
;	It is sometimes not possible to resume a VM.  Normally this is
;	because a VxD is unable to lock the VM's memory handles.  Every
;	VxD is notified when a VM is resumed and can fail the call.  In
;	This case, this service will return with carry set and the VM
;	will remain suspended with a suspend count of 1.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	If carry clear then
;	    If suspend count decermented to 0 then VM is runnable
;	else
;	    Error could not resume (Suspend count remains 1)
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Resume_VM, Service

IFDEF DEBUG
	Assert_VM_Handle ebx

	TestMem [ebx.CB_VM_Status], VMStat_Suspended
	jnz	SHORT RV_Suspended
	Debug_Out "ERROR:  Resume VM called for a non-suspended VM"
RV_Suspended:
ENDIF
	pushad
	dec	[ebx.CB_Suspend_Count]		; Q: Should we really wake VM up
	jnz	RV_Success			;    N: Do nothing else
						;    Y: Reset supend state

	xor	esi, esi			; ESI = 0
	xchg	esi, [ebx.CB_Suspend_Event]	; Get event handle
	test	esi, esi			; Q: Suspend event pending?
	jz	SHORT RV_Really_Suspended	;    N: Must resume it
	VMMcall Cancel_Global_Event		;    Y: Never call event!
	jmp	SHORT RV_Put_VM_In_Queue	;	DONE!  Resumed!

RV_Really_Suspended:
	VMMcall _PageLock, <[ebx.CB_Stack_Mem_Handle], 1, 0, 0>
	test	eax, eax
	jz	RV_Cant_Resume

	call	_MMGR_Resume_VM 		; Q: Can memory manager do it?
	jc	RV_Cant_Resume			;    N: Return error

	call	Nest_Exec_Resume_VM		; Q: Can we lock PM locked stack
	jc	RV_Suspend_MMGR_Again		;    N: Tell MMGR to suspend

	call	VMInt_Resume_VM 		; Q: Can we lock PM IDT?
	jc	RV_Suspend_MMGR_Again		;    N: Tell MMGR to suspend

	mov	eax, VM_Resume			; Tell the devices
	VMMcall System_Control			; This unwinds automatically
	jc	DEBFAR RV_Suspend_Nest_Exec	; if it fails (re-suspends it)

RV_Put_VM_In_Queue:
	cli
	and	[ebx.CB_VM_Status], NOT VMStat_Suspended

	mov	eax, [ebx.CB_Suspend_Queue]	; EAX = Queue to put VM on
	cmp	eax, OFFSET32 Ready_Queue	; Q: On the ready queue?
	jne	SHORT RV_Put_On_Sem_Queue
RV_Put_On_Ready_Queue:
	mov	[ebx.CB_Semaphore], 0
	and	[ebx.CB_VM_Status], NOT VMStat_Blocked
;
;   Must call time-slicer BEFORE VM is put on ready queue but AFTER resetting
;   the BLOCKED status.  We must always yield IMMEDIATELY after we insert a
;   VM in the ready queue but we need to call the time-slicer before we yield.
;
	call	Time_Slice_State_Change
	cli
	call	Insert_VM_In_Queue		; Put new VM on ready queue
	call	Yield
	jmp	SHORT RV_Success


RV_Put_On_Sem_Queue:
	mov	edx, [ebx.CB_Suspend_Sem]	; EDX = Semaphore VM was on
	dec	[edx.Sem_Token_Count]		; Q: Any tokens free?
	jl	SHORT RV_Must_Block		;    N: Put it back on queue
	or	[ebx.CB_VM_Status],VMStat_Awakening ;Y: Tell VM it was signaled!
    %OUT DO SOMETHING FOR RESUME FOR A BLOCKED VM!
    ;;;    mov	   [ebx.CB_Signal_Flag], True
	mov	eax, OFFSET32 Ready_Queue	;	Place VM on ready queue
	jmp	RV_Put_On_Ready_Queue

RV_Must_Block:
	mov	[ebx.CB_Semaphore], edx 	; Set up semaphore again
	or	[ebx.CB_VM_Status], VMStat_Blocked
	%OUT HERE TOO! TIME SLICER NEED TO KNOW?  I DON'T THINK SO!
     ;;;   mov	   [ebx.CB_Signal_Flag], False
	call	Insert_VM_In_Queue		; Put VM on blocked queue again

	cmp	[ebx.CB_AE_Count], 0		; Q: Any VM events pending
	je	SHORT RV_No_Events		;    N: Don't run it
	call	Signal_Events_Pending		;    Y: May want to service them

RV_No_Events:
	cmp	edx, [Crit_Block_Sem]		; Q: Is VM waiting for crit?
	jne	SHORT RV_Success		;    N: Done!
	cmp	[GC_Owner], 0
	jne	SHORT RV_Success
	mov	eax, edx
	VMMcall Signal_Semaphore


RV_Success:
	sti
	popad
	clc
	ret

RV_Suspend_Nest_Exec:
	call	Nest_Exec_Suspend_VM

RV_Suspend_MMGR_Again:
	call	_MMGR_Suspend_VM

RV_Cant_Resume:
	Trace_Out "Resume_VM failed for VM #EBX"
	inc	[ebx.CB_Suspend_Count]
	popad
	stc
	ret

EndProc Resume_VM


BeginDoc
;******************************************************************************
;
;   Begin_Critical_Section
;
;   DESCRIPTION:
;	This service causes the current VM to enter a global critical section.
;	Only one VM can own the critical section at a time.  If a VM
;	calls this service while another VM owns the critical section
;	then the current VM will block until the critical section is
;	released.
;
;	The critical section is maintained as a count and so N calls to
;	Begin_Critical_Section must be followed by N calls to End_Critical_-
;	Section before the VM will leave the critical section.
;
;	When the critical section is first claimed, the execution priority
;	of the current VM is boosted by the "Critical_Section_Boost" value
;	defined in VMM.INC.  This means that task switches to other VMs will
;	only occur for time-critical operations such as simulating hardware
;	interrupts or if the VM blocks on a semaphore.
;
;	Critical sections are used for code that must not be entered in
;	more than one VM.  For example, while in DOS, the DOSMGR VxD
;	places the VM in a critical section.  If another VM makes a DOS
;	call then it will block until the critical section owner's DOS
;	call completes.
;
;	Sometimes it is preferable to boost the current VM by the "Time_
;	Critical_Boost" value instead of entering a critical section.  This
;	prevents the main thread of execution from running in all but the
;	current VM but avoids blocking a VM when it is not really necessary.
;
;	A task switch will occur if the current VM must wait for the critical
;	section (another VM is in the critical section).  The caller should
;	set the appropriate flags so that VM interrupts can be serviced in
;	a timely fashion.  Normally, VxDs will want to use the Block_Svc_Ints
;	option and sometimes will want to force the VM's interrupt state to
;	enabled using the Block_Enable_Ints flag.  For example, when the
;	DOSMGR calls this service it sets both the Block_Svc_Ints and
;	Block_Enable_Ints flags so that the current VM will be able to process
;	hardware interrupts.
;
;   ENTRY:
;	ECX = Flags
;	      Block_Svc_Ints - Service interrupts in the VM if the VM blocks
;		    for the critical section.
;	      Block_Svc_If_Ints_Locked - Service interrupts in the VM if the
;		    VM blocks for the critical section AND the
;		    VMStat_V86IntsLocked flag is set.
;	      Block_Enable_Ints - Service interrupt events in the VM even if
;		    the VM does not currently have interrupts enabled (force
;		    interrupts to be enabled).	This flag is only relevant if
;		    either Block_Svc_Ints or Block_Svc_If_Ints_Locked is set.
;	      NOTE:  The new 3.1 flag Block_Poll should not be used when
;		     claiming the critical section since, by definition,
;		     another VM must be run to release the critical section.
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc
;------------------------------------------------------------------------------
;
;   WARNING ABOUT ENABLING INTERRUPTS:	If the VM will not block, interrups
;	*MUST NOT* be enabled during this call.  It is called by VMTRAP.ASM
;	to enter the critical section from faults from virtual mode.  These
;	calls will never block, and interrupts should never be enabled.
;
;------------------------------------------------------------------------------


BeginProc Begin_Critical_Section, High_Freq, Service

IFDEF DEBUG
	push	ecx
	and	ecx, NOT (Block_Svc_Ints OR Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	pop	ecx
	jz	BCS_Flags_OK
	Trace_Out "ERROR:  Invalid flags #ECX passed to Begin_Critical_Seciton"
	Trace_Out " "
	Trace_Out "ENTRY:"
	Trace_Out "    ECX = Flags"
	Trace_Out "          Block_Svc_Ints - Service interrupts in the VM if the VM blocks"
	Trace_Out "                for the critical section."
	Trace_Out "          Block_Svc_If_Ints_Locked - Service interrupts in the VM if the"
	Trace_Out "                VM blocks for the critical section AND the"
	Trace_Out "                VMStat_V86IntsLocked flag is set."
	Trace_Out "          Block_Enable_Ints - Service interrupt events in the VM even if"
	Trace_Out "                the VM does not currently have interrupts enabled (force"
	Trace_Out "                interrupts to be enabled).  This flag is only relevant if"
	Trace_Out "                either Block_Svc_Ints or Block_Svc_If_Ints_Locked is set."
	Trace_Out " "
	Debug_Out "Please correct this as soon as possible -- This will be a fatal error soon"
	xor	ecx, ecx
BCS_Flags_OK:
ENDIF

	push	ebx
BCS_Try_Again:
	mov	ebx, [Cur_VM_Handle]		; EBX = Guy that wants it
	cmp	ebx, [GC_Owner] 		; Q: Does he own it already?
	jne	SHORT BCS_Not_Owner		;    N: See if he can get it
	inc	[GC_Claim_Count]		;    Y: Owns it one more time
IFDEF DEBUG
	jnz	short BCSD10
	Debug_out "Begin_Critical_Section INCed GC_Claim_Count to 0!"
BCSD10:
ENDIF
	pop	ebx
	ret


;
;   VM does not currently own critical section.  Block on critical section
;   semaphore if necessary.  Note that since this semaphore is NOT touched
;   during interrupt time, we do not need to do a CLI here.  However, we
;   must disable interrupts if we call the Wait_Semaphore code (by calling
;   WS_Must_Wait).
;
BCS_Not_Owner:
	add	[ebx.CB_Priority], Critical_Section_Boost
	push	eax
	mov	eax, [Crit_Block_Sem]
	dec	[eax.Sem_Token_Count]		; Q: Any tokens available?
	jns	DEBFAR BCS_Got_Crit		;    Y: Own crit section

	push	ecx
	mov	ecx, [eax.Sem_Unblock_Count]	; Get unblock count
	jecxz	SHORT BCS_Gotta_Block		; If none then must block
	dec	ecx				; else GRAB CRIT NOW!
	mov	[eax.Sem_Unblock_Count], ecx	; One less unblock
	inc	[eax.Sem_Token_Count]		; One more token
	pop	ecx
	jmp	DEBFAR BCS_Got_Crit

BCS_Gotta_Block:
	pop	ecx
	sub	[ebx.CB_Priority], Critical_Section_Boost/2
	cli
	call	WS_Must_Wait
IFDEF DEBUG
	Assert_Ints_Enabled
	cmp	[GC_Owner], 0
	je	SHORT BCS_VM_OK
	cmp	[GC_Owner], ebx
	je	SHORT BCS_VM_OK
	Trace_Out "SCHEDULER STATE ERROR:  Woke up after wait for crit section for VM #EBX"
	Debug_Out "and GC_Owner is other VM handle"
BCS_VM_OK:
ENDIF
	mov	eax, Critical_Section_Boost/2
	cmp	[GC_Owner], ebx 		; Q: Got it from nested call?
	je	SHORT BCS_Got_It_Nested 	;    Y: Must DECREASE priority
	add	[ebx.CB_Priority], eax		;    N: Increase to crit pri

BCS_Got_Crit:
	mov	[GC_Owner], ebx

;
;   Set the VM ID in the critical section state byte in VM land
;
	mov	ebx, [ebx.CB_VMID]
	mov	eax, [V86_Crit_State_Ptr]
	mov	BYTE PTR [eax], bl

;
;   WARNING:  This MUST remain an INC.	Mov [GC_Claim_Count], 1 will not work
;   for nested Begin_Critical_Section calls.
;
BCS_Exit:
	inc	[GC_Claim_Count]		;	Count=Count+1
	pop	eax
	pop	ebx
	ret

;
;   We blocked for the critical section multiple times in the same VM and
;   became the critical section owner from a nested call.
;
BCS_Got_It_Nested:
	neg	eax
	VMMcall Adjust_Exec_Priority		; boost since may cause re-sched
	jmp	BCS_Exit

EndProc Begin_Critical_Section



BeginDoc
;******************************************************************************
;
;   End_Critical_Section
;
;   DESCRIPTION:
;	This service is used to release the global critical section after
;	a call to Begin_Critical_Section has been issued.  If the critical
;	section ownership count is decremented to 0 then ownership of the
;	critical section is released.  Since releasing the critical section
;	lowers the execution priority of the current VM, this service will
;	cause a task-switch if a non-suspended VM has a higher priority.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc
;==============================================================================
;
;   IMPLEMENTATION WARNING:  If the critical section is not actually freed
;   interrupts must *not* be enabled by this call.  While performing a system
;   exit, the critical section will never be freed, but this service will be
;   called.
;
;==============================================================================



BeginProc End_Critical_Section, High_Freq, Service

	cmp	[GC_Claim_Count], 0		; DO NOT DEC through 0
IFDEF DEBUG
	jne	SHORT ECS_Count_OK
	Debug_Out "ERROR:  End_Critical_Section called when crit section unowned!"
ECS_Count_OK:
	pushfd
	push	ebx
	mov	ebx, [GC_Owner]
	cmp	ebx, [Cur_VM_Handle]
	je	SHORT ECS_VM_OK
	Debug_Out "ERROR: Non-owner of critical section called End_Critical_Section"
ECS_VM_OK:
	pop	ebx
	popfd
ENDIF
	je	short ECS_SkipDec		; DO NOT DEC through 0
	dec	[GC_Claim_Count]		; Q: Still own it anyway?
	jz	SHORT ECS_Crit_Free		;    N: Yield to highest pri
ECS_SkipDec:
	ret					;    Y: Just return

;
;   Critical section is now free -- Call anyone who wanted to know about this
;
ECS_Crit_Free:
	push	eax

	mov	eax, [V86_Crit_State_Ptr]
	mov	BYTE PTR [eax], 0		; Zero the VM ID in VM land

	xor	eax, eax
	xchg	eax, [GC_Owner]

	sub	[eax.CB_Priority], Critical_Section_Boost
	mov	eax, [Crit_Block_Sem]
	cli
	inc	[eax.Sem_Token_Count]
	jle	SHORT ECS_Wake_Up_VM
	pop	eax
	CallRet Yield

ECS_Wake_Up_VM:
	call	SS_Wake_Up_VM
	sti
	pop	eax
	ret

EndProc End_Critical_Section


BeginDoc
;******************************************************************************
;
;   End_Crit_And_Suspend
;
;   DESCRIPTION:
;	This service will release the critical section and immediately
;	suspend the current VM.  It is used to block a VM until another
;	event can be processed.  This service is used by the SHELL VxD to
;	display Windows dialogue boxes using code similar to this:
;
;	    Show_Dialogue_Box:
;		VMMcall Get_Crit_Section_Status
;		jc	Cant_Do_It!
;		VMMcall Begin_Critical_Section
;		mov	eax, Low_Pri_Device_Boost
;		VMMcall Get_System_VM_Handle
;		mov	ecx, 11b
;		mov	edx, OFFSET32 (Dialogue_Box_Data_Strucure)
;		mov	esi, OFFSET32 Show_Dialogue_Event
;		VMMcall Call_Priority_VM_Event
;		VMMcall End_Crit_And_Suspend
;		jc	Did_Not_Work!
;		; (When End_Crit_And_Suspend returns the dialogue box
;		;  will have been displayd)
;
;	    Show_Dialogue_Event:
;		(Call Windows to display the dialogue box)
;		mov	ebx, [Handle_Of_VM_That_Called_Show_Dialogue_Box]
;		VMMcall Resume_VM
;		jc	Error!
;		ret
;
;	The "Show_Dialogue_Box" procedure enters a critical section to
;	prevent the "Call_Priority_VM_Event" service from switching to
;	the system VM immediately.  It then calls End_Crit_And_Suspend
;	which blocks the current VM.  The "Show_Dialogue_Event" procedure
;	runs in the system (Windows) VM and actually displays the
;	dialogue box.  When it is finished it resumes the VM that called
;	"Show_Dialogue_Box".
;
;	This service must only be called when the critical section has
;	been claimed ONCE.  That is the reason for the initial test of
;	the critical section state in the "Show_Dialogue_Box" procedure
;	in the example code.
;
;   ENTRY:
;	None
;
;   EXIT:
;	If carry set then
;	    ERROR:  Could not suspend VM or could not release critical
;		    section (crit claim count != 1)
;		    Claim count is NOT decremented (End_Crit not done)
;	else
;	    Call worked.  VM execution restarted by another VM calling
;	    "Resume_VM".
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc End_Crit_And_Suspend, Service

	cmp	[GC_Claim_Count], 1		; Q: Valid to call now?
	jne	SHORT ECAS_Error		;    N: Nuke this VM!

	push	ebx
	mov	ebx, [Cur_VM_Handle]
	cmp	ebx, [GC_Owner]
	jne	SHORT ECAS_Error
	dec	[GC_Claim_Count]		; End critical section now
	sub	[ebx.CB_Priority], Critical_Section_Boost
	mov	[GC_Owner], 0

	push	eax

	mov	eax, [V86_Crit_State_Ptr]
	mov	BYTE PTR [eax], 0		; Set VM ID in VM land to 0

	mov	eax, [Crit_Block_Sem]
	VMMcall Signal_Semaphore
	pop	eax
	VMMcall Suspend_VM			; May return with carry set!
	pop	ebx

	ret


ECAS_Error:
	Debug_Out "End_Crit_And_Suspend called with Crit Count <> 1!"
	stc
	ret

EndProc End_Crit_And_Suspend


BeginDoc
;******************************************************************************
;
;   Claim_Critical_Section
;
;   DESCRIPTION:
;	This service will increment the critical section count by the
;	specified value.  It has the same effect as calling Begin_Critical_-
;	Section repeatedly but is faster.  Refer to the documentation for
;	Begin_Critical_Section for more information on the various side
;	effects of entering a critical section.
;
;   ENTRY:
;	EAX = # of times to claim the critical section (0 is valid & ignored)
;	ECX = Flags
;	      Block_Svc_Ints - Service interrupts in the VM if the VM blocks
;		    for the critical section.
;	      Block_Svc_If_Ints_Locked - Service interrupts in the VM if the
;		    VM blocks for the critical section AND the
;		    VMStat_V86IntsLocked flag is set.
;	      Block_Enable_Ints - Service interrupt events in the VM even if
;		    the VM does not currently have interrupts enabled (force
;		    interrupts to be enabled).	This flag is only relevant if
;		    either Block_Svc_Ints or Block_Svc_If_Ints_Locked is set.
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Claim_Critical_Section, Service

	test	eax, eax
	jz	SHORT CCS_Exit
	VMMcall Begin_Critical_Section
	add	[GC_Claim_Count], eax
	dec	[GC_Claim_Count]
CCS_Exit:
	ret

EndProc Claim_Critical_Section


BeginDoc
;******************************************************************************
;
;   Release_Critical_Section
;
;   DESCRIPTION:
;	This service will decrement the critical section count by the
;	specified value.  It has the same effect as calling End_Critical_-
;	Section repeatedly but is faster.
;
;   ENTRY:
;	ECX = # of times to release ownership of critical section (0 valid)
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Release_Critical_Section, Service

IFDEF DEBUG
	cmp	[GC_Claim_Count], ecx
	jae	SHORT RCS_Count_OK
	Debug_Out "ERROR:  Attempt to Release_Critical_Section #ECX times through 0"
	Fatal_Error
RCS_Count_OK:
ENDIF

	jecxz	SHORT RCS_Exit			; If 0 then do nothing
	inc	[GC_Claim_Count]		; Enter crit 1 extra time
	sub	[GC_Claim_Count], ecx		; Leave it ECX times
	VMMjmp	End_Critical_Section		; Leave it again (may yield)
RCS_Exit:
	ret

EndProc Release_Critical_Section


BeginDoc
;******************************************************************************
;
;   Get_Crit_Status_No_Block (Version 3.1 only)
;
;   DESCRIPTION:
;	This service may be called at interrupt time (it is an async service).
;
;	This service is identical to Get_Crit_Section_Status except that
;	it will never block due to a "delayed" call to End_Critical_Section.
;	This means that it may indicate that the critical section is currently
;	owned even when it will be released before returning to the VM.
;
;	This service returns the critical section claim count in ECX and the
;	owner of the critical section in EBX.  If ECX is 0 then the current
;	VM handle will be returned in EBX.
;
;	If this service returns with the carry flag set then the VM is in a
;	time-critical operation such as a hardware interrupt simulation.
;	(It has an execution priority >= Critical_Section_Boost).
;
;
;   ENTRY:
;	(No entry parameters)
;
;   EXIT:
;	EBX = VM handle of current owner (Current VM if ECX = 0)
;	ECX = # of times critical section claimed
;	If carry set then VM is in a time-critical operation or critical
;	section.
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Get_Crit_Status_No_Block, High_Freq, Async_Service

	mov	ecx, [GC_Claim_Count]
	jecxz	GCSNB_Return_Cur_VM
	mov	ebx, [GC_Owner]
	stc
	ret

GCSNB_Return_Cur_VM:
	mov	ebx, [Cur_VM_Handle]
	cmp	[ebx.CB_Priority], Critical_Section_Boost
	cmc
	ret

EndProc Get_Crit_Status_No_Block


BeginDoc
;******************************************************************************
;
;   Get_Crit_Section_Status
;
;   DESCRIPTION:
;	This is not an async service and may not be called at interrupt time.
;
;	This service returns the same data as Get_Crit_Status_No_Block, but
;	it makes sure that any "delayed" calls to End_Critical_Section are
;	made first.  This imposes two new restrictions that were not imposed
;	by this service in version 3.00:
;
;	    A call to this service may cause a task switch (via an End_Crit)
;	    This service may not be called at interrupt time.
;
;	This service returns the critical section claim count in ECX and the
;	owner of the critical section in EBX.  If ECX is 0 then the current
;	VM handle will be returned in EBX.
;
;	If this service returns with the carry flag set then the VM is in a
;	time-critical operation such as a hardware interrupt simulation.
;	(It has an execution priority >= Critical_Section_Boost).
;
;   NOTE FOR 3.1 VxDs:
;	Windows 3.1 will sometimes delay releasing the critical section until
;	events are processed.  The Begin_Critical_Section claim will, of course,
;	never be delayed.  However, the call to End_Critical_Section will be
;	delayed at times.  To make sure that the critical section status is
;	is "up to date" you must call this service.  This is important, for
;	example, if an operation will fail if the critical section is owned.
;
;   ENTRY:
;	(No entry parameters)
;
;   EXIT:
;	EBX = VM handle of current owner (Current VM if ECX = 0)
;	ECX = # of times critical section claimed
;	If carry set then VM is in a time-critical operation or critical
;	section.
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Get_Crit_Section_Status, High_Freq, Service

;
;   NOTE: Changes to this code will also require you to change Return_To_VM
;
	mov	ebx, [Crit_Poll_Ptr]
	mov	cx, WORD PTR [ebx]

	cmp	ch, cl				; Q: Taken = Current low claim?
	je	DEBFAR GCSS_Crit_OK		;    Y: Nothing to do
						;    N: Should need to exit
IFDEF DEBUG
	or	cl, cl
	jnz	SHORT Leave_State_Incorrect
	or	ch, ch
	jnz	SHORT Leave_State_Correct
Leave_State_Incorrect:
	Debug_Out "ERROR AT GET_CRIT_SECTION_STATUS:  Crit poll state = #CX -- Invalid"
Leave_State_Correct:
	cmp	[GC_Claim_Count], 0
	jne	SHORT Leave_In_Crit
	Debug_Out "GCSS ERROR:  Crit section not claimed at poll exit free crit"
Leave_In_Crit:
ENDIF
	push	eax
	mov	eax, [Cur_VM_Handle]
;
;   We may have switched away from the VM that wants to leave the critical
;   section.  In this case, we will wait until returning to that VM before
;   leaving the crit section
;
	cmp	eax, [GC_Owner] 		; Q: Returning to crit owner?
	jne	SHORT GCSS_Skip_End_Crit	;    N: Do nothing

IFDEF DEBUG
	cmp	ch, BYTE PTR [eax.CB_VMID]
	je	SHORT Leave_ID_OK
	Debug_Out "ERROR: Current crit claim ID invalid, state #CX"
Leave_ID_OK:
ENDIF
	mov	BYTE PTR [ebx+1], cl		; Zero taken ID
	VMMcall End_Critical_Section		; Leave this here crit

GCSS_Skip_End_Crit:
	pop	eax

GCSS_Crit_OK:
	VMMjmp	Get_Crit_Status_No_Block

EndProc Get_Crit_Section_Status


BeginDoc
;******************************************************************************
;
;   Call_When_Not_Critical
;
;   DESCRIPTION:
;	This service will call a VxD when the critical section is released.
;	Note that it will not execute the call-back until the current VM's
;	execution priority is less than the "Critical_Section_Boost" even
;	the current VM is NOT in a critical section.  This is done because
;	most VxD's that use this service will want to wait until the critical
;	section is free and no hardware interrupts are being simulated.
;
;	Normally it is more convienient to use the "Call_Priority_VM_Event"
;	service than to call this service directly.
;
;   ENTRY:
;	ESI = Address of call-back procedure
;	EDX = Reference data to pass to call-back procedure
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	EBX = Current VM handle
;	EDX = Reference data
;	EBP -> Client register structure
;
;==============================================================================
EndDoc

BeginProc Call_When_Not_Critical, High_Freq, Service

	push	eax
	cmp	[GC_Owner], 0
	jne	SHORT CWNC_Schedule
	mov	eax, [Cur_VM_Handle]
	cmp	[eax.CB_Priority], Critical_Section_Boost
	jae	SHORT CWNC_Schedule

	pushad					;    N: Call procedure now
	mov	ebx, eax			; EBX = VM handle
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame
	call	esi				; call the procedure
	popad
	pop	eax
	ret

CWNC_Schedule:
	inc	[Waiting_For_Crit_Free]
	push	esi
	mov	esi, [Crit_Free_Call_List]
	push	ebx
	push	ecx
	pushfd
	cli
	List_Alloc_And_Attach ebx, ecx
	popfd
	pop	ecx
	pop	ebx
	mov	[eax.AE_Ref_Data], edx
	pop	esi
	mov	[eax.AE_Proc_Addr], esi
	pop	eax
	ret

EndProc Call_When_Not_Critical



BeginDoc
;******************************************************************************
;
;   Create_Semaphore
;
;   DESCRIPTION:
;	This procedure allocates memory for and initializes a new semaphore.
;
;   ENTRY:
;	ECX = Initial token count
;
;   EXIT:
;	If function was successful then
;	    Carry flag is clear
;	    EAX = Semaphore handle
;	else
;	    Carry flag is set
;	    EAX is destroyed
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Create_Semaphore, Service

	push	ecx
	push	edx
	VMMcall _HeapAllocate, <<SIZE Semaphore>, HeapZeroInit>
	pop	edx
	pop	ecx
	test	eax, eax
	jz	SHORT CS_Error
	mov	[eax.Sem_Token_Count], ecx	; Save initial token count
;
;   All other fields are already zero
;
	clc
	ret

CS_Error:
	Debug_Out "ERROR: Unable to allocate memory for semaphore"
	stc
	ret

EndProc Create_Semaphore

BeginDoc
;******************************************************************************
;
;   Destroy_Semaphore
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
EndDoc

BeginProc Destroy_Semaphore, Service

	push	eax
	push	ecx
	push	edx
	VMMcall _HeapFree, <eax, 0>
	pop	edx
	pop	ecx
	pop	eax
	ret

EndProc Destroy_Semaphore



BeginDoc
;******************************************************************************
;
;   Wait_Semaphore
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Semaphore handle
;	ECX = Flags
;	      Block_Svc_Ints - Service interrupts in the VM if the VM blocks
;		    on the semaphore.
;	      Block_Svc_If_Ints_Locked - Service interrupts in the VM if the
;		    VM blocks on the semaphore AND the VMStat_V86IntsLocked
;		    flag is set.
;	      Block_Enable_Ints - Service interrupt events in the VM even if
;		    the VM does not currently have interrupts enabled (force
;		    interrupts to be enabled).	This flag is only relevant if
;		    either Block_Svc_Ints or Block_Svc_If_Ints_Locked is set.
;	      Block_Poll - Blocked VM will not be switched away from unless
;		    another VM has higher priority
;
;   EXIT:
;	Semaphore token has been claimed
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc


;
;   This procedure has a 2nd entry point that Begin_Critical_Section calls
;   if it needs to block on the critical section semaphore.
;

BeginProc Wait_Semaphore, High_Freq, Service

IFDEF DEBUG
	push	ecx
	and	ecx, NOT (Block_Svc_Ints OR Block_Svc_If_Ints_Locked OR Block_Enable_Ints OR Block_Poll)
	pop	ecx
	jz	SHORT WS_Flags_OK
	Debug_Out "ERROR:  Invalid flags #ECX passed to Wait_Semaphore"
WS_Flags_OK:
ENDIF

	cli
	cmp	[eax.Sem_Unblock_Count], 0
	jg	SHORT WS_Use_Unblock_Count
	dec	[eax.Sem_Token_Count]		; Q: Any tokens available?
	js	SHORT WS_Must_Wait		;    N: Yield
	sti
	ret					;    Y: Done

WS_Use_Unblock_Count:
	dec	[eax.Sem_Unblock_Count]
	sti
	ret
;
;   WARNING:  This is a 2nd entry point to this procedure called from
;   the Begin_Critical_Section service.
;
WS_Must_Wait LABEL NEAR
	Assert_Ints_Disabled

	pushad

	mov	ebx, [Cur_VM_Handle]		; EBX = Handle of this VM
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client reg struc

	mov	dx, [ebx.CB_VMM_Flags]
	push	edx
	and	edx, NOT (SF_Block_Svc_Ints OR SF_Block_Poll)

	TestReg ecx, Block_Poll
	jz	SHORT WS_Poll_State_OK
	or	edx, SF_Block_Poll
WS_Poll_State_OK:

	TestReg ecx, <Block_Svc_Ints+Block_Svc_If_Ints_Locked>
	jz	SHORT WS_Block_Til_Signal
	TestReg ecx, Block_Enable_Ints
	jnz	SHORT WS_Int_State_OK
	TestMem [ebp.Client_Flags], IF_Mask
	jz	SHORT WS_Block_Til_Signal
WS_Int_State_OK:
	TestReg ecx, Block_Svc_If_Ints_Locked	; Q: Only if ints locked?
	jz	SHORT WS_Let_VM_Run		;    N: Run VM
	TestMem [ebx.CB_VM_Status], VMStat_V86IntsLocked
	jz	SHORT WS_Block_Til_Signal	;    Y: Block if ints not locked

WS_Let_VM_Run:
	or	edx, SF_Block_Svc_Ints
IFDEF DEBUG
	Push_Client_State
ENDIF
	push	[ebp.Client_EFlags]
	VMMcall Begin_Nest_Exec

WS_Block_Til_Signal:
	mov	[ebx.CB_VMM_Flags], dx
	sti

	inc	[eax.Sem_Token_Count]

WS_Block_Loop:
	cli

	mov	ecx, [eax.Sem_Unblock_Count]
	jecxz	SHORT WS_Not_Signaled
	dec	ecx
	mov	[eax.Sem_Unblock_Count], ecx
	jmp	WS_Signaled
WS_Not_Signaled:

;
;   It is possible that while we are waiting in a nested execution loop
;   that we will block for the critical section within a block for the
;   critical section.  In this case, the "outer" wait needs to detect that
;   it already owns the critical section and return without decrementing
;   the token count.
;
	cmp	eax, [Crit_Block_Sem]		; Q: Critical section block?
	jne	SHORT WS_Check_Events		;    N: Skip this check
	cmp	ebx, [GC_Owner] 		;    Y: Q: Nested Begin_Crit?
	je	WS_Signaled			;	   Y: Don't dec token
WS_Check_Events:				;	   N: Block again
	dec	[eax.Sem_Token_Count]		; "Block" again
	jge	DEBFAR WS_Signaled		; If count >= 0 then we got it!
	TestReg edx, SF_Block_Svc_Ints
	jz	SHORT WS_Block_Right_Now
	cmp	[Scheduled_AE_Counts], 0	; Q: Anything to do?
	je	SHORT WS_Block_Right_Now	;    N: Block it
	inc	[eax.Sem_Token_Count]		;    Y: Put token count back

	sti					; Interrupts on
	VMMcall Enable_VM_Ints
	VMMcall Resume_Exec			; Do stuff
	jmp	WS_Block_Loop			; Try to get semaphore again


WS_Block_Right_Now:
	TestReg edx, SF_Block_Poll		; Q: Are we polling?
	jnz	SHORT WS_Poll			;    Y: Yield but don't block

	mov	ecx, [Ready_Queue.PQ_Head]
WS_Check_Ready_VMs:
	jecxz	SHORT WS_Check_Time_Slicer
	cmp	[ecx.CB_Priority], 1
	ja	SHORT WS_Block
	cmp	[ecx.CB_AE_Count], 0
	jne	SHORT WS_Block
	mov	ecx, [ecx.CB_Next]
	jmp	WS_Check_Ready_VMs

WS_Check_Time_Slicer:
	call	Time_Slice_Check_Block		; Q: TS want to run some VM?
	jnc	SHORT WS_Poll			;    N: Poll anyway!

WS_Block:
	mov	[ebx.CB_Semaphore], eax 	; Set semaphore VM is blocked on
	SetFlag [ebx.CB_VM_Status], VMStat_Blocked
	push	eax
	lea	eax, [eax.Sem_Wait_Queue]	; EAX -> Semaphore's queue

WS_Run_Next_VM:
	call	Insert_VM_In_Queue		; Put VM on sem/ready queue
	call	Run_Next_Ready_VM		; Run the next ready one
						; TRASHES ALL REGISTERS!!!!
						; AND ENABLES INTS!!!
	Assert_Cur_VM_Handle ebx
	ClrFlag [ebx.CB_VM_Status], VMStat_Awakening
	pop	eax
	mov	dx, [ebx.CB_VMM_Flags]		; Restore private VMM flags
	jmp	WS_Block_Loop


WS_Poll:
	inc	[eax.Sem_Token_Count]		; Not really gonna block!
	push	eax
	mov	eax, OFFSET32 Ready_Queue	; This VM can still run!
	jmp	WS_Run_Next_VM			; Poll until something happens


WS_Signaled:
	TestReg edx, SF_Block_Svc_Ints
	jz	DEBFAR WS_Have_Token

	sti
	VMMcall End_Nest_Exec

	mov	ebp, [ebx.CB_Client_Pointer]	; Restore client pointer.  Use
						; for restoring client flags

;------------------------------------------------------------------------------
;
;   Increadible paranoia code for debugging.  It checks the entire
;   client state to make sure that nothing has changed
;
IFDEF DEBUG
	pop	edi
	mov	esi, [ebp.Client_EFlags]
	mov	[ebp.Client_EFlags], edi
	and	esi, NOT (IF_Mask OR IOPL_Mask OR RF_Mask OR NT_Mask)
	and	edi, NOT (IF_Mask OR IOPL_Mask OR RF_Mask OR NT_Mask)
	cmp	esi, edi
	je	SHORT WS_VM_Flags_OK
	Debug_Out "Flags have changed in waitsem after resumeexec!"
WS_VM_Flags_OK:
	push	edi
	lea	edi, [esp+4]
	push	eax
	push	ecx
	push	esi

	mov	ecx, SIZE Client_Reg_Struc / 4
	mov	esi, ebp			; ESI -> Client registers
	cld
	push	edi

WS_Cmp_Loop:
	cmpsw
	je	SHORT WS_Match
	Debug_Out "Client register state DIFFERENT after resume exec!"
WS_Match:
	add	esi, 2
	add	edi, 2

	lea	eax, [ebp.Client_Error]
	cmp	esi, eax
	je	SHORT WS_Dont_Compare_This_One
	lea	eax, [ebp.Pushad_ESP]
	cmp	esi, eax
	je	SHORT WS_Dont_Compare_This_One
	lea	eax, [ebp.Client_Alt_Eflags]
	cmp	esi, eax
	jne	SHORT WS_Look_Some_More
WS_Dont_Compare_This_One:
	add	esi, 4
	add	edi, 4
	dec	ecx

WS_Look_Some_More:
	loopd	WS_Cmp_Loop

	pop	edi
	pop	esi
	pop	ecx
	pop	eax
	pop	edi

	Pop_Client_State
ELSE
;
;   In non-debug mode just restore the client flags.  This should only
;   change the client's interrupt flag.  Note that this will never ENABLE
;   interrupts and so we don't need to call a service to change the int flag
;
	pop	[ebp.Client_EFlags]
ENDIF



WS_Have_Token:
	Assert_Cur_VM_Handle ebx
	pop	edx
	and	edx, SF_Block_Svc_Ints
	mov	cx, [ebx.CB_VMM_Flags]
	and	ecx, NOT SF_Block_Svc_Ints
	or	ecx, edx
	mov	[ebx.CB_VMM_Flags], cx
	ClrFlag [ebx.CB_VM_Status], VMStat_Awakening

	sti
	popad
	ret

EndProc Wait_Semaphore


BeginDoc
;******************************************************************************
;
;   Signal_Semaphore
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Semaphore handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================
EndDoc

BeginProc Signal_Semaphore, High_Freq, Async_Service

	cli
	inc	[eax.Sem_Token_Count]
	jle	SHORT SS_Wake_Up_VM
	sti
	ret

;
;   WARNING:  This is a 2nd entry point that is called by End_Critical_Section
;
SS_Wake_Up_VM:
	Assert_Ints_Disabled
	pushad

	inc	[eax.Sem_Unblock_Count]

	lea	eax, [eax.Sem_Wait_Queue]

	xor	edx, edx
	mov	ebx, [eax.PQ_Head]		; EBX = Handle of waiting VM
	mov	[ebx.CB_Queue], edx
	mov	ecx, [ebx.CB_Next]
	mov	[eax.PQ_Head], ecx

	mov	[ebx.CB_Semaphore], edx 	; Not blocked anymore
	ClrFlag [ebx.CB_VM_Status], VMStat_Blocked
	SetFlag [ebx.CB_VM_Status], VMStat_Awakening

	cmp	[VMM_Reenter_Count], edx
	jne	SHORT SS_Schedule

	mov	eax, OFFSET32 Ready_Queue	; EAX = Queue to put VM into
	call	Insert_VM_In_Queue		; Put VM in ready queue

	call	TS_Sched_Wake_Up_Event

	call	Yield
	jmp	SHORT SS_Exit

SS_Schedule:
	call	Sched_Wake_Up_Event

SS_Exit:
	sti
	popad
	ret


EndProc Signal_Semaphore


;******************************************************************************
;			L O C A L   P R O C E D U R E S
;******************************************************************************

;******************************************************************************
;
;   Signal_Events_Pending
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Handle of blocked VM that has events pending
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Signal_Events_Pending

	Assert_VM_Handle ebx
	Assert_Ints_Disabled

	push	eax

	mov	eax, [ebx.CB_Semaphore]
	cmp	[eax.Sem_Unblock_Count], 0
	jg	SHORT SEP_Unblock_It
	TestMem [ebx.CB_VMM_Flags], SF_Block_Svc_Ints
	jz	SHORT SEP_Exit

SEP_Unblock_It:
	mov	[ebx.CB_Semaphore], 0
	inc	[eax.Sem_Token_Count]
	lea	eax, [eax.Sem_Wait_Queue]
	call	Remove_VM_From_Queue
	ClrFlag [ebx.CB_VM_Status], VMStat_Blocked
	SetFlag [ebx.CB_VM_Status], VMStat_Awakening

;
;   This code is jumped to from Sched_Wake_Up_Event
;   At this point, EAX is pushed on the stack
;
Sched_Event_Internal LABEL NEAR
	mov	eax, OFFSET32 Wake_Up_Queue
	call	Insert_VM_In_Queue

	cmp	[Wake_Up_Event_Sched], True
	je	SHORT SEP_Exit

	mov	[Wake_Up_Event_Sched], True

	push	esi
	mov	esi, OFFSET32 Wake_Up_Event
	VMMcall Schedule_Global_Event
	pop	esi

SEP_Exit:
	pop	eax
	ret

EndProc Signal_Events_Pending


;******************************************************************************
;
;   Sched_Wake_Up_Event
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Handle of VM that is waking up
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Sched_Wake_Up_Event

	Assert_Ints_Disabled

	push	eax
	jmp	Sched_Event_Internal


EndProc Sched_Wake_Up_Event


;******************************************************************************
;
;   Wake_Up_Event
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

BeginProc Wake_Up_Event

	cli
	mov	[Wake_Up_Event_Sched], False

	xor	ecx, ecx
	mov	eax, OFFSET32 Wake_Up_Queue
	cmp	[eax.PQ_Head], ecx
	jz	SHORT WUE_None_On_Queue

WUE_Loop:
	mov	ebx, [eax.PQ_Head]
	mov	[ebx.CB_Queue], ecx
	mov	edx, [ebx.CB_Next]
	mov	[eax.PQ_Head], edx		; Remove the highest pri VM

	mov	eax, OFFSET32 Ready_Queue
	call	Insert_VM_In_Queue
	mov	eax, OFFSET32 Wake_Up_Queue
	xor	ecx, ecx			; ECX = 0 again
	cmp	[eax.PQ_Head], ecx
	jnz	SHORT WUE_Loop

	call	TS_Sched_Wake_Up_Event

	CallRet Yield				; Will enable ints

WUE_None_On_Queue:
	sti
	ret

EndProc Wake_Up_Event


;******************************************************************************
;
;   Run_Next_Ready_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	EBX = Current VM handle
;	Interrupts are ENABLED
;
;   USES:
;	All registers except for EBX (EBX always Cur_VM_Handle)
;
;==============================================================================

BeginProc Run_Next_Ready_VM

RNRV_Try_Again:
	xor	ecx, ecx
	cli
	cmp	[Wake_Up_Queue.PQ_Head], ecx
	jne	SHORT RNRV_Wake_Em_Up
	mov	eax, OFFSET32 Ready_Queue
	cmp	[eax.PQ_Head], ecx
	je	SHORT RNRV_No_Ready_VMs
RNRV_Found_VM:
	mov	ebx, [eax.PQ_Head]		; EBX = Handle of waiting VM
	mov	[ebx.CB_Queue], ecx
	push	[ebx.CB_Next]			; and remove it from queue
	pop	[eax.PQ_Head]

RNRV_Run_This_VM:
	sti
	cmp	ebx, [Cur_VM_Handle]
	je	DEBFAR RNRV_Exit
	CallRet SHORT Directed_Yield



RNRV_Wake_Em_Up:
	mov	eax, OFFSET32 Wake_Up_Queue
	mov	ebx, [eax.PQ_Head]
	mov	[ebx.CB_Queue], ecx
	mov	edx, [ebx.CB_Next]
	mov	[eax.PQ_Head], edx		; Remove the highest pri VM

	mov	eax, OFFSET32 Ready_Queue
	call	Insert_VM_In_Queue
	jmp	RNRV_Try_Again


RNRV_No_Ready_VMs:
	xor	edx, edx
	mov	ebx, [Sys_VM_Handle]
RNRV_Loop:
	TestMem [ebx.CB_VM_Status], VMStat_Suspended
	jnz	SHORT RNRV_Next_VM

IFDEF DEBUG
	TestMem [ebx.CB_VM_Status], VMStat_Blocked
	jnz	SHORT RNRV_State_OK
	Debug_Out "In Run_Next_Ready_VM block loop and found non-suspended VM that is not blocked #EBX"
RNRV_State_OK:
ENDIF

	TestMem [ebx.CB_VMM_Flags], SF_Block_Svc_Ints
	jz	SHORT RNRV_Next_VM
	jecxz	SHORT RNRV_This_Is_Highest
	cmp	edx, [ebx.CB_Priority]
	jae	SHORT RNRV_Next_VM
RNRV_This_Is_Highest:
	mov	ecx, ebx
	mov	edx, [ecx.CB_Priority]
RNRV_Next_VM:
	VMMcall Get_Next_VM_Handle
	cmp	ebx, [Sys_VM_Handle]
	jne	RNRV_Loop
	jecxz	SHORT RNRV_Wait_For_Int

	mov	ebx, ecx
	xor	eax, eax
	xchg	eax, [ebx.CB_Semaphore]
	inc	[eax.Sem_Token_Count]
	lea	eax, [eax.Sem_Wait_Queue]
	call	Remove_VM_From_Queue
	ClrFlag [ebx.CB_VM_Status], VMStat_Blocked
	SetFlag [ebx.CB_VM_Status], VMStat_Awakening
	jmp	RNRV_Run_This_VM

;
;   Wait for an interrupt!
;
RNRV_Wait_For_Int:
	sti
	hlt					; Wait for an interrupt!
	jmp	RNRV_Try_Again

RNRV_Exit:
	ret

EndProc Run_Next_Ready_VM


;******************************************************************************
;
;   Directed_Yield
;
;   DESCRIPTION:
;
;   WARNING:
;	Code in FATAL_ERROR_HANDLER (in the file FatalErr.Asm) makes
;	assumptions about the stack frame pushed
;
;   ENTRY:
;	EBX = VM to switch to
;
;   EXIT:
;	EBX = Current VM handle
;
;   USES:
;
;==============================================================================

BeginProc Directed_Yield

IFDEF DEBUG
	inc	[DY_Enter_Count]
	cmp	[DY_Enter_Count], 1
	je	SHORT DY_Count_OK
	Debug_Out "SCHEDULER WARNING/ERROR:  Directed_Yield re-entered."
DY_Count_OK:
ENDIF

	Assert_VM_Handle ebx

	;;;; Queue_Out "Directed yield to VM #EBX from VM #EAX", [Cur_VM_Handle], ebx

;
;   Push EXACTLY 2 WORDS on this stack and NO MORE.  You must change
;   the Fatal_Error_
;
	push	fs
	push	gs
	xor	eax, eax
	mov	fs, ax
	mov	gs, ax
	cli

	VxDCall VTD_Update_System_Clock

	call	Time_Slice_Task_Switch		; USES EAX, ECX, EDX, and ESI!

;
;   Copy the VM's local I/O Permission Map to the physical IOPM.
;   WARNING:  This call trashes all regs except EBX and EBP.
;
	call	Task_Switch_IOPM

;
;   Install the VM at linear address 0.
;
	mov	eax, [ebx.CB_PT_Phys_ptr]	; Get the new VM's PT ptr
	or	al, P_AVAIL			; Mark page present & available
	mov	edi, [VMM_PD_Base]		; and load it into PDE0
	mov	DWORD PTR [edi], eax
	mov	eax,cr3 			; Flush the TLB
	mov	cr3,eax

;
;   Copy the new VM's Async Event count to the Local_AE_Count for local
;   aysync events into this VM
;
	mov	ax, [ebx.CB_AE_Count]
	mov	[Local_AE_Count], ax

	mov	eax, ebx			; Set new Cur_VM_Handle and
	xchg	eax, [Cur_VM_Handle]		; get old in EAX

	mov	ecx, [ebx.CB_TSS_ESP0]		; Get new TSS stack pointer
	xchg	ecx, [TSSstart.TSS386_ESP0]	; Set new and get old ESP0
	mov	[eax.CB_TSS_ESP0], ecx		; Save old VM's ESP0

	mov	[eax.CB_Stack_Pointer], esp	; Remember the stack for this VM
	mov	esp, [ebx.CB_Stack_Pointer]	; Set up the new VM's stack
;
;   Change IDT for new VM
;
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec  ;Q: PM mode?
	jnz	short DY_PM_IDT
	lidt	[V86_IDT]			    ;	N: set V86 IDT
	jmp	short DY_IDT_set

DY_PM_IDT:
	lidt	[ebx.CB_PM_IDT] 		    ;	Y: set PM IDT

DY_IDT_set:
;
;   Change LTD selector for new VM
;
	lldt	[ebx.CB_LDTSel] 		; Load the new VM's LDT selector
;
;   Call all devices that are interested in task switches.
;
	mov	esi, [Task_Switch_Call_List]	; ESI = List handle
	mov	ecx, [esi.LS_Head]		; ECX -> First list node
DY_Call_Loop:
	mov	ebx, [Cur_VM_Handle]		; EBX = Cur_VM_Handle
	jecxz	SHORT DY_Exit			; If end of list exit
	push	[ecx.LN_Next]			; Push ptr to next list node
	push	eax				; Push old Cur_VM_Handle
	mov	edi, [ecx.TSC_Proc_Addr]	; EDI -> Procedure to call
	call	edi				; Call VxD
	pop	eax				; Restore old Cur_VM_Handle
	pop	ecx				; Get pointer to next node
	jmp	DY_Call_Loop			; Loop

DY_Exit:
	sti
;
;   Call instance manager to do fast instance data swap.
;
	call	Task_Switch_Fast_Instance
	pop	gs
	pop	fs

IFDEF DEBUG
	dec	[DY_Enter_Count]
ENDIF
	ret

EndProc Directed_Yield


;******************************************************************************
;
;   Yield
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Yield, High_Freq, PUBLIC

	Assert_Ints_Disabled

	cmp	[Ready_Queue.PQ_Head], 0
	je	SHORT Y_Quick_Exit

	pushad

	mov	ebx, [Ready_Queue.PQ_Head]	; EBX = Handle of highest
	mov	edi, [ebx.CB_Priority]		; EDI = Highest pri ready
	mov	ebx, [Cur_VM_Handle]		; ESI = Currently running VM
	cmp	[ebx.CB_Priority], edi		; Q: Is cur VM => next one?
	jae	SHORT Y_Exit			;    N: No need to yield

	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame
	TestMem [ebp.Client_Flags], IF_Mask	; Q: Client interrupts enabled?
	jnz	SHORT Y_Run_Next_VM		;    Y: Yield now

	.ERRNZ Reserved_High_Boost-40000000h
	bts	[ebx.CB_Priority], 30
	jc	SHORT Y_Run_Next_VM
	mov	esi, OFFSET32 Yield_Wait_For_STI
	VMMcall Call_When_VM_Ints_Enabled
	cmp	[ebx.CB_Priority], edi		; Q: Is cur VM => next one?
	jae	SHORT Y_Exit			;    N: No need to yield

Y_Run_Next_VM:
	mov	eax, OFFSET32 Ready_Queue	; EAX -> Ready queue
	call	Insert_VM_In_Queue		; Put in ready queue
	call	Run_Next_Ready_VM		; and run the next one

Y_Exit:
	popad
Y_Quick_Exit:
	sti
	cmp	[Waiting_For_Crit_Free], 0	; Q: Any events pending
	jne	SHORT Y_Test_Crit_Free		;    Y: Try to service them
	ret

;
;   Service any critical section events if the current VM's priority is
;   less than the critical section boost.
;
Y_Test_Crit_Free:
	cmp	[GC_Owner], 0
	je	SHORT Y_Test_Pri
	ret

Y_Test_Pri:
	pushad
	mov	ebx, [Cur_VM_Handle]
	cmp	[ebx.CB_Priority], Critical_Section_Boost
	jae	DEBFAR Y_Cant_Do_It_Now
	mov	esi, [Crit_Free_Call_List]	; ESI -> Crit call-back nodes
	cli
	List_Remove_1st_And_Dealloc edx, edi	; EAX -> Crit free node
IFDEF DEBUG
	jnz	SHORT Y_Crit_Event_OK
	Debug_Out "ERROR:  Inconsistant state in critical seciton call-back handler"
	Fatal_Error
Y_Crit_Event_OK:
ENDIF
	dec	[Waiting_For_Crit_Free]
	mov	edx, [eax.AE_Ref_Data]		; Get the reference data
	mov	edi, [eax.AE_Proc_Addr]
	sti					; DON'T TOUCH LIST NODE!!!

	Assert_Cur_VM_Handle ebx
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame

IFDEF DEBUG
	call	edi				; Call the procedure
	jmp	Y_Exit
ELSE
	push	OFFSET32 Y_Exit
	jmp	edi
ENDIF


Y_Cant_Do_It_Now:
	popad
	ret

EndProc Yield



;******************************************************************************
;
;   Yield_Wait_For_STI
;
;   DESCRIPTION:
;	This procedure will be called when the current VM enables interrupts.
;	It is "schedueled" by the Yield procedure when a VM switch is about
;	to happen but the VM has interrupts disabled.
;
;   ENTRY:
;	EBX = Cur_VM_Handle
;
;   EXIT:
;	Critical section released
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Yield_Wait_For_STI, High_Freq

	cli
	btr	[ebx.CB_Priority], 30
	jmp	Yield

EndProc Yield_Wait_For_STI



;******************************************************************************
;
;   Init_Pri_Queue
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX -> Priority queue
;
;   EXIT:
;	Queue is initialized to empty
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Init_Pri_Queue

	mov	[eax.PQ_Head], 0
	ret

EndProc Init_Pri_Queue




;******************************************************************************
;
;   Insert_VM_In_Queue
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Priority queue
;	EBX = VM handle
;
;   EXIT:
;
;   USES:
;	ECX
;
;==============================================================================

BeginProc Insert_VM_In_Queue, High_Freq

IFDEF DEBUG
	pushad
	Assert_VM_Handle ebx
	cmp	[ebx.CB_Queue], 0
	je	SHORT IVIQ_Not_Attached
	Debug_Out "ERROR: VM #EBX already attached to queue at attempt to attach to #EAX"
IVIQ_Not_Attached:
    ;;;    Queue_Out "Insert VM #EBX in queue #EAX"
    ;;;    mov	   ecx, [Crit_Block_Sem]
    ;;;    cmp	   eax, ecx
    ;;;    jb	   SHORT IVIQ_Not_Crit_Block
    ;;;    add	   ecx, SIZE Semaphore
    ;;;    cmp	   eax, ecx
    ;;;    ja	   SHORT IVIQ_Not_Crit_Block
    ;;;    cmp	   [GC_Owner], 0
    ;;;    jne	   SHORT IVIQ_Not_Crit_Block
    ;;;    Debug_Out "About to block VM #EBX on critical section wait sem when crit not owned!"
;;;IVIQ_Not_Crit_Block:
	popad
ENDIF
	mov	[ebx.CB_Queue], eax
	push	ecx
	push	esi
	push	edi
	mov	esi, [ebx.CB_Priority]		; ESI = VM's priority
	lea	edi, [eax.PQ_Head][-CB_Next]
IVIQ_Search_Loop:
	mov	ecx, [edi.CB_Next]
	jecxz	IVIQ_Found_Position
	cmp	esi, [ecx.CB_Priority]
	ja	SHORT IVIQ_Found_Position
	mov	edi, ecx
	jmp	IVIQ_Search_Loop

IVIQ_Found_Position:
	mov	[edi.CB_Next], ebx
	mov	[ebx.CB_Next], ecx
	pop	edi
	pop	esi
	pop	ecx
	ret

EndProc Insert_VM_In_Queue


;******************************************************************************
;
;   Remove_VM_From_Queue
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Queue to remove VM from
;	EBX = VM to remove
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Remove_VM_From_Queue, High_Freq

IFDEF DEBUG
	Assert_VM_Handle ebx
	cmp	eax, [ebx.CB_Queue]
	je	SHORT RVFQ_Attached
	Debug_Out "ERROR: Attempted to remove VM #EBX from queue #EAX while not attached"
RVFQ_Attached:
	cmp	[eax.PQ_Head], 0
	ja	SHORT RVFQ_Count_OK
	Debug_Out "ERROR: Queue is empty at call to Remove_VM_From_Queue"
RVFQ_Count_OK:
ENDIF


	mov	[ebx.CB_Queue], 0		; Not in a queue anymore
	push	ecx
	push	edi
	lea	edi, [eax.PQ_Head][-CB_Next]
RVQ_Search_Loop:
	mov	ecx, [edi.CB_Next]
	cmp	ecx, ebx
	je	SHORT RVQ_Found_Position
	mov	edi, ecx
	jmp	RVQ_Search_Loop

RVQ_Found_Position:
	mov	ecx, [ecx.CB_Next]
	mov	[edi.CB_Next], ecx
	pop	edi
	pop	ecx
	ret

EndProc Remove_VM_From_Queue






BeginDoc
;******************************************************************************
;
;   Nuke_VM
;
;   DESCRIPTION:
;	This service is used to close a VM that has not yet terminated
;	normally.  It is usually called by the shell VxD to close VM's
;	that the user has selected to terminate using the Window Close
;	option on the VM's system menu.
;
;	Needless to say, this service should be used very cautiously.
;
;   ENTRY:
;	EBX = Handle of VM to destroy
;
;   EXIT:
;	If entry EBX = Current VM handle then
;	    This service will never return (same as Crash_Cur_VM)
;	else
;	    If EBX = System VM handle then
;		This service will never return (fatal error--crash to DOS)
;	    else
;		VM has been nuked
;
;   USES:
;	ECX, EDX, Flags
;
;==============================================================================
EndDoc

BeginProc Nuke_VM, Service

	pushad

	Assert_VM_Handle ebx
	cmp	ebx, [Cur_VM_Handle]
	je	SHORT NV_Crash_Cur_VM

	cmp	ebx, [Sys_VM_Handle]
	je	CV_Fatal_Error

	cmp	ebx, [GC_Owner]
	jne	SHORT NV_Crit_Status_OK
	Debug_Out "WARNING!  Nuking critical section owner!  VERY BAD IDEA!"
	mov	[GC_Owner], 0
	mov	[GC_Claim_Count], 0

	mov	eax, [V86_Crit_State_Ptr]
	mov	BYTE PTR [eax], 0

	mov	eax, [Crit_Block_Sem]
	VMMcall Signal_Semaphore

NV_Crit_Status_OK:
	mov	ecx, VNE_Nuked
	mov	edx, ebx
	call	VMM_VM_Not_Executeable
	popad
	ret

NV_Crash_Cur_VM:
	Debug_Out "WARNING:  Attempt to nuke current VM! -- Crashing VM"
	VMMjmp	Crash_Cur_VM

EndProc Nuke_VM


BeginDoc
;******************************************************************************
;
;   Crash_Cur_VM
;
;   DESCRIPTION:
;	This service will crash the current VM.  It is to be called when a
;	catastrophic error has occured in the VM, such as executing an
;	illegal instruction or attempting to program a piece of hardware
;	in a way incompatible with the device virtualization.
;
;	If the system VM is the current VM, WIN386 will exit with a fatal
;	error without explicitly crashing the other VMs.
;
;   ENTRY:
;	None
;
;   EXIT:
;	This service does not return
;
;==============================================================================
EndDoc

BeginProc Crash_Cur_VM, Async_Service

	mov	edx, [Cur_VM_Handle]
	ClrFlag [edx.CB_VM_Status], VMStat_Closing
	Debug_Out "WARNING:  About to crash VM #EDX."


;
;   2nd entry point jumped to by Close_VM_Event.
;   EDX = Current VM handle (VM to make not executeable)
;	  VMStat_Closing bit set in VM status
;
Close_End_Exec_Entry_Point LABEL NEAR

	mov	ebx, [Sys_VM_Handle]
	cmp	edx, ebx
	je	DEBFAR CV_Fatal_Error

;
;   We will force the current fault to look like it was from virtual mode
;   so that the synchronous services we are about to call will not complain.
;   This is not really a problem since we will NEVER iret from the current
;   interrupt.
;
	mov	[VMM_Reenter_Count], 0		; Look like not re-entered
	cmp	[GC_Owner], edx 		; Q: Does this VM own crit?
	jne	SHORT CV_Shut_It_Down		;    N: Good

	Debug_Out "WOW!  Crashing VM owns critical section -- VERY DANGEROUS!"
	mov	[GC_Owner], 0
	mov	[GC_Claim_Count], 0

	mov	eax, [V86_Crit_State_Ptr]
	mov	BYTE PTR [eax], 0

	mov	eax, [Crit_Block_Sem]
	VMMcall Signal_Semaphore

CV_Shut_It_Down:
	or	[edx.CB_VM_Status], VMStat_Not_Executeable

	mov	eax, Time_Critical_Boost	; Boost this much
	xor	ecx, ecx			; No options
	mov	esi, OFFSET32 Crash_Event	; This will really crash it
	VMMcall Call_Priority_VM_Event		; Bye!

	mov	ebx, edx			; This VM crashing
	VMMcall Suspend_VM			; Suspended until
	Debug_Out "FATAL ERROR:  Crashed VM executed past directed yield!"
	Fatal_Error

;
;   Attempt to crash system VM is fatal error
;
CV_Fatal_Error:
	Debug_Out "FATAL ERROR:  Attempt to crash System VM"
	Fatal_Error

EndProc Crash_Cur_VM


;******************************************************************************
;
;   Crash_Event
;
;   DESCRIPTION:
;
;   ENTRY:
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Crash_Event

IFDEF DEBUG
	Assert_VM_Handle edx
	cmp	ebx, [Sys_VM_Handle]
	je	SHORT CE_Handle_OK
	Debug_Out "ERROR:  Crash_Event called with EBX <> Sys_VM_Handle"
	Fatal_Error
CE_Handle_OK:
ENDIF

	mov	ecx, VNE_Crashed		; Assume ugly crash
	TestMem [edx.CB_VM_Status], VMStat_Closing
	jz	SHORT CE_Shut_It_Down
	mov	ecx, VNE_Closed
CE_Shut_It_Down:
	CallRet VMM_VM_Not_Executeable

EndProc Crash_Event


BeginDoc
;******************************************************************************
;
;   Close_VM (Version 3.10 and above only)
;
;   DESCRIPTION:
;	This service should be used by most devices in favor of either
;	Nuke_VM or Crash_Cur_VM.  It attempts to close the VM in a "nice"
;	way, allowing all VxDs a chance to clean up before the VM is
;	terminated.
;
;	If the CVF_Continue_Exec flag is set then the VM will be allowed
;	to continue execution from it's current CS:IP.  If this flag is not
;	set then the app will not continue with the current thread of
;	execution, but the scheduler will attempt to switch to the VM
;
;   ENTRY:
;	EAX = Number of Ms to wait before failing close (must Nuke VM)
;	EBX = Handle of VM to close
;	ECX = Flags
;	      CVF_Continue_Exec - If this flag is set then the VM will be
;		    allowed to continue execution.  In other words, if the
;		    current VM is being closed, this call will return and
;		    the caller should return so that the VM can continue
;		    running in an attempt to close the VM at a "clean" time.
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Close_VM, Async_Service

IFDEF DEBUG
	Assert_VM_Handle ebx
	test	ecx, NOT CVF_Continue_Exec
	jz	SHORT CV_Flags_OK
	Debug_Out "Invalid flags #ECX passed to Close_VM"
CV_Flags_OK:
ENDIF


	bts	[ebx.CB_VM_Status], VMStat_Closing_Bit
	jc	SHORT CV_Must_Nuke

	cmp	ebx, [Sys_VM_Handle]
	je	SHORT CV_Must_Nuke

	pushad

	mov	edi, eax
	mov	eax, High_Pri_Device_Boost
	mov	ecx, PEF_Time_Out OR PEF_Wait_For_STI OR PEF_Wait_Not_Crit
	mov	esi, OFFSET32 Close_VM_Event
	VMMcall Call_Priority_VM_Event

	TestMem [esp.Pushad_ECX], CVF_Continue_Exec
	jnz	SHORT CV_Exit
	cmp	ebx, [Cur_VM_Handle]
	jne	SHORT CV_Exit

	VMMcall Begin_Reentrant_Execution
	VMMcall Begin_Nest_Exec

CV_Wait_For_Crash_Ola:
	VMMcall Resume_Exec
	jmp	SHORT CV_Wait_For_Crash_Ola

CV_Exit:
	popad
	ret

CV_Must_Nuke:
	Debug_Out "Close_VM called twice for VM #EBX -- Jumping to Nuke_VM"
	VMMcall Nuke_VM

EndProc Close_VM


;******************************************************************************
;
;   Close_VM_Event
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Handle of VM to close (MAY NOT BE CUR VM HANDLE IF TIMED-OUT!)
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Close_VM_Event

	VMMcall Test_Cur_VM_Handle
	jne	SHORT CVE_Cant_Get_To_VM

	Assert_Client_Ptr ebp

	xor	ecx,ecx
	VMMCall GetSetDetailedVMError		; Get Error
	or	eax, GSDVME_OkNukeMask

	xor	edx, edx
	TestMem [ebp.Client_EFlags], IF_Mask
	jz	SHORT CVE_Not_Good
	cmp	[GC_Owner], 0
	je	SHORT CVE_Call_Sys_Ctrl
CVE_Not_Good:
	Debug_Out "Close VM did not work correctly -- In crit section at event"
	mov	edx, CVNF_Crit_Close		; set the crit-close flag
	and	eax, NOT GSDVME_OkNukeMask

CVE_Call_Sys_Ctrl:
	inc	ecx
	VMMcall GetSetDetailedVMError

	push	edx
	mov	eax, Close_VM_Notify
	VMMcall System_Control
	pop	ecx
	jecxz	SHORT CVE_Closed_Properly

	VMMjmp	Crash_Cur_VM

CVE_Closed_Properly:
	mov	edx, [Cur_VM_Handle]
	jmp	Close_End_Exec_Entry_Point

CVE_Cant_Get_To_VM:
	Debug_Out "Close VM event for VM #EBX timed-out -- Nuking VM"
	VMMjmp	Nuke_VM

EndProc Close_VM_Event



BeginDoc
;******************************************************************************
;
;   Get_Next_VM_Handle
;
;   DESCRIPTION:
;	The VMM maintains a list of all valid VM handles.  This service
;	provides a means of scanning the list easily.  Normally code that
;	uses this service looks something like this:
;
;		VMMcall Get_Cur_VM_Handle
;	    Scan_Loop:
;		...
;		(Do something to VM state)
;		...
;		VMMcall Get_Next_VM_Handle
;		VMMcall Test_Cur_VM_Handle
;		jne	Scan_Loop
;
;	This allows the state of every VM to be modified but there are
;	other uses for this service also.  There is no guaranteed ordering
;	of the list other than the fact that each VM will appear in the list
;	only once.  Also note that the list is circular so you will need to
;	test for the end case (Next VM = First VM).
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	EBX = Next VM handle in VM list
;
;   USES:
;	EBX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_Next_VM_Handle, High_Freq, Async_Service

	Assert_VM_Handle ebx

	mov	ebx, [ebx.CB_VM_List_Link]
	test	ebx, ebx
	jz	SHORT GNVH_Head
	ret

GNVH_Head:
	mov	ebx, [VM_List_Head]
	ret

EndProc Get_Next_VM_Handle


BeginDoc
;******************************************************************************
;
;   Call_When_Task_Switched
;
;   DESCRIPTION:
;	This service provides a way to be informed each time a different VM
;	is to be executed.  The specified procedure will be called EVERY TIME
;	a task-switch occurs. Since this is a frequent operation in most
;	environments, this service should be used sparingly and the call-back
;	procedure should be optimized for speed.
;
;	VxDs must sometimes save the state of a hardware device every time
;	a task-switch occurs and restore the hardware state for the VM that
;	is about to be run.  However, VM events can often be used in place
;	of using this service.
;
;   ENTRY:
;	ESI = Pointer to procedure to call at task switch time
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	EAX = Handle of VM switching away from (old Cur_VM_Handle)
;	EBX = Current VM (just switched to)
;
;==============================================================================
EndDoc


BeginProc Call_When_Task_Switched, Service

	pushad
	push	esi
	mov	esi, [Task_Switch_Call_List]
	VMMcall List_Allocate
	pop	[eax.TSC_Proc_Addr]
	VMMcall List_Attach
	popad
	ret

EndProc Call_When_Task_Switched



VMM_CODE_ENDS

	END
