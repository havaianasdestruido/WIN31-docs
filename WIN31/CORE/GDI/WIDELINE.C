/****************************Module*Header******************************\
*
* Module Name: wideline.c - nonresident
*
* Routines:
*
* BOOL NEAR PASCAL GetCap(DCTYPE *pDC, LPCAP_AND_LINE lpCap)
* WORD NEAR	   MessWithEllipse (LPPOINT lpPoly, WORD count)
* BOOL FAR	   WideArc(HDC hDC, INTEGER x1, INTEGER y1, INTEGER x2, INTEGER y2,
*	           INTEGER x3, INTEGER y3, INTEGER x4, INTEGER y4, BOOL ArcFlags)
* BOOL NEAR PASCAL Wideline (HDC hDC, LPPOINT lpPoints, INTEGER nCount,
*				LPRECT lprcClip)
* LONG API GDISeeGDIDo(WORD wMsg, WORD wParam, LONG lParam)
*
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* A general description of how the module is used goes here.
*
* Additional information such as restrictions, limitations, or special
* algorithms used if they are externally visible or effect proper use
* of the module.
*
* History:
*  July 29, 1991 - Murray Sargent III [v-murrs] deleted include gdirgn.inc
*	and cleaned up a bit
*
\***********************************************************************/

#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gditype.inc"
#include    "gdiinfo.inc"
#include    "gdiobj.inc"
#include    "gdixform.inc"
#include    "gdipfont.inc"
#include    "gdilfont.inc"
#include    "gdipen.inc"
#include    "gdibrush.inc"
#include    "gdibitm.inc"
#include    "gdidc.inc"
#include    "gdiout.inc"
#include    "gdipal.inc"
#include    "gdi.h"
#include    "gdimeta.inc"
#include    "gdisim.inc"

#define	    BELOWTHELINE     /* we are allocating some memory as nonshared */

#define PATCOPY 	    0x00F00021L /* dest = pattern		   */

// kernel flag for GlobalAlloc below line
#define	    MEMFLAG	0x2002   /* GMEM_DDESHARE || GMEM_MOVEABLE */

INTEGER FAR PASCAL	ClipTest(REGISTER DCTYPE *pDC, INTEGER x1, INTEGER y1,
						       INTEGER x2, INTEGER y2);
HANDLE FAR PASCAL	farGDIGlobalReAlloc(HANDLE, DWORD);
HANDLE FAR PASCAL	farGDIGlobalAlloc(DWORD);
DWORD FAR PASCAL	GetNearestColor(HANDLE, DWORD);
HANDLE FAR PASCAL	GlobalAlloc(WORD, DWORD);
short FAR		InternalArcDDA(INTEGER, INTEGER, INTEGER, INTEGER, 
				INTEGER, INTEGER, INTEGER, INTEGER, 
				LPPOINT, LPPOINT, INTEGER, BOOL);
WORD FAR PASCAL		IsColorPaletteBased(HDC, DWORD);
short NEAR		PolylineToPolygon(LPCAP_AND_LINE, LPPOINT, INTEGER,
				INTEGER);
BOOL FAR PASCAL		PolygonGuts2(HDC, LPPOLY,LPINT, BOOL);
INTEGER FAR PASCAL	SimOutput(REGISTER DCTYPE *pDC, REGISTER INTEGER Style,
			    INTEGER nCount, LPPOINT lpPoints, LPRECT lprcClip,
			    WORD ClipFlag);


static INTEGER	CEllipse[] = { 
	-9808,  -1951,	-8317,  -5556,	-5556,  -8317,	-1951,  -9808,
	 1951,	-9808,	 5556,	-8317,	 8317,	-5556,	 9808,	-1951,
	 9808,	 1951,	 8317,	 5556,	 5556,	 8317,	 1951,	 9808,
	-1951,	 9808,	-5556,	 8317,	-8317,	 5556,	-9808,	 1951 };

static INTEGER	CBox[] = { 
	-10000, -10000,	-10000,	-10000,	-10000,	-10000,	-10000,	-10000,
	 10000,	-10000,	 10000, -10000,	 10000,	-10000,	 10000,	-10000,
	 10000,	 10000,	 10000,	 10000,	 10000,	 10000,	 10000,	 10000,
	-10000,	 10000,	-10000,  10000,	-10000,	 10000,	-10000,	 10000 };


