;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;==============================================================================

; This will be all the VMM SYSTEM ONLY EQUATES (contrl block, etc)

VMMSYS EQU TRUE ; USED BY VMM.INC to set up stuff

IFNDEF Not_VxD

;*******
; Segment definition macros
;
;   Protected mode code
VMM_CODE_SEG	MACRO
_LTEXT	 SEGMENT
??_CUR_CODE_SEG = ??_CUR_CODE_SEG SHL 3 + ??_LCODE
	ASSUME	cs:FLAT, ds:FLAT, es:FLAT, ss:FLAT
		ENDM

VMM_CODE_ENDS	MACRO
??_CUR_CODE_SEG = ??_CUR_CODE_SEG SHR 3
_LTEXT	 ENDS
		ENDM

VMM_LOCKED_CODE_SEG  equ <VMM_CODE_SEG>
VMM_LOCKED_CODE_ENDS equ <VMM_CODE_ENDS>

;   Protected mode locked data
VMM_PAGABLE_CODE_SEG MACRO
_TEXT	SEGMENT
??_CUR_CODE_SEG = ??_CUR_CODE_SEG SHL 3 + ??_CODE
	ASSUME	cs:FLAT, ds:FLAT, es:FLAT, ss:FLAT
		ENDM

VMM_PAGABLE_CODE_ENDS MACRO
??_CUR_CODE_SEG = ??_CUR_CODE_SEG SHR 3
_TEXT	ENDS
		ENDM


;   Protected mode initialization code
VMM_ICODE_SEG	MACRO
_ITEXT	SEGMENT
??_CUR_CODE_SEG = ??_CUR_CODE_SEG SHL 3 + ??_ICODE
	ASSUME	cs:FLAT, ds:FLAT, es:FLAT, ss:FLAT
		ENDM

VMM_ICODE_ENDS	MACRO
??_CUR_CODE_SEG = ??_CUR_CODE_SEG SHR 3
_ITEXT	ENDS
		ENDM

;   Protected mode data
VMM_DATA_SEG	MACRO NO_ALIGN
_LDATA	 SEGMENT
IFB <NO_ALIGN>
	ALIGN 4
ENDIF
		ENDM

;   Protected mode data
VMM_DATA_ENDS	MACRO
_LDATA	 ENDS
		ENDM

VMM_LOCKED_DATA_SEG  equ <VMM_DATA_SEG>
VMM_LOCKED_DATA_ENDS equ <VMM_DATA_ENDS>



;   Protected mode initialization data
VMM_IDATA_SEG	MACRO
_IDATA	SEGMENT
		ENDM
VMM_IDATA_ENDS	MACRO
_IDATA	ENDS
		ENDM

ENDIF

include vmm.inc

; Following fields are specific to control descriptors

D_TSS			equ	01h		; A Free TSS
D_LDT			equ	02h		; LDT
D_INTGATE		equ	06h		; interrupt gate
D_TRAPGATE		equ	07h		; trap gate
						; 8 is invalid
D_386TSS		equ	9		; available 386 TSS
						; 0ah - Intel Reserved
						; 0dh - Intel Reserved
D_386INT_GATE		equ	01110b		; 386 interrupt gate
D_386TRAP_GATE		equ	01111b		; 386 trap gate
D_386_bias		equ	01000b		; bias to convert 286 gates to 386
.errnz (D_INTGATE OR D_386_bias) - D_386INT_GATE
.errnz (D_TRAPGATE OR D_386_bias) - D_386TRAP_GATE

; PM application related Descriptor type values

App_RW_Data equ (D_PRES+060h+D_SEG+D_DATA+D_W)
App_R_Data  equ (D_PRES+060h+D_SEG+D_DATA+D_R)
App_RX_Code equ (D_PRES+060h+D_SEG+D_CODE+D_RX)
App_X_Code  equ (D_PRES+060h+D_SEG+D_CODE+D_X)

App_Priv_Level equ 3

