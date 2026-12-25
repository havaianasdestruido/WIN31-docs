	title	line clip to rect
	%out	testLC
	page	,132

;-----------------------------Module-Header---------------------------------;
; Module Name: TESTLC.ASM
;
; Determines if (and how) a line is clipped by a given rectangle.
; Created: 20-October-1986
; Author: Ron Gery [rong]
;
; Copyright (c) 1986, 1987  Microsoft Corporation
;
;---------------------------------------------------------------------------;

.xlist
	include	cmacros.inc
        include gditype.inc
.list

createSeg _OUTMAN,nres,byte,public,CODE
assumes	cs,nres
assumes ds,data
sBegin	nres

;-----------------------------Private-Macro---------------------------------;
; cmp32j
;
; This macro, given two 32 bit numbers, a destination and a 
; conditional jump opcode, performs a compare on the 32 bit numbers
; and jumps to the given label if the conditional jump applies.
; Otherwise, flow of control falls through.
;
; both numbers are assumed to be positive.
;
; Entry:
;	LO1, HI1		hi and low words of first number
;	LO2, HI2		hi and low words of second number
;	WHERE			label to where conditional jump goes
;	COND			one of "jae","ja","jbe", and "jb"
;
; History:
;	dec-86	[rong] ...	wrote it
;
;-----------------------------------------------------------------------------;

cmp32j	macro	LO1,HI1,LO2,HI2,WHERE,COND
	local	cmp32j_done

	cmp	HI1,HI2
	IFIDN	<COND>,<jae>
	jg	WHERE
	jl	cmp32j_done		;;if HI1 < HI2, then N1 < N2
	ENDIF
	IFIDN	<COND>,<ja>
	jg	WHERE
	jl	cmp32j_done		;;if HI1 < HI2, then N1 < N2
	ENDIF
	IFIDN	<COND>,<jb>
	jl	WHERE
	jg	cmp32j_done		;;if HI1 > HI2, then N1 > N2
	ENDIF
	IFIDN	<COND>,<jbe>
	jl	WHERE
	jg	cmp32j_done		;;if HI1 > HI2, then N1 > N2
	ENDIF
	cmp	LO1,LO2
	COND	WHERE

cmp32j_done:
	endm

SIGN_ZERO	equ	0
SIGN_POS	equ	1
SIGN_NEG	equ	2

ROUND_DOWN	equ	1
ROUND_OFF	equ	2
ROUND_UP	equ	4

		; constants for rectangle intersections
RECT_INSIDE	equ	0
RECT_LEFT	equ	1		;these are numbered to allow for
RECT_RIGHT	equ	2		;nice casing, when the time comes
RECT_TOP	equ	3
RECT_BOTTOM	equ	4

	.errnz	RECT_INSIDE
	.errnz	(RECT_LEFT - 1)
	.errnz	(RECT_RIGHT - 2)
	.errnz	(RECT_TOP - 3)
	.errnz	(RECT_BOTTOM - 4)

