;
; I N C L U D E S
;

	include equates.inc
	include structs.inc
	include macros.inc

	include mousevar.inc
	include init.inc
	include function.inc
	include	newfunc.inc

code	segment	byte public 'CODE'

;
; P U B L I C S	  THE FLAGS FOR THESE PUBLICS NEED TO BE SET!!!
;

ife	IBM
	public	SetSwitch, set_mask_over, set_int_rate
	public	set_PS2_port, ParseInteger, set_dbl_sped
	public	set_lang_num, PS_BadSwitch, set_ser_port
	public	scan_switch, Parse0to100Num, set_bus_port, set_InPort
	public	set_orient, set_sen_vert, set_sen_horz, set_sensitiv
	public	set_narc, set_curve, set_nar_swt
	public	set_no_sprite_video7
	public	set_drag_key

ifndef	V820
	public	set_msx_flag
endif	; NOT V820

if	Intl
	public	ParseLang, plGet
else	; NOT Intl
	public	set_lang_num
endif	; NOT Intl

ifdef	V820
	public	PS_NotSupported
else	; NOT V820
	public	set_EMM
	public	set_HiMem
endif	; NOT V820

ifdef	DEBUG
	public	ParseSwitch
endif	; DEBUG

endif	; NOT IBM

;
; C O D E
;

ife	IBM
;****************************************************************************
;scan_switch -	parse the ascii string at [SI] and save switch values
;
;   Input:  DS:SI = string pointer
;	    CL = count of characters in the string for DOS1
;	    string is CR or LF terminated for DOS2
;
;   Output: CF = 1 if error in syntax else:
;		ZF = 0 if OFF parsed
;		ah = 0 if no switches seen
;		al > 0 if a port switch was seen(/I, /C, /B)
;

if	sysdrv
	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing
else	; NOT sysdrv
	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing
endif	; NOT sysdrv

scan_switch	proc	near		; Check for switches

	xor	ah,ah

sc_sw1:
	lodsb				; Get next character
	cmp	al,"/" 			; Check for "/"
	jz	found_slash		; Branch if "/" found

if	comdrv
	and	al,0dfh 		; Convert lower to upper case
	cmp	al,"O"
	jnz	dec_count
	dec	cl			; Decrement remaining character count
	jz	sseol			; Quit if no more characters
	lodsb
	and	al,0dfh
	cmp	al,"F"
	jnz	dec_count
	dec	cl			; Decrement remaining character count
	jz	sseol			; Quit if no more characters
	lodsb
	and	al,0dfh
	cmp	al,"F"
	jne	dec_count
	inc	[fSwitchFound]		; Indicate at least one switch found
	mov	[off_swt],al		; User requested mouse be unloaded

dec_count:
	dec	cl			; Decrement remaining character count
	jnz	sc_sw1			; Branch if more characters
else	; NOT comdrv
	cmp	al,LF			; Check for linefeed
	jz	sseol			; ETX if linefeed found
	cmp	al,CR			; Check for carriage return
	jnz	sc_sw1			; ETX if carriage return found
endif	; NOT comdrv

sseol:
	xor	al,al			; Indicate no port switches seen
	cmp	[fSwitchFound],al	; Any command lines switches?
	je	ssExit			; No, exit

;
; Make sure the switches make sense
;

	cmp	[bad_swt],al
	jne	ssBadSwitch		; Error in syntax of switch
	mov	dl,al			; For use as a zero

ifdef	V820
	cmp	[SearchMouseType],FindAllMice ; Mouse port switch set?
	je	@F			;  No - skip
	inc	ax			; Indicate port switch set

@@:
else	; NOT V820
;
;  Count number of port switches set
;

	inc	ax
	cmp	[SerPortNum],dl
	je	@F
	inc	ax			; Serial port switch set

@@:
	cmp	[BusPortNum],dl
	je	@F
	inc	ax			; Bus port switch set

@@:
	cmp	[InPortNum],dl
	je	@F
	inc	ax			; Inport switch set

@@:
	cmp	[fPS2],dl
	je	@F
	inc	ax			; PS/2 port switch set

@@:
	dec	al
	jz	@F			; No port switch specified
	dec	al
	jnz	ssBadSwitch		; More than one port switch specified
	inc	ax			; Indicate port switch specified

@@:
endif	; NOT V820

	cmp	[off_swt],dl		; GOOD SWITCHES, return "OFF" flag

ssExit:
	ret				; No more characters

