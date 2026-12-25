       page    ,132
;-----------------------------Module-Header-----------------------------;
; Module Name:	INTERUPT.ASM
;
; Interrupt time routines that must be located in the locked Data
;  segment.
;
;-----------------------------------------------------------------------;

	title	Mouse - Interrupt Time Handling

	.xlist
	include cmacros.inc
	include mouse.inc
	.list

	.lall

page
sBegin	Data

externB mouse_flags			;Various flags.
externD bios_proc			;Old interrupt handler.
externB fBallpoint			;Ballpoint presence flag.
externD event_proc			;Windows event procedure address.

globalB 	OldStatus,0		;Previous button status.
globalB 	RawButtonStatus,0	;Raw button status.

globalB 	HorzSensNum,10		;Value from 0-20 for sensitivity.
globalB 	VertSensNum,10		;Value from 0-20 for sensitivity.
.errnz	(VertSensNum-HorzSensNum) NE 1	;Keep these together!

globalB 	PrimaryMask,  00000010b	;Primary button mask.
globalB 	SecondaryMask,00000001b ;Secondary button mask.
.errnz (SecondaryMask-PrimaryMask) NE 1 ;Keep these together!

globalW 	HorzRawCounts,0 	;Raw mickey counts in X.
globalW 	VertRawCounts,0 	;Raw mickey counts in Y.
globalW 	XRemainder,0		;Remainders from scaling.
globalW 	YRemainder,0		;...
globalW 	XScale,SENS_SCALAR	;Sensitivity scaling factors.
globalW 	YScale,SENS_SCALAR	;...
;globalW 	YRatioRemainder,0	;For Y mickey/pixel scaling.
globalW 	RotationAngle,0 	;Current rotation angle.
globalW 	SineAngle,0		;Sine of rotation angle * DENOMINATOR.
globalW 	CosineAngle,DENOMINATOR ;Cosine of rotation angle * DENOMINATOR.
globalW 	denominator,DENOMINATOR ;Denominator for calculations.
globalW 	XRotateRem,0		;Remainder from calculating X rotated.
globalW 	YRotateRem,0		;Remainder from calculating Y rotated.

globalB 	fClickLockEnabled,0	;Clicklock enabled flag.
globalB 	ClickLockMask,00001100b ;Mask giving Clicklock buttons.
globalB 	ClickLockState,0	;State of clicklock.
globalB 	Language,LG_ENGLISH	;Current language.

globalB 	CurveSize,CURVE_3_COUNTS	;Counts in active curve.
globalB 	ActiveCurve,DEFAULT_CURVE	;Curve that is active.
globalW 	CountTablePtr,CurrentCountTable+MAX_COUNTS*DEFAULT_CURVE
						;Pointer to active count table.
globalW 	AccelTablePtr,CurrentAccelTable+MAX_COUNTS*DEFAULT_CURVE
						;Pointer to active acceleration table.

globalB 	afCurveNameChanged,00001111b	;User hasn't altered any names yet.

sEnd	Data

page
sBegin	Code

public		DefaultArrays, DefaultCurveCounts
public		DefaultCountTable, DefaultAccelTable

; ACCELERATION CURVES
;
; These are the default arrays. Note that it must have the same structure as
;	the active arrays that are defined later on. These are defined in
;	the code segment so that they will not be locked into memory.

DefaultArrays	LABEL	BYTE		; Start of default data.

;-----------------------------------------------------------------------------
; Acceleration curve counts array. This array has one byte for each curve
;	giving the number of counts for the curve.
;-----------------------------------------------------------------------------

DefaultCurveCounts	LABEL	BYTE	; Start of default curve counts.

		db	CURVE_0_COUNTS	; Counts in Curve 0.
		db	CURVE_1_COUNTS	; Counts in Curve 1.
		db	CURVE_2_COUNTS	; Counts in Curve 2.
		db	CURVE_3_COUNTS	; Counts in Curve 3.

.ERRNZ	($ - DefaultCurveCounts) - SIZE_COUNTS

