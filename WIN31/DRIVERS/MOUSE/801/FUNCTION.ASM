       page    ,132
;-----------------------------Module-Header-----------------------------;
; Module Name:	FUNCTION.ASM
;
; SPAG specific functionality
;
; Copyright (c) 1987, 1988, 1989  Microsoft Corporation
;
; Exported Functions:
;
; Public Functions:
;
; Public Data:
;
; General Description:
;
; This module contains the exported function that is used to support
;  acceleration scaling and the Ballpoint.
;
;-----------------------------------------------------------------------;

	title	Mouse - SPAG Function Module

	.xlist
	include cmacros.inc
	include mouse.inc
	.list

	.lall

sBegin	Data

externB mouse_type			;Type of mouse (Inport, Serial, etc).
externB fBallpoint			;Ballpoint presence flag.
externB RawButtonStatus 		;Unmapped button status.
externW HorzRawCounts			;Horizontal raw mickey counts.
externW VertRawCounts			;Vertical raw mickey counts.
externW RotationAngle			;Current rotation angle.
externW SineAngle			;Sine of rotation angle.
externW CosineAngle			;Cosine of rotation angle.
externW XRotateRem			;Remainder from calculating rotated X.
externW YRotateRem			;Remainder from calculating rotated Y.
externB PrimaryMask			;Primary button mask.
externB SecondaryMask			;Secondary button mask.
externB fClickLockEnabled		;Clicklock enabled flag.
externB ClickLockMask			;Clicklock button mask.
externB ClickLockState			;Clicklock state.
externB HorzSensNum			;Value from 0-20 for horizontal sens.
externB VertSensNum			;Value from 0-20 for vertical sens.
externW XScale				;Horizontal scaling factor.
externW YScale				;Vertical scaling factor.
externB Language			;Current language.
externB CurrentArrays			;Current acceleration curves.
externB CurrentCurveCounts		;Counts in current curves.
externB CurrentCountTable		;Current counts array.
externB CurrentAccelTable		;Current scaling array.
externB CurrentNamesTable		;Curve names.
externB ActiveCurve			;Active curve number.
externB CurveSize			;Counts in active curve.
externW CountTablePtr			;Pointer to active count array.
externW AccelTablePtr			;Pointer to active scaling array.
externB afCurveNameChanged		;Which curve names user has altered.
externB	IniPath				;Path to MOUSE.INI.
externB	IniPathSize			;Length of INI path.

sEnd	Data
page

sBegin	Code
assumes cs,Code

externB InternationalCurveNames 	;Default names in various languages.
externB DefaultArrays			;Default acceleration arrays.

; The following is the call table for each of the defined bits.

GetSetCallTable LABEL	WORD

	dw	HandleDeviceType
	dw	HandleRawButton
	dw	HandleRawMickey
	dw	HandleVersion
	dw	HandleAngle
	dw	HandleMasks
	dw	HandleClickLock
	dw	HandleSensitivity
	dw	HandleLanguage
	dw	HandleCurveData
	dw	HandleCurveNames
	dw	HandleCurve
	dw	HandleDefaultCurves
	dw	HandleIniPath

.errnz	(MD_HIGHEST_VALID shr (($-GetSetCallTable) / 2)) NE 1

;--------------------------Exported-Routine-----------------------------;
; int GetSetMouseInfo(lp_mouse_data, lParams);
;
; SPAG specific information is read or written.
;
; Entry:
;	None
; Returns:
;	AX = 0
; Error Returns:
;	AX = Error code
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	Function specific handlers.
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

cProc	GetSetMouseData,<FAR,PUBLIC,WIN,PASCAL>,<si,di>

	parmD	lp_mouse_data		;Pointer to structure to pass info in.
	parmD	lParams 		;Bit map indicating functions to do.

cBegin

	push	es				;Save just in case.

	mov	cx,ERROR_MD_INVALID_FUNCTION	;Assume error.
	mov	ax,seg_lParams			;No bits should be set in
	or	ax,ax				; high word.
	jnz	gsmd_leave			; ...
	mov	ax,off_lParams			;Make sure no bits are set
	cmp	ax,MD_HIGHEST_VALID shl 1	; beyond last valid bit.
	jae	gsmd_leave			; ...

	xor	cx,cx				;Assume no error.
	mov	dx,cx				;Assume we are doing a set.
	mov	bx,CodeOFFSET GetSetCallTable	;Point at start of table.

.errnz	MD_SET - 0001h				;We assume it is in low bit.

	shr	ax,1				;Are we doing a GET or SET?
	jc	@F				;Doing a SET - assumed right.
	inc	dx				;Set DX to offset within
	inc	dx				; function for GETs.
@@:
	cld					;Always moving forwards.

; Loop until we either encounter an error or until we have executed all of
;  the desired functions. Throughout the loop, the following registers are
;  defined:
;
;	AX	Remaining bits in lParams - low bit is next function to do
;	BX	Points at address within GetSetCallTable of next function
;	CX	Error code. Will be 0 until an error occurs.
;	DX	Offset to be called within each function, based on whether
;		 a GET or a SET is to be done.
;	ES:DI	Points at structure passed in by caller.

gsmd_loop:
	or	ax,ax			;Any more functions to perform?
	jz	gsmd_leave		;No, time to leave.
	shr	ax,1			;Should we perform this function?
	jnc	gsmd_next_function	;No, go try the next one.

	push	ax			;Save registers we need.
	push	bx			;...
	push	dx			;...
	les	di,lp_mouse_data	;Point at caller's structure.
	mov	ax,_TEXT:[bx]		;Get address of function to call.
	add	ax,dx			;Update by offset into function.
	call	ax			;Call the function.
	pop	dx			;Restore registers.
	pop	bx			;...
	pop	ax			;...

gsmd_next_function:
	inc	bx			;Point at next entry in call table.
	inc	bx			;...
	jcxz	gsmd_loop		;Continue until an error occurs.

