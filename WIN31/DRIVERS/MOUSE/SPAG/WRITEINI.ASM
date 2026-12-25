;
; I N C L U D E S
;
;
	include	versnums.inc
	include version.inc

MAX_COUNTS	equ	32
ACCEL_SCALAR	equ	16
MAX_NAME_LEN	equ	16
; Code is dependent on MAX_NAME_LEN being 16 in length
.errnz	(MAX_NAME_LEN - 16)


MOUSE	group	code, _TEXT

code	segment	word public 'CODE'

	public	_UpdateMouseINI

ifdef	V820A
	extrn	FindMousePath:near
endif	; V820A

	include	utilini.inc

ifdef	LCD
MOUSEVARS		equ	22
LCDVARS			equ	5
else	; NOT LCD
MOUSEVARS		equ	20
LCDVARS			equ	0
endif	; NOT LCD

OpSIZE_ActiveArrays	equ	0144h
; Code is dependent on OpSize_ActiveArrays being even length
.ERRNZ	(OpSIZE_ActiveArrays AND 1)

MOUSEHEADERLENGTH	equ	9

Fractions	db	 0,  6, 13, 19, 25, 31, 38, 44
		db	50, 56, 63, 69, 75, 81, 88, 94

MouseHeader	db	"[mouse]", 0Dh, 0Ah

ifdef	LCD
DestroyData	db	0
endif	; LCD

TempHandle	dw	0
LabelFound	db	MOUSEVARS dup (0)
TempFilename	db	BUFFERSIZE dup (0)
OutputBuffer	db	BUFFERSIZE dup (?)
MouseValues	db	MOUSEVARS+1+2*LCDVARS dup (0FFh)


;**************************************************************************
; _UpdateMouseINI - Changes MOUSE.INI to reflect the specified values.
;
;	It searches for MOUSE.INI, if it doesn't find it, it creates it.
;	It then modifies it as specified in the MOUSE.INI values passed in.
;	If a MOUSE.INI value is -1, it doesn't change that entry in
;	MOUSE.INI.
;
; Entry: [BP+6]  = Pointer to MOUSE.INI values
;	 [BP+10] = Length of MOUSE.INI values
;	 
; Exit:  Carry Clear => MOUSE.INI updated successfully
;        Carry Set => Not successful
;
; Alters: AX, BX, CX, DX, DI, SI, ES
;
;**************************************************************************

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

_UpdateMouseINI	proc	far

	push	bp
	mov	bp,sp
	cld
	push	ds			; Save environment
	push	es

	mov	ax,cs			; DS = ES = Data Segment
	mov	ds,ax
	assume	ds:MOUSE
	mov	es,ax
	assume	es:MOUSE

	mov	di,offset MOUSE:LabelFound ; Set LabelFound to FALSE (0)
	mov	cx,MOUSEVARS
	xor	al,al
	rep	stosb
	push	ds
	call	FindMouseINI		; Find and open MOUSE.INI
	assume	ds:nothing
	cmp	ax,0			; MOUSE.INI found?
	jne	CreateTempMOUSE		;  Yes, go modify existing file
	call	CreateMouseINI		;  No, Create and open MOUSE.INI
	jnc	CreateTempMouse		; Jif no error
	pop     ds
	assume  ds:MOUSE

ToUpdateError:
	jmp     UpdateError

;-----------------------------------------------------------------------
; Create a temporary file with the path of MOUSE.INI, with the 
; name MOUSE.$$$
;-----------------------------------------------------------------------
CreateTempMOUSE:
	assume	ds:nothing

	mov	di,offset MOUSE:TempFilename
