PAGE 58,132
;******************************************************************************
TITLE GPFAULT.ASM - General Protection Fault Handler
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1990
;
;   Title:	GPFAULT.ASM - General Protection Fault Handler
;
;   Version:	3.00
;
;   Date:	03-Aug-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   03-Aug-1989 RAL Rewrite from InstEmul
;   25-Aug-1989 RAL Chains properly if can not handle GP fault
;   21-Aug-1990 AC  HLTs will not lead to Transfer_Space_Fault
;   29-Oct-1991 RAL Skip over mov to and from CR0, CR2 and CR3
;
;==============================================================================

	.386p

;******************************************************************************
;		    P U B L I C   D E C L A R A T I O N S
;******************************************************************************

;******************************************************************************
;			 I N C L U D E	 F I L E S
;******************************************************************************

	.XLIST
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE OptTest.Inc
	.LIST

;******************************************************************************
;			E X T E R N A L   R E F E R E N C E S
;******************************************************************************

VMM_CODE_SEG

EXTRN	Emulate_V86_INTnn:NEAR		; VMINT.ASM
EXTRN	Emulate_V86_INT3:NEAR		; VMINT.ASM
EXTRN	Emulate_V86_INTO:NEAR		; VMINT.ASM
EXTRN	Emulate_PM_INTnn:NEAR		; VMINT.ASM
EXTRN	Emulate_PM_INT3:NEAR		; VMINT.ASM
EXTRN	Emulate_PM_INTO:NEAR		; VMINT.ASM
EXTRN	Emulate_STI:NEAR		; VMINT.ASM
EXTRN	Emulate_CLI:NEAR		; VMINT.ASM
EXTRN	Emulate_PUSHF:NEAR		; VMINT.ASM
EXTRN	Emulate_POPF:NEAR		; VMINT.ASM
EXTRN	Emulate_IRET:NEAR		; VMINT.ASM
EXTRN	Emulate_INB:NEAR		; VMIO.ASM
EXTRN	Emulate_INW:NEAR		; VMIO.ASM
EXTRN	Emulate_INBimm:NEAR		; VMIO.ASM
EXTRN	Emulate_INWimm:NEAR		; VMIO.ASM
EXTRN	Emulate_OUTB:NEAR		; VMIO.ASM
EXTRN	Emulate_OUTW:NEAR		; VMIO.ASM
EXTRN	Emulate_OUTBimm:NEAR		; VMIO.ASM
EXTRN	Emulate_OUTWimm:NEAR		; VMIO.ASM
EXTRN	Emulate_INSB:NEAR		; VMIO.ASM
EXTRN	Emulate_INSW:NEAR		; VMIO.ASM
EXTRN	Emulate_OUTSB:NEAR		; VMIO.ASM
EXTRN	Emulate_OUTSW:NEAR		; VMIO.ASM

VMM_CODE_ENDS


;------------------------------------------------------------------------------

VMM_DATA_SEG

EXTRN	Loadall_Error_Msg:BYTE		; VMMMSG.ASM

EXTRN	V86_GP_Fault_Chain:DWORD	; VMTRAP.ASM
EXTRN	PM_GP_Fault_Chain:DWORD 	; VMTRAP.ASM

VMM_DATA_ENDS


;******************************************************************************
;			L O C A L   D A T A  A R E A
;******************************************************************************

VMM_DATA_SEG

IFDEF DEBUG
Extrn	Inv_Trapped_Faults:dword
ENDIF

