	title	Merge and Update Regions
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: mrgrgn.asm
;
; Routines to merge and update scans and regions
;
; Publics:
; WORD FAR PASCAL  MergeScan(LPRGN pA, BPRGN pB, LPRGN pD,
;			     WORD CountA, WORD CountB, WORD Style)
; WORD NEAR	   MergeRgn (HRGN hD, HRGN hA, HRGN hB, WORD Style, WORD fit)
; short	NEAR	   ScoreMoreCore()
; void NEAR	   UpdateRgn()
;
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; Merge two regions into a third region
;
; History:
;  July 26, 1991  Murray Sargent III [v-murrs]	set up separate region heap
;	Added comments, etc.
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include gdirgn.inc
	include gdimem.inc
	.286p
	include amacros.inc
	.list

;FIREWALLS	=	1

	externFP LocalReAlloc
ifdef	FIREWALLS
	externFP OutputDebugString
endif

;setlbl	TEXT				;pass the segment name to the label

page


sbegin	code

;MergeScan table
;
;	    0 0 0 0 0 0 0 0 1 1 1 1 1 1 1 1     inB (result of transition)
;	    0 0 0 0 1 1 1 1 0 0 0 0 1 1 1 1     inA (result of transition)
;	    0 0 1 1 0 0 1 1 0 0 1 1 0 0 1 1     B transition
;	    0 1 0 1 0 1 0 1 0 1 0 1 0 1 0 1     A transition
;	    x       x       x       x            impossible transitions
;	      a b +   a b +   a b +   a b +

tabs	db  0,0,0,1,0,0,1,0,0,1,0,0,0,1,1,1     ; And  Tab
	db  0,1,1,1,0,1,0,0,0,0,1,0,0,0,0,1     ; Or   Tab
	db  0,1,1,0,0,1,1,0,0,1,1,0,0,1,1,0     ; Xor  Tab
	db  0,1,0,0,0,1,1,1,0,0,0,1,0,0,1,0     ; Diff Tab


;MergeRgn table

tabr	dw	MergeScans		;00 0 0    And
	dw	DoNothing		;00 0 1
	dw	DoNothing		;00 1 0
	dw	DoNothing		;00 1 1

	dw	MergeScans		;01 0 0    Or
	dw	CopyAList		;01 0 1
	dw	CopyBList		;01 1 0
	dw	DoNothing		;01 1 1

	dw	MergeScans		;10 0 0    Xor
	dw	CopyAList		;10 0 1
	dw	CopyBList		;10 1 0
	dw	DoNothing		;10 1 1

	dw	MergeScans		;11 0 0    Diff
	dw	CopyAList		;11 0 1
	dw	DoNothing		;11 1 0
	dw	DoNothing		;11 1 1

MININCR	equ	256			;minimum increment for realloc of dst

assumes cs,code
assumes ds,data

ifdef	FIREWALLS
;----------------------------------------------------------------;
merge_flg:	db	"MergeRgn: end flag clobbered",13,10,0
merge_mem:	db	"MergeRgn: end of memory passed",13,10,0
merge_fail:	db	"MergeRgn: LocalRealloc failure",13,10,0
merge_err:	db	"MergeRgn: Error",13,10,0
endif
;----------------------------------------------------------------;


Aflag	equ	4
Bflag	equ	2
page

