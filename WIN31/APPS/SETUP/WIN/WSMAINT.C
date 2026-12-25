/***************************************************************************

MODULE:

   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   mikecole          09/25/91    Lots-o-changes wireing in new file object list
                                 management code.

***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "wsindex.h"
#include "pro.h"
#include "frogman.h"
#include "helpcon.h"

// Defines used only locally.

#define APPROX_CORE_SIZE 4600000L   // 4.6 M


#define INSTALLED        1
#define NOT_INSTALLED    2

#define WS_DELETE       (WM_USER + 406)
#define WS_CANCEL       (WM_USER + 407)
#define WS_DELETE_ALL   (WM_USER + 408)
#define WS_NO_DELETE    (WM_USER + 409)

// declared in wsupart.c needed here too !

extern char szHelpFile[];
extern BOOL gbDiskSpaceFreed;
extern BOOL gbWin31to31;      // declared in ws.c

/* local function prototypes */

BOOL     EXPORT  wsConfirmDlg(HWND, WORD, WORD, DWORD);
void     PRIVATE wsTrashem(HWND hwnd);
BOOL     PRIVATE wsIsFileInUse(char *);
VOID     PRIVATE wsAddRemoveComponents(NPCUSTOMINFO, HWND);
WORD     PRIVATE wsConfirmDelete(HWND, PSTR, HWND *);
unsigned PRIVATE wsFilterList(WORD wFilter);
VOID     PRIVATE wsInitAddRemoveItem(HWND, WORD, DWORD, WORD);
DWORD    PRIVATE wsInitPartialDlg(HWND, NPCUSTOMINFO);

/*----------------------------------------------------------------------------*\
|   wsMaintainDlg
|                                                                              |
|   Returns:                                                                   |
|       TRUE if message has been processed, else FALSE                         |
|                                                                              |
\*----------------------------------------------------------------------------*/
BOOL EXPORT wsMaintainDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   char              buf[MAXSTR];
   static BOOL       bHelpCalled = FALSE;
   static HICON      hiconOld = NULL;
   static CUSTOMINFO CustomInfo = { {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, 0 };

   switch (wMsg)
      {
      case WM_CLOSE:
         DestroyWindow(hDlg);
         break;

      case WM_DESTROY:
         if (bHelpCalled)
            WinHelp(hDlg, szHelpFile, HELP_QUIT, 0L);

         // restore this so everyone else isn't screwed
         if (hiconOld)
            SetClassWord(hDlg, GCW_HICON, hiconOld);

         hwndDlg = 0;
         PostQuitMessage(0);
         break;

      case WM_COMMAND:
         switch (wParam)
            {
            case MENU_CHANGE:
               fDialog(DLG_CHANGESET,hDlg,wsChangeSettingsDlg);
               goto UPDATE_DISPLAY;
               break;

            case MENU_INSTALL:
               wsInstallApps(hDlg, NULL, INTERACTIVE);
               break;

            case MENU_ADD_REMOVE:
               //Partial install dialog.
               fDialogWithlParam(DLG_ADD_REMOVE_MAINT, hDlg, wsAddRemoveDlg,
                                                 (DWORD)(WORD)&CustomInfo);

               // Destroy any customization dialogs created.
               NukeCustomizeDlgs(&CustomInfo);

               BringWindowToTop(hDlg);
               break;

            case MENU_HELPINDEX:
            case MENU_HELPSEARCH:
            case MENU_HELPONHELP:

               if (*szHelpFile == 0)
                  break;

               bHelpCalled = TRUE;

               if (wParam == MENU_HELPINDEX)
                  WinHelp(hDlg, szHelpFile, HELP_CONTEXT, MAINTAIN_INDEX);

               else if (wParam == MENU_HELPONHELP)
                  WinHelp(hDlg, szHelpFile, HELP_HELPONHELP, 0L);
               else
                  WinHelp(hDlg, szHelpFile, HELP_PARTIALKEY,(DWORD)(LPSTR)"");

               WinHelp(hDlg, szHelpFile, HELP_SETINDEX, MAINTAIN_INDEX);

               break;

            case MENU_ABOUT:
               fDialog(DLG_ABOUT, hDlg, AppAbout);
               break;

            case MENU_EXIT:
               DestroyWindow(hDlg);
               break;

            case ID_EXITSETUP:
               if (!QueryExit(LOWORD(dwParam)))
                  return 0L;

               /* There are no other good way to exit app */
               DosExit(-1);

               PostMessage(hwndWS,WM_CLOSE,0,0L);
               return FALSE;
               break;

            default:
               return FALSE;
            }
         break;

      case WM_INITDIALOG:
         wsDlgInit(hDlg);

         // hack!  we set the class word here so that when we
         // are minimized we use the setup icon.

         hiconOld = (HICON)GetClassWord(hDlg, GCW_HICON);
         SetClassWord(hDlg, GCW_HICON, LoadIcon(hInstWS, MAKEINTRESOURCE(IDI_SETUP)));

UPDATE_DISPLAY:

         SetDlgItemText(hDlg, ID_DISPLAY ,GetDriverName(szDisplay, buf));
         SetDlgItemText(hDlg, ID_KEYBOARD,GetDriverName(szKeytype, buf));
         SetDlgItemText(hDlg, ID_MOUSE   ,GetDriverName(szMouse,   buf));
         SetDlgItemText(hDlg, ID_NETWORK ,GetDriverName(szNetwork, buf));

         if (dwParam)
            return FALSE;
         else
            return TRUE;

         break;

      default:
         return FALSE;
      }
   return TRUE;
}