;
;   Call table for instruction emulation
;
ALIGN 4
GP_Dispatch_Table LABEL DWORD
	dd	OFFSET32 Invalid_GP_Fault	; 00
	dd	OFFSET32 Invalid_GP_Fault	; 01
	dd	OFFSET32 Invalid_GP_Fault	; 02
	dd	OFFSET32 Invalid_GP_Fault	; 03
	dd	OFFSET32 Invalid_GP_Fault	; 04
	dd	OFFSET32 Invalid_GP_Fault	; 05
	dd	OFFSET32 Invalid_GP_Fault	; 06
	dd	OFFSET32 Invalid_GP_Fault	; 07
	dd	OFFSET32 Invalid_GP_Fault	; 08
	dd	OFFSET32 Invalid_GP_Fault	; 09
	dd	OFFSET32 Invalid_GP_Fault	; 0A
	dd	OFFSET32 Invalid_GP_Fault	; 0B
	dd	OFFSET32 Invalid_GP_Fault	; 0C
	dd	OFFSET32 Invalid_GP_Fault	; 0D
	dd	OFFSET32 Invalid_GP_Fault	; 0E
	dd	OFFSET32 Two_Byte_Opcode_Prefix ; 0F - Prefix for 2 byte instrs
	dd	OFFSET32 Invalid_GP_Fault	; 10
	dd	OFFSET32 Invalid_GP_Fault	; 11
	dd	OFFSET32 Invalid_GP_Fault	; 12
	dd	OFFSET32 Invalid_GP_Fault	; 13
	dd	OFFSET32 Invalid_GP_Fault	; 14
	dd	OFFSET32 Invalid_GP_Fault	; 15
	dd	OFFSET32 Invalid_GP_Fault	; 16
	dd	OFFSET32 Invalid_GP_Fault	; 17
	dd	OFFSET32 Invalid_GP_Fault	; 18
	dd	OFFSET32 Invalid_GP_Fault	; 19
	dd	OFFSET32 Invalid_GP_Fault	; 1A
	dd	OFFSET32 Invalid_GP_Fault	; 1B
	dd	OFFSET32 Invalid_GP_Fault	; 1C
	dd	OFFSET32 Invalid_GP_Fault	; 1D
	dd	OFFSET32 Invalid_GP_Fault	; 1E
	dd	OFFSET32 Invalid_GP_Fault	; 1F
	dd	OFFSET32 Invalid_GP_Fault	; 20
	dd	OFFSET32 Invalid_GP_Fault	; 21
	dd	OFFSET32 Invalid_GP_Fault	; 22
	dd	OFFSET32 Invalid_GP_Fault	; 23
	dd	OFFSET32 Invalid_GP_Fault	; 24
	dd	OFFSET32 Invalid_GP_Fault	; 25
	dd	OFFSET32 ES_Override		; 26 - ES Override
	dd	OFFSET32 Invalid_GP_Fault	; 27
	dd	OFFSET32 Invalid_GP_Fault	; 28
	dd	OFFSET32 Invalid_GP_Fault	; 29
	dd	OFFSET32 Invalid_GP_Fault	; 2A
	dd	OFFSET32 Invalid_GP_Fault	; 2B
	dd	OFFSET32 Invalid_GP_Fault	; 2C
	dd	OFFSET32 Invalid_GP_Fault	; 2D
	dd	OFFSET32 CS_Override		; 2E - CS Override
	dd	OFFSET32 Invalid_GP_Fault	; 2F
	dd	OFFSET32 Invalid_GP_Fault	; 30
	dd	OFFSET32 Invalid_GP_Fault	; 31
	dd	OFFSET32 Invalid_GP_Fault	; 32
	dd	OFFSET32 Invalid_GP_Fault	; 33
	dd	OFFSET32 Invalid_GP_Fault	; 34
	dd	OFFSET32 Invalid_GP_Fault	; 35
	dd	OFFSET32 SS_Override		; 36 - SS Override
	dd	OFFSET32 Invalid_GP_Fault	; 37
	dd	OFFSET32 Invalid_GP_Fault	; 38
	dd	OFFSET32 Invalid_GP_Fault	; 39
	dd	OFFSET32 Invalid_GP_Fault	; 3A
	dd	OFFSET32 Invalid_GP_Fault	; 3B
	dd	OFFSET32 Invalid_GP_Fault	; 3C
	dd	OFFSET32 Invalid_GP_Fault	; 3D
	dd	OFFSET32 DS_Override		; 3E - DS Override
	dd	OFFSET32 Invalid_GP_Fault	; 3F
	dd	OFFSET32 Invalid_GP_Fault	; 40
	dd	OFFSET32 Invalid_GP_Fault	; 41
	dd	OFFSET32 Invalid_GP_Fault	; 42
	dd	OFFSET32 Invalid_GP_Fault	; 43
	dd	OFFSET32 Invalid_GP_Fault	; 44
	dd	OFFSET32 Invalid_GP_Fault	; 45
	dd	OFFSET32 Invalid_GP_Fault	; 46
	dd	OFFSET32 Invalid_GP_Fault	; 47
	dd	OFFSET32 Invalid_GP_Fault	; 48
	dd	OFFSET32 Invalid_GP_Fault	; 49
	dd	OFFSET32 Invalid_GP_Fault	; 4A
	dd	OFFSET32 Invalid_GP_Fault	; 4B
	dd	OFFSET32 Invalid_GP_Fault	; 4C
	dd	OFFSET32 Invalid_GP_Fault	; 4D
	dd	OFFSET32 Invalid_GP_Fault	; 4E
	dd	OFFSET32 Invalid_GP_Fault	; 4F
	dd	OFFSET32 Invalid_GP_Fault	; 50
	dd	OFFSET32 Invalid_GP_Fault	; 51
	dd	OFFSET32 Invalid_GP_Fault	; 52
	dd	OFFSET32 Invalid_GP_Fault	; 53
	dd	OFFSET32 Invalid_GP_Fault	; 54
	dd	OFFSET32 Invalid_GP_Fault	; 55
	dd	OFFSET32 Invalid_GP_Fault	; 56
	dd	OFFSET32 Invalid_GP_Fault	; 57
	dd	OFFSET32 Invalid_GP_Fault	; 58
	dd	OFFSET32 Invalid_GP_Fault	; 59
	dd	OFFSET32 Invalid_GP_Fault	; 5A
	dd	OFFSET32 Invalid_GP_Fault	; 5B
	dd	OFFSET32 Invalid_GP_Fault	; 5C
	dd	OFFSET32 Invalid_GP_Fault	; 5D
	dd	OFFSET32 Invalid_GP_Fault	; 5E
	dd	OFFSET32 Invalid_GP_Fault	; 5F
	dd	OFFSET32 Invalid_GP_Fault	; 60
	dd	OFFSET32 Invalid_GP_Fault	; 61
	dd	OFFSET32 Invalid_GP_Fault	; 62
	dd	OFFSET32 Invalid_GP_Fault	; 63
	dd	OFFSET32 FS_Override		; 64 - FS override
	dd	OFFSET32 GS_Override		; 65 - GS override
	dd	OFFSET32 OP_Size_Override	; 66 - Operand size override
	dd	OFFSET32 Addr_Size_Override	; 67 - Address size override
	dd	OFFSET32 Invalid_GP_Fault	; 68
	dd	OFFSET32 Invalid_GP_Fault	; 69
	dd	OFFSET32 Invalid_GP_Fault	; 6A
	dd	OFFSET32 Invalid_GP_Fault	; 6B
	dd	OFFSET32 Emulate_INSB		; 6C - INSB
	dd	OFFSET32 Emulate_INSW		; 6D - INSW
	dd	OFFSET32 Emulate_OUTSB		; 6E - OUTSB
	dd	OFFSET32 Emulate_OUTSW		; 6F - OUTSW
	dd	OFFSET32 Invalid_GP_Fault	; 70
	dd	OFFSET32 Invalid_GP_Fault	; 71
	dd	OFFSET32 Invalid_GP_Fault	; 72
	dd	OFFSET32 Invalid_GP_Fault	; 73
	dd	OFFSET32 Invalid_GP_Fault	; 74
	dd	OFFSET32 Invalid_GP_Fault	; 75
	dd	OFFSET32 Invalid_GP_Fault	; 76
	dd	OFFSET32 Invalid_GP_Fault	; 77
	dd	OFFSET32 Invalid_GP_Fault	; 78
	dd	OFFSET32 Invalid_GP_Fault	; 79
	dd	OFFSET32 Invalid_GP_Fault	; 7A
	dd	OFFSET32 Invalid_GP_Fault	; 7B
	dd	OFFSET32 Invalid_GP_Fault	; 7C
	dd	OFFSET32 Invalid_GP_Fault	; 7D
	dd	OFFSET32 Invalid_GP_Fault	; 7E
	dd	OFFSET32 Invalid_GP_Fault	; 7F
	dd	OFFSET32 Invalid_GP_Fault	; 80
	dd	OFFSET32 Invalid_GP_Fault	; 81
	dd	OFFSET32 Invalid_GP_Fault	; 82
	dd	OFFSET32 Invalid_GP_Fault	; 83
	dd	OFFSET32 Invalid_GP_Fault	; 84
	dd	OFFSET32 Invalid_GP_Fault	; 85
	dd	OFFSET32 Invalid_GP_Fault	; 86
	dd	OFFSET32 Invalid_GP_Fault	; 87
	dd	OFFSET32 Invalid_GP_Fault	; 88
	dd	OFFSET32 Invalid_GP_Fault	; 89
	dd	OFFSET32 Invalid_GP_Fault	; 8A
	dd	OFFSET32 Invalid_GP_Fault	; 8B
	dd	OFFSET32 Invalid_GP_Fault	; 8C
	dd	OFFSET32 Invalid_GP_Fault	; 8D
	dd	OFFSET32 Invalid_GP_Fault	; 8E
	dd	OFFSET32 Invalid_GP_Fault	; 8F
	dd	OFFSET32 Invalid_GP_Fault	; 90
	dd	OFFSET32 Invalid_GP_Fault	; 91
	dd	OFFSET32 Invalid_GP_Fault	; 92
	dd	OFFSET32 Invalid_GP_Fault	; 93
	dd	OFFSET32 Invalid_GP_Fault	; 94
	dd	OFFSET32 Invalid_GP_Fault	; 95
	dd	OFFSET32 Invalid_GP_Fault	; 96
	dd	OFFSET32 Invalid_GP_Fault	; 97
	dd	OFFSET32 Invalid_GP_Fault	; 98
	dd	OFFSET32 Invalid_GP_Fault	; 99
	dd	OFFSET32 Invalid_GP_Fault	; 9A
	dd	OFFSET32 Invalid_GP_Fault	; 9B
	dd	OFFSET32 Emulate_PUSHF		; 9C - PUSHF (for IOPL=0 only)
	dd	OFFSET32 Emulate_POPF		; 9D - POPF (for IOPL=0 only)
	dd	OFFSET32 Invalid_GP_Fault	; 9E
	dd	OFFSET32 Invalid_GP_Fault	; 9F
	dd	OFFSET32 Invalid_GP_Fault	; A0
	dd	OFFSET32 Invalid_GP_Fault	; A1
	dd	OFFSET32 Invalid_GP_Fault	; A2
	dd	OFFSET32 Invalid_GP_Fault	; A3
	dd	OFFSET32 Invalid_GP_Fault	; A4
	dd	OFFSET32 Invalid_GP_Fault	; A5
	dd	OFFSET32 Invalid_GP_Fault	; A6
	dd	OFFSET32 Invalid_GP_Fault	; A7
	dd	OFFSET32 Invalid_GP_Fault	; A8
	dd	OFFSET32 Invalid_GP_Fault	; A9
	dd	OFFSET32 Invalid_GP_Fault	; AA
	dd	OFFSET32 Invalid_GP_Fault	; AB
	dd	OFFSET32 Invalid_GP_Fault	; AC
	dd	OFFSET32 Invalid_GP_Fault	; AD
	dd	OFFSET32 Invalid_GP_Fault	; AE
	dd	OFFSET32 Invalid_GP_Fault	; AF
	dd	OFFSET32 Invalid_GP_Fault	; B0
	dd	OFFSET32 Invalid_GP_Fault	; B1
	dd	OFFSET32 Invalid_GP_Fault	; B2
	dd	OFFSET32 Invalid_GP_Fault	; B3
	dd	OFFSET32 Invalid_GP_Fault	; B4
	dd	OFFSET32 Invalid_GP_Fault	; B5
	dd	OFFSET32 Invalid_GP_Fault	; B6
	dd	OFFSET32 Invalid_GP_Fault	; B7
	dd	OFFSET32 Invalid_GP_Fault	; B8
	dd	OFFSET32 Invalid_GP_Fault	; B9
	dd	OFFSET32 Invalid_GP_Fault	; BA
	dd	OFFSET32 Invalid_GP_Fault	; BB
	dd	OFFSET32 Invalid_GP_Fault	; BC
	dd	OFFSET32 Invalid_GP_Fault	; BD
	dd	OFFSET32 Invalid_GP_Fault	; BE
	dd	OFFSET32 Invalid_GP_Fault	; BF
	dd	OFFSET32 Invalid_GP_Fault	; C0
	dd	OFFSET32 Invalid_GP_Fault	; C1
	dd	OFFSET32 Invalid_GP_Fault	; C2
	dd	OFFSET32 Invalid_GP_Fault	; C3
	dd	OFFSET32 Invalid_GP_Fault	; C4
	dd	OFFSET32 Invalid_GP_Fault	; C5
	dd	OFFSET32 Invalid_GP_Fault	; C6
	dd	OFFSET32 Invalid_GP_Fault	; C7
	dd	OFFSET32 Invalid_GP_Fault	; C8
	dd	OFFSET32 Invalid_GP_Fault	; C9
	dd	OFFSET32 Invalid_GP_Fault	; CA
	dd	OFFSET32 Invalid_GP_Fault	; CB
	dd	OFFSET32 Emulate_V86_INT3	; CC - INT 3
	dd	OFFSET32 Emulate_V86_INTnn	; CD - INT nn
	dd	OFFSET32 Emulate_V86_INTO	; CE - INTO
	dd	OFFSET32 Emulate_IRET		; CF - IRET (V86, IOPL=0 only)
	dd	OFFSET32 Invalid_GP_Fault	; D0
	dd	OFFSET32 Invalid_GP_Fault	; D1
	dd	OFFSET32 Invalid_GP_Fault	; D2
	dd	OFFSET32 Invalid_GP_Fault	; D3
	dd	OFFSET32 Invalid_GP_Fault	; D4
	dd	OFFSET32 Invalid_GP_Fault	; D5
	dd	OFFSET32 Invalid_GP_Fault	; D6
	dd	OFFSET32 Invalid_GP_Fault	; D7
	dd	OFFSET32 Invalid_GP_Fault	; D8
	dd	OFFSET32 Invalid_GP_Fault	; D9
	dd	OFFSET32 Invalid_GP_Fault	; DA
	dd	OFFSET32 Invalid_GP_Fault	; DB
	dd	OFFSET32 Invalid_GP_Fault	; DC
	dd	OFFSET32 Invalid_GP_Fault	; DD
	dd	OFFSET32 Invalid_GP_Fault	; DE
	dd	OFFSET32 Invalid_GP_Fault	; DF
	dd	OFFSET32 Invalid_GP_Fault	; E0
	dd	OFFSET32 Invalid_GP_Fault	; E1
	dd	OFFSET32 Invalid_GP_Fault	; E2
	dd	OFFSET32 Invalid_GP_Fault	; E3
	dd	OFFSET32 Emulate_INBimm 	; E4 - IN AL,imm8
	dd	OFFSET32 Emulate_INWimm 	; E5 - IN AX/EAX,imm8
	dd	OFFSET32 Emulate_OUTBimm	; E6 - OUT imm8,AL
	dd	OFFSET32 Emulate_OUTWimm	; E7 - OUT imm8,AX/EAX
	dd	OFFSET32 Invalid_GP_Fault	; E8
	dd	OFFSET32 Invalid_GP_Fault	; E9
	dd	OFFSET32 Invalid_GP_Fault	; EA
	dd	OFFSET32 Invalid_GP_Fault	; EB
	dd	OFFSET32 Emulate_INB		; EC - IN AL,DX
	dd	OFFSET32 Emulate_INW		; ED - IN AX/EAX,DX
	dd	OFFSET32 Emulate_OUTB		; EE - OUT DX,AL
	dd	OFFSET32 Emulate_OUTW		; EF - OUT DX,AX/EAX
	dd	OFFSET32 LOCK_Override		; F0 - LOCK
	dd	OFFSET32 Invalid_GP_Fault	; F1
	dd	OFFSET32 REPNE_Override 	; F2 - REPNE
	dd	OFFSET32 REP_Override		; F3 - REP/REPE
	dd	OFFSET32 Emulate_HLT		; F4 - HLT
	dd	OFFSET32 Invalid_GP_Fault	; F5
	dd	OFFSET32 Invalid_GP_Fault	; F6
	dd	OFFSET32 Invalid_GP_Fault	; F7
	dd	OFFSET32 Invalid_GP_Fault	; F8
	dd	OFFSET32 Invalid_GP_Fault	; F9
	dd	OFFSET32 Emulate_CLI		; FA - CLI
	dd	OFFSET32 Emulate_STI		; FB - STI
	dd	OFFSET32 Invalid_GP_Fault	; FC
	dd	OFFSET32 Invalid_GP_Fault	; FD
	dd	OFFSET32 Invalid_GP_Fault	; FE
	dd	OFFSET32 Invalid_GP_Fault	; FF


