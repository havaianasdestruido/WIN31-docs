;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1990. All Rights Reserved.        ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; This file just holds the message for the TSR support pop-up dialog box and ;
; all other hard code strings that are needed by the real mode stub code.    ;
;			
; These have been placed in an include file for ease in internationalizations;
;----------------------------------------------------------------------------;

		;--------------------------------------------;
		; This is the TSR support pop-up dialog box. ;
		;--------------------------------------------;

;*******************************CAUTION**************************************;
; The message below must start with ONE pair of 0A,0Dh, else code in WOATSR  ;
; must be changed (ProcessTsr) - this code displays this string and then     ;
; reads back and compares the first displayed character.		     ;
;****************************************************************************;

; the following message has been lifted almost entirely from WIN386 winoldap
; code. This has been done so that the user interface remains the same.

TSR_Instruct label byte
    db	0Ah, 0Dh
    db	0C9h, 76 dup (0CDh), 0BBh, 0Ah, 0Dh
    db	0BAh, "                MS-DOS TASK SWITCHER'S POP-UP PROGRAM SUPPORT               ", 0BAh, 0Ah, 0Dh
    db  0BAh, 76 dup (0C4h), 0BAh, 0Ah, 0Dh
    db	0BAh, "  Your pop-up program has been loaded and you may activate it as you would  ", 0BAh, 0Ah, 0Dh
    db	0BAh, "  normally.  When you have finished using this pop-up program, exit it and  ", 0BAh, 0Ah, 0Dh
    db	0BAh, "  press Ctrl+C to return to the Shell.                                      ", 0BAh, 0Ah, 0Dh
    db	0C8h, 76 dup (0CDh), 0BCh

TSR_Instruct_Length equ	$ - TSR_Instruct
