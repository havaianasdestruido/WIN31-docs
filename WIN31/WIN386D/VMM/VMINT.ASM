PAGE 58,132
;******************************************************************************
TITLE VMINT.ASM -- Interrupt and call simulation
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Title:    VMINT.ASM -- Interrupt and call simulation
;
;   Version:  3.0
;
;   Date:     November 10, 1986
;
;   Author:   RAL
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   10/09/86  1.00	from VMINST.ASM
;   10/30/86  1.00	MB_Flag not checked for now (SBP).
;   07/23/87  1.01	Stack wrap for IRET handled properly
;   03/04/88  1.02	Added services for installable devices
;   05/12/88  2.00	Moved all int services to this file (was VMIF.ASM)
;   02-Nov-1988 RAL	Updated protected mode Simulate_Int code
;   14-Nov-1988 RAL	Preserves EBP across calls to interrupt hooks
;   09-Dec-1988 RAL	Removed carry flag changing bug of death
;   30-Dec-1988 MDW	Documentation
;   12-Apr-1989 RAL	Fixed documentation
;   26-Apr-1989 RAL	Interrupt vectors are now per-VM for PM apps
;   05-May-1989 RAL	All services work with 32-bit apps
;   04-Aug-1989 RAL	Optimizations to work with new GP fault handlers
;   07-Aug-1989 RAL	Fixed horrible bug in Simulate_Int
;   17-Aug-1989 RAL	Made HLT emulation live again
;   21-Aug-1989 RAL	Uses list macros for Call_When_Ints_Enabled
;   11-Sep-1989 RAL	Save/Restore V86 Client_DS and ES when reflecting int
;   22-Dec-1989 RAP	Added code for handling perVM PM IDT's
;   21-Aug-1990 AC      Default PM Int vectors now point to a INT 30H & not a HLT
;   29-Oct-1991 RAL	V86 instruction emulation dies if GP from PMode
;
;==============================================================================

	.386p

	PUBLIC	V86_Int_Table
	PUBLIC	Em_V86_Int_Common

;******************************************************************************
;			I N C L U D E	F I L E S
;******************************************************************************

	.XLIST
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE ListMacs.Inc
	INCLUDE DebugSys.Inc
	INCLUDE OptTest.Inc
	.LIST


;******************************************************************************
;			L O C A L   C O N S T A N T S
;******************************************************************************

;  These bits are used by POPF and IRET instruction emulation
;	don't let user set NT bit & force VM and IOPL=0 by default

POPF_OFF	equ	(NT_Mask OR RF_Mask OR IOPL_Mask)   ; these bits off
POPF_ON 	equ	(VM_Mask)			    ; these bits on


Transfer_Space_Int equ 30h
;------------------------------------------------------------------------------
;
;   structure for each entry in table pointed to by CB_PM_Int_Vectors
PM_Int_Vec STRUC
PMint_EIP	dd  ?	    ; handler offset
PMint_CS	dw  ?	    ; handler selector
PMint_flag_mask dw  ?	    ; mask of flag bits to clear before jmp to handler
PM_Int_Vec ENDS

;
; Equates for PMint_flag_mask:

PM_trap_gate_mask = (NOT TF_Mask) AND 0FFFFh		    ; clear T-flag only
PM_int_gate_mask  = (NOT (TF_Mask OR IF_Mask)) AND 0FFFFh   ; clear T & I flags


;******************************************************************************
;			    E X T E R N A L S
;******************************************************************************


VMM_CODE_SEG
EXTRN	Int_Dispatch:NEAR
EXTRN	Hooked_Int_Dispatch:NEAR
EXTRN	Invalid_GP_Fault:NEAR
VMM_CODE_ENDS




VMM_DATA_SEG

EXTRN	IDT_Start:DWORD
EXTRN	V86_IDT:FWORD


Def_PM_Int_Vector LABEL QWORD
Gen_Int_Number = 0
REPT 100h
	PM_Int_Vec <Gen_Int_Number, PM_Call_Back_CS, PM_trap_gate_mask>
	Gen_Int_Number = Gen_Int_Number + 2
ENDM

V86_Int_Vector EQU DWORD PTR [0]

V86_Int_Table	dd	256 dup (OFFSET32 Emulate_V86_Int)


IFDEF DEBUG
PUBLIC V86_Int_Count
V86_Int_Count	dd	256 dup (0)
PM_Int_Count	dd	256 dup (0)
ENDIF


VMM_DATA_ENDS




;******************************************************************************
;			    I N I T   C O D E
;******************************************************************************

VMM_ICODE_SEG

;******************************************************************************
;
;   VMInt_Sys_Critical_Init
;
;   DESCRIPTION:
;	This procedure points interrupts
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VMInt_Sys_Critical_Init

	pushad

	mov	esi, OFFSET32 @Simulate_Iret
	VMMcall Allocate_PM_Call_Back

	movzx	edx, ax
	shr	eax, 16
	mov	ecx, eax
	mov	eax, 41h
	VMMcall Set_PM_Int_Vector
	mov	eax, 46h
	VMMcall Set_PM_Int_Vector

	popad

	CallRet VMInt_Create_VM

EndProc VMInt_Sys_Critical_Init

VMM_ICODE_ENDS


;******************************************************************************
;				CODE SEGMENT
;******************************************************************************

VMM_CODE_SEG


;******************************************************************************
;
;   VMInt_Create_VM
;
;   DESCRIPTION:
;	Copy [V86_IDT] to [ebx.CB_PM_IDT], so that CB_PM_IDT points to the
;	default IDT until the VM starts a PM app.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	none
;
;   USES:
;	nothing
;
;==============================================================================
BeginProc VMInt_Create_VM

	push	eax
	mov	ax, word ptr [V86_IDT]
	mov	[ebx.CB_PM_IDT_limit], ax
	mov	eax, dword ptr [V86_IDT+2]
	mov	[ebx.CB_PM_IDT_base], eax   ; point PM IDT at default IDT
	pop	eax
	ret

EndProc VMInt_Create_VM


;******************************************************************************
;
;   VMInt_Copy_Vec_To_IDT
;
;   DESCRIPTION:    Create a Trap or Int gate in the PM's IDT
;
;   ENTRY:	    EAX = int #
;		    ESI -> Def_PM_Int_Vector
;		    EDI -> PM's new IDT
;
;   EXIT:	    nothing
;
;   USES:	    flags
;
;==============================================================================
BeginProc VMInt_Copy_Vec_To_IDT

	cmp	eax, 10h		    ;Q: int in direct IDT range?
	jb	short VMInt_copy_exit	    ;	N: ignore (reserved)
	cmp	eax, 3Fh
	ja	short VMInt_copy_exit	    ;	N: ignore (reserved)
	cmp	eax, Dyna_Link_Int	    ;Q: same as DynaLink?
	je	short VMInt_copy_exit	    ;	Y: ignore (reserved)
	cmp	eax, Win386_Query_Int	    ;Q: same as WDEB386 query int?
	je	short VMInt_copy_exit	    ;	Y: ignore (reserved)
	cmp	eax, Transfer_Space_Int     ;Q: Is this an Int 30h?
	je	short VMInt_copy_exit	    ;	Y: ignore (reserved)

	pushad
	lea	esi, [eax*8][esi]
	lea	edi, [eax*8][edi]


	mov	cx, [esi.PMint_CS]
	mov	edx, [esi.PMint_EIP]

	cmp	cx, PM_Call_Back_CS
	jne	SHORT VMInt_set_app_entry
	push	eax
	add	eax, eax
	cmp	edx, eax
	pop	eax
	jne	SHORT VMInt_set_app_entry

	lea	esi, IDT_Start[eax*8]	    ; point into default IDT
	mov	cx, [esi.GD_sel]	    ; get default entry selector
	mov	dx, [esi.GD_LIMhigh]	    ; get default entry offset
	shl	edx, 16
	mov	dx, [esi.GD_LIMlow]
	mov	al, D_386INT0		    ; RING 0 int gate
	jmp	short VMInt_set_entry	    ; set IDT entry

VMInt_set_app_entry:
	mov	al, D_TRAP0 OR (App_Priv_Level SHL 5)

	cmp	[esi.PMint_flag_mask], PM_int_gate_mask
					    ;Q: should IDT entry be int gate?
	jne	short VMInt_chk_app32	    ;	N:
	mov	al, D_INT0 OR (App_Priv_Level SHL 5)

VMInt_chk_app32:
	TestMem [ebx.CB_VM_Status],VMStat_PM_Use32  ;Q: 32-bit PM?
	jz	short VMInt_set_entry		    ;	N: set 286 gate
	or	al, D_386_bias			    ;	Y: set 386 gate

VMInt_set_entry:
	mov	[edi.GD_AR], al
	mov	[edi.GD_sel], cx
	mov	[edi.GD_LIMlow], dx
	shr	edx, 16
	mov	[edi.GD_LIMhigh], dx
	mov	[edi.GD_cnt], 0
	popad
VMInt_copy_exit:
	ret

EndProc VMInt_Copy_Vec_To_IDT


;******************************************************************************
;
;   VMInt_Begin_PM_Exec
;
;   DESCRIPTION:
;	Allocate memory for PM IDT and vector tables, and build them from the
;	default tables.
;
;   ENTRY:
;	EBX = VM Handle
;	NOTE:  If a 32-bit app is starting then the VMStat_PM_Use32 flag will
;	       be set, but the VMStat_PM_App bit will *NOT* be set yet.
;
;   EXIT:
;	If Carry set then
;	    Memory couldn't be allocated for PM IDT and vector table
;	else
;	    VM is read to execute PM apps
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc VMInt_Begin_PM_Exec, PUBLIC

	Assert_VM_Handle ebx

	pushad
	VMMCall _PageAllocate, <1, PG_VM, ebx, 0, 0, 0, 0, PageZeroInit>
	test	eax, eax
	jz	DEBFAR VMInt_BPE_Error

	mov	[ebx.CB_PM_Table_Handle], eax
	mov	[ebx.CB_PM_IDT_base], edx
	mov	edi, edx
	VMMCall _PageLock <eax, 1, 0, 0>

