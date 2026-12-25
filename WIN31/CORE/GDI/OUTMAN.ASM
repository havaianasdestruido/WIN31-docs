	Title	GDI Output Manager
	page	,132

;----------------------------Module-Header------------------------------;
; Module Name: outman.asm
;
; Brief Description: GDI Output Manager.
;
; Routines:
; short FAR PASCAL PolyLineGutsAlt (HDC hDC, LPPOINT lpPoints, INTEGER count);
; short FAR PASCAL PolyLineGuts	   (HDC hDC, LPPOINT lpPoints, INTEGER count);
; short FAR PASCAL PolyLineGutsBody(HDC hDC, LPPOINT lpPoints, INTEGER count);
; DWORD FAR PASCAL AltMoveTo	   (HDC hDC, short x, short y);
; WORD (cx) NEAR   CheapClip	   (si, es:di, cx, dx)
; BOOL API	   ILineTo	   (HDC hDC, short x, short y);
; BOOL API	   IPolyline	   (HDC hDC, LPPOINT lpPoints, INTEGER count);
; DWORD API	   IMoveTo	   (HDC hDC, short x, short y);
;
; Created:
;
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; Polyline and line drawing routines.
;
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdixform.inc
	include gdiout.inc
	include gdiobj.inc
	include gditype.inc
	include gdipen.inc
	include gdirgn.inc
	include gdiinfo.inc
	include gdidc.inc
	include gdimeta.inc
	.list

	externFP CheckMetaFile
	externNP Clipline
	externFP farGDIGlobalAlloc
	externFP farLC2DC
	externFP GetPPen
	externFP GlobalLock
	externFP GlobalUnlock
	externFP GlobalFree
	externFP LVBUnion
	externFP SimOutput
	externNP Wideline

        externFP farLockTempBuffer
        externFP farUnlockTempBuffer

setlbl	OUTMAN				;pass the segment name to the label

DUD	equ	-3	    ; x1, x2, y1, y2 initial value

PtoLblock   struc
    x1		dw  0
    y1		dw  0
    x2		dw  0
    y2		dw  0
    lpOEMPen	dd  0
    lpOEMline	dd  0
    lpOEMDevice dd  0
PtoLblock   ends

createSeg _OUTMAN,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

styleTbl	label	byte
	db	11111111B		;Solid line
	db	11100111B		;Dashed
	db	10101010B		;Dotted
	db	11100100B		;Dash-dot
	db	11101010B		;Dash-dot-dot
	db	00000000B		;No line
	db	11111111B		;InsideFrame

.errnz LS_SOLID
.errnz LS_DASHED-1
.errnz LS_DOTTED-2
.errnz LS_DOTDASHED-3
.errnz LS_DASHDOTDOT-4
.errnz LS_NOLINE-5
.errnz LS_INSIDEFRAME-6

;--------------------------Public-Routine-------------------------------;
;
; short FAR PASCAL PolyLineGutsAlt(HDC hDC, LPPOINT lpPoints, INTEGER count)
;
; Handles polyline generation. Does point transforming if necessary.
; Converts to wideline if necessary. Does clipping if necessary.
;
; Warnings:
;	1. the points have not been transformed or clipped.
;	2. no one but LineTo and Polyline should call this routine.
;	3. the rel/abs translation is done first since Wideline will only
;	   do the standard LC2DC transform.
;
; Effects:
;
; History:
;  Thu 12-Feb-1987 16:43:55	-by-	Kent Settle	    [kentse]
; Headers, comments and pseudo-code.
;-----------------------------------------------------------------------;

cProc	PolylineGutsAlt,<FAR,PUBLIC>

cBegin	nogen

	xor	cx,cx			;0 indicates points in screen
	jmpnext 			;   don't do transformation

cEnd	nogen

;--------------------------Public-Routine-------------------------------;
;
; short FAR PASCAL PolyLineGuts(HDC hDC, LPPOINT lpPoints, INTEGER count)
;
; Handles polyline generation. Does point transforming if necessary.
; Converts to wideline if necessary. Does clipping if necessary.
;
; Warnings:
;	1.the points have not been transformed or clipped.
;	2.no one but LineTo and Polyline should call this routine.
;	3.the rel/abs translation is done first since Wideline will only
;	  do the standard LC2DC transform.
;
; Effects:
;
; History:
;  Thu 12-Feb-1987 16:43:55	-by-	Kent Settle	    [kentse]
; Headers, comments and pseudo-code.
;-----------------------------------------------------------------------;

