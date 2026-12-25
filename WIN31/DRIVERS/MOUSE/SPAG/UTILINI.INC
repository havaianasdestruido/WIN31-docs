;	public	ReadIniFile, SearchForString, FindEqualSign
;	public	GetDOSPath, NextDOSPath, GetInvokePath, MakeFullPath
;	public	InitInputBuffer, OpenFile, CloseFile, GetFileSize
;	public	MoveToNextLine, SkipSpaces

;**************************************************************************
;
;[mouse]
;MouseType=Bus - Serialn - Inportn - MSX - PS/2	(1 <= n <= 4;  1 = DEFAULT)
;Language=English - French - Dutch - German - 
;	 Swedish - Finnish - Spanish - Portuguese -
;	 Italian - Korean - Japanese		(English = DEFAULT)
;
;HorizontalSensitivity=n			(0 <= n <= 100;  50 = DEFAULT)
;VerticalSensitivity=n				(0 <= n <= 100;  50 = DEFAULT)
;DoubleThreshold=n				(0 <= n <= 100;  50 = DEFAULT)
;ActiveAccelerationProfile=n			(1 <= n <= 4;    2 = DEFAULT)
;InterruptRate=n				(1 <= n <= 4;    1 = DEFAULT)
;CursorDisplayDelay=n				(0 <= n <= 255;  0 = DEFAULT)
;
;Memory=LowMem - HiMem - EMM			(LowMem = DEFAULT)
;
;HardwareCursorSupport=TRUE - FALSE		(TRUE = DEFAULT)
;ForceDefaultCursor=ON - OFF			(OFF = DEFAULT)
;PhoenixBIOS=TRUE - FALSE			(FALSE = DEFAULT)
;
;
;RotationAngle=n				(0 <= n <= 359;  0 = DEFAULT)
;PrimaryButton=n				(1 <= n <= 4;    1 = DEFAULT)
;SecondaryButton=n				(1 <= n <= 4;    3 = DEFAULT)
;
;ClickLock=ON - OFF				(OFF = DEFAULT)
;
;[DOSPointer]
;PointerSize=Small - Medium - Large		(Small = DEFAULT)
;PointerColor=Normal - Reverse - Inverse	(Normal = DEFAULT)
;Grow=ON - OFF					(OFF = DEFAULT)
;Threshold=n					(0 <= n <= 64K;  0 = DEFAULT)
;Delay=n					(0 <= n <= 64K;  0 = DEFAULT)
;
;[WindowsPointer]
;PointerSize=Small - Medium - Large		(Small = DEFAULT)
;PointerColor=Normal - Reverse - Inverse	(Normal = DEFAULT)
;Threshold=n					(0 <= n <= 64K;  0 = DEFAULT)
;Delay=n					(0 <= n <= 64K;  0 = DEFAULT)
;
;[AccelerationProfilen]				(1 <= n <= 4;  no defaults)
; Label=name of curve n				(16 byte or less string)
; Movement=m1 m2 ... mk				(1 <= k <= ??; no defaults)
; Factor=l1 l2 ... lk				(mk is an integer and
;						 lk is a floating pt x.xx
;**************************************************************************

;
; E Q U A T E S
;

BUFFERSIZE	equ	100h

TAB		equ	9
SPACE		equ	' '


	include	inistr.inc


;
; V A R I A B L E S
;

INICURVECOUNTS	equ	0
INICURVESTEPS	equ	1
INICURVEFACTORS	equ	INICURVESTEPS + MAX_COUNTS
INICURVENAMES	equ	INICURVEFACTORS + MAX_COUNTS
INICURVEOTHERS	equ	INICURVENAMES + MAX_NAME_LEN

; IniCurveData must remain in this order

IniCurveNum	db	0				; Current curve number
IniCurveData	db	0				; Curve (step) counts
		db	MAX_COUNTS dup (07Fh)		; Steps
		db	MAX_COUNTS dup (ACCEL_SCALAR)	; Scale factors
		db	MAX_NAME_LEN dup (0)		; Curve name
		db	0				; Curve factor counts

handle		dw	0		; File handle
filesize	dw	0		; File length
InputBuffer	db	BUFFERSIZE dup (?)
EndOfBuffer	dw	offset MOUSE:EndOfBuffer; End of input buffer


;**************************************************************************
; ReadIniFile - Read data from MOUSE.INI file into InputBuffer.
;
;  Entry: DI = Offset MOUSE:InputBuffer
;	  SI = current position in InputBuffer
;	  [filesize] = number of bytes in MOUSE.INI
;	  [handle] = handle to MOUSE.INI
;
;  Exit:  The next line from MOUSE.INI is placed at the beginning of
;         InputBuffer.  All chars are converted to lower case.
;         Carry set => nothing to read from MOUSE.INI
;	  Carry clear => no error, read OK
;	  SI = start of InputBuffer
;	  [filesize] = number of bytes left in MOUSE.INI after the read
;
;  Alters: AX, BX, CX, DX, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ReadIniFile	proc	near

; shift data to beginning of buffer
	mov	ax,[EndOfBuffer]
	sub	ax,di
	mov	bx,si			; Get distance between start and end
	sub	bx,di			; This is the amount to read
	sub	ax,bx			; Calc number of bytes to move
	jz	@F			; Jif buffer empty
	mov	cx,ax
	rep movsb
@@:
	mov	di,offset MOUSE:InputBuffer ; Set up empty buffer situation
	mov	si,di
	add	si,ax
	cmp	bx,[filesize]		; Enough data left in file
	jbe	@F			;  Yes - skip
	mov	bx,[filesize]		; Set up to read rest of file
	mov	[EndOfBuffer],si
	add	[EndOfBuffer],bx
@@:
	cmp	[filesize],0
	je	ReadIniDone		; Jif all of file is processed

	sub	[filesize],bx		; Set filesize to remainder after read
	mov	cx,bx
	mov	bx,[handle]
	mov	dx,si
	mov	ah,3Fh
	int	21h			; Read data
	jc	ReadIniError		; Jif error

@@:
	mov	si,di
	clc				; Flag file not empty
	ret

ReadIniDone:
	cmp	di,[EndOfBuffer]	; At end of input buffer?
	jb	@B			;  No - not empty

ReadIniError:
	stc				; Flag file empty or read error
	ret

ReadIniFile	endp


;**************************************************************************
; SearchForString - Search through a list of strings for a match to the
;		    current string.
;
; Entry: SI = Top of list of possible strings
;	 DI = Current position in InputBuffer
;
; Exit:  Carry set => no string found
;	 Carry clear => string found
;	 DX = index of string found
;	 SI = Character after found string in InputBuffer
;    or       Value of DI when routine was called if no string found
;
; Alters: AX, BX, CX, DX, SI, DI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

SearchForString	proc	near

	mov	bx,di			; Save DI
	xchg	di,si
	call	SkipSpaces		; Skip leading spaces
	jc	NoStringFound		; Jif EOF
	cmp	al,0Dh			; Carriage Return?
	je	NoStringFound		;  Yes - done
	cmp	al,0Ah			; Line Feed?
	je	NoStringFound		;  Yes - done

;	Compare next string with each possible entry

	xchg	di,si

	mov	bx,di			; Save Current position in InputBuffer
	xor	dx,dx			; Clear string count
	mov	ch,dl			; Clear upper byte of count

CompareString:
	lodsb				; Get string length
	cmp	al,0			; At end of string table?
	je	NoStringFound		;  Yes - done
	mov	cl,al

CompareNextChar:
	mov	al,es:[di]		; Get input char
	cmp	al,'Z'			; Convert to lower case if needed
	ja	@F
	cmp	al,'A'
	jb	@F
	add	al,20h

@@:
	mov	ah,[si]			; Get table char
	cmp	ah,'Z'			; Convert to lower case if needed
	ja	@F
	cmp	ah,'A'
	jb	@F
	add	ah,20h

@@:
	cmp	al,ah			; Do these characters match
	jne	@F			; Jif strings don't match
	inc	di
	inc	si
	loop	CompareNextChar		; Check next character
	mov	si,di			; Point SI to char after found string
	clc				; Flag string found
	ret

@@:
	mov	di,bx			; Reset DI
	add	si,cx			; Skip rest of string
	inc	dl			; Set current string count
	jmp	CompareString		; Check next string
	
NoStringFound:
	mov	si,bx			; Restore SI
	stc				; Flag string not found
	ret

SearchForString	endp


;**************************************************************************
; FindEqualSign - Search for equal sign and place SI after the equal sign or
;		  if the char before SI is a ']' return OK.
;
; Entry: SI = Current position in InputBuffer
;
; Exit:  Carry set => no equal sign found
;	 Carry clear => equal sign found
;	 SI = Character after found equal sign in InputBuffer,
;    or       Original position in InputBuffer if ']' found,
;    or       First non-space character in InputBuffer beginning at original
;		SI value.
;
; Alters: AX, CX, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

FindEqualSign	proc	near

	cmp	si,offset MOUSE:InputBuffer ; Is SI at beginning of buffer?
	je	@F			    ;  Yes - don't look for ']'
	dec	si
	cmp	byte ptr [si],']'	; Is char before SI a ']'?
	je	EqualFound		;  Yes - done
	inc	si

