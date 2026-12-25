//----------------------------------------------------------------------------//
// Filename:	HCdump.c						      //
//									      //
// Segment:	Dump							      //
//									      //
//  Dump converts GDI format bitmaps to printer raster graphics format	      //
//  Also see hcDump.c for huge color dump.				      //
//									      //
// GDI interface routines in this segment are:	None			      //
//									      //
// Local subroutines defined in this segment are:			      //
//									      //
// In addition this segment makes references to:			      //
//									      //
// Created: 3/8/90                                                            //
//  7/13/90     Add huge color bitmap dump for landscape                      //
//  7/21/90     Changed HcDump to call RemoveBlack in portrait and  t-andal   //
//                  ConvertColor in landscape                                 //
//  7/26/90     Replaced calls to GetScanAdr with calls             t-andal   //
//                  to GetNextSegment, and corresp. loops                     //
//  7/30/90     Added IsVertBandWhite check to landscape code       t-andal   //
//  8/01/90     Replaced call to UnInterlace with call to bmUnInterlace       //
//----------------------------------------------------------------------------//

#include "generic.h"
//----------------------------------------------------------------------------//
// Function:	HcDump(lpdv)
//
// Action:	dumps a band worth of graphics data to the printer
//		Transforms from GDI's Huge Color bitmap format to printer's
//		graphics format. Calls BlockOut once per raster row.
//		Color Huge bitmaps 3 colors are interlaced so that the nth
//		scanline of green follows nth scanline of red.
//
// Assume:	Huge, color bitmap
//
// History:	6/7/90 Created	Lin Shaw
//----------------------------------------------------------------------------//

