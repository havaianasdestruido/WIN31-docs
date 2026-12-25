	TITLE ALLOC.ASM - memory arena manager	NAME Alloc

;**	Memory related system calls and low level routines for global
;	memory allocator.

;
;	$ALLOC
;	$SETBLOCK
;	$DEALLOC
;	arena_free_process
;	arena_next
;	check_signature
;	Coalesce
;
;	Modification history:
;
;	    Created: ARR 30 March 1983
;
;	    Revision: M000 - added support for allocing UMBs. 7/9/90
;		      M003 - added support for link/unlink UMBs from
;			     DOS arena chain. 7/18/90
;		      M009 - Added error returns invalid function and 
;			     arena trashed in set link state call.
;		      M010 - Release UMB arenas allocated to current PDB
;			     if UMB_HEAD is initialized.
;
;		      M016 - MACE utilities mkeyrate.com version 1.0 
;			     support. Please see under M009 in 
;			     ..\inc\dossym.inc. 8/31/90.
;

	.xlist
	.xcref

	include arena.inc

	.cref
	.list

pushem	macro	r1,r2,r3,r4,r5,r6,r7,r8,r9,rA,rB,rC,rD,rE,rF,r10,r11,r12
	irp	x,<r1,r2,r3,r4,r5,r6,r7,r8,r9,rA,rB,rC,rD,rE,rF,r10,r11,r12>
	ifnb	<x>
	push	x
	endif
	endm
	endm

popem	macro	r1,r2,r3,r4,r5,r6,r7,r8,r9,rA,rB,rC,rD,rE,rF,r10,r11,r12
	irp	x,<r12,r11,r10,rF,rE,rD,rC,rB,rA,r9,r8,r7,r6,r5,r4,r3,r2,r1>
	ifnb	<x>
	pop	x
	endif
	endm
	endm



error_arena_trashed	equ	1
error_not_enough_memory	equ	2
error_invalid_block	equ	3
error_invalid_function	equ	4

;;	BREAK	<memory allocation utility routines>

;;;_TEXT	SEGMENT
;;;	ASSUME  CS:_TEXT

arena_head	dw	0	        ; seg address of start of arena
CurrentPDB	dw	2	        ; current process data block addr
FirstArena	dw	0	        ; first free block found
BestArena	dw	0		; best free block found
LastArena	dw	0		; last free block found
AllocMethod	db	0		; how to alloc first(best)last
EXTERR_LOCUS	db	0		; Extended Error Locus
start_arena	dw	0		; seg address of arena from which to 
					; start alloc scan
Memory_Size	dw	0		; the size of memory being manipulated.

;----------------------------------------------------------------------------
;
; Procedure Name : SYS_RETURN
;
; These are the general system call exit mechanisms.  All internal system
; calls will transfer (jump) to one of these at the end.  Their sole purpose
; is to set the user's flags and set his AX register for return.
;
;---------------------------------------------------------------------------
SYS_RETURN proc near

SYS_RET_OK:

	CLC
	ret

SYS_RET_ERR:

	XOR	AH,AH			; hack to allow for smaller error rets
	STC				; also, signal internal error
	ret

SYS_RETURN endp

;---------------------------------------------------------------------------
;**	Arena_Free_Process
;
;	Free all arena blocks allocated to a pricess
;
;	ENTRY	(bx) = PID of process
;		DS -> CS.
;	EXIT	none
;
;	USES	AX,DI,DS,ES.
;		????? BUGBUG
;
;	Have to initialize arena_head before we call this
;----------------------------------------------------------------------------

arena_free_process proc NEAR

	MOV     AX,cs:[arena_head]		; Should know arena_head

arena_free_process_start:
	MOV     DI,arena_signature	; in Arena.inc, arena_sig = 0.
	CALL    Check_Signature         ; ES <- AX, check for valid block

arena_free_process_loop:
	jc	ret_label		; return if carry set

	PUSH    ES
	POP     DS
	CMP     DS:[arena_owner],BX     ; is block owned by pid?
	JNZ     arena_free_next         ; no, skip to next
	MOV     DS:[arena_owner],DI     ; yes... free him

arena_free_next:
	CMP     BYTE PTR DS:[DI],arena_signature_end
					; end of road, Jack?

	jz	ret_label		; Have reached the end of the arenas.
	CALL    arena_next              ; next item in ES/AX carry set if trash
	JMP     arena_free_process_loop

arena_free_process endp

;----------------------------------------------------------------------------
;**	Arena_Next - Find Next item in Arena
;
;	ENTRY	DS - pointer to block head
;		(di) = 0
;	EXIT	AX,ES - pointers to next head
;		'C' set iff arena damaged
;-----------------------------------------------------------------------------

