PAGE 58,132
;******************************************************************************
TITLE DYNALINK.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	DYNALINK.ASM - Dyna link stuff and services
;
;   Version:	2.00
;
;   Date:	12-Mar-1990
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   12-Mar-1990 ARR Split off from VMTRAP.ASM to make it smaller
;
;==============================================================================

	.386p

;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************


	.XLIST
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE DebugSys.Inc
	INCLUDE OptTest.Inc
	INCLUDE Shell.Inc
	.LIST

VMM_CODE_SEG

VMM_CODE_ENDS

VMM_DATA_SEG

	EXTRN	Device_List_Head:DWORD
	EXTRN	DL_Error_Message:BYTE
	EXTRN	DL_Error_Msg_Dev_Number:BYTE
	EXTRN	DL_Error_Msg_Serv_Number:BYTE
	EXTRN	DL_Fatal_Error_Patch:BYTE

IFDEF DEBUG
	EXTRN	V86_Int_Profile:dword
	EXTRN	PM_Int_Profile:dword
	EXTRN	VMM_Int_Profile:dword
ENDIF
	EXTRN	VMM_DDB:byte
	EXTRN	Crit_Init_Flg:byte

DL_Error_Reenter_Flag	db  -1

VMM_DATA_ENDS



VMM_ICODE_SEG

VMM_ICODE_ENDS

;******************************************************************************

VMM_CODE_SEG

;******************************************************************************
;		     D Y N A - L I N K	 S E R V I C E S
;******************************************************************************


BeginDoc
;******************************************************************************
;
;   Hook_Device_Service
;
;   DESCRIPTION:
;	This service allows one device to monitor or replace a device service.
;	EXTREME CARE must be made here not to destroy the functionality of
;	the device whose routine is being monitored or replaced.  This service
;	also allows VMM services to be hooked (the VMM is device 1).
;
;	Hooking a service is often useful for monitoring activities of
;	other devices.	For example, if a device needed to know whenever
;	a VM was set into background mode it could use the following code:
;
;	    (Initialization code)
;		    mov     eax, Set_Time_Slice_Priority
;		    mov     esi, OFFSET32 My_Hook_Proc
;		    VMMcall Hook_Device_Service
;		    jc	    Error!
;		    mov     [Real_Proc], esi
;
;	    BeginProc My_Hook_Proc
;		    test    eax, VMStat_Background
;		    jz	    SHORT MHP_Chain
;		    pushad
;		    (Do something here)
;		    popad
;	    MHP_Chain:
;		    jmp     [Real_Proc]
;	    EndProc My_Hook_Proc
;
;	Every time a VxD calls the "Set_Time_Slice_Priority", the My_Hook_Proc
;	procedure will be called.  The hook procedure should normally chain
;	to the actual device or VMM service although this is not required.
;	Also be sure to save and restore any registers in your hook procedure.
;
;	You will notice that the example initialization code moves "Set_Time_-
;	Slice_Priority" into EAX.  Remember, services are defined as EQUATES,
;	not external procedure references.  Thus, "Set_Time_Slice_Priority"
;	is just a number.  (VMM device ID << 16 + Service number).
;
;	Your hook must preserve all registers that are not modified by the
;	service you have hooked.  Also, if flags are a passed as a entry or
;	exit parameter your hook procedure must also preserve the flags.
;
;	Be careful about hooking C calling convention (stack based) services.
;	If you want to examine the "back end" of a C calling convention service
;	you will need to copy the entire parameter stack frame before calling
;	the actual service.
;
;	More than one VxD can hook a device service.  The last hook installed
;	will be the first one called.
;
;   ENTRY:
;	EAX = Device ID << 16 + Service number (use service equate)
;	ESI = New procedure
;
;   EXIT:
;	If carry clear then
;	    ESI = Old dynalink procedure
;	else
;	    ERROR.  Invalid Device or Service number
;
;   USES:
;	ESI, Flags
;
;==============================================================================
EndDoc

