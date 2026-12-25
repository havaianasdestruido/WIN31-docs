/***************************************************************************

MODULE: wsmboot.c - UI for modifying config.sys and autoexec.bat files


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   TL                01/01/88    Created

   PAK               5/24/91     Added call to GlobalCompact and wsYield
                                 Bug Fixes 7756,8050

   PAK               7/15/91     Himem.Sys Install/Update fixes

   PAK               10/25/91    Major Rework

***************************************************************************/
#include <limits.h>
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "pro.h"

/* Global far pointers to buffers that will contain autoexec.bat and
   config.sys contents. These can be modified by setup in case the
   buffer needs to be expanded.
   */
extern LPSTR   lpConfigBuff;
extern LPSTR   lpAutoBuff;

extern unsigned giBootDriveDetected;
extern char    szSystemIni[];
extern char    szHimemSwitch[];
extern BOOL    gbDontInstallHimem;
extern BOOL    gbForceHimemInstall;
extern BOOL    gbBootDriveSquished;
extern BOOL    gbWinDriveSquished;
extern BOOL    gbWinDriveLocal;
extern BOOL    gbCopyDevToBoot;
extern BOOL    gbUpdateEMM386;
extern BOOL    gbDeviceFileCopyError;
extern OHANDLE gohSwappedBootPath;
extern BOOL    gbStacker2Installed;

/* These Globals will be used in ws.c to determine the type
   of exit dialog tha will be offered to the user. */
BOOL  gbConfigSysUpdated = FALSE;
BOOL  gbAutoBatUpdated = FALSE;

/* module variables */

static HWND hTwin1, hTwin2;
static FARPROC lpfnOldProc1, lpfnOldProc2;
static WORD wCaretPos;

static LPSTR  szCRLF = "\r\n";
static PSTR   pszHIMEMEXE = "HIMEM.EXE";
static PSTR   pszHIMEMSYS = "HIMEM.SYS";

extern void FAR PASCAL DoQMAXLimMunging(char *);
extern BOOL FAR PASCAL SafeDiskProcessing(void);
extern BOOL FAR PASCAL IsAutoBufValid(void);
extern BOOL FAR PASCAL IsConfigBufValid(void);

BOOL   EXPORT wsSysBackEditDlg(HWND, WORD, WORD, LONG);
BOOL   EXPORT wsSysEditDlg(HWND, WORD, WORD, LONG);
HANDLE EXPORT DuplicateString(LPSTR);
LONG   EXPORT CatchFocusProc(HWND, WORD, WORD, LONG);
BOOL   EXPORT ForcedAltWriteDlg(HWND, WORD, WORD, long);

BOOL     PUBLIC  IsPathWritable(PSTR);

void     PRIVATE DoBootFileMods(HWND, BOOL);
BOOL     PRIVATE DoBootMod(PSTR, PSTR, PSTR, BOOL, WORD *, BOOL);
void     PRIVATE CopyBootFileToSwappedBoot(PSTR, BOOL);
void     PRIVATE WriteAltBootFiles(HWND, WORD);
void     PRIVATE MakeBootFileMsg(PSTR, PSTR, WORD, PSTR, int);
BOOL     PRIVATE EditLoadFile (HWND, PSTR, LPSTR);
void     PRIVATE fnSetEnvironmentSize(PSTR);
HANDLE   PRIVATE hread (PSTR, HANDLE);
BOOL     PRIVATE BlockDriverPresent(void);
BOOL     PRIVATE OldRamdriveInstalled(void);
int      wsPathTooLongDlg(void);
BOOL     PRIVATE MungeStacks( PSTR pszStack );

#define WABF_FORCED 1
#define WABF_NORMAL 2
#define WABF_SILENT 3

// Default values for "STACKS=X,Y" statement.

#define STACKS_X    "9"
#define STACKS_Y    "256"
#define STACKS_YI   256

