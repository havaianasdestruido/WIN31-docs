;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	DMLOCAL.INC
;
;   Version:	2.01
;
;   Date:	20-Jun-1988
;
;   Author:	ARR
;
;------------------------------------------------------------------------------


IFDEF DEBUG
;
;Bits of DM_D_QFlag
;
DM_DQ_CritS	EQU	00000001b
DM_DQ_CritSBit	EQU	0
DM_DQ_DOSCl	EQU	00000010b
DM_DQ_DOSClBit	EQU	1
DM_DQ_i28	EQU	00000100b
DM_DQ_i28Bit	EQU	2

DM_DQ_Aa	EQU	10000000b
DM_DQ_AaBit	EQU	7
ENDIF

DM_CS_Queue_Out MACRO S, V1, V2
	LOCAL	NoQueue
IFDEF DEBUG
VxD_DATA_SEG
IFNDEF DM_D_QFlag
Extrn DM_D_QFlag:byte
ENDIF
VxD_DATA_ENDS
	pushfd
	testmem [DM_D_QFlag],DM_DQ_CritS
	jz	short NoQueue
  IFNB <V2>
	queue_out	S, V1, V2
  ELSE
    IFNB <V1>
	queue_out	S, V1
    ELSE
	queue_out	S
    ENDIF
  ENDIF
ENDIF
NoQueue:
IFDEF DEBUG
	popfd
ENDIF
	ENDM

DM_DC_Queue_Out MACRO S, V1, V2
	LOCAL	NoQueue
IFDEF DEBUG
VxD_DATA_SEG
IFNDEF DM_D_QFlag
Extrn DM_D_QFlag:byte
ENDIF
VxD_DATA_ENDS
	pushfd
	testmem [DM_D_QFlag],DM_DQ_DOSCl
	jz	short NoQueue
  IFNB <V2>
	queue_out	S, V1, V2
  ELSE
    IFNB <V1>
	queue_out	S, V1
    ELSE
	queue_out	S
    ENDIF
  ENDIF
ENDIF
NoQueue:
IFDEF DEBUG
	popfd
ENDIF
	ENDM

DM_28_Queue_Out MACRO S, V1, V2
	LOCAL	NoQueue
IFDEF DEBUG
VxD_DATA_SEG
IFNDEF DM_D_QFlag
Extrn DM_D_QFlag:byte
ENDIF
VxD_DATA_ENDS
	pushfd
	testmem [DM_D_QFlag],DM_DQ_i28
	jz	short NoQueue
  IFNB <V2>
	queue_out	S, V1, V2
  ELSE
    IFNB <V1>
	queue_out	S, V1
    ELSE
	queue_out	S
    ENDIF
  ENDIF
ENDIF
NoQueue:
IFDEF DEBUG
	popfd
ENDIF
	ENDM

;
; Max size of ROMDOS that we support
;
MAX_ROMDOS_PAGES	equ	20h	; 128K

;
; MAX number of HiDOS blocks we support
;
HIDOSMAXCNT	EQU	16

.errnz	(HIDOSMAXCNT AND 0011b) 	; Must be mult of 16

Max_Supported_DOS_Call EQU 6Ch

;
; DOSMMGR Control block structure
;
Max_DOS_Crit_Sections EQU 10h

DM_Control_Blk_Struc STRUC

DM_CB_DOS_Crit_Count	dd	0
DM_CB_Crit_Count	db	Max_DOS_Crit_Sections DUP (0)
DM_VM_Terminate_Call	dd	0
DM_VM_Terminate_RefData dd	?
DM_VM_LocHiDOSHnd	dd	0
DM_Inv_CDSBitFld	dd	0	; 26 bits 0-25 for drives A-Z
DM_Inv_CDSEventHnd	dd	0	; event handle to flag update scheduled

