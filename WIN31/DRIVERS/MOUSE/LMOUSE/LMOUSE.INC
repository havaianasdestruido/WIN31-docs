;============================================================================
; LMOUSE.INC
;
; Copyright (c) 1990      Logitech Inc.
;
;
; CLEAN UP THIS FILE! (not enought time, have to release!)
;============================================================================

extrn	__ROMBIOS	:abs

wptr		equ	word ptr
bptr		equ	byte ptr
dptr		equ	dword ptr

WF_PMODE	equ	01h		;Running in protect mode.
MAX_INT_SIZE	equ	555		;Max. size of interrupt routine,
                                        ; M+ handler = 480

ACK_PORT	equ	20h		;8259 master acknowledge port
MASK_PORT	equ	21h
ACK_SLAVE_PORT	equ	0A0h		;8259 slave acknowledge port
MASK_SLAVE_PORT equ	0A1h
EOI		equ	20h		;8259 end of interrupt
INT_REQUEST	equ	0ah		;8259 interrupt request register select
IN_SERVICE	equ	0bh		;8259 in service register select value
BIOSOFFSETCOM1  equ     0000H
BIOSOFFSETCOM2  equ     0002H
;
;	Symbolic equates for contents of the MOUSEINFO data structure
;
NUMBER_BUTTONS	equ	2
X_SPEED 	equ	2
Y_SPEED 	equ	2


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
SF_B2_DOWN	equ	0008h		;Button 3 (SW3) changed to down
SF_B2_UP	equ	0010h		;Button 3 (SW3) changed to up
SF_B3_DOWN	equ	0020h		;Button 2 (SW2) changed to down
SF_B3_UP	equ	0040h		;Button 2 (SW2) changed to up

SF_B1_UPDN      equ     0006h           ;Left active
SF_B2_UPDN      equ     0018h           ;Right active
SF_B3_UPDN      equ     0060h           ;Middle active
SF_AB_UPDN      equ     007Eh           ;Any button activity
SF_ABSOLUTE	equ	8000h		;BX,CX are normalized absolute coords


;	Definitions of the flag byte mouse_flags

MF_IS_ENABLED	equ	00000001b	;Mouse is enabled
MF_INT33H	equ	00000010b	;Int 33h mouse found
;		equ	00000100b	;
;		equ	00001000b	;
;		equ	00010000b	;
;		equ	00100000b	;
MF_ON_SLAVEPIC  equ	01000000b	;Mouse is on slave PIC
MF_MOUSE_EXISTS equ	10000000b	;Mouse was found at boot time


;	Definitions of mouse types for mouse_type variable

MT_NO_MOUSE	equ	0		;Zero only if MF_MOUSE_EXISTS = 0
MT_BUS		equ	1
MT_SERIAL	equ	2
MT_INPORT	equ	3
MT_PS2		equ	4

;	Windows/386 mouse VxD device ID.

VMD_DEVICE_ID	equ	0000Ch




;	INT 33h (Mouse) Function Numbers

MOUSE_SYS_VEC	        equ	33h     ;Software int to call MOUSE.SYS driver
CALL_ON_ANY_INT         equ	1Fh	;  Call us on any interrupt
CLEAR_COUNTERS	        equ	11	;  Clear dX and dY counters
BASH_INT_PROC	        equ	12	;  Overwrite the interrupt routine
SWAP_INT_PROC	        equ	20	;  Swap interrupt routine
INT33H_RESET	        equ	00	;  Reset mouse
INT33H_ENABLE	        equ	32	;  Enable mouse
INT33H_SOFT_RESET       equ	33	;  Reset mouse driver
INT33H_GETINFO          equ	24h	;  Get mouse information
INT33H_LOGIDUAL         equ   166Ch	;  Dual mode functions
GET_DUAL                equ      0      ;          
SET_DUAL                equ      1      ;          

; type of the mouse as reported by the INT 33H driver

