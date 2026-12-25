;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	VPICDLOC.INC - Equates, structures and macros for VPICD.ASM
;
;   Version:	3.00
;
;   Date:	10-Aug-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   10-Aug-1989 RAL Broken apart from VPICD.ASM
;   03-Dec-1989 RAL Changed IRQ structure and put device requests in ctrl blk
;   08-Dec-1989 RAL Updated comments.  Fixed XT equates.
;
;==============================================================================


;
;   VPICD Version Numbers
;
VPICD_Major_Ver 	EQU	03h
VPICD_Minor_Ver 	EQU	0Ah

IFDEF PCXT
;------------------------------------------------------------------------------
;
;			    PC/XT specific equates
;
;------------------------------------------------------------------------------

;
; PC/XT specific PIC information
;
PIC_Last_IRQ		EQU	7		; The last IRQ



;
; Initial PIC configuration parameters for PC/XT
;
PIC1_ICW1_Val		EQU	13H	; Edge trig, 8 interval, single, ICW4.
PIC1_ICW2_Val		EQU	08H	; Interrupt vector address
PIC1_ICW4_Val		EQU	09H	; 8088 mode, norm EOI, buf, no nest.
PIC1_OCW3_Prot_Mode	EQU	6BH	; Special mask mode, no poll, read ISR
PIC1_OCW3_Real_Mode	EQU	4AH

PIC1_ICW2_Init		EQU	50H	; Base interrupt vector


ELSE
;------------------------------------------------------------------------------
;
;			    PC/AT specific equates
;
;------------------------------------------------------------------------------

;
; Slave I/O port definitions
;
SP0			EQU	0A0h	; Slave 8259
SP1			EQU	0A1h

PIC_IRQ_Cascade 	EQU	2	; Slave cascade IRQ
PIC_IRQ_Slave_Begin	EQU	8	; First IRQ on slave
PIC_Last_IRQ		EQU	15	; The last IRQ



;
; Initial PIC configuration parameters for AT
;
PIC1_ICW1_Val		EQU	11H	; Edge trig, 8 interval, cascade, ICW4.
PIC1_ICW2_Val		EQU	08H	; Interrupt vector address for skycap
PIC1_ICW3_Val		EQU	04H	; Slave id.
PIC1_ICW4_Val		EQU	01H	; 8088 mode, norm EOI, non-buf, no nest.
PIC1_OCW3_Prot_Mode	EQU	6BH	; Special mask mode, no poll, read ISR
PIC1_OCW3_Real_Mode	EQU	4AH	; Used for returning to real mode

PIC2_ICW1_Val		EQU	11H	; Edge trig, 8 interval, cascade, ICW4.
PIC2_ICW2_Val		EQU	70H	; Interrupt vector address.
PIC2_ICW3_Val		EQU	02H	; Master id.
PIC2_ICW4_Val		EQU	01H	; 8088 mode, norm EOI, non-buf, no nest.
PIC2_OCW3_Prot_Mode	EQU	6BH	; Special mask mode, no poll, read ISR
PIC2_OCW3_Real_Mode	EQU	4AH	; Used for returning to real mode

;
;  Beginning INT #s for Master/Slave when programmed by VPICD
;
PIC1_ICW2_Init		EQU	50H	; Base interrupt vector for master PIC
PIC2_ICW2_Init		EQU	58H	; Base interrupt vector for slave PIC

ENDIF


;------------------------------------------------------------------------------
;
;		      Equates common to PC/XT and PC/AT
;
;------------------------------------------------------------------------------

;
; Port addresses for the master and slave 8259s
;
MP0		EQU	20h			; Master 8259
MP1		EQU	21h


;
; Bits which determine whether port (A0 = 0) output is OCWn or ICW1
;
ICW1_Mask	EQU	00010000b	      ; Bit set indicates an ICW1
OCW3_Mask	EQU	00001000b	      ; Bit set + above clear = OCW3

;
; Definition of PIC ICW1 bits
;
ICW1_IC4	EQU	00000001b
ICW1_SNGL	EQU	00000010b
ICW1_ADI	EQU	00000100b
ICW1_LTIM	EQU	00001000b

