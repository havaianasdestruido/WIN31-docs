/* Mike Colee
 * Copyright (C) Microsoft, 1989-1991
 * March 15, 1989
 *
 *  Modification History:
 *
 *  11/11/91 AviB  Added additional comments
 *
 *  5/07/91  vlads Added additional testing for bad TSRs detection
 *
 *  4/30/91  VLADS Changed first screen to the installation type dialog to
 *               incorporate different setup options ( QuickMin, QuickMax and
 *               FullInstall). Also put "Windows Running" check code into
 *               conditional directives brackets to ease debugging).
 *
 *  3/15/89  MC  This is mostly new code. Since I decided to have colors and
 *               popups.
 */

#include <sys\types.h>
#include <io.h>            /* For file I/O  */
#include <sys\stat.h>      /* For file I/O  */
#include <fcntl.h>         /* For file I/O  */
#include <dos.h>           /* For file I/O  */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>         /* for null def etc. */
#include "dsu_hdr.h"       /* standard header for DOS portion of setup */
#include "hw_asm_c.inc"
#include "sustring.h"
#include "dsuglbls.h"      /* all the global variable definitions */

BOOL gbTSRSearch = TRUE;
BOOL gbNeedDoubleBuffer = TRUE;
BOOL gbDontInstallHIMEM = FALSE;    // Boolean used to tell the Windows
                                    // half of Setup not to install Himem.
                                    // Set to TRUE by IsBadLimulator() if
                                    // there is no need for Himem (i.e., a 
                                    // non-MS limulator is present), and
                                    // used by fnBuildCmdLine().
int giQMax;                         // Is Qualitas EMM present?  What version?
char gszQMaxVxD[MAXPATHLEN];        // Fully qualified path name of the 
                                    // QMax VxD if the version running 
                                    // provides Windows support.

extern int  FindQMAX(char *);       // Is QMax present?
extern BOOL GetQEMMVersion(void);   // What version is QEMM?
extern BOOL IsOSWhoDosBox(void);    // Are we running inside an OS/2 DOS Box?
extern unsigned FAR PASCAL IsMsDos(void);          //OS check

/* Local Prototypes */
WORD       fnDoInstallation(PSYSINFTYPE,char *,PHOS);
void       DoHardwareDetection(void);
void       MakeIniFileCopy(char *, char *, char *);
unsigned   fnDetermine(PSYSINFTYPE, PHOS, BOOL);
void       DoSoftwareDetection(void);
WORD       fnEditDestPath(PHOS pAI, LPTEXTLINE TextWinAddress, char *szTmpPath,
                          char *szWinVerP, BOOL bIsZombie);
void       fnDrawTextAndFile(LPTEXTLINE,char **,COLORGROUP *,FILESPEC *,FILE *);
LPTEXTLINE SearchForDestPath(PHOS pAI, char *szDestPath,
                             char **ppszWinVersion, BOOL *pbIsZombie);
void       InitializeSetupInf(char *);
BOOL       IsBadLimulator(LPTEXTLINE *);

#ifdef JANUS
#include <install.h>
char far *pDosData = NULL;
#endif


/* Main(argc,argv)
 *
 * Main, get command line parameters. Initialize, check hardware, software
 *       environment.  Dispatch to setup work functions, start winsetup.
 *
 * ENTRY: command line args
 *
 * EXIT:  none.
 */
