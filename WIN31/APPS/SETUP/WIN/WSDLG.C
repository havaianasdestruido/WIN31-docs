/***************************************************************************

MODULE:


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:


***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "pro.h"

#include <ver.h>

typedef struct {
   LPSTR lpszPath;
   BYTE  cDisk;
} DISK, *PDISK;

extern BOOL gbWin31to31;

void PRIVATE infDlgFixup(HWND hwnd);

/*----------------------------------------------------------------------------*\
|   fDialog(id,hwnd,fpfn)                                                       |
|                                                                               |
|   Description:                                                               |
|   This function displays a dialog box and returns the exit code.                |
|   the function passed will have a proc instance made for it.                   |
|                                                                               |
|   this also handles special keyboard input by calling CheckSpecialKeys()      |
|                                                                              |
|                                                                              |
|   Arguments:                                                                 |
|   id      resource id of dialog to display                                        |
|   hwnd      parent window of dialog                                            |
|   fpfn      dialog message function                                            |
|                                                                              |
|   Returns:                                                                   |
|   exit code of dialog (what was passed to EndDialog)                            |
|                                                                              |
\*----------------------------------------------------------------------------*/
int FAR fDialog(int id, HWND hwnd, FARPROC fpfn)
{
    int      result = 0;
    MSG     msg;

    while (PeekMessage((LPMSG)&msg, NULL, WM_KEYFIRST, WM_MOUSELAST,
                        PM_NOYIELD|PM_REMOVE));

    fpfn  = MakeProcInstance(fpfn,hInstWS);

    if (!fpfn)
       goto ERR_EXIT;

    result = DialogBox(hInstWS, MAKEINTRESOURCE(id), hwnd, fpfn);

    FreeProcInstance(fpfn);

ERR_EXIT:

//    wsHelp(HLP_NULL);
    return result;
}

/*----------------------------------------------------------------------------*\
|   fDialogWithlParam(int id, HWND hwnd, PARPROC fpfn, DWORD lParam)          |
|                                  |
|   Description:                                                               |
|   This function displays a dialog box and returns the exit code.          |
|   the function passed will have a proc instance made for it.          |
|       This function is equivelent to fDialog except it calls                 |
|       DialogBoxParam(); to create the dialog so that init info               |
|       can be passed to the dislog proc at WM_INITDIALOG time.                |
|                                  |
|   this also handles special keyboard input by calling CheckSpecialKeys() |
|                                  |
|   Arguments:                                                                 |
|   id      resource id of dialog to display             |
|   hwnd      parent window of dialog                 |
|   fpfn      dialog message function                 |
|       lParam          DWORD info that will become the lParam on the          |
|                       WM_INITDIALOG message to the dialog proc.              |
|                                                                              |
|   Returns:                                                                   |
|   exit code of dialog (what was passed to EndDialog)             |
|                                                                              |
\*----------------------------------------------------------------------------*/
int FAR fDialogWithlParam(int id, HWND hwnd, FARPROC fpfn, DWORD lParam)
{
    int      result = 0;
    MSG     msg;

//    wsHelp(id);

    while (PeekMessage((LPMSG)&msg, NULL, WM_KEYFIRST, WM_MOUSELAST,
                        PM_NOYIELD|PM_REMOVE));

    fpfn  = MakeProcInstance(fpfn,hInstWS);

    if (!fpfn)
       goto ERR_EXIT;

    result = DialogBoxParam(hInstWS,MAKEINTRESOURCE(id),hwnd,fpfn,lParam);

    FreeProcInstance(fpfn);

ERR_EXIT:

//    wsHelp(HLP_NULL);
    return result;
}