@@:
	lodsb				; Create MOUSE.$$$ pathname
	stosb
	cmp	al,0
	jne	@B
	pop	ds
	assume	ds:MOUSE
	sub	di,4
	mov	word ptr MOUSE:[di],'$$'
	mov	byte ptr MOUSE:[di+2],'$'
	mov	dx,offset MOUSE:TempFilename ; Create MOUSE.$$$
	xor	cx,cx			; Read/Write normal file
	mov	ah,3Ch
	int	21h
	jc	ToUpdateError
	mov	[TempHandle],ax		; Save filehandle

	mov	di,offset MOUSE:MouseValues ; Initialize table
	mov	cx,MOUSEVARS+1+2*LCDVARS
	mov	al,0FFh
	rep stosb

	mov	ax,[bp+8]		; Copy MOUSE.INI values to local buffer
	mov	ds,ax
	assume	ds:nothing
	mov	si,[bp+6]
	mov	di,offset MOUSE:MouseValues
	mov	cx,[bp+10]
	rep movsb
	cmp	word ptr [bp+10],11
	jb	@F
	dec	word ptr [bp+10]	; Adjust for Rotation Angle being a word

@@:
	cmp	word ptr [bp+10],MOUSEVARS ; Make sure the number of values is
	jbe	@F			   ;  within range (0 to MOUSEVARS)
	mov	word ptr [bp+10],MOUSEVARS

@@:
	mov	ax,es
	mov	ds,ax
	assume	ds:MOUSE

	mov	di,offset MOUSE:InputBuffer ; Set up empty buffer situation
	call	InitInputBuffer		; Get MOUSE.INI size and read first buffer
	jnc	ReadLoop
	jmp	FileRead		; Jif EOF

ReadLoop:
	mov	si,offset MOUSE:IniMsgTable
	add	si,ParseStringsOffset	; Get address of labels
	mov	si,[si]
	call	SearchForString
	jc	CopyToEOL		; Jif line contains unknown information
	call	FindEqualSign
	jc	CopyToEOL		; Jif line contains unknown information
	mov	bx,dx
	inc	byte ptr MOUSE:LabelFound[bx] ; Flag label found

@@:
	cmp	si,[EndOfBuffer]	; Skip spaces
	je	@F
	lodsb
	cmp	al,' '
	je	@B

@@:
	dec	si
	mov	cx,si			; Calc length of label + '='
	mov	di,offset MOUSE:InputBuffer
	sub	cx,di
	mov	si,di
	mov	di,offset MOUSE:OutputBuffer

ifdef	LCD
	cmp	byte ptr [DestroyData],0
	je	@F
	call	AddCRLF
	mov	byte ptr [DestroyData],0

@@:
endif	; LCD

	rep	movsb			; Copy thru '=' into output buffer
	call	WantEntryChanged	; Do we what to change this entry?
	jc	CopyToEOL2		;  No - skip this entry
	push	si
	call	AddNewValue		; Write new value into output buffer
	pop	si
	dec	si			
	lodsb

ifdef	LCD
	cmp	al,']'
	jne	@F
	inc	[DestroyData]

@@:
endif	; LCD

	cmp	al,'='
	jne	EndOfLine

@@:
	cmp	si,[EndOfBuffer]	; Skip old value
	je	EndOfLine
	lodsb
	cmp	al,';'
	je	@F
	cmp	al,'0'
	jae	@B
	jmp	short @F
	
CopyToEOL:
	mov	di,offset MOUSE:OutputBuffer

CopyToEOL2:
	cmp	si,[EndOfBuffer]	; Setup output buffer
	je	EndOfLine
	lodsb

@@:
ifdef	LCD
	cmp	byte ptr [DestroyData],0
	jne	ddata1
	stosb

ddata1:
else	; NOT LCD
	stosb
endif	; NOT LCD

	cmp	si,[EndOfBuffer]	; Copy rest of line into OutputBuffer
	je	EndOfLine
	lodsb
	cmp	al,0Dh
	je	@F
	cmp	al,0Ah
	jne	@B

@@:
ifdef	LCD
	cmp	byte ptr [DestroyData],0
	jne	ddata2
	stosb

ddata2:
else	; NOT LCD
	stosb
