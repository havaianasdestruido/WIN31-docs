PAGE	56,132
;******************************************************************************
TITLE	Timeout - (C) Copyright Microsoft Corporation 1987
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	Time-out utility
;
;   Version:	1.01
;
;   Date:	12/03/87
;
;   Author:	RAL
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   12/03/87  Original
;   14-Dec-1988 RAL	Faster VM time-outs / Centralized code
;   03-Dec-1989 RAL	Optimizations
;   26-Jul-1990 RAL	Fixed bug in call-back extra time value / Fixed docs
;
;==============================================================================
;
;******************************************************************************
.386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE ListMacs.Inc
	INCLUDE VTD.Inc
	.LIST


;******************************************************************************
;		S T R U C T U R E   D E C L A R A T I O N S
;******************************************************************************

Time_Out_Node STRUC

TON_Next	dd	?
TON_Prev	dd	?
TON_Delta	dd	?
TON_Proc_Addr	dd	?
TON_Ref_Data	dd	?
IFDEF DEBUG
TON_Signature	dd	?
ENDIF

Time_Out_Node ENDS

;******************************************************************************
;			    L O C A L	D A T A
;******************************************************************************

VMM_DATA_SEG

Extrn	Cur_VM_Handle:DWORD

Global_TO_Queue Time_Out_Queue <OFFSET32 Global_TO_Queue, OFFSET32 Global_TO_Queue, -1, 0>

PUBLIC System_Time
System_Time	dd	0

Time_Out_Free_List  dd	0

VMM_DATA_ENDS


page
;******************************************************************************
;	  V  M M   E X T E R N A L   S E R V I C E   P R O C E D U R E S
;******************************************************************************

VMM_ICODE_SEG

;******************************************************************************
;
;   Time_Out_Init
;
;   DESCRIPTION:
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry clear (no error possible)
;
;   USES:
;	All registers
;
;==============================================================================

BeginProc Time_Out_Init, PUBLIC

	mov	ebx, [Sys_VM_Handle]
	CallRet Time_Out_Create_VM

EndProc Time_Out_Init

VMM_ICODE_ENDS



VMM_CODE_SEG


;******************************************************************************
;
;   Time_Out_Create_VM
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

BeginProc Time_Out_Create_VM, PUBLIC

	lea	ecx, [ebx.CB_Time_Out_Queue]
	mov	[ecx.TOQ_Head], ecx
	mov	[ecx.TOQ_Tail], ecx
	mov	[ecx.TOQ_Fake_Delta], -1
	ret

EndProc Time_Out_Create_VM



Assert_TO_Handle MACRO Reg

IFDEF DEBUG
IFDIFI <Reg>, <ESI>
	push	esi
	mov	esi, Reg
	call	Validate_TO_Handle
	pop	esi
ELSE
	call	Validate_TO_Handle
ENDIF
ENDIF

	ENDM

IFDEF DEBUG

BeginProc Validate_TO_Handle

	pushfd
	cmp	[esi.TON_Signature], 'EPIL'
	jne	SHORT VTH_Error
	popfd
	ret

VTH_Error:
	popfd
	Debug_Out "ERROR: Invalid time-out handle #ESI"
	Fatal_Error

EndProc Validate_TO_Handle

ENDIF



BeginDoc
;******************************************************************************
;
;   Set_VM_Time_Out
;
;   DESCRIPTION:
;	Schedules a time-out that will occur after a VM has executed for the
;	specified length of time.  Note that the time-out will occur after
;	the VM has run for EAX milliseconds so if there is more that one VM
;	executing, it may take more that EAX milliseconds to occur.
;
;	The call-back procedure will be called with ECX equal to the number
;	of milliseconds that have elapsed since the actual time-out occured.
;	Time-outs are often delayed by 10 milliseconds or more since the
;	normal system timer runs at 20 milliseconds or slower.	If you need
;	more accurate time-outs then you must increase the timer interrupt
;	frequency.  See the VTD documentation for more details on setting
;	the timer interrupt rate.
;
;   ENTRY:
;	EAX = Number of milliseconds to wait until time-out
;	EBX = VM handle
;	EDX = Reference data to return to procedure
;	ESI = Address of procedure to call when time-out occurs
;
;   EXIT:
;	If time-out was NOT scheduled then
;	    ESI = 0 (This is useful since 0 = NO TIME-OUT SCHEDULED)
;	else
;	    ESI = Time-out handle (used to cancel time-out)
;
;   USES:
;	ESI, Flags
;
;   CALL-BACK:
;	EBX = Current VM handle (VM time-out was scheduled for)
;	ECX = Number of EXTRA milliseconds that have elapsed
;	EDX = Reference data
;	EBP -> Client register structure
;
;==============================================================================
EndDoc

