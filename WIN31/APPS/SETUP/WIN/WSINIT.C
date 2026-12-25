/***************************************************************************

MODULE: wsinit.c - Initialization module for setup

   First time mode window orginazation:

   hwndWS (wash background)   POPUP NULL parent

   Copyright (C) Microsoft, 1991


HISTORY:

   Modified by:      Date:       Comment:

   TL                1/1/88      Created


***************************************************************************/

#include "winenv.h"
#include "sulib.h"
#include "sbutton.h"
#include "ws.h"
#include "sbutton.h"
#include "pro.h"
#include "rtf.h"
#include "frogman.h"

#ifdef WINBALL
#include "wbncd.h"
#endif

/* Most of the GLOBALS are declared here */
char  szNull[]   = "";
char  szHelp[]   = "#help";
char  szExit[]   = "#exit";
char  szHimemSwitch[80] = "";
char  szSystem[MAXSTR];      // = "0:system";
char  *gpszSYSTEM = "system";
char  szMouseStr[20] = "";
char  gszExeFile[MAXPATHLEN + MAX_FILE_SPEC] = "";
char  gszAIUserName[MAX_NAME_LENGTH] = "";
char  gszAIOrgName[MAX_NAME_LENGTH] = "";

/*  I hate to leave these in but I really don't feel like changing the
 *  50 to 100 places in the code where they are used so they will remain.
 */
char  szSetupPath[MAXPATHLEN];
char  szDiskPath[MAXPATHLEN];

BOOL  bIs386;
BOOL  fShell = FALSE;
BOOL  bUpdateOldWindows = FALSE;
BOOL  bBuildGroups = FALSE;
BOOL  gbDontInstallHimem = FALSE;
BOOL  gbForceHimemInstall = FALSE;
BOOL  gbUpdateEMM386 = TRUE;
BOOL  gbExitToDos;
BOOL  gbDoConfigMods;
BOOL  gbWin3to31 = FALSE;           // Windows 3.0 to 3.1 upgrade flag.
BOOL  gbWin31to31 = FALSE;          // Windows 3.1 to 3.1 upgrade flag.
BOOL  gbClonedSpartPar = FALSE;     // sharing SPART.PAR flag
BOOL  gbFastDiskInstalled = FALSE;  // FastDisk installed?
BYTE  gInstallMode = FULL;          // ( 1 - Quick, 2 - Full, 3 - Auto)
long glPassedOptions = -1L;
HANDLE ghPrintersToInstall = 0;
WORD  gwAutoInstallFlag = 0x0000;

// These are the global handles that are managed by new object
// manager in common. glist.c ginf.c ginstal.c

//LHANDLE glhPathList;  Declared in ..\common\glist.c
//LHANDLE glhFileList;  Declared in ..\common\glist.c

LHANDLE glhDescriptionList;
OHANDLE gohSrc;
OHANDLE gohDstRoot;
OHANDLE gohDstSystem;

// Global windows handles.

HWND  hwndWS = NULL;
HWND  hwndDlg = NULL;

BOOL     fMono;
HANDLE   hInstWS;
int      dyChar;
int      dxChar;
BOOL     fFirstTime;
BOOL PRIVATE bStartedFromSetup = FALSE;
long strtol(char *, char **, int);  // That is CRT function

/* PRIVATE definitions */

BOOL PRIVATE LoadSetupInf(void);
int  PRIVATE wsParseCmd (LPCSTR, DWORD*);
HWND PRIVATE MakeAButton(HWND, PSTR, WORD, int *);
void PRIVATE MakeValidDir(PSTR);
BOOL PRIVATE IsTryingUpgFromWin(HANDLE);

#define FP_OFF(lp)   LOWORD((DWORD)(lp))
#define FP_SEG(lp)   HIWORD((DWORD)(lp))

#define HELP_DY (5 * dyChar + GetSystemMetrics(SM_CYCAPTION))

