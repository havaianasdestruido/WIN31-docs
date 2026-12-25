PAGE 58,132
;******************************************************************************
TITLE INITINFO.ASM - System.Ini and environment information services
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	INITINFO.ASM - System.Ini and environment information services
;
;   Version:	1.00
;
;   Date:	22-Jul-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   22-Jul-1988 RAL Original
;   27-Jul-1988 RAL Added Get_Exec_Path, Get_PSP_Segment, Get_Environment_Str
;   02-Aug-1988 RAL Added Profile_Init call
;   10-Nov-1988 RAL Documented some calls
;   07-Dec-1988 RAL More documentation
;   22-Dec-1988 MDW Documentation
;   22-Dec-1988 MDW Convert_Fixed_Point_String and Convert_Hexadecimal_String
;		    scan to end of value, even if extra digits not converted.
;   27-Dec-1988 MDW More doc'n
;   27-Dec-1988 MDW Get_Profile_xxx return default if no value string
;   14-Feb-1989 RAL Added Get_Machine_Info service
;   01-Jun-1989 RAL Get_Profile_Decimal_Int can take negative values
;
;==============================================================================

	.386p


	.XLIST
IFDEF	DBCS
	INCLUDE	Dbcs.Inc
ENDIF	; DBCS
	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc
	INCLUDE OptTest.Inc
	.LIST


VMM_DATA_SEG
	EXTRN	loaderData:DWORD

PUBLIC Sys_Desc_PtrV86
PUBLIC Sys_Equip_Flags
PUBLIC DOS_Version
PUBLIC DOS_Ver_Major
PUBLIC DOS_Ver_Minor
PUBLIC GMI_EBX
PUBLIC SysDescCpyBuf

GMI_EBX 	dd	?
Sys_Desc_PtrV86 dd	?
Sys_Equip_Flags dd	?


DOS_Version	label word
DOS_Ver_Minor	db	?
DOS_Ver_Major	db	?

SysDescCpyBuf	db	(MAX_PS2_SYS_DESC_LEN + 2) DUP (0)

EXTRN	Crit_Poll_Ptr:DWORD
EXTRN	V86_Crit_State_Ptr:DWORD

VMM_DATA_ENDS


VMM_IDATA_SEG
	EXTRN	initData:DWORD
	EXTRN	Boolean_True_Values:BYTE
	EXTRN	Boolean_False_Values:BYTE
	EXTRN	Win386_Prg_Name:BYTE
	EXTRN	WinDir_Str:BYTE
	EXTRN	Path_Str:BYTE
	EXTRN	Command_Tail_Ptr:DWORD

	PUBLIC	HiDOSAvailList	; Set in Initialize Memory Manager

Ugly_TSR_Name		db	8 dup (?)

Next_DOS_Arena		dd	0
Nxt_DOS_Ar_Flags	dd	0
Win_Ini_Buffer		dd	?
Win_Ini_Size		dd	?
DOSRealINT23Vect	dd	0
DOSRealINT24Vect	dd	0
HiDOSAvailList		dd	0

Novell_Flag	db	0	; Flag for OpenFile == 0 if don't know yet
				;		    == 1 if NOT Novell
				;		    == 2 if Novell

config_dir	db  128 DUP(?)
d_command_tail	db  125 DUP(0)

VMM_IDATA_ENDS



VMM_ICODE_SEG

;******************************************************************************
;
;   Ini_Services_Pre_MMGR_Init
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Ini_Services_Pre_MMGR_Init, PUBLIC

	pushad

	Begin_Touch_1st_Meg
	mov	eax, [initData] 		; EAX -> Initialization data
	movzx	ecx, [eax.ini_size]		; ECX = # bytes in System.Ini buf
	mov	[Win_Ini_Size], ecx		; Save buffer size
	mov	esi, [eax.ini_ptr]		; ESI -> Buffer in VM memory
	mov	[Win_Ini_Buffer], esi		; Save buffer pointer
	End_Touch_1st_Meg

	popad
	ret

EndProc Ini_Services_Pre_MMGR_Init



;******************************************************************************
;
;   Ini_Services_Init
;
;   DESCRIPTION:
;	This procedure is called during system critical initialization.  IT
;	MUST BE CALLED BEFORE ANY VM ADDRESS SPACE IS ALLOCATED BY ANY DEVICE.
;	It copies the packed System.Ini file to the system heap and saves the
;	linear address for use by Get_Profile_xxx procedures.
;
;	NOTE:
;	    The Profile_xxx code expects a WORD of 0 in the System.Ini buffer
;	    and a length of 2 if there is no System.Ini file.
;
;   ENTRY:
;	(No entry parameters)
;
;   EXIT:
;	System.Ini buffer copied onto heap.
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Ini_Services_Init, PUBLIC

	pushad

	mov	esi, [Win_Ini_Buffer]		; ESI -> Buffer in VM memory
	VMMcall _HeapAllocate, <[Win_Ini_Size], 0> ; Get buffer from heap
	test	eax, eax			; Q: Did we get the memory?
	jnz	SHORT PI_Have_Buffer		;    Y: Good, continue
						;    N: DIE!
	Debug_Out "ERROR:  Unable to allocate memory for System.Ini buffer in Ini_Services_Init"
	VMMcall Fatal_Memory_Error

PI_Have_Buffer:
	Begin_Touch_1st_Meg
	mov	[Win_Ini_Buffer], eax		; Save buffer pointer
	mov	edi, eax			; Destination for copy
	mov	ecx, [Win_Ini_Size]		; Copy this many bytes
	cld					; Forward
	shr	ecx, 2
	rep movsd
	mov	ecx, [Win_Ini_Size]
	and	ecx, 11b
	rep movsb

	mov	esi, [initData]
	add	esi, ini_path			; ESI -> path string in low mem
	mov	edi, OFFSET32 config_dir	; EDI -> destination
	mov	ecx, (SIZE config_dir) / 4	; copy whole buffer
	rep movsd
    ;
    ; Initialize the vars for the GetDosVectors and Get_Next_Arena services
    ;
	mov	esi, [initData]
	mov	eax, [esi.TrueINT23Vect]
	mov	[DOSRealINT23Vect],eax
	mov	eax, [esi.TrueINT24Vect]
	mov	[DOSRealINT24Vect],eax
	movzx	eax, [esi.Next_Arena]
	mov	[Next_DOS_Arena], eax
	movzx	eax, [esi.ExtraFlgs]
	mov	[Nxt_DOS_Ar_Flags], eax

    ;
    ; Get name of bad TSR for shell
    ;
	mov	eax, DWORD PTR [esi.UglyTSRName]
	mov	DWORD PTR [Ugly_TSR_Name], eax
	mov	eax, DWORD PTR [esi.UglyTSRName+4]
	mov	DWORD PTR [Ugly_TSR_Name+4], eax

BeginDoc
    ;
    ; Get command-line debug options for Get_Debug_Options service
    ;
    ; There are several forms for this:
    ;
    ;	  /d:s foo /d:p
    ;
    ; In this case, the first /d: is ours, the second isn't, the second
    ; is an argument to the app "foo". We detect the boundary (in this case
    ; the "foo") by detecting a character which is not a tab, space or '/'
    ; which is not part of a '/' arg. Thus:
    ;
    ;	  foo	 is a boundary
    ;	  /goooo is not a boundary
    ;	  /d:&	 is not a boundary and will be skipped, valid debug options
    ;		   are either 'A'-'Z' or 'a'-'z'
    ;
    ;
    ;	  /d:sv
    ;	  /d:s /d:v
    ;
    ; These two are the same, both s and v debug options are specified.
    ; we allow both forms so that users don't get confused and can do multiple
    ; debug options either way.
    ;
    ; We erase the debug options we find by replacing them with SPACEs.
    ;
EndDoc
	mov	edi, OFFSET32 d_command_tail
	mov	esi,[Command_Tail_Ptr]
	movzx	ecx,BYTE PTR [esi]	; size in bytes
	jecxz	SHORT PI_No_Debug_Opt
	inc	esi
	cld
PI_Cont_Search:
	lodsb
PI_Cont_Search2:
	cmp	al,'/'
	jne	short PI_ChkBnd
PI_NextSw:
	dec	ecx
	jz	SHORT PI_No_Debug_Opt
	lodsb
	or	al,20h			; force to lower case
	cmp	al,'d'			; /d ?
	jne	SHORT PI_UnkSwitch	; No, unknown switch
	dec	ecx
	jz	SHORT PI_No_Debug_Opt
	lodsb
	cmp	al,':'			; /d: ?
	jne	SHORT PI_UnkSwitch	; No, unknown switch
	dec	ecx
	jz	SHORT PI_No_Debug_Opt
	lodsb