ssBadSwitch:
	stc
	ret

;
; Found a slash, parse the characters following
;

found_slash:
	call	ParseSwitch		; Parse the switch, set parm variables

if	comdrv
	sub	cl,bh			; Subtract off chars read in ParseSwitch
	jmp	short dec_count		; Next switch
else	; NOT comdrv
	jmp	short sc_sw1		; Next switch
endif	; NOT comdrv

scan_switch	endp

;-----------------------------------------------------------------------
; SetSwitch -- make the switch settings take effect
;
; Entry:  [???_swt] values have been set by Scan_Switch
;	  [fMouseInstalled] must be valid
;
; Exit:   switch settings made effective
;
; Alters: ax,bx,cx,dx,si,es
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetSwitchProc	proc	near

;
; First time install
;
;-----------------------------------------------------------------------
; The mouse driver is not already installed, so int 33 is not yet available.
; Values must be set obsequiously.
;-----------------------------------------------------------------------
;
; MSX - Only valid for original installation of driver
;

SS_FirstTimeInstall:
ifndef	V820
	mov	al,[msx_swt]		; Only pay attention to /x if this is
					; the first time the driver is called
	mov	[fmsx],al		; for installation (store off of CS).
endif	; NOT V820

;
; Set double speed threshold, horizontal and vertical sensitivity
;

	mov	al,[hor_swt]
	and	al,[vrt_swt]
	and	al,[dbl_swt]		; Have any of these switches changed
	cmp	al,-1			; from -1?
	je	SSFI_CheckIntRateSwitch	; No, skip
					; Yes, update sensitivity values
	xor	ch,ch			; Zero high bytes
	mov	dh,ch
	mov	bh,ch
	mov	dl,[ThrSclNum]		; Load low bytes of words
	mov	bl,[x_scale_num]
	mov	cl,[y_scale_num]
	call	SetMseSpeed		; Set the mouse speed

;
; Set Interrupt rate if switch set
;

SSFI_CheckIntRateSwitch:
	mov	bl,[int_swt]
	or	bl,bl
	js	SSCheckOrientationSwitch ; Jif high bit is set
	xor	bh,bh			; Clear high byte of rate
	call	SetMseRate		; Set mouse interrupt rate

;
; Set Orientation switch if set
;

SSCheckOrientationSwitch:

	cmp	[ori_swt],FALSE		; Was /O switch used?
	je	SSDone			;  No, check next switch
	jmp	CalculateSinCos		; Set orientation

SSDone:
	ret

;-----------------------------------------------------------------------
;  SetSwitch procedure actual E N T R Y   P O I N T
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetSwitch:
	xor	ax,ax			; AL = FALSE
	cmp	[fMouseInstalled],al	; Is a mouse driver already installed?
	je	SS_FirstTimeInstall	; No - skip

;-----------------------------------------------------------------------
; A mouse driver is already installed on int 33.  Pass value to it via
; int 33, using either specific functions or Function 46, ChangeLoaded
; Parameters subfunctions
;-----------------------------------------------------------------------

	cmp	[ori_swt],al		; Was /O switch used?
	je	@F			;  No, check next switch
	mov	al,48			; Get current settings
	xor	cx,cx
	int	33h
	mov	bx,[RotationAngle]
	mov	al,48			; Function 48, SetGetOrientation
					; (AH = 0 from above)
	int	33h

@@:
	cmp	[but_swt],FALSE		; Was /K switch used?
	je	SS_CheckOverideSwitch	;  No, check next switch
	xor	cx,cx
	mov	ax,48			; Func 48, Set/Get BallPoint settings
	int	33h			; Get current Ballpoint settings
	mov	cx,[BallPointButtonMask] ; ch = PrimaryMask, cl = SecondaryMask
	mov	dl,[DragKey]
	mov	ax,48			; Func 48, Set/Get BallPoint settings
	int	33h			; Set new Ballpoint settings

SS_CheckOverideSwitch:
;
; Set the default cursor masks override switch via int 33
;

	cmp	[mask_override],FALSE	; Was /m switch used?
	je	@F			; No - skip
	mov	bl,[msk_swt]		; Set by /m
	mov	ax,(1 SHL 8) OR 46	; ChangeLoadedParameters sub-func 1
					; SetMaskOverrideSwitch
	int	33h

;
; Set the narcotic mouse cursor update delay time via int 33
;

