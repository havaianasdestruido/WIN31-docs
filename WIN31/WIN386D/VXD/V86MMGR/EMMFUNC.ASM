PAGE 58,132
;******************************************************************************
TITLE EMMFUNC.ASM
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	EMMFUNC.ASM -
;
;   Version:	3.00
;
;   Date:	26 Dec 1988
;
;   Author:	ARR
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   26 Dec 1988 00  Original
;
;==============================================================================

	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

	INCLUDE VMM.Inc
	INCLUDE opttest.Inc
	INCLUDE Debug.Inc
	INCLUDE v86loc.inc
	INCLUDE emmdef.inc

;******************************************************************************
;				 E X T E R N A L S
;******************************************************************************


VxD_CODE_SEG

Extrn	EMMGetBaseStruc:near
Extrn	CleanUpCurContext:near
Extrn	SetContext:near
Extrn	CopyOutUserContext:near
Extrn	CopyInUserContext:near
Extrn	MapHandlePageSTPtr:near
Extrn	MapHandlePhysPg:near
Extrn	AlterMapFromUserStruc:near
Extrn	SetAs320EMMUser:near
Extrn	SetAs400EMMUser:near
Extrn	V86MMGR_Sim_V86_Far_Call:near
Extrn	EMM_Check_Paging:near

VxD_CODE_ENDS


VxD_DATA_SEG

Extrn	V86_CB_Offset:dword
Extrn	EMM_MaxSize4k:dword
Extrn	EMM_4kTotal:dword
Extrn	AMACRetCSIP:dword
Extrn	EMM_Global_Impt_Hand0Bias:dword
Extrn	EMM_Reenter_Count:byte

ALIGN 4
;
; Jmp table for function 5Bh
;
AMRS_map LABEL DWORD
	dd	offset32 AMRS_get	   ; 0
	dd	offset32 AMRS_set	   ; 1
	dd	offset32 AMRS_size	   ; 2
	dd	offset32 AMRS_allocate	   ; 3
	dd	offset32 AMRS_deallocate   ; 4
	dd	offset32 AMRS_noDMA	   ; 5 AMRS_DMAallocate
	dd	offset32 AMRS_noDMA	   ; 6 AMRS_DMAassign
	dd	offset32 AMRS_noDMA	   ; 7 AMRS_DMAdeassign
	dd	offset32 AMRS_noDMA	   ; 8 AMRS_DMAfree

;
; Hardware info struc for all VMs
;
;   raw page size = 16k
;   num fast register sets (FRS_COUNT-1, base register set not included in count)
;   size in bytes for context save = 0 -- Computed when needed
;   num DMA channnels = 0
;   DMA channel operation = 0
;
emm40_info	hardware_info_struct <RAW_PAGE_SIZE,FRS_COUNT-1,0,0,0>

	public	NullEMMHandle
NullEMMHandle	EMM_HandleHead <>


EMMstatus   db	0		; "Hardware" error state. Our "hardware"
				;    is always just fine.......

VxD_DATA_ENDS


VxD_ICODE_SEG

VxD_ICODE_ENDS


VxD_IDATA_SEG

VxD_IDATA_ENDS


VxD_ICODE_SEG

VxD_ICODE_ENDS


VxD_CODE_SEG

;******************************************************************************
;
;   GetEMMVersion
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] = 46h
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	Client AL = Version #
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetEMMVersion, PUBLIC

IFDEF NOISY
	trace_out "EMM GetEMMVersion"
ENDIF
	mov	[ebp.Client_AL], EMM_VERSION
;
; NOTE FALL THROUGH!!!!!!
;
IF2
	.errnz $-GetStatus
ENDIF
EndProc GetEMMVersion

;******************************************************************************
;
;   GetStatus
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] = 40h OR FALL THROUGH FROM OTHER FUNCS
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetStatus, PUBLIC

	mov	al,[EMMStatus]
	mov	[ebp.Client_AH],al
	ret

EndProc GetStatus

;******************************************************************************
;
;   GetPageFrameAddress
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 41h
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	Client BX = Page frame address
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetPageFrameAddress, PUBLIC

IFDEF NOISY
	trace_out "EMM GetPageFrameAddress"
ENDIF
	cmp	[EMM_MaxSize4k],0		; Are we doing anything (GLOBAL)
	je	DEBFAR NoPFErrChkBs		; No
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoEMS  ; LOCAL
	jnz	DEBFAR NoPFErrChkBs		; No
GetBs:
	call	EMMGetBaseStruc
	jc	EMMSoftErr

	call	SetAs320EMMUser
	jc	EMMSoftErr

	movzx	eax,[edi.LIM320BaseSeg]
	or	eax,eax
	jnz	DEBFAR SetPFRet
	mov	[ebp.Client_BX],0B000h		    ; In case error is ignored
    ;
    ; WARNING DO NOT CHANGE THE CODE HERE WITHOUT MAKING A SIMILAR
    ;	CHANGE TO THE CODE AT ChkLpxxx2: in EMMMISC.ASM
    ;
	lea	edx,[edi.CurContext]

	VMMCall _GetLastV86Page

	inc	eax
	add	eax,3
	and	eax,0FFFFFFFCh		; Up to next 16k boundary
	mov	ecx,100h
	sub	ecx,eax
	jbe	short EMMHWErr
	shr	ecx,2			; 4 pages per EMM page
	jecxz	EMMHWErr

	P4kPageNumToPageSTPtr eax,edx
IFDEF DEBUG
	jnc	short XXD10
	debug_out "P4kPageNumToPageSTPtr Failed 1"
XXD10:
ENDIF
ChkLpxxx:
	testmem [eax.PSFlags],PS_F_NotEMM
	jnz	short ChkNxt

	PageSTPtrToSegment eax,edx

	mov	[ebp.Client_BX],ax
EMMHWErr:
	mov	[ebp.Client_AH],EMM_HW_MALFUNCTION  ; No 3.20 window
	ret


;
; The EMM driver is "off" in this VM. This function only works if we
;     have GLOBAL EMM (base structure already set)
;
NoPFErrChkBs:
	cmp	[ebx.esi.V86_CB_EMSBaseStrucHnd],0
	jne	GetBs
	mov	[ebp.Client_BX],0B000h		    ; In case error is ignored
	jmp	short EMMHWErr

ChkNxt:
	add	eax,SIZE EMM_PageStruc
	loop	ChkLpxxx
	jmp	short EMMHWErr

SetPFRet:
	mov	[ebp.Client_BX],ax
	jmp	GetStatus

EndProc GetPageFrameAddress

;******************************************************************************
;
;   GetUnallocatedPageCount
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 42h OR 5901h
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = status
;	Client BX = Unallocated pages
;	Client DX = Total pages
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetUnallocatedPageCount, PUBLIC

IFDEF NOISY
	trace_out "EMM GetUnallocatedPageCount"
ENDIF
	xor	ecx,ecx 		; Assume EMM is off
	xor	edx,edx
	cmp	[EMM_MaxSize4k],0	; Are we doing anything (GLOBAL)
	je	short SetNoneRet	; No
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoEMS  ; LOCAL
	jnz	short SetNoneRet	; No
	call	EMM_Check_Paging
	jnc	short GetCnt_OK
    ;
    ; NOTE here that we say 0 mem if pager cannot page. The attempted
    ;	allocation may actually work, but if this guy touches the EMS memory
    ;	at a "no paging" time, we will be much more unhappy. So it is
    ;	safest to just say "ain't no mem" and not let him allocate it.
    ;
	debug_out "Returning 0 on Get Free EMM Pages because Pager cannot page now"
	jmp	short SetNoneRet

GetCnt_OK:
	call	EMMGetBaseStruc
	jc	EMMSoftErr

	call	InternalGetUnallPgCnt

SetNoneRet:
	mov	[ebp.Client_DX],cx
	mov	[ebp.Client_BX],dx
	jmp	GetStatus

EndProc GetUnallocatedPageCount

;******************************************************************************
;
;   InternalGetUnallPgCnt
;
;   DESCRIPTION:
;	Return total free, and largest alloc 16k page counts
;
;   ENTRY:
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	edi -> EMM base structure for EBX VM
;
;   EXIT:
;	EDX = Available EMM 16k Pages	 (High 16 bits are 0)
;	ECX = Total EMM 16k Pages for VM (High 16 bits are 0)
;
;   USES:
;	EAX,ECX,EDX,FLAGS
;
;==============================================================================

BeginProc InternalGetUnallPgCnt

	VMMCall _PageGetAllocInfo,<0>

	mov	ecx,eax
	mov	eax,EMM_UNLOCK_RESERVE
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	short NotLcked1
	xor	eax,eax
	cmp	ecx,edx
	jbe	short NotLcked1
	mov	eax,EMM_LOCK_RESERVE
	mov	ecx,edx
NotLcked1:
	sub	ecx,eax
	jnc	short SzOK1
	xor	ecx,ecx
SzOK1:
	mov	eax,[edi.EMMTotal4kPgs]
    ;
    ; Adjust this size down by the size of handle 0. The 4kTotals
    ;	include the size of handle 0, but the "in use" value we want
    ;	here should not include the size of handle 0.
    ;
	mov	edx,[edi.EMMHandleTable][0]	; Handle 0 handle
	or	edx,edx 		; Have handle 0?
	jz	short NoH0Adj6		; No, very odd and strange, EAX == 0
	mov	edx,[edx.HandSize4k]	; EDX = Size of handle 0
	sub	eax,edx
	jnc	short NoH0Adj6
	xor	eax,eax
NoH0Adj6:
	pushad
	sub	esp, SIZE DemandInfoStruc
	mov	edi, esp

	VMMCall _GetDemandPageInfo,<edi,0>

	mov	edx,[edi.DILin_Total_Count]
	add	esp, SIZE DemandInfoStruc
	cmp	edx,[ebx.esi.V86_CB_MaxEMSPages]
	jbe	short UseLinSz
	mov	edx,[ebx.esi.V86_CB_MaxEMSPages]
UseLinSz:
	mov	[esp.Pushad_EDX],edx
	popad
	cmp	edx,[EMM_MaxSize4k]
	jbe	short HaveTot
	mov	edx,[EMM_MaxSize4k]
HaveTot:
	cmp	[ebx.esi.V86_CB_MinEMSPoolCrSz4k],0
	je	short NoMinPl
	mov	ecx,edx
	mov	edx,[ebx.esi.V86_CB_MinEMSPoolCrSz4k]
	shr	edx,2				; 4K pages to 16k pages
	shr	ecx,2
	cmp	edx,ecx
	jbe	short UseEMMMax2
	mov	ecx,edx
	jmp	short UseEMMMax2

NoMinPl:
	shr	eax,2				; 4K pages to 16k pages
	shr	edx,2
	shr	ecx,2
	push	edx
	sub	edx,eax
	jnc	short NoRnd
	xor	edx,edx
NoRnd:
	cmp	edx,ecx
	jbe	short UseEMMMax
	mov	edx,ecx
UseEMMMax:
	pop	ecx
UseEMMMax2:
    ;
    ; The following prevents IDIOT LIM programs who go:
    ;		How many free LIM pages?
    ;		Allocate All free LIM pages
    ; From getting an error because the attemp is trying to alloc a block
    ;	which is too large for the EMM driver to manage on one handle.
    ;
.errnz	MAX_HANDLE_SIZE_16kPGS AND 0FFFF0000h
	cmp	edx,MAX_HANDLE_SIZE_16kPGS
	jbe	short NoLie1
	mov	edx,MAX_HANDLE_SIZE_16kPGS
NoLie1:
	testreg ecx,0FFFF0000h
	jz	short NoLie2
	mov	ecx,0000FFFFh
NoLie2:
	ret

EndProc InternalGetUnallPgCnt


;******************************************************************************
;
;   AllocateRawPages
;
;   DESCRIPTION:
;	SAME AS ALLOCATEPAGES IN OUR IMPLEMENTATION
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 5Ah
;
;   EXIT:
;	Client frame set for IRET
;	SEE AllocatePages
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc AllocateRawPages, PUBLIC

.erre RAW_PAGE_SIZE	EQ	0400h

;
; NOTE FALL THROUGH!!!!!!
;
IF2
	.errnz $-AllocatePages
ENDIF

EndProc AllocateRawPages

;******************************************************************************
;
;   AllocatePages
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 43h OR 5Ah
;	[ebp.Client_BX] = number of pages to allocate
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = status
;	Client DX = EMM Handle allocated
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc AllocatePages, PUBLIC

IFDEF NOISY
	trace_out "EMM AllocatePages"
ENDIF
	cmp	[EMM_MaxSize4k],0		; Are we doing anything (GLOBAL)
	je	EMMInsuffMemExt 		; No
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoEMS  ; LOCAL
	jnz	EMMInsuffMemExt 		; No

	call	EMMGetBaseStruc
	jc	EMMInsuffMemExt

	mov	esi,edi
	bts	[esi.EMMBaseFlags],EMM_BSF_HndTabBusyBit
IFDEF DEBUG
	jnc	short HNB30
	debug_out "Handle table is busy AllocatePages"
HNB30:
ENDIF
	jc	EMMInsuffHand
	lea	edi,[edi.EMMHandleTable]
	mov	ecx,VM_HANDLE_CNT
	xor	eax,eax
	cld
	repne	scasd
	jne	EMMInsuffHandRst
	sub	edi,4
	mov	eax,edi
	lea	ecx,[esi.EMMHandleTable]
	sub	eax,ecx
	shr	eax,2			; Handle #
	mov	[ebp.Client_DX],ax

	cmp	[ebp.Client_AH],43h
	jnz	short CheckCall5A
	cmp	[ebp.Client_BX],0	; Allocation of 0 pages not allowed
	jz	EMMZeroPgsRst		   ;  on call 43h
	jmp	short Alloc_OK

CheckCall5A:
	cmp	[ebp.Client_AL],1
	ja	short EMMInvSubFuncErrRst
	jmp	short Alloc_OK

