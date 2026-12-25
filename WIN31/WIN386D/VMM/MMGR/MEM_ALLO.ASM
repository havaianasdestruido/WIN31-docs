	TITLE	Win386 Page Memory Manager Allocate routines
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MEM_ALLO.ASM - Page Memory Manager Allocate routines
;
;   Version:  0.00
;
;   Date:     6/6/88
;
;   Author:   ARR
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   04/21/88  0.00
;
.lfcond 				; list false conditionals
.386p

	include VMMSYS.inc
	include opttest.inc
	include debug.inc
	include pagemmgr.inc

	include pageswap.inc

.erre	PageZrSwpInBit	EQ	PS_Zero_Init_Bit
.erre	PageFixedPgBit	EQ	PS_Fixed_Page_Bit
.erre	PageFirstInBit	EQ	PS_First_Page_In_Bit
.erre	P_DIRTY 	EQ	PS_Dirty_Mask

IFDEF DEBUG

public	HandleZeroInit
public	PageRoomLinear
public	AddToFreeList
public	MMGR_Aligned_Alloc

ENDIF


VMM_DATA_SEG

Extrn	Last_VM_Page:dword	; page # for VM's last "free" linear page
Extrn	Free_List:dword 	; Pointer to free list
Extrn	Last_Free_Place:dword	; Locus Pointer to free list
Extrn	Free_Count:dword	; Number of pages on free list
Extrn	Real_Free_Count:dword	; Number of pages ACTUALLY on free list
Extrn	Unlock_Count:dword	; Number of pages that are unlocked

Extrn	PageLMapBase:dword	; Start of non-heap linear mapping area
Extrn	PageLMapPTESz:dword	; Size of non-heap linear mapping area
Extrn	PageLMapFTEBase:dword	; Linear address first FTE for Map region
Extrn	PageLMapPTEOff:dword	; Offset of PT for map region

Extrn	Sys_Handle_List:dword	; Pointer to System handle list

Extrn	PageMgrHeapPTESz:dword	; Size of heap linear mapping area

Extrn	PhysToFTEMapPtr:dword	; Phys addr -> FTE index
Extrn	PhysToFTEMapPtrEnd:dword; End of PhysToFTEMapPtr
Extrn	SzPhysToFTE:dword	; Size of PhysToFTEMapPtr array
Extrn	PageFTE_Base:dword	; Linear address of PageFTE array
Extrn	EndFTEs:dword		; Linear address of end of PageFTE array
Extrn	PageMgrMapBase:dword	; Linear address of Map region
Extrn	PageMgrMapPTEOff:dword	; Linear address of start of PTE for map region
Extrn	PageMgrMapPTESz:dword	; Size of map region in 4k pages

Extrn	VM1CBHandStr:byte	; Handle structure of special VM1 CB handle
Extrn	PagerType:byte		; Flag about pager type
Extrn	MMGR_InitComplete:byte	; Flag about init pages being released
Extrn	VM1BaseMapLPage:dword	; End of VM1 base mapping
Extrn	MMGRPgFlags:dword	; Paging flags

Extrn	FreeSentHead:dword	; Head of free Sentinel list
Extrn	FreeSentTail:dword	; Tail of free Sentinel list
Extrn	LRUCount:dword		; Pages count swept on each timer tick
Extrn	LRUHiInterval:dword	; Hi rate interval
Extrn	LRULoInterval:dword	; Lo rate interval
Extrn	LRULowWater:dword	; Free list LRU low water
Extrn	LRURateTimeOut:dword	; LRU Rate decay time
Extrn	LRUEnabled:byte 	; LRU enabled flag
Extrn	SzPageFTE:dword 	; Variable that contains SIZE PageFTE
Extrn	MMGR_BusyFTE:dword	; Busy FTE addr
Extrn	VMM_DDB:byte


ALIGN 4
	public	NextPDPCand,LastLRUPhysP,LRULastPageOut,LRUCurInterval
	public	PDPCount

NextPDPCand	dd	-1	; Pointer to next PDP candidate in LRU list
PDPCount	dd	-1	; Number of FTEs left to look at in PDP

LastLRUPhysP	dd	-1	; Pointer to last scan point in
				;   PhysToFTEMapPtr array for MMGR_LRU_Sweeper
LRULastPageOut	dd	0	; Time of last page out
LRUCurInterval	dd	0	; Current LRU rate, 0 if LRU is off
LRUTimeOutHand	dd	0	; LRU time out handle, 0 if LRU is off or
				;    MMGR_LRU_Sweeper in progress

	public	FTELRUFirst,FTELRULast
FTELRUFirst	dd	0	; LRU chain head
FTELRULast	dd	0	; LRU chain tail

	public	ADPOutCntVal
ADPOutCntVal	dd	MMGR_PAGEOUT_CNT

;
; NOTE: We CANNOT put the heap handle structure on the heap, like we do
;	for other handles, for obvious race condition reasons.
;
	public	HeapHandStr

HeapHandStr	PageHndHeader <>; Handle structure of special heap handle

IFDEF DEBUG
Extrn DebugNulFault:byte
Extrn Free_Hold_Count:dword

ADP_Reenter	db	-1
ENDIF

VMM_DATA_ENDS

VMM_ICODE_SEG

Extrn	_PageAllocatePHR:near

VMM_ICODE_ENDS

VMM_CODE_SEG

Extrn	TestSetBitArray:near
Extrn	PutOnFreeSort:near
Extrn	Get_Free_Page:near

IFDEF DEBUG
Extrn	Debug_UpdateFTEDisp:near
Extrn	Debug_UpdateFTEDisp0:near
Extrn	Debug_UpdateFTEDisp9:near
Extrn	Debug_UpdateFTEDispDec:near
Extrn	Validate_PgDir:near
Extrn	SchedPageOut:near
ENDIF

;
; _PageAllocate(nPages,pType,VMHandle,AlignMask,minPhys,maxPhys,PhysAddrPTR,flags)
;
;  Allocate pages
;
;
BeginProc _PageAllocate,SERVICE
	enter	16,0

IFDEF DEBUG
PAEIP	 equ   dword ptr [ebp+4]
ENDIF
PAnPages equ   dword ptr [ebp+8]
PApTyp	 equ   dword ptr [ebp+12]
PAVMHand equ   dword ptr [ebp+16]
PAAlignM equ   dword ptr [ebp+20]
PAmnPhy  equ   dword ptr [ebp+24]
PAmxPhy  equ   dword ptr [ebp+28]
PAPhyPTR equ   dword ptr [ebp+32]
PAflags  equ   dword ptr [ebp+36]

PAFTEBs   equ  dword ptr [ebp-4]	; Handle FTE base.
PAHandle  equ  dword ptr [ebp-8]	; Handle structure on heap
PACurType equ  dword ptr [ebp-12]	; Type bits and stuff
PAABitArr equ  dword ptr [ebp-16]	; Bit array heap handle for align alloc

	push	esi
	push	edi
	push	ebx

	cmp	[MMGR_InitComplete],0	; Call?
	jz	short PASkipCrit	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

PASkipCrit:

IFDEF SENTPARANOID
	extrn	Validate_FreeSents:near
	call	Validate_FreeSents
ENDIF
IFDEF DEBUG
	call	SchedPageOut
ENDIF
	xor	eax,eax
	mov	PAHandle,eax
	mov	PAABitArr,eax
	mov	PAFTEBs,eax

IFDEF DEBUG
	test	PAflags,(NOT(PageLockedIfDP+PageLocked+PageFixed+PageZeroInit+PageContig+PageUseAlign+PageFrmHeap+PageFrmInst+PageMapFreePhysReg))
	jz	short PA10
	debug_out "Bad flags _PageAllocate"
PA10:
	mov	eax,PAflags
	and	eax,PageLockedIfDP + PageLocked
	cmp	eax,PageLockedIfDP + PageLocked
	jne	short PA15
	debug_out "Bad flags _PageAllocate both PageLockedIfDP PageLocked set"
PA15:
ENDIF
    ;
    ; Test for special PageMapFreePhysReg call
    ;
	test	PAflags,PageMapFreePhysReg
	jz	short PAnotPAP
	cmp	[MMGR_InitComplete],0	; Is this allowed?
IFDEF DEBUG
	je	short PAA002
	debug_out "PageMapFreePhysReg _PageAllocate after INIT complete"
PAA002:
ENDIF
	jne	PAFail			; NO...
	cCall	_PageAllocatePHR,<PAnPages,PApTyp,PAVMHand,PAAlignM,PAmnPhy,PAmxPhy,PAPhyPTR,PAflags>
	jmp	PADone2

PAnotPAP:
    ;
    ; If paging is off set the locked bit.....
    ;
IFDEF DEBUG
	cmp	[PagerType],0
	jnz	short PAD05
	testmem PAflags,PageLockedIfDP
	jz	short PAD05
	debug_out "ERROR: PageLockedIfDP set before InitComplete _PageAllocate"
PAD05:
ENDIF
	cmp	[PagerType],1
	jb	short PADPSet		; Unknown, do nothing
	je	short PANoDP		; No pager
	testmem PAflags,PageLockedIfDP	; Care about specific type?
	jz	short PADPSet		; No
	cmp	[PagerType],3		; Smart pager?
	je	short PADPSet		; Yes, do not set locked bit
PANoDP:
	setflag PAflags,PageLocked	; Paging is off, set locked bit....
PADPSet:
    ;
    ; Check pType parameter
    ;
	cmp	PApTyp,PG_HOOKED
	jz	short PAOkType

	cmp	PApTyp,PG_SYS

.erre	PG_SYS EQ 1
.erre	PG_VM  EQ 0

IFDEF DEBUG
	jbe	short PA25
	debug_out "Bad pType _PageAllocate"
PA25:
ENDIF
	ja	PAFail

PAOkType:
	mov	eax,PApTyp
	shl	eax,9
	or	eax,P_USER + P_WRITE
	mov	PACurType,eax
    ;
    ; Check for 0 npages count
    ;
	cmp	PAnPages,0
IFDEF DEBUG
	jnz	short PA30
	debug_out "0 pages _PageAllocate"
PA30:
ENDIF
	jz	PAFail
    ;
    ; Check proper VMHandle argument for page type
    ;
	mov	ebx,PAVMHand
	or	ebx,ebx
	jnz	short PAGotVM
	cmp	PApTyp,PG_SYS
	jz	short PAVMOK
	debug_out "NUL VMHand on non PG_SYS _PageAllocate"
	jmp	PAFail

PAGotVM:
	cmp	PApTyp,PG_SYS
IFDEF DEBUG
	jnz	short PA40
	debug_out "Non NUL VMHand on PG_SYS _PageAllocate"
PA40:
ENDIF
	jz	PAFail

	testmem PAflags,PageFrmInst	; Skip the VM_Handle Validate?
	jnz	short PAVMOK		; Yes

	Assert_VM_Handle ebx

PAVMOK:
IFDEF DEBUG
	Extrn	Validate_Free_List:near
	call	Validate_Free_List
ENDIF
    ;
    ; Take a closer look at the flags
    ;
	mov	eax,PAflags
	testreg eax,(PageLocked+PageFixed+PageFrmHeap+PageUseAlign)
	jz	DEBFAR PANoPhysAlloc
	and	eax,PageFixed+PageUseAlign
	testreg eax,PageUseAlign
	jz	short PAPhysNoAlign
	testreg eax,PageFixed
IFDEF DEBUG
	jnz	short PA20
	debug_out "Aligned alloc is not PageFixed _PageAllocate"
PA20:
ENDIF
	jz	PAFail
    ;
    ; This is an aligned alloc, skip normal locked checking
    ;	because we may be grabbing this from the low V86 memory pool
    ;
	jmp	short PANoPhysAlloc

PAPhysNoAlign:
	mov	ecx,[Free_Count]
IFDEF DEBUG
	sub	ecx,[Free_Hold_Count]
	jnc	short PA11
	xor	ecx,ecx
PA11:
ENDIF
	cmp	[PagerType],1
	jbe	short PAUseFreeCnt

	VxDcall PageSwap_Test_IO_Valid

	jc	short PAUseFreeCnt
PAUsUnlkCnt:
	mov	ecx,[Unlock_Count]
