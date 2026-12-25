PAGE 58,132
;******************************************************************************
TITLE debug.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988
;
;   Title:	debug.asm -
;
;   Version:	1.00
;
;   Date:	10-Nov-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   10-Nov-1988 RAP new device to handle debugger interaction
;
;==============================================================================

	.386p

;NOTICE:
;
; IFDEF Supply_Debug_Commands
;
;      has been defined around the code necessary to support WDEB386 extension
;      commands under the ".debug" command.
;

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

.XLIST
	INCLUDE VMM.INC
	INCLUDE Debug.INC
	INCLUDE DebugSYS.INC
	INCLUDE VKD.Inc
	INCLUDE DebInfo.INC
.LIST

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

VxD_LOCKED_DATA_SEG
PUBLIC Debug_DDB
Debug_DDB VxD_Desc_Block <,,Debug_Device_ID, 1, 0,,"Debug",Debug_Init_Order, \
			 OFFSET32 Debug_Control,,,,, \
			 OFFSET32 Debug_Special_Init, 0,0>
VxD_LOCKED_DATA_ENDS

VxD_DATA_SEG

SysReq_Handle	    dd	?
Previous_Query	    dd	?
VMM_device_list     dd	?

INIBreakInDebugVxD  db	"BreakInDebugVxD", 0
fBreakInDebugVxD    db	-1	; Default is TRUE

VxD_DATA_ENDS


VxD_ICODE_SEG

;******************************************************************************
;
;   Debug_Special_Init
;
;   DESCRIPTION:
;
;   ENTRY:	    AL = 0, if retail VMM
;		    ESI -> Debug_Info_Struc
;
;   EXIT:
;
;   USES:
;
;==============================================================================
BeginProc Debug_Special_Init

	cmp	[esi.DI_version], DDK_Version
	jne	short DSI_failed
	or	al, al
	jnz	short DSI_failed

	cmp	dword ptr [esi.DI_deb_entry], 0 ;Q: wdeb386 pmode entry?
	je	short @F			;   N:
	mov	eax, 2			    ; call wdeb386 to say that
	call	[esi.DI_deb_entry]	    ;	debug queries are supported
@@:
	mov	edi, [esi.DI_DeviceList]
	mov	[VMM_device_list], edi
	mov	edi, [esi.DI_VMMFaults]
	mov	ecx, OFFSET32 Debug_Query_Entry
	xchg	ecx, [edi+Win386_Query_Int*4]
	mov	[Previous_Query], ecx

DSI_failed:
	ret

EndProc Debug_Special_Init


;******************************************************************************
;
;   Debug_SysCrit_Init
;
;   DESCRIPTION:
;
;   ENTRY:	    EBX = SYS VM's handle
;
;   EXIT:	    Carry clear if no error
;
;   USES:	    Nothing
;
;   ASSUMES:	    Interrupts have been (and still are) disabled.
;
;==============================================================================

BeginProc Debug_SysCrit_Init

	VMMCall Test_Debug_Installed	;Q: debugger available?
	jz	short dont_hook_int1	;   N: ignore INT 1's

;
; Hook VMM debug I/O services, if retail VMM
;
	VMMCall Get_VMM_Version 	; eax = version, ecx = DEBUG revision
	or	ecx, ecx		;Q: retail VMM?
	jnz	short @F		;   N: don't hook services

	mov	eax, Out_Debug_String
	mov	esi, OFFSET32 @D_Out_Debug_String
	VMMCall Hook_Device_Service

	mov	eax, Out_Debug_Chr
	mov	esi, OFFSET32 @D_Out_Debug_Chr
	VMMCall Hook_Device_Service

	mov	eax, In_Debug_Chr
	mov	esi, OFFSET32 @D_In_Debug_Chr
	VMMCall Hook_Device_Service

	mov	eax, Debug_Convert_Hex_Binary
	mov	esi, OFFSET32 @D_Debug_Convert_Hex_Binary
	VMMCall Hook_Device_Service

	mov	eax, Debug_Convert_Hex_Decimal
	mov	esi, OFFSET32 @D_Debug_Convert_Hex_Decimal
	VMMCall Hook_Device_Service
@@:

;
; hook VM INT 1 chain to deal with possible GP faults when IOPL=0
;
	mov	eax, 1
	mov	esi, OFFSET32 Debug_Int1
	VMMCall Hook_V86_Int_Chain

