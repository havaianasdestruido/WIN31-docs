	page	,132
;**********************************************************************
;
; PWR.ASM
;
; (C) Copyright Intel Corporation. 1991-92
;
; Created		5th  December 91	Radesh Manian
; Update		14th January  92	RM
;
;**********************************************************************

memS	equ	1
?WIN	=	0		; Enable the special windows prolog/epilog
?PLM	=	0		; The calling convention is C

.xlist
include	CMACROS.INC
include	power.inc
.list

;**********************************************************************
; Data Segment: Definition of data segment and global variables
;**********************************************************************

sBegin	DATA

APIDespatcher	dd	?		; Address of VAPMD's API despatcher

PMAPMCodeSeg	dw	?		; 16-bit protected mode APM BIOS
PMCodeSegOff	dw	?		; offset in APM BIOS code segment
PMAPMDataSeg	dw	?		; 16-bit protected mode APM BIOS
					; data segment

BaseSel		dw	?		; Base selector
incr		dw	?		; Value to add to get next selector
BIOSEntryPoint	dd	?		; Entry point to 16-bit protected mode
					; APM BIOS

Old28hVector	dd	?		; Original Int 28h vector
Old2fhVector	dd	?		; Original Int 2fh vector
RTCDate		dd	?		; Current date in RTC
SaveAX		dw	?		; Used by the macros SWITCHTONEWSTACK
					; and SWITCHTOOLDSTACK to save 'ax'

RealModeReg	RegStruct	<>	; Register Data structure that is
					; used to call the DPMI Simulate
					; Real Mode Interrupt call

OldStack	dd	?		; ss:sp of the old stack

externW	cIDFlags
externD	SegmentSelector
externB BatteryInfo
externW	sDOSAPMState
externW	wStackTop

sEnd

sBegin	CODE

assumes	cs,CODE
assumes ds,DATA

;***************************************************************************
;
; CallAPMBIOS
;
; Description:
;	o In standard mode
;		- The APM BIOS is called using the 16-Bit Protected mode
;		  interface or the real mode int 15h interface depending
;		  'UseRealMode' switch. The real mode 15h interface is used
;		  if the BIOS does not support 16-bit protected mode
;		  interface
;
;		- Provide a 1 K stack for use by the APM BIOS
;
;	o In enhanced mode
;		- Call the VPOWERD API VPOWERD_Call_APM_BIOS 
;
; Returns:
;
;***************************************************************************

CallAPMBIOS	proc	near
	push	dx
	test	_cIDFlags, STANDARDMODE		; Q: Windows running in std mode
	jz	CallVPOWERD			;    N: Call the VxD 
	test	_cIDFlags, USEREALMODE		; Q: Use real mode interface ?
	jz	Call16BitInterface		;    N: Use 16-Bit protected
						;       interface
	int	15h				; Use int 15h calls
	jmp	short ExitCallAPMBIOS
Call16BitInterface:
	SWITCHTONEWSTACK			; Set up a 1 K stack
	call	dword ptr [BIOSEntryPoint]	; Call 16-bit protected mode
	SWITCHTOOLDSTACK			; Restore stack
	jmp	short ExitCallAPMBIOS
CallVPOWERD:
	mov	dx, VPOWERD_Call_APM_BIOS	; Call VPOWERD API
	call	dword ptr [APIDespatcher]
ExitCallAPMBIOS:
	pop	dx
	ret
CallAPMBIOS	endp

;*********************************************************************
;
; DisconnectAPM
;
; Description
;	This function disconnect APM BIOS connection
;
; Returns
;	TRUE  - Disconnect successful
;	FALSE - Disconnect failed
;
;*********************************************************************

cProc	DisconnectAPM, <FAR, PUBLIC>, <bx, cx, si, di>
cBegin	DisconnectAPM
	mov	ax, DISCONNECT
	mov	bx, SYSTEMBIOS
	call	CallAPMBIOS
	jc	DisconnectFailed
	mov	ax, TRUE
	jmp	ExitDisconnectAPM
DisconnectFailed:
	mov	ax, FALSE
ExitDisconnectAPM:
cEnd	DisconnectAPM

;*********************************************************************
;
; GetPMEvent
;
; Description
; 	This function gets the next pending PM event from the PM BIOS
;
; Returns:
;	if successful
;		PM Event Code
;	else
;		Returns	80h - No pending events
;		
;*********************************************************************

cProc	GetPMEvent, <FAR, PUBLIC>, <bx, cx>
cBegin	GetPMEvent
	mov	ax, GETPMEVENTCODE
	call	CallAPMBIOS
	jc	NoPMEvents
	mov	ax, bx				; Return the PM Event
	jmp	ExitGetPMEvent