PAUseFreeCnt:
    ;
    ; In no pager case, or case where pager is currently busy this cmp is
    ;	done against adjusted Free_Count instead of Unlock_Count (note that
    ;	in this case we MUST still do the MMGR_UNLOCK_RESERVE adjustment
    ;	because Alloc_Demand_Page maintains the MMGR_UNLOCK_RESERVE unlocked
    ;	pool even if there isn't a pager).
    ;
	sub	ecx,MMGR_UNLOCK_RESERVE
	jc	short PAChkLow
	cmp	ecx,PAnPages		; # pages to allocate
	jae	short PANoPhysAlloc
PAChkLow:
	cmp	[MMGR_InitComplete],0	; Possible low SYS VM swipe?
	jnz	PAFail			; No
	mov	ecx,[VM1BaseMapLPage]
	sub	ecx,[First_VM_Page]	; Number of pages we can alloc down here
	jbe	PAFail			; No chance
	cmp	ecx,PAnPages		; # pages to allocate
	jb	PAFail			; No chance
PANoPhysAlloc:
    ;
    ; See if the pager is interested.
    ;
	mov	ecx,PAnPages
	cmp	[PagerType],2
	cmc				; If pager type is 0,1 carry is clear
					;   else carry is set
	jnc	short SkipVXDCall1	; Carry clear on jump
	mov	eax,PAflags
	and	eax,PS_Fixed_Page_Mask + PS_Zero_Init_Mask

	VXDCall PageSwap_Test_Create

SkipVXDCall1:
	jc	PAFail
    ;
    ; Check if there is room for linear mapping growth
    ;
	testmem PAflags,PageFrmHeap
	jz	short PALinChkNonHeap	; Heap is special
PALinChkHeap:
	cmp	[HeapHandStr.HandVMHand],0FFFFFFFFh
IFDEF DEBUG
	jz	short PA30D
	debug_out "Allocating heap, heap in use _PageAllocate"
PA30D:
ENDIF

	jnz	PAFail

	cmp	ecx,[PageMgrHeapPTESz]
IFDEF DEBUG
	jbe	short PAD10
	debug_out "Heap rsvd too small _PageAllocate"
PAD10:
ENDIF
	ja	PAFail
	mov	esi,[PageFTE_Base]
	mov	PAFTEBs,esi
	mov	PAHandle,offset32 HeapHandStr

	jmp	short PAOKLin


PALinChkNonHeap:
    ;
    ; Allocate handle off heap
    ;
	VMMCall _HeapAllocate,<<SIZE PageHndHeader>,HeapZeroInit>
	or	eax,eax
IFDEF DEBUG
	jnz	short PAD20
	debug_out "_PageAllocate fail because _HeapAllocate of header failed"
PAD20:
ENDIF
	jz	PAFail
	mov	PAHandle,eax
IFDEF DEBUG
	mov	ecx,PAEIP
	mov	[eax.PgEIP],ecx
ENDIF
	mov	ecx,PAnPages
	xor	eax,eax 		; Normal call
	call	PageRoomLinear
	jc	PAFail
	mov	PAFTEBs,esi
    ;
    ; Init the handle structure
    ;
PAOKLin:
	mov	eax,PAHandle
IFDEF DEBUG
	mov	[eax.PgHndSig],HandleSig
ENDIF
	mov	ebx,PAnPages
	mov	[eax.HandSize4k],ebx
	mov	ebx,PAVMHand
	mov	[eax.HandVMHand],ebx
	mov	ebx,PAFTEBs
	mov	[eax.HandFTEPtr],ebx
	xor	ebx,ebx
	dec	ebx
	mov	[eax.HandListFlink],ebx
	mov	[eax.HandListBlink],ebx
    ;
    ; Check for special aligned allocation
    ;
	mov	edi,PAFTEBs
	mov	ecx,PAnPages		; # pages to allocate
	testmem PAflags,PageUseAlign
	jz	short PANoAlign
	cmp	[MMGR_InitComplete],0	; Is this allowed?
IFDEF DEBUG
	jz	short PAA001
	debug_out "aligned _PageAllocate after INIT complete"
PAA001:
ENDIF
	jnz	PAFail			; NO...
	call	MMGR_Aligned_Alloc
	jc	PAFail
	jmp	DEBFAR PAReInit

;
; edi = PAFTEBs
; ecx = PAnPages
;
PANoAlign:
	setflag PACurType, P_PRES	; Assume a present page
	mov	edx,00000001h + ((PageFirstIn + PageFixedPg) SHL 16)
	testmem PAflags,PageFixed	; Fixed?
	jnz	short PAAlloLp		; Yep.
	and	edx,NOT(PageFixedPg SHL 16) ; Assume locked
	testmem PAflags,PageLocked	; Locked?
	jnz	short PAAlloLp		; Yup
	mov	edx,00000000h + (PageFirstIn SHL 16); Not locked
	clrflag PACurType, P_PRES	; Make a not present page
	mov	esi,edi
	PageFTEtoPTEmap edi
PAAlloLp:
	mov	dword ptr [esi.FTENextLRULow],0
.erre	FTEPrevLRULow EQ (FTENextLRULow+2)
	mov	dword ptr [esi.FTELockCnt],edx
.erre	FTEFlags EQ (FTELockCnt+2)
.erre	FTEHiLnkNibs EQ (FTEFlags+1)
.erre	(SIZE FTELockCnt) EQ 2
.erre	(SIZE FTEHiLnkNibs) EQ 1
	mov	eax,PACurType
	mov	[esi.FTEPhysEntry],eax
	mov	[esi.FTEV86MapList],0
	testreg eax, P_PRES
	jz	short PAJustFTE
	mov	eax,edx
	or	eax,PageLocked		; Know page is locked
	and	eax,PageLocked + PageFixedPg
	call	Alloc_Demand_Page
	jc	PAFatal
	lea	edi,[edi+4]		; Simulate STOSD
	mov	[MMGR_BusyFTE],0
	jmp	short PASkipPTESet

PAJustFTE:
	stosd				; Set PTE for not present pages
PASkipPTESet:
IFDEF DEBUG
	call	Debug_UpdateFTEDisp9
ENDIF
	add	esi,SIZE PageFTE
	loop	PAAlloLp
;
;  Inform pager, link handle into approp list, Check for Initialization
;
PAReInit:
IFDEF DEBUG
	Extrn	Validate_Free_List:near
	call	Validate_Free_List
ENDIF
	mov	esi,PAHandle
	xor	ebx,ebx
	mov	edi,ebx
	mov	ecx,PAnPages
	mov	edx,[esi.HandFTEPtr]

	PageFTEtoLmap edx		; New linear address

	mov	eax,PAflags
	and	eax,PS_Fixed_Page_Mask + PS_Zero_Init_Mask

	cmp	[PagerType],1
	jbe	short SkipVXDCall2

	VXDCall PageSwap_Create

SkipVXDCall2:
    ;
    ; Link handle onto handle list
    ;
	mov	ebx,[esi.HandVMHand]
	or	ebx,ebx
	jnz	short PALinkVML
	mov	ebx,offset32 Sys_Handle_List
	jmp	short PALinkSys

PALinkVML:
	lea	ebx,[ebx.CB_MMGR_HandHd]
PALinkSys:
	mov	eax,[ebx]
	mov	[ebx],esi
	mov	[esi.HandListFlink],eax
	mov	[esi.HandListBlink],0FFFFFFFFh
	inc	eax
	jz	short PADorinit
	dec	eax
	mov	[eax.HandListBlink],esi
PADorinit:
	testmem PAflags,PageZeroInit
	jz	short PASetRet
	xor	ecx,ecx 		; Start at start of handle
	mov	edx,PAnPages		; Size of handle
	call	HandleZeroInit
PASetRet:
	mov	eax,esi 		; Return handle in eax
	mov	edx,[esi.HandFTEPtr]
	mov	edi,edx

	PageFTEtoLmap edx		; New linear address in edx

	testmem PAflags,PageUseAlign	; Return phys addr?
	jz	short PADone		; No
	mov	ecx,[edi.FTEPhysEntry]	; Get Phys addr
	and	ecx,0FFFFF000H		; Mask to addr
	mov	ebx,PAPhyPTR		; Location to store it
	mov	[ebx],ecx		; Store it
PADone:
	cmp	PAABitArr,0
	jz	short PANoBAF
	push	eax
	push	edx
	VMMCall _HeapFree,<PAABitArr,0>
	pop	edx
	pop	eax
PANoBAF:
IFDEF SENTPARANOID
	extrn	Validate_FreeSents:near
	call	Validate_FreeSents
ENDIF
IFDEF DEBUG
	call	Validate_PgDir
ENDIF
PADone2:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short PASkipCritL	; No

	VMMCall End_Critical_Section

PASkipCritL:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

PAFail:
IFDEF DEBUG
	VxDcall PageSwap_Test_IO_Valid
	jnc	short PAD30
	trace_out "Failing _PageAllocate, Pager is BUSY"
PAD30:
ENDIF
	mov	eax,PAHandle
	or	eax,eax
	jz	short PANoHF
	mov	[eax.HandVMHand],0FFFFFFFFh	; In case this is heap handle
	cmp	eax,offset32 HeapHandStr
	jz	short PANoHF
	VMMCall _HeapFree,<eax,0>
PANoHF:
	mov	edi,PAFTEBs
	or	edi,edi
	jz	short PANoSentFix
	testmem PAflags,PageFrmHeap
	jnz	short PANoSentFix
	mov	eax,PAnPages
	mov	[edi.FTEFreeSize],ax
	mov	[edi.FTEFreePrev],0
	mov	[edi.FTEFreeNext],0
	setflag [edi.FTEFlags],PageFreeSent
	call	AddFreeSent
PANoSentFix:
	xor	eax,eax
	xor	edx,edx
	jmp	PADone

PAFatal:
	debug_out "Alloc_Demand_Page failed _PageAllocate"
	jmp	PRA_SetADPErr

EndProc   _PageAllocate

;
; _PageReAllocate(hMem,nPages,flags)
;
;  Grow and shrink a handle
;
;
BeginProc _PageReAllocate,SERVICE
	enter	28,0

IFDEF DEBUG
PRAEIP	  equ	dword ptr [ebp+4]
ENDIF
PRAhMem   equ	dword ptr [ebp+8]
PRAnPages equ	dword ptr [ebp+12]
PRAflags  equ	dword ptr [ebp+16]

PRACDelt  equ	dword ptr [ebp-4]	; Delta in handle size
PRALFlags equ	dword ptr [ebp-8]	; Flags
PRAOldLin equ	dword ptr [ebp-12]	; Current linear mapping of block
PRACurSz  equ	dword ptr [ebp-16]	; Current handle size
PRAFTEBs  equ	dword ptr [ebp-20]	; Base FTE of region for fiddling
PRAFTELim equ	dword ptr [ebp-24]	; END FTE of region for fiddling
PRACurType equ	dword ptr [ebp-28]	; Low 12 bits for new PTEs

;
; Masks for PRALFlags
;
PRAGrowHand	equ	00000000000000000000000000000001B
PRAShrinkHand	equ	00000000000000000000000000000010B
PRASameSz	equ	00000000000000000000000000000100B
PRAFixedHand	equ	00000000000000000000000000001000B
PRAHeapHand	equ	00000000000000000000000000010000B

PRALocked	equ	00000000000000000000000010000000B

.erre	PRAFixedHand EQ PageFixed
.erre	PRALocked    EQ PageLocked

	push	esi
	push	edi
	push	ebx

	cmp	[MMGR_InitComplete],0	; Call?
	jz	short PRASkipCrit	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

PRASkipCrit:
	mov	eax,[PageLMapFTEBase]
	mov	PRAFTEBs,eax
	mov	eax,[PageLMapPTESz]

	PageFTEIndextoSz eax

	add	eax,PRAFTEBs

	mov	PRAFTELim,eax
	mov	PRALFlags,0

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	test	PRAflags,(NOT(PageZeroInit+PageZeroReInit+PageNoCopy+PageFixed+PageLocked+PageLockedIfDP+PageFrmHeap))
	jz	short PRA10
	debug_out "Bad flags _PageReAllocate"
PRA10:
	mov	eax,PRAflags
	and	eax,PageLockedIfDP + PageLocked
	cmp	eax,PageLockedIfDP + PageLocked
	jne	short PRA15
	debug_out "Bad flags _PageReAllocate both PageLockedIfDP PageLocked set"
PRA15:
ENDIF
    ;
    ; If paging is off set the locked bit.....
    ;
IFDEF DEBUG
	cmp	[PagerType],0
	jnz	short PRAD05
	testmem PRAflags,PageLockedIfDP
	jz	short PRAD05
	debug_out "ERROR: PageLockedIfDP set before InitComplete _PageReAllocate"
PRAD05:
ENDIF
	cmp	[PagerType],1
	jb	short PRADPSet		; Unknown, do nothing
	je	short PRANoDP		; No pager
	testmem PRAflags,PageLockedIfDP ; Care about specific type?
	jz	short PRADPSet		; No
	cmp	[PagerType],3		; Smart pager?
	je	short PRADPSet		; Yes, do not set locked bit
PRANoDP:
	setflag PRAflags,PageLocked	; Paging is off, set locked bit....
PRADPSet:
	mov	esi,PRAhMem

	Assert_Mem_Handle esi
IFDEF DEBUG
	jnc	short PRA25
	debug_out "Bad handle #esi _PageReAllocate"
PRA25:
ENDIF
	jc	PRAFail
    ;
    ; Check for ReAllocate of special handles
    ;
	cmp	esi,[NulPageHandle]
IFDEF DEBUG
	jnz	short PRA20
	debug_out "NUL page handle _PageReAllocate"
PRA20:
ENDIF
	jz	PRASetRet

	cmp	esi,offset32 VM1CBHandStr
	jnz	short PRANotCB
	mov	PRAFTELim,CBReservedPages
	jmp	short PRAHeapChkFlgsStBs

PRANotCB:
	cmp	esi,offset32 HeapHandStr
	jnz	short PRANotHeap
	cmp	[esi.HandVMHand],0FFFFFFFFh
IFDEF DEBUG
	jnz	short PRA22
	debug_out "_PageReAllocate heap, Hand not valid"
PRA22:
ENDIF
	jz	PRAFail
	mov	eax,[PageMgrHeapPTESz]
	mov	PRAFTELim,eax
PRAHeapChkFlgsStBs:
	setflag PRALFlags,(PRAFixedHand+PRAHeapHand)
	mov	eax,[esi.HandFTEPtr]
	mov	PRAFTEBs,eax
	mov	eax,PRAFTELim

	PageFTEIndextoSz eax

	add	eax,PRAFTEBs
	mov	PRAFTELim,eax
	testmem PRAflags,PageFrmHeap
IFDEF DEBUG
	jnz	short PRA35
	debug_out "_PageReAllocate heap page type bad flags"
PRA35:
ENDIF
	jz	PRAFail
PRANotHeap:
    ;
    ; Set other control bits and type according to input flags and handle
    ;
	mov	edi,[esi.HandFTEPtr]

	mov	eax,[edi.FTEPhysEntry]
	and	eax,PG_TYPE + P_USER + P_WRITE	; Mask to low bits clearing
						;  P_PRES P_ACC and P_DIRTY
	mov	PRACurType,eax

	testmem PRALFlags,PRAFixedHand	; Check Fixed?
	jnz	short PRAFixSt		; No
	testmem [edi.FTEFlags],PageFixedPg ; Fixed realloc?
	jz	short PRAFixSt		; No
	setflag PRALFlags,PRAFixedHand
PRAFixSt:
	testmem PRAflags,PageLocked	; Locked (only relevant on grow)?
	jz	short PRALockSt 	; No
	setflag PRALFlags,PRALocked
PRALockSt:
IFDEF DEBUG
	Extrn	Validate_Free_List:near
	call	Validate_Free_List
ENDIF

    ;
    ; Check for 0 nPages count
    ;
	cmp	PRAnPages,0
IFDEF DEBUG
	jnz	short PRA30
	debug_out "Handle to 0 pages _PageReAllocate"
PRA30:
ENDIF
	jz	PRAFail
    ;
    ; Get current size of handle
    ;
	mov	eax,[esi.HandSize4k]
	or	eax,eax
IFDEF DEBUG
	jnz	short PRA32
	debug_out "0 length handle??? _PageReAllocate"
PRA32:
ENDIF
	jz	PRAFail
    ;
    ; eax is current size of block, determine if growing or shrinking
    ;
	mov	ecx,eax 		; Save current size
	mov	PRACurSz,eax		; Also stash it here
	mov	edx,edi 		; Start FTE pointer

	PageFTEtoLmap edx

	mov	PRAOldLin,edx
	setflag PRALFlags,PRASameSz	; set same size
	sub	eax,PRAnPages		; Compute delta to size
	jz	PRASetDelt		; Same size
	pushfd				; Save carry and zero from sub
	clrflag PRALFlags, PRASameSz
	setflag PRALFlags,PRAShrinkHand ; set shrink
	popfd
	ja	PRASetDelt	 ; is shrink
	clrflag PRALFlags, PRAShrinkHand
	setflag PRALFlags,PRAGrowHand	; is grow
	neg	eax			; size of grow
	mov	PRACDelt,eax		; Save delta NOW on GROW
    ;
    ; Check if this grow will reguire any Phys pages NOW...
    ;
	testmem PRALFlags,(PRAFixedHand+PRALocked)
	jz	short PRANoPhysNow
PRANeedPhysGrow:
	mov	ecx,[Free_Count]
IFDEF DEBUG
	sub	ecx,[Free_Hold_Count]
	jnc	short PRA11
	xor	ecx,ecx
PRA11:
ENDIF
	cmp	[PagerType],1
	jbe	short PRAUsFreeCnt

	VxDcall PageSwap_Test_IO_Valid

	jc	short PRAUsFreeCnt
PRAUsUnlkCnt:
	mov	ecx,[Unlock_Count]
PRAUsFreeCnt:
    ;
    ; In no pager case, or case where pager is busy this cmp is done against
    ;	adjusted Free_Count instead of Unlock_Count (note that in this case
    ;	we MUST still do the MMGR_UNLOCK_RESERVE adjustment because
    ;	Alloc_Demand_Page maintains the MMGR_UNLOCK_RESERVE unlocked pool
    ;	even if there isn't a pager).
    ;
	sub	ecx,MMGR_UNLOCK_RESERVE
	jc	short PRAChkLow 	; Nope
	cmp	eax,ecx
	jbe	short PRANoPhysNow	; Ok
PRAChkLow:
	cmp	[MMGR_InitComplete],0	; Possible low SYS VM swipe?
	jnz	PRAFail 		; No
	mov	ecx,[VM1BaseMapLPage]
	sub	ecx,[First_VM_Page]	; Number of pages we can alloc down here
	jbe	PRAFail 		; No chance
	cmp	eax,ecx 		; # pages to allocate
	ja	PRAFail 		; No chance
PRANoPhysNow:
	mov	ecx,PRACDelt		; This many new pages
	cmp	[PagerType],2
	cmc				; If pager type is 0,1 carry is clear
					;   else carry is set
	jnc	short SkipVXDCall3	; Carry clear on jump
	mov	eax,PRAflags		; Flags
	and	eax,PS_Fixed_Page_Mask + PS_Zero_Init_Mask

	VXDCall PageSwap_Test_Create

SkipVXDCall3:
	jc	PRAFail 		; Pager says DON'T

	mov	eax,PRACDelt		; Reset for fall through
PRASetDelt:
	mov	PRACDelt,eax
    ;
    ; Dispatch based on type of realloc
    ;
	testmem PRALFlags,PRASameSz
	jnz	PRAReInit		; Probably re-init
	testmem PRALFlags,PRAGrowHand
	jnz	DEBFAR PRADoGrow	; Grow
;
; Shrink the handle
;  NOTE that SHRINK ALWAYS works. We shrink "in place" (do not change linear
;	address).
;
PRADoShrink:
	mov	ecx,PRAnPages
	mov	edi,[esi.HandFTEPtr]

	PageFTEIndextoSz ecx

	add	edi,ecx 		; Start of region to "free"
IFDEF DEBUG
	Assert_PFT_Entry edi

	jnc	short PRA40
	debug_out "Messed up handle shrink, entry #edi _PageReAllocate"
PRA40:
ENDIF
	push	esi
	mov	ecx,PRACDelt
	call	AddToFreeList		; Free the rest of the handle
	pop	esi

	mov	edi,[esi.HandFTEPtr]
	movzx	eax,[edi.FTEFlags]
	test	al,PageBeenDrty
	jz	short PRANotDrt
	or	eax,PS_Ever_Dirty_Mask
PRANotDrt:
	and	eax,PS_Fixed_Page_Mask + PS_Zero_Init_Mask + PS_First_Page_In_Mask + PS_Ever_Dirty_Mask
	mov	ebx,PRAOldLin
	mov	edx,ebx 		; old start = new start on shrink
	mov	ecx,PRAnPages		; New size
	mov	[esi.HandSize4k],ecx
	mov	edi,PRACurSz		; Old size

	cmp	[PagerType],1
	jbe	PRAReInit

	VXDCall PageSwap_Create

	jmp	PRAReInit

PRAGrwHard:
    ;
    ; If this is fixed, we are done, allocation fails
    ;
	testmem PRALFlags,PRAFixedHand
IFDEF DEBUG
	jz	short PRA100
	debug_out "Failed fixed reallocate because of lack of linear space"
PRA100:
ENDIF
	jnz	PRAFail
	mov	ecx,PRAnPages
	xor	eax,eax 		; Normal call
	call	PageRoomLinear
	jc	PRAFail
	mov	edi,esi
	mov	edx,PRAhMem
	xchg	esi,[edx.HandFTEPtr]
	mov	ecx,PRACurSz
    ;
    ; esi is old start FTE of handle to copy
    ; ecx is old size of handle (copy count)
    ; edi is new start FTE of handle
    ;
	jmp	short PRAGrwStrt

;
; Grow the handle
; CASES:
;     Grow of FIXED handle - Fails if cannot be grown at current linear address.
;	must be able to obtain sufficient PHYS mem for growth as well (already
;	checked above).
;     Else
;	Can grow in place, or can move, even if locked. Lockedness applies only
;	to the pages currently present in the handle. If PageLocked
;	is speced, must be able to obtain sufficient PHYS mem for growth as
;	well (already checked above).
;
PRADoGrow:
    ;
    ; First check for "easy" case of grow in place without linear address
    ;	change.
    ;
	mov	ecx,PRACurSz
	mov	edi,[esi.HandFTEPtr]

	PageFTEIndextoSz ecx

	add	edi,ecx 		; Start of FTEs right after handle
	mov	esi,edi
	mov	ecx,PRACDelt		; Need this many free FTEs starting here
	cmp	edi,[PageLMapFTEBase]
	jb	short PRAGrwScnLp	; PageRoomLinear not approp for heap
	mov	ebx,edi 		; Need pages here for grow in place.
	mov	eax,1			; Special call
	call	PageRoomLinear		; Grow in place?
	jc	short PRAGrwHard	; Nope
	jmp	short PRAGrwInPlace

PRAGrwScnLp:
	cmp	edi,PRAFTELim		; In region limit bounds?
	jae	PRAGrwHard	  ; Nope
	testmem [edi.FTEFlags],PageFree ; Free?
	jz	PRAGrwHard	  ; Nope
	add	edi,SIZE PageFTE
	loop	PRAGrwScnLp
PRAGrwInPlace:
    ;
    ; Simple case, can grow in place, at least as far as linear address is
    ;	concerned.
    ;
	mov	edi,esi 		; Start here
	xor	esi,esi 		; No FTE copy source
	xor	ecx,ecx 		; no initial FTE transfer
    ;
    ; esi is old start FTE of handle to copy, these FTEs are Freed
    ; ecx is old size of handle (copy count)
    ; edi is new start FTE of handle or continuation FTE of handle if ecx == 0
    ;
PRAGrwStrt:
	push	esi
	push	ecx
	push	edi

	mov	esi,PRAhMem
	mov	eax,PRALFlags
	and	eax,PRAFixedHand + PRALocked

	mov	ebx,PRAOldLin
	mov	edx,ebx 		; assume old start = new start on grow
	jecxz	PRAGrwSmLin		; Assumption correct if grow in place
	mov	edx,edi 		; Assumption wrong, fix

	PageFTEtoLmap edx		; New linear address

PRAGrwSmLin:
	mov	ecx,PRAnPages		; New size
	mov	edi,PRACurSz		; Old size
	and	eax,PS_Fixed_Page_Mask + PS_Zero_Init_Mask

	cmp	[PagerType],1
	jbe	short SkipVXDCall5

	VXDCall PageSwap_Create

SkipVXDCall5:
	pop	edi
	pop	ecx
	pop	esi
	push	esi			; Save OLD FTEs for AddFreeSent
	push	ecx			;   and count
	or	ecx,ecx
	jz	PRAGrwNoCopy
    ;
    ; The Grow copy is moving FTEs and therfore possibly moving a hunk of
    ;	the LRUList
    ;
	bts	[MMGRPgFlags],MMGRPF_LRUBusyBit
IFDEF DEBUG
	jnc	short PRAD15
	debug_out "LRU list is already busy _PageReallocate Grow Copy"
PRAD15:
ENDIF
	mov	ebx,esi
	mov	edx,edi
	push	ecx			; Save count for PTEs
PRAGrwCpLp:
	mov	eax,esi
	push	ecx
	push	edi
	mov	ecx,SIZE PageFTE / 4	; This many DWORDs
.errnz	(SIZE PageFTE) AND 3
	cld
	rep	movsd
	pop	ecx			; Dest FTE (was in EDI)
	cmp	eax,[FTELRUFirst]	; Moved LRU head?
	jne	short PRANFRst		; No
	mov	[FTELRUFirst],ecx	; new head
PRANFRst:
	cmp	eax,[FTELRULast]	; Moved LRU tail?
	jne	short PRANLRst		; No
	mov	[FTELRULast],ecx	; New tail
PRANLRst:
    ;
    ; "Relocate" the FTEV86MapList. If the page is PRESENT in V86 we
    ;	don't need to do anything, as the PHYS addr associated with this
    ;	page of the handle isn't changing. Only PG_RELOCK pages need
    ;	to be relocated to the new FTE. NOTE THAT TESTING THE PRESENT
    ;	BIT IN THE FTE IS NOT SUFFICIENT. It is possible for the associated
    ;	V86 mappings to still be PG_RELOCK even though the FTE is present.
    ;
	testmem [ecx.FTEFlags],PageV86Maped
	jz	DEBFAR PRANoReloc		; Not V86 mapped, done
    ;
    ; Note here that we are changing PTEs. We do not need to flush the TLB
    ;	here though because we are going to do it down below after the
    ;	PRAGrwLp loop to mave the main PTEs.
    ;
	push	edx
	push	ecx
	push	ebx
	push	eax
	mov	eax,[ecx.FTEV86MapList]
IFDEF DEBUG
	or	eax,eax
	jnz	short PRAD310
	debug_out "FTE #ECX is PageV86Maped but FTEV86MapList is 0 _PageReallocate"
PRAD310:
ENDIF
	mov	edx,ecx
	sub	edx,[PageFTE_Base]
	shl	edx,12
	or	edx,PgT_RELOCK		; Value to stuff in not-present V86 pages
PRAScnLp:
	mov	ecx,eax

	AliasPtrToV86PTE ecx		; This stomps EBX to the VM handle
					;  ONLY IN THE DEBUG VERSION
IFDEF DEBUG
	jnc	short PRAD20
	debug_out "FTE has bad FTEV86MapList link #ECX _PageReallocate"
PRAD20:
ENDIF
	jc	short PRASDoneP
	testmem [ecx],P_PRES
	jnz	short PRASkipLnk
IFDEF DEBUG
	push	ebx
	mov	ebx,dword ptr [ecx]
	and	ebx,PG_TYPE
	cmp	ebx,PgT_RELOCK
	je	short PRAD25
	debug_out "FTE is not pres but isn't RELOCK type V86MapRelock _PageReallocate"
PRAD25:
	pop	ebx
ENDIF
	mov	dword ptr [ecx],edx	; Relocate PG_RELOCK page to new FTE
PRASkipLnk:
	mov	eax,dword ptr [eax]	; Next V86 map
	or	eax,eax
	jnz	PRAScnLp
PRASDoneP:
	pop	eax
	pop	ebx
	pop	ecx
	pop	edx
PRANoReloc:
	pop	ecx
	mov	dword ptr [eax.FTENextLRULow],0
.erre	FTEPrevLRULow EQ (FTENextLRULow+2)
	mov	dword ptr [eax.FTELockCnt],(PageFree SHL 16)
.erre	FTEFlags EQ (FTELockCnt+2)
.erre	FTEHiLnkNibs EQ (FTEFlags+1)
.erre	(SIZE FTELockCnt) EQ 2
.erre	(SIZE FTEHiLnkNibs) EQ 1
	mov	[eax.FTEPhysEntry],0
	mov	[eax.FTEV86MapList],0
IFDEF DEBUG
	push	esi
	mov	esi,eax
	call	Debug_UpdateFTEDisp
	lea	esi,[edi-(SIZE PageFTE)]
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
	dec	ecx
	jnz	PRAGrwCpLp
	pop	ecx			; Copy count for PTEs
	xchg	ebx,esi
	xchg	edi,edx 		; Get Start pointers back, save
					;   contin FTE in edx
	mov	ebx,edi 		; ebx point to dest FTEs

	PageFTEtoPTEmap edi
	PageFTEtoPTEmap esi

PRAGrwCpLp2:
	lodsd
	mov	dword ptr [esi-4],0	; Page not present at old location
	stosd
	testreg eax,P_PRES		; Was there a page here?
	jz	short PRACp2NP		; No
	shr	eax,12
	shl	eax,2
	add	eax,[PhysToFTEMapPtr]
	mov	dword ptr [eax],ebx	; Set new back link
PRACp2NP:
	add	ebx,SIZE PageFTE	; Next FTE
	loop	PRAGrwCpLp2
	btr	[MMGRPgFlags],MMGRPF_LRUBusyBit
	mov	edi,edx 		; Point to continuation FTE
PRAGrwNoCopy:
	mov	ecx,PRACDelt		; this many Pages to add
	setflag PRACurType,P_PRES	; Assume a present page
	mov	edx,00000001h + ((PageFirstIn + PageFixedPg) SHL 16) ; Fixed
	testmem PRALFlags,PRAFixedHand	; Is fixed?
	jnz	short PRAGrwStrt2	; Yep.
	and	edx,NOT(PageFixedPg SHL 16) ; Assume locked
	testmem PRALFlags,PRALocked	; Locked?
	jnz	short PRAGrwStrt2	; Yup
	mov	edx,00000000h + (PageFirstIn SHL 16) ; Not locked
	clrflag PRACurType, P_PRES	; Make a not present page

PRAGrwStrt2:
	mov	esi,edi
	PageFTEtoPTEmap edi
PRAGrwLp:
	mov	dword ptr [esi.FTENextLRULow],0
.erre	FTEPrevLRULow EQ (FTENextLRULow+2)
	mov	dword ptr [esi.FTELockCnt],edx
.erre	FTEFlags EQ (FTELockCnt+2)
.erre	FTEHiLnkNibs EQ (FTEFlags+1)
.erre	(SIZE FTELockCnt) EQ 2
.erre	(SIZE FTEHiLnkNibs) EQ 1
	mov	eax,PRACurType
	mov	[esi.FTEPhysEntry],eax
	mov	[esi.FTEV86MapList],0
	testreg eax, P_PRES
	jz	short PRAJustFTE
	mov	eax,edx
	or	eax,PageLocked		; Know page is locked
	and	eax,PageLocked + PageFixedPg
	call	Alloc_Demand_Page
	jc	PRAFatal
	add	edi,4			; Simulate STOSD
	mov	[MMGR_BusyFTE],0
	jmp	short PRANoPTE

PRAJustFTE:
	stosd				; Set PTE (NOP on fall through but OK)
PRANoPTE:
IFDEF DEBUG
	call	Debug_UpdateFTEDisp9
ENDIF
	add	esi,SIZE PageFTE
	loop	PRAGrwLp
	mov	esi,PRAhMem
	mov	eax,PRAnPages
	mov	[esi.HandSize4k],eax
	mov	eax,cr3 		; Flush the TLB and make the pages
	mov	cr3,eax 		;  disappear, appear
	pop	ecx			; Recover count
	pop	edi			; And start of old FTE region which
					;  is now free
	jecxz	short PRANoFrSent	; Wasn't one, grew in place
	mov	[edi.FTEFreeSize],cx
	mov	[edi.FTEFreePrev],0
	mov	[edi.FTEFreeNext],0
	setflag [edi.FTEFlags],PageFreeSent
	call	AddFreeSent
PRANoFrSent:
	mov	esi,PRAhMem
;
; ESI is handle being realloced.
;
;  Do handle initialization
;
; NOTE: Because we do everything with PAGEing, the PageNoCopy bit is a
;  NOP since the old handle contents are effectively always copied.
;
;
PRAReInit:
IFDEF DEBUG
	Extrn	Validate_Free_List:near
	call	Validate_Free_List
ENDIF
	testmem PRAflags,PageZeroReInit
	jz	short PRARECont1
	xor	ecx,ecx 		; re-zero whole handle
	mov	edx,PRAnPages		; Size of handle
	call	HandleZeroInit
	jmp	short PRASetRet

PRARECont1:
	testmem PRAflags,PageZeroInit
	jz	short PRASetRet
	testmem PRALFlags,PRAGrowHand	; Grow?
	jz	short PRASetRet 	; No, ZeroInit a NOP
	mov	ecx,PRACurSz		; Offset to part to zero
	mov	edx,PRAnPages		; Size of handle (zero to end)
	call	HandleZeroInit
PRASetRet:
	mov	eax,PRAhMem
IFDEF DEBUG
	mov	edx,PRAEIP
	mov	[eax.PgEIP],edx
ENDIF
	mov	edx,[eax.HandFTEPtr]

	PageFTEtoLmap edx

PRADone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short PRASkipCritL	; No

	VMMCall End_Critical_Section

PRASkipCritL:

IFDEF SENTPARANOID
	extrn	Validate_FreeSents:near
	call	Validate_FreeSents
ENDIF
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

PRAFail:
IFDEF DEBUG
	VxDcall PageSwap_Test_IO_Valid
	jnc	short PRAD30
	trace_out "Failing _PageReAllocate, Pager is BUSY"
PRAD30:
ENDIF
	xor	eax,eax
	xor	edx,edx
	jmp	short PRADone

PRAFatal:
	debug_out "Alloc_Demand_Page failed _PageReAllocate"
PRA_SetADPErr:
	VMMCall Get_Cur_VM_Handle

	mov	eax,GSDVME_DevNuke
	lea	edx,[VMM_DDB.DDB_Name]
	xor	ecx,ecx
	inc	ecx
	VMMCall GetSetDetailedVMError	; Set Error

	VMMcall Crash_Cur_VM

EndProc   _PageReAllocate


;
; _PageFree(hMem,flags)
;
;  Free a handle
;
;
BeginProc _PageFree,SERVICE
	enter	0,0

PFhMem	 equ   dword ptr [ebp+8]
PFflags  equ   dword ptr [ebp+12]

	push	esi
	push	edi
	push	ebx

	cmp	[MMGR_InitComplete],0	; Call?
	jz	short PFSkipCrit	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

PFSkipCrit:
IFDEF DEBUG
	Extrn	Validate_Free_List:near
	call	Validate_Free_List
ENDIF
IFDEF DEBUG
	call	SchedPageOut
ENDIF

IFDEF DEBUG
	test	PFflags,(NOT(PageFrmHeap+PageFrmInst))
	jz	short PF10
	debug_out "Bad flags _PageFree"
PF10:
ENDIF

	mov	esi,PFhMem
    ;
    ; Check for free of NUL page handle, OK, but a NOP
    ;
	cmp	esi,[NulPageHandle]
IFDEF DEBUG
	jnz	short PF20
	debug_out "NUL page handle _PageFree"
	jmp	PFOk

PF20:
ELSE
	jz	PFOk
ENDIF

    ;
    ; Check for valid handle
    ;
	Assert_Mem_Handle esi
IFDEF DEBUG
	jnc	short PF30
	debug_out "Invalid handle #esi _PageFree"
PF30:
ENDIF
	jc	PFFail

	cmp	esi,offset32 HeapHandStr
	jnz	short PFOkHp
	testmem PFflags,PageFrmHeap
IFDEF DEBUG
	jnz	short PF35
	debug_out "_PageFree Invalid Heap handle Free"
PF35:
ENDIF
	jz	PFFail
PFOkHp:

	mov	edi,[esi.HandFTEPtr]
	mov	ecx,[esi.HandSize4k]

	call	AddToFreeList

    ;
    ; Unlink the handle from its appropriate handle chain
    ;
	mov	edi,PFhMem
	mov	eax,[edi.HandListBlink]
	inc	eax				; Head of chain?
	jz	short PFUnlinkHd		; Yes, special case
	dec	eax
	mov	edx,[edi.HandListFlink]
	mov	[eax.HandListFlink],edx
	inc	edx
	jz	short PFUnlinkDn
	dec	edx
	mov	[edx.HandListBlink],eax
	jmp	short PFUnlinkDn

PFUnlinkHd:
	mov	ebx,[edi.HandVMHand]
	or	ebx,ebx
	jnz	short PFUnHdVM
	mov	ebx,offset32 Sys_Handle_List
	jmp	short PFUnNwHd

PFUnHdVM:
	testmem PFflags,PageFrmInst
	jnz	short PFSkpChk
	Assert_VM_handle ebx
PFSkpChk:
	lea	ebx,[ebx.CB_MMGR_HandHd]
PFUnNwHd:
IFDEF DEBUG
	cmp	[ebx],edi
	jz	short PF40
	debug_out "Handle list back link -1 but page not head _PageFree"
PF40:
ENDIF
	mov	eax,[edi.HandListFlink]
	mov	[ebx],eax
	inc	eax
	jz	short PFUnlinkDn
	dec	eax
IFDEF DEBUG
	cmp	[eax.HandListBlink],edi
	jz	short PF50
	debug_out "Handle list bad _PageFree"
PF50:
ENDIF
	mov	[eax.HandListBlink],0FFFFFFFFh
PFUnlinkDn:
    ;
    ; Free the handle header structure on the heap if appropriate
    ;
	cmp	edi,offset32 VM1CBHandStr
IFDEF DEBUG
	jnz	short PF60
	debug_out "Odd case, _PageFree of Sys VM CB handle"
PF60:
ENDIF
	jz	short PFOk

	mov	[edi.HandVMHand],0FFFFFFFFh	; Mark heap handle as free
	cmp	edi,offset32 HeapHandStr
	jz	short PFOk
PFFreeHand:
	VMMCall _HeapFree,<edi,0>
PFOk:
IFDEF DEBUG
	Extrn	Validate_Free_List:near
	call	Validate_Free_List
ENDIF
	xor	eax,eax
	dec	eax
PFDone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short PFSkipCritL	; No

	VMMCall End_Critical_Section

PFSkipCritL:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

PFFail:
	xor	eax,eax
	jmp	short PFDone

EndProc   _PageFree


;
; _GetSetPageOutCount(NewValue,flags)
;
;  get set page out count value
;
;

BeginProc _GetSetPageOutCount, SERVICE

	enter	0,0

GSPOCSetVal  equ   dword ptr [ebp+8]
GSPOCflags   equ   dword ptr [ebp+12]

;;;;	    push    esi
;;;;	    push    edi
;;;;	    push    ebx

IFDEF DEBUG
	call	SchedPageOut
ENDIF
IFDEF DEBUG
	testmem GSPOCflags,NOT(GSPOC_F_Get)
	jz	short GSPOC10
	debug_out "Bad flags _GetSetPageOutCount"
GSPOC10:
ENDIF

	mov	eax,[ADPOutCntVal]
	testmem GSPOCflags,GSPOC_F_Get
	jnz	short GSPOCDone
	mov	eax,GSPOCSetVal
	mov	[ADPOutCntVal],eax
	not	eax
GSPOCDone:
;;;;	    pop     ebx
;;;;	    pop     edi
;;;;	    pop     esi
	leave
	ret

EndProc _GetSetPageOutCount


;
; AddToFreeList
;
;  Free up part of a handle
;
; ENTRY:
;	ESI = Handle whose pages are being freed
;	EDI -> PageFTE which is the start of the handle chain (may not be the
;	       start of the handle)
;	ECX = Count of PFTs to free starting at EDI
; EXIT:
;	Free_Count adjusted
;	Unlock_Count adjusted
;	Pager informed
;	PTEs for region zeroed
;	Linear address of freed region added to free Sentinel list
; NOTE:
;	Tail and Head Bits are NOT adjusted except for tail bit at current
;	handle end (which is freed), and possibly head if EDI is first FTE
;	of handle (whole handle is being freed).
; USES:
;	ALL but EBP, segs
;
BeginProc AddToFreeList

	push	edi		; Save pointer to First FTE

    ;
    ; First check out handle and compute count of linear pages being freed
    ;
	mov	ebx,edi
	or	ecx,ecx
IFDEF DEBUG
	jnz	short AFL01
	debug_out "Zero count AddToFreeList"
AFL01:
ENDIF
	jz	AFLDone
IFDEF DEBUG
	Assert_PFT_Entry ebx
	jnc	short AFL10
AFL05:
	debug_out "AddToFreeList messed up handle #esi at #ebx"
AFL10:
	testmem [ebx.FTEFlags],(PageFree)
	jnz	short AFL05
AFL20:
ENDIF
	mov	edx,edi

	PageFTEtoLmap edx		; edx is lin addr
					; esi is handle
					; ecx is count of pages being freed
	movzx	eax,[edi.FTEFlags]
	test	al,PageBeenDrty
	jz	short AFLNotDrt
	or	eax,PS_Ever_Dirty_Mask
AFLNotDrt:
	and	eax,PS_Fixed_Page_Mask + PS_Zero_Init_Mask + PS_First_Page_In_Mask + PS_Ever_Dirty_Mask

	cmp	[PagerType],1
	jbe	short SkipVXDCall6	; Carry clear if jump

	VXDCall PageSwap_Destroy

SkipVXDCall6:
	mov	esi,edi

	PageFTEtoPTEmap edi

AFLFreeLp:
	xor	eax,eax
	cld
	stosd				; Free PTE
	push	ecx
	mov	edi,esi
	call	LRUUnlinkFTE
	mov	ecx,PageFree SHL 16
	xchg	ecx,dword ptr [esi.FTELockCnt]
.erre	FTEFlags EQ (FTELockCnt+2)
.erre	FTEHiLnkNibs EQ (FTEFlags+1)
.erre	(SIZE FTELockCnt) EQ 2
.erre	(SIZE FTEHiLnkNibs) EQ 1
	testreg ecx,<(PageFixedPg SHL 16)>
	jnz	short AFLNoLnks
	xor	edx,edx
	xchg	edx,[esi.FTEV86MapList]
AFLUnlkLp:
	or	edx,edx
	jz	short AFLNoLnks
	xor	eax,eax
	xchg	eax,dword ptr [edx]
	mov	edx,eax
	jmp	short AFLUnlkLp

AFLNoLnks:
	xor	eax,eax
	xchg	eax,[esi.FTEPhysEntry]
	mov	edx,ecx
	movzx	edx,dx			; edx is lock count
	testreg eax,P_PRES		; Phys entry?
IFDEF DEBUG
	jnz	short AFL30
	or	edx,edx 		; Non-pres page should have 0 lock cnt
	jz	short AFL30
	debug_out "Not Present page #esi has lock cnt #edx AddToFreeList"
AFL30:
	testreg eax,P_PRES		; re-test we zapped Zero
ENDIF
	jz	short AFLNoPhys

IFDEF DEBUG
	push	eax
	shr	eax,12
	shl	eax,2
	add	eax,[PhysToFTEMapPtr]
	cmp	[eax],esi
	jz	short AFL40
	debug_out "Phys page back link != FTE ptr AddToFreeList"
AFL40:
	pop	eax
ENDIF
    ;
    ; The EDX arg to PutOnFreeSort == 0 if page is locked
    ;				   != 0 if page is not locked
    ; Ours is backwards, fix it
    ;
	or	edx,edx 		; was it Locked?
	jz	short AFLSkpx		; No do inc
	xor	edx,edx 		; Yes, set EDX = -1 and inc to 0
	dec	edx
AFLSkpx:
	inc	edx

	xchg	edi,eax 		; Phys addr in EDI for PutOnFreeSort
	call	PutOnFreeSort
	xchg	edi,eax 		; Get back EDI PT pointer
AFLNoPhys:
	mov	eax,dword ptr [esp+4]	; Recover pointer to Sentinel (first FTE)
	cmp	eax,esi 		; Just finished first FTE of Sentinel?
	jz	short SetTheSent	; Yes
	inc	[eax.FTEFreeSize]	; One more page in the Sentinel
SentContinue:
IFDEF DEBUG
	call	Debug_UpdateFTEDisp0
ENDIF
	add	esi,SIZE PageFTE
	pop	ecx
	dec	ecx
	jnz	AFLFreeLp
	mov	eax,cr3 		; Flush the TLB and make the pages
	mov	cr3,eax 		;  disappear
AFLDone:
	pop	edi			; Recover FTE pointer to new Sentinel
	call	AddFreeSent
	ret

SetTheSent:
	setflag [esi.FTEFlags],PageFreeSent
    ;
    ; NOTE that FTEFreePrev, FTEFreeNext, and FTEFreeSize were all set to ZERO
    ;	in the above code. Only the FTEFlags have something non-zero in them.
    ;
	inc	[esi.FTEFreeSize]	; first page in the Sentinel
	jmp	short SentContinue


EndProc AddToFreeList

;
; AddFreeSent
;
;  Coalesce adjacent free Sentinels to new one just created
;
; ENTRY:
;	EDI -> PageFTE which is the start FTE of the new Sentinel
;	       [edi.FTEFreeSize] indicates the size of the new Sentinel
;	       [edi.FTEFlags] already set up for Sentinel as are all
;			FTE flags of the Sentinel
;
; EXIT:
;	new free region added to free Sentinel list
; USES:
;	ALL but EBP, segs
;
BeginProc AddFreeSent

	cmp	edi,[PageLMapFTEBase]
	jb	UndoSent
	mov	ebx,[FreeSentHead]
	mov	esi,[FreeSentTail]
	inc	ebx
	jz	FirstSent
	dec	ebx
	cmp	edi,ebx
	jb	NewSentHead
	cmp	edi,esi
	ja	NewSentTail
LookInsertPt:
	movzx	esi,[ebx.FTEFreeNext]
IFDEF DEBUG
	or	esi,esi
	jne	short AFSD60
	debug_out "Insertion point look failed AddFreeSent"
AFSD60:
ENDIF

	PageFTEIndextoSz esi

	add	esi,ebx
	cmp	edi,esi
	jbe	short FoundInsertPnt
	mov	ebx,esi
	jmp	short LookInsertPt

FoundInsertPnt:
IFDEF DEBUG
	jb	short AFSD80
	debug_out "Anomaly 6 AddFreeSent"
AFSD80:
	cmp	edi,ebx
	ja	short AFSD70
	debug_out "Anomaly 5 AddFreeSent"
AFSD70:
ENDIF
IFDEF NOISY
	trace_out "Inserting #ebx -> #edi -> #esi"
ENDIF
	mov	eax,edi
	sub	eax,ebx

	SztoPageFTEIndex eax
IFDEF DEBUG
	testreg eax,0FFFF0000h
	jz	short AFSD90
	debug_out "Count overflow 3 AddFreeSent"
AFSD90:
ENDIF
	mov	[edi.FTEFreePrev],ax
	mov	[ebx.FTEFreeNext],ax
	mov	eax,esi
	sub	eax,edi

	SztoPageFTEIndex eax
IFDEF DEBUG
	testreg eax,0FFFF0000h
	jz	short AFSD100
	debug_out "Count overflow 4 AddFreeSent"
AFSD100:
ENDIF
	mov	[edi.FTEFreeNext],ax
	mov	[esi.FTEFreePrev],ax
CheckCoalFollow:
	or	esi,esi
	jz	short CheckCoalPrev
	mov	ax,[edi.FTEFreeNext]
	cmp	ax,[edi.FTEFreeSize]
IFDEF DEBUG
	jae	short AFSD50
	debug_out "Anomaly 4 AddFreeSent"
AFSD50:
ENDIF
	jne	short CheckCoalPrev
CoalFollow:
IFDEF NOISY
	trace_out "Coal Follow #edi + #esi -> #edi"
ENDIF
	mov	ax,[esi.FTEFreeSize]
	add	[edi.FTEFreeSize],ax
	mov	ax,[esi.FTEFreeNext]
	or	ax,ax
	jz	short SetLast
	add	ax,[edi.FTEFreeNext]
	push	esi
	mov	esi,eax

	PageFTEIndextoSz esi

	add	esi,edi
	mov	[esi.FTEFreePrev],ax
	pop	esi
SetLast:
	mov	[edi.FTEFreeNext],ax
	clrflag [esi.FTEFlags], PageFreeSent
	cmp	esi,[FreeSentTail]
	jne	short NotNewTail1
	mov	[FreeSentTail],edi
NotNewTail1:
	xor	eax,eax
	mov	[esi.FTEPhysEntry],eax
	mov	[esi.FTELockCnt],ax
IFDEF DEBUG
	call	Debug_UpdateFTEDisp
ENDIF
CheckCoalPrev:
	or	ebx,ebx
	jz	short AFSDone
	mov	ax,[ebx.FTEFreeNext]
	cmp	ax,[ebx.FTEFreeSize]
IFDEF DEBUG
	jae	short AFSD40
	debug_out "Anomaly 3 AddFreeSent"
AFSD40:
ENDIF
	jne	short AFSDone
CoalPrev:
IFDEF NOISY
	trace_out "Coal Prev #ebx + #edi -> #ebx"
ENDIF
	mov	ax,[edi.FTEFreeSize]
	add	[ebx.FTEFreeSize],ax
	mov	ax,[edi.FTEFreeNext]
	or	ax,ax
	jz	short SetLast2
	add	ax,[ebx.FTEFreeNext]
	mov	esi,eax

	PageFTEIndextoSz esi

	add	esi,ebx
	mov	[esi.FTEFreePrev],ax
SetLast2:
	mov	[ebx.FTEFreeNext],ax
	clrflag [edi.FTEFlags], PageFreeSent
	cmp	edi,[FreeSentTail]
	jne	short NotNewTail2
	mov	[FreeSentTail],ebx
NotNewTail2:
	xor	eax,eax
	mov	[edi.FTEPhysEntry],eax
	mov	[edi.FTELockCnt],ax
IFDEF DEBUG
	push	esi
	mov	esi,edi
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
AFSDone:
IFDEF SENTPARANOID
	extrn	Validate_FreeSents:near
	call	Validate_FreeSents
ENDIF
	ret

NewSentHead:
IFDEF NOISY
	trace_out "Adding #edi as new sent head"
ENDIF
	mov	esi,[FreeSentHead]
	xor	ebx,ebx
	mov	[FreeSentHead],edi
	mov	eax,esi
	sub	eax,edi

	SztoPageFTEIndex eax
IFDEF DEBUG
	testreg eax,0FFFF0000h
	jz	short AFSD20
	debug_out "Count overflow 1 AddFreeSent"
AFSD20:
ENDIF

	mov	[edi.FTEFreeNext],ax
	mov	[edi.FTEFreePrev],0
	mov	[esi.FTEFreePrev],ax
	cmp	ax,[edi.FTEFreeSize]
	je	CoalFollow
IFDEF DEBUG
	ja	short AFSDone
	debug_out "Anomaly 1 AddFreeSent"
ENDIF
	jmp	AFSDone

NewSentTail:
IFDEF NOISY
	trace_out "Adding #edi as new sent tail"
ENDIF
	mov	ebx,[FreeSentTail]
	xor	esi,esi
	mov	eax,edi
	sub	eax,ebx

	SztoPageFTEIndex eax
IFDEF DEBUG
	testreg eax,0FFFF0000h
	jz	short AFSD30
	debug_out "Count overflow 2 AddFreeSent"
AFSD30:
ENDIF

	mov	[edi.FTEFreeNext],0
	mov	[edi.FTEFreePrev],ax
	mov	[ebx.FTEFreeNext],ax
	cmp	ax,[ebx.FTEFreeSize]
	je	CoalPrev
	mov	[FreeSentTail],edi
IFDEF DEBUG
	ja	AFSDone
	debug_out "Anomaly 2 AddFreeSent"
ENDIF
	jmp	AFSDone

FirstSent:
IFDEF DEBUG
	cmp	[FreeSentTail],0FFFFFFFFh
	je	short AFSD10
	debug_out "FreeSentHead == -1 != FreeSentTail AddFreeSent"
AFSD10:
ENDIF
IFDEF NOISY
	trace_out "Adding #edi as first sent to null list"
ENDIF
	mov	[edi.FTEFreePrev],0
	mov	[edi.FTEFreeNext],0
	mov	[FreeSentHead],edi
	mov	[FreeSentTail],edi
	jmp	AFSDone

UndoSent:
IFDEF DEBUG
	movzx	eax,[edi.FTEFreeSize]

	PageFTEIndextoSz eax

	add	eax,edi
	cmp	eax,[PageLMapFTEBase]
	jb	short AFSD200
	debug_out "Free Sent #edi spans PageLMapFTEBase AddFreeSent"
AFSD200:
ENDIF
	xor	eax,eax
	mov	[edi.FTEPhysEntry],eax
	mov	[edi.FTELockCnt],ax
	clrflag [edi.FTEFlags], PageFreeSent
IFDEF DEBUG
	push	esi
	mov	esi,edi
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
	jmp	AFSDone

EndProc AddFreeSent

;
; HandleZeroInit
;
;  Zero initialize part of a handle
;
; ENTRY:
;	ECX is number of pages to skip from start of handle to part to zero
;	EDX is indicates end of region to zero, to zero to end of handle
;		EDX = Size of ESI handle
;	ESI points to start of handle
; EXIT:
;	None
; USES:
;	all but esi,edi,ebp
;
BeginProc HandleZeroInit

	push	edi
	push	esi

	mov	esi,[esi.HandFTEPtr]

IFDEF DEBUG
	cmp	ecx,edx
	jb	short HZ10
	debug_out "HandleZeroInit bad counts, skip = #ecx, size = #edx"
HZ10:
ENDIF

	sub	edx,ecx 	; Number of pages to do

	PageFTEIndextoSz ecx

	add	esi,ecx

IFDEF DEBUG
	Assert_PFT_Entry esi
	jnc	short HZ20
	debug_out "HandleZeroInit messed up handle or count, entry #esi"
HZ20:
ENDIF

	mov	ecx,edx 	; Number of pages to do
HzPgZlp:
	setflag [esi.FTEFlags], PageZrSwpIn
	testmem [esi.FTEPhysEntry],(P_PRES)
	jz	short HzSkpZr
	clrflag [esi.FTEFlags], PageZrSwpIn
	mov	edi,esi

	PageFTEtoLmap edi

	push	ecx
	xor	eax,eax
	mov	ecx,P_SIZE/4	; Dwords in a page
	cld
	rep	stosd
	pop	ecx
HzSkpZr:
	add	esi,SIZE PageFTE

IFDEF DEBUG
	Assert_PFT_Entry esi
	jnc	short HZ40
HZ35:
	debug_out "HandleZeroInit messed up handle or count, entry #esi"
HZ40:
ENDIF
	dec	ecx
	jnz	HzPgZlp 	; Too far for LOOP instruction
HZRet:
	pop	esi
	pop	edi
	ret

EndProc HandleZeroInit

;
; PageRoomLinear
;
;  Is there room for a linear mapping of non-heap handle?
;
; ENTRY:
;	ECX is number of pages we're looking for
;	EAX == 0 if this is a normal "find me a region" call
;	EAX != 0 if this is a special "get this region" call
;	    EBX -> Start of Requested Region. This is used by PageReAllocate
;		   to perform "Grow after current handle" alloc
; EXIT:
;	Carry Set
;	    No room for map
;	Carry Clear
;	    ESI -> PageFTE for map
;		There are entry ecx PageFree FTEs starting here
;		THIS REGION HAS BEEN REMOVED FROM THE FREE Sentinel LIST.
;		If this region is not used it must be returned to the free
;		Sentinel list!!!
; USES:
;	all but eax,ecx,edi,ebp
;
BeginProc PageRoomLinear
	enter	0,0

	push	edi
	push	eax

PRLTypeFlg	equ	dword ptr [ebp-8]

IFDEF SENTPARANOID
	extrn	Validate_FreeSents:near
	call	Validate_FreeSents
ENDIF
	cmp	PRLTypeFlg,0
	jz	short PRLookSent
	testmem [ebx.FTEFlags],PageFreeSent
	stc			; Assume failure
	jz	PRLDone 	; Failure, carry set if jump
	jmp	short PRLCheckCount

PRLookSent:
	mov	ebx,[FreeSentHead]
	inc	ebx
	stc			; Assume empty Sentinel list
	jz	PRLDone 	; Empty Sentinel List, Carry Set if jump
	dec	ebx
PRLCheckCount:
	testreg ecx,0FFFF0000h
	stc
IFDEF DEBUG
	jz	short PRLD10
	debug_out "Requested count #ecx > FFFFh PageRoomLinear"
PRLD10:
ENDIF
	jnz	PRLDone 	; impossibly huge count, carry set if jump
PRLLp:
	cmp	cx,[ebx.FTEFreeSize]
	ja	PRLNextSent
	je	short PRLTakeWholeSent
	mov	esi,ecx

	PageFTEIndextoSz esi

	add	esi,ebx 	; ESI -> new Sentinel to create
	movzx	edx,[ebx.FTEFreeNext]

	PageFTEIndextoSz edx

	add	edx,ebx 	; EDX -> old next Sentinel (== ebx if ebx last)
	setflag [esi.FTEFlags],PageFreeSent
	movzx	eax,[ebx.FTEFreeSize]
	sub	eax,ecx
	mov	[esi.FTEFreeSize],ax
	mov	[ebx.FTEFreeSize],cx
	mov	[ebx.FTEFreeNext],cx
	mov	[esi.FTEFreePrev],cx
	cmp	edx,ebx
	jne	short NotNewLast
	mov	[esi.FTEFreeNext],0
	mov	[FreeSentTail],esi
	jmp	short PRLTakeWholeSent

NotNewLast:
	mov	eax,edx
	sub	eax,esi

	SztoPageFTEIndex eax

	mov	[esi.FTEFreeNext],ax
	mov	[edx.FTEFreePrev],ax
PRLTakeWholeSent:
	clrflag [ebx.FTEFlags], PageFreeSent
	movzx	eax,[ebx.FTEFreeNext]
	movzx	edx,[ebx.FTEFreePrev]

	PageFTEIndextoSz eax
	PageFTEIndextoSz edx

	add	eax,ebx
	sub	edx,ebx
	neg	edx
    ;
    ; edx -> Sentinel before ebx (== ebx if ebx is first Sentinel)
    ; eax -> Sentinel after ebx (== ebx if ebx is last Sentinel)
    ;
	cmp	edx,ebx
	jne	short PRLNotNewFirst
	cmp	eax,ebx
	je	short PRLNoSents
	mov	[FreeSentHead],eax
	mov	[eax.FTEFreePrev],0
	jmp	short PRLClearItOff

PRLNoSents:
	xor	eax,eax
	dec	eax
	mov	[FreeSentHead],eax
	mov	[FreeSentTail],eax
	jmp	short PRLClearItOff

PRLNotNewFirst:
	cmp	eax,ebx
	jne	short PRLNotNewEnd
	mov	[FreeSentTail],edx
	mov	[edx.FTEFreeNext],0
	jmp	short PRLClearItOff

PRLNotNewEnd:
    ;
    ; Link ebx out of Sentinel chain
    ;
	mov	esi,eax
	sub	esi,edx

	SztoPageFTEIndex esi
IFDEF DEBUG
	testreg esi,0FFFF0000h
	jz	short PRLD20
	debug_out "Count overflow PageRoomLinear"
PRLD20:
ENDIF

	mov	[edx.FTEFreeNext],si
	mov	[eax.FTEFreePrev],si
PRLClearItOff:
	xor	eax,eax
	mov	[ebx.FTEPhysEntry],eax
	mov	[ebx.FTELockCnt],ax
	mov	esi,ebx
IFDEF DEBUG
	call	Debug_UpdateFTEDisp
ENDIF
	clc
PRLDone:
	pop	eax
	pop	edi
	leave
	ret

PRLNextSent:
	cmp	PRLTypeFlg,0
	stc
	jnz	short PRLDone
	movzx	edx,[ebx.FTEFreeNext]
	or	edx,edx
	stc
	jz	short PRLDone

	PageFTEIndextoSz edx

	add	ebx,edx
	jmp	PRLLp

EndProc PageRoomLinear

;
;
; Alloc_Demand_Page - Get a free phys page
;
; ENTRY:
;	esi -> FTE getting free page for (need this so we can skip it on
;					  page out search)
;	eax = flags, PageLocked + PageFixed indicate if page will be locked
;
; EXIT:
;	Carry clear:
;	    EAX = Physical address for page
;	    PAGE IS NOT ON FREE LIST
;	    Unlock_Count adjusted if page is getting locked (based on entry eax)
;	    NOTE THAT FTELockCnt is NOT changed though, up to caller...
;	    NOTE THAT INPUT ESI FTEFlags NOT FIDDLED WITH EXCEPT FOR
;		PageFirstIn, PageZeroInit, UP TO CALLER TO
;		SET OTHER FLAGS APPROPRIATELY
;	    NOTE THAT MMGR_BusyFTE IS SET TO ESI FTE, CALLER MUST RESET THIS
;		AFTER FTELockCnt AND OTHER FTEFlags ARE SET PROPERLY
;	    PageFirstIn is reset
;	    PageZeroInit is reset and memory zeroed if it was set
;	    [ESI.FTEPhysEntry] set
;	    [PhysToFTEMapPtr][(eax>>12)*4] = entry esi
;	    Page made present in linear map for ESI
;	    If page is not locked ESI FTE put on LRU list at MRU position
;	Carry Set:
;	    Could not get page
;	    MMGR_BusyFTE not set in this case
;
; USES:
;	EAX,FLAGS
;
BeginProc Alloc_Demand_Page, High_Freq, PUBLIC

	enter	12,0

	push	eax
	pushfd
	push	esi

IFDEF DEBUG
ADPRetAddr	EQU dword ptr [ebp+4]
ENDIF

ADPRentCnt	EQU dword ptr [ebp-4]
ADPFlags	EQU dword ptr [ebp-8]
ADPOutCnt	EQU dword ptr [ebp-12]

ADPEntryFlags	EQU dword ptr [ebp-16]
ADPEntryEFlgs	EQU dword ptr [ebp-20]
ADPFTEGet	EQU dword ptr [ebp-24]

ADPLowPageAllo	    EQU     00000000000000000000000000000001B
ADPLowPageAlloBit   EQU     0

	push	edi
	push	edx
	push	ecx
	push	ebx

	clrflag ADPEntryEFlgs, CF_Mask
	xor	eax,eax
	mov	ADPRentCnt,eax
	mov	ADPFlags,eax
	mov	eax,[ADPOutCntVal]
	mov	ADPOutCnt,eax
	cmp	[MMGR_InitComplete],0	; Call?
	jz	DEBFAR ADPSkipCalla	; No

	VMMCall Get_VMM_Reenter_Count

	mov	ADPRentCnt,ecx
	jecxz	ADPSkipCallaP

	VMMCall Begin_Reentrant_Execution

ADPSkipCallaP:
IFDEF DEBUG
	push	ebx
	push	ecx
	VMMCall Get_Crit_Section_Status
	or	ecx,ecx
	jnz	short ADPChkOwn
	debug_out "Critical section unowned!!!! Alloc_Demand_Page"
ADPChkOwn:
	push	ebx
	VMMCall Get_Cur_VM_Handle
	cmp	ebx,dword ptr [esp]
	pop	ebx
	je	short ADPOwnOK
	debug_out "Critical section not owned by cur VM Alloc_Demand_Page"
ADPOwnOK:
	pop	ecx
	pop	ebx
	inc	[ADP_Reenter]
	jz	SHORT OkieDokie
	Debug_Out "Alloc Demand Page was reentered in the current VM"
OkieDokie:
ENDIF

ADPSkipCalla:

IFDEF DEBUG
	cmp	[MMGR_BusyFTE],0
	je	short ADP35
	debug_out "FTE already marked busy Alloc_Demand_Page IN"
ADP35:
ELSE
ENDIF
	mov	[MMGR_BusyFTE],esi

IFDEF DEBUG
	Assert_PFT_Entry esi
	jnc	short ADP00001
	debug_out "#esi != FTE entry Alloc_Demand_Page 1"
ADP00001:
ENDIF
	testmem ADPEntryFlags,(PageLocked+PageFixed)
	jz	short ADPChkFree
	mov	eax,[Unlock_Count]
	sub	eax,MMGR_UNLOCK_RESERVE+1
IFDEF DEBUG
	jae	short ADP20
	trace_out "Alloc_Demand_Page failure below unlock reserve count"
ADP20:
ENDIF
	jb	ADPFailChkLow
;
; The basic strategy here is to select the best candidate which is the head
;   of the LRU list. Hopefully the LRU sweep will have kept this up to date
;   for us. As a hedge, we will take one last look at the accessed bits on the
;   LRU list.
;
; If(Free page available)
;	Select free page
; else if (LRU list not nul)
;	While head of LRU list is P_ACC
;	    ReLink LRU head to MRU, new head
;	Select head of LRU list
; else
;	No candidates
;
ADPChkFree:
IFDEF DEBUG
	push	eax
	mov	eax,[Free_Count]
	sub	eax,[Free_Hold_Count]
	jnc	short ADP11
	xor	eax,eax
ADP11:
	cmp	eax,1
	pop	eax
ELSE
	cmp	[Free_Count],1
ENDIF
	jb	short ADPCheckBestCand
ADPTakeFree:
    ;
    ; Check for free_count dip below LRULowWater, turn on LRU sweeper
    ;	if not already on.
    ;
	cmp	[LRUCurInterval],0	; Sweeper off?
	jne	short ADPFpgNoLRU	; No
	mov	edx,[Free_Count]
IFDEF DEBUG
	sub	edx,[Free_Hold_Count]
ENDIF
	dec	edx			; What free count WILL be
	cmp	edx,[LRULowWater]	; At low water?
	ja	short ADPFpgNoLRU	; No
	pushad

	VMMCall Get_Last_Updated_System_Time

	mov	[LRULastPageOut],eax	; ReSet decay count
	mov	edx,[LRULoInterval]	; Set LOW rate
	mov	[LRUCurInterval],edx

	call	MMGR_LRU_Sweeper

	popad
ADPFpgNoLRU:
    ;
    ; Say page will not be locked. This may not be true, but we DO NOT
    ;	want Get_Free_Page to dork with the Unlock_Count now, we'll
    ;	do it later after the Page_In works.
    ;
	xor	edx,edx
	inc	edx
	call	Get_Free_Page
IFDEF DEBUG
	jnc	short ADPD300
	debug_out "Unexpected failure of Get_Free_Page in Alloc_Demand_Page"
ADPD300:
ENDIF
	jc	ADPFailChkLow
	jmp	ADPGotPgNoCnt

ADPCheckBestCand:
	mov	edi,[FTELRUFirst]
	or	edi,edi
	jz	ADPNoCand
IFDEF DEBUG
	Assert_PFT_Entry edi
	jnc	short ADPD40
	debug_out "Non 0 FTELRUFirst bad FTE Alloc_Demand_Page"
ADPD40:
	testmem [edi.FTEFlags],(PageFree+PageFixedPg)
	jnz	short ADPD49
	testmem [edi.FTEPhysEntry],(P_PRES)
	jz	short ADPD49
	cmp	[edi.FTELockCnt],0
	je	short ADPD50
ADPD49:
	debug_out "FTELRUFirst is not pageable Alloc_Demand_Page"
ADPD50:
ENDIF
    ;
    ; edi is page candidate. Not removed from LRU list.
    ;
    ; Must now scan V86 PT links for this FTE to update P_DIRTY and P_ACC
    ;	bits from low VM land.
    ;
	mov	ebx,edi

	PageFTEtoPTEmap ebx

	xor	eax,eax
	inc	eax			; Do not Flush TLB
	call	TransferV86PageBits
    ;
    ; If this page is P_ACC, reset P_ACC and move it to MRU position and
    ;	try again. Do not need to flush TLB, we'll do that in a bit.
    ;
	btr	byte ptr [ebx],P_ACCBit
	jnc	short ADPTakeThisOne	; Wasn't P_ACC, he is good guy to take

	call	LRUFTEMru		; Move it to MRU position

	jmp	ADPCheckBestCand

ADPTakeThisOne:
	xor	eax,eax
	inc	eax			; Do not Flush TLB
	call	MakeV86MapsRELOCK

	call	LRUUnlinkFTE		; Take off LRU list

	mov	edx, edi

	PageFTEtoLmap edx

	mov	eax,dword ptr [ebx]
	and	eax,PS_Dirty_Mask
	jz	short NotDirtyPg
	or	[edi.FTEFlags],PageBeenDrty
NotDirtyPg:
	testmem [edi.FTEFlags],PageBeenDrty
	jz	short ADPTakeIt2
	or	eax,PS_Ever_Dirty_Mask
ADPTakeIt2:
    ;
    ; NOTE: That if the following PageSwap_Out fails, we will have
    ;	made the pages not present in the VM(s), but it will still be present
    ;	at the high address. This is OK, the LinPageLock done as part of
    ;	_MMGR_Resume_VM will handle this properly, or the page will just
    ;	get faulted back in (fault will handle fast because page is still
    ;	present at high linear address).
    ;
    ; NOTE: That no TLB flush is needed here even if we make a page not
    ;	present because we are about to flush the TLB before doing the
    ;	Page Out.
    ;
	clrflag [edi.FTEPhysEntry], (P_PRES)
	clrflag [edi.FTEFlags], (PageFirstIn)
	clrflag [ebx], P_PRES
IFDEF DEBUG
	push	esi
	mov	esi,cr3 		; Flush the TLB and make the page
	mov	cr3,esi 		;  disappear in case pageswap screws
	mov	esi,edi 		;  up
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF
	testreg eax,PS_Ever_Dirty_Mask
	jz	ADPNeverDrty
	mov	[MMGR_BusyFTE],edi	; Replaces ESI FTE for OUT

	setflag [MMGRPgFlags],MMGRPF_PagerBusy
	push	esi
	push	ecx
	push	eax
	push	edx
	mov	eax,[edi.FTEPhysEntry]
	and	eax,0FFFFF000h		; Phys addr to eax
	mov	esi,[PhysLinearBase]
	add	esi, eax		; ESI = Linear addr for pageswap to use
	mov	ecx, eax		; ECX is phys addr we are using
	pop	edx
	pop	eax
	push	ecx			; Save phys addr being used
	cmp	[PagerType],2
	jb	short ADPSkipVXDCall8	; Carry set if jump

    ;
    ; NOTE that for this PageSwap_Out call the PS_NoXchg_Bit flag is
    ;	never set
    ;
	VXDCall PageSwap_Out

ADPSkipVXDCall8:
	pushfd				; Save carry
	clrflag [MMGRPgFlags], MMGRPF_PagerBusy
	testmem [MMGRPgFlags],MMGRPF_PSPhys  ; PageSwap supports change?
	jz	short ADPNoNewPhysOut	; No.
	and	ecx, 0FFFFF000h 	; Mask to just address bits
	cmp	ecx, dword ptr [esp+4]	; PageSwap changed phys page?
	je	short ADPNoNewPhysOut	; No.
    ;
    ; PageSwap changed the physical page to use. Fix up the FTE back link
    ;	and reset [esi.FTEPhysEntry]. Note that this actually means the
    ;	"best candidate" point has changed, but we will ignore this.
    ;
;;;;	    shr     ecx,12
;;;;	    shl     ecx,2
;;;; Combine above, low 12 bits are zero from above AND
	shr	ecx,10
	add	ecx,[PhysToFTEMapPtr]
	mov	dword ptr [ecx],edi	; Set back link
	sub	ecx,[PhysToFTEMapPtr]
;;;;	    shr     ecx,2
;;;;	    shl     ecx,12
;;;; Combine above
	shl	ecx,10			; Note that low 12 bits of ECX are 0.
	clrflag [edi.FTEPhysEntry],0FFFFF000h
	or	[edi.FTEPhysEntry],ecx
ADPNoNewPhysOut:
	popfd				; Carry from PageSwap_Out
	pop	ecx			; Phys addr (discard this)
	pop	ecx			; Loop count
	pop	esi			; Page In FTE
	mov	[MMGR_BusyFTE],esi	; Restore ESI as busy FTE
	jc	ADPSrchAgnFlshReset
    ;
    ; Check the LRU, need to set it to high rate if it isn't already there.
    ;
	VMMCall Get_Last_Updated_System_Time

	mov	[LRULastPageOut],eax	; ReSet decay base count
    ;
    ;	Note that we must check for Init_Complete here just like
    ;	MMGR_LRU_Sweeper does. See comment below about why we aren't calling
    ;	MMGR_LRU_Sweeper to turn the sweeper on. We MAY, in low mem
    ;	situations, get page faults during INIT. We don't want to turn
    ;	the LRU sweep on at this time because the PhysToFTEMap sentinels
    ;	are not set until Init_Complete.
    ;
	cmp	[MMGR_InitComplete], 0	; Past Init_Complete?
	je	short ADPNeverDrty	; No, don't turn on
	mov	eax,[LRUHiInterval]
	cmp	eax,[LRUCurInterval]	; LRU running full blast?
	je	short ADPNeverDrty	; Yes
	cmp	[LRUCurInterval],0	; LRU Off?
	je	short ADPSetHiLRU	; Yes, just turn it on.
	cmp	[LRUTimeOutHand],0	; MMGR_LRU_Sweeper in progress?
	jne	short ADPCanLRUReset	; No, cancel time out and reset
	mov	[LRUCurInterval],eax	; Yes, just change rate.
	jmp	short ADPNeverDrty

ADPCanLRUReset:
	push	esi
	xor	esi,esi
	xchg	esi,[LRUTimeOutHand]

	VMMCall Cancel_Time_out

	pop	esi
ADPSetHiLRU:
	mov	[LRUCurInterval],eax
    ;
    ; We cannot enable the sweeper here by calling MMGR_LRU_Sweeper
    ;	because the EDI FTE we are currently working on is in a half
    ;	baked state.
    ;
	push	edx
	push	esi
	xor	edx,edx
	mov	esi,offset32 MMGR_LRU_Sweeper

	VMMCall Set_Global_Time_Out

	or	esi,esi
	jnz	short ADPSetTime_OutHnd
	debug_out "Could not re-set LRU Global time out Alloc_Demand_Page"
	mov	[LRUEnabled],0
ADPSetTime_OutHnd:
	mov	[LRUTimeOutHand],esi
	pop	esi
	pop	edx
ADPNeverDrty:
	testmem [edi.FTEFlags],PageBeenDrty
	jz	short ADPNotOut
	cmp	[PagerType],2
	jb	short ADPNotOut
	setflag [edi.FTEFlags],PagePgOut
ADPNotOut:
	mov	eax,[edi.FTEPhysEntry]
	and	eax,0FFFFF000h		; Phys addr to eax
	and	[edi.FTEPhysEntry],00000FFEh
	jmp	short ADPGotPg

ADPSrchAgnFlshReset:
	debug_out "Alloc_Demand_Page FTE #edi page out failed, locking FTE"
    ;
    ; PageSwap_Out failed, make the page present again. We don't have
    ;	to reset the VM locations that have been marked PgT_RELOCK, just
    ;	the FTE at EDI and PTE at EBX. LOCK the FTE, this means it doesn't
    ;	need to go back on the LRU list
    ;
	setflag [edi.FTEPhysEntry], (P_PRES)
	setflag [ebx], (P_PRES+P_ACC)
	mov	eax,cr3 		; We fiddled some dirty and Acc bits,
	mov	cr3,eax 		;   make sure TLB is flushed
	inc	[edi.FTELockCnt]
	jmp	ADPChkFree

ADPNoCand:
IFDEF DEBUG
	push	eax
	mov	eax,[Free_Count]
	sub	eax,[Free_Hold_Count]
	jnc	short ADP12
	xor	eax,eax
ADP12:
	cmp	eax,1
	pop	eax
ELSE
	cmp	[Free_Count],1
ENDIF
	jae	ADPTakeFree
	debug_out "Alloc_Demand_Page No page out candidates"
	jmp	ADPFailChkLow

ADPGotPg:
	dec	ADPOutCnt
	jz	short ADPGotPgNoCnt
	push	edi
	mov	edi,eax
	and	edi,0FFFFF000h		; edi = phys addr for PutOnFreeSort
	xor	edx,edx
	inc	edx			; Page is not locked
	call	PutOnFreeSort
	pop	edi
	jmp	ADPCheckBestCand

ADPGotPgNoCnt:
	mov	edx,esi
	mov	edi,esi

	PageFTEtoLmap edx
	PageFTEtoPTEmap edi
IFDEF DEBUG
	testmem [esi.FTEPhysEntry],0FFFFF000h
	jz	short ADP30
	push	edx
	mov	edx,[esi.FTEPhysEntry]
	debug_out "Alloc_Demand_Page Phys #eax FTEPhysEntry = #edx"
	pop	edx
ADP30:
ENDIF
	or	eax,[esi.FTEPhysEntry]
	or	eax,P_AVAIL
	mov	[esi.FTEPhysEntry],eax
	shr	eax,12
	shl	eax,2
	add	eax,[PhysToFTEMapPtr]
	mov	dword ptr [eax],esi	; Set back link
	mov	eax, ADPEntryFlags
	and	eax,PS_Fixed_Page_Mask + PS_Zero_Init_Mask + PS_First_Page_In_Mask + PS_Ever_Dirty_Mask
	movzx	ebx,[esi.FTEFlags]
	test	bl,PageBeenDrty
	jz	short ADPNotDrt
	or	ebx,PS_Ever_Dirty_Mask
ADPNotDrt:
	and	ebx,PS_Fixed_Page_Mask + PS_Zero_Init_Mask + PS_First_Page_In_Mask + PS_Ever_Dirty_Mask
	or	eax,ebx 		; Flags for PageSwap_In
	testmem [esi.FTEFlags],PagePgOut
	jz	short ADPIsntOut	; carry clear if jump
    ;
    ; PageSwap_In is probably going to want to make some DOS calls on
    ;	this high linear address page so it is going to map it into the V86
    ;	space (probably make a LinMapIntoV86 call). We need to temporarily
    ;	fudge up the flags and the lock count to streamline things so this
    ;	works properly.
    ;
	push	dword ptr [esi.FTELockCnt]; Save TRUE flags, and lck cnt
.erre	FTEFlags EQ (FTELockCnt+2)
.erre	FTEHiLnkNibs EQ (FTEFlags+1)
.erre	(SIZE FTELockCnt) EQ 2
.erre	(SIZE FTEHiLnkNibs) EQ 1
	setflag [MMGRPgFlags],MMGRPF_PagerBusy
	inc	[esi.FTELockCnt]	; Make it locked
	push	edi			; Save PTE address
	mov	edi, [esi.FTEPhysEntry] ; Phys addr paging in
	and	edi, 0FFFFF000h
	mov	ecx, edi
	push	ecx			; Save phys addr
	add	edi, [PhysLinearBase]	; Addr where PageSwap can touch it
	cmp	[PagerType],2
	cmc				; If pager type is 0,1 carry is clear
					;   else carry is set
	jnc	short ADPSkipVXDCall7	; Carry clear on jump

	VXDCall PageSwap_In

ADPSkipVXDCall7:
	pushfd				; Save carry
	testmem [MMGRPgFlags],MMGRPF_PSPhys  ; PageSwap supports change?
	jz	short ADPNoNewPhysIn	; No.
	and	ecx, 0FFFFF000h 	; Mask to just address bits
	cmp	ecx, dword ptr [esp+4]	; PageSwap changed phys page?
	je	short ADPNoNewPhysIn	; No.
    ;
    ; PageSwap changed the physical page to use. Fix up the FTE back link
    ;	and reset [esi.FTEPhysEntry].
    ;
;;;;	    shr     ecx,12
;;;;	    shl     ecx,2
;;;; Combine above, low 12 bits are zero from above AND
	shr	ecx,10
	add	ecx,[PhysToFTEMapPtr]
	mov	dword ptr [ecx],esi	; Set back link
	sub	ecx,[PhysToFTEMapPtr]
;;;;	    shr     ecx,2
;;;;	    shl     ecx,12
;;;; Combine above
	shl	ecx,10			; Note that low 12 bits of ECX are 0.
	clrflag [esi.FTEPhysEntry],0FFFFF000h
	or	[esi.FTEPhysEntry],ecx
ADPNoNewPhysIn:
	clrflag [MMGRPgFlags], MMGRPF_PagerBusy
	popfd				; FLAGS from PageSwap_In
	pop	ecx			; discard Phys addr
	pop	edi			; PTE addr for esi FTE
	pop	dword ptr [esi.FTELockCnt]; Recover TRUE flags and lock count
ADPIsntOut:
	pushfd				; Save flags from PageSwap_In
	mov	eax, [esi.FTEPhysEntry]
	or	eax, P_ACC		; Since page just came in it is MRU
	and	eax, NOT(P_DIRTY)	; It is not dirty (page in touching
	cld
	stosd				; Set high linear PTE
	popfd				; flags from PageSwap_In
	jc	short ADPDonePutFree
	btr	[esi.FTEFlags],PageFirstInBit
	mov	eax,cr3 		; We just fiddled dirty and Acc bits
	mov	cr3,eax 		;   make sure TLB is flushed
	btr	[esi.FTEFlags],PageZrSwpInBit
	jnc	short ADPSkipZr
	mov	edi,edx
	xor	eax,eax
	mov	ecx,P_SIZE/4
	cld
	rep	stosd			; Zero init mem
ADPSkipZr:
IFDEF DEBUG
	call	Debug_UpdateFTEDisp9
ENDIF
	mov	eax,[esi.FTEPhysEntry]
	testmem ADPEntryFlags,(PageLocked+PageFixed)
	jz	short ADPNoLck
	testmem ADPFlags,ADPLowPageAllo
	jnz	short ADPNoLck
	dec	[Unlock_Count]
	jmp	short ADPNoLRU

ADPNoLck:
	mov	edi,esi
	push	eax
	call	LRULinkFTEMru
	pop	eax
ADPNoLRU:
	and	eax,0FFFFF000h	; Mask to address
ADPDone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short ADPSkipCallb	; No

IFDEF DEBUG
	dec	[ADP_Reenter]
ENDIF
ADPSkipCallb:
	cmp	ADPRentCnt,0
	jz	short ADPSkipCallbx	; No need

	VMMCall End_Reentrant_Execution

ADPSkipCallbx:
	pop	ebx
	pop	ecx
	pop	edx
	pop	edi
	pop	esi
	popfd
	jnc	short ADPLvBusy
	mov	[MMGR_BusyFTE],0
ADPLvBusy:
	leave			; NOTE that we discard entry EAX flags pushed
	ret			;	at start here.

    ;
    ; We could not page in ESI FTE. Take the phys page and put it on the free
    ;	list, fix up the ESI FTE and PTE.
    ;	ESI -> FTE
    ;	EDI-4 -> its PTE
    ;
ADPDonePutFree:
	debug_out "PageSwap_In Failed FTE #esi Alloc_Demand_Page"
	clrflag [edi-4], P_PRES
	mov	edi,[esi.FTEPhysEntry]
	and	edi,0FFFFF000h		; edi = phys addr for PutOnFreeSort
	and	[esi.FTEPhysEntry],00000FFEh
	xor	edx,edx
	inc	edx			; Page is not locked
	call	PutOnFreeSort
	mov	eax,cr3 		; Flush the TLB and make the page
	mov	cr3,eax 		;  disappear
ADPFail:
	setflag ADPEntryEFlgs,CF_Mask
	jmp	DEBFAR ADPDone

ADPFailChkLow:
	cmp	[MMGR_InitComplete],0	; Possible low SYS VM swipe?
	jnz	short ADPFail		; No
	call	Alloc_Demand_Page_Low_SYS
	jc	short ADPFail
	setflag ADPFlags,ADPLowPageAllo
	jmp	ADPGotPgNoCnt

EndProc Alloc_Demand_Page

;**
;
; PDPFTEAdvanceNext - Reset PDP guy if it is = to this FTE
;
; ENTRY:
;	EDI -> FTE
;
; EXIT:
;	None
;
; USES:
;	FLAGS,EDX,EAX
;
BeginProc PDPAdvanceNext

IFDEF DEBUG
	Assert_PFT_Entry edi
	jnc	short PAN10
	debug_out "#edi != FTE entry PDPFTEAdvanceNext"
PAN10:
ENDIF
	cmp	edi,[NextPDPCand]
	jne	DEBFAR PANDone
	mov	edx,edi

	FollowFTENextLink edx

	jc	short PANResetToHead
PANTotReset:
	mov	[NextPDPCand],edx
PANDone:
	ret

PANResetToHead:
	xor	edx,edx
	dec	edx
	cmp	edi,[FTELRUFirst]
	je	short PANTotReset
	cmp	[FTELRUFirst],0
	je	short PANTotReset
	mov	edx,[FTELRUFirst]
	jmp	short PANTotReset

EndProc PDPAdvanceNext


;**
;
; LRUUnlinkFTE - Take an FTE off the LRU chain if it is on the LRU chain
;
; ENTRY:
;	EDI -> FTE
;
; EXIT:
;	None
;
; USES:
;	FLAGS,EDX,EAX
;
BeginProc LRUUnlinkFTE, PUBLIC

IFDEF DEBUG
	Assert_PFT_Entry edi
	jnc	short LUD10
	debug_out "#edi != FTE entry LRUUnlinkFTE"
LUD10:
ENDIF
	bts	[MMGRPgFlags],MMGRPF_LRUBusyBit
IFDEF DEBUG
	jnc	short LUD15
	debug_out "LRU list is already busy LRUUnlinkFTE"
LUD15:
ENDIF
	jc	LUDDone2
    ;
    ; If unlinking PDP FTE, reset to next guy
    ;
	call	PDPAdvanceNext
    ;
    ; Special case if guy is head or tail
    ;
	cmp	edi,[FTELRULast]
	je	LUDTail
	cmp	edi,[FTELRUFirst]
	je	LUDHead
    ;
    ; Check for case of unlinking something already unlinked
    ;	(both links == 0). Also extract the links for later
    ;	list unlink.
    ;
	mov	edx,edi

	ExtractFTENextLink edx

	mov	eax,edi

	ExtractFTEPrevLink eax

	push	eax
	or	eax,edx
	pop	eax
	jz	LUDDone
    ;
    ; Link this guy out of the list.
    ;
	push	esi
	push	ebx
	mov	ebx,edi

	FollowFTENextLink ebx
IFDEF DEBUG
	jnc	short LUDD50
	debug_out "#EDI FTE isn't Last but can't extract next link LRUUnlinkFTE"
LUDD50:
ENDIF

	mov	esi,edi

	FollowFTEPrevLink esi
IFDEF DEBUG
	jnc	short LUDD60
	debug_out "#EDI FTE isn't First but can't extract prev link LRUUnlinkFTE"
LUDD60:
ENDIF
    ;
    ; Prev guy gets unlinked guy's next link as his next link
    ; Next guy gets unlinked guy's Prev link as his Prev link
    ;
	SetFTENextLink	esi,edx,dx,dl

	SetFTEPrevLink	ebx,eax,ax,al

	pop	ebx
	pop	esi
	jmp	LUDZr

LUDTail:
	mov	eax,edi

	FollowFTEPrevLink eax

	jc	DEBFAR LUDNoLRU
	mov	[FTELRULast],eax
	xor	edx,edx

	SetFTENextLink	eax,edx,dx,dl

	jmp	DEBFAR LUDZr

LUDHead:
	mov	eax,edi

	FollowFTENextLink eax

	jc	short LUDNoLRU
	mov	[FTELRUFirst],eax
	xor	edx,edx

	SetFTEPrevLink	eax,edx,dx,dl

	jmp	short LUDZr

LUDNoLRU:
	xor	eax,eax
	mov	[FTELRULast],0
	mov	[FTELRUFirst],0
LUDZr:
	xor	eax,eax
	SetFTEPrevLink	edi,eax,ax,al

	xor	eax,eax
	SetFTENextLink	edi,eax,ax,al

LUDDone:
	btr	[MMGRPgFlags],MMGRPF_LRUBusyBit
LUDDone2:
	ret

EndProc LRUUnlinkFTE

;**
;
; LRULinkFTEMru - Take an FTE not on the LRU chain and add it to the LRU chain
;		  in the MRU position
;
; ENTRY:
;	EDI -> FTE for page
;		NOTE that FTEPhysEntry must be set!!!!
;
; EXIT:
;	None
;
; USES:
;	FLAGS,EDX,EAX
;
BeginProc LRULinkFTEMru

IFDEF DEBUG
	Assert_PFT_Entry edi
	jnc	short LULD10
	debug_out "#edi != FTE entry LRULinkFTEMru"
LULD10:
ENDIF
	bts	[MMGRPgFlags],MMGRPF_LRUBusyBit
IFDEF DEBUG
	jnc	short LULD15
	debug_out "LRU list is already busy LRULinkFTEMru"
LULD15:
ENDIF
	jc	DEBFAR LULDone2
IFDEF DEBUG
	mov	eax,edi

	ExtractFTENextLink eax

	or	eax,eax
	jz	short LUL20
	debug_out "#edi FTE entry has non-zero Next Link LRULinkFTEMru"
LUL20:
	mov	eax,edi

	ExtractFTEPrevLink eax

	or	eax,eax
	jz	short LUL30
	debug_out "#edi FTE entry has non-zero Prev Link LRULinkFTEMru"
LUL30:
ENDIF
	mov	eax,[FTELRULast]
	or	eax,[FTELRUFirst]
	jz	DEBFAR LULFirst
	mov	edx,[FTELRULast]
	mov	[FTELRULast],edi
	mov	eax,[edi.FTEPhysEntry]
	shr	eax,12
IFDEF DEBUG
	testmem [edx.FTEPhysEntry],P_PRES
	jnz	short LUL35
	debug_out "Current last #EDX is not present LRULinkFTEMru"
LUL35:
	push	edx
	ExtractFTENextLink edx
	or	edx,edx
	pop	edx
	jz	short LUL40
	debug_out "Current last #EDX has non-zero next link LRULinkFTEMru"
LUL40:
ENDIF
	SetFTENextLink edx,eax,ax,al

	mov	eax,[edx.FTEPhysEntry]
	shr	eax,12

	SetFTEPrevLink edi,eax,ax,al

	jmp	short LULDone

LULFirst:
	mov	[FTELRULast],edi
	mov	[FTELRUFirst],edi
LULDone:
IFDEF DEBUG
	push	esi
	mov	esi,edi
	call	Debug_UpdateFTEDisp9
	pop	esi
ENDIF
	btr	[MMGRPgFlags],MMGRPF_LRUBusyBit
LULDone2:
	ret

EndProc LRULinkFTEMru

;**
;
; LRUFTEMru - Take an FTE on the LRU chain and move it to the MRU position
;
; ENTRY:
;	EDI -> FTE for page
;
; EXIT:
;	None
;
; USES:
;	FLAGS,EDX,EAX
;
BeginProc LRUFTEMru

IFDEF DEBUG
	Assert_PFT_Entry edi
	jnc	short LUMD10
	debug_out "#edi != FTE entry LRUFTEMru"
LUMD10:
ENDIF
    ;
    ; This routine doesn't SET the busy bit because it calls LRUUnlinkFTE
    ;	and LRULinkFTEMru to do its job.
    ;
	bt	[MMGRPgFlags],MMGRPF_LRUBusyBit
IFDEF DEBUG
	jnc	short LUMD15
	debug_out "WARNING: LRU list is already busy LRUFTEMru"
LUMD15:
ENDIF
	jc	DEBFAR LUMDone
IFDEF DEBUG
	cmp	edi,[FTELRULast]
	je	LUM20
	mov	eax,edi

	ExtractFTENextLink eax

	or	eax,eax
	jnz	short LUM20
	debug_out "#edi FTE entry has zero Next Link LRUFTEMru"
LUM20:
	cmp	edi,[FTELRUFirst]
	je	LUM30
	mov	eax,edi

	ExtractFTEPrevLink eax

	or	eax,eax
	jnz	short LUM30
	debug_out "#edi FTE entry has zero Prev Link LRUFTEMru"
LUM30:
ENDIF
	cmp	edi,[FTELRULast]	; Already last?
	je	short LUMDone		; Yes, done, NOP
    ;
    ; Call to LRUUnlinkFTE will advance PDP currency pointer to next guy
    ;	if needed
    ;
	call	LRUUnlinkFTE
	call	LRULinkFTEMru
LUMDone:
	ret

EndProc LRUFTEMru

;**
;
; LRUFTELru - Take an FTE on the LRU chain and move it to the LRU position
;
; ENTRY:
;	EDI -> FTE for page
;
; EXIT:
;	None
;
; USES:
;	FLAGS,EDX,EAX
;
BeginProc LRUFTELru

IFDEF DEBUG
	Assert_PFT_Entry edi
	jnc	short LUL2D10
	debug_out "#edi != FTE entry LRUFTELru"
LUL2D10:
ENDIF
	bts	[MMGRPgFlags],MMGRPF_LRUBusyBit
IFDEF DEBUG
	jnc	short LUL2D15
	debug_out "WARNING: LRU list is already busy LRUFTELru"
LUL2D15:
ENDIF
	jc	LUL2Done2
IFDEF DEBUG
	cmp	edi,[FTELRULast]
	je	LUL220
	mov	eax,edi

	ExtractFTENextLink eax

	or	eax,eax
	jnz	short LUL220
	debug_out "#edi FTE entry has zero Next Link LRUFTELru"
LUL220:
	cmp	edi,[FTELRUFirst]
	je	LUL230
	mov	eax,edi

	ExtractFTEPrevLink eax

	or	eax,eax
	jnz	short LUL230
	debug_out "#edi FTE entry has zero Prev Link LRUFTELru"
LUL230:
ENDIF
	cmp	edi,[FTELRUFirst]	; Already First?
	je	DEBFAR LUL2Done 	; Yes, done, NOP
	clrflag [MMGRPgFlags],MMGRPF_LRUBusy
    ;
    ; NOTE that if this FTE is the PDP currency pointer, this call
    ;	will advance the pointer to the next FTE in the LRU list.
    ;	We don't want this in this case, we want to leave the PDP
    ;	currency pointer set to this guy as he has just become a
    ;	good guy to get paged out ASAP.
    ;
	push	[NextPDPCand]
	call	LRUUnlinkFTE
	pop	[NextPDPCand]
	setflag [MMGRPgFlags],MMGRPF_LRUBusy
	mov	eax,[FTELRULast]
	or	eax,[FTELRUFirst]
	jz	DEBFAR LUL2First
	mov	edx,[FTELRUFirst]
	mov	[FTELRUFirst],edi
	mov	eax,[edi.FTEPhysEntry]
	shr	eax,12
IFDEF DEBUG
	testmem [edx.FTEPhysEntry],P_PRES
	jnz	short LUL235
	debug_out "Current first #EDX is not present LRULinkFTELru"
LUL235:
	push	edx
	ExtractFTEPrevLink edx
	or	edx,edx
	pop	edx
	jz	short LUL240
	debug_out "Current first #EDX has non-zero prev link LRULinkFTELru"
LUL240:
ENDIF
	SetFTEPrevLink edx,eax,ax,al

	mov	eax,[edx.FTEPhysEntry]
	shr	eax,12

	SetFTENextLink edi,eax,ax,al

	jmp	short LUL2Done

LUL2First:
	mov	[FTELRULast],edi
	mov	[FTELRUFirst],edi
LUL2Done:
IFDEF DEBUG
	push	esi
	mov	esi,edi
	call	Debug_UpdateFTEDisp0
	pop	esi
ENDIF
	btr	[MMGRPgFlags],MMGRPF_LRUBusyBit
LUL2Done2:
	ret

EndProc LRUFTELru

;**
;
; TransferV86PageBits - Transfer VM P_DIRTY and P_ACC bits up from
;			V86 mappings of this FTE.
;
;   NOTE that this routine DOES NOT CHANGE the ACC bit history
;	field in the FTE. It is up to the caller to do this
;	or leave it for the LRU sweeper.
;
; ENTRY:
;	EDI -> FTE for page
;	EBX -> High memory handle PTE for FTE EDI
;	EAX bit 0 set if routine is NOT to flush TLB as part of it operation
;		other bits MUST BE 0!
; EXIT:
;	LOW V86 bits transfered to PTE at [EBX] (TLB flushed if approp)
;	Bit 1 of EAX set if routine changed some bits (TLB needs flushing)
;	    This return is only interesting if bit 0 was set on input.
; USES:
;	FLAGS,EDX,EAX
;
BeginProc TransferV86PageBits, High_Freq

;
; Flags bits for EAX
;
TVPBNoFlshTLB	 EQU	 00000000000000000000000000000001B
TVPBNoFlshTLBBit EQU	 0
TVPBShFlshTLB	 EQU	 00000000000000000000000000000010B
TVPBShFlshTLBBit EQU	 1

IFDEF DEBUG
	Assert_PFT_Entry edi
	jnc	short TVPBD100
	debug_out "Entry FTE #EDI is invalid TransferV86PageBits"
TVPBD100:
	push	ebx
	mov	ebx,edi

	PageFTEtoPTEmap ebx

	cmp	ebx,dword ptr [esp]
	je	short TVPBD200
	debug_out "Entry PTE is not correct for FTE #EDI TransferV86PageBits"
TVPBD200:
	pop	ebx
	testreg eax, NOT(TVPBNoFlshTLB)
	jz	short TVPBD300
	debug_out "Improper non zero flag bits TransferV86PageBits"
TVPBD300:
ENDIF

	testmem [edi.FTEFlags],PageV86Maped
	jz	DEBFAR TVPBSkipVMScan

	enter	0,0

	push	esi
	push	ecx
	push	ebx
	push	eax			; Flags

TVPBFlags	 EQU	 dword ptr [ebp-16]

	mov	edx,ebx 		; High linear PTE for FTE EDI
	mov	eax,[edi.FTEV86MapList]
IFDEF DEBUG
	or	eax,eax
	jnz	SHORT TVPBD10
	debug_out "FTE #EDI is PageV86Maped but FTEV86MapList is 0 TransferV86PageBits"
TVPBD10:
	mov	ecx,50
ENDIF
TVPBVMScnLp:
IFDEF DEBUG
	ValidateAliasPtr eax
	jnc	short TVPBD20
	debug_out "FTEV86MapList entry #EAX for FTE #EDI is invalid TransferV86PageBits"
TVPBD20:
	push	ecx
ENDIF
	mov	ecx,eax

	AliasPtrToV86PTE ecx		; This stomps EBX to the VM handle
					;   ONLY IN DEBUG VERSION
	jc	DEBFAR TVPBVMsDoneP
	mov	ebx,dword ptr [ecx]
	testreg ebx,P_PRES
IFDEF DEBUG
	jnz	short TVPBD30
	push	eax
	mov	eax,edi
	sub	eax,[PageFTE_Base]
	shl	eax,12
	or	eax,PgT_RELOCK
	cmp	ebx,eax
	pop	eax
	je	short TVPBD29
	debug_out "Not present V86 page ent #EBX is not proper PG_RELOCK type TransferV86PageBits"
TVPBD29:
	testreg ebx,P_PRES
TVPBD30:
ENDIF
	jz	short TVPBSkipLnk
	mov	esi,ebx
	and	esi,PG_TYPE		; Isolate type for Hooked check
	and	ebx,P_ACC + P_DIRTY	; Isolate dirty and acc bits to
	jz	short TVPBSkipTran	; No bits worth transfering
    ;
    ; The following instruction will turn off P_ACC and P_DIRTY if they were
    ;	set. This is OK (including DIRTY) because we are going to transfer
    ;	the bits to the high linear address. WE NEED TO SKIP THIS PART OF THE
    ;	OPERATION IF THE PAGE IS PG_HOOKED because on hooked pages, the VxD
    ;	(VDD) will want to examine the bits so we shouldn't change them.
    ;
	cmp	esi,PgT_HOOKED		; Hooked?
	je	short TVPBSkipChng	; Yes, don't change bits in VM
	xor	dword ptr [ecx], ebx
TVPBSkipChng:
	or	dword ptr [edx], ebx
	setflag TVPBFlags, TVPBShFlshTLB ; Changed some bits, flush the TLB
TVPBSkipTran:
IFDEF DEBUG
	push	eax
	mov	ebx,dword ptr [ecx]
	and	ebx,NOT (PG_TYPE + P_ACC + P_DIRTY)
	mov	eax,[edi.FTEPhysEntry]
	and	eax,NOT (PG_TYPE + P_ACC + P_DIRTY)
	cmp	ebx,eax
	je	short TVPBD40
	debug_out "Present V86 page ent #EBX does not match FTE #EDI TransferV86PageBits"
TVPBD40:
	pop	eax
ENDIF
TVPBSkipLnk:
	mov	eax,dword ptr [eax]
	or	eax,eax
IFDEF DEBUG
	jz	short TVPBVMsDoneP
	pop	ecx
	dec	ecx
	jnz	TVPBVMScnLp
	debug_out "FTEV86MapList for FTE #EDI has > 50 links TransferV86PageBits"
	push	ecx
ELSE
	jnz	TVPBVMScnLp
ENDIF
TVPBVMsDoneP:
IFDEF DEBUG
	pop	ecx
ENDIF
TVPBVMsDone:
	testmem TVPBFlags, TVPBNoFlshTLB
	jnz	short TVPBSkipFls
	testmem TVPBFlags, TVPBShFlshTLB
	jz	short TVPBSkipFls
	mov	eax,cr3 		; Flush the TLB and make the pages
	mov	cr3,eax 		;  disappear
TVPBSkipFls:
	pop	eax			; new flags in EAX
	pop	ebx
	pop	ecx
	pop	esi
	leave
TVPBSkipVMScan:
	ret

EndProc TransferV86PageBits

;**
;
; MakeV86MapsRELOCK - Change V86 mappings of this FTE to not present PG_RELOCK
;
; ENTRY:
;	EDI -> FTE for page
;	EBX -> High memory handle PTE for FTE EDI
;	EAX low bit set if routine is NOT to flush TLB as part of it operation
;		other bits MUST BE 0!
; EXIT:
;	LOW V86 mappings of page made PG_RELOCK (TLB flushed if approp)
;	Bit 1 of EAX set if routine changed some bits (TLB needs flushing)
;	    This return is only interesting if bit 0 was set on input.
; USES:
;	FLAGS,EAX
;
BeginProc MakeV86MapsRELOCK, PUBLIC

IFDEF DEBUG
	Assert_PFT_Entry edi
	jnc	short MVMRD100
	debug_out "Entry FTE #EDI is invalid MakeV86MapsRELOCK"
MVMRD100:
	push	ebx
	mov	ebx,edi

	PageFTEtoPTEmap ebx

	cmp	ebx,dword ptr [esp]
	je	short MVMRD200
	debug_out "Entry PTE is not correct for FTE #EDI MakeV86MapsRELOCK"
MVMRD200:
	pop	ebx
	testreg eax, NOT(1)
	jz	short MVMRD300
	debug_out "Improper non zero flag bits MakeV86MapsRELOCK"
MVMRD300:
ENDIF

	testmem [edi.FTEFlags],PageV86Maped	; Mapped?
	jz	DEBFAR MVMRDone 		; Nope, done
	testmem [edi.FTEFlags],PageFixedPg	; Silly to make it RELOCK?
IFDEF DEBUG
	jz	short MVMRD305
	debug_out "Entry FTE #EDI is FIXED MakeV86MapsRELOCK"
MVMRD305:
ENDIF
	jnz	DEBFAR MVMRDone 		; Yes, done
	push	edx
	push	ecx
	push	ebx
	push	eax			; Input TLB flush flags
	mov	eax,[edi.FTEV86MapList]
IFDEF DEBUG
	or	eax,eax
	jnz	short MVMRD310
	debug_out "FTE #EDI is PageV86Maped but FTEV86MapList is 0 MakeV86MapsRELOCK"
MVMRD310:
ENDIF
	mov	edx,edi
	sub	edx,[PageFTE_Base]
	shl	edx,12
	or	edx,PgT_RELOCK		; Value to stuff in present V86 pages
MVMRScnLp:
	mov	ecx,eax

	AliasPtrToV86PTE ecx		; This stomps EBX to the VM handle
					;   ONLY IN THE DEBUG VERSION
IFDEF DEBUG
	jnc	short MVMRD20
	debug_out "FTE #EDI has bad FTEV86MapList link #ECX MakeV86MapsRELOCK"
MVMRD20:
ENDIF
	jc	short MVMRDoneP
	testmem [ecx],P_PRES
	jz	short MVMRSkipLnk
	mov	dword ptr [ecx],edx	; Change page to not present PG_RELOCK
    ;
    ; We must now check if this page is a wrap area page.
    ;	We MUST keep the PTEs for wrap pages "in sync".
    ;
	mov	ebx,eax

	AliasPtrToVMHnd
					; EBX already VM handle BUT ONLY ON
	jc	short MVMRSetTLBFl	;   DEBUG VER!!! Need again for retail
	testmem [ebx.CB_MMGR_Flags],CB_MMGR_NoWrap	; Wrap on?
	jnz	short MVMRSetTLBFl			; No
	sub	ecx,[ebx.CB_PgTable_ptr]
	cmp	ecx,WRAP_AREA_LOW_PAGE * 4		; Wrap page?
	jb	short MVMRSetWrpPg			; Yes
MVMRSetTLBFl:
	or	byte ptr [esp],00000010B ; Set flush TLB needed
MVMRSkipLnk:
	mov	eax,dword ptr [eax]
	or	eax,eax
	jnz	MVMRScnLp
MVMRDoneP:
	pop	eax
	test	al,00000001B
	jnz	short MVMRSkpFlsh
	test	al,00000010B
	jz	short MVMRSkpFlsh
	mov	edx,cr3 		; Flush the TLB and make the pages
	mov	cr3,edx 		;  disappear
MVMRSkpFlsh:
	pop	ebx
	pop	ecx
	pop	edx
MVMRDone:
	ret

MVMRSetWrpPg:
	add	ecx,[ebx.CB_PgTable_ptr]
	mov	dword ptr [ecx+(WRAP_MAX_V86_PAGE * 4)],edx
	jmp	short MVMRSetTLBFl

EndProc MakeV86MapsRELOCK

;**
;
; MMGR_LRU_Sweeper - Do the LRU P_ACC bit reset to keep ACC bits current
;
;   NOTE that the sweeper should not get turned on until after Init_Complete
;   We MAY, in low mem situations, try to start the sweeper. We don't want
;   to turn the LRU sweep on because the PhysToFTEMap sentinels are not set
;   until Init_Complete.
;
; ENTRY:
;	None
;
; EXIT:
;	None
;
; USES:
;	ALL but SEGS,EBP,ESP
;
BeginProc MMGR_LRU_Sweeper, High_Freq, PUBLIC

	xor	eax,eax
	mov	[LRUTimeOutHand],eax
	cmp	[MMGR_InitComplete], al ; Past Init_Complete?
	je	MLSTurnOff		; No, turn sweeper back off
	cmp	[LRUEnabled],al
	je	MLSDone2
	mov	ecx,[LRUCount]
	or	ecx,ecx
IFDEF DEBUG
	jnz	short MLSD10
	debug_out "LRUCount is 0 ??? MMGR_LRU_Sweeper"
MLSD10:
ENDIF
	jz	MLSDone2
	xor	edx,edx 		; Set no TLB Flush
	mov	esi, [LastLRUPhysP]
MLSSearch:
	mov	eax,dword ptr [esi]
	cmp	eax, MAX_PSBL_PHYS_PG_CNT
	jae	short MLSCheckPFT
	or	eax,eax
IFDEF DEBUG
	jz	MLSSkipD
ELSE
	jz	short MLSSkip
ENDIF
    ;
    ; Note that we will count an unused region as one "hit" in the LRU sweep.
    ;	We could adjust things to not do this, but who cares?
    ;
	shl	eax,2			; Times 4 bytes per entry in array
	sub	esi,eax
	jmp	DEBFAR MLSSkip2

MLSCheckPFT:
    ;
    ; This is Assert_PFT_Entry broken out cause we need it to be extra fast
    ;	(no debug code!)
    ;
	mov	edi,eax 		; FTE pointer to EDI for Transfer
	cmp	edi,[PageFTE_Base]
	jb	DEBFAR MLSSkip
	cmp	edi,[EndFTEs]
	jae	short MLSSkip
	cmp	edi,[MMGR_BusyFTE]
	je	short MLSSkip		; Skip busy entry
	mov	ebx,edi

	PageFTEtoPTEmap ebx		; EBX -> PTE for EDI

	xor	eax,eax
	or	al,00000001b		; Set bit 0, do not flush TLB
	push	edx			; Save flag dword
	call	TransferV86PageBits
	pop	edx			; Flag dword
	test	al,00000010B		; Did tran want TLB flush?
	jz	short MLSNoTLBF1	; No
	inc	edx			; Tran Changed bits, flush TLB
MLSNoTLBF1:
	btr	byte ptr [ebx],P_ACCBit ; Reset ACC bit, prev into carry
	jnc	short MLSNotAcc 	; Did not change the bit
	inc	edx			; Changed an ACC bit, flush TLB
					;    This does not mod carry
MLSNotAcc:
	lahf				; Save acc bit
	testmem [edi.FTEFlags],(PageFree+PageFixedPg)
	jnz	short MLSSkipUpd	; Skip uninteresting PFTs
IFDEF DEBUG
	testmem [edi.FTEPhysEntry],(P_PRES)
	jnz	short MLSD20
	debug_out "Entry #EDI with back link but it isn't present MMGR_LRU_Sweeper"
MLSD20:
ENDIF
	cmp	[edi.FTELockCnt],0
	jne	short MLSSkipUpd	; Only interested in unlocked PFTs
	sahf				; Recover acc bit
	jnc	short MLSSkipUpd	; Wasn't accessed
IFDEF DEBUG
	push	eax
ENDIF
	call	LRUFTEMru		; Move accessed to MRU pos
IFDEF DEBUG
	pop	eax
ENDIF
MLSSkipUpd:
IFDEF DEBUG
	push	esi
	mov	esi,edi
	sahf				; Recover acc bit
	jnc	short MLSUpdDec 	; Wasn't accessed
	call	Debug_UpdateFTEDisp9
	jmp	short MLSUpdDn

MLSUpdDec:
	call	Debug_UpdateFTEDispDec
MLSUpdDn:
	pop	esi
ENDIF
MLSSkip:
	sub	esi,4
MLSSkip2:
	cmp	esi,[PhysToFTEMapPtr]
	jb	MLSWrap
MLSContinue:
	dec	ecx
	jnz	MLSSearch
	mov	[LastLRUPhysP],esi
	or	edx,edx 		; Flush TLB?
	jz	short MLSDone		; No
	mov	eax,cr3
	mov	cr3,eax
MLSDone:
	mov	eax,[LRUCurInterval]
	or	eax,eax
IFDEF DEBUG
	jnz	short MLSD30
	debug_out "LRUCurInterval is 0 MMGR_LRU_Sweeper"
MLSD30:
ENDIF
	jz	short MLSNoTimeChk
    ;
    ; Check if we should "decay" the LRU sweep to the next lower rate
    ;
	VMMCall Get_Last_Updated_System_Time

	mov	ecx,eax
	sub	ecx,[LRULastPageOut]
	cmp	ecx,[LRURateTimeOut]	; Time to go to next lower rate?
	jb	short MLSNoTimeChk	; No
	mov	edx,[LRUCurInterval]
	cmp	edx,[LRUHiInterval]	; Currently at high rate?
	je	short MLSGoLow		; Yes, step down to low rate
    ;
    ; Currently at low rate, should we turn off? Not if still below
    ;	low water free list mark.
    ;
	mov	ecx,[Free_Count]
IFDEF DEBUG
	sub	ecx,[Free_Hold_Count]
	jnc	short MLS11
	xor	ecx,ecx
MLS11:
ENDIF
	cmp	ecx,[LRULowWater]
	jbe	short MLSNoTimeChk	; Still below low water, stay at low rate
MLSTurnOff:
	xor	eax,eax
	mov	[LRUCurInterval],eax
	jmp	short MLSDone2

MLSGoLow:
	mov	[LRULastPageOut],eax	; Reset decay time base
	mov	eax,[LRULoInterval]
	mov	[LRUCurInterval],eax
MLSNoTimeChk:
	mov	eax,[LRUCurInterval]
	xor	edx,edx
	mov	esi,offset32 MMGR_LRU_Sweeper

	VMMCall Set_Global_Time_Out

	or	esi,esi
	jnz	short MLSSetTime_OutHnd
	debug_out "Could not re-set LRU Global time out MMGR_LRU_Sweeper"
	mov	[LRUEnabled],0
MLSSetTime_OutHnd:
	mov	[LRUTimeOutHand],esi
MLSDone2:
	ret

IFDEF DEBUG
MLSSkipD:
	trace_out "0 entry encountered in PhysToFTEMap array MMGR_LRU_Sweeper"
	debug_out "Sentinels not set, or Sentinels corrupted"
	jmp	MLSSkip
ENDIF

MLSWrap:
	mov	esi,[SzPhysToFTE]
	dec	esi
	shl	esi,2
	add	esi,[PhysToFTEMapPtr]
	jmp	MLSContinue

EndProc MMGR_LRU_Sweeper

;
; _PageOutDirtyPages(nPages,flags)
;
;  Page out dirty paging candidates
;
;
BeginProc _PageOutDirtyPages,SERVICE

	enter	8,0

PDPnPages equ	dword ptr [ebp+8]
PDPflags  equ	dword ptr [ebp+12]

PDPRetCount	equ   dword ptr [ebp-4]
PDPThisCount	equ   dword ptr [ebp-8]

	push	esi
	push	edi
	push	ebx

	cmp	[MMGR_InitComplete],0	; Call?
	jz	short PDPSkipCrit	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

PDPSkipCrit:
IFDEF DEBUG
	call	SchedPageOut
ENDIF
    ;
    ; Init frame var
    ;
	mov	PDPRetCount,0
IFDEF DEBUG
	mov	eax, PDPflags
	test	eax, (NOT(PagePDPSetBase+PagePDPClearBase+PagePDPQueryDirty))
	jz	short PDP10
	debug_out "Bad flags _PageOutDirtyPages"
PDP10:
	and	eax, PagePDPSetBase + PagePDPClearBase
	cmp	eax, PagePDPSetBase + PagePDPClearBase
	jne	short PDP12
	debug_out "Bad flags _PageOutDirtyPages both SetBase and ClearBase set"
PDP12:
ENDIF
	testmem PDPflags, PagePDPQueryDirty
	jnz	short PDPSkipCntChk
	cmp	PDPnPages,0
IFDEF DEBUG
	jnz	short PDP15
	debug_out "nPages == 0 _PageOutDirtyPages"
PDP15:
ENDIF
	jz	PDPDone
PDPSkipCntChk:
	testmem PDPflags, PagePDPQueryDirty
	jnz	PDPCountDirty
	mov	edi, [NextPDPCand]
	inc	edi
	jz	short PDPInitBase
	dec	edi
PDPDoSetClear:
	mov	ecx,[PDPCount]
	testmem PDPflags, (PagePDPSetBase+PagePDPClearBase)
	jz	short PDPContinue
	testmem PDPflags, PagePDPSetBase
	jz	short PDPClearBase
PDPSetBase:
	mov	ecx,[Unlock_Count]
IFDEF DEBUG
	push	eax
	mov	eax,[Free_Count]
	sub	eax,[Free_Hold_Count]
	jnc	short PDP11
	xor	eax,eax
PDP11:
	sub	ecx,eax
	pop	eax
ELSE
	sub	ecx,[Free_Count]
ENDIF
	jbe	PDPDone
PDPSetCnt:
	mov	[PDPCount], ecx
	mov	edi,[FTELRUFirst]
	or	edi,edi
	jz	PDPDone
	mov	[NextPDPCand],edi
	jmp	short PDPContinue

PDPClearBase:
	xor	ecx,ecx
	dec	ecx
	jmp	short PDPSetCnt

PDPInitBase:
	mov	edi,[FTELRUFirst]
	or	edi,edi
	jz	PDPDone
	mov	[NextPDPCand],edi
	jmp	short PDPDoSetClear

PDPContinue:
	or	ecx,ecx 		; Exhausted count?
	jz	PDPDone 		; Yes done.
	inc	ecx
	jz	short PDPSetMaxCnt
	dec	ecx
	mov	esi,offset32 PDPCount
	mov	eax,[Unlock_Count]
IFDEF DEBUG
	push	ecx
	mov	ecx,[Free_Count]
	sub	ecx,[Free_Hold_Count]
	jnc	short PDP13
	xor	ecx,ecx
PDP13:
	sub	eax,ecx
	pop	ecx
ELSE
	sub	eax,[Free_Count]
ENDIF
	jbe	PDPDone
	cmp	eax,ecx
	jae	short PDPSetThisCnt
	mov	ecx,eax
	mov	[PDPCount],ecx
	jmp	short PDPSetThisCnt

PDPSetMaxCnt:
	mov	ecx,[Unlock_Count]
IFDEF DEBUG
	push	eax
	mov	eax,[Free_Count]
	sub	eax,[Free_Hold_Count]
	jnc	short PDP14
	xor	eax,eax
PDP14:
	sub	ecx,eax
	pop	eax
ELSE
	sub	ecx,[Free_Count]
ENDIF
	jbe	PDPDone
	lea	esi,PDPThisCount
PDPSetThisCnt:
	mov	PDPThisCount,ecx
PDPSrchLp:
	testmem [edi.FTEFlags],(PageFree+PageFixedPg)
	jnz	PDPSrchNxt		; Skip uninteresting PFTs
	testmem [edi.FTEPhysEntry],(P_PRES)
	jz	PDPSrchNxt		; Only interested in currently present ones
	cmp	edi,[MMGR_BusyFTE]
	je	PDPSrchNxt		; Skip uninteresting PFTs
	cmp	[edi.FTELockCnt],0
	jne	PDPSrchNxt		; Only interested in unlocked pages
	mov	ebx,edi

	PageFTEtoPTEmap ebx

IFDEF DEBUG
	testmem [ebx],P_PRES
	jnz	short PDP20
	debug_out "_PageOutDirtyPages FTE #edi present but PTE at [#ebx] is not 1"
PDP20:
ENDIF
    ;
    ; Transfer up V86 DIRTY and ACC bits
    ;
	xor	eax,eax
	or	al,00000001b		; Set bit 0, do not flush TLB
					;  We are going to unconditionaly flush
					;  the TLB when we're done
	call	TransferV86PageBits
	testmem [ebx],P_DIRTY		; Dirty?
	jz	PDPSrchNxt		; No Skip
    ;
    ; Page OUT edi. Note that we DO NOT do anything with the LRU list
    ;	here. This is because we are not really changing this pages
    ;	"candidate suitability" (except for DIRTY bit clear in PTE).
    ;	Since the PS_NoXchg_Bit is set, the pages LRU value will not
    ;	change.
    ;
	mov	edx,edi

	PageFTEtoLmap edx

	mov	eax,dword ptr [ebx]
	push	esi
	mov	esi,eax 		; Save current P_ACC
	and	esi,P_ACC
	and	eax,PS_Dirty_Mask	; Flags for Page OUT
;;	  testreg eax,P_DIRTY		;; Know it's dirty (see above)
;;	  jz	  short PDPNotDirtyPg
	setflag [edi.FTEFlags],PageBeenDrty
PDPNotDirtyPg:
;;	  testmem [edi.FTEFlags],PageBeenDrty
;;	  jz	  short PDPNotDirtyFTE	;; Know it's dirty (see above)
	or	eax,PS_Ever_Dirty_Mask
PDPNotDirtyFTE:
	cmp	[MMGR_BusyFTE],0
	jne	DEBFAR PDPSrchNxtP
	mov	[MMGR_BusyFTE],edi
	push	esi
	push	eax
	push	edx
	mov	eax,[edi.FTEPhysEntry]
	and	eax,0FFFFF000h		; Phys addr to eax
	mov	esi,[PhysLinearBase]
	add	esi, eax		; ESI = Linear addr for pageswap to use
	mov	ecx,eax 		; ECX is physical address being used
	pop	edx
	pop	eax
	cmp	[PagerType],2
	jb	short PDPSkipVXDCall1	; Carry set if jump
    ;
    ; NOTE that for this PageSwap_Out call the PS_NoXchg_Bit flag is
    ;	ALWAYS set
    ;
	testmem [MMGRPgFlags],MMGRPF_PSPhys  ; PageSwap supports change?
	jz	short PDPNoNewPhysOut	; No.
	or	eax,PS_NoXchg_Mask
PDPNoNewPhysOut:

	VXDCall PageSwap_Out

IFDEF DEBUG
	jc	short PDP35
	and	ecx,0FFFFF000h
	push	ecx
	mov	ecx,[edi.FTEPhysEntry]
	and	ecx,0FFFFF000h
	cmp	ecx,dword ptr [esp]
	pop	ecx
	je	short PDP35		; carry clear if jump
	debug_out "PageSwap_Out with PS_NoXchg_Bit set changed phys addr _PageOutDirtyPages"
	clc
PDP35:
ENDIF
PDPSkipVXDCall1:
	pop	esi
	pushfd				; Save carry
	mov	[MMGR_BusyFTE],0
	clrflag [ebx],(P_ACC+P_DIRTY)	; Page is clean now
	or	dword ptr [ebx],esi	; Restore current P_ACC
	popfd
	pop	esi
IFDEF DEBUG
	jnc	short PDP40
	debug_out "_PageOutDirtyPages FTE #edi page out failed"
PDP40:
ENDIF
	jnc	short PDPPgOutOK
	setflag [ebx],(P_DIRTY) 	; Restore dirtyness (page out failed)
	jmp	short PDPSrchNxt

PDPSrchNxtP:
	pop	esi
	jmp	short PDPSrchNxt

PDPPgOutOK:
	setflag [edi.FTEFlags], PagePgOut
	inc	PDPRetCount
PDPSrchNxt:
IFDEF DEBUG
	push	esi
	mov	esi,edi
	call	Debug_UpdateFTEDisp
	pop	esi
ENDIF

	FollowFTENextLink edi

	jnc	short PDPChkTrm
	mov	edi,[FTELRUFirst]
PDPChkTrm:
	dec	dword ptr [esi] 	; Hit stop count?
	jz	short PDPSaveVictim	; Yes, STOP
	mov	eax,PDPRetCount
	cmp	eax,PDPnPages		; Reached indicated count?
	jb	PDPSrchLp		; No, keep going
    ;
    ; Save pointers to last victim
    ;
PDPSaveVictim:
	mov	[NextPDPCand], edi
PDPDoneFlsh:
	mov	eax,cr3 		; We fiddled dirty and Acc bits
	mov	cr3,eax 		;   make sure TLB is flushed
PDPDone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short PDPSkipCritL	; No

	VMMCall End_Critical_Section

PDPSkipCritL:
	mov	eax,PDPRetCount
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

PDPCountDirty:
	mov	edi,[PageLMapFTEBase]
	mov	ebx,[PageLMapPTEOff]
	mov	ecx,[PageLMapPTESz]
	xor	eax,eax 		; Count starts at 0
	xor	edx,edx 		; No TLB flush needed
PDPDCntLp:
	testmem [edi.FTEFlags],(PageFree+PageFixedPg)
	jnz	short PDPDSkip
	cmp	edi,[MMGR_BusyFTE]
	je	short PDPDSkip
	testmem [edi.FTEPhysEntry],(P_PRES)
	jz	short PDPDSkip
	cmp	[edi.FTELockCnt],0
	jne	short PDPDSkip
IFDEF DEBUG
	testmem [ebx],P_PRES
	jnz	short PDP200
	debug_out "_PageOutDirtyPages FTE #edi present but PTE at [#ebx] is not 2"
PDP200:
ENDIF
	push	eax
	push	edx
	xor	eax,eax
	or	al,00000001b		; Set bit 0, do not flush TLB
	call	TransferV86PageBits
	pop	edx			; TLB Flag
	test	al,00000010B		; Did tran want TLB flush?
	jz	short PDPNoTLBF 	; No
	inc	edx			; Tran Changed bits, flush TLB
PDPNoTLBF:
	pop	eax
	testmem [ebx], P_DIRTY
	jz	short PDPDSkip
	inc	eax
PDPDSkip:
	add	ebx,4			; Next PTE
	add	edi,SIZE PageFTE	; Next FTE
	loop	PDPDCntLp
	mov	PDPRetCount,eax
	or	edx,edx
	jnz	PDPDoneFlsh
	jmp	PDPDone

EndProc _PageOutDirtyPages

VMM_CODE_ENDS

VMM_ICODE_SEG

;
;  Alloc_Demand_Page_Low_SYS
;
;	Try to suck a page from low SYS VM during Init
;
; ENTRY:
;	None
; EXIT:
;	Carry set
;	    Failed
;	Carry clear
;	    EAX = Phys addr of page (page # << 12)
; USES:
;	Flags,EAX
;
BeginProc Alloc_Demand_Page_Low_SYS

	enter	0,0
	pushad

ADPLSEntryEAX	equ	dword ptr [ebp-4]
ADPLSEntryECX	equ	dword ptr [ebp-8]
ADPLSEntryEDX	equ	dword ptr [ebp-12]
ADPLSEntryEBX	equ	dword ptr [ebp-16]
ADPLSEntryTemp	equ	dword ptr [ebp-20]
ADPLSEntryEBP	equ	dword ptr [ebp-24]
ADPLSEntryESI	equ	dword ptr [ebp-28]
ADPLSEntryEDI	equ	dword ptr [ebp-32]

	mov	eax,[VM1BaseMapLPage]	; Start at end working down
	dec	eax			; First valid page
    ;
    ; There may be some PG_PRIVATE pages here. Move down to first
    ;	non-private page
    ;
	mov	esi,eax
	shl	esi,2			; 4 bytes per PTE
	mov	ebx,[SYS_VM_Handle]
	add	esi,[ebx.CB_PgTable_ptr]; ESI = linear addr of first PTE
ADPLSkipPriv:
	mov	edx,dword ptr [esi]
	and	edx,PG_TYPE
	cmp	edx,PgT_PRIVATE
	jne	short ADPLChkCnt
	dec	eax
	cmp	eax,[First_VM_Page]
	jbe	DEBFAR ADPLSFail
	sub	esi,4
	jmp	short ADPLSkipPriv

ADPLChkCnt:
	cmp	eax,[First_VM_Page]
	jb	short ADPLSFail 	; Must be at least one...
    ;
    ; Satisfied request from low region EAX is Page #
    ;
	mov	[VM1BaseMapLPage],eax	; Move limit down
    ;
    ; Claim the page at EAX unmapping it from SYS_VM_Handle
    ;
	mov	esi,eax
	shl	esi,2			; 4 bytes per PTE
	add	esi,[ebx.CB_PgTable_ptr]; ESI = linear addr of PTE
	mov	eax,[esi]
	testreg eax,P_PRES		; Page present?
	jz	short ADPLSFailX	; No,Failed????
IFDEF DEBUG
	mov	edx,eax
	and	edx,PG_TYPE
	cmp	edx,PgT_PRIVATE
	jnz	short ADPLS300
	debug_out "Alloc_Demand_Page_Low_SYS error PG_PRIVATE"
ADPLS300:
ENDIF
	mov	edx,[NulPageHandle]	; Get NUL page address
	mov	edx,[edx.HandFTEPtr]
	mov	edx,[edx.FTEPhysEntry]
IFDEF DEBUG
	cmp	[DebugNulFault],0	; Enabled?
	je	short MCV100		; No, leave present
	and	edx,NOT P_PRES		; Make it not present
MCV100:
ENDIF
	mov	dword ptr [esi],edx	; Switch to NUL page
	and	eax,0FFFFF000h		; Mask to address, Clears carry
	mov	ADPLSEntryEAX,eax
ADPLSDone:
	popad
	leave
	ret

ADPLSFailX:
	debug_out "Page at low region was not present? Alloc_Demand_Page_Low_SYS"
ADPLSFail:
	stc
	jmp	short ADPLSDone

EndProc Alloc_Demand_Page_Low_SYS

;
; MMGR_Aligned_Alloc
;
;  Do aligned allocation
;
; ENTRY:
;	SS:EBP -> PageAllocate stack frame
; EXIT:
;	Carry set
;	    Failed
;	Carry clear
;	    OK
; USES:
;	ALL but EBP, segs
;
BeginProc MMGR_Aligned_Alloc
    ;
    ; Note to the curious. Aligned allocs are NOT a performance critical
    ;	cookie. If you see something in here and go "gee is this inefficient",
    ;	FIX IT... DON'T WHINE ABOUT IT. The original developer went: "Let's
    ;	hit this with a large hammer and not worry to much about whether it's
    ;	speedy 'cause it ain't that important".
    ;
IFDEF DEBUG
	testmem PAflags,PageContig
	jnz	short PA50
	debug_out "PageContig NOT specified aligned _PageAllocate"
PA50:
	mov	eax,PAmnPhy
	cmp	eax,PAmxPhy
	jb	short PAA05
	debug_out "minPhys >= maxPhys aligned _PageAllocate"
PAA05:
ENDIF
    ;
    ; Check some stuff we didn't check in main alloc. Is this possible
    ;	from free pool?
    ;
	mov	ecx,[Unlock_Count]
	cmp	[PagerType],1		; Is this No Pager?
	jne	short PAAUsUnlkCnt	; No, use Unlock_Count
    ;
    ; In no pager case this cmp is done against adjusted Free_Count
    ;	instead of Unlock_Count (note that in this case we MUST still
    ;	do the MMGR_UNLOCK_RESERVE adjustment because Alloc_Demand_Page
    ;	maintains the MMGR_UNLOCK_RESERVE unlocked pool even if there
    ;	isn't a pager).
    ;
    ; NOTE that since we are at or before Init_Complete Free_Count
    ;	and Real_Free_Count are the same.
    ;
	mov	ecx,[Free_Count]
IFDEF DEBUG
	sub	ecx,[Free_Hold_Count]
	jnc	short PAA11
	xor	ecx,ecx
PAA11:
ENDIF
PAAUsUnlkCnt:
	sub	ecx,MMGR_UNLOCK_RESERVE
	jc	PAATryLowRgn		; No way
	cmp	ecx,PAnPages		; # pages to allocate
	jb	PAATryLowRgn		; No way
    ;
    ; First build a bit array of the free pool. These are the possible
    ;	candidates for satisfying the allocation
    ;
    ; NOTE that we only put FREE pages on the pool.
    ;	We COULD also look at UNLOCKED pages, but we are at INIT time,
    ;	    there probably aren't any. In fact there CAN'T be any because
    ;	    we cannot call the paging device till after INIT is done.
    ;
	mov	eax,[SzPhysToFTE]
	add	eax,7
	shr	eax,3			; Number of bytes in bit array

	VMMCall _HeapAllocate,<eax,HeapZeroInit>

	or	eax,eax
IFDEF DEBUG
	jnz	short PAA20
	debug_out "Couldn't allocate Bit array aligned _PageAllocate"
PAA20:
ENDIF
	jz	PAAFail
	mov	PAABitArr,eax
	mov	ebx,eax
	mov	edx,[Free_List]
    ;
    ; Put the free pages into the pool
    ;
PAAFreeLp:
	inc	edx
	jz	short PAAFreeSt
	dec	edx
	mov	eax,edx
IFDEF DEBUG
	cmp	eax, [PhysToFTEMapPtr]
	jb	short PAA30
	cmp	eax, [PhysToFTEMapPtrEnd]
	jb	short PAA40
PAA30:
	debug_out "Free list garbled aligned _PageAllocate"
PAA40:
ENDIF
	sub	eax, [PhysToFTEMapPtr]
	shr	eax,2			; Page #
	mov	ecx,eax
	and	eax,01Fh		; MOD 32 for Bit index in DWORD
	shr	ecx,5			; / 32 for dword index in Array
	bts	[ebx][ecx*4],eax
	mov	edx,[edx]
	jmp	short PAAFreeLp

PAAFreeSt:
    ;
    ; Now scan the pool for a candidate region
    ;  NOTE THAT THIS IGNORES PageContig, it simply ASSUMES it is set......
    ;
	mov	ecx,PAnPages		; Number of pages we're looking for
	mov	edi,PAAlignM
	inc	edi			; Align skip to next align candidate
	xor	eax,eax 		; Page 0 meets any alignment
PAALookLp:
	cmp	eax,[SzPhysToFTE]	; Gone off end?
	jae	PAATryLowRgn		; Yes, fail
	cmp	eax,PAmnPhy		; Ok vs. min?
	jb	short PAABadReg 	; No, try next
	cmp	eax,PAmxPhy		; Ok vs. max?
	jae	PAATryLowRgn		; No, have looked at all candidates.
	mov	edx,eax
	add	edx,ecx
	cmp	edx,PAmxPhy		; Last page Ok vs. max?
	ja	PAATryLowRgn		; No, have looked at all candidates.
	push	TSBATestSet
	call	TestSetBitArray
	jnc	short PAAGotReg
PAABadReg:
	add	eax,edi 		; Skip to get to next alignment
	jmp	short PAALookLp

PAAGotReg:
    ;
    ; eax is physical page # of start of region for alloc....
    ;	PAnPages suitable contiguous physical pages starting at eax
    ;
    ; These Phys pages are either on the FREE list, or they are on the
    ;	VM_Low_PG_list. If they are on the free list, remove them and
    ;	dec Unlock_Count (we have already checked that PAnPages pages can
    ;	be locked). Else just alloc the pages. NOTE that
    ;	we do not need to dec Unlock_Count on pages from LOW as these
    ;	pages are not "around" yet.
    ;
	setflag PACurType,P_PRES       ; present pages
	mov	ecx,PAnPages
	mov	edi,PAFTEBs
	mov	ebx,eax
	shl	ebx,2
	add	ebx,[PhysToFTEMapPtr]
	mov	edx,00000001h + ((PageFirstIn + PageFixedPg) SHL 16)
	mov	esi,edi 		; ESI -> FTEs

	PageFTEtoPTEmap edi		; EDI -> PTEs

	mov	[Last_Free_Place],0FFFFFFFFh ; Reset locus pointer
PAAAlloLp:
	push	edx
	mov	edx,[Free_List]
	cmp	edx,ebx 		; Is head of free list?
	jz	short PAATakeHead	; Yes, special case
PAAScnFLp:
	inc	edx			; End of free list?
	jz	short PAANotFreePg	; Yes, not a free page
	dec	edx
	cmp	[edx],ebx		; Found on free list?
	jz	short PAATakeThisOne	; Yes
	mov	edx,[edx]		; Next
	jmp	short PAAScnFLp

PAANotFreePg:
IFDEF DEBUG
	cmp	dword ptr [ebx],0
	jz	short PAA150
	debug_out "Non-Free page does not have 0 link aligned PageAllocate"
PAA150:
ENDIF
	jmp	short PAATakePg

PAATakeThisOne:
	push	dword ptr [ebx] 	; Unlink from free list
	pop	dword ptr [edx]
	jmp	short PAADecCnts

PAATakeHead:
	mov	edx,[ebx]
	mov	[Free_List],edx
PAADecCnts:
IFDEF DEBUG
	cmp	[Unlock_Count],MMGR_UNLOCK_RESERVE
	ja	short PAA200
	debug_out "Dec Unlock_Count through MMGR_UNLOCK_RESERVE Aligned PageAllocate"
PAA200:
	cmp	[Free_Count],0
	jnz	short PAA210
	debug_out "Dec Free_Count through zero Aligned PageAllocate"
PAA210:
ENDIF
	dec	[Unlock_Count]
	dec	[Free_Count]
	dec	[Real_Free_Count]
PAATakePg:
	pop	edx
	mov	[ebx],esi	; Set back link
	shl	eax,12		; Page # to address
	or	eax,PACurType	; Or in type and system bits
	cld
	stosd			; Set Map region PTE
	mov	dword ptr [esi.FTENextLRULow],0
.erre	FTEPrevLRULow EQ (FTENextLRULow+2)
	mov	dword ptr [esi.FTELockCnt],edx
.erre	FTEFlags EQ (FTELockCnt+2)
.erre	FTEHiLnkNibs EQ (FTEFlags+1)
.erre	(SIZE FTELockCnt) EQ 2
.erre	(SIZE FTEHiLnkNibs) EQ 1
	mov	[esi.FTEPhysEntry],eax
	mov	[esi.FTEV86MapList],0
IFDEF DEBUG
	call	Debug_UpdateFTEDisp9
ENDIF
	shr	eax,12		; Back to page #
	inc	eax		; Next page
	add	ebx,4		; Next PhysToFTEMapPtr entry
	add	esi,SIZE PageFTE ; Next FTE
	dec	ecx
	jnz	PAAAlloLp	; Too far for loop
	clc
	ret

PAAFail:
	stc
	ret

PAATryLowRgn:
	mov	eax,[VM1BaseMapLPage]	; Start at end working down
	dec	eax			; First valid page
    ;
    ; There may be some PG_PRIVATE pages here. Move down to first
    ;	non-private page
    ;
	mov	esi,eax
	shl	esi,2			; 4 bytes per PTE
	mov	ebx,[SYS_VM_Handle]
	add	esi,[ebx.CB_PgTable_ptr]; ESI = linear addr of first PTE
PAASkipPriv:
	mov	edx,dword ptr [esi]
	and	edx,PG_TYPE
	cmp	edx,PgT_PRIVATE
	jne	short PAAChkCnt
	dec	eax
	cmp	eax,[First_VM_Page]
	jb	short PAAFail
	sub	esi,4
	jmp	short PAASkipPriv

PAAChkCnt:
	inc	eax			; Adjust down past PG_PRIVATE pages
	mov	[VM1BaseMapLPage],eax
	dec	eax
	mov	edx,eax
	sub	edx,[First_VM_Page]	; Number of pages we can alloc down here
	jc	short PAAFail		; No way
	inc	edx			; Count off by one
	cmp	edx,PAnPages		; Any hope?
	jb	short PAAFail		; No
PAALowRndDwn:
	test	eax,PAAlignM
	jz	short PAAAlignOK
PAATryAgain:
	dec	eax
	cmp	eax,[First_VM_Page]
	jb	short PAAFail
	jmp	short PAALowRndDwn

PAAAlignOK:
	cmp	eax,PAmnPhy		; Ok vs. min?
	jb	short PAAFail		; No, have looked at all candidates.
	cmp	eax,PAmxPhy		; Ok vs. max?
	ja	short PAATryAgain	; No, Try next
	mov	edx,eax
	add	edx,PAnPages
	cmp	edx,[VM1BaseMapLPage]	; Overflowed region?
	ja	short PAATryAgain	; Yes, Move further down
	dec	edx			; Last page of region
	cmp	edx,PAmnPhy		; Ok vs. min?
	jb	short PAAFail		; No, have looked at all candidates.
	cmp	edx,PAmxPhy		; Ok vs. max?
	ja	short PAATryAgain	; No, Try next
    ;
    ; Satisfied request from low region EAX is first Phys Page #
    ;
	mov	[VM1BaseMapLPage],eax	; Move limit down
    ;
    ; Claim the pages from EAX up to Last_VM_Page by unmapping them from SYS_VM_Handle
    ;	any "extra" pages (lost due to alignment rounding) go on free list
    ;
	mov	edi,eax
	mov	esi,eax
	mov	edx,eax 		; Save start in EDX
	shl	esi,2			; 4 bytes per PTE
	mov	ecx,PAnPages		; This many are for Alloc
	add	esi,[ebx.CB_PgTable_ptr]; ESI = linear addr of first PTE
PAALowLP:
	cmp	edi,[Last_VM_Page]	; If we get to Last_VM_Page, we're done
	ja	DEBFAR PAALowDn
	mov	eax,[esi]
	testreg eax,P_PRES		; Page present?
	jz	DEBFAR PAALowDn 	; No, BETTER be done
	jecxz	PAAFreePg		; If to zero, just looking for FREE guys
IFDEF DEBUG
	push	edx
	mov	edx,eax
	and	edx,PG_TYPE
	cmp	edx,PgT_PRIVATE
	jne	short PAA300
	debug_out "Low Aligned PageAllocate error PG_PRIVATE"
PAA300:
	pop	edx
ENDIF
	mov	dword ptr [esi],0	; Make page not present in low VM
	inc	edi			; Next page
	add	esi,4			; Next PTE
	loop	PAALowLP
	jmp	short PAALowLP		; ecx now zero, do free scan

PAAFreePg:
IFDEF DEBUG
	push	edx
	push	eax
	shr	eax,12
	cmp	eax,edi
	jz	short PAA100
	debug_out "Odd Aligned stuff LOW, #eax != #EDI"
PAA100:
	shl	eax,2
	add	eax,[PhysToFTEMapPtr]
	mov	edx,[Free_List]
PAAChkLp:
	cmp	eax,edx
	jz	short PAAD05
	inc	edx
	jz	short PAAD10
	dec	edx
	mov	edx,[edx]
	jmp	short PAAChkLp

PAAD05:
	pop	eax
	push	eax
	debug_out "Already Free Page #eax Low Aligned PageAllocate"
PAAD10:
	pop	eax
	pop	edx
ENDIF
	push	edx
	mov	edx,eax
	and	edx,PG_TYPE
	cmp	edx,PgT_PRIVATE
	jz	short PAALwFreSkip
	push	ecx
	push	edi
	mov	edi,eax 		; edi is address
	xor	edx,edx 		; Page adds to unlocked pool
	call	PutOnFreeSort
	pop	edi
	pop	ecx
	mov	dword ptr [esi],0	; Page not present in PTE
PAALwFreSkip:
	pop	edx
	add	esi,4			; Next PTE
	inc	edi			; Next page
	jmp	PAALowLP

PAALowDn:
	mov	eax, cr3		; Flush the TLB and make the pages
	mov	cr3, eax		;  disappear
IFDEF DEBUG
	jecxz	PAAD20
	debug_out "Finished low aligned PageAllocate scan #ecx pages left"
PAAD20:
ENDIF
	mov	eax,edx 		; EAX is phys page of start
					; PAnPages starting at this phys
	jmp	PAAGotReg

EndProc MMGR_Aligned_Alloc

VMM_ICODE_ENDS

END
