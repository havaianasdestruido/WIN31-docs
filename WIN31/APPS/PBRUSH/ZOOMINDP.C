/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*                                                       *
*   file:   ZoomInDP.c                                  *
*   system: PC Paintbrush for MS-Windows                *
*   descr:  zoom-in draw proc                           *
*   date:   03/20/87 @ 15:00                            *
********************************************************/

#include "onlypbr.h"
#undef NOWINMESSAGES
#undef NOKERNEL
#undef NOKEYSTATES
#undef NOMENUS
#undef NOMINMAX
#undef NORASTEROPS
#undef NOSCROLL
#undef NOSYSMETRICS

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"

extern BOOL drawing;
extern BOOL inMagnify, mouseFlag;
extern BOOL updateFlag;
extern DWORD *rgbColor;
extern HWND pbrushWnd[], mouseWnd;
extern int (*DrawProc)();
extern int cursTool;
extern int paintWid, paintHgt, zoomWid, zoomHgt, zoomAmount;
extern int theTool, theForeg, theBackg;
extern LPSTR DrawCursor;
extern POINT csrPt;
extern POINT viewOrg, viewExt;
extern PROC dpArray[];
extern RECT imageView, zoomView;
extern RECT pbrushRct[];
extern struct	csstat CursorStat;
extern int imageWid, imageHgt;

#ifdef DEBUG
extern WORD wGridLines;
#endif

extern HVBM hWorkVBM, hImageVBM;

static WORD ZoAcMe1[] = {EDITpasteFrom, MISCzoomIn, FILEshow, WINDOWtool,
      WINDOWpalette, MISCmousePos, -1};
static WORD ZoAcMe2[] = {0, 3, 5, -1};

void ZoomInDP(HWND hWnd, WORD code, WORD mouseKeys, POINT newPt)
{
   int i;
   HDC paintDC;
   LPPAINTSTRUCT lpps;
   HMENU hmenu;
   RECT rWind;

   switch(code) {
   case WM_PAINT:
      lpps = (LPPAINTSTRUCT )MAKELONG(newPt.x, newPt.y);
      XorCsr(lpps->hdc,csrPt,ZOOMINcsr);
      break;

   case WM_ZOOMACCEPT:
   case WM_ZOOMUNDO:
   case WM_RBUTTONDOWN:
   case WM_TERMINATE:
      DrawProc = dpArray[theTool];
      DrawCursor = szPbCursor(theTool);
      cursTool = theTool;
      PbSetCursor(DrawCursor);
      drawing = inMagnify = FALSE;
      CursorStat.noted = FALSE;

/* Reset the paint window */
      GetClientRect(pbrushWnd[PARENTid], &rWind);
      SendMessage(pbrushWnd[PARENTid], WM_SIZE,
            0, MAKELONG(rWind.right, rWind.bottom));
      GetClientRect(hWnd, &rWind);
      SendMessage(hWnd, WM_SIZE, 0, MAKELONG(rWind.right, rWind.bottom));
      InvalidateRect(hWnd, NULL, FALSE);
      SetScrollPos(hWnd, SB_HORZ, imageView.left, TRUE);
      SetScrollPos(hWnd, SB_VERT, imageView.top, TRUE);

      hmenu = GetMenu(pbrushWnd[PARENTid]);
      EnableMenuItem(hmenu, ZOOMundo, MF_GRAYED | MF_BYCOMMAND);
      EnableMenuItems(hmenu, ZoAcMe1, MF_ENABLED | MF_BYCOMMAND);
      EnableMenuItems(hmenu, ZoAcMe2, MF_ENABLED | MF_BYPOSITION);
      DrawMenuBar(pbrushWnd[PARENTid]);

      EnableWindow(pbrushWnd[TOOLid], TRUE);

/* FALL THROUGH */
   case WM_HIDECURSOR:
      HideCsr(paintDC, hWnd, ZOOMINcsr);
      SetCursorOn();
      break;

         /* initiate zoom in */
   case WM_LBUTTONUP:
      EnableWindow(pbrushWnd[TOOLid], TRUE);
      if(!(paintDC = GetDisplayDC(hWnd)))
         goto Error1;
      HideCsr(paintDC, hWnd, ZOOMINcsr);
      ReleaseDC(hWnd, paintDC);
Error1:
      if(CursorStat.captured) {
         ReleaseCapture();
         CursorStat.captured = FALSE;
      }
      inMagnify = TRUE;
      CalcWnds(NOCHANGEWINDOW, NOCHANGEWINDOW, NOCHANGEWINDOW, NOCHANGEWINDOW);
      zoomView.left = newPt.x;
      zoomView.right = zoomView.left + zoomWid;
      zoomView.top = newPt.y;
      zoomView.bottom = zoomView.top + zoomHgt;
      SetCursorOn();
      if(theTool == BRUSHtool) 
         PbSetCursor(IDC_ARROW);
      else {
/* theTool == ROLLERtool*/
         DrawCursor = szPbCursor(theTool);
         cursTool = theTool;
         PbSetCursor(DrawCursor = szPbCursor(theTool));
      }
      i = PAINTid;
      MoveWindow(pbrushWnd[i],pbrushRct[i].left, pbrushRct[i].top,
            pbrushRct[i].right - pbrushRct[i].left,
            pbrushRct[i].bottom - pbrushRct[i].top, TRUE);
      SendMessage(hWnd, WM_SIZE, 0, MAKELONG(paintWid, paintHgt));
      InvalidateRect(hWnd, NULL, FALSE);
      UpdateWindow(hWnd);
      break;

   case WM_SHOWCURSOR:
      csrPt.x = csrPt.y = -1;
      break;

            /* position cursor and possibly set magnified pixel */
   case WM_MOUSEMOVE:
      if(!(paintDC = GetDisplayDC(hWnd)))
         goto Error2;
      if((-1 == csrPt.x) && (-1 == csrPt.y))
         SetCursorOff();
      else 
         XorCsr(paintDC, csrPt, ZOOMINcsr);
      csrPt = newPt;
      csrPt.x = min(csrPt.x, paintWid - zoomWid);
      csrPt.y = min(csrPt.y, paintHgt - zoomHgt);
      XorCsr(paintDC, csrPt, ZOOMINcsr);
      ReleaseDC(hWnd, paintDC);
Error2:
      break;
   }
}