@@:
	mov	bl,[nar_swt]		; Set >= 0 by /n
	or	bl,bl
	js	@F			; Jif high bit set
	mov	ax,(2 SHL 8) OR 46	; ChangeLoadedParameters, sub-func 2
					; SetNarcoticMouseSwitch
	int	33h

;
; Get the existing sensitivity and double speed thresholds
;

@@:
	mov	al,[hor_swt]
	and	al,[vrt_swt]
	and	al,[dbl_swt]		; Have any of these switches changed
	cmp	al,-1			; from -1?
	je	SS_CheckIntRateSwitch	; No, skip
					; Yes, get loaded sensitivity values
	mov	ax,27			; and update with switch values
	int	33h
	mov	al,-1
	cmp	[hor_swt],al		; Has horizontal changed
	je	@F			; Jif No
	mov	bl,[hor_swt]		; Save new horizontal

@@:
	cmp	[vrt_swt],al		; Has vertical changed
	je	@F			; Jif No
	mov	cl,[vrt_swt]		; Save new vertical

@@:
	cmp	[dbl_swt],al		; Has double changed
	je	@F			; Jif No
	mov	dl,[dbl_swt]		; Save new double

@@:
	mov	al,26
					; (AH still 0 from previous call)
	int	33h			; Set new sensitivity values	
	
;
; Interrupt rate
;

SS_CheckIntRateSwitch:
	mov	bl,[int_swt]		; Get interrupt rate
	or	bl,bl
	js	SS_SetLanguage		; Jif high bit set
	xor	bh,bh
	mov	ax,28			; Set mouse interrupt rate
	int	33h	

;
; Set Language switch value
;

SS_SetLanguage:

if	Intl
	mov	bx,[Language]
	mov	ax,34			; Set language for messages
	int	33h

;
; Copy the acceleration curve names in the appropriate language from the
;	strings in the initialization section to the already installed driver.
;

	mov	si,cs			; ES = Code Segment
	mov	es,si
	assume	es:MOUSE
	mov	al,NUM_CURVES * MAX_NAME_LEN ; (AH still 0 from previous call)
	mul	[Language]
	add	ax,offset MOUSE:CurveNames	; AX points to curve names
	mov	si,ax			; ES:SI points to curve names
	mov	ax,(0 shl 8) OR 46	; ChangeLoadedParameters, 
					;  Sub-function 0, SetAccelCurveNames
	mov	bx,1			; Change default and active curve names
	int	33h
endif	; Intl

;
; If /P switch was used, set the active curve number
;

	mov	bl,[pro_swt]		; Get curver number
	or	bl,bl
	jz	@F
	xor	bh,bh
	mov	ax,45			; SetGetActiveCurveNumber
	int	33h

@@:
	ret

SetSwitchProc	endp

;-----------------------------------------------------------------------
; ParseSwitch	-   parse a switch and set appropriate flag/value
; 
; Entry:  SI	=   ptr to character beyond slash
;
; Exit:   SI =    ptr to first character beyond switch
;	  BH =    count of characters read from [SI](at least one)
;		(BH valid for comdrv only)
;
;	  The appropriate switch variable is modified
;
; Alters: AX, SI, BX
;-----------------------------------------------------------------------

ParseSwitch	PROC	NEAR

if	sysdrv
	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing
else	; NOT sysdrv
	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing
endif	; NOT sysdrv

	push	cx			; Save environment
	lodsb				; Get next character

if	sysdrv
	cmp	al,LF			; Check for linefeed
	je	PS_EndOfLine		; Exit if linefeed found
	cmp	al,CR			; Check for carriage return
	jne	PS_BranchSwitch		; Exit if carriage return found
	
PS_EndOfLine:
	dec	si			; Back up one character
	pop	cx			; Restore environment
	ret
endif	; sysdrv

PS_BranchSwitch:
	inc	[fSwitchFound]		; Indicate switch found
	and	ax,00DFh 		; Convert lower case letters to upper
	mov	bx,ax
	sub	bl,'A'
	cmp	bl,'Z' - 'A'
	ja	PS_BadSwitch
	shl	bl,1
	jmp	[bx][SwitchTable]	; All jumps eventually come back
					; to PS_Exit, below.

PS_Exit:
	pop	cx			; Restore environment
	inc	bh			; Count switch letter character
	ret

ParseSwitch	ENDP

