;***************************************************************************
;*                                                                         *
;* editec.asm                                                              *
;*                                                                         *
;***************************************************************************

include user.inc
;include cmacros.inc

createSeg _%SEGNAME, %SEGNAME, BYTE, PUBLIC, CODE
sBegin %SEGNAME
assumes CS,_%SEGNAME

externNP <EditWndProc3>

LABELFP <PUBLIC, BozosLiveHere>
        DebugErr DBF_ERROR, "Invalid function called: System state potentially trashed"
        jmp     short EditWndProc

;====================================================================
;
; Edit control window proc.
;
; Note that edit controls always use the DS associated with the hInstance
; passed to CreateWindow() when the edit control was created.
;
; When this function is called by USER, AX points to the DS associated
; with the window.
;
cProc	EditWndProc, <FAR, PUBLIC>
parmW	hwnd
parmW	message
parmW	wParam
parmD	lParam
cBegin	nogen
	push	bp		; This function WILL NOT be patched
	mov	bp,sp		; by the loader with a mov ax,_DATA
	push	ds
	mov 	ds,ax
	push	hwnd
	push	message
	push	wParam
	push	seg_lParam
	push	off_lParam
	call    EditWndProc3
	pop	ds
	pop	bp
	retf	2+2+2+4
cEnd	nogen

sEnd	%SEGNAME
	end