PI_ContDebOpt:
	cmp	al,'A'			; /d: something that is a letter?
	jb	short PI_UnkSwitch	; No, unknown switch
	cmp	al,'Z'
	jbe	short PI_IsUpDebOpt	; Yes
	cmp	al,'a'
	jb	short PI_UnkSwitch	; No, unknown switch
	cmp	al,'z'
	ja	short PI_UnkSwitch	; No, unknown switch
PI_IsUpDebOpt:
	or	al,20h			; force to lower case
	stosb
	mov	dword ptr [esi-4],20202020h	; Erase debug opt
	dec	ecx
	jz	SHORT PI_No_Debug_Opt
	lodsb
	cmp	al,20h			; End of this debug opt?
	je	short PI_LoopIt 	; Yes
	cmp	al,09h			; End of this debug opt?
	je	short PI_LoopIt 	; Yes
	cmp	al,'/'			; End of this debug opt?
	je	short PI_NextSw 	; Yes
	jmp	short PI_ContDebOpt

PI_UnkSwitch:
	dec	ecx
	jz	SHORT PI_No_Debug_Opt
PI_UnkSwitchCnt:
	lodsb
	cmp	al,20h
	je	short PI_LoopIt
	cmp	al,09h
	je	short PI_LoopIt
	cmp	al,'/'
	je	short PI_NextSw
	loop	PI_UnkSwitchCnt
	jmp	SHORT PI_No_Debug_Opt

PI_ChkBnd:
	cmp	al,' '
	je	short PI_LoopIt
	cmp	al,09h
	jne	short PI_No_Debug_Opt
PI_LoopIt:
	loop	PI_Cont_Search
PI_No_Debug_Opt:
	End_Touch_1st_Meg
	popad
	ret

EndProc Ini_Services_Init


;******************************************************************************
;
;   Ini_Services_Init_Complete
;
;   DESCRIPTION:
;	This procedure is called when all three phases of device initialization
;	have been executed.  It frees the previously allocated buffer.
;
;   ENTRY:
;	(No entry parameters)
;
;   EXIT:
;	Memory allocated to System.Ini buffer returned to heap free pool
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Ini_Services_Init_Complete, PUBLIC

	pushad
	VMMcall _HeapFree, <[Win_Ini_Buffer], 0>
	popad
	ret

EndProc Ini_Services_Init_Complete


;******************************************************************************
;			     S E R V I C E S
;******************************************************************************

BeginDoc
;******************************************************************************
;
;   Get_Profile_Decimal_Int (Initialization only)
;
;   DESCRIPTION:
;	This service returns the value of a decimal profile entry from the
;	System.Ini file in EAX.  If the profile string is not found then EAX
;	will not be modified.  Profile entries are of the form:
;
;	    [ProgramName]
;	    KeyName=<value>
;
;	That is, ProgramName is delineated by square brackets and KeyName
;	is followed by an equal sign.  Neither name should have any spaces
;	or non printable characters.  The value following the equal sign must
;	be a decimal value.  It can optionally begin with a plus (+) or minus
;	(-) and must contain all decimal digits with no embedded spaces or
;	decimal points.
;
;	This service is only valid during initialization.
;
;   ENTRY:
;	EAX = Default value (optional)
;	ESI = Pointer to program name string or 0 for Win386
;	EDI = Pointer to key name string
;
;   EXIT:
;	If carry is set
;	    Entry was NOT found
;	    EAX = Default value (value passed to this procedure)
;	else If value string was null, zero flag is set and
;		EAX = Default value
;	    else
;		EAX = Value of System.Ini entry
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Get_Profile_Decimal_Int, Service

	push	edx

	VMMcall Get_Profile_String		; Q: Is this entry in file?
	jc	SHORT GPDI_Exit 		;   N: Return with carry set
	cmp	BYTE PTR [EDX],0		;   Y: Q: null value?
	jz	SHORT GPDI_Exit 		;	Y: Exit, ZF=1
	VMMcall Convert_Decimal_String		;	N: Convert to decimal
	or	edx,edx 			;	and return successfully
GPDI_Exit:
	pop	edx
	ret

EndProc Get_Profile_Decimal_Int


BeginDoc
;******************************************************************************
;
;   Convert_Decimal_String (Initialization only)
;
;   DESCRIPTION:
;	This service will convert a string that contains a decimal value
;	and returns the value in EAX.  It also returns a pointer to the
;	character which terminated the decimal integer value.  This is
;	useful for parsing entries such as:
;
;	    FOO=100,300
;
;	since the 100 would be returned with EDX pointing to the ",".  The
;	pointer could be incremented one byte and then this service called
;	again to evaluate the second number.  Values that begin with a
;	minus will evaluate to negative numbers.  Positive values may
;	optionally begin with a plus sign.
;
;	Note that a null string or a string that does not contain a valid
;	decimal integer will return 0 and EDX will not be advanced since the
;	first character of the string terminated the analysis.
;
;	This service is only valid during initialization.
;
;   ENTRY:
;	EDX = Pointer to ASCIIZ string to convert to integer
;
;   EXIT:
;	EAX = Value of decimal string
;	EDX = Pointer to terminating character (non-valid decimal char)
;
;   USES:
;	EAX, EDX, Flags
;
;==============================================================================
EndDoc

BeginProc Convert_Decimal_String, Service

	mov	al, BYTE PTR [edx]
	cmp	al, "-"
	jne	SHORT CDS_Not_Negative
	inc	edx
	call	Convert_Dec_No_Sign
	neg	eax
	ret

CDS_Not_Negative:
	cmp	al, "+"
	jne	SHORT Convert_Dec_No_Sign
	inc	edx
	CallRet SHORT Convert_Dec_No_Sign

EndProc Convert_Decimal_String


;******************************************************************************
;
;   Convert_Dec_No_Sign
;
;   DESCRIPTION:
;	This PROCEDURE (it is not a service) converts a decimal string
;	but will not evaluate negative numbers.  Both Convert_Decimal_String
;	and Convert_Fixed_Point_String call this procedure to evaluate
;	strings.  It is up to the caller to negate the value if it should
;	be negative.
;
;   ENTRY:
;	EDX = Pointer to ASCIIZ string to convert to integer
;
;   EXIT:
;	EAX = Value of decimal string
;	EDX = Pointer to terminating character (non-valid decimal char)
;
;   USES:
;	EAX, EDX, Flags
;
;==============================================================================

BeginProc Convert_Dec_No_Sign

	push	ecx
	xor	eax, eax			; Result = 0
CDS_Loop:
	movzx	ecx, BYTE PTR [edx]		; ECX = Next char in string
	sub	ecx, '0'			; ECX = 0-9
	jc	SHORT CDS_Exit			; If carry then not a digit
	cmp	ecx, 9				; Q: Greater than 9?
	ja	SHORT CDS_Exit			;    Y: Not a digit
	shl	eax, 1				; EAX = EAX * 2
	lea	eax, [eax][eax*4]		; EAX = EAX * 5 (mult by 10)
	add	eax, ecx			; Put digit in place
	inc	edx				; Increment string pointer
	jmp	CDS_Loop			; And continue evaluation
CDS_Exit:
	pop	ecx
	ret

EndProc Convert_Dec_No_Sign


BeginDoc
;******************************************************************************
;
;   Get_Profile_Fixed_Point (Initialization only)
;
;   DESCRIPTION:
;	This service returns the value of a fixed point decimal number
;	profile entry from the System.Ini file in EAX. If the profile string
;	is not found then EAX will not be modified. Profile entries are
;	of the form:
;
;	    [ProgramName]
;	    KeyName=<value>
;
;	That is, ProgramName is delineated by square brackets and KeyName
;	is followed by an equal sign.  Neither name should have any spaces
;	or non printable characters.  The value following the equal sign can
;	be in a number of formats.  Fixed Point values may begin with an
;	optional plus (+) or minus (-) followed by zero or more decimal digits
;	followed by a terminating character or by a decimal point followed
;	by zero or more decimal digits. The value returned is
;	10^ECX*<value of string>.
;
;	This service is only valid during initialization.
;
;   ENTRY:
;	EAX = Default value
;	ECX = Number of decimal places
;	ESI = Pointer to program name string or 0 for Win386
;	EDI = Pointer to key name string
;
;   EXIT:
;	If carry is set
;	    Entry was NOT found
;	    EAX = Default value (value passed to this procedure)
;	else If value string was null, zero flag is set and
;		EAX = Default value
;	    else
;		EAX = Value of System.Ini entry
;
;==============================================================================
EndDoc

BeginProc Get_Profile_Fixed_Point, Service

	push	edx

	VMMcall Get_Profile_String		; Q: Is this entry in file?
	jc	SHORT GPFP_Exit 		;   N: Return with carry set
	cmp	BYTE PTR [EDX],0		;   Y: Q: null value?
	jz	SHORT GPFP_Exit 		;	Y: Exit, ZF=1
	VMMcall Convert_Fixed_Point_String	;	N: Convert string and
	or	edx,edx 			;	return successfully
