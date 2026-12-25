//  dibtoRGB.c - this module performs a stretchdib function
//  to cause a rectangle in the source DIB bitmap to be
//  stretched to completely occupy a larger rectangle in
//  the target bitmap.  

//  what about color mapping?  RonG says
//  a 24 bit picture which has different shades of blue
//  gets mapped into a 3 bit picture which is all blue.
//  use this method.

//  I assume the BITMAP structure in lpdv is fully defined.
//  ie its bmWidth and bmHeight  is larger than intersecRect.
//  There is buffer space to hold this many bytes x color.

//  assume right shift will zero leftmost bits.

//  ???  can fmemcpy  or  Copy()  handle  nBytes = 0
//  
// if dest bitmap is color (if bmPlanes > 1), assume RGB format. YES.
//  
// the only time you need to apply the ScaleFactor is when you are
// taking values from the lpdv  structure.  Those are always in
// units of the printers highest resolution.
// All other quantitites (like dest bitmap extents) are in
// device units and need no scaling.
//
//
// cases covered by this function:
//  src bitmap 1, 4, 8 or 24 color
//  dest bitmap 3 color RGB interlaced or B & W.
//  no Halftoning is performed however.
//  stretching factor is less than 256.
//
// note on banding and cooridinates:
// the Src and Dest cooridinates and extents
// passed into DibToRGBdevice()  are referenced to an entire
// source or destination bitmap.  However if banding is
// applied, the destination bitmap can contain only one band -
// a portion of the Dest rectangle.

#include "generic.h"
#include "half.h"
#include <memory.h>
#define DIB_SET     0  	         // External (DIB) to internal (RGB)
#define DIB_GET     1            // Internal (RGB) to external (DIB)
#define SRCCOPY     (DWORD)0x00CC0020    // dest = source
#define WHITENESS   (DWORD)0x00FF0062   // dest = WHITE


typedef RGBQUAD FAR *LPRGBQUAD;
typedef RGBTRIPLE FAR *LPRGBTRIPLE;
typedef LPSTR LPBR;



// -----------------* defined functions *------------------------------
//
// void NEAR PASCAL Build8ColorMap(LPBITMAPINFOHEADER lpBitmapInfoHeader, 
//          BYTE FAR *lpmap);
//
// int NEAR PASCAL DibToRGBdevice(LPDV, WORD, WORD, WORD, WORD, WORD, WORD,
//        WORD, WORD, LPSTR, LPBITMAPINFOHEADER, LPDRAWMODE, LPRECT);
//
    void NEAR PASCAL Build2ColorMap(LPBITMAPINFOHEADER lpBitmapInfoHeader, 
        BYTE FAR *lpmap);
//---------------------------------------------------------------------


/*  --------------- DibToRGBdevice()  ---------------------------*\

    history: Oct 16, 1990  ported from hppcl\dibtodev.c 
        by Peter Wong
        Dec 19, 1990 added support for color to color stretching.
        by [peterWo]
        
    notes: code assumes MulDiv(x, y, x) == UMulDiv(x, y, x)  ==  y
        UMulDiv() truncates but fast, but MulDiv()  rounds.

        long integer multiplication or any operation involving longs
        is not permitted unless you specify medium model!

        MAKELONG(low, high)  is the Macro defined in Windows.h
        which is opposite of the one defined in Printers.h

        assume:  LOWORD(bmHdr.bmBits) == 0
                bmHdr.bmSegmentIndex != 0

    return value:  number of source lines processed
                    zero if no overlap between clipping rectangle
                    and source rectangle.
                    -1  if case cannot be handled.

\*-----------------------------------------------------------------*/

