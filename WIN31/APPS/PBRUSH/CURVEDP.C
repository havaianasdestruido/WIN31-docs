/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*							*
*	file:	RectDP.c				*
*	system: PC Paintbrush for MS-Windows		*
*	descr:	rect draw proc				*
*	date:	03/16/87 @ 15:15			*
********************************************************/

#include "onlypbr.h"
#undef NOWINMESSAGES
#undef NORASTEROPS
#undef NOMINMAX

#include <windows.h>
#include "pbrush.h"

#define MAXCVPTS 4

extern RECT imageView;
extern POINT polyPts[];
extern int theSize, theForeg;
extern DWORD *rgbColor;

Curve(HDC dc, POINT *curvePt, unsigned numPts)
{
  REGISTER int i, segs;
  int count = MAXCVPTS;

  segs = max(5,(abs(curvePt[0].x - curvePt[1].x) + abs(curvePt[0].y -
	 curvePt[1].y) + abs(curvePt[1].x - curvePt[2].x) + abs(curvePt[1].y -
	 curvePt[2].y)) / 20);

   curvePt[count++] = curvePt[0];

   if(numPts == 3) {
      for(i=1; i<segs; ++i, ++count) {
           curvePt[count].x = (int)(((long)curvePt[0].x*(segs-i)*(segs-i)
                     + 2*(long)curvePt[1].x*(segs-i)*i
                     + (long)curvePt[2].x*i*i)/((long)segs*segs));

           curvePt[count].y = (int)(((long)curvePt[0].y*(segs-i)*(segs-i)
                     + 2*(long)curvePt[1].y*(segs-i)*i
                     + (long)curvePt[2].y*i*i)/((long)segs*segs));
      }
   } else if(numPts == 4) {
      for(i=1; i<segs; ++i, ++count) {
           curvePt[count].x = (int)(((long)curvePt[0].x*(segs-i)*(segs-i)*(segs-i)
                     + 3*(long)curvePt[1].x*(segs-i)*(segs-i)*i
                     + 3*(long)curvePt[2].x*(segs-i)*i*i
                     + (long)curvePt[3].x*i*i*i)/((long)segs*segs*segs));

           curvePt[count].y = (int)(((long)curvePt[0].y*(segs-i)*(segs-i)*(segs-i)
                     + 3*(long)curvePt[1].y*(segs-i)*(segs-i)*i
                     + 3*(long)curvePt[2].y*(segs-i)*i*i
                     + (long)curvePt[3].y*i*i*i)/((long)segs*segs*segs));
      }
   } else
      return(FALSE);

   curvePt[count] = curvePt[numPts-1];

/* are we drawing the actual box or just the outline? */
   if(GetROP2(dc) == R2_COPYPEN)
      PBPolyline(dc, curvePt+MAXCVPTS, segs+1);
   else
      Polyline(dc, curvePt+MAXCVPTS, segs+1);

   return(TRUE);
}

static int numPts;

int FAR PASCAL DrawCurve(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   if(numPts == 2) {
      polyPts[1].x = lprBounds->right;
      polyPts[1].y = lprBounds->bottom;

      MoveTo(dstDC, polyPts[0].x, polyPts[0].y);
      return(LineTo(dstDC, polyPts[1].x, polyPts[1].y));
   } else {
      polyPts[numPts-2].x = lprBounds->right;
      polyPts[numPts-2].y = lprBounds->bottom;

      return(Curve(dstDC, polyPts, numPts));
   }
}

void CurveDP(HWND hWnd, unsigned message, unsigned wParam, POINT newPt)
{
   static BOOL drawing = FALSE;
   static HDC dstDC = NULL;
   static int nSavedDC;
   static RECT rcReturn;
   RECT rcWind;
   HPEN pen, hOldPen;

   switch(message) {
   case WM_LBUTTONDOWN:
      if(!drawing) {
         if(!(dstDC = GetDisplayDC(hWnd)))
            return;
         nSavedDC = SaveDC(dstDC);

         drawing = TRUE;

         SelectObject(dstDC, GetStockObject(WHITE_PEN));
         SetROP2(dstDC, R2_XORPEN);

         polyPts[0] = newPt;
         numPts = 1;
      } else {
         DrawCurve(dstDC, &rcReturn, wParam);
      }

      polyPts[numPts] = polyPts[numPts-1];
      polyPts[numPts-1] = newPt;
      ++numPts;

      rcReturn.left = rcReturn.right = newPt.x;
      rcReturn.top = rcReturn.bottom = newPt.y;
      if(TrackTool(hWnd, DrawCurve, &rcReturn, &wParam, dstDC) == WM_RBUTTONDOWN) {
         drawing = FALSE;
         CurveDP(hWnd, WM_TERMINATE, wParam, newPt);
         return;
      }

      if(numPts >= MAXCVPTS) {
         drawing = FALSE;

         GetWindowRect(hWnd, &rcWind);
         SetBrushOrg(dstDC, rcWind.left-imageView.left,
               rcWind.top-imageView.top);

         SetBkMode(dstDC, OPAQUE);
         SetROP2(dstDC, R2_COPYPEN);

         if(!(pen = CreatePen(PS_INSIDEFRAME, theSize, rgbColor[theForeg])))
            goto Error1;
         hOldPen = SelectObject(dstDC, pen);
         DrawCurve(dstDC, &rcReturn, wParam);

         if (hOldPen)
            SelectObject(dstDC, hOldPen);
         DeleteObject(pen);
Error1:
         CurveDP(hWnd, WM_TERMINATE, wParam, newPt);
      } else
         DrawCurve(dstDC, &rcReturn, wParam);
      break;

   case WM_RBUTTONDOWN:
   case WM_TERMINATE:
      if(drawing) {
         DrawCurve(dstDC, &rcReturn, wParam) != 0;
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
