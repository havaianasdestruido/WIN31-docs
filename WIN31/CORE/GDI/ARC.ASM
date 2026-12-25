	Title	Arc

;----------------------------Module-Header------------------------------;
; Module Name: arc.asm
;
; Arc drawing routines
; 
; BOOL API	IArc	  (HDC hDC, short X1, short Y1, short X2, short Y2,
;				    short X3, short Y3, short X4, short Y4);
; BOOL API	IChord	  (HDC hDC, short X1, short Y1, short X2, short Y2,
;				    short X3, short Y3, short X4, short Y4);
; HRGN API      CreateEllipticRgn (short X1, short Y1, short X2, short Y2);
; HRGN API	ICreateEllipticRgnIndirect(LPRECT lpRect);
; HRGN API	ICreatePolygonRgn  (LPPOINT lpRgnPoints, short RgnCount,
;				    short nPolyFillMode);
; HRGN API	ICreatePolyPolygonRgn(LPPOINT lpRgnPoints, short RgnCount,
;				    short nPolyFillMode)
; HRGN API      CreateRoundRectRgn(short X1, short Y1, short X2, short Y2,
;			            short X3, short Y3);
; BOOL API	IEllipse  (HDC hDC, short X1, short Y1, short X2, short Y2);
; BOOL API	IPie	  (HDC hDC, short X1, short Y1, short X2, short Y2,
;				    short X3, short Y3, short X4, short Y4);
; BOOL API	IRoundRect(HDC hDC, short X1, short Y1, short X2, short Y2,
;				    short X3, short Y3);
; int NEAR	DrawArc	  (HDC hDC, short X1, short Y1, short X2, short Y2,
;				    short X3, short Y3, short X4, short Y4,
;				    BOOL ArcFlags,   WORD OutputStyle,
;				    WORD CurveCount, WORD CurveBit);
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; History:
;
; August 1, 1991 -by- Murray Sargent III
;	Removed include gdirgn.inc, added prototypes, etc.
;	Note: IArc, IChord, IPie, IEllipse, and IRoundRect all push new
;	sets of variables on the stack and call DrawArc.  Since most of
;	these parameters are already on the stack, they could push only
;	the new ones needed and then call DrawArc.  Care is needed
;	to clean up the stack before returning to user, i.e., cBegin, etc.,
;	may be the hard way to do this.
;
;-----------------------------------------------------------------------;

	.xlist
	%out	Arc
	page	,132

	include cmacros.inc
	include gdimacro.inc
	include gdixform.inc
	include gdiout.inc
	include gdiobj.inc
	include gditype.inc
	include gdipen.inc
	include gdibrush.inc
	include gdiinfo.inc
	include gdidc.inc
	include gdimeta.inc
	include gdisim.inc
	.286p
	.list

	ExternFP CheckMetaFile
	ExternFP ClipTest
	ExternFP CreateRectRgn
	ExternFP farGDIGlobalAlloc
	ExternFP farLPtoSP
	ExternFP GetPPen
	ExternFP GlobalFree
	ExternFP GlobalLock
	ExternFP GlobalUnlock
	ExternFP InternalArcDDA
	ExternFP PolylineGutsAlt
	ExternFP PolygonGuts
	ExternFP PolygonGuts2
	ExternFP RectangleAlt
	ExternFP Rectangle
	ExternFP SimOutput
	ExternFP WideArc

createSeg _ARCDDA,nres,byte,public,CODE
sBegin	nres
assumes cs,nres

;*************************Begin*Proc*Header*****************************\
;
; BOOL API IArc(HDC hDC, short X1, short Y1, short X2, short Y2,
;			short X3, short Y3, short X4, short Y4 )
; {
;     DrawArc(hDC,X1,Y1,X2,Y2,X3,Y3,X4,Y4,
;	      ARC_ARC,OS_ARC,5,CC_PIE);
; }
;
; SDK function that draws an arc.  The arc is defined to lie on the ellipse
; lying in the specified bounding box.  The arc starts and ends where the
; lines from the center to the start and end points intersect the ellipse.
;
; Linkage:
;
; Arguments:	hDC		- device context handle
;		X1, Y1, X2, Y2	- bounding box for ellipse
;		X3, Y3		- start point
;		X4, Y4		- end point
;
; Returns: status - TRUE if arc is drawn
;
; Error Returns: FALSE if unable to draw arc
;
; Side Effects: draws arc on screen
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning:
;
; Calls: DrawArc
;
; History: 
;
; Wed 19-Apr-1989 08:29:10a  -by- Amit Chatterjee [amitc]
; A NULL pointer added in the parameter list of PolygonGuts and PolygonGuts2
; to indicate that the call is for a normal Polygon and not for a PolyPolygon
;
; Comment block added by Ken Shirriff [t-kens] August 1988
;
;*************************End*Proc*Header*******************************/

cProc	IArc,<FAR,PUBLIC,LOADDS>,<si,di>
	parmW	hDC
	parmW	<X1, Y1, X2, Y2, X3, Y3, X4, Y4>

cBegin
	Valid?	    hDC,ArcEnd,OBJ_DC,OBJ_METAFILE
	TMetaFile?   hDC,METAARC,ArcEnd

;	ARC_ARC
;	ARC_CHORD	;this line for testing
;	OS_ARC		;output style
;	5		;count
;	CC_PIE		;curve capability bit

	Arg	<hDC, X1, Y1, X2, Y2, X3, Y3, X4, Y4, ARC_ARC>
	Arg	<OS_ARC, 5, CC_PIE>
	cCall	DrawArc