include loader.inc

;
; Magic page numbers, mostly for MMGR
;
MIN_PAGEABLE_PAGE	EQU	10h		; Early 386 CPU have errata
						;  which is worked around by
						;  making sure first 64k
						;  is Linear == Physical
WRAP_MAX_V86_PAGE	EQU	100h
NOWRAP_MAX_V86_PAGE	EQU	110h
WRAP_AREA_LOW_PAGE	EQU	010h

;******************************************************************************
;==============================================================================
;------------------------------------------------------------------------------


 IFNDEF Not_VxD


;------------------------------------------------------------------------------
;
;		       System Limits, Sizes, and Equates
;
;------------------------------------------------------------------------------


MS_DOS		equ	21h	; DOS interrupt
Get_DOS_Data	equ	5D06h	; Get DOS data address
Get_Current_PDB equ	5100h	; Get Current PDB
Get_In_Vars	equ	5200h	; Get ptr to internal DOS data
Get_DOS_Ver	equ	3000h	; Get DOS version number


Mem_List_Sz	equ	8h	; Number of Memory Region List items
Num_IDT_Entries equ	60h	; Number of IDT entries (Must sync with idtlen)

SACurDrvOffset	equ	16h	; Offset of CURDRV in INDOS swap area
DSCurDrvOffset	equ	2E4h	; Offset of CURDRV from DOSSEG start


Max_Trapped_Ports   EQU 100h

; -----------------------------------------------------------------------------
;
;			Linked List and Misc Structures
;
; ------------------------------------------------------------------------------

PgTable_struc	struc
PT_Entry	dd	(P_Size/4) dup (0)
PgTable_struc	ends

;------------------------------------------------------------------------------
;
;		   Virtual Machine Control Block Structure
;
;------------------------------------------------------------------------------


;******************************************************************************
;
;   This structure is only used by time-out but it must be included in this
;   file since there is a time-out queue in the control block
;
;==============================================================================

Time_Out_Queue STRUC

TOQ_Head	dd	?
TOQ_Tail	dd	?
TOQ_Fake_Delta	dd	-1
TOQ_Elapsed_Time dd	0

Time_Out_Queue ENDS


;==============================================================================

;   Must be aligned on dword boundary for fast copy of IOPM (and word sized)

VMCB_struc	struc
;
;   DOCUMENTED CONTROL BLOCK DATA!  DO NOT CHANGE THE ORDER OF THIS DATA
;   WITHOUT CAREFULLY CONSIDERING THE IMPLICATIONS FOR EXISTING DEVICES!
;
CB_Flags	dd	0   ; VM status flags
CB_RHigh_Linear dd	?   ; RING 0 linear address of VMs memory.
CB_RClient_Ptr	dd	?   ; Pointer to V86 mode client frame
CB_RVMID	dd	?   ; Stupid VMID thing that everone wants

;
;   Undocumented control block data.
;
IFDEF DEBUG
CB_PD0_Enable_Count dd	0   ; At front just to make sure data moves!!!
ENDIF

CB_PM_Int_Vectors   dd	0   ; address of PMode vector table

CB_VM_Exec_Time     dd	0   ; Number of miliseconds VM has executed

CB_PgTable_ptr	dd	0   ; Linr Ptr to this VM's Page Table

CB_Local_IOPM	    db	(Max_Trapped_Ports / 8) dup (0)

CB_Nest_Exec_Stack  dd	?   ; Handle of list used by nest exec for stack
CB_Task_ESP	    dd	?   ; Start of stack ~~~~

CB_VMM_Flags	    dw	?   ; Flags shared by several VMM modules

CB_VMM_Last_Crit    db	0   ; Last crit section status polled
		    db	?   ; Padding

CB_VM_Map_Sel_List  dd	?   ; List of selectors returned to VM

