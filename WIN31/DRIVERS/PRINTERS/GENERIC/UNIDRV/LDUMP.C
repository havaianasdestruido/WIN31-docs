//----------------------------------------------------------------------------//
// Filename:	ldump.c 						       //
//									      //
// Segment:	Dump							      //
//									      //
//  Dump converts GDI format bitmaps to laser printer format.		      //
//	ASSUME: NPINS == 1						      //
//									      //
// GDI interface routines in this segment are:	None			      //
//									      //
// Local subroutines defined in this segment are:			      //
//									      //
// In addition this segment makes references to:			      //
//									      //
// Created: 7/23/90	LinS
//	    8/01/90	LinS  Put in optimization to detect empty segments for
//			      both portrait and landscape		      //
//	    8/20/90	ZhanW Add LaserBlockOut().
//      1/10/91 PeterWo  major revision to LaserDump (optimizations)
//----------------------------------------------------------------------------//

#include "generic.h"
#define   BITSPERBYTE 8



//-------------------------*LaserBlockOut*------------------------------------//
//
// Action:	takes a block of raster data to feed one print head pass whose
//		height is 1 pixel. Optimize by eliminating white spaces from
//		the tail of the row and applying TIFF compression if available.
//		There are 2 cases:
//		(1) the raster data expands along the increasing X direction:
//			-----------------------> X
//			|   ====> raster data
//			|
//		     Y \/	    (e.x. HP PaintJet)
//
//		   After a scanline is printed, the CAP moves along
//		   increasing Y direction by 1.
//
//		(2) expand along increasing Y direction:
//			X
//		       /|\ 			(e.x. HP LaserJet old model)
//			|   ====> raster data
//			|
//			-----------------------> Y
//
//		   After a scanline is printed, the CAP moves along
//		   DECREASING X direction by 1.
//
//
// Side Effect: For Serial printers (MD_SERIAL bit set), output hardware text
//		which falls within the raster row
//
// History:
//  Created:   08/20/90    by Zhanbing Wu (ZhanW)
//			    Adopted from BlockOut() in "dump.c".
//  Modified:
//	       08/22/90     Assumes NPINS == 1 ---> BytesPerPinPass == 1.
//	       09/12/90     upgrade to new spec. (by ZhanW)
//	       09/18/90     add TIFF encoding code. (by ZhanW)
//	       11/09/90     add support for the old LaserJet bitmap rotation.
//			    (by ZhanW)
//----------------------------------------------------------------------------//



DWORD  FAR  PASCAL  l_mul(WORD, WORD);
WORD  FAR  PASCAL  l_div(DWORD, WORD);



