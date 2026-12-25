PAGE 58,132
;******************************************************************************
TITLE EVENT.ASM - Event Scheduling and Processing
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	EVENT.ASM - Event Scheduling and Processing
;
;   Version:	1.00
;
;   Date:	09-Nov-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   09-Nov-1988 RAL Moved event procs from VMTRAP.ASM
;   11-Nov-1988 RAL Added debugging code
;   06-Feb-1989 RAL Fixed HORRIBLE bug in Call_Priority_VM_Event
;   24-Feb-1989 RAL Push/pop EBX around Call_Priority_Event call-back
;   31-Mar-1989 RAL Removed anoying Debug_Out.	Fixed debug dump.
;   12-Apr-1989 RAL Cleaned up documentation
;   07-Jul-1989 RAL Call_Priority_Event can be called from interrupt handler
;   08-Aug-1989 RAL Spead up event processing (test in VMTRAP)
;   03-Dec-1989 RAL Fixed bug with PEF_Always_Sched events
;   04-Dec-1989 RAL Fixed bug in previous bug fix
;   05-Jan-1990 RAL Fixed bugs in Call_Priority_VM_Event
;   16-May-1990 RAL Declared Call_Priority_VM_Event to be an ASYNC procedure
;   28-Oct-1991 RAL Check for GC_Owner <> 0 for priority VM events *AND* check
;		    priority > Critical_Section_Boost also (Semaphores make
;		    this necessary in 3.1)
;
;==============================================================================

BeginDoc
;******************************************************************************
;		   A S Y N C H R O N O U S   E V E N T S
;
;   The Windows/386 VMM is a single threaded, non-reentrant operating system.
;   Because it is non-reentrant, virtual devices that hook hardware interrupts
;   must have some method of synchronizing their calls to the VMM.  For this
;   reason Windows/386 has the concept of "event" processing.
;
;   When a VxD is entered due to an asynchronous interrupt such as a hardware
;   interrupt the device is limited to a very specific subset of functions.
;   It is allowed to:
;	Call any Virtual PIC Device (VPICD) service
;	Call any async VMM service (see individual services for details)
;	Schedule events
;
;   Obviously devices that service hardware interrupts will often need to
;   use other services than the ones listed above.  When this is the case,
;   the VxD will need to schedule an event.  When an event is scheduled,
;   the caller defines a procedure to call when it is OK to make any VMM
;   call.  When  theVMM calls this procedure, the VxD can finish processing
;   the asynchronous event.
;
;   VM events are often useful for devices that do not service hardware
;   interrupts and can be scheduled at any time except during a Non
;   Maskable Interrupt (NMI).
;
;   When an event service routine is called, it is entered with the following:
;	EBX = Current VM handle
;	EDX = Reference data passed when the routine was set up
;	EBP -> Client register structure
;
;   The event call-back procedure can modify EAX, EBX, ECX, EDX, ESI, and EDI.
;
;==============================================================================
EndDoc


	.386p

	PUBLIC	Global_AE_Count
	PUBLIC	Global_Event_List
	PUBLIC	Local_AE_Count
	PUBLIC	Scheduled_AE_Counts


;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************

	.XLIST
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE ListMacs.Inc
	INCLUDE OptTest.Inc
	.LIST


VMM_CODE_SEG
	EXTRN	Return_To_VM:NEAR
	EXTRN	Signal_Events_Pending:NEAR
VMM_CODE_ENDS


;******************************************************************************
;			     L O C A L	 D A T A
;******************************************************************************

VMM_DATA_SEG

	EXTRN	VMM_Reenter_Count:DWORD
	EXTRN	GC_Owner:DWORD

Global_Event_List	dd	?		; List of global events


Scheduled_AE_Counts LABEL DWORD
Global_AE_Count 	dw	0
Local_AE_Count		dw	0

VMM_DATA_ENDS



VMM_ICODE_SEG
;******************************************************************************
;
;   Event_Init
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = System VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Event_Init, PUBLIC

	Assert_Cur_VM_Handle ebx

	pushad

;
;   Initialize the global event list
;
	mov	eax, LF_Async			; Use async allocate/deallocate
	mov	ecx, SIZE Async_Event_Node	; ECX = Size of each node
	VMMcall List_Create			; Get the global event list
	mov	[Global_Event_List], esi	; Save the list handle

	call	Event_Create_VM 		; Initialize the VM's list

	popad
	ret

EndProc Event_Init

VMM_ICODE_ENDS




VMM_CODE_SEG

;******************************************************************************
;			       S E R V I C E S
;******************************************************************************

BeginDoc
;******************************************************************************
;
;   Schedule_Global_Event
;
;   DESCRIPTION:
;	This procedure is used to schedule asynchronous events that are
;	not VM specific.  The events will be processed immediately before
;	the VMM IRETs to the VM application program.
;
;   ENTRY:
;	ESI = Offset of procedure to call
;	EDX = Reference data (will be passed back to procedure)
;
;   EXIT:
;	ESI = Event handle (can be used to cancel event)
;
;   USES:
;	Nothing
;
;   CALL-BACK:
;	EBX = Current VM handle
;	EDX = Reference data
;	EBP -> Client register structure
;
;==============================================================================
EndDoc

BeginProc Schedule_Global_Event, High_Freq, Async_Service

	push	eax
	push	ebx
	push	ecx
	pushfd
	cli					; Critical section

	push	esi				; Put the proc addr on stack
	mov	esi, [Global_Event_List]	; List to add event to
	List_Alloc_And_Attach ebx, ecx
	pop	[eax.AE_Proc_Addr]		; Set the proc addr
	mov	[eax.AE_Ref_Data], edx		; Save the reference data
	mov	esi, eax			; Set the event handle

	inc	[Global_AE_Count]		; One more global event

IFDEF DEBUG
	pushad
	mov	ecx, [esi.AE_Proc_Addr]
	mov	esi, [Global_Event_List]	; List to scan
