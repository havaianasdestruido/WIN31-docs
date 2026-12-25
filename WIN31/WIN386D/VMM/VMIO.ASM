PAGE	56,132
;******************************************************************************
TITLE VMIO -- Virtual Machine I/O (C) Copyright Microsoft Corp. 1987, 1988
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Title:	Virtual Machine I/O Emulation (VMIO)
;
;   Version:	3.1
;
;   Date:	12-9-87
;
;   Author:	RAL
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   12-09-87  Rewrite	New interface to VxD trap routines
;   01-Nov-1988 RAL	Added protected mode int 30h interface
;   09-Dec-1988 RAL	Removed anoying Debug_Out
;   13-Dec-1988 RAL	Changed to binary searched array (version 3.0)
;   14-Dec-1988 RAL	Changed to hash table (version 3.1)
;   19-Dec-1988 RAL	Fixed string I/O--Uses correct segment-Works in PMode
;   19-Dec-1988 RAL	More fixes for string I/O
;   22-Mar-1989 RAL	Better debugging dump
;   26-Apr-1989 RAL	Won't patch out Int 30h if followed by NOP
;   26-Apr-1989 RAL	Fixes for addressing size for use-32 applications
;   04-Aug-1989 RAL	Optimizations to work with new GP fault handler
;   10-Sep-1989 RAL	Removed old Int 30h hack slime
;   04-Dec-1990 RAL	MASSIVE Optimizations
;
;==============================================================================

	.386p


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	.XLIST
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE OptTest.Inc
	.LIST

;******************************************************************************
;			       E Q U A T E S
;******************************************************************************

Byte_String_Input	EQU	Byte_Input+String_IO
Byte_String_Output	EQU	Byte_Output+String_IO
Word_String_Input	EQU	Word_Input+String_IO
Word_String_Output	EQU	Word_Output+String_IO
Dword_String_Input	EQU	Dword_Input+String_IO
Dword_String_Output	EQU	Dword_Output+String_IO



;******************************************************************************
;			     E X T E R N A L S
;******************************************************************************


VMM_DATA_SEG
	EXTRN	IOPMstart:byte
	EXTRN	VM_List_Head:DWORD
VMM_DATA_ENDS



;******************************************************************************
;			     L O C A L	 D A T A
;******************************************************************************

Hash_Mask EQU Max_Trapped_Ports - 1

Hash_Function MACRO Index, Port
	lea	Index, [Port][Port*2]
	and	Index, Hash_Mask
	ENDM


VMM_DATA_SEG

extrn	VMM_DDB:byte

IO_Port_Table dw Max_Trapped_Ports dup (0)
IO_Proc_Table dd Max_Trapped_Ports dup (OFFSET32 Bad_IO_Trap)

IFDEF DEBUG
Hash_Hit_Count	dd  0
Hash_Miss_Count dd  0

Total_IO_Hits	dd  0
IO_Hit_Table	dd  Max_Trapped_Ports dup (0)
ENDIF

Global_IOPM	db  (Max_Trapped_Ports / 8) dup (0)


VMM_DATA_ENDS


VMM_IDATA_SEG

Num_Trapped_Ports   dd	0

VMM_IDATA_ENDS



;******************************************************************************
;		I N I T I A L I Z A T I O N   C O D E
;******************************************************************************


VMM_ICODE_SEG


;******************************************************************************
;	  E X T E R N A L   I N T E R F A C E	S E R V I C E S
;******************************************************************************

BeginDoc
;******************************************************************************
;
;   Install_Mult_IO_Handlers (Initialization only)
;
;   DESCRIPTION:
;	This service makes repeated calls to the Install_IO_Handler service
;	with the entries in a table built using macros as follows:
;
;	Begin_Vxd_IO_Table  Table_Name
;	Vxd_IO		    <port #>,<procedure name>
;		...
;	Vxd_IO		    <port #>,<procedure name>
;	Vxd_IO		    <port #>,<procedure name>
;	End_Vxd_IO_Table    Table_Name
;
;   ENTRY:
;	EDI = Address of VxD_IO_Table
;
;   EXIT:
;	If carry set then
;	    ERROR:  One or more ports already hooked by another device
;		    or unable to hook any more ports (out of hooks)
;	    EDX = Number of port that could not be hooked
;	else
;	    Ports hooked successfully
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	EBX = Current VM handle
;	ECX = Type of I/O
;	EDX = Port number
;	EBP -> Client register structure
;	If output then
;	    EAX/AX/AL = Data output to port
;	else (input)
;	    Call-back procedure must return EAX/AX/AL for data input from port
;
;==============================================================================
EndDoc

BeginProc Install_Mult_IO_Handlers, Service

	pushad
	movzx	ecx, [edi.VxD_IO_Ports]
	jecxz	SHORT IMD_Exit			; WEIRD!  No ports!
	add	edi, SIZE VxD_IOT_Hdr
IMD_Loop:
	movzx	edx, [edi.VxD_IO_Port]		; EDX = Port number
	mov	esi, [edi.VxD_IO_Proc]		; ESI = Address of trap handler
	VMMcall Install_IO_Handler		; Q: Did it work?
	jc	SHORT IMD_Error 		;    N: Return error
	add	edi, SIZE Vxd_IO_Struc		;    Y: Move to next entry
	loopd	IMD_Loop			;	and loop through list
IMD_Exit:
	popad					; Restore caller's registers
	clc					; Success
	ret
;
;   ERROR:  Could not hook port.  Return port number in EDX
;
IMD_Error:
	Debug_Out "Install_Mult_IO_Handlers failed on port #DX"
	mov	[esp.Pushad_EDX], edx		; Caller's EDX = Bad port #
	popad
	stc
	ret

EndProc Install_Mult_IO_Handlers


BeginDoc
;******************************************************************************
;
;   Install_IO_Handler (Initialization only)
;
;   DESCRIPTION:
;	This service installs a call-back procedure for I/O port trapping and
;	enables trapping for the specified port in all VM's. Only one procedure
;	may be installed for each port.
;
;	When an I/O call-back is installed the default global trapping state
;	is "enabled".  You can disable trapping of a port for every or
;	specific VMs using the Enable/Disable_Global_Trapping and Enable/
;	Disable_Local_Trapping services.
;
;   ENTRY:
;	ESI = Address of procedure to call
;	EDX = I/O port
;
;   EXIT:
;	If carry set then
;	    ERROR:  Port already hooked by another device or
;		    unable to hook any more ports (out of hooks)
;	else
;	    Port hooked successfully
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	EBX = Current VM handle
;	ECX = Type of I/O
;	EDX = Port number
;	EBP -> Client register structure
;	If output then
;	    EAX/AX/AL = Data output to port
;	else (input)
;	    Call-back procedure must return EAX/AX/AL for data input from port
;
;==============================================================================
EndDoc


