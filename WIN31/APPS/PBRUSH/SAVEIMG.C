/****************************Module*Header******************************\
* Module Name: saveimg.c                                                *
*                                                                       *
*                                                                       *
*                                                                       *
* Created: 1989                                                         *
*                                                                       *
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
*                                                                       *
* A general description of how the module is used goes here.            *
*                                                                       *
* Additional information such as restrictions, limitations, or special  *
* algorithms used if they are externally visible or effect proper use   *
* of the module.                                                        *
\***********************************************************************/

#include "onlypbr.h"

#undef  NOCOLOR
#undef  NOGDICAPMASKS
#undef  NOKERNEL
#undef  NOMEMMGR
#undef	NOLSTRING
#undef	NOOPENFILE
#undef	NOMB
#undef	NORASTEROPS
#undef	NOLFILEIO

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"

#define BiToByAl(bi,al) (((bi)+(al)*8-1)/((al)*8)*(al))

extern HVBM hWorkVBM;
extern int imagePlanes, imagePixels;
extern HPALETTE hPalette;
extern HDC fileDC;
extern char fileName[];
extern HBITMAP fileBitmap;
extern HWND pbrushWnd[];
extern int fileByteWid;
extern char *fileBuff;
extern BOOL bZoomedOut, imageFlag;

void ChunkyToPlanar(LPSTR lpDIBits, LPSTR lpRedBuf, LPSTR lpGreenBuf, 
                    LPSTR lpBlueBuf, LPSTR lpIntBuf, WORD wScanSize)
{
   int i, j;
   unsigned char m, red, green, blue, intensity, chunky;

   for (i = 0; i < wScanSize; i += 4) {
       red = green = blue = intensity = 0;
       m = 0x80;

       /* decode 8 pixels worth */
       for (j = 0; j < 4; ++j) {
           chunky = *lpDIBits++;

           /* add in appropriate bits from upper nibble */
           if (chunky & 0x80) intensity |= m;
           if (chunky & 0x40) red |= m;
           if (chunky & 0x20) green |= m;
           if (chunky & 0x10) blue |= m;
           m >>= 1;

           /* add in appropriate bits from lower nibble */
           if (chunky & 0x08) intensity |= m;
           if (chunky & 0x04) red |= m;
           if (chunky & 0x02) green |= m;
           if (chunky & 0x01) blue |= m;
           m >>= 1;
       }

       /* copy results to planar buffers */
       *lpRedBuf++ = red;
       *lpGreenBuf++ = green;
       *lpBlueBuf++ = blue;
       *lpIntBuf++ = intensity;
   }
}

