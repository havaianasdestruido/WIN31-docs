#include "onlypbr.h"
#undef NOATOM
#undef NOKERNEL
#undef NOMEMMGR
#undef NORASTEROPS
#undef NOMENUS

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"
#include "pbserver.h"

extern BOOL inMagnify;
extern DWORD *rgbColor;
extern HWND pbrushWnd[];
extern int (*DrawProc)();
extern int imageWid, imageHgt, imageByteWid, imagePlanes, imagePixels;
extern int theBackg;
extern int zoomWid, zoomHgt;
extern POINT viewOrg;
extern RECT imageView, zoomView;

#ifdef DEBUG
WORD wForceBands = MF_UNCHECKED;
#endif

HVBM hWorkVBM = 0, hImageVBM = 0;
RECT theBounds = {0, 0, 0, 0};
static RECT rDirty = {0, 0, 0, 0};
static int bDontCopy = 0;
static BOOL bExchanged = FALSE;

void UnionWithRect(LPRECT lprDst, LPRECT lprSrc)
{
   if(IsRectEmpty(lprDst))
      *lprDst = *lprSrc;
   else {
      if(lprDst->left > lprSrc->left)
         lprDst->left = lprSrc->left;
      if(lprDst->left > lprSrc->right)
         lprDst->left = lprSrc->right;
      if(lprDst->right < lprSrc->right)
         lprDst->right = lprSrc->right;
      if(lprDst->right < lprSrc->left)
         lprDst->right = lprSrc->left;
      if(lprDst->top > lprSrc->top)
         lprDst->top = lprSrc->top;
      if(lprDst->top > lprSrc->bottom)
         lprDst->top = lprSrc->bottom;
      if(lprDst->bottom < lprSrc->bottom)
         lprDst->bottom = lprSrc->bottom;
      if(lprDst->bottom < lprSrc->top)
         lprDst->bottom = lprSrc->top;
   }
}

void UnionWithPt(LPRECT lprDst, POINT thePt)
{
   if(lprDst->left > thePt.x)
      lprDst->left = thePt.x;
   if(lprDst->right < thePt.x)
      lprDst->right = thePt.x;

   if(lprDst->top > thePt.y)
      lprDst->top = thePt.y;
   if(lprDst->bottom < thePt.y)
      lprDst->bottom = thePt.y;
}

DWORD TotalMemoryAvailable(void)
{
   DWORD dwWinFlags, cbFree, cbAboveLine;
   BOOL bEMS;

   dwWinFlags = GetWinFlags();

   /* Are we running on an EMS System? */
   bEMS = (BOOL) (dwWinFlags & (WF_LARGEFRAME | WF_SMALLFRAME));

   /* Get the number of free bytes below the line. */
   cbFree = GetFreeSpace(GMEM_NOT_BANKED);

   if (bEMS) {
      /* Get the number of free bytes above the line. */
      cbAboveLine = GetFreeSpace(0);
      cbFree += cbAboveLine;
   }

   return cbFree;
}

WORD AllocImg(int wid, int hgt, int planes, int pixelBits, BOOL erase)
{
   HDC hDC;
   DWORD dwRet, dwBkgd;

   /* if an image is already allocated, delete it */
   if (hWorkVBM)
      FreeImg();

   /* set parameter default values if necessary */
   if(hDC = GetDisplayDC(pbrushWnd[PARENTid])) {
      if(!planes)
         planes = GetDeviceCaps(hDC, PLANES);
      if(!pixelBits)
         pixelBits = GetDeviceCaps(hDC, BITSPIXEL);
      ReleaseDC(pbrushWnd[PARENTid], hDC);
   } else {
      if(!planes)
         planes = 1;
      if(!pixelBits)
         pixelBits = 1;
   }

   dwBkgd = erase ? rgbColor[theBackg] : -1L;

   dwRet = VCreateBitmap(wid, hgt, (BYTE)planes, (BYTE)pixelBits, dwBkgd);
   if(!(hWorkVBM = LOWORD(dwRet)))
      goto Error2;
   dwRet = VCreateBitmap(wid, hgt, (BYTE)planes, (BYTE)pixelBits, dwBkgd);
   if(!(hImageVBM = LOWORD(dwRet)))
      goto Error3;


   /* set image globals */
   imageWid = wid;
   imageHgt = hgt;
   imageByteWid = (wid * pixelBits) >> 3;
   imagePixels = pixelBits;
   imagePlanes = planes;
   rDirty.left = rDirty.right = rDirty.top = rDirty.bottom = 0;

   return 0;

Error3:
   VDeleteObject(hWorkVBM);
   hWorkVBM = NULL;

Error2:
   /* set image globals */
   imageWid = wid;
   imageHgt = hgt;
   imagePixels = pixelBits;
   imagePlanes = planes;

   switch(HIWORD(dwRet)) {
   case VBM_NODISKSPACE:
      return(IDSNotDiskAvail);
      break;

   case VBM_NOMEMSPACE:
   default:
      return(IDSNotMemAvail);
      break;
   }
}

