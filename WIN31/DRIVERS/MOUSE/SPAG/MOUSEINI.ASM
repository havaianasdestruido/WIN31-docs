;
; I N C L U D E S
;

	include equates.inc
	include structs.inc
	include macros.inc

	include mousevar.inc
	include entry.inc
	include init.inc

code	segment	byte public 'CODE'

	public	GetMouseINI

ifdef	V820
	public	FindMousePath
endif	; V820

MouseIniLen	equ	10
EnvStringLen	equ	6

MouseIni	db	"MOUSE.INI", 0	; File name
EnvString	db	"MOUSE="

	include	utilini.inc

;
; C O D E
;

;**************************************************************************
; GetMouseINI - Read in parameters from MOUSE.INI
;
; Entry: Nothing
;
; Exit:  Appropriate parameters are set as specified in each line of 
;	 MOUSE.INI
;
; Alters: AX, BX, CX, DX, DI, SI, ES
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

GetMouseINI	proc	near

	mov	ax,ds			; ES = DS = MOUSE
	mov	es,ax
	assume	es:MOUSE
	call	FindMousePath		; Find MOUSE.INI path
	jc	NoMouseINI		; Jif MOUSE.INI path can't be found
	call	OpenFile		; Open MOUSE.INI
	cmp	ax,0			; Check file handle
	je	NoMouseINI		; Jif no MOUSE.INI found
	mov	[handle],ax
	call	SetIniLanguage		; Set up localization strings
	mov	di,offset MOUSE:InputBuffer ; Set up empty buffer situation
	call	InitInputBuffer		; Get MOUSE.INI size and read first buffer
	jc	NoMouseINI		; Jif error

ReadLoop:
	call	ParseIniLine		; Parse next line in buffer
	call	ReadIniFile		; Read data into the buffer
	jnc	ReadLoop		; Jif not done

IniDone:
	mov	bx,[handle]
	call	CloseFile		; Close the MOUSE.INI file

if	comdrv
	inc	[parm_count]		; Tell INIT to call SetSwitch
endif	; comdrv

	inc	[fSwitchFound]

NoMouseINI:
	ret

GetMouseINI	endp


;**************************************************************************
; ParseIniLine - Parse the current line in InputBuffer.
;
; Entry: DI = SI = Offset MOUSE:InputBuffer
;
; Exit:  Appropriate parameters are set as specified in the parsed line.
;	 SI = Pointer to beginning of next line in InputBuffer.
;	 DI = Offset MOUSE:InputBuffer
;
; Alters: AX, BX, CX, DX, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ParseIniLine	proc	near

ifdef	LCD
	mov	si,offset MOUSE:IniMsgTable
	add	si,ParseStringsOffset
	mov	si,[si]
	call	SearchForString		; Search for matching string
	jc	toParseDone		; Jif no matching string found
	call	FindEqualSign		; Find equal sign
	jc	toParseDone		; Jif no equal sign

;	Parse individual expressions

	cmp	dl,0			; Mouse Type?
	jne	@F			;  No - skip
	call	ParseMouseType

toParseDone:
	jmp	ParseDone
else	; NOT LCD
	mov	si,offset MOUSE:IniMsgTable
	add	si,ParseStringsOffset
	mov	si,[si]
	call	SearchForString		; Search for matching string

ifdef	V820
	jc	toParseDone		; Jif no matching string found
	call	FindEqualSign		; Find equal sign
	jc	toParseDone		; Jif no equal sign
else	; NOT V820
	jc	ParseDone		; Jif no matching string found
	call	FindEqualSign		; Find equal sign
	jc	ParseDone		; Jif no equal sign
endif	; NOT V820

;	Parse individual expressions

	cmp	dl,0			; Mouse Type?
	jne	@F			;  No - skip
	call	ParseMouseType

ifdef	V820
toParseDone:
endif	; V820

	jmp	short ParseDone
endif	; NOT LCD

@@:
	dec	dl			; Language?
	jne	@F			;  No - skip
	call	ParseLanguageType

ifdef	V820
	jmp	ParseDone
else	; NOT V820
	jmp	short ParseDone
endif	; NOT V820

@@:
	cmp	dl,6			; Something requiring a numeric value?
	ja	@F			;  No - skip
	call	ParseMouseNums
	jmp	short ParseDone

@@:
	sub	dl,7			; Memory?
	jne	@F			;  No - skip

ifndef	V820
	call	ParseMemoryType
endif	; NOT V820

	jmp	short ParseDone
	
@@:
	dec	dl			; Super VGA Disable?
	jne	@F			;  No - skip
	call	ParseTrueFalse
	jc	ParseDone		; Jif error
	xor	dl,1			; Negate the input
	mov	[fNoSpriteVideo7],dl	; Set fNoSpriteVideo7 flag
	jmp	short ParseDone