SGE_Test_Dup_Loop:
	VMMcall List_Get_Next			; Get next node in list
	jz	SHORT SGE_Not_Dup		; If end the not a duplicate
	cmp	[eax.AE_Proc_Addr], ecx 	; Q: Same procedure?
	jne	SGE_Test_Dup_Loop		;    N: Test next one
	cmp	[eax.AE_Ref_Data], edx		;    Y: Q: Same ref data
	jne	SGE_Test_Dup_Loop		;	   N: Test next one
						;	   Y: OOOPPPSSS!!!
	Trace_Out "Duplicate global event scheduled."
	Debug_Out "Procedure = ?ECX (#ECX), ref data = #EDX"

SGE_Not_Dup:
	popad
ENDIF

	popfd
	pop	ecx
	pop	ebx
	pop	eax
	ret

EndProc Schedule_Global_Event


BeginDoc
;******************************************************************************
;
;   Schedule_VM_Event
;
;   DESCRIPTION:
;	This procedure is used to schedule asynchronous events that are
;	VM specific.  The events will be processed immediately before
;	the VMM IRETs to the VM application program.
;
;	VM events will only be executed in the VM they were scheduled for.
;	Therefore, if a VM event is scheduled for a VM other than the current
;	virtual machine it will not be processed until a task switch occurs
;	to that VM.
;
;   ENTRY:
;	EBX = VM handle
;	ESI = Offset of procedure to call
;	EDX = Reference data (will be passed back to procedure)
;
;   EXIT:
;	ESI = Event handle (can be used to cancel event)
;
;   USES:
;	Nothing
;
;   CALL-BACK:
;	EBX = Current VM handle (VM event was scheduled for)
;	EDX = Reference data
;	EBP -> Client register structure
;
;==============================================================================
EndDoc

BeginProc Schedule_VM_Event, High_Freq, Async_Service

	Assert_VM_Handle ebx

	push	eax
	push	ecx
	push	edi
	pushfd
	cli					; Critical section

	push	esi				; Put the proc addr on stack
	mov	esi, [ebx.CB_VM_Event_List]	; List to add event to
	List_Alloc_And_Attach ecx, edi
	pop	[eax.AE_Proc_Addr]		; Set the proc addr
	mov	[eax.AE_Ref_Data], edx		; Save the reference data
	mov	esi, eax			; Set the even handle to return

	inc	[ebx.CB_AE_Count]		; One more event for VM
	cmp	ebx, [Cur_VM_Handle]		; Q: Event for current VM?
	jne	SHORT SVE_Unblock		;    N: Done
	inc	[Local_AE_Count]		;    Y: Inc local count

SVE_Unblock:
IFDEF DEBUG
	pushad
	mov	ecx, [esi.AE_Proc_Addr]
	mov	esi, [ebx.CB_VM_Event_List]	; List to scan
SVE_Test_Dup_Loop:
	VMMcall List_Get_Next			; Get next node in list
	jz	SHORT SVE_Not_Dup		; If end the not a duplicate
	cmp	[eax.AE_Proc_Addr], ecx 	; Q: Same procedure?
	jne	SVE_Test_Dup_Loop		;    N: Test next one
	cmp	[eax.AE_Ref_Data], edx		;    Y: Q: Same ref data
	jne	SVE_Test_Dup_Loop		;	   N: Test next one
						;	   Y: OOOPPPSSS!!!
	mov	esi, [esp.Pushad_EBX]
	Trace_Out "Duplicate VM event scheduled for VM #ESI"
	Debug_Out "Procedure = ?ECX (#ECX), ref data = #EDX"

SVE_Not_Dup:
	popad
ENDIF
	TestMem [ebx.CB_VM_Status], VMStat_Blocked
	jz	SHORT SVE_Exit
	call	Signal_Events_Pending

SVE_Exit:
	popfd
	pop	edi
	pop	ecx
	pop	eax
	ret

EndProc Schedule_VM_Event


BeginDoc
;******************************************************************************
;
;   Cancel_Global_Event
;
;   DESCRIPTION:
;	This service is used to cancel an event that was previously
;	scheduled by Schedule_Global_Event or Call_Global_Event.  Note that
;	once a scheduled event is serviced you must not attempt to cancel
;	that event.
;
;	NOTE:  It is valid to pass ESI = 0 to this procedure (it will do
;	nothing).  This service is provided so that code that uses this
;	service can use 0 to indicate no event scheduled and not have to
;	perform a test every time it wishes to cancel an event.  For example:
;
;	    xor     esi, esi
;	    xchg    esi, [My_Event_Handle]
;	    VMMcall Cancel_Global_Event
;
;	will always work even if no event was scheduled.  You will also
;	need to set [My_Event_Handle] to 0 in your event procedure.
;
;   ENTRY:
;	ESI = Event handle (0 is acceptable)
;
;   EXIT:
;	Global event has been canceled
;
;   USES:
;	Nothing
;
;==============================================================================
EndDoc

BeginProc Cancel_Global_Event, Async_Service

	test	esi, esi			; Q: A real event to cancel?
	jz	SHORT CGE_Exit			;    N: Just exit

	push	eax
	push	esi
	pushfd
	cli

	mov	eax, esi			; EAX -> Event node
	mov	esi, [Global_Event_List]	; ESI -> Global event list
	VMMcall List_Remove			; Yank the sucker out
IFDEF DEBUG
	jnc	SHORT GCE_Is_A_Real_Node
	Debug_Out "ERROR:  Attempt to cancel global event #EAX which is not on event list"
GCE_Is_A_Real_Node:
ENDIF
	jc	SHORT GCE_Ignore_Cancel
	VMMcall List_Deallocate 		; Throw it away
	dec	[Global_AE_Count]		; One less event to process

GCE_Ignore_Cancel:
	popfd
	pop	esi
	pop	eax
CGE_Exit:
	ret

EndProc Cancel_Global_Event


