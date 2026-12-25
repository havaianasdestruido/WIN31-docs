/***************************************************************************

MODULE: wsuapps.c - Copy pif files and apps to the users HARD Disk


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   TL                1/1/88      Created

   PAK               1/10/91     Fixed Bug #2123.  In cases where GetExeInfo
                                 tries to open a locked file, the system
                                 error dialog box was not being cleared
                                 because of the tight loop for finding apps.
                                 Now, when GetExeInfo returns failure for
                                 whatever reason a wsYield call will let
                                 DeskWndProc repaint the screen.

   PAK               2/27/91     Modifications to allow exe conflicts and
                                 pif file optimizations.  The search for
                                 apps has also been modified.  Both app types
                                 (Windows and Non-Windows) have been combined
                                 into a single group (Applications)

   PAK               5/24/91     Added GlobalCompact Call to help infOpen
                                 of APPS.INF

   PAK               7/23/91     Modifications to increase functionality of
                                 app searching.  Any combination of drives
                                 and Path can be selected for the purpose
                                 of being searched for applications.

***************************************************************************/
#include "winenv.h"
#include <dde.h>
#include <commdlg.h>
#include "sulib.h"
#include "ws.h"
#include "pro.h"
#include "newexe.h"
#include "frogman.h"
#include "wsuapps.h"
#include "helpcon.h"


// Global Variables used by setup applications

char     *gszExeType[]              = { "*.exe", "*.com", "*.bat" };
int       giExeNum[NUM_EXE_TYPES]   = { 0, 0, 0 };
PAPP      pAppsFound                = NULL  ;
PAPP      pPrevApp                  = NULL  ;
PPIFREC   gpprTable[NUM_EXE_TYPES];
char    **gppszGroupNames;
WORD      gwNumGroups               = 0;
BOOL      gbDDEAllocFailed          = FALSE;
PINF      AppsPinf                  = NULL;
PINF      OldPinf                   = NULL;
char     *szFilter[]                = { "Programs", "*.exe;*.com;*.bat", "" };
BOOL      gbProgressCancel         = FALSE;

// Global pointer to GetOpenFileName
BOOL (FAR PASCAL *fpfnGOFN)(LPOPENFILENAME);

// Private Definitions

BOOL PRIVATE InitProcessing(BOOL);
void PRIVATE ExitProcessing(HWND, BOOL);
void PRIVATE FreeDiskAndPathDS(PDSDISK, PDSPATH);
BOOL PRIVATE UserSpecifiedApp(HWND, char *, int, BOOL);
int  PRIVATE DetermineExeType(char *);
void PRIVATE DisplayNoMemMessageBox(void);

