	title	ClipLine Routines
        %out    Clipline
        page    ,132
;-----------------------------Module-Header---------------------------------;
; Module Name: CLIPLINE.ASM
;
; Routines for the output of clipped polyline.
;
; Created: 20-October-1986
; Author: Ron Gery [rong]
;
; Copyright (c) 1986, 1987  Microsoft Corporation
;
; Routines for the output of clipped polyline.	Lines are clipped against
; either complex or simple regions.  Also used to do line simulations
; (without clipping) when the driver can't do lines (silly driver...)
;---------------------------------------------------------------------------;
        .xlist
	include cmacros.inc
	include gditype.inc
	include gdiinfo.inc
	include gdixform.inc
	include gdidc.inc
	include gdimacro.inc
        include gdirgn.inc
	include gdiout.inc
        .list

        ExternNP clip_line_to_rect

createSeg _OUTMAN,nres,byte,public,CODE
assumes cs,nres
assumes ds,data
sBegin      nres
page


;-----------------------------Private-Macro-----------------------------------;
; DrawToNow
;
; If there is a clipped segment ready for drawing, draw it.
; else, do nothing.  this basically "resets" the last clipping
; attempt and gets ready for a new clipped segment.
;
; the routine used to draw the clipped segment depends on the device type.
; A miniature call table is used to decide between raster and vector.
;
; Entry:
;	DH = current flag of the line
;
; Returns:
;	DH ... the DRAWABLE flag is unset if anything was drawn
;	Style reflects the above change
;
; Registers Destroyed:
;	BX
;
; Calls:
;	draw_clipped_segment_raster
;	draw_clipped_segment_vector
;
; History:
;
;-----------------------------------------------------------------------------;
DrawToNow macro
	local	nodraw
	test	dh,DRAWABLE		;do we have anything to draw yet?
	jz	nodraw

	and	dh,NOT DRAWABLE		;unset drawability of line
	mov	Style,dx

	mov	bx,DeviceType
	call	DrawClipped[bx]		;draw the line fragment that's ready
nodraw:
	endm

;-----------------------------Private-Macro-----------------------------------;
; TryRectClip
;
; call the rectangle clipping routine with the given flag.  if the
; line ends IN the rectangle, finish the line.
;
; Entry:
;	ENTER = 0 ... no line entry info is needed
;	      = 1 ... compute line exit info
;
; Calls:
;	attempt_rect_clip
;
; History:
;
;-----------------------------------------------------------------------------;
TryRectClip	macro	ENTER
	mov	byte ptr [EnterFlag],ENTER
	call	attempt_rect_clip
	jz	done_with_line		;line ends inside rect...  finish it.
	endm

;-----------------------------Private-Macro-----------------------------------;
; MoveRightAnInterval
;
; Move one interval to the right.  If there are no more intervals to the
; right, jump to the given label (this means that we are done with the scan).
;
; Entry:
;	SI--> current interval
;	ENDOFSCAN = label where control goes if no intervals to right
;
; Results:
;	if it possible to move to the right, 
;		SI-->interval to right of given one
;		pXPairs = SI
;	else
;		nothing changes, but flow of control goes to given label
;
;-----------------------------------------------------------------------------;
MoveRightAnInterval	macro	ENDOFSCAN
	dec	IntervalCount
	jz	ENDOFSCAN
	add	si,4			;move an interval to right
	mov	pXPairs,si		;save new interval
	endm

;-----------------------------Private-Macro-----------------------------------;
; MoveLeftAnInterval
;
; Move one interval to the left.  If there are no more intervals to the
; left, jump to the given label (this means that we are done with the scan).
;
; Entry:
;	SI--> current interval
;	ENDOFSCAN = label where control goes if no intervals to left
;
; Results:
;	if it possible to move to the left, 
;		SI-->interval to left of given one
;		pXPairs = SI
;	else
;		nothing changes, but flow of control goes to given label
;
;-----------------------------------------------------------------------------;
MoveLeftAnInterval	macro	ENDOFSCAN
	dec	IntervalCount
	jz	ENDOFSCAN
	sub	si,4			;move an interval to left
	mov	pXPairs,si		;save new interval
	endm


