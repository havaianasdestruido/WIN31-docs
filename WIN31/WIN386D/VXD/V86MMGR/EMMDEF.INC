;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1989-1990
;
;   Module:   EMMDEF.INC - defines for EMM code.
;
;   Version:  0.04
;
;   Date:     June 21, 1986
;
;   Author:   ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   06/21/86  Original
;   06/25/86  0.02	Changed HANDLE_CNT to 255 to match LIM spec
;   07/06/86  0.04	Changed save area struct
;   12/29/88  3.00	EMM for version 3.00
;******************************************************************************

;******************************************************************************
;	G E N E R A L	D E F I N E S
;******************************************************************************

EMM_VERSION		EQU	40h

RAW_PAGE_SIZE		EQU	0400h

VCPI_EMM_FUNC		EQU	0DEh

FIRST_EMM_FUNC		EQU	40h

MAX_HANDLE_SIZE_4kPGS	EQU	10000h	; Because  EMM_PageStruc.HandMap4kOffset
					;   is a WORD

MAX_HANDLE_SIZE_16kPGS	EQU	(MAX_HANDLE_SIZE_4kPGS / 4)

;
; Reserve this many 4k pages from largest free block size if EMM allocs are
;   not locked. (Applies to "Available EMM 16k Pages")
;
EMM_UNLOCK_RESERVE	EQU	128	; Reserve 512K if not locked
;
; Reserve this many 4k pages from largest possible size if XMS allocs are
;   locked. (Applies to "Available EMM 16k Pages")
;
EMM_LOCK_RESERVE	EQU	16	; Reserve 64K if locked

NUM_PAGE_CONTEXTS	EQU	64	; 64 16k pages = 1Meg

VM_HANDLE_CNT		EQU	255	; maximum # of EMM handles per VM
					;  NOTE THAT THIS CANNOT BE 256!!!
					;  Null handle is handle 0FFh

FRS_COUNT		EQU	16	; number of 'Fast Register Sets'

	INCLUDE xemsminm.inc

MAP_CALL_STACK_FRAME_SIZE EQU	12	; # bytes on stack used by map and call

;
; Signature at start of user contexts
;
; NOTE THAT THE SIGNATURE IS ONLY THREE BYTES!!!!!!!!!!!!!!!
;
USERCONTEXTSIGMASK	EQU	0FFFFFF00h
USERCONTEXTSIG		EQU	("W38 " AND USERCONTEXTSIGMASK)
;
; The LOW byte of the signature is used to ID a context page that maps
;   less than 16K (tail page of handle 0 is only place this happens).
;
;   Byte = 0 if there isn't one.
;
;	and	?l,Sig_LowByte_PageSTIndx  Yields PageSTIndx of of context page
;
;	and	?l,Sig_LowByte_MpCntMsk
;	shr	?l,Sig_LowByte_MpCntShft   Yields COUNT of 4k pages mapped (<4)
;
Sig_LowByte_PageSTIndx	EQU	00111111B
.erre (NUM_PAGE_CONTEXTS-1) LE Sig_LowByte_PageSTIndx
Sig_LowByte_MpCntMsk	EQU	11000000B
Sig_LowByte_MpCntShft	EQU	6


Source_GT_Dest_Flag	EQU	80h	; Source > Destination for copy / xchg
Overlap_Flag		EQU	40h	; Copy overlapping memory
Source_Is_EMM_Flag	EQU	20h	; Source handle is conventional mem
Dest_Is_EMM_Flag	EQU	10h	; Dest handle is conventional mem

;******************************************************************************
;	S T A T U S   D E F I N E S
;******************************************************************************
EMM_OK			    EQU     0
EMM_SW_MALFUNCTION	    EQU     080h
EMM_HW_MALFUNCTION	    EQU     081h
INVALID_HANDLE		    EQU     083h
INVALID_FUNCTION	    EQU     084h
NO_MORE_HANDLES 	    EQU     085h
SAVED_PAGE_DEALLOC	    EQU     086h
NOT_ENOUGH_EXT_MEM	    EQU     087h
NOT_ENOUGH_FREE_MEM	    EQU     088h
ZERO_PAGES		    EQU     089h
LOG_PAGE_RANGE		    EQU     08Ah
PHYS_PAGE_RANGE 	    EQU     08Bh
SAVE_AREA_FULL		    EQU     08Ch
MAP_PREV_SAVED		    EQU     08Dh
NO_MAP_SAVED		    EQU     08Eh
INVALID_SUBFUNCTION	    EQU     08Fh

; LIM 4.0 extras