;==== Start of ParseSwitch code fragments ==============================
;
; The following code fragments handle individual switch actions.
; All fragments must exit via a jump to either 'PS_exit' or 'PS_BadSwitch'.
; All fragments must call 'ParseInteger', 'Parse0to100Num' or 'ParseLang'
;   even if they do not expect anything other than a slash followed by
;   a character.  These routines set up registers for the return from
;   'ParseSwitch'.
;-----------------------------------------------------------------------

;-----------------------------------------------------------------------
; Invalid switch handled here.  For switches that exist only when
; conditional assembled, place a label here with the same name as the
; code fragment that handles the switch.  Place this label under an
; 'if  not (condtion)' flag.
;-----------------------------------------------------------------------

if	sysdrv
	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing
else	; NOT sysdrv
	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing
endif	; NOT sysdrv

ifdef	V820
PS_NotSupported:
	inc	[fNotSupported]		; Indicated /E and /U are no longer supported
	jmp	PS_Exit
endif	; V820

PS_BadSwitch:

if	NOT Intl

set_lang_num:
endif	; NOT Intl

	inc	[bad_swt]		; Indicate invalid switch
	jmp	PS_Exit


;-----------------------------------------------------------------------
; Switch for specifying bus mouse - "/B"
;-----------------------------------------------------------------------

set_bus_port:
	call	ParseInteger		; Check for digits
	jnz	PS_BadSwitch		; No digits allowed

ifdef	V820
; Look for Inport 1 first because if it is present and we only look for
;  a bus mouse, we'll find a bus mouse but nothing will work.
	mov	[SearchMouseType],(FindBusMouse OR FindInport1Mouse OR FindOnlyOneMouse)
else	; NOT V820
	mov	[BusPortNum],1		; Always bus port 1
	xor	ah,ah
	mov	[SerPortNum],ah		; Disable Serial mouse search
	mov	[InPortNum],ah		; Disable Inport mouse search
	mov	[msx_swt],ah		; Disable MSX mouse search
	mov	[fPS2],ah		; Disable PS/2 mouse search
endif	; NOT V820

	jmp	PS_Exit

;-----------------------------------------------------------------------
; Switch for specifying serial mouse COMn: port - "/Cn"
;-----------------------------------------------------------------------

set_ser_port:
	call	ParseInteger		; Check for digits
	jz	PS_BadSwitch		; One digit required
	cmp	ax,MaxSerPort		; Is number within range
	ja	PS_BadSwitch		; Too big

ifdef	V820
	or	al,al
	jz	PS_BadSwitch		; Zero is invalid
	mov	[SearchMouseType],FindSerial1Mouse/2

@@:
	shl	[SearchMouseType],1	; Determine Serial port number
	dec	al
	jnz	@B
	or	[SearchMouseType],FindOnlyOneMouse
else	; NOT V820
	mov	[SerPortNum],al		; Save port number
	mov	[BusPortNum],ah		; Disable Bus mouse search
	mov	[InPortNum],ah		; Disable Inport mouse search
	mov	[msx_swt],ah		; Disable MSX mouse search
	mov	[fPS2],ah		; Disable PS/2 mouse search

ZeroInvalid:
	or	al,al
	jz	PS_BadSwitch		; Zero is invalid
endif	; NOT V820

	jmp	PS_Exit

;-----------------------------------------------------------------------
; Switch for specifying double speed threshold - "/D"
;-----------------------------------------------------------------------

set_dbl_sped:
	call	Parse0to100Num		; Get number between 0-100, 50 default
	mov	[dbl_swt],al		; Save double speed threshold
	mov	[ThrSclNum],al
	jmp	PS_Exit

ifndef	V820
;-----------------------------------------------------------------------
; Switch for specifying mouse in EMM - "/E"
;-----------------------------------------------------------------------

set_EMM:
	call	ParseInteger		; Check for digits
	jnz	PS_BadSwitch		; No digits allowed
	inc	[emm_swt]		; Put mouse in EMM
	jmp	PS_Exit
endif	; NOT V820

;-----------------------------------------------------------------------
; Switch for specifying horizontal sensitivity - "/H"
;-----------------------------------------------------------------------

set_sen_horz:
	call	Parse0to100Num		; Get number between 0-100, 50 default

SetHorizSens:
	mov	[hor_swt],al		; Save horizontal sensitivity
	mov	[x_scale_num],al
	jmp	PS_Exit

;-----------------------------------------------------------------------
; Switch for specifying InPort mouse port - "/In"
;-----------------------------------------------------------------------

set_InPort:
	call	ParseInteger		; Check for digits
	jz	PS_BadSwitch		; One digit required
	cmp	ax,MaxInPort		; Is number within range