VOID FAR PASCAL HcDump(lpdv)
LPDV lpdv;
{
    // huge bitmap, 3 color scanlines are interlaced
    // no need to check for huge format

    LPBITMAP	    lpBmp;
    short	    BandHeight, WidthBytes;
    short	    nPlanes, iPlane;
    short	    blocklen;
    short	    nPins, BytesPerNPins, BytesPerPinPass, i, interlace;
    short	    n, iScan;
    LPSTR	    lpBlackBuf;
    LPSTR	    lpBmpBits, lpBOBuf;
    short	    BandWidth;	    // number of pixels in a scanline including 
                                    // all three rgb scanlines and interlace
    LPSTR	    lpBuf;
    short	    y;		    // trace scan lines in landscape mode
    WORD            wScanlinesPerSeg;
    WORD            wHorizBandBytes;
    WORD            wNextSeg;
    WORD            wSegmentInc;

    lpBmp = &lpdv->bmHdr;
    lpBmpBits = lpBmp->bmBits;
    nPins = lpdv->Resolution.sNPins;
    WidthBytes = lpBmp->bmWidthBytes;
    nPlanes = lpBmp->bmPlanes;
    BytesPerNPins = lpdv->ctl.sBytesPerNPins;
    BytesPerPinPass = lpdv->ctl.sBytesPerPinPass;
    interlace = BytesPerNPins / BytesPerPinPass;
    blocklen = lpdv->bf.wBlockLen / interlace / nPlanes;
    wHorizBandBytes = lpdv->bf.wBlockLen;
    wSegmentInc = lpBmp->bmSegmentIndex;

    if (!lpdv->hBuf)
	{
	DBMSG("UNIDRV:HcDump(): hBuf is null.\n");
	return;
	}
    if (!lpdv->hBlackBuf)
	{
	DBMSG("UNIDRV:HcDump(): hBlackBuf is null.\n");
	return;
	}

    // allocate extra buffers to process color
    lpBlackBuf = GlobalLock(lpdv->hBlackBuf);
    lpBuf = GlobalLock(lpdv->hBuf);

    if (lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE)
	{
	// portrait huge color bitmap
	short	sYOffset = lpdv->ctl.ptOffset.y ;

        // use logical number of scans per segment and band height, since each 
        // loop pass processes one logical scan line (= nPlanes physical scan lines)
        BandHeight = lpBmp->bmHeight;
        wScanlinesPerSeg = lpBmp->bmScanSegment;

    	for (iScan = 0, wNextSeg = wScanlinesPerSeg;;)
    	// increment & check at end of loop (iScan += nPins, iScan < BandHeight)
	    {
            // skip band if all white
	    if (!IsHorizBandWhite(lpBmpBits, wHorizBandBytes))
		{
	        for (n = 0; n < nPins; n++)
                    RemoveBlack(lpBmpBits + WidthBytes * nPlanes * n, 
			        lpBlackBuf + n*WidthBytes, WidthBytes, WidthBytes);

	        //
	        // transpose the band
	        //
	        // color scanlines are interlaced, not separate planes

	        // Transpose black
	        Transpose(lpdv, lpBlackBuf, WidthBytes * interlace);

	        // Transpose colors
	        Transpose(lpdv, lpBmpBits, WidthBytes * interlace * nPlanes);
	        // output each block
	        // process colors first, black last
	        for (i = 0; i < interlace; i++)
	            for (iPlane = nPlanes; iPlane >= 0; --iPlane)
		        {
		        // process black
		        if (iPlane)
		            lpBOBuf = lpBmpBits 
				    + WidthBytes * lpdv->Resolution.sPinsPerPass
			                         * (iPlane-1)
			            + blocklen * i * nPlanes;
		        else
		            lpBOBuf = lpBlackBuf + blocklen * i;

			BlockOut(lpdv, 0, sYOffset + iScan + i,
				 lpBOBuf, WidthBytes * lpdv->Resolution.sPinsPerPass,
					// above length == blocklen ???
                                 iPlane);
		        }
                } // end if (!IsHorizBandWhite)

            if ((iScan += nPins) >= BandHeight)
                break;

            if (iScan == wNextSeg)
                {
                lpBmpBits = GetNextSegment(lpBmpBits,wSegmentInc);
                wNextSeg += wScanlinesPerSeg;
                }
            else
                lpBmpBits += wHorizBandBytes;

	    } // end for iScan
	} // end if portrait
    else
	{
	short	sXOffset = lpdv->ctl.ptOffset.x ;

	// landscape huge color bitmap
	BandWidth = lpdv->bmHdr.bmWidth;

        // use physical number of scans per segment and band height
        wScanlinesPerSeg = lpBmp->bmScanSegment*nPlanes;
        BandHeight = lpBmp->bmHeight*nPlanes;

	// process each mini-band (consists of nPins scanlines)
	for (y = 0; y < BandWidth; y += nPins)
	    {
            // check this miniband (vertical in memory, will be rotated for
            // printer output) for all white, skip processing if so
            if (IsVertBandWhite(lpBmpBits, y/8, BytesPerNPins, WidthBytes,
                                BandHeight, wScanlinesPerSeg, wSegmentInc))
                continue; 

	    if (interlace > 1)
                bmUnInterlace(lpBmpBits, y/8, BytesPerNPins, BytesPerPinPass,
                              WidthBytes, BandHeight, wScanlinesPerSeg, wSegmentInc);

            ConvertColor(lpBmp, lpBlackBuf, lpBuf, y/8, blocklen,
                         BytesPerPinPass, interlace);
		             
	    // output bitmap
	    for (i = 0; i < interlace; i++)
		for (iPlane = nPlanes; iPlane >= 0; --iPlane)
		    {
		    if (iPlane)
			lpBOBuf = lpBuf + i * blocklen * nPlanes +
					  (iPlane - 1) * blocklen;
		    else
			lpBOBuf = lpBlackBuf + i * blocklen;
		    BlockOut(lpdv, 0, sXOffset + y + i, lpBOBuf,
			     blocklen, iPlane);
		    }
	    } // end for y
	} // end else landscape
    GlobalUnlock(lpdv->hBlackBuf);
    GlobalUnlock(lpdv->hBuf);

}