dont_hook_int1:
	mov	esi, OFFSET32 Debug_Trap
	VMMcall Allocate_PM_Call_Back

	mov	ecx, eax
	shr	ecx, 16
	movzx	edx, ax
	mov	eax, Debug_Serv_Int
	VMMcall Set_PM_Int_Vector

	mov	eax, 500		; Check twice a second
	xor	edx,edx
	mov	esi,offset32 Debug_Chk_CtrlC
	VMMCall Set_Global_Time_Out

	mov	edi,offset32 INIBreakInDebugVxD
	xor	esi,esi
	mov	al,[fBreakInDebugVxD]	; (AL) = default
	VMMCall Get_Profile_Boolean
	mov	[fBreakInDebugVxD],al

	clc
	ret

EndProc Debug_SysCrit_Init


;******************************************************************************
;
;   Debug_Device_Init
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

BeginProc Debug_Device_Init

%OUT register Ctrl+Alt+SysReq & Ctrl+Alt+F12 as a break hot keys
	VMMCall Test_Debug_Installed	    ;Q: debugger available?
	jz	short no_break_hotkey	    ;	N: don't register hot key

	mov	ax, 58h 		    ; F12
	ShiftState <SS_Either_Ctrl + SS_Either_Alt + SS_Toggle_mask>, <SS_Ctrl + SS_Alt>
	mov	cl, CallOnPress
	mov	esi, OFFSET32 Debug_Break   ; call-back routine
	or	edx, -1
	xor	edi, edi		    ; No priority time out
	VxDCall VKD_Define_Hot_Key

	mov	ax, 54h 		    ; SysReq
	ShiftState <SS_Either_Ctrl + SS_Either_Alt + SS_Toggle_mask>, <SS_Ctrl + SS_Alt>
	mov	cl, CallOnPress OR Local_Key
	mov	esi, OFFSET32 Debug_Break   ; call-back routine
	xor	edx, edx		    ; no reference data
	xor	edi, edi		    ; No priority time out
	VxDCall VKD_Define_Hot_Key
	mov	[SysReq_Handle], eax

no_break_hotkey:
	clc
	ret

EndProc Debug_Device_Init


VxD_ICODE_ENDS

VxD_LOCKED_CODE_SEG

;******************************************************************************
;
;   Debug_Control
;
;   DESCRIPTION:    dispatch control messages to the correct handlers
;
;   ENTRY:
;
;   EXIT:	    Carry clear if no error
;
;   USES:
;
;==============================================================================

BeginProc Debug_Control

	Control_Dispatch Sys_Critical_Init, Debug_SysCrit_Init
	Control_Dispatch Device_Init,	    Debug_Device_Init
IFDEF Supply_Debug_Commands
	Control_Dispatch Debug_Query,	    Debug_Commands
ENDIF
	clc
	ret

EndProc Debug_Control

BeginProc Debug_Chk_CtrlC, NO_LOG

	VMMCall Test_Debug_Installed	; Debugger installed?
	jz	short NoBrkDisable	; No, turn this off.
    ;
    ; NOTE that we DO NOT do this by calling the VMM Is_Debug_Chr
    ;	   service. Here are the reasons:
    ;
    ;	   o We want this to work in retail, Is_Debug_Chr is stubbed in retail.
    ;	   o We want this to work on Windows 3.00, Is_Debug_Chr is a 3.10
    ;		service.
    ;
	mov	eax, DS_Is_Char
	int	Debug_Serv_Int
	or	al,al
	jz	short NoBrk
	cmp	al,03			; ^C?
	jne	short NoBrk		; No
	call	Debug_Break
NoBrk:
	mov	eax, 500		; Check twice a second
	xor	edx,edx
	mov	esi,offset32 Debug_Chk_CtrlC

	VMMCall Set_Global_Time_Out

NoBrkDisable:
	ret

EndProc Debug_Chk_CtrlC

;******************************************************************************
;
;   Debug_Break
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Hot key handle
;	EDX = 0, if Ctrl+Alt+SysRq
;	EDX = -1, if Ctrl+Alt+F12
;	AL = scan code of key
;	AH = 0, if key just pressed		(Hot_Key_Pressed)
;	   = 1, if key just released		(Hot_Key_Released)
;	   = 2, if key is an auto-repeat press	(Hot_Key_Repeated)
;	   = 3, if hot key state ended
;	ECX = global shift state
;	EDI = elapsed time for delayed notification  (milliseconds)
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Debug_Break, NO_LOG
	mov	ax, DS_ForcedBP
	cmp	[fBreakInDebugVxD],0
	jne	short dbb10
	Client_Ptr_Flat ebx, CS, IP
	mov	cx, cs
	mov	ax, DS_ForcedGO