// international may want to make BUTTON_DX wider to fit the longer help
// and exit buttons
#define BUTTON_DX (BUTTON_DLG_SIZE * LOWORD(GetDialogBaseUnits()) / 3)
// This macro is way screwed up because if we do a:
// #define BUTTON_DY (BUTTON_DLG_SIZE * HIWORD(GetDialogBaseUnits()) / 10)
// we get an internal compiler error C1001 - stupid cl.
#define BUTTON_DY ((WORD)(BUTTON_DLG_SIZE * (DWORD)HIWORD(GetDialogBaseUnits()) / 10))

/***************************************************************************

AppInit
-------

DESCRIPTION:

   This procedure is called when setup is first loaded into memory.  It
   performs all neccessary initializations.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/14/91     Created

***************************************************************************/
BOOL PUBLIC AppInit(HANDLE hInst, HANDLE hPrev,
                    LPCSTR szCmdLine, int sw, DWORD *pdwAIFlag)
{
    WNDCLASS   rClass;
    char       szAppName[MAXSTR];
    char       buf[MAXSTR];
    HDC        hdc;
    TEXTMETRIC tm;
    HWND       hwndT;

#ifdef DEBUG
   fDebug = TRUE;
   DPRINTF(("%C"))
#endif

   /* global instance handle */

   hInstWS = hInst;

   /* Is user tryin to install windows fro within windows? */
   if ( IsTryingUpgFromWin(hInst) )
   {
      MessageBox(NULL, wsLoadSz(IDS_CANTUPGFROMWIN, NULL, 0), szCaption,
                                               MB_OK | MB_ICONEXCLAMATION);
      return FALSE;
   }

   /*
      Are we the Shell? Yes -> First Time Install.
      If this is not the first instance of setup GetNumTasks
      will be greater than 1 and we won't be first time.
   */
   fFirstTime = fShell = (GetNumTasks() == 1);

   lstrcpy(szSystem, "0:system");

   /* windows (root) directory */
   GetWindowsDirectory(szSetupPath, sizeof(szSetupPath));
   MakeValidDir(szSetupPath);
   DPRINTF(("windows dir:%ls\n", (LPSTR)szSetupPath))

   /*
      This is a hack !!!!!!!!!!!! szDiskPath is global
      I am using MAXPATHLEN because I know szDiskPath is defined
      as such.  If this changes this could be BAD
   */
   wsLoadSz(IDS_DEFDRIVE, szDiskPath, MAXPATHLEN);   /* this is "A:\" */

   *szEGASYS = NULL;

   /*
      Support for the product merge.  detect product by processor type.
      may be overridden in wsParseCmd() with "/2" or "/3" switch
   */
   bIs386 = (BOOL)(GetWinFlags() & (WF_CPU386 | WF_CPU486));

   /* allow the command line to change all of the defaults */
   wsParseCmd(szCmdLine, pdwAIFlag);

   /* if we detected that Setup == SHELL - we will check if it was
    * started from failed directory through win.com and if so -
    * we will not continue
    */

   if ( fFirstTime && !bStartedFromSetup )
   {
      MessageBox(NULL, wsLoadSz(IDS_FAILEDSETUP, NULL, 0), szCaption,
                                               MB_OK | MB_ICONEXCLAMATION);
      return FALSE;
   }

   /*
    *  Create global path list and add necessary objects.
    *
    *  gohDiskPath and gohSetupPath are declared in common.
    */
   GLInitialize();
   glhPathList = InitializePathList();
   glhDescriptionList = GLCreateList(25,MAX_DESC_LEN,GL_STRINGS);
   gohSetupPath = gohDstRoot = GLAddObject(glhPathList,szSetupPath);
   lstrcpy(buf,szSetupPath);                      // Do the system sub-directory.
   catpath(buf,gpszSYSTEM);
   gohDstSystem = GLAddObject(glhPathList,buf);
   gohDiskPath = gohSrc = GLAddObject(glhPathList,szDiskPath);

   /*
    *  If there is a previous instance of setup but setup has been
    *  called from Progman, then we do want a second instance of
    *  Setup, so don't exit.
    */

   if (hPrev && !*gszExeFile)
   {
      GetInstanceData(hPrev, (NPSTR)&hwndDlg, sizeof(HWND));
      if (hwndDlg)
      {
         hwndT = GetLastActivePopup(hwndDlg);
         BringWindowToTop(hwndDlg);
         if (IsIconic(hwndDlg))
            ShowWindow(hwndDlg, SW_RESTORE);
         else
            SetActiveWindow(hwndT);
      }
      return FALSE;
   }

   /*  Register setup's own personal dialog class. We do this so that we
    *  can have generic help and exit buttons on all the setup dialogs
    *  that need them.
    */

   rClass.hCursor       = LoadCursor(NULL,IDC_ARROW);
   rClass.hIcon         = NULL;
   rClass.lpszMenuName  = NULL;
   rClass.lpszClassName = CLS_MYDLGS;
   rClass.hbrBackground = NULL;
   rClass.hInstance     = hInst;
   rClass.style         = CS_DBLCLKS | CS_SAVEBITS | CS_BYTEALIGNWINDOW;
   rClass.lpfnWndProc   = wsDefSetupDlgProc;
   rClass.cbClsExtra    = 0;
   rClass.cbWndExtra    = DLGWINDOWEXTRA;

   if (!RegisterClass(&rClass))
      return FALSE;

   /* If Setup was exec'ed from Progman we do not need to do any of this */
   if (!*gszExeFile)
   {
      if (!LoadSetupInf())
         return FALSE;

      hdc  = GetDC(NULL);
      fMono = GetDeviceCaps(hdc, NUMCOLORS) == 2;
      GetTextMetrics(hdc,&tm);
      dyChar = tm.tmHeight;
      dxChar = tm.tmAveCharWidth;
      ReleaseDC(NULL,hdc);

      rClass.hCursor       = LoadCursor(NULL,IDC_ARROW);
      rClass.hIcon         = NULL;
      rClass.lpszMenuName  = NULL;
      rClass.lpszClassName = CLS_DESK;
      rClass.hbrBackground = (HBRUSH)COLOR_WINDOW+1;
      rClass.hInstance     = hInst;
      rClass.style         = CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
      rClass.lpfnWndProc   = DeskWndProc;
      rClass.cbClsExtra    = 0;
      rClass.cbWndExtra    = 0;

      if (!RegisterClass(&rClass))
         return FALSE;

      /* Register the "Status Text" and "Special button" classes. */

      if (!ControlInit(hPrev,hInst))
         return FALSE;

      if (!ddeInit(hInst, hPrev))
         return FALSE;

      if (!ProInit(hPrev, hInst)) // progress dialogs!
         return FALSE;

   }
   // we explicity name the system directory for network setup.  this
   // avoids creating the bogus system dir on the local machine.  note
   // however that we still must avoid the "0:system" strings in the
   // setup.inf file.  also, inf files with logical drive letter that
   // are as high as the drive letter of the system dir will cause
   // problems. (ie. don't use the 360k inf file with net setup)

   if (bIsNetSetup)
      {
      GetSystemDirectory(szSystem, sizeof(szSystem));   // windows system directory
      MakeValidDir(szSystem);
      }

   DPRINTF(("system dir:%ls\n", (LPSTR)szSystem))
   DPRINTF(("bIs386 %d\n", bIs386))
   DPRINTF(("InstType: %d\n",gInstallMode))

   wsHelpInit();      // not fatal (Init help hook.)

   if (fFirstTime)
      {
      wsLoadSz(IDS_APPNAME, szAppName, sizeof(szAppName));

      // create the background popup window (wash)
      hwndWS = CreateWindow(CLS_DESK,
                  szAppName,
                  WS_POPUP | WS_CLIPCHILDREN,
                  0,0,
                  GetSystemMetrics(SM_CXSCREEN),
                  GetSystemMetrics(SM_CYSCREEN),
                  NULL,          /* parent */
                  NULL,          /* Child ID */
                  hInstWS,
                  NULL );

      WinAssert(hwndWS);

      ShowWindow(hwndWS, SW_SHOW);
      UpdateWindow(hwndWS);

#ifdef WINBALL
      fnWBNCD(hwndWS, hInstWS);
#endif

      }
   else if (!*gszExeFile) {  // Maint mode, first instance.
      /*
       *  determine if net setup by looking at system dir and
       *  windows dir.  if first part of sys dir is same as windows
       *  dir then this is NOT net setup
       */

      GetSystemDirectory(buf, sizeof(buf));
      buf[lstrlen(szSetupPath)] = 0;   // trunc sys dir to len of win dir
      bIsNetSetup = (lstrcmpi(szSetupPath, buf) != 0);
      DPRINTF(("bIsNetSetup %d\n", bIsNetSetup))
      hwndWS = NULL;

      if ( bIsNetSetup ) {
         GetSystemDirectory(buf, sizeof(buf));
         lstrcpy(szDiskPath,buf);
         gohDiskPath = gohSrc = GLAddObject(glhPathList,szDiskPath);
      }
   }
   return TRUE;
}


