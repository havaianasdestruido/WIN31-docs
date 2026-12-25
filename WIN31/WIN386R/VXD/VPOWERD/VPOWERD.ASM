PAGE 58,132
;****************************************************************************
TITLE VPOWERD - Virtual Advanced Power Management Device
;****************************************************************************
;
;   (C) Copyright Intel Corp., 1991-1992
;
;   Title:	VPOWERD.ASM - Virtual Advanced Power Management Device
;
;   Date:	05-Dec-1991
;
;   Author:	JCL & MR
;
;----------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --------  ---------------------------------------------------
;   05-Dec-91   JCL & MR  Original
;   14-Jan-92	MR	  Fixed a bug in the real mode initialization
;   12-Feb-92	MR	  Moved the code in SYS_VM_INIT to DEVICE_INIT
;			  The DOS power.exe interrupts (int 2f function 3)
;			  calls are trapped. The calls are failed by
;			  returning a carry
;			  The 32 bit selector's, for the 32-bit APM BIOS
;			  code segment, base address was incorrectly
;			  initialized to point to the 32-bit APM BIOS
;			  entry point (segment + offset). This has been
;			  correctly set using the real segment base address
;			  returned by the 32-Bit connect call.
;****************************************************************************

	.386p

;****************************************************************************
;			      I N C L U D E S
;****************************************************************************

	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE VPOWERD.Inc
	.LIST

;***************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;***************************************************************************

Declare_Virtual_Device 	VPOWERD, 3, 1, VPOWERD_Control, VPOWERD_Device_ID, \
			VPOWERD_Init_Order,, VPOWERD_PM_API_Handler

VPOWERD_DOS_Power_State equ VPOWERD_DDB.DDB_Reference_Data

;***************************************************************************
;			  L O C A L   D A T A
;***************************************************************************

VxD_LOCKED_DATA_SEG

dwReturnFlag		dd	?	; This flag would be set by other
					; VxDs to PWR_FAIL if they want to
					; fail the suspend request

PM32BitCodeSeg		dw	?	; Real Mode segment address of
					; 32-bit APM BIOS Code Segment
PM32BitOffset		dd	?	; offset of 32-bit APM BIOS Code
PM16BitCodeSeg		dw	?	; Real Mode segment address of
					; 16-bit APM BIOS code segment
PMDataSeg		dw	?	; Real Mode address of APM BIOS
					; data segment

BIOSEntryPoint		df	?	; Protected mode far address of
					; 32-bit APM BIOS entry point

VPOWERD_Init_Flag	db	?	; Indicates whether VPOWERD is
					; successfully initialized
VxD_LOCKED_DATA_ENDS

;***************************************************************************
;		R E A L    M O D E   I N I T I A L I Z A T I O N
;***************************************************************************


VxD_REAL_INIT_SEG

;******************************************************************************
;
; VPOWERD_Init
;
; DESCRIPTION
;	- Fail the driver load if BIOS does not support APM
;	- Fail the driver load if APM BIOS does not support 32-bit protected
;	  mode interface
;	- Check for the presence of DOS APM driver 'power.exe' and disable
;	  the DOS Power Driver if it is installed. Also save the state of
;	  the DOS Power driver before it was disabled.
;
; ENTRY:
;	CS = DS = ES = segment of loaded code and data
;	IP = specified entry point or 0
;	SI = environment segment, passed to the loader from MS-DOS
;	AX = VMM version number
;	BX = flags
;		bit 0: duplicate device ID already loaded
;		bit 1: duplicate ID was from the INT 2f device list
;		bit 2: this device is from the INT 2f device list
;	EDX = reference data from INT 2f response, or 0
;
; EXIT:
;	Success:
;		AX = Device_Load_Ok
;		BX = 0 (No Exclusion table)
;		SI = 0 (No Instance data)
;		EDX = DOS Power state (Reference Data)
;		      if DOS Power driver is installed
;		      	Bit 31 - Set (1)
;			Bits 0 & 1 - DOS power state before it was disabled
;		      else
;			Bit 31 - Clear (0)
;
;	Failure
;		AX = Abort_Device_Load + No_Fail_Message
;
;******************************************************************************