CB_PM_Exec_Count    dw	?   ; # of times Begin_PM_Exec has been called
CB_PM_16bit_Stk_Sel dw	?   ; 16-bit stack selector (big bit clear)
CB_PM_32bit_Stk_Sel dw	?   ; 32-bit stack selector (big bit set)
CB_PM_Lock_Orig_SS  dw	?
CB_PM_Lock_Orig_ESP dd	?
CB_PM_Stack_Handle  dd	?
CB_PM_Lock_Stack_Count	  dd  0
CB_PM_Lock_Orig_EIP dd	?

CB_PM_App_Ctrl_Blk  dd	?   ; PM App Control Block pointer

CB_VM_List_Link     dd	?   ; Pointer to next VM handle in list
CB_Next 	    dd	0   ; Pointer to next VM in queue (ready/semaphore)
CB_Queue	    dd	?   ; Queue VM is waiting on
CB_Semaphore	    dd	0   ; Semaphore VM is wating on
CB_Suspend_Queue    dd	?   ; Queue VM was on when suspended
CB_Suspend_Sem	    dd	?   ; Semaphore VM was on when suspended
CB_Priority	    dd	?   ; Actual priority of process
CB_Sched_Status     dd	?   ; Scheduler status
CB_Stack_Pointer    dd	?   ; ESP for this VM if it is not currently running
CB_TSS_ESP0	    dd	?   ; Address of ESP for faults from protected mode
CB_Stack_Mem_Handle dd	?   ; Handle of VM's protected mode stack memory
CB_Suspend_Count    dd	0   ; Number of times Suspend_VM called for this VM
CB_Suspend_Event    dd	0   ; Event handle for Suspend_VM call

CB_TS_Fgd_Priority  dw	0   ; Time slice foreground
CB_TS_Bkgd_Priority dw	0   ; Time slice background priority
CB_TS_Tick_Weight   dd	0
CB_TS_Total_Weight  dd	0
CB_TS_Next_VM	    dd	?   ; Pointer to next VM in execution list
CB_TS_Last_Exec_Time dd ?   ; Last VM_Exec_Time that time-slicer saw
IFDEF DEBUG
CB_TS_Deb_Last_Time dd	?   ; Last time debug profile was updated
ENDIF

CB_VMDetlErr	dd	0   ; Detailed Error Code
CB_VMDetlErrRef dd	0   ; Detailed Error Code "reference data"
CB_PT_Phys_ptr	dd	0   ; Phys Ptr to this VM's Page Table
CB_Inst_Buf_ptr dd	0   ; Linr Ptr to this VM's Instance Data
CB_CB_Hand	dd	0   ; Memory handle of the control block itself
CB_Inst_Hand	dd	0   ; Memory handle of the VM instance buffer
CB_DevVMBitArr	dd	((110h / 8) + 3)/4 DUP (0)
			    ; Bit array of device owned VM Pages
CB_V86PgbleArr	dd	((100h / 8) + 3)/4 DUP (0)
			    ; Bit array of pageable V86 pages
CB_MMGR_Flags	dd	0   ; Special flags for MMGR stuff
CB_MMGR_HandHd	dd	-1  ; Head of VM handle chain list

CB_LDTSel	dw	0   ; LDT descriptor of VM (0 if none)
		dw	0   ; Pad life out to a DWORD
CB_LDTHandle	dd	0   ; Memory handle of LDT data area

CB_AE_Count	dw	0   ; Count of asynchronous events scheduled for VM
		dw	?   ; Pad to dword align
CB_VM_Event_List dd	0   ; Pointer to list of events for VM
CB_Pri_Event_List dd	0   ; Pointer to list or priority events for VM

CB_Int_Enable_Count dd	0   ; # of int enable event calls pending
CB_Int_Enable_List  dd	?   ; List of pending int enable events

CB_Time_Out_Queue db SIZE Time_Out_Queue dup (0) ; Queue of time-out procedures

CB_PM_Table_Handle  dd	0   ; memory handle of page allocated for PM IDT, PM
			    ; vector table and Int 31 Fault table

		    dw	0   ; padding