@@:
	call	SkipSpaces
	cmp	al,'='			; Equal Sign?
	jne	EqualNotFound		;  No - equal not found

EqualFound:
	inc	si			; Skip over equal sign
	clc				; Flag Equal found
	ret

EqualNotFound:
	stc				; Flag equal sign not found
	ret

FindEqualSign	endp


;**************************************************************************
; MoveToNextLine - Move to the beginning of the next line.
;
; Entry: SI = Current position in InputBuffer
;
; Exit:  Carry set => End of File
;	 Carry clear => Next line found
;	 SI = First character of next line in InputBuffer
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

MoveToNextLine	proc	near

@@:
	cmp	si,[EndOfBuffer]	; At end of input buffer?
	jae	FillBuffer		;  Yes - done
	lodsb
	cmp	al,0Ah			; Skip until CR or LF
	je	@F
	cmp	al,0Dh
	jne	@B

@@:
	cmp	si,[EndOfBuffer]	; At end of input buffer?
	jae	FillBuffer		;  Yes - done
	lodsb
	cmp	al,0Ah			; Skip all CR and LF's
	je	@B
	cmp	al,0Dh
	je	@B

	dec	si			; Back SI up (LODSB moved it one too many)
	clc				; Flag next line found
	ret

FillBuffer:
	mov	di,offset MOUSE:InputBuffer ; Fill the buffer
	mov	si,[EndOfBuffer]
	call	ReadIniFile
	jnc	MoveToNextLine		; Jif data was put in buffer
	ret				; Return EOF

