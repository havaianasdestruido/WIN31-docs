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
#define HNDSIZE 4

extern RECT imageView;
extern POINT polyPts[];
extern int theSize, theForeg;
extern DWORD *rgbColor;

int FAR PASCAL PtToHnd(POINT pt, REGISTER int nPts)
{
   int wid, hgt;

   GetAspct(-HNDSIZE, &wid, &hgt);

   for(--nPts; nPts>=0; --nPts)
      if(pt.x <= polyPts[nPts].x + wid
            && pt.x >= polyPts[nPts].x - wid
            && pt.y <= polyPts[nPts].y + hgt
            && pt.y >= polyPts[nPts].y - hgt)
         break;
   return(nPts);
}

void FAR PASCAL DrawHnds(HDC hDC, REGISTER int nPts)
{
   int wid, hgt;

   GetAspct(-HNDSIZE, &wid, &hgt);

   for(--nPts; nPts>=0; --nPts)
      PatBlt(hDC, polyPts[nPts].x-wid, polyPts[nPts].y-hgt, 2*wid, 2*hgt,
            DSTINVERT);
}

int FAR PASCAL IsPtOnPoly(POINT thePt, POINT thePts[], int nPts)
{
   int wid, hgt;
   long DX, DY;
   int temp;
   POINT savePt;

   GetAspct(-HNDSIZE, &wid, &hgt);

   for(nPts-=2; nPts>=0; --nPts) {
      if(thePt.x < min(thePts[nPts+1].x, thePts[nPts].x)-wid ||
            thePt.x > max(thePts[nPts+1].x, thePts[nPts].x)+wid ||
            thePt.y < min(thePts[nPts+1].y, thePts[nPts].y)-hgt ||
            thePt.y > max(thePts[nPts+1].y, thePts[nPts].y)+hgt)
         continue;

      DX = thePts[nPts+1].x - thePts[nPts].x;
      DY = thePts[nPts+1].y - thePts[nPts].y;
      if(!(DX | DY))
         continue;

      if(hgt*abs(DX) > wid*abs(DY)) {
         temp = thePt.y -
               (DY*thePt.x + DX*thePts[nPts].y - DY*thePts[nPts].x)/DX;
         if(abs(temp) <= hgt)
            break;
      } else {
         temp = thePt.x -
               (DX*thePt.y + DY*thePts[nPts].x - DX*thePts[nPts].y)/DY;
         if(abs(temp) <= wid)
            break;
      }
   }

   return(nPts);
}

BOOL NEAR PASCAL Curve(HDC dc, POINT *curvePt, unsigned numPts)
{
  REGISTER int i, segs;
  int count = MAXCVPTS+1;

  segs = max(5,(abs(curvePt[0].x - curvePt[1].x) + abs(curvePt[0].y -
	 curvePt[1].y) + abs(curvePt[1].x - curvePt[2].x) + abs(curvePt[1].y -
	 curvePt[2].y)) / 20);

   curvePt[count++] = curvePt[0];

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

   curvePt[count] = curvePt[numPts-1];

/* are we drawing the actual box or just the outline? */
   if(GetROP2(dc) == R2_COPYPEN)
      PBPolyline(dc, curvePt+MAXCVPTS+1, segs+1);
   else
      Polyline(dc, curvePt+MAXCVPTS+1, segs+1);

   return(segs);
}

int handle;

int FAR PASCAL DrawCurve(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   int i, dx, dy;

   dx = lprBounds->right  - lprBounds->left;
   dy = lprBounds->bottom - lprBounds->top;

   if(handle == 4) {
      for(i=0; i<4; ++i) {
         polyPts[i].x += dx;
         polyPts[i].y += dy;
      }
   } else {
      polyPts[handle].x += dx;
      polyPts[handle].y += dy;
   }

   lprBounds->left = lprBounds->right;
   lprBounds->top  = lprBounds->bottom;

   return(Curve(dstDC, polyPts, 4));
}

void CurveDP(HWND hWnd, unsigned message, unsigned wParam, POINT newPt)
{
   static BOOL drawing = FALSE;
   static HDC dstDC = NULL;
   static int nSavedDC;
   static RECT rcReturn;
   static int seg;
   RECT rcWind;
   HPEN pen, hOldPen;
   HBRUSH brush;

   switch(message) {
   case WM_LBUTTONDOWN:
      if(drawing && (handle = PtToHnd(newPt, 4)) < 0
         && !(handle = IsPtOnPoly(newPt, polyPts+5, seg) >= 0 ? 4 : 0)) {
            
         drawing = FALSE;
         DrawCurve(dstDC, &rcReturn, wParam);
         DrawHnds(dstDC, 4);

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
      }

      if(!drawing) {
         if(!(dstDC = GetDisplayDC(hWnd)))
            return;
         nSavedDC = SaveDC(dstDC);

         SelectObject(dstDC, GetStockObject(WHITE_PEN));
         SetROP2(dstDC, R2_XORPEN);

         polyPts[0] = polyPts[1] = polyPts[2] = polyPts[3] = newPt;

         handle = 3;
      } else {
         DrawCurve(dstDC, &rcReturn, wParam);
         DrawHnds(dstDC, 4);
      }

      rcReturn.left = rcReturn.right = newPt.x;
      rcReturn.top = rcReturn.bottom = newPt.y;
      if(TrackTool(hWnd, DrawCurve, &rcReturn, &wParam, dstDC)
            == WM_RBUTTONDOWN ||
            (!drawing && rcReturn.right == newPt.x
            && rcReturn.bottom == newPt.y)) {
         drawing = FALSE;
         CurveDP(hWnd, WM_TERMINATE, wParam, newPt);
         return;
      }

      if(!drawing) {
         drawing = TRUE;

         polyPts[1].x = polyPts[0].x*2/3 + polyPts[3].x/3;
         polyPts[1].y = polyPts[0].y*2/3 + polyPts[3].y/3;
         polyPts[2].x = polyPts[3].x*2/3 + polyPts[0].x/3;
         polyPts[2].y = polyPts[3].y*2/3 + polyPts[0].y/3;
      }

      seg = DrawCurve(dstDC, &rcReturn, wParam) + 1;
      DrawHnds(dstDC, 4);
      break;

   case WM_RBUTTONDOWN:
   case WM_TERMINATE:
      if(drawing) {
         DrawHnds(dstDC, 4);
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