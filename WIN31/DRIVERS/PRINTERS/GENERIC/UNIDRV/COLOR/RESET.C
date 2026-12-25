//----------------------------------------------------------------------------//
// Filename:	Reset.c 						      //
//									      //
// Enable() produces the GDIINFO structure and DEVICE structure.	      //
//									      //
// GDI interface routines in this segment are:				      //
//									      //
// Enable()	   Exported to Mini Drivers @5				      //
// Disable()	   Exported to Mini Drivers @4				      //
//									      //
// History:								      //
// 5/6/90:	Created by	Lin Shaw  [LinS]			      //
//----------------------------------------------------------------------------//

#define PRINTDRIVER
#include "print.h"
#include "gdidefs.inc"
WORD	FAR PASCAL AllocSelector(WORD);
WORD	FAR PASCAL FreeSelector(WORD);

short cSelector = 0;
//short ScratchSelector;
WORD ScratchSelector;

short FAR PASCAL dmEnable(lpGdiInfo, style, lpModel, lpPort, lpStuff)
GDIINFO FAR *lpGdiInfo;
short	style;
LPSTR	lpModel;
LPSTR	lpPort;
LONG	lpStuff;
{
	if (!cSelector++)
	    ScratchSelector = AllocSelector(0);

    // inquire info --> return the capabilities of the color library
    if (style & InquireInfo)
	{
	WORD  wVers;

	lpGdiInfo->dpNumColors = 8;
	lpGdiInfo->dpCurves = CC_NONE;
	lpGdiInfo->dpLines  = LC_NONE;
	lpGdiInfo->dpPolygonals = PC_SCANLINE,
	lpGdiInfo->dpText   = TC_RA_ABLE | TC_OP_STROKE | TC_CP_STROKE;
	lpGdiInfo->dpClip   = CP_NONE;

	wVers = LOWORD(GetVersion());
	if (LOBYTE(wVers) > 0x03 || (LOBYTE(wVers) == 0x03 && HIBYTE(wVers) > 0x00))
	    lpGdiInfo->dpRaster = RC_BIGFONT;
	else
	    lpGdiInfo->dpRaster = 0;

	lpGdiInfo->dpRaster |= RC_BITBLT | RC_BITMAP64;
	return sizeof(GDIINFO);
	}
    else
	{
    	return TRUE;
	}

}

short FAR PASCAL dmDisable(lpdv)
long  lpdv;
{
    if (!--cSelector)
	FreeSelector(ScratchSelector);

    return TRUE;
}
