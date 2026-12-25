PAGE 58,132
;******************************************************************************
TITLE VSD.ASM - Virtual Sound Device for Windows/386
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988
;
;   Title:	VSD.ASM - Virtual Sound Device for Windows/386
;
;   Version:	2.00
;
;   Date:	21-Sep-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   21-Sep-1988 RAL Rewrite for 3.0
;   30-Sep-1988 RAL Fixed ownership bug
;   30-Sep-1988 RAL Fixed various bugs and documentation
;   01-Nov-1988 RAP Register services
;   23-Feb-1989 RAL Documentation
;   12-Dec-1989 RAL Turn off sound at system critical exit
;
;==============================================================================
;
;   DESCRIPTION:
;	This device attempts to prevent a VM from turning on the speaker
;	and leaving it enabled for a long time.  This can happen if, for
;	example, the user ALT+TABs away from a non-background VM that is
;	making noise.  Since the program will not run again for a long time
;	(until the user ALT+TABs back) the speaker will remain enabled.  To
;	prevent this (and other possible speaker-on-forever problems) this
;	device will detect that the speaker has been enabled at task-switch
;	time and will schedule a time-out of 2.5 seconds.  If the sound "owner"
;	runs again within this amount of time, the speaker will remain enabled.
;	If the time-out occurs then the speaker will be shut off and the old
;	sound owner's state will be set to "forced off" so that it can be
;	turned back on again if the VM is ever run again.
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc

	Create_VSD_Service_Table EQU 1	    ; VSD service table created
	INCLUDE VSD.Inc


;******************************************************************************
;		V I R T U A L	D E V I C E   D E C L A R A T I O N
;******************************************************************************

	Declare_Virtual_Device VSD, 2, 0, VSD_Control, VSD_Device_ID, VSD_Init_Order


;******************************************************************************
;			       E Q U A T E S
;******************************************************************************

VSD_Sound_Port		EQU	61h		; Hardware I/O port for sound
						; enable/disable
VSD_Counter_Enable	EQU	00000001b	; Bit enables counter
VSD_Counter_Enable_Bit	EQU	0
VSD_Data		EQU	00000010b	; Sound "data" bit
VSD_Data_Bit		EQU	1

VSD_Max_Tone_Length	EQU	2500		; 1 Tone may last 2.5 seconds

;
;   Equates used for VSD_CB_State.
;
VSD_State_Off		EQU	0		; VM not making noise
VSD_State_On		EQU	1		; VM is making noise
VSD_State_Forced_Off	EQU	2		; VM WAS making noise but we
						; turned it off

;******************************************************************************
;		       D A T A	 S T R U C T U R E S
;******************************************************************************

VSD_CB_Struc STRUC
VSD_CB_State		db	?		; Current state for VM
VSD_CB_Struc ENDS				; (see equates above)


;******************************************************************************
;			    L O C A L	D A T A
;******************************************************************************

VxD_DATA_SEG

IFDEF DEBUG
PUBLIC	VSD_CB_Offset
PUBLIC	VSD_Owner
PUBLIC	VSD_Time_Out_Handle
ENDIF

VSD_CB_Offset		dd	?		; Our offset into VM control blk
VSD_Owner		dd	0		; VM that owns sound (0=none)
VSD_Time_Out_Handle	dd	0		; Handle used to cancel time-out
VSD_Bell_On		db	FALSE		; True if we are beeping

VxD_DATA_ENDS


;******************************************************************************
;		   I N I T I A L I Z A T I O N	 C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;
;   VSD_Device_Init
;
;   DESCRIPTION:
;	This procedure simply installs a task-switch call back procedure
;	and allocates a portion of the VM control block.
;
;   ENTRY:
;	EBX = Sys_VM_Handle
;
;   EXIT:
;	Carry clear (no error)
;
;   USES:
;	EAX, ECX, EDX, ESI, Flags
;
;==============================================================================