INT33H_BUS	equ	1 
INT33H_SERIAL	equ	2 
INT33H_INPORT	equ	3 
INT33H_PS_2	equ	4 
INT33H_HP	equ	5 

; misl equates

LSB             equ     0
MSB             equ     1
IER             equ     1
LCR             equ     3
MCR             equ     4
COM2            equ     2F8H
NO              equ     0
YES             equ     0FFh
TIMER_TICK      equ     08h             ;Timer tick Interrupt

PIX_TRACKMAN    equ     4443h           ;TrackMan 2 on Pix (386)
PIX_PHASOR      equ     4444h           ;Phasor on Pix (386)
PIX_2BUTTON     equ     4445h           ;2 button on Pix (386)
DBUGGER         equ     3d
OS2             equ     10              ;Version number for OS/2
CR              equ     0Dh
LF              equ     0Ah
BUS             equ     0001h
SERIAL          equ     0002h
INPORT          equ     0003h
PS2             equ     0004h
CMODEL          equ     0001h
MMODEL          equ     0002h
PORT1           equ     03f8h
PORT2           equ     02f8h
VERSION         equ     3230h           ;Version 2.0


IDM_LBUTTONS    equ     130
IDM_DRAGLOCK    equ     140
;
;       GetWmdParms
;
WMD_DEVICE      equ     0
WMD_BUS         equ     0       ;Bus device
WMD_CS          equ     1       ;C Series
WMD_MS          equ     2       ;MouseMan
WMD_INP         equ     3       ;Inport
WMD_PS2         equ     4       ;PS2
WMD_OS2         equ     5       ;OS/2 Driver is active
WMD_TM          equ     6       ;TrackMan
WMD_PH          equ     7       ;Phaser
WMD_RA          equ     8       ;Wireless

WMD_PORT        equ     1       ;Serial Port attached
WMD_C1          equ     0 
WMD_C2          equ     1 
WMD_C3          equ     2 
WMD_C4          equ     3 
WMD_PIX         equ     4 

WMD_BATTERY     equ     2       ;Battery condition
WMD_BNA         equ     0 
WMD_BOK         equ     1 
WMD_BLO         equ     2 
WMD_BUK         equ     3 

WMD_CHANNEL     equ     3       ;Radio channel          
WMD_CH1         equ     0 
WMD_CH2         equ     1 
WMD_CH3         equ     2 
WMD_CH4         equ     3 
WMD_CH5         equ     4 
WMD_CH6         equ     5 
WMD_CH7         equ     6
WMD_CH8         equ     7 

WMD_VERSION     equ     4       ;Driver Version
WMD_V20         equ     0 
WMD_V21         equ     1 

WMD_BUTTONS     equ     5       ;Number of buttons
WMD_PB2         equ     0 
WMD_PB3         equ     1 

WMD_ORIENT      equ     6
WMD_ORN         equ     0
WMD_ORS         equ     1
WMD_ORE         equ     2
WMD_ORW         equ     3

WMD_DRAG        equ     7
WMD_DLN         equ     0        
WMD_DLR         equ     1        
WMD_DLL         equ     2        
WMD_CPO         equ     3

WMD_SWAP        equ     8
WMD_SWN         equ     0        
WMD_SWY         equ     1        
;
WMD_DUAL        equ     9
WMD_DNE         equ     0               ;Dual not enabled
WMD_DBS         equ     1               ;Disabled bus
WMD_DS1         equ     2               ;Disabled ser com 1
WMD_DS2         equ     3               ;Disabled ser com 2
WMD_DIP         equ     4               ;Disabled InPort
WMD_DPS         equ     5               ;Disabled PS/2

WMD_BAUD        equ     10
WMD_LEFTY       equ     11

;       SetWmdParms
;
WMD_DRAGOFF     equ     0
WMD_RDRAGON     equ     1
WMD_LDRAGON     equ     2
WMD_DOSWAP      equ     3
WMD_NOSWAP      equ     4
WMD_NORTH       equ     5
WMD_SOUTH       equ     6
WMD_EAST        equ     7
WMD_WEST        equ     8