/***************************************************************************

ModifyBootFiles
---------------

DESCRIPTION:

   This procedure will create new versions of config.sys and autoexec.bat.
   The user will decide whether these new versions will overwrite the current
   versions.


HISTORY:

   Modified by:      Date:       Comment:

   TL                1/1/88      Created

   PAK               5/24/91     Added call to GlobalCompact

***************************************************************************/
BOOL PUBLIC ModifyBootFiles(HWND hwnd, DWORD dwAIFlag)
{
   char  szConfigLine[MAXCMDLINELEN];
   char  szBuf[255];
   char  szQMax[MAXPATHLEN];
   DWORD XMSVer;
   BOOL  bDoBambi;
   PSTR  pszHmSw = NULL;
   BOOL  bBlockDriversPresent = FALSE;
   BOOL  bStacksFound = FALSE;

   /* If auto install mode and template file dictates no saving
      of modifications to boot files, then just return. */
   if ( (gInstallMode == AUTO) &&
        !(dwAIFlag & AIF_MODIFY_CONFIG) &&
        !(dwAIFlag & AIF_SAVE_CONFIG) )
      return TRUE;

   DPRINTF(("ModifyBootFiles\n"))

   if ( (giBootDriveDetected != -1) &&
        DosRemoveable(giBootDriveDetected + 'A' - 1) )
   {
      char  szBuf2[500];

      *szBuf = '\0';
      wsLoadSz(IDS_BOOTNOTGOOD,szBuf, sizeof(szBuf));
      wsprintf(szBuf2, szBuf, (char)(giBootDriveDetected + 64));
      *szBuf = '\0';
      wsLoadSz(IDS_BOOTNOTGOOD2,szBuf, sizeof(szBuf));
      lstrcat(szBuf2, szBuf);

      if (MessageBox(NULL, szBuf2, szCaption,
                     MB_RETRYCANCEL|MB_ICONINFORMATION) == ID_CANCEL )
         giBootDriveDetected = -1;
   }

   wsStartWait();

   if ( !OpenBootFiles() )
   {
      wsEndWait();
      return FALSE;
   }

   if ( giBootDriveDetected != -1 )
      bBlockDriversPresent = BlockDriverPresent();

   /* Remove incompatible drivers from config.sys. */
   CheckCompatibility();

   /**************************** 386MAX ************************************/

   GetPrivateProfileString(LOADSZRES(IDS_PARSLEY), QMAX_PROF, "", szQMax,
                           sizeof(szQMax), szSystemIni);
   if (*szQMax)
   {
      /* Erase string from system.ini. */
      WritePrivateProfileString(LOADSZRES(IDS_PARSLEY), QMAX_PROF, NULL, szSystemIni);
      DoQMAXLimMunging(szQMax);

      if (QMaxError())
      {
         MessageBox(hwnd,wsLoadSz(IDS_QMAXERROR,NULL,0),szCaption,
                     MB_OK|MB_ICONEXCLAMATION);
      }
   }

   /**************************** HIMEM *************************************/

   /* There may not be an XMS driver installed, we need to test for one. */

   if (!gbDontInstallHimem && XmsInstalled())
   {
      XMSVer = XmsVersion();
      DPRINTF(("XmsVersion() %lx\n", XMSVer))

      if ( gbForceHimemInstall ||
           (LOWORD(XMSVer) < XMS_SPEC_VER) ||
           ( (LOWORD(XMSVer) == XMS_SPEC_VER) &&
             (HIWORD(XMSVer) <= XMS_DRIVER_VER) ) )
      {
         if (*szHimemSwitch)
         {
            lstrcpy(szBuf, "/M:");
            lstrcat(szBuf, szHimemSwitch);
            pszHmSw = szBuf;
         }
         ModifyDeviceEntry(pszHIMEMEXE, pszHIMEMSYS, NULL, pszHmSw, CM_HIMEM);
      }
   }

   /*************************** SAFEDISK ***********************************/

   /* We will not do autoexec work if there is a newer smartdrv.exe.
      THIS IS THE ONLY CASE for which we will not install smartdrv.exe
      in AUTOEXEC.BAT. */
   bDoBambi = SafeDiskProcessing();


   /**************************** RAMDRIVE **********************************/

   /* Update RAM Drive if:
      - It is present in Config.sys
      - We can extract version information for it.
      - AND it is older than the RAM Drive we are shipping.
      */

   if ( OldRamdriveInstalled() &&
        ConfigFindRemove(RAMDRIVE, szConfigLine, CFR_FIND) )
      ModifyDeviceEntry(RAMDRIVE, NULL, NULL, NULL, 0);

   /**************************** EMM386 ************************************/

   /* Update to EMM386.EXE if EMM386.SYS or EMM386.EXE is present in
      CONFIG.SYS and it is not newer than the EMM386.EXE shipping with
      WIN31.
      */

   if ( ConfigFindRemove(OLDLIMDRIVER, szConfigLine, CFR_FIND) )
      ModifyDeviceEntry(OLDLIMDRIVER, LIMDRIVER, NULL, NULL, CM_EMM386);
   else if ( ConfigFindRemove(LIMDRIVER, szConfigLine, CFR_FIND) )
   {
      /* IF installed Version is NOT newer than shipped version, upgrade
         to shipped EMM386.EXE. */
      if ( gbUpdateEMM386 )
         ModifyDeviceEntry(LIMDRIVER, NULL, NULL, NULL, CM_EMM386);
   }

   /**************************** STACKS X,Y ********************************/
   /*
    * Modify stacks parameters according to the following rules:
    *  if X = 0
    *     set X = 9
    *  else
    *     nothing
    *
    *  id Y < 256
    *     set Y = 256
    *  else
    *     nothing.
    */
   szConfigLine[0] = '\0';
   bStacksFound = ConfigFindRemove(NULL, szConfigLine, CFR_FIND_STACKS);
   if ( MungeStacks(szConfigLine) )
   {
      if ( bStacksFound )
         ConfigFindRemove(NULL, NULL, CFR_REMOVE_LAST_FIND);

      ModifyConfigSys(szConfigLine,MCS_REPLACE_DEVICE);
      ConfigIsDirty();
   }

   /**************************** EGA.SYS ***********************************/

   /* If ega.sys is to be added we need to assure that it loads
      before mouse.sys.
      */
   if (*szEGASYS)
   {
      /* szEGASYS may be defined with a logical disk. E.g. "2:ega.sys" */
      if ( szEGASYS[1] == ':' )
         ModifyDeviceEntry(EGASYS, szEGASYS+2, NULL, NULL, CM_EGASYS);
      else
         ModifyDeviceEntry(EGASYS, szEGASYS, NULL, NULL, CM_EGASYS);

      /* If MOUSE.SYS is present remove and replace at end of CONFIG.SYS
         buffer. */
      if ( ConfigFindRemove(MOUSE_SYS, szConfigLine, CFR_FIND) )
      {
         ConfigFindRemove(MOUSE_SYS, NULL, CFR_REMOVE_LAST_FIND);
         ModifyConfigSys(szConfigLine, MCS_ADD_DEVICE);
         ConfigIsDirty();
      }
   }

   /* If we are running DOS >= 3.20 we will look into config.sys to
      find if an environment size other than the default of 160 bytes has
      been specified. If it has, we'll find the environment size and set up
      a profile string in system.ini.
      */
   if ( (HIWORD(GetVersion()) >= 0x320) &&
        ConfigFindRemove(NULL, szConfigLine, CFR_FIND_SHELL) )
      fnSetEnvironmentSize(szConfigLine);

   ModifyAutoexec(bDoBambi, wsPathTooLongDlg);

   /* Is at least one of the boot files dirty? */
   if ( IsConfigDirty() || IsAutoexecDirty() )
   {
      if ( giBootDriveDetected == -1 )
         WriteAltBootFiles(hwnd, WABF_NORMAL);
      else if ( (bBlockDriversPresent && IsConfigDirty()) ||
                (!gbWinDriveLocal && !gbCopyDevToBoot) ||
                (gbWinDriveSquished && !gbCopyDevToBoot) ||
                (gbBootDriveSquished && !gbStacker2Installed) ||
                gbDeviceFileCopyError )
         WriteAltBootFiles(hwnd, WABF_FORCED);
      else
      {
         if ( (gInstallMode == AUTO) || (gInstallMode == QUICK) )
         {
            if ( (dwAIFlag & AIF_MODIFY_CONFIG) || (gInstallMode == QUICK) )
               DoBootFileMods(hwnd, DO_SILENT);
            else if ( dwAIFlag & AIF_SAVE_CONFIG )
               WriteAltBootFiles(hwnd, WABF_SILENT);
         }
         else
         {
            wsEndWait();
            fDialog(DLG_CONFIGSYS, hwnd, wsConfigSysDlg);
         }
      }
   }
   FreeAutoexecBuffer();
   FreeConfigBuffer();
   wsEndWait();
   return TRUE;
}

int wsPathTooLongDlg(void)
{
   char  szMsg[MAX_RES * 2];

   wsLoadSz(IDS_PATH_TOO_LONG1,szMsg,MAX_RES);
   lstrcat(szMsg, wsLoadSz(IDS_PATH_TOO_LONG2,NULL,0));
   MessageBox(hwndWS, szMsg, NULL,
                 MB_OK | MB_ICONINFORMATION | MB_TASKMODAL);
   return(0);
}

/***************************************************************************

WriteAltBootFiles
-----------------

DESCRIPTION:

   This procedure 



HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/26/91    Created

***************************************************************************/
void PRIVATE WriteAltBootFiles(HWND hwnd, WORD wOption)
{
   BOOL  bNeedToWarn = FALSE;
   char  szMsg[400];
   char  szConfigWin[MAXPATHLEN];
   char  szAutoexecWin[MAXPATHLEN];

   szMsg[0] = '\0';

   if ( IsConfigDirty() )
   {
      lstrcpy(szConfigWin, szSetupPath);
      catpath(szConfigWin, CONFIG_WIN);
      
      bNeedToWarn = (GetUnusedName(szConfigWin, szConfigWin) != GUN_SAME);

      UpdateBootFile(szConfigWin, DO_CONFIG, WRITE_ALTERNATE);

      /* Dont format message if we are putting dialog. */
      if ( wOption != WABF_FORCED )
      {
         wsprintf(szMsg, LOADSZRES(IDS_BOOT_RENAMED), (LPSTR)CONFIG_SYS,
                  (LPSTR)szConfigWin);
         lstrcat(szMsg, "\n\n");
      }
   }
   if ( IsAutoexecDirty() )
   {
      lstrcpy(szAutoexecWin, szSetupPath);
      catpath(szAutoexecWin, AUTOEXEC_WIN);
      
      bNeedToWarn |= (GetUnusedName(szAutoexecWin, szAutoexecWin) != GUN_SAME);

      UpdateBootFile(szAutoexecWin, DO_AUTOEXEC, WRITE_ALTERNATE);

      /* Dont format message if we are putting dialog. */
      if ( wOption != WABF_FORCED )
         wsprintf(szMsg + lstrlen(szMsg), LOADSZRES(IDS_BOOT_RENAMED),
                  (LPSTR)AUTOEXEC_BAT, (LPSTR)szAutoexecWin);
   }

   if ( wOption == WABF_FORCED )
      fDialogWithlParam(DLG_FORCEDALTWRITE, hwnd, ForcedAltWriteDlg,
                        MAKELONG(szConfigWin,szAutoexecWin));
   else if ( (wOption == WABF_NORMAL) ||
             ((wOption == WABF_SILENT) && bNeedToWarn) )
      MessageBox(hwnd, szMsg, szCaption,
                 MB_OK | MB_ICONINFORMATION | MB_TASKMODAL);
}