ifdef	V820
	ja	PS_BadSwitch
	or	al,al
	jz	PS_BadSwitch
	mov	[SearchMouseType],FindInport1Mouse

@@:
	shl	[SearchMouseType],1	; Determine Inport number
	dec	al
	jnz	@B
	shr	[SearchMouseType],1
	or	[SearchMouseType],FindOnlyOneMouse
	jmp	PS_Exit
else	; NOT V820

if	sysdrv
	jbe	@F
	jmp	PS_BadSwitch		; Too big

@@:
else	; NOT sysdrv
	ja	to_PS_BadSwitch		; Too big
endif	; NOT Sysdrv

	mov	[InPortNum],al		; Save port number
	mov	[BusPortNum],ah		; Disable Bus mouse search
	mov	[SerPortNum],ah		; Disable Serial mouse search
	mov	[msx_swt],ah		; Disable MSX mouse search
	mov	[fPS2],ah		; Disable PS/2 mouse search
	jmp	short ZeroInvalid	; Make sure it's not zero
endif	; NOT V820

;-----------------------------------------------------------------------
; Switch for specifying drag key - "/K"
;-----------------------------------------------------------------------

set_drag_key:
	call	ParseButton		; Get a button definition
	jc	to_PS_BadSwitch		; Jif parse error
	inc	[but_swt]		; Flag /K used
	jmp	PS_Exit

;-----------------------------------------------------------------------
; Switch for specifying language - "/L"
;-----------------------------------------------------------------------

if	Intl

set_lang_num:
	call	ParseLang		; Get language, English default
	mov	byte ptr [Language],al	; Save language switch value
	jmp	PS_Exit
endif	; Intl

;-----------------------------------------------------------------------
; Switch for specifying Cursor mask override - "/M" 
;
; If this switch is present, then the default cursor mask overrides any
; int 33 specified cursor masks.  "/M0" turns off mask override.
;-----------------------------------------------------------------------

set_mask_over:
	mov	[mask_override],al	; mask_override = TRUE
	call	ParseInteger		; Check for digits
	jnz	@F			; Skip if no digits, al = 0 (FALSE)
	mov	al,bh			; Make AL TRUE

@@:
	mov	[msk_swt],al		; Set mask override switch
	jmp	PS_Exit

;-----------------------------------------------------------------------
; Switch for specifying Narcotic mouse - "/N"
;-----------------------------------------------------------------------

set_narc:
	call	ParseInteger		; Check for digits
	or	ah,ah
	jz	set_nar_swt		; Jif number < 256
	mov	al,255			; Maximum value is 255
	
set_nar_swt:
	mov	[nar_swt],al		; Set narcotic cursor value
	mov	[narc_curs_cnt],al
	jmp	PS_Exit

;-----------------------------------------------------------------------
; Switch for specifying the angle of orientation and the
; primary/secondary switch numbers for the BallPoint device.
;
; Switch syntax:	/Or
; 
;	where	r = angle of rotation, integer 0 thru 65535
;-----------------------------------------------------------------------

set_orient:
	call	ParseInteger		; Check for digits
	mov	[RotationAngle],ax	; Set Rotation angle
	inc	[ori_swt]		; Set orientation switch set flag
	jmp	PS_Exit

;-----------------------------------------------------------------------
; Switch for specifying Ballistic curve number - "/Pn"
;-----------------------------------------------------------------------

set_curve:
	call	ParseInteger		; Check for digits
	or	ax,ax
	jz	to_PS_BadSwitch		; Error if value = 0 or no digits
	cmp	ax,NUM_CURVES		; Is value within range
	ja	to_PS_BadSwitch		; Error if out of range
	mov	[pro_swt],al		; pro_swt = curve number 1-4
	dec	ax
	mov	[ActiveCurve],al	; ActiveCurve = 0-3
	mov	[DefaultCurve],al
	jmp	PS_Exit

to_PS_BadSwitch:
	jmp	PS_BadSwitch

;-----------------------------------------------------------------------
; Switch for specifying interrupt rate - "/R"
;-----------------------------------------------------------------------

set_int_rate:
	call	ParseInteger		; Check for digits
	jnz	@F			; Jif digits present
	mov	al,1			; 1 is the default

@@:
	and	al,7			; 0-4 valid, 5-6 invalid,
					; 7 external timer
	mov	[int_swt],al		; Save interrupt rate
	jmp	PS_Exit