endif	; NOT LCD

	cmp	si,[EndOfBuffer]	; Copy Carriage Returns and Line Feeds
	je	EndOfLine
	lodsb
	cmp	al,0Dh
	je	@B
	cmp	al,0Ah
	je	@B
	dec	si

EndOfLine:
	call	WriteOutput		; Write Output buffer
	jc	UpdateError
	mov	di,offset MOUSE:InputBuffer ; Reset DI
	call	ReadIniFile		; Fill the input buffer
	jc	FileRead		; Jif EOF
	jmp	ReadLoop		; Jif not EOF, Read next line

FileRead:				; Check for missing labels
	xor	bx,bx
	mov	si,offset MOUSE:IniMsgTable
	add	si,ParseStringsOffset
	mov	si,[si]

CheckNextLabel:
	mov	di,offset MOUSE:OutputBuffer
	push	bx
	lodsb				; Get length of next variable
	xor	ah,ah
	cmp	byte ptr MOUSE:LabelFound[bx],0 ; Was label written?
	jne	SkipLine		;  Yes - skip
	call	WantEntryChanged	; Do we what to change this entry?
	jc	SkipLine		;  No - skip this entry
	mov	cx,ax			; Copy label to output buffer
	rep	movsb
	dec	si			; Check for "[...]"
	lodsb
	cmp	al,']'
	je	@F			; Don't add '=' after "[..]"
	mov	al,'='			; Add '=' to output buffer
	stosb

@@:
	mov	dx,bx
	push	si
	call	AddNewValue		; Write new value into output buffer
	pop	si
	call	AddCRLF			; Add Carriage Return/Line Feed
	call	WriteOutput		; Write OutputBuffer
	jmp	short NextLabel

SkipLine:
	add	si,ax			; Skip this label

NextLabel:
	pop	bx
	inc	bx			; Move to next entry in LabelFound
	cmp	bx,[bp+10]
	jb	CheckNextLabel		; Jif more entries in LabelFound

	mov	bx,[TempHandle]		; Close MOUSE.$$$
	call	CloseFile
	mov	bx,[Handle]		; Close MOUSE.INI
	call	CloseFile
	push	ds

ifdef	V820A
	call	FindMousePath
else	; NOT V820A
	call	GetMousePath		; Get point to MOUSE.INI
endif	; NOT V820A

	assume	ds:nothing
	mov	dx,si
	mov	ah,41h			; Delete MOUSE.INI
	int	21h
	push	es			; Swap ES and DS
	mov	ax,ds
	mov	es,ax
	assume	es:nothing
	pop	ds
	assume	ds:MOUSE
	mov	di,dx
	mov	dx,offset MOUSE:TempFilename
	mov	ah,56h
	int	21h			; Rename MOUSE.$$$ to MOUSE.INI
	pop	ds
	assume	ds:MOUSE

UpdateError:
	assume	ds:MOUSE
	pop	es			; Restore environment
	assume	es:nothing
	pop	ds
	assume	ds:nothing
	pop	bp
	ret

_UpdateMouseINI	endp



;**************************************************************************
; FindMouseINI - find and open the MOUSE.INI file.
;
; The MOUSE.INI path is retrieved from the mouse driver and this file is
; then opened.
;
; Entry: nothing
;
; Exit:  AX = file handle = [handle]
;	 AX = 0 => MOUSE.INI not found
;	 DS:SI = Pointer to buffer for full pathname
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

FindMouseINI	proc	near

ifdef	V820A
	call	FindMousePath
else	; NOT V820A
	call	GetMousePath		; Get path from mouse driver
endif	; NOT V820A

	assume	ds:nothing
	jc	NotFound		; Jif no path
	call	OpenFile		; Try to open file
	jc	NotFound		; Jif not successful
	mov	[handle],ax		; Save file handle
	push	ds
	push	es
	pop	ds
	assume	ds:MOUSE
	call    SetIniLanguage          ; Set up localization strings
	pop	ds
	assume  ds:nothing
	ret