GPFP_Exit:
	pop	edx
	ret

EndProc Get_Profile_Fixed_Point


BeginDoc
;******************************************************************************
;
;   Convert_Fixed_Point_String (Initialization only)
;
;   DESCRIPTION:
;	This service returns the value of a fixed point decimal number string
;	pointed to by EDX. Use Get_Profile_String to initialize EDX to point
;	to the sting to be parsed.  Fixed Point is zero or more decimal digits
;	followed by a terminator or a decimal point followed by zero or more
;	decimal digits. The value returned is ECX*10*<value of string>. Note
;	that decimal digits beyond the accuracy specified by ECX are ignored
;	in the value returned in EAX, but EDX points to the byte following
;	the last valid ASCII decimal digit.  Values that begin with a minus
;	will evaluate to negative numbers.  Positive values may optionally
;	begin with a plus sign.
;
;	This service is only valid during initialization.
;
;   ENTRY:
;	ECX = Number of decimal places
;	EDX = Pointer to ASCIIZ string to convert to integer
;
;   EXIT:
;	EAX = Value of fixed point string
;	EDX = Pointer to terminating character (non-valid character)
;
;   USES:
;	EAX, EDX, Flags
;
;==============================================================================
EndDoc

BeginProc Convert_Fixed_Point_String, Service

	push	ebx
	push	ecx

	mov	al, BYTE PTR [edx]
	cmp	al, "-"
	pushfd
	je	SHORT CFPS_Inc_Ptr
	cmp	al, "+"
	jne	SHORT CFPS_Get_Dec_Value
CFPS_Inc_Ptr:
	inc	edx

CFPS_Get_Dec_Value:
	call	Convert_Dec_No_Sign
	jecxz	SHORT CFPS_Exit
	cmp	BYTE PTR [edx], '.'		; Q: At decimal point?
	jne	SHORT CFPS_Shift_Result 	;    N: Must not have one!
	inc	edx				;    Y: Skip past it

CFPS_Scan_Tail:
	movzx	ebx, BYTE PTR [edx]
	sub	ebx, '0'
	jc	SHORT CFPS_Shift_Result
	cmp	ebx, 9
	ja	SHORT CFPS_Shift_Result
	shl	eax, 1				; EAX = EAX * 2
	lea	eax, [eax][eax*4]		; EAX = EAX * 5 (mult by 10)
	add	eax, ebx			; Add in decimal
	inc	edx				; EDX -> Next character
	loopd	CFPS_Scan_Tail
CFPS_Scan_End:
	cmp	BYTE PTR [edx], '0'		; Bump EDX to end of number
	jb	SHORT CFPS_Exit
	cmp	BYTE PTR [edx], '9'
	ja	SHORT CFPS_Exit
	inc	edx
	jmp	CFPS_Scan_End
CFPS_Shift_Result:
	jecxz	SHORT CFPS_Exit
	shl	eax, 1				; EAX = EAX * 2
	lea	eax, [eax][eax*4]		; EAX = EAX * 5 (mult by 10)
	loopd	CFPS_Shift_Result
CFPS_Exit:
	popfd
	jne	SHORT CFPS_Not_Negative
	neg	eax
CFPS_Not_Negative:
	pop	ecx
	pop	ebx
	ret

EndProc Convert_Fixed_Point_String


BeginDoc
;******************************************************************************
;
;   Get_Profile_Hex_Int (Initialization only)
;
;   DESCRIPTION:
;	This service returns the value of a hexadecimal number
;	profile entry from the System.Ini file in EAX. If the profile string
;	is not found then EAX will not be modified. Profile entries are
;	of the form:
;	    [ProgramName]
;	    KeyName=<value>
;	That is, Program Name is delineated by square brackets and KeyName
;	is followed by an equal sign. Neither name should have any spaces
;	or non printable characters. The value following the equal sign can
;	be in a number of formats. Hexadecimal is zero or more hexadecimal
;	digits(0-9, A-F) followed by a terminating character or a small or
;	capital letter 'h'. The 'h' has no effect on the value. If the value
;	following the equal sign is not a valid hexadecimal number, EAX is
;	unchanged.
;	This service is only valid during initialization.
;
;   ENTRY:
;	EAX = Default value (optional)
;	ESI = Pointer to program name string or 0 for Win386
;	EDI = Pointer to key name string
;
;   EXIT:
;	If carry is set
;	    Entry was NOT found
;	    EAX = Default value (value passed to this procedure)
;	else If value string was null, zero flag is set and
;		EAX = Default value
;	    else
;		EAX = Value of System.Ini entry
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Get_Profile_Hex_Int, Service

	push	edx
	push	ecx

	VMMcall Get_Profile_String		; Q: Found entry?
	jc	SHORT GPHI_Exit 		;   N: Exit, CF = 1
	cmp	BYTE PTR [EDX],0		;   Y: Q: null value?
	jz	SHORT GPHI_Exit 		;	Y: Exit, ZF=1
	VMMcall Convert_Hex_String		;	N: Convert string
	or	edx,edx 			;	and return successfully
GPHI_Exit:
	pop	ecx
	pop	edx
	ret

EndProc Get_Profile_Hex_Int


BeginDoc
;******************************************************************************
;
;   Convert_Hex_String (Initialization only)
;
;   DESCRIPTION:
;	This service converts the string pointed to by EDX to Hexadecimal.
;	Hexadecimal is zero or more hexadecimal digits(0-9, A-F) followed
;	by a terminating character or a small or capital letter 'h'. The 'h'
;	has no effect on the value. EDX is left pointing to the next byte
;	after the 'h' or if the 'h' is not present, after the last valid
;	hexadecimal digit. Use Get_Profile_String to set up EDX to point
;	to the string to be parsed.
;	This service is only valid during initialization.
;
;   ENTRY:
;	EDX -> ASCIIZ string to convert to integer
;
;   EXIT:
;	EAX = Value of hexadecimal string
;	EDX advanced to terminating character (non-valid hex char)
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Convert_Hex_String, Service

	push	ecx
	xor	ecx, ecx
CHS_Loop:
	movzx	eax, BYTE PTR [edx]
	call	Force_Upper_Case
	sub	eax, '0'
	jl	SHORT CHS_Exit
	cmp	eax, 9
	jbe	SHORT CHS_Valid_Digit
	sub	eax, 'A'-'0'
	jl	SHORT CHS_Exit
	cmp	eax, 'F'-'A'
	ja	SHORT CHS_Exit
CHS_Valid_Char:
	add	eax, 0Ah
CHS_Valid_Digit:
	shl	ecx, 4
	add	ecx, eax
	inc	edx
	jmp	CHS_Loop
CHS_Exit:
	cmp	al,'H'-'A'		    ; Inc EDX past 'H' if it exists
	jne	SHORT CHS_Not_H
	inc	edx
CHS_Not_H:
	mov	eax, ecx
	pop	ecx
	ret

EndProc Convert_Hex_String

BeginDoc
;******************************************************************************
;
;   Get_Profile_Boolean
;
;   DESCRIPTION:
;	This service returns the value of a Boolean profile entry from the
;	System.Ini file in EAX. If the profile string is not found then EAX
;	will not be modified. Profile entries are of the form:
;	    [ProgramName]
;	    KeyName=<value>
;	That is, Program Name is delineated by square brackets and KeyName
;	is followed by an equal sign. Neither name should have any spaces
;	or non printable characters. The value following the equal sign can
;	be in a number of formats. Boolean is "Yes", "No", "Y", "N", "True",
;	"False", "On", "Off", "1" or "0"(foreign versions of WIN386 may add
;	other language equivalents to the above). Logical TRUE returns -1 and
;	logical FALSE returns 0.
;	This service is only valid during initialization.
;
;   ENTRY:
;	EAX = Default value
;	ESI = Pointer to program name string or 0 for Win386
;	EDI = Pointer to key name string
;
;   EXIT:
;	If carry set
;	    Entry not found or invalid boolean value
;	    EAX = Default value
;	else If value string was null, zero flag is set and
;		EAX = Default value
;	    else
;		EAX = 0 if FALSE, -1 if TRUE System.Ini entry value
;	else
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Get_Profile_Boolean, Service

	push	edx
	push	ecx

	VMMcall Get_Profile_String
	jc	SHORT GPB_Exit
	cmp	BYTE PTR [EDX],0
	jz	SHORT GPB_Exit
	VMMcall Convert_Boolean_String
GPB_Exit:
	pop	ecx
	pop	edx
	ret

EndProc Get_Profile_Boolean