BeginProc Set_VM_Time_Out, High_Freq, Service

	Assert_VM_Handle ebx

	push	ecx
	lea	ecx, [ebx.CB_Time_Out_Queue]
	jmp	SHORT Set_Time_Out

EndProc Set_VM_Time_Out


BeginDoc
;******************************************************************************
;
;   Set_Global_Time_Out
;
;   DESCRIPTION:
;	Schedules a time-out that will occur after EAX milliseconds have
;	elapsed.
;
;	The call-back procedure will be called with ECX equal to the number
;	of milliseconds that have elapsed since the actual time-out occured.
;	Time-outs are often delayed by 10 milliseconds or more since the
;	normal system timer runs at 20 milliseconds or slower.	If you need
;	more accurate time-outs then you must increase the timer interrupt
;	frequency.  See the VTD documentation for more details on setting
;	the timer interrupt rate.
;
;   ENTRY:
;	EAX = Number of milliseconds to wait until time-out
;	EDX = Reference data to return to procedure
;	ESI = Address of procedure to call when time-out occurs
;
;   EXIT:
;	If time-out was NOT scheduled then
;	    ESI = 0 (This is useful since 0 = NO TIME-OUT SCHEDULED)
;	else
;	    ESI = Time-out handle (used to cancel time-out)
;
;   USES:
;	ESI, Flags
;
;   CALL-BACK:
;	EBX = Current VM handle
;	ECX = Number of EXTRA milliseconds that have elapsed
;	EDX = Reference data
;	EBP -> Client register structure
;
;==============================================================================
EndDoc

BeginProc Set_Global_Time_Out, High_Freq, Service

	push	ecx
	mov	ecx, OFFSET32 Global_TO_Queue
	Assumes_Fall_Through Set_Time_Out

EndProc Set_Global_Time_Out


;******************************************************************************
;
;   Set_Time_Out
;
;   DESCRIPTION:
;	This procedure will schedule a time-out for a specified number of
;	milliseconds in the future.
;
;   NOTE:
;	~The value in Extra_Time_Delta is added to the amount of time requested
;	~in case a new time-out is being scheduled from within a time-out
;	~routine.  For example, the PIC schedules a time-out every 50 ms.  To
;	~prevent the new time-out from timing out on the current timer tick,
;	~this value is used to adjust the requested amount of time.
;
;   ENTRY:
;	Caller's ECX is pushed on stack
;	ECX -> Time-out queue
;	EAX = Milliseconds until time-out
;	EDX = Reference data to return to procedure
;	ESI = Address of procedure to call when time-out occurs
;
;   EXIT:
;	If time-out was NOT scheduled then
;	    ESI = 0 (This is useful since 0 = NO TIME-OUT SCHEDULED)
;	else
;	    ESI = Time-out handle (used to cancel time-out)
;
;   USES:
;	Nothing
;
;------------------------------------------------------------------------------

BeginProc Set_Time_Out, High_Freq

IFDEF DEBUG
	cmp	eax, 1				; Q: Is count 0 or negative?
	jge	SHORT STO_Time_OK		;    N: Don't give warning
	Debug_Out "Attempt to set time-out with count of #EAX"
	xor	esi, esi
	pop	ecx				; pop Caller's ECX
	ret
STO_Time_OK:
ENDIF

	pushfd
	cli					; Critical section
	push	esi
	Allocate_Node esi, Time_Out_Free_List, Time_Out_Node
IFDEF DEBUG
	mov	[esi.TON_Signature], 'EPIL'
ENDIF
	pop	[esi.TON_Proc_Addr]		; Save this stuff
	mov	[esi.TON_Ref_Data], edx