cProc	PolylineGuts,<FAR,PUBLIC>

cBegin	nogen

	mov	cl,1			;1 indicates points in logical
	jmpnext stop			;   do transformation
	errn$	PolylineGutsBody

cEnd	nogen

;--------------------------Public-Routine-------------------------------;
;
; short FAR PASCAL PolyLineGutsBody(HDC hDC, LPPOINT lpPoints, INTEGER count)
;
; Handles polyline generation. Does point transforming if necessary.
; Converts to wideline if necessary. Does clipping if necessary.
;
; Entry: CX = 0 if points in screen coordinates.
;	 CL = 1 if points in logical coordinates.
;	 everything else per parameters.
;
; Warnings:
;	1.the points have not been transformed or clipped.
;	2.no one but LineTo and Polyline should call this routine.
;	3.the rel/abs translation is done first since Wideline will only
;	  do the standard LC2DC transform.
;
; Effects:
;
; History:
;  12-Feb-1987 	-by-	Kent Settle	    [kentse]
;	Headers, comments and pseudo-code.
;-----------------------------------------------------------------------;

cProc	PolylineGutsBody,<FAR,PUBLIC>,<si,di>

	parmw	    hDC
	parmd	    lpPoints
	parmw	    count

	locald	    physColor
	locald	    logicalColor
	locald	    funcPixel
	localw	    style
	locald	    lpData
	localv	    clipRect,%(SIZE RECT)
	localv	    vector,%(SIZE PtoLblock)
        localw      pDC

cBegin
	mov	di,hDC
	LMHtoP	si,di			;SI = pDC
        mov     pDC,si
	mov	bx,hLPen[si]
	LMHtoP	bx			;BX = pLPen[pDC]
	mov	dx,ilPenOverhead.lopnStyle[bx]	;get logical pen style
	cmp	dx,MaxLineStyle
	jg	PolylineGuts5		;exit if invalid style
	cmp	dx,LS_NOLINE
	je	PolylineGuts5
	mov	style,dx		;get the style index out and save it

;set the logical pen color		;

	mov	dx,word ptr ilPenOverhead.lopnColor[bx]
	mov	OFF_logicalColor,dx
	mov	dx,word ptr ilPenOverhead.lopnColor+2[bx]
	mov	SEG_logicalColor,dx

; upon entering this procedure, CX was set to 0 if points in screen
; coordinates, CL = 1 if points in logical coordinates

	jcxz	AbsPoints		;skip transformation if already screen
	les	di,lpPoints		;ES:DI = lpPoints
	mov	cx,count		;CX = Count
	xor	bx,bx			;BX = 0 (Device coordinates)
	call	farLC2DC		;do the transformation

lbl AbsPoints
	test	DCFlags[si],PenDirty
	jz	PolylineGuts10		;jump if pen not dirty
	cCall	GetPPen,<hDC>		;get a new pen
	or	ax,ax
	jnz	PolylineGuts10		;jump if OK

lbl PolylineGuts5
	xor	ax,ax
	jmp	exitPolylineGuts10	;get out of here

lbl PolylineGuts10

;now transform the points since we must do that for all remaining routines

	mov	si,hRaoClip[si]		;get the region pointer

;initialize the cliprect to extreme values

	mov	ax,MAXINT
	mov	clipRect.left,ax	;clipRect.left = MAXINT
	mov	clipRect.top,ax		;clipRect.top = MAXINT
	inc	ax			;MININT = MAXINT + 1
	mov	clipRect.right,ax	;clipRect.right = MININT
	mov	clipRect.bottom,ax	;clipRect.bottom = MININT

	.errnz	MININT-MAXINT-1

;see if the clip region is simple

	mov	cx,count
	les	di,lpPoints		;ES:DI = lpPoints
	call	CheapClip		;see if we need to do clipping
	or	cx,cx
	js	jmpHappyPolylineGutsExit	;exit if region is empty

	mov	si,hDC
	LMHtoP	si			;SI = pDC

lbl PolylineGuts20
;we have all the pieces and info we need

	cmp	PenWidthX[si],1		;check if it's a wide line
	jle	NominalPen		;jump if not
	lea	dx,clipRect
	farptr	lpClipRect,ss,dx
					;convert to wideline and exit
	cCall	Wideline,<hDC,lpPoints,count,lpClipRect>