dbb10:	int	Debug_Serv_Int
	ret

EndProc Debug_Break

VxD_LOCKED_CODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   Debug_Int1
;
;   DESCRIPTION:    Check to see if debugger has INT 1's hooked for V86 mode.
;		    If it does, then we got here after a INT 1 instruction was
;		    executed in the VM when IOPL=0, so we do a forced go to
;		    get stopped in V86 mode just after the INT 1 instruction.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Debug_Int1

	mov	ax, DS_HardINT1
	int	Debug_Serv_Int
	or	ax, ax			;Q: int 1 hooked?
	stc
	jz	short reflect_int1	;   N:

;
; check to see if Tflag was set in the client's flags
;
	test	[ebp].Client_EFlags, TF_Mask ;Q trace flag set in client flags?
	stc
	jnz	short reflect_int1	;   Y: reflect the int

	Client_Ptr_Flat esi, CS, IP	;   N: force a stop after the INT 1
	mov	cx, cs
	mov	ebx, esi
	mov	ax, DS_ForcedGO
	int	Debug_Serv_Int		; interrupt to the debugger
					; to set temporary brkpt in the VM
	clc				; consume the INT
reflect_int1:
	ret

EndProc Debug_Int1


;******************************************************************************
;
;   Debug_Trap
;
;   DESCRIPTION:
;
;   ENTRY:	EBX = Current VM handle
;		EBP points to client frame
;		DS = ES = DGROUP
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Debug_Trap

	VMMcall Simulate_Iret
	mov	eax, [ebp.Client_EAX]	; (EAX) = client's EAX

	VMMCall Test_Debug_Installed	;Q: debugger available?
	jz	short handle_io_calls	;   N: ignore trap

	cmp	ax, DS_LoadSeg 		;Q: load seg call?
	jne	short get_regs		;   N:
	movzx	edi, [ebp.Client_DI]
	jmp	short skip_edi

get_regs:
	mov	edi, [ebp.Client_EDI]
skip_edi:
	mov	ebx, [ebp.Client_EBX]
	mov	ecx, [ebp.Client_ECX]
	mov	edx, [ebp.Client_EDX]
	mov	esi, [ebp.Client_ESI]

	push	ds
	push	es
	mov	ds, [ebp.Client_DS]
	mov	es, [ebp.Client_ES]
	int	Debug_Serv_Int		; interrupt to the debugger
	pop	es
	pop	ds

	cmp	[ebp.Client_AX], DS_LoadSeg
	je	short skip_edi2
	mov	[ebp.Client_EDI], edi
skip_edi2:
	mov	[ebp.Client_EAX], eax
	mov	[ebp.Client_EBX], ebx
	mov	[ebp.Client_ECX], ecx
	mov	[ebp.Client_EDX], edx
	mov	[ebp.Client_ESI], esi
	jmp	short debug_exit

handle_io_calls:
IFDEF DEBUG
	movzx	eax, ax
	cmp	eax, DS_DebLoaded	;Q: debugger present call?
	jne	short debug_continue	;   N:
	mov	[ebp.Client_EAX], DS_DebPresent ;   Y: return correct response
	jmp	short debug_exit	; so that caller will believe that the

debug_continue:
	cmp	eax, DS_Out_Char	;Q: out char call?
	je	short debug_out_chr	;   Y: handle
	cmp	eax, DS_In_Char 	;Q: in char call?
	jne	short debug_exit	;   N:
debug_in_char:
	VMMCall In_Debug_Chr
	mov	[ebp.Client_AL], al
	jmp	short debug_exit

debug_out_chr:
	mov	eax, [ebp.Client_EDX]	; get char to output into AL
	VMMCall Out_Debug_Chr		; this routine can directly display
					; output, if the wdeb isn't installed
ENDIF

debug_exit:
	ret

EndProc Debug_Trap


IFDEF Supply_Debug_Commands
page
;******************************************************************************
;******************************************************************************
; command extensions to dump Windows structures, etc.
;------------------------------------------------------------------------------


;******************************************************************************
;
;   Debug_Commands
;
;   DESCRIPTION:    Debugging code which implements extended commands to
;		    dump Windows data structures, etc.
;
;   ENTRY:	    FS:ESI points to command line after ".DEBUG" has been
;		    parsed off
;		    FS:EDI points to SaveRegs_Struc which contains the
;		    original client registers saved when the debugger first
;		    got control
;
;   EXIT:	    nothing
;
;   USES:	    anything
;
;==============================================================================