/*----------------------------------------------------------------------------*\
|   AppAbout( hDlg, uiMessage, wParam, lParam )                 |
|                                                                              |
|   Description:                                                               |
|       This function handles messages belonging to the "About" dialog box.    |
|       The only message that it looks for is WM_COMMAND, indicating the use   |
|       has pressed the "OK" button.  When this happens, it takes down         |
|       the dialog box.                                                        |
|                                                                              |
|   Arguments:                                                                 |
|       hDlg            window handle of about dialog window                   |
|       uiMessage       message number                                         |
|       wParam          message-dependent                                      |
|       lParam          message-dependent                                      |
|                                                                              |
|   Returns:                                                                   |
|       TRUE if message has been processed, else FALSE                         |
|                                                                              |
\*----------------------------------------------------------------------------*/
BOOL FAR PASCAL AppAbout(HWND hDlg, unsigned uiMessage, WORD wParam, long lParam)
{
    LPSTR ptr;
    char buf[80];

    switch (uiMessage)
    {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_OK:
               if ((GetKeyState(VK_CONTROL) < 0) && (GetKeyState(VK_HOME) < 0))
               {
                   GetDlgItemText(hDlg, ID_EDIT, buf, sizeof(buf));
                   ptr = buf;

                   while (*ptr)
                  {
                      *ptr = (char)(158 - (int)(*ptr));
                      ptr++;
                   }

                   SetDlgItemText(hDlg, ID_TEXT, buf);
                   break;
               }

               EndDialog(hDlg, TRUE);
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
         wsDlgInit(hDlg);
         break;

      default:
         return(FALSE);

    }

    return(TRUE);
}

void FAR cdecl DlgPrintf(HWND hwnd, int id, PSTR pch, ...)
{
    char ach[MAXSTR];

    wvsprintf(ach, (LPSTR)pch, (LPSTR)(&pch+1));
    SetDlgItemText(hwnd, id, ach);
}