;--------------------------Public-Routine-------------------------------;
;
; WORD FAR PASCAL MergeScan(short FAR *pA, short *pB, short FAR *pD,
;			     short CountA, short CountB, short Style)
;
; Merges the scan list *pA containing CountA elements with the scan list
; *pB containing CountB elements according to the mode Style.  Returns
; ax = count of new scans and *pD = combined scan list.
;
;	Algorithm: is based on the observation that the two scans
;	    can be merged by using a merge sort front end that
;	    pulls the smallest from the front of the two stacks
;	    (or pulls both if equal) and a decision to keep or
;	    toss the pulled element using a finite state machine
;	    model.
;
;	    The states in the machine are the 4 boolean combinations
;	    of being in/out of an A interval and in/out of a B interval.
;	    there are 3 transition possibilities: 01 -	we pulled from A,
;	    10 - we pulled from B, 11 - we pulled from both.
;	    if the state is kept as a bit for inA and a bit for inB the
;	    state resulting form a transition is obtained by toggling
;	    the appropriate inA and inB bits.
;
;	    As with a standard finite state machine the (S,T) pair
;	    leads to an action (in this case Keep or Toss the pulled
;	    integer) and a new state.
;
;	    Since the new state is a simple function of the transition
;	    and the old state and the action is just a binary decision,
;	    keep or toss based on the ST pair, we use the ST pair as an
;	    index into a byte table with a 1 for keep and a 0 for toss.
;
;	    Throughout this routine bx is kept as
;		2 bits Tab select : 2 bits state : 2 bits transition
;
; Entry: pA => ascending sorted source list.
;	 pB => a similar list.
;	 pD => destination list.
;	 CountA = number of elements in A (can be 0).
;	 CountB = number of elements in B (can be 0).
;	 Style = 0 -> OR
;		 1 -> AND
;		 2 -> XOR
;		 3 -> DIFF (A - B)
;
; Return: ax = count of new scans.
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 22-Dec-1986 17:08:55	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; WORD FAR PASCAL MergeScan(LPRGN pA, BPRGN pB, LPRGN pD,
;			    WORD CountA, WORD CountB, WORD Style)
; {
;   count = 0;				// initialize count
;   tmpstyle = style;
;   tmpstyle = tmpstyle & 0x30;		// support only 4 styles
;
;Getsmaller:
;   tmpstyle = tmpstyle & 0x0FC;	// clear out transition area
;   CountA--;				// decrement counter of elements in A
;   if (no elements left in A)
;	goto NoAEl;
;
;   get next element of source list A;
;
;   CountB--;
;   if (no elements left in B) goto PickedA;
;
;   get next element of source list B;
;
;   if (element in A < element in B) goto PickedA;		// go get A
;   if (element in A > element in B) goto RetA_GetB;		// go get B
;
;   // else they are equal, so get both A and B
;
;   increment pointer into B;
;   compute A component of transition;
;   goto PickedB;
;
;NoAEl:
;   // no elements left in source list A
;
;   decrement element counter for source list B;
;   if (no elements left in B) goto MergeScanDone;		 // go finish
;
;RetA_GetBEl:
;   move pointer into source list A;
;   increment element counter for list A;
;
;GetBEl:
;   get next element from source list B;
;
;PickedB:
;   compute B component of transition;
;   goto KeepCheck;
;
;PickedA:
;   increment element counter for source list B;
;   compute A component of transition;
;
;KeepCheck:
;   if (indexed byte in table != 0) {
;	save source byte in destination;
;	increment destination count;
;   }
;   goto Getsmaller;   		// go get the next element
;
;MergeScanDone:
;   store count in destination;
;   return(count);
; }
;-----------------------------------------------------------------------;


cProc   MergeScan,<FAR,PUBLIC>,<si,di>

	parmW	segA		;segment for source
	parmW	pA		;*segA:pA = ascending sorted source list
	parmW	pB		;*RGNDATA:pB = ascending sorted source list
	parmW	segD		;destination segment
	parmW	pD		;*segD:pD = destination (in the worst case
				;this must be as long as A and B total)
	parmW	CountA		;# elements in A (can be 0)
	parmW	CountB		;# elements in B (can be 0)
	parmW	Style		;16*0 = OR
				;16*1 = AND
				;16*2 = XOR
				;16*3 = DIFF

cBegin
	stupds				;ds:RGNDATA
	mov	es,segD			;segment for destination
	mov	si,pA			;*si = source list A
	mov	di,pD			;*di = destination list
	mov	dx,pB			;*dx = source list B
        xor     cx,cx			;initialize count to zero
        mov     bx,style		;bx=style: only 4 styles supported

