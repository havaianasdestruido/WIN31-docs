/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*                     *
*   file:   ZoomOtWP.c            *
*   system: PC Paintbrush for MS-Windows      *
*   descr:   window proc for zoom out      *
*   date:   04/02/87 @ 10:40         *
*   date:   08/08/87 @ 10:40pm  MSZ         *
********************************************************/

#include "onlypbr.h"
#undef NOCLIPBOARD
#undef NOKERNEL
#undef NOLSTRING
#undef NOMB
#undef NOMENUS
#undef NOMINMAX
#undef NORASTEROPS
#undef NOVIRTUALKEYCODES
#undef NOWINMESSAGES
#undef NOSHOWWINDOW
#undef NOSYSCOMMANDS
#undef NOWINOFFSETS

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"
#include "fixedpt.h"

extern BITMAPFILEHEADER_VER1 BitmapHeader;
extern BOOL drawing;
extern BOOL imageFlag;
extern BOOL mouseFlag, bZoomedOut;
extern BOOL TerminateKill;
extern char fileName[], clipName[], tempName[];
extern DHDR imageHdr;
extern DWORD *rgbColor;
extern HDC pickDC;
extern HBITMAP pickBM;
extern HWND pbrushWnd[], mouseWnd;
extern HWND zoomOutWnd;
extern int (*DrawProc)();
extern int cursTool;
extern int DlgCaptionNo;
extern int imageWid, imageHgt, imagePlanes, imagePixels;
extern int pickWid, pickHgt;
extern int theTool, theBackg;
extern int theSize;
extern LPSTR DrawCursor;
extern PROC dpArray[];
extern WORD wFileType;
extern HPALETTE hPalette;
extern RECT imageRect;
extern HDC printDC;
extern HWND hDlgPrint;

#define NOSOURCE 0
#define CLIPBOARD 1
#define PICKDC 2
#define PASTEFILE 3
#define SCREEN 4

extern HVBM hWorkVBM, hImageVBM;
extern int copies, quality;

BOOL MyPtInRect(lprect, pt)
LPRECT lprect;
POINT pt;
{
   return(pt.x >= lprect->left && pt.x <= lprect->right && 
         pt.y >= lprect->top && pt.y <= lprect->bottom);
}

void ClipPointToRect(lppt, lprect)
LPPOINT lppt;
LPRECT lprect;
{
   lppt->x = min(lppt->x, lprect->right);
   lppt->x = max(lppt->x, lprect->left);
   lppt->y = min(lppt->y, lprect->bottom);
   lppt->y = max(lppt->y, lprect->top);
}

static int zoomWid, zoomHgt;

void ComputeZoomRect(LPRECT lprWind, LPRECT lprZoom)
{
   if (NGTN(NDivI(ToN(lprWind->right-lprWind->left), imageWid), 
             NDivI(ToN(lprWind->bottom-lprWind->top), imageHgt))) {
      zoomHgt = lprWind->bottom - lprWind->top;
      zoomWid = ROUND(NDivI(NMulI(ToN(zoomHgt), imageWid), imageHgt));
      lprZoom->top = 0;
      lprZoom->left = ((lprWind->right - lprWind->left) - zoomWid) >> 1;
   } else {
      zoomWid = lprWind->right -lprWind->left;
      zoomHgt = ROUND(NDivI(NMulI(ToN(zoomWid), imageHgt), imageWid));
      lprZoom->left = 0;
      lprZoom->top = ((lprWind->bottom-lprWind->top) - zoomHgt) >> 1;
   }

   lprZoom->right = lprZoom->left + zoomWid;
   lprZoom->bottom = lprZoom->top + zoomHgt;
}

static POINT startpt, endpt, pImgStart, pImgEnd;
extern BOOL IsConstrained;
RECT zoomRect;

