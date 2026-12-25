;***********************************************************************
; FindChipInt - Look for the Inport mouse chip
;
; Entry: BL = IRQ mask
;	 DX = Correct MaskPort value on entry
;
; Exit:	 Carry flag set if multiple IRQs, clear otherwise
;	 CL = 0 if no Inport mouse chip found.
;	 CL = IRQ number if a Inport chip is found on a single IRQ line
;	 CH = IRQ bit if CL has a valid IRQ number (not 0 or 1)
;
; Uses:
;***********************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

FindChipInt	proc	near

	cli				; No interrupts while we're twiddling
	in	al,dx			; Get the old interrupt mask
	IODelay
	push	ax			; Save the old interrupt mask
	mov	dx,[io_base]		; Chip I/O base address
	mov	al,ChipReset		; Reset the chip
	out	dx,al
	IODelay
	mov	al,ModeReg		; Select chip mode register
	out	dx,al			; as the current data register
	IODelay
	inc	dx			; DX points to chip mode register
	mov	al,bl			; Disable irqs
	push	dx
	mov	dx,[MaskPort]
	out	dx,al
	IODelay
	mov	al,IntRequestRegSlct	; Select 8259 interrupt request reg
	dec	dx
	out	dx,al
	IODelay
	pop	dx
	mov	ah,bl			; AH holds possible interrupt bits
	mov	cx,10			; Test 10 times max

@@:
	mov	al,TimerIntEnable + Hz0INTR0
	out	dx,al			; Generate 0 on mouse irq
	IODelay
	push	dx
	mov	dx,[AckPort]
	in	al,dx			; Read interrupt bits
	IODelay
	pop	dx
	and	al,bl			; Make sure only bits 7,5,4,3,2
	xor	al,bl			; 0's-->1's & 1's-->0's
	and	ah,al			; Eliminate non-functional irq's
	jz	NoChipInt		; Branch if all irq's eliminated
	mov	al,TimerIntEnable + HZ0INTR1
	out	dx,al			; Generate 1 on mouse irq
	IODelay
	push	dx
	mov	dx,[AckPort]
	in	al,dx			; Read interrupt bits
	pop	dx
	and	al,bl			; Make sure only bits 7,5,4,3,2
	and	ah,al			; Eliminate non-functional irq's
	jz	NoChipInt		; Branch if all irq's eliminated
	loop	@B
	mov	bl,ch			; BL will end up with the # of irq's
	mov	bh,ah			; BH <-- irq #
	mov	cl,7

ChipIntNumLoop:
	shl	ah,1
	jnc	@F
	mov	al,cl			; AL <- irq #
	inc	bx			; Increment # of irq's

@@:
	loop	ChipIntNumLoop
	dec	bl			; More than 1 irq
	jnz	MultipleChipInts	; Branch if multiple irq's
	mov	cl,al			; CL ends up with irq #
	mov	ch,bh			; CH ends up with irq bit
	clc				; Indicate not multiple interrupts
	jmp	short FindChipIntEnd

NoChipInt:
	xor	cl,cl			; Irq 0 --> no chip irq
					; Carry clear from xor cl,cl
	jmp	short FindChipIntEnd

MultipleChipInts:
	stc				; Return multiple chip irq's

FindChipIntEnd:
	mov	al,InServiceRegSlct	; Restore 8259
	push	dx
	mov	dx,[AckPort]
	out	dx,al
	IODelay
	pop	dx
	pop	ax
	push	dx
	mov	dx,[MaskPort]
	out	dx,al
	pop	dx

;
; CL = irq # or 0 if no chip irq found or 1 if multiple chip irq's found
; CH = irq bit if cl has a valid irq #
;

	sti				; Interrupts ok again
	ret

FindChipInt	endp

;*****************************************************************************
;
; FindSerMouse - detect the serial mouse 'M' twice
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

FindSerMouse	proc near

	pushf				; Save interrupt state
	cli

