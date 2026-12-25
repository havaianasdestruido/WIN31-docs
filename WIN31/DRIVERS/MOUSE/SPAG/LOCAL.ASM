;-----------------------------------------------------------------------
; LOCAL.INC -- Miscellaneous NEAR PROCS:
;
;	ChipReInit
;	norm_sens
;	MoveBuf
;	FindAltUsrVect
;	LookForM
;	RestoreBallisticDefaults
;	ReallyDisable
;	ReallyEnable
;	CheckColumns
;-----------------------------------------------------------------------

;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include	mousevar.inc

code	segment	byte public 'CODE'

;
; P U B L I C S
;

	public	ChipReInit, norm_sens, MoveBuf, FindAltUsrVect, LookForM
	public	ReallyDisable, ReallyEnable, HandleIODelay
	public	RestoreBallisticDefaults
	public	CheckColumns

;-----------------------------------------------------------------------
; ChipReInit -- Reinitialize chip mouse hardware
;
; Entry: None
;
; Exit:  None
;
; Alters: AX, BX, DX
;
;-----------------------------------------------------------------------

 	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ChipReInit	proc	near

	pushf				; Save interrupt state
	cli				; No interrupts allowed
	mov	dx,[io_base]		; DX is mouse chip I/O base address
	mov	al,ChipReset
	out	dx,al			; Reset the chip
	mov	al,ModeReg		; Select mouse chip mode register as
	out	dx,al			;  the current data register
	xor	al,al			; Set mode to quadrature mouse
	cmp	[fmsx],al		; MSX mouse?
	je	@F			;  No - quadrature mouse
	mov	al,MSXMode		; Set mode to msx mouse

@@:
	mov	bx,offset mouse:TimerRate
	or	al,mouse:[bx]		; Setup timer select bits
	or	al,ChipIntMode		; Enable data interrupts
	inc	dx			; Point to data register (mode reg)
	out	dx,al			; Setup mouse mode register
	cmp	byte ptr mouse:[bx],7	; Check for external timer select
	jne	@F			;  No - not external timer
	cmp	[ChipVersion],10h	; Check for version 1.0 chip
	je	@F			; Branch if version 1.0 chip
	dec	dx			; Point to address register
	mov	al,TestRegEnb + ModeReg	; Enable test register
	out	dx,al
	add	dl,3			; Point to test register
	mov	al,08h			; Set bit 3 in test register
	out	dx,al			; (External timer enable)
	sub	dl,3			; Point to address register
	mov	al,ModeReg		; Disable test register
	out	dx,al

@@:
	popf				; Restore interrupt state
	ret

ChipReInit	endp

;-----------------------------------------------------------------------
; norm_sens -- convert 0-100 to scaling value
;
;   Method: There are 21 valid values, corresponding to 0-100 in increments
;	    of 5.  The value specified is rounded to the nearest valid
;	    value.  To get scaled mickeys, multiply by the value returned
;	    and then divide by 256.
;
; Entry: AL = input value (less then 100)
;	 ZF = 1 if want default
;
; Exit:  CX = normalized scaling value
;	 AX = 50 if default
;
; Alters: None
;
;-----------------------------------------------------------------------

 	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

norm_sens	proc	near

	jnz	@F			; Jif don't want default
	mov	al,50			; Specify default

@@:
	push	ax			; Save AX, BX
	push	bx
	xor	cx,cx			; Clear result
	or	al,al			; Is input 0
	jz	nm_sn_x			;  Yes - return 0
	cmp	al,100			; Is input > 100
	jb	@F			;  No - skip
	mov	al,100			; Set input to maximum

@@:
	cbw
	inc	ax			; Round the value
	inc	ax
	mov	bl,5
	div	bl
	xor	ah,ah			; Throw away the remainder
	mov	bx,offset MOUSE:SenTable	; Load sensitivity table
	shl	ax,1
	add	bx,ax			; Move BX to offset for input value
 	mov	cx,MOUSE:[bx]		; Get scale value