;--------------------------Public-Routine-------------------------------;
; short NEAR PASCAL ClipLine(PDC,LPSTR,short,DWORD,short,LPSTR,LPSTR)
; PDC	pDC;
; LPSTR lpPolyline;
; short polyCount;
; DWORD LineColor;
; short PenStyle;
; LPSTR lpOEMPixel,lpData;
;
; Top level manager for this clipping thing.  Contains code for extracting the
; important info about the device driver and the main flow of control for
; walking the region while clipping the line.
;
; Entry: per parameters.
;
; Returns: AX = 1;
;
; Warnings:
;
; Effects:
;
; History:
;	2/26 rong.  put in fixes for possible empty scan
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; short NEAR PASCAL ClipLine(PDC,LPSTR,short,DWORD,short,LPSTR,LPSTR)
; PDC	pDC;
; LPSTR lpPolyline;
; short polyCount;
; DWORD LineColor;
; short PenStyle;
; LPSTR lpOEMPixel,lpData;
; {
;   unset all the flags;
;
;   if (bkmode is OPAQUE)
;   {
;	set the opaque bit in the flags;
;   }
;
;   if (segment of the lpData is non-zero)
;   {
;	// then it is a vector device
;
;	jump to device_is_vector;
;   }
;
;   DeviceType = DEVICE_RASTER; // remember we have a raster device
;   set gap color to background color in the drawmode;
;   jump to initial_line_setup;
;
;device_is_vector:
;   DeviceType = DEVICE_VECTOR; // remember we have a vector device
;   set gap color to lpData;
;   zero out the line color;
;   turn off the opaque bit;	// we don't want to draw in the gaps
;
;initial_line_setup:
;   // put the first points into X2,Y2.  they will be fixed up later.
;   // first point has proper style info.
;
;   X2 = Polyline.xcoord;
;   LastX = Polyline.xcoord;
;
;   Y2 = Polyline.ycoord;
;   LastY = Polyline.coord;
;
;   move lpPolyline to the next point;
;
;   get and save the pen style;
;
;   // get some magic numbers from GDIInfo
;
;   Xlength = dpAspectX;
;   YLength = dpAspectY;
;   Hypot = dpAspectXY;
;   XMajorHypot = Hypot - XLength;
;   YMajorHypot = Hypot - YLength;
;
;   LengthReset = dpStyleLen;
;   Length = dpStyleLen - 1;
;
;   decrement polycount to number of segments;
;
;next_pair:
;   polyCount--;    // decrement the segment count;
;
;   if (polyCount < 0)
;   {
;	return(1);  // return success
;   }
;
;   // last point of previous line segment becomes first of the next
;   // (this is why we loaded first point into X2,Y2).
;
;   X1 = X2;
;   Y1 = Y2;
;
;   ClipEnxX = X1;  // first "endpoint" of line is start point
;   ClipEndY = Y1;
;
;   if (penstyle is not solid line)
;   {
;	// if we have a styled line, we need to make sure it is
;	// advanced to the start of this part of the polyline.
;
;	StartX = X1;
;	StartY = Y1;
;	advance_line_style;
;
;	LastX = X1;
;	LastY = Y1;
;   }
;
;   zero out flags for a new line segment;
;
;   X2 = Polyline.xcoord;
;   Y2 = Polyline.ycoord;
;
;   move lpPolyline to next point;
;
;// compute needed values for the DDA stepping
;
;   deltaX = X2 - X1;
;   if (deltaX == 0)
;   {
;	jump to err_dx_is_zero; // vertical line
;   }
;
;   if (deltaX < 0)
;   {
;	jump to err_dx_is_neg;	// line is moving left
;   }
;
;   xinc = 1;	// line is moving right
;   jump to err_setup_y;
;
;err_dx_is_zero:
;   set vertical flag;	// vertical line
;   jump to err_setup_y;
;
;err_dx_is_neg:
;   xinc = -1;	// line is moving left
;   set moving left flag;
;   make deltaX positive;
;
;err_setup_y:
;   deltaY = Y2 - Y1;
;   if (deltaY == 0)
;   {
;	jump to err_dy_is_zero; // horizontal line
;   }
;
;   if (deltaY < 0)
;   {
;	jump to err_dy_is_neg;	// line is moving down
;   }
;
;   yinc = 1;	// line is moving down
;   jump to err_setup_error;
;
;err_dy_is_zero:
;   set horizontal and x major flags;
;   jump to done_dda_setup; // no need for real error, simple line
;
;err_dy_is_neg:
;   set moving up flag;
;   yinc = -1;	    // line moving up
;   make deltaY positive;
;
;   // calculate values for ErrInc and ErrReset
;   // if the line is horizontal or vertical, these values are not set
;
;err_setup_error:
;   ErrInc = 2*deltaMINOR;
;   ErrReset = 2*deltaMINOR - 2*deltaMAJOR;
;
;   // after all of our DDA setup stuff is complete, we are ready to begin
;   // our walk through the clipping region.  the basic idea is to walk
;   // through the region in an intelligent fashion, and clipping the
;   // line against any rectangle in the region that could potentially
;   // intersect the line.  once an intersection is found, we can draw that
;   // clipped segment of the line.
;   //
;   // The region is traversed based on the Y-direction of the line.
;   // every scan is checked for possible Y-overlap with the line before
;   // any of the rectangles in the scan are looked at.
;   //
;   // If the scan overlaps the line, then we proceed to find an interval
;   // that also might hit the line.  When an interval with a legitimate
;   // range is found, the intersection between the rectangle and the
;   // line is attempted.  If there is no intersection, we continue looking
;   // elsewhere.  If there IS an intersection, then we move in the
;   // region depending on where the line exits: exit on X means move to
;   // next interval, exit on Y means move to next scan.  Since we are
;   // walking the region in the direction of the line ((UP or DOWN) and
;   // (LEFT or RIGHT)), we are guaranteed not to skip any needed intervals.
;   //
;   // Once the entire line is drawn (ie NO more Y-overlaps are possible),
;   // we are done with the region.  Otherwise, we are done with the
;   // region only when we have looked at ALL the scans.
;
;   if (line is moving up)
;   {
;	jump to start_at_bottom_of_region;
;   }
;
;   point to first scan in region;
;   save scan pointer;
;
;ydown_get_first_real_scan:
;   // look for first scan with possible hit
;
;   if (Y1 > scnPntBottom)
;   {
;	move_down_a_scan;
;	if (no more scans)
;	{
;	    jump to done_with_line;
;	}
;
;	jump to Ydown_get_first_real_scan;  // check for next scan
;   }
;
;Ydown_find_overlap_scan:
;   if (Y2 >= scnPntTop)
;   {
;	jump to restart_line_at_new_scan;
;   }
;
;   move_down_a_scan;
;   if (no more scans)
;   {
;	jump to done_with_line;
;   }
;
;   jump to Ydown_find_overlap_scan;	// check for next scan
;
;start_at_bottom_of_region:
;   // adjust count for loop since we really start with a scan one
;   // beyond first.
;
;   ScanCount++;
;
;   get to byte beyond last scan;
;
;yup_get_first_real_scan:
;   move_up_a_scan;
;   if (no more scans)
;   {
;	jump to done_with_line;
;   }
;
;   if (Y1 < scnPntTop)
;   {
;	jump to yup_get_first_real_scan;    // check next scan
;   }
;
;yup_find_overlap_scan:
;   if (Y2 <= scnPntBottom)
;   {
;	jump to restart_line_at_new_scan;
;   }
;
;   move_up_a_scan;
;   if (no more scans)
;   {
;	jump to done_with_line;
;   }
;
;   jump to yup_find_overlap_scan;
;
;   // line has missed the connection on the current scan.  so we need
;   // to advance to the next scan and attempt to restart the line there.
;   // Since by this point we have a "dangling" clipped line, we have
;   // no calculated point at which the line enters the scan, so things
;   // can't be quite as intelligent here.
;
;advance_scan_and_restart_line:
;   if (line moving up)
;   {
;	jump to advance_scan_up;
;   }
;
;   move_down_a_scan;
;   if (no more scans)
;   {
;	jump to done_with_line;
;   }
;
;   if (scan still in Y range)
;   {
;	jump to restart_line_at_new_scan;
;   }
;
;   // else, out of range
;
;   jump to done_with_line;
;
;advance_scan_up:
;   move_up_a_scan;
;   if(no more scans)
;   {
;	jump to done_with_line;
;   }
;
;   if (scan out of Y range)
;   {
;	jump to done_with_line;
;   }
;
;restart_line_at_new_scan:
;   get first interval in the scan;
;   try clipping with entry info;
;   if (clipping successful)
;   {
;	jump to handle_clip_information;
;   }
;
;   if (line moving left)
;   {
;	jump to try_next_interval_left;
;   }
;
;try_next_interval_right:
;   MoveRightAnInterval advance_scan_and_restart_line;
;   try clipping with entry info;
;   if (clipping successful)
;   {
;	jump to handle_clip_information;
;   }
;
;   jump to try_next_interval_right;	// try the next interval
;
;try_next_interval_left:
;   MoveLeftAnInterval advance_scan_and_restart_line;
;   try clipping with entry info;
;   if (clipping successful)
;   {
;	jump to handle_clip_information;
;   }
;
;   jump to try_next_interval_left;
;
;done_with_line:
;   // draw whatever there is to draw and move on to the next line
;
;   DrawToNow;
;   jump to next_pair;
;
;new_scan_in_y_range:
;   // this is reached when we are starting to look at a new scan that has
;   // been found to be in the Y range of the line.  we need to "X-align"
;   // things at this point-- need to find the proper X-interval for things
;   // to possibly happen.
;
;   get_first_interval;
;   if (line moving left)
;   {
;	jump to xleft_check_for_overlap;
;   }
;
;   // if ClipEndX,ClipEncY is to LEFT of first interval, then the line
;   // does not continue in this interval.  but it might still intersect.
;
;   if (ClipEndX < left of interval)
;   {
;	jump to try_clipped_x_entry;
;   }
;
;   if (ClipEndX < right of interval)
;   {
;	jump to line_continues;
;   }
;
;   // ClipEndX,ClipEndY is to the RIGHT of interval.  so move on to the
;   // next one to look for the overlap.  this will only happen if we've
;   // just started a new scan and are still getting "X-aligned".
;
;   MoveRightAnInterval no_hit_this_scan;
;   jump to xright_check_for_overlap;
;
;xleft_check_for_interval:
;   // if ClipEndX,ClipEndY is to RIGHT of first interval, then the line
;   // does not continue in this interval, but it might intersect.
;
;   if (ClipEndX >= right of interval)
;   {
;	// we throw out the '=' case since right of interval is really
;	// one beyond the actual right of interval
;
;	jump to try_clipped_x_entry;
;   }
;
;   if (ClipEndX >= left of interval)
;   {
;	jump to line_continues;
;   }
;
;   // ClipEndX,ClipEndY is to LEFT of interval.  so move on to the next
;   // one to look for the overlap.  this will only happen if we've just
;   // started a new scan and are still getting "X-aligned".
;
;   MoveLeftAnInterval no_hit_in_this_scan;
;   jump to xleft_check_for_interval;
;
;line_continues:
;   // line continues in the current interval.	so we clip to it with
;   // no entry point and proceed to handle the clip infor to see if the
;   // line continues even farther.
;
;   try clipping with enter info;
;   jump to handle_clip_information;	// we know for sure we intersect
;
;try_clipped_x_entry:
;   // line has exited through the side of the last interval.  that means
;   // that it won't continue, since intervals do not abut each other
;   // by definition.  so we draw whatever clipped segment we have to now
;   // and try to see if the line hits the next interval in the scan.
;
;   DrawToNow;
;   try clipping with enter info;
;   if (clipping successful)
;   {
;	jump to handle_clipinformation;
;   }
;
;   // else, clipping failed
;
;   jump to advance_scan_and_restart_line;
;
;no_hit_in_this_scan:
;   // the line did not intersect any interval in this scan.  so we draw
;   // whatever we already have clipped, and then we move on to the next
;   // scan and try to find another clipped segment of the line.
;
;   DrawToNow;
;   restore pointer to current scan;
;   jump to advance_scan_and_restart_line;
;
;handle_clip_information:
;   // this is where the world comes after we have a successful clip,
;   // and we need to figure out what to do next.  based on the edge
;   // that was exited, either the interval or the scan is advanced and
;   // we proceed to look for a continuation of the line.
;
;   if (clipping edge of exit <= RECT_RIGHT)
;   {
;	jump to exit_on_x_side;
;   }
;
;   if (line is moving up)
;   {
;	jump to handle_clip_y_up;
;   }
;
;   move_down_a_scan;
;   if (no more scans)
;   {
;	jump to done_with_line;
;   }
;
;   // is the next scan abutting the old one in Y?  if it is, then the
;   // exit point should be one away from it.
;
;   if (ClipEndY == scnPntTop -1)
;   {
;	jump to new_scan_in_y_range;
;   }
;
;   jump to restart_line_at_new_scan;
;
;handle_clip_y_up:
;   move_up_a_scan;
;   if (no more scans)
;   {
;	jump to done_with_line;
;   }
;
;   // in the up direction, due to the stupid way things are done, the scans
;   // do apparently touch each other.	this is because the one that will later
;   // be 'off by one' is the one above.
;
;   if (ClipEndY == scnPntBottom)
;   {
;	jump to new_scan_in_y_range;
;   }
;
;   jump to restart_line_at_new_scan;
;
;exit_on_x_side:
;   if (moving left)
;   {
;	jump to handle_clip_x_left;
;   }
;
;   MoveRightAnInterval no_hit_in_this_scan;
;   jump to try_clipped_x_entry;
;
;handle_clip_x_left:
;   MoveLeftAnInterval no_hit_in_this_scan;
;   jump to try_clipped_x_entry;
;
; }
;-----------------------------------------------------------------------;

cProc	ClipLine,<NEAR,PUBLIC>,<si,ds>

        parmW   pDC
        parmD   lpPolyline
        parmW   polyCount
        parmD   LineColor
        parmW   PenStyle
        parmD   lpOEMPixel		;driver pixel drawing routine
        parmD   lpData

	localW	wLength 		;"error term" for the style rotation
        localW  Style			;storge for style mask and line flags

	localV	EndPoints,%(SIZE RECT)
