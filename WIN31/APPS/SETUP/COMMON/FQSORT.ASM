	page	,132
	title	fqsort - use quicksort algoritm
;***
;fqsort.asm - sort an array
;
;	Copyright (c) 1987-1990, Microsoft Corporation.  All rights reserved.
;
;Purpose:
;	defines fqsort() - sorts an array using a users compare function
;
;*******************************************************************************

?PLM=0      ; C convention
?Win=0      ; no WIN support
?386=0      ; Use 386 code?

.xlist
include cmacros.inc
.list

sizeD = 1
sizeC = 1


; some useful huge pointer macros

PTR_INC MACRO segreg,offsetreg,increment
	add	offsetreg,increment
	sbb	ax,ax
	and	ax,__AHINCR
	add	segreg,ax
	ENDM

PTR_DEC MACRO segreg,offsetreg,decrement
	sub	offsetreg,decrement
	sbb	ax,ax
	and	ax,__AHINCR
	sub	segreg,ax
	ENDM

PTR_EQ	MACRO	s1,o1,s2,o2,address
	LOCAL	ptrs_not_equal
	cmp	o1,o2
	jnz	ptrs_not_equal
	cmp	s1,s2
	jz	address
ptrs_not_equal:
	ENDM

PTR_NEQ MACRO	s1,o1,s2,o2,address
	cmp	o1,o2
	jnz	address
	cmp	s1,s2
	jnz	address
	ENDM

PTR_LT	MACRO	s1,o1,s2,o2,address
	LOCAL	not_lt
	cmp	s1,s2
	jb	address
	ja	not_lt

	cmp	o1,o2
	jb	address
not_lt:
	ENDM

PTR_LTE MACRO	s1,o1,s2,o2,address
	LOCAL	not_lte
	cmp	s1,s2
	jb	address
	ja	not_lte

	cmp	o1,o2
	jbe	address
not_lte:
	ENDM

PTR_GT	MACRO	s1,o1,s2,o2,address
	LOCAL	not_gt
	cmp	s1,s2
	ja	address
	jb	not_gt

	cmp	o1,o2
	ja	address
not_gt:
	ENDM


sBegin	code
assumes cs,code


if  sizeD
	extrn	__AHINCR:abs
	extrn	__AHSHIFT:abs
	SIZE_DP equ	4
else
	SIZE_DP equ	2
endif


if  sizeC
	SIZE_CP equ	4
else
	SIZE_CP equ	2
endif




;   fqsort - fqsort( base,num,ItemWidth,compare )
;
;	0. do minimal checks on arguments
;
;	1. check to see if array needs sorting
;
;	2. see if there is enough stack space to do quicksort
;
;	3. start QuickSort
;

cProc	fqsort,<FAR,PUBLIC>,<si,di>	; Note: if this is changed then you must also
				; change the definitions of wid and comp
	parmD	base
	parmW	num
	parmW	ItemWidth
	parmD	compare

cBegin	fqsort


;
;   0. see if ItemWidth and num are valid and put num-1 into cx
;

	cmp	ItemWidth,0	; if ItemWidth == 0 exit now
	jz	QsortDone


	mov	cx,num		; cx = count
	jcxz	QsortDone	; cx = 0 => array has no elements

	dec	cx
	jz	QsortDone	; cx = 0 => array has only one element


if sizeD
	mov	di,SEG_base	; base = di:si
	mov	si,OFF_base
else
	mov	si,base 	; base = si
endif


;
;  1. check to see if array needs sorting
;

CheckLoop:			; see if array is already sorted

if sizeD
	push	cx		; save count
else
	mov	di,cx		; if small model use di to save cx
endif


if sizeD			; put second argument of compare
	push	di		; on the stack
endif
	push	si


if sizeD
	PTR_INC di,si,ItemWidth  ; put first argument of compare
	push	di		; on the satck
else
	add	si,ItemWidth
endif
	push	si

	call	compare 	; ax = compare( (di:)si+width,(di:)si  );
	add	sp,2*SIZE_DP

if sizeD
	pop	cx		; restore count
else
	mov	cx,di		; if near memory can use di to save count
endif

	or	ax,ax		; if ax is negative i.e. < 0 then
	js	CallQuickSort	; call quicksort


	loop	CheckLoop

QsortDone:
cEnd	fqsort			; Must NOT use <nogen>


CallQuickSort:

;
;   2. see if there is enough stack space to do quicksort
;      amount of space needed is 2*SIZE_DP*(log2 num)

	mov	ax,num
	dec	ax
	xor	cx,cx
LogLoop:
	shr	ax,1
	loopnz	LogLoop

	neg	cx		; cx now equals log2( num )

	mov	ax,2*SIZE_DP	; 2 data pointers

	mul	cx
	jc	NotEnoughStack	; if carry then need more than 64k


