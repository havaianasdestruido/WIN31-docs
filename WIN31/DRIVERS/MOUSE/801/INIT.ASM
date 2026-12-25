	page	,132
;-----------------------------Module-Header-----------------------------;
; Module Name:	INIT.ASM
;
; SPAG specific initialization routines.
;
; Copyright (c) 1986,1987  Microsoft Corporation
;
; Exported Functions:
;	None
; Public Functions:
;	PreInitINI
; Public Data:
;	None
; General Description:
;	This module contains SPAG specific initialization procedures.
;-----------------------------------------------------------------------;


	title	Microsoft Windows SPAG Specific Init Code

	.xlist
	include cmacros.inc
	include mouse.inc
	include windefs.inc
	include init.inc
	.list

	externFP GlobalAlloc
	externFP GlobalFree
	externFP GlobalLock
	externFP GlobalUnlock
	externFP GetPrivateProfileInt
	externFP GetPrivateProfileString
	externFP _lopen
	externFP _lclose
	externFP GetDOSEnvironment
	externFP GetSystemDirectory
	externFP GetWindowsDirectory
	externFP GetSetMouseData
	externFP GetModuleFileName
	externFP WritePrivateProfileString
IFDEF	INPORTRATE
	externNP InportSetInterruptRate
ENDIF	;INPORTRATE

sBegin	Data
externB mouse_type			;Type of mouse (Inport, Serial, etc).
externB	port_number			;Port number mouse found on.
externB InitDevType			;Device type chosen.
externB InitPortNum			;Port number chosen.
externB mouse_flags			;Various flags, including existence!
externB fBallpoint			;Ballpoint presence flag.
externB	fPhoenixBIOS			;Use BL aot BH for PS/2 GetDeviceID.
externB CurrentArrays			;Current acceleration arrays.
externB CurrentNamesTable		;Current curve names.
externB	WriteBuffer			;Buffer for writing profile strings.
externW	hInst				;Instance handle of MOUSE.
externB	IniPath				;Path to MOUSE.INI.
externB	IniPathSize			;Length of INI path.
sEnd	Data

sBegin	Code
externB DefaultArrays			;Default curve data.
sEnd	Code


sBegin	Code
assumes cs,Code

externB InternationalCurveNames 	;Curve names in all languages.


MouseAppName	DB	'mouse',0		;Names section in MOUSE.INI.
WinMouseAppName	DB	'winmouse',0		;Names section in MOUSE.INI.

AccelAppName	DB	'AccelerationProfile'	;Curve data section.
AccelAppNumber	DB	'1',0
OFFSET_AppNumber	EQU	AccelAppNumber-AccelAppName
SIZE_AccelAppName	EQU	$-AccelAppName

PreInitTable	LABEL	BYTE

MouseTypeName	LABEL	BYTE
IniEntry MouseType,		STRING, ParseMouseType, 		\
		, ,			0

IniEntry PhoenixBios,		STRING, ParseBoolean,			\
	SAVEBYTE, fIniPhoenixBIOS,	1

IniEntry

MouseTable	LABEL	BYTE

IniEntry Language,			STRING, ParseLanguage,		\
	SAVEBYTE, bLanguage,		MD_LANGUAGE

IniEntry RotationAngle, 		NUMBER, DoNothing,		\
	SAVEWORD, wAngle,		MD_ANGLE

IniEntry PrimaryButton, 		NUMBER, CreateButtonMask,	\
	SAVEBYTE, bPrimaryMask, 	MD_MASKS

IniEntry SecondaryButton,		NUMBER, CreateButtonMask,	\
	SAVEBYTE, bSecondaryMask,	MD_MASKS

IniEntry ClickLock,			STRING, ParseBoolean,		\
	SAVEBYTE, fClickLock,		MD_CLICKLOCK

IF	0				;Using only 1 section in MOUSE.INI
IniEntry

WinMouseTable	LABEL	BYTE
ENDIF

IniEntry HorizontalSensitivity, 	NUMBER, ConvertSensitivity,	\
	SAVEBYTE, bHorzSensitivity,	MD_SENSITIVITY

IniEntry VerticalSensitivity,		NUMBER, ConvertSensitivity,	\
	SAVEBYTE, bVertSensitivity,	MD_SENSITIVITY

IniEntry ActiveAccelerationProfile,	NUMBER, NormalizeCurveNumber,	\
	SAVEBYTE, bActiveCurve, 	MD_CURVE

IFDEF	INPORTRATE
IniEntry InterruptRate,			NUMBER, InportSetInterruptRate,	\
	,,				0
ENDIF	;INPORTRATE

IniEntry

AccelTable	LABEL	BYTE

IniEntry <Label>,		STRING, ParseLabel,			\
		, ,			001b

IniEntry Movement,		STRING, ParseMovement,			\
	SAVEBYTE, bPrimaryMask, 	010b

IniEntry Factor,		STRING, ParseFactor,			\
	SAVEBYTE, bSecondaryMask,	100b

IniEntry

; Note that the WriteMouseType procedure will use the strings in this table
;	in order to determine what to write out to MOUSE.INI. For INPORT
;	and SERIAL, the entries must be in ascending port order to allow
;	the code in WriteMouseType to work correctly!

MouseTypeTable	LABEL	BYTE

BusMouseType	LABEL	BYTE
StringEntry	BUS,		<	     DT_BUS	>

SerialMouseType	LABEL	BYTE
StringEntry	SERIAL1,	<(1 SHL 3) + DT_SERIAL	>
StringEntry	SERIAL2,	<(2 SHL 3) + DT_SERIAL	>
StringEntry	SERIAL, 	<	     DT_SERIAL	>

InportMouseType	LABEL	BYTE
StringEntry	INPORT1,	<(1 SHL 3) + DT_INPORT	>
StringEntry	INPORT2,	<(2 SHL 3) + DT_INPORT	>
StringEntry	INPORT, 	<	     DT_INPORT	>

PS2MouseType	LABEL	BYTE
StringEntry	PS2,		<	     DT_PS2	>
StringEntry

LanguageTable	LABEL	BYTE

StringEntry	ENGLISH,	LG_ENGLISH
StringEntry	FRENCH, 	LG_FRENCH
StringEntry	DUTCH,		LG_DUTCH
StringEntry	GERMAN, 	LG_GERMAN
StringEntry	SWEDISH,	LG_SWEDISH
StringEntry	FINNISH,	LG_FINNISH
StringEntry	SPANISH,	LG_SPANISH
StringEntry	PORTUGUESE,	LG_PORTUGUESE
StringEntry	ITALIAN,	LG_ITALIAN
StringEntry

BooleanTable	LABEL	BYTE

StringEntry	TRUE,		1
StringEntry	FALSE,		0
StringEntry	YES,		1
StringEntry	NO,		0
StringEntry	ON,		1
StringEntry	OFF,		0
StringEntry

;---------------------------Public-Routine------------------------------;
; PreInitINI - Find MOUSE.INI file and process it.
;
; The MOUSE.INI file will be found and if it exists, it will be processed.
;
; Entry:
;	None
; Returns:
;	AX		Handle of memory block allocated.
; Error Returns:
;	None
; Registers Preserved:
;
; Registers Destroyed:
;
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
	assumes ss,nothing

