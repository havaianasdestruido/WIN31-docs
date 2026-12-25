/****************************Module*Header******************************\
* Module Name: filename.c                                               *
*                                                                       *
*                                                                       *
*                                                                       *
* Created: 1989                                                         *
*                                                                       *
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
*                                                                       *
* Drawing primitives that generate color for color images and           *
* black/white for monochrome images, regardless of the display type.    *
*                                                                       *
* Additional information such as restrictions, limitations, or special  *
* algorithms used if they are externally visible or effect proper use   *
* of the module.                                                        *
\***********************************************************************/

#include   <windows.h>
#include   "pbrush.h"

static HDC     hMonoDC;
static BOOL    bColor = FALSE;
static int     xMonoPos = 0, yMonoPos = 0;
static DBM     dMonoBM = {
   0, 0,
   NULL,
   NULL,
   NULL,
   FALSE
} ;

extern HPALETTE hPalette;
extern int imagePlanes, imagePixels;
extern HWND pbrushWnd[];
extern int theSize;

BOOL IsBMDiscarded(HBITMAP hBM)
{
   HBITMAP hOldBitmap;
   HDC hDC, hMemDC;

   if (!(hDC = GetDC(NULL)))
       return TRUE;
   if (!(hMemDC = CreateCompatibleDC(hDC)))
       return TRUE;

   if (hOldBitmap = SelectObject(hMemDC, hBM))
      SelectObject(hMemDC, hOldBitmap);

   DeleteDC(hMemDC);
   ReleaseDC(NULL, hDC);
   return !hOldBitmap;
}

HDC LockDiscardableBM(LPDBM lpDBM, int width, int height)
{
   HDC hDC;
   HBITMAP hMemBM;

   if (!lpDBM->hDC) {
       hDC = GetDC(NULL);
       if (!(lpDBM->hDC = CreateCompatibleDC(hDC)))
           goto error1;
       if (hPalette) {
           SelectPalette(lpDBM->hDC, hPalette, 0);
           RealizePalette(lpDBM->hDC);
       }
       if (lpDBM->bColor) {
           if(!(hMemBM = CreateBitmap(1, 1, (BYTE) GetDeviceCaps(hDC, PLANES),
                               (BYTE) GetDeviceCaps(hDC, BITSPIXEL), NULL)))
               goto error2;
           if(!SelectObject(lpDBM->hDC, hMemBM))
               goto error3;
       }
       ReleaseDC(NULL, hDC);
   }

   if (lpDBM->hBM) {
       if (IsBMDiscarded(lpDBM->hBM) || 
           lpDBM->width < width      || 
           lpDBM->height < height) {
           DeleteObject(lpDBM->hBM);
           lpDBM->hBM = NULL;
       }
   }

   if (!lpDBM->hBM) {
       lpDBM->hBM = CreateDiscardableBitmap(lpDBM->hDC, width, height);
       lpDBM->width = width;
       lpDBM->height = height;
   }

   if (!lpDBM->hBM || !(lpDBM->hOldBM = SelectObject(lpDBM->hDC, lpDBM->hBM)))
       goto error0;

   return lpDBM->hDC;

error3:
   DeleteObject(hMemBM);
error2:
   DeleteDC(lpDBM->hDC);
   lpDBM->hDC = NULL;
error1:
   ReleaseDC(NULL, hDC);
error0:
   return NULL;
}


BOOL UnlockDiscardableBM(LPDBM lpDBM)
{
   if (lpDBM->hDC && lpDBM->hOldBM)
      SelectObject(lpDBM->hDC, lpDBM->hOldBM);
   return TRUE;
}

void InitDiscardableBM(LPDBM lpDBM, BOOL bColor)
{
   lpDBM->width = lpDBM->height = 0;
   lpDBM->hBM = lpDBM->hOldBM   = NULL;
   lpDBM->hDC = NULL;
   lpDBM->bColor = bColor;
}

void DeleteDiscardableBM(LPDBM lpDBM)
{
   if (lpDBM->hDC) {
       DeleteDC(lpDBM->hDC);
       lpDBM->hDC = NULL;
   }

   if (lpDBM->hBM) {
       DeleteObject(lpDBM->hBM);
       lpDBM->hBM = NULL;
   }

   if (lpDBM->bColor && lpDBM->hOldBM) {
       DeleteObject(lpDBM->hOldBM);
       lpDBM->hOldBM = NULL;
   }
}