NoPMEvents:
	mov	ax, 80h				; Make sure that 03h is
						; not returned
ExitGetPMEvent:
cEnd	GetPMEvent

;**************************************************************************
;
; IdleInt
;
; Description:
;
; 	This routine handles the idle interrupt 28h. Windows kernel
; 	would issue this interrupt whenever Windows is idle. The ISR
;	would put the CPU in idle state by calling the APM BIOS function
; 	'cpu idle'. 
;
; This ISR should be in a fixed segment ???
;
;**************************************************************************

IdleInt:
	push	ax				; Save registers
	push	ds

	mov	ax, _DATA			; Set up data segment
	mov	ds, ax

	;
	; Set up a new stack
	;
	mov	ax, ss
	mov	WORD PTR [OldStack+2], ax 	; Save old stack
	mov	WORD PTR [OldStack], sp
	mov	ax, [_wStackTop]
	push	ds
	pop	ss				; Interrupts are disabled till
						; the end of next instruction
	mov	sp, [_wStackTop]

	mov	ax, CPUIDLE
	test	[_cIDFlags], USEREALMODE
	jnz	UseInt15h
	call	dword ptr [BIOSEntryPoint]
	jmp	short ExitIdleInt
UseInt15h:
	int	15h
ExitIdleInt:

	;
	; Restore Old Stack
	;
	mov	ax, WORD PTR [OldStack+2]
	push	ax
	pop	ss				; Interrupts are disabled till
						; the end of next instruction
	mov	sp, WORD PTR [OldStack]

ifdef	IDLEBEEPS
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
endif

	pop	ds				; Restore the registers
	pop	ax
	iret


;**************************************************************************
;
; GetResumeCount
;
; Description
;	This function calls the DOS Power Management driver to find out
;	whether any suspend/resumes events occured when the user was in
;	the DOS Box.
;	Since Windows currently does not recognize the new DOS Power API
;	'Get Stats' and since this call needs a buffer in DOS memory
;	it cannot be directly called from Windows. Therefore the DPMI
;	'Simulate Real Mode Interrept' call is used. The DOS memory
;	is allocated using 'GlobalDOSAlloc' call.
;	
;	Note!!!!
;	This call should be simplified by removing the DPMI call once
;	Windows recognizes DOS Power API's
;
; Returns:
;	Resume Count Returned by the Get Stats call - if call is successful
;	0 - if Get Stats call fails 
;		Should we return 1 so that if for some reason the GetStats
;		call fails and Supend/Resume events have occured in the DOS
;		box we are covered ???
;
;**************************************************************************

cProc	GetResumeCount, <PUBLIC>, <bx, cx, si, di, ds, es>
cBegin	GetResumeCount
	mov	ax, ds
	mov	es, ax					; es:di points to real
	mov	di, dataOFFSET [RealModeReg]		; mode Register struct
	mov	[di].rss, 0				; Use real mode stack
	mov	[di].rsp, 0				; supplied by DPMI host
	mov	word ptr [di].rflags, 0			; Clear carry
	mov	word ptr [di].reax, 5481h		; Get Stat Function #
	mov	word ptr [di].rebx, APMSTATSBIT		; Info Level
							; 1 - APM Statistics
	mov	word ptr [di].recx, 2			; real mode buffer size
	mov	ax, word ptr [_SegmentSelector+2]
	mov	[di].rds, ax				; ds:esi ptr to real
	mov	word ptr [di].resi, 0			; mode buffer
	mov	cx, 0					; # of words to copy frm
							; protected mode to real
							; mode stack
	mov	bh, 0					; Ingored by DPMI
							; implementation that
							; run V86 mode
	mov	bl, 2fh					; Interrupt number
	mov	ax, 300h				; Simulate real mode int
	int	31h					; Call DPMI
	jc	GetStatsFails

	mov	si, 0
	mov	ax, word ptr [_SegmentSelector]
	push	ds
	mov	ds, ax
	mov	ax, [si].RESUME_COUNT			; Get the Resume count
	pop	ds
	jmp	QuitGetStats
GetStatsFails:
	mov	ax, 0h
QuitGetStats:
cEnd	GetResumeCount

;**************************************************************************
;
; DisableDOSPowerExe
;
; Description:
;	Disable the DOS Power Management
;
; Returns:
;	Power State of DOS before it was disabled
;
;*************************************************************************

cProc	DisableDOSPowerExe, <FAR, PUBLIC>, <bx>
cBegin	DisableDOSPowerExe
	mov	ax, 5401h
	mov	bh, 1h			; Set Power Status
	mov	bl, 0h			; Disable firmware support
	int	2fh
	xor	ax, ax
	mov	al, bh			; Return PM state before call
cEnd	DisableDOSPowerExe