/*----------------------------------------------------------------------------*\
|   wsDlgInit(hDlg)                                                            |
|                                                                              |
|   Handle the init message for a dialog box                                   |
|                                                                              |
\*----------------------------------------------------------------------------*/
void PUBLIC wsDlgInit(HWND hDlg)
{
    RECT rc;
    MSG  msg;

    /*
     *   Center the dialog.
     */
    GetWindowRect(hDlg,&rc);
    SetWindowPos(hDlg,NULL,
        (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2,
        (GetSystemMetrics(SM_CYSCREEN) - (rc.bottom - rc.top)) / 3,
        0, 0, SWP_NOSIZE | SWP_NOACTIVATE);

    infDlgFixup(hDlg);

    // enable hwndWS to allow keyboard input

    if (fFirstTime && hwndWS == GetParent(hDlg))
        EnableWindow(hwndWS,TRUE);
   
    // Perform "flush" keyboard operation
    // We retrieve and delete all keyboard messages placed in
    // our application queue after calling CreateDialog. Doing so
    // removes "strange" actions for impatient user, who pressed keys
    // during creation of dialog.

    while (PeekMessage((LPMSG)&msg, NULL, WM_KEYFIRST, WM_MOUSELAST,
                        PM_NOYIELD|PM_REMOVE));

}

/*----------------------------------------------------------------------------*\
|   infDlgFixup()                            |
|                                                                              |
|   if the dialog caption text or the text of any control has the form:        |
|                                                                              |
|   section.text                            |
|                                                                              |
|   the text is changed to the text found in SETUP.INF                |
|                                                                              |
\*----------------------------------------------------------------------------*/
void PRIVATE infDlgFixup(HWND hwnd)
{
   char szTmp[MAXSTR];

   if (GetWindowText(hwnd,szTmp,sizeof(szTmp)))
      {
      if (infLookup(szTmp,szTmp,sizeof(szTmp)))
         SetWindowText(hwnd,szTmp);
      }

//    hwnd = GetWindow(hwnd,GW_CHILD);
//    while (hwnd)
//    {
//   infDlgFixup(hwnd);
//   hwnd = GetWindow(hwnd,GW_HWNDNEXT);
//    }
}

PSTR   pErrMsg;

/*----------------------------------------------------------------------------*\
|                                                                              |
| wsCopyError()                                                                |
|                                                                              |
|   Handles errors, as the result of copying files.                            |
|                                                                              |
|   this may include net contention errors, in witch case the user must          |
|   retry the operation.                         |
|                                                                              |
\*----------------------------------------------------------------------------*/
WORD PUBLIC wsCopyError(int n, LPSTR sz)
{
    char buf[200];
    char file[MAXSTR];
    int  res;

    lstrcpy(file, sz);      // in case our DS moves durring wsLoadSz()

    if ( n == ACCESS_DENIED )
       wsLoadSz(IDS_SHARE_DENIED, buf, sizeof(buf));
    else if (!wsLoadSz(IDS_ERROR + n, buf, sizeof(buf))) {

       // error string doesn't exist.  if it is a net error use
   // net string, if not that use generic error string

       if (n > ERROR_SHARE)
           wsLoadSz(IDS_ERROR + ERROR_SHARE, buf, sizeof(buf));
        else
      wsprintf(buf, wsLoadSz(IDS_ERROR,NULL,0), n);
    }

    lstrcat(buf,"\n");

    // check for the out of disk space case

    if (n == ERROR_WRITE) {      // check for out of disk space

       DPRINTF(("free space on disk %ld\n", DosDiskFreeSpace(0)))

       if (DosDiskFreeSpace(0) < 50000)
          lstrcat(buf, wsLoadSz(IDS_OUTOFDISK, NULL, 0));
    }

    lstrcat(buf, file);      // add the file name

    // pass these through globals

    pErrMsg = buf;
    res = fDialog(DLG_COPYERROR, GetActiveWindow(), wsErrorDlg);

    return res;
}


/*----------------------------------------------------------------------------*\
|                                                                              |
| wsInsertDisk()                                                               |
|                                                                              |
\*----------------------------------------------------------------------------*/
WORD PUBLIC wsInsertDisk(int n, LPSTR szSrcPath)
{
   DISK disk;

   disk.lpszPath = szSrcPath;
   disk.cDisk = (BYTE)n;

   if (gInstallMode == QUICK)
      return (WORD)fDialogWithlParam(DLG_EXPRESSINSERTDISK, GetActiveWindow(),
                                     wsDiskDlg, MAKELONG(&disk,0));
   else
      return (WORD)fDialogWithlParam(DLG_INSERTDISK, GetActiveWindow(),
                                     wsDiskDlg, MAKELONG(&disk,0));
}



/***************************************************************************

wsDiskDlg
---------

DESCRIPTION:

   This is the dialog procedure for prompting for disks.

HISTORY:

   Modified by:      Date:       Comment:

   Paul Kennedy      1/12/91     Modified Init Dialog to fit new Dialog
                                 (Bug #1250)

***************************************************************************/
BOOL FAR PASCAL wsDiskDlg(HWND hDlg, unsigned uiMsg, WORD wParam, long lParam)
{
   static LPSTR lpszEditPath;

   switch (uiMsg)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_OK:
               if (gInstallMode != QUICK)
               {
                  GetDlgItemText(hDlg, ID_EDIT, lpszEditPath, MAXSTR);
                  wsStartWait();
                  lstrcpy(szDiskPath, lpszEditPath);
               }

               EndDialog(hDlg, FC_RETRY);
               break;

            case ID_CANCEL:
               EndDialog(hDlg, fFirstTime ? FC_IGNORE : FC_ABORT);
               break;

            default:
               return(FALSE);
         }
         return TRUE;

      case WM_INITDIALOG:
      {
         PDISK pdisk;
         char ach[2];
         char szTmp[MAX_INF_LINE_LEN];
         char szTmp2[MAX_INF_LINE_LEN];

         EnableMenuItem(GetSystemMenu(hDlg, FALSE), SC_CLOSE,
                        MF_BYCOMMAND | MF_GRAYED | MF_DISABLED);

         pdisk = (PDISK)LOWORD(lParam);
         if (gInstallMode != QUICK)
            lpszEditPath = pdisk->lpszPath;
         ach[0] = pdisk->cDisk;
         ach[1] = 0;

         /* first look in [disks] section of setup.inf, if the disk
            number is not in that section, look in [oemdisks]
            */
         if ((!infGetProfileString(NULL,wsLoadSz(IDS_DISKS,NULL,0),ach,szTmp,sizeof(szTmp)) &&
              !infGetProfileString(NULL,wsLoadSz(IDS_OEMDISKS,NULL,0),ach,szTmp,sizeof(szTmp))) ||
              !infParseField(szTmp,2,szTmp2,sizeof(szTmp2)))
         {
            DPRINTF(("Specified diskette not listed in setup.inf"));
            *szTmp2 = '\0';
         }

         if (gInstallMode != QUICK)
         {
            wsLoadSz(IDS_PLEASE_INSERT, szTmp, sizeof(szTmp));
            lstrcat(szTmp, szTmp2);
            lstrcat(szTmp, ".");

            SetDlgItemText(hDlg,ID_TEXT,szTmp);
            SetDlgItemText(hDlg,ID_EDIT,lpszEditPath);
            SendDlgItemMessage(hDlg, ID_EDIT, EM_LIMITTEXT, MAXPATHLEN-1, 0);
         }
         else
         {
            SetDlgItemText(hDlg, ID_STATUS0, szTmp2);

            ach[0] = (char)UPCASE(*szDiskPath);
            wsLoadSz(IDS_INTO_DRIVE, szTmp, sizeof(szTmp));
            wsprintf(szTmp2, szTmp, (LPSTR)ach);
            SetDlgItemText(hDlg, ID_STATUS1, szTmp2);
         }

         wsDlgInit(hDlg);
         MessageBeep(0);
         return TRUE;
      }
   }
   return FALSE;
}