BeginDoc
;******************************************************************************
;
;   Convert_Boolean_String (Initialization only)
;
;   DESCRIPTION:
;	This procedure will attempt to determine if the string pointed to by
;	EDX is true or false.  There are many valid values for true and false.
;	A short list of valid values for true are:
;	    True, Yes, On, 1
;	For false:
;	    False, No, Off, 0
;	This list may grow to include other words such as "oui" and "ya".
;	This service is only valid during initialization.
;
;   ENTRY:
;	EDX = Pointer to ASCIIZ string to convert to boolean
;
;   EXIT:
;	If carry clear then
;	    EAX = 0 if FALSE, -1 if TRUE, zero flag NOT set
;	else
;	    String was not a valid boolean (EAX not changed)
;
;   USES:
;	Flags, EAX
;
;==============================================================================
EndDoc

BeginProc Convert_Boolean_String, Service

	push	esi

	mov	esi, OFFSET32 Boolean_True_Values ; ESI -> Table of "TRUE" strings
	call	CBS_Find_String 		; Q: Is it in this table
	jc	SHORT CBS_Try_False		;    N: Try false values
	mov	eax, -1 			;    Y: Return -1
	pop	esi				;	Found entry
	or	edx,edx
	ret

CBS_Try_False:
	mov	esi, OFFSET32 Boolean_False_Values; ESI -> Table of "FALSE" strs
	call	CBS_Find_String 		; Q: Is it in this table
	jc	SHORT CBS_Exit			;    N: Return default value
	xor	eax, eax			;    Y: Return 0
	or	edx,edx 			;	Found entry
CBS_Exit:
	pop	esi
	ret

EndProc Convert_Boolean_String

;------------------------------------------------------------------------------

BeginProc CBS_Find_String

	push	ecx
	push	edi

	mov	edi, edx
CBS_FS_Loop:
	cmp	BYTE PTR [esi], 0
	je	SHORT CBS_FS_Not_Found
	call	Compare_Strings
	jc	SHORT CBS_FS_Try_Next
	cmp	BYTE PTR [edi+ecx], 0
	je	SHORT CBS_FS_Found_String
CBS_FS_Try_Next:
	inc	esi
	cmp	BYTE PTR [esi], 0
	jne	CBS_FS_Try_Next
	inc	esi
	jmp	CBS_FS_Loop

CBS_FS_Not_Found:
	stc
	jmp	SHORT CBS_FS_Exit

CBS_FS_Found_String:
	clc

CBS_FS_Exit:
	pop	edi
	pop	ecx
	ret

EndProc CBS_Find_String


BeginDoc
;******************************************************************************
;
;   Get_Profile_String (Initialization only)
;
;   DESCRIPTION:
;	This service will search the initialization file for a specified
;	entry and return a pointer to a string.  DO NOT MODIFY THE STRING
;	IN PLACE.  The pointer returned points into the intialization file
;	data area.  If you need to modify the string you must first copy it
;	and then modify it.
;	This service is only valid during initialization.
;
;   ENTRY:
;	EDX = Pointer to default string (optional)
;	ESI = Pointer to program name string or 0 for Win386
;	EDI = Pointer to key name string
;
;   EXIT:
;	If carry clear
;	    EDX = Pointer to ASCIIZ string from System.Ini
;	else
;	    EDX is unchanged
;
;   USES:
;	Flags, may change EDX
;
;==============================================================================
EndDoc

BeginProc Get_Profile_String, Service

	pushad
	test	esi, esi

	jnz	SHORT GPS_Have_Name
	mov	esi, OFFSET32 Win386_Prg_Name

GPS_Have_Name:
	mov	edx, [Win_Ini_Buffer]
	mov	eax, [Win_Ini_Size]

	call	Find_Prog_Name_Str
	jc	SHORT GPS_Not_Found

	mov	esi, edi
GPS_Loop:
	call	Scan_Past_Null
	jc	SHORT GPS_Not_Found
	call	Scan_Past_Null
	jc	SHORT GPS_Not_Found

GPS_Test_Key_Name:
	cmp	BYTE PTR [edx], "["		; Q: At new program section head
	je	SHORT GPS_Not_Found		;    Y: Didn't find it!

	mov	edi, edx
	call	Compare_Strings 		; Q: Strings match?
	jc	GPS_Loop			;    N: Keep looking
	cmp	BYTE PTR [edx+ecx], 0		;    Y: Q: Full string match?
	jne	GPS_Loop			;	   N: Keep looking

	call	Scan_Past_Null			; EDX = Result string

GPS_Found_String:
	mov	[esp.Pushad_EDX], edx		; Set return value
	clc
	popad
	ret


GPS_Not_Found:
	stc
	popad
	ret

EndProc Get_Profile_String



BeginDoc
;******************************************************************************
;
;   Get_Next_Profile_String (Initialization only)
;
;   DESCRIPTION:
;	This service, given a pointer to a profile string, will return
;	a pointer to the next profile string with the key name provided.
;	It is used by devices which have multiple entries with the same
;	key name. First use Get_Profile_String to get the first entry
;	with a given key name and then use this service to get subsequent
;	entries. Do not modify the string returned.
;	This service is only valid during initialization.
;
;   ENTRY:
;	EDX = Pointer returned from previous Get_(Next)_Profile_String
;	EDI = Pointer to key name string
;
;   EXIT:
;	If carry clear then
;	    EDX = NEXT string from System.Ini
;	else
;	    No more matching entries found
;
;   USES:
;	EDX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_Next_Profile_String, Service

	pushad
	mov	eax, edx
	sub	eax, [Win_Ini_Buffer]
	neg	eax
	add	eax, [Win_Ini_Size]

	call	Scan_Past_Null
	jc	SHORT GPS_Not_Found

	mov	esi, edi
	jmp	GPS_Test_Key_Name

EndProc Get_Next_Profile_String


;******************************************************************************
;
;   Find_Prog_Name_Str
;
;   DESCRIPTION:
;
;   ENTRY:
;	ESI = Pointer to program name string or 0 for Win386
;
;   EXIT:
;	If carry then
;	    Could not find a program section
;	else
;	    EDX = Program name string
;	    EAX = Number of characters remaining
;
;   USES:
;	EAX, EDX, Flags
;
;==============================================================================

BeginProc Find_Prog_Name_Str

	push	ecx
	push	edi
FPNS_Loop:
	cmp	BYTE PTR [edx], "["
	je	SHORT FPNS_Test_It
FPNS_Not_It:
	call	Scan_Past_Null
	jc	SHORT FPNS_Error
	call	Scan_Past_Null
	jnc	FPNS_Loop
FPNS_Error:
	stc
	jmp	SHORT FPNS_Exit

FPNS_Test_It:
	lea	edi, [edx+1]
	call	Compare_Strings
	jc	FPNS_Not_It
	cmp	BYTE PTR [edi+ecx], "]"
	jne	FPNS_Not_It
	clc
FPNS_Exit:
	pop	edi
	pop	ecx
	ret

EndProc Find_Prog_Name_Str


;******************************************************************************
;
;   Scan_Past_Null
;
;   DESCRIPTION:
;	Increment EDX until reach zero at end of string
;
;   ENTRY:
;	EDX = pointer to ASCIIZ string(not at zero at end of string)
;	EAX = max count to end of string(in case not zero terminated)
;
;   EXIT:
;	EDX = pointer to byte after zero byte at end of string
;	EAX = EAX on entry minus bytes scanned
;
;   USES:
;	EAX, EDX, Flags
;
;==============================================================================

BeginProc Scan_Past_Null

	inc	edx
	dec	eax
	jz	SHORT SPN_Error
	cmp	BYTE PTR [edx-1], 0
	jne	Scan_Past_Null
	clc
	ret

SPN_Error:
	stc
	ret

EndProc Scan_Past_Null


BeginDoc
;******************************************************************************
;
;   Get_Environment_String (Initialization only)
;
;   DESCRIPTION:
;	This service takes a pointer to an ASCIIZ string that is the
;	name of an environment variable and returns a pointer to an
;	ASCIIZ string that is the value of that environment variable.
;	Environment variables are set using the DOS "SET" command and
;	should be of the format "SET <variable name>=<variable value>"
;	with no intervening spaces between the variable name and the
;	equal sign and the variable value. Environment strings are an
;	alternative way of setting parameters for virtual device drivers.
;	In general, these should be used sparingly, as the environment
;	is of limited size. Only use environment strings when the value
;	is a global entity, used by more than one program or device driver.
;	This service is only valid during initialization.
;
;   ENTRY:
;	ESI = pointer to ASCIIZ string environment variable name
;
;   EXIT:
;	If carry is set then
;	    Environment string was not found
;	else
;	    EDX = pointer to ASCIIZ string value of environment variable
;
;
;   USES:
;	EDX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_Environment_String, Service

	push	eax
	push	ecx
	push	esi
	push	edi

	mov	ecx, [Cur_VM_Handle]
	mov	ecx, [ecx.CB_High_Linear]
	VMMcall Get_PSP_Segment
	shl	eax, 4
	movzx	edi, WORD PTR [eax+ecx+2Ch]
	shl	edi, 4
	or	edi, edi
	jz	short GES_Failed
	add	edi, ecx

