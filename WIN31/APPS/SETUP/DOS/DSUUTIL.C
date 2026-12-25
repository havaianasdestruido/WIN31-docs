/*
 * dsuutil.c functions needed for dos portion of win3.0 setup utility.
 * These are some of the utility function used throughout setup.
 *
 * Mike Colee
 * Copyright (C) Microsoft, 1989
 * March 6, 1989
 *
 * Description: Functions residing here are: command line parsing, memory
 *              allocation, initilization,
 *
 * Use
 *
 * Special Information
 *
 * Modification History
 *  05/01/91, vlads - Add /i:<n> switch to command line. Identifies type
 *            			 of installation process choosed by installer.
 *  3/6/89, Mike Colee initial coding.
 */

#include <dos.h>
#include <fcntl.h>
#include <sys\types.h>
#include <sys\stat.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <process.h>
#include <string.h>
#include <malloc.h>
#include "dsu_hdr.h"    // standard header for DOS portion of setup
#include "hw_asm_c.inc"
#include "sustring.h"   // Translatable strings

#define  MAX_OUTPUT_LINES 12


extern BOOL gbDontInstallHimem;
extern BOOL gbNeedDoubleBuffer;
extern BOOL gbTSRSearch;

extern unsigned GetEmmVersion(void);

/* functions resolved here that are only used here */

int  fnFileCat(int, char * );
char *fnDosMouseNeeded(void);
BOOL ValidDirSegment(char *szSeg);
BOOL FindMSMouse(unsigned *uMDver, unsigned *uMouseType);
BOOL fnValidChar(unsigned, BOOL, BOOL);
void fnInstructions(void);

/* Private static variables                        */
static char szOriginalCWD[MAXPATHLEN] = {"\\"};

/* fnStralloc(length): This function returns a pointer to a string of
 *                      length, ilength. Length must be an integer.
 *
 * ENTRY: Any string allocation needs.
 * EXIT:  To caller.
 *
 */

char* fnStralloc(ilength)
unsigned      ilength;
{

   char*    npString_pointer;

   npString_pointer = (char*)malloc(ilength*sizeof(char));
   if ( npString_pointer )
      return npString_pointer;
   else
      fnPaintErrorText(StrallocFailed, NULL, FATAL, ExitOpt, 0);
}

/* fnInitialize(void)
 *
 * Initilization of the screen is done here.
 *
 * ENTRY:
 * EXIT:
 *
 */

void fnInitialize(void)
{
   char szTmpBuf[MAXPATHLEN+1];

   /* Initialize some global variables                          */
   glPassedOptions = -1L;

   /* Save original working directory in static memory          */
   DosCwd(szOriginalCWD);

   if (! gbWeAreBeingExeced)
      fnSaveVideoMode();            /* Save current video mode. */

   /* Low level video initialization. */
   FInitScreenInternal(! gbWeAreBeingExeced);

   if (! gbWeAreBeingExeced)
   {
      CLEARALL(STDWINDOWCOLOR);     /* First, paint all screen blue. */
      CLRALLFOOTER(STDFOOTERCOLOR); /* Initialize entire footer area area. */
      EnableHardwareCursor(OFF);    /* Turn off the cursor for now. */
   }

   /* Paint separator line between status and footer area */

//   PutAxAyCh(STATUSX,24,SepChar,ISABLACKONWHITE);

   fnSetHandlers();              /* Install ^C ^Break and hard error Int 24
                                  * handler. */

   /* Allocate memory for screen save and restore purposes.  Will be freed */
   /* in CleanUp(). */

   npScreenBuff = fnStralloc(SCREEN_BUFF);

   TextOutAbs(1,1,Banner,strlen(Banner),STDBANNERCOLOR);
   TextOutAbs(0,2,Parsley,strlen(Parsley),STDPARSLEYCOLOR);

   fnDrawStandardFooter(STDFOOTERTEXTCOLOR,szStartupStatus,NULL);

   /*
    * Create global lists and necessary objects.
    */
    
   GLInitialize();

   glhPathList = InitializePathList();

   gohDiskPath  = GLAddObject(glhPathList,szDiskPath);
   gohSetupPath = GLAddObject(glhPathList,szSetupPath);

   gohStartPath = GLAddObject(glhPathList,szSetupPath);

   strcpy(szTmpBuf,szInfFile);
   StripPathName(szTmpBuf);
   if ( *szTmpBuf )
      gohSetupInfPath = GLAddObject(glhPathList,szTmpBuf);
   else
      gohSetupInfPath = gohStartPath;
   AssertE(gohSetupInfPath);

   strcpy(szTmpBuf,szSetupPath);
   catpath(szTmpBuf,GPSZSYS);

   gohSetupSystemPath = GLAddObject(glhPathList,szTmpBuf);
}

/* void CleanUp(BOOL bRestoreVideoMode);
 *
 * Video mode is reset. Video buffer freed, re-enable hardware cursor.  .inf
 * file names freed.
 *
 * ENTRY : bRestoreVideoMode - TRUE if origianl video mode should be
 *                             restored.  FALSE if not.
 *
 * EXIT  : void
 *
 */
void CleanUp(BOOL bRestoreVideoMode)
{

   if (bRestoreVideoMode)
      fnRestoreVideoMode();   /* Restore old video mode. */

   free(npScreenBuff);        /* Free memory used for screen buffer. */

   fnRestoreHandlers();       /* Restore int 23, 24, and 1B vectors. */
}

/* void fnFinished(void)
 *
 * Clean up and exit to DOS.
 *
 * ENTRY : None.
 *
 * EXIT  : To Dos.
 *
 */
void fnFinished(void)
{
   CleanUp(TRUE);

   /* Restore original working directory               */
   DosChDir(szOriginalCWD);

   exit(1);                   /* Return to DOS prompt. */
}

/*
** BOOL SaveSetupState(void);
**
** Save Setup state in SYSTEM.INI![boot.description] in STATE_PROF profile.
**
** Arguments:  void
**
** Returns:    BOOL - TRUE if Setup state saved successfully, FALSE if not.
**
** Currently, only gInstallMode is saved in SYSTEM.INI.
*/
BOOL SaveSetupState(void)
{
   DWORD dwSetupState;
   char szSetupState[MAX_INF_LINE_LEN];

   /* Save globals. */
   dwSetupState = (DWORD)gInstallMode;

   /* Store bit fields as an equivalent unsigned long integer string. */
   sprintf(szSetupState, "%lu", dwSetupState);

   /* Save Setup state profile. */
   if (! fnUpdSysIniLine(GPSZBOOT_DESC_INI, STATE_PROF, szSetupState, FALSE))
      return(FALSE);

   /* Setup state entry written successfully. */
   return(TRUE);
}