X1		equ	EndPoints[0]	;start point of current clipped segment
Y1		equ	EndPoints[2]
X2		equ	EndPoints[4]	;latest end point of clipped segment
Y2		equ	EndPoints[6]


	; we want to keep the points marking the clipped line as a pair
	; of points for passing down to the driver and things like that
	localV	ClipPoints,%(SIZE RECT)
StartX		equ	ClipPoints[0]	;start point of current clipped segment
StartY		equ	ClipPoints[2]
ClipEndX	equ	ClipPoints[4]	;latest end point of clipped segment
ClipEndY	equ	ClipPoints[6]

	; clip rectangle for devices that can clip to one
	localV	ClipRect,%(SIZE RECT)
cx1		equ	ClipRect[0]	;start point of current clipped segment
cy1		equ	ClipRect[2]
cx2		equ	ClipRect[4]	;latest end point of clipped segment
cy2		equ	ClipRect[6]

	localV	ExcludeRect,%(SIZE RECT)	;this is the exclude rectangle
	;used by the driver.  it is set at the beginning and if the driver 
	;is called for output, the cursor will not be turned off unless 
	;it HAS to be

	localW	ClippingEdge		;edge of cur rect clipping that clips
					;the exit of the line
	localW	EnterFlag		;whether or not to clip with entry point

	localW	<LastX,LastY>		;last point with correct style rotation

        localW  Xlength			;information for proper style rotation
        localW  Ylength
        localW  Hypot
	localW	<XMajorHypot,YMajorHypot>
        localW  LengthReset

	localW	Error			;information for DDAing of line
        localW  ErrReset
        localW  ErrInc
	localW	<yinc,xinc>

        localW  pScan			;--> current scan
        localW  ScanCount		;number of scan left to do in region
        localW  pXPairs			;--> current interval
        localW  IntervalCount		;number of X intervals

        localD  GapColor		;color to fill in styled gaps with
	localW	DeviceType		;0 --> raster,  2-->vector

RECT_INSIDE	equ	0
RECT_LEFT	equ	1
RECT_RIGHT	equ	2
RECT_TOP	equ	3
RECT_BOTTOM	equ	4
	.errnz	RECT_INSIDE
	.errnz	(RECT_LEFT - 1)
	.errnz	(RECT_RIGHT - 2)
	.errnz	(RECT_TOP - 3)
	.errnz	(RECT_BOTTOM - 4)

CLIP_NO_ENTER	equ	0
CLIP_WITH_ENTER	equ	1

 ; flags
VERT	equ	01h	;set if the line is vertical (deltaX = 0)
HORIZ	equ	02h	;set if the line is horizontal (deltaY = 0)
XMAJOR	equ     04h     ;set if x is the major advance
YUP	equ     08h     ;set if line is going up
XLEFT	equ     10h     ;set if direction of x advance is left
BKOPAQU	equ     20h     ;set if background mode is opaque
DRAWABLE equ	40h	;set if we have a clipped segment to draw

;	make the appropriate call based on device technology

DEVICE_RASTER	equ	0
DEVICE_VECTOR	equ	2
	.errnz	DEVICE_RASTER
	.errnz	(DEVICE_VECTOR - 2)

DrawClipped	dw	draw_clipped_segment_raster
		dw	draw_clipped_segment_vector

cBegin  ClipLine
        mov     dx,PenStyle		;get and save the pen style (in DL)
	xor	dh,dh			;unset all the flags to begin

	mov	di,pDC
	lea	si,phDrwMode[di]	; SI --> draw mode
        cmp     bkmode[si],OPAQUE	; if bkmode is OPAQUE set the opaque
        jne     non_opaque_background	; bit in the flags
        or      dh,BKOPAQU

non_opaque_background:
	mov	bx,[di].pPDeviceBlock	; BX --> device info block

        mov     ax,SEG_lpData		;if the segment of the lpData is
        or      ax,ax			;nonzero then it is a vector device
        jnz     device_is_vector

        mov     ax,word ptr bkColor[si] ;it's not a vector device so set the gap
        mov     OFF_GapColor,ax         ;colour to the background colour in the
        mov     ax,word ptr bkColor+2[si]   ;drawmode
        mov     SEG_GapColor,ax
	mov	DeviceType,DEVICE_RASTER ; cannot do rectangular clipping

; if the device can do rectangle clipping, it's just like vector devices
; BUT only if we are NOT doing styled lines

	cmp	dl,0ffh
	jnz	initial_line_setup	; doing styled lines...

	test	[bx].PhysGDIInfo.dpClip,CP_RECTANGLE
	jnz	can_do_rect_clipping

	jmp	short initial_line_setup

device_is_vector:
        mov     SEG_GapColor,ax         ;if a vector device so we set the gap
        mov     ax,OFF_lpData           ;colour to the lpData
        mov     OFF_GapColor,ax
        xor     ax,ax
        mov     SEG_LineColor,ax        ;zero the line colour out ???
        mov     OFF_LineColor,ax
        and     dh,NOT BKOPAQU          ;turn off opaque bit since we don't
                                       	;want to draw in the gaps
can_do_rect_clipping:
	mov	DeviceType,DEVICE_VECTOR ; CAN do rect clipping

initial_line_setup:
        mov     Style,dx		; save style, opaque bit

        ;get some magic numbers from GDIINfo <-- BX
	.errnz	PhysGDIInfo
        mov     ax,dpAspectX[bx]
        mov     XLength,ax              ; XLength = dpAspectX
        mov     ax,dpAspectY[bx]
        mov     YLength,ax              ; YLength = dpAspectY
        mov     ax,dpAspectXY[bx]
        mov     Hypot,ax                ; Hypot = dpAspectXY
	sub	ax,XLength
	mov	XMajorHypot,ax
        mov     ax,Hypot
	sub	ax,YLength
	mov	YMajorHypot,ax

        mov     ax,dpStyleLen[bx]
        mov     LengthReset,ax          ; LengthReset = dpStyleLen
        dec     ax
	mov	wLength,ax		; wLength     = dpStyleLen

        les     di,lpPolyline
        mov     ax,es:xcoord[di]        ;put the first points into X2,Y2
        mov     X2,ax                   ;they will get fixed up later
	mov	LastX,ax		;first point has proper style info
        mov     ax,es:ycoord[di]
        mov     Y2,ax
	mov	LastY,ax
        add     di,4                    ;move lpPolyline to the next point
        mov     OFF_lpPolyline,di

        dec     polyCount               ;dec polyCount to number of segments

next_pair:
	mov	dx,Style
        dec     polyCount               ; dec the segment count
	jns	some_seg_left
        jmp     exit_clip_line            ; if polyCount < 0 we are done

some_seg_left:
        mov     si,X2                   ;X1 = X2 and Y1 = Y2
        mov     X1,si                   ;last point of previous line seg
        mov     di,Y2                   ;becomes first of the next (this is
        mov     Y1,di                   ;why we loaded 1st pt into (X2,Y2))

	mov	ClipEndX,si		;first "endpoint" of line is start point
	mov	ClipEndY,di

	cmp	dl,0ffh
	je	line_start_style_set

	mov	StartX,si		;if we have a styled line, we need to
	mov	StartY,di		;make sure it is advanced to the start
	call	advance_line_style	;of this part of the polyline.
				;note: flags of last line drawn are kept intact
				;	for this operation, since we are really
				;	advancing the style along the last line
	mov	LastX,si
	mov	LastY,di

line_start_style_set:

        and     dh,BKOPAQU          ; clear line information except for
                                    ; background info
        les     bx,lpPolyline
        mov     ax,es:xcoord[bx]
        mov     X2,ax          
        mov     cx,es:ycoord[bx]
        mov     Y2,cx

        add     bx,4
        mov     OFF_lpPolyline,bx

;	compute needed values for the DDA stepping

	sub	ax,si			;ax = deltaX
	jz	err_dx_is_zero		;vertical line:  easy case
	js	err_dx_is_neg

	mov	xinc,1			;line moving right
	mov	ExcludeRect.left,si
	mov	bx,X2
	mov	ExcludeRect.right,bx
	jmp	short err_setup_y

err_dx_is_zero:
	or	dh,VERT			;vertical line
	mov	ExcludeRect.left,si
	mov	ExcludeRect.right,si
	jmp	short err_setup_y

err_dx_is_neg:
	mov	xinc,-1			;line moving left
	or	dh,XLEFT
	mov	ExcludeRect.right,si
	mov	bx,X2
	mov	ExcludeRect.left,bx
	neg	ax

err_setup_y:
	sub	cx,di			;cx = deltaY 
	jz 	err_dy_is_zero
	js	err_dy_is_neg

	mov	yinc,1			;line moving down
	mov	ExcludeRect.top,di
	mov	bx,Y2
	mov	ExcludeRect.bottom,bx
	jmp	short err_setup_error

err_dy_is_zero:
	or	dh,HORIZ+XMAJOR		;it's still XMajor, isn't it?
	mov	ExcludeRect.top,di
	mov	ExcludeRect.bottom,di
	jmp	short done_dda_setup	;no need for real error.  simple line