GES_Env_Str_Loop:
	cmp	BYTE PTR [edi], 0		; Q: At end of environment?
	je	SHORT GES_Failed		;    Y: Couldn't find string
	call	Compare_Strings 		;    N: Q: Match?
	jc	SHORT GES_Try_Next		;	   N: Try next
	cmp	BYTE PTR [edi+ecx], "=" 	;	   Y: Q: Really match?
	jne	SHORT GES_Try_Next		;		 N: Try next
	lea	edx, [edi+ecx+1]		;		 Y: Found it!
	clc
	jmp	SHORT GES_Exit

GES_Try_Next:					; Scan until NULL encountered
	xor	eax, eax
	cld
GES_Find_End:
	scasb
	jne	GES_Find_End
	jmp	GES_Env_Str_Loop		; Loop until found or fails

GES_Failed:
	stc
GES_Exit:
	pop	edi
	pop	esi
	pop	ecx
	pop	eax
	ret

EndProc Get_Environment_String



BeginDoc
;******************************************************************************
;
;   Get_Exec_Path (Initialization only)
;
;   DESCRIPTION:
;	This service returns a pointer to an ASCIIZ string that gives the
;	full path by which WIN386.EXE was executed. It is used to locate
;	files associated with WIN386 or the virtual device drivers that
;	are not in subdirectories indicated by the PATH environment variable.
;	This service is only valid during initialization.
;
;   ENTRY:
;	(None)
;
;   EXIT:
;	EDX = Pointer to ASCIIZ string of full path name + program name
;			(program name is "WIN386.EXE")
;	ECX = Number of characters in string up to and including the last "\"
;
;   USES:
;
;==============================================================================
EndDoc

BeginProc Get_Exec_Path, Service

	Begin_Touch_1st_Meg

	push	eax
	VMMcall Get_PSP_Segment
	shl	eax, 4
	movzx	edx, WORD PTR [eax+2Ch]
	shl	edx, 4
GEP_Loop:
	cmp	WORD PTR [edx], 0
	je	SHORT GEP_Pos_Found
	inc	edx
	jmp	GEP_Loop
GEP_Pos_Found:
	add	edx, 4
	xor	ecx, ecx
	xor	eax, eax
GEP_Search_Loop:
	cmp	BYTE PTR [edx+eax], 0
	je	SHORT GEP_Found_Path
	inc	eax
IFDEF	DBCS
	push	eax
	mov	al, [edx+eax][-1]
	and	eax, 0ffh
	VMMCall	Test_DBCS_Lead_Byte
	pop	eax
	jb	short GEP_Skip
	inc	eax
	jmp	short GEP_Search_Loop
GEP_Skip:
ENDIF	; DBCS
	cmp	BYTE PTR [edx+eax][-1], "\"
	jne	GEP_Search_Loop
	mov	ecx, eax
	jmp	GEP_Search_Loop
GEP_Found_Path:
	End_Touch_1st_Meg

	mov	eax, [Cur_VM_Handle]
	add	edx, [eax.CB_High_Linear]
	pop	eax
	ret

EndProc Get_Exec_Path


BeginDoc
;******************************************************************************
;
;   Get_Config_Directory (Initialization only)
;
;   DESCRIPTION:
;	This service will return a pointer to the directory that contains
;	the configuration files for Win386 (such as System.Ini).  The string
;	returned is guaranteed to be a valid, fully qualified path name that
;	ends with a terminating "\" followed by a null (0) byte.
;
;	NOTE: This directory may not be the actual directory where SYSTEM.INI
;	      was found. If there is a WINDIR= in the environment, it will
;	      return that.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EDX = Pointer to ASCIIZ directory name.
;
;   USES:
;	EDX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_Config_Directory, Service

	mov	edx, OFFSET32 config_dir
	ret

EndProc Get_Config_Directory

BeginDoc
;******************************************************************************
;
;   OpenFile (Initialization only)
;
;   DESCRIPTION:
;	Open a file via searching in the standard Windows Places:
;
;		WINDIR=
;		ARGV[0]
;		Current Working Directory
;		Path
;
;   ENTRY:
;	EDX -> Name to open. If this string contains a drive letter or
;		path seps this routine DOES NOT search. Else the above search
;		strategy is employed.
;	EDI -> Buffer to hold name of file opened (at least 128 bytes)
;		NOTE that this buffer should contain a Well Formed Path
;		for the file BUT THIS IS NOT GUARENTEED! This aspect of the
;		behavior is dependent on the WINDIR and PATH environment
;		variables being well formed.
;
;	MUST BE ABLE TO DO Exec_Int ACTIVITY IN THE CURRENT VM
;	Temp_V86_Data_Area MUST NOT BE ALLOCATED
;
;   EXIT:
;	Carry Set
;	    File could not be opened (file not found)
;	Carry Clear
;	    EAX = DOS File handle (low 16 bits) OPEN IN MODE 0 (for read only)
;
;   USES:
;	EAX, FLAGS
;
;==============================================================================
EndDoc

BeginProc OpenFile, Service

	enter	12,0

OFTmpLin	equ	dword ptr [ebp-4]
OFTmpDOSad	equ	dword ptr [ebp-8]
OFTmpDOSSeg	equ	 word ptr [ebp-6]
OFTmpDOSOff	equ	 word ptr [ebp-8]
OFClntPtr	equ	dword ptr [ebp-12]

OFEntryEAX	equ	dword ptr [ebp-16]
OFEntryECX	equ	dword ptr [ebp-20]
OFEntryEDX	equ	dword ptr [ebp-24]
OFFileNm	equ	dword ptr [ebp-24]
OFEntryEBX	equ	dword ptr [ebp-28]
OFEntryTemp	equ	dword ptr [ebp-32]
OFEntryEBP	equ	dword ptr [ebp-36]
OFEntryESI	equ	dword ptr [ebp-40]
OFEntryEDI	equ	dword ptr [ebp-44]
OFOpnBuf	equ	dword ptr [ebp-44]

	pushad

	Push_Client_State

	VMMCall Begin_Nest_Exec

	VMMCall Get_Cur_VM_Handle

	mov	eax,[ebx.CB_Client_Pointer]
	mov	OFClntPtr,eax

	VMMCall _Allocate_Temp_V86_Data_Area,<128,0>

	mov	OFTmpLin, eax
	or	eax,eax
IFDEF DEBUG
	jnz	short OFD10
	debug_out "Could not allocate temp buffer for OpenFile"
OFD10:
ENDIF
	jz	OFErr
	mov	esi, [ebx.CB_High_Linear]
	add	OFTmpLin, esi
	shr	eax,4
	mov	OFTmpDOSSeg,ax
	mov	OFTmpDOSOff,0
    ;
    ; Check to see if string has a drive letter or path seps. If
    ;	it does, then do a direct open only (no search)
    ;
	mov	esi,OFFileNm
IFDEF	DBCS
	mov	al,[esi]
	JmpNotDbc	OFNoDbc0
	jmp	short OFIsDbc0
OFNoDbc0:
ENDIF	; DBCS
	cmp	byte ptr [esi+1],':'
	je	OFNoSrch
IFDEF	DBCS
OFIsDbc0:
ENDIF	; DBCS
	mov	ecx,128
	cld
OFChkLp1:
	lodsb
	or	al,al
	jz	short OFDoSrch
	cmp	al,'\'
	je	OFNoSrch
	cmp	al,'/'
	je	OFNoSrch
	loop	OFChkLp1
OFDoSrch:

; We don't use open test for existance, rather we use get
; file attributes.  This is because if we are using Novell
; netware, opening a file causes Novell to execute its
; own path searching logic, but we want our code to do it.
    ;
    ; Look in WINDIR
    ;
	mov	esi,offset32 WinDir_Str

	VMMcall Get_Environment_String

	jc	short OFNoWinDir
	mov	esi,edx 		; ESI -> WinDir string
	mov	edi,OFOpnBuf		; EDI -> Buffer
	cmp	byte ptr [esi],0
	je	short OFNoWinDir
	cld
OFCpLp1:
	lodsb
	cmp	al,'/'
	jne	short OFNoPathSepFix1
	mov	al,'\'
OFNoPathSepFix1:
	stosb
IFDEF	DBCS
	JmpNotDbc	OFNoDbc1
	cld
	lodsb
	stosb
	cmp	byte ptr [esi],0
	je	short OFDirSl1
