/***************************************************************************

MODULE: dsuUVCD.c -- USER VERIFICATION / COPY DISINCENTIVE


   Copyright (C) Microsoft, 1990

HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/8/90     Created

   PAK               12/30/90    Added code for dealing with previously
                                 used installation disks.  If previously
                                 used disks are detected, the user and
                                 company name are extracted from SETUP.INI
                                 for insertion into Shell.DLL


***************************************************************************/
#include <string.h>
#include <stdio.h>
#include <io.h>
#include <dos.h>
#include <fcntl.h>
#include <share.h>

#define LIB             /* for DOS version of lZEXPAND.H */
#include <lzexpand.h>

#include "dsu_hdr.h"  // standard header for DOS portion of setup

//
// PRIVATE definitions
//
#define  FIRST_TIME        TRUE
#define  NOT_FIRST_TIME    FALSE
#define  MAX_FILES_ON_DISK 40

void     PromptForUserInfo(char *, char *);
void     ExpandDiskToNet(OHANDLE, OHANDLE, int);
BOOL     DiskAlreadyCopied(char *, int);
void     PromptForDisk(char *, int);
void     DoUserVerification(char *, char *, char *, char *);
void     EndNetAdminSetup(void);
void     PaintEditField(LPTEXTLINE, char *);
unsigned fnNetNotInUse(char szNetPath[]);

