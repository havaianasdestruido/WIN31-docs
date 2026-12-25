/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*   file:   ColEraDP.c                                  *
*   system: PC Paintbrush for MS-Windows                *
*   descr:   color eraser draw proc                     *
*   date:   04/01/87 @ 10:10                            *
********************************************************/

#include "onlypbr.h"
#undef NOWINMESSAGES
#undef NORASTEROPS

#include <windows.h>
#include "pbrush.h"

#define oldPt (*((LPPOINT)lprBounds  ))
#define newPt (*((LPPOINT)lprBounds+1))

extern RECT theBounds;
extern RECT imageView;
extern int cntr, dir, wid, hgt, halfWid, halfHgt;
extern int imagePlanes, imagePixels;
extern POINT csrPt;
extern DWORD *rgbColor;
extern int paintWid, paintHgt;
extern int theSize, theForeg, theBackg;

#ifdef SPECIAL
extern HPALETTE hPalette;
#endif

static HBRUSH fBrush;

int FAR PASCAL DrawColEra(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   int monoWid, monoHgt;
   HDC colorDC, monoDC;
   HBITMAP colorBM, monoBM, hOldCBM, hOldMBM;
   RECT r;

   if(01&cntr++)
      return(FALSE);

   XorCsr(dstDC, csrPt, BOXCROSScsr);
   csrPt = newPt;

   ConstrainBrush(lprBounds, wParam, &dir);

   if(lprBounds->right >= lprBounds->left) {
      r.left = lprBounds->left - halfWid;
      r.right = lprBounds->right + halfWid;
   } else {
      r.left = lprBounds->right - halfWid;
      r.right = lprBounds->left + halfWid;
   }
   if(lprBounds->bottom >= lprBounds->top) {
      r.top = lprBounds->top - halfHgt;
      r.bottom = lprBounds->bottom + halfHgt;
   } else {
      r.top = lprBounds->bottom - halfHgt;
      r.bottom = lprBounds->top + halfHgt;
   }

   monoWid = r.right - r.left;
   monoHgt = r.bottom - r.top;

   if(!(colorDC = CreateCompatibleDC(dstDC)))
      goto Error1;
   if(!(colorBM = CreateBitmap(monoWid, monoHgt,
         (BYTE)imagePlanes, (BYTE)imagePixels, 0L)))
      goto Error2;
   hOldCBM = SelectObject(colorDC, colorBM);

   if (hPalette) {
       SelectPalette(colorDC, hPalette, 0);
       RealizePalette(colorDC);
   }

   SetBrushOrg(colorDC, -imageView.left-r.left+1,
         -imageView.top-r.top+1);
   UnrealizeObject(fBrush);
   SelectObject(colorDC, fBrush);

   if(!(monoDC = CreateCompatibleDC(dstDC)))
      goto Error3;
   if(!(monoBM = CreateBitmap(monoWid, monoHgt, 1, 1, 0L)))
      goto Error4;
   hOldMBM = SelectObject(monoDC, monoBM);

   if (hPalette) {
       SelectPalette(monoDC, hPalette, 0);
       RealizePalette(monoDC);
   }

   SelectObject(monoDC, GetStockObject(WHITE_BRUSH));
   SelectObject(monoDC, GetStockObject(NULL_PEN));

   PatBlt(monoDC, 0, 0, monoWid, monoHgt, BLACKNESS);
   SetWindowOrg(monoDC, r.left + halfWid, r.top + halfHgt);
   PolyTo(monoDC, oldPt, newPt, wid, hgt);
   SetWindowOrg(monoDC, 0, 0);

   BitBlt(colorDC, 0, 0, monoWid, monoHgt, dstDC, r.left, r.top, ROP_SPxn);
   BitBlt(monoDC, 0, 0, monoWid, monoHgt, colorDC, 0, 0, ROP_DSa);
   BitBlt(dstDC, r.left, r.top, monoWid, monoHgt, monoDC, 0, 0, ROP_DSPDxax);

   if (hOldMBM)
       SelectObject(monoDC, hOldMBM);
   DeleteObject(monoBM);
Error4:
   DeleteDC(monoDC);
Error3:
   if (hOldCBM)
       SelectObject(colorDC, hOldCBM);
   DeleteObject(colorBM);
Error2:
   DeleteDC(colorDC);
Error1:

   XorCsr(dstDC, csrPt, BOXCROSScsr);

   oldPt = newPt;

   return(TRUE);
}

