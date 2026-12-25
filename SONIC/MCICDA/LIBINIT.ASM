	page	,132
;-----------------------------Module-Header-----------------------------;
; Module Name:  LIBINIT.ASM
;
; library stub to do local init for a Dynamic linked library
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
?WIN=0	    ; Windows calling convention
PMODE=1

	.xlist
include cmacros.inc
        .list

ifndef SEGNAME
    SEGNAME equ <_TEXT>
endif

createSeg %SEGNAME, CodeSeg, word, public, CODE

;-----------------------------------------------------------------------;
;   external functions
;
        externFP    LocalInit           ; in KERNEL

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

externW	_hInstance

sEnd        Data

;-----------------------------------------------------------------------;

sBegin  CodeSeg
        assumes cs,CodeSeg

;	-	-	-	-	-	-	-	-	-

;@doc	INTERNAL
;
;@asm	LibInit |
;	This function initializes local memory for a DLL.
;
;@reg	DI |
;	Contains the the handle to the module being initialized.
;
;@reg	DS |
;	Contains the data segment of the module.
;
;@reg	CX |
;	Contains the size of the local heap.  If this is zero, there
;	is no local heap, and LocalInit is not called.
;
;@reg	ES:SI |
;	Points to the command line.
;
;@rdesc	Returns TRUE on success, else FALSE.
;
cProc   LibEntry,<FAR,PUBLIC,NODATA>,<>
cBegin
	mov	_hInstance, di
	mov	ax, di		; Init return value to TRUE
        ;
        ; Init the local heap (if one is declared in the .def file)
        ;
        jcxz no_heap

        cCall   LocalInit,<ds,0,cx>	;wSegment, pStart, pEnd.

no_heap:
cEnd

;	-	-	-	-	-	-	-	-	-

;@doc	INTERNAL
;
;@func	BOOL | WEP |
;	Module cleanup function called by Windows when the module is being
;	unloaded.
;
;@parm	BOOL | fSystemExit |
;	Indicates Windows is being exited.
;
;@rdesc	Returns TRUE always.

cProc	WEP,<FAR, PUBLIC, NODATA>,<>
;	BOOL	fSystemExit
cBegin nogen
	mov	ax, 1
	retf	2
cEnd nogen

;	-	-	-	-	-	-	-	-	-

sEnd    CodeSeg

        end     LibEntry
