/****************************Module*Header******************************\
*
* Module Name: rect.c
*
* Nonresident rectangle simulation.
*
* Routines:
* BOOL API	   IRectangle	(REGISTER HDC hDC, INTEGER X1, INTEGER Y1,
*						   INTEGER X2, INTEGER Y2)
* BOOL FAR PASCAL  RectangleAlt	(REGISTER HDC hDC, INTEGER X1, INTEGER Y1,
*						   INTEGER X2, INTEGER Y2)
* BOOL NEAR PASCAL RectangleBody(REGISTER HDC hDC, INTEGER X1, INTEGER Y1,
*				       INTEGER X2, INTEGER Y2, BOOL bTrans)
* INTEGER FAR PASCAL SimOutput	(REGISTER DCTYPE *pDC, REGISTER INTEGER Style,
*				 INTEGER Count, LPPOINT lpPoints,
*				 LPRECT lprcClip, WORD ClipFlag)
*
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* Nonresident rectangle simulation.
*
* History:
*  July 29, 1991 by Murray Sargent III - converted to use separate region
*	segment and added comments, prototypes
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
#include    "gdirgn.inc"
#include    "gdiout.inc"
#include    "gdipal.inc"
#include    "gdi.h"
#include    "gdimeta.inc"
#include    "gdisim.inc"
#include    "gdiesc.inc"
#include    "gdihooks.h"


INTEGER FAR PASCAL CheckMetaFile(INTEGER);
INTEGER FAR PASCAL ClipTest(REGISTER DCTYPE *pDC, INTEGER x1, INTEGER y1,
						  INTEGER x2, INTEGER y2);
HANDLE FAR PASCAL  farGDILocalAlloc(short);
BOOL FAR PASCAL    farLPtoSP(HDC,LPPOINT,short);
short FAR PASCAL   GetPPen(HDC hDC);
HPEN FAR PASCAL	   GetVectorPen(HDC hDC);
BOOL FAR PASCAL	   LVBUnion(DCTYPE *,short,short,short,short);
short FAR PASCAL   PolylineGutsAlt(HDC,LPPOINT,INTEGER);
BOOL NEAR PASCAL   RectangleBody(HDC, INTEGER, INTEGER,INTEGER,INTEGER,BOOL);
BOOL FAR PASCAL	   RgnWalk(PRGNSTATE pState);
FAR PASCAL	   ScanOut(DCTYPE *, INTEGER, INTEGER FAR *, INTEGER, INTEGER, 
				INTEGER FAR *, SIMDATA FAR *);
FAR PASCAL	   SimOutput (DCTYPE *, INTEGER,INTEGER,LPPOINT,LPRECT,WORD);
BOOL FAR PASCAL    SimpleBitBlt(LOCALHANDLE, INTEGER, INTEGER,INTEGER,INTEGER, 
				LOCALHANDLE, INTEGER, INTEGER, DWORD);

#define MINRECTSPACE ((sizeof(RECT)*2)+(sizeof(POINT)))
#define SCRATCHSPACE 20
#define RECTBUFFER  (MINRECTSPACE+SCRATCHSPACE)

LONG    Two2Three[16] = { 
    0x00000042, 0x000500A9, 0x000A0329, 0x000F0001,
        0x00500325, 0x00550009, 0x005A0049, 0x005F00E9,
        0x00A000C9, 0x00A50065, 0x00AA0029, 0x00AF0229,
        0x00F00021, 0x00F50225, 0x00FA0089, 0x00FF0062 };


/**************************Public*Routine*******************************\
*
* BOOL API IRectangle(REGISTER HDC hDC, INTEGER X1, INTEGER Y1,
*					INTEGER X2, INTEGER Y2)
*
* SDK function to draw a rectangle.  The interior of the rectangle is filled
* using the selected brush and a border is drawn with the selected pen.
* The rectangle is drawn using OEM facilities if available; else it's done
* here.
*
* Returns TRUE if rectangle is drawn, else returns FALSE
*
* Convert from logical to screen coordinates.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Dec 30, 1986 by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
\***********************************************************************/

