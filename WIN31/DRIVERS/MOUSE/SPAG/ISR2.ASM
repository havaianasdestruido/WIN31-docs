;-----------------------------------------------------------------------------
;
; Mouse Driver Module:	ISR2.INC
;
;    isr2.inc:
;
;	Hardware dependent interrupt handlers for button and movement 
;	detection for all mouse types.  The current mouse types which
;	are supported are:
;
;		Inport or Chip Mouse
;		Bus Mouse
;		Serial Mouse
;		MSX Mouse
;		IBM PS/2 Mouse
;		HP Mouse
;		Ballpoint (currently being developed)
;		Amstrad Mouse
;
;	During initialization, the type of mouse is determined and the
;	interrupt handler for that mouse (located in this file) is copied
;	to a generic location in 'isr.inc' for the active mouse interrupt
;	handler.
;
;    Internal Functions:
;		ChipInt
;		BusInt
;		SerInt
;		IBMInt
;		AmstradInt
;		
;-----------------------------------------------------------------------------

;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include entry.inc
	include	mousevar.inc
	include	isr.inc
	include	local.inc

if	comdrv
	include	init.inc
else	; NOT comdrv
	include	entry.inc
endif	; NOT comdrv

code	segment	byte public 'CODE'

;
; P U B L I C S
;

	public	ChipInt, BusInt, SerInt, IBMInt, IBMHardwareReset

	public	Offset_BusIODelay1, Offset_BusIODelay2, Offset_BusIODelay3
	public	Offset_BusIODelay4, Offset_BusIODelay5, Offset_BusIODelay6
	public	Offset_BusIODelay7, Offset_BusIODelay8
	public	Offset_SerialIODelay1, Offset_SerialIODelay2
	public	Offset_IntSpaceEnd2, OffsetVectSaveRet

if	HP
	public	HPInt
	public	OffsetHPVectRet
endif	; HP

if	AMSTRAD
	public	AmstradInt
endif	; AMSTRAD

;******************************************************************
;   Hardware interrupt service: Chip or MSX mouse
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ChipInt		proc	far

;
; Acknowlege 8259 interrupt
;

	mov	al,eoi			; Get ACK byte
	mov	dx,[AckPort]		; Get 8259 port
	out	dx,al			; Acknowledge interrupt
;	out	AckPort1,al

;
; Setup to get data
;

	mov	di,[io_base]		; DI is addr pointer reg I/O port addr
	mov	si,di
	inc	si			; SI is data register I/O port address

;
; Set hold bit
;

	mov	al,ModeReg		; AL = mode register #
	mov	dx,di
	out	dx,al			; Select mode register
	mov	dx,si
	in	al,dx			; AL = mode register value
	or	al,Hold			; Set the hold bit in al
	out	dx,al			; Output new value to mode register
	cmp	[ChipVersion],11H	; Is chip version number 1.0 or 1.1?
	ja	@F			; No - skip
	push	ax			; Save value
	in	al,dx			; Delay for a while
	in	al,dx			; Delay for a while
	in	al,dx			; Delay for a while
	pop	ax			; Restore value
	out	dx,al			; Try again because of hardware bug

;
; Get delta x and delta y onto the stack
;

@@:
	mov	al,Data1Reg		; AL = data1 register #
	mov	dx,di
	out	dx,al			; Select data1 register
	mov	dx,si
	in	al,dx			; AL = data1 register value
	cbw
	push	ax			; Save delta x on the stack
	mov	al,Data2Reg		; AL = data2 register #
	mov	dx,di
	out	dx,al			; Select data2 register
	mov	dx,si
	in	al,dx			; AL = data2 register value
	cbw
	push	ax			; Save delta y on the stack

;
; Get mouse status register into AH
;

	xor	al,al
.ERRNZ	MouseStatusReg
;	mov	al,MouseStatusReg	; AL = mouse status register #
	mov	dx,di
	out	dx,al			; Select mouse status register
	mov	dx,si
	in	al,dx			; AL = mouse status register value
	mov	ah,al			; AH = mouse status register value

;
; Reset hold bit
;

	mov	al,ModeReg		; AL = mode register #
	mov	dx,di
	out	dx,al			; Select mode register
	mov	dx,si
	in	al,dx			; AL = mode register value
	and	al,not Hold		; Clear the hold bit in al
	out	dx,al			; Output new value to mode register

;
; Save button states
;

	cmp	[fmsx],false		; Check if quadrature or msx mouse
	je	@F			; Jump if quadrature mouse
	mov	al,ah			; Move msx secondary button values
	and	ax,2412h		; to bits 3 & 0 of AH from bits 4 & 1
	shr	al,1
	or	ah,al

@@:
ifdef	V820
	mov	al,ah			; Save copy of button status
	mov	[RawButtons],0		; Clear RawButtons
	test	al,00000001b		; Button 3 pressed?
	jz	@F			;  No - skip
	or	[RawButtons],10h	; Flag Button 3 pressed

@@:
	test	al,00000100b		; Button 1 pressed?
	jz	@F			;  No - skip
	or	[RawButtons],20h	; Flag Button 1 pressed

@@:
	cmp	[PrimaryMask],20h	; Are we in left-hand mode?
	je	ChipRightHand		;  No - skip
	and	ah,0D2h			; Clear button status
	test	al,00000001b		; Button 3 pressed?
	jz	@F			;  No - skip
	or	ah,00000100b		; Flag Primary button pressed

@@:
	test	al,00000100b		; Button 1 pressed?
	jz	@F			;  No - skip
	or	ah,00000001b		; Flag Secondary button pressed

@@:
	test	al,00001000b		; Button 3 status changed?
	jz	@F			;  No - skip
	or	ah,00100000b		; Flag Primary button status changed

@@:
	test	al,00100000b		; Button 1 status changed?
	jz	ChipRightHand		;  No - skip
	or	ah,00001000b		; Flag Secondary button status changed

ChipRightHand:
endif	; V820

	xor	al,al			; AL will be button_state value
	test	ah,00000100b		; Check button 1 status
	jz	@F			; Jump if button not depressed
	inc	ax			; Set primary button bit (bit 0)

@@:
	test	ah,00000001b		; Check button 3 status
	jz	@F			; Jump if button not depressed
	or	al,00000010b 		; Set secondary button bit (bit 1)

@@:
	mov	cl,not 00000011b 	; Clear bits 1 & 0 in button_state
	mov	si,offset mouse:button_state
	and	cl,mouse:[si]
	or	cl,al			; set button bits to current state
	mov	mouse:[si],cl

;
; Set up for button change code
;

	xor	dx,dx
	mov	[int_cond],dl		; No reason to interrupt user, yet
	mov	si,[x_cursor]

ifdef	Arabic
	cmp	[bconactive],FALSE	; A-DOS already active ??
	jz	irqC_no 		; No, so jump over
        cmp     [ArabicOn],FALSE
        jz      IrqC_no
	mov	si,[spriteX_L]		; Yes, init. SI with the logical X pos.
irqC_no:				;
endif	; Arabic

	mov	di,[y_cursor]
	mov	al,ah			; AL = mouse status register value
	test	al,00100000b		; Primary button changed?
	jz	chip_no_pb_change	; Jump if primary button unchanged
	test	al,00000100b		; Primary button depressed?
	jnz	chip_pb_down		; Jump if primary button just pressed

;
; Primary button just released
;

	inc	[p_button_rel]		; Set primary button released
	mov	[p_r_x],si		; Save cursor position
	mov	[p_r_y],di
	or	[int_cond],00000100b	; Primary button released bit
	jmp	short chip_no_pb_change

;
; Primary button just pressed
;

chip_pb_down:
	inc	[p_button_press]	; Set primary button pressed
	mov	[p_p_x],si		; Save cursor position
	mov	[p_p_y],di
	or	[int_cond],00000010b	; Primary button pressed bit

chip_no_pb_change:
	test	al,00001000b		; Secondary button changed?
	jz	chip_no_sb_change	; Jump if secondary button unchanged
	test	al,00000001b		; Secondary button depressed?
	jnz	chip_sb_down		; jump if secondary button pressed

;
; Secondary button just released
;

	inc	[s_button_rel]		; Set secondary button released
	mov	[s_r_x],si		; Save cursor position
	mov	[s_r_y],di
	or	[int_cond],00010000b	; Secondary button released bit
	jmp	short chip_no_sb_change