;*************************************************************************
;
; EnableDOSPowerExe
;
; Description:
;	o Restore the DOS Power State to the value its original value
;
; Returns:
;	None
;*************************************************************************

cProc	EnableDOSPowerExe, <FAR, PUBLIC>, <bx>
	parmW PowerControlBits
cBegin	EnableDOSPowerExe
	mov	ax, 5401h
	mov	bh, 1h					; Set Power State
	mov	bl, BYTE PTR [PowerControlBits]
	int	2fh
cEnd	EnableDOSPowerExe

;************************************************************************
;
; EnablePM
;
; Description
;	This function enables advanced power management functionality
;
; Returns:
;	None
;
;************************************************************************

cProc	EnablePM, <FAR, PUBLIC>, <bx, cx>
cBegin	EnablePM
	mov	ax, ENABLEDISABLEPM
	mov	bx, 0ffffh
	mov	cx, 1				; Enable Power Management
	call 	CallAPMBIOS
cEnd	EnablePM


;************************************************************************
;
; HookInt2fh
;
; Description
;	Hook int 2f to trap all calls to DOS Power Management and fail
;	them
;
; Returns:
;	None
;***********************************************************************

cProc	HookInt2fh, <FAR, PUBLIC>, <bx, dx, ds, es>
cBegin	HookInt2fh
	; Save the current interrupt vector for int 2fh
	mov	ax, 352fh			; Get interrupt vector function
	int	21h
	mov	WORD PTR [Old2fhVector], bx	; Save int 2f vector
	mov	WORD PTR [Old2fhVector+2], es

	; Set the new interrupt vector for int 2f
	mov	ax, cs
	mov	ds, ax
	mov 	dx, codeOFFSET Int2fh
	mov	ax, 252fh			; Set interrupt Vector function
	int	21h
cEnd	HookInt2fh


;*****************************************************************************
;
; Int2fh
;
; Description
;	o Fail all the calls to the DOS Power driver. Later these
;	  APIs may be simulated by this driver
;
;	Note:
;	Since the Code has to be ROMable we cannot write into code
;	segment using aliases. Therefore we cannot save the original
;	int 2fh handler in the code segment so that it can be used
;	by the handler to jump to the original int 2f ISR.
;	To jump to the original int 2fh handler:
;		First reserve 4 bytes of space on the stack
;		Push bp and move sp to bp to create a new stack frame
;		Push ax and ds on to the stack
;		make the data segment addressable
;		Copy the address of the original int 2f vector to the
;		4 reserved bytes in the stack.
;		pop off ds, ax and bp from the stack
;		Now the stack has the address of the original int 2f ISR
;		execute retf to jump to the original ISR
;
; Assumptions:
;	o Int 2f function '54h' is exclusively reserved for DOS
;	  Power Management
;
;*****************************************************************************

Int2fh:
	cmp	ah, 54h
	jnz	ChainToPrevHandler
	stc
	iret
ChainToPrevHandler:
	sub	sp, 4				; Allocate 4 bytes in stack
	push	bp
	mov	bp, sp
	push	ax
	push	ds
	mov	ax, _DATA
	mov	ds, ax
	mov	ax, WORD PTR [Old2fhVector+2]
	mov	[bp+4], ax
	mov	ax, WORD PTR [Old2fhVector]
	mov	[bp+2], ax
	pop	ds
	pop	ax
	pop	bp
	retf

;**************************************************************************
;
; Restore2fhVector
;
; Description:
;	o This function restores the original DOS int 2f vector
;
; Returns:
;	None
;*************************************************************************

cProc	Restore2fhVector, <FAR, PUBLIC>, <ds, dx>
cBegin	Restore2fhVector
	mov	dx, WORD PTR [Old2fhVector]
	mov	ax, WORD PTR [Old2fhVector+2]
	mov	ds, ax
	mov	ax, 252fh				; Set interrupt vector
	int	21h
cEnd	Restore2fhVector

;************************************************************************
;
; SetPowerState
;
; Description
;	The function calls the APM BIOS function 'SetPowerState'.
;
; Returns:
;	TRUE  - Successful
;	FALSE - Failure
;
;************************************************************************

cProc	SetPowerState, <FAR, PUBLIC>, <bx, cx>
	parmW	state
cBegin	SetPowerState
	mov	ax, SETPOWERSTATECODE
	mov	bx, PMDEVICES
	mov	cx, state
	call 	CallAPMBIOS
	jc	SetStateFails
	mov	ax, TRUE
	jmp	ExitSetPowerState
SetStateFails:
	mov	ax, FALSE
ExitSetPowerState:
cEnd	SetPowerState