/***************************************************************************

CopyFilesToNet
--------------

DESCRIPTION:

   This procedure will take the network administrator through all the steps
   neccessary to copy all windows files to a network directory.  This will
   then allow individual network users to install of the net either as a
   network setup or as a full-blown user.

   This procedure will also implement the user verification scheme that
   will write back to the installation disks to mark the disks as
   previously used.  The SHELL.DLL file will also be marked with a user
   and a company name that will identify the particular copy of Windows.

   The windows files are decompressed as they are copied.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/7/90     Created

***************************************************************************/
void CopyFilesToNet(char *pszWelcome)
{
   PINF     pinf;

   unsigned uKey = 0;
   int      i, iSetupIniDiskNum;
   int      iNumDisks = 1;

   char     szUserName[MAX_NAME_LENGTH];
   char     szOrgName[MAX_NAME_LENGTH];
   char     szSetupIni[MAX_FILE_SPEC]; // MAX_FILE_SPEC = 15
   char     szNetDir[MAXPATHLEN]; // MAXPATHLEN = 64
   char     szSourcePath[MAXPATHLEN];
   char     szUserExe[MAXPATHLEN+MAX_FILE_SPEC]; // 64  + 15
   BOOL     bDestOK = FALSE, bMungeSetupIni = FALSE;

   OHANDLE  ohSourcePath = 0;

   int        hWinver;                 // Storage for file handle.
   char       szBuf[MAXFILESPECLEN];   // Temp path construction area.

   *szNetDir = 0;
   *szUserName = 0;
   *szOrgName = 0;

   //
   // Find out how many disks are involved
   //
   pinf = infFindSection(NULL,DISK_SECT);
   while (pinf = infNextLine(pinf))
      iNumDisks++;
 
   //
   // Initialize SourcePath to where Setup.exe is found.
   //
   ohSourcePath = gohDiskPath;

   CLEARSCREEN(STDWINDOWCOLOR);
   fnDrawInfoText(NetAdminWelcome,&pszWelcome,&StdColors);
   PutAxAyCh(STATUSX,24,SepChar,ISABLACKONWHITE);
   fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,HelpOpt,ExitOpt,NULL);
 
   fnFlushKeys();

   while ( uKey != ENTER )
   {
      uKey = fnMyGetc();
      
      if ( uKey == ENTER )
      {
         PromptForUserInfo(szUserName, szOrgName);

         // Prompt for destination directory
         CLEARSCREEN(STDWINDOWCOLOR);
         fnDrawInfoText(GetNetDirectory,NULL,&StdColors);
         fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,HelpOpt,
                                                            ExitOpt,NULL);
         while ( !bDestOK )
         {
            fnEditor(GetNetDirectory,NetPathHelp,szNetDir,NO_ESC_OPT,TRUE,FALSE);
            if (bDestOK = ChkValidDir(szNetDir) == TRUE)
            {
               strcpy(szBuf,szNetDir);
               catpath(szBuf,gszWinVerNotExe);
               if ((hWinver = FOPEN(szBuf)) != -1) /* Does WINVER. exist? */
               {  /* doing upgrade of netadmin setup */
                  FCLOSE(hWinver);
                  if (bDestOK = fnCheckFreeSpace(szNetDir,NETADMUPD,TRUE))
                     bDestOK = ((uKey = fnNetNotInUse(szNetDir)) == ENTER);
               }
               else /* doing fresh netadmin setup */
                  bDestOK = fnCheckFreeSpace(szNetDir,NETADMIN,TRUE);
            }
         }
      }
      else if ( uKey == F3 )
         fnPaintErrorText(CopyNotComplete,NULL,
                          NON_FATAL,ExitOpt,EnterOpt,0);
      else if ( uKey == F1 )
         fnHelp(NetWelcomeHelp,NULL);           /* Give'em some help ! */
   }

   // Update destination in our global list
   PATH2OBJECT(gohSetupPath,szNetDir);

   //
   // get setup.ini name and location
   //
   // [user] section looks like this --> 2:setup.ini
   //
   if ((pinf = infFindSection(NULL,USER_SECT)) == 0)
   {
      char *sptr=SERR_016;
      fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
   }

   if (*pinf == 0)
      // this will exit
   {
      char *sptr=SERR_017;
      fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
   }

   iSetupIniDiskNum = *pinf - '0';

   if (*(pinf+2) == 0)
      // this will exit
   {
      char *sptr=SERR_018;
      fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
   }

   /* If there is a second field on [user] line in setup.inf do not
      munge setup.ini. Use szSetupIni, its convenient. */
   *szSetupIni = '\0';
   infParseField(pinf, 2, szSetupIni, sizeof(szSetupIni));
   if ( lstrlen(szSetupIni) == 0 )
      bMungeSetupIni = TRUE;

   infParseField(pinf+2, 1, szSetupIni, sizeof(szSetupIni));

   //
   // Copy first disk to net (don't have to prompt since it is obviously
   // in drive already)
   //
   ExpandDiskToNet(gohSetupPath, ohSourcePath, 1);

   //
   // Copy remaining disks; when disk with setup.ini is inserted, do
   // user verification
   //
   for ( i=2 ; i <= iNumDisks ; i++ )
   {
      OBJECT2PATH(ohSourcePath,szSourcePath);

      if ( DiskAlreadyCopied(szSourcePath, i) )
         continue;

      PromptForDisk(szSourcePath, i);
      PATH2OBJECT(ohSourcePath,szSourcePath);

      if ( (i == iSetupIniDiskNum) && bMungeSetupIni )
         DoUserVerification(szSourcePath, szSetupIni, szUserName, szOrgName);

      ExpandDiskToNet(gohSetupPath, ohSourcePath, i);
   }

   CLRALLFOOTER(STDFOOTERCOLOR);
   CLEARSCREEN(STDWINDOWCOLOR);
   fnDrawInfoText(WaitPersonalization,NULL,&StdColors);

   // Form fully qualified pathname to where SHELL.DLL is on the net.
   OBJECT2PATH(gohSetupPath, szUserExe);
   catpath(szUserExe, USER_EXE);

   RemoveReadOnlyAttribute(szUserExe);
   if (!MungeShellDll(szNetDir, szUserName, szOrgName))
      fnPaintErrorText(CantModifyShellDll,NULL,NON_FATAL,ExitOpt,
                                                         EnterOpt,0);
   AddReadOnlyAttribute(szUserExe);

   // finished NetAdmin Setup, Close Up
   fnFlushKeys();
   CLEARSCREEN(STDWINDOWCOLOR);
   fnDrawInfoText(NetAdminComplete,NULL,&StdColors);

   // Wait for any key to exit
   uKey = fnMyGetc();

   fnFinished();
}