//----------------------------------*LaserDump*--------------------------//
// Action:     Processes laser format dump.  i.e. each block has NPINS == 1
//             and each byte is 8 bits across.
//             This routine outputs one band of graphics data.
//
//
// History:        7/20/90 Created  Lin Shaw
// Created: 7/23/90        LinS        Only small bitmap
//                                Black and White only
//            7/24/90        ChChin        Work for huge bitmap - portrait only
//
//  01/09/91   PeterWo  backported from LaserDibdump and optimized to
//                      transpose arbitrary length strips (1 byte wide)
//                      in one call to TransposeBitmap()
//
//  01/30/92   LinS	Test for entire scanline line of white and avoid
//			Calling BlockOut.  For paintjet since it is RBG we
//			end up sending full scanline in 3 color planes or
//			a white scanline.  Since we are so close to ship
//			date, the same test is not done to landscape LJ case.
//
//  restrictions:  uncompressed,  rgb or B&W bitmaps - any size
//
//  Assumptions:  lpDibBits begins at start of segment
//----------------------------------------------------------------------------//
VOID NEAR PASCAL LaserDump(lpdv)
LPDV        lpdv;
{
    short   fFunct;
    LPBITMAP    lpBmHdr;
    LPBYTE  lpDibBits,      //  pointer to DIB  bitmap image
            lpCompBuf,      //  pointer to compression buffer
            lpOutputBuf,   lpTgtPos, lpSrcPos;
    WORD    xOffset, yOffset,   //  position of Band 
            DibWidthBits,  // width of DIB in bits
            aDibWidthBytes,
                // size of DIB scanline including alignment bytes
            eDibWidthBytes,
                // size of DIB scanline without alignment bytes
            nextScanOffset,   
                //  offset between two scanlines of the same color
            DibHeight,      //  # of scanlines in DIB
            color, nPlanes,     //  number of RGB planes in src bitmap
            ScansPerSeg,
            ahincr,             //  add this to selector to reach next one.
            LowScanLine, HighScanLine;
    BOOL    bRotateBand,    //  flag indicating print in landscape mode
            bRotate90;     // perform 90 degree rotation instead of 270


    xOffset = lpdv->ctl.ptOffset.x;
    yOffset = lpdv->ctl.ptOffset.y;
    bRotateBand = ((lpdv->fMode & PF_LANDSCAPE) &&
		   !(lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE));
    bRotate90 = lpdv->fMDGeneral & MD_LANDSCAPE_RT90;

    //------------ exit graphics before Cursor Move?-----------
    if (bRotateBand)   // need to print landscape 
    {
        lpdv->ctl.exitBeforeXmov = lpdv->fXMove & CM_XM_NO_LAN_GRX;
        lpdv->ctl.exitBeforeYmov = lpdv->fYMove & CM_YM_NO_LAN_GRX;
    }
    else  // portrait
    {
        lpdv->ctl.exitBeforeXmov = lpdv->fXMove & CM_XM_NO_POR_GRX;
        lpdv->ctl.exitBeforeYmov = lpdv->fYMove & CM_YM_NO_POR_GRX;
    }


    fFunct = lpdv->Resolution.fDump;
    lpBmHdr = &(lpdv->bmHdr);
    lpDibBits = lpBmHdr->bmBits;

    nPlanes = lpBmHdr->bmPlanes;
    DibWidthBits = lpBmHdr->bmWidth;
    eDibWidthBytes = (DibWidthBits + 7) >> 3;
    aDibWidthBytes = lpBmHdr->bmWidthBytes;     //  WORD  aligned
    DibHeight = lpBmHdr->bmHeight;
    ScansPerSeg = lpBmHdr->bmScanSegment;        //  this value is either
        //  the number of scans which fit per segment or DibHeight
        //  whichever is smaller.
    ahincr = lpBmHdr->bmSegmentIndex;
    nextScanOffset = nPlanes * aDibWidthBytes;

    LowScanLine = 0;
    HighScanLine = DibHeight;
        //  LowScanLine  refers to the Non White scanline in the DIB
        //  occupying lowest memory.  
        //  HighScanLIne is the Non White scanline occupying
        //  highest memory.

    lpCompBuf = lpdv->fMode & PF_SUPPORT_TIFF ?
                    GlobalLock(lpdv->hCompressBuf) : NULL;
    if(bRotateBand)
        lpOutputBuf = GlobalLock(lpdv->hBuf);
    //  for landscape 90 or 270 degree mode, we need one buffer 
    //  of size DibHeight * nPlanes bytes.
    //  no buffer is needed for portrait mode.

    if(bRotateBand && (fFunct & RES_DM_LEFT_BOUND) &&
        !(lpdv->fMode & PF_NO_Y_MOVE_CMD))
    {
        BOOL  fHeader = TRUE;  //  any continuous blocks of whitespace
                              //  are considered part of the header margin
        WORD    iScan, ScansPerBlock = ScansPerSeg;


        //  check each segment in the bitmap for pure whiteness
        //  (Scanline alignment bytes are set to White.)  
        //  Determine thereby the scanlines which form
        //  the upper and lower margins.  Set High and LowScanLine
        //  to crop out the margins.

        lpSrcPos = lpDibBits;

        for(iScan = 0 ; iScan < DibHeight ; iScan += ScansPerBlock)
        {
            BOOL fWhite;

            if(iScan)
            {
                register WORD    scansRemaining = DibHeight - iScan;

                lpSrcPos = GetNextSegment(lpSrcPos, ahincr);
                if(ScansPerBlock > scansRemaining)     //  change values 
                    //  to account for fact we are not using a full block!
                    ScansPerBlock = scansRemaining;
            }

            fWhite = IsHorizBandWhite(lpSrcPos, 
                                    ScansPerBlock * nextScanOffset);
            if (fHeader)    // block still part of top margin
            {
                if(fWhite)
                {
                    LowScanLine = iScan + ScansPerBlock;
                    continue;           /*  to end of for loop  */
                }
                fHeader = FALSE;
            }
            if (!fWhite)
                HighScanLine = iScan + ScansPerBlock;
        }  //  end for loop - all blocks processed

        if (fHeader)       // Everything is white
            return;
    }

    if(bRotateBand && bRotate90)  //  need to print landscape (Laserjet case)
    //  format with a 90 degree counter clockwise rotation from portrait
    //  algorithm used does not print the last (DibHeight % 8) scanlines 
    //    from DIB
    {
        LPBYTE      lpLowScanLine;  //  this points to start of LowScanLine
        WORD        HeightCol,   //  number of bytes in each DIB column.
                    DibCol,  //  identifies each byte in a DIB scanline
                    wOutputByteWidth;   //  number of bytes in
                        //  printed scanline (excluding margins)

        wOutputByteWidth = (HighScanLine - LowScanLine) >> 3;
        HeightCol = wOutputByteWidth << 3;

        YMoveto(lpdv, LowScanLine, YM_GRAPHICS);

        // On some printers, the cursor's current X position at the
        // moment you issue a BEGINGRAPHICS  command becomes the
        // starting position for all subsequent scanlines.
        // for this reason we now move X to the right edge of 
        // the left margin.  Which is at X = LowScanLine.

        //  scanline is oriented parallel to Y axis
        //  we assume that Y cursor moves are disabled in Graphics Mode

#if 0
        lpdv->ctl.graphicsMode = TRUE;

	WriteChannel(lpdv, CMD_RES_BEGINGRAPHICS);
#endif
        WriteChannel(lpdv, CMD_CMP_BEGIN);

        lpLowScanLine = (LPBYTE)MAKELONG(0,
                        HIWORD(lpDibBits) + 
                        ahincr * (LowScanLine / ScansPerSeg));
        //  lpLowScanLine must point to first scanline in segment for
        //  TransposeBitmap to work.  Thus offset = 0 in lpLowScanLine.
        //  assume LowScanLine is a multiple of ScansPerSeg.

        //  start with rightmost part of Dib and work to the left

        for(DibCol = eDibWidthBytes - 1 ; (short)DibCol >= 0 ; DibCol-- )
        {
            lpSrcPos = lpLowScanLine + DibCol;
                  //  always points to the same DIB  scanline
            //  Perform the transposition one DIB  column at a time.

            //  we will transfer a total of nPlanes * HeightCol bytes
            //  to lpOutputBuf  in chunks of HeightCol bytes with
            //  each call to TransposeBitmap.

            for(color = 0 ; color < nPlanes ; color++)
            {
                TransposeBitmap(lpSrcPos + color * aDibWidthBytes, 
                    lpOutputBuf + color * HeightCol,
                    nextScanOffset, wOutputByteWidth,
                    (ScansPerSeg - 1) * nextScanOffset,
                    90);
            }
            if (!IsHorizBandWhite(lpOutputBuf, nPlanes * HeightCol)  ||
                (lpdv->fMode & PF_NO_Y_MOVE_CMD))
            // something to print
            {
                LPBYTE  lpSrcBuf = lpOutputBuf;
                WORD    i,  yPos = xOffset + DibCol * 8 + 7; 
                            //  offset from bottom of page

                for(i = 0 ; i < 8 ; i++)
                //  print all 8 lines in OutputBuf  one line at a time
                {
                    for(color = 0 ; color < nPlanes ; color++)
                        LaserBlockOut(lpdv, LowScanLine, yPos - i,
                            lpSrcBuf + color * HeightCol, wOutputByteWidth, 
                            color, lpCompBuf);
                    lpSrcBuf += wOutputByteWidth;
                }
            }
        }
        WriteChannel(lpdv, CMD_CMP_END);
        WriteChannel(lpdv, CMD_RES_ENDGRAPHICS);
    }

    else  if (bRotateBand)   // need to print landscape 
    //  format with a 270 degree counter clockwise rotation from portrait
    //  old paintjet case.  Algorithm used does not print the last 
    //  (DibHeight % 8) scanlines from DIB.
    {
        LPBYTE      lpLowScanLine;  //  this points to start of LowScanLine
        WORD        HeightCol,   //  number of bytes in each DIB column.
                    DibCol,  //  identifies each byte in a DIB scanline
                    wOutputByteWidth;   //  number of bytes in
                        //  printed scanline (excluding margins)

        if(nPlanes != 1 && (lpdv->fColorFormat & DC_PRIMARY_RGB))
            LowScanLine = 0;  //  paintJet cannot strip trailing blanks
                            //  if you don't send enough data to fill
                            //  up the scanline, it will pad the end with
                            //  black.

        wOutputByteWidth = (HighScanLine - LowScanLine) >> 3;
        HeightCol = wOutputByteWidth << 3;
        HighScanLine = LowScanLine + HeightCol;

        XMoveto(lpdv, DibHeight - HighScanLine, XM_GRAPHICS);

        //   assume scanline is oriented parallel to X-axis.
        //   but assume that printers which rotate 270 are not
        //   ever going to perform internal stripping or else
        //   don't have any cursor movements disabled in graphics mode
#if 0
        lpdv->ctl.graphicsMode = TRUE;

        WriteChannel(lpdv, CMD_RES_BEGINGRAPHICS);
#endif
        WriteChannel(lpdv, CMD_CMP_BEGIN);

        lpLowScanLine = (LPBYTE)MAKELONG(0,
                        HIWORD(lpDibBits) + 
                        ahincr * (LowScanLine / ScansPerSeg));
        //  lpLowScanLine must point to first scanline in segment for
        //  TransposeBitmap to work.  Thus offset = 0 in lpLowScanLine.
        //  assume LowScanLine is a multiple of ScansPerSeg.

        for(DibCol = 0 ; DibCol < eDibWidthBytes ; DibCol++ )
        {
            lpSrcPos = lpLowScanLine + DibCol;
                  //  always points to the same DIB  scanline
            //  Preform the transposition one DIB  column at a time.
            //  If there are not enough rows, ignore the remnants.

            //  we will transfer a total of nPlanes * HeightCol bytes
            //  to lpOutputBuf  in chunks of HeightCol bytes with
            //  each call to TransposeBitmap.

            for(color = 0 ; color < nPlanes ; color++)
            {
                TransposeBitmap(lpSrcPos + color * aDibWidthBytes, 
                    lpOutputBuf + color * HeightCol,
                    nextScanOffset, wOutputByteWidth,
                    (ScansPerSeg - 1) * nextScanOffset,
                    270);
            }
            if (!IsHorizBandWhite(lpOutputBuf, nPlanes * HeightCol)  ||
                (lpdv->fMode & PF_NO_Y_MOVE_CMD))
            // something to print
            {
                LPBYTE  lpSrcBuf = lpOutputBuf;
                WORD    i, yPos = xOffset + DibCol * 8; 
                        //  offset from top of page

		for(i = 0 ; i < 8 ; i++, lpSrcBuf += wOutputByteWidth)
                //  print all 8 lines in OutputBuf  one line at a time
                {
		    if (nPlanes == 3 &&
			IsHorizBandWhite(lpSrcBuf, wOutputByteWidth) &&
			IsHorizBandWhite(lpSrcBuf + HeightCol, wOutputByteWidth) &&
			IsHorizBandWhite(lpSrcBuf + (HeightCol << 1), wOutputByteWidth))
			continue;

                    for(color = 0 ; color < nPlanes ; color++)
                        LaserBlockOut(lpdv, DibHeight - HighScanLine,
                            yPos + i, lpSrcBuf + color * HeightCol,
                            wOutputByteWidth, color, lpCompBuf);
                }
            }
        }
    }
    else    // portrait
    {
        WORD    iScan,      //  specifies first scanline in current block
                jScan,      //  specifies scanline being printed.
                bLeftBound, bNewLeftBound,  //  size of left margin
                    //  in bytes  where one byte = 8 pixels.
                ScansPerBlock = ScansPerSeg;

        bLeftBound = bNewLeftBound = 0;
        lpSrcPos = lpDibBits;

        XMoveto(lpdv, 0, XM_GRAPHICS);

        lpdv->ctl.graphicsMode = TRUE;

        WriteChannel(lpdv, CMD_RES_BEGINGRAPHICS);
        WriteChannel(lpdv, CMD_CMP_BEGIN);

        for(iScan = 0 ; iScan < DibHeight ; iScan += ScansPerBlock)
        {
            LPBYTE  lpScanLine;

            if(iScan)
            {
                register WORD    scansRemaining = DibHeight - iScan;

                lpSrcPos = GetNextSegment(lpSrcPos, ahincr);
                if(ScansPerBlock > scansRemaining)     //  change values 
                    //  to account for fact we are not using a full block!
                    ScansPerBlock = scansRemaining;
            }
            if(IsHorizBandWhite(lpSrcPos, ScansPerBlock * nextScanOffset)  &&
                !(lpdv->fMode & PF_NO_Y_MOVE_CMD))
                continue;
            if (fFunct & RES_DM_LEFT_BOUND)
                bNewLeftBound = FindLeftBound(lpSrcPos, aDibWidthBytes,
                                           ScansPerBlock * nPlanes);
            if(bNewLeftBound != bLeftBound)
            {
                bLeftBound = bNewLeftBound;

                WriteChannel(lpdv, CMD_CMP_END);
                XMoveto(lpdv, bLeftBound << 3, XM_GRAPHICS);
                WriteChannel(lpdv, CMD_CMP_BEGIN);
            }
            for( jScan = iScan, lpScanLine = lpSrcPos + bLeftBound ;
                 jScan < iScan + ScansPerBlock ; jScan++)
		{
		if (IsHorizBandWhite(lpScanLine, (eDibWidthBytes * nPlanes) - bLeftBound))
		    {
		    lpScanLine += (aDibWidthBytes * nPlanes);
		    continue;
		    }

                for(color = 0 ; color < nPlanes ; 
                        color++, lpScanLine += aDibWidthBytes)
                    LaserBlockOut(lpdv, bLeftBound << 3, yOffset + jScan,
                                  lpScanLine, eDibWidthBytes - bLeftBound, 
                                  color, lpCompBuf);
		}
        }  //  end for loop - all blocks processed
    }  //  end  if portriat


    if (lpdv->ctl.graphicsMode)
	{
        WriteChannel(lpdv, CMD_RES_ENDGRAPHICS);
	lpdv->ctl.graphicsMode = FALSE;
	lpdv->ctl.exitBeforeXmov = FALSE;
	lpdv->ctl.exitBeforeYmov = FALSE;
	}

    WriteChannel(lpdv, CMD_CMP_END);

    if (lpCompBuf)
        GlobalUnlock(lpdv->hCompressBuf);

    if(bRotateBand)
        GlobalUnlock(lpdv->hBuf);
}  //  end ldibdump