#if 0
void CheckCompressedDrive(HWND hwnd)
{
   char szMsg[512];

   szMsg[0] = 0;
   GLGetObject(glhPathList,gohDstRoot,szMsg);

   if ( (giBootDriveDetected > 0 && IsSquished(giBootDriveDetected-1)) ||
        IsSquished((szMsg[0] - 'A')&31))
   {
      lstrcpy(szMsg, wsLoadSz(IDS_SQUISHEDDRIVE1,NULL,0));
      lstrcat(szMsg, wsLoadSz(IDS_SQUISHEDDRIVE2,NULL,0));
      MessageBox(hwnd, szMsg, szCaption, MB_OK | MB_ICONEXCLAMATION);
   }

   if (QMaxError())
   {
      MessageBox(hwnd,wsLoadSz(IDS_QMAXERROR,NULL,0),szCaption,
                 MB_OK|MB_ICONEXCLAMATION);
   }
}
#endif

BOOL EXPORT ForcedAltWriteDlg(HWND hDlg, WORD wMsg, WORD wParam, long lParam)
{
   switch (wMsg)
   {
      case WM_COMMAND:
         switch (wParam)
         {
            case ID_OK:
               EndDialog(hDlg, 0);
               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
      {
         char  szTmp[400], szTmp2[MAX_RES];
         char  szChangedBootFiles[50];
         PSTR  pszConfigWin, pszAutoexecWin;

         pszConfigWin = (PSTR)LOWORD(lParam);
         pszAutoexecWin = (PSTR)HIWORD(lParam);
         
         /* Which boot files are dirty? We know at least one is dirty, maybe
            both. */
         if ( !IsConfigDirty() )
            wsLoadSz(IDS_NEEDCHANGEAUTO, szChangedBootFiles,
                     sizeof(szChangedBootFiles));
         else if ( !IsAutoexecDirty() )
            wsLoadSz(IDS_NEEDCHANGECONFIG, szChangedBootFiles,
                     sizeof(szChangedBootFiles));
         else /* BOTH dirty */
            wsLoadSz(IDS_NEEDCHANGEBOTH, szChangedBootFiles,
                     sizeof(szChangedBootFiles));

         GetDlgItemText(hDlg, ID_STATUS0, szTmp, sizeof(szTmp));
         wsprintf(szTmp2, szTmp, (LPSTR)szChangedBootFiles);
         SetDlgItemText(hDlg, ID_STATUS0, szTmp2);

         GetDlgItemText(hDlg, ID_STATUS2, szTmp, sizeof(szTmp));
         wsprintf(szTmp2, szTmp, (LPSTR)szChangedBootFiles);
         SetDlgItemText(hDlg, ID_STATUS2, szTmp2);

         *szTmp = '\0';
         if ( IsConfigDirty() )
            wsprintf(szTmp, LOADSZRES(IDS_BOOT_RENAMED), (LPSTR)CONFIG_SYS,
                     (LPSTR)pszConfigWin);

         if ( IsAutoexecDirty() )
            wsprintf(szTmp + lstrlen(szTmp), LOADSZRES(IDS_BOOT_RENAMED),
                     (LPSTR)AUTOEXEC_BAT, (LPSTR)pszAutoexecWin);
         SetDlgItemText(hDlg, ID_STATUS1, szTmp);
         wsDlgInit(hDlg);
         break;
      }

      default:
         return FALSE;
   }
   return (TRUE);
}

/*-----------------------------------------------------------------------*\

wsConfigSysDlg

\*-----------------------------------------------------------------------*/
BOOL EXPORT wsConfigSysDlg(HWND hDlg, WORD wMsg, WORD wParam, long lParam)
{
   int id;
   char szBuf[200];
   char szDescBuf[200];
   int ids;

   switch (wMsg)
   {
      case WM_SYSCOMMAND:      // suppress taskman
         if (wParam == SC_TASKLIST)
            return TRUE;
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_OK:
               switch (id = QueryRadioButton(hDlg, ID_MODIFY, ID_NOMODIFY))
               {
                  case ID_REVIEW:
                     // Do AUTOEXEC stuff.
                     if ( IsAutoexecDirty() && IsAutoBufValid() &&
                          !fDialogWithlParam(DLG_SYSEDIT, hDlg,
                                             wsSysEditDlg, DO_AUTOEXEC) )
                        break;        

                     // Do CONFIG stuff.
                     if ( IsConfigDirty() && IsConfigBufValid() &&
                          !fDialogWithlParam(DLG_SYSEDIT, hDlg,
                                             wsSysEditDlg, DO_CONFIG) )
                        break;

                     /* FALL THROUGH. */

                  case ID_MODIFY:
                     wsStartWait();
                     DoBootFileMods(hDlg, DO_NORMAL);
                     wsEndWait();
                     EndDialog(hDlg, id);
                     break;

                  case ID_NOMODIFY:
                     // Let them change the names of saved versions.

                     if ( IsAutoexecDirty() && IsAutoBufValid() &&
                          !fDialogWithlParam(DLG_SYSBACKEDIT, hDlg,
                                             wsSysBackEditDlg, DO_AUTOEXEC) )
                        break;

                     if ( IsConfigDirty() && IsConfigBufValid() &&
                          !fDialogWithlParam(DLG_SYSBACKEDIT, hDlg,
                                             wsSysBackEditDlg, DO_CONFIG) )
                        break;

                     EndDialog(hDlg, id);
                     break;

                  default:
                     WinAssert(FALSE);
               }
               break;

            case ID_MODIFY:
            case ID_REVIEW:
            case ID_NOMODIFY:
               CheckRadioButton(hDlg, ID_MODIFY, ID_NOMODIFY, wParam);
               break;

            default:
               return(FALSE);
         }
         return (TRUE);

      case WM_INITDIALOG:

         CheckRadioButton(hDlg, ID_MODIFY, ID_NOMODIFY, ID_MODIFY);
         wsDlgInit(hDlg);

         wsLoadSz(IDS_NEEDCHANGE, szBuf, sizeof(szBuf));

         /* We know at least one of the config files is Dirty. */
         if ( IsConfigDirty() && IsAutoexecDirty() )
            ids = IDS_NEEDCHANGEBOTH;
         else if (IsConfigDirty())
            ids = IDS_NEEDCHANGECONFIG;
         else
            ids = IDS_NEEDCHANGEAUTO;

         wsprintf(szDescBuf, szBuf, (LPSTR)wsLoadSz(ids, NULL, 0));
         SetDlgItemText(hDlg, ID_STATUS1, szDescBuf);

//         CheckCompressedDrive(hDlg);

         SetFocus(GetDlgItem(hDlg, ID_MODIFY));
         return (FALSE);    // Set focus above.
   }
   return (FALSE);
}


