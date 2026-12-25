	page	,132
;**********************************************************************
;
; BIOSCALL.ASM
; 
; (C) Copyright	Intel Corporation	1991-1992
;
; This file has all the calls to SL Enhanced BIOS
;
; Revision History
; Created		5th Dec 91		RM
; Updated		14th January 92		RM
;
;**********************************************************************

memS	equ	1
?WIN	=	0		; Disable the special windows prolog/epilog
?PLM	=	0		; Use 'C' Calling convention


.xlist
include	CMACROS.INC
include	sl.inc
.list

;**********************************************************************
; Data Segment: Definition of data segment and global variables
;**********************************************************************

sBegin	DATA
ASMIPortAddress		dw	?	; ASMI port address
SLMajorStep		db	?	; Processor stepping
sEnd

;**********************************************************************
; Code Segment
;**********************************************************************

sBegin	CODE

assumes	cs,CODE
assumes ds,DATA
	

;*********************************************************************
;
; GetCPUSpeed
;
; Description
;	This gets the current CPU speed from the BIOS
;
; Returns:
;	Current CPU Speed
;
;*********************************************************************

cProc	GetCPUSpeed, <NEAR, PUBLIC>, <bx, cx, dx>
cBegin	GetCPUSpeed
	mov	ax, INTELAPMCALL
	mov	bh, 0ch
	CallSLAPMBIOS
	cmp	bl, 1
	jnz	AutoMode
	mov	al, cl
	jmp	ExitGetCPUSpeed
AutoMode:
	mov	ax, 0
ExitGetCPUSpeed:
cEnd	GetCPUSpeed

;**************************************************************************
;
; SetCPUSpeed
;
; Description
;	Set the CPU speed
;
; Returns
;	None
;*************************************************************************

cProc	SetCPUSpeed, <NEAR, PUBLIC>, <bx, cx, dx>
	parmB	Mode
	parmB	Speed
cBegin	SetCPUSpeed
	mov	ax, INTELAPMCALL
	mov	bh, 0dh
	mov	bl, Mode
	mov	cl, Speed
	CallSLAPMBIOS
cEnd	SetCPUSpeed

;*************************************************************************
;
; GetAlarmDate
;
; Description
;	Get the Alarm date
;
; Returns:
;	FALSE - Function failed
;	TRUE  - Function successed
;
;************************************************************************

cProc	GetAlarmDate, <NEAR, PUBLIC>, <bx, cx, dx, si, di>
	parmDP DateStruct
cBegin	GetAlarmDate
	mov	ax, INTELAPMCALL
	mov	bh, 0ah
	CallSLAPMBIOS
	jc	GetAlarmDateFailed
	push	si				; Save si (century)
	mov	si, DateStruct
	mov	BYTE PTR [si].sDay, cl
	mov	BYTE PTR [si].sMonth, ch
	mov	cx, di
	mov	BYTE PTR [si].sYear, cl
	pop	di				; Pop 'century' to si
	mov	cx, di
	mov	BYTE PTR [si].sCentury, cl
	mov	ax, TRUE
	jmp	ExitGetAlarmDate
GetAlarmDateFailed:
	mov	ax, FALSE
ExitGetAlarmDate:
cEnd	GetAlarmDate
	
;************************************************************************
;
; SetAlarmDate
;
; Description
;	This function Sets the alarm date
;
; Returns
;	TRUE  - Successful
;	FALSE - Failure
;***********************************************************************

cProc	SetAlarmDate, <NEAR, PUBLIC>, <bx, cx, dx, si, di>
	parmDP	DateStruct
cBegin	SetAlarmDate
	mov	si, DateStruct
	mov	cl, BYTE PTR [si].sDay
	mov	ch, BYTE PTR [si].sMonth
	mov	bl, BYTE PTR [si].sYear
	mov	di, bx
	mov	bl, BYTE PTR [si].sCentury
	mov	si, bx
	mov	bh, 0bh
	mov	ax, INTELAPMCALL
	CallSLAPMBIOS
	jc	SetAlarmDateFails
	mov	ax, TRUE
	jmp	ExitSetAlarmDate
SetAlarmDateFails:
	mov	ax, FALSE
ExitSetAlarmDate:
cEnd	SetAlarmDate

;*************************************************************************
;
; GetAlarmTime
;
; Description
;	This function gets the alarm time from the BIOS
;
; Returns:
;	TRUE  - Successful
;	FALSE - Failure
;
;*************************************************************************

