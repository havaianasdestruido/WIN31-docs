//----------------------------------------------------------------------------//
// Filename:        dibdump.c                                                        //
//                                                                              //
// Segment:        Dump                                                              //
//                                                                              //
//  Dump converts DIB format bitmaps to dotmatrix printer format.                      //
//        ASSUME: NPINS is a multiple of 8
//                                                                              //
// GDI interface routines in this segment are:        None                              //
//                                                                              //
// Local subroutines defined in this segment are:                              //
//          DotMatrixDibDump()
//                                                                              //
// In addition this segment makes references to:                              //
//          BlockOut()  in  dump.c
//                                                                              //
// Created: 11/26/90        PeterWo  (from dump.c)
//----------------------------------------------------------------------------//


#include "generic.h"
#define   BITSPERBYTE 8

DWORD  FAR  PASCAL  l_mul(WORD, WORD);
WORD  FAR  PASCAL  l_div(DWORD, WORD);
void  FAR  PASCAL  Unterlace(LPBYTE, WORD, WORD);
short FAR PASCAL BlockOut(LPDV, short, short, LPSTR, short,
                        short);




//----------------------------------*DotMatrixDibDump*--------------------------//
// Action:        Processes DotMatrix format dump.  i.e. each block has NPINS == 1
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

VOID NEAR PASCAL DotMatrixDibDump(lpdv)
LPDV        lpdv;
{
    short   fFunct;
    LPBITMAPINFOHEADER        lpBmHdr;
    LPBYTE  lpDibBits,      //  pointer to DIB  image
            lpHoldingBuf, lpOutputBuf,   lpTgtPos;
    WORD    xOffset, yOffset,   //  position of Band 
            DibWidthBits,  // width of DIB in bits
            aDibWidthBytes,
                // size of DIB scanline including alignment bytes
            eDibWidthBytes,
                // size of DIB scanline without alignment bytes
            DibHeight,      //  # of scanlines in DIB
            ScansPerBlock,   //  number of scanlines per Block
            PhysBlockSize,  //  number of bytes needed to define one printhead pass
            BlockSize,  //  number of bytes needed to define one logical block
                        //  that is PhysBlockSize * interlace
            LowScanLine, HighScanLine,
            nLogicalPins,
            nPhysicalPins,
            nBytesPerLogicalSlice,
            nBytesPerPhysicalSlice,
            interlace  ;
    long    biImageSize;
                //  memory occupied by DIB image including alignment bytes
    BOOL    bRotateBand;    //  flag indicating print in landscape mode


    xOffset = lpdv->ctl.ptOffset.x;
    yOffset = lpdv->ctl.ptOffset.y;
    bRotateBand = ((lpdv->fMode & PF_LANDSCAPE) &&
		   !(lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE));

    fFunct = lpdv->Resolution.fDump;
    lpBmHdr = &(lpdv->dibInfo);
    lpDibBits = lpdv->bmHdr.bmBits;

    if (lpBmHdr->biPlanes != 1)
    {
	DBMSG("UNIDRV:DotMatrixDibDump(): attempting to use LDIBDUMP on color bitmaps.\n");
        return;
    }


    DibWidthBits = lpBmHdr->biWidth;
    eDibWidthBytes = (DibWidthBits + 7) >> 3;
    aDibWidthBytes = (eDibWidthBytes + 3) & ~3;  //  DWORD  align 
    DibHeight = lpBmHdr->biHeight;
    biImageSize = lpBmHdr->biSizeImage;

    nLogicalPins = lpdv->Resolution.sNPins;
    nPhysicalPins = lpdv->Resolution.sPinsPerPass;
    nBytesPerLogicalSlice = lpdv->ctl.sBytesPerNPins;
    nBytesPerPhysicalSlice = lpdv->ctl.sBytesPerPinPass;

    interlace = nLogicalPins / nPhysicalPins;

    if(bRotateBand)
        BlockSize = nBytesPerLogicalSlice * DibHeight;
    else
        BlockSize = nBytesPerLogicalSlice * DibWidthBits;

    PhysBlockSize = BlockSize / interlace;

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

    if (!lpdv->hBuf)
	{
	DBMSG("UNIDRV:DotMatrixDibDump(): hBuf is null.\n");
	return;
	}

    lpOutputBuf = lpHoldingBuf = GlobalLock(lpdv->hBuf);
            //  the size of this buffer should be the larger of 
            //  BlockSize  or  0x2000  if Landscape Mode.
            //  else  BufSize = srcBlockSize  if Portrait Mode


    if(bRotateBand)
    {
        BOOL  fHeader = TRUE;  //  any continuous blocks of whitespace
                              //  are considered part of the header margin
        BYTE  huge  *  hpSrcPos;
        long  bytesRemaining;
        WORD  BlockSize, //  has nothing to do with nPins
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


            hpSrcPos = (BYTE huge *)lpDibBits + biImageSize - bytesRemaining;

            //  detect segment boundary
            sOffset = (WORD)((PBYTE)hpSrcPos);
            if(sOffset + BlockSize - 1 < sOffset)
            {
                WORD  i;

                lpTgtPos = lpHoldingBuf;

                for(i = 0 ; i < BlockSize ; i++)
                    *(lpTgtPos++) = *(hpSrcPos++);
                hpSrcPos = lpHoldingBuf;
            }

            fWhite = IsHorizBandWhite(hpSrcPos, BlockSize);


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

    WriteChannel(lpdv, CMD_RES_BEGINGRAPHICS);
    WriteChannel(lpdv, CMD_CMP_BEGIN);

    if (bRotateBand)   // need to print landscape
    //  format with a 90 degree counter clockwise rotation from portrait
    {
        WORD        i, DibCol,  //  identifies each byte in a DIB scanline
            eOutputWidth = HighScanLine - LowScanLine,
                //  actual number of non-white pixels per scanline
            eBlockSize = nBytesPerLogicalSlice * eOutputWidth,
            ePhysBlockSize = nBytesPerPhysicalSlice * eOutputWidth;

        for(DibCol = 0 ; DibCol + nBytesPerLogicalSlice <= eDibWidthBytes ; 
            DibCol += nBytesPerLogicalSlice )
        {
            //  print scanlines only in multiples of nLogicalPins
            //  hopefully, bands are sized in multiples of nLogicalPins

            BYTE  huge  *  hpSrcPos;
            WORD    iScan,  j;

            hpSrcPos = (BYTE huge *)lpDibBits + DibCol + 
                            l_mul(LowScanLine, aDibWidthBytes);
                  //  always points to the same DIB  scanline
            lpTgtPos = lpOutputBuf;

            for(iScan = LowScanLine ; iScan < HighScanLine ; iScan++)
            {
                LPBYTE  lpTmpTgt;
                BYTE  huge  *  hpTmpSrc;

                hpTmpSrc = hpSrcPos;

                for(j = 0 ; j < nBytesPerPhysicalSlice ; j++)
                {
                    //  lpScrPos  will point to first byte of the 
                    //  nBytesPerLogicalSlice that need to be transferred 
                    //  to the holding buffer.

                    lpTmpTgt = lpTgtPos;
                    //  separate bytes into interlace groups
                    for(i = 0 ; i < interlace ; i++)
                    {
                        *lpTmpTgt = *(hpTmpSrc++);
                        lpTmpTgt += ePhysBlockSize;
                    }

                    lpTgtPos++;
                }
                hpSrcPos += aDibWidthBytes;
            }

            if (!IsHorizBandWhite(lpOutputBuf, eBlockSize))
            // something to print
            {
                LPBYTE  lpSrcBuf = lpOutputBuf;

                if(interlace > 1)
                    Unterlace(lpOutputBuf, interlace, ePhysBlockSize);

                for(i = 0 ; i < interlace ; i++)
                //  print physical scans one at a time.
                {
                    BlockOut(lpdv, LowScanLine, xOffset + DibCol * 8 + i,
                                      lpSrcBuf, ePhysBlockSize, 0);
                    lpSrcBuf += ePhysBlockSize;
                }
            }
        }
    }
    else    // portrait
    {
        BYTE  huge  *  hpSrcPos;
        LPBYTE         lpSrcPos;
        long    bytesRemaining;
        WORD    iScan,      //  specifies first scanline in current block
                ScanGrp,    //  each ScanGrp contains 8 * interlace scanLines
                srcBlockSize,  //  includes DWORD  alignment bytes
                srcPhysBlockSize,  //  includes DWORD  alignment bytes
                sOffset;  //  used to determine
                   // if Block crosses 64k segment


        lpHoldingBuf = GlobalLock(lpdv->hTransBuf);
            //  the size of this buffer should be srcBlockSize
            //  if Portrait Mode is selected, NULL otherwise

        srcBlockSize = aDibWidthBytes * nLogicalPins;  // < 64k
        srcPhysBlockSize = aDibWidthBytes * nPhysicalPins;
        bytesRemaining = biImageSize ; 

        for(iScan = 0  ; bytesRemaining >= srcBlockSize ; 
                    bytesRemaining -= srcBlockSize, iScan += nLogicalPins)
        {
            WORD  j;
            // step through srcDIB  block by block.
            // iScan:  identifies the smallest scan number contained in
            // each Block being processed.  Scan numbers are referenced
            // to start of Output Band.

            hpSrcPos = (BYTE huge *)lpDibBits + bytesRemaining - srcBlockSize;
                //  hpSrcPos  points to start of Block

            //  detect segment boundary
            sOffset = (WORD)((PBYTE)hpSrcPos);
            if(sOffset + srcBlockSize - 1 < sOffset)
            {
                WORD  i;

                lpTgtPos = lpHoldingBuf;

                for(i = 0 ; i < srcBlockSize ; i++)
                    *(lpTgtPos++) = *(hpSrcPos++);
                hpSrcPos = lpHoldingBuf;
            }
            lpSrcPos = hpSrcPos;  //  use far ptr for efficiency
                //  points to first byte in each block.  Start with
                //  block containing portion of DIB located in High
                //  memory  which corresponds the top of the image.

            if(IsHorizBandWhite((LPBYTE)lpSrcPos, srcBlockSize) )
                continue;

            for(ScanGrp = nBytesPerPhysicalSlice - 1 ; (short)ScanGrp >= 0 ; 
                   ScanGrp--, lpSrcPos += aDibWidthBytes * interlace * 8)
            {
                //  point to first scanline in the ScanGrp 
                //  note the first ScanGrp to be processed is
                //  located near the end of the srcBlock.
                lpTgtPos = lpOutputBuf + ScanGrp;

                bmTranspose(lpSrcPos, lpTgtPos, -aDibWidthBytes * interlace, 
                    nBytesPerPhysicalSlice - 1);
                    
            }
                
            //  print contents of OutputBuf.  Note the order of each 
            //  physical pass is inverted.

            for(j = 0 ; j < interlace ; j++)
            {
                BlockOut(lpdv, 0, yOffset + iScan + j ,
                         lpOutputBuf + (interlace - 1 - j) * 
                            srcPhysBlockSize , PhysBlockSize, 0);
            }
        }
        GlobalUnlock(lpdv->hTransBuf);
    }  //  end  if portrait

    WriteChannel(lpdv, CMD_CMP_END);
    WriteChannel(lpdv, CMD_RES_ENDGRAPHICS);

    GlobalUnlock(lpdv->hBuf);
}  //  end ldibdump