void main(argc, argv)
int  argc;
char *argv[];
{
   LPTEXTLINE lpErrScr;                        // Error Screen Text
   char       szWelcome[MAX_INF_LINE_LEN];     // Welcome message.
   char       szCWD[128];                      // Current Working Directory
   long       lVer;                            // Version: Major/Minor/Revision
   unsigned   uProcessor;                      // Processor Type 8086/286/386
   HOS        AI;                              // Auto-install info
   WORD       wInstallationType;               // Install Type:NEW/UPGR/ZOMBIE
   WORD       wTSRSearch;                      // Should we look for evil TSRs
   WORD       wRet;                            // Holds function return codes
   char       szProgramName[MAX_INF_LINE_LEN]; // Program to run 2nd half
   char       szCommandLine[MAX_INF_LINE_LEN]; // Parms for 2nd half
   char       szTmpSys[MAXPATHLEN];
   char       *sptr;

#ifdef DEBUG
   void InitWdeb386(LPSTR lpszModuleName,LPSTR lpszStartupString);
   InitWdeb386((LPSTR)"DOSSETUP",(LPSTR)"Setup operating happily under wdeb386");
#endif

   AI.uFlags = 0;       /* FULL install until we determine otherwise. */

   /* Get the processor type */
   uProcessor = fnGetProcessor();

   /* Error/Exit if it's an 8086. */
   if (uProcessor == 0x86)
   {
      fnWriteln(INVALID_PROCESSOR);
      exit(1);
   }

   if (IsMsDos() & 0x2000)
      AI.uFlags |= DAIF_OS_CHECK;

   giQMax = 1;          /* Assume no QMAX */
   *gszQMaxVxD = '\0';  /* QMax Vxd name = NULL, if not present */

#ifdef JANUS
	/* Check for resident MS-DOS Setup installation data. */

	if ( ((pDosData = DosInstallData()) != NULL) &&
		  (_fstrcmp(((INSTALL far *)pDosData)->szSignature, SIGNATURE) == 0) )
	{
		/* Set Install mode */

		if ( ((INSTALL far *)pDosData)->Method == METHOD_EXPRESS )
			gInstallMode = QUICK;
		else
		if ( ((INSTALL far *)pDosData)->Method == METHOD_CUSTOM )
			gInstallMode = FULL;
	}
	else
		pDosData = NULL;
#endif

   /* This function will determine what if any command line switches were set
    * and will set the global flags accordingly.  
    *
    * It also fills in the path variables (i.e., where run from) and
    * auto install file name if this is an auto install.
    */
   fnGrab_Arguments(argv, argc, &AI);

   /* Initialization code for begining setup.  This mostly consists of saving
    * video state (so we can return to it when we exit), painting the screen,
    * setting up int handlers (Ctrl-C, disk drive open) and initializing
    * the data structures that hold *.INF file info and copy file info.
    */
   fnInitialize();

   /* Set the processor level. */
   if (uProcessor >= 0x386)
      gbIs386 = TRUE;                  
   else
      gbIs386 = FALSE;

   /* Only Net admin setup can run in an OS/2 DOS Box. */
   if (IsOSWhoDosBox() && ! gbIsNetAdministrator)
      fnPaintErrorText(OS2Running, NULL, FATAL, ExitOpt, 0);

   /* We don't allow run setup in a Windows DOS Box. */
   if (fnIsWindowsRunning())
      fnPaintErrorText(WindowsRunning, NULL, FATAL, ExitOpt, 0);

   /* Initialize the Automated Install structure from the Winmatic.aif file.
    * This consists of copying the profile names from the AIF file into the
    * AI structure.  Flags are set for overrides as appropriate.
    */
   if (gInstallMode == AUTO)
      if ( !InitializeAI(&AI) )
      {
	      fnPaintErrorText(InvalidWinMatic,NULL,NON_FATAL,ExitOpt,EnterOpt,0);
         gInstallMode = FULL ;
      };

   /* Validate the SETUP.INF file format, and get the welcome message. */
   InitializeSetupInf(szWelcome);

   /* Now that setup.inf has been loaded we can verify that the information
    * in Winmatic.aif is valid (i.e., all profile names are valid).
    */
   if (AI.uFlags & DAIF_AUTO_INSTALL)
      ValidateAI(&AI);

   /* Let's do machine detection here since the Toshiba 1200XE, 1600, and
    * 5200 require special colors for edit fields and highlights.
    * Detection is done now since special colors are used in all modes of
    * operation. */
   ID.Machine = GetMachineID();

   if (gbIsNetAdministrator)
      /* This is not a normal setup, we are just copying files.  We will not
       * be returning from this call.
       */
      CopyFilesToNet(szWelcome);
   else
   {
      /* Continue normal setup.
       * Get switch values from the SETUP.INF file and set the appropriate
       * globals.  These switches (currently DOS Mouse support and Net
       * Install) are separate from the command line and AIF file switches.
       */
      fnGetInfSwitches();    

      /* We require DOS V3.10 or higher for Windows installation. */

      if ((_osmajor < 3 || (_osmajor == 3 && _osminor < 10)))
         fnPaintErrorText(VersionFailed, NULL, FATAL, ExitOpt, 0);

      /* Is 3.1 already installed in current subdirectory (i.e., where we are
       * being run from)?
       *    TRUE:  maintenance mode Setup
       *    FALSE: first-time Setup
       */
      DosCwd(szCWD);
      lVer = fnGetWinver(szCWD);

      if ((HIWORD(lVer) == DEB_VER_RETAIL) && (LOWORD(lVer) == WINDOWS_310))
      {
         /* In maintenance mode we detect only TSRs running in memory,
          * unless the user used special /T switch in command line.
          */
         wTSRSearch = gbTSRSearchFiles ? TSR_SEARCH_BAT | TSR_SEARCH_SYS | TSR_SEARCH_MEM :
                                         TSR_SEARCH_MEM;
         if (gbTSRSearch)
            DetectBadTSR(wTSRSearch);

/*
         if (AI.uFlags & DAIF_OS_MESSAGE)
            fnPaintErrorText(GetTSRErr, NULL, NON_FATAL, EnterOpt, 0);
 */

         fnMaintain();
         fnFinished();
      }
      else
      {
         /* Prepare to start Windows.
          *
          * This makes sure HIMEM exists.  If not, it execs HIMEM.EXE and
          * then runs setup again (with the gbWeAreBeingExeced switch).
          */
         PrepareForStdMode();

         /* Initialize globals used for QMAX handling. */
         giQMax = FindQMAX(gszQMaxVxD);

         if (IsBadLimulator(&lpErrScr))
            fnPaintErrorText(lpErrScr, NULL, NON_FATAL, ExitOpt, EnterOpt, 0);

         /* Detect invalid installed software such as bad TSRs or drivers. */
         if (gbTSRSearch)
            DetectBadTSR(TSR_SEARCH_BAT | TSR_SEARCH_SYS | TSR_SEARCH_MEM);

/*
         if (AI.uFlags & DAIF_OS_MESSAGE)
            fnPaintErrorText(GetTSRErr, NULL, NON_FATAL, EnterOpt, 0);
 */

         /* Perform file installation.  As a result of this call, the GI
          * (Global Info) structure will be filled in.  This consists of
          * config profiles, file names, and related info needed in the
          * following operations.
          */
         wInstallationType = fnDoInstallation(&GI, szWelcome, &AI);

         /* Set the environment to NEW_SETUP. */
         guUpgradeFlags |= NEW_SETUP;

         /* Do SYSTEM.INI processing. */
         if (! fnUpdateSysIni(guUpgradeFlags, &GI))
         {
            sptr=SERR_020;
            fnPaintErrorText(SysIniErr, &sptr, FATAL, ExitOpt, 0);
         }

         /* Perform final actions.  Used to deal with some special cases.
          * Currently this deals with LanMan 2.0 and shared permanent
          * swapfiles.
          */
         fnFinalActions(&AI);           

         /* Set up the source path to the WIN.COM pieces for
          * fnBuildWinCom().
          */
         if (bIsNetSetup)
            GLGetObject(glhPathList, gohDiskPath, szTmpSys);
         else
            GLGetObject(glhPathList, gohSetupSystemPath, szTmpSys);

         /* Build WIN.COM, combining the Startup Code, the Logo Display code,
          * and the LOGO itself.
          */
         wRet = fnBuildWinCom(GI.Display.szLogocode,GI.Display.szLogodata,
                              szTmpSys,gszTempWinCom);

         /* Possible problem building WIN.COM? */
         if (wRet)
         {
            if (DosExtError() == ERROR_ACCESSDENIED)
               fnPaintErrorText(WinComReadOnlyErr, NULL, FATAL, ExitOpt, 0);
            else
            {
               char *sptr = SERR_019;
               fnPaintErrorText(WinComErr, &sptr, FATAL, ExitOpt, 0);
            }
         }
         /* Build command line from scratch.  N.b., this must be done after
          * fnFinalActions() is called!  Otherwise, the gbClonedSpartPar
          * switch will not be added properly.
          */
         fnBuildCmdLine(szProgramName, szCommandLine);

         /* Installation complete.  Start Windows and winsetup, unless the
          * gbStartWin flag is false (command line switch).
          */
         if (gbStartWin)
            StartWindows(szProgramName, szCommandLine);
         else
            fnPaintErrorText(WindowsNotInstalled, NULL, FATAL, EnterOpt,
                             ExitOpt, 0);
      }
   }
}