BeginProc VSD_Device_Init

	mov	esi, OFFSET32 VSD_Task_Switch	  ; Call this procedure every time
	VMMcall Call_When_Task_Switched 	; a new VM is about to execute

	VMMcall _Allocate_Device_CB_Area, <<SIZE VSD_CB_Struc>, 0>
	test	eax, eax
	jnz	SHORT VSD_CB_OK
	Debug_Out "VSD ERROR:  Could not alloc control block data area space"
	VMMcall Fatal_Memory_Error

VSD_CB_OK:
	mov	[VSD_CB_Offset], eax		; Save control block offset

	clc
	ret

EndProc VSD_Device_Init

VxD_ICODE_ENDS


;******************************************************************************
;			      M A I N	C O D E
;******************************************************************************

VxD_LOCKED_CODE_SEG

;******************************************************************************
;
;   VSD_Control
;
;   DESCRIPTION:
;	This is the main device entry point for the Virtual Sound Device.
;	This procedure dispatches important control calls to the appropriate
;	handlers.
;
;   ENTRY:
;	EAX = Control ID
;
;   EXIT:
;	Either jumps to service routine or ignores the contorl call and
;	returns with carry clear (no error).
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc VSD_Control

	Control_Dispatch Device_Init, VSD_Device_Init
	Control_Dispatch VM_Suspend, <SHORT VSD_VM_Suspend>
	Control_Dispatch VM_Not_Executeable, <SHORT VSD_VM_Not_Executeable>
	Control_Dispatch Sys_Critical_Exit, <SHORT VSD_System_Exit>
	clc
	ret

EndProc VSD_Control

VxD_LOCKED_CODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   VSD_VM_Suspend
;
;   DESCRIPTION:
;	If a VM that is makeing noise is suspended this procedure will turn
;	it off.  We don't need to watch the resume calls since the task switch
;	procedrue will restart it when the VM is first executed.
;
;   ENTRY:
;	EBX = Handle of VM being suspended
;
;   EXIT:
;	Carry flag clear (no error)
;
;   USES:
;	EAX, EBX, Flags
;
;==============================================================================

BeginProc VSD_VM_Suspend

	cmp	ebx, [VSD_Owner]
	jne	SHORT VSD_VS_Exit
	call	VSD_VM_Not_Executeable

	Assert_VM_Handle ebx
	add	ebx, [VSD_CB_Offset]
	mov	[ebx.VSD_CB_State], VSD_State_Forced_Off

VSD_VS_Exit:
	clc
	ret

EndProc VSD_VM_Suspend


;******************************************************************************
;
;   VSD_VM_Not_Executeable
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Handle of VM begin destroyed
;
;   EXIT:
;	Carry is clear (no error)
;	If the destroyed VM was the sound owner then the sound is disabled
;	and the sound time-out is canceled.
;
;   USES:
;	EAX, Flags
;
;==============================================================================

BeginProc VSD_VM_Not_Executeable

	Assert_VM_Handle ebx

	cmp	[VSD_Owner], ebx		; Q: Destroying sound owner?
	jne	SHORT VSD_VNE_Exit		;    N: Done!
						;    Y: Reset ownership
VSD_System_Exit:
	in	al, VSD_Sound_Port		; Read the sound port
	and	al, NOT VSD_Counter_Enable OR VSD_Data
	IO_Delay				; Wait for slow hardware
	out	VSD_Sound_Port, al		; Turn sound off
	mov	[VSD_Owner], 0			; Nobody making noise
	call	VSD_Cancel_Time_Out		; Cancel any time-out

VSD_VNE_Exit:
	clc
	ret

EndProc VSD_VM_Not_Executeable


;******************************************************************************
;
;   VSD_Task_Switch
;
;   DESCRIPTION:
;	This procedure is called every time a new task is about to execute.
;	It attempts to determine wether the previously running task has
;	enabled the speaker and if so it assigns ownership of the sound
;	device to it.  It also determines wether the sound owner is being
;	re-installed in which case it cancels the current time-out.
;
;   ENTRY:
;	EAX = Handle of old Cur_VM
;	EBX = Cur_VM_Handle
;
;   EXIT:
;	Sound ownership state updated
;
;   USES:
;	EAX, EDX, ESI, Flags
;
;==============================================================================