BeginProc Install_IO_Handler, Service

	pushad

IFDEF DEBUG
	push	[Hash_Hit_Count]
	push	[Hash_Miss_Count]
ENDIF

	cmp	[Num_Trapped_Ports], Max_Trapped_Ports - 1  ; * SEE HEADER *
	je	SHORT IIH_Error 		; If full then return error

	call	Find_Port_Index 		; Q: Is port already trapped?
	jnz	SHORT IIH_Not_Hooked		;    N: Good!
	test	edx, edx			;    Y: Q: Port 0?
	jnz	SHORT IIH_Error 		;	   N: Error
	cmp	IO_Proc_Table[edi*4], OFFSET32 Bad_IO_Trap ; Y: Q: Really hooked?
	jne	SHORT IIH_Error 			 ;	 Y: Error
							 ;	 N: OK to hook
IIH_Not_Hooked:
	mov	IO_Port_Table[edi*2], dx	; Save port number
	mov	IO_Proc_Table[edi*4], esi	; And procedure address

	inc	[Num_Trapped_Ports]
	VMMcall Enable_Global_Trapping

	clc					; Success!

IIH_Exit:
IFDEF DEBUG
	pop	[Hash_Miss_Count]
	pop	[Hash_Hit_Count]
ENDIF

	popad
	ret

;
;   Error:  Unable to hook port.
;
IIH_Error:
	Debug_Out "Attempt to install handler for port #DX failed"
	stc
	jmp	IIH_Exit

EndProc Install_IO_Handler

VMM_ICODE_ENDS




PAGE
;******************************************************************************
;******************************************************************************

VMM_CODE_SEG

;******************************************************************************
;
;   Create_VM_Init_IOPM
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Create_VM_Init_IOPM, PUBLIC

	Assert_VM_Handle ebx

	pushad
	mov	esi, OFFSET32 Global_IOPM
	lea	edi, [ebx.CB_Local_IOPM]
	mov	ecx, Max_Trapped_Ports / 32
	cld
	rep movsd
	popad
	ret

EndProc Create_VM_Init_IOPM


BeginDoc
;******************************************************************************
;
;   Enable_Global_Trapping, Disable_Global_Trapping
;
;   DESCRIPTION:
;	These services enable and disable I/O port trapping in every VM.
;	A call-back "hook" must have been installed during initialization
;	before either of these services is used.
;
;	The global trapping state is by default enabled.  When a VM is
;	created it will be created with the current global trapping state.
;
;   ENTRY:
;	EDX = I/O port number
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginDoc
;******************************************************************************
;
;   Enable_Local_Trapping, Disable_Local_Trapping
;
;   DESCRIPTION:
;	These services enable and disable I/O port trapping in a specific VM.
;	A call-back hook must have been installed during initialization before
;	either of these services is used.
;
;   ENTRY:
;	EBX = VM handle
;	EDX = I/O port number
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

Gen_Trapping_Procs MACRO ED, BTS_R

;
;   Note that since most VxD's don't usually call Enable/Disable GLOBAL
;   Trapping, it is OK to call the Find_Port_Index procedure in this
;   service.  The LOCAL trapping service must be very fast and so it
;   does not call Find_Port_Index.
;
BeginProc ED&_Global_Trapping, High_Freq, Service

	push	edi

	call	Find_Port_Index 		; EDI -> Port structure
	jnz	SHORT ED&_Global_Trapping_Error ; If not found then error

	BTS_R	DWORD PTR Global_IOPM, edi

	push	ebx
	mov	ebx, [VM_List_Head]
ED&_GT_Loop:
	BTS_R	DWORD PTR [ebx.CB_Local_IOPM], edi;Party in VM's IOPM
	mov	ebx, [ebx.CB_VM_List_Link]
	test	ebx, ebx
	jnz	ED&_GT_Loop
	pop	ebx

;
;   Jumped to from Enable/Disable_Local_Trapping if called for current VM
;
ED&_Change_Phys_IOPM LABEL NEAR
	BTS_R	DWORD PTR IOPMstart, edx	; Party in real IOPM

ED&_Global_Trapping_Exit:
	pop	edi
	ret


ED&_Global_Trapping_Error:
	Debug_Out "Warning:  ED&_Global_Trapping called for non-hooked port #DX"
	jmp	ED&_Global_Trapping_Exit

EndProc ED&_Global_Trapping



;******************************************************************************
;
;   ED&_Local_Trapping
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM handle
;	EDX = Port #
;
;   EXIT:
;
;   USES:
;	Flags
;
;==============================================================================


BeginProc ED&_Local_Trapping, High_Freq, Service

	Assert_VM_Handle ebx

	push	edi

	Hash_Function edi, edx

	cmp	IO_Port_Table[edi*2], dx
	jne	SHORT ED&_Search_For_It

ED&_Do_It_Now:
	BTS_R	DWORD PTR [ebx.CB_Local_IOPM],edi ; Party in VM's IOPM

	cmp	ebx, [Cur_VM_Handle]
	je	DEBFAR ED&_Change_Phys_IOPM

ED&_LT_Exit:
	pop	edi
	ret

ED&_Search_For_It:
	call	Search_Hash_For_Port
	jz	ED&_Do_It_Now
	Debug_Out "WARNING:  ED&_Local_Trapping called for non-trapped port #DX"
	jmp	ED&_LT_Exit

EndProc ED&_Local_Trapping

	ENDM


Gen_Trapping_Procs Enable, bts
Gen_Trapping_Procs Disable, btr


;******************************************************************************
;
;   Task_Switch_IOPM
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	Real IOPM may have been changed
;
;   USES:
;	EAX, ECX, EDX, ESI, EDI, Flags (Every reg except EBX and EBP)
;
;==============================================================================

BeginProc Task_Switch_IOPM, High_Freq, PUBLIC

	Assert_VM_Handle ebx
	Assert_Ints_Disabled

	sti
	mov	ecx, Max_Trapped_Ports - 32
	mov	edi, CB_Local_IOPM + ((Max_Trapped_Ports - 32) / 8)

