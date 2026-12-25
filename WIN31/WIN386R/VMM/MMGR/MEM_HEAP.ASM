	TITLE	Win386 Heap Memory Manager Routines
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MEM_HEAP.ASM - Heap Memory Manager
;
;   Version:  0.00
;
;   Date:     4/21/88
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

	PUBLIC	_AllocateBytes	; This is NOT a service!!!!!!

	include VMMSYS.inc
	include opttest.inc
	include debug.inc
	include heapmmgr.inc
	include pagemmgr.inc
	include pageswap.inc

VMM_DATA_SEG

ALIGN 4

Extrn	MMGR_InitComplete:byte	; Flag about init pages being released

	public	HeapGHandle,HeapGBase,MMGRPgFlags
	public	AllocBytesBlks,AllocByteInit

;
; Time out handle for AllocateBytesGrow
;
ABGTimeOutHnd	dd	0
;
; HeapGHandle is the page handle of the heap, HeapGBase is its linear address
;
HeapGHandle	dd	0
HeapGBase	dd	0
;
; See pagemmgr.inc for definitions of bits in this flag dword
;
MMGRPgFlags	dd	0

AllocBytesBlks	db (ALLOCBYTESNUMBLKS * (SIZE AllocBytesStruc)) dup(0)

AllocByteInit	db	0

IFDEF DEBUGHEAP
LIST_SIZE	EQU	400
		dd	0
		dd	0
HeapHandleList	  dd	LIST_SIZE dup(0)
HeapHandleListEnd dd	0
ENDIF

VMM_DATA_ENDS

VMM_CODE_SEG

IFDEF DEBUG
Extrn	SchedPageOut:near
ENDIF

;
; GENERAL HEAP NOTES:
;
;	Heap is coalesced at HeapFree time and on Shrinking HeapReAllocates,
;	    or HeapReallocates which are done by HeapAllocating a new block.
;


;
; _HeapAllocate(nbytes,flags)
;
;  Allocate a Heap block
;
;
BeginProc _HeapAllocate,SERVICE
	enter	0,0

HAnBytes  equ	dword ptr [ebp+8]
HAflags   equ	dword ptr [ebp+12]
IFDEF DEBUG
HAEIP	  equ	dword ptr [ebp+4]
ENDIF

	push	esi
	push	edi
	push	ebx
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short HASkipCrit	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

HASkipCrit:
	testmem HAflags,HeapReEnterCall
	jnz	short HANoBusySet1
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short HANoCall1 	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

HANoCall1:
	bts	[MMGRPgFlags],MMGRPF_HeapBusyBit
	jc	HAFailReenter
HANoBusySet1:

IFDEF DEBUGHEAP
	call	Validate_Heap
ENDIF
IFDEF DEBUG
	call	SchedPageOut
ENDIF

	mov	esi,HAnBytes
    ;
    ; Round size up to mult of 4 to get true size
    ;
	add	esi,3
	and	esi,11111111111111111111111111111100B
IFDEF DEBUG
	mov	eax,HAflags
	test	eax,(NOT(HeapFrezeAllo+HeapZeroInit+HeapReEnterCall))
	jz	short HAD0
	debug_out "_HeapAllocate bad flags = #eax"
HAD0:
	or	esi,esi
	jnz	short HAD1
	debug_out "_HeapAllocate bad count = #ecx"
HAD1:
ENDIF
	or	esi,esi
	jz	HAFail
    ;
    ; See if we need to set up the heap
    ;
	mov	eax,[HeapGHandle]
	or	eax,eax 		; Have a heap?
	jz	HAInitHeap		; Nope, go set it up
	mov	edx,[HeapGBase]
HAGotHeap:
IFDEF DEBUG
	push	edx
	mov	edx,[edx.HeapFlags]
	and	edx,HeapFlagsSigMask
	cmp	edx,HeapSig
	jz	short HASigOk
	debug_out "Pointing at trashed heap arena #edx"
HASigOk:
	pop	edx
ENDIF
    ;
    ; Scan the heap for a block that satisfies the request
    ;
	bt	[edx.HeapFlags],HeapFreeBlockBit ; Candidate?
	jnc	short HANxtBlk			; No
	cmp	esi,[edx.HeapByteSize]
	jb	short HAGotBlk			; Block is large enough
	je	short HAWholeBlk		; Block is EXACTLY large enough
HANxtBlk:
	bt	[edx.HeapFlags],HeapLastBlockBit ; End of heap?
	jc	HAGrowHeap			; Yes, need to grow
	add	edx,[edx.HeapByteSize]		; Next item
	add	edx,SIZE HeapArena
	jmp	short HAGotHeap

HAGotBlk:
    ;
    ; Want less than in block. Is there room to fragment?
    ;
	mov	ecx,[edx.HeapByteSize]
	sub	ecx,SIZE HeapArena
	jc	short HAWholeBlk	; Not enough room to fragment
	cmp	esi,ecx
	ja	short HAWholeBlk	; Not enough room to fragment
    ;
    ; Create a new free block at the end of this block
    ;
	mov	[edx.HeapByteSize],esi	; Set new size of old block
	sub	ecx,esi 		; This is size of new block (may be 0)
	mov	edi,[edx.HeapByteSize]
	lea	edi,[edx.edi+SIZE HeapArena]	; New free block goes here
	mov	[edi.HeapPrevBlock],edx ; Back link to prev guy
	mov	[edi.HeapByteSize],ecx	; Its size
	mov	[edi.HeapFlags],HeapSig+HeapFreeBlock
    ;
    ; Fix Prev pointer of next block if we are not going to be last
    ;
	bt	[edx.HeapFlags],HeapLastBlockBit
	jc	short NoPrevLnkFix
	lea	eax,[edi.ecx+SIZE HeapArena]	; Next block

IFDEF DEBUG
	push	eax
	mov	eax,[eax.HeapFlags]
	and	eax,HeapFlagsSigMask
	cmp	eax,HeapSig
	pop	eax
	jz	short HASigOk5
	debug_out "_HeapAllocate bad hAddress #eax"