/* fnDoInstallation
 *
 * Main entry point into windows installation code.
 *
 * ENTRY: Pointer to null-terminated "welcome" string. This string is read
 *        from setup.inf
 *
 * EXIT:  WORD - Installation type from fnEditDestPath().
 *
 */
WORD fnDoInstallation(PSYSINFTYPE pGI, char *pszWelcome, PHOS pAI)
{
   unsigned    iKey;                         // Key Typed by user
   WORD        wInstType;                    // Type of installation being
                                             // done.  Based on what's
                                             // currently in the destination
                                             // directory.
   LPTEXTLINE  TextWinAddress;               // Text Line used for prompting
                                             // for Windows destination.
   char        szTmpPath[MAXPATHLEN + 20];   // Used to hold path of old
                                             // Windows directory in case of
                                             // upgrade.
   char        szZombiePath[MAXPATHLEN + 20];// Used to hold 1st zombie path
                                             // only if user selected "DON'T
                                             // RESURRECT".
   char        *szWinVerP;                   // Path to WinVer of existing
                                             // Windows Installation.
   BOOL        bDisplayChoices;              // Do we display configuration?
   BOOL        bIsZombie;                    // Is the destination a zombie?
   BOOL        bDifferentDest;               // Is the new destination
                                             // different than the first
                                             // zombie found?

   /* Initialize first zombie path to none. */
   szZombiePath[0] = '\0';

   /* Look for old Windows installations. 
    * NB Function name is bit of a misnomer . */
   TextWinAddress = SearchForDestPath(pAI, szTmpPath, &szWinVerP, &bIsZombie);

   /* Did we find a zombie? */
   if (bIsZombie)
   {
      /* Let's check to see if the user wants to resurrect the zombie. */

      strupr(szTmpPath);
      strcpy(szZombiePath, szTmpPath);

      if (PromptForResurrection(szTmpPath))
         /* Restore the failed Setup state.  Set appropriate global flags.
          * Ignore return value.
          */
         GetSetupState();
      else
         /* Pretend this isn't a zombie. */
         bIsZombie = FALSE;
   }

   /* If this isn't an auto install or zombie resurrection, put up the
    * welcome screen.  Ask the user to choose Continue or Exit.
    */
#ifndef JANUS
   if (! (pAI->uFlags & DAIF_AUTO_INSTALL) && ! bIsZombie)
#else
	/* Skip these screens if the user's already seen them in Janus Dos Setup */
   if (! pDosData && ! (pAI->uFlags & DAIF_AUTO_INSTALL) && ! bIsZombie)
#endif
   {
      CLEARSCREEN(STDWINDOWCOLOR);
      fnDrawInfoText(Welcome, &pszWelcome, &StdColors);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR, EnterOpt, ExitOpt, HelpOpt,
                           NULL);

      fnFlushKeys();

      while ((iKey = fnMyGetc()) != ENTER)
      {
         if (iKey == F3)
            fnPaintErrorText(WindowsNotInstalled, NULL, NON_FATAL, ExitOpt,
                           EnterOpt, 0);
         else if (iKey == F1)
            fnHelp(WelcomeHelp, NULL);    /* Give 'em some help! */
      }

      /* If user has informed setup not to do detection, we must force
         Custom Install. */
      if ( !gbRunDiagnosisTests )
         gInstallMode = FULL;
      else
      {
         /* Else we ask user what kind of installation procedure he(she) prefers
          * (Express or Custom).
          *
          * NB: QUICK = Express, FULL = Custom
          */
         fnFlushKeys();

         CLEARSCREEN(STDWINDOWCOLOR);
         fnDrawStandardFooter(STDFOOTERTEXTCOLOR, ExpressOpt, CustomOpt,
                              HelpOpt, ExitOpt, NULL);

         fnDrawInfoText(Install_Type_Choice, &pszWelcome, &StdColors);

         iKey = fnMyGetc();

         while (TRUE)
         {
            if (iKey == ENTER)
            {
               gInstallMode = QUICK;
               break;
            }
            else if (toupper(iKey) == CustomChar)
            {
               gInstallMode = FULL;
               break;
            }
            else if (iKey == F3)
               fnPaintErrorText(WindowsNotInstalled, NULL, NON_FATAL, ExitOpt,
                              EnterOpt, 0);
            else if (iKey == F1)
               fnHelp(Whatever2, NULL);    /* Give 'em some help! */
            iKey = fnMyGetc();
         }
      }
   }

   CLRALLFOOTER(STDFOOTERCOLOR);

   /* Find out where to install.  Use intelligent default based on old
    * versions found, SETUP.INF suggestions, auto install, etc.
    */
   wInstType = fnEditDestPath(pAI, TextWinAddress, szTmpPath, szWinVerP,
                              bIsZombie);

   MakeIniFileCopy(szSetupPath, WININI, WININICOPY);
   MakeIniFileCopy(szSetupPath, SYSTEMINI, SYSTEMINICOPY);

   /* Check to see if the user uncovered a zombie, unless we have already
    * checked for this directory.
    */
   bDifferentDest = strcmpi(szSetupPath, szZombiePath);
   if (bDifferentDest)
      bIsZombie = DestIsZombie(szSetupPath);

   /* Check to see if the user wants to resurrect this zombie, unless we have
    * already asked about it.
    */
   if (bIsZombie && bDifferentDest)
   {
      strupr(szSetupPath);
      bIsZombie = PromptForResurrection(szSetupPath);
   }

   /* Tell the user what caused the zombie installation to fail.
    * Ignore the return value, which indicates the boot failure type.
    */
   if (bIsZombie)
      ExplainZombie(szSetupPath);

   CLRALLFOOTER(STDFOOTERCOLOR);

   /* Determine the hardware/software configuration. */

   DoHardwareDetection();

   /* Decide whether or not to offer the device choice screen. */

   if (bIsZombie)
      bDisplayChoices = TRUE;
   else if ((gInstallMode == QUICK) ||
            (! (pAI->uFlags & DAIF_DISPLAY_SYSINFO) && gInstallMode == AUTO))
      bDisplayChoices = FALSE;
   else
      bDisplayChoices = TRUE;

   /* Get system information.  This means filling in GI with all the 
    * appropriate file names, profiles, and setting flags.  If appropriate,
    * give the user the opportunity to change config.
    *
    * The return code (guUpgradeFlags) tells us which pieces are new.
    */
   guUpgradeFlags = fnDetermine(pGI, pAI, bDisplayChoices);

   CLEARSCREEN(STDWINDOWCOLOR);

   /* Special case handling based on upgrading old versions and/or zombies */
   switch (wInstType)
   {
      case UPD3X:
         if (! (gbIsUpgrade = fnUpdate3x(szSetupPath)))
            fnPaintErrorText(UpgradeFailed, NULL, FATAL, ExitOpt, 0);
         break;

      case NEWINST:

         /* For some machines we can not allow first time install ,
          * only upgrade, example : Safari AT&T where we don't ship
          * all necessary drivers
          * N.b. May be generalized later
          */

          if ( ID.Machine == ATT_NSX_20_SAFARI )
            fnPaintErrorText(NoCleanInstall, NULL, FATAL, ExitOpt, 0);

      default:
         break;
   }

   /* Copy the needed system files.  If we are upgrading 3.x version
    * we preserve bit flags which were set before.  If we are installing
    * new Win or upgrading 2.x we copy all drivers.
    *
    * AB: Is this coment still true ?
    */

   /* If we are going 3.0 -> 3.1 Mark all parts of config as new so that
    * in the case of an upgrade, we will copy over new versions of the
    * files, even if the names have not changed.
    */
   if ( !gbWin3to31 )
      guUpgradeFlags |= NEW_ALL;

   /* If we are doing an AUTO-INSTALL, copy over the AIF file so it can
    * be used later.
    */
   if (pAI->uFlags & DAIF_AUTO_INSTALL)
      CopyWinmaticAif(pAI);

   /* Paint separator line between status and footer area */