arena_next proc NEAR

	MOV     AX,DS                   ; AX <- current block
	ADD     AX,DS:[arena_size]      ; AX <- AX + current block length
	INC     AX                      ; remember that header!

;       fall into check_signature and return

arena_next endp



;-----------------------------------------------------------------------------
;**	Check_Signature - Check Memory Block Signature
;
;	ENTRY	(AX) = address of block header
;		(di) = 0
;	EXIT	 ES = AX
;		'C' clear if signature good
;		'C' set if signature bad
;	USES	ES, Flags
;-----------------------------------------------------------------------------

check_signature proc NEAR

	MOV     ES,AX                   ; ES <- AX
	CMP     BYTE PTR ES:[DI],arena_signature_normal
					; IF next signature = not_end THEN
	jz	ret_label		;   GOTO OK (ret if Z)

	CMP     BYTE PTR ES:[DI],arena_signature_end
					; IF next signature = end then
	jz	ret_label		;   GOTO ok (ret if Z)
	STC                             ; set error

ret_label:
	ret

Check_signature endp


;----------------------------------------------------------------------------
;**	Coalesce - Combine free blocks ahead with current block
;
;	Coalesce adds the block following the argument to the argument block,
;	iff it's free.  Coalesce is usually used to join free blocks, but
;	some callers (such as $setblock) use it to join a free block to it's
;	preceeding allocated block.
;
;	ENTRY	(ds) = pointer to the head of a free block
;		(di) = 0
;	EXIT	'C' clear if OK
;		  (ds) unchanged, this block updated
;		  (ax) = address of next block, IFF not at end
;		'C' set if arena trashed
;	USES	(cx)
;----------------------------------------------------------------------------

Coalesce proc NEAR

	CMP     BYTE PTR DS:[DI],arena_signature_end
					; IF current signature = END THEN
	jnz	@F
	ret	                        ;   GOTO ok
@@:
	CALL    arena_next              ; ES, AX <- next block, Carry set if error
	jnc	@F                      ; IF no error THEN GOTO check
	ret
@@:

coalesce_check:

	CMP     ES:[arena_owner],DI
	jz      @F
	ret		                ; IF next block isnt free THEN return
@@:
	MOV     CX,ES:[arena_size]      ; CX <- next block size
	INC     CX                      ; CX <- CX + 1 (for header size)
	ADD     DS:[arena_size],CX      ; current size <- current size + CX
	MOV     CL,ES:[DI]              ; move up signature
	MOV     DS:[DI],CL
	JMP     coalesce                ; try again

Coalesce endp


;-----------------------------------------------------------------------------
;**	$Alloc - Allocate Memory Space
;
;	$Alloc services the INT21 that allocates memory space to a program.
;	Alloc returns	a  pointer  to	a  free  block of
;       memory that has the requested  size  in  paragraphs.
;
;	If the allocation strategy is HIGH_FIRST or HIGH_ONLY memory is 
;	scanned from umb_head if not from arena_head. If the strategy is
; 	HIGH_FIRST the scan is continued from arena_head if a block of 
;	appropriate size is not found in the UMBs. If the strategy is 
;	HIGH_FIRST+HIGH_ONLY only the UMBs are scanned for memory.
;
;	In either case if bit 0 of UmbFlag is not initialized then the scan
;	starts from arena_head.
;
;	Assembler usage:
;           MOV     BX,size
;           MOV     AH,Alloc
;           INT     21h
;
;	BUGBUG - a lot can be done to improve performance.  We can set marks
;	so that we start searching the arena at it's first non-trivial free
;	block, we can peephole the code, etc.  (We can move some subr calls
;	inline, etc.)  I assume that this is called rarely and that the arena
;	doesn't have too many memory objects in it beyond the first free one.
;	verify that this is true; if so, this can stay as is
;
;	ENTRY	(bx) = requested size, in bytes
;		(DS) = (ES) = DOSGROUP
;	EXIT	'C' clear if memory allocated
;		  (ax:0) = address of requested memory
;		'C' set if request failed
;		  (AX) = error_not_enough_memory
;		    (bx) = max size we could have allocated
;		  (ax) = error_arena_trashed
;	USES	All
;-----------------------------------------------------------------------------

$ALLOC	proc	NEAR

norm_alloc:

	XOR     AX,AX
	MOV     DI,AX

;; We assume DS points to CS		

	MOV     cs:[FirstArena],AX      ; init the options
	MOV     cs:[BestArena],AX
	MOV     cs:[LastArena],AX

	PUSH    AX                      ; alloc_max <- 0