/***************************************************************************

LoadSetupInf
------------

DESCRIPTION:

   This procedure will open Setup.inf and load it into memory


HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/14/91     Created

***************************************************************************/
BOOL PRIVATE LoadSetupInf(void)
{
   PINF       pinf;
   OFSTRUCT   os;
   HANDLE     hInf;
   LONG       lSize;
   PINF       pEnd;
   char       buf[10];
   char       szText[MAX_RES * 2];

   wsStartWait();

   if (OpenFile("setup.inf", &os, OF_EXIST|OF_SHARE_DENY_NONE) == -1)
      {
      wsEndWait();
      MessageBox(NULL, wsLoadSz(IDS_NOINF, NULL, 0), szCaption,
                                               MB_OK | MB_ICONEXCLAMATION);
      return FALSE;
      }

   /* infOpen will load the Setup.inf */
   if ( (pinf = infOpen(os.szPathName)) && (pinf != (PINF)-1) )
   {
      // Now, let's try to shrink this.
      DPRINTF(("Free Memory after infopen = %lu\n",
              GetFreeSpace(GMEM_NOT_BANKED)))

      /* Validate setup.inf version information. */

      wsLoadSz(IDS_INF_VERSION_SECT,szText,MAX_RES);
      infLookup(szText,buf,sizeof(buf));

      if ( lstrcmpi(buf,INF_VERSION) )
      {
         wsLoadSz(IDS_INVALID_INF_BASE,szText,MAX_RES);
         lstrcat(szText,wsLoadSz(IDS_EXPAND_TAIL,NULL,0));
         MessageBox(NULL,szText,szCaption,MB_OK|MB_ICONEXCLAMATION);
      }

      pEnd = infFindSection(NULL, "blowaway");

      if (pEnd)
      {
         *pEnd++ = 0;    // terminate the inf buffer
         *pEnd++ = 0;
         *pEnd++ = 26;   // EOF

         lSize = (LONG)(pEnd - pinf);

         hInf = HIWORD(pinf);

         if (hInf = GlobalReAlloc(hInf, lSize, 0))
            // set global default pinf
            infSetDefault((PINF)MAKELONG(0, hInf));
      }
   }

   DPRINTF(("Free Memory after infbuffer realloc= %lu\n",
           GetFreeSpace(GMEM_NOT_BANKED)))

   wsEndWait();

   WinAssert(pinf);

   if (!pinf || (pinf == (PINF)-1) )
   {
      MessageBox(NULL, wsLoadSz(IDS_NOINFMEM, NULL, 0), szCaption,
                                                MB_OK | MB_ICONEXCLAMATION);
      return FALSE;
   }
   AssertE(gohSetupInf = InitializeInfList(gohSrc));
   return TRUE;
}