cProc	PreInitINI,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
	localW	HMem
cBegin	PreInitINI

; Copy the english default curve names in.

.ERRNZ	LG_ENGLISH			;We assume English is first.

	mov	si,CodeOFFSET InternationalCurveNames
	mov	di,DataOFFSET CurrentNamesTable
	mov	cx,SIZE_CURVE_NAMES
	push	ds
	pop	es
	assumes es,Data
	rep	movs bptr es:[di],cs:[si]

; Copy the default curves in.

	mov	si,CodeOFFSET DefaultArrays
	mov	di,DataOFFSET CurrentArrays
	mov	cx,SIZE_ACCEL_CURVES
	rep	movs bptr es:[di],cs:[si]

; Allocate a block of memory to be used during initialization.

	mov	bx,GMEM_MOVEABLE	;Allocation flags.
	mov	ax,SIZE INIT_BLOCK+SIZE_AccelAppName
	cwd				;Size to allocate as a long.
	cCall	GlobalAlloc,<bx,dx,ax>
	or	ax,ax			;NULL handle returned?
	jz	ii_error_leave		;Yes, leave with error.
	mov	[HMem],ax		;Save handle.

	cCall	GlobalLock,<ax>		;Lock memory and get pointer to block.
	mov	cx,dx			;If lock failed, free the memory and
	or	cx,ax			; leave with an error.
	jz	ii_error_free_leave	; ...

	mov	es,dx			;Point at block of memory.
	mov	di,ax			;...
	assumes es,nothing		;...

; The first portion of the memory block is used for a MOUSE_DATA structure
;	and the accompanying acceleration curves and curve names, so set
;	up the pointers within the MOUSE_DATA structure properly.

	lea	ax,[di].AccelCurves		;Get ptr to acceleration curves.
	mov	wptr es:[di].lpCurveData,ax	;Save pointer to curves.
	mov	wptr es:[di].lpCurveData+2,dx	;...
	lea	ax,[di].CurveNames		;Get ptr to curve names.
	mov	wptr es:[di].lpszCurveNames,ax	;Save pointer to curve names.
	mov	wptr es:[di].lpszCurveNames+2,dx;...

; Find the MOUSE.INI file and fill in its full pathname in the buffer.

	call	FindIniPath		;Determine pathname of MOUSE.INI.
	jc	ii_error_unlock_leave	;Couldn't find it!

; Save the path to MOUSE.INI in our data area.

	push	di			;Save offset of block.
	lea	di,[di].PathBuffer	;ES:DI points at INI path.
	xor	bx,bx			;BX is index into arrays.

@@:
	mov	al,es:[di][bx]		;Get next byte from path.
	mov	IniPath[bx],al		;Save it in our buffer.
	inc	bx			;Update index.
	or	al,al			;Reached end of path?
	jnz	@B			;Nope, keep copying.
	pop	di			;Restore block offset.
	mov	[IniPathSize],bl	;Save size of path.

	mov	si,CodeOFFSET PreInitTable	;Point at table to use.
	mov	ax,CodeOFFSET MouseAppName	;Section to parse.
	farPtr	appname,cs,ax			;Pointer to section.
	mov	es:[di].fIniPhoenixBIOS,0	;Default to FALSE.
	cCall	ParseIniFile,<appname>
	mov	al,es:[di].fIniPhoenixBIOS	;Set fPhoenixBIOS
	mov	[fPhoenixBIOS],al		; properly.

	mov	ax,[HMem]		;Return back handle to memory block.
	jmp	short ii_leave		;Leave.

ii_error_unlock_leave:
	cCall	GlobalUnlock,<HMem>	;Unlock memory block.

ii_error_free_leave:
	cCall	GlobalFree,<HMem>	;Free allocated memory.

ii_error_leave:
	xor	ax,ax			;Return back 0 to show error.

ii_leave:

cEnd	PreInitINI

;---------------------------Public-Routine------------------------------;
; WriteMouseType - Write out MouseType string to MOUSE.INI
;
; This procedure will write out the type of mouse that was found if a
;	mouse was searched for.
;
; Entry:
;	AX		Handle of memory block we allocated earlier.
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;
; Registers Destroyed:
;
; Calls:
;
; History:
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

TypeStringOffsets	LABEL	WORD	;These must be ordered BUS, SERIAL,
	dw	BusMouseType		; INPORT, PS/2!
	dw	SerialMouseType
	dw	InportMouseType
	dw	PS2MouseType

cProc	WriteMouseType,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
	localW	HMem
cBegin	WriteMouseType

	or	ax,ax			;Do we have a path to MOUSE.INI?
	jz	wmt_leave		;No, cannot do anything.
	mov	[HMem],ax		;Save handle.

	xor	ax,ax			;AH=0.
	mov	al,[InitDevType]
	cmp	al,ah			;If we searched for a mouse, we
	je	wmt_write_entry		; have to write out the new entry.
	cmp	[InitPortNum],ah	;If a port number was specified, we
	jne	wmt_leave		; already have the correct entry.
	call	MouseHasPort		;If the mouse has no port number, we
	je	wmt_leave		; already have the correct entry.

wmt_write_entry:
	mov	al,[mouse_type]
	xor	bx,bx			;Set BX to word index based on
	mov	bl,al			; mouse_type.
	dec	bx			; ...
	add	bx,bx			; ...
	mov	bx,TypeStringOffsets[bx];Get index into string table.

	call	MouseHasPort		;If this mouse doesn't have multiple
	je	wmt_have_index		; ports, we have the index.

	mov	al,[port_number]	;AX has port number.
	xor	cx,cx			;CH=0
@@:
	dec	ax			;Have we reached desired entry?
	jz	wmt_have_index		;Yes!
	mov	cl,cs:[bx]		;CX has length of string.
	inc	cx			;Skip value at end of entry.
	inc	cx			;Skip length at beginning.
	add	bx,cx			;Point at next entry.
	jmp	@B			;Keep looking.

wmt_have_index:				;BX points at entry in string table.
	mov	cl,cs:[bx]		;CX=length of string.
	lea	si,[bx+1]		;CS:SI=string to copy.
	push	ds			;Set ES:DI to buffer to copy the string
	pop	es			; to so we can null-terminate it.
	assumes	es,Data			; ...
	mov	di,DataOFFSET WriteBuffer
	rep	movs bptr es:[di],cs:[si]
	mov	es:[di],cl		;Null terminate the string.

	cCall	GlobalLock,<HMem> 	;Get pointer to memory block.
	mov	cx,dx			;Check if lock failed.
	or	cx,ax			; ...
	jz	wmt_leave		;Can't get MOUSE.INI path.

	mov	es,dx			;Point at block of memory.
	mov	di,ax			;...
	assumes es,nothing		;...
	lea	di,[di].PathBuffer	;ES:DI points at INI file path.

	mov	ax,CodeOFFSET MouseAppName
	mov	bx,CodeOFFSET MouseTypeName
	inc	bx			;Skip over length byte in table.
	mov	cx,DataOFFSET WriteBuffer
	cCall	WritePrivateProfileString,<cs,ax,cs,bx,ds,cx,es,di>