/***************************************************************************

wsInstallApps
-------------

DESCRIPTION:

   This procedure is the main routine for setting up applications.  It is
   called from ws.c, wsinst.c, and wsmaint.c.

   It is called for the following purposes:

      -  Program Manager has found a DOS app in APPS.inf which it wants to
         create a PIF file for (e.g. setup /z:c:\dosapp.exe)

      -  A user wants to create a program item for a given app (WIN or DOS)
         (e.g. Setup /x:c:\anyapp.exe) and possibly create a PIF for it
         (if DOS app)

      -  During first Time install, user chooses to setup Applications found
         on hard disk.

      -  In Windows maintain mode user chooses "set up applications" option.
         The user then has two options:
                     - Searching for all apps (like first time install).
                     - Specifying an Application name (the user can type in
                        a name or Browse for a given application).


   This function does not return anything.  It must initialize and clean-up
   on exit to suit it's own purpose.  It must also not modify global
   variables used by other areas of setup.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/1/91      Created

***************************************************************************/
void PUBLIC wsInstallApps(HWND hwnd, char *pszExePath, BOOL bInteractive)
{
   char     szExePath[MAXPATHLEN + MAX_FILE_SPEC];
   int      iSearch = 0;
   int      iGrpNum = 0;
   BOOL     bAddApps;
   PAPP     papp;
   PDSDISK  pdsDisk = NULL;
   PDSPATH  pdsPath = NULL;
   BOOL     bSearchPath = FALSE;
   WORD     wAITGStatus;

   wsStartWait();

   if ( !fFirstTime && !pszExePath )
      ShowWindow(hwnd, SW_HIDE);

   if (InitProcessing(pszExePath != NULL))
   {
      wsEndWait();

      if (pszExePath)
      {
         /* Setup /@ (from progman)
            File has been found in APPS.INF by progman but we have not
            entered it in the pAppsFound linked list yet, so set
            bInAppList to FALSE (last parameter)
            */
         if (lstrlen(pszExePath) < PIFSTARTLOCSIZE)
            UserSpecifiedApp(hwnd, pszExePath, NO_GROUP, FALSE);
      }
      else if (!fFirstTime)
      { // Maintain mode setup applications.
         iSearch = fDialog(DLG_SETUP_APPS_OPTS, hwnd, wsAppsOptionDlg);

         if (iSearch == ID_SPECIFY)
         {
            *szExePath = '\0';
            iGrpNum = fDialogWithlParam(DLG_SPECIFY_APP_NAME, hwnd,
                                        wsSpecAppDlg, (long)(WORD)szExePath);

            if (iGrpNum == PROGMAN_FAILED)
            {
               MessageBox(NULL, wsLoadSz(IDS_PROGMANFAIL, NULL, 0),
                                    szCaption, MB_OK | MB_ICONEXCLAMATION);
            }
            else
               UserSpecifiedApp(hwnd, szExePath, iGrpNum, TRUE);
         }
         /* else - fall through to iSearch == ID_SEARCH test */
      }

      if (iSearch == ID_SEARCH || fFirstTime)
      {
         if (SpecifySearchPattern(hwnd, &pdsDisk, &pdsPath, &bSearchPath,
                                  bInteractive))
         {
            SearchForApps(hwnd, pdsDisk, pdsPath, bSearchPath);

            if (pAppsFound)
            {
               if (bInteractive)
                  bAddApps = fDialog(DLG_SELECTAPPS, hwnd, wsSelectAppsDlg);
               else 
               {
                  /* If automated, setup all apps that have been found */
                  for (papp = pAppsFound; papp; papp = papp->pNext)
                     papp->bUsed= TRUE;

                  bAddApps = TRUE;
               }

               if (bAddApps &&
                   ((wAITGStatus = AddItemsToGroup(hwnd, APPS_GROUP)) !=
                     AITG_SUCCESS))
               {
                  if (wAITGStatus == AITG_GROUP_FAILURE)
                  {
                     MessageBox(NULL, wsLoadSz(IDS_CREATEGROUPFAIL, NULL, 0),
                                szCaption, MB_OK | MB_ICONEXCLAMATION);
                  }
                  /* Other possibility is AddItem Failure. */
                  else
                     DisplayNoMemMessageBox();
               }
            }
            else
            {
               /* Don't display didn't find apps message if we are not
                  searching for apps interactively. */
               if ( bInteractive )
                  MessageBox(NULL, wsLoadSz(IDS_DIDNTFINDAPPS, NULL, 0),
                                       szCaption, MB_OK | MB_ICONEXCLAMATION);
            }
         }
         FreeDiskAndPathDS(pdsDisk, pdsPath);
      }
   }
   ExitProcessing(hwnd, pszExePath != NULL);

   if ( !fFirstTime && !pszExePath)
      ShowWindow(hwnd, SW_SHOW);
}

/***************************************************************************

wsAppsOptionDlg
---------------

DESCRIPTION:

   This dialog procedure determines whether the user wishes Setup to search
   for applications or specify an application himself.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/3/91      Created

***************************************************************************/
BOOL EXPORT wsAppsOptionDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   switch (wMsg)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_SEARCH:
            case ID_SPECIFY:
               CheckRadioButton(hDlg, ID_SEARCH, ID_SPECIFY, wParam);
               break;

            case ID_OK:
               EndDialog(hDlg, QueryRadioButton(hDlg,ID_SEARCH,ID_SPECIFY));
               break;

            case ID_CANCEL:
               EndDialog(hDlg, ID_NULL);
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
         // Search for apps is default
         CheckRadioButton(hDlg, ID_SEARCH, ID_SPECIFY, ID_SEARCH);

         wsDlgInit(hDlg);
         break;

      default:
         return(FALSE);
   }
   return TRUE;
}