#define oldPt (*((LPPOINT)lprBounds  ))
#define newPt (*((LPPOINT)lprBounds+1))

static int dir;

int FAR PASCAL DrawZoomedIn(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   int dx, dy;
   static int cntr = 0;

   if(01&cntr++)
      return(FALSE);

   if(wParam & MK_SHIFT) {
      if(!dir) {
         dx = abs(newPt.x - oldPt.x);
         dy = abs(newPt.y - oldPt.y);

         if(dx > dy)
            dir = HORIZdir;
         else if(dy > dx)
            dir = VERTdir;
      }
      if(dir == HORIZdir)
         newPt.y = oldPt.y;
      else if(dir == VERTdir)
         newPt.x = oldPt.x;
   }

   PatBlt(dstDC, viewOrg.x + (newPt.x / zoomAmount),
         viewOrg.y + (newPt.y / zoomAmount), 1, 1, PATCOPY);
   if(newPt.x>=viewExt.x || newPt.y>=viewExt.y)
#ifdef DEBUG
      if(wGridLines == MF_UNCHECKED)
         StretchBlt(dstDC, newPt.x - newPt.x % zoomAmount,
               newPt.y - newPt.y % zoomAmount, zoomAmount, zoomAmount,
               dstDC, viewOrg.x + (newPt.x / zoomAmount),
               viewOrg.y + (newPt.y / zoomAmount), 1, 1, SRCCOPY);
      else
#endif
         StretchBlt(dstDC, newPt.x - newPt.x % zoomAmount,
               newPt.y - newPt.y % zoomAmount, zoomAmount-1, zoomAmount-1,
               dstDC, viewOrg.x + (newPt.x / zoomAmount),
               viewOrg.y + (newPt.y / zoomAmount), 1, 1, SRCCOPY);

   if(mouseFlag)
      SendMessage(mouseWnd,WM_MOUSEPOS,0,
            MAKELONG(zoomView.left + newPt.x / zoomAmount,
            zoomView.top + newPt.y / zoomAmount));

   return(TRUE);
}

#ifdef SPECIAL
int FAR PASCAL DrawZoomedInC(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   int ix, iy;
   static int cntr = 0;

   if(01&cntr++)
      return(FALSE);

   ix = paintWid;
   iy = paintHgt;
   if((ix + imageView.left) < imageWid)
      ix = min(ix + GetSystemMetrics(SM_CXVSCROLL), imageWid - imageView.left);
   if ((iy + imageView.top) < imageHgt)
      iy = min(iy + GetSystemMetrics(SM_CYHSCROLL), imageHgt - imageView.top);

   ix = ix - zoomHgt;
   iy = iy - zoomHgt;

   newPt.x = zoomView.left - oldPt.x + newPt.x;
   newPt.y = zoomView.top  - oldPt.y + newPt.y;
   if(newPt.x < 0)
      newPt.x = 0;
   if(newPt.y < 0)
      newPt.y = 0;
   if(newPt.x > ix)
      newPt.x = ix;
   if(newPt.y > iy)
      newPt.y = iy;

   VBitBlt(dstDC, viewOrg.x, viewOrg.y, zoomWid, zoomHgt,
         hWorkVBM, imageView.left+newPt.x, imageView.top+newPt.y, SRCCOPY);

   return(TRUE);
}
#endif