BOOL API IRectangle(REGISTER HDC hDC, INTEGER X1, INTEGER Y1,
				      INTEGER X2, INTEGER Y2)
{
    return RectangleBody(hDC, X1, Y1, X2, Y2, TRUE);
}


/**************************Public*Routine*******************************\
*
* BOOL FAR PASCAL RectangleAlt(REGISTER HDC hDC, INTEGER X1, INTEGER Y1,
*						 INTEGER X2, INTEGER Y2)
*
* Draw rectangle using OEM facilities if available; else do it here
* Return TRUE if rectangle is drawn, else return FALSE
*
* Don't convert from logical to screen coordinates.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
*
\***********************************************************************/

BOOL FAR PASCAL RectangleAlt(REGISTER HDC hDC, INTEGER X1, INTEGER Y1,
					       INTEGER X2, INTEGER Y2)
{
    return(RectangleBody(hDC, X1, Y1, X2, Y2, FALSE));
}


/**************************Public*Routine*******************************\
*
* BOOL NEAR PASCAL RectangleBody(REGISTER HDC hDC, INTEGER X1, INTEGER Y1,
*				       INTEGER X2, INTEGER Y2, BOOL bTrans)
*
* Draw rectangle using OEM facilities if available; else do it here
* Return TRUE if rectangle is drawn, else return FALSE
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Feb 24 1987  	-by-	Hock Lee    [hockl]
*	Added vector brush and pen height to skip scanlines for fill.
*  Dec 30, 1986 	by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
*
\***********************************************************************/

