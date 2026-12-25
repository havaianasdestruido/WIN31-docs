//----------------------------------------------------------------------------//
// Filename:	dump.c							      //
//									      //
// Segment:	Dump							      //
//									      //
//  Dump converts GDI format bitmaps to printer raster graphics format	      //
//  Also see hcDump.c for huge color dump.				      //
//									      //
// In addition this segment makes references to:			      //
//									      //
// Created: 3/8/90	    Lin Shaw					      //
//  6/29/90	    Moved SelectColor to physical.c	      Lin Shaw	      //
//  7/11/90	    Changed Transpose to call bmTranspose     t-andal	      //
//  7/14/90	    Changed UnInterlace to call bmUnInterlace t-andal	      //
//  7/19/90	    Modify for HP DeskJet (RES_DM_GDI format) Chien-Ho Chin   //
//  7/21/90	    Changed Dump to call RemoveBlack	      t-andal	      //
//  7/26/90         Replaced calls to GetScanAdr with calls   t-andal         //
//                    to GetNextSegment, and corresp. loops                   //
//  7/27/90         Replaced SetBound with Assembly version   t-andal         //
//  7/30/90         Replaced Invert with Assembly version     t-andal         //
//  8/01/90         Removed UnInterlace, put call to                          //
//                    IsVertBandWhite in to landscape code    t-andal         //
//  8/08/90	    Removed SetBoundingRect(), FindInterlace  LinS	      //
//----------------------------------------------------------------------------//

#include "generic.h"

//---------------------------------*Dump*-------------------------------------//
// Action:	dumps a band worth of graphics data to the printer
//		Transforms from GDI bitmap to printer's graphics format
//		Calls BlockOut once per raster row, i.e. Block.
//		BlockOut will take out white spaces from both ends of the raster row.
//		Will rotate bitmap if necessary
//
// History:	3/8/90	    Created Lin Shaw
//----------------------------------------------------------------------------//