INVALID_ATTRIBUTE_TYPE	    EQU     090h
FEATURE_NOT_SUPPORTED	    EQU     091h
VALID_OVERLAP		    EQU     092h
INSUFFICIENT_EMM_PAGES	    EQU     093h
CONVENTIONAL_EMM_OVERLAP    EQU     094h
INVALID_OFFSET		    EQU     095h
INVALID_REGION_LENGTH	    EQU     096h
OVERLAPPING_EXCHANGE	    EQU     097h
INVALID_MEMORY_TYPE	    EQU     098h
FRSETS_UNSUPPORTED	    EQU     099h
INVALID_FRSET		    EQU     09Ah
NO_MORE_FRSETS		    EQU     09Bh
FRSET_NON_ZERO		    EQU     09Ch
FRSET_UNDEFINED 	    EQU     09Dh
FRSET_NO_DMA		    EQU     09Eh
FRSET_INVALID_DMA	    EQU     09Fh
HANDLE_NAME_NOT_FOUND	    EQU     0A0h
DUPLICATE_HANDLE_NAME	    EQU     0A1h
INVALID_WRAPAROUND	    EQU     0A2h
SOURCE_CORRUPTED	    EQU     0A3h
ACCESS_DENIED		    EQU     0A4h


;******************************************************************************
;	GET/SET PAGE MAP SUBFUNCTION CODES
;******************************************************************************
GSPM_GET		equ	0
GSPM_SET		equ	1
GSPM_GETSET		equ	2
GSPM_SIZE		equ	3

;
; OSEnabled Values
;
OS_IDLE 		equ	0
OS_ENABLED		equ	1
OS_DISABLED		equ	2

;
; Structure for function 4D GetAllEMMHandlePages
;
handle_page_struct	STRUC
    emm_handle			dw	?
    pages_alloc_to_handle	dw	?
handle_page_struct	ENDS

;
; Structure for function 4F GetSetPartial
;
partial_page_map_struct 	STRUC
    mappable_segment_count	dw	?
    mappable_segment		dw	? ; dw mappable_segment_count DUP(?)
partial_page_map_struct 	ENDS

;
; Structures used as arguments to function 50 MapHandleArray
;

; For subfunction 0:
log_to_phys_map_struct		STRUC
    log_page_number_0		dw	?
    phys_page_number_0		dw	?
log_to_phys_map_struct		ENDS

; For subfunction 1:
log_to_segment_map_struct	STRUC
    log_page_number_1		dw	?
    mappable_segment_address	dw	?
log_to_segment_map_struct	ENDS

;
; Used by function 54 GetHandleDirectory
;
handle_dir_struct	STRUC
    handle_value	dw	?
    handle_name 	db	8 DUP(?)
handle_dir_struct	ENDS

;
; Used by Map and Jump and Map and Call
;
log_phys_map_struct	STRUC
    log_page_number		dw	?
    phys_page_number_seg	dw	?
log_phys_map_struct	ENDS

;
; Used by function 55 AlterMapAndJump
;
map_and_jump_struct	STRUC
    target_address0	dd	?
    log_phys_map_len	db	?
    log_phys_map_ptr	dd	?
map_and_jump_struct	ENDS

;
; Used by function 56 AlterMapAndCall
;
map_and_call_struct	STRUC
    target_address		dd	?
    new_page_map_len		db	?
    new_page_map_ptr		dd	?
    old_page_map_len		db	?
    old_page_map_ptr		dd	?
    MCreserved			dw	4 DUP(?)
map_and_call_struct	ENDS

res_handle   EQU  WORD PTR MCreserved
res_subfunc  EQU  BYTE PTR MCreserved+2

;
; Used by function 57 MoveExchangeMemory
;
move_xchg_source_dest_struct	STRUC
    region_length		dd	?
    source_memory_type		db	?
    source_handle		dw	?
    source_initial_offset	dw	?
    source_initial_seg_page	dw	?
    dest_memory_type		db	?
    dest_handle 		dw	?
    dest_initial_offset 	dw	?
    dest_initial_seg_page	dw	?
move_xchg_source_dest_struct	ENDS

move_xchg_source_dest_SubStruc	STRUC
    sub_memory_type		db	?
    sub_handle			dw	?
    sub_initial_offset		dw	?
    sub_initial_seg_page	dw	?
move_xchg_source_dest_SubStruc	ENDS

;
; Used by function 58 GetMappablePAddrArray
;
mappable_phys_page_struct	STRUC
    phys_page_segment		dw	?
    phys_page_number		dw	?
mappable_phys_page_struct	ENDS