MoveToNextLine	endp


;**************************************************************************
; SkipSpaces - Skip all space characters.
;
; Entry: SI = Current position in InputBuffer
;
; Exit:  Carry set => End of File
;	 Carry clear => Non-space character found
;	 SI = Pointer to first character after spaces in InputBuffer
;	 AL = First character after spaces
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

SkipSpaces	proc	near

	cmp	si,[EndOfBuffer]
	jb	@F
	call	ReadIniFile
	jnc	@F
	ret			; Return Error (carry set)

@@:
	lodsb
	cmp	al,SPACE	; Skip spaces
	je	SkipSpaces
	cmp	al,TAB		; Skip tabs
	je	SkipSpaces

	dec	si		; Back up SI one
	clc			; Return no error
	ret

SkipSpaces	endp


if	comdrv
;**************************************************************************
; GetDOSPath - Return a pointer to the DOS Environment Path.
;
; Entry: DS:SI = pointer to path header ("PATH=", "INIT=", "MOUSE=", etc)
;	 CX = length of path header
;
; Exit:  Carry Clear => DOS Environment Path found
;        Carry Set => DOS Environment Path not found
;        ES:DI = Pointer to DOS Environment Path.
;
; Alters: AX, CX, DX, DI, SI, ES
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

GetDOSPath	proc	near

	push	bx			; Save BX
	push	cx

	xor	di,di			; Determine if this is a .COM or .EXE
	mov	ax,di
	mov	cx,8
	repe scasw
	cmp	cx,0
	jne	@F			; Jif .COM
	mov	ax,es
	sub	ax,10h			; PSP is located -100 hex back
	mov	es,ax
	assume	es:nothing