VOID FAR PASCAL Dump(lpdv)
LPDV	lpdv;
{
    short   iScan, fFunc;
    short   nPins, WidthBytes, BytesPerNPins, BytesPerPinPass, blocklen;
    short   BandWidth, BandHeight, y;
    short   iPlane, nPlanes;	    // number of planes, and for loop index
    short   i, interlace;	    // number of interlace passes and index
    short   WidthPlanes;
    LPSTR   lpBuf, lpBmpBits, lpBmp;
    LPSTR   lpBufTmp;
    LPSTR   lpBlackBuf;
    LPSTR   lpk, lpr;
    BOOL    fPlaneWhite[COLORPLANES], fAnyPlaneWhite, fHuge;
    WORD    wScanlinesPerSeg;
    WORD    wHorizBandBytes;
    WORD    wNextSeg;
    WORD    wSegmentInc;

    // check if Dump() requires call-back.
    if (lpdv->fnCallback.fnOEMDump != NULL)
	{
	POINT ptCursor;

	// make a copy of the current cursor position so mini driver
	// will never corrupt PDEVICE content by accident.
	ptCursor = lpdv->ctl.ptCursor;
	(lpdv->fnCallback.fnOEMDump)(lpdv, (LPPOINT)&ptCursor,
			  lpdv->fMode & PF_LANDSCAPE ? CB_LANDSCAPE : 0);
	lpdv->ctl.ptCursor = ptCursor;

	return;
	}

    fFunc = lpdv->Resolution.fDump;

#ifdef DIB_BRUTE
    if(lpdv->fMode & PF_DIB_BRUTE)
    {
        if(lpdv->Resolution.sNPins == 1)
            LaserDibDump(lpdv);
        else
            DotMatrixDibDump(lpdv);
        return;
    }
#endif
    // process GDI bitmap format - for laser printers
    if (fFunc & RES_DM_GDI)
	{
	LaserDump(lpdv);
	return;
	}

    WriteChannel(lpdv, CMD_RES_BEGINGRAPHICS);

    // dotmatrix format

    fHuge = lpdv->bmHdr.bmSegmentIndex > 0;

    // process huge color bitmap in a separate routine, in separate code segment
    if (fHuge && lpdv->bmHdr.bmPlanes == COLORPLANES)
	{
	HcDump(lpdv);
	return;
	}

    if (!lpdv->hBuf)
	{
	DBMSG("UNIDRV:Dump(): hBuf is null.\n");
	return;
	}
    if (lpdv->bmHdr.bmPlanes == COLORPLANES && !lpdv->hBlackBuf)
	{
	DBMSG("UNIDRV:Dump(): hBlackBuf is null when printing color graphics.\n");
	return;
	}

    lpBuf = GlobalLock(lpdv->hBuf);
    nPins = lpdv->Resolution.sNPins;
    lpBmpBits = lpdv->bmHdr.bmBits;
    BytesPerNPins = lpdv->ctl.sBytesPerNPins;
    BytesPerPinPass = lpdv->ctl.sBytesPerPinPass;
    interlace = BytesPerNPins / BytesPerPinPass;
    blocklen = lpdv->bf.wBlockLen / interlace;
    WidthPlanes = lpdv->bmHdr.bmWidthPlanes;
    WidthBytes = lpdv->bmHdr.bmWidthBytes;
    BandHeight = lpdv->bmHdr.bmHeight;
    wScanlinesPerSeg = lpdv->bmHdr.bmScanSegment;
    wHorizBandBytes = lpdv->bf.wBlockLen;
    wSegmentInc = lpdv->bmHdr.bmSegmentIndex;

    // allocate extra buffer to process color
    if ((nPlanes = lpdv->bmHdr.bmPlanes) == COLORPLANES)
	lpBlackBuf = GlobalLock(lpdv->hBlackBuf);

    // Portraite, or can rotate graphics...
    if (lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE)
	{
	short	sYOffset = lpdv->ctl.ptOffset.y ;

	// portrait small color or huge b/w
	BandWidth = WidthBytes << 3;
	if (fHuge)
	    wNextSeg = wScanlinesPerSeg;
	else
	    wNextSeg = BandHeight;

	for (iScan = 0;;)
	// increment & check at end of loop (iScan += nPins, iScan < BandHeight)
	    {
	    fAnyPlaneWhite = FALSE;

	    // Check each plane for all white, then transpose if necessary
	    for (iPlane = 0; iPlane < nPlanes; iPlane++)
		{
		if ((fPlaneWhite[iPlane] =
			IsHorizBandWhite(lpBmpBits + WidthPlanes * iPlane,
					 wHorizBandBytes)))
		    fAnyPlaneWhite = TRUE;
		else
		    Transpose(lpdv, lpBmpBits + WidthPlanes * iPlane,
				WidthBytes * interlace);
		}

	    // take out black from this mini-band
	    if (nPlanes != BLACKPLANE && !fAnyPlaneWhite)
		RemoveBlack(lpBmpBits,lpBlackBuf,WidthPlanes,wHorizBandBytes);

	    // output each block
	    for (i = 0; i < interlace; i++)
		for (iPlane = nPlanes; iPlane >= 0; --iPlane)
		    {
		    // process black
		    if (!iPlane)
			{
			if (fAnyPlaneWhite)
			    // skip if any plane all white (means no black)
			    continue;
			lpBmp = lpBlackBuf;
			}
		    else
			{
			if (fPlaneWhite[iPlane - 1])
			    // skip if this plane all white
			    continue;
			lpBmp = lpBmpBits + WidthPlanes * (iPlane - 1);
			}

		    if (nPlanes == BLACKPLANE)
			iPlane = 0;

		    BlockOut(lpdv, 0, sYOffset + iScan + i,
				lpBmp + blocklen * i, blocklen, iPlane);
		    } // end for iPlane

	    if ((iScan += nPins) >= BandHeight)
		break;

	    if (iScan == wNextSeg)
		{
		lpBmpBits = GetNextSegment(lpBmpBits,wSegmentInc);
		wNextSeg += wScanlinesPerSeg;
		}
	    else
		lpBmpBits += wHorizBandBytes;

	    }	// end for iScan
	}   // end else portrait
    else
	{
	short	sXOffset = lpdv->ctl.ptOffset.x ;

	// landscape small color or huge b/w
	BandWidth = lpdv->bmHdr.bmWidth;

	// process each sub-band
	for (y = 0; y < BandWidth; y += nPins)
	    {
            fAnyPlaneWhite = FALSE;

            if (fHuge)
                // Black & white huge bitmap
                {
                if (fPlaneWhite[0] = IsVertBandWhite(lpBmpBits, y/8, 
                                        BytesPerNPins, WidthBytes, BandHeight,
                                        wScanlinesPerSeg, wSegmentInc))
                    continue;
                if (interlace > 1)
                    bmUnInterlace(lpBmpBits, y/8, BytesPerNPins, 
                                  BytesPerPinPass, WidthBytes, BandHeight, 
                                  wScanlinesPerSeg, wSegmentInc);
                }
            else
                // Small bitmap
                // Check each plane for all white, uninterlace only if necessary
                for (iPlane = 0; iPlane < nPlanes; iPlane++)
                    {
                    if (fPlaneWhite[iPlane] =
                        IsVertBandWhite(lpBmpBits + WidthPlanes * iPlane,
                                        y/8, BytesPerNPins, WidthBytes, BandHeight,
                                        BandHeight, 0))
                        fAnyPlaneWhite = TRUE;
                    else if (interlace > 1)
                        bmUnInterlace(lpBmpBits + WidthPlanes * iPlane,  y/8,
                                      BytesPerNPins, BytesPerPinPass,
                                      WidthBytes, BandHeight, BandHeight, 0);
                    }

            // take out black from this mini-band
	    if (nPlanes != BLACKPLANE && !fAnyPlaneWhite)
		{
		// go to the bottom of the landscape band, i.e. left
		// of the portrait image

		lpr = lpBmpBits + y/8 + WidthPlanes - WidthBytes;
		for (iScan = 0; iScan < BandHeight; iScan++)
		    {
		    lpk = lpBlackBuf + BytesPerPinPass * iScan;
		    for (i = 0; i < interlace; i++, lpk += blocklen)
			{
			RemoveBlack(lpr,lpk,WidthPlanes,BytesPerPinPass);
			lpr += BytesPerPinPass;
			}
		    lpr -= WidthBytes + BytesPerNPins;
		    }
		}

	    // re-order and output miniband:
	    for (i = 0; i < interlace; i++)
		{
		for (iPlane = nPlanes; iPlane >= 0; --iPlane)
		    {
                    if (!iPlane)
                        // process black
		        {
		        if (fAnyPlaneWhite)
		            // skip if any plane all white (means no black)
		            continue;
			lpBufTmp = lpBlackBuf + i * blocklen;
		        }
		    else
		        // process color planes
			{
			if (fPlaneWhite[iPlane - 1])
			    // skip if this plane all white
			    continue;

			// move to the back of the buffer
			lpBufTmp = lpBuf + blocklen;
			lpBmp = lpBmpBits + y/8 + WidthPlanes * (iPlane - 1)
				  + i * BytesPerPinPass;
			if (fHuge)
			    wNextSeg = wScanlinesPerSeg;
			else
			    wNextSeg = BandHeight;

			for (iScan = 0;;)
			    {
			    lpBufTmp -= BytesPerPinPass;
			    Copy(lpBufTmp, lpBmp, BytesPerPinPass);

			    if ((++iScan) >= BandHeight)
				break;

			    if (iScan == wNextSeg)
				{
				lpBmp = GetNextSegment(lpBmp,wSegmentInc)
					  + y / 8 + i * BytesPerPinPass;
				wNextSeg += wScanlinesPerSeg;
				}
			    else
				lpBmp += WidthBytes;
			    }
			} // end else process color

		    // black and white
		    if (nPlanes == BLACKPLANE)
			iPlane = 0;

		    BlockOut(lpdv, 0, sXOffset + y + i, lpBufTmp, blocklen,iPlane);
		    } // end for iPlane
		} // end for interlace
	    } // end for y
	} // end if landscape

    GlobalUnlock(lpdv->hBuf);
    if (nPlanes == COLORPLANES)
	GlobalUnlock(lpdv->hBlackBuf);
DumpExit:

    WriteChannel(lpdv, CMD_RES_ENDGRAPHICS);
}


