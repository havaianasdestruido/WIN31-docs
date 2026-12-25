;******************************************************************************
	title	VMCPD.ASM - Virtual Math Coprocessor Driver
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1991
;
;   Title:    SkyCap
;
;   Module:   VMCPD.ASM - Virtual Math Coprocessor Driver
;
;   Version:  3.1
;
;   Date:     January 27,1987
;
;   Author:   RH, J
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   1/27/87   1.00
;   8/5/87    1.01	Works with new VPICD (RAL)
;   1/4/87    1.02	Installable device interface
;   7/5/88    1.03	Started rewriting - Jaywant
;   7/20/88   1.04	Changed to new control block allocation (RAL)
;   23-Mar-1989 RAP	Modified to new control calls & added real mode
;			detection of coprocessor
;   14-Dec-1990 RAP	Add services for DPMI access to EM bit
;
;==============================================================================

	page	58,132

;******************************************************************************
;
;   Functional Description:
;
;	This module virtualizes the xx87 Math Coprocessor.  
;	This device is installed only if a Coprocessor is present.
;	When a coprocessor access fault(Int #7) occurs, the coprocessor is 
;	demand allocated. When CP exception(Int #16) occurs, the context of 
;	the offending VM is maintained, and the exception event is reflected 
;	into the VM.
;
;	Ref: Intel 80386 Prog's Ref. Manual Chap 11 
;	     Intel 80387 Prog's Ref. Manual Chap 6
;
;******************************************************************************


;******************************************************************************
;
;	Documentation for the rewritten code : Jaywant
;
;The Coprocessor relevant bits in the CR0 are ET, EM, MP and TS.
;
;The VMCPD driver is installed only if a CP is detected at WIN/386
;initialization time. The MP(Math present) bit is set through out the
;lifetime of this driver. The ET bit(ref. 387/Chap 6.2.2) may need to be set
;or reset. Currently it is untouched. EM is for software emulation of the CP. 
;Since MP is set throughout the lifetime of the driver we cannot allow emulation
;for this would mean both MP and EM are set. Hence EM is always reset.   
;TS = 0 means VMCPD_Owner is the Cur VM.
;TS = 1 means,VMCPD_Owner is not the Cur VM, either nobody owns the CP or some
;one other than the Cur VM owns the CP. 
;
;Initially nobody owns the CP - both MP and TS bits are set. Whenever a VM
;executes a CP instruction, a CP access fault(INT 7) occurs. It is detached 
;from the current owner if any (none in this case) and attached to the Cur VM.
;
;Now if some body else is scheduled the TS bit is set again. 
;Case 1: 
;If nobody else uses the CP and the VMCPD_Owner is scheduled again the TS bit is
;reset and the CP Owner can continue to use the CP. Note that no context was 
;saved or restored in this case. 
;Case 2: 
;If somebody else accesses the CP, a CP access fault occurs and the INT 7 handler
;detaches it from the current owner, saves the context of the CP in its Control
;Block and then attaches the CP to the new VM and also loads the CP state
;with the context info from the Control Block of the new VM.
;
;The main thing to be noted is : 
;Suppose Task A owns the CP. 
;Suppose the scheduler schedules Task-A, T1, T2, Task-A
;If the T1 and T2 do not use the CP, no CP context is saved or restored and
;we never go through the INT 7 handler. While switching from Task-A to T1
;the TS bit is set. While switching from T2 to Task-A TS is reset.
;If T1 or T2 were to use the CP then we go through the INT 7 handler.
;CP context for Task-A has to be saved and restored.
;
;


.lfcond 				; list false conditionals
.lall
.386p
.287

;******************************************************************************
;			I N C L U D E S
;******************************************************************************
;

	include VMM.INC
	include VPICD.INC

	Create_VMCPD_Service_Table EQU 1    ; VMCPD service table created
	include VMCPD.INC

	include debug.inc

page

;*****************************************************************************
;
; NAME: SetCR0 - Set the given bit in CR0. Destroys eax
;
;-----------------------------------------------------------------------------

SetCR0 MACRO Mask
	mov	eax, CR0
	or	eax, Mask
	mov	CR0, eax
	ENDM

;*****************************************************************************
;
; NAME: ResetCR0 - Reset the given bit in CR0. Destroys eax
;
;-----------------------------------------------------------------------------

ResetCR0 MACRO Mask
	mov	eax, CR0
	and	eax, NOT(Mask)
	mov	CR0, eax
	ENDM


;*****************************************************************************
;
; NAME: Assert_CP_Owner
;
; Debugging only.
;
; Check if VMCPD_Owner value is consistent with the TS value.
;
; if TS = 0 then 
;	VMCPD_Owner is Cur VM
; else
;	VMCPD_Owner is not Cur VM (VMCPD_Owner == 0 or
;				   someone other than Cur VM)
;
;-----------------------------------------------------------------------------

Assert_CP_Owner MACRO
IFDEF	DEBUG
	call	VMCPD_Validate_CP_Owner
ENDIF
	ENDM
page

;******************************************************************************
;		 V I R T U A L	 D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device VMCPD, 1, 2, VMCPD_Control, VMCPD_Device_ID, VMCPD_Init_Order

VMCPD_Flags equ VMCPD_DDB.DDB_Reference_Data


;******************************************************************************
;
;			E Q U A T E S
;
;------------------------------------------------------------------------------

; flag equates for VMCPD_Flags
;

VMCPD_Coprocessor_Exists	equ 00000001b
VMCPD_Coprocessor_Exists_bit	equ	   0
VMCPD_EM_flag			equ EM_Mask	; set if EM bit set in CR0 at
VMCPD_EM_flag_bit		equ EM_Bit	; init time (must be same as
						; bit in CR0)
VMCPD_MPv_Flag			equ	1
VMCPD_MPv_Flag_Bit		equ	0
VMCPD_EMv_Flag			equ	2
VMCPD_EMv_Flag_Bit		equ	1

;
VMCPD_CP_STATESIZE	EQU 6Ch	; max # of bytes reqd to store CP state
				; pp 4-23 80387 Prog's ref.

;******************************************************************************
;			S E G M E N T	D E F I N I T I O N S
;******************************************************************************

VxD_IDATA_SEG

VMCPD_IRQ_Descriptor VPICD_IRQ_Descriptor <13,,OFFSET32 VMCPD_IRQ13,,\
					   OFFSET32 VMCPD_EOI>
VxD_IDATA_ENDS


VxD_LOCKED_DATA_SEG

PUBLIC VMCPD_Owner
VMCPD_Owner		dd 0	; Current Coprocessor owner
Initial_CP_Bits		dd ?	; CP bits in CR0 before running WIN/386
VMCPD_IRQ_Handle	dd ?	; Handle to talk to VPICD
VMCPD_CB_Offset 	dd ?	; Offset to Per-VM data area in VM's ctrl blk
old_pm_int7		dd ?
old_v86_int7		dd ?

VxD_LOCKED_DATA_ENDS

page

;******************************************************************************
;		   I N I T I A L I Z A T I O N	 C O D E
;******************************************************************************

VxD_ICODE_SEG

;******************************************************************************
;   VMCPD_SysInit - initialize VMCPD
;
;   ENTRY:
;	EBX = VM1 handle
;
;   EXIT:
;       CF set if no Math Coprocessor present
;
;   USES:
;       Flags
;
;------------------------------------------------------------------------------

BeginProc VMCPD_SysInit

;
;    Save CR0 CP relevant bits. 
;    Use this to restore CR0 when exiting WIN/386.
;
	mov	eax, CR0
	and	eax, (ET_MASK + EM_MASK + MP_MASK + TS_MASK)
	mov	ecx, [VMCPD_Flags]	; add in EM bit saved in rmode
	and	ecx, VMCPD_EM_flag	; init code
	or	eax, ecx
	mov	[Initial_CP_Bits], eax
	ResetCR0 <EM_MASK + MP_MASK + TS_MASK>

	mov	eax, 4
	test	[VMCPD_Flags], VMCPD_Coprocessor_Exists ;Q: mp available?
	jz	short @F				;   N: alloc 1 byte in CB
							;   Y: virtualize IRQ13
							;    & alloc save area
							;	+ 1 byte in CB
; Set MP and TS bits.
;
	SetCR0	<MP_MASK + TS_MASK>
;
;    Virtualize IRQ 13
;
	mov	edi, OFFSET32 VMCPD_IRQ_Descriptor
	VxDCall VPICD_Virtualize_IRQ
	jc	DEBFAR SI_VPIC_Error
	mov	[VMCPD_IRQ_Handle], eax

	mov	eax, VMCPD_CP_STATESIZE+4   ; CB space needed to save
					    ; coprocessor state and virtual
					    ; flag state (EM & MP)

;
;    Allocate memory in CB for the VM to store Coprocessor state
;
@@:
	VMMCall _Allocate_Device_CB_Area, <eax, 0>
	test	eax, eax
	jnz	SHORT @F
	Debug_Out "VMCPD ERROR:  Couldn't alloc control block data area space"
	VMMcall Fatal_Memory_Error
@@:
	mov	[VMCPD_CB_Offset], eax

;
;    Initially nobody owns the Coprocessor.
;
	mov	[VMCPD_Owner], 0

;
;    Hook VM Mode INT #7
;
	mov	eax, 7
	mov	esi, OFFSET32 VMCPD_PM_INT_7
	VMMCall Hook_PM_Fault
	or	esi, esi
	jnz	short @F
	mov	esi, OFFSET32 VMCPD_ignore_int_7
@@:
	mov	[old_pm_int7], esi

	mov	esi, OFFSET32 VMCPD_V86_INT_7
	VMMCall Hook_V86_Fault
	or	esi, esi
	jnz	short @F
	mov	esi, OFFSET32 VMCPD_ignore_int_7
@@:
	mov	[old_v86_int7], esi

;
;    Register task switch call-back
;
	mov	esi, OFFSET32 VMCPD_VMInstall
	VMMCall Call_When_Task_Switched

;
;    Indicate success
;
SI_exit:
	clc
	ret

SI_VPIC_Error:
	Debug_Out "ERROR - VMCPD_SysInit: Could not virtualize IRQ"
	Fatal_Error

EndProc VMCPD_SysInit

VxD_ICODE_ENDS


page

VxD_LOCKED_CODE_SEG

;******************************************************************************
;
;   VMCPD_Control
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

BeginProc VMCPD_Control

	Control_Dispatch Device_Init, VMCPD_SysInit
	Control_Dispatch Destroy_VM, <VMCPD_VMDestroy>
	Control_Dispatch System_Exit, VMCPD_SysExit
	clc
	ret

EndProc VMCPD_Control


BeginDoc
;******************************************************************************
;
;   VMCPD_Get_Version
;
;   DESCRIPTION:    Get VMCPD version number
;
;   ENTRY:	    nothing
;
;   EXIT:	    AH = major, AL = minor
;		    ECX = flags
;			= 0 no coprocessor
;			= 2 80287
;			= 3 80387
;
;   USES:	    EAX, ECX, flags
;
;==============================================================================
EndDoc
BeginProc VMCPD_Get_Version, SERVICE

	movzx	eax, word ptr [VMCPD_DDB.DDB_Dev_Major_Version]
	xchg	ah, al
	mov	ecx, [VMCPD_Flags]
	and	ecx, VMCPD_Coprocessor_Exists
	jz	short gv_exit
	push	eax
	mov	cl, 3			; assume 387 present
	mov	eax, cr0
	test	al, ET_Mask		;Q: 387 present?
	jnz	short @F		;   Y:
	dec	cl			;   N: change type bits to type 287
@@:
	pop	eax
gv_exit:
	clc
	ret

EndProc VMCPD_Get_Version


BeginDoc
;******************************************************************************
;
;   VMCPD_Get_Virt_State
;
;   DESCRIPTION:    Get virtual state of EM and MP bits for given VM
;
;   ENTRY:	    EBX = VM Handle
;
;   EXIT:	    AL = virtual state of EM and MP bits
;			Bit 0 = MPv bit
;			Bit 1 = EMv bit
;
;   USES:	    EAX, Flags
;
;==============================================================================
EndDoc
BeginProc VMCPD_Get_Virt_State, SERVICE

	mov	eax, ebx
	add	eax, [VMCPD_CB_Offset]
	mov	al, [eax]
	and	eax, VMCPD_MPv_Flag + VMCPD_EMv_Flag
	ret

EndProc VMCPD_Get_Virt_State


BeginDoc
;******************************************************************************
;
;   VMCPD_Set_Virt_State
;
;   DESCRIPTION:    Set virtual state of EM and MP bits for given VM
;
;   ENTRY:	    EBX = VM Handle
;		    AL = new virtual state of EM and MP bits
;			Bit 0 = MPv bit
;			Bit 1 = EMv bit
;
;   EXIT:	    none
;
;   USES:	    Flags
;
;==============================================================================
EndDoc
BeginProc VMCPD_Set_Virt_State, SERVICE

	push	ebx
	add	ebx, [VMCPD_CB_Offset]
	and	al, VMCPD_MPv_Flag + VMCPD_EMv_Flag
	and	byte ptr [ebx], NOT (VMCPD_MPv_Flag + VMCPD_EMv_Flag)
	or	[ebx], al
	pop	ebx
	VMMCall Test_Cur_VM_Handle	;Q: current VM?
	jnz	short svs_exit		;   N:
	call	VMCPD_Set_Phys_State	;   Y: modify Phys state

svs_exit:
	ret

EndProc VMCPD_Set_Virt_State


;******************************************************************************
;
;   VMCPD_Set_Phys_State
;
;   DESCRIPTION:
;
;   ENTRY:	    EBX = VM Handle
;
;   EXIT:
;
;   USES:	    Flags
;
;==============================================================================
BeginProc VMCPD_Set_Phys_State

	push	eax
	push	ebx
	add	ebx, [VMCPD_CB_Offset]
	mov	eax, cr0
	mov	bl, [ebx]
	and	bl, VMCPD_EMv_Flag
	shl	bl, VMCPD_EM_Flag_Bit - VMCPD_EMv_Flag_Bit
	and	al, NOT VMCPD_EM_Flag		; clear EM bit
	or	al, bl				; copy in virtual bit
	mov	cr0, eax
	pop	ebx
	pop	eax
	ret

EndProc VMCPD_Set_Phys_State


;******************************************************************************
;
;   NAME:  VMCPD_Attach - make the specified VM the new CP Owner
;
;   ENTRY: EBX = VM Handle 
;
;
;------------------------------------------------------------------------------

BeginProc VMCPD_Attach

	Assert_VM_Handle ebx

	push	ebx
	add	ebx, [VMCPD_CB_Offset]
	clts
	bts	dword ptr [ebx], 7	; flag that 80387 has been initialized
	jnc	short att_init
	add	ebx, 4
	frstor	[ebx]			; Set coprocessor state

att_exit:
	pop	ebx
	mov	[VMCPD_Owner], ebx
	ret

att_init:
	finit
	jmp	att_exit

EndProc VMCPD_Attach

;******************************************************************************
;
;   NAME:  VMCPD_Detach - detach the current CP owner from the Coprocessor
;
;   if VMCPD_Owner == 0
;	do nothing
;   else
;	save CP state in VMCPD_Owner's CB.
;	VMCPD_Owner = 0
;	Reset TS
;
;------------------------------------------------------------------------------

BeginProc VMCPD_Detach

	push	ebx

	mov	ebx, [VMCPD_Owner]
	test	ebx, ebx		; Q: Is CP unowned?
	jz	SHORT D_Exit		;  Y: Do nothing

	add	ebx, [VMCPD_CB_Offset]
	add	ebx, 4
	clts
	fsave	[ebx]			; Save coprocessor state

	mov	[VMCPD_Owner], 0	; Clear Owner
	
D_Exit:
	pop	ebx
	ret

VMCPD_Detach	  endp

;******************************************************************************
;
;   VMCPD_VMInstall - A different VM has been scheduled
;
;   ENTRY: EAX = Old VM handle	
;	   EBX = New VM handle
;   EXIT:  
;
;------------------------------------------------------------------------------

BeginProc VMCPD_VMInstall

	pushfd

	call	VMCPD_Set_Phys_State	; modify Phys state

	cmp	eax, [VMCPD_Owner]	; Q: CP Owner == Old VM ?
	je	SHORT VMI_SetTS		;   Y: Set TS bit

	cmp	ebx, [VMCPD_Owner]	; Q: CP Owner == New VM ?
	jne	SHORT VMI_Exit		;   N:

VMI_ResetTS:
	clts
	jmp	SHORT VMI_Exit

VMI_SetTS:
	SetCR0	TS_MASK

VMI_Exit:
	Assert_CP_Owner
	popfd
	ret

EndProc VMCPD_VMInstall	

;******************************************************************************
;
;   VMCPD_VMDestroy - called when a VM is destroyed
;
;   ENTRY: EBX = VM handle
;
;   EXIT:  
;
;------------------------------------------------------------------------------

BeginProc VMCPD_VMDestroy

	test	[VMCPD_Flags], VMCPD_Coprocessor_Exists
	jz	short VMD_skip

	Assert_CP_Owner

	cmp	ebx, [VMCPD_Owner]
	jne	SHORT VMD_Exit
	mov	[VMCPD_Owner], 0
	SetCR0	TS_MASK

VMD_Exit:
	Assert_CP_Owner

VMD_skip:
	clc
	ret

EndProc VMCPD_VMDestroy 

;******************************************************************************
;
;   NAME: VMCPD_SysExit - called when we exit WIN/386
;
;------------------------------------------------------------------------------

BeginProc VMCPD_SysExit 

;
;   Restore the initial Coprocessor related bits in CR0
;
	mov	eax, CR0
	and	eax, NOT(ET_Mask + EM_Mask + MP_Mask + TS_Mask)
	or	eax, [Initial_CP_Bits]
	mov	CR0, eax
	clc
	ret

EndProc VMCPD_SysExit

page

;******************************************************************************
;
;   VMCPD_PM_INT_7
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:   nothing
;
;==============================================================================
BeginProc VMCPD_PM_INT_7

	pushfd
	call	VMCPD_INT_7
	jc	short reflect_pm
	popfd
	ret

reflect_pm:
	popfd
	jmp	[old_pm_int7]

EndProc VMCPD_PM_INT_7


;******************************************************************************
;
;   VMCPD_V86_INT_7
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
BeginProc VMCPD_V86_INT_7

	pushfd
	call	VMCPD_INT_7
	jc	short reflect_v86
	popfd
VMCPD_ignore_int_7:
	ret

reflect_v86:
	popfd
	jmp	[old_v86_int7]

EndProc VMCPD_V86_INT_7


;******************************************************************************
;
;    NAME: VMCPD_INT_7 - Math Coprocessor Interrupt Handler
;
;    DESCRIPTION:
;	Fields Coprocessor interrupts
;
;    ENTRY: 
;	If the Cur VM executes a CP instr and TS bit is set
;	a CP access fault occurs and we come here.
;	EBX = Current VM Handle
;
;    EXIT:
;	Carry set, if int should be chained
;
;    Pseudo Code:
;
;	Either VMCPD_Owner == 0 OR VMCPD_Owner is someone other than the Cur VM.
;	Detach CP from the current owner if any, attach to Cur VM.
;	chain to the next INT_7 handler if any.
;
;------------------------------------------------------------------------------

BeginProc VMCPD_INT_7

	Assert_CP_Owner

	pushad				; save all registers

	mov	eax, CR0
	bt	eax, EM_Bit		;Q: Emulation enabled?
	jc	short I7_Exit		;   Y: exit with Carry set
	bt	[VMCPD_Flags], VMCPD_Coprocessor_Exists_bit
	cmc				;Q: coprocessor exists?
	jc	short I7_Exit		;   N: ignore int, but chain it

IFDEF DEBUG
; If TS != 1 then Error.
	test	al, TS_MASK
	jnz	SHORT I7_Continue
	Debug_Out "ERROR - VMCPD_INT_7: TS is not set"
	Fatal_Error

I7_Continue:	
ENDIF

	call	VMCPD_Detach		; detach CP from owner(if any)
	call	VMCPD_Attach
	
	Assert_CP_Owner
	clc

I7_Exit:
	popad
	ret

EndProc VMCPD_INT_7

;******************************************************************************
;
;   NAME: VMCPD_IRQ13  - called when a Coprocessor error occurs
;
;   ENTRY: EAX = IRQ Handle
;	   EBX = VM handle
;
;	   reflect Coprocessor exception into VMCPD_Owner
;
;   NOTE:   An error from the protected mode Attach/Detach Frstor/Fsave NPX
;	    commands may need to be handled!!
;
;------------------------------------------------------------------------------

BeginProc VMCPD_IRQ13

;	Debug_Out "VMCPD_IRQ13"
;	Assert_IRQ_Handle eax
	Assert_VM_Handle ebx

	Assert_CP_Owner

	mov	ebx, [VMCPD_Owner]
	VxDCall VPICD_Set_Int_Request	    ; EBX = VM handle, EAX = IRQ Handle

	Assert_CP_Owner

	ret

EndProc VMCPD_IRQ13

;*****************************************************************************
;
; NAME: VMCPD_EOI
;
;
;------------------------------------------------------------------------------

BeginProc VMCPD_EOI

	Assert_CP_Owner

	VxDCall VPICD_Phys_EOI
	VxDCall VPICD_Clear_Int_Request

	Assert_CP_Owner

	ret

EndProc VMCPD_EOI


IFDEF DEBUG
;******************************************************************************
;
;   VMCPD_Validate_CP_Owner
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
BeginProc VMCPD_Validate_CP_Owner

	pushfd
	push	eax
	push	ebx

	mov	ebx, [VMCPD_Owner]
	or	ebx, ebx
	jz	SHORT ACO_Exit

	mov	eax, CR0
	test	eax, TS_MASK
	jz	SHORT ACO_TS0
 
;;
;; TS = 1, Therefore VMCPD_Owner != Cur VM
;;
	VMMCall Test_Cur_VM_Handle		;Q: EBX = Cur_VM_Handle?
	jne	SHORT ACO_Exit			;   Y: ok
ACO_Error:
	Debug_Out "ERROR - Module VMCPD: TS and VMCPD_Owner value inconsistent"
	Fatal_Error

ACO_TS0:
	VMMCall Test_Cur_VM_Handle		;Q: EBX = Cur_VM_Handle?
	jne	SHORT ACO_Error 		;   N: error

ACO_Exit:
	pop	ebx
	pop	eax
	popfd
	ret


EndProc VMCPD_Validate_CP_Owner
ENDIF

VxD_LOCKED_CODE_ENDS



;******************************************************************************
;******************************************************************************
;
; Real mode initialization code
;
;******************************************************************************

VxD_REAL_INIT_SEG


;******************************************************************************
;
;   VMCPD_init
;
;   DESCRIPTION:    Determine if a coprocessor is present
;
;   ENTRY:
;
;   EXIT:	    AX = return code (Device_Load_Ok or Abort_Device_Load)
;		    BX = 0  (no pages to exclude)
;		    SI = 0  (no instance data)
;		    EDX = VMCPD_Flags
;
;   USES:
;
;==============================================================================

BeginProc VMCPD_init

	xor	bx, bx
	xor	edx, edx

	smsw	ax
	mov	dl, al
	and	dl, VMCPD_EM_flag		; save EM bit in edx
	test	al, VMCPD_EM_flag		;Q: EM bit set?
	jz	short skip_clear		;   N:
	and	al, NOT VMCPD_EM_flag		;   Y: clear it
	lmsw	ax
skip_clear:
	call	Check_Coprocessor
	jnz	short no_cop
	or	dl, VMCPD_Coprocessor_Exists	; assume coprocessor present

no_cop:
	mov	ax, Device_Load_Ok
	mov	si, bx

IF 0	; always load for 3.1
	or	dl, dl				;Q: need to load?
	jnz	short init_exit 		;   Y:
	mov	ax, Abort_Device_Load+No_Fail_Message ;N:
ENDIF

init_exit:
	ret

EndProc VMCPD_init


;*****************************************************************************
;
;	NAME: Check_Coprocessor - checks to see if a Coprocessor is present
;	      Ref: Intel 80387 Prog's Ref. Manual Chap 6-4
;
;	ENTRY: NONE
;
;	EXIT: Z flag set if CP present
;	      else Z flag clear, if otherwise
;
;	USES: AX, SI
;
;-------------------------------------------------------------------------------

CP_Test_Word		dw 0

BeginProc Check_Coprocessor

	fninit			; Must use non-wait form

	mov	si, OFFSET CP_Test_Word
	mov	WORD PTR [si], 5A5Ah		; Init word to non-zero value
	fnstsw	[si]				; Must use non-wait version
	cmp	BYTE PTR [si], 0		; Q: Correct status?
	jnz	SHORT CC_Exit			;   N: Z flag clear

	fnstcw	[si]				; Look at control word
	mov	ax, [si]			; See if ones can be written
	and	ax, 103fh			; See if parts of ctrl word OK
	cmp	ax, 3fh 			; Q: Correct value?
						;   N: Z flag clear
CC_Exit:
	ret

EndProc Check_Coprocessor
	
VxD_REAL_INIT_ENDS


END VMCPD_init