;
; copy base IDT
;
	mov	edx, edi
	mov	esi, OFFSET32 IDT_Start
	mov	ecx, (Num_IDT_Entries * SIZE GATE_Desc_struc)/4
	cld
	rep movsd

; copy hooked PM Int vectors 10h-1Fh, 21h and 23h-3Fh into PM IDT
;
	mov	esi, OFFSET32 Def_PM_Int_Vector
	xchg	edi, edx

	mov	eax, 10h
	mov	ecx, 3Fh - 10h
copy_to_IDT_lp:
	call	VMInt_Copy_Vec_To_IDT	    ; 20h & 22h are ignore in proc
	inc	eax
	loop	copy_to_IDT_lp

	mov	edi, edx
	mov	[ebx.CB_PM_Int_Vectors], edi
	mov	esi, OFFSET32 Def_PM_Int_Vector
	mov	ecx, (256 * SIZE PM_Int_Vec)/4
	cld
	rep movsd

IFDEF DEBUG
	sub	edi, [ebx.CB_PM_IDT_base]
	cmp	edi, P_SIZE
	jbe	short VMInt_BPE_D00
	Debug_Out 'VMInt_Begin_PM_Exec used more than 1 page for PM vectors'
	jmp	short VMInt_BPE_Error
VMInt_BPE_D00:
ENDIF
	popad
	clc
	ret

VMInt_BPE_Error:
	popad
	stc
	ret

EndProc VMInt_Begin_PM_Exec


;******************************************************************************
;
;   VMInt_End_PM_Exec
;
;   DESCRIPTION:
;	Free the memory used for the PM IDT and vector tables
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;	Carry clear
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc VMInt_End_PM_Exec, PUBLIC

	Assert_VM_Handle ebx

	pushad

	mov	[ebx.CB_PM_IDT_base], OFFSET32 IDT_Start    ; point PM IDT
							    ; back to V86 IDT

	xor	ecx, ecx
	xchg	ecx, [ebx.CB_PM_Table_Handle]
	jecxz	VMInt_EPE_Exit
	VMMcall _PageFree, <ecx, 0>

VMInt_EPE_Exit:
	popad
	clc
	ret

EndProc VMInt_End_PM_Exec


;******************************************************************************
;
;   VMInt_Suspend_VM
;
;   DESCRIPTION:
;	Unlock the memory used for PM IDT and vector tables, if any.
;
;   ENTRY:
;	EBX = VM Handle
;
;   EXIT:
;	none
;
;   USES:
;	Flags
;
;==============================================================================
BeginProc VMInt_Suspend_VM

	pushad
	mov	ecx, [ebx.CB_PM_Table_Handle]
	jecxz	short suspend_exit
	VMMCall _PageUnLock <ecx, 1, 0, 0>
suspend_exit:
	popad
	ret

EndProc VMInt_Suspend_VM


;******************************************************************************
;
;   VMInt_Resume_VM
;
;   DESCRIPTION:
;	Attempt to lock the memory used for PM IDT and vector tables, if any.
;
;   ENTRY:
;	EBX = Handle of VM to resume
;
;   EXIT:
;	If carry set then
;	    ERROR: Could not resume VM
;	else
;	    VM can be resumed
;
;   USES:
;	Flags
;
;==============================================================================
BeginProc VMInt_Resume_VM

	pushad
	clc
	mov	ecx, [ebx.CB_PM_Table_Handle]
	jecxz	short resume_exit
	VMMCall _PageLock <ecx, 1, 0, 0>
	sub	eax, 1			; set Carry if eax = 0 (lock failed)
IFDEF DEBUG
	jc	short resume_failed
ENDIF
resume_exit:
	popad
	ret

IFDEF DEBUG
resume_failed:
	Debug_Out "VMInt_Resume_VM could not lock PM IDT and vector table -- Resume failed"
	popad
	ret
ENDIF

EndProc VMInt_Resume_VM



;******************************************************************************
;	     I N T E R R U P T	 E M U L A T I O N   C O D E
;******************************************************************************

;******************************************************************************
;
;   Emulate_V86_INT3
;   Emulate_V86_INTO
;   Emulate_V86_INTnn
;
;   DESCRIPTION:
;	GP fault interrupt emulation code.
;
;   ENTRY:
;	EBX = Current VM Handle
;	 CH = Byte following int instruction at client's CS:IP (Int #)
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================


BeginProc Emulate_V86_INT3, High_Freq, Public

	inc	[ebp.Client_EIP]
	mov	eax, 3
	jmp	SHORT Em_V86_Int_Common

EndProc Emulate_V86_INT3

;==============================================================================

BeginProc Emulate_V86_INTO, High_Freq, Public

	Assert_Client_Ptr ebp

	inc	[ebp.Client_EIP]
	mov	eax, 4
	TestMem [ebp.Client_Flags], OF_Mask	; Q: Is overflow flag set?
	jnz	SHORT Em_V86_Int_Common 	;    Y: Emulate the interrupt
	ret					;    N: Do nothing (ignore INTO)

EndProc Emulate_V86_INTO

;==============================================================================

;
; CH contains the byte following the 0CD (interrupt number).
;

BeginProc Emulate_V86_INTnn, High_Freq

	add	[ebp.Client_EIP], 2		; Client's IP past int instruct
	movzx	eax, ch 			; EAX = Int #

PUBLIC Em_V86_Int_Common
Em_V86_Int_Common:
IFDEF DEBUG
	Assert_VM_Handle  ebx
	Assert_Client_Ptr ebp
	inc	V86_Int_Count[eax*4]
ENDIF

	CallRet V86_Int_Table[eax*4]		; Call the first handler

EndProc Emulate_V86_INTnn





;******************************************************************************
;
;   Emulate_V86_Int
;
;   DESCRIPTION:
;	Emulate an interrupt into a VM
;
;   ENTRY:
;	EAX = Interrupt #
;	EBX = NOT NECESSARILY Cur_VM_Handle
;	NOTE:  Only DS needs to be initialized for this procedure to work
;	       properly.  Interrupt short-circuit code may jump here with
;	       interrupts disabled and the system in an inconsistent state.
;	       Therefore, NO SERVICES SHOULD BE CALLED IN THIS PROCEDURE!
;
;   EXIT:
;	VM Stack altered
;	Carry clear
;
;   USES:
;	EAX, ECX, ESI
;
;==============================================================================

BeginProc Emulate_V86_Int, High_Freq, PUBLIC

IFDEF DEBUG
	cmp	eax, 0FFh
	jbe	SHORT Em_Int_Num_OK
	Debug_Out "ERROR:  Em_V86_Int called with invalid int # (#EAX)"
	Fatal_Error
Em_Int_Num_OK:
	Begin_Touch_1st_Meg
	cmp	WORD PTR [eax*4+2], 0
	End_Touch_1st_Meg
	jne	SHORT EM_Int_CS_Is_OK
	Debug_Out "WARNING:  Attempt to Emulate_V86_Int for int #AL, vector CS=0"
EM_Int_CS_Is_OK:
ENDIF

	Begin_Touch_1st_Meg
	mov	eax, DWORD PTR [eax*4]		; EAX = real mode IT entry
	End_Touch_1st_Meg

;
;   EAX = CS:IP of client's interrupt handler.
;   EBP -> Client register structure
;   Now we build a 'real mode' interrupt return frame on the client's stack.
;
PUBLIC Set_Up_V86_Int_Stack_Frame
Set_Up_V86_Int_Stack_Frame:
	movzx	esi, [ebp.Client_SS]		; Get client's ss
	shl	esi, 4				; para -> byte
	movzx	ecx, [ebp.Client_SP]		; ECX = Client's SP
	sub	cx, 6				; Decrement SP (Carry = Wrap)
	mov	[ebp.Client_SP], cx		; Adjust SP (Flags preserved)
	jc	SHORT Em_Int_Stack_Wrap 	; If wrap then do slow code

	add	esi, ecx			; DS:ESI -> Client's SS:SP

	xchg	ax, [ebp.Client_IP]	; Set new IP, AX = IRET client IP
	ror	eax, 16 		; AX = INT handler vector's CS
	xchg	ax, [ebp.Client_CS]	; Set new CS, AX = IRET client CS
	ror	eax, 16 		; EAX = Old CS:IP
	Begin_Touch_1st_Meg
	mov	DWORD PTR [esi], eax	; Set EIP on client's stack
	mov	eax, [ebp.Client_EFlags]; Flags
	mov	[esi+4], ax		; To client's stack
	End_Touch_1st_Meg
;
;   Change IF and TF flags like the hardware would.  At this point AX contains
;   the client flags.
;
Em_Int_Reset_Flags:
	and	ah, NOT ((TF_Mask OR IF_Mask) SHR 8)
	mov	BYTE PTR [ebp.Client_Flags+1], ah
	ret				; Return with carry clear

;
;   AARRRGGGHHHH!!! This BOZO is wrapping his stack!!!
;
Em_Int_Stack_Wrap:
	Begin_Touch_1st_Meg
	xchg	ax, [ebp.Client_IP]	; Set new IP, AX = IRET client IP
	mov	[esi+ecx], ax		; Set EIP on client's stack
	shr	eax, 10h		; AX = INT handler vector's CS
	add	cx, 2			; Increment client's SP (with wrap)
	xchg	ax, [ebp.Client_CS]	; Set new CS, AX = IRET client CS
	mov	[esi+ecx], ax		; Set CS on client's stack
	add	cx, 2			; Increment client's SP (with wrap)
	mov	ax, [ebp.Client_Flags]	; Flags
	mov	[esi+ecx], ax		; To client's stack
	End_Touch_1st_Meg
	jmp	Em_Int_Reset_Flags	; Change client's flags and exit

EndProc Emulate_V86_Int


;******************************************************************************
;	    P M   I N T E R R U P T   E M U L A T I O N   C O D E
;******************************************************************************

;******************************************************************************
;
;   Emulate_PM_INT3
;   Emulate_PM_INTO
;   Emulate_PM_INTnn
;
;   DESCRIPTION:
;	GP fault interrupt emulation code.
;
;   ENTRY:
;	EBX = Current VM Handle
;	 CH = Byte following int instruction at client's CS:IP (Int #)
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================


