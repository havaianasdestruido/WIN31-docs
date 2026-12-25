/****************************Module*Header******************************\
*
* Module Name: gdisim.c
*
* nonresident top level simulation entry points.
*
* Routines:
* INTEGER FAR PASCAL ClipTest(DCTYPE *pDC, INTEGER x1, INTEGER y1,
*					   INTEGER x2, INTEGER y2)
* HPEN FAR PASCAL    GetVectorPen(HDD hDC)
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
\***********************************************************************/

#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gditype.inc"
#include    "gdiinfo.inc"
#include    "gdiobj.inc"
#include    "gdipen.inc"
#include    "gdibrush.inc"
#include    "gdipfont.inc"
#include    "gdidc.inc"
#include    "gdirgn.inc"
#include    "gdisim.inc"

HRGN    API CreateRectRgn(short, short, short, short);
short   API CombineRgn(HRGN, HRGN, HRGN, short);
HPEN    API CreatePen(short, short,DWORD);
HANDLE  API SelectObject(HDC, HANDLE);
BOOL    API DeleteObject(HANDLE);

/**************************Public*Routine*******************************\
* INTEGER FAR PASCAL ClipTest(DCTYPE *pDC, INTEGER x1, INTEGER y1,
*						    INTEGER x2, INTEGER y2)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Jul 28, 1991 by Murray Sargent III - conversion to based ptr for
*	region data, added prototypes
*  Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
\***********************************************************************/

INTEGER FAR PASCAL ClipTest(DCTYPE *pDC, INTEGER x1, INTEGER y1,
					 INTEGER x2, INTEGER y2)
{
    REGISTER BPRGN  pRectRgn, pRgn;
    INTEGER     sts = CLIPFLAG;
    HRGN        hRectRgn;

    pRgn = LMHtoBP(pDC->hRaoClip);
    if (pRgn->rgnSize == RECTRGNSIZE) {
	if (x1 >= pRgn->rgnBBox.left  &&
	    y1 >= pRgn->rgnBBox.top   &&
	    x2 <  pRgn->rgnBBox.right &&
	    y2 <  pRgn->rgnBBox.bottom)
	    sts = NOCLIPFLAG;
    }
    else if (pRgn->rgnSize > RECTRGNSIZE) {
        if (hRectRgn = CreateRectRgn(x1, y1, x2, y2)) {
            if (CombineRgn(hRectRgn, hRectRgn, pDC->hRaoClip, RGN_AND)
			== SIMPLEREGION) {
                pRectRgn = (BPRGN)LMHtoP(hRectRgn);
                if (pRectRgn->rgnBBox.left   == x1 &&
		    pRectRgn->rgnBBox.top    == y1 &&
		    pRectRgn->rgnBBox.right  == x2 &&
		    pRectRgn->rgnBBox.bottom == y2)
			sts = NOCLIPFLAG;
            }
            LocalFree(hRectRgn);
        }
    }
    return sts;
}


HPEN FAR PASCAL GetVectorPen(HDC hDC)
{
    DCTYPE   * pDC;
    HPEN    hPen, hOldPen;
    LONG    Color;

    pDC = (DCTYPE * )LMHtoP(hDC);

/*
    find out color of current brush
    */
    Color = (LONG)(((ILBRUSHBLK * )LMHtoP(pDC->hLBrush))->ilBrushOverhead.lbColor);

/* create a pen of the same color */
/* create the pen with a width of 0 instead of 1 to make things faster */
    if (!(hPen = CreatePen(LS_SOLID, 0, Color)))
        return(NULL);

/*
    force pen to be realised now by selecting it in
    */
    if (!(hOldPen = SelectObject(hDC, hPen)))
    {
        DeleteObject(hPen);
        return(NULL);
    }

/*
    select old pen back in and return new pen
    */
    return(SelectObject(hDC, hOldPen));
}