;
;  3. set up di to stack pointer.  NOTE: di is used to address the width and
;   the compare function's address from the original argument call.
;

	push	bp

	mov	di,sp		; NOTE: bp should equal sp + 6 at this point.
				; This is VERY important for the definitions
				; of wid and comp

;
;  4. call quicksort( base,base  + (num-1)*ItemWidth )
;	set (dx:)ax to base+(num-1)*ItemWidth
;
	mov	ax,num
	dec	ax

	mul	ItemWidth
	add	ax,word  ptr (base)

if sizeD
	adc	dx,0
	mov	cx,__AHSHIFT
	shl	dx,cl
	add	dx,SEG_base
endif


;
;   Set up stack for quicksort.
;

if sizeD
	push	dx		; push hi
endif
	push	ax

if sizeD
	push	SEG_base	; push lo
	push	OFF_base
else
	push	base
endif

	jmp	short QuickSort ; do quick sort

QuickSortDone:
	pop	bp		; bp was saved just before stack set up

	jmp	short QsortDone


NotEnoughStack:


	jmp	QsortDone	; should not return from chkstk



;
;   quicksort - does the real work for fqsort
;
;   while( sp < di )
;
;	while( lo < hi ){
;	    for(;;){
;		1. inc loguy until  loguy == hi or comp( loguy,lo  ) > 0
;
;		2. dec higuy until  higuy == lo or comp( lo,higuy  ) > 0
;
;
;		3. if loguy >= higuy  break
;
;		4. swap( loguy,higuy  )
;		}
;
;	    5. swap( lo,higuy  )
;
;	    6. setup stack for next sort and jmp QuickSort
;
;	    }



;	The stack should look like this for wid and comp
;
;	comp
;	ItemWidth
;	num
;	base
;	return address
;	bp
;	**** ds (WINDOWS, far code models only) ****
;	si
;	di
;	bp	<---	di is set to point here


;	define _WINADJUST to account for ds being on the stack in Windows
;	far code models

	_WINADJUST equ 0


wid	equ	word ptr ss:[di+2+2+2+_WINADJUST+2+SIZE_CP+SIZE_DP+2]

if  sizeC
comp	equ	dword ptr ss:[di+2+2+2+_WINADJUST+2+SIZE_CP+SIZE_DP+2+2]
else
comp	equ	word ptr ss:[di+2+2+2+_WINADJUST+2+SIZE_CP+SIZE_DP+2+2]
endif

if  sizeD
hi	equ	dword ptr [bp+4] ; define local stack variables
SEG_hi	equ	word ptr [bp+6]
OFF_hi	equ	word ptr [bp+4]

lo	equ	dword ptr [bp]
SEG_lo	equ	word ptr [bp+2]
OFF_lo	equ	word ptr [bp]

SEG_sgt equ	word ptr [bp-2] ; last element strictly greater than pivot
OFF_sgt equ	word ptr [bp-4]

SEG_slt equ	word ptr [bp-6] ; last element strictly less than pivot
OFF_slt equ	word ptr [bp-8]


else	;not sizeD
hi	equ	word ptr [bp+2]
lo	equ	word ptr [bp]

sgt	equ	word ptr [bp-2]
slt	equ	word ptr [bp-4]
endif	;not sizeD

LocalFrame  equ     2*SIZE_DP


QuickSort:			; main entry point
	cmp	sp,di		; if sp >= di we are done
	jae	QuickSortDone

DoQuickSort:
	mov	bp,sp

;
;
;   while lo < hi quick sort is not done
;

if sizeD
	mov	bx,SEG_lo	; bx:si = loguy
	mov	si,OFF_lo
else
	mov	si,lo		; si = loguy
endif

if sizeD
	PTR_LT	bx,si,SEG_hi,OFF_hi,NotDoneQuickSort
else
	cmp	si,hi
	jb	NotDoneQuickSort
endif

	add	sp,SIZE_DP  + SIZE_DP ; get rid of two data pointers on
	jmp	short QuickSort ; stack and start over

NotDoneQuickSort:

	sub	sp,LocalFrame	; get area for sgt and slt

if sizeD
	mov	cx,SEG_hi	; cx:dx = higuy
	mov	dx,OFF_hi

	mov	SEG_sgt,cx	; set sgt = hi
	mov	OFF_sgt,dx

	PTR_INC cx,dx,wid	; higuy = hi+width
else
	mov	dx,hi		; dx = higuy

	mov	sgt,dx

	add	dx,wid		; higuy = hi+higuy
endif


if sizeD
	mov	SEG_slt,bx	; set slt = lo
	mov	OFF_slt,si