;
; Secondary button just pressed
;

chip_sb_down:
	inc	[s_button_press]	; Set secondary button pressed
	mov	[s_p_x],si		; Save cursor position
	mov	[s_p_y],di
	or	[int_cond],00001000b	; Secondary button pressed bit

;
; Finish up
;

chip_no_sb_change:
	pop	cx			; CX = delta y
	pop	bx			; BX = delta x
	cmp	[fmsx],dl		; Check if quadrature or msx mouse
					; (dl = false from previous xor dx,dx)
	je	@F			; Jump if quadrature mouse
	neg	bx			; 2's compliment of data for
	neg	cx			; MSX mouse

@@:
	clc				; Tell hardware independent section
					;   no error has occurred

;
;  At this point, the code falls into the hardware independent section of
;  the mouse interrupt handler (contained in isr.inc).  This section checks
;  the carry flag to see if valid data has been received and processes it
;  if it has come in or restores the environment and returns.  It expects 
;  BX to contain the movement of the mouse (in mickeys) in the horizontal 
;  direction and CX to contain the vertical movement.
;

ChipIntLen	equ	$ - Chipint	; Length of Chip Interrupt Handler

.ERRNZ	(MaxIntSize - ChipIntLen) LT 0

ChipInt		endp

;--------------------------------------------------
;
;   Hardware interrupt service: bus mouse
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

BusInt	proc	far

;-------------------------------------------
;
;  get delta x in bx, delta y in cx
;

	mov	di,[io_base]		; DI is data register I/O port address
	mov	si,di
	inc	si
	inc	si			; SI is addr pointer reg I/O port addr
	mov	dx,si
	mov	al,10000000b
	out	dx,al			; Ask for low x

Offset_BusIODelay1	equ	$ + 1	; Used for patching
	IODelay
	mov	dx,di
	in	al,dx			; Get low x
	
Offset_BusIODelay2	equ	$ + 1	; Used for patching
	IODelay
	and	al,00001111b
	mov	ch,al			; Save low x in CH
	mov	dx,si
	mov	al,10100000b
	out	dx,al			; Ask for high x
	
Offset_BusIODelay3	equ	$ + 1	; Used for patching
	IODelay
	mov	dx,di
	in	al,dx			; Get high x
	
Offset_BusIODelay4	equ	$ + 1	; Used for patching
	IODelay
	shl	ax,1			; Shift into high nibble
	shl	ax,1
	shl	ax,1
	shl	ax,1
	or	al,ch			; Move in low nibble
	cbw				; Convert to word
	push	ax			; Save delta x on stack
	mov	dx,si
	mov	al,11000000b
	out	dx,al			; Ask for low y
	
Offset_BusIODelay5	equ	$ + 1	; Used for patching
	IODelay
	mov	dx,di
	in	al,dx			; Get low y
	
Offset_BusIODelay6	equ	$ + 1	; Used for patching
	IODelay
	and	al,00001111b
	mov	ch,al			; Save low y in CH
	mov	dx,si
	mov	al,11100000b
	out	dx,al			; Ask for high y
	
Offset_BusIODelay7	equ	$ + 1	; Used for patching
	IODelay
	mov	dx,di
	in	al,dx			; Get high y
	
Offset_BusIODelay8	equ	$ + 1	; Used for patching
	IODelay
	shl	ax,1			; Shift into high nibble
	shl	ax,1
	shl	ax,1
	shl	ax,1
	mov	di,ax			; Save button info in DI
	or	al,ch			; Move in low nibble
	cbw				; Convert to word
	push	ax			; Save delta y on stack
	mov	dx,si
	xor	ax,ax			; Clear counters, turn on interrupts
	out	dx,al
	mov	[int_cond],al		; Zero reasons to interupt user
	mov	ax,di			; Get button info into ah
	not	ax

ifdef	V820
	mov	al,ah			; Save copy of button state
	mov	[RawButtons],0		; Clear RawButtons
	test	al,00001000b		; Primary button pressed?
	jz	@F			;  No - skip
	or	[RawButtons],20h	; Flag Primary button pressed

@@:
	test	al,00000010b		; Secondary button pressed?
	jz	@F			;  No - skip
	or	[RawButtons],10h	; Flag secondary button pressed

@@:
	cmp	[PrimaryMask],20h	; Switch Right/Left Buttons?
	je	BusRightHand		;  No - skip
	and	ah,0F5h			; Clear button state
	test	al,00001000b		; Button 3 state ON?
	jz	@F			;  No - skip
	or	ah,00000010b		; Set Primary button state ON

@@:
	test	al,00000010b		; Button 1 state ON?
	jz	BusRightHand		;  No - skip
	or	ah,00001000b		; Set Secondary button state ON

BusRightHand:
endif	; V820

	mov	si,[x_cursor]		; Get location of cursor

ifdef	Arabic
	cmp	[bconactive],FALSE	; A-DOS already active ??
	jz	irqB_no 		; No, so jump over
        cmp     [ArabicOn],FALSE
        jz      irqB_no
	mov	si,[spriteX_L]		; Yes, init. SI with the logical X pos.
irqB_no:				;
endif	; Arabic

	mov	di,[y_cursor]
	mov	dl,ah			; Get local copy of button state
	shr	dl,1			; Move primary button state to low bit
	shr	dl,1
	shr	dl,1
	mov	cl,1			; Mask off low bit
	and	dl,cl			; Bit 1 of DL has primary button state
	not	cl			; Invert
	mov	bx,offset mouse:button_state
	and	cl,mouse:[bx]		; Get all other bits
	or	dl,cl			; DX = new button states
	xchg	mouse:[bx],dl		; Move in current state get old state
	cmp	mouse:[bx],dl		; Has it changed?
	je	bus_no_pb_change	; Jif no change
	ja	bus_pb_down		; Jif primary button has been pressed

;
; Primary button just released
;

	inc	[p_button_rel]		; Set primary button released
	mov	[p_r_x],si		; Save cursor position
	mov	[p_r_y],di
	or	[int_cond],00000100b	; Primary button released bit
	jmp	short bus_no_pb_change

;
; Primary button just pressed
;

bus_pb_down:
	inc	[p_button_press]	; Set primary button pressed
	mov	[p_p_x],si		; Save cursor position
	mov	[p_p_y],di
	or	[int_cond],00000010b	; Primary button pressed bit

bus_no_pb_change:
	mov	cl,00000010b 		; Mask off second bit
	mov	al,ah			; Get second bit into ax
	and	al,cl
	not	cl			; Invert
	mov	bx,offset mouse:button_state
	and	cl,mouse:[bx]		; Get all other bits
	or	al,cl			; AX = new button states
	xchg	al,mouse:[bx]		; Move in current state get old state
	cmp	mouse:[bx],al		; Has it changed?
	je	bus_no_sb_change	; Jif no change
	ja	bus_sb_down		; Jif secondary button has been pressed

;
; Secondary button just released
;

	inc	[s_button_rel]		; Set secondary button released
	mov	[s_r_x],si		; Save cursor position
	mov	[s_r_y],di
	or	[int_cond],00010000b	; Secondary button released bit
	jmp	short bus_no_sb_change

;
; Secondary button just pressed
;

bus_sb_down:
	inc	[s_button_press]	; Set secondary button pressed
	mov	[s_p_x],si		; Save cursor position
	mov	[s_p_y],di
	or	[int_cond],00001000b	; Secondary button pressed bit

bus_no_sb_change:
	pop	cx			; CX = delta y
	pop	bx			; BX = delta x
					; Carry flag cleared by OR inst. above

;
;  At this point, the code falls into the hardware independent section of
;  the mouse interrupt handler (contained in isr.inc).  This section checks
;  the carry flag to see if valid data has been received and processes it
;  if it has come in or restores the environment and returns.  It expects 
;  BX to contain the movement of the mouse (in mickeys) in the horizontal 
;  direction and CX to contain the vertical movement.
;

BusIntLen	equ	$ - BusInt	; Length of Bus Interrupt Handler

.ERRNZ	(MaxIntSize - BusIntLen) LT 0

BusInt	endp


