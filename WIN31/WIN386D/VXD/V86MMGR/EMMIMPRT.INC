;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1989-1990
;
;   Module:   EMMIMPRT.INC - defines for EMM import from EMM386 driver.
;
;   Version:  1.00
;
;   Date:     Aug 6, 1989
;
;   Author:   ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   08/06/89  Original
;******************************************************************************

;
; Structure which describes one contiguous region of free physical
;  pages which the LIMulator is not using and WIN386 can therefore
;  use. 1.10 IMPORT ONLY.
;
EMM_Import_FreeReg	struc

  Import_Free_Start	dd	?		; Starting page #
  Import_Free_Cnt	dd	?		; # of 4k pages

EMM_Import_FreeReg	ends

;
; Structure of the xMS handle information, 1.10 IMPORT ONLY.
;
EMM_Import_xMSHnd	struc

  Import_xMS_Hand	dw	?		; xMS handle #
  Import_xMS_Flags	dw	?
  Import_xMS_Size	dd	?		; Size in K-bytes
  Import_xMS_PhysAddr	dd	?		; Lock addr of handle

EMM_Import_xMSHnd	ends
;
; Bits of Import_xMS_Flags
;
xHF_Imp_Unused		equ	00000001B
xHF_Imp_UnusedBit	equ	0		; Handle is not allocated

;
; Structure of the Free UMB information, 1.10 IMPORT ONLY.
;
EMM_Import_FreeUMB	struc

  Import_Free_UMB_Seg	dw  ?			; Starting segment addr of free UMB.
  Import_Free_UMB_Size	dw  ?			; Size of free UMB in paragraphs.

EMM_Import_FreeUMB	ends

;
; Structure of handle info structure imported
;
EMM_Import_Handle	struc

    ImportHandleNum	db	?		; INT 67h handle number
    ImportHandleFlags	db	?		; Flags
    ImportHandleName	db	8 dup (?)	; Name of handle
    ImportNumLogPages	dw	?		; Size of handle in 16k pages
    ImportPhysPtrToPTEs dd	?		; Pointer to Page Table where
						;   handle is mapped so its
						;   physical addresses can be
						;   obtained.
EMM_Import_Handle	ends
;
; Bits of ImportHandleFlags
;
HF_Imp_HasName		equ	00000001B
HF_Imp_HasNameBit	equ	0		; Handle has a name
HF_Imp_SavedContext	equ	00000010B
HF_Imp_SavedContextBit	equ	1		; Handle has context saved
HF_Imp_Unused		equ	00000100B
HF_Imp_UnusedBit	equ	2		; No handle at this location


;
; Structure of UMB info structure imported
;
XMS_Import_UMB_Map	struc

    Import_UMB_Page0	dd	?		; Phys addr at 0th page of UMB
    Import_UMB_Page1	dd	?		; Phys addr at 1st page of UMB
    Import_UMB_Page2	dd	?		; Phys addr at 2nd page of UMB
    Import_UMB_Page3	dd	?		; Phys addr at 3rd page of UMB

XMS_Import_UMB_Map	ends


;
; Structure of the entries in the context array imported. One entry per 16
;   K emm page.
;
EMM_Import_Context	struc

    Import_Cntxt_Flags	db	?		; Flags
    Import_Cntxt_Hand	db	?		; EMM handle number mapped here
    Import_Cntxt_LPag	dw	?		; Logical page mapped here
    Import_Cntxt_PPag	db	?		; Physical EMM page # (these
						;   are the INT 67h interface
						;   phys page numbers) of this
						;   page.
    Import_Cntxt_EFlgs	db	?		; Non EMM UMB region flags

