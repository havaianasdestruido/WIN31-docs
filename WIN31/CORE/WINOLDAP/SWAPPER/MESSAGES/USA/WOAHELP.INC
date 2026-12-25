;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1990. All Rights Reserved.        ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; This file has the 'help text' which is printed out when DOSSWAP.EXE is run ;
; with a command line. It does not need a command line and will print the    ;
; text below if one is provided.					     ;
;----------------------------------------------------------------------------;

HelpText	db	'Windows Task Swapper.',0dh,0ah,0ah
		db	'This program is used internally by Windows '
                db	'and should not be run', 0ah,0dh
		db	'from the command line.'
		db	0ah,0dh,'$'

;----------------------------------------------------------------------------;