.errnz	ERROR_MD_BIT_INDEX NE 00FFh	;We assume it is in low byte.

	sub	bx,CodeOFFSET GetSetCallTable	;Determine index for error.
	shr	bx,1				;...
	mov	cl,bl				;...

gsmd_leave:				;CX has error code.
	xchg	ax,cx			;Place error in AX for return.
	pop	es

cEnd

;--------------------------Private-Routine-----------------------------;
; HandleIniPath
;
; This function will return, in the buffer pointed at by lpIniPath, a
;  byte giving the length of the path and the path to the MOUSE.INI
;  file.
;
; This is a read only function.
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleIniPath, ReadIniPath

if2
.errnz	(ReadIniPath-HandleIniPath) NE 2
endif

HandleIniPath	proc	near

	jmp	short ErrorReadOnly	;Handle a SET request.

ReadIniPath:
	les	di,es:[di].lpIniPath	;Point at caller's INI buffer.
	mov	si,DataOFFSET IniPathSize;Point at our INI path.
	lodsb				;Get length of path.
	cmp	al,es:[di]		;Make sure caller's buffer is large
	ja	ErrorInvalidParm	;  enough.
	stosb				;Save length of INI path.

@@:
	lodsb				;Get next byte of path.
	stosb				;Save it.
	or	al,al			;Reached end?
	jnz	@B			;Nope, keep copying.
	ret
	
HandleIniPath	endp

;--------------------------Private-Routine-----------------------------;
; HandleDeviceType
;
; This function will return, in bDeviceType, information about the
;  device in the format:
;
;	DT_MODEL will contain a number indicating the type of mouse
;		0 none
;		1 bus
;		2 serial
;		3 inport
;		4 ps/2
;		5 hp
;	DT_BALLPOINT will be set if device is actually a Ballpoint
;
; This is a read only function.
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleDeviceType, ReadDeviceType

if2
.errnz	(ReadDeviceType-HandleDeviceType) NE 2
endif

HandleDeviceType	proc	near

	jmp	short ErrorReadOnly	;Handle a SET request.

ReadDeviceType:
	mov	al,[mouse_type] 	;Get type of mouse.
	cmp	[fBallpoint],cl 	;Are we really a Ballpoint?
	jz	@F			;No, all done.
	or	al,DT_BALLPOINT 	;Yes, indicate that we are.
@@:
	mov	es:[di].bDeviceType,al	;Return value back to caller.
	ret

HandleDeviceType	endp

;--------------------------Private-Routine-----------------------------;
; HandleRawButton
;
; This function will return, in bRawButtons, the current status of
;  the buttons, disregarding any possible mapping of the buttons.
;  The format of the button status is
;	00002413    where 1, 2, 3, and 4 represent the appropriate buttons
;		    and are set if the button is currently pressed. For
;		    mice, only 1 and 3 will ever be set, with 1 being the
;		    left mouse button and 3 being the right mouse button.
;
; This is a read only function.
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleRawButton, ReadRawButton

if2
.errnz	(ReadRawButton-HandleRawButton) NE 2
endif

HandleRawButton 	proc	near

	jmp	short ErrorReadOnly	;Handle a SET request.

ReadRawButton:
	mov	al,[RawButtonStatus]	;Get raw button status and return
	mov	es:[di].bRawButtons,al	; it to caller.
	ret

HandleRawButton 	endp

;--------------------------Private-Routine-----------------------------;
; HandleRawMickey
;
; This function returns, in wHorzRawMickey and wVertRawMickey, signed
;  integers giving the number of counts the mouse was moved since the
;  last time this function was called, disregarding any rotation that
;  may be defined.
;
; This is a read only function.
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleRawMickey, ReadRawMickey

if2
.errnz	(ReadRawMickey-HandleRawMickey) NE 2
endif

HandleRawMickey 	proc	near

	jmp	short ErrorReadOnly	;Handle a SET request.

ReadRawMickey:
	cli					;Critical section.
	mov	ax,cx				;Get raw horizontal counts,
	xchg	ax,[HorzRawCounts]		; set it to zero, and return
	mov	es:[di].wHorzRawMickey,ax	; it back to caller.
	mov	ax,cx				;Get raw vertical counts,
	xchg	ax,[VertRawCounts]		; set it to zero, and return
	mov	es:[di].wVertRawMickey,ax	; it back to caller.
	sti					;End of critical section.
	ret

HandleRawMickey 	endp

;--------------------------Private-Routine-----------------------------;
; HandleVersion
;
; This function will return, in wVersion, the current version number of
;  the driver. The high nibble will contain the major version number and
;  the low nibble will contain the minor version number.
;
; This is a read only function.
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleVersion, ReadVersion

if2
.errnz	(ReadVersion-HandleVersion) NE 2
endif

HandleVersion		proc	near

	jmp	short ErrorReadOnly	;Handle a SET request.

ReadVersion:
	mov	ax,MOUSE_VERSION	;Get version number.
	mov	es:[di].wVersion,ax	;Pass it back to caller.
	ret

HandleVersion		endp

;--------------------------Private-Routine-----------------------------;
; Error Routines
;
; These routines will set the error code to the appropriate value.
;
; Entry:
;	None
; Returns:
;	CH	Appropriate error code
; Error Returns:
;	None
; Registers Preserved:
;	All
; Registers Destroyed:
;	None
; Calls:
;	None
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	ErrorReadOnly, ErrorInvalidParm

ErrorReadOnly	proc	near

	mov	ch,HIGH ERROR_MD_READONLY	;Set error code.
	ret					;Return to caller.

ErrorReadOnly	endp

ErrorInvalidParm	proc	near

	mov	ch,HIGH ERROR_MD_INVALID_PARM	;Set error code.
	ret					;Return to caller.

ErrorInvalidParm	endp