DM_CB_Flags		dw	0
DM_CB_Last_File_Handle	dw	0
DM_CB_Last_Seek 	dd	0
DM_CB_PSP_Selector	dw	?
DM_CB_DTA_Selector	dw	?
DM_CB_DTA_Offset	dd	?

DM_Last_DTA_Buffer	dd	0

DM_CB_Real_DTA		dd	?

DM_CB_Glbl_Evnt_Hand	dd	?

DM_Wraith_Page_Hand	dd	0

IFDEF DEBUG
DM_CB_PspAdj		dd	?
ENDIF


;
; This is a bit array that has one bit for each Hi DOS block
;
DM_CB_HiDOSAlloFlags	dw	(HIDOSMAXCNT / 16) dup (0)

;
; Stuff for DOS patches
;
DM_CB_P10RemCnt 	dw	?
DM_CB_P10State		db	?

DM_Control_Blk_Struc ENDS

;
; PM App Control Block Structure
;
DM_PM_App_CB_Struc	STRUC
DM_Mem_Block_List	dd	?	; Pointer to first mem block
DM_PACB_Prev_23h	df	?
DM_PACB_Prev_24h	df	?
DM_PACB_Prev_DTA	df	?
DM_PACB_Prev_PSP_Sel	dw	?
DM_PACB_Real_PSP_Seg	dw	?	; Real mode PSP segment
DM_PM_App_CB_Struc	ENDS

;
; Bits of DM_CB_Flags
;
DM_CB_F_Exec_Set	equ	0000000000000001b
DM_CB_F_Exec_SetBit	equ	0
DM_CB_F_SYSPreBat	equ	0000000000000010b
DM_CB_F_SYSPreBatBit	equ	1		; Set in SYS VM when finished
DM_CB_F_Wait_Exec	equ	0000000000000100b
DM_CB_F_Wait_ExecBit	equ	2		; Waiting for our EXEC
DM_CB_F_Seen_Exec	equ	0000000000001000b
DM_CB_F_Seen_ExecBit	equ	3		; Waiting for INT 21 after our EXEC
DM_CB_F_Exec_Done	equ	0000000000010000b
DM_CB_F_Exec_DoneBit	equ	4		; VM is now UP and happy
DM_CB_F_ReflectCtrlC	equ	0000000000100000b
DM_CB_F_ReflectCtrlCBit equ	5		; Reflect ^C into VM
DM_CB_F_IndosStt	equ	0000000001000000b
DM_CB_F_IndosSttBit	equ	6		; Own Crit on INDOS POLL
DM_CB_F_IndosEvnt	equ	0000000010000000b
DM_CB_F_IndosEvntBit	equ	7		; Have scheduled INDOS event
DM_CB_F_V86Locked	equ	0000000100000000b
DM_CB_F_V86LockedBit	equ	8		; Local Hi DOS blocks are
						;  always LOCKED when VM
						;  is runnable.
DM_CB_F_IResume 	equ	0000001000000000b
DM_CB_F_IResumeBit	equ	9		; Initial resume flag, this
						;  bit gates the interaction
						;  of the initial Resume_VM
						;  and VM_Init.
DM_CB_F_HiDosMap	equ	0000010000000000b
DM_CB_F_HiDosMapBit	equ	10		; Hi DOS arenas are currently
						;  linked in to the VM arenas.
;
; Table of DOS location patches.
;
; The patches contain searches for code which includes reference to DOS data.
;	when the data moves, the patches are different. This is a table of the
;	offsets of the data we are looking for.
;
;
DOS_PATCH	struc
DOSVER_Maj	db	?	; DOS Major version
DOSVER_Min	db	?	; DOS Minor version
DOS_SAVEDS	dw	?	; Offset of SAVEDS
DOS_SAVEBX	dw	?	; Offset of SAVEBX
DOS_INDOS	dw	?	; Offset of INDOS
DOS_USER_ID	dw	?	; Offset of USER_ID
DOS_CRITPATCH	dw	?	; Offset of CRITPATCH
;
; Extra DOS 5.0 field
;
DOS_UMB_HEAD	dw	?	; Offset of UMB_HEAD
DOS_PATCH	ends