jmpHappyPolylineGutsExit:
	jmp	exitPolylineGuts10	;use return code of Wideline

lbl NominalPen
	mov	bx,pLDevice[si] 	;--> logical device
	mov	di,hRaoClip[si]		;get region handle ready to pass down
	stupds	,es			;es:RGNDATA
	LMHtoPES dx,di			;*dx = RaoClip region
	mov	di,pPDeviceBlock[si]	;--> physical device's GDIInfo
	mov	ax,PhysGDIInfo.dpLines[di]
	or	ax,ax			;get line capabilities
	jz	jzSimulatePolyline	;jump if we have to simulate polylines
	cmp	style,LS_SOLID
	jz	PolylineGuts23		;jump if solid line
	cmp	style,LS_INSIDEFRAME
	je	PolylineGuts23		;treat like a solid line
	test	ax,LC_STYLED		;can we do styled lines?
jzSimulatePolyline:
	jz	SimulatePolyline	;simulate them if not

lbl PolylineGuts23
	test	PhysGDIInfo.dpClip[di],CP_REGION
	jnz	PolylineGuts25		;jump if device output clips to regions
	push	ss
	pop	es			;ES = SS
	lea	dx,clipRect		;Set up the clip rect
	jcxz	PolylineGuts25		;jump if no clipping necessary
	dec	cx
	jnz	SimulatePolyline	;need to do region clipping

;only rectangle clipping to be done.  if the device can do it, let it

	test	PhysGDIInfo.dpClip[di],CP_RECTANGLE
	jz	SimulatePolyline	;we can't clip at all, simulate

;device can do the line we want, clipped to a single rectangle if needed

public PolylineGuts25
lbl PolylineGuts25
	push	di			;save the pDeviceBlock
	push	bx			;need to save this too
	lea	di,phDrwMode[si]	;set up pointers
	farptr	lpDrMod,ds,di
	farptr	lpClipRect,es,dx
	farptr	lpPen,ds,pPPen[si]
	xor	ax,ax
	farptr	lpBrush,ax,ax

lpPhysDevice	equ	lpPDevice[si]
		defd	lpPhysDevice

	cCall	OEMOutput[bx],<lpPhysDevice,OS_POLYLINE,count,lpPoints,lpPen,lpBrush,lpDrMod,lpClipRect>,DontUnderline
	pop	bx			;restore ptr
	pop	di			;restore pDeviceBlock
	cmp	ax,-1
	jz	SimulatePolyline	;need to simulate if device can't do
	jmp	exitPolylineGuts	;we be done

;
;how to get here:
;	1) device can't do the line by itself
;	2) line needs clipping and device can't clip
;	3) line needs REGION clipping and device can only clip rectangles
;		- we do this so device can use some of our region walking
;		  smarts instead of doing lots of little segments
;

lbl SimulatePolyline
	mov	cx,PhysGDIInfo.dpTechnology[di]
	jcxz	VectorSupport		;jump if device is vector plotter
	.errnz	DT_PLOTTER
	lea	cx,physColor
	farptr	lpColor,ss,cx
	cCall	OEMColorInf[bx],<lpPhysDevice,logicalColor,lpColor>,no
	mov	bx,pLDevice[si]		;pointer to logical device
	mov	dx,[bx].OEMPixel.off
	mov	OFF_funcPixel,dx
	mov	dx,[bx].OEMPixel.sel
	mov	SEG_funcPixel,dx
	mov	OFF_lpData,0
	mov	SEG_lpData,0
	jmps	PolylineGuts30

lbl VectorSupport
	lea	di,Vector
	push	ss
	pop	es			;ES:DI => Vector
	mov	ax,DUD			;set x1,y1,x2,y2 to DUD initially
	stosw
	stosw
	stosw
	stosw
	mov	ax,pPPen[si]		;store location of physical pen
	stosw
	mov	ax,ds
	stosw
	mov	ax,word ptr OEMOutput[bx]	;Get The address of the pixel routine
	stosw
	mov	ax,word ptr OEMOutput+2[bx]
	stosw
	mov	ax,word ptr lpPDevice[si]	;store the pDevice
	stosw
	mov	ax,word ptr lpPDevice+2[si]
	stosw
	sub	di,SIZE PtoLblock
	mov	OFF_lpData,di
	mov	SEG_lpData,ss		;lpData => Vector
	mov	OFF_funcPixel,OFFSET PixToLine
	mov	SEG_funcPixel,SEG PixToLine