BeginProc Debug_Commands

%OUT Support for extended Windows debugging commands will go here!
	Trace_Out 'Support for extended Windows debugging commands will go here!'

DCP_1:	mov	al, fs:[esi]
	inc	esi
	or	al, al
	jz	short DCP_2
	cmp	al, ';'
	je	short DCP_2
	VMMcall Out_Debug_Chr
	jmp	short DCP_1
DCP_2:
	Trace_Out " "
	mov	eax, fs:[edi.Debug_EAX]
	mov	ebx, fs:[edi.Debug_EBX]
	mov	ecx, fs:[edi.Debug_ECX]
	mov	edx, fs:[edi.Debug_EDX]
	Trace_Out "EAX=#eax  EBX=#ebx  ECX=#ecx  EDX=#edx"

	ret

EndProc Debug_Commands
ENDIF



;******************************************************************************
;
;   Debug_Query_Entry
;
;   DESCRIPTION:
;
;   ENTRY:	    Client_EAX = service function request
;			service 0 - query for installation, returns 0F386h
;			service 1 - processes command string
;			service 2 - convert physical address to linear
;			service 3 - check linear address validity
;			service 4 - map VM's low memory
;			service 5 - unmap VM's low memory
;			service 6 - get dyna-link procedure address
;
;   EXIT:
;
;   USES:
;
;==============================================================================
BeginProc Debug_Query_Entry

	mov	eax, [ebp.Client_EAX]
	cmp	ax, Max_Win386_Services
	ja	short DS_Error

	jmp	dword ptr cs:[eax*4][DQ_services]

DQ_services	label dword
	dd	OFFSET32 DS_Init
	.errnz	Win386_Alive
	dd	OFFSET32 Deb_Query
	.errnz	Win386_Query - 1
	dd	OFFSET32 DS_AdrCvt
	.errnz	Win386_PhysToLinr - 2
	dd	OFFSET32 DS_AdrChk
	.errnz	Win386_AddrValid - 3
	dd	OFFSET32 DS_Map
	.errnz	Win386_MapVM - 4
	dd	OFFSET32 DS_Unmap
	.errnz	Win386_UnmapVM - 5
	dd	OFFSET32 Debug_Get_DL_Addr
	.errnz	Win386_GetDLAddr - 6

DS_AdrChk:
	Trace_Out 'Query adr chk (3)'
	jmp	short DS_Adr_Okay

DS_AdrCvt:
	Trace_Out 'Query adr cvt (2)'
DS_Adr_Okay:
	mov	ax, 1			; update Client's result reg with True
	jmp	short DS_exit_with_ax

DS_Map:
	Trace_Out 'Query map (4)'
	jmp	short DS_exit

DS_Unmap:
	Trace_Out 'Query unmap (5)'
	jmp	short DS_exit

DS_Error:
	Debug_Out "Bad service request in Deb_Query_Entry [eax = #eax]"
	jmp	short DS_Exit

DS_Init:
	mov	ax, 0F386h

DS_Exit_with_AX:
	mov	[ebp.Client_AX], ax	; update Client's result reg with AX

DS_Exit:
	ret


Deb_Query:
	mov	fs, [ebp + PClient_DS]	    ; point fs to caller's data
	mov	esi, [ebp.Client_ESI]	    ; fs:esi points to command string

	mov	al, fs:[esi]

	call	Deb_Query_Devices
	jmp	DS_Exit

; additional DOT commands could be processed if Deb_Query_Devices returns
; Carry set

EndProc Debug_Query_Entry


;******************************************************************************
;
;   Deb_Query_Devices
;
;   DESCRIPTION:
;	This procedure will compare the query string to the name of every
;	virtual device.  If the string matches then the device will be called
;	with control call EAX = Debug_Query (defined in VMM.INC)
;
;   ENTRY:
;	FS:[ESI] -> String passed in from debugger
;	EBP -> Client frame
;
;   EXIT:
;	If device found then carry clear, else carry set
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Deb_Query_Devices

	pushad
	.ERRNZ	DDB_Next

	mov	ebx, [VMM_device_list]
DQD_VxD_Loop:
	mov	ebx, [ebx.DDB_Next]		; ebx -> Next device in chain
	test	ebx, ebx			; Q: End of list?
	jz	SHORT DQD_Not_Found		;    Y: Not found

	xor	ecx, ecx			; Start at first byte
