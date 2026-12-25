PAGE 58,132
;******************************************************************************
TITLE NESTEXEC.ASM - Nested VM Execution
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	NESTEXEC.ASM - Nested VM Execution
;
;   Version:	2.00
;
;   Date:	12-May-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   12-May-1988 RAL Original
;   22-Jun-1988 RAL Paranoia tests
;   28-Jun-1988 RAL More paranoia and changed Nest_VM_Exec_Struc
;   26-Jul-1988 RAL Fixed a debug test
;   28-Jul-1988 RAL Added Exec_VM_Int
;   04-Oct-1988 RAL Fixed IOPL 0 bug and added End_Async_Nest_VM_Exec
;   02-Nov-1988 RAL Removed dead code
;   07-Nov-1988 RAL Fast out for resume without a simulated int
;   08-Nov-1988 RAL Fixed above feature
;   11-Nov-1988 RAL Removed anoying debug_outs
;   28-Nov-1988 RAL Better documentation for Get_VM_Client_Ptr
;   06-Dec-1988 RAL Removed dead code
;   04-Jan-1989 RAL Total redesign (Version 2.0)
;   11-Jan-1989 RAL Documentation
;   17-Feb-1989 RAL Added fixed PM stack services
;   18-Apr-1989 RAL Fixed mode change bug (load EBP) and documentation
;   24-Apr-1989 RAL Created magic cookie service
;   05-May-1989 RAL Updated documentation for Simulate_Far_Call examples
;   05-Jun-1989 RAL Begin/End PM Exec are services
;   17-Jul-1989 RAL Unlock locked PM stack when VM suspended
;   17-Jul-1989 RAL Fixed HORRIBLE interrupt flag bug in Restore_Client_State
;   17-Aug-1989 RAL Quick out if break point handlers not hooked
;   18-Sep-1989 RAL Always switch to locked PM stack at Begin_Nest_Exec
;   19-Sep-1989 RAL Paranoid debug code at End_Nest_Exec to make sure the
;		    stack and CS:IP are correct
;   20-Sep-1989 RAL Use ring 3 alias selectors for Exec_VxD_Int
;   22-Dec-1989 RAL Optimized mode switch code
;   01-Jan-1990 RAL Finishing touches on Begin_PM_Exec
;   21-Aug-1991 RAL Fixed bug for 32-bit app IDT initialization
;
;==============================================================================

	.386p


	.XLIST
	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc
	INCLUDE ListMacs.Inc
	INCLUDE OptTest.Inc
	.LIST

	PUBLIC	PM_CB_Size


;******************************************************************************
;		  E X T E R N A L   D E C L A R A T I O N S
;******************************************************************************


VMM_CODE_SEG
	EXTRN	Return_To_VM:NEAR
	EXTRN	VMInt_Begin_PM_Exec:NEAR
	EXTRN	VMInt_End_PM_Exec:NEAR
	EXTRN	Nuke_LDT:NEAR
	EXTRN	V86_Invalid_Opcode:NEAR
	EXTRN	PM_GP_Fault_Handler:NEAR
	EXTRN	Int_31h_Begin_PM_App:NEAR
	EXTRN	Int_31h_End_PM_App:NEAR
	EXTRN	Map_Lin_End_PM_Exec:NEAR
VMM_CODE_ENDS

VMM_DATA_SEG
	EXTRN	TSSstart:DWORD
	EXTRN	V86_Fault_Table:DWORD
	EXTRN	PM_Fault_Table:DWORD
	EXTRN	Ring3DSSel:WORD
VMM_DATA_ENDS



Nest_Exec_Stack_Node STRUC
NE_SN_Flags	dw	?
NE_SN_CS	dw	?
NE_SN_EIP	dd	?
NE_SN_Resume_ESP    dd	?
IFDEF DEBUG
NE_SN_VM_SS_SP	dd	?
ENDIF
Nest_Exec_Stack_Node ENDS


NESF_Was_VxD_Exec	EQU	00000001b
NESF_Was_VxD_Exec_Bit	EQU	0
NESF_From_PM		EQU	00000010b
NESF_From_PM_Bit	EQU	1


VMM_DATA_SEG

NVE_V86_Break_Point dd	    ?
NVE_PM_Break_Point  dd	    ?
PM_CB_Size	    dd	    SIZE VMM_PM_App_CB

EXTRN	V86_IDT:FWORD

VMM_DATA_ENDS


VMM_ICODE_SEG

;******************************************************************************
;
;   Nest_Exec_Init
;
;   DESCRIPTION:
;	This procedure allocates a V86 and a PM Return VM Break Point that is
;	used for all nested VM executions.
;
;   ENTRY:
;	(No parameters)
;
;   EXIT:
;	NVE_Break_Point is initialized
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Nest_Exec_Init, PUBLIC

	pushad

	mov	esi, OFFSET32 NVE_V86_BP_Handler
	VMMcall Allocate_V86_Call_Back
	mov	[NVE_V86_Break_Point], eax
	mov	esi, OFFSET32 NVE_PM_BP_Handler
	VMMcall Allocate_PM_Call_Back
	mov	[NVE_PM_Break_Point], eax

;
;   Create the nest exec stack for this VM
;
	mov	ebx, [Sys_VM_Handle]
	call	Nest_Exec_Create_VM		; Q: Could we allocate the stack
	jc	SHORT NEI_Error 		;    N: Die!
	call	Nest_Exec_Resume_VM		;    Y: Q: Could we lock stack?
	jc	SHORT NEI_Error 		;	   N: Die!

	popad
	ret					; Carry clear already

NEI_Error:
	Debug_Out "FATAL ERROR:  Next_Exec_Init could not create stack for system VM."
	VMMjmp	Fatal_Memory_Error

EndProc Nest_Exec_Init

VMM_ICODE_ENDS


VMM_CODE_SEG


;******************************************************************************
;
;   Nest_Exec_Create_VM
;
;   DESCRIPTION:
;	Called when a VM is created.  This procedure creates a new list
;	that is used for the nested execution stack.
;
;   ENTRY:
;	EBX = Handle of new VM
;
;   EXIT:
;	If carry clear the success else VM could not be created (out of memory)
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Nest_Exec_Create_VM, PUBLIC

	Assert_VM_Handle ebx

	pushad

	xor	eax, eax			; Flags = 0 (default options)
	mov	ecx, SIZE Nest_Exec_Stack_Node	; Node size
	VMMcall List_Create			; Create the list
	jc	SHORT NECV_Error		; If failed, return error
	mov	[ebx.CB_Nest_Exec_Stack], esi	; Else save

;
;   Allocate locked stack for protcted mode.  The page will be locked with
;   the VM is resumed.
;
	VMMcall _PageAllocate, <1,PG_VM,ebx,0,0,0,0,PageZeroInit>
	test	eax, eax
	jz	SHORT NECV_No_Memory
	mov	[ebx.CB_PM_Stack_Handle], eax


;
;   Allocate a GDT selector that has the BIG bit set for 32-bit calls.	This
;   is necessary for all VMs since a VxD can call VxDInt on any VM.  The
;   16-bit bit selector will be allocated only if Begin_PM_Exec is called
;   with the 16-bit option.
;
	VMMcall _BuildDescriptorDWORDs, <edx, 0FFFh, RW_Data_Type, <D_DEF32 OR D_GRAN_BYTE> ,0>
	VMMcall _Allocate_GDT_Selector, <edx, eax, 0>
	test	eax, eax
	jz	SHORT NECV_Cant_Alloc_Sel
	mov	[ebx.CB_PM_32bit_Stk_Sel], ax

;
;   It all worked OK.
;
	clc
	popad
	ret

;
;   Can't create this VM.
;
NECV_Cant_Alloc_Sel:
	VMMcall _PageFree, <[ebx.CB_PM_Stack_Handle], 0>

NECV_No_Memory:
	mov	esi, [ebx.CB_Nest_Exec_Stack]	; Get list handle
	VMMcall List_Destroy			; And trash it

NECV_Error:
	stc
	popad
	ret

EndProc Nest_Exec_Create_VM


;******************************************************************************
;
;   Nest_Exec_Destroy_VM
;
;   DESCRIPTION:
;	This procedure deallocates all memory allocated by Nest_Exec_Create_VM.
;
;   ENTRY:
;	EBX = Handle of VM being destroyed
;
;   EXIT:
;	Nest exec stack deallocated
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Nest_Exec_Destroy_VM, PUBLIC

	Assert_VM_Handle ebx

	pushad

	mov	esi, [ebx.CB_Nest_Exec_Stack]	; ESI -> List to nuke
	VMMcall List_Destroy			; Free all memory

	VMMcall _PageFree, <[ebx.CB_PM_Stack_Handle], 0>

	movzx	eax, [ebx.CB_PM_32bit_Stk_Sel]
	VMMcall _Free_GDT_Selector <eax, 0>