HASigOk5:
ENDIF

	mov	[eax.HeapPrevBlock],edi 	; Back links to new one
NoPrevLnkFix:
    ;
    ; Copy LastBlock bit if block we just split is last
    ;
	btr	[edx.HeapFlags],HeapLastBlockBit
	jnc	short HAWholeBlk
	bts	[edi.HeapFlags],HeapLastBlockBit
HAWholeBlk:
	mov	esi,HAnBytes		; Recover true size
	mov	[edx.HeapAByteSize],esi
	btr	[edx.HeapFlags],HeapFreeBlockBit
	testmem HAflags,HeapFrezeAllo
	jz	short HANotFrz
	bts	[edx.HeapFlags],HeapFrozenBlockBit
HANotFrz:
IFDEF DEBUG
	mov	eax,HAEIP
	mov	[edx.HeapEIP],eax
ENDIF
	mov	eax,edx
	add	eax,SIZE HeapArena	; Address of block
    ;
    ; Check for zero init.
    ;
	testmem HAflags,HeapZeroInit
	jz	short HAOk
	xor	edi,edi
	xchg	edi,eax
	push	edi
	push	ds
	pop	es
	mov	ecx,[edx.HeapByteSize]
	shr	ecx,2			; know this is a mult of 4
	cld
	rep	stosd
	pop	eax
HAOk:
IFDEF DEBUGHEAP
	or	eax,eax
	jz	NoHand
	push	eax
	mov	edx,eax
	sub	edx,SIZE HeapArena
	mov	esi,offset32 HeapHandleList
	xor	edi,edi
LookInsrt:
	cmp	esi,offset32 HeapHandleListEnd
	jb	short ContInst
	or	edi,edi
	jnz	short SetHand
	debug_out "Filled Heap List..."
SetHand:
	mov	dword ptr [edi],edx
	jmp	NoHandP

ContInst:
	lodsd
	or	eax,eax
	jnz	short CheckOut
	or	edi,edi
	jnz	short LookInsrt
	mov	edi,esi
	sub	edi,4
	jmp	short LookInsrt

LookInsrtReset:
	xor	edi,edi
	jmp	short LookInsrt

CheckOut:
	cmp	edx,eax
	ja	short LookInsrtReset
	jne	short OkFoo2
	debug_out "DUP on handle list!!!!!!!"
OkFoo2:
	sub	esi,8
	cmp	esi,offset32 HeapHandleList
	jae	short OkNotStrt
	mov	esi,offset32 HeapHandleList
	jmp	short InsertFirst

OkNotStrt:
	cmp	dword ptr [esi],0
	jnz	short InsertAfterHere
	mov	dword ptr [esi],edx
	jmp	short NoHandP

InsertAfterHere:
	add	esi,4
InsertFirst:
	mov	eax,esi
	mov	ecx,offset32 HeapHandleListEnd
	sub	ecx,esi
	ja	short Okfoo5
	debug_out "Insert At List End"
Okfoo5:
	shr	ecx,2
	mov	esi,offset32 HeapHandleListEnd
	mov	edi,esi
	sub	esi,4
	std
	rep	movsd
	cld
	mov	dword ptr [eax],edx
NoHandP:
	pop	eax
NoHand:
	call	Validate_Heap
ENDIF
	xor	edx,edx
	testmem HAflags,HeapReEnterCall
	jnz	short HANoBusySet2
	btr	[MMGRPgFlags],MMGRPF_HeapBusyBit
IFDEF DEBUG
	jc	short HADB
	debug_out "MMGRPF_HeapBusyBit state error 2 _HeapAllocate"
HADB:
ENDIF
HADone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short HANoCall2 	; No

	VMMCall End_Critical_Section

HANoCall2:
HANoBusySet2:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short HASkipCritL	; No

	VMMCall End_Critical_Section

HASkipCritL:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

HAGrowHeap:
    ;
    ; edx points to Last heap block
    ; esi is size that the user is trying to allocate
    ;
	mov	edi,esi
	bt	[edx.HeapFlags],HeapFreeBlockBit    ; Block free?
	jnc	short HAGReal		; No
	sub	edi,[edx.HeapByteSize]	; Need this much extra
	sub	edi,SIZE HeapArena	; Counter next instruction
HAGReal:
	add	edi,(SIZE HeapArena) + (4096 - 1)
	shr	edi,12			; Need this many more pages
	push	edx			; Save last block pointer
	VMMCall _PageGetSizeAddr,<[HeapGHandle],0>
	or	eax,eax
	jz	HAFailP1
	add	eax,edi 		; New size of block
	VMMCall _PageReAllocate,<[HeapGHandle],eax,PageFrmHeap> ; Grow heap
	or	eax,eax
	jz	DEBFAR HAFailP1 	; Couldn't grow
IFDEF DEBUG
	cmp	eax,[HeapGHandle]
	jz	short HAGD1
	debug_out "Growing Heap returned different handle"
HAGD1:
	cmp	edx,[HeapGBase]
	jz	short HAGD2
	debug_out "Growing Heap returned different address"
HAGD2:
ENDIF
	pop	edx			; Recover last block pointer
	shl	edi,12			; Number of bytes we grew heap
	bt	[edx.HeapFlags],HeapFreeBlockBit    ; Block free?
	jc	short HAGNewSz		; Yes, set new size and test again
    ;
    ; Have to add new arena to end
    ;
	btr	[edx.HeapFlags],HeapLastBlockBit    ; New last Block
	mov	eax,edx 		; Save for back link pointer
	add	edx,[edx.HeapByteSize]
	add	edx,SIZE HeapArena
	mov	[edx.HeapFlags],HeapSig+HeapFreeBlock+HeapLastBlock
	mov	[edx.HeapPrevBlock],eax
	sub	edi,SIZE HeapArena
	mov	[edx.HeapByteSize],0
