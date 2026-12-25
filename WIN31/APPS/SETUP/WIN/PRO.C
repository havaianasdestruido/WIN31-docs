/***************************************************************************

MODULE: Pro.c


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:


***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "pro.h"

/*----------------------------------------------------------------------------*\
|                                                                              |
|   g l o b a l   v a r i a b l e s                                            |
|                                                                              |
\*----------------------------------------------------------------------------*/

HWND    ghWnd = NULL;
static int     iCnt;
static FARPROC fpxProDlg;
static DWORD   rgbFG;
static DWORD   rgbBG;
static FARPROC fpfnWait;
static HWND    hwndStatus;

#define BAR_RANGE 0
#define BAR_POS   2

#define BAR_SETRANGE         WM_USER+BAR_RANGE
#define BAR_SETPOS           WM_USER+BAR_POS
#define BAR_DELTAPOS         WM_USER+4
#define WM_UPDATE_STATUS_MSG WM_USER+5

#ifndef COLOR_HIGHLIGHT
    #define COLOR_HIGHLIGHT       (COLOR_APPWORKSPACE + 1)
    #define COLOR_HIGHLIGHTTEXT   (COLOR_APPWORKSPACE + 2)
#endif

#define COLORBG  rgbBG
#define COLORFG  rgbFG

/*----------------------------------------------------------------------------*\
|                                                                              |
|   f u n c t i o n   d e f i n i t i o n s                                    |
|                                                                              |
\*----------------------------------------------------------------------------*/

BOOL FAR PASCAL ProDlgProc(HWND, WORD, WORD, DWORD);
LONG FAR PASCAL ProBarProc(HWND, unsigned, WORD, LONG);
BOOL EXPORT wsStatusDlg(HWND hDlg, unsigned uMsg, WORD wParam, long lParam);
void PRIVATE wsMyEscCodeProcessor(PSTR szText);

/*----------------------------------------------------------------------------*\
|                                                                              |
|   E x t e r n a l   d e f i n i t i o n s                                    |
|                                                                              |
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
|   ProInit( hPrev,hInst )                         |
|                                                                              |
|   Description:                                                               |
|       This is called when the application is first loaded into               |
|   memory.  It performs all initialization.                |
|                                                                              |
|   Arguments:                                                                 |
|   hPrev      instance handle of previous instance              |
|   hInst      instance handle of current instance                |
|                                                                              |
|   Returns:                                                                   |
|       TRUE if successful, FALSE if not                                       |
|                                                                              |
\*----------------------------------------------------------------------------*/

BOOL PUBLIC ProInit (HANDLE hPrev, HANDLE hInst)
{
   WNDCLASS   rClass;

   if (!hPrev)
   {
      rClass.hCursor       = LoadCursor(NULL,IDC_ARROW);
      rClass.hIcon         = NULL;
      rClass.lpszMenuName  = NULL;
      rClass.lpszClassName = PRO_CLASS;
      rClass.hbrBackground = (HBRUSH)COLOR_WINDOW+1;
      rClass.hInstance     = hInst;
      rClass.style         = CS_HREDRAW | CS_VREDRAW;
      rClass.lpfnWndProc   = ProBarProc;
      rClass.cbClsExtra    = 0;
      rClass.cbWndExtra    = 2*sizeof(WORD);

      if (!RegisterClass(&rClass))
         return FALSE;
   }

#if 0
   rgbFG = GetSysColor(COLOR_HIGHLIGHTTEXT);
   rgbBG = GetSysColor(COLOR_HIGHLIGHT);
#endif

   if (fMono)
   {
      rgbBG = RGB(0,0,0);
      rgbFG = RGB(255,255,255);
   }
   else
   {
      rgbBG = RGB(0,0,255);
      rgbFG = RGB(255,255,255);
   }
   return TRUE;
}

void PUBLIC ProClear(HWND hDlg)
{
   if (!hDlg)
      hDlg = ghWnd;

   SetDlgItemText (hDlg, ID_STATUS1, szNull);
   SetDlgItemText (hDlg, ID_STATUS2, szNull);
   SetDlgItemText (hDlg, ID_STATUS3, szNull);
   SetDlgItemText (hDlg, ID_STATUS4, szNull);
}


