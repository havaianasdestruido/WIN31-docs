	title	rgnwalk
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: rgnwalk.asm
;
; Walk thru a region, checking for intersection with a given rectangle.
; 
; Created:
; Author:
;
; Publics:
;	BOOL FAR PASCAL RgnWalk(PRGNSTATE pState)
;	CF NEAR SetupRectYs(void)
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; Perhaps have the region state hold the X coordinate of the end of the
; scan?  Perhaps not possible because regions can change between steps?
; Currently no routines change the rgsRetRect. August 15, 1991
;
; Walk through given region, checking for intersections with the
; given rectangle.  The caller specifies the direction for walking
; through the region (UP or DOWN and LEFT or RIGHT).   Once an
; intersecting rectangle is found, it is returned to the caller.
; The idea is that it return ALL intersecting rectangles, one
; at a time.
;
; In order to do this, a structure containing the current 'state'
; of the walk is sent to and is updated by the routine.  This
; basically contains the location of the last sub-region that
; had a successful intersection.  With it, the routine can continue
; where it left off the last time it was called.
;
; If N386 is defined, the regions are referenced with 32-bit offsets.
; The regions themselves are assumed to be less than 64K in size. This
; assumption can be relaxed by changing the RGN structure and associated
; code accordingly, but the generalization shouldn't be necessary for
; 300-dpi printers or lower resolution devices.
;
; given:
;	  current STATE
;	      rgsHRgn		handle to the region
;	      rgsFlags		DoIntersection/WalkDirection/StartWalk
;	      rgsInterRect	rectangle to intersect with
;	      rgsRetRect	to be filled in.  resultant rectangle
;	      *rgsScan		last scan looked at
;	      *rgsXInterval	last X interval checked
;					  InterRect need not be set
;				  1 ==> intersect with InterRect
;
; History:
;
;  July 22, 1991  Murray Sargent III [v-murrs]	set up separate region heap
;  July 21, 1991  Murray Sargent III [v-murrs]	changed to 16/32-bit offsets
;  July 19, 1991  More efficent.  No segment loads	    RAL
;
;  16-sep-86	  Kent Settle [kentse]
;	  Let's talk some major sort of revisions.
;	  Changed the structure of a SCAN node.  Now, instead of
;	  having scnPntCnt only on the top, it is also included
;	  on the bottom (scnPtCntToo).  This allows traversal
;	  UP the scan list.  To go up to the previous scan, simply
;	  look at its bottom (one word up from current scan) to get
;	  its scnPntCnt. With this number its size can be calculated
;	  and to move up, simply subtract that offset.
;
;	  This change also involved updating the various region
;	  creation routines to put in this extra word of information
;	  at the BOTTOM of each scan node.  also, any routine that
;	  accessed the structures directly had to be made aware
;	  of the one word of extra offset.
;
; For pseudo code, see rgnwalk.pcd
;
;-----------------------------------------------------------------------;

	.286				;Unless N386 defined (see amacros.inc)
        .xlist
        include cmacros.inc
        include gditype.inc
        include gdirgn.inc
        include gdiobj.inc
	include amacros.inc		;Put last since may set .386
        .list

IncXFlag	equ	1		;Move-right direction mask
IncYFlag	equ	2		;Move-down direction mask

sBegin  code
assumes cs,code
assumes ds,data
page


;--------------------------Public-Routine-------------------------------;
;
; BOOL FAR PASCAL RgnWalk(PRGNSTATE pState)
;
; Walk through a region, checking for intersections with the given rectangle.
;
; Return: ax = 0 if no intersection found.
;	  ax = 1 InterRect is at least partially contained in region.
;		 ResultRect is filled in. State is updated.
;
; Warnings:
;   	      This routine sets BP to point at the rgnstate so that
;	      SS:BP points at the state structure for the remainder of
;	      the procedure, i.e., do NOT use bp to reference pState after
;	      the mov	bp, WORD PTR [pState] instruction.
;
;	      ah/al = DoIntersection/direction flags thruout rgnwalk
;
;	      ifdef N386, high words of ebx, esi, edi are destroyed
;
;	      ds is used to address the region data; it does not address
;	      any other GDI data.  See stupds/rstrds macros
;
; Effects:
;
; History:
;  Wed 17-Dec-1986 10:30:23	-by-	Kent Settle	    [kentse]
;	Added headers and comments.
;-----------------------------------------------------------------------;