BeginProc	VPOWERD_Init
 
	; Check whether vpowerd.386 is already loaded
	test	bx, Duplicate_Device_ID
	jnz	SHORT  InstCheckFailed		; Already loaded ?

	;
	; Check for existance of APM BIOS and also check for 32-bit
	; protected mode APM BIOS support
	;

	mov	ax, INSTALLATIONCHECK		; APM Installation Check
	mov	bx, SYSTEMBIOS			; Device is System BIOS
	int	15h				; Call BIOS
	jc	SHORT InstCheckFailed
	cmp	bx, POWERMANAGEMENT		; Q: Is bx = 'PM' ?
	jnz	SHORT InstCheckFailed		;    N: Donot load VPOWERD
	and	cx, APM32BITBIOSSUPPORT		; Q: Does BIOS Support 32-bit
						;    interface ?
	jz	SHORT InstCheckFailed		;    N: Donot load VPOWERD

	xor	edx, edx
	call	IsDOSPowerExeInstalled		; Q: DOS APM driver installed?
	jc	SHORT DOSPowerExeNotInstalled	;    N:
	call	DisableDOSPowerExe		; Q: Disable DOS APM ?
	jc	SHORT InstCheckFailed		;    N: Donot load VPOWERD
	mov	dl, al				; Save DOS Power State
	bts	edx, 31				; Set 31st bit to indicate
						; that power.exe is installed

DOSPowerExeNotInstalled: 

	;
	; Connect to 32-bit Protected mode APM BIOS 
	; This is to ensure that the connection does
	; not fail at a later stage. This connection
	; is again attempted when VPOWERD is processing
	; Sys_Device_Init message. If the connection fails at
	; that point it would be too late to prevent the
	; the loading of VPOWERD. 
	; The reasons are
	;    a.	VPOWER routine hooks into the idle chain
	;	at Sys_Critical_Init time. There is no way
	; 	to unhook this.
	;	So if the vpowerd.386 is not present after
	;	after hooking into the idle chain the system
	;	will crash
	;    b. Also VPOWERD should hook the idle first so that
	;	it see the idle only after all the other VxDs
	;	are idle. This prevents us from hooking into
	;	the idle chain at Sys_Device_Init time after
	;	making sure that the connect is successful.
	;
	; 

	push	edx				; Save DX
	mov	ax, APM32BITCONNECT		; 32-bit protected mode connect
	mov	bx, SYSTEMBIOS
	int	15h
	pop	edx				; Restore DX
	jc	SHORT InstCheckFailed
	
	;
	; Disconnect 32-bit Protected mode APM BIOS
	;
	mov	ax, APMDISCONNECT
	mov	bx, SYSTEMBIOS
	int	15h
	jc	SHORT InstCheckFailed

ReturnSuccess:
	xor	bx, bx				; no exclusion table
	xor	si, si				; no instance data table
	mov	ax, Device_Load_Ok		; Return success
	jmp	SHORT VPOWERDInitExit

InstCheckFailed:
	xor	bx, bx				; no exclusion table
	xor	si, si				; no instance data table

ifdef DEBUG
	mov	ax, Abort_Device_Load		; Donot load the PM portion
else
	mov	ax, Abort_Device_Load+No_Fail_Message
						; Donot load the PM portion
						; and donot display error
endif

VPOWERDInitExit:
	ret

;**************************************************************************
;
; IsDOSPowerExeInstalled
;
; DESCRIPTION:
;	This routine checks whether the DOS Power Management driver is
; installed.
;
; ENTRY:
;	
; EXIT:
;	if Power.exe is installed
;		Clear carry
;	else
;		Set carry
;
;***************************************************************************

IsDOSPowerExeInstalled:
	push	bx

	mov	ax, 5400h		; DOS APM Install check API Function
	int	2fh
	cmp	ax, 5400h		; Q: Is ax = 5400h ?
	jz	SHORT NoPowerExe	;    N: Power.exe not installed
	cmp	bx, 'PM'		; Q: Is bx = 'PM' ?
	jnz	SHORT NoPowerExe	;    N: Power.exe not installed
	clc				;    Y: Power.exe installed; clear carry
	jmp	SHORT ExitIsPowerInstalled
NoPowerExe:
	stc
ExitIsPowerInstalled:

	pop	bx
	ret

