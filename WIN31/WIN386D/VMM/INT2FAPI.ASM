PAGE 58,132
;******************************************************************************
TITLE INT2FAPI.ASM - Windows/386 Int 2Fh API
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1990
;
;   Title:	INT2FAPI.ASM - Windows/386 Int 2Fh API
;
;   Version:	3.00
;
;   Date:	07-Mar-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   07-Mar-1989 RAL Original (version 3.0 API)
;   05-May-1989 RAL Uses new Simulate_Far_Jmp parameters
;   09-May-1989 RAL Fixed Create_Int2F_Inst_Table to work with 2 devices
;   06-Jun-1989 RAL Supports Int 31h service detection call
;   13-Nov-1989 RAL Mode switch & calls time-slicer when sys VM is idle
;   11-Sep-1991 RAL Fixed bug in Hook_Device_XXX_API to return address of old
;		    handler correctly
;
;==============================================================================

	.386p


;******************************************************************************
;			       I N C L U D E S
;******************************************************************************

	.xlist
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE int2Fapi.Inc
	INCLUDE OptTest.Inc
	.list

VMM_CODE_SEG
	EXTRN	Time_Slice_Sys_VM_Idle:NEAR
	EXTRN	Begin_PM_Exec:NEAR
	EXTRN	DPMI_MS_DOS_Extension:NEAR
VMM_CODE_ENDS


VMM_DATA_SEG
	EXTRN	PM_CB_Size:DWORD
	EXTRN	MSDOS_API_Ext_String:BYTE

inst_blk_list	dd  0		; ptr to heap blk used for instance data table

VMM_DATA_ENDS

;******************************************************************************

VMM_IDATA_SEG

Extrn	Bad_Instance_Err:byte

VMM_IDATA_ENDS


VMM_ICODE_SEG

;******************************************************************************
;
;   Int_2F_API_Init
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

BeginProc Int_2F_API_Init, PUBLIC

	pushad

;
;   Hook the interrupt chain in V86 mode
;
	mov	eax, 2Fh
	mov	esi, OFFSET32 Int_2F_API_Handler
	VMMcall Hook_V86_Int_Chain

;
;   Hook the interrupt chain in Prot Mode
;
	mov	eax, 2Fh
	VMMcall Get_PM_Int_Vector
	mov	[Next_I2F_CS], ecx
	mov	[Next_I2F_EIP], edx

	mov	esi, OFFSET32 Int_2F_PM_API_Handler
	VMMcall Allocate_PM_Call_Back

	movzx	edx, ax
	mov	ecx, eax
	shr	ecx, 16
	mov	eax, 2Fh
	VMMcall Set_PM_Int_Vector

;
;   Set up API to get the Current VM ID for compatibility with 2.xx
;
	mov	esi, OFFSET32 Get_VMID_Compatibility_Call
	VMMCall Allocate_V86_Call_Back
	mov	[Compat_Call_Addr], eax

;
;   Set up MS-DOS Extension API entry point call-back address
;
	mov	esi, OFFSET32 DPMI_MS_DOS_Extension
	VMMCall Allocate_PM_Call_Back
	mov	[MS_DOS_Ext_Call_Addr], eax

;
;   Allocate a call-back break-point for the real->PM switch address
;
	mov	esi, OFFSET32 Begin_PM_Exec
	VMMCall Allocate_V86_Call_Back
	mov	[Mode_Switch_CSIP], eax

	popad
	ret

EndProc Int_2F_API_Init


;******************************************************************************
;
;   SegOfftoLin
;
;   DESCRIPTION:
;
;   ENTRY:	    EAX = seg * 10000h + off
;
;   EXIT:	    EAX = linear adr
;
;   USES:
;
;==============================================================================

BeginProc SegOfftoLin

	push	ebx
	movzx	ebx, ax
	xor	ax, ax
	shr	eax, 12
	add	eax, ebx
	pop	ebx
	ret

EndProc SegOfftoLin