;
;   Table used for dispatching protected mode interrupts.  All other GP faults
;   from protected mode will go through the standard GP_Dispatch_Table
;
ALIGN 4
PM_Int_Em_Dispatch LABEL DWORD
	dd	OFFSET32 Emulate_PM_INT3	; CC - INT 3
	dd	OFFSET32 Emulate_PM_INTnn	; CD - INT nn
	dd	OFFSET32 Emulate_PM_INTO	; CE - INTO


PUBLIC GP_Decode_Exc_Handler
PUBLIC GP_Decode_Prefix_Exc
GP_Decode_Exc_Handler Exception_Handler_Struc<0, OFFSET32 PM_GP_Touch_Mem, OFFSET32 PM_GP_Touch_Mem, OFFSET32 Invalid_GP_Fault>
GP_Decode_Prefix_Exc  Exception_Handler_Struc<0, OFFSET32 PM_GP_Touch_Prefix, OFFSET32 PM_GP_Touch_Prefix, OFFSET32 Invalid_GP_Fault>


;
;   Tables used in debug mode to profile GP faults
;
IFDEF DEBUG
V86_Fault_Count dd	100h DUP (0)
PM_Fault_Count	dd	100h DUP (0)
ENDIF

VMM_DATA_ENDS

;******************************************************************************
;******************************************************************************

