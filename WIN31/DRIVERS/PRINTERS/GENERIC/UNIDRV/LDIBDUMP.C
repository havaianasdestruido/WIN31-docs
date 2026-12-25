//----------------------------------------------------------------------------//
// Filename:        ldibdump.c                                                        //
//                                                                              //
// Segment:        Dump                                                              //
//                                                                              //
//  Dump converts DIB format bitmaps to laser printer format.                      //
//        ASSUME: NPINS == 1                                                      //
//                                                                              //
// GDI interface routines in this segment are:        None                              //
//                                                                              //
// Local subroutines defined in this segment are:                              //
//          LaserDibDump()
//                                                                              //
// In addition this segment makes references to:                              //
//          LaserBlockOut()
//                                                                              //
// Created: 11/26/90        PeterWo  (from ldump.c)
//----------------------------------------------------------------------------//


#include "generic.h"
#define   BITSPERBYTE 8

DWORD  FAR  PASCAL  l_mul(WORD, WORD);
WORD  FAR  PASCAL  l_div(DWORD, WORD);





//----------------------------------*LaserDibDump*--------------------------//
// Action:        Processes laser format dump.  i.e. each block has NPINS == 1
//                and each byte is 8 bits across.
//                This routine outputs one band of graphics data.
//
//
// History:        7/20/90 Created  Lin Shaw
// Created: 7/23/90        LinS        Only small bitmap
//                                Black and White only
//            7/24/90        ChChin        Work for huge bitmap - portrait only
//
//  11/20/90   PeterWo  Adapted to print B&W DIB format bitmaps
//
//  restrictions:  uncompressed,  one color bitmaps - any size
//----------------------------------------------------------------------------//