BeginDoc
;******************************************************************************
;
;   Cancel_VM_Event
;
;   DESCRIPTION:
;	This service is used to cancel an event that was previously
;	scheduled by Schedule_VM_Event or Call_VM_Event.  Note that
;	once a scheduled event is serviced you must not attempt to cancel
;	that event.
;
;	NOTE:  It is valid to pass ESI = 0 to this procedure (it will do
;	nothing).  This service is provided so that code that uses this
;	service can use 0 to indicate no event scheduled and not have to
;	perform a test every time it wishes to cancel an event.  For example:
;
;	    xor     esi, esi
;	    xchg    esi, [My_Event_Handle]
;	    VMMcall Cancel_VM_Event
;
;	will always work even if no event was scheduled.  You will also
;	need to set [My_Event_Handle] to 0 in your event procedure.
;
;	DO NOT USE THIS SERVICE TO CANCEL EVENTS SCHEDUELED USING THE
;	CALL_PRIORITY_VM_EVENT SERVICE.  You must cancel priority events
;	using the Cancel_Priority_VM_Event service.
;
;   ENTRY:
;	EBX = VM handle
;	ESI = Event handle (0 is acceptable)
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Cancel_VM_Event, Async_Service

	Assert_VM_Handle ebx

	test	esi, esi			; Q: A real event to cancel?
	jz	SHORT CVE_Quick_Exit		;    N: Just exit

	push	eax
	push	esi
	pushfd
	cli

	mov	eax, esi			; EAX -> Event node
	mov	esi, [ebx.CB_VM_Event_List]	; ESI -> VM event list
	VMMcall List_Remove			; Yank the sucker out
IFDEF DEBUG
	jnc	SHORT CVE_Valid_Node
	Debug_Out "ERROR:  Attempt to cancel event #EAX for VM #EBX -- Invalid event handle"
CVE_Valid_Node:
ENDIF
	jc	SHORT CVE_Exit
	VMMcall List_Deallocate 		; Throw it away
	dec	[ebx.CB_AE_Count]		; One less event to process
	cmp	ebx, [Cur_VM_Handle]		; Q: Event for current VM?
	jne	SHORT CVE_Exit			;    N: Done
	dec	[Local_AE_Count]		;    Y: Dec local count

CVE_Exit:
	popfd
	pop	esi
	pop	eax

CVE_Quick_Exit:
	ret

EndProc Cancel_VM_Event


BeginDoc
;******************************************************************************
;
;   Call_Global_Event
;
;   DESCRIPTION:
;	This procedure is a faster method of servicing asynchronous events.
;	If the current thread of execution began in a virtual machine (it was
;	NOT an interrupt from within the VMM) then the event procedure
;	will be called immediately, otherwise the event will be scheduled.
;
;   ENTRY:
;	ESI = Offset of procedure to call
;	EDX = Reference data (will be passed back to procedure)
;
;   EXIT:
;	If ESI = 0 then
;	    Event procedure was called
;	else
;	    ESI = Event handle (can be used to cancel events)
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

BeginProc Call_Global_Event, High_Freq, Async_Service

	cmp	[VMM_Reenter_Count], 0		; Q: VMM re-entered?
	ja	SHORT CGE_Schedule		;    Y: Schedule an event
	pushad					;    N: Call hanlder NOW
	mov	ebx, [Cur_VM_Handle]		; Parameter to global events
	mov	ebp, [ebx.CB_Client_Pointer]	; Also a param to events
	call	esi
	popad
	xor	esi, esi
	ret

CGE_Schedule:
	VMMjmp	Schedule_Global_Event		;    N: Schedule an event

EndProc Call_Global_Event


BeginDoc
;******************************************************************************
;
;   Call_VM_Event
;
;   DESCRIPTION:
;	This procedure is a faster method of servicing asynchronous events.
;	If the current thread of execution began in a virtual machine (it was
;	NOT an interrupt from within the VMM) AND the event is for the
;	current VM then the event procedure will be called immediately,
;	otherwise the event will be scheduled.
;
;   ENTRY:
;	EBX = VM handle
;	ESI = Offset of procedure to call
;	EDX = Reference data (will be passed back to procedure)
;
;   EXIT:
;	If ESI = 0 then
;	    Event procedure was called
;	else
;	    ESI = Event handle (can be used to cancel events)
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

BeginProc Call_VM_Event, High_Freq, Async_Service

	Assert_VM_Handle ebx

	cmp	[VMM_Reenter_Count], 0		; Q: VMM re-entered?
	ja	SHORT CVE_Schedule		;    Y: Schedule an event
	cmp	ebx, [Cur_VM_Handle]		;    N: Q: In the right VM?
	jne	SHORT CVE_Schedule		;	N: Schedule event
	pushad					;	Y: Call handler NOW
	mov	ebp, [ebx.CB_Client_Pointer]	; Param to events
	call	esi
	popad
	xor	esi, esi
	ret

CVE_Schedule:
	VMMjmp	Schedule_VM_Event

EndProc Call_VM_Event


;******************************************************************************
;		    P R I O R I T Y   E V E N T S
;******************************************************************************

;
;   Event node data structure
;
Priority_Event_Node STRUC
PEN_Flags	dd	?
PEN_Proc_Addr	dd	?
PEN_VM_Handle	dd	?
PEN_Time_Out	dd	?
PEN_Boost_Value dd	?
PEN_Ref_Data	dd	?
Priority_Event_Node ENDS

;
;   Equates for internally defined priority event flags.  Others are
;   defined in VMM.Inc
;
PEF_Async	EQU	40000000h
PEF_Async_Bit	EQU	30
PEF_Cancel	EQU	80000000h
PEF_Cancel_Bit	EQU	31