wmt_leave:

cEnd	WriteMouseType

MouseHasPort	PROC	NEAR

	cmp	al,DT_BUS		;BUS and PS/2 mice only have a single
	je	@F			; port.
	cmp	al,DT_PS2		; ...
@@:
	ret

MouseHasPort	ENDP

;---------------------------Public-Routine------------------------------;
; PostInitINI - Finish processing of MOUSE.INI file.
;
; This procedure will finish the processing of the MOUSE.INI file that
;	was begun in PreInitINI.
;
; Entry:
;	AX		Handle of memory block we allocated earlier.
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;
; Registers Destroyed:
;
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
	assumes ss,nothing

cProc	PostInitINI,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
	localW	HMem
cBegin	PostInitINI

	or	ax,ax				;Is handle NULL?
	jz	TO_pii_leave			;Yes, do nothing.
	mov	[HMem],ax			;Save handle.
	test	[mouse_flags],MF_MOUSE_EXISTS	;If mouse doesn't exist, just
	jz	TO_pii_unlock_free_and_leave	; free memory block.

	cCall	GlobalLock,<ax> 	;Get pointer to memory block.
	mov	cx,dx			;If lock failed, free the memory and
	or	cx,ax			; leave with an error.
	jz	TO_pii_unlock_free_and_leave

	mov	es,dx			;Point at block of memory.
	mov	di,ax			;...
	assumes es,nothing		;...

; Initialize the MOUSE_DATA structure.

	mov	ax,MD_BALLPT_FUNCS	;Assume we have a Ballpoint.
	cmp	[fBallpoint],0		;Did we assume right?
	jnz	@F			;Yes.
	mov	ax,MD_MOUSE_FUNCS	;Nope.
@@:
	call	DoGetSetCall

; Parse INI file for [mouse] items.

	mov	si,CodeOFFSET MouseTable	;Point at table to use.
	mov	ax,CodeOFFSET MouseAppName	;Section to parse.
	farPtr	appname,cs,ax			;Pointer to section.
	cCall	ParseIniFile,<appname>

IF	0					;Only one section in MOUSE.INI
; Parse INI file for [WinMouse] items.

	push	ax				;Save return value.
	mov	si,CodeOFFSET WinMouseTable	;Point at table to use.
	mov	ax,CodeOFFSET WinMouseAppName	;Section to parse.
	farPtr	appname,cs,ax			;Pointer to section.
	cCall	ParseIniFile,<appname>
	pop	cx				;Restore previous return value.
	or	cx,ax				;Add in current return value.
ENDIF

; Call GetSetMouseData to set any values that were read in.

	xchg	ax,cx			;CX=functions to call.
	mov	ax,0002h		;AX=current function.

pii_write_loop:
	jcxz	pii_process_curves	;All done.
	test	cx,ax			;Should we call this function?
	jz	pii_write_next		;Nope, go try next function.
	xor	cx,ax			;Clear bit we are about to process.
	push	cx			;Save registers.
	push	ax			;...
	inc	ax			;We are doing a MD_SET.
	call	DoGetSetCall
	pop	ax			;Restore regsiters.
	pop	cx			;...

pii_write_next:
	shl	ax,1			;Proceed to next function.
	jmp	short pii_write_loop	;...

TO_pii_leave:
	jmp	short pii_leave

TO_pii_unlock_free_and_leave:
	jmp	short pii_unlock_free_and_leave

; Now, process the AccelerationCurven sections (1<=n<=4) in MOUSE.INI.

pii_process_curves:
	mov	si,CodeOFFSET AccelAppName	;Initialize the section
	mov	cx,SIZE_AccelAppName		; name to be parsed in
	push	di				; writable memory so that
	lea	di,[di+SIZE INIT_BLOCK]		; we can update it on the
	rep	movs bptr es:[di],cs:[si]	; fly to generate the section
	pop	di				; names.

	mov	es:[di].bActiveCurve,cl 	;Indicates curve number being
						; processed.

pii_curves_loop:
	mov	ax,MD_CURVEDATA+MD_CURVENAME	;Read current curves and
	call	DoGetSetCall			; curve names into our buffer.

; Parse INI file for [AccelerationCurven] items.

	mov	si,CodeOFFSET AccelTable	;Point at table to use.
	lea	ax,[di+SIZE INIT_BLOCK]		;Get section name to parse.
	farPtr	appname,es,ax			;Pointer to section.
	cCall	ParseIniFile,<appname>

	cmp	al,00000111b			;Were all entries found?
	jne	pii_next_curve			;Nope, ignore this curve.
	mov	al,es:[di].bPrimaryMask 	;Make sure number of entries
	cmp	al,es:[di].bSecondaryMask	; in Movement and Factor are
	jne	pii_next_curve			; the same.

	xor	bx,bx				;Update the count of entries
	mov	bl,es:[di].bActiveCurve		; in this curve.
	mov	es:[di].AccelCurves[bx],al	; ...

	mov	ax,MD_CURVEDATA+MD_CURVENAME+MD_SET	;Write out new curve
	call	DoGetSetCall				; to driver.

pii_next_curve:
	inc	es:[di].bActiveCurve		;Point at next curve.
	inc	bptr es:[di+SIZE INIT_BLOCK+OFFSET_AppNumber]

	cmp	es:[di].bActiveCurve,NUM_CURVES ;Continue until we've done
	jb	pii_curves_loop 		; all curves.

pii_unlock_free_and_leave:
	cCall	GlobalUnlock,<HMem>		;Completely unlock memory
	or	ax,ax				; memory block.
	jnz	pii_unlock_free_and_leave	; ...
	cCall	GlobalFree,<HMem>		;Free memory block.

pii_leave:

cEnd	PostInitINI

DoGetSetCall	PROC	NEAR

	cwd				;Flags are a long.
	farPtr	DataStruc,es,di 	;Pointer to MOUSE_DATA.
	cCall	GetSetMouseData,<DataStruc,dx,ax>
	ret

DoGetSetCall	ENDP


;---------------------------Public-Routine------------------------------;
; FindIniPath - Determine pathname to MOUSE.INI
;
; This procedure will determine the full pathname to the MOUSE.INI
;	file.
;
; Entry:
;	ES:DI		Points at INIT_BLOCK
; Returns:
;	Carry clear	Path to MOUSE.INI determined
;	PathBuffer	Has full pathname of MOUSE.INI file
; Error Returns:
;	Carry set	Error occurred while determining path
; Registers Preserved:
;	DS, DI
; Registers Destroyed:
;	AX,BX,CX,DX,SI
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
	assumes ss,nothing

IniFilename	DB	'\MOUSE.INI',0
SIZE_IniFilename EQU	$-IniFilename

cProc	FindIniPath,<NEAR,PUBLIC,WIN,PASCAL,NODATA>,<di>
cBegin	FindIniPath

; First step, see if MOUSE= is in the environment and use it if it is.

	push	di
	push	ds
	lea	di,[di].PathBuffer	;ES:DI points where to build path.

	call	FindEnvironmentPaths	;Get list of paths from environment.
	assumes ds,nothing		;DS:SI points at list.
	jc	fip_try_where_loaded_a	;MOUSE environment variable not found.