VOID NEAR PASCAL LaserDibDump(lpdv)
LPDV        lpdv;
{
    short   fFunct;
    LPBITMAPINFOHEADER        lpBmHdr;
    LPBYTE  lpDibBits,      //  pointer to DIB  image
            lpCompBuf,      //  pointer to compression buffer
            lpHoldingBuf, lpOutputBuf,   lpTgtPos;
    WORD    xOffset, yOffset,   //  position of Band 
            DibWidthBits,  // width of DIB in bits
            aDibWidthBytes,
                // size of DIB scanline including alignment bytes
            eDibWidthBytes,
                // size of DIB scanline without alignment bytes
            DibHeight,      //  # of scanlines in DIB
            ScansPerBlock,   //  number of scanlines per Block
            LowScanLine, HighScanLine;
    long    biImageSize;
                //  memory occupied by DIB image including alignment bytes
    BOOL    bRotateBand,    //  flag indicating print in landscape mode
            bRotate90;     // perform 90 degree rotation instead of 270


    xOffset = lpdv->ctl.ptOffset.x;
    yOffset = lpdv->ctl.ptOffset.y;
    bRotateBand = ((lpdv->fMode & PF_LANDSCAPE) &&
		   !(lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE));
    bRotate90 = lpdv->fMDGeneral & MD_LANDSCAPE_RT90;

    fFunct = lpdv->Resolution.fDump;
    lpBmHdr = &(lpdv->dibInfo);
    lpDibBits = lpdv->bmHdr.bmBits;

    if (lpBmHdr->biPlanes != 1)
    {
	DBMSG("UNIDRV: attempting to use LDIBDUMP on color bitmaps.\n");
        return;
    }

    DibWidthBits = lpBmHdr->biWidth;
    eDibWidthBytes = (DibWidthBits + 7) >> 3;
    aDibWidthBytes = (eDibWidthBytes + 3) & ~3;  //  DWORD  align 
    DibHeight = lpBmHdr->biHeight;
    biImageSize = lpBmHdr->biSizeImage;

    LowScanLine = 0;
    HighScanLine = DibHeight;

        //  LowScanLine  refers to the Non White scanline in the DIB
        //  occupying lowest memory.  This happens to be the
        //  bottom of the picture.  And the Line that is printed
        //  last.   HighScanLIne is the Non White scanline occupying
        //  highest memory.

    if(l_mul(DibHeight, aDibWidthBytes) != biImageSize)
	{
	DBMSG("UNIDRV: Error in BITMAPINFOHEADER: biImageSize != DibHeight * aDibWidthBytes\n");
	return;
	}
    if ((lpdv->fMode & PF_SUPPORT_TIFF) && !lpdv->hCompressBuf)
	{
	DBMSG("UNIDRV:LaserDibDump(): null hCompressBuf.\n");
	return;
	}
    if (!lpdv->hBuf)
	{
	DBMSG("UNIDRV:LaserDibDump(): hBuf is null.\n");
	return;
	}
    lpCompBuf = lpdv->fMode & PF_SUPPORT_TIFF ?
                    GlobalLock(lpdv->hCompressBuf) : NULL;

    lpOutputBuf = lpHoldingBuf = GlobalLock(lpdv->hBuf);
        //  the size of this buffer should be the larger of 
        //  DibHeight  or  eDibWidthBytes * 8 or 0x2000

    if(bRotateBand && (fFunct & RES_DM_LEFT_BOUND))
    {
        BOOL  fHeader = TRUE;  //  any continuous blocks of whitespace
                              //  are considered part of the header margin
        BYTE  huge  *  lpSrcPos;
        long  bytesRemaining;
        WORD  BlockSize, 
                iScan;
                                               
        //  divide DIB into blocks each containing ScansPerBlock scanlines.
        //  Check each block for pure whiteness.  
        //  (Scanline alignment bytes are set to White.)  
        //  Determine thereby the scanlines which form
        //  the upper and lower margins.  Set High and LowScanLine
        //  to crop out the margins.
        //  I assume that each block occupies < 64k.
        //  Must ensure block of scanlines does not cross
        //  segment, if it does, copy block of scanlines
        //  to a Holdingbuffer and give a pointer to this HoldingBuf
        //  to  IsHorzBandWhite().

        ScansPerBlock = 0x2000 / aDibWidthBytes ;

        BlockSize = aDibWidthBytes * ScansPerBlock;
        for(iScan = 0, bytesRemaining = biImageSize ; 
                    bytesRemaining > 0 ;
                    bytesRemaining -= BlockSize, iScan += ScansPerBlock)
        {
            BOOL fWhite;
            WORD  sOffset;  //  used to determine
                   // if Block crosses 64k segment

            if(bytesRemaining < BlockSize)
            {
                //  change values to account for fact we are
                //  not using a full block!

                BlockSize = bytesRemaining;
                ScansPerBlock = l_div(bytesRemaining , aDibWidthBytes);
//              if(bytesRemaining % aDibWidthBytes)
//                  error;
            }


            lpSrcPos = (BYTE huge *)lpDibBits + biImageSize - bytesRemaining;

            //  detect segment boundary
            sOffset = (WORD)((PBYTE)lpSrcPos);
            if(sOffset + BlockSize - 1 < sOffset)
            {
                WORD  i;

                lpTgtPos = lpHoldingBuf;

                for(i = 0 ; i < BlockSize ; i++)
                    *(lpTgtPos++) = *(lpSrcPos++);
                lpSrcPos = lpHoldingBuf;
            }

            fWhite = IsHorizBandWhite(lpSrcPos, BlockSize);


            if (fHeader)
            // block still part of top margin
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

    if(bRotateBand && bRotate90)  //  need to print landscape
    //  format with a 90 degree counter clockwise rotation from portrait
    //  algorithm used does not print the last (DibHeight % 8) scanlines 
    //    from DIB
    {
        WORD        xBandPos,  //  y position of this Band on the page
                    DibCol,  //  identifies each byte in a DIB scanline
                    DibWidthUsed = DibWidthBits >> 3,
                            //  number of scanlines actually printed / 8
                    wOutputBitWidth,    //  number of pixels in
                        //  printed scanline (possibly excluding margins)
                    wOutputByteWidth;   //  number of bytes in
                        //  printed scanline (possibly excluding margins)
                        

#ifdef DEBUG
        if (lpdv->hTransBuf)
	    DBMSG("UNIDRV:LaserDibDump(): hTransBuf is not null (wrong).\n");
#endif

        HighScanLine &= ~7;   //  round down to nearest multiple of 8
        if(LowScanLine >= HighScanLine || DibWidthBits < 8)
            return;       
        //  High and LowScanLine now differ by a multiple of 8


        xBandPos =  xOffset + (DibWidthBits & ~7) - 1;

        YMoveto(lpdv, DibHeight - HighScanLine, XM_GRAPHICS);

        // On some printers, the cursor's current X position at the
        // moment you issue a BEGINGRAPHICS  command becomes the
        // starting position for all subsequent scanlines.
        // for this reason we now move X to the right edge of 
        // the left margin.  Which is at X = LowScanLine.

        WriteChannel(lpdv, CMD_RES_BEGINGRAPHICS);
        WriteChannel(lpdv, CMD_CMP_BEGIN);

        wOutputBitWidth = HighScanLine - LowScanLine;
        wOutputByteWidth = wOutputBitWidth >> 3;

        //  start with rightmost part of Dib and work to the left

        for(DibCol = DibWidthUsed - 1 ; (short)DibCol >= 0 ; DibCol-- )
        {
            BYTE  HoldingBuf[8];   //  Holds an 8 byte section of a column
                                    //  from the DIB bitmap, 1 byte wide 
                                    //  and 8 rows deep.
            BYTE  huge  *  lpSrcPos;
            WORD  DibRowGrp,  //  counts each group of 8 Dib scanlines
                    i;

            lpSrcPos = (BYTE huge *)lpDibBits + DibCol + 
                            l_mul(LowScanLine, aDibWidthBytes);
                  //  always points to the same DIB  scanline
            lpTgtPos = lpOutputBuf + wOutputByteWidth - 1;
            //  this causes DibRowGrp == 0 portion of DIB  to
            //  appear on the printers right side of the page

            //  Preform the transposition 8 DIB  scanlines at a time.

            for(DibRowGrp = 0 ; DibRowGrp < wOutputByteWidth ; DibRowGrp++)
            {
                //  lpScrPos  will point to first byte of the 8 bytes in
                //  the column  that need to be transferred to the holding
                //  buffer.

                //  transfer a column of 8 bytes to HoldingBuf
                //  in reverse order!
                for(i = 7 ; (short)i >= 0 ; i--)
                {
                    HoldingBuf[i] = *lpSrcPos;
                    lpSrcPos += aDibWidthBytes;
                }

                //  bmTranspose will transfer 8 bytes at a time from
                //  the HoldingBuf to the OutputBuf  which holds 8 scanlines
                //  each of length  wOutputByteWidth.  

                bmTranspose(HoldingBuf, lpTgtPos, 1 , wOutputByteWidth - 1);
                lpTgtPos--;
            }
            if (!IsHorizBandWhite(lpOutputBuf, wOutputByteWidth * 8))
            // something to print
            {
                LPBYTE  lpSrcBuf = lpOutputBuf + 7 * wOutputByteWidth;
                WORD    xCurPos;  //  y Position of next 8 Scanlines.
                
                xCurPos = xBandPos + (1 + DibCol - DibWidthUsed) * 8;

                for(i = 0 ; i < 8 ; i++)
                //  print all 8 lines in OutputBuf  one line at a time
                {
                    LaserBlockOut(lpdv, DibHeight - HighScanLine, 
                        xCurPos - i, 
                        lpSrcBuf, wOutputByteWidth, 0, lpCompBuf);
                    lpSrcBuf -= wOutputByteWidth;
                }
            }
        }

        WriteChannel(lpdv, CMD_CMP_END);
        WriteChannel(lpdv, CMD_RES_ENDGRAPHICS);
    }

    else  if (bRotateBand)   // need to print landscape
    //  format with a 90 degree counter clockwise rotation from portrait
    //  algorithm used does not print the last (DibHeight % 8) scanlines 
    //    from DIB
    {
        WORD        
                    DibCol,  //  identifies each byte in a DIB scanline
                    wOutputBitWidth,    //  number of pixels in
                        //  printed scanline (possibly excluding margins)
                    wOutputByteWidth;   //  number of bytes in
                        //  printed scanline (possibly excluding margins)
                        
#ifdef DEBUG
        if (lpdv->hTransBuf)
	    DBMSG("UNIDRV:LaserDibDump(): hTransBuf is not null (wrong).\n");
#endif

        XMoveto(lpdv, LowScanLine, XM_GRAPHICS);

        // On some printers, the cursor's current X position at the
        // moment you issue a BEGINGRAPHICS  command becomes the
        // starting position for all subsequent scanlines.
        // for this reason we now move X to the right edge of 
        // the left margin.  Which is at X = LowScanLine.

        WriteChannel(lpdv, CMD_RES_BEGINGRAPHICS);
        WriteChannel(lpdv, CMD_CMP_BEGIN);

        wOutputBitWidth = HighScanLine - LowScanLine;
        wOutputByteWidth = wOutputBitWidth >> 3;

        for(DibCol = 0 ; DibCol < eDibWidthBytes ; DibCol++ )
        {
            BYTE  HoldingBuf[8];   //  Holds an 8 byte section of a column
                                    //  from the DIB bitmap, 1 byte wide 
                                    //  and 8 rows deep.
            BYTE  huge  *  lpSrcPos;
            WORD  DibRowGrp,  //  counts each group of 8 Dib scanlines
                    i;

            lpSrcPos = (BYTE huge *)lpDibBits + DibCol + 
                            l_mul(LowScanLine, aDibWidthBytes);
                  //  always points to the same DIB  scanline
            lpTgtPos = lpOutputBuf;
            //  Preform the transposition 8 DIB  scanlines at a time.
            //  If there are not enough rows, ignore the remnants.
            for(DibRowGrp = 0 ; DibRowGrp < wOutputByteWidth ; DibRowGrp++)
            {
                //  lpScrPos  will point to first byte of the 8 bytes in
                //  the column  that need to be transferred to the holding
                //  buffer.

                //  transfer a column of 8 bytes to HoldingBuf
                for(i = 0 ; i < 8 ; i++)
                {
                    HoldingBuf[i] = *lpSrcPos;
                    lpSrcPos += aDibWidthBytes;
                }

                //  bmTranspose will transfer 8 bytes at a time from
                //  the HoldingBuf to the OutputBuf  which holds 8 scanlines
                //  each of length  wOutputByteWidth.  

                bmTranspose(HoldingBuf, lpTgtPos, 1 , wOutputByteWidth - 1);
                lpTgtPos++;
            }
            if (!IsHorizBandWhite(lpOutputBuf, wOutputByteWidth * 8))
            // something to print
            {
                LPBYTE  lpSrcBuf = lpOutputBuf;

                for(i = 0 ; i < 8 ; i++)
                //  print all 8 lines in OutputBuf  one line at a time
                {
                    LaserBlockOut(lpdv, LowScanLine, xOffset + DibCol * 8 + i,
                                      lpSrcBuf, wOutputByteWidth, 0, lpCompBuf);
                    lpSrcBuf += wOutputByteWidth;
                }
            }
        }

        WriteChannel(lpdv, CMD_CMP_END);
        WriteChannel(lpdv, CMD_RES_ENDGRAPHICS);
    }
    else    // portrait
    {
        BYTE  huge  *  lpSrcPos;
        long    bytesRemaining;
        WORD    iScan,      //  specifies first scanline in current block
                jScan,      //  specifies scanline being printed.
                BlockSize,
                bLeftBound, bNewLeftBound,  //  size of left margin
                    //  in bytes  where one byte = 8 pixels.
                sOffset;  //  used to determine
                   // if Block crosses 64k segment

        bLeftBound = bNewLeftBound = 0;
        ScansPerBlock = 0x2000 / aDibWidthBytes ;
        BlockSize = aDibWidthBytes * ScansPerBlock;
        bytesRemaining = biImageSize ; 

        XMoveto(lpdv, 0, XM_GRAPHICS);
        WriteChannel(lpdv, CMD_RES_BEGINGRAPHICS);
        WriteChannel(lpdv, CMD_CMP_BEGIN);

        for(iScan = DibHeight  ; bytesRemaining > 0 ; 
                    bytesRemaining -= BlockSize)
        {
            LPBYTE  farSrcPtr;

            if(bytesRemaining < BlockSize)
            {
                BlockSize = bytesRemaining;
                ScansPerBlock = l_div(bytesRemaining , aDibWidthBytes);
            }
            iScan -= ScansPerBlock;   //  this is the scan number of 
                    // the first scan in the Block

            lpSrcPos = (BYTE huge *)lpDibBits + bytesRemaining - BlockSize;
                //  lpSrcPos  points to start of Block

            //  detect segment boundary
            sOffset = (WORD)((PBYTE)lpSrcPos);
            if(sOffset + BlockSize - 1 < sOffset)
            {
                WORD  i;

                lpTgtPos = lpHoldingBuf;

                for(i = 0 ; i < BlockSize ; i++)
                    *(lpTgtPos++) = *(lpSrcPos++);
                lpSrcPos = lpHoldingBuf;
            }

            if(IsHorizBandWhite((LPBYTE)lpSrcPos, BlockSize) )
                continue;

            if (fFunct & RES_DM_LEFT_BOUND)
                bNewLeftBound = FindLeftBound(lpSrcPos, aDibWidthBytes,
                                           ScansPerBlock);

            if(bNewLeftBound != bLeftBound)
            {
                bLeftBound = bNewLeftBound;

                WriteChannel(lpdv, CMD_CMP_END);
                WriteChannel(lpdv, CMD_RES_ENDGRAPHICS);
                XMoveto(lpdv, bLeftBound << 3, XM_GRAPHICS);
                WriteChannel(lpdv, CMD_RES_BEGINGRAPHICS);
                WriteChannel(lpdv, CMD_CMP_BEGIN);
            }

            for( jScan = iScan + ScansPerBlock - 1 ,
                farSrcPtr = (BYTE  FAR *)lpSrcPos + 
                    (ScansPerBlock - 1) * aDibWidthBytes + bLeftBound
                ; (short)jScan >= (short)iScan ; 
                jScan--, farSrcPtr -= aDibWidthBytes)
            {
                //  now that lpSrcPos
                //  points to a block spanning a single segment
                //  switch to far pointers to avoid overhead of huge.
                //  print out each scanline in the block starting
                //  with the last line in the block.
                LaserBlockOut(lpdv, bLeftBound << 3, 
                                  (yOffset + DibHeight - 1) - jScan,
                                  farSrcPtr, eDibWidthBytes - bLeftBound, 
                                  0, lpCompBuf);
            }

        }
        WriteChannel(lpdv, CMD_CMP_END);
        WriteChannel(lpdv, CMD_RES_ENDGRAPHICS);

        if(iScan)
	    DBMSG("UNIDRV:LaserDibDump(): iScan did not stop at zero.\n");
    }  //  end  if portriat

    if (lpCompBuf)
        GlobalUnlock(lpdv->hCompressBuf);
    GlobalUnlock(lpdv->hBuf);
}  //  end ldibdump
