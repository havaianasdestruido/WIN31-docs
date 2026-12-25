PAGE 58,132
;******************************************************************************
TITLE REBOOT.ASM -- Device to handle Ctrl+Alt+Del processing
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988, 1989, 1990, 1991, 1992
;
;   Title:	REBOOT.ASM -- Device to handle Ctrl+Alt+Del processing
;
;   Version:	2.00
;
;   Date:	09-Nov-1988
;		20-Jan-1992
;
;   Author:	RAP / RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   09-Nov-1988 RAP new device that handles rebooting on CTRL+ALT+DEL
;   10-Apr-1989 RAL Removed useless chatty Trace_Outs
;   08-Jan-1990 MDW Moved message to separate file, removed LOCALREBOOT
;   20-Jan-1992 RAL Rewrote most of it -- Version 2.0
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE VKD.Inc
	INCLUDE Shell.Inc
	INCLUDE VSD.Inc
	INCLUDE Debug.Inc
	INCLUDE OptTest.Inc
	.LIST

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device Reboot, 2, 0, Reboot_Control, Reboot_Device_ID, \
		       Reboot_Init_Order, , Reboot_PM_API



RF_Local_Reboot_Disabled	EQU	00000001b
RF_Local_Reboot_Disabled_Bit	EQU	0
RF_Reboot_Phase_1		EQU	00000010b
RF_Reboot_Phase_1_Bit		EQU	1
RF_Reboot_Phase_2		EQU	00000100b
RF_Reboot_Phase_2_Bit		EQU	2
RF_Reboot_Phase_3		EQU	00001000b
RF_Reboot_Phase_3_Bit		EQU	3
RF_Disp_Msg			EQU	00010000b
RF_Disp_Msg_Bit 		EQU	4
RF_Exiting			EQU	00100000b
RF_Exiting_Bit			EQU	5
RF_Debug_Local_Reboot		EQU	01000000b
RF_Debug_Local_Reboot_Bit	EQU	6


RP_Idle 			EQU	0
RP_Wait_For_1st_Timeout 	EQU	1
RP_Check_Pmode_Event		EQU	2
RP_Wait_For_Stack_Switch	EQU	3
RP_Called_Kernel		EQU	4


Phase1_Timeout			EQU	750	; 3/4 second for phase 1
Phase2_Timeout			EQU	3250	; 3 1/4 seconds for phase 2

;******************************************************************************
;				 D A T A
;******************************************************************************

VxD_DATA_SEG

EXTRN	Local_Reboot_VM_Msg:BYTE
EXTRN	No_Local_Reboot_Msg:BYTE
EXTRN	Local_Hang_Msg:BYTE
EXTRN	Local_Hang_Title:BYTE
EXTRN	Windows_Local_Reboot_Msg:BYTE
EXTRN	VM_Hung_In_Crit_Msg:BYTE
EXTRN	Fatal_Reboot_Msg:BYTE

PUBLIC	End_Use_Locked_Stack_Chain
PUBLIC	Not_Crit_Event_Handle
PUBLIC	Reboot_Time_Out_Handle
PUBLIC	Kernel_Sched_Flag
PUBLIC	Kernel_Nuke_Off
PUBLIC	Kernel_Nuke_Seg
PUBLIC	Orig_Int1_Off
PUBLIC	Orig_Int1_Seg
PUBLIC	Reboot_Flags
PUBLIC	Reboot_Phase


End_Use_Locked_Stack_Chain	dd	0	; 0 indicates service not hooked
Not_Crit_Event_Handle		dd	0	; Priority VM event not critical
Reboot_Time_Out_Handle		dd	0	; Time-out handle

Kernel_Sched_Flag		dd	0
Kernel_Nuke_Off 		dw	0
Kernel_Nuke_Seg 		dw	0

Orig_Int1_Off			dd	0
Orig_Int1_Seg			dw	0

Reboot_Flags			db	0	; Various state info
Reboot_Phase			db	RP_Idle ; Where we are status byte

VxD_DATA_ENDS

;******************************************************************************
;		 I N I T I A L I Z A T I O N   D A T A
;******************************************************************************

VxD_IDATA_SEG

EXTRN	Local_Reboot_Str:BYTE
EXTRN	Debug_Local_Reboot_Str:BYTE
EXTRN	NMI_Reboot_Str:BYTE