;***************************************************************************
;
; DisableDOSPowerExe
;
; DESCRIPTION:
;	Disable DOS Power Management so that it does not conflict with
;	Windows Power Management
;
; ENTRY:
;
; EXIT:
;	if Successful
;		Clear carry
;		AH - DOS Power state before disable call
;	else
;		Set carry
;
;***************************************************************************

DisableDOSPowerExe:
	push	bx

	mov	ax, 5401h		; DOS APM API - Power Control
	mov	bh, 1h			; Set Power Status
	mov	bl, 0h			; Disable firmware support & idle
					; detection
	int	2fh
	jc	SHORT DisableFails
	clc
	mov	al, bh			; Return power status before call
	jmp	SHORT ExitDisableDOSPowerExe
DisableFails:
	stc				; Set Power Status Fails
ExitDisableDOSPowerExe:
	pop	bx
	ret


EndProc		VPOWERD_Init

VxD_REAL_INIT_ENDS

;***************************************************************************
;	I N I T I A L I Z A T I O N    C O D E
;***************************************************************************

VxD_ICODE_SEG

;***************************************************************************
;
;   VPOWERD_Sys_Critical_Init
;
;   DESCRIPTION:
;	The VPOWERD has declared a low initialization order to
;	to hook into the idle chain first and thereby ensure that
;	it is always at the end of the idle chain.
;	
;	VPOWERD would see the idle call only if Windows is idle
;	and none of the VxDs has consumed the idle. This ensures
;	that Windows is really idle when the VPOWERD see's an
;	idle call.
;
;   ENTRY:
;	EBX = System VM handle
;
;   EXIT:
;
;	The carry flag is set or cleared by the Call_When_Idle function
;
;	If carry clear then
;	    Success
;	else
;	    Fail VPOWERD Load
;
;   USES:
;	ESI flags
;
;***************************************************************************

BeginProc VPOWERD_Sys_Critical_Init

	;
	; Have time-slicer call us back when all VMs are idle 
	;

	mov	 esi, OFFSET32 VPOWERD_VM_Idle
	VMMcall  Call_When_Idle

	clc
	ret

EndProc	VPOWERD_Sys_Critical_Init

;**************************************************************************
;
; VPOWERD_Device_Init
;
; DESCRIPTION:
;	o Establish 32-bit protected mode interface connection  with
;	  the APM BIOS.
;
;	  Allocate three consecutive descriptors to point to the APM
;	  BIOS 32-bit code, 16-bit code and data respectively.
;
;	  The VPOWERD hooks on to the idle chain at Sys_Critical_Init
;	  time. So if the 32-bit connect call fails the VPOWERD load
;	  cannot be aborted since there is no way to unhook the
;	  idle processing routine from the idle chain. So this routine
;	  always returns with carry clear. It uses a flag (VPOWERD_Init_Flag)
;	  is used to indicate the success or failure of this routine.
;	
;	o The DOS Power Management Interrupt 2fh is hooked in the V86 
;	  interrupt chain and all the calls to the DOS power.exe are
;	  failed. DOS Power calls should be emulated in a later version
;	  of the VxD.
;
; ENTRY:
;	EBX - System VM Handle
;
; EXIT:
;	if successful
;		VPOWERD_Init = TRUE
;	else
;		VPOWERD_Init = FALSE
;
;	Always clear carry. Setting carry would abort the VPOWERD load
;	and crash the system on the an idle call
;
;
;***************************************************************************

BeginProc VPOWERD_Device_Init
	pushad

	;
	; Establish 32-bit protected mode interface with the APM BIOS
	;

	Push_Client_State
	VMMcall	Begin_Nest_Exec

	mov	[ebp.Client_AX], APM32BITCONNECT	; APM 32-bit interface
							; connect API
	mov	[ebp.Client_BX], SYSTEMBIOS
	mov	eax, 15h
	VMMcall	Exec_Int				; Call APM BIOS
	bt	[ebp.Client_Flags], CF_Bit
	jc	VPOWERD_Connect_Failed
	mov	ax, [ebp.Client_AX]
	mov	[PM32BitCodeSeg], ax		; Save 32-bit APM BIOS segment
	mov	eax, [ebp.Client_EBX]
	mov	[PM32BitOffset], eax		; Offset of 32-bit APM BIOS
						; entry point
	mov	ax, [ebp.Client_CX]
	mov	[PM16BitCodeSeg], ax		; Save 16-bit APM BIOS segment
	mov	ax, [ebp.Client_DX]
	mov	[PMDataSeg], ax			; Save data segment
	Pop_Client_State
	VMMcall	End_Nest_Exec

	;
	; Allocate descriptors for APM BIOS code and data segments
	;

	; Get linear address of 32-bit protected mode APM BIOS entry point

	movzx	eax, [PM32BitCodeSeg]
	shl	eax, 4				; Shift segment addr left by 4