void ColEraDP(HWND hWnd, WORD code, WORD wParam, POINT thePt)
{
   HDC paintDC;
   HBRUSH bBrush, hOldBrush;
   HBITMAP brushBM;
   LPPAINTSTRUCT lpps;
   RECT rcReturn;
   RECT rcWind;
   WORD reason;

   switch (code) {
   case WM_PAINT:
      lpps = (LPPAINTSTRUCT)MAKELONG(thePt.x, thePt.y);
      XorCsr(lpps->hdc, csrPt, BOXCROSScsr);
      break;

   case WM_HIDECURSOR:
   case WM_TERMINATE:
      HideCsr(paintDC, hWnd, BOXCROSScsr);
      csrPt.x = csrPt.y = -1;
      SetCursorOn();
      break;

   case WM_SHOWCURSOR:
      csrPt.x = csrPt.y = -1;
      SetCursorOff();
      imageFlag = TRUE;
      break;

   case WM_WHOLE:
      UpdFlag(TRUE);

      wid = paintWid + 1;
      hgt = paintHgt + 1;
      thePt.x = paintWid/2;
      thePt.y = paintHgt/2;
      PostMessage(hWnd, WM_LBUTTONUP, wParam, MAKELONG(thePt.x, thePt.y));

         /* setup drawing environment */
   case WM_LBUTTONDOWN:
      if(code == WM_LBUTTONDOWN)
         GetAspct(-((theSize + 1) << 2), &wid, &hgt);
      halfWid = wid >> 1;
      halfHgt = hgt >> 1;

      cntr = 0;
      dir = 0;
      rcReturn.left = rcReturn.right = thePt.x;
      rcReturn.top = rcReturn.bottom = thePt.y;

      GetWindowRect(hWnd, &rcWind);

      if(!(paintDC = GetDisplayDC(hWnd)))
         goto Error5;
      if(!(brushBM = CreatePatternBM(paintDC, rgbColor[theBackg])))
         goto Error6;
      if(!(bBrush = CreatePatternBrush(brushBM)))
         goto Error7;
      if(!(fBrush = CreateSolidBrush(rgbColor[theForeg])))
         goto Error8;

      SetBrushOrg(paintDC, rcWind.left-imageView.left,
            rcWind.top-imageView.top);
      UnrealizeObject(bBrush);
      hOldBrush = SelectObject(paintDC, bBrush);

      reason = TrackTool(hWnd, DrawColEra, &rcReturn, &wParam, paintDC);

      XorCsr(paintDC, csrPt, BOXCROSScsr);
#ifdef SPECIAL
      if(reason == WM_RBUTTONDOWN)
         CopyFromWork(theBounds.left-halfWid, theBounds.top-halfHgt,
               theBounds.right-theBounds.left+wid,
               theBounds.bottom-theBounds.top+hgt);
      else
#endif
         CopyToWork(theBounds.left-halfWid, theBounds.top-halfHgt,
               theBounds.right-theBounds.left+wid,
               theBounds.bottom-theBounds.top+hgt);

      if (code != WM_WHOLE)
         XorCsr(paintDC, csrPt, BOXCROSScsr);
      else
         csrPt.x = csrPt.y = -1;

      DeleteObject(fBrush);
Error8:
      if (hOldBrush)      
         SelectObject(paintDC, hOldBrush);
      DeleteObject(bBrush);
Error7:
      DeleteObject(brushBM);
Error6:
      ReleaseDC(hWnd, paintDC);
Error5:
      break;

   case WM_MOUSEMOVE:
      if(!(paintDC = GetDisplayDC(hWnd)))
         return;
      XorCsr(paintDC, csrPt, BOXCROSScsr);
      XorCsr(paintDC, csrPt = thePt, BOXCROSScsr);
      ReleaseDC(hWnd, paintDC);
      break;

   default:
      break;
      }
}