@@:
	dec	dl			; Force Default Cursor?
	jne	@F
	call	ParseTrueFalse
	jc	ParseDone		; Jif error
	mov	[msk_swt],dl		; Set mask override switch
	mov	[mask_override],dl
	jmp	short ParseDone

@@:
	cmp	dl,3			; Something requiring a numeric value?
	ja	@F			;  No - skip
	call	ParseBallPtNums
	jmp	short ParseDone

@@:
	sub	dl,4			; Click Lock.
	jne	@F
	call	ParseTrueFalse
	jc	short ParseDone		; Jif error
	mov	[DragKey],dl		; Save Click Lock
	jmp	short ParseDone

@@:
	cmp	dl,4			; Acceleration Curve?
	ja	@F			;  No - skip
	call	ParseAccelCurve
	jc	ParseDone2		; Jif error
	mov	si,di
	ret

@@:
ifdef	LCD
	sub	dl,5			; DOS Cursor?
	jne	@F			;  No - skip
	call	ParseLCDCursor
	jc	ParseDone2		; Jif error
	mov	si,di
	ret

@@:
	dec	dl			; [WindowsPointer]?
	jne	@F
	jmp	short ParseDone

@@:
endif	; LCD

	dec	dl			; Phoenix BIOS fix?
	jne	@F
	call	ParseTrueFalse
	jc	ParseDone		; Jif error
	mov	[PhoenixBIOS],dl	; Flag Phoenix BIOS fix
	jmp	short ParseDone

@@:
ParseDone:
	call	MoveToNextLine		; Move to beginning of next line

ParseDone2:
	mov	di,offset MOUSE:InputBuffer ; Restore DI
	ret

ParseIniLine	endp

;**************************************************************************
; ParseNum - Parse the next string of characters as a number.  The number
;	     may range from 0 to 65535.
;
; Entry: SI = Current position in InputBuffer
;
; Exit:  Zero set => no valid number found
;	 Zero clear => valid number found
;	 CX = number
;	 SI = Character after found number in InputBuffer
;    or       First non-space character in InputBuffer beginning at original
;		SI value.
;	 DI = First non-space character in InputBuffer beginning at original
;		SI value.
;
; Alters: AX, BX, CX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ParseNum	proc	near

	call	SkipSpaces
	mov	di,si		; Save SI
	xor	cx,cx		; Clear result

@@:
	lodsb			; Get a digit
	cmp	al,'0'
	jb	ParseNumDone	; Jif not a digit
	cmp	al,'9'
	ja	ParseNumDone	; Jif not a digit
	sub	al,'0'
	shl	cx,1		; CX = CX * 10
	mov	bx,cx
	shl	cx,1
	shl	cx,1
	add	cx,bx
	jc	ParseNumDone	; Jif overflow
	add	cl,al		; Add digit to CX
	adc	ch,0
	jc	ParseNumDone	; Jif overflow
	jmp	@B

ParseNumDone:

ifdef	V820
	and	al,0DFh		; Convert to upper case
	cmp	al,'H'		; Hex notation?
	je	ParseHex
	cmp	al,'A'
	jb	ParseNumExit
	cmp	al,'F'
	jbe	ParseHex

ParseNumExit:
endif	; V820

	dec	si		; Back SI up (LODSB moved it one too many)
	cmp	si,di
	ret

ifdef	V820
ParseHex:
	mov	si,di		; Reset SI
	xor	cx,cx		; Clear result
	mov	ah,cl

@@:
	lodsb			; Get a digit
	cmp	al,'0'
	jb	ParseNumExit	; Jif not a digit
	cmp	al,'9'
	jbe	ParseHexDigit	; Jif a digit
	and	al,0DFh		; Convert to upper case
	cmp	al,'A'
	jb	ParseNumExit	; Jif not A-F
	cmp	al,'F'
	ja	ParseNumExit	; Jif not A-F
	sub	al,('A'-10)	; Convert to 10-15
	jmp	short ParseHexNum

ParseHexDigit:
	sub	al,'0'		; Convert to 0-9

ParseHexNum:
	shl	cx,1		; CX = CX * 16
	shl	cx,1
	shl	cx,1
	shl	cx,1
	add	cx,ax		; Add digit to CX
	jc	ParseNumExit	; Jif overflow
	jmp	@B
endif	; V820

ParseNum	endp

;**************************************************************************
; ParseReal - Parse the next string of characters as a real number.  The 
;	      number may range from 0.00 to 4095.94.  This routine returns
;	      the number multiplied by 16 and rounded to the nearest integer.
;
; Entry: SI = Current position in InputBuffer
;
; Exit:  Zero set => no valid number found
;	 Zero clear => valid number found
;	 CX = number
;	 SI = Character after found number in InputBuffer
;    or       First non-space character in InputBuffer beginning at original
;		SI value.
;	 DI = First non-space character in InputBuffer beginning at original
;		SI value.
;
; Alters: AX, BX, CX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ParseReal	proc	near

	call	SkipSpaces
	mov	di,si
	xor	dx,dx		; Clear result
	cmp	byte ptr [si],'.'
	je	ParseFraction
	call	ParseNum	; Parse integer portion
	je	ParseRealDone	; Jif error
	mov	dx,cx		; Multiply integer portion by 16
	mov	cl,4
	shl	dx,cl
	cmp	byte ptr [si],'.'
	jne	ParseRealDone	; Jif no fraction part