;-----------------------------------------------------------------------
;
;   Hardware interrupt service: serial mouse or BallPoint
;
; Serial packet defintion:
;
; Serial	D7   D6   D5   D4   D3   D2   D1   D0
;----------------------------------------------------
; Byte 1	--   1    sw1  sw3  y7   y6   x7   x6
; Byte 2	--   0    x5   x4   x3   x2   x1   x0
; Byte 3	--   0    y5   y4   y3   y2   y1   y0
; Byte 4	--   0    rsv  rsv sw2  sw4   y8   x8  for BallPoint only
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SerInt	proc	far

;
; Read the byte from the serial port 
;

	mov	dx,[io_base]		; DX = Transmit/Recieve register
	in	al,dx			; Read byte from port

Offset_SerialIODelay1	equ	$ + 1	; Used for patching
	IODelay
	mov	ah,al			; AH = data byte
	add	dl,5			; DX = Line Status register
	in	al,dx			; AL = serial port status byte

Offset_SerialIODelay2	equ	$ + 1	; Used for patching
	IODelay
	sub	dl,5			; DX = Transmit/Recieve register
	xchg	al,ah			; AH = status, AL = data
	test	ah,00000010b		; Is Buffer Overrun Error bit set
	jnz	SerInt_AbortPacket	;  Yes, go abort packet

;
; Store byte in PacketData array
;

	mov	bl,[PacketIndex]
	or 	bl,bl			; Is it the first byte in the packet?
	jz	SerInt_FirstByte	;  Yes, skip
	test	al,01000000b		; Is sync bit 0 ?
	jnz	SerInt_FirstByte	;  No, go process as new packet
	xor	bh,bh
	mov	MOUSE:[PacketData][bx],al	;  Yes, store in packet data
	inc	[PacketIndex]		; Point to next byte in packet
	inc	bx
	cmp	bl,[PacketSize]		; Has full packet been received?
	jae	SerInt_ProcessPacket	;  Yes, go process full packet
	
SerInt_Ack8259:
	mov	al,eoi			; Get Acknowledge byte
	mov	dx,[AckPort]		; Get 8259 port address
	out	dx,al			; Acknowledge 8259 interrupt
	stc
	jmp	SerInt_End

SerInt_FirstByte:
	mov	[PacketData],al		; Store first byte
	mov	[PacketIndex],1		; Set index to second byte
	test	al,01000000b		; Is sync bit 1 ?
	jnz	SerInt_Ack8259		;  Yes, good byte, exit

SerInt_AbortPacket:
	mov	[PacketData],0		; Start over with new packet
	mov	[PacketIndex],0		; Start over with new packet
	jmp	SerInt_Ack8259
	
;-----------------------------------------------------------------------
; Process accumulated serial packet:
;
;  Mouse        BallPoint
;
; [Byte_1]	[Byte_1]    = first  byte in packet, buttons
; [Byte_2]	[Byte_2]    = second byte in packet, x motion
; [Byte_3],al	[Byte_3]    = third  byte in packet, y motion
; -none-	[Byte_4],al = fourth byte in packet, ballpoint buttons
;
;-----------------------------------------------------------------------

SerInt_ProcessPacket:

	cmp	[fBallPoint],FALSE	; Are we a Ballpoint?

ifdef	V820
	jne	@F
	jmp	Ser_MouseButtons

@@:
	mov	al,[Byte_4]
else	; NOT V820
	je	SerInt_ThreeBytePacket	;  No - skip
endif	; NOT V820

	and	al,0Ch			; Mask all but button 2,4 info
	mov	bh,[Byte_1]		; BH = first byte
	and	bh,30h			; Mask button info
	or	bh,al			; BH = 0 0 b1 b3 b2 b4 0 0
	push	ax
	mov	si,offset mouse:fDragLock
	cmp	[DragKey],0		; Drag lock functional
	je	NoOne			;  No - skip
	test	bh,3Ch			; Any buttons pressed
	jz	WaitOne			;  No - skip
	cmp	byte ptr mouse:[si],0	; Waiting for both keys
	jne	State3			;  No - Should we change state?
	mov	al,[PrimaryMask]	; Strip off primary and
					; secondary buttons
	or	al,[SecondaryMask]
	not 	al
	and	al,3Ch
	mov	ah,bh			; Are the other two buttons down
	and	ah,al
	cmp	ah,al
	jne	OneDone			;  No - skip
	inc	byte ptr mouse:[si]	; Flag drag lock active (waiting)
	jmp	short OneDone

State3:
	cmp	byte ptr mouse:[si],2	; Waiting for any key?
	jne	OneDone			;  No - skip
	inc	byte ptr mouse:[si]	; Now waiting for keys to be released
	jmp	short OneDone

WaitOne:
	test	byte ptr mouse:[si],1
	jz	short OneDone
	inc	byte ptr mouse:[si]
	and	byte ptr mouse:[si],3

OneDone:
	cmp	byte ptr mouse:[si],0
	je	NoOne
	or	bh,[PrimaryMask]	; Primary button pressed bit
	mov	al,[SecondaryMask]	; Secondary button not pressed
	not	al
	and	bh,al

NoOne:
	pop	ax
	xor	ah,ah			; Build button state in ah
	mov	[RawButtons],bh		; Save for control panel query
	
	test	bh,[PrimaryMask]
	jz	SerInt_TestSecondary
	or	ah,20h			; Set primary button

SerInt_TestSecondary:
	test	bh,[SecondaryMask]	; Get state of right button
	jz	SerInt_CombineButtons
	or	ah,10h			; Set secondary button

SerInt_CombineButtons:
	mov	al,[Byte_1]		; BL = first packet byte
	and	al,0CFh			; Zero out button info
	or	al,ah			; Combine mapped button state
	mov	[Byte_1],al		; Place back into first packet byte

ifdef	V820
	jmp	short SerInt_ThreeBytePacket

Ser_MouseButtons:
	mov	al,[Byte_1]		; Get Buttons
	and	[Byte_1],0CFh
	and	al,30h
	mov	[RawButtons],al		; Save for control panel query
	test	al,[PrimaryMask]	; Primary set?
	jz	@F			;  No - skip
	or	[Byte_1],20h		; Flag Primary set

@@:
	test	al,[SecondaryMask]	; Secondary set?
	jz	SerInt_ThreeBytePacket	;  No - skip
	or	[Byte_1],10h		; Flag Secondary set
endif	; V820

SerInt_ThreeBytePacket:
	mov	si,[x_cursor]		; Get location of cursor

ifdef	Arabic
	cmp	[bconactive],FALSE	; A-DOS already active ??
	jz	irqS_no 		; No, so jump over
        cmp     [ArabicOn],FALSE
        jz      irqS_no
	mov	si,[spriteX_L]		; Yes, init. SI with the logical X pos.
irqS_no:				;
endif	; Arabic

	mov	di,[y_cursor]
	mov	[int_cond],0		; Zero interrupt conditions
	mov	al,[Byte_1]		; AL = latest button status
	mov	cl,5
	shr	al,cl			; Low bit has primary button state
	mov	cl,1			; Mask off low bit
	and	al,cl
	not	cl			; CL = 11111110
	mov	bx,offset mouse:button_state
	and	cl,mouse:[bx]		; Get all other bits
	or	al,cl			; AL = new button states
	xchg	mouse:[bx],al		; Move in current state get old state
	cmp	mouse:[bx],al		; Has it changed?
	je	SerInt_CheckSecondary	;  No, check secondary button
	ja	SerInt_PrimaryPress	;  Yes, primary button just pressed

;
; Primary button just released
;

	inc	[p_button_rel]		; Set primary button released
	mov	[p_r_x],si		; Save cursor position
	mov	[p_r_y],di
	or	[int_cond],00000100b	; Primary button released bit
	jmp	short SerInt_CheckSecondary

;
; Primary button just pressed
;

SerInt_PrimaryPress:
	inc	[p_button_press]	; Set primary button pressed
	mov	[p_p_x],si		; Save cursor position
	mov	[p_p_y],di
	or	[int_cond],00000010b	; Primary button pressed bit

SerInt_CheckSecondary:
	mov	al,[Byte_1]		; AL = latest button status
	shr	al,1			; Low bit has secondary button state
	shr	al,1
	shr	al,1
	mov	cl,2			; Mask off all but bit 1
	and	al,cl
	not	cl			; CL = 11111101
	mov	bx,offset mouse:button_state
	and	cl,mouse:[bx]		; Get all other bits
	or	al,cl			; AL = new button states
	xchg	mouse:[bx],al		; Move in current state get old state
	cmp	mouse:[bx],al		; Has it changed?
	je	SerInt_Motion		;  No, process mouse movement
	ja	SerInt_SecondaryPress	;  Yes, secondary button just pressed