@@:
	mov	di,2Ch			; Enviroment segment is located at CS:2C
	mov	di,es:[di]
	mov	es,di
	assume	es:nothing
	mov	di,0
	mov	dx,si			; Save pointer to path header
	pop	cx
	mov	bx,cx			; Save length of path header

@@:					; Search for path header
	mov	si,dx
	mov	cx,bx
	repz	cmpsb
	cmp	cx,0			; Found?
	je	@F			;  Yes - skip
	mov	al,0			; Find terminating NULL
	mov	cx,1000h
	repnz	scasb
	cmp	byte ptr es:[di],0	; Environment terminated?
	jne	@B			;  No - continue looking for 'PATH='
	pop	bx
	stc				; Flag error
	ret

@@:
	pop	bx
	clc				; Flag PathString found
	ret

GetDOSPath	endp


;**************************************************************************
; NextDOSPath - Return a copy of the next path in the DOS Environment Path.
;
; Entry: ES:DI = Pointer to beginning of next path in the DOS Environ Path.
;        DS:SI = Pointer to destination buffer for copy
;
; Exit:  Carry Clear => DOS Environment Path found
;        Carry Set => DOS Environment Path not found
;        ES:DI = Pointer to next DOS Environment Path
;        DS:SI = Pointer to destination buffer for copy
;	 CX = Length of returned DOS Environment Path 
;
; Alters: AX, CX, DI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

NextDOSPath	proc	near

	xor	cx,cx			; Clear path length
	cmp	byte ptr es:[di],cl
	je	NoDOSPath
	push	si			; Save destination

@@:
	mov	al,es:[di]		; Get byte of path
	inc	di
	cmp	al,SPACE		; Skip leading white space
	jbe	@B
	cmp	al,';'
	je	@B
	dec	di

@@:
	mov	al,es:[di]		; Get next byte of path
	cmp	al,0			; Terminator found?
	je	@F			;  Yes - done
	inc	di
	cmp	al,';'			; Terminator found?
	je	@F			;  Yes - done
	cmp	al,SPACE		; Terminator found?
	jbe	@F			;  Yes - done
	mov	MOUSE:[si],al		; Copy byte to destination
	inc	si
	inc	cx			; Increment length
	jmp	@B			; Loop - get next byte

@@:
	mov	byte ptr MOUSE:[si],0	; Null terminate the string
	pop	si			; Restore SI
	clc				; Flag path found

	ret

NoDOSPath:
	stc				; Flag no path found
	ret

NextDOSPath	endp


;**************************************************************************
; MakeFullPath - Concatinates the filename at DS:BX to the path pointed at
;		 DS:SI.
;
; Entry: DS:BX = Pointer to filename (NULL terminated)
;	 DS:SI = Pointer to path
;	 CX    = Length of path
;
; Exit:  DS:BX = Pointer to filename
;	 DS:SI = Pointer to path and filename
;	 CX    = Length of path
;
; Alters: AX
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

MakeFullPath	proc	near

	push	bx			; Save environment
	push	si
	push	di
	push	es
	mov	di,si			; Point ES:DI to end of path
	mov	ax,ds
	mov	es,ax
	assume	es:MOUSE
	cmp	cx,0			; No path?
	je	@F			;  Yes - skip
	add	di,cx
	dec	di			; Back up and check for '\'
	mov	al,es:[di]
	inc	di
	cmp	al,'\'
	je	@F			; Jif '\' present
	mov	byte ptr es:[di],'\'	; Put '\' in filename
	inc	di

@@:
	mov	al,[bx]			; Get a char from the filename
	stosb				; Add char to path
	inc	bx
	cmp	al,0			; End of filename?
	jne	@B			;  No - Get next char

	pop	es			; Restore environment
	assume	es:nothing
	pop	di
	pop	si
	pop	bx
	ret

MakeFullPath	endp
endif	; comdrv


;**************************************************************************
; InitInputBuffer - Read the first buffer of information into the input
;		    buffer.
;
; Entry: DS:DI = Pointer to input buffer
;
; Exit:  Carry Clear => Buffer read successfully
;        Carry Set => Not successful
;	 DS:DI = SI = Pointer to input buffer
;	 [filesize] = number of bytes in file after the read
;
; Alters: AX, BX, CX, DX, SI, ES
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