NE_DV_Exit:
	popad
	ret

EndProc Nest_Exec_Destroy_VM


;******************************************************************************
;
;   Nest_Exec_Suspend_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Handle of VM being suspended
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Nest_Exec_Suspend_VM

	Assert_VM_Handle ebx

	pushad
	VMMcall _PageUnlock, <[ebx.CB_PM_Stack_Handle], 1, 0, 0>
IFDEF DEBUG
	test	eax, eax
	jnz	SHORT NESV_Worked
	Debug_Out "_PageUnlock failed at Nest_Exec_Suspend_VM"
NESV_Worked:
ENDIF
;
; Ignore error return in retail since we can't fail this call anyway
;
	popad
	ret

EndProc Nest_Exec_Suspend_VM


;******************************************************************************
;
;   Nest_Exec_Resume_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Handle of VM to resume
;
;   EXIT:
;	If carry set then
;	    ERROR: Could not resume VM
;	else
;	    VM can be resumed
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Nest_Exec_Resume_VM

	Assert_VM_Handle ebx

	pushad
	VMMcall _PageLock, <[ebx.CB_PM_Stack_Handle], 1, 0, 0>
	test	eax, eax
	jz	SHORT NERV_Cant_Resume
	popad
	clc
	ret

NERV_Cant_Resume:
	Debug_Out "Next_Exec_Resume_VM could not lock PM locked stack -- Resume failed"
	popad
	stc
	ret

EndProc Nest_Exec_Resume_VM


;******************************************************************************
;			     S E R V I C E S
;******************************************************************************


BeginDoc
;******************************************************************************
;
;   Begin_Nest_V86_Exec
;
;   DESCRIPTION:
;	This service will set the the current VM in Virtual 8086 mode and
;	prepare the VM for nested execution.  This service should only be
;	used by devices that want to convert protected mode calls into
;	V86 calls.  For example, the DOSMGR device uses this call to map
;	Int 21h DOS calls issued from protected mode programs into Virtual
;	8086 mode DOS calls.
;
;	This call, like Begin_Nest_Exec, saves the current execution mode
;	of the virtual machine (either V86 or PM) and End_Nest_Exec will
;	restore the mode.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Client_CS:IP contains a break point (used by nested exec services)
;	VM is in Virtual 8086 mode.  Exec_Int and Resume_Exec services may
;	be called.
;
;   USES:
;	Client_CS, Client_IP, Flags
;
;==============================================================================
EndDoc

BeginProc Begin_Nest_V86_Exec, High_Freq, Service

	pushad

	mov	ebx, [Cur_VM_Handle]		; VM to begin nested exec on
	mov	ecx, [NVE_V86_Break_Point]	; Use this break point
	mov	edx, [ebx.CB_VM_Status] 	; EDX = Status flags
	TestReg edx, VMStat_PM_Exec		; Q: Already in V86 mode?
	jz	SHORT BNE_Mode_Set		;    Y: Just do nested exec
						;    N: Must switch modes
IFDEF DEBUG
	VMMcall Set_V86_Exec_Mode		; Force into V86 mode
	jmp	SHORT BNE_Mode_Set		; Do the rest in common code
ELSE
	push	OFFSET32 BNE_Mode_Set		; "Return" here
	VMMjmp	Set_V86_Exec_Mode		; Change to V86 mode
ENDIF

EndProc Begin_Nest_V86_Exec


BeginDoc
;******************************************************************************
;
;   Begin_Nest_Exec
;
;   DESCRIPTION:
;	This service is used by devices that need to call software in
;	a virtual machine.  For example:
;
;	    VMMcall Begin_Nest_Exec		; Start nested execution
;	    mov     [ebp.Client_AH], 30h	; 30h = Get MS-DOS Version #
;	    mov     eax, 21h			; Execute an Int 21h in the
;	    VMMcall Exec_Int			; current VM to call DOS
;	    VMMcall End_Nest_Exec		; End of nested exec calls
;
;	will make the DOS Get Version call.  The version will be in the
;	Client_AH and Client_AL registers.
;
;	This service only works for the current VM.  The VM registers
;	changed by the call WILL BE CHANGED IN THE VM.	If you want to
;	save and restore a VM's registers you should use the "Save_Client_
;	State" and "Resore_Client_State" services or the "Push_Client_State"
;	and "Pop_Client_State" macros.
;
;	You may execute any number of interrupts between a Begin/End_Nest_Exec
;	pair.  For example the following is valid:
;
;	    VMMcall Begin_Nest_Exec
;	    ...
;	    VMMcall Exec_Int
;	    ...
;	    VMMcall Exec_Int
;	    ...
;	    VMMcall Simulate_Far_Call
;	    VMMcall Resume_Exec
;	    ...
;	    VMMcall Exec_Int
;	    VMMcall End_Nest_Exec
;
;	This service will force the VM into protected mode execution if there
;	is a protected mode application running in the current VM.  If there
;	is no protected mode app then the VM will remain in V86 mode.  When
;	End_Nest_Exec is called the VM will be returned to whatever mode
;	it was in when Begin_Nest_Exec was called.  For more information on
;	what is entailed in a mode switch refer to the documentation for
;	"Set_PM_Exec_Mode" and "Set_V86_Exec_Mode".
;
;	If the execution mode changes from V86 to PM then this service will
;	automatically switch the VM to the locked PM stack (and End_Nest_Exec
;	will switch it back).  This allows most devices to change execution
;	modes without worrying about demand paging issues.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Client_CS:IP contains a break point (used by nested exec services)
;	If a protected mode application is running then
;	    VM execution mode is protected mode
;	else
;	    VM execution mode is Virtual 8086 mode
;	Exec_Int and Resume_Exec services may be called.
;
;   USES:
;	Client_CS, Client_IP, Flags
;
;==============================================================================
EndDoc

BeginProc Begin_Nest_Exec, High_Freq, Service

	pushad

	mov	ebx, [Cur_VM_Handle]		; VM to begin nested exec on
	mov	ecx, [NVE_V86_Break_Point]	; Assume no PM app is running
	mov	edx, [ebx.CB_VM_Status] 	; EDX = Status flags
	TestReg edx, VMStat_PM_App		; Q: Any PM software?
	jz	SHORT BNE_Mode_Set		;    N: Leave in V86
						;    Y: Nest to prot mode
;
;   Second entry point!  This is called by Exec_VxD_Int.  This forces the VM
;   into protected mode execution even if it dosen't have a PM APP running.
;   At this point the state is:
;	Pushad on stack followed by return address
;	EBX = Cur_VM_Handle
;	EDX = VM Status Flags BEFORE any mode change
;
BNE_Force_PM_Exec:
	mov	ecx, [NVE_PM_Break_Point]	; Use THIS break point!
	TestReg edx, VMStat_PM_Exec		; Q: Already in PM exec
	jnz	SHORT BNE_Lock_Stack		;    Y: Good!
	VMMcall Set_PM_Exec_Mode		;    N: Force PM exec mode
BNE_Lock_Stack:
	VMMcall Begin_Use_Locked_PM_Stack	;	and use the locked stack

;
;   Third entry point used by Begin_Nest_V86_Exec.  At this point,
;	Pushad on stack followed by return address
;	EBX = Cur_VM_Handle
;	EDX = VM Status Flags BEFORE any mode change
;	ECX = Break point (either NVE_V86_Break_Point or NVE_PM_Break_Point)
;
BNE_Mode_Set:
	push	edx
	mov	esi, [ebx.CB_Nest_Exec_Stack]	; ESI -> List used as stack
	pushfd
	cli
	List_Alloc_And_Attach edx, edi
	popfd
	pop	edx

	shr	edx, VMStat_PM_Exec_Bit 	; PM_Exec status at bit 0
	.ERRNZ NESF_From_PM - 010b
	.ERRNZ NESF_Was_VxD_Exec - 001b
	and	edx, 1				; Ignore all the others
	btr	[ebx.CB_VM_Status], VMStat_VxD_Exec_Bit
	rcl	edx, 1
	mov	[eax.NE_SN_Flags], dx		; Save so can restore state

	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame
	movzx	esi, cx 			; ESI = EIP of break point
	xchg	esi, [ebp.Client_EIP]		; Set BP EIP/Get real EIP
	mov	[eax.NE_SN_EIP], esi		; Save in stack node
	shr	ecx, 16 			; CX = CS of break point
	xchg	cx, [ebp.Client_CS]		; Set BP CS/Get real CS
	mov	[eax.NE_SN_CS], cx		; Save real CS in stack node