VxD_IDATA_ENDS

;******************************************************************************
;	     D E V I C E   C O N T R O L   P R O C E D U R E
;******************************************************************************

VxD_CODE_SEG

;******************************************************************************
;
;   Reboot_Control
;
;   DESCRIPTION:
;	Device control procedure dispatches control calls to various device
;	handlers.
;
;   ENTRY:
;	EAX = Message
;	Other parameters passed in registers defined by call
;
;   EXIT:
;	Carry clear indicates success
;
;   USES:
;	Control calls can modify EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;==============================================================================

BeginProc Reboot_Control

	Control_Dispatch Device_Init, Reboot_Device_Init

	cmp	eax, Sys_VM_Terminate
	jne	SHORT RC_Exit
	SetFlag [Reboot_Flags], RF_Exiting

RC_Exit:
	clc
	ret

EndProc Reboot_Control



VxD_CODE_ENDS


;******************************************************************************
;	       I N I T I A L I Z A T I O N   C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   Reboot_Device_Init
;
;   DESCRIPTION:
;	Initializes a hot key for CTRL+ALT+DEL and reads INI switches to
;	turn various reboot features on or off.
;
;   ENTRY:
;	EBX = SYS VM's handle
;
;   EXIT:
;	Carry clear if no error
;
;   USES:
;	Can use EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;==============================================================================

BeginProc Reboot_Device_Init

;------------------------------------------------------------------------------
;
;   Register a hot key for Ctrl+Alt+Del
;
;------------------------------------------------------------------------------

	mov	ax, AllowExtended + 53h     ; Del
	ShiftState <SS_Either_Ctrl + SS_Either_Alt + SS_Toggle_mask>, <SS_Ctrl + SS_Alt>
	mov	cl, CallOnPress
	mov	esi, OFFSET32 Reboot_Hot_Key_Pressed
	VxDCall VKD_Define_Hot_Key

;------------------------------------------------------------------------------
;
;   Check to see if local reboot has been disabled.  There are two different
;   entries in System.Ini to disable all local reboots and to disable local
;   reboots in the system VM only.
;
;------------------------------------------------------------------------------

	xor	esi, esi
	mov	edi, OFFSET32 Local_Reboot_Str
	mov	eax, TRUE
	VMMcall Get_Profile_Boolean
	cmp	eax, TRUE
	je	SHORT RI_Test_Thermonuclear_Reboot
	SetFlag [Reboot_Flags], RF_Local_Reboot_Disabled

;------------------------------------------------------------------------------
;
;   Look for "DebugLocalReboot=True" in System.Ini.  This switch is useful
;   for Windows app developers since it will allow local reboot even if the
;   system "appears" to be running OK.	Sometimes apps can hang in message
;   loops and never yield.  In these cases, our kernel scheduler loop test
;   will indicate that the system is running fine, but it is actually hung.
;
;------------------------------------------------------------------------------

RI_Test_Thermonuclear_Reboot:
	xor	esi, esi
	mov	edi, OFFSET32 Debug_Local_Reboot_Str
	.ERRNZ	False
	xor	eax, eax
	VMMcall Get_Profile_Boolean
	test	eax, eax
	jz	SHORT RI_Test_NMI_Reboot
	SetFlag [Reboot_Flags], RF_Debug_Local_Reboot

;------------------------------------------------------------------------------
;
;   This is a hack for developers THAT TAKES 0 BYTES OF NON-INIT SPACE!
;   If you set "NMIREBOOT=YES" in System.Ini then you can hit a NMI button
;   to reset if you are hung.  Note that all of this stuff is in the INIT
;   code segment except for the actual reboot code (that was there anyway)
;
;------------------------------------------------------------------------------

RI_Test_NMI_Reboot:
	xor	esi, esi
	mov	edi, OFFSET32 NMI_Reboot_Str
	xor	eax, eax
	VMMcall Get_Profile_Boolean
	test	eax, eax
	jz	SHORT RDI_Exit

	mov	esi, OFFSET32 Reboot_Processor_Now
	VMMcall Hook_NMI_Event

RDI_Exit:
	clc
	ret

EndProc Reboot_Device_Init

VxD_ICODE_ENDS



VxD_CODE_SEG