;******************************************************************************
;
;   Create_Int2F_Inst_Table
;
;   DESCRIPTION:    Process info chain built during Win386 startup broadcast,
;		    and build table of instance data.
;
;   ENTRY:	    esi is linear address of start of chain
;		    eax = Max Number of list entries to process on this call
;
;   EXIT:	    esi is linear address of balance of chain
;
;   USES:	    all but segs,EBP
;
;==============================================================================

BeginProc Create_Int2F_Inst_Table, PUBLIC

Inst_Heap_Block_Size	EQU	10

;
; NOTE that we will waste whatever part of any block that is not used
;      on each call (either because we reach the entry EAX max number of
;      list elements to process, or exhaust the list).
;
;      For this reason do not make this value too big.
;

	push	eax				; Save Max number to process

	cmp	[inst_blk_list], 0
	jne	short NotFrstCall
	mov	eax, LF_Use_Heap
	mov	ecx, Inst_Heap_Block_Size * SIZE InstDataStruc
	push	esi
	VMMCall List_Create
	mov	[inst_blk_list], esi
	pop	esi
NotFrstCall:
	xor	ecx, ecx			; init # of available entries
next_chain_rec:
	or	esi, esi			; Q: End of chain?
	jz	ciit_exit			;    Y: Done!
	cmp	dword ptr [esp],0		; Q: Reached max to process?
	jz	ciit_exit			;    Y: Done!
	dec	dword ptr [esp] 		; Doing next rec

	mov	eax, [esi.SIS_Instance_Data_Ptr]
	or	eax, eax			;Q: instance table for entry?
	jz	DEBFAR no_inst_tab		;   N:
	call	SegOfftoLin			; eax = linear of table
	mov	ebx, eax
next_entry:
	Begin_Touch_1st_Meg
	mov	eax, [ebx.IIS_Ptr]
	End_Touch_1st_Meg
	or	eax, eax			;Q: end of list?
	jz	DEBFAR no_inst_tab		;   Y:
	call	SegOfftoLin			; eax = linear of entry

	jecxz	short alloc_heap_blk
	jmp	short add_item
alloc_heap_blk:
	push	esi
	push	eax
	mov	esi, [inst_blk_list]
	VMMCall List_Allocate
	VMMCall List_Attach
	mov	edi, eax
	pop	eax
	pop	esi
	mov	ecx, Inst_Heap_Block_Size
add_item:
	mov	[edi.InstLinAddr], eax
	Begin_Touch_1st_Meg
	movzx	eax, [ebx.IIS_Size]
	End_Touch_1st_Meg
	mov	[edi.InstSize], eax
	mov	[edi.InstType], ALWAYS_Field
	xor	eax, eax
	mov	[edi.InstLinkF], eax
	mov	[edi.InstLinkB], eax
	push	ecx
	VMMCall _AddInstanceItem, <edi, 0>

	or	eax,eax
	jnz	short InstAddOK
	debug_out "_AddInstanceItem failed InstDataStruc @#EDI Create_Int2F_Inst_Table"
	mov	esi, OFFSET32 Bad_Instance_Err
	xor	eax, eax			; no exit flags
	VMMjmp	Fatal_Error_Handler

InstAddOK:
	pop	ecx
	add	edi, SIZE InstDataStruc
	dec	ecx

	add	ebx, SIZE Instance_Item_Struc
	jmp	next_entry
no_inst_tab:
	mov	eax, [esi.SIS_Next_Ptr]
	call	SegOffToLin
	mov	esi, eax
	jmp	next_chain_rec

ciit_exit:
	pop	eax		; Discard entry count
	ret

EndProc Create_Int2F_Inst_Table


VMM_ICODE_ENDS




VMM_DATA_SEG

EXTRN Device_List_Head:DWORD

Compat_Call_Addr	dd	?
MS_DOS_Ext_Call_Addr	dd	?

Mode_Switch_CSIP    dd	    ?