;-----------------------------------------------------------------------
; Switch for specifying both sensitivities - "/S"
;-----------------------------------------------------------------------

set_sensitiv:
	call	Parse0to100Num		; Get number between 0-100, 50 default
	mov	[vrt_swt],al		; Save veritical sensitivity
	mov	[y_scale_num],al
	jmp	SetHorizSens		; Save horizontal sensitivity

ifndef	V820
;-----------------------------------------------------------------------
; Switch for specifying mouse in HiMem - "/U"
;-----------------------------------------------------------------------

set_HiMem:
	call	ParseInteger		; Check for digits
	jnz	to_PS_BadSwitch		; No digits allowed
	inc	[HiMem_swt]		; Put mouse in HiMem
	jmp	PS_Exit
endif	; NOT V820

;-----------------------------------------------------------------------
; Switch for specifying vertical sensitivity - "/V"
;-----------------------------------------------------------------------

set_sen_vert:
	call	Parse0to100Num		; Get number between 0-100, 50 default
	mov	[vrt_swt],al		; Save veritical sensitivity
	mov	[y_scale_num],al
	jmp	PS_Exit

ifndef	V820
;-----------------------------------------------------------------------
; Switch for specifying MSX mouse - "/X"
;-----------------------------------------------------------------------

set_msx_flag:
	call	ParseInteger		; Check for digits
	jnz	to_PS_BadSwitch		; No digits allowed
	inc	[msx_swt]		; msx_swt = TRUE
	xor	ah,ah
	mov	[BusPortNum],ah		; Disable Bus mouse search
	mov	[SerPortNum],ah		; Disable Serial mouse search
	mov	[InPortNum],ah		; Disable Inport mouse search
	mov	[fPS2],ah		; Disable PS/2 mouse search
	jmp	PS_Exit
endif	; NOT V820

;-----------------------------------------------------------------------
; Switch for killing sprite and video7 code - "/Y"
;-----------------------------------------------------------------------

set_no_sprite_video7:
	call	ParseInteger		; Check for digits
	jnz	to_PS_BadSwitch		; No digits allowed
	mov	[fNoSpriteVideo7],TRUE	; set fNoSpriteVideo7 flag 
	jmp	PS_Exit

;-----------------------------------------------------------------------
; Switch for specifying PS/2 mouse - "/Z"
;-----------------------------------------------------------------------

set_PS2_port:
	call	ParseInteger		; Check for digits
	jnz	to_PS_BadSwitch		; No digits allowed

ifdef	V820
	mov	[SearchMouseType],(FindPS2Mouse OR FindOnlyOneMouse)
else	; NOT V820
	inc	[fPS2]			; Indicate PS/2 switch
	xor	ah,ah
	mov	[BusPortNum],ah		; Disable Bus mouse search
	mov	[SerPortNum],ah		; Disable Serial mouse search
	mov	[InPortNum],ah		; Disable Inport mouse search
	mov	[msx_swt],ah		; Disable MSX mouse search
endif	; NOT V820

	jmp	PS_Exit

;====== End of ParseSwitch code fragments ==============================

;------------------------------------------------------------------------
; ParseInteger - parse the decimal ascii string at [SI] into a number
;		 between 0 and 65535
;
; Input:  SI = string pointer
;
; Output: ZF = 1 if no digits read
;	  AX = value, in case of overflow, AX = 65535
;	  BH = number of digits (number of characters SI incremented by)
;	  SI = first non numeric character
;
;
; Alters: AX, BX, SI
;-----------------------------------------------------------------------

if	sysdrv
	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing
else	; NOT sysdrv
	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing
endif	; NOT sysdrv

ParseInteger	proc	near

	push	cx			; Save CX and DX
	push	dx
					; Registers used as follows:
	xor	cx,cx			;  Accumlate result in CX
	mov	bx,cx			;  BH will be # of digits in end result
					;  BL has current digit
	jmp	short PI_GetDigit
	
PI_DigitLoop:
	inc	bh			; increment number of digits
	mov	ax,10
	imul	cx			; Shift left in base 10
	mov	cx,ax			; CX = 10 * old value
	add	cl,bl			; CX = (10 * old value) + digit
	jnc	PI_ChkOverflow
	inc	ch			; If CL overflow, increment CH

PI_ChkOverflow:
	or	dx,dx
	jnz	PI_Overflow		; OVERFLOW