fip_try_next_path:
	call	GetNextPath		;ES:DI has next path from DS:SI.
	jc	fip_try_where_loaded_a	;If no path found, look where loaded.
	pop	ds
	pop	di
	jmp	short fip_add_filename

fip_try_where_loaded_a:
	pop	ds
	pop	di
	assumes	ds,Data

; No MOUSE= path found, so look where loaded.

fip_try_where_loaded:
	push	di			;Get the path to the system directory
	lea	di,[di].SysPathBuffer	; into SysPathBuffer.
	xor	ax,ax			; ...
	call	GetAWindowsPath		; ...
	pop	di			; ...
	jc	fip_leave		;Leave if error.

	push	bx			;Save offset following last character.
	push	di			;Get the path to the directory that the
	lea	di,[di].PathBuffer	; mouse driver was loaded from into
	call	FindPathToDriver	; PathBuffer.
	pop	di			; ...
	jc	fip_leave		;Leave if error

	pop	cx			;Restore length of system path.
	cmp	cx,bx			;Are the lengths the same?
	jne	fip_add_filename	;Nope, so the paths cannot be the same.

	push	di			;Compare the two paths to see if they
	push	ds			; are the same or not.
	push	es			; ...
	pop	ds			; ...
	lea	si,[di].SysPathBuffer	; ...
	lea	di,[di].PathBuffer	; ...
	repe	cmpsb			; ...
	pop	ds
	pop	di			; ...
	jne	fip_add_filename	;If they are different, use the path to
					; the directory the mouse was loaded
					; from.

	push	di			;The mouse driver was loaded from the
	lea	di,[di].PathBuffer	; system directory, so look for it in
	mov	ax,di			; the windows directory instead.
	call	GetAWindowsPath		; ...
	pop	di			; ...
	jc	fip_leave		;Leave if error.

fip_add_filename:			;BX has offset following path.
	lea	di,[di].PathBuffer
	mov	ax,CodeOFFSET IniFilename
	mov	cx,SIZE_IniFilename
	call	AppendFileName		;Append filename given by AX and CX.
	clc				;Show success.

fip_leave:

cEnd	FindIniPath

;---------------------------Public-Routine------------------------------;
; FindEnvironmentPaths - Returns list of paths given in environment.
;
; This procedure will return a pointer to a list of possible paths that
;	the MOUSE.INI file can be on. This is determined by the setting
;	of the MOUSE environment variable.
;
; Entry:
;	None
; Returns:
;	Carry clear	MOUSE environment variable set
;	DS:SI		Points at MOUSE= string in environment
; Error Returns:
;	Carry set	MOUSE environment variable not set
; Registers Preserved:
;	ES,DI
; Registers Destroyed:
;	AX,BX,DX,SI,DS
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,nothing
	assumes es,nothing
	assumes ss,nothing

IniVarName		db	'MOUSE='	;String to search for.
VAR_NAME_MATCH_SIZE	EQU	$-IniVarName

cProc	FindEnvironmentPaths,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
cBegin	FindEnvironmentPaths

	cCall	GetDOSEnvironment,<>	;Get pointer to environment data.
	mov	ds,dx			;DS:SI points at environment.
	mov	si,ax			;...
	assumes ds,nothing		;...

fpp_next_entry:
	xor	bx,bx			;Index into MOUSE= string.
	cmp	bptr [si],bl		;Return back failure if MOUSE variable
	je	fpp_error		; is not found.

fpp_match_loop:
	lodsb				;Get next character.
	or	al,al			;Reached end of string, go try next
	jz	fpp_next_entry		; one.
	cmp	al,'a'			;Convert character to uppercase.
	jb	@F			;...
	cmp	al,'z'			;...
	ja	@F			;...
	add	al,'A'-'a'		;...
@@:					;...
	cmp	al,IniVarName[bx]	;Look for MOUSE=.
	jne	fpp_go_to_next_string	;Not this entry, try next one.
	inc	bx			;So far, so good. Have we matched
	cmp	bx,VAR_NAME_MATCH_SIZE	; enough yet?
	jne	fpp_match_loop		;No, keep looking though!

	ret				;Success!!!

fpp_go_to_next_string:
	lodsb				;Scan until we read a terminating 0.
	or	al,al			;...
	jnz	fpp_go_to_next_string	;...
	jmp	short fpp_next_entry	;...

fpp_error:
	stc				;Show MOUSE= not found.

cEnd	FindEnvironmentPaths

;---------------------------Public-Routine------------------------------;
; GetNextPath - Gets the next path from the list of paths.
;
; This procedure will get the next possible path from the list of paths.
;
; Entry:
;	DS:SI		Points at list of possible directories
;	ES:DI		Points at where to save next path
; Returns:
;	Carry clear	Path name was found
;	ES:DI		Points at next path from DS:SI
;	DS:SI		Points at path following one just copied
;	BX		Offset of character following path in ES:DI
; Error Returns:
;	Carry set	No more paths in list
; Registers Preserved:
;
; Registers Destroyed:
;
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,nothing
	assumes es,nothing
	assumes ss,nothing

cProc	GetNextPath,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
cBegin	GetNextPath

	xor	bx,bx			;Index into ES:DI.

gnp_find_start:
	lodsb				;Get next character from list.
	or	al,al			;If we've reached the end of the
	stc				; list, return back error indication.
	jz	gnp_leave		; ...
	call	PathNameWhiteSpace	;Skip over blanks, tabs, and ;'s.
	jz	gnp_find_start		;...
	dec	si			;Put back last character.

gnp_copy_loop:
	lodsb				;Get next character.
	or	al,al			;If we've reached the end of the
	jz	gnp_done		; string or we've encountered white
	call	PathNameWhiteSpace	; space, we are done copying the
	jz	gnp_done		; path.
	mov	es:[di][bx],al		;Build up pathname.
	inc	bx			;...
	jmp	short gnp_copy_loop	;...

gnp_done:
	dec	si			;Place back last character read.
	cmp	bptr es:[di][bx-1],'\'  ;If the last character in the path
	jne	@F			; is a backslash, we want to back up
	dec	bx			; over it.
@@:
	clc				;Show success.

gnp_leave:				;Carry set/clear appropriately.

cEnd	GetNextPath

PathNameWhiteSpace	PROC	NEAR

	cmp	al,' '			;Blanks, tabs, and semicolons are
	je	@F			; whitespace.
	cmp	al,TAB			; ...
	je	@F			; ...
	cmp	al,';'			; ...
@@:
	ret

PathNameWhiteSpace	ENDP

;---------------------------Public-Routine------------------------------;
; GetAWindowsPath - Gets either the windows directory or the system
;			directory.
;
; This procedure will fill in the directory that was requested. This
;	function ensures that the path never ends with a \.
;
; Entry:
;	ES:DI		Points at where to save path
; Returns:
;	Carry clear	Path was found
;	ES:DI		Contains path
;	BX		Offset of character following path in ES:DI.
; Error Returns:
;	Carry set	Some error occurred.
; Registers Preserved:
;	DI,ES
; Registers Destroyed:
;	AX,BX,CX,DX,SI
; Calls:
;
; History:
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