HAGNewSz:
	add	[edx.HeapByteSize],edi
	jmp	HAGotHeap

;
; Do the initial set up of the heap
;
HAInitHeap:
	xor	eax,eax
	VMMCall _PageAllocate,<1,PG_SYS,eax,eax,eax,eax,eax,<(PageFrmHeap+PageFixed)>>
	or	eax,eax
	jz	short HAFail
	mov	[HeapGHandle],eax
	mov	[HeapGBase],edx
	mov	[edx.HeapFlags],HeapSig+HeapFreeBlock+HeapFirstBlock+HeapLastBlock
	mov	[edx.HeapByteSize],(4*1024)-(SIZE HeapArena)
	mov	[edx.HeapPrevBlock],edx
	jmp	HAGotHeap

HAFailP1:
	add	esp,4
HAFail:
	xor	eax,eax
	jmp	HAOk

HAFailReenter:
	trace_out "MMGRPF_HeapBusyBit state error 1 _HeapAllocate"
	debug_out "     _HeapAllocate will fail, probably nested call to HEAP code."
	xor	eax,eax
	xor	edx,edx
	jmp	HADone

EndProc _HeapAllocate

;
; _HeapReAllocate(hAddress,flags)
;
;  Change the size / re-initialize a heap block
;
;
BeginProc _HeapReAllocate,SERVICE
	enter	0,0

HRAhAddr equ	 dword ptr [ebp+8]
HRAnSize equ	 dword ptr [ebp+12]
HRAflags equ	 dword ptr [ebp+16]
IFDEF DEBUG
HRAEIP	 equ	 dword ptr [ebp+4]
ENDIF

	push	esi
	push	edi
	push	ebx
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short HRANoCall1	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

HRANoCall1:
	bts	[MMGRPgFlags],MMGRPF_HeapBusyBit
	jc	HRAFailReenter

IFDEF DEBUGHEAP
	call	Validate_Heap
ENDIF
IFDEF DEBUG
	call	SchedPageOut
ENDIF

    ;
    ; Validate heap address
    ;
	mov	edx,HRAhAddr
	sub	edx,SIZE HeapArena		; Point to header
	mov	eax,[edx.HeapFlags]
	and	eax,HeapFlagsSigMask
	cmp	eax,HeapSig

IFDEF DEBUG
	jz	short HRASigOk
	debug_out "_HeapReAllocate bad hAddress #edx"
	jmp	HRAFail

HRASigOk:
    ;
    ; Check heap flags
    ;
	mov	eax,HRAflags
	test	eax,(NOT(HeapZeroInit+HeapZeroReInit+HeapNoCopy))
	jz	short HRAD0
	debug_out "_HeapReAllocate bad flags = #eax"
HRAD0:
ELSE
	jnz	HRAFail
ENDIF
    ;
    ; Make sure block address is reasonable
    ;
	bt	[edx.HeapFlags],HeapFreeBlockBit

IFDEF DEBUG
	jnc	short HRAD1
	debug_out "_HeapReAllocate hAddress is a free block #edx"
HRAD1:
ENDIF

	jc	HRAFail

	bt	[edx.HeapFlags],HeapFrozenBlockBit

IFDEF DEBUG
	jnc	short HRAD3
	debug_out "_HeapReAllocate hAddress is a frozen block #edx"
HRAD3:
ENDIF

	jc	HRAFail

	mov	edi,edx 		; New block = old block
	mov	eax,[edx.HeapAByteSize]
	mov	ecx,[edx.HeapByteSize]
	mov	esi,HRAnSize
	or	esi,esi

IFDEF DEBUG
	jnz	short HRAD2
	debug_out "_HeapReAllocate new size is 0"
HRAD2:
ENDIF

	jz	HRAFail 		; Ignore attempt to realloc to 0 size
	cmp	esi,eax 		; Change in size?
	jz	HRAReInit		; No, test init bits
	jb	HRAShrinkBlock
HRAGrowBlock:
	cmp	esi,ecx 		; Rounding adjust?
	jbe	HRASetSz		; yes
    ;
    ; If I'm not last, check to see if next block is free and large enough
    ;
	xor	edi,edi 		; Set ridiculous value that won't match
	bt	[edx.HeapFlags],HeapLastBlockBit
	jc	HRAGetBlk
	lea	edi,[edx.ecx+SIZE HeapArena]	; Next block

IFDEF DEBUG
	mov	eax,[edi.HeapFlags]
	and	eax,HeapFlagsSigMask
	cmp	eax,HeapSig
	jz	short HRASigOk2
	debug_out "_HeapReAlloc bad hAddress #edi"
HRASigOk2:
ENDIF

	testmem [edi.HeapFlags],HeapFreeBlock
	jz	DEBFAR HRAGetBlk
	mov	eax,[edi.HeapByteSize]
	add	eax,SIZE HeapArena
	add	eax,ecx
	cmp	esi,eax 		; Room in following free block?
	ja	DEBFAR HRAGetBlk	; No.
    ;
    ; Satisfy this grow by taking mem out of following free block
    ;	EDX -> growing block
    ;	EDI -> following free block
    ;
HRASwipeFollow:
	mov	ecx,esi
	add	ecx,3			; Round size up
	and	ecx,11111111111111111111111111111100B ; ECX is new larger size
	mov	eax,[edx.HeapByteSize]	; EAX is old size
	sub	ecx,eax 		; Size taken from following block
	cmp	ecx,[edi.HeapByteSize]
	jae	short HRAEatFollow	; Eliminate block
    ;
    ; Shrink following free block, adding the size to us.
    ;
	add	[edx.HeapByteSize],ecx
	mov	eax,[edx.HeapByteSize]
	lea	eax,[edx.eax+SIZE HeapArena]	; Location of new free
	mov	ebx,[edi.HeapByteSize]
	sub	ebx,ecx 			; Size of new free block
	bt	[edi.HeapFlags],HeapLastBlockBit ; Is trail block last?
	jnc	short HRAFixBLnk		; No, fix next guys back link
	mov	[eax.HeapFlags],HeapSig+HeapFreeBlock+HeapLastBlock