/***************************************************************************

DoBootFileMods
--------------

DESCRIPTION:

   This procedure 

HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/26/91    Created

***************************************************************************/
void PRIVATE DoBootFileMods(HWND hDlg, BOOL bExpress)
{
   BOOL  bBootFilesInWinDir, bConfigDirty, bAutoexecDirty;
   WORD  wAutoMsg = 0, wConfigMsg = 0;
   char  szRoot[MAXPATHLEN];
   char  szConfigSys[MAXPATHLEN];
   char  szConfigOld[MAXPATHLEN];
   char  szAutoexecBat[MAXPATHLEN];
   char  szAutoexecOld[MAXPATHLEN];
   char  szMsg[400];

   bBootFilesInWinDir = fnGetFilePath(szRoot, NULL);
   bConfigDirty = IsConfigDirty();
   bAutoexecDirty = IsAutoexecDirty();

   if ( bConfigDirty )
   {
      lstrcpy(szConfigSys, szRoot);
      catpath(szConfigSys, CONFIG_SYS);
   }

   if ( bAutoexecDirty )
   {
      lstrcpy(szAutoexecBat, szRoot);
      catpath(szAutoexecBat, AUTOEXEC_BAT);
   }

   if ( bBootFilesInWinDir )
   {
      /* We are writing to the Windows directory. */
      if ( bConfigDirty )
      {
         GetUnusedName(szConfigSys, szConfigOld);
         UpdateBootFile(szConfigOld, DO_CONFIG, WRITE_ALTERNATE);
         wConfigMsg = MBDM_INWINDIR;
      }
      if ( bAutoexecDirty )
      {
         GetUnusedName(szAutoexecBat, szAutoexecOld);
         UpdateBootFile(szAutoexecOld, DO_AUTOEXEC, WRITE_ALTERNATE);
         wAutoMsg = MBDM_INWINDIR;
      }
   }
   else
   {
      /* We are writing to the root of the BOOT DRIVE. */
      if ( bConfigDirty )
      {
         if ( DoBootMod(szConfigSys, szRoot, szConfigOld, DO_CONFIG,
                        &wConfigMsg, bExpress) &&
              gohSwappedBootPath )
         {
            CopyBootFileToSwappedBoot(szConfigSys, DO_CONFIG);
         }
      }
      if ( bAutoexecDirty )
      {
         if ( DoBootMod(szAutoexecBat, szRoot, szAutoexecOld, DO_AUTOEXEC,
                        &wAutoMsg, bExpress) &&
              gohSwappedBootPath )
         {
            CopyBootFileToSwappedBoot(szAutoexecBat, DO_AUTOEXEC);
         }
      }
   }

   szMsg[0] = '\0';

   /* Construct the message which will inform the user about what we have
      just done. */
   if ( bConfigDirty && wConfigMsg )
   {
      MakeBootFileMsg(CONFIG_SYS, szConfigOld, wConfigMsg, szMsg,
                      sizeof(szMsg));
   }

   if ( bAutoexecDirty && wAutoMsg )
   {
      if ( bConfigDirty && wConfigMsg )
         lstrcat(szMsg, "\n\n");
      MakeBootFileMsg(AUTOEXEC_BAT, szAutoexecOld, wAutoMsg,
                      szMsg+lstrlen(szMsg), sizeof(szMsg)-lstrlen(szMsg));
   }

   if ( wAutoMsg || wConfigMsg )
      MessageBox(hDlg, szMsg, szCaption,
                                MB_OK | MB_ICONINFORMATION | MB_TASKMODAL);
}

/***************************************************************************

DoBootMod
---------

DESCRIPTION:

   This procedure 

   Returns TRUE if original Boot file modified, FALSE otherwise.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/29/91    Created

***************************************************************************/
BOOL PRIVATE DoBootMod(PSTR pszBoot, PSTR pszRoot, PSTR pszOld,
                       BOOL bDoConfig, WORD *pwMsg, BOOL bExpress)
{
   int   iUBF_Error;
   BOOL  bRetVal = FALSE;

   /* Is there already a pszBoot */
   if ( FindAnyFile(pszBoot) )
   {
      /* Update OLD pszBoot */
      lstrcpy(pszOld, pszRoot);
      if ( bDoConfig )
         catpath(pszOld, CONFIG_OLD);
      else
         catpath(pszOld, AUTOEXEC_OLD);

      GetUnusedName(pszOld, pszOld);

      iUBF_Error = UpdateBootFile(pszOld, bDoConfig, UPDATE_ORIGINAL);

      if ( (iUBF_Error == UBF_ERROR_READONLY) ||
           (iUBF_Error == UBF_ERROR_UNKNOWN) )
      {
         /* If pszBoot was read only or we couldn't rename the old one,
            UBF will have written proposed changes to pszOld. */
         *pwMsg = MBDM_READONLY;
         bRetVal = FALSE;
      }
      else
      {
         bRetVal = TRUE;
         /* if Express or auto setup do not report success. */
         if ( !bExpress )
            *pwMsg = MBDM_UPDATE;
         if ( bDoConfig )
            gbConfigSysUpdated = TRUE;
         else
            gbAutoBatUpdated = TRUE;
      }
   }
   else
   {
      bRetVal = TRUE;

      /* This will create a pszBoot */
      /* IF THIS FAILS, SETUP WILL THINK IT HAS SUCCEEDED. THIS IS BAD.
         WE PROBABLY WANT TO DEFAULT TO WINDOWS DIRECTORY IF THIS FAILS.
         I.e. UpdateBootFile(c:\win\config.win, DO_CONFIG, WRITE_ALTERNATE)
         */
      UpdateBootFile(pszBoot, bDoConfig, WRITE_ALTERNATE);
      if ( !bExpress )
         *pwMsg = MBDM_NEW_IN_ROOT;

      if ( bDoConfig )
         gbConfigSysUpdated = TRUE;
      else
         gbAutoBatUpdated = TRUE;
   }
   return bRetVal;
}

void PRIVATE CopyBootFileToSwappedBoot(PSTR pszBoot, BOOL bDoConfig)
{
   char  szRealBoot[MAXPATHLEN];

   GLGetObject(glhPathList, gohSwappedBootPath, szRealBoot);

   if ( bDoConfig )
      catpath(szRealBoot, CONFIG_SYS);
   else
      catpath(szRealBoot, AUTOEXEC_BAT);

   /* if Dos Copy is succesful make times match. */
   if ( PrivateDosCopy(pszBoot, szRealBoot, TRUE) )
   {
      int iHSrc, iHDst;

      if ( (iHSrc = _lopen(pszBoot, 0)) != -1 )
      {
         if ( (iHDst = _lopen(szRealBoot, 0)) != -1 )
         {
            _asm
            {
               mov ax, 5700h
               mov bx, iHSrc
               int 21h
               jc  exit
               mov ax, 5701h
               mov bx, iHDst
               int 21h
            exit:
            }
            _lclose(iHDst);
         }
         _lclose(iHSrc);
      }
   }
}