BeginProc Hook_Device_Service, SERVICE

	push	eax				; These get stompped
	push	ebx
	push	ecx
	push	edx

	movzx	ebx, ax 			; EBX = Service number
	shr	eax, 16 			; EAX = Device ID

	call	Find_DL_Node			; ECX -> Node
	jecxz	SHORT HDS_Invalid		; If ECX = 0 then not found

	cmp	ebx,[ecx.DDB_Service_Table_Size]; Q: Is service # in range
	jae	SHORT HDS_Invalid		;    N: ERROR

	mov	edx, [ecx.DDB_Service_Table_Ptr]; EDX -> Service table
	lea	edx, [edx][ebx*4]		; [EDX] = OFFSET of procedure

	xchg	esi, DWORD PTR [edx]		; Get old/Set new service

	clc					; Return carry clear (worked)

HDS_Exit:
	pop	edx
	pop	ecx
	pop	ebx
	pop	eax
	ret

;
;   Either the Device ID or the service # was invalid.	Return with carry set.
;
HDS_Invalid:
	stc
	jmp	HDS_Exit


EndProc Hook_Device_Service




;******************************************************************************
;
;   Dyna_Link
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

BeginProc Dyna_Link, NO_LOG

;
;   DO NOT PLACE AN STI IN THIS CODE SEQUENCE!!!  INTERRUPTS MUST BE OFF!!!
;   If a VxD executes a dynalink with interrupts OFF we need to leave them
;   off!
;
	Assert_Ints_Disabled

	mov	esi, [ebp.Client_EIP]		; ESI = IP of software int
	movzx	eax, WORD PTR [esi+2]		; EAX = Device ID
	movzx	ebx, WORD PTR [esi]		; EBX = Service number

	call	Find_DL_Node			; ECX -> Node
	jecxz	SHORT DL_Not_Found		; If ECX = 0 then not found

	btr	ebx, DL_Jmp_Bit 		; Reset high bit of service
	pushfd					; Save carry flag

	cmp	ebx,[ecx.DDB_Service_Table_Size]; Q: Is service # in range
	jae	DL_Out_Of_Range 		;    N: ERROR

	mov	edx, [ecx.DDB_Service_Table_Ptr]; EDX -> Service table
	lea	edx, [edx][ebx*4]		; [EDX] = OFFSET of procedure

	cmp	dword ptr [edx], 0		;Q: service implemented?
	je	DL_Not_Implemented		;   N:

	mov	ax, 15FFh			; Assume it is a VxDCall
	popfd					; Q: Is it really a call?
	jnc	SHORT DL_Patch_Instruction	;    Y: EAX is correct (call)
	mov	ax, 25FFh			;    N: Indirect near jump

DL_Patch_Instruction:
	sub	esi, 2				; Back up IP to software int
	mov	[ebp.Client_EIP], esi
	mov	WORD PTR [esi], ax		; Indirect near call/near jmp
	mov	DWORD PTR [esi+2], edx		; Through this memory address

	ret					; Return to execute call

;
;   Unable to find device ID in dynalink list.	If service number = 0 then
;   return to caller with EAX = 0.  Otherwise, attempt to crashe the current
;   VM.
;
DL_Not_Found:
	test	ebx, ebx			; Q: Get version call?
	jnz	SHORT DL_Invalid_Device 	;    N: INVALID!
						;    Y: Return with EAX = 0
DL_Get_Ver_No_Here:
	mov	ax, 00B8h			; Patch to mov eax,0/stc
	mov	edx, 0F9000000h 		; F9h = Stc
	test	WORD PTR [esi], 8000h		; Q: Is this a JUMP?
	jz	DL_Patch_Instruction		;    N: Patch like get version
;
;   This was a VxD JUMP so we'll patch it to:
;	xor	eax, eax
;	stc
;	ret
;	nop
;	nop
;
	mov	ax, 0C033h
	mov	edx, 09090C3F9h
	jmp	DL_Patch_Instruction