nm_sn_x:
	pop	bx			; Recover AX and BX
	pop	ax
	jz	@F
	mov	ax,50			; Default

@@:
	ret

norm_sens	endp

;-----------------------------------------------------------------------
; MoveBuf -- Moves an odd or even sized buffer using MOVS instuctions.
;
; Entry: CX = byte count
;	 DS:SI = source of move
;	 ES:DI = destination of move
;
; Exit:  CX = 0
;
; Alters: CX, DI, SI
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

MoveBuf		proc	near

	shr	cx,1			; Convert bytes to words
	jnc	@F			; Jif even number of bytes
	movsb				; Move odd byte

@@:
rep	movsw				; Move the data
	ret

MoveBuf		endp

;-----------------------------------------------------------------------
;
; FindAltUsrVect -- Find Alternate user subroutine mask and vector address
;		    in table.
; Entry: AX = shift state
;
; Exit:  ZF = 1 indicates slot matching event mask found
;	 CF = 1 indicates slot not found and no empty slots
;	 ZF = 0 and CF = 0 indicates address of empty slot found
;	 SI = address of slot in table
;
; Alters: AX, BX, DI
;
;-----------------------------------------------------------------------

 	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

FindAltUsrVect	proc	near

	push	cx			; Save CX
	xor	di,di
	mov	bx,1110000011100000b	; BH = BL = possible shift states
	and	bl,al			; Any shift states?
	je	FiAltVe 		;  No - No shift states, do nothing
	mov	cx,NumAltUsr		; Get max number of alt user routines
	mov	si,offset MOUSE:AltUsrMasks - SIZE AltUsrStruc

;
; Check all of the slots for same shift specification or empty slot
;

FiAltV0:
	add	si,SIZE AltUsrStruc	; Point to next slot
	mov	ax,MOUSE:[si].AltMask	; Get shift mask
	and	al,bh			; Leave just shift bits of mask
	jne	@F
	mov	di,si			; Save address of empty slot

@@:
	cmp	al,bl			; Is this slot desired slot?
	loopne	FiAltV0			; Loop through all slots
	jne	@F	 		; No match, check for empty slot
					; ZF=1, CF=0, slot occupied
	pop	cx			; Restore CX
	ret

@@:					; SI=slot address
	or	di,di			; Any empty slots
	je	FiAltVe 		;  No - No empty spaces available
	mov	si,di			; ZF=0, CF=0 indicate empty slot
	pop	cx			; Restore CX
	ret

FiAltVe:				; Bad parameters or table full
	shl	bx,1			; ZF=0, CF=1, slot not found
	pop	cx			; Restore CX
	ret

FindAltUsrVect	endp

;-----------------------------------------------------------------------
; LookForM -- Reads serial port, looking for mouse signature, 'M' or the
;	      BallPoint trackball, 'B'
;
; Entry:  None
;
; Exit:   AL, [fBallPoint] = TRUE if BallPoint Found
;	  Carry clear if either mouse or ballpoint found
;	  Carry set   if neither device found
;	  CH contains desired delta timer value
;	  CL contains original timer value
;
; Alters: AX, BX, CX, DX
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

LookForM	proc	near

	mov	bx,('B' SHL 8) OR 3	; We'll read three characters
	mov	ah,'M'			; Do this because cmp al, 'M' leaves
					; 'M' floating because of capacitance

ReadLoop:
	mov	dx,[io_base]
	add	dl,5
	pushf				; Save flags and Data Segment (DS)
	sti
	push	es
	xor	cx,cx			; ES = ABS 0
	mov	es,cx
	assume	es:abs0
	mov	cl,byte ptr [timer_low]	; Get original time
	mov	ch,[DelayTime2]		; Get desired delta time

@@:
	in	al,dx			; Read reply
	test	al,00000001b		; Any reply?
	jnz	@F			;  Yes - go see what they have to say
	mov	al,byte ptr [timer_low]	; Get current time
	sub	al,cl			; Calc current delta time
	cmp	ch,al			; Get stray data for full FASTDELAY2
					; or SLOWDELAY2
	jae	@B
	pop	es			; Restore ES and flags
	assume	es:nothing
	popf
	stc				; Read timed out; no mouse
	ret