HRABLnkFix:
	mov	[eax.HeapByteSize],ebx
	mov	[eax.HeapPrevBlock],edx
	mov	edi,edx
	jmp	HRASetSz

HRAFixBLnk:
	mov	ecx,[edi.HeapByteSize]
	lea	ecx,[edi.ecx+SIZE HeapArena]	; Block that follows new free

IFDEF DEBUG
	push	eax
	mov	eax,[ecx.HeapFlags]
	and	eax,HeapFlagsSigMask
	cmp	eax,HeapSig
	jz	short HRASigOk3
	debug_out "_HeapReAlloc bad hAddress #ecx"
HRASigOk3:
	pop	eax
ENDIF

	mov	[ecx.HeapPrevBlock],eax 	; Fix back link
	mov	[eax.HeapFlags],HeapSig+HeapFreeBlock
	jmp	short HRABLnkFix


HRAEatFollow:
	bt	[edi.HeapFlags],HeapLastBlockBit
	jnc	short HRANLst2
	bts	[edx.HeapFlags],HeapLastBlockBit
	jmp	short HRASetNSZ

HRANLst2:
	mov	eax,[edi.HeapByteSize]
	lea	eax,[edi.eax+SIZE HeapArena]

IFDEF DEBUG
	push	eax
	mov	eax,[eax.HeapFlags]
	and	eax,HeapFlagsSigMask
	cmp	eax,HeapSig
	pop	eax
	jz	short HRASigOk4
	debug_out "_HeapReAlloc bad hAddress #eax"
HRASigOk4:
ENDIF

	mov	[eax.HeapPrevBlock],edx
HRASetNSZ:
	mov	eax,[edi.HeapByteSize]
	add	eax,SIZE HeapArena
	add	[edx.HeapByteSize],eax
	mov	edi,edx
	jmp	DEBFAR HRASetSz

    ;
    ; EDI contains next block address for adjacency check
    ; EDX contains address of block trying to grow
    ; ESI is new size for block
    ;
HRAGetBlk:
	push	edx

	VMMCall _HeapAllocate,<esi,HeapReEnterCall>

	pop	edx
	or	eax,eax 		; Worked?
	jz	HRAFail 		; No, can't grow block
	sub	eax,SIZE HeapArena	; Point to header of block
	cmp	edi,eax 		; Follows current block?
	jz	HRASwipeFollow		; Yes
	mov	edi,eax 		; edi -> new block, edx -> old block
	jmp	short HRASetSz

HRAShrinkBlock:
	mov	eax,esi
	add	eax,3			; Round size up
	and	eax,11111111111111111111111111111100B
	sub	ecx, eax
	jbe	short HRASetSz		; No room , just adjust size in place
	sub	ecx,SIZE HeapArena	; Size of potential new block
	jbe	short HRASetSz		; No room , just adjust size in place
	mov	[edi.HeapByteSize],eax	; Set new size of block
	mov	[edi.HeapAByteSize],esi ; Set new Alloced size of block
    ;
    ; Create a new free block at the end of this block
    ;
	lea	edx,[edi.eax+SIZE HeapArena]	; New free block goes here
	mov	[edx.HeapPrevBlock],edi ; Back link to prev guy
	mov	[edx.HeapByteSize],ecx	; Its size
	mov	[edx.HeapFlags],HeapSig+HeapFreeBlock
    ;
    ; Copy LastBlock bit if block we just split is last
    ;
	btr	[edi.HeapFlags],HeapLastBlockBit
	jnc	short HRANLst
	bts	[edx.HeapFlags],HeapLastBlockBit
HRANLst:
	bt	[edx.HeapFlags],HeapLastBlockBit
	jc	short NoLnkFx2
	lea	ecx,[ecx.edx+SIZE HeapArena]

IFDEF DEBUG
	push	eax
	mov	eax,[ecx.HeapFlags]
	and	eax,HeapFlagsSigMask
	cmp	eax,HeapSig
	jz	short HRASigOk6
	debug_out "_HeapReAlloc bad hAddress #ecx"
HRASigOk6:
	pop	eax
ENDIF
	mov	[ecx.HeapPrevBlock],edx
NoLnkFx2:
	push	edi
	push	esi
	call	HeapCompact
	pop	esi
	pop	edi
	mov	edx,edi
HRASetSz:
	xchg	esi,[edi.HeapAByteSize] ; Set new size, get old
    ;
    ; Check for initialization
    ;
HRAReInit:
	testmem HRAflags,HeapZeroReInit
	jz	short HRADoCpy
	xor	eax,eax
	mov	ecx,[edi.HeapByteSize]
	push	edi
	add	edi,SIZE HeapArena
	shr	ecx,2			; know this is a mult of 4
	cld
	rep	stosd			; Zero init whole block
	pop	edi
	jmp	short HRASetRet

HRADoCpy:
	cmp	edx,edi 		; Block moved?
	jz	short HRANoCpy		; No, done
	testmem HRAflags,HeapNoCopy	; Need to copy?
	jnz	short HRANoCpy		; No, done
	mov	ecx,[edx.HeapByteSize]
	cmp	ecx,[edi.HeapByteSize]
	jbe	short HRADCGotSz
	mov	ecx,[edi.HeapByteSize]
HRADCGotSz:
	push	edi
	push	esi
	mov	esi,edx
	add	esi,SIZE HeapArena
	add	edi,SIZE HeapArena
	shr	ecx,2			; know this is a mult of 4
	cld
	rep	movsd			; Copy old to new
	pop	esi
	pop	edi
HRANoCpy:
	testmem HRAflags,HeapZeroInit	; Need to init new area?
	jz	short HRASetRet 	; No, done
	cmp	edx,edi 		; Block moved?
	jnz	short HRAZINewB 	; Yes
	cmp	esi,[edi.HeapAByteSize] ; Did block grow?
	jae	short HRASetRet 	; No, done
	mov	ecx,[edi.HeapAByteSize]
	jmp	short HRAZIDo

