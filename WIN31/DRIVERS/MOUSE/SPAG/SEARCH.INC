;*****************************************************************************
;
; Look for the mouse hardware
;
ifdef	V820
	extrn	_UpdateMouseINI:near
else	; NOT V820
if	comdrv
	extrn	_UpdateMouseINI:near
endif	; comdrv
endif	; NOT V820

ExitMsg		dw	0

MouseTypeTable	dw	offset	MOUSE:SearchForInport1Mouse
		dw	offset	MOUSE:SearchForInport2Mouse
		dw	offset	MOUSE:SearchForInport3Mouse
		dw	offset	MOUSE:SearchForInport4Mouse
		dw	offset	MOUSE:SearchForBusMouse
		dw	offset	MOUSE:SearchForPS2Mouse
		dw	offset	MOUSE:SearchForSerial1Mouse
		dw	offset	MOUSE:SearchForSerial2Mouse
		dw	offset	MOUSE:SearchForSerial3Mouse
		dw	offset	MOUSE:SearchForSerial4Mouse

MouseIniTable	db	13h		; Inport 1 Mouse
		db	23h		; Inport 2 Mouse
		db	33h		; Inport 3 Mouse
		db	43h		; Inport 4 Mouse
		db	1		; Bus Mouse
		db	4		; PS/2 Mouse
		db	12h		; Serial 1 Mouse
		db	22h		; Serial 2 Mouse
		db	32h		; Serial 3 Mouse
		db	42h		; Serial 4 Mouse

FndMseHdw:
	mov	dx,[MaskPort]
	in	al,dx			; Get current 8259 mask
	mov	[Orig_mask_8259],al	; Save original value

if	AMSTRAD
	mov	[MouseStateVars].SVMouseType,MouseTypeAmstrad
	mov	si,offset MOUSE:AmstradInt
	mov	cx,OptimizeAmstradIntLen
	mov	byte ptr [vector],8

	push	ds
	mov	ax,0FC00H	;ROS segment
	mov	ds,ax
	mov	ax,word ptr ds:[16H]
	and	ax,not 2020H
	cmp	ax,04D41H	;"MA". This is "AM" as a word from
					;the word "Amstrad"
	pop	ds
	jne	NoMouseFound	;If not equal, we failed the Amstrad test.
	jmp	MouseFound

endif	; AMSTRAD

;
;   - look for HP Vectra; if found, set SVMouseType, move int code
;

	push	ax			; Save AL = Port switch seen flag
	mov	ax,6f00h		; HP external BIOS check (F16_INQUIRE)
	xor	bx,bx			; Start with a known value
	int	16h			; Call HP bios Keyboard driver 
	cmp	bx,'HP' 		; Returns 'HP' if HP functions in
	pop	ax			; Restore AL = Port switch seen flag
	jne	VectraCheckDone
	mov	[fVectra],bl		; fVectra = TRUE

if	HP				; Prevents version we ship from acting
					; like HP's if it happens to be
					; running on a Vectra

	or	al,al
	jnz	@F			; Non zero al means port switch
					; - not HP mouse
;
; Following code not needed since we just passed the HP test above
;
;	mov	ax,segROM		; HP ROM
;	mov	ds,ax
;	assume	ds:segROM
;	cmp	[HPSigLocation],'PH'	; Is it HP signature?
;	mov	ax,cs			; DS = Code segment
;	mov	ds,ax			; Two instructions needed
;	assume	ds:MOUSE
;	jne	@F			; No - skip
;

	mov	MOUSE:[MouseStateVars].SVMouseType,MouseTypeHP ; set mouse type
	mov	si,offset MOUSE:HPint		; point to HP interrupt handler
	mov	cx,OptimizeHPIntLen	; get length of HP interrupt handler
	mov	ax,si
	sub	ax,offset mouse:IntSpaceEnd - OptimizeHPIntLen
	sub	word ptr [OffsetHPVectRet],ax
	sub	[PSA2],ax		; Adjust the table address
	jmp	MouseFound		; move HP int handler to generic loc

;@@:
endif	; HP

