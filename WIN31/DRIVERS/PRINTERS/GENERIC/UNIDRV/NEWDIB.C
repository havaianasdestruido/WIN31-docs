//--------------------------* newdib.c *---------------------------------
// this module contains one function:  newDIBtoRGBbitmap()
// this function implements  all functionality needed to
// tranfer an image in the DIB format to the device format.
// This function is called by the three Unidrv entry points
// in dib.c .  These entry points are:
//  GlSetDIBitsToDevice()
//  GlDeviceBitmapBits()
//  GlStretchDIB()
// 
// Actions: newDIBtoRGBbitmap()  will accept any DIB format
// bitmap as input, perform user-selected dithering
// and write to the device bitmap  (currently 1 plane or 3 plane).
// Any combination of scaling, DIB format, Dest format and dithermode
// may be used.  Currently supported parameters are:
//  scaling: one-to-one, scale up dest, scale down dest
//          X and Y axis may be scaled independently
//  DIB format:  1, 4, 8, 24 bits per pixel supported
//      standard uncompressed format only
//      each scanline DWORD aligned, < 64k in length
//      entire DIB may be greater than 64k.
//  Dest format: 1 or 3 planes, one bit per plane.
//      (8 pixels per byte) no intensity values are stored.
//      no scanline crosses 64k segment, but bitmap
//      may occupy multiple segments.
//  dithermodes:
//      no dithering(stretching) - one src pixel is mapped to one or more
//          dest pixels.
//      no dithering (compress) - one destination pixel is defined
//          by several src pixels.  Three methods are availible:
//          Pick-one: The last src pixel in the group determines the
//              dest pixel.
//          OR-mode:  The logical OR of the src pixels is the dest pixel.
//          AND-mode:  The logical AND of the src pixels is the dest pixel.
//
//      halftoning:  simulate varying intensities on the destination
//          bitmap (which has only one bit per plane) using a halftoning
//          grid.  A coarse and fine grid are availible.
//      random halftoning:  a random number generator is used instead of
//          a fixed grid of numbers.
//  
//-------------------------------------------------------------------

#include "generic.h"
#include  "dib.h"
#include  "half.h"


static  BYTE    xlateDitherBrush[4] = {RES_DB_NONE, RES_DB_COARSE, 
				    RES_DB_FINE, RES_DB_LINEART
                                    /* , RES_DB_RANDOM */ }, 
        xlateStretchMode[3] = {PICK_ONE, AND_MODE, OR_MODE};
        //  translates unidrv constants for iBrush and StretchMode
        //  to my internal constants.