HRAZINewB:
	mov	esi,[edx.HeapAByteSize] ; Old size
	mov	ecx,[edi.HeapAByteSize] ; New size
	cmp	ecx,esi 		; Did we grow?
	jbe	short HRASetRet 	; No, done
HRAZIDo:
	sub	ecx,esi 		; Size of growth
	push	edi
	add	edi,SIZE HeapArena
	add	edi,esi 		; Start of new area
	xor	eax,eax
	cld
	rep	stosb
	pop	edi
HRASetRet:
	cmp	edx,edi 		; Block moved?
	jz	short HRANoFree 	; No, done
	bts	[edx.HeapFlags],HeapFreeBlockBit ; Free old block
	push	edi
	call	HeapCompact		; And compact
	pop	edi
IFDEF DEBUGHEAP
	mov	esi,offset32 HeapHandleList
LookFreeXX:
	cmp	esi,offset32 HeapHandleListEnd
	jb	short ContFreeXX
	debug_out "Couldn't find #edx on list _HeapReallocate grow/replace"
ContFreeXX:
	lodsd
	or	eax,eax
	jz	short LookFreeXX
	cmp	edx,eax
	jne	short LookFreeXX
	mov	dword ptr [esi-4],0
ENDIF
HRANoFree:
IFDEF DEBUG
	mov	eax,HRAEIP
	mov	[edi.HeapEIP],eax
ENDIF
	mov	eax,edi
	add	eax,SIZE HeapArena	; Address of block
HRAOk:

IFDEF DEBUGHEAP
	call	Validate_Heap
ENDIF

	xor	edx,edx
	btr	[MMGRPgFlags],MMGRPF_HeapBusyBit
IFDEF DEBUG
	jc	short HRADB
	debug_out "MMGRPF_HeapBusyBit state error 2 _HeapReAllocate"
HRADB:
ENDIF
HRADone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short HRANoCall2	; No

	VMMCall End_Critical_Section

HRANoCall2:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

HRAFail:
	xor	eax,eax
	jmp	short HRAOk

HRAFailReenter:
	trace_out "MMGRPF_HeapBusyBit state error 1 _HeapReAllocate"
	debug_out "     _HeapReAllocate will fail, probably nested call to HEAP code."
	xor	eax,eax
	xor	edx,edx
	jmp	short HRADone

EndProc _HeapReAllocate


;
; _HeapGetSize(hAddress,flags)
;
;  Get size of a heap block
;
;
BeginProc _HeapGetSize,SERVICE
	enter	0,0

GShAddr equ	dword ptr [ebp+8]
GSflags equ	dword ptr [ebp+12]

	push	esi
	push	edi
	push	ebx

IFDEF DEBUGHEAP
	call	Validate_Heap
ENDIF
IFDEF DEBUG
	call	SchedPageOut
ENDIF

    ;
    ; Validate heap address
    ;
	mov	edx,GShAddr
	sub	edx,SIZE HeapArena		; Point to header
	mov	eax,[edx.HeapFlags]
	and	eax,HeapFlagsSigMask
	cmp	eax,HeapSig

IFDEF DEBUG
	jz	short HGSSigOk
	debug_out "_HeapGetSize bad hAddress #edx"
	jmp	short HGSFail

HGSSigOk:
    ;
    ; Check out flags
    ;
	mov	eax,GSflags
	or	eax,eax
	jz	short HGSD0
	debug_out "_HeapGetSize bad flags = #eax"
HGSD0:
ELSE
	jnz	short HGSFail
ENDIF
    ;
    ; Make sure block is resonable for this operation
    ;
	bt	[edx.HeapFlags],HeapFreeBlockBit

IFDEF DEBUG
	jnc	short HGSD1
	debug_out "_HeapGetSize hAddress is a free block #edx"
HGSD1:
ENDIF

	jc	short HGSFail

	bt	[edx.HeapFlags],HeapFrozenBlockBit

IFDEF DEBUG
	jnc	short HGSD2
	debug_out "_HeapGetSize hAddress is a frozen block #edx"
HGSD2:
ENDIF

	jc	short HGSFail

	mov	eax,[edx.HeapAByteSize]
HGSOk:

IFDEF DEBUGHEAP
	call	Validate_Heap
ENDIF

	xor	edx,edx
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

HGSFail:
	xor	eax,eax
	jmp	short HGSOk

EndProc _HeapGetSize

;
; _HeapFree(hAddress,flags)
;
;  Free a block
;
;
BeginProc _HeapFree,SERVICE
	enter	0,0

HFhAddr equ	dword ptr [ebp+8]
HFflags equ	dword ptr [ebp+12]

	push	esi
	push	edi
	push	ebx
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short HFNoCall1 	; No

	mov	ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
	VMMCall Begin_Critical_Section

HFNoCall1:
	bts	[MMGRPgFlags],MMGRPF_HeapBusyBit
	jc	DEBFAR HFFailReenter

IFDEF DEBUGHEAP
	call	Validate_Heap
ENDIF
IFDEF DEBUG
	call	SchedPageOut
ENDIF

    ;
    ; Validate heap address
    ;
	mov	edx,HFhAddr
	sub	edx,SIZE HeapArena		; Point to header
	mov	eax,[edx.HeapFlags]
	and	eax,HeapFlagsSigMask
	cmp	eax,HeapSig

IFDEF DEBUG
	jz	short HFSigOk
	debug_out "_HeapFree bad hAddress #edx"
IFDEF DEBUGHEAP
	jmp	HFFail
ELSE
	jmp	HFFail
ENDIF

HFSigOk:
    ;
    ; Validate flags
    ;
	mov	eax,HFflags
	or	eax,eax
	jz	short HFD0
	debug_out "_HeapFree bad flags = #eax"
