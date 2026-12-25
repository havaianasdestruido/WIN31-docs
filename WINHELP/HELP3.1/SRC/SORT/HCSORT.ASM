;
;	-	-	-	-	-	-	-	-	-
;
	TITLE	SearchSubs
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
wMIN_PARTITION	EQU	5	; This tells me when to stop quick-sorting
				;  and when to start insertion-sorting.  If
				;  this is made zero, the thing will quick-
				;  sort all the way to the end.
;
wWIDTH	EQU	4		; Width of an element sorted.
;
;	-	-	-	-	-	-	-	-	-
;
;	Fun simple arithmetic macros.
;
;	Multiples a register argument by four.
;
QUAD	MACRO	Reg
	shl	Reg, 2
ENDM
;
;	Divides a register argument by eight.
;
EIGHTH	MACRO	Reg
	shr	Reg, 3
ENDM
;
;	-	-	-	-	-	-	-	-	-
;
;	This macro swaps 4 bytes at DS:SI with 4 at DS:DI.  SI and AX get
;	trashed.  Note that you'll have to change it if you change wWIDTH
;	to something other than four.
;
SWAP4	MACRO
	mov	ax, WORD PTR [si]
	xchg	ax, WORD PTR [di]
	mov	WORD PTR [si], ax
	inc	si
	inc	si
	mov	ax, WORD PTR [si]
	xchg	ax, WORD PTR [di + 2]
	mov	WORD PTR [si], ax
ENDM
;
;	-	-	-	-	-	-	-	-	-
;
SORT_COMPARE	MACRO rgbStrTab
	push	ds
	push	bx
	mov	bx, OFF_rgbStrTab
	mov	dx, SEG_rgbStrTab
	les	di, [di]
	lds	si, [si]
	COMPARE
	pop	bx
	pop	ds
ENDM
;
;	-	-	-	-	-	-	-	-	-
;
;	PUBLIC	void DEFAULT PASCAL VQsort(
;		PPMB	ppmb,
;		short	nNum);
;
;	This routine performs a quick-sort on "ppmb", which is an array of
;	pointers to word keys.
;
;	The quick-sort has the following neat features that supposedly enhance
;	performance (according to Knuth and others):
;
;	1)	It drops out when it's nearly done and finishes off with an
;		insertion-sort.
;
;	2)	It uses the "median of three" method to choose a pivot
;		element.
;
;	3)	The routine is non-recursive.  It uses a stack instead of
;		recursing.  I use the machine stack for this rather than
;		allocating my own.
;
cProc	VQsort, <PUBLIC, PASCAL>, <di, si, ds>
	ParmD	ppmb
	ParmD	rgbStrTab
	ParmW	nNum
	LocalW	i
	LocalW	j
	LocalW	wLeft
	LocalW	wRight
	LocalW	wEnd
	LocalW	wMiddle
	LocalW	nStackP
cBegin
;
;	Initialize variables, initialize stack.
;
	mov	nStackP, sp		; nStackP = SP;
	lds	bx, ppmb		; DS:BX = ppmb;
	mov	wLeft, bx		; wLeft = BX;
	push	bx			; Push(wLeft);
	mov	ax, nNum		; wRight = ((wNum - 1) * wWIDTH) + BX;
	dec	ax		; << Note that this is a sleazy way
	QUAD	ax		; << to multiply by 4, so if wWIDTH,
				;    which is 4, changes, this must
	add	ax, bx		;    also change.
	mov	wRight, ax
	push	ax			; Push(wRight);