int NEAR PASCAL newDIBtoRGBbitmap(
    LPDV    lpdv,     //  PDEVICE or Memory Dest Bitmap.
    WORD    DestX,    //  X and Y coordinates of upper left hand
    WORD    DestY,    //  corner of destination bitmap.
    WORD    DestXE,    WORD DestYE,
    WORD    SrcX,     //  start transfer at this position within the scanline
    WORD    SrcY,     //  lowest valued scanline to be transferred
    WORD    SrcXE,    WORD SrcYE,
    LPSTR   lpDIBits,                // pointer to src DIBitmap Bits
    LPBITMAPINFOHEADER lpDIBhdr,    
                      // pointer to src DIBitmap info Block
    LPDRAWMODE lpdm,
    LPRECT    lpClip,
    LPSTR    lpConvInfo,   //  pass to DIBbrute routine if availible.
    WORD   wRop       //  specify raster op to use.
)
{
    BYTE  huge * hpSrcScanLine,  //  pointer into DIB
          huge * hpStoreSrcScanLine;  //  stores first value of hpSrcScanLine
    short  gamma;               //  spot diameter correction
    LPBYTE  lpDestScanLine,     //  points to first writable byte in the 
            lpStoreDestScanLine;      //  dest bitmap scanline

    HANDLE  hBufOne, hBufTwo;   //  representing memory for the
                                //  several buffers sharing the same
                                //  segment.

    WORD    redOffset,          //  offset to next red dest scanline.
            greenOffset,        //  offset to next color in the same scanline.
            SrcScan,  DestScan, //  current scan line number
            biBitCount,     // num of bits per pixel in SrcDIB
            nPlanes,        // num of color planes in DestDIB.
            destScanOffset, // offset from start of ScanLine where writing
                            // begins.
            srcScanOffset,  //  number of ignored bytes in each src 
                            //  scanline to the left of first SrcByte.
            scansInBlock,   //  tracks number of scanlines remaining
            saveScansInBlock, //  in destination bitmap segment.
            DestLen,        // Number of bytes written to each DestScanLine.
            SrcLen,         // Number of bytes read from each Src ScanLine.
            SrcHeadroom,    //   number of ignored pixels in first SrcByte
            DestHeadroom,   //   number of ignored pixels in first DestByte
            SrcLegroom, DestLegroom,   //  ignored pixels in Last  Src/DestByte.
            aDibWidthBytes, // length of DIB scanline including DWORD padding
            CountTableSiz,  //  number of entries in CountTable may be
            FakeTableSiz,   //  more than SrcXE.
            LineBufSiz,     // Size of our line buffer.
            LineBufcSiz,    // Size of the compressed line buffer.
            SumBufSiz,      // Size of SumBuffer
            StretchBufSiz,  // Size of stretch buffer.
            offsetWriteLineBuf, offsetReadLineBuf,
                            // these hold offsets from LineBuf where
                            // reading and writing should begin.
            iBrush,         //  halftone, random dithering, or standard
            destPlane,      //  how many passes to make, 3 if ColorHalftone
            iteration,      //  one otherwise.
	    i,
	    iDitherBrush;
    BOOL    CompressX,      //  are we scaling down the X axis?
            CompressY,
            bOneToOne,      //  is SrcXE == DestXE ?
            ColorHalftone,  //  is ColorHalftone being used?
            useFineGrid,    //  select coarse or fine halftone mask.
            bInitLineBuf;   // does LineBuffer need initialization?

    RECT    rcDest, rcIntersect, rcClip;

    void    (NEAR  PASCAL  *funcWriteLineBuf)(LPBYTE   lpTgt, LPBYTE   lpSrc,
                                                PCONFIG    pConfig);
    void    (NEAR  PASCAL  *funcReadLineBuf)(LPBYTE   lpTgt, LPBYTE   lpSrc,
                                                PCONFIG    pConfig);
                            // these function pointers allow some
                            // conditionals to be removed from the
                            // for loops.

    LPCONFIG  lpConfig;
    LPBITMAP  lpBmp;    //  we extract this from a PDEVICE  or it is
                        //  explicitly passed in disguised as a PDEVICE.

    //----- ARRAYS  and  BUFFERS: -----//

    LPWORD  lpSumBuf;       // this array of WORDS is only used if 
                            // we are scaling down and either Halftone
                            // or Random mode is selected.  This array
                            // is where we perform the intensity averaging


    LPBYTE  lpCntTblBuf, lpFakeCntTbl, 
                            // pointer to start of buffers allocated
                            // to hold real and fake  CountTable respectively.

            lpHalfTone,     // this array of 64 bytes represents an 8 x 8 grid.
                            // this array is initialized from data stored in 
                            // a Static array.

            lpLineBuf,      // this stores one scanline in a format independent
                            // of both the source DIB and dest RGB bitmap.
                            // the key to compactness and robustness of code.
                            // further simplication results by restricting
                            // all operations on lpLineBuf to act on 
                            // whole bytes of the Src and Dest bitmaps.
                            // lpLineBuf supports two data formats
                            // depending on the format of the Dest bitmap:
                            // 3 bit RGB for 3 color bitmaps   or
                            // 8 bit gray scale for 1 color bitmaps.
            lpWriteLineBuf, // actual value passed to WriteLineBuf()
            lpInReadLineBuf,// begin reading bytes for ReadLineBuf()
            lpLineBufc,     // this buffer is used in compress mode.

            lpStretchBuf,   // this buffer is only used if you are 
                            // scaling down in Y  and scaling up in X
                            // in this case its size is DestXE
                            // size of lpLineBuf is SrcXE.

            lpColorMap,     // used to hold gamma corrected 
                            // 3 bit rgb or grayscale value for
                            // each of 256 DIB colors.
                            // if 24 bit DIB is used, this table will
                            // hold a 8 bit gray to gamma-corrected 
                            // 8 bit gray translation table.

            //  note that all of the above buffers are carved out of
            //  one memory block obtained from one GlobalAlloc call.
            //  This minimizes use of system calls and redundant
            //  loading of the segment registers.  
            //  the above buffers are normally not read from the beginning
            //  pointer referring to the above buffers do not normally point to
            //  the start of the buffer, but to some region within.
            //  This allows the assembly routines to be more general and simple.

            lpSpanBuf;      // this buffer is used to hold one DIB scanline
                            // in the event, the original crosses a segment.
                            // it is not necessary for this buffer to
                            // occupy the same segment as the above buffers.


    //   pre validation code: are the assumptions being violated?
    
    if (lpDIBhdr->biCompression)     // RLE format
        return -1;

    if (!(SrcXE && DestXE && DestYE && SrcYE))
        return(0);

    if(wRop != SRCCOPY_H  &&  wRop != SRCAND_H  &&  wRop != SRCPAINT_H)
        return -1;

    //	can only support SRCCOPY if line art dither is selected

    if(!(lpBmp = fake(lpdv, &DestX, &DestY)))
	return 1;    //  this just means we are in DraftMode or a TextBand

    if (lpdv->iType)	// our own device
	{
	lpClip = OffsetClipRect(lpClip, &rcClip, lpdv->ctl.ptOffset.x, lpdv->ctl.ptOffset.y);

	if (lpClip && IsRectEmpty(lpClip))
	    return(1);	 // see DD Adaptation Guide pg 3-25  2/3 down the page.
			//  the Guide must be out of date.
	}
    else
	{
	lpdv = (LPDV) ((LPBITMAP)lpdv)->bmlpPDevice;
	if (lpdv && lpdv->iType != BM_DEVICE)
	    lpdv = 0;
	}

    if (lpdv)
	{
	iDitherBrush = lpdv->Resolution.iDitherBrush;
	gamma = lpdv->Resolution.sSpotDiameter;
	}
    else
	{
	iDitherBrush = RES_DB_COARSE;
	gamma = 0;
	}

    if (iDitherBrush == RES_DB_LINEART && wRop != SRCCOPY_H)
        return -1;

    //  ensure the Src DIB is as large as implied by SrcExtents.
    if(SrcX + SrcXE > lpDIBhdr->biWidth)
        return(0);
    if(SrcY + SrcYE > lpDIBhdr->biHeight)
        return(0);

    //  adjust ClipRect so it is no larger than dest bitmap.

    if (lpClip)
	{
	if(lpClip->right > lpBmp->bmWidth)
	    lpClip->right = lpBmp->bmWidth;
	if(lpClip->bottom > lpBmp->bmHeight)
	    lpClip->bottom = lpBmp->bmHeight;
	if(lpClip->right - lpClip->left <= 0  ||  lpClip->bottom - lpClip->top <= 0)
	    return(1);	 //  Clipping region does not intersect dest bitmap
	}

#ifdef DIB_BRUTE
    if (lpdv->fMode & PF_DIB_BRUTE)
    	return ((lpdv->fnBrute.lpSetDIBToDev)
		    (lpBmp, DestX, DestY, SrcY, SrcYE,
		lpClip, lpdm, lpDIBits, lpDIBhdr, lpConvInfo));
#endif

    //  are you sure the DIB_BRUTE knows the offsets and fake
    //  and FixDeviceBlock operations have already been performed?

    nPlanes = lpBmp->bmPlanes;

    if (nPlanes != 1 && nPlanes != 3)
        return(-1);

    for (i = 0 ; i < 4 ; i++)
	if(xlateDitherBrush[i] == iDitherBrush)
            break;
    iBrush = i << 4;

    if (i > 3)      //  undefined DitherBrush
        return(-1);

    if(iBrush == FINEGRID)    //  FINEGRID  is just a variant of  HALFTONE
    {
        iBrush = HALFTONE;
        useFineGrid = TRUE;
    }
    else
        useFineGrid = FALSE;


    if(iBrush != STANDARD  &&  nPlanes != 1)
        ColorHalftone = TRUE;
    else
        ColorHalftone = FALSE;

    //------------------ deal with the clipping -----------------
    // compute intersection of Dest rect and clipping rect

    rcDest.left = DestX;
    rcDest.top  = DestY;
    rcDest.right = DestX + DestXE;
    rcDest.bottom = DestY + DestYE;

    // make sure intersection is non empty, and exit if there is no work 
    // to be done

    if (!IntersectRect(&rcIntersect, lpClip, &rcDest))
        return 1;

    // now rcIntersect holds actual area where we are going to
    // output to.  we need to determine the src rectangle which
    // corresponds to this output rectangle.
    // The cooridinate (x=y=0) always refers to portion of (src or dest)
    // bitmap at the smallest memory location.  Remember small values 
    // of SrcY correspond to large values of DestY.

    SrcX += MulDiv(rcIntersect.left - rcDest.left, SrcXE, DestXE);
    SrcY += MulDiv(rcDest.bottom - rcIntersect.bottom, SrcYE, DestYE);
    SrcXE -= MulDiv(rcDest.right + rcIntersect.left 
                - rcDest.left - rcIntersect.right, SrcXE, DestXE);
    SrcYE -= MulDiv(rcDest.bottom + rcIntersect.top
                - rcDest.top - rcIntersect.bottom , SrcYE, DestYE);

    // offset Destination to account for band offset
    // assume entire rcDest  will fit inside Dest bitmap.

    DestXE = rcIntersect.right - rcIntersect.left;
    DestYE = rcIntersect.bottom - rcIntersect.top;
    DestX = rcIntersect.left;
    DestY = rcIntersect.top;

    if (!(SrcXE && DestXE && DestYE && SrcYE))
        return(0);

    biBitCount = lpDIBhdr->biBitCount;
    aDibWidthBytes = (((WORD)lpDIBhdr->biWidth * biBitCount + 
                                31) >> 3) & 0xFFFC;

    CompressX = SrcXE > DestXE ;
    CompressY = SrcYE > DestYE ;

    if(lpBmp->bmSegmentIndex == 0)
    {
        if(SrcXE != DestXE  ||  SrcYE != DestYE)
	    return(-1);  //  cannot stretch or compress small dest bitmaps
    }


    if(!CompressX  &&  DestXE >> 8 >= SrcXE)
        return(-1);   //  Scale Factor too large for one byte.
        
    if(!CompressY  &&  DestYE >> 8 >= SrcYE)
        return(-1);   //  Scale Factor too large for one byte.

    if(CompressX  ||  CompressY)
    {
        WORD  ratioX, ratioY;
        
        ratioX = SrcXE / DestXE + 1;  //  assume worst case and round up.
        ratioY = SrcYE / DestYE + 1;
        if(ratioX * ratioY >= 256)
            return(-1);   //  Scaling Factor is too Small.
                          //  CountTable or SumBuf will overflow.
    }

    //  This block computes pointers to Src and Destination buffers
    //  Taking into account partial bytes in the source and destination.
    {
        WORD    leftMargBits, BitsToEnd;

        leftMargBits = SrcX * biBitCount;
        srcScanOffset = leftMargBits >> 3;
        BitsToEnd = (SrcXE + SrcX) * biBitCount;
        SrcLen = ((BitsToEnd + 7) >> 3) - srcScanOffset;
            //  read this many bytes per SrcScanLine

        destScanOffset = DestX >> 3;
        DestLen = ((DestX + DestXE + 7) >> 3) - destScanOffset;

        if(biBitCount == 1)
        {
            SrcHeadroom = SrcX & 7;
            SrcLegroom = -(SrcX + SrcXE) & 7;
        }
        else if(biBitCount == 4)
        {
            SrcHeadroom = SrcX & 1;
            SrcLegroom = -(SrcX + SrcXE) & 1;
        }
        else
            SrcHeadroom = SrcLegroom = 0;

        /* assumes output is 1bpp, 8 pixels per byte */

        DestHeadroom = DestX & 7;
        DestLegroom = -(DestX + DestXE) & 7;

        if(DestHeadroom > SrcHeadroom)
        {
            offsetReadLineBuf = 0;
            offsetWriteLineBuf = DestHeadroom - SrcHeadroom;
            LineBufSiz = DestHeadroom;
        }
        else
        {
            offsetWriteLineBuf = 0;
            offsetReadLineBuf = SrcHeadroom - DestHeadroom;
            LineBufSiz = SrcHeadroom;
        }

        LineBufSiz += max(SrcLegroom, DestLegroom);
        CountTableSiz = SrcHeadroom + SrcLegroom ;
        LineBufcSiz = DestHeadroom + DestLegroom ;
        bOneToOne = FALSE;   //  clear flag, set it TRUE later if warranted.

        if(CompressX)
        {
            LineBufcSiz  += DestXE;
            StretchBufSiz = 0;
            LineBufSiz += SrcXE;
            FakeTableSiz = 0;
            CountTableSiz += DestXE;
        }
        else if (CompressY)    //  dummy x compression followed by stretching
        {
            LineBufcSiz += SrcXE;
            StretchBufSiz = DestXE + DestHeadroom + DestLegroom;
            LineBufSiz += SrcXE;
            FakeTableSiz = CountTableSiz + SrcXE;
            CountTableSiz += SrcXE;
        }
        else //  no compression of any kind
        {
            LineBufcSiz = 0;
            StretchBufSiz = 0;
            LineBufSiz += DestXE;
            FakeTableSiz = 0;
            if(SrcXE == DestXE)
            {
                bOneToOne = TRUE;     //  has no meaning if CompressY
                CountTableSiz = 0;
            }
            else
                CountTableSiz += SrcXE;
        }
    }

    //  buffer allocation and initializations
    {
        WORD  newsum, ColorMapSiz, HalfToneSiz, sharedBytes, aWord;
        DWORD  totalBytes;
        LPBYTE  lpCountEntry;

        //  determine total amount of memory to allocate


        if(biBitCount == 24)
        {
            if(nPlanes == 1  ||  ColorHalftone)
                ColorMapSiz = 256 * 3;
            else
                ColorMapSiz = 256;
        }
        //  ColorMapTable can be used for gamma correction only
        //  if printing to 3 color output  or  for intensity
        //  correction also if printing to B & W printer.
        //  in this case the gray scale intensity is given
        //  by the sum of one values from each of the three 
        //  intensity arrays: Red[256], Green[256], Blue[256].
        else
            ColorMapSiz = 1 << biBitCount;

        if(iBrush == HALFTONE)
            HalfToneSiz = 64;
	else if(iBrush == LINEART)
            HalfToneSiz = 33*8;  //  33 ditherpatterns each defined by 8 bytes
        else if(iBrush == RANDOM)
            HalfToneSiz = 8;
        else
            HalfToneSiz = 0;
            
        SumBufSiz = ((CompressX  ||  CompressY)  &&  
                iBrush != STANDARD) ?  sizeof(WORD) * LineBufcSiz : 0 ;

        sharedBytes = LineBufSiz + SumBufSiz + 2;  
                        //  two bonus alignment bytes
        sharedBytes = max(StretchBufSiz, sharedBytes);
        //  this memory is shared between LineBuf+SumBuf and StretchBuf

        totalBytes = CountTableSiz + FakeTableSiz + LineBufcSiz +
                    sharedBytes + ColorMapSiz + HalfToneSiz +
                    sizeof(CONFIG);

        if(totalBytes >> 16)
            return(-1);  //  required buffers exceeded one segment
        newsum = totalBytes + SrcLen;

        if(newsum <= totalBytes)
        {
            hBufTwo = GlobalAlloc(GMEM_MOVEABLE, SrcLen);
            if(!hBufTwo)
                return(-1);
            lpSpanBuf = GlobalLock(hBufTwo);
            hBufOne = GlobalAlloc(GMEM_MOVEABLE, totalBytes);
        }
        else
        {
            hBufOne = GlobalAlloc(GMEM_MOVEABLE, newsum);
            hBufTwo = NULL;
        }
        if(!hBufOne)
        {
            if(hBufTwo)
                GlobalFree(hBufTwo);
            return(-1);
        }

//	Taken care of by Fake LinS 9/26/91
//	lpdv->fMode |= PF_ANYGRX_BAND;	 // let Dump code know we have graphics

        lpCntTblBuf = GlobalLock(hBufOne);
        lpFakeCntTbl = lpCntTblBuf + CountTableSiz;
        lpColorMap = lpFakeCntTbl + FakeTableSiz;
        lpHalfTone = lpColorMap + ColorMapSiz;
        lpConfig = (LPCONFIG)(lpHalfTone + HalfToneSiz);
        lpLineBufc = (LPBYTE)lpConfig + sizeof(CONFIG);
        lpStretchBuf = lpLineBufc + LineBufcSiz;
        lpLineBuf = lpStretchBuf;    //  share memory
        aWord = (WORD)lpLineBuf + LineBufSiz + 1 & ~1;
        lpSumBuf = (LPWORD)MAKELONG(aWord, HIWORD(lpLineBuf));
            //  attempt to WORD  align  lpSumBuf

        if(!hBufTwo)
            lpSpanBuf = lpStretchBuf + sharedBytes;

        //  buffer allocation and pointer assignment is complete.
        //  commence buffer initialization.

        for(i = 0, lpCountEntry = lpFakeCntTbl ; i < FakeTableSiz ; i++)
            *lpCountEntry++ = 1;

        //  init  CountTable  with real data. 
        if(CountTableSiz)
        {
            WORD  smallXE, largeXE, prevsX = 0, newX;

            if(CompressX)
            {
                smallXE = DestXE;
                largeXE = SrcXE;
            }
            else
            {
                smallXE = SrcXE;
                largeXE = DestXE;
            }
            for(lpCountEntry = lpCntTblBuf, i = 0 ; i < SrcHeadroom ; i++)
                *lpCountEntry++ = 1;
            for(i = 1 ; i <= smallXE ; i++)
            {
                newX = UMulDiv(i, largeXE, smallXE);
                *lpCountEntry++ = newX - prevsX;
                prevsX = newX;
            }
            for( i = SrcHeadroom + smallXE ; i < CountTableSiz ; i++)
                *lpCountEntry++ = 1;
        }


//	gamma = lpdv->Resolution.sSpotDiameter;

        if(biBitCount == 24)
        {
            if(nPlanes == 1)
                MakeRGBtables(lpColorMap, gamma, 3);
            else  if(ColorHalftone)
                MakeRGBtables(lpColorMap, gamma, 0);
            else
                MakeBWTable(lpColorMap, gamma);
            //  if Color Halftone: Make only RedTable 100%
            //  Green and Blue tables are zeroed.  
        }
        else if (ColorHalftone)
            Build256ColorMap(lpDIBhdr, lpColorMap, gamma, 0);
        else if(nPlanes == 3)
            Build8ColorMap(lpDIBhdr, lpColorMap, gamma);
        else
            Build256ColorMap(lpDIBhdr, lpColorMap, gamma, 3);
        //  for color halftone, build colormap reading only red portion of
        //  color table.  Later read blue, etc.

        if(useFineGrid)
        {
            for(i = 0 ; i < HalfToneSiz ; i++)
		lpHalfTone[i] = gFine8x8[i] + 2;
        }
	else  if(iBrush == LINEART)
        {
            int  j, k = 0;  //  build a 33 x 8  array, from
                        //  HP's 8 x 32  array.

            for(i = 0 ; i < 8 ; i++)
            {
                for(j = 0 ; j < 32 ; j++)   //  for each graylevel
		    lpHalfTone[k++] = gLineArt8x8[j*8 + i] ;
                    
                lpHalfTone[k++] = 0xff;  //  last level is pure white
            }
        }
        else
	    Copy(lpHalfTone, gCoarse8x8, HalfToneSiz);
    }

    //  Complete initialization of remaining Configuration entries.
    {
        WORD  StretchMode;     //  pick_one , and, or

/*      due to omission of StretchMode from lpDrawmode, this
        code is unimplemented.  We assume Pick-One mode always.

        for (i = 0 ; i < 3 ; i++)
           if(xlateStretchMode[i] == lpDrawmode->StretchMode)
                break;
        StretchMode = i;
*/

        StretchMode = 0;

        lpConfig->wRop = wRop;      //  createNPlaneDest uses this

        lpConfig->TransferMode = iBrush;

        //  compiler stores all intermediate results as INTS unless
        //  (cast) otherwise.

        InitMaskBytes(lpConfig, (BYTE)DestHeadroom, (BYTE)DestLegroom);

        //  MaskBytes are used to preserve dest Headroom and Legroom
        //  bits from being overwritten by lpSrc.  Since this transfer
        //  occurs in byte increments only.
        //  MaskBytes[0,2] are used to Mask the first byte.
        //  MaskBytes[1,3] are used to Mask the lat byte in the scanline.
        //  MaskBytes[0,1] are applied to the dest scan before it is
        //  overritten by the src scan (OR'ed and saved to EndBytes)
        //  MaskBytes[2,3] are applied to the dest scan after it
        //  has been written to.  The dest bytes are OR'ed with the
        //  MaskBytes, then AND'ed with the bytes saved in EndBytes.

        if((CompressY || CompressX) && !lpConfig->TransferMode)
            lpConfig->TransferMode |= StretchMode;
        lpConfig->biBitCount = biBitCount;
        lpConfig->nPlanes = (ColorHalftone) ? 1 : nPlanes;
        lpConfig->greenOffset = greenOffset = lpBmp->bmWidthBytes;
        lpConfig->blueOffset = 2 * greenOffset;
        redOffset = nPlanes * lpConfig->greenOffset;
        lpConfig->LineBufSiz = LineBufSiz;
        lpConfig->LineBufcSiz = LineBufcSiz;
        lpConfig->DestXE = DestXE;
        lpConfig->SrcXE = SrcXE;
        lpConfig->DestHeadroom = DestHeadroom;
        lpConfig->DestLegroom = DestLegroom;
        lpConfig->SumBufSiz = SumBufSiz;
        lpConfig->DestLen = DestLen;
        lpConfig->SrcLen = SrcLen;
        lpConfig->Seed = 101L ;
        lpConfig->pColorMap = (PBYTE)lpColorMap;
        lpConfig->pRedMap = (PBYTE)lpColorMap;
        lpConfig->pGreenMap = (PBYTE)lpColorMap + 256;
        lpConfig->pBlueMap = lpConfig->pGreenMap + 256;
        //  RedMap, GreenMap and BlueMap are meaningful if
        //  nPlanes = 1  &&  biBitCount == 24 or if Color Halftone 
        lpConfig->pSumBuf = (PWORD)lpSumBuf;
        lpConfig->pLineBufc = (PBYTE)lpLineBufc;
        lpConfig->pHalfTone = (PBYTE)lpHalfTone;
        bInitLineBuf = ((CompressY || CompressX) && 
               lpConfig->TransferMode) ;  
               //  assumes PICK_ONE is zero.


        funcReadLineBuf = (nPlanes == 1  ||  ColorHalftone) ? 
                    CreateOnePlaneDest : CreateThreePlaneDest ;

        //  establish pointers to buffers

        hpSrcScanLine = (BYTE huge *)lpDIBits + l_mul(aDibWidthBytes, 
                      SrcY + SrcYE - 1) + srcScanOffset;    
        //  hpSrcScanLine  now points to beginning of first scanline
        //  to appear in the Dest Bitmap.

        lpWriteLineBuf = lpLineBuf + offsetWriteLineBuf;


        if(CompressX)
        {
            lpConfig->pCountTable = (PBYTE)lpFakeCntTbl;
            lpConfig->pCountTable2 = (PBYTE)lpCntTblBuf + SrcHeadroom;
            lpConfig->pCountTable3 = NULL;
            lpConfig->CountTableSiz = FakeTableSiz;
            lpConfig->CountTableSiz2 = DestXE;
            lpConfig->InBufCompressSL = lpWriteLineBuf + SrcHeadroom;
            lpInReadLineBuf = lpLineBufc;
            funcWriteLineBuf = CompressScanLine;
        }
        else if (CompressY)    //  dummy x compression followed by stretching
        {
            lpConfig->pCountTable = (PBYTE)lpFakeCntTbl;
            lpConfig->pCountTable2 = (PBYTE)lpFakeCntTbl + SrcHeadroom;
            lpConfig->pCountTable3 = (PBYTE)lpCntTblBuf + SrcHeadroom;
            lpConfig->CountTableSiz = FakeTableSiz;
            lpConfig->CountTableSiz2 = FakeTableSiz - SrcHeadroom
                                            - SrcLegroom;
            lpConfig->CountTableSiz3 = CountTableSiz - SrcHeadroom
                                            - SrcLegroom;
            lpConfig->InBufCompressSL = lpWriteLineBuf + SrcHeadroom;
            lpInReadLineBuf = lpStretchBuf;
            funcWriteLineBuf = CompressScanLine;
        }
        else //  no compression of any kind
        {
            lpConfig->pCountTable  = (PBYTE)lpCntTblBuf;
            lpConfig->pCountTable2 = NULL;
            lpConfig->pCountTable3 = NULL;
            lpConfig->CountTableSiz = CountTableSiz;
            lpInReadLineBuf = lpLineBuf + offsetReadLineBuf;
            if(bOneToOne)
                funcWriteLineBuf = OneToOneScanLine ;
            else
                funcWriteLineBuf = StretchScanLine ;
        }
    }

    //  This block determines the location in the Dest bitmap
    //  where the first SrcScanline will be transferred.
    //  This is the location of scanline DestY.
    if(lpBmp->bmSegmentIndex)
    {
        WORD  offsetBlocks, offsetLines;

        scansInBlock = lpBmp->bmScanSegment;
        offsetBlocks = DestY / scansInBlock;
        offsetLines = DestY % scansInBlock;
        scansInBlock -= offsetLines + 1;   
            //  if we are starting in the middle of a segment, 
            //  there are not a full set of scanlines to process.
            //  the + 1 is because we want valid values
            //  for scansInBlock to be zero based.
        lpDestScanLine = (LPSTR)MAKELONG(destScanOffset + 
                        offsetLines * redOffset, 
                        HIWORD(lpBmp->bmBits) +
                        lpBmp->bmSegmentIndex * offsetBlocks);
    }
    else   //  small dest bitmap
    {
        WORD   offsetLines;

        redOffset = lpBmp->bmWidthBytes;
        lpConfig->greenOffset = greenOffset = lpBmp->bmWidthPlanes;
        lpConfig->blueOffset = 2 * greenOffset;

        offsetLines = DestY ;
        scansInBlock = DestYE;   //  this number is never used to
                                // make a decision
        lpDestScanLine = (LPSTR)MAKELONG(destScanOffset + 
			            LOWORD(lpBmp->bmBits) +
                        offsetLines * redOffset, 
                        HIWORD(lpBmp->bmBits) );
    }

    destPlane = (ColorHalftone) ? 3 : 1 ;

    hpStoreSrcScanLine = hpSrcScanLine;
    lpStoreDestScanLine = lpDestScanLine;
    saveScansInBlock = scansInBlock;

    for(iteration = 0 ; iteration < destPlane ; iteration++)
    {


        if(SrcYE > DestYE)
            goto  LabelCompressY;

        for(SrcScan = DestScan = 0 ; SrcScan < SrcYE ; SrcScan++,  
                                hpSrcScanLine -= aDibWidthBytes)
        {
            LPBYTE  lpSrcByte;  // initially points to first read byte in
            WORD    LastDestScan;   //  clone LineBuf until this scanline is
                                //  reached.

            LastDestScan = UMulDiv(SrcScan + 1, DestYE, SrcYE);

            lpSrcByte = GetSrcScan(hpSrcScanLine, lpSpanBuf, SrcLen, lpdv);
            if(!lpSrcByte)
                goto  LabelCleanUp;  // user must have aborted inside NextSrcScan

            if(bInitLineBuf)
                InitLineBuf(lpConfig);

            funcWriteLineBuf(lpWriteLineBuf, lpSrcByte, 
                                                (PCONFIG)lpConfig);

            if(iBrush == STANDARD)
            {
                LPBYTE  lpEndByte, lpModel = lpDestScanLine;

                funcReadLineBuf(lpDestScanLine, lpInReadLineBuf, 
                                        (PCONFIG)lpConfig);
                //  lpConfig->Endbytes holds endbytes for 1 or 3
                //  rgb scanlines.  Remember to restore them to
                //  scanline at lpModel.

                //  This block of code is used to determine the next Dest Scanline.
                //  a simple increment if it resides in the same segment else
                //  jump to next segment.
                {  
                    if(scansInBlock)
                        lpDestScanLine += redOffset;
                    else
                    {
                        scansInBlock = lpBmp->bmScanSegment;
                        lpDestScanLine = (LPSTR)MAKELONG(destScanOffset, 
                            HIWORD(lpDestScanLine) + lpBmp->bmSegmentIndex);
                    }
                    scansInBlock--;
                }
                DestScan++;

                //  this for loop is executed if one src scanline maps into
                //  more than one destination scanline.  We just clone the
                //  first dest scanline (lpModel)  instead of repeating the
                //  bit stretching.
                for( ; DestScan < LastDestScan ; DestScan++)
                {
                    CloneDestScanline(lpDestScanLine, lpModel, 
                                                lpConfig);

                    //  increment lpDestScanLine same as previous block

                    if(scansInBlock)
                        lpDestScanLine += redOffset;
                    else
                    {
                        scansInBlock = lpBmp->bmScanSegment;
                        lpDestScanLine = (LPSTR)MAKELONG(destScanOffset, 
                            HIWORD(lpDestScanLine) + lpBmp->bmSegmentIndex);
                    }
                    scansInBlock--;
                }
            }
            else
            {
                if(SumBufSiz)
                    NormalizeSumBuf(lpLineBufc, lpSumBuf, LineBufcSiz);

                for( ; DestScan < LastDestScan ; DestScan++)
                {
                    if(iBrush == HALFTONE)
                        lpConfig->pHalfTone = (PBYTE)lpHalfTone + 
                            (((DestY + DestScan) & 7) << 3);
                    else if(iBrush == LINEART)
                        lpConfig->pHalfTone = (PBYTE)lpHalfTone + 
                            (((DestY + DestScan) & 7) * 33);

                    funcReadLineBuf(lpDestScanLine, lpInReadLineBuf, 
                                        (PCONFIG)lpConfig);

                    //  increment lpDestScanLine same as previous block

                    if(scansInBlock)
                        lpDestScanLine += redOffset;
                    else
                    {
                        scansInBlock = lpBmp->bmScanSegment;
                        lpDestScanLine = (LPSTR)MAKELONG(destScanOffset, 
                            HIWORD(lpDestScanLine) + lpBmp->bmSegmentIndex);
                    }
                    scansInBlock--;
                }
            }
        }

        goto  EndofPass;

    LabelCompressY:

        for(SrcScan = DestScan = 0 ; DestScan < DestYE ; DestScan++)
        {
            LPBYTE  lpSrcByte;  // initially points to first read byte in
            WORD    LastSrcScan;    //  combine srcScanLines into LineBuf 
                                    // until this scanline is reached

            LastSrcScan = UMulDiv(DestScan + 1, SrcYE, DestYE);

            if(lpConfig->TransferMode == PICK_ONE)
            {
                lpSrcByte = GetSrcScan(hpSrcScanLine, lpSpanBuf, SrcLen, lpdv);
                if(!lpSrcByte)
                    goto  LabelCleanUp;  
                    // user must have aborted inside NextSrcScan
                CompressScanLine(lpWriteLineBuf, lpSrcByte, 
                                                (PCONFIG)lpConfig);
                //  use lpVCntTbl  maybe real or fake

                hpSrcScanLine -= aDibWidthBytes * (LastSrcScan - SrcScan);
                SrcScan = LastSrcScan;
            }
            else
            {
                InitLineBuf(lpConfig);

                for( ; SrcScan < LastSrcScan ; SrcScan++, 
                                    hpSrcScanLine -= aDibWidthBytes )
                {
                    lpSrcByte = GetSrcScan(hpSrcScanLine, lpSpanBuf, SrcLen, lpdv);
                    if(!lpSrcByte)
                        goto  LabelCleanUp;  
                        // user must have aborted inside NextSrcScan
                    CompressScanLine(lpWriteLineBuf, lpSrcByte, 
                                                (PCONFIG)lpConfig);
                }
                if(SumBufSiz)      //  any grayScale used
                    NormalizeSumBuf(lpLineBufc, lpSumBuf, LineBufcSiz);
            }

            if(iBrush == HALFTONE)
                lpConfig->pHalfTone = (PBYTE)lpHalfTone + 
                            (((DestY + DestScan) & 7) << 3);
	    else if(iBrush == LINEART)
                lpConfig->pHalfTone = (PBYTE)lpHalfTone + 
                    (((DestY + DestScan) & 7) * 33);

            if(StretchBufSiz)
            {
                StretchLineBuf(lpStretchBuf + DestHeadroom, 
                    lpLineBufc + DestHeadroom,
                    lpConfig->pCountTable3, SrcXE); 
            }
            funcReadLineBuf(lpDestScanLine, lpInReadLineBuf, 
                                                (PCONFIG)lpConfig);

            //  move to next dest scanline.

            if(scansInBlock)
                lpDestScanLine += redOffset;
            else
            {
                scansInBlock = lpBmp->bmScanSegment;
                lpDestScanLine = (LPSTR)MAKELONG(destScanOffset, 
                HIWORD(lpDestScanLine) + lpBmp->bmSegmentIndex);
            }
            scansInBlock--;
        }
EndofPass:
        if(ColorHalftone  &&  iteration < 2)
        {
            if(biBitCount == 24)
                MakeRGBtables(lpColorMap, gamma, (BYTE)(iteration + 1));
            else
                Build256ColorMap(lpDIBhdr, lpColorMap, gamma, 
                                            (BYTE)(iteration + 1));

            destScanOffset += greenOffset;
            lpStoreDestScanLine += greenOffset;
            hpSrcScanLine = hpStoreSrcScanLine;
            lpDestScanLine = lpStoreDestScanLine;
            scansInBlock = saveScansInBlock;
            lpConfig->Seed = 101L ;
        }


    }   //  end of one Pass.

LabelCleanUp:
    if(hBufOne)
    {
        GlobalUnlock(hBufOne);
        GlobalFree(hBufOne);
    }
    if(hBufTwo)
    {
        GlobalUnlock(hBufTwo);
        GlobalFree(hBufTwo);
    }
    return(SrcYE);
}