BeginProc Emulate_PM_INT3, High_Freq, Public

	inc	[ebp.Client_EIP]
	mov	eax, 3
	jmp	SHORT Emulate_PM_Int

EndProc Emulate_PM_INT3

;==============================================================================

BeginProc Emulate_PM_INTO, High_Freq, Public

	Assert_Client_Ptr ebp

	inc	[ebp.Client_EIP]
	mov	eax, 4
	TestMem [ebp.Client_Flags], OF_Mask	; Q: Is overflow flag set?
	jnz	SHORT Emulate_PM_Int		;    Y: Emulate the interrupt
	ret					;    N: Do nothing (ignore INTO)

EndProc Emulate_PM_INTO

;==============================================================================

;
;  CH contains the byte following the 0CD (interrupt number).
;

BeginProc Emulate_PM_INTnn, High_Freq

	add	[ebp.Client_EIP], 2		; Client's IP past int instruct
	movzx	eax, ch 			; EAX = Int #

IFDEF DEBUG
	Assert_VM_Handle  ebx
	Assert_Client_Ptr ebp
	inc	PM_Int_Count[eax*4]
ENDIF

	Assumes_Fall_Through Emulate_PM_Int

EndProc Emulate_PM_INTnn


;******************************************************************************
;
;   Emulate_PM_Int
;   Reflect_PM_Int_From_TS_Fault (2nd entry point)
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = Interrupt #  for Emulate_PM_Int and 2*Interrupt # for
;                              Reflect_PM_Int_From_TS_Fault
;	EBX = Current VM handle
;
;   EXIT:
;	None (carry flag may be set or clear)
;
;   USES:
;
;==============================================================================

;
;   Note:  This procedure is NOT High_Freq so that the Emulate_PM_Int procedure
;	   can fall through to it.
;

BeginProc Emulate_PM_Int, PUBLIC

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

.errnz SIZE PM_Int_Vec - 8
	lea	esi, [eax*8]

	TestMem [ebx.CB_VM_Status], VMStat_VxD_Exec
	jnz	SHORT PM_Int_From_VxD

	add	esi, [ebx.CB_PM_Int_Vectors]

PM_Int_Test_CS:
	movzx	ecx, [esi.PMint_CS]
	mov	edx, [esi.PMint_EIP]
	cmp	cx, PM_Call_Back_CS
	jne	SHORT Get_Entry_Flags
	lea	edi, [eax*2]
	cmp	edx, edi
	je	SHORT Reflect_Int_EAX

Get_Entry_Flags:
	mov	eax, [ebp.Client_EFlags]	; client Flags
	and	ax, [esi.PMint_flag_mask]	; clear T, if trap gate
						;	T & I, if int gate

;
;   EBX = Current VM handle
;   CX = Selector to call
;   EDX = Offset to call
;   EAX = entry flags
;   Now we build a 'real mode' interrupt return frame on the client's stack.
;
Set_Up_PM_Int_Stack_Frame:
	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	push	fs
	mov	fs, [ebp.Client_SS]
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT EPI_Use_32

	movzx	esi, [ebp.Client_SP]
	sub	esi, 6
	mov	[ebp.Client_SP], si

	xchg	cx, [ebp.Client_CS]	; Set new CS, CX = IRET client CS
	shl	ecx, 10h
	mov	cx, dx
	xchg	cx, [ebp.Client_IP]	; Set new IP, CX = IRET client IP
	Begin_Touch_1st_Meg
	mov	DWORD PTR fs:[esi], ecx ; Set iret CS:IP on client stack
	xchg	ax, [ebp.Client_Flags]	; Flags
	mov	fs:[esi+4], ax		; save original to client's stack
	End_Touch_1st_Meg

	pop	fs
	ret


PM_Int_From_VxD:
	lea	esi, Def_PM_Int_Vector[esi]
	jmp	PM_Int_Test_CS

;
;   2nd ENTRY POINT!!!	The transfer space manager jumps here with
;   EAX = 2*Int#.
;
	PUBLIC	Reflect_PM_Int_From_TS_Fault
Reflect_PM_Int_From_TS_Fault:
	VMMcall Simulate_Iret
	shr	eax, 1				; Convert EAX to interrupt #

Reflect_Int_EAX:
	VMMcall Begin_Nest_V86_Exec
	VMMcall Exec_Int
	VMMjmp	End_Nest_Exec


EPI_Use_32:
	lar	esi, DWORD PTR [ebp.Client_SS]	; Get access rights
	TestReg esi, <(D_DEF32 SHL 16)> 	; Q: Is this a 32-bit stack?
	mov	esi, [ebp.Client_ESP]		; (Assume it is)
	jnz	SHORT EPI_Use_This_SP		;    Y: Leave high word ESI
	movzx	esi, si 			;    N: Zero high word ESI
EPI_Use_This_SP:
	sub	esi, 12
	mov	[ebp.Client_ESP], esi

	Begin_Touch_1st_Meg
	xchg	edx, [ebp.Client_EIP]	; Set new IP, EDX = IRET client IP
	mov	DWORD PTR fs:[esi], edx
	xchg	ecx, DWORD PTR [ebp.Client_CS]	   ; Set new CS, ax = IRET client CS
	mov	DWORD PTR fs:[esi+4], ecx ; Set CS on client's stack
	xchg	eax, [ebp.Client_EFlags]  ; Flags
	mov	DWORD PTR fs:[esi+8], eax	   ; To client's stack
	End_Touch_1st_Meg

	pop	fs

Ignore_PM_Int:
	clc
	ret


EndProc Emulate_PM_Int


BeginDoc
;******************************************************************************
;
;   Hook_V86_Int_Chain (Initialization only)
;
;   DESCRIPTION:
;	This service are used to monitor software interrupts and simulated
;	hardware interrupts in Virtual 8086 mode.  More than one VxD is allowed
;	to hook an interrupt.  The last interrupt hook will be the first one
;	called.  Every interrupt hook can either service the interrupt or
;	allow the interrupt to be reflected to the next handler in the chain.
;	If no interrupt hook procedure consumes the interrupt then it will be
;	reflected to the virtual machine.
;
;	To consume an interrupt a hook procedure must return with the carry
;	flag clear.  If the carry flag is set when an interrupt hook returns
;	then the interrupt will be passed on to the next handler in the chain
;	or, if the end of the chain is reached, it will be reflected to
;	the current virtual machine.
;
;	If a VxD calls the Simulate_Int service then all interrupt chain
;	hooks will be called before the interrupt is reflected into the
;	virtual machine.  Simulated hardware interrupts will also be routed
;	through the interrupt hooks.  Therefore, your code should not
;	assume that the VM has just executed a software interrupt instruction.
;
;	Note that there is no corresponding service to hook Protected Mode
;	interrupts.  PM interrupts must be hooked by hooking the interrupt
;	vector.  This service is faster than hooking the V86 interrupt vector
;	since the VMM must intercept every V86 interrupt.  This prevents
;	a switch to V86 mode and then back to Ring 0 for every V86 interrupt
;	hook.
;
;   EXAMPLE:
;	Windows/386 supports an API using software interrupt 2Fh.  The
;	code to handle the Release Time-Slice API looks like this:
;
;	    Win386_Partial_API_Initialization:
;		    mov     eax, 2Fh
;		    mov     esi, OFFSET32 Win386_Partial_API_Hook
;		    VMMcall Hook_V86_Int_Chain
;		    clc
;		    ret
;
;	    Win386_Partial_API_Hook:
;		    cmp     [ebp.Client_AX], 1680h
;		    je	    SHORT W386_PA_Our_Call
;		    stc
;		    ret
;	    W386_PA_Our_Call:
;		    VMMcall Release_Time_Slice
;		    clc
;		    ret
;
;	When Win386_Partial_API is called it checks for 1680h in the VM's
;	AX register.  If Client_AX != 1680h then it returns with carry set
;	and the interrupt will be reflected to the next handler in the
;	interrupt chain.  However, if Client_AX = 1680h then it releases
;	the current virtual machine's time-slice and consumes the interrupt
;	by returning with carry clear.
;
;   ENTRY:
;	EAX = Interrupt #
;	ESI = Procedure to call
;
;   EXIT:
;	If carry set then
;	    ERROR:  Invalid interrupt number
;	else
;	    Interrupt hook installed
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	EAX = Interrupt #
;	EBX = Current VM handle
;	EBP -> Client register structure
;	If the call-back procedure returns with carry clear then
;	    The interrupt is NOT passed to the next interrupt hook
;	else (if carry set)
;	    The interrupt IS passed to the next interrupt hook
;
;==============================================================================
EndDoc

%OUT INIT ONLY!???!?!?!?!
%OUT WARNING:  CODE MODIFICATION -- NOT ROMABLE!
;------------------------------------------------------------------------------
;
;     DANGER!  CODE GENERATION AND MODIFICATION DONE BY THIS PROCEDURE!!!
;
;------------------------------------------------------------------------------
;
;   The following data structure and node are used to generate code as
;   documented in the structure's comments.  This procedure creates a
;   linked list of code fragments that chain to eachother if the handler
;   does not service the interrupt.  The node is used to initialize each
;   new node.
;
;------------------------------------------------------------------------------

Soft_Int_Hook_Node STRUC
		db	0E8h			; call	<Procedure>
SIN_Call_Offset dd	?
		db	0B8h			; mov	eax, <Int #>
SIN_Int_Number	dd	?
		db	8Bh, 1Dh		; mov	ebx, [Cur_VM_Handle]
		dd	OFFSET32 Cur_VM_Handle
		db	0Fh, 82h		; jc	NEAR PTR <Next hook>
SIN_Next_Hook	dd	?
		db	0C3h			; ret
Soft_Int_Hook_Node ENDS


VMM_DATA_SEG

Source_Int_Hook 	Soft_Int_Hook_Node<>
EXTRN IDT_High_Entry_Base:DWORD

VMM_DATA_ENDS

;------------------------------------------------------------------------------

BeginProc Hook_V86_Int_Chain, Service

	cmp	eax, 0FFh			; Q: Valid interrupt number?
	ja	SHORT V86_HSI_Bad_Int		;    N: Return with carry set

	pushad