;************************************************************************
;
; DisablePM
;
; Description
;	This function enables advanced power management functionality
;
; Returns:
;	None
;
;************************************************************************

cProc	DisablePM, <FAR, PUBLIC>, <bx, cx>
cBegin	DisablePM
	mov	ax, ENABLEDISABLEPM
	mov	bx, 0ffffh
	mov	cx, 0				; Disable Power Management
	call 	CallAPMBIOS
cEnd	DisablePM

sEnd	CODE

createSeg	_UITEXT, UICODE, WORD, PUBLIC, CODE

sBegin	UICODE

assumes	cs,UICODE
assumes ds,DATA

;**********************************************************************
;
; GetPowerStatus
;
; Description:
;	o This gets the system current power status
;
; Returns:
;	if successful returns
;		Initialize BatteryInfo struct
;			AC Line status
;			Battery status
;			Remaining battery life
;		AX = TRUE
;	else
;		AX = ffh
;
;**********************************************************************

cProc	GetPowerStatus, <NEAR, PUBLIC>, <bx, cx, si>
cBegin	GetPowerStatus
	mov	ax, GETPOWERSTATUSCODE
	mov	bx, PMDEVICES
	int	15h
	jc	GetPowerStatusFails
	mov	si, dataOFFSET [_BatteryInfo]
	mov	[si].ACLineStatus, bh
	mov	[si].BatteryStatus, bl
	mov	[si].BatteryLife, cl
	mov	ax, TRUE
	jmp	ExitGetPowerStatus
GetPowerStatusFails:
	mov	ax, 0ffh
ExitGetPowerStatus:
cEnd	GetPowerStatus
sEnd	UICODE

createSeg	_POLL, POLLCODE, WORD, PUBLIC, CODE

sBegin	POLLCODE

assumes	cs,POLLCODE
assumes ds,DATA


;***********************************************************************
;
; NotifyVPOWERD
;
; Description:
;	The VPOWERD API Notify_PM_Events is called so that VPOWERD
;	can notify the following PM events to other VxDs
;		Suspend Request
;		Normal Resume
;		Critical Resume
;
; Returns:
;	TRUE : Successful
;	FALSE: Failure
;
;***********************************************************************

cProc	NotifyVPOWERD, <PUBLIC>, <dx>
	parmW	pMessage
cBegin	NotifyVPOWERD
	mov	dx, VPOWERD_Notify_PM_Events	; Notify PM Events to other VxDs
	xor	ax, ax
	mov	ax, pMessage
	call	[APIDespatcher]
	jc	FailEvent
	mov	ax, PWR_OK
	jmp	Success
FailEvent:
	mov	ax, PWR_FAIL
Success:
cEnd	NotifyVPOWERD

;**************************************************************************
;
; NotifyDOSApps
;
; Description:
;	This function notifies the DOS of the PM Events
;
; Returns:
;	80 - Request rejected
;	TRUE - Request OKayed
;
;*************************************************************************

cProc	NotifyDOSApps,	<FAR, PUBLIC>,	<bx>
	parmW	RequestType
cBegin	NotifyDOSApps
	mov	ax, 530bh			; Event Broadcast API
	mov	bl, BYTE PTR RequestType
	mov	bh, 0
	int	2fh
	cmp	bh, 80h
	jz	AppRejectsRequest
	mov	ax, TRUE
	jmp	ExitNotifyDOSApps
AppRejectsRequest:
	xor	ah, ah
	mov	al, bh
ExitNotifyDOSApps:
cEnd	NotifyDOSApps

;*********************************************************************
;
; ResetSystemTime
;
; Description
;	This routine reads the RTC and resets the time and date after
;	resume
;
;	o Get the current time from RTC and convert the time from BCD to
;	  binary
;
;	o Convert time to timer ticks and reset timer ticks using BIOS
;	  interrupt '1ah'
;
;	o Compare the RTC and DOS dates. If they differ then set the
;	  DOS date using the RTC date.
;
; Returns:
;	TRUE : Successful
;	FALSE: Failure
;
;*********************************************************************

cProc	ResetSystemTime, <PUBLIC>, <cx, dx>
cBegin	ResetSystemTime

	test	_cIDFlags, POWEREXEPRESENT
	jz	UseDOSandBIOSCalls
	int	6ch			; Call Power.Exe it will do the rest
	mov	ax, TRUE
	jmp	ExitResetSystemTime
UseDOSandBIOSCalls:
	;
	; Get the current time from RTC and set timer ticks
	;
	clc				; Clear carry - Donot remove this
	mov	ah, 2			; Get time from RTC
	int	1ah
	jnc	ConvertTimeToHex
	jmp	ClockStopped