/***************************************************************************

MakeBootFileMsg
---------------

DESCRIPTION:

   This procedure 

HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/26/91    Created

***************************************************************************/
void PRIVATE MakeBootFileMsg(PSTR pszBootName, PSTR pszFQName,
                             WORD wMsgType, PSTR pszMsg, int iLenAllowed)
{
   char  szTmp[500];
   int   iLen;

   switch ( wMsgType )
   {
      case MBDM_INWINDIR:
         wsprintf(szTmp, LOADSZRES(IDS_BOOT_RENAMED), (LPSTR)pszBootName,
                                                      (LPSTR)pszFQName);
         if ( lstrlen(szTmp) < iLenAllowed )
            lstrcpy(pszMsg, szTmp);
         break;

      case MBDM_READONLY:
         wsprintf(szTmp, LOADSZRES(IDS_BOOT_READONLY), (LPSTR)pszBootName);

         iLen = lstrlen(szTmp);
         if ( iLen < iLenAllowed )
            lstrcpy(pszMsg, szTmp);
         else
            iLen = 0;

         wsprintf(szTmp, LOADSZRES(IDS_BOOT_RENAMED), (LPSTR)pszBootName,
                                                      (LPSTR)pszFQName);
         if ( lstrlen(szTmp) < iLen + iLenAllowed )
            lstrcpy(pszMsg + iLen, szTmp);
         break;

      case MBDM_UPDATE:
         wsprintf(szTmp, LOADSZRES(IDS_BOOT_UPDATED), (LPSTR)pszBootName);

         iLen = lstrlen(szTmp);
         if ( iLen < iLenAllowed )
            lstrcpy(pszMsg, szTmp);
         else
            iLen = 0;

         wsprintf(szTmp, LOADSZRES(IDS_BOOT_BACKUP), (LPSTR)pszBootName,
                                                      (LPSTR)pszFQName);
         if ( lstrlen(szTmp) < iLen + iLenAllowed )
            lstrcpy(pszMsg + iLen, szTmp);
         break;

      case MBDM_NEW_IN_ROOT:
         wsprintf(szTmp, LOADSZRES(IDS_BOOT_NEW), (LPSTR)pszBootName);
         if ( lstrlen(szTmp) < iLenAllowed )
            lstrcpy(pszMsg, szTmp);
         break;
   }
}


/*-------------------------------------------------------------------------*\

wsSysEditDlg

\*-------------------------------------------------------------------------*/
BOOL EXPORT wsSysEditDlg(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
   static HANDLE hCopy = NULL;
   static FARPROC lpfnNewEditControlProc = NULL;

   static BOOL bDoConfig;
   int         size;
   char        szTmp1[256];
   char        szTmp2[265];

   switch (wMsg)
   {
      case WM_SYSCOMMAND:      // suppress taskman
         if (wParam == SC_TASKLIST)
            return(TRUE);
         break;

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_OK:
               size = 1 + (int)SendDlgItemMessage(hDlg, ID_EDIT1,
                                                  WM_GETTEXTLENGTH, 0, 0L);
               if ( bDoConfig )
               {
                  FFREE(lpConfigBuff);
                  lpConfigBuff = FALLOC((LONG)size);

                  WinAssert(lpConfigBuff);

                  if (lpConfigBuff)
                  {
                     SendDlgItemMessage(hDlg, ID_EDIT1, WM_GETTEXT, size,
                                        (LONG)lpConfigBuff);
                     AnsiToOem(lpConfigBuff, lpConfigBuff);
                  }
               }
               else
               {
                  FFREE(lpAutoBuff);
                  lpAutoBuff = FALLOC((LONG)size);
                  WinAssert(lpAutoBuff);

                  if (lpAutoBuff)
                  {
                     SendDlgItemMessage(hDlg, ID_EDIT1, WM_GETTEXT, size,
                                        (LONG)lpAutoBuff);
                     AnsiToOem(lpAutoBuff, lpAutoBuff);
                  }

               }

               EndDialog(hDlg, TRUE);
               break;

            case ID_CANCEL:
               EndDialog(hDlg, FALSE);
               break;

            case ID_EDIT1:
            case ID_EDIT2:
               switch (HIWORD(lParam))
               {
                  static BOOL bScrolling = FALSE;

                  case EN_HSCROLL:
                  case EN_VSCROLL:
                     if (! bScrolling)
                     {
                        int pos;
                        HWND hwndThis, hwndOther;
                        WORD wSBDir, wSBMessage;

                        bScrolling = TRUE;
                        hwndThis = GetDlgItem(hDlg, wParam);
                        hwndOther = GetDlgItem(hDlg, (wParam == ID_EDIT1) ?
                                                     ID_EDIT2 : ID_EDIT1);

                        if (HIWORD(lParam) == EN_VSCROLL)
                        {
                           wSBDir = SB_VERT;
                           wSBMessage = WM_VSCROLL;
                        }
                        else
                        {
                           wSBDir = SB_HORZ;
                           wSBMessage = WM_HSCROLL;
                        }

                        pos = GetScrollPos(hwndThis, wSBDir);
        
                        SendMessage(hwndOther, wSBMessage, SB_THUMBPOSITION,
                                    MAKELONG(pos, 0));

                        SetScrollPos(hwndOther, wSBDir, pos, TRUE);
                     }

                     bScrolling = FALSE;
                     break;
        
                  default:
                     return(FALSE);
               }

               break;

            default:
               return(FALSE);
         }
         break;

      case WM_INITDIALOG:
      {
         LPSTR lpCopy;
         int nString1ID, nString2ID;
         char szBuf[MAXPATHLEN];

         /* Are we working on AUTOEXEC.BAT or CONFIG.SYS? */
         bDoConfig = (BOOL)lParam;

         /* Set up module handles to synchronized edit controls. */
         hTwin1 = GetDlgItem(hDlg, ID_EDIT1);
         hTwin2 = GetDlgItem(hDlg, ID_EDIT2);

         /* Subclass the two edit controls so we can catch the focus getting
          * set by a tab stop. */
         lpfnNewEditControlProc = MakeProcInstance((FARPROC)CatchFocusProc,
                                                   hInstWS);
         lpfnOldProc1 = (FARPROC)SetWindowLong(hTwin1, GWL_WNDPROC,
                                               (DWORD)lpfnNewEditControlProc);
         lpfnOldProc2 = (FARPROC)SetWindowLong(hTwin2, GWL_WNDPROC,
                                               (DWORD)lpfnNewEditControlProc);

         wsLoadSz(IDS_CONFIG_EDIT, szTmp1, sizeof(szTmp1));

         if ( bDoConfig )
         {
            /* CONFIG.SYS display. */

            lpCopy = lpConfigBuff;
            fnGetFilePath(szBuf, "config.sys");
            nString1ID = IDS_CONFIG1;
            nString2ID = IDS_CONFIG2;
         }
         else
         {
            /* AUTOEXEC.BAT display. */

            lpCopy = lpAutoBuff;
            fnGetFilePath(szBuf, "autoexec.bat");
            nString1ID = IDS_AUTO1;
            nString2ID = IDS_AUTO2;
         }

         /* Make a copy of the new buffer.  We're going to edit it so that
          * it is suitable for display, but we don't want to destroy the
          * original version. */

         hCopy = DuplicateString(lpCopy);
         WinAssert(hCopy);
         lpCopy = GlobalLock(hCopy);
         WinAssert(lpCopy);

         /* Start with beginning of files at top of edit controls. */
         SendMessage(hTwin1, EM_SETSEL, 0, 0L);
         SendMessage(hTwin2, EM_SETSEL, 0, 0L);

         /* Reset current selections for both edit controls. */
         wCaretPos = 0;

         OemToAnsi(lpCopy, lpCopy);

         EditLoadFile(hTwin2, szBuf, lpCopy);

         SetWindowText(hTwin1, lpCopy);

         wsprintf(szTmp2, szTmp1, (LPSTR)wsLoadSz(nString1ID, NULL, 0));

         SetDlgItemText(hDlg, ID_STATUS1, szTmp2);
         SetDlgItemText(hDlg, ID_STATUS2, wsLoadSz(nString2ID, NULL, 0));

         GlobalUnlock(hCopy);
         wsDlgInit(hDlg);

         break;
      }

      case WM_DESTROY:
         /* Reset the original edit control window procedures. */
         SetWindowLong(hTwin1, GWL_WNDPROC, (DWORD)lpfnOldProc1);
         SetWindowLong(hTwin2, GWL_WNDPROC, (DWORD)lpfnOldProc2);

         if (lpfnNewEditControlProc)
         {
            FreeProcInstance(lpfnNewEditControlProc);
            lpfnNewEditControlProc = NULL;
         }

         if (hCopy)
         {
            GlobalFree(hCopy);
            hCopy = NULL;
         }

         break;

      default:
         return(FALSE);
   }

   return(TRUE);
}