;******************************************************************************
;
;   Reboot_Hot_Key_Pressed
;
;   DESCRIPTION:
;	This procedure is called by the VKD whenever the user presses
;	Ctrl+Alt+Del.
;
;   ENTRY:
;	EBX IS NOT A VM HANDLE!
;
;   EXIT:
;	May never exit since we may reboot the machine
;
;   USES:
;	Can use EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;==============================================================================

BeginProc Reboot_Hot_Key_Pressed

;------------------------------------------------------------------------------
;
;   If local reboot is disabled or we are currently displaying a message
;   or Windows has exited then we'll reboot the processor.
;
;------------------------------------------------------------------------------

	TestMem [Reboot_Flags], <(RF_Local_Reboot_Disabled OR RF_Exiting OR RF_Disp_Msg)>
	jnz	Reboot_Processor_Now

;------------------------------------------------------------------------------
;
;   If we're in the middle of processing a reboot, we'll ignore this Ctrl+Alt+
;   Del.  If we're processing a reboot, but the final time-out has already
;   been processed then we'll display the "we're still tryin'" message again.
;
;------------------------------------------------------------------------------

	mov	al, [Reboot_Phase]
	cmp	al, RP_Idle			; Q: Are we in reboot hell?
	je	SHORT RHKP_Begin_Reboot_Process ;    N: Go directly to hell
	cmp	[Reboot_Time_Out_Handle], 0	;    Y: Q: Still thinking?
	jne	Reboot_HKP_Exit 		;	   Y: Ignore this!
						;	   N: Tell user
	VMMcall Get_Cur_VM_Handle		; (Required for call)
	call	Display_Hang_Message
	jmp	Reboot_HKP_Exit

;------------------------------------------------------------------------------
;
;   Determine if we need to nuke a VM or a Windows app.
;
;------------------------------------------------------------------------------

RHKP_Begin_Reboot_Process:
	VMMcall Get_Execution_Focus
	VMMcall Test_Sys_VM_Handle
	je	SHORT Reboot_HKP_Windows_Reboot

;------------------------------------------------------------------------------
;
;   Reboot a DOS virtual machine.  This is the easy case!  We'll just ask
;   the user what they want to do, and if they want to blow away the VM
;   then we'll call Close_VM which does the hard work for us.
;
;------------------------------------------------------------------------------

	mov	eax, MB_OKCANCEL+MB_ICONHAND+MB_SYSTEMMODAL+MB_ASAP+MB_NOWINDOW
	mov	ecx, OFFSET32 Local_Reboot_VM_Msg
	xor	edi, edi

	call	Show_Reboot_Message

	cmp	eax, IDCANCEL			; Q: Did they hit [Esc]?
	je	SHORT Reboot_HKP_Exit		;    Y: Pretty darn easy!
						;    N: Must have hit enter
	mov	eax, GSDVME_NukeNoMsg
	xor	edx, edx
	xor	ecx, ecx
	inc	ecx

	VMMcall GetSetDetailedVMError		; Set error condition

	mov	eax, 5000			; Wait for 5 seconds to try
	mov	ecx, CVF_Continue_Exec		; to close "nicely"
	VMMcall Close_VM			; MAY NEVER RETURN!!!!
	jmp	SHORT Reboot_HKP_Exit		; and we're outta here


;------------------------------------------------------------------------------
;
;   Oh God!  They want to close a Windows app!	Help!  Aarrrgghh!  Do
;   lotsa thinking!
;
;------------------------------------------------------------------------------

Reboot_HKP_Windows_Reboot:
	cmp	[Kernel_Nuke_Seg], 0		; Q: Nuke call registered?
	je	SHORT Reboot_Processor_Now	;    N: Get out!

	mov	[Reboot_Phase], RP_Wait_For_1st_Timeout

	mov	eax, [Kernel_Sched_Flag]
	mov	BYTE PTR [eax], 0		; Zero flag to check for sched

	mov	eax, Phase1_Timeout
	mov	esi, OFFSET32 Check_Sched_Flag_Time_Out
	VMMcall Set_Global_Time_Out
	mov	[Reboot_Time_Out_Handle], esi

	mov	eax, High_Pri_Device_Boost
	mov	ecx, PEF_Wait_Not_Crit OR PEF_Dont_Unboost OR PEF_Always_Sched
	mov	esi, OFFSET32 Sys_VM_Not_Crit_Event
	VMMcall Call_Priority_VM_Event
	mov	[Not_Crit_Event_Handle], esi