BeginDoc
;******************************************************************************
;
;   Call_Priority_VM_Event
;
;   DESCRIPTION:
;	This service combines the functionality of Call_VM_Event, Call_When_-
;	VM_Ints_Enabled, Call_When_Not_Critical, and Adjust_Exec_Priority into
;	one, easy to use service.  As with all event services, this service
;	can be called from an interrupt handler.
;
;	Call_Priority_VM_Event is used by VxDs for several purposes.  The
;	most common uses are:
;
;	    To wait until a VM enables interrupts and the critical
;		section is free so the VxD can call DOS or some other
;		non-reentrant code.
;	    To boost a VM's priority and wait until the VM enables
;		interrupts to simulate an interrupt type event.  For
;		example, the VNETBIOS uses this service for asynchronous
;		network request POST call-backs.
;	    To force an event to be processed in another VM by boosting
;		the VM's execution priority.
;
;   EXAMPLE:
;	Assume a VxD implements a print spooler that will call a VM
;	back when a buffer has been sent to the printer.  It could
;	use this service to notify the appropriate VM that it's buffer
;	has been printed as follows:
;
;	    VxD_CODE_SEG
;
;	    BeginProc Print_Buff_Empty
;		    mov     eax, Low_Pri_Device_Boost
;		    mov     ebx, [Call_Back_VM_Handle]
;		    mov     ecx, PEF_Wait_For_STI OR PEF_Wait_Not_Crit
;		    mov     edx, [Call_Back_CS_IP]
;		    mov     esi, Buff_Empty_Call_Back_Event
;		    VMMcall Call_Priority_Event
;		    ret
;	    EndProc Print_Buff_Empty
;
;	    BeginProc Buff_Empty_Call_Back_Event
;		    VMMcall Begin_Next_Exec ; Get ready to call VM
;		    mov     ecx, edx
;		    shr     ecx, 16	    ; ECX = Segment to call
;		    movzx   edx, dx	    ; EDX = Offset to call
;		    VMMcall Build_Int_Stack_Frame
;		    VMMcall Resume_Exec     ; Call the VM's call-back
;		    VMMcall End_Nest_Exec
;		    ret
;	    EndProc Buff_Empty_Call_Back_Event
;
;	    VxD_CODE_ENDS
;
;	The "Print_Buff_Empty" procedure could be called from a hardware
;	interrupt handler in any virtual machine.  It uses Call_Priority_-
;	VM_Event to force the correct VM to be scheduled.  The priority
;	boost specified in EAX will force the event to be processed quickly
;	although not as fast as a hardware interrupt.  The options
;	specified in the ECX register will force the event to be delayed
;	until the critical section is free and the VM's interrupts are
;	enabled before.  The reference data in EDX contains the CS:IP of
;	the procedure to call in the VM.
;
;	When "Buff_Empty_Call_Back_Event" is called it can make several
;	assumptions:  It is running in the desired VM, the critical section
;	is not owned, and the VM has enabled interrupts.  It uses the
;	CS:IP value passed in EDX to simulate a pseudo-interrupt in the VM.
;	The procedure called in the VM would have to execute an IRET to
;	return from the call-back.  When "Buff_Empty_Call_Back_Event"
;	returns, the execution priority boost is automatically deducted.
;
;	THIS EXAMPLE IS INCOMPLETE! -- An actual VxD handler would need to
;	do more work.  It does not address several problems.  For example
;	"Buff_Empty_Call_Back_Event" does not take into account whether
;	the call should be made to a V86 CS:IP or protected mode CS:IP.
;	It also would not work for 32-bit protected mode programs since
;	it would need to pass a 32-bit offset (EIP) to Simulate_Far_Call.
;
;   ENTRY:
;	EAX = Priority boost (can be 0)
;	EBX = VM handle
;	ECX = Option flags (defined in VMM.INC)
;		 PEF_Wait_For_STI  - Event will not be called until
;				     VM enables interrupts
;		 PEF_Wait_Not_Crit - Event will not be called until
;				     VM is not in a critical section
;				     or time-critical operation.
;		 PEF_Dont_Unboost  - Priority of VM will not be reduced
;				     after return from event procedure.
;		 PEF_Always_Sched  - Always schedule the event.  This means
;				     the event procedure will never be called
;				     immediately.
;		 PEF_Time_Out	   - New for version 3.10.  Specifies that
;				     time-out value in EDI should be used.
;	      All other bits are reserved and must be 0.
;	EDX = Reference data (will be passed back to procedure)
;	ESI = Offset of procedure to call
;	If PEF_Time_Out spefied then EDI = # Ms until event times out
;
;   EXIT:
;	If ESI = 0 then
;	    Event procedure already called
;	else
;	    Event procedure will be called later
;	    ESI = Event handle (can cancel using Cancel_Priority_VM_Event)
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	If event did not time out then
;	    Carry flag is clear
;	else
;	    Carry flag is set
;	EBX = Handle of VM event scheduled for
;	      (Current VM handle unless timed out -- See note on time-outs)
;	EBP -> Client register structure for VM event schedule for
;	EDX = Reference data
;	Procedure can modify EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;   IMPORTANT NOTE ON TIME-OUTS:  The event procedure may be called in a
;	different VM than the one specified.  EBX may NOT contian the handle
;	of the currnet VM, whatever VM that may be.  Use the Get_Cur_VM_Handle
;	service to get the handle of the current VM if the event times-out.
;	Also, any boost will be automatically canceled EVEN IF PEF_DONT_UNBOOST
;	is selected.
;
;==============================================================================
EndDoc

BeginProc Call_Priority_VM_Event, High_Freq, Async_Service

	Assert_VM_Handle ebx

	pushad

IFDEF DEBUG
	push	ecx
	and	ecx, NOT (PEF_Wait_For_STI OR PEF_Wait_Not_Crit OR PEF_Dont_Unboost OR PEF_Always_Sched OR PEF_Time_Out)
	pop	ecx
	jz	SHORT CPVE_Flags_OK
	Debug_Out "ERROR:  Invalid flags #ECX passed to Call_Priority_VM_Event"
CPVE_Flags_OK:
	cmp	eax, 0
	jge	SHORT CPVE_Boost_OK
	Debug_Out "ERROR:  Invalid negative boost #EAX passed to Call_Priority_VM_Event"
