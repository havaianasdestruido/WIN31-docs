;-----------------------------------------------------------------------------
;
; Mouse Driver Module:	ISR.INC
;
;   Hardware independent portion of the mouse hardware interrupt service
;   routine.  Responsible for scaling mouse counts, acknowledging the
;   interrupt, and calling the user subroutine.
;
;   Internal Functions:
;
;	IntSpace		Hardware depent portion of ISR
;	RotateCounts		Corrects counts if mouse rotated
;	ScaleMouseCounts	Scale mouse counts to screen movement
;	GetShiftState		Gets the keyboard Shift/Cntrl/Alt state
;	FindCountIndex		Ballistic Driver only
;	DoubleAdd		Historical driver only
;	UserDisp
;	hdmpprn			(debug routine)
;	ldmpprn			(debug routine)
;	TestThreshold		Determine if mouse crossed speed threshold
;		
;-----------------------------------------------------------------------------

;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include	mousevar.inc
	include local.inc
	include cursor.inc
	include	sprite2.inc

ifdef	LCD
	include	function.inc
endif	; LCD

ifdef	Arabic
	include	aramouse.inc
endif	; Arabic

code	segment	byte public 'CODE'

;
; P U B L I C S
;

	public	IntSpaceEnd, Ack_8259

	public	MouseInterruptHandler

ifndef	V820
if	comdrv
	public	SetupMemory, RestoreMemory
	include	srmemory.inc
endif	; comdrv
endif	; NOT V820

if	VMMouse
	public	Skip_Ack_8259
endif	; VMMouse

;--------------------------------------------------
;
;   Hardware interrupt service
;

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

MouseInterruptHandler	proc	far

IntSpace:
	db	MaxIntSize dup (90h)	; 90h is nop, just in case

IntSpaceEnd	label	byte

	assume	ds:MOUSE		; Set by hardware dependent section

	jnc	@F			; Jif valid data received
	jmp	MIH_Exit		;  Otherwise, restore environ. and exit

@@:

;-----------------------------------------------------------------------
;
; Start of hardware independent portion of interrupt service routine.
;
; Entry: BX = horizontal mickeys, signed value (delta X)
;	 CX = vertical mickeys, signed value (delta Y)
;
; Exit:	 IRET
;-----------------------------------------------------------------------

ifndef	V820
ifdef	Arabic				; Update the arabic mouse vars. and
	call	update_vars		; force A-DOS to process /prepare the
endif	; Arabic			; new logical X position (if necessary !)
endif	; NOT V820

ifdef	HISTORICAL
	call	UpdateHistory
endif	; HISTORICAL

	call	GetShiftState		; Get keyboard shift state from BIOS
	assume	es:abs0

;
; Check for cursor motion in X or Y
;

	mov	ax,bx			; Get horizontal motion
	or	ax,cx			; Or in vertical motion
	jnz	@F			; Jif cursor has moved

ToAck_8259:
	jmp	Ack_8259		; If zero, cursor didn't move

@@:
	add	[RawYCount],cx		; Add in scaled delta y motion
	add	[RawXCount],bx		; Add in scaled delta x motion
	call	RotateCounts
	call	ScaleMouseCounts
	add	[y_count],cx		; Add in scaled delta y motion
	add	[x_count],bx		; Add in scaled delta x motion
	xor	ax,ax
	cmp	[fCursorLock],al 	; Screen being updated?
	jne	ToAck_8259		; Yes - skip
	cmp	[narc_curs_cnt],al	; Is the narc count zero?
	je	@F			; Yes - skip
	cmp	[int_cond],al		; Any button action?
	jne	@F			; Yes - skip
	inc	[NumOfSkippedInts]	; Count one more time through
	mov	al,[NumOfSkippedInts]	; Get current count for compare
	cmp	al,[narc_curs_cnt]	; Have we delayed long enough?
	jb	ToAck_8259		; No - skip
	mov	[NumOfSkippedInts],ah	; Reset back to zero

@@:
	or	[int_cond],00000001b	; Cursor moved..remember
	cmp	[fSprite],FALSE
	je	@F			; Jif Sprite not present
	jmp 	CalcSpriteMovement

@@:
	or	bx,bx			; Any movement in X direction?
	jz	MoveY			;  No, go check Y direction
	shl	bx,1			; Its mickeys per 8 pixels,
	shl	bx,1			;  so multiply by 8
	shl	bx,1			; BX = delta X mickeys * 8
	mov	ax,[XMickeyTo8PixelRemainder]
	add	ax,bx			; Add in the remainder mickeys
	cwd
	idiv	[XMickeyTo8PixelRatio]	; AX = delta X pixels
					; DX = remainder X mickeys / 8
	mov	[XMickeyTo8PixelRemainder],dx
	mov	bx,offset mouse:virtual_x
	add	ax,mouse:[bx]		; Add in current screen position
	call	normx			; Bound AX to (virtual screen in X
					;  plus EDGE_STICKYNESS)
	mov	mouse:[bx],ax		; Save the position
	call	normal_x		; Bound AX to actual virtual Y screen
	mov	bx,[cellx_size]
	cmp	bl,1			; In a graphics mode?
	jz	@F			;  Yes, go save X position
	cmp	[fVideo7],false		; VIDEO7 Present?
	je	ConvertMX		; No- Do the Conversion
	cmp	[celly_size],1		; Graphics Mode?
	je	ConvertMX		; Yes, do the conversion
	cmp	[fText],false		; Branch if Hard Text Cursor
	je	@F

