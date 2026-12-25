//----------------------------------------------------------------------------//
// Filename:	Bitblt.c						      //
//									      //
// Segment:	GRAPH							      //
//									      //
// GDI interface routines in this segment are:				      //
//									      //
// Pixel()	   Exported to Mini Drivers @9				      //
// Output()	   Exported to Mini Drivers @8				      //
// ScanLR()	   Exported to Mini Drivers @12 			      //
//									      //
// Local subroutines defined in this segment are:			      //
//									      //
// none 								      //
//									      //
// In addition this segment makes references to:			      //
//									      //
// fake()   from graph segment						      //
//									      //
// Created: 3/1/90							      //
//									      //
//----------------------------------------------------------------------------//

#include "generic.h"
#include "dib.h"

short FAR PASCAL  GlPixel(lpdv, x, y, Color, lpDrawMode)
LPDV	lpdv;
short   x;
short   y;
long    Color;
long    lpDrawMode;
{
    LPBITMAP lpBmp;

    if (!(lpBmp = fake(lpdv, &x, &y)))
	    return TRUE;

    // bitmap device
    lpdv = FixDeviceBlock(lpdv);

    return (lpdv? lpdv->fnBrute.lpPixel: dmPixel)
	    (lpBmp, x, y, Color, lpDrawMode);

}

short FAR PASCAL  GlOutput(lpdv, style, count, lpPoints, lpPPen, lpBrush, lpDrawMode, lpCR)
LPDV	lpdv;		// --> to the destination
short	style;		// Output operation
short	count;		// # of points
LPPOINT lpPoints;	// --> to a set of points
long	lpPPen; 	// --> to physical pen
long	lpBrush;       // --> to physical brush
LPDRAWMODE lpDrawMode;	   // --> to a Drawing mode
LPRECT	lpCR;		// --> to a clipping rectange if <> 0
{
    short status = -1;
    HANDLE hPt = 0;
    RECT rcRect;
    LPBITMAP lpBmp;
    POINT   rgPt[CMAXPOINT];
    LPPBRUSH	lpPBrush;

//  if (style != OS_SCANLINES && style != OS_POLYLINE)
//	return status;

    // if this is our device
    if (lpdv->iType == BM_DEVICE)
	{
	register short i;
	register LPSHORT lppt;
	short	 xOffset, yOffset;

	if (!(lpdv->fMode & PF_ENUM_GRAPHICS))
	    {
	    lpdv->fMode |= PF_ANYGRX_PAGE;
	    return TRUE;
	    }

	if (lpdv->fMode & PF_DRAFT)
	    return TRUE;

	if (style == OS_SCANLINES || style == OS_POLYLINE)
	    {
	    xOffset = lpdv->ctl.ptOffset.x;
	    yOffset = lpdv->ctl.ptOffset.y;

	    // only need to transform points when there is xoffset or yoffset
	    if (xOffset || yOffset)
		{
		// check clipping rectangle
		lpCR = OffsetClipRect(lpCR, &rcRect, xOffset, yOffset);

		if (lpCR && IsRectEmpty(lpCR))
		    return 0;

		/* make our own copy of the points */
		if  (count > CMAXPOINT)
		    {
		    if (
		       !(hPt = (HANDLE) GlobalAlloc(GMEM_MOVEABLE, (long)(count * sizeof(POINT))))
		       )
			return FALSE;
		    lppt = (LPSHORT) GlobalLock(hPt);
		    }
		else
		    lppt =  (LPSHORT)rgPt;

		Copy((LPSTR)lppt, (LPSTR)lpPoints, count * sizeof(POINT));

		lpPoints = (LPPOINT) lppt;

		switch (style)
		    {
		    case OS_SCANLINES:
			lppt++;
			*lppt++ -= yOffset;

			// scanline end points
			if (xOffset)
			    {
			    i = (count << 1) - 2;
			    for (; i; --i)
				    *lppt++ -= xOffset;
			    }
			break;

		    case OS_POLYLINE:
			for (i = 0; i < count; i++)
			    {
			    *lppt++ -= xOffset;
			    *lppt++ -= yOffset;
			     }
			break;
		    }
		}
	    }

	lpdv->fMode |= PF_ANYGRX_BAND;

	lpBmp = (LPBITMAP)((LPSTR)lpdv + lpdv->oBruteHdr);
	}
    else
	lpBmp = (LPBITMAP)lpdv;

    lpdv = FixDeviceBlock(lpdv);

    switch (style)
	{
	case OS_BEGINNSCAN:
	    if (lpBrush)
		{
		lpPBrush = (LPPBRUSH) lpBrush;
		if (lpPBrush->fMode & DITHERBRUSH)
		    {
		    lpPBrush->bkColor = lpDrawMode->bkColor;
		    lpPBrush->TextColor = lpDrawMode->TextColor;
		    lpDrawMode->bkColor = (lpdv ? lpdv->dwPhysWhite: 0x3fffffff);
		    lpDrawMode->TextColor = (lpdv ? lpdv->dwPhysBlack: 0x0);
		    }
		}
	    break;

	case OS_ENDNSCAN:
	    if (lpBrush)
		    {
		    lpPBrush = (LPPBRUSH) lpBrush;
		    if (lpPBrush->fMode & DITHERBRUSH)
			{
			lpDrawMode->bkColor = lpPBrush->bkColor;
			lpDrawMode->TextColor = lpPBrush->TextColor;
			}
		    }
	    break;
	}

    if (lpBrush)
	lpBrush += sizeof(PBRUSH);

    status = (lpdv? lpdv->fnBrute.lpOutput: dmOutput)
		     (lpBmp, style, count, lpPoints, lpPPen, lpBrush,
		     lpDrawMode, lpCR);

    if (hPt)
	{
	GlobalUnlock(hPt);
	GlobalFree(hPt);
	}
exit:
    return status;
}


short FAR PASCAL GlScanLR(lpdv, x, y, Color, DirStyle)
LPDV	lpdv;
short	x;
short	y;
long	Color;
short   DirStyle;
{
    LPBITMAP lpBmp;

    if (!(lpBmp = fake(lpdv, &x, &y)))
	    return FALSE;

    lpdv = FixDeviceBlock(lpdv);

    return (lpdv? lpdv->fnBrute.lpScanLR: dmScanLR)
	    (lpBmp, x, y, Color, DirStyle);
}