PI_GetDigit:
	lodsb				; Next digit
	mov	bl,al
	sub	bl,'0'			; Make it numeric
	jb	PI_Exit			; Quit if not a numeric digit
	cmp	bl,9
	jbe	PI_DigitLoop		; Loop if a numeric digit

PI_Exit:
	dec	si			; Move SI back to terminating char
	mov	ax,cx			; Move result into AX
	or	bh,bh			; Set zero flag to indicate digits
	pop	dx			; Recover CX and DX
	pop	cx
	ret

PI_Overflow:
	mov	cx,0FFFFh		; OVERFLOW is coerced to max
	jmp	short PI_Exit

ParseInteger	endp

;-----------------------------------------------------------------------
; Parse0to100Num --  parse string at [SI] into a number between 0-100, 
;		     50 default
;
; Input:  SI = string pointer
;
; Output: AX = value from 0 to 100, 50 if no digits in string
;	       In case of overflow, AX = 100
;	  BH = number of digits (number of characters SI incremented by)
;	  SI = first non numeric character
;
; Alters: AX, BX, SI
;-----------------------------------------------------------------------

if	sysdrv
	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing
else	; NOT sysdrv
	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing
endif	; NOT sysdrv

Parse0to100Num	proc	near

	call	ParseInteger		; Check for digits
	jnz	@F			; Jif digits exist
	mov	ax,50			; Set default if no digits

@@:
	cmp	ax,100			; Is number within range
	jbe	@F			; Done if yes
	mov	ax,100			; Return maximum of 100

@@:
	ret

Parse0to100Num	endp

if	Intl
;-----------------------------------------------------------------------
; ParseLang   -	parse the ascii string at [SI], looking for language codes
;		and translate the code into a value according to the
;		following:
;
;	F=1  NL=2  D=3  S=4  SF=5  E=6  P=7  I=8  otherwise=0
;	
;
;   Input:  SI = string pointer
;
;   Output: ZF = 1 if no characters found
;	    AL = value
;	    BH = number of characters (i.e. amount SI is incremented by)
;	    SI = first invalid character pointer
;	    NOTE: any error will cause al to get set to 0
;-----------------------------------------------------------------------

if	sysdrv
	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing
else	; NOT sysdrv
	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing
endif	; NOT sysdrv

ParseLang	proc	near

	push	cx			; Save CX
	xor	ch,ch			; Clear language code value
	mov	bh,ch			; Clear number of chars read
	call	plGet			; Get an upper character

pl1:
	inc	ch			; Prepare for French (1)
	cmp	al,'F'			; French?
	je	plEnd			; Branch if French
	inc	ch			; Prepare for Dutch (2)
	cmp	al,'N'			; Maybe Dutch?
	je	pl2			; Branch if may be Dutch
	inc	ch			; Prepare for German (3)
	cmp	al,'D'			; German?
	je	plEnd			; Branch if German
	inc	ch			; Prepare for Swedish or Finnish (4)
	cmp	al,'S'			; Maybe Swedish or Finnish?
	je	pl3			; Branch if may be Swedish or Finnish
	inc	ch			; Prepare for Spanish (6)
	inc	ch
	cmp	al,'E'			; Spanish?
	je	plEnd			; Branch if Spanish
	inc	ch			; Prepare for Portugeese (7)
	cmp	al,'P'			; Portugeese?
	je	plEnd			; Branch if Portugeese
	inc	ch			; Prepare for Italian (7)
	cmp	al,'I'			; Italian?
	je	plEnd			; Branch if Italian

plBad:
	xor	ch,ch			; Bad or no flag - set value to 0
	dec	bh
	dec	si			; Point back at blank or invalid char

plEnd:
	inc	bh			; Indicate 1 or 2 characters used
	mov	al,ch			; AL <- language code value
	pop	cx
	ret

pl2:					; NL is Dutch
	inc	bh			; Indicate 2 characters
	call	plGet
	cmp	al,'L'			; NL for Dutch
	je	plEnd			; Branch if Dutch
	jmp	short plBad		; If not Dutch, then not good

pl3:					; SF is Finnish & S is Swedish
	call	plGet
	cmp	al,'F'			; SF for Finnish
	jne	plEnd			; Branch if not Finnish (then Swedish)
	inc	ch			; Prepare for Finnish (7)
	inc	bh			; Indicate 2 characters
	jmp	short plEnd

ParseLang	endp

if	sysdrv
	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing
else	; NOT sysdrv
	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing
endif	; NOT sysdrv