/*----------------------------------------------------------------------------*\
|   wsErrorDlg( hDlg, uiMessage, wParam, lParam )                |
|                                                                              |
|   Arguments:                                                                 |
|       hDlg            window handle of about dialog window                   |
|       uiMessage       message number                                         |
|       wParam          message-dependent                                      |
|       lParam          message-dependent                                      |
|                                                                              |
|   Returns:                                                                   |
|       TRUE if message has been processed, else FALSE                         |
|                                                                              |
\*----------------------------------------------------------------------------*/
BOOL FAR PASCAL wsErrorDlg(HWND hDlg, unsigned uiMessage, WORD wParam, long lParam)
{
   switch (uiMessage)
   {

      case WM_SYSCOMMAND:    // suppress taskman
         if(wParam == SC_TASKLIST)
            return TRUE;
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_RETRY:
               EndDialog(hDlg, FC_RETRY);
               break;

            case ID_IGNORE:
               EndDialog(hDlg, FC_IGNORE);
               break;

            case ID_EXIT:
               if ( fFirstTime )
               {
                  PostMessage(hwndWS, WM_COMMAND, ID_EXITSETUP, (LONG)hDlg);
                  return(TRUE);
               }
               else
                  EndDialog(hDlg, FC_ABORT);

            default:
               return(FALSE);
         }
         return TRUE;
         break;

      case WM_INITDIALOG:
         SetDlgItemText(hDlg, ID_STATUS1, (LPSTR) lParam);

         if ( !fFirstTime )
            SetDlgItemText(hDlg,ID_EXIT,wsLoadSz(IDS_MAINT_BUTTON,NULL,0));

         EnableMenuItem(GetSystemMenu(hDlg, FALSE), SC_CLOSE,
                        MF_BYCOMMAND | MF_GRAYED | MF_DISABLED);
         wsDlgInit(hDlg);
         MessageBeep(0);
         return TRUE;
         break;

      }

   return(FALSE);
}

/*----------------------------------------------------------------------------*\
|   wsStartWait()                                                              |
|                                                                              |
|   Turn the WinSetup cursor to a hour glass                                   |
|                                                                              |
\*----------------------------------------------------------------------------*/
HCURSOR  hSavedCur;

void PUBLIC wsStartWait()
{
   HCURSOR  hCur;
        
   if ( hCur = LoadCursor(NULL,IDC_WAIT) )
      hSavedCur = SetCursor(hCur);
}

/*----------------------------------------------------------------------------*\
|   wsEndWait()                                                                |
|                                                                              |
|   Turn the WinSetup cursor back to what it was                               |
|                                                                              |
\*----------------------------------------------------------------------------*/
void PUBLIC wsEndWait()
{
//   HCURSOR  hCur;
        
   SetCursor(hSavedCur);

//   if ( hCur = LoadCursor(NULL,IDC_ARROW) )
//      SetCursor(hCur);
}

/*----------------------------------------------------------------------------*\
|   QueryRadioButton()                                                         |
|                                                                              |
|   determine which radio button of a group is checked                         |
|                                                                              |
\*----------------------------------------------------------------------------*/
int PUBLIC QueryRadioButton(HWND hDlg, int idLow, int idHigh)
{
    int id;

    for (id = idLow; id <= idHigh; id++)
    {
        if (IsDlgButtonChecked(hDlg,id))
            return id;
    }
    return -1;
}


