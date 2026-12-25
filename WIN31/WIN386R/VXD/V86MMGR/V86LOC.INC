;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1989-1990
;
;   Title:    V86LOC.INC  Include for V86MMGR
;
;
;   Module:   V86LOC.INC
;
;   Version:  0.04
;
;   Date:     Jan 09, 1989
;
;   Author:   ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   01/09/89  Original
;
;******************************************************************************

;
; This structure is used to describe the memory areas managed by the V86MMGR
;   via _Assign_Device_VM_Pages. The DevVMPages array is an array of
;   110h of these indexed by page number.
;
VM_Page_Struc struc
V86_Flags		dw	?	; Flags
VM_Page_Struc ends

;
; Flag bits of Dev_VM_Flags
;
V86_MapperBusy	     equ     0000000000000001b
V86_MapperBusyBit    equ     0	     ; Page is BUSY and V86_MapperInUse
V86_ROMPage	     equ     0000000000000010b
V86_ROMPageBit	     equ     1	     ; Page has Physical ROM in it
V86_RAMPage	     equ     0000000000000100b
V86_RAMPageBit	     equ     2	     ; Page was ROM detected by last chance code
V86_LastChance	     equ     0000000000001000b
V86_LastChanceBit    equ     3	     ; Page has no memory in it
V86_BaseMem	     equ     0000000000010000b
V86_BaseMemBit	     equ     4	     ; Page has (had) base VM memory mapped in it
V86_WrapPage	     equ     0000000000100000b
V86_WrapPageBit      equ     5	     ; Page is a page >= 100h
V86_Include	     equ     0000000001000000b
V86_IncludeBit	     equ     6	     ; Page has been EMMINCLUDED
V86_Exclude	     equ     0000000010000000b
V86_ExcludeBit	     equ     7	     ; Page has been EMMEXCLUDED
V86_EMMInUse	     equ     0000000100000000b
V86_EMMInUseBit      equ     8	     ; Page is in use by EMM
V86_XMSInUse	     equ     0000001000000000b
V86_XMSInUseBit      equ     9	     ; Page is in use by XMS
V86_MapperInUse      equ     0000010000000000b
V86_MapperInUseBit   equ     10      ; Page is in use by the mapper services
V86_GlobalPg	     equ     0000100000000000b
V86_GlobalPgBit      equ     11      ; Page is in use by someone else.....
V86_V86Owned	     equ     0001000000000000b
V86_V86OwnedBit      equ     12      ; Page is local owned by V86MMGR
V86_UMBPg	     equ     0010000000000000b
V86_UMBPgBit	     equ     13      ; Page is an imported UMB page
V86_LocUMBPg	     equ     0100000000000000b
V86_LocUMBPgBit      equ     14      ; Page is a Free UMB page and may be available
V86_BufNoMap	     equ     1000000000000000b
V86_BufNoMapBit      equ     15      ; Region reserved but not mapped

;
; Note that if V86_LocUMBPg is set and V86_XMSInUse is clear the page is
;   "available" and can be grabbed by the mapper or EMM driver. In this
;   case either the V86_MapperInUse or V86_EMMInUse bit should be set
;   to tell the XMS driver that the page has been grabbed. NOTE that
;   a page marked V86_LocUMBPg AND V86_XMSInUse is already grabbed
;   by the XMS driver and cannot be grabbed by the mapper or EMM driver.
;
;   In general, the XMS driver will only grab V86_LocUMBPg pages when
;   a call is made to the XMS driver to allocate a UMB. Thus the XMS
;   driver will typically only grab these pages on a "per VM" basis.
;

;
; These are the BIT defs for the GlobalV86MFlags byte
;
EMM_Exit_Sem		equ	00000000000000000000000000000001b
EMM_Exit_SemBit 	equ	0		; Prevent fatal error loop
Unused			equ	00000000000000000000000000000010b
UnusedBit		equ	1		; (Was used for VCPI warning)
EMM_Nul_Import		equ	00000000000000000000000000000100b
EMM_Nul_ImportBit	equ	2		;  NUL EMM import, no EMM regions.
Glob_EMS_Locked 	equ	00000000000000000000000000001000b
Glob_EMS_LockedBit	equ	3		; All EMS is locked
Glob_XMS_Locked 	equ	00000000000000000000000000010000b
Glob_XMS_LockedBit	equ	4		; All XMS is locked
Global_HMA		equ	00000000000000000000000000100000b
Global_HMABit		equ	5		; Global HMA
Local_HMAA20		equ	00000000000000000000000001000000b
Local_HMAA20Bit 	equ	6		; A20 state for GLBL HMA is LOCL
NO_HMA_Flg		equ	00000000000000000000000010000000b
NO_HMA_FlgBit		equ	7		; No HMA available
EMMDrvDis		equ	00000000000000000000000100000000b
EMMDrvDisBit		equ	8		; EMM driver is installed, but disabled

;
; Control block structure
;

V86_Control_Blk_Struc STRUC

V86_CB_Mem_Handle	dd	?	    ; Handle for VMs memory
V86_CB_Lead_Handle	dd	?	    ; Handle for VMs memory Part Start
V86_CB_Tail_Handle	dd	?	    ; Handle for VMs memory Part Tail

