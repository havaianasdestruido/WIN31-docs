PAGE 58,132
;******************************************************************************
TITLE VPICD.ASM - Virtual Programmable Interrupt Controller Device
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988
;
;   Title:	VPICD.ASM -  Virtual Programmable Interrupt Controller Device
;
;   Version:	3.03
;
;   Date:	18-Mar-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   18-Mar-1988 RAL Started complete rewrite
;   21-Jul-1988 RAL Error checking and optimizations
;   12-Sep-1988 RAL Fixed bug with time-out
;   27-Sep-1988 RAL General clean-up
;   20-Oct-1988 RAL Added VPICD_Test_Phys_Request
;   31-Oct-1988 RAL Simulates interrupts to protected mode apps
;   01-Nov-1988 RAL Added debugging dump control call
;   01-Nov-1988 RAL Fixed buggette in ints that can't be simulated
;   02-Nov-1988 RAL Improved debug dump code
;   02-Nov-1988 RAL Protected mode interrupt simulation works
;   09-Nov-1988 RAL Changed IRET time-out to trace_out instead of debug_out
;   10-Nov-1988 RAL Updated documentation
;   11-Nov-1988 RAL More debugging code
;   14-Nov-1988 RAL Uses cancel_global_event
;   15-Nov-1988 RAL Uses call_when_vm_ints enabled
;   30-Nov-1988 RAL Added Call_When_Hw_Int
;   30-Jan-1989 RAL General clean up (ver 3.03)
;   17-Feb-1989 RAL Combined PS/2 and AT sources
;   02-Mar-1989 RAL Make IRET count table long enough (fixed horrible bug)
;   24-Mar-1989 RAL Super zippo IRET hooking
;   04-Apr-1989 RAL Adjust boost down AFTER IRET procedure called
;   31-May-1989 RAL Fixed bug in Convert_Int_To_IRQ
;   16-Aug-1989 RAL Always hook IRET for PM interrupts
;   06-Sep-1989 RAL Never schedule state change events for dead VMs
;   05-Oct-1991 RAL Fix for state error when in scheduled but priority = 0
;
;==============================================================================

	.386p


;******************************************************************************
;		 P U B L I C   D E C L A R A T I O N S
;******************************************************************************

	PUBLIC	VPICD_Phys_IMR
	PUBLIC	VPICD_Phys_ISR
	PUBLIC	VPICD_Inst_Swap_Mask
	PUBLIC	VPICD_Hardware_IRR
	PUBLIC	VPICD_Def_IMR
	PUBLIC	VPICD_Hw_Int_Filter
	PUBLIC	VPICD_Priority_XRef
	PUBLIC	VPICD_IRQ_Convert
	PUBLIC	VPICD_CB_Offset
	PUBLIC	VPICD_SIRQ_Alloc_List

IFDEF DEBUG
	PUBLIC	VPICD_Validate_IRQ_Handle
ENDIF


;******************************************************************************
;			      I N C L U D E S
;******************************************************************************


	.XLIST
	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE OptTest.Inc
	.LIST

	Create_VPICD_Service_Table EQU True

	INCLUDE VPICD.Inc
	INCLUDE VPICDLOC.Inc


;******************************************************************************
;	       V I R T U A L   D E V I C E   D E C L A R A T I O N
;******************************************************************************

Declare_Virtual_Device VPICD, VPICD_Major_Ver, VPICD_Minor_Ver, VPICD_Control,\
		       VPICD_Device_ID, VPICD_Init_Order, VPICD_API, VPICD_API


;******************************************************************************
;		   E X T E R N A L   D E C L A R A T I O N S
;******************************************************************************

VxD_ICODE_SEG

EXTRN	VPICD_API_Init:NEAR

VxD_ICODE_ENDS

;------------------------------------------------------------------------------

VxD_LOCKED_CODE_SEG

EXTRN	Default_INT:NEAR
EXTRN	Default_EOI:NEAR
EXTRN	Default_MASK:NEAR
EXTRN	Default_Iret:NEAR
EXTRN	VPICD_Bogus_Hw_Filter:NEAR
EXTRN	VPICD_Trap_MP0:NEAR
EXTRN	VPICD_Trap_MP1:NEAR
EXTRN	VPICD_Trap_SP0:NEAR
EXTRN	VPICD_Trap_SP1:NEAR
EXTRN	VPICD_API:NEAR

IFNDEF PCXT
EXTRN	Def_Int_IRQ9_Owner_Detect:NEAR
EXTRN	@Def_Int_PM_Vec_Hook:NEAR
EXTRN	Default_IRQ9_EOI:NEAR
EXTRN	Default_Cascade_EOI:NEAR
ENDIF

VxD_LOCKED_CODE_ENDS


PAGE
;******************************************************************************
;	   M A C R O S	 U S E D   T O	 D E C L A R E	 D A T A
;******************************************************************************

.ERRNZ IRQ_Device_List-18h

VIRQ_Gen MACRO	 IRQ
PUBLIC VIRQ_&IRQ
VIRQ_&IRQ VIRQ_Struc <IRQ, (1 SHL IRQ), IRQF_Auto_Masking, DI_Global, 0, 0, 0, OFFSET32 SIRQ_&IRQ>
	ENDM

SIRQ_Gen MACRO IRQ
PUBLIC SIRQ_&IRQ
SIRQ_&IRQ Shared_IRQ_Struc <OFFSET32 VIRQ_&IRQ, 1, 0, OFFSET32 Default_Int, 0, \
	OFFSET32 Default_EOI, OFFSET32 Default_Mask, OFFSET32 Default_Iret>
	ENDM


;******************************************************************************
;		    I N I T I A L I Z A T I O N   D A T A
;******************************************************************************

VxD_IDATA_SEG

EXTRN	VPICD_IRQ9_Global_Str:BYTE
EXTRN	VPICD_Cant_Init_Str:BYTE


Begin_VxD_IO_Table VPICD_IO_Table
	VxD_IO	MP0, VPICD_Trap_MP0
	VxD_IO	MP1, VPICD_Trap_MP1
IFNDEF PCXT
	VxD_IO	SP0, VPICD_Trap_SP0
	VxD_IO	SP1, VPICD_Trap_SP1
ENDIF
End_VxD_IO_Table VPICD_IO_Table



VPICD_Int_Hook_Table LABEL DWORD
	dd	OFFSET32 Hw_IRQ_0
	dd	OFFSET32 Hw_IRQ_1
	dd	OFFSET32 Hw_IRQ_2
	dd	OFFSET32 Hw_IRQ_3
	dd	OFFSET32 Hw_IRQ_4
	dd	OFFSET32 Hw_IRQ_5
	dd	OFFSET32 Hw_IRQ_6
	dd	OFFSET32 Hw_IRQ_7
IFNDEF PCXT
	dd	OFFSET32 Hw_IRQ_8
	dd	OFFSET32 Hw_IRQ_9
	dd	OFFSET32 Hw_IRQ_10
	dd	OFFSET32 Hw_IRQ_11
	dd	OFFSET32 Hw_IRQ_12
	dd	OFFSET32 Hw_IRQ_13
	dd	OFFSET32 Hw_IRQ_14
	dd	OFFSET32 Hw_IRQ_15
ENDIF


VPICD_Initial_Requests	dw	0		; Default requests

VxD_IDATA_ENDS



;******************************************************************************
;			    L O C A L	D A T A
;******************************************************************************

VxD_LOCKED_DATA_SEG
	ALIGN	4
;
; "Register" declarations
;
VPICD_Phys_IMR		dw	-1		; All masked
VPICD_Phys_ISR		dw	0		; None physically in service
VPICD_Hardware_IRR	dw	-1		; All IRQs use hardware IRR
VPICD_Def_IMR		dw	?		; Default mask value
VPICD_Inst_Swap_Mask	dw	0		; Masked at instance page swap



	ALIGN	4
;
;   Offset of procedure to call after every hardware interrupt.
;
VPICD_Hw_Int_Filter	dd	OFFSET32 VPICD_Bogus_Hw_Filter

;
;   Used to store list handle for allocating shared IRQ handles
;
VPICD_SIRQ_Alloc_List	dd	?

;
; Virtual IRQs
; WARNING -- These must be declared in order from IRQ 0 --> Last IRQ
; The real IRQ handles must be declared first and then the SIRQ handles
;
IFDEF PCXT

IRP IRQ_Number, <0,1,2,3,4,5,6,7>
	VIRQ_Gen IRQ_Number
ENDM
IRP IRQ_Number, <0,1,2,3,4,5,6,7>
	SIRQ_Gen IRQ_Number
ENDM

ELSE

IRP IRQ_Number, <0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15>
	VIRQ_Gen IRQ_Number
ENDM
IRP IRQ_Number, <0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15>
	SIRQ_Gen IRQ_Number
ENDM
	.ERRNZ VIRQ_8-VIRQ_0-(SIZE VIRQ_Struc * PIC_IRQ_Slave_Begin)

ENDIF





PURGE VIRQ_Gen
PURGE SIRQ_Gen

;
; Cross reference from priority to IRQ handle.
;
IFNDEF PCXT					; Non-PC/XTs only
VPICD_Priority_XRef LABEL DWORD
	dd	OFFSET32 VIRQ_0 	   ; Highest priority
	dd	OFFSET32 VIRQ_1
	dd	OFFSET32 VIRQ_2
	dd	OFFSET32 VIRQ_8
	dd	OFFSET32 VIRQ_9
	dd	OFFSET32 VIRQ_10
	dd	OFFSET32 VIRQ_11
	dd	OFFSET32 VIRQ_12
	dd	OFFSET32 VIRQ_13
	dd	OFFSET32 VIRQ_14
	dd	OFFSET32 VIRQ_15
	dd	OFFSET32 VIRQ_3
	dd	OFFSET32 VIRQ_4
	dd	OFFSET32 VIRQ_5
	dd	OFFSET32 VIRQ_6
	dd	OFFSET32 VIRQ_7 	   ; Lowest priority
