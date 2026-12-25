;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Title:    MMGR Win386 memory manager
;
;   Module:   HEAPMMGR.INC - Private heap eguates and structures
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

IFDEF DEBUGHEAP
    IF1
	%OUT DEBUGHEAP IS ENABLED
    ENDIF
ENDIF
; ---------------------------------------------------
;
; Heap Arena. This block is at heap addresses (handles) - SIZE HeapArena
;
;  This is the Boundary Tag (a la DOS arenas) for heap objects.
;  This is a Double Linked List.
;  The Foreward link is via the size field:
;
;      Next arena addr = This arena addr + HeapByteSize + SIZE HeapArena
;
;  The back link is via HeapPrevBlock.
;
; ---------------------------------------------------

HeapArena	struc
HeapFlags	dd	?	; Flags
HeapByteSize	dd	?	; Size of this block in bytes/link to next block
HeapAByteSize	dd	?	; Size of this block as allocated (<= HeapByteSize)
HeapPrevBlock	dd	?	; Back link to previous block
IFDEF DEBUG
HeapEIP 	dd	?
ENDIF
HeapArena	ends

;
; HeapFlags bits
;
HeapFlagsSigMask	equ	00000000000000001111111111111111B ; HeapSig is
								  ;  in these
								  ;  bits
HeapFreeBlock		equ	00000000000000010000000000000000B
HeapFreeBlockBit	equ	16	; Block is free
HeapLastBlock		equ	00000000000000100000000000000000B
HeapLastBlockBit	equ	17	; Block is end of heap
HeapFirstBlock		equ	00000000000001000000000000000000B
HeapFirstBlockBit	equ	18	; Block is start of heap
HeapFrozenBlock 	equ	00000000000010000000000000000000B
HeapFrozenBlockBit	equ	19	; Block is Small Object Block

HeapSig 		equ	4152H	; Block signature for handle valid check

;
; This equate defines the size of heap blocks we allocate for small blocks
;
; The proceedure is:
;    Allocate a special HeapFrozenBlock heap object of size HEAPSMALLALLO
;    This becomes the current Small Object Block. Allocations of Small Objects
;    are performed from this block till an alloc occurs which cannot be done
;    from the current Small Block due to lack of room. At this point a new
;    Small Block is Allocated to satisfy the request.
;
; NOTE: Small Objects cannot be HeapFreed or HeapReAllocated. There is only
;	One current Small Block. Once we allocate a new Small Block, we
;	"loose track" of the previous Small Block. Note that we may waste some
;	space at the end of the previous Small Block, worst case is
;	HEAPSMALLCUT bytes.
;
HEAPSMALLALLO	equ	2000h

;
; SPECIAL HEAP MANAGER CALL FLAG USED BY THE HEAP MANAGER for allocating
;  the Small Blocks. Used on HeapAllocate from AllocateBytes.
;
HeapFrezeAllo	equ	10000000000000000000000000000000B
;
; SPECIAL HEAP MANAGER CALL FLAG USED BY THE HEAP MANAGER to call itself
;  internaly (prevents tripping the reentrancy check)
;
HeapReEnterCall equ	01000000000000000000000000000000B

;
; This equate defines the number of allocate bytes allocation blocks that
;   we keep track of.
;
ALLOCBYTESNUMBLKS  equ	6

;
; This equate defines the low water mark for allocate bytes. There must be
;   at least one allocate bytes block of at least this size.
;
ALLOCBYTESLOWWATER equ	1000h

.errnz	ALLOCBYTESLOWWATER GT HEAPSMALLALLO

;
; Structure of the AllocateBytes allocation blocks
;

AllocBytesStruc struc
AllocateBytesBase	dd	?	; Linear address of block base
AllocateBytesCnt	dd	?	; Number of bytes left in block
					;  == 0 if block is unused.
AllocBytesStruc ends
