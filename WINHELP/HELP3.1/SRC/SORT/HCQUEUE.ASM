;
;	-	-	-	-	-	-	-	-	-
;
	TITLE	IdxQueue
;
;	-	-	-	-	-	-	-	-	-
;
?PLM = 1
?WIN = 0
?386 = 0
;
;	-	-	-	-	-	-	-	-	-
;
include cmacros.inc
include hccmp.mac
;
;	-	-	-	-	-	-	-	-	-
;
;	A priority queue is an array that is accessed as a binary tree through
;	some magic that Rob Williams' father figured out.  It's in my data
;	structures book, which is Robert Sedgewick's "Algorithms".
;
;	The queue routines that follow are used by the "merge" portion of the
;	sort-merge process in the indexer.
;
;	-	-	-	-	-	-	-	-	-
;
ifndef	SEGNAME
	SEGNAME equ <TEXT>
endif
;
if ?386
	.386p
	createSeg _%SEGNAME, CodeSeg, word, use16, CODE
else
	.286p
	createSeg _%SEGNAME, CodeSeg, word, public, CODE
endif
;
;	-	-	-	-	-	-	-	-	-
;
sBegin	DATA
sEnd	DATA
;
;	-	-	-	-	-	-	-	-	-
;
sBegin	CodeSeg
;
assumes cs, CodeSeg
assumes ds, DATA
;
;	-	-	-	-	-	-	-	-	-
;
;	Fun simple arithmetic macros.
;
;	Divides a register argument by two.
;
HALF	MACRO	Reg
	shr	Reg, 1
ENDM
;
;	Multiples a register argument by two.
;
DOUBLE	MACRO	Reg
	shl	Reg, 1
ENDM
;
;	Multiples a register argument by four.
;
QUAD	MACRO	Reg
	shl	Reg, 2
ENDM
;
;	-	-	-	-	-	-	-	-	-
;
;	Copies a DWORD at DS:SI to DS:DI.  Clobbers AX, doesn't affect other
;	registers (or flags).
;
COPY_PTR	MACRO
	mov	ax, WORD PTR [si]
	mov	WORD PTR [di], ax
	mov	ax, WORD PTR [si + 2]
	mov	WORD PTR [di + 2], ax
ENDM
;
;	-	-	-	-	-	-	-	-	-
;
;	Converts an index into a BX-based array of DWORDS into a pointer into
;	that array.  All this means is that the argument is multiplied by four
;	(the array elements are four bytes wide) and BX is added to the
;	result.
;
;	No registers are trashed.
;
IDX_TO_ADDR	MACRO	Reg
	QUAD	Reg
	add	Reg, bx
ENDM
;
;	-	-	-	-	-	-	-	-	-
;
QUEUE_COMPARE	MACRO rgbStrTab
	push	ds
	push	bx
	mov	bx, OFF_rgbStrTab
	mov	dx, SEG_rgbStrTab
	les	di, [di]
	les	di, es:[di]
	lds	si, [si]
	lds	si, [si]
	COMPARE
	pop	bx
	pop	ds
ENDM
;
;	-	-	-	-	-	-	-	-	-
;
;	PUBLIC	void DEFAULT PASCAL VUpQueue(
;		PPMB	ppmbQueue,
;		short	k);
;
;	This function takes a priority queue ("ppmbQueue") of word keys and
;	an index of an element in that queue ("k"), and bubbles the element up
;	the queue appropriately.
;
;	"k" isn't an arbitrary index, it's the index of the last item in the
;	queue, i.e. "nQueueSize - 1".  This function bubbles this last element
;	up to its "natural" level.
;
;	The function uses the queue element after the "k"th element as
;	temporary storage.
;
cProc	VUpQueue, <PUBLIC, PASCAL>, <di, si, ds>
	ParmD	ppmbQueue
	ParmD	rgbStrTab
	ParmW	k
	LocalW	nVacant
cBegin
	lds	bx, ppmbQueue		; DS:BX = ppmbQueue;
	mov	di, k			; nVacant = k + 1;
	mov	si, di
	inc	di
	mov	k, di
	IDX_TO_ADDR	di
	mov	nVacant, di	; This is stored as an offset, not an index.
	IDX_TO_ADDR	si		; ppmbQueue[nVacant] =
	COPY_PTR			;   ppmbQueue[k++];