/* wsAddRemoveDlg
 *
 * Dialog proc that handles the Add/Remove windows components dialog
 * from the maintain mode of setup.
 *
 */
BOOL EXPORT wsAddRemoveDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   static NPCUSTOMINFO npCustomInfo;
   int iSectResID;
   HWND *hChildDlg;
   WORD wDestDrive;
   DWORD ulSum;
   DWORD ulCoreDelta;
   char szBuf[MAXSTR];
   char szDispBuf[MAXSTR];

   switch (wMsg)
   {
      case WM_SYSCOMMAND:      // suppress taskman
         if (wParam != SC_TASKLIST)
            return(FALSE);
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_README:
               iSectResID = IDS_README;
               hChildDlg = &npCustomInfo->Readme.hDlg;
               goto Update;

            case ID_ACCESSORIES:
               iSectResID = IDS_APPS;
               hChildDlg = &npCustomInfo->Accessories.hDlg;
               goto Update;

            case ID_GAMES:
               iSectResID = IDS_GAMES;
               hChildDlg = &npCustomInfo->Games.hDlg;
               goto Update;

            case ID_SAVERS:
               iSectResID = IDS_SCRS;
               hChildDlg = &npCustomInfo->Savers.hDlg;
               goto Update;

            case ID_WALLPAPER:
               iSectResID = IDS_BMPS;
               hChildDlg = &npCustomInfo->Wallpaper.hDlg;
Update:
               wsUpdateDlgText(hDlg, wParam, IsDlgButtonChecked(hDlg, wParam),
                               iSectResID, hChildDlg);
               break;

            case ID_CUSTOM_README:
               hChildDlg = &npCustomInfo->Readme.hDlg;
               goto customize;

            case ID_CUSTOM_ACCESSORIES:
               hChildDlg = &npCustomInfo->Accessories.hDlg;
               goto customize;

            case ID_CUSTOM_GAMES:
               hChildDlg = &npCustomInfo->Games.hDlg;
               goto customize;

            case ID_CUSTOM_SAVERS:
               hChildDlg = &npCustomInfo->Savers.hDlg;
               goto customize;

            case ID_CUSTOM_WALLPAPER:
               hChildDlg = &npCustomInfo->Wallpaper.hDlg;
               goto customize;

customize:
               EnableWindow(hDlg,FALSE);
               wsCustomize(hDlg, wParam, hChildDlg, NULL);
               EnableWindow(hDlg,TRUE);
               SetFocus(hDlg);
               break;

            case ID_OK:          // Continue button.
               // Keep track of check box states.
               if (fFirstTime)
               {
                  npCustomInfo->Readme.wBox = IsDlgButtonChecked(hDlg, ID_README);
                  npCustomInfo->Accessories.wBox = IsDlgButtonChecked(hDlg, ID_ACCESSORIES);
                  npCustomInfo->Games.wBox = IsDlgButtonChecked(hDlg, ID_GAMES);
                  npCustomInfo->Savers.wBox = IsDlgButtonChecked(hDlg, ID_SAVERS);
                  npCustomInfo->Wallpaper.wBox = IsDlgButtonChecked(hDlg, ID_WALLPAPER);
               }

               if (! fFirstTime) {
                  // Copy / delete files.
                  EnableWindow(hDlg,FALSE);
                  wsAddRemoveComponents(npCustomInfo, hDlg);
                  GetDlgItemText(hDlg, ID_CURR_USED_KB, szBuf, sizeof(szBuf));
               }
               else
                  /* Calculate the change in installed component size. */
                  GetDlgItemText(hDlg, ID_REQUIRED_KB, szBuf, sizeof(szBuf));

               npCustomInfo->lDiskSpaceDelta = atol(szBuf);
               EndDialog(hDlg, 0);
               break;

            case ID_CANCEL:
               /* N.b., we depend upon this case only getting run in
                * maintenance mode. */

               /* The change in installed component size is 0 for CANCEL. */
               npCustomInfo->lDiskSpaceDelta = 0;

               EndDialog(hDlg, 0);
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:

         // Put up hourglass.
         wsStartWait();

         // Remember pointer to Custom Dialog info struct.
         npCustomInfo = (NPCUSTOMINFO)dwParam;

         // Initialize customization numbers.
         ulSum = wsInitPartialDlg(hDlg, npCustomInfo);

         // Paste in "Bytes required:" value.

         wsprintf(szBuf, "%lu", ulSum);                     // Convert long to string.
         wsNumericFormat(szBuf, szDispBuf);                 // Format string for display.

         if (fFirstTime)
            SetDlgItemText(hDlg, ID_REQUIRED_KB, szDispBuf);
         else
         {
            gbDiskSpaceFreed = FALSE;
            SetDlgItemText(hDlg, ID_STATUS0,
                           wsLoadSz(IDS_DISKSPACE_EXTRA, NULL, 0));
            SetDlgItemText(hDlg, ID_CURR_USED_KB, szDispBuf);
            SetDlgItemText(hDlg, ID_REQUIRED_KB, "0");
         }

         // Paste in "Bytes free:" value.

         wDestDrive = (WORD)(UPCASE(szSetupPath[0]) - '@'); // Convert 'C' to 3
         ulSum = DosDiskFreeSpace(wDestDrive);              // Get free disk space.

         // In first time setup we want to subtract size of core component
         // which will be installed anyway. We can only approximate it.
         // Note, that we have to check that number is not less than 0
         // what can rarely happen, but possible.

         if ( fFirstTime ) {
            if ( gbWin3to31 )
               ulCoreDelta = 500000L;
            else if ( gbWin31to31 )
               ulCoreDelta = 100000L;
            else
               ulCoreDelta = APPROX_CORE_SIZE;

            if ( ulSum > ulCoreDelta )
               ulSum -= ulCoreDelta;         
            else
               ulSum = 0L;
         }

         wsprintf(szBuf, "%lu", ulSum);                     // Convert long to string.
         wsNumericFormat(szBuf, szDispBuf);                 // Format string for display.
         SetDlgItemText(hDlg, ID_AVAILABLE_KB, szDispBuf);

         wsEndWait();
         wsDlgInit(hDlg);
         break;

      default:
         return(FALSE);
   }

   return(TRUE);
}

