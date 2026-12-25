#define PRINTDRIVER
#include "print.h"
#include "gdidefs.inc"

// Dummy declarations for mini-drivers.  This eliminates the
// need to access header files from the genlib directory.
// Actual definition for LPDV is in ..\genlib\device.h.
// Actual definition for LPDM is in drivinit.h and ..\genlib\resource.h
// - Lin Shaw 10/15/90.
// Added AdvancedSetupDialog
//
// - ZhanW 08/26/91
// rename BitBlt, ExtTextOut, and GetCharWidth to avoid conflict with
// the identically named API calls. GDI calls the device driver via
// the ordinal numbers.

// This structure is exposed to the mini driver Dump callback function.
typedef struct
    {
    short iType;
    short oBruteHdr;
    HANDLE  hMd;
    LPSTR   lpMd;
    } PDEVICE, FAR * LPDV;

typedef     LPSTR   LPDM;

#include "unidrv.h"

// private data for DUMP callback.
typedef struct
    {
    short   h;
    short   v;
    } DENSITY, FAR * LPDENSITY;

//-----------------------------------------------------------------------------
// global module name
//-----------------------------------------------------------------------------
char *rgchModuleName = "ESCP2";

void NEAR PASCAL BlockOut(LPDV, WORD, LPSTR, LPSTR, short, BOOL);

short FAR PASCAL fnDump(LPDV, LPPOINT, WORD);

// the following helper routines are defined in "dumputil.asm".
void	FAR  PASCAL Invert(LPBYTE, WORD);
LPBYTE	FAR  PASCAL GetNextSegment(LPBYTE, WORD);
WORD	FAR  PASCAL TIFF_Comp(LPBYTE, LPBYTE, WORD);
// Note: this compression is identical to that used on HP LaserJet IIP.
VOID	FAR  PASCAL Copy(LPSTR, LPSTR, WORD);
VOID	FAR  PASCAL bmTranspose(LPSTR, LPSTR, short, short);
BOOL	FAR  PASCAL IsHorizBandWhite(LPBYTE, WORD);
BOOL	FAR  PASCAL IsVertBandWhite(LPBYTE, WORD, WORD, WORD, WORD, WORD, WORD);


short FAR PASCAL Enable(lpdv, style, lpModel, lpPort, lpStuff)
LPDV	lpdv;
short	style;
LPSTR	lpModel;
LPSTR	lpPort;
LPDM	lpStuff;
{
    CUSTOMDATA	cd;
    short result;
    static  short   h, v;

    cd.cbSize = sizeof(CUSTOMDATA);
    cd.hMd = GetModuleHandle((LPSTR)rgchModuleName);
    // output raster graphics in portrait and landscape orientation.
    cd.fnOEMDump = fnDump;
    if (!(result = GlEnable(lpdv, style, lpModel, lpPort, lpStuff, &cd)))
	goto exit;
    if (style & 0x0001)
	{
	// inquire GDIINFO
	h = 3600 / ((LPGDIINFO)lpdv)->dpLogPixelsX;
	v = 3600 / ((LPGDIINFO)lpdv)->dpLogPixelsY;
	}
    else
	{
	// Assume that PDEVICE is built immediately after the corresponding
	// InquireInfo call for GDIINFO.
	if (!(lpdv->hMd = GlobalAlloc(GHND, sizeof(DENSITY))))
	    return 0;
	lpdv->lpMd = GlobalLock(lpdv->hMd);
	((LPDENSITY)lpdv->lpMd)->h = h;
	((LPDENSITY)lpdv->lpMd)->v = v;
	}
exit:
    return result;
}

short far PASCAL Disable(lpdv)
LPDV lpdv;
{
    if (lpdv->hMd)
	{
	GlobalUnlock(lpdv->hMd);
	GlobalFree(lpdv->hMd);
	}
    return GlDisable(lpdv);
}

// Dump call-back function for Epson ESC/P 2 family printers.
// This mini driver is a graphics-only driver. There is no device fonts.
//
// For the purpose of demonstrating how to interface with UniDrv, we make
// several assumptions to simplify the situations:
//  (1) the graphics is black-and-white;
//	If printing in color, then: bmPlanes = 3, bmPixels = 1;
//	and the bitmap is in the standard RGB format. Note that even
//	if the whole bitmap can fit into one 64KB segment, the R/G/B
//	scanlines are still interlaced due to a trick done in UniDrv.
//	This simplifies the dump code quite a bit.
//  (2) the number of raster lines in a block (or band) is always 24;
//

