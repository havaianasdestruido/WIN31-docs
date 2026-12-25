;*********************************************************************** 
;     WARNING WARNING WARNING
;
;     This module has been replaced with arcdda1.c, arcdda2.asm!!!
;
;
;*********************************************************************** 

	Title	ArcDDA
	%out	ArcDDA
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: arcdda.asm
; 
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdisim.inc
	.list

setlbl	ARCDDA				;pass the segment name to the label

NEWARC equ 1


createSeg _ARCDDA,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
page

;*************************************************************************
;
; The Arc DDA code is based on the following coordinate arrangement:
;
;
;		  increasing x
;		 -------------->
;
;			|
;	    |		|
;	    |	quad. 0 | quad. 3
; increasing|		|
;	    |	(-x,-y) |  (y,-x)
;	  y |		|
;	    |	--------+--------
;	    |		|
;	    |	quad. 1 | quad. 2
;	    |		|
;	    |	(-y,x)	|  (x,y)
;	    V		|
;			|
;
; All arc points are computed as though they are in quadrant 2, with
; center at (0, 0), and then transformed to the right place just before
; they are put into the buffer.
;
;*************************************************************************

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL ArcDDA(short,short,short,short,short,short,short,short,
;			  BYTE,LPSTR,LPSTR,short)
; short X1;
; short Y1;
; short X2;
; short Y2;
; short X3;
; short Y3;
; short X4;
; short Y4;
; BTYE	ArcFlags;
; LPSTR lpthing;
; LPSTR lpData;
; short BufSize;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Stack Frame Setup:
;
;	In DrawArc		In InternalArcDDA
;			 shared
;		hDC	   ==		hDC
;		X1	   ==		X1
;		Y1	   ==		Y1
;		X2	   ==		X2
;		Y2	   ==		Y2
;		X3	   ==		X3
;		Y3	   ==		Y3
;		X4	   ==		X4
;		Y4	   ==		Y4
;		ArcFlags   ==		ArcFlags
;		OutputStyle		(OutputStyle)
;		CurveCount		(CurveCount)
;		CurveBit		(CurveBit)
;		caller's CS		(caller's CS)
;		caller's IP		(caller's IP)
;	BP ->	caller's BP + 1		(caller's BP + 1)
;		caller's DS		(caller's DS)
;    (48 bytes)	DrawArc's Locals	(DrawArc's Locals)
;		caller's SI		(caller's SI)
;	SP ->	caller's DI		(caller's DI)
;					lpThing
;					lpData
;					BufSize
;					DrawArc's CS
;					DrawArc's IP
;				BP ->	DrawArc's BP + 1
;					DrawArc's DS
;					InternalArcDDA's Local Variables
;					caller's SI
;				SP ->	caller's DI
;
;
;
; Return: AX = Count;
;
; Effects:
;
; Warnings:
;   InternalArcDDA assumes DrawArc has its current stack frame setup
; and references X1, Y1, X2, Y2, X3, Y3, X4, Y4, and ArcFlags directly
; from the stack.  X1, Y1, X2, Y2, X3, Y3, X4, Y4 are destroyed after
; the call.
; If changes are made to the parameter list or local variables of DrawArc, 
; the corresponding equ's in InternalArcDDA must be changed.
;
; History:
;  Wed Jan 28 16:32:48 1987  	-by-	Hock Lee	    [hockl]
; Changed the argument list of InternalArcDDA
; Stack parameters X1, Y1, X2, Y2, X3, Y3, X4, Y4 destroyed in this proc
;  Mon 19-Jan-1987 10:31:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; short FAR PASCAL ArcDDA(short,short,short,short,short,short,short,short,
;			  BYTE,LPSTR,LPSTR,short)
; short X1;
; short Y1;
; short X2;
; short Y2;
; short X3;
; short Y3;
; short X4;
; short Y4;
; BTYE	ArcFlags;
; LPSTR lpthing;
; LPSTR lpData;
; short BufSize;
; {
;   set aside storage for and fill Info(SIZE ARCINFO) with zeros;
;
;   // compute coordinates of the arc relative to a 0,0 center //
;
;   Xcenter = (X2 + X1) / 2;
;   Xaxis = Xcenter - X1;
;   Ycenter = (Y2 + Y1) / 2;
;   Yaxis = Ycenter - Y1;
;
;   // compute the remainders //
;
;   SI = X2 - Xcenter - Xaxis;
;   DI = Y2 - Ycenter - Yaxis;
;
;   if (ARC_ROUNDRECT)
;   {
;	SI += X3;	// add the roundrect offset //
;	DI += Y3;
;   }
;
;   XOffset = SI;
;   YOffset = DI;
;
;   // offset the start point //
;
;   Xstart = X3 - Xcenter;
;   Ystart = Y3 - Ycenter;
;
;   // offset the end point //
;
;   Xend = X4 - Xcenter;
;   Yend = Y4 - Ycenter;
;
;   // quit if both axes are zero //
;
;   if ((Xaxis == 0) && (Yaxis == 0))
;   {
;	jump to IntArcExit;
;   }
;
;   // The following code handles the special case of a pie, arc, or chord
;   // that has an x or y axis of 0.  The starting and ending points of
;   // the line to be output have to be fixed up so that the odd way
;   // Inavision does rubber band arcs will work //
;
;   if (Yaxis != 0)	    // if Yaxis is not zero, go check the Xaxis //
;   {
;	jump to CheckXaxis;
;   }
;
;   if (!(ARC_ARC OR ARC_CHORD OR ARC_PIE))
;   {
;	jump to LineOutput;
;   }
;
;   // horizontal special case //
;
;   if (Y3 != Ycenter)
;   {
;	X3 = Xcenter;	    // force to center //
;	Y3 = Ycenter;
;   }
;
;   if (Y4 != Ycenter)
;   {
;	X4 = Xcenter;	    // force to center //
;	Y4 = Ycenter;
;   }
;
;   // start at max(x1, min(x3,x4)) //
;
;   X1 = MAX(X1, MIN(X3, X4));
;
;   // end at min(x2, max(x3,x4)) + 1 //
;
;   X2 = MIN(X2, MAX(X3, X4)) + 1;
;
;   jump to LineOutput;
;
;CheckXaxis:
;   if (Xaxis != 0)		// if Xaxis is not zero, then do normal //
;   {
;	jump to NormalOutput;
;   }
;
;   if (!(ARC_ARC OR ARC_CHORD OR ARC_PIE))
;   {
;	jump to LineOutput;
;   }
;
;   // vertical special case //
;
;   if (X3 != Xcenter)
;   {
;	X3 = Xcenter;	    // force to center //
;	Y3 = Ycenter;
;   }
;
;   if (X4 != Ycenter)
;   {
;	X4 = Xcenter;	    // force to center //
;	Y4 = Ycenter;
;   }
;
;   // start at max(y1,min(y3,y4)) //
;
;   Y1 = MAX(Y1, MIN(Y3, Y4));
;
;   // end at min(y2,max(y3,y4)) + 1 //
;
;   Y2 = MIN(Y2, MAX(Y3, Y4)) + 1;
;
;   jump to LineOutput;
;
;NormalOutput:
;   if (!(ARC_ARC OR ARC_CHORD OR ARC_PIE))
;   {
;	DoArc;	    // do arc, chord or pie //
;	jump to IntArcExit  // done //
;   }
;
;   DoEllipse;	// do ellipse or roundrect //
;   jump to IntArcExit;     // done //
;
;LineOutput:
;   BX = X1;
;   DX = Y1;
;   AddPoint;	// add the points to the list //
;   BX = X2;
;   DX = Y2;
;   AddPoint;
;
;IntArcExit:
;   return(Count);	// return count in AX //
; }
;-----------------------------------------------------------------------;

