PAGE 58,132
;******************************************************************************
TITLE TIMESLIC.ASM - Time slice scheduler
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	TIMESLIC.ASM - Time slice scheduler
;
;   Version:	3.0
;
;   Date:	17-May-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   17-May-1988 RAL Original
;   09-Aug-1988 RAL Actually assembles
;   11-Aug-1988 RAL Bug fixes
;   22-Aug-1988 RAL 2.0 -- Percentage scheduling
;   23-Aug-1988 RAL Fixed the heap manager
;   04-Oct-1988 RAL Exclusive/Background support
;   20-Oct-1988 RAL Apps can't eat too much time by using Begin/End Crit
;   31-Oct-1988 RAL Fix for previous "feature"
;   19-Nov-1988 RAL Version 3.0 -- Got rid of heap
;   20-Nov-1988 RAL Documentation and cleanup
;   29-Nov-1988 RAL More cleanup and documentation
;   30-Nov-1988 RAL Better release of background time
;   01-Dec-1988 RAL Debugging info
;   02-Dec-1988 RAL Fixed overflow bug
;   30-Dec-1988 MDW Documentation
;   18-Jan-1989 RAL Suspend/Resume non-runable VMs
;   22-Feb-1989 RAL Correct documentation
;   28-Feb-1989 RAL Cleaned up suspend/resume code
;   28-Feb-1989 RAL Fix so will un-suspend background VMs
;   05-Mar-1989 RAL 10000 priority is SUPER DUPER forground
;   20-Apr-1989 RAL High_Pri_Background works
;   19-May-1989 RAL Documentation for High_Pri_Background
;   07-Aug-1989 RAL Exclusive/Pri 10000 don't stop High_Pri_Bkgd + Call VTD
;		    to adjust interrupt period. + better debug code.
;   14-Aug-1989 RAL Allow exclusive window & Fix pri 10000+high pri background
;   22-Aug-1989 RAL Never schedule suspended VMs
;   13-Nov-1989 RAL Call_When_Idle service + Bug fixes
;
;==============================================================================


	.386p

.XLIST
	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc
	INCLUDE VTD.Inc
	INCLUDE Shell.Inc
	INCLUDE ListMacs.Inc
	INCLUDE OptTest.Inc
.LIST

BeginDoc
;******************************************************************************
;
;		    T I M E - S L I C E   S C H E D U L E R
;
;   The Windows/386 time-slice scheduler is the preemptive multi-tasking
;   portion of the scheduler.  It relys on time-slice priorities and
;   flags to determine how much CPU time should be allocated to various
;   virtual machines.
;
;   Every VM has a forground and a background time-slice priority.  These
;   should be distinguished from a VM's EXECUTION priority.  A VM with the
;   largest execution priority will run, preventing other VMs from executing.
;   The VM with the largest time-slice priority will run more often than
;   other VMs but it will not necessairly prevent other VMs from executing.
;
;   There are three flags that effect the way the time-slicer schedules virtual
;   machines:  VMStat_Exclusive, VMStat_Background and VMStat_High_Pri_Back-
;   ground.  These flags are saved in the CB_VM_Status field of each VM's
;   control block.  You may examine these flags but you must never modify them
;   directly.  To change any of the flags you must call the Set_Time_Slice_-
;   Priority service.
;
;   If a VM that has the VMStat_Exclusive bit is set is assigned the
;   execution focus then it will become the only VM that is allowed to
;   run.  In this case, forground and background priorities are meaningless
;   since the VM is using 100% of the CPU time.  The Release_Time_Slice service
;   has no effect on an exclusive virtual machine.  High priority background
;   VMs will not run when an exclusive VM has the execution focus.
;
;   If the focus VM is NOT exclusive then any VM that has the VMStat_Background
;   flag set will be allowed to run based on their background time-slice
;   priority.  The focus VM will be scheduled based on it's forground time-
;   slice priority.
;
;   For this scheduler a higher priority indicates that the VM should get
;   MORE CPU time.  The larger the priority the faster the VM will run.
;
;   The algorithm used to allocate time determines the percentage of CPU
;   time each VM should get based on their percentage of the total of all
;   the time-slice priorities.	For example, assume the following VMs exist:
;
;	VM	Fgd Pri     Back Pri	Flags
;	1	  100	       50	Exclusive, Background
;	2	  100	       50	Background
;	3	   50	       25	(none -- forground, non-exclusive)
;	4	  250	       75	Background
;
;   If the execution focus is set to VM 1 then it will use 100% of the CPU
;   since it is has the "exclusive" flag set.  If the execution focus is
;   set to VM 2 then VMs 1, 2, and 4 will run.	VM 3 would not be scheduled
;   since it does not have the "background" flag set.  To determine how
;   much time each VM should be allocated the time-slicer first sums all
;   of the VM's priorities and then calculates the percentage of CPU time
;   each VM should receive as follows:
;
;	    VM 2 forground pri	= 100 / 225 * 100 = 45% of CPU
;	    VM 1 background pri =  50 / 225 * 100 = 22% of CPU
;	    VM 4 background pri =  75 / 225 * 100 = 33% of CPU
;				-----
;			  Total   225
;
;   Note that a forground priority of 10,000 (the maximum allowed) is special.
;   When a VM with priority 10,000 is the execution focus VM, only high
;   priority background VM's will run unless the focus VM explicitly releases
;   it's time-slice.  This is different from an exclusive VM since other VMs
;   CAN run if the focus gives up it's time.
;
;   When a VM has the VMStat_High_Pri_Back flag set it will execute in the
;   background even if the current focus VM has a priority of 10,000 or is
;   exclusive.
;
;******************************************************************************
EndDoc



;******************************************************************************
;			       E Q U A T E S
;******************************************************************************

;
;   Equates for default time-slice length and system VM priority
;
Def_Time_Slice_Len  EQU 20			; 20 ms time-slice
Def_Sys_VM_Priority EQU 100			; Time-slice pri 100 for sys VM
Def_Unlock_Reserve  EQU 40			; 40K unlocked minimum

Min_Priority	    EQU 1
Max_Priority	    EQU 10000


;==============================================================================

;
;   These strings are located in VMMMsg.Asm so they can be changed for other
;   countries.
;
VMM_IDATA_SEG
	EXTRN Def_Unlock_String:BYTE
	EXTRN Time_Slice_String:BYTE
	EXTRN Sys_VM_Priority_String:BYTE
VMM_IDATA_ENDS



;------------------------------------------------------------------------------

VMM_DATA_SEG
	EXTRN TS_Force_Excl_Msg:BYTE
	EXTRN TS_Force_Sys_VM_Msg:BYTE
	EXTRN TS_Sys_Excl_Msg:BYTE
	EXTRN TS_Sys_Reset_Bkgd_Msg:BYTE


TS_Sched_Count		dd	1		; 1 VM running at init time
TS_Total_Pri		dd	0		; Total of all priorities

TS_Focus_VM		dd	?
TS_Cur_Sched_VM 	dd	?
TS_Set_Focus_Error	dd	0		; Pointer to set focus err msg
TS_Orig_Target_Focus	dd	?

TS_Time_Slice_Size	dd	?


TS_Time_Out_Handle	dd	0


TS_Idle_VM_Count	dd	0

TS_Idle_List		dd	?

TS_Min_Unlock		dd	?



RTSC_State		dd	0		; Must be dword so bts/btr work
RTSCF_Busy_Bit		EQU	0
RTSCF_Start_Again_Bit	EQU	1

TS_Cur_Timer_Speed	dd	0
TS_Event_Sched		db	0
TS_WUE_Scheduled	db	False

VMM_DATA_ENDS



Idle_Call_Back_Struc STRUC
ICBS_Proc	dd	?
Idle_Call_Back_Struc ENDS



;******************************************************************************
;			       M A C R O S
;******************************************************************************

;******************************************************************************
;
;   TS_Cancel_Time_Out (MACRO)
;
;   DESCRIPTION:
;	Cancels the time-slice time-out if one is scheduled.
;
;   ENTRY:
;	(No parameters)
;
;   EXIT:
;	ESI trashed, Time-out canceled
;
;   USES:
;	ESI, Flags
;
;==============================================================================

TS_Cancel_Time_Out MACRO

	xor	esi, esi
	xchg	esi, [TS_Time_Out_Handle]
	VMMcall Cancel_Time_Out

	ENDM