//------------------------------*BlockOut*------------------------------------//
//
// Action:	takes a block of raster data to feed one print head pass
//
// Side Effect: For Serial printers (MD_SERIAL bit set), output hardware text
//		which falls within the raster row
//
// History:	3/8/90	    Created Lin Shaw
//----------------------------------------------------------------------------//

short FAR PASCAL BlockOut(lpdv, x, y, lpBuf, len, color)
LPDV  lpdv;
short x;
short y;
LPSTR lpBuf;
short len;
short color;
{
    short BytesPerPinPass;
    short fFunc, noadjacent;
    short xbytes;
    BOOL  fCursor;
    short xdiff;

    // output text before this graphics band

    if (lpdv->fMDGeneral & MD_SERIAL)
	// output all character string before this line of graphics
	if ((lpdv->fMode & PF_ANYTEXT_BAND) && !chLineOut(lpdv, y << lpdv->Resolution.ptScaleFac.y))
		lpdv->fMode  &= ~PF_ANYTEXT_BAND;

    BytesPerPinPass = lpdv->ctl.sBytesPerPinPass;

    fFunc = lpdv->Resolution.fBlockOut;

    // using bounding rectangle or bounding from both ends?
    // if (!(lpdv->Resolution.fDump & FNF_DM_BOUNDING_RECT)) Removed 8/22/90 LinS

    // strip out all the white spaces from both ends
    // calculate new x position, and len (SetBound returns byte boundary)
    xbytes = NewSetBound(&lpBuf, &len, fFunc, 0xFFFF);

    // convert xbytes to nearest (lower) BytesPerPinPass boundary:
    x += xbytes / BytesPerPinPass;

    // adjust len and lpBuf to accomodate above truncation:
    // take the remainder
    xbytes = xbytes % BytesPerPinPass;
    len += xbytes;
    lpBuf -= xbytes;

    // convert len to nearest (higher) BytesPerPinPass boundary:
    if (xbytes = (len % BytesPerPinPass))
	len += BytesPerPinPass - xbytes;
    if (!len)
	return 0;

    // move to the position of the scanline (block).
    YMoveto(lpdv, y, YM_GRAPHICS);

    // move as close as possible to the beginning of the scanline.
    // This will make sure that the stripped leading blanks can indeed
    // be bypassed via X-move. If not, back up the non-passable bytes
    // and they will be inverted later.
    if (xdiff = XMoveto(lpdv, x, XM_GRAPHICS))
	{
	x -= xdiff;
	xbytes = xdiff * BytesPerPinPass;
	lpBuf -= xbytes;
	len += xbytes;
	}

    SelectColor(lpdv, color);

    // invert black <==> white
    Invert(lpBuf, len);

    // supress birectional printing before graphics
    if (fFunc & RES_BO_UNIDIR)
	WriteChannel(lpdv, CMD_CM_UNI_DIR);

    // do not allow consecutive bits to be set
    if (fFunc & RES_BO_NO_ADJACENT)
	ResetAdjacent(lpBuf, len, BytesPerPinPass);

    // the following bits stripping code is adapted from LaserBlockOut
    // routine written by PeterWo.
    {
    short   remain, EndPos, sMinSkip;
    BOOL    bStripInternal;
    LPBYTE  lpNewBufPos;
    short   last_remain;

    // Assertion:
    // (1) "len" is multiples of "BytesPerPinPass";
    // (2) "x" is where the cursor is actually positioned (after adjustment),
    //	   and "lpBuf" & "len" have been adjusted correcposndingly;
    // (3) The bitmap buffer has been inverted.

    last_remain = remain = len;
    // calculate EndPos in pixels, of course
    EndPos = x + len / BytesPerPinPass;
    bStripInternal = !(lpdv->Resolution.fCursor & RES_CUR_Y_POS_AUTO) &&
		     (fFunc & RES_BO_ENCLOSED_BLNKS) &&
		     lpdv->Resolution.sMinBlankSkip > BytesPerPinPass ;
    sMinSkip = lpdv->Resolution.sMinBlankSkip;

    for(lpNewBufPos = lpBuf ; remain ; lpBuf = lpNewBufPos)
	{
	// track where the next line segment should start.
	x = EndPos - remain / BytesPerPinPass;

	// move as close as possible to the beginning of the scanline.
	// For the first time entering the loop, XMoveto returns 0
	// because we have just done the move before entering the loop.
	if (xdiff = XMoveto(lpdv, x, XM_GRAPHICS))
	    {
	    xbytes = xdiff * BytesPerPinPass;
	    lpNewBufPos -= xbytes;
	    remain += xbytes;
	    lpBuf = lpNewBufPos;
	    if (remain >= last_remain)
		{
		DBMSG("Fatal Error: bad minimum blank skipping limit!");
		break;
		}
	    }

	if (bStripInternal)
	    {
            //  we can strip internal blanks only if the page can be
            //  accessed randomly.  This means arbitrary X and Y
            //  cursor movements are permitted in graphics mode.
	    // (why ???)

	    last_remain = remain;
	    len = stripBlanks((WORD)&lpNewBufPos, (PWORD)&remain, sMinSkip);

	    // Assertion: len > 0.

	    // make sure both "len" and "remain" are multiples of
	    // BytesPerPinPass.
	    if (xbytes = len % BytesPerPinPass)
		len += BytesPerPinPass - xbytes;
	    if (xbytes = remain % BytesPerPinPass)
		{
		remain += BytesPerPinPass - xbytes;
		lpNewBufPos -= (BytesPerPinPass - xbytes);
		}
	    }
	else
            remain = 0;    //  you may exit the loop.

	// Assertion: "len" is multiples of "BytesPerPinPass".
	if(len)
	    {
	    // for dot-matrix printers, there is no concept of graphics mode.
	    WriteChannel(lpdv, CMD_RES_SENDBLOCK, len / BytesPerPinPass);

            (lpdv->fnCallback.fnOEMGrxFilter)(lpdv, lpBuf, len);

            WriteChannel(lpdv, CMD_RES_ENDBLOCK);

	    // adjust the internal cursor position to match the CAP.
	    fCursor = lpdv->Resolution.fCursor;
	    if (fCursor & RES_CUR_X_POS_ORG)
		;
	    else if (fCursor & RES_CUR_X_POS_AT_0)
		//XMoveto(lpdv, 0, XM_UPDATE);
		// move to the physical 0 position
		XMoveto(lpdv, 0, XM_PHYSICAL | XM_UPDATE);
	    else
		// cusor is moved after printing graphics
		XMoveto(lpdv, len / BytesPerPinPass,
			XM_UPDATE | XM_RELATIVE | XM_GRAPHICS);

	    if (fCursor & RES_CUR_Y_POS_AUTO)
		YMoveto(lpdv, lpdv->Resolution.sNPins,
			YM_UPDATE | YM_RELATIVE | YM_GRAPHICS);
	    }
	}  //  end for loop
    }
    /* supress birectional printing before graphics */
    if (fFunc & RES_BO_UNIDIR)
	WriteChannel(lpdv, CMD_CM_UNI_DIR_OFF);

    // remember that font must be reseleted before this command is
    if (fFunc & RES_BO_RESET_FONT)
	//lpdv->ctl.sFont = 0;
	lpdv->ctl.sFont = -1;
}



