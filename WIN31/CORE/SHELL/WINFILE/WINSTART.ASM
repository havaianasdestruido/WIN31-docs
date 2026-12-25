	page	,132
;-----------------------------Module-Header-----------------------------;
; Module Name:  WINSTART.ASM
;
; Start up code for a window application
;
; use this module as the start-up code for your windows app, this avoids
; all the crap the C-runtimes include.
;
; Created: 06-27-89
; Author:  Todd Laney [ToddLa]
;
; Exported Functions:   none
;
; Public Functions:     none
;
; Public Data:		none
;
; General Description:
;
; Restrictions:
;
;   This must be the first object file in the LINK line, this assures
;   that the reserved parameter block is at the *base* of DGROUP
;
;-----------------------------------------------------------------------;

?PLM=1      ; PASCAL Calling convention is DEFAULT
?WIN=1	    ; Windows calling convention

        .286
	.xlist
	include cmacros.inc
;       include windows.inc
        .list

ifndef SEGNAME
    SEGNAME equ <_TEXT>
endif

createSeg %SEGNAME, CodeSeg, word, public, CODE

;-----------------------------------------------------------------------;
;
;   externs from USER/KERNEL
;
        externFP    InitTask            ; KERNEL call to init a task
        externFP    WaitEvent           ; KERNEL call to clear event sem
        externFP    InitApp             ; USER call to init a app

;-----------------------------------------------------------------------;
;
;   WinMain is the function in C code we will call to do the real work
;
        externP     WinMain

;-----------------------------------------------------------------------;
;
; Stuff needed to avoid the C runtime coming in, and init the windows
; reserved parameter block at the base of DGROUP
;
%out link me first!!
sBegin  Data
assumes DS,Data
            org 0               ; base of DATA segment!

            DD  0               ; So null pointers get 0
maxRsrvPtrs = 5
            DW  maxRsrvPtrs
usedRsrvPtrs = 0
labelDP     <PUBLIC,rsrvptrs>

DefRsrvPtr  MACRO   name
globalW     name,0
usedRsrvPtrs = usedRsrvPtrs + 1
ENDM

DefRsrvPtr  pLocalHeap          ; Local heap pointer
DefRsrvPtr  pAtomTable          ; Atom table pointer
DefRsrvPtr  pStackTop           ; top of stack
DefRsrvPtr  pStackMin           ; minimum value of SP
DefRsrvPtr  pStackBot           ; bottom of stack

if maxRsrvPtrs-usedRsrvPtrs
            DW maxRsrvPtrs-usedRsrvPtrs DUP (0)
endif

public  __acrtused
	__acrtused = 1

sEnd        Data

;-----------------------------------------------------------------------;

sBegin  CodeSeg
        assumes cs,CodeSeg
        assumes ds,nothing
        assumes es,nothing

;--------------------------Private-Routine-----------------------------;
;
; AppStart - entry point for a windows app
;
;   InitTask()
;   WaitEvent(0);
;   InitApp(hInstance);
;   WinMain(hInstance, hPrevInstance, szCmdLine, cmdShow);
;
; Entry:
;       AX      = 0
;       BX      = stack size
;       CX      = heap size
;       DX      = ?
;       DI      = hInstance
;       SI      = hPrevInstance
;       BP      = 0
;       ES      = Segment of Program Segment Prefix (see page E-8)
;       DS      = Applications DS
;       SS      = DS
;       SP      = stack area
;
; After call to InitTask():
;       AX      = PSP
;       CX      = stack size
;       DX      = command show
;       ES:BX   = command line
;
; Returns:
;       exits to DOS (ah = 4Ch, al = return code from WinMain)
;
;-----------------------------------------------------------------------;

labelNP <PUBLIC,AppStart>
        cCall   InitTask        ; do kernel task initialization
        or      ax,ax
        jz      noinit

        ; Generate PASCAL calling sequence, by pushing args left to right
        ; inittask expects cx, bx, sp, ss

        push    di              ; push hInstance
        push    si              ; hPrevInstance
        push    es              ; lpszCmdLine
        push    bx
        push    dx              ; cmdShow

        xor     ax,ax
        cCall   WaitEvent,<ax>  ; Clear initial PostEvent that got this task started.
        cCall   InitApp,<di>    ; do windows task initialization
        or      ax,ax
        jz      noinit
	cCall	WinMain
noinit:
	mov	ah,4ch
        int     21h
sEnd

end AppStart