Next_I2F_CS	    dd	    ?
Next_I2F_EIP	    dd	    ?



I2F_Low_Fun_Table LABEL DWORD
	dd	OFFSET32 I2F_Install_Check		; 00h
	dd	OFFSET32 I2F_Reflect			; 01h
	dd	OFFSET32 I2F_Get_VMID_Call_Addr 	; 02h
I2F_Max_Low_Function = (($-I2F_Low_Fun_Table) / 4) - 1


I2F_High_Fun_Table LABEL DWORD
	dd	OFFSET32 I2F_Idle			; 80h
	dd	OFFSET32 I2F_Begin_Critical		; 81h
	dd	OFFSET32 I2F_End_Critical		; 82h
	dd	OFFSET32 I2F_Get_VMID			; 83h
	dd	OFFSET32 I2F_Get_Device_API_Entry_Point ; 84h
	dd	OFFSET32 I2F_Switch_VM_And_Call_Back	; 85h
	dd	OFFSET32 I2F_Test_Int31_Avail		; 86h
	dd	OFFSET32 I2F_Get_Mode_Switch_Info	; 87h
	dd	OFFSET32 I2F_Reflect			; 88h ; OLD GET LDT BASE SEL
	dd	OFFSET32 I2F_Windows_Kernel_Idle	; 89h
	dd	OFFSET32 I2F_API_Extension		; 8Ah
	dd	OFFSET32 I2F_Set_Focus			; 8Bh
I2F_Max_High_Function = (($-I2F_High_Fun_Table) / 4) - 1

VMM_DATA_ENDS


VMM_CODE_SEG

;******************************************************************************
;
;   Int_2F_PM_API_Handler
;
;   DESCRIPTION:
;	This procedure is called from a protected mode call-back break point.
;	If the Int_2F_API_Handler returns with carry set then this procedure
;	will jump to
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Int_2F_PM_API_Handler

	cmp	[ebp.Client_AH], W386_Int_Multiplex
	je	SHORT I2F_Win386_Mult_From_PM
	mov	ecx, [Next_I2F_CS]
	mov	edx, [Next_I2F_EIP]
	VMMjmp	Simulate_Far_Jmp

I2F_Win386_Mult_From_PM:
	VMMcall Simulate_Iret
	jmp	SHORT I2F_Win386_Mult

EndProc Int_2F_PM_API_Handler


;******************************************************************************
;
;   Int_2F_API_Handler
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM handle of INT 2F guy (current VM)
;	EBP = Client pointer of EBX
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Int_2F_API_Handler, High_Freq

	cmp	[ebp.Client_AH], W386_Int_Multiplex
	je	SHORT I2F_Win386_Mult
I2F_Reflect:
	stc
	ret

;
;   Int 2F on Win386 multiplex.
;
I2F_Win386_Mult:
	movzx	eax, [ebp.Client_AL]
	btr	eax, 7
	jc	SHORT I2F_High_Function
	cmp	eax, I2F_Max_Low_Function
	ja	SHORT I2F_Reflect
	jmp	I2F_Low_Fun_Table[eax*4]

I2F_High_Function:
	cmp	eax, I2F_Max_High_Function
	ja	SHORT I2F_Reflect
	jmp	I2F_High_Fun_Table[eax*4]

;
;   Install check/Get version (AX=1600h).  Return with AL=Major, AH=Minor.
;
I2F_Install_Check:

	VMMCall Get_VMM_Version

	xchg	ah,al			; Switch major and minor
	mov	[ebp.Client_AX], ax
	clc
	ret

;
;   Get call-back address to get VM ID for compatibility with version 2.xx.
;   (AX=1602h)
;
I2F_Get_VMID_Call_Addr:
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
IFDEF DEBUG
	jz	SHORT I2F_GVCA_OK
	Debug_Out "ERROR:  PM application requested VM ID compatibility call-back address"