/**************************Public*Routine*******************************\
*
* BOOL NEAR PASCAL GetCap(DCTYPE *pDC, LPCAP_AND_LINE lpCap)
*
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Dec 30, 1986 by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
\***********************************************************************/

BOOL NEAR PASCAL GetCap(DCTYPE *pDC, LPCAP_AND_LINE lpCap)
{
    INTEGER i, PenX, PenY;

    PenX = MAX(pDC->PenWidthX, 1);
    PenY = MAX(pDC->PenWidthY, 1);

    if (PenX > 5) {
	for (i = 0; i < 32; i += 2) {
	    lpCap->cal_cap[i]	= MulDiv(CEllipse[i],	PenX, 20000);
	    lpCap->cal_cap[i+1] = MulDiv(CEllipse[i+1], PenY, 20000);
	}
	lpCap->cal_cap[0] = lpCap->cal_cap[30] = lpCap->cal_cap[14] - PenX;
	lpCap->cal_cap[7] = lpCap->cal_cap[9]  = lpCap->cal_cap[25] - PenY;
    }
    else {
	for (i = 8; i < 32; i += 2) {
	    lpCap->cal_cap[i]	= MulDiv(CBox[i],   PenX, 20000);
	    lpCap->cal_cap[i+1] = MulDiv(CBox[i+1], PenY, 20000);
	}
	lpCap->cal_cap[0]  = lpCap->cal_cap[2]  = lpCap->cal_cap[4]  =
	lpCap->cal_cap[6]  = lpCap->cal_cap[24] = lpCap->cal_cap[26] =
	lpCap->cal_cap[28] = lpCap->cal_cap[30] = lpCap->cal_cap[14] - PenX;

	lpCap->cal_cap[1]  = lpCap->cal_cap[3]  = lpCap->cal_cap[5]  =
	lpCap->cal_cap[7]  = lpCap->cal_cap[9]  = lpCap->cal_cap[11] =
	lpCap->cal_cap[13] = lpCap->cal_cap[15] = lpCap->cal_cap[25] - PenY;
    }
    return TRUE;
}


/**************************Public*Routine*******************************\
*
* BOOL NEAR PASCAL Wideline(HDC hDC, LPPOINT lpPoints, INTEGER nCount,
*				LPRECT lprcClip)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  
*  Apr 19, 1989 by Amit Chatterjee [amitc]
*	A NULL pointer has been added in the parameter list of PolyGonGuts2 to
*	indicate that the call is for a normal Polygon and not a PolyPolygon.
*
*  Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
*
*  Dec 30, 1986 2:00:00p by Paul Klingler [paulk]
*	Now passes a long pointer of type POLY to PolygonGuts2
\***********************************************************************/