uqLoopTop:				; for (;;) {
	mov	cx, k			;   if (k < 2)
	cmp	cx, 2			;     break;
	jl	uqLoopEnd
	mov	si, cx			;   if (Cmp(ppmbQueue[(k/2)-1],
	HALF	si			;     ppmbQueue[nVacant]) < 0)
	dec	si			;     break;
	IDX_TO_ADDR	si
	mov	di, nVacant
	QUEUE_COMPARE rgbStrTab
	jb	uqLoopEnd
	mov	cx, k			;   ppmbQueue[k-1] =
	mov	di, cx			;     ppmbQueue[(k/2)-1];
	dec	di
	IDX_TO_ADDR	di
	mov	si, cx
	HALF	si
	dec	si
	IDX_TO_ADDR	si
	COPY_PTR
	HALF	cx			; k /= 2;
	mov	k, cx
	jmp	uqLoopTop
uqLoopEnd:
	mov	di, k			; ppmbQueue[k - 1] =
	dec	di			;   ppmbQueue[nVacant];
	IDX_TO_ADDR	di
	mov	si, nVacant
	COPY_PTR
cEnd
;
;	-	-	-	-	-	-	-	-	-
;
;	PUBLIC	void DEFAULT PASCAL VDownQueue(
;		PPMB	ppmbQueue,
;		short	nQueueSize);
;
;	This function takes a priority queue ("ppmbQueue") of word keys and
;	bubbles the element at the head of the queue (index = 0) down to its
;	natural level.
;
;	The function makes use of the element at "nQueueSize" as temporary
;	storage.
;
cProc	VDownQueue, <PUBLIC, PASCAL>, <di, si, ds>
	ParmD	ppmbQueue
	ParmD	rgbStrTab
	ParmW	nQueueSize
	LocalW	j
	LocalW	k
cBegin
	lds	bx, ppmbQueue		; DS:BX = ppmbQueue;
	mov	di, nQueueSize		; ppmbQueue[nQueueSize] =
	IDX_TO_ADDR	di		;   ppmbQueue[0];
	xor	si, si
	IDX_TO_ADDR	si
	COPY_PTR	
	mov	k, 1			; k = 1;
dqLoopTop:				; for (;;) {
	mov	cx, k			;   if (k > nQueueSize / 2)
	mov	ax, nQueueSize		;     break;
	HALF	ax
	cmp	cx, ax
	jle	dqDontBreak
	jmp	dqLoopEnd
dqDontBreak:			; CX = k
	DOUBLE	cx			;   j = k * 2;
	mov	j, cx
	cmp	cx, nQueueSize		;   if (j < nQueueSize)
	jge	dqLastCompare
	mov	si, cx			;     if (Cmp(ppmbQueue[j-1],
	dec	si			;       ppmbQueue[j]) > 0)
	IDX_TO_ADDR	si
	mov	di, cx
	IDX_TO_ADDR	di
	QUEUE_COMPARE rgbStrTab
	jbe	dqLastCompare
	inc	j			;       j++;
dqLastCompare:
	mov	si, nQueueSize		;   if (Cmp(ppmbQueue[nQueueSize],
	IDX_TO_ADDR	si		;     ppmbQueue[j-1]) <= 0)
	mov	di, j
	dec	di
	IDX_TO_ADDR	di
	QUEUE_COMPARE rgbStrTab
	jbe	dqLoopEnd		;     break;
	mov	di, k			;   ppmbQueue[k-1] =
	dec	di			;     ppmbQueue[j-1];
	IDX_TO_ADDR	di
	mov	si, j
	dec	si
	IDX_TO_ADDR	si
	COPY_PTR
	mov	ax, j			;   k = j;
	mov	k, ax
	jmp	dqLoopTop
dqLoopEnd:				; }
	mov	di, k			; ppmbQueue[k-1] =
	dec	di			;   ppmbQueue[nQueueSize];
	IDX_TO_ADDR	di
	mov	si, nQueueSize
	IDX_TO_ADDR	si
	COPY_PTR
cEnd
;
;	-	-	-	-	-	-	-	-	-
;
sEnd	CodeSeg
;
;	-	-	-	-	-	-	-	-	-
;
	END
;
;	-	-	-	-	-	-	-	-	-
;