/* wsInitAddRemoveItem
 *
 * This function initilizes the Add/Remove dialog checkboxes and numeric values.
 *
 * ENTRY: hDlg         - Handle to ADD/REMOVE dialog.
 *
 *        wChkBoxState - 0 = unchecked, 1 = checked, 2 = grey.
 *
 *        ulSize       - Kb Used value.
 *
 *        wItedID      - CheckBox ID.
 *
 * EXIT: None.
 *
 */
VOID PRIVATE wsInitAddRemoveItem(HWND hDlg, WORD wChkBoxState,
                                 DWORD ulSize, WORD wItemID)
{
   char szBuf[MAXSTR];
   char szDispBuf[MAXSTR];

   wsprintf(szBuf,"%lu",ulSize);                // Convert long to string.
   wsNumericFormat(szBuf,szDispBuf);            // Format string for display.
   SetDlgItemText(hDlg,wItemID,szDispBuf);
   CheckDlgButton(hDlg,wItemID-SIZE_PARAM,wChkBoxState);
}

/* wsInitPartialDlg
 *
 * This is the init code called to init the partial install dialogs. This
 * function has to parse file size information from setup.inf. Also, we have
 * to get free disk space info so we can properly fill in the space available
 * text field in the partial install/remove dialog.
 *
 * ENTRY:   hDlg - Handle to parent dialog.
 *
 * EXIT:    DWORD - sum of bytes required for all selected components
 *
 */
