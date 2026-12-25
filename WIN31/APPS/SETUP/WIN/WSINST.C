/*----------------------------------------------------------------------------
 |   wsinst.c - Install windows                        
 |                                 
 |   History:                                                                  
 |   01/01/88 toddla     Created                     
 |                                                                             
 |
 |   basic strategy:
 |   setup runs in 2 modes. firstime mode (fFirstTime == TRUE) and
 |   maintain mode (fFirstTime == FLASE).  in first time mode the background
 |   popup, help/exit buttons, instructions dialog are all created.  in
 |   maintain mode only the setup dialog (hwndDlg) is created.  most
 |   code should try to remain independant of these two modes but there
 |   are many places where this is not possible.  hwndWS and hwndDlg are
 |   two global window handle that many people use.  in maintain mode
 |   hwndDlg is the popup that has the menu on it.  in first time mode
 |   it is the first dialog that you see (that goes away after the
 |   first continue is hit).  hwndWS is used globaly as the dispatcher
 |   for messages.  in maintain mode there is no such global message
 |   queue and everything has to go through the dialog box.
 |
 *----------------------------------------------------------------------------*/
#include "winenv.h"

#include <cpl.h>
#include <string.h>
#include "sulib.h"

#include "ws.h"
#include "pro.h"
#include "frogman.h"
#include "wsindex.h"
#include "spstup.h"
#include "logpro.h"
#include "wsuapps.h"

/* Setup's entry point in the SwapFile DLL: */

#define SWAPFILE_DLL_NAME  "cpwin386.cpl"
#define SWAPFILE_DLL_ORD   3

#define BASE_SYSTEM_REQ    ( 8UL * 1024 * 1024)
#define FULL_SYSTEM_REQ    (10UL * 1024 * 1024)

#define READ_BUFFER_SIZE   2048

/* module variables */

static HANDLE hSwapFileDLL = NULL;
static SWAPFILEPROC lpfnSwapFileProc = NULL;

/* Global variables */
BOOL  gbBootDriveSquished = FALSE;
BOOL  gbDeviceFileCopyError= FALSE;
BOOL  gbWinDriveSquished = FALSE;
BOOL  gbWinDriveLocal = FALSE;
BOOL  gbCopyDevToBoot = FALSE;
BOOL  gbStacker2Installed = FALSE;

OHANDLE gohSwappedBootPath = 0;

/* external variables */

extern BOOL     gbWin3to31;    // declared in ws.c
extern BOOL     gbWin31to31;   // declared in ws.c
extern unsigned giBootDriveDetected;
extern OHANDLE  gohDevPath;
extern OHANDLE  gohRealBootPath;
extern char     *gpszSYSTEM;

/*  Declare these extern, they live in wsprtupd.c I need them here because
 *  of the problem retaining the default printer when we upgrade Win 3.0
 */
extern char szWindows[];
extern char szDevice[]; 

#ifdef DEBUG
extern char szMouseStr[];         // declared in wsinit.c
#endif

/* local prototypes */

BOOL  PRIVATE wsCopyIniSection(char *, char *, BOOL);
void  PRIVATE wsMergeIniFileSection(LPSTR ,LPSTR ,LPSTR );
BOOL  PRIVATE wsInstallPrinter(HWND, BOOL);
void  PRIVATE wsRenameWinver(void);
BOOL  PRIVATE wsSlamDevicesSection(PSTR);
void  PRIVATE wsRunApps(void);
void  PRIVATE wsWackOnWinIni(void);
BOOL  PRIVATE wsIsItemInstalled(PINF pinfItem, WORD wAction);
void  PRIVATE wsRestoreIni(PSTR szInfSect);
void  PRIVATE wsTweekSysIni(void);
void  PRIVATE InitializeBootFileMunging(void);
BOOL  PRIVATE SetUpSwapFile(HWND, unsigned long);
void  PRIVATE wsFinishFonts(LPLOG_ENTRY lptr);
void  PUBLIC  VirtualInstallDevices(void);

SWAPFILEPROC PRIVATE LoadSwapFileDLL(void);
extern void FAR PASCAL KernelFlushCache(int);
extern BOOL  PUBLIC  IsPathWritable(PSTR);
BOOL FAR PASCAL SwapFileInstDlgProc(HWND,WORD,WORD,LONG);
extern int FAR PASCAL IsStackerLoaded(unsigned char *);