VectraCheckDone:
	push	ds
	mov	ax,segROM		; Bios ROM segment --> DS
	mov	ds,ax
	assume	ds:segROM
	cmp	[MachineByte],PCATMachineCode ; Check for PC/AT
	jne	@F
	mov	[fATStyle],ah		; fATStyle = TRUE

@@:
	pop	ds
	assume	ds:MOUSE

FindMouse:
	xor	bx,bx			; Index thru MouseTypeTable
	mov	dx,FirstMouseType	; First possible mouse to look for

FindNextMouse:
	test	[SearchMouseType],dx	; Should we look for this mouse?
	jz	@F			;  No - skip
	mov	ax,[bx][MouseTypeTable]	; Get vector to search routine
	push	bx			; Save environment
	push	dx
	call	ax			; Search for mouse
	pop	dx			; Restore environment
	pop	bx
	jnc	MouseFound		; Jif mouse found
	cmp	[ExitMsg],0		; Did a terminal error occur?
	jne	MouseError		;  Yes - done

@@:
	shl	dx,1			; Next possible mouse
	add	bx,2			; Next entry in MouseTypeTable
	cmp	dx,LastMouseType	; Have we looked at all mice?
	jbe	FindNextMouse		;  No - look for next mouse

	test	[SearchMouseType],FindOnlyOneMouse	; Are we looking for only one mouse
	jnz	NoMouseFound		;  Yes - done
	not	[SearchMouseType]	; Flip the search list
	jmp	FindMouse		; Look for all the mice we haven't looked for yet

NoMouseFound:
	mov	[ExitMsg],OffErrNotFnd	; Load 'No mouse found' error msg

if	comdrv
	mov	[ExitCode],ErrorNotFound
endif	; comdrv

MouseError:
	mov	dx,[ExitMsg]		; Get terminal error message
	jmp	Abort			; Quit

MouseFound:

ifdef	V820
	and	[SearchMouseType],NOT FindOnlyOneMouse
	cmp	[SearchMouseType],dx	; Should we write to MOUSE.INI?
	je	DontWrite		;  No - skip
	cmp	[SearchMouseType],(FindBusMouse OR FindInport1Mouse)
	je	DontWrite		;  No - skip
	mov	ax,0ffffh		; Convert bit in DX to count in AL

@@:
	inc	ax
	rcr	dx,1
	jnc	@B

	push	cx			; Save environment
	push	si
	mov	si,offset MOUSE:MouseIniTable
	add	si,ax
	mov	al,[si]
	push	ds
	pop	es
	assume	es:MOUSE
	mov	di,offset MOUSE:SearchMouseType ; ES:DI = pointer to MOUSE.INN buffer
	mov	es:[di],al		; Set MouseType value
	mov	ax,1			; Size of MOUSE.INI value buffer
	push	ax
	push	es			; Address of MOUSE.INI value buffer
	push	di
	push	cs
	call	_UpdateMouseINI		; Write MouseType to MOUSE.INI
	add	sp,6			; Clean up stack
	pop	si			; Restore environment
	pop	cx

DontWrite:

else	; NOT V820
if	comdrv
	and	[SearchMouseType],NOT FindOnlyOneMouse
	cmp	[SearchMouseType],dx	; Should we write to MOUSE.INI?
	je	DontWrite		;  No - skip
	cmp	[SearchMouseType],(FindBusMouse OR FindInport1Mouse)
	je	DontWrite		;  No - skip
	mov	ax,0ffffh		; Convert bit in DX to count in AL

@@:
	inc	ax
	rcr	dx,1
	jnc	@B

	push	cx			; Save environment
	push	si
	mov	si,offset MOUSE:MouseIniTable
	add	si,ax
	mov	al,[si]
	push	ds
	pop	es
	assume	es:MOUSE
	mov	di,offset MOUSE:SearchMouseType ; ES:DI = pointer to MOUSE.INN buffer
	mov	es:[di],al		; Set MouseType value
	mov	ax,1			; Size of MOUSE.INI value buffer
	push	ax
	push	es			; Address of MOUSE.INI value buffer
	push	di
	push	cs
	call	_UpdateMouseINI		; Write MouseType to MOUSE.INI
	add	sp,6			; Clean up stack
	pop	si			; Restore environment
	pop	cx

DontWrite:

endif	; comdrv
endif	; NOT V820

	jmp	MoveIntCode		; Continue installation of the driver


; **********************************************************************
;               Code to search for an Inport Mouse
; **********************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SearchForInport1Mouse:

	mov	dx,ChipIOHigh + 2	; Port address of Inport 1
	jmp	short SearchForInportMouse

SearchForInport2Mouse:

	mov	dx,ChipIOHigh - 2	; Port address of Inport 2
	jmp	short SearchForInportMouse

SearchForInport3Mouse:

	mov	dx,ChipIOHigh - 6	; Port address of Inport 3
	jmp	short SearchForInportMouse

SearchForInport4Mouse:

	mov	dx,ChipIOHigh - 10	; Port address of Inport 4
;	jmp	short SearchForInportMouse

SearchForInportMouse:

	in	al,dx			; Read identification register
	cmp	al,ChipCode		; Check for chip type code
	je	PossibleChip		; Jump if might have found it
	in	al,dx			; Try again
	cmp	al,ChipCode
	je	PossibleChip

ChipPortNotFound:			; Try next port, if there is one
	stc
	ret

;
; Check port in DX for presence of chip mouse
;

PossibleChip:
	in	al,dx			; Read version/revision #
	mov	bl,al			; Save version/revision # in bl
	mov	cx,5			; Set up for test loop

@@:
	in	al,dx			; Read chip type
	cmp	al,ChipCode		; Check if chip type code still there
	jne	ChipPortNotFound	; Jump if not really a chip mouse
	in	al,dx			; Read version/revision #
	cmp	al,bl			; Check version/revision #
	jne	ChipPortNotFound	; Jump if not really a chip mouse
	loop	@B			; Check it 5 times
					; Found a chip mouse !!!!

;
; TimerIntEnable in the following line should be changed to DataIntEnable
; in the event that non-version 1.0 or 1.1 versions of the chip don't have
; the hold bit problem found in version 1.0 or 1.1
;

;	mov	al,DataIntEnable	; Interrupt by data now works for
					; all chip versions.  We use a double
					; interrupt acknowledge for versions
					; 1.0 and 1.1 to fix the hardware bug
	mov	[ChipVersion],bl	; Save chip version number
;	cmp	bl,11h			; Check for version 1.0 or 1.1
;	jbe	@F			; Branch if not version 1.0 or 1.1
;	mov	al,TimerIntEnable	; Version 1.0 or 1.1 of the chip only
					; works properly in timer interrupt mode

;@@:
;	mov	[ChipIntMode],al	; Save chip interrupt mode
	dec	dx			; Set dx to base io address for chip
	dec	dx			; mouse
	mov	[io_base],dx		; Save chip mouse port address

;
; FindChipInt
;

;	mov	[AckPort],AckPort1	; Already done when variable loaded
	mov	dx,MaskPort1		; Try irq's 7,5,4,3, & 2 first
;	mov	[MaskPort],dx		; Already done when variable loaded
	mov	bl,10111100b		; BL <-- irq 7,5,4,3,2 bits
	call	FindChipInt
	jc	MultipleChipIRQs	; Multiple IRQs found
	or	cl,cl			; Check for no IRQ's
	jz	NoChipIntFound1		; Branch if no IRQ's found
	cmp	cl,2			; Is it IRQ #2?
	jne	FoundChip		; No - skip
	cmp	[fATStyle],false	; Is it AT style machine?
	je	FoundChip		; No - skip
	mov	ch,00000010b		; Remap to IRQ 9
	mov	byte ptr [MaskPort],MaskPort2 ; Use slave instead of master
	jmp	short FoundChip		; Exactly 1 IRQ found

MultipleChipIRQs:

if	IBM
	stc				; No Inport mouse found
	ret
else	; NOT IBM
	mov	[ExitMsg],OffErrIntrptMult	; 'Multiple interrupt jumpers' message

if	comdrv
	mov	[ExitCode],ErrorIntrptMult
endif	; comdrv

	stc				; No Inport mouse found
	ret
endif	; NOT IBM