BOOL NEAR PASCAL Wideline(HDC hDC, LPPOINT lpPoints, INTEGER nCount,
				LPRECT lprcClip)
{
    INTEGER	    i;
    HANDLE	    hCap, hPoly;
    HBRUSH hOldBrush=0, hBorderBrush=0;
    LPCAP_AND_LINE  lpCap;
    INTEGER	    PolyCount, OEMDidIt;
    LPPOLY	    lpPoly;
    LPPOINT	    lpPts;
    BOOL	    sts;
    WORD	    lineStyle, Flags;
    DCTYPE	    *pDC;
    GDIINFO	    *pGDIInfo;
    WORD	    PenStyle;
    DWORD	    PenColor;

    pDC = (DCTYPE * )LMHtoP(hDC);
    if (nCount < 2) return(TRUE);
    sts = OEMDidIt = FALSE;
    lineStyle = LC_WIDE;
    PenColor = ((ILPENBLK * )LMHtoP(pDC->hLPen))->ilPenOverhead.lopnColor;
    PenStyle = ((ILPENBLK * )LMHtoP(pDC->hLPen))->ilPenOverhead.lopnStyle;
    if ((PenStyle != LS_SOLID) && (PenStyle != LS_INSIDEFRAME))
	lineStyle = LC_WIDESTYLED;

/* !!! If brush creation/selection fails, what do we do? For now just fail
** !!! call. [kensy]
*/
    if (PenStyle == LS_INSIDEFRAME) {
	if (!(hBorderBrush=CreateSolidBrush(PenColor))) goto OUT3;
	if (!(hOldBrush=SelectObject(hDC, hBorderBrush))) goto OUT3;
    }

    pGDIInfo = (GDIINFO * )pDC->pPDeviceBlock;
    Flags = ClipTest(pDC, lprcClip->left   - pDC->PenWidthX,
			  lprcClip->top    - pDC->PenWidthY,
			  lprcClip->right  + pDC->PenWidthX,
			  lprcClip->bottom + pDC->PenWidthY);

/* the device can do it:
**	the device can do the proper style AND
**	(no clipping needed 
**	 OR device can do region clipping 
**	 OR device can do rect clipping and is not a plotter)
**			[why? plotters look terrible doing a RgnWalk]
*/
    if (((pGDIInfo->dpLines & lineStyle) == lineStyle) &&
	 ( (Flags & NOCLIPFLAG) || (pGDIInfo->dpClip & CP_REGION)
	    || ( (pGDIInfo->dpClip & CP_RECTANGLE) 
	          && (pGDIInfo->dpTechnology != DT_PLOTTER)))) {
	farLockDataSegment();
	OEMDidIt = SimOutput(pDC, OS_POLYLINE, nCount, lpPoints, (LPRECT)lprcClip, Flags);
	farUnlockDataSegment();
	sts = TRUE;
	OEMDidIt = (OEMDidIt == -1) ? FALSE : TRUE;
    }

    if (!OEMDidIt) {
#ifndef BELOWTHELINE				// the original code
	if (!(hCap = farGDIGlobalAlloc((unsigned)(sizeof(POINT)*nCount
					+ sizeof(INTEGER)*CAPSIZE))))
	    goto OUT3;
#else
	if (!(hCap = GlobalAlloc(MEMFLAG, (unsigned)(sizeof(POINT)*nCount
				 + sizeof(INTEGER)*CAPSIZE))))
	    goto OUT3;
#endif						// BELOWTHELINE

	lpCap = (LPCAP_AND_LINE)GDIGLOBALLOCK(hCap);
	GetCap(pDC, lpCap);			//  get the cap
	lpPts = (LPPOINT) lpCap->cal_line;	//  copy points to gdi space
	for (i = nCount; i--; lpPts[i] = lpPoints[i]) ;
	PolyCount = nCount * 3;

	//  allocate initial good case polygon memory
#ifndef BELOWTHELINE		// the original code
	if (!(hPoly = farGDIGlobalAlloc((unsigned)(sizeof(POLY)
				      + sizeof(POINT)*PolyCount*4))))
	     goto OUT2;
#else
	if (!(hPoly = GlobalAlloc(MEMFLAG, (unsigned)(sizeof(POLY)
				  + sizeof(POINT)*PolyCount*4))))
	     goto OUT2;
#endif				// BELOWTHELINE
    
	lpPoly = (LPPOLY)GDIGLOBALLOCK(hPoly);

	//  try to convert to polygon
	PolyCount = PolylineToPolygon(lpCap, (LPPOINT)lpPoly->polyPoints, nCount,
	    sizeof(POINT) * PolyCount * 4);

	if (PolyCount < 0) {
	    LOCALHANDLE hNewPoly;
	    //	we failed, so allocate new correct amount
	    GDIGLOBALUNLOCK(hPoly);
	    PolyCount = -PolyCount + 2;     /* make it positive */
	    if (!(hNewPoly = GlobalReAlloc(hPoly, (DWORD)(unsigned)(sizeof(POLY)
				+ sizeof(POINT) * PolyCount), GMEM_MOVEABLE)))
		goto OUT2;
            hPoly = hNewPoly;
	    lpPoly = (LPPOLY)GDIGLOBALLOCK(hPoly);
	    PolyCount = PolylineToPolygon(lpCap, (LPPOINT)lpPoly->polyPoints, nCount,
		 sizeof(POINT) * PolyCount);
            if (PolyCount < 0) goto OUT1;
	}

	//  send out through polygon routine
	lpPoly->polySize = PolyCount;
	PolygonGuts2(hDC, (LPPOLY)lpPoly,(LPINT) NULL, (WINDING | WDLINE));
	sts = TRUE;

	//  free everything

OUT1:	GDIGLOBALUNLOCK(hPoly);
	GlobalFree(hPoly);
OUT2:	GDIGLOBALUNLOCK(hCap);
	GlobalFree(hCap);
    }						// !OEMDidIt

OUT3:
    if (hOldBrush) SelectObject(hDC, hOldBrush);
    if (hBorderBrush) DeleteObject(hBorderBrush);
    return sts;
}