ArcEnd:
cEnd

;*************************Begin*Proc*Header*****************************\
;
; BOOL API IChord(HDC hDC, short X1, short Y1, short X2, short Y2,
;			  short X3, short Y3, short X4, short Y4 )
; {
;     DrawArc(hDC,X1,Y1,X2,Y2,X3,Y3,X4,Y4,
;	      ARC_CHORD,OS_CHORD,5,CC_PIE);
; }
;
; Draws a chord.  The chord is an arc with the endpoints connected.
;
; Linkage:
;
; Arguments:	hDC		- device context handle
;		X1, Y1, X2, Y2	- bounding box for ellipse
;		X3, Y3		- start point
;		X4, Y4		- end point
;
; Returns: status - TRUE if chord is drawn
;
; Error Returns: FALSE if unable to draw chord
;
; Side Effects: draws chord on screen
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning:
;
; Calls: DrawArc
;
; History: Comment block added by Ken Shirriff [t-kens] August 1988
;
;*************************End*Proc*Header*******************************/

cProc	IChord,<FAR,PUBLIC,LOADDS>,<si,di>

	parmW	hDC
	parmW	<X1, Y1, X2, Y2, X3, Y3, X4, Y4>

cBegin

	Valid?	    hDC,ChordEnd,OBJ_DC,OBJ_METAFILE
	TMetaFile?   hDC,METACHORD,ChordEnd

;	ARC_CHORD
;	OS_CHORD		;output style
;	5			;count
;	CC_PIE		;curve capability bit

	Arg	<hDC, X1, Y1, X2, Y2, X3, Y3, X4, Y4, ARC_CHORD>
	Arg	<OS_CHORD, 5, CC_PIE>
	cCall	DrawArc

ChordEnd:
cEnd

;*************************Begin*Proc*Header*****************************\
;
; BOOL API IPie(HDC hDC, short X1, short Y1, short X2, short Y2,
;			short X3, short Y3, short X4, short Y4 )
; {
;     DrawArc(hDC,X1,Y1,X2,Y2,X3,Y3,X4,Y4,
;	      ARC_PIE,OS_PIE,5,CC_PIE);
; }

; Draws a pie.  The chord is an arc with lines from the endpoints to the
;   center.
;
; Linkage:
;
; Arguments:	hDC		- device context handle
;		X1, Y1, X2, Y2	- bounding box for ellipse
;		X3, Y3		- start point
;		X4, Y4		- end point
;
; Returns: status - TRUE if pie is drawn
;
; Error Returns: FALSE if unable to draw pie
;
; Side Effects: draws pie
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning:
;
; Calls: DrawArc
;
; History: Comment block added by Ken Shirriff [t-kens] August 1988
;
;*************************End*Proc*Header*******************************/

cProc	IPie,<FAR,PUBLIC,LOADDS>,<si,di>

	parmW	hDC
	parmW	<X1, Y1, X2, Y2, X3, Y3, X4, Y4>

cBegin

	Valid?	    hDC,PieEnd,OBJ_DC,OBJ_METAFILE
	TMetaFile?   hDC,METAPIE,PieEnd

;	ARC_PIE
;	OS_PIE		;output style
;	5		;count
;	CC_PIE		;curve capability bit

	Arg	<hDC, X1, Y1, X2, Y2, X3, Y3, X4, Y4, ARC_PIE>
	Arg	<OS_PIE, 5, CC_PIE>
	cCall	DrawArc

PieEnd:
cEnd

;*************************Begin*Proc*Header*****************************\
;
; BOOL API IEllipse(HDC hDC, short X1, short Y1, short X2, short Y2 )
; {
;    Call DrawArc(hDC,X1,Y1,X2,Y2,0,0,0,0,
;		  ARC_ELLIPSE,OS_ELLIPSE,2,CC_ELLIPSES);
; }
;
; Draws an ellipse.  The ellipse is specified via a bounding box.
;
; Linkage:
;
; Arguments:	hDC		- device context handle
;		X1, Y1, X2, Y2	- bounding box for ellipse
;
; Returns: status - TRUE if ellipse is drawn
;
; Error Returns: FALSE if unable to draw ellipse
;
; Side Effects: draws ellipse
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning:
;
; Calls: DrawArc
;
; History: Comment block added by Ken Shirriff [t-kens] August 1988
;
;*************************End*Proc*Header*******************************/

cProc	IEllipse,<FAR,PUBLIC,LOADDS>,<si,di>

	parmW	hDC
	parmW	<X1, Y1, X2, Y2>

cBegin

	Valid?	    hDC,EllipseEnd,OBJ_DC,OBJ_METAFILE
	TMetaFile?   hDC,METAELLIPSE,EllipseEnd

	xor	ax,ax

;	ARC_ELLIPSE
;	OS_ELLIPSE		;output style
;	2			;count
;	CC_ELLIPSES		;curve capability bit

	Arg	<hDC, X1, Y1, X2, Y2, ax, ax, ax, ax, ARC_ELLIPSE>
	Arg	<OS_ELLIPSE, 2, CC_ELLIPSES>
	cCall	DrawArc

EllipseEnd:
cEnd

