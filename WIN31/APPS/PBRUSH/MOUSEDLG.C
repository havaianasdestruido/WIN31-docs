/****************************Module*Header******************************\
* Module Name: mousedlg.c                                               *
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

extern HWND pbrushWnd[];
extern HWND mouseWnd;
extern BOOL mouseFlag;
extern RECT imageView;
extern char szIntl[];
char sList[] = "sList";

BOOL FAR PASCAL MouseDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam)
{
   static RECT fromRect;
   static BOOL moveReq = FALSE;
   static BOOL firstCreate = TRUE;

   int     command;
   DWORD   csrPt;
   RECT    r, paintRect, toRect;
   char    szSep[2];

   switch (message) {
       case WM_INITDIALOG:
           GetProfileString(szIntl, sList, ",", szSep, 2);
           SetDlgItemText(hDlg, IDMOUSESEP, (LPSTR)szSep);
           GetCursorPos((LPPOINT) &csrPt);
           ScreenToClient(hDlg, (LPPOINT) &csrPt);
           SendMessage(hDlg, WM_MOUSEMOVE, 0, csrPt);
           GetWindowRect(hDlg, &r);
           GetWindowRect(pbrushWnd[PARENTid], &toRect);
           MoveWindow(hDlg,
               toRect.right - 2 * GetSystemMetrics(SM_CXSIZE) 
                            - GetSystemMetrics(SM_CXFRAME) 
                            - (r.right - r.left) - 8,
               toRect.top + GetSystemMetrics(SM_CYFRAME) 
                          - GetSystemMetrics(SM_CYBORDER),
               r.right - r.left,
               r.bottom - r.top,
               TRUE);

           break;

       case WM_SYSCOMMAND:
           if ((command = wParam & 0xFFF0) == SC_CLOSE) {
               CheckMenuItem(GetMenu(pbrushWnd[PARENTid]), MISCmousePos,
                             MF_UNCHECKED);
               DestroyWindow(mouseWnd);
               mouseFlag = FALSE;
               break;
           }

           if (command == SC_MOVE) {
               moveReq = TRUE;
               GetWindowRect(mouseWnd, (LPRECT) &fromRect);
           }

           return FALSE;
           break;

       case WM_MOUSESYS:
           if ((command = wParam & 0xFFF0) == SC_CLOSE) {
               CheckMenuItem(GetMenu(pbrushWnd[PARENTid]), MISCmousePos,
                             MF_UNCHECKED);
               DestroyWindow(mouseWnd);
               mouseFlag = FALSE;
               break;
           }

           if (command == SC_MOVE) {
               moveReq = TRUE;
               GetWindowRect(mouseWnd, (LPRECT) &fromRect);
           }
           break;

       case WM_MOVE:
           if (moveReq) {
               moveReq = FALSE;
               GetWindowRect(mouseWnd, (LPRECT) &toRect);
               GetWindowRect(pbrushWnd[PAINTid], (LPRECT) &paintRect);
               if (IntersectRect((LPRECT) &r, (LPRECT) &toRect,
                                 (LPRECT) &paintRect))
                   MoveWindow(mouseWnd, fromRect.left, fromRect.top,
                              fromRect.right - fromRect.left,
                              fromRect.bottom - fromRect.top,
                              TRUE);
           }
           break;

       case WM_MOUSEPOS:
           SetDlgItemInt(hDlg, IDMOUSEX, imageView.left + LOWORD(lParam), 
                         TRUE);
           SetDlgItemInt(hDlg, IDMOUSEY, imageView.top + HIWORD(lParam), 
                         TRUE);
           break;

       default:
           return FALSE;
           break;
   }

   return TRUE;
}