GoUpOneScan	MACRO			;This macro illustrates 16/32 code
	_movzx	_ebx,<word ptr [_esi-2]> ;_ebx = # points in previous scan node
ifdef	N386
	lea	ebx,[ebx+ebx+scnPntsX+2] ;ebx = # bytes of previous scan node
else
	add	bx,bx			;2 bytes per X coordinate
	add	bx,scnPntsX+2		;bx = # bytes of previous scan node
endif
	sub	_esi,_ebx		;*_esi = previous scan node
	ENDM

PUBLIC RgnWalk

RgnWalk proc far
	pState equ [bp+6]

	push	bp			;;;cBegin  RgnWalk nogen
	mov	bp,sp
	push	_esi
	push	_edi
	svupds	ax			;Push ds; setup ds:RGNDATA

	mov	bp,pState		;*ss:bp = current state of walk
	mov	ax,[bp].rgsFlags	;ah/al = doIntersect/direction
	test	al,STARTWALK		;Start up walk?
	jnz	@F      		;  yes ==> need to start walk
        jmp     ContinueWalk            ;  no ==> already in walk, so continue
@@:

;This is the first time the routine is called for the region, so we need
;to set up the STATE for the beginning.  This involves calculating the
;first scan to look at and the first interval within that scan.

	and	al,NOT STARTWALK	;Signal walk started
	mov	[bp].rgsFlags,ax
	mov	si,[bp].rgsHRgn		;si = handle to current region
;	mov	_esi,[si]		;*_esi = current region (32-bit alloc)
	_movzx	_esi,<word ptr [si]>	;*_esi = current region (16-bit alloc)

;The following validation needs to be eliminated for real retail
        mov     cx,[_esi].ilObjType
        and     cx,NOT OBJ_FLAGS
	cmp	cx,OBJ_RGN	        ;Region object?
	jz	short rgnWl1		;Yes, go ahead
	int	3			;No, break to debugger

rgnWl1:	cmp	[_esi].rgnSCnt,0	;Empty region ?
	je	AllDone 		;Yup. Done 'o rama

;If do intersection, check for zero overlap.

if 0					;Doesn't seem to improve current perf.
	or	ah,ah			;Do intersection?
	jz	short RgnWl2		;No
	mov	bx,[bp].rgsInterRect.bottom
	cmp	bx,[_esi].rgnBBox.top	;InterRect above region?
	jl	short AllDone		;Yes, return 0
	mov	bx,[bp].rgsInterRect.top
	cmp	bx,[_esi].rgnBBox.bottom	;InterRect below region?
	jg	short AllDone		;Yes, return 0
	mov	bx,[bp].rgsInterRect.right
	cmp	bx,[_esi].rgnBBox.left	;InterRect left of region?
	jl	short AllDone		;Yes, return 0
;	mov	bx,[bp].rgsInterRect.left	;This check fails. Why ???
;	cmp	bx,[_esi].rgnBBox.right	;InterRect right of region?
;	jg	short AllDone		;Yes, return 0
endif

RgnWl2:	test	al,IncYFlag		;Going up?
        jne     short PointToTop	;  no ==> go to the top scan node
					;  yes ==> go to the bottom scan node
PointToBot:				
ifdef	N386
	movzx	ebx,[esi].rgnSize	;ebx = # bytes in current region
	add	esi,ebx			;*esi = following region
else
	add	si,[si].rgnSize	
endif
	GoUpOneScan			;*_esi = curr region bottom scan node 
	jmp	short StartNewScan

PointToTop:
        lea	_esi,[_esi].rgnScnList	;*_esi = first scan node

StartNewScan:
	mov	[bp].rgsScan,_esi	;Save new scan in state
	call	SetupRectYs		;Set top and bottom of RetRect
	jc	short GetNextScan	;Go to next scan if rect is null