I2F_GVCA_OK:
ENDIF
	jnz	SHORT I2F_Eat_Int
	mov	eax, [Compat_Call_Addr]
	mov	[ebp.Client_DI], ax
	shr	eax, 16
	mov	[ebp.Client_ES], ax
I2F_Eat_Int:
	clc
	ret

;
;   VM is signaling that it is idle (AX=1680h).  Release time-slice and
;   return with client's AL=0 to indicate that function worked.
;
I2F_Idle:
    ;
    ; This critical section check here is REQUIRED for NOVELL to work
    ;	properly. They like to issue release time slice when in the critical
    ;	section and get upset if we actually do it (they are not really
    ;	idle)
    ;
	mov	edx,ebx
	VMMCall Get_Crit_Section_Status
	jecxz	I2f_DoRelease		; Crit section unowned
	cmp	edx,ebx 		; Critical section owned by this guy?
	je	short I2F_Return_Success; Yes, release time slice is silly
I2f_DoRelease:
	VMMcall Release_Time_Slice
	Assumes_Fall_Through I2F_Return_Success

I2F_Return_Success:
	mov	[ebp.Client_AL], 0
	clc
	ret

;
;   Begin critical section (AX=1681h).	Enter critical section and return
;   with client's AL=0 to indicate that function worked.
;
I2F_Begin_Critical:
	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMcall Begin_Critical_Section
	jmp	I2F_Return_Success

;
;   End critical section (AX=1682h).  Exit critical section and return
;   with client's AL=0 to indicate that function worked.
;
I2F_End_Critical:
	VMMcall End_Critical_Section
	jmp	I2F_Return_Success

;
;   Get VM ID (AX=1683h).  Return VM ID of current VM in client's BX and
;   return with client's AL=0 to indicate that function worked.
;
I2F_Get_VMID:
	mov	eax, [ebx.CB_VMID]
	mov	[ebp.Client_BX], ax
	jmp	I2F_Return_Success

;
;   Test for Int 31h services available (AX=1686h).  Return with AX=0 only
;   if VM is currently in protected mode.  Otherwise, leave AX unchanged
;   to indicate that Int 31h services can not be called.
;
I2F_Test_Int31_Avail:
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT I2F_Dont_Modify_AX
	mov	[ebp.Client_AX], 0
I2F_Dont_Modify_AX:
	clc
	ret

;
;   AX=1689h, BX=Flags
;   This entry point is called by kernel with flags to indicate which
;   parts of Windows are busy.	Currently, there is only one flag to'
;   indicate that the mouse is busy (a button is pressed).
;
I2F_Windows_Kernel_Idle:
IFDEF DEBUG
	TestMem [ebp.Client_Flags], IF_Mask
	jnz	SHORT I2F_KI_Ints_Are_On
	Debug_Out "ERROR:  Kernel called Win386 idle with interrupts disabled"
I2F_KI_Ints_Are_On:
ENDIF
	VMMcall Enable_VM_Ints

	TestMem [ebp.Client_BX], Win_Idle_Mouse_Busy
	jz	SHORT I2F_WKI_Is_Idle

	mov	eax, ebx
	VMMcall Get_Execution_Focus
	cmp	ebx, eax			; Q: Is windows the focus?
	je	I2F_Dont_Modify_AX		;    Y: It's not idle!
	mov	ebx, eax			;    N: This guy is idle!*

I2F_WKI_Is_Idle:
	Assert_VM_Handle ebx
	cmp	ebx, [Sys_VM_Handle]		; Q: From the system VM?
	jne	I2F_Idle			;    N: Just release time
	call	Time_Slice_Sys_VM_Idle		;    Y: Do idle stuff
	jmp	I2F_Return_Success		;	and zero AX


;
;   DPMI Vendor Specific API Extension Call
;
I2F_API_Extension:
	Client_Ptr_Flat esi, ds, si
	mov	edi, OFFSET32 MSDOS_API_Ext_String
	cld