int FAR PASCAL DrawPaste(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   REGISTER int dx, dy;
   RECT rcTemp, rcZoom;
   HBRUSH hBrush, hOldBrush;

   if(!IsConstrained) {
      GetClientRect(zoomOutWnd, &rcTemp);
      ComputeZoomRect(&rcTemp, &zoomRect);
      rcZoom = zoomRect;

      ClipPointToRect((LPPOINT)lprBounds  , &rcZoom);
      ClipPointToRect((LPPOINT)lprBounds+1, &rcZoom);

      ClientToScreen(zoomOutWnd, (LPPOINT) &rcZoom);
      ClientToScreen(zoomOutWnd, ((LPPOINT) &rcZoom) + 1);
      ClipCursor(&rcZoom);

      IsConstrained = TRUE;
   }

   dx = lprBounds->right - lprBounds->left;
   dy = lprBounds->bottom - lprBounds->top;

   startpt.x += dx;
   startpt.y += dy;
   endpt.x += dx;
   endpt.y += dy;

   lprBounds->left = lprBounds->right;
   lprBounds->top = lprBounds->bottom;

   Rectangle(dstDC, startpt.x, startpt.y, endpt.x, endpt.y);

   SetBkColor(dstDC, RGB(255, 255, 255));
   if(!(hBrush = CreateHatchBrush(HS_DIAGCROSS, RGB(0, 0, 0))))
      goto Error1;
   if(!(hOldBrush = SelectObject(dstDC, hBrush)))
      goto Error2;
   PatBlt(dstDC, startpt.x, startpt.y,
         endpt.x-startpt.x, endpt.y-startpt.y, ROP_DPnx);
   SelectObject(dstDC, hOldBrush);
Error2:
   DeleteObject(hBrush);
Error1:

   return(TRUE);
}