err_dy_is_neg:
        or	dh,YUP 			;line moving up
	mov	yinc,-1
	mov	ExcludeRect.bottom,di
	mov	bx,Y2
	mov	ExcludeRect.top,bx
	neg	cx			;get positive DeltaY

;-------------------------------------------------------------------
;	calculate values for ErrInc and ErrReset
;
;	ErrInc = 2*deltaMINOR
;	ErrReset = 2*deltaMINOR - 2*deltaMAJOR
;
;	if the line is horizontal or vertical, these values are not set
;	at all.
;-----------------------------------------------------------------------
err_setup_error:
	shl	ax,1			;ax = ABS(deltaX * 2)
	shl	cx,1			;cx = ABS(deltaY * 2)
	cmp	ax,cx			
	jl	error_setup		;setup is for YMAJOR

	or	dh,XMAJOR		;remember it's X major
	xchg	cx,ax			;switch around 2*delta's for XMAJOR

error_setup:
	sub	cx,ax
	neg	cx

	mov	ErrInc,ax		;save the calculated values
	mov	ErrReset,cx

;--------------------------------------------------------------------
;	after all of our DDA setup stuff is complete, we are ready to begin
;	our walk through the clipping region.  the basic idea is to walk 
;	through the region in an intelligent fashion, and clipping the 
;	line against any rectangle in the region that could potentially
;	intersect the line.  once an intersection is found, we can draw that
;	clipped segment of the line.
;
;	The region is traversed based on the Y-direction of the line.
;	every scan is checked for possible Y-overlap with the line before 
;	any of the rectangles in the scan are looked at.
;
;	If the scan overlaps the line, then we proceed to find an interval
;	that also might hit the line.  When an interval with a legitimate
;	range is found, the intersection between the rectangle and the
;	line is attempted.  If there is no intersection, we continue looking
;	elsewhere.  If there IS an intersection, then we move in the
;	region depending on where the line exits: exit on X means move to
;	next interval, exit on Y means move to next scan.  Since we are
;	walking the region in the direction of the line ((UP or DOWN) and 
;	(LEFT or RIGHT)), we are guaranteed not to skip any needed intervals.
;
;	Once the entire line is drawn (ie NO more Y-overlaps are possible),
;	we are done with the region.  Otherwise, we are done with the
;	region only when we have looked at ALL the scans.
;---------------------------------------------------------------------
done_dda_setup:
public done_dda_setup
	mov	Style,dx		;save flags
	mov	di,pDC
	mov	di,[di].hRaoClip	;di --> RaoRegion

; assume that, by now, we have a real region (non-zero scan count)

	stupds
	LMHtoP	di
        mov     ax,rgnSCnt[di]          ;get the number of scans in the region
        mov     ScanCount,ax
	mov	bx,Y1

	test	dh,YUP
	jnz	start_at_bottom_of_region

        add     di,rgnScnList           ;--> first scan in region
	mov	pScan,di		;save scan pointer
ydown_get_first_real_scan:		;look for first scan with possible hit
	cmp	bx,scnPntBottom[di]
	jle	ydown_find_overlap_scan

	call	move_down_a_scan
	jz	jmp???done_with_line
	jmp 	short ydown_get_first_real_scan

ydown_find_overlap_scan:
	mov	bx,Y2
	cmp	bx,scnPntTop[di]
	jge	restart_line_at_new_scan

	call	move_down_a_scan
	jz	jmp???done_with_line
	jmp	short ydown_find_overlap_scan

jmp???done_with_line:
	jmp	done_with_line

;-----------------------------------------------------------------------
start_at_bottom_of_region:
        inc     ScanCount		;adjust count for loop since we really
					;start with a scan one beyond first
	add	di,rgnSize[di]		;get to byte beyond last scan
yup_get_first_real_scan:		;look for first scan with possible hit
	call	move_up_a_scan
	jz	jmp???done_with_line
	cmp	bx,scnPntTop[di]
	jl	yup_get_first_real_scan

	mov	bx,Y2
yup_find_overlap_scan:
	cmp	bx,scnPntBottom[di]
	jle	restart_line_at_new_scan

	call	move_up_a_scan
	jz	done_with_line
	jmp	short yup_find_overlap_scan
;------------------------------------------------------------------------
;		advance_scan_and_restart_line
;
;	line has missed the connection on the current scan.  so we need
;	to advance to the next scan and attempt to restart the line there.
;	Since by this point we have a "dangling" clipped line, we have
;	no calculated point at which the line enters the scan, so things
;	can't be quite as intelligent here.
;------------------------------------------------------------------------
advance_scan_and_restart_line:
	test	dh,YUP
	jnz	advance_scan_up

	call	move_down_a_scan
	jz	done_with_line
new_scan_moving_down:
	mov	ax,scnPntTop[di]
	cmp	Y2,ax				;is scan still in Y range?
	jge	restart_line_at_new_scan
	jmp	short done_with_line

advance_scan_up:
	call	move_up_a_scan
	jz	done_with_line
new_scan_moving_up:
	mov	ax,scnPntBottom[di]
	cmp	Y2,ax				;is scan still in Y range?
	jg	done_with_line

restart_line_at_new_scan:
	call	get_first_interval
 	js 	advance_scan_and_restart_line	;added 2/26 (empty scan prob)
	TryRectClip	CLIP_WITH_ENTER
	js	get_next_interval
	jmp	handle_clip_information

get_next_interval:
	test	dh,XLEFT
	jnz	try_next_interval_left

try_next_interval_right:
	MoveRightAnInterval	advance_scan_and_restart_line
	TryRectClip	CLIP_WITH_ENTER
	js	try_next_interval_right
	jmp	handle_clip_information

try_next_interval_left:
	MoveLeftAnInterval	advance_scan_and_restart_line
	TryRectClip	CLIP_WITH_ENTER
	js	try_next_interval_left
	jmp	handle_clip_information

;-------------------------------------------------------------------------
;			done_with_line
;
;	draw whatever there is to draw, and move on to next line.
;-------------------------------------------------------------------------
done_with_line:
	DrawToNow
	jmp	next_pair

;-----------------------------------------
;	this is reached when we are starting to look at a new scan that has
;	been found to be in the Y range of the line.  we need to "X-align"
;	things at this point-- need to find the proper X-interval for things
;	to possibly happen.
;
;	bx = ClipEndX
;	di --> current scan
;	si --> current X interval
;-----------------------------------------
new_scan_in_y_range:
	mov	bx,ClipEndX

	call	get_first_interval
 	js 	no_hit_in_this_scan	;added 2/26 (empty scan prob)
	jnz 	xleft_check_for_overlap
;--------------
;	if ClipEndX,ClipEndY is to LEFT of first interval, then the line does
;	not continue in this interval.  but it might still intersect.
;--------------
xright_check_for_overlap:
	cmp	bx,[si]			;ClipEndX < left of interval?
	jl	try_clipped_x_entry		

	cmp	bx,[si+2]		;ClipEndX < right of interval?
	jl	line_continues

;--------------
; 	ClipEndX, ClipEndY is to RIGHT of interval.  so move on to the next one
; 	to look for the overlap.  this will only happen if we've just 
;	started a new scan and are still getting "X-aligned"
;--------------
	MoveRightAnInterval	no_hit_in_this_scan
	jmp	short xright_check_for_overlap


;--------------
;	if ClipEndX,ClipEndY is to RIGHT of first interval, then the line does
;	not continue in this interval.  but it might still intersect.
;
;	bx = ClipEndX
;--------------
xleft_check_for_overlap:
	cmp	bx,[si+2]		;ClipEndX >= right of interval?
	jge	try_clipped_x_entry	
		; we throw out the '=' case since right of interval is really
		; one BEYOND the actual right of the interval

	cmp	bx,[si]			;ClipEndX >= left of interval?
	jge	line_continues

;--------------
; 	ClipEndX, ClipEndY is to LEFT of interval.  so move on to the next one
; 	to look for the overlap.  this will only happen if we've just 
;	started a new scan and are still getting "X-aligned"
;--------------
	MoveLeftAnInterval	no_hit_in_this_scan
	jmp	short xleft_check_for_overlap

;-------------------------------------------------------------------------
;			line_continues
;	
;	line continues in the current interval.  so we clip to it with no
;	entry point and proceed to handle the clip info to see if the line
;	continues even farther.
;-------------------------------------------------------------------------
line_continues:
	TryRectClip	CLIP_NO_ENTER
	jmp	short handle_clip_information	;we know for sure we intersect

;-------------------------------------------------------------------------
;			try_clipped_x_entry
;
;	line has exited through the side of the last interval.  that means
;	that it won't continue, since intervals do NOT abut each other
;	by definition.	so we draw whatever clipped segment we have to now
;	and try to see if the line hits the next interval in the scan.
;
;	si --> next interval from last one intersected with
;-------------------------------------------------------------------------
try_clipped_x_entry:
	DrawToNow
	TryRectClip	CLIP_WITH_ENTER		;hit next scan?
	jns	handle_clip_information		;  yes ==> deal with it
	jmp	advance_scan_and_restart_line	;  no ==> move onto next scan