cProc	GetAWindowsPath,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
cBegin	GetAWindowsPath

	push	es			;Save pointer to buffer.
	push	di			;...
	mov	dx,SIZE_PATH_BUFFER	;Set size of the buffer.
	push	es			;Place parameters for either the
	push	di			; GetSystemDirectory call or the
	push	dx			; GetWindowsDirectory call.
	or	ax,ax			;Should we get the system directory?
	jz	gawp_system		;Yes.
	call	GetWindowsDirectory	;Nope, get the Windows directory.
	jmp	short @F

gawp_system:
	call	GetSystemDirectory	;Get the system directory.

@@:
	pop	di			;Restore pointer to buffer.
	pop	es			;...
	or	ax,ax			;Did an error occur?
	jz	gawp_leave		;Yes, leave.

	xchg	ax,bx			;Set offset of last character in path.
	cmp	bptr es:[di][bx-1],'\'	;If last character is a \, point at the
	jne	@F			; previous character.
	dec	bx
@@:
	stc				;Show success.

gawp_leave:				;Carry opposite to what it should be.
	cmc				;Carry set correctly.

cEnd	GetAWindowsPath

;---------------------------Public-Routine------------------------------;
; FindPathToDriver - Gets the directory that the driver was loaded from.
;
; This procedure will fill in the directory that the driver was loaded
;	from. It is in this directory that we look for files if the
;	MOUSE environment variable is not set.
;
; Entry:
;	ES:DI		Points at where to save next path
; Returns:
;	Carry clear	Path name was found
;	ES:DI		Contains path of directory driver loaded from.
;	BX		Offset of character following path in ES:DI.
; Error Returns:
;	Carry set	Some error occurred.
; Registers Preserved:
;	DI,ES
; Registers Destroyed:
;	AX,BX,CX,DX,SI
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
	assumes ss,nothing

cProc	FindPathToDriver,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
cBegin	FindPathToDriver

	mov	dx,SIZE_PATH_BUFFER
	save	<es,di>
	cCall	GetModuleFileName,<hInst,es,di,dx>
	cmp	ax,SIZE_PATH_BUFFER
	je	fptd_leave

	xor	bx,bx			;BX is index into string.
	mov	cx,bx			;CX has offset of last \.

fptd_get_path_length:
	mov	al,es:[di][bx]		;Get next character from string.
	inc	bx			;...
	cmp	al,'\'                  ;If it is a backslash, remember where
	jne	@F			; we got it from.
	mov	cx,bx			; ...
@@:					; ...
	or	al,al			;If it is a NULL, we have processed
	jnz	fptd_get_path_length 	; the path.

fptd_check_path:
	mov	bx,cx			;Return offset of last \.
	dec	bx			;...
	stc				;Show success.

fptd_leave:				;Carry set backwards.
	cmc				;Carry set correctly.

cEnd	FindPathToDriver

;---------------------------Public-Routine------------------------------;
; AppendFileName - Appends a filename to the path.
;
; This procedure will add a filename to the end of a path.
;
; Entry:
;	ES:DI		Points at path
;	BX		Offset of character following the path
;	CS:AX		Points at file name to append to path
;	CX		Number of characters in the file name
; Returns:
;	Filename appended to path
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI
; Registers Destroyed:
;	AX, CX
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,nothing
	assumes es,nothing
	assumes ss,nothing

cProc	AppendFileName,<NEAR,PUBLIC,WIN,PASCAL,NODATA>,<si,di>
cBegin	AppendFileName

	lea	di,[di][bx]		;Point at end of path.
	xchg	ax,si			;CS:SI points at file name.
	rep	movs bptr es:[di],cs:[si]

cEnd	AppendFileName

;---------------------------Public-Routine------------------------------;
; ParseIniFile - Parse an INI file.
;
; This procedure will parse entries out of an INI file using the given
;	table.
;
; Entry:
;	ES:DI		Points at an INIT_BLOCK, giving the buffer to read
;			 strings into, the pathname of the INI file
;			 to use, and a place to return values read.
;	CS:SI		Points at table indicating entries to parse.
;	lpAppName	lpAppName gives string indicating section in
;			 INI file to read from.
; Returns:
;	AX		Bit mask indicating which entries were found, based
;			 on values given in the table.
;	Entries in ES:DI are filled in with the values that were found.
; Error Returns:
;	None
; Registers Preserved:
;
; Registers Destroyed:
;	AX,BX,CX,DX,SI
;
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
	assumes ss,nothing

cProc	ParseIniFile,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
	parmD	lpAppName

	localW	ReturnValue
	localD	pIniBlock

cBegin	ParseIniFile

	mov	[ReturnValue],0 	;Clear return value.
	mov	[seg_pIniBlock],es	;Save pointer to INIT_BLOCK.
	mov	[off_pIniBlock],di	;...

pif_loop:
	les	di,[pIniBlock]		;Restore pointer to INIT_BLOCK.
	xor	ax,ax			;Make sure AH is zero.
	lods	bptr cs:[si]		;Get length of keyword.
	or	ax,ax			;Are we at end of table?
	jz	pif_leave		;Yes, let's get out of here.

	push	[seg_lpAppName]		;Pass pointer to section to parse
	push	[off_lpAppName]		; in the MOUSE.INI file.
	push	cs			;Pass pointer to keyname to return
	push	si			; value for.

	add	si,ax			;Point at options byte in table entry.
	lods	bptr cs:[si]		;Get options byte.
	test	al,INI_STRING		;Parse the keyname as number or string.
	lea	ax,[di].PathBuffer	;ES:AX points at pathname of INI file.
	farPtr	inifile,es,ax		;Pointer to INI file's pathname.
	jnz	pif_process_string

pif_process_number:
	xor	cx,cx			;Default value to return.
	cCall	GetPrivateProfileInt,<cx,inifile>
	jmp	short pif_process_value

pif_process_string:
	lea	cx,[si-2]		;Point at terminating 0 in string.
	lea	bx,[di].InputBuffer	;Point at input buffer.
	mov	dx,SIZE_INPUT_BUFFER	;Get size of input buffer.
	farPtr	DefaultStr,cs,cx	;Pointer to default string.
	farPtr	buffer,es,bx		;Pointer to input buffer.
	cCall	GetPrivateProfileString,<DefaultStr,buffer,dx,inifile>
	cmp	ax,SIZE_INPUT_BUFFER	;If our buffer wasn't big enough,
	je	pif_next_entry		; ignore this entry.

pif_process_value:
	or	ax,ax			;If keyname wasn't found, go try
	jz	pif_next_entry		; next entry.
	les	di,[pIniBlock]		;Restore pointer to INIT_BLOCK.
	lea	bx,[di].InputBuffer	;Pass pointer to string buffer.
	call	cs:[si] 		;Call function to process value.
	jc	pif_next_entry		;If error, go to next entry.

pif_save_value: 			;AL or AX has value to save.
	mov	cl,bptr cs:[si-1]	;Get options byte.
	test	cl,INI_SAVE		;Supposed to save value?
	jz	pif_set_return		;Nope, just show keyname was found.
	xor	bx,bx			;Set up BX with offset of where to
	mov	bl,cs:[si+2]		; save return value.
	mov	es:[di][bx],al		;Save low byte of return.
	test	cl,INI_WORD		;If return value is actually a word,
	jz	@F			; save high byte of return value.
	mov	es:[di][bx+1],ah	; ...