ConvertMX:
	cwd
	idiv	bx			;  No, truncate X position to left
	imul	bx			;   edge of character cell

@@:
	mov	[x_cursor],ax		; Save actual position
	sub	ax,[old_x_cursor]	; Where was it?
	mov	bx,ax			; BX is delta X cursor position

MoveY:
	jcxz	Ack_8259		; Any vertical motion?
	shl	cx,1
	shl	cx,1
	shl	cx,1			; CX = delta Y mickeys * 8
	mov	ax,[YMickeyTo8PixelRemainder]
	add	ax,cx			; Add in remainder mickeys
	cwd
	idiv	[YMickeyTo8PixelRatio]	; AX = delta Y pixels
					; DX = remainder Y mickeys/8 pixels
	mov	[YMickeyTo8PixelRemainder],dx
	mov	bx,offset mouse:virtual_y
	add	ax,mouse:[bx]		; Add in current screen position
	call	normy			; Bound AX to (virtual screen in Y
					;  plus EDGE STICKYNESS)
	mov	mouse:[bx],ax		
	call	normal_y		; Bound AX to actual virtual X screen
	mov	cx,[celly_size]
	cmp	cl,1			; In a graphics mode?
	jz	@F			;  Yes, go save Y postion
	cmp	[fVideo7],false		; VIDEO7 present?
	je	NoV7_ConvertMY		; No- Have to convert
	cmp	[fText],false		; Branch if Hard Text Cursor
	je	@F			

NoV7_ConvertMY:
	cwd
	idiv	cx			;  No, truncate Y position to left
	imul	cx			;   edge of character cell

@@:
	mov	[y_cursor],ax
	sub	ax,[old_y_cursor]
	mov	cx,ax			; CX = delta Y cursor position

;
; Acknowlege 8259 interrupt unless InPort (InPort does it in h/w handler)
; or IBM mouse (IBM does it in the BIOS)
;

Ack_8259:
	mov	bx,offset mouse:MouseStateVars.SVMouseType
	cmp	byte ptr MOUSE:[bx],MouseTypeIBM
	je	Skip_Ack_8259		; Jump if IBM mouse
	cmp	byte ptr MOUSE:[bx],MouseTypeChip
	je	Skip_Ack_8259		; Jump if mouse chip

IF	HP
	cmp	byte ptr MOUSE:[bx],MouseTypeHP
	je	Skip_Ack_8259		; Jump if HP Mouse
ENDIF	; HP

if	AMSTRAD
	cmp	[MouseStateVars].SVMouseType,MouseTypeAmstrad
	je	Skip_Ack_8259		; Jump if AMSTRAD Mouse
endif	; AMSTRAD

	mov	al,eoi			; Get Acknowledge byte
	push	dx			; Save DX
	mov	dx,[AckPort]		; Get 8259 port address
	out	dx,al			; Acknowledge 8259
	pop	dx			; Recover DX

Skip_Ack_8259:
ifdef	Arabic
ifdef	V820
					; Update the arabic mouse vars. and
	call	update_vars		; force A-DOS to process /prepare the
					; new logical X position (if necessary !)
endif	; V820

	cmp	[bconactive], false	; A-DOS already active ???
	jz	irq_old 		; No, so jump over the vars update
        cmp     [ArabicOn],FALSE
        jz      irq_old
	mov	ax, [spriteX_L] 	; get logical X in AX
	cmp	ax, [old_spriteX_L]	; Logical X has changed ???
	jz	irq_old 		; No, so jump over update
	mov	[old_spriteX_L], ax	; Yes, update the OLD logical X
	or	byte ptr [int_cond],1	; and force an event !!!
irq_old:				;
endif	; Arabic

ifdef	LCD
	cmp	[fLCDGrow],false	; Is growing disabled?
	je	dontgrow 		;  Yes - skip
	cmp	[fLCDType],SMALL	; Is cursor always small?
	je	dontgrow		;  Yes - don't check velocity
	cmp	[fLCDSolution],SMALL	; Already grown to a large cursor?
	jne	notsmall		;  Yes - just reset counter
	mov	bx,[x_cursor]		; BX=delta X, CX=delta Y
	sub	bx,[old_x_cursor]
	test	ch,80h			; Calc ABS(delta Y)
	jz	@F
	neg	cx
@@:
	test	bh,80h			; Calc ABS(delta X)
	jz	@F
	neg	bx