DL_Invalid_Device:
	Trace_Out "ERROR: Dynalink call for device #EAX service #EBX"
	Debug_Out "This device does not exist"

;
;   This dynalink call was invalid either because the device does not exist
;   or the call is not supported by the loaded version of the device.  If
;   we are initializing the system then fatal exit with an error message.
;   Otherwise, try to put up a dialog for the user to respond to.  If we get
;   an invalid dynalink call while putting up the error message then we'll
;   fatal error.
;
;   At this point ESI -> Past Int 20h instruction, EAX = Device ID and
;   EBX = Service number
;
DL_Invalid_Dynalink:
	mov	edx, eax
	mov	edi, OFFSET32 DL_Error_Msg_Dev_Number
	call	Convert_Word_To_Hex
	mov	edx, ebx
	mov	edi, OFFSET32 DL_Error_Msg_Serv_Number
	call	Convert_Word_To_Hex

	cmp	[Crit_Init_Flg], 0
	je	SHORT DL_Fatal_Error

	inc	[DL_Error_Reenter_Flag]
	jnz	SHORT DL_Fatal_Error

	sti
	pushad
	VMMcall Begin_Reentrant_Execution
	push	ecx
	xor	edi, edi
	mov	eax, MB_SYSTEMMODAL OR MB_ASAP OR MB_ICONEXCLAMATION OR MB_NOWINDOW OR MB_YESNO OR MB_DEFBUTTON1
	mov	ecx, OFFSET32 DL_Error_Message
	mov	ebx, [Cur_VM_Handle]
	VxDcall SHELL_SYSMODAL_Message
	pop	ecx
	VMMcall End_Reentrant_Execution
	dec	[DL_Error_Reenter_Flag]
	cmp	eax, IDNO
	popad
	cli
	jne	DL_Get_Ver_No_Here
;
;   Try to crash the current VM
;
	mov	ebx, [Cur_VM_Handle]
	cmp	ebx, [Sys_VM_Handle]
	je	DEBFAR DL_Fatal_Error

	mov	eax,GSDVME_DevNuke
	lea	edx,[VMM_DDB.DDB_Name]
	xor	ecx,ecx
	inc	ecx
	VMMCall GetSetDetailedVMError	; Set Error

	xor	ecx, ecx		; Can't continue exec in this VM
	mov	eax, 5000		; Wait for up to 5 seconds to close
	VMMcall Close_VM




;
;	Crash the entire system.
;
DL_Fatal_Error:
	mov	[DL_Fatal_Error_Patch], 0	; Truncate error message
	Fatal_Error <OFFSET32 DL_Error_Message>


;
;   The device EAX exists but the service is out of range.  Try to crash
;   the current VM.
;
DL_Out_Of_Range:
	popfd					; These were pushed
	Trace_Out "ERROR: Dynalink call #EBX for device #EAX is invalid"
	Debug_Out "  service is out of range (num services = #ECX)"
	test	ebx, ebx			; Q: Is this a get version?
	jnz	DL_Invalid_Dynalink		;    N: Hideous error
	jmp	DL_Get_Ver_No_Here

DL_Not_Implemented:
	popfd
	Trace_Out "ERROR: Dynalink call #EBX for device #EAX is invalid"
	Debug_Out "  service is not implemented in loaded version of the device"
	jmp	DL_Invalid_Dynalink

EndProc Dyna_Link

;******************************************************************************
;
;   Convert_Word_To_Hex
;
;   DESCRIPTION:
;	Fills in 4 ASCII bytes at buffer pointed to by EDI to the hex value
;	passed in DX
;
;   ENTRY:
;	DX = Word to convert to hex value
;	EDI -> Buffer to fill in
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

VMM_DATA_SEG
Hex_Char_Tab LABEL BYTE
	db	"0123456789ABCDEF"
VMM_DATA_ENDS

BeginProc Convert_Word_To_Hex

	cld
	pushad
	mov	ecx, 4