// move to "libdecl.h" (zhanw, 08/13/91)
//WORD	NEAR  PASCAL  stripBlanks(WORD, PWORD, WORD);

void NEAR PASCAL LaserBlockOut(lpdv, x, y, lpBuf, len, color, lpCompBuf)
LPDV  lpdv;
short x;
short y;		// position of the block (scanline).
LPSTR lpBuf;
short len;
short color;		// 2: blue plane; 1: green plane; 0: red or black.
LPSTR lpCompBuf;	// TIFF compression working buffer, if any.
{
    short fFunc;
    BOOL  bColor;
    WORD  wPattern, remain, EndPos, deltaX;
    short xbytes;
    WORD  fCursor;
    LPBYTE  lpNewBufPos;    //  tracks first non blank character in lpBuf
    BOOL    bStripInternal,  //  can we strip internal blanks?
            bBlockOutAlongX;    // bitmap advances along X direction?
				// Otherwise, advances along Y direction.
    BOOL    bForceOutput;

    bBlockOutAlongX = !(lpdv->fMDGeneral & MD_LANDSCAPE_RT90) || (lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE);

    // output all character string before this line of graphics
    // if (lpdv->fMDGeneral & MD_SERIAL)  --- redundant check because for
    // page printers, PF_ANYTEXT_BAND bit is never set.
    if ((lpdv->fMode & PF_ANYTEXT_BAND) && !chLineOut(lpdv, y << lpdv->Resolution.ptScaleFac.y))
	lpdv->fMode  &= ~PF_ANYTEXT_BAND;

    fFunc = lpdv->Resolution.fBlockOut;
    // set color or B/W flag.
    bColor = (lpdv->bmHdr.bmPlanes != lpdv->bmHdr.bmBitsPixel);
    bForceOutput = bColor;

    // strip out all the white spaces from both ends, if appropriate.
    // Also, calculate the new x position as needed.
    //
    wPattern = bColor && (lpdv->fColorFormat & DC_PRIMARY_RGB) ? 0x0000 : 0xFFFF;

    xbytes = NewSetBound(&lpBuf, &len, fFunc, wPattern);
    x += xbytes << 3;

    // invert black <==> white
    if (!(bColor && (lpdv->fColorFormat & DC_PRIMARY_RGB)))
        Invert(lpBuf, len);

    // suppress bi-directional printing before graphics
    if (fFunc & RES_BO_UNIDIR)
        WriteChannel(lpdv, CMD_CM_UNI_DIR);

    // do not allow consecutive bits to be set
    //if (fFunc & RES_BO_NO_ADJACENT || lpdv->fMDGeneral & MD_NO_ADJACENT)
    if (fFunc & RES_BO_NO_ADJACENT)
        ResetAdjacent(lpBuf, len, 1);

    // always send data to color printer s.a.t. advance color plane index
    if (!(len || bColor))
        return;     //  nothing to tranmit


    remain = len;  // stay in loop unless otherwise directed.
    EndPos = x + (len << 3);  //  in pixels of course
    bStripInternal = !(lpCompBuf || (lpdv->fMDGeneral & MD_SERIAL
            &&  lpdv->Resolution.fCursor & RES_CUR_Y_POS_AUTO))  &&  
                            fFunc & RES_BO_ENCLOSED_BLNKS ;

    //  favor TIFF compression over bitstripping
    //  also bitstripping is not possible if we have a serial
    //  printer and Y auto-increment is present.

    //  len  is returned from stripBlanks to indicate length of
    //  line segment to be printed in bytes.  This is multiplied
    //  by 8 to convert to  the number of pixels printed.

    //  remain  indicates to stripBlanks the number of bytes
    //  remaining to be processed in the scanline.  It is updated
    //  after subtracting the value len and the number of stripped
    //  bytes.

    //  EndPos  holds x position of cursor after printing the last
    //  pixel in the scanline.  The cursor should be positioned to
    //  EndPos - remain.

    // 08/21/91 (ZhanW) force output when there is color and len = 0.

    for(lpNewBufPos = lpBuf ; remain || bForceOutput ; lpBuf = lpNewBufPos)
    {
        x = EndPos - (remain << 3);  //  this tracks where next line segment
                                //  should start!

        // move to the position of the scanline (block).
        if (bBlockOutAlongX)
            YMoveto(lpdv, y, YM_GRAPHICS);
        else
            XMoveto(lpdv, y, XM_GRAPHICS);

        // move as close as possible to the beginning of the scanline.
        if (bBlockOutAlongX)
            x = XMoveto(lpdv, x, XM_GRAPHICS);
        else
            x = YMoveto(lpdv, x, YM_GRAPHICS);

        // assume x is always 0. Note: x is # of bits, not bytes.

	if (remain == 0 && bForceOutput)
	    {
	    bForceOutput = FALSE;
	    goto OUTPUT;
	    }

        if (lpCompBuf)
        {
	    //	increment estimated amount of printers memory occupied.
	    lpdv->dlctl.dwGrxMem += len + 10;

	    //	deltaX is number of pixels occupied by this data
	    deltaX = len << 3;
            len = LJ_IIP_Comp(lpBuf, lpCompBuf, len);
            lpBuf = lpCompBuf;
	    remain = 0;    //  you may exit the loop.
	    bForceOutput = FALSE;
        }
        else if(bStripInternal)
        {
            //  we can strip internal blanks only if the page can be
            //  accessed randomly.  This means arbitrary X and Y
            //  cursor movements are permitted in graphics mode.

            len = stripBlanks((WORD)&lpNewBufPos, (PWORD)&remain, 
                    lpdv->Resolution.sMinBlankSkip);  
            //  remain becomes FALSE  if there is  nothing else 
            //  left in the buffer.
            //  strip out only blocks of zeros.

            deltaX = len << 3;

	    lpdv->dlctl.dwGrxMem += len + 10;  //  increment estimated amount
                                    //  of printers memory occupied.
        }
        else
        {
	    lpdv->dlctl.dwGrxMem += len + 10;  //  increment estimated amount
                                    //  of printers memory occupied.
            remain = 0;    //  you may exit the loop.
	    deltaX = len << 3;
	    bForceOutput = FALSE;
        }

        if (!(lpdv->fMDGeneral & MD_SERIAL))
        {
	    if (lpdv->fErrMode & ERR_OUT_OF_MEM)
                goto exit_1;

	    if (!(lpdv->fMDGeneral & MD_FONT_MEMCFG) &&
		lpdv->dlctl.dwFontMem + lpdv->dlctl.dwGrxMem > lpdv->dlctl.dwPhysMem)
            {
		lpdv->fErrMode |= ERR_OUT_OF_MEM;
                goto exit_1;
            }
        }

OUTPUT:
        // For B/W graphics, this routine is called once with 'color' = 0;
        // We should check SENDBLOCK in the resolution because there might
        // be no color structure at all.
        // For color graphics, it's called 3 times with 'color' be 0, 1,
        // 2 corresponding to Red, Green and Blue planes respectively.
        // By the spec, 'Blue' is the last plane and the last plane ends
        // sending data. 
	if(len || bColor)
        {
            if(!lpdv->ctl.graphicsMode)
            {
                //  enter graphicsMode if for some reason it
                //  isn't so.
                WriteChannel(lpdv, CMD_RES_BEGINGRAPHICS);
                lpdv->ctl.graphicsMode = TRUE;
                if(lpdv->Resolution.fBlockOut & RES_BO_RESET_CMP  &&  
                        lpCompBuf)
                {
                    WriteChannel(lpdv, CMD_CMP_BEGIN);
                }
            }

            if (bColor ||
                WriteChannel(lpdv, CMD_RES_SENDBLOCK, len) == NOOCD)
                    WriteChannel(lpdv, CMD_DC_GC_FIRST + color, len);

            (lpdv->fnCallback.fnOEMGrxFilter)(lpdv, lpBuf, len);

            WriteChannel(lpdv, CMD_RES_ENDBLOCK);

            // adjust the internal cursor position to match the CAP.
            fCursor = lpdv->Resolution.fCursor;

            if (fCursor & RES_CUR_X_POS_ORG)
                ;
            else if (fCursor & RES_CUR_X_POS_AT_0)
                bBlockOutAlongX ?
                    XMoveto(lpdv, 0, XM_PHYSICAL | XM_UPDATE) :
                    YMoveto(lpdv, 0, YM_PHYSICAL | YM_UPDATE);
            else
            // by default, CAP is moved to the end of the scanline.
                bBlockOutAlongX ?
                    XMoveto(lpdv, deltaX, XM_UPDATE | XM_RELATIVE | XM_GRAPHICS) :
                    YMoveto(lpdv, deltaX, YM_UPDATE | YM_RELATIVE | YM_GRAPHICS);

            if ((fCursor & RES_CUR_Y_POS_AUTO) && 
                (lpdv->bmHdr.bmPlanes - 1 - color == 0))
            // for the 2 cases we consider, it's true that:
            //        bBlockOutAlongX == !bAdvanceNegative
            // Otherwise, check both conditions.
                bBlockOutAlongX?
                    YMoveto(lpdv, +1, YM_UPDATE | YM_RELATIVE | YM_GRAPHICS):
                    XMoveto(lpdv, -1, XM_UPDATE | XM_RELATIVE | XM_GRAPHICS);
        }
    }    //  end for loop

exit_1:

    /* supress birectional printing before graphics */
    if (fFunc & RES_BO_UNIDIR)
        WriteChannel(lpdv, CMD_CM_UNI_DIR_OFF);
}