CPVE_Boost_OK:
ENDIF

;
;   Check to see if the event has to be scheduled because the caller wants
;   it to be or if it is from an interrupt (VMM re-enter count > 0)
;
	TestReg ecx, PEF_Always_Sched
	jnz	SHORT CPVE_Schedule

	cmp	[VMM_Reenter_Count], 0
	jne	SHORT CPVE_Schedule

;
;   Make sure that we are in the right VM.  If not schedule.
;
	cmp	ebx, [Cur_VM_Handle]
	jne	SHORT CPVE_Schedule

;
;   Always load EBP even if we don't look at the client structure since
;   it will be a parameter to the event procedure.
;
	mov	ebp, [ebx.CB_Client_Pointer]

;
;   If the caller wants ints enabled make sure that is true also.
;
	TestReg ecx, PEF_Wait_For_STI
	jz	SHORT CPVE_Test_Crit
	TestMem [ebp.Client_Flags], IF_Mask
	jz	SHORT CPVE_Schedule

;
;   If the caller wants the critical section to be unowned then make sure
;   no VM owns it.
;
CPVE_Test_Crit:
	TestReg ecx, PEF_Wait_Not_Crit
	jz	SHORT CPVE_Call_OK
	cmp	[GC_Owner], 0
	jne	SHORT CPVE_Schedule
	cmp	[ebx.CB_Priority], Critical_Section_Boost
	jae	SHORT CPVE_Schedule

;
;   CALL THE EVENT BEFORE RETURNING!
;
CPVE_Call_OK:
	test	eax, eax
	jz	SHORT CPVE_Pri_OK
	VMMcall Adjust_Exec_Priority
CPVE_Pri_OK:
	clc					; Indicate no time-out
	call	esi
	TestMem [esp.Pushad_ECX], PEF_Dont_Unboost
	jnz	SHORT CPVE_Did_It
	mov	eax, [esp.Pushad_EAX]
	neg	eax				; EAX = Amount to unboost
	jz	SHORT CPVE_Did_It		; Done if 0
	mov	ebx, [esp.Pushad_EBX]		; Restore VM handle
	VMMcall Adjust_Exec_Priority

CPVE_Did_It:
	popad
	xor	esi, esi
	ret


;
;   Must schedule this event to be processed later.
;
CPVE_Schedule:
	mov	esi, [ebx.CB_Pri_Event_List]
	pushfd
	cli
	List_Alloc_And_Attach edx, edi
	popfd

	mov	edx, eax			; EDX -> Event handle
	xchg	eax, [esp.Pushad_ESI]		; Set event handle/Get proc addr
	mov	[edx.PEN_Proc_Addr], eax	; Save procedure address
	mov	eax, [esp.Pushad_EDX]		; Get ref data and
	mov	[edx.PEN_Ref_Data], eax 	; save it
	mov	[edx.PEN_VM_Handle], ebx	; Save the event VM handle
	mov	eax, [esp.Pushad_EAX]		; Get the boost value and
	mov	[edx.PEN_Boost_Value], eax	; save it
	or	ecx, PEF_Async			; Flags = Flags + Async event
	mov	[edx.PEN_Flags], ecx		; Save the flags

;
;   Until the Async_Pri_Event_Stub is executed, the time-out value will hold
;   the length of time in Ms to schedule.  After the the stub is exeucted, this
;   field will contain the time-out handle.
;
	and	ecx, PEF_Time_Out		; Q: Any time-out specified?
	jz	SHORT CPVE_Set_Time_Out 	;    N: Set it to zero
	mov	ecx, [esp.Pushad_EDI]		;    Y: Get it
CPVE_Set_Time_Out:
	mov	[edx.PEN_Time_Out], ecx

	mov	esi, OFFSET32 Async_Pri_Event_Stub
	VMMcall Schedule_Global_Event

	popad
	ret

EndProc Call_Priority_VM_Event


;******************************************************************************
;
;   Async_Pri_Event_Stub
;
;   DESCRIPTION:
;	This procedure is called when an event is scheduled by Call_Priority_
;	VM_Event.  It boosts the VM's priority and jumps to the normal
;	priority event stub to process the rest of the event.  If the event
;
;   ENTRY:
;	EBX = Cur_VM_Handle
;	EBP -> Client frame
;	EDX -> Priority_Event_Node
;
;   EXIT:
;	None
;
;   USES:
;	May use EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc Async_Pri_Event_Stub

	TestMem [edx.PEN_Flags], PEF_Cancel	; Q: Was event canceled?
	jnz	SHORT APES_Async_Cancel 	;    Y: Just remove from list
	ClrFlag [edx.PEN_Flags], PEF_Async	;    N: Not async anymore

	mov	eax, [edx.PEN_Time_Out] 	; Get time-out value
	test	eax, eax			; Q: Time-out specified?
	jz	SHORT APES_Test_Boost		;    N: Skip this part!
						;    Y: Set time-out
	mov	esi, OFFSET32 Pri_Event_Time_Out
	VMMcall Set_Global_Time_Out
	mov	[edx.PEN_Time_Out], esi 	;	and save handle

APES_Test_Boost:
	mov	eax, [edx.PEN_Boost_Value]
	test	eax, eax			; Q: Any boost?
	jz	SHORT Priority_Event_Stub	;    N: Jump to event handler

;
;   There is a boost for this event.  If it is for the current VM then boost
;   the VM first and then try to process the event.
;
	cmp	ebx, [edx.PEN_VM_Handle]	; Q: For the current VM?
	jne	SHORT APES_Not_Cur_VM		;    N: Must schedule it
	VMMcall Adjust_Exec_Priority		;    Y: Adjust boost
	CallRet SHORT Priority_Event_Stub	;	and jump to event handlr


