/****************************Module*Header******************************\
* Module Name: newpick.c                                                *
*                                                                       *
*                                                                       *
*                                                                       *
* Created: 1989                                                         *
*                                                                       *
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
*                                                                       *
* A general description of how the module is used goes here.            *
*                                                                       *
* Additional information such as restrictions, limitations, or special  *
* algorithms used if they are externally visible or effect proper use   *
* of the module.                                                        *
\***********************************************************************/

#include   <windows.h>
#include   "pbrush.h"

extern HWND pbrushWnd[];
extern int pickWid, pickHgt;
extern int imagePlanes, imagePixels;
extern HDC pickDC, saveDC, monoDC, comboDC, tempDC;
extern HBITMAP pickBM, saveBM, monoBM;
extern HPALETTE hPalette;
extern DWORD *rgbColor;
extern int theBackg;
extern RECT pickRect;
extern POINT polyPts[];
extern int numPts;
extern int theTool;
extern int (*DrawProc)();
extern LPSTR DrawCursor;
extern BOOL TerminateKill;
extern RECT imageView;


/* define raster ops needed for MaskBlt */
#define    DSa  0x008800C6L
#define    DSna 0x00220326L

static POINT OldPos, CurPos;
DBM dComboBM;
static BOOL  bPickSwept;
static DBM dTempBM;
static BOOL    bRadMouse;

short nPickMode;

void EnablePickMenu(BOOL bEnable)
{
   static BOOL bStatus = FALSE;

   HMENU hMenu;

   /* don't change if it is already set */
   if (bStatus == bEnable)
       return;

   hMenu = GetMenu(pbrushWnd[PARENTid]);
   EnableMenuItem(hMenu, MENUPOS_PICK, (bEnable ? MF_ENABLED : MF_GRAYED) |
                            MF_BYPOSITION);
   DrawMenuBar(pbrushWnd[PARENTid]);
   bStatus = bEnable;
}

AlocPick(HDC hDC)
{
   if (pickBM = CreateBitmap(pickWid, pickHgt, (BYTE) imagePlanes, 
                             (BYTE) imagePixels, 0L))
       if (pickDC = CreateCompatibleDC(hDC))
           SelectObject(pickDC, pickBM);

   if (saveBM = CreateBitmap(pickWid, pickHgt, (BYTE) imagePlanes, 
                             (BYTE) imagePixels, 0L))
       if (saveDC = CreateCompatibleDC(hDC))
           SelectObject(saveDC, saveBM);

   if (monoBM = CreateBitmap(pickWid, pickHgt, 1, 1, 0L))
       if (monoDC = CreateCompatibleDC(hDC))
           SelectObject(monoDC, monoBM);

   InitDiscardableBM(&dComboBM, TRUE);
   InitDiscardableBM(&dTempBM, TRUE);

   if(pickBM && pickDC && saveBM && saveDC && monoBM && monoDC) {
       if (hPalette) {
           SelectPalette(pickDC, hPalette, 0);
           SelectPalette(saveDC, hPalette, 0);
           RealizePalette(pickDC);
           RealizePalette(saveDC);
       }

       return TRUE;
   }

   /* something was not built */
   FreePick();
   DeleteDiscardableBM(&dTempBM);
   return FALSE;
}


/*  Build an opaque/transparent mask for bitmap contained in pickDC 
**
**  The mask is 0 when the destination should remain unchanged (transparent)
**  The mask is 1 when the source should be copied to destination (opaque)
*/
void BuildMask(int mode)
{
   DWORD  rgbOldBk;
   DWORD  dwROP;

   /* Since we change lots of things just do global save of monoDC */
   SaveDC(monoDC);

   /* Start with everything transparent */
   PatBlt(monoDC, 0, 0, pickWid, pickHgt, BLACKNESS);

   /* Set window origin of monoDC so we don't have to transform points */
   SetWindowOrg(monoDC, pickRect.left, pickRect.top);

   /* make our interior/exterior white */
   SelectObject(monoDC, GetStockObject(WHITE_PEN));
   SelectObject(monoDC, GetStockObject(WHITE_BRUSH));

   /* fill the interior */
   SetPolyFillMode(monoDC, ALTERNATE);
   Polygon(monoDC, polyPts, numPts);

   if (mode == TRANSPARENT) {
       /* set background to transparent color */

#ifdef DEBUG
       {
           char s[40];
           wsprintf(s, "Bkgd = %lx\r\n", rgbColor[theBackg]);
           OutputDebugString(s);
       }
#endif

       rgbOldBk = SetBkColor(pickDC, rgbColor[theBackg]);

       dwROP = DSna;
       if (imagePlanes == 1 && imagePixels == 1 && 
           !PBGetNearestColor(monoDC, rgbColor[theBackg]))
           dwROP = DSa;

       BitBlt(monoDC, pickRect.left, pickRect.top, pickWid, pickHgt,
              pickDC, 0, 0,
              dwROP);

       /* restore pickDC's background color */
       SetBkColor(pickDC, rgbOldBk);
   }

   /* throw out the clipping region, reset window origin to (0,0) */
   RestoreDC(monoDC, -1);

}

