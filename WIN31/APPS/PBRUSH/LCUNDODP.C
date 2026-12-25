/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*                                                       *
*   file:   LcUndoDP.c                                  *
*   system: PC Paintbrush for MS-Windows                *
*   descr:  local undo draw proc                        *
*   date:   04/01/87 @ 10:10                            *
*                                                       *
********************************************************/

#include "onlypbr.h"
#undef NOWINMESSAGES
#undef NOKERNEL
#undef NORASTEROPS

#include <windows.h>
#include "pbrush.h"

#define oldPt (*((LPPOINT)lprBounds  ))
#define newPt (*((LPPOINT)lprBounds+1))

extern HVBM hImageVBM;
extern RECT theBounds;
extern POINT csrPt;
extern POINT polyPts[];
extern int cursTool;
extern int paintWid, paintHgt;
extern RECT imageView;
extern int theTool, theSize;
extern int (*DrawProc)();
extern PROC dpArray[];
extern struct	csstat CursorStat;
extern LPSTR DrawCursor;

extern int cntr, dir, wid, hgt, halfWid, halfHgt;

int FAR PASCAL DrawLcUndo(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   int bitmapWid, bitmapHgt;
   HRGN hRgn;
   RECT r;

   if(01&cntr++)
      return(FALSE);

   XorCsr(dstDC, csrPt, BOXXcsr);
   csrPt = newPt;

   newPt.x -= halfWid;
   newPt.y -= halfHgt;

   ConstrainBrush(lprBounds, wParam, &dir);

   if(newPt.x >= oldPt.x) {
      r.left = oldPt.x;
      r.right = newPt.x + wid;
   } else {
      r.left = newPt.x;
      r.right = oldPt.x + wid;
   }
   if(newPt.y >= oldPt.y) {
      r.top = oldPt.y;
      r.bottom = newPt.y + hgt;
   } else {
      r.top = newPt.y;
      r.bottom = oldPt.y + hgt;
   }
   bitmapWid = r.right - r.left;
   bitmapHgt = r.bottom - r.top;

   PolyTo(NULL, oldPt, newPt, wid, hgt);
   if(!(hRgn = CreatePolygonRgn(polyPts, 6, WINDING)))
      goto Error1;
   SelectClipRgn(dstDC, hRgn);
   DeleteObject(hRgn);
   if(!(hRgn = CreateRectRgn(0, 0, paintWid, paintHgt)))
      goto Error2;

   VBitBlt(dstDC, r.left, r.top, bitmapWid, bitmapHgt, hImageVBM,
         imageView.left+r.left, imageView.top+r.top, SRCCOPY);

   SelectClipRgn(dstDC, hRgn);
   DeleteObject(hRgn);

Error2:
Error1:
   XorCsr(dstDC, csrPt, BOXXcsr);
   oldPt = newPt;

   return(TRUE);
}

void LcUndoDP(HWND hWnd, WORD code, WORD wParam, POINT thePt)
{
   RECT rcReturn;
   HDC paintDC;
   LPPAINTSTRUCT lpps;

   switch (code) {
   case WM_PAINT:
      lpps = (LPPAINTSTRUCT) MAKELONG(thePt.x, thePt.y);
      XorCsr(lpps->hdc, csrPt, BOXXcsr);
      break;

   case WM_HIDECURSOR:
      HideCsr(paintDC, hWnd, BOXXcsr);
      csrPt.x = csrPt.y = -1;
      SetCursorOn();
      break;

   case WM_SHOWCURSOR:
      csrPt.x = csrPt.y = -1;
      SetCursorOff();
      break;

   case WM_LBUTTONDOWN:
      GetAspct(-((theSize + 1) << 2), &wid, &hgt);
      halfWid = wid >> 1;
      halfHgt = hgt >> 1;

      cntr = 0;
      dir = 0;
      rcReturn.left = thePt.x - halfWid;
      rcReturn.top = thePt.y - halfHgt;
      rcReturn.right = thePt.x;
      rcReturn.bottom = thePt.y;

      code = TrackTool(hWnd, DrawLcUndo, &rcReturn, &wParam, NULL);

      SendMessage(hWnd, WM_HIDECURSOR, 0, 0L);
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
#ifdef SPECIAL
      SendMessage(hWnd, WM_SHOWCURSOR, 0, 0L);
      break;

   case WM_RBUTTONDOWN:
   case WM_TERMINATE:
      SendMessage(hWnd, WM_HIDECURSOR, 0, 0L);
#else
   case WM_TERMINATE:
      if(code == WM_TERMINATE)
         SendMessage(hWnd, WM_HIDECURSOR, 0, 0L);
#endif
      DrawProc = dpArray[theTool];
      cursTool = theTool;
      CursorStat.noted = FALSE;
      PbSetCursor(DrawCursor = szPbCursor(theTool));
      SendMessage(hWnd, WM_SHOWCURSOR, wParam, MAKELONG(thePt.x, thePt.y));
      SetCursor(LoadCursor(NULL, IDC_ARROW));
      break;

   case WM_MOUSEMOVE:
      if(!(paintDC = GetDisplayDC(hWnd)))
         return;
      XorCsr(paintDC, csrPt, BOXXcsr);
      XorCsr(paintDC, csrPt = thePt, BOXXcsr);
      ReleaseDC(hWnd, paintDC);
      break;
   }
}


