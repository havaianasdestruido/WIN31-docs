	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include init.inc
	include	mousevar.inc

;**************************************************************************
;
; D O S   E N T R Y   P O I N T
;
;**************************************************************************

entry	segment	byte public 'ENTRY'

;
; P U B L I C S	from entry code
;

if	comdrv
	public	com_parms, parm_count, pEnvSeg

ifndef	V820
	public	my_stack
endif	; NOT V820

else	; sysdrv
	public	attrib, ptrsav, strategy, ms$entry, ThrowAwayAll
endif	; comdrv

if	sysdrv
	public	int33stub, int2fstub, int10stub, HWintStub

ifdef	LCD
	public	TimerStub
endif	; LCD

if	AMSTRAD
	public	KeyboardStub
endif	; AMSTRAD

;
; C O D E
;

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

mouse_code:
	dd	-1			; Pointer to next header
attrib	dw	1000000000000000B	; Attribute, character device
	dw	strategy		; Strategy routine
	dw	ms$entry		; Interrupt routine
	db	'MS$MOUSE'		; Name

.ERRNZ		($ - mouse_code) - 18	; Keep device driver block together

ptrsav		dd	0

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

strategy	proc	 far

	 mov	 word ptr [ptrsav],bx
	 mov	 word ptr [ptrsav + 2],es
	 ret

strategy	endp

;
;----- M S   D O S   E N T R Y -----------------------------------------;
;

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

ms$entry	proc	far

	pushf				; Save environment
	push	bx			; Save environment
	push	ds			; Save environment
	lds	bx,[ptrsav]		; Restore pointer to struct
	assume	ds:nothing
	cmp	ds:[bx].CommandCode,MAX_FUNCTION ; Is it a valid request?
	ja	DevIntDone2		; No - skip
	cmp	ds:[bx].CommandCode,DD_INIT ; INIT request?
	jne	DevIntDone1		; No - skip
	push	ax			; Save environment
	push	cx			; Save environment
	push	dx			; Save environment
	push	di			; Save environment
	push	si			; Save environment
	push	bp			; Save environment
	push	es			; Save environment
	call	mouse:ms$init		; Call initialization routine
	assume	ds:nothing, es:nothing
	pop	es			; Restore environment
	assume	es:nothing
	pop	bp			; Restore environment
	pop	si			; Restore environment
	pop	di			; Restore environment
	pop	dx			; Restore environment
	pop	cx			; Restore environment
	pop	ax			; Restore environment
	jmp	short DevIntDone3	; Skip the error status

DevIntDone1:
	assume	ds:nothing
	mov	ds:[bx].Status,B$DONE	; Return done with no error status
	jmp	short DevIntDone3	; Skip the error status

DevIntDone2:
	assume	ds:nothing
	mov	ds:[bx].Status,B$DONE OR B$ERROR OR B$UnknownCommand
					; Return unknown command error

DevIntDone3:
	assume	ds:nothing
	pop	ds			; Restore environment
	assume	ds:nothing
	pop	bx			; Restore environment
	popf				; Restore environment
	retf				; Return to DOS

ms$entry	endp

ThrowAwayAll	label	near

else	; NOT sysdrv

	org	2CH

pEnvSeg		dw	?		; Segment address of environment

	org	80h

parm_count	db	?		; # of characters in command line
					; parameter string
com_parms	db	127 dup (?)	; Offset of command line parameter
					; string in psp

	org	100h

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:MOUSE

mouse_code:
	db	0E9h
	dw	mouse:ms$init - 103h
;	jmp	MOUSE:ms$init		; Call initialization routine

ifndef	V820
my_stack:
endif	; NOT V820
endif	; NOT sysdrv

if	comdrv

	org 5ch + OptimizeSizeOfStubs	; Reserve room for stubs

else	; NOT comdrv

	include	stubs.inc

ifndef	V820
	include	srmemory.inc
endif	; NOT V820

endif	; NOT comdrv

entry	ends

	end	mouse_code