ENDIF

;
; IRQ_Convert table used for quick conversion of IRQ number to IRQ handle.
; This could easily be replaced by an IMUL but this was done purely for SPEED.
;
IFDEF PCXT
VPICD_Priority_XRef LABEL DWORD 		; On an XT priority = IRQ #
ENDIF

VPICD_IRQ_Convert LABEL DWORD
	dd	OFFSET32 VIRQ_0
	dd	OFFSET32 VIRQ_1
	dd	OFFSET32 VIRQ_2
	dd	OFFSET32 VIRQ_3
	dd	OFFSET32 VIRQ_4
	dd	OFFSET32 VIRQ_5
	dd	OFFSET32 VIRQ_6
	dd	OFFSET32 VIRQ_7
IFNDEF PCXT
	dd	OFFSET32 VIRQ_8
	dd	OFFSET32 VIRQ_9
	dd	OFFSET32 VIRQ_10
	dd	OFFSET32 VIRQ_11
	dd	OFFSET32 VIRQ_12
	dd	OFFSET32 VIRQ_13
	dd	OFFSET32 VIRQ_14
	dd	OFFSET32 VIRQ_15
ENDIF


;
; Offset into VM control block for VPICD
;
VPICD_CB_Offset 	dd	?

IFNDEF PCXT
VPICD_Slave_Descriptor LABEL DWORD
	VPICD_IRQ_Descriptor <2,VPICD_Opt_Read_Hw_IRR, OFFSET32 VPICD_Slave_Error,0, OFFSET32 Default_Cascade_EOI,0, OFFSET32 VPICD_Slave_Error>

EXTRN Orig_V86_Int_0Ah_Vector:DWORD
EXTRN Orig_V86_Int_71h_Vector:DWORD
EXTRN Orig_PM_Int_0Ah_Vector:FWORD
EXTRN Orig_PM_Int_71h_Vector:FWORD
EXTRN Def_Int_PM_Set_Vec_Chain:DWORD
ENDIF

VxD_LOCKED_DATA_ENDS




PAGE
;******************************************************************************
;		   I N I T I A L I Z A T I O N	 C O D E
;******************************************************************************

VxD_ICODE_SEG


;******************************************************************************
;
;   VPICD_Sys_Critical_Init
;
;   DESCRIPTION:
;	This routine reprograms the
;	physical PIC, initializes system VM control block, and virtualizes
;	the slave cascade IRQ (IRQ 2).
;
;   ENTRY:
;	EBX = VM1's handle
;
;   EXIT:
;	Carry clear (all errors are fatal)
;
;   USES:
;	Nothing
;
;   ASSUMES:
;	Interrupts have been (and still are) disabled.
;
;==============================================================================

BeginProc VPICD_Sys_Critical_Init

	Assert_Ints_Disabled

	push	ebx				; Save system VM's handle

;
; Allocate part of each VMs control block for the PIC
;
	VMMcall _Allocate_Device_CB_Area, <<SIZE VM_PIC_Struc>, 0>
	test	eax, eax
	jnz	SHORT VPICD_SI_Got_CB_Area
	Debug_Out "VPICD ERROR:  Could not allocate control block area"
VPICD_Init_Mem_Error:
	VMMjmp	Fatal_Memory_Error
VPICD_SI_Got_CB_Area:
	mov	[VPICD_CB_Offset], eax

;
; Read the interrupt request regiters for master and slave PICs
;
	mov	al, OCW3_Rd_IRR 		; Read IRR command
	out	MP0, al 			; Send to master PIC
	IO_Delay
IFDEF PCXT
	in	al, MP0 			; Read the IRR
	movzx	eax, al
ELSE
	out	SP0, al 			; Send to slave PIC
	IO_Delay
	in	al, SP0 			; AL = Slave PIC IRR
	mov	ah, al				; AH = Slave PIC IRR
	IO_Delay
	in	al, MP0 			; AL = Master PIC IRR
	and	al, NOT (1 SHL PIC_IRQ_Cascade) ; AX = All IRQs EXCEPT 2
ENDIF
	mov	[VPICD_Initial_Requests], ax	; Save for first VM created

;
; Initialize VPIC default mask registers
;
IFNDEF PCXT
	IO_Delay
	in	al, SP1 			; AL = Slave mask
	mov	ah, al
ENDIF
	IO_Delay
	in	al, MP1 			; AX = Physical mask
	mov	[VPICD_Def_IMR], ax		; Save it

;
; Init PICs to desired configuration
;
	mov	al, PIC1_ICW1_Val		; ICW1 for master
	out	MP0, al
	IO_Delay
	mov	al, PIC1_ICW2_Init		; Initial int vector for master
	out	MP1, al
	IO_Delay
	mov	al, PIC1_ICW3_Val		; ICW3 for master
	out	MP1, al
	IO_Delay
	mov	al, PIC1_ICW4_Val		; ICW4 for master
	out	MP1, al
	IO_Delay
	mov	al, PIC1_OCW3_Prot_Mode 	; OCW3 for master
	out	MP0, al

IFNDEF PCXT
	IO_Delay
	mov	al, PIC2_ICW1_Val		; ICW1 for slave
	out	SP0, al
	IO_Delay
	mov	al, PIC2_ICW2_Init		; Initial int vector for slave
	out	SP1, al
	IO_Delay
	mov	al, PIC2_ICW3_Val		; ICW3 for slave
	out	SP1, al
	IO_Delay
	mov	al, PIC2_ICW4_Val		; ICW4 for slave
	out	SP1, al
	IO_Delay
	mov	al, PIC2_OCW3_Prot_Mode 	; OCW3 for slave
	out	SP0, al
ENDIF

;
; Loop to initialize virtual IRQs
;
	xor	ebx, ebx			; EBX = IRQ #
	mov	eax, OFFSET32 VIRQ_0		; EAX = Handle for IRQ 0
VPICD_I_Loop:
	push	eax
	lea	eax, [ebx+PIC1_ICW2_Init]	; EAX = Interrupt to hook
IFNDEF PCXT
	cmp	ebx, PIC_IRQ_Slave_Begin	; Q: On the slave?
	jb	SHORT VPICD_I_Hook_Int		;    N: EAX is correct
	lea	eax, [ebx+PIC2_ICW2_Init-PIC_IRQ_Slave_Begin]; Y: Use slave ICW2
VPICD_I_Hook_Int:
ENDIF
	pushad
	VMMcall Get_Fault_Hook_Addrs
	or	edx, esi
	or	edx, edi
	jz	SHORT VPICD_I_Vectors_Free
	Debug_Out "VPICD ERROR:  Hardware fault #AL hooked by another device!"
	call	VPICD_Sys_Critical_Exit
	Fatal_Error <OFFSET32 VPICD_Cant_Init_Str>
VPICD_I_Vectors_Free:
	popad

	mov	esi, VPICD_Int_Hook_Table[ebx*4]
	VMMcall Hook_V86_Fault
	mov	esi, VPICD_Int_Hook_Table[ebx*4]
	VMMcall Hook_PM_Fault
	mov	esi, VPICD_Int_Hook_Table[ebx*4]
	VMMcall Hook_VMM_Fault
	pop	eax

	bt	[VPICD_Def_IMR], bx		; Q: This IRQ masked?
	jnc	SHORT VPICD_I_Alloc_Call_Back	;    N: Globally owned
	mov	[eax.IRQ_Owner], DI_Not_Owned	;    Y: Will be locally owned

;
; Allocate the call-back break points for hooking IRETs.
;
VPICD_I_Alloc_Call_Back:
	mov	edx, eax

	mov	esi, OFFSET32 VPICD_IRET_V86_From_V86
	VMMcall Allocate_V86_Call_Back
	jc	VPICD_Init_Mem_Error
	mov	[edx.IRQ_Break_Point_Tab][0*4], eax

	mov	esi, OFFSET32 VPICD_Set_VxD_V86_From_V86
	VMMcall Allocate_V86_Call_Back
	jc	VPICD_Init_Mem_Error
	mov	[edx.IRQ_Break_Point_Tab][1*4], eax

	mov	esi, OFFSET32 VPICD_IRET_PM_From_PM
	VMMcall Allocate_PM_Call_Back
	jc	VPICD_Init_Mem_Error
	mov	[edx.IRQ_Break_Point_Tab][2*4], eax

	mov	esi, OFFSET32 VPICD_Set_VxD_PM_From_PM
	VMMcall Allocate_PM_Call_Back
	jc	VPICD_Init_Mem_Error
	mov	[edx.IRQ_Break_Point_Tab][3*4], eax

	mov	esi, OFFSET32 VPICD_IRET_PM_From_V86
	VMMcall Allocate_PM_Call_Back
	jc	VPICD_Init_Mem_Error
	mov	[edx.IRQ_Break_Point_Tab][4*4], eax

	mov	esi, OFFSET32 VPICD_Set_VxD_PM_From_V86
	VMMcall Allocate_PM_Call_Back
	jc	VPICD_Init_Mem_Error
	mov	[edx.IRQ_Break_Point_Tab][5*4], eax

	mov	esi, OFFSET32 VPICD_IRET_V86_From_PM
	VMMcall Allocate_V86_Call_Back
	jc	VPICD_Init_Mem_Error
	mov	[edx.IRQ_Break_Point_Tab][6*4], eax

	mov	esi, OFFSET32 VPICD_Set_VxD_V86_From_PM
	VMMcall Allocate_V86_Call_Back
	jc	VPICD_Init_Mem_Error
	mov	[edx.IRQ_Break_Point_Tab][7*4], eax


	mov	eax, edx