NotFound:
	xor	ax,ax			; Flag not found
	mov	[handle],ax		; Save file handle
	ret

FindMouseINI	endp



ifndef	V820A
;**************************************************************************
; GetMousePath - Ask mouse driver for pointer to MOUSE.INI path
;
; Entry: nothing
;
; Exit:  DS:SI = Pointer to buffer for full pathname
;
; Alters: AX, DX, SI, DS
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

GetMousePath	proc	near

	push	es
	mov	ax,52		; Set DS:SI to MOUSE.INI path
	int	33h
	assume	es:nothing
	mov	si,dx
	cmp	byte ptr es:[si],0	; Is MOUSE.INI defined?
	je	NoMousePath		;  No - error
	mov	ax,es
	mov	ds,ax
	assume	ds:nothing
	clc			; Flag no error
	pop	es
	assume	es:MOUSE
	ret

NoMousePath:
	assume	es:nothing
	stc			; Flag error
	pop	es
	assume	es:MOUSE
	ret

GetMousePath	endp
endif	; NOT V820A


;**************************************************************************
; CreateMouseINI - Creates and opens MOUSE.INI.
;
; Entry: DS:SI = Pointer to full path name of MOUSE.INI
;	 
; Exit:  Carry Clear => MOUSE.INI created successfully
;        Carry Set => Not successful
;	 DS:SI = Pointer to full path name of MOUSE.INI
;	 [handle] = file handle
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:nothing, es:MOUSE, ss:nothing

CreateMouseINI	proc	near

	push	ds
	mov	dx,si
	xor	cx,cx			; Create a Read/Write normal file
	mov	ah,3Ch
	int	21h			; Create MOUSE.INI
	jc	CreateError		; Jif error
	mov	[handle],ax

	mov	bx,ax
	mov	dx,offset MOUSE:MouseHeader
	mov	ax,es
	mov	ds,ax
	assume	ds:MOUSE
	mov	ah,40h			; Write MouseHeader to MOUSE.INI
	mov	cx,MOUSEHEADERLENGTH
	int	21h

	mov	ax,4200h		; Rewind file
	mov	bx,[handle]
	xor	cx,cx
	mov	dx,cx
	int	21h

CreateError:
	pop	ds			; Recover environment
	assume	ds:nothing
	ret

CreateMouseINI	endp


;**************************************************************************
; WriteOutput - Write contents of OutputBuffer to [TempHandle].
;
; Entry: ES:DI = Pointer to end of OutputBuffer
;	 [TempHandle] = File handle for destination of write
;	 
; Exit:  Carry Clear => OutputBuffer written successfully
;        Carry Set => Not successful
;
; Alters: AX, BX, CX, DX
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

WriteOutput	proc	near

	mov	ah,40h			; Write contents of OutputBuffer
	mov	bx,[TempHandle]
	mov	dx,offset MOUSE:OutputBuffer
	mov	cx,di
	sub	cx,dx
	int	21h

MouseTypeDone:				; Borrowing RET
	ret

WriteOutput	endp


;**************************************************************************
; AddNewValue - Adds the ASCII string associated with the specified label
;		to OutputBuffer.
;
; Entry: ES:DI = Pointer to end of OutputBuffer
;	 DX = Label index
;	 
; Exit:  DS:DI = Pointer to end of OutputBuffer
;
; Alters: AX, BX, CX, DX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

AddNewValue	proc	near

	xor	ah,ah
	mov	bx,offset MOUSE:MouseValues ; Get pointer to MOUSE.INI values
	add	bx,dx
	mov	al,MOUSE:[bx]		; Get new value

	cmp	dx,0			; MouseType?
	jne	@F			;  No - skip
	mov	si,offset MOUSE:IniMsgTable
	add	si,MouseTypesOffset
	mov	si,[si]
	push	ax
	and	al,0Fh			; Strip off port number
	dec	al			; Convert from 1-5 to 0-4
	call	CopyValue
	pop	ax			; Get port number
	mov	cl,4
	shr	al,cl
	cmp	al,0
	je	MouseTypeDone
	jmp	ConvertIntToASCII	; Add integer value to OutputBuffer