;
;   Allocate a new node
;
	mov	edi, eax			; EDI not trashed by alloc bytes
	cCall	_AllocateBytes, <<SIZE Soft_Int_Hook_Node>, 0>
	test	eax, eax			; Q: Did we get the memory
	jz	DEBFAR V86_HSI_Error		;    N: Return with error status

	mov	edx, esi			; EDX = Procedure to call

;
;   Initialize the node's contents.
;
	xchg	edi, eax			; EDI->Node, EAX = Int # to hook
	mov	esi, OFFSET32 Source_Int_Hook	; ESI->Source data
	mov	ecx, SIZE Soft_Int_Hook_Node	; Copy this many bytes into the
	cld					; new node
	rep movsb

;
;   Now set up the call and jump offsets and interrupt number in the new node.
;
	sub	edi, SIZE Soft_Int_Hook_Node	; EDI -> Node

	sub	edx, edi			; EDX = Relative offset of proc
	sub	edx, SIN_Call_Offset+4		; Relative to call instruction
	mov	[edi.SIN_Call_Offset], edx	; Set it in the call instruction

	mov	[edi.SIN_Int_Number], eax	; Save the int # for mov instr

	mov	edx, edi			; EDX = New head of hook list
	xchg	edx, V86_Int_Table[eax*4]	; Set new/Get old head pointer

	sub	edx, edi			; EDX = Relative offset of next
	sub	edx, SIN_Next_Hook+4		; Relative to jmp instruction
	mov	[edi.SIN_Next_Hook], edx	; Set it in the jmp instruction

;
;   DANGER!  RUN-TIME CODE MODIFICATION!
;
;   If the trap entry point for this interrupt points to Int_Dispatch then
;   change it to call Hooked_Int_Dispatch
;
	cmp	eax, Num_IDT_Entries		; Q: Is there an IDT entry?
	jae	SHORT HV86I_Exit		;    N: Done
	cmp	eax, 10h			;    Y: Q: Above Int 0Fh?
	jb	SHORT HV86I_Exit		;	   N: Done
						;	   Y: Check out trap
	sub	eax, 10h

	lea	esi,[IDT_High_Entry_Base][eax*8]; ESI -> Hook CODE!
	lea	ecx, [esi+8]			; ECX = EIP past call
	neg	ecx
	add	ecx, OFFSET32 Int_Dispatch	; ECX = Delta to Int_Dispatch
	cmp	ecx, DWORD PTR [esi+4]		; Q: Is call to Int_Dispatch?
	jne	SHORT HV86I_Exit		;    N: Don't modify it
						;    Y: Modify code!!!
	lea	ecx, [esi+8]			; ECX = EIP past call
	neg	ecx
	add	ecx, OFFSET32 Hooked_Int_Dispatch;ECX = Delta to Hooked proc
	mov	DWORD PTR [esi+4], ecx		; MODIFY NEAR CALL DELTA

HV86I_Exit:
	popad					; Return success
	clc
	ret

V86_HSI_Bad_Int:
	Debug_Out "Invalid interrupt number #EAX passed to Hook_V86_Int_Chain"
	stc
	ret

V86_HSI_Error:
	Debug_Out "Could not allocate memory for software int hook"
	popad
	stc
	ret

EndProc Hook_V86_Int_Chain





BeginDoc
;******************************************************************************
;
;   Get_V86_Int_Vector, Get_PM_Int_Vector
;
;   DESCRIPTION:
;	These services return the current VM's interrupt vector for the mode
;	specified.  For V86 mode this is the dword located in the real mode
;	interrupt vector.  A PM interrupt vector table is maintained by the
;	VMM for every virtual machine.
;
;	Note that for PM interrupts, a return with ZF set indicates that
;	the interrupt has not been hooked.  The CS:EIP returned will point
;	to a PM call-back break point.	The break point will invoke code
;	that reflects the interrupt to V86 mode.  VxDs can chain to this
;	break point just as they would any other protected mode address
;	(using Simulate_Far_Jmp or Build_Int_Stack_Frame) although it is
;	also acceptable to reflect the interrupt to V86 immediately for
;	optimal performance.
;
;   ENTRY:
;	EAX = Interrupt number
;
;   EXIT:
;	CX  = CS in vector (high word zero)
;	EDX = EIP in interrupt vector (for V86 mode and 16-bit
;		  protected mode programs the high word will be zero)
;	For PM vectors, if interrupt vector points to reflection code (default) then
;	    Zero flag is set
;	else
;	    Zero flag is clear
;
;   USES:
;	ECX, EDX, Flags
;
;==============================================================================
EndDoc

BeginDoc
;******************************************************************************
;
;   Set_V86_Int_Vector, Set_PM_Int_Vector
;
;   DESCRIPTION:
;	This service sets the current interrupt vector for the mode
;	specified.  If a VxD calls Set_xxx_Int_Vector before the Sys_VM_Init
;	control call is made then the installed handler will become part of
;	the default interrupt vector table.  In other words, every VM will
;	be created with interrupt vectors set during Win386 initialization.
;	If this service is called after Sys_VM_Init then the handler will
;	only be installed in the current virtual machine.
;
;   ENTRY:
;	EAX = Interrupt number
;	CX = CS to set into vector
;	EDX = EIP to set into interrupt vector (for V86 mode and 16-bit
;	      protected mode programs the high word should be zero)
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc


;==============================================================================

BeginProc Get_V86_Int_Vector, Service

	Begin_Touch_1st_Meg
	mov	ecx, V86_Int_Vector[eax*4]
	End_Touch_1st_Meg
	movzx	edx, cx
	shr	ecx, 10h
	push	ebx
	mov	ebx, ecx
	or	ebx, edx			; Zero flag set if 0:0
	pop	ebx
	ret

EndProc Get_V86_Int_Vector

;==============================================================================

BeginProc Set_V86_Int_Vector, Service

	Begin_Touch_1st_Meg
	mov	WORD PTR V86_Int_Vector[eax*4], dx
	mov	WORD PTR V86_Int_Vector[eax*4][2], cx
	End_Touch_1st_Meg
	ret

EndProc Set_V86_Int_Vector

;==============================================================================


BeginProc Get_PM_Int_Vector, Service

	push	ebx
	push	eax

	shl	eax, 3				; EAX = Int # * 8

	mov	ebx, [Cur_VM_Handle]
	TestMem [ebx.CB_VM_Status], VMStat_PM_App
	jz	SHORT GPIV_Return_Default

	add	eax, [ebx.CB_PM_Int_Vectors]
	jmp	SHORT GPIV_Get_Ret_Values

GPIV_Return_Default:
	lea	eax, Def_PM_Int_Vector[eax]

GPIV_Get_Ret_Values:
	movzx	ecx, [eax.PMint_CS]
	mov	edx, [eax.PMint_EIP]
	pop	eax
	lea	ebx, [eax*2]
	cmp	edx, ebx			; Is it possibly int hook?
	jne	SHORT GPIV_Exit
	cmp	ecx, PM_Call_Back_CS		; Zero flag set if equal
GPIV_Exit:
	pop	ebx
	ret

EndProc Get_PM_Int_Vector

;==============================================================================

BeginProc Set_PM_Int_Vector, Service

	pushad

	mov	ebx, [Cur_VM_Handle]
	TestMem [ebx.CB_VM_Status], VMStat_PM_App
;!!!!! Z-flag can't change below here !!!!!!!!!!!!!!!!!!!!!!!!!!
	jz	SHORT SPIV_Set_Default

	mov	esi, [ebx.CB_PM_Int_Vectors]
	mov	edi, [ebx.CB_PM_IDT_base]
	jmp	SHORT SPIV_Set_Vector

SPIV_Set_Default:
	mov	esi, OFFSET32 Def_PM_Int_Vector

SPIV_Set_Vector:
	mov	[eax*8][esi.PMint_CS], cx
	mov	[eax*8][esi.PMint_EIP], edx

;!!!!! Z-flag can't change above here !!!!!!!!!!!!!!!!!!!!!!!!!!
	jz	short SPIV_no_PM_IDT	; jump if not PM app VM
	call	VMInt_Copy_Vec_To_IDT
SPIV_no_PM_IDT:
	popad
	ret

EndProc Set_PM_Int_Vector


BeginDoc
;******************************************************************************
;
;   Get_PM_Int_Type
;
;   DESCRIPTION:
;	This service is used to determine if a PM interrupt vector is an
;	interrupt gate or trap gate type interrupt.  Interrupt gate interrupts
;	clear the interrupt flag bit to disable interrupts when the interrupt
;	occurs.  Trap gate interrupts don't modify the interrupt bit.
;	All PM interrupts default to the trap gate type, but VxD's such as
;	VPICD need to change some of them to interrupt gates so that hardware
;	interrupts disable interrupts.	Other software interrupts such as
;	INT 21h are left as trap gates, so that their handlers don't need to
;	execute an STI and thus avoid the extra overhead of an unnecessary
;	ring transition.
;
;   ENTRY:
;	EAX = Interrupt number
;
;   EXIT:
;	EDX = 0, if vector is a trap gate	(interrupt flag is not changed)
;	   != 0, if vector is an interupt gate	(interrupt flag is cleared)
;
;   USES:
;	EDX, Flags
;
;==============================================================================
EndDoc
BeginProc Get_PM_Int_Type, Service

	push	eax
	push	ebx

	shl	eax, 3				; EAX = Int # * 8

	mov	ebx, [Cur_VM_Handle]
	TestMem [ebx.CB_VM_Status], VMStat_PM_App
	jz	SHORT GPIT_Return_Default

	add	eax, [ebx.CB_PM_Int_Vectors]
	jmp	SHORT GPIT_Get_Type

GPIT_Return_Default:
	lea	eax, Def_PM_Int_Vector[eax]

GPIT_Get_Type:
	movsx	edx, [eax.PMint_flag_mask]
	cmp	dx, PM_int_gate_mask	    ;Q: int gate?
	je	short GPIT_int_gate	    ;	Y: return sign extended mask
	xor	edx, edx		    ;	N: return 0
GPIT_int_gate:
	pop	ebx
	pop	eax
	ret

EndProc Get_PM_Int_Type