//   PutAxAyCh(STATUSX,24,SepChar,ISABLACKONWHITE);

   /* Set the NEW_SETUP flag so that the base Windows files (config
    * independent files like DOSX, etc.) get copied over.
    */
   guUpgradeFlags |= NEW_SETUP;

   /* Copy all the necessary files, based on the info in GI.
    *
    * Copy files can change upgrade flags if it decided to translate
    * names in preserved driver .
    */
   fnCopyFiles(pGI, &guUpgradeFlags);

   return(wInstType);
}

void MakeIniFileCopy(char *pszPath, char *pszFile, char *pszBak)
{
   char  szSrc[MAXPATHLEN];
   char  szDest[MAXPATHLEN];

   strcpy(szSrc, pszPath);
   catpath(szSrc, pszFile);

   if ( FindAnyFile(szSrc) )
   {
      strcpy(szDest, pszPath);
      catpath(szDest, pszBak);
      if ( FindAnyFile(szDest) )
      {
         DosSetFileNormal(szDest);
         DosDelete(szDest);
      }
      PrivateDosCopy(szSrc, szDest, TRUE);
   }
}

/* void DoHardwareDetection(void);
 *
 * Perform the hardware detection tests, and fill in the ID structure
 * with the results.
 *
 * ENTRY: none
 *
 * EXIT:  Global hardware information structure, ID, filled in with system
 *        hardware information.
 *
 */
void DoHardwareDetection(void)
{
   /* Some times detection causes havoc so we do not do it if
    * the user has run setup with the /I switch.
    */

   if ( gbRunDiagnosisTests ) {          /* Detect hardware. */

      CLEARSCREEN(STDWINDOWCOLOR);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR,szPleaseWait,NULL);
      fnDrawInfoText(WaitForDetect,NULL,&StdColors);

      ID.Machine  = GetMachineID();
      ID.Display  = GetDisplayID();
      ID.Keybrd   = GetKeybID();
      ID.Mouse    = GetMouseID();
      if ((ID.Mouse == NO_MOUSE) && (ID.Machine == HP_PC) && IsHP_EX_Bios())
         ID.Mouse = HP_MOUSE;
      ID.Net      = GetNetID(&ID.NetVer);
      // GetHardDiskType() contains 386-specific instructions, and may hang
      // the machine.  This info is used for SMARTDRV
      if ( gbIs386 )
      {
         /* bNeedDoubleBuffer will be set to FALSE by GetHardDiskType
            if deemed appropriate. */
         gbNeedDoubleBuffer = TRUE;
         ID.HardDisk = GetHardDiskType(&gbNeedDoubleBuffer);
      }
      else
         ID.HardDisk = HD_OTHER;
   }
}

/* LPTEXTLINE SearchForDestPath(PHOS pAI, char *szDestPath,
 *                              char **ppszWinVersion);
 *
 * Searches for old Windows installations.
 *
 * Arguments:  pAI               - Pointer to automated installation
 *                                 information structure.
 *             szDestPath        - Buffer to be filled in with upgrade path
 *                                 or zombie path.  Filled in with '\0' if no
 *                                 previous Windows installations are found.
 *             ppszWinVersion    - Pointer to pointer to be filled in with
 *                                 address of existing Windows installation
 *                                 version string.
 *             pbIsZombie        - Pointer to BOOL to be filled in with
 *                                 whether or not the destination path found
 *                                 is a zombie.
 *
 * Returns:    LPTEXTLINE        - Prompt screen to use when prompting for
 *                                 destination path (based upon type of
 *                                 previous Windows installation found).  If
 *                                 no previous Windows installations are
 *                                 found, holds GetInstallationPath.
 */