/***************************************************************************

fnNetNotInUse
---------------

DESCRIPTION:  Only called for NETADMIN setup.  Just asks for confirmation
   that the destination directory is not currently in use.  Returns the
   key that terminated the dialog: either ENTER or ESC.

HISTORY:

   Modified by:      Date:       Comment:

   MDW               10/19/90    Created


***************************************************************************/
unsigned fnNetNotInUse(char szNetPath[])
{
   unsigned uReturnKey;
   fnSaveScreen();
   CLEARSCREEN(STDWINDOWCOLOR);

   fnDrawInfoText(PromptNetAdminVfy,NULL,&StdColors);
   fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,EscOpt,NULL);

   fnFlushKeys();

   uReturnKey = fnMyGetc();

   while ( (uReturnKey != ENTER) && (uReturnKey != ESC) )
      uReturnKey = fnMyGetc();

   CLRSTDFOOTER(STDFOOTERTEXTCOLOR);

   fnRestoreScreen();
   return(uReturnKey);
}


/***************************************************************************

ExpandDiskToNet
---------------

DESCRIPTION:

   This procedure will copy all files that are contained in a given location
   (disk or directory) to the directory entered by the network administrator.
   Before the copying is done the number of files at the given location are
   counted to enable use of the gas gauge.

   Each file is copied individually (passed to FileCopy as a fully qualified
   pathname).  Before being passed to FileCopy, the nature of the file is
   determined.  If the file is found to be a compressed file, its name is
   converted to its expanded version by extracting from the header of the
   compressed file the character that the underscore (_) character has
   replaced.  The name of the expanded file is passed to FileCopy who will
   then look for the compressed version of the file to copy.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/9/90     Created

   PAK               1/30/91     After file is copied over to net it's
                                 attribute is set to Read Only.

***************************************************************************/
void ExpandDiskToNet(OHANDLE ohTo, OHANDLE ohFrom, int iDiskNum)
{

   FCB   fcb;
   FILE_NODE_TAG FileStruct;
   LHANDLE lhFileList;

   char  *pszName;
   char  szFile[MAXPATHLEN+MAX_FILE_SPEC]; // 64  + 15
   char  szPath[MAXPATHLEN+MAX_FILE_SPEC]; // 64  + 15
   char  szTempName[MAX_FILE_SPEC]; 
   char  szDiskDesc[MAX_INF_LINE_LEN];
     
   int   iNumFilesToCopy = 0;
   int   i;
      
   PINF  pinf;


   // get disk description from setup.inf
   pinf = infFindSection(NULL, DISK_SECT);
   for (i = 1 ; i < iDiskNum ; i++)
      pinf = infNextLine(pinf);
   infParseField(pinf, DISKS_DESC_FLD, szDiskDesc,MAX_DESC_LEN);

   CLEARSCREEN(STDWINDOWCOLOR);
   pszName = szDiskDesc;
   fnDrawInfoText(NetCopyingFiles, &pszName, &StdColors);
   fnDrawStandardFooter(STDFOOTERTEXTCOLOR, ExitOpt, NULL);

   lhFileList = GLCreateList(MAX_FILES_ON_DISK ,sizeof(FILE_NODE_TAG), GL_FILES);
   AssertF(lhFileList);

   /*
    * Go through all files on the source path and add them to the copy list.
    */
   OBJECT2PATH(ohFrom,szFile);
   strcpy(szPath,szFile);
   catpath(szPath,"*.*");

   szTempName[0] = (char) (iDiskNum + '0');
   szTempName[1] = ':';
   szTempName[2] = '\0';

   // Now because we don't have callback yet - no use in ESC option
   // in INT24 handler

   gbNotUseEsc = TRUE;

   DosFindFirst(&fcb, szPath, ATTR_FILES);
   do
   {
      /* user want to abort installation ??? */
      if (fnMyLookc() == F3)
         fnPaintErrorText(CopyNotComplete,NULL,
                          NON_FATAL,EnterOpt,ExitOpt,0);

      /* Increment counter                           */
      iNumFilesToCopy++;

      strcpy(FileStruct.szSourceFileName,fcb.szName);

      /* Form fully qualified source file name       */
      catpath(szFile,fcb.szName);
      GetExpandedName(szFile, szFile);
      strupr(szFile);

      /* We put expanded name as source name for correct
       * displaying in status bar                    */
      
      szTempName[2] = '\0';
      strcat(szTempName,FileName(szFile));

      strcpy(FileStruct.szSourceFileName,szTempName);
      strcpy(FileStruct.szDestFileName,szTempName);

      /* Fill oher fields of file object             */
      FileStruct.ohDestPath = ohTo;
      FileStruct.ohSourcePath = ohFrom;
      FileStruct.ohInfFile = gohSetupInf;

      /* We want to have all files read-only         */
      FileStruct.wFlags = GLF_SET_READ_ONLY;

      AssertE(GLAddObject(lhFileList,(LPSTR) &FileStruct));

      fnTruncFN(szFile);

   } while (DosFindNext(&fcb));

   // Restore ESC in INT24 handler
   gbNotUseEsc = FALSE;

   // Start Copying
   InitGasGauge(iNumFilesToCopy);

   InstallFileList(lhFileList,
                   GetPathListHandle(),
                   ohFrom,
                   ohTo,
                   CopyStatus,
                   FC_CALLBACK_WITH_VER);

   GLDestroyList(lhFileList);

   // clear the status line 
   CLRSTDSTATUS(STDFOOTERCOLOR);

   return;
}