;
; Secondary button just released
;

	inc	[s_button_rel]		; Set secondary button released
	mov	[s_r_x],si		; Save cursor position
	mov	[s_r_y],di
	or	[int_cond],00010000b	; Secondary button released bit
	jmp	short SerInt_Motion

;
; Secondary button just pressed
;

SerInt_SecondaryPress:
	inc	[s_button_press]	; Set secondary button pressed
	mov	[s_p_x],si		; Save cursor position
	mov	[s_p_y],di
	or	[int_cond],00001000b	; Secondary button pressed bit

;-----------------------------------------------------------------------
; on exit we want BX = delta X
;		  CX = delta Y
;-----------------------------------------------------------------------

SerInt_Motion:
	xor	al,al
	mov	dl,[Byte_1]
	rcr	dl,1
	rcr	al,1			; AL = x6  0  0  0  0  0  0  0
	rcr	dl,1
	rcr	al,1			; AL = x7 x6  0  0  0  0  0  0
	or	al,[Byte_2]		; AL = x7 x6 x5 x4 x3 x2 x1 x0
	cbw
	mov	bx,ax			; BX = Delta X
	xor	al,al
	rcr	dl,1
	rcr	al,1			; AL = y6  0  0  0  0  0  0  0
	rcr	dl,1
	rcr	al,1			; AL = y7 y6  0  0  0  0  0  0
	or	al,[Byte_3]		; AL = y7 y6 y5 y4 y3 y2 y1 y0
	cbw
	mov	cx,ax			; CX = Delta Y
	cmp	[fBallPoint],FALSE	; Are we on a Ballpoint?
	je	SerInt_ValidData	;  No, skip
	
	mov	bh,[Byte_4]		; BH = BallPoint extra byte
	mov	ch,bh			; CH = BallPoint extra byte
	and	bh,000000001b		; Mask off all but X sign bit
	neg	bh			; BH either 0 or -1
	
	shr	ch,1			; Move Y sign bit to bit 0
	and	ch,000000001b		; Mask off all but Y sign bit
	neg	ch			; CH either 0 or -1

SerInt_ValidData:
	mov	[PacketIndex],0		; Now we are looking for new packet...
	clc				; Clear carry to indicate valid data

SerInt_End	label	near

;
;  At this point, the code falls into the hardware independent section of
;  the mouse interrupt handler (contained in isr.inc).  This section checks
;  the carry flag to see if valid data has been received and processes it
;  if it has come in or restores the environment and returns.  It expects 
;  BX to contain the movement of the mouse (in mickeys) in the horizontal 
;  direction and CX to contain the vertical movement.
;

SerIntLen	equ	$ - SerInt	; Length of Serial Interrupt Handler

.ERRNZ	(MaxIntSize - SerIntLen) LT 0

SerInt	endp

;-----------------------------------------------------------------------
;
;  Hardware interrupt service: IBM PS/2 mouse and PS/2 BallPoint
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

IBMInt		proc	far

	cmp	byte ptr [bp+18],0	; Is it shell of IBM interrupt handler?
	jne	@F			; No - skip
	jmp	IBMIrq9A		; Yes - skip

@@:

if2	; Pass 2 of the assembler
.errnz		($ - IBMInt1)		; Drop into IBMInt1
endif	; Pass 2 of the assembler

;-----------------------------------------------------------------------
;
;  Hardware interrupt service: IBM PS/2 mouse and PS/2 BallPoint
;
;  PS/2 Ballpoint packet definition:
;
;	       	 D7   D6   D5   D4   D3   D2   D1   D0
;	----------------------------------------------------
;	Byte 1	 1    x7   y8   x8   sw4  sw2  sw3  sw1
;	Byte 2	 0    x6   x5   x4   x3   x2   x1   x0
;	Byte 3	 y7   y6   y5   y4   y3   y2   y1   y0
;
;  PS/2 Mouse packet definition:
;
;	       	 D7   D6   D5   D4   D3   D2   D1   D0
;	----------------------------------------------------
;	Byte 1	 yo   xo   y8   x8   rsv  rsv  sw3  sw1
;	Byte 2	 x7   x6   x5   x4   x3   x2   x1   x0
;	Byte 3	 y7   y6   y5   y4   y3   y2   y1   y0
;
; 	xo,yo = overflow
;	rsv   = reserved
;
;-----------------------------------------------------------------------
;
; on entry the stack looks like this:
;
;	TOP
;	 0  irq 11 return address offset
;	 2  irq 11 return address segment
;	 4  delta z
;	 6  delta y	(byte 3)  \
;	 8  delta x	(byte 2)   >---- high byte is 0 
;	 A  status word (byte 1)  /
;
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

IBMIntProc	proc	far

IBMInt1:
	dec	[fInMouseCode]		; Indicate we're executing
	dec	[fMouseBusy]		; Indicate we're executing
	mov	bp,sp			; BP <- Initial sp value - 2
	mov	ax,[bp].IBM_status_word	; AX <- status (AH = 0)
	mov	bx,[bp].IBM_delta_x	; BX <- x data (BH = 0)
	mov	cx,[bp].IBM_delta_y	; CX <- y data (CH = 0)

;-----------------------------------------------------------------------
; Here we take the BallPoint data packet and munge it around until it is
; in the same format as the Mouse data packet.  This means moving the x7
; data bit, and masking the 4 buttons of the BallPoint into the two 
; primary/secondary buttons of the Mouse.
;-----------------------------------------------------------------------

	cmp	[fBallPoint],FALSE	; Are we on a Ballpoint?

ifdef	V820
	jne	@F
	jmp	IBMInt_MouseButtons

@@:
else	; NOT V820

	jne	@F
	jmp	IBMInt_ProcessPacket	;  No, skip

@@:
endif	; NOT V820

	or	al,al 			; Is first byte sync bit 1?
	jns	IBMInt_OutOfSync	;  No - skip to abort packet
	or	bl,bl			; Is second byte sync bit 0?
	jns	IBMInt_SaveRawButtons	;  Yes - skip to process packet

;-----------------------------------------------------------------------
; The BallPoint packet recieved was not correct.  Force the mouse to
; start sending a new packet by disabling and then enabling.  The BIOS
; and the mouse should now be in sync.
;-----------------------------------------------------------------------

IBMInt_OutOfSync:
	mov	ax,0C200h		; Pointing Device, Enable/Disable
	xor	bh,bh			; BH = 0, Disable
	inc	[fInMouseCode]		; Indicate we're leaving
	int	15h
	dec	[fInMouseCode]		; Indicate we're executing
	
	mov	ax,0C200h		; Pointing Device, Enable/Disable
	mov	[fIBMdatavalid],al      ; Indicate data is not valid
	mov	bh,1			; BH = 1, Enable
	inc	[fInMouseCode]		; Indicate we're leaving
	int	15h
	dec	[fInMouseCode]		; Indicate we're executing
	
	jmp	IBMInt_Exit

;-----------------------------------------------------------------------
; Save state of all four buttons in [RawButtons]
;-----------------------------------------------------------------------

IBMInt_SaveRawButtons:
	mov	ah,al
	mov	si,offset mouse:fDragLock
	cmp	[DragKey],0		; Drag lock functional
	je	OneNo			;  No - skip
	test	ah,0Fh			; Any buttons pressed
	jz	OneWait			;  No - skip
	cmp	byte ptr mouse:[si],0	; Waiting for both keys
	jne	State03			;  No - Should we change state?
	mov	dl,[PrimaryMask]	; Strip off primary and
					; secondary buttons
	or	dl,[SecondaryMask]
	not 	dl
	and	dl,3Ch
	shr	dl,1
	shr	dl,1			; Mask now in bits 0 thru 3
	call	ReverseLowNibble	; Reverse bits in mask
	mov	dh,ah			; Are the other two buttons down
	and	dh,dl
	cmp	dh,dl
	jne	DoneOne			;  No - skip
	inc	byte ptr mouse:[si]	; Flag drag lock active (waiting)
	jmp	short DoneOne