BOOL NEAR PASCAL RectangleBody(REGISTER HDC hDC, INTEGER X1, INTEGER Y1,
				INTEGER X2, INTEGER Y2, BOOL bTrans)
{
    POINT	BrushSize;
    BOOL	bOEMSts;
    INTEGER     deltaS, deltaS2;
    LOCALHANDLE	hMem;
    HANDLE	hOldBrush, hFillBrush;
    HPEN        hOldPen;
    REGISTER	INTEGER iScan;
    LPINT	lpScanOut;
    INTEGER     rcStyle, PenStyle, BrushStyle, HatchStyle;
    DCTYPE	*pDC;
    POINT	PenSize;
    INTEGER     PenX, PenY, i, Flags;
    GDIINFO	*pGDIInfo;
    ILBRUSHBLK	*pLBrush;
    BPRGN	pRaoClip;
    INTEGER     rgPoints[RECTBUFFER];
    SIMDATA     SimData;
    BOOL        sts;
    INTEGER     x1, x2, y1, y2;


// Handle validity, metafiles, null rectangles

    if (!Valid(hDC, OBJ_DC, OBJ_METAFILE)) return FALSE;
    if ((sts = ((X1 == X2) || (Y1 == Y2))) == TRUE) return TRUE;
    GDIRequestSem();
    VNotify(hDC);
    if (ISMETAFILE(hDC)) {
	sts = CheckMetaFile(METARECTANGLE);
	goto RectangleBodyEnd;
    }


// Draw a rectangle

    Flags = sts = bOEMSts = 0;
    hMem = SimData.hHatchPen = NULL;
    SimData.pVectorStuff = NULL;
    pDC = (DCTYPE *)LMHtoP(hDC);
    pRaoClip = LMHtoBP(pDC->hRaoClip);

    if (pRaoClip->rgnMaxScan + 4 > SCRATCHSPACE-2) {
	    hMem = farGDILocalAlloc ((pRaoClip->rgnMaxScan + 6)
					*sizeof(INTEGER));
        if (!hMem) goto RectangleBodyEnd;
        LLock(hMem);
        lpScanOut = (INTEGER FAR *)LMHtoP(hMem) + 2;
    }
    else lpScanOut = (INTEGER FAR *) &rgPoints[MINRECTSPACE+2];
    if (pDC->DCFlags & PenDirty) GetPPen(hDC);
    rgPoints[4] = X1;
    rgPoints[5] = Y1;
    rgPoints[6] = X2;
    rgPoints[7] = Y2;

    if (bTrans)			// Convert to device coordinates, if needed
        farLPtoSP(hDC, (LPPOINT) &rgPoints[4], (INTEGER)2);

	        // Check ordering.  Extra work if !bTrans, but hey!
    if ((X1 = rgPoints[4]) > (X2 = rgPoints[6])) {
        rgPoints[4] = X2;
        X2 = rgPoints[6] = X1;
        X1 = rgPoints[4];
    }
    if ((Y1 = rgPoints[5]) > (Y2 = rgPoints[7])) {
        rgPoints[5] = Y2;
        Y2 = rgPoints[7] = Y1;
        Y1 = rgPoints[5];
    }
    pGDIInfo = (GDIINFO *)pDC->pPDeviceBlock;

/*
We've assumed its the null pen, If it isn't we get the pen size in
device units and set RealPen to TRUE
*/
    PenStyle = ((ILPENBLK *)LMHtoP(pDC->hLPen))->ilPenOverhead.lopnStyle;
    if (PenStyle != LS_NOLINE) {
        if ((PenX = MAX(pDC->PenWidthX, 1)) < 2) Flags |= POLYBORDER;
        PenY = MAX(pDC->PenWidthY, 1);
        Flags |= REALPEN;
        if (pGDIInfo->dpTechnology == DT_PLOTTER) {
            Flags |= VECTORPEN;			// get pen height for plotters
            if ((*(pDC->pLDevice->OEMControl))
		    (	pDC->lpPDevice,
			GETVECTORPENSIZE,
			pDC->pPPen,
			(BYTE FAR*)&PenSize) <= 0
		     || PenSize.ycoord <= 0 )
                PenSize.ycoord = 1;
        }
    }
    else PenX = PenY = 0;  // set to 0 for backward compatibility with 3.0

// hollow brush?

    pLBrush = (ILBRUSHBLK * )LMHtoP(pDC->hLBrush);
    if ((BrushStyle = pLBrush->ilBrushOverhead.lbStyle) != BS_HOLLOW) {
        Flags |= REALBRUSH;
        if (pGDIInfo->dpTechnology == DT_PLOTTER) {
            if (BrushStyle == BS_HATCHED) {
                Flags |= VECTORHATCH;
                HatchStyle = pLBrush->ilBrushOverhead.lbHatch;
            }
            else if (BrushStyle == BS_SOLID) {
                    /* get solid brush height for plotters */
                Flags |= VECTORSOLID;
                if (((*(pDC->pLDevice->OEMControl))
			( pDC->lpPDevice,
			  GETVECTORBRUSHSIZE,
                          pDC->pPBrush,
			  (BYTE FAR*)&BrushSize ) <= 0)
		       || BrushSize.ycoord <= 0)
                    BrushSize.ycoord = 1;
            }
        }
    }
                // Set up X1, Y1, X2, Y2 depending on border size
    if (PenStyle != LS_INSIDEFRAME)
    {
        X1 -= PenX >> 1;
        X2 += (PenX - 1) >> 1;
        Y1 -= PenY >> 1;
        Y2 += (PenY - 1) >> 1;
    }
                // find out if clipping needed
    Flags |= ClipTest(pDC, X1, Y1, X2, Y2);
    if (pDC->globalDCFlags & (LVBEnable|BoundsEnable))
        LVBUnion(pDC, X1, Y1, X2, Y2);

/* If we are dealing with a device that can do this rectangle,
    then let it.  Otherwise, we'll simulate it ourselves. */

    rcStyle = PC_RECTANGLE;
    if (Flags & REALBRUSH) rcStyle |= PC_INTERIORS;
    if (Flags & REALPEN) {
        if (PenX > 1) rcStyle |= PC_WIDE;
        if (PenStyle != LS_NOLINE && PenStyle != LS_SOLID && 
                                PenStyle != LS_INSIDEFRAME)
            rcStyle |= PC_STYLED;
    }

/* The device can do it:
**	the device can do the proper style AND
**	(no clipping needed 
**	 OR device can do region clipping 
**	 OR device can do rect clipping and is not a plotter)
**			[why? plotters look terrible doing a RgnWalk]
*/

    if (((pGDIInfo->dpPolygonals & rcStyle) == (unsigned)rcStyle) && 
            ( (Flags & NOCLIPFLAG) || (pGDIInfo->dpClip & CP_REGION)
               || ( (pGDIInfo->dpClip & CP_RECTANGLE) 
                     && (pGDIInfo->dpTechnology != DT_PLOTTER)))) {
        rgPoints[0] = X1;		// rectangle that includes the border
        rgPoints[1] = Y1;
        rgPoints[2] = X2;
        rgPoints[3] = Y2;

    /* we need to set things up for INSIDEFRAME line style
    ** so that devices that can do wideline place the wideline
    ** at the proper location.  we don't mess with the real
    ** X1, X2, etc. because the OEM might fail
    */
        if (PenStyle == LS_INSIDEFRAME) {
            rgPoints[4] += PenX >> 1;
            rgPoints[5] += PenY >> 1;
            rgPoints[6] -= PenX >> 1;
            rgPoints[7] -= PenY >> 1;
        }
	bOEMSts = SimOutput(pDC,
			    OS_RECTANGLE,
			    2,
			    (LPPOINT)&rgPoints[4],
			    (LPRECT)rgPoints,
			    Flags);
        bOEMSts = (bOEMSts == -1) ? FALSE : TRUE;
	sts = bOEMSts ;
    }
        // if the device can't do it, we'll simulate
    if (!bOEMSts) {
        if (Flags & VECTORHATCH) {
            if (!(SimData.hHatchPen = GetVectorPen(hDC))) goto OUT8;
            if (!(SimData.pVectorStuff = InitVector(pGDIInfo, HatchStyle)))
            {
                DeleteObject(SimData.hHatchPen);
                goto OUT8;
            }
            Flags |= VECTORHATCH;
        }

/* interior */

        if (Flags & REALBRUSH) {
            if ((pGDIInfo->dpRaster&RC_BITBLT) &&		// bitblt caps
                (pDC->phDrwMode.bkMode!=TRANSPARENT) &&  // in opaque mode
                (!(Flags & VECTORHATCH)))
            {
                x1 = X1 + PenX;			// call oem bitblt
                x2 = X2 - PenX;
                y1 = Y1 + PenY;
                y2 = Y2 - PenY;
                if ((x1 < x2) && (y1 < y2))
                     SimpleBitBlt(hDC, x1, y1, x2-x1, y2-y1,
                        NULL, NULL, NULL,
                        Two2Three[(pDC->phDrwMode.Rop2) - 1]);
            }
            else {	// scan out the interior start n-bracketed scanlines
                (*(pDC->pLDevice->OEMOutput))
                    (   pDC->lpPDevice,
			OS_BEGINNSCAN,
			0,
			NULL,
                        NULL,
                        pDC->pPBrush,
                        &pDC->phDrwMode,
                        NULL    );
                rgPoints[4] = X1 + PenX;
                rgPoints[5] = X2 - PenX;
                // skip solid brush height if plotters
                deltaS = (Flags & VECTORSOLID) ? BrushSize.ycoord : 1;
                deltaS2 = deltaS / 2;
                if (rgPoints[4] < rgPoints[5]) {
                    for (iScan = Y1+PenY; iScan < Y2-PenY;
                             iScan += deltaS)
                        ScanOut(pDC, Flags | BRUSHFLAG, 
                                (INTEGER FAR *) &rgPoints[4], 2,
                                (iScan + deltaS2 > Y2 - PenY - 1) ?
                                    Y2 - PenY - 1 : iScan + deltaS2,
                                (INTEGER FAR * )lpScanOut,
                                (SIMDATA FAR * ) & SimData);
                }
                        /* end n-bracketed scanlines */
                (*(pDC->pLDevice->OEMOutput))
                    (	pDC->lpPDevice,
                        OS_ENDNSCAN,
                        0,
                        NULL,
                        NULL,
                        NULL,
                        NULL,
                        NULL    );
                if (Flags & VECTORHATCH) {
                    hOldPen = SelectObject(hDC, SimData.hHatchPen);
                    DoneVector(pDC, SimData.pVectorStuff, 1);
                    SelectObject(hDC, hOldPen);
                    DeleteObject(SimData.hHatchPen);
                }
            }
        }			//  [if (Flags & REALBRUSH) {} ]

/* border */
        if (Flags & REALPEN) {
            if (Flags & POLYBORDER) {
                rgPoints[0] = rgPoints[6] = rgPoints[8] = X1;
                rgPoints[1] = rgPoints[3] = rgPoints[9] = Y1;
                rgPoints[2] = rgPoints[4] = X2 - 1;
                rgPoints[5] = rgPoints[7] = Y2 - 1;
                PolylineGutsAlt(hDC, (LPPOINT)rgPoints, (INTEGER)5);
            }
            else {			// wide border
                if (PenStyle == LS_INSIDEFRAME) {
                    hFillBrush = CreateSolidBrush(((ILPENBLK *)LMHtoP(pDC->hLPen))->ilPenOverhead.lopnColor);
                    if (!hFillBrush) goto BORDERINPEN;
                    if (!(hOldBrush = SelectObject(hDC, hFillBrush))) {
                        DeleteObject(hFillBrush);
                        hFillBrush = NULL;
                        goto BORDERINPEN;
                    }
                    Flags |= BRUSHFLAG;
                }
                else {
BORDERINPEN:		Flags |= PENFLAG;
                }
            // start n-bracketed scanlines
                (*(pDC->pLDevice->OEMOutput))
                    (pDC->lpPDevice,
                     OS_BEGINNSCAN, 0, NULL,
                     (Flags&PENFLAG) ? (BYTE FAR *)pDC->pPPen :
					   (BYTE FAR *)NULL,
                     (Flags&BRUSHFLAG) ? (BYTE FAR *)pDC->pPBrush :
					     (BYTE FAR *)NULL,
                     &pDC->phDrwMode,
                     NULL	);
                rgPoints[4] = X1;
                rgPoints[5] = MIN(X1 + PenX, X2);
            // don't allow overlapping scans
                rgPoints[6] = MAX(rgPoints[5], X2 - PenX);
                rgPoints[7] = X2;
            // skip pen height if plotters
                deltaS = (Flags & VECTORPEN) ? PenSize.ycoord : 1;
                deltaS2 = deltaS / 2;
                for (iScan = Y1+PenY; iScan < Y2-PenY; iScan += deltaS)
                    ScanOut(pDC, Flags, (INTEGER FAR *) & rgPoints[4], 4,
                            (iScan + deltaS2 > Y2 - PenY - 1) ?
                                Y2 - PenY - 1 : iScan + deltaS2,
                            (INTEGER FAR *)lpScanOut,
                            (SIMDATA FAR * )0   );
                rgPoints[5] = rgPoints[7];
                i = MIN(Y1 + PenY, Y2 - 1);
                for (iScan = Y1; iScan < i; iScan += deltaS)    // top
                    ScanOut(pDC, Flags,
                            (INTEGER FAR * ) & rgPoints[4], 2,
                            (iScan + deltaS2 > i - 1) ?
                                i - 1 : iScan + deltaS2,
                            (INTEGER FAR * )lpScanOut,
                            (SIMDATA FAR * )0   );
                for (iScan = MAX(i,Y2-PenY); iScan<Y2; iScan += deltaS)
                    ScanOut(pDC, Flags,			// bottom
                            (INTEGER FAR * ) & rgPoints[4], 2,
                            (iScan + deltaS2 > Y2 - 1) ?
                                Y2 - 1 : iScan + deltaS2,
                            (INTEGER FAR * )lpScanOut,
                            (SIMDATA FAR * )0    );

             // end n-bracketed scanlines
                (*(pDC->pLDevice->OEMOutput))
                    (   pDC->lpPDevice,
			OS_ENDNSCAN,
			0,
			NULL,
			NULL,
			NULL,
			NULL,
			NULL	);
                if (PenStyle == LS_INSIDEFRAME && hFillBrush) {
                    SelectObject(hDC, hOldBrush);
                    DeleteObject(hFillBrush);
                }
            }
        }
        sts = TRUE;			// Rectangle was drawn and filled
OUT8:
        ;
        if (hMem) {
            LUnlock(hMem);
            LocalFree(hMem);
        }
    }					// !bOEMSts

RectangleBodyEnd:

    GDIClearSem();
    return(sts);
}