VMM_ICODE_SEG
;******************************************************************************
;				 C O D E
;******************************************************************************

;******************************************************************************
;
;   Time_Slice_Critical_Init
;
;   DESCRIPTION:
;	This procedure sets the execution focus to the system VM so that
;	devices can call Get_Execution_Focus during initialization.
;
;   ENTRY:
;	(None)
;
;   EXIT:
;	None
;
;   USES:
;	EBX = Sys_VM_Handle on exit
;
;==============================================================================

BeginProc Time_Slice_Critical_Init, PUBLIC

	mov	ebx, [Sys_VM_Handle]
	mov	[TS_Focus_VM], ebx

	mov	eax, LF_Alloc_Error
	mov	ecx, SIZE Idle_Call_Back_Struc
	VMMcall List_Create
	mov	[TS_Idle_List], esi

	ret

EndProc Time_Slice_Critical_Init


;******************************************************************************
;
;   Time_Slice_Init
;
;   DESCRIPTION:
;	This procedure sets the default time-slice size and system VM
;	priorities.
;
;   ENTRY:
;	(No parameters)
;
;   EXIT:
;	(No results)
;
;   USES:
;	Flags
;
;==============================================================================

BeginMsg
;******************************************************************************
;
;   There are two System.Ini parameters for the time-slice scheduler.
;   They are:
;
;	WinTimeSlice=[Fgd Pri] {,[Bkgd Pri]}
;	MinTimeSlice=[# Ms per time-slice]
;
;   The WinTimeSlice entry is used to set the initial values of the
;   system VM's forground and background priorities.  If the background
;   priority is ommitted then it will be set to 1/2 of the forground priority.
;   The default values are 100 and 50.
;
;   The MinTimeSlice parameter determines the scheduling granularity.  By
;   default, VMs will be rescheduled every 20 milliseconds.
;
;==============================================================================
EndMsg

BeginProc Time_Slice_Init, PUBLIC

	pushad

;
;   Get minimum unlock reserve from System.Ini
;
	mov	eax, Def_Unlock_Reserve
	xor	esi, esi			; Get from WIN386 section
	mov	edi, OFFSET32 Def_Unlock_String ; Look for this string
	VMMCall Get_Profile_Decimal_Int 	; Get Win.Ini entry (if any)
	add	eax, 3
	shr	eax, 2
	mov	[TS_Min_Unlock], eax

;
;   Get time slice size from System.Ini
;
	mov	eax, Def_Time_Slice_Len 	; Default time-slice size
TS_Init_Use_Timer_Freq:
	xor	esi, esi			; Get from WIN386 section
	mov	edi, OFFSET32 Time_Slice_String ; Look for this string
	VMMCall Get_Profile_Decimal_Int 	; Get Win.Ini entry (if any)
	test	eax, eax			; Q: Zero time slice?
	jz	SHORT TS_Init_Use_Default	;    Y: Use the default
	cmp	eax, 100000			; Q: Longer than 10 seconds?
	jbe	SHORT TS_Init_Set_Time_Slice	;    N: OK -- Use it
TS_Init_Use_Default:
	Debug_Out "WARNING: Time slice set to #EAX!  Using default value"
	mov	eax, Def_Time_Slice_Len
TS_Init_Set_Time_Slice:
	mov	[TS_Time_Slice_Size], eax	; Save it for use later

;
;   Get the priority for the system VM
;
	xor	esi, esi			; Use WIN386 section
	mov	edi,OFFSET32 Sys_VM_Priority_String;Find this string
	VMMCall Get_Profile_String		; Q: Is string there?
	jc	SHORT TS_Init_Use_Def_Pri	;    N: Use defaults
						;    Y: EDX -> String
	VMMcall Convert_Decimal_String		; EAX = Value of converted str
	test	ax, ax				; Q: Valid string? (non-zero)
	jz	SHORT TS_Init_Use_Def_Pri	;    N: Use defaults

	mov	ecx, eax			; Assume that background pri
	shr	ecx, 1				; is 1/2 of forground
TS_Init_Find_Background:
	cmp	BYTE PTR [edx], 0		; Q: End of string (null term)?
	je	SHORT TS_Init_Validate_Background ;  Y: Use ECX (1/2 EAX)
	inc	edx				;    N: Skip this char
	push	eax				; Save fgd priority
	VMMcall Convert_Decimal_String		; EAX = Value of string
	test	eax, eax			; Q: Is it a valid number?
	jz	SHORT TS_Init_Try_Again 	;    N: Keep looking
	mov	ecx, eax			;    Y: The background pri!
TS_Init_Try_Again:
	pop	eax				; Restore fgd priority
	jz	TS_Init_Find_Background 	; If bkdg not found keep trying

TS_Init_Validate_Background:
	test	ecx, ecx			; Q: 0 background priority?
	jnz	SHORT TS_Init_Set_Pri		;    N: Use user specified pri
	inc	ecx				;    Y: Set it to 1
	jmp	SHORT TS_Init_Set_Pri

;
;   Use the default values
;
TS_Init_Use_Def_Pri:
	mov	eax, Def_Sys_VM_Priority	; Default forground
	mov	ecx, Def_Sys_VM_Priority / 2	; Default background

;
;   At this point AX contains the forground priority and CX contains the
;   background priority for the system VM.
;
TS_Init_Set_Pri:
	mov	ebx, [Sys_VM_Handle]
	mov	[ebx.CB_TS_Fgd_Priority], ax
	mov	[ebx.CB_TS_Bkgd_Priority], cx

;
;   Initialize the system VM state
;
	mov	eax, Cur_Run_VM_Boost		; Priority boost for TS_Focus
	VMMCall Adjust_Exec_Priority		; Boost the system VM's pri

	mov	[TS_Cur_Sched_VM], ebx		; System VM scheduled
	mov	[TS_Focus_VM], ebx		; It is the focus VM too

	popad
	ret

EndProc Time_Slice_Init


VMM_ICODE_ENDS

VMM_CODE_SEG

;******************************************************************************
;			      S E R V I C E S
;******************************************************************************


BeginDoc
;******************************************************************************
;
;   Get_Time_Slice_Priority
;
;   DESCRIPTION:
;	This service returns the time-slice execution flags the forground
;	and background priorities, and the percent of CPU usage for a specified
;	VM.  Note that the percent of CPU time returned indicates the amount
;	of time the VM is allowed to run but this number will not reflect the
;	actual amount of CPU time if any VM releases it's time slice since
;	other VMs will be allowed to execute during that VM's time-slice.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	EAX = Flags (Appropriate flags from CB_VM_Status control block field)
;		  VMStat_Exclusive
;		  VMStat_Background
;		  VMStat_High_Pri_Back
;	ECX = Forground time-slice priority (high word 0)
;	EDX = Background time-slice priority (high word 0)
;	ESI = % of total CPU time used by VM
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Get_Time_Slice_Priority, Service

Get_Pri_Debug:					; USED INTERNALLY FOR DEBUG DUMP
	Assert_VM_Handle ebx

	mov	esi, 100			; Assume only focus (100% CPU)
	cmp	[TS_Sched_Count], 1		; Q: Is there only 1 VM sched?
	je	SHORT GTSP_Only_One		;    Y: Return it's status
						;    N: Calculate % of CPU
	call	TS_Get_Adjusted_Priority	; ECX = Priority of VM
	cmp	ecx, Max_Priority
	je	SHORT GTSP_Return_Info		; Return 100% (in ESI already)
	mov	eax, ecx			; So does EAX
	imul	eax, esi			; EAX = Priority * 100
	xor	edx, edx			; Zero high dword for divide
	idiv	[TS_Total_Pri]			; EAX = Pri / TotalPri * 100
	mov	esi, eax			; ESI = % of CPU time for VM

GTSP_Return_Info:
	mov	eax, [ebx.CB_VM_Status] 	; Return exec status in EAX
	and	eax, VMStat_Exclusive OR VMStat_Background OR VMStat_High_Pri_Back
	movzx	ecx, [ebx.CB_TS_Fgd_Priority]	; CX = Forground pri
	movzx	edx, [ebx.CB_TS_Bkgd_Priority]	; BX = Background pri

	ret


GTSP_Only_One:
	cmp	ebx, [TS_Focus_VM]		; Q: Is this the focus VM?
	je	SHORT GTSP_Return_Info
	xor	esi, esi
	jmp	SHORT GTSP_Return_Info

EndProc Get_Time_Slice_Priority


BeginDoc
;******************************************************************************
;
;   Set_Time_Slice_Priority
;
;   DESCRIPTION:
;	This service sets the time-slice execution flags, and the forground
;	and background priorities for a specified VM.
;
;	To change part of a VM's time-slice priority status, first call
;	Get_Time_Slice_Priority, then change only the values you are interested
;	in, and call this service.  For example, to set a VM into background
;	mode you would do the following:
;
;		mov	ebx, [Handle_Of_VM_To_Change]
;		VMMcall Get_Time_Slice_Priority
;		or	eax, VMStat_Background
;		VMMcall Set_Time_Slice_Priority
;
;   ENTRY:
;	EAX = Flags
;		  VMStat_Exclusive
;		  VMStat_Background
;		  VMStat_High_Pri_Back
;	EBX = VM handle
;	ECX = Forground priority (high word must be 0)
;	EDX = Background priority (high word must be 0)
;
;   EXIT:
;	If carry set then
;	    ERROR:  Could not change priority / flags for VM
;	else
;	    Priority and flags changed
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Set_Time_Slice_Priority, Service

	Assert_VM_Handle ebx

	test	ecx, ecx
	jz	SHORT STSP_Error
	test	edx, edx
	jz	SHORT STSP_Error
	cmp	ecx, Max_Priority
	ja	SHORT STSP_Error
	cmp	edx, Max_Priority
	ja	SHORT STSP_Error

	pushad
	and	eax, VMStat_Exclusive OR VMStat_Background OR VMStat_High_Pri_Back
	and	[ebx.CB_VM_Status], NOT (VMStat_Exclusive OR VMStat_Background OR VMStat_High_Pri_Back)
	or	[ebx.CB_VM_Status], eax
	mov	[ebx.CB_TS_Fgd_Priority], cx
	mov	[ebx.CB_TS_Bkgd_Priority], dx
	call	Reset_Time_Slice_Counts
	popad
	clc
	ret

STSP_Error:
	Debug_Out "ERROR:  Attempt to set priority of VM #EBX to silly value."
	stc
	ret

EndProc Set_Time_Slice_Priority


BeginDoc
;******************************************************************************
;
;   Get_Execution_Focus
;
;   DESCRIPTION:
;	This service returns the handle of the VM that is the "focus" or
;	forground VM.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EBX = Handle of VM with execution focus
;
;   USES:
;	EBX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_Execution_Focus, Async_Service

	mov	ebx, [TS_Focus_VM]
	ret

EndProc Get_Execution_Focus


BeginDoc
;******************************************************************************
;
;   Set_Execution_Focus
;
;   DESCRIPTION:
;	This service changes the time-slice exection focus to the specified
;	virtual machine.  The focus VM executes with it's forground priority.
;	If the VMStat_Exclusive flag is set then it will be the only VM
;	scheduled.  Otherwise, background VMs will be allowed to run.  All
;	VM's except the focus VM, background VMs and the system VM will be
;	suspended.
;
;	This service must only be called in the system VM or when the
;	new focus is the same as the current VM (EBX = Cur_VM_Handle).
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	If carry set then
;	    ERROR:  Could not set focus
;	else
;	    Focus set successfully
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Set_Execution_Focus, Service

	Assert_VM_Handle ebx

	cmp	ebx, [Cur_VM_Handle]
	je	SHORT SEF_Valid
	push	eax
	mov	eax, [Sys_VM_Handle]
	cmp	eax, [Cur_VM_Handle]
	pop	eax
	je	SHORT SEF_Valid
	Debug_Out "Set execution focus failed attempt to set focus to VM #EBX"
	stc
	ret

SEF_Valid:
	mov	[TS_Focus_VM], ebx
	call	Reset_Time_Slice_Counts
	clc
	ret

EndProc Set_Execution_Focus


BeginDoc
;******************************************************************************
;
;   Get_Time_Slice_Granularity
;
;   DESCRIPTION:
;	This service returns the current time-slice granularity in EAX.
;	The value returned is the minimum number of milliseconds a VM
;	will be allowed to run before being rescheduled.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX = Minimum time-slice size in miliseconds
;
;   USES:
;	EAX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_Time_Slice_Granularity, Service

	mov	eax, [TS_Time_Slice_Size]
	ret

EndProc Get_Time_Slice_Granularity


BeginDoc
;******************************************************************************
;
;   Set_Time_Slice_Granularity
;
;   DESCRIPTION:
;	This service is used to change the minimum amount of time the time-
;	slice scheduler will allocate to a VM.	Smaller values will make
;	multi-tasking appear smoother but will increase overhead due to
;	the large number of task switches required.  Larger values will
;	allow more time for the VMs to execute but may make execution look
;	jerky to the user.
;
;   ENTRY:
;	EAX = Minimum time-slice size in miliseconds
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Set_Time_Slice_Granularity, Service

	test	eax, eax
	jz	SHORT STSG_Invalid
	cmp	eax, 10000
	jg	SHORT STSG_Invalid
	mov	[TS_Time_Slice_Size], eax
IFDEF DEBUG
	ret
STSG_Invalid:
	Debug_Out "Silly value of #EAX passed to Set_Time_Slice_Granularity ignored!"
	ret
ELSE
STSG_Invalid:
ENDIF
	ret

EndProc Set_Time_Slice_Granularity


BeginDoc
;******************************************************************************
;
;   Get_Time_Slice_Info
;
;   DESCRIPTION:
;     This service returns information about the number of virtual machines
;     currently scheduled by the time-slicer and the number of VMs that are
;     idle.
;
;     This service can be called at interrupt time.
;
;   ENTRY:
;     None
;
;   EXIT:
;     EAX = Number of VMs scheduled
;     EBX = Handle of VM currently scheduled
;     ECX = Number of scheduled VMs that are currently idle
;
;   USES:
;
;==============================================================================
EndDoc

BeginProc Get_Time_Slice_Info, Async_Service

	mov	eax, [TS_Sched_Count]
	mov	ebx, [TS_Cur_Sched_VM]
	mov	ecx, [TS_Idle_VM_Count]
	ret

EndProc Get_Time_Slice_Info


BeginDoc
;******************************************************************************
;
;   Call_When_Idle
;
;   DESCRIPTION:
;	This service is used by devices that want to perform background
;	operations with the system is "idle".  For example, this service
;	is used by the pageswap device to asynchronously write dirty pages
;	to the backing store.  Windows is considered idle when all VMs
;	have released their time-slice.  When the Windows kernel signals
;	that Windows is idle and all other VMs are idle, the idle call-back
;	procedures will be called.  Each call-back can either consume the
;	idle call or pass it on to the next idle call-back in the list.
;	Idle calls should be consumed if the device performs an operation
;	that takes a significant amount of time.  For example, if the
;	pageswap device writes a dirty page to the backing store then it
;	will consume the idle call to prevent slugish performance.
;
;   ENTRY:
;	ESI -> Procedure to call when all VMs idle
;
;   EXIT:
;	If carry clear then
;	    Call-back procedure installed
;	else
;	    Error:  Could not install call-back procedure
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	EBX = System VM Handle (current VM is always the system VM)
;	EBP -> Client register structure
;	Return with carry SET to pass the call to next handler
;	Return with carry CLEAR to "eat" the call-back and indicate Sys VM is
;	not idle.
;	Call-back procedure can modify EAX, EBX, ECX, EDX, ESI, EDI, and Flags.
;
;
;==============================================================================
EndDoc

BeginProc Call_When_Idle, Service

	pushad
	mov	edi, esi
	mov	esi, [TS_Idle_List]
	VMMcall List_Allocate
	jc	SHORT CWI_Exit
	mov	[eax.ICBS_Proc], edi
	VMMcall List_Attach
	clc
CWI_Exit:
	popad
	ret

EndProc Call_When_Idle




;******************************************************************************
;
;   Time_Slice_Sys_VM_Idle
;
;   DESCRIPTION:
;	This procedure is called when the System VM wants to release its time
;   slice.  This routine serves the additional purpose of calling a client
;   from the idle list, if all the schedule VM's are idle.  When the SysVM
;   calls this, if any other schedule VM's are not idle, then this falls
;   through to Release_Time_Slice.  However, if all the VMs are idle, then
;   this attempts to give the time slice to one of the clients from the
;   idle structure.
;
;   ENTRY:
;	EBX = System VM Handle
;	EBP -> Client register structure
;
;   EXIT:
;	none
;
;   USES:
;	All except EBP
;
;==============================================================================

BeginProc Time_Slice_Sys_VM_Idle

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	mov	eax, [TS_Idle_VM_Count]
	testmem [ebx.CB_VM_Status], VMStat_TS_Sched ; Q: In TS_Sched_Count ?
	jz	SHORT TS_SVI_Test_Idle		    ;	 N: dont inc idle count
	testmem [ebx.CB_VM_Status], VMStat_Idle     ; Q: previously idle ?
	jnz	SHORT TS_SVI_Test_Idle		    ;	 Y: dont inc idle count
	inc	eax				    ;	 N: One more idle vm
TS_SVI_Test_Idle:
	cmp	eax, [TS_Sched_Count]
	jb	SHORT TS_SVI_Release_TS

;
;   All VMs are idle
;
	VMMcall Get_VM_Exec_Time
	push	eax

	mov	esi, [TS_Idle_List]
	mov	eax, [esi.LS_Head]
	test	eax, eax
	jz	SHORT TS_SVI_Release_TS_with_Pop

TS_SVI_Call_Next:
	push	eax
	call	[eax.ICBS_Proc]
	pop	eax
	mov	ebx, [Sys_VM_Handle]
	jnc	SHORT TS_SVI_Ate_It
	Assert_Client_Ptr ebp
	mov	eax, [eax.LN_Next]
	test	eax, eax
	jnz	SHORT TS_SVI_Call_Next

	bts	[ebx.CB_VM_Status], VMStat_Idle_Bit	; Q: previously idle ?
	jc	SHORT TS_SVI_Run_Focus			;    Y: no change
	inc	[TS_Idle_VM_Count]

TS_SVI_Run_Focus:
	pop	eax
	mov	ebx, [TS_Focus_VM]
	VMMjmp	Wake_Up_VM

TS_SVI_Release_TS_with_Pop:
	pop	eax
TS_SVI_Release_TS:
	VMMjmp	Release_Time_Slice


TS_SVI_Ate_It:
	Assert_Client_Ptr ebp
	VMMcall Get_VM_Exec_Time
	pop	ecx
	sub	eax, ecx
	jz	SHORT TS_SVI_Exit
	VMMjmp	Adjust_Execution_Time

TS_SVI_Exit:
	ret

EndProc Time_Slice_Sys_VM_Idle


BeginDoc
;******************************************************************************
;
;   Release_Time_Slice
;
;   DESCRIPTION:
;	WARNING:  THIS SERVICE WILL EFFECTIVELY SUSPEND A VM UNTIL THE
;	WAKE_UP_VM SERVICE IS CALLED FOR THAT VM.  Any hardware interrupt
;	will automatically call Wake_Up_VM.
;
;	This service causes the current VM to give up any time remaining in
;	it's current time-slice and allows the next VM in the time-slice
;	queue to run.  This service should be called whenever a VM is idle
;	to allow other VMs to execute faster.  If there is only one VM in
;	the time-slice queue then this service will do nothing.
;
;	When this service is called for a background VM then it will release
;	the VM's time slice and adjust the VM's execution time by -500
;	milliseconds so that idle background VMs will take up very little
;	CPU time.  If the focus VM or a high priority background VM calls
;	this service then it will only give up it's time slice.  It's
;	execution time will not be adjusted.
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

BeginProc Release_Time_Slice, High_Freq, Service

	pushad

	mov	ebx, [Cur_VM_Handle]		; EBX = Handle of idle VM
	bts	[ebx.CB_VM_Status], VMStat_Idle_Bit
	jc	SHORT RTS_Try_Again
	inc	[TS_Idle_VM_Count]
RTS_Try_Again:
	cmp	[TS_Sched_Count], 1		; Q: Any point?
	je	SHORT RTS_Exit			;    N: Very very easy
	call	TS_Sched_Next_VM		; Schedule someone else
RTS_Exit:
	popad

	ret

EndProc Release_Time_Slice


BeginDoc
;******************************************************************************
;
;   Wake_Up_VM
;
;   DESCRIPTION:
;	This service is used to "wake up" a VM that called the Release_-
;	Time_Slice service and has the VMStat_Idle flag set.  If the specified
;	VM is not idle, this service will do nothing.
;
;   ENTRY:
;	EBX = Handle of VM begin woken up
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Wake_Up_VM, Service

	Assert_VM_Handle ebx

	push	eax
	push	ecx
	push	edx
	push	esi

	call	Time_Slice_Adjust_Exec_Time

	btr	[ebx.CB_VM_Status], VMStat_Idle_Bit
	jnc	SHORT TS_WUV_Test_Awake
	dec	[TS_Idle_VM_Count]
	jmp	SHORT TS_WUV_Sched_Again

TS_WUV_Test_Awake:
	TestMem [ebx.CB_VM_Status], VMStat_Awakening
	jz	SHORT TS_WUV_Exit

TS_WUV_Sched_Again:
	mov	edx, [TS_Focus_VM]
	cmp	eax, [edx.CB_TS_Total_Weight]
	jae	SHORT TS_WUV_Exit

	call	TS_Sched_Wake_Up_Event

TS_WUV_Exit:
	pop	esi
	pop	edx
	pop	ecx
	pop	eax
	ret

EndProc Wake_Up_VM


BeginDoc
;******************************************************************************
;
;   Adjust_Execution_Time
;
;   DESCRIPTION:
;	This service allows a device to change the amount of time a VM
;	will be allowed to execute regardless of the VM's time slice priority.
;	Ususally this service is used by devices such as the Virtual COM
;	device to temporarily boost the priority of a VM that is receiving
;	lots of interrupts.  This service can also be used to REDUCE the
;	amount of time a VM will be allowed to run by passing a negative
;	value in EAX, however, this is likely to cause starvation and is
;	discouraged.
;
;	The value specified in EAX is the number of additional (or fewer)
;	milliseconds the VM will be allowed to run.  It has the same
;	effect on all VMs regardless of their time-slice priority.  This
;	means that if a VxD calls this service with EAX = 1000 then the
;	specified VM will be allowed to run an additional second regardless
;	of it's time-slice priority.
;
;	Note that if the specified VM is not on the time-slice execution list
;	then this service will do nothing.  It will NOT force a non-runnable
;	VM to execute.	In other words, a non-background VM can not be forced
;	to run in the background by boosting it's execution time.
;
;	BE CAREFUL NOT TO ABUSE THIS SERVICE!  It can result in starvation
;	for other processes.
;
;   ENTRY:
;	EAX = + or - millisecond value to adjust execution time by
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

BeginProc Adjust_Execution_Time, High_Freq, Service

	Assert_VM_Handle ebx

	cmp	[TS_Sched_Count], 1		; Q: Only focus scheduled?
	je	SHORT AET_Exit			;    Y: Do nothing


	push	eax
	VxDcall VTD_Update_System_Clock 	; Update all execution times
	imul	eax, [ebx.CB_TS_Tick_Weight]	; EAX = Total weight to add
	sub	[ebx.CB_TS_Total_Weight], eax	; Adjust Mr. VM
	pop	eax				; Restore caller's EAX
	btr	[ebx.CB_VM_Status], VMStat_Idle_Bit
	jnc	SHORT AET_Wake_Up
	dec	[TS_Idle_VM_Count]
AET_Wake_Up:
	VMMjmp	Wake_Up_VM
AET_Exit:
	ret

EndProc Adjust_Execution_Time


;******************************************************************************
;		     L O C A L	 P R O C E D U R E S
;******************************************************************************

;******************************************************************************
;
;   Time_Slice_Create_VM
;
;   DESCRIPTION:
;	When a VM is created it is originally suspended.  It is up to the time
;	slicer to resume the VM when the exection focus changes.  Therefore,
;	this procedure sets the suspend
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Time_Slice_Create_VM

	or	[ebx.CB_VMM_Flags], TSF_Suspended
	ret

EndProc Time_Slice_Create_VM


;******************************************************************************
;
;   Time_Slice_State_Change
;
;   DESCRIPTION:
;	This procedure is called when on of the following happens:
;	    A VM is successfully created (the VM_Creating status cleared)
;	    A VM is suspended
;	    A VM is resumed
;	The main process scheduler (SCHEDULE.ASM) is the only module that
;	should ever call this procedure.
;
;	Note that the time-slicer is never informed when a VM is about to
;	be destroyed.  This is because a VM will only be destroyed when it
;	is suspended OR the VMStat_Creating status bit is set (destroyed while
;	in the process of being created).
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	(No exit parameters)
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Time_Slice_State_Change, PUBLIC

	inc	[TS_Event_Sched]
	cmp	[TS_Event_Sched], 1
	jne	SHORT TSSC_Exit

	pushad
	mov	esi, OFFSET32 TSSC_Event
	mov	eax, Low_Pri_Device_Boost
	mov	ecx, 11b
	mov	ebx, [Sys_VM_Handle]
	VMMcall Call_Priority_VM_Event
	popad

TSSC_Exit:
	ret

EndProc Time_Slice_State_Change

;------------------------------------------------------------------------------

BeginProc TSSC_Event

IFDEF DEBUG
	cmp	ebx, [Sys_VM_Handle]
	je	SHORT TSSC_E_VM_OK
	Debug_Out "STRANGE!  TSSC_Event called with non-sys VM handle (#EBX)"
TSSC_E_VM_OK:
ENDIF

	call	Reset_Time_Slice_Counts
	dec	[TS_Event_Sched]
	jnz	SHORT TSSC_Event
	ret

EndProc TSSC_Event


;******************************************************************************
;
;   Reset_Time_Slice_Counts
;
;   DESCRIPTION:
;
;   ENTRY:
;	none
;
;   EXIT:
;	none
;
;   USES:
;	Flags
;
;==============================================================================


BeginProc Reset_Time_Slice_Counts

	bts	[RTSC_State], RTSCF_Busy_Bit
	jnc	SHORT RTSC_Not_Reentered
	bts	[RTSC_State], RTSCF_Start_Again_Bit
	ret

RTSC_Not_Reentered:
	pushad
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	TS_Cancel_Time_Out			; Uses ESI!

	mov	[TS_Set_Focus_Error], 0
	mov	ebx, [TS_Focus_VM]
	mov	[TS_Orig_Target_Focus], ebx

RTSC_Start_Again:
;
;   Initialize some stuff
;
	xor	eax, eax
	mov	[TS_Sched_Count], 1
	mov	[TS_Idle_VM_Count], eax
	mov	ebx, [TS_Focus_VM]		; EBX = Current focus
	movzx	ecx, [ebx.CB_TS_Fgd_Priority]
	mov	[TS_Total_Pri], ecx
	mov	[ebx.CB_TS_Next_VM], eax

;
;   Loop through list to find total priority for all VMs
;
	mov	eax, ebx			; EAX = Focus VM handle

RTSC_Total_Pri:
	and	[ebx.CB_VM_Status], NOT (VMStat_Idle OR VMStat_TS_Sched)
	mov	[ebx.CB_TS_Tick_Weight], 0	; Zero every VM's tick weight
	VMMcall Get_Next_VM_Handle		; EBX = Next VM in list
	cmp	ebx, eax			; Q: Is this the focus VM?
	je	SHORT RTSC_Calc_Weights 	;    Y: Done with this loop
						;    N: See if this VM will run
	call	TS_Get_Adjusted_Priority	; ECX = Priority for this VM
	jecxz	RTSC_Suspend			; If 0 then try next VM

	add	[TS_Total_Pri], ecx		; Else add to total priority
	inc	[TS_Sched_Count]		; and inc schedule count
	mov	ecx, ebx			; ECX -> New sched VM too
	xchg	ecx, [eax.CB_TS_Next_VM]	; Set new next ptr, get old
	mov	[ebx.CB_TS_Next_VM], ecx	; Slap the sucker in the list

	jmp	RTSC_Total_Pri

RTSC_Suspend:
	call	TS_Suspend
	btr	[RTSC_State], RTSCF_Start_Again_Bit
	jc	RTSC_Start_Again
	jmp	RTSC_Total_Pri

;
;   Have the total priorities.	Now calculate tick weights for each VM in list.
;
RTSC_Calc_Weights:
	cmp	[TS_Sched_Count], 1		; Q: Only 1 VM scheduled?
	je	SHORT RTSC_Sched_Focus_Only	;    Y: Just run the focus VM
						;    N: Loop through the list
	mov	ebx, [TS_Focus_VM]		; EBX = Focus VM handle
RTSC_Weight_Loop:
	call	TS_Resume			; Q: Can we resume this VM?
	jc	RTSC_Panic			;    N: Make user very unhappy
	btr	[RTSC_State], RTSCF_Start_Again_Bit
	jc	RTSC_Start_Again

	call	TS_Get_Adjusted_Priority	; ECX = Priority
	mov	eax, [TS_Total_Pri]		; EAX = Total of all VM pris
	shl	eax, 4				; Multiply by 16 for better res
	xor	edx, edx			; Zero high dword for divide
	idiv	ecx				; Weight = Whole / Part
	mov	[ebx.CB_TS_Tick_Weight], eax	; Remember this
	mov	eax, [ebx.CB_VM_Exec_Time]	; EAX = This VM's current time
	mov	[ebx.CB_TS_Last_Exec_Time], eax ; Set the base
	mov	[ebx.CB_TS_Total_Weight], 0	; Reset total weight too

	mov	ebx, [ebx.CB_TS_Next_VM]	; EBX -> Next scheduled VM
	test	ebx, ebx			; Q: Any more VMs?
	jnz	RTSC_Weight_Loop		;    Y: Keep looping
						;    N: Start doing things

	mov	ebx, [Sys_VM_Handle]
	bts	[ebx.CB_VM_Status], VMStat_TS_Sched_Bit
	jc	SHORT RTSC_Set_Timer_Speed
	inc	[TS_Sched_Count]

RTSC_Set_Timer_Speed:
	mov	eax, [TS_Time_Slice_Size]
	call	TS_Set_Timer_Period		; Knock off any timer boost

	call	TS_Sched_Next_VM		; Schedule an appropriate VM

	jmp	RTSC_Exit


;
;   Run only the focus VM.
;
RTSC_Sched_Focus_Only:
	xor	eax, eax
	call	TS_Set_Timer_Period
	mov	[TS_Sched_Count], 1		; Only 1 VM is scheduled
	mov	ebx, [TS_Focus_VM]		; It is the current TS_Focus
RTSC_Suspend_Loop:
	VMMcall Get_Next_VM_Handle
	cmp	ebx, [TS_Focus_VM]
	je	SHORT RTSC_Sched_Focus
	call	TS_Suspend
	btr	[RTSC_State], RTSCF_Start_Again_Bit
	jc	RTSC_Start_Again
	jmp	RTSC_Suspend_Loop

RTSC_Sched_Focus:
	call	TS_Resume
	jc	RTSC_Really_Panic
	btr	[RTSC_State], RTSCF_Start_Again_Bit
	jc	RTSC_Start_Again

	cmp	ebx, [Sys_VM_Handle]
	je	SHORT RTSC_Run_Focus_Now
	TestMem [ebx.CB_VM_Status], VMStat_Exclusive
	jnz	SHORT RTSC_Run_Focus_Now
	mov	ebx, [Sys_VM_Handle]
	or	[ebx.CB_VM_Status], VMStat_TS_Sched
	inc	[TS_Sched_Count]
	mov	ebx, [TS_Focus_VM]

RTSC_Run_Focus_Now:
	call	TS_Sched_This_VM		; Run this guy

RTSC_Exit:
	mov	ecx, [TS_Set_Focus_Error]
	jecxz	SHORT RTSC_Done

	mov	ebx, [TS_Orig_Target_Focus]
	mov	eax, MB_OK + MB_ICONEXCLAMATION + MB_ASAP + MB_SYSTEMMODAL
	xor	edi, edi
	xor	esi, esi
	VxDcall Shell_Message

RTSC_Done:
	btr	[RTSC_State], RTSCF_Busy_Bit	; Not busy any more
	VMMcall End_Critical_Section		; We're outta here
	popad
	ret

;
;   OOOOPPPPSS!  Can't resume a VM.  Make the focus exclusive and
;   try again.
;
RTSC_Panic:
	cmp	[TS_Sched_Count], 2
	jb	SHORT RTSC_Really_Panic
	ja	SHORT RTSC_Try_Exclusive
	mov	ebx, [Sys_VM_Handle]
	call	TS_Get_Adjusted_Priority	; Q: Is sys VM one of these?
	jecxz	SHORT RTSC_Try_Exclusive	;    N: Force focus exclusive
	jmp	SHORT RTSC_Really_Panic 	;    Y: Can't resume focus!

;
;   Not enough memory to run all the scheduled programs.  Force the focus
;   exclusive.	Note that this uses the standard services so that any VxD
;   that hooks the services will see the state changes.  However, even if
;   a VxD attempts to fail the change to an exclusive VM we will ignore
;   the failure and force the VM exclusive anyway.
;
RTSC_Try_Exclusive:
	Trace_Out "Force focus exclusive due to lack of memory!"
	mov	ebx, [TS_Focus_VM]
	VMMcall Get_Time_Slice_Priority 	; Get the current state
	or	eax, VMStat_Exclusive		; Set exclusive bit
	VMMcall Set_Time_Slice_Priority 	; Set the state and even if the
						; call fails, SET EXLUSIVE BIT!
	or	[ebx.CB_VM_Status], VMStat_Exclusive
	mov	[TS_Set_Focus_Error], OFFSET32 TS_Force_Excl_Msg
	jmp	RTSC_Start_Again

;
;   OH NO!  We can't even run ONE VM.  Set the focus to the system VM
;   and put up a nasty message.
;
RTSC_Really_Panic:
	Trace_Out "Can't resume focus VM in exclusive mode.  Switch to Sys VM!"
	mov	ebx, [Sys_VM_Handle]
	mov	edi, [TS_Focus_VM]		; This is the VM causing the problem
	cmp	ebx, edi
	je	SHORT RTSC_Really_Really_Panic
	mov	esi, 00000001H			; Flag VM critical, VM EDI
	xor	edx, edx
	mov	eax, Set_Device_Focus
	VMMcall System_Control
	mov	[TS_Set_Focus_Error], OFFSET32 TS_Force_Sys_VM_Msg
	jmp	RTSC_Start_Again

;
;   The system VM is the focus
;
RTSC_Really_Really_Panic:
	bts	[ebx.CB_VM_Status], VMStat_Exclusive_Bit
	jc	SHORT RTSC_RRP_Rest_High_Pri
	mov	[TS_Set_Focus_Error], OFFSET32 TS_Sys_Excl_Msg
	jmp	RTSC_Start_Again

RTSC_RRP_Rest_High_Pri:
	mov	[TS_Set_Focus_Error], OFFSET32 TS_Sys_Reset_Bkgd_Msg
RTSC_RRP_Loop:
	VMMcall Get_Next_VM_Handle
	cmp	ebx, [Sys_VM_Handle]
	je	RTSC_Start_Again
	and	[ebx.CB_VM_Status], NOT VMStat_High_Pri_Back
	jmp	SHORT RTSC_RRP_Loop

EndProc Reset_Time_Slice_Counts


;******************************************************************************
;
;   TS_Set_Timer_Period
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Desired timer period in milliseconds
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc TS_Set_Timer_Period

	pushad

	cmp	eax, [TS_Cur_Timer_Speed]
	je	SHORT TS_STP_Exit

	mov	edx, eax
	xor	eax, eax
	xchg	eax, [TS_Cur_Timer_Speed]
	test	eax, eax
	jz	SHORT TS_STP_Set_New
	VxDcall VTD_End_Min_Int_Period

TS_STP_Set_New:
	test	edx, edx
	jz	SHORT TS_STP_Exit
	VxDcall VTD_Get_Version 		; ECX = Slowest possible period
	cmp	edx, ecx
	ja	SHORT TS_STP_Exit

	mov	eax, edx
	mov	[TS_Cur_Timer_Speed], eax
	VxDcall VTD_Begin_Min_Int_Period

TS_STP_Exit:
	popad
	ret

EndProc TS_Set_Timer_Period


BeginDoc
;******************************************************************************
;
;   No_Fail_Resume_VM
;
;   DESCRIPTION:
;	This service is used to resume the execution of a VM that was
;	previously suspended by a call to Suspend_VM.  It differs from
;	the normal Resume_VM service in that it will never return an error.
;	If the virtual machine can not be resumed for some reason, the
;	scheduler will handle the error condition automatically and the
;	user will be notified of the problem.  The VM will then be resumed
;	when there is sufficient memory available.  A task switch will occur
;	to the resumed VM if it has a higher priority than the current VM.
;
;   ENTRY:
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

BeginProc No_Fail_Resume_VM, Service

	bts	[ebx.CB_VMM_Flags],TSF_Suspended_Bit; Q: Did I suspend too?
	jnc	Time_Slice_State_Change 	    ;	 N: Resume COULD fail!
	VMMjmp	Resume_VM			    ;	 Y: Can't fail since
						    ;	    it won't un-suspend

EndProc No_Fail_Resume_VM


;******************************************************************************
;
;   TS_Resume
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Handle of VM to resume
;
;   EXIT:
;	Carry set indicates error (could not resume VM)
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc TS_Resume

	pushad
	or	[ebx.CB_VM_Status], VMStat_TS_Sched
	btr	[ebx.CB_VMM_Flags], TSF_Suspended_Bit
	jnc	SHORT TSR_Exit
	VMMcall Resume_VM
	jc	SHORT TSR_Failed
	cmp	[TS_Sched_Count], 1		; Q: Schedule only this VM?
	je	SHORT TSR_Exit			;    Y: Done! (Carry is clear)
						;    N: Ensure min reserve
	VMMcall _PageGetAllocInfo, <0>		; EDX = Remaining locked pool
	cmp	edx, [TS_Min_Unlock]
	jae	SHORT TSR_Exit			; CARRY CLEAR IF ABOVE OR EQ!
	VMMcall Suspend_VM
TSR_Failed:
	and	[ebx.CB_VM_Status], NOT VMStat_TS_Sched
	or	[ebx.CB_VMM_Flags], TSF_Suspended
	stc
TSR_Exit:
	popad
	ret

EndProc TS_Resume


;******************************************************************************
;
;   TS_Suspend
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

BeginProc TS_Suspend

	and	[ebx.CB_VM_Status], NOT VMStat_TS_Sched

	cmp	ebx, [Sys_VM_Handle]
	je	SHORT TSS_Exit
	TestMem [ebx.CB_VM_Status], <(VMStat_Creating OR VMStat_Not_Executeable)>
	jnz	SHORT TSS_Exit

	bts	[ebx.CB_VMM_Flags], TSF_Suspended_Bit
	jc	SHORT TSS_Exit
	VMMcall Suspend_VM
IFDEF DEBUG
	jnc	SHORT TS_S_Worked
	Debug_Out "ERROR:  Time-slicer could not suspend VM #EBX!"
TS_S_Worked:
ENDIF
TSS_Exit:
	ret

EndProc TS_Suspend



;******************************************************************************
;
;   TS_Get_Adjusted_Priority
;
;   DESCRIPTION:
;	This procedure returns the priority of the specified VM based on
;	the TS_Focus variable and the VM's status.
;	All VM's besides the TS_Focus VM
;	will return their background priority.	The focus will return the
;	forground priority.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	ECX = 0 if VM should not be run, otherwise ECX = Priority
;
;   USES:
;	ECX, Flags
;
;==============================================================================

BeginProc TS_Get_Adjusted_Priority

	movzx	ecx, [ebx.CB_TS_Fgd_Priority]	; Assume focus
	cmp	ebx, [TS_Focus_VM]		; Q: Is it?
	je	SHORT TS_GAP_Got_Priority	;    Y: Got priority

	TestMem [ebx.CB_VM_Status], <(VMStat_Creating OR VMStat_Not_Executeable)>
	jnz	SHORT TS_GAP_Dont_Run

	TestMem [ebx.CB_VM_Status], <(VMStat_Background OR VMStat_High_Pri_Back)>
	jz	SHORT TS_GAP_Dont_Run

	mov	ecx, [TS_Focus_VM]
	TestMem [ecx.CB_VM_Status], VMStat_Exclusive
	jz	SHORT TS_GAP_Runable
	TestMem [ebx.CB_VM_Status], VMStat_High_Pri_Back
	jz	SHORT TS_GAP_Dont_Run

TS_GAP_Runable:
	movzx	ecx, [ebx.CB_TS_Bkgd_Priority]	 ; Use background pri
	jmp	SHORT TS_GAP_Got_Priority

TS_GAP_Dont_Run:
	xor	ecx, ecx

TS_GAP_Got_Priority:
	ret

EndProc TS_Get_Adjusted_Priority





;******************************************************************************
;
;   TS_Time_Out
;
;   DESCRIPTION:
;	This procedure is called when the time-slice time-out occurs.  It
;	resets the time-out handle and schedules the appropriate VM.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc TS_Time_Out, High_Freq

	Assert_Cur_VM_Handle ebx
	;;;Queue_Out "Time out for VM #EBX"
	mov	[TS_Time_Out_Handle], 0 	; Reset time-out handle

	jmp	short TS_Sched_Next_VM_No_Timeout

EndProc TS_Time_Out


;******************************************************************************
;
;   TS_Sched_Next_VM
;   TS_Sched_Next_VM_No_Timeout
;   TS_Sched_Next_VM_No_Adjust (Must have already canceled time-out)
;
;   DESCRIPTION:
;
;   ENTRY:
;	For TS_Sched_Next_VM_No_Timeout ONLY EBX = Cur_VM_Handle
;
;   EXIT:
;
;   USES:
;	EAX, EBX, ECX, ESI, Flags
;
;==============================================================================

BeginProc TS_Sched_Next_VM, High_Freq

	TS_Cancel_Time_Out			; Uses ESI
	mov	ebx, [Cur_VM_Handle]

TS_Sched_Next_VM_No_Timeout:
	Assert_Cur_VM_Handle ebx
	call	Time_Slice_Adjust_Exec_Time	; Adjust current VM's time

TS_Sched_Next_VM_No_Adjust:
	mov	ecx, [TS_Focus_VM]		; ECX = Focus VM
	movzx	esi, [ecx.CB_TS_Fgd_Priority]	; ESI = Focus priority

TS_Sched_Restart_Search:
	TestMem [ecx.CB_VM_Status], <(VMStat_Suspended OR VMStat_Blocked OR VMStat_Idle)>
	jz	SHORT TS_SNV_Found_Lower

TS_Sched_Ignore_Focus:
	mov	ebx, [Sys_VM_Handle]
	mov	eax, 7FFFFFFFh
	jmp	SHORT TS_SNV_Find_Lowest

TS_SNV_Found_Lower:
	mov	ebx, ecx			; EBX = Lowest VM so far
	mov	eax, [ebx.CB_TS_Total_Weight]	; EAX = Lowest weight so far
TS_SNV_Find_Lowest:
	mov	ecx, [ecx.CB_TS_Next_VM]	; ECX -> Next VM on list
	jecxz	TS_SNV_Have_Lowest		; Test for end of list
	TestMem [ecx.CB_VM_Status], <(VMStat_Suspended OR VMStat_Blocked)>
	%OUT MORE TESTMEMS FROM THIS POINT
	jnz	SHORT TS_SNV_Find_Lowest	; Can't run suspend VM!
	TestMem [ecx.CB_VM_Status], VMStat_Idle
	jnz	TS_SNV_Find_Lowest
	cmp	[ecx.CB_TS_Total_Weight], eax	; Q: Is this one lower
	jge	TS_SNV_Find_Lowest		;    N: Keep looking
	cmp	esi, Max_Priority		;    Y: Q: Is focus pri 10000?
	jb	TS_SNV_Found_Lower		;	   N: Use this VM
	TestMem [ecx.CB_VM_Status], VMStat_High_Pri_Back ; Y: Q: High pri bkgd?
	jnz	TS_SNV_Found_Lower		;		 Y: Use this one
	jmp	SHORT TS_SNV_Find_Lowest	;		 N: Look more

;
;   EBX = Handle of VM with lowest count.  EAX = Lowest count
;
%OUT Look at this code carefully and make sure it dosen't have a bug!
TS_SNV_Have_Lowest:
	cmp	eax, 40000000h			; Q: Overflow potential
	jl	SHORT TS_SNV_Reschedule 	;    N: Just reschedule now
						;    Y: Lower them
	cmp	eax, 7FFFFFFFh
	jne	SHORT TS_SNV_Reset_Counts

	cmp	esi, Max_Priority		; Q: Was search for max pri VM?
	jne	SHORT TS_SNV_Reschedule 	;    N: Just run system VM

	xor	esi, esi
	mov	ecx, [TS_Focus_VM]
	jmp	TS_Sched_Restart_Search

TS_SNV_Reset_Counts:
	mov	ecx, [TS_Focus_VM]		; ECX = Focus VM
TS_SNV_Reduce_Counts:
	sub	[ecx.CB_TS_Total_Weight], eax	; Reduce this VM's count
	mov	ecx, [ecx.CB_TS_Next_VM]	; ECX -> Next VM in list
	test	ecx, ecx			; Q: End of list
	jnz	TS_SNV_Reduce_Counts		;    N: loop
						;    Y: Reschedule now
;
;   At this point EBX contains the handle of the VM with the lowest count
;
TS_SNV_Reschedule:
	mov	eax, [TS_Time_Slice_Size]	; EAX = # Ms to give VM
	mov	esi, OFFSET32 TS_Time_Out	; ESI->Proc to call at time-out
	VMMCall Set_VM_Time_Out 		; Schedule the time-out
	mov	[TS_Time_Out_Handle], esi	; Save handle so can cancel it

	Assumes_Fall_Through TS_Sched_This_VM	; Schedule VM EBX

EndProc TS_Sched_Next_VM


;******************************************************************************
;
;   TS_Sched_This_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Handle of VM to schedule
;
;   EXIT:
;	Time-slice Cur_Sched_VM = EBX
;
;   USES:
;	EAX, Flags
;
;==============================================================================

BeginProc TS_Sched_This_VM

IFDEF DEBUG
	TestMem [ebx.CB_VM_Status], VMStat_Suspended
	jz	SHORT TS_STV_State_OK
	Trace_Out "Time-Slice warning.  About to schedule suspended VM!"
TS_STV_State_OK:
ENDIF

	Assert_VM_Handle ebx

	cmp	ebx, [TS_Cur_Sched_VM]		; Q: Already running this VM?
	je	SHORT TS_STV_Exit		;    Y: That was easy!
						;    N: Do some adjusting

     ;;;;   EXTRN   System_Time:DWORD
     ;;;;   Queue_Out "Schedule VM #EBX, Time #EAX", [System_Time]


	push	ebx
	mov	eax, Cur_Run_VM_Boost*2
	mov	ebx, [Cur_VM_Handle]
	VMMcall Adjust_Exec_Priority
	pop	ebx
	;;VMMcall Begin_Critical_Section	  ; Critical

	xchg	ebx, [TS_Cur_Sched_VM]		; Get old/Set new cur sched VM
	Assert_VM_Handle ebx
	mov	eax, -Cur_Run_VM_Boost		; Reduce old VM's execution
	VMMCall Adjust_Exec_Priority		; priority

	mov	ebx, [TS_Cur_Sched_VM]		; EBX = New Cur_Sche VM
	neg	eax				; Add Cur_Run_VM_Boost to this
	VMMCall Adjust_Exec_Priority		; VM's execution priority

	push	ebx
	mov	eax, -Cur_Run_VM_Boost*2
	mov	ebx, [Cur_VM_Handle]
	VMMcall Adjust_Exec_Priority
	pop	ebx
      ;;  VMMcall End_Critical_Section		  ; Reschedule OK now

TS_STV_Exit:
	ret

EndProc TS_Sched_This_VM


;******************************************************************************
;
;   Time_Slice_Adjust_Exec_Time
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Handle of VM to adjust
;
;   EXIT:
;	EAX = New total weight for VM
;
;   USES:
;	EAX, ECX, EDX, ESI, Flags
;
;==============================================================================

BeginProc Time_Slice_Adjust_Exec_Time, High_Freq, PUBLIC

	push	edi

	Assert_VM_Handle ebx

	mov	eax, [ebx.CB_VM_Exec_Time]	; EAX = Last time weight adj
	mov	edx, eax
	xchg	edx, [ebx.CB_TS_Last_Exec_Time] ; Set new/Get old time
	sub	eax, edx			; Q: Any time elapsed?
	jz	SHORT TSAET_Exit		;    N: Do nothing
						;    Y: Add time to total
	mov	edi, [ebx.CB_TS_Tick_Weight]
	imul	eax, edi			; EAX = Weighted elapsed time
	add	eax, [ebx.CB_TS_Total_Weight]

	mov	[ebx.CB_TS_Total_Weight], eax


	mov	ecx, 1
	TestMem [ebx.CB_VM_Status], VMStat_Idle ; for idle VMs
	jnz	SHORT TS_AET_Adjust_Weight
	inc	ecx				; * 2 for blocked VMs
	TestMem [ebx.CB_VM_Status], <(VMStat_Awakening OR VMStat_Blocked)>
	jnz	SHORT TS_AET_Adjust_Weight
	inc	ecx				; * 4 for all others


;
;   At this point EBX = VM to adjust, EAX = total weight, EDI = tick weight
;   ESI = Multiplier for weight delta
;
TS_AET_Adjust_Weight:
	pushad
	mov	esi, [TS_Focus_VM]
TSAET_VM_Loop:
	cmp	esi, ebx
	je	SHORT TSAET_Next_VM

	mov	edx, [esi.CB_TS_Total_Weight]
	cmp	eax, edx
	jge	SHORT TSAET_Next_VM
	cmp	edi, [esi.CB_TS_Tick_Weight]
	jae	SHORT TSAET_Adjust_Pri
	mov	edi, [esi.CB_TS_Tick_Weight]
TSAET_Adjust_Pri:
	shl	edi, cl
	imul	edi, [TS_Time_Slice_Size]
	sub	edx, edi
	cmp	eax, edx
	jge	SHORT TSAET_No_Adjust
	add	eax, edi
	mov	[esi.CB_TS_Total_Weight], eax
	mov	eax, [esp.Pushad_EAX]
TSAET_No_Adjust:
	mov	edi, [esp.Pushad_EDI]
TSAET_Next_VM:
	mov	esi, [esi.CB_TS_Next_VM]
	test	esi, esi
	jnz	TSAET_VM_Loop
	popad
TSAET_Exit:
	pop	edi
	ret

EndProc Time_Slice_Adjust_Exec_Time


;******************************************************************************
;
;   Time_Slice_Task_Switch
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;	EAX, ECX, EDX, ESI
;
;==============================================================================

BeginProc Time_Slice_Task_Switch, High_Freq

	push	ebx
	mov	ebx, [Cur_VM_Handle]
	cmp	ebx, [TS_Cur_Sched_VM]
	jne	SHORT TSTS_Adjust_Time
	TestMem [ebx.CB_VM_Status], <(VMStat_Blocked OR VMStat_Idle)>
	jz	SHORT TSTS_Adjust_Time
	call	TS_Sched_Wake_Up_Event
TSTS_Adjust_Time:
	call	Time_Slice_Adjust_Exec_Time
	pop	ebx
	ret

EndProc Time_Slice_Task_Switch


;******************************************************************************
;
;   TS_Sched_Wake_Up_Event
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

BeginProc TS_Sched_Wake_Up_Event, High_Freq

	cmp	[TS_WUE_Scheduled], True
	je	SHORT TS_SWUE_Exit
	pushfd
	cli
	mov	[TS_WUE_Scheduled], True
	mov	esi, OFFSET32 TS_Wake_Up_Event
	VMMcall Schedule_Global_Event
	popfd
TS_SWUE_Exit:
	ret

EndProc TS_Sched_Wake_Up_Event

;------------------------------------------------------------------------------

BeginProc TS_Wake_Up_Event, High_Freq

	mov	[TS_WUE_Scheduled], False
	jmp	TS_Sched_Next_VM

EndProc TS_Wake_Up_Event



;******************************************************************************
;
;   Time_Slice_Check_Block
;
;   DESCRIPTION:
;	This procedure is called by the primary scheduler whenever it is
;	about to block a VM on a semaphore.  If this procedure returns with
;	carry set then this indicates that the VM should be blocked since the
;	time slicer wants to run another VM.  If it returns with carry clear
;	then the scheduler will not remove the VM from the ready queue since
;	there is no reason to force another VM to run.
;
;   ENTRY:
;	EBX = Handle of VM about to block on semaphore
;
;   EXIT:
;	If carry set then
;	    VM should be blocked -- Other VMs will run and use time
;	else
;	    Scheduler should poll semaphore -- No other VMs need to run
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Time_Slice_Check_Block

	Assert_Cur_VM_Handle ebx

	push	ecx
	mov	ecx, [TS_Focus_VM]
TS_CB_Loop:
	cmp	ecx, ebx			; Q: VM about to block?
	je	SHORT TS_CB_Next_VM		;
	TestMem [ecx.CB_VM_Status], <(VMStat_Suspended OR VMStat_Blocked OR VMStat_Idle)>
	jz	SHORT TS_CB_Run_Somebody
TS_CB_Next_VM:
	mov	ecx, [ecx.CB_TS_Next_VM]
	test	ecx, ecx
	jnz	SHORT TS_CB_Loop
	pop	ecx
	clc
	ret

TS_CB_Run_Somebody:
	pop	ecx
	stc
	ret

EndProc Time_Slice_Check_Block



;******************************************************************************
;			D E B U G   O N L Y   C O D E
;******************************************************************************

IFDEF DEBUG

;******************************************************************************
;
;   Time_Slice_Debug_Info
;
;   DESCRIPTION:
;	This procedure dumps the current weight for every
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Time_Slice_Debug_Info, PUBLIC

	pushad

	mov	eax, [TS_Sched_Count]
	Trace_Out "# VMs scheduled = #AL"
	mov	eax, [TS_Idle_VM_Count]
	Trace_Out "# idle VMs = #AL"
	mov	ebx, [TS_Focus_VM]
	Trace_Out "Time-Slice focus VM = #EBX"
	mov	eax, [TS_Cur_Sched_VM]
	Trace_Out "Scheduled VM    = #EAX"

	Trace_Out " "

	mov	eax, [TS_Time_Slice_Size]
	Trace_Out "Time slice size = #EAX"
	mov	eax, [TS_Cur_Timer_Speed]
	Trace_Out "Timer period    = #AL"

	Trace_Out " "

	cmp	[TS_Sched_Count], 1
	ja	SHORT TS_DI_Dump_List

	Trace_Out "Only the focus VM is scheduled"
	jmp	SHORT TS_DI_Exit

TS_DI_Dump_List:
	call	TSDI_Print_VM
	call	Get_Pri_Debug
	movzx	eax, si
	VMMcall Debug_Convert_Hex_Decimal
	mov	esi, [ebx.CB_TS_Tick_Weight]
	mov	edi, [ebx.CB_TS_Total_Weight]
	Trace_Out "    Fgd=#CX, Bkgd=#DX, %CPU=#AL(dec), Tick Weight=#ESI, Total=#EDI"
	mov	ebx, [ebx.CB_TS_Next_VM]
	test	ebx, ebx
	jnz	TS_DI_Dump_List

TS_DI_Exit:
	popad
	ret

EndProc Time_Slice_Debug_Info


;******************************************************************************

BeginProc TSDI_Print_VM

	Trace_Out "#EBX", NO_EOL

	test	[ebx.CB_VM_Status], VMStat_Background
	jz	SHORT TSDI_PV_Test_Hi_Pri
	Trace_Out " background", NO_EOL

TSDI_PV_Test_Hi_Pri:
	test	[ebx.CB_VM_Status], VMStat_High_Pri_Back
	jz	SHORT TSDI_PV_Test_Excl
	Trace_Out " high-pri-bkgd", NO_EOL

TSDI_PV_Test_Excl:
	test	[ebx.CB_VM_Status], VMStat_Exclusive
	jz	SHORT TSDI_PV_Test_Susp
	Trace_Out " exclusive", NO_EOL

TSDI_PV_Test_Susp:
	test	[ebx.CB_VMM_Flags], TSF_Suspended
	jz	SHORT TSDI_PV_Test_Idle
	Trace_Out " suspended", NO_EOL

TSDI_PV_Test_Idle:
	test	[ebx.CB_VM_Status], VMStat_Idle
	jz	SHORT TSDI_PV_Exit
	Trace_Out " idle", NO_EOL

TSDI_PV_Exit:
	Trace_Out " "
	ret

EndProc TSDI_Print_VM


ENDIF


VMM_CODE_ENDS

	END
