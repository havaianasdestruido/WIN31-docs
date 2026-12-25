	public	attmouse_int
attmouse_int	proc	far
assumes	CS,DATA
	push	ax
	push	ds
	mov	ax,_DATA
	mov	ds,ax
assumes	DS,DATA
	in	al,IMR				; turn off keyboard interrupt
	or	al,KBOFF
    IODelay
	out	IMR,al
	mov	al,eoi				; acknowledge interrupt
    IODelay
	out	ack_port,al
    IODelay
	in	al,KBD_DATA			; get the data
	sti					; give others a chance

	cmp	[mcounter],MCNTR_INT-1		; see where we are
	jb	mdeltay				; if less, y motion
	je	mdeltax				; if equal, x motion
	cmp	al,MOUSE_ESC			; start of motion sequence?
	jnz	buttons				; so maybe it's a button
	dec	[mcounter]			; motion sequence
rstkbd:
	cli					; clean up things
	in	al,IMR				; turn on keyboard
	and	al,KBON		
    IODelay
	out	IMR,al
    IODelay
	in	al,KBD_CTRL			; toggle the keyboard
	mov	ah,al
	or	al,80h
	out	KBD_CTRL,al
	xchg	ah,al
    IODelay
	out	KBD_CTRL,al
	pop	ds				; restore the saved registers
	pop	ax
	sti
	iret

mdeltax:
	dec	[mcounter]			; set the semaphore
	test	al,10000000b			; test the sign bit
	jz	xpos				; positive
	inc	al				; make two's complement
xpos:
	cbw					; make it a word
	mov	[deltax],ax			; save it
	jmp short rstkbd			; restore everything

mdeltay:
	mov	[mcounter],MCNTR_INT		; reset the semaphore
	test	al,10000000b			; sign stuff
	jz	ypos
	inc	al
ypos:
	cbw					; word stuff
	neg	ax			; our mouse has no sense of direction
	push	bx
	push	cx
	mov	cx,ax			; y coordinate goes here
	mov	bx,[deltax]		; x coordinate here
	mov	ax,MOUSE_MOTION		; motion sequence
	jmp short attm1			; go tell Windows

buttons:
	mov	ah,al
	and	ah,01111111b		; reduce number of comparisons
	cmp	ah,MOUSE_LEFT_BUTTON	; see which button
	je	button1d
	cmp	ah,MOUSE_RIGHT_BUTTON
	je	button2d
	cmp	ah,MOUSE_CENTER_BUTTON
	je	button3d
	cli				; none of the above, go to keyboard
	in	al,IMR
	and	al,KBON
IODelay
	out	IMR,al
	pop	ds
	pop	ax
	jmp	cs:[keybd_int]

button3d:
	test	al,10000000b
	mov	ax,BUTTON_THREE_DOWN
	jz	attm_event
	jmp short shift
button2d:
	test	al,10000000b
	mov	ax,BUTTON_TWO_DOWN
	jz	attm_event
	jmp short shift
button1d:
	test	al,10000000b		; see if button up
	mov	ax,BUTTON_ONE_DOWN
	jz	attm_event

shift:
	shl	ax,1			; shift left for button up
attm_event:
	push	bx
	push	cx
attm1:
	push	dx
	push	si
	push	di
	push	bp
	push	es
	push	ds
	mov	dx,InquireData.msNumButtons
        xor     si,si		; 0 out extramessageinfo for win3.1
        xor     di,di		; 0 out extramessageinfo for win3.1
	call	[event_proc]
	pop	ds
	pop	es
	pop	bp
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	jmp	 rstkbd

attmouse_int	ENDP