;-----------------------------Private-Routine---------------------------------;
;
;   !!! The DDA in the driver for line drawing has been changed to adopt
;        what is done in PM. The calculations for the initial error and the
;	 error increment are different, but I think the net result is still
;	 the same (ie, the two DDA would elect the same set of points given
;	 identical start and end points). However if this is not so, then
;	 the DDA in GDI must be changed to match the driver's DDA
;
;    	 Amit Chatterjee [amitc] Tue Apr-25-1989.
;
;
; clip_line_to_rect
;
; This routine determines whether a given line intersects a given 
; rectangle.  if the line does intersect the rectangle, then the 
; routine will proceed to calculate the last point of the line that
; is IN the rectangle (mathematically), and if requested, the first
; point that is in the rectangle, as well.  the points calculated are
; all DDA-accurate.  if entry information is requested, then the DDA
; error term that applies to the first point is calculated as well.
; this calculation is, of course,  dependent on the precise DDA used,
; but modification is easy.
;
; at the present time, the pixel coordinate scheme matches the one used
; in version 1.03, and adjustments are made in order to find points that
; are INSIDE the rectangle, as opposed to one beyond the "real" edge.
;
; Entry:
;	parmw	<x0,y0>			//start point of line
;	parmw	<x1,y1>			//end point of line
;       parmw   <left,_right,_bottom,_top> //edges of rectangle clipped against
;	parmw	<EnterFlag>		//low byte 0 .. no need for entry info
;					//         1 .. calculate entry info
;					//high byte 0 .. Y-major line
;					//          1 .. X-major line
; Returns:
;	AX = -1 no intersection  (all other returns are garbage)
;	   else
;	   AL = RECT_INSIDE ... line ends inside
;	      = RECT_LEFT,RECT_RIGHT,RECT_TOP,RECT_BOTTOM ... edge line exits on
;	   AH = RECT_INSIDE ... line starts inside
;	      = RECT_LEFT,RECT_RIGHT,RECT_TOP,RECT_BOTTOM ... entry edge
;	CX = X coord of last point of clipped line
;	DX = Y coord of last point of clipped line
;
;	SI = xcoord of first point of clipped line (if returning enter info)
;	DI = ycoord of first point of clipped line (if returning enter info)
;	BX = error term for DDA	(if returning enter info)
;			(not calculated for horizontal and vertical lines)
;
; Error Returns:
;	none
;
; Registers Preserved:
;
; Registers Destroyed:
;
; Calls:
;	intersect_vert_line
;	calc_exit_point	
;	calc_enter_point_and_dda_error
;
; History:
;	dec-86	[rong] ...	wrote it
;	25-feb-87 [rong] ...	introduced pel-correct-clipping (see below)
;
;
;	The basic procedure for the intersection determination involves using
;	the parameterization of the line to "walk up the line" to where it
;	might hit an edge of the rectangle.  the direction of the line
;	determines if it is "entering" or "exiting" the line.
;	
;	let us consider the paramterization of the line:
;		x = x0 + deltaX*t        where 0 <= t <= 1
;		y = y0 + deltaY*t        for same t
;	the first normalization we carry out, is as follows:
;		x = x0 + t'		where 0 <= t <= ABS(deltaX)
;		y = y0 + (deltaY * t'/ABS(deltaX))   for same t
;	with the math set up, we can start some computing.  note that this
;	first normalization is never "carried out", it is the start-off.
;	the initial endpoints of the line are parametrically defined
;	by t0 = 0 and t1 = ABS(deltaX).  (note: negative deltaX and 
;	deltaY are handled with the same values, but compensations are 
;	made to insure consistency).
;
;	if deltaX = 0, the line is vertical and is handled as a special
;	(and obvious) case.
;
;	we test the line against the X part of the rectangle first.
;	testing against any boundary is done in much the same way, so we
;	will only consider the left boundary in detail; we will also assume
;	for this discussion that deltaX is positive-- handling negative
;	delta's just involves reversing some conditions.  
;	x0 is compared to the X value of the boundary.  if it falls to 
;	the right, then the line does not hit the left boundary.  otherwise,
;	the line will hit the boundary (boundary == infinite line along rect's
;	edge).  where does it hit?  since the line is ENTERING the rect,
;	we need to compute t0 at the intersection point.  with the below
;	stated definition, this is easy:  t0 = left - x0.  now our line
;	segment has a new endpoint defined by this t0.  next, we compare
;	the line against the right boundary in much the same way, except
;	that if there is an intersection we set t1 instead.  the same
;	idea applies when deltaX is negative, only the conditions are a
;	somewhat reversed.
;
;	now we are ready to look at the Y values.  since we don't want to
;	do any division, we must normalize the parameterization once more
;	as follows:
;		x = x0 + t"/ABS(deltaY)   where 0 <= t" <= ABS(DeltaX*deltaY)
;		y = y0 + t"/ABS(deltaX)   for same t"
;	t0 and t1 must also be multiplied by ABS(deltaY) to make t0' and t1'.
;
;	the same intersection-finding process as described below is now used
;	to check the line against the Y boundaries.  there is one important
;	variation, though.  if an intersect has been found, it does not mean
;	that we found an exit or entry point as far as the rectangle is 
;	concerned.  things have to be looked at with respect to the X-clipped
;	line generated below, defined by t0' and t1'.  for example, if a
;	new t0' is proposed, it must be compared with what we have-- if
;	it is bigger than t1', the line does not intersect the rectangle
;	(it would hit a corner when translated in y:
;	       	      old t0' ---------  |/
;					 /
;	             new t0'_____	/ _____		line direction = up
;				       / |
;				      /  |				),
;	if it is less than t0', then the line hits the boundary before it
;	hits an X boundary already discovered, and if it is between t0' and
;	t1', then it is a new and viable t0', clipping the line more than
;	it was clipped before.  similar comparisons are needed for a new t1'.
;
;	once this is all over, if we have not yet failed the intersection
;	attempt, the line does indeed intersect the rectangle.  the clipped
;	segment is marked by t0' and t1', and along the way, we can easily
;	remember which rectangle gets hit upon entry and which upon exit.
;	if either t0' or t1' have not been changed (still mark original
;	endpoints), then that end of the line is completely inside the 
;	rectangle.
;
;-----------------------------------------------------------------------------;

;-----------------------------------------------------------------------------;
;	pel-correct-clipping	(PCC)		added 25-feb-87
;
;	Well, it looks like there were some problems with the original code.
;	What happened was that we were doing mathematically correct clipping,
;	that simply rounded off rational numbers to the nearest integer.
;	But this method is simply not correct for dealing with DDAs, where
;	clipping should be based on how the lines are actually digitized.
;	For example, let's look at a line fragment:
;							
;	|                                           IN                 |
;	|             >>********                                       |
;	---clipping boundary--	********  ----------clipping boundary---	
;				   |   |********>>
;				   1   2	    OUT
;
;	line is moving down and to the right.  point 1 marks the X location
;	of the MATHEMATICAL intersection point, while point 2 marks the
;	PCC-intersection point, the one that really applies with DDAed lines.
;	Note that this "error" only occurs when an A-major line gets clipped
;	by a B-boundary (it becomes very apparent with shallow A-major lines).
;	When an A-major line gets clipped by an A-boundary, the mathematical
;	intersection is the PCC-intersection.
;
;	Solution: we have to do a more intelligent roundoff, one that
;	can "find" the point at which the DDA moves in the minor direction.
;	In effect, what we need to do is look at the mathematical intersection
;	with (clipping_edge + 1/2).  Remember that this roundoff only applies
;	to A-major being clipped by B-boundary!  
;
;	To simulate the 1/2 effect, we "double" the B coordinate system:
;	|                                           IN                 |
;       |                                                              |
;	|             >>********                                       |
;       |                                                              |
;	---clipping boundary--	********  ----------clipping boundary---	
;
;				   |   |********>>
;				   1   2	    OUT
;
;	The clipping boundary can then be offset by 1 in either direction,
;	to line it up with where the DDA moves in the minor direction.  For
;	example, to get the exit point, we simply advance the clipping 
;	boundary by one, as follows:
;	|                                           IN                 |
;       |                                                              |
;	|             >>********                                       |
;       |                                                              |
;	|                       ********                               |
;	---clipping boundary-----------------------clipping boundary---	
;				   |   |********>>
;				   1   2	    OUT
;	Suddenly the clipping boundary is mathematically intersecting at
;	point 2!  (of course, in our calculations we must divide by 2 to 
;	offset the doubling of the B coordinates).
;	Now we have to be careful.  We must look for different things 
;	depending on whether we are entering or exiting:
;		on exit, we must INCREMENT the clipping boundary and then
;			round DOWN the calculated A value.
;		on entry, we must DECREMENT the clipping boundary and then
;			round UP the calculated A value.
;	Remember, too, that all of this only applies when an A-major line
;	is clipped by a B boundary.  In the case that an A-major line is 
;	clipped by an A-boundary, the "usual" mathematical rounding off
;	is the correct procedure, regardless of line direction.  In order
;	to let this work with all of the above confusion, we still double
;	the clipping coordinate, by the clipping boundary is not offset
;	in any direction (the eventual division by 2 cancels this out and
;	the old solution is back).
;
;	In math (assume A-major line):
;	    if clipping on B
;		t0' = (2*(benter - b0) -1) * deltaA
;		t1' = (2*(bexit - b0) +1) * deltaA
;		
;		A-intersection calculated like:
;		    entry:
;	    		aenter = a0 + (t0' / (2 * deltaB)) + 1;
;		    exit:
;	    		aexit = a0 + (t1' / (2 * deltaB));
;	    else 
;		t0' = (2*(aenter - a0)) * deltaB
;		t1' = (2*(aexit - a0)) * deltaB
;
;		B-intersection calculated like:
;		    entry:
;	    		benter = b0 + ROUND(t0' / (2 * deltaA));
;		    exit:
;	    		bexit = b0 + ROUND(t1' / (2 * deltaA));
;
;	Throughout this file, code added for PCC is marked as such.
;-----------------------------------------------------------------------------;

cProc	clip_line_to_rect,<NEAR,PUBLIC>
	parmw	<x0,y0,x1,y1>
        parmw   <_left,_right,_bottom,_top>
	parmw	<EnterFlag>

	localb	<exit,entr>		;edge through which line exits/enters
					;  one of RECT_LEFT, RECT_RIGHT, etc.
	localw  <exitX,exitY>		;endpoint of the clipped line
	localw	deltaX			;absolute value of (x1-x0)
	localw	deltaY			;absolute value of (y1-y0)
	localb	<xsign, ysign>		;the sign of the above delta's
;	~~~start PCC-added code~~~
	localb	pcc_rounding		;what type of rounding we are doing
					;used by get_parameter_point
;	~~~end PCC-added code~~~

;	si = t0			cx = upper 16 bits after multiply
;	di = t1			bx = upper 16 bits after multiply

cBegin
			;the extremes of the rectangle are decremented here.
			;this is done so that the clipping will be correct, 
			;getting points actually IN the rectangle and not in
			;the mathematical concept of the rectangle.
			;	note: some of this GDI stuff is hoaky.
        dec     _bottom
        dec     _right

	xor	si,si				;init t0 = 0
	mov	entr,RECT_INSIDE		;not entering
	mov	exit,RECT_INSIDE		;not exiting

;-----------------------------------------------------------------------
;	throughout the DX part of the routine, 
;		dx = deltaX
;		cx = x0		(except end of DXNeg)
;-----------------------------------------------------------------------
	mov	cx,x0
	mov	dx,x1
	sub	dx,cx				;deltaX = x1 - x0
	jg	dx_positive
	js	dx_negative

;----------------------------------------------------------------------
;	deltaX = 0...  this is a vertical line special case
;----------------------------------------------------------------------
        cmp     cx,_left
	jge	dxzero_not_left
	jmp	no_intersection		;line to left of rect

dxzero_not_left:
        cmp     cx,_right
	jle	dxzero_not_right
	jmp	no_intersection		;line to right of rect

dxzero_not_right:			;line is in X range.  
	call	intersect_vert_line	;do a special case Y-intersection check
	jmp	done_with_intersection

;----------------------------------------------------------------------
;	deltaX is positive...  line direction is to the right 
;----------------------------------------------------------------------
dx_positive:
	mov	xsign,SIGN_POS
	mov	di,dx			;t1 = deltaX
        mov     ax,_left
	sub	ax,cx			;cx = x0, now ax = left - x0
	jle	dxpos_right_side	;line to right of left side
	cmp	ax,di
	jle	dxpos_left_hit
	jmp	no_intersection		;line completely to left

dxpos_left_hit:
	mov	si,ax			;left boundary intersect!
	mov	entr,RECT_LEFT		;line coming in through left

dxpos_right_side:
        mov     ax,_right
	sub	ax,cx			;cx = x0, now ax = right - x0
	jns	dxpos_not_to_right
	jmp	no_intersection		;line to right of right side

dxpos_not_to_right:
	cmp	ax,di
	jle	dxpos_right_hit
	jmp	dx_done			;line to left of right

dxpos_right_hit:
	mov	di,ax			;right boundary intersect
	mov	exit,RECT_RIGHT		;line leaving through right
	jmp	dx_done

;----------------------------------------------------------------------
;	deltaX is negative...  line direction is to the left
;----------------------------------------------------------------------
dx_negative:
	mov	xsign,SIGN_NEG
	neg	dx			;we know it's negative, so make pos
	mov	di,dx

	mov	ax,cx
        sub     ax,_left                 ;ax = x0 - left
	jns	dxneg_not_to_left
	jmp	no_intersection		;line to left of left

dxneg_not_to_left:
	cmp	ax,di
	jg	dxneg_right_side
	mov	di,ax			;intersect with left boundary!
	mov	exit,RECT_LEFT		;line exits through left

dxneg_right_side:
        sub     cx,_right                ;cx = x0 - right
	jle	dx_done			;line to left of right side, so ignore
	cmp	cx,di
	jle	dxneg_not_to_right
	jmp	no_intersection		;line completely to right

dxneg_not_to_right:
	mov	si,cx			;line intersect right boundary!
	mov	entr,RECT_RIGHT 	;line enters through right
	
dx_done:
	mov	deltaX,dx		;save value

;	~~~start PCC-added code~~~
;	so far, t0 and t1 are normal.  now we doubel them to prepare for
;	PCC.  and then adjust them if the line is Ymajor

	shl	si,1
	shl	di,1

;	if line is Ymajor, fixes of X calculations apply

	cmp	byte ptr [EnterFlag+1],1	;make sure it's Ymajor
	je	dx_no_pcc_adjustment	

	shl	dx,1			;dx is still deltaX

	cmp	di,dx
	je	leave_exit_value	;do not increment beyond endpoint
	inc	di

leave_exit_value:
	or	si,si
	jz	dx_no_pcc_adjustment	;do not decrement below endpoint
	dec	si

dx_no_pcc_adjustment:
;	~~~end PCC-added code~~~

;-------------------------------------------------------------------------
;	now handle the Ys...
;-------------------------------------------------------------------------
	mov	cx,y0
	mov	bx,y1
	sub	bx,cx			;bx = deltaY = y1 - y0
	jz	dy_zero
	jg	dy_positive
	jmp	dy_negative

;-------------------------------------------------------------------------
;	deltaY is zero...  this is the horizontal line special case
;
;	if the line is in, all of the exiting stuff (startX, startY, error)
;	is set up.  error is meaningless since easy line.
;-------------------------------------------------------------------------
dy_zero:
        cmp     cx,_top
	jge	dyzero_not_above
	jmp	no_intersection		;line is above rect

dyzero_not_above:
        cmp     cx,_bottom
	jle	dyzero_not_below
	jmp	no_intersection		;line below rect

;	line horizontal through rectangle.  figure out (startX,startY)

dyzero_not_below:
	mov	dx,y0			;startY = y0
	mov	di,dx			;exitY = y0

	xor	ax,ax
	mov	al,exit	
	mov	ah,entr

	cmp	ah,RECT_LEFT
	je	dyzero_enter_left
	jg	dyzero_enter_right
	mov	si,x0			;start inside...
	jmp	short dyzero_get_exit

dyzero_enter_left:
        mov     si,_left                 ;enter from left ... startX = left
	jmp	short dyzero_get_exit

dyzero_enter_right:
        mov     si,_right                ;enter from right ... startX = right

;	since this case is special, no further calculations are needed
;	and we can just proceed to exit the routine after setting up all
;	of the return information here.

dyzero_get_exit:
	cmp	al,RECT_LEFT
	jl	dyzero_no_exit
	je	dyzero_exit_left

        mov     cx,_right
	jmp	done_with_intersection
dyzero_exit_left:
        mov     cx,_left
	jmp	done_with_intersection
dyzero_no_exit:
	mov	cx,x1
	jmp	done_with_intersection

;---------------------------------------------------------------------
;	deltaY is positive...  line is moving down
;---------------------------------------------------------------------
dy_positive:
public dy_positive

	mov	deltaY,bx


	mov	ysign,SIGN_POS

	mov	ax,si
	mul	bx
	mov	si,ax			;t0 = t0 * deltaY
	mov	cx,dx			;new t0...  si = low part, cx = hi part

	mov	ax,di
	mul	bx
	mov	di,ax			;t1 = t1 * deltaY
	mov	bx,dx			;new t1...  di = low part, bx = hi part

        mov     ax,_top
	sub	ax,y0

	jle	dypos_bottom_side	;line below or at top

;	~~~start PCC-added code~~~
	shl	ax,1
	cmp	byte ptr [EnterFlag+1],1
	jne	dypos_top_ymajor

	dec	ax			;if line is Xmajor, adjust to get 1/2
dypos_top_ymajor:
;	~~~end PCC-added code~~~
	mul	deltaX

	cmp32j	ax,dx,di,bx,dypos_not_above_top,jbe ;(top - y0) <= t1'?
	jmp	no_intersection		;line completely above top
	
dypos_not_above_top:
	cmp32j	ax,dx,si,cx,dypos_bottom_side,jb ;(bot - y0) > t0'?
					;x-clipped line below top

	mov	si,ax			;line hits top boundary!!
	mov	cx,dx
	mov	entr,RECT_TOP		;line entering from top

dypos_bottom_side:
        mov     ax,_bottom
	sub	ax,y0
	jge	dypos_not_below_bottom
	jmp	no_intersection		;line completely below bottom 

dypos_not_below_bottom:
;	~~~start PCC-added code~~~
	shl	ax,1
	cmp	byte ptr [EnterFlag+1],1
	jne	dypos_bottom_ymajor

	inc	ax 			;if this is an Xmajor line, adjust
dypos_bottom_ymajor:
;	~~~end PCC-added code~~~
	mul	deltaX

	cmp32j	ax,dx,si,cx,dypos_clip_not_below_bottom,jae
	jmp	no_intersection		;x-clipped line below bottom

dypos_clip_not_below_bottom:
	cmp32j	ax,dx,di,bx,dypos_done,ja ;line above bottom

	mov	di,ax			;line hits bottom boundary!
	mov	bx,dx
	mov	exit,RECT_BOTTOM	;line exiting at bottom

dypos_done:
	jmp	yes_intersect		;we've got an intersection


;-------------------------------------------------------------------------
;	deltaY is negative... line direction is to top
;-------------------------------------------------------------------------
dy_negative:
	neg	bx			;make deltaY positive
	mov	ysign,SIGN_NEG
	mov	deltaY,bx

	mov	ax,si
	mul	bx
	mov	si,ax			;t0 = t0 * deltaY
	mov	cx,dx			;new t0...  si = low part, cx = hi part

	mov	ax,di
	mul	bx
	mov	di,ax			;t1 = t1 * deltaY
	mov	bx,dx			;new t1...  di = low part, bx = hi part

	mov	ax,y0
        sub     ax,_top
	jge	dyneg_not_above_top
	jmp	no_intersection		;line completely above top

dyneg_not_above_top:
;	~~~start PCC-added code~~~
	shl	ax,1

	cmp	byte ptr [EnterFlag+1],1
	jne	dyneg_top_ymajor

	inc	ax 			;if this is Xmajor line
dyneg_top_ymajor:
;	~~~end PCC-added code~~~
	mul	deltaX

	cmp32j	ax,dx,si,cx,no_intersection,jb ;x-clipped line above top

	cmp32j	ax,dx,di,bx,dyneg_bottom_side,ja ;line below top

	mov	di,ax			;line hits top boundary!
	mov	bx,dx
	mov	exit,RECT_TOP	;line exiting at top

dyneg_bottom_side:
	mov	ax,y0
        sub     ax,_bottom
	jle	yes_intersect		;line above or at bottom

;	~~~start PCC-added code~~~
	shl	ax,1

	cmp	byte ptr [EnterFlag+1],1
	jne	dyneg_bottom_ymajor

	dec	ax 			;if this is Xmajor line

dyneg_bottom_ymajor:
;	~~~end PCC-added code~~~
	mul	deltaX

	cmp32j	ax,dx,di,bx,no_intersection,ja ;line completely below bottom
	
	cmp32j	ax,dx,si,cx,yes_intersect,jb ;x-clipped line above bottom

	mov	si,ax			;line hits bottom boundary!!
	mov	cx,dx
	mov	entr,RECT_BOTTOM	;line entering from bottom
	jmp	short yes_intersect

;--------------------------------------------------------------------
;	line does not intersect rectangle.  leave after setting the 
;	flag.  this is located here because short jumps are a pain.
;--------------------------------------------------------------------
no_intersection:
	mov	ax,-1			;note the conclusion
	jmp	short done_with_intersection

;--------------------------------------------------------------------
;	line intersects the rectangle.  now we need to calculate some
;	more info on the line:
;		endpoints
;		DDA error
;--------------------------------------------------------------------
yes_intersect:

	call	calc_exit_point		;get exit point of line
	cmp	byte ptr [EnterFlag],0
	je	no_need_for_enter_point
	call	calc_enter_point_and_dda_error

no_need_for_enter_point:
	mov	cx,exitX
	mov	dx,exitY
	xor	ax,ax
	mov	al,exit
	mov	ah,entr

done_with_intersection:

cEnd

;-----------------------------Private-Routine---------------------------------;
; calc_enter_point_and_dda_error 
;
; this routine calculates two things:
;	(startX, startY) ==> the point at which the line intersects the
;				rectangles in the DDA of the line
;	DDAerror	==> the DDA error that is present as when the
;				below point is about to be drawn
;				This, of course, is DEPENDENT on the 
;				specific DDA being used for drawing lines.
; The equations for calculating the values are dependent on a variety
; of factors and are given in the code, as soon as it is known which
; equations apply.
;
; One important thing we forgot about.  we need to adjust the DDA error
; to obtain full retraceability.  this means incrementing the error by 1
; for one of the directions that the line is moving.  the key thing is 
; that we have to be CONSISTENT with any other line drawing code in the
; system, and that we increment in the proper direction.
;	
; Entry:
;	CX:SI		= t0' as 32 bit number
;	various local variable from clip_line_to_rect
;
; Returns:
;	BX = DDA error term
;	SI = starting x
;	DI = starting y
;
; Error Returns:
;	none
;
; Registers Preserved:
;
; Registers Destroyed:
;	AX,CX,DX
;
; Calls:
;	get_parameter_point
;
; History:
;	dec-86	[rong] ...	wrote it
;	25-feb-87 [rong] ...	introduced PCC for getting proper entry
;	26-feb-87 [rong] ...	adjust DDA error for "negative" lines to
;				get retraceability
;	22-sep-87 [rong] ...	increment DDA for POSITIVE lines to match
;				newer driver.  also, adjust for non-clipped-
;				entry lines.  
;
;-----------------------------------------------------------------------------;

calc_enter_point_and_dda_error proc	near
public calc_enter_point_and_dda_error

	cmp	entr,RECT_INSIDE
	jne	enp_line_enters_rect

;	line starts inside the clip rectangle, so (x0,y0) is the 
;	"start" point, and the error term is as calculated at the
;	start of a line.

	mov	si,x0			;startX = x0
	mov	di,y0			;startY = y0

;	calculate start error for this line

	mov	ax,deltaX
	mov	bx,deltaY		;this is setup for XMAJOR
	cmp	bx,ax
	jle	enp_in_line_get_error

	xchg	bx,ax			;switch deltas for YMAJOR

;	error = (deltaMINOR * 2) - deltaMAJOR

enp_in_line_get_error:
	shl	bx,1
	sub	bx,ax

	jmp	make_line_retraceable

;-----------------------------------------------------------------------
;	line starts outside rect and then enters it.  we need to calculate
;	intersection point and a more complicated DDA error.
;-------------------------------------------------------------------------
enp_line_enters_rect:
;	~~~start PCC-added code~~~
	mov	pcc_rounding,ROUND_OFF	;assume we'll do normal round-off
;	~~~end PCC-added code~~~

	mov	ax,si			;setup t0' for point calculation call
	mov	dx,cx			;(it's the same for either X or Y)

	cmp	entr,RECT_RIGHT
	jg	enp_enter_y_edge

;	entering rectangle with a known X, so we need to calculate the Y
;	coordinate of the entry point.

	je	enp_enter_right_edge	;entering on right side?

        mov     si,_left
	jmp	short enp_get_y_coord

enp_enter_right_edge:
        mov     si,_right

enp_get_y_coord:
	mov	cx,y0
	mov	bx,deltaX
	cmp	ysign,SIGN_NEG
	jne	enp_xedge_ready_for_call

	neg	bx			;show direction of Y		

enp_xedge_ready_for_call:
;	~~~start PCC-added code~~~
	cmp	byte ptr [EnterFlag+1],1
	je	enp_xedge_xmajor

	mov	pcc_rounding,ROUND_UP
	cmp	ysign,SIGN_NEG
	je	enp_xedge_xmajor

	sub	ax,1			; if "reverse" line, decrement t"
	sbb	dx,0

enp_xedge_xmajor:
;	~~~end PCC-added code~~~
	call	get_parameter_point

	mov	di,ax			;we've got our startY
	jmp	short enp_calculate_dda_error

;	entering rectangle with a known Y, so we need to calculate the X
;	coordinate of the entry point.

enp_enter_y_edge:
	cmp	entr,RECT_TOP
	je	enp_entry_top_edge
        mov     di,_bottom                       ;entering rect at bottom
	jmp	short enp_get_xcoord

enp_entry_top_edge:
        mov     di,_top          ;entering rect at top

enp_get_xcoord:
	mov	cx,x0
	mov	bx,deltaY
	cmp	xsign,SIGN_NEG
	jne	enp_yedge_ready_for_call

	neg	bx			;show direction of X		

enp_yedge_ready_for_call:
;	~~~start PCC-added code~~~
	cmp	byte ptr [EnterFlag+1],1
	jne	enp_yedge_ymajor

	mov	pcc_rounding,ROUND_UP
	cmp	ysign,SIGN_NEG
	je	enp_yedge_ymajor

	sub	ax,1			; if "reverse" line, decrement t"
	sbb	dx,0

enp_yedge_ymajor:
;	~~~end PCC-added code~~~
	call	get_parameter_point

	mov	si,ax			;we've got out startX

;------------------------------------------------------------------------
;	at this point we have the entry point.  now we need to calculate
;	the DDA error associated with this point.
;		si = startX
;		di = startY
;------------------------------------------------------------------------
enp_calculate_dda_error:

;	first, offset clipped line to hit (0,0)

	mov	ax,si
	sub	ax,x0			;ax = xoffset
	jns	enp_get_y_offset
	neg	ax

enp_get_y_offset:
	mov	bx,di
	sub	bx,y0			;bx = yoffset
	jns	enp_do_error_calc
	neg	bx

enp_do_error_calc:
	shl	ax,1
	shl	bx,1		;ax = xoffset * 2,  bx = yoffset * 2
	mov	cx,deltaY
	cmp	cx,deltaX
	jg	enp_ymajor_error

;	X is main stepping variable in DDA

enp_xmajor_error:			
	add	ax,2
	mul	cx
	mov	cx,ax		;cx = ((xoff * 2) + 2) * deltaY

	mov	ax,bx
	inc	ax
	mul	deltaX		;ax = ((yoff * 2) + 1) * deltaX

	sub	cx,ax
	mov	bx,cx		;we've got our error!
	jmp	short make_line_retraceable

;	Y is main stepping variable in DDA

enp_ymajor_error:
	inc	ax
	mul	cx
	mov	cx,ax		;cx = ((xoff * 2) + 1) * deltaY

	mov	ax,bx
	add	ax,2
	mul	deltaX		;ax = ((yoff * 2) + 2) * deltaX

	sub	ax,cx		;we've got our error!
	mov	bx,ax
	 
; now we need to make the line retraceable.  and match with device driver
; to do this, we look at the Y direction of the line

make_line_retraceable:
	cmp	ysign,SIGN_NEG
	je	retrace_done

retrace_increment_error:
	inc	bx

retrace_done:
	ret

calc_enter_point_and_dda_error endp

;-----------------------------Private-Routine---------------------------------;
; calc_exit_point
;
; Calculate the endpoint of the clipped line.  The coordinates of this
; point are stored in exitX,exitY.
;
; Entry:
;	BX:DI		= t1 as 32 bit number
;	local variable from clip_line_to_rect
;
; Returns:
;	exitX,exitY are set with coordinate of clipped line's endpoint
;
; Error Returns:
;	none
;
; Registers Preserved:
;	SI,CX
;
; Registers Destroyed:
;	AX,BX,DX,DI
;
; Calls:
;	get_parameter_point
;
; History:
;	dec-86	[rong] ...	wrote it
;	25-feb-87 [rong] ...	introduced PCC for getting proper entry
;
;-----------------------------------------------------------------------------;

calc_exit_point	proc	near
public	calc_exit_point

;	~~~start PCC-added code~~~
	mov	pcc_rounding,ROUND_OFF	;assume we'll do normal round-off
;	~~~end PCC-added code~~~

	cmp	exit,RECT_INSIDE
	jne	exp_line_exits_rect

;	line ends inside the rectangle.  last point is original endpoint
;	of the line.

	mov	ax,x1
	mov	exitX,ax

	mov	ax,y1
	mov	exitY,ax
	ret			;we're all set

;	line leaves the rectangle, so we must compute the exit point.
;	one of the coordinates is given by the edge hit on exit.

exp_line_exits_rect:
	push	cx			;save from imminent destruction
	mov	ax,di			;setup t1' for point calculation call
	mov	dx,bx			;(it's the same for either X or Y)

	cmp	exit,RECT_RIGHT
	jg	exp_y_edge

;	exiting rectangle with a known X, so we need to calculate the Y
;	coordinate of the exit point.

	je	exp_right_edge		;exiting on right side?

        mov     di,_left
	jmp	short exp_get_y_coord

exp_right_edge:
        mov     di,_right

exp_get_y_coord:
	mov	cx,y0
	mov	bx,deltaX
	cmp	ysign,SIGN_NEG
	jne	exp_xedge_ready_for_call

	neg	bx			;show direction of Y		

exp_xedge_ready_for_call:
;	~~~start PCC-added code~~~
	cmp	byte ptr [EnterFlag+1],1
	je	exp_xedge_xmajor

	mov	pcc_rounding,ROUND_DOWN	;round DOWN if Ymajor line
	cmp	ysign,SIGN_NEG
	je	exp_xedge_xmajor

	sub	ax,1			; if "reverse" line, decrement t"
	sbb	dx,0

exp_xedge_xmajor:
;	~~~end PCC-added code~~~
	call	get_parameter_point
	pop	cx			;restore saved value 

	mov	exitX,di
	mov	exitY,ax		;save returned value
	ret

;	exiting rectangle with a known Y, so we need to calculate the X
;	coordinate of the exit point.

exp_y_edge:
	cmp	exit,RECT_TOP
	je	exp_top_edge
        mov     di,_bottom                       ;exit rect at bottom
	jmp	short exp_get_x_coord

exp_top_edge:
        mov     di,_top          ;exit rect at top

exp_get_x_coord:
	mov	cx,x0
	mov	bx,deltaY
	cmp	xsign,SIGN_NEG
	jne	exp_yedge_ready_for_call

	neg	bx			;show direction of X		

exp_yedge_ready_for_call:
;	~~~start PCC-added code~~~
	cmp	byte ptr [EnterFlag+1],1
	jne	exp_yedge_ymajor

	mov	pcc_rounding,ROUND_DOWN	;round DOWN if Xmajor line
	cmp	ysign,SIGN_NEG
	je	exp_yedge_ymajor

	sub	ax,1			; if "reverse" line, decrement t"
	sbb	dx,0

exp_yedge_ymajor:
;	~~~end PCC-added code~~~
	call	get_parameter_point
	pop	cx			;restore saved value 

	mov	exitX,ax		;save returned values
	mov	exitY,di
	ret

calc_exit_point	endp

;-----------------------------Private-Routine---------------------------------;
; get_parameter_point
;
; Calculates the missing coordinate of the point defined by the given t".
; Since t" defines a point in real-space, we have to round this point into
; integer space, so that it matches the expectations the the line DDA being
; used.
;
; NOTE:  the way that the rounding off is done (to be precise, the way 0.5
;        is rounded off) DEPENDS on the DDA used for the line generation.
;
; This is not a coordinate-system-dependent routine: it doesn't matter
; if we are calculating an X value or a Y value.  the caller provides
; info to get the desired coordinate.
;
; mathematically:
;		calcA = A0 + ROUND((t" / (2 * deltaB)))
;
;	A = missing coordinate, B = known coordinate
;	calcA 	= the coordinate value we are looking for
;
; Entry:
;	DX:AX	= 32-bit value of t"
;	BX	= ABS(deltaB) * sign(deltaA)
;	CX	= A0
;	pcc_rounding = how to round the value
;
; Returns:
;	AX	= A coordinate sought after
;
; Registers Preserved:
;	CX, SI, DI 
;
; Registers Destroyed:
;	BX,DX
;
; Calls:
;	none
;
; History:
;	dec-86	[rong] ...	wrote it
;	25-feb-87 [rong] ...	Additions for PCC and general cleanup of code.
;
;-----------------------------------------------------------------------------;

get_parameter_point	proc	near
public get_parameter_point
;	~~~start PCC-added code~~~
	sal	bx,1		;multiply divisor by 2 for divide by 2 effect
;	~~~end PCC-added code~~~
	idiv	bx			; dx:ax  = t"/deltaB
					;dx (remainder) is going to be positive

	add	ax,cx			;calcA = t0 + A0

; 	now that we have the value in AX, we need to either leave it or
;	round it up

;	~~~start PCC-added code~~~
	.erre	(ROUND_DOWN lt ROUND_OFF)
	.erre	(ROUND_UP gt ROUND_OFF)	;insure legitimate if-else statement

	cmp	pcc_rounding,ROUND_OFF
	je	gp_round_off		;do real rounding off
	jl	gp_round_down

; round up
	or	bx,bx			;round up == advance to NEXT value
	js	gp_neg_round_up		;   when moving negatively
	jz	gp_round_down
	jmp	short gp_pos_round_up	;   or positively

gp_round_off:
;	~~~end PCC-added code~~~
	sar	bx,1			;bx = deltaB/2

	or	bx,bx
	jge 	gp_pos_direction
	neg	bx			;get deltaB/2 to be positive
	cmp	dx,bx			;remainder > deltaB/2?	(rounding off)
	jl	gp_round_down

gp_neg_round_up:
	dec	ax			;A moving -, so subtract 1
	ret

gp_round_down: 			;round the value "down".  ie, leave it be
	ret

gp_pos_direction:
	cmp	dx,bx			;remainder > deltaB/2?	(rounding off)
	jl	gp_round_down

gp_pos_round_up:
	inc	ax			;A moving +, so add 1
	ret
get_parameter_point	endp


;-----------------------------Private-Routine---------------------------------;
; intersect_vert_line
;
; This routine performs the special-case intersection of a vertical line.
; Since we already know that the line is within X range, we only need to look
; at overlapping in Y.
;
; Entry:
;	CX = x0
;	access to local variables of clip_line_to_rect
;
; Returns:
;			(identical to returns from clip_line_to_rect)
;	AX = -1 no intersection			
;	   else
;	   AL = RECT_INSIDE ... line ends inside
;	      = RECT_LEFT,RECT_RIGHT,RECT_TOP,RECT_BOTTOM ... edge line exits on
;	   AH = RECT_INSIDE ... line starts inside
;	      = RECT_LEFT,RECT_RIGHT,RECT_TOP,RECT_BOTTOM ... entry edge
;	CX = X coord of clipped line endpoint
;	DX = Y coord of clipped line endpoint
;	SI = starting X coord for clipped line	
;	DI = starting Y coord for clipped line
;	no DDA error term is returned, since line is trivial
;
; Error Returns:
;	none
;
; Registers Preserved:
;
; Registers Destroyed:
;
; Calls:
;	none
;
; History:
;	dec-86	[rong] ...	wrote it
;
;-----------------------------------------------------------------------------;

intersect_vert_line	proc	near
public intersect_vert_line
	mov	si,cx			;startX = x0
	mov	di,y0			;startY = y0  (for now)
	mov	dx,y1			;exitY = y1   (for now)

	mov	al,RECT_INSIDE		;initialize entry and exit flags
	mov	ah,RECT_INSIDE

	cmp	dx,di			;is deltaY negative?
	jl	vert_neg_dx
	jg	vert_pos_dy


;	deltaY = 0, so line is a point

        cmp     di,_bottom
	jg	vert_no_intersect	;point below bottom
        cmp     di,_top
	jl	vert_no_intersect	;point above top
	ret				;point is in rect

;	line moving down.

vert_pos_dy:
        cmp     di,_bottom
	jg	vert_no_intersect	;below bottom
        cmp     dx,_top
	jl	vert_no_intersect	;above top

        cmp     di,_top
	jge	vert_pos_exit_info
        mov     di,_top                  ;enter at top
	mov	ah,RECT_TOP

vert_pos_exit_info:
        cmp     dx,_bottom
	jle	vert_end_inside		;already set up for being inside

        mov     dx,_bottom               ;exit at bottom
	mov	al,RECT_BOTTOM
vert_end_inside:
	ret

;	DY is negative.  line is going up

vert_neg_dx:
        cmp     di,_top                  ;above top
	jl	vert_no_intersect
        cmp     dx,_bottom               ;below bottom
	jg	vert_no_intersect

        cmp     di,_bottom
	jle	vert_neg_exit_info
        mov     di,_bottom               ;enter at bottom
	mov	ah,RECT_BOTTOM

vert_neg_exit_info:
        cmp     dx,_top
	jge	vert_end_inside
        mov     dx,_top                  ;exit at top
	mov	al,RECT_TOP
	ret

vert_no_intersect:
	mov	ax,-1			;return failure
	ret
intersect_vert_line	endp
sEnd
end