BOOL PUBLIC AppQuit()
{
   /* Perform common cleanup procedure for maintain and first-time */

   /* Release brushes used for buttons                   */
   ControlTerm();

   /* destroy DDE window and possibly other DDE stuff    */
   ddeFinished();

   /* end the windows session, if we are the boot shell  */
   if (fShell)
      ExitWindows((DWORD)0, 0);
   return TRUE;
}

void PRIVATE MakeValidDir(PSTR szDir)
{
   if (lstrlen(szDir) <= 2)
      lstrcat(szDir, "\\");
}

void PRIVATE WriteProfileInt(PSTR szSec, PSTR szKey, int i)
{
   char buf[20];

   wsprintf(buf, "%d", i);

   WriteProfileString(szSec, szKey, buf);
}

/***************************************************************************

wsParseCmd
----------

DESCRIPTION:

   This procedure parses the command line.

   WinSetup [options]

   options:
   -d       debuging ON
   -f       first time install
   -u       (user setup) don't copy all windows files
   -w:path  directory name where windows is setup
   -q:path  setup root, ie where the disk(s) are (used to be /s)
   -o       update old windows (2.x install)
   -e       EGA.SYS file spec
   -p       Progman, build groups (DEBUG only)
   -n       don't copy files (DEBUG only)
   -m       update dos mouse driver
   -t       upgrade from Win 3.0 to 3.1
   -b       upgrade from Win 3.1 to 3.1
   -$       Do not install HIMEM.SYS
   -!       Force HIMEM.SYS installation
   -h       HIMEM.SYS switch
   -i:[0/1] Installation type ( 1 - quick , 2 - full , 3 - auto )
            If Automated Install, DOS half of setup has copied/renamed
            AI file to winmatic.aif and copied to windows directory.
   -l       Hexadecimal number representing set of flags we want to pass
            to the win part of setup. Intended to be double word.
   -a       SPART.PAR is shared with another Win 3.x installation.
   -s       FastDisk installed by DOS Setup
   -c       [DEBUG only] jump right to CONFIG.SYS / AUTOEXEC.BAT munging
   -y       Don't update EMM386.EXE (user has newer on installed)

HISTORY:

   Modified by:      Date:       Comment:

   PAK               6/14/91     Created

***************************************************************************/
int PRIVATE wsParseCmd (LPCSTR lpch, DWORD *pdwAIFlag)
{
   char        *args[50];
   char        **argv = args;
   char        *pch, *pEnd;
   char        buf[128];
   char        szTmpBuf[64];
   int         argc = 0;
   OFSTRUCT    of;

   if (!lpch || !*lpch)
      return FALSE;

   lstrcpy(buf,lpch);
   AnsiLower(buf);

   DPRINTF(("Command line: %ls\n",(LPSTR)buf))

   pch = buf;
   while (*pch)
      {
      while (*pch==' ')
         pch++;
      if (*pch)
         argv[argc++] = pch;
      while (*pch && *pch!=' ')
         pch++;
      if (*pch)
         *pch++ = 0;
      }
   argv[argc] = NULL;

   while (pch = *argv++)
      {
      if (*pch == '/' || *pch == '-')
         {

         DPRINTF(("Started from setup \n"))
         bStartedFromSetup = TRUE;

         switch(pch[1])
            {
            case '$':
               gbDontInstallHimem = TRUE;
               break;

            case '!':
               gbForceHimemInstall = TRUE;
               break;

            case 'y':
               gbUpdateEMM386 = FALSE;
               break;

            /* This Himem switch is used in ..\common\file.c. */
            case 'h':
               if (pch[2] == ':')
                  lstrcpy(szHimemSwitch,pch+3);
               else
                  lstrcpy(szHimemSwitch,*argv++);
               break;

            case '2':
               bIs386 = FALSE;
               break;

            case '3':
               bIs386 = TRUE;
               break;

            case 'u':
               bIsNetSetup = TRUE;
               break;

            case 'f':
               fFirstTime = TRUE;
               break;

            case 't':
               gbWin3to31 = TRUE;
               break;

            case 's':
               gbFastDiskInstalled = TRUE;
               break;

            case 'b':
               gbWin31to31 = TRUE;
               break;

            case 'a':
               gbClonedSpartPar = TRUE;
               break;

            case 'q':
               if (pch[2] == ':')
                  lstrcpy(szDiskPath,pch+3);
               else
                  lstrcpy(szDiskPath,*argv++);

               bStartedFromSetup = TRUE;

               break;

            case 'w':
               if (pch[2] == ':')
                  lstrcpy(szSetupPath,pch+3);
               else
                  lstrcpy(szSetupPath,*argv++);
               break;

            case '@':
               if (pch[2] == ':')
                  lstrcpy(gszExeFile,pch+3);
               else
                  lstrcpy(gszExeFile,*argv++);
               break;

            case 'i':
               if (pch[2] == ':')
                  gInstallMode = (BYTE) (pch[3] - '0');
               if (gInstallMode == AUTO)
                  InitializeAutoInstMode(pdwAIFlag);

               bStartedFromSetup = TRUE;

               break;

            // ega.sys crap

            case 'e':
               if (pch[2] == ':')
                  lstrcpy(szEGASYS,pch+3);
               else
                  lstrcpy(szEGASYS,*argv++);
               break;

            // old windows (update)

            case 'o':
               bUpdateOldWindows = TRUE;
               break;

            // mouse update

            case 'm':
               if (pch[2] == ':')
                  lstrcpy(szMouseStr,pch+3);
               else
                  lstrcpy(szMouseStr,*argv++);
               break;

            // Passed flags

            case 'l':
               if (pch[2] == ':')
                  lstrcpy(szTmpBuf,pch+3);
               else
                  lstrcpy(szTmpBuf,*argv++);

               glPassedOptions = strtol(szTmpBuf,&pEnd, 16);
               break;

            case 'p':
               bBuildGroups = TRUE;
               break;

#ifdef DEBUG
            case 'n':
               fDontCopy = TRUE;
               break;

            case 'c':
               fOnlyMungeBootFiles = TRUE;
               break;
#endif
            // default:  bad switch
            }
         }
      else
         {
         if (-1 != OpenFile(pch,&of,OF_READ|OF_EXIST|OF_SHARE_DENY_NONE))
            lstrcpy(szSetupPath,pch);
         else
            // bad switch (file name)
            WinAssert(FALSE);
         }
      }

   return TRUE;
}