;
; Loop through all IRQs
;
	add	eax, SIZE VIRQ_Struc		; EAX = Handle for next IRQ
	inc	ebx				; Next IRQ #
	cmp	ebx, PIC_Last_IRQ		; Q: All done?
	jbe	VPICD_I_Loop			;    N: Do it again

;
; Allocate a list handle to allocate shared IRQ handles from.  Note that
; we only use the list to allocate nodes from since they can be dynamically
; allocated.  We do not use the list for any other purpose than to allocate
; nodes.
;
	mov	eax, LF_Async OR LF_Alloc_Error
	mov	ecx, SIZE Shared_IRQ_Struc	; Nodes are this size
	VMMcall List_Create			; Q: Did we allocate the list?
	jc	VPICD_Init_Mem_Error		;    N: Error
	mov	[VPICD_SIRQ_Alloc_List], esi	;    Y: Save handle for later

;
; Initialize VM 1's control block
;
	pop	ebx				; EBX = VM1's handle
	call	VPICD_Create_VM

;
; Initialize trapping of I/O ports
;
	mov	edi, OFFSET32 VPICD_IO_Table	  ; Table of ports
	VMMcall Install_Mult_IO_Handlers	; Install the port traps

;
; Set all protected mode interrupt vectors to interrupt gates so that they
; will disable interrupts.
;
	mov	eax, PIC1_ICW2_Val
	or	edx, -1
	mov	ecx, 8
VPICD_I_Set_Type_Loop1:
	VMMcall Set_PM_Int_Type
	inc	eax
	loopd	VPICD_I_Set_Type_Loop1

;
; All code from this point is for non-PC/XT computers
;
IFNDEF PCXT
	mov	eax, PIC2_ICW2_Val
	or	edx, -1
	mov	ecx, 8
VPICD_I_Set_Type_Loop2:
	VMMcall Set_PM_Int_Type
	inc	eax
	loopd	VPICD_I_Set_Type_Loop2


;
; Virtualize the slave cascade IRQ (IRQ 2) -- Only for NON PC/XTs
;
	mov	edi, OFFSET32 VPICD_Slave_Descriptor
	VxDcall VPICD_Virtualize_IRQ		; (No error return possible)
	VxDcall VPICD_Physically_Unmask 	; Never physically mask this IRQ

	mov	[SIRQ_9.SIRQ_EOI_Proc], OFFSET32 Default_IRQ9_EOI

	cmp	[VIRQ_9.IRQ_Owner], DI_Global
	jne	SHORT VPICD_SCI_No_Auto_Detect

	xor	esi, esi
	mov	edi, OFFSET32 VPICD_IRQ9_Global_Str
	xor	eax, eax
	VMMcall Get_Profile_Boolean
	test	eax, eax
	jnz	SHORT VPICD_SCI_No_Auto_Detect

	mov	[SIRQ_9.SIRQ_Hw_Int_Proc], OFFSET32 Def_Int_IRQ9_Owner_Detect

	mov	eax, DWORD PTR ds:[0Ah*4]
	mov	[Orig_V86_Int_0Ah_Vector], eax
	mov	eax, DWORD PTR ds:[71h*4]
	mov	[Orig_V86_Int_71h_Vector], eax

	mov	eax, 0Ah
	VMMcall Get_PM_Int_Vector
	mov	WORD PTR [Orig_PM_Int_0Ah_Vector+4], cx
	mov	DWORD PTR [Orig_PM_Int_0Ah_Vector], edx
	mov	eax, 71h
	VMMcall Get_PM_Int_Vector
	mov	WORD PTR [Orig_PM_Int_71h_Vector+4], cx
	mov	DWORD PTR [Orig_PM_Int_71h_Vector], edx

	mov	eax, Set_PM_Int_Vector
	mov	esi, OFFSET32 @Def_Int_PM_Vec_Hook
	VMMcall Hook_Device_Service
	mov	[Def_Int_PM_Set_Vec_Chain], esi
VPICD_SCI_No_Auto_Detect:
ENDIF

;
;   Initialize the API handler
;
	call	VPICD_API_Init
	clc
	ret

EndProc VPICD_Sys_Critical_Init


;******************************************************************************
;
;   VPICD_Device_Init
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Sys_VM_Handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VPICD_Device_Init

;
; Request any interrupts for non-virtualized IRQs
;
	xor	edi, edi
	xchg	di, [VPICD_Initial_Requests]
	mov	ax, [VPICD_Def_IMR]
	not	eax
	and	di, ax				; Only request unmasked
VPICD_DI_Loop:					; (global) interrupts
	bsf	eax, edi
	jz	SHORT VPICD_DI_Exit
	btr	edi, eax
	mov	eax, VPICD_IRQ_Convert[eax*4]
	TestMem [eax.IRQ_Flags], IRQF_Virtualized
	jnz	SHORT VPICD_DI_Loop
IFDEF DEBUG
	mov	edx, [eax.IRQ_Number]
	Trace_Out "INITIAL REQUEST FOR IRQ #DL (#EAX)"
ENDIF
	mov	[eax.IRQ_Last_Def_VM], ebx
	mov	eax, [eax.IRQ_Device_List]
	VxDcall VPICD_Set_Int_Request
	jmp	SHORT VPICD_DI_Loop

VPICD_DI_Exit:
	clc
	ret

EndProc VPICD_Device_Init


VxD_ICODE_ENDS


page
;******************************************************************************
;			     V x D   C A L L S
;******************************************************************************

VxD_LOCKED_CODE_SEG


;******************************************************************************
;
;   VPICD_Control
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

BeginProc VPICD_Control

	Control_Dispatch Sys_Critical_Init, VPICD_Sys_Critical_Init
	Control_Dispatch Device_Init, VPICD_Device_Init
	Control_Dispatch Sys_Critical_Exit, <SHORT VPICD_Sys_Critical_Exit>
	Control_Dispatch Create_VM, <SHORT VPICD_Create_VM>
	Control_Dispatch VM_Not_Executeable, <DEBFAR VPICD_Not_Executeable>
IFDEF DEBUG
	Control_Dispatch Debug_Query, VPICD_Debug_Info
ENDIF

	clc
	ret

EndProc VPICD_Control


;******************************************************************************
;
;   VPICD_Sys_Critical_Exit
;
;   DESCRIPTION:
;	We are about to return to real mode.  EOI all pending physical ints
;	and reset the PIC to its default state.
;
;	WARNING:  All pending and in service interrupts will be THROWN AWAY
;		  when the PIC is reprogrammed.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Carry clear if no error
;
;   USES:
;	Nothing
;
;==============================================================================

BeginProc VPICD_Sys_Critical_Exit

	pushfd
	cli

;
; Init PICs to normal AT config
;
	mov	al, PIC1_ICW1_Val		; ICW1 for master
	out	MP0, al
	IO_Delay
	mov	al, PIC1_ICW2_Val		; AT default value for master
	out	MP1, al
	IO_Delay
	mov	al, PIC1_ICW3_Val		; ICW3 for master
	out	MP1, al
	IO_Delay
	mov	al, PIC1_ICW4_Val		; ICW4 for master
	out	MP1, al
	IO_Delay
	mov	al, PIC1_OCW3_Real_Mode 	; OCW3 for master
	out	MP0, al

IFNDEF PCXT
	IO_Delay
	mov	al, PIC2_ICW1_Val		; ICW1 for slave
	out	SP0, al
	IO_Delay
	mov	al, PIC2_ICW2_Val		; AT default value
	out	SP1, al
	IO_Delay
	mov	al, PIC2_ICW3_Val		; ICW3 for slave
	out	SP1, al
	IO_Delay
	mov	al, PIC2_ICW4_Val		; ICW4 for slave
	out	SP1, al
	IO_Delay
	mov	al, PIC2_OCW3_Real_Mode 	; OCW3 for slave
	out	SP0, al
ENDIF

;
; Reset PIC masks back to startup values
;
	mov	ax, [VPICD_Def_IMR]
	out	MP1,al				; Reset master PIC mask
IFNDEF PCXT
	IO_Delay
	mov	al,ah
	out	SP1,al				; Reset slave PIC mask
ENDIF

	popfd
	clc
	ret

EndProc VPICD_Sys_Critical_Exit


;******************************************************************************
;
;   VPICD_Create_VM
;
;   DESCRIPTION:
;	Initializes the virtual PIC state for a new VM.
;
;   ENTRY:
;	EBX = Handle of VM being created
;
;   EXIT:
;	Carry set if error.
;
;   USES:
;	Flags
;
;   ASSUMES:
;	VM handle in EBX is valid.
;
;==============================================================================

BeginProc VPICD_Create_VM

	pushfd
	cli					; Critical section

;
; Init state of local Master & Slave PIC for this VM
;
	mov	edi, ebx
	add	edi, [VPICD_CB_Offset]
	mov	[edi.VM_PIC_IMR], -1
IFDEF PCXT
	mov	[edi.VM_PIC_Base_Int], PIC1_ICW2_VAL