;Now we have a new scan with a Y overlap established.  Time to look at
;the X intervals.  First, we get to the right starting X (left or right
;depending on the direction of the walk).

	lea	_edi, [_esi].scnPntsX	;*_edi = first interval of scan node
	test	al,IncXFlag		;Move to the right?
	jne	short StartNewInterval	;  yes ==> already pointing there
					;  no ==> move to last interval
	_movzx	_ebx,[_esi].scnPntCnt	;Calculate offset to end of intervals
	add	_ebx,_ebx
	lea	_edi,[_edi+_ebx-4]	;*_edi = last X interval

StartNewInterval:
	mov	[bp].rgsXInterval,_edi	;Save new *XInterval in state
	mov	dx,[_edi] 		;dx = Xinterval_left
	mov	bx,[_edi+2]		;bx = Xinterval_right
	or	ah,ah			;Do X intersection?
	jz	short SetXs		; no ==> set interval's Xs

	mov	cx,[bp].rgsInterRect.left ;cx = intersection-rectangle left
	cmp	dx,cx			;Interval left > InterRect.left ?
        jg      short SetLeft		;Set dx = max(Xinterval_left,
	mov	dx,cx			; 	      InterRect.left)

SetLeft:
	mov	cx,[bp].rgsInterRect.right    ;cx = intersection-rect right
	cmp	bx,cx			;Interval right < InterRect.right ?
        jl      short SetRight		;Set bx = min(Xinterval_right,
	mov	bx,cx			;	      InterRect.right)

SetRight:				;Is there an X overlap?
	cmp	dx,bx			;left < right ?
        jmpge	GetNextInterval		;  no ==> go on to next X interval
					;  yes ==> set Xs of RetRect
SetXs:
	mov	[bp].rgsRetRect.left,dx	;Store larger left
	mov	[bp].rgsRetRect.right,bx ;Store smaller right
	mov	al,1			;Return 1, i.e., got it
exit:
	rstrds
	pop	_edi
	pop	_esi
	pop	bp
	or	ax,ax
	ret	2			;Pop near ptr to region state

AllDone:				;finished with walk ==> no RetRect
	xor	ax,ax
	jmp	exit


;The walk started during a previous call is being continued.  To get
;back in the tracks, we need to set the top and bottom of the RetRect
;to the values determined by the current scan (they are not guaranteed
;to remain unchanged).  Then we can just go on with the next interval
;since everything else is already set.

ContinueWalk:
	mov	_esi,[bp].rgsScan	;*_esi = current scan
	call	SetupRectYs		;Set top and bottom of RetRect
	jnc	short GetNextInterval 	;  yes ==> go on to next interval
		   ; note: this is bad news... we HAD an overlap last time...

;Get the next scan, moving in the proper direction from the current one.
;If we have walked to the end of the scan list,  exit routine with 0.

GetNextScan:                        	;si --> pScan we just did
	mov	di,[bp].rgsHRgn		;di = handle to current region
;	mov	_edi,[di]		;*_edi = current region (32-bit alloc)
	_movzx	_edi,<word ptr [di]>	;*_edi = current region (16-bit alloc)
	cmp	[_edi].rgnSCnt,1	;Scan count = 1?
	je	AllDone			;  yes ==> we just finished last one
	test	al,IncYFlag		;  no ==> go one and do next one
        jne     short MoveDown

MoveUp:
	lea	_edi,[_edi].rgnScnList	;*_edi = first scan
	cmp	_esi,_edi		;Did we just do first scan ?
	je	AllDone			;  yes ==> done with going up
	GoUpOneScan			;  no ==> go up one scan

	or	ah,ah			;Do intersection?
	jz	short jmpStartNewScan	;No

	mov	cx,[bp].rgsInterRect.top ;cx = intersection rectangle top
	cmp	cx,[_esi].scnPntBottom	;InterRect.top > scan bottom?
	jge	AllDone			;Yes, we're done
jmpStartNewScan:
	jmp	StartNewScan		;No, work to do
	
MoveDown:				;This is the simple direction
	_movzx	_ebx,[_esi].scnPntCnt	;_ebx = # points in scan node
	add	bx, bx			;_ebx = # bytes in x coordinates
	lea	_esi,[_esi+_ebx+2].scnPntsX	;*_esi = next scan node