;
; Used by function 59 GetInformation
;
hardware_info_struct	STRUC
    raw_page_size_		dw	?
    alternate_register_sets	dw	?
    context_save_area_size	dw	?
    DMA_register_sets		dw	?
    DMA_channel_operation	dw	?
hardware_info_struct	ENDS


;
; For each page of a mapping context one of these structures is allocated
;
EMM_PageStruc		STRUC
  EMMHandleMapped	db	?	; EMM handle number of page mapped here
  Handle4kMapCnt	db	?	; 4k page count mapped starting here
  PSFlags		db	?	; Flags
  PartialIndx		db	?	; Used in GetSetPartial
  HandMap4kOffset	dw	?	; Offset in MMGR handle of first page
			db	2 DUP(?)
EMM_PageStruc		ENDS
;
; For Partial page map save restore we have a slightly smaller version
;   of the EMM_PageStruc
;
EMM_PPageStruc		STRUC
  EMMHandleMappedP	db	?	; EMM handle number of page mapped here
  Handle4kMapCntP	db	?	; 4k page count mapped starting here
  PSFlagsP		db	?	; Flags
  PartialIndxP		db	?	; Used in GetSetPartial
  HandMap4kOffsetP	dw	?	; Offset in MMGR handle of first page
EMM_PPageStruc		ENDS
;
; EMMHandleMapped is only a byte, handles numbered 0 - (VM_HANDLE_CNT-1)
;
.errnz VM_HANDLE_CNT GT (0FFh + 1)
;
; Bits of PSFlags
;
PS_F_NotEMM		EQU	00000001B
PS_F_NotEMMBit		EQU	0		; Not an EMM mappable page
PS_F_InvalidPg		EQU	00000010B
PS_F_InvalidPgBit	EQU	1		; Part of the page array, but
						; cannot allow anything but
						; handle 0 maps here. This deals
						; with the case where part of
						; the array imported from EMM386
						; lies below first VM page
PS_F_LIM320		EQU	00010000B
PS_F_LIM320Bit		EQU	4		; Part of the LIM 3.20 window
PS_F_NullPgMapped	EQU	00100000B
PS_F_NullPgMappedBit	EQU	5		; NUL handle is mapped here
PS_F_BaseHndMapped	EQU	01000000B
PS_F_BaseHndMappedBit	EQU	6		; Special handle 0 mapped here
PS_F_GlblHndMapped	EQU	10000000B
PS_F_GlblHndMappedBit	EQU	7		; A global handle is mapped here

;
; This is a compressed form of the EMM_PageStruc used to save contexts in
;	user address space
;
USER_EMM_PageStruc	     STRUC
  U_EMMHandleMapped	  db	  ?	  ; EMM handle number of page mapped here
  U_HandMap4kOffset	  dw	  ?	  ; Offset in MMGR handle of first page
USER_EMM_PageStruc	     ENDS
;
; EMMHandleMapped is only a byte, handles numbered 0 - (VM_HANDLE_CNT-1)
;
.errnz VM_HANDLE_CNT GT (0FFh + 1)

;
; The size in bytes of a mapping context
;
EMM_CONTEXT_SIZE	EQU    (NUM_PAGE_CONTEXTS * (SIZE EMM_PageStruc))
EMM_320_CONTEXT_SIZE	EQU    (4 * (SIZE EMM_PageStruc))

;
; ENTRY
;	OffReg -> EMM_PageStruc
;	BaseReg -> first EMM_PageStruc of context
; EXIT
;	OffReg = V86 Segment that corresponds to EMM_PageStruc
; USES
;	OffReg FLAGS
;
.erre (SIZE EMM_PageStruc) EQ 8
PageSTPtrToSegment MACRO   OffReg,BaseReg
	sub	OffReg,BaseReg
;;;;	    shr     OffReg,3	    ; index of entry
;;;;	    shl     OffReg,14	    ; Times 16k per page (yields Laddr)
;;;;	    shr     OffReg,4	    ; Convert to segment
;;;; Combine all of above
	shl	OffReg,7
	ENDM

;
; ENTRY
;	SegReg -> V86 Segment
;	BaseReg -> first EMM_PageStruc of context
; EXIT
;	Carry Set
;	    SegReg is an invalid SEGMENT for an EMM_PageStruc
;	Carry Clear
;	    SegReg -> EMM_PageStruc that corresponds to segment
; USES
;	SegReg FLAGS
;
.erre (SIZE EMM_PageStruc) EQ 8
SegmentToPageSTPtr MACRO   SegReg,BaseReg
	Local BadSeg
	test	SegReg,03FFh	; Seg must be 16K aligned
	stc			; Set error
	jnz	short BadSeg