EMM_Import_Context	ends
;
; Bits of Import_Cntxt_Flags
;
I_Ctxt_F_IsEMM		equ	00000001B	; Is an EMM mappable page
I_Ctxt_F_IsEMMBit	equ	0
I_Ctxt_F_LIM320 	equ	00000010B	; Is part of the 3.20 EMM window
I_Ctxt_F_LIM320Bit	equ	1
I_Ctxt_F_UMBPg0 	equ	00000100B	; Is a UMB page in page 0
I_Ctxt_F_UMBPg0Bit	equ	2
I_Ctxt_F_UMBPg1 	equ	00001000B	; Is a UMB page in page 1
I_Ctxt_F_UMBPg1Bit	equ	3
I_Ctxt_F_UMBPg2 	equ	00010000B	; Is a UMB page in page 2
I_Ctxt_F_UMBPg2Bit	equ	4
I_Ctxt_F_UMBPg3 	equ	00100000B	; Is a UMB page in page 3
I_Ctxt_F_UMBPg3Bit	equ	5
;
; NOTE that it is incorrect if I_Ctxt_F_IsEMM is set AND one or more of the
;      I_Ctxt_F_UMBPg? bits is set.
;
;
; If one or more of the I_Ctxt_F_UMBPg? bits is set, this field is the
;   index into the XMS_Import_UMB_Map structure array of the structure that
;   identifies the physical pages mapped for the UMB.
;
Import_Cntxt_UMB_Indx	equ	byte ptr Import_Cntxt_Hand
;
; Bits of Import_Cntxt_EFlgs. These are set ONLY if I_Ctxt_F_IsEMM
;  is clear and at least one of the I_Ctxt_F_UMBPg? bits is clear.
;
I_Ctxt_EF_Pg0Msk	equ	00000011B
I_Ctxt_EF_Pg0Shf	equ	0
I_Ctxt_EF_Pg1Msk	equ	00001100B
I_Ctxt_EF_Pg1Shf	equ	2
I_Ctxt_EF_Pg2Msk	equ	00110000B
I_Ctxt_EF_Pg2Shf	equ	4
I_Ctxt_EF_Pg3Msk	equ	11000000B
I_Ctxt_EF_Pg3Shf	equ	6

I_Ctxt_EF_Unknown	equ	0
I_Ctxt_EF_Useable	equ	1
I_Ctxt_EF_NotUseable	equ	2
I_Ctxt_EF_Invalid	equ	3

;
; ENTRY
;	OffReg -> EMM_Import_Context
;	BaseReg -> first EMM_Import_Context of context
;	WARNING NEITHER REG CAN BE EAX!!!!!!
; EXIT
;	OffReg = V86 Segment that corresponds to OffReg
; USES
;	EAX,OffReg FLAGS
;
.erre (SIZE EMM_Import_Context) LT 07Fh
ImpCntxtPtrToSegment MACRO   OffReg,BaseReg
	LOCAL	D10
	push	(SIZE EMM_Import_Context)
	sub	OffReg,BaseReg
	mov	eax,OffReg
	idiv	byte ptr [esp]	    ; index of entry in AL
	add	esp,4
IFDEF DEBUG
	or	ah,ah
	jz	short D10
	debug_out "ImpCntxtPtrToSegment non zero remainder"
D10:
ENDIF
	movzx	OffReg,al
;;;;	    shl     OffReg,14	    ; Times 16k per page (yields Laddr)
;;;;	    shr     OffReg,4	    ; Convert to segment
;;;; Combine all of above
	shl	OffReg,10
	ENDM

;
; ENTRY
;	PgReg = 4k page #
;	BaseReg -> first EMM_PageStruc of context
;	WARNING NEITHER REG CAN BE EAX!!!!!!
; EXIT
;	Carry Set
;	    PgReg is not the first 4k page of an EMM_PageStruc
;	Carry Clear
;	    PgReg -> EMM_PageStruc that corresponds to page #
; USES
;	EAX,PgReg FLAGS
;
.erre (SIZE EMM_Import_Context) EQ 6
P4kPageNumToImpCntxtPtr MACRO	PgReg,BaseReg
	Local BadPg
	test	PgReg,0003h
	stc
	jnz	short BadPg
IFDEF DEBUG
	cmp	PgReg,100h
	cmc			; Would be JAE BadPg
	jc	short BadPg
ENDIF
	shr	PgReg,2 	; Indx - 4 4k pages per 16k page
	mov	eax,PgReg
	shl	eax,1		; X 2
	shl	PgReg,2 	; X 4
	add	PgReg,eax	; X 6
	add	PgReg,BaseReg	; This clears carry (better not overflow)
BadPg:
	ENDM


;
; The number of EMM_Import_Context structures in the EMM_Import_Cntxt array
;
IMPCNTXTSZ		EQU	64