ELSE
	mov	[edi.VM_PIC_Base_Int], PIC1_ICW2_VAL + (PIC2_ICW2_VAL SHL 8)
ENDIF

;
; Set the new VMs virtual mask to startup default mask
;
	mov	ax, [VPICD_Def_IMR]		; Default mask register
	mov	si, -1				; DON'T tell VxD about mask
	push	ebx
	call	VPICD_Set_Virt_Mask		; MAY change the phys mask
	pop	ebx				; (Trashes every reg!)

	popfd
	clc
	ret					; No error

EndProc VPICD_Create_VM


;******************************************************************************
;
;   VPICD_Not_Executeable
;
;   DESCRIPTION:
;	Resets the state of a VMs virtual PIC to all IRQs masked.  It will
;	also clear any interrupt request that is pending for the VM.  The
;	debugging version will crash if an interrupt is requested.
;
;   ENTRY:
;	EBX = Handle of VM being destroyed
;
;   EXIT:
;	Carry set if error.
;
;   USES:
;	Nothing
;
;==============================================================================

BeginProc VPICD_Not_Executeable

	Assert_VM_Handle ebx

	pushfd
	cli					; Critical section

;
; Mask every IRQ for this VM
;
	push	ebx				; Save VM handle
	mov	ax, -1				; Mask all IRQs
	mov	si, ax				; Don't tell VxD about mask change
	call	VPICD_Set_Virt_Mask		; (Trashes every register!)
	pop	ebx				; Restore VM handle

;
; Set the event scheduled flag to non-zero so that no more events will be
; scheduled for this dead VM.  Cancel any outstanding event.
;
	mov	edi, [VPICD_CB_Offset]		; EDI+EBX -> Per-VM data
	mov	esi, -1 			; Set new handle to -1
	xchg	esi, [ebx+edi.VM_PIC_SC_Handle] ; Get event handle if any
	VMMcall Cancel_Global_Event		; Cancel it (0 ok)


;
; Reset any interrupts that have been requested for this VM
;
	mov	esi, ebx			; ESI = VM handle
	add	esi, edi			; ESI -> VM's CB structure
	mov	eax, OFFSET32 VIRQ_0		; EAX = First IRQ handle
	xor	ecx, ecx			; ECX = IRQ #
VPICD_NE_Clear_Loop:
	cmp	[eax.IRQ_Owner], DI_Global	; Q: Is IRQ globally owned?
	jne	SHORT VPICD_NE_Test_Owner	;    N: May throw int away

	TestMem [eax.IRQ_Flags], IRQF_Shared
	jnz	SHORT VPICD_NE_Do_Global_Stuff
	TestMem [eax.IRQ_Flags], IRQF_Virtualized
	jnz	SHORT VPICD_NE_Next_IRQ 	;    Y: Other VxD can handle

;
;   Check to see if default interrupt handler has requested int on this IRQ
;
VPICD_NE_Do_Global_Stuff:
	TestMem [esi.VM_PIC_Dev_Requests][ecx*4], 1 ; Q: Request set for def int
	jz	SHORT VPICD_NE_Next_IRQ 	    ;	 N: Good!

	Trace_Out "WARNING:  Global IRQ #CL requested for destroyed VM"
	Trace_Out "          Interrupt will be requested for system VM"
	push	ebx
	VMMcall Get_Sys_VM_Handle		;    Y: Give it to system VM
	mov	[eax.IRQ_Last_Def_VM], ebx	; Set default to system VM
	push	ecx
	push	eax
	mov	eax, [eax.IRQ_Device_List]
VPICD_NE_Find_Def_SIRQ:
	mov	ecx, [eax.SIRQ_Next_Device]
	jecxz	SHORT VPICD_NE_Have_Default
	mov	eax, ecx
	jmp	VPICD_NE_Find_Def_SIRQ

VPICD_NE_Have_Default:
	VxDcall VPICD_Set_Int_Request
	pop	eax
	pop	ecx
	pop	ebx
	jmp	SHORT VPICD_NE_Next_IRQ

;
;   Ignore shared non-global virtualized IRQs
;
VPICD_NE_Test_Owner:
	TestMem [eax.IRQ_Flags], IRQF_Virtualized
	jnz	SHORT VPICD_NE_Next_IRQ 	;    Y: Other VxD can handle

	cmp	[eax.IRQ_Owner], ebx		; Q: Does dead VM own it?
	jne	SHORT VPICD_NE_Next_IRQ 	;    N: Ignore it
	pushad					;    Y: Toss it
	mov	eax, [eax.IRQ_Device_List]
	VxDcall VPICD_Phys_EOI
	xor	ecx, ecx
	dec	ecx
	call	Default_MASK			; "Unown" this IRQ now
	popad					; (Default_Mask trashes regs)

VPICD_NE_Next_IRQ:
	add	eax, SIZE VIRQ_Struc		; EAX = Next IRQ handle
	inc	ecx
	cmp	ecx, PIC_Last_IRQ
	jbe	VPICD_NE_Clear_Loop

	popfd
	clc					; No error
	ret

EndProc VPICD_Not_Executeable


;******************************************************************************
;			I N T E R N A L   C O D E
;******************************************************************************

;******************************************************************************
;
;   VPICD_Set_Virt_Mask
;
;   DESCRIPTION:
;
;   ENTRY:
;	 AL = Master PIC mask
;	 AH = Slave PIC mask
;	EBX = VM handle
;	ESI = 0 if VxD should be told about mask changes
;	      Interrupts WILL BE ENABLED during this procedure if ESI = 0
;	    = -1 if VxD should NOT be informed about mask changes
;
;   EXIT:
;	Physical mask changed -- All registers trashed
;	Interrupts disabled
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, EBP
;
;   ASSUMES:
;	Interrupts are disabled
;
;==============================================================================

BeginProc VPICD_Set_Virt_Mask, High_Freq

	Assert_VM_Handle ebx			; Debugging
	Assert_Ints_Disabled

	mov	edi, ebx
	add	edi, [VPICD_CB_Offset]
	shl	esi, 10h
IFDEF PCXT
	movzx	ecx, al
	mov	si, cx
	xchg	cl, BYTE PTR [edi.VM_PIC_IMR]
ELSE
	movzx	ecx, ax
	mov	si, cx
	xchg	cx, [edi.VM_PIC_IMR]
ENDIF
	xor	cx, si				; ECX = All masks that changed
	jz	VPICD_SVM_Exit			; If none changed return now
;
; Change the EFFECTIVE IMR
;
IFNDEF PCXT
	test	al, (1 SHL PIC_IRQ_Cascade)	; Q: Is the slave masked?
	jz	SHORT VPICD_SVM_Set_Eff_Mask	;    N: Effective = Virtual mask
	mov	ah, -1				;    Y: Mask off entire slave
VPICD_SVM_Set_Eff_Mask:
ENDIF
	mov	[edi.VM_PIC_Eff_IMR], ax	; Save the effective virt mask

;
; Loop through all mask changes
;
VPICD_SVM_Mask_Loop:
	bsf	edi, ecx			; EDI = First IRQ that changed
	jz	VPICD_SVM_Done			; If none then exit
	btr	ecx, edi			; Don't want to hit this again

	mov	eax, VPICD_IRQ_Convert[edi*4]	; EAX = IRQ handle

	bt	esi, edi			; Q: Is IRQ masked?
	jnc	SHORT VPICD_SVM_Unmask		;    N: Unmask the sucker
	dec	[eax.IRQ_Unmask_Count]		; Q: Masked by ALL VMs?
	jnz	SHORT VPICD_SVM_Adjust_Phys	;    N: Don't phys mask it
	TestMem [eax.IRQ_Flags], IRQF_Auto_Masking ; Y: Q: Using auto-masking?
	jz	SHORT VPICD_SVM_Adjust_Phys	;	   N: Don't phys mask
	mov	dx, [eax.IRQ_Reg_Mask]		;	   Y: Physically mask
	or	[VPICD_Phys_IMR], dx
	jmp	SHORT VPICD_SVM_Adjust_Phys

VPICD_SVM_Unmask:
	inc	[eax.IRQ_Unmask_Count]		; One more VM unmasked
	TestMem [eax.IRQ_Flags],IRQF_Auto_Masking;Q: Using auto-masking?
	jz	SHORT VPICD_SVM_Adjust_Phys	;    N: Don't phys unmask
	mov	dx, [eax.IRQ_Reg_Mask]		;    Y: Physically unmask
	not	edx
	and	[VPICD_Phys_IMR], dx

;
; We must ALWAYS set the physical mask before calling any devices since
; it is unacceptable to get an interrupt for an IRQ that is marked as masked.
;
VPICD_SVM_Adjust_Phys:
	push	eax
	VPICD_Set_Phys_Mask			; (Uses EAX)
	pop	eax

;
; Now tell the virtual device about this mask change if necessary
;
	test	esi, 0FFFF0000h 		; Q: Should VxD be called?
	jnz	VPICD_SVM_Mask_Loop		;    N: Loop

;
; We need to call every device that has hooked the IRQ
;
	pushad
	xor	ecx, ecx			; ECX = 0 (Assume unmasking)
	bt	esi, edi			; Q: Masking IRQ?
	rcl	ecx, 1				;    Y: ECX <> 0
	mov	eax, [eax.IRQ_Device_List]	; EAX -> First device on IRQ