;;;;	    shl     SegReg,4	    ; Segment to Laddr
;;;;	    shr     SegReg,14	    ; / 16k per EMM page
;;;;	    shl     SegReg,3	    ; times size EMM_PageStruc
;;;; Combine all of above
	shr	SegReg,7
	add	SegReg,BaseReg	; This clears carry (better not overflow)
BadSeg:
	ENDM

;
; ENTRY
;	OffReg -> EMM_PageStruc
;	BaseReg -> first EMM_PageStruc of context
; EXIT
;	OffReg = 4k page # of first 4k page of EMM_PageStruc
; USES
;	OffReg FLAGS
;
.erre (SIZE EMM_PageStruc) EQ 8
PageSTPtrTo4kPageNum MACRO   OffReg,BaseReg
	sub	OffReg,BaseReg
;;;;	    shr     OffReg,3	    ; index of entry
;;;;	    shl     OffReg,2	    ; Times 4 4k pages per 16k page
;;;; Combine all of above yields
	shr	OffReg,1
	ENDM

;
; ENTRY
;	PgReg = 4k page #
;	BaseReg -> first EMM_PageStruc of context
; EXIT
;	Carry Set
;	    PgReg is not the first 4k page of an EMM_PageStruc
;	Carry Clear
;	    PgReg -> EMM_PageStruc that corresponds to page #
; USES
;	PgReg FLAGS
;
.erre (SIZE EMM_PageStruc) EQ 8
P4kPageNumToPageSTPtr MACRO   PgReg,BaseReg
	Local BadPg
	test	PgReg,0003h
	stc
	jnz	short BadPg
IFDEF DEBUG
	cmp	PgReg,100h
	cmc			; Would be JAE BadPg
	jc	short BadPg
ENDIF
;;;;	    shr     PgReg,2	    ; PageSTIndx - 4 4k pages per 16k page
;;;;	    shl     PgReg,3	    ; Index X Size PageST
;;;; Combine all of above
	shl	PgReg,1
	add	PgReg,BaseReg	; This clears carry (better not overflow)
BadPg:
	ENDM


;
; ENTRY
;	IndxReg = 0 based EMM_PageStruc Index
;	BaseReg -> first EMM_PageStruc of context
; EXIT
;	IndxReg -> corresponding EMM_PageStruc
; USES
;	IndxReg FLAGS
;
.erre (SIZE EMM_PageStruc) EQ 8
PageSTIndxToPageStPtr MACRO   IndxReg,BaseReg
	Local	D20
IFDEF DEBUG
	cmp	IndxReg,NUM_PAGE_CONTEXTS
	jb	short D20
	debug_out "PageSTIndxToPageStPtr bad index #IndxReg"
D20:
ENDIF
	lea	IndxReg,[BaseReg][IndxReg*8]
	ENDM

;
; ENTRY
;	OffReg -> EMM_PageStruc
;	BaseReg -> first EMM_PageStruc of context
; EXIT
;	OffReg = 0 based EMM_PageStruc Index
; USES
;	OffReg FLAGS
;
.erre (SIZE EMM_PageStruc) EQ 8
PageSTPtrToPageStIndx MACRO   OffReg,BaseReg
	sub	OffReg,BaseReg
	shr	OffReg,3		; index of entry
	ENDM

;
; For each EMM handle one of these is allocated off the heap and its address
;   is placed in the appropriate spot in the HandleTable array
;
EMM_HandleHead		STRUC
  W386MemHand	   dd	  ?				; MMGR handle for EMM handle memory
  W386MemHandLaddr dd	  ?				; MMGR linear address of handle
  HandSavedContext db	  EMM_320_CONTEXT_SIZE DUP (0)	; Context for func 8 and 9
  HandSize4k	   dd	  ?				; Size of handle in 4k pages
  HandFlgs	   db	  ?				; Flags
  EMM_HandNum	   db	  ?				; EMM handle
  HandName	   db	  8 DUP(0)			; Handle name
EMM_HandleHead		ENDS
;
; Fields if HF_IsGlobal is set
;
W386GlbHandPtr	   EQU	  DWORD PTR W386MemHand
;
; In the case of a global handle, W386GlbHandPtr points to this structure
;    This structure is GLOBAL, it is not per VM. There is one for each
;    global handle and it is shared by all VMs.
;    The EMM_HandleHead structure is also shared by all VMs for global
;    handles.
;
EMM_GlblHandle	    STRUC
EMM_GlblNumEnts     dw	   ?
EMM_GlblArray	    db	   ?		; Array of EMM_GlblNumEnts EMM_GlblReg structs
EMM_GlblHandle	    ENDS