TSI_Dword_Loop:
	mov	eax, [Cur_VM_Handle]
	mov	eax, DWORD PTR [eax+edi]
	xor	eax, DWORD PTR [ebx+edi]
	jnz	SHORT TSI_Bits_Must_Change

	sub	edi, 4
	sub	ecx, 32
	jge	SHORT TSI_Dword_Loop
	cli
	ret

;
;   Bits are different in new VM.  Toggle the appropriate bits in the IOPM.
;
TSI_Bits_Must_Change:
	bsf	esi, eax			; ESI = # of bit that changed
TSI_Toggle_Bit:
	btr	eax, esi			; Reset it so won't hit again
	add	esi, ecx			; ESI = Offset of port struc
	movzx	edx, IO_Port_Table[esi*2]
	btc	DWORD PTR IOPMstart, edx	; Invert appropriate bit

	bsf	esi, eax			; ESI = # of bit that changed
	jnz	TSI_Toggle_Bit

	sub	edi, 4
	sub	ecx, 32
	jge	SHORT TSI_Dword_Loop
	cli
	ret

EndProc Task_Switch_IOPM


;******************************************************************************
;
;   Get_IO_Size
;
;   DESCRIPTION:
;	This procedure is used to determine if I/O is Word or Dword wide.
;	It examines the current VM's status and the instruction operand size
;	override flag to determine the type of I/O being performed.  If the
;	I/O is word wide then it will return with ECX = Word_Input and the
;	zero flag set (jz Is_Word_IO).	Otherwise, it will return with
;	ECX = Dword_Input and the zero flag clear (jnz Is_Dword_IO).
;
;   ENTRY:
;	EBX = Current VM Handle
;	EDI = Prefix flags
;	EBP -> Client register structure
;
;   EXIT:
;	ECX = Word_Input or Dword_Input
;
;   USES:
;	ECX, Flags
;
;==============================================================================

BeginProc Get_IO_Size

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp

	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT GIS_Test_Use32

GIS_Use16:
	TestReg edi, Op_Size_Prefix
	jnz	SHORT GIS_Is_Dword

GIS_Is_Word:
	mov	ecx, Word_Input
	ret

GIS_Test_Use32:
	lar	ecx, DWORD PTR [ebp.Client_CS]
	TestReg ecx, <(D_DEF32 SHL 16)>
	jz	SHORT GIS_Use16

	TestReg edi, Op_Size_Prefix
	jnz	GIS_Is_Word

GIS_Is_Dword:
	mov	ecx, Dword_Input
	ret

EndProc Get_IO_Size


;******************************************************************************
;
;   Find_Port_Index
;   Search_Hash_For_Port
;
;   DESCRIPTION:
;	Find_Port_Index will convert a I/O port number into a table index.
;	However, for performance reasons, most procedures will attempt to
;	convert the port to an index in line and will only call Search_Hash
;	For_Port if the port is not in the expected bucket.
;
;
;   ENTRY:
;	EDX = Port #
;	If Search_Hash_For_Port then EDI -> Index of port as generated by
;	    the hash function
;
;   EXIT:
;	If Zero flag set (jz WORKED) then
;	    EDI -> Index of port in IO_Trap_Table array
;	else
;	    Port not in list
;
;   USES:
;	EDI, Flags
;
;==============================================================================

BeginProc Find_Port_Index, High_Freq

	Hash_Function edi, edx

	cmp	IO_Port_Table[edi*2], dx
	jne	SHORT Search_Hash_For_Port
IFDEF DEBUG
	pushfd					; Need to preserve flags!
	inc	[Hash_Hit_Count]		; One more hit
	popfd
ENDIF
	ret

EndProc Find_Port_Index

;------------------------------------------------------------------------------


BeginProc Search_Hash_For_Port, High_Freq

IFDEF DEBUG
	inc	[Hash_Miss_Count]
ENDIF
	cmp	IO_Proc_Table[edi*4], OFFSET32 Bad_IO_Trap  ; Q: Empty bucket?
	je	SHORT FPI_Not_Found		;    Y: Not found
	dec	edi				;    N: Look at previous bucket
	and	edi, Hash_Mask			;	MOD table size
	cmp	IO_Port_Table[edi*2], dx	;	Q: THIS bucket?
	jne	Search_Hash_For_Port		;	   Y: Good!
	ret

FPI_Not_Found:
	cmp	edi, -1 			; This is always NOT equal!
	ret

EndProc Search_Hash_For_Port


;******************************************************************************
;
;   Emulate_INB
;
;   DESCRIPTION:
;	Emulates the byte input instruction.
;
;   ENTRY:
;	EAX = Client_EAX
;	EBX = Current VM Handle
;	 CH = 2nd byte of current instruction
;	EDX = Client_EDX
;	EDI = Operand prefix flags (low byte garbage)
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	Every register, Client_EIP, Client_EAX, Flags
;
;------------------------------------------------------------------------------



BeginProc Emulate_INB, High_Freq, PUBLIC

	inc	[ebp.Client_EIP]		; Skip IP past instruction
	movzx	edx, dx 			; Zero high word of EDX

EM_Byte_In:
	Hash_Function edi, edx

	cmp	IO_Port_Table[edi*2], dx
	jne	SHORT EM_INB_Hash_Miss
IFDEF DEBUG
	inc	[Hash_Hit_Count]		; One more hit
ENDIF

EM_Byte_In_Call_Proc:
.ERRNZ Byte_Input
	xor	ecx, ecx			; Byte Input instruction

	call	IO_Proc_Table[edi*4]
	Assert_Client_Ptr ebp
	mov	[ebp.Client_AL], al		; Set the client's AL
	ret					; Return to virtual mode

EM_INB_Hash_Miss:
	push	OFFSET32 EM_Byte_In_Call_Proc
	jmp	Search_Hash_For_Port

EndProc Emulate_INB

;------------------------------------------------------------------------------

BeginProc Emulate_INBimm, High_Freq, PUBLIC

	add	[ebp.Client_EIP], 2		; Skip IP past instruction

	movzx	edx, ch 			; Get port number into EDX
	jmp	EM_Byte_In

EndProc Emulate_INBimm


;******************************************************************************
;
;   Emulate_OUTB, Emulate_OUTBimm
;
;   DESCRIPTION:
;	Emulates the byte output and immediate byte output instructions.
;
;   ENTRY:
;	EAX = Client_EAX
;	EBX = Current VM Handle
;	 CH = 2nd byte of current instruction
;	EDX = Client_EDX
;	EDI = Operand prefix flags (low byte garbage)
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	Every register, Client_EIP, Flags
;
;------------------------------------------------------------------------------