;
; Update the system clock to the nearest millisecond
;
	cmp	eax, 500			; Q: 1/2 second or more?
	jae	SHORT STO_Dont_Update_Clock	;    Y: ACCURATE ENOUGH!
	VxDCall VTD_Update_System_Clock
STO_Dont_Update_Clock:

	push	eax
	push	edx
	push	edi
	add	eax, [ecx.TOQ_Elapsed_Time]	; (* SEE HEADER *)
	mov	edi, ecx
STO_Insert_Loop:
	mov	ecx, [ecx.TON_Next]		; ECX -> Next node in list
	cmp	ecx, edi			; Q: End of queue?
	je	SHORT STO_Insert_Node		;    Y: Found the spot
	sub	eax, [ecx.TON_Delta]		;    N: Q: Sooner than first?
	jg	SHORT STO_Insert_Loop		;	   N: Try again
						;	   Y: Adjust delta
	mov	edi, eax
	neg	edi				; EDI = Abs(EAX)
	xchg	edi, [ecx.TON_Delta]		; Set new delta/Get old delta
	add	eax, edi			; Adjust to positive delta

STO_Insert_Node:
	mov	[esi.TON_Delta], eax		; Save time-out delta
	mov	edx, esi			; EDX -> New node
	xchg	edx, [ecx.TON_Prev]		; EDX -> Old previous node
	mov	[edx.TON_Next], esi		; Set next pointer to new node
	mov	[esi.TON_Prev], edx		; Set new node's prev pointer
	mov	[esi.TON_Next], ecx		; Set new node's next pointer

	pop	edi
	pop	edx				; Restore caller's regs
	pop	eax
	popfd					; End critical section
	pop	ecx
	ret

EndProc Set_Time_Out


BeginDoc
;******************************************************************************
;
;   Cancel_Time_Out
;
;   DESCRIPTION:
;	This service is used to cancel a time-out that was scheduled through
;	either Set_VM_Time_Out OR Set_Global_Time_Out.
;
;	NOTE:  It is valid to pass ESI = 0 to this procedure (it will do
;	       nothing).  This service is provided so that code that uses
;	       this procedure can use 0 to indicate no time-out scheduled
;	       and not have to perform a test every time it wishes to cancel
;	       a time-out.  For example:
;		    xor     esi, esi
;		    xchg    esi, [Local_Time_Out_Handle]
;		    call    Cancel_Time_Out
;	       will always work even if no time-out was scheduled.
;
;   ENTRY:
;	ESI = Time-out handle to cancel OR 0 if no time-out to be canceled
;
;   EXIT:
;	Time-out is canceled, old time-out handle now invalid
;
;   USES:
;	Flags
;
;------------------------------------------------------------------------------
EndDoc

BeginProc Cancel_Time_Out, High_Freq, Service

	test	esi, esi			; Q: Anything to cancel?
	jz	SHORT CTO_Exit			;    N: That's all folks
IFDEF DEBUG
	Assert_TO_Handle esi
	mov	[esi.TON_Signature], 'DAED'
ENDIF
	pushfd
	cli					; Critical section
	push	eax				; Save these puppies
	push	ebx
	mov	eax, [esi.TON_Next]		; EAX = Next node
	cmp	[eax.TON_Delta], 0		; Q: ESI = Last node in list?
	jl	SHORT CTO_Dont_Change_Delta	;    Y: Deltas all OK
	Assert_TO_Handle eax
	mov	ebx, [esi.TON_Delta]		; EBX = Delta for dead node
	add	[eax.TON_Delta], ebx		; Adjust next node's delta
CTO_Dont_Change_Delta:
	mov	ebx, [esi.TON_Prev]		; EBX = Previous node
	mov	[ebx.TON_Next], eax
	mov	[eax.TON_Prev], ebx
	Deallocate_Node esi, Time_Out_Free_List
	pop	ebx
	pop	eax
	popfd
CTO_Exit:
	ret

EndProc Cancel_Time_Out


BeginDoc
;******************************************************************************
;
;   Get_System_Time
;   Get_Last_Updated_System_Time
;
;   DESCRIPTION:
;	This service will return the time in milliseconds since Windows/386
;	was started.  There is no way to detect rollover of the clock through
;	this function but the clock will take 49 1/2 DAYS to rollover.
;
;	If you are concerned about rollover you should schedule a time-out
;	every 30 days.
;
;	The Get_System_Time service is accruate to 1ms.  However, since this
;	service must call the timer device to update the clock, it is slower
;	than the Get_Last_Updated_System_Time service.	This service will
;	be accurate to approximately 50ms in most situations.
;
;	Both of these services can be called at interrupt time.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX = Elapsed time in milliseconds since Windows/386 was started
;
;   USES:
;	EAX, Flags
;
;------------------------------------------------------------------------------
EndDoc