@@:
	add	bx,cx			; Get distance moved
	cmp	[LCDThreshold],bx	; Has grow threshold been exceeded?
	ja	dontgrow		;  No - stay small
	call	call2			; Turn off cursor
	mov	ax,ds
	mov	es,ax
	assume	es:MOUSE
	mov	al,[fLCDType]
	mov	[fLCDSolution],al
	mov	si,offset MOUSE:LargeCursor
	call	move_cursors		; Move cursor masks
	call	call1			; Turn on cursor

notsmall:
	mov	ax,[LCDTimerReset]	; Reset counter
	mov	[LCDTimerCount],ax

dontgrow:
endif	; LCD

	mov	al,[int_cond]		; Get what happened
	or	al,al			; Anything happen?
	jz	MIH_ToExit		; Branch if nothing happened

	xor	ah,ah			; No high byte
	cmp	[fUserLock],ah		; Is user proc ready?
	jne	MIH_ToExit		; No, exit without updating cursor
	inc	[fUserLock]		; Flag cursor being updated
	push	ax			; Save what happened

;
; First check to see if this should dispatch to alternate user proc
;

	mov	al,[shift_state]
	and	al,0E0h
	jz	no_call_alt		; No shifts, do not call alt user proc
	call	FindAltUsrVect		; SI contains addr of table entry
	jnz	no_call_alt		; No alt user proc to call
	pop	ax			; Get copy of what happened
	push	ax
	and	ax,MOUSE:[si].AltMask
	jz	no_call_alt		; No condition to call proc
	test	byte ptr MOUSE:[si].AltLock,0FFh
	jnz	@F			; Jif alt user proc in progress
	inc	byte ptr MOUSE:[si].AltLock ; Flag alt user proc in progress
	push	si			; Save SI

if	altVect
	add	si,altVect
endif	; altVect

	mov	bp,si
	call	UserDisp		; Dispatch to alt user proc
					;   (stored at [bp])
 	assume	ds:MOUSE, es:MOUSE
	pop	si			; Restore addr of table entry
	dec	byte ptr MOUSE:[si].AltLock ; Flag alt user proc not in progress

@@:
	jmp	short no_soft_int

MIH_ToExit:
	jmp	short MIH_Exit		; Return from interrupt

no_call_alt:
 	assume	ds:MOUSE, es:abs0
	pop	ax			; Get copy of what happened
	push	ax
	and	al,[int_mask]		; Should we tell anyone?
	jz	no_soft_int		; Guess not
	cmp	[paintJr],0
	jz	@F			; Jif not paint Jr
	in	al,21h
	test	al,00001000b
	jnz	no_soft_int		; Don't call user proc

@@:
	mov	bp,offset MOUSE:User_Proc ; Dispatch to user proc
	call	UserDisp		;   (stored in [bp])
 	assume	ds:MOUSE, es:MOUSE

no_soft_int:
	assume	es:nothing
	pop	ax			; Get what happened
	test	al,1			; Mouse moved?
	jz	only_buttons		;   No, only buttons changed
	cli				; No interrupts while checking flags
	mov	al,[fCursor]		; Is screen ready?  (Check both cursor
	mov	bx,offset mouse:fCursorLock
	or	al,mouse:[bx]	 	; visible and screen not being updated)
	jnz	only_buttons		; No - skip
	sti				; Screen update takes a while
	inc	byte ptr mouse:[bx]	; Prevent interrupt handler from
					; calling us.  We don't want screen
					; contention problems.
	call	move_cursor		; Move the cursor
	assume	es:nothing
	dec	[fCursorLock]		; Now ok for interrupt handler calls

only_buttons:
	dec	[fUserLock]		; Flag cursor no longer being updated

MIH_Exit:
	retf

MouseInterruptHandler	endp

ifdef	HISTORICAL
;-----------------------------------------------------------------------
; UpdateHistory -- Update the historical mouse data varibles
;
; Entry:  BX = raw X mickeys
;	  CX = raw Y mickeys
;
; Exit:   [HistTotalInt]    incremented
;	  [HistTotalX]      is summed with |BX|
;	  [HistTotalY]      is summed with |CX|
;	  [HistTotalLeft]   incremented if left button state change
;	  [HistTotalRight]  incremented if right button state change
;	  [HistTotalButton2] incremented if button 2 state change (Ballpoint)
;	  [HistTotalButton4] incremented if button 4 state change (Ballpoint)
;	  [HistTotalDist]   is summed with CsabaRoot(BX**2 + CX**2)
;	  HistArray[raw X mickeys]  is incremented
;	  HistArray[raw Y mickeys]  is incremented
;
; Alters: Nothing - must preserve BX, CX, and flags
;-----------------------------------------------------------------------

 	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

