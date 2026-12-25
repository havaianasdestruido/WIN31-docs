
/*************************Begin*Module*Header***************************\
*
* Module Name: polyhelp.c
*
* Brief Description: Nonresident additional functions used by polygon, ellipse
*			 and pie.
* Routines:
* BOOL FAR PASCAL PolygonGuts2(HDC hDC, LPPOLY lpPoly,
*			       LPINT lpNumPoints, INTEGER Mode)
* void NEAR	  SetupDDA(INTEGER dx, INTEGER dminor, LPWALL lpWall)
*
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* Nonresident additional functions used by polygon and piearc.
*
* History:
*   July 28, 1991 Murray Sargent III [v-murrs] added prototypes, etc.
*
/*************************End*Module*Header*****************************/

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
#include    "gdimeta.inc"
#include    "gdisim.inc"
#include    "gdiesc.inc"
#include    "gdipal.inc"
#include    "gdi.h"

extern INTEGER  GLOBALMOVABLEZEROED;

INTEGER FAR PASCAL ClipTest(REGISTER DCTYPE *pDC, INTEGER x1, INTEGER y1,
						  INTEGER x2, INTEGER y2);
short FAR PASCAL GetPPen(HDC hDC);
BOOL FAR PASCAL LVBUnion(DCTYPE *,short,short,short,short);
BOOL FAR PASCAL PolygonGuts2(HDC hDC, LPPOLY lpPoly,
			     LPINT lpNumPoints, INTEGER Mode);
BOOL NEAR PASCAL PolyScanConvert(HDC, LPPOLY, int FAR *, INTEGER, INTEGER, 
				RECT, INTEGER, POINT, SIMDATA FAR *);
void NEAR	SetupDDA(INTEGER dx, INTEGER dminor, LPWALL lpWall);
BOOL FAR PASCAL	SimOutput (DCTYPE *, INTEGER, INTEGER, LPPOINT, LPRECT, WORD);

/*************************Begin*Macro*Header***************************\
*
* this macro sets up the DDA for the current wall so that it matches 
* the one used by the driver.
*
* 9/28/87  currently the driver has one "feature" that needs trickiness:
*	how the retraceability is done.  The rules are:
*		if ((SIGN(deltaX) == SIGN(deltaY))
*			if (deltaMAJOR >= 0)
*				increment error
*			else
*				leave error alone
*		else 		// SIGN(deltaX) != SIGN(deltaY)
*			if (deltaMAJOR >= 0)
*				leave error alone
*			else
*				increment error
*	and that's that.
*
* NOTE: the way that the rest of the polygon filling algorithm works, 
* 	we always walk down walls with Y going positively.  so 
*	deltaY >= 0 always.
*
/*************************End*Macro*Header*****************************

   !!! The DDA in the driver for line drawing has been changed to adopt
       what is done in PM. The calculations for the initial error and the
       error increment are different, but I think the net result is still
       the same (ie, the two DDA would elect the same set of points given
       identical start and end points). However if this is not so, then
       the DDA in GDI must be changed to match the driver's DDA

       Amit Chatterjee [amitc] Tue Apr-25-1989.

************************************************************************/

void NEAR SetupDDA (INTEGER dx, INTEGER dminor, LPWALL lpWall)
{
    int temp = 1;					
    int dmajor;						

    dmajor = ABS(dx);					
    dminor = ABS(dminor);				

    if (lpWall->pixSlope = (dmajor <= dminor))		
    {
    	temp = dmajor;		// swap dmajor and dminor for a Y major line
	dmajor = dminor;				
	dminor = temp;					
        temp = (dx < 0) ? 0 : 1 ;			
    }


// The following "if else" is a fix.  The original code simply multiplied
// dminor by 2 which is correct except when the result becomes > 7fff.  Since
// it is a signed value, it would become incorrectly negative.  Instead we 
// sacrifice accuracy by choosing not to multiply dminor by 2.
// A more difficult (and slower) option would be to use 32bit values.
//
// -rayen- [10/19/91]
		     
    if (dminor * 2 < 0)
	dmajor /= 2;
    else
	dminor *= 2;

    lpWall->pixRem = dminor;				
    lpWall->pixErrReset = dminor - (dmajor << 1);	
    lpWall->pixError = dminor - dmajor + temp;		
}

#define ONE_POINT_MOVE	1000	/* used to indicate points a pixel apart */

NEAR PASCAL PolyScanConvert(HDC, LPPOLY, int FAR *,INTEGER, INTEGER, RECT,
					 INTEGER, POINT, SIMDATA FAR *);


