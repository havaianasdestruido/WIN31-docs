        page    ,132
;-----------------------------Module-Header-----------------------------;
; Module Name:  IDLE.ASM
;
;   Windows idletime management
;
; Created:  09-20-90
; Author:   Todd Laney [ToddLa]
;
; Copyright (c) 1984-1990 Microsoft Corporation
;
; Exported Functions:	none
;
; Public Functions:     IdleOpen
;                       IdleClose
;                       IdleSetEvent
;                       IdleKillEvent
;
; Public Data:          none
;
; General Description:
;
; Restrictions:
;
;-----------------------------------------------------------------------;

        ?PLM    = 1
        ?WIN    = 0
        .286p

	.xlist
	include cmacros.inc
        include windows.inc
        .list

        externFP    OutputDebugStr
        externFP    timeGetTime

; The following structure should be used to access high and low
; words of a DWORD.  This means that "word ptr foo[2]" -> "foo.hi".

LONG    struc
lo      dw      ?
hi      dw      ?
LONG    ends

FARPOINTER      struc
off     dw      ?
sel     dw      ?
FARPOINTER      ends


IDLEEVENT struc
evEventHandler      dd      ?
evEventUser         dd      ?
IDLEEVENT ends

SizeEvent  equ <size IDLEEVENT>

MAXEVENTS  = 10

sBegin Data

NumEvents   dw  0
NextInt2f   dd  0

EventTable  IDLEEVENT MAXEVENTS DUP (<>)

sEnd Data

ifndef SEGNAME
    SEGNAME equ <_TEXT>
endif

createSeg %SEGNAME, CodeSeg, word, public, CODE

sBegin  CodeSeg
        assumes cs,CodeSeg
        assumes ds,nothing
        assumes es,nothing

;---------------------------Public-Routine------------------------------;
; IdleOpen
;
;       open the idle 'device'
;
; Entry:
;       none
; Returns:
;       AX = TRUE
; Error Returns:
;       AX = FALSE
; Registers Preserved:
;       BP,DS,SI,DI
; Registers Destroyed:
;       AX,BX,CX,DX,FLAGS
; Calls:
;       int 21h
; History:
;       Fri 21-Sep-1990 13:45:58 -by-  Todd Laney [ToddLa]
;	Created.
;-----------------------------------------------------------------------;
        assumes ds,Data
        assumes es,nothing

cProc   IdleOpen, <FAR,PUBLIC>, <ds>
cBegin
        xor     ax,ax
        mov     NumEvents,ax

        push    ds
        pop     es
        lea     di,EventTable

        mov     cx,(MAXEVENTS * SizeEvent)/2
        rep     stosw

        mov     ax,0352fh
        int     21h
        mov     NextInt2f.sel,es
        mov     NextInt2f.off,bx

        mov     ax,0252fh
        push    cs
        pop     ds
        assumes ds,CodeSeg
        mov     dx,CodeSegOFFSET Int2fHandler
        int     21h
cEnd

;---------------------------Public-Routine------------------------------;
; IdleClose
;
;       close the idle 'device'
;
; Entry:
;       none
; Returns:
;       AX = TRUE
; Error Returns:
;       AX = FALSE
; Registers Preserved:
;       BP,DS,SI,DI
; Registers Destroyed:
;       AX,BX,CX,DX,FLAGS
; Calls:
;       int 21h
; History:
;       Fri 21-Sep-1990 13:45:58 -by-  Todd Laney [ToddLa]
;	Created.
;-----------------------------------------------------------------------;
        assumes ds,Data
        assumes es,nothing

cProc   IdleClose, <FAR,PUBLIC>, <ds>
cBegin
        mov     ax,0252fh
        lds     dx,NextInt2f
        int     21h
cEnd

;---------------------------Public-Routine------------------------------;
; IdleSetEvent
;
;       create a idle time event handler
;
; Entry:
;       fpfnIdleFunc
; Returns:
;       AX = event id
; Error Returns:
;       AX = 0
; Registers Preserved:
;       BP,DS,SI,DI
; Registers Destroyed:
;       AX,BX,CX,DX,FLAGS
; Calls:
;       none
; History:
;       Fri 21-Sep-1990 13:45:58 -by-  Todd Laney [ToddLa]
;	Created.
;-----------------------------------------------------------------------;
        assumes ds,Data
        assumes es,nothing

cProc   IdleSetEvent, <FAR,PUBLIC>, <si,di>
        ParmD   IdleEventHandler
        ParmD   IdleEventUser