@@:
	pop	es			; Restore ES and flags
	assume	es:nothing
	popf
	sub	dl,5			; Someone's trying to talk to us
	in	al,dx			; Read what they have to say
	cmp	al,bh			; Is it a 'B'
	jne	NotBallPoint		;  No - not BallPoint
	mov	[fBallPoint],bh		;  Yes, set BallPoint flag TRUE
	mov	[PacketSize],4		; Set packet size to 4 bytes
	jmp	short DeviceFound

NotBallPoint:
	mov	[fBallPoint],false	; Not BallPoint
	cmp	al,ah			; Is it an 'M'?
	je	MouseFound		;  Yes - it's the mouse!
	dec	bl			;  No - decrement read count
	jnz	ReadLoop		; Give him another try
	stc				; Carry set, no device found
	ret				; Read timed out; no mouse

MouseFound:
	mov	[PacketSize],3		; Carry clear, device found

DeviceFound:
	clc
	ret				;  Carry cleared by CMP AL,AH above

LookForM	endp

;-----------------------------------------------------------------------
; RestoreBallisticDefaults --
;
; Restore the CountTable and AccelTable values to the default values.
; number.   Note that this is a critical section -- mouse movement
; must not be allowed while the variable are being updated.
;
; Entry: None
;
; Exit:	 None
;
; Alters: AX, BX, CX, SI, DI, ES
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

RestoreBallisticDefaults	PROC	NEAR

	mov	ax,ds			; ES = Data Segment
	mov	es,ax
	assume	es:MOUSE
	pushf
	cli				; Critical Section

;
; Copy DefaultCurveCounts to CurveCounts
; Copy DefaultCountTable  to CountTable
; Copy DefaultAccelTable  to AccelTable
; Copy DefaultNamesTable  to NamesTable
;

	mov	si,offset MOUSE:DefaultCurveCounts
	mov	di,offset MOUSE:CurveCounts
	mov	cx,OpSIZE_ActiveArrays / 2
rep	movsw

;
; Set ActiveCurve to the default curve number
; Set CountTablePtr to the first byte in the current CountTable curve counts
; Set AccelTablePtr to the first byte in the current AccelTable curve factors
; Set NumCounts to the number of counts in the default curve
;

	mov	al,[DefaultCurve]
	mov	[ActiveCurve],al
	mov	bl,al
	mov	di,offset mouse:CountTablePtr
	mov	si,offset mouse:AccelTablePtr
	mov	word ptr mouse:[di],offset MOUSE:CountTable
	mov	word ptr mouse:[si],offset MOUSE:AccelTable
	mov	al,MAX_COUNTS
	mul	[ActiveCurve]
	add	mouse:[di],ax
	add	mouse:[si],ax
	xor	bh,bh
	mov	al,[CurveCounts][bx]
	mov	[NumCounts],al
	mov	[fUserCurves],bh	; fUserCurves = FALSE
	popf				; End Critical Section
	ret

RestoreBallisticDefaults	ENDP


;-----------------------------------------------------------------------
; ReallyDisable -- Physically disable the mouse
;
; Entry: None
;
; Exit:  None
;
; Alters: AX, BX, DX
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ReallyDisable	proc	near

if	HP
	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeHP ; HP mouse?
	je	ReallyDisableDone	; Yes - skip
endif	; HP

if	AMSTRAD
	cmp	[MouseStateVars].SVMouseType,MouseTypeAMSTRAD ; AMSTRAD mouse?
	je	ReallyDisableDone	; Yes - skip
endif	; AMSTRAD

	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeIBM
	je	ReallyDisableDone	; Jump if IBM mouse
	mov	dx,[MaskPort]
	pushf				; Save interrupt state
	cli				; No interrupts while we're twiddling
	in	al,dx			; Get current 8259 mask
	IODelay
	mov	bl,[mask_8259]
	not	bl
	or	al,bl			; Turn off the interrupt
	out	dx,al			; Interrupts off
	popf				; Interrupts ok again