;-------------------------------------------------------------------------
;			no_hit_in_this_scan
;	
;	the line did not intersect any interval in this scan.  so we draw
;	whatever we already have clipped, and then we move on to the next
;	scan and try to find another clipped segment of the line.
;-------------------------------------------------------------------------
no_hit_in_this_scan:
	DrawToNow
	mov	di,pScan		;restore pointer to current scan
	jmp	advance_scan_and_restart_line


;-------------------------------------------------------------------------
;			handle_clip_information
;	
;	this is where the world comes after we have a successful clip,
;	and we need to figure out what to do next.  based on the edge
;	that was exited, either the interval or the scan is advanced and
;	we proceed to look for a continuation of the line.
;
;	ax = return info from clip_line_to_rect:
;		al = clipping edge of exit
;		ah = clipping edge of entry
;-------------------------------------------------------------------------
handle_clip_information:
	cmp	al,RECT_RIGHT
	jg	exit_on_y_side

;-----------------------
;	if exiting on X side, we know that the line does get clipped, since
;	intervals do NOT abut.
;-----------------------
exit_on_x_side:
	test	dh,XLEFT
	jnz	handle_clip_x_left

	MoveRightAnInterval	no_hit_in_this_scan
	jmp	try_clipped_x_entry

handle_clip_x_left:
	MoveLeftAnInterval	no_hit_in_this_scan
	jmp	try_clipped_x_entry

exit_on_y_side:
	mov	bx,ClipEndY
	test	dh,YUP
	jnz	handle_clip_y_up

	call	move_down_a_scan
	jz	jmpdone_with_line	;no more scans to look at... line done

; is the next scan down abutting the old one in Y?  if it is, then the exit
; point should be one away from it.

	sub	bx,scnPntTop[di]
	inc	bx
	jz	jmpnew_scan_in_y_range

; we have a line that exited in Y without continuing to the next scan up
; so, we have a clipped segment to draw and we need to restart.

	DrawToNow
	mov	dx,Style
	mov	di,pScan
	jmp	new_scan_moving_down

;-------------------
; in the up direction, due to the stupid way things are done, the scans do
; apparently touch each other.  this is because the one that will later be
; "off by one" is the one above
;-------------------
handle_clip_y_up:
	call	move_up_a_scan
	jz	jmpdone_with_line	;no more scans to look at... line done

	sub	bx,scnPntBottom[di]
	jnz	y_clipped_line_up	; line cannot continue in Y
jmpnew_scan_in_y_range:
	jmp	new_scan_in_y_range

; we have a line that exited in Y without continuing to the next scan up
; so, we have a clipped segment to draw and we need to restart.

y_clipped_line_up:
	DrawToNow
	mov	dx,Style
	mov	di,pScan
	jmp	new_scan_moving_up

jmpdone_with_line:
	jmp	done_with_line

;	exit the routine

exit_clip_line:
        mov     ax,1                    ;show success
cEnd

;--------------------------Private-Routine------------------------------;
; move_up_a_scan
;
; advance up a scan in the region structure.  if there are no more scans
; to move up to, nothing is done, except for return info.
;
; Entry: DI => top of previous scan.
;
; Returns: ZF = 1 if no more scans left to do.
;	   ZF = 0 if successful move up.
;	   DI => top of scan one up from intial one.
;	   pScan = DI.
;	   ScanCount decremented by one.
;
; Error Returns: None.
;
; Registers Destroyed: AX.
;
; Registers Preserved: 
;	BX,CX,DX,SI
;
; Calls: None.
;
; History:
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; move_up_a_scan
; {
;   ScanCount--;
;   if (we are out of scans)
;   {
;	return();   // return with zero flag set
;   }
;
;   DI => number of points in previous scan;
;   convert number of points to number of bytes;
;   add offset from points to top of scan;
;   subtract from DI;	// DI now points to top of previous scan
;   pScan = DI;     // save scan pointer
;
;   return();	// return with zero flag clear
; }
;-----------------------------------------------------------------------;

move_up_a_scan	proc	near
	dec	ScanCount		;are we out of scans?
	jz	done_scan_up

	sub	di,2			;di --> rgsPtCntToo of previous scan
        mov     ax,[di]
	add	ax,ax			;2 bytes per point
        add     ax,scnPntsX		;add in offset from points to scan top
        sub	di,ax			;di --> top of previous scan
		;this will NOT be 0, so return flags will be legitimate
	mov	pScan,di		;save scan pointer

done_scan_up:
	ret
move_up_a_scan	endp

;--------------------------Private-Routine------------------------------;
; move_down_a_scan
;
; advance down a scan in the region structure.	if there are no more scans
; to move down to, nothing is done, except for return info.
;
; NOTE: this is very region structure dependent.
;
; Entry: DI => top of previous scan.
;
; Returns: ZF = 1 if no more scans left to do.
;	   ZF = 0 if successful move down.
;	   DI => top of scan one down from intial one.
;	   pScan = DI.
;	   ScanCount decremented by one.
;
; Error Returns: None.
;
; Registers Destroyed: AX.
;
; Registers Preserved: 
;	BX,CX,DX,SI
;
; Calls: None.
;
; History:
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; move_down_a_scan
; {
;   ScanCount--;
;
;   if (we are out of scans)
;   {
;	return();   // return with zero flag set
;   }
;
;   get number of X's in the scan;
;   account for count,y1,y2 and PtCntToo;
;   convert into bytes.
;   add to DI;	    // bump the pointer to the next scan
;   pScan = DI;     // save scan pointer
;
;   return();	// return with zero flag cleared
; }
;-----------------------------------------------------------------------;


move_down_a_scan	proc	near
	dec	ScanCount		;are we out of scans?
	jz	done_scan_down

        mov     ax,scnPntCnt[di]        ;get the number of X's in the scan
        add     ax,4                    ; account for count, y1, & y2 (3 words)
					;    and PtCntToo  (091686)
	add	ax,ax			 ; turn words into bytes
        add     di,ax                   ; bump the pointer to the next scan
		;this will NOT be 0, so return flags will be legitimate
	mov	pScan,di		;save scan pointer

done_scan_down:
	ret
move_down_a_scan	endp

;-------------------------Private-Routine-------------------------------;
; get_first_interval
;
; get first interval in current scan.  if we are moving to the left in
; X, then we get the rightmost interval, else we get the leftmost
; interval.  
;
; Entry: DI => current scan.
;	 DH = flags relating to line.
;
; Returns: 
;	flags indicating:
;	   negative if the scan is empty		// 2/26 empty scan fix
;	   zero if line is moving to the right.
;	   positive if line is moving to the left.
;	   
;	   SI => first interval in scan.
;	   pXPairs => first interval in scan.
;	   IntervalCount = number of intervals to do.
;
; Error Returns: None.
;
; Registers Destroyed: AX.
;
; Registers Preserved: DX, DI.
;
; Calls: None.
;
; History:
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; get_first_interval
; {
;   intblockptr => scnPntsX[current scan];  // get address of interval block
;
;   // get and save the interval count
;
;   get number of X's in scan;
;   IntervalCount = number of X's * 2; // converted to intervals
;
;   if (X moving left)
;   {
;	get number of bytes in interval block;
;	add to intblockptr;	// => first interval in scan
;   }
;
;   pXPairs = intblockptr;  // => first interval in scan
;
;   return();
; }
;-----------------------------------------------------------------------;