else
	mov	slt,si
endif


IncDecSwapLoop: 		; here is the start of the increment loguy,
				; decrement higuy, then swap loop

;
;  1. inc loguy until  loguy == hi or comp( loguy,lo  ) > 0
;

if sizeD
	push	cx		; save higuy on stack
endif
	push	dx

IncLoguy:

if sizeD
	PTR_INC bx,si,wid
else
	add	si,wid
endif


if sizeD
	PTR_EQ	bx,si,SEG_hi,OFF_hi,IncLoguyDone
else
	cmp	si,hi
	je	IncLoguyDone
endif


if sizeD
	push	bx		; if far data save segment of loguy
endif


if sizeD
	push	SEG_lo
	push	OFF_lo
	push	bx
	push	si
else
	push	lo
	push	si
endif

	call	comp		; ax = compare( loguy,lo  );
	add	sp,2*SIZE_DP

if sizeD
	pop	bx		; if far data restore segment of loguy
endif

	or	ax,ax
	jg	IncLoguyDone	; if ax > 0 then stop incrementing
	jz	IncLoguy	; if ax = 0 then increment
				; else set slt = loguy and then increment
if sizeD
	mov	SEG_slt,bx	; set slt = lo
	mov	OFF_slt,si
else
	mov	slt,si
endif
	jmp	IncLoguy


IncLoguyDone:
	pop	dx		; restore higuy  (cx:)dx
if sizeD
	pop	cx
endif


;
;  2. dec higuy until  higuy == lo or comp( lo,higuy  ) > 0
;


if sizeD
	push	bx		; save loguy on stack
endif
	push	si

	mov	si,dx		; use cx:si = higuy just for decrementing higuy
				; this way you save a push and pop

DecHiguy:

if sizeD
	PTR_DEC cx,si,wid
else
	sub	si,wid
endif


if sizeD
	push	cx		; if far data save higuy's segment
endif


if sizeD			; since comp( lo,higuy	) == 0 when higuy == lo
	push	cx		; check comparison first
	push	si
	push	SEG_lo
	push	OFF_lo
else
	push	si
	push	lo
endif

	call	comp		; ax = compare( lo,higuy  );
	add	sp,2*SIZE_DP


if sizeD
	pop	cx		; if far data restore higuy's segment
endif

	or	ax,ax
	jg	DecHiguyDone	; if ax > 0 then we are done dec'ing higuy
	jz	CheckHiguy	; if ax = 0 then see if higuy > lo
				; else set sgt = higuy and then dec higuy

if sizeD
	mov	SEG_sgt,cx	; set sgt = Higuy
	mov	OFF_sgt,si
else
	mov	sgt,si
endif
	jmp	DecHiguy



CheckHiguy:

if sizeD
	PTR_NEQ cx,si,SEG_lo,OFF_lo,DecHiguy
else
	cmp	si,lo
	jnz	DecHiguy
endif


DecHiguyDone:
	mov	dx,si		; higuy is now back to cx:dx

	pop	si		; restore loguy
if sizeD
	pop	bx
endif


;
;  3. if higuy <= loguy  break
;
; at this point  higuy = (cx:)dx  loguy = (bx:)si


if sizeD			; is higuy <= loguy
	PTR_LTE cx,dx,bx,si,IncDecSwapLoopDone
else
	cmp	dx,si
	jbe	IncDecSwapLoopDone
endif


;
;  4. swap( loguy,higuy  )
;

if sizeD
	push	ds		; must save ds for user's compare function
	mov	ds,bx		; loguy = ds:si
	mov	es,cx		; higuy = es:dx
endif
	mov	ax,wid		; put number of bytes to exchange in ax
				; before di gets trashed

	xchg	di,dx		; higuy = es:di

				; swap exchanges ds:si with es:di
	call	swap		; swap( loguy,higuy  );

	xchg	di,dx

if sizeD
	pop	ds		; restore ds for user's compare function
endif

if sizeD
	mov	SEG_sgt,cx	; update sgt
	mov	OFF_sgt,dx

	mov	SEG_slt,bx	; update slt
	mov	OFF_slt,si
else	;not sizeD
	mov	sgt,dx		; update sgt
	mov	slt,si		; update slt
endif	;not sizeD



	jmp	IncDecSwapLoop


; at this point loguy = (bx:)si  higuy = (cx:)dx
IncDecSwapLoopDone:

;
; 5. swap( lo,higuy  )
;

	mov	ax,wid		; put number of bytes to exchange in ax
				; before di gets trashed

if sizeD
	mov	es,cx		; put higuy into es:di
endif
	xchg	di,dx


if sizeD
	push	ds		; want to save ds for user's compare function
	push	si		; save loguy
	lds	si,lo		; lo = ds:es