cProc	InternalArcDDA,<FAR,PUBLIC>,<si,di>

	parmD	lpThing 		;point buffer
	parmD	lpData			;for future use with arc DDA function
	parmW	BufSize 		;size of point buffer (in points)

	localV	Info,%(SIZE ARCINFO)

cBegin

X1Offset  equ	 2 +  4       + (?PO + 1) / 2 * 2 + 82
		;BP + RetAddr + Param list size   + DrawArc's saved DI thru X1
X1	equ	WORD PTR [bp+X1Offset]
Y1	equ	WORD PTR [bp+X1Offset-2]
X2	equ	WORD PTR [bp+X1Offset-4]
Y2	equ	WORD PTR [bp+X1Offset-6]
X3	equ	WORD PTR [bp+X1Offset-8]
Y3	equ	WORD PTR [bp+X1Offset-10]
X4	equ	WORD PTR [bp+X1Offset-12]
Y4	equ	WORD PTR [bp+X1Offset-14]
ArcFlags equ	BYTE PTR [bp+X1Offset-16]

	push	ds
	mov	ax,ss
	mov	ds,ax

	mov	es,ax
	lea	di,Info
	mov	cx,SIZE ARCINFO
	shr	cx,1			;convert to words
	xor	ax,ax
	rep	stosw
	if (SIZE ARCINFO) AND 1
	stosb				;catch the last byte if needed
	endif

	;compute the coordinates of the arc relative to a 0,0 center

	mov	ax,X1			;Xcenter  = (x2 + x1)/2
	add	ax,X2			;??? overflow
	sar	ax,1
	mov	Info.Xcenter,ax
	mov	Info.XTrueCentre,ax
	adc	Info.XTrueCentre,0

	mov	cx,ax			;Xaxis (width/2) ie. the X radius
	sub	cx,X1			;   Xaxis = XCentre - x1

	mov	Info.Xaxis,cx

	mov	bx,Y1			;Ycenter  = (y2 + y1)/2
	add	bx,Y2
	sar	bx,1
	mov	Info.Ycenter,bx
	mov	Info.YTrueCentre,bx
	adc	Info.YTrueCentre,0

	mov	dx,bx			;Yaxis (height/2) ie. the Y radius
	sub	dx,Y1			;   Yaxis = YCentre - y1


	mov	Info.Yaxis,dx

	mov	si,X2			;compute X remainder
	sub	si,ax			;   x2 - XCentre - Xaxis
	sub	si,cx
	mov	di,Y2			;compute Y remainder
	sub	di,bx			;   y2 - YCentre - Yaxis
	sub	di,dx
	test	ArcFlags,ARC_ROUNDRECT
	jz	ArcDDA40
	add	si,X3			;add the roundrect offset
	add	di,Y3

lbl ArcDDA40

	mov	Info.XOffset,si
	mov	Info.YOffset,di
	mov	si,X3			;offset the start point
	sub	si,ax
	mov	Info.Xstart,si
	mov	di,Y3
	sub	di,bx

;	or	si,di			;check for null start point
;	jz	IntArcExit		;quit if it is

	mov	Info.Ystart,di
	mov	si,X4			;offset the end point
	sub	si,ax
	mov	Info.Xend,si
	mov	di,Y4
	sub	di,bx

;	or	si,di			;check for null end point
;	jz	IntArcExit		;quit if it is

	mov	Info.Yend,di
if NEWARC
	mov	si,Info.XOffset
	mov	di,Info.YOffset

	sub	Info.Xstart,si		;muck with the end points the same
	sub	Info.Ystart,di		;   way we mucked with the centre
	sub	Info.Xend,si
	sub	Info.Yend,di
endif
	mov	ax,cx
	or	ax,dx			;are both axes zero?
	jnz	ArcDDA45
	jmp	IntArcExit		;quit if so

lbl ArcDDA45
	;The following code handles the special case of a pie, arc, or chord
	;that has an x or y axis of 0.	The starting and ending points of
	;the line to be output have to be fixed up so that the odd way
	;Inavision does rubber band arcs will work.

	mov	si,Info.Xcenter
	mov	di,Info.Ycenter

	or	dx,dx			;is Y axis zero?
	jnz	CheckXaxis		;if not, check X axis
	test	ArcFlags,(ARC_ARC OR ARC_CHORD OR ARC_PIE)
	jnz	ArcDDA50
	jmp	LineOutput

	;horizontal special case