State03:
	cmp	byte ptr mouse:[si],2	; Waiting for any key?
	jne	DoneOne			;  No - skip
	inc	byte ptr mouse:[si]	; Now waiting for keys to be released
	jmp	short DoneOne

OneWait:
	test	byte ptr mouse:[si],1
	jz	short DoneOne
	inc	byte ptr mouse:[si]
	and	byte ptr mouse:[si],3

DoneOne:
	cmp	byte ptr mouse:[si],0
	je	OneNo
	mov	dl,[PrimaryMask]
	shr	dl,1
	shr	dl,1			; Mask now in bits 0 thru 3
	call	ReverseLowNibble	; Reverse bits in mask
	or	ah,dl			; Primary button pressed bit
	mov	dl,[SecondaryMask]
	not	dl
	shr	dl,1
	shr	dl,1			; Mask now in bits 0 thru 3
	call	ReverseLowNibble	; Reverse bits in mask
	or	dl,0F0h			; High nibble must be 1's
	and	ah,dl			; Secondary button not pressed

OneNo:
	mov	al,ah
	mov	dl,al			; DL =  X  X  X  X B4 B2 B3 B1
	call	ReverseLowNibble	; DL =  0  0  0  0 B1 B3 B2 B4
	shl	dl,1
	shl	dl,1			; DL = 0  0 B1 B3 B2 B4  0  0
	mov	[RawButtons],dl

;-----------------------------------------------------------------------
; Move x7 data bit back into x data (byte 2)
;-----------------------------------------------------------------------

	test	al,01000000b		; Is x7 data (bit 6) set?
	jz	IBMInt_ShufflePrimary	;  no, leave 0 in byte 2
	or	bx,10000000b		;  yes, set it in x data (byte 2)

;-----------------------------------------------------------------------
; Mask the four BallPoint buttons into the two Mouse primary/secondary buttons.
;-----------------------------------------------------------------------

IBMInt_ShufflePrimary:
	xor	ah,ah			; Accumlate sw1,sw3 in AH
	mov	dl,[PrimaryMask]
	shr	dl,1
	shr	dl,1			; Mask now in bits 0 thru 3
	call	ReverseLowNibble	; Reverse bits in mask
	test	al,dl
	jz	IBMInt_ShuffleSecondary
	or	ah,1			; Set primary button (sw1)

IBMInt_ShuffleSecondary:
	mov	dl,[SecondaryMask]
	shr	dl,1
	shr	dl,1			; Mask now in bits 0 thru 3
	call	ReverseLowNibble	; Reverse bits in mask
	test	al,dl
	jz	IBMInt_ReplaceButtons
	or	ah,2			; Set secondary button (sw3)

IBMInt_ReplaceButtons:
	and	al,00110000b		; Clear overflow and button bits
	or	al,ah			; Set masked primary/secondary bits

ifdef	V820
	jmp	short IBMInt_ProcessPacket

IBMInt_MouseButtons:
	mov	dl,al			; DL =  X  X  X  X  X  X B3 B1
	call	ReverseLowNibble	; DL =  0  0  0  0 B1 B3  X  X
	shl	dl,1
	shl	dl,1			; DL = 0  0 B1 B3  X  X  0  0
	and	dl,30h			; DL = 0  0 B1 B3  0  0  0  0
	mov	[RawButtons],dl		; Save raw button state
	cmp	[PrimaryMask],20h	; Right-hand mouse?
	je	IBMInt_ProcessPacket	;  Yes - skip
	mov	ch,al
	and	al,0FCh			; Clear buttons state
	test	ch,00000001b		; Button 1 set?
	jz	@F			;  No - skip
	or 	al,00000010b		; Flag Primary button set

@@:
	test	ch,00000010b		; Button 3 set?
	jz	IBMInt_processPacket	;  No - skip
	or	al,00000001b		; Flag Secondary button set
endif	; V820
	
IBMInt_ProcessPacket:	
	mov	[IBMDataStatus],ax	; Save status byte
	xor	ch,ch			; Extend y sign into ch
					; Check if delta y is 0
	jcxz	@F			; Branch if delta y is 0
	neg	cl			; y data is inverted from MS standard
	xor	al,20h			; Invert y data sign
	test	al,20h			; Check y sign bit
	jz	@F			; Branch if y is positive
	dec	ch			; CH <- ffh

@@:
	mov	[IBMDataY],cx		; Save delta y
	xor	bh,bh			; Extend x sign bit
	test	al,10h			; Check x sign bit
	jz	@F			; Branch if x is positive
	dec	bh			; bh <- ffh

@@:
	mov	[IBMDataX],bx		; Save delta x
	mov	[int_cond],0		; Zero reasons to interupt user
	mov	dl,al			; Get local copy of status byte
	mov	si,[x_cursor]		; Get location of cursor

ifdef	Arabic
	cmp	[bconactive],FALSE	; A-DOS already active ??
	jz	irqI_no 		; No, so jump over
        cmp     [ArabicOn],FALSE
        jz      irqI_no
	mov	si,[spriteX_L]		; Yes, init. SI with the logical X pos.
irqI_no:				;
endif	; Arabic

	mov	di,[y_cursor]
	mov	cl,1			; Mask off low bit
	and	dl,cl			; Bit 0 of dx has button state
	not	cl			; Invert
	mov	bx,offset mouse:button_state
	and	cl,mouse:[bx]		; Get all other bits
	or	dl,cl			; DL = new button states
	xchg	mouse:[bx],dl		; Move in current state get old state
	cmp	mouse:[bx],dl		; Has it changed?
	je	IBMInt_CheckSecondary	;  No, check secondary button
	ja	IBMInt_PrimaryPress	;  Yes, primary button just pressed

;-----------------------------------------------------------------------
; Primary button just released
;-----------------------------------------------------------------------

	inc	[p_button_rel]		; Set primary button released
	mov	[p_r_x],si		; Save cursor position
	mov	[p_r_y],di
	or	[int_cond],00000100b	; Primary button released bit
	jmp	short IBMInt_CheckSecondary

;-----------------------------------------------------------------------
; Primary button just pressed
;-----------------------------------------------------------------------

IBMInt_PrimaryPress:
	inc	[p_button_press]	; Set primary button pressed
	mov	[p_p_x],si		; Save cursor position
	mov	[p_p_y],di
	or	[int_cond],00000010b	; Primary button pressed bit

IBMInt_CheckSecondary:
	mov	cl,10b			; Mask off secondary button state bit
	and	al,cl			; Bit 1 of ax has button state	
	not	cl			; Invert
	mov	bx,offset mouse:button_state
	and	cl,mouse:[bx]		; Get all other bits
	or	al,cl			; AL = new button states
	xchg	al,mouse:[bx]		; Move in current state get old state
	cmp	mouse:[bx],al		; Has it changed?
	je	IBMInt_ExitValidData	;  No, done
	ja	IBMInt_SecondaryPress	;  Yes, secondary button just pressed

;-----------------------------------------------------------------------
; Secondary button just released
;-----------------------------------------------------------------------

	inc	[s_button_rel]		; Set secondary button released
	mov	[s_r_x],si		; Save cursor position
	mov	[s_r_y],di
	or	[int_cond],00010000b	; Secondary button released bit
	jmp	short IBMInt_ExitValidData

;-----------------------------------------------------------------------
; Secondary button just pressed
;-----------------------------------------------------------------------

IBMInt_SecondaryPress:
	inc	[s_button_press]	; Set secondary button pressed
	mov	[s_p_x],si		; Save cursor position
	mov	[s_p_y],di
	or	[int_cond],00001000b	; Secondary button pressed bit

IBMInt_ExitValidData:
	mov	[fIBMDataValid],TRUE	; Yes, we got good data

IBMInt_Exit:
	inc	[fInMouseCode]		; Indicate we're leaving
	inc	[fMouseBusy]		; Indicate we're leaving
	ret

IBMIntProc	endp

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

IBMHardwareReset	proc	near

	dec	[fInMouseCode]		; Indicate we're executing
	dec	[fMouseBusy]		; Indicate we're executing
	mov	ch,20			; Going to retry 21 times

IBMHR_Initialize:
	mov	ax,0c205h		; Mouse int 15 functions
					; AL = Init sub-function
	mov	bh,3			; 3 byte packets
	call	IssueMouseCommand
	jc	IBMHR_Initialize	; Try again