Getsmaller:
	and	bl,0fch			;clear out the transition section
	dec	CountA			;decrement counter of elements in A
	jl	short NoAEl		;jump if no elements in A

	push	ds
	mov	ds,segA			;far pointer
	lodsw				;ax = first word of source list A
	pop	ds			;ds:RGNDATA

	xchg	si,dx			;*dx=source list A, *si=source list B
	dec	CountB			;decrement counter of elements in B
	jl	short PickedA		;jump if no elements left in B

	cmp	ax,[si]			;compare 1st elements in lists A and B
	jl	short PickedA		;get A if element in A < element in B
	jg	short RetA_GetB		;get B if element in A > element in B

	inc	si			;else =, so get both A and B
	inc	si			;increment pointer into B
        xor     bl,0101b		;compute A component of transition
        jmp     short PickedB

NoAEl:	dec	CountB			;decrement element counter for list B
	jl	short MergeScanDone	;jump if no elements in B
	inc	CountA			;increment element counter for list A
	xchg	dx,si			;*dx=source list A, *si=source list B
        jmp     short GetBEl

RetA_GetB:
	dec	dx			;move pointer into source list A
        dec     dx
	inc	CountA			;increment element counter for list A
GetBEl:
	lodsw				;ax = next element of source list B

PickedB:
	xchg	dx,si			;*si=source list A, *dx=source list B
        xor     bl,1010b		;compute B component of transition
        jmp     short KeepCheck

PickedA:
	xchg	dx,si			;*si=source list A, *dx=source list B
	inc	CountB			;increment element counter for list B
        xor     bl,0101b		;compute A component of transition

KeepCheck:
        cmp     byte ptr tabs[bx],0	;Keep number we pulled ?
        je      short Getsmaller	;No, go get next number
        stosw				;Keep it - save in destination
        inc     cx			;Bump the destination count
        jmp     Getsmaller

MergeScanDone:
	xchg	ax,cx			;return the new scan count in ax
	stosw				;store PtCntToo

cEnd

page

