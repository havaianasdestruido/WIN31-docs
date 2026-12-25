;
; This EQU is the special value for fIcon that indicates that it is time for
;    a full screen VM to wake up and take over the screen
;
;      This is in its own file because we have to do it after WINDOWS.INC is
;	included which means we can't put it in TTY.INC
;
;    (C) Copyright MICROSOFT Corp. 1986-1990
;
;    ************* MICROSOFT CONFIDENTIAL ******************
;

SIZEPHYSWAKEUP	equ	SIZENORMAL+8000H