BeginProc Emulate_OUTB, High_Freq, PUBLIC

	inc	[ebp.Client_EIP]		; Skip IP past instruction
	movzx	edx, dx 			; Zero high word of EDX

EM_Byte_Out:
	Hash_Function edi, edx			; EDI -> Bucket to test
	cmp	IO_Port_Table[edi*2], dx	; Q: Is this the right bucket?
	jne	SHORT EM_OUTB_Hash_Miss 	;    N: Have to serch for it
IFDEF DEBUG
	inc	[Hash_Hit_Count]		; One more hit
ENDIF

EM_Byte_Out_Call_Proc:
.ERRNZ Byte_Input
	mov	ecx, Byte_Output		; Byte Output instruction
	CallRet IO_Proc_Table[edi*4]

EM_OUTB_Hash_Miss:
	push	OFFSET32 EM_Byte_Out_Call_Proc	; "Return" here
	jmp	Search_Hash_For_Port		; "Call" this

EndProc Emulate_OUTB

;------------------------------------------------------------------------------

BeginProc Emulate_OUTBimm, High_Freq, PUBLIC

	add	[ebp.Client_EIP], 2		; Skip IP past instruction
	movzx	edx, ch 			; Get port number
	jmp	EM_Byte_Out

EndProc Emulate_OUTBimm


;******************************************************************************
;
;   Emulate_INW, Emulate_INWimm
;
;   DESCRIPTION:
;	Emulates the word and dword input instructions.
;
;   ENTRY:
;	EAX = Client_EAX
;	EBX = Current VM Handle
;	 CH = 2nd byte of current instruction
;	EDX = Client_EDX
;	EDI = Operand prefix flags (low byte garbage)
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	Every register, Client_EIP, Client_EAX, Flags
;	Client's AX or EAX changed (to simulate input)
;
;------------------------------------------------------------------------------

BeginProc Emulate_INW, High_Freq

	inc	[ebp.Client_EIP]		; Skip IP past instruction

	movzx	edx, dx 			; Zero high word of EDX
	call	Get_IO_Size			; Q: ECX = I/O type

EM_Word_Input LABEL NEAR
	Hash_Function edi, edx			; EDI -> Bucket to test
	cmp	IO_Port_Table[edi*2], dx	; Q: Is this the right bucket?
	jne	SHORT EM_INW_Hash_Miss		;    N: Have to serch for it
IFDEF DEBUG
	inc	[Hash_Hit_Count]		; One more hit
ENDIF

EM_Word_In_Call_Proc:
	push	ecx
	call	IO_Proc_Table[edi*4]
	Assert_Client_Ptr ebp
	pop	ecx
	cmp	ecx, Word_Input
	jne	SHORT EINW_Dword
	mov	[ebp.Client_AX], ax
	ret

EINW_Dword:
	mov	[ebp.Client_EAX], eax
	ret

EM_INW_Hash_Miss:
	push	OFFSET32 EM_Word_In_Call_Proc	; "Return" here
	jmp	Search_Hash_For_Port		; "Call" this

EndProc Emulate_INW

;------------------------------------------------------------------------------

BeginProc Emulate_INWimm, High_Freq

	add	[ebp.Client_EIP], 2		; Skip IP past instructions
	movzx	edx, ch 			; Get port number
	push	OFFSET32 EM_Word_Input		; "Return" here
	jmp	Get_IO_Size			; "Call this procedure

EndProc Emulate_INWimm


;******************************************************************************
;
;   Emulate_OUTW, Emulate_OUTWimm
;
;   DESCRIPTION:
;	Emulates the word and dword output instruction.
;
;   ENTRY:
;	EAX = Client_EAX
;	EBX = Current VM Handle
;	 CH = 2nd byte of current instruction
;	EDX = Client_EDX
;	EDI = Operand prefix flags (low byte garbage)
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	Every register, Client_EIP, Flags
;
;------------------------------------------------------------------------------

BeginProc Emulate_OUTW, High_Freq, PUBLIC

	inc	[ebp.Client_EIP]		; Skip IP past instruction
	movzx	edx, dx 			; Zero high word of EDX

	call	Get_IO_Size			; ECX = I/O size (input)

EM_Out_Word LABEL NEAR
	Hash_Function edi, edx			; EDI -> Bucket to test
	cmp	IO_Port_Table[edi*2], dx	; Q: Is this the right bucket?
	jne	SHORT EM_OUTW_Hash_Miss 	;    N: Have to serch for it
IFDEF DEBUG
	inc	[Hash_Hit_Count]		; One more hit
ENDIF

EM_Word_Out_Call_Proc:
	or	ecx, Output			; Convert to output
	CallRet IO_Proc_Table[edi*4]

EM_OUTW_Hash_Miss:
	push	OFFSET32 EM_Word_Out_Call_Proc	; "Return" here
	jmp	Search_Hash_For_Port		; "Call" this

EndProc Emulate_OUTW

;------------------------------------------------------------------------------

BeginProc Emulate_OUTWimm, High_Freq, PUBLIC

	add	[ebp.Client_EIP], 2		; Skip IP past instructions
	movzx	edx, ch 			; Get port number
	push	OFFSET32 EM_Out_Word		; "Return" here
	jmp	Get_IO_Size			; "Call" this procedure

EndProc Emulate_OUTWimm



;******************************************************************************
;		 S T R I N G   I / O   E M U L A T I O N
;------------------------------------------------------------------------------

;******************************************************************************
;			Emulate byte string input
;------------------------------------------------------------------------------

BeginProc Emulate_INSB, High_Freq, PUBLIC

	mov	ecx, Byte_Input+String_IO
	jmp	SHORT Emulate_String_IO

EndProc Emulate_INSB

;******************************************************************************
;		    Emulate word and dword string input
;------------------------------------------------------------------------------

BeginProc Emulate_INSW, High_Freq, PUBLIC

	call	Get_IO_Size			; ECX = I/O size
	or	ecx, String_IO			; Convert to string input
	jmp	SHORT Emulate_String_IO

EndProc Emulate_INSW

;******************************************************************************
;			Emulate byte string output
;------------------------------------------------------------------------------


