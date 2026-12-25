/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*                                                       *
*   file:   BrushDP.c                                   *
*   system: PC Paintbrush for MS-Windows                *
*   descr:  brush draw proc                             *
*   date:   04/07/87 @ 14:10                            *
********************************************************/

#include "onlypbr.h"
#undef NOWINMESSAGES

#include <windows.h>
#include "pbrush.h"

#define oldPt (*((LPPOINT)lprBounds  ))
#define newPt (*((LPPOINT)lprBounds+1))

extern RECT theBounds;
extern RECT imageView;
extern int cntr, dir, wid, hgt;
extern int theBrush, theSize, theForeg;
extern DWORD *rgbColor;
extern POINT csrPt;
extern POINT polyPts[];

int FAR PASCAL DrawBrush(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   int dx, dy;
   int octant;
   RECT tan;

   if(01&cntr++)
      return(FALSE);

   XorCsr(dstDC, csrPt, theBrush);
   csrPt = newPt;

   ConstrainBrush(lprBounds, wParam, &dir);

   dx = abs(newPt.x - oldPt.x);
   dy = abs(newPt.y - oldPt.y);

   if(newPt.x > oldPt.x) {
      if (newPt.y < oldPt.y)
         octant = (dx > dy) ? 0 : 1;
      else
         octant = (dx > dy) ? 7 : 6;
   } else {
      if (newPt.y < oldPt.y)
         octant = (dx > dy) ? 3 : 2;
      else
         octant = (dx > dy) ? 4 : 5;
   }

   switch (theBrush) {
   case RECTbrush:
   case VERTbrush:
   case HORZbrush:
      PolyTo(dstDC, oldPt, newPt, wid, hgt);
      break;

   case OVALbrush:
      if(newPt.x!=oldPt.x || newPt.y!=oldPt.y) {
         GetTanPt(wid, hgt, newPt.x-oldPt.x, newPt.y-oldPt.y, &tan);

         polyPts[0].x = oldPt.x + tan.left;
         polyPts[1].x = oldPt.x + tan.right;
         polyPts[2].x = newPt.x + tan.right;
         polyPts[3].x = newPt.x + tan.left;

         polyPts[0].y = oldPt.y + tan.top;
         polyPts[1].y = oldPt.y + tan.bottom;
         polyPts[2].y = newPt.y + tan.bottom;
         polyPts[3].y = newPt.y + tan.top;

         PBPolygon(dstDC, polyPts, 4);
      }
      PBEllipse(dstDC, newPt.x, newPt.y, newPt.x + wid, newPt.y + hgt);
      break;

   case SLANTLbrush:
      switch(octant)   {
      case 0 :
         polyPts[0].x = oldPt.x;
         polyPts[1].x = oldPt.x + 1;
         polyPts[2].x = newPt.x + 1;
         polyPts[3].x = newPt.x + hgt + 1;
         polyPts[4].x = newPt.x + hgt;
         polyPts[5].x = oldPt.x + hgt;
         polyPts[0].y = polyPts[1].y = oldPt.y + hgt;
         polyPts[2].y = newPt.y + hgt;
         polyPts[3].y = polyPts[4].y = newPt.y;
         polyPts[5].y = oldPt.y;
         break;

      case 1 :
         polyPts[0].x = oldPt.x;
         polyPts[1].x = oldPt.x + 1;
         polyPts[2].x = oldPt.x + hgt + 1;
         polyPts[3].x = newPt.x + hgt + 1;
         polyPts[4].x = newPt.x + hgt;
         polyPts[5].x = newPt.x;
         polyPts[0].y = polyPts[1].y = oldPt.y + hgt;
         polyPts[2].y = oldPt.y;
         polyPts[3].y = polyPts[4].y = newPt.y;
         polyPts[5].y = newPt.y + hgt;
         break;

      case 2 :
      case 3 :
         polyPts[0].x = oldPt.x + 1;
         polyPts[1].x = oldPt.x;
         polyPts[2].x = newPt.x;
         polyPts[3].x = newPt.x + hgt;
         polyPts[4].x = newPt.x + hgt + 1;
         polyPts[5].x = oldPt.x + hgt + 1;
         polyPts[0].y = polyPts[1].y = oldPt.y + hgt;
         polyPts[2].y = newPt.y + hgt;
         polyPts[3].y = polyPts[4].y = newPt.y;
         polyPts[5].y = oldPt.y;
         break;

      case 4 :
         polyPts[0].x = oldPt.x + hgt + 1;
         polyPts[1].x = oldPt.x + hgt;
         polyPts[2].x = newPt.x + hgt;
         polyPts[3].x = newPt.x;
         polyPts[4].x = newPt.x + 1;
         polyPts[5].x = oldPt.x + 1;
         polyPts[0].y = polyPts[1].y = oldPt.y;
         polyPts[2].y = newPt.y;
         polyPts[3].y = polyPts[4].y = newPt.y + hgt;
         polyPts[5].y = oldPt.y + hgt;
         break;

      case 5 :
         polyPts[0].x = oldPt.x + hgt + 1;
         polyPts[1].x = oldPt.x + hgt;
         polyPts[2].x = oldPt.x;
         polyPts[3].x = newPt.x;
         polyPts[4].x = newPt.x + 1;
         polyPts[5].x = newPt.x + hgt + 1;
         polyPts[0].y = polyPts[1].y = oldPt.y;
         polyPts[2].y = oldPt.y + hgt;
         polyPts[3].y = polyPts[4].y = newPt.y + hgt;
         polyPts[5].y = newPt.y;
         break;

      default :
         polyPts[0].x = oldPt.x + hgt;
         polyPts[1].x = oldPt.x + hgt + 1;
         polyPts[2].x = newPt.x + hgt + 1;
         polyPts[3].x = newPt.x + 1;
         polyPts[4].x = newPt.x;
         polyPts[5].x = oldPt.x;
         polyPts[0].y = polyPts[1].y = oldPt.y;
         polyPts[2].y = newPt.y;
         polyPts[3].y = polyPts[4].y = newPt.y + hgt;
         polyPts[5].y = oldPt.y + hgt;
         break;
      }
      PBPolygon(dstDC, polyPts, 6);
      break;

   case SLANTRbrush:
      switch(octant)   {
      case 0 :
      case 1 :
         polyPts[0].x = oldPt.x + hgt;
         polyPts[1].x = oldPt.x + hgt + 1;
         polyPts[2].x = newPt.x + hgt + 1;
         polyPts[3].x = newPt.x + 1;
         polyPts[4].x = newPt.x;
         polyPts[5].x = oldPt.x;
         polyPts[0].y = polyPts[1].y = oldPt.y + hgt;
         polyPts[2].y = newPt.y + hgt;
         polyPts[3].y = polyPts[4].y = newPt.y;
         polyPts[5].y = oldPt.y;
         break;

      case 2 :
         polyPts[0].x = oldPt.x + hgt + 1;
         polyPts[1].x = oldPt.x + hgt;
         polyPts[2].x = oldPt.x;
         polyPts[3].x = newPt.x;
         polyPts[4].x = newPt.x + 1;
         polyPts[5].x = newPt.x + hgt + 1;
         polyPts[0].y = polyPts[1].y = oldPt.y + hgt;
         polyPts[2].y = oldPt.y;
         polyPts[3].y = polyPts[4].y = newPt.y;
         polyPts[5].y = newPt.y + hgt;
         break;

      case 3 :
         polyPts[0].x = oldPt.x + hgt + 1;
         polyPts[1].x = oldPt.x + hgt;
         polyPts[2].x = newPt.x + hgt;
         polyPts[3].x = newPt.x;
         polyPts[4].x = newPt.x + 1;
         polyPts[5].x = oldPt.x + 1;
         polyPts[0].y = polyPts[1].y = oldPt.y + hgt;
         polyPts[2].y = newPt.y + hgt;
         polyPts[3].y = polyPts[4].y = newPt.y;
         polyPts[5].y = oldPt.y;
         break;

      case 4 :
      case 5 :
         polyPts[0].x = oldPt.x + 1;
         polyPts[1].x = oldPt.x;
         polyPts[2].x = newPt.x;
         polyPts[3].x = newPt.x + hgt;
         polyPts[4].x = newPt.x + hgt + 1;
         polyPts[5].x = oldPt.x + hgt + 1;
         polyPts[0].y = polyPts[1].y = oldPt.y;
         polyPts[2].y = newPt.y;
         polyPts[3].y = polyPts[4].y = newPt.y + hgt;
         polyPts[5].y = oldPt.y + hgt;
         break;

      case 6 :
         polyPts[0].x = oldPt.x;
         polyPts[1].x = oldPt.x + 1;
         polyPts[2].x = oldPt.x + hgt + 1;
         polyPts[3].x = newPt.x + hgt + 1;
         polyPts[4].x = newPt.x + hgt;
         polyPts[5].x = newPt.x;
         polyPts[0].y = polyPts[1].y = oldPt.y;
         polyPts[2].y = oldPt.y + hgt;
         polyPts[3].y = polyPts[4].y = newPt.y + hgt;
         polyPts[5].y = newPt.y;
         break;

      default :
         polyPts[0].x = oldPt.x;
         polyPts[1].x = oldPt.x + 1;
         polyPts[2].x = newPt.x + 1;
         polyPts[3].x = newPt.x + hgt + 1;
         polyPts[4].x = newPt.x + hgt;
         polyPts[5].x = oldPt.x + hgt;
         polyPts[0].y = polyPts[1].y = oldPt.y;
         polyPts[2].y = newPt.y;
         polyPts[3].y = polyPts[4].y = newPt.y + hgt;
         polyPts[5].y = oldPt.y + hgt;
         break;
      }
      PBPolygon(dstDC, polyPts, 6);
      break;
   }

   oldPt = newPt;
   XorCsr(dstDC, csrPt, theBrush);

   return(TRUE);
}