ConvertTimeToHex:
	mov	al, ch
	call	ConvertBCDtoHex		; Convert hours in BCD to binary
	mov	ch, al
	mov	al, cl
	call	ConvertBCDtoHex		; Convert minutes in BCD to binary
	mov	cl, al
	mov	al, dh
	call	ConvertBCDtoHex		; Convert seconds in BCD to binary
	mov	dh, al

	;
	; Convert date to timer ticks
	; Input  cx:dx
	; Output cx:dx
	
	call	ConvertTimetoTicks
	
	;
	; Set timer ticks using BIOS call 1ah
	;
					; cx:dx has timer ticks
	mov	ah, 1h			; Set timer tick count
	int	1ah

	;
	; If the current time is very close to Midnight (11:59:59) then 
	; wait till the midnight is passed before reading the date from
	; the RTC 
	; 
	; while (tickcount > 0x18009C)	// Less than 20 ticks to 12:00 PM
	;	read tick count
	;	


CheckForMidnight:
	cmp	cx, MAXTICKCOUNT1
	jl	CheckDate
	cmp	dx, MAXTICKCOUNT2
	jl	CheckDate
	mov	ah, 0
	int	1ah				; Read tick count
	jmp	SHORT CheckForMidnight

CheckDate:
	;
	; Get the date from RTC using BIOS interrupt 1a function 4
	;

	clc				; Clear carry - Donot remove this
					; If carry is set some BIOSs donot
					; bother to reset it even though the
					; BIOS call is successful
	mov	ah, 4			; BIOS Function Get Date
	int	1ah
	jc	ClockStopped
	mov	al, ch
	call	ConvertBCDtoHex		; convert century in BCD to binary
	mov	ch, al
	mov	al, cl
	call	ConvertBCDtoHex		; convert year in BCD to binary
	mov	cl, al
	mov	al, dh
	call	ConvertBCDtoHex		; convert month in BCD to binary
	mov	dh, al
	mov	al, dl
	call	ConvertBCDtoHex		; convert day in BCD to binary
	mov	dl, al

	mov	al, 100			; year = century * 100 + year
	mul	ch
	mov	ch, 0
	add	cx, ax

	mov	WORD PTR [RTCDate], cx
	mov	WORD PTR [RTCDate+2], dx

	;
	; Get DOS Date
	;
	mov	ah, 2ah
	int	21h

	cmp	WORD PTR [RTCDate], cx		; compare year
	jnz	ResetDate
	cmp	BYTE PTR [RTCDate+2], dl	; Compare day
	jnz	ResetDate
	cmp	BYTE PTR [RTCDate+3], dh	; Compare month
	jz	DateOK

ResetDate:

	;
	; Set DOS date
	;

	mov	cx, WORD PTR [RTCDate]		; Current Year
	mov	dx, WORD PTR [RTCDate+2]	; Current Day and Month
	mov	ah, 2bh
	int	21h
	cmp	al, 0
	jnz	CannotResetDate

DateOK:
	mov	ax, TRUE
	jmp	ExitResetSystemTime
CannotResetDate:
ClockStopped:
	mov	ax, FALSE
ExitResetSystemTime:
cEnd	ResetSystemTime

;*************************************************************************
;
; ConvertBCDtoHex
;
; Description
; 	This function converts BCD to binary
;
;*************************************************************************

cProc	ConvertBCDtoHex, <NEAR>, <cx>
cBegin	ConvertBCDtoHex
	mov	ah, al
	and	al, 0fh
	mov	cl, 4
	shr	ah, cl
	aad
cEnd	ConvertBCDtoHex

;*************************************************************************
;
; ConvertTimetoTicks
;
; Description:
; 	This function converts the time CX:DX to timer ticks
; 	The ticks are returned in cx:dx
;
;************************************************************************


cProc	ConvertTimetoTicks, <NEAR>, <bx>
cBegin	ConvertTimetoTicks

; first convert from hour,min,sec,hund. to
; total number of 100th of seconds

	mov	al,60
	mul	ch		;hours to minutes
	mov	ch,0
	add	ax,cx		;total minutes
	mov	cx,6000 	;60*100
	mov	bx,dx		;get out of the way of the multiply
	mul	cx		;convert to 1/100 sec
	mov	cx,ax
	mov	al,100
	mul	bh		;convert seconds to 1/100 sec
	add	cx,ax		;combine seconds with hours and min.
	adc	dx,0		;ripple carry
	mov	bh,0
	add	cx,bx		;combine 1/100 sec
	adc	dx,0