;
; For testing supported ICW1 bits
;
ICW1_Test_Mask	EQU	(ICW1_IC4 OR ICW1_SNGL OR ICW1_LTIM)
ICW1_Test	EQU	(ICW1_IC4)

;
; Definition of PIC ICW2 bits
;
ICW2_T_Mask	EQU	0F8h			; Mask for T bits in ICW2

;
; Definition of PIC ICW3 bits for testing supported ICW3 bits
;
ICW3_Test_Master    EQU 04h		; ICW3 should be this for master
ICW3_Test_Slave     EQU 02h		; ICW3 should be this for slave

;
; Definition of PIC ICW4 bits
;
ICW4_8086	EQU	00000001b
ICW4_AEOI	EQU	00000010b
ICW4_MS 	EQU	00000100b
ICW4_BUF	EQU	00001000b
ICW4_SFNM	EQU	00010000b

;
; For testing supported ICW4 bits
;
ICW4_Test_Mask	EQU	(ICW4_8086 OR ICW4_AEOI OR ICW4_BUF OR ICW4_SFNM)
ICW4_Test	EQU	(ICW4_8086)


;
; OCW3 bits
;
OCW3_RIS	EQU	00000001b ; Read in service reg bit
OCW3_RIS_Bit	EQU	0
OCW3_RR 	EQU	00000010b ; Read reg set bit
OCW3_RR_Bit	EQU	1
OCW3_P		EQU	00000100b ; Poll bit
OCW3_P_Bit	EQU	2
OCW3_SMM	EQU	00100000b ; Special mask mode bit
OCW3_SMM_Bit	EQU	5
OCW3_ESMM	EQU	01000000b ; Enable special mask mode bit
OCW3_ESMM_Bit	EQU	6

OCW3_RR_Mask	EQU	03h
OCW3_SM_Mask	EQU	60h

;
; Convenient OCWs
;
OCW3_Rd_IRR		EQU	0Ah	; Read Interrupt Request Register
OCW3_Rd_ISR		EQU	0Bh	; Read In Service Register
OCW2_Spec_EOI		EQU	60h	; Specific EOI

;
;   Time-out value for interrupt irets
;
Def_IRET_Time_Out	EQU	500	; 1/2 second

;
; Virtual PIC States
;
VPICD_St_Idle		EQU	00h	; Idle
VPICD_St_Init2		EQU	04h	; Waiting for ICW2
VPICD_St_Init3		EQU	08h	; Waiting for ICW3
VPICD_St_Init4		EQU	0Ch	; Waiting for ICW4
VPICD_St_MAX		EQU	0Ch	; Max valid state

;
;   Flags for VM_PIC_Flags
;
VPF_Read_ISR		EQU	00000001b
VPF_Read_ISR_Bit	EQU	0
VPF_IRQ9_EOIed		EQU	00000010b
VPF_IRQ9_EOIed_Bit	EQU	1
VPF_Hooked_IRQ2 	EQU	00000100b
VPF_Hooked_IRQ2_Bit	EQU	2
VPF_Hooked_IRQ9 	EQU	00001000b
VPF_Hooked_IRQ9_Bit	EQU	3
VPF_Contention		EQU	00010000b
VPF_Contention_Bit	EQU	4

;
; Equates for default interrupts
;
DI_Global	    EQU     0		; Owned by all VMs
DI_Not_Owned	    EQU     -1		; Not owned by any VM


;
; Flags used for IRQ_Flags field of VIRQ_Struc
; NOTE: If these equates change then the equates for Virtualize_IRQ must change
;
IRQF_Read_Hw_IRR	    EQU     00000001b
IRQF_Read_Hw_IRR_Bit	    EQU     0
IRQF_Shared		    EQU     00000010b
IRQF_Shared_Bit 	    EQU     1
IRQF_Virtualized	    EQU     00000100b
IRQF_Virtualized_Bit	    EQU     2
IRQF_Auto_Masking	    EQU     00001000b
IRQF_Auto_Masking_Bit	    EQU     3

.ERRNZ	VPICD_Opt_Read_Hw_IRR-IRQF_Read_Hw_IRR
.ERRNZ	VPICD_Opt_Can_Share-IRQF_Shared