DWORD PRIVATE wsInitPartialDlg(HWND hDlg, NPCUSTOMINFO npCustomInfo)
{
   char szSizeProf[MAXSTR];
   char szBuf[MAXSTR];
   char szDispBuf[MAXSTR];
   DWORD ulSize;
   DWORD ulSum = 0;
   WORD wRet;
   WORD wDrv = 0;

   if (fFirstTime)
   {
      // First time initialization.

      wsLoadSz(IDS_SIZE_PROFILE,szSizeProf,MAXSTR);     // Same profile for all size lookup's

      if ( glPassedOptions & AIF_ACCESSORIES )
      {
         wsGetSizeInfo(hDlg,IDS_APPS,szSizeProf,szBuf);     // Init Accessories size.
         if ( ulSize = atol(szBuf) )
            CheckDlgButton(hDlg,ID_ACCESSORIES,TRUE);       // Init to "checked" state.
         else {
            EnableWindow(GetDlgItem(hDlg,ID_ACCESSORIES),FALSE);  // Init to "Greyed out" state.
            EnableWindow(GetDlgItem(hDlg,ID_CUSTOM_ACCESSORIES),FALSE);
         }
         ulSum += ulSize;                                   // Summation.
         wsNumericFormat(szBuf,szDispBuf);                  // Format string for display.
         SetDlgItemText(hDlg,ID_ACCESSORIES_KB,szDispBuf);
      }
      else
         SetDlgItemText(hDlg,ID_ACCESSORIES_KB,"0");

      if ( glPassedOptions & AIF_GAMES )
      {
         wsGetSizeInfo(hDlg,IDS_GAMES,szSizeProf,szBuf);    // Init Accessories size.
         if ( ulSize = atol(szBuf) )
            CheckDlgButton(hDlg,ID_GAMES,TRUE);             // Init to "checked" state.
         else {
            EnableWindow(GetDlgItem(hDlg,ID_GAMES),FALSE);  // Init to "Greyed out" state.
            EnableWindow(GetDlgItem(hDlg,ID_CUSTOM_GAMES),FALSE);
         }
         ulSum += ulSize;                                   // Summation.
         wsNumericFormat(szBuf,szDispBuf);                  // Format string for display.
         SetDlgItemText(hDlg,ID_GAMES_KB,szDispBuf);
      }
      else
         SetDlgItemText(hDlg,ID_GAMES_KB,"0");

      if ( glPassedOptions & AIF_SCREEN_SAVERS )
      {
         wsGetSizeInfo(hDlg,IDS_SCRS,szSizeProf,szBuf);     // Init Accessories size.
         if ( ulSize = atol(szBuf) )
            CheckDlgButton(hDlg,ID_SAVERS,TRUE);            // Init to "checked" state.
         else {
            EnableWindow(GetDlgItem(hDlg,ID_SAVERS),FALSE); // Init to "Greyed out" state.
            EnableWindow(GetDlgItem(hDlg,ID_CUSTOM_SAVERS),FALSE);
         }
         ulSum += ulSize;                                   // Summation.
         wsNumericFormat(szBuf,szDispBuf);                  // Format string for display.
         SetDlgItemText(hDlg,ID_SAVERS_KB,szDispBuf);
      }
      else
         SetDlgItemText(hDlg,ID_SAVERS_KB,"0");

      if ( glPassedOptions & AIF_BITMAPS )
      {
         wsGetSizeInfo(hDlg,IDS_BMPS,szSizeProf,szBuf);        // Init Accessories size.
         if ( ulSize = atol(szBuf) )
            CheckDlgButton(hDlg,ID_WALLPAPER,TRUE);            // Init to "checked" state.
         else {
            EnableWindow(GetDlgItem(hDlg,ID_WALLPAPER),FALSE); // Init to "Greyed out" state.
            EnableWindow(GetDlgItem(hDlg,ID_CUSTOM_WALLPAPER),FALSE);
         }
         ulSum += ulSize;                                      // Summation.
         wsNumericFormat(szBuf,szDispBuf);                     // Format string for display.
         SetDlgItemText(hDlg,ID_WALLPAPER_KB,szDispBuf);
      }
      else
         SetDlgItemText(hDlg,ID_WALLPAPER_KB,"0");

      if ( glPassedOptions & AIF_READMES )
      {
         wsGetSizeInfo(hDlg,IDS_README,szSizeProf,szBuf);   // Init Accessories size.
         if ( ulSize = atol(szBuf) )
            CheckDlgButton(hDlg,ID_README,TRUE);            // Init to "checked" state.
         else {
            EnableWindow(GetDlgItem(hDlg,ID_README),FALSE); // Init to "Greyed out" state.
            EnableWindow(GetDlgItem(hDlg,ID_CUSTOM_README),FALSE);
         }
         ulSum += ulSize;                                   // Summation.
         wsNumericFormat(szBuf,szDispBuf);                  // Format string for display.
         SetDlgItemText(hDlg,ID_README_KB,szDispBuf);
      }
      else
         SetDlgItemText(hDlg,ID_README_KB,"0");
   }
   else
   {
      // Maintenance mode initialization.

      wRet = wsCustomize(hDlg, ID_CUSTOM_README, &npCustomInfo->Readme.hDlg, &ulSize);
      wsInitAddRemoveItem(hDlg, wRet, ulSize, ID_README_KB);
      ulSum += ulSize;                                   // Summation.
      wRet = wsCustomize(hDlg, ID_CUSTOM_ACCESSORIES, &npCustomInfo->Accessories.hDlg, &ulSize);
      wsInitAddRemoveItem(hDlg, wRet, ulSize, ID_ACCESSORIES_KB);
      ulSum += ulSize;                                   // Summation.
      wRet = wsCustomize(hDlg, ID_CUSTOM_GAMES, &npCustomInfo->Games.hDlg, &ulSize);
      wsInitAddRemoveItem(hDlg, wRet, ulSize, ID_GAMES_KB);
      ulSum += ulSize;                                   // Summation.
      wRet = wsCustomize(hDlg, ID_CUSTOM_SAVERS, &npCustomInfo->Savers.hDlg, &ulSize);
      wsInitAddRemoveItem(hDlg, wRet, ulSize, ID_SAVERS_KB);
      ulSum += ulSize;                                   // Summation.
      wRet = wsCustomize(hDlg, ID_CUSTOM_WALLPAPER, &npCustomInfo->Wallpaper.hDlg, &ulSize);
      wsInitAddRemoveItem(hDlg, wRet, ulSize, ID_WALLPAPER_KB);
      ulSum += ulSize;                                   // Summation.
   }

   // Return required space.
   return(ulSum);
}