void PRIVATE SetupMonoBlt(HDC hDC, int left, int top, int width, int height)
{
   HBRUSH hBrush;
   HPEN hPen;
   DWORD dwOldBrushOrg, dwOldDCOrg;

   SaveDC(hDC);
   if (!(hMonoDC = LockDiscardableBM(&dMonoBM, width, height)))
       return;

   /* Set foreground/background to black/white */
   SetTextColor(hDC, RGB(0,0,0));
   SetBkColor(hDC, RGB(255,255,255));

   /* Synchronize brush alignment between mono and screen */
   SetWindowOrg(hMonoDC, left, top);
   dwOldBrushOrg = GetBrushOrg(hDC);
   dwOldDCOrg = GetDCOrg(hDC);
   SetBrushOrg(hMonoDC, LOWORD(dwOldBrushOrg) - LOWORD(dwOldDCOrg) - left,
               HIWORD(dwOldBrushOrg) - HIWORD(dwOldDCOrg) - top);

   /* Get the brush and pen selected into hDC */
   hBrush = SelectObject(hDC, GetStockObject(NULL_BRUSH));
   hPen = SelectObject(hDC, GetStockObject(NULL_PEN));

   /* Unrealize brush */
   UnrealizeObject(hBrush);

   /* Select the brush and pen into monoDC */
   if (hBrush)
       SelectObject(hMonoDC, hBrush);
   if (hPen)
       SelectObject(hMonoDC, hPen);

   /* Copy destination into mono bitmap (so hollow objects are hollow) */
   BitBlt(hMonoDC, left, top, width, height,
          hDC, left, top,
          SRCCOPY);
}

void PRIVATE PerformMonoBlt(HDC hDC, int left, int top, int width, int height)
{
   HBRUSH  hBrush;
   HPEN    hPen;

   /* copy mono bitmap to screen */
   if (hMonoDC) {
       BitBlt(hDC, left, top, width, height,
           hMonoDC, left, top,
           SRCCOPY);

       /* Deselect brush/pen that came from hDC */
       hBrush = SelectObject(hMonoDC, GetStockObject(NULL_BRUSH));
       if (hBrush)
           SelectObject(hDC, hBrush);
       hPen = SelectObject(hMonoDC, GetStockObject(NULL_PEN));
       if (hPen)
           SelectObject(hDC, hPen);
   }

   UnlockDiscardableBM(&dMonoBM);
   RestoreDC(hDC, -1);
}

void PRIVATE CompensateForPen(HDC hDC, LPRECT lpRect)
{
   DWORD dwOldOrigin;
   POINT pt;

   /* convert pen width/height to device coordinates */
   pt.x = pt.y = theSize;
   dwOldOrigin = SetWindowOrg(hDC, 0, 0);
   LPtoDP(hDC, &pt, 1);
   SetWindowOrg(hDC, LOWORD(dwOldOrigin), HIWORD(dwOldOrigin));
   pt.x = (pt.x + 1) >> 1;
   pt.y = (pt.y + 1) >> 1;

   /* inflate bounding rectangle to surround the object */
   InflateRect(lpRect, pt.x, pt.y);
}

void InitShapeLibrary(void)
{
   TerminateShapeLibrary();
   if (imagePixels != 1 || imagePlanes != 1)
       bColor = TRUE;
   else {
//       hDC = GetDC(NULL);
//       bColor = (GetDeviceCaps(hDC, NUMCOLORS) == 2);
//       ReleaseDC(NULL, hDC);
         bColor = FALSE;
   }

   InitDiscardableBM(&dMonoBM, FALSE);
   xMonoPos = yMonoPos = 0;
}

void TerminateShapeLibrary(void)
{
   DeleteDiscardableBM(&dMonoBM);
}

void PBRectangle(HDC hDC, int left, int top, int right, int bottom)
{
   int width; 
   int height;
   int temp;
   int fResult = TRUE;

   /* normalize rectangle width */
   if (right < left) {
       temp = left;
       left = right;
       right = temp;
   }

   /* normalize rectangle height */
   if (bottom < top) {
       temp = top;
       top = bottom;
       bottom = temp;
   }

   width = right - left;
   height = bottom - top;

   /* if we are editing a color image, just output the object */
   if (bColor) {
       fResult = Rectangle(hDC, left, top, right, bottom);
   } else {
   /* draw the rectangle in mono bitmap and transfer to screen */
       SetupMonoBlt(hDC, left, top, width, height);
       if (hMonoDC)
           fResult = Rectangle(hMonoDC, left, top, right, bottom);
       PerformMonoBlt(hDC, left, top, width, height);
   }

   CopyToWork(left, top, width, height);
   if (!fResult)
       SimpleMessage(IDSNotEnufMem, NULL, MB_OK);
}

