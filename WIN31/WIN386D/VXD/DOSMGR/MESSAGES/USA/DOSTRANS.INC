;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1991
;
;   Title:	DOSTRANS.INC
;
;   Version:	2.01
;
;   Date:	7-Aug-1991
;
;   Author:	FJ
;
;------------------------------------------------------------------------------

;
; Localizers: these equates must match the prompt message for bad TSRs.
; these are the upper-and-lower case first initials of the two options -
; ie: ignore message and continue loading, OR abort win386 load
;
ABORT_UC    EQU 'A'
ABORT_LC    EQU 'a'
IGNORE_UC   EQU 'I'
IGNORE_LC   EQU 'i'