/* wsAddRemoveComponents(NPCUSTOMINFO npCustomInfo, HWND hDlgParent);
 *
 * This is the function of many arguments. Really, this guy will take the
 * HWND's from each of the partial install dialog's so that it can
 * determine which of the option install components the user has chosen
 * and should therefore be copied.
 *
 * ENTRY:   Handles to each of the possible "custom" dialogs and the parent
 *          of the "custom" dialogs.
 *
 * EXIT:    None.
 *
 */
VOID PRIVATE wsAddRemoveComponents(NPCUSTOMINFO npCustomInfo, HWND hDlgParent)
{
   char     szGroupName[MAXSTR];
   unsigned uCnt;

   // 50 files is plenty for 99.9% of cases. Other cases will grow list.

   glhFileList = GLCreateList(50,sizeof(FILE_NODE_TAG),GL_FILES);

   wsStartWait();                                                // Hourglass
   wsLoadSz(IDS_PROGMAN_GROUP,szGroupName,sizeof(szGroupName));  // .inf sect name.

   // First, do the "Uninstalled" work.

   GetFileList(npCustomInfo->Readme.hDlg,IDS_README,
               IsDlgButtonChecked(hDlgParent,ID_README),DELETED);
   GetFileList(npCustomInfo->Accessories.hDlg,IDS_APPS,
               IsDlgButtonChecked(hDlgParent,ID_ACCESSORIES),DELETED);
   GetFileList(npCustomInfo->Games.hDlg,IDS_GAMES,
               IsDlgButtonChecked(hDlgParent,ID_GAMES),DELETED);
   GetFileList(npCustomInfo->Savers.hDlg,IDS_SCRS,
               IsDlgButtonChecked(hDlgParent,ID_SAVERS),DELETED);
   GetFileList(npCustomInfo->Wallpaper.hDlg,IDS_BMPS,
               IsDlgButtonChecked(hDlgParent,ID_WALLPAPER),DELETED);

   uCnt = wsFilterList(INSTALLED);     // Filter list keeping only
                                       // installed components.
   wsGetDependents();                  // Get any dependents.

   // Now remove "uninstalled" components.

   if ( uCnt ) {
      wsTrashem(hDlgParent);
      wsProgman(szGroupName,FALSE,REMOVE);  // Do progman work.
   }
   /*  Now, add the components that have been installed. Reset file count.
    *  and clean out the list.
    */

   uCnt = 0;
   GLDestroyList(glhFileList);
   glhFileList = GLCreateList(50,sizeof(FILE_NODE_TAG),GL_FILES);

   // Second, do the "Installed" work.

   GetFileList(npCustomInfo->Readme.hDlg,IDS_README,
               IsDlgButtonChecked(hDlgParent,ID_README),INSTALLED);
   GetFileList(npCustomInfo->Accessories.hDlg,IDS_APPS,
               IsDlgButtonChecked(hDlgParent,ID_ACCESSORIES),INSTALLED);
   GetFileList(npCustomInfo->Games.hDlg,IDS_GAMES,
               IsDlgButtonChecked(hDlgParent,ID_GAMES),INSTALLED);
   GetFileList(npCustomInfo->Savers.hDlg,IDS_SCRS,
               IsDlgButtonChecked(hDlgParent,ID_SAVERS),INSTALLED);
   GetFileList(npCustomInfo->Wallpaper.hDlg,IDS_BMPS,
               IsDlgButtonChecked(hDlgParent,ID_WALLPAPER),INSTALLED);

   uCnt = wsFilterList(NOT_INSTALLED);       // Filter list keeping only
                                             // installed components.
   wsGetDependents();                        // Get any dependents.

   // Now actually copy "installed" components.

   if ( uCnt ) {
      /*
       * Only do the progman DDE add items if we successfully copied all selected items.
       */
      if ( wsPhysicalFileInstall(DLG_PROGRESS_GENERIC,wsLoadSz(IDS_MAINT_BUTTON,NULL,0)))
         wsProgman(szGroupName,FALSE,ADD);  // Do progman work.
   }
   GLDestroyList(glhFileList);
   wsEndWait();
}