/***************************************************************************

wsSpecAppDlg
------------

DESCRIPTION:

   This dialog procedure prompts the user to specify an application name.
   The specified app will be verified for existence and for Setup's ability
   to install it (i.e it has to be a Win App or a DOS app in APPS.INF)



HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/3/91      Created

***************************************************************************/
BOOL EXPORT wsSpecAppDlg(HWND hDlg, WORD wMsg, WORD wParam, DWORD dwParam)
{
   static char         *pszExePath;
   int                 iCount;
   static OPENFILENAME ofn;
   HWND                hCB;
   char                szTemp[MAXPATHLEN + MAX_FILE_SPEC];
   char                szDefExt[4];
   static HANDLE       hCommLib;
   static WORD         wCommonDrugLordHelp = 0;
   char                szText[MAX_RES * 2];

   switch (wMsg)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_EDIT:
               iCount = GetDlgItemText(hDlg, ID_EDIT, szTemp, sizeof(szTemp));
               // if nothing in edit field, disable OK button
               if (iCount)
               {
                  EnableWindow(GetDlgItem(hDlg,ID_OK),TRUE);
                  SendMessage(hDlg, DM_SETDEFID, ID_OK, 0L);
               }
               else
                  EnableWindow(GetDlgItem(hDlg,ID_OK),FALSE);

               break;

            case ID_BROWSE:
            {
               int   i;
               char *p = (char *)&ofn;

               // Initialize ofn to 0;
               for (i = 0 ; i < sizeof(OPENFILENAME) ; i++)
                  *p++ = '\0';

               *pszExePath = '\0';

               lstrcpy (szDefExt, "EXE");

               ofn.lStructSize     = sizeof(OPENFILENAME);
               ofn.hwndOwner       = hDlg;
               ofn.lpstrFile       = (LPSTR)pszExePath;
               ofn.nMaxFile        = MAXPATHLEN + MAX_FILE_SPEC;
               ofn.lpstrInitialDir = (LPSTR)szSetupPath;
               ofn.Flags           = OFN_HIDEREADONLY | OFN_NOCHANGEDIR |
                                     OFN_SHOWHELP;
               ofn.lpstrFilter     = (LPSTR)szFilter[0];
               ofn.nFilterIndex    = 1;
               ofn.lpstrTitle      = (LPSTR)szCaption;
               ofn.lpstrDefExt     = (LPSTR)szDefExt;

               if ( (*fpfnGOFN) ((LPOPENFILENAME)&ofn))
               {
                  SetDlgItemText(hDlg, ID_EDIT, pszExePath);
                  SendMessage(hDlg, DM_SETDEFID, ID_OK, 0L);
                  SetFocus(GetDlgItem(hDlg, ID_OK));
               }
               else
               {
                  SetFocus(GetDlgItem(hDlg, ID_EDIT));
                  SendMessage(hDlg, DM_SETDEFID, ID_BROWSE, 0L);
               }
               break;
            }

            case ID_OK:
            {
               BOOL  bFound = FALSE;
               int   iType, iGrpNum;
               PINF  pinf;
               OFSTRUCT os;

               iCount = GetDlgItemText(hDlg, ID_EDIT, pszExePath,
                                                MAXPATHLEN + MAX_FILE_SPEC);
               // Is it a complete Path (e.g. x:\..) ?
               if ((*(pszExePath+1) != ':') || (*(pszExePath+2) != '\\'))
                  MessageBox(NULL, wsLoadSz(IDS_APPINCOMPLETEPATH, NULL, 0),
                                    szCaption, MB_OK | MB_ICONEXCLAMATION);

               // Does it exist ?
               else if (OpenFile(pszExePath, &os,
                              OF_EXIST | OF_SHARE_DENY_NONE) == -1)
                  MessageBox(NULL, wsLoadSz(IDS_APPNOTEXIST, NULL, 0),
                                    szCaption, MB_OK | MB_ICONEXCLAMATION);
               else
               { // Can we Set it up ?
                  iType = DetermineExeType(pszExePath);

                  if ((iType >= EXE) && (iType <= BAT))
                  {
                     if ((iType == EXE) && IsWinApp(pszExePath))
                     {
                        bFound = TRUE;
                        FoundApp(hDlg, pszExePath, NULL);
                     }
                     else if (InAppsInf(pszExePath, &pinf, iType))
                     {
                        bFound = TRUE;
                        FoundApp(hDlg, pszExePath, pinf);
                     }

                     if (bFound && pAppsFound)
                     {
                        // Return Progman Group 
                        hCB = GetDlgItem(hDlg,ID_PMGROUP);
                        iGrpNum = (int)SendMessage(hCB, CB_GETCURSEL,
                                                      ID_NULL, ID_NULL);
                        FreeLibrary(hCommLib);
                        EndDialog(hDlg, iGrpNum);
                        break;
                     }
                  }
                  if (!bFound)
                     MessageBox(NULL, wsLoadSz(IDS_DONTRECOGNIZEAPP, NULL, 0),
                                    szCaption, MB_OK | MB_ICONEXCLAMATION);
               }
               SendMessage(hDlg, DM_SETDEFID, ID_BROWSE, 0L);
               SetFocus(GetDlgItem(hDlg, ID_EDIT));
               break;
            }

            case ID_CANCEL:
               if (hCommLib >= 32)
                  FreeLibrary(hCommLib);
               EndDialog(hDlg, APP_CANCEL);
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
      {
         int   i;
         BOOL  bBrowseEnabled = TRUE;

         wCommonDrugLordHelp = RegisterWindowMessage(HELPMSGSTRING);
         
         pszExePath = (char *)dwParam;
         wsDlgInit(hDlg);

         hCommLib = LoadLibrary("COMMDLG.DLL");
         if (hCommLib >= 32)
         {
            fpfnGOFN = GetProcAddress(hCommLib, "GetOpenFileName");
            if (fpfnGOFN == (FARPROC)NULL)
            {
               bBrowseEnabled = FALSE;
               FreeLibrary(hCommLib);
            }
         }
         else
            bBrowseEnabled = FALSE;

         if (!bBrowseEnabled)
         {
            EnableWindow(GetDlgItem(hDlg,ID_BROWSE),FALSE);

            wsLoadSz(IDS_COMMDLG_ERR_BASE, szText, MAX_RES);
            lstrcat(szText, wsLoadSz(IDS_EXPAND_TAIL, NULL, 0));
            MessageBox(NULL, szText, szCaption, MB_OK | MB_ICONEXCLAMATION);
         }

         hCB = GetDlgItem(hDlg,ID_PMGROUP);

         SendMessage(hCB, CB_ADDSTRING, 0,
                         (LONG)(LPSTR)wsLoadSz(IDS_APPLICATIONS,NULL,0));

         if (!fmGetProgmanGroupNames())
         {
            if (bBrowseEnabled)
               FreeLibrary(hCommLib);
            EndDialog(hDlg, PROGMAN_FAILED);
         }

         for ( i = 0; i < (int)gwNumGroups; i++)
            SendMessage(hCB, CB_ADDSTRING, 0,
                                            (LONG)(LPSTR)gppszGroupNames[i]);

         SendMessage(hCB, CB_SETCURSEL, 0, 0L);

         EnableWindow(GetDlgItem(hDlg,ID_OK),FALSE);
         if (bBrowseEnabled)
            SendMessage(hDlg, DM_SETDEFID, ID_BROWSE, 0L);

         SendDlgItemMessage(hDlg, ID_EDIT, EM_LIMITTEXT,
                            PIFSTARTLOCSIZE-1, 0);
         break;
      }

      default:
         if ( wMsg == wCommonDrugLordHelp )
         {
            if ( !WinHelp(hDlg, szHelpFile, HELP_CONTEXT,
                          HELP_APPSPECIFY_BROWSE) )
            {
               MessageBox(hDlg, wsLoadSz(IDS_HELP_ERROR, NULL, 0), NULL,
                          MB_APPLMODAL | MB_OK);
               WinHelp(hDlg, szHelpFile, HELP_QUIT, 0L);
            }
            break;
         }
         else
            return FALSE;
   }
   return TRUE;
}



