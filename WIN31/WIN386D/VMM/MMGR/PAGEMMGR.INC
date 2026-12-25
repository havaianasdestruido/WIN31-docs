;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Title:    MMGR Win386 memory manager
;
;   Module:   PAGEMMGR.INC - Private page eguates and structures
;
;   Version:  0.00
;
;   Date:     4/21/88
;
;   Author: ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   04/21/88  0.00
;
;******************************************************************************

;
; Hold over from old days
;
MAX_PAGES	EQU	4096		; 16 Meg worth of pages

.errnz	 (MAX_PAGES AND 03FFh)		; Must be mult of 1024 (4 Meg)

;
; Page Directory index of start of phys linear region (4Meg per index)
;
PHYLINEARBASEPAGEDIRINDX EQU 1

.erre PHYLINEARBASEPAGEDIRINDX LT 32

;
; One > the max possible phys page #. NOTE THAT THIS CANNOT BE CHANGED!!!!!!
;     The setting of this equate is determined by the way the x86 processors
;     work, not a programatic selection.
;
MAX_PSBL_PHYS_PG_CNT	equ	100000h

;
; Size of the _InitializeMemoryManager PD bit index array
;
PHYSLINBITARRSZ EQU	1024		; 1024 entries in the page directory

;
; Defines the default size of linear address space overcommit.
; We multiply this times the number of free pages and round it up to
; a multiple of 4 meg to determine the size of the linear address region.
;
INIT_OVER_COMMIT EQU	4

;
; Defines the number of UNLOCKED pages we must have at any given time to
;  prevent demend page trashing.
;
MMGR_UNLOCK_RESERVE   equ 6

;
; Defines the default number of PageSwap_Outs we will do in Alloc_Demand_Page
;    One page satisfies the PageSwap_In, rest go on the free list.
;
MMGR_PAGEOUT_CNT      equ 1

;
; Only the low 110h entries in the first page table in the page directory
;   are used (V86 addressable area). We use part of the balance of
;   1024 - 110h = 752 entries to form the FTEV86MapList list of VMs and
;   VM locations where a page is mapped into V86.
;
; This equate defines the offset IN PTEs from the base of the V86 page
;   table where this region starts. In other words the "VM alias" for
;   V86 page 0 is at PTE V86MAPALIASBASE, or offset V86MAPALIASBASE * 4
;   in the VM page table.
;
V86MAPALIASBASE equ	180h		; Start at offset 1.50 Meg
;
; We use another part of SYS VM page table to form the V86 RING 0 INT
; address range area. This is only done in the SYS VM. This is another
; 110h entries which is used to set an "always present" map of the global
; V86 memory.
;
RING0SYSMAPBASE equ	2C0h		; Start at offset 2.75 Meg

;
; bits of MMGRPgFlags defined in mem_heap.asm
;
MMGRPF_HeapBusy 	equ	00000000000000000000000000000001b
MMGRPF_HeapBusyBit	equ	0		; Heap service is in progress
MMGRPF_ABNeedGrow	equ	00000000000000000000000000000010b
MMGRPF_ABNeedGrowBit	equ	1		; Need to grow AllocateBytes
MMGRPF_WantPgOut	equ	00000000000000000000000000000100b
MMGRPF_WantPgOutBit	equ	2		; .MO debug request in requested
MMGRPF_PgOutBusy	equ	00000000000000000000000000001000b
MMGRPF_PgOutBusyBit	equ	3		; .MO debug request in progress
MMGRPF_PagerBusy	equ	00000000000000000000000000010000b
MMGRPF_PagerBusyBit	equ	4		; Page out/in in progress
MMGRPF_GFPRecall	equ	00000000000000000000000000100000b
MMGRPF_GFPRecallBit	equ	5		; DEBUG only: nested get free
						;	page semaphore
MMGRPF_PSPhys		equ	00000000000000000000000001000000b
MMGRPF_PSPhysBit	equ	6		; PageSwap supports Phys addr
						;   chng on page in/out
MMGRPF_LRUBusy		equ	00000000000000000000000010000000b
MMGRPF_LRUBusyBit	equ	7		; LRU list is being manipulated