/*************************Begin*Proc*Header*****************************\
* BOOL FAR PASCAL PolygonGuts2(HDC hDC, LPPOLY lpPoly,
*			       LPINT lpNumPoints, INTEGER Mode)
*
* The main polygon code.
*
* Linkage:
*
* Arguments:
*
* Returns:
*
* Error Returns:
*
* Side Effects:
*
* Calls:
*
* History:
*
*  Tue Apr 18 11:07:10 1989   -by-  Amit Chatterjee [amitc]
* Added 'lpNumPoints' to hold the number of points in each polygon for
* a call from 'PolyPolygon' and code to process it
*
*  Tue Feb 24 17:09:03 1987  	-by-	Hock Lee    [hockl]
* Added vector brush and pen height to skip scanlines for fill.
*
*  Tue Dec 30, 1986 2:00:00p by Paul Klingler [paulk]
* PolygonGuts2 now takes a long pointer to the POLY data structure. This
* allows the ellipse/pie function to pass its buffer (on the global heap)
* directly (instead of calling PolygonGuts which copies the points to the
* local heap.
/*************************End*Proc*Header*******************************/

/*
    PolygonGuts2 is the main polygon code.  The points must already have
    been transformed, but the first and last points need not be the same.
    It is called by PolygonGuts, as well as the wideline code.

	 If lpNumPoints is not NULL, we will be processing multiple polygons.
	 In this case polySize in POLY structure has the number of entries in
	 the integer structure pointed by lpNumPoints, each entry giving the
	 number of points in the corresponding polygon. The points of all these
	 polygons are stacked one after the another in the Point array.

    If hDC = 0, then create a region instead of outputting a polygon.
                taken out 092386

    Mode =  ALTERNATE   means   alternate mode polygon
	    WINDING 		winding mode polygon
	    WDLINE		do a wide line (fill with pen only)
*/