UpdateHistory	PROC	NEAR

	pushf				; Save environment
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	mov	ax,1
	mov	si,offset MOUSE:HistTotalInt	; Increment interrupt count
	call	DoubleAdd
	mov	si,offset MOUSE:HistTotalX
	mov	ax,bx			; AX = raw X counts
	call	AbsDoubleAdd
	mov	si,offset MOUSE:HistTotalY
	mov	ax,cx			; AX = raw Y counts
	call	AbsDoubleAdd

;
; Increment the histogram arrays for the X and Y counts
;

	mov	ax,bx
	or	ax,ax
	jns	@F			; Jif positive X mickeys
	neg	ax

@@:					; AX = absolute value (raw X mickeys)
	mov	si,offset MOUSE:HistArrayX
	shl	ax,1
	shl	ax,1			; AX = AX * sizeof double word
	add	si,ax			; SI => array index for X count
	mov	ax,1
	call	DoubleAdd
	mov	ax,cx
	or	ax,ax
	jns	@F			; Jif positive Y mickeys
	neg	ax

@@:					; AX = absolute value (raw Y mickeys)
	mov	si,offset MOUSE:HistArrayY
	shl	ax,1
	shl	ax,1			; AX = AX * sizeof double word
	add	si,ax			; SI => array index for Y count
	mov	ax,1
	call	DoubleAdd

;
; Calculated distance mouse moved using the formula d = sqrt(x**2 + y**2)
;

	mov	ax,bx
	imul	bl			; AX = DX**2
	mov	si,ax
	mov	ax,cx			; AX = DY**2
	imul	cl
	add	si,ax			; SI = DX**2 + DY**2
	call	CsabaRoot		; AX = SquareRoot(DX**2 + DY**2)
	mov	si,offset MOUSE:HistTotalDist
	call	DoubleAdd

;
; int_cond contains button press/release info as follows:
;
; bit 1 set if left  button just pressed
; bit 2 set if left  button just released
; bit 3 set if right button just pressed
; bit 4 set if right button just released
;
; The next little bit of code does the following:  If the left button has
; either been just pressed or just released, then the HistTotalLeft value
; is incremented.  Similarly for the right button.
;

	xor	ah,ah			; No high byte
	mov	al,[int_cond]
	and	al,00000110b		; Mask off all but left button bits
	jz	@F			; Jump if no left button change
	mov	al,1			
	mov	si,offset MOUSE:HistTotalLeft
	call	DoubleAdd		; Increment left button changes

@@:
	mov	al,[int_cond]
	and	al,00011000b		; Mask off all but right button bits
	jz	@F			; Jump if no right button change
	mov	al,1			
	mov	si,offset MOUSE:HistTotalRight
	call	DoubleAdd		; Increment right button changes
@@:
;
; Check the variable [RawButtons] to see if button 2 or 4 has changed
; state since last time called.  Update [HistTotalButton2 or 4] if
; either has changed.
;
	cmp	[fBallpoint],FALSE	; Is a BallPoint installed?
	je	UH_Exit			;  No, exit
	
	mov	al,[RawButtons]		; AL = 00132400 button state
	and	al,0Ch			; AL = 00002400 BP buttons	
	mov	bl,[HistLastRawButtons]	; BL = 00132400 prev button state
	and	bl,0Ch			; BL = 00002400 prev BP buttons
	xor	bl,al			; xor to see if state has changes
	test	bl,04h			; Has button 4 state changed?
	jz	UH_CheckButton2		;  No, go check next button
	mov	ax,1			;  Yes, update count
	mov	si,offset MOUSE:HistTotalButton4
	call	DoubleAdd		; Increment button counter
	
UH_CheckButton2:
	test	bl,08h			; Has button 2 state changed?
	jz	@F			;  No, skip
	mov	ax,1			;  Yes, update count
	mov	si,offset MOUSE:HistTotalButton2
	call	DoubleAdd		; Increment button counter
@@:
	mov	al,[RawButtons]		; Update [LastRawButtons]
	mov	[HistLastRawButtons],al

UH_Exit:
	pop	si			; Restore environment
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	popf
	ret

UpdateHistory	ENDP

;-----------------------------------------------------------------------
; AbsDoubleAdd -- Adds absolute value of a word to a double word.
;
; Entry: AX = word to add.  If AX is negative, absolute value of AX is added
;	 SI = pointer to a double word to add AX to.
;-----------------------------------------------------------------------
; DoubleAdd -- Adds a word to a double word.
;
; Entry: AX = word to add.  Does not take absolute value of AX
;	 DS:SI = pointer to a double word to add AX to.
;-----------------------------------------------------------------------
;
; Exit:  [HistOverflow] set to non zero if addition caused an overflow
;
; Alters: AX, SI
;-----------------------------------------------------------------------

 	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

AbsDoubleAdd	PROC NEAR

	or	ax,ax
	jns	DoubleAdd		; Jif positive value in AX
	neg	ax			; Get Absolute value

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