;*************************Begin*Proc*Header*****************************\
;
; BOOL API IRoundRect(HDC hDC, short X1, short Y1, short X2, short Y2,
;			       short X3, short Y3)
; {
;   if (!X3 || !Y3) Rectangle(hDC,X1,Y1,X2,Y2);
;   else	    DrawArc(hDC,X1,Y1,X2,Y2,X3,Y3,0,0,
;			    ARC_ROUNDRECT,OS_ROUNDRECT,3,CC_ROUNDRECT);
; }
;
; Draws a rectangle with rounded corners.  The corners are quarters of
; an ellipse.
;
; Linkage:
;
; Arguments:	hDC		- device context handle
;		X1, Y1, X2, Y2	- dimensions of rectangle
;		X3, Y3		- size of ellipse for corners
;
; Returns: status - TRUE if rounded rectangle is drawn
;
; Error Returns: FALSE if unable to draw rounded rectangle
;
; Side Effects: draws rounded rectangle
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning:
;
; Calls: DrawArc
;
; History: Comment block added by Ken Shirriff [t-kens] August 1988
;
;*************************End*Proc*Header*******************************/

cProc	IRoundRect,<FAR,PUBLIC,LOADDS>,<si,di>

	parmW	hDC
	parmW	<X1, Y1, X2, Y2, X3, Y3>

cBegin
	Valid?	    hDC,ExitRoundRect,OBJ_DC,OBJ_METAFILE
	TMetaFile?   hDC,METAROUNDRECT,ExitRoundRect

	xor	ax,ax
	cmp	ax,X3			;is ellipse non-existent?
	je	RegularRect		;  yes ==> we have a regular rectangle
	cmp	ax,Y3
	je	RegularRect	   

;	ARC_ROUNDRECT	;  no ==> do rounded rectangle
;	OS_ROUNDRECT 	;output style
;	3		;count
;	CC_ROUNDRECT 	;curve capability bit

	Arg	<hDC, X1, Y1, X2, Y2, X3, Y3, ax, ax, ARC_ROUNDRECT>
	Arg	<OS_ROUNDRECT, 3, CC_ROUNDRECT>
	cCall	DrawArc
	jmp	ExitRoundRect

RegularRect:
	cCall	Rectangle,<hDC, X1, Y1, X2, Y2>

ExitRoundRect:
cEnd

;*************************Begin*Proc*Header*****************************\
;
; HRGN API CreateRoundRectRgn(short X1, short Y1, short X2, short Y2,
;			       short X3, short Y3)
; {
;   if (!X3 || !Y3) CreateRectRgn(X1,Y1,X2,Y2);
;   else	    DrawArc(hDC,X1,Y1,X2,Y2,X3,Y3,0,0,
;			    ARC_ROUNDRECT|ARC_REGION,0,0,0);
; }
;
; Create a region shaped as a rectangle with rounded corners.
; an ellipse.
;
; Linkage:
;
; Arguments:	X1, Y1, X2, Y2	- dimensions of rectangle
;		X3, Y3		- size of ellipse for corners
;
; Returns: hRgn - handle to region
;
; Error Returns: NULL if unable to create region
;
; Side Effects:
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning:
;
; Calls: DrawArc
;
; History: Created by Ken Shirriff [t-kens] August 1988
;
;*************************End*Proc*Header*******************************/

cProc   CreateRoundRectRgn,<FAR,PUBLIC,LOADDS>,<si,di>
	parmW	<X1, Y1, X2, Y2, X3, Y3>

cBegin
	xor	ax,ax
	cmp	ax,X3			;is ellipse non-existent?
	je	RegularRectRgn		;  yes ==> we have a regular rectangle
	cmp	ax,Y3
	je	RegularRectRgn		

;	(ARC_ROUNDRECT OR ARC_REGION);  no ==> do rounded rectangle

	Arg	<ax, X1, Y1, X2, Y2, X3, Y3, ax, ax, ARC_ROUNDRECT+ARC_REGION>
	Arg	<ax, ax, ax>
	cCall	DrawArc
	jmp	ExitRoundRectRgn

RegularRectRgn:
	cCall	CreateRectRgn,<X1, Y1, X2, Y2>

ExitRoundRectRgn:
cEnd

;*************************Begin*Proc*Header*****************************\
;
; HRGN API CreateEllipticRgn(short X1, short Y1, short X2, short Y2)
; {
;     DrawArc(hDC,X1,Y1,X2,Y2,0,0,0,0,
;	      ARC_ELLIPSE|ARC_REGION,0,0,0);
; }
;
; Create a region shaped as an ellipse.
;
; Linkage:
;
; Arguments:	X1, Y1, X2, Y2	- dimensions of ellipse
;
; Returns: hRgn - handle to region
;
; Error Returns: NULL if unable to create region
;
; Side Effects:
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning:
;
; Calls: DrawArc
;
; History: Comment block added by Ken Shirriff [t-kens] August 1988
;
;*************************End*Proc*Header*******************************/

cProc   CreateEllipticRgn,<FAR,PUBLIC,LOADDS>,<si,di>

        parmW   <X1, Y1, X2, Y2>
cBegin
        xor     ax,ax

;       (ARC_ELLIPSE OR ARC_REGION)

        Arg     <ax, X1, Y1, X2, Y2, ax, ax, ax, ax, ARC_ELLIPSE+ARC_REGION, ax, ax, ax>
        cCall   DrawArc
cEnd