int NEAR PASCAL DibToRGBdevice(
    LPDV    lpdv,     //  describes destination bitmap 
    WORD    DestX,    //  X and Y coordinates of upper left hand
    WORD    DestY,    //  corner of destination bitmap.
    WORD    DestXE,    WORD DestYE,
    WORD    SrcX,     //  start transfer at this position within the scanline
    WORD    SrcY,     //  lowest valued scanline to be transferred
    WORD    SrcXE,    WORD SrcYE,
    LPSTR    lpBits,                // pointer to src DIBitmap Bits
    LPBITMAPINFOHEADER lpBitmapInfoHeader,    
                    // pointer to src DIBitmap info Block
    LPDRAWMODE lpdm,
    LPRECT    lpClip
)
{
    BYTE  huge * hpSrcScanLine;   //  points to first byte of the each src scanline
                                //  that will be transfered to tgt bitmap
    LPBYTE  lpDestScanLine;  //  points to first byte in the dest
                         //  scanline which is to be written upon.

    BYTE bitsPerPel,
        colorMap[256],  // used for converting 1, 4 and 8 bitsPerPel color
                        //  to 3 bit RGB color
        destPlanes = lpdv->bmHdr.bmPlanes,
        firstDestBit,
        firstSrcBit;    //  indicates which bit in hpSrcScanLine will
                        //  the transfer begin at.
                        //  firstSrcBit = zero is the most significant
                        //  firstSrcBit =  7  is the least.
    //  firstSrcBit is established once before we enter the transfer
    //  loop and is not changed thereafter.  
    //  hpSrcScanLine is initialized before entering the transfer loop
    //  and is decremented by aDibWidthBytes to point to the
    //  previous source scanline.

    WORD aDibWidthBytes,  //  an offset of this amount accesses the next
                            //  DIB scanline.
        scansInBlock,   //  tracks number of scanlines remaining
                        //  in destination segment.
        destScanOffset,  //  offset from start of destination scanline
                        //  where the first bytes will be transferred.
        redOffset, blueOffset, greenOffset,  
                        //  offset from lpDestByte 
                        //  (in red scanline) needed to reach corresponding
                        //  byte in green and blue scanlines.
                        //  or to reach next red scanline.
        DestLen,  //  number of bytes transferred to dest Scanline
        SrcLen,  //  number of bytes transferred from source Scanline
        DestScan, SrcScan;  //  zero-based scanline numbers  in this case,
                            //  DestScan = 0 is Highest value memory
                            //  being transferred.  SrcScan = 0 is
                            //  smallest value memory.

    RECT rcDest, rcIntersect;
    POINT band_offset;
    BYTE lowNyble;  /*  actually used as a  BOOL  */

    LPBYTE  lpCountTable, lpScanBuf;   //  see comments further down
    HANDLE  hBuf;             //  dynamically allocated buffers



    if ((DestXE <= SrcXE) || (DestYE <= SrcYE)) 
        return -1;       // the below code assumes we are scaling up

    bitsPerPel = lpBitmapInfoHeader->biBitCount;


    //------------------ deal with the clipping -----------------
    // compute intersection of Dest rect and clipping rect

    rcDest.left = DestX;
    rcDest.top  = DestY;
    rcDest.right = DestX + DestXE;
    rcDest.bottom = DestY + DestYE;

    // make sure intersection is non empty, and exit if there is no work 
    // to be done

    if (!IntersectRect(&rcIntersect, lpClip, &rcDest))
        return 0;

    // now rcIntersect holds actual area where we are going to
    // output to.  we need to determine the src rectangle which
    // corresponds to this output rectangle.
    // The cooridinate (x=y=0) always refers to portion of (src or dest)
    // bitmap at the smallest memory location.  Remember small values 
    // of SrcY correspond to large values of DestY.

    SrcX += MulDiv(rcIntersect.left - rcDest.left, SrcXE, DestXE);
    SrcY += MulDiv(rcDest.bottom - rcIntersect.bottom, SrcYE, DestYE);
    SrcXE = MulDiv(rcIntersect.right - rcDest.left, SrcXE, DestXE) - SrcX;
    SrcYE = MulDiv(rcDest.bottom - rcIntersect.top, SrcYE, DestYE) - SrcY;

    // offset Destination to account for band offset
    // assume entire rcDest  will fit inside Dest bitmap.

    DestXE = rcIntersect.right - rcIntersect.left;
    DestYE = rcIntersect.bottom - rcIntersect.top;
    DestX = rcIntersect.left - lpdv->ctl.ptOffset.x;
    DestY = rcIntersect.top - lpdv->ctl.ptOffset.y;

    // opaque the target background (make it white) 

    dmBitblt(&(lpdv->bmHdr), DestX, DestY,
        NULL, 0, 0,   DestXE, DestYE,
        (LONG)WHITENESS, NULL, lpdm);

    //---------------- get pointers to the DIB data --------------

    // aDibWidthBytes is the width of one scan line.
    // DIB scanlines are on DWORD boundaries so this needs to be 
    // rounded up

    aDibWidthBytes = (((WORD)lpBitmapInfoHeader->biWidth * bitsPerPel + 31) >> 3) & 0xFFFC;

    greenOffset = lpdv->bmHdr.bmWidthBytes;
    blueOffset = 2 * greenOffset;
    redOffset = destPlanes * greenOffset;

    if(destPlanes == 1)
        Build2ColorMap(lpBitmapInfoHeader, colorMap);
    else
        Build8ColorMap(lpBitmapInfoHeader, colorMap);


    // initialize so hpSrcScanLine points to highest mem scanline 
    //    in Src_rect to be transferred.

    hpSrcScanLine = (BYTE huge *)lpBits + l_mul(aDibWidthBytes, 
                                                    SrcY + SrcYE - 1);    

    //  this block computes the starting offsets and number of bytes
    //  to be copied for the source and destination scanlines
    //  since we may copy only a portion of each scanline.
    {
        WORD  leftMargBits, leftMargBytes;  
                // number of leftmost bytes to ignore
                // on each src scan.
        long  BitsToEnd;
        
        leftMargBits = l_mul(SrcX , bitsPerPel);
        leftMargBytes = leftMargBits >> 3;
        hpSrcScanLine += leftMargBytes;   //  start Src transfer here
        firstSrcBit = (BYTE)leftMargBits & 7;
        BitsToEnd = l_mul(SrcXE + SrcX, bitsPerPel);
        SrcLen = ((BitsToEnd + 7) >> 3) - leftMargBytes;
            //  process this many bytes per SrcScanLine
        destScanOffset = DestX >> 3;
        firstDestBit = DestX & 7;
        DestLen = ((DestX + DestXE + 7) >> 3) - destScanOffset;
            //  process this many bytes per DestScanLine
    }

    //  This block determines the location in the Dest bitmap
    //  where the first SrcScanline will be transferred.
    //  This is the location of scanline DestY.
    {
        WORD  offsetBlocks, offsetLines;

        scansInBlock = lpdv->bmHdr.bmScanSegment;
        offsetBlocks = DestY / scansInBlock;
        offsetLines = DestY % scansInBlock;
        scansInBlock -= offsetLines + 1;   
            //  if we are starting in the middle of a segment, 
            //  there are not a full set of scanlines to process.
            //  the + 1 is because we want valid values
            //  for scansInBlock to be zero based.
        lpDestScanLine = (LPSTR)MAKELONG(destScanOffset + 
                        offsetLines * redOffset, 
                        HIWORD(lpdv->bmHdr.bmBits) +
                        lpdv->bmHdr.bmSegmentIndex * offsetBlocks);
    }

    //  Allocate both the buffer used
    //  if src scan crosses Segment Boundary.
    //  and to hold CountTable,  use only one GlobalAlloc.

    if(!(hBuf = GlobalAlloc(GMEM_MOVEABLE , SrcLen + SrcXE)))
        return(-1);
    lpScanBuf = (LPBYTE)GlobalLock(hBuf);
    lpCountTable = lpScanBuf + SrcLen;


    //  This block initializes lpCountTable[].
    //  for every src X value used to index the table, 
    //  this table provides a count of the number
    //  of dest X values which the src pixel should map onto.
    //  for example if SrcXE * 2 = DestXE, this array will be filled with
    //  2's.  Valid indicies to the table range from 0 to < SrcXE
    {
        WORD  srcX, newX, prevsX = 0;
        LPBYTE  lpEntry = lpCountTable;

        for(srcX = 1 ; srcX <= SrcXE ; srcX++)
        {
            newX = UMulDiv(srcX, DestXE, SrcXE);
            *(lpEntry++) =  newX - prevsX;
            prevsX = newX;
        }
    }

    if(destPlanes == 1)
        goto  BWPRINTER;  //  separate loop for Black and White printing
                          //   no HALFTONING.
    for(SrcScan = DestScan = 0 ; SrcScan < SrcYE ; SrcScan++,  
                            hpSrcScanLine -= aDibWidthBytes)
    {
        LPBYTE  lpSrcByte, lpDestByte,
                    //  points to individual bytes in a ScanLine.
                lpModel;  //  points to the initialized dest scanline
                        //   which may now be used to clone subsequent
                        //  scanlines.
        BYTE    redByte, greenByte, blueByte,
            destBits,  //  index to each destination bit
            srcBit,  //  index to each source bit.  
            srcByte, //  holds one byte from source DIB
                    // srcBit and srcByte are used only if bitsPerPel == 1.
            rgbValue,  // only the lowest 3 bits are significant
                        //  and determines directly whether
                        //  the Red, Green and Blue  is on or off
            rgbTemp,
            DestPerSrc;     //  how many dest pels in this scanline
                            //  should this src pel affect?
        WORD  i, j,     // loop counters
            LastDestScan;  //  clone lpModel until this scanline is
                            //  reached.

        {    //  detect segment boundary
            //  perform block copy without resorting to Huge pointers.
            //  check to see if assembly code in fmemcpy is just far pointers.
            WORD  sOffset, nBytes,
                overExtend;  // number of bytes in scanline 
                            //  extending into next segment
    
            sOffset = (WORD)((PBYTE)hpSrcScanLine);
            overExtend = sOffset + SrcLen;
            if(overExtend - 1 < sOffset)    //  unsigned compare
            {
                nBytes =  SrcLen - overExtend;
                Copy(lpScanBuf, (LPSTR)hpSrcScanLine, nBytes);
                Copy(lpScanBuf + nBytes, (LPBYTE)(hpSrcScanLine + nBytes),
                    overExtend);  

                lpSrcByte = lpScanBuf;

                // allow the user to do something while we
                // rasterize.  

                if (lpdv->hDC  &&  !QueryAbort(lpdv->hDC, 0))
                {
                    GlControl(lpdv, ABORTDOC, NULL, NULL);
                    goto QUIT;
                }
            }
            else
                lpSrcByte = hpSrcScanLine;
        }

        lpDestByte = lpDestScanLine;
        
        //  transfer one line from hpSrcScanLine to destScanLine
        //  this is performed by the code in the switch statement

        blueByte = greenByte = redByte = 0xFF;
            //  any uninitialized bits at start of scanline should be white
        destBits = firstDestBit;

        switch (bitsPerPel)  //  assume dest bitmap is RGB color!
                            //   code as if preparing to translate
                            //   in assembler.
        {
            case 1:
                srcBit = firstSrcBit;
                srcByte = *lpSrcByte;
                srcByte <<= srcBit;    //  prepare srcByte so next
                                        //  right shift extracts
                                        //  desired bit into carryflag.  
                                        //  In C we just use a mask to
                                        //  extract the info.

                for(i = 0 ; i < SrcXE ; i++)
                {
                    if(srcBit >= 8)
                    {
                        srcByte = *(++lpSrcByte);  //  assign only while
                        srcBit = 0;                 //  lpSrcByte is in range
                    }

                    rgbValue = colorMap[(srcByte & 0x80) ? 1 : 0] ;
                    srcByte <<= 1;      //  advance to next bit.
                    srcBit++;       

                    DestPerSrc = lpCountTable[i];

                    for(j = 0 ; j < DestPerSrc ; j++)
                    {
                        //  use rgbValue to alter low order bit 
                        //  on each of 3 bytes.
                        rgbTemp = rgbValue;

                        blueByte = (blueByte << 1) | (rgbTemp & 1);
                        rgbTemp >>= 1;
                        greenByte = (greenByte << 1) | (rgbTemp & 1);
                        rgbTemp >>= 1;
                        redByte = (redByte << 1) | (rgbTemp & 1);

                        destBits++;

                        if(destBits >= 8)
                        {
                            destBits = 0;
                            lpDestByte[blueOffset] = blueByte;
                            lpDestByte[greenOffset] = greenByte;
                            *(lpDestByte++) = redByte;
                        }
                    }
                }
                break;
            
            case 4:
                lowNyble = firstSrcBit;

                for(i = 0 ; i < SrcXE ; i++, lowNyble = !lowNyble)
                {
                    rgbValue = colorMap[lowNyble ? (*lpSrcByte & 0x0F) :
                                    (*lpSrcByte >> 4)];
                    DestPerSrc = lpCountTable[i];

                    for(j = 0 ; j < DestPerSrc ; j++)
                    {
                        //  use rgbValue to alter low order bit 
                        //  on each of 3 bytes.
                        rgbTemp = rgbValue;

                        blueByte = (blueByte << 1) | (rgbTemp & 1);
                        rgbTemp >>= 1;
                        greenByte = (greenByte << 1) | (rgbTemp & 1);
                        rgbTemp >>= 1;
                        redByte = (redByte << 1) | (rgbTemp & 1);

                        destBits++;

                        if(destBits >= 8)
                        {
                            destBits = 0;
                            lpDestByte[blueOffset] = blueByte;
                            lpDestByte[greenOffset] = greenByte;
                            *(lpDestByte++) = redByte;
                        }
                    }
                    if(lowNyble)
                        lpSrcByte++;
                }
                break;
            case 8:
                for(i = 0 ; i < SrcXE ; i++)
                {
                    rgbValue = colorMap[*(lpSrcByte++)];
                    DestPerSrc = lpCountTable[i];

                    for(j = 0 ; j < DestPerSrc ; j++)
                    {
                        //  use rgbValue to alter low order bit 
                        //  on each of 3 bytes.
                        rgbTemp = rgbValue;

                        blueByte = (blueByte << 1) | (rgbTemp & 1);
                        rgbTemp >>= 1;
                        greenByte = (greenByte << 1) | (rgbTemp & 1);
                        rgbTemp >>= 1;
                        redByte = (redByte << 1) | (rgbTemp & 1);

                        destBits++;

                        if(destBits >= 8)
                        {
                            destBits = 0;
                            lpDestByte[blueOffset] = blueByte;
                            lpDestByte[greenOffset] = greenByte;
                            *(lpDestByte++) = redByte;
                        }
                    }
                }
                break;
            case 24:
                for(i = 0 ; i < SrcXE ; i++, lpSrcByte += 3)
                {
                    
                    DestPerSrc = lpCountTable[i];

                    for(j = 0 ; j < DestPerSrc ; j++)
                    {
                        //  use DIB data directly to alter low order bit 
                        //  on each of 3 bytes.
                        redByte <<= 1;
                        greenByte <<= 1;
                        blueByte <<= 1;
                        if(((LPRGBTRIPLE)lpSrcByte)->rgbtRed & 0x80)
                                (redByte |= 1);
                        if(((LPRGBTRIPLE)lpSrcByte)->rgbtGreen & 0x80)
                                (greenByte |= 1);
                        if(((LPRGBTRIPLE)lpSrcByte)->rgbtBlue & 0x80)
                                (blueByte |= 1);

                        destBits++;

                        if(destBits >= 8)
                        {
                            destBits = 0;
                            lpDestByte[blueOffset] = blueByte;
                            lpDestByte[greenOffset] = greenByte;
                            *(lpDestByte++) = redByte;
                        }
                    }
                }
                break;
        }
        if(destBits)        //  write any partial bytes out
        {
            BYTE  whiteByte = 0xFF;

            whiteByte >>= destBits;
            redByte <<= 8 - destBits;
            greenByte <<= 8 - destBits;
            blueByte <<= 8 - destBits;
            redByte |= whiteByte;    //  whiten any uninitialized
            greenByte |= whiteByte;  //  bit fields.
            blueByte |= whiteByte;

            lpDestByte[blueOffset] = blueByte;
            lpDestByte[greenOffset] = greenByte;
            lpDestByte[0] = redByte;
        }

        lpModel = lpDestScanLine;
        //  This block of code is used to determine the next Dest Scanline.
        //  a simple increment if it resides in the same segment else
        //  jump to next segment.
        {  
            if(scansInBlock)
                lpDestScanLine += redOffset;
            else
            {
                scansInBlock = lpdv->bmHdr.bmScanSegment;
                lpDestScanLine = (LPSTR)MAKELONG(destScanOffset, 
                        HIWORD(lpDestScanLine) + lpdv->bmHdr.bmSegmentIndex);
            }
            scansInBlock--;
        }
        DestScan++;

        LastDestScan = UMulDiv(SrcScan + 1, DestYE, SrcYE);

        //  this for loop is executed if one src scanline maps into
        //  more than one destination scanline.  We just clone the
        //  first dest scanline (lpModel)  instead of repeating the
        //  bit stretching.
        for( ; DestScan < LastDestScan ; DestScan++)
        {
            Copy(lpDestScanLine, lpModel, DestLen + blueOffset);
            //  duplicate all three RGB scanlines in one pass

            //  increment lpDestScanLine same as previous block

            if(scansInBlock)
                lpDestScanLine += redOffset;
            else
            {
                scansInBlock = lpdv->bmHdr.bmScanSegment;
                lpDestScanLine = (LPSTR)MAKELONG(destScanOffset, 
                        HIWORD(lpDestScanLine) + lpdv->bmHdr.bmSegmentIndex);
            }
            scansInBlock--;
        }
    }
goto  QUIT;

BWPRINTER:

    for(SrcScan = DestScan = 0 ; SrcScan < SrcYE ; SrcScan++,  
                            hpSrcScanLine -= aDibWidthBytes)
    {
        LPBYTE  lpSrcByte, lpDestByte,
                    //  points to individual bytes in a ScanLine.
                lpModel;  //  points to the initialized dest scanline
                        //   which may now be used to clone subsequent
                        //  scanlines.
        BYTE    destByte, color, 
            destBits,  //  index to each destination bit
            srcBit,  //  index to each source bit.  
            srcByte, //  holds one byte from source DIB
                    // srcBit and srcByte are used only if bitsPerPel == 1.
            DestPerSrc;     //  how many dest pels in this scanline
                            //  should this src pel affect?
        WORD  i, j,     // loop counters
            LastDestScan;  //  clone lpModel until this scanline is
                            //  reached.

        {    //  detect segment boundary
            //  perform block copy without resorting to Huge pointers.
            //  check to see if assembly code in fmemcpy is just far pointers.
            WORD  sOffset, nBytes,
                overExtend;  // number of bytes in scanline 
                            //  extending into next segment
    
            sOffset = (WORD)((PBYTE)hpSrcScanLine);
            overExtend = sOffset + SrcLen;
            if(overExtend - 1 < sOffset)    //  unsigned compare
            {
                nBytes =  SrcLen - overExtend;
                Copy(lpScanBuf, (LPSTR)hpSrcScanLine, nBytes);
                Copy(lpScanBuf + nBytes, (LPBYTE)(hpSrcScanLine + nBytes),
                    overExtend);  

                lpSrcByte = lpScanBuf;

                // allow the user to do something while we
                // rasterize.  

                if (lpdv->hDC  &&  !QueryAbort(lpdv->hDC, 0))
                {
                    GlControl(lpdv, ABORTDOC, NULL, NULL);
                    goto QUIT;
                }
            }
            else
                lpSrcByte = hpSrcScanLine;
        }

        lpDestByte = lpDestScanLine;
        
        //  transfer one line from hpSrcScanLine to destScanLine
        //  this is performed by the code in the following for loop

        destByte = 0xFF;
            //  any uninitialized bits at start of scanline should be white
        destBits = firstDestBit;

        switch (bitsPerPel)  //  assume dest bitmap is RGB color!
                            //   code as if preparing to translate
                            //   in assembler.
        {
            case 1:
                srcBit = firstSrcBit;
                srcByte = *lpSrcByte;
                srcByte <<= srcBit;    //  prepare srcByte so next
                                        //  right shift extracts
                                        //  desired bit into carryflag.  
                                        //  In C we just use a mask to
                                        //  extract the info.

                for(i = 0 ; i < SrcXE ; i++)
                {
                    if(srcBit >= 8)
                    {
                        srcByte = *(++lpSrcByte);  //  assign only while
                        srcBit = 0;                 //  lpSrcByte is in range
                    }

                    color = colorMap[srcByte >> 7] ;
                    srcByte <<= 1;      //  advance to next bit.
                    srcBit++;       

                    DestPerSrc = lpCountTable[i];

                    for(j = 0 ; j < DestPerSrc ; j++)
                    {
                        //  use color to alter low order bit 
                        //  on destByte

                        destByte = (destByte << 1) | color;

                        destBits++;

                        if(destBits >= 8)
                        {
                            destBits = 0;
                            *(lpDestByte++) = destByte;
                        }
                    }
                }
                break;
            
            case 4:
                lowNyble = firstSrcBit;

                for(i = 0 ; i < SrcXE ; i++, lowNyble = !lowNyble)
                {
                    color = colorMap[lowNyble ? (*lpSrcByte & 0x0F) :
                                    (*lpSrcByte >> 4)];
                    DestPerSrc = lpCountTable[i];

                    for(j = 0 ; j < DestPerSrc ; j++)
                    {
                        //  use color to alter low order bit 
                        //  on destByte

                        destByte = (destByte << 1) | color;

                        destBits++;

                        if(destBits >= 8)
                        {
                            destBits = 0;
                            *(lpDestByte++) = destByte;
                        }
                    }
                    if(lowNyble)
                        lpSrcByte++;
                }
                break;
            case 8:
                for(i = 0 ; i < SrcXE ; i++)
                {
                    color = colorMap[*(lpSrcByte++)];
                    DestPerSrc = lpCountTable[i];

                    for(j = 0 ; j < DestPerSrc ; j++)
                    {
                        //  use color to alter low order bit 
                        //  on destByte

                        destByte = (destByte << 1) | color;

                        destBits++;

                        if(destBits >= 8)
                        {
                            destBits = 0;
                            *(lpDestByte++) = destByte;
                        }
                    }
                }
                break;
            case 24:
                for(i = 0 ; i < SrcXE ; i++, lpSrcByte += 3)
                {
                    BYTE  redByte, greenByte, blueByte;

                    redByte = ((LPRGBTRIPLE)lpSrcByte)->rgbtRed;
                    greenByte = ((LPRGBTRIPLE)lpSrcByte)->rgbtGreen;
                    blueByte = ((LPRGBTRIPLE)lpSrcByte)->rgbtBlue;
                    color = (INTENSITY(redByte, greenByte, blueByte)
                                 & 0x80) ? 1 : 0 ;
                    
                    DestPerSrc = lpCountTable[i];

                    for(j = 0 ; j < DestPerSrc ; j++)
                    {
                        //  use color to alter low order bit 
                        //  on destByte

                        destByte = (destByte << 1) | color;

                        destBits++;

                        if(destBits >= 8)
                        {
                            destBits = 0;
                            *(lpDestByte++) = destByte;
                        }
                    }
                }
                break;
        }
        if(destBits)        //  write any partial bytes out
        {
            BYTE  whiteByte = 0xFF;

            whiteByte >>= destBits;
            destByte <<= 8 - destBits;
            destByte |= whiteByte;    //  whiten any uninitialized
                                      //  bit fields.

            lpDestByte[0] = destByte;
        }

        lpModel = lpDestScanLine;
        //  This block of code is used to determine the next Dest Scanline.
        //  a simple increment if it resides in the same segment else
        //  jump to next segment.
        {  
            if(scansInBlock)
                lpDestScanLine += redOffset;
            else
            {
                scansInBlock = lpdv->bmHdr.bmScanSegment;
                lpDestScanLine = (LPSTR)MAKELONG(destScanOffset, 
                        HIWORD(lpDestScanLine) + lpdv->bmHdr.bmSegmentIndex);
            }
            scansInBlock--;
        }
        DestScan++;

        LastDestScan = UMulDiv(SrcScan + 1, DestYE, SrcYE);

        //  this for loop is executed if one src scanline maps into
        //  more than one destination scanline.  We just clone the
        //  first dest scanline (lpModel)  instead of repeating the
        //  bit stretching.
        for( ; DestScan < LastDestScan ; DestScan++)
        {
            Copy(lpDestScanLine, lpModel, DestLen);

            //  increment lpDestScanLine same as previous block

            if(scansInBlock)
                lpDestScanLine += redOffset;
            else
            {
                scansInBlock = lpdv->bmHdr.bmScanSegment;
                lpDestScanLine = (LPSTR)MAKELONG(destScanOffset, 
                        HIWORD(lpDestScanLine) + lpdv->bmHdr.bmSegmentIndex);
            }
            scansInBlock--;
        }
    }


QUIT:
    GlobalUnlock(hBuf);
    GlobalFree(hBuf);

    return SrcYE;
}