;--------------------------Public-Routine-------------------------------;
;
; WORD NEAR MergeRgn (HRGN hD, HRGN hA, HRGN hB, WORD Style, WORD fit)
;
; Combines two source regions hA and hD into the destination region hD using
; the given style, where style is defined by:
;
;	0 = And (Intersection)
;	1 = Or (take both)
;	2 = Xor
;	3 = Diff	 (A - B)
;
; hA = source region A handle
; hB = source region B handle
; hD = destination region handle
; style = (style above)<<4
; DstSize = size of destination region allocated
;
; Return: ax = count of new scans
;
; Warnings:
;	si,di destroyed after call
;
; Effects:
;
; History:
;  Jan 21, 1987  	-by-	Hock Lee	    [hockl]
;	Changed 2 source region parameters to register parameters.
;	si and di are not preserved.
;  22-Dec-1986 17:08:55	-by-	Kent Settle	    [kentse]
;	Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
;
; WORD NEAR MergeRgn (HRGN hD, HRGN hA, HRGN hB, WORD Style, WORD fit)
; {
;   // initialization
;
;   setup scancount in Dest, fill with zeros;
;   setup BoundingRect, fill with zeros;
;   get scan pointers and counts from sources to stack;
;   get minimum Y to the top of the first scan;
;
;GetNextY:
;   // this will be the end of the current scan in the destination
;   // and the start of the next.  based on whether we are in or out
;   // of the the A and B sources, do one of the following:
;   // merge the 2 scans, copy one of the scans, move nothing
;
;   if (no more scans) return (region size);
;
;   if (A and B are in) goto MergeScans;
;   if (A and B are both out) goto DoNothing;
;   if ((A or B are out) && (style == AND)) goto DoNothing;
;
;   if ((B is out) && ((style == OR) || (style == XOR) || (style == DIFF))
;	goto CopyAList;
;
;   if ((A is out) && ((style == OR) || (style == XOR))
;	goto CopyBList;
;
;   else goto DoNothing;   		 // A is out and style is DIFF
;
;CopyAList:
;   Copy scan list from source A to destination;
;   goto TestForMerge;
;
;CopyBList:
;   Copy scan list from source B to destination;
;   goto TestForMerge;
;
;MergeScans:
;   if (not enough room)
;	return(0);  // exit with error if not enough room to merge
;
;   // go do merger
;
;   MergeScan(pAScan,pBScan,pNewDScan,AscnCount,BscnCount,style);
;
;   if (result of merge was null) goto TestForMerge;
;   goto DoNothing;	    // treat as if nothing was moved
;
;TestForMerge:
;   // depending on whether or not anything was moved, check to
;   // see if the set of scans that we moved can be merged with
;   // the previous one and merge it
;
;   if (newscan == oldscan)
;	goto FirstDscan;	// can't merge because this is first time
;
;   if (new and old point counts are different)
;	goto NoCombine;	// can't combine if different counts
;
;   if (not adjacent scans)
;	goto NoCombine;
;
;   if (x lists not the same)
;	goto NoCombine;
;
;   combine scans;
;   decrement scan count;
;   goto UpdateBRYs;     // go update boundingRect
;
;NoCombine:
;   update the bounding box X's;
;
;UpdateBRYs:
;   update the bounding box Y's;
;   update the scan count;
;
;DoNothing:
;   // ax is the bottom of the new list, however, since we do
;   // nothing we move this bottom up to the top for the next pass
;
;   scnPntTop[pNewDscan] = scnPntBottom[pBscan];
;   goto GetNextY;	    // go get the next y
; }
;-----------------------------------------------------------------------;

cProc	MergeRgn,<NEAR,PUBLIC>

	parmW	hD			;Handle of destination region
	parmW	hA			;Handle of source region A
	parmW	hB			;Handle of source region B
	parmW	Style
	parmW	DstSize

	localW	fit			;ptr to 1st byte after space allocated
					;for pD, used for merge fit check
	localW	acount
	localW	bcount
	localW	pOldDscan
	localW	pNewDscan
	localW	pAY
	localW	pBY
	localW	pD
	localW	pAscan
	localW	pBscan
	localW	state
	localW	change

cBegin					;ds:dgroup
	mov	bx,hD			;bx = handle of destination region
	mov	si,hA			;si = handle of source region A
	mov	di,hB			;di = handle of source region B

	stupds				;ds:RGNDATA
	LLock	si
	LLock	di
	smov	es,ds			;es:RGNDATA
	eLMHtoP si			;*_esi = source region A
	eLMHtoP di			;*_edi = source region B
	eLMHtoP	bx			;*_ebx = destination region
	mov	pD,bx			;*pD = destination region
	mov	ax,[si].rgnSCnt		;*si = one of the source regions
	add	ax,ax
	mov	acount,ax		;acount = # scan lines in region A
	lea	ax,[si].rgnScnList.scnPntTop
	lea	si,[si].rgnScnList.scnPntsX
	mov	pAScan,si		;*pAScan = X pairs in scan of region A
	mov	pAY,ax			;*pAY = first scnPntTop of region A

	mov	ax,[di].rgnSCnt
	add	ax,ax
	mov	bcount,ax		;bcount = # scan lines in region B
	lea	ax,[di].rgnScnList.scnPntTop
	lea	si,[di].rgnScnList.scnPntsX
	mov	pBScan,si		;*pBScan = X pairs in scan of region B
	mov	pBY,ax			;*pBY = first scnPntTop of region B
	and	Style,30h 		;Only 4 styles supported
	mov	di,bx
	add	bx,DstSize		;bx = end of destination
	mov	fit,bx

ifdef	FIREWALLS
;-----------------------------------------------;
; put a marker at fit				;
	dec	fit				;
	mov	[bx]-1,byte ptr 0FEh		;
endif						;
;-----------------------------------------------;

	lea	di,[di].rgnSize		;move past header (ilObjHead)
	mov	cx,7 			;initial Scan count = 0
	xor	ax,ax
	rep	stosw
	mov	pOldDscan,di		;remember pointers to the dest scan
	mov	pNewDscan,di
	mov	change,ax
	mov	bx,Style
	shr	bx,1
	or	bx,Aflag+Bflag		;mark both as out
	mov	state,bx

GetNextY:
	mov	si,pAY			;*pAY = first scnPntTop of region A
	mov	di,pBY			;*pBY = first scnPntTop of region B
	mov	bx,state		;first time change is zero so we'll
	mov	cx,change		;goto ComputeNewState
	mov	ax,cx
	xor	bx,ax
	and	ax,bx
	je	ComputeNewState 	;from the old changes
	test	ax,Aflag
	je	UpBptrs

UpAptrs:
	mov	dx,[si].(scnPntCnt-scnPntsX)
	inc	dx			;Skip over scnPtCntToo
	add	dx,dx			;dx = # bytes of A's scnPntsX
	add	si,dx			;*si = next scan node in A
	lea	dx,[si].scnPntsX
	mov	pAscan,dx
	inc	si
	inc	si			;*si = scnPntTop
	test	ax,Bflag
	je	ComputeNewState

UpBptrs:
	mov	dx,[di].(scnPntCnt-scnPntsX)
	inc	dx
	add	dx,dx			;dx = # bytes of B's scnPntsX
	add	di,dx			;*di = next scan node in B
	lea	dx,[di].scnPntsX
	mov	pBscan,dx
	inc	di
	inc	di

ComputeNewState:
	mov	state,bx

ClearTransition:
	xor	cx,cx

GetSmallest:
GetA:					;si = A ; di = B
	dec	acount
	jl	NoA
	lodsw				;ax = y1 from A
	xchg	si,di
	dec	bcount
	jl	short PulledA
	cmp	ax,[si]
	jl	short PulledA
	jg	short ReturnA_GetB
	inc	si			;else - pull both so bump Bptr
	inc	si
	xor	cl,Aflag		;compute A component of transition
	jmp	short PulledB

NoA:
	dec	bcount
	jl	short AllDone
	inc	acount
	xchg	di,si
	jmp	short GetB

ReturnA_GetB:
	dec	di
	dec	di
	inc	acount

GetB:	lodsw

PulledB:
	xchg	di,si
	xor	cl,Bflag		;compute B component of transition
	jmp	short KeepOrToss

PulledA:
	xchg	di,si
	inc	bcount
	xor	cl,Aflag		;compute A component of transition

KeepOrToss:
	mov	pAY,si
	mov	pBY,di
	mov	change,cx
	jmp	tabr[bx]

AllDone:
	mov	di,pD
	mov	ax,pNewDscan		;region size = pNewDscan - pD
	sub	ax,di
	mov	[di].rgnSize,ax		;Set and return region size

exit:
	mov	si,hA
	mov	di,hB
	LUnlock si
	LUnlock di
	dsEQdgp				;ds:dgroup

ifdef	FIREWALLS
;-----------------------------------------------;
; check marker at fit				;
	mov	bx,fit				;
	cmp	[bx],byte ptr 0FEh		;
	je	exit_ok				;
	mov	ax,offset _TEXT:merge_flg	;
	push	cx				;
	push	ax				;
	call	OutputDebugString		;
	int	3				;
exit_ok:					;
endif						;
;-----------------------------------------------;

cEnd

jGetNextY:
	jmp	GetNextY

Fail:	xor	ax,ax
	jmp	exit

CopyAList:
	mov	si,pAScan
	jmp	short CopyList

CopyBList:
	mov	si,pBScan

CopyList:
	mov	di,pNewDscan
	mov	[di].scnPntBottom,ax	;ax is the bottom of the new list
	cmp	[di].scnPntTop,ax
	jz	jGetNextY

	mov	ax,[si].scnPntCnt-scnPntsX	;X list entries needed
	mov	cx,ax
	call	ScoreMoreCore		;get more memory if necessary
	jcxz	Fail			;exit if failure

	mov	cx,ax
	rep	movsw
	stosw				;store scnPtCntToo as well


ifdef	FIREWALLS
;-----------------------------------------------;
; check that di is not past fit			;
	cmp	di,fit				;
	jbe	copy_ok				;
	mov	ax,offset _TEXT:merge_mem	;
	push	cx				;
	push	ax				;
	call	OutputDebugString		;
	int	3				;
copy_ok:					;
endif						;
;-----------------------------------------------;

	mov	di,pNewDscan
	jmp	short TestForMerge


MergeScans:
	mov	di,pNewDscan
	mov	[di].scnPntBottom,ax	;ax is the bottom of the new list
	cmp	[di].scnPntTop,ax
	jz	jGetNextY
	mov	si,pAScan
	mov	bx,pBScan
	mov	ax,[si].(scnPntCnt-scnPntsX)	;count for A list
	mov	dx,[bx].(scnPntCnt-scnPntsX)	;count for B list
	mov	cx,ax
	add	cx,dx			;total words required
	push	bx
	push	dx
	call	ScoreMoreCore		;get more memory if required
	pop	dx
	pop	bx
	jcxz	Fail
		 	;<lpAScan,pBScan,lpNewDScan,AscnCount,BscnCount,style>
	cCall	MergeScan,<ds,si,   bx,     ds,di,     ax,	 dx,    style>
	smov	es,ds			;want to keep ES==DS

ifdef	FIREWALLS
;-----------------------------------------------;
; check marker at fit				;
	mov	bx,fit				;
	cmp	[bx], byte ptr 0FEh		;
	je	Merge_ok3			;
	mov	ax,offset _TEXT:merge_flg	;
	push	cx				;
	push	ax				;
	call	OutputDebugString		;
	int	3				;
Merge_ok3:					;
endif						;
;-----------------------------------------------;

MergeScans10:
	sub	di,scnPntsX
	or	ax,ax			;if the result of the merge was null
	jne	short TestForMerge
	mov	ax,[di].scnPntBottom
	jmp	short DoNothing		;treat as if nothing moved

TestForMerge:
	mov	si,pOldDscan		;test if New can be merged with Old
	mov	bx,pD
	call	UpdateRgn
	mov	pOldDscan,si
	mov	pNewDscan,di

DoNothing:
	mov	di,pNewDscan		;ax = bottom of new list. However
	mov	[di].scnPntTop,ax	; since we do nothing, we move this
	jmp	GetNextY		;bottom to the top for the next pass


;--------------------------Public-Routine-------------------------------;
;
; short ScoreMoreCore()
;
; Allocates more memory for the destination of the merge if it's required
; Fixes up the pointers if the realloc is done.
; Changes di
;
; Entry: cx = number of entries required
;	 di = pNewDscan
;
; Returns: cx nonzero if successful
;	   di returns pNewDscan.scnPntsX
;
; Error returns: cx = 0 if memory allocation fails
;
; Warnings: Pointers to the destination block will change when the block
;	    moves.  pD, pOldDscan, pNewDscan are updated.
;	    Modifies di
;
; Registers Destroyed: cx, bx, dx
;
; Registers Preserved: ax, si, di, ds, es
;
; Effects:	updates size, fit, pD, pOldDscan, pNewDscan
;
; History: created by Ken Shirriff [t-kens] July 1988
;          Added code to check for segment wrap around [amitc] 9/19/91.
;-----------------------------------------------------------------------;
;----------------------------Pseudo-Code--------------------------------;
; short NEAR ScoreMoreCore()
; {
; // cx = words required in X list
; // di = pNewDscan
;   cx = cx*sizeof(int)+pNewDscan+scnPntsX+6 - fit
;   if (cx >=0) {
;     if (cx < MININCR) cx += MININCR
;     push ax, es
;     DstSize += cx
;     pOldDScan -= pD
;     di -= pD
;     ax = cx = LocalReAlloc(hD, DstSize, LMEM_MOVEABLE)
;     if (!cx) goto ScoreFail
;     pD = bx = LMHtoP(ax)
;     fit = DstSize + bx
;     pOldDscan += bx
;     pNewDscan = di = bx
; ScoreFail:
;     pop ES,ax
;   }
; ScoreSkip:
;   di += scnPntsX
; }
;-----------------------------------------------------------------------;

cProc	ScoreMoreCore,<NEAR,PUBLIC>

cBegin nogen

	add	cx,cx			;Multiply # words requested by 2
	add	cx,scnPntsX+2+scnPntsX	;Move to end of scnPntsX list
					;2 is for PtCntToo
					;Need space for next header too
					;we are within the end of the segment
	add	cx,di			;Add pNewDscan
	jnc	SMC_NoWrapAround	;does not wrap around the end of the seg

; we need to reallocate the segment as we will wrap around the 
; end of the segment.

	sub	cx,di			;get back the extra size that we need
	jmp	short SMC_NeedToReAlloc	;try and realloc.

SMC_NoWrapAround:
	sub	cx,fit			;amount we need to grow by
	jbe	ScoreSkip		;exit if we have enough memory

SMC_NeedToReAlloc:
	cmp	cx,MININCR		;don't grow by too small an amount
	jae	do_the_realloc
	add	cx,MININCR		;grow by 1 to 2 MININCRs

do_the_realloc:
	push	ax
	add	DstSize,cx		;update size
	mov	ax,pD
	sub	pOldDscan,ax		;change dest. pointers to offsets
	sub	di,ax			;di = offset of pNewDScan
	cCall	LocalReAlloc,<hD,DstSize,LMEM_MOVEABLE>

ifdef	FIREWALLS
;-----------------------------------------------;
	jcxz	realloc_fail			;
	jmp	exit_ok2			;
realloc_fail:					;
	mov	ax,offset _TEXT:merge_fail	;
	push	cx				;
	push	ax				;
	call	OutputDebugString		;
	int	3				;
exit_ok2:					;
endif						;
;-----------------------------------------------;
	jcxz	ScoreFail
	smov	es,ds			;es:RGNDATA
	xchg	bx,ax			;bx = hRGN
	LMHtoP	bx			;get new destination pointer
	mov	pD,bx
	mov	dx,DstSize		;change offsets back to pointers
	add	dx,bx
	mov	fit,dx

ifdef	FIREWALLS
;-----------------------------------------------;
; put a marker at fit				;
	push	bx				;
	dec	fit				;
	mov	bx,dx				;
	mov	[bx]-1,byte ptr 0FEh		;
	pop	bx				;
endif						;
;-----------------------------------------------;

	add	pOldDscan,bx
	add	di,bx			;di = new pNewDscan
	mov	pNewDscan,di
ScoreFail:
	pop	ax
ScoreOut:
	add	di,scnPntsX		;di = pNewDscan.scnPntsx
	ret
ScoreSkip:
	mov	cx,1			;Want to return TRUE
	jmp	ScoreOut

cEnd nogen


;--------------------------Public-Routine-------------------------------;
; void NEAR UpdateRgn()
;
; Combines last two scans if necessary, updates bounding box, updates
; counts.
;
; Entry: ax = number of runs in current scan
;	 *si = previous scan
;	 *di = current scan
;	 *bx = beginning of region
;
; Returns: *si = new previous scan
;	   *di = new current scan
;
; Error returns:
;
; Warnings:
;
; Registers Destroyed: cx, bx, dx
;
; Registers Preserved:
;
; Effects: updates region structure
;
; History: created by Ken Shirriff [t-kens] July 1988
;-----------------------------------------------------------------------;
;----------------------------Pseudo-Code--------------------------------;
; void NEAR UpdateRgn()
; {
; // ax = count of runs in scan
; // si = pointer to previous scan
; // di = pointer to current scan
; // bx = pointer to start of region
;   di->scnPntCnt = ax
;   if (ax > bx->rgnMaxScan) bx->rgnMaxScan = ax
;   if (si==di) goto FirstDscan
;   if (ax != si->scnPntCnt || di->scnPntTop!=si->scnPntBottom) goto NoCombine
;   if (si->scnPntsX scans != di->scnPntsX scans) goto NoCombine
;
;   // The two scans can be combined
;   si->scnPntBottom = di->scnPntBottom
;   bx->rgnSCnt--
;   goto UpdateBRYs
;
; FirstDscan:
;   // initialize bounding box
;   bx->rgnBBox.top = si->scnPntTop
;   bx->rgnBBox.left = MAXINT
;   bx->rgnBBox.right = MININT
;   bx->rgnBBox.bottom = MININT
;
; NoCombine:
;   di = di->scnPntsX+2+ax	// *di = start of next scan
;
; // update bounding box
; UpdateBRXs:
;   ax = di -> last x
;   if (ax > bx->rgnBBox.right) bx->rgnBBox.right = ax
;
; CheckLeft:
;   if (si->scnPntsX < bx->rgnBBox.left) bx->rgnBBox.left = si->scnPntsX
; UpdateBRYs:
;   if (si->scnBottom < bx->rgnBBox.bottom)
;        bx->rgnBBox.bottom = si->scnPntBottom
;   bx->rgnSCnt++
; }
;-----------------------------------------------------------------------;

; *si = old scan, *di = new scan, *bx = beginning of region

Public	UpdateRgn

UpdateRgn	proc	near

	mov	[di].scnPntCnt,ax	;save count in new scan list
	cmp	ax,[bx].rgnMaxScan	;see if rgnMaxScan needs updating
	jbe	short NoMaxUpdate
	mov	[bx].rgnMaxScan,ax

NoMaxUpdate:
	cmp	si,di			;if New = Old we can't merge
	je	FirstDscan		;because this is the first time
	cmp	ax,[si].scnPntCnt	;different counts -> can't combine
	jne	short NoCombine
	mov	dx,[di].scnPntTop
	cmp	dx,[si].scnPntBottom	;not adjacent scans -> can't combine
	jne	short NoCombine
	mov	dx,[di].scnPntBottom	;save bottom in case we can combine
	mov	cx,ax			;have to loop through the x's
	push	si
	push	di
	add	si,scnPntsX
	add	di,scnPntsX
	rep	cmpsw			;X lists not same -> can't combine
	pop	di
	pop	si
	jne	NoCombine
	mov	[si].scnPntBottom,dx	;WoW, they combined!
	dec	[bx].rgnSCnt		;so we don't have a new scan
	jmp	short UpdateBRYs

FirstDscan:
	mov	dx,[si].scnPntTop	;since this is the first time we must
	mov	[bx].rgnBBox.top,dx	;set the bounding rect to non null
	mov	dx,MAXINT
	mov	[bx].rgnBBox.left,dx
	neg	dx
	mov	[bx].rgnBBox.right,dx
	mov	[bx].rgnBBox.bottom,dx

NoCombine:	; *di = new scan, *si = old scan, *bx = beginning of region
	mov	si,di			;*si = last scan added
	lea	di,[di].scnPntsX+2	;account for PtCntToo
	add	ax,ax
	add	di,ax			;*di = next new scan

UpdateBRXs:
	mov	ax,-4[di]		;ax = max x value of old scan node
	cmp	ax,[bx].rgnBBox.right
	jle	short CheckLeft
	mov	[bx].rgnBBox.right,ax

CheckLeft:				;*si = last scan added
	mov	ax,[si].scnPntsX	;ax = min x value of old scan node
	cmp	ax,[bx].rgnBBox.left
	jge	short UpdateBRYs
	mov	[bx].rgnBBox.left,ax

UpdateBRYs:
	mov	ax,[si].scnPntBottom	;ax = max y value of old scan node
	cmp	ax,[bx].rgnBBox.bottom
	jle	short UpdateScanCount
	mov	[bx].rgnBBox.bottom,ax

UpdateScanCount:
	inc	[bx].rgnSCnt
	ret

UpdateRgn	endp

sEnd

end
