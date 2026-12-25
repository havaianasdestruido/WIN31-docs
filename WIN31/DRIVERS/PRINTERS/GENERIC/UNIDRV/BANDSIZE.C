//----------------------------------------------------------------------------//
// Filename:	Bandsize.c						      //
//									      //
// Segment:	INIT							      //
//									      //
// Dynamically determine the bandsize.					      //
//									      //
// Shared subroutines defined in this segment are:			      //
//									      //
// Local subroutines defined in this segment are:			      //
//									      //
// In addition this segment makes references to:			      //
//									      //
// History:								      //
// 5/25/90:	Created     Lin Shaw [LinS]
// 6/07/90:	Added huge bitmap support				      //
// 6/26/90:	Bug fix, recalc maxband after bandheight is fixed
// 7/20/90	Called from Control(), not from Enable().
//----------------------------------------------------------------------------//

#include "generic.h"
#include "bandsize.h"

//----------------------------------------------------------------------------//
// Function:	GetBandFormat						      //
//									      //
// Action:	Fill BANDFORMAT structure with Band width, height and total   //
//		number of bands.					      //
//		Our constrains are that for regular bitmap, scanlines must
//		be word aligned and DIB must be dword aligned.	To make life
//		simple, we will make all bitmaps dword aligned.
//		In portrait, because our brush patterns are 8 X 8, we have to
//		make sure that bandheight is multiple of 8.
//
//		Allocate working buffers as needed:
//		    hBuf:      for shuffling rows, size == wBlockLen * bmPlanes
//		    hBlackBuf: for extracting black color, size == wBlockLen
//		    hTransBuf: for transposing in GDI format,
//				     size ==  wBlockLen * bmPlanes
//		    hCompressBuf:  for TIFF compression, size == "wBlockLen".
//
// History:	6/4/90 Created.     LinS				      //
//		11/19/90    Add DIB support, changed to dword alignment
//		LinS
//----------------------------------------------------------------------------//

