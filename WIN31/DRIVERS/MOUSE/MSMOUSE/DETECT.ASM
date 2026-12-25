	page	,132

;***************************************************************************
;                                                                          *
;   Copyright (C) 1987 by MSC Technologies, Inc
;                                                                          *
;***************************************************************************

        title	Bus Card Detect Code

.xlist
include cmacros.inc
include mouse.inc
.list

??_out	bus_init

sBegin  Data

m_ports dw      03f8h,02f8h,0338h,0238h,0ffffh  ; possible mouse port bases
m_ints  dw      0ah,0bh,0ch,0dh,0fh             ; possible mouse interrupt
at_ints dw      072h,073h,074h,077h,0ffffh      ;       locations
m_mask  dw      04h,08h,010h,020h,080h  	; possible irq masks
at_mask dw      04h,08h,010h,080h,0ffffh
trapped db      0                               ; interrupt trapped flag
picport dw      0                               ; pic port access
mask1   db      0                               ; storage for 8259 int values
mask2	db	0
m_286   db      0                       	; flag for PC AT

		even

;M. KAL 12-06-90
;c1_port         dw      0               ; first card port
;c1_vect         db      0               ; first card interrupt vector
;c1_mask         db      0              ; first card interrupt contrlr mask
;
;c2_port         dw      0               ; second card port
;c2_vect         db      0               ; second card interrupt vector
;c2_mask         db      0               ; second card interrupt contrlr mask
;		dw	0

c_port         dw      0               ; card port
c_vect         db      0               ; card interrupt vector
c_mask         db      0              ; interrupt contrlr mask

public c_port, c_vect			; ver 7.1 win3.1
					; august 26th, 1991

m_ctrl		db	?
number_buttons	db	?
	public 	m_ctrl,number_buttons
	public	c_port, c_vect, c_mask
;M. KAL end

msport  DW      0                       ; mouse COMM I/O port base
msvect  DB      0                       ; mouse vector number
msmask  DB      0                       ; interrupt mask
ComIntr	dw	0			; original com int vector
	dw	0
sEnd    Data

sBegin  Code
assumes cs,Code
assumes ds,Data

;===========================================================================
;=
;=	DETECT.ASM	This module contains code to detect the port address
;=			and IRQ level of any installed bus cards.  Up to two
;=			mouse cards are detected and are refered to as CARD1
;=			and CARD2.
;=
;=			The bus card will generate an interrupt when the MODEM
;=			CONTROL REGISTER is maniulated in a certain way.  This
;=			is done in the procedure CARD_INT.  The procedure
;=			BUS_INIT is the main routine that tries all of the
;=			different port/IRQ combinations.
;=
;=			This module also contains routines to set the port
;=			and IRQ to user specified values.
;=
;===========================================================================


	public	bus_init

;=============================================================================
;= Name:	Bus_init
;= Purpose:	Locate the bus mouse
;= Input:	None
;= Output:	Card values are stored in C1_* and C2_*
;=============================================================================
bus_init	proc	near
	pushf
	push	ds
	push	es
	push	si
	push	di

;	call	is286			; determine if processor is 286
;	mov	m_286,al		; save value
	mov	cx,0
p_try:
	lea	di,m_ports		; address of port list
	add	di,cx			; point to current port
	add	di,cx			; add twice for word offset
	mov	ax,[di]			; load current port
	mov	msport,ax
	cmp	ax,-1			; see if all ports tryed
	je	no_port			; no mouse found
p_names:
	mov	dx,msport		; get the current test port base
	add	dx,CIIREG		; point to interrupt id register
	in	al,dx			; save initial value
	jmp	$+2			; this is a delay tactic
	test	al,0f8h 		; is this a valid COMM Port?
	jnz	next_port		; no.  no COMM port

	push	cx			; save port counter
	call	try_irqs		; initialize port
	pop	cx			; recover port counter
	jnc	ok_port			; looks like we found it
next_port:
	inc	cx			; move to next port
	jmp	p_try			; begin next port
no_port:
	call	port_reset		; reset main msmouse variables
	pop	di
	pop	si
	pop	es
	pop	ds
	popf
	ret
ok_port:
	call	port_save		; save the current port's values
;M. KAL 12-06-90 change for single port
;	jc	next_port
;M. KAL end
	call	port_reset
	pop	di
	pop	si
	pop	es
	pop	ds
	popf
	ret
bus_init	endp