CB_PM_IDT_limit     dw	0
CB_PM_IDT_base	    dd	0   ; address of PMode IDT

CB_I31_Fault_Hook df	20h dup (0)
CB_I31_CB_List	dd	0   ; List of real mode call back structures

VMCB_struc	ends

IF SIZE VMCB_Struc MOD 4
    %OUT ERROR:  System control block structure not dword aligned.
    .ERR
ENDIF

CB_PM_IDT equ fword ptr CB_PM_IDT_limit


;
; MAKE SURE THE VMM EQUATES FOR THESE DOCUMENTED STRUCTURE ELEMENTS
;   ARE CORRECT!!!!
;
IF2
.erre CB_High_Linear	EQ CB_RHigh_Linear
.erre CB_Flags		EQ CB_VM_Status
.erre CB_Client_Pointer EQ CB_RClient_Ptr
.erre CB_VMID		EQ CB_RVMID
ENDIF

;
;   Equates for CB_VMM_Flags -- Shared flag word for all VMM modules.
;
TSF_Suspended	    EQU     00000001b
TSF_Suspended_Bit   EQU     0
Halt_Waiting	    EQU     00000010b
Halt_Waiting_Bit    EQU     1
IE_Event_Sched	    EQU     00000100b
IE_Event_Sched_Bit  EQU     2
VM_PostCritInit     EQU     00001000b
VM_PostCritInitBit  EQU     3
SF_Block_Svc_Ints   EQU     00010000b
SF_Block_Svc_Ints_Bit EQU   4
SF_Block_Poll	    EQU     00100000b
SF_Block_Poll_Bit   EQU     5


;
; Bits of CB_MMGR_Flags
;
;  NOTE: The default setting of these bits when a new VM is created should
;	 try to be 0 as much as possible. This prevents having special code
;	 in _MMGR_Create_VM to set them.
;
CB_MMGR_NoWrap		equ	0000000000000000000000000000001b
CB_MMGR_NoWrapBit	equ	0	; Set if VM A20 (1Meg) Wrap is off
					;   (A20 line is "on")
CB_MMGR_SusLck		equ	0000000000000000000000000000010b
CB_MMGR_SusLckBit	equ	1	; Set if VM has LOCKED MMGR pages
					;   mapped in it when we suspend
					;   it which means we still have
					;   to scan it in AllocDemandPage
CB_MMGR_Resumed 	equ	0000000000000000000000000000100b
CB_MMGR_ResumedBit	equ	2	; Set when _MMGR_Resume_VM works
					;   succesfully. This is the MMGR's
					;   version of VMStat_Suspended, it
					;   is the other way around because
					;   VMs are suspended (non-resumed)
					;   when they are created and we would
					;   like the initial state to be 0.

;------------------------------------------------------------------------------
;==============================================================================
;******************************************************************************

; IDT_ENTRY - for interrupt and task gate definitions in IDT

IDT_ENTRY	macro	sel, off, acc
		dd	off		; offset
		db	0		; word count, unused for trap/int gates
		db	acc		; access rights byte
		dw	sel		; selector
endm

IDT_ENTRY_struc   struc
IDTE_off_lo	dw	?		; offset low
IDTE_off_hi	dw	?		; offset high
IDTE_cnt	db	?		; word count, unused for trap/int gates
IDTE_AR 	db	?		; access rights byte
IDTE_sel	dw	?		; selector
IDT_ENTRY_struc   ends




;***	386 TSS Format
;

