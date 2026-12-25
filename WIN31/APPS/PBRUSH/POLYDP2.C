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

#define IDLE 0
#define STARTING 1
#define ADJUSTING 2
static int DrawMode = IDLE;

extern int horzDotsMM, vertDotsMM;
extern POINT polyPts[];
extern RECT imageView;
extern int theTool, theSize, theForeg, theBackg;
extern DWORD *rgbColor;

static int numPts;
extern int handle;

int FAR PASCAL PtToHnd(POINT pt, REGISTER int nPts);
void FAR PASCAL DrawHnds(HDC hDC, REGISTER int nPts);
int FAR PASCAL IsPtOnPoly(POINT thePt, POINT thePts[], int nPts);

int FAR PASCAL DrawPoly(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   int dx, dy;
   int i;

   dx = lprBounds->right - lprBounds->left;
   dy = lprBounds->bottom - lprBounds->top;

   if(handle > 0) {
      if(wParam & MK_SHIFT) {
         dx = abs(dx);
         dy = abs(dy);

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
      }

      polyPts[handle].x = lprBounds->left + dx;
      polyPts[handle].y = lprBounds->top + dy;

      Polyline(dstDC, polyPts+handle-1, DrawMode==STARTING ? 2 : 3);
   } else {
      for(i=0; i<=numPts+1; ++i) {
         polyPts[i].x += dx;
         polyPts[i].y += dy;
      }
      Polyline(dstDC, polyPts, numPts+1);

      lprBounds->left = lprBounds->right;
      lprBounds->top = lprBounds->bottom;
   }

   return(TRUE);
}

void PolyDP(HWND hWnd, WORD message, WORD wParam, POINT newPt)
{
   static HDC dstDC = NULL;
   static int nSavedDC;
   RECT rcReturn;
   RECT rcWind;
   HPEN pen, hOldPen;
   HBRUSH brush, hOldBrush;
   int i;

   switch(message) {
   case WM_LBUTTONDOWN:
      if(DrawMode == ADJUSTING) {
         DrawHnds(dstDC, numPts);

         if((handle = PtToHnd(newPt, numPts+1)) >= 0) {
            if((wParam&MK_CONTROL) && numPts > 2) {
               Polyline(dstDC, polyPts+handle-1, 3);
               for(i=(handle==numPts ? 0 : handle); i<=numPts; ++i)
                  polyPts[i] = polyPts[i+1];
               if(handle == numPts)
                  --handle;
               --numPts;
               if(handle == numPts || handle == 1) {
                  polyPts[numPts  ] = polyPts[0];
                  polyPts[numPts+1] = polyPts[1];
               }
               Polyline(dstDC, polyPts+handle-1, 2);

               DrawHnds(dstDC, numPts);
               return;
            }
            goto DoDrag;
         }

         if((handle = IsPtOnPoly(newPt, polyPts, numPts+1)) >= 0) {
            if((wParam&MK_CONTROL) && numPts < MAXpts - 2) {
               Polyline(dstDC, polyPts+handle, 2);
               for(i=numPts+1; i>handle; --i)
                  polyPts[i+1] = polyPts[i];
               polyPts[i+1] = newPt;
               ++numPts;
               if(!handle)
                  polyPts[numPts+1] = polyPts[1];
               Polyline(dstDC, polyPts+handle, 3);
               ++handle;
            } else {
               handle = -1;
            }
            goto DoDrag;
         }

         Polyline(dstDC, polyPts, numPts+1);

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

         DrawMode = IDLE;
         PolyDP(hWnd, WM_TERMINATE, wParam, newPt);
      }

      if(DrawMode == IDLE) {
         dstDC = GetDisplayDC(hWnd);
         DrawMode = STARTING;

         nSavedDC = SaveDC(dstDC);

         SelectObject(dstDC, GetStockObject(WHITE_PEN));
         SetROP2(dstDC, R2_XORPEN);

         polyPts[0] = newPt;
         numPts = 1;
      }

      handle = numPts;
      polyPts[numPts] = newPt;

DoDrag:
      if(handle > 0) {
         rcReturn.left = polyPts[handle-1].x;
         rcReturn.top = polyPts[handle-1].y;
         rcReturn.right = polyPts[handle].x;
         rcReturn.bottom = polyPts[handle].y;
      } else {
         rcReturn.left = rcReturn.right = newPt.x;
         rcReturn.top = rcReturn.bottom = newPt.y;
      }
      if(DrawMode == ADJUSTING)
         DrawPoly(dstDC, &rcReturn, 0);

      if(TrackTool(hWnd, DrawPoly, &rcReturn, &wParam, NULL)
            == WM_RBUTTONDOWN) {
         PolyDP(hWnd, WM_TERMINATE, wParam, newPt);
         return;
      }
      DrawPoly(dstDC, &rcReturn, wParam);

      if(DrawMode == ADJUSTING) {
         if(handle == numPts)
            polyPts[0] = polyPts[numPts];
         if(handle == 1)
            polyPts[numPts+1] = polyPts[1];
         DrawHnds(dstDC, numPts);
         break;
      }

      ++numPts;
      if(numPts < MAXpts-2) {
         if(PtToHnd(polyPts[numPts-1], 1) >= 0) {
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
      if(DrawMode != STARTING)
         break;

      DrawMode = ADJUSTING;
      DrawHnds(dstDC, numPts);
      polyPts[numPts  ] = polyPts[0];
      polyPts[numPts+1] = polyPts[1];

      Polyline(dstDC, polyPts+numPts-1, 2);
      break;

   case WM_RBUTTONDOWN:
   case WM_TERMINATE:
      if(DrawMode == ADJUSTING) {
         DrawHnds(dstDC, numPts);
         ++numPts;
      }

      if(DrawMode) {
         Polyline(dstDC, polyPts, numPts);
         DrawMode = IDLE;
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