; ---------------------------------------------------
;
; PageFTE structure. There is one of these for each page in the MMGR linear
;  region under the MMGRs control.
;
; ---------------------------------------------------
PageFTE struc

    FTEPhysEntry    dd	    ?		; Phys addr of page with type
    FTEV86MapList   dd	    ?		; Linked list of V86 maps
    FTELockCnt	    dw	    ?		; Lock count
    FTEFlags	    db	    ?		; Flags
    FTEHiLnkNibs    db	    ?		; High nibbles of LRU links Next in
					;   Low nibble, Prev in high nibble
    FTENextLRULow   dw	    ?		; Low word of Prev LRU link
    FTEPrevLRULow   dw	    ?		; Low word of Next LRU link

PageFTE ends

;
; The LRU links contain indexes into the PhysToFTEMapPtr array, thus these
;   links link present, unlocked (pageable) FTEs together into a list via
;   their current physical address.
;

;
; Fields if FTE is PageFree AND PageFreeSent
;
FTEFreeSize	equ	FTELockCnt		; Size of this Free page block
FTEFreePrev	equ	WORD PTR FTEPhysEntry	; Count of FTEs (Pages) to
						;  preceeding PageFreeSent FTE.
						;  == 0 if this FTE is start of
						;  free sentinal chain.
FTEFreeNext	equ	WORD PTR FTEPhysEntry+2 ; Count of FTEs (Pages) to
						;  next PageFreeSent FTE.
						;  == 0 if this FTE is end of
						;  free sentinal chain.

IFDEF SENTPARANOID
    IF1
	%OUT SENTPARANOID IS ENABLED
    ENDIF
ENDIF
IFDEF NOISY
    IF1
	%OUT NOISY IS ENABLED
    ENDIF
ENDIF
;
; Bit definitions for FTEFlags
;
PageZrSwpIn	equ	00000001B
PageZrSwpInBit	equ	0		; Page is to be zeroed when made present
PageFreeSent	equ	00000010B
PageFreeSentBit equ	1		; Page is a free region sentinal
					;  PageFree MUST ALSO BE SET!!!!!!!
PageFree	equ	00000100B
PageFreeBit	equ	2		; Page is free
PageFixedPg	equ	00001000B
PageFixedPgBit	equ	3		; Page is FIXED (cannot be unlocked)
PageV86Maped	equ	00010000B
PageV86MapedBit equ	4		; Page has been mapped into V86 memory
PageFirstIn	equ	00100000B
PageFirstInBit	equ	5		; Bit is set when not present demand
					;  Page is created.
					;  Bit is reset when tested on page in
PagePgOut	equ	01000000B
PagePgOutBit	equ	6		; Page has been paged out at some time
PageBeenDrty	equ	10000000B
PageBeenDrtyBit equ	7		; Page has been dirty at some time

.erre	PageZrSwpIn	EQ	PageZeroInit
.erre	PageFixedPg	EQ	PageFixed
.erre	PageFirstIn	EQ	PageZeroReInit


;
; Macro for extracting the next link from a PageFTE.
;
; EXIT:
;	Input register set to next link
;	Carry Set
;	    FTE is LAST (no next link)
;	Carry Clear
;	    FTE is not LAST
;
; USES: Input register, FLAGS
;
ExtractFTENextLink MACRO FTE_Register
	LOCAL	LastFTE
	LOCAL	OkFTE
IFDEF	DEBUG
	Assert_PFT_Entry FTE_Register
	jnc	short OkFTE
	debug_out "Bad FTE #FTE_Register ExtractFTENextLink"
OkFTE:
ENDIF
	cmp	FTE_Register,[FTELRULast]
	stc				; Assume LAST
	je	short LastFTE		; Is last, carry set
	push	dword ptr [FTE_Register.FTENextLRULow]
	and	dword ptr [esp],0000FFFFh
	movzx	FTE_Register,[FTE_Register.FTEHiLnkNibs]
	and	FTE_Register,0000000Fh
	shl	FTE_Register,16
	or	FTE_Register,dword ptr [esp]	; Clears carry
	add	esp,4
LastFTE:
	ENDM


;
; Macro for following the next LRU link from a PageFTE.
;
; EXIT:
;	Input register set to next FTE
;	Carry Set
;	    Input FTE is LAST (no next link)
;	Carry Clear
;	    Input FTE was not LAST, input reg set to Next FTE
;
; NOTE that the input register is destructed even if carry is set
;
; USES: Input register, FLAGS
;
FollowFTENextLink MACRO FTE_Register
	LOCAL	LastFTE
	LOCAL	OkFTE

	ExtractFTENextLink  FTE_Register

	jc	short LastFTE
	shl	FTE_Register,2		; 4 bytes per entry in PhysToFTEMapPtr
	add	FTE_Register,[PhysToFTEMapPtr]
	mov	FTE_Register,dword ptr [FTE_Register]