BeginDoc
;******************************************************************************
;
;   Set_PM_Int_Type
;
;   DESCRIPTION:
;	This service is used to specify if a PM interrupt vector should be an
;	interrupt gate or trap gate type interrupt.  Interrupt gate interrupts
;	clear the interrupt flag bit to disable interrupts when the interrupt
;	occurs.  Trap gate interrupts don't modify the interrupt bit.
;	All PM interrupts default to the trap gate type, but VxD's such as
;	VPICD need to change some of them to interrupt gates so that hardware
;	interrupts disable interrupts.	Other software interrupts such as
;	INT 21h are left as trap gates, so that their handlers don't need to
;	execute an STI and thus avoid the extra overhead of an unnecessary
;	ring transition.
;
;   ENTRY:
;	EAX = Interrupt number
;	EDX = 0, if vector is a trap gate	(interrupt flag is not changed)
;	   != 0, if vector is an interupt gate	(interrupt flag is cleared)
;
;   EXIT:
;	none
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc
BeginProc Set_PM_Int_Type, Service

	pushad

	or	edx, edx
	mov	dx, PM_trap_gate_mask
	jz	short SPIT_trap_gate
	mov	dx, PM_int_gate_mask
SPIT_trap_gate:

	mov	ebx, [Cur_VM_Handle]
	TestMem [ebx.CB_VM_Status], VMStat_PM_App
;!!!!! Z-flag can't change below here !!!!!!!!!!!!!!!!!!!!!!!!!!
	jz	SHORT SPIT_Set_Default

	mov	esi, [ebx.CB_PM_Int_Vectors]
	mov	edi, [ebx.CB_PM_IDT_base]
	jmp	SHORT SPIT_Set_Type

SPIT_Set_Default:
	mov	esi, OFFSET32 Def_PM_Int_Vector

SPIT_Set_Type:
	mov	[eax*8][esi.PMint_flag_mask], dx
;!!!!! Z-flag can't change above here !!!!!!!!!!!!!!!!!!!!!!!!!!
	jz	short SPIT_no_PM_IDT	; jump if not PM app VM
	call	VMInt_Copy_Vec_To_IDT
SPIT_no_PM_IDT:
	popad
	ret

EndProc Set_PM_Int_Type




BeginDoc
;******************************************************************************
;
;   Simulate_Int
;
;   DESCRIPTION:
;	This service is used mainly by the Virtual Programmable Interrupt
;	Controller Device to simulate hardware interrupts.  Most VxD writers
;	will want to use the Exec_Int service to simulate interrupts.
;
;	This service has exactly the same effect as a VM exectuing an
;	an Int nn instruction.	All VxD interrupt chain hooks are called and,
;	if the interrupt is not comsumed by one of these hooks, an IRET frame
;	is built on the VM's stack.  Note, however, that the VM interrupt code
;	will not be executed until Windows/386 returns to the virtual machine.
;	If you want to EXECUTE an interrupt then you should use the nested
;	execution services (Exec_Int).
;
;	This service is mode sensitive.  Therefore, if the VM is currently
;	in V86 mode then a V86 interrupt will be simulated.  Otherwise, a
;	PM interrupt will be simulated.  Since reflecting a PM interrupt
;	may force a mode change to V86 mode, VxD writers must be very careful
;	when calling this service while running a protected mode application.
;
;   ENTRY:
;	EAX = Interrupt number
;
;   EXIT:
;	If Simulate_Int called while running a PM application and the PM
;	interrupt vector is 0 then mode changed to V86.
;
;   USES:
;	Client_CS, Client_EIP, Client_Flags, Flags
;
;==============================================================================
EndDoc

BeginProc Simulate_Int, High_Freq, Service

IFDEF DEBUG
	cmp	eax, 0FFh
	jbe	SHORT SI_Int_Num_OK
	Debug_Out "ERROR:  Invalid interrupt # #EAX passed to Simulte_Int"
	Fatal_Error
SI_Int_Num_OK:
ENDIF

	pushad
	mov	ebx, [Cur_VM_Handle]		; EBX = Handle of current VM
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame

	push	OFFSET32 SI_Return		; "Return" address
	TestMem [ebx.CB_VM_Status],VMStat_PM_Exec;Q: In PM execution?
	jz	Em_V86_Int_Common		;    N: Simulate V86 int
	jmp	Emulate_PM_Int			;    Y: Simulate PM int

SI_Return:
	popad
	ret

EndProc Simulate_Int


BeginDoc
;******************************************************************************
;
;   Build_Int_Stack_Frame
;
;   DESCRIPTION:
;	This service will save the current CS:IP and flags on the VM's
;	stack and then set the CS:IP to the value passed to the routine.
;	The next time the VM is entered, the effect will be that an
;	interrupt occured, directing control to the procedure specified.
;	The procedure that is called must execute an IRET to return.
;
;	Sample code:
;
;	    VMMcall Begin_Nest_Exec
;	    mov     cx, [My_Private_VM_Proc_Segment]
;	    mov     edx, [My_Private_VM_Proc_Offset]
;	    VMMcall Build_Int_Stack_Frame
;	    VMMcall Resume_Exec
;	    VMMcall End_Nest_Exec
;
;   ENTRY:
;	CX = Code segment of procedure to call
;	EDX = Offset of procedure to call (high word must be 0 for 16-bit apps)
;
;   EXIT:
;	None
;
;   USES:
;	Client_CS, Client_EIP, Client_ESP, Client_Flags, Flags
;
;==============================================================================
EndDoc

BeginProc Build_Int_Stack_Frame, High_Freq, Service

	pushad
	mov	ebx, [Cur_VM_Handle]		; EBX = Handle of current VM
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT BISF_PMode
	mov	ax, cx
	shl	eax, 10h
	mov	ax, dx
	call	Set_Up_V86_Int_Stack_Frame
	popad
	ret

BISF_PMode:
	mov	eax, [ebp.Client_EFlags]	; client Flags
	and	ax, NOT (TF_Mask OR IF_Mask)	; desired entry flags
	call	Set_Up_PM_Int_Stack_Frame
	popad
	ret

EndProc Build_Int_Stack_Frame


;==============================================================================
;==============================================================================



BeginProc Simulate_V86_Iret, High_Freq

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	movzx	esi, [ebp.Client_SS]		; Client's SS
	shl	esi, 4				; Adjust for virt segment
	mov	eax, [ebp.Client_ESP]		; ESI+EAX -> Client's stack
	call	EmIRET_Use16			; Use emulation code

	popad
	ret

EndProc Simulate_V86_Iret

;==============================================================================

BeginProc Simulate_PM_Iret, High_Freq

	;;Debug_Out "PM IRET"

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	push	fs
	Begin_Touch_1st_Meg

	mov	fs, [ebp.Client_SS]
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT SPI_Iret_32
	movzx	esi, [ebp.Client_SP]
	add	esi, 6
	mov	eax, fs:[esi-6]
	mov	[ebp.Client_IP], ax
	shr	eax, 16
	mov	[ebp.Client_CS], ax
	mov	ax, fs:[esi-2]

SPI_Set_Flags:
	mov	[ebp.Client_ESP], esi
	mov	ecx, eax
	xchg	[ebp.Client_Flags], cx
	xor	ecx, eax		    ; Q: Did IF flag change?
	TestReg ecx, IF_Mask
	jz	SHORT SPI_Exit		    ;	 N: Done
	TestReg eax, IF_Mask		    ;	 Y: Q: Enabled ints?
	jz	SHORT SPI_Exit		    ;	       N: Done
	and	[ebp.Client_Flags], NOT IF_Mask ;      Y: Force enable_ints
	VMMcall Enable_VM_Ints			;	  to service events
SPI_Exit:
	End_Touch_1st_Meg
	pop	fs
	popad
	ret

SPI_Iret_32:
	mov	esi, [ebp.Client_ESP]

	mov	cx, fs
	lsl	ecx, ecx
	cmp	ecx, 0FFFFh
	ja	SHORT SPI_32Bit_Stack
	movzx	esi, si
SPI_32Bit_Stack:

	add	esi, 12
	mov	ax, fs:[esi-8]
	mov	[ebp.Client_CS], ax
	mov	eax, fs:[esi-12]
	mov	[ebp.Client_EIP], eax
	mov	ax, fs:[esi-4]
	jmp	SPI_Set_Flags


EndProc Simulate_PM_Iret


BeginDoc
;******************************************************************************
;
;   Simulate_Iret
;
;   DESCRIPTION:
;	This service pops the values at the top of the current VM's stack
;	into the current VM's CS:IP and flags.  If the current VM is a 32-bit
;	protected mode application then this service will pop three dwords
;	instead of words (simulate an IRETD).
;
;			 +-------+ <--- Client's SS:(E)SP after simulation
;	Client_Flags <---|	 |
;			 |-------|
;	Client_CS    <---|	 |
;			 |-------|
;	Client_(E)IP <---|	 |
;			 +-------+ <--- Client's current SS:(E)SP
;
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Client_CS, Client_EIP, Client_ESP, Client_Flags, Flags
;
;==============================================================================
EndDoc


BeginProc Simulate_Iret, High_Freq, Service

	pushad

	mov	ebx, [Cur_VM_Handle]		; EBX = Handle of current VM
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	Simulate_V86_Iret
	jmp	Simulate_PM_Iret

EndProc Simulate_Iret



BeginDoc
;******************************************************************************
;
;   Simulate_Far_Call
;
;   DESCRIPTION:
;	This service places the current VM's CS:IP on the VM's stack and
;	puts the CS:IP specified in CX:EDX in the client frame. The next time
;	that the VM is executed it will be as if a far call had been inserted
;	in the VM's instruction stream.
;
;	+-------+ <--- Client's current SS:(E)SP
;	|  CS	|
;	|-------|
;	| (E)IP |
;	+-------+ <--- Client's SS:(E)SP after simulation
;
;	Client_CS = CX
;	Client_EIP = EDX
;
;   ENTRY:
;	CX = Segment of procedure to call
;	EDX = Offset of procedure to call (high word 0 if use 16 application)
;
;   EXIT:
;	Old Client_CS:(E)IP on stack.  Specified CS:EIP is current CS:EIP.
;
;   USES:
;	Client_CS, Client_EIP, Client_SP, Flags
;
;==============================================================================
EndDoc