;	dx:cx is time in 1/100 sec

	xchg	ax,dx
	xchg	ax,cx		;now time is in cx:ax
	mov	bx,59659
	mul	bx		;multiply low half
	xchg	dx,cx
	xchg	ax,dx		;cx->ax, ax->dx, dx->cx
	mul	bx		;multiply high half
	add	ax,cx		;combine overlapping products
	adc	dx,0
	xchg	ax,dx		;ax:dx=time*59659
	mov	bx,5
	div	bl		;divide high half by 5
	mov	cl,al
	mov	ch,0
	mov	al,ah		;remainder of divide-by-5
	cbw
	xchg	ax,dx		;use it to extend low half
	div	bx		;divde low half by 5
	mov	dx,ax
				; cx:dx is now number of ticks in time
cEnd	ConvertTimetoTicks

sEnd	POLLCODE


createSeg	_INIT, INITCODE, WORD, PUBLIC, CODE

sBegin	INITCODE

assumes	cs,INITCODE
assumes ds,DATA

;***************************************************************************
;
; GetVPOWERDAPIDespatcher
;
; Description:
;	This function gets the entry point to the VPOWERD API despatcher
;
; Returns:
;	TRUE  - Successful
;	FALSE - Failure
;
;***************************************************************************

cProc	GetVPOWERDAPIDespatcher, <PUBLIC>, <bx, dx, di, es>
cBegin	GetVPOWERDAPIDespatcher

	;
	; Get the Address of the VPOWERD's API despatcher
	; This should be done only in enhanced mode
	;
	mov	ax, 1684h			; Get Device API Entry Point
	mov	bx, VPOWERD_Device_ID		; VPOWERD device ID
	int	2fh
	mov	ax, es
	or	ax, di
	jz	APIIsNotSupported
	mov	WORD PTR APIDespatcher, di	; Save API address
	mov	WORD PTR APIDespatcher+2, es

	mov	ax, TRUE			; Return success
	jmp	ExitGetAPIDespatcher
APIIsNotSupported:
	mov	ax, FALSE			; Return failure
ExitGetAPIDespatcher:

cEnd	GetVPOWERDAPIDespatcher

;****************************************************************************
;
; IsVPOWERDCorrectlyInit
;
; Description:
;	This function calls the VPOWERD to check whether it is initialized
; correctly
;
; Returns:
;	True  - Successful
;	False - Failure
;***************************************************************************

cProc	IsVPOWERDCorrectlyInit, <PUBLIC>, <dx>
cBegin	IsVPOWERDCorrectlyInit
	mov	dx, VPOWERD_Is_Inititalized 		; Call VPOWERD API
	call	dword ptr [APIDespatcher]
	jc	VPOWERDNotCorrectlyInit
	mov	ax, TRUE
	jmp	short ExitIsVPOWERDInit
VPOWERDNotCorrectlyInit:
	mov	ax, FALSE
ExitIsVPOWERDInit:
cEnd	IsVPOWERDCorrectlyInit

;******************************************************************************
;
; IsAPMSupported
;
; Purpose:
;	o Check whether APM BIOS is installed
;
; Returns:
;	TRUE:  APM BIOS installed
;	FALSE: APM BIOS not installed
;	
;******************************************************************************

cProc	IsAPMSupported, <PUBLIC>, <bx, cx, di, ds>
	parmD	flags			; Long pointer
cBegin	IsAPMSupported
	mov	ax, INSTALLATIONCHECK	; APM Installation Check Function
	mov	bx, SYSTEMBIOS		; System BIOS
	int	15h
	jc	APMNotSupported
	cmp	bx, POWERMANAGEMENT	; Q: bx = 'PM' ?
	jnz	APMNotSupported		;    N: No APM BIOS
	mov	di, OFF_flags		; offset
	mov	ax, SEG_flags		; segment
	mov	ds, ax
	mov	[di], cx		; Save the flags
	mov	ax, TRUE
	jmp	short ExitIsAPMSupported
APMNotSupported:
	mov	ax, FALSE
ExitIsAPMSupported:
cEnd	IsAPMSupported

;**********************************************************************
;
; EstablishInt15Connection
;
; Description:
; 	Establishes a co-operative interface with the APM
; 	BIOS using the 'int 15h' interface
;
; Returns:
;	TRUE  - Successful
;	FALSE - Connection failed
;
;**********************************************************************

cProc	EstablishInt15hConnection, <PUBLIC>, <bx>
cBegin	EstablishInt15hConnection
	mov	ax, CONNECTINT15		; Real Mode connect function
	mov	bx, SYSTEMBIOS			; Device ID - System Bios
	int	15h
	jc	ConnectInt15Failed
	mov	ax, TRUE
	jmp	short ExitConnectInt15
ConnectInt15Failed:
	mov	ax, FALSE
ExitConnectInt15:
cEnd	EstablishInt15hConnection