//--------------------------*BlockOut*---------------------------------------
// Action: send a block (or band) of data to printer. Use compression.
//
//---------------------------------------------------------------------------

void NEAR PASCAL BlockOut(lpdv, nWidthDots, lpBuf, lpCompBuf, len, bPgBk)
LPDV	lpdv;
WORD	nWidthDots;
LPSTR	lpBuf, lpCompBuf;
short	len;		// # of data bytes in the output buffer
BOOL  bPgBk;
{
    // figure out the parameters in ESC. sequence based on
    // "h" and "v" saved in "lpdv->lpMd", and "nWidthDots".

    WriteSpoolBuf(lpdv, (LPSTR)"\x1B.\x01", 3);
    WriteSpoolBuf(lpdv, (LPSTR)&((LPDENSITY)lpdv->lpMd)->v, 1);
    WriteSpoolBuf(lpdv, (LPSTR)&((LPDENSITY)lpdv->lpMd)->h, 1);
    // always print 24 rows at a time.
    WriteSpoolBuf(lpdv, "\x18", 1);

    // define the dot count in a raster row.
    WriteSpoolBuf(lpdv, (LPSTR)&nWidthDots, 2);

    // invert so that '0' represents white, and '1' for black.
    Invert(lpBuf, len);

    // perform the compression. It's identical to the TIFF compression
    // used on HP LaserJet IIP printer.
    len = TIFF_Comp((LPBYTE)lpBuf, (LPBYTE)lpCompBuf, (WORD)len);

    WriteSpoolBuf(lpdv, lpCompBuf, len);

    // send <CR> and <LF> to end the graphics band if not end of pg,
    // else send <CR> and <FF>

    if (bPgBk)
        WriteSpoolBuf(lpdv, "\x0D\x0C", 2);
    else
        WriteSpoolBuf(lpdv, "\x0D\x0A", 2);
}