void BrushDP(HWND hWnd, unsigned code, unsigned wParam, POINT thePt)
{
   HDC paintDC;
   HBRUSH solidBrush, hOldBrush;
   LPPAINTSTRUCT lpps;
   RECT rcReturn, rcWind;

   switch (code) {
   case WM_PAINT:
      lpps = (LPPAINTSTRUCT)MAKELONG(thePt.x, thePt.y);
      XorCsr(lpps->hdc, csrPt, theBrush);
      break;

   case WM_HIDECURSOR:
   case WM_TERMINATE:
      HideCsr(paintDC, hWnd, theBrush);
      csrPt.x = csrPt.y = -1;
      SetCursorOn();
      break;

   case WM_SHOWCURSOR:
      csrPt.x = csrPt.y = -1;
      SetCursorOff();
      break;

   /* setup drawing environment */
   case WM_LBUTTONDBLCLK:	// do this for fast pen drawing
   case WM_LBUTTONDOWN:
      cntr = 0;
      dir = 0;
      rcReturn.left = rcReturn.right = thePt.x;
      rcReturn.top = rcReturn.bottom = thePt.y;

      if(!(paintDC = GetDisplayDC(hWnd)))
         goto Error1;
      if(!(solidBrush = CreateSolidBrush(rgbColor[theForeg])))
         goto Error2;
      GetWindowRect(hWnd, &rcWind);
      SetBrushOrg(paintDC, rcWind.left-imageView.left,
            rcWind.top-imageView.top);
      hOldBrush = SelectObject(paintDC, solidBrush);
      SelectObject(paintDC, GetStockObject(NULL_PEN));

      GetAspct(theSize, &wid, &hgt);
      if(wid < 1)
         wid = 1;
      if(hgt < 1)
         hgt = 1;

      switch (theBrush) {
      case OVALbrush:
         ++wid;
         ++hgt;
         break;

      case HORZbrush:
         hgt = 1;
         break;

      case VERTbrush:
         wid = 1;
         break;

      default:
         break;
      }

      code = TrackTool(hWnd, DrawBrush, &rcReturn, &wParam, paintDC);

      XorCsr(paintDC, csrPt, theBrush);
#ifdef SPECIAL
      if(code == WM_RBUTTONDOWN)
         CopyFromWork(theBounds.left, theBounds.top,
               theBounds.right-theBounds.left+wid,
               theBounds.bottom-theBounds.top+hgt);
      else
#endif
         CopyToWork(theBounds.left, theBounds.top,
               theBounds.right-theBounds.left+wid,
               theBounds.bottom-theBounds.top+hgt);
      XorCsr(paintDC, csrPt, theBrush);

      if (hOldBrush)
         SelectObject(paintDC, hOldBrush);
      DeleteObject(solidBrush);
Error2:
      ReleaseDC(hWnd, paintDC);
Error1:
      break;

   case WM_MOUSEMOVE:
      if(!(paintDC = GetDisplayDC(hWnd)))
         return;
      XorCsr(paintDC, csrPt, theBrush);
      XorCsr(paintDC, csrPt = thePt, theBrush);
      ReleaseDC(hWnd, paintDC);
      break;
   }
}