BOOL SaveImg(HWND hWnd, int xoff, int yoff, int width, int height, 
             int bytewid, HDC srcDC)
{
   int             i, bpp;
   BOOL            error = TRUE;
   WORD            errmsg;
   DHDR            hdr;
   HCURSOR         oldCsr;
   HBITMAP         hTempBit, hOldBM;
   HDC             parentDC;
   int             t;
   OFSTRUCT        of;
   LPBITMAPINFO    lpDIBinfo;
   LPSTR           lpDIBits;
   BYTE            FAR *lpDst, FAR *lpSrc;
   HANDLE          hDIBinfo, hDIBits;
   WORD            wScanSize;

   oldCsr = SetCursor(LoadCursor(NULL, IDC_WAIT));

   if (!AllocTemp(width, FILEBUFFrows, imagePlanes, imagePixels)) {
       errmsg = IDSNotEnufMem;
       goto error1;
   }

   /* realize palette if there is one */
   if (hPalette) {
       SelectPalette(fileDC, hPalette, 0);
       RealizePalette(fileDC);
   }

   if (imagePlanes == 4)
       bytewid *= 4;

   if ((t = OpenFile(fileName, &of, OF_CREATE | OF_WRITE)) == -1) {
       if(of.nErrCode == 0x04) /* out of handles */
          errmsg = IDSCantCreate;
/* FIX BUG #11299 - EDH - 17 SEP 91 */
       else if(of.nErrCode == 0x05 || of.nErrCode == 0x13) /* file, disk RO */
	   {
          errmsg = IDSReadOnly;
		  MenuCmd(hWnd, FILEsaveas);
		}
/* END FIX - EDH - SEE ALSO SAVEBIT.C */
       else
          errmsg = IDSCantOpen;
       goto error2;
   }

   hTempBit = CreateBitmap(1, 1, 1, 1, NULL);
   if (!hTempBit) {
       errmsg = IDSNotEnufMem;
       goto error2;
   }

   /* allocate DIB header */
   bpp = imagePlanes * imagePixels;
   if (bpp == 3)
       bpp = 4;
   hDIBinfo = GlobalAlloc(GHND, sizeof(BITMAPINFOHEADER) 
                                + (1L << bpp) * sizeof(RGBQUAD));
   if (!hDIBinfo) {
       errmsg = IDSNotEnufMem;
       goto error2a;
   }
   lpDIBinfo = (LPBITMAPINFO) GlobalLock(hDIBinfo);

   /* allocate memory for DIBits buffer (note: this is REALLY only needed
   ** for 4 plane images (so they can be converted to planar format) but
   ** it is easier to code if the buffer is always used.  Next rev: do it
   ** right.
   */
   wScanSize = BiToByAl(width * bpp, 4);
   hDIBits = GlobalAlloc(GHND, (DWORD) wScanSize);
   if (!hDIBits) {
       errmsg = IDSNotEnufMem;
       goto error2b;
   }
   lpDIBits = GlobalLock(hDIBits);    

   /* make DIB header */
   lpDIBinfo->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
   lpDIBinfo->bmiHeader.biWidth = width;
   lpDIBinfo->bmiHeader.biHeight = 1;
   lpDIBinfo->bmiHeader.biPlanes = 1;
   lpDIBinfo->bmiHeader.biBitCount = bpp;
   lpDIBinfo->bmiHeader.biSizeImage = 0;
   lpDIBinfo->bmiHeader.biCompression = 0;
   lpDIBinfo->bmiHeader.biXPelsPerMeter = 0;
   lpDIBinfo->bmiHeader.biYPelsPerMeter = 0;
   lpDIBinfo->bmiHeader.biClrUsed = 0;
   lpDIBinfo->bmiHeader.biClrImportant = 0;

   /* Get color table */
   hOldBM = SelectObject(fileDC, hTempBit);
   GetDIBits(fileDC, fileBitmap, 0, 1, NULL, lpDIBinfo, DIB_RGB_COLORS);
   if (hOldBM)
       SelectObject(fileDC, hOldBM);

   /* fill in image header */
   hdr.manuf = 10;
   hdr.hard = (char)((hPalette ||
         (GetDeviceCaps(fileDC, RASTERCAPS) & RC_PALETTE)) ? 5 : 3);
   hdr.encod = 1;
   parentDC = GetDisplayDC(pbrushWnd[PARENTid]);
   hdr.bitpx = (char) ((bpp == 4) ? 1 : bpp);
   hdr.x1 = hdr.y1 = 0;
   hdr.x2 = width - 1;
   hdr.y2 = height - 1;
   hdr.hRes = GetDeviceCaps(parentDC, HORZRES);
   hdr.vRes = GetDeviceCaps(parentDC, VERTRES);
   ReleaseDC(pbrushWnd[PARENTid], parentDC);
   hdr.vMode = 0;

   if (bpp == 4) {
       hdr.nPlanes = (char) 4;
       hdr.bplin = fileByteWid / 4;
   } else {
       hdr.nPlanes = (char) 1;
       hdr.bplin = fileByteWid;
   }

   /* If there are at most 16 colors place them in header */
   if (hdr.hard == 5 && hdr.bitpx < 8) {
       lpDst = hdr.clrma;
       lpSrc = (BYTE FAR *) lpDIBinfo->bmiColors;
       for (i = (1 << bpp); i; --i) {
           *lpDst++ = lpSrc[2];    /* swap RED and BLUE components */
           *lpDst++ = lpSrc[1];
           *lpDst++ = lpSrc[0];    /* swap RED and BLUE components */
           lpSrc += 4;
       }
   }

   if (_lwrite(t, (LPSTR) &hdr, sizeof(DHDR)) != sizeof(DHDR)) {
       errmsg = IDSHdrSave;
       goto error3;
   }

   for (i = yoff; i < (height + yoff); ++i) {
       if (srcDC)
           BitBlt(fileDC, 0, 0, width, 1, srcDC, xoff, i, SRCCOPY);
       else
           VBitBlt(fileDC, 0, 0, width, 1, hWorkVBM, xoff, i, SRCCOPY);

       hOldBM = SelectObject(fileDC, hTempBit);
       GetDIBits(fileDC, fileBitmap, 0, 1, lpDIBits, lpDIBinfo, 
                 DIB_PAL_COLORS);
       if (hOldBM)
           SelectObject(fileDC, hOldBM);

       /* if saving 4 plane file convert buffer to planar format first */
       /* if hdr.hard==5 (if there is a palette) then we have palette
          entries, and the RED and BLUE planes should NOT be switched */
       if (hdr.nPlanes == 4) 
           ChunkyToPlanar(lpDIBits,
                 fileBuff + (hdr.hard==5 ? 0 : 2) * hdr.bplin, 
                 fileBuff + hdr.bplin,
                 fileBuff + (hdr.hard==5 ? 2 : 0) * hdr.bplin, 
                 fileBuff + 3 * hdr.bplin,
                 wScanSize);
       else
           RepeatMove(fileBuff, lpDIBits, wScanSize);

       if (!PackBuff(fileBuff, 0, bytewid, t)) {
           errmsg = IDSUnableSave;
           goto error3;
       }
   }

   /* if we are writing 256 color PCX image write palette */
   if (hdr.hard == 5 && hdr.bitpx == 8) {
       /* convert palette to RGB triple form */
       hOldBM = SelectObject(fileDC, hTempBit);
       GetDIBits(fileDC, fileBitmap, 0, 1, NULL, lpDIBinfo, DIB_RGB_COLORS);
       if (hOldBM)
           SelectObject(fileDC, hOldBM);
       lpSrc = (BYTE FAR *) (lpDIBinfo->bmiColors + 255);
       lpDst = lpSrc + 3;
       while (lpSrc >= (BYTE FAR *) lpDIBinfo->bmiColors) {
           lpDst[0] = lpSrc[0]; /* blue component */
           i = lpSrc[1];        /* save green component */
           lpDst[-2] = lpSrc[2];   /* red component */
           lpDst[-1] = (BYTE) i;   /* green component */
           lpSrc -= 4;
           lpDst -= 3;
       }

       /* hack: place ID byte (12) in first byte before palette */
       *lpDst = 12;

       /* write out ID byte and palette */
       if (_lwrite(t, lpDst, 769) != 769) {
           errmsg = IDSUnableSave;
           goto error3;
       }
   }

   error = FALSE;

error3:
   GlobalUnlock(hDIBits);
   GlobalFree(hDIBits);

   _lclose(t);
   if (error)
       DeleteFile(fileName);

error2b:
   GlobalUnlock(hDIBinfo);
   GlobalFree(hDIBinfo);

error2a:
   DeleteObject(hTempBit);

error2:
   FreeTemp();

error1:
   SetCursor(oldCsr);
   if (error)
       SimpleMessage(errmsg, fileName, MB_OK | MB_ICONEXCLAMATION);
   if (!error && !bZoomedOut && !srcDC) {
       imageFlag = FALSE;
       SetTitle(fileName);
       return TRUE;
   } else 
       return !error;
}