IFDEF DEBUG
	Assert_PFT_Entry FTE_Register
	jnc	short OkFTE
	debug_out "Bad FTE #FTE_Register FollowFTENextLink"
OkFTE:
ENDIF
	clc
LastFTE:
	ENDM


;
; Macro for setting the next link of a PageFTE.
;
; ENTER:
;	FTE_Register -> FTE
;	LinkValDwReg	contains link value DWORD register (EAX)
;	LinkValWReg	contains link value WORD register (AX)
;	LinkValLbReg	contains link value Low Byte register (AL)
;
;	NOTE that the LinkVal register must be EAX,EBX,ECX, or EDX
;		since it must be an 8 bit splittable register
;
; EXIT:
;	None
;
; USES: LinkVal??Reg, FLAGS
;
SetFTENextLink MACRO FTE_Register,LinkValDwReg,LinkValWReg,LinkValLbReg
	LOCAL	OkFTE
IFDEF	DEBUG
	Assert_PFT_Entry FTE_Register
	jnc	short OkFTE
	debug_out "Bad FTE #FTE_Register SetFTENextLink"
OkFTE:
ENDIF
	and	LinkValDwReg,000FFFFFh
	mov	[FTE_Register.FTENextLRULow],LinkValWReg
	shr	LinkValDwReg,16
	and	[FTE_Register.FTEHiLnkNibs],0F0h
	or	[FTE_Register.FTEHiLnkNibs],LinkValLbReg
	ENDM


;
; Macro for extracting the prev link from a PageFTE.
;
; EXIT:
;	Carry Set
;	    FTE is FIRST (no prev link)
;	Carry Clear
;	    FTE is not FIRST
;
; USES: Input register, FLAGS
;
ExtractFTEPrevLink MACRO FTE_Register
	LOCAL	FirstFTE
	LOCAL	OkFTE
IFDEF	DEBUG
	Assert_PFT_Entry FTE_Register
	jnc	short OkFTE
	debug_out "Bad FTE #FTE_Register ExtractFTEPrevLink"
OkFTE:
ENDIF
	cmp	FTE_Register,[FTELRUFirst]
	stc				; Assume First
	je	short FirstFTE
	push	dword ptr [FTE_Register.FTEPrevLRULow]
	and	dword ptr [esp],0000FFFFh
	movzx	FTE_Register,[FTE_Register.FTEHiLnkNibs]
	shr	FTE_Register,4
	shl	FTE_Register,16
	or	FTE_Register,dword ptr [esp]	; Clears carry
	add	esp,4
FirstFTE:
	ENDM

;
; Macro for following the prev LRU link from a PageFTE.
;
; EXIT:
;	Input register set to prev FTE
;	Carry Set
;	    Input FTE is FIRST (no prev link)
;	Carry Clear
;	    Input FTE was not FIRST, input reg set to prev FTE
;
; NOTE that the input register is destructed even if carry is set
;
; USES: Input register, FLAGS
;
FollowFTEPrevLink MACRO FTE_Register
	LOCAL	FirstFTE
	LOCAL	OkFTE

	ExtractFTEPrevLink  FTE_Register

	jc	short FirstFTE
	shl	FTE_Register,2		; 4 bytes per entry in PhysToFTEMapPtr
	add	FTE_Register,[PhysToFTEMapPtr]
	mov	FTE_Register,dword ptr [FTE_Register]
IFDEF DEBUG
	Assert_PFT_Entry FTE_Register
	jnc	short OkFTE
	debug_out "Bad FTE #FTE_Register FollowFTEPrevLink"
OkFTE:
ENDIF
	clc
FirstFTE:
	ENDM

;
; Macro for setting the Prev link of a PageFTE.
;
; ENTER:
;	FTE_Register -> FTE
;	LinkValDwReg	contains link value DWORD register (EAX)
;	LinkValWReg	contains link value WORD register (AX)
;	LinkValLbReg	contains link value Low Byte register (AL)
;
;	NOTE that the LinkVal register must be EAX,EBX,ECX, or EDX
;		since it must be an 8 bit splittable register
;
; EXIT:
;	None
;
; USES: LinkVal??Reg, FLAGS
;
SetFTEPrevLink MACRO FTE_Register,LinkValDwReg,LinkValWReg,LinkValLbReg
	LOCAL	OkFTE
IFDEF	DEBUG
	Assert_PFT_Entry FTE_Register
	jnc	short OkFTE
	debug_out "Bad FTE #FTE_Register SetFTEPrevLink"