/*
** BOOL GetSetupState(void);
**
** Retrieve Setup state from SYSTEM.INI![boot.description] from STATE_PROF
** profile.
**
** Arguments:  void
**
** Returns:    BOOL - TRUE if Setup state saved successfully, FALSE if not.
**
** Globals:    gInstallMode - Restored from Setup state profile.
**
** Currently, only gInstallMode is restored from SYSTEM.INI.  gInstallMode is
** set to either QUICK or FULL.
*/
BOOL GetSetupState(void)
{
   DWORD dwSetupState;
   char szSetupState[MAX_INF_LINE_LEN];

   /* Read Setup state profile. */
   if (! fnGetIniRHS(GPSZSYSINI, GPSZBOOT_DESC_INI, STATE_PROF, szSetupState))
   {
      /* No entry.  Bail out. */
      gInstallMode = FULL;
      return(FALSE);
   }

   /* Convert back to bit fields. */
   dwSetupState = (DWORD)atol(szSetupState);

   /* Restore globals. */
   gInstallMode = (BYTE)dwSetupState;

   /* Map a zombie auto install to custom install. */
   if (gInstallMode != QUICK)
      gInstallMode = FULL;

   /* Setup state entry retrieved successfully. */
   return(TRUE);
}

/* void StartWindows(char *szProgramName, char *szCommandLine);
 *
 * Start Windows and Windows Setup.
 *
 * Arguments:  szProgramName - Program name to exec.
 *             szCommandLine - Command line to use.
 *
 * Returns:    void - Never returns.
 *
 */

void StartWindows(char *szProgramName, char *szCommandLine)
{
   /* Make sure CEMM/MEMM is active. */
   fnEnableCEMM_MEMM();

   if (! SaveSetupState())
   {
      char *sptr=SERR_022;
      fnPaintErrorText(SysIniErr, &sptr, FATAL, ExitOpt, 0);
   }

   /* In case the Setup state changes saved in SYSTEM.INI haven't been
    * written yet, write them out now. */
   if (! fnIniEdit(GPSZSYSINI, NULL, WRITE, NULL))
      fnPaintErrorText(SysIniErr, NULL, FATAL, ExitOpt, 0);

   CLEARSCREEN(STDWINDOWCOLOR);
   fnDrawInfoText(BootingWin,NULL,&StdColors);
   fnDrawStandardFooter(STDFOOTERTEXTCOLOR,szPleaseWait,NULL);

   /* Be tidy. */
   CleanUp(FALSE);

   /* Never return from this call... */
   DosExec(szProgramName, szCommandLine, 1, Vmode, Rows, CursorInf);
}

unsigned fnObfuscOS(unsigned uFl)
{
   if (uFl & DAIF_OS_CHECK)
      return(0);
   else
      return(DAIF_OS_MESSAGE);
}

/********************************************************************
fnGrab_Arguments(args, arg_count)

   command line switches have been given, this module will parse these
   switches and will set the appropiate global flags.

     -N           == Force network type installation.
     -I           == Ignore detection. (do not do detection.)
     -X           == Fake copy switch (debug only, does not do the copy).
     -O:filespec  == Used to specify the setup.inf file.
     -S:filepath  == Used to specify a path to the setup disk's.
     -B           == Force setup to use monochrome display attributes.
     -A           == Makes setup copy all files on every disk to a given
                     directory.
     -H:filespec  == Automated Install (Hands-off) filespec defines
                     file used for installation information.  If not
                     fully qualified the file must be at the same location
                     where setup.exe is executed from.
     -V:VideoMode == We are being exec'ed by the exec stub after attempting
                     to install the Himem TSR.  VideoMode is an 8-digit hex
                     value describing the original video mode to preserve
                     (2 ==> Vmode, 2 ==> Rows, 4 ==> CursorInf).

     -T           == In maintenance mode perform full TSR search (disk)

     -L:hex       == Set hex mask for optional components for express setup

     -Y           == Don't do MS-DOS detection

   With thanks to Mike Dryfoos. (his code)

   ENTRY:
   EXIT:

*********************************************************************/
void fnGrab_Arguments(char *args[], unsigned arg_count, PHOS pAI)
{
   register unsigned   i;
   register char       *p;
   unsigned uObfusc;
   unsigned long ulVideoMode;
   char *pszEndConvert, *pEnd;
   char szStartPath[MAXPATHLEN];
   char szTmp[64];

  /* szDiskPath  : This initializes to CWD but will point to where the
   *               setup disks are, usually A:\
   *
   * szSetupPath : This is initialized to Argv[0] ( The directory where setup
   *               was run from or resides). This will be changed to the
   *               setup destination directory on the initial setup. ie,
   *               when user types in a dest path for win setup.
   *
   * szSetupInf  : Directory where setup.inf can be found. Initialized to
   *               Argv[0] + System subdirectory.
   */
   i = pAI->uFlags;
   strcpy(szDiskPath,args[0]);
   strcpy(szStartPath,args[0]);
   strcpy(gszSetupExe,args[0]);
   fnTruncFN(szDiskPath);
   fnTruncFN(szStartPath);
   strcpy(szSetupInf,szStartPath);
   strcpy(szSetupPath,szStartPath);
   catpath(szSetupInf,GPSZSYS);
   uObfusc = fnObfuscOS(i);

   /* check for switches on the command line */
   i = 1;
   while ( i < arg_count )
   {

#ifdef DEBUG                              // Silly hack needed due to CV bug.
      if (! strcmpi("dossetup",args[i]) )
         ++i;
      if ( i == arg_count )
         break;
#endif

      p = args[i];
      if (*p == SWITCH_CHAR || *p == '-')
      {
         ++p;                       /* check char after switchar */
         switch (UPCASE(*p))
         {
            case 'H':
               if (p[1] == ':')
                  strcpy(pAI->szWinmaticAif,p+2);
               else
                  strcpy(pAI->szWinmaticAif,args[++i]);

               /* This call will expand Inf to fully qualified filename
                  if not already */
               if (!ValidateAIFile(pAI))
               {
                  fnWriteln(INVALID_WINMATIC);
                  fnWriteln("\n");
                  fnInstructions();
                  exit(3);
               }
               break;

            case 'S':      /* set the disk tree root */
               if (p[1] == ':')
                  strcpy(szDiskPath,p+2);
               else
                  strcpy(szDiskPath,args[++i]);
               break;

            case 'O':      /* name setup.inf */
               if (p[1] == ':')
                  strcpy(szInfFile,p+2);
               else
                  strcpy(szInfFile,args[++i]);
               break;

      #ifdef DEBUG
            case 'X':
               fDontCopy = TRUE;
               gbStartWin = FALSE;
               break;

            case 'Z':
               gbIgnoreZombie = TRUE;
               break;
      #endif

            case 'Y':
               gbNoMSDOSDetect = TRUE;
               break;

            case 'N':
               bIsNetSetup = TRUE;
               break;

            case 'B':
               gbUseMonoAttr = TRUE;
               break;

            case 'I':
               gbRunDiagnosisTests = FALSE;
               break;

            case 'A':
               gbIsNetAdministrator = TRUE;
               break;

            case 'V':
               if (p[1] == ':')
               {
               gbWeAreBeingExeced = TRUE;

                  ulVideoMode = strtoul(p + 2, &pszEndConvert, 16);

                  Vmode     = (BYTE)((ulVideoMode & 0xff000000) >> 24);
                  Rows      = (BYTE)((ulVideoMode & 0x00ff0000) >> 16);
                  CursorInf = (WORD) (ulVideoMode & 0x0000ffff);
               }
               break;

            case '?':
               fnInstructions();
               exit(0);
               break;

            case 'T':
               gbTSRSearchFiles = TRUE;
               break;

            case 'C':
               gbTSRSearch = FALSE;
               break;

            case 'L':
               if (p[1] == ':')
               {
                  strcpy(szTmp,p+2);
                  glPassedOptions = strtol(szTmp,&pEnd, 16);
               }
               break;

            default:
               fnWriteln(BAD_SWITCH);     /* else an error */
               fnWriteln(p);
               fnWriteln("\n");
               fnInstructions();
               exit(3);
               break;
         }
      }
      else
      {
         /*
         *  If the argument is a valid file assume it is the name of SETUP.INF
         */
         int fh;

         if ((fh = FOPEN(p)) != -1)
         {
            FCLOSE(fh);
            strcpy(szSetupInf,p);
         }
         else
         {
            fnWriteln(BAD_SWITCH);       /* else an error */
            fnWriteln(p);
            exit(3);
         }
      }

   ++i;
   }
   if (!gbNoMSDOSDetect)
      pAI->uFlags |= uObfusc;
}