static RECT rcPaint;

int FAR PASCAL DrawDotRect(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   RECT rcTemp;

   rcTemp = *lprBounds;
   ConstrainRect(&rcTemp, &rcPaint, wParam);

   DotRect(dstDC, rcTemp.left, rcTemp.top, rcTemp.right, rcTemp.bottom);

   return(TRUE);
}

int FAR PASCAL DrawShrGroRect(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   int     dx, dy;
   BOOL    bFinal;
   RECT    r;

   bFinal = (GetROP2(dstDC) == R2_COPYPEN);

   if (wParam & MK_SHIFT) {
       dx = abs(lprBounds->right - lprBounds->left);
       dy = abs(lprBounds->bottom - lprBounds->top);

       if (pickHgt < pickWid) {
           dy = (int) (((long) dx * pickHgt) / pickWid);
       } else {
           dx = (int) (((long) dy * pickWid) / pickHgt);
       }
   } else {
       dx = lprBounds->right - lprBounds->left;
       dy = lprBounds->bottom - lprBounds->top;
   }

#ifdef SPECIAL
   if (wParam & MK_CONTROL) {
       if (bFinal) {
           r.left = lprBounds->left - dx;
           r.top = lprBounds->top - dy;
           r.right = lprBounds->left + dx;
           r.bottom = lprBounds->top + dy;
           *lprBounds = r;
       } else {
         DotRect(dstDC, lprBounds->left - dx, lprBounds->top - dy,
                 lprBounds->left + dx, lprBounds->top + dy);
       }
   } else {
#endif
       if (bFinal) {
           r.left = lprBounds->left;
           r.top = lprBounds->top;
           r.right = lprBounds->left + dx;
           r.bottom = lprBounds->top + dy;
           *lprBounds = r;
       } else {
         DotRect(dstDC, lprBounds->left, lprBounds->top,
                 lprBounds->left + dx, lprBounds->top + dy);
       }
#ifdef SPECIAL
   }
#endif

   return TRUE;
}

int FAR PASCAL DrawDotPoly(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   static int xLast = -1, yLast = -1;

   /* do nothing if we already have all of our points */
   if (numPts == MAXpts - 1 || (GetROP2(dstDC) == R2_COPYPEN))
       return TRUE;

   if (xLast != lprBounds->right || yLast != lprBounds->bottom) {
       polyPts[numPts].x = xLast = lprBounds->right;
       polyPts[numPts].y = yLast = lprBounds->bottom;
       ++numPts;

       if (numPts > 1)
          LineTo(dstDC, xLast, yLast);
       else
          MoveTo(dstDC, xLast, yLast);
   }

   /* if we are terminating reset last points back to -1 */
   if (GetROP2(dstDC) == R2_COPYPEN)
       xLast = yLast = -1;

   return TRUE;
}


static BOOL PRIVATE TrackPick(HWND hWnd, LPRECT rcReturn, WORD *wParam)
{
   if (theTool == PICKtool || DrawProc == ShrGroDP) {
       GetClientRect(hWnd, &rcPaint);
       return TrackTool(hWnd, DrawDotRect, rcReturn, wParam, NULL);
   } else
       return TrackTool(hWnd, DrawDotPoly, rcReturn, wParam, NULL);
}

extern int cntr;