;=============================================================================
;= Name:	port_reset
;= Purpose:	Reset the port values to zero
;= Input:	None
;= Output:	All MSMOUSE variables port and irq values = 0
;=============================================================================

port_reset:
	xor	ax,ax
	mov	msport,ax
	mov	msvect,al
	mov	msmask,al
	ret

;=============================================================================
;= Name:	Try_irqs
;= Purpose:	Try all possible irq levels for the current port
;= Input:	MSPORT = current port being tryed
;= Output:
;=============================================================================

try_irqs	proc	near
	xor	cx,cx			; start at first irq
	dec	cx
	mov	picport,msk_port_low
next_irq:
	inc	cx
	cmp	cx,PCIRQS		; check for all PC irqs
	jle	first_pic		; if less, still on first pic
;	cmp	m_286,0			; check for PC AT
;	je	no_irq			; out of irqs
	mov	picport,msk_port_high
first_pic:
	lea	di, m_mask
	add	di,cx			; point to current port
	add	di,cx			; add twice for word offset
	mov	ax,[di]			; get the current mask
	cmp	ax,-1			; check for end of irqs
	je	no_irq
	mov	msmask,al		; save the inable mask
	call	int_set			; set the interrupt vector
	mov	al,msmask
	not	al			; complement for 8259
	call	disable_irq		; disable all interrupts
	call	card_int		; cause interrupt
	call	enable_irq		; restore original interrupts
	call	int_reset		; reset the interrupt vector

	cmp	trapped,0		; check for interrupt
	je	next_irq
	cmp	cx,0			; check for irq 2
	jne	irq_ok
;	cmp	m_286,0			; check for 80286 processor
;	je	irq_ok

	mov	picport,msk_port_high	; set mask for second pic
	mov	cx,PCIRQS		; restart count for 2nd pic
	jmp	next_irq
irq_ok:
	clc
	ret
no_irq:
	stc
	ret
try_irqs	endp

;=============================================================================
;= Name:	Card_int
;= Purpose:	Cause Mouse Systems bus mouse card to issue an interrupt
;= Input:	IRQ must be enabled through the 8259
;= Output:
;=============================================================================

card_int	proc	near
	mov	dx,msport		; get the current test port base
	add	dx,MCREG		; point to modem control register
	in	al,dx			; read the modem control register
	jmp	$+2
	push	ax			; save the modem control register
;
; Send out 2
;
	mov	al, 2
	out	dx,al			; reset DTR, reset Out2
	jmp	$+2			; wait for i/o
;
; Send out 3
;
	mov	al, 3
	out	dx,al
	jmp	$+2			; wait for i/o
;
; Send out the 7
;
	mov	al, 7
	out	dx,al
	jmp	$+2			; wait for i/o
;
; Delay
;
	push	cx
	Mov	Cx,08			; Delay Count
CI_Loop:
	Loop	CI_Loop
;
; clear com port
;
	mov	dx, msport
	in	al, dx
	add	dx, 5
	in 	al, dx
	mov	dx, msport
	add	dx, MCREG
	mov	trapped,0		; clear the flag bit
;
; Send out the 6
;
	mov	al, 6
	out	dx,al			; set Out1 to cause interrupt
	jmp	$+2			; wait for i/o
;
; Wait for Int
;
	mov	cx,0fffh
card_loop:
	loop	card_loop
	pop	cx
	pop	ax			; recover original MC register
	out	dx,al			; restore original MC register
	jmp	$+2			; wait for i/o
	ret
card_int	endp

;=============================================================================
;= Name:	Int_trap1
;= Pupose:	Trap routine for generated interrupts for 1st 8259
;= Input:
;= Output:	trapped = 1, interrupt has been detected.
;=============================================================================

int_trap1	proc	far
	push	ax
	push	dx
	push	ds

	mov	ax, _DATA
	mov	ds, ax
	assumes ds, Data

	mov	dx,msport	; get current port address
	in	al,dx		; clear data
	jmp	$+2
	add	dx,5		; point at line status
	in	al,dx		; clear errors
	jmp	$+2

	mov	trapped,1

	mov	al,20h
	out	020h,al
	jmp	$+2

	pop	ds
	pop	dx
	pop	ax
	iret
int_trap1	endp

;=============================================================================
;= Name:	Int_trap2
;= Pupose:	Traps generated interrupts for 2nd 8259
;= Input:	None
;= Output:	None
;=============================================================================