V86_CB_VM_Size		dd	?	    ; Size of handle

V86_CB_Xlat_Buff_Handle dd	?
V86_CB_Xlat_Buff_Ptr	dd	?	    ; "Stack" pointer for buff services
V86_CB_Xlat_Buff_Size	dd	?	    ; Size of stack in bytes
V86_CB_Seg_Overlay	dw	0	    ; THIS MUST REMAIN HERE AND BE 0!
V86_CB_Xlat_V86_Seg	dw	?	    ; V86 segment of buffer (same as lin!)
V86_CB_Xlat_Buff_Lin	dd	?	    ; Linear address of copy buffer
V86_CB_Flat_Map_Sel	dw	0	    ; Selector to base of VM addr space
V86_CB_Update_Sched	db	False	    ; If true then update event sched
EMSRentCnt		db	0
V86_CB_Update_Count	dd	?	    ; Used by mapper.asm

V86_CB_XMSEMSFlags	dd	?	    ; Flags associated with XMS EMS

V86_CB_MinXMSPoolHand	dd	?
V86_CB_MinXMSPoolCrSz4k dd	?
V86_CB_MinXMSPoolOrSz4k dd	?
V86_CB_MinXMSPages	dd	?
V86_CB_MaxXMSPages	dd	?

V86_CB_MinEMSPoolHand	dd	?
V86_CB_MinEMSPoolCrSz4k dd	?
V86_CB_MinEMSPoolOrSz4k dd	?
V86_CB_MinEMSPages	dd	?
V86_CB_MaxEMSPages	dd	?

V86_CB_EMSDevPacket	dd	?
V86_CB_EMSBaseStrucHnd	dd	?

V86_CB_XMSBaseStrucHnd	dd	?

V86_CB_XMSLocUMBHnd	dd	?


PerVMPagesArr		db	((SIZE VM_Page_Struc) * 110h) DUP (0)


V86_Control_Blk_Struc ENDS

;
; Bits of V86_CB_XMSEMSFlags
;
V86_CB_F_NoXMS		equ	00000000000000000000000000000001B
V86_CB_F_NoXMSBit	equ	0		; XMS is disabled
V86_CB_F_NoEMS		equ	00000000000000000000000000000010B
V86_CB_F_NoEMSBit	equ	1		; EMS is disabled
V86_CB_F_NoHMA		equ	00000000000000000000000000000100B
V86_CB_F_NoHMABit	equ	2		; HMA is disabled
V86_CB_F_LocalVMPSet	equ	00000000000000000000000000001000B
V86_CB_F_LocalVMPSetBit equ	3		; Local array is inited
V86_CB_F_XMSLocked	equ	00000000000000000000000000010000B
V86_CB_F_XMSLockedBit	equ	4		; XMS is locked
V86_CB_F_EMSLocked	equ	00000000000000000000000000100000B
V86_CB_F_EMSLockedBit	equ	5		; EMS is locked

V86_CB_F_VMLocked	equ	00000000000000010000000000000000B
V86_CB_F_VMLockedBit	equ	16		; VM Memory is locked

V86_CB_F_SetXMSLimit	equ	01000000000000000000000000000000B
V86_CB_F_SetXMSLimitBit equ	30		; Have set a XMS limit for VM
V86_CB_F_SetEMSLimit	equ	10000000000000000000000000000000B
V86_CB_F_SetEMSLimitBit equ	31		; Have set a EMS limit for VM

;
; Bits of EMM_Reenter_Flags
;


;
; Macros for converting Linear Page number into a pointer into the
;   VMPages array entry for that page
;
GlobalPageToVMPPtr MACRO Page_Register,Scratch_Register
	lea	Page_Register, VMPagesArr[Page_Register*SIZE VM_Page_Struc]
	ENDM

;
; EBX = VM Handle
;
.erre	(SIZE VM_Page_Struc) EQ 2
LocalPageToVMPPtr MACRO Page_Register,Scratch_Register
	LOCAL	D20
IFDEF DEBUG
	mov	Scratch_Register,[V86_CB_Offset]
	bt	[ebx.&Scratch_Register.V86_CB_XMSEMSFlags],V86_CB_F_LocalVMPSetBit
	jc	short D20
	debug_out "LocalPageToVMPPtr before local array set"
D20:
ENDIF
	lea	Page_Register,[ebx][Page_Register*2].PerVMPagesArr
	add	Page_Register,[V86_CB_Offset]
	ENDM

;
; EBX = VM Handle
;
.erre	(SIZE VM_Page_Struc) EQ 2
LocalVMPPtrToPage MACRO Page_Register,Scratch_Register
	LOCAL	D20
	mov	Scratch_Register,[V86_CB_Offset]
IFDEF DEBUG
	bt	[ebx.&Scratch_Register.V86_CB_XMSEMSFlags],V86_CB_F_LocalVMPSetBit
	jc	short D20
	debug_out "LocalPageToVMPPtr before local array set"
D20:
ENDIF
	lea	Scratch_Register,[ebx.&Scratch_Register.PerVMPagesArr]
	sub	Page_Register,Scratch_Register
	shr	Page_Register,1 		; /2
	ENDM