; Structure used during EXEC DOS calls

DME_Stack_Size		EQU	200h		; 512 bytes of VM stack

DM_Exec_VM_Struc STRUC
DME_Exec_FCB1	db	0,"           ",0,0,0,0 ; FCB
DME_Exec_FCB2	db	0,"           ",0,0,0,0 ; FCB
DME_Exec_Param	dw	0			; Environment
DME_Tail_Ptr	dd	?			; Ptr to cmd line arguments
DME_FCB1_Ptr	dd	?			; Ptr to FCB
DME_FCB2_Ptr	dd	?			; Ptr to FCB
DME_Exec_Tail	db	130 DUP (0)		; Command line arguments
DME_Program_Str db	128 DUP (0)		; Program path + name
DME_Default_Dir db	68 DUP (0)		; Default directory string
;
; PLEASE NOTE!!!!!! THIS STACK IS ALLOWED TO OVERFLOW DURING INIT INTO
; THE DATA BELOW. For this reason we must be SURE that _DOSMGR_Set_Exec_VM_Data
; COMPLETELY INITIALIZES ALL THE FIELDS BELOW!!!
;
DME_Stack	db	DME_Stack_Size DUP (?)	; Stack for VM during simulate calls

DM_Exec_VM_Struc ENDS

; Structure used to maintain memory blocks allocated to an app.

Mem_Block_Struc	STRUC
	mem_block_handle	dd	? ; handle returned by PageAllocate
	next_mem_blck_addr	dd	? ; lin. addr. of next mem block
	mem_block_selector	dw	? ; selector to this block
Mem_Block_Struc ENDS

;
; Structure used for Hi DOS arena management
;
HiDOSBlock	STRUC

HiDOSSeg	dw	?	; SEG of actual block (arena at -1 from here)
HiDOSSize	dw	?	; DOS size of block (excluding arenas)
HiDOSBFlags	dw	?	; Flags
		dw	?	; unused
HiDOSTrailArena dd	?	; Pointer to arena data for trail arena
HiDOSHandPgOff	dd	?	; Page Offset in DM_VM_LocHiDOSHnd handle
				;   of first page of this HiDOS block

HiDOSBlock	ENDS

HiDOSInitBlkPnt EQU	DWORD PTR HiDOSTrailArena

;
; Bits of HiDOSBFlags
;
HD_F_IsLast	    equ     0000000000000001B
HD_F_IsLastBit	    equ     0	    ; Block is marked last
HD_F_HasTrail	    equ     0000000000000010B
HD_F_HasTrailBit    equ     1	    ; Page block is in includes trail arena
				    ;	HiDOSTrailArena points to data.
HD_F_FragFrnt	    equ     0000000000000100B
HD_F_FragFrntBit    equ     2	    ; Block had frag off front
HD_F_FragBack	    equ     0000000000001000B
HD_F_FragBackBit    equ     3	    ; Block had frag off front
HD_F_FragFrntSml    equ     0000000000010000B
HD_F_FragFrntSmlBit equ     4	    ; Frag block at front is too small
HD_F_FragBackSml    equ     0000000000100000B
HD_F_FragBackSmlBit equ     5	    ; Frag block at back is too small
HD_F_FragFrntUped   equ     0000000001000000B
HD_F_FragFrntUpedBit equ    6	    ; Front frag block Size was uped
HD_F_FragBackDowned equ     0000000010000000B
HD_F_FragBackDownedBit equ  7	    ; Back frag block Size was uped
HD_F_IsBad	    equ     0000000100000000B
HD_F_IsBadBit	    equ     8	    ; block is not appropriate
HD_F_IsUMB	    equ     0000001000000000B
HD_F_IsUMBBit	    equ     9	    ; block is managed by V86MMGR UMB manager