Reboot_HKP_Exit:
	ret

EndProc Reboot_Hot_Key_Pressed


;******************************************************************************
;
;   Reboot_Processor_Now
;
;   DESCRIPTION:
;	This procedure actually causes a reboot to happen.  It sends 3
;	system control messages to allow VxDs to clean up.  If a re-entrant
;	call is made to this procedure then the user has hit Ctrl+Alt+Del
;	while processing the reboot, and so we'll just skip to the next
;	phase.
;
;   ENTRY:
;	Doesn't really matter much
;
;   EXIT:
;	To lala land
;
;   USES:
;	Whatever it damn well pleases
;
;==============================================================================

BeginProc Reboot_Processor_Now

	bts	[Reboot_Flags], RF_Reboot_Phase_1_Bit
	jc	SHORT RPN_Try_Phase_2

	mov	eax, Device_Reboot_Notify
	VMMcall System_Control

RPN_Try_Phase_2:
	cli
	bts	[Reboot_Flags], RF_Reboot_Phase_2_Bit
	jc	SHORT RPN_Try_Phase_3

	mov	eax, Crit_Reboot_Notify
	VMMcall System_Control

RPN_Try_Phase_3:
	bts	[Reboot_Flags], RF_Reboot_Phase_3_Bit
	jc	SHORT RPN_Very_Ugly_Problem

	mov	eax, Reboot_Processor
	VMMcall System_Control
;
; Since the reboot control call failed let's just fatal exit and instruct the
; exit routine to hang waiting for the user to press Ctrl+Alt+Del again to
; reboot
;
RPN_Very_Ugly_Problem:
	Fatal_Error <OFFSET32 Fatal_Reboot_Msg>, EF_Hang_On_Exit

EndProc Reboot_Processor_Now


;******************************************************************************
;
;   Sys_VM_Not_Crit_Event
;
;   DESCRIPTION:
;	This event is called when the system VM is not in a critical section.
;	It is mainly used as a flag to indicate that other VMs are not hung
;	in the critical section.  The event also leaves the priority of the
;	system VM raised by High_Priority_Device_Boost.
;
;   ENTRY:
;	EBX = System VM handle (current VM handle)
;
;   EXIT:
;	None
;
;   USES:
;	None
;
;==============================================================================

BeginProc Sys_VM_Not_Crit_Event

	mov	[Not_Crit_Event_Handle], 0
	ret

EndProc Sys_VM_Not_Crit_Event


;******************************************************************************
;
;   Check_Sched_Flag_Time_Out
;
;   DESCRIPTION:
;	This time-out procedure is called one second after the user hits
;	Ctrl+Alt+Del in Windows.
;
;   ENTRY:
;	EBX = Current VM handle (may NOT be system VM)
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	Can use EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;==============================================================================

BeginProc Check_Sched_Flag_Time_Out

	xor	ecx, ecx
	mov	[Reboot_Time_Out_Handle], ecx

	cmp	[Not_Crit_Event_Handle], ecx	; Q: Has our VM event happened?
	je	SHORT CSFTO_Test_Kernel_Sched	;    Y: Check out kernel flag
						;    N: May be hung in a VM.
;------------------------------------------------------------------------------
;
;   Check for crit section problem.  If problem is in non-sys VM, do a
;   device critical setfocus to it so the user is looking at VM which
;   is causing the problem.
;
;------------------------------------------------------------------------------

	VMMcall Get_Crit_Section_Status
	VMMcall Test_SYS_VM_Handle		; Q: Is the system VM crit owner
	je	SHORT CSFTO_Test_Kernel_Sched	;    Y: Try to nuke it anyway!

	mov	eax, MB_OK+MB_ICONHAND+MB_SYSTEMMODAL+MB_ASAP+MB_NOWINDOW
	mov	ecx, OFFSET32 VM_Hung_In_Crit_Msg
	xor	edi, edi

	call	Show_Reboot_Message

	mov	esi, OFFSET32 Force_Focus_Event
	VMMcall Schedule_VM_Event

	call	Local_Reboot_Done		; Undo boosts and reset state
	jmp	SHORT CSFTO_Exit

;------------------------------------------------------------------------------
;
;   Now check to see if the kernel scheduler has set the magic flag.  If it
;   has then we won't let the user do a local reboot.
;
;------------------------------------------------------------------------------