BOOL FAR PASCAL PolygonGuts2(HDC hDC, LPPOLY lpPoly,
			     LPINT lpNumPoints, INTEGER Mode)
{
    REGISTER DCTYPE	*pDC;
    REGISTER INTEGER	i;
    INTEGER		j;
    GLOBALHANDLE	hMem;
    ILBRUSHBLK		*pLBrush;
    GDIINFO 		*pGDIInfo;
    INTEGER 		Flags, OEMDidIt, ThisPoly, PenStyle, 
	 					BrushStyle, HatchStyle;
    LPPOINT 		lpPoints;
    SIMDATA 		SimData;
    BOOL		sts, psts, lsts;
    RECT		rcBRect;
    POINT		BrushSize;

    lpPoints = (LPPOINT) & lpPoly->polyPoints[0];

/*
    First we're going to calculate the bounding box of the polygon
    */

    rcBRect.left  = rcBRect.top    = MAXNUM;
    rcBRect.right = rcBRect.bottom = MINNUM;

	 /* if lpNumPoints is not null, find out the actual number of points
	    by counting the number of points in each polygon  */

	 /* we will have the actual number of points in j*/

	 if (lpNumPoints)
	     for (i = j = 0; i < lpPoly->polySize; i++)
		      j += *(lpNumPoints + i) ;
	 else
	     j = lpPoly->polySize ;

	 /* now find the bounding box for the set of points */
    for (i = 0; i < j; i++)
    {
	     if (lpPoints->xcoord < rcBRect.left)
	         rcBRect.left = lpPoints->xcoord;
	     if (lpPoints->xcoord > rcBRect.right)
	        rcBRect.right = lpPoints->xcoord;
	     if (lpPoints->ycoord < rcBRect.top)
	        rcBRect.top = lpPoints->ycoord;
	     if (lpPoints->ycoord > rcBRect.bottom)
	        rcBRect.bottom = lpPoints->ycoord;
	     lpPoints++;
    }

	 /* we need to close the polygon only if the call is not from a PolyPolygon
	    call */

	 if (!lpNumPoints)
	 {
        *lpPoints = lpPoly->polyPoints[0];
        lpPoly->polySize++;  
	 }

    /* initialize rest of polygon structure */

    psts = lsts = OEMDidIt = Flags = SimData.hHatchPen = hMem = FALSE;

    if (hDC != NULL)
    {
        pDC = (DCTYPE * )LMHtoP(hDC);

        if (pDC->DCFlags & PenDirty)
            GetPPen(hDC);

        pGDIInfo = (GDIINFO * )pDC->pPDeviceBlock;

	/*
            We've assumed its the null pen, If it isn't we get the pen size in
            device units and set RealPen to TRUE
        */

	if ((PenStyle = ((ILPENBLK * )LMHtoP(pDC->hLPen))->ilPenOverhead.lopnStyle) != LS_NOLINE)
	{
	    Flags |= REALPEN;
	    if (pGDIInfo->dpTechnology == DT_PLOTTER && (Mode & WDLINE))
	    {
		/* get pen height for plotters */
		Flags |= VECTORPEN;
		if (((*(pDC->pLDevice->OEMControl))
			    (pDC->lpPDevice,
				GETVECTORPENSIZE,
				pDC->pPPen,
				(BYTE FAR*)&BrushSize) <= 0)
		    || (BrushSize.ycoord <= 0))
		{
		    BrushSize.ycoord = 1;
		}
	    }
	}

/*
            hollow brush?
        */

        pLBrush = (ILBRUSHBLK * )LMHtoP(pDC->hLBrush);
        if ((BrushStyle = pLBrush->ilBrushOverhead.lbStyle) != BS_HOLLOW)
        {
            Flags |= REALBRUSH;
            if ((pGDIInfo->dpTechnology == DT_PLOTTER) && !(Mode & WDLINE))
	    {
		if (BrushStyle == BS_HATCHED)
		{
		    Flags |= VECTORHATCH;
		    HatchStyle = pLBrush->ilBrushOverhead.lbHatch;
		}
		else if (BrushStyle == BS_SOLID)
		{
		    /* get solid brush height for plotters */
		    Flags |= VECTORSOLID;
		    if (((*(pDC->pLDevice->OEMControl))
				(pDC->lpPDevice,
				    GETVECTORBRUSHSIZE,
				    pDC->pPBrush,
				    (BYTE FAR*)&BrushSize) <= 0)
			|| (BrushSize.ycoord <= 0))
		    {
			BrushSize.ycoord = 1;
		    }
		}
	    }
	}
    }

    else
        Flags |= (REALBRUSH | CREATERGN);

/*
    If we're drawing we test if clipping is needed, we disable LVB updating
    in case there's a border (we only want to do the update for the whole
    thing, and we union the dirty rect with the polygon bounding box.
    */
    if (!(Flags & CREATERGN))
    {
        Flags |= ClipTest(pDC, rcBRect.left, rcBRect.top, rcBRect.right, rcBRect.bottom);

	if (pDC->globalDCFlags & (LVBEnable|BoundsEnable))
	    LVBUnion(pDC, rcBRect.left, rcBRect.top, rcBRect.right, rcBRect.bottom);


/* device has a chance IF
**	(no clipping needed 
**  AND not a PolyPolygon call
**	 OR device can do region clipping 
**	 OR device can do rect clipping and is not a plotter)
**			[why? plotters look terrible doing a RgnWalk]
*/

	/* Jumbo can fill polygons. */
        if ( pGDIInfo->dpTechnology == DT_JUMBO)
        {
	    /* We'll send interiors and borders to the jumbo driver.   */
            /* Note that jumbo will handle the drawing of single pixel */
            /* borders becasue we don't want to get polyline calls for */
            /* polygon borders.                                        */
	
	    if ( (Flags &  REALBRUSH) || (Mode & WDLINE))
	    {
	    OEMDidIt = SimOutput
			(pDC,
			(Mode & WDLINE) ? 999 /*OS_WDLINE*/ :
          		(Mode & ALTERNATE) ? OS_ALTPOLYGON : OS_WINDPOLYGON,
			lpPoly->polySize,
                        (LPPOINT)lpPoly->polyPoints,
                        (LPRECT) & rcBRect,
                        Flags);

	    OEMDidIt = (OEMDidIt == -1)? FALSE : TRUE;
	    }

	    /* If this object is not a WDLINE, then it's a real polygon */
            /* and we need to generate the border. */	

	    if ( ((Flags & REALPEN) && (pDC->PenWidthX > 1))
	          && !(Mode & WDLINE) ) /* then do the border */
	    {
		  /* we have to do the border separately for each polygon in
		    case of multiple polygons */

	    if (!lpNumPoints && lpPoly->polySize > 1)
		lsts = PolylineGutsAlt(hDC, (LPPOINT)(lpPoly->polyPoints),
				                lpPoly->polySize);
	    else
		if (lpNumPoints)
		{	 
		/* in j we keep the number of points already covered for
					    previous polygons */
		    j = 0 ;
		    for (i = 0;i < lpPoly->polySize; i++)
		    {
			lsts |= PolylineGutsAlt(hDC, 
					(LPPOINT)(lpPoly->polyPoints + j),
					*(lpNumPoints + i) );
			j += *(lpNumPoints + i) ;
		    }
		}

		/* We are done with this polygon call. */
		OEMDidIt = TRUE;
	    }	
	}
	else	/* else if !DT_JUMBO, do all other technology types. */
	{

	    if (!(Mode & WDLINE) && (!lpNumPoints) &&
		( (Flags & NOCLIPFLAG) || (pGDIInfo->dpClip & CP_REGION)
		   || ( (pGDIInfo->dpClip & CP_RECTANGLE) 
		         && (pGDIInfo->dpTechnology != DT_PLOTTER)))) 
	    {
            /* If we are dealing with a device that can do this polygon,
	        then let it.  Otherwise, we'll simulate it ourselves. */

	        ThisPoly = (Mode & ALTERNATE) ? PC_ALTPOLYGON : PC_WINDPOLYGON;
	        if (Flags & REALBRUSH)
		    ThisPoly |= PC_INTERIORS;
	        if (Flags & REALPEN)
	        {
		    if (pDC->PenWidthX > 1)
		        ThisPoly |= PC_WIDE;
		    if (PenStyle != LS_NOLINE && PenStyle != LS_SOLID)
		        ThisPoly |= PC_STYLED;
	        }

	        if ((pGDIInfo->dpPolygonals & ThisPoly) == (unsigned)ThisPoly)
	        {
		    OEMDidIt = SimOutput(pDC,
		        (Mode & ALTERNATE) ? OS_ALTPOLYGON : OS_WINDPOLYGON,
				    lpPoly->polySize,
				    (LPPOINT)lpPoly->polyPoints,
		    		    (LPRECT) & rcBRect,
				    Flags);

		    OEMDidIt = (OEMDidIt == -1) ? FALSE : TRUE;
		}
	    }
	}
    }


/*
    The device can't do it, so we'll simulate
    */
    if (!OEMDidIt)
    {
/*
        find to the number of walls the polygon has
    */
	if(PenStyle != LS_INSIDEFRAME)
	    Flags |= (Mode & WDLINE) ? (PENFLAG | REALBRUSH) : BRUSHFLAG;
	else
	    Flags |= BRUSHFLAG;

        if (Flags & REALBRUSH)
        {
	    farLockDataSegment();

	    if (!(Flags & CREATERGN))
	    {
		/* start n-bracketed scanlines */
		(*(pDC->pLDevice->OEMOutput))
        	    (pDC->lpPDevice,
            	    OS_BEGINNSCAN,
            	    0,
            	    NULL,
            	    (Flags & PENFLAG) ? (BYTE FAR *)pDC->pPPen : (BYTE FAR *)NULL,
            	    (Flags & BRUSHFLAG) ? (BYTE FAR *)pDC->pPBrush : (BYTE FAR *)NULL,
            	    &pDC->phDrwMode,
            	    NULL);
	    }

	    psts = PolyScanConvert(hDC, lpPoly,lpNumPoints,Mode, Flags, rcBRect,
	   		   HatchStyle, BrushSize, (SIMDATA FAR *) &SimData);

	    if (!(Flags & CREATERGN))
	    {
		/* end n-bracketed scanlines */
		(*(pDC->pLDevice->OEMOutput))
        	    (pDC->lpPDevice,
            	    OS_ENDNSCAN,
            	    0,
            	    NULL,
            	    NULL,
            	    NULL,
            	    NULL,
            	    NULL);
	    }


	    farUnlockDataSegment();
        }

/* do the border */

        if ((Flags & REALPEN) && !(Mode & WDLINE))
        {
		  /* we have to do the border separately for each polygon in case
		    of multiple polygons */

	    if (!lpNumPoints && lpPoly->polySize > 1)
		lsts = PolylineGutsAlt(hDC, (LPPOINT)(lpPoly->polyPoints),
				                lpPoly->polySize);
	    else
		if (lpNumPoints)
		{	 
		/* in j we keep the number of points already covered for
					    previous polygons */
		    j = 0 ;
		    for (i = 0;i < lpPoly->polySize; i++)
		    {
			lsts |= PolylineGutsAlt(hDC, 
					(LPPOINT)(lpPoly->polyPoints + j),
					*(lpNumPoints + i) );
			j += *(lpNumPoints + i) ;
		    }
		}
        }
    }


    sts = (Flags & CREATERGN) ? SimData.hHatchPen : (OEMDidIt || psts || lsts);
    return(sts);
}