/***************************************************************************

DiskAlreadyCopied
-----------------

   This procedure will determine if the files from the given disk have
   already been copied.  This is to determine if a Net Admin has copied
   all the files from the install disks into a single directory on a
   network before running setup /a.

ENTRY:   pszPath - Location where files have previously been copied from.
         iDiskNum - Number of next disk to copy.

EXIT:    BOOL - TRUE if files from iDiskNum have already been copied,
                FALSE otherwise.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               1/6/92      Created

***************************************************************************/
BOOL DiskAlreadyCopied(char *pszPath, int iDiskNum)
{
   int   i;
   PINF  pinf;
   char  szLabelFullPath[MAXPATHLEN + MAX_FILE_SPEC];
   char  szLabelFile[MAX_FILE_SPEC];

   // get disk profile line from setup.inf
   pinf = infFindSection(NULL, DISK_SECT);
   for (i = 1 ; i < iDiskNum ; i++)
      pinf = infNextLine(pinf);
   infParseField(pinf, DISKS_LABEL_FLD, szLabelFile, sizeof(szLabelFile));

   strcpy(szLabelFullPath, pszPath);
   catpath(szLabelFullPath, szLabelFile);

   return ( FindAnyFile(szLabelFullPath) );
}
/***************************************************************************

PromptForDisk
-------------

DESCRIPTION:

   This procedure prompts for a location where given files (to be copied)
   can be found. The prompt is initialized to where the last files were
   found.  If this is first time that this procedure is called, the location
   is initialized to where setup.exe is found.  When the user tells setup
   where to find given files (*.*) this procedure will check that a label
   file is present at the location before returning.  This label file takes
   the form of DISKX and does not contain any information other than its
   name.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/10/90    Created

***************************************************************************/
void PromptForDisk(char *szPath, int iDiskNum)
{
   int      i,iDiskChar;
   BOOL     bCorrectDisk = FALSE;
   FCB      fcb;
   char     szLabelFullPath[MAXPATHLEN + MAX_FILE_SPEC]; // 64 + 15
   char     szLabelFile[MAX_FILE_SPEC];   // 15
   PINF     pinf;
   char     szDiskDesc[MAX_INF_LINE_LEN];
   char     *szPtr;

   // get disk description from setup.inf
   pinf = infFindSection(NULL, DISK_SECT);
   for (i = 1 ; i < iDiskNum ; i++)
      pinf = infNextLine(pinf);
   infParseField(pinf, DISKS_DESC_FLD, szDiskDesc,MAX_DESC_LEN);
   infParseField(pinf, DISKS_LABEL_FLD, szLabelFile,sizeof(FILESPEC));

   //
   // convert disk integer to character: 0 .. X --> 0 .. 9,A,B,C ...
   //
   iDiskChar = iDiskNum < 10 ? iDiskNum + '0' : iDiskNum - 10 + 'A';

   do
   {
      fnPromptDisk(iDiskChar, szPath);
      strcpy(szLabelFullPath, szPath);
      catpath(szLabelFullPath, szLabelFile);

      CLEARLINE(DISKVERIFYLINE,STDTEXTCOLOR);

      szPtr = szLabelFullPath;
      fnDrawInfoText(NetVerifyingDisk,&szPtr,&StdColors);
      bCorrectDisk = DosFindFirst(&fcb, szLabelFullPath, ATTR_FILES);

      CLEARLINE(DISKVERIFYLINE,STDTEXTCOLOR);
   }
   while (!bCorrectDisk);
}



