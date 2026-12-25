;-------------------------------------------------------
;
;  Windows start up module
;
;  When a windows library module starts up the registers look
;  like this:
;
;  CX = heap size
;  DI = hInstance
;  ES:SI = address of command line
;  DS = Library DS
;  SS:SP,BP are valid, but not equal to DS
;
.xlist
include cmacros.inc
.list

sBegin	DATA
assumes DS,DATA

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

sEnd        DATA

externFP    <FATALEXIT>
externFP    <INITAPP>
externFP    <LOCALINIT>
externFP    <WAITEVENT>
externFP    <PEEKMESSAGE,GETMESSAGE,TRANSLATEMESSAGE,DISPATCHMESSAGE>
externFP    <GLOBALALLOC>
externFP    <GETCURRENTTASK>
externFP    <INITTASK>

externFP    <WinMain>

sBegin	CODE
assumes CS,CODE
;
;  Application startup code:
;       1. Strip off leading blanks from command line
;       2. Null terminate the command line
;       3. call INITAPP(hInstance);
;       4. call WINMAIN(hInstance, hPrevInstance, lpCommandLine, cmdShow);
;       5. call exit with parameter returned from WINMAIN
;
;  When a windows application starts up the registers look
;  like this:
;
;  AX = drive validity check (see page E-6 of DOS 2.0 manual)
;  BX = stack size
;  CX = heap size
;  DX = ?
;  DI = hInstance
;  SI = hPrevInstance
;  BP = 0
;  ES = Segment of Program Segment Prefix (see page E-8)
;  DS = Applications DS
;  SS = DS
;  SP = stack area
;
labelNP <PUBLIC,start>
        ; Generate PASCAL calling sequence, by pushing args left to right
        ; inittask expects cx, bx, sp, ss
	cCall	INITTASK
        or      ax,ax
        jz      noinit

        push    di                      ; push hInstance
        push    si                      ; hPrevInstance
        push    es                      ; lpszCmdLine
        push    bx
	push	dx			; cmdShow

        xor     ax,ax
        cCall   WAITEVENT,<ax>          ; Clear initial PostEvent that got this task started.
        cCall   INITAPP,<di>            ; do windows task initialization
        or      ax,ax
        jz      noinit
	cCall	WinMain
noinit:
	mov	ah,4ch
        int     21h

sEnd	CODE

end start