;	add	eax, [PM32BitOffset]		; Add offset to get linear addr

 	VMMCall	_BuildDescriptorDWORDs, <eax,\
					 SEGMENTLIMIT,\
					 DESCTYPECODE,\
					 DESCSIZE32BITCODE,\
					 BDDExplicitDPL>
	;
	; Allocate 32-bit code selector
	;

	VMMCall	_Allocate_GDT_Selector, <edx, eax, 0>
	cmp	eax, 0
	jz	VPOWERD_Device_Init_Failed

	;
	; Initialize a far pointer to the 32-bit protected mode APM BIOS
	; entry point
	;

	mov	WORD PTR [BIOSEntryPoint+4], ax
	mov	eax, [PM32BitOffset]
	mov	DWORD PTR [BIOSEntryPoint], eax
	
	;
	; Allocate descriptor for APM BIOS 16-bit code
	;

	movzx	eax, [PM16BitCodeSeg]
	shl	eax, 4				; 20 bit base address
						; offset is '0'
	VMMCall	_BuildDescriptorDWORDs, <eax,\
					 SEGMENTLIMIT,\
					 DESCTYPECODE,\
					 0h,\
					 BDDExplicitDPL>

	;
	; Allocate 16 bit date segement
	;

	VMMCall	_Allocate_GDT_Selector, <edx, eax, 0>
	cmp	eax, 0
	jz	SHORT VPOWERD_Device_Init_Failed

	;
	; Allocate descriptor for APM BIOS protected mode data segment
	;

	movzx	eax, [PMDataSeg]
	shl	eax, 4					; 20 bit base address
							; Offset is 0

	VMMCall	_BuildDescriptorDWORDs, <eax,\
					 SEGMENTLIMIT,\
					 DESCTYPEDATA,\
					 0h,\
					 BDDExplicitDPL>

	VMMCall	_Allocate_GDT_Selector, <edx, eax, 0>
	cmp	eax, 0
	jz	SHORT VPOWERD_Device_Init_Failed

	mov	[VPOWERD_Init_Flag], True
	jmp	SHORT VPOWERD_Hook_Int2f

VPOWERD_Connect_Failed:
	Pop_Client_State
	VMMcall	End_Nest_Exec
VPOWERD_Device_Init_Failed:
	
	mov	[VPOWERD_Init_Flag], False
	jmp	SHORT Exit_VPOWERD_Device_Init

VPOWERD_Hook_Int2f:
	;
	; Check whether the DOS Power.Exe is installed
	;

	bt	VPOWERD_DOS_Power_State, 31
	jnc	SHORT Exit_VPOWERD_Device_Init

	;
	; Hook DOS Power Management interrupt (Int 2f Function 54h)
	;
	mov	eax, 2fh			; Interrupt number
	mov	esi, OFFSET32 Int2f_Handler
	VMMcall	Hook_V86_Int_Chain

Exit_VPOWERD_Device_Init:
	popad
	clc
	ret
EndProc	VPOWERD_Device_Init
 
VxD_ICODE_ENDS

VxD_CODE_SEG

;**************************************************************************
;
; VPOWERD_Sys_VM_Terminate
;
; DESCRIPTION:
;	If the DOS Power driver is installed retore it original power
;	state before exiting Windows
;
; ENTRY:
;	EBX : System VM Handle
;
; EXIT:
;
;***************************************************************************

BeginProc VPOWERD_Sys_VM_Terminate
	bt	VPOWERD_DOS_Power_State, 31
	jnc	SHORT No_DOS_Power_Exe

	btc	VPOWERD_DOS_Power_State, 31	; Reset the flag.
						; The 2fh interrupt hook would
						; pass the simulated interrupt
						; 2fh to the DOS power driver
						; if this flag is reset
	mov	eax, VPOWERD_DOS_Power_State
	mov	bh, 1
	mov	bl, al
	mov	ax, 5401h
	VxDint	2fh