/***************************************************************************

DoUserVerification
------------------

DESCRIPTION:

   This procedure determines if the installation disks have been used
   previously by looking for the setup.ini file.  If the file has been
   modified in any way, a copyright warning is displayed and setup.ini
   is not modified.  If setup.ini is found to be the original version,
   the user is prompted to enter his name (or group name) and the name of
   his company.  This information along with the date is then encrypted
   and written to setup.ini so that when other installations are attempted
   from these disks, a copyright warning is issued.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/10/90    Created

   PAK               12/30/90    Added code for dealing with previously
                                 used installation disks.  If previously
                                 used disks are detected, the user and
                                 company name are extracted from SETUP.INI
                                 for insertion into Shell.DLL

***************************************************************************/
void DoUserVerification(char *szSourcePath, char *szSetupIni,
                        char *szUserName, char *szOrgName)
{
   int      iFH;
   unsigned uIniFileState;
   char     szFullPathSetupIni[MAXPATHLEN + MAX_FILE_SPEC];

   if ( !DosRemoveable(*szSourcePath) )
      return;

   // Build fully qualified pathname of where SETUP.INI should be
   strcpy(szFullPathSetupIni, szSourcePath);
   catpath(szFullPathSetupIni, szSetupIni);
 
   // Try and open SETUP.INI
   iFH = open(szFullPathSetupIni, O_RDONLY | O_BINARY | SH_DENYWR);

   if (iFH == -1)
      return;

   /* if we get to here setup.ini is opened for read. */
   uIniFileState = IsOriginalSetupIni(iFH, szUserName, szOrgName, FALSE);

   /* If SETUP.INI is in its original form we will insert the user
      information which the netadmin entered originally. */
   if (uIniFileState == IS_ORIGINAL_INI)
   {
      // Now try and open setup.ini for writing,  we might as well
      // find out now if setup.ini is read_only. this does not
      // determine whether the diskette that setup.ini is on, is
      // write protected
      //
      close(iFH);

      iFH = open (szFullPathSetupIni, O_RDWR | O_BINARY | SH_DENYRW);

      if (iFH == -1)
      {
         /* DosSetFileNormal returns Non-Zero Error. */
         if ( DosSetFileNormal(szFullPathSetupIni) )
            return;

         // Now that we've changed the mode we should be able to open
         iFH = open (szFullPathSetupIni, O_RDWR | O_BINARY | SH_DENYRW);

         // But if we can't : I GIVE UP
         if (iFH == -1)
            return;
      }
      while (!MungeSetupIni(szFullPathSetupIni, &iFH, szUserName, szOrgName))
         fnPaintErrorText(SetupIniWriteProtect,NULL,NON_FATAL,
                          EnterOpt, ExitOpt,0);
   }
#pragma message("Should close SETUP.INI in MungeSetupIni")
   /* If user exits from error message box setup.ini file will remain open. */
   close(iFH);
}