IBMHR_ResetDevice:
	mov	ax,0c201h		; Mouse int 15 functions
					; AL = Reset sub-function
	call	IssueMouseCommand
	jc	IBMHR_ResetDevice

IBMHR_SetResolution:
	mov	ax,0c203h		; Mouse int 15 functions
					; AL = Set resolution sub-function
	mov	bh,al			; 3 = 8 counts per MM (~ 200 ppi)
	call	IssueMouseCommand
	jc	IBMHR_SetResolution

IBMHR_SetIntHandler:
	mov	ax,0c207h		; Mouse int 15 functions
					; Install hardware interrupt handler
	mov	bx,ds			; ES <- DS
	mov	es,bx			; ES:BX <- Hardware int handler address
	assume	es:mouse

Offset_IntSpaceEnd2	equ	$ + 1	; Used for patching

	mov	bx,offset MOUSE:HWIntStub + 2
	call	IssueMouseCommand
	jc	IBMHR_SetIntHandler

IBMHR_SetScaling:
	assume	es:mouse
	mov	ax,0c206h		; Mouse int 15 functions
					; AL = Extended command
	mov	bh,1			; Set scaling to 1:1
	call	IssueMouseCommand
	jc	IBMHR_SetScaling

;-----------------------------------------------------------------------
; 	We have a pointing device present, now check to see if it is a
; mouse or a BallPoint device.  To check for BallPoint, we send a
; command via int 15h to set the interrupt rate to 10Hz.  We then check
; the device ID (via int 15h).  If a BallPoint is attached, it will
; now respond with a device type of 2.  A mouse responds with a device
; type of 0.
;
;	After power-up or reset, the BallPoint acts identical to a
; PS/2 mouse (device ID = 0, PS/2 packet).  It is only after recieving
; a 10Hz interrupt rate command that the BallPoint acts like a BallPoint
; (device ID = 2, modified packet).
;
;	The BallPoint acts this way to fool the PS/2 BIOS into thinking
; that a mouse is attached.  The model 30 will not recognize a device ID
; of 2, and thus will not set the 'pointing device attached' bit in the
; equipment flag (int 11h).
;-----------------------------------------------------------------------

IBMHR_EnableBallpoint:
	mov	ax,0c202h		; Pointing Device, Set Sample Rate
	xor	bx,bx			; BH = 0, 10 Hz sample rate
					; BL = 0 in case 'PhoenixBIOS' is active
	mov	[fBallPoint],bh		; Assume its not BallPoint device
					; (set fBallPoint = FALSE)
	call	IssueMouseCommand
	jc	IBMHR_EnableBallpoint

IBMHR_GetDeviceID:
	mov	ax,0c204h		; Pointing Device, Read Device ID
	call	IssueMouseCommand
	jc	IBMHR_GetDeviceID
	cmp	[PhoenixBIOS],FALSE	; Handling Phoenix BIOS returning
					;  device ID in BL (not BH)?
	je	@F			; No - skip
	xchg	bh,bl			; Move device ID into BH

@@:
	cmp	bh,2			; Is Device ID a Ballpoint?
	jne	@F			;  No - skip
	mov	[fBallPoint],bh		;  Yes, set DeviceType flag = TRUE

@@:
IBMHR_SetSampleRate:
	mov	ax,0c202h		; Mouse int 15 functions
					; AL = Set sample rate
	mov	bh,3			; 60 reports/sec
	call	IssueMouseCommand
	jc	IBMHR_SetSampleRate

IBMHR_EnableMouse:
ifdef	V820
	cmp	[fMseDisable],FALSE	; Is the mouse supposed to be disabled?
	jne	IBMHR_End		;  Yes - don't enable (wait for Func 32
					;   call to enable it)
endif	; V820

	mov	ax,0c200h		; Mouse int 15 functions
					; BH = Enable/disable
	mov	bh,1			; Enable
	call	IssueMouseCommand
	jc	IBMHR_EnableMouse	; Jif retry requested
	jmp	short IBMHR_End		; Done


IssueMouseCommand	proc	near

	inc	[fInMouseCode]		; Indicate we're leaving
	int	15h
	dec	[fInMouseCode]		; Indicate we're executing
	jnc	imc_leave		; Branch if successful
	cmp	ah,4			; Check for transmission error
	jne	imc_failure		; Branch if not transmission error
	dec	ch			; Decrement retry counter
	jz	imc_failure		; Branch if out of retries
	stc

imc_leave:
	ret

imc_failure:
	pop	ax			; Clean up return address

if2
.errnz	($ - IBMHR_Failure)		; Because we drop into it
endif

IssueMouseCommand	endp

IBMHR_Failure:
	assume	es:nothing
	stc				; Indicate failure with carry set to 1

IBMHR_End:
	inc	[fInMouseCode]		; Indicate we're leaving
	inc	[fMouseBusy]		; Indicate we're leaving
	ret


IBMHardwareReset	endp


;-----------------------------------------------------------------------
; ReverseLowNibble -- Reverses the low 4 bits 
;
; Entry:   DL = X X X X 4 3 2 1
;
; Exit:    DL = 0 0 0 0 1 2 3 4
;
; Uses:	DH
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ReverseLowNibble	PROC	NEAR

	xor	dh,dh
	rcr	dl,1
	rcl	dh,1			; DH = 00000001
	rcr	dl,1
	rcl	dh,1			; DH = 00000012
	rcr	dl,1
	rcl	dh,1			; DH = 00000123
	rcr	dl,1
	rcl	dh,1			; DH = 00001234
	mov	dl,dh
	ret

ReverseLowNibble	ENDP


	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

IBMIrq9		proc	far

IBMIrq9A:

	mov	byte ptr [bp-2],2	; Flag control must be returned

OffsetVectSaveRet	equ	$ + 1	; Used for patching

	mov	ax,offset MOUSE:VectSaveRet
	mov	[bp - 4],ax

IBMIrq9ADone:
	retf				; Return and chain down

VectSaveRet:				;   and return here!
	cmp	[fIBMDataValid],false
	je	IBMIrq9ADone		; Jif we got bad data
	mov	bx,[IBMDataX]		; BX = horizontal mouse movement
	mov	cx,[IBMDataY]		; CX = vertical mouse movement
	mov	[fIBMDataValid],false	; Clear for next interrupt

;-----------------------------------------------------------------------
; Fall through to ValidData
;-----------------------------------------------------------------------

	clc

;
;  At this point, the code falls into the hardware independent section of
;  the mouse interrupt handler (contained in isr.inc).  This section checks
;  the carry flag to see if valid data has been received and processes it
;  if it has come in or restores the environment and returns.  It expects 
;  BX to contain the movement of the mouse (in mickeys) in the horizontal 
;  direction and CX to contain the vertical movement.
;

IBMIntLen	equ	$ - IBMInt	; Length of IBM Interrupt Handler

.ERRNZ	(MaxIntSize - IBMIntLen) LT 0

ife	HP
.ERRNZ	(MaxIntSize - IBMIntLen)	; Currently largest routine Next to HP
endif	; NOT HP

IBMIrq9		endp

IBMInt		endp

if	HP
;--------------------------------------------------
;
;  HP ExBIOS software interrupt service: HP mouse
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

HPInt:
	dec	[fInMouseCode]		; Indicate we're executing
	dec	[fMouseBusy]		; Indicate we're executing
	or	ah,ah			; F_ISR request?
	je	handle_isr
	cmp	ax,0200h		; F_SYSTEM, SF_INIT
	je	@F
	cmp	ax,0202h		; F_SYSTEM, SF_START
	je	@F
	cmp	ax,0400h		; F_IO_CONTROL, SF_MOUSE_COM
	je	@F
	cmp	ax,0402h		; F_IO_CONTROL, SF_MOUSE_OVERRIDE
	jne	not_supported

@@:
	xor	ah,ah			; RS_SUCCESSFUL

HPIntDone:
	inc	[fInMouseCode]		; Indicate we're leaving
	inc	[fMouseBusy]		; Indicate we're leaving
	iret

not_supported:
 	assume	ds:MOUSE
	mov	ah,2			; RS_UNSUPPORTED
	jmp	short HPIntDone

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;  handle_isr:  service HP  F_ISR request  
;
;  on entry:
;
;  ES:0 is start of PGID driver header and physical descibe record (pg. 99)
;  DH   is data type, button or one of several motion types (pg. 102)
;  DL   is vector number of HP-HIL device driver  (who cares ?)
;  BX   is raw X data (if motion), or button data
;  CX   is raw Y data (if motion)
;  AH   is F_ISR function code (0)
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