;
;   Event is not for the current VM.  Schedule an event and then boost the
;   VM's priority.  Note that EAX = non-zero priority boost at this point.
;   If there was a boost of 0 then we immediately jump to Priority_Event_Stub
;   in the code above.
;
APES_Not_Cur_VM:
	mov	ebx, [edx.PEN_VM_Handle]
	mov	esi, OFFSET32 Priority_Event_Stub
	VMMcall Schedule_VM_Event
	VMMjmp	Adjust_Exec_Priority

;
;   This event was canceled before the global event was processed.  Just
;   throw it away.
;
APES_Async_Cancel:
	mov	ebx, [edx.PEN_VM_Handle]
	mov	esi, [ebx.CB_Pri_Event_List]
	mov	eax, edx
	pushfd
	cli
	VMMcall List_Remove
	VMMcall List_Deallocate
	popfd
	ret

EndProc Async_Pri_Event_Stub


;******************************************************************************
;
;   Priority_Event_Stub
;
;   DESCRIPTION:
;	This procedure is called when one of three VM state changes is
;	detected:
;	    The appropriate VM is scheduled
;	    The VM leaves the critical section
;	    The VM enables interrupts
;
;	When this procedure is called it is possible that the priority event
;	will have been canceled (note that when an event times-out the node
;	is also marked as canceled).  In this case, the event node is freed
;	and nothing else is done.  If the event has not been canceled then
;	this procedure checks to make sure that the state is correct to call
;	the actual event procedure.  If it is not then the appropriate VM
;	state-change call-back is scheduled and this procedure will return
;	without calling the event.  If the state is correct then the actual
;	event call-back will be called and the event node will be freed.
;
;   ENTRY:
;	EBX = Cur_VM_Handle
;	EBP -> Client frame
;	EDX -> Priority_Event_Node
;
;   EXIT:
;	None
;
;   USES:
;	EAX, EBX, ECX, EDX,
;
;==============================================================================

BeginProc Priority_Event_Stub

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	TestMem [edx.PEN_Flags], PEF_Cancel
	jnz	SHORT PES_Event_Canceled

	cmp	ebx, [edx.PEN_VM_Handle]
	jne	PES_Wait_VM_Switch

	TestMem [edx.PEN_Flags], PEF_Wait_For_STI
	jz	SHORT PES_Test_Crit
	TestMem [ebp.Client_Flags], IF_Mask
	jz	PES_Wait_STI

PES_Test_Crit:
	TestMem [edx.PEN_Flags], PEF_Wait_Not_Crit
	jz	SHORT PES_Call_Now
	cmp	[GC_Owner], 0
	jne	PES_Wait_Crit_Free
	cmp	[ebx.CB_Priority], Critical_Section_Boost
	jae	SHORT PES_Wait_Crit_Free

;
;   It's OK to call the event procedure right now.  Suck out the appropriate
;   data from the node, cancel the time-out, and free the node.
;
PES_Call_Now:
	mov	eax, edx
	push	[eax.PEN_Boost_Value]
	mov	ecx, [eax.PEN_Flags]
	mov	edx, [eax.PEN_Ref_Data]
	mov	edi, [eax.PEN_Proc_Addr]

	mov	esi, [eax.PEN_Time_Out]
	VMMcall Cancel_Time_Out

	mov	esi, [ebx.CB_Pri_Event_List]
	pushfd
	cli
	VMMcall List_Remove
	VMMcall List_Deallocate
	popfd

;
;   Now call the event call-back and cancel the priority boost if necessary.
;
	TestReg ecx, PEF_Dont_Unboost
	jnz	SHORT PES_Dont_Unboost
	push	ebx
	clc					; Did not time-out
	call	edi
	pop	ebx
	pop	eax
	neg	eax
	jz	SHORT PES_Exit
	VMMjmp	Adjust_Exec_Priority

PES_Dont_Unboost:
	add	esp, 4
	clc					; Did not time-out
	CallRet edi

;
;   Event has been canceled.  Deallocate the event node and DON'T call
;   the call-back procedure.  Note that the VM's priority boost (if any)
;   was already un-boosted by the Cancel_Priority_VM_Event service.
;
PES_Event_Canceled:
	mov	esi, [edx.PEN_VM_Handle]
	mov	esi, [esi.CB_Pri_Event_List]
	mov	eax, edx
	pushfd
	cli
	VMMcall List_Remove
	VMMcall List_Deallocate
	popfd
PES_Exit:
	ret

;
;
;
PES_Wait_VM_Switch:
	mov	ebx, [edx.PEN_VM_Handle]
	mov	esi, OFFSET32 Priority_Event_Stub
	VMMjmp	Schedule_VM_Event

;
;
;
PES_Wait_STI:
	mov	esi, OFFSET32 Priority_Event_Stub
	VMMjmp	Call_When_VM_Ints_Enabled

;
;
;
PES_Wait_Crit_Free:
	mov	esi, OFFSET32 Priority_Event_Stub
	VMMjmp	Call_When_Not_Critical

EndProc Priority_Event_Stub


;******************************************************************************
;
;   Pri_Event_Time_Out
;
;   DESCRIPTION:
;	This procedure is called whenever a priority VM event times-out.  It
;	will make the event appear to be canceled, call the appropriate
;	call-back, and
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Pri_Event_Time_Out

IFDEF DEBUG
	TestMem [edx.PEN_Flags], <PEF_Cancel OR PEF_Async>
	jz	SHORT PETO_Looks_Good
	Debug_Out "Pri_Event_Time_Out called for event #EDX in bad state!"
PETO_Looks_Good:
ENDIF
	mov	esi, edx
	mov	[esi.PEN_Time_Out], 0		; Clear time-out handle

	SetFlag [esi.PEN_Flags], PEF_Cancel	; "Pretend" it was canceled

	push	[esi.PEN_Boost_Value]		; Save this for after call

	mov	ebx, [esi.PEN_VM_Handle]	; EBX = VM event sched for
	push	ebx

	push	ebp
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> VMs client regs

	mov	edx, [esi.PEN_Ref_Data] 	; EDX = Reference data
	stc					; Indicate timed-out
	call	[esi.PEN_Proc_Addr]		; Tell 'em the bad news

