/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*                                                       *
*   file:   EraserDP.c                                  *
*   system: PC Paintbrush for MS-Windows                *
*   descr:  eraser draw proc                            *
*   date:   04/01/87 @ 10:10                            *
********************************************************/

#include "onlypbr.h"
#undef NOWINMESSAGES

#include <windows.h>
#include "pbrush.h"

extern RECT theBounds;
extern RECT imageView;
extern POINT csrPt;
extern int theSize, theBackg;
extern DWORD *rgbColor;

extern int cntr, dir, wid, hgt;

int FAR PASCAL DrawEraser(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   if(01&cntr++)
      return(FALSE);

   XorCsr(dstDC, csrPt, BOXcsr);
   csrPt.x = lprBounds->right;
   csrPt.y = lprBounds->bottom;

   ConstrainBrush(lprBounds, wParam, &dir);

   SetWindowOrg(dstDC, wid>>1, hgt>>1);
   PolyTo(dstDC, *((LPPOINT)lprBounds), *((LPPOINT)lprBounds+1), wid, hgt);
   SetWindowOrg(dstDC, 0, 0);

   lprBounds->left = lprBounds->right;
   lprBounds->top = lprBounds->bottom;

   XorCsr(dstDC, csrPt, BOXcsr);

   return(TRUE);
}

void EraserDP(HWND hWnd, WORD code, WORD wParam, POINT newPt)
{
   HBRUSH brush, hOldBrush;
   LPPAINTSTRUCT lpps;
   RECT rcReturn, rcWind;
   HDC paintDC;

   switch (code) {
   case WM_PAINT:
      lpps = (LPPAINTSTRUCT) MAKELONG(newPt.x, newPt.y);
      XorCsr(lpps->hdc, csrPt, BOXcsr);
      break;

   case WM_HIDECURSOR:
   case WM_TERMINATE:
      HideCsr(paintDC, hWnd, BOXcsr);
      csrPt.x = csrPt.y = -1;
      SetCursorOn();
      break;

   case WM_SHOWCURSOR:
      csrPt.x = csrPt.y = -1;
      SetCursorOff();
      break;

/* setup drawing environment */
   case WM_LBUTTONDOWN:
      cntr = 0;
      dir = 0;
      rcReturn.left = rcReturn.right = newPt.x;
      rcReturn.top = rcReturn.bottom = newPt.y;
      GetAspct(-((theSize + 1) << 2), &wid, &hgt);

      if(!(paintDC = GetDisplayDC(hWnd)))
         goto Error1;
      GetWindowRect(hWnd, &rcWind);
      SetBrushOrg(paintDC, rcWind.left-imageView.left,
            rcWind.top-imageView.top);

      if(!(brush = CreateSolidBrush(rgbColor[theBackg])))
         goto Error2;
      hOldBrush = SelectObject(paintDC, brush);
      SelectObject(paintDC, GetStockObject(NULL_PEN));

      code = TrackTool(hWnd, DrawEraser, &rcReturn, &wParam, paintDC);

      XorCsr(paintDC, csrPt, BOXcsr);
#ifdef SPECIAL
      if(code == WM_RBUTTONDOWN)
         CopyFromWork(theBounds.left-(wid>>1), theBounds.top-(hgt>>1),
               theBounds.right-theBounds.left+wid,
               theBounds.bottom-theBounds.top+hgt);
      else
#endif
         CopyToWork(theBounds.left-(wid>>1), theBounds.top-(hgt>>1),
               theBounds.right-theBounds.left+wid,
               theBounds.bottom-theBounds.top+hgt);
      XorCsr(paintDC, csrPt, BOXcsr);

      if (hOldBrush)
         SelectObject(paintDC, hOldBrush);
      DeleteObject(brush);
Error2:
      ReleaseDC(hWnd, paintDC);
Error1:
      break;

   case WM_MOUSEMOVE:
      if(!(paintDC = GetDisplayDC(hWnd)))
         return;
      XorCsr(paintDC, csrPt, BOXcsr);
      XorCsr(paintDC, csrPt = newPt, BOXcsr);
      ReleaseDC(hWnd, paintDC);
      break;

   default:
      break;
   }
}