cBegin
        cmp     NumEvents,MAXEVENTS
        je      IdleSetEventError

        inc     NumEvents
        lea     bx,EventTable

IdleSetEventSearch:
        mov     ax,[bx].evEventHandler.off
        or      ax,[bx].evEventHandler.sel
        jz      IdleSetEventFoundId
        add     bx,SizeEvent
        jmp     short IdleSetEventSearch

IdleSetEventError:
        xor     ax,ax
        jmp     short IdleSetEventExit

IdleSetEventFoundId:
        mov     ax,IdleEventHandler.off
        mov     dx,IdleEventHandler.sel

        mov     [bx].evEventHandler.off,ax
        mov     [bx].evEventHandler.sel,dx

        mov     ax,IdleEventUser.lo
        mov     dx,IdleEventUser.hi

        mov     [bx].evEventUser.lo,ax
        mov     [bx].evEventUser.hi,dx

        mov     ax,bx
        errn$   IdleSetEventExit

IdleSetEventExit:
cEnd

;---------------------------Public-Routine------------------------------;
; IdleKillEvent
;
;       destroys a idle time event handler
;
; Entry:
;       IdleEventID
; Returns:
;       AX = event id
; Error Returns:
;       AX = 0
; Registers Preserved:
;       BP,DS,SI,DI
; Registers Destroyed:
;       AX,BX,CX,DX,FLAGS
; Calls:
;       none
; History:
;       Fri 21-Sep-1990 13:45:58 -by-  Todd Laney [ToddLa]
;	Created.
;-----------------------------------------------------------------------;
        assumes ds,Data
        assumes es,nothing

cProc   IdleKillEvent, <FAR,PUBLIC>, <>
        ParmW   IdleEventID
cBegin
        xor     ax,ax                           ; assume error
        mov     bx,IdleEventID
        or      bx,bx
        jz      IdleKillEventExit

        mov     ax,[bx].evEventHandler.off
        or      ax,[bx].evEventHandler.sel
        jz      IdleKillEventExit

        xor     ax,ax
        mov     [bx].evEventHandler.off,ax
        mov     [bx].evEventHandler.sel,ax

        dec     NumEvents
        mov     ax,NumEvents

IdleKillEventExit:
cEnd

;---------------------------Private-Routine------------------------------;
; Int2fHandler
;
;       handler for int 2fh, checks for the idle signature in AX and
;       calls all the handlers if so.
;
; Entry:
;       none
; Returns:
;       chains to next handler
; Registers Preserved:
;       all
; Registers Destroyed:
;       none
; Calls:
;       event hanlers
; History:
;       Fri 21-Sep-1990 13:45:58 -by-  Todd Laney [ToddLa]
;	Created.
;-----------------------------------------------------------------------;
        assumes ds,nothing
        assumes es,nothing

szIdleMsg:
        db  13,"Windows is idle #dx#ax                                 ",0

Int2fHandler proc far
        sub     sp,4                ; create a retf frame to patch later

        pusha
        push    ds
        push    es
        mov     bp,sp               ; [BP+20] --> retf frame

        mov     dx,DataBASE
        mov     ds,dx
        assumes ds,Data

        mov     dx,NextInt2f.off
        mov     cx,NextInt2f.sel
        mov     [bp+20].off,dx
        mov     [bp+20].sel,cx

        cmp     ax,1689h            ; is windows idle?
        jne     Int2fHandlerExit    ; ...no get out

if 1
        cCall   timeGetTime
        push    cs
        push    offset szIdleMsg
        cCall   OutputDebugStr
endif

        mov     cx,NumEvents
        jcxz    Int2fHandlerExit
        lea     si,EventTable

Int2fHandlerLoop:
        mov     ax,[si].evEventHandler.lo
        or      ax,[si].evEventHandler.hi
        jz      Int2fHandlerNext

        ;
        ; call the idle event handler
        ;
        ;   void FAR PASCAL IdleEvent(WORD idEvent, DWORD dwUser)
        ;
        mov     di,cx
        push    si
        push    [si].evEventUser.hi
        push    [si].evEventUser.lo
        call    [si].evEventHandler
        mov     cx,di

Int2fHandlerNext:
        add     si,SizeEvent
        loop    Int2fHandlerLoop

Int2fHandlerExit:
        pop     es
        pop     ds
        popa
        retf

Int2fHandler endp

sEnd    CodeSeg
	end