void PBRoundRect(HDC hDC, int left, int top, int right, int bottom,
                 int ovalWidth, int ovalHeight)
{
   int width;
   int height;
   int temp;
   int fResult = TRUE;

   /* normalize rectangle width */
   if (right < left) {
       temp = left;
       left = right;
       right = temp;
   }

   /* normalize rectangle height */
   if (bottom < top) {
       temp = top;
       top = bottom;
       bottom = temp;
   }

   width = right - left;
   height = bottom - top;

   /* if we are editing a color image, just output the object */
   if (bColor) {
       fResult = RoundRect(hDC, left, top, right, bottom, ovalWidth, ovalHeight);
   } else {
   /* draw the rectangle in mono bitmap and transfer to screen */
       SetupMonoBlt(hDC, left, top, width, height);
       if (hMonoDC)
           fResult = RoundRect(hMonoDC, left, top, right, bottom, ovalWidth, ovalHeight);
       PerformMonoBlt(hDC, left, top, width, height);
   }

   if (width > 1 && height > 1 && !fResult)
       SimpleMessage(IDSNotEnufMem, NULL, MB_OK);
   CopyToWork(left, top, width, height);
}

void PBEllipse(HDC hDC, int left, int top, int right, int bottom)
{
   int width;
   int height;
   int temp;
   int fResult = TRUE;

   /* normalize rectangle width */
   if (right < left) {
       temp = left;
       left = right;
       right = temp;
   }

   /* normalize rectangle height */
   if (bottom < top) {
       temp = top;
       top = bottom;
       bottom = temp;
   }

   width = right - left;
   height = bottom - top;

   /* if we are editing a color image, just output the object */
   if (bColor) {
       fResult = Ellipse(hDC, left, top, right, bottom);
   } else {
   /* draw the Ellipse in mono bitmap and transfer to screen */
       SetupMonoBlt(hDC, left, top, width, height);
       if (hMonoDC)
           fResult = Ellipse(hMonoDC, left, top, right, bottom);
       PerformMonoBlt(hDC, left, top, width, height);
   }
   if (width > 1 && height > 1 && !fResult)
      SimpleMessage(IDSNotEnufMem, NULL, MB_OK);

   CopyToWork(left, top, width, height);
}

void PBMoveTo(HDC hDC, int x, int y)
{
   MoveTo(hDC, x, y);
   xMonoPos = x;
   yMonoPos = y;
}

void PBLineTo(HDC hDC, int x, int y)
{
   int width;
   int height;
   int temp;
   RECT rcRect;

   /* get bounding rect of line's center */
   rcRect.left = xMonoPos;
   rcRect.top = yMonoPos;
   rcRect.right = x;
   rcRect.bottom = y;

   /* normalize rectangle width */
   if (rcRect.right < rcRect.left) {
       temp = rcRect.left;
       rcRect.left = rcRect.right;
       rcRect.right = temp;
   }

   /* normalize rectangle height */
   if (rcRect.bottom < rcRect.top) {
       temp = rcRect.top;
       rcRect.top = rcRect.bottom;
       rcRect.bottom = temp;
   }

   /* Inflate bounding box to surround the thick pen */
   CompensateForPen(hDC, &rcRect);

   width = rcRect.right - rcRect.left;
   height = rcRect.bottom - rcRect.top;

   /* if we are editing a color image, just output the object */
   if (bColor) {
       LineTo(hDC, x, y);
   } else {
       /* draw the Ellipse in mono bitmap and transfer to screen */
       SetupMonoBlt(hDC, rcRect.left, rcRect.top, width, height);
       if (hMonoDC) {
           MoveTo(hMonoDC, xMonoPos, yMonoPos);
           LineTo(hMonoDC, x, y);
       }
       PerformMonoBlt(hDC, rcRect.left, rcRect.top, width, height);

       /* Move the current position to (x,y) */
       MoveTo(hDC, x, y);
       xMonoPos = x;
       yMonoPos = y;
   }

   CopyToWork(rcRect.left, rcRect.top, width, height);
}