BeginProc Emulate_OUTSB, High_Freq, PUBLIC

	mov	ecx, Byte_Output+String_IO
	jmp	SHORT Emulate_String_IO

EndProc Emulate_OUTSB


;******************************************************************************
;		    Emulate word and dword string output
;------------------------------------------------------------------------------

BeginProc Emulate_OUTSW, High_Freq, PUBLIC

	call	Get_IO_Size			; ECX = I/O size
	or	ecx, Output+String_IO		; Convert to string output
	jmp	SHORT Emulate_String_IO

EndProc Emulate_OUTSW


;******************************************************************************
;
;   Emulate_String_IO
;
;   DESCRIPTION:
;	This procedure is the common entry point for all string I/O GP faults.
;
;   ENTRY:
;	EAX = Client_EAX
;	EBX = Current VM Handle
;	ECX = Size of instruction (set in one of above emulation stubs)
;	EDX = Client_EDX
;	EDI = Operand prefix flags (low byte garbage)
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	Every register and flags
;
;==============================================================================

BeginProc Emulate_String_IO, High_Freq

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp

	inc	[ebp.Client_EIP]		; Skip IP past instruction
	movzx	edx, dx 			; Zero high word of EDX

.ERRNZ Rep_IO_Bit-6
.ERRNZ Addr_32_IO_Bit-7
.ERRNZ Reverse_IO_Bit-8

	xor	esi, esi
	bt	edi, Addr_Size_Prefix_Bit
	rcl	esi, 1
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT ESI_Get_Rep_Flag
	push	eax
	lar	eax, DWORD PTR [ebp.Client_CS]
	TestReg eax, <(D_DEF32 SHL 16)>
	pop	eax
	jz	SHORT ESI_Get_Rep_Flag
	xor	esi, 1				; Invert if use-32 flags set
ESI_Get_Rep_Flag:
	bt	edi, REPNE_Prefix_Bit		; Carry set if REPNE
	jc	SHORT ESI_Is_Set_Rep_Flag	; If set then put in ESI
	bt	edi, Rep_Prefix_Bit		; Carry set = Rep prefix
ESI_Is_Set_Rep_Flag:
	rcl	esi, 1				; Shift rep flag into ESI
	shl	esi, Rep_IO_Bit 		; And move it to right place
	TestMem [ebp.Client_EFlags], DF_Mask	; Q: Is direction flag set?
	jz	SHORT ESI_Get_Segment		;    N: Don't set flag
	add	esi, Reverse_IO 		;    Y: Set Reverse_IO bit
ESI_Get_Segment:
	.ERRNZ IO_Seg_Shift - 10h
	ror	esi, 10h			; Rotate status to high bits
	TestReg ecx, Output			     ; Q: Output?
	jnz	SHORT ESI_Outs			;    Y: Figure out what seg
	mov	si, [ebp.Client_ES]		;    N: Use ES segment
	jmp	SHORT ESI_Call_VxD
ESI_Outs:
	mov	si, [ebp.Client_DS]		; Default to DS segment
	shr	edi, First_Prefix_Bit		; Toss gargage byte of flags
	and	edi, SEG_Prefixes		; Zero all but segment flags
	bsf	edi, edi			; EDI = Bit # of segment
	jz	SHORT ESI_Call_VxD		; If no overrides then use DS
	inc	edi
	shl	edi, 2				; Multiply by 4
	neg	edi
	add	edi, Client_GS+2		; EDI = Off to seg in cli frame
	mov	si, WORD PTR [ebp+edi]		; Get segment into SI

ESI_Call_VxD:
	ror	esi, 10h			; Rotate bits to right place
	add	ecx, esi			; Add to status

	Hash_Function edi, edx
	cmp	IO_Port_Table[edi*2], dx
	jne	SHORT ESI_Hash_Miss
IFDEF DEBUG
	inc	[Hash_Hit_Count]		; One more hit
ENDIF

ESI_Call_Through_Hash:
	CallRet IO_Proc_Table[edi*4]

ESI_Hash_Miss:
	push	OFFSET32 ESI_Call_Through_Hash	; "Return" here
	jmp	Search_Hash_For_Port		; "Call" this procedure

EndProc Emulate_String_IO


BeginDoc
;******************************************************************************
;
;   Simulate_IO
;
;   DESCRIPTION:
;	This service is used to break apart complex I/O instructions into
;	simpler types of I/O.  An I/O handler should jump to this service
;	using "VMMjmp Simulate_IO" whenever the handler is called with
;	a type of I/O that it does not directly support.  A typical I/O
;	trap handler would start with code similar to the following:
;
;	    Sample_IO_Handler:
;		cmp	ecx, Byte_Output
;		je	SHORT SIH_Simulate_Output
;		jb	SHORT SIH_Simulate_Input
;		VMMjmp	Simulate_IO
;
;	Since byte input is 0 and byte output is 4, a single compare can
;	be used to determine if the I/O is byte input or output or not
;	supported.  When Simulate_IO is invoked it will break the I/O
;	into simpler I/O types and recursively call Sample_IO_Handler.
;
;	For example, assume Sample_IO_Handler is the I/O trap handler for
;	port 534h.  If it was called with ECX = Word_Output then it would
;	immediately jump to the Simulate_IO service.  Simulate_IO would then
;	break the I/O instruction into byte output to ports 534h and 535h.
;	When the Sample_IO_Handler was called again it would be able to
;	virtualize the byte output to port 534h.  The output to port 535h
;	would be handled by another port trap routine, or, if there was
;	not one installed, the output would be reflected directly to hardware
;	port 535h.
;
;	Two macros, "Emulate_Non_Byte_IO" and "Dispatch_Byte_IO", are
;	provided as convienient ways to invoke this service.
;
;	Emulate_Non_Byte_IO is usually first line of an I/O trap handler
;	It simply compares ECX to Byte_Output and if it is greater, it jumps
;	to the Simulate_IO service.  For example:
;
;	    Sample_IO_Handler:
;		Emulate_Non_Byte_IO
;		(Here ECX will be 0 for byte input or 4 for byte output)
;
;	The Dispatch_Byte_IO is ususally more convienient since it will
;	also jump to the appropriate code for byte input or output.  The
;	macro takes two parameters.  The first parameter specifies the
;	label to jump to for byte input and the second specifies the
;	lavel to jump to for byte output.  Either parameter (but not both)
;	can have the special value "Fall_Through" which specifies that the
;	code to handle that I/O type immediately follows the macro.  For
;	example:
;
;	    Sample_IO_Handler:
;		Dispatch_Byte_IO Fall_Through, <SHORT SIH_Output>
;		(...Code here for handling byte input...)
;		ret
;
;	    SIH_Output:
;		(...Code here for handling byte output...)
;		ret
;
;	If, for efficiency reasons, you want to provide code to virtualize
;	I/O other than byte input and output, test for the types that you can
;	handle and then jump this service to emulate other types of I/O.
;
;	Note that the entry parameters to this service are identical to the
;	parameters passed to your I/O trap routine.  You should jump to this
;	service using the "VMMjmp" macro with all of the registers in the
;	same state as when your I/O trap routine was called (although you
;	may modify ESI and EDI since they are not parameters).
;
;   ENTRY:
;	EAX = Data for output instructions
;	EBX = Current VM handle
;	ECX = Type of I/O (same as passed to I/O trap routine)
;	EDX = I/O port
;	EBP -> Client Register Structure
;
;   EXIT:
;	All registers modified.  If input, then AX or EAX will contain
;	virtualized input value.
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================
EndDoc

