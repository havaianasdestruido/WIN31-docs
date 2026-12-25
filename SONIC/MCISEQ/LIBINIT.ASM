?PLM = 1	;PASCAL Calling convention is DEFAULT.
?WIN = 0	;Windows calling convention.

	PMODE = 1
	.xlist
include	cmacros.inc
	.list

createSeg %SEGNAME, CodeSeg, word, public, CODE

;	-	-	-	-	-	-	-	-	-

externFP	<LocalInit>

;	-	-	-	-	-	-	-	-	-

sBegin	DATA

assumes DS, DATA
	org 0			;Base of DATA segment.

	DD 0			;So null pointers get 0.
maxRsrvPtrs = 5
	DW maxRsrvPtrs
usedRsrvPtrs = 0
labelDP	<PUBLIC, rsrvptrs>

DefRsrvPtr	MACRO	name
globalW	name, 0
usedRsrvPtrs = usedRsrvPtrs + 1
ENDM

DefRsrvPtr	pLocalHeap	;Local heap pointer.
DefRsrvPtr	pAtomTable	;Atom table pointer.
DefRsrvPtr	pStackTop	;Top of stack.
DefRsrvPtr	pStackMin	;Minimum value of SP.
DefRsrvPtr	pStackBot	;Bottom of stack.

if maxRsrvPtrs - usedRsrvPtrs
	DW maxRsrvPtrs - usedRsrvPtrs DUP (0)
endif

public	__acrtused
	__acrtused = 1

externW	_hInstance

sEnd	DATA

;	-	-	-	-	-	-	-	-	-

sBegin	CodeSeg
assumes	cs, CodeSeg

;	-	-	-	-	-	-	-	-	-

;@doc	INTERNAL MCIWAVE
;
;@asm	LibInit |
;	This function initializes local memory for a DLL, and calls
;	the LibMain function of the DLL.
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
cProc   LibInit,<FAR, PUBLIC, NODATA>,<>
cBegin
	mov	_hInstance, di
	jcxz	LibInit_Exit	;If there is no local heap, skip LocalInit.
	cCall	LocalInit <ds, 0, cx>	;wSegment, pStart, pEnd.
LibInit_Exit:
cEnd

;	-	-	-	-	-	-	-	-	-

;   WEP()
;
;   called when the DLL is unloaded, it is passed 1 WORD parameter that
;   determines if the system is shuting down or just the DLL is dieing
;
;
cProc   WEP,<FAR,PUBLIC,NODATA>,<>
        ParmW  WhyIsThisParamBogusDave?
cBegin <nogen>
	mov	ax,1
	ret	2
cEnd <nogen>

;	-	-	-	-	-	-	-	-	-

sEnd	CodeSeg

;	-	-	-	-	-	-	-	-	-

	END	LibInit