LPTEXTLINE SearchForDestPath(PHOS pAI, char *szDestPath,
                             char **ppszWinVersion, BOOL *pbIsZombie)
{
   LPTEXTLINE lptlPromptScreen;
   long lAmount, lmax;
   unsigned nDisks, Disks[28];
   unsigned i, imax;
   int choice = 0;
   int nFoundType;

   /* Initialize coexisting Win 3 directory to none. */
   *(pAI->szCoexistingWin3Dir) = '\0';

   /* Initialize living dead flag to NOT. */
   *pbIsZombie = FALSE;

   /* Does old Windows version exist anywhere on this machine? */

   if (pAI->uFlags & DAIF_WINDIR_SPECIFIED)
   {
      strcpy(szDestPath, pAI->szDestDir);
      lptlPromptScreen = GetInstallationPath;
      *ppszWinVersion = NULL;
   }
   else
   {
      CLEARSCREEN(STDWINDOWCOLOR);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR, szPleaseWait, NULL);
      fnDrawInfoText(WaitForSearch, NULL, &StdColors);

      if (nFoundType = fnSearchForOldWin3(szDestPath))
      {
         if (nFoundType == ZOMBIE)
            /* Ha ha ha, oh boy, we've got a dead one here. */
            *pbIsZombie = TRUE;

         /* Upgrade 3.x prompt. */
         lptlPromptScreen = UpdInstallationPath;
         *ppszWinVersion = WINVER3;

         /* Keep track of the first old Windows 3.x installation found. */
         strcpy(pAI->szCoexistingWin3Dir, szDestPath);
      }
      else
      {

        // No Win 2.X upgrades anymore ! Yea !   MC 11/25/91

#if 0
         // Tell Int24h handler we're searching path.
         gbPathSearch = TRUE;
         // Look for Win 2.x.
         _searchenv(OLDWIN, "PATH", szDestPath);
         // Tell Int24h handler we're done.
         gbPathSearch = FALSE;

         /* Did we find an old Win 2.x installation? */

         if (szDestPath[0])
         {
            /* Yes.  Let's try to upgrade it. */

            fnTruncFN(szDestPath);
            lptlPromptScreen = UpdInstallationPath;
            *ppszWinVersion = WINVER2;
         }
         else
         {
#endif
         /* No.  Look for a reasonable destination path. */

         infGetProfileString(NULL, DATA, DEFAULTDIR, szDestPath, MAXPATHLEN);
         lptlPromptScreen = GetInstallationPath;
         *ppszWinVersion = NULL;

         /* For express install we have to check if default drive
          * has enough room for maximum install, or if not find
          * local drive with maximum capacity.
          */

         if (gInstallMode == QUICK)
         {
            if (! fnCheckFreeSpace(szDestPath, NEWINST, FALSE))
            {
               nDisks = GetFixedDisks(Disks);
               for (i = 0, lmax = 0L, imax = 0; i < nDisks; i++)
               {
                  /* We don't know yet if we have to check RAM drives. */
                  /* if (IsRamDrive(Disks[i] + 1))
                   *    continue;
                   */

                  lAmount = DosDiskFreeSpace(Disks[i] + 1);

                  if (lAmount > lmax)
                  {
                     lmax = lAmount;
                     imax = i;
                  }
               }

               *szDestPath = (char)(Disks[imax] + 'A');
            }
         }
         else if (IsRamDrive(toupper(szDestPath[0]) - 'A'))
            /* For custom setup we have to see if default directory is
             * not on RAM drive. It can happen for diskless workstation
             * with huge RAM drive. If so, we just leave a blank default
             * destination path.
             */
            *szDestPath = '\0';
      }
   }

   /* Update the global handle to the Setup and System paths. */

   GLUpdateObject(glhPathList, gohSetupPath, szDestPath);
   choice = strlen(szDestPath);
   catpath(szDestPath, GPSZSYS);
   GLUpdateObject(glhPathList, gohSetupSystemPath, szDestPath);
   szDestPath[choice] = '\0';

   return(lptlPromptScreen);
}

/* BOOL DestLanguageDifferent(char * szWinDir)
 *
 *  Function returns TRUE iff their is a Windows installation in the given
 *  directory which is in a different language.
 */
BOOL DestLanguageDifferent(char * szWinDir)
{
    int i;
    char szPath[128];
    char szMyLang[128];
    char szTheirLang[128];
    PINF pinfOldSetupInf;
    static struct _language_translations
      {
        char * szOld;
        char * szNew;
      } TransLang[] = {
        { "usa", "enu" },
        { "dut", "nld" },
        { "frn", "fra" },
        { "fcf", "frc" },
        { "ger", "deu" },
        { "ice", "isl" },
        { "itn", "ita" },
        { "por", "ptg" },
        { "spa", "esp" },
        { "swe", "sve" },
        { NULL, NULL } };

    infGetProfileString(NULL,"data","deflang",szMyLang,sizeof(szMyLang));

    strcpy(szPath,szWinDir);
    catpath(szPath,"system\\setup.inf");

    pinfOldSetupInf = infOpen(szPath);
    if (!pinfOldSetupInf)
        return FALSE;
    if (pinfOldSetupInf == (PINF)-1)
        return FALSE;

    infGetProfileString(pinfOldSetupInf,"data","deflang",
                        szTheirLang,sizeof(szTheirLang));

    infClose(pinfOldSetupInf);

    for (i = 0; TransLang[i].szOld; i++)
      {
        if (!strcmpi(TransLang[i].szOld,szTheirLang))
          {
            strcpy(szTheirLang,TransLang[i].szNew);
            break;
          }
      }

    return gbDiffLang = (strcmpi(szTheirLang,szMyLang) != 0);
}

/* WORD fnEditDestPath(PHOS pAI, LPTEXTLINE TextWinAddress, char *szTmpPath,
 *                     char *szWinVerP, BOOL bIsZombie);
 *
 * Function will check for old windows version of the users path. If one is
 * is found an upgrade will be suggested. Otherwise the default installation
 * path from setup.inf will be used. User is allowed to edit the path
 * regardless of upgrade or new install.
 *
 * ENTRY: 
 *
 * EXIT: WORD - Returns a word value indicating one of three setup conditions:
 *
 *              NEWINST
 *              UPD3X
 */