I2F_Cmp_String_Loop:
	cmpsb
	jne	I2F_Reflect
	cmp	BYTE PTR [esi-1], 0
	jne	I2F_Cmp_String_Loop

	mov	eax, [MS_DOS_Ext_Call_Addr]
	mov	[ebp.Client_DI], ax
	shr	eax, 16
	mov	[ebp.Client_ES], ax
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jz	I2F_Return_Success
	mov	WORD PTR [ebp.Client_DI][2], 0
	jmp	I2F_Return_Success

BeginDoc
;
;   Windows Int 2Fh API -- Set focus to specified VM
;
;   To call:
;	AX = 168Bh
;	BX = 0 -- Force focus to current VM
;	  != 0 -- Force focus to VM ID contained in BX
;	Execute an Int 2Fh
;
;   Returns:
;	AX = 0 if focus has been changed to specified VM
;
EndDoc

I2F_Set_Focus LABEL NEAR
	Assert_Cur_VM_Handle ebx
	movzx	ecx, [ebp.Client_BX]		; ECX = ID of VM to set focus to
	jecxz	I2F_SF_This_VM			; If 0 ID then set to cur VM
						; else look for VM ID
I2F_SF_Search_Loop:
	cmp	[ebx.CB_VMID], ecx		; Q: Is this the right VM?
	je	SHORT I2F_SF_This_VM		;    Y: Set focus here
	VMMcall Get_Next_VM_Handle		;    N: Try next
	cmp	ebx, [Cur_VM_Handle]		;	Q: End of list?
	jne	SHORT I2F_SF_Search_Loop	;	   N: Keep looking
	jmp	I2F_Dont_Modify_AX		;	   Y: Return error

I2F_SF_This_VM:
	Trace_Out "Critial set-focus to VM #EBX forced using Int 2Fh API"
	mov	eax, Set_Device_Focus		; Set the focus of all critical
	xor	edx, edx			; devices to this VM
	xor	esi, esi			; No special flags
	VMMcall System_Control

	jmp	I2F_Return_Success

EndProc Int_2F_API_Handler


;******************************************************************************
;
;   I2F_Get_Device_API_Entry_Point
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

BeginProc I2F_Get_Device_API_Entry_Point

	movzx	eax, [ebp.Client_BX]
	cmp	eax, Undefined_Device_ID
	je	SHORT I2F_GDA_No_API

	call	Find_DDB
	jecxz	SHORT I2F_GDA_No_API


	mov	esi, DDB_V86_API_Proc
	mov	edi, DDB_V86_API_CSIP
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT I2F_GDA_Test_Exists
	mov	esi, DDB_PM_API_Proc
	mov	edi, DDB_PM_API_CSIP

I2F_GDA_Test_Exists:
	lea	edx, [ecx+esi]
	cmp	DWORD PTR [edx], 0
	je	SHORT I2F_GDA_No_API

	mov	eax, DWORD PTR [ecx+edi]
	test	eax, eax
	jnz	SHORT I2F_GDA_Exit

	mov	esi, OFFSET32 Device_API_Call
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT I2F_GDA_V86_Call_Back
	VMMcall Allocate_PM_Call_Back
	jmp	SHORT I2F_GDA_Save_BP

I2F_GDA_V86_Call_Back:
	VMMcall Allocate_V86_Call_Back

I2F_GDA_Save_BP:
	mov	DWORD PTR [ecx+edi], eax

I2F_GDA_Exit:
	mov	[ebp.Client_DI], ax
	shr	eax, 16
	mov	[ebp.Client_ES], ax
	clc
	ret

I2F_GDA_No_API:
	xor	eax, eax
	jmp	I2F_GDA_Exit


EndProc I2F_Get_Device_API_Entry_Point


;******************************************************************************
;
;   Device_API_Call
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

BeginProc Device_API_Call

	VMMcall Simulate_Far_Ret
	CallRet [edx]

EndProc Device_API_Call