NoChipIntFound1:
	cmp	[fATStyle],cl		; Are we on a PC/AT style machine?
	je	NoChipIntFound2		; Branch if not PC/AT
	mov	byte ptr [AckPort],AckPort2
	mov	dx,MaskPort2		; Try irq's 15,12,11,10
	mov	byte ptr [MaskPort],dl
	mov	bl,10011110b		; BL <-- irq 15,12,11,10,9 bits
	call	FindChipInt
	jc	MultipleChipIRQs	; Branch if more than 1 IRQ found
	or	cl,cl			; Check for no IRQ's
	jz	NoChipIntFound2		; Branch if no IRQ's found
	add	cl,8			; Irqs 15-8 not 7-0
	cmp	cl,9			; Is it on IRQ #9?
	jne	FoundChip		; No - skip
	mov	byte ptr [AckPort],AckPort1
	mov	cx,(2 shl 8) OR 2	; Act like IRQ #2
	jmp	short FoundChip		; Exactly 1 IRQ found

NoChipIntFound2:

if	IBM
	stc				; No Inport mouse found
	ret
else	; NOT IBM

	mov	[ExitMsg],OffErrIntrptMiss	; 'Missing interrupt jumper' message

if	comdrv
	mov	[ExitCode],ErrorIntrptMiss
endif	; comdrv

	stc				; No Inport mouse found
	ret
endif	; NOT IBM

FoundChip:
	mov	ax,ChipIOHigh		; Calc port number
	sub	ax,[io_base]
	inc	al
	mov	[MousePortNum],al
	mov	MOUSE:[MouseStateVars].SVMouseType,MouseTypeChip
	mov	MOUSE:[MouseStateVars].SVMouseIrq,cl
	cmp	cl,7			; Is it on 2nd 8259?
	jbe	@F			; No - skip
	add	cl,70h - 8		; Remap to 70h-77h

@@:
	add	cl,8			; Generate mouse chip interrupt mask
	mov	[vector],cl
	not	ch
	mov	[mask_8259],ch
	mov	al,ChipIntMode		; Set up chip mode register
	or	al,Hz30
;	cmp	[fmsx],false		; MSX mouse?
;	je	@F			; Jump if quadrature mouse
;	or	al,MSXMode		; Set up MSX mode bits

@@:
	out	dx,al			; Enable chip mouse & interrupts
	mov	si,offset MOUSE:ChipInt	; point to chip mouse int handler
	mov	cx,OptimizeChipIntLen	; get length of chip mouse int handler
	clc				; Flag inport mouse found
	ret


; **********************************************************************
;               Code to search for a Bus Mouse
; **********************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SearchForBusMouse:

	mov	dx,BusIOAddr + 3
	mov	al,10010001b		; Set up control word
	out	dx,al
	IODelay
	mov	al,0a5h 		; Store signature byte
	mov	ah,al			; Save signature byte
	dec	dx
	dec	dx
	out	dx,al
	IODelay
	mov	al,00010001b		; Set up control word
	inc	dx
	inc	dx
	out	dx,al
	IODelay
	dec	dx
	dec	dx
	in	al,dx			; Read signature byte
	IODelay
	cmp	al,ah			; Signature still there?
	je	BusFound		; Branch if bus mouse found
	xor	dx,dx			; Flag no error
	stc				; Flag bus mouse not found
	ret

;
; Determine which interrupt is in use
;

BusFound:
	inc	dx			; DX = BusIOAddr + 2
	in	al,dx			; Get irq 2-5 states
	mov	ah,al			; Save states
	mov	cx,10000		; Set loop count
	xor	bh,bh			; Clear changes buffer

@@:
	IODelay
	in	al,dx			; Get current states of irq 2-5
	xor	ah,al			; Compare with last state
	or	bh,ah			; Mark any changes
	mov	ah,al			; Previous := current state
	loop	@B			; Keep looking

	or	bh,bh			; Any irq found?
	jnz	BusIntFound		; Branch if an interrupt was found
	push	ax			; Check for a PCjr
	push	ds
	mov	ax,segROM		; Machine id at F000:FFFE
	mov	ds,ax
	assume	ds:segROM
	cmp	[MachineByte],PCJrMachineCode ; Is it a jr?
	pop	ds
	assume	ds:MOUSE
	pop	ax
	jne	@F			; Branch if not a jr
	mov	cl,2			; Jr always on irq 2
	jmp	short got_irq