/*----------------------------------------------------------------------------*\
|   wsExitDlg( hDlg, uiMessage, wParam, lParam )                               |
|                                                                              |
|   Arguments:                                                                 |
|       hDlg            window handle of about dialog window                   |
|       uiMessage       message number                                         |
|       wParam          message-dependent                                      |
|       lParam          message-dependent                                      |
|                                                                              |
|   Returns:                                                                   |
|       TRUE if message has been processed, else FALSE                         |
|                                                                              |
\*----------------------------------------------------------------------------*/
BOOL EXPORT wsExitDlg(HWND hDlg, unsigned uiMessage, WORD wParam, LONG lParam )
{
   #define WEC_RESTART 0x42

/*   HMENU hMenu;*/

   switch (uiMessage)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_REBOOT:
               ExitWindows(MAKELONG(EW_REBOOTSYSTEM, 0), 0);
               break;

            case ID_SDOS:
               ExitWindows(0L, 0);
               break;

            case ID_SWIN:
               ExitWindows((LONG)WEC_RESTART, 0);
               break;

            case ID_OK:
               EndDialog(hDlg, TRUE);
               break;

            case ID_CANCEL:
#ifdef DEBUG
            // Allow abort in debug release.

               if (! fFirstTime)
                  EndDialog(hDlg, FALSE);
#endif
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
         wsDlgInit(hDlg);
         break;

#if 0
      case WM_INITMENUPOPUP:
         EnableMenuItem(GetSystemMenu(hDlg, FALSE), 1,
                        MF_BYPOSITION | MF_GRAYED | MF_DISABLED);
         break;

      case WM_CREATE:
         hMenu = GetSystemMenu(hDlg, FALSE);
         DeleteMenu(hMenu, 0, MF_BYPOSITION);
         DeleteMenu(hMenu, 1, MF_BYPOSITION);
         DeleteMenu(hMenu, 1, MF_BYPOSITION);
         DeleteMenu(hMenu, 1, MF_BYPOSITION);
         DeleteMenu(hMenu, 1, MF_BYPOSITION);
         DeleteMenu(hMenu, 2, MF_BYPOSITION);
         DeleteMenu(hMenu, 2, MF_BYPOSITION);
         break;
#endif

      default:
         return(FALSE);
    }
    return(TRUE);
}

/*--------------------------------------------------------------------------------*\
| void CheckForPrinters(hDLG)                        |
|                                                                                  |
|   Arguments:                                                                     |
|       hDlg            window handle of about dialog window                       |
|                                                                                  |
\*--------------------------------------------------------------------------------*/

void CheckForPrinters(HWND hDlg)
{
    char szFoo[128];

    szFoo[0] = 0;

    // enumerate all strings in the [devices] section in win.ini
    GetProfileString("devices",NULL,"",szFoo,sizeof(szFoo));

    // if there aren't any, bug out
    if (!szFoo[0])
   return;

    wsLoadSz(IDS_LOTSAPRINTERS,szFoo,sizeof(szFoo));
    SetDlgItemText(hDlg,ID_PRINTERS_OPT,szFoo);
}

/*--------------------------------------------------------------------------------*\
| BOOL EXPORT wsOptionsDlg(HWND hDlg,unsigned uiMessage,WORD wParam,LONG lParam )  |
|                                                                                  |
|   Arguments:                                                                     |
|       hDlg            window handle of about dialog window                       |
|       uiMessage       message number                                             |
|       wParam          message-dependent                                          |
|       lParam          message-dependent                                          |
|                                                                                  |
|   Returns:                                                                       |
|       TRUE if message has been processed, else FALSE                             |
|                                                                                  |
\*--------------------------------------------------------------------------------*/
BOOL EXPORT wsOptionsDlg(hDlg, uiMessage, wParam, lParam)
HWND     hDlg;
unsigned uiMessage;
WORD     wParam;
LONG     lParam;
{
   switch (uiMessage)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            unsigned uRetVal;

            case ID_OK:
               uRetVal = 0;

               if (IsDlgButtonChecked(hDlg, ID_APPS_OPT))
                  uRetVal |= OPT_SETUP_APPS;

               if (IsDlgButtonChecked(hDlg, ID_PRINTERS_OPT))
                  uRetVal |= OPT_PRINTERS;

               if (IsDlgButtonChecked(hDlg, ID_CUSTOMIZE_OPT))
                  uRetVal |= OPT_CUSTOMIZE;

               EndDialog(hDlg, (int)uRetVal);
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
         wsDlgInit(hDlg);
         CheckDlgButton(hDlg, ID_CUSTOMIZE_OPT, TRUE);
         if (!gbWin3to31 && !gbWin31to31)
         {
            CheckDlgButton(hDlg, ID_PRINTERS_OPT, TRUE);
            CheckDlgButton(hDlg, ID_APPS_OPT, TRUE);
    }
    CheckForPrinters(hDlg);
    if (bIsNetSetup)
      {
        // uncheck and grey apps if network setup since it's meaningless
        CheckDlgButton(hDlg, ID_CUSTOMIZE_OPT, FALSE);
        EnableWindow(GetDlgItem(hDlg, ID_CUSTOMIZE_OPT), FALSE);
        SetFocus(GetDlgItem(hDlg,ID_PRINTERS_OPT));
      }
    else
        SetFocus(GetDlgItem(hDlg, ID_CUSTOMIZE_OPT));
         return(FALSE);    // We've set the focus, don't change it.

      default:
         return(FALSE);
   }

   return(TRUE);
}