EMMInvSubFuncErrRst:
	btr	[esi.EMMBaseFlags],EMM_BSF_HndTabBusyBit
	jmp	EMMInvSubFuncErr

Alloc_OK:
	push	edi
	mov	edi,esi
	mov	esi,[V86_CB_Offset]
	call	InternalGetUnallPgCnt
	mov	esi,edi
	pop	edi
	movzx	edx,[ebp.Client_BX]
	cmp	edx,ecx
	ja	EMMInsuffMemExtRst
	or	edx,edx
	jz	short SkipLimitChecks
	cmp	edx,MAX_HANDLE_SIZE_16kPGS
	ja	EMMInsuffMemExtRst
	shl	edx,2			; 4 4k pages per 16k EMM page
	mov	ecx,edx
    ;
    ; Check GLOBAL limit in ECX, Check VM limit in EDX
    ;
	add	ecx,[EMM_4kTotal]	; GLOBAL Total after ALLOC
	add	edx,[esi.EMMTotal4kPgs] ; LOCAL Total after ALLOC
    ;
    ; Adjust these sizes down by the size of handle 0. The 4kTotals
    ;	include the size of handle 0, but the LIMIT values we want to
    ;	not include the size of handle 0.
    ;
	mov	eax,[esi.EMMHandleTable][0]	; Handle 0 handle
	or	eax,eax 		; Have handle 0?
	jz	short NoH0Adj1		; No, very odd and strange, EAX == 0
	mov	eax,[eax.HandSize4k]	; EAX = Size of handle 0
NoH0Adj1:
	sub	ecx,eax
	jnc	short AdjOK1
	xor	ecx,ecx
AdjOK1:
	sub	edx,eax
	jnc	short AdjOK2
	xor	edx,edx
AdjOK2:
	cmp	ecx,[EMM_MaxSize4k]
	ja	EMMInsuffMemFreRst
	mov	eax,[V86_CB_Offset]
	cmp	edx,[ebx.eax.V86_CB_MaxEMSPages]
	ja	EMMInsuffMemFreRst