;******************************************************************************
;
;   I2F_Switch_VM_And_Call_Back
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	Carry clear (eat Int 2Fh)
;
;   USES:
;
;==============================================================================

BeginProc I2F_Switch_VM_And_Call_Back

	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT I2F_SVCB_Error

	movzx	eax, [ebp.Client_BX]
	mov	ecx, ebx
I2F_SVCB_Loop:
	cmp	eax, [ebx.CB_VMID]
	je	SHORT I2F_SVCB_Found_VM
	VMMcall Get_Next_VM_Handle
	cmp	ebx, ecx
	jne	I2F_SVCB_Loop
	mov	[ebp.Client_AX], 1
	jmp	SHORT I2F_SVCB_Error

I2F_SVCB_Found_VM:
	mov	ax, [ebp.Client_DX]
	shl	eax, 16
	mov	ax, [ebp.Client_SI]
	cmp	eax, Reserved_High_Boost
	jb	SHORT I2F_SVCB_Boost_OK
	mov	[ebp.Client_AX], 2
	jmp	SHORT I2F_SVCB_Error

I2F_SVCB_Boost_OK:
	movzx	ecx, [ebp.Client_CX]
	TestReg ecx, <NOT(11b)>
	jz	SHORT I2F_SVCB_Flags_OK
	mov	[ebp.Client_AX], 3
	jmp	SHORT I2F_SVCB_Error

I2F_SVCB_Flags_OK:
	mov	dx, [ebp.Client_ES]
	shl	edx, 16
	mov	dx, [ebp.Client_DI]
	mov	esi, OFFSET32 Switch_VM_Call_Back
	VMMcall Call_Priority_VM_Event
	and	[ebp.Client_Flags], NOT CF_Mask
	clc
	ret

I2F_SVCB_Error:
	or	[ebp.Client_Flags], CF_Mask
	clc
	ret

EndProc I2F_Switch_VM_And_Call_Back


;******************************************************************************
;
;   Switch_VM_Call_Back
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

BeginProc Switch_VM_Call_Back

	mov	ecx, edx
	shr	ecx, 10h
	movzx	edx, dx
	VMMcall Begin_Nest_V86_Exec
	VMMcall Build_Int_Stack_Frame
	VMMcall Resume_Exec
	VMMjmp	End_Nest_Exec

EndProc Switch_VM_Call_Back



;******************************************************************************
;
;   I2F_Get_Mode_Switch_Info
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	Client_AX = 1687h
;
;   EXIT:
;	Client_AX = 0
;	Client_BX = Flags
;		Bit 0 = 1 if 32-bit programs supported
;	Client_ES:DI = Address to call for subsequent mode transitions
;	Client_CL = Processor type (3 or 4)
;	Client_DH = Major version number or DPMI (0)
;	Client_DL = Minor version number of DPMI (90)
;
;   USES:
;
;==============================================================================

BeginProc I2F_Get_Mode_Switch_Info

	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT I2F_GMSI_Exit

	mov	eax, [Mode_Switch_CSIP]

	mov	[ebp.Client_DI], ax
	shr	eax, 16
	mov	[ebp.Client_ES], ax		; ES:DI -> Entry point

	mov	eax, [PM_CB_Size]
	add	eax, 0Fh
	shr	eax, 4
	mov	[ebp.Client_SI], ax		; Memory to reserve

	mov	[ebp.Client_BX], 1b		; 32-bit programs supported
	mov	[ebp.Client_DX], 0090		; 00.90 DECIMAL!
	mov	[ebp.Client_AX], 0

	mov	[ebp.Client_CL], 3		; Assume a 80386

	VMMcall Get_Machine_Info
	TestReg ebx, GMIF_80486
	jz	SHORT I2F_GMSI_Exit
	inc	[ebp.Client_CL]

I2F_GMSI_Exit:
	clc
	ret

EndProc I2F_Get_Mode_Switch_Info