;*************************Begin*Proc*Header*****************************\
;
; HRGN API ICreateEllipticRgnIndirect(LPRECT lpRect)
; {
;     DrawArc(hDC,lpRect->left,lpRect->top,lpRect->right,lpRect->bottom,
;	      0,0,0,0,ARC_ELLIPSE|ARC_REGION,0,0,0);
; }
;
; Create a region shaped as an ellipse.  The routine is passed a pointer
; to the bounding rectangle.
;
; Linkage:
;
; Arguments:	lpRect		- pointer to rectangle
;
; Returns: hRgn - handle to region
;
; Error Returns: NULL if unable to create region
;
; Side Effects:
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning:
;
; Calls: DrawArc
;
; History: Comment block added by Ken Shirriff [t-kens] August 1988
;
;*************************End*Proc*Header*******************************/

cProc	ICreateEllipticRgnIndirect,<FAR,PUBLIC,LOADDS>,<si,di>
        parmD   lpRect

cBegin
        xor     ax,ax
        les     si,lpRect
        Arg     <ax>
        Arg     <es:left[si], es:top[si], es:right[si], es:bottom[si]>
        Arg     <ax, ax, ax, ax, ARC_ELLIPSE+ARC_REGION, ax, ax, ax>
        cCall   DrawArc
cEnd

;*************************Begin*Proc*Header*****************************\
;
; HRGN API ICreatePolygonRgn(LPPOINT lpRgnPoints, short RgnCount,
;			     short nPolyFillMode)
; {
;     PolygonGuts(0,lpRgnPoints,(LPINT) NULL, nCount, nPolyFillMode);
; }
;
; Create a region shaped as an polygon.
;
; Linkage:
;
; Arguments:	lpRgnPoints	- points to an array of (x,y) coordinates
;		nCount		- number of points in array
;		nPolyFillMode	- ALTERNATE or WINDING
;
; Returns: hRgn - handle to region
;
; Error Returns: NULL if unable to create region
;
; Side Effects:
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning:
;
; Calls: PolygonGuts
;
; History: Comment block added by Ken Shirriff [t-kens] August 1988
;
;*************************End*Proc*Header*******************************/

cProc	ICreatePolygonRgn,<FAR,PUBLIC,LOADDS>,<si,di>

        parmD   lpRgnPoints
        parmW   RgnCount
        parmW   RgnMode

cBegin
        xor     ax,ax
        Arg     <ax, lpRgnPoints,ax,ax,RgnCount, RgnMode>
        cCall   PolygonGuts

cEnd

;--------------------------Public-Routine-------------------------------;
;
; HRGN API ICreatePolyPolygonRgn(LPPOINT lpRgnPoints, short RgnCount,
;			     short nPolyFillMode)
; {
;     PolygonGuts(0,lpPoints,lpNumPoints,PolyCount,nPolyFillMode);
; }
;
; Create a region based on a polypolygon.
;
; Entry: 	
;
; Returns: 	
;		AX = handle to a region
;
; Error Returns: 
;		AX = 0
;
; Calls: 
;
; History:
;-----------------------------------------------------------------------;

cProc	ICreatePolyPolygonRgn,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmD	lpPoints
	ParmD	lpNumPoints
	ParmW	PolyCount
	ParmW	nPolyFillMode

cBegin
	xor	ax,ax
	cCall   PolygonGuts,<ax,lpPoints,lpNumPoints,PolyCount,nPolyFillMode>
cEnd

;*************************Begin*Proc*Header*****************************\
;
; int NEAR DrawArc(HDC hDC, short X1, short Y1, short X2, short Y2,
;			    short X3, short Y3, short X4, short Y4,
;			    BOOL ArcFlags,   WORD OutputStyle,
;			    WORD CurveCount, WORD CurveBit);
;
; Does the work for the curve drawing functions
;
; Linkage: *** InternalArcDDA depends on the stack frame of DrawArc!!! ***
;
; Arguments:	hDC		- device context handle
;		X1, Y1, X2, Y2, X3, Y3, X4, Y4	-	points
;		ArcFlags	- what we're doing
;		OutputStyle	- style to pass to OEM output
;		CurveCount	- point count for OEM output
;		CurveBit	- curve capability bit to check
;
; Returns: handle or status
;
; Error Returns: NULL if error
;
; Side Effects:
;
; Registers preserved: si, di, ds
;
; Registers destroyed: ax, bx, cx, dx ,es
;
; Warning:
;
; Calls:
;
; History: Comment block added by Ken Shirriff [t-kens] August 1988
;
;*************************End*Proc*Header*******************************/

cProc	DrawArc,<NEAR,PUBLIC>,<si,di>

	parmW	hDC
	parmW	<X1, Y1, X2, Y2, X3, Y3, X4, Y4>
	parmW	ArcFlags
	parmW	OutputStyle		;output style to pass to oem output
	parmW	CurveCount		;point count to pass to oem output
	parmW	CurveBit		;curve capability bit to check with

	localW	hPoints
	localW	Status
	localD	Buf
	localV	p,%(SIZE ARCPOINTS)
	localV	OutBuf,%(24)

cBegin
	xor	ax,ax
	cmp	hDC,ax
	je	DrawArc10
	VNotify? hDC,bx
DrawArc10:

	mov	Status,ax
	mov	hPoints,ax

	mov	ax,X1			;transform the points
	mov	p.XX1,ax
	mov	bx,Y1
	mov	p.YY1,bx
	mov	cx,X2
	mov	p.XX2,cx
	mov	cx,Y2
	mov	p.YY2,cx
	mov	cx,X3
	mov	p.XX3,cx		; save X3, Y3  t-kens
	mov	dx,Y3
	mov	p.YY3,dx

        test    ArcFlags,ARC_REGION     ;If we are creating a region, then
        jz      @F
        jmp     DrawArc40               ; don't transform the points.