@@:

pif_set_return:
	mov	ax,cs:[si+3]		;Get value to OR into return value.
	or	[ReturnValue],ax	;Update return value.

pif_next_entry:
	add	si,5			;Point at next entry in table.
	jmp	pif_loop		;Go process next entry.

pif_leave:
	mov	ax,[ReturnValue]	;Value to return.

cEnd	ParseIniFile

;---------------------------Public-Routine------------------------------;
; ParseMouseType - Parse MouseType= string.
;
; This procedure will parse the string that was given in the MouseType=
;	line in MOUSE.INI.
;
; Entry:
;	ES:BX		Points at buffer string was read into
;	AX		Number of characters in buffer
; Returns:
;	Carry clear	String was valid
; Error Returns:
;	Carry set	String was not valid
; Registers Preserved:
;	SI,DI,ES
; Registers Destroyed:
;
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
	assumes ss,nothing

cProc	ParseMouseType,<NEAR,PUBLIC,WIN,PASCAL,NODATA>,<si,di>
cBegin	ParseMouseType

	mov	si,CodeOFFSET MouseTypeTable	;Point at string table to use.
	mov	di,bx				;Point at string.
	call	ParseString			;Try to find match in table.
	jc	pmt_leave			;No match found, leave.

	push	ax			;Save value returned.
	and	al,00000111b		;Keep only device type.
	mov	[InitDevType],al	;Save device type chosen.
	pop	ax			;Restore value.
	mov	cl,3			;Move the port number specified
	shr	al,cl			; (if any) into low bits.
	mov	[InitPortNum],al	;Save port number chosen.
	clc				;Show no error.

pmt_leave:				;Carry set/clear appropriately.

cEnd	ParseMouseType

;---------------------------Public-Routine------------------------------;
; ParseLanguage - Parse Langauge= string.
;
; This procedure will parse the string that was given in the Language=
;	line in MOUSE.INI.
;
; Entry:
;	ES:BX		Points at buffer string was read into
;	AX		Number of characters in buffer
; Returns:
;	Carry clear	String was valid
;	AL		Value corresponding to language chosen
; Error Returns:
;	Carry set	String was not valid
; Registers Preserved:
;	SI,DI,ES
; Registers Destroyed:
;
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
	assumes ss,nothing

cProc	ParseLanguage,<NEAR,PUBLIC,WIN,PASCAL,NODATA>,<si,di>
cBegin	ParseLanguage

	mov	si,CodeOFFSET LanguageTable	;Point at string table to use.
	mov	di,bx				;Point at string.
	call	ParseString			;Try to find match in table.

					;Carry set/clear appropriately.
					;AL has proper value.
cEnd	ParseLanguage

;---------------------------Public-Routine------------------------------;
; ParseBoolean - Parse a boolean string that was read in.
;
; This procedure will parse a boolean string that was read in and
;	return back a boolean value.
;
; Entry:
;	ES:BX		Points at buffer string was read into
;	AX		Number of characters in buffer
; Returns:
;	Carry clear	String was valid
;	AL		Boolean value corresponding to string
; Error Returns:
;	Carry set	String was not valid
; Registers Preserved:
;	SI,DI,ES
; Registers Destroyed:
;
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
	assumes ss,nothing

cProc	ParseBoolean,<NEAR,PUBLIC,WIN,PASCAL,NODATA>,<si,di>
cBegin	ParseBoolean

	mov	si,CodeOFFSET BooleanTable	;Point at string table to use.
	mov	di,bx				;Point at string.
	call	ParseString			;Try to find match in table.
						;Carry set appropriately.

cEnd	ParseBoolean

;---------------------------Public-Routine------------------------------;
; ParseLabel - Parse the name of the acceleration curve.
;
; This procedure will set the name of the curve being processed.
;
; Entry:
;	ES:BX			Points at buffer string was read into
;	AX			Number of characters in buffer
;	ES:DI.bActiveCurve	Curve being processed
; Returns:
;	Carry clear	String was valid
;	Curve name for given curve filled in
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,ES
; Registers Destroyed:
;	AX,CX,DX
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
	assumes ss,nothing

cProc	ParseLabel,<NEAR,PUBLIC,WIN,PASCAL,NODATA>,<si,di>
cBegin	ParseLabel

	mov	si,bx			;ES:SI points at string read in.

	mov	dx,MAX_NAME_LEN 	;Get maximum size of a curve name.
	cmp	ax,dx			;Only copy up to maximum size of
	jbe	@F			; curve name.
	mov	ax,dx			; ...
@@:
	xchg	ax,cx			;CX=# characters to copy.

	mov	al,es:[di].bActiveCurve 	;Get curve number.
	mul	dl				;AX=Offset into curve names.
	sub	dx,cx				;DX=# chars of padding.
	mov	di,wptr es:[di].lpszCurveNames	;ES:DI points at names.
	add	di,ax				;ES:DI points at name for
						; current curve.

	rep	movs bptr es:[di],es:[si]	;Copy name over.
	mov	cx,dx				;Get padding amount.
	jcxz	@F				;No padding required.
	mov	al,' '				;Pad with blanks.
	rep	stosb
@@:
	clc				;Show success.

cEnd	ParseLabel

;---------------------------Public-Routine------------------------------;
; ParseMovement - Parse the array of counts.
;
; This procedure will set the array of counts for the curve being
;	processed.
;
; Entry:
;	ES:BX			Points at buffer string was read into
;	AX			Number of characters in buffer
;	ES:DI.bActiveCurve	Curve being processed
; Returns:
;	Carry clear	String contained at least 1 number
;	AL		Count of numbers in the string
;	Counts for given curve filled in
; Error Returns:
;	Carry set	String didn't contain any numbers.
; Registers Preserved:
;	SI,DI,ES
; Registers Destroyed:
;	AX,BX,CX,DX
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
	assumes ss,nothing

cProc	ParseMovement,<NEAR,PUBLIC,WIN,PASCAL,NODATA>,<si,di>
cBegin	ParseMovement

	mov	al,MAX_COUNTS		;Determine start of count array
	mul	es:[di].bActiveCurve	; for the current curve.
	add	al,SIZE_COUNTS		; ...
	add	ax,wptr es:[di].lpCurveData
	xchg	ax,si			;ES:SI points at count array.

	xor	cx,cx			;CX=count of numbers read.
	mov	di,bx			;ES:DI points at string to parse.

pm_loop:
	call	ParseSkipWhiteSpace	;Find first non-blank character.
	jz	pm_done 		;Reached EOLN - done!
	push	cx			;Save count.
	call	ParseNumber		;Parse number from string.
	pop	cx			;Restore count.
	jc	pm_error		;Error in parsing number!
	or	ah,ah			;Make sure number is in range!
	jnz	pm_error		;...

	inc	cx			;Update count of numbers read.
	cmp	cl,MAX_COUNTS		;Make sure we haven't read too many
	ja	pm_error		; numbers.

	mov	bptr es:[si],al 	;Save number read.
	inc	si			;...
	jmp	short pm_loop		;Go do next number.