ParseFraction:
	inc	si		; Skip '.'
	xor	cx,cx		; Zero fractional result
	lodsb			; Get a digit
	cmp	al,'0'
	jb	ParseRealDone	; Jif not a digit
	cmp	al,'9'
	ja	ParseRealDone	; Jif not a digit
	sub	al,'0'
	shl	al,1		; CX = CX * 10
	mov	bl,al
	shl	al,1
	shl	al,1
	add	bl,al
	lodsb			; Get next digit
	cmp	al,'0'
	jb	CalcFraction	; Jif not a digit
	cmp	al,'9'
	ja	CalcFraction	; Jif not a digit
	sub	al,'0'
	add	bl,al

@@:
	lodsb			; Skip all other digits
	cmp	al,'0'
	jb	CalcFraction	; Jif not a digit
	cmp	al,'9'
	jbe	@B		; Jif a digit

CalcFraction:
	push	dx		; Save integer portion
	mov	al,bl		; Calc Fraction * 16 / 100
	mov	cl,16
	mul	cl
	mov	cx,100
	xor	dx,dx
	div	cx
	pop	dx		; Get integer part
	add	dx,ax		; Add in fractional part

ParseRealDone:
	mov	cx,dx
	cmp	si,di
	ret

ParseReal	endp

;**************************************************************************
; ParseTrueFalse - Parse the next string of characters as a TRUE or FALSE
;                  string.
;
; Entry: SI = Current position in InputBuffer
;
; Exit:  Carry set => no string found
;	 Carry clear => string found
;	 SI = Character after found string in InputBuffer
;        DL = 0 if string is FALSE, OFF or NO
;           = 1 if string is TRUE,  ON  or YES
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ParseTrueFalse	proc	near

	mov	di,si
	mov	si,offset MOUSE:IniMsgTable
	add	si,TrueFalseTypesOffset
	mov	si,[si]
	call	SearchForString		; Search for matching string
	jc	@F			; Jif no matching string found
	and	dl,1			; If DL odd then TRUE, else FALSE
					;  (AND clears carry flag)
@@:
	ret

ParseTrueFalse	endp



;**************************************************************************
; ParseMouseType - Parse the next string of characters as a MouseType.
;
; Entry: SI = Current position in InputBuffer
;
; Exit:  Mouse type switch flag set if valid mouse type is found
;	 SI = Character after found mouse type in InputBuffer
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ParseMouseType	proc	near

	mov	di,si
	mov	si,offset MOUSE:IniMsgTable
	add	si,MouseTypesOffset
	mov	si,[si]
	call	SearchForString		; Search for matching string
	jc	ParseMouseDone		; Jif no matching string found
	cmp	dl,0			; Bus Mouse?
	jne	@F			;  No - skip

ifdef	V820
	mov	[SearchMouseType],FindBusMouse
else	; NOT V820
	inc	[BusPortNum]
endif	; NOT V820

ParseMouseDone:
	ret

@@:
	dec	dl			; Serial Mouse?
	jne	@F			;  No - skip
	call	ParseNum		; Get Port number
	je	ParseMouseDone		; Jif no port number or error
	cmp	cx,MaxSerPort		; Is number within range?
	ja	ParseMouseDone		;  No - Too big

ifdef	V820
	mov	ax,FindSerial1Mouse/2

GetSerialNum:
	shl	ax,1
	dec	cl
	jnz	GetSerialNum
	mov	[SearchMouseType],ax
else	; NOT V820
	mov	[SerPortNum],cl		; Save port number
endif	; NOT V820

	ret

@@:
	dec	dl			; Inport Mouse?
	jne	@F			;  No - skip
	call	ParseNum		; Get Port number
	je	ParseMouseDone		; Jif no port number or error
	cmp	cx,MaxInPort		; Is number within range?
	ja	ParseMouseDone		;  No - Too big

ifdef	V820
	mov	ax,FindInport1Mouse/2

GetInportNum:
	shl	ax,1
	dec	cl
	jnz	GetInportNum
	mov	[SearchMouseType],ax
else	; NOT V820
	mov	[InPortNum],cl		; Save port number
endif	; NOT V820

	ret

@@:
	dec	dl			; PS/2 Mouse?
	jne	@F			;  No - skip

ifdef	V820
	mov	[SearchMouseType],FindPS2Mouse
else	; NOT V820
	inc	[fPS2]			; Flag PS/2 mouse
endif	; NOT V820

	ret