VMM_CODE_SEG

;******************************************************************************
;
;   V86_GP_Fault_Handler
;
;   DESCRIPTION:
;	This procedure is called whenever a General Protection fault occurs
;	in Virtual 8086 mode.  It decodes the instruction and calls the
;	appropriate emulation procedure.
;
;   ENTRY:
;	EAX = Client_EAX
;	EBX = Current VM handle
;	EDX = Client_EDX
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	Every register and Flags
;
;   PARAMETERS TO EMULATION PROCEDURE:
;	EAX = Client_EAX
;	EBX = Current VM Handle
;	 CX = WORD at client's CS:IP (used to further decode instruction)
;	EDX = Client_EDX
;	EDI = Opcode prefix flags (low byte garbage)
;	EBP -> Client register structure
;
;	Only opcode prefix handlers should rely on the following parameter:
;	    DS:ESI -> Instruction that faulted (V86 GP faults use DS)
;
;==============================================================================

BeginProc V86_GP_Fault_Handler

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp

	sti					; Interrupts on!

;
;   Build a ptr to the client's CS:IP
;
	movzx	esi, [ebp.Client_CS]		; Get client's CS
	shl	esi, 4				; Adjust for segment
	add	esi, [ebp.Client_EIP]		; ESI -> Faulting instruction