/***************************************************************************

IsTryingUpgFromWin
------------------

DESCRIPTION:

   This procedure will determine whether the user is attempting to upgrade
   to windows 3.1 from within windows.  This is determined by assertaining
   whether the path from where setup.exe is executed is equal to the Windows
   directory or the System directory.  If Setup.exe is executed from any
   other location this procedure will return TRUE, indicating that the user
   is trying to upgrade windows from within windows.

   ENTRY: hInst - Handle to setup.exe instance.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/3/91     Created

***************************************************************************/
BOOL PRIVATE IsTryingUpgFromWin(HANDLE hInst)
{
   char  szDir[144];
   char  szPath[144];

#ifdef DEBUG
   return FALSE;
#endif

   GetModuleFileName(hInst, szPath, sizeof(szPath));
   StripPathName(szPath);

   /* Is argv[0] the Windows directory?
      YES then the user wants maintain mode and is not trying to upgrade
      from within windows. */
   GetWindowsDirectory(szDir, sizeof(szDir));
   if (!lstrcmpi(szPath, szDir))
      return FALSE;

   /* Is argv[0] the System subdirectory?
      YES then the user wants maintain mode and is not trying to upgrade
      from within windows. */
   GetSystemDirectory(szDir, sizeof(szDir));
   if (!lstrcmpi(szPath, szDir))
      return FALSE;

   return TRUE;
}