@@:
	dec	dx			; LanguageType?
	jnz	@F			;  No - skip
	mov	si,offset MOUSE:IniMsgTable
	add	si,LanguageTypesOffset
	mov	si,[si]
	jmp	CopyValue

@@:
	cmp	dx,6			; Numeric value?
	ja	@F			;  No - skip
	jmp	ConvertIntToASCII	; Add integer value to OutputBuffer

@@:
	sub	dx,7			; Memory Position?
	jnz	@F			;  No - skip
	mov	si,offset MOUSE:IniMsgTable
	add	si,MemoryTypesOffset
	mov	si,[si]
	jmp	CopyValue

@@:
	dec	dx			; Super VGA Support?
	jz	TrueFalse		;  Yes - Add "TRUE" or "FALSE"

	dec	dx			; Cursor Mask Override?
	jz	TrueFalse		;  Yes - Add "TRUE" or "FALSE"

	dec	dx			; Rotation?
	jnz	@F			;  No skip
	mov	ax,MOUSE:[bx]		; Get rotation word
	jmp	ConvertIntToASCII	; Add integer value to OutputBuffer

@@:
	inc	bx			; Adjust for word of Rotation
	mov	al,MOUSE:[bx]
	cmp	dx,2			; Numeric value?
	ja	@F			;  No - skip
	jmp	ConvertIntToASCII	; Add integer value to OutputBuffer

@@:
	sub	dx,3			; ClickLock?
	jnz	@F			;  No skip

TrueFalse:
	mov	si,offset MOUSE:IniMsgTable
	add	si,TrueFalseTypesOffset
	mov	si,[si]
	cmp	ax,0			; FALSE?
	je	AddFalse		;  Yes - copy in 'FALSE'
	mov	ax,1			; TRUE

AddFalse:
	jmp	CopyValue

ifdef	LCD
@@:
	cmp	dx,4			; Acceleration curves?
	jbe	@F
	jmp	TryLCD			;  No - Try LCD values
endif	; NOT LCD

@@:					; Acceleration curves
	dec	dx			; Convert to 0-3 from 1-4
	call	CopyInCurveData		; Copy curve data to local buffer
	push	di
	mov	di,offset InputBuffer	; Skip everything else on this line
	call	MoveToNextLine
	pop	di
	call	AddCRLF			; Add Carriage Return/Line Feed
	xor	ax,ax			; Add "Label=" to OutputBuffer
	push	si
	mov	si,offset MOUSE:IniMsgTable
	add	si,AccelKeyWordsOffset
	mov	si,[si]
	call	CopyValue
	pop	si
	mov	al,'='
	stosb
	mov	bx,offset MOUSE:IniCurveData+INICURVENAMES
	mov	cx,16

@@:
	mov	al,MOUSE:[bx]		; Copy in new Label
	inc	bx
	cmp	al,0
	je	@F
	stosb
	loop	@B

@@:
	call	AddCRLF			; Add carriage return and line feed
	mov	ax,1			; Add "Movement=" to OutputBuffer
	push	si
	mov	si,offset MOUSE:IniMsgTable
	add	si,AccelKeyWordsOffset
	mov	si,[si]
	call	CopyValue
	pop	si
	mov	al,'='
	stosb
	mov	bx,offset MOUSE:IniCurveData+INICURVESTEPS
	mov	cl,[IniCurveData]
	xor	ch,ch