;**********************************************************************
;
; Establish16BitConnection
;
; Description:
;	This function establishes a co-operative connection with
;	the APM BIOS
;
; Returns:
;	TRUE  - Connection successful
;	FALSE - Connection failed
;
;**********************************************************************

cProc	Establish16BitConnection, <PUBLIC>, <bx, cx, dx, si, di>
cBegin	Establish16BitConnection
	mov	ax, PMCONNECT16BIT
	mov	bx, SYSTEMBIOS
	int	15h
	jnc	Connect16BitSuccess
	jmp	Connect16BitFailed
Connect16BitSuccess:

	test	_cIDFlags, DESCRIPTORSBUILT
	jz	BuildDescriptors
	mov	ax, TRUE
	jmp	Exit16BitConnection

BuildDescriptors:
	;
	; Save the physical address at which the BIOS dispatch routine
	; is available
	;

	mov	[PMAPMCodeSeg], ax
	mov	[PMCodeSegOff], bx
	mov	[PMAPMDataSeg], cx

	;
	; Allocate two consecutive LDT Descriptors. One for the data
	; segment and one for the code segment. The DPMI 'Allocate LDT
	; descriptors' function is used.
	;

	mov	ax, 0h			; DPMI API # for Allocate LDT Descriptor
	mov	cx, 2h			; Number of descriptor to allocate
	int	31h			; Call DPMI
	jnc	short DescAllocSuccess1
	jmp	Connect16BitFailed
DescAllocSuccess1:
	mov	[BaseSel], ax		; Save Base Selector

	;
	; Initialize a far pointer to the 16-bit protected mode APM BIOS
	; entry point
	;
	mov	WORD PTR [BIOSEntryPoint+2], ax
	mov	ax, [PMCodeSegOff]
	mov	WORD PTR [BIOSEntryPoint], ax

	mov	ax, 3h			; Get Next Selector Increment Value
	int	31h			; Function always succeeds
	mov	incr, ax		; Save the Increment value

	;
	; Build the descriptor for the 16 bit APM BIOS code segment
	;

	;
	; Calculate the linear address of PMAPMCodeSeg:0
	; The linear address in returned in cx:dx
	;

	cCall	FindLinearAddr,	<PMAPMCodeSeg>

	;
	; Set Segment Base Address
	;
					; cx:dx has the linear address
	mov	ax, 7h			; DPMI Set segment base address API
	mov	bx, [BaseSel]		; Selector
	int	31h
	jnc	SetBaseSuccess1
	jmp	DescBuildFails
SetBaseSuccess1:

	;
	; Calculate the linear address of DSSeg16Bit:0
	; The linear address in returned in cx:dx
	;

	cCall	FindLinearAddr,	<PMAPMDataSeg>

					; cx:dx has the linear address
	mov	ax, 7h			; DPMI Set segment base address API
	mov	bx, BaseSel		; 
	add	bx, incr		; Add incr to base selector
	int	31h
	jnc	SetBaseSuccess2
	jmp	DescBuildFails
SetBaseSuccess2:

	;
	; Set Segment Limit
	;

	mov	cx, 0			; cx:dx is the segment limit
	mov	dx, 0ffffh		; set it to 64K
	mov	ax, 8h			; DPMI Set Segment Limit API
	mov	bx, BaseSel		; Selector - 16 bit code segment
	int	31h
	jc	DescBuildFails

					; cx:dx is already set to 64K
	mov	ax, 8			; DPMI Set Segment Limit API
	add	bx, incr		; Selector - Data segment
	int	31h
	jc	DescBuildFails

	;
	; Set Descriptor Access Rights
	;

	mov	ax, cs			; Get the current CPL
	and	ax, 03h
	mov	cl, 5h
	shl	al, cl			; shift current CPL left to bits 6 & 5
	or	al, CODEACCESSRIGHTS	; Or CPL into the access rights
	mov	cl, al
	mov	ax, 9h			; DPMI Set access rights API
	mov	bx, BaseSel		; Code segment selector
	int	31h
	jc	DescBuildFails

	mov	ax, cs			; Get the current CPL
	and	ax, 03h
	mov	cl, 5h
	shl	al, cl			; shift current CPL left to bits 6 & 5
	or	al, DATAACCESSRIGHTS	; Or CPL into the access rights
	mov	cl, al
	mov	ax, 9h			; DPMI Set access rights API
	mov	bx, BaseSel
	add	bx, incr		; Data segment selector
	int	31h
	jc	DescBuildFails

	or	[_cIDFlags], DESCRIPTORSBUILT
	mov	ax, TRUE
	jmp	short Exit16BitConnection
DescBuildFails:
	;
	; Free the allocated descriptors
	;
	mov	ax, 1h				; Free LDT descriptor API
	mov	bx, [BaseSel]			; selector to free
	int	31h