@@:
ifndef	V820
	inc	[msx_swt]		; Flag MSX mouse
endif	; NOT V820

	ret

ParseMouseType	endp


;**************************************************************************
; ParseLanguageType - Parse the next string of characters as a LanguageType.
;
; Entry: SI = Current position in InputBuffer
;
; Exit:  Language type switch flag set if valid language is found
;	 SI = Character after found language type in InputBuffer
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ParseLanguageType	proc	near

	mov	di,si
	mov	si,offset MOUSE:IniMsgTable
	add	si,LanguageTypesOffset
	mov	si,[si]
	call	SearchForString		; Search for matching string
	jc	@F			; Jif no matching string found

ifdef	V820
if	Intl
	mov	byte ptr [Language],dl	; Save language switch value
endif	; Intl
endif	; V820
@@:
	ret

ParseLanguageType	endp


;**************************************************************************
; ParseMouseNums - Parse the next string of characters as an integer and
;                  assign the value to the variable indicated by DL.
;
; Entry: SI = Current position in InputBuffer
;        DL = 1 => Horizontal Sensitivity
;             2 => Vertical Sensitivity
;             3 => Double Threshold Speed
;             4 => Ballistic Curve Number
;             5 => Interrupt Rate
;             6 => LapTop Adjustment
;
; Exit:  SI = Character after found integer in InputBuffer
;
; Alters: AX, BX, CX, DX, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ParseMouseNums	proc	near

	call	ParseNum		; Get number
	je	MouseNumDone		; Jif no number or error
	dec	dl			; Horizontal Sensitivity?
	jnz	@F			;  No - skip
	cmp	cx,100
	ja	MouseNumDone
	mov	[hor_swt],cl		; Save horizontal sensitivity
	mov	[x_scale_num],cl
	ret

@@:
	dec	dl			; Vertical Sensitivity?
	jnz	@F			;  No - skip
	cmp	cx,100
	ja	MouseNumDone
	mov	[vrt_swt],cl		; Save veritical sensitivity
	mov	[y_scale_num],cl
	ret

@@:
	dec	dl			; Double Threshold?
	jnz	@F			;  No - skip
	cmp	cx,100
	ja	MouseNumDone
	mov	[dbl_swt],cl		; Save double speed threshold
	mov	[ThrSclNum],cl
	ret

@@:
	dec	dl			; Ballistic Curve?
	jnz	@F			;  No - skip
	cmp	cx,NUM_CURVES		; Is value within range
	ja	MouseNumDone
	cmp	cx,0
	je	MouseNumDone		; Jif 0
	mov	[pro_swt],cl		; pro_swt = curve number 1-4
	dec	cx
	mov	[ActiveCurve],cl	; ActiveCurve = 0-3
	mov	[DefaultCurve],cl
	ret

@@:
	dec	dl			; Interrupt Rate?
	jnz	@F			;  No - skip
	and	cl,7			; 0-4 valid, 5-6 invalid,
					; 7 external timer
	mov	[int_swt],cl		; Save interrupt rate
	ret

@@:					; LapTop Adjustment
	or	ch,ch
	jz	@F			; Jif number < 256
	mov	cl,255			; Maximum value is 255
@@:
	mov	[nar_swt],cl		; Set narcotic cursor value
	mov	[narc_curs_cnt],cl

MouseNumDone:
	ret

ParseMouseNums	endp


ifndef	V820
;**************************************************************************
; ParseMemoryType - Parse the next string of characters as a MemoryType.
;
; Entry: SI = Current position in InputBuffer
;
; Exit:  Memory type switch flag set if valid Memory is found
;	 SI = Character after found Memory type in InputBuffer
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ParseMemoryType	proc	near

	mov	di,si
	mov	si,offset MOUSE:IniMsgTable
	add	si,MemoryTypesOffset
	mov	si,[si]
	call	SearchForString		; Search for matching string
	jc	ParseMemoryError	; Jif no matching string found
	mov	ax,1
	cmp	dl,0			; LowMem?
	je	ParseMemoryDone		;  Yes - nothing to do, so skip
	dec	dl			; HiMem?
	jne	@F			;  No - must be EMM
	mov	[HiMem_swt],al		; Put mouse in HiMem
	mov	[emm_swt],ah		; Don't put mouse in EMM

ParseMemoryError:
	ret

ParseMemoryDone:			; Low Memory
	mov	[HiMem_swt],ah		; Don't put mouse in HiMem
	mov	[emm_swt],ah		; Don't put mouse in EMM
	ret

@@:					; EMM
	mov	[HiMem_swt],ah		; Don't put mouse in HiMem
	mov	[emm_swt],al		; Put mouse in EMM
	ret

ParseMemoryType	endp
endif	; NOT V820


