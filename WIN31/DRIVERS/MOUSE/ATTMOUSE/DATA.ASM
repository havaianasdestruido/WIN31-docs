;***************************************************************************
;                                                                          *
;   Copyright (C) 1983,1984 by Microsoft Inc.                              *
;                                                                          *
;***************************************************************************
;
;	History -- last first
;
;	22 jun 89	peterbe		Added some comments.
;	19 jun 89	------		Received from Olivetti
;
;***************************************************************************

        TITLE   DATA - static data used by mouse routines

include kbdmouse.inc
OSMERGE = 0
ifdef ?OSMERGE
OSMERGE = 1
endif

sBegin  DATA        ; Beginning of data segment

;***************************************************************************
;                                                                          *
; This module contains all static data used by the mouse routines.  The    *
; hardware interrupt routine is included in the static data so that it     *
; has addressability to the static data through the CS register.  Thus     *
; The data segment of this module MUST be fixed in memory, while the       *
; code segment can be moveable.                                            *
;                                                                          *
;***************************************************************************

; Mouse information block
;
            PUBLIC  inquireData
inquireData MOUSEINFO   <0,,numButtons,Rate,xSpeed,ySpeed,,> ; relative coord

; Mouse device data areas
;
		PUBLIC  enabled, logitech_present, mouse_mode, exit_mode
		PUBLIC	DataCodeAlias

enabled         DW  0
logitech_present dw 0		; Logitech driver installed
mouse_mode	dw  0		; Initial M6300 mouse mode
exit_mode	dw  1		; enable mouse to keybase mode
DataCodeAlias	dw  ?		;save code alias for data seg here

; Where to save far procedure addresses
;
	PUBLIC  event_proc,keybd_int
event_proc  DD  0   ; Address of enabled mouse event procedure
keybd_int   DD  0   ; Saved address of Windows keyboard handler

; mode change data. These are sequences of bytes, to be sent to
; the keyboard controller, which select the mouse mode ('keybased'
; meaning mouse motion emulates cursor key depression, or 'mousebased'
; meaning mouse motion results in 3-byte scan code sequences being
; sent, beginning with a special scan code followed by delta-X
; and delta-Y bytes.
;
	PUBLIC	mode1, mode2, mode1d

; This command sets 'mouse-based' mode
mode2	label	byte
	db	MODE_TWO_COM		; set graphics, or 'mouse-based', mode
	db	MOUSE_LEFT_BUTTON	; scan codes for buttons
	db	MOUSE_CENTER_BUTTON
	db	MOUSE_RIGHT_BUTTON
	db	0

; These 2 commands set 'key-based' mode, with different scan codes
; for the buttons.  The scan codes for motion in 4 directions, and
; the number of mickeys of motion per output scan code are selected.
;
; In this case, the scan codes for mouse motion are those for the
; normal cursor keys.
;
mode1	label	byte
	db	MODE_ONE_COM
	db	28
	db	53h
	db	1
	db	75		; 4 motion scan codes
	db	77
	db	72
	db	80
	db	2
	db	4

; In this case, the scan codes chosen for mouse motion are UP codes --
; so DOS or the BIOS keyboard driver will ignore mouse motion.
;
mode1d	label	byte
	db	MODE_ONE_COM
	db	28
	db	53h
	db	1
	db	81h		; 4 motion scan codes
	db	82h
	db	83h
	db	84h
	db	2
	db	4

; local stuff
;
mcounter	DB  MCNTR_INT	; In mouse escape sequence
deltax		dw  0		; delta-x displacement
if OSMERGE
include mergeint.inc
else
include	mouseint.inc
endif

sEnd    DATA                    ; End of data segment

END