VPICD_SVM_Call_Loop:
	cmp	[eax.SIRQ_Mask_Proc], 0 	; Q: Any mask proc for device?
	je	SHORT VPICD_SVM_Next_Device	;    N: Try next device
	push	eax				; These might be trashed
	push	ebx
	push	ecx
	call	[eax.SIRQ_Mask_Proc]		; Call the mask procedure
	cli
	pop	ecx				; Restore important registers
	pop	ebx
	pop	eax
VPICD_SVM_Next_Device:
	mov	eax, [eax.SIRQ_Next_Device]	; EAX -> Next device in list
	test	eax, eax			; Q: End of list?
	jnz	VPICD_SVM_Call_Loop		;    N: Call next mask routine
	popad					;    Y: Test for more changes
	jmp	VPICD_SVM_Mask_Loop

VPICD_SVM_Done:
;
; Adjust the VM's priority boost IFF ESI = 0 on entry to this proc
;
	test	esi, 0FFFF0000h 		; Q: Should pri be adjusted
	jnz	SHORT VPICD_SVM_Exit		;    N: Run away!  Get out!
						;    Y: Adjust priority now
	mov	edx, ebx
	VMMcall Get_Cur_VM_Handle
	xchg	edx, ebx			; EDX = Current, EBX = VM to adj
	mov	ebp, [edx.CB_Client_Pointer]	; EBP -> Cur client regs
	mov	edi, ebx
	add	edi, [VPICD_CB_Offset]		; EDI -> Per VM data for EBX
	call	VPICD_Adjust_Pri_Boost		; Enables interrupts!
	cli					; Turn 'em back off

VPICD_SVM_Exit:
	ret

EndProc VPICD_Set_Virt_Mask


;******************************************************************************
;
;   VPICD_State_Change_Event
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Cur_VM_Handle (not used by this procedure)
;	EBP -> Client pointer
;	EDX = VM handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

;******************************************************************************
;
;   VPICD_Adjust_Pri_Boost
;
;   DESCRIPTION:
;	This procedure is called when any of the following happens:
;	    An interrupt request changes (is set or cleared)
;	    A VM changes it's Interrupt Mask Register
;	    An interrupt is EOIed
;	    An interrupt IRETs
;	The specified VMs priority will be adjusted
;
;   ENTRY:
;	EDX = Current VM handle
;	EBP -> Client register struc for CURRENT VM
;	EBX =  Handle of VM to adjust
;	EDI -> VPICD control block structure for VM
;
;   EXIT:
;	Interrupts are ENABLED!
;
;   USES:
;	Every register except EBP.
;
;==============================================================================


BeginProc VPICD_State_Change_Event, High_Freq

	Assert_Cur_VM_Handle ebx
	Assert_VM_Handle     edx
	Assert_Ints_Enabled

	cli
	xchg	ebx, edx			; EBX = VM handle to adj/EDX=Cur
	mov	edi, ebx
	add	edi, [VPICD_CB_Offset]		; EDI -> Per VM PIC data
	mov	[edi.VM_PIC_SC_Handle], 0	; No event to cancel

	jmp	SHORT VPICD_APB_Event_Entry

;------------------------------------------------------------------------------

BeginProc VPICD_Adjust_Pri_Boost

	Assert_Cur_VM_Handle edx		; Debugging
	Assert_Client_Ptr    ebp
	Assert_VM_Handle     ebx
	Assert_Ints_Disabled

	xor	esi, esi
	xchg	[edi.VM_PIC_SC_Handle], esi	; Reset any event handle
	test	esi, esi			; Q: Event pending?
	jz	SHORT VPICD_APB_Event_Entry	;    N: Good!
	VMMcall Cancel_Global_Event		;    Y: Cancel it

;
;   Event procedure jumps here
;
VPICD_APB_Event_Entry:
	cmp	[edi.VM_PIC_Int_Sched], TRUE	; Q: Interrupt already sched?
	je	SHORT VPICD_APB_Quick_Exit	;    Y: Nothing to do

	mov	cx, [edi.VM_PIC_ISR]		; CX = In service register
	mov	ax, [edi.VM_PIC_Eff_IMR]	; AX = Effective mask
	or	eax, ecx			; AX = Masks + In service
	not	eax				; Invert masks
	and	ax, [edi.VM_PIC_IRR]		; Q: Any req not masked?
	jz	SHORT VPICD_APB_Determine_Boost ;    N: Fine - Adjust Pri
						;    Y: Schedule it

	mov	[edi.VM_PIC_Int_Sched], TRUE	; Set flag to avoid rescheduling
	cmp	ebx, edx			; Q: For the current VM
	je	SHORT VPICD_APB_Current_VM	;    Y: Do quick code
	mov	edx, ebx			; Want to adjust this guy
	mov	esi, OFFSET32 VPICD_Wait_For_STI;Call this procedure
	VMMcall Schedule_VM_Event		; Do it as soon as possible
	jmp	SHORT VPICD_APB_Determine_Boost

VPICD_APB_Current_VM:
	push	OFFSET32 VPICD_Wait_For_STI	; "Return" to this label

;
;   NOTE:  The following code relys on the fact that the low word of
;	   the Time_Critical_Boost equate is ZERO for the compare with
;	   the number of pending IRETs.
;
VPICD_APB_Determine_Boost:
	sti					; INTERRUPTS ON!

	.ERRNZ	Time_Critical_Boost AND 0FFFFh
	mov	esi, Time_Critical_Boost*2	; Assume IRET is pending
	cmp	[edi.VM_PIC_Total_Pend_IRETs],si; Q: Any IRETs pending?
	ja	SHORT VPICD_APB_Set_Boost	;    Y: Set big ole' boost
	shr	esi, 1				;    N: Try a lower boost
	or	ax, cx				; Q: Any requests or in serv?
	jnz	SHORT VPICD_APB_Set_Boost	;    Y: Boost pretty high
	xor	esi, esi			;    N: No boost at all

VPICD_APB_Set_Boost:
	mov	eax, esi
	xchg	esi, [edi.VM_PIC_Pri_Boost]	; Set new & get old boost
	sub	eax, esi			; EAX = Boost change
	jz	SHORT VPICD_APB_Exit		; If no change exit
	VMMjmp	Adjust_Exec_Priority		; otherwise set a new priority

VPICD_APB_Quick_Exit:
	sti
VPICD_APB_Exit:
	ret

EndProc VPICD_Adjust_Pri_Boost

EndProc VPICD_State_Change_Event


;******************************************************************************
;
;   VPICD_Wait_For_STI
;
;   DESCRIPTION:
;	This procedure is either called as an event or called directly from
;	VPICD_State_Change_Event.  If VM interrupts are enabled it will jump
;	to VPICD_Simulate_Int.	If they are not, then it will schedule an
;	int-enable call-back.
;
;   ENTRY:
;	EBX = Cur_VM_Handle
;	EDX = Cur_VM_Handle
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc VPICD_Wait_For_STI, High_Freq

	Assert_Cur_VM_Handle ebx
	Assert_Cur_VM_Handle edx
	Assert_Client_Ptr ebp

	TestMem [ebp.Client_EFlags], IF_Mask
	jnz	SHORT VPICD_Simulate_Int

	mov	esi, OFFSET32 VPICD_Test_Correct_VM
	VMMjmp	Call_When_VM_Ints_Enabled

EndProc VPICD_Wait_For_STI


;******************************************************************************
;
;   VPICD_Test_Correct_VM
;
;   DESCRIPTION:
;	This procedure is called whenever interrupts are enabled in any VM.
;	If the event was scheduled for the current VM then VPICD_Simulate_Int
;	will be executed.  Otherwise, a new event is scheduled for
;	VPICD_Wait_For_STI in the appropriate VM.
;
;   ENTRY:
;	EBX = Cur_VM_Handle
;	EDX = VM handle for VM that needs to have interrupt simulated
;	EBP -> Client register structure
;
;   EXIT:
;	None
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

BeginProc VPICD_Test_Correct_VM

IFDEF DEBUG
	Assert_Cur_VM_Handle ebx
	Assert_VM_Handle edx

	TestMem [ebp.Client_EFlags], IF_Mask
	jnz	SHORT VPICD_TCV_Int_State_OK
	Debug_Out "ERROR:  Entered VPICD_Test_Correct_VM with VM ints disabled."
VPICD_TCV_Int_State_OK:
ENDIF

	cmp	ebx, edx			; Q: Are we in the right VM?
	je	SHORT VPICD_Simulate_Int	;    Y: Good!
						;    N: Kind 'o strange!
	Debug_Out "VPICD int enable event in incorrect VM.  Re-scheduling event for VM #EDX -- Tell RalphL"
	mov	ebx, edx
	mov	esi, OFFSET32 VPICD_Wait_For_STI
	VMMjmp	Schedule_VM_Event

EndProc VPICD_Test_Correct_VM


;******************************************************************************
;
;   VPICD_Simulate_Int
;
;   DESCRIPTION:
;	This is it!  The point of the entire device is to make this procedure
;	work properly.	This code switches to the proper mode and simulates
;	an interrupt into the current VM.
;
;   ENTRY:
;	EBX = Cur VM handle
;	EBP -> Client register structure
;	Interrupts are enabled in current VM (VM EBX)
;
;   EXIT:
;	None
;
;   USES:
;	EAX, EBX, ECX, EDX, ESI, EDI, Flags
;
;==============================================================================

VxD_LOCKED_DATA_SEG

VPICD_Set_Mode_Table LABEL DWORD
	dd	OFFSET32 VPICD_SI_V86_To_V86
	dd	OFFSET32 VPICD_SI_PM_To_PM
	dd	OFFSET32 VPICD_SI_V86_To_PM
	dd	OFFSET32 VPICD_SI_PM_To_V86