plGet	proc	near

	lodsb				; Get a character
	cmp	al,'a'			; Convert lower case to upper case
	jb	@F			; Branch if not lower case
	sub	al,'a' - 'A'

@@:
	ret

plGet	endp

endif	; Intl

;-----------------------------------------------------------------------
; ParseButton -- parse string at [SI] and remove Pb, Sb, and C where
;		 0 <= b <= 4
;
;		 If b == 0, then the default b is used
;			for P the default is 1
;			for S the default is 3
;
; Input:  SI = string pointer
;
; Output: CF set => parsing error
;
;	  BH = number of digits (number of characters SI incremented by)
;	  SI = first non numeric character
;
; Alters: AX, BX, SI
;-----------------------------------------------------------------------

if	sysdrv
	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing
else	; NOT sysdrv
	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing
endif	; NOT sysdrv

ParseButton	proc	near

	push	cx			; Save environment
	push	dx
	xor	dx,dx			; Clear temp button masks
	mov	ch,dh			; Clear char count
	mov	[DragKey],dh		; Clear draglock

NextButton:
	lodsb				; Read next byte on command line
	inc	ch			; Increment number of chars read
	mov	ah,al
	and	al,0DFh			; Convert to lower case

	cmp	al,'P'			; Primary button switch?
	jne	@F			;  No - try secondary
	call	ParseInteger		; Check for digits
	jz	ParseButtonError	; Error if no digits exist
	dec	ax			; Convert 1-4 to 0-3
	cmp	ax,4			; Is number within range
	jae	ParseButtonError	;  No - error
	add	ch,bh			; Add number of chars read
	push	bx
	xor	bh,bh
	mov	bl,al
	add	bx,offset MOUSE:MouseButtons ; Look up primary button mask
	or	dh,[bx]
	pop	bx
	jmp	NextButton		; Parse next button

@@:
	cmp	al,'S'			; Secondary button switch?
	jne	@F			;  No - try drag lock
	call	ParseInteger		; Check for digits
	jz	ParseButtonError	; Error if no digits exist
	dec	ax			; Convert 1-4 to 0-3
	cmp	ax,4			; Is number within range
	jae	ParseButtonError	;  No - error
	add	ch,bh			; Add number of chars read
	push	bx
	xor	bh,bh
	mov	bl,al
	add	bx,offset MOUSE:MouseButtons ; Look up secondary button mask
	or	dl,[bx]
	pop	bx
	jmp	NextButton		; Parse next button

@@:
	cmp	al,'C'			; Click lock switch?
	jne	@F			;  No - try special chars
	call	ParseInteger		; Check for digits
	jnz	ParseButtonError	; Error if digits exist
;	jz	ParseButtonError	; Error if no digits exist
;	cmp	ax,7Fh			; Is number within range
;	ja	ParseButtonError	;  No - error
	add	ch,bh			; Add number of chars read
;	mov	[DragKey],al		; Save drag key
	mov	[DragKey],ch		; Save drag key
	jmp	NextButton		; Parse next button

@@:
	cmp	ah,' '			; Is char a space?
	je	NextButton		;  Yes - skip spaces
	cmp	ah,'/'			; Is char a slash?
	jne	@F			;  No - skip
	dec	si			; Back up one char
	dec	ch
	jmp	short ParseButtonDone	;  Yes - start of next switch

@@:
	cmp	ah,0Dh			; Is char a CR?
	je	ParseButtonEnd		;  Yes - end of command line string
	cmp	ah,0Ah			; Is char a LF?
	je	ParseButtonEnd		;  Yes - end of command line string
	xor	bh,bh

ParseButtonError:
	add	ch,bh			; Add number of chars read
	stc				; Parsing error
	jmp	short ParseButtonExit

ParseButtonEnd:
	dec	ch			; Back up one character

ParseButtonDone:
	test	dh,dl			; Do button masks overlap
	jnz	ParseButtonError	;  Yes - error
	or	dh,dh			; Was primary button set
	je	@F			;  No - skip
	mov	[PrimaryMask],dh	; Save primary button mask

@@:
	or	dl,dl			; Was secondary button set
	je	@F			;  No - skip
	mov	[SecondaryMask],dl	; Save secondary button mask

@@:
	clc				; No error

ParseButtonExit:
	mov	bh,ch			; Return number of chars read
	pop	dx			; Restore environment
	pop	cx
	ret
	
ParseButton	endp

endif	; NOT IBM

code	ends

	end
