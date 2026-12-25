;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1990. All Rights Reserved.        ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; This file has some messages that are displayed when windows has been swapp-;
; -ed out to disk. Because of this, these messages cannot be defined as reso-;
; -urces. For 'internationalization' the messages in this file need to be ch-;
; -anged too.							             ;
;----------------------------------------------------------------------------;


		;--------------------------------------------;
	        ; This message comes up when there is not    ;
		; enough disk space to swap an old up out.   ;
		;--------------------------------------------;

WoaAppSwapErr   label byte

    db	07h,0Ah, 0Dh
    db	0C9h, 78 dup (0CDh), 0BBh, 0Dh
    db	0BAh, "                         WINDOWS TASK SWITCHER SUPPORT                        ", 0BAh, 0Dh 
    db  0BAh, 78 dup (0C4h), 0BAh, 0Dh
    db	0BAh, "   Your program cannot be swapped out. There is not enough space on drive     ", 0BAh, 0Dh
FixSwapPath	label byte
    db  0BAh, 78 dup (020h), 0BAh, 0Dh
    db	0BAh, "   The suspended program will be restarted. You must free disk space to       ", 0BAh, 0Dh
    db	0BAh, "   switch  out  from this  application, or else you must end the program      ", 0BAh, 0Dh
    db	0BAh, "   before trying to go back to the Shell.                                     ", 0BAh, 0Dh
    db  0BAh, 78 dup (0C4h), 0BAh, 0Dh
    db	0BAh, "                   press any key to restart the program....                   ", 0BAh, 0Dh 
    db	0C8h, 78 dup (0CDh), 0BCh,'$'

		