HFD0:
ELSE
	jnz	short HFFail
ENDIF
    ;
    ; Make sure block is reasonable for this operation
    ;
	bt	[edx.HeapFlags],HeapFreeBlockBit

IFDEF DEBUG
	jnc	short HFD1
	debug_out "_HeapFree hAddress is a free block #edx"
HFD1:
ENDIF

IFDEF DEBUGHEAP
	jc	HFFail
ELSE
	jc	short HFFail
ENDIF

	bt	[edx.HeapFlags],HeapFrozenBlockBit

IFDEF DEBUG
	jnc	short HFD2
	debug_out "_HeapFree hAddress is a frozen block #edx"
HFD2:
ENDIF

IFDEF DEBUGHEAP
	jc	HFFail
ELSE
	jc	short HFFail
ENDIF

IFDEF DEBUGHEAP
	call	Validate_Heap
ENDIF

	bts	[edx.HeapFlags],HeapFreeBlockBit    ; Free the block
	call	HeapCompact
	mov	eax,1
HFOk:
IFDEF DEBUGHEAP
	or	eax,eax
	jz	short NoHandFr
	push	eax

	mov	edx,HFhAddr
	sub	edx,SIZE HeapArena
	mov	esi,offset32 HeapHandleList
LookFree:
	cmp	esi,offset32 HeapHandleListEnd
	jb	short ContFree
	debug_out "Couldn't find #edx on list _HeapFree"
ContFree:
	lodsd
	or	eax,eax
	jz	short LookFree
	cmp	edx,eax
	jne	short LookFree
	mov	dword ptr [esi-4],0
	pop	eax
NoHandFr:
	call	Validate_Heap
ENDIF
	xor	edx,edx
	btr	[MMGRPgFlags],MMGRPF_HeapBusyBit
IFDEF DEBUG
	jc	short HFDB
	debug_out "MMGRPF_HeapBusyBit state error 2 _HeapFree"
HFDB:
ENDIF
HFDone:
	cmp	[MMGR_InitComplete],0	; Call?
	jz	short HFNoCall2 	; No

	VMMCall End_Critical_Section

HFNoCall2:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

HFFail:
	xor	eax,eax
IFDEF DEBUGHEAP
	jmp	HFOk
ELSE
	jmp	short HFOk
ENDIF

HFFailReenter:
	trace_out "MMGRPF_HeapBusyBit state error 1 _HeapFree"
	debug_out "     _HeapFree will fail, probably nested call to HEAP code."
	xor	eax,eax
	jmp	short HFDone

EndProc _HeapFree

;
; HeapCompact - Compact the heap after a free
;
; edx points to a heap block that was just freed
;
; Destroys EAX,EBX,ECX,EDX,ESI,EDI
;	Entire Heap may get freed by this call.
;
BeginProc  HeapCompact

IFDEF DEBUG
	bt	[edx.HeapFlags],HeapFreeBlockBit	; Block free?
	jc	short HComD0
	debug_out "HeapCompact hAddress block is not free #edx"
	jmp	HComDone

HComD0:
ENDIF
    ;
    ; Do Backward compaction of adjacent free blocks
    ;
HComBack:
	bt	[edx.HeapFlags],HeapFirstBlockBit	; First block?
	jc	short HComFor				; Yes no back compact
	mov	eax,[edx.HeapPrevBlock]
	bt	[eax.HeapFlags],HeapFreeBlockBit	; Prev Block free?
	jnc	short HComFor				; No, no back compact
	xchg	edx,eax 				; Me eax, prev edx
	mov	ecx,[eax.HeapFlags]
	mov	esi,eax
	mov	eax,[eax.HeapByteSize]
	add	eax,SIZE HeapArena			; Size of Compct block
	add	[edx.HeapByteSize],eax			; Added to Prev
	or	[edx.HeapFlags],ecx			; Transfer LastBlockBit
	bt	ecx,HeapLastBlockBit			; Is prev new last?
	jc	short HComFor				; Yes, no link fix.
	add	eax,esi 				; Next block
	mov	[eax.HeapPrevBlock],edx 		; Fix his back link
    ;
    ; Do forward compaction of adjacent free blocks
    ;
HComFor:
	bt	[edx.HeapFlags],HeapLastBlockBit	; Last block?
	jc	short HComShrink			; Yes, no forw compact
	mov	eax,[edx.HeapByteSize]
	lea	eax,[eax.edx+SIZE HeapArena]
	bt	[eax.HeapFlags],HeapFreeBlockBit	; Next Block free?
	jnc	short HComShrink			; No, no forw compact
	mov	ecx,[eax.HeapFlags]
	mov	esi,eax
	mov	eax,[eax.HeapByteSize]
	add	eax,SIZE HeapArena			; Size of Compct block
	add	[edx.HeapByteSize],eax			; Added to me
	or	[edx.HeapFlags],ecx			; Transfer LastBlockBit
	bt	ecx,HeapLastBlockBit			; Am I new last?
	jc	short HComShrink			; Yes, no link fix.
	add	eax,esi 				; Next block
	mov	[eax.HeapPrevBlock],edx 		; Fix his back link

    ;
    ; Check to see if we can shrink the heap size down
    ;
HComShrink:
	bt	[edx.HeapFlags],HeapLastBlockBit	; Last block?
	jnc	short HComDone				; No, done
	mov	edi,[edx.HeapByteSize]
	add	edi,SIZE HeapArena
	cmp	edi,4096		; More than a page?
	jb	short HComDone		; No, done

IFDEF DEBUG
	mov	ecx,edi
	add	ecx,edx
	and	ecx,00000FFFH		; Better be page aligned!!!!
	jz	short HComD1
	debug_out "HeapCompact heap end is not page aligned #ecx"