;
; Virtual IRQ structure
;
; DANGER!  WARNING!  It would be bad to change the order of this data.	If you
; really have to do it then you MUST change the VIRQ_Gen macros.  That macro
; initializes entries
;
VIRQ_Struc  STRUC

IRQ_Number	    dd	    ?	    ; IRQ #
IRQ_Reg_Mask	    dw	    ?	    ; Mask for set/clear operations
IRQ_Flags	    dw	    ?	    ; See const declarations above
IRQ_Owner	    dd	    ?	    ; Used by default interrupt routines
IRQ_Last_Def_VM     dd	    0	    ; Also used by default interrupts
IRQ_Last_Def_Req    dd	    0	    ; Another thing for default ints
IRQ_Unmask_Count    dd	    0	    ; Used for auto masking
IRQ_Device_List     dd	    ?
IRQ_IRET_Time_Out   dd	    Def_IRET_Time_Out
IRQ_Break_Point_Tab dd	    8 dup (?)

VIRQ_Struc  ENDS

Shared_IRQ_Struc STRUC
SIRQ_Real_Handle	dd	?
SIRQ_Device_Mask	dd	?
SIRQ_Next_Device	dd	?
SIRQ_Hw_Int_Proc	dd	?
SIRQ_Virt_Int_Proc	dd	?
SIRQ_EOI_Proc		dd	?
SIRQ_Mask_Proc		dd	?
SIRQ_IRET_Proc		dd	?
SIRQ_BIH_Addr		dd	?
Shared_IRQ_Struc ENDS



;
;   Control block structure
;
VM_PIC_Struc	STRUC
VM_PIC_Pri_Boost	dd	?
VM_PIC_SC_Handle	dd	0
VM_PIC_State		dw	0
VM_PIC_Flags		dw	?
VM_PIC_IMR		dw	?
VM_PIC_Eff_IMR		dw	?
VM_PIC_IRR		dw	?
VM_PIC_ISR		dw	?
VM_PIC_Base_Int 	dw	?
VM_PIC_Total_Pend_IRETs dw	0
VM_PIC_Int_Sched	db	0
			db	3 dup (?)		; Padding
VM_PIC_Dev_Requests	dd	PIC_Last_IRQ+1 dup (0)
VM_PIC_Pending_IRET	dw	PIC_Last_IRQ+1 dup (0)
VM_PIC_Time_Out 	dd	PIC_Last_IRQ+1 dup (0)
VM_PIC_Struc	ENDS



;******************************************************************************
;				 M A C R O S
;******************************************************************************

VPICD_Prioritize_Reg MACRO Reg

IFNDEF PCXT
	ror	Reg&l, 3
	ror	Reg&x, 5
ENDIF

	ENDM

;******************************************************************************

VPICD_Set_Phys_Mask MACRO
	mov	ax, [VPICD_Phys_IMR]
	or	ax, [VPICD_Phys_ISR]
	out	MP1, al
IFNDEF PCXT
	IO_Delay
	mov	al, ah
	out	SP1, al
ENDIF
	ENDM




;******************************************************************************
;
;   DEBUGGING ONLY
;   Assert_IRQ_Handle
;
;   This macro will fail with a crash if the Handle_Reg does not contain
;   a valid handle.
;
;******************************************************************************

Assert_IRQ_Handle MACRO Handle_Reg, Real_Handle

IFDEF DEBUG
IFNDEF VPICD_Validate_IRQ_Handle
    EXTRN VPICD_Validate_IRQ_Handle:NEAR
ENDIF
	push	eax
	mov	eax, Handle_Reg
IFB <Real_Handle>
	mov	eax, [eax.SIRQ_Real_Handle]
ENDIF
	call	VPICD_Validate_IRQ_Handle
	pop	eax
ENDIF

	ENDM

;******************************************************************************
;
;   This macro will fail if the value in Reg is not a valid IRQ number
;
;******************************************************************************

Assert_IRQ_Number MACRO Reg
	LOCAL	IRQ_Num_OK
	pushfd
	cmp	Reg, PIC_Last_IRQ
	jbe	SHORT IRQ_Num_OK
	Debug_Out "ERROR:  Invalid IRQ number (#&Reg) passed to VPICD_Convert_IRQ_To_Int"
	Fatal_Error
IRQ_Num_OK:
	popfd
	ENDM