/* unsigned PRIVATE wsFilterList(WORD wFilter);
 *
 * Function will filter the filelist according to the flag given as wFilter.
 * The filelist can be filtered to contain only presently installed files or
 * it can be filtered to contain only files that are not presently installed.
 *
 * ENTRY:   wFilter - Word value indicating how the list is to be filtered.
 *
 *          INSTALLED: Means leave only the files that exist in the list.
 *          DELETED:   Means leave only the files that don't exist in the list.
 *
 * EXIT: Returns the number of items residing in the file object list AFTER
 *       the list has been filetered.
 *
 */
unsigned PRIVATE wsFilterList(wFilter)
WORD    wFilter;
{
   unsigned       uCnt = 0;
   int            iLen;
   char           szWinDir[MAXFILESPECLEN];
   FCB            MyFCB;
   OHANDLE        ohCurFile;
   FILE_NODE_TAG  File;

   // Get Win directory by trading object handle for path.

   GLGetObject(glhPathList,gohDstRoot,(LPSTR)szWinDir);
   iLen = lstrlen(szWinDir); // Remember length for later truncation.

   if (! (ohCurFile = GLGetNextObject(glhFileList,0)) )
      return 0;

   // Loop through all file objects, filtering as instructed by wFilter arg.

   do {
      if ( GLGetObject(glhFileList,ohCurFile,(LPSTR) &File) ) {
         catpath(szWinDir,File.szDestFileName);
         if ( DosFindFirst(&MyFCB,(LPSTR)szWinDir,ATTR_FILES) ) {
            if ( wFilter == INSTALLED )
               ++uCnt;
            else
               GLDeleteObject(glhFileList,ohCurFile);
         }
         else {      
            if ( wFilter == NOT_INSTALLED )
               ++uCnt;
            else
               GLDeleteObject(glhFileList,ohCurFile);
         }
         szWinDir[iLen] = '\0';   // Truncate previous filename.
      }
   } while ( ohCurFile = GLGetNextObject(glhFileList,ohCurFile));

   return uCnt;
}