IF2					; Pass 2 of assembler.
.ERRNZ	($ - DefaultCountTable)		; Count table has to follow immediately.
ENDIF					; Pass 2 of assembler.

;-----------------------------------------------------------------------------
; Mouse counts index table. This array has MAX_COUNTS entries for each curve.
;	Each byte represents a raw mickey count. The counts must be arranged
;	in ascending order for each curve. When we get a raw mickey count, the
;	table is scanned until we find the table value which is greater than
;	the mickey count. We the use the position within the count table as the
;	index into the acceleration table to get the scale factor for the mouse
;	count.
;-----------------------------------------------------------------------------

DefaultCountTable	LABEL	BYTE	; Start of default count tables.

DefaultCount0		LABEL	BYTE	; Start of counts for first curve.

	db	1, 5, 7, 9, 11, 37, 39, 41, 43

CURVE_0_COUNTS	EQU	$-DefaultCount0	; Get number of counts in this curve.

	db	MAX_COUNTS - CURVE_0_COUNTS dup (127)

DefaultCount1		LABEL	BYTE	; Start of counts for second curve.

	db	1, 9, 12, 15, 18, 21, 24, 27, 30, 33, 37, 41, 46

CURVE_1_COUNTS	EQU	$-DefaultCount1	; Get number of counts in this curve.

	db	MAX_COUNTS - CURVE_1_COUNTS dup (127)

DefaultCount2		LABEL	BYTE	; Start of counts for third curve.

	db	 1,  2,  3,  4,  5,  7,  9, 11, 13, 16, 19
	db	22, 25, 28, 31, 35, 39, 43, 48, 53, 60

CURVE_2_COUNTS	EQU	$-DefaultCount2	; Get number of counts in this curve.

	db	MAX_COUNTS - CURVE_2_COUNTS dup (127)

DefaultCount3		LABEL	BYTE	; Start of counts for fourth curve.

	db	1

CURVE_3_COUNTS	EQU	$-DefaultCount3	; Get number of counts in this curve.

	db	MAX_COUNTS - CURVE_3_COUNTS dup (127)

.ERRNZ	($-DefaultCountTable) - SIZE_COUNT_TABLE

IF2					; Pass 2 of assembler.
.ERRNZ	($ - DefaultAccelTable)		; Make sure acceleration table follows.
ENDIF					; Pass 2 of assembler.


;-----------------------------------------------------------------------------
; Acceleration curves table. This array has MAX_COUNTS entries for each curve.
;	Each entry gives a scale factor to multiply the mickey counts by.
; Note that all scale factors in this table have been multiplied by
;	ACCEL_SCALAR, so the mickey counts have to be divided by ACCEL_SCALAR
;	after scaling.
;-----------------------------------------------------------------------------

DefaultAccelTable	LABEL	BYTE	; Start of default acceleration tables.

DefaultAccel0		LABEL	BYTE	; Start of factors for first curve.

	db	16, 20, 24, 28, 32, 36, 40, 44, 48
	db	MAX_COUNTS - ($-DefaultAccel0) dup (ACCEL_SCALAR)

DefaultAccel1		LABEL	BYTE	; Start of factors for second curve.

	db	16, 20, 24, 28, 32, 36, 40, 44, 48, 52, 56, 60, 64
	db	MAX_COUNTS - ($-DefaultAccel1) dup (ACCEL_SCALAR)

DefaultAccel2		LABEL	BYTE	; Start of factors for third curve.

	db	16, 20, 24, 28, 32, 36, 40, 44, 48, 52, 56
	db	60, 64, 68, 72, 76, 80, 84, 88, 92, 96
	db	MAX_COUNTS - ($-DefaultAccel2) dup (ACCEL_SCALAR)

DefaultAccel3		LABEL	BYTE	; Start of factors for fourth curve.

	db	16
	db	MAX_COUNTS - ($-DefaultAccel3) dup (ACCEL_SCALAR)

.ERRNZ	($-DefaultAccelTable) - SIZE_ACCEL_TABLE
.ERRNZ	($-DefaultArrays) - SIZE_ACCEL_CURVES

sEnd	Code

page
sBegin	Data