;--------------------------Private-Routine-----------------------------;
; ErrorIfNotBallpoint
;
; This function will set the error code appropriately and return to our
;  caller's caller if we do not have a Ballpoint device.
;
; Entry:
;	CX=0
;	Top 2 words on stack are our caller's return address and our
;	 caller's caller's return address.
; Returns:
;	None
; Error Returns:
;	CH=ERROR_MD_NOT_BALLPOINT
; Registers Preserved:
;	All but AX
; Registers Destroyed:
;	AX
; Calls:
;	None
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	ErrorIfNotBallpoint

ErrorIfNotBallpoint	proc	near

	cmp	[fBallpoint],cl 	;Are we on a Ballpoint?
	jnz	einb_leave		;Yes, leave with no error.

	pop	ax			;Throw away our caller's return addr.
	mov	ch,HIGH ERROR_MD_NOT_BALLPOINT

einb_leave:				;CH set correcly.
	ret				;To our caller or our caller's caller.

ErrorIfNotBallpoint	endp

;--------------------------Private-Routine-----------------------------;
; HandleAngle
;
; This function will get or set the current rotation angle using wAngle.
;  The rotation angle is a signed integer giving the rotation angle
;  from the internal device orientation.
;
; This is a Ballpoint only function.
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleAngle, ReadAngle, WriteAngle

if2
.errnz	(ReadAngle-HandleAngle) NE 2
endif

HandleAngle		proc	near

	jmp	short WriteAngle	;Handle a SET request.

ReadAngle:
	call	ErrorIfNotBallpoint	;Leave with error if no Ballpoint.
	mov	ax,[RotationAngle]	;Get current angle and pass it back
	mov	es:[di].wAngle,ax	; to our caller.
	ret

WriteAngle:
	call	ErrorIfNotBallpoint	;Leave with error if no Ballpoint.
	mov	ax,es:[di].wAngle	;Get angle passed in.
	jmp	CalculateSineCosine	;Calculate values to use during an
					; interrupt.
HandleAngle		endp

;--------------------------Private-Routine-----------------------------;
; HandleMasks
;
; This function will get or set the primary and secondary button masks,
;  using bPrimaryMask and bSecondaryMask. The button masks will have
;  the same format as that returned by HandleRawButton.
;  If used with a mouse, only buttons 1 and 3 are defined.
;
; Each button mask must have at least 1 bit set, they must be exclusive
;  of each other, and they must leave at least one button undefined
;  for ClickLock functionality.
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleMasks, ReadMasks, WriteMasks

if2
.errnz	(ReadMasks-HandleMasks) NE 2
endif

HandleMasks		proc	near

	jmp	short WriteMasks	;Handle a SET request.

ReadMasks:
.errnz	(bSecondaryMask-bPrimaryMask) NE 1	;We assume they're together.

	mov	ax,wptr [PrimaryMask]		;Get primary and secondary
	mov	wptr es:[di].bPrimaryMask,ax	; masks and pass them back.
	ret

WriteMasks:
	mov	ax,wptr es:[di].bPrimaryMask	;AX=new button masks.
	mov	dl,[fBallpoint] 		;DL=Ballpoint presence flag.

	mov	bx,NOT ((BALLPT_BUTTON_MASK shl 8)+BALLPT_BUTTON_MASK)
	cmp	dl,cl
	jnz	@F
	mov	bx,NOT ((MOUSE_BUTTON_MASK shl 8)+MOUSE_BUTTON_MASK)
@@:
	test	ax,bx			;Make sure only defined bits are set.
	jnz	ErrorInvalidParm	;Error if undefined bit set.

	cmp	al,cl			;Make sure each mask has at least 1
	je	hm_zero_error		; bit set.
	cmp	ah,cl			; ...
	je	hm_zero_error		; ...
	test	al,ah			;Make sure that they don't overlap.
	jnz	hm_overlap_error	;...

	cmp	dl,cl			;If not a Ballpoint, no clicklock
	jz	hm_set_new_masks	; is defined, so skip next test.
	mov	bx,ax			;Get button mask for clicklock.
	or	bl,bh			; ...
	xor	bl,BALLPT_BUTTON_MASK	; ...
	cmp	[fClickLockEnabled],cl	;If clicklock is disabled, all the
	jz	hm_set_clicklock_mask	; buttons can be used.
	or	bl,bl			;Clicklock is enabled, so make sure
	jz	hm_no_free_button_error ; at least 1 button is free.

hm_set_clicklock_mask:
	cli				;Make sure masks are changed as unit.
	mov	[ClickLockMask],bl	;Save clicklock mask.


hm_set_new_masks:
	mov	wptr [PrimaryMask],ax	;Save button masks.
	sti				;In case we disabled interrupts.
	ret

hm_zero_error:
	mov	ch,HIGH ERROR_MD_ZERO_MASK
	ret

hm_overlap_error:
	mov	ch,HIGH ERROR_MD_MASKS_OVERLAP
	ret

hm_no_free_button_error:
hcl_no_free_button_error:
	mov	ch,HIGH ERROR_MD_NO_FREE_BUTTON
	ret

HandleMasks		endp

;--------------------------Private-Routine-----------------------------;
; HandleClickLock
;
; This function will get or set the clicklock active flag, using
;  fClickLock. A value of zero deactivates clicklock; any other value
;  activates it. When clicklock is active, pressing all the buttons not
;  defined as either primary or secondary will cause the driver to
;  report that the primary button as being pressed until the buttons
;  are pressed again. When clicklock is inactive, pressing the undefined
;  button will have no effect.
;
; This is a Ballpoint only function.
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleClickLock, ReadClickLock, WriteClickLock

if2
.errnz	(ReadClickLock-HandleClickLock) NE 2
endif

HandleClickLock		proc	near

	jmp	short WriteClickLock	;Handle a SET request.

ReadClickLock:
	call	ErrorIfNotBallpoint	;Leave with error if no Ballpoint.
	mov	al,[fClickLockEnabled]	;Get clicklock active flag and pass
	mov	es:[di].fClickLock,al	; it back to caller.
	ret