;**************************************************************************
; ParseBallPtNums - Parse the next string of characters as an integer and
;                  assign the value to the variable indicated by DL.
;
; Entry: SI = Current position in InputBuffer
;        DL = 1 => Rotation Angle
;             2 => Primary Button Number
;             3 => Secondary Button Number
;
; Exit:  SI = Character after found integer in InputBuffer
;
; Alters: AX, BX, CX, DX, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ParseBallPtNums	proc	near

	call	ParseNum		; Get number
	je	MouseNumDone		; Jif no number or error
	dec	dl			; Rotation Angle?
	jnz	@F			;  No - skip
	mov	[RotationAngle],cx	; Set Rotation angle
	inc	[ori_swt]		; Set orientation switch set flag
	ret

@@:
	dec	dl			; Primary Button Mask?
	jnz	@F			;  No - skip
	dec	cx
	cmp	cx,3
	ja	BallPtNumDone
	mov	bx,offset MOUSE:MouseButtons ; Look up primary button mask
	add	bx,cx
	mov	ah,[bx]
	mov	[PrimaryMask],ah	; Save primary button mask
	ret

@@:					; Secondary Button Mask
	dec	cx
	cmp	cx,3
	ja	BallPtNumDone
	mov	bx,offset MOUSE:MouseButtons ; Look up primary button mask
	add	bx,cx
	mov	al,[bx]
	mov	[SecondaryMask],al	; Save secondary button mask

BallPtNumDone:
	ret

ParseBallPtNums	endp


;**************************************************************************
; ParseAccelCurve - Parse the next lines as Acceleration curve data.
;
;	Format for the following lines:
;		LABEL=acceleration curve name
;		MOVEMENT=nn nn nn ... nn
;		FACTOR=mm.mm ... mm.mm
;
;	where 0 <= nn <= 255, at most MAX_COUNTS of nn's
;	      0.00 <= mm.mm < 16.00, at most MAX_COUNTS of mm.mm's
;	      nn's and mm.mm's must be in assending order.
;
;	The lines can be in any order but all three must exist with valid
;	data for this routine to succeed.
;
; Entry: SI = Current position in InputBuffer
;	 DI = Beginning of InputBuffer
;	 DL = Curve number being read (1 - 4)
;
; Exit:  Carry set => Error parsing Accel data
;	 Carry clear => Successfully read curve data
;	 SI = Current position in InputBuffer
;	 DI = Beginning of InputBuffer
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ParseAccelCurve	proc	near

	dec	dl			; Convert curve number to 0-3 from 1-4
	mov	[IniCurveNum],dl	; Save curve number
	mov	bx,di			; Save DI
	mov	di,offset MOUSE:IniCurveData ; Initialize IniCurveData
	xor	al,al
	stosb				; Zero the step count
	mov	al,7Fh
	mov	cx,MAX_COUNTS
	rep stosb			; Put 7F's in steps
	mov	al,ACCEL_SCALAR
	mov	cx,MAX_COUNTS
	rep stosb			; Put 10's in factors
	xor	al,al
	mov	cx,MAX_NAME_LEN+1
	rep stosb			; Zero name and factor count
	mov	di,bx			; Recover DI
	call	MoveToNextLine		; Move to next line in buffer
	jc	AccelError		; Jif EOF found

AccelReadLoop:
	mov	di,offset MOUSE:InputBuffer
	call	ReadIniFile		; Read data into the buffer
	jc	AccelError		; Jif EOF encountered
	mov	si,offset MOUSE:IniMsgTable
	add	si,AccelKeyWordsOffset
	mov	si,[si]
	call	SearchForString		; Search for matching string
	jc	AccelCurveDone		; Jif no matching string found
	call	FindEqualSign		; Find equal sign
	jc	AccelCurveDone		; Jif no equal sign

	cmp	dl,0			; Curve Name?
	jne	AccelCheckSteps		;  No - skip
	mov	di,offset MOUSE:IniCurveData+INICURVENAMES ; Point to correct
					;             CurveName storage area
@@:
	lodsb				; Skip leading spaces
	cmp	al,' '
	je	@B
	mov	cx,MAX_NAME_LEN		; Maximum length of name

@@:
	cmp	al,0Dh			; Check for name termination
	je	AccelLineDone
	cmp	al,0Ah
	je	AccelLineDone
	cmp	al,';'
	je	AccelLineDone
	stosb				; Save character of name
	lodsb				; Get the next character
	loop	@B

AccelLineDone:
	call	MoveToNextLine		; Move to beginning of next line
	jc	AccelCurveDone		; Jif EOF found
	jmp	AccelReadLoop		; Parse next line

AccelCurveDone:
	mov	bx,offset MOUSE:IniCurveData+INICURVECOUNTS
	mov	cl,[bx]			; Get Curve Step Count
	mov	bx,offset MOUSE:IniCurveData+INICURVEOTHERS
	cmp	cl,[bx]			; Compare Step Count to Factor Count
	jne	AccelError		; Jif not equal, Error
	call	SetCurves		; Pass curve info to curve table
	clc
	ret