@@:
	mov	al,' '			; Add movement values
	stosb
	mov	al,MOUSE:[bx]
	xor	ah,ah
	call	ConvertIntToASCII
	inc	bx
	loop	@B
	call	AddCRLF			; Add carriage return and line feed
	mov	ax,2			; Add "Factor=" to OutputBuffer
	push	si
	mov	si,offset MOUSE:IniMsgTable
	add	si,AccelKeyWordsOffset
	mov	si,[si]
	call	CopyValue
	pop	si
	mov	al,'='
	stosb
	mov	bx,offset MOUSE:IniCurveData+INICURVEFACTORS
	mov	cl,[IniCurveData]
	xor	ch,ch

@@:
	mov	al,' '			; Add factor values
	stosb
	mov	al,MOUSE:[bx]
	call	ConvertFloatToASCII	; Convert floating point to ASCII
	inc	bx
	loop	@B
	call	AddCRLF			; Add carriage return and line feed
	cmp	si,offset MOUSE:InputBuffer ; If SI is in InputBuffer then
	jb	NoCurveData		;  skip next few lines otherwise
	cmp	si,[EndOfBuffer]	;  we're done
	ja	NoCurveData
	call	AddCRLF			; Add carriage return and line feed
	push	di

@@:					; Skip lines until next keyword is found
	mov	di,si
	push	si			; Save current position
	mov	si,offset MOUSE:IniMsgTable
	add	si,ParseStringsOffset
	mov	si,[si]
	call	SearchForString		; Look for keyword
	jnc	@F			; Jif keyword found
	add	sp,2			; Clear saved position from stack
	call	MoveToNextLine		; Skip this line
	jc	AccelDone		; Jif EOF
	jmp	@B			; Check next line for keyword

@@:
	pop	si			; Beginning of found keyword

AccelDone:
	pop	di
	mov	bx,sp
	mov	ss:[bx+2],si		; Replace SI on stack with current SI

NoCurveData:

ifdef	LCD
TryLCD:
	sub	dx,5			; LCD DOS Cursor Stuff?
	jz	@F			;  Yes - skip
	dec	dx			; LCD Windows Cursor Stuff?
	jz	@F			;  Yes - process LCD
	jmp	LCDDone			;  No - done

@@:
	call	AddCRLF			; Add carriage return and line feed
	mov	al,MOUSE:[bx]		; Get distance to LCD data
	sub	ah,ah
	add	bx,ax			; Skip to LCD data
	sub	ax,ax			; Add "PointerSize=" to OutputBuffer
	push	si
	mov	si,offset MOUSE:IniMsgTable
	add	si,LCDKeyWordsOffset
	mov	si,[si]
	call	CopyValue
	pop	si
	mov	al,'='
	stosb
	mov	al,MOUSE:[bx]		; Get Pointer size
	push	si
	mov	si,offset MOUSE:IniMsgTable
	add	si,PointerSizesOffset
	mov	si,[si]
	call	CopyValue
	pop	si
	call	AddCRLF			; Add carriage return and line feed

	mov	ax,1			; Add "PointerColor=" to OutputBuffer
	push	si
	mov	si,offset MOUSE:IniMsgTable
	add	si,LCDKeyWordsOffset
	mov	si,[si]
	call	CopyValue
	pop	si
	mov	al,'='
	stosb
	mov	al,MOUSE:[bx+1]		; Get Pointer color
	push	si
	mov	si,offset MOUSE:IniMsgTable
	add	si,PointerColorsOffset
	mov	si,[si]
	call	CopyValue
	pop	si
	call	AddCRLF			; Add carriage return and line feed
	
	mov	ax,2			; Add "Grow=" to OutputBuffer
	push	si
	mov	si,offset MOUSE:IniMsgTable
	add	si,LCDKeyWordsOffset
	mov	si,[si]
	call	CopyValue
	pop	si
	mov	al,'='
	stosb
	mov	al,MOUSE:[bx+2]		; Get Grow value
	push	si
	call	TrueFalse
	pop	si
	call	AddCRLF			; Add carriage return and line feed

	mov	ax,3			; Add "Threshold=" to OutputBuffer
	push	si
	mov	si,offset MOUSE:IniMsgTable
	add	si,LCDKeyWordsOffset
	mov	si,[si]
	call	CopyValue
	pop	si
	mov	al,'='
	stosb
	mov	al,MOUSE:[bx+3]		; Get LCD Grow Threshold
	call	ConvertIntToASCII
	call	AddCRLF			; Add carriage return and line feed

	mov	ax,4			; Add "Delay=" to OutputBuffer
	push	si
	mov	si,offset MOUSE:IniMsgTable
	add	si,LCDKeyWordsOffset
	mov	si,[si]
	call	CopyValue
	pop	si
	mov	al,'='
	stosb
	mov	al,MOUSE:[bx+4]		; Get Delay
	call	ConvertIntToASCII
	jmp	AddCRLF			; Add carriage return and line feed