int FAR PASCAL DragProc(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   static int dx = -32768, dy = -32768; 

   WORD    wOldROP;
   RECT    rcOld, rcNew, rcTemp;
   int     unionWid, unionHgt;
   BOOL    bUseRadMouse;

   if (GetROP2(dstDC) == R2_COPYPEN) {
       dx = dy = -32768;
   } else {
       if (dx == -32768) {
           cntr = 0;
           dx = lprBounds->right - CurPos.x;
           dy = lprBounds->bottom - CurPos.y;
       }
       if(01&cntr++)
           return(FALSE);

       wOldROP = SetROP2(dstDC, R2_COPYPEN);

       /* compute old/new rectangles */
       rcOld.left = CurPos.x;
       rcOld.top = CurPos.y;
       rcOld.right = rcOld.left + pickWid - 1;
       rcOld.bottom = rcOld.top + pickHgt - 1;
       rcNew.left = lprBounds->right - dx;
       rcNew.top = lprBounds->bottom - dy;
       rcNew.right = rcNew.left + pickWid - 1;
       rcNew.bottom = rcNew.top + pickHgt - 1;

       bUseRadMouse = IntersectRect(&rcTemp, &rcOld, &rcNew) ? bRadMouse
                                                             : FALSE;

       if (bUseRadMouse) {
           /* compute union rect */
           UnionRect(&rcTemp, &rcOld, &rcNew);
           unionWid = rcTemp.right - rcTemp.left + 1;
           unionHgt = rcTemp.bottom - rcTemp.top + 1;

           /* get comboDC in same coordinates */
           SetWindowOrg(comboDC, rcTemp.left, rcTemp.top);

           /* copy screen contents to comboDC */
           BitBlt(comboDC, rcTemp.left, rcTemp.top, unionWid, unionHgt,
                  dstDC, rcTemp.left, rcTemp.top,
                  SRCCOPY);
           
           /* restore old area if we aren't sweeping */
           if (!(wParam & MK_SHIFT)) // EDH: change to SHIFT for sweep 
               BitBlt(comboDC, rcOld.left, rcOld.top, pickWid, pickHgt,
                      saveDC, 0, 0, SRCCOPY);
           else
               bPickSwept = TRUE;


           /* Save area under new pick */
           BitBlt(saveDC, 0, 0, pickWid, pickHgt,
                  comboDC, rcNew.left, rcNew.top,
                  SRCCOPY);

           /* draw pick */
           MaskBlt(comboDC, rcNew.left, rcNew.top, pickWid, pickHgt,
                   pickDC, monoDC, 0, 0);

           /* transfer result to screen */
           BitBlt(dstDC, rcTemp.left, rcTemp.top, unionWid, unionHgt,
                  comboDC, rcTemp.left, rcTemp.top,
                  SRCCOPY);

           /* Reset window origion */
           SetWindowOrg(comboDC, 0, 0);
       } else if (comboDC) {
           /* restore old area if we aren't sweeping */
           if (!(wParam & MK_SHIFT)) // EDH: change to SHIFT for sweep
               BitBlt(dstDC, rcOld.left, rcOld.top, pickWid, pickHgt, 
                      saveDC, 0, 0, SRCCOPY);
           else
               bPickSwept = TRUE;

           /* Save area under new pick */
           BitBlt(saveDC, 0, 0, pickWid, pickHgt,
                  dstDC, rcNew.left, rcNew.top,
                  SRCCOPY);

           /* draw pick */
           BitBlt(comboDC, 0, 0, pickWid, pickHgt, 
                  dstDC, rcNew.left, rcNew.top,
                  SRCCOPY);
           MaskBlt(comboDC, 0, 0, pickWid, pickHgt,
                   pickDC, monoDC, 0, 0);
           BitBlt(dstDC, rcNew.left, rcNew.top, pickWid, pickHgt, 
                  comboDC, 0, 0,
                  SRCCOPY);
       } else {
           if (!(wParam & MK_SHIFT)) // EDH: change to SHIFT for sweep
               BitBlt(dstDC, rcOld.left, rcOld.top, pickWid, pickHgt, 
                      saveDC, 0, 0, SRCCOPY);
           else
               bPickSwept = TRUE;

           BitBlt(saveDC, 0, 0, pickWid, pickHgt,
                  dstDC, rcNew.left, rcNew.top,
                  SRCCOPY);
           MaskBlt(dstDC, rcNew.left, rcNew.top, pickWid, pickHgt,
                   pickDC, monoDC, 0, 0);
       }
    
       SetROP2(dstDC, wOldROP);

       CurPos.x = rcNew.left;
       CurPos.y = rcNew.top;
   }

   return TRUE;
}

void EnableOutline(BOOL bEnable)
{
   static BOOL bPickStatus = FALSE;
   static BOOL bScissorStatus = FALSE;

   HDC hDC;

   if (!(hDC = GetDisplayDC(pbrushWnd[PAINTid])))
       return;

   switch (theTool) {
       case PICKtool:
           if (bPickStatus == bEnable)
               break;

           DotRect(hDC, pickRect.left, pickRect.top, 
                        pickRect.right, pickRect.bottom);
           bPickStatus = bEnable;
           break;

       case SCISSORStool:
           if (bScissorStatus == bEnable) 
               break;

           DotPoly(hDC, polyPts, numPts);
           bScissorStatus = bEnable;
           break;
   }

   ReleaseDC(pbrushWnd[PAINTid], hDC);
}

BOOL IsInSelection(POINT pt)
{
   int x = pt.x - CurPos.x;
   int y = pt.y - CurPos.y;

   if (!monoDC ||
       !PtInRect(&pickRect, pt) ||
       GetPixel(monoDC, x, y) == RGB(0,0,0))
       return FALSE;
   
   return TRUE;
}

void FillBkgd(HDC hDC, int x, int y, int dx, int dy)
{
   HBRUSH hBrush, hOldBrush;

   if (hBrush = CreateSolidBrush(rgbColor[theBackg])) 
      hOldBrush = SelectObject(hDC, hBrush);

   PatBlt(hDC, x, y, dx, dy, PATCOPY);

   if (hBrush) {
       if (hOldBrush)
           SelectObject(hDC, hOldBrush);
       DeleteObject(hBrush);
   }
}