;
;   NOTE:  It is invalid to touch the node after calling the event procedure
;	   since it may have been freed (one of the other evnets was processed
;	   before returning here, causing the canceled node to be freed).
;
;   Now undo any boost associated with this event.
;
	pop	ebp				; Restore correct cli ptr
	pop	ebx				; EBX = VM event scheduled for
	pop	eax				; EAX = Priority boost
	test	eax, eax			; Q: Any boost?
	jz	SHORT PETO_Exit 		;    N: Exit
						;    Y: Must unboost
;
;   Since the Nuke_VM service uses this service to kill VMs, we need to make
;   sure that the VM handle is still valid before adjusting the boost for
;   the VM.
;
	VMMcall Validate_VM_Handle
	jc	SHORT PETO_Exit

	neg	eax
	VMMcall Adjust_Exec_Priority

PETO_Exit:
	ret

EndProc Pri_Event_Time_Out



BeginDoc
;******************************************************************************
;
;   Cancel_Priority_VM_Event
;
;   DESCRIPTION:
;	This service is used to cancel an event that was previously
;	scheduled by Call_Priority_VM_Event.  Note that once a scheduled
;	event is serviced you must not attempt to cancel that event.
;
;	NOTE:  It is valid to pass ESI = 0 to this service (it will do
;	nothing).  This is provided so that code that uses this service
;	can use 0 to indicate no event scheduled and not have to perform
;	a test every time it wishes to cancel an event.  For example:
;
;	    xor     esi, esi
;	    xchg    esi, [My_Event_Handle]
;	    VMMcall Cancel_VM_Event
;
;	will always work even if no event was scheduled.  You will also
;	need to set [My_Event_Handle] to 0 in your event procedure.
;
;	Any priority boost associated with this event will be canceled
;	EVEN IF THE PEF_DONT_UNBOOST flag was set when the event was
;	scheduled.
;
;	DO NOT USE THIS SERVICE TO CANCEL EVENTS SCHEDUELED USING THE
;	CALL_VM_EVENT OR SCHEDULE_VM_EVENT SERVICES.  You must cancel
;	normal VM events using the Cancel_VM_Event service.
;
;   ENTRY:
;	ESI = Priority event handle (0 is valid)
;
;   EXIT:
;	Event canceled, ESI contans garbage
;
;   USES:
;	Flags, ESI
;
;==============================================================================
EndDoc

BeginProc Cancel_Priority_VM_Event, Service

	test	esi, esi
	jz	SHORT Cancel_Exit

	bts	[esi.PEN_Flags], PEF_Cancel_Bit
IFDEF DEBUG
	jnc	SHORT Cancel_OK
	Debug_Out "ERROR:  Attempt to cancel priority VM event TWICE!"
	jmp	SHORT Cancel_Exit
Cancel_OK:
ELSE
	jc	SHORT Cancel_Exit
ENDIF
	TestMem [esi.PEN_Flags], PEF_Async	; Q: Has boost been done?
	jnz	SHORT Cancel_Exit		;    N: Just exit now

	push	eax

	mov	eax, esi
	mov	esi, [eax.PEN_Time_Out] 	; Get the time-out handle
	VMMcall Cancel_Time_Out 		; and nuke it
	mov	esi, eax			; Restore ESI -> Event node

	mov	eax, [esi.PEN_Boost_Value]	; EAX = Execution boost value
	test	eax, eax			; Q: Was priority boosted?
	jz	SHORT Cancel_No_Unboost 	;    N: DONE!
	push	ebx				;    Y: Remove boost
	mov	ebx, [esi.PEN_VM_Handle]
	neg	eax
	VMMcall Adjust_Exec_Priority
	pop	ebx
Cancel_No_Unboost:
	pop	eax
Cancel_Exit:
	ret

EndProc Cancel_Priority_VM_Event

VMM_CODE_ENDS

VMM_ICODE_SEG

BeginDoc
;******************************************************************************
;
;   Hook_NMI_Event
;
;   DESCRIPTION:
;	See documentation for Get_NMI_Handler_Addr for information on
;	this service.  This service must only be called during initialization.
;
;   ENTRY:
;	ESI = Address of NMI event procedure
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;==============================================================================
EndDoc

NMI_Event_Handler_Struc STRUC
NMI_Next	dd	0
NMI_Proc	dd	?
NMI_Event_Handler_Struc ENDS

VMM_DATA_SEG

NMI_Event_Handler_List	dd	0

VMM_DATA_ENDS

BeginProc Hook_NMI_Event, Service

	pushad
	cCall	_AllocateBytes, <<SIZE NMI_Event_Handler_Struc>, 0>
	test	eax, eax			; Q: Did we get the memory
	jz	SHORT HNE_Error 		;    N: Return with error status
	mov	[eax.NMI_Proc], esi		; Save procedure address
	mov	ebx, eax			; EBX = New head of hook list
	xchg	ebx, [NMI_Event_Handler_List]	; EBX = Current head pointer
	mov	[eax.NMI_Next], ebx		; Set next pointer
	popad					; Return
	ret

HNE_Error:
	Debug_Out "Could not allocate memory for NMI hook"
	VMMcall Fatal_Memory_Error

EndProc Hook_NMI_Event


VMM_ICODE_ENDS

VMM_CODE_SEG

;******************************************************************************
;		      V M M   P R I V A T E   C O D E
;******************************************************************************


;******************************************************************************
;
;   NOTE:  Process_Events has been moved to VMTrap to minimize code space
;	   by allowing short jumps.
;
;==============================================================================