LCDDone:
endif	; LCD

	dec	dl			; Pheonix BIOS?
	jne	@F
	jmp	TrueFalse

@@:
	ret

AddNewValue	endp


;**************************************************************************
; CopyValue - Copies an ASCII string associated to OutputBuffer.
;
; Entry: ES:DI = Pointer to end of OutputBuffer
;	 DS:SI = Pointer to list of ASCII strings
;	 AX = Index into list
;	 
; Exit:  ES:DI = Pointer to end of OutputBuffer
;
; Alters: AX, CX, DI, SI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

CopyValue	proc	near

	mov	cx,ax			; Get index
	jcxz	CopyIt			; Jif if this is the string

@@:
	lodsb				; Get length of string
	add	si,ax			; Move to the next string
	loop	@B			; Try again

CopyIt:
	lodsb				; Get length of string
	mov	cx,ax
	rep	movsb			; Copy string to OutputBuffer
	ret
	
CopyValue	endp


;**************************************************************************
; ConvertIntToASCII - Converts an unsigned integer into and ASCII string and 
;		      places it in OutputBuffer.
;
; Entry: ES:DI = Pointer to end of OutputBuffer
;	 AX = Integer
;	 
; Exit:  ES:DI = Pointer to end of OutputBuffer
;
; Alters: AX, DX, DI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ConvertIntToASCII	proc	near

	push	cx
	cmp	ax,10000		; Determine length of ASCII string
	jae	FiveDigits
	cmp	ax,1000
	jae	FourDigits
	cmp	ax,100
	jae	ThreeDigits
	cmp	ax,10
	jae	TwoDigits
	jmp	short LastDigit

FiveDigits:
	xor	dx,dx			; Get 10,000's digit
	mov	cx,10000
	div	cx
	or	al,'0'
	stosb
	mov	ax,dx

FourDigits:
	xor	dx,dx			; Get 1000's digit
	mov	cx,1000
	div	cx
	or	al,'0'
	stosb
	mov	ax,dx

ThreeDigits:
	xor	dx,dx			; Get 100's digit
	mov	cx,100
	div	cx
	or	al,'0'
	stosb
	mov	ax,dx

TwoDigits:
	mov	cl,10			; Get 10's digit
	div	cl
	or	al,'0'
	stosb
	mov	al,ah

LastDigit:
	or	al,'0'			; Get 1's digit
	stosb
	pop	cx
	ret

ConvertIntToASCII	endp


;**************************************************************************
; ConvertFloatToASCII - Converts a floating point into and ASCII string and 
;		        places it in OutputBuffer.
;
; Entry: ES:DI = Pointer to end of OutputBuffer
;	 AL = Floating point value
;	 
; Exit:  ES:DI = Pointer to end of OutputBuffer
;
; Alters: AX, DX, DI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

ConvertFloatToASCII	proc	near

	xor	ah,ah
	push	ax
	shr	al,1			; Get integer part of factor
	shr	al,1
	shr	al,1
	shr	al,1
	call	ConvertIntToASCII
	mov	al,'.'			; Add decimal point
	stosb
	pop	ax
	and	al,0Fh			; Look up fractional part
	push	bx
	mov	bx,offset MOUSE:Fractions
	add	bx,ax
	mov	dl,MOUSE:[bx]
	pop	bx
	cmp	dl,9			; Check for special case where
	ja	@F			;  fraction < 1/10th
	mov	al,'0'			; Add extra '0' after decimal
	mov	MOUSE:[di],al
	inc	di