short FAR PASCAL fnDump(lpdv, lpptCursor, fMode)
LPDV	lpdv;
LPPOINT lpptCursor;  // in master units, relative to the cursor origin.
WORD	fMode;
{
    short   result = 1;
    short   iScan;
    LPBITMAP	lpbmHdr;
    short   WidthBytes, BandWidth, BandHeight;
    LPSTR   lpBmpBits;
    WORD    wScanlinesPerSeg;
    WORD    wNextSeg;
    WORD    wSegmentInc;
    short   blockLen;
    HANDLE  hCompBuf;
    LPSTR   lpCompBuf;
    BOOL    fHuge;

    // The initialization commands have been distributed among StartDoc,
    // paper size selection, paper source selection, and resolution
    // selection escapes. They are in the same order as specified on
    // pp.4-21 of ESC/P2 Technical Documentation (Revision A, 1991).
    // What we need to worry here are: (1) send graphics data via ESC.
    // (2) send <CR> and <LF> at the end of the graphics band (block).

    lpbmHdr = (LPBITMAP)((LPSTR)lpdv + lpdv->oBruteHdr);

    fHuge = lpbmHdr->bmSegmentIndex > 0;
    lpBmpBits = lpbmHdr->bmBits;
    WidthBytes = lpbmHdr->bmWidthBytes;
    BandHeight = lpbmHdr->bmHeight;
    wScanlinesPerSeg = lpbmHdr->bmScanSegment;
    wSegmentInc = lpbmHdr->bmSegmentIndex;

    // compute the block length and allocate the compression buffer.
    blockLen = fMode & CB_LANDSCAPE ? BandHeight * 3 : WidthBytes * 24;
    if (!(hCompBuf = GlobalAlloc(GMEM_MOVEABLE, (DWORD)blockLen)))
	return 0;
    lpCompBuf = GlobalLock(hCompBuf);

    if (!(fMode & CB_LANDSCAPE))
	{
	// portrait orientation.
	BandWidth = WidthBytes << 3;

	if (fHuge)
	    wNextSeg = wScanlinesPerSeg;
	else
	    wNextSeg = BandHeight;

	for (iScan = 0; iScan < BandHeight; iScan += 24)
	    {
	    if (iScan == wNextSeg)
		{
		// cross the segment boundary
		lpBmpBits = GetNextSegment(lpBmpBits,wSegmentInc);
		wNextSeg += wScanlinesPerSeg;
		}
	    else if (iScan > 0)
		// in the middle of a segment
		lpBmpBits += blockLen;

	    if (IsHorizBandWhite(lpBmpBits, blockLen))
           {
           if (BandHeight - iScan >= 24)
               // use <LF> to skip this white band
               WriteSpoolBuf(lpdv, "\x0A", 1);
           else
               // at EOP, use <FF> to skip this white band
               // and advance to next page
               WriteSpoolBuf(lpdv, "\x0C", 1);
           }
	    else
		// There is no need to transpose because the printer
		// expects the data in the same format as in the bitmap buffer.
		BlockOut(lpdv, BandWidth, lpBmpBits, lpCompBuf, blockLen, BandHeight - iScan < 24);

	    }	// end for iScan
	}   // end for portrait
    else
	{
	HANDLE	hBuf, hTransBuf;
	LPSTR	lpBuf, lpDst, lpSrc, lpTransBuf;
	short	y, n, HeightBytes;

	// allocate the buffer for one band of graphics data.
	if (!(hBuf = GlobalAlloc(GMEM_MOVEABLE, blockLen)))
	    {
	    result = 0;
	    goto exit;
	    }
	lpBuf = GlobalLock(hBuf);
	// allocate the working buffer for transposing the bitmap image.
	if (!(hTransBuf = GlobalAlloc(GMEM_MOVEABLE, blockLen)))
	    {
	    result = 0;
	    goto exit_landscape;
	    }
	lpTransBuf = GlobalLock(hTransBuf);

	// landscape orientation. Graphics rotated 270 degrees.
	BandWidth = lpbmHdr->bmWidth;
	HeightBytes = BandHeight / 8;

	// process one band (24 raster rows) in each loop.
	for (y = 0; y < BandWidth; y += 24)
	    {
	    if (IsVertBandWhite(lpBmpBits, y/8, 3, WidthBytes, BandHeight,
				wScanlinesPerSeg, wSegmentInc))
		{
      if (BandWidth - y >= 24)
          // use <LF> to skip this white band
          WriteSpoolBuf(lpdv, "\x0A", 1);
      else
          // at EOP, use <FF> to skip this white band
          // and advance to next page
          WriteSpoolBuf(lpdv, "\x0C", 1);

		// process next band.
		continue;
		}
	    // move to the back of the buffer
	    lpDst = lpBuf + blockLen;
	    lpSrc = lpBmpBits + y/8;

	    if (fHuge)
		wNextSeg = wScanlinesPerSeg;
	    else
		wNextSeg = BandHeight;

	    for (iScan = 0;;)
		{
		// copy 3 bytes, i.e. 24 raster rows (one column) at a time.
		lpDst -= 3;
		Copy(lpDst, lpSrc, 3);

		if ((++iScan) >= BandHeight)
		    break;

		if (iScan == wNextSeg)
		    {
		    lpSrc = GetNextSegment(lpSrc, wSegmentInc) + y / 8;
		    wNextSeg += wScanlinesPerSeg;
		    }
		else
		    lpSrc += WidthBytes;
		}

	    // now transpose the content of "lpBuf" to match the printer's
	    // graphics data format:
	    // row1:	BYTE1 BYTE2 BYTE3 ....	    (n bytes per row)
	    // row2:	BYTE[n+1] ...
	    for (n = 0; n < HeightBytes; n++)
		bmTranspose(lpBuf + n * 24, lpTransBuf + n, 3, HeightBytes - 1);

	    BlockOut(lpdv, BandHeight, lpTransBuf, lpCompBuf, blockLen, BandWidth - y < 24);

	    } // end for y

	GlobalUnlock(hTransBuf);
	GlobalFree(hTransBuf);
exit_landscape:
	GlobalUnlock(hBuf);
	GlobalFree(hBuf);
	} // end landscape case

    // update the current cursor position. X doesn't change.
    // convert into master units, which is 360dpi.
    lpptCursor->y += (fMode & CB_LANDSCAPE ? lpbmHdr->bmWidth :
					     lpbmHdr->bmHeight)
		     * (((LPDENSITY)lpdv->lpMd)->v / 10);

exit:
    GlobalUnlock(hCompBuf);
    GlobalFree(hCompBuf);
    return result;
}