NextCard:
	lodsw				; Get serial port information
	mov	[io_base],ax
	lodsb
	mov	[vector],al
	lodsb
	mov	[mask_8259],al
	cmp	byte ptr [io_base],0	; If io_base = 0 then no mouse
	jne	@F
	popf				; Restore interrupt state
	stc
	ret				; No mouse found

@@:
	mov	dx,[io_base]
	add	dl,3			; Line control reg
	IODelay
	in	al,dx
	push	ax			; Save original line control reg
	mov	al,80h			; Access divisor latches
	IODelay
	out	dx,al
	dec	dx			; High order divisor latch
	dec	dx
	IODelay
	in	al,dx
	push	ax
	xor	al,al
	IODelay
	out	dx,al
	dec	dx			; Low order divisor latch
	IODelay
	in	al,dx
	push	ax
	mov	al,96
	IODelay
	out	dx,al
	add	dl,3			; Line control
	mov	al,00000010b		; Access int enable reg
	IODelay
	out	dx,al
	dec	dx			; Int enable reg
	dec	dx
	IODelay
	in	al,dx
	push	ax
	xor	al,al
	IODelay
	out	dx,al			; Disable 8250 interrupts
	IODelay
	add	dl,4			; Line status
	IODelay
	in	al,dx			; Clear error flags
	dec	dx			; Modem control
	IODelay
	in	al,dx
	push	ax
	call	TestLoop		; Go find 'M'
	mov	dx,[io_base]
	jnc	@F
	pop	ax
	add	dl,4
	out	dx,al			; Restore modem control
	pop	ax
	sub	dl,3
	IODelay
	out	dx,al			; Restore interrupt enable
	inc	dx
	inc	dx
	mov	al,80h
	IODelay
	out	dx,al			; Select divisor latches
	sub	dl,3
	pop	ax
	IODelay
	out	dx,al			; Restore lsb of divisor
	inc	dx
	pop	ax
	IODelay
	out	dx,al			; Restore msb of divisor
	inc	dx
	inc	dx
	pop	ax
	IODelay
	out	dx,al			; Restore line control
	jmp	NextCard		; Try next possible serial card

@@:
	inc	dx			; Int enable register
	mov	al,00000001b		; Enable interrupts from the 8250
	out	dx,al
	add	sp,10			; Clear saved parameters off of stack
	popf				; Restore interrupt state
	mov	MOUSE:[MouseStateVars].SVMouseType,MouseTypeSer ; Set mouse type
	mov	al,[vector]
	sub	al,8
	mov	MOUSE:[MouseStateVars].SVMouseIrq,al	; Set IRQ number
					; Carry flag cleared by sub al,8
					; or sub sp,10
	ret

FindSerMouse	endp

;-----------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

TestLoop	proc	near

	mov	al,00000001b		; Set rts, reset dtr
	out	dx,al			; This powers down the mouse
	sub	dl,4			; Data reg
	pushf				; Save DS and interrupt enable
	sti				; Let those timer interrupts in
	xor	ax,ax
	mov	ds,ax
	assume	ds:abs0
	mov	bx,offset timer_low
	mov	cl,abs0:[bx]
	in	al,dx

@@:
	cmp	cl,abs0:[bx]		; Get stray data for 0-55msec
	je	@B			; Line up at beginning of next tick
	mov	ah,[DelayTime1]		; Get desired delta time
	in	al,dx

@@:
	mov	al,abs0:[bx]		; Get current time
	sub	al,cl			; Calc current delta time
	cmp	ah,al			; Get stray data for full FASTDELAY1
					; or SLOWDELAY1
	jae	@B
	mov	ax,cs			; DS = Code segment
	mov	ds,ax			; Two instructions needed
	assume	ds:MOUSE
	popf
	add	dl,5			; Line status
	in	al,dx			; Clear error flags
	dec	dx			; Modem control
	mov	al,00001011b		; Reset rts, reset dtr
	IODelay
	out	dx,al			; This powers up the mouse
	jmp	LookForM		; See if mouse responds (carry flag ret)
					; (No need for ret, LookForM handles)

TestLoop	endp