BeginProc Get_System_Time, High_Freq, Async_Service

	VxDCall VTD_Update_System_Clock
	mov	eax, [System_Time]
	ret

EndProc Get_System_Time

;------------------------------------------------------------------------------

BeginProc Get_Last_Updated_System_Time, High_Freq, Async_Service

	mov	eax, [System_Time]
	ret

EndProc Get_Last_Updated_System_Time



BeginDoc
;******************************************************************************
;
;   Get_VM_Exec_Time
;   Get_Last_Updated_VM_Exec_Time
;
;   DESCRIPTION:
;	This service returns the amount of time that a particular VM has
;	executed.  Every VM starts with an Exec_Time of 0 when it is created
;	and the Exec_Time is only increased when the VM is actually executed.
;	Therefore, the value returned does NOT reflect the length of time
;	the VM has existed.  Instead, it indicates the amount of time that
;	task has actually been the currently running VM.
;
;	The Get_VM_Exec_Time service is accruate to 1ms.  However, since this
;	service must call the timer device to update the clock, it is slower
;	than the Get_Last_Updated_VM_Exec_Time service.  This service will
;	be accurate to approximately 50ms in most situations.
;
;	Both of these services can be called at interrupt time.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX = Amount of time in milliseconds that VM has executed.
;
;   USES:
;	EAX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_VM_Exec_Time, High_Freq, Async_Service

	Assert_VM_Handle ebx
	cmp	ebx, [Cur_VM_Handle]
	jne	SHORT GVET_Return_Time
	VxDCall VTD_Update_System_Clock
GVET_Return_Time:
	mov	eax, [ebx.CB_VM_Exec_Time]
	ret

EndProc Get_VM_Exec_Time

;------------------------------------------------------------------------------

BeginProc Get_Last_Updated_VM_Exec_Time, High_Freq, Async_Service

	Assert_VM_Handle ebx
	mov	eax, [ebx.CB_VM_Exec_Time]
	ret

EndProc Get_Last_Updated_VM_Exec_Time


page
;******************************************************************************
;	   R E Q U I R E D    V M M   S E R V I C E   B Y   V T D
;******************************************************************************

BeginDoc
;******************************************************************************
;
;   Update_System_Clock
;
;   DESCRIPTION:
;	This service must only be called by the Virtual Timer Device.  If
;	more than one device calls this service then the VMM timing services
;	will not behave correctly.  The timer calls this procedure to update
;	the current system time and the current VM's execution time.  The
;	value passed in ECX is the number of milliseconds that have elapsed
;	since the last call to this service.  In other words, if the current
;	system time is N, then after a call to Update_System_Clock the
;	current system time would be N+ECX.
;
;   ENTRY:
;	ECX = Elapsed time in milliseconds
;
;   USES:
;	Flags
;
;   ASSUMES:
;	INTERRUPTS ARE DISABLED
;
;==============================================================================
EndDoc

BeginProc Update_System_Clock, High_Freq, Async_Service

	Assert_Ints_Disabled

	add	[System_Time], ecx		; Add to current time

	push	ebx
	push	edx
	push	esi

	mov	edx, OFFSET32 Global_TO_Queue
	mov	esi, [edx.TOQ_Head]
	cmp	esi, edx
	je	SHORT USC_Inc_VM_Count

	sub	[esi.TON_Delta], ecx
	jg	SHORT USC_Inc_VM_Count
	add	[esi.TON_Delta], ecx

	add	[edx.TOQ_Elapsed_Time], ecx
	cmp	[edx.TOQ_Elapsed_Time], ecx
	jne	SHORT USC_Inc_VM_Count
	mov	esi, OFFSET32 Time_Out
	VMMcall Schedule_Global_Event