DoubleAdd	proc	near

	add	ds:[si],ax		; Add in count
	jnc	@F			; If no carry then done
	add	word ptr ds:[si + 2],1	; Carry the carry
	jnc	@F			; If no carry then done
	mov	[HistOverflow],-1	; OVERFLOW!

@@:
	ret

DoubleAdd	endp

AbsDoubleAdd	ENDP

;-----------------------------------------------------------------------
; CsabaRoot -- Find the square root of the word in SI (should take 546 cycles)
;
; Entry:  SI = number to find square root of
;
; Exit:   AX = square root SI, in form AH.AL (8 bit fraction, 7 bits are
;	       accurate)
;
; Alters: AX, BX, CX, DX
; 
; NOTE: For maintainence and information on the algorithm used contact
;	Csaba Gabor, (206) 526-0697
;	
;-----------------------------------------------------------------------

temp	equ	AX
one	equ	BX
tree	equ	CX	; This is utilized in a jcxz command (Sqrt_Part2)
tractor	equ	DX	; This is also utilized in Sqrt_quick_end
number	equ	SI

 	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

CsabaRoot	PROC	NEAR

	mov	one,4000h
	xor	tractor,tractor
	mov	tree,0c000h
	and	tree,number
	jz	Sqrt_Loop2
	mov	tractor,one

Sqrt_Loop1:
	sub	tree,tractor
	add	tractor,one

Sqrt_Loop2:
	shr	one,1
	jz	@F
	shr	tractor,1
	mov	temp,one
	shr	one,1
	or	temp,one
	and	temp,number
	or	tree,temp
	or	tractor,one
	cmp	tractor,tree
	jbe 	Sqrt_Loop1
	xor	tractor,one
	jmp	short Sqrt_Loop2

@@:
	mov	temp,7h
	jcxz	Sqrt_quick_end
	jmp	short Sqrt_Loop6

Sqrt_Loop4:
	sub	tree,tractor
	inc	tractor

Sqrt_Loop5:
	dec	temp
	jz	Sqrt_Found

Sqrt_Loop6:
	shl	tractor,1
	inc	tractor
	shl	tree,1			; Why do I have to do this twice?
	shl	tree,1			; I just want a shl  tree,2h
	cmp	tractor,tree
	jbe	Sqrt_Loop4
	dec	tractor
	jmp	Sqrt_Loop5

Sqrt_quick_end:
	shr	tractor,1
	xchg	dh,dl

;
; tractor contains the answer in the form of
;	8 bits, implied decimal point, 8 bits of fraction
;

Sqrt_Found:
	mov	ax,tractor
	ret

CsabaRoot	ENDP

endif	; HISTORICAL

;-----------------------------------------------------------------------
; ScaleMouseCounts -- Take the raw mouse mickeys and scale them depending
; on the mickey/eight pixel ratio, sensitivity, double speed threshold,
; ballistic characteristics, and driver version.
;
; Entry: BX = horizontal mickeys, signed value with at most 8 data bits
;	 CX = vertical mickeys, signed value
;
; Exit:	 BX = scaled horizontal mickeys, signed value
;	 CX = scaled vertical mickeys, signed value
;
; Alters: AX, DX, DI, SI
;-----------------------------------------------------------------------

 	assume	cs:MOUSE, ds:MOUSE, es:abs0, ss:nothing

ScaleMouseCounts	PROC	NEAR

;-----------------------------------------------------------------------
; Calculate scaled X value
;-----------------------------------------------------------------------

	mov	ax,bx			; AX = mouse X count
	mov	dx,ds			; ES = Data Segment
	mov	es,dx
	assume	es:MOUSE

;-----------------------------------------------------------------------
; Find the index into the table of counts.  Currently, this is done by
; using the larger of the X or Y counts.  Other possibilities are the
; average of X and Y, the distance moved Sqrt(X**2 + Y**2), and the
; sum of X and Y.
;
; One index is used for both X and Y scaling.  This makes the acceleration
; the same in both directions, otherwise diagonal lines become crooked
; when one axis exceeds a threshold and the other axis does not
;-----------------------------------------------------------------------

	call	FindCountIndex		; DI = index into current counts
	add	di,[AccelTablePtr]	; DI = offset of scale factor
	xor	dh,dh
	mov	dl,MOUSE:[di]		; DX = scale factor
	push	dx			; Save scale factor for use in Y
	imul	dx			; DX:AX = (x counts)(scale factor)
	imul	[x_scale]		; Scale the X counts
	mov	di,dx
	mov	si,ax			; DI:SI = Scaled X counts dword
	mov	ax,[RemainderXCounts]	; Add in remainder from last call
	cwd				; DX:AX = Remainder X counts dword
	add	ax,si
	adc	dx,di			; DX:AX = scaled X counts + remainder
	mov	di,COUNT_DIVISOR	; Change to shifts for dword divide
	idiv	di
	mov	[RemainderXCounts],dx	; Save new remainder for next call
	mov	bx,ax			; BX = scaled X counts