DQD_Compare_Loop:
	mov	al, BYTE PTR fs:[esi+ecx]	; Get next byte of string
	test	al, al				; Q: End of string?
	jz	SHORT DQD_Test_Match		;    Y: Might match
	cmp	al, ';'
	je	SHORT DQD_Test_Match		;    Y: Might match
	cmp	al, ' '
	je	SHORT DQD_Test_Match		;    Y: Might match

	mov	dl, BYTE PTR [ebx.DDB_Name][ecx];    N: Comp chars.
	and	al, (NOT "a"-"A")		;	Source to up case
	and	dl, (NOT "a"-"A")		;	Test to up case
	cmp	al, dl				;	Q: Chars match?
	jne	DQD_VxD_Loop			;	   N: Try next device
	inc	ecx				;	   Y: Try next character
	jmp	DQD_Compare_Loop

DQD_Test_Match: 				; Strings MAY match
	cmp	ecx, 8				; Q: All 8 chars matched?
	je	SHORT DQD_Match 		;    Y: Positive match
	cmp	BYTE PTR [ebx.DDB_Name][ecx], " " ;  N: Q: Next char in name " "
	jne	DQD_VxD_Loop			;	   N: Try next device
DQD_Match:					; Device found!
	add	esi, ecx
	mov	edi, [ebp.Client_EDI]		; fs:edi points to SaveRegs_Struc
	mov	eax, Debug_Query
	push	fs				; Paraniod code...
	call	[ebx.DDB_Control_Proc]		; Call device's control proc
	pop	fs

	clc					; Device found
	popad
	ret

DQD_Not_Found:
	stc					; Device not found
	popad
	ret

EndProc Deb_Query_Devices


;******************************************************************************
;
;   Debug_Get_DL_Addr
;
;   DESCRIPTION:
;	This procedure is called by the protected mode debugger to find
;	the offset of a dyna-link service so it can display the appropriate
;	label.
;
;   ENTRY:
;	Client_EBX = Device ID << 10h + Service #
;
;   EXIT:
;	Client_EAX = Offset of procedure (0 if not found)
;
;   USES:
;	Client_EAX, Flags
;
;==============================================================================
BeginProc Debug_Get_DL_Addr, NO_LOG

	mov	ebx, [ebp.Client_EBX]
	and	ebx, NOT DL_Jmp_Mask
	mov	eax, ebx
	shr	eax, 16 			; eax = device id
	movzx	ebx, bx
	mov	[ebp.Client_EAX], 0		; Assume we won't find it

	mov	esi, [VMM_device_list]

DGDA_VxD_Loop:
	mov	esi, [esi.DDB_Next]		; esi -> Next device in chain
	test	esi, esi			; Q: End of list?
	jz	SHORT DGDA_Not_Found		;    Y: Not found
	cmp	ax, [esi.DDB_Req_Device_Number] ;Q: device we're looking for?
	jne	DGDA_VxD_Loop			;   N:

	cmp	ebx, [esi.DDB_Service_Table_Size]
	jae	SHORT DGDA_Not_Found

	mov	esi, [esi.DDB_Service_Table_Ptr]; ESI -> Service table
	lea	eax, [esi][ebx*4]
	mov	[ebp.Client_EAX], eax

DGDA_Not_Found:
	ret

EndProc Debug_Get_DL_Addr




page
;******************************************************************************
;
;   I/O routines copied from DebugIO.ASM
;
;   This device hooks the 5 debug I/O services which DebugIO.ASM provides, so
;   that these services go directly to WDEB386 and work with both retail and
;   debug builds of the VMM.
;
;******************************************************************************

;******************************************************************************
;
;   Get_Register
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:	    Carry set if register value found
;			EAX = register value
;			BL = value size   (1, 2, 4)
;
;   USES:
;
;==============================================================================
BeginProc Get_Register, NO_LOG

	push	esi				; Save string pointer
	xor	eax, eax			; Zero EAX
	mov	bl, 2				; BL = 2 (assume word output)
	call	Load_Up_Char			; Get the next character
	cmp	al, "E" 			; Q: "E" (ie EAX, ESI, etc)?
	jne	SHORT OSC1_2nd_Char		;    N: Must be word reg
	add	bl, bl				;    Y: BL = 4 -- dword output
	call	Load_Up_Char			;	Get 1st char