lbl PolylineGuts30
	mov	bx,style
	mov	cl,styleTbl[bx]		;get the style

;go do the clipping

	cCall	ClipLine,<si,lpPoints,count,physColor,cx,funcPixel,lpData>

lbl exitPolylineGuts

clipleft    equ     clipRect.left	;shorter names defining the clip rect
	    defw    clipleft
cliptop     equ     clipRect.top
	    defw    cliptop
clipright   equ     clipRect.right
	    defw    clipright
clipbottom  equ     clipRect.bottom
	    defw    clipbottom

;     cCall   LVBUnion,<si,clipleft,cliptop,clipright,clipbottom>

lbl HappyPolylineGutsExit
	mov	ax,1			;successful return!

lbl exitPolylineGuts10

cEnd

;--------------------------Public-Routine-------------------------------;
;
; WORD (cx) NEAR CheapClip (si, es:di, cx, dx)
;
; Called by PolylineGutsBody to see what kind of clipping if any is needed
;
; Entry:    *si = hRaoClip
;	    *es:di = lpPoints
;	    cx = count
;	    dx = clip info from the info block
;
; Returns:  cx = -1 if region is empty
;	       =  0 if we don't need to simulate
;	       =  1 if we need rect clipping
;	       =  2 if we need region clipping
;
; Error Returns: None
;
; Registers Destroyed:	AX,BX,DX,DI,SI,ES,flags
;
; Registers Preserved:	DS
;
; Calls: None
;
; History:
;  Thu 12-Feb-1987 17:00:46	-by-	Kent Settle	    [kentse]
; Added headers, pseudo-code and comments
;-----------------------------------------------------------------------;
	Public	CheapClip
CheapClip   proc    near
	push	ds			;Save ds:dgroup
        push    si			;Save hRaoClip
	xchg	si,di			;es:si = lpPoints
	push	es
	pop	ds			;ds:si = lpPoints
	lodsw				;First point defines initial clipRect
	mov	clipRect.left,ax
	mov	clipRect.right,ax
	lodsw
	mov	clipRect.top,ax
	mov	clipRect.bottom,ax
	jmps	cc40			;Jump to bottom of loop

;Calculate the clipping rectangle

lbl nextpoint
	lodsw				;get next x coordinate
	cmp	ax,clipRect.left	;is it < left side of clipRect?
	jge	cc10			;jump if not
	mov	clipRect.left,ax	;else, set left side to new coordinate
	jmps	cc20			;can't also be bigger than right

cc10:	cmp	ax,clipRect.right	;is new x coordinate > right side?
	jle	cc20			;jump if not
	mov	clipRect.right,ax	;else, set right side to new coordinate

cc20:	lodsw				;get next y coordinate
	cmp	ax,clipRect.top		;is it < top of clipRect?
	jge	cc30			;jump if not
	mov	clipRect.top,ax		;else, set top to new coordinate
	jmps	cc40			;can't also be bigger than bottom

cc30:	cmp	ax,clipRect.bottom	;is new y coordinate > bottom?
	jle	cc40			;jump if not
	mov	clipRect.bottom,ax	;else, set bottom to new coordinate
cc40:	loop	nextpoint		;else we check the next point


;Compensate for wide lines in clipping rectangle

	dsEQdgp
	assumes	ds,data
	mov	bx,pDC
	mov	ax,[bx].PenWidthX
	inc	ax
	shr	ax,1
	sub	ax,[bx].PenWidthX
	add	clipRect.left,ax
	add	clipRect.top,ax
	sub	clipRect.right,ax
	sub	clipRect.bottom,ax

;Compensate for excluding bottom right.  Make sure not to overflow

	cmp	clipRect.bottom, 07FFFh
	je	cc41
	inc	clipRect.bottom
cc41:	cmp	clipRect.right, 07FFFh
	je	cc42
	inc	clipRect.right
cc42:	test	globalDCFlags[bx],LVBEnable+BoundsEnable
	jz	cc43
        push    dx			;do union here
        push    es
        cCall   LVBUnion,<bx,clipleft,cliptop,clipright,clipbottom>
        pop     es
        pop     dx			;Recover clip info
lbl cc43