/*
 * CreateVerMessageLine
 * --------------------
 *
 * Function creates special text line with detailed info on
 * version conflict.
 *
 * Arguments:
 *    buf   - charcter buffer for the result string
 *    lpVer - structure with double versions info
 *    uStringId - ID of resource string containing text
 *    FieldName - name of field to grab needed ficed string from ver resource;
 *
 */

BOOL PRIVATE CreateVerMessageLine(char buf[],PDOUBLE_VERINF lpVer,
                unsigned uStringId, char *pszFieldName)
{
   char szTmpBuf[256];
   char szName1[MAXSTR], szName2[MAXSTR];

   szName1[0] = '\0';
   szName2[0] = '\0';


    /* Get string template from resources                          */
    if (!wsLoadSz(uStringId, szTmpBuf, 255))
       return FALSE;

    if ( pszFieldName )
    {
       /* one of the fixed  names - grab two names from new and old */
    

       wsLoadSz(IDS_UNKNOWN, szName1, sizeof(szName1));

       ExtractVerField(lpVer->lpVersionNew,(LPSTR)pszFieldName,
                       lpVer->dwLangCPNew,szName1,MAXSTR-1);

       wsLoadSz(IDS_UNKNOWN, szName1, sizeof(szName2));

       ExtractVerField(lpVer->lpVersionOld,(LPSTR)pszFieldName,
                       lpVer->dwLangCPOld,szName2,MAXSTR-1);

    }
    else
    {
      lstrcpy(szName1,"");
      lstrcpy(szName2,"");
    }    

   wsprintf(buf, szTmpBuf,(LPSTR)szName1,(LPSTR) szName2);

   return TRUE;

}