cProc	GetAlarmTime, <NEAR, PUBLIC>, <bx, cx, dx, si, di>
	parmDP	TimeStruct
cBegin	GetAlarmTime
	mov	ax, INTELAPMCALL
	mov	bh, 08h
	CallSLAPMBIOS
	jc	GetAlarmTimeFails
	mov	di, [TimeStruct]
	mov	[di].sHours, ch		; Hours in BCD
	mov	[di].sMinutes, cl		; Minutes in BCD
	mov	cx, si
	mov	[di].sSeconds, cl		; Seconds in BCD
	mov	ax, TRUE
	jmp	ExitGetAlarmTime
GetAlarmTimeFails:
	mov	ax, FALSE
ExitGetAlarmTime:
cEnd	GetAlarmTime

;*************************************************************************
;
; SetAlarmTime
;
; Description
;	This function sets the alarm time
;
; Returns:
;	None
;*************************************************************************

cProc	SetAlarmTime, <NEAR, PUBLIC>, <bx, cx, dx, si, di>
	parmDP	TimeStruct
cBegin	SetAlarmTime
	mov	ax, INTELAPMCALL
	mov	di, TimeStruct
	mov	ch, [di].sHours
	mov	cl, [di].sMinutes
	xor	bx, bx
	mov	bl, [di].sSeconds
	mov	si, bx
	mov	bh, 09h
	CallSLAPMBIOS
	jc	SetAlarmTimeFails
	mov	ax, TRUE
	jmp	ExitSetAlarmTime
SetAlarmTimeFails:
	mov	ax, FALSE
ExitSetAlarmTime:
cEnd	SetAlarmTime

;************************************************************************
;
; GetResumeStates
;
; Description
;	Get Modem ring resume and Alarm resume states
;
; Returns
;	None
;************************************************************************

cProc	GetResumeStates, <NEAR, PUBLIC>, <bx, dx>
cBegin	GetResumeStates
	mov	ax, INTELAPMCALL
	mov	bh, 06h
	CallSLAPMBIOS
	xor	ah, ah
	mov	al, bl
cEnd	GetResumeStates

;************************************************************************
;
; SetResumeStates
;
; Description
;	Set Modem ring resume and Alarm resume states
;
; Returns
;	None
;************************************************************************

cProc	SetResumeStates, <NEAR, PUBLIC>, <bx, dx>
	parmB	State
cBegin	SetResumeState
	mov	ax, INTELAPMCALL
	mov	bh, 07h
	mov	bl, [State]
	CallSLAPMBIOS
cEnd	SetResumeState

;***********************************************************************
;
; GetAutoPowerOffTimer
;
; Description
;	Get the value of the Auto power off timer in seconds
;
; Returns
;	None
;**********************************************************************

cProc	GetAutoPowerOffTimer, <NEAR, PUBLIC>, <bx, dx, si, di>
	parmDP	Timer
cBegin	GetAutoPowerOffTimer
	mov	ax, INTELAPMCALL
	mov	bh, 04h
	CallSLAPMBIOS
	mov	bx, Timer
	mov	[bx], di
	mov	[bx+2], si
cEnd	GetAutoPowerOffTimer

;**********************************************************************
;
; SetAutoPowerOffTime
;
; Description
;	Set auto power off time
;
; Returns
;	None
;*********************************************************************

cProc	SetAutoPowerOffTimer, <NEAR, PUBLIC>, <bx, dx, si, di>
	parmD	PowerOffTimer
cBegin	SetAutoPowerOffTimer
	mov	ax, INTELAPMCALL
	mov	di, WORD PTR [PowerOffTimer]
	mov	si, WORD PTR [PowerOffTimer+2]
	mov	bh, 05h
	CallSLAPMBIOS
cEnd	SetAutoPowerOffTimer

;**********************************************************************
;
; GetStandbyTimer
;
; Description
;	Get the global standby timer in seconds
;
; Returns
;	None
;**********************************************************************

cProc	GetStandbyTimer, <NEAR, PUBLIC>, <bx, dx, si, di>
	parmDP TimerValue
cBegin	GetStandbyTimer
	mov	ax, INTELAPMCALL
	mov	bh, 02h
	CallSLAPMBIOS
	mov	bx, TimerValue
	mov	[bx], di
	mov	[bx+2], si
cEnd	GetStandbyTimer

;**********************************************************************
;
; SetStandbyTimer
;
; Description
;	Set the global standby timer
;
; Returns
;	None
;**********************************************************************