lbl ArcDDA50
	cmp	di,Y3			;if y3 != ycenter, force x3,y3 to center
	je	ArcDDA60
	mov	X3,si
	mov	Y3,di

lbl ArcDDA60
	cmp	di,Y4			;if y4 != ycenter, force x4,y4 to center
	je	ArcDDA70
	mov	X4,si
	mov	Y4,di

lbl ArcDDA70
	mov	cx,X1
	mov	dx,X2
	mov	si,X3
	mov	di,X4

	cmp	si,di
	jle	ArcDDA80
	xchg	si,di			;now si==min(x3,x4), di==max(x3,x4)

lbl ArcDDA80
	mov	ax,X1			;start at max(x1, min(x3, x4))
	cmp	ax,si
	jge	ArcDDA90
	mov	ax,si

lbl ArcDDA90
	mov	X1,ax

	mov	ax,X2			;end at min(x2, max(x3, x4)) + 1
	cmp	ax,di
	jle	ArcDDA100
	mov	ax,di

lbl ArcDDA100
	inc	ax
	mov	X2,ax
	jmp	short LineOutput	;do line output

lbl CheckXaxis
	or	cx,cx			;is X axis zero?
	jnz	NormalOutput		;if not, do normal output
	test	ArcFlags,(ARC_ARC OR ARC_CHORD OR ARC_PIE)
	jz	LineOutput

	;vertical special case

	cmp	si,X3			;if x3 != xcenter, force x3,y3 to center
	je	ArcDDA110
	mov	X3,si
	mov	Y3,di

lbl ArcDDA110
	cmp	si,X4			;if x4 != xcenter, force x4,y4 to center
	je	ArcDDA120
	mov	X4,si
	mov	Y4,di

lbl ArcDDA120
	mov	cx,Y1
	mov	dx,Y2
	mov	si,Y3
	mov	di,Y4

	cmp	si,di
	jle	ArcDDA130
	xchg	si,di			;now si==min(y3,y4), di==max(y3,y4)

lbl ArcDDA130
	mov	ax,Y1			;start at max(y1, min(y3, y4))
	cmp	ax,si
	jge	ArcDDA140
	mov	ax,si

lbl ArcDDA140
	mov	Y1,ax

	mov	ax,Y2			;end at min(y2, max(y3, y4)) + 1
	cmp	ax,di
	jle	ArcDDA150
	mov	ax,di

lbl ArcDDA150
	inc	ax
	mov	Y2,ax
	jmp	short LineOutput	;do line output

lbl NormalOutput
	test	ArcFlags,(ARC_ARC OR ARC_CHORD OR ARC_PIE)
	jz	EllipseOutput
	call	DoArc			;do arc, chord, or pie
	jmp	short IntArcExit

lbl EllipseOutput
	call	DoEllipse		;do ellipse or roundrect
	jmp	short IntArcExit

lbl LineOutput
	mov	bx,X1
	mov	dx,Y1
	call	AddPoint
	mov	bx,X2
	mov	dx,Y2
	call	AddPoint

lbl IntArcExit
	mov	ax,Info.Count
	pop	ds

cEnd
page

;--------------------------Public-Routine-------------------------------;
; DoArc
;
; short description of the procedure.
;
; Entry:
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls: Setup
;	 dlong_mul
;	 dlong_cpy
;	 dlong_add
;	 dlong_shr
;	 dlong_neg
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; DoArc
; {
;   get_terminals;
;   CurQuad = AH;	// set current quadrant = starting quadrant //
;
;   Setup;
;   StartFlag = 0;	// initialization //
;   jump to ellipse_start;
;
;DoEllipse:
;   StartQuad = 0;	// initialize for ellipse //
;   EndQuad = 4;
;   CurQuad = 0;
;   Setup;
;
;   StartX = 0;
;   EndX = 0;
;   StartY = YY;
;   EndY = YY;
;   StartFlag = 1;	// set start flag //
;
;ellipse_start:
;   BX = XX;		// set up variables to pass //
;   DX = YY;
;   jump to quad0;	// main point generation loop //
; }
;-----------------------------------------------------------------------;

DoArc	proc	near
	call	get_terminals	    ; get starting quadrant.
	mov	Info.CurQuad,ah     ; set current quadrant = starting quadrant.
	call	Setup
	mov	Info.StartFlag,0
	jmp	short ellipse_start

lbl DoEllipse
	mov	Info.StartQuad,0    ; initialize quadrant information.
	mov	Info.EndQuad,4
	mov	Info.CurQuad,0
	call	Setup

	mov	Info.StartX,0	    ; initialize point range information.
	mov	Info.EndX,0
	mov	dx,Info.YY
	mov	Info.StartY,dx
	mov	Info.EndY,dx
	mov	Info.StartFlag,1    ; set start flag.

lbl ellipse_start
	mov	bx,Info.XX	    ; BX = XX, DX = YY.
	mov	dx,Info.YY
	jmp	short quad0
DoArc	endp

page

;--------------------------Public-Routine-------------------------------;
; Setup
;
; short description of the procedure.
;
; Entry:
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls:
;
; History:
;  Mon 26-Jan-1987 14:43:06	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; Setup
; {
;   BX = 0;
;
;   if (odd quadrant)
;   {
;	switch x and y axes;
;   }
; }
;-----------------------------------------------------------------------;

Setup	proc	near
	xor	bx,bx		    ; BX = 0.
	test	Info.StartQuad,01h  ; is quadrant odd?
	jz	setup0		    ; jump if not.
	mov	ax,Info.Xaxis	    ; if odd quadrant, switch x,y axes.
	xchg	ax,Info.Yaxis
	mov	Info.Xaxis,ax
Setup	endp