;-----------------------------------------------------------------------
; Calculate Y value
;-----------------------------------------------------------------------

	mov	ax,cx			; AX = mouse Y count
	pop	dx			; DX = saved scale factor
	imul	dx			; DX:AX = (y counts)(scale factors)
	imul	[y_scale]		; Scale the Y counts
	mov	di,dx
	mov	si,ax			; DI:SI = Scaled Y counts dword
	mov	ax,[RemainderYCounts]	; Add in remainder from last call
	cwd				; DX:AX = Remainder Y counts dword
	add	ax,si
	adc	dx,di			; DX:AX = scaled Y counts + remainder
	mov	di,COUNT_DIVISOR	; Change to shifts for dword divide
	idiv	di
	mov	[RemainderYCounts],dx	; Save remainder for next call
	mov	cx,ax			; CX = scaled Y counts
	ret

ScaleMouseCounts	ENDP


;-----------------------------------------------------------------------
; FindCountIndex -- Takes the mouse counts passed and finds the index
;		    to use for looking up mouse count scale factors	
;
; Entry:	BX = X mouse counts, signed valuse with 8 data bits
;		CX = Y mouse counts
;		ES, DS must equal CS
;
; Exit:		DI = index to use from start of factor table
;
; Alters:	None
;-----------------------------------------------------------------------

 	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

FindCountIndex	PROC	NEAR

	std
	push	ax			; Save environment
	push	cx

;-----------------------------------------------------------------------
; Find the greater of |X| and |Y|.
;-----------------------------------------------------------------------

	mov	ax,bx			; AX = X count
	or	ax,ax
	jns	@F
	neg	ax			; AX = |X| count

@@:
	or	cx,cx
	jns	@F
	neg	cx			; CX = |Y| count

@@:					; AX = |X|, CX = |Y|
	cmp	ax,cx			; Is |Y| > |X| ?
	jae	@F			;  No, use |X| value in AX
	mov	ax,cx			;  Yes, use |Y| value

;-----------------------------------------------------------------------
; Set DI to point to the last count value in the table
;-----------------------------------------------------------------------

@@:
	mov	di,[CountTablePtr]
	xor	ch,ch
	mov	cl,[NumCounts]
	add	di,cx
	dec	di			; Point to last count value

;-----------------------------------------------------------------------
; Scan the table from the end until a count value is found that is
; less than the the one in AL.
;-----------------------------------------------------------------------

FCI_Loop:
	scasb
	jae	@F			; Jif value found
	loop	FCI_Loop		; Check next value

@@:
	jcxz	@F			; Jif at end of list
	dec	cx			; Point to value found

@@:
	mov	di,cx			; Place value in return reg
	pop	cx			; Restore environment
	pop	ax
	cld

RC_Exit:				; Mind if I use your ret?  Thanks
	ret

FIndCountIndex	ENDP


;-----------------------------------------------------------------------
; RotateCounts  --  Rotates the mouse counts to the angle specified in
;		    the variable [RotationAngle]
;
; Entry:	BX = X mickeys
;		CX = Y mickeys 
;
; Exit:  	BX = X mickeys, possibly reoriented
;		CX = Y mickeys, possibly reoriented
;
; Alters: AX, BX, CX, DX, DI, SI
;-----------------------------------------------------------------------

 	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

RotateCounts	PROC	NEAR

	xor	ax,ax
	cmp	[fBallPoint],al			; Is a ballpoint installed?
	je	RC_Exit				;  No, exit
	cmp	[RotationAngle],ax		; Is rotation angle 0 degrees?
	je	RC_Exit				;  Yes, Exit
;	call	RotateDXDY			;  No, rotate the counts

if2	; Pass 2 of the assembler
.errnz		($ - RotateDXDY)		; Fall into RotateDXDY
endif	; Pass 2 of the assembler

RotateCounts	ENDP