void fnInstructions(void)
{
   fnWriteln(INSTRUCTIONS);
};


/* void fnGetInfSwitches(void);
 *
 * Function will get switch values from setup.inf.
 *
 * ENTRY: None
 *
 * EXIT: None
 *
 * GLOBALS: bIsNetSetup and bDoMouseDrv globals may change.
 *
 */
void fnGetInfSwitches(void)
{
   char    szBuf[6];

   /* There are two switches that may be given in the .inf file. They are:

      NetSetup=TRUE  and MouseDrv=FALSE

      If NetSetup is set to true, setup will automaticly do a net install.
      If NetSetup is not in the .inf file or is set to FALSE, Setup will do
      a full install.

      If MouseDrv is set to false, setup will not install a DOS mouse driver.
      If MouseDrv is not in the .inf file or is set to TRUE, Setup will
      install a DOS mouse driver.
   */

   if ( infGetProfileString(NULL,DATA,NETSETUP,szBuf,sizeof(szBuf)) )
   {  // get NetSetup
      if (! strcmpi(szBuf,GPSZTRUE) )
	 bIsNetSetup = TRUE;
   }

   if ( infGetProfileString(NULL,DATA,MOUSEDRV,szBuf,sizeof(szBuf)) )
   {  // get MouseDrv
      if (! strcmpi(szBuf,GPSZFALSE) )
	 gbDoMouseDrv = FALSE;
   }
}

/* fnEditor
 *
 * ENTRY npzEdit_Scr   :  pointer to text screen containing edit field.
 *       npzHelp_Scr   :  pointer to help window, user may need help.
 *       szEditString  :  Pointer to buffer containing string to be edited
 *                        by user.
 *       bEscOpt       :  If true, function will process the ESC key.
 *                        Otherwise it will ignore the ESC keypress.
 *       bIsPath       :  user is entering a path spec
 *       bIsWindowsDest:  user is entering Windows destination directory spec
 *
 * EXIT: Function will return TRUE upon exit by a 'RETURN' keypress.
 *       Function will return FALSE upon exit by an 'ESC' keypress.
 *
 * WARNING:
 *
 */