pm_error:
	stc				;Show error occurred.

pm_done:				;Carry set/clear appropriately.
	xchg	ax,cx			;Return count of numbers in AL.

cEnd	ParseMovement

;---------------------------Public-Routine------------------------------;
; ParseFactor - Parse the array of scale factors.
;
; This procedure will set the array of scale factors for the curve
;	being processed.
;
; Entry:
;	ES:BX			Points at buffer string was read into
;	AX			Number of characters in buffer
;	ES:DI.bActiveCurve	Curve being processed
; Returns:
;	Carry clear	String contained at least 1 number
;	AL		Count of numbers in the string
;	Scale factors for given curve filled in
; Error Returns:
;	Carry set	String didn't contain any numbers
; Registers Preserved:
;	SI,DI,ES
; Registers Destroyed:
;	AX,CX,DX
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
	assumes ss,nothing

cProc	ParseFactor,<NEAR,PUBLIC,WIN,PASCAL,NODATA>,<si,di>
cBegin	ParseFactor

	mov	al,MAX_COUNTS		;Determine start of accel array
	mul	es:[di].bActiveCurve	; for the current curve.
	add	ax,SIZE_COUNTS+SIZE_COUNT_TABLE
	add	ax,wptr es:[di].lpCurveData
	xchg	ax,si			;ES:SI points at accel array.

	xor	cx,cx			;CX=count of numbers read.
	mov	di,bx			;ES:DI points at string to parse.

pf_loop:
	call	ParseSkipWhiteSpace	;Find first non-blank character.
	jz	pf_done 		;Reached EOLN - done!
	push	cx			;Save count.
	call	ParseReal		;Parse real number from string.
	pop	cx			;Restore count.
	jc	pf_error		;Error in parsing real number!

	inc	cx			;Update count of numbers read.
	cmp	cl,MAX_COUNTS		;Make sure we haven't read too many
	ja	pf_error		; numbers.

	mov	bptr es:[si],al 	;Save number read.
	inc	si			;...
	jmp	short pf_loop

pf_error:
	stc				;Show error occurred.

pf_done:				;Carry set/clear appropriately.
	xchg	ax,cx			;Return count of numbers in AL.

cEnd	ParseFactor

;---------------------------Public-Routine------------------------------;
; ConvertSensitivity - Convert number from 0-100 to 0-20.
;
; This procedure will convert the number read in for sensitivity from
;	the range 0-100 to the range 0-20.
;
; Entry:
;	AX		Number read in
; Returns:
;	Carry clear	Number was valid
;	AL		Number in range 0-20
; Error Returns:
;	Carry set	Number was out of range
; Registers Preserved:
;	SI,DI,ES
; Registers Destroyed:
;	AX,BX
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
	assumes es,nothing
	assumes ss,nothing

cProc	ConvertSensitivity,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
cBegin	ConvertSensitivity

	cmp	ax,100			;Is number within range?
	ja	ns_leave		;Nope, leave with error.

	mov	bl,5			;Going to divide by 5 to normalize.
	inc	ax			;Round up before division.
	inc	ax			;...
	div	bl			;AL has normalized value.
	stc				;Show no error.

ns_leave:
	cmc				;Return proper indication in carry.

cEnd	ConvertSensitivity

;---------------------------Public-Routine------------------------------;
; NormalizeCurveNumber - Convert curve number from 1-4 to 0-3.
;
; This procedure will convert the number read in for the curve number
;	from the range 1-4 to the range 0-3.
;
; Entry:
;	AX		Number read in
; Returns:
;	Carry clear	Number was valid
;	AL		Number in range 0-20
; Error Returns:
;	Carry set	Number was out of range
; Registers Preserved:
;	SI,DI,ES
; Registers Destroyed:
;	AX,BX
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
	assumes es,nothing
	assumes ss,nothing

cProc	NormalizeCurveNumber,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
cBegin	NormalizeCurveNumber

	dec	ax			;Convert to 0-3.
	cmp	ax,4			;Make sure number is in range and
	cmc				; return result in carry.

cEnd	NormalizeCurveNumber

;---------------------------Public-Routine------------------------------;
; CreateButtonMask - Create a button mask based on the button number.
;
; This procedure returns the button mask for the button number that was
;	input.
;
; Entry:
;	AX		Button number read in
; Returns:
;	Carry clear	Button number was valid
;	AL		Button mask for that button
; Error Returns:
;	Carry set	Button number was invalid
; Registers Preserved:
;	SI,DI,ES
; Registers Destroyed:
;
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
	assumes es,nothing
	assumes ss,nothing

ButtonMaskTable LABEL	BYTE
	db	00000010b		;Button mask for button 1.
	db	00001000b		;Button mask for button 2.
	db	00000001b		;Button mask for button 3.
	db	00000100b		;Button mask for button 4.

cProc	CreateButtonMask,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
cBegin	CreateButtonMask

	dec	ax			;Map button number to 0-3.
	cmp	ax,4			;Make sure button number is in range.
	jae	cbm_leave		;If not, leave with error.
	xchg	ax,bx			;BX has index.
	mov	al,ButtonMaskTable[bx]	;AL has button mask.

cbm_leave:
	cmc				;Return proper indication in carry.

cEnd	CreateButtonMask

;---------------------------Public-Routine------------------------------;
; DoNothing - Just return value that was passed in.
;
; This procedure does nothing.
;
; Entry:
;	AX		Number read in
; Returns:
;	Carry clear	Number was valid
;	AX		Number read in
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
	assumes es,nothing
	assumes ss,nothing

cProc	DoNothing,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
cBegin	DoNothing

	clc				;Show no error.

cEnd	DoNothing

;---------------------------Public-Routine------------------------------;
; ParseString - Parse a string.
;
; This procedure will determine if the given string matches a string
;	from a table, and if so, will return the value associated
;	with the matching string.
;
; Entry:
;	ES:DI		Points at string to be parsed
;	CS:SI		Points at table to use
; Returns:
;	Carry clear
;	AX		Value associated with matching string.
; Error Returns:
;	Carry set	String was not matched
;	AX		0
; Registers Preserved:
;	DS
; Registers Destroyed:
;	AX,CX,SI,DI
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
	assumes ss,nothing

cProc	ParseString,<NEAR,PUBLIC,WIN,PASCAL,NODATA>,<ds>
cBegin	ParseString

	push	cs			;Point DS:SI at string table.
	pop	ds			;...
	assumes ds,Code 		;...

	call	ParseSkipWhiteSpace	;Skip any leading blanks in string.
	call	ParseToUpper		;Convert string to uppercase.

ps_next_entry:
	push	di			;Save pointer to string.
	xor	ax,ax			;Make sure high byte is clear.
	lodsb				;Get length of next string.
	or	ax,ax			;If length is zero, we have reached
	jz	ps_no_match		; the end of the table.
	mov	cx,ax			;Set length for string compare.
	repe	cmpsb			;Does this entry match string?
	je	ps_possible_match	;Yes, make sure entire string matched.