VMM_DATA_SEG

Simulate_IO_Jump_Table LABEL DWORD
	dd	OFFSET32 Bad_IO_Trap
	dd	OFFSET32 Bad_IO_Trap
	dd	OFFSET32 Simulate_Word_Input
	dd	OFFSET32 Simulate_Word_Output
	dd	OFFSET32 Simulate_Dword_Input
	dd	OFFSET32 Simulate_Dword_Output

VMM_DATA_ENDS




BeginProc Simulate_IO, High_Freq, Service

IFDEF DEBUG
	TestReg ecx, 11h
	jnz	SHORT Bad_IO_Type
ENDIF
	cmp	ecx, Dword_Output
	ja	SHORT Simulate_String_IO
	jmp	Simulate_IO_Jump_Table[ecx]

EndProc Simulate_IO


;******************************************************************************

BeginProc Bad_IO_Type

	Debug_Out "Invalid simulated IO jump value = ECX"

	VMMCall Get_Cur_VM_Handle

	mov	eax,GSDVME_DevNuke
	lea	edx,[VMM_DDB.DDB_Name]
	xor	ecx,ecx
	inc	ecx
	VMMCall GetSetDetailedVMError	; Set Error

	VMMcall Crash_Cur_VM

EndProc Bad_IO_Type


;******************************************************************************


BeginProc Simulate_String_IO

	Assert_Client_Ptr ebp

	call	Find_Port_Index
	push	edi
	push	ecx
.ERRNZ Byte_Output-4
	shr	ecx, 3
	and	ecx, 11b				; EDI = 0, 1, or 2
	mov	ebx, 1
	shl	ebx, cl 				; EBX = 1, 2, or 4
	mov	ecx, DWORD PTR [esp]
	TestReg ecx, Reverse_IO
	jz	SHORT SIO_Save_Adjust
	neg	ebx
SIO_Save_Adjust:
	push	ebx

	mov	edi, [ebp.Client_ESI]			; Assume output
	TestReg ecx, Output				; Q: Is it output?
	jnz	SHORT SIO_Get_Segment			;    Y: Use ESI
	mov	edi, [ebp.Client_EDI]			;    N: Use EDI

SIO_Get_Segment:
	mov	eax, ecx
	shr	eax, IO_Seg_Shift
	mov	ebx, [Cur_VM_Handle]
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT SIO_PM_Seg
	shl	eax, 4
	jmp	SHORT SIO_Have_Lin_Addr
SIO_PM_Seg:
	push	ecx
	push	edx
	VMMcall _SelectorMapFlat, <ebx, eax, 0>
	pop	edx
	pop	ecx
SIO_Have_Lin_Addr:
	mov	esi, eax
	push	esi
	TestReg ecx, Addr_32_IO
	jnz	SHORT SIO_Test_Rep
	movzx	edi, di

SIO_Test_Rep:
	TestReg ecx, Rep_IO
	jnz	SHORT SIO_Is_Rep_IO
	mov	ecx, 1
	jmp	SHORT SIO_LoopStart
SIO_Is_Rep_IO:
	TestReg ecx, Addr_32_IO
	jz	SHORT SIO_Use_CX
	xor	ecx, ecx
	xchg	ecx, [ebp.Client_ECX]
	jmp	SHORT SIO_LoopStart
SIO_Use_CX:
	xor	ecx, ecx
	xchg	cx, [ebp.Client_CX]

SIO_LoopStart:
	mov	ebx, [esp+8]
SIO_Loop:
	TestReg ebx, Output
	jz	SHORT SIO_Call_IO_Proc_Now
	TestReg ebx, Dword_IO
	jnz	SHORT SIO_Dword_Output
	TestReg ebx, Word_IO
	jnz	SHORT SIO_Word_Output
	Begin_Touch_1st_Meg
	mov	al, BYTE PTR [esi+edi]
	End_Touch_1st_Meg
	jmp	SHORT SIO_Call_IO_Proc_Now

SIO_Dword_Output:
	Begin_Touch_1st_Meg
	mov	eax, DWORD PTR [esi+edi]
	End_Touch_1st_Meg
	jmp	SHORT SIO_Call_IO_Proc_Now

SIO_Word_Output:
	Begin_Touch_1st_Meg
	mov	ax, WORD PTR [esi+edi]
	End_Touch_1st_Meg

SIO_Call_IO_Proc_Now:
	push	ecx
	push	edi
	mov	ecx, DWORD PTR [esp+10h]
	and	ecx, 1Fh
	movzx	edx, [ebp.Client_DX]		; Restore EVERY time
	mov	ebx, [Cur_VM_Handle]
	mov	edi, DWORD PTR [esp+14h]
	call	IO_Proc_Table[edi*4]
	Assert_Client_Ptr ebp
	pop	edi
	pop	ecx
	mov	esi, DWORD PTR [esp]

	mov	ebx, DWORD PTR [esp+8]
	TestReg ebx, Output
	jnz	SHORT SIO_Inc_Pointer
	TestReg ebx, Word_IO
	jnz	SHORT SIO_Word_Input
	TestReg ebx, Dword_IO
	jnz	SHORT SIO_Dword_Input

	Begin_Touch_1st_Meg
	mov	BYTE PTR [esi+edi], al
	End_Touch_1st_Meg
	jmp	SHORT SIO_Inc_Pointer