BOOL fnEditor(LPTEXTLINE lpEditScr, HELPSCREENS npzDialog_Scr,
              char *szEditString, BOOL bEscOpt, BOOL bIsPath,
              BOOL bIsWindowsDest)
{
   unsigned char far *    lpEditLine;
   unsigned short         i = 0; /* text screen line counter */
   BYTE                   x;     /* X coordinate */
   BYTE                   y;     /* Y coordinate */
   BYTE                size;     /* Size of edit box, X coordinate only since
                                    edit boxes can be one line only */
   LPTEXTLINE ErrTextAddress;
   unsigned              ch;
   BYTE        CurScreenLoc;     /* cursor location */
   BYTE      CurEndOfString;     /* keeps track of end of screen loc string */
   unsigned    CurStringLoc;     /* current character index into scting */
   unsigned             len;     /* strlen is used a lot so call it once */
   unsigned uEditFieldColor;

   if ((ID.Machine == TOSHIBA_1200XE) ||
       (ID.Machine == TOSHIBA_1600) ||
       (ID.Machine == TOSHIBA_5200))
      uEditFieldColor = ISAWHITEONBLACK;
   else
      uEditFieldColor = EDITFIELDCOLOR;


   len = strlen(szEditString);  /* get lenght of string in edit buffer */

   while (*(lpEditScr[i].line) != editStart)
      ++i;

   /* We've found the edit box line, now get size, x coordinate,
      y coordinate and size of edit box. */

   lpEditLine = (lpEditScr[i].line);
   x = (BYTE)(lstrchr((lpEditScr[i].line),editLeft) - lpEditLine);
   y = (lpEditScr[i].y);
   size = (BYTE)(lstrchr((lpEditScr[i].line),editRight) - lpEditLine);
   size -= x;
   x += (lpEditScr[i].x);
   x--;

   /* Now, lets display default path and allow editing by user.
      First, lets write the line containing the edit field to the screen
      so that if there is any text on it it will become visable.
      Next, write the current edit box text contents in the edit field */

   ++lpEditLine;   /* Increment past the '$' edit field indicator. */

   TextOutAbs(lpEditScr[i].x,lpEditScr[i].y,         /* First paint    */
         lpEditLine,lstrlen(lpEditLine),STDTEXTCOLOR); /* the edit line. */

   for ( i = x; i <= size+x; ++i)                 /* Next, draw edit field */
      PutAxAyCh((BYTE)i,y,' ',uEditFieldColor);

   /* Finaly, paint the text to be edited. */
   TextOutAbs(x,y,szEditString, strlen(szEditString), uEditFieldColor);

   /* Now, position and show the cursor */
   CurScreenLoc = (BYTE)(len + x);  /* place curser at end of default path */
   CurStringLoc = len;              /* start at far Right */
   CurEndOfString = CurScreenLoc;   /* Keep track of end of string. */

   fnPutCursor(CurScreenLoc, y);
   EnableHardwareCursor(ON);

   /* Choose an appropiate F3 exit message depending on whether this is a
      first time setup or were in maint mode. */

   if ( gbIsMaint )
      ErrTextAddress =  MaintExit;
   else if ( gbIsNetAdministrator )
      ErrTextAddress =  CopyNotComplete;
   else
      ErrTextAddress =  WindowsNotInstalled;

   fnFlushKeys();

   do
   {
      switch (ch = fnMyGetc())
      { /* use kbd keys */
         case ENTER:
            EnableHardwareCursor(OFF);   /* hide the cursor */
            szEditString[len] = '\0';    /* tie off the string */
            return TRUE;

         case ESC:
            if ( bEscOpt )
            {
               EnableHardwareCursor(OFF); /* hide the cursor */
               return FALSE;
            }
            break;

         case F3:
            EnableHardwareCursor(OFF); /* hide the cursor again and leave */
            fnPaintErrorText(ErrTextAddress, NULL, NON_FATAL, ExitOpt,
                             EnterOpt,0);
            EnableHardwareCursor(ON);
            break;

         case F1:
            EnableHardwareCursor(OFF);
            fnHelp(npzDialog_Scr,NULL); /* Now display Help */
            EnableHardwareCursor(ON);
            break;

         case LEFT:
            if (CurScreenLoc > x )
            {
               CurStringLoc--;
               fnPutCursor((--CurScreenLoc), y);
            }
            break;

         case HOME:
            fnPutCursor(x, y);
            CurScreenLoc = x;
            CurStringLoc = 0;
            break;

         case END:
            fnPutCursor(CurEndOfString, y);
            CurScreenLoc = CurEndOfString;
            CurStringLoc = len;
            break;

         case RIGHT:
            if ((CurScreenLoc < CurEndOfString) && (CurStringLoc < len))
            {
               ++CurStringLoc;
               fnPutCursor((++CurScreenLoc), y);
            }
            break;

         case BS:
            /* backup to previous character and over-write */
            if (CurScreenLoc > x ) /* Can we backspace anymore ? */
            {
               CurEndOfString--;
               TextOutAbs((--CurScreenLoc),y,
                          (szEditString+CurStringLoc),
                          (len - CurStringLoc + 1),uEditFieldColor);
               PutAxAyCh(CurEndOfString,y,SPACE,uEditFieldColor);
               strcpy((szEditString+CurStringLoc-1),
                      (szEditString+CurStringLoc));
               fnPutCursor(CurScreenLoc, y);
               CurStringLoc--;
               len--;
            }
            break;

         case DEL:
            /* Delete current char, update screen and text string */
            if (CurStringLoc < len ) /* Anything to delete ? */
            {
               CurEndOfString--;
               TextOutAbs((CurScreenLoc),y,(szEditString+CurStringLoc+1),
                          (len - CurStringLoc),uEditFieldColor);
               PutAxAyCh(CurEndOfString,y,SPACE,uEditFieldColor);
               strcpy((szEditString+CurStringLoc),
                      (szEditString+CurStringLoc+1));
               len--;
            }
            break;

         default:  /* Other character returned */

            if ( (fnValidChar(ch, bIsPath, bIsWindowsDest)) &&
                 (CurScreenLoc  < (size + x)) )
            {
               szEditString[CurStringLoc] = (char)ch;
               PutAxAyCh(CurScreenLoc,y,(BYTE)ch,uEditFieldColor);
               if (CurScreenLoc + 1 <= (int)(x+size))
               {
                  ++CurStringLoc;
                  fnPutCursor(++CurScreenLoc, y);
               }
               if (CurStringLoc > len)
                  len = CurStringLoc,++CurEndOfString;
            }
      }
   } while (TRUE); /* break loop via return from func on ENTER or ESC; */
}

/* void fnPromptDisk(int, char*);
 *
 * ENTRY  n - Disk number to prompt for.
 *
 * EXIT: None
 *
 * WARNING:
 *
 */
void fnPromptDisk(int n, char *pszEditablePath)
{
   char  DiskNum[2];
   char  DiskInfoStr[MAX_INF_LINE_LEN];
   char  *ppszTmp[2] = { DiskInfoStr, DiskNum };
   int   iKey;

   DiskNum[0] = (char)UPCASE((char)n);
   DiskNum[1] = 0;

   if ((!infGetProfileString(NULL,DISK_SECT,DiskNum,
                             DiskInfoStr,MAX_INF_LINE_LEN) &&
        !infGetProfileString(NULL,OEMDISK_SECT,DiskNum,
                             DiskInfoStr,MAX_INF_LINE_LEN)) ||
       !infParseField(DiskInfoStr,2,DiskInfoStr,MAX_DESC_LEN))
   {
      DiskInfoStr[0] = '\0';
      AssertE(FALSE);
   }

   fnSaveScreen();

   CLEARSCREEN(STDWINDOWCOLOR);
   DiskInsertBeep();

   if (gInstallMode == QUICK)
   {
      DiskNum[0] = (char)UPCASE(*szDiskPath);
      fnDrawInfoText(PromptDiskExpress,ppszTmp,&StdColors);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,ExitOpt,NULL);

      fnFlushKeys();

      iKey = fnMyGetc();

      while ( TRUE  )
      {
         if ( iKey == ENTER )
            break;

         if ( iKey == F3 )
            fnPaintErrorText(WindowsNotInstalled,NULL,
                             NON_FATAL,EnterOpt,ExitOpt,0);

         iKey = fnMyGetc();
      }
   }
   else
   {
      ppszTmp[1] = NULL;
      fnDrawInfoText(PromptDisk,ppszTmp,&StdColors);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,HelpOpt,ExitOpt,NULL);
      if ( gbIsNetAdministrator )
         fnEditor(PromptDisk, SysAdminPromptDiskHelp, pszEditablePath,
                  NO_ESC_OPT, TRUE, FALSE);
      else
         fnEditor(PromptDisk, PromptDiskHelp, pszEditablePath, NO_ESC_OPT,
                  TRUE, FALSE);
   }
   CLRSTDFOOTER(STDFOOTERTEXTCOLOR);

   fnRestoreScreen();

}