EMM_GlblReg	    STRUC
EMM_Glbln4kPgs	    dw	   ?		; Size of region in 4K pages
EMM_GlbPhysPg	    dw	   ?		; Physical page # of start of region
EMM_GlblReg	    ENDS

;
; EMM_HandNum is only a byte handles numbered 0 - (VM_HANDLE_CNT-1)
;
.errnz VM_HANDLE_CNT GT (0FFh + 1)
;
; Bits of HandFlgs
;
HF_HasName		EQU	00000001B
HF_HasNameBit		EQU	0
HF_SavedContext 	EQU	00000010B
HF_SavedContextBit	EQU	1
HF_IsZeroLength 	EQU	00000100B
HF_IsZeroLengthBit	EQU	2
HF_HndCntxtBusy 	EQU	00001000B
HF_HndCntxtBusyBit	EQU	3

HF_IsNullHand		EQU	00100000B
HF_IsNullHandBit	EQU	5
HF_IsBaseHand		EQU	01000000B
HF_IsBaseHandBit	EQU	6
HF_IsGlobal		EQU	10000000B
HF_IsGlobalBit		EQU	7

.erre PS_F_NullPgMappedBit  EQ HF_IsNullHandBit
.erre PS_F_BaseHndMappedBit EQ HF_IsBaseHandBit
.erre PS_F_GlblHndMappedBit EQ HF_IsGlobalBit

;
; When a VM uses EMM one of these structures is allocated to it off the heap
;
EMMBaseStructure	STRUC
  OSKey 		  dd	  0			    ; OS key variable
  CurContext		  db	  EMM_CONTEXT_SIZE DUP (0)  ; Current map context
  FRSArray		  dd	  (FRS_COUNT-1) dup (0)     ; heap handles of FRS
  PhysPgToPageSTIndex	  db	  NUM_PAGE_CONTEXTS dup(0)  ; PhysPage # map array
  EMMHandleTable	  dd	  VM_HANDLE_CNT DUP(0)	    ; EMM Handle table
  EMMTotal4kPgs 	  dd	  ?			    ; Total mem alloced
  EMMSvArea0Linear	  dd	  ?			    ; Save area for FRS 0
  EMMSvArea0SegOffset	  dd	  ?			    ; Save area for FRS 0
  EMMUserConTxtSz	  dw	  ?			    ; Size of user contexts
  LIM320BaseSeg 	  dw	  ?			    ; SEG of 3.20 window
  LIM320BaseSelector	  dw	  ?			    ; PM Selector of 3.20 window
  EMMBaseFlags		  db	  0			    ; Various EMM flags
  EMMUserConTxtCnt	  db	  ?			    ; Size of user contexts
  CurrentFRS		  db	  ?			    ; Current FRS in use
  OSEnabled		  db	  OS_IDLE		    ; OS enable flag
EMMBaseStructure	ENDS

.erre	OS_IDLE EQ 0

;
; bits of EMMBaseFlags
;
EMM_BSF_SetAs320User	equ	00000001b
EMM_BSF_SetAs320UserBit equ	0
EMM_BSF_SetAs400User	equ	00000010b
EMM_BSF_SetAs400UserBit equ	1
EMM_BSF_AllowEMMBA0	equ	00000100b
EMM_BSF_AllowEMMBA0Bit	equ	2
EMM_BSF_HndTabBusy	equ	00001000b
EMM_BSF_HndTabBusyBit	equ	3
EMM_BSF_FRSArrBusy	equ	00010000b
EMM_BSF_FRSArrBusyBit	equ	4
EMM_BSF_CurCntxtBusy	equ	00100000b
EMM_BSF_CurCntxtBusyBit equ	5

;***********************************************
;
; Validate_EMMHandle - check the handle in DX
;
;	ENTRY:	EDX = Handle as per LIM4.0 spec
;		EDI -> EMMBaseStructure for VM
;
;	EXIT:	If the handle is invalid jump To Death_Label, otherwise,
;		EDX points to the EMM_HandleHead structure of the handle
;
;	USES:	EDX,FLAGS
;
;***********************************************
Validate_EMMHandle MACRO   Death_Label

	cmp	edx, VM_HANDLE_CNT		 ;Q: handle in range ?
	jae	Death_Label			;  N: go to error label
	mov	edx, [edi.EMMHandleTable][edx*4]; convert handle to pointer
	or	edx,edx 			; Is this an active handle?
	je	Death_Label			;  N: return error

	ENDM