start_scan:
	MOV     AX,cs:[arena_head]      ; M000: AX <- beginning of arena

	CALL    Check_signature         ; ES <- AX, carry set if error
	JC      alloc_err               ; IF error THEN GOTO err

alloc_scan:
	PUSH    ES
	POP     DS                      ; DS <- ES
	CMP     DS:[arena_owner],DI
	JZ      alloc_free              ; IF current block is free THEN examine

alloc_next:
					; check against last sig '5A'
	CMP     BYTE PTR DS:[DI],arena_signature_end

					; IF current block is last THEN
	JZ      alloc_end               ;   GOTO end
	CALL    arena_next              ; AX, ES <- next block, Carry set if error
	JNC     alloc_scan              ; IF no error THEN GOTO scan

alloc_err:
	POP     AX

alloc_trashed:

	mov	al,error_arena_trashed	;???
	jmp	SYS_RET_ERR
alloc_end:
	CMP     cs:[FirstArena],0
	JNZ    alloc_do_split
					
alloc_fail:
	POP     BX
	mov	al,error_not_enough_memory	;???
	jmp	SYS_RET_ERR

alloc_free:
	CALL    coalesce                ; add following free block to current
	JC      alloc_err               ; IF error THEN GOTO err
	MOV     CX,DS:[arena_size]

	POP     DX                      ; check for max found size
	CMP     CX,DX
	JNA     alloc_test
	MOV     DX,CX

alloc_test:
	PUSH    DX
	CMP     BX,CX                   ; IF BX > size of current block THEN
	JA      alloc_next              ;   GOTO next
	CMP     cs:[FirstArena],0
	JNZ     alloc_best
	MOV     cs:[FirstArena],DS         ; save first one found
alloc_best:
	CMP     cs:[BestArena],0
	JZ      alloc_make_best         ; initial best
	PUSH    ES
	MOV     ES,cs:[BestArena]
	CMP     ES:[arena_size],CX      ; is size of best larger than found?
	POP     ES
	JBE     alloc_last
alloc_make_best:
	MOV     cs:[BestArena],DS          ; assign best
alloc_last:
	MOV     cs:[LastArena],DS          ; assign last
	JMP     alloc_next

;
; split the block high
;
alloc_do_split_high:
	MOV     DS,cs:[LastArena]
	MOV     CX,DS:[arena_size]
	SUB     CX,BX
	MOV     DX,DS
	JE      alloc_set_owner         ; sizes are equal, no split
	ADD     DX,CX                   ; point to next block
	MOV     ES,DX                   ; no decrement!
	DEC     CX
	XCHG    BX,CX                   ; bx has size of lower block
	JMP     short alloc_set_sizes   ; cx has upper (requested) size

;
; we have scanned memory and have found all appropriate blocks
; check for the type of allocation desired; first and best are identical
; last must be split high
;
alloc_do_split:
					; M000 - start
	xor	cx, cx
	mov	cl, byte ptr cs:[AllocMethod]
	and	cx, STRAT_MASK		; mask off bit 7
	cmp	cx, BEST_FIT		; Q; is the alloc strategy best_fit

;	CMP     BYTE PTR [AllocMethod], BEST_FIT
					; M000 - end	

					; Q: is the alloc strategy best_fit
	JA      alloc_do_split_high	; N: it is last fit
	MOV     DS,cs:[FirstArena]		; assume first_fit
	JB      alloc_get_size		; it is first_fit
	MOV     DS,cs:[BestArena]		; it is last_fit