WriteClickLock:
	call	ErrorIfNotBallpoint	;Leave with error if no Ballpoint.
	mov	al,es:[di].fClickLock	;Get new clicklock active flag.
	or	al,al			;If clicklock is being disabled, no
	jz	hcl_set_clicklock	; errors are possible.
	cmp	[ClickLockMask],cl	;Make sure that a clicklock button is
	jz	hcl_no_free_button_error; defined!

hcl_set_clicklock:
	cli				;Critical section.
	mov	[fClickLockEnabled],al	;Update clicklock enabled flag.
	mov	[ClickLockState],cl	;Clear clicklock state.
	sti				;End of critical section.
	ret

HandleClickLock		endp

;--------------------------Private-Routine-----------------------------;
; HandleSensitivity
;
; This function will get or set the current horizontal and vertical
;  sensitivities, using bHorzSensitivity and bVertSensitivity. The
;  valid values are in the range 0-20, with the following meanings
;  being attached to them:
;	0	Mouse stops moving! Maybe shouldn't allow this?
;	1	1/32 normal
;	2	1/16 normal
;	3	1/8  normal
;	4	2/8  normal
;	5	3/8  normal
;	6	4/8  normal
;	7	5/8  normal
;	8	6/8  normal
;	9	7/8  normal
;	10	normal (default value)
;	11	5/4  normal
;	12	6/4  normal
;	13	7/4  normal
;	14	8/4  normal
;	15	9/4  normal
;	16	10/4 normal
;	17	11/4 normal
;	18	12/4 normal
;	19	13/4 normal
;	20	14/4 normal
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleSensitivity, ReadSensitivity, WriteSensitivity

if2
.errnz	(ReadSensitivity-HandleSensitivity) NE 2
endif

HandleSensitivity	proc	near

	jmp	short WriteSensitivity	;Handle a SET request.

.errnz	(bVertSensitivity-bHorzSensitivity) NE 1

ReadSensitivity:
	mov	ax,wptr [HorzSensNum]			;Get sensitivities.
	mov	wptr es:[di].bHorzSensitivity,ax	;Pass them back.
	ret

WriteSensitivity:
	mov	ax,wptr es:[di].bHorzSensitivity

	call	NormalizeSensitivity	;Get horizonal scale factor.
	mov	dx,bx			;Save it.
	xchg	al,ah
	call	NormalizeSensitivity	;Get vertical scale factor.
	xchg	al,ah
	cli				;Start critial section.
	mov	wptr [HorzSensNum],ax	;Save values passed in.
	mov	[YScale],bx		;Set vertical scale factor.
	mov	[XScale],dx		;Set horizontal scale factor.
	sti				;End critical section.
	ret

HandleSensitivity	endp

;--------------------------Private-Routine-----------------------------;
; HandleLanguage
;
; This function will get or set the language that the default curve
;  names will be reported in, using bLanguage. The following values
;  are defined:
;	0	English
;	1	French
;	2	Dutch
;	3	German
;	4	Swedish
;	5	Finnish
;	6	Spanish
;	7	Portuguese
;	8	Italian
;
; Currently, only English curve names will be supported, but the language
;  number will still be set properly.
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleLanguage, ReadLanguage, WriteLanguage

if2
.errnz	(ReadLanguage-HandleLanguage) NE 2
endif

HandleLanguage		proc	near

	jmp	short WriteLanguage	;Handle a SET request.

ReadLanguage:
	mov	al,[Language]		;Get current language and pass it
	mov	es:[di].bLanguage,al	; back to the caller.
	ret

WriteLanguage:
	mov	al,es:[di].bLanguage	;Get language passed in.
	cmp	al,LG_MAXIMUM		;Error if out of range!
	ja	hl_invalid_parm

	cmp	[Language],al		;If language hasn't changed, do
	je	hl_leave		; nothing.

	mov	[Language],al		;Set current language.

	mov	bl,SIZE_CURVE_NAMES	;Get index of curve names in this
	mul	bl			; language.
	add	ax,CodeOFFSET InternationalCurveNames

	xchg	ax,si				;CS:SI points at defaults.
	mov	di,DataOFFSET CurrentNamesTable ;ES:DI points at current
	push	ds				; curve names.
	pop	es
	assumes es,Data

	mov	al,[afCurveNameChanged] ;Get names that user has altered.
	mov	bx,MAX_NAME_LEN 	;Get length of each curve.

hl_copy_curve_names:
	shr	al,1			;Did this curve name change?
	jnc	hl_next_curve		;Yes, don't copy default name over.

	mov	cx,bx			;Get length to copy.
	rep	movs bptr es:[di],cs:[si]
	jmp	short hl_copy_next

hl_next_curve:
	add	si,bx			;Point at next positions.
	add	di,bx			;...

hl_copy_next:
	or	al,al			;Any curve names left to copy?
	jnz	hl_copy_curve_names	;Yes, copy them.

hl_leave:
	ret

hl_invalid_parm:
	jmp	ErrorInvalidParm

HandleLanguage		endp

;--------------------------Private-Routine-----------------------------;
; HandleCurveData
;
; This function will get or set the current acceleration curves, using
;  the pointer given in lpCurveData. This pointer must point to a buffer
;  with the following structure:
;	4 bytes giving the number of elements in each curve
;	4 arrays of 32 bytes giving the count values for the curves
;	4 arrays of 32 bytes giving the acceleration values to use. These
;	    must be multiplied by 16, as they will be divided by 16 later.
;
;  The minimum number of counts in a curve is 1, and the maximum is 32.
;  The elements in the count arrays must be in ascending order.
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleCurveData, ReadCurveData, WriteCurveData

if2
.errnz	(ReadCurveData-HandleCurveData) NE 2
endif

HandleCurveData 	proc	near

	jmp	short WriteCurveData	;Handle a SET request.