AccelError2:
	call	MoveToNextLine		; Move to beginning of next line

AccelError:
	mov	bx,offset MOUSE:IniCurveData+INICURVECOUNTS
	mov	byte ptr [bx],0
	stc
	ret

AccelCheckSteps:
	dec	dl			; Steps?
	jnz	AccelFactorLoop		;  No - skip

AccelStepLoop:
	call	ParseNum		; Get the next number
	je	AccelLineDone		; Jif no more numbers
	or	ch,ch			; Number > 255?
	jnz	AccelError2		;  Yes - Error
	mov	bx,offset MOUSE:IniCurveData+INICURVECOUNTS
	cmp	byte ptr [bx],MAX_COUNTS ; CurveCount >= max CurveCount?
	jae	AccelError2		 ;  Yes - Error
	mov	al,[bx]			; Get last step count
	xor	ah,ah
	inc	byte ptr [bx]		; Up the CurveCount
	mov	bx,offset MOUSE:IniCurveData+INICURVESTEPS
	add	bx,ax			; Point to next step value location
	cmp	al,0			; Is this the first step value?
	je	@F			;  Yes - skip increase test
	cmp	cl,[bx-1]		; Make sure values increase
	jbe	AccelError2		; Jif decreasing, Error

@@:
	mov	[bx],cl			; Save step value
	jmp	AccelStepLoop		; Get next step

AccelFactorLoop:			; Scale Factors
	call	ParseReal		; Get the next number
	jz	AccelLineDone		; Jif no more numbers
	or	ch,ch			; Number > 255?
	jnz	AccelError2		;  Yes - Error
	mov	bx,offset MOUSE:IniCurveData+INICURVEOTHERS
	cmp	byte ptr [bx],MAX_COUNTS ; CurveCount >= max CurveCount?
	jae	AccelError2		 ;  Yes - Error
	mov	al,[bx]			; Get last factor count
	xor	ah,ah
	inc	byte ptr [bx]		; Up the CurveCount
	mov	bx,offset MOUSE:IniCurveData+INICURVEFACTORS
	add	bx,ax			; Point to next step value location
	cmp	al,0			; Is this the first factor value?
	je	@F			;  Yes - skip increase test
	cmp	cl,[bx-1]		; Make sure values increase
	jbe	AccelError2		; Jif decreasing, Error

@@:
	mov	[bx],cl			; Save factor value
	jmp	AccelFactorLoop		; Get next factor

ParseAccelCurve	endp


;**************************************************************************
; SetCurves - Copy data parsed out of acceleration curve info in MOUSE.INI
;	      into the active curve table.
;
; Entry: [IniCurveNum] = Curve to set
;	 [IniCurveData] = Curve Data
;
; Exit:  nothing
;
; Alters: AX, BX, CX, DX
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

SetCurves	proc

	push	si
	push	di
	mov	si,offset MOUSE:IniCurveData+INICURVECOUNTS
	lodsb
	cmp	al,0			; Make sure curve have steps
	je	@F

	mov	di,offset MOUSE:DefaultCurveCounts
	mov	bl,[IniCurveNum]
	xor	bh,bh
	add	di,bx
	stosb				; Save curve counts

	mov	di,offset MOUSE:DefaultCountTable
	mov	cx,MAX_COUNTS
	mov	al,cl
	mul	bl
	add	di,ax
	rep movsb			; Save steps

	mov	di,offset MOUSE:DefaultAccelTable
	mov	cx,MAX_COUNTS
	mov	al,cl
	mul	bl
	add	di,ax
	rep movsb			; Save scale factors

	mov	di,offset MOUSE:DefaultNamesTable
	mov	cx,MAX_NAME_LEN
	mov	al,cl
	mul	bl
	add	di,ax
	rep movsb			; Save curve name

@@:
	pop	di
	pop	si
	ret

SetCurves	endp


ifdef	LCD
;**************************************************************************
; ParseLCDCursor - Parse the next lines as LCD Pointer data.
;
; The lines defined for LCD Pointer are (they can be in any order):
;	PointerSize=Small - Medium - Large    (DEFAULT = Small)
;	PointerColor=Normal - Inverse - XOR   (DEFAULT = Normal)
;	Threshold=n			     (0 <= n < 64K;  DEFAULT = 0)
;	Delay=n				     (0 <= n < 64K;  DEFAULT = 0)
;
; Entry: SI = Current position in InputBuffer
;	 DI = Beginning of InputBuffer
;
; Exit:  Carry set => Error parsing LCD Pointer data
;	 Carry clear => Successfully read LCD Pointer data
;	 SI = Current position in InputBuffer
;	 DI = Beginning of InputBuffer
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ParseLCDCursor	proc	near

	call	MoveToNextLine		; Move to next line in buffer
	jc	LCDError		; Jif EOF found

