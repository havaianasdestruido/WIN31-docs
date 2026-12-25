PAGE 58,132
;******************************************************************************
TITLE VTDTEXT.ASM - Text for Virtual Timer Device
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	VTDTEXT.ASM - Text for Virtual Timer Device
;
;   Version:	1.00
;
;   Date:	05-Jan-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   05-Jan-1990 RAL Text for Virtual Timer Device
;   26-Feb-1991 AC  Added "IdleVMWakeUpTime_String"
;
;==============================================================================

	.386p

	PUBLIC Sync_Time_String
	PUBLIC Timer_Int_Period_String
	PUBLIC Timer_Crit_String
	PUBLIC Trap_Timer_Ports_String
	PUBLIC IdleVMWakeUpTime_String

	.XLIST
	INCLUDE VMM.INC
	.LIST


VxD_IDATA_SEG

BeginDoc
;
; SYSTEM.INI strings
;
; SyncTime - Boolean to disable CMOS time resync.
;     Default: True
;
; TimerPeriod - mSec for base timer period. Values > 54 or == 0, will set
;		54.
;     Default: 54
;
; TimerCriticalSection - Enable critical section around timer
;			 interrupt simulation. Specifies the timeout
;			 for the critical section in mSec.
;     Default: 0 (disabled)
;
; TrapTimerPorts - Boolean to disable trapping of system timer port
;		   I/O.
;     Default: True
;
Sync_Time_String	db "SyncTime", 0
Timer_Int_Period_String db "TimerPeriod", 0
Timer_Crit_String	db "TimerCriticalSection", 0
Trap_Timer_Ports_String db "TrapTimerPorts",0
;
; Used to periodically simulate timer interrupts into VM which do not hook
; the timer interrupts and apparently are not interested in geting timer
; ticks.
;
; The switch specifies the period in seconds. However, the specified value 
; is always rounded down to a power of 2 for convinience.
;
; DEFAULT   Do not wake up periodically
;
IdleVMWakeUpTime_String	db "IdleVMWakeUpTime",0
;
EndDoc

VxD_IDATA_ENDS

	END