/**************************Public*Routine*******************************\
*
* INTEGER FAR PASCAL SimOutput(REGISTER DCTYPE *pDC, REGISTER INTEGER Style,
*		       INTEGER Count, LPPOINT lpPoints, LPRECT lprcClip,
*		       WORD ClipFlag)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
*  Sat Oct 10, 1987 10:00:00a by Ron Gery
* Added the clip/no clip flag to make use of out previous work
\***********************************************************************/

INTEGER FAR PASCAL SimOutput(REGISTER DCTYPE *pDC, REGISTER INTEGER Style,
		     INTEGER Count, LPPOINT lpPoints, LPRECT lprcClip,
		     WORD ClipFlag)
/* We only look at one component of ClipFlag, namely
** the NOCLIPFLAG bit.  if this bit is set, then there is no
** need to walk through the region since the whole object is 
** properly contained within the clip region
*/
{
    RGNSTATE    State;
    INTEGER     result;
    BPRGN       pRaoClip;

    pRaoClip = LMHtoBP(pDC->hRaoClip);
    if (ClipFlag & NOCLIPFLAG)
        result = (*(pDC->pLDevice->OEMOutput))
                    (pDC->lpPDevice,
		     Style,
		     Count,
		     lpPoints,
                     pDC->pPPen,
                     pDC->pPBrush,
                     &pDC->phDrwMode,
                     NULL); 			// nothing to clip
    else if (((GDIINFO *)pDC->pPDeviceBlock)->dpClip & CP_REGION)
        result = (*(pDC->pLDevice->OEMOutput))
            	   (pDC->lpPDevice,
		    Style,
		    Count,
		    lpPoints,
                    pDC->pPPen,
                    pDC->pPBrush,
                    &pDC->phDrwMode,
    		    (LPRECT)pRaoClip);
    else {
        if (pRaoClip->rgnSize != sizeof(RGN)) {
	
	
	    if (lprcClip) {
              State.rgsInterRect = *lprcClip;
            } else {
              State.rgsInterRect = pRaoClip->rgnBBox;		    
            }
    
	    
            State.rgsInterRect.left   -= pDC->PenWidthX;
            State.rgsInterRect.top    -= pDC->PenWidthY;
	    State.rgsInterRect.right  += pDC->PenWidthX;
            State.rgsInterRect.bottom += pDC->PenWidthY;
            State.rgsHRgn  = pDC->hRaoClip;
	    State.rgsFlags = WALKDOWN + WALKRIGHT + DOINTERSECTION +STARTWALK;

#pragma message("address of local variable taken intentionally. [kensy]")
            while (RgnWalk(&State)) {	// code originally known as PolyOutput
                result = (*(pDC->pLDevice->OEMOutput))
			     (pDC->lpPDevice,
			     Style,
			     Count,
			     lpPoints,
                    	     pDC->pPPen,
                    	     pDC->pPBrush,
                    	     &pDC->phDrwMode,
                             &State.rgsRetRect);
		if (pDC->globalDCFlags & (LVBEnable|BoundsEnable))
		    LVBUnion(pDC, State.rgsRetRect.left, State.rgsRetRect.top,
			    State.rgsRetRect.right, State.rgsRetRect.bottom);
            }
        }
        else {
            result = (*(pDC->pLDevice->OEMOutput))
            		 (pDC->lpPDevice,
			 Style,
			 Count,
			 lpPoints,
                	 pDC->pPPen,
                	 pDC->pPBrush,
                	 &pDC->phDrwMode,
                	 &pRaoClip->rgnBBox);

	    if (pDC->globalDCFlags & (LVBEnable|BoundsEnable))
	        LVBUnion(pDC, pRaoClip->rgnBBox.left, pRaoClip->rgnBBox.top,
			pRaoClip->rgnBBox.right, pRaoClip->rgnBBox.bottom);
        }
    }
    return result;
}