void FreeImg(void)
{
   if(hImageVBM) {
      VDeleteObject(hImageVBM);
      hImageVBM = 0;
   }
   if(hWorkVBM) {
      VDeleteObject(hWorkVBM);
      hWorkVBM = 0;
   }
}

int ClearImg(void)
{
   HDC hDC;
   HBRUSH hBrush, hOldBrush;

   if(!hWorkVBM || !hImageVBM
         || !(hBrush = CreateSolidBrush(rgbColor[theBackg])))
      return(FALSE);

   hDC = GetVCacheDC(hWorkVBM);
   SetBrushOrg(hDC, 0, 0);
   hOldBrush = SelectObject(hDC, hBrush);
   VPatBlt(hWorkVBM, 0, 0, imageWid, imageHgt, PATCOPY);
   if (hOldBrush)
      SelectObject(hDC, hOldBrush);

   hDC = GetVCacheDC(hImageVBM);
   SetBrushOrg(hDC, 0, 0);
   hOldBrush = SelectObject(hDC, hBrush);
   VPatBlt(hImageVBM, 0, 0, imageWid, imageHgt, PATCOPY);
   if (hOldBrush)
      SelectObject(hDC, hOldBrush);

   DeleteObject(hBrush);

   rDirty.left = rDirty.right = rDirty.top = rDirty.bottom = 0;

   return(TRUE);
}

void CopyToWork(int left, int top, int width, int height)
{
   RECT rTemp;
   HDC hDC;

   if(bDontCopy || !hWorkVBM)
      return;

   if(bExchanged && DrawProc!=LcUndoDP)
      PasteDownRect(rDirty.left, rDirty.top,
            rDirty.right-rDirty.left, rDirty.bottom-rDirty.top);

   GetClientRect(pbrushWnd[PAINTid], &rTemp);
   if((left | top | width | height) == 0) {
      if(inMagnify) {
         left = viewOrg.x;
         top = viewOrg.y;
         width = zoomWid;
         height = zoomHgt;
      } else {
         width = rTemp.right;
         height = rTemp.bottom;
      }
   } else {
      if(left < 0) {
         width += left;
         left = 0;
      }
      if(left >= rTemp.right) {
         width -= rTemp.right - left;
         left = rTemp.right;
      }
      if(top < 0) {
         height += top;
         top = 0;
      }
      if(top >= rTemp.bottom) {
         height -= rTemp.bottom - top;
         top = rTemp.bottom;
      }

      if(width > rTemp.right-left)
         width = rTemp.right-left;
      if(height > rTemp.bottom-top)
         height = rTemp.bottom-top;
   }

   if(!(hDC = GetDisplayDC(pbrushWnd[PAINTid])))
      return;
   if(inMagnify) {
      VBitBlt(hWorkVBM, imageView.left+zoomView.left,
            imageView.top+zoomView.top, width, height,
            hDC, left, top, SRCCOPY);

      rTemp.left = zoomView.left;
      rTemp.top = zoomView.top;
   } else {
      VBitBlt(hWorkVBM, imageView.left+left, imageView.top+top, width, height,
            hDC, left, top, SRCCOPY);

      rTemp.left = left;
      rTemp.top = top;
   }
   rTemp.right = rTemp.left + width;
   rTemp.bottom = rTemp.top + height;

   ReleaseDC(pbrushWnd[PAINTid], hDC);

   UnionWithRect(&rDirty, &rTemp);

   if (fOLE)
	SendDocChangeMsg(vpdoc, OLE_CHANGED);
}

void CopyFromWork(int left, int top, int width, int height)
{
   HDC hDC;
   RECT rTemp;

   if(!hWorkVBM)
      return;

   GetClientRect(pbrushWnd[PAINTid], &rTemp);
   if((left | top | width | height) == 0) {
      if(inMagnify) {
         left = viewOrg.x;
         top = viewOrg.y;
         width = zoomWid;
         height = zoomHgt;
      } else {
         width = rTemp.right;
         height = rTemp.bottom;
      }
   }

   if(!(hDC = GetDisplayDC(pbrushWnd[PAINTid])))
      return;
   if(inMagnify)
      VBitBlt(hDC, left, top, width, height,
            hWorkVBM, imageView.left+zoomView.left,
            imageView.top+zoomView.top, SRCCOPY);
   else
      VBitBlt(hDC, left, top, width, height,
            hWorkVBM, imageView.left+left, imageView.top+top, SRCCOPY);
   ReleaseDC(pbrushWnd[PAINTid], hDC);
}