HComD1:
ENDIF
	mov	esi,edi 		; Number of bytes free at end
	shr	edi,12			; Free this many pages
	push	edx
	VMMCall _PageGetSizeAddr,<[HeapGHandle],0>
	pop	edx
	sub	eax,edi 		; New size of heap/Free Whole Heap?
	jbe	short HComFreeHeap	; Yup.
	push	edx
	mov	ecx,[edx.HeapPrevBlock]
	push	ecx
	VMMCall _PageReAllocate,<[HeapGHandle],eax,PageFrmHeap> ; Shrink heap
	pop	ecx			; Prev block
	pop	edx			; Former Last block
	and	esi,00000FFFH		; New size of block/ Exact free?
	jz	short HComNewLast	; Yes
	sub	esi,SIZE HeapArena	; Size left in edx block
	jb	short HComNewLastAdd	; No room for arena, tack onto prev block
	mov	[edx.HeapByteSize],esi
HComDone:
	ret

HComNewLastAdd:
	add	esi,SIZE HeapArena	; Recover size
	add	[ecx.HeapByteSize],esi
HComNewLast:
	bts	[ecx.HeapFlags],HeapLastBlockBit ; New Last
	jmp	short HComDone


HComFreeHeap:
IFDEF DEBUG
	bt	[edx.HeapFlags],HeapFirstBlockBit	; Better be first block too.
	jc	short HComD2
	debug_out "HeapCompact Free Heap when block is not First #edx"
HComD2:
ENDIF
	VMMCall _PageFree,<[HeapGHandle],PageFrmHeap>
	mov	[HeapGHandle],0
	mov	[HeapGBase],0
	jmp	short HComDone

EndProc HeapCompact


;
; _AllocateBytes(nbytes,flags)
;
;  Allocate a "small" block
;
; NOTE WARNING DANGER DANGER!!!!!!!! This routine is called at interrupt time
;
;
BeginProc _AllocateBytes,PUBLIC
	enter	0,0

ABnbyts equ	dword ptr [ebp+8]
ABflags equ	dword ptr [ebp+12]

	push	esi
	push	edi
	push	ebx
	pushfd
	cli

IFDEF DEBUGHEAP
	call	Validate_Heap
ENDIF


	cmp	[AllocByteInit],0
IFDEF DEBUG
	jnz	short ABD000
	debug_out "_AllocateBytes called before initialized!!!!"
ABD000:
ENDIF
	jz	ABFail

	mov	esi,ABnbyts
    ;
    ; Round size up to mult of 4 to get true size
    ;
	add	esi,3
	and	esi,11111111111111111111111111111100B

IFDEF DEBUG
	mov	eax,ABflags
	test	eax,(NOT(HeapZeroInit))
	jz	short ABD0
	debug_out "_AllocateBytes bad flags = #eax"
ABD0:
	or	esi,esi
	jnz	short ABD1
	debug_out "_AllocateBytes bad count = #esi"
ABD1:
ENDIF
    ;
    ; Check for zero size and ignore it
    ;
	or	esi,esi
	jz	DEBFAR ABFail
	mov	ecx,ALLOCBYTESNUMBLKS
	mov	edx,offset32 AllocBytesBlks
ABAlloLp:
	cmp	esi,[edx.AllocateBytesCnt]
	jbe	short ABFromBlock
	add	edx,SIZE AllocBytesStruc
	loop	ABAlloLp
	debug_out "AllocateBytes, no blocks large enough, increase ALLOCBYTESLOWWATER"
	jmp	DEBFAR ABFail

ABFromBlock:
	mov	edi,[edx.AllocateBytesBase]
	add	[edx.AllocateBytesBase],esi
	sub	[edx.AllocateBytesCnt],esi
IFDEF DEBUG
	jnc	short AB10
	debug_out "_AllocateBytes Count underflow block #edx"
AB10:
ENDIF
    ;
    ; Check lowwater mark.......
    ;
	mov	ecx,ALLOCBYTESNUMBLKS
	mov	edx,offset32 AllocBytesBlks
ABChkLwLp:
	cmp	[edx.AllocateBytesCnt],ALLOCBYTESLOWWATER
	jae	short ABNoGrow
	add	edx,SIZE AllocBytesStruc
	loop	ABChkLwLp
    ;
    ; Sched a grow
    ;
	bts	[MMGRPgFlags],MMGRPF_ABNeedGrowBit ; Already growing?
	jc	short ABNoGrow			   ; Yes
	push	esi

	VMMCall Get_SYS_VM_Handle

	mov	eax, Low_Pri_Device_Boost
	mov	ecx, PEF_Wait_For_STI + PEF_Wait_Not_Crit + PEF_Always_Sched
;;;;	    xor     edx, edx		    ; No ref data
	mov	esi, offset32 AllocateBytesGrow

	VMMCall Call_Priority_VM_Event

	pop	esi
ABNoGrow:
	popfd				; enable ints is OK now
	mov	eax, edi		; Addr of block to eax
    ;
    ; Check for zero init.
    ;
	testmem ABflags,HeapZeroInit
	jz	short ABDone
	push	edi
	xor	eax,eax
	mov	ecx,esi
	shr	ecx,2			; know this is a mult of 4
	cld
	rep	stosd
	pop	eax
ABDone:

IFDEF DEBUGHEAP
	call	Validate_Heap
ENDIF

	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

ABFail:
	Debug_Out "Failed allocate bytes"
	popfd
	xor	eax,eax
	jmp	short ABDone

EndProc _AllocateBytes

;**
;
; AllocateBytesGrow - Proceedure called to grow AllocateBytes blocks
;
; ENTRY:
;	None
; EXIT:
;	None
; USES:
;	ALL but SEGS and EBP
;
BeginProc AllocateBytesGrow, PUBLIC

	pushfd
	xor	esi,esi
	xchg	esi,[ABGTimeOutHnd]

	VMMCall Cancel_Time_Out
    ;
    ; Call to HeapAllocate may blow if heap needs to be grown to do it
    ;
	VxDcall PageSwap_Get_Version

	or	eax, eax		; Q: Is PageSwap installed?
	jz	SHORT ABG_OK		;    N:

	VxDcall PageSwap_Test_IO_Valid

	jc	short ABG_Sched_Time_Out