BeginProc Simulate_Far_Call, High_Freq, Service

	push	ebx
	push	ecx
	push	edx
	push	esi
	push	ebp
	Begin_Touch_1st_Meg

	mov	ebx, [Cur_VM_Handle]		; EBX = Handle of current VM
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame

	xchg	[ebp.Client_EIP], edx		; Replace IP/Get old IP
	xchg	[ebp.Client_CS], cx		; Replace CS/Get old CS

	TestMem [ebp.Client_EFlags], VM_Mask
	jz	SHORT SFC_Protected_Mode

;
;   Do a V86 far call while dealing with potential stack wrap.
;
	movzx	ebx, [ebp.Client_SS]
	shl	ebx, 4
	movzx	esi, [ebp.Client_SP]
	sub	si, 4
	mov	[ebp.Client_ESP], esi
	mov	WORD PTR [ebx+esi], dx
	add	si, 2
	mov	WORD PTR [ebx+esi], cx
	jmp	SHORT SFC_Exit


SFC_Protected_Mode:
	push	fs
	mov	fs, [ebp.Client_SS]
	mov	esi, [ebp.Client_ESP]
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT SFC_32_Bit_Call
	movzx	esi, si
	sub	esi, 4
	mov	[ebp.Client_ESP], esi
	shl	ecx, 16
	mov	cx, dx
	mov	DWORD PTR fs:[esi], ecx
	jmp	SHORT SFC_PM_Exit

SFC_32_Bit_Call:
	mov	bx, fs
	lsl	ebx, ebx
	cmp	ebx, 0FFFFh
	ja	SHORT SFC_32Bit_Stack
	movzx	esi, si
SFC_32Bit_Stack:
	sub	esi, 8
	mov	[ebp.Client_ESP], esi
	mov	WORD PTR fs:[esi+4], cx
	mov	DWORD PTR fs:[esi], edx

SFC_PM_Exit:
	pop	fs

SFC_Exit:
	End_Touch_1st_Meg
	pop	ebp
	pop	esi
	pop	edx
	pop	ecx
	pop	ebx
	ret

EndProc Simulate_Far_Call



BeginDoc
;******************************************************************************
;
;   Simulate_Far_Jmp
;
;   DESCRIPTION:
;	This service places the specified CS:IP into the VM's CS:IP to simulate
;	a far jmp instruction.
;
;   ENTRY:
;	CX  = CS to jump to
;	EDX = EIP to jump to (High word should be zero for use 16 or V86 apps)
;
;   EXIT:
;	None
;
;   USES:
;	Client_CS, Client_EIP, Flags
;
;==============================================================================
EndDoc

BeginProc Simulate_Far_Jmp, Service

	push	ebp
	mov	ebp, [Cur_VM_Handle]
	mov	ebp, [ebp.CB_Client_Pointer]
	mov	[ebp.Client_CS], cx
	mov	[ebp.Client_EIP], edx
	pop	ebp
	ret

EndProc Simulate_Far_Jmp



;==============================================================================
;==============================================================================
BeginDoc
;******************************************************************************
;
;   Simulate_Far_Ret
;
;   DESCRIPTION:
;	This procedure pops the top two words or dwords on the current VM's
;	stack into the Client's CS:(E)IP.
;
;			 +-------+ <--- Client's SS:(E)SP after simulation
;	Client_CS    <---|	 |
;			 |-------|
;	Client_(E)IP <---|	 |
;			 +-------+ <--- Client's current SS:(E)SP
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc


BeginProc Simulate_Far_Ret, High_Freq, Service

	push	eax
	push	ebx
	push	esi
	push	ebp
	Begin_Touch_1st_Meg

	mov	ebx, [Cur_VM_Handle]		; EBX = Handle of current VM
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame

	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT SFR_Protected_Mode

	movzx	ebx, [ebp.Client_SS]
	shl	ebx, 4
	movzx	esi, [ebp.Client_SP]
	movzx	eax, WORD PTR [ebx+esi]
	mov	[ebp.Client_EIP], eax
	add	si, 2
	mov	ax, WORD PTR [ebx+esi]
	add	si, 2
	jmp	SHORT SFR_Exit