/* DosMkPath( char* szSetupPath )
 *
 * This function accepts a path string and creates the directories required
 * to create the path.
 *
 * ENTRY: char* pointer to path that needs to be created.
 * EXIT:  returns booleen value as to success or failure of path creation.
 *
 */
BOOL DosMkPath(szPath)
char     *szPath;
{
   register         i = 0;

   if ( strlen(szPath) > MAXPATHLEN ) // check for path too long.
      return FALSE;

   if ( szPath[0] == '\\' )       // if path begins with backslash inc past.
      ++i;
   else if ( szPath[2] == '\\' )  // if path has a drive spec, inc past.
      i += 3;

   // now, look to end or first dir of path.

   while ( szPath[i] != '\0') {
      if ( szPath[i] == '\\' ) {     // Now seek to possible path sep char.
	 szPath[i] = '\0';
	 if (! ValidDirSegment(szPath) )
	    return FALSE;
	 if (!DosValidDir(szPath)) { // Ok, now make next dir in path but
	    if ( DosMkDir(szPath) )  // only if it's not already there.
	       return FALSE;
	 }
	 szPath[i] = '\\';           // be nice and clean up after yourself.
      }
      ++i;                           // Ok, continue till end of path.
   }

   if (! ValidDirSegment(szPath) )
      return FALSE;

   if (!DosValidDir(szPath)) {
      if ( DosMkDir(szPath) )        // Now, create last dir if not there.
	 return FALSE;
   }

   return TRUE;                      // if were here all is well !!
}

/* BOOL ValidDirSegment(char *szSeg);
 *
 * Function will validate the given directory segment. The segment may be at
 * the end of an entire path statement and may also contain a drive letter.
 *
 * ENTRY: szPath - Path string containing segment to be verified.
 *
 * EXIT: Bool - TRUE == Path segment valid. FALSE == Path segment invalid.
 *
 */
BOOL ValidDirSegment(szSeg)
char *szSeg;
{
   register char     *szPath;
   register unsigned i   = 1;
   unsigned          len = 8;

   szPath = szSeg;

   while ( *szPath != '\0' )    // Seek end.
      szPath = OFFSET(AnsiNext(szPath));

   while ( *szPath != '\\' )    // Seek back to first seperator.
      szPath = OFFSET(AnsiPrev(szSeg,szPath));

   // Ok, now let's look closely at this path segment and make sure it's
   // not longer than 8.3 and has no spaces in it.

   szPath = OFFSET(AnsiNext(szPath));
   while ( *szPath != '\\' && *szPath ) {
      if ( *szPath == '.' ) {
	 len = 3;
	 i = 0;
      }
      if ( i > len )
	 return FALSE;
      if ( *szPath == ' ' )
	 return FALSE;
      szPath = OFFSET(AnsiNext(szPath));
      ++i;
   }
   return TRUE;
}

/* void fnBuildCmdLine(char *szProgramName, char *szCommandLine);
 *
 *  Build a command line for WINSETUP. szProgramName will be built up to contain
 *  the command tail and szCommandLine will be the fully qualified exe name that
 *  we will exec.
 *
 *  WinSetup [options]
 *
 *  options:
 *       -d         debugging mode ON
 *       -f         first time install
 *       -u         network type installation
 *       -o         upgrade 2.X installation
 *       -t         upgrade 3.0 to 3.1 installation
 *       -b         upgrade 3.1 to 3.1 installation
 *       -2         Win286 installation
 *       -3         Win386 installation
 *       -e         EGA.SYS file spec
 *       -m         Update DOS mouse driver
 *       -w:path    directory name where windows is set up
 *       -q:path    setup root, i.e. where the source disk(s) are
 *       -v:video   profile string
 *       -h:himem   Himem switch
 *       -i:[1/2/3] installation type (1-quick, 2-full, 3-auto)
 *       -$         Do not install HIMEM.SYS
 *       -!         Force HIMEM.SYS installation
 *       -l:xxxxx   passed flags in hexadecimal
 *       -a         SPART.PAR is shared with another Win 3.x installation.
 *       -s         FastDisk installed
 *       -y         Newer EMM386.EXE is installed (Don't upgrade)
 *
 * ENTRY: szProgramName - Buffer to be filled with fully qualified .exe name
 *                        to be execed.
 *
 *        szCommandLine - Buffer to be filled with command line.  (See
 *                        possible switch descriptions above.)
 */