USC_Inc_VM_Count:
	mov	ebx, [Cur_VM_Handle]
	add	[ebx.CB_VM_Exec_Time], ecx
	lea	edx, [ebx.CB_Time_Out_Queue]

	mov	esi, [edx.TOQ_Head]
	cmp	esi, edx
	je	SHORT USC_Exit

	sub	[esi.TON_Delta], ecx
	jg	SHORT USC_Exit
	add	[esi.TON_Delta], ecx

	add	[edx.TOQ_Elapsed_Time], ecx
	cmp	[edx.TOQ_Elapsed_Time], ecx
	jne	SHORT USC_Exit
	mov	esi, OFFSET32 Time_Out
	VMMcall Schedule_VM_Event

USC_Exit:
	pop	esi
	pop	edx
	pop	ebx
	ret

EndProc Update_System_Clock




;******************************************************************************
;
;   Time_Out
;
;   DESCRIPTION:
;
;   ENTRY:
;	EDX = Time-Out queue (Either global or VM event queue)
;	EBX = Current VM Handle
;	EBP -> Client register structure
;	Interrupts are enabled
;
;   EXIT:
;	None
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================


BeginProc Second_Time_Out

	VxDCall VTD_Update_System_Clock

BeginProc Time_Out

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp
	Assert_Ints_Enabled

	cli

	cmp	[edx.TOQ_Head], edx
	je	SHORT TO_Clear_Elapsed_Time

	mov	ecx, [edx.TOQ_Elapsed_Time]
	mov	esi, [edx.TOQ_Head]
	sub	ecx, [esi.TON_Delta]		; Q: Timed-out yet?
	jl	SHORT TO_Adjust_Time		;    N: Adjust time limit
	mov	edi, [esi.TON_Ref_Data] 	; Ref data for time-out in EDI
	mov	eax, [esi.TON_Proc_Addr]	; EAX = Procedure to call
	VMMcall Cancel_Time_Out 		; Cancel this time-out

	cmp	[edx.TOQ_Head], edx
	jne	SHORT TO_More_Pending

TO_No_More_This_Time:
	mov	[edx.TOQ_Elapsed_Time], 0
	sti
	mov	edx, edi
	CallRet eax


;
;   The time-out queue is not empty.
;
TO_More_Pending:
	push	ecx
	mov	ecx, [edx.TOQ_Elapsed_Time]
	mov	esi, [edx.TOQ_Head]
	sub	ecx, [esi.TON_Delta]		; Q: Timed-out yet?
	jge	SHORT TO_Sched_Again
	neg	ecx
	mov	[esi.TON_Delta], ecx
	pop	ecx
	jmp	TO_No_More_This_Time

;
;   The next node in the queue should be timed-out too.  Schedule the time-out
;   event again.  Note that we will call "Second_Time_Out" so that the system
;   time will be updated properly before calling the next time-out event.
;
TO_Sched_Again:
	pop	ecx
	mov	esi, OFFSET32 Second_Time_Out
	cmp	edx, OFFSET32 Global_TO_Queue
	je	SHORT TO_Global_Time_Out

	VMMcall Schedule_VM_Event
	mov	edx, edi
	CallRet eax

TO_Global_Time_Out:
	VMMcall Schedule_Global_Event
	mov	edx, edi
	CallRet eax

TO_Adjust_Time:
	neg	ecx
	mov	[esi.TON_Delta], ecx

TO_Clear_Elapsed_Time:
	mov	[edx.TOQ_Elapsed_Time], 0
	sti
	ret

EndProc Time_Out

EndProc Second_Time_Out




;******************************************************************************
;
;   Time_Out_Destroy_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Time_Out_Destroy_VM, PUBLIC

	Assert_VM_Handle ebx

	pushad
	pushfd
	cli
	lea	edx, [ebx.CB_Time_Out_Queue]	; EDX -> VM's time-out queue
TOVD_Loop:
	mov	esi, [edx.TOQ_Head]		; ESI -> First time-out node
	cmp	esi, [edx.TOQ_Head]		; Q: Is the queue empty?
	je	SHORT TOVD_Exit 		;    Y: Done
	VMMcall Cancel_Time_Out 		;    N: Cancel this one
	jmp	TOVD_Loop			;	and all others

TOVD_Exit:
	popfd
	popad
	ret

EndProc Time_Out_Destroy_VM

VMM_CODE_ENDS

	END