;
;   Reset prefix flags and call appropriate instruction handler
;
	Begin_Touch_1st_Meg
	mov	cx, WORD PTR [esi]		; CX = Dword at GP fault
	End_Touch_1st_Meg
	movzx	edi, cl 			; EDI = Opcode

IFDEF DEBUG
	inc	V86_Fault_Count[edi*4]
ENDIF

	CallRet GP_Dispatch_Table[edi*4]	; Call routine and return

EndProc V86_GP_Fault_Handler


;******************************************************************************
;
;   PM_GP_Fault_Handler
;
;   DESCRIPTION:
;	This procedure is called whenever a General Protection fault occurs
;	in Virtual 8086 mode.  It decodes the instruction and calls the
;	appropriate emulation procedure.
;
;   ENTRY:
;	EAX = Client_EAX
;	EBX = Current VM handle
;	EDX = Client_EDX
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	FS, every register and Flags
;
;   PARAMETERS TO EMULATION PROCEDURE:
;	EAX = Client_EAX
;	EBX = Current VM Handle
;	 CX = WORD at client's CS:IP (used to further decode instruction)
;	EDX = Client_EDX
;	EDI = Operand prefix flags (low byte garbage)
;	EBP -> Client register structure
;
;	Only opcode prefix handlers should rely on the following parameter:
;	    FS:ESI -> Instruction that faulted (PM GP faults use FS)
;
;==============================================================================