public		CurrentArrays, CurrentCurveCounts, CurrentNamesTable
public		CurrentCountTable, CurrentAccelTable, IniPath, IniPathSize

IniPathSize	DB	?		;Size of path.
IniPath		LABEL	BYTE
	db	INI_PATH_SIZE dup (?)	;Path to MOUSE.INI

.ERRNZ	(IniPath-IniPathSize)-1		;Make sure they are adjacent!

CurrentArrays	LABEL	BYTE		;Start of current acceleration arrays.

CurrentCurveCounts	LABEL	BYTE	;Start of current curve counts.
	db	SIZE_COUNTS dup (?)

CurrentCountTable	LABEL	BYTE	;Start of current count tables.
	db	SIZE_COUNT_TABLE dup (?)

CurrentAccelTable	LABEL	BYTE	;Start of current accel tables.
	db	SIZE_ACCEL_TABLE dup (?)

.ERRNZ	($-CurrentArrays) - SIZE_ACCEL_CURVES	;Keep them together.

CurrentNamesTable	LABEL	BYTE	;Start of current names table.
	db	SIZE_CURVE_NAMES dup (?)

page
;--------------------------Interrupt-Routine----------------------------;
;
; InterruptHandler - Common Interrupt Handler
;
; This is a common interrupt handler. It will save registers, call the
;  mouse specific handler to get the mouse data, perform any EOIs,
;  call the Window's event procedure, restore registers, and leave.
;
; Entry:
;	CS = Data
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	All
; Registers Destroyed:
;	None
; Calls:
;	device_int
;	MapButtons
;	ScaleMouseCounts
;	Windows event procedure
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Data
	assumes ds,nothing
	assumes es,nothing
	assumes ss,nothing

	public	InterruptHandler

InterruptHandler	PROC	FAR

; NOTE!!! Only AX can be changed before calling device_int in case this
;  is a notification from an INT 33h mouse.

	test	[mouse_flags],MF_I33_NOTIFY	; Is this notification from
	jnz	ih_call_device			;  INT 33h?
	test	[mouse_flags],MF_CALL_PREVIOUS	; Determine if the previous
	jz	@F				;  handler should be called.

	pushf				; Make it look like an interrupt.
	call	[bios_proc]		; Call previous handler.
	test	[mouse_flags],MF_DATA	; Did we get data from this?
	jnz	@F			; Yes, process it.
	iret				; No, bail out.
@@:
	push	ax			; Save all regsiters.
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	bp
	push	ds
	push	es

ih_call_device:
IFDEF	WIN20
	mov	ax,cs			; Set up addressability.
ELSE	;NOT WIN20
	mov	ax,_DATA		; Set up addressability.
ENDIF	;NOT WIN20

	mov	ds,ax
	assumes ds,Data

	call	device_int		; Call mouse specific handler.

	test	[mouse_flags],MF_CHAIN_INT	;Determine if the previous
	jz	ih_our_int			; handler should be called.
	and	[mouse_flags],NOT MF_CHAIN_INT	;Clear flag for next time.

	pushf				;Make it look like an interrupt.
	call	[bios_proc]		;Call previous handler.
	jmp	ih_exit			;Not our int, bail out now.

ih_our_int:
	xchg	ax,dx			; Save status and full packet flag.
	mov	al,[mouse_flags]	; Determine if EOI(s) are needed and
	test	al,MF_NO_EOI		;  perform them if necessary.
	jnz	ih_report_event 	;  ...
	test	al,MF_ON_SLAVEPIC	;  ...
	mov	al,EOI			;  ...
	jz	@F			;  ...
	out	ACK_SLAVE_PORT,al	;  ...
@@:					;  ...
	out	ACK_PORT,al		;  ...

ih_report_event:
	xchg	ax,dx			; Status back in AX.
	or	ah,ah			; Do we have a full packet?
	jnz	ih_leave		; Nope, leave.