Connect16BitFailed:
	mov	ax, FALSE
Exit16BitConnection:
cEnd	Establish16BitConnection

;************************************************************************
;
; Establish32BitConnection
;
; Description:
;	o Establish 32 bit interface connection with the APM BIOS
;	  using int 15h. Since the descriptors have already been
;	  initialized there is no need to call VPOWERD
;
; Returns:
;	TRUE  : Connection successful
;	FALSE : Connection failed
;
;************************************************************************

cProc	Establish32BitConnection, <PUBLIC>, <bx, cx, dx, si, di>
cBegin	Establish32BitConnection
	mov	ax, PMCONNECT32BIT		; Protected mode code
	mov	bx, SYSTEMBIOS			; Device ID - System BIOS
	int	15h
	jc	Connect32BitFailed
	mov	ax, TRUE
	jmp	Exit32BitConnection
Connect32BitFailed:
	mov	ax, FALSE
Exit32BitConnection:
cEnd	Establish32BitConnection


;*************************************************************************
;
; HookInt28h
;
; Description
; 	o This function hooks interrupt 28h so that the driver can
;	  listen to idle calls in Windows Standard mode. This interrupt
;	  is not hooked in Enhanced mode.
;
; Returns:
;	None
;
;************************************************************************

cProc	HookInt28h, <PUBLIC>, <bx, dx, ds, es>
cBegin	HookInt28h
	; Save the current interrupt vector for int 28h
	mov	ax, 3528h			; Get interrupt vector function
	int	21h				; Call DOS
	mov	WORD PTR [Old28hVector], es	; Save int28h interrupt vector
	mov	WORD PTR [Old28hVector+2], bx

	; Set the new interrupt vector for int 28
	mov	ax, _TEXT			; The current cs can be used ???
	mov	ds, ax
	mov 	dx, codeOFFSET IdleInt		; Offset
	mov	ax, 2528h			; Set interrupt Vector function
	int	21h				; Call DOS
cEnd	HookInt28h


;**************************************************************************
;
; Restore28hVector
;
; Description
; 	Restore the original int 28h vector
;
; Returns:
;	None
;
;**************************************************************************

cProc	Restore28hVector, <FAR, PUBLIC>, <dx, ds>
cBegin	Restore28hVector
	mov	dx, WORD PTR [Old28hVector+2]
	mov	ax, WORD PTR [Old28hVector]
	mov	ds, ax
	mov	ax, 2528h			; Set interrupt vector
	int	21h				; Call DOS
cEnd	Restore28hVector

;*************************************************************************
;
; VxDDOSPowerPresent
;
; Description:
;	This function calls VPOWERD to findout whether DOS Power
;	Management driver is installed
;
; Returns:
;	TRUE  : Power Management Driver Installed
;	FALSE : Power Management Driver Not Installed
;
;*************************************************************************

cProc	VxDDOSPowerPresent, <PUBLIC>, <dx>
cBegin	VxDDOSPowerPresent
	mov	dx, VPOWERD_Check_DOS_Power
	call	[APIDespatcher]
cEnd	VxDDOSPowerPresent

;*************************************************************************
;
; DOSPowerExePresent
;
; Description
;	Check whether DOS Power Management driver is installed
;
; Return:
;	TRUE  : DOS Power Management driver installed
;	FALSE : DOS Power Management driver not installed
;
;************************************************************************

cProc	DOSPowerExePresent, <PUBLIC>, <bx>
cBegin	DOSPowerExePresent
	mov	ax, 5400h			; Install Check API 
	int	2fh
	cmp	ax, 5400h
	jz	NoPowerExe
	cmp	bx, POWERMANAGEMENT		; Q: bx = 'PM' ?
	jnz	NoPowerExe			;    N: Power Exe not installed
	mov	ax, TRUE
	jmp	ExitDOSPowerExePresent
NoPowerExe:
	mov	ax, FALSE
ExitDOSPowerExePresent:
cEnd	DOSPowerExePresent

;***************************************************************************
;
; FindLinearAddr
;
; Description
;	o This function computes the 20 bit linear address given the
;	  segment and offset address
;
; Returns:
;	20-bit linear address in cx:dx
;
;***************************************************************************

cProc	FindLinearAddr,	<NEAR>, <bx>
	parmW	SegmentAddr
cBegin	FindLinearAddr
	mov	ax, SegmentAddr			; Move segment address to ax
	mov	dx, ax				; Copy segment address to dx
	mov	cl, 4
	shl	dx, cl				; Shift segment address left
						; by 4 bits
	mov	cl, 12
	shr	ax, cl				; Shift segment address right
						; by 12 bits
	mov	cx, ax
cEnd	FindLinearAddr

sEnd	INITCODE

END
