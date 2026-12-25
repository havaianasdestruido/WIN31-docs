;***************************************************************************
;                                                                          *
;   Copyright (C) 1983,1984 by Microsoft Inc.                              *
;                                                                          *
;***************************************************************************

;***************************************************************************
;                                                                          *
;   Header file for Microsoft mouse device driver.  Contains all machine   *
;   specific constant and data structure definitions.                      *
;                                                                          *
;***************************************************************************

wptr		equ	word ptr
bptr		equ	byte ptr
dptr		equ	dword ptr


;	__WinFlags equates from windows.inc

WF_PMODE	equ	0001h		;Running in protect mode.
WF_ENHANCED	equ	0020h		;386 Enhanced mode


IFDEF	DBGCODE
MAX_INT_SIZE	equ	280
ELSE	; NOT DBGCODE
MAX_INT_SIZE	equ	280		;Max. size of interrupt routine
ENDIF	; NOT DBGCODE


ACK_PORT	equ	20h		;8259 master acknowledge port
MASK_PORT	equ	21h
ACK_SLAVE_PORT	equ	0A0h		;8259 slave acknowledge port
MASK_SLAVE_PORT equ	0A1h
EOI		equ	20h		;8259 end of interrupt
INT_REQUEST	equ	0ah		;8259 interrupt request register select
IN_SERVICE	equ	0bh		;8259 in service register select value


;	Symbolic equates for contents of the MOUSEINFO data structure

NUMBER_BUTTONS	equ	2
X_SPEED 	equ	2
Y_SPEED 	equ	2


io_delay macro
	jmp	short $+2
	jmp	short $+2
	jmp	short $+2
	endm



BIOSDataSeg	segment at 40h		;BIOS data areas of the IBM PC/XT/AT
rs232_data	dw	4    dup (?)
		org	6Ch
bios_time	db	?
BIOSDataSeg	ends



;	Definitions of the status word passed to the event_proc
;	in the AX register.  The registers passed to the event_proc
;	are as follows:
;
;		AX = status as defined below
;		BX = delta X or normalized abs
;		CX = delta Y or normalized abs
;		DX = number of buttons
;
;	If the SF_ABSOLUTE bit is clear in the status word, then the
;	BX and CX are reporting relative motion from the last reported
;	position.  If this bit is set, then BX and CX contain normalized
;	absolute coordinates between 0 and +65535, which will be mapped
;	by the event_proc onto the display surface


SF_MOVEMENT	equ	0001h		;Movement occured
SF_B1_DOWN	equ	0002h		;Button 1 (SW1) changed to down
SF_B1_UP	equ	0004h		;Button 1 (SW1) changed to up
SF_B2_DOWN	equ	0008h		;Button 2 (SW3) changed to down
SF_B2_UP	equ	0010h		;Button 2 (SW3) changed to up
SF_ABSOLUTE	equ	8000h		;BX,CX are normalized absolute coords


;	Definitions of the flag byte mouse_flags

MF_ENABLED	equ	00000001b	;Mouse is enabled
MF_INT33H	equ	00000010b	;Int 33h mouse found
MF_I33_NOTIFY	equ	00000100b	;Set if using INT 33h driver.
MF_CHAIN_INT	equ	00001000b	;Set if interrupts must be chained.
MF_DATA		equ	00001000b	;Set if got data from prev handler.
MF_CALL_PREVIOUS equ	00010000b	;Need to call previous handler.
MF_NO_EOI	equ	00100000b	;Mouse needs an EOI done for it.
MF_ON_SLAVEPIC  equ	01000000b	;Mouse is on slave PIC
MF_MOUSE_EXISTS equ	10000000b	;Mouse was found at boot time


;	Definitions of mouse types for mouse_type variable

MT_NO_MOUSE	equ	0		;Zero only if MF_MOUSE_EXISTS = 0
MT_BUS		equ	1
MT_SERIAL	equ	2
MT_INPORT	equ	3
MT_PS2		equ	4
MT_HP		equ	5

;	Windows/386 mouse VxD device ID.

VMD_DEVICE_ID	equ	0000Ch


display_int_size  macro   s
if2
%out size of interrupt handler is s bytes
endif
endm


;	INT 33h (Mouse) Function Numbers

MOUSE_SYS_VEC	equ	33h		;Software int to call MOUSE.SYS driver
CALL_ON_ANY_INT equ	1Fh		;  Call us on any interrupt
CLEAR_COUNTERS	equ	11		;  Clear dX and dY counters
BASH_INT_PROC	equ	12		;  Overwrite the interrupt routine
SWAP_INT_PROC	equ	20		;  Swap interrupt routine
INT33H_RESET	equ	00		;  Reset mouse
INT33H_ENABLE	equ	32		;  Enable mouse
INT33H_GETINFO  equ	24h		;  Get mouse information

; type of the mouse as reported by the INT 33H driver

INT33H_BUS	equ	1		;  bus mouse
INT33H_SERIAL	equ	2		;  bus mouse
INT33H_INPORT	equ	3		;  bus mouse
INT33H_PS_2	equ	4		;  bus mouse
INT33H_HP	equ	5		;  bus mouse

; Size of buffer to save path to MOUSE.INI in.

INI_PATH_SIZE		EQU	144	;Size of buffer to hold path.

; Acceleration and scaling constants

SENS_SCALAR		EQU	256	;Scalar for sensitivity scaling.
ACCEL_SCALAR		EQU	16	;Scalar for acceleration factors.
MAX_COUNTS		EQU	32	;Maximum size of a curve.
NUM_CURVES		EQU	4	;Number of curves defined.
MAX_NAME_LEN		EQU	16	;Maximum size of a curve name.
DEFAULT_CURVE		EQU	3	;Default active curve number.