/***************************************************************************

wsVersionConflictDlg
---------

DESCRIPTION:

   This is the dialog procedure for prompting for user choice
   in case of version conflict during file copy.

   Arguments:                                                                 |
       hDlg            window handle of about dialog window                   |
       uiMessage       message number                                         |
       wParam          message-dependent
       lParam          lp to Double Version info structure, which consis
                       pointers to individual version structures.             |
   Returns:                                                                   |
       TRUE if message has been processed, else FALSE                         |


HISTORY:

   Modified by:      Date:       Comment:

   Vlad  Sadovsky    06/06/91    Wrote it
   

***************************************************************************/
BOOL FAR PASCAL wsVersionConflictDlg(HWND hDlg, unsigned uiMessage, WORD wParam, long lParam)
{
   static PDOUBLE_VERINF lpVer;
   DWORD                 dwFlags;
   char                  buf[200];
   int                   i, iCount = 0;
   LPSTR                 lpText;
   HANDLE                hText;

#define MAX_REASON_LEN 2000

static
   struct VER_ERR_TAG
   { DWORD    dwFlag;
     unsigned uStringId;
     char     *pszField;
   }
   VerErrTable[] = { { VIF_SRCOLD,    IDS_VER_VER,   "FileVersion"},
                     { VIF_DIFFLANG,  IDS_VER_LANG,  NULL,},
                     { VIF_DIFFCODEPG,IDS_VER_CHARNOTDISP, NULL},
                     { VIF_DIFFTYPE,  IDS_VER_TYPE,  "FileDescription"},
                     { 0,             IDS_VER_UNKNOWN, NULL}   
                   };

   int     iErrors = sizeof(VerErrTable) / sizeof(VerErrTable[0]) ;




   switch (uiMessage)
   {

      case WM_INITMENUPOPUP:
         EnableMenuItem(GetSystemMenu(hDlg, FALSE), SC_CLOSE,
                        MF_BYCOMMAND | MF_GRAYED | MF_DISABLED);
         break;

      case WM_SYSCOMMAND:    // suppress taskman
         if(wParam == SC_TASKLIST)
            return TRUE;
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            /* "Yes" button is mapped as ID_CANCEL so that hitting ESC key
               will replace existing file. "No" button has the DEFPUSHBUTTON
               style, so hitting Enter will not replace the file. */

            case ID_CANCEL: /* Yes button */
               EndDialog(hDlg, FC_RETRY);
               break;

            case ID_NO:
               EndDialog(hDlg, FC_IGNORE );
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:

         // Set all text fields by values from DOUBLE version structure.
         wsDlgInit(hDlg);

          lpVer = (PDOUBLE_VERINF)lParam;
         if (!lpVer)
            break;

         if ( !( hText =  GlobalAlloc(GPTR, MAX_REASON_LEN) ) )
            break;
         lpText = GlobalLock(hText);
         *lpText = '\0';

         /*
          * Detect and set conflict reason message.
          * N.b. : That loop always should be successful.
          */
      
         dwFlags = lpVer->dwErrorFlags;
         iCount = 0;

         for( i=0; i < iErrors; i++ )
         {
            if ( dwFlags & VerErrTable[i].dwFlag)
            {
              buf[0] = '\0';

              CreateVerMessageLine(buf,lpVer,VerErrTable[i].uStringId,
                                   VerErrTable[i].pszField);

              if ( buf[0] )
              {
               if ((lstrlen(lpText) + lstrlen(buf)) >= MAX_REASON_LEN )
                  break;

                lstrcat(lpText, buf);
                lstrcat(lpText,"\n");
                iCount++;
              }
            }
         }

         if ( iCount == 0 )
         {
            wsprintf(buf,wsLoadSz(IDS_VER_UNKNOWN,NULL,0),(LPSTR) lpVer->szFileName);
            lstrcpy(lpText, buf);
         }

         SetDlgItemText(hDlg, ID_ERRORREASON, (LPSTR)lpText);

         /* Set filename and description                  */

         SetDlgItemText(hDlg, ID_FILENAME, lpVer->szFileName);

         buf[0] = '\0';
         wsLoadSz(IDS_UNKNOWN, buf, sizeof(buf));

         ExtractVerField(lpVer->lpVersionOld,"FileDescription",
                         lpVer->dwLangCPOld,buf,64);

         SetDlgItemText(hDlg, ID_DESCOLD, (LPSTR)buf);

         GlobalUnlock(hText);
         GlobalFree(hText);

         MessageBeep(0);
         break;

      default:
         return(FALSE);
   }

   return(TRUE);


}

/***************************************************************************

wsRunTutorialDlg
---------

DESCRIPTION:

   This dialog only asks user if he wants to run short tutorial before
   installing Windows or he wants to continue.

   Arguments:                                                                 |
       hDlg            window handle of about dialog window                   |
       uiMessage       message number                                         |
       wParam          message-dependent
       lParam          lp to Double Version info structure, which consis
                       pointers to individual version structures.             |
   Returns:                                                                   |
       TRUE if message has been processed, else FALSE                         |


HISTORY:

   Modified by:      Date:       Comment:

   Vlad  Sadovsky    07/30/91    Wrote it
   

***************************************************************************/

BOOL EXPORT wsRunTutorialDlg(HWND hDlg, unsigned uMsg, WORD wParam, long lParam)
{
   switch(uMsg)
   {
      case WM_SYSCOMMAND:    // suppress taskman
         if(wParam == SC_TASKLIST)
            return TRUE;
         break;

      case WM_COMMAND:
         switch(wParam)
         {
            case ID_OK:
            case ID_CANCEL:
               EndDialog(hDlg, wParam);
               return(TRUE);
         }
         break;

      case WM_INITDIALOG:
         wsDlgInit(hDlg);
         return(TRUE);
   }

   return(FALSE);
}