/*
 * CatchFocusProc()
 *
 * Window procedure to prevent tabbing to one of the synchronized edit
 * controls from selecting the whole buffer.  Sets selection back to previous
 * selection, instead.  Left mouse button clicks still set the focus and
 * caret position as before.
 *
 * Arguments:  Like standard window proc.
 *
 * Returns:    Like standard window proc.
 */
LONG EXPORT CatchFocusProc(HWND hwnd, WORD wMessage, WORD wParam, LONG lParam)
{
   static BOOL bInsideLButtonClick = FALSE;
   FARPROC lpfnOldProc;

   lpfnOldProc = (hwnd == hTwin1) ? lpfnOldProc1 : lpfnOldProc2;

   switch (wMessage)
   {
      case WM_LBUTTONDOWN:
         bInsideLButtonClick = TRUE;
         break;

      case WM_LBUTTONUP:
         bInsideLButtonClick = FALSE;
         break;

      case WM_SETFOCUS:
         if (! bInsideLButtonClick)
            /* Put the caret at the start of the previous selection if the
             * focus is set by a tab stop.  N.b., we can't just restore the
             * previous selection here because the two edit controls may have
             * different numbers of actual characters in them. */
            SendMessage(hwnd, EM_SETSEL, 0, MAKELONG(wCaretPos, wCaretPos));
         break;

      case WM_KILLFOCUS:
         /* Keep track of the start of previous selection as the caret
          * position. */
         wCaretPos = LOWORD(SendMessage(hwnd, EM_GETSEL, 0, 0L));
         break;

      case WM_GETDLGCODE:
         /* Don't let the dialog manager set the whole edit control buffer as
          * the selection when we're just going to change it immediately. */
         if (! bInsideLButtonClick)
            return(CallWindowProc(lpfnOldProc, hwnd, wMessage, wParam, lParam)
                   & (~ DLGC_HASSETSEL));
         break;

      default:
         break;
   }

   return(CallWindowProc(lpfnOldProc, hwnd, wMessage, wParam, lParam));
}


/*
 * DuplicateString()
 *
 * Duplicates a string.
 *
 * Arguments:  lpszOriginal - Original string to duplicate.
 *
 * Returns:    HANDLE - Global memory handle to duplicated string.  NULL if
 *                      unsuccessful.
 */
HANDLE EXPORT DuplicateString(LPSTR lpszOriginal)
{
   HANDLE hDuplicate;
   LPSTR lpszDuplicate;
   DWORD dwLen;

   dwLen = lstrlen(lpszOriginal) + 1;     /* + 1 for null terminator. */

   if ((hDuplicate = GlobalAlloc(GHND, dwLen)) != NULL)
   {
      if ((lpszDuplicate = GlobalLock(hDuplicate)) != NULL)
      {
         lstrcpy(lpszDuplicate, lpszOriginal);
         GlobalUnlock(hDuplicate);
         return(hDuplicate);
      }
   }

   return(NULL);
}