SIZE_ACCEL_TABLE	EQU	NUM_CURVES * MAX_COUNTS
SIZE_COUNT_TABLE	EQU	NUM_CURVES * MAX_COUNTS
SIZE_COUNTS		EQU	NUM_CURVES

SIZE_CURVE_NAMES	EQU	NUM_CURVES * MAX_NAME_LEN
SIZE_ACCEL_CURVES	EQU	SIZE_COUNTS+SIZE_ACCEL_TABLE+SIZE_COUNT_TABLE

;****************************************************************************
;
; GetSetMouseInfo definitions
;
;****************************************************************************

MOUSE_VERSION	EQU	0820h		;Version 8.20

; Bit definitions - bit is set to read/write corresponding value

MD_SET		EQU	0001h		;Set to write values, else reads.
MD_DEVICE_TYPE	EQU	0002h		;Return type of pointing device.
MD_RAW_BUTTON	EQU	0004h		;Return raw button information.
MD_RAW_MICKEY	EQU	0008h		;Return raw mickey counts.
MD_VERSION	EQU	0010h		;Return current driver version number.
MD_ANGLE	EQU	0020h		;Get/set rotation angle.       BALLPT
MD_MASKS	EQU	0040h		;Get/set button masks.
MD_CLICKLOCK	EQU	0080h		;Get/set clicklock active flag.BALLPT
MD_SENSITIVITY	EQU	0100h		;Get/set sensitivity values.
MD_LANGUAGE	EQU	0200h		;Get/set current language.
MD_CURVEDATA	EQU	0400h		;Get/set acceleration curves.
MD_CURVENAME	EQU	0800h		;Get/set curve names.
MD_CURVE	EQU	1000h		;Get/set active curve number.
MD_DEFAULTCURVES EQU	2000h		;Return default curves.
MD_INIPATH	EQU	4000h		;Return path to MOUSE.INI.

MD_MOUSE_FUNCS	EQU	1F5Eh		;Functions valid for mouse.
MD_BALLPT_FUNCS EQU	1FFEh		;Functions valid for Ballpoint.

MD_HIGHEST_VALID EQU	MD_INIPATH	;Highest valid bit.

.ERRNZ	MD_DEFAULTCURVES LT MD_CURVEDATA;Part of functional spec.
.ERRNZ	MD_DEFAULTCURVES LT MD_CURVENAME;...

; Structure used to pass information around

MOUSE_DATA		STRUC

bDeviceType		DB	?	;Type of pointing device.
bRawButtons		DB	?	;Raw button information.
wHorzRawMickey		DW	?	;Horizontal raw mickey counts.
wVertRawMickey		DW	?	;Vertical raw mickey counts.
wVersion		DW	?	;Current driver version.
wAngle			DW	?	;Rotation angle.
bPrimaryMask		DB	?	;Primary button mask.
bSecondaryMask		DB	?	;Secondary button mask.
fClickLock		DB	?	;Clicklock active flag.
bHorzSensitivity	DB	?	;Horizontal sensitivity.
bVertSensitivity	DB	?	;Vertical sensitivity.
bLanguage		DB	?	;Language number.
lpCurveData		DD	?	;Pointer to acceleration curves.
lpszCurveNames		DD	?	;Pointer to curve names.
bActiveCurve		DB	?	;Active curve number.
lpIniPath		DD	?	;Buffer that will get INI path. First
					; byte must contain length of buffer.

MOUSE_DATA		ENDS

; Error definitions

ERROR_MD_NO_ERROR		EQU	0000h	;No error.
ERROR_MD_BIT_INDEX		EQU	00FFh	;Bit index that caused error.
ERROR_MD_READONLY		EQU	0100h
ERROR_MD_NOT_BALLPOINT		EQU	0200h
ERROR_MD_INVALID_PARM		EQU	0300h
ERROR_MD_ZERO_MASK		EQU	0400h
ERROR_MD_MASKS_OVERLAP		EQU	0500h
ERROR_MD_NO_FREE_BUTTON 	EQU	0600h
ERROR_MD_CURVE_SIZE		EQU	0700h
ERROR_MD_COUNTS_NOT_ASCENDING	EQU	0800h
ERROR_MD_INVALID_FUNCTION	EQU	0900h

; Device type definitions

DT_NONE 	EQU	0		;No mouse.
DT_BUS		EQU	1		;Bus mouse.
DT_SERIAL	EQU	2		;Serial mouse.
DT_INPORT	EQU	3		;Inport mouse.
DT_PS2		EQU	4		;PS/2 mouse.
DT_HP		EQU	5		;HP mouse.
DT_MODEL	EQU	7Fh		;Field mouse type is returned in.
DT_BALLPOINT	EQU	80h		;Mouse is really a Ballpoint.

BALLPT_BUTTON_MASK EQU	00001111b	;Defined button bits for a Ballpoint.
MOUSE_BUTTON_MASK  EQU	00000011b	;Defined button bits for a mouse.

; Language definitions

LG_ENGLISH	EQU	0		;English
LG_FRENCH	EQU	1		;French
LG_DUTCH	EQU	2		;Dutch
LG_GERMAN	EQU	3		;German
LG_SWEDISH	EQU	4		;Swedish
LG_FINNISH	EQU	5		;Finnish
LG_SPANISH	EQU	6		;Spanish
LG_PORTUGUESE	EQU	7		;Portuguese
LG_ITALIAN	EQU	8		;Italian

LG_MAXIMUM	EQU	8

; Rotation definitions

DENOMINATOR	EQU	255		;Denominator for rotation calculations.

; Click lock definitions

STATE_ACTIVE	EQU	10000000b	;Set if clicklock is active.
STATE_WAITING	EQU	00000001b	;Set if waiting for buttons to be
					;  released.