handle_isr:
	push	ax			; Save Environment
	push	es
	push	bx
	push	cx
	push	dx
	push	di
	push	si
	push	bp
	cld
	mov	[int_cond],0		; Assume no reason to interrupt user
	mov	[HP_data_valid],true	; Assume good data
	cmp	dh,T_KC_BUTTON		; Button data?
	jne	@F			;  No, process movement
	jmp	handle_button_data	;  Yes, process buttons

@@:
	cmp	dh,42h			; 8 bit abs data
	je	@F
	cmp	dh,43h			; 16 bit abs data
	je	@F
	add	[HP_delta_x],bx		; Save relative data
	add	[HP_delta_y],cx		;   for processing later
	jmp	HP_sys_ret

@@:					; Scale absolute device to screen size
	push	cx			; Save raw abs y
	mov	ax,bx			; Raw abs x
	mov	cx,[virtual_x_max]
;	mov	cx,[max_horizontal]	; Number of x pixels, depends on mode
	mov	si,D_SIZE_X		; Offset of maximun possible raw x
	mov	bx,es:[si]		; of device
	mov	dx,bx			; Figure 6% of max possible size
	shr	dx,1			; .50			
	shr	dx,1			; .25
	shr	dx,1			; .125
	shr	dx,1			; .0625
	sub	bx,dx			; Make tablet seem smaller...
	imul	cx
	idiv	bx			; (raw / max raw) * screen size
	shr	bx,1
	cmp	dx,bx
	jb	@F
	inc	ax

@@:
	pop	cx			; Retrieve raw abs y
	push	ax			; Save cooked abs x
	mov	ax,cx
	mov	cx,[virtual_y_max]
;	mov	cx,[max_vertical]	; Number of y pixels, depends on mode
	mov	si,D_SIZE_Y		; Offset of maximun possible raw y
	mov	bx,es:[si]		; of device
	mov	dx,bx			; Make tablet seem smaller
	shr	dx,1
	shr	dx,1
	shr	dx,1
	shr	dx,1
	sub	bx,dx			; It does seem smaller, doesn't it?
	imul	cx
	idiv	bx			; (raw / max raw) * screen size
	shr	bx,1
	cmp	dx,bx
	jb	@F
	inc	ax

@@:
	mov	cx,ax			; CX = cooked abs y
	pop	bx			; BX = cooked abs x
	mov	ax,bx			; Adjust for mickeys / pixel ratio
	mov	bx,8
	imul	[XMickeyTo8PixelRatio]	; Mickeys / 8 pixels
	idiv	bx
	xchg	ax,bx
	mov	ax,cx
	mov	cx,8
	imul	[YMickeyTo8PixelRatio]
	idiv	cx
	xchg	ax,cx
	mov	dx,[old_abs_x]		; Get old abs x
					; (cooked & adjusted (burnt!))
	sub	dx,bx			; Old - new
	neg	dx			; New - old = relative
	mov	[old_abs_x],bx		; Save new abs x (burnt) in old
					; for next time
	add	[HP_delta_x],dx		; Save new relative x for
					; processing later
	mov	dx,[old_abs_y]
	sub	dx,cx
	neg	dx
	mov	[old_abs_y],cx
	add	[HP_delta_y],dx		; Save new relative y for
					; processing later
	jmp	HP_sys_ret

handle_button_data:
	mov	si,D_PROMPTS		; Offset of number of buttons
	mov	al,es:[si]		; in physical describe record
	cmp	al,3			; 3 buttons?
	jne	but_order_021		; No, use ms standard button order
	mov	[number_buttons],al	; Yes, save to report to application
					; Need to get order of buttons
	mov	si,46h			; Offset of button order in
	mov	ax,[HP_global_seg]	; HP global data area
	mov	ds,ax
	assume	ds:nothing
	mov	al,ds:[si]
	mov	si,cs
	mov	ds,si
	assume	ds:MOUSE
	and	al,10000000b		; Bit 7 is order, 0=012, 1=021
	jnz	but_order_021
	jmp	short but_order_012

left_but_press:
	inc	[p_button_press]	; Set primary button pressed
	mov	[p_p_x],si		; Save cursor position
	mov	[p_p_y],di
	or	[button_state],00000001b
	or	[int_cond],00000010b	; Primary button pressed bit
	jmp	HP_sys_ret

left_but_rel:
	inc	[p_button_rel]		; Set primary button released
	mov	[p_r_x],si		; Save cursor position
	mov	[p_r_y],di
	and	[button_state],11111110b
	or	[int_cond],00000100b	; Primary button released bit
	jmp	HP_sys_ret

but_order_021:
	mov	si,[x_cursor]		; Last screen cursor location	
	mov	di,[y_cursor]	
	or	bl,bl			; Bit 7 is 0 if button down, else 1 
	jz	left_but_press		; ...rest is button number...
	cmp	bl,80h			; 0 = left
	je	left_but_rel		; 1 = right
	cmp	bl,01h			; 2 = middle
	je	right_but_press
	cmp	bl,81h
	je	right_but_rel
	cmp	bl,02h
	je	mid_but_press
	cmp	bl,82h
	je	mid_but_rel
	mov	[HP_data_valid],false
	jmp	HP_sys_ret

but_order_012:
	mov	si,[x_cursor]		; Last screen cursor location	
	mov	di,[y_cursor]	
	or	bl,bl			; Bit 7 is 0 if button down, else 1 
	jz	left_but_press		; ...rest is button number...
	cmp	bl,80h			; 0 = left
	je	left_but_rel		; 1 = middle
	cmp	bl,01h			; 2 = right
	je	mid_but_press
	cmp	bl,81h
	je	mid_but_rel
	cmp	bl,02h
	je	right_but_press
	cmp	bl,82h
	je	right_but_rel
	mov	[HP_data_valid],false
	jmp	short HP_sys_ret

right_but_press:
	inc	[s_button_press]	; Set secondary button pressed
	mov	[s_p_x],si		; Save cursor position
	mov	[s_p_y],di
	or	[button_state],00000010b
	or	[int_cond],00001000b	; Secondary button pressed bit
	jmp	short HP_sys_ret

right_but_rel:
	inc	[s_button_rel]		; Set secondary button released
	mov	[s_r_x],si		; Save cursor position
	mov	[s_r_y],di
	and	[button_state],11111101b
	or	[int_cond],00010000b	; Secondary button released bit
	jmp	short HP_sys_ret

mid_but_press:
	inc	[m_button_press]	; Set middle button pressed
	mov	[m_p_x],si		; Save cursor position
	mov	[m_p_y],di
	or	[button_state],00000100b
	or	[int_cond],00100000b	; Middle button pressed bit
	jmp	short HP_sys_ret

mid_but_rel:
	inc	[m_button_rel]		; Set middle button released
	mov	[m_r_x],si		; Save cursor position
	mov	[m_r_y],di
	and	[button_state],11111011b
	or	[int_cond],01000000b	; Middle button released bit

HP_sys_ret:
	pop	bp			; Restore environment
	pop	si
	pop	di
	pop	dx
	pop	cx
	pop	bx
	pop	es
	assume	es:nothing
	pop	ax
	xor	ah,ah			; RS_SUCCESSFUL
	inc	[fInMouseCode]		; Indicate we're leaving

HP_hardware_service_exit:
	inc	[fMouseBusy]		; Indicate we're leaving
	iret

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

HP_hardware_service:			; Allows re-entrancy for cpanel

HP_HDW_SVC_OFFSET equ	HP_hardware_service - HPInt

	mov	byte ptr [bp-2],2	; Flag control must be returned

OffsetHPVectRet	equ	$ + 1		; Used for patching

	mov	ax,offset MOUSE:HPVectRet
	mov	[bp-4],ax
	retf				; Return and chain down

HPVectRet:				;   and return here!
	cmp	[HP_data_valid],false
	je	HP_hardware_service_exit
	xor	bx,bx
	mov	cx,bx
	cli