ReadCurveData:
	les	di,es:[di].lpCurveData	;Point at caller's buffer.
	mov	si,DataOFFSET CurrentArrays
	mov	cx,SIZE_ACCEL_CURVES	;Get size to move.
	rep	movsb			;Copy curves to caller's buffer.
	ret

WriteCurveData:
	push	ds			;Set up addressability from ES.
	lds	si,es:[di].lpCurveData	;DS:SI points at caller's buffer.
	pop	es			;...
	assumes es,Data 		;...
	assumes ds,nothing		;...

	mov	bx,cx			;Index=0.

wcd_loop:
	push	si			;Save registers.
	push	bx			;...
	call	CheckCurveCounts	;...
	pop	bx			;Restore registers.
	pop	si			;...
	jcxz	@F			;Continue while no errors.

	push	es			;Restore DS.
	pop	ds			;...
	assumes ds,Data 		;...
	ret				;Leave with error.

@@:
	assumes ds,nothing
	inc	bx			;Index=Index+1.
	cmp	bl,NUM_CURVES		;Have we checked all the curves yet?
	jb	wcd_loop		;Nope, continue checking.

; No errors. Make caller's curves the active ones.

	mov	di,DataOFFSET CurrentArrays
	mov	cx,SIZE_ACCEL_CURVES
	cli				;Start of critical section.
	rep	movsb			;Copy curves in.
	push	es			;Restore DS.
	pop	ds			;...
	assumes ds,Data 		;...
	mov	al,[ActiveCurve]	;Keep active curve the same.
	jmp	UpdateCurveVariables	;Procedure will enable interrupts.

HandleCurveData 	endp

;--------------------------Private-Routine-----------------------------;
; CheckCurveCounts
;
; This function will check to make sure that the number of counts in
;  the given curve is within range and that the count array is in
;  ascending order.
;
; Entry:
;	BX	Index giving curve to check (0-3)
;	CX	0
;	DS:SI	Points at caller's acceleration curve data
; Returns:
;	CX	0
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,SI
; Calls:
;	None
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,nothing
	assumes es,Data

	public	CheckCurveCounts

CheckCurveCounts	proc	near

	xchg	ax,cx			;Clear AX.
	mov	cl,5			;For calculating offset of count array.
	mov	al,[si][bx]		;Get counts in this curve.
	dec	ax
	cmp	al,MAX_COUNTS		;Make sure number of counts is
	jae	ccc_error_curve_size	; within range.
	shl	bx,cl			;Get offset of start of count array.
	add	bl,SIZE_COUNTS		;...
	xchg	ax,cx			;Set up CX for upcoming loop.
	jcxz	ccc_leave		;Only 1 count in curve - must be OK.

	add	si,bx			;DS:SI points at count array.
	lodsb				;Prime loop.

ccc_check_ascending:
	mov	ah,al			;Save last count checked.
	lodsb				;Get next count from table.
	cmp	al,ah			;Are the counts ascending?
	jb	ccc_error_not_ascending ;Nope, generate an error.
	loop	ccc_check_ascending	;Check all entries.

ccc_leave:
	ret				;Return CX=0, no error.

ccc_error_curve_size:
	mov	ch,HIGH ERROR_MD_CURVE_SIZE
	ret

ccc_error_not_ascending:
	mov	ch,HIGH ERROR_MD_COUNTS_NOT_ASCENDING
	ret

CheckCurveCounts	endp

;--------------------------Private-Routine-----------------------------;
; HandleCurveNames
;
; This function will get or set the current curve names, using the
;  pointer given in lpszCurveNames. This must point at a buffer with
;  the following structure:
;	4 arrays of 16 bytes, giving the curve names
;
; Note that all 16 bytes of a curve name are valid; these are not
;  null-terminated strings!
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data
	assumes es,nothing

	public	HandleCurveNames, ReadCurveNames, WriteCurveNames

if2
.errnz	(ReadCurveNames-HandleCurveNames) NE 2
endif

HandleCurveNames	proc	near

	jmp	short WriteCurveNames	;Handle a SET request.

ReadCurveNames:
	les	di,es:[di].lpszCurveNames	;Point at caller's buffer.
	mov	si,DataOFFSET CurrentNamesTable ;Point at curve names.
	mov	cl,SIZE_CURVE_NAMES		;Get size to move.
	rep	movsb				;Copy names to caller's buffer.
	ret

WriteCurveNames:
	push	ds				;Set up ES addressability.
	lds	si,es:[di].lpszCurveNames	;Points at caller's buffer.
	pop	es				;...
	assumes es,Data 			;...
	assumes ds,nothing			;...

	mov	al,[Language]		;Get current language.
	mov	cl,SIZE_CURVE_NAMES	;Get size to move.
	mul	cl			;AX=offset into default names array.
	add	ax,CodeOFFSET InternationalCurveNames

	mov	di,DataOFFSET CurrentNamesTable ;Point at curve names.
	rep	movsb				;Get new curve names.

	push	es			;Restore DS.
	pop	ds			;...
	assumes ds,Data 		;...

	xchg	ax,si				;CS:SI points at defaults.
	mov	di,DataOFFSET CurrentNamesTable ;ES:DI points at current.

	mov	bl,0001b		;Starting with curve 0.
	xor	ax,ax			;Assume all curve names have changed.

hcn_check_names:
	mov	cl,MAX_NAME_LEN 	;Get length of curve name.
	repe	cmps bptr cs:[si],es:[di]
	jne	hcn_check_next

	or	al,bl			;Show curve name still default.

hcn_check_next:
	add	si,cx			;Skip to next curve name.
	add	di,cx			;...
	shl	bl,1			;Move to next curve.
	cmp	bl,10000b		;Have we done all curves?
	jne	hcn_check_names 	;Nope, keep going.

	mov	[afCurveNameChanged],al ;Show which curve names have changed.
	xor	cx,cx			;Show no error.
	ret