void fnBuildCmdLine(char *szProgramName, char *szCommandLine)
{
   char      szExe[MAXPATHLEN];
   char      szStupidBuff[MAX_SYS_INF_LEN];
   char      *szMousePtr;
   char      szTmpBuf[32];
   int       l;
   long      lVer;

   if (! infGetProfileString(NULL,"winexec","execstd",szExe,sizeof(szExe)) )
   {
      char *sptr = SERR_014;
	   fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
   }

   if (! infGetProfileString(NULL,"winexec","execcmd",szCommandLine,MAX_INF_LINE_LEN) )
   {
      char *sptr = SERR_015;
	   fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
   }

   if (szCommandLine[strlen(szCommandLine)-1] == ':')
   {
      OBJECT2PATH(gohDiskPath,szDiskPath);
      strcat(szCommandLine,szDiskPath);
   }

   /* Stupid hack, if mouse systems mouse is installed, automatically install
    * EGA.SYS. */

   lstrcpy(szStupidBuff,GI.Mouse.Drv.szFile);
   if (! strnicmp((szStupidBuff+2),"msmouse",7) )
      fnGetInfStrings("egahires",GPSZDISPLAY_SECT,NULL,GI.Display.szEgasys,8,0);

   if ( *GI.Display.szEgasys && GI.Display.szEgasys[0] != OEM_ID ) {
      strcat(szCommandLine," /e:");  /* tell winsetup to install ega.sys */
      strcat(szCommandLine,GI.Display.szEgasys);
   }

   if ( gbWeAreBeingExeced )
      strcat(szCommandLine," /!");
   if ( gbDontInstallHimem )
      strcat(szCommandLine," /$");
   if ( bIsNetSetup )
      strcat(szCommandLine," /u");  /* Tell winsetup it's a net install. */
   if ( gbClonedSpartPar )
      strcat(szCommandLine," /a");  /* Sharing SPART.PAR with another Windows 3.x installation. */
   if ( gbWin3to31 )
      strcat(szCommandLine," /t");  /* Win 3.00 to 3.1 upgrade. */
   if ( gbIsUpgrade )
      strcat(szCommandLine," /o");  /* Win 2.X to 3.X upgrade. */
   if ( !gbNeedDoubleBuffer )
      strcat(szCommandLine," /s");  /* Don't need db switch on SD4. */
   if ( gbIs386 )
      strcat(szCommandLine," /3");  /* Tell winsetup what we're installing. */
   else
      strcat(szCommandLine," /2");

   if ( (szMousePtr = fnDosMouseNeeded()) && gbDoMouseDrv ) {
      strcat(szCommandLine," /m:");
      strcat(szCommandLine,szMousePtr);
   }

   if (GI.Machine.szHimemswitch[0])
   {
      strcat(szCommandLine," /h:");
      strcat(szCommandLine,GI.Machine.szHimemswitch);
   }

   strcat(szCommandLine," /i:");    /* Installation type parameter        */
   l = strlen(szCommandLine);
   szCommandLine[l] = (char) (gInstallMode + '0');
   szCommandLine[l+1] = '\0';

   if ( glPassedOptions != -1L )
   {
      sprintf(szTmpBuf,"%08lx",glPassedOptions);
      strcat(szCommandLine," /l:");
      strcat(szCommandLine,szTmpBuf);
   }

   if ( GetEmmVersion() > EMM386_VER )
      strcat(szCommandLine, " /y");

   DosChDir(szSetupPath);

   // Find out if were upgrading a 3.1 installation to a new 3.1 installation and
   // tell winsetup about it.

   lVer = fnGetWinver(szSetupPath);

   if ( LOWORD(lVer) == WINDOWS_310 )
      strcat(szCommandLine," /b");

   if (! bIsNetSetup ) {
      ExpandFileName(GPSZSYS,szProgramName);
      catpath(szProgramName,szExe);
   }
   else {
      strcpy(szProgramName,szDiskPath);
      if ( szProgramName[strlen(szProgramName)-1] == ':' )
         strcat(szProgramName,CHSEPSTR);
      catpath(szProgramName,szExe);
   }
}

/* char *fnDosMouseNeeded(void);
 *
 * Function will determine whether or not a DOS mouse driver will need to
 * be updated. As of this time, we will need to update HP drivers in all
 * cases. We will only need update MS mouse drivers if they are less than
 * version 7.02.
 *
 * ENTRY: None.
 *
 * EXIT: Char * to mouse name, either hpmouse, mouse, or NULL
 *
 */
char *fnDosMouseNeeded(void)
{
   unsigned    uMDver;
   unsigned    uMouseType;
   char        *pszTmp;

   if ( FindMSMouse(&uMDver,&uMouseType) )
   {
      pszTmp = GI.Mouse.Drv.szFile;
      if (! strnicmp(pszTmp+2, GPSZHPMOUSE, strlen(GPSZHPMOUSE)) )
         return GPSZMOUSEHP;

      if (! strnicmp(pszTmp+2, GPSZMSMOUSE, strlen(GPSZMSMOUSE)) )
      {
         if ( uMDver <= MIN_MOUSE_VER )
            return GPSZMSMOUSE;
         else
            return pszADD_Y;
      }
   }
   return NULL;
}


/* BOOL fnCheckFreeSpace(char *szPath, int iType, BOOL bDisplay);
 *
 * This function is called to verify that there will be sufficient disk
 * space on the destination drive to setup windows. The only argument is
 * the full installation path. The path may or may not be qualified with
 * a drive spec. A new argument is added. It's a bool upgrade argument that
 * will pass information as to whether we're doing a 3.0 - 3.X upgrade on not.
 *
 * ENTRY: szPath - destination path (where to check free space ). May or
 *                 may not be qualified with a drive spec.
 *
 *        iType  - Type of installation, New, Win 2.X upgrade or Win 3.0 upd.
 *
 *        bDisplay - Type of check. FALSE - without display anything
 *                                          but check for maximum available
 *                                  TRUE - check with displaying info
 *
 * EXIT: Boolean, TRUE  indicates sufficent disk space.
 *                FALSE indicates insufficent disk space.
 *
 * GLOBALS: Utilizes the "neededspace" profile string to retrieve the free
 *          disk space requirement from the data section setup.inf.
 */