@@:
	mov	[ExitMsg],OffErrIntrptMiss	; 'Missing interrupt jumper' message

if	comdrv
	mov	[ExitCode],ErrorIntrptMiss
endif	; comdrv

	jmp	abort			; Don't install the driver

BusIntFound:
	mov	cl,5			; Assume irq5
	test	bh,0001b		; Is it off?
	jnz	got_irq 		; Yes..have irq5
	mov	cl,2			; Assume irq2
	test	bh,1000b
	jnz	got_irq
	inc	cx			; Try irq3
	test	bh,0100b
	jnz	got_irq
	inc	cx			; Must be irq4

got_irq:
;			Set mouse type and IRQ number
	mov	MOUSE:[MouseStateVars].SVMouseType,MouseTypeBus
	mov	MOUSE:[MouseStateVars].SVMouseIrq,cl
	mov	si,offset mouse:vector
	mov	byte ptr mouse:[si],08h	; assume IRQ 0
	add	byte ptr mouse:[si],cl	; set vector number = 8 + IRQ number
	mov	si,offset mouse:mask_8259
	mov	byte ptr mouse:[si],11111110b
	rol	byte ptr mouse:[si],cl	; set enable mask
	mov	[io_base],BusIOAddr
	mov	dl,(BusIOAddr AND 0FFH) + 2
	mov	al,10000000b		; Enable bus mouse ints
	out	dx,al
	mov	si,offset MOUSE:BusInt	; point to bus mouse int handler
	mov	cx,OptimizeBusIntLen	; get length of bus mouse int handler
	clc				; Flag bus mouse found
	ret


; **********************************************************************
;               Code to search for a PS/2 Mouse
; **********************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SearchForPS2Mouse:

	mov	ah,0c0h			; Get configuration parameters
	int	15h
	assume	es:nothing
	or	ah,ah			; Check if int 15 present
	jnz	NoPS2Mouse		; Branch if int 15 not there
	mov	al,es:[bx + 2]		; AL <- system model byte
	mov	bx,0b71h		; 71h is 8086 machine h/w int vector
					; 0bh is 8086 machine h/w irq #
	cmp	al,0fah			; Check for 8086 machine
	je	@F			; branch if 8086 machine
	mov	bx,0c74h		; 74h is 80286/80386 machines h/w
					; int vector
					; 0ch is 80286/80386 machines h/w irq #
	cmp	al,0fch			; Check for 286 machines
	je	@F			; Branch if 286 machine
	cmp	al,0f8h			; Check for 386, 486, 586, ... machines
	jnbe	NoPS2Mouse		; Branch if not 386 or better machine
					; (386 is 0f8h, 486 is 0f7h, ...)

@@:
	mov	[vector],bl		; Vector <- 71h for 8086/74h for
					; 80286/80386
	mov	ah,30h			; Get DOS version
	int	21h
	cmp	al,3			; Check for DOS 3.x+
	jb	WrongDOS		; Branch if not DOS 3.x+
	int	11h			; Check equipment table
	test	al,00000100b		; Check for mouse hardware (bit 2)
	jz	NoPS2Mouse		; Branch if no mouse hardware