TSS386STRUC	struc

	TSS386_BackLink dw	0		; back link selector to TSS
	TSS386_Unused1	dw	0		; unused
	TSS386_ESP0	dd	0		; ring 0 ESP high word
	TSS386_SS0	dw	0		; ring 0 SS
	TSS386_Unused2	dw	0		; unused
	TSS386_ESP1	dd	0		; ring 1 ESP
	TSS386_SS1	dw	0		; ring 1 SS
	TSS386_Unused3	dw	0		; unused
	TSS386_ESP2	dd	0		; ring 2 ESP
	TSS386_SS2	dw	0		; ring 2 SS
	TSS386_Unused4	dw	0		; unused
	TSS386_CR3	dd	0		; CR3
	TSS386_EIP	dd	0		; EIP
	TSS386_EFLAGS	dd	0		; EFLAGS
	TSS386_EAX	dd	0		; EAX
	TSS386_ECX	dd	0		; ECX
	TSS386_EDX	dd	0		; EDX
	TSS386_EBX	dd	0		; EBX
	TSS386_ESP	dd	0		; ESP
	TSS386_EBP	dd	0		; EBP
	TSS386_ESI	dd	0		; ESI
	TSS386_EDI	dd	0		; EDI
	TSS386_ES	dw	0		; ES
	TSS386_Unused5	dw	0		; Unused
	TSS386_CS	dw	0		; CS
	TSS386_Unused6	dw	0		; Unused
	TSS386_SS	dw	0		; SS
	TSS386_Unused7	dw	0		; Unused
	TSS386_DS	dw	0		; DS
	TSS386_Unused8	dw	0		; Unused
	TSS386_FS	dw	0		; FS
	TSS386_Unused9	dw	0		; Unused
	TSS386_GS	dw	0		; GS
	TSS386_Unused10 dw	0		; Unused
	TSS386_LDT	dw	0		; LDT
	TSS386_Unused11 dw	0		; Unused
	TaskAttributes	dw	0		; Task Attributes
	TSS386_IOPMBase dw	0		; Base of I/O Permission map
TSS386STRUC	ends

;;;LAST_VM_PAGE    equ	   (0A000h/100h)       ; page # of last page for a VM


; GDT_ENTRY - for static initialisation of GDT entries
; NOTE: ALSO WORKS FOR LDT ENTRIES......

GDT_ENTRY	macro	BaseLow, BaseHi, Size, Access
		dw	Size - 1	; segment limit
		dw	BaseLow 	; low word of 24 bit base address
		db	BaseHi		; high byte of base address
		db	Access		; access rights byte
		dw	0		; reserved, must be 0 for 386
endm

GDT_32ENTRY	macro	Base0, Base16, Lim0, Access, GSLim16
		dw	Lim0 - 1	; low word of 20 bit segment limit
		dw	Base0		; low word of 32 bit base address
		db	Base16		; 3rd byte of base address
		db	Access		; access rights byte
		db	GSLim16 	; Granularity, Size & Hi nibble of limit
		db	0		; 4th byte of base address
endm




External_Proc	MACRO	Procedure
IFNDEF Procedure
	EXTRN	Procedure:NEAR
ENDIF
	ENDM

External_Var MACRO Variable, Var_Size
IFNDEF Variable
	EXTRN	Variable:Var_Size
ENDIF
	ENDM


VMM_DATA_SEG NO_ALIGN

External_Var Cur_VM_Handle, DWORD
External_Var Sys_VM_Handle, DWORD
External_Var First_VM_Page, DWORD
External_Var NulPageHandle, DWORD

External_Var Insuff_Mem_Error_Msg, BYTE
VMM_DATA_ENDS

VMM_IDATA_SEG NO_ALIGN
External_Var Win386_Prg_Name, BYTE
VMM_IDATA_ENDS


VMM_DATA_SEG NO_ALIGN

External_Var PhysLinearBase, DWORD

VMM_DATA_ENDS


VMM_CODE_SEG
External_Proc	_AllocateBytes

External_Proc	TestSetBitArray
;
; Bits definition for the flags parameter of the TestSetBitArray(flags)
;   routine in msysallo.asm of MMGR.
;
; NOTE THAT THIS ROUTINE LOOKS LIKE A C PROC BECAUSE IT TAKES A PARAMETER
;  ON THE STACK BUT IT IS PLM. Caller does not need to "add esp,4" after call.
;  This is so that the caller doesn't have to put up with disturbing the flags
;  with the ADD.
;
TSBASet     equ   00000000000000000000000000000001B ; Set bits