CSFTO_Test_Kernel_Sched:
	mov	eax, [Kernel_Sched_Flag]
	cmp	BYTE PTR [eax], 0		; Q: Is it set?
	je	SHORT CSFTO_Try_Local_Reboot	;    N: Looks like they're hung
						;    Y: Local reboot turned off
	TestMem [Reboot_Flags], RF_Debug_Local_Reboot	; Q: Programmer?
	jz	SHORT CSFTO_Dont_Let_Em_Do_It		;    N: No local reboot
						; Y: Beep to say "hoser"
	VxDcall VSD_Get_Version 		; EAX = Sound device version
	test	eax, eax			; Q: Is it 0 (not installed)
	jz	SHORT CSFTO_Try_Local_Reboot	;    Y: Can't beep
	VxDcall VSD_Bell			;    N: Hoot the hooter
	jmp	SHORT CSFTO_Try_Local_Reboot

CSFTO_Dont_Let_Em_Do_It:
	mov	eax, MB_OK+MB_ICONHAND+MB_SYSTEMMODAL+MB_ASAP+MB_NOWINDOW
	mov	ecx, OFFSET32 No_Local_Reboot_Msg
	xor	edi, edi

	call	Show_Reboot_Message		; If it returns, we're done!

	call	Local_Reboot_Done
	jmp	SHORT CSFTO_Exit

;------------------------------------------------------------------------------
;
;   The thing looks hung.  Now we've got to try to get into a state where we
;   can call Kernel's reboot routine.
;
;------------------------------------------------------------------------------

CSFTO_Try_Local_Reboot:
	mov	eax, Phase2_Timeout
	mov	esi, OFFSET32 Local_Reboot_Time_Out
	VMMcall Set_Global_Time_Out
	mov	[Reboot_Time_Out_Handle], esi

	mov	[Reboot_Phase], RP_Check_Pmode_Event

	mov	esi, OFFSET32 Check_Nest_Status_Event
	VMMcall Get_Sys_VM_Handle
	VMMcall Schedule_VM_Event

CSFTO_Exit:
	ret

EndProc Check_Sched_Flag_Time_Out


;******************************************************************************
;
;   Local_Reboot_Time_Out
;
;   DESCRIPTION:
;	This procedure is called after the 2nd phase of a local reboot
;	times out.  It will display a message telling the user that their
;	system appears to be hard hung and that we will continue to try.
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;	None
;
;   USES:
;	Same as Display_Hang_Message
;
;==============================================================================

BeginProc Local_Reboot_Time_Out

	mov	[Reboot_Time_Out_Handle], 0
	Assumes_Fall_Through Display_Hang_Message

EndProc Local_Reboot_Time_Out


;******************************************************************************
;
;   Display_Hang_Message
;
;   DESCRIPTION:
;	This procedure will display a message that says "We're trying to
;	reboot, but it looks bad -- Really bad!"  This procedure is called
;	when the local reboot times out, and then after it has timed out,
;	it will be called if the user hits Ctrl+Alt+Del again.
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;	None
;
;   USES:
;	EAX, ECX, EDI, Flags
;
;==============================================================================

BeginProc Display_Hang_Message

	mov	eax, MB_OK+MB_ICONHAND+MB_SYSTEMMODAL+MB_ASAP+MB_NOWINDOW
	mov	ecx, OFFSET32 Local_Hang_Msg
	mov	edi, OFFSET32 Local_Hang_Title

	CallRet Show_Reboot_Message

EndProc Display_Hang_Message


;******************************************************************************
;
;   Force_Focus_Event
;
;   DESCRIPTION:
;	Event procedure scheduled by Check_Sched_Flag_Time_Out.  It forces
;	the focus to the current critical section owner.  This must be done
;	as an event so that we can be sure that we are currently running in
;	the VM that we want to set focus to (a requirement for Set_Dev_Focus).
;
;   ENTRY:
;	EBX = Handle of VM to set focus to
;
;   EXIT:
;	None
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;==============================================================================

BeginProc Force_Focus_Event

	mov	eax, Set_Device_Focus		; Set the focus of all critical
	xor	edx, edx			; devices to this VM
	xor	esi, esi			; No special flags

	VMMjmp	System_Control

EndProc Force_Focus_Event