No_DOS_Power_Exe:
	clc
	ret

EndProc	VPOWERD_Sys_VM_Terminate

VxD_CODE_ENDS

;***************************************************************************
;	D E V I C E    C O N T R O L    P R O C E D U R E
;***************************************************************************

VxD_LOCKED_CODE_SEG
;***************************************************************************
;
;   VPOWERD_Control
;
;   DESCRIPTION:
;	This is the Virtual Advanced Power Management Device's control procedure.
;
;   ENTRY:
;	EAX = Control call ID
;
;   EXIT:
;	If carry clear then
;	    Successful
;	else
;	    Control call failed
;
;   USES:
;
;**************************************************************************

BeginProc VPOWERD_Control

IFDEF	DEBUG1
	Trace_Out	'VPOWERD_Control function....'
ENDIF

	Control_Dispatch Sys_Critical_Init, 	VPOWERD_Sys_Critical_Init
	Control_Dispatch Device_Init, 		VPOWERD_Device_Init
	Control_Dispatch Sys_VM_Terminate, 	VPOWERD_Sys_VM_Terminate

	clc					; Ignore other control calls
	ret

EndProc VPOWERD_Control

;***************************************************************************
;
; Int2f_Handler
;
; DESCRIPTION:
;	Interrupt handler for software interrupt '2fh'.
;	All DOS Power Management function ah = 54h  are failed
;	except the Power Installation check. The Power Installation
;	check function is passed down the chain and would be handled
;	by the DOS Power Management Driver. All other non power management
;	functions are passed down the interrupt chain.
;
; ENTRY:
;	EBP = Points to client registers
;
; EXIT:
;	Return with carry SET to reflect the interrupt to the next
;	handler in the interrupt chain or
;	Return with carry CLEAR to consume the interrupt
;
; ASSUMES:
;	Only the DOS Power Management functions use the function code
;	54h.
;
;***************************************************************************

BeginProc Int2f_Handler, High_Freq
	push	eax
	mov	eax, [ebp.Client_EAX]		; Function 54h ?
	cmp	ah, 54h
	je	SHORT	Simulate_Power_Call	; Y: Simulate the power.exe call
	pop	eax
Pass_Int_Down_The_Chain:
	stc					;    N: Pass to next handler
	ret
Simulate_Power_Call:
	pop	eax
	bt	VPOWERD_DOS_Power_State, 31
	jnc	SHORT Pass_Int_Down_The_Chain
	or	[ebp.Client_EFlags], CF_Mask	; Set client carry flag
	clc					; Consume interrupt
	ret
EndProc Int2f_Handler
	

;***************************************************************************
;
;   VPOWERD_VM_Idle
;
;   DESCRIPTION:
;	VPOWERD must declare a low initialization order value to position
;	itself at the end of the idle chain.  When it is invoked,
;	VPOWERD_VM_Idle will call APM BIOS directly to handle "idle".
;
;   ENTRY:
;	EBX = System VM Handle
;
;   EXIT:
;	Return with carry CLEAR to 'eat' the call-back and indicate
;	that the Idle has been consumed
;
;   USES:
;
;***************************************************************************

BeginProc VPOWERD_VM_Idle, High_Freq

IFDEF	DEBUG1
	Trace_Out	'CPU Idle Detected'
ENDIF
	cmp	[VPOWERD_Init_Flag], True
	jnz	SHORT DonotCallBIOS

	mov	eax, APM_BIOS_CPUIDLE
	call	FWORD PTR [BIOSEntryPoint]

IFDEF IDLEBEEPS
	mov	al, 3
	out	61h, al
	push	cx
	mov	cx, 10
IdleLoop:
	nop
	nop
	loop	IdleLoop
	pop	cx
	mov	al, 0
	out	61h, al
ENDIF

DonotCallBIOS:

	clc
	ret

EndProc VPOWERD_VM_Idle

VxD_LOCKED_CODE_ENDS

VxD_CODE_SEG

;**********************************************************************
;  A P I   R O U T I N E S
;**********************************************************************

VPOWERD_API_Call_Table LABEL DWORD
	dd	OFFSET32 VPOWERD_PM_API_Get_Version
	dd	OFFSET32 VPOWERD_PM_API_Event_Notify
	dd	OFFSET32 VPOWERD_PM_API_Call_APM_BIOS
	dd	OFFSET32 VPOWERD_PM_API_Get_DOS_Power_State
	dd	OFFSET32 VPOWERD_PM_API_Get_Init_Flag
