;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Title:    FINST.INC - Includes for findinst.asm of DOSMGR device
;
;   Module:
;
;   Version:  0.00
;
;   Date:     7/7/88
;
;   Author:   ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   09/18/86  0.00
;
;******************************************************************************

MAXDEVICES	equ	128	; Maximum number of device drivers we support
MAXGLOBALDEVS	equ	10h	; Maximum number of GLOBAL= entries we support
MAXHEAPINSTH	equ	10h	; Maximum number of instance structure heap
				;   handles
NUMINSTBLOCK	equ    100	; Number of instance structures to allocate at
				;   a time off the heap

;   INTERNALLY DEFINED DOS BIOS TYPES used in DOS_BIOS_OEM

; In adding additional entries to this list, FindInst will need to be updated

DBO_OthersBios		equ	0
DBO_CompaqDosBios	equ	1
DBO_MSPackagedProduct	equ	2
DBO_ATTDosBios		equ	4
DBO_ZenithDosBios	equ	5
DBO_HPDosBios		equ	6
DBO_OlivettiDosBios	equ	23h

; Zenith configuration table information (See findinst.asm for additional info.)
ZenithConfigPtr		equ	0
WIN386InstanceData	equ	0fh


;   DOS OEM Number returned from Int 21/30 and used in DOS_OEM_Number

DON_IBM_Compaq		equ	0
DON_others1		equ	1
DON_others2		equ	2


EndTest 		equ	0
MachineID		equ	1
StringCompare		equ	2

;------------------------------------------------------------------------------
;
;	     DOS Version Dependant Instance Structures and Equates
;
;------------------------------------------------------------------------------

Find_Stack	    equ     0  ; DOS Stack location is dynamic and must be found
MaxStackSize	equ	512
MinStackSize	equ	32
MaxStackCount	equ	64
MinStackCount	equ	8
Last_Inst_Field     equ     0

BIOS31_SegBase	    equ     70h
BIOS32_SegBase	    equ     70h
BIOS33_SegBase	    equ     70h
BIOS40_SegBase	    equ     70h

DOS_Version_Data    macro   VerNumMaj, VerNumMin, SegBase, StackOff, StartInst, AuxInstPtr
		    db	    VerNumMin
		    db	    VerNumMaj
		    dw	    SegBase
		    dd	    StackOff
		    dd	    StartInst
		    dd	    AuxInstPtr
		    endm

DOS_Ver_Data_Record struc
DV_VerNumMin	    db	    ?
DV_VerNumMaj	    db	    ?
DV_SegBase	    dw	    ?
DV_StackOff	    dd	    ?
DV_StartInst	    dd	    ?
DV_AuxInstPtr	    dd	    ?
DOS_Ver_Data_Record ends

DV_DOS_Inst_field   macro   off,    len,    stat
		    dw	    off
		    dw	    len
		    dw	    stat
		    endm

DV_DOS_Inst_Record  struc
DDI_off 	    dw	    ?
DDI_len 	    dw	    ?
DDI_status	    dw	    ?
DV_DOS_Inst_Record  ends

DV_BIOS_Inst_field  macro   seg,    off,    len,    stat
		    dw	    seg
		    dw	    off
		    dw	    len
		    dw	    stat
		    endm

DV_BIOS_Inst_Record struc
DBI_seg 	    dw	    ?
DBI_off 	    dw	    ?
DBI_len 	    dw	    ?
DBI_status	    dw	    ?
DV_BIOS_Inst_Record ends

DOS_Stack_struc struc
DS_Count	    dw	    ?
DS_Next 	    dw	    ?
DS_Size 	    dw	    ?
DS_Address	    dd	    ?
DOS_Stack_struc ends

DOS_33_Stack_struc struc
DS33_SPARE	    DW	    ?	    ; SPARE FIELD BUT LEAVE THESE IN ORDER
DS33_STACKCOUNT     DW	    ?
DS33_STACKAT	    DW	    ?
DS33_STACKSIZE	    DW	    ?
DS33_STACK_ADDR     DD	    ?
DS33_FIRSTENTRY     DW	    ?
DS33_LASTENTRY	    DW	    ?
DS33_NEXTENTRY	    DW	    ?
DOS_33_Stack_struc ends

;;;;;------------------------------------------------------------------------------
;;;;;
;;;;;			    Novell Instance Data Structure
;;;;;
;;;;;------------------------------------------------------------------------------
;;;;
;;;;Novell_Inst_struc struc
;;;;NovellSeg		DW	?
;;;;NovellOff		DW	?
;;;;NovellSz		DW	?
;;;;Novell_Inst_struc ends

;
; The following equates define the WIN386/DOS extended instancing/patching
; API.
;

;
; The CX function numbers for the AX=1607h INT 2Fh BX=0015h DOSMGR
;   call outs
;
DOSMGR_CallOut_GetInternInstance	equ	0
DOSMGR_CallOut_SetDOSPatches		equ	1
DOSMGR_CallOut_RemoveDOSPatches 	equ	2
DOSMGR_CallOut_GetStructSize		equ	3
DOSMGR_CallOut_GetExtInstance		equ	4
DOSMGR_CallOut_GetDeviceSize		equ	5

;
; Magic return values for the call outs (except DOSMGR_CallOut_GetInternInstance)
;
DMCO_Signature_AX	equ	0B97Ch
DMCO_Signature_DX	equ	0A2ABh

;
; Bit field returned by DOSMGR_CallOut_GetExtInstance
;
I_IDed_CDS_Instance		equ	0000000000000001B
I_IDed_CDS_InstanceBit		equ	0	    ; CDS instance data IDed
I_IDed_SFT_Instance		equ	0000000000000010B
I_IDed_SFT_InstanceBit		equ	1	    ; SFT instance data IDed
I_IDed_DevList_Instance 	equ	0000000000000100B
I_IDed_DevList_InstanceBit	equ	2	    ; Dev list instance data IDed
I_IDed_DOSSwap_Instance 	equ	0000000000001000B
I_IDed_DOSSwap_InstanceBit	equ	3	    ; DOS Swap instance data IDed

;
; Bit field used on DOSMGR_CallOut_SetDOSPatches and DOSMGR_CallOut_RemoveDOSPatches
;
WPN_CRITSEC	EQU	0000000000000001B
WPN_CRITSECBit	EQU	0		; critical section enable.  If accepted,
					; patch address is never returned,
					; critical sections are just enabled.

WPN_USERID	EQU	0000000000000010B
WPN_USERIDBit	EQU	1		; Nop setting and checking of user ID
					;  in DISP.ASM, SVRCALL.ASM, HANDLE.ASM

WPN_RAWIO	EQU	0000000000000100B
WPN_RAWIOBit	EQU	2		; Turn int 3F (raw read) calls on
					; STDIN to poll loops, in DISP.ASM

WPN_TRPSTK	EQU	0000000000001000B
WPN_TRPSTKBit	EQU	3		; Trap stack fault (in SYSINIT) to
					;  WIN386

WPN_INSDSK	EQU	0000000000010000B
WPN_INSDSKBit	EQU	4		; BIOS patch to trap "Insert disk N:"
					;  to WIN386

;
; Bit field used on DOSMGR_CallOut_GetStructSize
;
GetSize_CDS	EQU	0000000000000001B
GetSize_CDSBit	EQU	0		; Return size in bytes of ONE CDS

.list