;******************************************************************************
;
;   Check_Nest_Status_Event
;
;   DESCRIPTION:
;	This event procedure attempts to detect when the system is in the
;	"main thread" of execution of windows.	It checks to be sure:
;	    1.	The client is running in protected mode
;	    2.	The locked protected mode stack is not being used
;
;	This procedure relies on the behavior of Begin_Use_Locked_PM_Stack
;	that will only switch stacks once, for the first call to the service.
;	If the stack segment does NOT change when Begin_Use_Locked_PM_Stack
;	is called then we are currently using the stack and must wait until
;	the nested execution or hardware interrupt completes before calling
;	kernel.
;
;	To detect that the system is about to enter the main thread, we
;	hook the End_Use_Locked_PM_Stack service and watch for the SS to
;	change around that call.  When the SS changes, the hook will schedule
;	this event again and the process is repeated until the proper state
;	is detected.
;
;   ENTRY:
;	EBX = Current VM handle (always System VM)
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	Can use EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;==============================================================================

BeginProc Check_Nest_Status_Event

	TestMem [ebp.Client_EFlags], VM_Mask
	jnz	SHORT CNSE_Wait_For_PMode

	movzx	ecx, [ebp.Client_SS]		; CX = Current SS
	VMMcall Begin_Use_Locked_PM_Stack
	xor	cx, [ebp.Client_SS]		; CX = 0 if SS not changed
	VMMcall End_Use_Locked_PM_Stack
	jecxz	CNSE_Wait_For_Pmode

;------------------------------------------------------------------------------
;
;   Yahooo!  We've gotten Win386 into a happy state.  Now we need to call
;   the kernel Nuke-o-rama code to blow this app away.
;
;------------------------------------------------------------------------------

	mov	[Reboot_Phase], RP_Called_Kernel; Bump state machine

	mov	cx, [Kernel_Nuke_Seg]
	movzx	edx, [Kernel_Nuke_Off]

	mov	eax, [ebp.Client_EFlags]
	VMMcall Build_Int_Stack_Frame		; "Call" Mr. Kernel
	test	eax, IF_Mask			; Q: Were ints on previously?
	jz	SHORT CNSE_Exit 		;    N: Don't enable them
	VMMcall Enable_VM_Ints			;    Y: Turn 'em on
	jmp	SHORT CNSE_Exit

;------------------------------------------------------------------------------
;
;   Waaah!  We're in V86 mode or we're on the locked stack!  Wait for the
;   system to become happy.
;
;------------------------------------------------------------------------------

CNSE_Wait_For_PMode:
	cmp	[End_Use_Locked_Stack_Chain], 0 ; Q: Service already hooked?
	jne	SHORT CNSE_Service_Hooked	;    Y: Good!
						;    N: Hook it now
	mov	eax, End_Use_Locked_PM_Stack
	mov	esi, OFFSET32 Reboot_End_Use_Locked_PM_Stack_Hook
	VMMcall Hook_Device_Service
	mov	[End_Use_Locked_Stack_Chain], esi

CNSE_Service_Hooked:
	mov	[Reboot_Phase], RP_Wait_For_Stack_Switch

CNSE_Exit:
	ret

EndProc Check_Nest_Status_Event


;******************************************************************************
;
;   Reboot_End_Use_Locked_PM_Stack_Hook
;
;   DESCRIPTION:
;	This procedure monitors the Client_SS across calls to the
;	End_Use_Locked_PM_Stack service to detect the end of nested execution
;	and hardware interrupts.  If the Reboot_Phase state variable indicates
;	that we are waiting for a stack switch then the hook will remember
;	the current Client_SS, chain to the real service, and then compare
;	the new Client_SS to the original value.  If the value changes then
;	we will switch back to the RP_Check_Pmode_Event phase and schedule
;	the Check_Nest_Status_Event.
;
;   ENTRY:
;	Same as End_Use_Locked_PM_Stack service
;
;   EXIT:
;	Same as End_Use_Locked_PM_Stack service
;
;   USES:
;	Same as End_Use_Locked_PM_Stack service
;
;==============================================================================

BeginProc Reboot_End_Use_Locked_PM_Stack_Hook

	cmp	[Reboot_Phase], RP_Wait_For_Stack_Switch
	je	SHORT RESH_Wait_For_Stack_Switch
RESH_Jump_Chain:
	jmp	[End_Use_Locked_Stack_Chain]