;-----------------------------------------------------------------------
; RotateDXDY -- Calculates new mouse mickey counts (dX, dY) based on
; previously calculated rotation angle.
;-----------------------------------------------------------------------
; Basic formula is:
;
;	  dx_rotated = dx * cos(theta) - dy * sin(theta)
;	  dy_rotated = dx * sin(theta) + dy * cos(theta)
;
; The sine and cosine values are stored as a fraction, so we use:
;
;              dx * cos_numerator(theta)     dy * sin_numerator(theta)
; dx_rotated = -------------------------  -  ------------------------
;		  cos_denominator(theta)       sin_denominator(theta)
;
; and similarly for y.  Since the division above leaves a remainder,
; and the typical values for dx and dy are small (often 1 and 0), we
; need to save the remainder and add it in before the division:
;
;	    dx * cos_num + cos_remain	  dy * sin_num + sin_remain
;  dx_rot = -------------------------  -  -------------------------
;	      cos_denominator               sin_denominator
;
;  where:
;
;   cos_num = numerator of the fraction cosine(theta)
;   sin_num = numerator of the fraction sine(theta)
;   cos_remain = remainder from previous division by cos_denominator
;   sin_remain = remainder from previous division by sin_demoninator
;   theta = the angle of rotation of the device from its true axis
;
; This seems to work fine.  With the sensitivity set low, there is no
; detectable hysterisis when moving the mouse fast or very slow.
;----------------------------------------------------------------------
; Entry:  BX = X mouse mickeys (DX)
; 	  CX = Y mouse mickeys (DY)
;	  [x_cos_remainder],
;	  [x_sin_remainder],
;	  [y_cos_remainder],
;	  [y_sin_remainder]  = remainder from previous division 
;
; Exit:   BX = Rotated X mouse mickeys (DX)
; 	  CX = Rotated Y mouse mickeys (DY)
;	  [x_cos_remainder] = set to remainder (dX)(cos_numerator)/denominator
;	  [x_sin_remainder] = set to remainder (dX)(sin_numerator)/denominator
;	  [y_cos_remainder] = set to remainder (dY)(cos_numerator)/denominator 
;	  [y_sin_remainder] = set to remainder (dY)(sin_numerator)/denominator 
;
; Alters: AX, BX, CX, DX, DI, SI
;----------------------------------------------------------------------

 	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

RotateDXDY	PROC	NEAR

	push	bx			; save Delta X

	mov	ax,bx			; AX = Delta X (dX)
	imul	[cos_numerator]		; DX:AX = (dX)(cos_numerator)
	mov	di,dx
	mov	si,ax			; DI:SI = (dX)(cos_numerator)
	mov	ax,[x_cos_remainder]
	cwd				; DX:AX = x_cos_remainder
	add	ax,si
	adc	dx,di			; DX:AX = (dX)(cos_numer) + remainder
	idiv	[denominator]		; AX =((dX)(cos_numer)+remain)/denom
	mov	[x_cos_remainder],dx	; save remainder for next time
	mov	bx,ax			; BX =((dX)(cos_numer)+remain)/denom1

	mov	ax,cx			; AX = Delta Y (dY)
	imul	[sin_numerator]		; DX:AX = (dY)(sin_numerator)
	mov	di,dx
	mov	si,ax			; DI:SI = (dY)(sin_numerator)
	mov	ax,[y_sin_remainder]
	cwd				; DX:AX = y_sin_remainder
	add	ax,si
	adc	dx,di			; DX:AX = (dY)(sin_numer) + remainder
	idiv	[denominator]		; AX =((dY)(sin_numer)+remain)/denom
	mov	[y_sin_remainder],dx	; save remainder for next time
	sub	bx,ax			; BX is new rotated dX

;
; Rotate Y coordinate
;

	pop	ax			; AX = Delta X (dX)
	imul	[sin_numerator]		; DX:AX = (dX)(sin_numerator)
	mov	di,dx
	mov	si,ax			; DI:SI = (dX)(sin_numerator)
	mov	ax,[x_sin_remainder]
	cwd				; DX:AX = x_sin_remainder
	add	ax,si
	adc	dx,di			; DX:AX = (dX)(sin_numer) + remainder
	idiv	[denominator]		; AX =((dX)(sin_numer)+remain)/denom
	mov	[x_sin_remainder],dx	; save remainder for next time
	xchg	cx,ax			; CX =((dX)(sin_numer)+remain)/denom1
					; AX = Delta Y (dY)
	imul	[cos_numerator]		; DX:AX = (dY)(cos_numerator)
	mov	di,dx
	mov	si,ax			; DI:SI = (dY)(cos_numerator)
	mov	ax,[y_cos_remainder]
	cwd				; DX:AX = y_cos_remainder
	add	ax,si
	adc	dx,di			; DX:AX = (dY)(cos_numer) + remainder
	idiv	[denominator]		; AX =((dY)(cos_numer)+remain)/denom
	mov	[y_cos_remainder],dx	; save remainder for next time
	add	cx,ax			; CX is new rotated dY

	ret

RotateDXDY	ENDP


;-----------------------------------------------------------------------
; GetShiftState  --  Determines the shift state of the keyboard by use
;		     of the BIOS ram area.
;
; Entry: None
;
; Exit:  [shift_state] set as follows:
;	 	bit 7 = 1 if Alt key pressed
;		bit 6 = 1 if Ctrl key pressed
;		bit 5 = 1 if either Shift key pressed
;
; Alters:	None
;-----------------------------------------------------------------------

 	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

GetShiftState	proc	near

	xor	ax,ax
	mov	es,ax			; ES = 0
	assume	es:abs0
	mov	al,[KB_FLAG]		; Get keyboard state
	and	al,0fh			; Get keys we're interested in
	jz	GSS_Set			; Jif no keys pressed
	shr	al,1
	jnc	@F			; Combine left, right shift key bits
	or	al,1			;  into one bit

@@:
	ror	al,1			; Rotate shift bits into place
	ror	al,1
	ror	al,1

GSS_Set:
	mov	[shift_state],al	; Return key states
	ret