WORD fnEditDestPath(PHOS pAI, LPTEXTLINE TextWinAddress, char *szTmpPath,
                    char *szWinVerP, BOOL bIsZombie)
{
   /* TextWinAddress is used to hold the address of the info screen that will
      be painted. The info screen that is to be painted is dependent upon
      whether or not were updating an old version of windows or installing
      win3 from scratch. */

   char *pszSlash, *psz;
   BOOL bDestOK = FALSE;
   long lVer;
   BOOL bFirstTimePath = TRUE;
   WORD wRetVal = NEWINST;

   // Allow user to edit the installation path.

   while (! bDestOK)
   {
      if (bIsZombie && ! bFirstTimePath && ! PromptForResurrection(szTmpPath))
         /* The user changed their puny mind - pretend this isn't a
          * zombie.
          */
         bIsZombie = FALSE;

      /* IN CASE OF QUICK INSTALL we check following conditions:
         previous versions of WINDOWS are found on the hard drive.
         First time user is not asked if condition is not met.
         Don't bring up first time, if Auto Install.
         Editing a zombie destination is also not permitted.
      */
      if (! bIsZombie &&
          (! bFirstTimePath || (szWinVerP != NULL) || (gInstallMode == FULL)))
      {
         CLEARSCREEN(STDWINDOWCOLOR);
         fnDrawInfoText(TextWinAddress, &szWinVerP, &StdColors);
         fnDrawStandardFooter(STDFOOTERTEXTCOLOR, EnterOpt, HelpOpt, ExitOpt,
                              NULL);
         fnEditor(TextWinAddress, PathHelp, szTmpPath, NO_ESC_OPT, TRUE, TRUE);
         CLRSTDFOOTER(STDFOOTERCOLOR);
      }

      bFirstTimePath = FALSE;

      if (! strcmpi(szSetupPath, szTmpPath))
      {
         if (bIsZombie)
            /* Can't resurrect in place.  This is fatal. */
            fnPaintErrorText(InvalidResurrection, NULL, FATAL, ExitOpt, 0);
         else
            /* Don't allow setup to source.  This is non-fatal. */
            fnPaintErrorText(InvalidDest, NULL, NON_FATAL, EnterOpt, ExitOpt, 0);
      }
      else
      {
         if (bIsNetSetup)
            /* Create Windows directory for network setup. */
            bDestOK = ChkValidDir(szTmpPath);
         else
         {
            /* Create Windows and System directory for non-network setup. */
            catpath(szTmpPath, GPSZSYS);

            /* ChkValidDir might insert a backslash if szTmpPath was not
               entered as a fully qualified path i.e. C:WINDOWS. */
            bDestOK = ChkValidDir(szTmpPath);

            /* All we want to do here is remove the \system which will have
               been tacked on to the end of szTmpPath. */
            pszSlash = psz = szTmpPath;

            while ( *psz )
            {
               if ( *psz == '\\' )
               {
                  if ( pszSlash == szTmpPath )
                     pszSlash = psz+1;
                  else
                     pszSlash = psz;
               }
               psz = OFFSET(AnsiNext(psz));
            }
            *pszSlash = '\0';
         }

         if (bDestOK)
         {
            /* Validate destination directory. */
            catpath(szTmpPath, OLDWIN);

            if (FindAnyFile(szTmpPath))
            {
               // win200.bin on entered path?
               fnTruncFN(szTmpPath);
               fnPaintErrorText(No2xUpgrade, NULL, NON_FATAL, EnterOpt, ExitOpt, 0);
               bDestOK = FALSE;
            }
            else
            {
               fnTruncFN(szTmpPath);
               catpath(szTmpPath, gszWinCom);

               if (FindAnyFile(szTmpPath))
               {
                  fnTruncFN(szTmpPath);

                  /* Check for old Win 3.x installation. */
                  lVer = fnGetWinver(szTmpPath);

                  if ((HIWORD(lVer) != DEB_VER_DEMO &&
                       LOWORD(lVer) >= WINDOWS_300) ||
                      (lVer == 0))
                  {
                     if (! fnIsPCWorldDemo(szTmpPath))
                     {
                        if (DestLanguageDifferent(szTmpPath))
                        {
                           if (bDestOK = fnExplainProcedure(DiffLanguage,NULL,pAI))
                              goto IsAnUpdate;
                        }
                        else
                        {
                           if (bDestOK = fnExplainProcedure(OldWinDest, OldWinHelp, pAI))
                           {
IsAnUpdate:
                              if (bDestOK = fnCheckFreeSpace(szTmpPath, UPD3X, TRUE))
                              {
                                 wRetVal = UPD3X;
                                 gbWin3to31 = TRUE;
                                 gbWinCurrentVerUpdate = ( LOWORD(lVer) == WINDOWS_310);

                              }
                           }
                        }
                     }
                  }
               }
               else
               {
                  fnTruncFN(szTmpPath);
                  bDestOK = fnCheckFreeSpace(szTmpPath, NEWINST, TRUE);
               }
            }
         }
      }
   }

   // Store the destination path.
   strcpy(szSetupPath, szTmpPath);

   // Are upgrading the old Windows 3.x installation?
   if (! strcmpi(pAI->szCoexistingWin3Dir, szTmpPath))
      // Yes.  So there is no other recognized Windows 3.x installation
      // coexisting with the Windows 3.1 installation in progress.  Blank
      // out szCoexistingWin3Dir since we are upgrading over it.
      *(pAI->szCoexistingWin3Dir) = '\0';

   PATH2OBJECT(gohSetupPath, szSetupPath);
   strcpy(szTmpPath, szSetupPath);
   catpath(szTmpPath, GPSZSYS);
   PATH2OBJECT(gohSetupSystemPath, szTmpPath);

   return(wRetVal);
}

extern TEXTLINE CGAFreshInstall[];
extern TEXTLINE CGAFreshQuick[];
void fnCGAWarning(void)
{
   if (!gbWin3to31)
      {
      if (gInstallMode == QUICK)
         fnPaintErrorText(CGAFreshQuick, NULL, FATAL, ExitOpt, 0);
      else
         fnPaintErrorText(CGAFreshInstall, NULL, NON_FATAL, EnterOpt, ExitOpt, 0);
      }
   return;
}


/* fnDetermine
 *
 * Hardware detection. fill in GI global information structure.
 *
 * ENTRY: pGI - Pointer to the global information structure.
 *
 * EXIT:  uFlags - Flag word indicating what if any drivers have been changed.
 *                 we need this information for OEM driver installs to avoid
 *                 trying to copy the files twice.
 *
 */