; At this point, we have the following values:
;	AX		00000000 0000??LR
;	BX		delta X
;	CX		delta Y
;	[OldStatus]	000000LR
;
;  where ?? indicates possible button statuses for a Ballpoint.

	mov	[RawButtonStatus],al	;Save raw button status.
	add	[HorzRawCounts],bx	;Update raw mickey counters.
	add	[VertRawCounts],cx	;...

	cmp	[fBallpoint],ah 	;On a Ballpoint?
	jz	@F			;Nope, skip Ballpoint stuff.

	call	RotateMouseCounts	;Rotate counts received from mouse.
	call	DoClickLock		;Perform clicklock if active.

@@:
	call	MapButtons		;Map buttons into LR status only.
	mov	ah,al			;Save copy of current status.
	xchg	al,[OldStatus]		;Get old and save current as old.
	shl	al,1			;Combine new and old statuses to
	shl	al,1			; form an index into the state
	or	al,ah			; table.
	cbw				; ...
	xchg	ax,bx			; ...
	mov	bl,StateXlate[bx]	;BX=Windows status.
	xchg	ax,bx			;AX=Windows button status.

	push	ax
	call	ScaleMouseCounts
	pop	ax

.errnz	SF_MOVEMENT-00000001b

	mov	di,bx			; Determine if any motion occurred.
	or	di,cx			; ...
	neg	di			; C clear only if no motion (DI=0).
	adc	ax,ax			; AX=complete Windows status.
	jz	ih_leave		; If Z, nothing happened!

	mov	dx,NUMBER_BUTTONS	; Set DX for call to event procedure.
	xor	si,si			; Set SI and DI to 0 so we're
	xor	di,di			;  compatible with Pen Windows.
	sti
	call	[event_proc]		; Notify Windows.

ih_leave:
	test	[mouse_flags],MF_I33_NOTIFY	; If from INT 33h, just
	jnz	ih_far_return			;  return.

ih_exit:
	pop	es			; Restore registers and leave.
	pop	ds
	pop	bp
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax

ih_return:
	iret

ih_far_return:
	ret

InterruptHandler	ENDP

;-----------------------------------------------------------------------;
; StateXlate
;
;	StateXlate is used to translate the current and previous
;	 button state information into the values required by
;	 Windows.  It is indexed as follows:
;
;	    pB1 pB2 cB1 cB2
;
;	     |	 |   |	 |
;	     |	 |   |	  --- 1 if button 1 is	down, 0 if button 1 is	up
;	     |	 |   |
;	     |	 |    ------- 1 if button 2 is	down, 0 if button 2 is	up
;	     |	 |
;	     |	  ----------- 1 if button 1 was down, 0 if button 1 was up
;	     |
;	      --------------- 1 if button 2 was down, 0 if button 2 was up
;
;-----------------------------------------------------------------------;

StateXlate	LABEL	BYTE

	db	0			shr 1
	db	(SF_B2_DOWN)		shr 1
	db	(SF_B1_DOWN)		shr 1
	db	(SF_B1_DOWN+SF_B2_DOWN) shr 1

	db	(SF_B2_UP)		shr 1
	db	0			shr 1
	db	(SF_B2_UP+SF_B1_DOWN)	shr 1
	db	(SF_B1_DOWN)		shr 1

	db	(SF_B1_UP)		shr 1
	db	(SF_B2_DOWN+SF_B1_UP)	shr 1
	db	0			shr 1
	db	(SF_B2_DOWN)		shr 1

	db	(SF_B1_UP+SF_B2_UP)	shr 1
	db	(SF_B1_UP)		shr 1
	db	(SF_B2_UP)		shr 1
	db	0			shr 1

.errnz	NUMBER_BUTTONS-2	;Won't work unless a two button mouse