BOOL PUBLIC wsInstallWindows(unsigned uMungeDll, char *szUserName,
                             char *szOrgName, DWORD dwAIFlag)
{
   char        buf[200];
   char        buf2[200];
   char        szCurrentDir[MAXPATHLEN];
   char        szOldFonts[MAX_SECT_NAME_LEN];
   char        szFonts[MAX_SECT_NAME_LEN];
   char        *pszUser = NULL;
   char        *pszOrg = NULL;
   HANDLE      HMod;
   OFSTRUCT    os;
   unsigned    fOptions = 0;
   BOOL        bDidWeUpgrade = FALSE;
   CUSTOMINFO  CustomInfo = { {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, 0 };
   MSG         msg;
   LPSTR       lpszSourceDir;
   int         iFilesToCopy;
   LPLOG_ENTRY lplog = NULL;
   unsigned long ulDiskSpaceRequired;
#ifdef DEBUG
   char szCWDBuf[256];
#endif

   /* Save current working directory                 */
   DosCwd(szCurrentDir);

   /* Disable screen savers.                         */
   SystemParametersInfo(SPI_SETSCREENSAVEACTIVE,0,0L,0);
   EnableHelp(TRUE);

#ifdef DEBUG
   if (fOnlyMungeBootFiles)
   {
      InitializeBootFileMunging();

      if (*szMouseStr)
      {
         fnTweekMouse(buf, szMouseStr);
         DPRINTF(("TweekMouse() Will add file to list -> %ls\n", (LPSTR)buf))
      }

      ModifyBootFiles(hwndWS, dwAIFlag);
      return(FALSE);
   }
#endif

   /*
    * If FULL install we ask user if he wants to:
    *  - Perform Partial Installation.
    *  - Modify Autoexec.bat to Run Windows on Startup
    *  - Install Printers
    *  - Set Up Applications
    *  - Read On-Line Documents
    */
   ulDiskSpaceRequired = FULL_SYSTEM_REQ;

   if (gInstallMode == FULL)
   {

#pragma message("")
#pragma message("The disk space requirements passed to SwapFile should be calculated based")
#pragma message("upon the installation type.")
#pragma message("")

      fOptions = (unsigned)fDialog(DLG_OPTIONS,hwndWS,wsOptionsDlg);

      if ( fOptions & OPT_CUSTOMIZE )
      {
         fDialogWithlParam(DLG_ADD_REMOVE,hwndWS,wsAddRemoveDlg,
                          (DWORD)(WORD)&CustomInfo);
         ulDiskSpaceRequired = BASE_SYSTEM_REQ + CustomInfo.lDiskSpaceDelta;
         wsYield(NULL);   // Allow re-paint here.
      }

   }
   else if ((gInstallMode == QUICK) && ! gbWin3to31)
      fOptions = OPT_SETUP_APPS;

   /* Call the SwapFile dialog if this is a 386 box. */
   if (bIs386)
   {
      DPRINTF(("Calling SetUpSwapFile().\r\n"))
      SetUpSwapFile(hwndWS, ulDiskSpaceRequired);
      DPRINTF(("Returned from SetUpSwapFile().\r\n"))
   }
   wsStartWait();   // Put up hourglass while we do all this processing.

   if (uMungeDll)            // enter user information into USER.EXE
      {
      lstrcpy(buf,szSetupPath);
      catpath(buf,gpszSYSTEM);

      if (uMungeDll & ADD_USER_NAME)
         pszUser = szUserName;

      if (uMungeDll & ADD_ORG_NAME)
         pszOrg = szOrgName;

      DPRINTF(("Munge shell.dll\n"))

      if (HMod = GetModuleHandle((LPSTR)"USER"))
         {
         DPRINTF(("GetModuleHandle call was successful\n"))
         KernelFlushCache(HMod);
         }

      if (!MungeShellDll(buf, pszUser, pszOrg))
         MessageBox(NULL, wsLoadSz(IDS_ERROR_MUNGING, NULL, 0),
                                 szCaption, MB_OK | MB_ICONEXCLAMATION);
      }

   if (gbWin3to31 || bUpdateOldWindows ) {     // If 3.0 to 3.1 upgrade, restore fonts.
      wsLoadSz(IDS_OLDFONTS, szOldFonts, sizeof(szOldFonts));
      wsLoadSz(IDS_FONTS, szFonts, sizeof(szFonts));
      wsCopyIniSection(szOldFonts, szFonts, TRUE );
   }

   // All questions have been asked, lets begin copying.
   // First init the copy objects depending on install type.

   iFilesToCopy = 150;

   glhFileList = GLCreateList(iFilesToCopy,sizeof(FILE_NODE_TAG),GL_FILES);

   DPRINTF(("glhFileList = %d\n", glhFileList));

   InitializeBootFileMunging();

   VirtualInstallDevices();
   wsVirtualInstallOptionals(glhFileList,dwAIFlag,fOptions,&CustomInfo);
   wsVirtualInstallCore(&lplog);
   wsUpdateExistingFiles();
   wsEndWait();

   wsPhysicalFileInstall(DLG_PROGRESS,NULL);

   wsStartWait();   // Put up hourglass while we do all this processing.

   wsFinishFonts(lplog);
   CreateBasePifs();

#ifdef DEBUG
   szCWDBuf[0] = '\0';
   DosCwd(szCWDBuf);
   DPRINTF(("Current directory before ModifyBootFiles() is '%s'.\n", szCWDBuf))
#endif

   wsEndWait();  // We have UI in ModifyBootFiles();

   ModifyBootFiles(hwndWS, dwAIFlag);

#ifdef DEBUG
   szCWDBuf[0] = '\0';
   DosCwd(szCWDBuf);
   DPRINTF(("Current directory after ModifyBootFiles() is '%s'.\n", szCWDBuf))
#endif

   // Tell snoozer about new title font before we do frogman DDE.

   SystemParametersInfo(SPI_SETICONTITLELOGFONT,0,0L,0);

#if 0

   // We don't need to do this for 3.X upgrades.

   if ( bUpdateOldWindows && !gbWin3to31) {

      /* Make some additional changes in system.ini */

      wsWackOnWinIni();
      wsSlamDevicesSection(wsLoadSz(IDS_DEVICES, NULL, 0));
   }
#endif

   wsRenameWinver();

   /*  Rename control.src to control.ini. We only need to do this if control.ini does not
    *  already exist. If control.ini does exist, then we want to merge 2 sections
    *  from control.src into existing control.ini
    */
   lstrcpy(buf,szSetupPath);
   catpath(buf,wsLoadSz(IDS_CONTROLINI,NULL,0));

   lstrcpy(buf2,szSetupPath);
   catpath(buf2,wsLoadSz(IDS_CONTROLSRC,NULL,0));

   if (OpenFile(buf, &os, OF_EXIST | OF_SHARE_DENY_NONE) != -1)
   {
      wsMergeIniFileSection((LPSTR)buf,(LPSTR)buf2,COLOR_SCH_SECT);
      wsMergeIniFileSection((LPSTR)buf,(LPSTR)buf2,PATTERNS_SECT);
      DosDelete(buf2);
   }
   else
      DosRename(buf2,buf);

   /* Now, lets create the registration database reg.dat ... After creating
    * the registration database "reg.dat" we'll delete setup.reg.
    * Note that we have to use different path for source file in case of
    * network or usual setup.
    * We pass pointer to string containing right path to execworker which
    * in turn call wvsprintf to insert it in correct location in exec string
    * which we takes from setup.inf
    */

   lstrcpy(buf,szSetupPath);
   catpath(buf,gpszSYSTEM);

   lpszSourceDir = bIsNetSetup ? szDiskPath : buf;

   wsExecWorker("data.register",0,lpszSourceDir);

   /* Now because we don't need .reg file in case of usual setup,
    * we can delete it.
    */
   if ( !bIsNetSetup)
   {
     lstrcpy(buf,szSetupPath);
     catpath(buf,"setup.reg");
     DosDelete(buf);
   }

   /**************************************************
    *                                                *  
    * Install/Update Printers                        *
    *                                                *    
    **************************************************/

   /*
    * Before printer dialog we want to "flush" our queue from keyoboard
    * messages. Usually we do it in processing DLG_INIT message but in this
    * case printer dialog belongs to control panel and we can not change it.
    */
    
   while (PeekMessage((LPMSG)&msg, NULL, WM_KEYFIRST, WM_MOUSELAST,
                        PM_NOYIELD|PM_REMOVE));

   // Flush all existence of previous printer drivers from CONTROL.ini
   WritePrivateProfileString("installed", NULL, NULL, LOADSZRES(IDS_CONTROLINI));

   // If it's an upgrade we call the function to add "upgraded printers" to
   // the ghPrintersToInstall list.

   if ( (gbWin3to31 || bUpdateOldWindows) && !gbWin31to31 )
      bDidWeUpgrade = wsUpdatePrtDrivers();

   if ( gInstallMode == QUICK && !bDidWeUpgrade && !gbWin31to31 )
      fDialog(DLG_EXPRESS_PRINTER, hwndWS, wsExpressPrinterDlg);

   // Now we may have printers to to install in the automated fasion so lets call
   // our printer installer with the automated flag.

   if ( ghPrintersToInstall || gbWin31to31 ) {

      GetProfileString(szWindows,szDevice,"",buf,sizeof(buf));   // Get default before George changes it.
      wsInstallPrinter(hwndWS, CP_AUTOMATED);

      if ( bDidWeUpgrade && *buf )
         WriteProfileString(szWindows,szDevice,buf);    // Reset the default printer.
   }

   // Now, only if the OPT_PRINTES bit is set (ie FULL install and checkbox checked.)
   // we'll let them install printers in interactive mode.

   if (fOptions & OPT_PRINTERS)
      wsInstallPrinter(hwndWS, CP_INTERACTIVE);

   /**************************************************
    *                                                *  
    * Build Program Manager Groups                   *
    *                                                *    
    **************************************************/

   /* Erase Control Panel Dialog (if still left around) */
   UpdateWindow(hwndWS);

#ifdef DEBUG
   szCWDBuf[0] = '\0';
   DosCwd(szCWDBuf);
   DPRINTF(("Current directory before ProgMan is '%s'.\n", szCWDBuf))
#endif

   if (!gbWin3to31) /* If new install, build groups. */
      wsProgman(wsLoadSz(IDS_PROGMAN_GROUP, buf, sizeof(buf)),FALSE,ADD_NEW);
   else
      wsProgman(wsLoadSz(IDS_NEW_GROUP, buf, sizeof(buf)),FALSE,REPLACE);

   if ((dwAIFlag & AIF_SETUP_APPS) || (dwAIFlag & AIF_SETUP_APPS_AUTO) ||
       (fOptions & OPT_SETUP_APPS))
   {
      if ((dwAIFlag & AIF_SETUP_APPS_AUTO) ||
          (gInstallMode == QUICK))
         wsInstallApps(hwndWS, NULL, AUTOMATED);
      else
         wsInstallApps(hwndWS, NULL, INTERACTIVE);
   }

   if (gbWin3to31 || bUpdateOldWindows )
      wsRestoreIni(wsLoadSz(IDS_RESTORE_SECT,NULL,0));

   wsBootShell();    // make progman.exe the shell in system.ini and fix taskman line
   wsTweekSysIni();  // Assure mmsystem.dll in installed.

   /* Remove CachedFileHandles=2 from the [boot] section of win.ini. Also, set
    * spooler=yes in the [windows] section of win.ini. */

   WriteProfileString(WINDOWS_SECT,SPOOLER,YES);

   /*  Now that we have nearly completed the setup, rename the temporary
    *  win.com to win.com.
    */

   GetWindowsDirectory(buf,sizeof(buf));          // Get path to temp win.com.
   lstrcpy(buf2,buf);                             // Make a second copy.
   catpath(buf,wsLoadSz(IDS_TEMP_WINCOM,NULL,0)); // Create fully qualified temp name.
   catpath(buf2,wsLoadSz(IDS_WINCOM,NULL,0));     // Create fully qualified correct name.

   if ( gbWin3to31 ) {           // If 3.X upgrade, delete old win.com.
      DosSetFileNormal(buf2);    // Ensure the old WIN.COM is not RO
      DosDelete(buf2);           // Delete the old one !!
   }
   DosRename(buf,buf2);          // Now rename the file.

   wsRunApps();

   ProClose();

   /* Restore current DOS directory. In case of network setup we
    * make setupe directory current .
    */

   if (bIsNetSetup)
      DosChDir(szSetupPath);
   else
      DosChDir(szCurrentDir);

   return TRUE;

} /* End proc InstallWindows */


/* void PRIVATE wsRestoreIni(PSTR szInfSect);
 *
 * Function will restore or edit .ini files based upon the instructions
 * found in the .inf section name given as the function argument.
 *
 * ENTRY: szInfSect - pointer to string specifing the .inf section to
 *                    be intrepreted.
 *
 * EXIT: None.
 *
 */
void PRIVATE wsRestoreIni(szInfSect)
PSTR szInfSect;
{
   PINF     pinf;
   char     szFile[MAX_FILE_SPEC];
   char     szSect[MAX_SECT_NAME_LEN];
   char     szOld[256+MAX_PROF_LINE_LEN];     // Max RHS + MAX profile len.
   char     szNew[256+MAX_PROF_LINE_LEN];     // Max RHS + MAX profile len.
   char     szRHS[256];                       // Max RHS allowed in .ini file.

   pinf = infFindSection(NULL,szInfSect);

   /*  Section looks like:
    *
    *   File,      sect,     Old,             New
    *   
    *  system.ini, Boot,    "olddrivers"    ,"drivers"
    */

   while ( pinf ) {
      infParseField(pinf,1,szFile,sizeof(szFile));
      infParseField(pinf,2,szSect,sizeof(szSect));
      infParseField(pinf,3,szOld,sizeof(szOld));
      infParseField(pinf,4,szNew,sizeof(szNew));

      if ( szOld[0] ) {
         GetPrivateProfileString(szSect,szOld,(LPSTR)"",szRHS,sizeof(szRHS),szFile);
         
         if ( szNew[0] )
            WritePrivateProfileString(szSect,szNew,szRHS,szFile);   // Write new.

         WritePrivateProfileString(szSect,szOld,NULL,szFile);       // Remove old.
      }
      pinf = infNextLine(pinf);
   }
}

/*
 * MergeIniFileSection
 * -------------------
 *
 * Function merges lines in section from source ini file to destination ini
 * file. Merge means adding/replacing lines in dest file with lines from
 * source file. All customized lines in dest file which don't have entries in
 * source file are left intact.
 *
 * ENTRY: lpszIniDst - fully qualified name of destination ini file
 *        lpszIniSrc - fully qualified name of source ini file
 *        lpszSection- merging section name
 *
 * EXIT:  none
 * 
 */

void PRIVATE wsMergeIniFileSection(LPSTR lpszIniDst,LPSTR lpszIniSrc,
                                 LPSTR lpszSection)
{

  PSTR pszBuf, pszKey;
  char szVal[MAXSTR];
  int  nb = 0;

  /* allocate a buffer for the key names */

  pszBuf = (PSTR)LocalAlloc(LMEM_FIXED, READ_BUFFER_SIZE);
  if ( !pszBuf )
   return;

  /* get all the key name in the "source" section */

  nb = GetPrivateProfileString(lpszSection, NULL, "",
                               pszBuf,READ_BUFFER_SIZE,lpszIniSrc);
  if ( nb )
  {
    /* Get the value for each key name, until we come to the
     * double null character
     * For each sring read we delete same profile string from the destination
     * file and add string we just read to it.
     */

     for (pszKey = pszBuf; *pszKey != '\0'; pszKey += strlen(pszKey) + 1)
       if ( GetPrivateProfileString(lpszSection, pszKey, "",
                 szVal, sizeof(szVal),lpszIniSrc))
       {
          WritePrivateProfileString(lpszSection, pszKey,NULL, lpszIniDst);
          WritePrivateProfileString(lpszSection, pszKey,szVal, lpszIniDst);
       }

  }

  LocalFree((HANDLE)pszBuf);

  return;

}

// do this after windows is fully installed.  with winver.exe in the
// windows root windows is successfully installed.

void PRIVATE wsRenameWinver()
{
   char old[MAXSTR];
   char new[MAXSTR];

   /* Delete the Setup state entry in SYSTEM.INI used in Zombie Setup. */
   WritePrivateProfileString(LOADSZRES(IDS_PARSLEY), STATE_PROF, NULL, szSystemIni);

   GLGetObject(glhPathList,gohDstRoot,old);     // old = c:\windows
   lstrcpy(new,old);                            // new = c:\windows

   catpath(old,wsLoadSz(IDS_OLDWINVER,NULL,0)); // old = c:\windows\winver
   catpath(new,wsLoadSz(IDS_NEWWINVER,NULL,0)); // old = c:\windows\winver.exe

   // First, we need to delete the old winver.

   DosDelete(new);

   // Now rename winver to winver.exe

   DosRename(old, new);
}

// exec an app and wait for it to terminate
//
// returns:
//   TRUE   exec was successful and app has been closed
//   FALSE   exec failed

BOOL PUBLIC WinExecWait(LPSTR szCmd, int sw)
{
   int iNumTasks;

   // now exec it, and wait till the # of tasks drops back to
   // what it is now.

   iNumTasks = GetNumTasks();

   EnableHelp(FALSE);
   EnableExit(FALSE);

   if (WinExec(szCmd, sw) < 32)
   {
      EnableHelp(TRUE);
      EnableExit(TRUE);
      return(FALSE);
   }

   // do the yield to make sure the app is going

   do
   {
      wsYield(0);
   } while ((int)GetNumTasks() > iNumTasks);

   EnableExit(TRUE);   // ok to exit now
   EnableHelp(TRUE);
   return(TRUE);
}

void PRIVATE wsRunApps()
{
   PINF pinf;
   char buf[MAXSTR];

   wsHelpTerm(hwndWS);      // kick out help

   for (pinf = infFindSection(NULL, "run"); pinf; pinf=infNextLine(pinf)) {

        infParseField(pinf, 1, buf,sizeof(buf));

        DPRINTF(("Running %s...\n", buf))

        WinExecWait(buf, SW_SHOWNORMAL);
   }
}

/*
 * wsTweekSysIni
 * -------------
 *
 * Function performs some hard-wired changes in system.ini
 *
 */
void PRIVATE wsTweekSysIni(void)
{

   char szBuf[128];

   szBuf[0] = '\0';

   /*
    * Get renamed line from boot section system.ini with name olddrivers.
    * if name mmsystem.dll is present there - do nothing
    * Otherwise add mmsystem.dll and write profile string back
    */

   if ( GetPrivateProfileString(BOOT_SECT_INI, DRIVERS_LINE, "", szBuf,
                                MAXSTR,szSystemIni))
   {
     strcat(szBuf,pszSPACE);
     if ( ! lstrstri(szBuf,MMSYSTEM_DLL) )
        strcat(szBuf,MMSYSTEM_DLL);
   }
   else
      strcpy(szBuf,MMSYSTEM_DLL);

   WritePrivateProfileString(BOOT_SECT_INI, DRIVERS_LINE , szBuf, szSystemIni);
}

/* wsCopyIniSection
 *
 * Function will copy whole section in win.ini and delete old one
 * if required.
 *
 * ENTRY: szSrc - Pointer to source win.ini section name.
 *
 *        szDest - Pointer to destination win.ini section name.
 *
 *        bDeleteOld - BOOL tells us weather to deleate the szSrc section or
 *                     leave it alone.
 *
 * EXIT: BOOL - Success = TRUE, Failure = FALSE.
 *
 */
BOOL PRIVATE wsCopyIniSection(szSrc, szDest, bDeleteOld )
char *szSrc;
char *szDest;
BOOL bDeleteOld;
{
   HANDLE   hBuf;
   LPSTR    lpBuf;
   char     szRHS[200];
   char     szBuf[MAX_RES * 2];

   DPRINTF(("Copy .ini section: %s to: %s \n",szSrc,szDest))

   if (! (hBuf = wsGetSectionProfiles(szSrc)) ) {
      wsLoadSz(IDS_FONT_RENAME_FAILED1,szBuf,MAX_RES);
      lstrcat(szBuf,wsLoadSz(IDS_FONT_RENAME_FAILED2,NULL,0));
      MessageBox(GetFocus(),szBuf,szCaption,MB_OK|MB_ICONEXCLAMATION);
      return FALSE;
   }

   lpBuf = GlobalLock(hBuf);   // Trade handle for pointer to profile strings.

   while ( *lpBuf && *(lpBuf+1) ) {  // Double NULL terminated list.

      GetProfileString(szSrc,lpBuf,(LPSTR)"",szRHS,200); // from [oldsect].
      WriteProfileString(szDest,lpBuf,szRHS);            // to [newsect].

      // Now, seek to next profile in lpBuf.

      while( *lpBuf )
         ++lpBuf;         // Seek to end of current profile.
      ++lpBuf;            // Increment pointer to beginning of next profile.
   }
   // Lastly, delete the [old] section and free allocated memory.

   if ( bDeleteOld )
      WriteProfileString(szSrc,NULL,NULL);

   GlobalUnlock(hBuf);
   GlobalFree(hBuf);
   return TRUE;
}

#if 0

/*
 * erase all printer from the win.ini devices section
 * use WriteProfileString(,,NULL) to completely remove the lines
 *
 */
BOOL PRIVATE wsSlamDevicesSection(PSTR szSection)
{
   char buf[512];   // large enought for most cases...
   char *ptr;

   GetProfileString(szSection, NULL, szNull, buf, sizeof(buf));

   ptr = buf;

   DPRINTF(("slamming devices section"))

   while (*ptr) {

      DPRINTF(("%s\n", ptr))
      // this removes the lines
      WriteProfileString(szSection, ptr, NULL);

      ptr += (lstrlen(ptr) + 1);
   }

   return TRUE;
}

#endif

BOOL PRIVATE wsInstallPrinter(HWND hwndWsu, BOOL bInteractive)
{
   APPLET_PROC lpfnCplApplet;
   LPSTR       lpDir;
   HANDLE      hMem;
   HANDLE      hCPL;
   unsigned    uUpdate;
   char        buf[MAX_PROF_LINE_LEN];

   EnableExit(FALSE);   // no exit

   DPRINTF(("wsInstallPrinter %d\n",bInteractive));

   if ((hCPL = LoadLibrary("main.cpl")) < 32)
      return FALSE;

   if (lpfnCplApplet = (APPLET_PROC)GetProcAddress(hCPL, "CplApplet"))
   {
      DPRINTF(("GetProcAddress CPL success\n"))
      
      if (hMem = GlobalAlloc(GMEM_SHARE | GMEM_MOVEABLE, (LONG)lstrlen(szDiskPath) + 1))
      {
         if (lpDir = GlobalLock(hMem))
         {
            lstrcpy(lpDir, szDiskPath);
            DPRINTF(("disk path  %ls\n", (LPSTR)lpDir))

            GlobalUnlock(hMem);
         }

         (*lpfnCplApplet)(0, CPL_INIT, 0L, 0L);

         if (bInteractive)
            (*lpfnCplApplet)(hwndWsu, CPL_DO_PRINTER_SETUP,
                           MAKELONG(hMem,0), 0L);
         else
         {
            wsDisplayStatus(DLG_STATUS_PRINTER);
            wsLoadSz(IDS_STATUS_PRNWAIT,buf,sizeof(buf));
            wsUpdateStatusWnd(buf);
             
            if ( gbWin31to31 )
               uUpdate = TRUE;
            else
               uUpdate = FALSE;

            DPRINTF(("Calling MAIN.CPL with:\n"))
            DPRINTF(("ghPrintersToInstall = %i\n",ghPrintersToInstall))
            DPRINTF(("Update 3.1 drivers = %l\n",uUpdate))
            DPRINTF(("Handle to memory containing disk path = %u\n",hMem))

            (*lpfnCplApplet)(0, CPL_DO_PRINTER_SETUP,
                             MAKELONG(hMem,ghPrintersToInstall),MAKELONG(0,uUpdate));

            if (ghPrintersToInstall)
            {
               GlobalFree(ghPrintersToInstall);
               ghPrintersToInstall = 0;
            }

            wsDestroyStatus();
            
         }
         (*lpfnCplApplet)(0, CPL_EXIT, 0L, 0L);
      }
   }

   FreeLibrary(hCPL);

   if (hMem)
      GlobalFree(hMem);

   EnableExit(TRUE);   // you can exit now

   return TRUE;
}

/* BOOL PUBLIC wsExecWorker(PSTR szProfile, int iHelpID,...);
 *
 * Function will exec a worker app (like notepad and regedit.) according
 * to data extracted from setup.inf that is identified by the szProfile
 * argument.
 *
 * ENTRY: szProfile - Pointer to profile string that will identify command
 *                    string to be pulled from the specified section of
 *                    setup.inf.
 *
 *        sziHelpID - This ID value identifies the help to be displayed in
 *                    the help windows while the worker app is running. This
 *                    id may be 0 to signify no help text is to be displayed.
 *
 * EXIT: BOOL - Bool return value as to success or failure of exec.
 *
 */
BOOL cdecl wsExecWorker(szProfile, iHelpID,...)
PSTR  szProfile;
int   iHelpID;
{
    char  buf[MAXSTR];
    char  ach[MAXSTR];
    BOOL  bRet = FALSE;

    EnableHelp(FALSE);
    EnableExit(FALSE);

    if ( infLookup(szProfile, buf,sizeof(buf)) )
    {
       wvsprintf(ach, (LPSTR)buf, (LPSTR)(&iHelpID+1));
       DPRINTF(("Command line for WinExec  %ls\n", (LPSTR)ach))
       bRet = WinExecWait(ach, SW_SHOWNORMAL);
    }

    EnableHelp(TRUE);
    EnableExit(TRUE);

    return bRet;
}

// set progman's size based on the current display

void PRIVATE SetProgmanSize()
{
   HDC hdc;
   int x1, y1, x2, y2;
   int xScreen, yScreen;
   char   buf[MAXSTR];

   #define MARGIN_SIZE(x)   ((x) / 10)

   hdc = GetDC(NULL);
   xScreen = GetDeviceCaps(hdc, HORZRES);
   yScreen = GetDeviceCaps(hdc, VERTRES);
   ReleaseDC(NULL, hdc);

   x1 = MARGIN_SIZE(xScreen);
   y1 = MARGIN_SIZE(yScreen);

   x2 = xScreen - MARGIN_SIZE(xScreen);
   y2 = yScreen - 2*MARGIN_SIZE(yScreen);

   wsprintf(buf, "%d %d %d %d 1", x1, y1, x2, y2);

   WritePrivateProfileString("Settings", "Window", buf, "progman.ini");
}


/* activate (give the focus to) the main progman group */

void PUBLIC ActivateMain(void)
{
   char   szGroupName[MAXSTR];
   char   buf[MAXSTR];
   PINF   pinf;

   DPRINTF(("ActivateMain()\n"))

   // now activate the groups that weren't minimized

   pinf = infFindSection(NULL,wsLoadSz(IDS_PROGMAN_GROUP,NULL,0));

        while (pinf) {

      infParseField(pinf, 1, szGroupName,sizeof(szGroupName));

      if (infParseField(pinf, 2, buf,sizeof(buf))) {
         fmActivate(szGroupName);
         break;
      }

      pinf = infNextLine(pinf);
   }
}


/****************************************************************************
 * generate an exe name for a progman item
 *
 * if on the path do not fully qualify
 * if not on the path fully qualify
 * if this is command.com use COMSPEC var first
 *
 ***************************************************************************/

void PUBLIC GenerateProgmanPath(PSTR filename, PSTR szPath)
{
   LPSTR lp;
   PSTR lpname;
   OFSTRUCT os;

   lpname = FileName(filename);

   // if we can open the unqualified file name then we know
   // it is on the path or in the windows directory.  In that
   // case don't fully qualify the path name.

   if (OpenFile(lpname, &os, OF_EXIST|OF_SHARE_DENY_NONE) != -1) {
      lstrcpy(szPath, lpname);   // non fully qualified file name
      return;
   }

   if (!lstrcmpi(lpname, "command.com") && (lp = lgetenv("COMSPEC")))
      lstrcpy(szPath, lp);      // COMSPEC exists, us it
   else
      lstrcpy(szPath, filename);   // use fully qualified name

}

#if 0

void PRIVATE wsWackOnWinIni()
{
   char szSect[MAXSTR], szKey[MAXSTR], szVal[MAXSTR];

   PINF pinf;


   for (pinf = infFindSection(NULL, "wininiupdate");
        pinf;
        pinf = infNextLine(pinf)) {

           DPRINTF(("[%s] %s=%s\n", szSect, szKey, szVal))

           infParseField(pinf, 1, szSect,sizeof(szSect));
           infParseField(pinf, 2, szKey,sizeof(szKey));
           infParseField(pinf, 3, szVal,sizeof(szVal));

      WriteProfileString(szSect, szKey, szVal);
   }
}

#endif

/* BOOL PUBLIC wsProgman(PSTR szInfSect, BOOL bDelCont, WORD wAction);
 *
 * Function will recurse the ProfileList using each profile string to lookup
 * progman DDE instructions from setup.inf. Using these instructions, this
 * function will do the progman DDE work needed for each of the items in the
 * list.
 *
 * ENTRY: szInfSect - Pointer to .inf section from which progman DDE instructions
 *                    will be read.
 *
 *        bDelCont - TRUE == delete contents of group during creation.
 *                   FALSE == Leave contents in tact during creation.
 *
 *        wAction - WORD describing action that will take place during addition of
 *                  progman items. One of:
 *
 *                    REMOVE  - Remove item's identified by lhFileList an szInfSect.
 *                    REPLACE - Replace item's identified by lhFileList an szInfSect.
 *                    ADD     - Add item's identified by lhFileList an szInfSect.
 *                    ADD_ALL - Add all items identified by lhFileList an szInfSect.
 *                    ADD_NEW - Add only those items that are new from 3.0 to 3.1
 *                    REPLACE_ALL - Replace  everything in the .in section. Ignore
 *                                  the profile list.
 *
 * EXIT: BOOL - TRUE == Success. FALSE == Failure.
 *
 */
BOOL PUBLIC wsProgman(szInfSect,bDelCont,wAction)
PSTR     szInfSect;
BOOL     bDelCont;
WORD     wAction;
{
   BOOL  bGroupExists;
   BOOL  bRet1, bRet2;
   BOOL  bOpen = FALSE;
   PINF  pinf, pinfGroup;
   char  szName[MAXSTR];
   char  szGroupName[MAXSTR];
   char  szExe[MAXSTR];
   char  szPath[MAXSTR];
   char  szSectName[MAXSTR];
   char  buf[MAXSTR];
   int   iIcon;

   if (! gbWin3to31 )            // If new install, set progman size.
      SetProgmanSize();

   pinf = infFindSection(NULL,szInfSect);
   WinAssert(pinf);

   if (!pinf)
          return FALSE;
   wsStartWait();

#ifdef DEBUG
   if (fDontCopy) {
      extern BOOL bBuildGroups;

      if (!bBuildGroups) {
         return TRUE;
      }
   }
#endif

  // first build all the groups.

   while (pinf) {
      infParseField(pinf,0,szSectName,sizeof(szSectName));          // get Section name.
      DPRINTF((".Inf Section:%s\n", szSectName))
      infParseField(pinf,1,szGroupName,sizeof(szGroupName));         // get Group name.
      DPRINTF(("Group:%s\n", szGroupName))
      bGroupExists = FALSE;
      pinfGroup = infFindSection(NULL,szSectName);
      while ( pinfGroup ) {
         if ( wsIsItemInstalled(pinfGroup,wAction) ) {
            if (! bGroupExists ) {
               if (! fmOpen(szGroupName,bDelCont) ) {
                  WinAssert(FALSE);
                  break;
               }
               else
                  bGroupExists = TRUE;
            }
            bRet1 = infParseField(pinfGroup,1,szName,sizeof(szName)); // Get Items icon title.
            bRet2 = infParseField(pinfGroup,2,buf,sizeof(buf));    // Get Items executable name.
            if ( bRet1 && bRet2 ) {                    // We have to have a title and name.
               *szExe = 0;
               infParseField(pinfGroup,3,szExe,sizeof(szExe));       // Get optional icon source file
               GenerateProgmanPath(buf, szPath);       // Qualify executable name.
               if (infParseField(pinfGroup,4,buf,sizeof(buf)))     // get optional icon index #
                  iIcon = atoi(buf);                   // convert to int
               else
                  iIcon = 0;                           // default icon index

               DPRINTF((" Item:%s %s %s %d\n", szName, szPath, szExe, iIcon))
               bOpen = TRUE;
               switch(wAction) {
                  case REMOVE:
                     fmRemoveItem(szName);
                     break;

                  case REPLACE:
                  case REPLACE_ALL:
                     fmRemoveItem(szName); /* Fall through is intended */

                  case ADD:
                  case ADD_ALL:
                  case ADD_NEW:
                     fmAddItem(szName,szPath,*szExe ? (PSTR)szExe : (PSTR)NULL,iIcon + 666);
                     break;
               }
            }
            else if ( bRet1 ) 
               fmRemoveItem(szName);
         }
         pinfGroup = infNextLine(pinfGroup);
      }
      pinf = infNextLine(pinf);
   }
   /*  now run through the groups again and minimize everthing
    *  that does not have a second field (non minimize flag)
    */
   if ( wAction == ADD_ALL || wAction == ADD_NEW ) {
      pinf = infFindSection(NULL,szInfSect);
      while (pinf) {
         infParseField(pinf, 1, szGroupName,sizeof(szGroupName));   // get group name and file name.
         if (!infParseField(pinf, 2, buf,sizeof(buf)) || *buf == 0)
            fmMinimize(szGroupName);
         pinf = infNextLine(pinf);
      }
      ActivateMain(); // Activate MAIN group.
   }

   if ( bOpen )
      fmClose();

   wsEndWait();  // From hourglass to arrow.
}

/* BOOL PRIVATE wsIsItemInstalled(PINF pinfItem, WORD wAction);
 *
 * Function will determine if the optional windows component identified by
 * pinfItem has been installed. This is done by checking the profile field
 * aginst the list of installed items pointer to by ListH.
 *
 * ENTRY: pinfItem - Ponter to .inf line identifing item to be installed.
 *
 *        wAction  - WORD value that denotes how the item will be delt with:
 *
 *                   REMOVE      - Remove only items in the profile list.
 *                   REPLACE     - Replace only items in the profile list.
 *                   ADD         - Add only items in the profile list.
 *                   ADD_NEW     - Add all items in profile list plus those from
 *                                 section that have no profile information.
 *                   ADD_ALL     - Add everything in the .inf section. Ignore
 *                                 the profile list.
 *                   REPLACE_ALL - Replace  everything in the .inf section.
 *                                 Ignore the profile list.
 *
 * EXIT: BOOL - TRUE == Item has been installed. FALSE == Item not installed.
 *
 */
BOOL PRIVATE wsIsItemInstalled(pinfItem, wAction)
PINF     pinfItem;
WORD     wAction;
{
   char    szProfile[MAX_PROF_LINE_LEN];
   char    szListProfile[MAX_PROF_LINE_LEN];
   OHANDLE ohCurFile;
   FILE_NODE_TAG  File;

   /*  Kind of silly to even call the function in the ADD_ALL case but I wanted
    *  to have all decisions localized here for maintainance considerations.
    */
   if ( (wAction == ADD_ALL) || (wAction == REPLACE_ALL) )
      return TRUE;

   /* If the profile field is NULL we always install this item. */

   if (! infParseField(pinfItem,5,szProfile,sizeof(szProfile)) || !szProfile[0] ) {
      if ( wAction == ADD_NEW || wAction == REPLACE )
         return TRUE;
      else
         return FALSE;
   }
   /*
    *  For the ADD and REMOVE options we need to examine the file list to see
    *  if the item was either removed or installed.
    */

   ohCurFile = GLGetNextObject(glhFileList,0);

   if ( !ohCurFile )
   {
      if ( wAction == REMOVE )
         return FALSE;
      else
         return TRUE;
   }

   // Loop through all file objects to see if it's installed !
   do {
      if ( GLGetObject(glhFileList,ohCurFile,(LPSTR) &File) ) {
         if ( File.wFileGroup == FT_OPTIONAL ) {

            // !!! Assumes setup.inf will be the current .inf file !!!

            if ( infParseField(File.lpUserPtr,4,szListProfile,sizeof(szListProfile)) ) {
               if (! lstrcmpi(szProfile,szListProfile) )
                  return TRUE;
            }
         }
      }
   } while ( ohCurFile = GLGetNextObject(glhFileList,ohCurFile));
   return FALSE;
}

/*
 * LoadSwapFileDLL
 *
 * Load the SwapFile DLL, and get Setup's entry point.
 *
 * ENTRY:   none
 *
 * EXIT:    SWAPFILEPROC - If the SwapFile DLL is loaded successfully, return
 *                         Setup's entry point to the SwapFile DLL.  If the
 *                         load fails, return NULL.
 *
 */
SWAPFILEPROC PRIVATE LoadSwapFileDLL(void)
{
   char szSwapFileDLLSpec[MAX_FILE_SPEC_LEN];
   FCB  fcbSwapFileDLL;

   // First look in the Windows directory.
   if (! GetWindowsDirectory(szSwapFileDLLSpec, sizeof(szSwapFileDLLSpec)))
      // Bail out ungracefully.
      return(NULL);
   catpath(szSwapFileDLLSpec, SWAPFILE_DLL_NAME);

   // Check to see if the file exists first, so LoadLibrary() doesn't
   // throw up its SYSMODAL message box.

   if (DosFindFirst(&fcbSwapFileDLL, szSwapFileDLLSpec, ATTR_FILES))
      hSwapFileDLL = LoadLibrary(szSwapFileDLLSpec);
   else
   {
      // Look in the System directory.

      if (! GetSystemDirectory(szSwapFileDLLSpec, sizeof(szSwapFileDLLSpec)))
         // Bail out ungracefully.
         return(NULL);
      catpath(szSwapFileDLLSpec, SWAPFILE_DLL_NAME);

      // This is the last place we'll look, so we'll let LoadLibrary()
      // throw up its SYSMODAL message box if it can't find the
      // SwapFile DLL.

      hSwapFileDLL = LoadLibrary(szSwapFileDLLSpec);
   }

   // Has the SwapFile DLL been loaded successfully?
   if (hSwapFileDLL < 32)
   {
      // No, bail out.
      hSwapFileDLL = NULL;
      return(NULL);
   }

#ifdef DEBUG
   OutputDebugString("Loaded SwapFile: ");
   OutputDebugString(szSwapFileDLLSpec);
   OutputDebugString("\r\n");
#endif

   // Get Setup's entry point.
   return((SWAPFILEPROC)GetProcAddress(hSwapFileDLL,
                                       (LPSTR)MAKELONG(SWAPFILE_DLL_ORD, 0)));
}

/*
 * SetUpSwapFile
 *
 * Calls the SwapFile customization dialog from CPWIN386.CPL.
 *
 * (Remember to separate the call for actually creating the SwapFile from
 *  this function, so it may be called with default values during Automated
 *  Install.)
 *
 * Arguments:  hwndParent      - handle to parent
 *             ulSpaceRequired - Additional disk space that will be required
 *                               by Setup.
 *
 * Returns:    BOOL - TRUE if SwapFile setup finished successfully, FALSE if
 *                    not.
 */
BOOL PRIVATE SetUpSwapFile(HWND hwndParent, unsigned long ulSpaceRequired)
{
   BOOL bRetVal = FALSE;
   SWAPFILEPROC lpfnSwapFileProc;
   SprtData SwapFileInfo;
   FARPROC lpfnInst;
   HWND hwndInst = NULL;

   /* Load SwapFile DLL, and get Setup's SwapFile entry point. */
   lpfnSwapFileProc = LoadSwapFileDLL();

   /* Did we successfully load the SwapFile DLL? */
   if (lpfnSwapFileProc)
   {
      /* Yes.  Initialize SwapFile information structure. */

      SwapFileInfo.StpResBytes = ulSpaceRequired;
      SwapFileInfo.Win300SpCopied = gbClonedSpartPar;
      SwapFileInfo.StpResDrv = (BYTE)UPCASE(szSetupPath[0]);

#ifdef DEBUG
      OutputDebugString("SwapFile Call: Asking for default values...\r\n");
#endif

      if (gInstallMode != FULL)
	{
	  if (!(*lpfnSwapFileProc)(hwndParent,TRUE,TRUE,&SwapFileInfo))
	      bRetVal = TRUE;
	}
	  /* Get default SwapFile values. */
      else if (! (*lpfnSwapFileProc)(hwndParent, FALSE, FALSE, &SwapFileInfo))
      {
         /* Call up the SwapFile dialog box with default values just obtained
          * to allow the user to change the SwapFile settings before a
	  * swapfile is created. */

	 lpfnInst = MakeProcInstance(SwapFileInstDlgProc,hInstWS);
	 if (lpfnInst)
	     hwndInst = CreateDialog(hInstWS,MAKEINTRESOURCE(DLG_SWINST),
				     hwndParent,lpfnInst);

#ifdef DEBUG
         OutputDebugString("SwapFile Call: Calling up dialog box...\r\n");
#endif
         if (! (*lpfnSwapFileProc)(hwndParent, TRUE, FALSE, &SwapFileInfo))
         {
            /* Create the SwapFile. */
#ifdef DEBUG
            OutputDebugString("SwapFile Call: Creating SwapFile...\r\n");
#endif
            if (! (*lpfnSwapFileProc)(hwndParent, FALSE, TRUE, &SwapFileInfo))
               bRetVal = TRUE;
         }
      }
   }

   /* Free the SwapFile DLL if loaded. */
   if (hSwapFileDLL)
      FreeLibrary(hSwapFileDLL);

   if (hwndInst)
       DestroyWindow(hwndInst);

   if (lpfnInst)
       FreeProcInstance(lpfnInst);

   UpdateWindow(hwndParent);

   return(bRetVal);
}

/* SwapFileInstDlgProc
 *
 *  just positions the dialog
 */

BOOL FAR PASCAL SwapFileInstDlgProc(HWND hwnd, WORD wMsg, WORD wParam,
                                    LONG lParam)
{
    RECT rc;
    HDC hdc;
    int x, y;

   if (wMsg == WM_INITDIALOG)
   {
      /* position the dialog centered horizontally close to the bottom of
       * the screen ("close to" depending on the logical resolution)
       */
      GetWindowRect(hwnd,&rc);
      hdc = GetDC(hwnd);
      y = GetSystemMetrics(SM_CYSCREEN) - (rc.bottom-rc.top) -
          GetDeviceCaps(hdc,LOGPIXELSY)/3;
      x = (GetSystemMetrics(SM_CXSCREEN) - (rc.right-rc.left))/2;
      ReleaseDC(hwnd,hdc);
      SetWindowPos(hwnd,NULL,x,y,0,0,SWP_NOSIZE);
      EnableWindow(hwnd,FALSE);
      ShowWindow(hwnd,SW_SHOW);
      UpdateWindow(hwnd);
      DefWindowProc(hwnd,WM_NCACTIVATE,TRUE,0L);
      return TRUE;
   }
   else if (wMsg == WM_NCACTIVATE && !wParam)
   {
      PostMessage(hwnd,WM_NCACTIVATE,TRUE,0L);
      return FALSE;
   }
   return FALSE;
}                                   


void PRIVATE InitializeBootFileMunging(void)
{
   char  szBootPath[MAXPATHLEN];
   char  szSwapBootPath[MAXPATHLEN];
   char  szBuf[255];
   char  szBuf2[500];
   BOOL  bFirstPass = TRUE;
   BOOL  bWinDriveSwapped2 = FALSE;
   BOOL  bWinDriveStacked2 = FALSE;
   BOOL  bBootDriveSwapped2 = FALSE;
   int   iWinDrive, iBootDrive, iStackerVer;
   unsigned char  aucSwappedDrives[26], uc;

   /* We analyze following conditions now:
      - If we can not determine boot drive - use setup directory ;
      - Otherwise for removable drive find config.sys in current disk;
      - if not found - show dialog box;
      - if found or for non-removeable - check writability of disk;
        and if not writable - show dialog box;
      - Result of user answer can be Retry or Save in Setup Dir.
      N.b. We never give them opportunity to say Cancel.
      */

   wsStartWait();

   /* Determine the Windows Drive Type. First, make Windows Drive
      zero-based integer. */
   iWinDrive = UPCASE(*szSetupPath) - 'A';
   gbWinDriveLocal = (GetDriveType(iWinDrive) == DRIVE_FIXED);

   /* Initialize SwappedDrives array. */
   for ( uc = 0; uc < 26; uc++ )
      aucSwappedDrives[uc] = uc;

   /* This call to GetFilePath will initialize giBootDriveDetected if it
      has not already been initialized. */
   if ( !fnGetFilePath(szBuf,CONFIG_SYS) )
   {
      /* We have probably found the BOOT drive. */
      SetErrorMode(TRUE);

      /* BootDrive is 1 based. */
      szBootPath[0] = (char)(giBootDriveDetected + 'A' - 1);
      szBootPath[1] = ':';
      szBootPath[2] = '\\';
      szBootPath[3] = '\0';

      while ( (DosRemoveable(*szBootPath) && !FindAnyFile(szBuf)) ||
           !IsPathWritable(szBootPath) )
      {
         if ( bFirstPass )
         {
            bFirstPass = FALSE;
            *szBuf = '\0';
            wsLoadSz(IDS_BOOTNOTGOOD,szBuf, sizeof(szBuf));
            wsprintf(szBuf2, szBuf, (char)(giBootDriveDetected + 64));
            *szBuf = '\0';
            wsLoadSz(IDS_BOOTNOTGOOD2,szBuf, sizeof(szBuf));
            lstrcat(szBuf2, szBuf);
         }

         wsEndWait();
         if (MessageBox(NULL, szBuf2, szCaption,
                        MB_RETRYCANCEL | MB_ICONINFORMATION) == ID_CANCEL)
         {
            giBootDriveDetected = -1;
            break;
         }
         wsStartWait();
      }
      SetErrorMode(FALSE);
   }

   wsStartWait();

   /* If boot drive is detected, determine whether it is squished or
      stacked. Also determine if Windows drive is Stacked or Squished. */
   if ( giBootDriveDetected != -1 )
   {
      /* Make Boot Drive zero-based integer. */
      iBootDrive = giBootDriveDetected - 1;

      gbBootDriveSquished = IsSquished(iBootDrive);
      gbWinDriveSquished = IsSquished(iWinDrive);

      if ( (iStackerVer = IsStackerLoaded(aucSwappedDrives)) >= 200 )
      {
         gbStacker2Installed = TRUE;
         bWinDriveSwapped2 = ((int)aucSwappedDrives[iWinDrive] != iWinDrive);
         bWinDriveStacked2 = IsSquished(iWinDrive);

         bBootDriveSwapped2 = ((int)aucSwappedDrives[iBootDrive] != iBootDrive);

         if ( bBootDriveSwapped2 )
         {
            szSwapBootPath[0] = (char)(aucSwappedDrives[iBootDrive] + 'A');
            szSwapBootPath[1] = ':';
            szSwapBootPath[2] = '\\';
            szSwapBootPath[3] = '\0';
            gohSwappedBootPath = GLAddObject(glhPathList, szSwapBootPath);
         }
      }
      
      if ((!gbWinDriveLocal && (!gbBootDriveSquished || bBootDriveSwapped2)) ||
          bWinDriveStacked2 ||
          bWinDriveSwapped2 ||
          (gbWinDriveSquished && !gbBootDriveSquished) )
      {
         /* If we get to here, szBootPath will have been created above. */
         gbCopyDevToBoot = TRUE;
         gohDevPath = GLAddObject(glhPathList, szBootPath);
      }

      /* if gohDevPath has not been defined in above conditional, then
         we do not need to define gohRealBootPath since it must
         be OK (or desired) to copy devices to Windows directory
         and reference them directly from there. */
      if ( gohDevPath && bBootDriveSwapped2 )
      {
         *szBootPath = (char)(aucSwappedDrives[iBootDrive] + 'A');
         gohRealBootPath = GLAddObject(glhPathList, szBootPath);
      }
   }

   /* if gohDevPath has not been defined in above conditional, then it must
      be OK (or desired) to copy devices to Windows directory and reference
      them directly from there. */
   if ( !gohDevPath )
      gohDevPath = GLAddObject(glhPathList, szSetupPath);

   wsEndWait();
}

/* void PRIVATE wsFinishFonts(LPLOG_ENTRY lplog);
 *
 * This function handles all win.ini and system.ini editing chores
 * that are associated with installing fonts. This function is called
 * during both first time and maintain mode.
 *
 * ENTRY: LPLOG_ENTRY lptr - Pointer to logged font install information
 *                           linked list that will need to be written to
 *                           win.ini. Info for device fonts only.
 *
 * EXIT: None.
 *
 */
void PRIVATE wsFinishFonts(LPLOG_ENTRY lplog)
{
   char           szLHS[MAX_INF_LINE_LEN];
   char           szSect[MAX_SECT_NAME_LEN];
   char           szSmall[MAX_INF_LINE_LEN];
   OHANDLE        ohCurFile;
   FILE_NODE_TAG  File;

   wsLoadSz(IDS_FONTS,szSect,sizeof(szSect));
   ohCurFile = GLGetNextObject(glhFileList,0);

   WinAssert(ohCurFile);

   do {
      if ( GLGetObject(glhFileList,ohCurFile,(LPSTR) &File) ) {
         if ( File.wFlags & FF_FONT ) {
            /*
             *  Only do the editing for TT fonts. Because the device fonts are
             *  in the Log.
             */
            if ( (File.wFileGroup == FT_TTFONTS)  && File.lpUserPtr ) {
               infParseField(File.lpUserPtr,2,szLHS,sizeof(szLHS));   // title (LHS).
               WritePrivateProfileString(szSect,szLHS,File.szDestFileName,"win.ini");
            }
            if (! FontLoaded(File.szDestFileName) )
               AddFontResource(File.szDestFileName);   // make font avaliable.
         }
      }
   } while ( ohCurFile = GLGetNextObject(glhFileList,ohCurFile));

   WriteProfileLog(lplog);     // Do .ini editing for the device fonts.

   wsLoadSz(IDS_SMALL,szSmall,sizeof(szSmall));

   while (lplog) {
      if (! (lstrcmpni(lplog->szKey,szSmall,lstrlen(szSmall))) )
         break;
      lplog = lplog->lpNext;
   }
   if ( lplog ) {
      WriteProfileString(szSect,lplog->szKey,NULL);            // Remove.
      WriteProfileString(szSect,lplog->szKey,lplog->szValue);  // Re-add to the end.
   }
   FreeProfileLog(lplog);    // Free up memory used for Log.
}