VPOWERD_Max_API_Function = ($ - VPOWERD_API_Call_Table) / 4 - 1

;***************************************************************************
;
;   VPOWERD_PM_API_Handler
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Handle of VM that called API
;	EBP -> Client register structure
;
;   EXIT:
;	Client registers and flags may be altered
;
;   USES:
;
;**************************************************************************

BeginProc VPOWERD_PM_API_Handler


IFDEF	DEBUG1
	Trace_Out	'VPOWERD_PM_API_Handler...'
ENDIF

	VMMcall Test_Sys_VM_Handle		; Q: Called from Windows?
	jne	SHORT VPOWERD_PM_API_Failed 	;    N: Fail it

	movzx	eax, [ebp.Client_DX]
	cmp	eax, VPOWERD_Max_API_Function	; Q: Is this a valid function?
	ja	SHORT VPOWERD_PM_API_Failed
	jmp	VPOWERD_API_Call_Table[eax*4]

VPOWERD_PM_API_Failed:
	or	[ebp.Client_EFlags], CF_Mask
	ret

VPOWERD_PM_API_Success:
	and	[ebp.Client_EFlags], NOT CF_Mask
	ret

EndProc VPOWERD_PM_API_Handler


;***************************************************************************
;
;   VPOWERD_PM_API_Get_Version
;
;   DESCRIPTION:
;	Return the VPOWERD version 
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP = Client register structure
;	Client_CS:IP = Intruction following API call
;
;   EXIT:
;	Client_AX = 310h
;	Client carry flag clear
;
;   USES:
;
;*************************************************************************

BeginProc VPOWERD_PM_API_Get_Version

	mov	[ebp.Client_AX], 310h
	jmp	VPOWERD_PM_API_Success

EndProc VPOWERD_PM_API_Get_Version


;***************************************************************************
;
;   VPOWERD_PM_API_Event_Notify
;
;   DESCRIPTION:
;	APM installable driver calls this routine to notify the
;	occurence of a power event. This routine will then notify
;	all the other VxDs via the System_Control service by sending
;	system control message "Power_Event" to all VxDs. On system
;	control entry, registers should be initialized as follows:
;
;	EAX = Power_Event
;	EBX = NULL
;	ESI = Appropriate PWR_xxx event notification message
;	EDI = Pointer to DWORD return value (dwReturnFlag)
;	EDX = Not defined
;
;	The VxDs that do not wish to fail a suspend request should
;	simply return from the System_Control call. VxDs can fail
;	a suspend request by ORing PWR_FAIL to variable whose address
;	is specified by EDI register. No VxD should return from any
;	Power_Event System_Control call with the carry set. This
;	ensures that all the Power Aware VxDs hear the notification.
;
;   ENTRY:
;	Client_DX = 1
;	Client_AX = PWR_xxx event
;
;   EXIT:
;	If Power_Event call sucessful then
;	    clear client carry flag
;	else
;	    set client carry flag
;
;   USES:
;
;***************************************************************************

BeginProc VPOWERD_PM_API_Event_Notify

ifdef DEBUG
	Trace_Out	'VPOWERD_PM_API_Event_Notify...'
endif

	mov	eax, Power_Event
	xor	ebx, ebx
	xor	edx, edx
	mov	[dwReturnFlag], PWR_OK
	mov	edi, OFFSET32  dwReturnFlag
	movzx	esi, [ebp.Client_AX]  		; PWR_xxx
	VMMCall	System_Control

ifdef 	DEBUG
	cmp	[dwReturnFlag], PWR_FAIL
	jnz	short XX_Success
	Trace_Out	'VPOWERD: Request Failed'
	jmp	short XX_Continue
XX_Success:
	Trace_Out	'VPOWERD: Request Successful'
XX_Continue:

endif

	cmp	[dwReturnFlag], PWR_FAIL
	jz	VPOWERD_PM_API_Failed
	jmp	VPOWERD_PM_API_Success

EndProc VPOWERD_PM_API_Event_Notify