.errnz	false
	mov	[HP_data_valid],cl	; Reset flag
	xchg	bx,[HP_delta_x]		; Get saved movement data
	xchg	cx,[HP_delta_y]		; (button data in variables)
	sti
					; Indicate valid data
					; Carry flag cleared by xor bx,bx
					; Fall through to processing...

HPIntEnd	label	near

;
;  At this point, the code falls into the hardware independent section of
;  the mouse interrupt handler (contained in isr.inc).  This section checks
;  the carry flag to see if valid data has been received and processes it
;  if it has come in or restores the environment and returns.  It expects 
;  BX to contain the movement of the mouse (in mickeys) in the horizontal 
;  direction and CX to contain the vertical movement.
;

HPIntLen	equ	$ - HPInt	; Length of HP Interrupt Handler

.ERRNZ	(MaxIntSize - HPIntLen) LT 0
.ERRNZ	(MaxIntSize - IBMIntLen)	; Currently largest routine

endif	; HP


if	AMSTRAD

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

AmstradInt	proc	far

	jmp	AmstradMotion


; Any mouse button code is intercepted and passed to the button handler
; as per normal. The button codes are soaked up, and all other codes are passed
; on to whoever else wants them.
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

AmstradKBpatch:
	pushf
	push	ax
				;Port A channel
	in	al,60H		;Get keyboard data

	mov	ah,al

	and	ah,7FH		;Mask off high bits.
	cmp	ah,7DH		;Check for mouse buttons
	jz	got_mousebutton
	cmp	ah,7EH
	jnz	kb_normal	;If you haven't got one, pass on wot u got.

got_mousebutton:		;Hah ! we've found a mouse button.

	and	al,10000001B	;Trim off unnecessary bits.

	push	cs
	call	amstradbuttons	; This debounces and tokenises the
				; mouse buttons.
				;Clever bit to reset keyboard port.
	in	al,61H
	or	al,80H
	out	61H,al
	and	al,not 80H
	out	61H,al

	mov	al,20H		;Non-specific end of interrupt to soak key.
	out	20H,al

	pop	ax
	popf
	retf

kb_normal:			;Do the keyboard interrupt as normal.
	pop	ax
	popf
	mov	byte ptr [bp-2],1	; Flag chain on down
	retf				; Return and chain down



	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

amstradbuttons proc near

	cld
;
; initialize
;
	mov	si, [x_cursor]
	mov	di, [y_cursor]
;
; get the state of buttons into form that ms mouse understands
;
	xor	cx,cx		;zeroise
 	mov	cl,al		;get state into low byte
	and	cl,bit7		;get the bit we want
	add	cl,cl		;set carry if button up, clear carry if down
	cmc			;carry true if button down, false if button up
	adc	cl,0		;carry (if set) into bit 0)
	test	al,1		;was it button 1 or button 2
	jz	?10mb		;j if button 1
	shl	cl,1		;adjust for button 2
;
; determine state of primary button (button 1)
;
?10mb:	mov	bx,bit0		;mask for button 1
 	cmp	al,but1down	;is primary button down
	je	but1_down	;j if so!
;
	cmp	al,but1up	;is button 1 up
	je	but1_up		;j if so
;
; determine state of secondary button (button 2)
;
	mov	bx,bit1		;mask for button 2
	cmp	al,but2down
	je	but2_down
;
; assume secondary button released - button 2 up
;
	inc	[s_button_rel]	;mark as button released
	mov	[s_r_x],si
	mov	[s_r_y],di
	mov	ax,mask2*256 + mask2_up
	jmp	short butter		;j to common code
;
; button 1 is down
;
but1_down:
	inc	[p_button_press] ;mark button as down
	mov	[p_p_x],si	;save granular x co-ordinates
	mov	[p_p_y],di	;save granular y co-ordinates
	mov	ax,mask1*256 + mask1_down
	jmp	short butter	;j to common code for buttons
;
; primary button has been released (button 1 is up)
;
but1_up:
	inc	[p_button_rel]	;mark button as being released
	mov	[p_r_x],si	;save granular x co-ord
	mov	[p_r_y],di	;save granular y co-ord
	mov	ax,mask1*256 + mask1_up
	jmp	short butter	;j to common code
;
; secondary button has been pressed (button 2 is down)
;
but2_down:
	inc	[s_button_press]
	mov	[s_p_x],si	;save granular x
	mov	[s_p_y],di	;save granular y
	mov	ax,mask2*256 + mask2_down
;
;======
butter:
;======
;
; update button state and translate keytokens if text mode
;
; entry:
;	ah = mask for button state
;	al = new button state
;	cx = bit to set reflecting whether button is up or down
;	bx = mask for button state variable
;
; exit:
;	flags, ax, bx, cx, dx corrupt
;	si, di corrupt
;	all other registers preserved
;
;
; use save mask reflecting button state
;
	not	ah
	and	ah, not mask_move	; clear movement mask
	and	byte ptr [int_cond], ah	;remove old button int conditions
	or	byte ptr [int_cond], al	;set new interrupt conditions
;
; update the primary and secondary button state
;
	not	bl
	and	bl,[button_state] ; remove previous state
	or	bl,cl		  ; include new button state
	mov	[button_state],bl ; save button state
	xor	bx,bx		  ; Clear movement registers
	mov	cx,bx
	jmp	short AmstradExit

amstradbuttons	endp


	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

;=======
AmstradMotion:
;=======
;
; Amstrad mouse interrupt handler
;
; poll the mouse movement registers.
;
; The action of the mousetick routine changes 
; depending on the state of the mouse interface. In graphics mode 
; this routine will act in the same way as the MICROSOFT mouse
; driver. However when in text mode mouse movement will cause the cursor
; movement scan codes to be generated. A scaling factor will be held
; in NVR for both horizontal and vertical movement.
;
; entry: 
;	no conditions
;
; exit:
;	bx = new delta x
;	cx = new delta y
;	carry false => valid data
;	all other regs preserved
;
	cld
;
; initialize
;
	mov	[int_cond],0	; Clear interrupt condition
;
; read the x and y motion registers, then reset them back to zero
;
; X register
;
	mov	dx, M_DX	;dx -> mouse x direction counter
	in	al,dx
	mov	ah, al
;
	xor	al, al
	out	dx, al
	mov	al, ah
	cbw			;ax = new delta x
	mov	bx,ax		;bx := current delta x movement
;
; Y register
;
	mov	dx, M_DY	;dx := mouse Y direction counter
	in	al,dx
	mov	ah, al		;save
;
	xor	al, al
	out	dx, al
	mov	al, ah
	cbw			;ax = new delta y
	neg	ax		;get orientation correct (+ve downwards)
	mov	cx, ax		;cx := current delta y movement made
;
AmstradExit:
	clc			;note valid motion
;

AmstradIntLen	equ	$ - AmstradInt

.ERRNZ	(MaxIntSize - AmstradIntLen) LT 0

AmstradInt	endp

endif	; AMSTRAD

;
; The following is for efficiency.  If the values change (program will
;	not assemble), temporarily define the offending symbol(s) public,
;	and check the map listing for the new value.
;
; This error checking was moved out of mouse.inc so that mouse could be
; made into separately compilable modules (AMD 5/16/90)
;

if2	; Pass 2 of the assembler
.errnz	(OptimizeChipIntLen - ChipIntLen)
.errnz	(OptimizeBusIntLen - BusIntLen)
.errnz	(OptimizeSerIntLen - SerIntLen)
.errnz	(OptimizeIBMIntLen - IBMIntLen)

if	AMSTRAD
.errnz	(OptimizeAmstradIntLen - AmstradIntLen)
endif	; AMSTRAD

IF	HP
.errnz	(OptimizeHPIntLen - HPIntLen)
.errnz	(OptimizeHP_HDW_SVC_OFFSET - HP_HDW_SVC_OFFSET)

.errnz	ChipIntLen GT IBMIntLen			; Cause error if IBMIntLen
.errnz	BusIntLen  GT IBMIntLen			; isn't the largest ISR
.errnz	SerIntLen  GT IBMIntLen

ELSE	; NOT HP
.errnz	ChipIntLen GT IBMIntLen			; Cause error if IBMIntLen
.errnz	BusIntLen  GT IBMIntLen			; isn't the largest ISR
.errnz	SerIntLen  GT IBMIntLen			; for non-HP drivers
ENDIF	; NOT HP

endif	; Pass 2 of the assembler

code	ends

	end