BeginDoc
;******************************************************************************
;
;   Hook_Device_V86_API, Hook_PM_Device_API
;
;   DESCRIPTION:
;	These services allow a VxD to hook another virtual device's V86 or
;	protected mode API interfaces.	You are responsible for chaining
;	to the real API handler.  Be careful to preserve the EBX and EBP
;	registers when calling the next handler in the chain.
;
;	Most VxDs will never need to hook another virtual device's API
;	procedure.  These services are provided mainly as a mechanism
;	for future devices to intercept API calls to other virtual devices.
;	For example, a new version of the Virtual Mouse Device may need to
;	intercept calls to the Virtual Display Device so it can save and
;	restore the mouse cursor.
;
;   ENTRY:
;	EAX = Device ID
;	ESI = Offset of new API handler
;
;   EXIT:
;	If carry clear then
;	    ESI = Offset of previous API handler (used to chain to next handler)
;	else
;	    ERROR:  Device does not support API interface
;
;   USES:
;	ESI, Flags
;
;   CALL-BACK:
;	EBX = Current VM handle
;	EBP -> Client register structure
;	(Same parameters as standard API entry point)
;
;==============================================================================
EndDoc

BeginProc Hook_Device_V86_API, Service

	pushad
	mov	edi, DDB_V86_API_Proc
	jmp	SHORT HDA_Common_Code

EndProc Hook_Device_V86_API

;------------------------------------------------------------------------------

BeginProc Hook_Device_PM_API, Service

	pushad
	mov	edi, DDB_PM_API_Proc

HDA_Common_Code:
	cmp	eax, Undefined_Device_ID	; Q: Can device support an API?
	je	SHORT HDA_Error 		;    N: Return with carry set
	call	Find_DDB			;    Y: Q: Does device exist
	jecxz	HDA_Error			;	   N: Return with carry
	xchg	esi, DWORD PTR [ecx+edi]	;	   Y: Set new/get old
	mov	[esp.Pushad_ESI], esi
	popad
	clc
	ret

HDA_Error:
	popad
	stc
	ret

EndProc Hook_Device_PM_API




;******************************************************************************
;
;   Find_DDB
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	ECX = 0 if device does not exist, else ECX -> DDB
;
;   USES:
;
;==============================================================================

BeginProc Find_DDB

	mov	ecx, [Device_List_Head]
FD_Loop:
	jecxz	FD_Exit
	cmp	[ecx.DDB_Req_Device_Number], ax
	je	SHORT FD_Exit
	mov	ecx, [ecx.DDB_Next]
	jmp	FD_Loop

FD_Exit:
	ret

EndProc Find_DDB




;******************************************************************************
;
;   Get_VMID_Compatibility_Call
;
;   DESCRIPTION:
;
;   ENTRY:
;	Client_AX = 0 (Only call supported in version 3.0)
;	Client_ES:DI = CS:IP to jump to when service complete
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Get_VMID_Compatibility_Call

	cmp	[ebp.Client_AX], 0
IFDEF DEBUG
	je	SHORT GVCC_No_Error
	Debug_Out "WARNING: Invalid function #EAX on VDMMG call"
GVCC_No_Error:
ENDIF
	jne	SHORT GVCC_Exit
	mov	eax, [ebx.CB_VMID]
	mov	[ebp.Client_BX], ax

GVCC_Exit:
	mov	cx, [ebp.Client_ES]
	movzx	edx, [ebp.Client_DI]
	VMMjmp	Simulate_Far_Jmp

EndProc Get_VMID_Compatibility_Call

;******************************************************************************
;
;   Free_Int2F_Inst_Table
;
;   DESCRIPTION:    Destroy list of instance table blocks created in
;		    Create_Int2F_Inst_Table
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Free_Int2F_Inst_Table, PUBLIC

	mov	esi, [inst_blk_list]
	VMMCall List_Destroy
	ret

EndProc Free_Int2F_Inst_Table


VMM_CODE_ENDS


	END