void PasteDownRect(int left, int top, int width, int height)
{
   register int temp;
   HDC hDC;

   if(!hWorkVBM || !hImageVBM)
      return;

   if((left | top | width | height) == 0) {
      left = rDirty.left;
      top = rDirty.top;
      width = rDirty.right - rDirty.left;
      height = rDirty.bottom - rDirty.top;
      rDirty.left = rDirty.top = rDirty.right = rDirty.bottom = 0;
   } else {
      if(left < (temp=rDirty.left))
         left = temp;
      if(top < (temp=rDirty.top))
         top = temp;

      if(width > (temp=rDirty.right-left)) {
         width = temp;
         if(width < 0)
            width = 0;
      }
      if(height > (temp=rDirty.bottom-top)) {
         height = temp;
         if(height < 0)
            height = 0;
      }
   }

   if(!(hDC = GetDisplayDC(pbrushWnd[PAINTid])))
      return;

   VBitBlt(hImageVBM, imageView.left+left, imageView.top+top, width, height,
         hWorkVBM, imageView.left+left, imageView.top+top, SRCCOPY);

   ReleaseDC(pbrushWnd[PAINTid], hDC);

#ifdef SPECIAL
   if(bExchanged)
      ChangeMenu(GetMenu(pbrushWnd[PARENTid]), EDITundo, "&Undo\tAlt+BackSpace",
            EDITundo, MF_CHANGE | MF_ENABLED);
#endif
   bExchanged = FALSE;
}

void WorkImageExchange()
{
   register int left, top;
   int width, height;
   HDC hDC;

   if(!hWorkVBM || !hImageVBM)
      return;

   left = rDirty.left;
   top = rDirty.top;
   width = rDirty.right - rDirty.left;
   height = rDirty.bottom - rDirty.top;

   if(!(hDC = GetDisplayDC(pbrushWnd[PAINTid])))
      return;

   VBitBlt(hDC, left, top, width, height,
         hImageVBM, imageView.left+left, imageView.top+top, SRCCOPY);
   VBitBlt(hImageVBM, imageView.left+left, imageView.top+top, width, height,
         hWorkVBM, imageView.left+left, imageView.top+top, SRCCOPY);
   VBitBlt(hWorkVBM, imageView.left+left, imageView.top+top, width, height,
         hDC, left, top, SRCCOPY);

   ReleaseDC(pbrushWnd[PAINTid], hDC);

   bExchanged = !bExchanged;
#ifdef SPECIAL
   if(bExchanged)
      ChangeMenu(GetMenu(pbrushWnd[PARENTid]), EDITundo, "&Redo\tAlt+BackSpace",
            EDITundo, MF_CHANGE | MF_ENABLED);
   else
      ChangeMenu(GetMenu(pbrushWnd[PARENTid]), EDITundo, "&Undo\tAlt+BackSpace",
            EDITundo, MF_CHANGE | MF_ENABLED);
#endif
}

void UndoRect(int left, int top, int width, int height)
{
   register int temp;
   HDC hDC;

   if(!hWorkVBM || !hImageVBM)
      return;

   if((left | top | width | height) == 0) {
      left = rDirty.left;
      top = rDirty.top;
      width = rDirty.right - rDirty.left;
      height = rDirty.bottom - rDirty.top;
      rDirty.left = rDirty.top = rDirty.right = rDirty.bottom = 0;
   } else {
      if(left < (temp=rDirty.left))
         left = temp;
      if(top < (temp=rDirty.top))
         top = temp;

      if(width > (temp=rDirty.right-left)) {
         width = temp;
         if(width < 0)
            width = 0;
      }
      if(height > (temp=rDirty.bottom-top)) {
         height = temp;
         if(height < 0)
            height = 0;
      }
   }

   if(!(hDC = GetDisplayDC(pbrushWnd[PAINTid])))
      return;

   VBitBlt(hDC, left, top, width, height,
         hImageVBM, imageView.left+left, imageView.top+top, SRCCOPY);
   VBitBlt(hWorkVBM, imageView.left+left, imageView.top+top, width, height,
         hImageVBM, imageView.left+left, imageView.top+top, SRCCOPY);

   ReleaseDC(pbrushWnd[PAINTid], hDC);
}

void SuspendCopy()
{
   ++bDontCopy;
}

void ResumeCopy()
{
   --bDontCopy;
}