RESH_Wait_For_Stack_Switch:
	push	ebx
	VMMcall Get_Cur_VM_Handle
	VMMcall Test_Sys_VM_Handle
	je	SHORT RESH_In_Sys_VM
	pop	ebx
	jmp	RESH_Jump_Chain

RESH_In_Sys_VM:
	push	esi
	push	ebp
	mov	ebp, [ebx.CB_Client_Pointer]
	mov	si, [ebp.Client_SS]
	call	[End_Use_Locked_Stack_Chain]
	cmp	si, [ebp.Client_SS]
	je	SHORT RESH_Not_Off_It_Yet

	mov	[Reboot_Phase], RP_Check_Pmode_Event
	mov	esi, OFFSET32 Check_Nest_Status_Event
	VMMcall Schedule_VM_Event

RESH_Not_Off_It_Yet:
	pop	ebp
	pop	esi
	pop	ebx
	ret

EndProc Reboot_End_Use_Locked_PM_Stack_Hook


;******************************************************************************
;
;   Show_Reboot_Message
;
;   DESCRIPTION:
;	Common procedure used to display messages.  It sets a flag
;	that will cause a Ctrl+Alt+Del to actually reboot the system.
;
;   ENTRY:
;	Same as Shell_Sysmodal_Message
;
;   EXIT:
;	Same as Shell_Sysmodal_Message
;
;   USES:
;	Flags, all regs modified by Shell_Sysmodal_Message
;
;==============================================================================

BeginProc Show_Reboot_Message

	SetFlag [Reboot_Flags], RF_Disp_Msg
	VxDcall Shell_Sysmodal_Message
	ClrFlag [Reboot_Flags], RF_Disp_Msg
	ret

EndProc Show_Reboot_Message


;******************************************************************************
;
;   Local_Reboot_Done
;
;   DESCRIPTION:
;	THIS PROCEDURE MAY CAUSE A TASK-SWITCH!  It is called to complete
;	local reboot processing.  It unboosts the system VM, cancels
;	any outstanding events, and generally cleans up the garbage that
;	local reboot has done.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags -- Preserves all registers
;
;==============================================================================

BeginProc Local_Reboot_Done

	pushad

	cmp	[Reboot_Phase], RP_Idle
	je	SHORT LRD_Exit

	mov	[Reboot_Phase], RP_Idle

	xor	esi, esi
	xchg	[Reboot_Time_Out_Handle], esi
	VMMcall Cancel_Time_Out

	xor	esi, esi
	xchg	[Not_Crit_Event_Handle], esi
	test	esi, esi			; Q: Has this event been done?
	jz	SHORT LRD_Manual_Unboost	;    Y: Lower exec priority

	VMMcall Cancel_Priority_VM_Event	; CANCELS PRIORITY BOOST
	jmp	SHORT LRD_Exit			; AND MAY TASK SWITCH!

LRD_Manual_Unboost:
	mov	eax, -High_Pri_Device_Boost
	VMMcall Get_Sys_VM_Handle
	VMMcall Adjust_Exec_Priority		; MAY CAUSE TASK SWITCH!

LRD_Exit:
	popad
	ret

EndProc Local_Reboot_Done

;******************************************************************************
;	   P R O T E C T E D   M O D E	 A P I	 H A N D L E R
;******************************************************************************

;******************************************************************************
;
;   Reboot_PM_API
;
;   DESCRIPTION:
;	This is the proteced mode API handler.	APIs are specified by
;	setting the AX register with the following values:
;	    100h -- Reboot machine (may be called by any VM)
;	    201h -- Set kernel nuke address  (Windows only)
;	    202h -- Get kernel nuke address  (Windows only)
;	    203h -- Confirm task nuke	     (Windows only)
;	    204h -- Hook/Unhook Int 1h chain (Windows only)
;
;   ENTRY:
;	EBX = Current VM
;	EBP = Client pointer
;
;   EXIT:
;	If function was successful
;	    Client carry flag will be clear
;	else
;	    Client carry flag will be set
;
;   USES:
;	Can use EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;==============================================================================