ReallyDisableDone:
	ret

ReallyDisable	endp

;-----------------------------------------------------------------------
; ReallyEnable -- Physically enable the mouse
;
; Entry: None
;
; Exit:  None
;
; Alters: AX, BX, DX
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ReallyEnable	proc	near

if	HP
	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeHP ; HP mouse?
	je	ReallyEnableDone	; Yes - skip
endif	; HP

if	AMSTRAD
	cmp	[MouseStateVars].SVMouseType,MouseTypeAMSTRAD ; AMSTRAD mouse?
	je	ReallyEnableDone	; Yes - skip
endif	; AMSTRAD

	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeIBM
	je	ReallyEnableDone	; Jump if IBM mouse
	mov	dx,[MaskPort]
	pushf				; Save interrupt state
	cli				; No interrupts while we're twiddling
	in	al,dx			; Get interrupt mask
;SS	in	al,MaskPort1		; Get interrupt mask
	IODelay
	and	al,[mask_8259]		; Clear interrupt bit
	out	dx,al			; Set the mask
;SS	out	MaskPort1,al		; Set the mask
	popf				; Interrupts ok again

ReallyEnableDone:
	ret

ReallyEnable	endp

;-----------------------------------------------------------------------
; HandleIODelay -- Delay for doing close together I/O for hardware
;			to catch it's breath
;
; Entry: None
;
; Exit:  None
;
; Alters: None
;
; Note:	This was implemented because processors (e.g. 80486) keep
;		getting faster and smarter (prefetch and caching)
;		and ruin our old jmp $+2 scheme, so this is a better
;		(i.e. more processor independent) method.
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

HandleIODelay	proc	near

ifdef	V820
	jmp	$+2
	jmp	$+2
else	; NOT V820
	push	ax			; Save environment
	in	al,43h			; Delay by reading status register
	in	al,43h			; Delay by reading status register
	pop	ax			; Restore environment
endif	; NOT V820

	ret

HandleIODelay	endp


;-----------------------------------------------------------------------
;
; CheckColumns - Checks # of screen columns
;
; Entry:  AL = UltraVision screen mode
;
;	  AL = 11h  80x25
;	  AL = 12h  80x43
;	  AL = 13h  80x34
;	  AL = 14h  80x60
;	  AL = 21h  108x25
;	  AL = 22h  108x43
;	  AL = 23h  108x34
;	  AL = 24h  108x60
;	  AL = 31h  120x25
;	  AL = 32h  120x43
;	  AL = 33h  132x25
;	  AL = 34h  132x43
;
; Exit:  Carry set if # of screen columns > 80 (108, 120, or 132)
;	 Carry flag clear if not (probably 40 or 80 columns)
;	 Carry flag clear if not UltraVision function AH=0CDH
;
; Alters: None
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

CheckColumns	proc	near

	cmp	ah,0cdh			; Is it special UltraVision call?
	jne	CheckColumnsDone	; No - skip
	cmp	al,14h			; Is it invalid or 80 column mode?
	jbe	CheckColumnsDone	; Yes - skip
	cmp	al,34h			; Is it invalid?
	ja	CheckColumnsDone	; Yes - skip
	cmp	al,33h			; Is it 132 columns?
	jae	MoreThan80Columns	; Yes - skip
	cmp	al,31h			; Is it 120 columns?
	jae	MoreThan80Columns	; Yes - skip
	cmp	al,24h			; Is it invalid?
	ja	CheckColumnsDone	; Yes - skip
	cmp	al,21h			; Is it 108 columns?
	jb	CheckColumnsDone	; No - skip

MoreThan80Columns:
	stc				; Indicate > 80 columns
	ret

CheckColumnsDone:
	clc				; Indicate normal operation
	ret

CheckColumns	endp


code	ends

	end