alloc_get_size:
	MOV     CX,DS:[arena_size]
	SUB     CX,BX                   ; get room left over
	MOV     AX,DS
	MOV     DX,AX                   ; save for owner setting
	JE      alloc_set_owner         ; IF BX = size THEN (don't split)
	ADD     AX,BX
	INC     AX                      ; remember the header
	MOV     ES,AX                   ; ES <- DS + BX (new header location)
	DEC     CX                      ; CX <- size of split block
alloc_set_sizes:
	MOV     DS:[arena_size],BX      ; current size <- BX
	MOV     ES:[arena_size],CX      ; split size <- CX
	MOV     BL,arena_signature_normal
	XCHG    BL,DS:[DI]              ; current signature <- 4D
	MOV     ES:[DI],BL              ; new block sig <- old block sig
	MOV     ES:[arena_owner],DI

alloc_set_owner:
	MOV     DS,DX

					
	MOV     AX,cs:[CurrentPDB]		; SS override
	MOV     DS:[arena_owner],AX
	MOV     AX,DS
	INC     AX
	POP     BX
	jmp	SYS_RET_OK		; ????

$alloc	endp


;----------------------------------------------------------------------------
;**	$SETBLOCK - Change size of an Alocated Block
;
;	Setblock changes the size of an allocated block.  First, we coalesce
;	any following free space onto this block; then we try to trim the
;	block down to the size requested.
;
;	Note that if the guy wants to grow the block but that growth fails,
;	we still go ahead and coalesce any trailing free blocks onto it.
;	Thus the maximum-size-possible value that we return has already
;	been allocated!  This is a bug, dare we fix it?  BUGBUG
;
;	NOTE - $SETBLOCK is in bed with $ALLOC and jumps into $ALLOC to
;		finish it's work.  FOr this reason we build the allocsf
;		structure on the frame, to make us compatible with $ALLOCs
;		code.
;
;	ENTRY	(es) = segment of old block, not the arena header segment.
;		(bx) = newsize
;		(ah) = SETBLOCK
;
;	EXIT	'C' clear if OK
;		'C' set if error
;		  (ax) = error_invalid_block
;		       = error_arena_trashed
;		       = error_not_enough_memory
;		       = error_invalid_function
;		  (bx) = maximum size possible, iff (ax) = error_not_enough_memory
;	USES	ALL
;-----------------------------------------------------------------------------

$SETBLOCK	proc	NEAR

	MOV     DI,arena_signature		;Zero in arena.inc
	MOV     AX,ES
	DEC     AX
	CALL    check_signature			;ax points to arena header.
	JNC     setblock_grab

setblock_bad:
	JMP     alloc_trashed

setblock_grab:
	MOV     DS,AX
	CALL    coalesce
	JC      setblock_bad
	MOV     CX,DS:[arena_size]
	PUSH    CX
	CMP     BX,CX
	JBE     alloc_get_size
	JMP     alloc_fail

$setblock endp

;-----------------------------------------------------------------------------
;**	$DEALLOC - Free Heap Memory
;
;	ENTRY	(es) = address of item
;
;	EXIT	'C' clear of OK
;		'C' set if error
;		  (AX) = error_invalid_block
;	USES	DI,ES,AX
;-----------------------------------------------------------------------------

$DEALLOC	proc	NEAR

	MOV     DI,arena_signature
	MOV     AX,ES
	DEC     AX
	CALL    check_signature			;uses ES
	JC      dealloc_err
	MOV     ES:[arena_owner],DI
	jmp	SYS_RET_OK

dealloc_err:

	mov	al,error_invalid_block
	jmp	SYS_RET_ERR

$DEALLOC endp

;------------------------------------------------------------------------
;
; GM_Dispatcher
;
;	Dispatches global memory calls to respective functions.
;
;	AX = 1 - Alloc
;
;	AX = 2 - Realloc
;
;	AX = 3 - Dealloc
;
;	AX = 4 - Return arena head
;
;	AX = 5 - hook 2f globally
;------------------------------------------------------------------------

GM_Dispatcher	proc	far

	pushem	cx,dx,si,di,ds,es
	cmp	ax,1
	jnz	@F
	call	$ALLOC
	jmp	short GM_Dispatcher_Ret
@@:
	cmp	ax,2
	jnz	@F
	call	$SETBLOCK
	jmp	short GM_Dispatcher_Ret
@@:
	cmp	ax,3
	jnz	@F
	call	$DEALLOC	
	jmp	short GM_Dispatcher_Ret
@@:
	cmp	ax,4
	jnz	short @F
	mov	ax,cs:[arena_head]
	; NOTE: falls thru, following compare jumps out.
@@:
	cmp	ax,5
	jnz	SHORT @F
	mov	ax,word ptr cs:[int2fcall]
	or	ax,word ptr cs:[int2fcall+2]
	jnz	SHORT GM_Dispatcher_Ret		; already hooked
	mov	ax,cs:[arena_head]
	cmp	cx,ax
	ja	SHORT GM_Dispatcher_Ret		; not global
	xor	ax,ax
	mov	word ptr cs:[int2fcall],bx
	mov	word ptr cs:[int2fcall+2],cx
        ; NOTE : falls thru, following compare jumps out (ax = 0).
@@:
	cmp	ax,6
	jnz	SHORT GM_Dispatcher_Ret
	cmp	bx,word ptr cs:[int2fcall]
	jnz	SHORT GM_Dispatcher_Ret
	cmp	cx,word ptr cs:[int2fCall+2]
	jnz	SHORT GM_Dispatcher_Ret
	xor	ax,ax
	mov	word ptr cs:[int2fcall],ax
	mov	word ptr cs:[int2fcall+2],ax

GM_Dispatcher_Ret:
	popem	cx,dx,si,di,ds,es
	ret

GM_Dispatcher	endp