SFR_Protected_Mode:
	push	fs
	mov	fs, [ebp.Client_SS]
	mov	esi, [ebp.Client_ESP]
	TestMem [ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT SFR_32_Bit_Call
	movzx	esi, si
	movzx	eax, WORD PTR fs:[esi]
	mov	[ebp.Client_EIP], eax
	mov	ax, WORD PTR fs:[esi+2]
	add	si, 4
	jmp	SHORT SFR_PM_Exit

SFR_32_Bit_Call:
	mov	ax, fs
	lsl	eax, eax
	cmp	eax, 0FFFFh
	ja	SHORT SFR_32Bit_Stack
	movzx	esi, si
SFR_32Bit_Stack:
	mov	eax, DWORD PTR fs:[esi]
	mov	[ebp.Client_EIP], eax
	mov	ax, WORD PTR fs:[esi+4]
	add	esi, 8

SFR_PM_Exit:
	pop	fs

SFR_Exit:
	End_Touch_1st_Meg
	mov	[ebp.Client_CS], ax
	mov	[ebp.Client_ESP], esi

	pop	ebp
	pop	esi
	pop	ebx
	pop	eax
	ret


EndProc Simulate_Far_Ret



BeginDoc
;******************************************************************************
;
;   Simulate_Far_Ret_N
;
;   DESCRIPTION:
;	This procedure pops the top two words or dwords on the current VM's
;	stack into the Client's CS:(E)IP and then subtracts EAX from the
;	VM's stack pointer.
;
;			 +-------+ <--- Client's SS:(E)SP after simulation
;			 |	 |
;			 |N BYTES|
;			 |	 |
;			 +-------+
;	Client_CS    <---|	 |
;			 |-------|
;	Client_(E)IP <---|	 |
;			 +-------+ <--- Client's current SS:(E)SP
;
;
;   ENTRY:
;	EAX = Number of bytes to pop after far ret
;
;   EXIT:
;	None
;
;   USES:
;	Client_CS, Client_EIP, Client_ESP, Flags
;
;==============================================================================
EndDoc

BeginProc Simulate_Far_Ret_N, Service

	VMMcall Simulate_Far_Ret
	push	ebp
	mov	ebp, [Cur_VM_Handle]
	mov	ebp, [ebp.CB_Client_Pointer]	; EBP -> Client frame
	add	[ebp.Client_ESP], eax
	pop	ebp
	ret

EndProc Simulate_Far_Ret_N



BeginDoc
;******************************************************************************
;
;   Call_When_VM_Ints_Enabled
;
;   DESCRIPTION:
;	If a VxD needs to be called when interrupts are enabled, it can use
;	this service to be notified when the VM enables interrupts.  If the
;	current VM's interrupts are already enabled when this service is
;	called, your call-back procedure will be called immediately.
;
;	It is usually more convienient to use the Call_Priority_VM_Event
;	service instead of calling this service directly.  However, this
;	service is faster.
;
;   ENTRY:
;	EDX = Reference data
;	ESI = Offset of procedure to call
;
;   EXIT:
;	None
;
;   USES:
;	Client_Flags, Flags
;
;   CALL-BACK:
;	EBX = Handle of current VM
;	EDX = Reference data passed to this service
;	EBP -> Client register structure
;	Called procedure may destroy EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;==============================================================================
EndDoc

BeginProc Call_When_VM_Ints_Enabled, High_Freq, Service

	pushad
	mov	ebx, [Cur_VM_Handle]		; Get cur VM handle in EBX
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame
	TestMem [ebp.Client_Flags], IF_Mask	; Q: Are ints enabled now?
	jz	SHORT CWIE_Disabled		;    N: Put VM into IOPL 0
	call	esi				;    Y: Call routine NOW!
	popad
	ret

CWIE_Disabled:
	inc	[ebx.CB_Int_Enable_Count]	; One more waiting on list
	mov	ecx, esi			; ECX = Call back addr
	mov	esi, [ebx.CB_Int_Enable_List]	; ESI = List of call-backs
	pushfd
	cli
	List_Alloc_And_Attach ebx, edi
	popfd
	mov	[eax.AE_Proc_Addr], ecx 	; Put proc address in node
	mov	[eax.AE_Ref_Data], edx		; Put ref data in node

;
;   This is valid for BOTH protected mode and V86 mode!
;
	and	[ebp.Client_Flags], NOT IOPL_Mask   ; Put VM in IOPL 0

CWIE_Exit:
	popad
	ret

EndProc Call_When_VM_Ints_Enabled


BeginDoc
;******************************************************************************
;
;   Enable_VM_Ints
;
;   DESCRIPTION:
;	This service will enable interrupts during VM execution for the
;	current virtual machine.  This has the same effect as the VM executing
;	an STI instruction.  This service allows events scheduled using
;	the Call_When_Ints_Enabled or Call_Proirity_VM_Event services to be
;	serviced.  Note, however, that they will NOT be serviced immediately.
;	They will be serviced at event time.  This means that VxDs calling
;	this service do not need to worry about the VM's state changing during
;	this call.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Enable_VM_Ints, High_Freq, Service

	push	ebx
	push	ebp
	mov	ebx, [Cur_VM_Handle]		; EBX = Cur_VM_Handle
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame
	bts	[ebp.Client_EFlags], IF_Bit	; Q: Already enabled?
	jc	SHORT EVI_Exit			;    Y: Do nothing
	pushad					;    N: Call anyone interested
	call	Schedule_Int_Enable_Events	;    Y: Call them later!
	popad
EVI_Exit:
	pop	ebp
	pop	ebx
	ret

EndProc Enable_VM_Ints


BeginDoc
;******************************************************************************
;
;   Disable_VM_Ints
;
;   DESCRIPTION:
;	This service will disable interrupts during VM execution for the
;	current virtual machine.  This has the same effect as the VM executing
;	a CLI instruction.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Disable_VM_Ints, High_Freq, Service

	push	ebp
	mov	ebp, [Cur_VM_Handle]		; EBP = Cur_VM_Handle
	mov	ebp, [ebp.CB_Client_Pointer]	; EBP -> Client frame
	and	[ebp.Client_Flags], NOT IF_Mask ; Reset interrupt flag
	pop	ebp
	ret

EndProc Disable_VM_Ints


;******************************************************************************
;
;   Schedule_Int_Enable_Events
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	Event scheduled
;
;   USES:
;	ESI, Flags
;
;==============================================================================

BeginProc Schedule_Int_Enable_Events

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp

	mov	esi, [ebp.Client_EFlags]
	TestReg esi, IF_Mask
	jz	SHORT Sched_IEE_Exit
	cmp	[ebx.CB_Int_Enable_Count], 0	; Q: Any events pending?
	jz	SHORT Sched_IEE_No_Events	;    N: Done
	bts	[ebx.CB_VMM_Flags], IE_Event_Sched_Bit
	jc	SHORT Sched_IEE_Reset_IOPL
	mov	esi, OFFSET32 Service_Int_Enable_Events
	VMMjmp	Schedule_VM_Event

Sched_IEE_Reset_IOPL:
Sched_IEE_No_Events:
	TestReg esi, VM_Mask
	jz	SHORT Sched_IEE_Exit
	or	esi, IOPL_Mask
	mov	[ebp.Client_EFlags], esi

Sched_IEE_Exit:
	ret

EndProc Schedule_Int_Enable_Events


;******************************************************************************
;
;   Service_Int_Enable_Events
;
;   DESCRIPTION:
;	This routine is jumped to by any of the VMIF routines that detects
;
;	As with all VMM services such as the time-out facility, this code
;	must be fully re-entrant and must take into account that it's
;	data structure may change when it provides the serivce of calling
;	individual virtual devices.
;
;	Each routine will be called with EBX = Cur_VM_Handle, EDX = Ref data
;	and EBP -> Client frame
;
;   ENTRY:
;	EBX = Current VM handle
;	EBP -> Client register structure
;
;   EXIT:
;	VM may be in IOPL3 if no events are pending else IOPL0
;
;   USES:
;	All regs and flags (VxD may trash any register)
;
;==============================================================================

BeginProc Service_Int_Enable_Events, High_Freq, PUBLIC

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp

	ClrFlag [ebx.CB_VMM_Flags], IE_Event_Sched

	cmp	[ebx.CB_Int_Enable_Count], 0	; Q: Any events pending?
	jnz	SHORT SIEE_Events_Pending	;    Y: Test flag

	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec ; Q: In protected mode?
	jnz	SHORT SIEE_Exit 		;	Y: Always in IOPL 0!

	SetFlag [ebp.Client_EFlags], IOPL_Mask	;    N: Set to IOPL 3
SIEE_Exit:					;	Done!
	ret

;
;   Call-back events are pending.  If interrupts are enabled then call
;   the first procedure on the list.
;
SIEE_Events_Pending:
	TestMem [ebp.Client_Flags], IF_Mask	; Q: Are interrupts enabled?
	jz	SHORT SIEE_Exit 		;    N: OOPS!  Get out.
						;    Y: Service events now
	dec	[ebx.CB_Int_Enable_Count]
	jz	SHORT SIEE_Last_Event
;
;   NOTE:  IT IS NOT SUFFICIENT TO JUST SIT IN A LOOP PROCESSING THESE EVENTS!
;	   The event procedure may do a nested execution and it will take a
;	   *LONG* time before it comes back.  We need to make sure that all
;	   events are processed by scheduling another event.
;
	SetFlag [ebx.CB_VMM_Flags], IE_Event_Sched
	mov	esi, OFFSET32 Service_Int_Enable_Events
	VMMcall Schedule_VM_Event
	jmp	SHORT SIEE_Process_Event_Now

;
;   This is the last event on the list.  If we are in V86 mode then we'll
;   set IOPL to 3.
;
SIEE_Last_Event:
	mov	esi, [ebp.Client_EFlags]
	TestReg esi, VM_Mask
	jz	SHORT SIEE_Process_Event_Now
	or	esi, IOPL_Mask
	mov	[ebp.Client_EFlags], esi

SIEE_Process_Event_Now:
	mov	esi, [ebx.CB_Int_Enable_List]
	cli
	List_Remove_1st_And_Dealloc ecx, edx
	mov	ecx, [eax.AE_Proc_Addr]
	mov	edx, [eax.AE_Ref_Data]
	sti
	CallRet ecx

EndProc Service_Int_Enable_Events


;******************************************************************************
;	  V 8 6   I N S T R U C T I O N   E M U L A T I O N   C O D E
;******************************************************************************

IFDEF DEBUG

PUBLIC CLI_Trace_Table
PUBLIC STI_Trace_Table
CLI_Trace_Table dd  200 dup (0)
CLI_Table_Bogus_End dq 0

STI_Trace_Table dd  200 dup (0)
STI_Table_Bogus_End dq 0

ENDIF


;******************************************************************************
;
;   Emulate_CLI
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

BeginProc Emulate_CLI

IFDEF DEBUG
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT Ecli_From_V86

	pushad
	mov	cx, [ebp.Client_CS]
	shl	ecx, 16
	mov	cx, [ebp.Client_IP]

	mov	esi, OFFSET32 CLI_Trace_Table
	cld
Ecli_Do_Again:
	cmp	esi, OFFSET32 CLI_Table_Bogus_End
	jae	SHORT Ecli_Skip_It
	lodsd
	test	eax, eax
	jz	SHORT Ecli_Found_Pos
	cmp	eax, ecx
	je	SHORT Ecli_Found_Pos
	add	esi, 4
	jmp	Ecli_Do_Again

Ecli_Found_Pos:
	mov	DWORD PTR [esi-4], ecx
	inc	DWORD PTR [esi]
Ecli_Skip_It:
	popad

Ecli_From_V86:
ENDIF

	inc	[ebp.Client_EIP]		; Inc client's IP past CLI
	ClrFlag [ebp.Client_EFlags], IF_Mask	; Disable interrupts

	ret

EndProc Emulate_CLI


;******************************************************************************
;
;   Emulate_STI
;
;   DESCRIPTION:
;	Emulate the VM STI instruction.
;
;   ENTRY:
;	EBX = Current VM Handle
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	All registers, Client_EIP, Client_Flags, Flags
;
;==============================================================================

BeginProc Emulate_STI

IFDEF DEBUG
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT Esti_From_V86

	pushad
	mov	cx, [ebp.Client_CS]
	shl	ecx, 16
	mov	cx, [ebp.Client_IP]

	mov	esi, OFFSET32 sti_Trace_Table
	cld
Esti_Do_Again:
	cmp	esi, OFFSET32 STI_Table_Bogus_End
	jae	SHORT Esti_Skip_It
	lodsd
	test	eax, eax
	jz	SHORT Esti_Found_Pos
	cmp	eax, ecx
	je	SHORT Esti_Found_Pos
	add	esi, 4
	jmp	Esti_Do_Again

Esti_Found_Pos:
	mov	DWORD PTR [esi-4], ecx
	inc	DWORD PTR [esi]
Esti_Skip_It:
	popad

Esti_From_V86:
ENDIF

	inc	[ebp.Client_EIP]		; Inc client's IP past STI
	bts	[ebp.Client_EFlags], IF_Bit	; Enable interrupts
	jnc	Service_Int_Enable_Events	; If it was off then tell VxDs
	ret					; else just return (still on)

EndProc Emulate_STI


;******************************************************************************
;	    I N S T R U C T I O N   E M U L A T I O N	C O D E
;******************************************************************************

;
;   The following emulation procedures will only be called from V86 GP faults
;   when the VM is running in IOPL 0.
;
;   WARNING!  DANGER!  This code assumes that the high word of ESP is ZERO
;   while running in V86 mode!	It is.	However, do NOT make the same
;   assumption about 16-bit protected mode or you will die!
;

;******************************************************************************
;
;   Emulate_PUSHF
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM Handle
;	EDI = Opcode prefix flags (low byte garbage)
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Emulate_PUSHF

	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	Invalid_GP_Fault

	inc	[ebp.Client_EIP]		; Inc client's IP past PUSHF
;
;   Adjust client's SP to make room for the flags he's trying to push
;
	mov	cx, 2				; 1 word flags default
	TestReg edi, Op_Size_Prefix		; Q: Operand size override ?
	jz	SHORT EPF_ESP_Adjust		;    N: 1 word push
	mov	cx, 4				 ;    Y: EFLAGS (2 words)
EPF_ESP_Adjust:
	sub	[ebp.Client_SP], cx		; Adjust client's SP
	movzx	esi, [ebp.Client_SS]		; ESI = Client's SS
	shl	esi, 4				; Adjust for segment
	add	esi, [ebp.Client_ESP]		; DS:ESI -> Client's stack
;
;   Move the Flags from the IRET frame to the client's stack frame
;
	mov	ecx, [ebp.Client_EFlags]	; ECX = Client's flags
	and	ecx, NOT (VM_Mask OR RF_Mask)	; mask off VM bit and RF bit???
	Begin_Touch_1st_Meg
	TestReg edi, Op_Size_Prefix		; Q: Operand size override ?
	jnz	SHORT EPF_EFlags		;    Y: Put dword on stack
	mov	[esi], cx			;    N: Low word to stack
	End_Touch_1st_Meg
	ret

EPF_EFlags:
	mov	[esi], ecx			; Push EFlags
	End_Touch_1st_Meg
	ret

EndProc Emulate_PUSHF



;******************************************************************************
;
;   Emulate_POPF
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;	EAX, ECX, ESI
;
;==============================================================================

BeginProc Emulate_POPF

	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	Invalid_GP_Fault

	inc	[ebp.Client_EIP]		; Inc client's IP past PUSHF
;
; Adjust client's SP for the flags he is popping
;
	mov	cx, 2				; 1 word flags default
	TestReg edi, Op_Size_Prefix		; Q: operand size override ?
	jz	SHORT EPPF_ESP_Adjust		;    N: 1 word pop
	add	cx, 2				;    Y: EFLAGS (2 words)
EPPF_ESP_Adjust:
	movzx	esi, [ebp.Client_SS]		; ESI = Client's SS
	shl	esi, 4				; Adjust for segment
	add	esi, [ebp.Client_ESP]		; DS:ESI -> Client's stack
;
; Move the Flags from the client's stack frame to the IRET frame
;
	Begin_Touch_1st_Meg
	movzx	eax, WORD PTR [esi]		; Get flags from client's stack
	End_Touch_1st_Meg

	add	[ebp.Client_SP], cx		; Adjust client's SP

	and	eax, NOT POPF_OFF		; Turn these off for VM
	or	eax, POPF_ON			; Turn these on for VM
	mov	[ebp.Client_EFlags], eax	; Change the client's flags
	CallRet Service_Int_Enable_Events

EndProc Emulate_POPF


;******************************************************************************
;
;   Emulate_IRET
;
;   DESCRIPTION:
;	This routine emulates the IRET instruction.
;
;       +-------+ <------- Client's SS:SP after emulation
;	| Flags |  +4	
;	|-------|
;	|  CS   |  +2
;	|-------|
;	|  IP   |  +0
;	+-------+ <-------- Client's current SS:SP
;
;   NOTES:
;	This procedure calls SCHEDULE int enable events since it can be
;	called from the Simulate_IRET service.	If a VxD calls Simulate_IRET
;	it does not expect int enable services to be called (since they
;	may change the execution mode/stack).  Also, since this emulation
;	code is executed infrequently, it is not really a performance hit
;	to schedule an event event when the VM executed the iret.
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Emulate_IRET, High_Freq

	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	Invalid_GP_Fault

;
; Get pointer to client's SS:SP
;
	movzx	esi, [ebp.Client_SS]		; Client's SS
	shl	esi, 4				; Adjust for virt segment
	mov	eax, [ebp.Client_ESP]		; ESI+EAX -> Client's stack

;
; Check for 32 bit IRET
;
	TestReg edi, Op_Size_Prefix		; Q: Operand size override?
	jnz	SHORT EmIRET_Use32		;    Y: IRETD!
						;    N: 16 bit IRET

EmIRET_Use16:
;
; Move Flags, CS, and IP from client stack frame
;
	Begin_Touch_1st_Meg
	mov	cx, [esi+eax]			; Client's IP
	mov	[ebp.Client_IP], cx		; To low word of EIP
	add	ax, 2				; Increment stack ptr
	mov	cx, [esi+eax]			; Client's CS
	mov	[ebp.Client_CS], cx		; Fill in CS
	add	ax, 2				; Increment stack pointer
	movzx	ecx, WORD PTR [esi+eax] 	; Client's flags
	End_Touch_1st_Meg
	and	ecx, NOT POPF_OFF		; Turn these off for VM
	or	ecx, POPF_ON			; Turn these on for VM
	mov	[ebp.Client_EFlags], ecx	; Fiddle with flags
	add	[ebp.Client_SP], 3*2		; Adjust client's SP
	jmp	Schedule_Int_Enable_Events	; SCHEDULE IE EVENTS! (See note)

;
; Very strange!  This VM did an IRETD!
;
EmIRET_Use32:
;
; Move EFlags, CS, and EIP from client stack frame
;

	Begin_Touch_1st_Meg
	mov	ecx, DWORD PTR [esi+eax]	; Get the EIP from stack
	mov	[ebp.Client_EIP], ecx		; Set this guy's EIP
	add	ax, 4				; Increment stack pointer
	mov	ecx, [esi+eax]			; Get CS from stack
	mov	[ebp.Client_CS], cx		; Fill in CS
	add	ax, 4				; Increment stack pointer
	mov	ecx, [esi+eax]			; Client's flags
	End_Touch_1st_Meg
	and	ecx, NOT POPF_OFF		; Turn these off for VM
	or	ecx, POPF_ON			; Turn these on for VM
	mov	[ebp.Client_EFlags], ecx	; Fiddle with flags
	add	[ebp.Client_SP], 3*4		; Adjust for dwords
	jmp	Schedule_Int_Enable_Events	; SCHEDULE IE EVENTS! (See note)

EndProc Emulate_IRET


;******************************************************************************
;		      D E B U G G I N G   C O D E
;******************************************************************************

IFDEF DEBUG

;******************************************************************************
;
;   Debug_V86_Int_Info, Debug_PM_Int_Info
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

BeginProc Dump_V86_Int_Info, PUBLIC

	xor	ebp, ebp
	xor	esi, esi
	jmp	SHORT Debug_Dump_Int_Info

EndProc Dump_V86_Int_Info

;------------------------------------------------------------------------------

BeginProc Dump_PM_Int_Info, PUBLIC

	xor	ebp, ebp

	Trace_Out "Log of CLIs from protected mode:", No_EOL
	call	DDII_New_Line

	mov	esi, OFFSET32 CLI_Trace_Table
	call	Dump_CLI_STI_Trace

	call	DDII_New_Line
	call	DDII_New_Line

	Trace_Out "Log of STIs from protected mode:", No_EOL
	call	DDII_New_Line

	mov	esi, OFFSET32 STI_Trace_Table
	call	Dump_CLI_STI_Trace

	call	DDII_New_Line
	call	DDII_New_Line

	mov	esi, [Cur_VM_Handle]
	mov	esi, [esi.CB_PM_Int_Vectors]
	test	esi, esi
	jnz	SHORT Debug_Dump_Int_Info
	mov	esi, OFFSET32 Def_PM_Int_Vector
	Assumes_Fall_Through Debug_Dump_Int_Info

EndProc Dump_PM_Int_Info

;==============================================================================

BeginProc Debug_Dump_Int_Info

	xor	eax, eax

DDII_Next_Int:
	test	esi, esi
	jz	SHORT DDII_Dump_V86

;
;   Dump PM interrupt information
;
	mov	ebx, [eax*8][esi.PMint_EIP]
	movzx	ecx, [eax*8][esi.PMint_CS]

	mov	edx, PM_Int_Count[eax*4]
	Trace_Out "#AL  #CX:#EBX  #EDX  ", NO_EOL
	cmp	cx, PM_Call_Back_CS
	jne	SHORT DDI_Not_Break_Point
	cmp	ebx, 100h*2
	jb	DDII_Int_Done
	EXTRN	Debug_Get_PM_BP_Info:NEAR
	pushad
	call	Debug_Get_PM_BP_Info
	Trace_Out "?ESI", No_EOL
	popad
	jmp	DDII_Int_Done
DDI_Not_Break_Point:
	Trace_Out "?CX:EBX", No_EOL
	jmp	SHORT DDII_Int_Done


;
;   Dump V86 interrupt information
;
DDII_Dump_V86:
	Begin_Touch_1st_Meg
	mov	ecx, DWORD PTR [esi][eax*4]
	End_Touch_1st_Meg
	mov	ebx, ecx
	shr	ecx, 10h
	mov	edx, V86_Int_Count[eax*4]
	Trace_Out "#AL  #CX:#BX  #EDX  ", NO_EOL

	xor	ecx, ecx
	mov	ebx, DWORD PTR V86_Int_Table[eax*4]
	cmp	ebx, OFFSET32 Emulate_V86_Int
	je	SHORT DDII_Int_Done
DDII_Next_Hook:
	mov	edx, [ebx.SIN_Call_Offset]
	lea	edi, [ebx.SIN_Call_Offset+4]
	add	edx, edi
	jecxz	SHORT DDII_Print_Proc
	call	DDII_New_Line
	jc	SHORT DDII_Exit
	Trace_Out "                         ", NO_EOL
DDII_Print_Proc:
	inc	ecx
	Trace_Out "?EDX", No_EOL
	lea	edi, [ebx.SIN_Next_Hook+4]
	mov	ebx, [ebx.SIN_Next_Hook]
	add	ebx, edi
	cmp	ebx, OFFSET32 Emulate_V86_Int
	jne	DDII_Next_Hook

DDII_Int_Done:
	call	DDII_New_Line
	jc	SHORT DDII_Exit
	inc	eax
	cmp	eax, 0FFh
	jbe	DDII_Next_Int

	Trace_Out "DONE.  Press any key to continue...", No_EOL
	VMMcall In_Debug_Chr
	Trace_Out " "

DDII_Exit:
	ret


EndProc Debug_Dump_Int_Info

;******************************************************************************
;
;   Dump_CLI_STI_Trace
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

BeginProc Dump_CLI_STI_Trace

	pushad
DCST_Loop:
	mov	ecx, DWORD PTR [esi]
	jecxz	DCST_Exit
	mov	eax, DWORD PTR [esi+4]
	mov	bx, cx
	shr	ecx, 16
	Trace_Out "#CX:#BX   #EAX", NO_EOL
	add	esi, 8
	call	DDII_New_Line
	jmp	DCST_Loop
DCST_Exit:
	popad
	ret

EndProc Dump_CLI_STI_Trace



;------------------------------------------------------------------------------

BeginProc DDII_New_Line

	Trace_Out " "
	inc	ebp
	cmp	ebp, 20
	jb	SHORT DDII_NL_Exit
	Trace_Out " "
	Trace_Out "Press any key to continue, [ESC] to exit...", No_EOL
	push	eax
	VMMcall In_Debug_Chr
	pop	eax
	Trace_Out " "
	jnz	SHORT DDII_NL_Continue
	stc
	ret

DDII_NL_Continue:
	Trace_Out " "
	xor	ebp, ebp
DDII_NL_Exit:
	clc
	ret

EndProc DDII_New_Line



;******************************************************************************
;
;   Reset_Sim_Int_Profile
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

BeginProc Reset_Sim_Int_Profile

	Trace_Out "Are you sure you want to reset the simulated interrupt profile counts (Y/N)? ", NO_EOL
	EXTRN	Debug_Confirm:NEAR
	call	Debug_Confirm
	jc	SHORT RSIP_Exit

	xor	eax, eax
.ERRNZ (PM_Int_Count - V86_Int_Count) - (256*4)
	mov	edi, OFFSET32 V86_Int_Count
	mov	ecx, 200h
	cld
	rep stosd

.ERRNZ (STI_Trace_Table - CLI_Trace_Table) - (200*4+8)
	mov	edi, OFFSET32 CLI_Trace_Table
	mov	ecx, 400+4
	rep stosd

RSIP_Exit:
	ret


EndProc Reset_Sim_Int_Profile



ENDIF

VMM_CODE_ENDS

	END