HandleCurveNames	endp

;--------------------------Private-Routine-----------------------------;
; HandleCurve
;
; This function will get or set the current active acceleration curve,
;  using bActiveCurve. This value will be a number in the range 0-3.
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleCurve, ReadCurve, WriteCurve

if2
.errnz	(ReadCurve-HandleCurve) NE 2
endif

HandleCurve		proc	near

	jmp	short WriteCurve	;Handle a SET request.

ReadCurve:
	mov	al,[ActiveCurve]	;Get active curve number.
	mov	es:[di].bActiveCurve,al ;Pass it back to caller.
	ret

WriteCurve:
	mov	al,es:[di].bActiveCurve ;Get new active curve number.
	cmp	al,NUM_CURVES		;Make sure number is in range.
	jae	hc_invalid_parm 	;...

	cli				;No interrupts while updating!
	jmp	short UpdateCurveVariables

hc_invalid_parm:
	jmp	ErrorInvalidParm	;Generate error.

HandleCurve		endp

;--------------------------Private-Routine-----------------------------;
; HandleDefaultsCurves
;
; This function will get the default acceleration curves, using
;  the pointer given in lpCurveData, and the default curve names, using
;  the pointer given in lpszCurveNames.
;
; lpCurveData must point to a buffer with the following structure:
;	4 bytes giving the number of elements in each curve
;	4 arrays of 32 bytes giving the count values for the curves
;	4 arrays of 32 bytes giving the acceleration values to use. These
;	    must be multiplied by 16, as they will be divided by 16 later.
;
; lpszCurveNames must point at a buffer with the following structure:
;	4 arrays of 16 bytes, giving the curve names
;
; Entry:
;	CX	0
;	ES:DI	Points at MOUSE_DATA structure
; Returns:
;	CX	0
;	ES:DI	Appropriate fields are either filled in or were used to
;		 set the corresponding variables within the driver.
; Error Returns:
;	CH	Error code
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,DX,SI,DI,ES,FLAGS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	HandleDefaultCurves, ReadDefaultCurves, WriteDefaultCurves

if2
.errnz	(ReadDefaultCurves-HandleDefaultCurves) NE 2
endif

HandleDefaultCurves	proc	near

	jmp	short WriteDefaultCurves	;Handle a SET request.

ReadDefaultCurves:
	push	es			;Save pointer to MOUSE_DATA.
	push	di			;...

	les	di,es:[di].lpCurveData	;Point at caller's buffer.
	mov	si,CodeOFFSET DefaultArrays
	mov	cx,SIZE_ACCEL_CURVES	;Get size to move.
	rep	movs bptr es:[di],cs:[si];Copy curves to caller's buffer.

	pop	di			;Restore pointer to MOUSE_DATA.
	pop	es			;...

	mov	al,[Language]		;Get current language.
	mov	bl,SIZE_CURVE_NAMES	;Calculate offset into default names
	mul	bl			; array.
	add	ax,CodeOFFSET InternationalCurveNames
	xchg	ax,si

	les	di,es:[di].lpszCurveNames	;Point at caller's buffer.
	mov	cl,SIZE_CURVE_NAMES		;Get size to move.
	rep	movs bptr es:[di],cs:[si]	;Copy names to caller's buffer.
	ret

WriteDefaultCurves:
	jmp	ErrorReadOnly		;Can't SET default curves!

HandleDefaultCurves	endp

;--------------------------Private-Routine-----------------------------;
; UpdateCurveVariables
;
; This function will update the variables needed at interrupt time
;  to perform scaling with acceleration curves.
;
; Entry:
;	AL	Curve number to make active (0-3)
;	CX	0
;	Interrupts must be disabled!
; Returns:
;	CX	0
;	Interrupts enabled.
; Error Returns:
;	None
; Registers Preserved:
;	CX
; Registers Destroyed:
;	AX,BX,DX
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data
	assumes es,nothing

	public	UpdateCurveVariables

UpdateCurveVariables	proc	near

;	INTERRUPTS MUST BE DISABLED UPON ENTRY!!!

	mov	[ActiveCurve],al		;Set new active curve number.
	cbw					;AX=active curve number.
	xchg	ax,bx				;Index in BX.
	mov	al,MAX_COUNTS			;Get size of each array.
	mul	bl				;AX=offset of proper subarray.
	mov	dx,DataOFFSET CurrentAccelTable	;DX=base of scaling arrays.
	add	dx,ax				;DX=offset of scaling array.
	add	ax,DataOFFSET CurrentCountTable	;AX=offset of count array.
	mov	[CountTablePtr],ax		;Set pointers to count and
	mov	[AccelTablePtr],dx		; accleration arrays.
	mov	al,CurrentCurveCounts[bx]	;Set the size of the active
	mov	[CurveSize],al			; curve.
	sti					;Interrupts OK again.
	ret

UpdateCurveVariables	endp

;--------------------------Private-Routine-----------------------------;
; NormalizeSensitivity
;
; This function will return the scaling factor corresponding to the
;  value passed in. The value passed in is in the range 0-20, with the
;  corresponding scale factors of
;	   0, 1/32, 1/16, 1/8, 2/8, . . ., 7/8, 1, 5/4, 6/4, ..., 14/4
;
; Note that the values this function returns are multiplied by 256
;  and must be divided by 256 to get the correct value. This is
;  done so as to allow fractions to be returned.
;
; Entry:
;	AL	Value to be normalized
; Returns:
;	AL	Value in range 0-20
;	BX	Scale factor corresponding to value in AL
; Error Returns:
;	None
; Registers Preserved:
;	CX
; Registers Destroyed:
;	None
; Calls:
;	None
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	NormalizeSensitivity

NormalizeSensitivity	proc	near

	cmp	al,20			;Is value out of range?
	jbe	@F			;Nope, use the value given.
	mov	al,20			;Yes, bring it back into range.
