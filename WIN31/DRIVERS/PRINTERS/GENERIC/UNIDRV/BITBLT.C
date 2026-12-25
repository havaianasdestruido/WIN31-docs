//----------------------------------------------------------------------------//
// Filename:	Bitblt.c						      //
//									      //
// Segment:	GRAPH							      //
//									      //
// GDI interface routines in this segment are:				      //
//									      //
// Bitblt()	   Exported to Mini Drivers @1				      //
//									      //
// Local subroutines defined in this segment are:			      //
//									      //
// none 								      //
//									      //
// In addition this segment makes references to:			      //
//									      //
// fake()   from physical.c (Graph segment)				      //
//									      //
// Created: 3/1/90							      //
//									      //
//----------------------------------------------------------------------------//

#include "generic.h"
#include "dib.h"

short FAR PASCAL GlBitBlt(lpdv, DstxOrg, DstyOrg, lpSrcDev, SrcxOrg, SrcyOrg, xExt,
		  yExt, lRop, lpBrush, lpDrawMode)
LPDV	    lpdv;	    // --> to destination bitmap descriptor
short	    DstxOrg;	    // Destination origin - x coordinate
short	    DstyOrg;	    // Destination origin - y coordinate
LPBITMAP    lpSrcDev;	    // --> to source bitmap descriptor
short	    SrcxOrg;	    // Source origin - x coordinate
short	    SrcyOrg;	    // Source origin - y coordinate
short	    xExt;	    // x extent of the BLT
short	    yExt;	    // x extent of the BLT
long	    lRop;	    // Raster operation descriptor
long	    lpBrush;	    // --> to a physical brush (pattern)
LPDRAWMODE  lpDrawMode;
{
    short status;
    LPBITMAP	lpBmp;
    LPPBRUSH	lpPBrush;

    // only allow memory bitmap as source DC since we are banding device
    if (lpSrcDev && lpSrcDev->bmType != PD_MEMORY)
	return 0;

    if (!(lpBmp = fake(lpdv, &DstxOrg, &DstyOrg)))
	return TRUE;

    lpdv = FixDeviceBlock(lpdv);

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
	lpBrush += sizeof(PBRUSH);
	}

    status = (lpdv ? lpdv->fnBrute.lpBitBlt: dmBitblt)
			(
			lpBmp,
			DstxOrg,
			DstyOrg,
			lpSrcDev,
			SrcxOrg,
			SrcyOrg,
			xExt,
			yExt,
			lRop,
			lpBrush,
			lpDrawMode
			);

	if (lpBrush)
	    {
	    if (lpPBrush->fMode & DITHERBRUSH)
		{
		lpDrawMode->bkColor = lpPBrush->bkColor;
		lpDrawMode->TextColor = lpPBrush->TextColor;
		}
	    }

    return status;
}