SIO_Dword_Input:
	Begin_Touch_1st_Meg
	mov	DWORD PTR [esi+edi], eax
	End_Touch_1st_Meg
	jmp	SHORT SIO_Inc_Pointer

SIO_Word_Input:
	Begin_Touch_1st_Meg
	mov	WORD PTR [esi+edi], ax
	End_Touch_1st_Meg

SIO_Inc_Pointer:
	add	edi, DWORD PTR [esp+4]
	TestReg ebx, Addr_32_IO
	jnz	SHORT SIO_Loop_Til_Done
	movzx	edi, di
SIO_Loop_Til_Done:
IFDEF DEBUG
	dec	ecx
	jnz	SIO_Loop
ELSE
	loopd	SIO_Loop
ENDIF
	add	esp, 8
	pop	ecx

	mov	eax, Client_ESI 		; Assume it was output
	TestReg ecx, Output			; Q: Is this assumption correct?
	jnz	SHORT SIO_Test_Addr_Size
	mov	eax, Client_EDI

SIO_Test_Addr_Size:
	TestReg ecx, Addr_32_IO
	jnz	SHORT SIO_Set_32
	mov	WORD PTR [ebp+eax], di
	pop	edi
	ret

SIO_Set_32:
	mov	DWORD PTR [ebp+eax], edi
	pop	edi
	ret

EndProc Simulate_String_IO



;******************************************************************************

BeginProc Simulate_Word_Input, High_Freq

	.ERRNZ Byte_Input
	xor	ecx, ecx
	call	Break_Up_IO
	mov	ah, al
	mov	al, bl
	ret

EndProc Simulate_Word_Input

;******************************************************************************

BeginProc Simulate_Word_Output, High_Freq

	add	ecx, Byte_Output-Word_Output
	mov	bl, ah
	CallRet <DEBFAR Break_Up_IO>

EndProc Simulate_Word_Output


;******************************************************************************

BeginProc Simulate_Dword_Input, High_Freq

	add	ecx, Word_Input-Dword_Input
	call	Break_Up_IO
	shl	eax, 16
	mov	ax, bx
	ret

EndProc Simulate_Dword_Input


;******************************************************************************

BeginProc Simulate_Dword_Output, High_Freq

	add	ecx, Byte_Output-Word_Output
	mov	ebx, eax
	shr	ebx, 16
	CallRet <DEBFAR Break_Up_IO>

EndProc Simulate_Dword_Output


;******************************************************************************
;
;   Break_Up_IO
;
;   DESCRIPTION:
;
;   ENTRY:
;	If output then
;	    AX/AL = 1st word/byte to output (low port)
;	    BX/BL = 2nd word/byte to output (high port)
;	ECX = I/O type
;	EDX = Port number
;	EBP -> Client register structure for current VM
;
;   EXIT:
;	All registers besides EBP may be destroyed
;	If input then
;	    BX/BL = 1st word/byte input     (REVERSE OF INPUT PARAMS!)
;	    AX/AL = 2nd word/byte input     (REVERSE OF INPUT PARAMS!)
;
;   USES:
;	EAX, EBX, ESI, EDI
;
;==============================================================================

BeginProc Break_Up_IO, High_Freq

	Assert_Client_Ptr ebp

	push	ebx
	push	ecx
	push	edx

	Hash_Function edi, edx			; EDI -> Bucket to test
	cmp	IO_Port_Table[edi*2], dx	; Q: Is this the right bucket?
	jne	SHORT BUI_Hash_Miss_1		;    N: Have to serch for it
IFDEF DEBUG
	inc	[Hash_Hit_Count]		; One more hit
ENDIF

BUI_Call_1st_Proc:
	mov	ebx, [Cur_VM_Handle]
	call	IO_Proc_Table[edi*4]
	Assert_Client_Ptr ebp

	pop	edx
	pop	ecx
	xchg	eax, DWORD PTR [esp]

	inc	edx
	bt	ecx, Word_IO_Bit
	adc	edx, 0

	Hash_Function edi, edx			; EDI -> Bucket to test
	cmp	IO_Port_Table[edi*2], dx	; Q: Is this the right bucket?
	jne	SHORT BUI_Hash_Miss_2		;    N: Have to serch for it
IFDEF DEBUG
	inc	[Hash_Hit_Count]		; One more hit
ENDIF

BUI_Call_2nd_Proc:
	mov	ebx, [Cur_VM_Handle]
	call	IO_Proc_Table[edi*4]
	Assert_Client_Ptr ebp
	pop	ebx
	ret

;
;   Jumped to if hash miss on first I/O port
;
BUI_Hash_Miss_1:
	push	OFFSET32 BUI_Call_1st_Proc	; "Return" here
	jmp	Search_Hash_For_Port		; "Call" this

;
;   Jumped to if hash miss on second I/O port
;
BUI_Hash_Miss_2:
	push	OFFSET32 BUI_Call_2nd_Proc	; "Return" here
	jmp	Search_Hash_For_Port		; "Call" this

EndProc Break_Up_IO



;******************************************************************************



BeginProc Bad_IO_Trap

	Queue_Out "WARNING: I/O to non-hooked port -- Type (ECX = #EAX), to port #BX", ecx, edx
	Dispatch_Byte_IO Fall_Through, <SHORT BIT_Output>
	in	al, dx
	ret
BIT_Output:
	out	dx, al
	ret

EndProc Bad_IO_Trap


;******************************************************************************
;		      D E B U G G I N G   C O D E
;******************************************************************************

IFDEF DEBUG

;******************************************************************************
;
;   IO_Debug_Info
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

BeginProc IO_Debug_Info, PUBLIC

	pushad

	mov	eax, OFFSET32 IOPMstart
	Trace_Out "I/O Permission Map addr   = #EAX (64K bits long)"
	mov	ecx, Max_Trapped_Ports
	Trace_Out "Max # port traps allowed  = #ECX"
	mov	esi, OFFSET32 IO_Port_Table
	mov	edi, OFFSET32 IO_Proc_Table
	Trace_Out "Offset of IO_Port_Table   = #ESI"
	Trace_Out "Offset of IO_Proc_Table   = #EDI"
	mov	eax, [Hash_Miss_Count]
	mov	ebx, [Hash_Hit_Count]
	Trace_Out "        Hash table hits   = #EBX"
	Trace_Out "        Hash table misses = #EAX"
	mov	eax, [Total_IO_Hits]
	Trace_Out "        Total I/O traps   = #EAX"
	VMMcall In_Debug_Chr
	jz	IO_DI_Exit
	Trace_Out " "

	xor	ebp, ebp
	xor	ecx, ecx