TSBATestSet equ   00000000000000000000000000000010B ; Test if bits set
						    ;  RET nc if all bits set
TSBATestClr equ   00000000000000000000000000000100B ; Test if bits clear
						    ;  RET nc if all bits clear
TSBAClr     equ   00000000000000000000000000001000B ; Clear (reset) bits

VMM_CODE_ENDS

PURGE	External_Proc


;******************************************************************************
;******************************************************************************
;******************************************************************************
;******************************************************************************

;******************************************************************************
;
;   Equates used for decoding instructions from GP faults.  BE CAREFUL!
;   DO NOT CHANGE THE ORDER OF THESE BITS WITHOUT CHANGING THE CLIENT FRAME
;   AND THE DEFINITIONS OF PARAMETERS TO I/O SIMULATION PROCEDURES.  They rely
;   on the position of the flag to determine which segment to extract from
;   the client frame.
;
;******************************************************************************


First_Prefix_Bit	EQU	8

GS_Prefix		EQU	000100h
GS_Prefix_Bit		EQU	08h
FS_Prefix		EQU	000200h
FS_Prefix_Bit		EQU	09h
DS_Prefix		EQU	000400h
DS_Prefix_Bit		EQU	0Ah
ES_Prefix		EQU	000800h
ES_Prefix_Bit		EQU	0Bh
SS_Prefix		EQU	001000h
SS_Prefix_Bit		EQU	0Ch
REP_Prefix		EQU	002000h
REP_Prefix_Bit		EQU	0Dh
REPNE_Prefix		EQU	004000h
REPNE_Prefix_Bit	EQU	0Eh
CS_Prefix		EQU	008000h
CS_Prefix_Bit		EQU	0Fh
Lock_Prefix		EQU	010000h
Lock_Prefix_Bit 	EQU	10h
Op_Size_Prefix		EQU	020000h
Op_Size_Prefix_Bit	EQU	11h
Addr_Size_Prefix	EQU	040000h
Addr_Size_Prefix_Bit	EQU	12h


REPS_Flags  EQU (REP_Prefix or REPNE_Prefix)
SEG_Prefixes   EQU (GS_Prefix OR FS_Prefix OR DS_Prefix OR ES_Prefix OR SS_Prefix OR CS_Prefix)



;------------------------------------------------------------------------------


Async_Event_Node STRUC
AE_Proc_Addr	dd	?
AE_Ref_Data	dd	?
Async_Event_Node ENDS



VMBP_Fault_Opcode   EQU 63h

;
;   Equates for stacks
;
Ring0_Stack_Reserve EQU (SIZE Client_Reg_Struc*2)   ; # bytes to reserve on
						    ; ring 0 stack after client
						    ; reg struc and before
						    ; regular stack (for NMIs
						    ; and debugger to use)
NMI_Stack_Size	    EQU 100h		    ; Size of NMI stack in bytes


Alt_Cli_Reg_Size    EQU Client_Alt_EIP-Client_EIP

;
;   Equates for Protected Mode App Control Block structure
;

VMM_V86_Stack_Size  EQU 214h

PM_State_Save_Size  EQU SIZE Client_Reg_Struc - Client_Alt_EIP


VMM_PM_App_CB	STRUC

VMM_PMCB_Flags		dd	?
VMM_PMCB_Parent 	dd	?
VMM_PMCB_State_Save	db	PM_State_Save_Size dup (?)
VMM_V86_Stack		db	VMM_V86_Stack_Size dup (?)

VMM_PM_App_CB	ENDS

.ERRNZ VMM_PMCB_Flags-PMCB_Flags
.ERRNZ VMM_PMCB_Parent-PMCB_Parent
.ERRNZ SIZE VMM_PM_App_CB MOD 10h



