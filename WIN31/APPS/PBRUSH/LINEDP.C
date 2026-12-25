/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*							*
*	file:	LineDP.c				*
*	system: PC Paintbrush for MS-Windows		*
*	descr:	line draw proc				*
*	date:	03/16/87 @ 15:15			*
********************************************************/

#include "onlypbr.h"
#undef NORASTEROPS
#undef NOWINMESSAGES
#undef NOKEYSTATES

#include <windows.h>
#include "pbrush.h"

extern RECT imageView;
extern DWORD *rgbColor;
extern int horzDotsMM, vertDotsMM;
extern int theSize, theForeg;

int FAR PASCAL DrawLine(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   int dx, dy;
   BOOL bFinal;

   /* are we drawing the actual line or just the outline? */
   bFinal = (GetROP2(dstDC) == R2_COPYPEN);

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

#ifdef SPECIAL
   if(wParam & MK_CONTROL) {
      if (bFinal) {
         PBMoveTo(dstDC, lprBounds->left - dx, lprBounds->top - dy);
         PBLineTo(dstDC, lprBounds->left + dx, lprBounds->top + dy);
      } else {
         MoveTo(dstDC, lprBounds->left - dx, lprBounds->top - dy);
         LineTo(dstDC, lprBounds->left + dx, lprBounds->top + dy);
      }
   } else {
#endif
      if (bFinal) {
         PBMoveTo(dstDC, lprBounds->left, lprBounds->top);
         PBLineTo(dstDC, lprBounds->left + dx, lprBounds->top + dy);
      } else {
         MoveTo(dstDC, lprBounds->left, lprBounds->top);
         LineTo(dstDC, lprBounds->left + dx, lprBounds->top + dy);
      }
#ifdef SPECIAL
   }
#endif

   return(TRUE);
}

void LineDP(HWND hWnd, WORD message, WORD wParam, POINT newPt)
{
   HDC dstDC;
   RECT rcReturn, rcWind;
   HPEN pen, hOldPen;
   int nSavedDC;

   if(message == WM_LBUTTONDOWN) {
      rcReturn.left = rcReturn.right = newPt.x;
      rcReturn.top = rcReturn.bottom = newPt.y;

      message = TrackTool(hWnd, DrawLine, &rcReturn, &wParam, NULL);

      if(message!=WM_RBUTTONDOWN && message!=WM_TERMINATE) {
         if(!(dstDC = GetDisplayDC(hWnd)))
            goto Error1;

         nSavedDC = SaveDC(dstDC);
         GetWindowRect(hWnd, &rcWind);
         SetBrushOrg(dstDC, rcWind.left-imageView.left,
               rcWind.top-imageView.top);

         SetROP2(dstDC, R2_COPYPEN);
         if(!(pen = CreatePen(PS_INSIDEFRAME, theSize, rgbColor[theForeg])))
            goto Error2;
         hOldPen = SelectObject(dstDC, pen);

         DrawLine(dstDC, &rcReturn, wParam);

         if(hOldPen)
            SelectObject(dstDC, hOldPen);
         DeleteObject(pen);
Error2:
         RestoreDC(dstDC, nSavedDC);
         ReleaseDC(hWnd, dstDC);
Error1:
         ;
      }
   }
}


