;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1989-1990
;
;   Title:    XMSDEF.INC  Include for WIN386 XMS driver
;
;
;   Module:   XMSDEF.INC - defines for XMS code.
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

XMSVERSION	equ	0200h		; Version of XMS
XMSREV		equ	0205h		; Rev of driver

MAX_RES_HANDLES 	EQU	128	; Number of res handles we support
					;   via MANUAL init.

MAX_XMS_HANDLES_PER_VM	EQU	32	; Per VM handle limit

	INCLUDE xemsminm.inc
;
; Reserve this many 4k pages from largest free block size if XMS allocs are
;   not locked. (Applies to "Total amount of Free extended memory" return)
;
XMS_UNLOCK_RESERVE	EQU	128	; Reserve 512K if not locked
;
; Reserve this many 4k pages from largest possible size if XMS allocs are
;   locked. (Applies to "Total amount of Free extended memory" return)
;
XMS_LOCK_RESERVE	EQU	16	; Reserve 64K if locked
;
; Do not indicate that XMS allocs greater than this many 1k pages will
;   work (Applies to "Size of largest free extended memory block" return)
;
XMS_MAX_ALLOC_SIZE	EQU	2048	; Limit to 2 Meg at a whack


INVALID_FUNCTION	EQU	080h
VDISK_INSTALLED 	EQU	081h
A20_ERROR		EQU	082h

GENERAL_DRIVER_ERROR	EQU	08Eh
UNRECOVERABLE_ERROR	EQU	08Fh
NO_HMA			EQU	090h
HMA_INUSE		EQU	091h
SIZE_LT_HMAMIN		EQU	092h
HMA_NOT_ALLOCATED	EQU	093h

NO_FREE_EXT_MEM 	EQU	0A0h
NO_FREE_HANDLES 	EQU	0A1h
INVALID_HANDLE		EQU	0A2h
INV_SOURCE_HANDLE	EQU	0A3h
INV_SOURCE_OFFSET	EQU	0A4h
INV_DEST_HANDLE 	EQU	0A5h
INV_DEST_OFFSET 	EQU	0A6h
INVALID_LENGTH		EQU	0A7h
INVALID_OVERLAP 	EQU	0A8h
PARITY_ERROR		EQU	0A9h
HANDLE_NOT_LOCKED	EQU	0AAh
HANDLE_LOCKED		EQU	0ABh
LOCK_COUNT_OVERFLOW	EQU	0ACh
LOCK_FAILURE		EQU	0ADh

SMALLER_UMB_AVAILABLE	EQU	0B0h
NO_UMBS_AVAILABLE	EQU	0B1h
INVALID_UMB_ADDR	EQU	0B2h

;
; Structure for function 0Bh - Move Extended Memory
;
ExtMemMoveStruct	STRUC
    Mv_Length		dd	?
    Mv_SourceHandle	dw	?
    Mv_SourceOffset	dd	?
    Mv_DestHandle	dw	?
    Mv_DestOffset	dd	?
ExtMemMoveStruct	ENDS

;
; For each GLOBAL XMS handle that we find out info about one of these
;   is allocated and chained into the ResXMSHandlesInfo array
;
XMS_GlobalInfo		STRUC
XMS_Glbl_Addr		dd	?	; Address (PhysLinearBase NOT added)
XMS_Glbl_Size		dd	?	; Size in K-bytes
XMS_Glbl_Handle 	dw	?	; The resident XMS handle for this handle
XMS_Glbl_Lock_Cnt	dw	?	; How many LOCKS we have made on it
					;  XMS_Glbl_Addr is valid ONLY if this
					;  is non-zero
XMS_Glbl_Flags		dw	?	; Flags
			dw	?	; Unused pad to dword
XMS_GlobalInfo		ENDS

XMS_Glbl_F_Inuse	equ	0000000000000001B
XMS_Glbl_F_InuseBit	equ	0
XMS_Glbl_F_Imprt	equ	0000000000000010B
XMS_Glbl_F_ImprtBit	equ	1
XMS_Glbl_F_Discd	equ	0000000000000100B
XMS_Glbl_F_DiscdBit	equ	2


;
; For each of our XMS handles one of these structures is allocated off the
;	heap
;
XMS_HandleHead		STRUC
  W386MemHand		dd     ?		; MMGR handle for EMM handle memory
  W386MemHandLaddr	dd     ?		; MMGR linear address of handle
  HandSize4k		dd     ?		; Size of handle in 4k pages
  HandSizeAlloced	dd     ?		; Size of handle as allocated
  HandFlgs		dw     ?		; Flags
  Res_XMS_Handle	dw     ?		; Actual handle #
XMS_HandleHead		ENDS

;
; Bits of HandFlgs
;
HF_IsZeroLength 	EQU	0000000000000001B
HF_IsZeroLengthBit	EQU	0

;
; For each per VM UMB one of these structures is allocated off the heap
;    and linked into the AllocedUMBsList in XMS_BaseStruct
;
UMB_HandleHead		STRUC
  UMB_Next		dd	?		; Link to next list element
  UMB_StrtSeg		dw	?		; Segment of start of UMB
  UMB_Size		dw	?		; Size of UMB in paragraphs
UMB_HandleHead		ENDS

;
; XMS driver supports AT MOST this many free UMB regions
;
MAXBASEFREEUMBS 	EQU	16
;
; If we fragment a UMB on an alloc, the left over piece must be AT LEAST
;   this many paras in size. If it is less than this, we will not fragment,
;   but instead just give the caller a larger UMB than he asked for.
;
MINUMBFRAGSIZE		EQU	10h
;
; The array of base free UMBs available is an array of these structures.
;
UMBBase_Hand		STRUC
  UMBBase_TrueStrtSeg	dw	?		; RAW start segment
  UMBBase_StrtSeg	dw	?		; Page rounded start seg
  UMBBase_Size		dw	?		; Page rounded size (may be 0)
UMBBase_Hand		ENDS

;
; For each VM that uses XMS handles one of these structures is allocated
;	off the heap
;
XMS_BaseStruct		STRUC
  XMSHandleTable	dd	MAX_XMS_HANDLES_PER_VM DUP(0)
  XMSTotal4kPgs 	dd	?		; Total mem alloced
  HMAW386Hand		dd	?
  HMAW386HandLaddr	dd	?
  AllocedUMBsList	dd	?
  XMSFlags		dw	?
  A20EnableCount	dw	?
XMS_BaseStruct		ENDS

;
; Bits of XMSFlags
;
A20_GlobalEnabled	EQU	0000000000000001B
A20_GlobalEnabledBit	EQU	0
HasLocalHMA		EQU	0000000000000010B
HasLocalHMABit		EQU	1
LocalHMAIsMapped	EQU	0000000000000100B
LocalHMAIsMappedBit	EQU	2