WMD_NODEVICE    equ     0
WMD_NOMODEL     equ     0
WMD_NOPORT      equ     0
WMD_ERR         equ     -1
WMD_NOPARM      equ     0

WMD_MSERIES     equ     1
WMD_CSERIES     equ     2
WMD_TMAN        equ     2
WMD_PHASOR      equ     3
WMD_3D          equ     4

MAX_SIZE        equ     32

TO_UPPER        equ     11011111b       ;Used to strip the lowercase bit
DEVICE_MASK     equ     00000111b       ;Device
BATTERY_MASK    equ     00000011b       ;Battery status
CHANNEL_MASK    equ     00000111b       ;Channel
BUTTON_MASK     equ     00111000b       ;Number of Buttons

EXTENDED_REPORT equ     00001000b       ;Extended Command Set
WIRELESS        equ     00000001b       ;Device is wireless        
THREE_BUTTONS   equ     00011000b       ;Device has 3 buttons        

M_STATUS        equ     "?"             ;M+ status report token
M_EXTENDED      equ     "!"             ;M+ status extendend report token
M_BR9600        equ     "q"             ;M+ Sets to 9600 baud
M_BR1200        equ     1200            ;Test for RA12 at 1200 baud only

ER_LENGHT       equ     6               ;Lenght of the Extended Report Struc
SR_LENGHT       equ     3               ;Lenght of the Status Report Struct


;-------------------------------MACROS---------------------------------------
;

inPort   MACRO  value, port
         in     al, port
         ifdif  <value>, <al>
         mov    value, al
         endif
         ENDM
;
outPort  MACRO  port, value
         ifdif  <value>, <al>
         mov    al, value
         endif
         out    port, al
         ENDM

inMouse  MACRO  value, delta
         mov    dx, [io_base]
         add    dl, delta
         inPort value, dx
         ENDM
;
outMouse MACRO  delta, value
         mov    dx, [io_base]
         add    dl, delta
         outPort dx, value
         ENDM


rnz     MACRO   ;RETURN NOT ZERO MACRO
        jz      $+3
        ret
        ENDM

rz      MACRO   ;RETURN IF ZERO MACRO
        jnz     $+3
        ret
        ENDM

cz      MACRO   nearproc        ;CALL IF ZERO 
        jz      $+5
        call    nearproc
        ENDM

cnz     MACRO   nearproc        ;CALL IF NOT ZERO 
        jnz     $+5
        call    nearproc
        ENDM

vret    MACRO                   ;GENERATE A FAR RET OPCODE
        BogusFarRetProc PROC FAR
        ret
        BogusFarRetProc ENDP 
        ENDM

io_delay MACRO
	 jmp	short $+2
	 jmp	short $+2
	 jmp	short $+2
	 jmp	short $+2
	 jmp	short $+2
	 ENDM

display_int_size        MACRO  s
        if2
        %out Size of interrupt handler is s bytes
        endif
                        ENDM


;============================================================================
;=================================PVCS======================================
;
;$Header:   P:/SRC/WIN-DRIV/PVCS/LMOUSE.INV   2.15   26 Nov 1991 13:48:36   Wynn  $
;
;$Log:   P:/SRC/WIN-DRIV/PVCS/LMOUSE.INV  $
;  
;     Rev 2.15   26 Nov 1991 13:48:36   Wynn
;  MouseWare 6.10
;  
;     Rev 2.13   15 May 1991 13:45:40   Wynn
;  FINAL RELEASE
;  
;     Rev 2.12   23 Apr 1991  8:10:44   Wynn
;  Increased max size of interrupt handler
;  
;     Rev 2.11   08 Apr 1991  7:45:24   Wynn
;  No change.
;  
;     Rev 2.10   27 Mar 1991 12:16:48   Wynn
;  
;     Rev 2.7   15 Mar 1991 10:59:08   Wynn
;  
;     Rev 2.3   15 Mar 1991  9:47:50   Wynn
;  beta2