ABG_OK:

	VMMCall _HeapAllocate,<HEAPSMALLALLO,HeapFrezeAllo>
	or	eax,eax 		; Worked?
IFDEF DEBUG
	jnz	short ABG10
	debug_out "Attempt to grow AllocateBytes POOL failed"
ABG10:
ENDIF
	jz	short ABGDone		; Nope
	cli
	mov	ecx,ALLOCBYTESNUMBLKS
	mov	edx,offset32 AllocBytesBlks
	mov	ebx,edx
ABGLp:
	cmp	[edx.AllocateBytesCnt],0  ; Free?
	jz	short ABGThisOne	; Yes, use him
	mov	esi,[ebx.AllocateBytesCnt]
	cmp	esi,[edx.AllocateBytesCnt]
	jbe	short ABGGotMin
	mov	ebx,edx 		; Set new MIN sized guy to replace
ABGGotMin:
	add	edx,SIZE AllocBytesStruc
	loop	ABGLp
	mov	edx,ebx 		; Forget smallest one
ABGThisOne:
	mov	[edx.AllocateBytesBase],eax
	mov	[edx.AllocateBytesCnt],HEAPSMALLALLO
ABGDone:
	btr	[MMGRPgFlags],MMGRPF_ABNeedGrowBit ; All done.
ABGDoneNoClr:
	popfd
	ret

ABG_Sched_Time_Out:
	mov	eax, 1000		    ; Retry every second
	mov	esi,offset32 ABG_TimeOut
;;;;	    xor     edx,edx		    ; No ref data

	VMMCall Set_Global_Time_Out

	mov	[ABGTimeOutHnd],esi
	jmp	short ABGDoneNoClr

EndProc AllocateBytesGrow

BeginProc ABG_TimeOut

	mov	[ABGTimeOutHnd],0
	testmem [MMGRPgFlags],MMGRPF_ABNeedGrow
	jz	short ABG_TODone
	call	AllocateBytesGrow
ABG_TODone:
	ret

EndProc ABG_TimeOut

IFDEF DEBUGHEAP

BeginProc Validate_Heap

	pushad
	pushfd

	mov	eax,[HeapGHandle]
	or	eax,eax 		; Have a heap?
	jz	HeapOK
	mov	edx,[HeapGBase]
	mov	ebx,edx
	mov	esi,offset32 HeapHandleList
	bt	[edx.HeapFlags],HeapFreeBlockBit
	jc	short ScanLoopSkip
GetFrstLP:
	cmp	esi,offset32 HeapHandleListEnd
	jb	short VHOk1
	debug_out "Failed to find first handle Validate_Heap"
VHOk1:
	cld
	lodsd
	or	eax,eax
	jz	short GetFrstLP
	mov	edi,eax
ScanLoop:
	cmp	edx,edi
	je	short VHOK
	debug_out "Missed heap areana #edi, got #edx, prev #ebx Validate_Heap"
VHOK:
ScanLoopSkip:
	mov	eax,[edx.HeapFlags]
	and	eax,HeapFlagsSigMask
	cmp	eax,HeapSig
	jz	short VHSigOk
	debug_out "Pointing at trashed heap arena #edx Prev #ebx Validate_Heap"
VHSigOk:
	test	[edx.HeapFlags],(NOT(HeapFlagsSigMask+HeapFreeBlock+HeapLastBlock+HeapFirstBlock+HeapFrozenBlock))
	jz	short FlgsOK
	debug_out "heap arena #edx Prev #ebx invalid flags set Validate_Heap"
FlgsOK:

VHNxtBlk:
	mov	ebx,edx
	bt	[edx.HeapFlags],HeapLastBlockBit ; End of heap?
	jc	short CheckTail
	add	edx,[edx.HeapByteSize]		; Next item
	add	edx,SIZE HeapArena
	cmp	[edx.HeapPrevBlock],ebx
	jz	short BackLnkOK
	mov	ecx,[edx.HeapPrevBlock]
	debug_out "Back link incorrect #edx, is #ecx, should be #ebx"
BackLnkOK:
	bt	[edx.HeapFlags],HeapFreeBlockBit
	jc	ScanLoopSkip
FindNext:
	cmp	esi,offset32 HeapHandleListEnd
	jb	short VHOk2
	debug_out "Failed to find handle #edx, Prev #ebx Validate_Heap"
VHOk2:
	cld
	lodsd
	or	eax,eax
	jz	short FindNext
	mov	edi,eax
	jmp	ScanLoop

CheckTail:
	cmp	esi,offset32 HeapHandleListEnd
	jae	short HeapOK
	cld
	lodsd
	or	eax,eax
	jz	short CheckTail
	debug_out "Hit Last Missed #eax, prev #ebx Validate_Heap"
HeapOK:
	popfd
	popad
	ret

EndProc Validate_Heap

ENDIF

VMM_CODE_ENDS

VMM_ICODE_SEG

;**
;
; InitializeAllocBytes - Initialize AllocateBytes call
;
; ENTRY:
;	None
; EXIT:
;	Carry Set
;	    Error, Insuff memory
;	Carry Clear
;	    OK
; USES:
;	C Standard
;
BeginProc InitializeAllocBytes,PUBLIC

	VMMCall _HeapAllocate,<HEAPSMALLALLO,HeapFrezeAllo>
	or	eax,eax 		; Worked?
	jz	short IABFail		; No, fail
	pushfd
	cli
	mov	edx,offset32 AllocBytesBlks
	mov	[edx.AllocateBytesBase],eax
	mov	[edx.AllocateBytesCnt],HEAPSMALLALLO
	inc	[AllocByteInit]
	popfd
	clc
	ret

IABFail:
	debug_out "Could not initialize AllocateBytes"
	stc
	ret

EndProc InitializeAllocBytes

VMM_ICODE_ENDS

END