/*------------------------------------------------------------------------*\

wsSysBackEditDlg

\*------------------------------------------------------------------------*/
BOOL EXPORT wsSysBackEditDlg(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
   static BOOL bDoConfig;
   static BOOL bInitSelKilled = FALSE; 
   char szBuf[MAXSTR];
   char szBuf2[MAXSTR];
   char szFile[MAXPATHLEN];
   char szPath[MAXPATHLEN];

   switch (wMsg)
   {
      case WM_INITDIALOG:
      {
         bDoConfig = (BOOL)lParam;

         /* Format display string (AUTOEXEC.BAT or CONFIG.SYS). */
         GetDlgItemText(hDlg, ID_STATUS0, szBuf2, MAXSTR);
         if (bDoConfig)
            wsprintf(szBuf, szBuf2, (LPSTR)CONFIG_SYS);
         else
            wsprintf(szBuf, szBuf2, (LPSTR)AUTOEXEC_BAT);
         SetDlgItemText(hDlg, ID_STATUS0, szBuf);

         /* Limit # chars that can be entered in edit field. */
         SendDlgItemMessage(hDlg, ID_EDIT, EM_LIMITTEXT, MAXPATHLEN - 1, 0L);

         /* Saved version of boot file will be saved in Windows directory
            by default. */
         lstrcpy(szFile, szSetupPath);

         if (bDoConfig)
            catpath(szFile, CONFIG_WIN);
         else
            catpath(szFile, AUTOEXEC_WIN);

         if ( GetUnusedName(szFile, szFile) == GUN_FAILURE )
            /* GetUnusedName should never fail.  If it does we will
               continue as if everything had worked fine. */
            EndDialog(hDlg, TRUE);

         /* Display suggested alternate file name. */
         SetDlgItemText(hDlg, ID_EDIT, szFile);

         wsDlgInit(hDlg);
         break;
      }

      case WM_COMMAND:
         switch (wParam)
         {
            case ID_OK:
            {
               FCB   MyFCB;  /* Need an FCB for findfirst/findnext */
               BOOL  bValidPath = TRUE;
               int   iDriveNum, iTmp;

               GetDlgItemText(hDlg, ID_EDIT, szFile, MAXPATHLEN);

               /* If not fully qualified, append to windows directory. */
               if ( szFile[1] != ':' || szFile[2] != '\\' )
               {
                  lstrcpy(szPath, szSetupPath);
                  catpath(szPath, szFile);
                  lstrcpy(szFile, szPath);
               }
               /* Make copy of szFile. */
               lstrcpy(szPath, szFile);

               /* Strip file name. */
               StripPathName(szPath);

               SetErrorMode(TRUE);

               if ( (lstrlen(szPath) == 3) &&
                    ISCHAR(szPath[0]) && (szPath[1] == ':') &&
                    (szPath[2] = '\\') )
               {
                  iTmp = UPCASE(szPath[0]) - 'A';
                  iDriveNum = GetCurrentDrive();

                  SetCurrentDrive(iTmp);
                  if ( GetCurrentDrive() != iTmp )
                     bValidPath = FALSE;

                  SetCurrentDrive(iDriveNum);

                  /* PathIsWritable returns true if Writable. */
                  if ( ! IsPathWritable(szPath) )
                     bValidPath = FALSE;
               }
               else
                  bValidPath = DosFindFirst(&MyFCB, szPath, ATTR_DIR);


               /* Does specified directory exist? */
               if ( !bValidPath )
               {
                  MessageBox(hDlg, wsLoadSz(IDS_MC_INVALID_PATH, NULL, 0),
                             szCaption, MB_OK | MB_ICONEXCLAMATION |
                             MB_TASKMODAL);
                  SetFocus(GetDlgItem(hDlg, ID_EDIT));
                  SetErrorMode(FALSE);
                  break;
               }

               /* Does specified file already exist? */
               if ( FindAnyFile(szFile) )
               {
                  /* If it is read only, tell user to specify another. */
                  if ( !IsFileWritable(szFile) )
                  {
                     MessageBox(hDlg, wsLoadSz(IDS_MC_FILEREADONLY, NULL, 0),
                                szCaption, MB_OK | MB_ICONEXCLAMATION |
                                MB_TASKMODAL);
                     SetFocus(GetDlgItem(hDlg, ID_EDIT));
                     SetErrorMode(FALSE);
                     break;
                  }
                  else
                  {
                     if ( MessageBox(hDlg,
                                     wsLoadSz(IDS_MC_FILEEXISTS, NULL, 0),
                                     szCaption, MB_YESNO |
                                     MB_ICONINFORMATION | MB_TASKMODAL) !=
                                     ID_YES )
                     {
                        SetFocus(GetDlgItem(hDlg, ID_EDIT));
                        SetErrorMode(FALSE);
                        break;
                     }
                  }
               }
               /* File does not exist or if it does, it is not Read-Only
                  and user has given us the OK to overwrite. */

               if ( UpdateBootFile(szFile, bDoConfig, WRITE_ALTERNATE)
                    != UBF_ERROR_OK )
               {
                  MessageBox(hDlg, wsLoadSz(IDS_MC_COULDNTWRITE, NULL, 0),
                             szCaption, MB_OK | MB_ICONEXCLAMATION |
                             MB_TASKMODAL);
                  SetFocus(GetDlgItem(hDlg, ID_EDIT));
                  SetErrorMode(FALSE);
                  break;
               }
               SetErrorMode(FALSE);

               /* Since we've written the boot file buffer we should
                  free it. */
               if ( bDoConfig )
                  FreeConfigBuffer();
               else
                  FreeAutoexecBuffer();

               /* FALL THROUGH */
            }

            case ID_IGNORE: /* Don't Save */
               /* Don't free Boot file buffers here since user can
                  cancel and have another chance to save them. */
               bInitSelKilled = FALSE; 
               EndDialog(hDlg, TRUE);
               break;

            case ID_CANCEL:
               bInitSelKilled = FALSE; 
               EndDialog(hDlg, FALSE);
               break;

            case ID_EDIT:
               if ( !bInitSelKilled && HIWORD(lParam) == EN_SETFOCUS )
               {
                  bInitSelKilled = TRUE;
                  /* Set nothing selected in edit field. */
                  SendDlgItemMessage(hDlg, ID_EDIT, EM_SETSEL, 0, 0L);
               }
               else
                  /* we haven't processed the message. */
                  return FALSE;
               break;

            default:
               return(FALSE);
         }

      default:
         return(FALSE);
   }
   return(TRUE);
}


/*
 * Returns number of lines in new buffer if successful.  Returns (-1) if
 * unsuccessful.
 */
int PRIVATE EditLoadFile(HWND hwnd, PSTR szFile, LPSTR lpszCurrentBuffer)
{
   int nLines = -1;
   HANDLE h;
   LPSTR lpch;
   LPSTR lpNew, lpOld;

   /* Try to read in the old file. */
   h = hread(szFile, NULL);

   if (h)
   {
      /* We have an old file to keep in sync with the new file. */

      lpch = GlobalLock(h);
      WinAssert(lpch);

      if (lpch)
      {
         /* Synchronize old file with new. */
         lpNew = lpszCurrentBuffer;
         lpOld = lpch;
         nLines = 0;

         while (! ISEOF(*lpNew))
         {
            if ((*lpNew == ADDED_LINE_SIGN) || ! *lpOld)
            {
               if (! *lpOld)
               {
                  lpOld[0] = CR;
                  lpOld[1] = LF;
                  lpOld[2] = '\0';
               }
               else
                  Insert(lpOld, szCRLF);

               if (*lpNew == ADDED_LINE_SIGN)
                  lstrcpy(lpNew, lpNew + 1);
            }

            lpNew = fnNextConfigLine(lpNew);
            lpOld = fnNextConfigLine(lpOld);
            nLines++;
         }

         /* Terminate both files at same line.  Don't display anything past
          * the first Control-Z.
          */
         *lpNew = '\0';
         *lpOld = '\0';

         /* Convert to ANSI, note edit control must be ES_OEMCONVERT. */
         OemToAnsi(lpch, lpch);

         SetWindowText(hwnd, lpch);

         GlobalUnlock(h);
         GlobalFree(h);
      }
   }
   else
   {
      /* We DON'T have an old file to keep in sync with the new file. */
      lpNew = lpszCurrentBuffer;
      nLines = 0;

      while (! ISEOF(*lpNew))
      {
         if (*lpNew == ADDED_LINE_SIGN)
            lstrcpy(lpNew, lpNew + 1);

         lpNew = fnNextConfigLine(lpNew);
         nLines++;
      }

      *lpNew = '\0';
   }

   return(nLines);
}


/*
 * We will allocate more memory than file size to allow for synchronization
 * strings (adding CRLFs).
 */

#define SAFETY_DEPOSIT  (128 * 2)

HANDLE PRIVATE hread(PSTR szFile, HANDLE h)
{
   int      fh;
   LPSTR    lpch, lpsz, lpszPrev;
   LONG     len;
   int      cb = 0;
   OFSTRUCT of;
   char     c;

   fh = OpenFile(szFile, &of, OF_READ);

   if (fh == -1)
      return NULL;

   len = _llseek(fh, 0L, SEEK_END);

   _llseek(fh, 0L, SEEK_SET);

   if (h)
      h = GlobalReAlloc(h, len + 3 + SAFETY_DEPOSIT, 0);
   else
      h = GlobalAlloc(GHND, len + 3 + SAFETY_DEPOSIT);

   if (! h)
      return NULL;

   lpch = GlobalLock(h);
   WinAssert(lpch);
   if (len <= UINT_MAX)
      cb = _lread(fh, lpch, (WORD)len);

#if 0
   /* Convert all bogus control characters to space. */
   for (i = 0; i < cb; i++)
   {
      if (lpch[i] < ' ' && lpch[i] != 0x0D && lpch[i] != 0x0A)
      lpch[i] = ' ';
   }
#endif

   /* Find first ^Z or NULL in file. */
   lpszPrev = lpsz = lpch;
   c = *lpsz;
   while ( !ISEOF(c) )
   {
      lpszPrev = lpsz;
      lpsz = AnsiNext(lpsz);
      c = *lpsz;
   }

   /* Append a CR/LF if last character of file is neither. */
   if ( (*lpszPrev != CR) && (*lpszPrev != LF) )
   {
      *lpsz++ = CR;
      *lpsz++ = LF;
   }
   *lpsz = '\0';

   GlobalUnlock(h);
   _lclose(fh);

   return h;
}