BeginProc VSD_Task_Switch

	Assert_VM_Handle eax
	Assert_Cur_VM_Handle ebx

	mov	esi, [VSD_CB_Offset]		; ESI = Offset into ctrl block

	mov	edx, eax			; EDX = Previously running VM
	in	al, VSD_Sound_Port		; Read the sound port
	and	al, VSD_Counter_Enable OR VSD_Data  ; Mask the sound bits
	cmp	al, VSD_Counter_Enable OR VSD_Data  ; Q: Is sound enabled?
	je	SHORT VSD_TS_Sound_On		    ;	 Y: OK -- See why
						    ;	 N: Find out if OK
	cmp	[VSD_Owner], 0			; Q: Does any VM own sound?
	jne	SHORT VSD_TS_Sound_Now_Off	;    Y: It dosen't anymore
	cmp	[ebx+esi.VSD_CB_State], VSD_State_Forced_Off
	je	SHORT VSD_TS_Restart_Sound	; If sound forced off then
VSD_TS_Exit:					; restart it, else done
	ret

;------------------------------------------------------------------------------
;   Sound is now off
;------------------------------------------------------------------------------

;
;   Sound owner has stopped making noise
;
VSD_TS_Sound_Now_Off:
	call	VSD_Cancel_Time_Out		; Cancel the time-out
	xor	eax, eax
	xchg	eax, [VSD_Owner]		; Reset owner/get old owner
	Assert_VM_Handle eax
	mov	[eax+esi.VSD_CB_State], VSD_State_Off
	ret

;
;   We timed-out the sound on a VM that is about to run again.
;
VSD_TS_Restart_Sound:
	in	al, VSD_Sound_Port		; Read the sound port
	or	al, VSD_Counter_Enable OR VSD_Data;Set the right bits
	IO_Delay				; Wait for slow hardware
	out	VSD_Sound_Port, al		; Turn sound back on

	mov	[VSD_Owner], ebx		;    N: This VM owns it!
	mov	[ebx+esi.VSD_CB_State], VSD_State_On ;	Remember sound is on
	ret

;------------------------------------------------------------------------------
;   Sound is now on
;------------------------------------------------------------------------------
;
;   VM EDX is making sound IF there is not already an owner
;
VSD_TS_Sound_On:
	cmp	[VSD_Bell_On], True		; Q: Are we making this noise?
	je	SHORT VSD_TS_Exit		;    Y: Get out of here

	cmp	[VSD_Owner], 0			; Q: Already a sound owner?
	jne	SHORT VSD_TS_Test_Owner 	;    Y: See if it's this VM
	mov	[VSD_Owner], edx		;    N: This VM owns it!
	mov	[edx+esi.VSD_CB_State], VSD_State_On ;	Remember sound is on

;
;   Leaving the sound owner -- Set time-out so it won't beep forever
;
VSD_TS_Set_Time_Out:

IFDEF DEBUG
	cmp	[VSD_Time_Out_Handle], 0
	je	SHORT Time_Out_OK_To_Set
	Debug_Out "VSD ERROR:  Attempt to set time-out when other time-out pending!"
Time_Out_OK_To_Set:
ENDIF
	mov	esi, OFFSET32 VSD_Time_Out	; Call here
	mov	eax, VSD_Max_Tone_Length	; After this amount of time
	VMMcall Set_Global_Time_Out		; Set the time-out
	mov	[VSD_Time_Out_Handle], esi	; Save handle so we can cancel
	ret					; All done!

;
;   Sound is currently on and is already owned.  If we are entering the
;   current owner then cancel the time-out.  If we are leaving the current
;   owner then we must schedule an new time-out.
;
VSD_TS_Test_Owner:
	cmp	[VSD_Owner], ebx		; Q: Entering owner?
	jne	SHORT VSD_TS_Test_Leaving_Owner ;    N: See if we'er leaving it
	call	VSD_Cancel_Time_Out		;    Y: Cancel old time-out
	ret