;Now we have the cliprect calculated so we want to see if it fits
;in the Regions bounding box.	We will now intersect the region
;bounding box and the rectangle we have just calculated

        xchg    di,si			;es:di = lpPoints
        pop     si			;si = hRaoClip
	stupds				;ds:RGNDATA
	LMHtoP	si			;*si = RaoClip region
	lea	si,[si].rgnSize		;*si = region size
	lodsw
	cmp	ax,RECTRGNSIZE		;Is the region a simple rectangle?
	mov	cx,2			;Default region clipping needed
	jg	cc46			;It's needed, nothing cheap
	mov	cx,-1			;Default null region
	jl	cc46			;It is
	lodsw				;ax = region scan count
	.errnz	rgnSCnt-rgnSize-2
	or	ax,ax			;Rectangle. Any intervals in scan?
	jnz	cc47			;Yes, cheap clip OK
cc46:	pop	ds			;Either null or not cheap clip
	ret				;Return with cx = -1 (null) or 2

cc47:	inc	cx			;cx = 0

lbl cc49				;DS:SI --> rgnMaxScan of region
	lodsw				;move past the max scan count
	.errnz	rgnMaxScan-rgnSCnt-2
	.errnz	rgnBBox-rgnMaxScan-2

	lodsw				;ax = rgnBBox.left
	cmp	ax,clipRect.left	;is it > left side of clipRect?
	jle	cc50			;jump if not
	mov	clipRect.left,ax	;change left side of clipRect
	inc	cx			;make CX non-zero

cc50:	lodsw				;ax = rgnBBox.top
	cmp	ax,clipRect.top		;is it > top of clipRect?
	jle	cc60			;jump if not
	mov	clipRect.top,ax		;else, change top of clipRect
	inc	cx			;make CX non-zero

cc60:	lodsw				;ax = rgnBBox.right
	cmp	ax,clipRect.right	;is it < right side of clipRect?
	jge	cc70			;jump if not
	mov	clipRect.right,ax	;else, change right side of clipRect
	inc	cx			;make CX non-zero

cc70:	lodsw				;ax = rgnBBox.bottom
	cmp	ax,clipRect.bottom	;is it < bottom of clipRect?
	jge	cc80			;jump if not
	mov	clipRect.bottom,ax	;else, change bottom of clipRect
	inc	cx			;make CX non-zero

cc80:	pop	ds			;ds:dgroup
	mov	ax,clipRect.bottom	;Is resulting rectangle empty ?
	sub	ax,clipRect.top
	jle	Empty			;jump if empty
	mov	bx,clipRect.right
	sub	bx,clipRect.left	;bx = width of rectangle
	jg	ClippingNeeded		;continue on if positive width

lbl Empty				;Resulting rectangle is empty
	mov	cx,-1			;return -1 (region empty)
jmpNoClippingNeeded:
	jmp	NoClippingNeeded


lbl ClippingNeeded
;if the original clipRect was not changed, then no clipping is needed

	jcxz	jmpNoClippingNeeded	;so just return

;OK now we're going to do a special case for lines which are
;	1.two points
;	2.horizontial or vertical
;	3.are solid if the first point must be clipped
;	4.line is NOT a wideline

	mov	cx,1			;rect clipping here so CX = 1
	cmp	count,2
	jnz	NoClippingNeeded	;this only works if there are 2 points
	mov	bx,pDC
	cmp	[bx].PenWidthX,1
	jg	NoClippingNeeded	;widelines don't jive with this hack
	mov	ax,style		;get the style index out and save it
	or	ax,ax
	jnz	NoClippingNeeded	;this hack only works if style is solid

	.errnz	LS_SOLID
	dec	cx			;assume success in 2 point clipping
					;ie. (cx = 0)
	les	di,lpPoints		;ES:DI = lpPoints
	mov	ax,es:left[di]
	mov	bx,es:right[di]
	mov	dx,es:top[di]		;see if its a horizontial line
	cmp	dx,es:bottom[di]
	jnz	TryVert 		;if not see if its vertical

;we have a horizontal line

	cmp	ax,bx			;get the smaller in AX
	jle	bbb
	xchg	ax,bx
;****************************************************************************
	inc	ax			;increment the coordinates to take care
	inc	bx			;of the last pel problem
;****************************************************************************
	mov	es:left[di],ax		;put the smaller in left side
	mov	es:right[di],bx		;put the larger in right side