unsigned fnDetermine(PSYSINFTYPE pGI, PHOS pAI, BOOL bDisplayChoices)
{
   int i;
   int choice = -1;
   unsigned char* szSysDesc[FT_NUM_DESC_STRS + 1];
   unsigned uRetVal;
   unsigned uFlags = 0;

   /* We no longer support CGA: warn user and exit if quick install */
   if ( (ID.Display == IBMCGA) || (ID.Display == HPMULTIMODE) ) 
      fnCGAWarning();

   /* If display type not supported under win386, tell user, setup win286 */

   if ((ID.Display > WIN286_ONLY) && gbIs386 )
   {
      fnPaintErrorText(Win286Only, NULL, NON_FATAL, EnterOpt, ExitOpt, 0);
      gbIs386 = FALSE;
   }

   /* Now parse setup.inf for needed information. ie. description strings,
      filenames and locations, fonts, ect.
      In order to preserve existing drivers we now get as return from
      this function set of bit flags showing which
   */

   uFlags = fnFillInfStruct(pGI, pAI);

   /* Before parsing and displaying user dialog check installation type.
      If it is not FULL and it is not an Automated Install
      situation where the user wants the Sysinfo screen displayed
      return immediately.
      */

/*
   if ((gInstallMode == QUICK) ||
       (!(pAI->uFlags & DAIF_DISPLAY_SYSINFO) && gInstallMode == AUTO ))
      return uFlags;
*/

   if (! bDisplayChoices)
      return uFlags;

   /* First initialize and allocate space for eight description strings */

   for (i = 0; i <= FT_NUM_DESC_STRS; i++)
      szSysDesc[i] = fnStralloc(MAX_INF_LINE_LEN);

   // Transfer the description strings that live in GI to an array of char*'s

   //
   // This portion of the code is only executed for first time install
   // For political reasons we only display a generic machine name
   // We do not display the string contained in GI, which contains
   // a string other than the generic name (if one of the machines
   // which is not windows compatible is detected).
   //
   strcpy(szSysDesc[FT_MACHINE_DESC_POS], GPSZ_GENERIC_MACHINE);
   strcpy(szSysDesc[FT_DISP_DESC_POS], pGI->Display.Drv.szDesc);
   strcpy(szSysDesc[FT_MOUSE_DESC_POS], pGI->Mouse.Drv.szDesc);
   strcpy(szSysDesc[FT_KEYB_DESC_POS], pGI->Keyboard.szDrvdesc);
   strcpy(szSysDesc[FT_LANG_DESC_POS], pGI->Language.LangDLL.szDesc);
   strcpy(szSysDesc[FT_NET_DESC_POS], pGI->Network.Drv.szDesc);
   strcpy(szSysDesc[FT_KEYBDLL_DESC_POS], pGI->Keyboard.Dll.szDesc);
   strcpy(szSysDesc[FT_OK_DESC_POS], szListMatches);

   szSysDesc[FT_NUM_DESC_STRS] = NULL;   /* Tie off the list of strings. */

   /* Display system information until user is satisfied! */

   while (choice != FT_OK)
   {
      CLEARSCREEN(STDWINDOWCOLOR);
      choice = fnChooseOption(SystemInformation, NULL, SystemInfHelp,
                              szSysDesc, NULL);
      CLRSTDFOOTER(STDFOOTERCOLOR);
      switch (choice)
      {
         case F3:
            fnPaintErrorText(WindowsNotInstalled, NULL, NON_FATAL, ExitOpt,
                             EnterOpt, 0);
            break;

         case FT_MACHINE_POS:
            uRetVal = fnChooseAltMachine(pGI, OEM_CHOICE);
            if (uRetVal & NEW_MACHINE)
               strcpy(szSysDesc[FT_MACHINE_DESC_POS], pGI->Machine.Sysdrv.szDesc);
            //
            // because of detection override possibility, we need
            // to update display, keyboard and mouse description
            // strings as well as machine description string
            //
            if (uRetVal & NEW_DISP)
               strcpy(szSysDesc[FT_DISP_DESC_POS], pGI->Display.Drv.szDesc);
            if (uRetVal & NEW_MOUSE)
               strcpy(szSysDesc[FT_MOUSE_DESC_POS], pGI->Mouse.Drv.szDesc);
            if (uRetVal & NEW_KEYB)
               strcpy(szSysDesc[FT_KEYB_DESC_POS], pGI->Keyboard.szDrvdesc);

            /* Now we need to update flags which we will return back. */
            uFlags |= (uRetVal + NEW_MACHINE);

            break;

         case FT_DISP_POS:
            uFlags |= fnChooseAltDevice(pGI, Display_choice, Device_Choice,
                                        DeviceHelp, NEW_DISP, GPSZDISPLAY_SECT,
                                        OEM_CHOICE);
            strcpy(szSysDesc[FT_DISP_DESC_POS], pGI->Display.Drv.szDesc);
            break;

         case FT_MOUSE_POS:
            uFlags |= fnChooseAltDevice(pGI, Mouse_choice, Device_Choice,
                                        FT_Mouse_Help, NEW_MOUSE, MOUSE_SECT,
                                        OEM_CHOICE);
            strcpy(szSysDesc[FT_MOUSE_DESC_POS], pGI->Mouse.Drv.szDesc);
            break;

         case FT_KEYB_POS:
            uFlags |= fnChooseAltDevice(pGI, Keyb_choice, Device_Choice,
                                        DeviceHelp, NEW_KEYB, GPSZKEYTYPE_SECT,
                                        OEM_CHOICE);
            strcpy(szSysDesc[FT_KEYB_DESC_POS], pGI->Keyboard.szDrvdesc);
            break;

         case FT_LANG_POS:
            uFlags |= fnChooseAltDevice(pGI, Lang_choice, Device_Choice,
                                        DeviceHelp, NEW_LANG, LANGUAGE_SECT,
                                        OEM_CHOICE);
            strcpy(szSysDesc[FT_LANG_DESC_POS], pGI->Language.LangDLL.szDesc);
            break;

         case FT_NET_POS:
            uFlags |= fnChooseAltDevice(pGI, Net_choice, Net_Computer_Choice,
                                        Net_Computer_Help, NEW_NET,
                                        NETWORK_SECT, OEM_CHOICE);
            strcpy(szSysDesc[FT_NET_DESC_POS], pGI->Network.Drv.szDesc);
            break;

         case FT_KEYBDLL_POS:
            uFlags |= fnChooseAltDevice(pGI, Dll_choice, Device_Choice,
                                        DeviceHelp, NEW_DLL,
                                        GPSZKEYBOARD_TABLES_SECT, OEM_CHOICE);
            strcpy(szSysDesc[FT_KEYBDLL_DESC_POS], pGI->Keyboard.Dll.szDesc);
            break;
      }
   }
   // Lastly, free memory.

   for (i = 0; i <= FT_NUM_DESC_STRS ; i++)
      free(szSysDesc[i]);        /* Free temporarily allocated memory. */

   return uFlags;
}