@@:
	test	ArcFlags,ARC_ROUNDRECT	;If this is a roundrect, then we have
	jz	DrawArc30		; to take the absolute value of the
	or	cx,cx			; X3 and Y3 extents, and add them
	jge	DrawArc15		; to an actual point so that they
	neg	cx			; will get transformed properly.

DrawArc15:

	;Larryf: 04/08/87
	; Ensure that X3 falls within the rect even if coordinates are flipped
	cmp ax,X2			;LARRYF
	jb DrawArc15a			;LARRYF
	neg cx				;LARRYF negate abs(X3) if X1,X2 flipped
DrawArc15a:				;LARRYF

	add	cx,ax			;add X1
	or	dx,dx
	jge	DrawArc20
	neg	dx

DrawArc20:

	;Larryf: 04/08/87
	; Ensure that Y3 falls within the rect even if coordinates are flipped
	cmp bx,Y2			;LARRYF
	jb DrawArc20a			;LARRYF
	neg dx				;LARRYF negate abs(Y3) if Y1,Y2 flipped
DrawArc20a:				;LARRYF

	add	dx,bx			;add Y1

DrawArc30:
	mov	p.XX3,cx
	mov	p.YY3,dx
	mov	ax,X4
	mov	p.XX4,ax
	mov	ax,Y4
	mov	p.YY4,ax
	mov	bx,4
	lea	di,p.XX1
	FarPtr	lpPoints,ss,di
	cCall	farLPtoSP,<hDC, lpPoints, bx>

;--------------------------------------------------------------------
; [kensy] The Arc and Pie APIs take starting and ending points for
; the section of the ellipse to use.  By definition if the points
; are equal the entire ellipse is drawn and in the case of the pie
; a line segment from the center to the endpoint.  The equality test
; was applied to the device coordinates which can result in a full
; ellipse being drawn when non-equal logical coordinates get mapped
; to equal physical coordinates.
;
; To fix the problem first check for ARC_ARC or ARC_PIE, then check
; for equality of the device points.  If both tests pass compute a
; vector for the starting point and the ending point (in logical
; coordinates) and take the cross product.  This generates a normal 
; vector with the sign telling us the direction of rotation:
;
;       V1 x V2     direction (S->E)            action
;       -------     ----------------  -------------------------
;         < 0       clockwise           draw full ellipse
;          0        colinear            draw line segment (PIE) 
;                                          or nothing (ARC)
;         > 0       counterclockwise    draw line segment (PIE)
;                                          or nothing (ARC)
;--------------------------------------------------------------------

        test    ArcFlags,(ARC_ARC+ARC_PIE)      ; see above comment
        jz      DrawArc40

        mov     ax,p.XX3                   ; test for equality of points
        sub     ax,p.XX4                   
        mov     bx,p.YY3
        sub     bx,p.YY4
        or      ax,bx
        jnz     DrawArc40

        mov     ax,X1                   ; compute midpoint of bounding box
        add     ax,X2
        sar     ax,1
        mov     bx,Y1
        add     bx,Y2
        sar     bx,1                    ; midpoint is (AX,BX)

        mov     si,X3                   ; compute vector to start point
        sub     si,ax
        mov     di,Y3
        sub     di,bx                   ; (si,di) is start vector

        mov     cx,Y4                   ; compute vector to end point
        sub     cx,bx
        mov     bx,X4
        sub     bx,ax                   ; (bx,cx) is end vector

        mov     ax,si                   ; compute cross-product in 32bit math
        imul    cx                      ; cross-product = si*cx - bx*di
        xchg    ax,bx
        mov     si,dx                   ; si:bx = si*cx, ax = bx
        imul    di                      ; dx:ax = bx*di
        sub     bx,ax                   
        sbb     si,dx                   ; si:bx = cross-product

        jle     DrawArc40               ; if cross-product <= 0 then
                                        ;    go ahead and draw full circle

        or      ArcFlags,ARC_LINEONLY   ; remember we hit special case

        test    ArcFlags,ARC_PIE        ; user requested small slice so that
                                        ; means draw nothing if an arc
        jnz     DrawArc40               ; we've hit the degenerate line case

        jmp     ArcExit                 ; get out since it's an arc

DrawArc40:
	mov	ax,p.XX1		;swap the X's if necessary
	mov	cx,p.XX2
	cmp	ax,cx
	jle	Swap10
	xchg	ax,cx

Swap10:
	mov	bx,p.YY1		;swap the Y's if necessary
	mov	dx,p.YY2
	cmp	bx,dx
	jle	Swap20
	xchg	bx,dx

Swap20:
	test	ArcFlags,ARC_OFFSET	;if we are doing mac-style output,
	jnz	DrawArc47		; then we subtract one from the
	dec	cx			; lower right of the shape
	dec	dx

DrawArc45:
	cmp	ax,cx			;check whether it was a null shape
	jle	DrawArc46
	jmp	ArcExit

DrawArc46:
	cmp	bx,dx
	jle	DrawArc47
	jmp	ArcExit

