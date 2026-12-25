/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*							*
*	file:	PolyDP.c				*
*	system: PC Paintbrush for MS-Windows		*
*	descr:	rect draw proc				*
*	date:	03/16/87 @ 15:15			*
********************************************************/

#include "onlypbr.h"
#undef NOWINMESSAGES
#undef NORASTEROPS
#undef NOKEYSTATES

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"

extern int horzDotsMM, vertDotsMM;
extern POINT polyPts[];
extern RECT imageView;
extern int theTool, theSize, theForeg, theBackg;
extern DWORD *rgbColor;

#define POLYSLOP 2
static int numPts;

int FAR PASCAL DrawPoly(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   int dx, dy;

   if(wParam & MK_SHIFT) {
      dx = abs(lprBounds->right - lprBounds->left);
      dy = abs(lprBounds->bottom - lprBounds->top);

      if((long)horzDotsMM * dy < (long)vertDotsMM * dx/2) {
         dx = lprBounds->right - lprBounds->left;
         dy = 0;
      } else if((long)vertDotsMM * dx < (long)horzDotsMM * dy/2) {
         dy = lprBounds->bottom - lprBounds->top;
         dx = 0;
      } else if((long)horzDotsMM * dy < (long)vertDotsMM * dx) {
         dy = (int)((long)(lprBounds->bottom<lprBounds->top ? -dx : dx)
               *vertDotsMM/horzDotsMM);
         dx = lprBounds->right - lprBounds->left;
      } else {
         dx = (int)((long)(lprBounds->right<lprBounds->left ? -dy : dy)
               *horzDotsMM/vertDotsMM);
         dy = lprBounds->bottom - lprBounds->top;
      }
   } else {
      dx = lprBounds->right - lprBounds->left;
      dy = lprBounds->bottom - lprBounds->top;
   }

   polyPts[numPts].x = lprBounds->left + dx;
   polyPts[numPts].y = lprBounds->top + dy;

   MoveTo(dstDC, lprBounds->left, lprBounds->top);
   LineTo(dstDC, lprBounds->left + dx, lprBounds->top + dy);

   return(TRUE);
}

void PolyDP(HWND hWnd, unsigned message, unsigned wParam, POINT newPt)
{
   static BOOL drawing = FALSE;
   static BOOL bTerminated = TRUE;
   static HDC dstDC = NULL;
   static int nSavedDC;
   static RECT rcReturn;
   RECT rcWind;
   HPEN pen, hOldPen;
   HBRUSH brush, hOldBrush;

   switch(message) {
   case WM_LBUTTONDOWN:
      if(!drawing) {
         drawing = TRUE;

         if(!(dstDC = GetDisplayDC(hWnd)))
            return;
         nSavedDC = SaveDC(dstDC);

         SelectObject(dstDC, GetStockObject(WHITE_PEN));
         SetROP2(dstDC, R2_XORPEN);

         rcReturn.right = polyPts[0].x = newPt.x;
         rcReturn.bottom = polyPts[0].y = newPt.y;
         numPts = 1;
      }

      rcReturn.left = polyPts[numPts-1].x;
      rcReturn.top = polyPts[numPts-1].y;
      rcReturn.right = newPt.x;
      rcReturn.bottom = newPt.y;
      if(TrackTool(hWnd, DrawPoly, &rcReturn, &wParam, NULL)
            == WM_RBUTTONDOWN) {
         PolyDP(hWnd, WM_TERMINATE, wParam, newPt);
         return;
      }
      DrawPoly(dstDC, &rcReturn, wParam);
      ++numPts;

      if(numPts < MAXpts) {
         if(      polyPts[numPts-1].x >= polyPts[0].x - POLYSLOP
               && polyPts[numPts-1].x <= polyPts[0].x + POLYSLOP
               && polyPts[numPts-1].y >= polyPts[0].y - POLYSLOP
               && polyPts[numPts-1].y <= polyPts[0].y + POLYSLOP) {
            if(numPts == 2) {
               PolyDP(hWnd, WM_TERMINATE, wParam, newPt);
               break;
            } else {
               DrawPoly(dstDC, &rcReturn, wParam);
               --numPts;
            }
         } else
            break;
      }

      /* notice that we fall through once we hit MAXpts (without warning)
         or we click close enough to the point of origin */
   case WM_LBUTTONDBLCLK:
      if(!drawing)
         break;
      Polyline(dstDC, polyPts, numPts);

      GetWindowRect(hWnd, &rcWind);
      SetBrushOrg(dstDC, rcWind.left-imageView.left,
            rcWind.top-imageView.top);

      SetBkMode(dstDC, OPAQUE);
      SetROP2(dstDC, R2_COPYPEN);

      if(theTool == POLYFILLtool)
         brush = CreateSolidBrush(rgbColor[theForeg]);
      else
         brush = GetStockObject(NULL_BRUSH);
      if(!brush)
         goto Error2;
      hOldBrush = SelectObject(dstDC, brush);

      if(theSize > 0)
         pen = CreatePen(PS_INSIDEFRAME, theSize, 
            rgbColor[(theTool == POLYFRAMEtool) ? theForeg : theBackg]);
      else
         pen = GetStockObject(NULL_PEN);
      if(!pen)
         goto Error3;
      hOldPen = SelectObject(dstDC, pen);

      PBPolygon(dstDC, polyPts, numPts);

      if(hOldPen)
         SelectObject(dstDC, hOldPen);
      if(theSize > 0)
         DeleteObject(pen);
Error3:
      if(hOldBrush)
         SelectObject(dstDC, hOldBrush);
      if(theTool == POLYFILLtool)
         DeleteObject(brush);
Error2:

      drawing = FALSE;
      PolyDP(hWnd, WM_TERMINATE, wParam, newPt);
      break;

   case WM_RBUTTONDOWN:
   case WM_TERMINATE:
      if(drawing) {
         Polyline(dstDC, polyPts, numPts);
         drawing = FALSE;
      }

      if(dstDC) {
         RestoreDC(dstDC, nSavedDC);
         ReleaseDC(hWnd, dstDC);
         dstDC = NULL;
      }
      break;

   default:
      break;
   }
}

