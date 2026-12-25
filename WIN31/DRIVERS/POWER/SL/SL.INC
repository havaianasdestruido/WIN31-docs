;
; SL.INC
;
; (C) Copyright	Intel Corporation	1991-1992
;
; Contains the equates, macros and structures used by callbios.asm
;

SLASTEP		equ		0

ifndef	TRUE
TRUE		equ		1
endif

ifndef	FALSE
FALSE		equ		0
endif

INTELAPMCALL		equ	5380h

;
; CallAPMBIOS macro
;

CallSLAPMBIOS	MACRO
		LOCAL	DonotShiftAX
		LOCAL	ExitCallSLAPMBIOS
		mov	dx, [ASMIPortAddress]
		push	bx
		mov	bl, SLASTEP
		cmp	bl, [SLMajorStep]
		jnz	DonotShiftAX
		db	0C1h, 0E0h, 010h		; shl	eax, 16d
		pop	bx
		in	al, dx
		nop
		jmp	ExitCallSLAPMBIOS
DonotShiftAX:
		pop	bx
		out	dx, al
		nop
ExitCallSLAPMBIOS:
		ENDM

CalEventTime STRUC
	sHours		db	?
	sMinutes	db	?
	sSeconds	db	?
CalEventTime ENDS

CalEventDate	STRUC
	sDay		dw	?
	sMonth		dw	?
	sYear		dw	?
	sCentury	dw	?
CalEventDate	ENDS
