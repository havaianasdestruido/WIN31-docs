;
;  LibInit.asm	library stub to do local init for a Dynamic linked library
;
;  NOTE!!!! link this MODULE first or you will be sorry!!!!
;
?WIN=1
?PLM=1
.xlist
include cmacros.inc
.list

ifndef SEGNAME
    SEGNAME equ <_TEXT>
endif

;
;   LibMain is the function in C code we will can on a DLL load.
;   it is assumed in the same segment as we are.
;

externNP    <LibMain>
;;;externFP    <LibMain>        ;; Use this line if LibMain is far call


externFP    <LocalInit>

.286p
createSeg %SEGNAME, CodeSeg, word, public, CODE

sBegin  DATA
assumes DS,DATA
;
; Stuff needed to avoid the C runtime coming in
;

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

sBegin  CodeSeg
    assumes cs,CodeSeg

; CX    = size of heap
; DI	= module handle
; DS	= automatic data segment
; ES:SI = address of command line (not used)
;
cProc   LibInit,<FAR,PUBLIC,NODATA>,<>
cBegin
	;
        ; Push frame for LibMain (hModule,cbHeap,lpszCmdLine)
	;
	push	di
	push	cx
	push	es
	push	si

        ;
        ; Init the local heap (if one is declared in the .def file)
        ;
        jcxz no_heap

        cCall   LocalInit,<0,0,cx>

no_heap:
        cCall   LibMain
cEnd

;   WEP()
;
;   called when the DLL is unloaded, it is passed 1 WORD parameter that
;   has no meaning
;
;   WARNING:
;
;       This function is basicly useless, you cant can any kernel function
;       that may cause the LoadModule() code to be reentered..
;
cProc   WEP,<FAR,PUBLIC,NODATA>,<>
        ParmW  WhyIsThisParamBogusDave?
cBegin
cEnd

sEnd    CodeSeg

        end     LibInit