VxD_LOCKED_DATA_ENDS



BeginProc VPICD_Simulate_Int, High_Freq

	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp
	Assert_Ints_Enabled

	cli
	mov	edi, ebx
	add	edi, [VPICD_CB_Offset]		; EDI -> Per VM PIC data

;
; Find out if there are any interrupts that are possible to simulate.
; This is any interrupt that is requested, not in service, and not masked.
;
	movzx	eax, [edi.VM_PIC_Eff_IMR]	; AX = Effective mask
	not	ax				; Invert masks
	and	ax, [edi.VM_PIC_IRR]		; AX = Requested & not masked
	movzx	ecx, [edi.VM_PIC_ISR]
	not	cx				; CX = All not in service
	and	ax, cx				; Q: Any not in service?
	jz	VPICD_SI_Adjust_Priority	;    N: Adjust priority down
						;    Y: Try to simulate it
;
; Now make sure the priority of the interrupt is higher than any now in service
;
	VPICD_Prioritize_Reg a			; Prioritize requests
	bsf	eax, eax			; EAX = Highest pri pending
	not	cx				; Restore original ISR
	jecxz	SHORT VPICD_SI_Pri_OK		; If none in service then OK
	VPICD_Prioritize_Reg c			; Prioritize In Service Register
	bsf	ecx, ecx			; ECX = Highest pri in service
	cmp	ecx, eax			; Q: In service >= requested?
	jbe	VPICD_SI_Exit			;    Y: Can't simulate int

;
; POINT OF NO RETURN!  This interrupt WILL BE SIMULATED NOW!
;
VPICD_SI_Pri_OK:
	mov	edx, VPICD_Priority_Xref[eax*4] ; EDX = IRQ handle
	mov	eax, [edx.IRQ_Number]		; EAX = IRQ number (was PRI)
	mov	cx, [edx.IRQ_Reg_Mask]		; CX = Register mask
	or	[edi.VM_PIC_ISR], cx		; Int is now in service

;
; Call all the devices to tell them about the interrupt
;
	push	edx
	mov	edx, [edx.IRQ_Device_List]
VPICD_SI_Device_Loop:
	cmp	[edx.SIRQ_Virt_Int_Proc], 0
	je	SHORT VPICD_SI_Test_Next_Device
	pushad
	mov	eax, edx
	call	[eax.SIRQ_Virt_Int_Proc]
	popad

VPICD_SI_Test_Next_Device:
	mov	edx, [edx.SIRQ_Next_Device]
	test	edx, edx
	jnz	SHORT VPICD_SI_Device_Loop

;
; Convert IRQ number into interrupt vector number
;
IFDEF PCXT
	add	al, BYTE PTR [edi.VM_PIC_Base_Int]
ELSE
	xor	ecx, ecx
	.ERRNZ PIC_IRQ_Slave_Begin-8
	btr	eax, 3
	jnc	SHORT VPICD_SI_Get_Base_Int
	inc	ecx
	SetFlag [edi.VM_PIC_ISR], <(1 SHL PIC_IRQ_Cascade)>
VPICD_SI_Get_Base_Int:
	add	al, BYTE PTR [edi.VM_PIC_Base_Int][ecx]
ENDIF

;
; Determine if we need to change modes
;
	xor	esi, esi
	mov	ecx, [ebx.CB_VM_Status]
	TestReg ecx, VMStat_PM_App
	jz	SHORT VPICD_SI_Test_Mode

	push	ecx
	VMMcall Get_PM_Int_Vector		; Zero flag set if not hooked
	pop	ecx				; EDX is trashed!
	jz	SHORT VPICD_SI_Test_Mode	; If not hooked then V86 mode
	mov	esi, VMStat_PM_Exec		; else go to PMode

VPICD_SI_Test_Mode:
	xor	ecx, esi
	shr	ecx, VMStat_PM_Exec_Bit
	and	ecx, 1

;
; Now determine if this is the FIRST IRET we are going to hook
;
	pop	edx
	mov	esi, [edx.IRQ_Number]
	cmp	[edi.VM_PIC_Pending_Iret][esi*2], 1 ; Carry clear if iret pending
	jc	SHORT VPICD_SI_Base_Int

;
;   We've already hooked the IRET for this interrupt.  This is a nested
;   interrupt.	However, if we are doing anything except reflecting
;   it from V86 mode TO V86 mode (no PM handler and did not start in PM)
;   then we must hook the IRET.  If we are changing modes we need to see
;   the IRET to change it back.  If we are in PM then we need to see the
;   IRET to re-enable interrupts.
;
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec  ; Q: In protected mode?
	jnz	SHORT VPICD_SI_Always_Hook	    ;	 Y: Must hook iret
	test	ecx, ecx			    ;	 N: Q: Mode switch
	jz	DEBFAR VPICD_SI_Simulate_Int	    ;	    N: Don't hook iret

VPICD_SI_Always_Hook:
	push	eax
	jmp	SHORT VPICD_SI_Hook_IRET

;
; Base IRET hook.  Schedule a time-out.
;
VPICD_SI_Base_Int:
	push	eax
	mov	eax, [edx.IRQ_IRET_Time_Out]
	mov	esi, OFFSET32 VPICD_Time_Out
	VMMcall Set_VM_Time_Out
	mov	eax, [edx.IRQ_Number]
IFDEF DEBUG
	cmp	[edi.VM_PIC_Time_Out][eax*4], 0
	je	SHORT VPICD_SI_Time_Out_OK
	Debug_Out "ERROR:  Time-out already scheduled for IRQ #AL"
VPICD_SI_Time_Out_OK:
ENDIF
	mov	[edi.VM_PIC_Time_Out][eax*4], esi

;
; Set the appropriate mode and increment the IRET counts
;
VPICD_SI_Hook_IRET:
	bt	[ebx.CB_VM_Status], VMStat_PM_Exec_Bit
	rcl	ecx, 1

	call	VPICD_Set_Mode_Table[ecx*4]
	mov	eax, [edx.IRQ_Number]
	inc	[edi.VM_PIC_Pending_IRET][eax*2]
	inc	[edi.VM_PIC_Total_Pend_IRETs]

;
; If this is the first interrupt to simulate into this VM (non-nested int)
; then boost the priority again to serialize interrupts across all VMs.
;
	mov	eax, Time_Critical_Boost*2
	xchg	eax, [edi.VM_PIC_Pri_Boost]
	cmp	eax, Time_Critical_Boost*2
	je	SHORT VPICD_SI_Build_Stack_Frame
IFDEF DEBUG
	cmp	eax, Time_Critical_Boost
	je	SHORT VPICD_SI_Boost_State_OK
	Debug_Out "VPICD State Error:  Current boost is #EAX at Simulate_Int -- Should be Time_Critical"
VPICD_SI_Boost_State_OK:
ENDIF
	VMMcall Adjust_Exec_Priority

;
; If current execution thread is from a VxD interrupt, reset the state so
; that all hardware interrupts will go to protected mode interrupt handlers
; with the proper state flags set (will not force 16-bit int handlers to
; do 32-bit IRETs)
;
VPICD_SI_Build_Stack_Frame:
	btr	[ebx.CB_VM_Status], VMStat_VxD_Exec_Bit
	rcl	ecx, 1

	mov	ecx, [edx.IRQ_Break_Point_Tab][ecx*4]
	movzx	edx, cx
	shr	ecx, 10h
	VMMcall Simulate_Far_Call

	pop	eax				; Restore intererupt number

;
; Simulate the interrupt now.
;
VPICD_SI_Simulate_Int:
	VMMcall Simulate_Int
	TestMem [ebx.CB_VM_Status], VMStat_Idle
	jz	SHORT VPICD_SI_Exit
	VMMcall Wake_Up_VM

VPICD_SI_Exit:
	mov	[edi.VM_PIC_Int_Sched], FALSE
	sti
	ret

;
; We can't simulate an interrupt because EITHER it has been masked before
; we got here, or the interrupt currently in service.  If ANY interrupt is
; virtually in service then we won't adjust the VM's priority.	However, if
; NO interrupts are in service then we call Adjust_Pri_Boost to lower the
; VM's priority.
;
VPICD_SI_Adjust_Priority:
	Assert_Cur_VM_Handle ebx
	Assert_Client_Ptr ebp

	cmp	[edi.VM_PIC_ISR], 0
	jne	SHORT VPICD_SI_Exit
	mov	[edi.VM_PIC_Int_Sched], FALSE
	mov	edx, ebx			; Param to adjust pri boost
	CallRet VPICD_Adjust_Pri_Boost		; Enables interrupts!

;
; Various mode change procedures.
;
VPICD_SI_V86_To_V86:
	ret

VPICD_SI_V86_To_PM:
	VMMcall Set_PM_Exec_Mode
VPICD_SI_PM_To_PM:
	VMMjmp	Begin_Use_Locked_PM_Stack

VPICD_SI_PM_To_V86:
	VMMcall Begin_Use_Locked_PM_Stack
	VMMjmp	Set_V86_Exec_Mode

EndProc VPICD_Simulate_Int



;******************************************************************************
;		      I R E T	H O O K   C O D E
;******************************************************************************

;------------------------------------------------------------------------------
;   For IRETs where the far call was simulated on the PM stack you must
;   set the VMStat_VxD_Exec flag AFTER simulating the far return or else
;   it will GP fault since it may attempt to execute a 32-bit return
;   on a 16-bit call frame.  The flag is always reset BEFORE calling
;   Simulate_Far_Call so it must be set AFTER Simulate_Far_Ret
;------------------------------------------------------------------------------