;--------------------------Public-Routine-------------------------------;
; setup0
;
; short description of the procedure.
;
; Entry:
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls:
;
; History:
;  Mon 26-Jan-1987 14:43:06	-by-	Name		    [alias]
; Added headers and comments.
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; setup0
; {
;   XX = BX;		    // set up point information //
;   XX + 2 = BX;
;   YY = Yaxis;
;   YY + 2 = BX;
;
;   // set up axis parameters //
;
;   (dlong)XaxisSqed = Xaxis * Xaxis;
;   (dlong)Ysum = YY * XaxisSqed;
;   (dlong)YaxisSqed = Yaxis * Yaxis;
;   (dlong)Xsum = XX * YaxisSqed;
;
;   Sum = Xsum + Ysum;	    // add x and y sums //
;   Sum >>;		    // divide by 2 //
;   Sum *= -1;		    // negate //
; }
;-----------------------------------------------------------------------;

setup0	proc	near
	mov	Info.XX,bx		; XX = BX.
	mov	Info.XX+2,bx		; XX + 2 = BX.
	mov	ax,Info.Yaxis
	mov	Info.YY,ax		; YY = Yaxis.
	mov	Info.YY+2,bx		; YY + 2 = BX.

; setup axis parameters

lbl setup2
	mov	ax,Info.Xaxis		;get Xaxis
	mul	ax			;square it
	mov	Info.XaxisSqed,ax	;save it
	mov	Info.XaxisSqed+2,dx
	lea	si,Info.XaxisSqed
	lea	di,Info.YY		;compute Ysum
	lea	bx,Info.Ysum
	call	dlong_mul

	mov	ax,Info.Yaxis		;get Yaxis
	mul	ax			;square it
	mov	Info.YaxisSqed,ax	;save it
	mov	Info.YaxisSqed+2,dx
	lea	si,Info.YaxisSqed
	lea	di,Info.XX		;compute Xsum
	lea	bx,Info.Xsum
	call	dlong_mul
	lea	di,Info.Xsum		;compute Sum
	lea	si,Info.Sum
	call	dlong_cpy
	lea	di,Info.Ysum
	call	dlong_add
	call	dlong_shr
	call	dlong_neg

lbl setup99
	ret
setup0	endp

page

;****************************************************************************
; main point generation loop
;****************************************************************************

;--------------------------Public-Routine-------------------------------;
; quad0
;
; short description of the procedure.
;
; Entry: BX = X coordinate.
;	 DX = Y coordinate.
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls:
;
; History:
;  Mon 26-Jan-1987 14:43:06	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;---------------------------Pseudo-Code---------------------------------;
; quad0
; {
;   PointCheck; 	// plot point //
;
;   if (Sum >= 0)
;   {
;	jump to up_y1;
;   }
;
;up_x1: 		// update X //
;   Xsum += YaxisSqed;
;   Sum += Xsum;
;
;   if (Sum < 0)
;   {
;	PointCheck;	    // plot point //
;	jump to up_x1;	    // do it again //
;   }
;
;up_y1: 		// update Y //
;   Ysum += XaxisSqed;
;   Sum += Ysum;
;
;   DX--;
;   if (DX > 0)
;   {
;	jump to quad0;
;   }
;
;   if (ROUNDRECT)
;   {
;	PointCheck;	// plot point //
;   }
;
;   CurQuad++;		// advance current quadrant //
;   switch X and Y axes;
;
;   BX = 0;		// set up to do the next quadrant //
;   setup0;
;   jump to ellipse_start;
; }
;-----------------------------------------------------------------------;

quad0	proc	near
	call	PointCheck		;plot point
	test	byte ptr Info.Sum+1,80h ;is Sum >= 0 ?
	jz	up_y1			;jump if yes

lbl up_x1
	inc	bx			;update X
	lea	si,Info.Xsum
	lea	di,Info.YaxisSqed
	call	dlong_ladd
	mov	di,si
	lea	si,Info.Sum
	call	dlong_add
	jns	up_y1			;jump if Sum >= 0
	call	PointCheck
	jmp	short up_x1

lbl up_y1
	lea	si,Info.Ysum		;update Y
	lea	di,Info.XaxisSqed
	call	dlong_lsub
	mov	di,si
	lea	si,Info.Sum
	call	dlong_sub
	dec	dx
	jg	quad0			;jump if Y > 0


	test	ArcFlags,ARC_ROUNDRECT
	jz	NextQuad
	call	PointCheck

lbl NextQuad
	inc	Info.CurQuad		;advance to next quadrant
	mov	bx,Info.Xaxis		;swap axes
	xchg	bx,Info.Yaxis
	mov	Info.Xaxis,bx
	xor	bx,bx
	call	setup0
	jmp	ellipse_start		;do the next quadrant
quad0	endp

page

;***************************************************************************
; Plotting  routines.
; This section also provides for start and end checking.
;***************************************************************************

;--------------------------Public-Routine-------------------------------;
; PointCheck
;
; short description of the procedure.
;
; Entry: BX = X coordinate.
;	 DX = Y coordinate.
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed: CX
;
; Registers Preserved: BX, DX, SI.
;
; Calls: ArcCheck
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; PointCheck
; {
;   // call arc_check to determine if arc has started or it is time to end
;   // if arc hasn't started or it is time to end, return from there //
;
;   ArcCheck;
;
;   save X and Y on stack;
;
;   if (CurQuad == 0)
;   {
;	BX *= -1;	    // negate X and Y if in quadrant 0 //
;	DX *= -1;
;	jump to Point40;
;   }
;
;   if (CurQuad == 1)	    // quadrant one //
;   {
;	swap X and Y;
;	negate X;
;	Y += YOffset;
;	jump to Point40;
;   }
;
;   if (CurQuad == 2)	    // quadrant two //
;   {
;	X += XOffset;
;	Y += YOffset;
;	jump to Point40;
;   }
;
;   swap X and Y;	    // quadrant three //
;   negate Y;
;   X += XOffset;
;
;Point40:
;   X += Xcenter;
;   Y += Ycenter;
;
;   // we now have the next point in (BX, DX) //
;
;   if (ARC_SINGLE)	    // are we outputting points to buffer? //
;   {
;	Count++;	    // no, another point generated //
;	jump to plot90;
;   }
;
;   AddPoint;	    // yes, put next point in buffer and increment count //
;
;plot90:
;   restore X and Y from stack;
; }
;-----------------------------------------------------------------------;