;--------------------------Private Routine----------------------------;
;
; RotateMouseCounts - Rotate counts received from a Ballpoint.
;
; This procedure will rotate the counts received from a Ballpoint based
;  on the current angle of rotation.
;
; The basic formula is:
;
;	  dx_rotated = dx * cos(angle) - dy * sin(angle)
;	  dy_rotated = dx * sin(angle) + dy * cos(angle)
;
; The sine and cosine values are stored as a fraction, so we use:
;
;	       dx * cos_numerator(angle)     dy * sin_numerator(angle)
; dx_rotated = -------------------------  -  ------------------------
;		    cos_denominator		  sin_denominator
;
;  and similarly for y. Since cos_denominator and sin_denominator are
;  the same, we can reduce this expression to
;
;	       dx * cos_numerator(angle) - dy * sin_numerator(angle)
; dx_rotated = -----------------------------------------------------
;				denominator
;
; Since the division above leaves a remainder, and the typical values
;  for dx and dy are small (often 1 and 0), we need to save the
;  remainder and add it in before the division, giving us
;
;	       (dx * cos_numerator(angle) - dy * sin_numerator(angle)) + rem
; dx_rotated = -------------------------------------------------------------
;				denominator
;
; Entry:
;	BX = X counts received from Ballpoint
;	CX = Y counts received from Ballpoint
; Returns:
;	BX = rotated X counts
;	CX = rotated Y counts
; Error Returns:
;	None
; Registers Preserved:
;	AX
; Registers Destroyed:
;	DX, SI, DI, BP, ES
; Calls:
;	None
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Data
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

	public	RotateMouseCounts

RotateMouseCounts	proc	near

	push	ax			;Save register.

	mov	si,[SineAngle]		;Get sine and cosine numerators.
	mov	di,[CosineAngle]	;...

	push	cx			;Save unrotated Y counts.
	mov	ax,bx			;Calculate dx*cosine(angle).
	imul	di			;...
	xchg	ax,cx			;BP:CX=dx*cosine(angle).
	mov	bp,dx			;...
	imul	si			;Calculate dy*sine(angle).
	sub	cx,ax			;BP:CX=dx*cos - dy*sin.
	sbb	bp,dx			;...
	mov	ax,[XRotateRem] 	;Get previous remainder and add it
	cwd				; in before the division.
	add	ax,cx			;DX:AX=(dx*cos - dy*sin) + rem.
	adc	dx,bp			;...
	idiv	[denominator]		;AX=X counts after rotation.
	mov	[XRotateRem],dx 	;Save remainder for next time.
	xchg	ax,bx			;BX=X counts after rotation.

	imul	si			;Calculate dx*sine(angle).
	xchg	ax,cx			;BP:CX=dx*sine(angle).
	mov	bp,dx			;...
	pop	ax			;Calculate dy*cosine(angle).
	imul	di			;...
	add	cx,ax			;BP:CX=dx*sin + dy*cos.
	adc	bp,dx			;...
	mov	ax,[YRotateRem] 	;Get previous remainder and add it
	cwd				; in before the division.
	add	ax,cx			;DX:AX=(dx*sin + dy*cos) + rem.
	adc	dx,bp			;...
	idiv	[denominator]		;AX=Y counts after rotation.
	mov	[YRotateRem],dx 	;Save remainder for next time.
	xchg	ax,cx			;CX=Y counts after rotation.

	pop	ax			;Restore register.
	ret

RotateMouseCounts	endp

;--------------------------Private Routine----------------------------;
;
; ScaleMouseCounts - Scale counts received from mouse.
;
; This procedure will scale the mouse counts based on the current
;  sensitivity and acceleration curve.
;
; Entry:
;	BX = X counts received from mouse
;	CX = Y counts received from mouse
; Returns:
;	BX = scaled X counts
;	CX = scaled Y counts
; Error Returns:
;	None
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX, DX, SI, DI, ES
; Calls:
;	GetAccelFactor
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Data
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

	public	ScaleMouseCounts

