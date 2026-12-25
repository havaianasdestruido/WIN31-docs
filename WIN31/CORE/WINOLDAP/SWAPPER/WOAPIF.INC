;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1990. All Rights Reserved.        ;
;----------------------------------------------------------------------------;


; flags for pifBehavior.

fNoSwitch	equ	00000001b	;switch disabled.
fGraphics	equ	00000010b	;graphics app.
fDestroy	equ	00000100b	;don't pause after exit.
fNoGrab		equ	00001000b	;no prtsc
fNoSavescreen	equ	00010000b	;don't save screen
fCommandCom	equ	00100000b	;swap xms.

; define a flag which says grabber will not need to be loaded, based on
; above flags.

fNoGrabber	equ	01000000b	;Grabber not loaded.

; the hot key disabled flags

fNoAltTab	equ	00000001b	
fNoAltEsc	equ	00000010b
fNoCtrlEsc	equ	00000100b
fNoAltPrtSc	equ	00010000b
fNoAlt		equ	00010011b	;No alt key combo.
fSwitchDisabled equ	00000111b