OFNoDbc1:
ENDIF	; DBCS
	or	al,al
	jnz	short OFCpLp1
	dec	edi			; Point at NUL
	cmp	byte ptr [edi-1],':'	; Just a drive letter?
	je	short OFGotTrlSep1	; Yes, no path sep
	cmp	byte ptr [edi-1],'\'    ; Already got trailing path sep?
	je	short OFGotTrlSep1	; Yes
IFDEF	DBCS
OFDirSl1:
ENDIF	; DBCS
	mov	al,'\'
	stosb
OFGotTrlSep1:
	mov	esi,OFFileNm		; ESI -> input name
OFCpLp2:
	lodsb
	stosb
	or	al,al
	jnz	short OFCpLp2
	call	FileExists
	jnc	OFOk			; nc means success
OFNoWinDir:
    ;
    ; Look in ARGV[0]
    ;

	VMMcall Get_Exec_Path

	mov	esi,edx
	mov	edi,OFOpnBuf
	cld
OFCpLp3:
	lodsb
	cmp	al,'/'
	jne	short OFNoPathSepFix2
	mov	al,'\'
OFNoPathSepFix2:
	stosb
	loop	OFCpLp3
	cmp	byte ptr [edi-1],':'		; Just a drive letter?
	je	short OFGotTrlSep2		; Yes, no path sep
	cmp	byte ptr [edi-1],'\'            ; Already got trailing path sep?
	je	short OFGotTrlSep2		; Yes
	mov	al,'\'
	stosb
OFGotTrlSep2:
	mov	esi,OFFileNm		; ESI -> input name
	cld
OFCpLp4:
	lodsb
	stosb
	or	al,al
	jnz	short OFCpLp4
	call	FileExists
	jnc	OFOk			; nc means success
OFNoArgV0:
    ;
    ; Look in Current Working Directory
    ;
	mov	ecx,OFClntPtr
	mov	[ecx.Client_AX],1900h
	mov	eax, 21h

	VMMCall Exec_Int

	mov	al,[ecx.Client_AL]
	mov	edi,OFOpnBuf
	movzx	edx,al
	inc	dl
	add	al,'A'
	cld
	stosb
	mov	ax,"\:"
	stosw
	mov	ax,OFTmpDOSSeg
	mov	[ecx.Client_DS],ax
	mov	ax,OFTmpDOSOff
	mov	[ecx.Client_SI],ax
	mov	[ecx.Client_DL],dl
	mov	[ecx.Client_AX],4700h
	mov	eax, 21h

	VMMCall Exec_Int

	TestMem [ecx.Client_EFLAGS], CF_MASK
	jnz	short OFNoCWD
	mov	esi,OFTmpLin
	cld
OFCpLp5:
	lodsb
	stosb
IFDEF	DBCS
	JmpNotDbc	OFNoDbc2
	cld
	lodsb
	stosb
	cmp	byte ptr [esi],0
	je	short OFDirSl2
OFNoDbc2:
ENDIF	; DBCS
	or	al,al
	jnz	OFCpLp5
	dec	edi			; Point at NUL
	cmp	byte ptr [edi-1],':'	; Just a drive letter?
	je	short OFGotTrlSep3	; Yes, no path sep
	cmp	byte ptr [edi-1],'\'    ; Already got trailing path sep?
	je	short OFGotTrlSep3	; Yes
IFDEF	DBCS
OFDirSl2:
ENDIF	; DBCS
	mov	al,'\'
	stosb
OFGotTrlSep3:
	mov	esi,OFFileNm		; ESI -> input name
OFCpLp6:
	lodsb
	stosb
	or	al,al
	jnz	short OFCpLp6
	call	FileExists
	jnc	OFOk			; nc means success
OFNoCWD:
    ;
    ; Look in the path
    ;
	mov	esi,offset32 Path_Str

	VMMcall Get_Environment_String

	jc	short OFNoPath
	mov	ebx,edx
OFNextPath:
	mov	esi,ebx
	mov	edi,OFOpnBuf		; ES:DI -> Buffer
	cmp	byte ptr [esi],0
	je	short OFNoPath
	cmp	byte ptr [esi],09
	je	short OFNoPath
	cmp	byte ptr [esi],' '
	je	short OFNoPath
	cld
OFCpLp7:
	lodsb
	cmp	al,'/'
	jne	short OFNoPathSepFix3
	mov	al,'\'
OFNoPathSepFix3:
	stosb
IFDEF	DBCS
	JmpNotDbc	OFNoDbc3
	cld
	lodsb
	stosb
	cmp	byte ptr [esi],';'
	jne	@F
	inc	esi
	jmp	short OFDirSl3
@@:
	cmp	byte ptr [esi],0
	je	short OFDirSl3
OFNoDbc3:
ENDIF	; DBCS
	cmp	al,';'
	je	short OFEndPath
	or	al,al
	jnz	short OFCpLp7
	dec	esi			; Back up to NUL in path so next loop terminates
OFEndPath:
	dec	edi			; Point at NUL or ';'
	cmp	byte ptr [edi-1],':'	; Just a drive letter?
	je	short OFGotTrlSep4	; Yes, no path sep
	cmp	byte ptr [edi-1],'\'    ; Already got trailing path sep?
	je	short OFGotTrlSep4	; Yes
IFDEF	DBCS
OFDirSl3:
ENDIF	; DBCS
	mov	al,'\'
	stosb
OFGotTrlSep4:
	mov	ebx,esi 		; Save PATH pointer in EBX
	mov	esi,OFFileNm	; ESI -> input name
OFCpLp8:
	lodsb
	stosb
	or	al,al
	jnz	short OFCpLp8
	call	FileExists
	jnc	short OFOk		; nc means success
	jmp	short OFNextPath

OFNoPath:
    ;
    ; In all of the above searching we didn't use open test for existance
    ; if on NOVELL because opening a file causes Novell to execute its own
    ; path searching logic.
    ;
    ; We will now just try an OPEN if on NOVELL.
    ; In the NOVELL case, this will get the NOVELL path searched for us.
    ;
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	short OFErr		; No
OFNoSrch:
	mov	edi,OFOpnBuf
	mov	esi,OFFileNm
	cld
OFCpLpF:
	lodsb
	stosb
	or	al,al
	jnz	short OFCpLpF

	mov	esi, OFOpnBuf
	mov	edi, OFTmpLin
	mov	ecx, 128/4
	cld
	rep	movsd
	mov	ecx, OFClntPtr
	mov	ax, OFTmpDOSSeg
	mov	[ecx.Client_DS],ax
	mov	ax, OFTmpDOSOff
	mov	[ecx.Client_DX],ax
	mov	[ecx.Client_AX],3D00h	; open for reading
	mov	eax, 21h

	VMMCall Exec_Int		; Does the file exist?

	movzx	eax,[ecx.Client_AX]	; Get file handle
	TestMem [ecx.Client_EFLAGS], CF_MASK
	jz	short OFOk
OFErr:
	cmp	OFTmpLin,0
	je	short OFNTmpF2

	VMMcall _Free_Temp_V86_Data_Area

OFNTmpF2:
	VMMCall End_Nest_Exec

	Pop_Client_State

	stc
OFDone:
	popad
	leave
	ret

OFOk:
	mov	OFEntryEAX,eax
	cmp	OFTmpLin,0
	je	short OFNTmpF1

	VMMcall _Free_Temp_V86_Data_Area

OFNTmpF1:
	VMMCall End_Nest_Exec

	Pop_Client_State

	clc
	jmp	short OFDone

EndProc OpenFile

;******************************************************************************
;
;   FileExists
;
;   DESCRIPTION:
;	Try to open a file
;
;   ENTRY:
;	EBP -> OpenFile Stack Frame
;
;   EXIT:
;	Carry Set
;	    File could not be opened (file not found)
;	Carry Clear
;	    EAX = DOS File handle (low 16 bits) OPEN IN MODE 0 (for read only)
;
;   USES:
;	EAX, FLAGS
;
;==============================================================================

BeginProc FileExists

	push	esi
	push	edi
	push	ecx
	cmp	[Novell_Flag],0
	jne	short FENovellSet
	mov	ecx, OFClntPtr
	mov	[ecx.Client_AX],0DC00h	; Novell Presence call
	mov	eax, 21h

	VMMCall Exec_Int		; Running on Novell?

	inc	[Novell_Flag]		; Assume NOT Novell (flag now 1)
	cmp	[ecx.Client_AL],0
	je	short FENovellSet	; NOT ON NOVELL
	inc	[Novell_Flag]		; Novell (flag now 2)