OSC1_2nd_Char:
	mov	ah, al				; Move 1st char to AH
	call	Load_Up_Char			; Get second char
	cmp	al, 'L' 			; Q: "L" (ie AL, BL, etc)?
	jne	short OSC1_WORD 		;    N: word reg
	mov	al, 'X' 			;    Y: change to X for pos match
	mov	bl, 1				;	BL = 1 -- byte output
OSC1_WORD:
	xor	edi, edi			; EDI = 0
	mov	ecx, 8				; Size of a pushad
OSC1_Special_Loop:
	cmp	ax, Reg_Offset_Table[edi*2]	; Q: Is this the register?
	je	SHORT OSC1_Out_Reg		;    Y: Output it
	inc	edi				;    N: Try the next one
	loopd	OSC1_Special_Loop		;	until CX = 0

OSC1_Ignore_Special:				; OOPS!  backup and ignore special
	pop	esi				; Restore original string ptr
	dec	esi				; back up to special char
	clc
	jmp	short gr_exit

OSC1_Out_Reg:
	mov	eax, SS:[ebp.8][edi*4]		; EAX = Value to output
	add	esp, 4				; Trash pushed ESI
	cmp	bl, 2				;Q: byte or word value?
	ja	short value_fnd 		;   N:
	movzx	eax, ax 			;   Y: clear high word
	je	short value_fnd 		;      jump if word value
	xor	ah, ah				;      clear ah, if byte value
value_fnd:
	stc

gr_exit:
	ret

EndProc Get_Register


;******************************************************************************
;
;   Load_Up_Char
;
;   Moves the character at DS:ESI into AL and converts it to an upper case
;   character.	ESI is incremented.
;
;------------------------------------------------------------------------------

BeginProc Load_Up_Char, NO_LOG

	lodsb
	cmp	al, "Z"
	jb	SHORT LUC_Done
	sub	al, "a" - "A"
LUC_Done:
	ret

EndProc Load_Up_Char


;******************************************************************************
;
;   Out_Hex_Word
;
;   Outputs the value in AX to the COM port in hexadecimal.
;
;------------------------------------------------------------------------------

BeginProc Out_Hex_Word, NO_LOG

	rol	ax, 4
	call	Out_Hex_Char
	rol	ax, 4
	call	Out_Hex_Char
Out_Hex_Byte:
	rol	ax, 4
	call	Out_Hex_Char
	rol	ax, 4
	call	Out_Hex_Char

	ret

EndProc Out_Hex_Word

;******************************************************************************
;
;   Out_Hex_Char
;
;   Outputs the low nibble in AL to the COM port.
;
;------------------------------------------------------------------------------

VxD_DATA_SEG
Hex_Char_Tab LABEL BYTE
	db	"0123456789ABCDEF"
VxD_DATA_ENDS

BeginProc Out_Hex_Char, NO_LOG

	push	eax
	push	ebx
	mov	ebx, eax
	and	ebx, 1111b
	movzx	eax, Hex_Char_Tab[ebx]
	VMMcall Out_Debug_Chr
	pop	ebx
	pop	eax
	ret

EndProc Out_Hex_Char

;******************************************************************************
;
;   Show_Near_Label
;
;   DESCRIPTION:    call the debugger to display a label less than or equal
;		    to the given address
;
;   ENTRY:	    AX is selector, ECX is offset of address to try to find
;		    a symbol for
;		    EDX = 0, if label & offset okay
;			= -1, if only exact label match, else display address
;		    BL = 2, if offset is a word
;			 4, if offset is a dword
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Show_Near_Label, NO_LOG

VxD_DATA_SEG
snl_buf db  80 DUP(?)
VxD_DATA_ENDS

	pushad
	mov	ebp, esp
IF 1
	sub	esp, 80
	mov	edi, esp
ELSE
	mov	edi, OFFSET32 snl_buf
ENDIF
	mov	ebx, ecx
	mov	ecx, eax
	mov	eax, 0Eh
	int	Debug_Serv_Int
	or	eax, eax
	jz	short snl_nosym_fnd

IF 1
	mov	esi, esp
ELSE
	mov	esi, OFFSET32 snl_buf
ENDIF
	cld
snl_dsp_sym:
	lodsb
	or	al, al
	jz	short snl_exit
	VMMcall Out_Debug_Chr
	jmp	snl_dsp_sym