BeginProc PM_GP_Fault_Handler

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp

	sti					; Interrupts on!

;
;   Suck up the client's CS:EIP
;
	mov	fs, [ebp.Client_CS]		; Get client's CS
	mov	esi, [ebp.Client_EIP]		; ESI -> Faulting instruction

;
;   Get the word at client's CS:IP
;
	Begin_Touch_1st_Meg
PM_GP_Touch_Mem LABEL NEAR
	mov	cx, WORD PTR fs:[esi]		; CX = Opcode
	End_Touch_1st_Meg
	movzx	edi, cl

IFDEF DEBUG
	inc	PM_Fault_Count[edi*4]
ENDIF
;
;   If the instruction is a software interrupt (0CCh, 0CDh, or 0CEh) then
;   dispatch it through a different table for protected mode.  Note that
;   the order of the compares should not be changed since the most commonly
;   executed instructions other than interrupts are above 0CEh.
;
	cmp	cl, 0CEh
	ja	SHORT PM_Use_Standard_GP
	cmp	cl, 0CCh
	jb	SHORT PM_Use_Standard_GP
	CallRet PM_Int_Em_Dispatch[edi*4][-(0CCh*4)]

PM_Use_Standard_GP:
	CallRet GP_Dispatch_Table[edi*4]	; Call routine and return

EndProc PM_GP_Fault_Handler




;******************************************************************************
;
;   Invalid_GP_Fault
;
;   DESCRIPTION:
;
;   ENTRY:
;	EDI = Prefix flags (low byte garbage)
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Invalid_GP_Fault

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

;
;   All prefixes that have been skipped past must be backed out.  Decrement
;   client's EIP for every prefix flag that is set.
;
	shr	edi, 8
GP_Back_Out_Loop:
	bsf	ecx, edi
	jz	SHORT GP_Client_EIP_Correct
	dec	[ebp.Client_EIP]
	btr	edi, ecx
	jmp	GP_Back_Out_Loop

;
;   Chain to next fault handler.
;
GP_Client_EIP_Correct:
IFDEF DEBUG
	bt	[Inv_Trapped_Faults],0Dh
	jnc	short Inv_GP_NoStop
	debug_out "Invalid Gen Protect fault trapped at start of fault hook dispatch"
Inv_GP_NoStop:
ENDIF
	mov	esi, 0Dh*4			; Set ESI back to correct value
						; (4 * fault number)
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT GP_From_PM_App
	jmp	[V86_GP_Fault_Chain]

GP_From_PM_App:
	jmp	[PM_GP_Fault_Chain]

EndProc Invalid_GP_Fault


;******************************************************************************
;
;   Gen_Op_Prefix_Proc (MACRO)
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

Gen_Op_Prefix_Proc MACRO Op_Prefix
BeginProc Op_Prefix&_Override
	or	edi, Op_Prefix&_Prefix
	jmp	SHORT Op_Prefix_Common_Code
EndProc Op_Prefix&_Override
	ENDM


Gen_Op_Prefix_Proc ES
Gen_Op_Prefix_Proc CS
Gen_Op_Prefix_Proc SS
Gen_Op_Prefix_Proc DS
Gen_Op_Prefix_Proc FS
Gen_Op_Prefix_Proc GS
Gen_Op_Prefix_Proc OP_Size
Gen_Op_Prefix_Proc Addr_Size
Gen_Op_Prefix_Proc Lock
Gen_Op_Prefix_Proc REPNE
Gen_Op_Prefix_Proc REP

;******************************************************************************
;
;   Op_Prefix_Common_Code
;
;   DESCRIPTION:
;	This code is a common handler for all operand prefix instructions.
;	It increments the client's instruction pointer, increments ESI to
;	point to the next byte, loads ECX with the new dword to decode, and
;	jumps to
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Op_Prefix_Common_Code

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr    ebp

	inc	[ebp.Client_EIP]
	inc	esi
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT Op_Prefix_From_PM
	Begin_Touch_1st_Meg
	mov	cx, WORD PTR [esi]
	End_Touch_1st_Meg