DrawArc47:
	mov	X1,ax
	mov	Y1,bx
	mov	X2,cx
	mov	Y2,dx

	mov	si,p.XX4		;don't swap the endpoints
	mov	X4,si
	mov	si,p.YY4
	mov	Y4,si
	mov	si,p.XX3
	mov	di,p.YY3
	test	ArcFlags,ARC_ROUNDRECT	;if roundrect, then we have to subtract
	jz	DrawArc60		; back out the point we added in before
					; the transform
	test	ArcFlags,ARC_REGION	;skip transform if region - t-kens
	jnz	RealArcWidth
	sub	si,p.XX1
	jns	DrawArc48		; SatoN	[Bug fix history]
	neg	si			; SatoN	 X3 and Y3 should be absolute
DrawArc48:				; SatoN  value.
	sub	di,p.YY1		
	jns	DrawArc49		; SatoN
	neg	di			; SatoN
DrawArc49:				; SatoN

	cmp	si,0			;if there is no ellipse height, 
	jne	RealArcHeight		;  just do regular rectangle.
	jmp	ArcRegRect		;  (ugly structure is for long jump)
RealArcHeight:
	cmp	di,0			;do same check for ellipse width
	jne	RealArcWidth
	jmp	ArcRegRect

RealArcWidth:
	sub	cx,ax
	cmp	si,cx			;make sure X3 <= X2 - X1
	jle	DrawArc50
	mov	si,cx

DrawArc50:
	sub	dx,bx
	cmp	di,dx			;make sure Y3 <= Y2 - Y1
	jle	DrawArc60
	mov	di,dx

DrawArc60:
	mov	X3,si
	mov	Y3,di

        test    ArcFlags,ARC_REGION     ;If we are creating a region, don't
        jnz     DrawArc65               ; call the oem for output.
	call	OEMCurve		;see if the oem can do the curve
	jcxz	DrawArc65		;no, so simulate it
	mov	Status,cx		;yes, save result
	jmp	ArcExit 		;and exit

DrawArc65:
	mov	ax,X1
	mov	bx,Y1
	mov	cx,X2
	mov	dx,Y2
	mov	si,X3
	mov	di,Y3
	test	ArcFlags,ARC_ROUNDRECT	;if roundrect then set up the new correct
	jz	DrawArc70		; values for X2, Y2, X3, and Y3
	add	si,ax			;new X2 = X1 + X3
	add	di,bx			;new Y2 = Y1 + Y3
	sub	cx,ax
	sub	cx,X3
	mov	X3,cx			;new X3 = X2 - X1 - X3
	sub	dx,bx
	sub	dx,Y3
	mov	Y3,dx			;new Y3 = Y2 - Y1 - Y3
	mov	X2,si
	mov	Y2,di
	mov	cx,si			;put X2 and Y2 into proper place for
	mov	dx,di			; upcoming code

DrawArc70:
        test    ArcFlags,ARC_REGION     ; creating a region?
	jz	not_region_pen_mess
	jmp	got_bounding_rect	;   yes.  don't mess with pen

not_region_pen_mess:
	mov	si,hDC
	LMHtoP	si
	mov	di, hLPen[si]		;DI: handle to logical pen structure
	LMHtoP	di			;DS:DI-->logical pen

	cmp	PenWidthX[si],1		; are we dealing with a wide pen?
	jle	nominal_width_arcs

	cmp	ilPenOverhead.lopnStyle[di],LS_NOLINE ;is pen style NULL?
	je	nominal_width_arcs	; NULL pens ain't wide

	test	ArcFlags,ARC_ROUNDRECT+ARC_ELLIPSE
	jz	nominal_width_arcs

        test    ArcFlags,ARC_REGION	; WideArc does not handle regions...
        jnz     nominal_width_arcs

	; if the device can do wide lines (but not wide arcs), then
	; we don't need to simulate everything.  we create the points
	; that define the arc and then the Polyline and Polygon code will
	; handle the rest fine.  basically, this means we can fall
	; through to the nominal line case.
	push	di			; don't lose value
	mov	di,pPDeviceBlock[si]	;physical device's GDIInfo
	test	PhysGDIInfo.dpLines[di],LC_WIDE
	pop	di			; restore pLPen
	jnz	nominal_width_arcs

	cCall	WideArc,<hDC, X1, Y1, X2, Y2, X3, Y3, X4, Y4, ArcFlags>
	mov	Status,ax
	jmp	ArcExit

public	nominal_width_arcs
nominal_width_arcs:
;!!!! note that this INSIDEFRAME simulation is not really 100% 
;!!!! correct for pies and chords, where the closure lines need
;!!!! to be adjusted as well (somehow)...
	cmp	[di].ilPenOverhead.lopnStyle, LS_INSIDEFRAME
	jne	got_bounding_rect
	mov	di, PenWidthX[si]	;get physical pen width
	mov	si, PenWidthY[si]
	shr	di, 1			;divide it by 2 (rounding DOWN)
	shr	si, 1
	add	ax, di			;shrink bounding rect
	add	bx, si
	sub	cx, di
	sub	dx, si
	add	X1, di
	add	Y1, si
	sub	X2, di
	sub	Y2, si

got_bounding_rect:
	;now ax=X1, bx=Y1, cx=X2, dx=Y2
	sub	cx,ax			;dx=X2-X1
	sub	dx,bx			;dy=Y2-Y1
	add	cx,dx			;dx+dy
	add	cx,32			;and add in slop factor
	mov	si,cx
	jcxz	DrawArc71
	shl	cx,1			;convert to bytes
	jc	DrawArc73		; more than 64K needed is a no-no