BOOL fnCheckFreeSpace(char *szPath, int iType, BOOL bDisplay)
{
   long     lRequiredMin = 0L, lRequiredMax = 0L;
   long     lAmount = 0L, lOptAmount = 0L, lSum = 0L;
   long     lOptions = 0L;
   long	    lVer;
   char     szSpaceReq[15];
   char     szSpaceMin[15];
   char     *szTmp = szSpaceReq;
   char     szTmpBuf[128];
   char     *pszFillKiller;
   char     szProf[MAX_PROF_LINE_LEN];
   char     szSect[MAX_PROF_LINE_LEN];
   char     *pszGroups[MAX_OUTPUT_LINES];
   char     szGroupNames[MAX_OUTPUT_LINES][80];
   int      iDrvSpec;
   int      iCount, i, j, ii, iGroupCopied;
   int      iKey;

   struct OptDesctag
   {
      char  *szName;
      char  *szFullName;
      int   iPriority;
      long  lSize;
      long  lFlag;
   } OptSave,
     OptDesc[] =   { {"apps","Windows Accesories",0,0,AIF_ACCESSORIES},
                     {"games","Windows Games",0,0,AIF_GAMES},
                     {"scrs","Windows Screen Savers",0,0,AIF_SCREEN_SAVERS },
                     {"bmps","Background Bitmaps",0,0,AIF_BITMAPS},
                     {"readme","Readme Files",0,0,AIF_READMES},
                     {NULL,NULL,0,0,0} };

#define OPT_SIZE sizeof(OptSave)

   /* Initialize array of pointers to strings with displayable info */

   for(i=0; i < MAX_OUTPUT_LINES; i++)
   {
      szGroupNames[i][0] = '\0';
      pszGroups[i] = szGroupNames[i];
   }

   /* First entry is space required, second - disk where we search  */
   strcpy(szGroupNames[0],"8,000,000");
   strcpy(szGroupNames[1],"C:");

   lVer = fnGetWinver(szPath);

   if (LOWORD(lVer) == WINDOWS_310) {
      // for 3.1 over 3.1 we only need a little bit of space

      lRequiredMin = lRequiredMax = 500000;	// .5 megs
      strcpy(szSpaceReq,"500,000");

   } else {

      // First, build the profile string based on the type of install.

      if ( iType == NETADMIN )
         strcpy(szProf, "netadmin");
      else if ( iType == NETADMUPD )
         strcpy(szProf, "netadminupd");
      else
      {
         if ( iType == NEWINST )
            strcpy(szProf,"new");
         else
         {
            strcpy(szProf,"upd");
            if ( iType == UPD2X )
               strcat(szProf,"2x");
            else
               strcat(szProf,"3x");
         }

         if ( gbIs386 )
            strcat(szProf,"386");
         else
            strcat(szProf,"286");

         if ( bIsNetSetup )
            strcat(szProf,"net");
         else
            strcat(szProf,"full");
      }
      infGetProfileString(NULL,DATA,szProf,szTmpBuf,sizeof(szTmpBuf));
      if ( infParseField(szTmpBuf,1,szSpaceReq,sizeof(szSpaceReq)))
         lRequiredMax = atol(szSpaceReq);   /* Convert to long int for compare */
      if ( infParseField(szTmpBuf,2,szSpaceMin,sizeof(szSpaceMin)))
        {
          lRequiredMin = atol(szSpaceMin);   /* Convert to long int for compare */
          szTmp = szSpaceMin;
        }
      else
          lRequiredMin = lRequiredMax;
   }

   if ( szPath[1] == ':' ) {         /* if drive spec attached to path */
      iDrvSpec = szPath[0];          /* Grab the drive spec    */
      iDrvSpec = toupper(iDrvSpec);
      iDrvSpec -= '@';       /* convert to volume spec, 1=A, 2=B, 3=C ect. */
   }
   else {
      iDrvSpec = GetCurrentDrive();       /* Get current drive */
      ++iDrvSpec;                         /* inc because A=1 not A=0 */
   }
   lAmount = DosDiskFreeSpace(iDrvSpec);  /* Get free space on drive */

   if ( lAmount >= lRequiredMax )     /* Check amount aginst requirement */
      return TRUE;
   else if ( lAmount <= lRequiredMin )
   {
      if ( bDisplay )
      {
         fnPaintErrorText(FreeSpaceFailure, &szTmp, NON_FATAL, EnterOpt, ExitOpt, 0);
         return FALSE;
      }
   }

   /* If we called function just to check if there is enough room on disk
      we return FALSE if there no room for maximum setup
      */

   if ( !bDisplay )
      return FALSE;

   /* Amount of space found is between min and max */
   lOptAmount = lAmount - lRequiredMin ;

   /* Now we have to determine which optional sections we will not set up
      based on their relative priorities and total sizes
      */

   /* Read and count optional sections. We will also sort elements by its
      priority
      */

   iCount = 0;
   while ( OptDesc[iCount].szName )
   {
      strcpy(szSect,"win.");
      strcat(szSect,OptDesc[iCount].szName);       /* Section name      */

      OptDesc[iCount].lSize =
       infGetProfileString(NULL,szSect,"diskspace",szTmpBuf,15) ? atol(szTmpBuf):
                                                               0;

      OptDesc[iCount].iPriority =
       infGetProfileString(NULL,szSect,"priority" ,szTmpBuf,15) ? atoi(szTmpBuf):
                                                               99;

      /* If that is not very first element - we will try to insert
         it into the propriet place. Doing that we will achieve sorting order.
         Appropriet place is the first where priority previous less that
         priority current
         */

      if ( iCount > 0 )
      {
        memcpy(&OptSave,&OptDesc[iCount],OPT_SIZE);

        for( j=iCount-1;
             j>=0 , OptDesc[j].iPriority > OptSave.iPriority ;
             j--)
           memcpy(&OptDesc[j+1],&OptDesc[j],OPT_SIZE);

        /* Now j should be index of element after which we need to insert */
        j++;

        /* We don't want to insert on the same place                      */
        if ( j != iCount )
          memcpy(&OptDesc[j],&OptSave,OPT_SIZE);

      }

      iCount++;

   } /* end while */

   /* Now we will decide which groups we will not copy. We count groups
      from the beginning (highest priority) until total size will be
      over existing free disk space. For copied groups we set appropriate
      flag in result flag variable. We will then pass this variable to the
      Win part of setup.
      */

   lOptions = 0L;

   for ( j=0, lSum = 0L ;j < iCount ; j++ )
   {
      lSum+=OptDesc[j].lSize;
      if ( lSum > lOptAmount )
         break;
      lOptions |= OptDesc[j].lFlag;
   }

   if ( j >= iCount )
      return TRUE;                /* By some reasons we have enough space */
                                  /* for all groups.                      */
   glPassedOptions = lOptions;

   /* Now because we need different screens for different setups we will
      prepare partial install list for QUICK install
      */

   CLEARSCREEN(STDWINDOWCOLOR);
   fnDrawStandardFooter(STDFOOTERTEXTCOLOR,CtoContinue,EnterToExit,NULL);

   /* Fill out first two elements of substitute array - size and drive */
   sprintf(szTmpBuf, "%-10ld", lRequiredMax);
   strcpy(pszGroups[0], szTmpBuf);

   /* Remove trailing white space from bytes required. */
   pszFillKiller = pszGroups[0];
   while (ISDIGIT(*pszFillKiller))
      pszFillKiller++;
   *pszFillKiller = '\0';

   szTmpBuf[0]=(char)(iDrvSpec + '@');
   szTmpBuf[1]=':';
   szTmpBuf[2]='\0';
   strcpy(pszGroups[1], szTmpBuf);

   if (gInstallMode == QUICK)
   {
      /* Now we have j pointed to the first group which will not be copied */
      /* We can show info screen which warn user about situation           */

      iGroupCopied = j ;
      ii = 2;                 /* Index to subst strings. */

      while (j < iCount)
      {
         sprintf(szTmpBuf, "  %-30s %10ld ", OptDesc[j].szFullName,
                 OptDesc[j].lSize);
         strcat(szTmpBuf, szBytes);
         strcpy(pszGroups[ii], szTmpBuf);
         ii++;
         j++;
      }
      fnDrawInfoText(LowDiskMemory, pszGroups, &StdColors);

   } /* End if QUICK install */
   else
      /* For Full Install and Auto Install we just show screen. */
      fnDrawInfoText(LowDiskMemoryShort, pszGroups, &StdColors);

   fnFlushKeys();

   iKey = fnMyGetc();

   while (TRUE)
   {
      if (toupper(iKey) == ContinueChar )
         return TRUE;

      if (iKey == F3 || iKey == ENTER)
         fnPaintErrorText(WindowsNotInstalled, NULL, NON_FATAL, EnterOpt,
                          ExitOpt, 0);

      iKey = fnMyGetc();
   }
}

