;****************************************************************************
;*									    *
;*  WINLOOP4.ASM -							    *
;*									    *
;*	Messaging Routines						    *
;*									    *
;****************************************************************************

OBSOLETE -- NO LONGER USED

winmisc1 = 1
include user.inc

ATCOND = 1

ExternFP <ActivateWindow>

ExternW  <hwndActive>


createSeg _%SEGNAME, %SEGNAME, BYTE, PUBLIC, CODE

assumes CS,%SEGNAME
assumes DS,DATA

sBegin %SEGNAME


;*--------------------------------------------------------------------------*
;*									    *
;*  SetActiveWindow() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc ISetActiveWindow, <FAR, PUBLIC, LOADDS>
ParmW hwnd
cBegin
	    mov     bx,hwnd		    ; BX = hwnd
	    push    hwndActive		    ; Preserve hwndActive

	    ; ActivateWindow(hwnd, ATCOND)
	    push    bx
	    push    ATCOND
	    call    ActivateWindow

	    pop     ax			    ; Return old hwndActive
sawExit:
cEnd

sEnd %SEGNAME
end