get_first_interval proc	near
public 	get_first_interval
	lea	si,scnPntsX[di]		;get address of interval block

        mov     ax,scnPntCnt[di]        ;get the number of X's in the scan
	shr	ax,1			;get number of INTERVALS (1 per 2 X's)
	mov	IntervalCount,ax	;save interval count

	dec	ax
 	js	empty_scan_found	;2/26 (empty scan fix)
 	.erre	XLEFT - 80h	;would conflict with returning negative (2/26)

	test	dh,XLEFT
	jz	pointing_to_first_interval	;already pointing to rightmost
						; and flags have ZR for right

get_rightmost_interval:			;get to rightmost interval
	shl	ax,2			;get number of bytes in interval block
	add	si,ax			;--> last interval 

;!!! 3/16/89 make sure flags are properly set, even if SI >= 8000h
	inc	ax			;flags--> positive (SI might look neg)

pointing_to_first_interval:
	mov	pXPairs,si
empty_scan_found:
	ret
get_first_interval endp

;-------------------------Private-Routine-------------------------------;
; attempt_rect_clip
;
; Attempt a rect clipping.
;
; Entry:    DX = current style/flag information.
;	    EnterFlag(low byte) = 0 if no need for entry point.
;	    EnterFlag(low byte) = 1 if we need to calculate entry point.
;
; Returns:  SF != OF if no intersection.
;	    ZF = 1 if line ends inside.
;	    ZF = 0 and SF = OF if intersects on exit.
;	    AX = return info from flip_line_to_rect.
;	    DH = if successful intersection, the DRAWABLE flag is set.
;
;	    if there is an intersection:
;	     ClipEndX = x coord of clipped endpoint.
;	     ClipEndY = y coord of clipped endpoint.
;	     ClippingEdge = edge that did clipping.
;	     if clipping with entry requested (EnterFlag(low byte) == 1):
;	      StartX = x coord of clipped entry point.
;	      StartY = y coord of clipped entry point.
;	      Error = initial DDA error at StartX,StartY.
;
; Error Returns: None.
;
; Registers Destroyed: BX, CX.
;
; Registers Preserved: DL, SI, DI.
;
; Calls: clip_line_to_rect
;
; History:
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; attempt_rect_clip
; {
;   // go attempt the clipping
;
;   if (clip_line_to_rect(point, current clip rectangle))
;   {
;	if (entry info needed)	// depends on EnterFlag
;	{
;	    save calculated entry info;
;	}
;
;	save calculated exit info;
;	mark line as DRAWABLE;
;	return(success code from clip_line_to_rect);
;   }
;
;   else    // clipping failed
;   {
;	return(error code from clip_line_to_rect);
;   }
; }
;-----------------------------------------------------------------------;

attempt_rect_clip	proc	near
public 	attempt_rect_clip

;??????????????
;	SI --> current interval  = pXPairs 
;	DI --> current scan  = pScan 
; we should probably have this sent in.  it only makes sense since they
; are the primary assignments throughout the regional actions
;??????????????
	mov	di,pScan		;restore region pointers
	mov	si,pXPairs

	mov	byte ptr [EnterFlag+1],0	;assume not Xmajor
	test	dh,XMAJOR
	jz	line_not_xmajor

	inc	byte ptr [EnterFlag+1]	;set flag to show Xmajor line

line_not_xmajor:
	mov	Style,dx		;save value
	push	ds
	dsEQdgp 			;ds:dgroup
	cCall	clip_line_to_rect,<X1,Y1,X2,Y2,[si],[si+2],scnPntBottom[di],scnPntTop[di],EnterFlag>
	pop	ds			;ds:RGNDATA
	or	ax,ax
	jge	successful_clip
	mov	di,pScan		;restore region pointers
	mov	si,pXPairs
	mov	dx,Style		;restore style
	ret				;return with failure

successful_clip:
	cmp	byte ptr [EnterFlag],0
	je	get_exit_clip_info

	mov	StartX,si		;if we wanted entry point, save entry
	mov	StartY,di		;information
	mov	Error,bx
	mov	byte ptr [ClippingEdge+1],ah	;save entry clipping edge

get_exit_clip_info:
	mov	ClipEndY,dx
	mov	ClipEndX,cx
	mov	byte ptr [ClippingEdge],al	;save exit clipping edge

	mov	dx,Style		;restore style
	or	dh,DRAWABLE		;now we have something to draw
	mov	Style,dx

	mov	di,pScan		;restore region pointers
	mov	si,pXPairs
	or	al,al			;make sure return flags are set OK
	ret
attempt_rect_clip	endp

;-------------------------Private-Routine-------------------------------;
; draw_clipped_segment_vector
;
; draw the current clipped segment on a VECTOR DEVICE.
;
; Entry:    Style = most current info on line (used for restoring DX).
;	    StartX, StartY = first point in line.
;	    ClipEndX, ClipEndY = endpoint of line.
;
; Returns:  LastX, LastY = first point of line.  it is reset when
;			   the next line is started.
;
; Error Returns: None.
;
; Registers Destroyed:	AX,BX,CX,SI,DI.
;
; Registers Preserved:	DX.
;
; Calls: OEM driver line drawing routine for the vector device.
;
; History:
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; draw_clipped_segment_vector
; {
;   // set up pointers for OEM call
;
;   lpClipRect => 0;
;   lpPoints => StartX; // pointer to clipped line endpoints
;   lpPen => physical pen.
;
;   // go draw the segment
;
;   OEMOutput[pLDevice[pDC]](lpPhysDevice,OS_POLYLINE,2,lpPoints,lpPen,
;			     NULL,lpDrwMode,lpCLipRect),DontUnderline;
;
;   DX = Style;     // restore style information
;   return();
; }
;-----------------------------------------------------------------------;

draw_clipped_segment_vector proc	near
public	draw_clipped_segment_vector

;
; for the device that knows how to clip, we need to come up with the
; proper clip rectangle.  basically the points are in StartX, ClipEndX,
; and their Y buddies.  but we need  to make these four into a properly
; defined RECTANGLE (upper left, lower right).
;

	mov	ax,StartX
	mov	cx,ClipEndX
	cmp	ax,cx
	jle	set_x_clip_points

	xchg	ax,cx			; swap 'em into proper order

set_x_clip_points:
	mov	cx1,ax
	mov	cx2,cx

	mov	ax,StartY
	mov	cx,ClipEndY
	cmp	ax,cx
	jle	set_y_clip_points

	xchg	ax,cx			; swap 'em into proper order

set_y_clip_points:
	mov	cy1,ax
	mov	cy2,cx

; our initial points define the actual clipped line endings.  for our 
; clip rectangle, we need to have the lower right be EXCLUSIVE, so we
; increment our numbers appropriately.

	inc	word ptr cx2
	inc	word ptr cy2

	mov	si,pDC

	push	[si].lpPDevice.sel
	push	[si].lpPDevice.off

	push	OS_POLYLINE		; do a polyline
	push	2			;2 points in a single line

	lea	ax,x1			; SS:AX --> endpoints of line
	push	ss
	push	ax

	push	dgroup
	push	pPPen[si]
	xor	ax,ax
	push	ax
	push	ax			; no brush

	lea	ax,[si].phDrwMode
	push	dgroup
	push	ax

	lea	ax,cx1			; SS:AX --> clip rectangle
	push	ss
	push	ax

	mov	bx,pLDevice[si]		;-->logical device
	cCall	OEMOutput[bx]

	mov	dx,Style		;restore style info

	cmp	ax,-1			; does the device need help?
	jne	draw_ok			
	jmp	DrawDDAedLine		; yes--> simulate the line

draw_ok:
	ret				;having drawn line, leave routine
draw_clipped_segment_vector endp

;-------------------------Private-Routine-------------------------------;
; draw_clipped_segment_raster
;
; draw the current clipped segment on a RASTER DEVICE.
;
; Entry:    DX = Style.
;	    StartX, StartY = first point in line.
;	    ClipEndX, ClipEndY = endpoint of the line.
;
; Returns:  DX = current style.
;	    LastX, LastY = advanced appropriately.  if the driver was
;			   used, this is still the first point of the
;			   line.  it is reset when the next line in started.
;
; Error Returns: None.
;
; Registers Destroyed:	AX,BX,CX.
;
; Registers Preserved:	None.
;
; Calls: OEMOutput
;	 do_pixel_draw
;
; History:
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; draw_clipped_segment_raster
; {
;   if (solid line)
;   {
;	jump to TryDrawingWithDriver;	// no need for style handling
;   }
;
;   // styled lines do not happen with driver, so let's simulate them
;
;   advance_line_style;
;   jump to DrawDDAedLine;
;
;   if (ClippingEdge != RECT_INSIDE)
;   {
;	// if line is clipped on either entry or exit, then
;	// we can't use driver
;
;	jump to DrawDDAedLine;
;   }
;
;UseOEMLine:
;   // the line is not at all clipped by the region... so we basically
;   // need to draw the entire line.  this can be done quickly using the
;   // device driver line drawer, assuming that there is one.
;
;   // set up pointers for OEM call
;
;   lpClipRect => 0;
;
;   // get address of next pair of points, our line starts two points back.
;
;   lpPoints => lpPolyline - 8;
;
;   OEMOutput[pLDevice[pDC]](lpPhysDevice,OS_POLYLINE,2,lpPoints,lpPen,
;			     NULL,lpDrwMode,lpClipRect),DontUnderline;
;
;   restore style information into DX;
;
;   return();
;
;DrawDDAedLine:
;   // either we are drawing a clipped part of the line or we are doing
;   // a complete line simulation for a device without line capabilities.
;   //
;   // a comment here as to some weirdness.  due to the way the pixels are
;   // numbered, clipping to a rectangle, involves drawing a different
;   // line depending on the direction of the line.  if the line is
;   // going positively in the major direction, the end result is that
;   // the first pixel is drawn and the last one is skipped.  if, on the
;   // other hand, the line is going negatively in the major direction,
;   // the first point is skipped and the last one is included in the line.
;   // so, before any loop is entered, we need to know if we should just
;   // start drawing or if we need to increment to the second point first.
;
;   curx = StartX;				  j
;   cury = StartY;
;
;   if (horizontal line)
;   {
;	jump to DYisZeroLine;
;   }
;
;   if (vertical line)
;   {
;	jump to DXisZeroLine;
;   }
;
;   if (XMAJOR flag is set)
;   {
;	jump to XMajorLine;
;   }
;
;   else
;   {
;	jump to YMajorLine;
;   }
;
;DYisZeroLine:
;   // a horizontal line, only x has to be moved
;
;   loopcount = ClipEndX - StartX;
;   adjust DDA loop count and beginning;
;
;   while(loopcount--);
;   {
;	move curx left or right, depending on which way we're moving;
;	wlength -= XLength;
;	do_pixel_draw;
;   }
;
;   jump to done_draw_clip;
;
;DXisZeroLine:
;   // a vertical line, only the y's change
;
;   loopcount = ClipEndY - StartY;
;   adjust DDA loop count and beginning;
;
;   while(loopcount--)
;   {
;	move cury up or down, depending on which way we're moving;
;	wlength -= YLength;
;	do_pixel_draw;
;   }
;
;   jump to done_draw_clipped;
;
;YMajorLine:
;   loopcount = ClipEndY - StartY;
;   adjust DDA loop count and beginning;
;
;   while(loopcount--)
;   {
;	if (Error > 0)
;	{
;	    move curx left or right, whichever way we are moving;
;	    reset error term;
;	    wlength -= Hypot;
;	}
;
;	else
;	{
;	    wlength -= YLength;
;	    add ErrInc to Error term;
;	}
;
;	move cury up or down, whichever way we are moving;
;	save new Error term;
;
;	// go draw the line
;
;	do_pixel_draw;
;   }
;
;   jump to done_draw_clipped;
;
;XMajorLine:
;   loopcount = ClipEndX - StartX;
;   adjust DDA loop count and beginning;
;
;   while(loopcount--)
;   {
;	if (Error > 0)
;	{
;	    move cury up or down, whichever way we are moving;
;	    reset error term;
;	    wlength -= Hypot;
;	}
;
;	else
;	{
;	    wlength -= XLength;
;	    add ErrInc to Error term;
;	}
;
;	move curx right of left, whichever way we are moving;
;	save new Error term;
;
;	// go draw the line
;
;	do_pixel_draw;
;   }
;
;done_draw_clipped:
;   LastX = curx;
;   LastY = cury;
;
;   return();
; }
;-----------------------------------------------------------------------;

draw_clipped_segment_raster proc	near
public	draw_clipped_segment_raster

	cmp	dl,0ffh
	je	TryDrawingWithDriver	;solid line. no need for style handling

	call	advance_line_style
	jmp	short DrawDDAedLine	;styled line don't happen with driver,
					;so let's simulate them...

TryDrawingWithDriver:
	cmp	ClippingEdge,RECT_INSIDE ;is line clipped either on entry OR
	.errnz	RECT_INSIDE	;if not, then need to look at both bytes

	jne	DrawDDAedLine		;   on exit?  if so, can't use driver

;-----------------------------------------------------------------------
;	the line is not at all clipped by the region...  so we basically
;	need to draw the entire line.  this can be done quickly using the
;	device driver line drawer, assuming that there is one.
;-----------------------------------------------------------------------
UseOEMLine:
public UseOEMLine
	mov	si,pDC

	mov	di,pPDeviceBlock[si]	;--> physical device's GDIInfo
	cmp	PhysGDIInfo.dpLines[di],0 ;can device driver do lines?
	jz	DrawDDAedLine		;  no ==> simulate them

	mov	bx,pLDevice[si]		;-->logical device

	push	[si].lpPDevice.sel
	push	[si].lpPDevice.off

	push	OS_POLYLINE		; type of output
	push	2			;2 points in a single line

	les	di,lpPolyline		;get addr of next pair of points
	sub	di,8			;our line starts two points back
	push	es
	push	di

	push	dgroup
	push	pPPen[si]
	xor	ax,ax
	push	ax
	push	ax			; no brush

	lea	dx,[si].phDrwMode
	push	dgroup
	push	dx

	lea	dx,ExcludeRect
	push	ss
	push	dx

	cCall	OEMOutput[bx]

	cmp	ax,-1			; does the device need help?
	je	DrawDDAedLine

	mov	dx,Style		;restore style info
	ret				;having drawn line, leave routine

;-----------------------------------------------------------------------
;	either we are drawing a clipped part of the line or we are doing
;	a complete line simulation for a device without line capabilities.
;-----------------------------------------------------------------------
;---------------------------------------------------------------------
;	main DDA loop
;
;	a comment here as to some weirdness.  due to the way the pixels are
;	numbered, clipping to a rectangle, involves drawing a different
;	line depending on the direction of the line.  if the line is 
;	going positively in the major direction, the end result is that
;	the first pixel is drawn and the last one is skipped.  if, on the
;	other hand, the line is going negatively in the major direction,
;	the first point is skipped and the last one is included in the line.
;	so, before any loop is entered, we need to know if we should just
;	start drawing or if we need to increment to the second point first.
;
;	in loop:
;		si = curx
;		di = cury
;		cx = DDA point count
;		dx = Style
;		bx = wLength
;---------------------------------------------------------------------
DrawDDAedLine:
	mov	si,StartX		;set up initial values for loop
	mov	di,startY
	mov	bx,wLength		;get current info on style length

	test	dh,HORIZ
	jnz	DYisZeroLine
	test	dh,VERT
	jnz	DXisZeroLine
	test	dh,XMAJOR
	jz	YMajorLine
	jmp	XMajorLine		;kludge for jump problems


;-----------------------------Private-Macro-----------------------------------;
; DDAAdjust	macro	LabelLoopEntry
; LabelLoopEntry 	// label where flow of control should continue.
;			// this is where we want loop to start
;
; Entry:
;	CX = DDA loop count = (end_value - start_value)
;			a negative count is made positive
;	flags set after the above subtraction
;
; this macro adjusts the DDA loop count to draw the proper line.
; if the line is being clipped on exit, then the last point of the
; line needs to be drawn, so the loop count must be increased.
;
; a one-point line is also a semi-special case that needs a loop count
; adjustment.
;
; flow of control goes to the given label.
;--------------------------------------------------------------------------
DDAAdjust	macro	LabelLoopEntry
	local	draw_in_full
	local	single_point_line
	local	check_clipping

	jz	single_point_line	;line is a pixel.
	jg	check_clipping

	neg	cx			;"negative" line ... positive pel count

check_clipping:
	cmp	byte ptr [ClippingEdge],RECT_INSIDE	;clipping on exit?
	je	LabelLoopEntry		;no ==> do not draw last point

draw_in_full:				;need to draw last point
	inc	cx			;so increase loop count appropriately
	jmp	short LabelLoopEntry

; for a single point we have to look at how it relates to the line.  if
; it is the last point of the line we don't want to draw it.  how do
; we know if it's the last point?  if there is no clipping done on exit
; then this must be the last point in the line-- if line kept going inside
; the rect, then the fragment would be longer than 1 pixel.  if there 
; is exit clipping, then the line must continue beyond.

single_point_line:
	cmp	byte ptr [ClippingEdge],RECT_INSIDE	;clipping on exit?
	jne	draw_in_full		;yes ==> not last point in line
							       
	; time to throw out the last point on the line
	jmp	done_draw_clipped	; done with line drawing
	endm

;----------------------------------------------------------------------
;----------------------------------------------------------------------
;	a horizontal line...
;	only X has to be moved.
;----------------------------------------------------------------------
DYisZeroLine:
	mov	cx,ClipEndX
	sub	cx,si
	DDAAdjust DYisZeroDrawFirst

DYisZero:
	add	si,xinc
	sub	bx,XLength

DYisZeroDrawFirst:
	call	do_pixel_draw

	loop	DYisZero
	jmp	done_draw_clipped

;----------------------------------------------------------------------
;	a vertical line...
;	only the Y's change
;----------------------------------------------------------------------
DXisZeroLine:
public DXisZeroLine
	mov	cx,ClipEndY
	sub	cx,di
	DDAAdjust DXisZeroDrawFirst

DXisZero:
	add	di,yinc
	sub	bx,YLength		;we are only moving in the Y direction

DXisZeroDrawFirst:
	call	do_pixel_draw

	loop	DXisZero
	jmp	done_draw_clipped

;----------------------------------------------------------------------
;	process Y major line
;----------------------------------------------------------------------
YMajorLine:
	mov	cx,ClipEndY
	sub	cx,di
	DDAAdjust YMajorDrawFirst

YMajorLoop:
	mov	ax,Error
	or	ax,ax
	jle	KeepXSame

	add	si,xinc			;increment curx
	add	ax,ErrReset		;reset error term
	sub	bx,Hypot
	jmp	short EndYMajorPass

KeepXSame:
	sub	bx,YLength
	add	ax,ErrInc

EndYMajorPass:
	add	di,yinc			;increment cury
	mov	Error,ax

YMajorDrawFirst:
	call	do_pixel_draw

	loop	YMajorLoop
	jmp	short done_draw_clipped

;----------------------------------------------------------------------
;	X major line to be drawn
;----------------------------------------------------------------------
XMajorLine:
	mov	cx,ClipEndX
	sub	cx,si
	DDAAdjust XMajorDrawFirst

XMajorLoop:
	mov	ax,Error
	or	ax,ax
	jle	KeepYSame

	add	di,yinc			;increment cury
	add	ax,ErrReset		;reset error term
	sub	bx,Hypot
	jmp	short EndXMajorPass

KeepYSame:
	add	ax,ErrInc
	sub	bx,XLength

EndXMajorPass:
	add	si,xinc			;increment curx
	mov	Error,ax

XMajorDrawFirst:
	call	do_pixel_draw		;draw the pixel

	loop	XMajorLoop

done_draw_clipped:
	mov	LastX,si
	mov	LastY,di
	ret
draw_clipped_segment_raster endp

;-------------------------Private-Routine-------------------------------;
; do_pixel_draw
;
; Draw the pixel.  If the line is styled, rotate the style as needed,
; and draw either line color or the gap, as appropriate.
;
; Entry:    SI = x coordinate of pixel to draw.
;	    DI = y coordinate of pixel to draw.
;	    BX = current style-mask-rotation error term (length).
;	    DL = current line style mask.
;	    Style = current status on line (=DX).
;
; Returns:  BX = unchanged or reset style-mask error term.
;	    DL = style mask possible rotated.
;
; Error Returns: None.
;
; Registers Destroyed: AX.
;
; Registers Preserved: CX, DH, DI, SI.
;
; Calls: pixel-drawing routine of the OEM driver.
;
; History:
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; do_pixel_draw
; {
;   if (styled line)
;   {
;	jump to draw_styled_line;
;   }
;
;   // solid line being drawn.	we don't need to don anything complicated
;
;   // call OEM pixel drawing routine
;
;   lpOEMPixel(lpPhysDevice,curx,cury,Linecolor,lpDrwMode);
;
;   return(style);
;
;draw_styled_line:
;   // a styled line is being drawn.  see if the style is to be rotated
;   // and rotate it if necessary.  then, if the current bit in the mask
;   // is set, draw the pixel, else draw the gap.
;
;   if (we need to rotate style)
;   {
;	rotate style mask;
;	reset length count;
;	save changed style mask;
;   }
;
;   save length;
;   if (high bit of current line style mask is clear)
;   {
;	jump to draw_in_gap_color;
;   }
;
;   // call OEM pixel drawing routine
;
;   lpOEMPixel(lpPhysDevice,curx,cury,LineColor,lpDrwMode);
;
;   restore current style;
;   restore current length
;   return();
;
;draw_in_gap_color:
;   // draw a gap in a styled line.
;
;   if (line is not transparent)
;   {
;	// call OEM pixel routine to draw backgound color in the gap
;
;	lpOEMPixel(lpPhysDevice,curx,cury,GapColor,lpDrwMode);
;
;	restore current length;
;	restore current style;
;   }
;
;   return();
; }
;-----------------------------------------------------------------------;

do_pixel_draw	proc	near
public	do_pixel_draw

	cmp	dl,0ffh
	jne	draw_styled_line

;	solid line being drawn.  we don't need to do anything complicated

	push	cx			;save DDA loop count
	mov	bx,pDC
	farptr	lpDevice,[bx].lpPDevice.sel,[bx].lpPDevice.off
	lea	dx,[bx].phDrwMode
	farptr	lpDrwMode,dgroup,dx
        cCall   lpOEMPixel,<lpDevice,si,di,LineColor,lpDrwmode>
	pop	cx
	mov	dx,Style
	ret

;	a styled line is being drawn.	see if the style is to be rotated
;	and rotate it if necessary.  then, if the current bit in the mask
;	is set, draw the pixel, else draw the gap.

draw_styled_line:
	or	bx,bx
	jge	ready_to_draw		;no need to rotate style

	rol	dl,1			;rotate style mask
	add	bx,LengthReset		;reset length count
	mov	Style,dx		;save changed style mask
	
ready_to_draw:
	mov	wLength,bx		;save wlength
	or	dl,dl			;is highest bit set?
	jns	draw_in_gap_color	;  no ==> draw in gapcolor
					;  yes ==> draw in color
	push	cx			;save DDA loop count
	mov	bx,pDC
	farptr	lpDevice,[bx].lpPDevice.sel,[bx].lpPDevice.off
	lea	dx,[bx].phDrwMode
	farptr	lpDrwMode,dgroup,dx
        cCall   lpOEMPixel,<lpDevice,si,di,LineColor,lpDrwmode>
	pop	cx
	mov	bx,wLength		;restore current style length
	mov	dx,Style
	ret

;	draw a gap in a styled line.

draw_in_gap_color:
        test	dh,BKOPAQU
        jz     leave_background        ;line is transparent. leave gaps alone
	push	cx			;save DDA loop count

;	draw the background color in the gap

	mov	bx,pDC
	farptr	lpDevice,[bx].lpPDevice.sel,[bx].lpPDevice.off
	lea	dx,[bx].phDrwMode
	farptr	lpDrwMode,ds,dx
        cCall   lpOEMPixel,<lpDevice,si,di,GapColor,lpDrwmode>
	pop	cx
	mov	bx,wLength		;restore current style length
	mov	dx,Style

leave_background:			;leave the background in the gap
	ret
do_pixel_draw	endp

;-------------------------Private-Routine-------------------------------;
; advance_line_style
;
; Advance the line style between the last point drawn and the next point
; to draw.  This is necessary if a part of the line has been clipped.
; The style needs to be advanced AS THOUGH it were drawn in while the
; line was being clipped.
;
; if the new point is only a pixel away from the old one, then no
; clipping has been done, the style advance is simple.
;
; the basic algorithm for advancing (when needed):
;	deltX = distance moved in X
;	deltY = distance moved in Y
;
;	new wLength = ( wLength - (deltX * XLength) -
;		       (deltY * (Hypot - XLength)))  mod LengthReset
;	rotate Style forward by the quotient of the above
;
; right now, this is coded as a big macro with two separate calls to it--
; one for XMAJOR lines and one for YMAJOR lines.
;
; Entry: DL = current line style mask.
;	 LastX, LastY = last point at which style mask was correct.
;	 StartX, StartY = point to which style should be advanced.
;	 wLength = current style-rotation error term.
;	 XLength, YLength
;
; Returns:  DL = properly set style.
;	    wLength = value that corresponds to possibly new style mask rotation
;
; Error Returns: None.
;
; Registers Destroyed: AX,BX,CX.
;
; Registers Preserved: DH,DI,SI.
;
; Calls: None.
;
; History:
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; advance_line_style
; {
;   save style mask;
;
;   // start by advancing in major direction.
;
;   if (OLDMAJOR== CURMAJOR)
;   {
;	return();   // style is already advanced to current point.
;   }
;
;   deltamajor = abs(OLDMAJOR - CURMAJOR);
;   if (deltamajor == 1)
;   {
;	jump to TrivialAdvance; // go handle trivial case
;   }
;
;   negate deltamajor;
;   productmajor = deltamajor * LENMAJOR;
;
;   if (OLDMINOR == CURMINOR)
;   {
;	jump to NoMinorIncrease;    // no 'style' growth in minor direction
;   }
;
;   deltaminor = OLDMINOR - CURMINOR;
;   if (deltaminor > 0)
;   {
;	negate deltaminor;  // make it negative
;   }
;
;   productminor = deltaminor * LENMINOR;
;
;NoMinorIncrease:
;   new wLength = (wLength - (productminor) - (productmajor)) mod LengthReset;
;
;   rotate style forward by the quotient of the above;
;
;   return();
;
;TrivialAdvance:
;   // advance like a normal one pixel motion
;
;   if (OLDMINOR != CURMINOR)
;   {
;	jump to AdvancedHypot;
;   }
;
;   wLength = LENMAJOR;
;   restore style information;
;
;   return();
;
;AdvancedHypot:
;   wLength = Hypot;
;   restore style mask;
;
;   return();
; }
;-----------------------------------------------------------------------;

advance_line_style	proc	near
public 	advance_line_style

ADVSTYLE macro	CURA,CURB,OLDA,OLDB,LENA,LENB
	local	NoMinorIncrease
	local	AllAdvanced
	local	TrivialAdvance
	local	AdvancedHypot
	local	MinorAlreadyNeg

        mov     Style,dx		;don't stomp on flags during multiply

					;start by advancing in major direction
	mov	ax,OLDA
	sub	ax,CURA
	jz	AllAdvanced		;style is already advanced to current pt
	ABS
	dec	ax
	jz	TrivialAdvance		;continuing line where left off

	inc	ax			;restore ax
	neg	ax
	imul	LENA			; dx:ax = deltX * XLength
        mov     cx,dx                   ; cx:bx = result
        mov     bx,ax

	mov	ax,OLDB
	sub	ax,CURB
	jz	NoMinorIncrease		;no style "growth" in minor direction
	js	MinorAlreadyNeg

	neg	ax

MinorAlreadyNeg:
	imul	LENB			; dx:ax = deltY * YLength

NoMinorIncrease:
	add	ax,bx
	adc	dx,cx

	add	ax,wLength
	adc	dx,0

	idiv	LengthReset

	mov	wLength,dx
	neg	ax
	and	ax,7
	mov	cx,ax
	mov	dx,Style
	rol	dl,cl
	mov	Style,dx
AllAdvanced:
	ret

;	advance like a normal, one pixel motion

TrivialAdvance:			
	mov	ax,OLDB
	sub	ax,CURB
	jnz	AdvancedHypot

	mov	ax,LENA
	sub	wLength,ax
	mov	dx,Style		;restore style info 
	ret

AdvancedHypot:
	mov	ax,Hypot
	sub	wLength,ax
	mov	dx,Style		;restore style info 
	ret
	endm

;-------------------------
;	this is the "real" code that calls the above macro depending on the
;	type of line that is being drawn.
;-------------------------
	test	dh,XMAJOR
	jz	advance_ymajor_style

	ADVSTYLE StartX,StartY,LastX,LastY,XLength,XMajorHypot

advance_ymajor_style:
	ADVSTYLE StartY,StartX,LastY,LastX,YLength,YMajorHypot

advance_line_style	endp

sEnd
end