/* wsTrashem();
 *
 * Function will walk the filelist and remove all files in the list.
 * Care will be taken so as to not delete any file that may be in use
 * by Windows.
 *
 * ENTYRY: hDlg - Handle to parent dialog. Needed if we display a
 *                messagebox.
 *
 * EXIT: None. Error conditions handled localy.
 *
 */
void PRIVATE wsTrashem(hDlg)
HWND    hDlg;
{
   BOOL  bYesToAll = FALSE, bCancelRemainder = FALSE;
   HWND  hDlgConfirm = NULL;
   char  szWinDir[MAXSTR];
   char  szBuf[MAXSTR];
   char  szMessage[256];
   int   iLen;
   OHANDLE  ohCurFile;
   FILE_NODE_TAG  File;

   // Get Win directory by trading object handle for path.

   GLGetObject(glhPathList,gohDstRoot,(LPSTR)szWinDir);
   iLen = lstrlen(szWinDir);    // Remember length for later truncation.
   
   if (! (ohCurFile = GLGetNextObject(glhFileList,0)) )
      return;

   // Loop through all file objects, filtering as instructed by wFilter arg.

   do
   {
      if ( GLGetObject(glhFileList, ohCurFile, (LPSTR)&File) )
      {
         if ( bCancelRemainder )
         {
            GLDeleteObject(glhFileList, ohCurFile);
            continue;
         }

         catpath(szWinDir,File.szDestFileName);
         if ( wsIsFileInUse(szWinDir) )
         {
            wsLoadSz(IDS_IN_USE,szBuf,sizeof(szBuf));
            wsprintf(szMessage,szBuf,(LPSTR)szWinDir);
            MessageBox(hDlg,szMessage,szCaption,MB_APPLMODAL | MB_ICONSTOP | MB_OK);
         }
         else
         {
            if ( !bYesToAll )
            {
               switch(wsConfirmDelete(hDlg,szWinDir,&hDlgConfirm))
               {
                  case WS_CANCEL:
                     bCancelRemainder = TRUE; /* Fall through intended. */

                  case WS_NO_DELETE:
                     GLDeleteObject(glhFileList, ohCurFile);
                     break;

                  case WS_DELETE_ALL:
                     bYesToAll = TRUE; /* Fall through intended. */

                  case WS_DELETE:
                     DosDelete(szWinDir);
                     break;
               }
            }
            else
               DosDelete(szWinDir);
         }
         szWinDir[iLen] = '\0';   // Truncate previous filename.
      }
   } while ( ohCurFile = GLGetNextObject(glhFileList,ohCurFile) );

   if ( hDlgConfirm )
      DestroyWindow(hDlgConfirm);
}

/* wsIsFileInUse();
 *
 * Function determines if the filename given as the argument is in use
 * by windows or by and other application.
 *
 * ENTRY: szFileName - Fully qualified filename to be checked for useage.
 *
 * EXIT: Returns TRUE is file is in use. Returns FALSE if file is not in
 *       use by the OS.
 *
 */
