;*
;*	COW : Character Oriented Windows
;*
;*	screen.inc : screen specific stuff

;*	* Assembler version of SA structure (see defcolor.c for C version) *
SA	STRUC
	bFiller	DB	?		;* filler
	caSa	DB	?		;* character attribute
SA	ENDS

;* Some chars needed by fnWriteln procedure *

CR                      equ     0dh     ;carriage return char.
LF                      equ     0ah     ;line feed char.
SLASH_N                 equ     0ah     ;back-slash character.
NULL                    equ     0       ;string termination.

TRUE                    equ     1
FALSE                   equ     0

;*	* UNIONS :
caColor		EQU BYTE PTR caSa		;* color initial value
caMono		EQU BYTE PTR bFiller		;* b&w initial value
rgcaFill	EQU WORD PTR bFiller		;* near pointer to array

dmNormal	EQU	0
dmText		EQU	1
dmForeBack	EQU	2
dmFore		EQU	3
dmBack		EQU	4
dmTextFore	EQU	5
dmTextBack	EQU	6
dmSpecialMin	EQU	7
dmTextMapB	EQU	7
dmTextMapF	EQU	8
dmMapB		EQU	9
dmMapF		EQU	10

;*	* Special values (for mouse drawing)
ayNil		EQU	255		;* set ayDrawing to ayNil if not drawing

;*	* Video Requests (see VideoRequest macro) *
vreqSetState		equ	0
vreqSetCursorType	equ	1
vreqSetCursorPosition	equ	2
vreqGetCursorPosition	equ	3
vreqSetActivePage	equ	5
vreqGetState		equ	15
vreqGetInfo		equ	17		;* al = 20H
vreqCharGen		equ	17		;* al <=4
vreqAlternateSelect	equ	18
vreqGetDisplayCode	equ	26
vreqGetExtendedInfo	equ	27

;*	* i/o ports
portVideoStatus	EQU	03dah		;* CRT status register
portModeControl	EQU	03d8h		;* Mode control for blinking

portStatusMono	EQU	03bah		;* status for mono
portModeMono	EQU	03b8h		;* Mode control for mono

portEgaSpecial	EQU	03c0h		;* EGA special address mode register

;*	* mode values (for OUT portModeControl)
modeInit	EQU	00001001B	;* HARD CODED
					;* 80x25, alpha, color, video enabled

caInit		EQU	0		;* start with color 0 (find background
					;*  color from start screen)

;*****************************************************************************
;*	* Video Support Macros *
;*****************************************************************************

;********** CalcCoord **********
;*	entry : axPos = ax position
;*		ayPos = ay position
;*	exit : AX = address of character in video segment
;*	* ONLY USE THIS MACRO IF YOU KNOW THE MOUSE IF OFF !!!
;*	* TRASHES AX,BX

CalcCoord MACRO axPos,ayPos
	mov	al,ayPos
	mul	axMac
	mov	bl,axPos
	xor	bh,bh
	add	ax,bx
	shl	ax,1		; ax = (ayPos * axMac + ayPos) * 2
ENDM

;********** WaitVerticalRetrace *********
;* MACRO
;*	entry : n/a
;*	* Wait for vertical retrace
;*	exit : n/a

WaitVerticalRetrace MACRO
	LOCAL	wait_for_it

	mov	dx,portVideoStatus
wait_for_it:
	in	al,dx
	test	al,8
	jz	wait_for_it

ENDM

;********** WaitRetraceDefinite **********
;* MACRO
;*	entry : DX = portVideoStatus
;*	* waits for the start of a horizontal retrace
;*	* so video memory can be accessed flicker-free.
;*	exit : INTERRUPT DISABLED
;*		TRASHES AX, DX retained

WaitRetraceDefinite MACRO
	local	enable_int_window, wait_for_noretrace, wait_for_retrace, do_it

enable_int_window:
	sti
	mov	ah,20			;* magic number of iterations
	cli				;* clear interrupts for magic loop
wait_for_noretrace:
	dec	ah
	jz	enable_int_window
	in	al,dx			; fetch status
	test	al,8
	jnz	do_it
	test	al,1			; horizontal retracing?
	jnz	wait_for_noretrace	; yes, wait until no retrace
wait_for_retrace:
	in	al,dx			; fetch status
	test	al,9			; horizontal/vertical retracing?
	jz	wait_for_retrace	; no, wait...
do_it:
ENDM

;********** StartDrawCrit **********
;* MACRO
;*	* like WaitRetraceDefinite, but test if we have to wait first
;*	* next critical regions with StartDrawCrit/EndDrawCrit

StartDrawCrit MACRO
	local	no_wait

	cmp	fWaitRetrace,0
	je	no_wait

	WaitRetraceDefinite
no_wait:
ENDM

;********** EndDrawCrit **********
;* MACRO
;*	* after StartDrawCrit and the critical operation, enable interrupts

EndDrawCrit MACRO
	sti
ENDM

;********** PrepareDraw **********
;*	entry : axPos = ax position
;*		ayPos = ay position
;*	* Calculate the screen position of the character specified
;*	* set ayDrawing to the row being drawn, clear fMouseLockedOut first
;*	exit : ES:DI = address of character (lpch)
;*	* TRASHES AX,BX

PrepareDraw MACRO axPos,ayPos
	mov	al,ayPos
	mov	ayDrawing,al			;* set drawing location
	mul	axMac
	mov	bl,axPos
	xor	bh,bh
	add	ax,bx
	shl	ax,1		; ax = (ayPos * axMac + ayPos) * 2
	mov	di,ax
	mov	es,psVideo
ENDM

;********** VideoRequest **********
;*	entry : vreq = video request
;*	* call the BIOS to perform a video request (int 10H).
;*	exit : depends on function

VideoRequest MACRO vreq
	mov	ah,vreq
	int	10h
ENDM

;********** VideoRequestParm **********
;*	entry : vreq = video request
;*		parm = constant parameter to be passed in AL
;*	* more code efficient version of VideoRequest
;*	exit : depends on function

VideoRequestParm MACRO vreq,parm
	mov	ax,(vreq SHL 8) OR parm
	int	10h
ENDM