GetShiftState	endp


;-----------------------------------------------------------------------
; UserDisp -- Call user defined procedure.
;
; Entry: BP = Address of user defined procedure
;
; Exit:  None
;
;	When user procedure is called the registers are set up as follows:
;
;		BX = button state
;		CX, DX = Cursor position (X, Y)
;		SI, DI = Cursor movement (Delta X, Delta Y)
;
; Alters:	AX, BX, CX, DX, DI, SI
;-----------------------------------------------------------------------

 	assume	cs:MOUSE, ds:MOUSE, es:abs0, ss:nothing

UserDisp	proc	near

	xor	bh,bh			; High byte is 0
	mov	bl,[button_state]	; BX = Button state
	mov	cx,[x_cursor]
	cmp	[fShiftXMode],bh	; EGA or VGA 320x200 (mode 0dh or 13h)?
	je	@F			; No - skip
	and	cl,0feh			; Even values only (mode 0dh or 13h)

@@:
	mov	dx,[y_cursor]		; CX, DX = Cursor position (X, Y)
	mov	si,[x_count]
	mov	di,[y_count]		; SI, DI = Cursor movement (X, Y)
	push	ds			; Save data segment

ifdef	Arabic				; for the arabic mouse, we have
	call	adj_registers		; to adjust some registers before
endif	; Arabic			; giving control to the user proc.

	inc	[fInMouseCode]		; Indicate we're leaving
	sti
	call	dword ptr MOUSE:[bp]	; Call the user defined procedure
	assume	ds:nothing, es:nothing
	cli
	pop	ax			; Recover DS
	mov	ds,ax			; DS = Data Segment
	assume	ds:MOUSE
	dec	[fInMouseCode]		; Indicate we're executing
	mov	es,ax
	assume	es:MOUSE
	ret

UserDisp	endp

	page

ifdef	DEBUG
;-----------------------------------------------------------------------
; hdmpprn -- Dump AX to prn device in hex
;
; Entry: AX = value to dump to prn
;
; Exit:  None
;
; Alters:  None
;-----------------------------------------------------------------------

axsave		dw	0
sssave		dw	0
spsave		dw	0

		dw	400 dup (0)
mystack:
		dw	0

	public	hdmpprn

;
; Dump AX to prn device in hex
;

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

hdmpprn		proc	near

	mov	[axsave],ax		; Save environment
	mov	[sssave],ss
	mov	[spsave],sp
	pushf
	push	bx
	push	cx
	push	dx
	mov	cl,16			; Number of bits in AX

dmpplp:
	sub	cl,4			; Process 4 bits
	push	cx			; Save bit count and value
	push	ax
	shr	ax,cl			; Move bits to low nibble
	and	al,0fh			; Get nibble
	or	al,"0"			; Convert nibble to ASCII
	cmp	al,"9"
	jbe	@F			; Jif <= 9
	add	al,7			; Convert to 'A' - 'F'

@@:
	call	outprt			; Print hex representation of nibble
	pop	ax			; Get original value
	pop	cx			; Get bit count
	or	cl,cl
	jnz	dmpplp			; Jif more nibbles to do
	mov	al,";"			; Print a semicolon
	call	outprt
	pop	dx			; Restore environment
	pop	cx
	pop	bx
	popf
	mov	ss,[sssave]
	assume	ss:nothing
	mov	sp,[spsave]
	mov	ax,[axsave]
	ret

hdmpprn		endp


;-----------------------------------------------------------------------
; ldmpprn -- Dump AX to prn device literally
;
; Entry: AX = value to dump to prn
;
; Exit:  None
;
; Alters:  None
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

ldmpprn		proc	near

	mov	[axsave],ax		; Save environment
	mov	[sssave],ss
	mov	[spsave],sp
	mov	ax,cs
	mov	ss,ax			; Set up stack
	assume	ss:MOUSE
	mov	sp,offset MOUSE:mystack
	mov	ax,[axsave]		; Get value to print
	pushf				; Save rest of envionment
	push	dx
	push	ax
	mov	al,ah
	call	outprt			; Print high byte
	pop	ax
	call	outprt			; Print low byte
	pop	dx			; Recover environment
	popf
	mov	ss,[sssave]
	assume	ss:nothing
	mov	sp,[spsave]
	mov	ax,[axsave]
	ret

ldmpprn		endp

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

;-----------------------------------------------------------------------
; outprt -- Send byte in AL to prn
;
; Entry: AL = value to dump to prn
;
; Exit:  None
;
; Alters:  None
;-----------------------------------------------------------------------

outprt	proc	near

	push	dx			; Save DX
	xor	dx,dx
	mov	ah,dh
	inc	[fInMouseCode]		; Indicate we're leaving
	int	17h			; Print AL
	dec	[fInMouseCode]		; Indicate we're executing
	pop	dx			; Recover DX
	ret

outprt	endp

endif	; DEBUG

code	ends

	end