VSD_TS_Test_Leaving_Owner:
	cmp	[VSD_Owner], edx		; Q: Leaving current owner?
	je	SHORT VSD_TS_Set_Time_Out	;    Y: Schedule a new time-out
	ret					;    N: Do nothing

EndProc VSD_Task_Switch


;******************************************************************************
;
;   VSD_Cancel_Time_Out
;
;   DESCRIPTION:
;	This procedure will cancel any time-out that is currently scheduled
;	for the VSD.  It is valid to call this procedure even if there is
;	no time-out scheduled.
;
;   ENTRY:
;	(No parameters)
;
;   EXIT:
;	Time-out has been canceled
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc VSD_Cancel_Time_Out, High_Freq

	push	esi
	xor	esi, esi
	xchg	esi, [VSD_Time_Out_Handle]
	VMMcall Cancel_Time_Out
	pop	esi
	ret

EndProc VSD_Cancel_Time_Out


;******************************************************************************
;
;   VSD_Time_Out
;
;   DESCRIPTION:
;	This procedure is called when the sound times-out.  It will reset
;	the time-out handle, disable the sound at the hardware level, set
;	the VSD_Owner to 0, and set the state of the old owner to "Forced
;	off" so that it will be restarted again if the old owner is ever
;	run again.
;
;   ENTRY:
;	(No entry parameters)
;
;   EXIT:
;	Sound is turned off.  Time-out handle reset to 0.
;
;   USES:
;	EAX, EBX, Flags
;
;==============================================================================

BeginProc VSD_Time_Out

	mov	[VSD_Time_Out_Handle], 0
	in	al, VSD_Sound_Port
	and	al, NOT (VSD_Counter_Enable OR VSD_Data)
	IO_Delay
	out	VSD_Sound_Port, al
	xor	ebx, ebx
	xchg	ebx, [VSD_Owner]
	Assert_VM_Handle ebx
	add	ebx, [VSD_CB_Offset]
	mov	[ebx.VSD_CB_State], VSD_State_Forced_Off
	ret

EndProc VSD_Time_Out


;******************************************************************************
;			       S E R V I C E S
;******************************************************************************


BeginDoc
;******************************************************************************
;
;   VSD_Get_Version
;
;   DESCRIPTION:
;	This service returns the version of the Virtual Sound Device
;
;   ENTRY:
;	None
;
;   EXIT:
;	AH = Major version number
;	AL = Minor version number
;	Carry flag clear
;
;   USES:
;	EAX, Flags
;
;==============================================================================
EndDoc

BeginProc VSD_Get_Version, SERVICE

	mov	eax, 200h
	clc
	ret

EndProc VSD_Get_Version


BeginDoc
;******************************************************************************
;
;   VSD_Bell
;
;   DESCRIPTION:
;	This service is provided so that other devices can generate a warning
;	beep.  This is usually used when the user presses an invalid key or
;	when an error occurs.  Note that this service will produce a 1/2 second
;	tone but it will return immediately (it does NOT busy wait).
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

BeginProc VSD_Bell, Service

	push	eax
	push	esi

	mov	ax, 1336
	out	42h, al
	mov	al, ah
	IO_Delay
	out	42h, al
	IO_Delay

	in	al, VSD_Sound_Port
	or	al, VSD_Counter_Enable OR VSD_Data
	IO_Delay
	out	VSD_Sound_Port, al

	mov	eax, 500
	mov	esi, OFFSET32 VSD_End_Bell
	VMMcall Set_Global_Time_Out

	mov	[VSD_Bell_On], True

	pop	esi
	pop	eax
	ret

EndProc VSD_Bell


;******************************************************************************
;
;   VSD_End_Bell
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

BeginProc VSD_End_Bell

	mov	[VSD_Bell_On], False
	in	al, VSD_Sound_Port
	and	al, NOT (VSD_Counter_Enable OR VSD_Data)
	IO_Delay
	out	VSD_Sound_Port, al
	ret

EndProc VSD_End_Bell


VxD_CODE_ENDS

	END