/***************************************************************************

ProDlgProc
----------

DESCRIPTION:

   This is the dialog procedure for the Progress Dialog 



HISTORY:

   Modified by:      Date:       Comment:

   PAK               8/21/91     Created

***************************************************************************/
BOOL EXPORT ProDlgProc(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   switch (wMsg)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_CANCEL:
               gbProgressCancel = TRUE;
               break;

            case ID_EXIT:
               PostMessage(hwndWS, WM_COMMAND, ID_EXITSETUP, (LONG)hDlg);
               break;

            default:
               return FALSE;
         }
         break;

      case WM_INITDIALOG:
         ProClear(hDlg);
         if (dwParam)
            SetDlgItemText(hDlg, ID_CANCEL, (PSTR)dwParam);
         wsDlgInit(hDlg);
         break;

      default:
         return FALSE;
   }
   return TRUE;
}

/*----------------------------------------------------------------------------*\
|   ProBarProc( hWnd, uiMessage, wParam, lParam )
|
|   Description:
|   The window proc for the Progress Bar chart
|
|   Arguments:
|   hWnd      window handle for the dialog
|       uiMessage       message number
|       wParam          message-dependent
|       lParam          message-dependent
|
|   Returns:
|       0 if processed, nonzero if ignored
|
\*----------------------------------------------------------------------------*/

LONG EXPORT ProBarProc( HWND hWnd, unsigned uiMessage,
                        WORD wParam, long lParam )
{
   PAINTSTRUCT rPS;
   RECT        rc1,rc2;
   WORD        dx,dy,x;
   WORD        iRange,iPos;
   char        ach[30];
   DWORD       dwExtent;

   switch (uiMessage)
   {
      case WM_CREATE:
         SetWindowWord (hWnd,BAR_RANGE,100);
         SetWindowWord (hWnd,BAR_POS,0);
         return 0L;

      case BAR_SETRANGE:
      case BAR_SETPOS:
         SetWindowWord (hWnd,uiMessage-WM_USER,wParam);
         InvalidateRect (hWnd,NULL,FALSE);
         UpdateWindow(hWnd);
         return 0L;

      case BAR_DELTAPOS:
         iPos = GetWindowWord (hWnd,BAR_POS);
         SetWindowWord (hWnd,BAR_POS,iPos+wParam);
         InvalidateRect (hWnd,NULL,FALSE);
         UpdateWindow(hWnd);
         return 0L;

      case WM_PAINT:
         BeginPaint(hWnd,&rPS);
         GetClientRect (hWnd,&rc1);
         FrameRect(rPS.hdc,&rc1,GetStockObject(BLACK_BRUSH));
         InflateRect(&rc1,-1,-1);

         rc2 = rc1;
         iRange = GetWindowWord (hWnd,BAR_RANGE);
         iPos   = GetWindowWord (hWnd,BAR_POS);

         if (iRange <= 0)
            iRange = 1;

         if (iPos > iRange)   // make sure we don't go past 100%
            iPos = iRange;

#ifdef fixbar
THIS_CODE_NOT_DEBUGGED
         /* following code should fix overwrite of left edge of
         status bar.  If we have time to verify this, enable it */
         dx = rc1.right - rc1.left;
         dy = rc1.bottom - rc1.top;
         x  = (WORD)((DWORD)iPos * dx / iRange);
#else
         dx = rc1.right;
         dy = rc1.bottom;
         x  = (WORD)((DWORD)iPos * dx / iRange) + 1;
#endif

         wsprintf (ach,"%3d%%",(WORD)((DWORD)iPos * 100 / iRange));
         dwExtent = GetTextExtent (rPS.hdc,ach,4);

#ifdef fixbar
THIS_CODE_NOT_DEBUGGED
         /* following code should fix overwrite of left edge of
         status bar.  If we have time to verify this, enable it */
         rc1.right = rc2.left  = (rc1.left + x);
#else
         rc1.right = x;
         rc2.left  = x;
#endif

         SetBkColor(rPS.hdc,COLORBG);
         SetTextColor(rPS.hdc,COLORFG);
         ExtTextOut (rPS.hdc,
                     (dx-LOWORD(dwExtent))/2,(dy-HIWORD(dwExtent))/2,
                     ETO_OPAQUE | ETO_CLIPPED,
                     &rc1,
                     ach,4,NULL);

         SetBkColor(rPS.hdc,COLORFG);
         SetTextColor(rPS.hdc,COLORBG);
         ExtTextOut (rPS.hdc,
                     (dx-LOWORD(dwExtent))/2,(dy-HIWORD(dwExtent))/2,
                     ETO_OPAQUE | ETO_CLIPPED,
                     &rc2,
                     ach,4,NULL);

         EndPaint(hWnd,(LPPAINTSTRUCT)&rPS);
         return 0L;

    }
    return DefWindowProc(hWnd,uiMessage,wParam,lParam);
}