BeginProc VPICD_Set_VxD_PM_From_V86

	VMMcall Simulate_Far_Ret
	VMMcall End_Use_Locked_PM_Stack
	VMMcall Set_V86_Exec_Mode
	SetFlag [ebx.CB_VM_Status], VMStat_VxD_Exec
	jmp	DEBFAR VPICD_IRET_Call_Devices

EndProc VPICD_Set_VxD_PM_From_V86

;------------------------------------------------------------------------------

BeginProc VPICD_IRET_PM_From_V86

	VMMcall Simulate_Far_Ret
	VMMcall End_Use_Locked_PM_Stack
	VMMcall Set_V86_Exec_Mode
	jmp	SHORT VPICD_IRET_Call_Devices

EndProc VPICD_IRET_PM_From_V86


;------------------------------------------------------------------------------

BeginProc VPICD_Set_VxD_PM_From_PM

	VMMcall Simulate_Far_Ret
	VMMcall End_Use_Locked_PM_Stack
	SetFlag [ebx.CB_VM_Status], VMStat_VxD_Exec
	jmp	SHORT VPICD_IRET_Call_Devices

EndProc VPICD_Set_VxD_PM_From_PM


BeginProc VPICD_IRET_PM_From_PM

	VMMcall Simulate_Far_Ret
	VMMcall End_Use_Locked_PM_Stack
	jmp	SHORT VPICD_IRET_Call_Devices

EndProc VPICD_IRET_PM_From_PM

;------------------------------------------------------------------------------

BeginProc VPICD_Set_VxD_V86_From_PM

	SetFlag [ebx.CB_VM_Status], VMStat_VxD_Exec

BeginProc VPICD_IRET_V86_From_PM

	VMMcall Simulate_Far_Ret
	VMMcall Set_PM_Exec_Mode
	VMMcall End_Use_Locked_PM_Stack
	jmp	SHORT VPICD_IRET_Call_Devices

EndProc VPICD_IRET_V86_From_PM
EndProc VPICD_Set_VxD_V86_From_PM

;------------------------------------------------------------------------------

BeginProc VPICD_Set_VxD_V86_From_V86

	SetFlag [ebx.CB_VM_Status], VMStat_VxD_Exec

BeginProc VPICD_IRET_V86_From_V86

	VMMcall Simulate_Far_Ret
	Assumes_Fall_Through VPICD_IRET_Call_Devices

EndProc VPICD_IRET_V86_From_V86
EndProc VPICD_Set_VxD_V86_From_V86




;******************************************************************************
;
;   VPICD_IRET_Call_Devices
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = Cur VM Handle
;	EDX = REAL IRQ handle
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VPICD_IRET_Call_Devices

	Assert_Cur_VM_Handle  ebx
	Assert_IRQ_Handle edx, REAL

	TestMem [ebp.Client_Flags], IF_Mask
	jnz	SHORT VPICD_IRET_Ints_Enabled
	VMMcall Enable_VM_Ints
VPICD_IRET_Ints_Enabled:

	clc					; Push flags with carry clear
	pushfd
	cli
	mov	edi, ebx
	add	edi, [VPICD_CB_Offset]		; EDI -> Per VM PIC data
	mov	ecx, [edx.IRQ_Number]		; ECX = IRQ #

	cmp	[edi.VM_PIC_Pending_IRET][ecx*2],1; Q: Has this one timed-out?
	jb	SHORT VPICD_IRET_Exit		;    Y: Done!
	je	SHORT VPICD_IRET_Base_IRET	;    N: If base int call VxDs
						; Else just ignore it
	dec	[edi.VM_PIC_Pending_IRET][ecx*2]; One less pend iret for IRQ
	dec	[edi.VM_PIC_Total_Pend_IRETs]	; One less pending for VM
	jmp	SHORT VPICD_IRET_Exit

VPICD_IRET_Base_IRET:
;
; Cancel any outstanding time-outs
;
	xor	esi, esi
	xchg	[edi.VM_PIC_Time_Out][ecx*4], esi
	VMMcall Cancel_Time_Out


VPICD_IRET_Time_Out_Entry:
	dec	[edi.VM_PIC_Pending_IRET][ecx*2]; One less pend iret for IRQ

;
; Call all the devices to tell them about the interrupt
;
	push	edi
	mov	eax, [edx.IRQ_Device_List]
VPICD_IRET_Device_Loop:
	push	[eax.SIRQ_Next_Device]
	mov	ecx, [eax.SIRQ_IRET_Proc]
	jecxz	SHORT VPICD_IRET_Test_Next_Device
	bt	WORD PTR [esp+8], CF_Bit	; Carry set if timed out
	push	ebx
	call	ecx
	pop	ebx
	cli					; Make sure ints off

VPICD_IRET_Test_Next_Device:
	pop	eax
	test	eax, eax
	jnz	SHORT VPICD_IRET_Device_Loop

	Assert_Cur_VM_Handle ebx		; Paranoia...
	Assert_Client_Ptr    ebp

	pop	edi
	dec	[edi.VM_PIC_Total_Pend_IRETs]	; One less pending for VM
	jnz	SHORT VPICD_IRET_Exit		; If some still pending jump
						; else adjust the priority
	mov	edx, ebx			; Set up param for adjust call
	call	VPICD_Adjust_Pri_Boost		; and adjust this VM's priority

VPICD_IRET_Exit:
	popfd
	ret

EndProc VPICD_IRET_Call_Devices


;******************************************************************************
;
;   VPICD_Time_Out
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

BeginProc VPICD_Time_Out

	Queue_Out "VPICD TIME-OUT IRQ ##AL", [edx.IRQ_Number]

	Assert_VM_Handle  ebx
	Assert_IRQ_Handle edx, REAL

	stc					; Push flags with carry set
	pushfd
	cli
	mov	edi, ebx
	add	edi, [VPICD_CB_Offset]		; EDI -> Per VM PIC data
	mov	ecx, [edx.IRQ_Number]		; ECX = IRQ #

	mov	[edi.VM_PIC_Time_Out][ecx*4], 0

	jmp	VPICD_IRET_Time_Out_Entry

EndProc VPICD_Time_Out


;******************************************************************************
;      H A R D W A R E	 I N T E R R U P T   E N T R Y	 P O I N T S
;******************************************************************************

;******************************************************************************
;
;   Hw_Int_Gen (MACRO)
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;   ASSUMES:
;
;==============================================================================

Hw_Int_Gen MACRO  IRQ_Num

BeginProc Hw_IRQ_&IRQ_Num, High_Freq, PUBLIC

;
; Tests for phantom interrupts
;
IF IRQ_Num EQ 7
	mov	al, OCW3_Rd_ISR 		; Master
	out	MP0, al
	IO_Delay
	in	al, MP0
	mov	ah, al
	IO_Delay
ENDIF
IF IRQ_Num EQ 15
	mov	al, OCW3_Rd_ISR 		; Slave
	out	SP0, al
	IO_Delay
	in	al, SP0
	mov	ah, al
	IO_Delay
ENDIF

;
; EOI the interrupt
;
IFDEF PCXT
	in	al, MP1
	IO_Delay
	or	al, 1 SHL IRQ_Num
	out	MP1, al
	IO_Delay
	mov	al, OCW2_Spec_EOI + IRQ_Num
	out	MP0, al 			; EOI the PIC
ELSE
IF IRQ_Num LT PIC_IRQ_Slave_Begin
	in	al, MP1
	IO_Delay
	or	al, 1 SHL IRQ_Num
	out	MP1, al
	IO_Delay
	mov	al, OCW2_Spec_EOI + IRQ_Num
	out	MP0, al 			; EOI the master
ELSE
	in	al, SP1
	IO_Delay
	or	al, 1 SHL (IRQ_Num - PIC_IRQ_Slave_Begin)
	out	SP1, al
	IO_Delay
	mov	al, OCW2_Spec_EOI + (IRQ_Num - PIC_IRQ_Slave_Begin)
	out	SP0, al 			; EOI the slave
	IO_Delay
	mov	al,OCW2_Spec_EOI+PIC_IRQ_Cascade; IRQ 2
	out	MP0, al 			; EOI Master
ENDIF
ENDIF

;
; Do nothing if phantom interrupt
;
IF (IRQ_Num MOD 8) EQ 7 			; Test IRQ 7 & 15 for phantom int
	test	ah, 10000000b			; Q: In service? (ISR read earlier)
	jz	Ignore_Interrupt		;    N: Phantom interrupt - Exit
ENDIF

;
; Otherwise process real interrupt
;
	mov	eax, OFFSET32 VIRQ_&IRQ_Num	  ; EAX = IRQ Handle
	jmp	VPICD_Common_Int_Code		; Jump to the common int code

EndProc Hw_IRQ_&IRQ_Num

	ENDM


;******************************************************************************
;
;   VPICD_Common_Int_Code
;
;   DESCRIPTION:
;	Every hardware interrupt entry point that is created using the
;	Hw_Int_Gen macro will set up the stack, mask and EOI the PIC, and
;	then jump to this code.
;
;   ENTRY:
;	EAX = IRQ handle
;
;   EXIT:
;	Returns to fault handler
;
;   USES:
;	Nothing
;
;------------------------------------------------------------------------------

BeginProc VPICD_Common_Int_Code, High_Freq

	Assert_Cur_VM_Handle ebx

	mov	cx, [eax.IRQ_Reg_Mask]
	or	[VPICD_Phys_ISR], cx		; Int is physically in service
	mov	eax, [eax.IRQ_Device_List]