else
	mov	cx,si		; save si(loguy) in cx
	mov	si,lo		; lo = si
endif

	call	swap		; swap( lo,higuy  );

if sizeD
	pop	si		; restore loguy  to (bx:)si
	pop	ds		; restore ds for user's compare function
else
	mov	si,cx		; resore loguy into si
endif

	xchg	di,dx		; restore higuy to (cx:)dx


; 6. setup recursion on top or bottom half

	; we want to recurse on the smallest half first
	; if hi - sgt < slt - lo then recurse on top half
	; otherwise recurse on bottom half

if sizeD			; loguy = hi
	mov	si,OFF_hi
	mov	bx,SEG_hi

	sub	si,OFF_sgt	;  loguy = hi - sgt
	sbb	ax,ax
	and	ax,__AHINCR
	sub	bx,ax
	sub	bx,SEG_sgt


	add	si,OFF_lo	; loguy = hi - sgt + lo
	sbb	ax,ax
	and	ax,__AHINCR
	add	bx,ax
	add	bx,SEG_lo


	sub	si,OFF_slt	; loguy = hi - sgt + lo - slt
	sbb	ax,ax
	and	ax,__AHINCR
	sub	bx,ax
	jc	TopHalfSmaller
	sub	bx,SEG_slt
	jc	TopHalfSmaller
else
	mov	si,hi		; loguy = hi
	sub	si,sgt		; loguy = hi - sgt
	add	si,lo		; loguy = hi - sgt + lo
	sub	si,slt		; loguy = hi - sgt + lo - slt
	jc	TopHalfSmaller
endif


BottomHalfSmaller:

;	stack		stack
;	-----		-----
;	hi	---->	hi
;	lo		sgt
;	sgt		slt
;	slt		lo


if sizeD
	mov	bx,SEG_lo	; tmp = lo
	mov	cx,OFF_lo

	mov	ax,SEG_sgt	; lo = sgt
	mov	SEG_lo,ax
	mov	ax,OFF_sgt
	mov	OFF_lo,ax

	mov	ax,SEG_slt	; sgt = slt
	mov	SEG_sgt,ax
	mov	ax,OFF_slt
	mov	OFF_sgt,ax

	mov	SEG_slt,bx	; slt = tmp
	mov	OFF_slt,cx

else
	mov	cx,lo		; tmp = lo

	mov	ax,sgt		; lo = sgt
	mov	lo,ax

	mov	ax,slt		; sgt = slt
	mov	sgt,ax

	mov	slt,cx		; slt = tmp
endif

	jmp	DoQuickSort	; skip check for sp < di since we just
				; added something to the stack


TopHalfSmaller:

;	stack		stack
;	-----		-----
;	hi	---->	slt
;	lo		lo
;	sgt		hi
;	slt		sgt



if sizeD
	mov	bx,SEG_hi	; tmp = hi
	mov	cx,OFF_hi

	mov	ax,SEG_slt	; hi = slt
	mov	SEG_hi,ax
	mov	ax,OFF_slt
	mov	OFF_hi,ax

	mov	ax,SEG_sgt	; slt = sgt
	mov	SEG_slt,ax
	mov	ax,OFF_sgt
	mov	OFF_slt,ax

	mov	SEG_sgt,bx	; sgt = tmp
	mov	OFF_sgt,cx

else
	mov	cx,hi		; tmp = hi

	mov	ax,slt		; hi = slt
	mov	hi,ax

	mov	ax,sgt		; slt = sgt
	mov	slt,ax

	mov	sgt,cx		; sgt = tmp
endif

	jmp	DoQuickSort	; skip check for sp < di since we just
				; added something to the stack






;   swap = swaps ax bytes of (ds:)si with (es:)di
;
;   REGISTERS
;	No registers are used in medium and large memory models.
;	In small and compact, bx is used.



swap	proc	near

if sizeD
	push	bx		; need to save loguy's segment value
endif

	mov	bx,ax

	test	bx,1
	jz	SwapWord

	dec	bx		; assume that si and di are even
	mov	al,[si+bx]	; if bx is odd then swap one byte
if sizeD			; and then swap the rest as words
	xchg	al,es:[di+bx]
else
	xchg	al,[di+bx]
endif
	mov	[si+bx],al

	jz	SwapDone	; check for a single byte swap

SwapWord:
	sub	bx,2
	mov	ax,[si+bx]
if sizeD
	xchg	ax,es:[di+bx]
else
	xchg	ax,[di+bx]
endif
	mov	[si+bx],ax
	jnz	SwapWord

SwapDone:

if sizeD
	pop	bx		; restore loguy's segment value
endif

	ret
swap	endp


sEnd

	end