FENovellSet:
	mov	esi, OFOpnBuf
	mov	edi, OFTmpLin
	mov	ecx, 128/4
	cld
	rep	movsd
	mov	ecx, OFClntPtr
	mov	ax, OFTmpDOSSeg
	mov	[ecx.Client_DS],ax
	mov	ax, OFTmpDOSOff
	mov	[ecx.Client_DX],ax
	cmp	[Novell_Flag],2 	; On NOVELL?
	jb	short FESkipGetAtt	; No
	mov	[ecx.Client_AX],4300h	; Get file attributes
	mov	eax, 21h

	VMMCall Exec_Int		; Does the file exist?

	TestMem [ecx.Client_EFLAGS], CF_MASK
	stc
	jnz	short FEFail
FESkipGetAtt:
	mov	[ecx.Client_AX],3D00h	; open for reading
	mov	eax, 21h

	VMMCall Exec_Int		; Does the file exist?

	TestMem [ecx.Client_EFLAGS], CF_MASK
	stc
	jnz	short FEFail
	movzx	eax,[ecx.Client_AX]	; Get file handle
	clc

FEFail:
	pop	ecx
	pop	edi
	pop	esi
	ret

EndProc FileExists


BeginDoc
;******************************************************************************
;
;   Get_Name_Of_Ugly_TSR (Initialization only -- New for 3.1)
;
;   DESCRIPTION:
;	This will return the name of an "ugly" TSR which prevents a DOS
;	app from running, if any. Such TSRs are detected during DOSMGR's
;	real init. If several "ugly" TSRs are present, a name is chosen
;	in some semi-random fashion from the list.
;
;   ENTRY:
;
;   EXIT:
;	If zero flag is set then
;	    No ugly TSR
;	    EAX:EBX = 0
;	else
;	    EAX contains first 4 characters of TSR name
;	    EBX contains first 4 characters of TSR name
;
;   USES:
;	EAX, EBX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_Name_Of_Ugly_TSR, Service

	push	ecx
	mov	eax, DWORD PTR [Ugly_TSR_Name]
	mov	ebx, DWORD PTR [Ugly_TSR_Name+4]
	mov	ecx, eax
	or	ecx, ebx
	pop	ecx
	ret

EndProc Get_Name_Of_Ugly_TSR


BeginDoc
;******************************************************************************
;
;   Get_PSP_Segment (Initialization only)
;
;   DESCRIPTION:
;	This service returns the segment of the WIN386.EXE PSP.
;	Use it to locate PSP values other than the exec path and environemnt
;	variables since separate services are available for retrieving those
;	ASCIIZ strings. Note that a segment value is returned. To convert
;	the segment to an address, shift the value left by 4 bits.
;	This service is only valid during initialization.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX = Segment of Win386.Exe PSP (high word always = 0)
;
;   USES:
;	FLAGS,EAX
;
;==============================================================================
EndDoc

BeginProc Get_PSP_Segment, Service

	mov	eax, [loaderData]
	movzx	eax, [eax.loader_arena]
	inc	eax
	ret

EndProc Get_PSP_Segment

BeginDoc
;******************************************************************************
;
;   Get_Next_Arena (Initialization only)
;
;   DESCRIPTION:
;	This service returns returns a pointer to a DOS data structure
;	This service is for use by the DOSMGR device.
;
;   ENTRY:
;	ECX = 0
;
;   EXIT:
;	EAX = Data value
;	ECX = Flags, in particular:
;	      GNA_HiDOSLinked  0000000000000010B   Bit is set if High DOS arenas
;						     were linked in when WIN386
;						     was started
;	      GNA_IsHighDOS    0000000000000100B   Bit is set if High DOS arenas
;						     exist
;
;	EDX -> Hi DOS memory list. List is an array of these:
;
;		  Common_Memory_struc struc
;		    CM_seg		dw	?	; SEG addr of start
;		    CM_size		dw	?	; Size in paragraphs
;		  Common_Memory_struc ends
;
;	       Terminated by an entry with both words = 0
;
;
;   USES:
;	EAX,ECX,EDX,FLAGS
;
;==============================================================================
EndDoc
;
;   NOTE:  Entry into this procedure with ECX = 1 will do a super-secret
;	   call for the DOSMGR to do its magic critical section signals.
;
;
;   ECX = 1
;   EDI = Byte scheduler will update when a VM enters a critical seciton
;   EDI+1 = Byte log VM code should update to ID of VM that wants to claim
;   EDI+2 = Byte of VM that HAS ALREADY claimed crit section through polling
;
;   EDI -> Physical memory to touch for above 3 bytes
;
; This returns the segment address of the DOS memory arena which follows
; the WIN386.EXE arena (Loader_Arena). The value is 0 if the WIN386.EXE
; arena is last. This allows the DOSMGR device to find out where the balance
; of the arena chain is supposed to start so that it can build correct arena
; linkage in new VMs.
;
;==============================================================================

BeginProc Get_Next_Arena, Service

.erre  Ldr_EF_HiDOSLinked  EQ GNA_HiDOSLinked
.erre  Ldr_EF_IsHighDOS    EQ GNA_IsHighDOS

	cmp	ecx, 1
IFDEF DEBUG
	jbe	SHORT GNA_Secret_Flags_OK
	pushfd
	Debug_Out "Call to Get_Next_Arena with ECX = #ECX!"
	popfd
GNA_Secret_Flags_OK:
ENDIF
	je	SHORT GNA_Super_Secret_Doober

GNA_Pretend_Nothing_Happened:
	mov	eax, [Next_DOS_Arena]
	mov	ecx, [Nxt_DOS_Ar_Flags]
	mov	edx, [HiDOSAvailList]
	ret

GNA_Super_Secret_Doober:
	pushad

;
;   Now convert the V86_Crit_State_Ptr to a physical address.  Since this
;   byte can not be instanced, we can update the appropriate physical page
;   without taking an instance fault.
;
	sub	esp, 4
	mov	ebp, esp
	mov	eax, edi
	shr	eax, 12
	VMMcall _CopyPageTable, <eax, 1, ebp, 0>

	pop	eax
	and	eax, NOT 0FFFh
	and	edi, 0FFFh
	or	eax, edi

	VMMcall _MapPhysToLinear, <eax, 3, 0>

	mov	[esp.Pushad_EDI], eax
	mov	[V86_Crit_State_Ptr], eax
	inc	eax
	mov	[Crit_Poll_Ptr], eax

	popad
	jmp	GNA_Pretend_Nothing_Happened

EndProc Get_Next_Arena

BeginDoc
;******************************************************************************
;
;   Get_Debug_Options (Initialization only)
;
;   DESCRIPTION:
;	This service returns with Z set if char was specified in debug options
;	on the command line else returns NZ.
;
;   ENTRY: al  = char
;   EXIT:  Z set if char was specified in debug options on command line
;   USES:  FLAGS
;******************************************************************************
EndDoc
BeginProc Get_Debug_Options, Service

	push	edi
	push	ecx
	push	eax
	mov	edi, OFFSET32 d_command_tail
	mov	ecx,125
	cmp	al,'A'
	jb	SHORT GDO_not_Upper
	cmp	al,'Z'
	ja	SHORT GDO_not_Upper
	or	al,20h			; force to lower case
GDO_not_Upper:
	repne	scasb
	pop	eax
	pop	ecx
	pop	edi
	ret

EndProc Get_Debug_Options

BeginDoc
;******************************************************************************
;
;   GetDOSVectors (Initialization only)
;
;   DESCRIPTION:
;	This service returns the "true" INT 23 and INT 24 DOS vectors.
;	The WIN386 loader points these vectors at its own handlers which
;	have the correct behavior for the WIN386 LOAD. When a VM is started
;	up we wish to reset these vectors to the handlers that were in place
;	before the loader changed them.
;
;	THIS SERVICE SHOULD ONLY BE USED BY THE DOSMGR DEVICE.
;
;   ENTRY:
;
;   EXIT:
;	EAX = Segment:Offset (V86 address) that INT 23 pointed to before loader
;	EDX = Segment:Offset (V86 address) that INT 24 pointed to before loader
;
;   USES:
;
;==============================================================================
EndDoc
BeginProc GetDOSVectors, Service

	mov	eax,[DOSRealINT23Vect]
	mov	edx,[DOSRealINT24Vect]
	ret

EndProc GetDOSVectors

;******************************************************************************
;
;   Compare_Strings
;
;   DESCRIPTION:
;	This procedure compares two strings.  If all of the characters up
;	to the NULL terminator of the first string match the characters
;	of the second string the procedure returns with carry clear,
;	otherwise carry is set.  On exit ECX contains the OFFSET of the
;	character that did not match.  Othewise it contains the length of
;	the first string (NOT including the NULL terminator).
;
;   ENTRY:
;	ESI = pointer to ASCIIZ string
;	EDI = pointer to String (does not have to be null terminated)
;
;   EXIT:
;	Carry clear if strings matched.  ECX = Length of first string (ESI)
;	else ECX = offset of first character that did not match.
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Compare_Strings

	push	eax
	push	ebx
	push	esi
	push	edi

	xor	ecx, ecx
	cld