void ZoomedInDP(HWND hWnd, WORD code, WORD wParam, POINT thePt)
{
   int oldForeg, reason;
   HDC paintDC;
   HBITMAP brushBM;
   HBRUSH brush, oldBrush;
   RECT rcReturn, rWind;

   switch (code) {
   case WM_HIDECURSOR:
      break;

/* set magnified pixel to foreground or background color */
   case WM_RBUTTONDOWN:
      oldForeg = theForeg;
      theForeg = theBackg;
   case WM_LBUTTONDOWN:
      updateFlag = TRUE;

#ifdef SPECIAL
      if(code == WM_LBUTTONDOWN && (wParam & MK_CONTROL)) {
         rcReturn.left = rcReturn.right = thePt.x;
         rcReturn.top = rcReturn.bottom = thePt.y;

         reason = TrackTool(hWnd, DrawZoomedInC, &rcReturn, &wParam, NULL);
         if(reason != WM_RBUTTONDOWN) {
            zoomView.left = rcReturn.right;
            zoomView.top = rcReturn.bottom;
            zoomView.right = zoomView.left + zoomWid;
            zoomView.bottom = zoomView.top + zoomHgt;
            InvalidateRect(hWnd, NULL, FALSE);
         } else
            SendMessage(hWnd, WM_SCROLLVIEW, 0, 0L);
      } else
#endif
      if(theTool == ROLLERtool) {
#ifdef SPECIAL
         {
#else
         if(code == WM_LBUTTONDOWN) {
#endif
            RollerDP(hWnd, WM_LBUTTONDOWN, 0, thePt);
            InvalidateRect(hWnd, NULL, FALSE);
         }
      } else {
         dir = 0;
         rcReturn.left = rcReturn.right = thePt.x;
         rcReturn.top = rcReturn.bottom = thePt.y;

         if(!(paintDC = GetDisplayDC(hWnd)))
            goto Error1;
/* These next few lines create a pattern brush for paintDC */
         if(!(brushBM = CreatePatternBM(paintDC, rgbColor[theForeg])))
            goto Error2;
         if(!(brush = CreatePatternBrush(brushBM)))
            goto Error3;

         GetWindowRect(hWnd, &rWind);
         SetBrushOrg(paintDC,
               rWind.left+viewOrg.x-imageView.left-zoomView.left,
               rWind.top+viewOrg.y-imageView.top-zoomView.top);
         oldBrush = SelectObject(paintDC, brush);

         reason = TrackTool(hWnd, DrawZoomedIn, &rcReturn, &wParam, paintDC);

#ifdef SPECIAL
         if((code==WM_LBUTTONDOWN && reason==WM_RBUTTONDOWN) ||
               (code==WM_RBUTTONDOWN && reason==WM_LBUTTONDOWN)) {
            CopyFromWork(0, 0, 0, 0);
            InvalidateRect(hWnd, NULL, FALSE);
         } else
#endif
            CopyToWork(0, 0, 0, 0);

         if (oldBrush)
            SelectObject(paintDC, oldBrush);
         DeleteObject(brush);
Error3:
         DeleteObject(brushBM);
Error2:
         ReleaseDC(hWnd, paintDC);
Error1:
         ;
      }

      if(code == WM_RBUTTONDOWN)
         theForeg = oldForeg;
      break;

            /* magnify portion of screen */
   case WM_SCROLLDONE:
      InvalidateRect(hWnd,NULL,FALSE);
      UpdateWindow(hWnd);
      break;

            /* scroll view only */
   case WM_SCROLLVIEW:
      if(!(paintDC = GetDisplayDC(hWnd)))
         return;
      VBitBlt(paintDC, viewOrg.x, viewOrg.y, zoomWid, zoomHgt,
            hWorkVBM, imageView.left+zoomView.left,
            imageView.top+zoomView.top, SRCCOPY);
      ReleaseDC(hWnd,paintDC);
      break;

   case WM_SHOWCURSOR:
      csrPt.x = csrPt.y = -1;
      break;

   case WM_ZOOMACCEPT:
      PasteDownRect(0, 0, 0, 0);
      goto ZoomOut;

   case WM_ZOOMUNDO:
      UndoRect(0, 0, 0, 0);
ZoomOut:
      ZoomInDP(hWnd, code, wParam, thePt);
      break;

   default:
      break;
   }
}