/*  Build8ColorMap() - Map up to 256 colors into just 8 RGB colors  */


void NEAR PASCAL Build8ColorMap(LPBITMAPINFOHEADER lpBitmapInfoHeader, BYTE FAR *lpmap)
{
    //  bits in ColorMap are to be interpreted as follows:  
    //  0x04  means turn on red
    //  0x02  means turn on green
    //  0x01  means turn on blue

    int table_size;
    LPRGBQUAD lppal;

    if (lpBitmapInfoHeader->biBitCount == 24)
        return;

    table_size = (1 << lpBitmapInfoHeader->biBitCount);
    lppal = (LPRGBQUAD)((LPSTR)lpBitmapInfoHeader + lpBitmapInfoHeader->biSize);

    while (table_size--) 
    {
        *lpmap = 0;
        if(lppal->rgbRed & 0x80)
            *lpmap |= 0x04;
        if(lppal->rgbGreen & 0x80)
            *lpmap |= 0x02;
        if(lppal->rgbBlue & 0x80)
            *lpmap |= 0x01;
        lpmap++;
        lppal++;
    }
}


/*  Build2ColorMap() - Map up to 256 colors into just 2 colors  */


void NEAR PASCAL Build2ColorMap(LPBITMAPINFOHEADER lpBitmapInfoHeader, 
    BYTE FAR *lpmap)
{
    //  bits in ColorMap are to be interpreted as follows:  
    //  0x01  means white
    //  0x00  means black

    int table_size;
    LPRGBQUAD lppal;

    if (lpBitmapInfoHeader->biBitCount == 24)
        return;

    table_size = (1 << lpBitmapInfoHeader->biBitCount);
    lppal = (LPRGBQUAD)((LPSTR)lpBitmapInfoHeader + lpBitmapInfoHeader->biSize);

    while (table_size--) 
    {
        *lpmap++ = (INTENSITY(lppal->rgbRed, lppal->rgbGreen, lppal->rgbBlue)
                    & 0x80) ? 1 : 0 ;
        lppal++;
    }
}