void PBPolygon(HDC hDC, LPPOINT lpPoly, int nCount)
{
   int width;
   int height;
   RECT rcRect;
   int fResult = TRUE;

   /* get bounding rect of polygon (ignoring pen width) */
   PolyRect(lpPoly, nCount, &rcRect);

   /* Inflate bounding box to surround the thick pen */
   CompensateForPen(hDC, &rcRect);

   width = rcRect.right - rcRect.left;
   height = rcRect.bottom - rcRect.top;

   /* if we are editing a color image, just output the object */
   if (bColor) {
       fResult = Polygon(hDC, lpPoly, nCount);
   } else {
       /* draw the Polygon in mono bitmap and transfer to screen */
       SetupMonoBlt(hDC, rcRect.left, rcRect.top, width, height);
       if (hMonoDC)
           fResult = Polygon(hMonoDC, lpPoly, nCount);
       PerformMonoBlt(hDC, rcRect.left, rcRect.top, width, height);
   }

   if (!fResult)
       SimpleMessage(IDSNotEnufMem, NULL, MB_OK);
   CopyToWork(rcRect.left, rcRect.top, width, height);
}

void PBPolyline(HDC hDC, LPPOINT lpPoly, int nCount)
{
   int width;
   int height;
   RECT rcRect;
   int fResult = TRUE;

   /* get bounding rect of Polyline (ignoring pen width) */
   PolyRect(lpPoly, nCount, &rcRect);

   /* Inflate bounding box to surround the thick pen */
   CompensateForPen(hDC, &rcRect);

   width = rcRect.right - rcRect.left;
   height = rcRect.bottom - rcRect.top;

   /* if we are editing a color image, just output the object */
   if (bColor) {
       fResult = Polyline(hDC, lpPoly, nCount);
   } else {
       /* draw the Ellipse in mono bitmap and transfer to screen */
       SetupMonoBlt(hDC, rcRect.left, rcRect.top, width, height);
       if (hMonoDC)
           fResult = Polyline(hMonoDC, lpPoly, nCount);
       PerformMonoBlt(hDC, rcRect.left, rcRect.top, width, height);
   }

   if (!fResult)
       SimpleMessage(IDSNotEnufMem, NULL, MB_OK);
   CopyToWork(rcRect.left, rcRect.top, width, height);
}

void PBExtFloodFill(HDC hDC, int x, int y, DWORD rgbColor, WORD wFillStyle)
{
   RECT rcRect;
   HBRUSH hBrush, hPatBrush;
   int width, height;
   int fResult = TRUE;

   /* if we are editing a color image, just output the object */
   if (bColor) {
       fResult = ExtFloodFill(hDC, x, y, rgbColor, wFillStyle);
       CopyToWork(0, 0, 0, 0);
       return;
   }

   SaveDC(hDC);
   hMonoDC = LockDiscardableBM(&dMonoBM, 8, 8);
   if (hMonoDC) {
       SetWindowOrg(hMonoDC, 0, 0);
       SetBrushOrg(hMonoDC, 0, 0);

       /* save the bounding box for later */
       GetClientRect(pbrushWnd[PAINTid], &rcRect);

       width = rcRect.right - rcRect.left;
       height = rcRect.bottom - rcRect.top;

       /* Set foreground/background to black/white */
       SetTextColor(hDC, RGB(0,0,0));
       SetBkColor(hDC, RGB(255,255,255));

       /* Get the brush selected into hDC */
       hBrush = SelectObject(hDC, GetStockObject(NULL_BRUSH));
       if (hBrush) {
           UnrealizeObject(hBrush);
           SelectObject(hMonoDC, hBrush);
       } else 
           SelectObject(hMonoDC, GetStockObject(WHITE_BRUSH));


       /* just get enough space for a pattern bitmap */
       PatBlt(hMonoDC, 0, 0, 8, 8, PATCOPY);

       if (hPatBrush = CreatePatternBrush(dMonoBM.hBM))
           SelectObject(hDC, hPatBrush);
       fResult = ExtFloodFill(hDC, x, y, rgbColor, wFillStyle);
       if (hBrush) {
           UnrealizeObject(hBrush);
           SelectObject(hDC, hBrush);
       } else
           SelectObject(hDC, GetStockObject(WHITE_BRUSH));

       if (hPatBrush)
           DeleteObject(hPatBrush);

       /* Deselect brush/pen that came from hDC */
       SelectObject(hMonoDC, GetStockObject(NULL_BRUSH));
   }

   UnlockDiscardableBM(&dMonoBM);
   RestoreDC(hDC, -1);

   if (!fResult)
       SimpleMessage(IDSNotEnufMem, NULL, MB_OK);
   CopyToWork(0, 0, 0, 0);
}

DWORD PBGetNearestColor(HDC hDC, DWORD rgbColor)
{
   /* if we are editing a color image, let GDI handle it */
   if (bColor)
       return GetNearestColor(hDC, rgbColor);

   /* B/W image so threshold the gray scale: 0-127 = black, 128-255 = white */
   return (GetGValue(rgbColor) & 128) ? RGB(255,255,255) : RGB(0,0,0);
}