BOOL PRIVATE wsIsFileInUse(char *szFileName)
{
   OFSTRUCT  sOF;
   char      *szPtr;
   BOOL      bRetVal;

   // First, if share is loaded we can check to see if we can gain exclusive
   // access to the file.

   if ( OpenFile(szFileName,&sOF,OF_EXIST|OF_SHARE_EXCLUSIVE) == -1 )
      return TRUE;

   // Secondly, in the case where share is not loaded, the above test
   // will succed. We can check to see if a loaded windows module matches
   // the filename.

   szPtr = FileName(szFileName); // Pointer to filename portion.

   // I stumbled onto a bogosity in this code. If we do a GetModuleHandle on "MSDOS"
   // kernel return 1. This was a kernel hack for an old version of excel. We'll
   // ignore this case.

   if ( lstrlen(szPtr) <= 15 ) {              // So we cant't trash stack buf in FontLoaded()!
      if ( bRetVal = FontLoaded(szPtr) == 1 )
         return FALSE;
      else
         return bRetVal;
   }
   else
      return FALSE;
}

/* wsConfirmDelete();
 *
 * This function handles the UI for file delete confirmation.
 *
 * A Note about the design: I've gone through the extra trouble of using CreateDialog()
 * rather than DialogBox(); so that we can handle the confirmation of a large list of
 * files without having to destroy and re-create the dialog for every file.
 *
 * ENTRY: hDlg - Handle to parent dialog.
 *
 *        szWinDir - Near pointer to filename to be deleted.
 *
 *        phDlgConfirm - Pointer to confirm dialog handle.
 *
 * EXIT: Word - one of four options:     WS_DELETE_ALL
 *                                       WS_CANCEL
 *                                       WS_DELETE
 *                                       WS_NO_DELETE
 *
 */
WORD PRIVATE wsConfirmDelete(HWND hDlg, PSTR szWinDir, HWND *phDlgConfirm)
{
   static  FARPROC fpConfirm;
   MSG     msg;
   char    szBuf[MAXSTR];
   char    szMessage[256];

   if (! *phDlgConfirm ) {
      fpConfirm = MakeProcInstance (wsConfirmDlg,hInstWS);
      *phDlgConfirm = CreateDialog(hInstWS,MAKEINTRESOURCE(DLG_CONFIRM),hDlg,fpConfirm);
   }
   wsLoadSz(IDS_CONFIRM,szBuf,sizeof(szBuf));
   wsprintf(szMessage,szBuf,(LPSTR)szWinDir);
   SetDlgItemText(*phDlgConfirm,ID_STATUS1,szMessage);

   while ( GetMessage(&msg, NULL, 0, 0) ) {
      switch(msg.message) {
         case WS_DELETE_ALL:
            wsStartWait();
         case WS_CANCEL:
            DestroyWindow(*phDlgConfirm);  // Fall through intended !!
            *phDlgConfirm = NULL;
            wsYield(0);
         case WS_DELETE:
         case WS_NO_DELETE:
            return msg.message;

         default:
         if (!(IsDialogMessage(*phDlgConfirm, &msg))) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
         }
      }
   }
}

/* wsConfirmDlg();
 *
 * Dialog proc for the delete confirm user interface dialog.
 *
 */
BOOL EXPORT wsConfirmDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   switch (wMsg)
   {
      case WM_SYSCOMMAND:             // suppress taskman
         if (wParam != SC_TASKLIST)
            return(FALSE);
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_YES:
               // Yes, they want to delete.
               PostMessage(hDlg, WS_DELETE, 0, 0L);
               break;

            case ID_CANCEL:
               // No, they don't want to delete anything.
               PostMessage(hDlg, WS_CANCEL, 0, 0L);
               break;

            case ID_YES_ALL:
               // Just delete all selctions.
               PostMessage(hDlg, WS_DELETE_ALL, 0, 0L);
               break;

            case ID_NO:
               // No, don't delete this one.
               PostMessage(hDlg, WS_NO_DELETE, 0, 0L);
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