;
; comment
;
; In theory, this is what we would like to do.  This allows us to really
; see the state of the PS/2 port (in other words, whether or not the
; PS/2 mouse really is plugged into the port).  Unfortunately, it takes
; a long time when it fails to find a PS/2 mouse, so we can't use it.
;
;	mov	ch,20			; Going to retry 21 times
;
;@@:
;	mov	ax,0c205h		; Mouse int 15 functions
;					; AL = Init sub-function
;	mov	bh,3			; 3 byte packets
;	int	15h
;	jnc	@F			; Branch if successful
;	cmp	ah,4			; Check for transmission error
;	jne	NoIBMMouse		; Branch if not transmission error
;	dec	ch			; Decrement retry counter
;	jz	NoIBMMouse		; Branch if out of retries
;	jmp	short @B		; Try again
;
;@@:
;	mov	ax,0c201h		; Mouse int 15 functions
;					; AL = Reset sub-function
;	int	15h
;	jnc	@F			; Branch if successful
;	cmp	ah,4			; Check for transmission error
;	jne	NoIBMMouse		; Branch if not transmission error
;	dec	ch			; Decrement retry counter
;	jz	NoIBMMouse		; Branch if out of retries
;	jmp	short @B
;
;@@:
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

	mov	MOUSE:[MouseStateVars].SVMouseType,MouseTypeIBM ; set mouse type
	mov	MOUSE:[MouseStateVars].SVMouseIrq,bh	; set IRQ location
	mov	si,offset MOUSE:IBMInt	; set SI to IBM int handler
	mov	cx,OptimizeIBMIntLen	; get length of IBM int handler
	mov	ax,si
	sub	ax,offset mouse:IntSpaceEnd - OptimizeIBMIntLen
	sub	word ptr [PatchCallIBMHardwareReset],ax
	sub	word ptr [OffsetVectSaveRet],ax
	sub	[PSA],ax		; Adjust the table address

if	comdrv
	mov	ax,distance
	sub	word ptr [Offset_IntSpaceEnd1],ax
	sub	word ptr [Offset_IntSpaceEnd2],ax
endif	; comdrv

	clc				; PS/2 Mouse found
	ret

WrongDOS:

if	IBM
	mov	[IBMMessage],OffErrDOS	; Wrong version of DOS
	jmp	CheckForSer
endif	; IBM

NoPS2Mouse:

if	IBM
	mov	[IBMMessage],OffErrNotFnd ; Mouse not found
endif	; IBM

	stc				; PS/2 Mouse not found
	ret


; **********************************************************************
;               Code to search for a Serial Mouse
; **********************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SearchForSerial1Mouse:

	mov	si,offset MOUSE:SerPortParms	; COM1 parameters
	jmp	short SearchForSerialMouse

SearchForSerial2Mouse:

	mov	si,offset MOUSE:SerPortParms+(SIZE SerPort)	; COM2 parameters
	jmp	short SearchForSerialMouse

SearchForSerial3Mouse:

	mov	si,offset MOUSE:SerPortParms+2*(SIZE SerPort)	; COM3 parameters
	jmp	short SearchForSerialMouse

SearchForSerial4Mouse:

	mov	si,offset MOUSE:SerPortParms+3*(SIZE SerPort)	; COM4 parameters
;	jmp	short SearchForSerialMouse

SearchForSerialMouse:

	call	FindSerMouse		; Carry cleared if serial mouse found
	mov	al,FASTDELAY1
	mov	[DelayTime1],al		; Restore value for function 0
	mov	al,FASTDELAY2
	mov	[DelayTime2],al		; Restore value for function 0
	jnc	GotSerial

	mov	al,SLOWDELAY1
	mov	[DelayTime1],al		; Use 1/2 SLOWDELAY1 value
	shr	[DelayTime1],1		; "
	mov	al,SLOWDELAY2
	mov	[DelayTime2],al		; Use 1/2 SLOWDELAY2 value
	shr	[DelayTime2],1		; "
	call	FindSerMouse		; Carry cleared if serial mouse found
	mov	al,SLOWDELAY1
	mov	[DelayTime1],al		; Restore value for function 0
	mov	al,SLOWDELAY2
	mov	[DelayTime2],al		; Restore value for function 0
	jnc	GotSerial
;	stc				; Serial mouse not found
	ret

GotSerial:
	sub	si,offset MOUSE:SerPortParms ; Calc port number
	shr	si,1
	shr	si,1
	mov	ax,si
	mov	[MousePortNum],al	; Save port number
	mov	si,offset MOUSE:SerInt	; point SI to serial int handler
	mov	cx,OptimizeSerIntLen	; get length of serial int handler
	clc				; Serial mouse found
	ret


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

	push	si
	pushf				; Save interrupt state
	cli

NextCard:
	lodsw				; Get serial port information
	mov	[io_base],ax
	lodsb
	mov	[vector],al
	lodsb
	mov	[mask_8259],al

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
	popf
	pop	si
	stc				; Serial mouse not found
	ret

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
	pop	si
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
	push	ds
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
	pop	ds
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