ScaleMouseCounts	proc	near

	push	cx			;Save Y counts.
	call	GetAccelFactor		;CX=acceleration factor to use.
	xchg	ax,bx			;Start scaling X motion.
	imul	cx			;By acceleration factor.
	imul	[XScale]		;By horizontal sensitivity.
	mov	di,dx			;Add in previous remainder.
	xchg	ax,bx			; ...
	mov	ax,[XRemainder] 	; ...
	cwd				; ...
	add	ax,bx			; ...
	adc	dx,di			; ...
	mov	si,SENS_SCALAR*ACCEL_SCALAR	;Adjust based on scalars for
	idiv	si				; accleration and sensitivity.
	mov	[XRemainder],dx 	;Save remainder for next time.
	xchg	ax,bx			;BX=scaled X motion.

	pop	ax			;Get Y counts from mouse.
	imul	cx			;Scale by acceleration factor.
	imul	[YScale]		;By vertical sensitivity.
	mov	di,dx			;Add in previous remainder.
	xchg	ax,cx			;...
	mov	ax,[YRemainder] 	;...
	cwd				;...
	add	ax,cx			;...
	adc	dx,di			;...
	idiv	si			;Adjust based on scalars.
	mov	[YRemainder],dx 	;Save remainder for next time.

; This code was put in to make the mouse move like it did under DOS. However,
;	it is more important that under Windows, the mouse moves the same as
;	it did using the Windows driver. Therefore, this code should no
;	longer be used.
;
;	mov	cx,2			;Want to divide by 2.
;	add	ax,[YRatioRemainder]	;Add in previous remainder.
;	cwd				;Divide by 2.
;	idiv	cx			;...
;	mov	[YRatioRemainder],dx	;Save remainder for next time.

	xchg	ax,cx			;CX=scaled Y motion.
	ret

ScaleMouseCounts	endp

;--------------------------Private Routine----------------------------;
;
; GetAccelFactor - Determine scaling to use based on mouse counts
;
; This procedure will return the acceleration factor to use based
;  on the given mouse counts.
;
; Entry:
;	BX = X counts received from mouse
;	CX = Y counts received from mouse
; Returns:
;	CX = acceleration factor to use
; Error Returns:
;	None
; Registers Preserved:
;	BX, SI
; Registers Destroyed:
;	AX, CX, DX, DI, ES
; Calls:
;	None
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Data
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

	public	GetAccelFactor

GetAccelFactor	proc	near

	mov	ax,bx
	cwd				; Take the abs value of first count.
	xor	ax,dx			; ...
	sub	ax,dx			; ...
	xchg	ax,cx			; Save abs value away, get second count.
	cwd				; Take the abs value of second count.
	xor	ax,dx			; ...
	sub	ax,dx			; ...
	cmp	ax,cx			; Get the larger of the two abs values.
	jae	@F			; ...
	xchg	ax,cx			; ...

@@:
	mov	di,[CountTablePtr]	; Get start of active count table.
	xor	cx,cx			; CX=size of active count table.
	mov	cl,[CurveSize]		; ...
	inc	di			; Ignore first count in table.
	dec	cx			; One less because ignored first count.
	jz	gaf_calc_index		; Only 1 count - all done.
	push	ds			; ES needs to address Data because of
	pop	es			;  the scasb being done.
	assumes es,Data 		;  ...

gaf_loop:
	scasb				; Is value less than table entry?
	jb	gaf_calc_index		; Yes, we've got it!
	loop	gaf_loop		; Nope, go try next one.

gaf_calc_index:
	sub	cl,[CurveSize]		; Determine the proper index into table.
	not	cl			; CH is 0.
	mov	di,cx			; Get proper index.
	add	di,[AccelTablePtr]	; Point at byte within accel table.
	mov	cl,_DATA:[di]		; Get acceleration factor.
	ret

GetAccelFactor	ENDP

;--------------------------Private Routine----------------------------;
;
; DoClickLock - Perform clicklock functionality.
;
; This procedure will determine if clicklock should be activated or
;  deactivated, and will set the button status to show a primary button
;  down if it is active.
;
; Entry:
;	AL = Button status in form 00002413 (1=Left, 3=Right, 2 and 4=extra)
; Returns:
;	AL = Button status with primary button pushed if clicklock active
; Error Returns:
;	None
; Registers Preserved:
;	None
; Registers Destroyed:
;	DX
; Calls:
;	None
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Data
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

	public	DoClickLock

DoClickLock	proc	near

	cmp	[fClickLockEnabled],0	;Is clicklock enabled?
	jz	dcl_leave		;Nope, do nothing.