IFDEF DEBUG
	mov	cx, [ebp.Client_SS]
	shl	ecx, 16
	mov	cx, [ebp.Client_SP]
	mov	[eax.NE_SN_VM_SS_SP], ecx
ENDIF

	popad
	ret

EndProc Begin_Nest_Exec



BeginDoc
;******************************************************************************
;
;   Exec_Int
;
;   DESCRIPTION:
;	YOU MUST CALL BEGIN_NEST_EXEC OR BEGIN_NEST_V86_EXEC BEFORE CALLING
;	THIS SERVICE.  IT MAY BE CALLED ANY NUMBER OF TIMES BETWEEN A BEGIN/
;	END NEST EXEC PAIR.
;
;	This service simulates an interrupt and then resumes VM execution.
;	It has exactly the same effect as calling:
;	    mov     eax, (Int #)
;	    VMMcall Simulate_Int
;	    VMMcall Resume_Exec
;	Since most nested execution calls simulate interrupts, this service
;	is provided for convienence.  See Resume_Exec for more details on
;	how this service is used.
;
;   ENTRY:
;	EAX = # of interrupt to execute
;
;   EXIT:
;	Interrupt has been executed
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginDoc
;******************************************************************************
;
;   Resume_Exec
;
;   DESCRIPTION:
;	YOU MUST CALL BEGIN_NEST_EXEC OR BEGIN_NEST_V86_EXEC BEFORE CALLING
;	THIS SERVICE.  IT MAY BE CALLED ANY NUMBER OF TIMES BETWEEN A BEGIN/
;	END NEST EXEC PAIR.
;
;	This service immediately executes the current virtual machine.	When
;	the virtual machine returns to the same point it was at when Begin_
;	Nest_Exec was called, this service will return.  For example:
;
;		Push_Client_State
;		VMMcall Begin_Nest_Exec
;		mov	cx, [Target_CS]
;		mov	edx, [Target_EIP]
;		VMMcall Simulate_Far_Call
;		VMMcall Resume_Exec
;		(Examine results returnd in Client reigsters)
;		VMMcall End_Nest_Exec
;		Pop_Client_State
;
;	will return when the called procedure returns.	The following
;	code will process any outstanding events and immediately return:
;
;		VMMcall Begin_Nest_Exec
;		VMMcall Resume_Exec
;		VMMcall End_Nest_Exec
;
;	Since the Resume_Exec resumes execution at the same point that Begin_
;	Nest_Exec was called it will return immediately.
;
;	This service is also useful for devices that must wait for an external
;	event (such as a hardware interrupt) to occur before returning to the
;	virtual machine.  Since Resume_Exec allows outstanding events to be
;	processed, simulated harware interrupts can be sent to the virtual
;	machine while waiting:
;
;		(Push_Client_State is not needed)
;		VMMcall Begin_Nest_Exec
;	    My_Wait_Loop:
;		test	[My_Status], Done
;		je	Exit_My_Wait_Loop
;		VMMcall Resume_Exec
;		VMMcall Release_Time_Slice
;		jmp	My_Wait_Loop
;	    Exit_My_Wait_Loop:
;		VMMcall End_Nest_Exec
;		(Pop_Client_State is not needed)
;
;	Note that you do not need to save and restore the client registers
;	in this loop since simulated hardware interrupts and events will
;	not modify the client registers.  You should only use the Push/
;	Pop_Client_State macros when your VxD code explicitly calls code
;	in a virtual machine or directly modifies any client register.
;
;	This service and Exec_Int may be called multiple times in between
;	calls to Begin/End nest exec.  For example the following code is
;	valid:
;
;		Push_Client_State
;		VMMcall Begin_Nest_Exec
;		mov	eax, (Int #)
;		VMMcall Exec_Int
;		mov	cx, [Target_CS]
;		mov	edx, [Target_EIP]
;		VMMcall Simulate_Far_Call
;		VMMcall Resume_Exec
;		VMMcall End_Nest_Exec
;		Pop_Client_State
;
;	Since events are processed when Resume_Exec (or Exec_Int) is called,
;	a task switch may occur.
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

BeginProc Exec_Int, High_Freq, Service

	VMMcall Simulate_Int

BeginProc Resume_Exec, Service

	pushad					; Save every register
	push	fs				; Including the segment regs
	push	gs
	mov	ebx, [Cur_VM_Handle]		; EBX = Current VM handle
	mov	esi, [ebx.CB_Nest_Exec_Stack]	; ESI -> Nest exec list struc
	mov	eax, [esi.LS_Head]		; DIRECTLY MUNGE IN LIST!
	mov	[eax.NE_SN_Resume_ESP], esp	; Remember the current stack
	jmp	Return_To_VM			; Execute the VM right now

EndProc Resume_Exec

EndProc Exec_Int



;******************************************************************************
;
;   NVE_BP_Handler
;
;   DESCRIPTION:
;	This VM Break Point handler is called when the NVE_Break_Point is
;	executed.  This signals the END of a Resume_VM_Exec.
;
;   ENTRY:
;	EBX = Cur_VM_Handle
;
;   EXIT:
;	Global event is scheduled.
;
;   USES:
;	EDX, ESI, Flags
;
;   NOTES:
;	This procedure may need to schedule an event because it must return
;	to the caller (part of the VMM spec).  Although trashing the stack
;	at this point will not effect the break point dispatch code, it
;	could easily break any installable device that has hooked the
;	back end of the GP fault interrupt.  It IS acceptable to NOT
;	return to the global event dispatch code since all events are
;	processed AFTER all interrupt code has executed.  However there
;	are certian conditions that must be tested before the event handler
;	can trash the stack (see notes in NVE_Event_Handler).
;
;	If the first hook is the VMM handler then we'll just junk the stack
;	right now.
;
;==============================================================================


BeginProc NVE_V86_BP_Handler, High_Freq

	cmp	[V86_Fault_Table][6*4h], OFFSET32 V86_Invalid_Opcode
	je	SHORT NVE_Toss_Stack_Now
	mov	esi, OFFSET32 NVE_V86_Event_Handler ; Procedure to call

NVE_Schedule_Event:
	mov	dx, [ebp.Client_CS]
	shl	edx, 10h
	mov	dx, [ebp.Client_IP]
	VMMjmp	Schedule_VM_Event		    ; Schedule the event

EndProc NVE_V86_BP_Handler


BeginProc NVE_PM_BP_Handler, High_Freq

	cmp	[PM_Fault_Table][0Dh*4h], OFFSET32 PM_GP_Fault_Handler
	je	SHORT NVE_Toss_Stack_Now
	mov	esi, OFFSET32 NVE_PM_Event_Handler ; Procedure to call
	jmp	NVE_Schedule_Event

EndProc NVE_PM_BP_Handler



;******************************************************************************
;
;   NVE_Event_Handler
;   NVE_Toss_Stack_Now (jumped to from BP handlers above)
;
;   DESCRIPTION:
;	This procedure is called when the NVE_Break_Point is executed.	That
;	is, this procedure will be called after a nested execution has
;	completed.
;
;	We have to make sure that the nest exec break point is still in the
;	client's CS:IP because another global event handler might have done
;	something (such as simulate an interrupt) before this one was executed.
;	If the break point is still on the stack then we can throw away the
;	nested client frame.
;
;	If NVE_Toss_Stack_Now is jumped to, the stack is trashed immediately
;	after the break point is executed.
;
;   ENTRY:
;	EDX = CS:IP of nest exec breakpoint
;
;   EXIT:
;	Either returns to caller of Resume_Exec or simply returns
;
;   USES:
;	Every register and flags
;
;==============================================================================


BeginProc NVE_PM_Event_Handler

	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec  ; Q: Still in PM exec mode?
	jnz	SHORT NVE_Test_Valid_CSIP	    ;	 Y: Check client CS:IP
	ret					    ;	 N: Just return

EndProc NVE_PM_Event_Handler


BeginProc NVE_V86_Event_Handler, High_Freq

	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec  ; Q: Still in V86 mode?
	jnz	SHORT NVE_EH_Exit		    ;	 N: Just return
						    ;	 Y: Make sure CS:IP OK
NVE_Test_Valid_CSIP:
	cmp	dx, [ebp.Client_IP]		; Q: IP correct?
	jne	SHORT NVE_EH_Exit		;    N: Just return
	shr	edx, 10h			;    Y: Get CS into DX
	cmp	dx, [ebp.Client_CS]		;	Q: CS correct
	jne	SHORT NVE_EH_Exit		;	   N: Just return
						;	   Y: Toss stack!
;
;   It is OK to do strange things with the stack
;
NVE_Toss_Stack_Now:
	mov	esi, [ebx.CB_Nest_Exec_Stack]
	mov	eax, [esi.LS_Head]		; DIRECTLY MUNGE IN LIST!
	mov	esp, [eax.NE_SN_Resume_ESP]
	pop	gs
	pop	fs
	popad

NVE_EH_Exit:
	ret

EndProc NVE_V86_Event_Handler


BeginDoc
;******************************************************************************
;
;   End_Nest_Exec
;
;   DESCRIPTION:
;	This must be called after a call to Begin_Nest_Exec.  A device
;	must never return to the VMM while still in nested execution.
;	If Begin_Nest_Exec changed the execution mode of the VM then this
;	service will restore it to the previous mode.  Note that this service
;	WILL NOT restore the client's registers (except CS:IP) to the values
;	they were when Begin_Nest_Exec was called.  If you need to preserve
;	the VM's registers you must use the Push/Pop_Client_State macros.
;
;   ENTRY:
;	None
;
;   EXIT:
;	VM execution mode restored to previous execution mode (before Begin_
;	Nest_Exec was called)
;	Client's original CS:IP restored
;
;   USES:
;	Client_CS, Client_IP, Flags
;
;==============================================================================
EndDoc

BeginProc End_Nest_Exec, High_Freq, Service

	pushad
	pushfd
	cli

	mov	ebx, [Cur_VM_Handle]		; VM to begin nested exec on
	mov	esi, [ebx.CB_Nest_Exec_Stack]	; ESI -> List used as stack
	List_Remove_1st_And_Dealloc ecx, edx
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame

;
;   Make sure caller has not left garbage on his client stack.	However,
;   if the stack segment has changed then don't warn since the user has
;   explicitly changed the stack.
;
IFDEF DEBUG
	pushad
	mov	cx, [ebp.Client_SS]
	cmp	cx, WORD PTR [eax.NE_SN_VM_SS_SP+2]
	jne	SHORT ENE_Stack_OK
	shl	ecx, 16
	mov	cx, [ebp.Client_SP]
	cmp	[eax.NE_SN_VM_SS_SP], ecx
	je	SHORT ENE_Stack_OK
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT ENE_Stack_Error
	cmp	cx, 1000h
	jne	SHORT ENE_Stack_Error
	shr	ecx, 16
	cmp	cx, [ebx.CB_PM_16bit_Stk_Sel]
	je	SHORT ENE_Stack_OK
	cmp	cx, [ebx.CB_PM_32bit_Stk_Sel]
	je	SHORT ENE_Stack_OK
ENE_Stack_Error:
	mov	esi, [ebx.CB_Nest_Exec_Stack]
	VMMcall List_Get_First
	jnz	SHORT ENE_Not_Fatal_Error
	Debug_Out "ERROR:  Client SS:SP at End_Nest_Exec does not match stack at Begin_Next_Exec"
	jmp	SHORT ENE_Stack_OK

ENE_Not_Fatal_Error:
	cmp	ebx, [Sys_VM_Handle]
	je	SHORT ENE_Stack_OK
	Queue_Out "WARNING:  Client SS:SP at End_Nest_Exec does not match stack at nested Begin_Nest_Exec"

ENE_Stack_OK:
	mov	cx, [ebp.Client_CS]
	shl	ecx, 16
	mov	cx, [ebp.Client_IP]
	cmp	ecx, [NVE_V86_Break_Point]
	je	SHORT ENE_Breakpoint_OK
	cmp	ecx, [NVE_PM_Break_Point]
	je	SHORT ENE_Breakpoint_OK
	Debug_Out "ERROR:  CS:IP at End_Nest_Exec is not proper break point"
ENE_Breakpoint_OK:
	popad
ENDIF

	mov	esi, [eax.NE_SN_EIP]
	mov	[ebp.Client_EIP], esi
	mov	si, [eax.NE_SN_CS]
	mov	[ebp.Client_CS], si

	mov	si, [eax.NE_SN_Flags]
	popfd
;
;   Can't touch list node from this point on.  Interrupts are back on.
;
        and     [ebx.CB_VM_Status], not VMStat_VxD_Exec
	test	si, NESF_Was_VxD_Exec
	jz	SHORT ENE_Set_Mode
	or	[ebx.CB_VM_Status], VMStat_VxD_Exec
ENE_Set_Mode:

	test	si, NESF_From_PM
	jz	SHORT ENE_Set_V86
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT ENE_Set_PM
	VMMcall End_Use_Locked_PM_Stack 	; PM -> PM used locked stack
	jmp	SHORT ENE_Mode_Set

ENE_Set_PM:
	VMMcall Set_PM_Exec_Mode		; Back to PM but we are NOT
	jmp	SHORT ENE_Mode_Set		; on the locked stack!

ENE_Set_V86:
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT ENE_Mode_Set
	VMMcall End_Use_Locked_PM_Stack
	VMMcall Set_V86_Exec_Mode

ENE_Mode_Set:
	popad
	ret

EndProc End_Nest_Exec



;******************************************************************************
;
;   Switch_Modes (MACRO)
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;	ESI, EDI, ECX, Flags
;
;==============================================================================

Switch_Modes MACRO

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	std
	lea	esi, [ebp.Client_Alt_GS]
	lea	edi, [esi+Alt_Cli_Reg_Size]
	mov	ecx, Alt_Cli_Reg_Size / 2
	rep movsd
	lea	esi, [ebp.Client_Alt_GS+Alt_Cli_Reg_Size]
	mov	ecx, Alt_Cli_Reg_Size / 4
	rep movsd
	cld

	ENDM




BeginDoc
;******************************************************************************
;
;   Set_V86_Exec_Mode
;
;   DESCRIPTION:
;	This service forces the current virtual machine into V86 mode.
;	Most devices will want to use Begin_Nest_V86_Exec instead of this
;	service.
;
;	Changing the execution mode of a VM will not change the VM's
;	EAX, EBX, ECX, EDX, ESI, EDI, and EBP registers or MOST flags.
;	The VM flag and IOPL flags will change.  DS, ES, FS, GS, SS, ESP,
;	CS, and EIP will be restored to the previous values for V86 mode.
;
;	If the current VM is already in V86 mode then this service has no
;	effect.
;
;   ENTRY:
;	None
;
;   EXIT:
;	VM is in V86 execution mode
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Set_V86_Exec_Mode, High_Freq, Service

	pushad
	mov	ebx, [Cur_VM_Handle]
	btr	[ebx.CB_VM_Status], VMStat_PM_Exec_Bit
IFDEF DEBUG
	jc	SHORT SV86E_Not_Silly
	Debug_Out "PERFORMANCE WARNING:  Call to Set_V86_Exec_Mode when already in V86 mode"
SV86E_Not_Silly:
ENDIF
	jnc	SHORT SV86E_No_Mode_Change

	mov	ebp, [ebx.CB_Client_Pointer]
	mov	eax, [ebp.Client_EFlags]

	lidt	[V86_IDT]		    ;switch IDT's

	Switch_Modes

	and	eax, NOT (IOPL_Mask OR NT_Mask OR RF_Mask)
	or	eax, VM_Mask

;
;   Test for pending int change events.  If none are pending then place
;   the V86 thread in IOPL 3, otherwise leave it in IOPL 0 to catch CLI/STIs.
;
	cmp	[ebx.CB_Int_Enable_Count], 0
	jne	SHORT SV86E_Set_Flags
	or	eax, IOPL_Mask
SV86E_Set_Flags:
	mov	[ebp.Client_EFlags], eax

	add	[TSSstart.TSS386_ESP0], 10h

SV86E_No_Mode_Change:
	popad
	ret

EndProc Set_V86_Exec_Mode


BeginDoc
;******************************************************************************
;
;   Set_PM_Exec_Mode
;
;   DESCRIPTION:
;	This service forces the current virtual machine into protected mode.
;	Most devices will want to use Begin_Nest_Exec instead of this service.
;
;	Changing the execution mode of a VM will not change the VM's
;	EAX, EBX, ECX, EDX, ESI, EDI, and EBP registers or MOST flags.
;	The VM flag and IOPL flags will change.  DS, ES, FS, GS, SS, ESP,
;	CS, and EIP will be restored to the previous values for V86 mode.
;
;	If the current VM is already in protected mode then this service has
;	no effect.
;
;   ENTRY:
;	None
;
;   EXIT:
;	VM is in PM execution mode
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Set_PM_Exec_Mode, High_Freq, Service

	pushad

	mov	ebx, [Cur_VM_Handle]			; EBX = Current VM
	bts	[ebx.CB_VM_Status], VMStat_PM_Exec_Bit	; Set PM mode bit
IFDEF DEBUG
	jnc	SHORT SPME_Not_Silly
	Debug_Out "PERFORMANCE WARNING:  Call to Set_PM_Exec_Mode when already in Prot Mode"
SPME_Not_Silly:
ENDIF
	jc	SHORT SPME_No_Mode_Change

;
;   Changed from V86 to PM exec mode.
;
	mov	ebp, [ebx.CB_Client_Pointer]
	mov	eax, [ebp.Client_EFlags]

	lidt	[ebx.CB_PM_IDT] 		;switch IDT's

	Switch_Modes
	and	eax, NOT (IOPL_Mask OR NT_Mask OR RF_Mask OR VM_Mask)
	mov	[ebp.Client_EFlags], eax

	sub	[TSSstart.TSS386_ESP0], 10h

SPME_No_Mode_Change:
	popad
	ret

EndProc Set_PM_Exec_Mode


;******************************************************************************
;
;   Begin_PM_Exec
;
;   DESCRIPTION:
;	This procedure is called by the the break-point call-back returned
;	by Int 2Fh, AX=1687h.  It is called when a program running in virtual
;	mode wants to switch to protected mode execution.  It will set the
;	VMStat_PM_App and VMStat_PM_Exec status flags in the current VM's
;	control block status field and set the current execution mode
;	to protected mode.  If the 32-bit option is selected it will also
;	set the VMStat_PM_Use32 flag.
;
;	All devices will be notified of a new protected mode program through
;	a system control call with parameters:
;
;	    EAX = Begin_PM_App
;	    EBX = Current VM Handle (VM entering protected mode)
;	    EDI -> New PM App Control Block
;
;	Any device may fail the Begin_PM_App control call by returning with
;	carry set.
;
;	Since more than one protected mode program may be loaded in a VM this
;	procedur maintains a count.  The first time it is called it sets the
;	VMStat_PM_App flag and sets the execution mode to proteced mode.
;	Subsequent calls to this will increment the counter (unless the
;	call fails) and set the execution mode to protected mode.
;
;   ENTRY:
;	Far return address on client stack
;	Client_AX = Flags
;		    Bit 0 = 1 if application is 32-bit, (0 if 16-bit)
;		    all other flags reserved and must be 0
;	Client_ES = Real mode segment to use for PM App Control Block
;
;   EXIT:
;	If client carry flag clear then
;	    Successful -- VM is in PM execution mode.
;	    VMStat_PM_App flag set in current VM's control block status flags
;	    Client DS, ES, FS, GS, SS, SP, CS, and IP set as described in
;	    DMPI documentation.
;	else
;	    ERROR:  Could not begin PM execution because out of memory or
;		    another PM application is different mode (16-bit requested
;		    while 32-bit running or 32-bit requested while 16-bit
;		    running)
;   USES:
;	Flags
;
;==============================================================================

BeginProc Begin_PM_Exec

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp

;
;   Get the client's return address and save it on our stack
;
	VMMcall Simulate_Pop			; Get client return IP
	push	eax
	VMMcall Simulate_Pop			; Get client return CS
	push	eax

;
;   Get the flags passed in by the client and try to set up the VMM for
;   entering protected mode execution.
;
	mov	eax, [ebp.Client_EAX]		; EAX = Flags passed by caller
	and	eax, 1				; Mask off other bits

	inc	[ebx.CB_PM_Exec_Count]		; Another PM program here
	cmp	[ebx.CB_PM_Exec_Count], 1	; Q: First one?
	ja	SHORT BPE_2nd_Exec		;    N: Make sure OK
						;    Y: Set up for PM stuff

	TestReg eax, 1				; Q: Is this a 32-bit program?
	jz	SHORT BPE_Build_16_Bit_SS	;    N: need new selector

	SetFlag [ebx.CB_VM_Status], VMStat_PM_Use32; Y: Set this bit too
	jmp	SHORT BPE_Set_Up_VMInt

;
;   Create a locked 16-bit stack selector
;
BPE_Build_16_Bit_SS:
	push	eax
	movzx	eax, [ebx.CB_PM_32bit_Stk_Sel]
	VMMcall _GetDescriptor, <eax, 0, 0>
	and	edx, NOT (D_DEF32 SHL 16)
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, 1, 0>
	mov	[ebx.CB_PM_16bit_Stk_Sel], ax
	test	eax, eax
	pop	eax
	jz	BPE_Cant_Init

;
;   Everything looks OK to go into PMode so far.  Now call VMInt to set
;   up the new PM IDT.	At this point the VMStat_PM_App bit should *NOT* be
;   set (so we won't try to simulate ints to the non-existant pmode app), but
;   the VMStat_PM_Use32 bit should be set appropriately.
;
BPE_Set_Up_VMInt:
	call	VMInt_Begin_PM_Exec		; Q: Can we set up int table?
	jc	BPE_Free_16bit_Stack_Sel	;    N: Out of memory
						;    Y: Good!  Do the rest!

	SetFlag [ebx.CB_VM_Status], VMStat_PM_App ;  Y: Set status flag
	jmp	SHORT BPE_Set_Up_Ctrl_Blk

;
;   This is the 2nd program for this VM in protected mode.
;
BPE_2nd_Exec:
	mov	ecx, [ebx.CB_VM_Status] 	; ECX = This VM's status flags
	and	ecx, VMStat_PM_Use32		; Mask off all but Use32 flag
	shr	ecx, VMStat_PM_Use32_Bit	; Shift down to bit 0
	xor	ecx, eax			; Q: Are these apps different?
	jnz	BPE_Cant_Init			;    Y: Error.	Use-16 & 32!
						;    N: It worked!

;
;   Point EDI to the PM control block data structure and zero the entire
;   data area.
;
BPE_Set_Up_Ctrl_Blk:
	movzx	edi, [ebp.Client_ES]
	shl	edi, 4
	add	edi, [ebx.CB_High_Linear]	; EDI -> PM App Control Block

	xor	eax, eax
	mov	ecx, [PM_CB_Size]		; ASSUMES A MULTIPLE OF 4!
	shr	ecx, 2
	push	edi
	cld
	rep stosd
	pop	edi

;
;   Save the old PM client registers in the new app's control block.  These
;   values will be restored when the app terminates.
;
	push	edi
	add	edi, VMM_PMCB_State_Save
	lea	esi, [ebp.Client_Alt_EIP]
	.ERRNZ PM_State_Save_Size MOD 4
	mov	ecx, PM_State_Save_Size/4
	cld
	rep movsd
	pop	edi

;
;   Put this PM control block in the VM's list
;
	mov	ecx, edi
	xchg	ecx, [ebx.CB_PM_App_Ctrl_Blk]	; Get old head, set new
	mov	[edi.PMCB_Parent], ecx		; Set parent ptr


;
;   Now put the VM into Protected Mode execution
;
	VMMcall Set_PM_Exec_Mode


;
;   Load EDI with the correct descriptor types to make (32 or 16 bit)
;
	.ERRNZ	D_GRAN_BYTE
	xor	edi, edi
	TestMem [ebx.CB_VM_Status], VMStat_PM_Use32
	jz	SHORT BPE_Set_Stack
	or	edi, D_DEF32

;
;   Set up the V86 mode stack pointer and build a descriptor for the protected
;   mode stack.
;
BPE_Set_Stack:
	movzx	eax, [ebp.Client_Alt_ES]
	xchg	[ebp.Client_Alt_SS], ax
	mov	ecx, VMM_V86_Stack + VMM_V86_Stack_Size
	xchg	[ebp.Client_Alt_SP], cx
	mov	[ebp.Client_ESP], ecx

	mov	esi, eax
	call	BPE_Create_Data_Seg
	jz	BPE_Cant_Alloc_SS
	mov	[ebp.Client_SS], ax

;
;   Build a selector for the DS.  If DS = SS then use the selector we just
;   created.
;
	movzx	edx, [ebp.Client_Alt_DS]
	cmp	esi, edx
	je	SHORT BPE_1_Data_Seg
	mov	eax, edx
	call	BPE_Create_Data_Seg
	jz	BPE_Cant_Alloc_DS
BPE_1_Data_Seg:
	mov	[ebp.Client_DS], ax

;
;   Build a code segment selector
;
	mov	eax, DWORD PTR ss:[esp]
	shl	eax, 4
	VMMcall _BuildDescriptorDWORDs, <eax, 0FFFFh, App_RX_Code, D_GRAN_BYTE, 0>
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, 1, 0>
	test	eax, eax
	jz	SHORT BPE_Cant_Alloc_CS
	mov	[ebp.Client_CS], ax

	mov	eax, DWORD PTR ss:[esp+4]
	mov	[ebp.Client_EIP], eax

	xor	eax, eax

	mov	[ebp.Client_FS], ax
	mov	[ebp.Client_GS], ax

	and	[ebp.Client_Flags], NOT CF_Mask


	mov	eax, Begin_PM_App
	mov	edi, [ebx.CB_PM_App_Ctrl_Blk]
	call	Int_31h_Begin_PM_App
	mov	edx, [ebp.Client_EAX]
	.ERRNZ BPA_32_Bit - 1
	and	edx, BPA_32_Bit
	VMMcall System_Control
	jc	SHORT BPE_VxD_Failed_It
	add	esp, 8				; Junk V86 ret addr on stack
	ret					; and return


;
;   Could not enter protected mode for some reason.  Pop the return address
;   off of our stack and return to the program in V86 mode with carry set.
;   We haven't gotten too deep into it yet so jut
;
BPE_Cant_Init:
	dec	[ebx.CB_PM_Exec_Count]		; One less PM program
	jnz	SHORT BPE_Return_Carry
	ClrFlag [ebx.CB_VM_Status], <(VMStat_PM_App OR VMStat_PM_Use32)>

BPE_Return_Carry:
	or	[ebp.Client_Flags], CF_Mask
	pop	ecx
	pop	edx
	VMMjmp	Simulate_Far_Jmp



;
;   UGLY ERROR CONDITIONS!  We have gotten pretty darn deep into the
;   init process and now we have to unwind.  Free all allocated selectors,
;   call End_PM_Exec to set everything back to normal, and return with
;   carry set.
;
BPE_VxD_Failed_It:
	movzx	eax, [ebp.Client_CS]
	VMMcall _Free_LDT_Selector, <ebx, eax, 0>

BPE_Cant_Alloc_CS:
	movzx	eax, [ebp.Client_DS]
	cmp	ax, [ebp.Client_SS]
	je	SHORT BPE_Cant_Alloc_DS
	VMMcall _Free_LDT_Selector, <ebx, eax, 0>

BPE_Cant_Alloc_DS:
	movzx	eax, [ebp.Client_SS]
	VMMcall _Free_LDT_Selector, <ebx, eax, 0>

BPE_Cant_Alloc_SS:
	call	End_PM_Exec

BPE_Free_16bit_Stack_Sel:
	xor	eax, eax
	xchg	ax, [ebx.CB_PM_16bit_Stk_Sel]
	test	eax, eax
	jz	BPE_Cant_Init
	VMMcall _Free_LDT_Selector, <ebx, eax, 0>
	jmp	BPE_Cant_Init

EndProc Begin_PM_Exec


;******************************************************************************
;
;   BPE_Create_Data_Seg
;
;   DESCRIPTION:
;	This procedure creates a data segment with a limit
;
;   ENTRY:
;	EAX = V86 SEGMENT of base linear address
;	EDI = Type bit for descriptor (0 = Use16, D_DEF32 = USE32)
;
;   EXIT:
;	If zero flag is clear (not zero) then
;	    EAX = Selector created
;	else
;	    ERROR:  Could not allocate selector
;	    EAX = 0
;
;   USES:
;	EAX, ECX, EDX
;
;==============================================================================

BeginProc BPE_Create_Data_Seg

	shl	eax, 4
	VMMcall _BuildDescriptorDWORDs, <eax, 0FFFFh, App_RW_Data, edi, 0>
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, 1, 0>
	test	eax, eax
	ret

EndProc BPE_Create_Data_Seg



;******************************************************************************
;
;   End_PM_Exec
;
;   DESCRIPTION:
;	This procedure is called when the End_PM_App system control call is
;	made by the DOSMGR.
;
;	This service must be called once for every call to Begin_PM_Exec.
;	If the internal count maintined by Begin/End_PM_Exec is decremented
;	to zero then the VMStat_PM_App flag in the control block is cleared
;	and and the VM will be placed in V86 execution mode.  Otherwise, if
;	the count remains greater than zero then the VM execution mode WILL
;	be changed to V86 mode but the VMStat_PM_App flag will remain set.
;
;   ENTRY:
;	VM in PM execution mode
;
;   EXIT:
;	VM in V86 execution mode
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc End_PM_Exec

	Assert_Cur_VM_Handle ebx

	pushad

	mov	edi, [ebx.CB_PM_App_Ctrl_Blk]
	call	Int_31h_End_PM_App

	mov	ecx, [edi.PMCB_Parent]
	mov	[ebx.CB_PM_App_Ctrl_Blk], ecx

	VMMcall Set_V86_Exec_Mode

;
;   Restore the parent program's PM registers before returning
;
	push	edi
	lea	esi, [edi.VMM_PMCB_State_Save]
	lea	edi, [ebp.Client_Alt_EIP]
	.ERRNZ PM_State_Save_Size MOD 4
	mov	ecx, PM_State_Save_Size/4
	cld
	rep movsd
	pop	edi

;
;   Decrment the count of PM apps for this VM.	If this is the last one
;   then free the IDT and LDT.
;
	dec	[ebx.CB_PM_Exec_Count]		; Q: End of exec?
	jl	SHORT EPE_Error 		;    !: Negative!  Error
	jnz	SHORT EPE_Exit			;    N: Keep bit set
						;    Y: Reset PM exec flag(s)

	call	VMInt_End_PM_Exec		; Get rid of IDT
	call	Nuke_LDT			; and LDT for this VM
	mov	[ebx.CB_PM_16bit_Stk_Sel], 0	; No 16-bit stack sel (in LDT)
	call	Map_Lin_End_PM_Exec		; and all mapping selectors

EPE_Reset_Status:
	and	[ebx.CB_VM_Status], NOT (VMStat_PM_App OR VMStat_PM_Use32)
	clc

EPE_Exit:
	popad
	ret

EPE_Error:
	inc	[ebx.CB_PM_Exec_Count]
	Debug_Out "ERROR:  End_PM_Exec called when PM_Exec_Count = 0!"
	stc
	jmp	EPE_Exit

EndProc End_PM_Exec


VMM_CODE_ENDS

VMM_ICODE_SEG
;******************************************************************************
;
;   Allocate_PM_App_CB_Area (Initialization only)
;
;   DESCRIPTION:
;
;   ENTRY:
;	ECX = Number of bytes to reserve
;
;   EXIT:
;	EAX = Offset in control block
;
;   USES:
;
;==============================================================================

BeginProc Allocate_PM_App_CB_Area, Service

	mov	eax, [PM_CB_Size]
	push	ecx
	add	ecx, 3
	and	ecx, NOT 11b
	add	[PM_CB_Size], ecx
	pop	ecx
	clc
	ret

EndProc Allocate_PM_App_CB_Area

VMM_ICODE_ENDS

VMM_CODE_SEG

BeginDoc
;******************************************************************************
;
;   Get_Cur_PM_App_CB
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	EDI -> PM App Control Block
;
;   USES:
;
;==============================================================================
EndDoc

BeginProc Get_Cur_PM_App_CB, High_Freq, Service

	Assert_VM_Handle ebx

	mov	edi, [ebx.CB_PM_App_Ctrl_Blk]
	ret

EndProc Get_Cur_PM_App_CB




BeginDoc
;******************************************************************************
;
;   Save_Client_State
;
;   DESCRIPTION:
;	This service will copy the contents of the current VM's Client Register
;	Structure to the specified buffer.  The buffer must be the size of
;	the structure named "Client_Reg_Struc" which is defined in VMM.INC.
;	The saved state can later be restored by calling Restore_Client_State.
;
;	Most of the time it is easier to use the Push_Client_State macro than
;	to call this service directly.	Push_Client_State copies the client's
;	state onto the protected mode stack.  The macro code is as follows:
;
;	    Push_Client_State MACRO
;		    sub     esp, SIZE Client_Reg_Struc
;		    push    edi
;		    lea     edi, [esp+4]
;		    VMMcall Save_Client_State
;		    pop     edi
;		    ENDM
;
;	As you can see this macro will reserve space on the caller's stack
;	for the buffer.  You must use the Pop_Client_State macro to get rid
;	of the contents saved on your stack.  The macro will not change any
;	registers.
;
;	This service is typically used by devices that need to make calls to
;	code in a virtual machine that are unrelated to the current VM's
;	thread of execution.  For example, the demand paging device (PageSwap)
;	does the following:
;
;	    Push_Client_State
;	    VMMcall Begin_Nest_Exec
;	    . . .
;	    (Perform disk I/O)
;	    . . .
;	    VMMcall End_Nest_Exec
;	    Pop_Client_State
;
;	Note that the Push_Client_State macro is placed BEFORE the call to
;	Begin_Nest_Exec and the Pop_Client_State macro is AFTER the call to
;	End_Nest_Exec.	Any other combination would probably crash Win386.
;
;	WARNING:  Always use this service to save the client state.  Don't
;	just copy the VM's client register structure and later copy it back
;	as this will almost certianly cause Win386 to hang or crash.
;
;   ENTRY:
;	EDI -> Buffer
;
;   EXIT:
;	Buffer contains a copy of the current VM's client register structure
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Save_Client_State, High_Freq, Service

	push	ecx
	push	esi

	mov	ecx, SIZE Client_Reg_Struc / 4
	mov	esi, [Cur_VM_Handle]
	mov	esi, [esi.CB_Client_Pointer]
	cld
	rep movsd

	sub	edi, SIZE Client_Reg_Struc	; Restore orig EDI
	pop	esi
	pop	ecx

	ret

EndProc Save_Client_State


BeginDoc
;******************************************************************************
;
;   Restore_Client_State
;
;   DESCRIPTION:
;	This service restores a VM execution state that was saved using the
;	Save_Client_State service.  If the client state was saved using the
;	Push_Client_State macro the you should use Pop_Client_State to restore
;	the VM's execution state.  The Pop_Client_State macro looks like:
;
;	    Pop_Client_State MACRO
;		    push    esi
;		    lea     esi, [esp+4]
;		    VMMcall Restore_Client_State
;		    pop     esi
;		    add     esp, SIZE Client_Reg_Struc
;		    ENDM
;
;	Note that this service can have interesting side effects if it is
;	not used carefully.  For one thing, it will change modes from V86 to
;	protected mode or from protected to V86 mode if the state being
;	restored is in a different execution mode from the current one.  Also,
;	it may change the state of the current virtual machine's interrupt flag
;	and so it may cause call-backs to events scheduled through the
;	"Call_When_VM_Ints_Enabled" or "Call_Priority_VM_Event" services.
;
;   ENTRY:
;	ESI -> Buffer
;
;   EXIT:
;	VM execution state is restored
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Restore_Client_State, High_Freq, Service

	pushad

	mov	ebx, [Cur_VM_Handle]
	mov	ebp, [ebx.CB_Client_Pointer]

;
;   See if restore forces a mode change (V86->PM or PM->V86)
;
	mov	eax, [ebp.Client_EFlags]	; EAX = Current EFlags
	xor	eax, [esi.Client_EFlags]	; EAX = All flags different
	TestReg eax, VM_Mask			; Q: Mode changed?
	jz	SHORT RCS_Copy_Client_Frame	;    N: GOOD!

	Debug_Out "Restore_Client_State changing modes!"

	TestMem [esi.Client_EFlags], VM_Mask	; Q: Entering V86 mode?
	jz	SHORT RCS_Set_PM_Mode		;    N: Then into PM
	VMMcall Set_V86_Exec_Mode		;    Y: Set to V86 mode
	jmp	SHORT RCS_Copy_Client_Frame	;	and restore regs
RCS_Set_PM_Mode:
	VMMcall Set_PM_Exec_Mode

;
;   Now copy the saved client frame back but preserve the current interrupt
;   flag and IOPL state.  The interrupt flag will be changed in the next
;   section of code.
;
RCS_Copy_Client_Frame:
	mov	edx, [ebp.Client_EFlags]
	and	edx, (IF_Mask OR IOPL_Mask OR NT_Mask OR RF_Mask OR VM_Mask)

	mov	edi, ebp
	mov	ecx, SIZE Client_Reg_Struc / 4
	cld
	rep movsd

	and	[ebp.Client_EFlags], NOT (IF_Mask OR IOPL_Mask OR NT_Mask OR RF_Mask OR VM_Mask)
	or	[ebp.Client_EFlags], edx

;
;   THIS TEST MUST COME AFTER THE CLIENT STATE IS RESTORED!!!  Since a hardware
;   interrupt may be simulated when Enable_VM_Ints is called!  If we blast
;   the client CS:IP after this is called then the interrupt is tossed and
;   we're toast.
;   See if the state of the interrupt enable flag is changing.
;
	TestReg eax, IF_Mask			; Q: Change to interrupt flag?
	jz	SHORT RCS_Exit			;    N: Done!
						;    Y: Fix it!
	;;;;Debug_Out "Restore client state changing interrupt flag!"
;
;   Invert current interrupt flag
;
	TestMem [ebp.Client_EFlags], IF_Mask	; Q: Disabled?
	jnz	SHORT RCS_Disable_Ints		;    N: Disable 'em now
	VMMcall Enable_VM_Ints			;    Y: Enable them now
	jmp	SHORT RCS_Exit
RCS_Disable_Ints:
	VMMcall Disable_VM_Ints

RCS_Exit:
	popad

	ret

EndProc Restore_Client_State


BeginDoc
;******************************************************************************
;
;   Begin_Use_Locked_PM_Stack
;
;   DESCRIPTION:
;	This service is used by devices that need to ensure that a protected
;	mode program is running on a stack that will not be demand paged.
;	Most devices can rely on Begin_Nest_Exec to switch stacks automatically
;	and so this service is only important for devices such as the Virtual
;	Programmable Interrupt Controller Device (VPICD) which explicitly
;	change the execution mode of a VM.
;
;	A call to this service must be followed by a call to End_Use_Locked_
;	PM_Stack.  Note that this service may be called repeatedly, but only
;	the first call will switch stacks.  Subsequent calls will increment
;	a counter but remain in the current locked stack.
;
;   ENTRY:
;	Current execution mode of VM must be protected mode (VMStat_PM_Exec
;	status bit must be set).
;
;   EXIT:
;	If locked stack not already in use then
;	    Client's SS:SP will be changed to locked protected mode stack
;	else
;	    Client's SS:SP will be unchanged
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Begin_Use_Locked_PM_Stack, Service


	push	ebx
	mov	ebx, [Cur_VM_Handle]
IFDEF DEBUG
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT BULPS_Mode_OK
	Debug_Out "ERROR:  Begin_Use_Locked_PM_Stack called for VM #EBX when VMStat_PM_Exec clear"
BULPS_Mode_OK:
ENDIF
	cmp	[ebx.CB_PM_Lock_Stack_Count], 0
	ja	SHORT BUPLS_Exit

	push	eax
	push	ebp
	mov	ebp, [ebx.CB_Client_Pointer]
	mov	eax, [ebp.Client_EIP]
	mov	[ebx.CB_PM_Lock_Orig_EIP], eax
	mov	ax, [ebx.CB_PM_32bit_Stk_Sel]
	TestMem [ebx.CB_VM_Status], VMStat_PM_App
	jz	SHORT BUPLS_Set_Sel
	TestMem [ebx.CB_VM_Status], VMStat_PM_Use32
	jnz	SHORT BUPLS_Set_Sel
	mov	ax, [ebx.CB_PM_16bit_Stk_Sel]
BUPLS_Set_Sel:
	xchg	[ebp.Client_SS], ax
	mov	[ebx.CB_PM_Lock_Orig_SS], ax
	mov	eax, 1000h
	xchg	[ebp.Client_ESP], eax
	mov	[ebx.CB_PM_Lock_Orig_ESP], eax

	pop	ebp
	pop	eax

BUPLS_Exit:
	inc	[ebx.CB_PM_Lock_Stack_Count]
	pop	ebx
	ret

EndProc Begin_Use_Locked_PM_Stack


BeginDoc
;******************************************************************************
;
;   End_Use_Locked_PM_Stack
;
;   DESCRIPTION:
;	This service must be called once for every call made to Begin_Use_-
;	Locked_PM_Stack.  It will decrement the locked stack use counter and
;	if it is decremented to zero then it will switch the VM back to it's
;	original SS:SP.
;
;   ENTRY:
;	None
;
;   EXIT:
;	If locked stack count decremented to 0 then
;	    Client's SS:SP AND EIP will be restored to original values before
;	    Begin_Use_Locked_PM_Stack was called.
;	else
;	    Client's SS:SP will be unchanged
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc End_Use_Locked_PM_Stack, Service

	push	ebx
	mov	ebx, [Cur_VM_Handle]
	dec	[ebx.CB_PM_Lock_Stack_Count]
	jnz	SHORT EUPLS_Exit

	push	eax
	push	ebp
IFDEF DEBUG
	pushad
	mov	ax, [ebp.Client_SS]
	cmp	ax, [ebx.CB_PM_16bit_Stk_Sel]
	je	SHORT EUPLS_Stack_OK
	cmp	ax, [ebx.CB_PM_32bit_Stk_Sel]
	je	SHORT EUPLS_Stack_OK
	cmp	[ebp.Client_SP], 1000h
	je	SHORT EUPLS_Stack_OK
	Debug_Out "ERROR:  Invalid SS:SP after call to End_Use_Locked_PM_Stack"
EUPLS_Stack_OK:
	popad
ENDIF
	mov	ebp, [ebx.CB_Client_Pointer]
	mov	ax, [ebx.CB_PM_Lock_Orig_SS]
	mov	[ebp.Client_SS], ax
	mov	eax, [ebx.CB_PM_Lock_Orig_ESP]
	mov	[ebp.Client_ESP], eax

	mov	eax, [ebx.CB_PM_Lock_Orig_EIP]
	mov	[ebp.Client_EIP], eax

	pop	ebp
	pop	eax

EUPLS_Exit:
	pop	ebx
	ret


EndProc End_Use_Locked_PM_Stack



BeginDoc
;******************************************************************************
;
;   Exec_VxD_Int
;
;   DESCRIPTION:
;	This service is used by virtual devices to call DOS or BIOS services
;	as though they were an application program.  For example, the following
;	code gets the current DOS version:
;
;	    mov     ax, 3000h
;	    push    DWORD PTR 21h
;	    VMMcall Exec_VxD_Int
;	    (AL = Major DOS version, AL = Minor DOS version)
;
;	All DOS and BIOS calls that are supported in protected mode programs
;	will be supported by this service.  The VM's registers and flags
;	will not be changed by this serivce so there is no need for the caller
;	to save and restore the client register structure.  The interrupt
;	number on the stack will be removed by this serivce so the caller
;	should NOT add four to ESP after calling this serivce.
;
;	To make calling this service easier, a macro called VxDint is
;	defined in VMM.INC as follows:
;
;	    VxDint  MACRO   Int_Number
;		    push    Int_Number
;		    VMMcall Exec_VxD_Int
;		    ENDM
;
;	This service make it possible to write code in a virtual device
;	that is very similar to real mode code.  For example, below is the
;	code that opens a file named "FOO.TXT" and reads the first 100 bytes:
;
;	    VxD_DATA_SEG
;	    Foo_File_Name   db	"FOO.TXT", 0
;	    Read_Buffer     db	100 dup (?)
;	    VxD_DATA_ENDS
;
;	    VxD_CODE_SEG
;	    BeginProc Sample_File_Read
;
;		    mov     ax, 3D00h			; Open file with handle
;		    mov     edx, OFFSET32 Foo_File_Name ; DS:EDX -> File name
;		    VxDint  21h 			; Call DOS
;		    jc	    Error			; If carry then error
;							; else AX = File handle
;		    mov     bx, ax			; BX = File handle
;		    mov     ecx, 100			; Read 100 bytes
;		    mov     edx, OFFSET32 Read_Buffer	; Into this buffer
;		    mov     ah, 3Fh			; DOS Read
;		    VxDint  21h 			; Call DOS
;		    jc	    Error			; Error if carry else
;							; EAX = # bytes read
;		    (Do stuff with the data here)
;
;	    EndProc Sample_File_Read
;	    VxD_CODE_ENDS
;
;	WARNINGS:
;	    Interrupts will only be routed through virtual device interrupt
;	    hooks.  THEY WILL BYPASS ANY HOOK THE APPLICATION HAS INSTALLED
;	    IN PROTECTED MODE.	This may be a problem, for example, if an
;	    application hooks Int 21h to watch file opens and then a VxD
;	    uses this service to open a file (the application would not see
;	    the file open).
;
;	    DO NOT CHANGE DS or ES before calling this service.  You should
;	    always use the ring 0 linear address of the data instead of
;	    changing the selector value.  This may require using the
;	    _SelectorMapFlat service to determine the base of a selector.
;
;	    DO NOT CALL SERVICES THAT WILL CHANGE DS OR ES.  Mappers should
;	    return valid pointers without changing the segment register
;	    value, but calls that explicitly change the DS or ES selectors
;	    should never be called.  For example, if a call returns a
;	    pointer in DS:(E)DX then this would be OK to call since the mapper
;	    would convert the ponter to use the ring 0 linear address in EDX
;	    without modifying DS.  However, if a service returns a selector
;	    only then you should not use Exec_VxD_Int to call it.  This can
;	    normally be made to work by using code similar to the following:
;
;		Push_Client_State
;		VMMcall Begin_Nest_(V86_)Exec
;		. . .
;		(Fiddle with client registers)
;		. . .
;		VMMcall Exec_Int
;		. . .
;		(Get segments/selectors)
;		. . .
;		VMMcall End_Nest_Exec
;		Pop_Client_State
;
;   ENTRY:
;	Dword at [ESP+4] is number of interrupt to execute
;
;   EXIT:
;	All registers and flags modified by interrupt will be changed.
;	The interrupt number on the stack will have been removed.
;
;   USES:
;	All registers and flags modified by interrupt will be changed.
;
;==============================================================================
EndDoc

Ref_Int_Number EQU  edx+SIZE Pushad_Struc+(4*4)

BeginProc Exec_VxD_Int, Service

	push	fs
	push	gs
	pushfd
	pushad
	mov	edx, esp
	Push_Client_State

	mov	ebx, [Cur_VM_Handle]
	mov	ebp, [ebx.CB_Client_Pointer]

;
;   Now, use a very slimy method of forcing the VM into protected mode.
;   This code jumps into the middle of Begin_Nest_Exec and forces the VM
;   into protected mode EVEN IF there is no PM APP running.  The jump will
;   return to the next line (it is basically a call with a strange stack
;   frame).
;
	push	OFFSET32 EVI_Now_In_PMode
	pushad
	mov	edx, [ebx.CB_VM_Status] 	; Parameter to "call"
	jmp	BNE_Force_PM_Exec

;
;   We're now in protected mode.  Set VxD_Exec status flag.
;
EVI_Now_In_PMode:
        or      [ebx.CB_VM_Status], VMStat_VxD_Exec

	mov	esi, edx
	cld
	.ERRNZ Client_EDI
	mov	edi, ebp
	mov	ecx, SIZE Pushad_Struc / 4
	rep movsd
	lodsd					; Get the flags
	and	eax, NOT (IF_Mask OR IOPL_Mask OR NT_Mask OR RF_Mask OR VM_Mask)
	and	[ebp.Client_EFlags], (IF_Mask OR IOPL_Mask OR NT_Mask OR RF_Mask OR VM_Mask)
	or	[ebp.Client_EFlags], eax
	lea	edi, [ebp.Client_ES]
	mov	ecx, 4
	movzx	eax, [Ring3DSSel]
	rep stosd

	mov	eax, [Ref_Int_Number]
	VMMcall Exec_Int

;
;   Copy from client registers to regs on stack
;
	mov	edi, edx
	cld
	.ERRNZ Client_EDI
	mov	esi, ebp
	mov	ecx, SIZE Pushad_Struc / 4
	rep movsd

	mov	eax, [ebp.Client_EFlags]
	and	eax, NOT (IOPL_Mask OR NT_Mask OR RF_Mask OR VM_Mask)
	or	eax, IF_Mask
	stosd

	VMMcall End_Nest_Exec

	Pop_Client_State
	popad
	popfd
	pop	gs
	pop	fs
	ret	4

EndProc Exec_VxD_Int


VMM_CODE_ENDS


	END