/* BOOL ChkValidDir(szInstPath);
 *
 * Function checkes validity of szSetupPath. Assures the following
 * conditions are met:
 *
 * szSetupPath must be FULLY qualified.
 * szSetupPath must either exist or the creation must not fail.
 *
 * ENTRY: szSetupPath - Destination path, check for validity.
 *
 * EXIT:  BOOL - True = Dest path valid, FALSE = Dest path invalid.
 *
 */
BOOL ChkValidDir(szInstPath)
char    *szInstPath;
{
   int      iCurDrv;
   int      iTmpDrv;
   char     *szDpath;
   char     *szFQP;
   char     szTmpBuf[MAXPATHLEN];
   char     szFullyQualified[MAXPATHLEN];

   szDpath = szInstPath;
   szFQP = szFullyQualified;

   /* First, assure we have a drive volume qualifier. */

   if ( szDpath[1] != ':' ) {
      DosCwd(szTmpBuf);
      strncpy(szFQP,szTmpBuf,2);
   }
   else {
      strncpy(szFQP,szDpath,2);
      szDpath += 2;
   }
   szFQP[2] = '\0';

   /* Second, make sure the drive spec is a local fixed disk ! */

//   if ( DosRemoveable(szFQP[0]) ) {
//      fnPaintErrorText(MakeDirFailed,NULL,NON_FATAL,EnterOpt,ExitOpt,0);
//      return FALSE;
//   }

   /* Third, make sure were qualified from the root of the drive. */

   if ( *szDpath != '\\' ) {
      iCurDrv = GetCurrentDrive();
      iTmpDrv = ((szFullyQualified[0] & 0xdf) - 0x41);
      SetCurrentDrive(iTmpDrv);
      if ( GetCurrentDrive() != iTmpDrv ) {
	 fnPaintErrorText(MakeDirFailed,NULL,NON_FATAL,EnterOpt,ExitOpt,0);
	 return FALSE;
      }
      DosCwd(szTmpBuf);
      SetCurrentDrive(iCurDrv);
      strcat(szFQP,(szTmpBuf+2));
   }
   else
      szDpath = OFFSET(AnsiNext(szDpath));

   /* Now, we can start parsing the path typed by the user. */

   while ( *szFQP )   /* Seek end of fully qualified path buffer. */
       szFQP = OFFSET(AnsiNext(szFQP));

   if ( *(szFQP-1) != '\\' ) {
     *szFQP = '\\';
     szFQP = OFFSET(AnsiNext(szFQP));
   }

   while ( *szDpath ) {
      if ( *szDpath == '.' ) {
	 if ( *(szDpath+1) == '\\' )
	    szDpath += 2;
	 else if ( *(szDpath+1) == '.' ) {
	    szFQP -= 2;
	    while ( *szFQP != '\\' )
	       --szFQP;
	    szDpath += 3;
	    ++szFQP;
	 }
	 else
	    *szFQP++ = *szDpath++;
	 if ( szFQP < szFullyQualified + 3 )
	    return FALSE;
      }
      else
	 *szFQP++ = *szDpath++;
   }
   *szFQP = '\0';

   if (! ValidDirSegment(szFullyQualified) ) {
      fnPaintErrorText(MakeDirFailed,NULL,NON_FATAL,EnterOpt,ExitOpt,0);
      return FALSE;
   }

   if (!DosValidDir(szFullyQualified)) {
      if (!DosMkPath(szFullyQualified)) {     /* if not, make the path. */
	 fnPaintErrorText(MakeDirFailed,NULL,NON_FATAL,EnterOpt,ExitOpt,0);
	 return FALSE;
      }
   }

   strcpy(szInstPath,szFullyQualified);
   return TRUE;
}

void FAR PASCAL farstrcat(LPSTR dst, LPSTR src)
{
   while (*dst)
      ++dst;

   while (*src)
      *dst++ = *src++;

   *dst = 0;
}

/* fnValidChar
 *
 * ENTRY: ch              - 16 bit key code.
 *        bIsPath         - whether character is for use in pathname.
 *        bRefuseExtChars - Don't allow extended characters (> 127).
 *            
 * EXIT: True or false depending on whether key code is a valid char that
 *       can be used in a path or filename specification OR UserName or
 *       CompanyName (for setup /A).
 *
 * WARNING:
 *
 */  
BOOL fnValidChar(unsigned ch, BOOL bIsPath, BOOL bRefuseExtChars)
{
   if (!bIsPath && (ch == ' '))
      return TRUE;

   if ( ch < '!'   ||
        ch == '\"' ||
        ch == '*'  ||
        ch == '+'  ||
        ch == '['  ||
        ch == ']'  ||
        ch == '`'  ||
        ch == '|'  ||
        ( ch >= ';' && ch <= '?' ) ||
        (bRefuseExtChars && ch > 0x7f) )
      return FALSE;

   return TRUE;
}

#ifdef DEBUG

extern TEXTLINE AssertFailure[];

/* FAR _Assert(char*,int);
 *
 * Called as a result of an assertion failure. Will print out an error
 * dialog containing the file and line number of where the assertion failure
 * occured.
 *
 * ENTRY: Only from an assertion failure.
 * EXIT : Fatal Error (exit to dos).
 *
 */
FAR _Assert(char *szFile, int line)
{
   char  PrintableBuff[25];
   char  *szTmp;

   szTmp = PrintableBuff;

   sprintf(PrintableBuff,"%s : %d",szFile,line);
   fnPaintErrorText(AssertFailure,&szTmp,NON_FATAL,EnterOpt,ExitOpt,0);
   return 0;
}

#endif