/***************************************************************************

UserSpecifiedApp
----------------

DESCRIPTION:

   This procedure will attempt to setup the application supplied on the
   command line (from progman) or specified in the wsSpecAppDlg.

   The bInAppList parameter is necessary as the wsSpecAppDlg does App
   validation before exiting.  This App validation resolves conflicts
   among DOS apps and enters apps in the App linked list.

   This procedure returns FALSE if the specified app cannot be setup,
   TRUE otherwise.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/3/91      Created

***************************************************************************/
BOOL PRIVATE UserSpecifiedApp(hwnd, pszExePath, iGrpNum, bInAppList)
HWND hwnd;
char *pszExePath;
int  iGrpNum;
BOOL bInAppList;
{
   int   iType;
   PINF  pinf;
   PAPP  papp;
   WORD  wAITGStatus;

   // did user Cancel wsSpecAppDlg
   if (iGrpNum == APP_CANCEL)
      return TRUE;

   iType = DetermineExeType(pszExePath);

   if (iType < EXE)
      return FALSE;

   if ((iType == EXE) && IsWinApp(pszExePath))
   {
#ifdef DEBUG
      if (iGrpNum == NO_GROUP)
      {
         DPRINTF(("This is a Win APP - PIAD\n"))
      }
#endif
      /*
         Progman may call Setup with a Windows App whose EXE name is also
         a DOS app.  For this case we need to just return FALSE
      */
      if ( iGrpNum != NO_GROUP )
      {
         if (!bInAppList)
            FoundApp(hwnd, pszExePath, NULL);
         if (pAppsFound)
         {
            pAppsFound->bUsed = TRUE;
            if ((wAITGStatus = AddItemsToGroup(hwnd, iGrpNum)) != AITG_SUCCESS)
            {
               if (wAITGStatus == AITG_GROUP_FAILURE)
                  MessageBox(NULL, wsLoadSz(IDS_CREATEGROUPFAIL, NULL, 0),
                             szCaption, MB_OK | MB_ICONEXCLAMATION);
               /* Other possibility is AddItem Failure. */
               else
                  DisplayNoMemMessageBox();
            }

         }
         return TRUE;
      }

   }
   else if (InAppsInf(pszExePath, &pinf, iType))
   {
      if (!bInAppList)
         FoundApp(hwnd, pszExePath, pinf);

      if (pAppsFound) // There is at least one app
      {
         if (pAppsFound->pNext) // There is more than one PIF (optimizations)
         {
            if (iGrpNum == NO_GROUP) // from progman (can only specify one app)
            {
               if (!fDialog(DLG_APP_S_OPTIMIZE, hwnd, wsAppOptimizeDlg))
                  return TRUE;
            }
            else
            {
               if (!fDialog(DLG_APP_M_OPTIMIZE, hwnd, wsAppOptimizeDlg))
                  return TRUE;
            }
         }
         else // use the only app in list
            pAppsFound->bUsed = TRUE;
      
         if (iGrpNum == NO_GROUP)
         {
            /* if there is no group than this call came from PROGMAN
               and he will create the item so I just have to make
               the PIF.  I don't test for papp->pinf being non-null
               since it has to be non-null.
               */
            /* Find the App that user wishes to setup */
            for (papp = pAppsFound; papp; papp = papp->pNext)
            {
               if (papp->bUsed)
                  break;
            }
            AddDosAppItem(hwnd, papp, FALSE);
         }
         else
         {
            if ((wAITGStatus = AddItemsToGroup(hwnd, iGrpNum)) != AITG_SUCCESS)
            {
               if (wAITGStatus == AITG_GROUP_FAILURE)
                  MessageBox(NULL, wsLoadSz(IDS_CREATEGROUPFAIL, NULL, 0),
                                    szCaption, MB_OK | MB_ICONEXCLAMATION);
               else
                  DisplayNoMemMessageBox();
            }
         }
      }
      return TRUE;
   }

   return FALSE;
}