@@:
	mov	al,dl
	jmp	ConvertIntToASCII	; Add fractional part

ConvertFloatToASCII	endp


;**************************************************************************
; AddCRLF - Add a Carriage Return and Line Feed to the OutputBuffer.
;
; Entry: ES:DI = Pointer to end of OutputBuffer
;	 
; Exit:  ES:DI = Pointer to end of OutputBuffer
;
; Alters: AX, DI
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

AddCRLF	proc	near

	mov	al,0Dh			; Add Carriage Return/Line Feed
	stosb
	mov	al,0Ah
	stosb
	ret

AddCRLF	endp


;**************************************************************************
; CopyInCurveData - Copy data from mouse curve data record to local buffer.
;
; Entry: DX = Curve number
;	 [BP+6] = Pointer to mouse curve data
;	 
; Exit:  [IniCurveData] = Copy of mouse curve data for the specified curve
;
; Alters: AX, CX, DX
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

CopyInCurveData	proc	near

	mov	[IniCurveNum],dl	; Save curve number (0-3)
	push	ds
	push	di
	push	si
	mov	ax,[bp+8]		; Get pointer to curve data
	mov	ds,ax
	assume	ds:nothing
	mov	si,[bp+6]
	add	si,MOUSEVARS+1-4	; Skip over other MOUSE.INI values
	mov	bx,si
	add	si,dx
	mov	di,offset MOUSE:IniCurveData
	movsb				; Copy counts
	mov	ax,dx
	mov	dl,32
	mul	dl
	mov	si,bx
	add	si,4
	add	si,ax
	mov	cx,32
	rep movsb			; Copy steps
	mov	si,bx
	add	si,4+4*32
	add	si,ax
	mov	cx,32
	rep movsb			; Copy factors
	mov	si,bx
	add	si,4+8*32
	shr	ax,1
	add	si,ax
	mov	cx,16
	rep movsb			; Copy name
	pop	si
	pop	di
	pop	ds
	assume	ds:MOUSE
	ret

CopyInCurveData	endp


;**************************************************************************
; WantEntryChanged - Return whether MOUSE.INI should be updated with the
;		     value in the passed in value table.  An FFh in the
;		     table says not to change it.
;
; Entry: bx = Index into MOUSE.INI values
;	 
; Exit:  Carry set => Don't change entry
;	 Carry clear => Change entry
;
; Alters: nothing
;
;**************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

WantEntryChanged	proc	near

	push	si			; Save environment
	push	ax
	cmp	bx,MOUSEVARS-1		; Don't write PHOENIXBIOS or anything
	jae	DontWantIt		;  after it
	mov	si,offset MOUSE:MouseValues ; Get pointer to values
	add	si,bx
	cmp	bx,11			; Rotation Angle?
	je	HandleRotation		;  Yes - handle special case
	jb	@F			; Jif haven't reached Rotation Angle
	inc	si			; Skip extra byte in Rotation Angle

@@:
	cmp	byte ptr MOUSE:[si],0FFh ; Want to change this entry?
	je	DontWantIt		 ;  No - skip

WantIt:
	clc				; Flag we want to change this entry
	jmp	short WantDone

HandleRotation:
	cmp	word ptr MOUSE:[si],0FFFFh ; Want to change Rotation Angle?
	jne	WantIt			   ;  Yes - skip

DontWantIt:
	stc				; Flag we DON'T want to change this entry

WantDone:
	pop	ax			; Restore environment
	pop	si
	ret

WantEntryChanged	endp


code	ends

_TEXT	segment	word public 'CODE'
	public	VeryLastByte

VeryLastByte	label	far
_TEXT	ends

	end