void FillInCutoutOrigin(void)
{
   HDC     dstDC;
   HBRUSH  hBrush, hOldBrush;

   dstDC = GetDisplayDC(pbrushWnd[PAINTid]);

   BitBlt(saveDC, 0, 0, pickWid, pickHgt, 
          pickDC, 0, 0, SRCCOPY);

   SetBrushOrg(saveDC, -imageView.left-pickRect.left,
         -imageView.top-pickRect.top);
   if (hBrush = CreateSolidBrush(rgbColor[theBackg])) 
      hOldBrush = SelectObject(saveDC, hBrush);

   BitBlt(saveDC, 0, 0, pickWid, pickHgt,
           monoDC, 0, 0, ROP_DSPDxax);

   if (hBrush) {
      if(hOldBrush)
         SelectObject(saveDC, hOldBrush);
      DeleteObject(hBrush);
   }

   /* copy save area to work image */
   BitBlt(dstDC, pickRect.left, pickRect.top, pickWid, pickHgt,
          saveDC, 0, 0, SRCCOPY);
   CopyToWork(pickRect.left, pickRect.top, pickWid, pickHgt);
   BitBlt(dstDC, pickRect.left, pickRect.top, pickWid, pickHgt,
          pickDC, 0, 0, SRCCOPY);

   ReleaseDC(pbrushWnd[PAINTid], dstDC);
}


void ClearPickArea(void)
{
   HDC     dstDC;

   dstDC = GetDisplayDC(pbrushWnd[PAINTid]);

   if (dstDC) {
       EnableOutline(FALSE);

       tempDC = LockDiscardableBM(&dTempBM, pickWid, pickHgt);
       if (tempDC) {
           FillBkgd(tempDC, 0, 0, pickWid, pickHgt);
           BuildMask(OPAQUE);

           comboDC = LockDiscardableBM(&dComboBM, pickWid, pickHgt);
           if (comboDC) {
               BitBlt(comboDC, 0, 0, pickWid, pickHgt, 
                      saveDC, 0, 0,
                      SRCCOPY);
               MaskBlt(comboDC, 0, 0, pickWid, pickHgt,
                       tempDC, monoDC, 0, 0);
               BitBlt(dstDC, CurPos.x, CurPos.y, pickWid, pickHgt,
                      comboDC, 0, 0,
                      SRCCOPY);

           }
           UnlockDiscardableBM(&dComboBM);
       }
       UnlockDiscardableBM(&dTempBM);
       ReleaseDC(pbrushWnd[PAINTid], dstDC);
   }
}