IFDEF DEBUG
	push	ecx
	movzx	ecx, cl
	inc	V86_Fault_Count[ecx*4]
	pop	ecx
ENDIF
	jmp	SHORT Op_Prefix_Call_Next

Op_Prefix_From_PM:
	Begin_Touch_1st_Meg
PM_GP_Touch_Prefix LABEL NEAR
	mov	cx, WORD PTR fs:[esi]
	End_Touch_1st_Meg
IFDEF DEBUG
	push	ecx
	movzx	ecx, cl
	inc	PM_Fault_Count[ecx*4]
	pop	ecx
ENDIF

Op_Prefix_Call_Next:
	push	ecx
	movzx	ecx, cl
	mov	ecx, GP_Dispatch_Table[ecx*4]
	xchg	ecx, DWORD PTR [esp]
	ret

EndProc Op_Prefix_Common_Code


;******************************************************************************
;
;   Two_Byte_Opcode_Prefix
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Current VM handle
;	CL = 0Fh (The two-byte opcode prefix)
;	CH = Next byte after 0Fh (used to decode the instruction)
;	EBP -> Client register structure
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Two_Byte_Opcode_Prefix

	cmp	ch, 20h
	jb	SHORT Not_DRx_Or_CRx
	cmp	ch, 23h
	jbe	SHORT Emulate_DRx_Or_CRx
Not_DRx_Or_CRx:
	cmp	ch, 06h 			; Q: CLTS?
	je	SHORT Emulate_CLTS		;    Y: Emulate
;
;   This instruction is invalid for an app running under Windows/386 to
;   execute.  Check for "LoadAll" since old software sometimes uses it.
;
	cmp	bl, 05h 			; Q: 80286 LOADALL?
	je	SHORT Loadall_Error		;    Y: Crash with message
	cmp	bl, 07h 			; Q: 80386 LOADALL?
	je	SHORT Loadall_Error		;    Y: Crash with message
	jmp	Invalid_GP_Fault		;    N: Invalid fault

;
;   All moves to and from debug registers and CR0-CR3 are IGNORED!
;
Emulate_DRx_Or_CRx:
	Debug_Out "WARNING:  Skipping mov to/from debug or CRx register"
	add	[ebp.Client_EIP], 3		; All moves are 3 bytes long!
	ret					; Ignore it!

;
;   Clearing the task switch bit is OK but useless.  We'll let the VM do it.
;
Emulate_CLTS:
	clts					; Just to it!
	add	[ebp.Client_EIP], 2		; Skip over CLTS and
	ret					; Return to VM

;
;   Die in a special way for the "Loadall" instruction since old ramdrive
;   and smartdrive programs use it.  Print out a pretty message for the user.
;
Loadall_Error:
IFDEF DEBUG
	trace_out "VM executed LOADALL"
Extrn  StandAloneDebugDump:near
	call	StandAloneDebugDump
ENDIF
	Fatal_Error <OFFSET32 Loadall_Error_Msg>

EndProc Two_Byte_Opcode_Prefix

;------------------------------------------------------------------------------


;******************************************************************************
;
;   Emulate_HLT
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

BeginProc Emulate_HLT

	TestMem [ebp.Client_Flags], IF_Mask	; Q: Client's ints disabled?
	jz	short EH_Crash_VM		;    Y: Generate crash event

;
;   In Win386 version 2.xx HLT used to be the only method of releasing a VM's
;   time slice.  However, at least one hard disk (HardCard) uses HLTs for
;   TIMING!  So, we set a special "Halt State" before releasing the VM's
;   time slice.  We will let the VM execute for 50ms or until someone calls
;   the Wake_Up_VM service.  Every simulated interrupt will wake up the VM.
;

IF 1
	inc	[ebp.Client_EIP]			; Skip over instruction

	mov	eax, ebx
	VMMCall Get_Crit_Section_Status
	jecxz	Hlt_Release_Time
	cmp	eax, ebx
	jne	short Hlt_Release_Time

	hlt
	ret

Hlt_Release_Time:
	VMMjmp	Release_Time_Slice

ELSE
	VMMcall Get_System_Time 			; EAX = Current time

	bts	[ebx.CB_VMM_Flags], Halt_Waiting_Bit	; Test & Set status
	jc	SHORT EH_Already_Waiting		; If set then waiting
							; else begin waiting
	mov	[ebx.CB_Halt_Time], eax 		; Set initial time
	jmp	SHORT EH_Release_Time_Slice		; and execute HLT again