/* fnSetEnvironmentSize
 *
 * Function will parse the passed argument szConfigLine to find a /e:
 * switch if one exists. If the environment size switch exists, this
 * function will add an environmentsize=<size> to the [386Enh] section
 * of system.ini.
 *
 * ENTRY: szConfigLine - Pointer to "shell=" command that was grabbed from
 *                       config.sys.
 *
 * EXIT: None.
 *
 */
void PRIVATE fnSetEnvironmentSize(szConfigLine)
PSTR szConfigLine;
{
   char  *szShell = szConfigLine;
   char  szEnvSize[10];
   char  *szEnvSizePtr = szEnvSize;

   do
   {
      while ( *szShell != '/' && *szShell )  // First seek switch char.
         ++szShell;

      if ( *szShell )
      {
         ++szShell;
         if ( UPCASE(*szShell) == 'E' )
         {
            szShell+= 2;                     // Point to the switch value.

            while ( ISDIGIT(*szShell ) )
               *szEnvSizePtr++ = *szShell++;
            *szEnvSizePtr = '\0';            // Terminate string.

            // We've got the size so place it into system.ini
            WritePrivateProfileString(NONWINAPP_SECT,ENVSIZE_SWITCH,
                                      szEnvSize,szSystemIni);

            break;   // Exit while loop because were done !!!
         }
      }
   } while ( *szShell );
}

/*
 * IsPathWritable
 * --------------
 *
 * Check if given path can accept write operations
 */
BOOL PUBLIC IsPathWritable(PSTR pszPath)
{
   char szPath[MAXPATHLEN];
   char szBuf[255];
   PSTR szPrefix = "aut";
   PSTR szExtension = "bak";
   WORD wLen = 0, wRet = 0;
   BOOL  bRetVal = FALSE;
   HFILE hFile;
   OFSTRUCT OpenBuf;

   lstrcpy(szPath,pszPath);

   if (  MakeUniqueFilename(szPath, szPrefix, szExtension) )
   {
      if ( hFile = OpenFile((LPSTR) szPath, &OpenBuf,
                                OF_CREATE | OF_WRITE ) )
      {

         wLen = lstrlen(szPath)+1;
         wRet = _lwrite(hFile,(LPSTR)szPath,wLen);

         if (wRet == wLen )
         {
           _llseek(hFile,0L, 0);
           wRet = _lread(hFile,(LPSTR)szBuf,wLen);
           szBuf[255] = '\0';

           if ( wRet == wLen && lstrcmp(szPath,szBuf) == 0 )
            bRetVal = TRUE;
         }

         _lclose(hFile);
         DosDelete((LPSTR) szPath);
      }
   }

   return bRetVal;
}

/***************************************************************************

BlockDriverPresent
------------------

   This procedure will scan CONFIG.SYS and determine if any of the Block
   Device drivers which are listed in the [block_devices] section of
   setup.inf are present.

ENTRY: void

EXIT: retuns TRUE if a single Block device driver listed in setup.inf is
      contained in CONFIG.SYS.  FALSE otherwise.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/5/91     Created

***************************************************************************/
BOOL PRIVATE BlockDriverPresent(void)
{
   char  szBuf[MAXCMDLINELEN];
   PINF  pinfSectP;

   pinfSectP = infFindSection(NULL, BLOCK_DEVICES);

   while ( pinfSectP != NULL )
   {
      if ( ConfigFindRemove(pinfSectP, szBuf, CFR_FIND) )
         return TRUE;
      pinfSectP = infNextLine(pinfSectP);
   }
   /* if we get to here we did not find a single Block device driver from
      the list in setup.inf in CONFIG.SYS. */
   return FALSE;
}

/***************************************************************************

OldRamdriveInstalled
--------------------

   This procedure will determine if a RAM drive is installed and if so
   wheter its date is older than the one that is shipped with win31.

ENTRY: void

EXIT: BOOL - TRUE if Installed RAMDRIVE.SYS is not newer than the one we
             shipped with 3.1.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/12/91    Created

***************************************************************************/
BOOL PRIVATE OldRamdriveInstalled(void)
{
   FCB   fcb;
   int   aiDisks[26], iNumDisks, i;
   char  szDrive[10];

   /* Initialize szDrive string that we will be using to look for volume
      label. */
   lstrcpy (szDrive+1, ":\\*.*");

   iNumDisks = GetFixedDisks(aiDisks); /* Get LOCAL disks */

   for ( i = 0; i < iNumDisks; i++ )
   {
      if ( !IsRamDrive(aiDisks[i]) )
         continue;

      /* Current Drive is a RAM Drive. */
      szDrive[0] = (char)(aiDisks[i] + 'A');

      /* Find Volume label */
      if ( !DosFindFirst(&fcb, szDrive, ATTR_VOLUME) )
         continue;

      /* Is Date older than date we ship? */
      if ( fcb.Date <= NEW_RD_DATE )
         return TRUE;
      else
         /* RAM Drive is newer than the one we shipped, do not update. */
         return FALSE;
   }
   /* If we get to here we did not find a RAM Drive. */
   return FALSE;
}

/* BOOL PRIVATE MungeStacks( PSTR pszStack );
 *
 * Function is responsible for munging the STACKS = X,Y line. The stacks
 * parameters must be set to the following parameters to avoid possible
 * problems while running Win 3.1
 *
 * Modify STACKS = X,Y parameters according to the following rules:
 *
 *  if X = 0
 *     set X = 9
 *  else
 *     nothing
 *
 *  if Y < 256
 *     set Y = 256
 *  else
 *     nothing.
 *
 *  ENTRY: pszStacks - Pointer to stacks line from users config.sys
 *
 *  EXIT: BOOL --> Returns TRUE if the stacks line was modified and must be
 *                 written out to config.sys.
 *                 Returns FALSE if the stacks line needed no modifications.
 */
BOOL PRIVATE MungeStacks( PSTR pszStack )
{
   char  szX[15] = {0};
   char  szY[15] = {0};
   BOOL  bResultX = FALSE;
   BOOL  bResultY = FALSE;

   if ( pszStack[0] ) {
      infParseField(pszStack,1,szX,sizeof(szX));  // Get existing X value.
      infParseField(pszStack,2,szY,sizeof(szY));  // Get existing Y value.
   }
   if ( (bResultX |= (atoi(szX) == 0)) )        // Do we have enough stacklets ?
      lstrcpy(szX,STACKS_X);

   if ( (bResultY |= (atoi(szY) < STACKS_YI)) ) // Are the stacklets big enough ?
      lstrcpy(szY,STACKS_Y);

   // Now, determine if we need to construct a new "stacks=X,Y" line.

   if ( !bResultX && !bResultY )
      return FALSE;                // Nope, return: "no stacks= mods needed"
   else {
      lstrcpy(pszStack,"STACKS="); // Yep, we have to modify "stacks="
      lstrcat(pszStack,szX);
      lstrcat(pszStack,",");       // Remember to put in the ','
      lstrcat(pszStack,szY);
   }
   return TRUE;                    // Return: "Yes, we modified stacks="
}