;
; Size of the vendor/product ID strings
;
IDSTRNGLEN		EQU	20

;
; The structure of the data pointed to by the EMM_Import_Data_Phys_Ptr pointer
;
EMM_Import_Data 	struc

    EMM_Import_Flags	dw	?		; Flags
    EMM_Import_Length	dw	?		; Length of structure
    EMM_Import_Version	dw	?		; Version of structure
    EMM_Import_OSKey	dd	?		; OS Key
    EMM_Import_Cntxt	db	(IMPCNTXTSZ * (SIZE EMM_Import_Context)) dup (?)
    EMM_Import_CntxtSz	db	?		; 4E03h return value

    EMM_Import_UMB_Cnt	db	?		; Size of UMB array
;;    EMM_Import_UMB	  db	  (EMM_Import_UMB_Cnt * (SIZE EMM_Import_UMB_Map)) dup (?)
;;    EMM_Import_Hnd_Cnt  db	  ?		  ; Size of Handle array
;;    EMM_Import_Hands	  db	  (EMM_Import_Hnd_Cnt * (SIZE EMM_Import_Handle)) dup (?)
;;END OF 1.00 IMPORT DATA
;;    EMM_Import_INT67	  dd	  ?		  ; INT 67 back door, 0 for none
;;    EMM_Import_HMAAlsPhPtr dd   ?		  ; Pointer HMA alias PT
;;    EMM_Import_Free_Cnt db	  ?		  ; Size of free region array
;;    EMM_Import_FreePhys db	  (EMM_Import_Free_Cnt * (SIZE EMM_Import_FreeReg)) dup (?)
;;    EMM_Import_xMS_Cnt  db	  ?		  ; Size of xMS handle array
;;    EMM_Import_xMSHnds  db	  (EMM_Import_xMS_Cnt * (SIZE EMM_Import_xMSHnd)) dup (?)
;;    EMM_Import_FreeUMB_Cnt db   ?		  ; Size of Free UMB array
;;    EMM_Import_FreeUMBA db	  (EMM_Import_FreeUMB_Cnt * (SIZE EMM_Import_FreeUMB)) dup (?)
;;END OF 1.10 IMPORT DATA
;;    EMM_Import_Vendor   db	  IDSTRNGLEN dup (?)
;;    EMM_Import_Product  db	  IDSTRNGLEN dup (?)

EMM_Import_Data 	ends

;
; Bits of EMM_Import_Flags
;
EMM_I_F_FRSAlloced	equ	0000000000000001B
EMM_I_F_FRSAllocedBit	equ	0
EMM_I_F_HandHasContext	equ	0000000000000010B
EMM_I_F_HandHasContextBit equ	1
;
; 1.10 import only
;
EMM_I_F_NoXMSHndInfo	equ	0000000000000100B
EMM_I_F_NoXMSHndInfoBit equ	2		; 0 counts in xMS info fields
						;   indicate "don't know"
EMM_I_F_AlsHMAIsFree	equ	0000000000001000B
EMM_I_F_AlsHMAIsFreeBit equ	3		; Aliased HMA was free when
						;   WIN386 started
EMM_I_F_NoXMSUMBInfo	equ	0000000000010000B
EMM_I_F_NoXMSUMBInfoBit equ	4		; 0 counts in xMS info fields
						;   indicate "don't know"

;
; Structure of the data returned on the IOCTL call to the EMM driver
;
EMM_Import_IOCTL_Data	struc

    EMM_Import_Data_Phys_Ptr	dd	?   ; PHYSICAL 32 bit address of the
					    ;	EMM_Import_Data structure
    EMM_Import_API_Version_Maj	db	?   ; API version #
    EMM_Import_API_Version_Min	db	?

EMM_Import_IOCTL_Data	ends

;
; For the IOCTL to get the data and version number of importable EMM info
;   the IOCTL read subfunction is encoded in the first byte of the IOCTL
;   read buffer.
;
EMM_IMPRT_IOCTL_FUNC	equ	1

;
; Current version number restriction of WIN386 on EMM_Import_API_Version
;
EMM_IMPORT_MIN_VER	equ	0100h
EMM_IMPORT_MAX_VER	equ	010Bh