LCDReadLoop:
	mov	di,offset MOUSE:InputBuffer
	call	ReadIniFile		; Read data into the buffer
	jc	LCDError		; Jif EOF encountered
	mov	di,si
	mov	si,offset MOUSE:IniMsgTable
	add	si,LCDKeyWordsOffset
	mov	si,[si]
	call	SearchForString		; Search for matching string
	jc	LCDDone			; Jif no matching string found
	call	FindEqualSign		; Find equal sign
	jc	LCDDone			; Jif no equal sign

	cmp	dl,0			; Pointer Size?
	jne	LCDColor		;  No - skip
	mov	[fLCDType],SMALL	; Set default Pointer size
	mov	di,si
	mov	si,offset MOUSE:IniMsgTable
	add	si,PointerSizesOffset
	mov	si,[si]
	call	SearchForString		; Search for matching string
	jc	LCDLineDone		; Jif no matching string
	mov	[fLCDType],dl		; Save new size

LCDLineDone:
	call	MoveToNextLine		; Move to beginning of next line
	jc	LCDDone			; Jif EOF found
	jmp	LCDReadLoop		; Parse next line

LCDDone:
	mov	di,offset MOUSE:InputBuffer
	clc
	ret

LCDError2:
	call	MoveToNextLine		; Move to beginning of next line

LCDError:
	mov	di,offset MOUSE:InputBuffer
	stc
	ret

LCDColor:
	dec	dl			; Pointer Color?
	jnz	LCD_Grow		;  No - skip
	mov	[fLCDColor],NORMAL	; Set default Pointer color
	mov	di,si
	mov	si,offset MOUSE:IniMsgTable
	add	si,PointerColorsOffset
	mov	si,[si]
	call	SearchForString		; Search for matching string
	jc	LCDLineDone		; Jif no matching string
	mov	[fLCDColor],dl		; Save new color
	jmp	LCDLineDone

LCD_Grow:
	dec	dl			; Grow flag?
	jnz	LCD_Threshold		;  No - skip
	mov	[fLCDGrow],FALSE	; Set default to no grow
	call	ParseTrueFalse
	jc	LCDLineDone		; Jif no matching string
	mov	[fLCDGrow],dl		; Save new grow flag

toLCDLineDone:
	jmp	LCDLineDone

LCD_Threshold:
	dec	dl			; LCD Threshold
	jnz	LCD_Delay		;  No - skip
	mov	[LCDThreshold],1	; Set default threshold
	call	ParseNum		; Get the next number
	je	LCDLineDone		; Jif no more numbers
	cmp	cx,0
	je	LCDLineDone		; Jif value is 0
	cmp	cx,100
	ja	LCDLineDone		; Jif value out of range
	mov	[LCDThreshold],cx	; Save new threshold
	jmp	LCDLineDone

LCD_Delay:
	mov	[LCDTimerCount],2	; Set default delay
	mov	[LCDTimerReset],2
	call	ParseNum		; Get the next number
	je	toLCDLineDone		; Jif no more numbers
	cmp	cx,0
	je	toLCDLineDone		; Jif value is 0
	cmp	cx,100
	ja	toLCDLineDone		; Jif value out of range
	shl	cx,1
	mov	[LCDTimerCount],cx	; Save new delay
	mov	[LCDTimerReset],cx
	jmp	LCDLineDone

ParseLCDCursor	endp

endif	; LCD


if	sysdrv
;**************************************************************************
; FindMousePath - find the MOUSE.INI path
;
; Look to see where MOUSE.COM/MOUSE.SYS was loaded from and see if MOUSE.INI
; is in the same directory.
;
; Entry: nothing
;
; Exit:  AX = 0 => MOUSE.INI not found
;	 DS:SI = Pointer to buffer for full pathname
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

FindMousePath	proc	near

	push	es
	call	GetDefaultPath
	pop	es
	assume	es:MOUSE
	ret

FindMousePath	endp
endif	; sysdrv

if	comdrv
;**************************************************************************
; FindMousePath - find the MOUSE.INI path
;
; The MOUSE environment is searched for MOUSE.INI, the first occurrence
; that is found will be the one opened.
;
; Entry: nothing
;
; Exit:  AX = 0 => MOUSE.INI not found
;	 DS:SI = Pointer to buffer for full pathname
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

FindMousePath	proc	near

	push	es			; Save ES
	mov	si,offset MOUSE:EnvString
	mov	cx,EnvStringLen
	call	GetDOSPath		; Find DOS environment path
	assume	es:nothing
	mov	bx,offset MOUSE:MouseIni ; Pointer to MOUSE.INI
	mov	si,offset MOUSE:MouseIniPath ; Pointer to buffer for filename

	call	NextDOSPath		; Get DOS path
	jc	UseDefault		; Jif no path
	call	MakeFullPath		; Make path and filename

MouseINIFound:
	clc
	pop	es
	assume	es:MOUSE
	ret