ps_point_at_next:
	add	si,cx			;Jump over unmatched text in table.
	inc	si			;Jump over associated value.
	pop	di			;Restore pointer to start of string.
	jmp	short ps_next_entry	;Try next entry.

ps_possible_match:
	call	ParseSkipWhiteSpace	;Make sure nothing left in string!
	jz	ps_found_match		;Really a match if at EOLN.
	jmp	short ps_point_at_next

ps_no_match:
	dec	si			;Point at terminating 0.
	stc				;Show no entry matched.

ps_found_match: 			;Carry set/clear appropriately.
	pop	ax			;Clean up stack.
	lodsb				;Get value associated with entry.
	cbw				;Return back a word.

	assumes ds,Data 		;Because DS gets restored.

cEnd	ParseString

;---------------------------Public-Routine------------------------------;
; ParseSkipWhiteSpace - Skip over blanks and tabs in a string.
;
; This procedure will skip over any blanks or tabs that are at the
;	beginning of the given string.
;
; Entry:
;	ES:DI		Points at string
; Returns:
;	AL		1st non-blank character
;	ES:DI		Points at 1st character after blanks
;	Zero flag set if EOLN reached.
; Error Returns:
;	None
; Registers Preserved:
;	None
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
	assumes ds,nothing
	assumes es,nothing
	assumes ss,nothing

cProc	ParseSkipWhiteSpace,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
cBegin	ParseSkipWhiteSpace

	dec	di			;Prepare for loop.

psws_loop:
	inc	di			;Point at next character.
	mov	al,es:[di]		;Get next character.
	cmp	al,' '			;If a blank, keep skipping.
	je	psws_loop		;...
	cmp	al,TAB			;If a TAB, keep skipping.
	je	psws_loop		;...
	or	al,al			;Return ZF=1 if EOLN.

cEnd	ParseSkipWhiteSpace

;---------------------------Public-Routine------------------------------;
; ParseToUpper - Convert string to uppercase.
;
; This procedure will convert the entire string to uppercase.
;
; Entry:
;	ES:DI		Points at string to be converted
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;
; Registers Destroyed:
;	AX
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,nothing
	assumes es,nothing
	assumes ss,nothing

cProc	ParseToUpper,<NEAR,PUBLIC,WIN,PASCAL,NODATA>,<di>
cBegin	ParseToUpper

ptu_convert_loop:
	mov	al,es:[di]		;Get next character from string.
	or	al,al			;Reached end of string?
	jz	ptu_leave		;Yes, leave.

	cmp	al,'a'			;If we have a lowercase character,
	jb	ptu_nextchar		; convert it uppercase.
	cmp	al,'z'			;
	ja	ptu_nextchar		;
	add	al,'A'-'a'		;
	mov	es:[di],al		;

ptu_nextchar:
	inc	di			;Go to next character.
	jmp	short ptu_convert_loop	;Convert rest of loop.

ptu_leave:

cEnd	ParseToUpper

;---------------------------Public-Routine------------------------------;
; ParseNumber - Parse a decimal number from a string.
;
; This procedure will take a string representing a decimal integer and
;	convert it to a binary number.
;
; Entry:
;	ES:DI		Points at string to be converted
; Returns:
;	Carry clear	Number was converted
;	ES:DI		Points at first character after number
;	AX		Has value of number
;	CX		Starting index into string
; Error Returns:
;	Carry set	No number in string or number overflowed
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,CX,DX
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,nothing
	assumes es,nothing
	assumes ss,nothing

cProc	ParseNumber,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
cBegin	ParseNumber

	xor	ax,ax			;Zero out our accumulator.
	mov	bx,ax			;Zero out
	mov	cx,di			;Save starting index into string.

pn_next:
	mov	bl,es:[di]		;Get next character.
	inc	di			;Bump up index.
	sub	bl,'0'			;If the character isn't between 0-9,
	jb	short pn_got_number	; then the entire number has already
	cmp	bl,9			; been read in.
	ja	short pn_got_number

	mov	dx,10
	imul	dx			;Make space for this digit and add
	jc	short pn_leave		; it in, leaving if we have an
	add	ax,bx			; overflow error.
	jmp	short pn_next		;Go process next character.

pn_got_number:
	dec	di			;Give back non-decimal character.
	cmp	cx,di			;If we haven't scanned at least 1
	cmc				; digit, set carry to indicate error.

pn_leave:				;Carry set/clear appropriately.

cEnd	ParseNumber

;---------------------------Public-Routine------------------------------;
; ParseReal - Parse a real number from a string.
;
; This procedure will take a string representing a real number integer and
;	convert it to a binary value multiplied by 16.
;
; Entry:
;	ES:DI		Points at string to be converted
; Returns:
;	Carry clear	Number was converted
;	ES:DI		Points at first character after number
;	AL		Has value of number*16
; Error Returns:
;	Carry set	No number in string or number too large (>=16)
; Registers Preserved:
;	None
; Registers Destroyed:
;	AX,BX,CX,DX
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,nothing
	assumes es,nothing
	assumes ss,nothing

cProc	ParseReal,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
cBegin	ParseReal

	xor	ax,ax			;Clear result.

	cmp	bptr es:[di],'.'	;Check for absence of integer
	je	pr_fraction		; portion.
	call	ParseNumber		;Parse integer portion.
	jc	pr_error		;Leave if error.
	cmp	ax,16			;Make sure number isn't too large.
	jae	pr_error		;...
	mov	cl,4			;Multiply integer portion by 16.
	shl	ax,cl			;...

	cmp	bptr es:[di],'.'	;If no fractional part, we are done.
	jne	pr_done 		;...

pr_fraction:
	inc	di			;Skip decimal point.
	mov	dx,ax			;DX=integer portion*16.
	xor	ax,ax			;Clear fractional result.

	mov	bl,es:[di]		;Get next character.
	sub	bl,'0'			;Make sure it is a digit and convert
	jb	pr_done_fraction	; it to a binary number, else we are
	cmp	bl,9			; finished with fraction.
	ja	pr_done_fraction	; ...
	inc	di			;Valid digit, bump up index.

	mov	al,bl			;Multiply first fractional digit
	mov	cl,10			; by 10.
	imul	cl			; ...

	mov	bl,es:[di]		;Get next character.
	sub	bl,'0'			;Make sure it is a digit and convert
	jb	pr_done_fraction	; it to a binary number, else we are
	cmp	bl,9			; finished with fraction.
	ja	pr_done_fraction	; ...

	add	al,bl			;Add in next digit of fraction.

@@:
	inc	di			;Valid digit, bump up index.
	mov	bl,es:[di]		;Skip over all other digits in
	cmp	bl,'0'			; the fractional portion of this
	jb	pr_done_fraction	; number.
	cmp	bl,'9'			; ...
	jbe	@B			; ...

pr_done_fraction:
	mov	cl,4			;Multiply fractional portion by 16
	shl	ax,cl			; and then divide by 100.
	mov	cl,100			; ...
	div	cl			; ...
	add	dl,al			;Add in fractional portion.
	xchg	ax,dx			;Return result in AL.

pr_done:				;AX has result!
	clc				;Show no error.
	ret

pr_error:
	stc				;Show error!

cEnd	ParseReal

sEnd	Code
end