@@:
	push	ax			;Save modified input value.
	push	cx

; This code will take advantage of the following relationship. The scale
;	factor is calculated from the INPUT value by
;
;	0 <= INPUT <= 2			INPUT << 3
;	3 <= INPUT <= 9			(INPUT - 2) << 5
;	10 <= INPUT <= 20		(INPUT - 6) << 6
;

	mov	cl,5			;Get a useful constant.
	mov	bl,2			;Get another useful constant.
	xor	ah,ah			;AX=input value.

	cmp	al,0Ah			;Is value between 10-20?
	jae	ns_quarters		;Yes, calculate quarters fraction.
	cmp	al,bl			;Is value between 3-9?
	ja	ns_eights		;Yes, calculate eights fraction.

; Value is between 0-2. We convert it to the appropriate fraction of 32.

	sub	cl,bl			;Set shift factor to 3.
	jmp	short ns_do_calc	;Go calculate fraction.

; Value is between 10-20. We convert it to the appropriate fraction of 4.

ns_quarters:
	inc	cx			;Set shift factor to 6.
	sub	al,cl			;Set base to INPUT-6.
	jmp	short ns_do_calc	;Go calculate fraction.

; Value is between 3-9. We convert it to the appropriate fraction of 8.

ns_eights:
	sub	al,bl			;Set base to INPUT-2.
					;Shift factor already 5.

; AX has the base value and CL has the shift factor. We now calculate the
;	appropriate scaling value (x256).

ns_do_calc:
	shl	ax,cl			;Calculate scaling value.
	xchg	ax,bx			;Put result in BX.
	pop	cx
	pop	ax			;Return input value in range.
	ret				;Return to caller.

NormalizeSensitivity	endp

;-----------------------------------------------------------------------;
; NegateTable - this table is used to determine, based on the quadrant we
;  are in, which of the sine or cosine or both to negate.
;  Bit 0 corresponds to the sine and bit 1 corresponds to the cosine, and
;  are set if their value is to be negated.

	public	NegateTable, SineTable

NegateTable	LABEL	BYTE
	db	00b			;Quadrant 0, no negations.
	db	10b			;Quadrant 1, negate cosine.
	db	11b			;Quadrant 2, negate both.
	db	01b			;Quadrant 3, negate sine.

;-----------------------------------------------------------------------;
; SineTable - this table is used to determine the sine of an angle
;  between 0 and 90 degrees. All entries in the table have been
;  multiplied by 255 and left at the nearest integer.

SineTable	LABEL	BYTE	;  Deg	Sine	 denominator  sin_numerator
				;------------------------------------------
	db	   0		;   0   0.0000000 * 255 =     0.00
	db	   4		;   1   0.0174524 * 255 =     4.45
	db	   9		;   2   0.0348995 * 255 =     8.90
	db	  13		;   3   0.0523360 * 255 =    13.35
	db	  18		;   4   0.0697566 * 255 =    17.79
	db	  22		;   5   0.0871558 * 255 =    22.22
	db	  27		;   6   0.1045286 * 255 =    26.65
	db	  31		;   7   0.1218695 * 255 =    31.08
	db	  35		;   8   0.1391733 * 255 =    35.49
	db	  40		;   9   0.1564346 * 255 =    39.89
	db	  44		;  10   0.1736484 * 255 =    44.28
	db	  49		;  11   0.1908092 * 255 =    48.66
	db	  53		;  12   0.2079119 * 255 =    53.02
	db	  57		;  13   0.2249513 * 255 =    57.36
	db	  62		;  14   0.2419222 * 255 =    61.69
	db	  66		;  15   0.2588193 * 255 =    66.00
	db	  70		;  16   0.2756377 * 255 =    70.29
	db	  75		;  17   0.2923720 * 255 =    74.55
	db	  79		;  18   0.3090173 * 255 =    78.80
	db	  83		;  19   0.3255685 * 255 =    83.02
	db	  87		;  20   0.3420205 * 255 =    87.22
	db	  91		;  21   0.3583683 * 255 =    91.38
	db	  96		;  22   0.3746070 * 255 =    95.52
	db	 100		;  23   0.3907316 * 255 =    99.64
	db	 104		;  24   0.4067371 * 255 =   103.72
	db	 108		;  25   0.4226187 * 255 =   107.77
	db	 112		;  26   0.4383716 * 255 =   111.78
	db	 116		;  27   0.4539910 * 255 =   115.77
	db	 120		;  28   0.4694721 * 255 =   119.72
	db	 124		;  29   0.4848101 * 255 =   123.63
	db	 128		;  30   0.5000005 * 255 =   127.50
	db	 131		;  31   0.5150386 * 255 =   131.33
	db	 135		;  32   0.5299198 * 255 =   135.13
	db	 139		;  33   0.5446396 * 255 =   138.88
	db	 143		;  34   0.5591935 * 255 =   142.59
	db	 146		;  35   0.5735770 * 255 =   146.26
	db	 150		;  36   0.5877858 * 255 =   149.89
	db	 153		;  37   0.6018156 * 255 =   153.46
	db	 157		;  38   0.6156621 * 255 =   156.99
	db	 160		;  39   0.6293210 * 255 =   160.48
	db	 164		;  40   0.6427882 * 255 =   163.91
	db	 167		;  41   0.6560597 * 255 =   167.30
	db	 171		;  42   0.6691312 * 255 =   170.63
	db	 174		;  43   0.6819990 * 255 =   173.91
	db	 177		;  44   0.6946590 * 255 =   177.14
	db	 180		;  45   0.7071074 * 255 =   180.31
	db	 183		;  46   0.7193404 * 255 =   183.43
	db	 186		;  47   0.7313543 * 255 =   186.50
	db	 190		;  48   0.7431455 * 255 =   189.50
	db	 192		;  49   0.7547102 * 255 =   192.45
	db	 195		;  50   0.7660451 * 255 =   195.34
	db	 198		;  51   0.7771466 * 255 =   198.17
	db	 201		;  52   0.7880114 * 255 =   200.94
	db	 204		;  53   0.7986362 * 255 =   203.65
	db	 206		;  54   0.8090176 * 255 =   206.30
	db	 209		;  55   0.8191527 * 255 =   208.88
	db	 211		;  56   0.8290382 * 255 =   211.40
	db	 214		;  57   0.8386712 * 255 =   213.86
	db	 216		;  58   0.8480487 * 255 =   216.25
	db	 219		;  59   0.8571679 * 255 =   218.58
	db	 221		;  60   0.8660260 * 255 =   220.84
	db	 223		;  61   0.8746203 * 255 =   223.03
	db	 225		;  62   0.8829482 * 255 =   225.15
	db	 227		;  63   0.8910071 * 255 =   227.21
	db	 229		;  64   0.8987946 * 255 =   229.19
	db	 231		;  65   0.9063083 * 255 =   231.11
	db	 233		;  66   0.9135460 * 255 =   232.95
	db	 235		;  67   0.9205054 * 255 =   234.73
	db	 236		;  68   0.9271844 * 255 =   236.43
	db	 238		;  69   0.9335809 * 255 =   238.06
	db	 240		;  70   0.9396931 * 255 =   239.62
	db	 241		;  71   0.9455190 * 255 =   241.11
	db	 243		;  72   0.9510570 * 255 =   242.52
	db	 244		;  73   0.9563052 * 255 =   243.86
	db	 245		;  74   0.9612621 * 255 =   245.12
	db	 246		;  75   0.9659262 * 255 =   246.31
	db	 247		;  76   0.9702961 * 255 =   247.43
	db	 248		;  77   0.9743704 * 255 =   248.46
	db	 249		;  78   0.9781479 * 255 =   249.43
	db	 250		;  79   0.9816275 * 255 =   250.32
	db	 251		;  80   0.9848080 * 255 =   251.13
	db	 252		;  81   0.9876886 * 255 =   251.86
	db	 253		;  82   0.9902683 * 255 =   252.52
	db	 253		;  83   0.9925464 * 255 =   253.10
	db	 254		;  84   0.9945221 * 255 =   253.60
	db	 254		;  85   0.9961948 * 255 =   254.03
	db	 254		;  86   0.9975642 * 255 =   254.38
	db	 255		;  87   0.9986296 * 255 =   254.65
	db	 255		;  88   0.9993909 * 255 =   254.84
	db	 255		;  89   0.9998477 * 255 =   254.96
	db	 255		;  90   1.0000000 * 255 =   255.00