;******************************************************************************
;
;   Process_NMI_Events
;
;   DESCRIPTION:
;	This code is jumped to by the Process_Events procedure in VMTRAP.ASM.
;	The Process_Events procedure has already zeroed Global_AE_Count.
;
;   ENTRY:
;	Interrupts disabled
;	EBX = Current VM handle
;	EBP -> Client register structure for Current VM
;
;   EXIT:
;	None
;
;   USES:
;	EAX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc Process_NMI_Events

	mov	esi, [NMI_Event_Handler_List]
PE_NMI_Loop:
	test	esi, esi
	jnz	SHORT PE_Next_NMI_Event
	ret

PE_Next_NMI_Event:
	push	ebx
	push	ebp
	push	[esi.NMI_Next]
	call	[esi.NMI_Proc]
	pop	esi
	pop	ebp
	pop	ebx
	jmp	PE_NMI_Loop

EndProc Process_NMI_Events


;******************************************************************************
;
;   NMI_Default_Hw_Handler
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

BeginProc Schedule_NMI_Event, PUBLIC

	inc	[Global_AE_Count]
	ret

EndProc Schedule_NMI_Event



;******************************************************************************
;
;   Event_Create_VM
;
;   DESCRIPTION:
;	This procedure is called whenever a new Virtual Machine is created.
;	It creates three event lists and saves the list handles in the VM's
;	control block.
;
;   ENTRY:
;	EBX = Handle of new Virtual Machine
;
;   EXIT:
;	If carry set then
;	    ERROR:  Out of memory
;	else
;	    VM event lists created
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Event_Create_VM, PUBLIC

	Assert_VM_Handle ebx

	pushad

	mov	eax, LF_Async			; Use async allocate/deallocate
	mov	ecx, SIZE Async_Event_Node	; ECX = Size of each node
	VMMcall List_Create			; Q: Can we make a new list
	jc	SHORT ECV_Error 		;    N: Return with error
	mov	[ebx.CB_VM_Event_List], esi	;    Y: Save list handle

	xor	eax, eax			; Syncronous alloc/dealloc only
	mov	ecx, SIZE Async_Event_Node	; This is our node size
	VMMcall List_Create			; Q: Is there enough memory?
	jc	SHORT ECV_Nuke_List_1		;    N: ERROR:	Dealloc 1st list
	mov	[ebx.CB_Int_Enable_List], esi	;    Y: Save list handle

	mov	eax, LF_Async			; Use async allocate/deallocate
	mov	ecx, SIZE Priority_Event_Node	; This is our node size
	VMMcall List_Create			; Q: Is there enough memory?
	jc	SHORT ECV_Nuke_List_2		;    N: Dealloc other lists
	mov	[ebx.CB_Pri_Event_List], esi	;    Y: Save list handle

	clc					; IT WORKED!
	popad
	ret

;
;   Could not create the lists (out of memory).  Free any allocated lists
;   and return with carry set.
;
ECV_Nuke_List_2:
	mov	esi, [ebx.CB_Int_Enable_List]
	VMMcall List_Destroy
ECV_Nuke_List_1:
	mov	esi, [ebx.CB_VM_Event_List]
	VMMcall List_Destroy
ECV_Error:
	stc					; It didn't work!
	popad
	ret

EndProc Event_Create_VM


;******************************************************************************
;
;   Event_Destroy_VM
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

BeginProc Event_Destroy_VM, PUBLIC

	Assert_VM_Handle ebx

	push	esi

	mov	esi, [ebx.CB_VM_Event_List]
	VMMcall List_Destroy
	mov	esi, [ebx.CB_Int_Enable_List]
	VMMcall List_Destroy
	mov	esi, [ebx.CB_Pri_Event_List]
	VMMcall List_Destroy


	pop	esi
	ret

EndProc Event_Destroy_VM



;******************************************************************************
;			D E B U G G I N G   C O D E
;******************************************************************************

IFDEF DEBUG

;******************************************************************************
;
;   Dump_Events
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

BeginProc Dump_Events, PUBLIC

	xor	ecx, ecx
	mov	ax, [Global_AE_Count]
	Trace_Out "GLOBAL EVENT LIST (#AX pending)"
	call	Blank_Line

	mov	esi, [Global_Event_List]	; List to scan
	call	Dump_Event_List
	jc	SHORT DE_Exit

	VMMcall Get_Sys_VM_Handle

DE_VM_Loop:
	call	Blank_Line
	jc	SHORT DE_Exit
	mov	ax, [ebx.CB_AE_Count]
	Trace_Out "EVENT LIST FOR VM #EBX (#AX pending)"
	call	New_Line
	jc	SHORT DE_Exit
	mov	esi, [ebx.CB_VM_Event_List]
	call	Dump_Event_List
	jc	SHORT DE_Exit
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Sys_VM_Handle
	jne	DE_VM_Loop

DE_Exit:
	ret

EndProc Dump_Events


;==============================================================================

BeginProc Dump_Event_List


	push	eax
	push	ebx
	push	edx

	VMMcall List_Get_First			; Get next node in list
	jz	SHORT DEL_No_ESC		; If end the not a duplicate
DEL_Loop:
	mov	edx, [eax.AE_Ref_Data]
	mov	ebx, [eax.AE_Proc_Addr]
	Trace_Out "Ref data #EDX, procedure ?EBX"
	call	New_Line
	jc	SHORT DEL_Exit
	VMMcall List_Get_Next
	jnz	DEL_Loop
DEL_No_ESC:
	clc

DEL_Exit:
	pop	edx
	pop	ebx
	pop	eax
	ret

EndProc Dump_Event_List

;******************************************************************************

BeginProc Blank_Line

	Trace_Out " "
	Assumes_Fall_Through New_Line

EndProc Blank_Line

;------------------------------------------------------------------------------


BeginProc New_Line

	inc	ecx
	TestReg ecx, 1111b
	jnz	SHORT NL_Exit
	push	eax
	VMMcall In_Debug_Chr
	pop	eax
	jnz	SHORT NL_Exit
	stc
	ret

NL_Exit:
	clc
	ret

EndProc New_Line


ENDIF



VMM_CODE_ENDS




	END