/**************************Public*Routine*******************************\
*
* WORD NEAR MessWithEllipse(LPPOINT lpPoly, WORD count)
*
* for LS_INSIDEFRAME, we really care that the filling of the border lines
* up with a nominal width of the same ellipse.  so we need to fake things
* so that the polygonal filling, with its exclusive lower left, fills 
* things to line up right.
*
* the main problem areas are the 6th and 7th octant of the ellipse.
*
* code assumes that the coordiantes start at the start of the 
* 1st octant and wind counterclockwise.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  11-December-1989 18:48   -by-   Ron Gery [rong]
*	Wrote it.  i know it's ugly and not-too-efficient.
*
\***********************************************************************/

WORD NEAR MessWithEllipse(LPPOINT lpPoly, WORD count)
{
    WORD i;
    WORD octant6, octant8;

    lpPoly[0].xcoord++;
    for (i=1; i<count; i++) {
        if (lpPoly[i].ycoord > lpPoly[i-1].ycoord)
	    break;
	lpPoly[i].xcoord++;
    }
    lpPoly[i-1].xcoord--;

    for (; i<count; i++)			// get to start of 5th octant
        if (lpPoly[i].xcoord > lpPoly[i-1].xcoord) break;

    for (i--; i < count; i++)			// get to start of 6th octant
        if (lpPoly[i].ycoord == lpPoly[i+1].ycoord) break;
    octant6 = i;
    octant8 = count - (octant6 - count/2);

    // add two points, one at start of 6th octant and one at end of 7th octant 
    count += 2;
    for (i=count-1; i > octant8; i--) {
        lpPoly[i].ycoord = lpPoly[i-2].ycoord;
        lpPoly[i].xcoord = lpPoly[i-2].xcoord;
    }
    for (i=octant8; i > octant6; i--) {
        lpPoly[i].ycoord = lpPoly[i-1].ycoord;
        lpPoly[i].xcoord = lpPoly[i-1].xcoord;
    }
    for (i=octant6+1; i < octant8; i++) {
    	// stop before going into 7th octant
        if (lpPoly[i].ycoord > lpPoly[i+1].ycoord)
	    break;
	lpPoly[i].ycoord++;
	lpPoly[i].xcoord++;
    }
    for (; i < count; i++)
	if (i < octant8) lpPoly[i].ycoord++;
	else lpPoly[i].xcoord++;

    return count;
}

/**************************Public*Routine*******************************\
*
* BOOL FAR WideArc(HDC hDC, INTEGER x1, INTEGER y1, INTEGER x2, INTEGER y2,
*	       INTEGER x3, INTEGER y3, INTEGER x4, INTEGER y4, BOOL ArcFlags)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
\***********************************************************************/

#define     ARC_ARC	    0x01
#define     ARC_CHORD	    0x02
#define     ARC_PIE	    0x04
#define     ARC_ELLIPSE     0x08
#define     ARC_ROUNDRECT   0x10
#define     ARC_OFFSET	    0x20
#define     ARC_SINGLE	    0x40
#define     ARC_REGION	    0x80