; 9/10/87 make room for the polySize element in the poly struct
	inc	cx			; make room for polySize
	.errnz	polySize
	.errnz	polyPoints-polySize-2
	shl	cx,1
	jc	DrawArc73		; more than 64K needed is a no-no

	xor	ax,ax
	farPtr	longword,ax,cx
	cCall	farGDIGlobalAlloc,<longword>

DrawArc71:
	jcxz	DrawArc73		;no space for the points
	mov	hPoints,ax		;save handle to points
	cCall	GlobalLock,<ax> 	;lock down points
	jcxz	DrawArc74		;lock failed

; 9/10/87 we want the points put in at polyPoints
	inc	ax
	inc	ax
	.errnz	polySize
	.errnz	polyPoints-polySize-2

	mov	SEG_Buf,dx		; remember the buffer address
	mov	OFF_Buf,ax

	farPtr	lpBuffer,dx,ax
	xor	di,di
	farPtr	lpNull,di,di
	Arg	<X1, Y1, X2, Y2, X3, Y3, X4, Y4>
	Arg	<lpBuffer, lpNull, si, ArcFlags>
	cCall	InternalArcDDA
	cmp	ax,si			;too many points?
        jg      Arc70

	or	ax,ax			;if zero is it a round rect
	jnz	DrawArc75
	test	ArcFlags,ARC_ROUNDRECT	;are we doing an RoundRect
        jz      Arc70

					;if we are then its OK to have
xpoint1 equ	p.XX1			;   zero points of arc, so we just
	defw	xpoint1 		;   call Rectangle
ypoint1 equ	p.YY1
	defw	ypoint1

xpoint2 equ	p.XX2
	defw	xpoint2
ypoint2 equ	p.YY2
	defw	ypoint2

ArcRegRect:
	cCall	RectangleAlt,<hDC, xpoint1, ypoint1, xpoint2, ypoint2>
	mov	Status,ax
	jmp	short	Arc70

DrawArc73:
	jmp	short Arc51		;alloc failed
DrawArc74:
	jmp	short Arc80		;lock failed

DrawArc75:
	cmp	ax,2			;too few points?
	jl	Arc70			;quit if so

	test	ArcFlags,ARC_ARC	;are we doing an arc?
	jz	ArcFill 		;no, go do a filled object
	cCall	PolylineGutsAlt,<hDC, Buf, ax>
	mov	Status,ax		;remember how it went
	jmp	short Arc70		;and quit

Arc51:
	jmp	short ArcExit

public ArcFill
ArcFill:
	mov	dx,ALTERNATE		; alternate mode polygon

	les	bx,Buf

	dec	bx
	dec	bx			; point to polySize element
	mov	es:[bx],ax		; fill in the polygon's size

	farptr	lpPolygon,es,bx
	.errnz	polySize
	.errnz	polyPoints-polySize-2
	xor	ax,ax			; need a null pointer
	cCall	PolygonGuts2,<hDC, lpPolygon,ax,ax,dx>
	mov	Status,ax		;remember how it went

Arc70:
	cmp	hPoints,0
	jz	ArcExit
	cCall	GlobalUnlock,<hPoints>

Arc80:
	cCall	GlobalFree,<hPoints>

ArcExit:
	mov	ax,Status

cEnd


;*************************Begin*Proc*Header*****************************\
;
; WORD NEAR OEMCurve();
;
; Draws a chord.  The chord is an arc with the endpoints connected.
;
; Linkage:
;
; Arguments:
;
; Returns: cx = status if OEM can draw curve
;
; Error Returns: cx = 0 if unable to draw curve
;
; Registers preserved:
;
; Registers destroyed:
;
; Warning:
;
; History: Comment block added by Murray Sargent III August 1, 1991
;
;*************************End*Proc*Header*******************************/

OEMCurve:
	farLockDataSegment

	mov	si,hDC
	LMHtoP	si			;pDC is in ds:si
	test	DCFlags[si],PenDirty
	jz	OEMCurve20
	cCall	GetPPen,<hDC>
	or	ax,ax
	jnz	OEMCurve20

OEMCurve10:
	xor	cx,cx			;can't realize pen
	jmp	OEMCurveExit

OEMCurve20:
	mov	dx,CurveBit		;initalize curve word
	mov	di,hLPen[si]		;get logical pen
	LMHtoP	di
	cmp	ilPenOverhead.lopnStyle[di],LS_NOLINE ;pen style is NULL
	jz	OEMCurve40		;yes
	cmp	PenWidthX[si],1 	;check if it's a wide pen
	jle	OEMCurve30		;no
	or	dx,CC_WIDE		;add wide border bit
	jmp	short OEMCurve40

OEMCurve30:
	cmp	ilPenOverhead.lopnStyle[di],LS_SOLID	;styled line?
	je	OEMCurve40		;no
	or	dx,CC_STYLED		;add styled border bit

OEMCurve40:
	mov	di,[si].hLBrush 	;get logical brush
	LMHtoP	di
	cmp	ilBrushOverhead.lbStyle[di],BS_HOLLOW	;hollow brush?
	je	OEMCurve45		;yes
	or	dx,CC_INTERIORS 	;no, add in interiors bit