/*
 * InitializeSetupInf
 * ------------------
 *
 * Open setup.inf
 * Validate setup.inf
 * Initialize list of inf objects
 * Read global strings from setup.inf
 *
 */

void InitializeSetupInf(char *szWelcome)
{

   /* must be able to read setup.inf ! */

   gPinf = infOpen(szInfFile);

   if ( gPinf == (PINF)-1 )
   {
      char *sptr=SERR_001;
      fnPaintErrorText(InfOpenFailure,&sptr,FATAL,ExitOpt,0);
   }

   else if (! gPinf )
        {
           char *sptr=SERR_002;
           fnPaintErrorText(InfLoadFailure,&sptr,FATAL,ExitOpt,0);   
        }
   infSetDefault(gPinf);

   /* Validate setup.inf version information. */

   infLookup("data.version",szWelcome,MAX_INF_LINE_LEN);
   if ( strcmpi(szWelcome,INF_VERSION))
      fnPaintErrorText(CorruptInfVer,NULL,NON_FATAL,ExitOpt,EnterOpt,0);

   /* Initialize list of .inf objects                        */

   AssertE(gohSetupInf = InitializeInfList(gohDiskPath));

   /* Read SETUP.INF for pieces of information. First I need
    * get names of old Win3.0 disks for translation layer. Then we need
    * to know what were setting up for and if we require a 386
    * machine or not. I set the global gbIs386 flag here. User 
    * should have 386 based machine for Win/386. also get welcome msg.
    */

   strcpy(gszTranslationSection, TRANSLATE_SECTION);

   /* Read SETUP.INF for welcome string.                    */

   if (!infGetProfileString(NULL,DATA,WELCOME,szWelcome,MAX_INF_LINE_LEN))
   {
      char *sptr=SERR_010;
      fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
   }

   return;
}


/***************************************************************************

IsBadLimulator
--------------

DESCRIPTION:

   This procedure will determine if the versions of Qualitas' 386MAX or QEMM
   limulators are suitable for running enhanced mode Windows.  If not a
   warning will be displayed telling the user to update his limulator.

   If this function returns FALSE plpErrScr is undefined.  This is OK.

   This procedure will also set the gbDontInstallHimem flag if either
   QEMM or QMAX is running.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/1/91     Created

***************************************************************************/
BOOL IsBadLimulator(LPTEXTLINE *plpErrScr)
{
   unsigned uLimVer;

   uLimVer = GetQEMMVersion();

   /* If QEMM is running we will not install HIMEM. */
   if (uLimVer > 0)
      gbDontInstallHIMEM = TRUE;

   if (uLimVer > 0 && uLimVer < 0x510)
   {
      *plpErrScr = OldQEMMWarning;
      return TRUE;
   }

   /* If 386MAX or BLUEMAX is running we will not install HIMEM. */
   if (giQMax == 0 || giQMax < -1)
      gbDontInstallHIMEM = TRUE;

   if (giQMax == -2)
   {
      *plpErrScr = OldQMAXWarning;
      return TRUE;
   }
   return FALSE;
}

#ifdef DEBUG

/* void InitWdeb386(LPSTR lpszModuleName,LPSTR lpszStartupString);
 *
 * This code tells wdeb386 where our DS and CS is so that
 * symbols will match up with the code correctly.
 *
 */
void InitWdeb386(LPSTR lpszModuleName, LPSTR lpszStartupString)
{
_asm{
    mov  ah,43h               ; First, determine if debugger is present.
    int  68h
    cmp  ax,0F386h
    jne  no_wdeb386
    ;
    ; Ok, now we know the debugger is present.
    ;
    ; First, identify code segment.
    ;
    mov  ax,5010h             ; Tell wdeb386 about this code segment.
    mov  cx,cs                ; Give wdeb386 the code segment for this segment.
    mov  bx,2                 ; Tell wdeb386 that this is logical .exe segment 1. (dsuexec is 0).
    int  68h
    ;
    ; Now identify data segment.
    ;
    mov  ax,5011h             ; Tell wdeb386 about our data segment.
    mov  cx,ds                ; Give wdeb386 the data segment.
    mov  bx,0                 ; Tell wdeb386 that this is logical data 0.
    les  di,lpszModuleName    ; Tell wdeb386 what our module name is.
    int  68h
    ;
    ; Lastly we'll spew out a string to the debug terminal.
    ;
    mov  ah,52h
    les  di,lpszStartupString ; Tell wdeb386 what our module name is.
    int  68h

no_wdeb386:
    }
}

#endif


#ifdef JANUS

/***************************************************************************
 * char far * DosInstallData(void);
 *
 * Use our reserved Int2Fh function (INT2F_INSTALL_DATA) to get a pointer
 * to resident data structures.  Will return NULL if the function is not
 * being serviced (i.e. no one has previously hooked Int2Fh to service this
 * function).
 * 
 *
 * ENTRY: void
 * EXIT : Address of resident data structures,
 *			 else NULL
 *
 * HISTORY: M200: Created.
 *
 ***************************************************************************/

char far * DosInstallData( void )
{
	union REGS inregs, outregs;
	struct SREGS segregs;
	int i;
	char far *pData = NULL;

	inregs.x.ax = INT2F_INSTALL_DATA;

	segread( &segregs );

	i = int86x( INT2F, &inregs, &outregs, &segregs );

	if( outregs.x.ax == 0xFFFF && ((outregs.x.bx | segregs.es) != 0))
	{
		FP_SEG(pData) = segregs.es;
		FP_OFF(pData) = outregs.x.bx;
	}

	return( pData );
}

#endif