BOOL FAR WideArc(HDC hDC, INTEGER x1, INTEGER y1, INTEGER x2, INTEGER y2,
	     INTEGER x3, INTEGER y3, INTEGER x4, INTEGER y4, BOOL ArcFlags)
{
    DCTYPE  *pDC;
    DWORD PenColor;
    WORD PenStyle;
    INTEGER PenWidthX, PenWidthY;
    LOCALHANDLE hOldPen;
    LOCALHANDLE hOldBrush, hBorderBrush;
    BOOL status = 0;
    GLOBALHANDLE hPoints;
    LPPOLY lpPoints;
    LONG tempX, tempY;
    LONG size;
    INTEGER InsideCount;
    INTEGER OutsideCount;

    pDC = (DCTYPE *) LMHtoP(hDC);
    PenWidthX = pDC->PenWidthX;		    // get important info about pen
    PenWidthY = pDC->PenWidthY;
    PenColor = ((ILPENBLK *)(LMHtoP(pDC->hLPen)))->ilPenOverhead.lopnColor;
    PenStyle = ((ILPENBLK *)(LMHtoP(pDC->hLPen)))->ilPenOverhead.lopnStyle;

	// for rest of drawing, we want to have an invisible, nominal
	// width pen, since all we want is to fill polygons
    hOldPen = SelectObject(hDC, GetStockObject(NULL_PEN));

    // if asked to, line up pen so that it is wholly on inside of frame
    if (PenStyle == LS_INSIDEFRAME) {
	x1 += PenWidthX;
	y1 += PenWidthY;
	x2 -= PenWidthX;
	y2 -= PenWidthY;
    }
    else {	// Get offset for inside arc.  Note that we are rounding UP
	x1 += (PenWidthX + 1)/2;
	y1 += (PenWidthY + 1)/2;
	x2 -= PenWidthX/2;
	y2 -= PenWidthY/2;
    }

    /* round rect coordinates mean different things, so they 
    ** need to be adjusted slightly weirder.  (see arc.asm)
    **
    ** rrx1 = nx1;
    ** rrx2 = nx1 + nx3;
    ** rrx3 = nx2 - nx1 - nx3;
    **
    ** so, (tempX,tempY) will be original (X2,Y2) in device coordinates!
    */
    if (!(ArcFlags & ARC_ROUNDRECT)) {
	tempX = x2;
	tempY = y2;
    }
    else {
	tempX = x2 + x3;
	tempY = y2 + y3;
    }

    if ((INTEGER)tempX < x1 || (INTEGER)tempY < y1) {
	// There is no inside ellipse.  Result is fill outside ellipse w/ pen
	InsideCount = 0;
	// We need to make space for rest of deal
	if (!(hPoints = farGDIGlobalAlloc(1L))) goto EXIT;
    }
    else if (x2 < x1 || y2 < y1) {
        /* the bounding box for the inside ellipse forces it to be a 
         * rectangle so just generate that 
         */
        InsideCount = 5;

	if (!(hPoints = farGDIGlobalAlloc(InsideCount * sizeof(PTTYPE) + sizeof(WORD)))) goto EXIT;
	if (!(lpPoints = (LPPOLY) GlobalLock(hPoints))) goto FREE_EXIT;
        lpPoints->polySize = InsideCount;
        lpPoints->polyPoints[2].xcoord = lpPoints->polyPoints[3].xcoord = x1;
        lpPoints->polyPoints[0].ycoord = lpPoints->polyPoints[3].ycoord = 
                lpPoints->polyPoints[4].ycoord = y1;
        lpPoints->polyPoints[0].xcoord = lpPoints->polyPoints[1].xcoord = 
                lpPoints->polyPoints[4].xcoord = (INTEGER)tempX+1;
        lpPoints->polyPoints[1].ycoord = lpPoints->polyPoints[2].ycoord = (INTEGER)tempY+1;

        /* Fill in the interior rectangle with the selected brush */
	if (((ILBRUSHBLK *)LMHtoP(pDC->hLBrush))->ilBrushOverhead.lbStyle
			!= BS_HOLLOW) {
                SimpleBitBlt(hDC, x1, y1, (INTEGER)tempX-x1+1, (INTEGER)tempY-y1+1,
                        NULL, 0, 0, PATCOPY);
        }
    } 
    else {				// make space for inside ellipse
	size = (tempX - x1) + (tempY - y1) + 32;
        
        /* see if size will cause us to allocate > 64K */
        if ((size << 2)+2 > 65535l)
                goto EXIT;

	// Get appropriate number of bytes (+2 for size in POLY struct)
	if (!(hPoints = farGDIGlobalAlloc((size << 2) + 2))) goto EXIT;
	if (!(lpPoints = (LPPOLY) GlobalLock(hPoints))) goto FREE_EXIT;
	InsideCount = InternalArcDDA(x1, y1, x2, y2, x3, y3, x4, y4, 
					(LPPOINT)&(lpPoints->polyPoints[0]),
					(LPPOINT) NULL, (INTEGER)size, ArcFlags);
	if ((LONG)InsideCount+2 > size)    // Not enough space for ellipse:  fail
	    goto CLEANUP;

/* if we actually have an inside ellipse, fill it with the current brush
** and then close it off for the border filling
*/
	if (InsideCount > 2 && (ArcFlags != ARC_ARC)) {
	    if (PenStyle == LS_INSIDEFRAME)
		InsideCount = MessWithEllipse(
			(LPPOINT)&lpPoints->polyPoints[0], InsideCount);
	    lpPoints->polySize = InsideCount;
	    if (((ILBRUSHBLK *)LMHtoP(pDC->hLBrush))->ilBrushOverhead.lbStyle
			    != BS_HOLLOW)
		if (!PolygonGuts2(hDC, lpPoints,(LPINT) NULL, ALTERNATE))
		    goto CLEANUP;
	    lpPoints->polyPoints[InsideCount++] = lpPoints->polyPoints[0];
	}
	GlobalUnlock(hPoints);
    }

/* now we are ready to create the outside ellipse.  we need to redo the
** rectangle to define the outside, and then we create the ellipse to
** sit immediately past the inside ellipse in our buffer */


    x1 -= PenWidthX;			    // Setup rectangle for outside arc
    y1 -= PenWidthY;
    x2 += PenWidthX;
    y2 += PenWidthY;
    if (!(ArcFlags & ARC_ROUNDRECT)) {
	tempX = x2;
	tempY = y2;
    }
    else {
	tempX = x2 + x3;
	tempY = y2 + y3;
    }
	// Make space for inside ellipse
    size = (tempX - x1) + (tempY -y1) + 32;

    /* Make sure wo don't ask for more than 64K */
    if ((((InsideCount + size) << 2) + 2) > 65535l)
        goto FREE_EXIT;

	// Get appropriate number of bytes
    if (!(hPoints = farGDIGlobalReAlloc(hPoints,
			    ((InsideCount+size) << 2) + 2)))
	goto FREE_EXIT;
    if (!(lpPoints = (LPPOLY) GlobalLock(hPoints)))
	goto FREE_EXIT;

	// Make outside ellipse immediately follow inside ellipse
    OutsideCount = InternalArcDDA(x1, y1, x2, y2, x3, y3, x4, y4, 
			    ((LPPOINT)&(lpPoints->polyPoints[InsideCount])),
			    (LPPOINT) NULL, (INTEGER)size, ArcFlags);

    if ((LONG)OutsideCount+3 <= size && OutsideCount > 2) {
	/* close the outside ellipse.
	** the inside and the outside will be connected by the filling routine 
	*/
	if (PenStyle == LS_INSIDEFRAME)
	    OutsideCount = MessWithEllipse(
				((LPPOINT)&(lpPoints->polyPoints[InsideCount])),
				OutsideCount);
	lpPoints->polyPoints[InsideCount + OutsideCount++] = 
					lpPoints->polyPoints[InsideCount];
	lpPoints->polySize = InsideCount + OutsideCount;

	    /* we want to draw the wideline in the pen's color, so we
	    ** make a brush with that color */

	    /* brush is NOT dithered unless pen style asks for it dithered */
	if (PenStyle != LS_INSIDEFRAME && !IsColorPaletteBased(hDC, PenColor))
	    PenColor = GetNearestColor(hDC, PenColor);
	if (!(hBorderBrush = CreateSolidBrush(PenColor)))
	    goto CLEANUP;

	if (!(hOldBrush = SelectObject(hDC, hBorderBrush))) {
	    DeleteObject(hBorderBrush);
	    goto CLEANUP;
	}

	    // fill in wideline
	status = PolygonGuts2(hDC, lpPoints,(LPINT) NULL, ALTERNATE);
	SelectObject(hDC, hOldBrush);
	    // Don't need that brush any more
	DeleteObject(hBorderBrush);
    }

CLEANUP:
    GlobalUnlock(hPoints);

FREE_EXIT:
    GlobalFree(hPoints);

EXIT:
    SelectObject(hDC, hOldPen);				// restore initial pen

    return status;
}

// Stuff testing wants so we will put it in its very own file.
// effects: Generic entry point for testing stuff. 

#include "testing.h"

LONG API GDISeeGDIDo(WORD wMsg, WORD wParam, LONG lParam)
{
    WORD FAR PASCAL LocalCompact(WORD);

    switch (wMsg) {
      case SD_LOCALALLOC:
        // Alloc lParam bytes using memory flags specified by wParam and
	// return the handle. 

        return LocalAlloc(wParam, LWORD(lParam));
        break;

      case SD_LOCALFREE:	        // Free memory specified by wParam 
        return LocalFree((HANDLE)wParam);
        break;

      case SD_LOCALCOMPACT:
        // Return # free bytes available.  lParam specifies how
	// many bytes to compact
        return LocalCompact(LWORD(lParam));
        break;

      case 0x103:
	return HWORD((DWORD)((LPINT)CEllipse));

      default:
        return -1L;
    }

    return 0L;
}
