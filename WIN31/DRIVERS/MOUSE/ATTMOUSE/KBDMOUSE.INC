;***************************************************************************
;
;   Header file for Mouse 6300 Windows device driver.
;   Written by William S. Hall, 12/14/85
;
;   Copyright (C) 1983,1984 by AT&T Information System
;
;***************************************************************************

        include cmacros.inc
        include windefs.inc

y_threshold     equ 80h     ; threshold = 80h mickeys/sec
x_threshold     equ 40h     ; threshold = 40h mickeys/sec

; Symbolic equates for contents of MOUSEINFO data structure
;
numButtons  equ 2		; assume two buttons
Rate	    equ 50		; interrupts per second
xSpeed      equ 2
ySpeed      equ 2

ack_port equ	20h		; 8259 acknowledge port
eoi	equ	20h		; 8259 end of interrupt

ioDelay macro
        jmp     short $+2
        endm

; Manifests for the the AT&T Mouse

KBD_DATA		EQU 	060h
KBD_CTRL		EQU 	061h
KBD_STATUS		EQU	064h

IMR EQU 021H
KBOFF = 02H
KBON = not KBOFF

MCNTR_INT		EQU	2
;;  use this stuff for original logitech driver
MOUSE_LEFT_BUTTON 	EQU	077h
MOUSE_CENTER_BUTTON 	EQU	078h
MOUSE_RIGHT_BUTTON 	EQU 	079h
;; use this stuff only for 1.02 Logitech driver
;MOUSE_LEFT_BUTTON 	EQU	076h
;MOUSE_CENTER_BUTTON 	EQU	077h
;MOUSE_RIGHT_BUTTON 	EQU 	078h
MODE_TWO_COM		EQU 	012h
MODE_ONE_COM		EQU 	011h
MOUSE_ESC		EQU	0FEh
MOUSE_MOTION		EQU	01h
BUTTON_ONE_DOWN		EQU	MOUSE_MOTION * 2
BUTTON_ONE_UP		EQU	BUTTON_ONE_DOWN * 2
BUTTON_TWO_DOWN		EQU	BUTTON_ONE_UP * 2
BUTTON_TWO_UP		EQU	BUTTON_TWO_DOWN * 2
BUTTON_THREE_DOWN	EQU	BUTTON_TWO_UP * 2
BUTTON_THREE_UP		EQU	BUTTON_THREE_DOWN * 2