OEMCurve45:
	mov	di,pPDeviceBlock[si]	;physical device's GDIInfo

	mov	CurveBit,dx		;save it
	test	dx,ARC_ELLIPSE		;doing an ellipse?
	jz	OEMCurve50
	test	PhysGDIInfo.dpCurves[di],CC_CIRCLES ;can device do circles?
	jz	OEMCurve50		;no, so don't even check if this is a circle
	mov	ax,X2
	sub	ax,X1			;dx
	mul	PhysGDIInfo.dpAspectX[di]   ;(dx)(AspectX)
	mov	bx,ax
	mov	cx,dx
	mov	ax,Y2
	sub	ax,Y1			;dy
	mul	PhysGDIInfo.dpAspectY[di]   ;(dy)(AspectY)
	cmp	ax,bx
	jne	OEMCurve50
	cmp	dx,cx
	jne	OEMCurve50
	mov	OutputStyle,OS_CIRCLE	;they are equal, so this is a circle
	and	CurveBit,(NOT CC_ELLIPSES)  ;clear the ellipse bit
;	or	CurveBit,CC_CIRCLES	;set the circle bit

OEMCurve50:
	mov	dx,CurveBit		;restore it
	mov	cx,dx			;save what we want
	and	dx,PhysGDIInfo.dpCurves[di] ;compare device's curve capabilities with what we want
	cmp	cx,dx			;can device do it?
	je	OEMCurve51		;yes
	xor	cx,cx			;no
	jmp	OEMCurveExit

OEMCurve51:
	;Now we know the device can do the shape, so we have
	;to check for clipping.

	mov	ax,PenWidthX[si]	;Get half the pen width in each direction
	shr	ax,1			; so that we can enlarge the bounding
	inc	ax			; box enough to account for the
	mov	cx,ax			; border size.

	mov	ax,PenWidthY[si]
	shr	ax,1
	inc	ax
	mov	dx,ax

	mov	ax,ss
	mov	es,ax
	lea	di,OutBuf		;output points

; we'll push the arguments to ClipTest without using cmacros so we can
; modify them as we push them

	push	si			;push the pointer to the DC

	mov	ax,X1			;move the left in the buffer
	stosw
	sub	ax,cx			;add the pen width and push it
	push	ax

	mov	ax,Y1			;move the top in the buffer
	stosw
	sub	ax,dx			;add the pen height and push it
	push	ax

	mov	ax,X2			;move the right in the buffer
	stosw
	add	ax,cx			;add the pen width and push it
	push	ax

	mov	ax,Y2			;move the bottom in the buffer
	stosw
	add	ax,dx			;add the pen height and push it
	push	ax

; if doing INSIDEFRAME stuff, we need to compensate for the driver's 
; not understanding this pen by adjusting the points accordingly
;
; we make ClipTest slightly inaccurate by not updating its info, but
; we don't want to change X1 and friends in case OEM fails.

	mov	bx, hLPen[si]		;BX: handle to logical pen structure
	LMHtoP	bx			;DS:BX-->logical pen
	cmp	[bx].ilPenOverhead.lopnStyle, LS_INSIDEFRAME
	jne	no_insideframe_compensation

	dec	cx			; CX = PenX/2
	dec	dx			; DX = PenY/2
	add	es:[di-8],cx		; move in upper left
	add	es:[di-6],dx
	sub	es:[di-4],cx		; move in lower right
	sub	es:[di-2],dx

no_insideframe_compensation:
	mov	ax,X3			;just shove this stuff in
	stosw				;   whether we need it or not
	mov	ax,Y3
	stosw
	mov	ax,X4
	stosw
	mov	ax,Y4
	stosw

	;??? should compute angles here to pass in if arc, chord, or pie
	xor	ax,ax
	stosw
	stosw

	Call	ClipTest
	test	ax,NOCLIPFLAG
	jnz	OEMCurve60

	;If we get here, it means there is a simple (rectangular) clip
	;region, and the object we are outputting goes outside of this
	;rectangle and needs to be clipped.  So at this point, we check
	;the clipping capabilities of the device.  If it can clip to a
	;rectangle, we call the oem to do the shape.  Otherwise we exit
	;and generate the object ourselves with ArcDDA and Polygon.

	mov	si,hDC
	LMHtoP	si			;get pDC back again
	mov	di,pPDeviceBlock[si]	;get pPDeviceBlock back again

	test	PhysGDIInfo.dpClip[di],CP_REGION
	jnz	OEMCurve60

	; ok.  if the device has rectangle clipping capabilities AND it
	; is NOT a plotter, then we use SimOutput.  if it is a plotter,
	; though, then we want to simulate to avoid ugly boundary lines
	; while walking the region

	test	PhysGDIInfo.dpClip[di],CP_RECTANGLE
	jnz	OEMCurveMaybeRectClip
jmpOEMCurve10:
	jmp	OEMCurve10		; we do full simulations

OEMCurveMaybeRectClip:
	cmp	PhysGDIInfo.dpTechnology[di],DT_PLOTTER
	je	jmpOEMCurve10		; if plotter, do full simulation

OEMCurve60:
	lea	cx,OutBuf
	xor	bx,bx

	farptr	lpOut,ss,cx
	farptr	lpClip,bx,bx

	; AX = ClipTest result
	cCall	SimOutput,<si, OutputStyle, CurveCount, lpOut, lpClip, ax>
	mov	cx,ax
	inc	cx
	jcxz	OEMCurveExit

	cmp	cx,1
	je	OEMCurveExit
	mov	cx,ax			;success

OEMCurveExit:
	farUnlockDataSegment
	ret

EmptyRegion:
	mov	cx,1
	jmp	OEMCurveExit

sEnd	nres

end