OkFTE:
ENDIF
	and	LinkValDwReg,000FFFFFh
	mov	[FTE_Register.FTEPrevLRULow],LinkValWReg
	shr	LinkValDwReg,16
	shl	LinkValDwReg,4
	and	[FTE_Register.FTEHiLnkNibs],00Fh
	or	[FTE_Register.FTEHiLnkNibs],LinkValLbReg
	ENDM


; ---------------------------------------------------
;
; HandleHead structure. There is one of these for each handle allocated.
;   These structures are allocated off the heap.
;
; Handles associated with each VM are linked into a double linked list
;   whose header pointer is in the control block. This makes it possible
;   to enumerate all handles associated with a VM.
;
; Handles associated with the system are linked into a double linked list
;   whose header pointer is Sys_Handle_list. This makes it possible
;   to enumerate all handles associated with the system. NOTE:
;   VMM_PG_List VM_Low_PG_list VMM_Init_PG_List PHYSLIN_PG_List physical
;   page lists must also be enumerated since these pages are also system
;   memory.
;
; ---------------------------------------------------
IFDEF DEBUG
HandleSig	equ	041525253h
ENDIF

PageHndHeader struc

    IFDEF DEBUG
    PgHndSig	    dd	    HandleSig
    PgEIP	    dd	    ?
    ENDIF
    HandVMHand	    dd	    -1		; VM handle of handle (0 if SYS)
    HandFTEPtr	    dd	    ?		; Pointer to first PageFTE of handle
    HandListFlink   dd	    ?		; Forward handle link
    HandListBlink   dd	    ?		; Backward handle link
    HandSize4k	    dd	    ?		; Size of handle in 4k pages

PageHndHeader ends

;
; Macro for validating FTE address. Is it validly aligned,
;    offset from PageFTE_Base is a multiple of SIZE PageFTE
;    NOTE: Assumes value has been range checked >= PageFTE_Base
;
; Carry clear if valid
; Carry set if invalid
;
; USES: Flags
;
.erre	(SIZE PageFTE) EQ 16
PageFTEValidTest MACRO FTE_Register
	LOCAL	BadFTE
	push	eax
	mov	eax,FTE_Register
	sub	eax,[PageFTE_Base]
	jc	short BadFTE
	test	eax,0000000Fh		; Low 4 bits must be zero (mult of 16)
	stc
	jnz	short BadFTE
	clc
BadFTE:
	pop	eax
	ENDM


;
; Macro for converting a PageFTE index (0 based) into size in bytes
;
;	All this does is multiply by SIZE PageFTE
;
; USES: Input register, FLAGS
;
.erre	(SIZE PageFTE) EQ 16
PageFTEIndextoSz MACRO Index_Register
	shl	Index_Register,4
	ENDM


;
; Macro for converting a size into a PageFTE index (0 based)
;
;	All this does is divide by SIZE PageFTE
;
; USES: Input register, FLAGS
;
.erre	(SIZE PageFTE) EQ 16
SztoPageFTEIndex MACRO Index_Register
	shr	Index_Register,4
	ENDM

;
; Macro for converting PageFTE index (0 based) into its coresponding PageFTE
;   structure pointer
;
;
; USES: Flags , input register
;
PageFTEIndxToPtr MACRO Index_Reg
	PageFTEIndextoSz Index_Reg		; X size of PageFTE entry
	add	Index_Reg,[PageFTE_Base]	; Plus base
	ENDM


;
; Macro for PFT entry verification
;
;  Makes sure register points to a PageFTE structure
;
; Carry clear if valid
; Carry set if invalid
;
; USES: Flags
;
Assert_PFT_Entry MACRO PFT_Register
	LOCAL	Bad_PFT
	cmp	PFT_Register,[PageFTE_Base]
	jb	short Bad_PFT			; Carry set if jump
	cmp	PFT_Register,[EndFTEs]
    ;
    ; The result is jae  short Bad_PFT. We will CMC. If carry is now set,
    ;	result was AE
    ;
	cmc
IFDEF DEBUG
	jc	short Bad_PFT
	PageFTEValidTest PFT_Register
ENDIF
Bad_PFT:
	ENDM


;
; Macro for handle verification
;
;  Checks the argument to make sure it is a Memory Handle
;
; Carry clear if valid
; Carry set if invalid
;
; USES: Flags
;
Assert_Mem_Handle MACRO Handle_Register
	LOCAL	Bad_Hand
	push	eax