#if 0


//  this runs faster on 386:
//  if the rgbValues stored in graymap[]  are
//  DWORD  objects in which all bits are zero except for
//  bit 16 SET  if red
//  bit 8  SET  if green
//  bit 0  SET  if blue

for(j = 0 ; j < DestPerSrc ; j++)
{
    //  use rgbValue to alter low order bit 
    //  on each of 3 bytes. 
    //  all 3 bytes are stored in eax as  
    //  31-unused-24|23-red-16|15-green-8|7-blue-0
    eax <<= 1;
    eax |= rgbValue;

    destBits++;

    if(destBits >= 8)
    {
        destBits = 0;
        lpDestByte[blueOffset] = al;
        lpDestByte[greenOffset] = ah;
        eax >>= 8;
        *(lpDestByte++) = ah;
    }
}


// kensy  suggested this 286 code:
for(j = 0 ; j < DestPerSrc ; j++)
{
    //  use rgbValue to alter low order bit 
    //  on each of 3 bytes.
    rgbTemp = rgbValue;

    blueByte = (blueByte << 1) | (rgbTemp & 1);
    rgbTemp >>= 1;
    greenByte = (greenByte << 1) | (rgbTemp & 1);
    rgbTemp >>= 1;
    redByte = (redByte << 1) | (rgbTemp & 1);

    destBits++;

    if(destBits >= 8)
    {
        destBits = 0;
        lpDestByte[blueOffset] = blueByte;
        lpDestByte[greenOffset] = greenByte;
        *(lpDestByte++) = redByte;
    }
}


#endif
