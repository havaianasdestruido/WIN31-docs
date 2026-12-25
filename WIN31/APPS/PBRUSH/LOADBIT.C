/****************************Module*Header******************************\
* Module Name: loadbit.c                                                *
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

#define    NOVIRTUALKEYCODES
#define    NOKANJI
#define    NOWH
#define    NOCOMM
#define    NOSOUND
#define    NOSCROLL
#define    NOICONS
#include <windows.h>
#include "pbrush.h"

#define    DIBID       0x4D42
#define    MAXREAD     (60L * 1024L)

extern HVBM hWorkVBM, hImageVBM;
extern int DlgCaptionNo;
extern int pickWid, pickHgt, defaultWid, defaultHgt;
extern HWND pbrushWnd[];
extern HPALETTE hPalette;
extern int imagePlanes, imagePixels;
extern HDC pickDC;
extern WORD wFileType;
extern BOOL imageFlag;
extern char filePath[];
DWORD PASCAL lread (int hFile, void FAR *pBuffer, DWORD dwBytes);

LoadBitmapFile(HWND hWnd, LPSTR lpFilename, LPBITMAPINFO lpInfoHeader)
{
   BITMAPFILEHEADER    hdr;
   BITMAPINFO          hdrInfo;
   O_BITMAPINFO        O_hdrInfo;
   LPBITMAPINFO        lpDIBinfo;
   OFSTRUCT            of;
   int                 fh;
   BOOL                error = TRUE;
   int                 wplanes, wbitpx, i;
   HANDLE              hDIBbits = NULL, hDIBinfo = NULL;
   HDC                 hdc = NULL, parentdc = NULL;
   LPSTR               lpDIBbits = NULL;
   HBITMAP             hbitmap = NULL, htempbit = NULL;
   DWORD               dwSize, dwHdrSize, dwRGBsize, dwNumColors;
   HCURSOR             oldCsr;
   int                 alloc;
   WORD                errmsg, wSize, wUsage;
   HPALETTE            hNewPal = NULL;
   LONG		       lCurPos;
   int                 ht, MaxHeight;
   int                 height;
    
   if ((fh = OpenFile(lpFilename, &of, OF_READ | OF_SHARE_DENY_WRITE)) == -1) {
       errmsg = IDSCantOpen;
       goto error1;
   }

   if (_lread(fh, (LPSTR) &hdr, sizeof(BITMAPFILEHEADER)) 
           != sizeof(BITMAPFILEHEADER)) {
       errmsg = IDSUnableHdr;
       goto error2;
   }

   lCurPos = _llseek(fh, 0L, 1);

   /* read in size field to determine if we are reading old or new DIB */
   if (_lread(fh, (LPSTR) &dwHdrSize, sizeof(DWORD)) != sizeof(DWORD)) {
       errmsg = IDSUnableHdr;
       goto error2;
   }

   _llseek(fh, lCurPos, 0);

   /* call the appropriate routine to fill in the header */
   switch (LOWORD(dwHdrSize)) {
       case sizeof(BITMAPINFOHEADER):
           wSize = sizeof(BITMAPINFOHEADER);
           if (_lread(fh, (LPSTR) &hdrInfo, wSize) != wSize) {
               errmsg = IDSUnableHdr;
               goto error2;
           }
           dwRGBsize = sizeof(RGBQUAD);
           break;

       case sizeof(O_BITMAPCOREHEADER):
           wSize = sizeof(O_BITMAPCOREHEADER);
           if (_lread(fh, (LPSTR) &O_hdrInfo, wSize) != wSize) {
               errmsg = IDSUnableHdr;
               goto error2;
           }

           /* fill in new bitmap header fields by hand... */
           hdrInfo.bmiHeader.biSize          = sizeof(BITMAPINFOHEADER);
           hdrInfo.bmiHeader.biWidth         = O_hdrInfo.bmciHeader.bcWidth;
           hdrInfo.bmiHeader.biHeight        = O_hdrInfo.bmciHeader.bcHeight;
           hdrInfo.bmiHeader.biPlanes        = O_hdrInfo.bmciHeader.bcPlanes;
           hdrInfo.bmiHeader.biBitCount      = O_hdrInfo.bmciHeader.bcBitCount;
           hdrInfo.bmiHeader.biCompression   = 0;
           hdrInfo.bmiHeader.biSizeImage     = 0;
           hdrInfo.bmiHeader.biXPelsPerMeter = 0;
           hdrInfo.bmiHeader.biYPelsPerMeter = 0;
           hdrInfo.bmiHeader.biClrUsed       = 0;
           hdrInfo.bmiHeader.biClrImportant  = 0;

           dwRGBsize = sizeof(RGBTRIPLE);
           break;

       default:
           errmsg = IDSUnableHdr;
           goto error2;
   }

   if (hdrInfo.bmiHeader.biPlanes != 1 || hdr.bfType != DIBID) {
       errmsg = IDSUnableHdr;
       goto error2;
   }

   if (hdrInfo.bmiHeader.biCompression) {
       errmsg = IDSUnknownFmt;

       goto error2;
   }

   if (DlgCaptionNo == PASTEFROM) {
      pickWid = LOWORD(hdrInfo.bmiHeader.biWidth);
      pickHgt = LOWORD(hdrInfo.bmiHeader.biHeight);
   }

   /* if lpInfoHeader != NULL then we are just supposed to read header */
   if (lpInfoHeader) {
      *lpInfoHeader = hdrInfo;
      _lclose(fh);
      return 0;
   }

   if (!(dwNumColors = hdrInfo.bmiHeader.biClrUsed))
      if (hdrInfo.bmiHeader.biBitCount != 24)
         dwNumColors = (1L << hdrInfo.bmiHeader.biBitCount);

   if (!(parentdc = GetDisplayDC(hWnd))) {
       errmsg = IDSCantAlloc;
       goto error2;
   }

   if (hdrInfo.bmiHeader.biBitCount != 1) {
       wplanes = GetDeviceCaps(parentdc, PLANES);
       wbitpx = GetDeviceCaps(parentdc, BITSPIXEL);
   } else {
       wplanes = 1;
       wbitpx = 1;
   }

   oldCsr = SetCursor(LoadCursor(NULL, IDC_WAIT));

   if (DlgCaptionNo == PASTEFROM) {
       if (!(alloc = AlocPick(parentdc))) {
           errmsg = IDSCantAlloc;
           goto error3;
       }
   } else if (errmsg = AllocImg(LOWORD(hdrInfo.bmiHeader.biWidth),
                        LOWORD(hdrInfo.bmiHeader.biHeight),
                        wplanes, wbitpx, FALSE))
       goto error3;

   dwSize = sizeof(BITMAPINFOHEADER) 
          + (dwNumColors ? dwNumColors : 1) * sizeof(RGBQUAD);

   if (!(hDIBinfo = GlobalAlloc(GMEM_MOVEABLE, dwSize))) {
       errmsg = IDSCantAlloc;
       goto error3;
   }

   if (!(lpDIBinfo = (LPBITMAPINFO) GlobalLock(hDIBinfo))) {
       errmsg = IDSCantAlloc;
       goto error4;
   }

   /* copy header into allocated memory */
   *lpDIBinfo = hdrInfo;

   /* read in the palette if not 24 bits */
   if (dwNumColors) {
       wSize = LOWORD(dwRGBsize * dwNumColors);
       if (_lread(fh, (LPSTR) lpDIBinfo->bmiColors, wSize) != wSize) {
           errmsg = IDSUnablePalette;
           goto error5;
       }

       if (dwRGBsize == sizeof(RGBTRIPLE))
           TripleToQuad(lpDIBinfo, FALSE);
   }

   hNewPal = MakeImagePalette(hPalette, hDIBinfo, &wUsage);
   if (hNewPal && hNewPal != hPalette) {
       hdc = GetVCacheDC(hWorkVBM);
       SelectPalette(hdc, hNewPal, 0);
       RealizePalette(hdc);
       hdc = GetVCacheDC(hImageVBM);
       SelectPalette(hdc, hNewPal, 0);
       RealizePalette(hdc);

       hPalette = hNewPal;
   }

   hdc = CreateCompatibleDC((DlgCaptionNo == PASTEFROM) ? pickDC : parentdc);
   ReleaseDC(hWnd, parentdc);
   parentdc = NULL;

   if (!hdc) {
       errmsg = IDSNoMemAvail;
       goto error7;
   }

   wSize = ((LOWORD(hdrInfo.bmiHeader.biWidth) 
               * hdrInfo.bmiHeader.biBitCount + 31) & 0xffe0) >> 3;

   height = hdrInfo.bmiHeader.biHeight;
   /* if the block allocated is > 64K several parts of the code doesn't seem
    * to work. Restrict the height to such a value where the block is <= 64K */
   MaxHeight = ((DWORD) 0xFFFF)/wSize;

   for (ht = min(MaxHeight, height), hbitmap = NULL; ht && !hbitmap; ) {
      if (!(hDIBbits = GlobalAlloc(GMEM_MOVEABLE, (DWORD)wSize * (DWORD)ht))
       || !(hbitmap = CreateBitmap(LOWORD(hdrInfo.bmiHeader.biWidth), ht,
                                   (BYTE) imagePlanes, (BYTE) imagePixels,
                                   NULL))) {
        if (hDIBbits)
            GlobalFree(hDIBbits);
        ht = ht >> 1;
      }
   }
   if (!ht) {
       errmsg = IDSNoMemAvail;
       goto error7;
   }

   if (!(lpDIBbits = GlobalLock(hDIBbits))) {
       errmsg = IDSNoMemAvail;
       goto error7;
   }

   if(!(htempbit = SelectObject(hdc, hbitmap))) {
      errmsg = IDSNoMemAvail;
      goto error7;
   }

   if (hPalette) {
      SelectPalette(hdc, hPalette, FALSE);
      RealizePalette(hdc);
   }

   lpDIBinfo->bmiHeader.biHeight = ht;
   if (_llseek(fh, hdr.bfOffBits, 0) == -1) {
       errmsg = IDSBadData;
       goto error7;
   }

   error = FALSE;
   for (i = height; i; i -= ht) {
       if (i < ht)
            lpDIBinfo->bmiHeader.biHeight = ht = i;

       if (lread(fh, lpDIBbits, (DWORD)wSize * (DWORD)ht) != (DWORD)wSize * (DWORD)ht) {
           errmsg = IDSBadData;
           error = TRUE;
           break;
       }

       if(!SetDIBits(hdc, hbitmap, 0, ht, lpDIBbits, lpDIBinfo, wUsage)) {
           errmsg = IDSNoMemAvail;
           error = TRUE;
           break;
       }

       if (DlgCaptionNo != PASTEFROM) 
           VBitBlt(hWorkVBM, 0, i - ht, (WORD) hdrInfo.bmiHeader.biWidth, ht,
                   hdc, 0, 0, SRCCOPY);
       else
           BitBlt(pickDC, 0, i - ht, (WORD) hdrInfo.bmiHeader.biWidth, ht,
                  hdc, 0, 0, SRCCOPY);
   }

   if (DlgCaptionNo != PASTEFROM) {
       VBitBlt(hImageVBM, 0, 0, LOWORD(hdrInfo.bmiHeader.biWidth), 
               LOWORD(hdrInfo.bmiHeader.biHeight),
               hWorkVBM, 0, 0, SRCCOPY);

       wFileType = GetImageFileType(hdrInfo.bmiHeader.biBitCount);

       if (error)
           ClearImg();
   }
   imageFlag = FALSE;

   if (!error) 
       getcwd(filePath, PATHlen); 

