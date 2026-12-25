;/*
; *                      Microsoft Confidential
; *                      Copyright (C) Microsoft Corporation 1991
; *                      All Rights Reserved.
; */

include bambi.inc

PUBLIC	popup1
PUBLIC  popup2

zseg    segment public 'CODE'

	assume  cs:zseg
	assume	ds:nothing

;;;
;;;	This "dialog" comes up when a write-behind disk error
;;;	occurs. All '@'s will be replaced with the drive letter
;;;	the error occured on. The '&' will be replaced with a
;;;	space and indicates that the cursor will be placed
;;;	immediately after it while waiting for input.

popup1		db 'ÚÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ¿',0
		db '³                                     ³',0
		db '³ ATTENTION: A serious disk error has ³',0
		db '³ occured while writing to drive @.   ³',0
		db '³ Retry (r)?&_                        ³',0
		db '³                                     ³',0 
		db 'ÀÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÙ ','$'

popup2		db 'ÚÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄ¿',0
		db '³                             ³',0
		db '³ Waiting for system shutdown.³',0
		db '³                             ³',0 
		db 'ÀÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÄÙ','$'

zseg ends

end