BOOL   FAR  PASCAL GetBandFormat(lpdv)
LPDV	lpdv;
{
    LPBF	lpbf;
    LPBITMAP	lpBmp;
    short	sNPins;
    WORD	BandHeight;
    short	nScan;
    WORD	wMaxSegsPerBand;   // max # of 64K-segments per band
    WORD	wSegsPerPage;	   // size of whole page in 64k units
    WORD	nPlane, nWidth, nPixel;
    BOOL	bRotateBand;
    long	bandsize;
    POINT	ptRes;		   // printable area in GRAPHICS res. units
    BOOL	bUnidrvDump;

    lpbf = &lpdv->bf;
    lpBmp = &lpdv->bmHdr;
    bUnidrvDump = (lpdv->fnCallback.fnOEMDump == NULL);
#if 0
    // we don't want to substitute bitmap fonts by device fonts later
    // in ExtTextOut. It's just too much work for little gain.
    // Bitmap fonts will be printed as they are, though there is no
    // graphics output for vector fonts or other output calls.
    // Also, DRAFTMODE escape may be called after STARTDOC.
    // So, we still need to allocate the bitmap buffer in case of
    // draft mode.

    if (lpdv->fMode & PF_DRAFT)
	{
	lpbf->sBandWidth = lpdv->pfPaper.ptRes.x;
	lpbf->sBandHeight = lpdv->pfPaper.ptRes.y;
	lpbf->sMaxBand = 1;
	lpBmp->bmWidth = 0;
	lpBmp->bmHeight = 0;
	lpBmp->bmWidthBytes = 0;
	lpBmp->bmWidthPlanes = 0;
	return 1;
	}
#endif

    bRotateBand = !(lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE);
    lpdv->ctl.sBytesPerPinPass = (lpdv->Resolution.sPinsPerPass + 7) >> 3;

    sNPins = lpdv->Resolution.sNPins;
    lpdv->ctl.sBytesPerNPins = (sNPins + 7) >> 3;

    // setup bitmap format
    // will need to take nPixel into consideration
    nPixel = lpBmp->bmBitsPixel;
    nPlane = lpBmp->bmPlanes;

    // convert printable area from TEXT units to GRAPHICS units.
    ptRes.x = lpdv->pfPaper.ptRes.x >> lpdv->Resolution.ptScaleFac.x;
    ptRes.y = lpdv->pfPaper.ptRes.y >> lpdv->Resolution.ptScaleFac.y;

    // LinS 12/13/91 bmScanSegment can be 0! for 360 X 360 dpi
    // color printer we cannot support width > 10.1 inch!!!

    nWidth = ((WORD)0xffff / lpdv->ctl.sBytesPerNPins / nPlane) & 0xfffe0;

    if (nWidth < (bRotateBand? ptRes.y: ptRes.x))
	{
	PrintMsg(lpdv->hUnidrv, lpdv->aDeviceName, IDS_MSG_TOOWIDE, 0, MB_OK);

	if (bRotateBand)
	    ptRes.y = nWidth;
	else
	    ptRes.x = nWidth;
	}

    // do not support bitmaps > 64k for Real mode
    if (RealMode)
	wMaxSegsPerBand = 1;
    else
	{
	WORD	wFreePhysPages;

	// GetFreeMemInfo() returns # of unlocked PHYSICAL pages in lower word.
	// OK for win3.1 ???

	wFreePhysPages = StandardMode ?  GetFreeSpace(0) >> 12 :
					 LOWORD(GetFreeMemInfo());

	// allocate about 30% of the first 1MB available physical memory and
	// 50% of anything above 1MB.

	wMaxSegsPerBand = ( wFreePhysPages > 256 ?
			       76 + (wFreePhysPages - 256) >> 1 :
			       (wFreePhysPages * 3) / 10
			  ) >> 4;

	// restrict band size to be at most 16 segments (i.e. 1M bytes)
	// because: (1) in standard mode, the largest memory block permitted
	// by Windows is 1M bytes; (2) for a typical HPPCL/300 dpi/8"x 11"
	// configuration, the bitmap for the whole page is about 15.2 x 64K.

	if (wMaxSegsPerBand > 16)
	    wMaxSegsPerBand = 16;
	else if (!wMaxSegsPerBand)
	    wMaxSegsPerBand = 1;
	}

    if (IsVer31())
	{
	DWORD	    dwApp;

	dwApp = GetAppCompatFlags(0);

	if (lpdv->fMode & PF_PCL4)
	   {
	    if (dwApp & GACF_FORCETEXTBAND)
		lpdv->bf.bForceTextBand = 1;

	    // word perfect does not know how to print to multiple graphics bands
	    // in landscape mode for series II printers
	    if ((dwApp & GACF_ONELANDGRXBAND) && !(lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE))
		wMaxSegsPerBand = 16;
	    }
	else
	    // FreeLand cannot deal with dotmatrix drivers which enumerate
	    // only one band total
	    if (dwApp & GACF_MULTIPLEBANDS)
		lpdv->fMode |= PF_MULTIPLEBANDS;
	}

#if 0
    // small band just means that enumerate at least 2 bands, 1/9/92 LinS
    // This will over-ride App Compatility flag
    if (lpdv->fMode & PF_MULTIPLEBANDS)
	wMaxSegsPerBand = 1;
#endif

    // make sNPins LCM of physical nPins and 8, for brush alignment
    while (sNPins & 0x7)
	sNPins <<= 1;

    // will rotate the band
    if (bRotateBand)
	{
	// turn sNPins into LCM of 32 and physical NPins
	while (sNPins & 0x18)
	    sNPins <<= 1;

	lpBmp->bmHeight = ptRes.y;

	// GDI format, must ensure the bmHeight is multiple of 8 (7/23/90)
	// That is, if necessary, throw away at most 7 rows of bits at the
	// bottom of the LANDSCAPE bitmap.
	// LinS, 12/23/91, We can't just throw away 7 rows of bits at the bottom!!!
	// We need to deliver the bitmap which we reported in GDIINFO.dpHorizRes.
	// round up to be multiple of 8 since our ldump code depends on this.
	// Also fixed control.c to make sure we don't report band size larger
	// then printable region.

	if (lpdv->Resolution.fDump & RES_DM_GDI)
	    lpBmp->bmHeight = (lpBmp->bmHeight + 7) & 0xfff8;

	nScan = ptRes.x;

	nWidth = lpBmp->bmHeight >> 3;
	}
    else
	{
	lpBmp->bmWidth = ptRes.x;
	// dword aligned
	lpBmp->bmWidthBytes = (lpBmp->bmWidth + 0x1f) >> 5 << 2;
	nScan = ptRes.y;

	nWidth = lpBmp->bmWidthBytes;
	}

    // number of segments needed to do it in one single band
    wSegsPerPage = HIWORD((DWORD)nScan * nWidth * nPlane * nPixel);

    // estimate total number of bands
    lpbf->sMaxBand = wSegsPerPage / wMaxSegsPerBand + 1;

    if (lpdv->fMode & PF_MULTIPLEBANDS)
	// force multiple bands
	if (lpbf->sMaxBand == 1)
	    lpbf->sMaxBand++;

    //lpbf->sMaxBand = (wSegsPerPage + wMaxSegsPerBand - 1) / wMaxSegsPerBand;
    // wrong! what if band occupies < 64k ? then sMaxBand is zero.

    // Always set AhIncr in bmSegmentIndex, even for bitmaps < 64K

    lpBmp->bmSegmentIndex = AhIncr;

    for (;;lpbf->sMaxBand++)
	{
	BandHeight = (nScan + lpbf->sMaxBand - 1) / lpbf->sMaxBand;

//	  if (BandHeight < sNPins)
//	      break;

	// ensure BandHeight is multiple of sNPins
	BandHeight = ((BandHeight + sNPins - 1) / sNPins) * sNPins;

	if (bRotateBand)
	    {
	    // sNPins has been made a multiple of 16, so we are guaranteed
	    // that bmWidth is multiple of 16, i.e. align on word boundary.

	    lpBmp->bmWidth = BandHeight;
	    lpBmp->bmWidthBytes = BandHeight >> 3;
	    }
	else
	    lpBmp->bmHeight = BandHeight;

	lpBmp->bmWidthPlanes= (long)lpBmp->bmWidthBytes * lpBmp->bmHeight * nPixel;

	bandsize = (long)lpBmp->bmWidthPlanes * nPlane;

	// Need not do this for DIB
	if (!(lpdv->fMode & PF_DIB_BRUTE))
	    // compute segment filler for huge bitmap
	    if (bandsize > 0x10000L)
		{
		// color scanlines are interlaced for huge bitmap
		lpBmp->bmScanSegment = (0x10000L) / (lpBmp->bmWidthBytes * nPlane);

		if (bRotateBand)
		    {
		    // Also, "bmScanSegment" must be multiples of 8 in order
		    // for the optimization in LaserDump() work correctly,
		    // i.e. ensure that "rcBound.bottom - rcBound.top" is a
		    // multiple of 8.
		    lpBmp->bmScanSegment &= 0xFFF8;
		    }
		else
		    {
		    // each ScanSegment must be multiple of sNPins;
		    lpBmp->bmScanSegment -= (lpBmp->bmScanSegment % sNPins);
		    }

		// find filler to fill 64 K
		lpBmp->bmFillBytes = 0x10000 - lpBmp->bmScanSegment * lpBmp->bmWidthBytes * nPlane;

		// recalc bandsize due to filler bytes in each segment
		bandsize += (long) (lpBmp->bmHeight / lpBmp->bmScanSegment) * lpBmp->bmFillBytes;

		// divides evenly, no need for filler bytes in the last segment
		if (!(lpBmp->bmHeight % lpBmp->bmScanSegment))
		    bandsize -= lpBmp->bmFillBytes;

		// hack to patch dmcolor.
		if (lpBmp->bmFillBytes)
		    bandsize += 2;
		}
	    else
		{
		// fake in order to get huge color bitmap format
		lpBmp->bmScanSegment = lpBmp->bmHeight;
		lpBmp->bmFillBytes = 0x10000 - lpBmp->bmWidthPlanes;
		}

	// want bandsize to be about 1/2 of total available memory
	// due to filler bytes, must retest this condition
	// we take the chance that "bandsize" rarely be just 64K size.

	if (HIWORD(bandsize) >= wMaxSegsPerBand && BandHeight > sNPins)
	    continue;

	// 6/26/90  recalc maxband based on bandheight
	lpbf->sMaxBand = (nScan + BandHeight - 1) / BandHeight;

	if (bRotateBand)
	    lpbf->wBlockLen = lpBmp->bmHeight * lpdv->ctl.sBytesPerNPins;
	else
	    lpbf->wBlockLen = lpBmp->bmWidthBytes * lpdv->Resolution.sNPins;

	if (bUnidrvDump && (lpdv->fColorFormat & DC_EXTRACT_BLK) )
	    lpdv->hBlackBuf = GlobalAlloc(GMEM_MOVEABLE, (LONG)(lpbf->wBlockLen));

	// 'hCompressBuf' is needed if the model supports TIFF compression
	if (bUnidrvDump && (lpdv->fMode & PF_SUPPORT_TIFF) )
	    lpdv->hCompressBuf =
			 GlobalAlloc(GMEM_MOVEABLE,(LONG)(lpbf->wBlockLen));

	lpbf->wBlockLen *= lpBmp->bmPlanes;

#ifdef DIB_BRUTE
	if(lpdv->fMode & PF_DIB_BRUTE)	    //	working with DIB  bitmaps
	    {
	    WORD  bufsize = 0x2000;

	    if(lpdv->Resolution.sNPins == 1)
		{
		WORD
		      DibWidth = lpBmp->bmWidth,
			  DibHeight = lpBmp->bmHeight;

		//  chose the largest of the three values
		DibWidth = (DibWidth + 7) & ~7;  //  round up to multiple of 8
		bufsize = (bufsize >= DibWidth) ? bufsize : DibWidth ;
		bufsize = (bufsize >= DibHeight) ? bufsize : DibHeight ;

		lpdv->hBuf = GlobalAlloc(GMEM_MOVEABLE, (LONG)bufsize);
		}
	    else  //  dot matrix printer
		{
		if(bRotateBand)
		    {
		    bufsize = (bufsize >= lpbf->wBlockLen) ?
					bufsize : lpbf->wBlockLen ;
		    lpdv->hBuf = GlobalAlloc(GMEM_MOVEABLE, (LONG)bufsize);
		    }
		else  // portrait mode
		    {
		    bufsize = lpbf->wBlockLen ;
		    lpdv->hBuf = GlobalAlloc(GMEM_MOVEABLE, (LONG)bufsize);
		    lpdv->hTransBuf = GlobalAlloc(GMEM_MOVEABLE, (LONG)bufsize);
		    }
		}
	    }
	else	//  working with GDI bitmaps
#endif
	    {
	    // 'hBuf" is not needed for portrait laser dump or
	    // if the mini driver takes care of Dump().
	    if (bUnidrvDump &&
		(!(lpdv->Resolution.fDump & RES_DM_GDI) ||
					 lpdv->fMode & PF_LANDSCAPE))
		lpdv->hBuf = GlobalAlloc(GMEM_MOVEABLE, (LONG)(lpbf->wBlockLen));

	    // 'hTransBuf' is needed only if we do landscape laser dump.
	    if (bUnidrvDump &&
		(lpdv->Resolution.fDump & RES_DM_GDI) && bRotateBand)
		lpdv->hTransBuf = GlobalAlloc(GMEM_MOVEABLE, (LONG)(lpbf->wBlockLen));
	    }

	// failed, keep going
	if (!(lpdv->hBitmap = GlobalAlloc(GMEM_MOVEABLE, (LONG)bandsize)))
	    {
	    FreeBandBuffers(lpdv);
	    if (BandHeight > sNPins)
		continue;
	    // else, failed to allocate the bitmap buffer.
	    }

	// everything is sucessfull
	break;
	}

    if (lpdv->hBitmap)
	{
	lpbf->sBandHeight   = lpBmp->bmHeight;
	lpbf->sBandWidth    = lpBmp->bmWidth;

	// lock bitmap down and move it close to fixed data segments because
	// it's going to be locked throughout the print job.
	lpdv->bmHdr.bmBits = GlobalLock(lpdv->hBitmap);

#ifdef DIB_BRUTE
	if (lpdv->fMode & PF_DIB_BRUTE)
	    {
	    LPBITMAPINFOHEADER lpInfo;

	    // fill DIBHdr

	    (LPBITMAPINFOHEADER) lpBmp->bmlpPDevice =
	    lpInfo = &(lpdv->dibInfo);
	    lpInfo->biSize = sizeof(BITMAPINFOHEADER);
	    lpInfo->biWidth = lpBmp->bmWidth;
	    lpInfo->biHeight = lpBmp->bmHeight;
	    lpInfo->biPlanes = 1;
	    lpInfo->biSizeImage = bandsize;
	    }
#endif
	// check if a separate text band should be enumerated.
	// There are 2 possibilities:
	//  - when the scale factor is not zero, no matter what's the
	//    current orientation; or:
	//  - the scale factor is zero but the printer cannot output
	//    graphics in the orientation of the logical page (i.e.
	//    requiring the driver to rotate the bitmap when printing
	//    in the landscape mode).
	// Implication:
	//	If the printer:
	//	    (1) has MD_SERIAL bit set; and
	//	    (2) cannot rotate bitmaps in the landscape mode,
	//	then, it cannot have hardware fonts in the landscape mode
	//	because text in hardware fonts has to be enumerated in a
	//	separate text band and saved in TOS structures (one list
	//	for the whole page). These strings may cross banding
	//	boundaries.
	//   We don't expect this case will ever occur.
	//
	// 04/15/91 (ZhanW) if the text output needs lookahead on a serial
	// printer, then we have to gather all the text on the page in
	// one place so we can do lookahead across the band boundaries.
	//
	// 08/29/91 (ZhanW) if the user asks explicitly for a separate
	//  text band, do so.
	//
	if (lpdv->Resolution.ptScaleFac.x != 0 ||
	    lpdv->Resolution.ptScaleFac.y != 0 ||
	    (lpbf->sMaxBand > 1 &&
	     (!(lpdv->fMDGeneral & MD_SERIAL) || lpdv->sLookAhead > 0)) ||
	    lpdv->bf.bForceTextBand > 0)
	    {
	    lpdv->fMode |= PF_SEPARATE_TEXT;
	    lpbf->sMaxBand++;
	    }

	lpdv->bmHdr.bmlpPDevice = (BYTE FAR *) lpdv;

	return TRUE;
	}
    else
	return FALSE;
}


//----------------------------------------------------------------------------//
// Function:	FreeBandBuffers 					      //
//									      //
// Action:	Free all the buffers allocated during GetBandFormat	      //
//									      //
// History:	11/14/90 Created.						//
//----------------------------------------------------------------------------//

VOID   FAR  PASCAL FreeBandBuffers(lpdv)
LPDV	lpdv;
{
    if (lpdv->hBitmap)
	{
	GlobalUnlock(lpdv->hBitmap);
	GlobalFree(lpdv->hBitmap);
	lpdv->hBitmap = 0;
	}
    if (lpdv->hBuf)
	{
	GlobalFree(lpdv->hBuf);
	lpdv->hBuf = 0;
	}
    if (lpdv->hBlackBuf)
	{
	GlobalFree(lpdv->hBlackBuf);
	lpdv->hBlackBuf = 0;
	}
    if (lpdv->hTransBuf)
	{
	GlobalFree(lpdv->hTransBuf);
	lpdv->hTransBuf = 0;
	}
    if (lpdv->hCompressBuf)
	{
	GlobalFree(lpdv->hCompressBuf);
	lpdv->hCompressBuf = 0;
	}
}