;
;   Repeated HLT.  Test for int simulated or time out
;
EH_Already_Waiting:
	TestMem [ebx.CB_VM_Status], VMStat_Idle 	; Q: Simulated int?
	jnz	SHORT EH_End_Wait			;    Y: Done waiting
							;    N: Check time
	sub	eax, [ebx.CB_Halt_Time] 		; EAX = Elapsed time
	cmp	eax, 50 				; Q: 50 Ms elapsed?
	jb	SHORT EH_Exit				;    N: Keep waiting
							;    Y: Done waiting
EH_End_Wait:
	and	[ebx.CB_VMM_Flags], NOT Halt_Waiting	; Reset state
	jmp	SHORT EH_Emulated			; Inc EIP past HLT

EH_Release_Time_Slice:
	VMMCall Release_Time_Slice			; VM is idle
EH_Emulated:
	inc	[ebp.Client_EIP]			; Skip over instruction
EH_Exit:
	ret
ENDIF

;
;   HLT with interrupts disabled, invalid
;
EH_Crash_VM:
	Debug_Out "ERROR:  VM #EBX executed a HLT with interrupts disabled"
	jmp	Invalid_GP_Fault			; Invalid fault

EndProc Emulate_HLT



;******************************************************************************
;			D E B U G G I N G   C O D E
;******************************************************************************

IFDEF DEBUG

VMM_DATA_SEG
EXTRN V86_ARPL_Faults:DWORD
VMM_DATA_ENDS

;******************************************************************************
;
;   Dump_GP_Fault_Profile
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

BeginProc Dump_GP_Fault_Profile

	push	ebp

	xor	ecx, ecx
	xor	esi, esi
	xor	edi, edi
Total_Loop:
	add	esi, V86_Fault_Count[ecx*4]
	add	edi, PM_Fault_Count[ecx*4]
	inc	ecx
	cmp	ecx, 100h
	jb	SHORT Total_Loop


	Trace_Out "Total V86 GP faults = #ESI"
	Trace_Out "Total PM GP faults  = #EDI"
	Trace_Out " "
	mov	ecx, [V86_ARPL_Faults]
	add	esi, ecx

	mov	eax, ecx
	mov	ebx, eax
	test	esi, esi
	jz	SHORT Print_ARPL_Info
	imul	eax, 100
	xor	edx, edx
	idiv	esi
	VMMcall Debug_Convert_Hex_Decimal

Print_ARPL_Info:
	Trace_Out "V86 ARPL faults     = #ECX (+ GP = #ESI, % of faults = #)"

	Trace_Out "Num  V86 Cnt    %     PM Cnt     %    Procedure"
	Trace_Out " "
	xor	ecx, ecx
	xor	ebp, ebp

Line_Loop:
	cmp	GP_Dispatch_Table[ecx*4], OFFSET32 Invalid_GP_Fault
	jne	SHORT Valid_GP
	cmp	V86_Fault_Count[ecx*4], 0
	jne	SHORT Valid_GP
	cmp	PM_Fault_Count[ecx*4], 0
	je	SHORT Next_Doober

Valid_GP:
	inc	ebp

	Trace_Out "#CL   ", No_EOL

	mov	eax, V86_Fault_Count[ecx*4]
	mov	ebx, eax
	test	esi, esi
	jz	SHORT Print_V86_Profile
	imul	eax, 100
	xor	edx, edx
	idiv	esi
	VMMcall Debug_Convert_Hex_Decimal

Print_V86_Profile:
	Trace_Out "#EBX   #AL%   ", No_EOL

	mov	eax, PM_Fault_Count[ecx*4]
	mov	ebx, eax
	test	edi, edi
	jz	SHORT Print_PM_Profile
	imul	eax, 100
	xor	edx, edx
	idiv	edi
	VMMcall Debug_Convert_Hex_Decimal

Print_PM_Profile:
	Trace_Out "#EBX   #AL%   ", No_EOL

	mov	eax, GP_Dispatch_Table[ecx*4]
	Trace_Out "?EAX"

Next_Doober:
	inc	ecx
	cmp	ecx, 100h
	je	SHORT DFP_Exit

	cmp	ebp, 15
	jb	Line_Loop
	xor	ebp, ebp

	VMMcall In_Debug_Chr
	jnz	Line_Loop

DFP_Exit:
	pop	ebp
	ret

EndProc Dump_GP_Fault_Profile


;******************************************************************************
;
;   Reset_GP_Profile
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

BeginProc Reset_GP_Profile

	Trace_Out "Are you sure you want to reset the GP fault profile counts (Y/N)? ", NO_EOL
	EXTRN	Debug_Confirm:NEAR
	call	Debug_Confirm
	jc	SHORT RGP_Exit
	cld
	xor	eax, eax
	mov	ecx, 100h
	mov	edi, OFFSET32 V86_Fault_Count
	rep stosd
	mov	ecx, 100h
	mov	edi, OFFSET32 PM_Fault_Count
	rep stosd

	mov	[V86_ARPL_Faults], eax

RGP_Exit:
	ret

EndProc Reset_GP_Profile

ENDIF

VMM_CODE_ENDS

	END