snl_nosym_fnd:
	mov	edx, [ebp.Pushad_EDX]
	or	edx, edx		;Q: wanted exact match?
	jz	short snl_exit		;   N: just return
	mov	eax, [ebp.Pushad_EAX]	;   Y: display address
	mov	cx, cs
	cmp	ax, cx			;Q: Win386 CS?
	je	short snl_dsp_off32	;   Y:
	mov	cx, ds
	cmp	ax, cx			;Q: Win386 DS?
	je	short snl_dsp_off32	;   Y:
	call	Out_Hex_Word
	mov	al, ':'
	VMMcall Out_Debug_Chr
	mov	eax, [ebp.Pushad_ECX]
	cmp	byte ptr [ebp.Pushad_EBX], 4	;Q: 32-bit offset?
	jne	short snl_dsp_off16		;   N:
snl_dsp_off32:
	mov	eax, [ebp.Pushad_ECX]
	rol	eax, 10h		; AX = High word
	call	Out_Hex_Word		; Display it
	rol	eax, 10h		; AX = Low word
snl_dsp_off16:
	call	Out_Hex_Word		; Display AX in hex

snl_exit:
	mov	esp, ebp
	popad
	ret

EndProc Show_Near_Label


;******************************************************************************
;
;   D_Out_Debug_String
;
;   DESCRIPTION:
;	The following code is not pretty but it does what it needs to.	It will
;	only be included in DEBUG versions of Win386.  It accepts an ASCIIZ
;	string which it will output to the COM1 serial port.  If the string
;	contains #(Register) (for example #AX) then the value of that register
;	will be output.  It will not work for segment registers.
;
;	If the string contains ?(Register)[:(Register)] (for example ?EAX or
;	?AX:EBX) then the value of the register(s) is passed to the debugger
;	to display the label nearest to the given address.  (It, also, will
;	not work with segment registers.  If ?EAX is given, then the segment is
;	assumed to be the VMM code segment.
;
;
;   ENTRY:
;	ESI -> ASCIIZ string
;	DS -> 0
;
;   EXIT:
;	All registers and flags trashed
;
;   ASSUMES:
;	This procedure was called by the Trace_Out macro.  It assumes that
;	the stack is a pushad followed by a near call to this procedure.
;
;==============================================================================

VxD_DATA_SEG
Reg_Offset_Table LABEL WORD			; Order of PUSHAD
	dw	"DI"
	dw	"SI"
	dw	"BP"
	dw	"SP"
	dw	"BX"
	dw	"DX"
	dw	"CX"
	dw	"AX"
VxD_DATA_ENDS


BeginProc D_Out_Debug_String, Async_Service, NO_LOG

	push	ebp
	mov	ebp, esp			; Assumes EBP+8 = Pushad
	pushfd
	cld
	cli

OSC1_Loop:
	lodsb					; Get the next character
	test	al, al				; Q: End of string?
	jz	OSC1_Done			;    Y: Return
	cmp	al, "#" 			;    N: Q: Special register out?
	je	SHORT OSC1_Hex			;	   Y: Find out which one
	cmp	al, "?" 			;	Q: special lable out?
	je	short OSC1_Label		;	   Y: find out which one
OSC1_out:
	movzx	eax, al 			;	   N: Send char to COM
	VMMcall Out_Debug_Chr
	jmp	OSC1_Loop			; Loop until done

OSC1_Hex:
	call	Get_Register
	jnc	short OSC1_not_special

	cmp	bl, 2				; Q: Word output?
	jb	SHORT OSC1_Out_Byte		;    N: display byte
	je	SHORT OSC1_Out_Word		;    Y: Just display AX
						;    N: display dword
	rol	eax, 10h			;	AX = High word
	call	Out_Hex_Word			;	Display it
	rol	eax, 10h			;	AX = Low word
OSC1_Out_Word:
	call	Out_Hex_Word			; Display AX in hex
	jmp	OSC1_Loop			; Output next char

OSC1_Out_Byte:
	xchg	al, ah				; swap bytes to print just
	call	Out_Hex_Byte			; the low one!
	jmp	OSC1_Loop			; Output next char

OSC1_Label:
	xor	edx, edx
	cmp	byte ptr [esi], '='		;Q: '=' follows '?'?
	jne	short OSC1_not_exact		;   N: edx = 0
	or	edx, -1 			;   Y: edx = -1
	inc	esi
OSC1_not_exact:
	call	Get_Register
	jc	short show_label
	or	edx, edx			;Q: '=' followed '?'?
	jz	short OSC1_not_special		;   N:
	dec	esi				;   Y: dec back to '?'
OSC1_not_special:
	lodsb					; Get special char again
	jmp	OSC1_out			; display it, and continue

show_label:
	mov	ecx, eax			; save first value
	cmp	byte ptr [esi], ':'		;Q: selector separator?
	jne	short flat_offset		;   N:
	lodsb					;   Y: eat the ':'
	push	ecx				; save the seg
	call	Get_Register
	mov	ecx,eax
	pop	eax				; EAX:ECX is addr
	jc	short sel_offset
	xor	ecx,ecx 			; No second reg, zero offset
	mov	bl, 2
	jmp	short sel_offset

flat_offset:
	mov	ax, cs				; default selector value
	movzx	eax, ax
	mov	bl, 4
sel_offset:
	call	Show_Near_Label
	jmp	OSC1_Loop

OSC1_Done:					; The end
	popfd
	pop	ebp
	ret

EndProc D_Out_Debug_String



;******************************************************************************
;
;   D_Out_Debug_Chr
;
;   DESCRIPTION:
;
;   ENTRY:
;	AL contains character to output
;
;   EXIT:
;
;   USES:
;
;==============================================================================
BeginProc D_Out_Debug_Chr, Async_Service, NO_LOG

	push	eax
	push	edx
	mov	dl, al
	mov	eax, DS_Out_Char
	int	Debug_Serv_Int
	pop	edx
	pop	eax
	ret

EndProc D_Out_Debug_Chr



;******************************************************************************
;
;   D_In_Debug_Chr
;
;   DESCRIPTION:    read a char from the debugging device into al
;
;   ENTRY:
;
;   EXIT:
;	AL contains character read
;	ZF is set if AL = CTRL+C or ESC
;
;   USES:
;	eax
;
;==============================================================================
BeginProc D_In_Debug_Chr, Async_Service, NO_LOG

	mov	eax, DS_In_Char
	int	Debug_Serv_Int
IDC_Check_Esc:
	cmp	al, 3
	je	short IC_Exit
	cmp	al, 27
IC_Exit:
	ret

EndProc D_In_Debug_Chr



;******************************************************************************
;
;   D_Debug_Convert_Hex_Binary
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
BeginProc D_Debug_Convert_Hex_Binary, Async_Service, NO_LOG

	pushad
	xor	ebx, ebx
	mov	ecx, 8
Shift_Loop:
	shr	eax, 1
	adc	ebx, 0
	ror	ebx, 4
	loopd	Shift_Loop
	mov	[esp.Pushad_EAX], ebx
	popad
	ret

EndProc D_Debug_Convert_Hex_Binary



;******************************************************************************
;
;   D_Debug_Convert_Hex_Decimal
;
;   DESCRIPTION:
;	This procedure will convert a binary value to a value that will
;	display in decimal if printed in HEX.  In other words, the value
;	1Fh will be converted to 31h.  This is useful for Trace_Outs that
;	need to display decimal values.
;
;   ENTRY:
;	EAX = Number to convert
;
;   EXIT:
;	EAX = Converted value
;
;   USES:
;
;==============================================================================
BeginProc D_Debug_Convert_Hex_Decimal, Async_Service, NO_LOG

	pushad
	xor	ebx, ebx
	mov	ecx, 8
	mov	esi, 10
Div_Loop:
	xor	edx, edx
	idiv	esi
	or	ebx, edx
	ror	ebx, 4
	loop	Div_Loop
	mov	[esp.Pushad_EAX], ebx
	popad
	ret

EndProc D_Debug_Convert_Hex_Decimal



VxD_CODE_ENDS


;******************************************************************************
;******************************************************************************
;
; Real mode initialization code
;
;******************************************************************************

VxD_REAL_INIT_SEG

BeginProc debug_init

	mov	ax, Device_Load_Ok
	test	bx, Loading_From_INT2F		;Q: loading from INT 2F?
	jnz	SHORT load_ok			;   Y:
	test	bx, Duplicate_From_INT2F	;Q: already loaded?
	jz	SHORT load_ok			;   N:
	mov	dx, OFFSET INI_not_needed
	mov	ah, 9
	int	21h
	xor	dx, dx
	mov	ax, Abort_Device_Load OR No_Fail_Message
load_ok:
	xor	bx, bx
	xor	si, si
	ret

EndProc debug_init

INI_not_needed	db 'SYSTEM.INI entry "device=Debug.386" not needed.', 13, 10
		db 'WDEB386 is now forcing the load.', 13, 10, '$'

VxD_REAL_INIT_ENDS

	END debug_init