/***************************************************************************

DetermineExeType
----------------

DESCRIPTION:

   This procedure determines if the application has a .exe, .com or .bat
   extension, otherwise it returns UNKNOWN_EXE (-1)

   pszName MUST BE NULL terminated.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/5/91      Created

***************************************************************************/
int PRIVATE DetermineExeType(char *pszName)
{
   int   i = 3;

   if (lstrlen(pszName) < 5)
      return UNKNOWN_EXE;

   // Go to End
   while (*pszName++)
      ;

   // come back to where '.' should be
   pszName -= 5;
   if (*pszName++ != '.')
      return UNKNOWN_EXE;                       

   if (!lstrcmpi(pszName,&gszExeType[EXE][2]))
      return EXE;
   else if (!lstrcmpi(pszName,&gszExeType[COM][2]))
      return COM;
   else if (!lstrcmpi(pszName,&gszExeType[BAT][2]))
      return BAT;
   else
      return UNKNOWN_EXE;
}     




/***************************************************************************

InitProcessing
--------------

DESCRIPTION:

   This procedure initializes the setup environment to enable/facilitate
   setting up applications.
   
   Its functions include:

      -  Determining that there is enough space on disk to install at least
         one application
      -  Initialize App link list to NULL (pAppsFound)
      -  Reading APPS.INF into memory and setting it as default INF file
      -  Setting the caption of Dialogs to "Setup Applications"
      -  Initializing tables that will be used by InAppsInf procedure


HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/27/91     Created

   PAK               5/6/91      Added check for sufficient disk space to
                                 install at least one app.

   PAK               5/24/91     Added GlobalCompact Call to help infOpen
                                 of APPS.INF

***************************************************************************/
BOOL PRIVATE InitProcessing(BOOL bFromProgman)
{
   OFSTRUCT       ofs;
   PINF           pinf;
   char           szExeName[MAX_FILE_SPEC];
   char           *pszExe;
   char           *pszPifExe;
   WORD           wNumExe = 0;
   WORD           wNumCom = 0;
   WORD           wNumBat = 0;
   int            iType;
   WORD           wDriveNum;
   unsigned long  ulFree;
   char           szTmpBuf[MAX_RES];
   char           szText[3*MAX_RES];
   
   DPRINTF(("InitProcessing\n"))

   pAppsFound = NULL;
   pPrevApp = NULL;

   for (iType = 0; iType < NUM_EXE_TYPES; iType++)
      giExeNum[iType] = 0;

   gbDDEAllocFailed = FALSE;

   gwNumGroups = 0;
   gppszGroupNames = NULL;

   AppsPinf = NULL;
   OldPinf = NULL;

   if (!bFromProgman)
   {
      wDriveNum = UPCASE(*szSetupPath) - 'A' + 1;
      ulFree = (unsigned long)DosDiskFreeSpace(wDriveNum) >> 10;// KByte Slices
      DPRINTF(("%ld KBytes Available on drive %c:\n", ulFree, *szSetupPath))

      // We better have at least 2K
      if (ulFree < 2)
      {
         if (fFirstTime)
         {
            wsLoadSz(IDS_APPSU_NODISK_FT1, szText,
                                         sizeof(szText));

            wsLoadSz(IDS_APPSU_NODISK_FT2, szTmpBuf, sizeof(szTmpBuf));
            lstrcat(szText, szTmpBuf);

            wsLoadSz(IDS_APPSU_NODISK_FT3, szTmpBuf, sizeof(szTmpBuf));
            lstrcat(szText, szTmpBuf);
         }
         else
         {
            wsLoadSz(IDS_APPSU_NODISK_MM1, szText,
                                         sizeof(szText));

            wsLoadSz(IDS_APPSU_NODISK_MM2, szTmpBuf, sizeof(szTmpBuf));
            lstrcat(szText, szTmpBuf);
         }
         MessageBox(NULL, szText, szCaption,
                                             MB_OK | MB_ICONEXCLAMATION);
         return FALSE;
      }
   }

   if (OpenFile(wsLoadSz(IDS_APPLICATION_INF, NULL, 0), &ofs,
                           OF_EXIST | OF_SHARE_DENY_NONE) == -1)
   {
      wsLoadSz(IDS_NOAPPINF_BASE, szText, MAX_RES);
      lstrcat(szText, wsLoadSz(IDS_NOAPPINF_TAIL, NULL, 0));
      MessageBox(NULL, szText, szCaption, MB_OK | MB_ICONEXCLAMATION);
      return FALSE;
   }

   if ( (!(AppsPinf = infOpen(ofs.szPathName))) || (AppsPinf == (PINF)-1) )
   {
      wsLoadSz(IDS_CANTOPENAPPINF_BASE, szText, MAX_RES);
      lstrcat(szText, wsLoadSz(IDS_NOAPPINF_TAIL, NULL, 0));
      MessageBox(NULL, szText, szCaption, MB_OK | MB_ICONEXCLAMATION);
      return FALSE;
   }

   /* If we get to here apps.inf has been succesfully loaded into memory. */
   OldPinf = infSetDefault(AppsPinf);

   infLookup("dialog.caption",szCaption,MAX_CAPTION);

   pinf = infFindSection(NULL,wsLoadSz(IDS_PIF,NULL,0));

   // Determine number of Exe's Com's and Bat's in APPS.INF
   while (pinf)
   {
      infParseField(pinf,PF_EXEFILE,szExeName,sizeof(szExeName));
      pszExe = szExeName;

      iType = DetermineExeType(szExeName);

      switch (iType)
      {
         case EXE:
            wNumExe++;
            break;

         case COM:
            wNumCom++;
            break;

         case BAT:
            wNumBat++;
            break;
      }
      
      pinf = infNextLine(pinf);
   }

   gpprTable[EXE] = (PPIFREC)LocalAlloc(LPTR, sizeof(PIFREC) * wNumExe);
   gpprTable[COM] = (PPIFREC)LocalAlloc(LPTR, sizeof(PIFREC) * wNumCom);
   gpprTable[BAT] = (PPIFREC)LocalAlloc(LPTR, sizeof(PIFREC) * wNumBat);

   if (!gpprTable[EXE] || !gpprTable[COM] || !gpprTable[BAT])
      return FALSE;

   // Build Table that will be used by InAppsInf function
   pinf = infFindSection(NULL,wsLoadSz(IDS_PIF,NULL,0));

   while (pinf)
   {
      infParseField(pinf,PF_EXEFILE,szExeName,sizeof(szExeName));
      pszExe = szExeName;
      
      pszPifExe = (char *)LocalAlloc(LPTR, MAX_FILE_SPEC);
      if (!pszPifExe)
         return FALSE;

      while (*pszExe && *pszExe != '.')
         pszExe++;

      *pszExe++ = '\0';
      lstrcpy(pszPifExe,szExeName);

      if (!lstrcmpi(pszExe,&gszExeType[EXE][2]))
      {
         gpprTable[EXE][giExeNum[EXE]].pszName = pszPifExe;
         gpprTable[EXE][giExeNum[EXE]].pInf = pinf;
         giExeNum[EXE]++;
      }
      else if (!lstrcmpi(pszExe,&gszExeType[COM][2]))
      {
         gpprTable[COM][giExeNum[COM]].pszName = pszPifExe;
         gpprTable[COM][giExeNum[COM]].pInf = pinf;
         giExeNum[COM]++;
      }
      else if (!lstrcmpi(pszExe,&gszExeType[BAT][2]))
      {
         gpprTable[BAT][giExeNum[BAT]].pszName = pszPifExe;
         gpprTable[BAT][giExeNum[BAT]].pInf = pinf;
         giExeNum[BAT]++;
      }

      pinf = infNextLine(pinf);
   }

   /* If we get to here everything has gone OK, we have but to initialize
      the PIF structures.  If this fails, then initialization for setting
      up apps also fails.
      */
   return(InitializePIFstructs());
}



