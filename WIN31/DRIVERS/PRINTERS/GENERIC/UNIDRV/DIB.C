//----------------------------------------------------------------------------//
//  Module Name: dimap
//
//  Device Independet Bitmap
//
//  Created: May 14, 1990
//  Author:  Lin Shaw [LinS]
//
//  Copyright (c) 1990 Microsoft Corporation
//
//
//----------------------------------------------------------------------------//
#include "generic.h"
#include "dib.h"
#define DIB_SET     0			// External (DIB) to internal (RGB)
#define DIB_GET     1			// Internal (RGB) to external (DIB)


//----------------------------------------------------------------------------//
// CreateDIBitmap
//
// Does nothing, just return 0.  Not supported
//
// History:
// Created:	May 14, 1990 - Lin Shaw [LinS]
//----------------------------------------------------------------------------//

short FAR PASCAL GlCreateDIBitmap()
{
    return 0;
}


short FAR PASCAL GlDeviceBitmapBits(lpdv, style, SrcY, SrcYE, lpDIBits,
				    lpDIBHdr, lpDrawMode, lpConvInfo)
LPDV    lpdv;     //  PDEVICE or Memory Dest Bitmap.
WORD		    style;
WORD		    SrcY;
WORD		    SrcYE;
LPSTR		    lpDIBits;
LPBITMAPINFOHEADER  lpDIBHdr;
LPDRAWMODE	    lpDrawMode;
LPSTR		    lpConvInfo;
{
    RECT  rcClip;

    if(style == DIB_GET || SrcYE < 0)
        return(-1);

    rcClip.left = 0;
    rcClip.right = (short)lpDIBHdr->biWidth;
    rcClip.top = SrcY;
    rcClip.bottom = SrcY + SrcYE;  //  this clipping rectangle won't
                                   //  really clip anything.
    
    return newDIBtoRGBbitmap(lpdv, 0, 0, (WORD)lpDIBHdr->biWidth, (WORD)SrcYE,
	0, (WORD)SrcY,
	(WORD)lpDIBHdr->biWidth, (WORD)SrcYE, lpDIBits, lpDIBHdr, lpDrawMode,
        (LPRECT)&rcClip, lpConvInfo, SRCCOPY_H);
}


short FAR PASCAL GlSetDIBitsToDevice(lpdv, DstX, DstY, SrcY, SrcYE,
			 lpClip, lpDrawMode, lpDIBits, lpDIBHdr, lpConvInfo)
LPDV		    lpdv;
WORD		    DstX;
WORD		    DstY;
WORD		    SrcY;
WORD		    SrcYE;
LPRECT		    lpClip;
LPDRAWMODE	    lpDrawMode;
LPSTR		    lpDIBits;
LPBITMAPINFOHEADER  lpDIBHdr;
LPSTR		    lpConvInfo;
{
    short	SrcX;
    short	SrcXE;

    if(lpdv->ctl.bOldPaintBrush &&
        (lpdv->Resolution.ptScaleFac.x || lpdv->Resolution.ptScaleFac.y))
        return(-1);   //  if old Paintbrush handles 300 dpi only!
                        //  returning (FALSE)  causes a retry using
                        //  a smaller band!

    SrcX = 0;
    SrcXE = (short) lpDIBHdr->biWidth;

    return newDIBtoRGBbitmap(lpdv, DstX, DstY, SrcXE, SrcYE, SrcX, SrcY,
	SrcXE, SrcYE, lpDIBits, lpDIBHdr, lpDrawMode, lpClip, lpConvInfo,
        SRCCOPY_H);

}


//----------------------------------------------------------------------------//
// GlStretchDIB
//
// History:
// Created:	Oct 15, 1990 - Lin Shaw [LinS]
// Total rewrite: Mar 1991 - PeterWo
//----------------------------------------------------------------------------//

int FAR PASCAL GlStretchDIB(lpdv, wSetGetMode, DstX, DstY, DstXE, DstYE,
		SrcX, SrcY, SrcXE, SrcYE, lpBits, lpDIBHdr,
		lpConvInfo, dwRop, lpbr, lpdm, lpClip)
LPDV		    lpdv;
WORD		    wSetGetMode;
WORD		    DstX, DstY, DstXE;
short		    DstYE;
WORD		    SrcX, SrcY, SrcXE, SrcYE;
LPSTR		    lpBits;		/* pointer to DIBitmap Bits */
LPBITMAPINFOHEADER  lpDIBHdr;		/* pointer to DIBitmap info Block */
LPSTR		    lpConvInfo; 	/* not used */
DWORD		    dwRop;
LPSTR		    lpbr;
LPDRAWMODE	    lpdm;
LPRECT		    lpClip;
{
    // test for all cases that we want GDI to simulate

    if (wSetGetMode == DIB_GET || DstYE < 0)
        return -1;

    return newDIBtoRGBbitmap(lpdv, DstX, DstY, DstXE, (WORD)DstYE, SrcX, SrcY,
    	SrcXE, SrcYE, lpBits, lpDIBHdr, lpdm, lpClip, 
        lpConvInfo, HIWORD(dwRop));
}
