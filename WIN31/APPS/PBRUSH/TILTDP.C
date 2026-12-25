/****************************Module*Header******************************\
* Module Name: tiltdp.c                                                 *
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

#include <windows.h>
#include "pbrush.h"

static PARAL tiltParal;

extern DBM dComboBM;
extern int pickWid, pickHgt;
extern HWND pbrushWnd[];
extern BOOL clearFlag;
extern HANDLE hInst;
extern int (*DrawProc)();
extern PROC dpArray[];
extern int theTool;

int FAR PASCAL DrawDotParal(HDC dstDC, LPRECT lprBounds, WORD wParam)
{
   DotParal(dstDC, &tiltParal);
   tiltParal.botLeft.x = lprBounds->right;
   tiltParal.botRight.x = tiltParal.botLeft.x + pickWid - 1;
   DotParal(dstDC, &tiltParal);

   return TRUE;
}

void TiltDP(HWND hWnd, WORD code, WORD wParam, POINT newPt)
{
   FARPROC lpfnTiltBlt;
   HDC     paintDC;
   HMENU   hMenu;
   BOOL    bCancel;
   RECT    scaleRect;
   HCURSOR oldCsr;

   switch (code) {
       case WM_HIDECURSOR:
           HideCsr(paintDC, hWnd, CROSScsr);
           break;

       /* initiate rubber banding of tilt parallelogram */
       case WM_LBUTTONDOWN:
           scaleRect.left = scaleRect.right = newPt.x;
           scaleRect.top = scaleRect.bottom = newPt.y;

           tiltParal.topLeft.x = tiltParal.botLeft.x = newPt.x;
           tiltParal.topRight.x = tiltParal.botRight.x = newPt.x + pickWid - 1;
           tiltParal.topLeft.y = tiltParal.topRight.y = newPt.y;
           tiltParal.botLeft.y = tiltParal.botRight.y = newPt.y + pickHgt - 1;

           paintDC = GetDisplayDC(pbrushWnd[PAINTid]);
           if (paintDC)
               DotParal(paintDC, &tiltParal);

           /* get scaled rect from user */
           bCancel = (TrackTool(hWnd, DrawDotParal, &scaleRect, &wParam, NULL) 
                       == WM_RBUTTONDOWN);

           if (!bCancel) {
               oldCsr = SetCursor(LoadCursor(NULL,IDC_WAIT));

               if (paintDC)
                   DotParal(paintDC,&tiltParal);

               /* If clear flag set then clear pick area */
               if (clearFlag)
                   ClearPickArea();

               /* Stretch work buffer onto screen */
               if (paintDC) {
                   SetWindowOrg(paintDC, -tiltParal.topLeft.x,
                                -tiltParal.topLeft.y);
                   lpfnTiltBlt = MakeProcInstance(TiltBlt, hInst);
                   LineDDA(0, 0, tiltParal.botLeft.x - tiltParal.topLeft.x,
                           pickHgt - 1, lpfnTiltBlt, (LPSTR) &paintDC);
                   FreeProcInstance(lpfnTiltBlt);
                   SetWindowOrg(paintDC, 0, 0);

                   scaleRect.left = min(tiltParal.topLeft.x, 
                                        tiltParal.botLeft.x);
                   scaleRect.right = abs(tiltParal.botLeft.x  - tiltParal.topLeft.x) + pickWid;
                   scaleRect.top = min(tiltParal.topLeft.y, 
                                       tiltParal.botLeft.y);
                   scaleRect.bottom = pickHgt;
                   CopyToWork(scaleRect.left, scaleRect.top, scaleRect.right,
                              scaleRect.bottom);
                   UpdFlag(TRUE);
               }

               SetCursor(oldCsr);
           } else {
               if (paintDC)
                   DotParal(paintDC, &tiltParal);
           }

           if (paintDC)
               ReleaseDC(pbrushWnd[PAINTid], paintDC);
           break;

       case WM_TERMINATE:
       case WM_PICKTILT:
           EnableOutline(TRUE);
           hMenu = GetMenu(pbrushWnd[PARENTid]);
           CheckMenuItem(hMenu, PICKtilt, MF_UNCHECKED);
           DrawProc = dpArray[theTool];
           if (code == WM_TERMINATE)
               SendMessage(hWnd, WM_TERMINATE, 0, 0L);
           break;

       case WM_PICKSG:
           hMenu = GetMenu(pbrushWnd[PARENTid]);
           CheckMenuItem(hMenu, PICKtilt, MF_UNCHECKED);
           CheckMenuItem(hMenu, PICKsg, MF_CHECKED);
           ChangeCutCopy(hMenu, MF_GRAYED);
           DrawProc = ShrGroDP;
           break;
   }
}