int_trap2	proc	far
	push	ax
	mov	al,20h		; end of interrupt command
	out	0a0h,al		; output to second AT
	jmp	$+2
	pop	ax
	jmp	int_trap1
int_trap2	endp

;=============================================================================
;= Name:	Int_set
;= Purpose:	Set the interrupt vector to trap routine
;= Input:	CX = offset into trap table
;=
;=============================================================================

int_set	proc	near
	push	bx
	lea	di,m_ints		; list of irq levels
	add	di,cx			; point to current irq
	add	di,cx			; add twice for word offset
	mov	di,[di]			; get interrupt number
;
; get and save interrupt vector
;
	mov	ax,di
	mov	msvect,al
	mov	ah, 35h
	int	21h
	mov	ComIntr, bx
	mov	ComIntr+2, es
;
; set interrupt vector
;
	mov	ah, 25h
	mov	al, msvect
	mov	dx,CodeOFFSET int_trap2	; get offset of trap routine
	cmp	al,0fh		; check for first 8259
	jg	int_2nd
	mov	dx,CodeOFFSET int_trap1	; get offset of trap routine
int_2nd:
	push	ds
	push	cs
	pop	ds
	int	21h
	pop	ds
	sti
	pop	bx
	ret
int_set	endp

;=============================================================================
;= Name:	Int_reset
;= Purpose:	Reset the interrupt to its original value
;= Input:	CX = offset into current int table
;= Output:
;=============================================================================

int_reset	proc	near
	push	bx
	push	dx

	push	ds
	mov	ah, 25h
	mov	al, msvect
	mov	dx, ComIntr
	mov	bx, ComIntr+2
	mov	ds, bx
	int	21h
	pop	ds

	pop	dx
	pop	bx
	ret
int_reset	endp

;=============================================================================
;= Name:	Disable_irq
;= Pupose:	Disable irqs for test for MSC bus card
;= Input:	al = mask for interrupt to enable
;= Output:
;=============================================================================

disable_irq	proc	near

	push	ax			;
	in	al, 0a1h		; slave 8259 intr. mask register
	mov	mask2, al		;
	jmp	$+2			;
	in	al, 021h		; master 8259 intr. mask register
	mov	mask1, al		;
	jmp	$+2			;
	mov	al, 11111011b		;
	out	021h, al		; enable slave interrupt
	jmp	$+2			;
	mov	dx, picport		;
	pop	ax			;
	out	dx, al			;
	ret				;
disable_irq	endp

;=============================================================================
;= Name:	Enable_irq
;= Pupose:	Restore 8259 to original state
;= Input:	MASK1 = original interrupt mask
;= Output:
;=============================================================================

enable_irq	proc	near
	mov	al, mask2
	out	0a1h, al
	jmp	$+2
	mov	al, mask1
	out	021h, al
	ret
enable_irq	endp

;=============================================================================
;= Name:	Port_save
;= Purpose:	Save the current port values for later use
;= Input:
;= Output:
;=============================================================================

;M. KAL 12-04-90 changed for single port
port_save	proc	near
;	cmp	c_port,0		; check for port
;	jne	ok_2
	mov	ax,msport
	mov	c_port,ax
	mov	al,msvect		; save the vector number
	mov	c_vect,al		; save the vector number
	mov	al,msmask		; save the PIC mask
	not	al			;
	mov	c_mask,al		; save the PIC mask
;	stc
	ret
;ok_2:
;	mov	ax,msport
;	mov	c2_port,ax
;	mov	al,msvect		; save the vector number
;	mov	c2_vect,al		; save the vector number
;	mov	al,msmask		; save the PIC mask
;	not	al			;
;	mov	c2_mask,al		; save the PIC mask
;	clc
;	ret
;M. KAL end
port_save	endp

comment |

;---------------------------------------------------------------------
;
;	is286()
;
;	Function:
;	   Determine if processor is an iAPX 80286
;
;	Input:
;	   Nothing.
;
;	Returns:
;	   0 -> nope
;	   2 -> yes
;
;	Remarks:
;
;---------------------------------------------------------------------

is286		proc	near

		mov	bx,sp		; save current stack pointer
		push	sp		; put sp onto the stack
		pop	ax		; get the value pushed

		sub	ax,bx		; was current sp pushed ?
		sar	ax,1		; divided by 2
		inc	ax		; plus one

		ret			; and return
is286		endp

|

sEnd    Code
end