CWH_Loop:
	rol	dx, 4
	mov	eax, edx
	and	eax, 1111b
	mov	al, Hex_Char_Tab[eax]
	stosb
	loopd	CWH_Loop

	popad
	ret

EndProc Convert_Word_To_Hex

;******************************************************************************
;
;   Find_DL_Node
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Device ID
;
;   EXIT:
;	ECX -> Dyna-Link node
;
;   USES:
;
;==============================================================================

BeginProc Find_DL_Node, NO_LOG

	mov	ecx, [Device_List_Head]
FDLN_Search_Loop:
	jecxz	SHORT FDLN_Exit 		; If NULL then not found
	cmp	[ecx.DDB_Req_Device_Number], ax ; Q: Is this the right device?
	je	SHORT FDLN_Exit 		;    Y: OK -- Done
	mov	ecx, [ecx.DDB_Next]		;    N: Keep looking
	jmp	FDLN_Search_Loop

FDLN_Exit:
	ret

EndProc Find_DL_Node






IFDEF DEBUG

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

BeginProc Debug_Get_DL_Addr, PUBLIC

	pushad

	and	ebx, NOT DL_Jmp_Mask
	mov	[ebp.Client_EAX], 0		; Assume we won't find it

	movzx	eax, WORD PTR [ebp.Client_EBX+2]
	movzx	ebx, [ebp.Client_BX]

	call	Find_DL_Node			; ECX -> Node
	jecxz	SHORT DGDLA_Exit		; If ECX = 0 then not found

	cmp	ebx,[ecx.DDB_Service_Table_Size]; Q: Is service # in range
	jae	SHORT DGDLA_Exit		;    N: ERROR

	mov	edx, [ecx.DDB_Service_Table_Ptr]; EDX -> Service table
	mov	edx, [edx][ebx*4]		; EDX = OFFSET of procedure

	mov	[ebp.Client_EAX], edx		; Return this to the debugger

DGDLA_Exit:
	popad
	ret

EndProc Debug_Get_DL_Addr




;******************************************************************************
;
;   Debug_Dump_Profile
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

BeginProc Debug_Dump_Profile, PUBLIC

	pushad

	mov	ebx, [Device_List_Head]
DDP_Search_Loop:
	cmp	[ebx.DDB_Service_Table_Size], 0
	je	DDP_Next_Device_No_Pause

	movzx	eax, [ebx.DDB_Req_Device_Number]
	Trace_Out "PROFILE FOR DEVICE #AX -- ", No_EOL

	mov	ecx, 8
	lea	esi, [ebx.DDB_Name]
DDP_Dump_Name_Loop:
	cld
	lodsb
	VMMcall Out_Debug_Chr
	loopd	DDP_Dump_Name_Loop
	Trace_Out " "
	Trace_Out "  Count  (decimal)   Num   Address  Service name"

	mov	esi, [ebx.DDB_Service_Table_Ptr]
	xor	ecx, ecx
DDP_Dump_Loop:
	mov	edx, DWORD PTR [esi][ecx*4]

	pushad
	lea	esi, [edx-4]
	mov	ecx, 4
EXTRN	DEBUG_ValidateLinear:NEAR
	call	DEBUG_ValidateLinear
	popad
	jnc	SHORT DDP_Memory_Present
	Trace_Out "== Memory not present ==  #EDX  ?EDX"
	jmp	SHORT DDP_Next_Line

DDP_Memory_Present:
	mov	eax, DWORD PTR [edx][-4]
	mov	edi, eax
	VMMcall Debug_Convert_Hex_Decimal
	Trace_Out "#EDI  #EAX  #CX  #EDX  ?EDX"

DDP_Next_Line:
	inc	ecx
	cmp	ecx, [ebx.DDB_Service_Table_Size]
	jae	SHORT DDP_Next_Device
	TestReg ecx, 1111b
	jnz	DDP_Dump_Loop
	VMMcall In_Debug_Chr
	jz	SHORT DDP_Exit
	cmp	al, '+'
	jne	DDP_Dump_Loop
	Trace_Out " "
	Trace_Out " "