VPICD_CIC_Device_Loop:
	push	[eax.SIRQ_Next_Device]		; Push pointer to next device
	push	ebx
	call	[eax.SIRQ_Hw_Int_Proc]		; Call the hard int handler
	pop	ebx
	pop	eax				; EAX -> Next device in list
	jnc	SHORT VPICD_CIC_Done		; If carry clear then done
	cli					; Make sure ints still off!
	test	eax, eax			; Q: Any more devices?
	jnz	SHORT VPICD_CIC_Device_Loop	;    Y: Loop
						;    N: Done!
VPICD_CIC_Done:
	sti
	CallRet [VPICD_Hw_Int_Filter]		; Tell anybody who is interested

Ignore_Interrupt:
	ret					; Return from interrupt

EndProc VPICD_Common_Int_Code


;******************************************************************************
;
;   This macro will generate the hardware interrupt entry points
;   Hw_IRQ_0 --> Hw_IRQ_15.  They will all be declared public.
;
;------------------------------------------------------------------------------

IRP	IRQ_Gen_Num, <0,1,2,3,4,5,6,7>
	Hw_Int_Gen IRQ_Gen_Num
ENDM

IFNDEF PCXT
IRP	IRQ_Gen_Num, <8,9,10,11,12,13,14,15>
	Hw_Int_Gen IRQ_Gen_Num
ENDM
ENDIF


;******************************************************************************
;		       D E B U G G I N G   C O D E
;******************************************************************************


IFDEF DEBUG

;******************************************************************************
;
;   VPICD_Validate_IRQ_Handle
;
;   DESCRIPTION:
;
;   ENTRY:
;	EAX = IRQ handle to test
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc VPICD_Validate_IRQ_Handle

	pushfd
	push	eax
	push	ecx

	cmp	eax, OFFSET32 VIRQ_0
	jb	VPICD_Bad_IRQ_Handle
IFDEF PCXT
	cmp	eax, OFFSET32 VIRQ_7
ELSE
	cmp	eax, OFFSET32 VIRQ_15
ENDIF
	ja	SHORT VPICD_VIH_Error
	mov	ecx, [eax.IRQ_Number]
	mov	ecx, VPICD_IRQ_Convert[ecx*4]
	cmp	eax, ecx
	jne	SHORT VPICD_VIH_Error

VPICD_VIH_Exit:
	pop	ecx
	pop	eax
	popfd
	ret

VPICD_VIH_Error:
	Debug_Out "ERROR:  Invalid IRQ handle #EAX"
	jmp	VPICD_VIH_Exit

EndProc VPICD_Validate_IRQ_Handle


;******************************************************************************
;
;   VPICD_Debug_Info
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


Dump_IRQ_Field MACRO Element
	LOCAL	Print_None, Exit_DIF

	mov	ecx, [eax.IRQ_Device_List]
	mov	ecx, [ecx.&Element]
	jecxz	Print_None
	Trace_Out "    &Element = ?ECX (#ECX)"
	jmp	SHORT Exit_DIF

Print_None:
	Trace_Out "    No &Element"

Exit_DIF:

	ENDM

BeginProc VPICD_Debug_Info

	Trace_Out " "
	Trace_Out "Welcome to the wonderful world of Virtual PIC debugging!"
	Trace_Out " "

	Trace_Out "GLOBAL VIRTUAL PIC STATE:"
	mov	ax, [VPICD_Phys_IMR]
	Trace_Out "    Phys IMR = #AX"
	mov	ax, [VPICD_Phys_ISR]
	Trace_Out "    Phys ISR = #AX"
	mov	ax, [VPICD_Hardware_IRR]
	Trace_Out "    Hw IRR   = #AX"
	mov	ax, [VPICD_Def_IMR]
	Trace_Out "    Def IMR  = #AX"
	mov	eax, [VPICD_CB_Offset]
	Trace_Out "    CB Offset= #EAX"
	mov	eax, [VPICD_Hw_Int_Filter]
	Trace_Out "    Hw Fliter= ?EAX (#EAX)"
	Trace_Out " "
	Trace_Out "Type S to skip the per-IRQ dump, ESC to quit..."

	VMMcall In_Debug_Chr
	jz	VPICD_Debug_Exit
	Trace_Out " "
	cmp	al, 'S'
	je	VPICD_Debug_Per_VM_Only
	cmp	al, 's'
	je	VPICD_Debug_Per_VM_Only

;
;   Dump the info for every IRQ structure
;
	xor	edx, edx
VPICD_Debug_Loop:
	mov	eax, VPICD_IRQ_Convert[edx*4]
	Trace_Out "STATUS FOR IRQ #EAX (#DL)"
	mov	cx, [eax.IRQ_Flags]
	Trace_Out "    Flags = #CX"
	test	ecx, IRQF_Virtualized
	jnz	SHORT VPICD_Debug_Virtualized
	mov	ecx, [eax.IRQ_Owner]
	Trace_Out "    IRQ is not virtualized.  Owner = #ECX"
	jmp	SHORT VPICD_Debug_Dump_Unmasks
VPICD_Debug_Virtualized:
	Trace_Out "    IRQ is virtualized"
VPICD_Debug_Dump_Unmasks:
	mov	ecx, [eax.IRQ_Unmask_Count]
	Trace_Out "    Unmask count = #ECX"

	Dump_IRQ_Field SIRQ_Hw_Int_Proc
	Dump_IRQ_Field SIRQ_Virt_Int_Proc
	Dump_IRQ_Field SIRQ_EOI_Proc
	Dump_IRQ_Field SIRQ_Mask_Proc
	Dump_IRQ_Field SIRQ_IRET_Proc

	mov	ecx, [eax.IRQ_IRET_Time_Out]
	xchg	eax, ecx
	VMMcall Debug_Convert_Hex_Decimal
	xchg	eax, ecx
	Trace_Out "    Time-out = #ECX decimal"
	Trace_Out " "

	test	edx, 1
	jz	SHORT VPICD_Debug_No_Pause
	VMMcall In_Debug_Chr
	jz	SHORT VPICD_Debug_Exit
VPICD_Debug_No_Pause:
	inc	edx
	cmp	edx, PIC_Last_IRQ
	jbe	VPICD_Debug_Loop

;
;   Dump the status for every VM
;
VPICD_Debug_Per_VM_Only:
	VMMcall Get_Cur_VM_Handle
VPICD_Debug_VM_Loop:
	Trace_Out " "
	push	ebx
	call	VPICD_Dump_VM_Info
	pop	ebx
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	je	SHORT VPICD_Debug_Exit
	VMMcall In_Debug_Chr
	jnz	VPICD_Debug_VM_Loop

VPICD_Debug_Exit:
	ret

EndProc VPICD_Debug_Info


;******************************************************************************
;
;   VPICD_Dump_VM_Info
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

BeginProc VPICD_Dump_VM_Info

	Trace_Out "VPICD STATUS FOR VM #EBX:"
	Trace_Out " "
	Trace_Out "Status:  7=Virt_Dev_Req  6=Phys_Req   5=Virt_Any_Req  4=Virt_Mask"
	Trace_Out "  bits:  3=Phys_In_Serv  2=Phys_Mask  1=In_Service    0=IRET_Pending"
	Trace_Out " "

	xor	edx, edx
VPICD_DVI_Loop:
	mov	eax, VPICD_IRQ_Convert[edx*4]
	mov	eax, [eax.IRQ_Device_List]
	VxDcall VPICD_Get_Complete_Status
	xchg	eax, ecx
	VMMcall Debug_Convert_Hex_Binary
	xchg	eax, ecx
	Trace_Out "    IRQ #EAX (#DL) status #ECX" +
	test	edx, 1
	jz	SHORT VPICD_DVI_No_EOL
	Trace_Out " "
VPICD_DVI_No_EOL:
	inc	edx
	cmp	edx, PIC_Last_IRQ
	jbe	SHORT VPICD_DVI_Loop

	Trace_Out " "

	mov	edi, [VPICD_CB_Offset]

	Dump_Struc_Head

	Dump_Struc  ebx+edi, VM_PIC_Pri_Boost
	Dump_Struc  ebx+edi, VM_PIC_State
	Dump_Struc  ebx+edi, VM_PIC_Flags
	Dump_Struc  ebx+edi, VM_PIC_Eff_IMR
	Dump_Struc  ebx+edi, VM_PIC_Base_Int
	Dump_Struc  ebx+edi, VM_PIC_Total_Pend_IRETs
	Dump_Struc  ebx+edi, VM_PIC_SC_Handle
	Dump_Struc  ebx+edi, VM_PIC_Int_Sched

	ret

EndProc VPICD_Dump_VM_Info

ENDIF



PAGE
;******************************************************************************
;			   F A T A L   E R R O R S
;******************************************************************************

IFNDEF PCXT
;******************************************************************************
;
;   Interrupt from IRQ 2 or IRET from IRQ 2 (very very strnage)
;
;------------------------------------------------------------------------------

BeginProc VPICD_Slave_Error

	Debug_Out "ERROR: Interrupt or IRET on IRQ 2 (slave cascade)"
	VMMcall Crash_Cur_VM

EndProc VPICD_Slave_Error
ENDIF



IFDEF DEBUG
BeginProc VPICD_Bad_IRQ_Handle

	Debug_Out "ERROR: Invalid VPICD IRQ handle"
	Fatal_Error

EndProc VPICD_Bad_IRQ_Handle
ENDIF


VxD_LOCKED_CODE_ENDS

	END