/*----------------------------------------------------------------------------*\
|   ProOpen ()                               |
|                                                                              |
|   Description:                                                               |
|                                                                              |
|   Arguments:                                                                 |
|                                                                              |
|   Returns:                                                                   |
|       0 if processed, nonzero if ignored                                     |
|                                                                              |
\*----------------------------------------------------------------------------*/
HWND PUBLIC ProOpen(HWND hWnd, int id, char *pszCancelButtonText)
{
   DWORD dwParam = 0L;

   if (id == DLG_PROGRESS_GENERIC)
      dwParam = MAKELONG(pszCancelButtonText,0);
      
   iCnt++;
   if (!ghWnd)
   {
      fpxProDlg = MakeProcInstance((FARPROC)ProDlgProc,hInstWS);
      ghWnd = CreateDialogParam(hInstWS, MAKEINTRESOURCE(id), hWnd,
                                fpxProDlg, dwParam);
      WinAssert(ghWnd);
      ShowWindow (ghWnd,SHOW_OPENWINDOW);
      UpdateWindow(ghWnd);
   }
   ProSetBarRange(100);
   ProSetBarPos(0);
   return ghWnd;
}

/*----------------------------------------------------------------------------*\
|   ProClose ()                             |
|                                                                              |
|   Description:                                                               |
|                                                                              |
|   Arguments:                                                                 |
|                                                                              |
|   Returns:                                                                   |
|       0 if processed, nonzero if ignored                                     |
|                                                                              |
\*----------------------------------------------------------------------------*/
BOOL PUBLIC ProClose()
{
   iCnt--;
   if (ghWnd && iCnt == 0) {
      DestroyWindow (ghWnd);
      FreeProcInstance (fpxProDlg);
      ghWnd = NULL;
   }
   return TRUE;
}

/* VOID PUBLIC wsDisplayStatus(WORD wDlgID);
 *
 * Function is responsible for creating. positioning and displaying the
 * status window. This window is displayed during copy periods and while
 * setup is updating printer drivers.
 *
 * ENTRY: wDlgID - resource ID for status dialog.
 *
 * EXIT: None.
 *
 */
VOID PUBLIC wsDisplayStatus(WORD wDlgID)
{
   if ( fpfnWait = MakeProcInstance(wsStatusDlg,hInstWS) ) {
      if ( hwndStatus = CreateDialog(hInstWS,MAKEINTRESOURCE(wDlgID),
                                     hwndWS,fpfnWait )) {
         ShowWindow(hwndStatus, SW_SHOW);
         UpdateWindow(hwndStatus);
         SendMessage(hwndStatus,WM_NCACTIVATE,1,0L);
      }
   }
}

/* VOID PUBLIC wsUpdateStatusWnd(LPSTR szProfile);
 *
 * Function is responsible for changing the text in a previously
 * initilized status dialog.
 *
 * ENTRY: LPSTR szProfile - profile string used to parse status
 *                          text from setup.inf.
 *
 * EXIT: None.
 *
 */
VOID PUBLIC wsUpdateStatusWnd(LPSTR szProfile)
{
   if ( hwndStatus )
      SendMessage(hwndStatus,WM_UPDATE_STATUS_MSG,0,(LONG)szProfile);
}


/* VOID PUBLIC wsDestroyStatus(void);
 *
 * Function is responsible for destroying the status window and
 * freeinf the procedure instance.
 *
 * ENTRY: None.
 *
 * EXIT: None.
 *
 */
VOID PUBLIC wsDestroyStatus(void)
{
   if ( hwndStatus )
      DestroyWindow(hwndStatus);
   if ( fpfnWait )
      FreeProcInstance(fpfnWait);
}