cProc	SetStandbyTimer, <NEAR, PUBLIC>, <bx, dx, si, di>
	parmD TimerValue
cBegin	SetStandbyTimer
	mov	ax, INTELAPMCALL
	mov	di, WORD PTR [TimerValue]
	mov	si, WORD PTR [TimerValue+2]
	mov	bh, 03h
	CallSLAPMBIOS
cEnd	SetStandbyTimer

;**********************************************************************
;
; GetModeFlags
;
; Description
;	Get Standby/Suspend flag
;
;Returns
;	None
;**********************************************************************

cProc	GetModeFlags,	<NEAR, PUBLIC>, <bx, dx>
cBegin	GetModeFlags
	mov	ax, INTELAPMCALL
	mov	bh, 0h
	CallSLAPMBIOS
	xor	ax, ax
	mov	al, bl
cEnd	GetModeFlags

;**********************************************************************
;
; SetModeFlags
;
; Description
;	Set Standby/Suspend flag
;
;Returns
;	None
;**********************************************************************

cProc	SetModeFlags,	<NEAR, PUBLIC>, <bx, dx>
	parmB	ModeFlags
cBegin	SetModeFlags
	mov	ax, INTELAPMCALL
	mov	bh, 01h
	mov	bl, [ModeFlags]
	CallSLAPMBIOS
cEnd	SetModeFlags

;*********************************************************************
;
; IsAPMOptsSupports
;
; Description
;	This function says whether SL enhanced options are supported
;
; Returns:
;	TRUE  - SL Options supported
;	FALSE - SL Options Not supported
;
;********************************************************************

cProc 	IsAPMOptsSupported, <NEAR, PUBLIC>, <bx, cx, si, di>
cBegin	IsAPMOptsSupported
	mov	ax, INTELAPMCALL
	mov	bh, 7fh
	int	15h
	jc	APMOptsNotSupported
	cmp	bx, 'SL'
	jnz	APMOptsNotSupported
	cmp	cl, 'O'
	jnz	APMOptsNotSupported
	mov	ax, TRUE
	jmp	short APMOptsSupportExit
APMOptsNotSupported:
	mov	ax, FALSE
APMOptsSupportExit:
cEnd	IsAPMOptsSupported

;************************************************************************
;
; GetSLPortAddress
;
; Description
;	Get the port address that should be used to generate an SMI
;
; Returns:
;	None
;***********************************************************************

cProc	GetSLPortAddress, <NEAR, PUBLIC>, <bx, si>
cBegin	GetSLPortAddress
	mov	ax, INTELAPMCALL
	mov	bh, 7eh
	int	15h
	mov	si, dataOFFSET ASMIPortAddress
	mov	[si], bx
	mov	si, dataOFFSET SLMajorStep
	shr	al, 4
	mov	BYTE PTR [si], al
cEnd	GetSLPortAddress

;**********************************************************************
;
; GetCurDate
;
; Description
;	This function gets the current date
;
; Returns:
;	None
;**********************************************************************

cProc	GetCurDate, <NEAR, PUBLIC>, <cx, dx, si, ds>
	parmD	DateStruct
cBegin	GetCurDate
	mov	ah, 2Ah			; DOS Get date fuction
	int	21h			; Call DOS
	mov	si, WORD PTR [DateStruct]
	mov	ax, WORD PTR [DateStruct+2]
	mov	ds, ax
	mov	[si].sDay, 0
	mov	[si].sMonth, 0
	mov	BYTE PTR [si].sDay, dl
	mov	BYTE PTR [si].sMonth, dh
	mov	[si].sYear, cx
cEnd	GetCurDate

;**********************************************************************
;
; GetCurTime
;
; Description
;	This function gets the current time using DOS function 2Ch
;
; Returns:
;	None
;**********************************************************************

cProc	GetCurTime, <NEAR, PUBLIC>, <cx, dx, si, ds>
	parmD TimeStruct
cBegin	GetCurTime
	mov	ah, 2Ch			; DOS Get Time Function
	int	21h			; Call DOS
	mov	si, WORD PTR [TimeStruct]
	mov	ax, WORD PTR [TimeStruct+2]
	mov	ds, ax
	mov	[si].sHours, 0
	mov	[si].sMinutes, 0
	mov	[si].sSeconds, 0
	mov	BYTE PTR [si].sHours, ch
	mov	BYTE PTR [si].sMinutes, cl
	mov	BYTE PTR [si].sSeconds, dh
cEnd	GetCurTime

sEnd	CODE
END