/***************************************************************************

PromptForUserInfo
-----------------

DESCRIPTION:

   This procedure will prompt the user for his name (or his group name) and
   the name of his organization.  Once these have been entered the user is
   asked to verify them since once they are set they cannot be modified.
   The user is not allowed to enter a blank string for either the user name
   or the company name.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/12/90    Created

***************************************************************************/
void PromptForUserInfo(char *szUserName, char *szOrgName)
{
   unsigned uKey = 0;
   BOOL     bUserInfoOK = FALSE;
   BOOL     bUserNameOK = FALSE;
   BOOL     bOrgNameOK = FALSE;
   char     *Names[2];

   while ( !bUserInfoOK )
   {
      CLEARSCREEN(STDWINDOWCOLOR);
      fnDrawInfoText(NetUserInfo1,NULL,&StdColors);
      PaintEditField(NetUserInfo1, szUserName);
      PaintEditField(NetUserInfo2, szOrgName);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR,HelpOpt,ExitOpt,NULL);
   
      while ( !bUserNameOK )
      {
         fnEditor(NetUserInfo1,SysAdminUserInfoHelp,szUserName,NO_ESC_OPT,FALSE,FALSE);
         StripSpaces(szUserName);
         bUserNameOK = (BOOL)*szUserName;
      }
      while ( !bOrgNameOK )
      {
         fnEditor(NetUserInfo2,SysAdminUserInfoHelp,szOrgName,NO_ESC_OPT,FALSE,FALSE);
         StripSpaces(szOrgName);
         bOrgNameOK = (BOOL)*szOrgName;
      }

      Names[0] = szUserName;
      Names[1] = szOrgName;

      CLEARSCREEN(STDWINDOWCOLOR);
      fnDrawInfoText(UserInfoVerify2,Names,&BrightColors);
      fnDrawInfoText(UserInfoVerify1,NULL,&StdColors);
      fnDrawStandardFooter(STDFOOTERTEXTCOLOR,EnterOpt,HelpOpt,ExitOpt,NULL);

      fnFlushKeys();

      while ((uKey != ENTER) && (uKey != ESC))
      {
         uKey = fnMyGetc();
         if ( uKey == ENTER )
            bUserInfoOK = TRUE;
         
         else if ( uKey == F3 )
            fnPaintErrorText(CopyNotComplete,NULL,
                             NON_FATAL,ExitOpt,EnterOpt,0);
         else if ( uKey == F1 )
            fnHelp(SysAdminUserInfoVerifyHelp,NULL);
      }

      // reset uKey
      uKey = 0;

      //
      // reset these in case user decides to change them
      //
      bUserNameOK = FALSE;
      bOrgNameOK = FALSE;
   }
}

/***************************************************************************

PaintEditField
--------------

DESCRIPTION:

   This procedure will draw the edit line from an info page wtih an edit
   line.  This procedure is necessary when there is to be more than one
   edit field on a given page of info.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               12/7/90     Created

***************************************************************************/
void PaintEditField(LPTEXTLINE lpEditScr, char *szName)
{
   unsigned char far *lpEditLine;
   unsigned short i = 0; // text screen line counter
   BYTE           x;     // X coordinate
   BYTE           y;     // Y coordinate
   BYTE           size;  // Size of edit box, X coordinate only since
                         //   edit boxes can be one line only

   while (*(lpEditScr[i].line) != editStart)
      ++i;

   // We've found the edit box line, now get size, x coordinate,
   // y coordinate and size of edit box.

   lpEditLine = lpEditScr[i].line;
   x = (BYTE)(lstrchr((lpEditScr[i].line),editLeft) - lpEditLine);
   y = (lpEditScr[i].y);
   size = (BYTE)(lstrchr((lpEditScr[i].line),editRight) - lpEditLine);
   size -= x; 
   x += (lpEditScr[i].x);
   --x;

   // Increment past the '$' edit field indicator.
   ++lpEditLine;   
   
   // Write out Text contained on edit line
   TextOutAbs(lpEditScr[i].x,lpEditScr[i].y,
              lpEditLine,lstrlen(lpEditLine),STDTEXTCOLOR);
   
   // Draw Edit Field
   for ( i = x; i <= size+x; ++i)
      PutAxAyCh((BYTE)i,y,' ',EDITFIELDCOLOR);

   // write out text pointed to by szName
   TextOutAbs(x, y, szName, strlen(szName), EDITFIELDCOLOR);        
}