.errnz	(STATE_ACTIVE NE 10000000b)	;We assume it is in sign bit.

	mov	dl,[ClickLockState]	;Get clicklock state.
	or	al,al			;Any buttons pressed?
	jnz	dcl_button_pressed	;Yes, check for clicklock on/off.
	and	dl,NOT STATE_WAITING	;Nope, show that we are no longer
	jmp	short dcl_check		; waiting for buttons to be released
					; and check if primary button should
					; be pressed.

dcl_button_pressed:			;One or more buttons are pressed.
	test	dl,STATE_WAITING	;If waiting for buttons to be released,
	jnz	dcl_check		; clicklock cannot change state!
	or	dl,dl			;If clicklock is active, deactivate
	js	dcl_toggle_state	; it.

	mov	dh,al			;DH has copy of button status.
	not	dh			;If all clicklock buttons aren't down,
	test	dh,[ClickLockMask]	; clicklock does not change state!
	jnz	dcl_check		; ...

dcl_toggle_state:
	xor	dl,STATE_WAITING+STATE_ACTIVE
					;Show that buttons must be released
					; before clicklock can toggle again
					; and toggle the state.

dcl_check:
	or	dl,dl			;Check current state.
	jg	dcl_all_up		;If clicklock is inactive and we are
					; waiting, show all buttons as up!
	jns	dcl_save_state		;We aren't waiting - if clicklock is
					; inactive, just leave.
	mov	al,[PrimaryMask]	;Show primary down, secondary up.
	jmp	short dcl_save_state	;Leave.

dcl_all_up:
	xor	al,al			;Show no buttons down.

dcl_save_state:
	mov	[ClickLockState],dl	;Save clicklock state.

dcl_leave:
	ret

DoClickLock	endp

;--------------------------Private Routine----------------------------;
;
; MapButtons - Map multiple buttons into 2
;
; This procedure will map the button status into the
;  standard left and right button status.
;
; Entry:
;	AL = Button status in form 00002413 (1=Left, 3=Right, 2 and 4=extra)
; Returns:
;	AL = Button status in form 000000LR
; Error Returns:
;	None
; Registers Preserved:
;	None
; Registers Destroyed:
;	AH
; Calls:
;	None
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Data
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

	public	MapButtons

MapButtons	proc	near

	mov	ah,al			;Get copy of button status.
	xor	al,al			;Will build result in AL.
	test	ah,[PrimaryMask]	;Primary button down?
	jz	@F			;Nope, check secondary.
	or	al,00000010b		;Yes, show left button down.
@@:
	test	ah,[SecondaryMask]	;Secondary button down?
	jz	@F			;Nope, all done
	or	al,00000001b		;Yes, show right button down.
@@:
	ret

MapButtons	endp

;--------------------------Interrupt-Routine----------------------------;
;
; device_int - Mouse Specific Interrupt Handler
;
; The mouse specific interrupt code will follow.  It will be copied
; into the reserved area as initialization time, and executed from
; here.
;
; Entry:
;	DS = Data
;	CS = Data
; Returns:
;	AX = status
;	BX = delta X
;	CX = delta Y
; Error Returns:
;	None
; Registers Preserved:
;	None
; Registers Destroyed:
;	All
; Calls:
;	none
; WARNING:
;	Unused memory from device_int will be freed.  Therefore device
;	int must be the last thing allocated in the Data segment
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Data
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

	public	device_int
	public	WriteBuffer

device_int	proc	near

; INITIALIZATION TIME VARIABLES
;
; These variables are only valid until the interrupt handler
;	for the mouse that is found is copied over them!

globalB InitDevType,0			;Device type chosen.
globalB InitPortNum,0			;Port number chosen.
globalB	port_number,0			;Port number mouse found on.

WriteBuffer	DB	'SERIAL1XXXXXX'	;Make sure big enough for any MouseType

INIT_VAR_SIZE	EQU	($-device_int)

; Reserve space for the specific interrupt handler

	db	(MAX_INT_SIZE-INIT_VAR_SIZE) dup (?)

device_int	endp

sEnd	Data

end