ENDIF


;   structure for 386 descriptor

SEG_Desc_struc struc
LIMIT		dw	0	; offset of last byte in segment
BASE_LOW	dw	0	; Low 16 bits of 24 bit base address
BASE_HIGH	db	0	; High 8 bits of 24 bit base address
RIGHTS		db	0	; access rights
GD_LIM16	db	0	; Granularity, Default OpSize, & Hi Limit
BASE_XHI	db	0	; High 8 bits of 32 bit base address
SEG_Desc_struc ends

GATE_Desc_struc struc
GD_LIMlow	dw	0	; Low word of offset from seg base to dest
GD_sel		dw	0	; Selector to the target segment or task
GD_cnt		db	0	; Word count for parameters
GD_AR		db	0	; Access Rights
GD_LIMhigh	dw	0	; High word of offset from seg base to dest
GATE_Desc_struc ends



;
; Structure of 386 GDT and LDT entries
;
GLDT_ENT struc
GLDTLim015	dw	?		; Bits 0-15 of 20 bit limit
GLDTBas015	dw	?		; Bits 0-15 of 32 bit base
GLDTBas1623	db	?		; Bits 16-23 of 32 bit base
GLDTAcc 	db	?		; Access Byte
GLDTGSLim1619	db	?		; Bits 16-19 of 20 bit limit in bits 0-3
					;     bit 4-7 gran size
GDTBas2431	db	?		; Bits 24-31 of 32 bit base
GLDT_ENT ends



D_DATA0 	equ	(D_PRES+D_DPL0+D_SEG+D_DATA+D_W)  ; Ring 0 rw data
D_CODE0 	equ	(D_PRES+D_DPL0+D_SEG+D_CODE+D_RX) ; Ring 0 rx code
D_TSS0		equ	(D_PRES+D_DPL0+D_CTRL+D_TSS)	  ; Ring 0 TSS
D_386TSS0	equ	(D_PRES+D_DPL0+D_CTRL+D_386TSS)   ; Ring 0 TSS
D_LDT0		equ	(D_PRES+D_DPL0+D_CTRL+D_LDT)	  ; Ring 0 LDT
D_INT0		equ	(D_PRES+D_DPL0+D_CTRL+D_INTGATE)  ; Ring 0 int gate
D_TRAP0 	equ	(D_PRES+D_DPL0+D_CTRL+D_TRAPGATE) ; Ring 0 trap gate
D_386INT0	equ	(D_PRES+D_DPL0+D_CTRL+D_386INT_GATE) ; Ring 0 int gate
D_386TRAP0	equ	(D_PRES+D_DPL0+D_CTRL+D_386TRAP_GATE); Ring 0 trap gate


;------------------------------------------------------------------------------


Disable_1st_Meg MACRO
	LOCAL	Skip_Most_O_This, Not_Good_State
IFDEF DEBUG
VMM_DATA_SEG
EXTRN PD0_Debug_Enabled:BYTE
EXTRN PhysLinearBase:DWORD
VMM_DATA_ENDS
	pushfd
	cmp	[PD0_Debug_Enabled], True
	jne	SHORT Skip_Most_O_This
	cmp	[PhysLinearBase], 0
	je	SHORT Skip_Most_O_This
	push	eax
	push	edx
	mov	eax, [Cur_VM_Handle]
	cmp	[eax.CB_PD0_Enable_Count], 0
	jne	SHORT Not_Good_State
	mov	eax, cr3
	mov	edx, eax			; EDX = Phys addr of page dir
	and	edx, 0FFFFF000h 		; Throw away useless bits
	add	edx, [PhysLinearBase]		; EDX = Linear addr of page dir
	and	DWORD PTR [edx][0*4], NOT P_Pres; Make PD not present
	mov	cr3, eax
Not_Good_State:
	pop	edx
	pop	eax
Skip_Most_O_This:
	popfd
ENDIF
	ENDM