lbl bbb
	mov	dx,clipRect.right
	cmp	bx,dx			;see if lpPoints.right > clipRect.right
	jle	TryLeft 		;jump if not
	mov	es:right[di],dx		;clip second point first

lbl TryLeft
	cmp	ax,clipRect.left	;see if lpPoints.left < clipRect.left
	jge	NoClippingNeeded	;jump if not
	mov	dx,clipRect.left
	mov	es:left[di],dx		;lpPoints.left = clipRect.left
	jmps	NoClippingNeeded	;go draw the line

lbl TryVert
	cmp	ax,bx			;see if it is vertical
	jnz	CantClip		;if no we'll just have to simulate
	mov	bx,es:bottom[di]	;it wasn't horizontial so
	cmp	dx,bx			;get the smaller in DX
	jl	ccc
	xchg	dx,bx
	inc	dx			;Increment coordinates to take care
	inc	bx			; of last-pel problem
	mov	es:top[di],dx		;Put smaller into lpPoints.top
	mov	es:bottom[di],bx	;Put larger into lpPoints.bottom

lbl ccc
	cmp	bx,clipRect.bottom	;lpPoints.bottom > clipRect.bottom ?
	jle	TryTop			;No
	mov	ax,clipRect.bottom
	mov	es:bottom[di],ax	;Clip second point first

lbl TryTop
	cmp	dx,clipRect.top		;lpPoints.top < clipRect.top ?
	jge	NoClippingNeeded	;jump if not
	mov	ax,clipRect.top
	mov	es:top[di],ax		;clip first point

lbl NoClippingNeeded
	ret

CheapClip   endp

lbl CantClip
	mov	cx,1			;return 1 (we need rect clipping)
	jmps	NoClippingNeeded

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL PixToLine(param1,param2)
; LPSTR lpData;
; short x,y;
; DWORD LineColor;
; LPSTR lpDrawMode;
;
; This procedure has something to do with eliminating points that are
; close enough together to cause problems with vector plotting
; devices.
;
; Warnings: I do not think this code is used anywhere anymore.
;
; Effects:
;
; History:
;  Thu 12-Feb-1987 17:00:46	-by-	Kent Settle	    [kentse]
; Added headers, pseudo-code and comments.
;-----------------------------------------------------------------------;

cProc	PixToLine,<FAR,PUBLIC,LOADDS>,<si,di,ds>

	parmD	lpData
	parmW	x
	parmW	y
	parmD	LineColor
	parmD	lpDrawMode

	localV	clip,%(SIZE RECT)

cBegin	PixToLine

	lds	si,lpData	    ; bogus data segment means return.
	mov	ax,ds
	or	ax,ax
	jne	PixToLine10
	jmp	exitPtoL

PixToLine10:
	mov	ax,SEG_LineColor    ; get gap color.
	or	ax,ax
	je	PixToLine20	    ; continue on if zero.
	jmp	farNess 	    ; gap color = 1 is same as dud.

PixToLine20:
; check to see if the new y coordinate is adjacent to y2.

	mov	ax,y
	mov	bx,y2[si]
	sub	ax,bx		    ; AX = y - y2.
	inc	ax		    ; make sure they are within 1 of each other.
	jl	farNess 	    ; jump to farNess if not.
	cmp	ax,2
	jg	farNess

; we get here if y is close enough.  now go see if the new x
; coordinate is adjacent to x2.

	mov	ax,x
	mov	bx,x2[si]
	sub	ax,bx		    ; AX = x - x2.
	inc	ax		    ; make sure they are within 1 of each other.
	jl	farNess 	    ; jump to farNess if not.
	cmp	ax,2
	jg	farNess
	jmps	p2pn		    ; jump if x and y are both close enough.

farNess:
; we get here if either x or y coordinate of the new point was not adjacent
; the the corresponding x2 and y2 values.

	mov	ax,x1[si]
	cmp	ax,DUD
	jz	p1pn		    ; if P1 = DUD then jump.

	mov	ax,x1[si]	    ; clip.left = min(x1,x2).
	mov	bx,x2[si]	    ; clip.right = max(x1,x2) + 1.
	cmp	ax,bx
	jg	a1
	mov	clip.left,ax
	inc	bx
	mov	clip.right,bx
	jmp	short a2

