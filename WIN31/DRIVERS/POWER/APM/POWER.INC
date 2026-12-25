;****************************************************************************
;
; Power.Inc
;
; Equates, Macros and structures used in pwr.asm
;
;***************************************************************************

;***************************************************************************
;	E Q U A T E S
;***************************************************************************

TRUE			equ	1
FALSE			equ	0

POWERMANAGEMENT		equ	'PM'

POWEREXEPRESENT		equ	04h		; Set if DOS APM Driver
						; power.exe is installed
STANDARDMODE		equ	010h
DESCRIPTORSBUILT	equ	0400h		; Set if descriptors for use by
						; the APM BIOS is already built
USEREALMODE		equ	0100h		; Set if APM BIOS int 15
						; interface should be used in
						; Windows Standard mode
						; instead of 16-bit protected
						; mode interface

APMSTATSBIT		equ	1h

;
; APM BIOS function codes
;

INSTALLATIONCHECK	equ	5300h
CONNECTINT15		equ	5301h
PMCONNECT16BIT		equ	5302h
PMCONNECT32BIT		equ	5303h
DISCONNECT		equ	5304h
CPUIDLE			equ	5305h
CPUBUSY			equ	5306h
SETPOWERSTATECODE	equ	5307h
ENABLEDISABLEPM		equ	5308h
GETPOWERSTATUSCODE	equ	530Ah
GETPMEVENTCODE		equ	530Bh

;
; Device IDs
;

SYSTEMBIOS		equ	00h
PMDEVICES		equ	01h		; ALL Power Managed devices

;
; Power states
;

READY			equ	00h
STANDBY			equ	01h
SUSPEND			equ	02h
OFF			equ	03h

;
; The Maximum value of tick minus 20 (i.e., 18009Ch)
;

MAXTICKCOUNT1		equ	18h
MAXTICKCOUNT2		equ	009Ch

;
; Device ID of the counterpart (VPOWERD) virtual device. This
; should have same value as in VMM.INC. Better include VMM.INC
; once this device ID is include in it.
;

VPOWERD_Device_ID	equ	00026h		; Device ID for VPOWERD

PWR_OK			equ	0	;  Successful/donot care return value
PWR_FAIL		equ	-1	;  Return value; fail power event


;
; Power Management VxD VPOWERD API's function codes
;

VPOWERD_Get_Version		equ	0	; Get VPOWERD version
VPOWERD_Notify_PM_Events	equ	1	; Notify PM Events to other VxDs
VPOWERD_Call_APM_BIOS		equ	2	; Call APM BIOS from ring 0
VPOWERD_Check_DOS_Power		equ	3	; Get DOS Power State before
						; it was disabled by VPOWERD
VPOWERD_Is_Inititalized		equ	4	; Check whether VPOWERD is
						; correctly initialized

; Access rights for the 16-bit protected mode APM BIOS Code segment
CODEACCESSRIGHTS	equ	9ah		; Bit 0 - Cleared - Not Accessed
						; Bit 1 - Set     - Readable
						; Bit 2 - Cleared - non-conform
						; Bit 3 - Set     - Code Segment
						; Bit 4 - Must be 1
						; Bits 5 & 6 - Currently 0 -
						; 	should = caller's CPL
						; Bit 7 - Set     - Present

; Access rights for the protected mode APM BIOS Data segment
DATAACCESSRIGHTS	equ	92h		; Bit 0 - Cleared - Not Accessed
						; Bit 1 - Set     - Read/Write
						; Bit 2 - Cleared - Expand Up
						; Bit 3 - Set     - Data Seg
						; Bit 4 - Must be 1
						; Bits 5 & 6 - Currently 0 -
						; 	should = caller's CPL
						; Bit 7 - Set     - Present

;******************************************************************************
;	M A C R O S
;******************************************************************************

;
; Switch to a new stack. This macro is used to switch to a new stack
; of modest size just before calling the APM BIOS in Windows Standard
; mode
;

SWITCHTONEWSTACK	MACRO
			mov	[SaveAX], ax		; Save ax
			mov	ax, ss
			mov	WORD PTR [OldStack+2], ax ; Save old stack
			mov	WORD PTR [OldStack], sp
			mov	ax, [_wStackTop]
			push	ds
			pop	ss		; Interrupts are disabled till
						; the end of next instruction
			mov	sp, [_wStackTop]
			mov	ax, [SaveAX]	; Restore ax
			ENDM
			
			
;
; Switch back to old stack. This macro is used in conjunction with
; the 'SWITCHTONEWSTACK'. It restores the stack used before the
; call to SWITCHTONEWSTACK
;

SWITCHTOOLDSTACK	MACRO
			mov	[SaveAX], ax	; Save ax
			mov	ax, WORD PTR [OldStack+2]
			push	ax
			pop	ss		; Interrupts are disabled till
						; the end of next instruction
			mov	sp, WORD PTR [OldStack]
			mov	ax, [SaveAX]	; Restore ax
			ENDM

;******************************************************************************
;	S T R U C T U R E S
;******************************************************************************

BatteryStruct	struc
	ACLineStatus	db	?
	BatteryStatus	db	?
	BatteryLife	db	?
BatteryStruct	ends

;
; Structure used by the DPMI 'Simulate Real Mode Interrupt' call
;

RegStruct	STRUC
		redi		dd	?
		resi		dd	?
		rebp		dd	?
		rres		dd	?
		rebx		dd	?
		redx		dd	?
		recx		dd	?
		reax		dd	?
		rflags		dw	?
		res		dw	?
		rds		dw	?
		rfs		dw	?
		rgs		dw	?
		rip		dw	?
		rcs		dw	?
		rsp		dw	?
		rss		dw	?
RegStruct	ENDS

;
; APM Statistics. This structure is used by the DOS API
; 'Get Stats'
;

APM_STATS	struc
	RESUME_COUNT	dw	?
APM_STATS	ends