InitInputBuffer	proc	near

	call	GetFileSize		; Get file length
	jc	@F			; Jif error
	mov	si,di
	add	si,BUFFERSIZE
	mov	[EndOfBuffer],si	; Save offset to end of buffer
	mov	ax,ds
	mov	es,ax
	assume	es:MOUSE
	call	ReadIniFile		; Fill the input buffer

@@:
	ret

InitInputBuffer	endp


;**************************************************************************
; OpenFile - Opens a file.
;
; Entry: DS:SI = Pointer to path and filename
;
; Exit:  Carry Clear => File opened
;        Carry Set => Not successful
;	 DS:SI = Pointer to path and filename
;	 AX = File handle
;
; Alters: AX, DX
;
;**************************************************************************

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

OpenFile	proc	near

	mov	dx,si			; Pointer to filename
	mov	ax,3D00h		; Open file (ReadOnly)
	int	21h
	ret

OpenFile	endp


;**************************************************************************
; CloseFile - Closes the a file.
;
; Entry: BX = File handle
;
; Exit:  Carry Clear => File closed
;        Carry Set => Not successful
;
; Alters: AX, BX
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

CloseFile	proc	near

	mov	ax,3E00h		; Close the file
	int	21h
	ret

CloseFile	endp


;**************************************************************************
; GetFileSize - Calculates opened file's length.
;
; Entry: [handle] = File handle
;        [filesize] = Size of file in bytes
;
; Exit:  Carry Clear => Size determined
;        Carry Set => Not successful
;
; Alters: AX, BX, CX, DX
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

GetFileSize	proc	near

	mov	bx,[handle]		; Get file size by moving to EOF
	mov	ax,4202h
	xor	cx,cx
	mov	dx,cx
	int	21h
	jc	Error			; Jif error
	cmp	dx,0
	jne	Error			; Jif file > 64K in size
	mov	[filesize],ax		; Save file size

	mov	bx,[handle]		; Move back to TOF
	mov	ax,4200h
	int	21h
;	jc	Error			; Jif error
	ret

Error:
	stc				; Flag error
	ret

GetFileSize	endp


;**************************************************************************
; SetIniLanguage - Parse MOUSE.INI file for language type.  Setup text
;                  for language if a language is found and it is not ENGLISH.
;
; Entry: none
;
; Exit:  none
;
; Alters: BX, CX, DX
;
;**************************************************************************

	assume  cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetIniLanguage	proc	near

	push	ax			; Save environment
	push    di
	push    si
	push    es
	mov	di,offset MOUSE:InputBuffer
	call	InitInputBuffer
	jc	SetIniDone

IniReadLoop:
	mov	si,offset MOUSE:IniMsgTable
	add	si,ParseStringsOffset
	mov	si,[si]
	call	SearchForString		; Search for matching string
	jc	@F
	cmp	dl,1			; 'Language' found?
	je	LangFound		;  Yes - determine which language

@@:
	call	MoveToNextLine		; Move to beginning of next line
	mov	di,offset MOUSE:InputBuffer
	call	ReadIniFile		; Read data into the buffer
	jnc	IniReadLoop		; Jif not done
	jmp	short SetIniDone

LangFound:
	call	FindEqualSign		; Find equal sign
	jc	SetIniDone		; Jif no equal sign
	mov	di,si
	mov	si,offset MOUSE:IniMsgTable
	add	si,LanguageTypesOffset
	mov	si,[si]
	call	SearchForString		; Search for matching language string
	jc	SetIniDone		; Jif no matching string found

	mov	ax,dx			; Move language to AX
	cmp	ax,0			; English?
	je	SetIniDone		;  Yes - done
	mov	cx,IniTableSize		; Get length of language table
	mul	cl			; Move to start of desired table
	mov	di,offset MOUSE:IniMsgTable	; Point to ES:DI to destination
	mov	si,di			; Point DS:SI to source (English table)
	add	si,ax
	rep	movsb			; Move language table to English table

SetIniDone:
	pop     es
	pop     si
	pop     di
	pop	ax
	ret

SetIniLanguage	endp