BeginProc Reboot_PM_API

	movzx	eax, [ebp.Client_AX]		; Get the API index
	cmp	eax, 100h			; Q: Reboot API?
	je	Reboot_Processor_Now		;    Y: Do it to it!

	VMMcall Test_Sys_VM_Handle		; Q: Are we in the system VM?
	jne	RPA_Invalid_Call		;    N: No other APIs valid

	cmp	ah, 02h
	jne	RPA_Invalid_Call

	cmp	al, 01h         		; AX=0201h Set Nuke Call Addr
	je	SHORT RPA_Set_Nuke_Addr
	cmp	al, 02h	                	; AX=0202h Get Nuke Call Addr
	je	SHORT RPA_Get_Nuke_Addr
	cmp	al, 03h 			; AX=0203h Confirm Nuke OK
	je	RPA_Confirm_Nuke
        cmp     al, 04h                         ; AX=0204h Hook Int 1
	jne	RPA_Invalid_Call

;------------------------------------------------------------------------------
;
;   API call 0204h
;   The following makes a VM hook to INT 1.  CX:EDX points to the
;   ISR.  CX=0 unhooks any ISR.
;
;------------------------------------------------------------------------------

	cmp	[ebp.Client_CX], 0		; Q: Unhook call?
	je	SHORT RPA_Unhook

	xor	eax, eax
	inc	eax
	VMMCall Get_PM_Int_Vector

	mov	[Orig_Int1_Seg], cx		; Remember old address
	mov	[Orig_Int1_Off], edx

        mov     cx, [ebp.Client_CX]             ; Get the parameters
	mov	edx, [ebp.Client_EDX]
	jmp	SHORT RPA_Set_Vector

RPA_Unhook:
	mov	cx, [Orig_Int1_Seg]		; Get original address
	mov	edx, [Orig_Int1_Off]

RPA_Set_Vector:
        xor     eax, eax                        ; Int 1
        inc     eax
	VMMCall Set_PM_Int_Vector
	jmp	SHORT RPA_Success


;------------------------------------------------------------------------------
;
;   Get Kernel's nuke address.
;
;------------------------------------------------------------------------------

RPA_Get_Nuke_Addr:
	mov	ax, [Kernel_Nuke_Off]
	mov	[ebp.Client_DI], ax
	mov	ax, [Kernel_Nuke_Seg]
	mov	[ebp.Client_ES], ax
	jmp	SHORT RPA_Success

;------------------------------------------------------------------------------
;
;   Set Kernel's app nuke address.
;	ES:DI -> Procedure to call for nuke
;	DS:SI -> Byte in kernel schedule loop to monitor for activity
;
;------------------------------------------------------------------------------

RPA_Set_Nuke_Addr:
	mov	ax, [ebp.Client_DI]
	mov	[Kernel_Nuke_Off], ax
	mov	ax, [ebp.Client_ES]
	mov	[Kernel_Nuke_Seg], ax
	Client_Ptr_Flat eax, ds, si
	mov	[Kernel_Sched_Flag], eax
	jmp	SHORT RPA_Success

;------------------------------------------------------------------------------
;
;   API call 0203h -- Confirm nuke
;   This API is called by kernel when it's trace out code has completed
;   processing.
;	Client_ES:DI -> ASCIIZ string name of program to be nuked
;   on return:
;	Client_AX = 0 if app should NOT be nuked
;	Client_AX = 1 if app should be nuked
;
;
;------------------------------------------------------------------------------

RPA_Confirm_Nuke:
	xor	esi, esi
	xchg	esi, [Reboot_Time_Out_Handle]
	VMMcall Cancel_Time_Out

	mov	eax, MB_OKCANCEL+MB_ICONHAND+MB_SYSTEMMODAL+MB_ASAP+MB_NOWINDOW
	mov	ecx, OFFSET32 Windows_Local_Reboot_Msg
	Client_Ptr_Flat edi, es, di

	call	Show_Reboot_Message

	call	Local_Reboot_Done

	mov	[ebp.Client_AX], 0		; Assume won't nuke it
	cmp	eax, IDCANCEL			; Q: Assumption correct?
	je	SHORT RPA_Success		;    Y: Done!
	inc	[ebp.Client_AX] 		;    N: Set nuke status
	Assumes_Fall_Through RPA_Success

RPA_Success:
	ClrFlag [ebp.Client_EFlags], CF_Mask
	ret

RPA_Invalid_Call:
	SetFlag [ebp.Client_EFlags], CF_Mask
	ret

EndProc Reboot_PM_API

VxD_CODE_ENDS

	END