IFDEF DEBUG
	cmp	[Handle_Register.PgHndSig],HandleSig
	stc
	jnz	short Bad_Hand
ENDIF
	mov	eax,[Handle_Register.HandFTEPtr]
	Assert_PFT_Entry eax
IFDEF DEBUG
	jc	short Bad_Hand
	bt	[eax.FTEFlags],PageFreeBit
ENDIF
Bad_Hand:
	pop	eax
	ENDM


;
; Macro for converting Physical address into its coresponding PageFTE structure
;   pointer
;
; Carry clear if valid
; Carry set if invalid
;
; USES: Flags , input register
;
PhysAddrToFTEPtr MACRO Phys_Register
	LOCAL	NotFTE
	shr	Phys_Register,12
	cmp	Phys_Register,[SzPhysToFTE]	; JAE to BAD
	cmc					; Change JAE to JB
	jc	short NotFTE
	shl	Phys_Register,2 		; Page number * 4 bytes per page
	add	Phys_Register,[PhysToFTEMapPtr] ; Point to dword in array
	mov	Phys_Register,dword ptr [Phys_Register] ; Fetch it
	Assert_PFT_Entry Phys_Register
NotFTE:
	ENDM


;
; Macro for converting a PageFTE pointer into its coresponding linear adress.
;
;    NOTE: Assumes value has been validated as part of a page handle
;
; USES: Input register, FLAGS
;
PageFTEtoLmap MACRO LinAddr_Register
	sub	LinAddr_Register,[PageFTE_Base]
	SztoPageFTEIndex LinAddr_Register	; Page index into map region
	shl	LinAddr_Register,12		; Byte index in map region
	add	LinAddr_Register,[PageMgrMapBase] ; To linear address
	ENDM


;
; Macro for converting a linear address into its coresponding PageFTE
;	pointer
;
;    NOTE: Assumes value has been validated as part of a page handle
;
; USES: Input register, FLAGS
;
LmaptoPageFTE MACRO LinAddr_Register
	sub	LinAddr_Register,[PageMgrMapBase] ; To linear address
    ; NOTE DO NOT COMBINE!!!!! MUST ZERO LOW 12 BITS to align lin addr
	shr	LinAddr_Register,12		; Page index into map region
	PageFTEIndextoSz LinAddr_Register	; Times size of PageFTE
	add	LinAddr_Register,[PageFTE_Base]
	ENDM


;
; Macro for converting a PageFTE pointer into its coresponding linear adress
;	PTE pointer
;
;    NOTE: Assumes value has been validated as part of a page handle
;
; USES: Input register, FLAGS
;
PageFTEtoPTEmap MACRO PTE_Register
	sub	PTE_Register,[PageFTE_Base]
	SztoPageFTEIndex  PTE_Register		; Page index into map region
	shl	PTE_Register,2			; 4 bytes per PTE
	add	PTE_Register,[PageMgrMapPTEOff] ; To PTE address
	ENDM