IO_DI_Next_Screen:
	Trace_Out "Port I/O Traps   %  State Hash Bucket Off Proc"
IO_DI_Loop:
	movzx	ebx, IO_Port_Table[ecx*2]
	mov	esi, IO_Proc_Table[ecx*4]
	cmp	esi, OFFSET32 Bad_IO_Trap
	je	IO_DI_Next_Port
	mov	eax, IO_Hit_Table[ecx*4]
	mov	edi, eax
	cmp	[Total_IO_Hits], 0
	jg	SHORT IO_DI_Non_Zero
	xor	eax, eax
	jmp	SHORT IO_DI_Print_Info
IO_DI_Non_Zero:
	lea	eax, [eax][eax*4]
	shl	eax, 1
	lea	eax, [eax][eax*4]
	shl	eax, 1
	xor	edx, edx
	idiv	[Total_IO_Hits]
	VMMcall Debug_Convert_Hex_Decimal
IO_DI_Print_Info:
	Trace_Out "#BX  #EDI  #AL%  ", NO_EOL
	mov	edi, ecx
	mov	eax, ecx
	shr	eax, 5
	and	edi, 11111b
	bt	DWORD PTR Global_IOPM[eax*4], edi
	pushfd
	jnc	SHORT IO_DI_Trap_Off
	Trace_Out " ON", NO_EOL
	jmp	SHORT IO_DI_Print_Proc
IO_DI_Trap_Off:
	Trace_Out "off", NO_EOL

IO_DI_Print_Proc:


;
;   Find distance from proper bucket
;
	push	edi
	xor	edx, edx
	Hash_Function edi, ebx
	push	edi
IO_DI_Find_Bucket:
	and	edi, Hash_Mask
	cmp	bx, IO_Port_Table[edi*2]
	je	SHORT IO_DI_Print_Miss_Len
	inc	edx
	dec	edi
	jmp	IO_DI_Find_Bucket

IO_DI_Print_Miss_Len:
	pop	edi
	Trace_Out "  #DI  #CX  #DL  ?ESI"
	pop	edi


	mov	ebx, [Cur_VM_Handle]
IO_DI_VM_Loop:
	bt	DWORD PTR [ebx][eax*4].CB_Local_IOPM, edi
	jnc	SHORT IO_DI_VM_Off
	popfd
	pushfd
	jc	SHORT IO_DI_Next_VM
	Trace_Out "   Trapping enabled for VM #EBX"
	jmp	SHORT IO_DI_Printed_Line

IO_DI_VM_Off:
	popfd
	pushfd
	jnc	SHORT IO_DI_Next_VM
	Trace_Out "   Trapping disabled for VM #EBX"

IO_DI_Printed_Line:
	inc	ebp
	test	ebp, 1111b
	jnz	SHORT IO_DI_Next_VM
	push	eax
	VMMcall In_Debug_Chr
	pop	eax
	jnz	SHORT IO_DI_Next_VM
	popfd
	jmp	IO_DI_Exit

IO_DI_Next_VM:
	VMMcall Get_Next_VM_Handle
	cmp	ebx, [Cur_VM_Handle]
	jne	IO_DI_VM_Loop

	popfd

	inc	ebp
	test	ebp, 1111b
	jnz	SHORT IO_DI_Next_Port
	VMMcall In_Debug_Chr
	jz	IO_DI_Exit

IO_DI_Next_Port:
	inc	ecx
	cmp	ecx, Max_Trapped_Ports
	jb	IO_DI_Loop

;
;   Dump the IO permission map in binary.
;
	Trace_Out " "
	Trace_Out "Press any key to see I/O permission map or [ESC] to exit...", No_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "
	jz	IO_DI_Exit


	Trace_Out " "
	Trace_Out " "
	Trace_Out "COMPLETE DUMP OF CURRENT I/O PERMISSION MAP"
	Trace_Out "All bits are dumped lowest to highest (0 - 64)"

	xor	ecx, ecx
IO_DI_Screen_Loop:
	Trace_Out " "
	Trace_Out " "
	Trace_Out "      00000000 00000000 11111111 11111111 222222222 2222222 33333333 33333333"
	Trace_Out "      01234567 89ABCDEF 01234567 89ABCDEF 012345678 9ABCDEF 01234567 89ABCDEF"
	Trace_Out " "
IO_DI_Line_Loop:
	mov	eax, ecx
	shl	eax, 3
	Trace_Out "#AX: ", No_EOL
IO_DI_Byte_Loop:
	mov	al, BYTE PTR IOPMstart[ecx]
	mov	edx, 8
IO_DI_Bit_Loop:
	shr	eax, 1
	jc	SHORT IO_DI_Trapped
	Trace_Out ".", No_EOL
	jmp	SHORT IO_DI_Next_Bit
IO_DI_Trapped:
	Trace_Out "*", No_EOL
IO_DI_Next_Bit:
	dec	edx
	jnz	IO_DI_Bit_Loop
	Trace_Out " ", No_EOL
	inc	ecx
	test	ecx, 111b
	jnz	IO_DI_Byte_Loop
	Trace_Out " "
	test	ecx, 1111111b
	jnz	IO_DI_Line_Loop

	VMMcall In_Debug_Chr
	jz	SHORT IO_DI_Exit

	cmp	ecx, 10000h / 8
	jb	IO_DI_Screen_Loop


IO_DI_Exit:
	popad
	ret

EndProc IO_Debug_Info



;******************************************************************************
;
;   IO_Debug_Reset_Counts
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

BeginProc IO_Debug_Reset_Counts, PUBLIC

	pushad

	Trace_Out "Are you sure you want to reset the I/O profile counts? ", NO_EOL
	EXTRN	Debug_Confirm:NEAR
	call	Debug_Confirm
	jc	SHORT IO_DRC_Exit

	mov	[Hash_Hit_Count], 0
	mov	[Hash_Miss_Count], 0
	mov	[Total_IO_Hits], 0

	mov	edi, OFFSET32 IO_Hit_Table
	mov	ecx, Max_Trapped_Ports
	xor	eax, eax
	cld
	rep stosd
	Trace_Out "I/O profile counts reset"

IO_DRC_Exit:
	popad
	ret

EndProc IO_Debug_Reset_Counts


ENDIF


VMM_CODE_ENDS

	END
