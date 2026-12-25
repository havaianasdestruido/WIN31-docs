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

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"

extern RECT imageView;
extern int theTool, theSize, theForeg, theBackg;
extern DWORD *rgbColor;

int FAR PASCAL DrawRect(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   RECT rcTemp;

   rcTemp = *lprBounds;
   ConstrainRect(&rcTemp, NULL, wParam);

   /* are we drawing the actual box or just the outline? */
   if(GetROP2(dstDC) == R2_COPYPEN)
      PBRectangle(dstDC, rcTemp.left, rcTemp.top, rcTemp.right, rcTemp.bottom);
   else
      Rectangle(dstDC, rcTemp.left, rcTemp.top, rcTemp.right, rcTemp.bottom);

   return(TRUE);
}

void RectDP(HWND hWnd, unsigned message, unsigned wParam, POINT newPt)
{
   HDC dstDC;
   RECT rcReturn, rcWind;
   HPEN pen, hOldPen;
   HBRUSH brush, hOldBrush;
   int nSavedDC;

   if(message == WM_LBUTTONDOWN) {
      rcReturn.left = rcReturn.right = newPt.x;
      rcReturn.top = rcReturn.bottom = newPt.y;
      if(TrackTool(hWnd, DrawRect, &rcReturn, &wParam, NULL)
            != WM_RBUTTONDOWN) {
         if(!(dstDC = GetDisplayDC(hWnd)))
            goto Error1;
         nSavedDC = SaveDC(dstDC);
         GetWindowRect(hWnd, &rcWind);
         SetBrushOrg(dstDC, rcWind.left-imageView.left,
               rcWind.top-imageView.top);

         SetBkMode(dstDC, OPAQUE);
         SetROP2(dstDC, R2_COPYPEN);

         if(theTool == RECTFILLtool)
            brush = CreateSolidBrush(rgbColor[theForeg]);
         else
            brush = GetStockObject(NULL_BRUSH);
         if(!brush)
            goto Error2;
         hOldBrush = SelectObject(dstDC, brush);

         if(theSize > 0)
            pen = CreatePen(PS_INSIDEFRAME, theSize, 
               rgbColor[(theTool == RECTFRAMEtool) ? theForeg : theBackg]);
         else
            pen = GetStockObject(NULL_PEN);
         if(!pen)
            goto Error3;
         hOldPen = SelectObject(dstDC, pen);

         DrawRect(dstDC, &rcReturn, wParam);

         if(hOldPen)
            SelectObject(dstDC, hOldPen);
         if(theSize > 0)
            DeleteObject(pen);
Error3:
         if(hOldBrush)
            SelectObject(dstDC, hOldBrush);
         if(theTool == RECTFILLtool)
            DeleteObject(brush);
Error2:
         RestoreDC(dstDC, nSavedDC);
         ReleaseDC(hWnd, dstDC);
Error1:
         ;
      }
   }
}