;
;	Top of quick-sort loop.
;
osOuterTop:				; do {
	mov	cx, wRight  ; <<- Note	;   if ((wRight + wWIDTH > wRight)
	mov	ax, cx
	add	ax, wWIDTH
	cmp	ax, cx		
	ja	os1stCheckOK
	jmp	osPop
os1stCheckOK:
			; CX = wRight
	cmp	wLeft, cx		;     && (wLeft < wRight)
	jb	os2ndCheckOK
	jmp	osPop
os2ndCheckOK:
			; CX = wRight
	sub	cx, wLeft		;     && (wRight - wLeft > wPART)) {
	cmp	cx, wMIN_PARTITION * wWIDTH
	ja	os3rdCheckOK
	jmp	osPop
os3rdCheckOK:
;
;	"Median of three" garbage follows.  This stuff is horrendous, so don't
;	look too closely or you'll get brain damage.  What it's doing is that
;	I'm comparing the first element in the partition against the last
;	element and the element that's in the middle.  The median of these,
;	meaning the one that is neither the lowest nor the highest is the one
;	I use as the pivot.
;
	mov	cx, wLeft		;     wMiddle = wLeft + (((wRight -
	mov	ax, wRight		;        wLeft) / wWIDTH) / 2)
	sub	ax, cx			;        * wWIDTH;
	EIGHTH	ax
	QUAD	ax
	add	cx, ax
	mov	wMiddle, cx
	mov	si, wLeft		;     if (Cmp(ppmb+wLeft,
	mov	di, wRight		;       ppmb+wRight) < 0)
	SORT_COMPARE rgbStrTab
	jb	osLeftLtRight
	jmp	osLeftGrEqRight
osLeftLtRight:
	mov	si, wRight		;       if (Cmp(ppmb + wRight,
	mov	di, wMiddle		;         ppmb + wMiddle) < 0)
	SORT_COMPARE rgbStrTab
	jae	osNextClause
	jmp	osDontSet		;	  goto DontSet;
osNextClause:
	mov	si, wLeft		;       else if (Cmp(ppmb + wLeft,
	mov	di, wMiddle		;         ppmb + wMiddle) < 0)
	SORT_COMPARE rgbStrTab
	jae	osMedSetLeft
osMedSetMiddle:				; SetMiddle:
	mov	di, wMiddle		;         wMedian = wMiddle;
	jmp	osSet			;       else
osMedSetLeft:				; SetLeft:
	mov	di, wLeft		;         wMedian = wLeft;
	jmp	osSet
osLeftGrEqRight:
	mov	si, wLeft		;     else if (Cmp(ppmb + wLeft,
	mov	di, wMiddle		;       ppmb + wMiddle) < 0)
	SORT_COMPARE rgbStrTab
	jb	osMedSetLeft		;       goto SetLeft;
	mov	si, wRight		;     else if (Cmp(ppmb+wRight,
	mov	di, wMiddle		;       ppmb+wMiddle) < 0)
	SORT_COMPARE rgbStrTab
	jae	osDontSet		;       goto SetMiddle;
	jmp	osMedSetMiddle		;     else
osSet:		; DI == wMedian		;	goto DontSet;
	mov	si, wRight		;
	SWAP4				;     Swap(wRight, wMedian);
;
;	End of "median of three" garbage, start of quick-sort logic.
;
osDontSet:				; DontSet:
	mov	ax, wLeft		;     i = wLeft - wWIDTH;
	sub	ax, wWIDTH
	mov	i, ax
	mov	ax, wRight
	mov	j, ax			;     j = wRight;
osInnerTop:				;     for (;;) {
osILoopTop:				;       do {
	mov	si, i			;         i += wWIDTH;
	add	si, wWIDTH
	mov	i, si
	mov	di, wRight		;       } while (Cmp(ppmb + i,
	SORT_COMPARE rgbStrTab		;         ppmb + wRight) < 0);
	jb	osILoopTop
osJLoopTop:				;       do {
	mov	si, j			;         if (j == BX)
	cmp	si, bx			;           break;
	je	osJOut
	sub	si, wWIDTH		;         j -= wWIDTH;
	mov	j, si
	mov	di, wRight		;       } while (Cmp(ppmb + j,
	SORT_COMPARE rgbStrTab		;         ppmb + wRight) > 0);
	ja	osJLoopTop
osJOut:
	mov	dx, i ; <<- Note	;       if (j <= i)
	mov	di, j
	cmp	di, dx			;         break;
	jbe	osInnerOut
	mov	si, dx			;       Swap4(ppmb + i,
	SWAP4				;         ppmb + j);
	jmp	osInnerTop		;     }
osInnerOut:
	mov	si, dx			;     Swap4(ppmb + i,
	mov	cx, wRight		;       ppmb + wRight);
	mov	di, cx
	SWAP4
	mov	ax, dx			;     if (i - wLeft > wRight - i) {
	sub	ax, wLeft
	sub	cx, dx
	cmp	ax, cx
	jbe	osBranch2
	push	wLeft			;       Push(wLeft);
	mov	ax, dx			;       Push(i - wWIDTH);
	sub	ax, wWIDTH
	push	ax
	add	ax, wWIDTH * 2		;       wLeft = i + wWIDTH;
	mov	wLeft, ax
	jmp	osOuterCheck
osBranch2:				;     } else {
			; DX = i
	mov	ax, dx			;       Push(i + wWIDTH);
	add	ax, wWIDTH
	push	ax
	push	wRight			;       Push(wRight);
	sub	ax, wWIDTH * 2		;       wRight = ax - wWIDTH;
	mov	wRight, ax
	jmp	osOuterCheck		;     }
osPop:					;   } else {
	pop	wRight			;     wRight = nPop();
	pop	wLeft			;     wLeft = nPop();
					;   }
osOuterCheck:				; } while (SP != nStackP);
	cmp	nStackP, sp
	je	osIns
	jmp	osOuterTop
;
;	End of quick-sort loop, start of insertion sort.
;
osIns:
	mov	ax, nNum		; wEnd = nNum * wWIDTH + BX;
	QUAD	ax
	add	ax, bx
	mov	wEnd, ax
	mov	ax, bx			; i = wWIDTH + BX;
	add	ax, wWIDTH
	mov	i, ax
osInsOuterTop:
	mov	si, i			; while (i < wEnd) {
	cmp	si, wEnd
	jb	osInsInnerTop
	jmp	osInsOuterOut
osInsInnerTop:
	mov	j, si			;   j = i;
	cmp	si, bx			;   while ((j > BX) &&
	jbe	osInsInnerOut
	mov	di, si			;     (Cmp(ppmb + j - wWIDTH,
	sub	si, wWIDTH		;       ppmb + j) > 0)) {
	SORT_COMPARE rgbStrTab
	jbe	osInsInnerOut
	mov	si, j			;     Swap4(ppmb + j,
	mov	di, si			;       ppmb + j - wWIDTH);
	sub	di, wWIDTH
	SWAP4
	mov	si, j 			;     j -= wWIDTH;
	sub	si, wWidth	; SI must equal the new "j" at this point.
	jmp	osInsInnerTop		;   }
osInsInnerOut:
	add	i, wWIDTH		;   i += wWIDTH;
	jmp	osInsOuterTop		; }
osInsOuterOut:
cEnd
;
sEnd	CodeSeg
;
;	-	-	-	-	-	-	-	-	-
;
	END
;
;	-	-	-	-	-	-	-	-	-
;