ifdef	N386
	mov	bx,[edi].rgnSize	;ebx = region size in bytes
	add	edi,ebx			;*edi = bottom of region
else
	add	di,[di].rgnSize
endif
	cmp	_esi,_edi		;_esi past last scan of region ?
	je 	AllDone			;  yes ==> all done with walk
	or	ah, ah			;Do intersection?
	jz	jmpStartNewScan		;No

	mov	cx,[bp].rgsInterRect.bottom   ;cx = intersect rect bottom
	cmp	cx,[_esi].scnPntTop	;InterRect bottom <= scan top ?
	jle	AllDone			;  yes, we're done
	jmp	StartNewScan		;  no ==> process this scan


;Get the next X interval to be looked at, based on the direction of
;the walk.  If we already looked at the last interval, it's time to
;move onto the next scan.

GetNextInterval:
	cmp	[_esi].scnPntCnt,2	;Only one interval (2 pts) ?
	je	GetNextScan		;  yes ==> we did it.  Goto next scan
	mov	_edi,[bp].rgsXInterval	;*_edi = current X interval (32-bit)
	test	al,IncXFlag		;Are we moving to the right?
	jne	short MoveToRight	;  yes ==> move there
					;  no  ==> move left
MoveToLeft:
	lea	_ebx,[_esi].scnPntsX	;*_ebx = first X interval
	cmp	_edi,_ebx		;Is current X interval the first one?
	je	GetNextScan		;  yes ==> done with this scan 
	sub	_edi,4			;  no  ==> move up one interval
	jmp	StartNewInterval	;          process new interval

MoveToRight:
	add	_edi,4			;Advance to the right
	_movzx	_ebx,[_esi].scnPntCnt	;Get past last interval
	add	bx,bx			;2 bytes per point
	lea	_ebx,[_ebx+_esi].scnPntsX ;*_ebx end of interval list
	cmp	_ebx,_edi		;Did we advance past last interval?
	je	GetNextScan		;  yes ==> done with this scan node
	jmp	StartNewInterval	;  no ==> process new interval

RgnWalk endp


;--------------------------Public-Routine-------------------------------;
;
; CF NEAR SetupRectYs(void)
;
; Set top and bottom of resultant rectangle based on current scan, that is,
; if (ah != 0) (do intersection) then
;
; [bp].rgsRetRect.top	 = max([_esi].scnPntTop,    [bp].rgsInterRect.top)
; [bp].rgsRetRect.bottom = min([_esi].scnPntBottom, [bp].rgsInterRect.bottom)
;
; Entry: *ss:bp = current region state.
;	 *ds:_esi = current scan.
;	 ah != 0 if must do intersection
;
; Returns: RC if rectangle is null.
;	   RNC if rectangle is nonnull
;
; Error Returns:
;
; Registers Destroyed: bx, dx
;
; Calls: None.
;
; History:
; Wed 17-Dec-1986 10:30:23	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

SetupRectYs	proc	near

	mov	dx,[_esi].scnPntTop		;dx = current scan top
	mov	bx,[_esi].scnPntBottom		;bx = current scan bottom
	or	ah, ah				;Do intersection?
	jz	short SetYs			;  no ==> use these values

	mov	cx,[bp].rgsInterRect.top	;cx = intersect rectangle top
	cmp	dx,cx				;Scan top > InterRect.top ?
	jg	short SetTop			;Yes
	mov	dx,cx				;dx = max top

SetTop:
	mov	cx,[bp].rgsInterRect.bottom	;cx = intersect rect bottom
	cmp	bx,cx				;Scan bottom<InterRect.bottom?
	jl	short SetBottom			;Yes
	mov	bx,cx				;bx = min bottom

SetBottom:
	cmp	dx,bx			 	;max top >= min bottom ?
	jge	FailRectYs			; yes ==> RC, i.e., failure
						; no ==> set values in RetRect
SetYs:
	mov	[bp].rgsRetRect.top,dx		;Store larger top
	mov	[bp].rgsRetRect.bottom,bx	;Store smaller bottom
	clc					;RNC, i.e., everything is fine
	ret

FailRectYs:
	stc					;RC, i.e., failure
	ret

SetupRectYs	endp

sEnd
end