CS_Loop:
	lodsb
	test	al, al
	jz	SHORT CS_Match
IFDEF	DBCS
	JmpNotDbc	CS_NoDbc
	cmp	al,[edi]
	jne	SHORT CS_Failed
	inc	edi
	cld
	lodsb
	cmp	al,[edi]
	jne	SHORT CS_Failed
	inc	ecx
	inc	ecx
	jmp	CS_Loop
CS_NoDbc:
ENDIF	; DBCS
	call	Force_Upper_Case
	mov	bl, al
	mov	al, BYTE PTR [edi]
	inc	edi
	call	Force_Upper_Case
	cmp	al, bl
	jne	SHORT CS_Failed
	inc	ecx
	jmp	CS_Loop

CS_Failed:
	stc
	jmp	SHORT CS_Exit
CS_Match:
	clc
CS_Exit:
	pop	edi
	pop	esi
	pop	ebx
	pop	eax
	ret

EndProc Compare_Strings


;******************************************************************************
;
;   Force_Upper_Case
;
;   DESCRIPTION:
;	This routine takes an ASCII character in AL and, if it is a lower
;	case letter, converts it to upper case.
;
;   ENTRY:
;	AL = ASCII character
;
;   EXIT:
;	AL = upper case letter or other ASCII character(unchanged)
;
;   USES:
;
;==============================================================================

BeginProc Force_Upper_Case

	cmp	al, "a"
	jb	SHORT FUC_Done
	cmp	al, "z"
	ja	SHORT FUC_Done
	sub	al, "a"-"A"
FUC_Done:
	ret

EndProc Force_Upper_Case

VMM_ICODE_ENDS

VMM_CODE_SEG

BeginDoc
;******************************************************************************
;
;   Get_Machine_Info
;
;   DESCRIPTION:
;	This service returns information about the computer system that
;	Windows/386 is being run on.
;
;   ENTRY:
;	None
;
;   EXIT:
;	AH  = DOS Major Version
;	AL  = DOS Minor Version
;	BH  = DOS OEM serial number
;	BL  = Machine Model Byte (at F000:FFFE in system ROM)
;	HIGH 16 bits of EBX are other flags
;		 GMIF_80486	 EQU	 00010000h	80486 processor
;		 GMIF_PCXT	 EQU	 00020000h	PCXT accelerator
;		 GMIF_MCA	 EQU	 00040000h	Micro Channel
;		 GMIF_EISA	 EQU	 00080000h	EISA
;
;	(E)DX  = Equipment flags (as returned from Int 11h)
;	ECX = 0 if not PS/2 or extended BIOS, else ECX contains a
;	      ring 0 linear address to System Configuration Parameters
;	      returned from BIOS service Int 15h, AH=C0h.  See the PS/2
;	      BIOS documentation for details on this structure.
;
;	      NOTE that this address points to a COPY of the config parms.
;		   This is because the parm table may have been moved into
;		   a buffer which is subject to page remapping.
;
;   USES:
;	EAX, EBX, ECX, EDX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_Machine_Info, Service

	movzx	eax, [DOS_Version]
	mov	ebx, [GMI_EBX]
	mov	edx, [Sys_Equip_Flags]
	mov	ecx, [Sys_Desc_PtrV86]
	jecxz	GMIDone
	mov	ecx, offset32 SysDescCpyBuf
GMIDone:
	ret

EndProc Get_Machine_Info


BeginDoc
;******************************************************************************
;
;   Set_System_Exit_Code
;
;   DESCRIPTION:
;	This service sets the DOS system call 4Ch return code value passed
;	in AL on the EXIT call made by the loader. Thus this sets the DOS
;	exit code that Windows Enhanced Mode exits with. This Service is
;	intended for use by the SHELL device.
;
;	NOTE that this exit code is associated only with the EXIT of the
;	SYSTEM (the SYS VM).
;
;	NOTE that in the case of an abnormal termination the LOADER may
;	Set its own exit code which will cause the one set with this service
;	to be ignored.
;
;   ENTRY:
;	AL == Exit Code to set
;
;   EXIT:
;	None
;
;   USES:
;	EDX,FLAGS
;
;==============================================================================
EndDoc

BeginProc Set_System_Exit_Code, SERVICE

	mov	edx, [loaderData]
	mov	[edx.DOS_Exit_Code],al
	ret

EndProc Set_System_Exit_Code

BeginDoc
;******************************************************************************
;
;   GetSet_HMA_Info
;
;   DESCRIPTION:
;	This service returns and sets information related to the HMA XMS
;	region.
;
;	This service is intended to assist the XMS driver which is part of
;	the V86MMGR device. It allows the protected mode XMS code to find
;	out if there is a global HMA user in before WIN386 was started.
;	And allows access to the Enable count variable (Get and Set).
;	This service is always valid (not restricted to initialization).
;
;   ENTRY:
;	ECX == 0 Get
;	ECX != 0 Set
;	    DX = A20 enable count to set for Win386 loader
;	    NOTE THAT THE GLOBAL HMA FLAG AND LOADER XMS CALL ADDRESS CANNOT
;		BE SET. It is not appropriate or valid to set these.
;
;   EXIT:
;	If Get
;	    EAX == 0 if WIN386 DID NOT allocate the HMA (GLOBAL HMA User,
;							 or no HMA)
;	    EAX != 0 if WIN386 allocated the HMA (NO GLOBAL HMA User,
;						  there is a physical HMA)
;	    EDX = A20 enable count before Win386 came in
;	    ECX = SEG:OFFSET V86 address that loader used to call the XMS
;		    driver during the load. SEG in high 16 bits
;	If Set
;
;   USES:
;	EAX,ECX,EDX,FLAGS
;
;==============================================================================
EndDoc

BeginProc GetSet_HMA_Info, Service

	mov	eax, [loaderData]
	jecxz	HMA_Get
HMA_Set:
	mov	[eax.A20_enable_cnt],dx
	xor	eax,eax
	jmp	short HMA_GetSetDone

HMA_Get:
	movzx	edx, [eax.A20_enable_cnt]
	mov	ecx, [eax.Ld_XMS_Addr]
	movzx	eax, [eax.win386_has_HMA]
HMA_GetSetDone:
	ret

EndProc GetSet_HMA_Info

BeginDoc
;******************************************************************************
;
;   Set_Delete_On_Exit_File
;
;   DESCRIPTION:
;	This service is designed for use by the PAGEFILE device to implement
;	functionality needed for support of changes to the permananent swap
;	file parameters. Other devices SHOULD NOT USE THIS SERVICE! There
;	is a limited amount of space available for the "delete on exit" file
;	list and other device's use of this service may disable some of the
;	permanent swap file functionality.
;
;   ENTRY:
;	ESI -> ASCIIZ File name to set as "delete on exit"
;	       THIS STRING MUST BE A WFP (Well Formed Path) that includes
;	       a drive letter and starts at the root directory.
;
;   EXIT:
;	Carry clear
;	    File will be deleted on exit after system returns to real mode
;	Carry set
;	    File could not be added to list (out of buffer space)
;
;   USES:
;	ALL but SEGS, EBX and EBP
;
;==============================================================================
EndDoc

BeginProc Set_Delete_On_Exit_File, Service

	push	ebx
	mov	ebx, [loaderData]
	lea	edi, [ebx.DelList]
	mov	edx, edi
	mov	ecx, (SIZE DelList) - 1
SDOEFndEnd:
	cmp	word ptr [edi],0
	je	short SDOEGotEnd
	inc	edi
	loop	SDOEFndEnd
	jmp	short SDOEFail

SDOEGotEnd:
	cmp	edi,edx 		; First addition?
	je	short SDOESkipInc	; Yes, do not advance
	inc	edi
	dec	ecx
	jz	short SDOEFail
SDOESkipInc:
	mov	edx,edi 		; Save start point for new string
SDOECpy:
	cld
	lodsb
	stosb
	or	al,al
	jz	short SDOEOk
	loop	SDOECpy
	jmp	short SDOEFailReset

SDOEOk:
	stosb					; Double nul terminator
	SetFlag [ebx.Exit_Flags],EF_HaveDelList
	clc
SDOEDone:
	pop	ebx
	ret

SDOEFailReset:
	mov	byte ptr [edx],0
SDOEFail:
	debug_out "Out of room in delete on exit file list Set_Delete_On_Exit_File"
	stc
	jmp	short SDOEDone

EndProc Set_Delete_On_Exit_File


VMM_CODE_ENDS


	END