DDP_Next_Device_No_Pause:
	mov	ebx, [ebx.DDB_Next]		 ;    N: Keep looking
	test	ebx, ebx
	jz	SHORT DDP_Exit			; If NULL then not found
	jmp	DDP_Search_Loop

DDP_Next_Device:
	mov	ebx, [ebx.DDB_Next]		 ;    N: Keep looking
	test	ebx, ebx
	jz	SHORT DDP_Exit			; If NULL then not found
	VMMcall In_Debug_Chr
	jz	SHORT DDP_Exit
	Trace_Out " "
	Trace_Out " "
	jmp	DDP_Search_Loop

DDP_Exit:
	popad
	ret

EndProc Debug_Dump_Profile


;******************************************************************************
;
;   Reset_DL_Profile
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

BeginProc Reset_DL_Profile

	Trace_Out "Are you sure you want to reset the service profile counts (Y/N)? ", NO_EOL
	EXTRN	Debug_Confirm:NEAR
	call	Debug_Confirm
	jc	SHORT RDP_Exit

	mov	ebx, [Device_List_Head]
RDP_Search_Loop:
	mov	esi, [ebx.DDB_Service_Table_Ptr]

	xor	ecx, ecx
RDP_Dump_Loop:
	mov	edx, DWORD PTR [esi][ecx*4]

	pushad
	lea	esi, [edx-4]
	mov	ecx, 4
	call	DEBUG_ValidateLinear
	popad
	jc	SHORT RDP_Next_Service

RDP_Memory_Present:
	mov	DWORD PTR [edx][-4], 0

RDP_Next_Service:
	inc	ecx
	cmp	ecx, [ebx.DDB_Service_Table_Size]
	jae	SHORT RDP_Next_Device
	jmp	RDP_Dump_Loop

RDP_Next_Device:
	mov	ebx, [ebx.DDB_Next]		 ;    N: Keep looking
	test	ebx, ebx
	jnz	RDP_Search_Loop
RDP_Exit:
	ret

EndProc Reset_DL_Profile


;******************************************************************************
;
;   Debug_Dump_Int_Profile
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

BeginProc Debug_Dump_Int_Profile

	xor	ecx, ecx

	Trace_Out "Int  V86 Ints    PM Ints   VMM Ints     Total"

DDIP_Line_Loop:
	mov	eax, V86_Int_Profile[ecx*4]
	mov	ebx, PM_Int_Profile[ecx*4]
	mov	edx, VMM_Int_Profile[ecx*4]
	lea	esi, [eax+ebx]
	add	esi, edx
	Trace_Out "#CL  #EAX   #EBX   #EDX   #ESI"
	inc	ecx
	cmp	ecx, Num_IDT_Entries
	je	SHORT DDIP_Exit
	TestReg ecx, 1111b
	jnz	DDIP_Line_Loop
	VMMcall In_Debug_Chr
	jnz	DDIP_Line_Loop

DDIP_Exit:
	ret

EndProc Debug_Dump_Int_Profile


;******************************************************************************
;
;   Reset_Int_Profile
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

BeginProc Reset_Int_Profile

	Trace_Out "Are you sure you want to reset the interrupt profile counts (Y/N)? ", NO_EOL
	call	Debug_Confirm
	jc	SHORT RIP_Exit

	xor	ecx, ecx
	xor	eax, eax
RIP_Nuke_Em:
	mov	V86_Int_Profile[ecx*4], eax
	mov	PM_Int_Profile[ecx*4], eax
	mov	VMM_Int_Profile[ecx*4], eax
	inc	ecx
	cmp	ecx, Num_IDT_Entries
	jb	SHORT RIP_Nuke_Em
	Trace_Out "Counts reset"

RIP_Exit:
	ret

EndProc Reset_Int_Profile


ENDIF

VMM_CODE_ENDS

	END