PointCheck  proc    near

; call arc_check to determine if arc has started or it is time to end
; if arc hasn't started or it is time to end, return from there

	call	ArcCheck

lbl PointCheck1 			; This is another entry point into
					; the routine which does only
					; mapping of point.
	mov	cl,Info.CurQuad 	;get current quadrant
	push	bx			;save x
	push	dx			;save y

	and	cl,03h			;put quadrant in range 0 - 3
	jne	Point10 		;quadrant zero?
	neg	bx			;negate x for quadrant 0
	neg	dx			;negate y for quadrant 0
	jmp	short Point40

lbl Point10
	cmp	cl,1			;quadrant one?
	jne	Point20
	xchg	bx,dx			;swap x and y
	neg	bx			;negate x for quadrant 1
	add	dx,Info.YOffset
	jmp	short Point40

lbl Point20
	cmp	cl,2			;quadrant two?
	jne	Point30
	add	bx,Info.XOffset
	add	dx,Info.YOffset
	jmp	short Point40

lbl Point30				    ;quadrant 3
	xchg	bx,dx			;swap x and y
	neg	dx			;negate y for quadrant 3
	add	bx,Info.XOffset

lbl Point40
	add	bx,Info.Xcenter
	add	dx,Info.Ycenter

; We now have the next point in (bx, dx).

	test	ArcFlags,ARC_SINGLE	;are we outputting points to buffer?
	jz	plot40			;jump if so
	inc	Info.Count		;another point generated
	jmp	short plot90

lbl plot40
	call	AddPoint		;put next point in buffer and incr count

lbl plot90
	pop	dx			;restore x
	pop	bx			;restore y

lbl plot99
	ret
PointCheck    endp

page

