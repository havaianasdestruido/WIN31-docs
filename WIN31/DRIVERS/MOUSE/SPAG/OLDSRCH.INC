;*****************************************************************************
;
; Look for the mouse hardware
;

ToCheckSer:
	jmp	CheckForSer		; Check for serial mouse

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
	jne	ToNoMouse	;If not equal, we failed the Amstrad test.
	jmp	MoveIntCode

endif	; AMSTRAD

;
;   - look for HP Vectra; if found, set SVMouseType, move int code
;

if	HP
	push	ax			; Save AL = Port switch seen flag
endif	; HP

	mov	ax,6f00h		; HP external BIOS check (F16_INQUIRE)
	xor	bx,bx			; Start with a known value
	int	16h			; Call HP bios Keyboard driver 
	cmp	bx,'HP' 		; Returns 'HP' if HP functions in
					;  Vectra extended Bios available
if	HP
	pop	ax			; Restore AL = Port switch seen flag
endif	; HP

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
	jmp	MoveIntCode		; move HP int handler to generic loc

;@@:
endif	; HP

VectraCheckDone:
	mov	ax,segROM		; Bios ROM segment --> DS
	mov	ds,ax
	assume	ds:segROM
	cmp	[MachineByte],PCATMachineCode ; Check for PC/AT
	jne	@F
	mov	[fATStyle],ah		; fATStyle = TRUE

@@:
	mov	ax,cs			; DS = Code segment
	mov	ds,ax			; Two instructions needed
	assume	ds:MOUSE

ife	IBM
	xor	al,al
	cmp	[SerPortNum],al
	jne	ToCheckSer		; Check for serial port mouse only
	cmp	[fPS2],al		; Check for PS/2 mouse only?
	je	@F			; No - skip
	jmp	CheckForIBM		; Yes - skip

@@:
	cmp	[BusPortNum],al
	je	FindChipPort		; Check for chip mouse(and perhaps all)
	mov	[InPortNum],1		; /b means check for both chip and bus
endif	; NOT IBM

FindChipPort:
	mov	dx,ChipIOHigh + 2	; Start at top of chip I/O space

ife	IBM
	mov	al,[InPortNum]
	or	al,al
endif	; NOT IBM

NextChipPort:				; Search for chip type code

ife	IBM
	jnz	TryNextChip
endif	; NOT IBM

	in	al,dx			; Read identification register
	cmp	al,ChipCode		; Check for chip type code
	je	PossibleChip		; Jump if might have found it
	in	al,dx			; Try again
	cmp	al,ChipCode
	je	PossibleChip

ChipPortNotFound:			; Try next port, if there is one

ife	IBM
	cmp	[BusPortNum],0
	jne	ToCheckBus		; Go try to find old bus mouse
	mov	al,[InPortNum]
	or	al,al
	jnz	ToNoMouse		; Port number specified, did not find it
endif	; NOT IBM

	cmp	dl,(ChipIOLow AND 0FFH) + 2 ; Check if all possibilities tried
	jne	TryAgain		; Jump if more possibilities

ToCheckBus:

	jmp	CheckForBus		; Not a chip mouse

ToNoMouse:
	jmp	NoMouse 		; No valid mouse found

ife	IBM

TryNextChip:
	dec	al			; Keep looping to get proper addr in dx
	jz	NextChipPort		; Found the port we want

;
; AL = port number counter(0 if test all port numbers), DX = port I/O address
;

endif	; NOT IBM

TryAgain:
	sub	dl,4			; Try again at next possible chip
					; port address
	or	al,al
	jmp	short NextChipPort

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
	jmp	short CheckForBus
else	; NOT IBM
	mov	dx,OffErrIntrptMult	; 'Multiple interrupt jumpers' message

if	comdrv
	mov	[ExitCode],ErrorIntrptMult
endif	; comdrv

	jmp	abort			; Don't install the driver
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
	jmp	short CheckForBus
else	; NOT IBM
	mov	dx,OffErrIntrptMiss	; 'Missing interrupt jumper' message

if	comdrv
	mov	[ExitCode],ErrorIntrptMiss
endif	; comdrv

	jmp	abort			; Don't install the driver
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
	cmp	[fmsx],false		; MSX mouse?
	je	@F			; Jump if quadrature mouse
	or	al,MSXMode		; Set up MSX mode bits