SkipLimitChecks:

	VMMCall _HeapAllocate,<<SIZE EMM_HandleHead>,HeapZeroInit>

	or	eax,eax
	jz	EMMInsuffMemFreRst
	mov	dword ptr [edi],eax
	btr	[esi.EMMBaseFlags],EMM_BSF_HndTabBusyBit
	movzx	edx,[ebp.Client_BX]
	or	edx,edx 		; Allocation of 0 pages?
	jz	EMMAllocZr		; Yes, set bit and done
	shl	edx,2			; 4 4k pages per 16k EMM page
	push	edx
	xor	eax,eax
	mov	ecx,[V86_CB_Offset]
	testmem [ebx.ecx.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	short EMSUnlock1
	or	eax,PageLocked
EMSUnlock1:

	VMMCall _PageAllocate,<edx,PG_VM,ebx,0,0,0,0,eax>

	pop	ecx
	or	eax,eax
	jz	InsuffMemFreTryMinPool
	mov	edi,dword ptr [edi]
	mov	[edi.W386MemHand],eax
	mov	[edi.W386MemHandLaddr],edx
	mov	[edi.HandSize4k],ecx
	add	[esi.EMMTotal4kPgs],ecx
	add	[EMM_4kTotal],ecx
	movzx	eax,[ebp.Client_DX]
	mov	[edi.EMM_HandNum],al
    ;
    ; Adjust Min pool if there is one
    ;
EMSAdjustMinPool:
	mov	edx,[V86_CB_Offset]
	mov	eax,[ebx.edx.V86_CB_MinEMSPoolCrSz4k]
	or	eax,eax
	jz	GetStatus
	sub	eax,ecx
	jbe	short FreeMinPool
	mov	[ebx.edx.V86_CB_MinEMSPoolCrSz4k],eax
	push	edx

	VMMCall _PageReAllocate,<[ebx.edx.V86_CB_MinEMSPoolHand],eax,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short EMSD20
	debug_out "_PageReAllocate shrink of min pool failed 1 AllocatePages"
EMSD20:
ENDIF
	pop	edx
	mov	[ebx.edx.V86_CB_MinEMSPoolHand],eax
	jmp	GetStatus

FreeMinPool:
	xor	eax,eax
	mov	[ebx.edx.V86_CB_MinEMSPoolCrSz4k],eax
	xchg	eax,[ebx.edx.V86_CB_MinEMSPoolHand]

	VMMCall _PageFree,<eax,0>

	jmp	GetStatus

EMMAllocZr:
	mov	[eax.HandFlgs],HF_IsZeroLength
;;;;	    mov     [eax.HandSize4k],0
	mov	edi,eax
	movzx	eax,[ebp.Client_DX]
	mov	[edi.EMM_HandNum],al
	jmp	GetStatus

EMMZeroPgsRst:
	btr	[esi.EMMBaseFlags],EMM_BSF_HndTabBusyBit
EMMZeroPgs:
	mov	[ebp.Client_AH],ZERO_PAGES
	ret

EMMInsuffHandRst:
	btr	[esi.EMMBaseFlags],EMM_BSF_HndTabBusyBit
EMMInsuffHand:
	mov	[ebp.Client_AH],NO_MORE_HANDLES
	ret

EMMInsuffMemExtRst:
	btr	[esi.EMMBaseFlags],EMM_BSF_HndTabBusyBit
EMMInsuffMemExt:
	mov	[ebp.Client_AH],NOT_ENOUGH_EXT_MEM
	ret

InsuffMemFreTryMinPool:
    ;
    ; suck from Min pool if there is one
    ;
	mov	edx,[V86_CB_Offset]
	mov	eax,[ebx.edx.V86_CB_MinEMSPoolCrSz4k]
	or	eax,eax
	jz	InsuffMemFreCleanUp
	sub	eax,ecx
	jb	InsuffMemFreCleanUp
	je	short TakeWholePool
	mov	[ebx.edx.V86_CB_MinEMSPoolCrSz4k],eax
	push	ecx
	push	edx

	VMMCall _PageReAllocate,<[ebx.edx.V86_CB_MinEMSPoolHand],eax,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short EMSD30
	debug_out "_PageReAllocate shrink of min pool failed 2 AllocatePages"
EMSD30:
ENDIF
	pop	edx
	pop	ecx
	mov	[ebx.edx.V86_CB_MinEMSPoolHand],eax
	jmp	short TryHandAgain

TakeWholePool:
	mov	[ebx.edx.V86_CB_MinEMSPoolCrSz4k],eax
	xchg	eax,[ebx.edx.V86_CB_MinEMSPoolHand]
	push	ecx

	VMMCall _PageFree,<eax,0>

	pop	ecx
TryHandAgain:
	xor	eax,eax
	mov	edx,[V86_CB_Offset]
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	short EMSUnlock4
	or	eax,PageLocked
EMSUnlock4:
	push	ecx

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,eax>

	pop	ecx
	or	eax,eax
	jz	short InsuffMemFreCleanUp
	mov	edi,dword ptr [edi]
	mov	[edi.W386MemHand],eax
	mov	[edi.W386MemHandLaddr],edx
	mov	[edi.HandSize4k],ecx
	add	[esi.EMMTotal4kPgs],ecx
	add	[EMM_4kTotal],ecx
	movzx	eax,[ebp.Client_DX]
	mov	[edi.EMM_HandNum],al
	jmp	GetStatus

InsuffMemFreCleanUp:
	xor	eax,eax
	xchg	eax,dword ptr [edi]

	VMMCall _HeapFree,<eax,0>

EMMInsuffMemFre:
	mov	[ebp.Client_AH],NOT_ENOUGH_FREE_MEM
	ret

EMMInsuffMemFreRst:
	btr	[esi.EMMBaseFlags],EMM_BSF_HndTabBusyBit
	jmp	short EMMInsuffMemFre

EndProc AllocatePages

;******************************************************************************
;
;   MapHandlePage
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 44h
;	[ebp.Client_AL] = Phys page number to map at
;	[ebp.Client_DX] = EMM handle
;	[ebp.Client_BX] = EMM handle logical page number to map
;
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc MapHandlePage, PUBLIC

IFDEF NOISY
	trace_out "EMM MapHandlePage"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMInvHandle

	cmp	[ebp.Client_AL],4
	jb	short SetAs320User
	call	SetAs400EMMUser
	jc	EMMSoftErr
	jmp	short SetUserDone

SetAs320User:
	call	SetAs320EMMUser
	jc	EMMSoftErr
SetUserDone:
	movzx	edx,[ebp.Client_DX]

	Validate_EMMHandle EMMInvHandle

	movzx	esi,[ebp.Client_BX]
	cmp	esi,0000FFFFh		; Special case null map?
	jnz	short DoMap		; No
	mov	edx,offset32 NullEMMHandle
DoMap:
	mov	ecx,1			; Map one page
	movzx	eax,[ebp.Client_AL]	; At this phys page number
	bts	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
IFDEF DEBUG
	jnc	short EMMD110
	debug_out "Can't map page cur context is busy MapHandlePage"
EMMD110:
ENDIF
	jc	EMMSoftErr
	call	MapHandlePhysPg
	pushfd				; Save carry
	clrflag [edi.EMMBaseFlags],EMM_BSF_CurCntxtBusy
	popfd
	jnc	GetStatus
SetAHEMMErr:
	mov	[ebp.Client_AH],ah
	ret

EndProc MapHandlePage

;******************************************************************************
;
;   DeallocatePages
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 45h
;	[ebp.Client_DX] = EMM handle
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc DeallocatePages, PUBLIC

IFDEF NOISY
	trace_out "EMM DeallocatePages"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMInvHandle

	movzx	edx,[ebp.Client_DX]
	or	edx,edx
	jz	EMMInvHandle		; Can't deallocate the 0th page

	Validate_EMMHandle EMMInvHandle

	testmem [edx.HandFlgs],HF_IsGlobal
IFDEF DEBUG
	jz	short DPD20
	debug_out "Handle is GLOBAL EMM DeallocatePages"
DPD20:
ENDIF
	jnz	EMMInvHandle		; Can't deallocate global handles
	testmem [edx.HandFlgs],HF_SavedContext
	jnz	EMMSpDeAllo
	xor	eax,eax
	movzx	edx,[ebp.Client_DX]
	bts	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
IFDEF DEBUG
	jnc	short EMMD50
	debug_out "Can't clean context, it's busy DeallocatePages"
EMMD50:
ENDIF
	jc	short NoClean
	lea	esi,[edi.CurContext]
	mov	ecx,NUM_PAGE_CONTEXTS
CleanPGLoop:
	testmem [esi.PSFlags],(PS_F_NotEMM+PS_F_InvalidPg)
	jnz	short SkipClean
	cmp	dl,[esi.EMMHandleMapped]
	jnz	short SkipClean
	push	esi
	push	ecx
	push	edx
	mov	eax,esi 	; EAX is EMM_PageStruc
	xor	esi,esi 	; Log page 0
	mov	ecx,1		; One EMM page (4 4k pages)
	mov	edx,offset32 NullEMMHandle

	call	MapHandlePageSTPtr
IFDEF DEBUG
	jnc	short DAPD10
	debug_out "MapHandlePageSTPtr failed DeallocatePages"
DAPD10:
ENDIF
	pop	edx
	pop	ecx
	pop	esi
SkipClean:
	add	esi,SIZE EMM_PageStruc
	loop	CleanPGLoop
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
NoClean:
	xor	eax,eax
	movzx	edx,[ebp.Client_DX]
	xchg	eax,[edi.EMMHandleTable][edx*4]
	testmem [eax.HandFlgs],HF_IsZeroLength
	jnz	SkipFree
	push	eax
	mov	ecx,[eax.HandSize4k]
	sub	[edi.EMMTotal4kPgs],ecx
IFDEF DEBUG
	jnc	short DAPD20
	debug_out "EMMTotal4kPgs underflow DeallocatePages"
DAPD20:
ENDIF
	sub	[EMM_4kTotal],ecx
IFDEF DEBUG
	jnc	short DAPD30
	debug_out "EMM_4kTotal underflow DeallocatePages"
DAPD30:
ENDIF
	mov	eax,[eax.W386MemHand]
	push	ecx

	VMMCall _PageFree,<eax,0>

	pop	ecx
    ;
    ; Check if this mem is supposed to go back into the MIN pool
    ;
	mov	edx,[V86_CB_Offset]
	mov	eax,[ebx.edx.V86_CB_MinEMSPoolOrSz4k]
	sub	eax,[ebx.edx.V86_CB_MinEMSPoolCrSz4k]
	jbe	short SkipPFree
	cmp	eax,ecx
	jae	short PutBackSet
	mov	ecx,eax
PutBackSet:			; Put ECX pages back into MIN pool
	mov	eax,[ebx.edx.V86_CB_MinEMSPoolHand]
	add	ecx,[ebx.edx.V86_CB_MinEMSPoolCrSz4k] ; Size delta to new size
	push	ecx
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	short EMSIsntLock
	mov	edx,PageLocked
	jmp	short EMSFlgsSet

EMSIsntLock:
	xor	edx,edx
EMSFlgsSet:
	or	eax,eax
	jz	short CrtMinPl

	VMMCall _PageReallocate,<eax,ecx,edx>

	jmp	short ChkRet

CrtMinPl:

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,edx>

ChkRet:
	pop	ecx		; New size of min pool
	or	eax,eax
	jz	short SkipPFree
	mov	edx,[V86_CB_Offset]
	mov	[ebx.edx.V86_CB_MinEMSPoolHand],eax
	mov	[ebx.edx.V86_CB_MinEMSPoolCrSz4k],ecx
SkipPFree:
	pop	eax
SkipFree:

	VMMCall _HeapFree,<eax,0>

	jmp	GetStatus

EMMSpDeAllo:
	mov	[ebp.Client_AH],SAVED_PAGE_DEALLOC
	ret

EndProc DeallocatePages

;******************************************************************************
;
;   SavePageMap
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 47h
;	[ebp.Client_DX] = EMM handle
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc SavePageMap, PUBLIC

IFDEF NOISY
	trace_out "EMM SavePageMap"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMNoSave

	call	SetAs320EMMUser
	jc	EMMSoftErr

	cmp	[edi.LIM320BaseSeg],0
	jz	EMMHWErr
	movzx	edx,[ebp.Client_DX]
	or	edx,edx
	jz	DEBFAR EMMInvHandle	; Can't save context on handle 0

	Validate_EMMHandle <DEBFAR EMMInvHandle>

	bts	[edx.HandFlgs],HF_HndCntxtBusyBit
IFDEF DEBUG
	jnc	short HNB10
	debug_out "Handle #EDX context busy SavePageMap"
HNB10:
ENDIF
	jc	EMMSoftErr
	bts	[edx.HandFlgs],HF_SavedContextBit
	jc	short EMMReSave
	bts	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
IFDEF DEBUG
	jnc	short EMMD60
	debug_out "Cur context busy SavePageMap"
EMMD60:
ENDIF
	jc	short EMMSoftErrRst
	lea	eax,[edx.HandSavedContext]
	lea	esi,[edi.CurContext]
	push	edi
	mov	edi,eax
Find320ContxtStart:
	testmem [esi.PSFlags],PS_F_LIM320
	jnz	short Copy320Cntxt
	add	esi,SIZE EMM_PageStruc
	jmp	Find320ContxtStart

Copy320Cntxt:
	mov	ecx,EMM_320_CONTEXT_SIZE / 4
.errnz EMM_320_CONTEXT_SIZE AND 003h
	cld
	rep	movsd
	pop	edi
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
	btr	[edx.HandFlgs],HF_HndCntxtBusyBit
	jmp	GetStatus

EMMReSave:
	btr	[edx.HandFlgs],HF_HndCntxtBusyBit
	mov	[ebp.Client_AH],MAP_PREV_SAVED
	ret

EMMSoftErrRst:
	btr	[edx.HandFlgs],HF_HndCntxtBusyBit
	jmp	EMMSoftErr

EMMInvHandle:
	mov	[ebp.Client_AH],INVALID_HANDLE
	ret

EMMNoSave:
	mov	[ebp.Client_AH],SAVE_AREA_FULL
	ret

EndProc SavePageMap

;******************************************************************************
;
;   RestorePageMap
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 48h
;	[ebp.Client_DX] = EMM handle
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc RestorePageMap, PUBLIC

IFDEF NOISY
	trace_out "EMM RestorePageMap"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMInvHandle

	cmp	[edi.LIM320BaseSeg],0
	jz	EMMHWErr
	movzx	edx,[ebp.Client_DX]

	Validate_EMMHandle EMMInvHandle

	bts	[edx.HandFlgs],HF_HndCntxtBusyBit
IFDEF DEBUG
	jnc	short HNB20
	debug_out "Handle #EDX context busy RestorePageMap"
HNB20:
ENDIF
	jc	EMMSoftErr
	btr	[edx.HandFlgs],HF_SavedContextBit
	jnc	short EMMNoRest
	sub	esp,EMM_CONTEXT_SIZE
	lea	eax,[edi.CurContext]
	mov	esi,esp
Find320ContxtStart2:
	testmem [eax.PSFlags],PS_F_LIM320
	jnz	short Copy320Cntxt2
	add	esi,SIZE EMM_PageStruc
	add	eax,SIZE EMM_PageStruc
	jmp	Find320ContxtStart2

Copy320Cntxt2:
	push	edi
	mov	edi,esi
	lea	esi,[edx.HandSavedContext]
	mov	ecx,EMM_320_CONTEXT_SIZE / 4
.errnz EMM_320_CONTEXT_SIZE AND 003h
	cld
	rep	movsd
	btr	[edx.HandFlgs],HF_HndCntxtBusyBit
	pop	edi
	mov	eax,esp
	xor	ecx,ecx 	; Just 3.20 context
	call	SetContext
	lahf
	add	esp,EMM_CONTEXT_SIZE
	sahf
	jc	EMMSoftErr
	jmp	GetStatus

EMMNoRest:
	btr	[edx.HandFlgs],HF_HndCntxtBusyBit
	mov	[ebp.Client_AH],NO_MAP_SAVED
	ret

EndProc RestorePageMap


;******************************************************************************
;
;   GetPageMappingRegisterIOArray
;
;   DESCRIPTION:
;	NOT SUPPORTED LIM 4.00
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 49h
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = INVALID_FUNCTION error
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetPageMappingRegisterIOArray, PUBLIC

;
; Note FALL THROUGH
;
IF2
	.errnz $-GetLogicalToPhysicalPageTrans
ENDIF
EndProc GetPageMappingRegisterIOArray

;******************************************************************************
;
;   GetLogicalToPhysicalPageTrans
;
;   DESCRIPTION:
;	NOT SUPPORTED LIM 4.00
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 4Ah
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = INVALID_FUNCTION error
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetLogicalToPhysicalPageTrans, PUBLIC

;
; Not supported for 4.0
;
	PUBLIC	EMMInvFuncErr
EMMInvFuncErr:
	mov	[ebp.Client_AH],INVALID_FUNCTION
	ret

EndProc GetLogicalToPhysicalPageTrans

;******************************************************************************
;
;   GetEMMHandleCount
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 4Bh
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	Client BX = Count of open EMM handles
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetEMMHandleCount, PUBLIC

IFDEF NOISY
	trace_out "EMM GetEMMHandleCount"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMSoftErr

	lea	esi,[edi.EMMHandleTable]
	xor	edx,edx
	mov	ecx,VM_HANDLE_CNT
CntHndLp:
	cld
	lodsd
	or	eax,eax
	jz	short NoHandHere
	inc	edx
NoHandHere:
	loop	CntHndLp
	mov	[ebp.Client_BX],dx
	jmp	GetStatus

EndProc GetEMMHandleCount

;******************************************************************************
;
;   GetEMMHandlePages
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 4Ch
;	[ebp.Client_DX] = EMM Handle
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	Client BX = Count of pages alloced to handle
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetEMMHandlePages, PUBLIC

IFDEF NOISY
	trace_out "EMM GetEMMHandlePages"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMInvHandle

	movzx	edx,[ebp.Client_DX]

	Validate_EMMHandle EMMInvHandle

	mov	eax,[edx.HandSize4k]
	testmem [edx.HandFlgs],HF_IsBaseHand
	jz	short NotSYSHnd1
	add	eax,[EMM_Global_Impt_Hand0Bias]
NotSYSHnd1:
	add	eax,3			; This deals with the case of handle
					;  0 not being a mult of 16k in size
	shr	eax,2
	mov	[ebp.Client_BX],ax
	jmp	GetStatus

EndProc GetEMMHandlePages

;******************************************************************************
;
;   GetAllEMMHandlePages
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 4Dh
;	[ebp.Client_ES:DI] -> Handle page array area
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	Client ES:DI filled in if AH == 0
;	Client BX = Count of open EMM handles
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetAllEMMHandlePages, PUBLIC

IFDEF NOISY
	trace_out "EMM GetAllEMMHandlePages"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMSoftErr

	lea	esi,[edi.EMMHandleTable]
	movzx	edi,[ebp.Client_ES]
	shl	edi,4
	movzx	ecx,[ebp.Client_DI]
	add	edi,ecx
	add	edi,[ebx.CB_High_Linear]
GAEHPPMEntry:
	xor	edx,edx
	mov	ecx,VM_HANDLE_CNT
GAHandLP:
	cld
	lodsd
	or	eax,eax
	jz	short NoHandHr
	push	ebx
	movzx	ebx,[eax.EMM_HandNum]
	mov	[edi.emm_handle],bx
	mov	ebx,[eax.HandSize4k]
	testmem [eax.HandFlgs],HF_IsBaseHand
	jz	short NotSYSHnd2
	add	ebx,[EMM_Global_Impt_Hand0Bias]
NotSYSHnd2:
	add	ebx,3			; This deals with the case of handle
	shr	ebx,2			;  0 not being a mult of 16k in size
	mov	[edi.pages_alloc_to_handle],bx
	add	edi,SIZE handle_page_struct
	inc	edx
	pop	ebx
NoHandHr:
	loop	GAHandLP
	mov	[ebp.Client_BX],dx
	jmp	GetStatus

EndProc GetAllEMMHandlePages

;******************************************************************************
;
;   GetSetPageMap
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 4Eh
;	[ebp.Client_AL] -- 00h -- Get Page Map
;	    [ebp.Client_ES:DI] -> Save Array
;	[ebp.Client_AL] -- 01h -- Set Page Map
;	    [ebp.Client_DS:SI] -> Array to restore
;	[ebp.Client_AL] -- 02h -- Get & Set Page Map
;	    [ebp.Client_ES:DI] -> Save Array
;	    [ebp.Client_DS:SI] -> Array to restore
;	[ebp.Client_AL] -- 03h -- Get Array Size
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	If subfunction is 3 -- Get Array Size
;		Client AL = Size in bytes of array
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetSetPageMap, PUBLIC

IFDEF NOISY
	trace_out "EMM GetSetPageMap"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMSoftErr

	call	SetAs400EMMUser
	jc	EMMSoftErr
    ;
    ; The "size" of the user save array has to fit in a byte......
    ;
	movzx	eax,[edx.EMMUserConTxtSz]
	testreg eax,0FFFFFF00h
	jnz	EMMSoftErr

	movzx	eax,[ebp.Client_AL]
	or	al,al
	jnz	short TestOther
SaveCurContxt:
	bts	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
IFDEF DEBUG
	jnc	short EMMD85
	debug_out "Cur context busy GetSetPageMap"
EMMD85:
ENDIF
	jc	EMMSoftErr
	lea	esi,[edi.CurContext]
	push	edi
	movzx	edi,[ebp.Client_ES]
	shl	edi,4
	movzx	ecx,[ebp.Client_DI]
	add	edi,ecx
	add	edi,[ebx.CB_High_Linear]
SaveCurContxtEnt:
	call	CopyOutUserContext
	pop	edi
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
	jmp	GetStatus

TestOther:
	cmp	al,1
	jnz	short TestOther2
RestoreCurContxt:
	movzx	esi,[ebp.Client_DS]
	shl	esi,4
	movzx	ecx,[ebp.Client_SI]
	add	esi,ecx
	add	esi,[ebx.CB_High_Linear]
RestoreCurContxtEnt:
	sub	esp,EMM_CONTEXT_SIZE
	mov	edx,esp
	call	CopyInUserContext
	jc	short EMMRestCntxtBadPC
	mov	eax,esp
	mov	ecx,1		; Whole context
	call	SetContext
	lahf
	add	esp,EMM_CONTEXT_SIZE
	sahf
	jc	EMMSoftErr
	jmp	GetStatus

TestOther2:
	cmp	al,2
	jnz	short TestOther3
SaveRestoreCurContxt:
	push	edi
	push	edx
	call	SaveCurContxt
	pop	edx
	pop	edi
	cmp	[ebp.client_AH],EMM_OK
	jz	RestoreCurContxt
	ret

TestOther3:
	cmp	al,3
	jnz	EMMInvSubFuncErr
GetCurContxtArraySize:
	mov	al,byte ptr [edx.EMMUserConTxtSz]
	mov	[ebp.Client_AL],al
	jmp	GetStatus

EMMRestCntxtBad:
	mov	[ebp.Client_AH],SOURCE_CORRUPTED
	ret

EMMRestCntxtBadP1:
	pop	eax
EMMRestCntxtBadPC:
	add	esp,EMM_CONTEXT_SIZE
	jmp	short EMMRestCntxtBad

EndProc GetSetPageMap

;******************************************************************************
;
;   GetSetPartial
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 4Fh
;	[ebp.Client_AL] -- 00h -- Get Partial Page Map
;	    [ebp.Client_DS:SI] -> partial page map structure
;	    [ebp.Client_ES:DI] -> save buffer
;	[ebp.Client_AL] -- 01h -- Set Partial Page Map
;	    [ebp.Client_DS:SI] -> Save array
;	[ebp.Client_AL] -- 02h -- Get Partial Size
;	    [ebp.Client_BX] = number or phys pages in partial map
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetSetPartial, PUBLIC

.erre EMMHandleMappedP	EQ EMMHandleMapped
.erre Handle4kMapCntP	EQ Handle4kMapCnt
.erre PSFlagsP		EQ PSFlags
.erre PartialIndxP	EQ PartialIndx
.erre HandMap4kOffsetP	EQ HandMap4kOffset

IFDEF NOISY
	trace_out "EMM GetSetPartial"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMSoftErr

	call	SetAs400EMMUser
	jc	EMMSoftErr

	movzx	eax,[ebp.Client_AL]
	cmp	al,2
	ja	EMMInvSubFuncErr
	je	GetPartSize
	or	al,al
	jnz	PartialSet
PartialGet:
	mov	edx,edi
	movzx	edi,[ebp.Client_ES]
	shl	edi,4
	movzx	ecx,[ebp.Client_DI]
	add	edi,ecx
	add	edi,[ebx.CB_High_Linear]
	movzx	esi,[ebp.Client_DS]
	shl	esi,4
	movzx	ecx,[ebp.Client_SI]
	add	esi,ecx
	add	esi,[ebx.CB_High_Linear]
	movzx	ecx,[esi.mappable_segment_count]
	lea	esi,[esi.mappable_segment]
	testreg ecx,0000FF00h
	jnz	short EMMRestCntxtBad
	cmp	[edx.EMMUserConTxtCnt],0
	je	short EMMRestCntxtBad
	cmp	cl,[edx.EMMUserConTxtCnt]
	ja	EMMRestCntxtBad
	bts	[edx.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
IFDEF DEBUG
	jnc	short EMMD100
	debug_out "Cur context busy GetSetPartial (get)"
EMMD100:
ENDIF
	jc	EMMSoftErr
	mov	eax,USERCONTEXTSIG
	cld
	stosd			; Signature
	mov	al,cl
	stosb			; Count byte
PGetLP:
	push	edx
	push	ecx
	cld
	lodsw
	push	esi
	movzx	eax,ax
	lea	ecx,[edx.CurContext]

	SegmentToPageSTPtr eax,ecx

	jc	EMMPhysRngErrP3
	testmem [eax.PSFlags],PS_F_NotEMM
	jnz	EMMPhysRngErrP3
	mov	edx,eax

	PageSTPtrToPageStIndx edx,ecx

	mov	[eax.PartialIndx],dl
	mov	esi,eax
	mov	ecx,SIZE EMM_PPageStruc
	cld
	rep	movsb
	pop	esi
	pop	ecx
	pop	edx
	loop	PGetLP
	btr	[edx.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
	jmp	GetStatus

PartialSet:
	sub	esp,EMM_CONTEXT_SIZE
	mov	edx,edi
	lea	esi,[edi.CurContext]
	mov	edi,esp
	mov	ecx,EMM_CONTEXT_SIZE / 4
.errnz EMM_CONTEXT_SIZE AND 003h
	cld
	rep	movsd
	movzx	esi,[ebp.Client_DS]
	shl	esi,4
	movzx	ecx,[ebp.Client_SI]
	add	esi,ecx
	add	esi,[ebx.CB_High_Linear]
	cld
	lodsd
	cmp	eax,USERCONTEXTSIG
	jne	EMMRestCntxtBadPC
	lodsb
	movzx	ecx,al
	cmp	[edx.EMMUserConTxtCnt],0
	je	EMMRestCntxtBadPC
	cmp	cl,[edx.EMMUserConTxtCnt]
	ja	EMMRestCntxtBadPC
	mov	eax,esp
PsetLP:
	push	ecx
	movzx	ecx,[esi.PartialIndxP]
	cmp	cl,NUM_PAGE_CONTEXTS
	jae	EMMRestCntxtBadP1
	mov	edi,ecx

	PageSTIndxToPageStPtr edi,eax

	testmem [edi.PSFlags],PS_F_NotEMM
	jnz	EMMRestCntxtBadP1
	mov	ecx,SIZE EMM_PPageStruc
	cld
	rep	movsb		; Also advances ESI to next structure
.erre (SIZE EMM_PPageStruc) EQ (SIZE EMM_PageStruc - 2)
	pop	ecx
	loop	PsetLP
	mov	edi,edx
	mov	eax,esp
	mov	ecx,1		; Whole context
	call	SetContext
	lahf
	add	esp,EMM_CONTEXT_SIZE
	sahf
	jc	EMMSoftErr
	jmp	GetStatus

GetPartSize:
	movzx	eax,[ebp.Client_BX]
	testreg eax,0000FF00h
	jnz	short EMMPhysRngErr
	cmp	[edi.EMMUserConTxtCnt],0
	je	short EMMPhysRngErr
	cmp	al,[edi.EMMUserConTxtCnt]
	ja	short EMMPhysRngErr
	mov	cl,SIZE EMM_PPageStruc
	mul	cl
	movzx	eax,ax
;;;;	    inc     eax 	    ; Count byte
;;;;	    add     eax,4	    ; signature bytes
;;;; Combine above
	add	eax,5
	cmp	eax,000000FFh
	ja	EMMSoftErr
	mov	[ebp.Client_AL],al
	jmp	GetStatus

EMMPhysRngErrP3:
	pop	esi
	pop	ecx
	pop	edx
	btr	[edx.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
EMMPhysRngErr:
	mov	[ebp.Client_AH], PHYS_PAGE_RANGE
	ret

EndProc GetSetPartial

;******************************************************************************
;
;   MapHandleArray
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 50h
;	[ebp.Client_DX] = EMM Handle to map
;	[ebp.Client_CX] = Number of entries in structure
;	[ebp.Client_AL] -- 00h
;	    [ebp.Client_DS:SI] -> log_to_phys_map_struct array
;	[ebp.Client_AL] -- 01h
;	    [ebp.Client_DS:SI] -> log_to_seg_map_struct array
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc MapHandleArray, PUBLIC

IFDEF NOISY
	trace_out "EMM MapHandleArray"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMInvHandle

	call	SetAs400EMMUser
	jc	EMMSoftErr

	cmp	[ebp.Client_AL],01
	ja	EMMInvSubFuncErr
	movzx	edx,[ebp.Client_DX]

	Validate_EMMHandle EMMInvHandle

	movzx	esi,[ebp.Client_DS]
	shl	esi,4
	movzx	ecx,[ebp.Client_SI]
	add	esi,ecx
	add	esi,[ebx.CB_High_Linear]
	movzx	ecx,[ebp.Client_CX]
	movzx	eax,[ebp.Client_AL]
	call	AlterMapFromUserStruc
	jc	SetAHEMMErr
	jmp	GetStatus

EndProc MapHandleArray

;******************************************************************************
;
;   ReallocatePages
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 51h
;	[ebp.Client_DX] = EMM handle
;	[ebp.Client_BX] = reallocation count
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	Client BX = number of pages now allocated to handle
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc ReallocatePages, PUBLIC

IFDEF NOISY
	trace_out "EMM ReallocatePages"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMInvHandle
	movzx	edx,[ebp.Client_DX]

	Validate_EMMHandle EMMInvHandle

	testmem [edx.HandFlgs],HF_IsGlobal
IFDEF DEBUG
	jz	short RPD20
	debug_out "Handle is GLOBAL EMM ReallocatePages"
RPD20:
ENDIF
	jnz	EMMInvHandle		; Can't reallocate global handles
	testmem [edx.HandFlgs],HF_IsNullHand
	jnz	EMMInvHandle		; NUL handle cannot be realloced
	cmp	[EMM_MaxSize4k],0	; Are we doing anything (GLOBAL)
	je	EMMInsuffMemExt 	; No
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_NoEMS  ; LOCAL
	jnz	EMMInsuffMemExt 	; No
	movzx	ecx,[ebp.Client_BX]
	shl	ecx,2			; Size in 16k pages to size in 4k pages
	testmem [edx.HandFlgs],HF_IsBaseHand
	jz	short RANtBsHnd1
	sub	ecx,[EMM_Global_Impt_Hand0Bias]
RANtBsHnd1:
	cmp	ecx,MAX_HANDLE_SIZE_4kPGS
	ja	ReAllocInsuffMemExt
	cmp	ecx,[edx.HandSize4k]	; What type of Change?
	jz	GetStatus		; No change, done Client BX set correctly
	jb	Realloc_Handle_Shrink
Realloc_Handle_Grow:
	testmem [edx.HandFlgs],HF_IsZeroLength
	jnz	Alloc_Handle
	testmem [edx.HandFlgs],HF_IsBaseHand
	jz	short NotBaseHand1
    ;
    ; Have to deal with the special rounding case on the base handle
    ;  where there is an odd tail on the base handle that didn't get fixed at
    ;  BadTailPage:
    ;
	mov	eax,[edx.HandSize4k]
	and	eax,00000000000000000000000000000011b
	jz	short NotBaseHand1
	sub	eax,4
	neg	eax
	add	ecx,eax
NotBaseHand1:
    ;
    ; ecx is new size in 4k pages for handle
    ;
	push	ecx
	push	edx
	call	InternalGetUnallPgCnt
	mov	eax,ecx
	shl	eax,2
	pop	edx
	pop	ecx
	cmp	ecx,eax
	ja	ReallocInsuffMemExt
	mov	eax,ecx
	sub	eax,[edx.HandSize4k]	; Delta to size
	push	ecx
	push	eax
	add	eax,[EMM_4kTotal]
    ;
    ; Adjust this size down by the size of handle 0. The 4kTotals
    ;	include the size of handle 0, but the LIMIT values we want to
    ;	not include the size of handle 0.
    ;
	mov	ecx,[edi.EMMHandleTable][0]	; Handle 0 handle
	jecxz	NoH0Adj2		; No handle 0, very odd and strange,
					;    ECX == 0
	mov	ecx,[ecx.HandSize4k]	; ECX = Size of handle 0
NoH0Adj2:
	sub	eax,ecx
	jnc	short AdjOK3
	xor	eax,eax
AdjOK3:
	cmp	eax,[EMM_MaxSize4k]
	ja	ReallocInsuffMemFreP2
	pop	eax
	push	eax
	add	eax,[edi.EMMTotal4kPgs]
	sub	eax,ecx
	jnc	short AdjOK4
	xor	eax,eax
AdjOK4:
	cmp	eax,[ebx.esi.V86_CB_MaxEMSPages]
	ja	ReallocInsuffMemFreP2
	mov	ecx,dword ptr [esp+4]
	push	edx
	xor	eax,eax
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	short EMSUnlock3
	or	eax,PageLocked
EMSUnlock3:

	VMMCall _PageReAllocate,<[edx.W386MemHand],ecx,eax>

	mov	esi,edx
	pop	edx
	or	eax,eax
	jz	ReallocInsuffTryMinPool
	mov	[edx.W386MemHand],eax
	mov	[edx.W386MemHandLaddr],esi
	clrflag [edx.HandFlgs],HF_IsZeroLength
	pop	ecx			; Size delta in ECX
	pop	eax			; New size of handle
	mov	[edx.HandSize4k],eax
    ;
    ; Adjust Min pool if there is one
    ;
	push	edx
	push	ecx
	mov	edx,[V86_CB_Offset]
	mov	eax,[ebx.edx.V86_CB_MinEMSPoolCrSz4k]
	or	eax,eax
	jz	short EMSRASetRetsJP
	sub	eax,ecx
	jbe	short FreeMinPool2
	mov	[ebx.edx.V86_CB_MinEMSPoolCrSz4k],eax
	push	edx

	VMMCall _PageReAllocate,<[ebx.edx.V86_CB_MinEMSPoolHand],eax,0>

	pop	edx
IFDEF DEBUG
	or	eax,eax
	jnz	short EMSD40
	debug_out "_PageReAllocate shrink of min pool failed 1 ReallocatePages"
EMSD40:
ENDIF
	mov	[ebx.edx.V86_CB_MinEMSPoolHand],eax
	jmp	short EMSRASetRetsJP

FreeMinPool2:
	xor	eax,eax
	mov	[ebx.edx.V86_CB_MinEMSPoolCrSz4k],eax
	xchg	eax,[ebx.edx.V86_CB_MinEMSPoolHand]

	VMMCall _PageFree,<eax,0>

EMSRASetRetsJP:
	pop	ecx
	pop	edx
EMSRACleanUp:
	call	CleanUpCurContext
	jc	EMMSoftErr
	add	[edi.EMMTotal4kPgs],ecx
	add	[EMM_4kTotal],ecx
	jmp	GetStatus		; Done, Client BX set correctly

Alloc_Handle:
	push	ecx
	push	edx
	call	InternalGetUnallPgCnt
	mov	eax,ecx
	shl	eax,2
	pop	edx
	pop	ecx
	cmp	ecx,eax
	ja	ReAllocInsuffMemExt
	mov	eax,ecx
	push	ecx
	add	eax,[EMM_4kTotal]
    ;
    ; Adjust this size down by the size of handle 0. The 4kTotals
    ;	include the size of handle 0, but the LIMIT values we want to
    ;	not include the size of handle 0.
    ;
	mov	ecx,[edi.EMMHandleTable][0]	; Handle 0 handle
	jecxz	NoH0Adj3		; No handle 0, very odd and strange,
					;    ECX == 0
	mov	ecx,[ecx.HandSize4k]	; ECX = Size of handle 0
NoH0Adj3:
	sub	eax,ecx
	jnc	short AdjOK5
	xor	eax,eax
AdjOK5:
	pop	ecx
	cmp	eax,[EMM_MaxSize4k]
	ja	ReAllocInsuffMemFre
	mov	eax,ecx
	push	ecx
	add	eax,[edi.EMMTotal4kPgs]
	mov	ecx,[edi.EMMHandleTable][0]	; Handle 0 handle
	jecxz	NoH0Adj4		; No handle 0, very odd and strange,
					;    ECX == 0
	mov	ecx,[ecx.HandSize4k]	; ECX = Size of handle 0
NoH0Adj4:
	sub	eax,ecx
	jnc	short AdjOK6
	xor	eax,eax
AdjOK6:
	pop	ecx
	cmp	eax,[ebx.esi.V86_CB_MaxEMSPages]
	ja	ReAllocInsuffMemFre
	push	ecx
	push	edx
	xor	eax,eax
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	short EMSUnlock2
	or	eax,PageLocked
EMSUnlock2:

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,eax>

	mov	esi,edx
	pop	edx
	pop	ecx
	or	eax,eax
	jz	short ReAllocFrmZTryMinP
	mov	[edx.W386MemHand],eax
	mov	[edx.W386MemHandLaddr],esi
	clrflag [edx.HandFlgs],HF_IsZeroLength
	mov	[edx.HandSize4k],ecx
	add	[edi.EMMTotal4kPgs],ecx
	add	[EMM_4kTotal],ecx
	jmp	EMSAdjustMinPool

ReAllocFrmZTryMinP:
    ;
    ; suck from Min pool if there is one
    ;
	mov	esi,[V86_CB_Offset]
	mov	eax,[ebx.esi.V86_CB_MinEMSPoolCrSz4k]
	or	eax,eax
	jz	ReAllocInsuffMemFre
	sub	eax,ecx
	jb	ReAllocInsuffMemFre
	push	edx
	push	ecx
	je	short TakeWholePool3
	mov	[ebx.esi.V86_CB_MinEMSPoolCrSz4k],eax

	VMMCall _PageReAllocate,<[ebx.esi.V86_CB_MinEMSPoolHand],eax,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short EMSD60
	debug_out "_PageReAllocate shrink of min pool failed 3 ReAllocatePages"
EMSD60:
ENDIF
	mov	[ebx.esi.V86_CB_MinEMSPoolHand],eax
	jmp	short TryHandAgain3

TakeWholePool3:
	mov	[ebx.esi.V86_CB_MinEMSPoolCrSz4k],eax
	xchg	eax,[ebx.esi.V86_CB_MinEMSPoolHand]

	VMMCall _PageFree,<eax,0>

TryHandAgain3:
	pop	ecx
	push	ecx
	xor	eax,eax
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	short EMSUnlock6
	or	eax,PageLocked
EMSUnlock6:

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,eax>

	mov	esi,edx
	pop	ecx
	pop	edx
	or	eax,eax
	jz	ReAllocInsuffMemFre
	mov	[edx.W386MemHand],eax
	mov	[edx.W386MemHandLaddr],esi
	clrflag [edx.HandFlgs],HF_IsZeroLength
	mov	[edx.HandSize4k],ecx
	add	[edi.EMMTotal4kPgs],ecx
	add	[EMM_4kTotal],ecx
	jmp	GetStatus

Realloc_Handle_Shrink:
	jecxz	ShrinkToNothing
	mov	eax,[edx.HandSize4k]
	sub	eax,ecx 		; Size Delta in eax
	push	eax
	push	ecx
	push	edx

	VMMCall _PageReAllocate,<[edx.W386MemHand],ecx,0>

	mov	esi,edx
	pop	edx
	or	eax,eax
IFDEF DEBUG
	jnz	short RAPD50
	debug_out "_PageReAllocate shrink failed ReallocatePages"
RAPD50:
ENDIF
	jz	ReallocInsuffMemExtP2
	mov	[edx.W386MemHand],eax
	mov	[edx.W386MemHandLaddr],esi
	pop	eax			; New size of handle
	pop	ecx			; Size delta in ECX
	mov	[edx.HandSize4k],eax
	jmp	short ResetSizesShrink

ShrinkToNothing:
	push	edx

	VMMCall _PageFree,<[edx.W386MemHand],0>

	pop	edx
IFDEF DEBUG
	or	eax,eax
	jnz	short RELD10
	debug_out "PageFree failed ReallocatePages"
RELD10:
ENDIF
	xor	ecx,ecx
	xchg	ecx,[edx.HandSize4k]
	setflag [edx.HandFlgs],HF_IsZeroLength
ResetSizesShrink:
	sub	[edi.EMMTotal4kPgs],ecx
IFDEF DEBUG
	jnc	short RAPD20
	debug_out "EMMTotal4kPgs underflow ReallocatePages"
RAPD20:
ENDIF
	sub	[EMM_4kTotal],ecx
IFDEF DEBUG
	jnc	short RAPD30
	debug_out "EMM_4kTotal underflow ReallocatePages"
RAPD30:
ENDIF
    ;
    ; Check if this mem is supposed to go back into the MIN pool
    ;
	push	edx
	mov	edx,[V86_CB_Offset]
	mov	eax,[ebx.edx.V86_CB_MinEMSPoolOrSz4k]
	sub	eax,[ebx.edx.V86_CB_MinEMSPoolCrSz4k]
	jbe	short SkipPFree2
	cmp	eax,ecx
	jae	short PutBackSet2
	mov	ecx,eax
PutBackSet2:			; Put ECX pages back into MIN pool
	mov	eax,[ebx.edx.V86_CB_MinEMSPoolHand]
	add	ecx,[ebx.edx.V86_CB_MinEMSPoolCrSz4k] ; Size delta to new size
	push	ecx
	testmem [ebx.edx.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	short EMSIsntLock2
	mov	edx,PageLocked
	jmp	short EMSFlgsSet2

EMSIsntLock2:
	xor	edx,edx
EMSFlgsSet2:
	or	eax,eax
	jz	short CrtMinPl2

	VMMCall _PageReallocate,<eax,ecx,edx>

	jmp	short ChkRet2

CrtMinPl2:

	VMMCall _PageAllocate,<ecx,PG_VM,ebx,0,0,0,0,edx>

ChkRet2:
	pop	ecx		; New size of min pool
	or	eax,eax
	jz	short SkipPFree2
	mov	edx,[V86_CB_Offset]
	mov	[ebx.edx.V86_CB_MinEMSPoolHand],eax
	mov	[ebx.edx.V86_CB_MinEMSPoolCrSz4k],ecx
SkipPFree2:
	pop	edx
	call	CleanUpCurContext
	jc	EMMSoftErr
	jmp	GetStatus		; Done, Client BX set correctly

ReallocInsuffMemExtP2:
	add	esp,2*4
ReAllocInsuffMemExt:
	mov	eax,[edx.HandSize4k]
	testmem [edx.HandFlgs],HF_IsBaseHand
	jz	short RANotSYSHnd1
	add	eax,[EMM_Global_Impt_Hand0Bias]
RANotSYSHnd1:
	add	eax,3			; This deals with the case of handle
	shr	eax,2			;  0 not being a mult of 16k in size
	mov	[ebp.Client_BX],ax
	jmp	EMMInsuffMemExt

ReallocInsuffTryMinPool:
    ;
    ; suck from Min pool if there is one
    ;
	pop	eax			; Size delta
	pop	ecx			; New size of handle
	push	edx			; Handle structure
	push	ecx			; New size of handle
	push	eax			; Size delta
	mov	esi,[V86_CB_Offset]
	mov	ecx,[ebx.esi.V86_CB_MinEMSPoolCrSz4k]
	or	ecx,ecx
	jz	DEBFAR ReallocInsuffMemFreP3
	sub	ecx,eax
	jb	DEBFAR ReallocInsuffMemFreP3
	je	short TakeWholePool2
	mov	[ebx.esi.V86_CB_MinEMSPoolCrSz4k],ecx

	VMMCall _PageReAllocate,<[ebx.esi.V86_CB_MinEMSPoolHand],ecx,0>

IFDEF DEBUG
	or	eax,eax
	jnz	short EMSD50
	debug_out "_PageReAllocate shrink of min pool failed 2 ReallocatePages"
EMSD50:
ENDIF
	mov	[ebx.esi.V86_CB_MinEMSPoolHand],eax
	jmp	short TryHandAgain2

TakeWholePool2:
	mov	[ebx.esi.V86_CB_MinEMSPoolCrSz4k],ecx
	xchg	ecx,[ebx.esi.V86_CB_MinEMSPoolHand]

	VMMCall _PageFree,<ecx,0>

TryHandAgain2:
	pop	eax			; Size delta
	pop	ecx			; New size of handle
	pop	edx			; Handle structure
	push	ecx
	push	eax
	push	edx
	xor	eax,eax
	testmem [ebx.esi.V86_CB_XMSEMSFlags],V86_CB_F_EMSLocked
	jz	short EMSUnlock5
	or	eax,PageLocked
EMSUnlock5:

	VMMCall _PageReAllocate,<[edx.W386MemHand],ecx,eax>

	or	eax,eax
	jz	short ReallocInsuffMemFreP3
	mov	esi,edx
	pop	edx
	mov	[edx.W386MemHand],eax
	mov	[edx.W386MemHandLaddr],esi
	clrflag [edx.HandFlgs],HF_IsZeroLength
	pop	ecx			; Size delta in ECX
	pop	eax			; New size of handle
	mov	[edx.HandSize4k],eax
	jmp	EMSRACleanUp

ReallocInsuffMemFreP3:
	add	esp,1*4
ReallocInsuffMemFreP2:
	add	esp,2*4
ReallocInsuffMemFre:
	mov	eax,[edx.HandSize4k]
	testmem [edx.HandFlgs],HF_IsBaseHand
	jz	short RANotSYSHnd2
	add	eax,[EMM_Global_Impt_Hand0Bias]
RANotSYSHnd2:
	add	eax,3			; This deals with the case of handle
	shr	eax,2			;  0 not being a mult of 16k in size
	mov	[ebp.Client_BX],ax
	jmp	EMMInsuffMemFre

EndProc ReallocatePages

;******************************************************************************
;
;   GetSetHandleAttribute
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 52h
;	[ebp.Client_DX] = EMM Handle
;	[ebp.Client_AL] -- 00h -- Get handle attribute
;	[ebp.Client_AL] -- 01h -- Set handle attribute
;	    [ebp.Client_BL] = new attribute
;	[ebp.Client_AL] -- 02h -- Get Attribute capability
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	Function 0 and 1
;	    Client AH = FEATURE_NOT_SUPPORTED
;	Function 2
;	    Client AL = 0, all handle volatile
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetSetHandleAttribute, PUBLIC

IFDEF NOISY
	trace_out "EMM GetSetHandleAttribute"
ENDIF
	movzx	eax,[ebp.Client_AL]
	cmp	al,1
	jbe	short EMMFeatNotSupErr
	cmp	al,2
	jne	EMMInvSubFuncErr
	mov	[ebp.Client_AL],0	; Capability 0
	jmp	GetStatus

EMMFeatNotSupErr:
	mov	[ebp.Client_AH], FEATURE_NOT_SUPPORTED
	ret

EndProc GetSetHandleAttribute

;******************************************************************************
;
;   GetSetHandleName
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 53h
;	[ebp.Client_DX] = EMM Handle
;	[ebp.Client_AL] -- 00h -- Get Handle Name
;	    [ebp.Client_ES:DI] -> Name Buffer
;	[ebp.Client_AL] -- 01h -- Set Handle Name
;	    [ebp.Client_DS:SI] -> Name Buffer
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetSetHandleName, PUBLIC

IFDEF NOISY
	trace_out "EMM GetSetHandleName"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMInvHandle

	movzx	edx,[ebp.Client_DX]

	Validate_EMMHandle EMMInvHandle

	movzx	eax,[ebp.Client_AL]
	cmp	al,1
	ja	EMMInvSubFuncErr
	or	al,al
	jnz	short SetHandName
	lea	esi,[edx.HandName]
	movzx	edi,[ebp.Client_ES]
	shl	edi,4
	movzx	ecx,[ebp.Client_DI]
	add	edi,ecx
	add	edi,[ebx.CB_High_Linear]
	mov	ecx,8
	cld
	rep	movsb
	jmp	GetStatus

SetHandName:
	testmem [edx.HandFlgs],HF_IsGlobal
IFDEF DEBUG
	jz	short SHND20
	debug_out "Handle is GLOBAL EMM SetHandleName"
SHND20:
ENDIF
	jnz	EMMInvHandle		; Can't change names on global handles
	movzx	esi,[ebp.Client_DS]
	shl	esi,4
	movzx	ecx,[ebp.Client_SI]
	add	esi,ecx
	add	esi,[ebx.CB_High_Linear]
	mov	ecx,8
	push	edi
	mov	edi,esi
	xor	al,al
	cld
	repe	scasb
	pop	edi
	jne	short SetName
	clrflag [edx.HandFlgs],HF_HasName
	jmp	short NulName

SetName:
	mov	ecx,VM_HANDLE_CNT
	xor	eax,eax
CheckDupLp:
	push	eax
	mov	eax,[edi.EMMHandleTable][eax*4]
	or	eax,eax
	jz	short SkipChk
	testmem [eax.HandFlgs],HF_HasName
	jz	short SkipChk
	cmp	eax,edx 		; Don't check handle being re-named
	jz	short SkipChk
	push	esi
	push	edi
	push	ecx
	lea	edi,[eax.HandName]
	mov	ecx,8
	cld
	repe	cmpsb
	pop	ecx
	pop	edi
	pop	esi
	je	short EMMDupNameErrP
SkipChk:
	pop	eax
	inc	eax
	loop	CheckDupLp
	setflag [edx.HandFlgs],HF_HasName
NulName:
	lea	edi,[edx.HandName]
	mov	ecx,8
	cld
	rep	movsb
	jmp	GetStatus

EMMDupNameErrP:
	pop	eax
EMMDupNameErr:
	mov	[ebp.Client_AH], DUPLICATE_HANDLE_NAME
	ret

EndProc GetSetHandleName

;******************************************************************************
;
;   GetHandleDirectory
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 54h
;	[ebp.Client_AL] -- 00h -- Get Handle Dir
;	    [ebp.Client_ES:DI] -> Handle Dir
;	[ebp.Client_AL] -- 01h -- Search for handle
;	    [ebp.Client_DS:SI] -> Handle name to search for
;	[ebp.Client_AL] -- 02h -- Get Total Handles
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetHandleDirectory, PUBLIC

IFDEF NOISY
	trace_out "EMM GetHandleDirectory"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMSoftErr

	movzx	eax,[ebp.Client_AL]
	cmp	al,2
	ja	EMMInvSubFuncErr
	je	GetTotalHandleCount
	or	al,al
	jz	short GetHandleDir
SearchHandle:
	lea	esi,[edi.EMMHandleTable]
	movzx	edi,[ebp.Client_DS]
	shl	edi,4
	movzx	ecx,[ebp.Client_SI]
	add	edi,ecx
	add	edi,[ebx.CB_High_Linear]
	mov	ecx,VM_HANDLE_CNT
SrchHandleLp:
	cld
	lodsd
	or	eax,eax
	jz	short NoHndSrch
	push	esi
	push	edi
	push	ecx
	lea	esi,[eax.HandName]
	mov	ecx,8
	cld
	repe	cmpsb
	jne	short NoHndSrchP
FoundIt:
	movzx	edx,[eax.EMM_HandNum]
	mov	[ebp.Client_DX],dx
	add	esp,3*4
	jmp	GetStatus

NoHndSrchP:
	pop	ecx
	pop	edi
	pop	esi
NoHndSrch:
	loop	SrchHandleLp
EMMHandNotFndErr:
	mov	[ebp.Client_AH], HANDLE_NAME_NOT_FOUND
	ret

GetHandleDir:
	mov	edx,edi
	movzx	edi,[ebp.Client_ES]
	shl	edi,4
	movzx	ecx,[ebp.Client_DI]
	add	edi,ecx
	add	edi,[ebx.CB_High_Linear]
	lea	esi,[edx.EMMHandleTable]
	xor	edx,edx
	mov	ecx,VM_HANDLE_CNT
GetHandleDirLp:
	cld
	lodsd
	or	eax,eax
	jz	short NoHnd
	push	esi
	push	edi
	push	ecx
	movzx	ecx,[eax.EMM_HandNum]
	mov	[edi.handle_value],cx
	lea	esi,[eax.HandName]
	lea	edi,[edi.handle_name]
	mov	ecx,8
	cld
	rep	movsb
	pop	ecx
	pop	edi
	pop	esi
	add	edi,SIZE handle_dir_struct
	inc	edx
NoHnd:
	loop	GetHandleDirLp
	mov	[ebp.Client_AL],dl
	jmp	GetStatus

GetTotalHandleCount:
	mov	[ebp.Client_BX],VM_HANDLE_CNT
	jmp	GetStatus

EndProc GetHandleDirectory

;******************************************************************************
;
;   AlterMapAndJump
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 55h
;	[ebp.Client_AL] = Operation code
;			  0 - Physical page addresses
;			  1 - Segment page addresses
;	[ebp.Client_DX] = EMM handle
;	[ebp.Client_DS:SI] -> Map and Jump structure
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc AlterMapAndJump, PUBLIC

IFDEF NOISY
	trace_out "EMM AlterMapAndJump"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMInvHandle

	call	SetAs400EMMUser
	jc	EMMSoftErr

	cmp	[ebp.Client_AL],1
	ja	EMMInvSubFuncErr
	movzx	edx,[ebp.Client_DX]

	Validate_EMMHandle EMMInvHandle

	movzx	esi,[ebp.Client_DS]
	shl	esi,4
	movzx	ecx,[ebp.Client_SI]
	add	esi,ecx
	add	esi,[ebx.CB_High_Linear]
	push	esi			    ; Save pointer to base structure
	movzx	eax,word ptr [esi.log_phys_map_ptr+2]
	shl	eax,4
	movzx	ecx,word ptr [esi.log_phys_map_ptr]
	add	eax,ecx
	movzx	ecx,[esi.log_phys_map_len]  ; Length of map
	mov	esi,eax 		    ; Point to map structures
	movzx	eax,[ebp.Client_AL]	    ; Phys or seg argument
	call	AlterMapFromUserStruc
	pop	esi			    ; Restore base structure pointer
	jc	SetAHEMMErr
	mov	ecx, [esi.target_address0]
	movzx	edx, cx 		    ; EDX = Offset to jump to
	shr	ecx, 10h		    ; CX = Segment to jump to

	VMMCall Simulate_Far_Jmp

	jmp	GetStatus

EndProc AlterMapAndJump

;******************************************************************************
;
;   AlterMapAndCall
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 56h
;	[ebp.Client_AL] = Operation code
;			  0 - Physical page addresses
;			  1 - Segment page addresses
;			  2 - Get Stack Space sub function
;	[ebp.Client_DX] = EMM handle
;	[ebp.Client_DS:SI] -> Map and Call structure
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	If Entry AL == 2
;	    Client BX = Stack Space required
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc AlterMapAndCall, PUBLIC

IFDEF NOISY
	trace_out "EMM AlterMapAndCall"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMInvHandle

	call	SetAs400EMMUser
	jc	EMMSoftErr

	cmp	[ebp.Client_AL],2
	ja	EMMInvSubFuncErr
	je	AMACGetStckSz
	movzx	edx,[ebp.Client_DX]

	Validate_EMMHandle EMMInvHandle

	movzx	esi,[ebp.Client_DS]
	shl	esi,4
	movzx	ecx,[ebp.Client_SI]
	add	esi,ecx
	add	esi,[ebx.CB_High_Linear]
	push	esi			    ; Save pointer to base structure
	movzx	eax,word ptr [esi.new_page_map_ptr+2]
	shl	eax,4
	movzx	ecx,word ptr [esi.new_page_map_ptr]
	add	eax,ecx
	add	eax,[ebx.CB_High_Linear]
	movzx	ecx,[esi.new_page_map_len]  ; Length of map
	mov	esi,eax 		    ; Point to map structures
	movzx	eax,[ebp.Client_AL]	    ; Phys or seg argument
	call	AlterMapFromUserStruc
	pop	esi			    ; Restore base structure pointer
	jc	SetAHEMMErr
    ;
    ; Set stack frame for call by saving Map and call struc pointer
    ;	on stack and shoving in ret address to our V86 break point
    ;

.erre MAP_CALL_STACK_FRAME_SIZE GE 12

	mov	eax,esi

     ; First save RET addr on stack and set Client CS:IP to the addr of
     ;	the map and call structure

	call	V86MMGR_Sim_V86_Far_Call

	mov	eax,[AMACRetCSIP]

     ; Now PUSH addr of map and call onto stack and set CS:IP to address of our
     ;	Return handler

	call	V86MMGR_Sim_V86_Far_Call

	mov	eax, [esi.target_address]

     ; Now PUSH our ret addr onto stack and set CS:IP to call target address

	call	V86MMGR_Sim_V86_Far_Call

     ; Client Stack now looks like this:
     ;
     ;	      DWORD RET addr from Map and Call (entry Client CS:IP)
     ;	      DWORD Address of Map and Call Structure
     ;	SP -> DWORD Address of our return func, RET from CALL

    ;
    ; Save other important things into reserved area of map and call
    ;	structure
    ;
	mov	al,[ebp.Client_AL]
	mov	[esi.res_subfunc], al	    ; Save subfunction
	movzx	eax,[ebp.Client_DX]	    ; and the handle
	mov	[esi.res_handle], dx
	jmp	GetStatus

AMACGetStckSz:
	mov	[ebp.Client_BX], MAP_CALL_STACK_FRAME_SIZE
	jmp	GetStatus

EndProc AlterMapAndCall

;
; When we Hit the map and call V86 break point we come here.....
;
; Client Stack now looks like this:
;
;	 DWORD RET addr from Map and Call (MapAndCall entry CS:IP)
;  SP -> DWORD Address of Map and Call Structure
;
BeginProc AlterMapAndCallCallRet, PUBLIC
    ;
    ; "pop" the structure pointer off the users stack
    ;
IFDEF NOISY
	trace_out "EMM AlterMapAndCallRet"
ENDIF

	Assert_Cur_VM_Handle ebx

	mov	ecx, (Block_Svc_Ints OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

	mov	ecx,[V86_CB_Offset]
	inc	[EMM_Reenter_Count]
	inc	[ebx.ecx.EMSRentCnt]

	VMMCall Simulate_Pop

	mov	edx,eax 		    ; Low 16 bits of address

	VMMCall Simulate_Pop

	shl	eax,16			    ; High 16 bits to correct spot
	mov	ax,dx
	mov	esi,eax

	VMMCall Simulate_Far_Ret

	mov	ecx,[V86_CB_Offset]
	mov	edi,[ebx.ecx.V86_CB_EMSBaseStrucHnd]
	or	edi,edi
	jz	EMMSoftErr
	movzx	edx,[esi.res_handle]	    ; DX = Handle

	Validate_EMMHandle EMMInvHandle

	cmp	[esi.res_subfunc],1
	ja	EMMInvSubFuncErr
	movzx	eax,word ptr [esi.old_page_map_ptr+2]
	shl	eax,4
	movzx	ecx,word ptr [esi.old_page_map_ptr]
	add	eax,ecx
	add	eax,[ebx.CB_High_Linear]
	push	eax
	movzx	ecx,[esi.old_page_map_len]  ; Length of map
	movzx	eax,[esi.res_subfunc]
	pop	esi
	call	AlterMapFromUserStruc
	pushfd

	Assert_Cur_VM_Handle ebx

	mov	ecx,[V86_CB_Offset]
	cmp	[ebx.ecx.EMSRentCnt],0
IFDEF DEBUG
	jne	short EMSRD10
	debug_out "DEC local EMS re-enter count through 0 AlterMapAndCallCallRet"
EMSRD10:
ENDIF
	je	short SkipLocCnt
	dec	[ebx.ecx.EMSRentCnt]
SkipLocCnt:
	cmp	[EMM_Reenter_Count],0
IFDEF DEBUG
	jne	short EMSRD20
	debug_out "DEC global EMS re-enter count through 0 AlterMapAndCallCallRet"
EMSRD20:
ENDIF
	je	short SkipGlbCnt
	dec	[EMM_Reenter_Count]
SkipGlbCnt:

	VMMCall End_Critical_Section

	popfd
	jc	SetAHEMMErr
	jmp	GetStatus

EndProc AlterMapAndCallCallRet

;******************************************************************************
;
;   MoveExchangeMemory
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 57h
;	[ebp.Client_DS:SI] -> Move Exchange structure
;	[ebp.Client_AL] = 00h -- Move memory region
;	[ebp.Client_AL] = 01h -- Xchange memory region
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc MoveExchangeMemory, PUBLIC

IFDEF NOISY
	trace_out "EMM MoveExchangeMemory"
ENDIF
	cmp	[ebp.Client_AL],1
	ja	EMMInvSubFuncErr
	movzx	edx,[ebp.Client_DS]
	shl	edx,4
	movzx	ecx,[ebp.Client_SI]
	add	edx,ecx
	add	edx,[ebx.CB_High_Linear]
	mov	ecx, [edx.region_length]	; ECX = Length of memory region
	or	ecx, ecx			; Q: Move 0 bytes?
	jz	GetStatus			;    Y: Silly! -- Just return
	cmp	ecx, 0100000h			; Q: Move greater than 1 Meg?
	ja	mem_inv_region_len		;    Y: Error
	xor	ecx,ecx 			; Init flags for Mov Xchg to NONE
	cmp	[edx.source_memory_type],1	; Q: Source type in range?
	ja	mem_bad_memory_types		;    N: Error
	jne	short NoHandCheck1
	or	cl,Source_Is_EMM_Flag
	push	ecx
	push	edx
	call	EMMGetBaseStruc
	pop	edx
	pop	ecx
	jc	EMMInvHandle
	push	edx
	movzx	edx,[edx.source_handle]
	or	edx,edx
	jz	short MXBadHand1

	Validate_EMMHandle <short MXBadHand1>

	bt	[edx.HandFlgs],HF_IsGlobalBit	; Carry set if global, else clear
IFDEF DEBUG
	jnc	short MXD10
	debug_out "Source handle is GLOBAL EMM MoveExchangeMemory"
MXD10:
ENDIF
	jmp	short MXOKHand1

MXBadHand1:
	stc
MXOKHand1:
	pop	edx
	jc	EMMInvHandle
NoHandCheck1:
	cmp	[edx.dest_memory_type],1	; Q: Dest type in range?
	ja	mem_bad_memory_types		;    Y: Error
	jne	short NoHandCheck2
	or	cl,Dest_Is_EMM_Flag
	push	edx
	push	ecx
	call	EMMGetBaseStruc
	pop	ecx
	pop	edx
	jc	EMMInvHandle
	push	edx
	movzx	edx,[edx.dest_handle]
	or	edx,edx
	jz	short MXBadHand2

	Validate_EMMHandle <short MXBadHand2>

	bt	[edx.HandFlgs],HF_IsGlobalBit	; Carry set if global, else clear
IFDEF DEBUG
	jnc	short MXD20
	debug_out "Dest handle is GLOBAL EMM MoveExchangeMemory"
MXD20:
ENDIF
	jmp	short MXOKHand2

MXBadHand2:
	stc
MXOKHand2:
	pop	edx
	jc	EMMInvHandle
NoHandCheck2:
    ;
    ; If move is conventional to conventional... Invalid
    ;
	test	cl, Dest_Is_EMM_Flag + Source_Is_EMM_Flag
	jz	mem_bad_memory_types
    ;
    ; At this point KNOW at least one is Expanded mem. Therefore
    ;	edi -> EMM Base Structure set at handle validation done above
    ;
	mov	esi,edx
	mov	al, [esi.source_memory_type]	; Q: Is move EMM to EMM?
	and	al, [esi.dest_memory_type]
	jz	SHORT mem_no_overlap		;    N: No overlap
    ;
    ; Move is EMM to EMM
    ;
	movzx	eax, [esi.source_handle]
	cmp	ax, [esi.dest_handle]		; Q: Same handle?
	jnz	SHORT mem_no_overlap		;    N: No overlap
	movzx	eax, [esi.source_initial_seg_page]
	movzx	edx, [esi.source_initial_offset]
	shl	eax, 14 			; * 4000h
	add	eax, edx			; EAX = Source offset within EMM
	push	eax				; Save it temporarily
	movzx	edx, [esi.dest_initial_seg_page]
	movzx	eax, [esi.dest_initial_offset]
	shl	edx, 14 			; * 4000h
	add	edx, eax			; EDX = Dest offset within EMM
	pop	eax				; Source offset
	sub	edx, eax			; EDX = Source - Destination
	je	GetStatus			; WEIRD!!! -- Move to same place!
	jg	SHORT mem_dest_gt_source	; Don't negate if Dest > Source
	or	cl, Source_GT_Dest_Flag 	; Set flag to note Source > Dest
	neg	edx				; Absolute value of EDX
mem_dest_gt_source:
	cmp	edx, [esi.region_length]	; Q: Is there an overlap?
	jae	SHORT mem_no_overlap		;    N: Continue
	cmp	[ebp.Client_AL], 1		; Q: Is this an exchange?
	jz	mem_inv_overlap 		;    Y: Error -- Cant overlap xchg
	or	cl, Overlap_Flag		;    N: Note this for later
mem_no_overlap:
	push	ecx				; Flags for move/xchange
	mov	ecx, [esi.region_length]	; ECX = Length of memory region
	lea	eax, [esi.source_memory_type]	; EAX = Source descriptor
	call	Map_For_Move_or_Exchange	; Get the source Pointer
	or	ah, ah				; Q: Error?
	jnz	SetAHEMMErrP1			;    Y: Exit
	push	edx				; Save pointer to source
	lea	eax, [esi.dest_memory_type]	; EAX = Source descriptor
	call	Map_For_Move_or_Exchange	; Get the dest pointer
	pop	esi				; ESI --> Source memory
	or	ah, ah				; Q: Error?
	jnz	SetAHEMMErrP1			;    Y: Exit
	mov	edi, edx			; EDI --> Destination memory
	cmp	[ebp.Client_AL],1		; Q: Is this an exchange?
	jz	SHORT mem_exchange		;    Y: Do it
mem_copy:
	test	byte ptr [esp], Overlap_Flag	; Q: Overlapping copy?
	jz	SHORT mem_non_overlap_copy	;    N: Then do it
	mov	[ebp.Client_AH], VALID_OVERLAP	; Everything OK but overlap
	test	byte ptr [esp], Source_GT_Dest_Flag  ; Q: Is Source > Destination?
	jnz	SHORT mem_forward_copy		;    Y: Copy from low to high mem
    ;
    ; Copy from high to low mem
    ;
	add	esi, ecx			; Fix ESI and EDI for reverse copy
	sub	esi, 4
	add	edi, ecx
	sub	edi, 4
	std					; Copy in reverse direction
	mov	eax, ecx
	shr	ecx, 2				; ECX = # DWORDS to copy
	rep movsd				; Move the DWORDS
	add	esi, 3				; Fix ESI and EDI for byte moves
	add	edi, 3
	mov	ecx, eax
	and	ecx, 00000003h			; ECX = # BYTES left to copy
	rep movsb				; Move the BYTES
	cld
	jmp	short mem_mov_xchg_doneAHSet

mem_non_overlap_copy:
	mov	[ebp.Client_AH], EMM_OK 	; Everything worked OK
mem_forward_copy:
	cld
	mov	eax, ecx
	shr	ecx, 2				; ECX = # DWORDS to copy
	rep movsd				; Move the DWORDS
	mov	ecx, eax
	and	ecx, 00000003h			; ECX = # BYTES left to copy
	rep movsb				; Move the BYTES
mem_mov_xchg_doneAHSet:
	pop	eax				; Discard flags
	ret

mem_exchange:
	push	ecx				; Save total # bytes on stack
	shr	ecx, 2				; ECX = # DWORDS to exchange
	jecxz	mem_xchg_bytes			; Exit if no DWORDS left
	mov	edx, 4				; Size of DWORD
mem_xchg_dword_loop:
	mov	eax, [esi]
	mov	ebx, [edi]
	mov	[edi], eax
	mov	[esi], ebx
	add	esi, edx
	add	edi, edx
	loopd	mem_xchg_dword_loop		; Loop until all DWORDS exchanged
mem_xchg_bytes:
	pop	ecx
	and	ecx, 00000003h			; ECX = # BYTES left to exchange
	jecxz	mem_mov_xchg_done		; Exit if no DWORDS left
mem_xchg_byte_loop:
	mov	al, [esi]
	mov	bl, [edi]
	mov	[edi], al
	mov	[esi], bl
	inc	esi
	inc	edi
	loopd	mem_xchg_byte_loop		; Loop until all BYTES exchanged
mem_mov_xchg_done:
	pop	eax				; Discard flags
	jmp	GetStatus

SetAHEMMErrP1:
	pop	ecx
	jmp	SetAHEMMErr

mem_inv_overlap:
	mov	[ebp.Client_AH], OVERLAPPING_EXCHANGE
	ret

mem_bad_memory_types:
	mov	[ebp.Client_AH], INVALID_MEMORY_TYPE
	ret

mem_inv_region_len:
	mov	[ebp.Client_AH], INVALID_REGION_LENGTH
	ret

EndProc MoveExchangeMemory

;************************************************************************
;
;  ENTRY:
;	EAX -> Source or Dest part of Move Xchg Structure
;	EBX = VM Handle
;	ECX = Move Xchng region length
;	EDI -> EMM Base structure for EBX
;
;  EXIT:
;	AH != 0 if error
;	    AH is error code
;	ELSE
;	    EDX -> Memory described by entry EAX
;
;  USES:
;	EAX,EDX,FLAGS
;
;========================================================================

BeginProc Map_For_Move_Or_Exchange

	push	ecx				; Save size of move xchg
	mov	dl, [eax.sub_memory_type]
	or	dl, dl				; Q: Conventional memory?
	jz	short ME_Map_Conventional	;    Y: Nothing to map
	movzx	edx, [eax.sub_handle]		; Get the handle
	mov	edx, [edi.EMMHandleTable][edx*4]; convert handle to pointer
	cmp	[eax.sub_initial_offset], 04000h; Q: Is offset unreasonable?
	jae	ME_Map_Invalid_Offset		;    Y: Error
	testmem [edx.HandFlgs],HF_IsZeroLength	; Zero length handle?
	jnz	ME_Map_Not_Enough_EMM		;    Y: Error
	mov	ecx, [edx.HandSize4k]		; ECX = # 4k pages in handle
	shr	ecx, 2				; ECX = # 16k pages in handle
	cmp	ecx,0FFFFh
	ja	short ME_SkipRngChk
	cmp	cx,[eax.sub_initial_seg_page]	;Q: Is initial page in range
	jbe	short ME_Map_Not_Enough_EMM	;    N: Error
ME_SkipRngChk:
	push	eax
	movzx	eax,[eax.sub_initial_seg_page]
	sub	ecx,eax 			; ECX = # pages including initial
	pop	eax
	shl	ecx, 14 			; * 4000h
	push	eax
	movzx	eax,[eax.sub_initial_offset]	; EAX = Offset within EMM page
	sub	ecx, eax			; ECX = # bytes from offset to end
	pop	eax
	cmp	ecx, dword ptr [esp]		; Q: Is move too long
	jb	short ME_Map_Not_Enough_EMM	;    Y: Error
	movzx	ecx,[eax.sub_initial_seg_page]	; Initial page
	shl	ecx, 14 			; * 4000h bytes per EMM page
	push	eax
	movzx	eax,[eax.sub_initial_offset]	; EAX = Offset within EMM page
	add	ecx,eax 			; ECX = handle offset of start
	pop	eax
	add	ecx,[edx.W386MemHandLaddr]
	mov	edx,ecx
	jmp	SHORT ME_Map_OK 		; Finished!

ME_Map_Conventional:
	movzx	edx, [eax.sub_initial_seg_page]
	shl	edx, 4
	movzx	ecx, [eax.sub_initial_offset]
	add	edx, ecx		    ; EDX --> Conven mem to move/exch
	mov	ecx,edx 		    ; Use ECX for test
	add	ecx, dword ptr [esp]	    ; ECX = Base + Move length
	cmp	ecx, 100000h		    ; Q: Is there wraparound?
	jae	SHORT ME_Map_Inv_Wraparound ;	 Y: Error
	cmp	[edi.LIM320BaseSeg],0	    ; Is there a page frame?
	je	short No_EMM_Overlap	    ;	 no, no problem
	movzx	eax,[edi.LIM320BaseSeg]
	shl	eax,4			    ; Seg to Laddr
	cmp	ecx,eax 		    ; End of move overlaps EMM?
	jbe	short No_EMM_Overlap	    ;  No, no overlap possible
	cmp	edx,eax
	jbe	short ME_Map_Inv_Overlap    ; End above EMM region, start
					    ;	below, overlap error....
	add	eax,10000h		    ; End of 320 region
	cmp	edx,eax 		    ; Start move past end of EMM region?
	jb	short ME_Map_Inv_Overlap    ;	  N: overlap error,
					    ;	       start Move < End EMM reg
					    ;	       end Move >= Start EMM reg
No_EMM_Overlap:
	add	edx,[ebx.CB_High_Linear]
ME_Map_OK:
	pop	ecx
	mov	ah, EMM_OK
	ret

ME_Map_Invalid_Offset:
	pop	ecx
	mov	ah, INVALID_OFFSET
	ret

ME_Map_Not_Enough_EMM:
	pop	ecx
	mov	ah, INSUFFICIENT_EMM_PAGES
	ret

ME_Map_Inv_Overlap:
	pop	ecx
	mov	ah, CONVENTIONAL_EMM_OVERLAP
	ret

ME_Map_Inv_Wraparound:
	pop	ecx
	mov	ah, INVALID_WRAPAROUND
	ret

EndProc Map_For_Move_Or_Exchange

;******************************************************************************
;
;   GetMappablePAddrArray
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 58h
;	[ebp.Client_AL] = 00h - Get Array
;	    [ebp.Client_ES:DI] -> Buffer for Get Mappable array
;	[ebp.Client_AL] = 01h - Get Array size
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	Client CX = Number of entries in mappable array
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetMappablePAddrArray, PUBLIC

IFDEF NOISY
	trace_out "EMM GetMappablePAddrArray"
ENDIF
	call	EMMGetBaseStruc
	mov	ecx,0			; DO NOT XOR!!!!!!
	jc	PadSetCXRet

	call	SetAs400EMMUser
	jc	EMMSoftErr

	mov	al,[ebp.Client_AL]
	cmp	al,1
	ja	EMMInvSubFuncErr
	or	al,al
	jnz	DEBFAR PAdGetSize

	movzx	edi,[ebp.Client_ES]
	shl	edi,4
	movzx	ecx,[ebp.Client_DI]
	add	edi,ecx
	add	edi,[ebx.CB_High_Linear]

	push	edi		; Save the start of the user buffer region
	lea	eax,[edx.PhysPgToPageSTIndex]
	lea	edx,[edx.CurContext]
	mov	esi,edx
	mov	ecx,NUM_PAGE_CONTEXTS
BuildPArrX:
	testmem [edx.PSFlags],PS_F_NotEMM
	jnz	short BuildSkpp

	push	ecx
	push	edi
	push	eax

	mov	eax,edx

	PageSTPtrToSegment eax,esi

	mov	[edi.phys_page_segment],ax

	mov	eax,edx

	PageSTPtrToPageStIndx eax,esi

	pop	edi
	push	edi
	mov	ecx,NUM_PAGE_CONTEXTS
	cld
	repne	scasb
IFDEF DEBUG
	je	short BPARRD10
	debug_out "Failed to find entry GetMappablePAddrArray"
BPARRD10:
ENDIF
	dec	edi
	mov	ecx,edi
	pop	eax
	sub	ecx,eax 	; Phys Page #
	pop	edi
	mov	[edi.phys_page_number],cx
	pop	ecx
	add	edi,SIZE mappable_phys_page_struct
BuildSkpp:
	add	edx,SIZE EMM_PageStruc
	loop	BuildPArrX
	pop	edx		; Start of user region
	mov	eax,edi
	sub	eax,edx 	; Size (in bytes) we copied
	shr	eax,2		; / 4 bytes per mappable_phys_page_struct
.erre	(SIZE mappable_phys_page_struct) EQ 4
	jmp	short PadSetCXRet

PAdGetSize:
	lea	edi,[edi.CurContext]
	mov	ecx,NUM_PAGE_CONTEXTS
	xor	eax,eax
CntLpxxx:
	testmem [edi.PSFlags],PS_F_NotEMM
	jnz	short CntSkpp
	inc	eax
CntSkpp:
	add	edi,SIZE EMM_PageStruc
	loop	CntLpxxx
PadSetCXRet:
	mov	[ebp.Client_CX],ax
	jmp	GetStatus

EndProc GetMappablePAddrArray

;******************************************************************************
;
;   GetInformation
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 59h
;	[ebp.Client_AL] = 00h - Get Hardware Array
;	    [ebp.Client_ES:DI] -> Buffer for Get Hardware array
;	[ebp.Client_AL] = 01h - Get Unalloacted RAW page count
;	    SEE GetUnallocatedPageCount
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc GetInformation, PUBLIC

IFDEF NOISY
	trace_out "EMM GetInformation"
ENDIF
	call	EMMGetBaseStruc
	jc	short EMMSoftErr

	movzx	edi,[ebp.Client_ES]
	shl	edi,4
	movzx	ecx,[ebp.Client_DI]
	add	edi,ecx
	add	edi,[ebx.CB_High_Linear]

	cmp	[edx.OSEnabled],OS_DISABLED
	jae	short EMMAccDenErr

	mov	al,[ebp.Client_AL]
	or	al,al
	jnz	short NotSub0
Sub0:
	mov	esi,offset32 emm40_info
	mov	ecx,SIZE hardware_info_struct
	push	edi
	cld
	rep	movsb
	pop	edi
	movzx	eax,[edx.EMMUserConTxtSz]
	mov	[edi.context_save_area_size],ax
	jmp	GetStatus

NotSub0:
	cmp	al,1
	jz	GetUnallocatedPageCount 	; Raw page size must = log page size
.erre RAW_PAGE_SIZE	EQ	0400h
	jmp	EMMInvSubFuncErr

EMMAccDenErr:
	mov	[ebp.Client_AH],ACCESS_DENIED
	ret

EMMSoftErr:
	mov	[ebp.Client_AH],EMM_SW_MALFUNCTION
	ret

EndProc GetInformation

;******************************************************************************
;
;   AlternateMapRegisterSet
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 5Bh
;	[ebp.Client_AL] = 00h -- Get Alternate Map Register Set
;	[ebp.Client_AL] = 01h -- Set Alternate Map
;	[ebp.Client_AL] = 02h -- Get Alternate Map Save Array
;	[ebp.Client_AL] = 03h -- Allocate Alternate Map Register Set
;	[ebp.Client_AL] = 04h -- DeAllocate Alternate Map Register Set
;	[ebp.Client_AL] = 05h -- Allocate DMA Register Set
;	[ebp.Client_AL] = 06h -- Enable DMA on Alternate Map Register Set
;	[ebp.Client_AL] = 07h -- Disable DMA on Alternate Map Register Set
;	[ebp.Client_AL] = 08h -- DeAllocate DMA Register Set
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc AlternateMapRegisterSet, PUBLIC

IFDEF NOISY
	trace_out "EMM AlternateMapRegisterSet"
ENDIF
	call	EMMGetBaseStruc
	jc	short EMMAccDenErr

	call	SetAs400EMMUser
	jc	EMMSoftErr

	cmp	[edi.OSEnabled], OS_DISABLED
	jae	short EMMAccDenErr
	movzx	eax,[ebp.Client_AL]
	cmp	al, 08h			; Valid sub-function?
	ja	EMMInvSubFuncErr
	jmp	AMRS_map[eax*4] 	; go to relevant sub-function

EndProc AlternateMapRegisterSet

;***********************************************
;
;   AMRS_noDMA
;
;   DESCRIPTION:
;	None of the DMA subfunctions of AlternateMapRegisterSet do
;	anything. This is the stub proc for them.
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	edi -> EMM base structure for VM ebx
;	[ebp.Client_AX] -- 5B05h
;	[ebp.Client_AX] -- 5B06h
;	[ebp.Client_AX] -- 5B07h
;	[ebp.Client_AX] -- 5B08h
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = error FRSET_NO_DMA
;
;   USES:
;	all but segs EBP
;
;-----------------------------------------------
BeginProc AMRS_noDMA

IFDEF NOISY
	trace_out "EMM AMRS_noDMA"
ENDIF
	mov	[ebp.Client_AH], FRSET_NO_DMA
	ret

EndProc AMRS_noDMA

;***********************************************
;
;   AMRS_get - get the current 'fast' register set
;
;   DESCRIPTION: This function returns the current register set number.
;		 If it is zero, it returns the save area previously specified
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	edi -> EMM base structure for VM ebx
;	[ebp.Client_AX] -- 5B00h
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	Client BL = Current FRS
;	If Client BL == 0
;	    Client ES:DI -> FRS 0 Context save area
;   USES:
;	all but segs EBP
;
;-----------------------------------------------
BeginProc AMRS_get

IFDEF NOISY
	trace_out "EMM AMRS_get"
ENDIF
	mov	al, [edi.CurrentFRS]		; Get current set number
	mov	[ebp.Client_BL], al		; And set return
	or	al, al
	jnz	GetStatus			; If current != 0, Done
AMRS_get0:					; Echo save area address
	mov	eax,[edi.EMMSvArea0SegOffset]
	mov	[ebp.Client_DI],ax
	shr	eax,16
	mov	[ebp.Client_ES],ax
	mov	eax,[edi.EMMSvArea0Linear]
	or	eax,eax
	jz	GetStatus			; not specified yet
	bts	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
IFDEF DEBUG
	jnc	short EMMD90
	debug_out "Cur context busy AMRS_get"
EMMD90:
ENDIF
	jc	EMMSoftErr
	lea	esi,[edi.CurContext]
	push	edi
	mov	edi,eax
	call	CopyOutUserContext		; Save context....
	pop	edi
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
	jmp	GetStatus

EndProc AMRS_get
	
;***********************************************
;
;   AMRS_set - set the current 'fast' register set
;
;   DESCRIPTION: This function sets the current register set number.
;		 If it is zero, it uses the save area specified in ES:DI.
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	edi -> EMM base structure for VM ebx
;	[ebp.Client_AX] -- 5B01h
;	[ebp.Client_BL] = Register set to activate
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;-----------------------------------------------
BeginProc AMRS_set

IFDEF NOISY
	trace_out "EMM AMRS_set"
ENDIF
	movzx	eax,[ebp.Client_BL]
	cmp	al, FRS_COUNT			; Validate new Reg Set
	jae	AMRS_inv_FRS
	or	al,al
	jz	short AMRS_set0
	mov	edx,eax
	dec	edx
	cmp	[edi.FRSArray][edx*4],0
	je	AMRS_undef_FRS			;   unallocated, go complain
	cmp	al,[edi.CurrentFRS]		; Setting the same reg set?
	je	GetStatus			;   yes, just return
AMRS_set0:					; Now set up new reg set
	push	eax
	push	edi
	lea	esi,[edi.CurContext]
	cmp	[edi.CurrentFRS],0
	jz	short NoSave
	movzx	edx,[edi.CurrentFRS]
	dec	edx
	bts	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
IFDEF DEBUG
	jnc	short EMMD95
	debug_out "Cur context busy AMRS_Set"
EMMD95:
ENDIF
	jc	EMMSoftErrP2
	mov	edi,[edi.FRSArray][edx*4]
IFDEF DEBUG
	or	edi,edi
	jnz	short AMRSSD20
	debug_out "CurrentFRS is NUL AMRS_set"
AMRSSD20:
ENDIF
	mov	ecx,EMM_CONTEXT_SIZE / 4
.errnz EMM_CONTEXT_SIZE AND 003h
	cld
	rep	movsd				; Save current context on out
						;  going FRS context
	pop	edi
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
	push	edi
NoSave:
	pop	edi
	pop	eax
	mov	[edi.CurrentFRS],al
	or	al, al				; Real register set?
	jne	short SetCurrentFRS		;   yes, go set it
	movzx	edx,[ebp.Client_ES]		;   no, deal with reg set 0
	mov	word ptr [edi.EMMSvArea0SegOffset+2],dx
	shl	edx,4				; Pick up user's pointer
	movzx	ecx,[ebp.Client_DI]		; and save for AMRS_get
	mov	word ptr [edi.EMMSvArea0SegOffset],cx
	add	edx,ecx
	jz	short NulSavePtr		; 0:0 is special case
	add	edx,[ebx.CB_High_Linear]
NulSavePtr:
	mov	[edi.EMMSvArea0Linear],edx
	or	edx,edx
	jz	GetStatus			; 0:0 implies no save area
	mov	esi,edx
	sub	esp,EMM_CONTEXT_SIZE
	mov	edx,esp
	call	CopyInUserContext
	jc	EMMRestCntxtBadPC
	mov	eax,esp
	mov	ecx,1		; Whole context
	call	SetContext
	lahf
	add	esp,EMM_CONTEXT_SIZE
	sahf
	jc	EMMSoftErr
	jmp	GetStatus

EMMSoftErrP2:
	add	esp,2*4
	jmp	EMMSoftErr

SetCurrentFRS:
	movzx	eax,[edi.CurrentFRS]
	dec	eax
	mov	eax,[edi.FRSArray][eax*4]
	or	eax,eax
IFDEF DEBUG
	jnz	short AMRSSD10
	debug_out "Nul Context in AMRS_set"
AMRSSD10:
ENDIF
	jz	EMMSoftErr
	mov	ecx,1		; Whole context
	call	SetContext
	jc	EMMSoftErr
	jmp	GetStatus

EndProc AMRS_set

;***********************************************
;
;   AMRS_size - get the size of the register set 0 save area
;
;   DESCRIPTION: This function returns the size of the save area used
;		 for register set 0.
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	edi -> EMM base structure for VM ebx
;	[ebp.Client_AX] -- 5B02h
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	Client DX = Size of save area
;
;   USES:
;	all but segs EBP
;
;-----------------------------------------------
BeginProc AMRS_size

IFDEF NOISY
	trace_out "EMM AMRS_size"
ENDIF
	movzx	eax,[edi.EMMUserConTxtSz]
	mov	[ebp.Client_DX],ax
	jmp	GetStatus

EndProc AMRS_size

;***********************************************
;
;   AMRS_allocate - allocate a fast register set
;
;   DESCRIPTION: This function allocates a free register set.
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	edi -> EMM base structure for VM ebx
;	[ebp.Client_AX] -- 5B03h
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	Client BL = FRS number
;
;   USES:
;	all but segs EBP
;
;-----------------------------------------------
BeginProc AMRS_allocate

IFDEF NOISY
	trace_out "EMM AMRS_allocate"
ENDIF
	xor	eax,eax
	mov	ecx, FRS_COUNT-1
	bts	[edi.EMMBaseFlags],EMM_BSF_FRSArrBusyBit
IFDEF DEBUG
	jnc	short AMRSD20
	debug_out "Failing FRS Alloc because FRS array is busy"
AMRSD20:
ENDIF
	jc	short AMRS_noRS
AMRS_search:
	cmp	[edi.FRSArray][eax*4],0 	; Free?
	jz	short AMRS_foundRS
	inc	eax
	loop	AMRS_search
AMRS_noRSRst:					   ; None free; return error
	btr	[edi.EMMBaseFlags],EMM_BSF_FRSArrBusyBit
AMRS_noRS:					; None free; return error
	mov	[ebp.Client_AH], NO_MORE_FRSETS
	ret

AMRS_noRSRst2:
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
	jmp	short AMRS_noRSRst

AMRS_foundRS:
	bts	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
IFDEF DEBUG
	jnc	short AMRSD30
	debug_out "Failing FRS Alloc because cur context is busy"
AMRSD30:
ENDIF
	jc	short AMRS_noRSRst
	push	eax				; Save Index

	VMMCall _HeapAllocate,<EMM_CONTEXT_SIZE,0>

	pop	ecx
	or	eax,eax
	jz	short AMRS_noRSRst2
	mov	[edi.FRSArray][ecx*4],eax
	btr	[edi.EMMBaseFlags],EMM_BSF_FRSArrBusyBit
	lea	esi,[edi.CurContext]
	push	edi
	mov	edi,eax
	push	ecx				; Save index
	mov	ecx,EMM_CONTEXT_SIZE / 4
.errnz EMM_CONTEXT_SIZE AND 003h
	cld
	rep	movsd				; Initialize to current mapping
	pop	eax
	pop	edi
	btr	[edi.EMMBaseFlags],EMM_BSF_CurCntxtBusyBit
	inc	eax				; User values are 1 based
	mov	[ebp.Client_BL], al		; Return the number
	jmp	GetStatus

EndProc AMRS_allocate

;***********************************************
;
;   AMRS_deallocate - deallocate a fast register set
;
;   DESCRIPTION: This function deallocates a register set.
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	edi -> EMM base structure for VM ebx
;	[ebp.Client_AX] -- 5B04h
;	[ebp.Client_BL] = Register set to deallocate
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;-----------------------------------------------
BeginProc AMRS_deallocate

IFDEF NOISY
	trace_out "EMM AMRS_deallocate"
ENDIF
	movzx	eax,[ebp.Client_BL]
	or	al, al
	jz	GetStatus			; Deallocating 0 is ignored
	cmp	al,[edi.CurrentFRS]		; Can't deallocate current set
	je	short AMRS_undef_FRS
	cmp	al, FRS_COUNT
	jae	short AMRS_inv_FRS		; Invalid Register set
	dec	eax				; FRS array starts at set 1
	xor	edx,edx
	xchg	edx,[edi.FRSArray][eax*4]	; Get and Zero
	or	edx,edx
	je	short AMRS_undef_FRS		; Not allocated, complain

	VMMCall _HeapFree,<edx,0>		; Free the FRS context

	jmp	GetStatus

AMRS_inv_FRS:
	mov	[ebp.Client_AH], INVALID_FRSET
	ret

AMRS_undef_FRS:
	mov	[ebp.Client_AH], FRSET_UNDEFINED
	ret

EndProc AMRS_deallocate


;******************************************************************************
;
;   PrepareForWarmBoot
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	[ebp.Client_AH] -- 5Ch
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc PrepareForWarmBoot, PUBLIC

IFDEF NOISY
	trace_out "EMM PrepareForWarmBoot"
ENDIF
	jmp	GetStatus

EndProc PrepareForWarmBoot

;******************************************************************************
;
;   OSDisable
;
;   DESCRIPTION:
;
;
;   ENTRY:
;	ebp points to client frame from V86 INT 67H
;	ebx = VM handle of VM making EMM call
;	esi = V86_CB_Offset
;	eax = Function # -- [ebp.Client_AH]
;	[ebp.Client_AH] -- 5Dh
;	[ebp.Client_AL] = 00h - Enable
;		[ebp.Client_BX] = Access key
;		[ebp.Client_CX] = Access key
;	[ebp.Client_AL] = 01h - Disable
;		[ebp.Client_BX] = Access key
;		[ebp.Client_CX] = Access key
;	[ebp.Client_AL] = 02h - Return Key to Manager
;		[ebp.Client_BX] = Access key
;		[ebp.Client_CX] = Access key
;
;   EXIT:
;	Client frame set for IRET
;	Client AH = Status
;	[ebp.Client_BX] = Access key
;	[ebp.Client_CX] = Access key
;
;   USES:
;	all but segs EBP
;
;==============================================================================

BeginProc OSDisable, PUBLIC

IFDEF NOISY
	trace_out "EMM OSDisable"
ENDIF
	call	EMMGetBaseStruc
	jc	EMMSoftErr

	mov	al,[ebp.Client_AL]

	cmp	al,2
	ja	short EMMInvSubFuncErr

	cmp	[edx.OSKey],0
	jne	short NotFrst
	cmp	al,2
	jz	EMMAccDenErr

	call	Get_Key_Val

	mov	[edx.OSKey],eax
	mov	[ebp.Client_BX],ax
	shr	eax,16
	mov	[ebp.Client_CX],ax
	jmp	short DoFunc

NotFrst:
	movzx	eax,[ebp.Client_CX]
	shl	eax,16
	mov	ax,[ebp.Client_BX]
	cmp	eax,[edx.OSKey]
	jnz	EMMAccDenErr
DoFunc:
	mov	al,[ebp.Client_AL]
	or	al,al
	jnz	short NotSub0x
	mov	[edx.OSEnabled],OS_ENABLED
	jmp	GetStatus

NotSub0x:
	cmp	al,1
	jnz	short NotSub1x
	mov	[edx.OSEnabled],OS_DISABLED
	jmp	GetStatus

NotSub1x:
	mov	[edx.OSEnabled],OS_IDLE
	mov	[edx.OSKey],0
	jmp	GetStatus

EMMInvSubFuncErr:
	mov	[ebp.Client_AH],INVALID_SUBFUNCTION
	ret

EndProc OSDisable

;******************************************************************************
;   Get_Key_Val - use the timer to get a random number for OSDisable Key
;
;   ENTRY
;	None
;
;   EXIT
;	EAX has randomish number
;
;   USES    Flags, EAX
;
;------------------------------------------------------------------------------
BeginProc Get_Key_Val

	push	edx

	VMMCall Get_System_Time

	mov	dx,ax			; (Who cares about the junk in
					; the high words...?)
	VMMCall Get_System_Time 	; Likely to be very close

	mul	edx			; Mess it all up!

	pop	edx
	ret
	
EndProc Get_Key_Val

VxD_CODE_ENDS

	END
