;--------------------------------------------------------------------
;
; Mouse.inc -  Mouse data structures and constants
;
;--------------------------------------------------------------------
	.xlist
        include cmacros.inc
        include windefs.inc
	.list

;----- Equates ---------------------------------------------
;

; Mouse equate
MS_ABS_MOVE	equ	8001h
MS_REL_MOVE	equ	0001h
MS_LBUTN_PRS	equ	0002h
MS_LBUTN_REL	equ	0004h
MS_RBUTN_PRS	equ	0008h
MS_RBUTN_REL	equ	0010h
MS_MBUTN_PRS	equ	0020h
MS_MBUTN_REL	equ	0040h
MS_MAX_ID	equ	7fh
MS_MIN_ID	equ	60h

; Mouse sensitivity (counts/m)
MS_RES_MIN	equ	7000    	; don't scale with a resolution bellow this
MS_SENS_Y	equ	7000		; 5:6 pixel aspect ratio
MS_SENS_X	equ	7000	

; Tablet equates
TAB_MAX_ID	equ	9fh
TAB_MIN_ID	equ	80h

; Touch equates	- for the GoldFinger touch screen
TCH_MAX_ID	equ	8fh
TCH_MIN_ID	equ	8ch

; The display aspect ratio 210mm/164mm = 1.22
JACKPOT_X	equ	210
JACKPOT_Y  	equ	164

mouse_sys_vec   equ 	33h     	; software int to call MOUSE.SYS driver

max_int_size    equ 0C8h     		; Max. size of interrupt routine

ack_port 	equ    	20h     	; 8259 acknowledge port
msk_port 	equ    	21h
eoi      	equ    	20h     	; 8259 end of interrupt

BIOSDATASEG     EQU 00H
BIOSDATA        STRUC
                DB  400H dup (?)
rs232_data      DW  ?
                DB  8 dup (?)
equip_flag      DW  ?
BIOSDATA        ENDS

;	Windows/386 mouse VxD device ID.

VMD_DEVICE_ID	equ	0000Ch
MOUSE_TYPE_HP   equ	05h


; Symbolic equates for contents of MOUSEINFO data structure
;
MS_NUM_BUTTONS	equ	2		; this is a maximum number
MS_RATE		equ	60
X_THRESH	equ	2
Y_THRESH	equ	2
X_RES		equ	0		; These values are ignored
Y_RES		equ	0
     

TRUE	equ	-1
FALSE	equ	0
NULL	equ	0

;^^ VVR 08/23/89
WF_PMODE	equ	01h
WF_WIN286	equ	10h

;---- Macros -------------------------------------------
;

ioDelay macro
        jmp     short $+2
        endm

PUSHALL macro
	push	ax
	push	cx
	push	dx
	push	bx
	push	sp
	push	bp
	push	si
	push	di
	endm

POPALL	macro
	pop	di
	pop	si
	pop	bp
	pop	bx
	pop	bx
	pop	dx
	pop	cx
	pop	ax
	endm