a1:	mov	clip.left,bx
	inc	ax
	mov	clip.right,ax

a2:	mov	ax,y1[si]	    ; clip.top = min(y1,y2).
	mov	bx,y2[si]	    ; clip.bottom = max(y1,y2) + 1.
	cmp	ax,bx
	jg	a3
	mov	clip.top,ax
	inc	bx
	mov	clip.bottom,bx
	jmp	short a4

a3:	mov	clip.top,bx
	inc	ax
	mov	clip.bottom,ax

a4:	lea	ax,clip 	    ; set up pointers for call.
	les	bx,lpOEMPen[si]

	farptr	lpPts,ds,si
	farptr	lpClip,ss,ax
	farptr	Pen,es,bx
	farptr	lpPDev,

lpPDeve 	equ	lpOEMDevice[si]
		defd	lpPDeve

	cCall	lpOEMline[si],<lpPDeve,OS_POLYLINE,2,lpPts,Pen,Pen,lpDrawMode,lpClip>,NOUNDERLINE

p1pn:	mov	ax,x		    ; P1 = Pn.
	mov	x1[si],ax
	mov	ax,y
	mov	y1[si],ax

p2pn:	mov	ax,x		    ; P2 = Pn.
	mov	x2[si],ax
	mov	ax,y
	mov	y2[si],ax

exitPtoL:

cend

;--------------------------Public-Routine-------------------------------;
;
; BOOL API ILineTo(HDC hDC, short x, short y)
;
; Given coordinates for a new point draw a line from the current
; position to the new point. The new point then takes over as the
; current position
;
; Entry: per parameters
;
; Returns: AX = 0 if error
;	   AX != 0 if OK
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 12-Feb-1987 17:39:36	-by-	Kent Settle	    [kentse]
;	Added headers,pseudo-code and comments
;-----------------------------------------------------------------------;

cProc	ILineTo,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC
	parmw	x
	parmw	y

	localv	points,%((SIZE PTTYPE)*2)
cBegin
	GDIRequestSem
	mov	    di,hDC
	Valid?	di,exitLineTo,OBJ_DC,OBJ_METAFILE
	TAltMetaFile?	di,METALINETO,exitLineTo
	VNotify? di,bx

; if we have drawn to a MetaFile, simply save the new coordinates and exit.

	cmp	byte ptr ilObjType[bx], low(OBJ_METADC)
	jne	LineTo_NotMetaFile

; update the current coordinate and exit.

	mov	dx,x			;update values
	mov	LCurPosX[bx],dx
	mov	dx,y
	mov	LCurPosY[bx],dx
	jmps	exitLineTo

LineTo_NotMetaFile:

	mov	si,bx			;*ds:si = DC
	mov	ax,ss			;move current position into points
	mov	es,ax			;ES = SS
	lea	di,points		;ES:DI => points
	add	si,LCurPosX		;DS:SI => current position
	cld
	movsw
	movsw				;move into points

;move given new position into points

	mov	ax,x
	stosw
	mov	ax,y
	stosw
	lea	di,points		;ES:DI => back at points
	mov	cx,2			;two points in points

;set the new current position

	sub	si,(LCurPosX+(SIZE PTTYPE))
	mov	ax,x
	mov	LCurPosX[si],ax
	mov	ax,y
	mov	LCurPosY[si],ax
	regptr	lpXfPoints,ss,di	;pointer to points

;go draw the line

	cCall	PolylineGuts,<hDC, lpXfPoints, cx>

lbl exitLineTo

; We will force ax to be 1 (successful return). This API cannot fail once
; it has made past the validation layer.

	mov	ax,1
	GDIClearSem

cEnd

;--------------------------Public-Routine-------------------------------;
;
; BOOL API IPolyline(HDC hDC, LPPOINT lpPoints, INTEGER count)
;
; Draws the polyline given a pointer to a buffer containing the
; points and the number of points
;
; Entry: per parameters
;
; Returns:  AX = 0 if error
;	    AX = 1 if OK
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 12-Feb-1987 17:39:36	-by-	Kent Settle	    [kentse]
; Added headers,pseudo-code and comments
;  Thursday 12-October-1989 15:37   -by-   Ron Gery [rong]
; Made memory allocation for >40 point be GLOBAL
;-----------------------------------------------------------------------;

cProc	IPolyline,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC
	parmd	lpPoints	    ;pointer to points
	parmw	count		    ;number of points

	localv	points,%((SIZE PTTYPE)*40)
	localw	hPoints

