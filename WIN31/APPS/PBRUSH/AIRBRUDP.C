/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*                                                       *
*   file:   AirBruDP.c                                  *
*   system: PC Paintbrush for MS-Windows                *
*   descr:   air brush draw proc                        *
*   date:   04/01/87 @ 10:20                            *
********************************************************/

#include "onlypbr.h"
#undef NOKEYSTATES
#undef NORASTEROPS
#undef NOWINMESSAGES

#include <windows.h>
#include "pbrush.h"

extern RECT imageView;
extern int theSize, theForeg;
extern RECT theBounds;
extern DWORD *rgbColor;

int cntr, dir, wid, hgt, halfWid, halfHgt;

static HDC monoDC;

int FAR PASCAL DrawAirBru(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   if(01&cntr++)
      return(FALSE);

   ConstrainBrush(lprBounds, wParam, &dir);

   BitBlt(dstDC, lprBounds->right-halfWid, lprBounds->bottom-halfHgt,
         wid, hgt, monoDC, 0, 0, ROP_DSPDxax);

   lprBounds->left = lprBounds->right;
   lprBounds->top = lprBounds->bottom;

   return(TRUE);
}

void AirBruDP(HWND hWnd, WORD code, WORD wParam, POINT newPt)
{
   HBITMAP monoBM, hOldBM;
   HDC paintDC;
   HBRUSH brush, hOldBrush;
   HBITMAP brushBM;

   RECT rcReturn, rcWind;

   if(code == WM_LBUTTONDOWN ||
      code == WM_LBUTTONDBLCLK) {
      cntr = dir = 0;
      rcReturn.left = rcReturn.right = newPt.x;
      rcReturn.top = rcReturn.bottom = newPt.y;

      GetAspct((theSize + 1) * 3, &wid, &hgt);
      halfWid = wid >> 1;
      halfHgt = hgt >> 1;

      if(!(paintDC = GetDisplayDC(hWnd)))
         goto Error1;
      if(!(monoDC = CreateCompatibleDC(paintDC)))
         goto Error2;
      if(!(monoBM = CreateBitmap(wid, hgt, 1, 1, 0L)))
         goto Error3;
      hOldBM = SelectObject(monoDC, monoBM);

      PatBlt(monoDC, 0, 0, wid, hgt, BLACKNESS);
      SelectObject(monoDC, GetStockObject(NULL_PEN));
      SelectObject(monoDC, GetStockObject(DKGRAY_BRUSH));
      Ellipse(monoDC, 0, 0, wid, hgt);

      if(!(brushBM = CreatePatternBM(paintDC, rgbColor[theForeg])))
         goto Error4;
      if(!(brush = CreatePatternBrush(brushBM)))
         goto Error5;

      GetWindowRect(hWnd, &rcWind);
      SetBrushOrg(paintDC, rcWind.left-imageView.left,
            rcWind.top-imageView.top);
      hOldBrush = SelectObject(paintDC, brush);

      code = TrackTool(hWnd, DrawAirBru, &rcReturn, &wParam, paintDC);

#ifdef SPECIAL
      if(code == WM_RBUTTONDOWN)
         CopyFromWork(theBounds.left-halfWid, theBounds.top-halfHgt,
               theBounds.right-theBounds.left+wid,
               theBounds.bottom-theBounds.top+hgt);
      else
#endif
         CopyToWork(theBounds.left-halfWid, theBounds.top-halfHgt,
               theBounds.right-theBounds.left+wid,
               theBounds.bottom-theBounds.top+hgt);

      if (hOldBrush)
         SelectObject(paintDC, hOldBrush);

      DeleteObject(brush);
Error5:
      DeleteObject(brushBM);
Error4:
      if (hOldBM)
         SelectObject(monoDC, hOldBM);
      DeleteObject(monoBM);
Error3:
      DeleteDC(monoDC);
Error2:
      ReleaseDC(hWnd, paintDC);
Error1:
      ;
   }
}