;***************************************************************************
;
;   VPOWERD_PM_API_Call_APM_BIOS
;
;   DESCRIPTION:
;	The APM installable driver calls the APM BIOS functions using
;	the Power Management VxD thru this API call. This allow the
;	the APM BIOS to use privilaged instructions (since the VxD
;	allows the BIOS to run in ring 0). Also since the APM BIOS
;	is called from the VxD there would be no traps on the I/O
;	ports.
;
;	Note:
;	Currently the APM BIOS functions that are called thru this
;	API interface use the following registers:
;	AX, BX, CX  - for Input
;	AX, BX, CX  - for Output
;
;	To save extra unnecessary code we simply load ax, bx, cx
;	for all APM BIOS function and we copy ax, bx and cx to
;	the client registers. Most of the functions donot use all
;	the three registers. Also the 32-bit interface connect
;	function uses ebx and dx. The output values are not used
;	by the installable power driver. Similary the 16-bit
;	interface connect function uses dx is not called by the
;	power driver.
;	
;	The installable power routines which use this API always
;	save bx and cx registers
;
;   ENTRY:
;	EBX       = Current VM Handle
;	EBP       = Client Register structure
;	Client_DX = 2
;	Client_AX = APM BIOS Function code
;	Client_BX = Parameter for APM BIOS
;	Client_CX = Parameter for APM BIOS
;
;   EXIT:
;	If client carry flag clear then
;	    Successful
;	else
;	    Failed
;
;   USES:
;
;***************************************************************************

BeginProc VPOWERD_PM_API_Call_APM_BIOS

ifdef DEBUG1
	Trace_Out	'VPOWERD_PM_API_Call_APM_BIOS...'
Endif

	mov	ax, [ebp].Client_AX		; Init ax with Client AX
	mov	bx, [ebp].Client_BX		; Init bx with Client BX
	mov	cx, [ebp].Client_CX		; Init cx with Client CX
	
	; Call the APM BIOS
	call	FWORD PTR [BIOSEntryPoint]
	
	jc	SHORT FunctionFails
	and	[ebp].Client_EFlags, NOT CF_Mask
	jmp	SHORT CopyOutputToClientRegs

FunctionFails:
	or	[ebp].Client_EFlags, CF_Mask

CopyOutputToClientRegs:
	mov	[ebp].Client_AX, ax
	mov	[ebp].Client_BX, bx
	mov	[ebp].Client_CX, cx

	ret

EndProc VPOWERD_PM_API_Call_APM_BIOS

;**************************************************************************
;
; VPOWERDPM_API_Get_DOS_Power_State
;
; DESCRIPTION
;	This function returns the Power state of the DOS Power Management
;	driver before it was disabled by this VxD
;	
; ENTRY:
;	EBX       = Current VM Handle
;	EBP       = Client Register structure
;
; EXIT:
;	if Power.Exe is installed
;		Client_AX = True
;	else
;		Client_AX = False
;
; USES:
;
;**************************************************************************

BeginProc VPOWERD_PM_API_Get_DOS_Power_State
	mov	eax, [VPOWERD_DOS_Power_state]
	bt	eax, 31				; Test whether 31st bit is set
	jnc	SHORT PowerExeNotInstalled	; Q: Power Exe installed
	mov	[ebp.Client_AX], 1		;    Y: Return TRUE
	ret
PowerExeNotInstalled:
	mov	[ebp.Client_AX], False		;    N: Return FALSE
	ret
EndProc	VPOWERD_PM_API_Get_DOS_Power_State

;***************************************************************************
;
; VPOWERD_PM_API_Get_Init_Flag
;
; DESCRIPTION:
;	The installable driver calls this API to check whether VPOWERD
;	is correctly initialized
;
; ENTRY:
;	EBX = Handle of VM that called API
;	EBP = Client Register Structure
;
; EXIT
;	if VPOWERD_Init_Flag = TRUE then
;		Clear client carry flag
;	else
;		Set client carry flag
;
; USES:
;
;****************************************************************************

BeginProc VPOWERD_PM_API_Get_Init_Flag

ifdef DEBUG
	Trace_Out	'VPOWERD_PM_API_Get_Init_Flag...'
Endif

	cmp	[VPOWERD_Init_Flag], True
	jc	VPOWERD_PM_API_Failed
	jmp	VPOWERD_PM_API_Success

EndProc VPOWERD_PM_API_Get_Init_Flag

VxD_CODE_ENDS

	END		VPOWERD_Init