cBegin
	GDIRequestSem
	Valid?	hDC,errPolyLine,OBJ_DC,OBJ_METAFILE
	TMetaFile? hDC,METAPOLYLINE,exitPolyLine
	VNotify? hDC,bx
	mov	cx,count
	cmp	cx,2
	jl	errPolyline		;return error if less than 2 points
	cmp	cx,40
	jg	GetSpaceForPoints	;need more space if > 40 points
	mov	ax,ss			;points will go to the stack
	mov	es,ax
	lea	di,points		;set up points as destination
	xor	ax,ax
	mov	hPoints,ax		;hPoints = 0 -> no space was allocated
	jmp	CopyPoints		;go copy the points

; Note: We are now making use of the discardable buffer code to
; avoid allocating/freeing a temporary buffer everytime Polyline
; is executed.  There is one global copy of the buffer and if the
; buffer is in use DX:AX = 0:TBUFERR_INUSE.  This is not expected to
; occur because no other call path within Polyline makes use of the
; buffer. [kensy]
lbl GetSpaceForPoints
	shl	cx,1
	shl	cx,1			;convert to point pointer
	jc	errPolyline		;don't allow too many points
	xor	dx,dx
	farptr	dwSize,dx,cx
        cCall   farLockTempBuffer,<TBUF_POINTS,dwSize> ; allocate temp buffer
	or	dx,dx
	jz	errPolyline		;return error if allocation failed
	mov	hPoints,dx		;indicate that we did allocation
	mov	di,ax
	mov	es,dx			;ES:DI --> points
	mov	cx,count		;set number of points to copy;

lbl CopyPoints
	push	di			;save from copying points for conversion
	mov	bx,ds			;save the data segment
	lds	si,lpPoints		;DS:SI => lpPoints
	mov	dx,cx			;save count
	shl	cx,1			;convert to point pointer
	rep	movsw			;copy the points
	mov	ds,bx			;restore the data segment
	pop	di			;--> start of point block
	regptr	lpXformedPoints,es,di
	cCall	PolylineGuts,<hDC, lpXformedPoints, dx>

lbl ReturnSpace
	push	ax			;remember return
	mov	di,hPoints
	or	di,di
	je	SpaceReturned		;we're done if no allocation
        cCall   farUnlockTempBuffer,<TBUF_POINTS>

lbl SpaceReturned
	pop	ax			;return success/failure

lbl exitPolyline
	GDIClearSem

cEnd

lbl errPolyline
	xor	ax,ax			;return failure
	jmp	exitPolyline

;--------------------------Public-Routine-------------------------------;
;
; DWORD API IMoveTo(HDC hDC, short x, short y)
;
; The given (X,Y) coordinate is set as the current position
; Lines are about the only things that use current position
;
; Return: AX = old x
;	  DX = old y
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments
;-----------------------------------------------------------------------;

cProc	IMoveTo,<FAR,PUBLIC,LOADDS>

	parmw	hDC
	parmw	x
	parmw	y

cBegin	MoveTo

	GDIRequestSem
	Valid?	hDC,exitMoveTo,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? hDC,METAMOVETO,exitMoveTo
	VNotify? hDC,bx

	mov	ax,x			;Exchange values
	mov	dx,y
	xchg	LCurPosX[bx],ax
	xchg	LCurPosY[bx],dx

lbl exitMoveTo
	GDIClearSem

cEnd

;--------------------------Public-Routine-------------------------------;
;
; DWORD FAR PASCAL AltMoveTo(HDC hDC, short x, short y)
;
; The given (X,Y) coordinate is set as the current position
; Lines are about the only things that use current position
; The metafile check isn't made for this entry point
;
; Return: AX = old x
;	  DX = old y
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; 	Added headers and comments
;-----------------------------------------------------------------------;

cProc	AltMoveTo,<FAR,PUBLIC>

	parmw	hDC
	parmw	x
	parmw	y

cBegin	AltMoveTo

	Valid?	hDC,exitAltMoveTo,OBJ_DC,OBJ_METAFILE
	mov	ax,x			;Exchange values
	mov	dx,y
	xchg	LCurPosX[bx],ax
	xchg	LCurPosY[bx],dx

exitAltMoveTo:
cEnd	AltMoveTo

sEnd

end