int PickDP(HWND hWnd, WORD code, WORD wParam, POINT newPt)
{
   static BOOL bFirstDrag = FALSE, bDragging = FALSE;
   static BOOL bCrossh = TRUE;

   RECT        rcBounds;
   BOOL        bCancel = FALSE;
   HDC         dstDC, hClipDC;
   HMENU       hMenu;
   HBITMAP     hClipBM;
   BITMAP      bm;
   POINT       OldPos;
   LPPAINTSTRUCT lpps;
   HCURSOR     oldcsr;

   dstDC = NULL;
   switch (code) {
       case WM_PAINT:
           lpps = (LPPAINTSTRUCT) MAKELONG(newPt.x, newPt.y);
           if (IsRectEmpty(&pickRect)) 
               break;
           comboDC = LockDiscardableBM(&dComboBM, pickWid, pickHgt);
           if (comboDC) {
               BitBlt(comboDC, 0, 0, pickWid, pickHgt,
                      saveDC, 0, 0,
                      SRCCOPY);
               MaskBlt(comboDC, 0, 0, pickWid, pickHgt,
                       pickDC, monoDC, 0, 0);
               BitBlt(lpps->hdc, CurPos.x, CurPos.y, pickWid, pickHgt,
                      comboDC, 0, 0,
                      SRCCOPY);
           } else {
               BitBlt(lpps->hdc, CurPos.x, CurPos.y, pickWid, pickHgt,
                      saveDC, 0, 0,
                      SRCCOPY);
               MaskBlt(lpps->hdc, CurPos.x, CurPos.y, pickWid, pickHgt,
                       pickDC, monoDC, 0, 0);
           }
           UnlockDiscardableBM(&dComboBM);
           break;

       case WM_LBUTTONDOWN:
           if (!IsInSelection(newPt)) {
               SendMessage(hWnd, WM_TERMINATE, 0, 0L);
               UpdatImg();

               rcBounds.left = rcBounds.right = newPt.x;
               rcBounds.top = rcBounds.bottom = newPt.y;
               bCancel = TrackPick(hWnd, &rcBounds, &wParam) == WM_RBUTTONDOWN;

       case WM_OUTLINE:
               if (code == WM_OUTLINE) {
                   GetClientRect(hWnd, &rcPaint);
                   rcBounds = pickRect;
               }

               dstDC = GetDisplayDC(hWnd);
               if (!dstDC)
                   bCancel = TRUE;
               else {
                   /* Get final coordinates */
                   ConstrainRect(&rcBounds, &rcPaint, wParam);

                   if (theTool == PICKtool) {
                       numPts = 4;
                       polyPts[0].x = polyPts[3].x = rcBounds.left;
                       polyPts[0].y = polyPts[1].y = rcBounds.top;
                       polyPts[1].x = polyPts[2].x = rcBounds.right;
                       polyPts[2].y = polyPts[3].y = rcBounds.bottom;
                   } else {
                       SetROP2(dstDC, R2_XORPEN);
                       SelectObject(dstDC, GetStockObject(WHITE_PEN));
                       Polyline(dstDC, polyPts, numPts);
                       SetROP2(dstDC, R2_COPYPEN);
                       PolyRect(polyPts, numPts, &rcBounds);
                   }
               }

               /* if bounding rect is empty then just cancel operation */
               if (IsRectEmpty(&rcBounds))
                   bCancel = TRUE;
               
               if (!bCancel) {

                   /* get bounding rect and its width/height */
                   pickRect = rcBounds;
                   pickWid = pickRect.right - pickRect.left + 1;
                   pickHgt = pickRect.bottom - pickRect.top + 1;

                   /* Allocate offscreen bitmaps for pick operations */
                   if (!AlocPick(dstDC)) {
                       SimpleMessage(IDSNoMemAvail, NULL,
                             MB_OK | MB_ICONEXCLAMATION);
                       bCancel = TRUE;
                   } else {
                       /* copy pick into pickDC */
                       BitBlt(pickDC, 0, 0, pickWid, pickHgt, 
                              dstDC, pickRect.left, pickRect.top,
                              SRCCOPY);


                       /* Initialize saveDC to screen contents */
                       BitBlt(saveDC, 0, 0, pickWid, pickHgt,
                              dstDC, pickRect.left, pickRect.top,
                              SRCCOPY);


                       /* make an opaque mask to use for hit testing */
                       BuildMask(nPickMode = OPAQUE);


                       /* draw the dotted outline */
                       EnableOutline(TRUE);

                       /* Save current/old position */
                       OldPos.x = CurPos.x = pickRect.left;
                       OldPos.y = CurPos.y = pickRect.top;
                   
                       /* Enable Pick Menu */
                       EnablePickMenu(TRUE);

                       /* Enable Copy options in edit menu */
                       ChangeCutCopy(GetMenu(pbrushWnd[PARENTid]), MF_ENABLED);
                   }
               }

               if (bCancel) 
                   SendMessage(hWnd, WM_TERMINATE, 0, 0L);

               if (dstDC) 
                   ReleaseDC(hWnd, dstDC);

               break;
           }

           /* Note: If left button down pressed inside selection then
           ** FALL THROUGH to the right button down message to begin
           ** movement processing.
           */

       case WM_RBUTTONDOWN:
           if (IsRectEmpty(&pickRect) || !IsInSelection(newPt))
               break;

           /* remove outline */
           EnableOutline(FALSE);

           /* if left button down then make transparent mask */
           if (code == WM_LBUTTONDOWN)
               BuildMask(nPickMode = TRANSPARENT);

           dstDC = GetDisplayDC(hWnd);

           /* if shift key down make save area same as pick */
           if ((wParam & MK_CONTROL) && dstDC) { // EDH: change to CTRL for copy
               BitBlt(saveDC, 0, 0, pickWid, pickHgt, 
                      dstDC, pickRect.left, pickRect.top, 
                      SRCCOPY);
/* FIX BUG #3489(a) - EDH - 19 SEP 91 */
               CopyToWork(pickRect.left, pickRect.top, pickWid, pickHgt);
               UpdFlag(TRUE);
/* END FIX - EDH */
           } else if (bFirstDrag) 
               FillInCutoutOrigin();
           
           bFirstDrag = FALSE;
           bPickSwept = FALSE;

           /***** Allocate work memory for dragging *****/

           comboDC = CreateCompatibleDC(dstDC);

           /* assume we have enough memory for RadMouse (TM) */
           bRadMouse = TRUE;
           comboBM = CreateBitmap(pickWid << 1, pickHgt << 1, 
                                  (BYTE) imagePlanes, (BYTE) imagePixels, 0L);
           if (!comboBM) {
               /* Nope, just try for regular offscreen bitmap */
               bRadMouse = FALSE;
               comboBM = CreateBitmap(pickWid, pickHgt, (BYTE) imagePlanes,
                                      (BYTE) imagePixels, 0L);
               if (!comboBM) {
                   /* dang! okay, draw everything on screen */
                   if (comboDC)
                       DeleteDC(comboDC);
                   comboDC = NULL;
               }
           }

           if (comboDC)
               SelectObject(comboDC, comboBM);

           OldPos = CurPos;

           rcBounds.left = rcBounds.right = newPt.x;
           rcBounds.top = rcBounds.bottom = newPt.y;

           bDragging = TRUE;
           TrackTool(hWnd, DragProc, &rcBounds, &wParam, NULL);
           bDragging = FALSE;

           /* reset track tool */
           if (dstDC) {
              DragProc(dstDC, &rcBounds, wParam);
              ReleaseDC(hWnd, dstDC);
           }

           /* get rid of temporary storage */
           if (comboDC)
               DeleteDC(comboDC);
           comboDC = NULL;
           if (comboBM)
               DeleteObject(comboBM);
           comboBM = NULL;
           
           /* user swept, so just copy entire area to work buffer */
           if (bPickSwept) {
               CopyToWork(0, 0, 0, 0);
               UpdFlag(TRUE);
           } 

           /* move pickRect and polyPts to new position */
           OffsetRect(&pickRect, CurPos.x - OldPos.x, CurPos.y - OldPos.y);
           OffsetPoly(polyPts, numPts, CurPos.x - OldPos.x, 
                      CurPos.y - OldPos.y);

           BuildMask(nPickMode = OPAQUE);
           EnableOutline(TRUE);
           break;

       case WM_MOUSEMOVE:
           if (bDragging || IsInSelection(newPt)) {
               if (bCrossh) {
                   PbSetCursor(szPbCursor(HANDtool));
                   bCrossh = FALSE;
               }
           } else {
               if (!bCrossh) {
                  PbSetCursor(DrawCursor);
                  bCrossh = TRUE;
               }
           }
           break;

       case WM_TERMINATE:
           FreePick();
           DeleteDiscardableBM(&dComboBM);
           DeleteDiscardableBM(&dTempBM);

           EnableOutline(FALSE);

           if (!IsRectEmpty(&pickRect) && imageFlag) {
               CopyToWork(pickRect.left, pickRect.top, pickWid, pickHgt);
               UpdFlag(TRUE);
           }

           numPts = 0;
           SetRectEmpty(&pickRect);
           bFirstDrag = TRUE;

           ChangeCutCopy(GetMenu(pbrushWnd[PARENTid]), MF_GRAYED);
           EnablePickMenu(FALSE);

           /* tell DotRect to delete its local objects */
           DotRect(NULL, 0, 0, 0, 0);
           break;

       case WM_PICKFLIPH:
           oldcsr = SetCursor(LoadCursor(NULL, IDC_WAIT));
           if (dstDC = GetDisplayDC(hWnd)) {
               EnableOutline(FALSE);


               if (bFirstDrag) {
                   FillInCutoutOrigin();
                   bFirstDrag = FALSE;
               }

               StretchBlt(pickDC, pickWid-1, 0, -pickWid, pickHgt,
                          pickDC, 0, 0, pickWid, pickHgt,
                          SRCCOPY);


               StretchBlt(monoDC, pickWid-1, 0, -pickWid, pickHgt,
                          monoDC, 0, 0, pickWid, pickHgt,
                          SRCCOPY);


               comboDC = LockDiscardableBM(&dComboBM, pickWid, pickHgt);

               if (comboDC) {
                   BitBlt(comboDC, 0, 0, pickWid, pickHgt, 
                          saveDC, 0, 0,
                          SRCCOPY);


                   MaskBlt(comboDC, 0, 0, pickWid, pickHgt,
                           pickDC, monoDC, 0, 0);


                   BitBlt(dstDC, CurPos.x, CurPos.y, pickWid, pickHgt,
                          comboDC, 0, 0,
                          SRCCOPY);

               }
               UnlockDiscardableBM(&dComboBM);

               FlipPoly(polyPts, numPts, FLIPh, &pickRect);
               EnableOutline(TRUE);

               ReleaseDC(hWnd, dstDC);
           }
           SetCursor(oldcsr);
           break;

       case WM_PICKFLIPV:
           oldcsr = SetCursor(LoadCursor(NULL, IDC_WAIT));
           if (dstDC = GetDisplayDC(hWnd)) {
               EnableOutline(FALSE);


               if (bFirstDrag) {
                   FillInCutoutOrigin();
                   bFirstDrag = FALSE;
               }

               StretchBlt(pickDC, 0, pickHgt-1, pickWid, -pickHgt,
                          pickDC, 0, 0, pickWid, pickHgt,
                          SRCCOPY);


               StretchBlt(monoDC, 0, pickHgt-1, pickWid, -pickHgt,
                          monoDC, 0, 0, pickWid, pickHgt,
                          SRCCOPY);


               comboDC = LockDiscardableBM(&dComboBM, pickWid, pickHgt);

               if (comboDC) {
                   BitBlt(comboDC, 0, 0, pickWid, pickHgt, 
                          saveDC, 0, 0,
                          SRCCOPY);

                   MaskBlt(comboDC, 0, 0, pickWid, pickHgt,
                           pickDC, monoDC, 0, 0);
                   BitBlt(dstDC, CurPos.x, CurPos.y, pickWid, pickHgt,
                          comboDC, 0, 0,
                          SRCCOPY);
               }
               UnlockDiscardableBM(&dComboBM);

               FlipPoly(polyPts, numPts, FLIPv, &pickRect);
               EnableOutline(TRUE);

               ReleaseDC(hWnd, dstDC);
           }
           SetCursor(oldcsr);
           break;

       case WM_PICKINVERT:
           if (dstDC = GetDisplayDC(hWnd)) {
               EnableOutline(FALSE);

               PatBlt(pickDC, 0, 0, pickWid, pickHgt, DSTINVERT);


               BuildMask(OPAQUE);


               comboDC = LockDiscardableBM(&dComboBM, pickWid, pickHgt);

               if (comboDC) {
                   BitBlt(comboDC, 0, 0, pickWid, pickHgt, 
                          saveDC, 0, 0,
                          SRCCOPY);
                   
                   MaskBlt(comboDC, 0, 0, pickWid, pickHgt,
                           pickDC, monoDC, 0, 0);


                   BitBlt(dstDC, CurPos.x, CurPos.y, pickWid, pickHgt,
                          comboDC, 0, 0,
                          SRCCOPY);
               }
               UnlockDiscardableBM(&dComboBM);

               EnableOutline(TRUE);

               ReleaseDC(hWnd, dstDC);
           }
           break;

       case WM_PICKSG:
           if (IsRectEmpty((LPRECT) &pickRect)) 
               break;

           EnableOutline(FALSE);
           DrawProc = ShrGroDP;
           hMenu = GetMenu(pbrushWnd[PARENTid]);
           CheckMenuItem(hMenu, PICKsg, MF_CHECKED);
           ChangeCutCopy(hMenu, MF_GRAYED);
           break;

       case WM_PICKTILT:
           if (IsRectEmpty((LPRECT)&pickRect)) 
               break;

           EnableOutline(FALSE);
           DrawProc = TiltDP;
           hMenu = GetMenu(pbrushWnd[PARENTid]);
           CheckMenuItem(hMenu, PICKtilt, MF_CHECKED);
           break;

       case WM_COPYTO:
           if (!IsRectEmpty(&pickRect)) {
               int result;

               EnableOutline(FALSE);
               TerminateKill = FALSE;
	       result = DoFileDialog(SAVEBOX, pbrushWnd[PARENTid]);
               if (result)
                   SaveClip(pickDC, pickBM, pickWid, pickHgt);
               TerminateKill = TRUE;
               UpdateWindow(pbrushWnd[PARENTid]);
               EnableOutline(TRUE);
           }
           break;

       case WM_CUT:
       case WM_COPY:
           if (!IsRectEmpty(&pickRect)) {
               EnableOutline(FALSE);

               tempDC = CreateCompatibleDC(NULL);
               tempBM = CreateBitmap(pickWid, pickHgt, (BYTE) imagePlanes,
                                     (BYTE) imagePixels, 0L);
               if (tempDC && tempBM) {
                   if (SelectObject(tempDC, tempBM)) {
                       RECT rcFix = pickRect;

                       ++rcFix.right;
                       ++rcFix.bottom;

                       FillBkgd(tempDC, 0, 0, pickWid, pickHgt);
                       MaskBlt(tempDC, 0, 0, pickWid, pickHgt,
                               pickDC, monoDC, 0, 0);
                       bCancel = DumpBitmapToClipboard(tempDC, code, rcFix);
                       UpdateWindow(hWnd);
                   }
               }

               if (tempDC) 
                   DeleteDC(tempDC);
               tempDC = NULL;
               if (tempBM)
                   DeleteObject(tempBM);
               tempBM = NULL;

               if (bCancel && code == WM_CUT) {
                   if(bFirstDrag) {
		      /* Set the image changed flag
		       */
		      imageFlag = TRUE;
                      ClearPickArea();                  
                   } else {
                      dstDC = GetDisplayDC(pbrushWnd[PAINTid]);
                      BitBlt(dstDC, CurPos.x, CurPos.y, pickWid, pickHgt,
                            saveDC, 0, 0, SRCCOPY);
                      ReleaseDC(pbrushWnd[PAINTid], dstDC);
                   }
                   SendMessage(hWnd, WM_TERMINATE, 0, 0L);
               } else
                   EnableOutline(TRUE);
           }
           break;

        case WM_PASTE:
        {
            HANDLE hMF=NULL;
            HBITMAP hOldBM=NULL;

            if (!OpenClipboard(hWnd))   /* can't open the clipboard */
                break;
            if ((!(hClipBM = GetClipboardData(CF_BITMAP)) && /* if no bitmap/metafile */
                 !(hMF = GetClipboardData(CF_METAFILEPICT))) || 
                !(dstDC = GetDisplayDC(hWnd)))  /* failed to get a DC */
            {
                CloseClipboard();
                break;
            }

            if (!IsRectEmpty(&pickRect))
                SendMessage(hWnd, WM_TERMINATE, 0, 0L);

            /* get dimensions of the bitmap to be pasted */
            if (hClipBM)
            {
                GetObject(hClipBM, sizeof(BITMAP), (LPSTR) &bm);
                pickWid = bm.bmWidth;
                pickHgt = bm.bmHeight;
            }
            else /* metafile on clipboard, compute its dimensions */
            {
                if (!GetMFDimensions(hMF, dstDC, &pickWid, &pickHgt))
                {
                    CloseClipboard();
                    ReleaseDC(hWnd, dstDC);
                    break;
                }
            }

            /* fill polyPts with rect coords */
            numPts = 4;
            polyPts[0].x = polyPts[3].x = 
            polyPts[0].y = polyPts[1].y = 
            pickRect.left = pickRect.top = 0;
            polyPts[1].x = polyPts[2].x = pickRect.right = pickWid - 1;
            polyPts[2].y = polyPts[3].y = pickRect.bottom = pickHgt - 1;
            
            /* Allocate offscreen bitmaps for pick operations */
            if (AlocPick(dstDC)) {
                /* copy bitmap into pickDC */
                if (hClipBM && (hClipDC = CreateCompatibleDC(dstDC)))
                {
                    hOldBM = SelectObject(hClipDC, hClipBM);
                    BitBlt(pickDC, 0, 0, pickWid, pickHgt, hClipDC, 0, 0, SRCCOPY);
                    SelectObject(hClipDC, hOldBM);
                    DeleteDC(hClipDC);
                }
                else if (hMF)   /* play metafile into the pickDC */
                {
                    RECT Rect;

                    Rect.left = Rect.top = 0;
                    Rect.right = pickWid; Rect.bottom = pickHgt;
                    PlayMetafileIntoDC(hMF, &Rect, pickDC);
                }
                /* Initialize saveDC to ULC of screen */
                BitBlt(saveDC, 0, 0, pickWid, pickHgt, 
                      dstDC, pickRect.left, pickRect.top,
                      SRCCOPY);

                /* make an opaque mask to use for hit testing */
                BuildMask(nPickMode = OPAQUE);

                /* draw pick on screen */
                comboDC = LockDiscardableBM(&dComboBM, pickWid, 
                                           pickHgt);
                if (comboDC) {
                    BitBlt(comboDC, 0, 0, pickWid, pickHgt, 
                          dstDC, pickRect.left, pickRect.top,
                          SRCCOPY);
                    MaskBlt(comboDC, 0, 0, pickWid, pickHgt,
                           pickDC, monoDC, 0, 0);
                    BitBlt(dstDC, pickRect.left, pickRect.top, 
                          pickWid, pickHgt,
                          comboDC, 0, 0,
                          SRCCOPY);
                }
                UnlockDiscardableBM(&dComboBM);

                /* draw the dotted outline */
                EnableOutline(TRUE);

                /* Save current/old position */
                OldPos.x = CurPos.x = pickRect.left;
                OldPos.y = CurPos.y = pickRect.top;
                 
                /* Enable Pick Menu */
                EnablePickMenu(TRUE);
                
                /* Enable Copy options in edit menu */
                ChangeCutCopy(GetMenu(pbrushWnd[PARENTid]), MF_ENABLED);

                /* make sure screen preserved on drag */
                bFirstDrag = FALSE; 
            } else
                SimpleMessage(IDSNoMemAvail, NULL, MB_OK | MB_ICONEXCLAMATION);

            ReleaseDC(hWnd, dstDC);
            CloseClipboard();
        }
            break;

       case WM_PASTEFROM:
           if (!pickDC)
               break;

           /* fill polyPts with rect coords */
           numPts = 4;
           polyPts[0].x = polyPts[3].x = 
           polyPts[0].y = polyPts[1].y = 
           pickRect.left = pickRect.top = 0;
           polyPts[1].x = polyPts[2].x = pickRect.right = pickWid - 1;
           polyPts[2].y = polyPts[3].y = pickRect.bottom = pickHgt - 1;

           dstDC = GetDisplayDC(hWnd);
           if (dstDC) {
               /* Initialize saveDC to ULC of screen */
               BitBlt(saveDC, 0, 0, pickWid, pickHgt, 
                      dstDC, pickRect.left, pickRect.top,
                      SRCCOPY);

               /* make an opaque mask to use for hit testing */
               BuildMask(nPickMode = OPAQUE);


               /* draw pick on screen */
               comboDC = LockDiscardableBM(&dComboBM, pickWid, 
                                           pickHgt);
               if (comboDC) {
                   BitBlt(comboDC, 0, 0, pickWid, pickHgt, 
                          dstDC, pickRect.left, pickRect.top,
                          SRCCOPY);
                   MaskBlt(comboDC, 0, 0, pickWid, pickHgt,
                           pickDC, monoDC, 0, 0);
                   BitBlt(dstDC, pickRect.left, pickRect.top, 
                          pickWid, pickHgt,
                          comboDC, 0, 0,
                          SRCCOPY);
               } else
                   MaskBlt(dstDC, pickRect.left, pickRect.top, pickWid, pickHgt,
                           pickDC, monoDC, 0, 0);
               UnlockDiscardableBM(&dComboBM);

               /* draw the dotted outline */
               EnableOutline(TRUE);

               /* Save current/old position */
               OldPos.x = CurPos.x = pickRect.left;
               OldPos.y = CurPos.y = pickRect.top;
           
               /* Enable Pick Menu */
               EnablePickMenu(TRUE);

               /* Enable Copy options in edit menu */
               ChangeCutCopy(GetMenu(pbrushWnd[PARENTid]), MF_ENABLED);
               ReleaseDC(hWnd, dstDC);

               bFirstDrag = FALSE; /* make sure screen preserved on drag */
               UpdFlag(TRUE);
           } else {
               SendMessage(hWnd, WM_TERMINATE, 0, 0L);
           }
           break;

       default: 
           break;
   }

   return(0);
}

void FAR ChangeCutCopy(HMENU hMenu, WORD wEnable) {
    EnableMenuItem(hMenu, EDITcutpict, wEnable);
    EnableMenuItem(hMenu, EDITcopypict, wEnable);
    EnableMenuItem(hMenu, EDITcopyTo, wEnable);
}