;
; Macro for converting a 4k V86 page number into the linear address
;	of the V86 Alias entry for the page
;
;   NOTE that this routine ASSUMES VM wrap is OFF, it is up to the
;	 caller to worry about the wrap state before using this.
;
; Carry clear if ptr returned
; Carry set if invalid (bad V86 page #)
;
; USES: Input register, FLAGS
;
V86PgToAliasPtr MACRO Page_Register,VMHandleReg
	LOCAL	BadPg
	Assert_VM_Handle VMHandleReg
IFDEF DEBUG
	cmp	Page_Register,110h	; Is JAE error
	cmc				; JAE -> JB so carry is set
	jc	short BadPg
ENDIF
	add	Page_Register,V86MAPALIASBASE
	shl	Page_Register,2 	; * 4 bytes per entry
	add	Page_Register,VMHandleReg
	sub	Page_Register,1000h	; VM PTE is one page before VM handle
					; NOTE this instruction clears carry
BadPg:
	ENDM

;
; Macro for converting the linear address of a V86 Alias entry (in EBX) into
;	its associated VM handle
;
;   NOTE that this routine ASSUMES entry register is EBX
;
; Carry clear if EBX = VM handle
; Carry set if invalid (INVALID VM handle)
;
; USES: EBX, FLAGS
;
AliasPtrToVMHnd MACRO
	and	ebx,0FFFFF000h
	add	ebx,1000h		; VM PTE is one page before VM handle
	VMMCall Validate_VM_Handle
	ENDM

;
; Macro for converting the linear address of a V86 Alias entry into
;	its associated V86 page number
;
; Carry clear if page # returned
; Carry set if invalid (INVALID VM handle, bad ptr)
;
; USES: input register, FLAGS
;
AliasPtrToV86Pg MACRO AliasPt_Register
	LOCAL	BadPtr
	push	AliasPt_Register
	push	ebx
	mov	ebx,AliasPt_Register
	AliasPtrToVMHnd
	pop	ebx
	pop	AliasPt_Register
	jc	short BadPtr
	and	AliasPt_Register,00000FFFh	; Mask to PTE offset
IFDEF DEBUG
	cmp	AliasPt_Register,V86MAPALIASBASE * 4
	jb	short BadPtr
	cmp	AliasPt_Register,(V86MAPALIASBASE + 110h) * 4	; JAE bad
	cmc				; JAE -> JB so carry is set
	jc	short BadPtr
ENDIF
	shr	AliasPt_Register,2
	sub	AliasPt_Register,V86MAPALIASBASE ; Clears carry
BadPtr:
	ENDM

;
; Macro for converting the linear address of a V86 Alias entry into
;	a pointer to the V86 PTE for the page and the VM handle
;
; INPUT REGISTER CANNOT BE EBX.
;
; Carry clear if ptr returned
; Carry set if invalid (INVALID VM handle, bad ptr)
;
; USES: EBX,input register, FLAGS
;
AliasPtrToV86PTE MACRO AliasPt_Register
	LOCAL	BadPtr
IFDEF DEBUG
	mov	ebx,AliasPt_Register
	AliasPtrToVMHnd
	jc	short BadPtr
	ValidateAliasPtr AliasPt_Register
	jc	short BadPtr
ENDIF
	sub	AliasPt_Register,V86MAPALIASBASE * 4 ; Clears carry
BadPtr:
	ENDM

;
; Macro for validating the linear address of a V86 Alias entry
;
; Carry clear if valid
; Carry set if invalid (INVALID VM handle, bad ptr)
;
; USES: FLAGS
;
ValidateAliasPtr MACRO AliasPt_Register
	LOCAL	BadPtr
	push	AliasPt_Register
	push	ebx
	mov	ebx,AliasPt_Register
	AliasPtrToVMHnd
	pop	ebx
	jc	short BadPtr
	pop	AliasPt_Register
	push	AliasPt_Register
	and	AliasPt_Register,00000FFFh	; Mask to PTE offset
	cmp	AliasPt_Register,V86MAPALIASBASE * 4
	jb	short BadPtr
	cmp	AliasPt_Register,(V86MAPALIASBASE + 110h) * 4	; JAE bad
	cmc				; JAE -> JB, carry set if bad, else clr
BadPtr:
	pop	AliasPt_Register
	ENDM

;
; Macro for converting the total size of the linear mapping area into the
;  size of the Heap object reserved area at the start of it.
;
; Currently reserves 1/32nd of the total for the heap area. Thus on a 64Meg
;   map area, the heap max size will be 64/32=2Meg
;
HeapSzFrmTotSz	MACRO Size_Register
	shr	Size_Register,5 	; Divide total by 32
	ENDM

;
; This EQU defines the number of linear address pages we reserve for the
;    VM1 control block area
;
CBReservedPages equ	32

;
; This EQU defines the number of linear address pages we reserve for the
;    DEBUG PTE. We wish the debug PTE to be surrounded by not present
;    pages so that the debugger will page fault if it runs wild.
;
DEBUGReservedPages equ	3

;
; SPECIAL PAGE MANAGER CALL FLAG USED BY THE HEAP MANAGER and CB allocator
;
;  This causes the linear address to be in the special Heap Object Area
;  or in the special control block area.
;  and prevents the linear address of the heap from changing on a
;  PageReAllocate call. Needed because the addresses of heap objects are passed
;  out by the Heap Manger.
;
PageFrmHeap	equ	01000000000000000000000000000000B

;
; SPECIAL PAGE MANAGER CALL FLAG USED BY THE MEMORY MANAGER ITSELF
;    Causes the assert VM handle to be skipped on PageAllocates and
;    PageFrees done to allocate the Instance buffer of a new VM.
;
PageFrmInst	equ	00100000000000000000000000000000B

;
; SPECIAL PAGE MANAGER CALL FLAGS USED BY THE SUSPEND RESUME code on
;    LinPageLock/Unlock.
;
PageLUIgnoreV86P  equ	10000000000000000000000000000000B