long FAR PASCAL ZoomOtWP(hWnd,message,wParam,lParam)
HWND hWnd;
WORD message,wParam;
LONG lParam;
{
   static BOOL cutmade;
   static int nClipSource, nPickWidth, nPickHeight;
   static HBITMAP ZpickBM;
   static HDC ZpickDC;
   static NUM widRatio, hgtRatio;
   static WORD twFileType = BITMAPFILE;
   static BOOL IsArrow;

   int error;
   int i, width, height;
   PAINTSTRUCT ps;
   HCURSOR oldCsr;
   RECT r, bitmaprect;
   HMENU hMenu;
   HDC hdc, toolDC, clipbDC=NULL, hParentDC;
   HBITMAP clipbBM, oldBM;
   HANDLE clipbMF, clipbText;
   HBRUSH hcutbrush, oldBrush;
   BITMAP bitmap;
   HPALETTE hOldPalette;
   RECT rWind;

   if(IsWindow(pbrushWnd[PARENTid]))
      hMenu = GetMenu(pbrushWnd[PARENTid]);
   else {
      if(cutmade && nClipSource == PICKDC) {
         DeleteDC(ZpickDC);
         DeleteObject(ZpickBM);
      }
      nClipSource = NOSOURCE;

      return(DefWindowProc(hWnd,message,wParam,lParam));
   }

   switch(message) {
   case WM_KEYDOWN:
      if(wParam == VK_ESCAPE) {
         SendMessage(hWnd, WM_COMMAND, EDITundo, 0l);
         bZoomedOut = FALSE;
         DrawProc = dpArray[theTool];
         DrawCursor = szPbCursor(theTool);
         cursTool = theTool;
         drawing = FALSE;
         DestroyWindow(hWnd);

	 if (printDC && !hDlgPrint)
	   {
	     DeleteDC(printDC);
	     printDC = NULL;
	   }
         break;
      }
/* fall through if not ESCAPE key */
   case WM_KEYUP:
      SendMessage(pbrushWnd[PARENTid], message, wParam, lParam);
      break;

   case WM_COMMAND:
      switch(wParam) {
      case ZOOMaccept:
         imageFlag = TRUE;

         r.right = max(startpt.x, endpt.x);
         r.left = min(startpt.x, endpt.x);
         r.top = min(startpt.y, endpt.y);
         r.bottom = max(startpt.y, endpt.y);

         bitmaprect.top  = (int) ( ((long) (r.top - zoomRect.top) *
               imageHgt) /   zoomHgt);
         bitmaprect.right  = (int) ( ((long) (r.right - zoomRect.left) *
               imageHgt) /   zoomHgt);
         bitmaprect.left  = (int) ( ((long) (r.left - zoomRect.left) *
               imageHgt) /   zoomHgt);
         bitmaprect.bottom  = (int) ( ((long) (r.bottom - zoomRect.top) *
               imageHgt) /   zoomHgt);

         width = bitmaprect.right - bitmaprect.left;
         height = bitmaprect.bottom - bitmaprect.top;

         if(cutmade) {
            switch(nClipSource) {
            case PICKDC:
               VBitBlt(hWorkVBM, bitmaprect.left, bitmaprect.top,
                     nPickWidth, nPickHeight, ZpickDC, 0, 0, SRCCOPY);
               VBitBlt(hImageVBM, bitmaprect.left, bitmaprect.top,
                     nPickWidth, nPickHeight, ZpickDC, 0, 0, SRCCOPY);
               InvalidateRect(hWnd, &r, TRUE);
               break;

            case CLIPBOARD:
               if(!OpenClipboard(hWnd)) {
                  PbrushOkError(IDSNoClipboard, MB_ICONEXCLAMATION);
                  break;
               } 
               if (!(clipbBM = GetClipboardData(CF_BITMAP)) &&
                  !(clipbMF = GetClipboardData(CF_METAFILEPICT))) {
                  CloseClipboard();
                  PbrushOkError(IDSNoClipboardFormat, MB_ICONEXCLAMATION);
                  break;
               }
               
               if (hParentDC = GetDisplayDC(pbrushWnd[PARENTid]))
               {
                   clipbDC = CreateCompatibleDC(hParentDC);
                   ReleaseDC(pbrushWnd[PARENTid], hParentDC);
               }

               if (!clipbDC) {
                  CloseClipboard();
                  PbrushOkError(IDSNoDC, MB_ICONEXCLAMATION);
                  break;
               } 

               if (hPalette) {
                  SelectPalette(clipbDC, hPalette, 0);
                  RealizePalette(clipbDC);
               }
               if (clipbBM)
                   oldBM = SelectObject(clipbDC, clipbBM);
               else /* metafile */
               {
                  RECT Rect;

                  Rect.left = Rect.top = 0;
                  Rect.right = nPickWidth; Rect.bottom = nPickHeight;
                  clipbBM = CreateBitmap(nPickWidth, nPickHeight, imagePlanes, imagePixels, NULL);
                  oldBM = SelectObject(clipbDC, clipbBM);
                  PlayMetafileIntoDC(clipbMF, &Rect, clipbDC);
               }
               VBitBlt(hWorkVBM, bitmaprect.left, bitmaprect.top,
                     nPickWidth, nPickHeight, clipbDC, 0, 0, SRCCOPY);
               VBitBlt(hImageVBM, bitmaprect.left, bitmaprect.top,
                     nPickWidth, nPickHeight, clipbDC, 0, 0, SRCCOPY);
               SelectObject(clipbDC, oldBM);
               if (clipbMF)
                   DeleteObject(clipbBM);
               DeleteDC(clipbDC);
               InvalidateRect(hWnd, &r, TRUE);

               CloseClipboard();
               break;

            default:
               break;
            }
         }

         EnableMenuItem(hMenu, ZOOMundo, MF_GRAYED | MF_BYCOMMAND);
         ChangeCutCopy(hMenu, MF_GRAYED | MF_BYCOMMAND);
         EnableMenuItem(hMenu, EDITpasteFrom, MF_ENABLED | MF_BYCOMMAND);

         break;

      case EDITundo:
         if(cutmade) {
            hdc = GetDisplayDC(hWnd);
            SetROP2(hdc, R2_XORPEN);
            SelectObject(hdc, GetStockObject(WHITE_PEN));
            SelectObject(hdc, GetStockObject(NULL_BRUSH));
            IsConstrained = TRUE;
            r.left = r.top = r.right = r.bottom = 0;
            if(nClipSource == NOSOURCE)
               Rectangle(hdc, startpt.x, startpt.y, endpt.x, endpt.y);
            else
               DrawPaste(hdc, &r, 0);
            ReleaseDC(hWnd, hdc);
         }

         r.right = max(startpt.x, endpt.x);
         r.left = min(startpt.x, endpt.x);
         r.top = min(startpt.y, endpt.y);
         r.bottom = max(startpt.y, endpt.y);

         startpt.x = startpt.y = endpt.x = endpt.y = 0;
         pImgStart.x = pImgStart.y = pImgEnd.x = pImgEnd.y = 0;
         if(cutmade && nClipSource == PICKDC) {
            DeleteDC(ZpickDC);
            DeleteObject(ZpickBM);
         }

         cutmade = FALSE;
         nClipSource = NOSOURCE;

         EnableMenuItem(hMenu, ZOOMundo, MF_GRAYED | MF_BYCOMMAND);
         ChangeCutCopy(hMenu, MF_GRAYED | MF_BYCOMMAND);
         EnableMenuItem(hMenu, EDITpasteFrom, MF_ENABLED | MF_BYCOMMAND);

         UpdateWindow(hWnd);
         break;

      default:
         break;
      }
      break;

   case WM_PASTEFROM:
      SendMessage(hWnd, WM_COMMAND, EDITundo, 0l);

      ZpickDC = pickDC;
      ZpickBM = pickBM;
      nPickWidth = pickWid;
      nPickHeight = pickHgt;
      nClipSource = PICKDC;

      pickDC = pickBM = NULL;
      FreePick();

      startpt.x = zoomRect.left;
      startpt.y = zoomRect.top;
      endpt.x =ROUND(IDivN(pickWid, widRatio)) + zoomRect.left;
      endpt.y =ROUND(IDivN(pickHgt, hgtRatio)) + zoomRect.top;
      pImgStart.x = pImgStart.y = 0;
      pImgEnd.x = pickWid;
      pImgEnd.y = pickHgt;
      cutmade = TRUE;

      hdc = GetDisplayDC(hWnd);
      SetROP2(hdc, R2_XORPEN);
      SelectObject(hdc, GetStockObject(WHITE_PEN));
      SelectObject(hdc, GetStockObject(NULL_BRUSH));
      IsConstrained = TRUE;
      r.left = r.top = r.right = r.bottom = 0;
      DrawPaste(hdc, &r, 0);
      ReleaseDC(hWnd, hdc);

      EnableMenuItem(hMenu, ZOOMundo, MF_ENABLED | MF_BYCOMMAND);
      ChangeCutCopy(hMenu, MF_GRAYED | MF_BYCOMMAND);
      EnableMenuItem(hMenu, EDITpasteFrom, MF_GRAYED | MF_BYCOMMAND);
      break;

   case WM_COPYTO:
      r.right = max(startpt.x, endpt.x);
      r.left = min(startpt.x, endpt.x);
      r.top = min(startpt.y, endpt.y);
      r.bottom = max(startpt.y, endpt.y);

      bitmaprect.top  = (int)  ( ((long) (r.top - zoomRect.top) *
            imageHgt) /   zoomHgt);
      bitmaprect.right  =(int) ( ((long) (r.right - zoomRect.left) *
            imageHgt) /   zoomHgt);
      bitmaprect.left  =(int) ( ((long) (r.left - zoomRect.left) *
            imageHgt) /   zoomHgt);
      bitmaprect.bottom  = (int) ( ((long) (r.bottom - zoomRect.top) *
            imageHgt) /   zoomHgt);

      width = bitmaprect.right - bitmaprect.left;
      height = bitmaprect.bottom - bitmaprect.top;

      if(!IsRectEmpty(&r)) {
            /* remove the pick area and save undoish
               so that a repaint succeeds   */
            /* this does the dlg box, and then
               makes sure no terminate took place in between */
         TerminateKill = FALSE;
         if(DoFileDialog(SAVEBOX, pbrushWnd[PARENTid])) {
            lstrcpy(tempName,fileName);
            lstrcpy(fileName, clipName);
            if (wFileType == BITMAPFILE ||
                  wFileType == BITMAPFILE4 ||
                  wFileType == BITMAPFILE8 ||
                  wFileType == BITMAPFILE24)
               SaveBitmapFile(hWnd, bitmaprect.left,bitmaprect.top,
                     width, height, NULL);
            else
               SaveImg(hWnd,bitmaprect.left,bitmaprect.top,
                     width, height, (width /8 ) + (width %8 ? 1: 0),
                     NULL);
            lstrcpy(fileName, tempName);
         }
         TerminateKill = TRUE;
      }

      SendMessage(hWnd, WM_COMMAND, EDITundo, 0l);

      EnableMenuItem(hMenu, ZOOMundo, MF_GRAYED | MF_BYCOMMAND);
      ChangeCutCopy(hMenu, MF_GRAYED | MF_BYCOMMAND);
      EnableMenuItem(hMenu, EDITpasteFrom, MF_ENABLED | MF_BYCOMMAND);
      break;

   case WM_PASTE:
      SendMessage(hWnd, WM_COMMAND, EDITundo, 0l);

      if(!OpenClipboard(hWnd)) {
         PbrushOkError(IDSNoClipboardFormat, MB_ICONEXCLAMATION);
         goto Error2_1;
      }
      if((!(clipbBM = GetClipboardData(CF_BITMAP)) &&
          !(clipbMF = GetClipboardData(CF_METAFILEPICT)) &&
          !(clipbText = GetClipboardData(CF_TEXT))) ||
         !(hdc = GetDisplayDC(hWnd))){
         PbrushOkError(IDSNoClipboard, MB_ICONEXCLAMATION);
         goto Error2_2;
      }

      if (!clipbBM && !clipbMF && clipbText)
      {
         ReleaseDC(hWnd, hdc);
         SimpleMessage(IDSTextPasteMsgZoomed, "", MB_OK);
         goto Error2_2;
      }
      
      cutmade = TRUE;

      if (clipbBM)
      {
          GetObject(clipbBM, sizeof(BITMAP),(LPSTR)&bitmap);
          nPickHeight = bitmap.bmHeight;
          nPickWidth = bitmap.bmWidth;
      }
      else /* clipbMF */
      {
         if (!GetMFDimensions(clipbMF, hdc, &nPickWidth, &nPickHeight))
         {
             ReleaseDC(hWnd, hdc);
             goto Error2_2;
         }
      }

      startpt.x = zoomRect.left;
      startpt.y = zoomRect.top;
      endpt.x = (int) ( ((long) (nPickWidth) *
            zoomHgt) /   imageHgt) + startpt.x;
      endpt.y = (int) ( ((long)(nPickHeight) *
            zoomHgt) /   imageHgt) + startpt.y;
      pImgStart.x = pImgStart.y = 0;
      pImgEnd.x = nPickWidth;
      pImgEnd.y = nPickHeight;

      SetROP2(hdc, R2_XORPEN);
      SelectObject(hdc, GetStockObject(WHITE_PEN));
      SelectObject(hdc, GetStockObject(NULL_BRUSH));
      IsConstrained = TRUE;
      r.left = r.top = r.right = r.bottom = 0;
      DrawPaste(hdc, &r, 0);
      ReleaseDC(hWnd, hdc);

      nClipSource = CLIPBOARD;
/* end of test */
      /* Check if this is a metafile paste; note that the bitmap struct
       * will be uninitialized at this point. BUG #12386
       */
      if (!clipbBM)
	 goto Error2_3;

      if(!(ZpickBM = CreateBitmap(bitmap.bmWidth, bitmap.bmHeight,
            bitmap.bmPlanes, bitmap.bmBitsPixel, NULL )))
         goto Error2_3;
      if(!(clipbDC = CreateCompatibleDC(NULL)))
         goto Error2_4;
      if(!(ZpickDC = CreateCompatibleDC(NULL)))
         goto Error2_5;

      if(!SelectObject(clipbDC, clipbBM))
         goto Error2_6;
      if(!SelectObject(ZpickDC, ZpickBM))
         goto Error2_6;

      if (hPalette) {
         SelectPalette(clipbDC, hPalette, 0);
         RealizePalette(clipbDC);
         SelectPalette(ZpickDC, hPalette, 0);
         RealizePalette(ZpickDC);
      }
      BitBlt(ZpickDC, 0,0, bitmap.bmWidth, bitmap.bmHeight,
            clipbDC, 0,0, SRCCOPY);

      nClipSource = PICKDC;

Error2_6:
      if(nClipSource != PICKDC)
         DeleteDC(ZpickDC);
Error2_5:
      DeleteDC(clipbDC);
Error2_4:
      if(nClipSource != PICKDC)
         DeleteObject(ZpickBM);
Error2_3:
Error2_2:
      CloseClipboard();
Error2_1:

      EnableMenuItem(hMenu, ZOOMundo, MF_ENABLED | MF_BYCOMMAND);
      ChangeCutCopy(hMenu, MF_GRAYED | MF_BYCOMMAND);
      EnableMenuItem(hMenu, EDITpasteFrom, MF_GRAYED | MF_BYCOMMAND);
      break;

   case WM_CUT:
   case WM_COPY:
      oldCsr = SetCursor(LoadCursor(NULL,IDC_WAIT));
      error = TRUE;

      r.right = max(startpt.x, endpt.x);
      r.left = min(startpt.x, endpt.x);
      r.top = min(startpt.y, endpt.y);
      r.bottom = max(startpt.y, endpt.y);
      if(IsRectEmpty(&r))
         goto Error3_1;

      bitmaprect.top  = (int) ( ((long) (r.top - zoomRect.top) *
            imageHgt) /   zoomHgt);
      /* if the rect is as wide as it can be, to avoid rounding errors in the
       * above calcs, set the rect to its maximum size. */
      if (r.right == (zoomRect.right - 1))
          bitmaprect.right = imageWid-1;
      else
          bitmaprect.right  = (int) ( ((long) (r.right - zoomRect.left) *
                imageHgt) /   zoomHgt);
      bitmaprect.left  =(int) ( ((long) (r.left - zoomRect.left) *
            imageHgt) /   zoomHgt);
      if (r.bottom == (zoomRect.bottom - 1))
          bitmaprect.bottom = imageHgt-1;
      else
          bitmaprect.bottom  = (int)( ((long)(r.bottom - zoomRect.top) *
                imageHgt) /   zoomHgt);

      if(!(clipbBM = CreateBitmap(bitmaprect.right - bitmaprect.left+1,
            bitmaprect.bottom - bitmaprect.top+1,
            (BYTE)imagePlanes ,(BYTE )imagePixels, NULL)))
         goto Error3_1;
      if(!(clipbDC = CreateCompatibleDC(NULL)))
         goto Error3_2;
      if(!(oldBM = SelectObject(clipbDC, clipbBM)))
         goto Error3_3;

      if (hPalette) {
         SelectPalette(clipbDC, hPalette, 0);
         RealizePalette(clipbDC);
      }

      if (!VBitBlt(clipbDC, 0, 0, bitmaprect.right-bitmaprect.left + 1,
                   bitmaprect.bottom-bitmaprect.top + 1,
                   hWorkVBM, bitmaprect.left, bitmaprect.top, SRCCOPY))
         goto Error3_4;

      error = FALSE;

      if(DumpBitmapToClipboard(clipbDC, message, bitmaprect) && message == WM_CUT) {
         if(!(hcutbrush = CreateSolidBrush(rgbColor[theBackg]))) {
            PbrushOkError(IDSNoCut, MB_ICONEXCLAMATION);
            goto Error3_5;
         }

         hdc = GetVCacheDC(hWorkVBM);
         SetBrushOrg(hdc, 0, 0);
         oldBrush = SelectObject(hdc, hcutbrush);
         VPatBlt(hWorkVBM, bitmaprect.left, bitmaprect.top,
               bitmaprect.right-bitmaprect.left+1,
               bitmaprect.bottom-bitmaprect.top+1, PATCOPY);
         VPatBlt(hImageVBM, bitmaprect.left, bitmaprect.top,
               bitmaprect.right-bitmaprect.left+1,
               bitmaprect.bottom-bitmaprect.top+1, PATCOPY);

         InvalidateRect(hWnd, &r, TRUE);
         if (oldBrush)
            SelectObject(hdc, oldBrush);
         DeleteObject(hcutbrush);
Error3_5:
         ;
      }

Error3_4:
      SelectObject(clipbDC, oldBM);
Error3_3:
      DeleteDC(clipbDC);
Error3_2:
      DeleteObject(clipbBM);
Error3_1:
      if(error)
         PbrushOkError(IDSNoCopy, MB_ICONEXCLAMATION);

      SendMessage(hWnd, WM_COMMAND, EDITundo, 0l);

      EnableMenuItem(hMenu, ZOOMundo, MF_GRAYED | MF_BYCOMMAND);
      ChangeCutCopy(hMenu, MF_GRAYED | MF_BYCOMMAND);
      EnableMenuItem(hMenu, EDITpasteFrom, MF_ENABLED | MF_BYCOMMAND);

      SetCursor(oldCsr);
      break;

   case WM_CREATE:
      if(DrawProc == PrintDP) {
         EnableMenuItem(hMenu, 1, MF_GRAYED | MF_BYPOSITION);
         EnableMenuItem(hMenu, 2, MF_GRAYED | MF_BYPOSITION);

         hMenu = GetSystemMenu(pbrushWnd[PARENTid], FALSE);
         EnableMenuItem(hMenu, SC_CLOSE, MF_GRAYED | MF_BYCOMMAND);

         EnableWindow(pbrushWnd[TOOLid], FALSE);
      } else {
         nClipSource = NOSOURCE;
         toolDC = GetDisplayDC(pbrushWnd[TOOLid]);
         InvertButton(toolDC, theTool);
         InvertButton(toolDC, theTool = PICKtool);
         ReleaseDC(pbrushWnd[TOOLid], toolDC);
         DrawProc = dpArray[theTool];
         SetFocus(pbrushWnd[PAINTid]);

         startpt.x = startpt.y = endpt.x = endpt.y = 0;
         pImgStart.x = pImgStart.y = pImgEnd.x = pImgEnd.y = 0;
         SetActiveWindow(pbrushWnd[PARENTid]);
      }

      cursTool = PICKtool;
      IsArrow = TRUE;
      cutmade = FALSE;

      zoomWid = zoomHgt = 1;
      break;

   case WM_SIZE:
      GetClientRect(hWnd, &r);

      ComputeZoomRect(&r, &zoomRect);

      widRatio = NDivI(ToN(imageWid), zoomWid);
      hgtRatio = NDivI(ToN(imageHgt), zoomHgt);

      if(cutmade) {
         startpt.x = (int)((long)pImgStart.x*zoomWid/imageWid) + zoomRect.left;
         startpt.y = (int)((long)pImgStart.y*zoomHgt/imageHgt) + zoomRect.top;
         endpt.x = (int)((long)pImgEnd.x*zoomWid/imageWid) + zoomRect.left;
         endpt.y = (int)((long)pImgEnd.y*zoomHgt/imageHgt) + zoomRect.top;
      }
      break;

   case WM_PAINT:
      oldCsr = SetCursor(LoadCursor(NULL,IDC_WAIT));
      BeginPaint(hWnd,(LPPAINTSTRUCT)&ps);
      if(hPalette) {
         hOldPalette = SelectPalette(ps.hdc, hPalette, 0);
         RealizePalette(ps.hdc);
      }

      ps.rcPaint.right ++;
      ps.rcPaint.bottom ++;
      IntersectRect(&r, &ps.rcPaint, &zoomRect);

      if (!IsRectEmpty(&r)) {
         VStretchBlt(ps.hdc, r.left, r.top, r.right-r.left, r.bottom-r.top, 
               hWorkVBM,
               ROUND(NMulI(r.left - zoomRect.left, widRatio)),
               ROUND(NMulI(r.top - zoomRect.top  , hgtRatio)),
               ROUND(NMulI(r.right - r.left      , widRatio)),
               ROUND(NMulI(r.bottom - r.top      , hgtRatio)),
               SRCCOPY);
      }
      SelectObject(ps.hdc,GetStockObject(NULL_BRUSH));
      Rectangle(ps.hdc,zoomRect.left,zoomRect.top,zoomRect.right,
            zoomRect.bottom);
      if(cutmade) {
         SetROP2(ps.hdc, R2_XORPEN);
         SelectObject(ps.hdc, GetStockObject(WHITE_PEN));
         SelectObject(ps.hdc, GetStockObject(NULL_BRUSH));
         IsConstrained = TRUE;
         r.left = r.top = r.right = r.bottom = 0;
         if(nClipSource == NOSOURCE)
            Rectangle(ps.hdc, startpt.x, startpt.y, endpt.x, endpt.y);
         else
            DrawPaste(ps.hdc, &r, 0);
      }
      if(hPalette && hOldPalette)
         SelectPalette(ps.hdc, hOldPalette, 0);
      EndPaint(hWnd,(LPPAINTSTRUCT)&ps);
      SetCursor(oldCsr);
      break;

   case WM_LBUTTONDOWN:
      if(DrawProc == PrintDP) {
         PrintDP(hWnd, message, wParam, MAKEPOINT(lParam));

         if(!IsRectEmpty(&imageRect) &&
               IntersectRect(&imageRect, &imageRect, &zoomRect)) {
            OffsetRect(&imageRect, -zoomRect.left, -zoomRect.top);
            zoomWid = zoomRect.right - zoomRect.left;
            widRatio = NDivI(ToN(imageWid), zoomWid);
            zoomHgt = zoomRect.bottom - zoomRect.top;
            hgtRatio = NDivI(ToN(imageHgt), zoomHgt);

            imageRect.left = ROUND(NMulI(widRatio, imageRect.left));
            imageRect.right = ROUND(NMulI(widRatio, imageRect.right));
            imageRect.top = ROUND(NMulI(hgtRatio, imageRect.top));
            imageRect.bottom = ROUND(NMulI(hgtRatio, imageRect.bottom));

            SendMessage(pbrushWnd[PARENTid], WM_COMMAND, MISCzoomIn, 0L);

            PrintImg(&imageRect, quality == IDDRAFT, copies);
            SetRectEmpty((LPRECT)&imageRect);
         }
         break;
      }

      r.right = max(startpt.x, endpt.x);
      r.left = min(startpt.x, endpt.x);
      r.top = min(startpt.y, endpt.y);
      r.bottom = max(startpt.y, endpt.y);

      hdc = GetDisplayDC(hWnd);
      SetROP2(hdc, R2_XORPEN);
      SelectObject(hdc, GetStockObject(WHITE_PEN));
      SelectObject(hdc, GetStockObject(NULL_BRUSH));

      if(!cutmade || (cutmade && !MyPtInRect(&r, MAKEPOINT(lParam)))) {
         if(cutmade) {
            SendMessage(hWnd, WM_COMMAND, ZOOMaccept, 0L);
            SendMessage(hWnd, WM_COMMAND, EDITundo, 0l);
            Terminatewnd();

            cutmade = FALSE;
         }

         r.left = r.right = LOWORD(lParam);
         r.top = r.bottom = HIWORD(lParam);

         IsConstrained = FALSE;
         if(TrackTool(hWnd, DrawPrint, &r, &wParam, hdc)
               != WM_LBUTTONUP)
            goto Error1;

         ConstrainRect(&r, &zoomRect, wParam);

         startpt.x = r.left;
         startpt.y = r.top;
         endpt.x = r.right;
         endpt.y = r.bottom;
         pImgStart.x = (int)((long)(startpt.x-zoomRect.left)*imageWid/zoomWid);
         pImgStart.y = (int)((long)(startpt.y-zoomRect.top )*imageHgt/zoomHgt);
         pImgEnd.x = (int)((long)(endpt.x-zoomRect.left)*imageWid/zoomWid);
         pImgEnd.y = (int)((long)(endpt.y-zoomRect.top )*imageHgt/zoomHgt);

         r.right = max(startpt.x, endpt.x);
         r.left = min(startpt.x, endpt.x);
         r.top = min(startpt.y, endpt.y);
         r.bottom = max(startpt.y, endpt.y);

         if(IsRectEmpty(&r))
            goto Error1;

         Rectangle(hdc, startpt.x, startpt.y, endpt.x, endpt.y);

         EnableMenuItem(hMenu, ZOOMundo, MF_GRAYED | MF_BYCOMMAND);
         ChangeCutCopy(hMenu, MF_ENABLED | MF_BYCOMMAND);
         EnableMenuItem(hMenu, EDITpasteFrom, MF_ENABLED | MF_BYCOMMAND);

         cutmade = TRUE;
         nClipSource = NOSOURCE;
      } else if(nClipSource != NOSOURCE) {
         r.left = r.right = LOWORD(lParam);
         r.top = r.bottom = HIWORD(lParam);

         IsConstrained = TRUE;
         DrawPaste(hdc, &r, 0);
         IsConstrained = FALSE;
         TrackTool(hWnd, DrawPaste, &r, &wParam, hdc);
         DrawPaste(hdc, &r, 0);

         pImgStart.x = (int)((long)(startpt.x-zoomRect.left)*imageWid/zoomWid);
         pImgStart.y = (int)((long)(startpt.y-zoomRect.top )*imageHgt/zoomHgt);
         pImgEnd.x = (int)((long)(endpt.x-zoomRect.left)*imageWid/zoomWid);
         pImgEnd.y = (int)((long)(endpt.y-zoomRect.top )*imageHgt/zoomHgt);
      }

Error1:
      ReleaseDC(hWnd, hdc);
      break;

   case WM_MOUSEMOVE:
      r.right = max(startpt.x, endpt.x);
      r.left = min(startpt.x, endpt.x);
      r.top = min(startpt.y, endpt.y);
      r.bottom = max(startpt.y, endpt.y);

      if(cutmade && MyPtInRect(&r, MAKEPOINT(lParam))
            && nClipSource != NOSOURCE) {
         if(!IsArrow) {
            SetClassWord(hWnd, GCW_HCURSOR, LoadCursor(NULL, IDC_ARROW));
            IsArrow = TRUE;
         }
      } else {
         if(IsArrow) {
            PbSetCursor(DrawCursor = szPbCursor(cursTool));
            IsArrow = FALSE;
         }
      }

      if(mouseFlag && MyPtInRect(&zoomRect, MAKEPOINT(lParam))) {
         PostMessage(mouseWnd, WM_MOUSEPOS, 0,
               MAKELONG((long)(LOWORD(lParam) - zoomRect.left)*imageWid/zoomWid,
               (long)(HIWORD(lParam) - zoomRect.top)*imageHgt/zoomHgt));
      }
      break;

   case WM_DESTROY:
      DrawProc = dpArray[theTool];
      DrawCursor = szPbCursor(theTool);
      cursTool = theTool;
      PbSetCursor(DrawCursor);

      ShowWindow(pbrushWnd[PAINTid], SW_SHOW);
      GetClientRect(pbrushWnd[PARENTid], &rWind);
      SendMessage(pbrushWnd[PARENTid], WM_SIZE, 0,
            MAKELONG(rWind.right-rWind.left, rWind.bottom-rWind.top));

      EnableMenuItem(hMenu, ZOOMundo, MF_GRAYED | MF_BYCOMMAND);
      EnableMenuItem(hMenu, MISCzoomOut, MF_ENABLED | MF_BYCOMMAND);
      ChangeCutCopy(hMenu, MF_GRAYED | MF_BYCOMMAND);
      EnableMenuItem(hMenu, EDITpasteFrom, MF_ENABLED | MF_BYCOMMAND);
      for (i = 0; i < MAXmenus; i++)
         EnableMenuItem(hMenu, i, MF_ENABLED | MF_BYPOSITION);
      EnableMenuItem(hMenu, MENUPOS_PICK, MF_GRAYED | MF_BYPOSITION);

      hMenu = GetSystemMenu(pbrushWnd[PARENTid], FALSE);
      EnableMenuItem(hMenu, SC_CLOSE, MF_ENABLED | MF_BYCOMMAND);

      DrawMenuBar(pbrushWnd[PARENTid]);

      EnableWindow(pbrushWnd[TOOLid], TRUE);
      break;

   default:
      return(DefWindowProc(hWnd,message,wParam,lParam));
      break;
   }

   return(0L);
}