error7:

    if (hdc) {
        if (htempbit)
            SelectObject(hdc, htempbit);

        DeleteDC(hdc);
    }

    if (hbitmap)
        DeleteObject(hbitmap);

    if (lpDIBbits)
        GlobalUnlock(hDIBbits);

    if (hDIBbits)
        GlobalFree(hDIBbits);

error5:
    if (lpDIBinfo)
        GlobalUnlock(hDIBinfo);

error4:
    if (hDIBinfo)
        GlobalFree(hDIBinfo);

error3:
    if (error && DlgCaptionNo == PASTEFROM)
        FreePick();

    if (parentdc)
        ReleaseDC(hWnd, parentdc);

    SetCursor(oldCsr);

error2:
    _lclose(fh);

error1:
    return error ? errmsg : 0;
}

/* lread() - _lread that will handle > 64k reads.
 *
 * Note:    This function must be declared PASCAL so that it won't
 *          conflict with the _lread() function.
 */
DWORD PASCAL lread(int hFile, void FAR *pBuffer, DWORD dwBytes) {
BYTE    huge *hpBuffer = pBuffer;
DWORD   dwByteCount = dwBytes;

    while (dwByteCount > MAXREAD) {
	if (_lread(hFile, hpBuffer, (WORD)MAXREAD) != MAXREAD)
            return 0;

        dwByteCount -= MAXREAD;
        hpBuffer += MAXREAD;
    }
    if ((DWORD)_lread(hFile, hpBuffer, (WORD)dwByteCount) != dwByteCount)
        return 0;

    return dwBytes;
}