/***************************************************************************

ExitProcessing
--------------

DESCRIPTION:

   This procedure will free up any memory that has been allocated during
   Setup Applications as well as reset various global variables used by
   other areas of Setup.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               2/27/91     Created

***************************************************************************/
void PRIVATE ExitProcessing(HWND hwnd, BOOL bFromProgman)
{
   unsigned  i, j;
   PAPP  papp,pappTmp;

   DPRINTF(("Exit Processing\n"));

   /* Terminate the DDE conversation with Progman and close him if we have
      exec'd him. */

   fmClose();

   /* This is in case InitProcessing failed. (We did a StartWait before) */
   wsEndWait();

   for (j = 0; j < NUM_EXE_TYPES; j++)
   {
      for (i = 0; (int)i < giExeNum[j]; i++)
      {
         if (gpprTable[j][i].pszName)
            LocalFree((HANDLE)gpprTable[j][i].pszName);
         }

      if (gpprTable[j])
         LocalFree((HANDLE)gpprTable[j]);
      }

   papp = pAppsFound;
   while (papp)
   {
      pappTmp = papp;
      papp = papp->pNext;
      LocalFree((HANDLE)pappTmp);
      }

   for (i = 0; i < gwNumGroups; i++)
   {
      if (gppszGroupNames[i])
         LocalFree((HANDLE)gppszGroupNames[i]);
      }
   if (gppszGroupNames)
      LocalFree((HANDLE)gppszGroupNames);

   if ( AppsPinf )
   {
      infSetDefault(OldPinf);  // Reset default .inf to original .inf
      infClose(AppsPinf);     // Get rid of the Apps.inf and it's buffer.

      // reset caption to "Windows Setup"
      infLookup("dialog.caption", szCaption, MAX_CAPTION);
   }

   if (hAllPIF)
   {
      GlobalUnlock(hAllPIF);
      GlobalFree(hAllPIF);
      hAllPIF = 0;
      fpAllPIF = NULL;
   }

   // bring ourselves to the top
   if (!fFirstTime && !bFromProgman)
      BringWindowToTop(hwnd);

}