//--------------------------*Transpose*---------------------------------------//
//
// Action:	Transpose a block of graphics data.  Used by Portrait dump.
//		Calls dmTranpose to transpose one for every 8 scanlines.
//		Re-arrange result and put back in source bitmap.
//
// History:	Created  6/26/90    Lin Shaw
//		Update	 7/11/90    t-andal: calls bmTranspose
//				    (leaves space for multiple BytesPerPinPass)
//----------------------------------------------------------------------------//

VOID FAR  PASCAL Transpose(lpdv, lpSrc, BandWidth)
LPDV	lpdv;
LPSTR	lpSrc;
WORD	BandWidth;
{
    short   BytesPerPinPass;
    WORD    n;	// loop counter, may be greater than 32K 7/06/90
    LPSTR   lpTmp;
    WORD    BandWidthBits;

    BandWidthBits = BandWidth << 3;
    BytesPerPinPass = lpdv->ctl.sBytesPerPinPass;

    lpTmp = GlobalLock(lpdv->hBuf);

    for (n = 0; n < BytesPerPinPass; n++)
	{
	// transpose 8 scanlines each time
	bmTranspose(lpSrc + BandWidthBits * n,
		    lpTmp + n,
		    BandWidth,
		    BytesPerPinPass - 1);
	}

    // Put transposed data back to lpTransSrc

    Copy(lpSrc, lpTmp, BandWidthBits * BytesPerPinPass);

    GlobalUnlock(lpdv->hBuf);
}