UseDefault:
	assume	es:nothing
	call	GetDefaultPath
	jnc	MouseINIFound		; Jif successful

	pop	es
	assume	es:MOUSE
	ret

FindMousePath	endp
endif	; comdrv


;**************************************************************************
; GetDefaultPath - Fill MouseIniPath with a string containing the full
;	           pathname of MOUSE.INI when the MOUSE environ is not set.
;
; Entry: none
;
; Exit:  Carry Clear => String created
;        Carry Set => Not successful
;        DS:SI = pointer to string in MouseIniPath
;
; Alters: AX, BX, CX, DI, SI, ES
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

GetDefaultPath	proc	near

ifdef	V820
if	comdrv

	mov	ah,30h			; Get DOS version number
	int	21h
	cmp	al,3			; Check major version number
	jb	OlderDOS

NewerDOS:				; DOS 3.0 or later
	mov	ax,cs:[2Ch]		; Get Environment segment
	mov	es,ax
	assume	es:nothing
	xor	ax,ax
	mov	di,ax			; Find end of Environment
	mov	cx,ax

@@:
	dec	cx
	repne scasb
	cmp	cx,0
	je	DefaultNotFound		; Jif end not found
	cmp	byte ptr es:[di],0	; Test for two consecutive zeros
	jne	@B			; Jif zeros not found
	add	di,3
	cmp	byte ptr es:[di],0	; Is the invocation path present?
	je	DefaultNotFound		;  No - done
	mov	si,di			; Save start of invocation path
	mov	cx,80h
	repne scasb   			; Find end of invocation path
	dec	di
	std
	mov	al,'\'
	mov	cx,80h
	repne scasb			; Find last '\' character
	cld
	add	di,2			; Move to right of last '\'
	mov	cx,di			; Get length of path
	sub	cx,si
else	; sysdrv
	les	si,[ptrsav]		; ES:SI points to structure
	assume	es:nothing
	les	si,dword ptr es:[si].pBPB ; ES:SI points to config.sys
					; command line string
	assume	es:nothing
	mov	al,' '
	mov	di,si
	mov	cx,80h
	repne scasb   			; Find end of invocation path
	mov	cx,di			; Get length of path
	sub	cx,si
	std	
	mov	al,'\'
	repne scasb			; Find last '\' character
	cld
	cmp	cx,0
	je	@F
	add	di,2			; Move to right of last '\'

@@:
	mov	cx,di			; Get length of path
	sub	cx,si
endif	; sysdrv
else	; NOT V820

	mov	ah,30h			; Get DOS version number
	int	21h
	cmp	al,3			; Check major version number
	jb	OlderDOS

NewerDOS:				; DOS 3.0 or later
	mov	ax,cs:[2Ch]		; Get Environment segment
	mov	es,ax
	assume	es:nothing
	xor	ax,ax
	mov	di,ax			; Find end of Environment
	mov	cx,ax

@@:
	dec	cx
	repne scasb
	cmp	cx,0
	je	DefaultNotFound		; Jif end not found
	cmp	byte ptr es:[di],0	; Test for two consecutive zeros
	jne	@B			; Jif zeros not found
	add	di,3
	cmp	byte ptr es:[di],0	; Is the invocation path present?
	je	DefaultNotFound		;  No - done
	mov	si,di			; Save start of invocation path
	mov	cx,80h
	repne scasb   			; Find end of invocation path
	dec	di
	std
	mov	al,'\'
	mov	cx,80h
	repne scasb			; Find last '\' character
	cld
	add	di,2			; Move to right of last '\'
	mov	cx,di			; Get length of path
	sub	cx,si

endif	; NOT V820

	mov	di,offset MOUSE:MouseIniPath
	push	ds			; Copy path into MOUSE_INI_PATH
	mov	ax,es
	mov	ds,ax
	pop	es
	assume	es:MOUSE
	assume	ds:nothing
	rep movsb
	mov	ax,es
	mov	ds,ax
	assume	ds:MOUSE
	jmp	short DefaultFound

OlderDOS:				; Before DOS 3.0
	mov	ax,ds
	mov	es,ax
	assume	es:MOUSE
	mov	di,offset MOUSE:MouseIniPath
	mov	byte ptr [di],'C'	; Assume C: is boot drive
	mov	ah,19h			; Get current driver
	int	21h
	cmp	al,2			; Is drive C: or larger
	ja	@F			;  Yes - skip
	mov	byte ptr [di],'A'	; Boot drive must be A:

@@:
	mov	byte ptr [di+1],':'	; Add 'drive letter:\' to path
	mov	byte ptr [di+2],'\'
	add	di,3

DefaultFound:
	mov	si,offset MOUSE:MouseIni ; Add filename to path
	mov	cx,MouseIniLen
	rep movsb
	mov	si,offset MOUSE:MouseIniPath
	clc				; Flag found
	ret

DefaultNOTFound:
	stc				; Flag not found
	ret

GetDefaultPath	endp


code	ends

	end