/***************************************************************************

FreeDiskAndPathDS
-----------------

DESCRIPTION:

   This procedure will free the local memory allocated for the purpose of
   searching disks and path for applications.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               7/22/91     Created

***************************************************************************/
void PRIVATE FreeDiskAndPathDS(PDSDISK pdsDisk, PDSPATH pdsPath)
{
   PDSDISK  pdsdTmp,pdsd;
   PDSPATH  pdspTmp,pdsp;


   pdsd = pdsDisk;
   while (pdsd)
   {
      pdsdTmp = pdsd;
      pdsd = pdsd->pNext;
      LocalFree((HANDLE)pdsdTmp);
   }

   pdsp = pdsPath;
   while (pdsp)
   {
      pdspTmp = pdsp;
      pdsp = pdsp->pNext;
      LocalFree((HANDLE)pdspTmp);
   }
}


/***************************************************************************

DisplayNoMemMessageBox
----------------------

DESCRIPTION:

   This procedure will display an out of memory error message whose wording
   differs contingent on the current installation mode (First Time vs
   Maintenance).

HISTORY:

   Modified by:      Date:       Comment:

   PAK               5/29/91     Created

***************************************************************************/
void PRIVATE DisplayNoMemMessageBox(void)
{
   char  szTmpBuf[MAX_RES];
   char  szNoMemMsg[4*MAX_RES];

   if (fFirstTime)
      {
      wsLoadSz(IDS_APPSU_NOMEM_FT1, szNoMemMsg, sizeof(szNoMemMsg));

      wsLoadSz(IDS_APPSU_NOMEM_FT2, szTmpBuf, sizeof(szTmpBuf));
      lstrcat(szNoMemMsg, szTmpBuf);

      wsLoadSz(IDS_APPSU_NOMEM_FT3, szTmpBuf, sizeof(szTmpBuf));
      lstrcat(szNoMemMsg, szTmpBuf);

      wsLoadSz(IDS_APPSU_NOMEM_FT4, szTmpBuf, sizeof(szTmpBuf));
      lstrcat(szNoMemMsg, szTmpBuf);
      }
   else
      {
      wsLoadSz(IDS_APPSU_NOMEM_MM1, szNoMemMsg, sizeof(szNoMemMsg));

      wsLoadSz(IDS_APPSU_NOMEM_MM2, szTmpBuf, sizeof(szTmpBuf));
      lstrcat(szNoMemMsg, szTmpBuf);
      }

   MessageBox(NULL, szNoMemMsg, szCaption, MB_OK | MB_ICONEXCLAMATION);
}
