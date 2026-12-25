;*
;*	COW : Character Oriented Windows
;*
;*	cow.inc : general assembly include file

memM = 1
?WIN = 0

?PLM = 0
?TF = 1
?DF = 1
?NODATA = 1

	include	cmacros.inc	;* must be version 2.09 or higher

createSeg _DATA,DATA,WORD,PUBLIC,DATA,DGROUP
createSeg _TEXT,SCREEN,BYTE,PUBLIC,CODE

defGrp DGROUP,DATA

isaMax			equ	14	;* MUST AGREE WITH CWINDOWS.H

cPublic	MACRO	n,c,a
	cProc	n,<FAR, PUBLIC, c>,<a>
ENDM

cPrivate MACRO	n,c,a
	cProc	n,<FAR, PUBLIC, c>,<a>
ENDM

; define misc. register pairs
;
regptr  esax,es,ax
regptr  esbx,es,bx
regptr  essi,es,si
regptr  esdi,es,di
regptr  dssi,ds,si
regptr  dsdi,ds,di
regptr  cssi,cs,si
regptr  csdi,cs,di
regptr  dxax,dx,ax
regptr  ssbx,ss,bx
regptr	dsbx,ds,bx

PushArg	MACRO	arg_list		;; Push multiple registers
	irp	x,<arg_list>
		push	x
	endm
ENDM


;*	* Assembly time Assert *

Assert	MACRO	expr		;;* Assembly time assertion check
    IFE expr
	%OUT Assertion Failed !expr!
	.ERR
    ENDIF
ENDM

;*	* Run time Asserts *

IFDEF DEBUG
IFNDEF ?LOADER
IFNDEF ?LDDEBUG
;externFP <CowAssertFailed>
ENDIF
ELSE
IFNDEF ?LOADER_ASM
;externNP <CowAssertFailed>		;* loader assert trap
ENDIF
ENDIF

AssertEq MACRO	p1,p2		;;* Run time assert 2 values equal
	LOCAL	ok
	cmp	p1,p2
	je	ok
;	cCall	CowAssertFailed
ok:
ENDM
AssertNe MACRO	p1,p2		;;* Run time assert 2 values not equal
	LOCAL	ok
	cmp	p1,p2
	jne	ok
;	cCall	CowAssertFailed
ok:
ENDM
AssertSet MACRO	p1,m		;;* Run time assert value masked is non-zero
	LOCAL	ok
	test	p1,m
	jnz	ok
;	cCall	CowAssertFailed
ok:
ENDM
AssertReset MACRO p1,m		;;* Run time assert value masked is zero
	LOCAL	ok
	test	p1,m
	jz	ok
;	cCall	CowAssertFailed
ok:
ENDM
AssertUp MACRO			;;* Run time assert that D flag is clear
	LOCAL	ok
	push	ax
	pushf			;;* push flags
	pop	ax		;;* ax = flags
	test	ax,400h		;;* D flag
	pop	ax		;;* restore AX
	jz	ok
;	cCall	CowAssertFailed	;;* D flag not reset !!!
ok:
ENDM
ELSE ;!DEBUG
AssertEq MACRO	p1,p2
ENDM
AssertNe MACRO	p1,p2
ENDM
AssertSet MACRO	p1,p2
ENDM
AssertReset MACRO p1,p2
ENDM
AssertUp MACRO
ENDM
ENDIF

;********* ExitTrueUnless *********
;*	entry : label = label to jump to to return FALSE
;*	* TRICK : use the MOV AX,.... instruction to hide an XOR AX,AX
;*	exit : if entered from top of macro : AX != 0,
;*		if entered from label : AX == 0.

ExitTrueUnless	MACRO	label
	DB	0B8H			;; MOV AX,....
label:
	XOR	AX,AX
ENDM