;--------------------------Public-Routine-------------------------------;
; ArcCheck
;
; Check to see if arc has started or it is time to end.
; If StartFlag is set the arc has been started.
;
; Entry: BX = X coordinate.
;	 DX = Y coordinate.
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls: compare_slope
;	 AddPoint
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; ArcCheck
; {
;   if (StartFlag != 0)
;   {				// if arc has started, go and check if
;	jump to ArcContinue;	// it is time to end //
;   }
;
;   if (CurQuad > StartQuad)
;   {				// go start the arc if we are past
;	jump to ArcStart;	// the start of the arc //
;   }
;
;   SI => StartX;
;   compare_slope	// find if it is time to start //
;   if (not time to start)
;   {
;	return to main loop;
;   }
;
;ArcStart:
;   StartX = X;     // save actual starting point //
;   StartY = Y;
;   StartFlag++;    // increment starting flag //
;   return to add new point;
;
;ArcContinue:
;   if (CurQuad > EndQuad)  // are we past end of arc? //
;   {
;	jump to ArcEnd;
;   }
;
;   else if (CurQuad < EndQuad)
;   {
;	return to add this point;
;   }
;
;   else (CurQuad == EndQuad)	// we are in the same quadrant, so
;   {				// compare slopes //
;	SI => EndX;
;	compare_slope;		// time to end? //
;	if (not time to end)
;	{
;	    return to add this point;
;	{
;   }
;
;ArcEnd:
;   PointCheck1;    // map the point and add the last point to polygon //
;
;   EndX = X;	    // save actual ending point //
;   EndY = Y;
;
;   if (ARC_PIE)
;   {
;	BX = Xcenter;	// if we are doing a pie, add center point
;	DX = Ycenter;	// to the list //
;	AddPoint;
;   }
;
;   return to top level;
; }
;-----------------------------------------------------------------------;

ArcCheck    proc    near
	mov	al,Info.CurQuad 	;get current quadrant
	cmp	Info.StartFlag,0	;has arc started yet?
	jne	ArcContinue		;yes, check if time to end
	cmp	al,Info.StartQuad	;are we past the start of arc?
	jg	ArcStart		;yes, start the arc

lbl ArcStartCheck
	push	bx			;save x
	push	dx			;save y
	lea	si,Info.StartX		;get start point
	call	compare_slope		;time to start?
	pop	dx			;restore y
	pop	bx			;restore x
	jae	ArcStart		;jump if yes
	add	sp,2			;otherwise return to main loop
	ret

lbl ArcStart
	mov	Info.StartX,bx		;save actual starting point
	mov	Info.StartY,dx
	inc	Info.StartFlag		;set start flag
	ret				;return to add the new point

lbl ArcContinue
	cmp	al,Info.EndQuad 	;are we past the end of arc?
	jg	ArcEnd			;yes, end the arc
	je	ArcEndCheck		;no, but we're in the same quadrant, so compare slopes
	ret				;otherwise return to add in this point

lbl ArcEndCheck
	push	bx			;save x
	push	dx			;save y
	lea	si,Info.EndX		;get end point
	call	compare_slope		;time to end?
	pop	dx			;restore y
	pop	bx			;restore x
	jae	ArcEnd			;jump if so
	ret				;otherwise add in this point

lbl ArcEnd
	call	PointCheck1		; map the point and add the
					; last point to the polygon
	mov	Info.EndX,bx		;save actual ending point
	mov	Info.EndY,dx
	test	ArcFlags,ARC_PIE	;are we doing an pie?
	jz	ArcCheckExit		;skip if not
	if NEWARC
	mov	bx,Info.XTrueCentre
	mov	dx,Info.YTrueCentre
	else
	mov	bx,Info.XCenter 	;get center point
	mov	dx,Info.YCenter
	endif
	call	AddPoint		;and add it to the list

lbl ArcCheckExit
	add	sp,4
	ret				;return to top level
ArcCheck    endp

page

;--------------------------Public-Routine-------------------------------;
; AddPoint
;
; AddPoint takes the point in (bx, dx) and adds it to the list in the
; buffer if there is room.  If the new point is colinear (horizontally
; or vertically) with the previous two points, and we are not in
; single-point mode, the the new point replaces the previous point.
; The point count is incremented when either a new point is added,
; or when the buffer is full.
;
; Entry: BX = X coordinate.
;	 DX = Y coordinate.
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls: None.
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; AddPoint
; {
;   if (Count >= BufSize)
;   {
;	jump to AddPointExit;	// done if buffer full //
;   }
;
;   ES:SI => lpThing;
;
;   if (ARC_SINGLE)	// should we check for point collapse? //
;   {
;	jump to AddPoint50; // no, generate all the points //
;   {
;
;   if (Count <= 2)
;   {
;	jump to AddPoint50; // jump if not enough points yet //
;   }
;
;   if ((BX == ES:[SI - 4]) && (BX == ES:[SI - 8])) // is X collapse possible //
;   {
;	SI -= 4;    // yes, point back to last point //
;	Count--;    // decrement point counter //
;	jump to AddPoint50; // and replace it with current point //
;   }
;
;   if ((DX == ES:[SI - 2]) && (BX == ES:[SI - 6])) // is Y collapse possible //
;   {
;	SI -= 4;    // yes, point back to last point //
;	Count--;    // decrement point counter //
;   }
;
;AddPoint50:
;   ES:[SI] = X;    // put in new point //
;   ES:[SI + 2] = Y;
;
;   SI += 4;	    //advance buffer pointer //
;
;   OFF_lpThing = SI;	// store pointer //
;
;AddPointExit:
;   Count++;	    // advance point counter //
; }
;-----------------------------------------------------------------------;

AddPoint    proc    near
	mov	cx,Info.Count
	cmp	cx,BufSize
	jge	AddPointExit

lbl AddPoint10
	les	si,lpThing		;get pointer to buffer
	test	ArcFlags,ARC_SINGLE	;should we check for point collapse?
	jnz	AddPoint50		;no, generate all the points
	cmp	cx,2			;are there enough points yet?
	jle	AddPoint50		;no
	cmp	bx,ES:[si-4]		;is X collapse possible?
	jne	AddPoint20		;no, so check for Y
	cmp	bx,ES:[si-8]		;if this is also equal, we can do it
	jne	AddPoint20
	sub	si,4			;point back to last point
	dec	Info.Count
	jmp	short AddPoint50	;and replace it with current point

lbl AddPoint20
	cmp	dx,ES:[si-2]		;is Y collapse possible?
	jne	AddPoint50		;no, so just add the new point
	cmp	dx,ES:[si-6]		;if this is also equal, we can do it
	jne	AddPoint50
	sub	si,4			;point back to last point
	dec	Info.Count

lbl AddPoint50
	mov	ES:[si],bx		;put in new point
	mov	ES:[si+2],dx
	add	si,4			;advance buffer pointer
	mov	OFF_lpThing,si

lbl AddPointExit
	inc	Info.Count
	ret
AddPoint    endp

page

;--------------------------Public-Routine-------------------------------;
; get_terminals
;
; determines starting & ending quadrants
; inputs are Xstart, Ystart, Xend, Yend
; outputs StartQuad, EndQuad, StartX, StartY, EndX, EndY
;
; Entry:
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls: get_quadrant
;	 map_point
;	 compare_slope
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; get_terminals
; {
;   // determine starting quadrant //
;
;   BX = Info.Xstart;
;   DX = Info.Ystart;
;   get_quadrant;
;   map_point;
;   Info.StartX = BX;
;   Info.StartY = DX;
;
;   // determine ending quadrant //
;
;   BX = Info.Xend;
;   DX = Info.Yend;
;   get_quadrant;
;   map_point;
;   Info.EndX = BX;
;   Info.EndY = DX;
;
;   // compare quadrants //
;
;   if (endquad == startquad)
;   {
;	SI => Info.StartX;
;	compare_slope;
;	if (startslope > endslope)
;	{
;	    goto get_terminals99;
;	}
;   }
;
;   endquad += 4;	    // adjust ending quadrant //
;
; get_terminals99:
;   Info.StartQuad = startquad;     // save quadrants //
;   Info.EndQuad = endquad;
; }
;-----------------------------------------------------------------------;

Public	    get_terminals

get_terminals	proc	near
	mov	bx,Info.Xstart
	mov	dx,Info.Ystart
	call	get_quadrant
	call	map_point
	mov	Info.StartX,bx
	mov	Info.StartY,dx
	mov	ah,al			;save start quadrant

	mov	bx,Info.Xend
	mov	dx,Info.Yend
	call	get_quadrant
	call	map_point
	mov	Info.EndX,bx
	mov	Info.EndY,dx

	cmp	al,ah			;compare quadrants
	jg	get_terminals99 	;jump if end quad > start quad
	jnz	get_terminals0		;jump if start quad != end quad
	lea	si,Info.StartX
	call	compare_slope		;same quadrant - compare slopes
	ja	get_terminals99 	;jump if start slope > end slope

lbl get_terminals0
	add	al,4			;adjust ending quadrant

lbl get_terminals99
	mov	Info.StartQuad,ah	;save quadrants
	mov	Info.EndQuad,al
	ret
get_terminals	endp

;--------------------------Public-Routine-------------------------------;
; compare_slope
;
; compare the slopes of point bx, dx and the point pointed to by si.
; is point > SS:[si] ?
;
; Entry: DX = X coordinate
;	 BX = Y coordinate
;
; Returns:
;
; Error Returns:
;
; Registers Destroyed:	BX, DX, DI
;
; Registers Preserved: AX
;
; Calls: None.
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; compare_slope
; {
; }
;-----------------------------------------------------------------------;

compare_slope	proc	near
	push	ax			;save ax
	mov	ax,dx
	mul	word ptr [si]		;X parameter
	xchg	ax,bx
	mov	di,dx
	mul	word ptr [si+2] 	;Y parameter
	cmp	dx,di
	jnz	compare_slope99
	cmp	ax,bx			; set flags.

lbl compare_slope99
	pop	ax			;restore ax
	ret
compare_slope	endp

;--------------------------Public-Routine-------------------------------;
; get_quadrant
;
; determine quadrant of bx,dx & return in al
; quadrants are arranged as follows:
;
;		 0 | 3
;		 -----
;		 1 | 2
;
; Entry: BX = X coordinate.
;	 DX = Y coordinate.
;
; Returns: AL = quadrant
;
; Error Returns: None.
;
; Registers Destroyed: None.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; get_quadrant
; {
;   // determine quadrant from given X,Y coordinates //
;
;   if (xcoord > 0)
;   {
;	if (ycoord > 0)
;	{
;	    return(quadrant2);
;	}
;	else
;	{
;	    return(quadrant3);
;	}
;   }
;   else if (xcoord < 0)
;   {
;	if (ycoord < 0)
;	{
;	    return(quadrant0);
;	}
;   }
;   else
;   {
;	if (ycoord < 0)
;	{
;	    return(quadrant0);
;	}
;	else
;	{
;	    return(quadrant2);
;	}
;   }
; }
;-----------------------------------------------------------------------;

get_quadrant	proc	near
	xor	al,al
	or	bx,bx			;is X <= 0 ?
	js	get_quadrant0		;jump if X < 0
	jz	get_quadrant1		;jump if X = 0

; X positive

	or	dx,dx			;test Y
	jg	q2			;jump if Y > 0
	jmp	short q3		;jump if if Y <= 0

; X negative

lbl get_quadrant0
	or	dx,dx
	js	q0
	jmp	short q1

; X = 0

lbl get_quadrant1
	or	dx,dx
	js	q0
	jmp	short q2

; calculate quadrant

lbl q4
	inc	al
lbl q3
	inc	al
lbl q2
	inc	al
lbl q1
	inc	al
lbl q0
	ret
get_quadrant	endp

;--------------------------Public-Routine-------------------------------;
; map_point
;
; map point in bx,dx with quadrant in al
; take absolute value of bx,dx and map to quadrant 0
;
; Entry: BX = pre mapped X coordinate
;	 DX = pre mapped Y coordinate
;	 AL = quadrant point is in
;
; Returns:  BX = post mapped X coordinate
;	    DX = post mapped Y coordinate
;
; Error Returns: None.
;
; Registers Destroyed: None.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; map_point
; {
;   // if X or Y coordinate is negative, make it positive //
;
;   if (xcoord < 0)
;   {
;	xcoord *= -1;
;   }
;
;   if (ycoord < 0)
;   {
;	ycoord *= -1;
;   }
;
;   // if quadrant 1 or 3, then exchange X and Y coordinates //
;
;   if ((quadrant == 1) || (quadrant == 3))
;   {
;	xcoord = tmp;
;	xcoord = ycoord;
;	ycoord = tmp;
;   }
; }
;-----------------------------------------------------------------------;

map_point   proc    near
	or	bx,bx
	jns	map_point0	; jump if X coordinate is not negative
	neg	bx		; else negate it.

lbl map_point0
	or	dx,dx
	jns	map_point1	; jump if Y coordinate is not negative
	neg	dx		; else negate it

lbl map_point1
	test	al,01h		; is it quadrant one or three?
	jz	map_point99	; jump if not.
	xchg	bx,dx		; else exchange X and Y coordinates.

lbl map_point99
	ret
map_point   endp

page

;******************************************************************************
; math support
; This module provides for double long arithmetic.
; When examining the equation for an ellipse it can easily be seen that
; the numbers involved can be quite large.
;
;	  X^2 * B^2 + Y^2 * A^2 = A^2 * B^2
;
; A & B represent the major and minor axis.
; Even a relatively small ellipse where A & B are equal to 300 will overflow
; a long variable in the equation. These routines provide for ellipses where
; A or B can be up to 32767.
;
; Note: Although this equation is not explicitly used to plot the arc or
;	ellipse, it does represent effective magnitudes.
;******************************************************************************

;--------------------------Public-Routine-------------------------------;
; dlong_mul
;
; unsigned multiply (long)[si] by (long)[di]
; store to (dlong)[bx]
;
; Entry: DI => long to multiply
;	 SI => long to multiply
;	 BX => dlong buffer for product
;
; Returns:
;
; Error Returns: None.
;
; Registers Destroyed: AX, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; dlong_mul
; {
;   // multiply (long)[SI] by (long)[DI] and put product in (dlong)[BX] //
;
;   (dlong)[BX] = (long)[SI] * (long)[DI);
; }
;-----------------------------------------------------------------------;

dlong_mul   proc    near
	xor	ax,ax		    ; multiply (long)[SI] by (long)[DI].
	mov	word ptr [bx],ax    ; and put product in (dlong)[BX].
	mov	word ptr [bx+2],ax
	mov	ax,[si]
	mul	word ptr [di]
	mov	[bx+6], ax
	mov	[bx+4], dx
	mov	ax,[si+2]
	mul	word ptr [di]
	add	[bx+4], ax
	adc	[bx+2], dx
	mov	ax,[si]
	mul	word ptr [di+2]
	add	[bx+4], ax
	adc	[bx+2], dx
	adc	word ptr [bx],0
	mov	ax,[si+2]
	mul	word ptr [di+2]
	add	[bx+2],ax
	adc	[bx],dx
	ret
dlong_mul   endp

;--------------------------Public-Routine-------------------------------;
; dlong_add
;
; add (dlong)[di] to (dlong)[si]
;
; Entry: DI => dlong to add
;	 SI => dlong to add
;
; Returns: SI => dlong sum.
;
; Error Returns: None.
;
; Registers Destroyed: AX, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; dlong_add
; {
;   // add (dlong)[DI] to (dlong)[SI] //
;
;   (dlong)[SI] += (dlong)[DI];
; }
;-----------------------------------------------------------------------;

dlong_add   proc    near
	mov	ax,[di+6]	    ; add (dlong)[DI] to (dlong)[SI]
	add	[si+6],ax	    ; a byte at a time.
	mov	ax,[di+4]
	adc	[si+4],ax
	mov	ax,[di+2]
	adc	[si+2],ax
	mov	ax,[di]
	adc	[si],ax
	ret
dlong_add   endp

;--------------------------Public-Routine-------------------------------;
; dlong_ladd
;
; add (long)[di] to (dlong)[si]
;
; Entry: DI => long to add
;	 SI => dlong to add
;
; Returns: SI => dlong sum
;
; Error Returns: None.
;
; Registers Destroyed: AX, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; dlong_ladd
; {
;   // add (long)[DI] to (dlong)[SI].
;
;   (dlong)[SI] += (long)[DI];
; }
;-----------------------------------------------------------------------;

dlong_ladd  proc    near
	mov	ax,[di] 	    ; add (long)[DI] to (dlong)[SI].
	add	[si+6],ax
	mov	ax,[di+2]
	adc	[si+4],ax
	adc	word ptr [si+2],0
	adc	word ptr [si],0
	ret
dlong_ladd  endp

;--------------------------Public-Routine-------------------------------;
; dlong_sub
;
; subtract (dlong)[di] from (dlong)[si]
;
; Entry: DI => dlong to subtract
;	 SI => dlong to subtract from
;
; Returns: SI => result.
;
; Error Returns: None.
;
; Registers Destroyed: AX, flags.
;
; Registers Preserved: None.
;
; Calls: None
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; dlong_sub
; {
;   // subtract (dlong)[DI] from (dlong)[SI] //
;
;   (dlong)[SI] -= (dlong)[DI];
; }
;-----------------------------------------------------------------------;

dlong_sub   proc    near
	mov	ax,[di+6]	    ; subtract (dlong)[DI] from
	sub	[si+6],ax	    ; (dlong)[SI] a byte at a time.
	mov	ax,[di+4]
	sbb	[si+4],ax
	mov	ax,[di+2]
	sbb	[si+2],ax
	mov	ax,[di]
	sbb	[si],ax
	ret
dlong_sub   endp

; subtract (long)[di] from (dlong)[si]
;--------------------------Public-Routine-------------------------------;
; dlong_lsub
;
; subtract (long)[di] from (dlong)[si]
;
; Entry: DI => long to subtract.
;	 SI => dlong to subtract from.
;
; Returns: SI => dlong result.
;
; Error Returns: None.
;
; Registers Destroyed: AX, flags.
;
; Registers Preserved: None
;
; Calls: None.
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; dlong_lsub
; {
;   // subtract (long)[DI] from (dlong)[SI] //
;
;   (dlong)[SI] -= (long)[DI];
; }
;-----------------------------------------------------------------------;

dlong_lsub  proc    near
	mov	ax,[di] 	    ; subtract (long)[DI] from
	sub	[si+6],ax	    ; (dlong)[SI] a byte at a time.
	mov	ax,[di+2]
	sbb	[si+4],ax
	sbb	word ptr [si+2],0
	sbb	word ptr [si],0
	ret
dlong_lsub  endp

;--------------------------Public-Routine-------------------------------;
; dlong_neg
;
; negate [SI].
;
; Entry: SI => dlong to be negated.
;
; Returns: SI => negated dlong.
;
; Error Returns: None.
;
; Registers Destroyed: None.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; dlong_neg
; {
;   // negate the (dlong)[SI] //
;
;   (dword)[SI] *= -1;
; }
;-----------------------------------------------------------------------;

dlong_neg   proc    near
	neg	word ptr [si+6]     ; negate the (dword)[SI] a
	jc	not4		    ; byte at a time.
	neg	word ptr [si+4]
	jc	not2
	neg	word ptr [si+2]
	jc	not0
	neg	word ptr [si]
	ret
lbl not4
	not	word ptr [si+4]
lbl not2
	not	word ptr [si+2]
lbl not0
	not	word ptr [si]
	ret
dlong_neg   endp

;--------------------------Public-Routine-------------------------------;
; dlong_shr
;
; shift right [SI].
;
; Entry: SI => dlong to be shifted right.
;
; Returns: SI = right shifted dlong.
;
; Error Returns: None.
;
; Registers Destroyed: None.
;
; Registers Preserved: None.
;
; Calls: None
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; dlong_shr
; {
;   // shift right each byte of (dlong)[SI] //
;
;   (dlong)[SI] >>=;
; }
;-----------------------------------------------------------------------;

dlong_shr   proc    near
	shr	word ptr [si],1
	rcr	word ptr [si+2],1
	rcr	word ptr [si+4],1
	rcr	word ptr [si+6],1
	ret
dlong_shr   endp

;--------------------------Public-Routine-------------------------------;
; dlong_cpy
;
; copy (dlong)[DI] to (dlong)[SI].
;
; Entry: DI => dlong to copy
;	 SI => dlong to copy to
;
; Returns: SI => newly copied dlong
;
; Error Returns: None.
;
; Registers Destroyed: AX, flags.
;
; Registers Preserved: None.
;
; Calls: None
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; dlong_cpy
; {
;   // copy each byte of (dlong)[DI] to (dlong)[SI] //
;
;   (dlong)[SI] = (dlong)[DI];
; }
;-----------------------------------------------------------------------;

dlong_cpy   proc    near
	mov	ax,[di] 	; copy each byte of (dlong)[DI] to
	mov	[si],ax 	; (dlong)[SI].
	mov	ax,[di+2]
	mov	[si+2],ax
	mov	ax,[di+4]
	mov	[si+4],ax
	mov	ax,[di+6]
	mov	[si+6],ax
	ret
dlong_cpy   endp

;--------------------------Public-Routine-------------------------------;
; dlong_mov
;
; move DX:AX to [SI].
;
; Entry: DX:AX = long to be moved
;	 SI => dlong to move DX:AX into
;
; Returns: SI => newly moved into dlong.
;
; Error Returns: None.
;
; Registers Destroyed: None.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Mon 19-Jan-1987 10:31:36	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

;----------------------------Pseudo-Code--------------------------------;
; dlong_mov
; {
;   (dlong)[SI] = (dlong)DX:AX;     // move DX:AX into [SI] //
; }
;-----------------------------------------------------------------------;

dlong_mov   proc    near
	mov	word ptr [si],0     ; move DX:AX into [SI].
	mov	word ptr [si+2],0
	mov	[si+4],dx
	mov	[si+6],ax
	ret
dlong_mov   endp

sEnd	nres
end