/***************************************************************************

wsStatusDlg
----------------

DESCRIPTION:

   Dialog proc for status dialog.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               7/26/91     Created

***************************************************************************/
BOOL EXPORT wsStatusDlg(HWND hDlg, unsigned uMsg, WORD wParam, long lParam)
{
   RECT  rc;
   int   dy,y;
   char  szProf[MAX_SECT_NAME_LEN];
   char  szText[512];
//   HICON hIcon;

   switch (uMsg)
   {
      case WM_SYSCOMMAND:            // suppress taskman
         if (wParam == SC_TASKLIST)
             return TRUE;
         break;

      case WM_UPDATE_STATUS_MSG:
         /*
          *  Get the status text from setup.inf
          */
          lstrcpy(szProf,(LPSTR)lParam);
          if ( infGetProfileString(NULL,"dialog",szProf,szText,sizeof(szText)) ) {
             wsMyEscCodeProcessor(szText);
             SetDlgItemText(hDlg,ID_STATUS1,"");        // Erase old Text.
             SetDlgItemText(hDlg,ID_STATUS1,szText);    // Paint new text.
          }
          return TRUE;

      case WM_INITDIALOG:
         if ( ghWnd ) {
           /* 
            *  If the pro dlg is up, center us below it and use the setup
            *  icon and remember to return the focus to the progress dlg.
            */
           GetWindowRect(ghWnd,&rc);
           y  = rc.bottom;
           dy = (GetSystemMetrics(SM_CYSCREEN) - y);
           GetWindowRect(hDlg,&rc);
           SetWindowPos(hDlg,NULL,
                       (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2,
                       (((dy - (rc.bottom - rc.top)) / 2) + y),
                       0, 0, SWP_NOSIZE | SWP_NOACTIVATE);

//           hIcon = LoadIcon(hInstWS,MAKEINTRESOURCE(IDI_SETUP));
//           SendDlgItemMessage(hDlg,ID_STATUS_ICON,STM_SETICON,hIcon,0L);
         }
         else {
           /*
            *  else center the dialog and leave the icon.
            */
           GetWindowRect(hDlg,&rc);
           SetWindowPos(hDlg,NULL,
                       (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2,
                       (GetSystemMetrics(SM_CYSCREEN) - (rc.bottom - rc.top)) / 3,
                       0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
         }
         return FALSE;
   }
   return FALSE;
}

/* void PRIVATE wsMyEscCodeProcessor(PSTR szText);
 *
 * This function replaces "\n" char pairs with CR,LF pairs.
 *
 * ENTRY: szText - Pointer to text buffer to be processed.
 *
 * EXIT: None.
 *
 */
void PRIVATE wsMyEscCodeProcessor(PSTR szText)
{
   while( *szText ) {
      if ( (*szText == '\\') && (*(szText+1) == 'n') ) {
         *szText = CR;
         *(szText+1) = LF;
         szText++;
      }
      szText++;
   }
}

BOOL PUBLIC ProSetText (int i,LPSTR lpch)
{
   if (ghWnd)
   {
      SetDlgItemText (ghWnd,i,lpch);
      return TRUE;
   }
   return FALSE;
}

BOOL FAR cdecl ProPrintf (int i, LPSTR lpch, ...)
{
   char ach[200];

   if (ghWnd)
   {
      wvsprintf(ach, lpch, (LPSTR)(&lpch+1));
      SetDlgItemText(ghWnd, i, ach);
      return TRUE;
   }
   return FALSE;
}

BOOL PUBLIC ProSetBarRange (int i)
{
   if (ghWnd)
   {
      SendDlgItemMessage(ghWnd,ID_BAR,BAR_SETRANGE,i,0L);
      return TRUE;
   }
   return FALSE;
}

BOOL PUBLIC ProSetBarPos (int i)
{
   if (ghWnd)
   {
      SendDlgItemMessage(ghWnd,ID_BAR,BAR_SETPOS,i,0L);
      return TRUE;
   }
   return FALSE;
}

BOOL PUBLIC ProDeltaPos (int i)
{
   if (ghWnd)
   {
      SendDlgItemMessage(ghWnd,ID_BAR,BAR_DELTAPOS,i,0L);
      return TRUE;
   }
   return FALSE;
}

void PUBLIC ProToTop(void)
{
   if (ghWnd)
      BringWindowToTop(ghWnd);
}