.ERRNZ	 (($ - SineTable) - 91)

;--------------------------Private-Routine-----------------------------;
; CalculateSineCosine
;
; This function calculates the sine and cosine of the angle passed in.
;  These values will be used at interrupt time to rotate the counts
;  received from the mouse.
;
; The sine and cosine are calculated using the following relationships:
;
;	angle	 = angle passed in normalized to lie between 0-359
;	theta	 = remainder(angle / 90)
;	quadrant = integer  (angle / 90)
;
;	quadrant 0:	sine  (angle) =    sine(theta)
;			cosine(angle) =    sine(90 - theta)
;
;	quadrant 1:	sine  (angle) =    sine(90 - theta)
;			cosine(angle) =  - sine(theta)
;
;	quadrant 2:	sine  (angle) =  - sine(theta)
;			cosine(angle) =  - sine(90 - theta)
;
;	quadrant 3:	sine  (angle) =  - sine(90 - theta)
;			cosine(angle) =    sine(theta)
;
; Entry:
;	AX	Rotation angle
;	CX=0
; Returns:
;	CX=0
;	[RotationAngle] 	Input angle normalized to between 0-359
;	[SineAngle]		Sine of the input angle
;	[CosineAngle]		Cosine of the input angle
; Error Returns:
;	None
; Registers Preserved:
;	CX
; Registers Destroyed:
;	AX, BX, DX, SI, DI, ES
; Calls:
;	None
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

	public	CalculateSineCosine

CalculateSineCosine proc	near

	mov	bx,360			;Very useful constant!
	cwd				;Prepare to normalize.
	idiv	bx			;DX=angle between -359 and 359.
	xchg	ax,dx			;AX=normalized angle.
	or	ax,ax			;Map angle to lie between 0 and 359.
	jns	@F			;...
	add	ax,bx			;...
@@:
	mov	[RotationAngle],ax	;Save normalized angle of rotation.

	mov	bx,90			;Determine theta and quadrant.
	idiv	bl			;AH=theta, AL=quadrant.
	sub	bl,ah			;BX=90-theta.
	mov	cl,SineTable[bx]	;CX=sine(90-theta).
	mov	bl,ah			;BX=theta.
	mov	bl,SineTable[bx]	;BX=sine(theta).
	cbw				;AX=quadrant.
	xchg	ax,bx			;AX=sine(theta), BX=quadrant.

	test	bl,1			;If we're in quadrant 1 or 3, we have
	jz	@F			; to switch the sine(theta) and
	xchg	ax,cx			; the sine(90-theta).
@@:
	mov	bl,NegateTable[bx]	;Get bit mask indicating what to negate.
	shr	bl,1			;Negate the sine(angle) if necessary.
	jnc	@F			;...
	neg	ax			;...
@@:
	shr	bl,1			;Negate the cosine(angle) if
	jnc	@F			; necessary.
	neg	cx			; ...
@@:
	cli				;Critical section.
	mov	[SineAngle],ax		;Update interrupt time variables.
	mov	[CosineAngle],cx	;...
	xor	cx,cx			;Set CX=0 for return.
	mov	[XRotateRem],cx 	;Clear rotation remainders.
	mov	[YRotateRem],cx 	;...
	sti				;End of critical section.
	ret

CalculateSineCosine endp

sEnd	Code
end