@@:
	out	dx,al			; Enable chip mouse & interrupts
	mov	si,offset MOUSE:ChipInt	; point to chip mouse int handler
	mov	cx,OptimizeChipIntLen	; get length of chip mouse int handler
	jmp	MoveIntCode		; move int handler to generic loc

CheckForBus:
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

ife	IBM
	cmp	[BusPortNum],0
	jne	NoMouse 		; Only check for bus mouse(not found)
endif	; NOT IBM

	jmp	CheckForIBM		; Check for serial mouse

NoMouse:
	mov	dx,OffErrNotFnd		; Load 'No mouse found' error msg

if	comdrv
	mov	[ExitCode],ErrorNotFound
endif	; comdrv

	jmp	Abort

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
	mov	ax,segROM		; Machine id at F000:FFFE
	mov	ds,ax
	assume	ds:segROM
	cmp	[MachineByte],PCJrMachineCode ; Is it a jr?
	mov	ax,cs			; DS = Code segment
	mov	ds,ax			; Two instructions needed
	assume	ds:MOUSE
	pop	ax
	jne	@F			; Branch if not a jr
	mov	cl,2			; Jr always on irq 2
	jmp	short got_irq

@@:

if	IBM
	jmp	short CheckForIBM
else	; NOT IBM
	mov	dx,OffErrIntrptMiss	; 'Missing interrupt jumper' message

if	comdrv
	mov	[ExitCode],ErrorIntrptMiss
endif	; comdrv

	jmp	abort			; Don't install the driver
endif	; NOT IBM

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

if	IBM
	jmp	short MoveIntCode	; move int handler to generic loc
else	; NOT IBM
	jmp	MoveIntCode		; move int handler to generic loc
endif	; NOT IBM

CheckForSer:
	assume	es:nothing
	mov	si,offset MOUSE:SerPortParms	; point to serial port structure

ife	IBM
	mov	al,[SerPortNum]
	or	al,al			; Check for all serial ports
	jz	ChkFSer2		; Branch for all serial ports

;
; Use specified serial port parameter - don't check any other
;

@@:
	dec	al			; move SI to selected port parameters
	jz	@F
	add	si,4
	jmp	short @B

@@:
	mov	word ptr MOUSE:[si + 4],0 ; Only check one set of parms

ChkFSer2:
endif	; NOT IBM

	call	FindSerMouse		; Carry cleared if serial mouse found
	mov	al,FASTDELAY1
	mov	[DelayTime1],al		; Restore value for function 0
	mov	al,FASTDELAY2
	mov	[DelayTime2],al		; Restore value for function 0
	jnc	GotSerial

ife	IBM
	mov	si,offset MOUSE:SerPortParms	; point to serial port structure
	mov	al,[SerPortNum]
	or	al,al			; Check for all serial ports
	jz	ChkFSer22		; Branch for all serial ports

@@:
	dec	al			; set SI to selected port parameters
	jz	@F
	add	si,4
	jmp	short @B

@@:
	mov	word ptr MOUSE:[si + 4],0 ; Only check one set of parms

ChkFSer22:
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
endif	; NOT IBM

	mov	dx,OffErrNotFnd		; Load 'no mouse found' msg
	jc	ToAbort6

GotSerial:
	sub	si,offset MOUSE:SerPortParms ; Calc port number
	shr	si,1
	shr	si,1
	mov	ax,si
	mov	[MousePortNum],al	; Save port number
	mov	si,offset MOUSE:SerInt	; point SI to serial int handler
	mov	cx,OptimizeSerIntLen	; get length of serial int handler
	jmp	short MoveIntCode	; move int handler to generic loc

ToAbort6:

if	comdrv
	mov	[ExitCode],ErrorNotFound ; Mouse not found
endif	; comdrv

	jmp	abort

WrongDOS:
	assume	es:nothing

if	IBM
	mov	[IBMMessage],OffErrDOS	; Wrong version of DOS
	jmp	CheckForSer
endif	; IBM

NoIBMMouse:
	assume	es:nothing

if	IBM
	mov	[IBMMessage],OffErrNotFnd ; Mouse not found
endif	; IBM

	jmp	CheckForSer

CheckForIBM:
	mov	ah,0c0h			; Get configuration parameters
	int	15h
	assume	es:nothing
	or	ah,ah			; Check if int 15 present
	jnz	NoIBMMouse		; Branch if int 15 not there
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
	jnbe	NoIBMMouse		; Branch if not 386 or better machine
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
	jz	NoIBMMouse		; Branch if no mouse hardware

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


