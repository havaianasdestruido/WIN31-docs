;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	Hot key related include file
;
;   Version:	2.00
;
;   Date:	2-06-89
;
;   Author:	ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   06-Feb-1989 ARR	Original
;
;==============================================================================
;******************************************************************************
;
;******************************************************************************

;
; Maximum nuber of Windows App hot keys
;
MAXSYSVMHOTKEYS EQU	32

;
; All shell hot keys are PriorityNotify. This is the timeout for this. If
;   it takes longer than this many milliseconds, throw the key away.
;
;   0 means no time out
;
KEYTIMEOUT	EQU	4000		; 4 seconds, long enough for floppy operations

;
; This is the structure of the PIF file hot key information
;

PIF_Key_struc struc
PIF_Ky_Scan	dw  ?			; Scan code in lower byte
PIF_Ky_ShVal	dw  ?			; Shift state
PIF_Ky_ShMsk	dw  ?			; Mask for shift states interested in
PIF_Ky_Val	db  ?			; Enhanced key stuff
PIF_Ky_Pad	db  9 DUP (?)		; Pad PIF struc to 16 bytes
PIF_Key_struc ends

;
; PIF_Ky_Val
;	= 1, if extended code	(key is an extended code only)
;	= 0FFh, if either	(key is EITHER extended or not extended)
;	= 0  if not extended	(key is not extended only)


;	    bit 15 - Ins depressed
;	    bit 14 - Caps Lock depressed
;	    bit 13 - Num Lock depressed
;	    bit 12 - Scroll Lock depressed
;	    bit 11 - hold state active(Ctrl-Num Lock)
;	    bit 10 - 0
;	    bit  9 - 0
;	    bit  8 - 0
;	    bit  7 - Insert state active
;	    bit  6 - Caps Lock state active
;	    bit  5 - Num Lock state active
;	    bit  4 - Scroll Lock state active
;	    bit  3 - Alt shift depressed
;	    bit  2 - Ctrl shift depressed
;	    bit  1 - left shift depressed
;	    bit  0 - right shift depressed
;
fPIFSh_RShf	 equ 0000000000000001b	      ; Right shift key
fPIFSh_RShfBit	 equ 0
fPIFSh_LShf	 equ 0000000000000010b	      ; Left shift key
fPIFSh_LShfBit	 equ 1
fPIFSh_Ctrl	 equ 0000000000000100b	      ; Either Control shift key
fPIFSh_CtrlBit	 equ 2
fPIFSh_Alt	 equ 0000000000001000b	      ; Either Alt shift key
fPIFSh_AltBit	 equ 3
fPIFSh_ScLok	 equ 0000000000010000b	      ; Scroll lock active
fPIFSh_ScLokBit  equ 4
fPIFSh_NmLok	 equ 0000000000100000b	      ; Num lock active
fPIFSh_NmLokBit  equ 5
fPIFSh_CpLok	 equ 0000000001000000b	      ; Caps lock active
fPIFSh_CpLokBit  equ 6
fPIFSh_Insrt	 equ 0000000010000000b	      ; Insert active
fPIFSh_InsrtBit  equ 7
fPIFSh_Ext0	 equ 0000010000000000b	      ; Extended K/B shift
fPIFSh_Ext0Bit	 equ 10
fPIFSh_Hold	 equ 0000100000000000b	      ; Ctrl-Num-Lock/Pause active
fPIFSh_HoldBit	 equ 11
fPIFSh_LAlt	 equ 0001000000000000b	      ; Left Alt key is down
fPIFSh_LAltBit	 equ 12
fPIFSh_RAlt	 equ 0010000000000000b	      ; Right Alt key is down
fPIFSh_RAltBit	 equ 13
fPIFSh_LCtrl	 equ 0100000000000000b	      ; Left Ctrl key is down
fPIFSh_LCtrlBit  equ 14
fPIFSh_RCtrl	 equ 1000000000000000b	      ; Right Ctrl key is down
fPIFSh_RCtrlBit  equ 15

;***************************************************************
;
;  Defnitions of the standard hot keys
;
Key_Def_Struc STRUC
KDDisBit	dd	?
KDKeyHandle	dd	?
KDShiftStateCMP dw	?
KDShiftStateMSK dw	?
KDScanCode	db	?
KDAHCode	db	?
KDFlags 	db	?
		db	?	; Pad to DWORD
Key_Def_Struc ENDS
