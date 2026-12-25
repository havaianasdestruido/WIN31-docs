/*
 * dsuupgrd.c   contains functions used for old win upgrade type installation
 * Mike Colee
 * Copyright (C) Microsoft, 1989
 * March 15, 1989
 *
 *  Modification History:
 *
 *  06/19/91 VS  Added functions for performing smart upgrade
 *
 *  3/15/89  MC  New.
 *
 */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>   /* for null def ect. */
#include <dos.h>
#include <fcntl.h>
#include "dsu_hdr.h" // standard header for DOS portion of setup

/* Globals */

extern int giQMax;
extern char gszQMaxVxD[];

BOOL gbClonedSpartPar = FALSE;   // Flag indicating whether or not we're
                                 // sharing an SPART.PAR SwapFile description
                                 // file with another Windows 3.x
                                 // installation.

static PSTR pszSpartPar = "spart.par"; // SwapFile description file name.

/* Names for files which we replace in lanman 2.0 directory
 * include old and new names
 */

static struct
         {
            char  *pszCopyName;
            char  *pszFileName;
            char  *pszBackupName;
         }
         UpdNames[] = {{"netapi20.dll", "netapi.dll","netapi.bak"},
                       {"pmspl20.dll" , "pmspl.dll" ,"pmspl.bak"},
                       {"winpopup.exe", "winpopup.exe","winpopup.bak"},
                       {NULL,NULL,NULL}};     
 
/* Statically initialize the list of files that will be MOVED during the
   up-grade process. Add or remove items from this list at will, just make
   sure the list is null terminated ! (Wildcards accepted in list) */

char  *szFileMoveList[] = {
"*.fon",
"*.drv",
NULL };

BOOL TranslateOldNames(PSYSINFTYPE pGI, unsigned Func_ID, PINF pInf);
extern BOOL fnAddANetVXD(PNETWORKTYPE , char * );

/* Local Function Prototypes */

void fnMoveFileList(char(*)[FILEMAX], char*, char*, BOOL);
void fnCopyFileAndDepends(PINF pinf, char *szDest);
void fnUpdateFiles(char *szSectName);
BOOL fnTranslateName(PINF , char *, BOOL);
BOOL IsImportedName(PINF,PSTR);
void fnDoIniUpdating(char *szInstPath);
static BOOL CopySpartPar(PSTR, PSTR);
void DoQMaxFinalActions(void);
void UpdateQMaxFile(char *);

/* void fnMakeFileList(szPath char*, szFileList char**);
 *
 * This function will create a list of pointers to filenames of specific
 * types. For example, I'm using it to create a list of fully qualified
 * filenames for all the fonts (*.fon) and drivers (*.drv) in the specified
 * directory. (actually, filenames are not qualified with a path.)
 *
 * ENTRY: szPath - Null terminated string buffer containing the path to
 *                 be searched.
 *
 *        szFileList - A list of char pointers. This is the list that will
 *                     be filled.
 *         
 * EXIT: No formal return value, function will fill the list of pointers and
 *       will NULL terminate the list.
 *
 *
 * GLOBALS: No global data affected.
 *
 */
void fnMakeFileList(szPath, szFileList)
char       *szPath;
char       (*szFileList)[FILEMAX];
{
   FCB                  MyFCB;    /* Need a FCB for findfirst / findnext */
   PFCB     FileInfo = &MyFCB;    /* initialize a pointer to an FCB */

   /* Find the first file */

   if ( DosFindFirst(FileInfo,(LPSTR)szPath,ATTR_ALL_FILES) ) { // If file found
      strcpy(*szFileList,FileInfo->szName);   // save qualified filename.
      ++szFileList;

      /* Now, find all the rest of the matching files. */
   
      while ( DosFindNext(FileInfo) ) {          // find next matching file.
         strcpy(*szFileList,FileInfo->szName);   // save qualified filename.
         ++szFileList;
      }
   }
   *szFileList[0] = '\0';      // Terminate the list.
}

/* void fnMoveFileList(char** szFileList,char* szFrom,char* szTo, BOOL bDelete);
 *
 * Function moves (Not copies) a list of files from a specified source path
 * to a specified destination path. NOTE: if the szTo argument is passed as
 * NULL the function acts as a "delete file list" function.
 *
 * ENTRY: szFileList - This is a NULL terminated list of filenames that are
 *                     to be moved. char**. ( No wildcards accepted ).
 *                     filenames must be qualified.
 *
 *        szFrom     - This is the location from where the files will be
 *                     moved. This is expected to be a NULL terminated path.
 *
 *        szTo       - This is the location where the files will be moved to.
 *                     Also expected to be a NULL terminated path. If this
 *                     pointer is NULL the files will not be copied but will
 *                     still be deleted. Thus the function will simply delete
 *                     all the files given in the list.
 *
 * EXIT:  None
 *
 * GLOBALS:  No global data affected.
 *
 * WARNINGS: Function assumes the szFrom and szTo paths are valid. Not a lot
 *           of bullet profing done here. Also, notice that the buffer
 *           allocated to each string pointer is being freed. This is
 *           because the buffers were allocated using (stralloc) in the
 *           fnMakeFileList(); function. Take Heed of this !!!
 *
 */
void fnMoveFileList(szFileList, szFrom, szTo,bDelete)
char      (*szFileList)[FILEMAX];
char      *szFrom;
char      *szTo;
BOOL      bDelete;
{

   unsigned   i = 0;          /* Initialize file string pointer index */

   fnDrawStandardFooter(STDFOOTERTEXTCOLOR,ExitOpt,NULL); /* Exit Option */

   while ( *szFileList[0] ) {
      if ( fnMyLookc() == F3 )   // Wait ! User may want to abort.
         fnPaintErrorText(WindowsNotInstalled,NULL,
                          NON_FATAL,EnterOpt,ExitOpt,0);
      if ( szTo )
         fnDisplayStatus(szMovePreamble,*szFileList);
      else
         fnDisplayStatus(szDeletePreamble,*szFileList);

      catpath(szFrom,*szFileList);  /* Cat path with file to be moved  */
      if ( szTo ) {
//         catpath(szTo,*szFileList);
//       if ( DosDelete(szTo) )            /* Delete file from dest           */

         {
           if ( PrivateDosCopy(szFrom,szTo,FALSE) &&
                bDelete )                  /* Physically (!) Move the file    */
           {
             DosSetFileNormal(szFrom);
             DosDelete(szFrom);            /* Delete the file from the source */
           }
         }
//         fnTruncFN(szTo);
      }
      else
         DosDelete(szFrom);            /* Delete the file from the source */

      fnTruncFN(szFrom);            /* remove file from path in preparation */
      ++szFileList;                 /* Free allocated string buffer */
   }                                /* Move next file. */
}


/* BOOL fnUpdate3x(char *szPath);
 *
 * Function takes care of necessary work for upgrading windows 3.0 to 3.1
 *
 * ENTRY: szPath - Pointer to install path to be upgraded.
 *
 * EXIT: BOOL as to success or failure of the function.
 *
 */
BOOL fnUpdate3x(szPath)
char  *szPath;
{
   char     szSetupSys[MAXFILESPECLEN];
   char     szNewPath[MAXFILESPECLEN];
   char     szOldName[MAXFILESPECLEN],szNewName[MAXFILESPECLEN];
   char     (*szMoveList)[FILEMAX];         /* for file list. */
   register i = 0;
   PINF     pinf;

   CLRSTDSTATUS(STDFOOTERCOLOR); /* clear the status line */
   fnDrawStandardFooter(STDFOOTERTEXTCOLOR,ExitOpt,szUpgradeStatus,NULL);

   /* We need to take care of any system.ini [386enh] section mods that deal
      with device= lines. This is necessary because GetProfileString and
      WriteProfileString() calls from windows can't handle multiple device=
      lines in system.ini. */

   fnDoIniUpdating(szPath);

   /* Lastly, we have this little font problem. We need to make sure we
      delete all the fonts that we will end up replacing when we install
      the new windows version 3.1. */

   if (! (*szMoveList = fnStralloc(FILEMAX*400)) ) {
      fnPaintErrorText(UpdProblems,NULL,NON_FATAL,EnterOpt,ExitOpt,0);
      return gbWin3to31 = FALSE;
   }
   strcpy(szSetupSys,szPath);             // create path to setup sys subdir.
   catpath(szSetupSys,(GPSZSYS+2));
   pinf = infFindSection(NULL,DELLIST);   // Get pointer to files to delete
   while ( pinf != NULL )
   {
      catpath(szSetupSys,pinf);                    // Cat filespec to dir
      fnMakeFileList(szSetupSys,szMoveList);       // Make a list.
      fnTruncFN(szSetupSys);                       // Remove filespec
      fnMoveFileList(szMoveList,szSetupSys,NULL,TRUE); // Delete the files
      pinf = infNextLine(pinf);                    // Next filespec
   }
   CLRSTDSTATUS(STDFOOTERCOLOR); /* clear the status line */
   free(*szMoveList);


   /* Rename needed files in existing directory  
    * Section with name [RenFiles] contains lines with following fields
    * OldFileName, NewFileName
    *
    * N.b. : Old file name can have directory at first, new can not.
    *  Each realtive path usage in old name causes changing of path
    *  used.
    */

   strcpy(szSetupSys,szPath);
   catpath(szSetupSys,(GPSZSYS+2));

   pinf = infFindSection(NULL,RENLIST);

   while ( pinf != NULL )
   {
      /* Parse old relative file spec from current line          */
      if ( infParseField(pinf,1,szOldName,sizeof(szOldName)) )
      {
         /* Create fully qualified file spec for old name        */
         catpath(szSetupSys,szOldName);

         if ( infParseField(pinf,2,szNewName,sizeof(szNewName)) )
         {
            /* Get full path from old file spec and add new name */
            strcpy(szNewPath,szSetupSys);
            fnTruncFN(szNewPath);            
            catpath(szNewPath,szNewName);

            /* Perform renaming operation having full qualified names  */
            DosRename(szSetupSys,szNewPath);
         }

         /* Truncate file name from full path to get path for next loop*/
         fnTruncFN(szSetupSys);                 

      }

      pinf = infNextLine(pinf);                 
   }

   CLRSTDSTATUS(STDFOOTERCOLOR); /* clear the status line */

   return gbWin3to31 = TRUE;
}

/* void fnDoIniUpdating(char *szInstPath);
 *
 * Function will do .ini updating based upon the instructions given in the
 * .inf section identified by the function parameter.
 *
 * ENTRY: szInstPath - Pointer to installation path.
 *
 * EXIT:  None.
 *
 */
void fnDoIniUpdating(char *szInstPath)
{
   PINF     pinf;
   char     szIniFile[MAX_FILE_SPEC];
   char     szSect[MAX_SECT_NAME_LEN];
   char     szOriginal[256+MAX_PROF_LINE_LEN]; // Max RHS + MAX profile len.
   char     szTemp[256+MAX_PROF_LINE_LEN];     // Max RHS + MAX profile len.
   char     szSetupSys[MAXFILESPECLEN];
   char     szRHS[256];                        // Max RHS allowed in .ini file.
   BOOL     bRet;

   pinf = infFindSection(NULL,"ini.upd.patches");

   /*  This section looks like:
    *
    *   file,      sect,     temp name,      original name
    *
    *  system.ini, Boot,    "olddrivers"    ,"drivers"
    */

   // !! Start Hack !!
   // Ok, we need a hack here. Save the current contents of szSetupPath,
   // then set szSetupPath to szPath so that the calls to fnIniEdit() will
   // work properly.

   strcpy(szSetupSys,szSetupPath);
   strcpy(szSetupPath,szInstPath);

   while ( pinf ) {
      infParseField(pinf,1,szIniFile,sizeof(FILESPEC));
      infParseField(pinf,2,szSect,sizeof(szSect));
      infParseField(pinf,3,szTemp,sizeof(szTemp));
      infParseField(pinf,4,szOriginal,sizeof(szOriginal));

      if ( fnIniEdit(szIniFile,szSect,RETURN,szOriginal) ) {

         infParseField(szOriginal,1,szRHS,sizeof(szRHS));
         
         if ( szRHS[0] ) {

#pragma message("What if szTemp is already full at this point?  We'll blow the stack!")

            lstrcat(szTemp,"=");
            lstrcat(szTemp,szRHS);
            fnIniEdit(szIniFile,szSect,REMOVE,szOriginal);
            fnIniEdit(szIniFile,szSect,ADD,szTemp);
         }
      }
      pinf = infNextLine(pinf);
   }

   /* Now do the [ini.upd.31] section.

   /*  This section looks like:
    *
    *   file,       sect,     Old = Orig,      New = Temp             optional "don't replace" flag
    *
    *   system.ini, drivers,  "midimapper=",   "midimapper=midimap.drv",
    *   win.ini   , Sounds,   "SystemHand=",   "SystemHand=chord.wav, Critical Stop"  ,noclobber
    *   system.ini, 386Enh,   "device=*vhd",   "device=*blockdev"
    *   system.ini, 386Enh,   "device=*vpd",
    *  
    */

   pinf = infFindSection(NULL,"ini.upd.31");

   while ( pinf ) {
      infParseField(pinf,1,szIniFile,sizeof(FILESPEC));
      infParseField(pinf,2,szSect,sizeof(szSect));
      infParseField(pinf,3,szOriginal,sizeof(szOriginal));
      infParseField(pinf,4,szTemp,sizeof(szTemp));
      infParseField(pinf,5,szRHS,sizeof(szRHS));

      if ( szOriginal[0] ) {
         if ( lstrcmpi(szRHS,"noclobber") ) {             // If it's a regular replacement.
            bRet = fnIniEdit(szIniFile,szSect,REMOVE,szOriginal);
            if ( szTemp[0] ) {
               if ( lstrcmpi(szRHS,"rename") ) {  // If not a "rename" then add "new"
                  if (! fnIniEdit(szIniFile,szSect,RETURN,szTemp) )
                     fnIniEdit(szIniFile,szSect,ADD,szTemp);
               }
               else {           // else it's a rename, only add "new" if "old" existed.
                  if ( bRet ) {
                     if (! fnIniEdit(szIniFile,szSect,RETURN,szTemp) )
                        fnIniEdit(szIniFile,szSect,ADD,szTemp);
                  }
               }
            }
         }
         else {                                                      // noclobber case.
            if (! fnIniEdit(szIniFile,szSect,RETURN,szOriginal)) {
               if (! fnIniEdit(szIniFile,szSect,RETURN,szTemp) )
                  fnIniEdit(szIniFile,szSect,ADD,szTemp);
            }
         }
      }
      else {
         if (! fnIniEdit(szIniFile,szSect,RETURN,szTemp) )
            fnIniEdit(szIniFile,szSect,ADD,szTemp);
      }
      pinf = infNextLine(pinf);
   }
   fnIniEdit(GPSZWININI,NULL,WRITE,NULL);
   fnIniEdit(GPSZSYSINI,NULL,WRITE,NULL);

   // Now restore szSetupPath to it's old self. !! EndHack !!

   strcpy(szSetupPath,szSetupSys);
}

/*
 * void fnFinalLanmanActions();
 *
 */
void fnFinalLanmanActions()
{
   char szTemp[MAX_INF_LINE_LEN+MAX_FILE_SPEC];
   char szNewName[_MAX_PATH+MAX_FILE_SPEC];
   char szOldName[_MAX_PATH+MAX_FILE_SPEC];
   char szBackName[_MAX_PATH+MAX_FILE_SPEC];

   char szDrvSpec[MAX_INF_LINE_LEN];
   char szLMPath[_MAX_PATH];
   char szCWD[MAXPATHLEN];
   char szSysDirectory[_MAX_PATH];

   BOOL bSuccess = TRUE;
   BOOL bDeleteSource = TRUE;

   OHANDLE ohPath;
   
   char *pStr;
   int i;

   /* 
    * BEGIN_SPECIAL_CASE: LANMAN 2.0 DLLs updating
    * Before upgrading Windows we look if LanMan 2.0 Enh was installed
    * and upgrade its DLLs with ours
    *
    */

   /* Set pointer where look for DLLs i.e. system subdirectory        */

   ohPath = bIsNetSetup ? gohDiskPath : gohSetupSystemPath;
   OBJECT2PATH(ohPath, szSysDirectory);
   DosCwd(szCWD);

   /* Check if we really need to do the job ( i.e if LM 2.0x detected */

   if ( fnGetIniRHS(GPSZSYSINI, BOOT_SECT_INI, GI.Network.Drv.szProf, szDrvSpec) )
   {
      pStr = FileName(szDrvSpec);

      if ( stricmp(pStr,"lanman.drv") == 0 )
      {
         // Find directory in which DLLs should reside
         // We look for existing libraries with this name in this seuqence:
         //  PATH; lanman.dos\netprog;windows\system

         bDeleteSource = FALSE;

         DosChDir("\\");

         _searchenv("lanman.ini","PATH",szLMPath);
         if ( ! *szLMPath )
         {
            strcpy(szLMPath,"\\lanman.dos\\netprog");
            if (!DosValidDir(szLMPath))
               szLMPath[0] = '\0';
         }
         else
          StripPathName(szLMPath);

      }
   }

   /* Now perform our actions                                        */

   for( i=0 ; UpdNames[i].pszCopyName; i++)   
   {   
     strcpy(szOldName,szSysDirectory);   
     catpath(szOldName,UpdNames[i].pszCopyName);   

     /* If we decided to delete copied files - delete them.          */   

     if ( bDeleteSource )   
     {   
       if ( !bIsNetSetup )   
           DosDelete(szOldName);   

       continue;   
     }   

     /* Go to LM 2.0 directory if it was found and back up file      */

     if ( *szLMPath )
     {
       strcpy(szNewName,szLMPath);
       catpath(szNewName,UpdNames[i].pszFileName);

       strcpy(szBackName,szLMPath);
       catpath(szBackName,UpdNames[i].pszBackupName);
  
       /* Check if file really exist in system directory ( robustness)*/
       if ( FindAnyFile(szOldName) )
       {

         /* Note that if backup file already exists we don't overwrite it
          * MARCW said so
          */
         DosSetFileNormal(szNewName);
         DosRename(szNewName, szBackName);

         /* Now if destination doesn't exist - copy file with renaming */
         if ( !FindAnyFile(szNewName) )
           PrivateDosCopy(szOldName,szNewName,TRUE);

       }

     }

     /* Go back to our system directory and rename or delete files  */

     strcpy(szNewName,szSysDirectory);   
     catpath(szNewName,UpdNames[i].pszFileName);

     if ( !bIsNetSetup )   
     {
        /* For robustness before deleting file we check if it present
         * in LM directory. In this way we always (!) have at least one copy
         * of each file
         */

        strcpy(szTemp, szLMPath);
        catpath(szTemp,UpdNames[i].pszFileName);
        if ( !*szLMPath || !FindAnyFile(szTemp) )
           DosRename(szOldName, szNewName);
        else
           DosDelete(szOldName);
     }


   }  /* End for */   

   DosChDir(szCWD);

}

/*
 * void fnFinalActions(PHOS pAI)
 *
 * This function performs all necessary special actions just before
 * starting Windows part of Setup. It is need because fnUpgrade3x function
 * is invoked before copying and if we need to move some files or
 * do something special we can not do it there.
 *
 */

void fnFinalActions(PHOS pAI)
{
    // deal with lanman special case
    fnFinalLanmanActions();

   //
   // Here's another special case:  If the new Win 3.1 setup is to coexist
   // with another Win 3.x setup, we copy over the SPART.PAR SwapFile
   // description file (if one exists).  This way both installations can
   // share the same permanent SwapFile.
   //
   // N.b., we need to tell the Windows part of Setup that we're sharing
   // SPART.PAR with another Windows installation, so he can warn SwapFile.
   //
   // We assume the destination Windows directory is in szSetupPath[].
   //

   // Is there a coexisting Windows 3.x installation?
   if (*(pAI->szCoexistingWin3Dir))
      gbClonedSpartPar = CopySpartPar(pAI->szCoexistingWin3Dir, szSetupPath);

   DoQMaxFinalActions();
}


/*
 * static BOOL CopySpartPar(PSTR pszCoexistingWin3Dir);
 *
 * Look for an SPART.PAR SwapFile description file in an existing Windows 3.x
 * installation.  Copy it to the new Windows 3.1 installation if it exists.
 * Only copy it if an SPART.PAR file does not already exist in the
 * destination directory.
 *
 * Arguments:  pszCoexistingWin3Dir - name of source Windows 3.x directory
 *
 * Returns:    BOOL - TRUE if SPART.PAR file found and copied successfully.
 *                    FALSE otherwise.
 *
 * Globals:    none
 *
 */
static BOOL CopySpartPar(PSTR pszCoexistingWin3Dir, PSTR pszDestDir)
{
   char szSourceSpart[MAXPATHLEN + MAX_FILE_SPEC];
   char szDestSpart[MAXPATHLEN + MAX_FILE_SPEC];
   FCB  fcbDestSpart;

   // Is destination file specification too long?
   if (strlen(pszDestDir) + 1 + strlen(pszSpartPar) + 1
       > sizeof(szDestSpart))
      // Yes.  Bail out.
      return(FALSE);

   // Create destination file specification.
   strcpy(szDestSpart, pszDestDir);
   catpath(szDestSpart, pszSpartPar);

   // Does an SPART.PAR file already exist in the destination directory?
   if (DosFindFirst(& fcbDestSpart, szDestSpart, ATTR_ALL_FILES))
      // Yes.  Don't overwrite it.
      return(FALSE);

   // Is source file specification too long?
   if (strlen(pszCoexistingWin3Dir) + 1 + strlen(pszSpartPar) + 1
       > sizeof(szSourceSpart))
      // Yes.  Bail out.
      return(FALSE);

   // Create source file specification.
   strcpy(szSourceSpart, pszCoexistingWin3Dir);
   catpath(szSourceSpart, pszSpartPar);

   // Try to copy SPART.PAR.
   // PrivateDosCopy() returns TRUE if successful, and FALSE if unsuccessful.
   return(PrivateDosCopy(szSourceSpart, pszDestDir, FALSE));
}

/*
 * BOOL fnDoWeUpgradeFile(char*, char*, char *, char *);
 *
 * This function will decide for given entry point from system.ini
 * if we need to preserve this file of we will upgrade it. 
 *
 * ENTRY: szBootProfile - Null terminated string containing name of
 *                 profile string in boot section of system.ini for this file.
 *
 *        szDescProfile - String containing name of profile string in boot.desc
 *                 section of system.ini with corresponding description
 *
 *        szSection - Name of the section in setup.inf containg information
 *                 on available replacements for this type of file.
 *
 *        szSetupProfile - Returning name of profile in setup.inf file
 *                 corresponding with upgradable file. Is set only if function
 *                 returns TRUE.
 *
 *        
 *         
 * EXIT:  TRUE  - if pointed file should be upgraded
 *        FALSE - otherwise
 *
 *
 * GLOBALS: 
 *
 * SPECIAL NOTE:
 *
 *       Physical file name is taken from setup.inf lines as first and
 *       description as second except special case, when profile for file
 *       name is not passed, f.e for keyborads we don't have any special files
 *       connected with keyboard type ==> in keyboard.types section description
 *       is the first element of line. !!!!!
 *
 */

 BOOL fnDoWeUpgradeFile(szBootProfile, szDescProfile, szSection, szSetupProfile)
 char *szBootProfile;
 char *szDescProfile;
 char *szSection;
 char *szSetupProfile;
 {
 
  char szFileName[MAX_FILE_SPEC];
  char szFileDesc[MAX_INF_LINE_LEN];
  char szTemp[MAX_INF_LINE_LEN];
  int  i = 0 , iReplacements = 0;
  int  nd = 0, nf = 0;
  char *pStr;
  BOOL bRetValue = FALSE;
  char *Desc_Str[64];
  char *Prof_Str[64];
  char *File_Str[64];
  PINF pinfSectP;

  //
  // Grab physical file name and description string from system.ini
  // File name is looked for by given profile name in BOOT section
  // description is looked for by given profile name in DESC section
  // If description for this profile not found we use its file name
  // as a description.
  //

  if ( szBootProfile[0] )
     {
    	
       strcpy(szTemp, szBootProfile);

       if ( ! fnIniEdit(GPSZSYSINI, BOOT_SECT_INI, RETURN, szTemp) )
           return FALSE;

       nd = 2; nf = 1;

     }
  else
     {
       nd = 1; nf = 2;
       
     }

  pStr = szTemp;
  while( *pStr != '=' )
	pStr = OFFSET(AnsiNext(pStr));
  pStr = OFFSET(AnsiNext(pStr));

#pragma message("What if FileName(pStr) is longer than szFileName here?  We'll blow the stack!")

  strcpy(szFileName, FileName(pStr) );

  strcpy(szFileDesc,"");

  if ( szDescProfile != NULL )
    if ( ! fnGetIniRHS(GPSZSYSINI, GPSZBOOT_DESC_INI, szDescProfile, szFileDesc) )
         strcpy(szFileDesc,szFileName);
    else;
  else
    strcpy(szFileDesc,"");
  

  //
  // Now we create 3 string arrays , containing pointers to all available
  // replacements which we have for this kind of file ( i.e. from pointed
  // section of setup.inf). First array contains profile names, second -
  // file names ( usually .drv or .dll ), third - description strings if
  // available.	If description parameter doesn't exist - we put profile
  // name in corresponding description. That is done in order to process
  // consistently situation when both description ( system.ini & setup.inf )
  // don't exist.
  //
  	
  if ( ! (pinfSectP = infFindSection(NULL, szSection)) )
     return FALSE;
  
  while ( pinfSectP != NULL )
     {
       Desc_Str[i] = fnStralloc(MAX_DESC_LEN);
       Prof_Str[i] = fnStralloc(MAX_PROF_LINE_LEN);
       File_Str[i] = fnStralloc(MAX_FILE_SPEC);

       infParseField(pinfSectP, 0, Prof_Str[i],MAX_PROF_LINE_LEN);

       infParseField(pinfSectP, nf, szTemp,sizeof(szTemp));
       strcpy(File_Str[i], FileName(szTemp));
       
       if ( !infParseField(pinfSectP, nd, Desc_Str[i],MAX_DESC_LEN) )
	       strcpy( Desc_Str[i], File_Str[i]);
       

       pinfSectP = infNextLine(pinfSectP);
       i++;
        
     }

  iReplacements = i;

  // Now we look for the given file name in the list of potential 
  // replacements to find out if we have something suitable.

  for ( i=0; i < iReplacements; i++ )
      if ( stricmp( File_Str[i], szFileName) == 0 )
    	{

     // We found suitable file name - now we compare its description taken
     // from setup.inf with description taken from  system.ini
     // If descriptions are the same - we consider that as match and decide
     // to upgrade file. If not - put dialog asking what to do.  

          if ( !*szFileDesc || stricmp( Desc_Str[i], szFileDesc) == 0 )
            	{
                  bRetValue = TRUE;
	               strcpy(szSetupProfile, Prof_Str[i]);
		            break;

	            }
      }

  if ( i >= iReplacements )
      bRetValue = FALSE;
  
  for ( i=0; i < iReplacements; i++)
    {
       free(Desc_Str[i]);
       free(Prof_Str[i]);
       free(File_Str[i]);

    }
     	 

  return bRetValue;
 }


/*
 * fnTranslateOldNames
 * -------------------
 *
 * Function perform names translation for all names in given
 * substructure of GI information structure.
 * Replacements are taken from section in setup.inf
 *
 * Nb : This function relies on current default inf object is set properly
 *      I.e. if we are installing OEM driver current inf object should be
 *      one associated with oemsetup.inf for this driver.
 *      If current inf object is setup.inf it means that we are preserving
 *      driver and in this case we are looking over which version of Windows
 *      we upgrading. In upgrading over Win 3.1 translation doesn't make sense.
 *		      
 */

BOOL TranslateOldNames(PSYSINFTYPE pGI, unsigned Func_ID, PINF pInf)
{
  BOOL            bRetValue = FALSE, bOneTranslated = FALSE;
  BOOL            bCheckDisk = FALSE;
  PSTR            pszWinDiskName;
  unsigned int    ub = 0 ;
  OHANDLE         ohCurrentInf;
  FILESPEC        rszVxdNames[MAX_NET_FIELDS];
  FILESPEC        szVxdName;
  int             i, nFields = 0;


  /* If upgrading over 3.1 and driver is preserved - no translation */
  ohCurrentInf = GetDefaultInfObject();
  if ( gbWinCurrentVerUpdate && (ohCurrentInf == gohSetupInf ) )
     return FALSE;

   /* If we are installing over unrecognized display - don't bother
    *  to check disk reference
    */   
   if ( ohCurrentInf == gohSetupInf )
      bCheckDisk = FALSE;
   else
      bCheckDisk = TRUE;

 /* 
  *  Translating function is performing differently for upgrade
  *  and OEM setup. In upgrade over 3.0 we always try to translate.
  *  In OEM setup - we look if name refers to Windows disk and then
  *  translate. To determine Windows disk we use [disks] section from
  *  oemsetup.inf and compare name taken from there with given name from
  *  our setup.inf. Number of characters to compare is set also in setup.inf
  *
  */ 

  pszWinDiskName = gszOldWinDiskName;
  ub = guOldWinDiskNameLen;
                   
  /*
   * Set of names to translate depends on function ID.
   * If name was translated we set corresponding flag to copy&edit.
   *
   */

  switch ( Func_ID )
   {                                                   
     case NEW_DISP :

       if ( fnTranslateName(pInf, pGI->Display.Drv.szFile,bCheckDisk))
       {
  	       bRetValue |= TRUE;
	       pGI->Display.Drv.uFlags |= ( UPG_FRESH + UPG_TRANSLATED );
	    }
	  
       if ( fnTranslateName(pInf, pGI->Display.Vdd.szFile,bCheckDisk))
       {
	       bRetValue |= TRUE;
	       pGI->Display.Vdd.uFlags |=( UPG_FRESH + UPG_TRANSLATED );
	    }
	  
       if ( fnTranslateName(pInf, pGI->Display.Grb286.szFile,bCheckDisk))
       {
	       bRetValue|=TRUE;
	       pGI->Display.Grb286.uFlags |=( UPG_FRESH + UPG_TRANSLATED );
	    }
	  
       if ( fnTranslateName(pInf, pGI->Display.Grb386.szFile,bCheckDisk))
       {
	       bRetValue|=TRUE;
	       pGI->Display.Grb386.uFlags |=( UPG_FRESH + UPG_TRANSLATED );
	  
       }

       if ( fnTranslateName(pInf, pGI->Display.Fixfon.szFile,bCheckDisk))
       {
  	       bRetValue |= TRUE;
	       pGI->Display.Fixfon.uFlags |= ( UPG_FRESH + UPG_TRANSLATED );
	    }

       if ( fnTranslateName(pInf, pGI->Display.Sysfon.szFile,bCheckDisk))
       {
  	       bRetValue |= TRUE;
	       pGI->Display.Sysfon.uFlags |= ( UPG_FRESH + UPG_TRANSLATED );
	    }

       if ( fnTranslateName(pInf, pGI->Display.Oemfon.szFile,bCheckDisk))
       {
  	       bRetValue |= TRUE;
	       pGI->Display.Oemfon.uFlags |= ( UPG_FRESH + UPG_TRANSLATED );
	    }

	  
       break;

     case NEW_NET:

        if ( fnTranslateName(pInf, pGI->Network.Drv.szFile,bCheckDisk))
	     {
	       bRetValue|=TRUE;
	       pGI->Network.Drv.uFlags |=( UPG_FRESH + UPG_TRANSLATED );
	     }

        /* Network can have more than one VxD in line . So we have to parse
         * line , translate all names and create line back
         */

        nFields = 0;
        bOneTranslated = FALSE;

        for ( i = 1; i <= MAX_NET_FIELDS;  i++ )
        {

           *szVxdName = '\0';
           if ( ! infParseField(pInf, i, szVxdName,sizeof(FILESPEC)))
            break;

           /* We parsed next VxD name - tarnslate it. If it was translated
            * - set switch and always put name into array
            */

           if ( fnTranslateName(pInf, szVxdName,bCheckDisk))
	           bOneTranslated = TRUE;

           strcpy(rszVxdNames[nFields],szVxdName);

           nFields++;
        }

        /* nFields now consists of # of fields parsed, not index   */

        if ( ! nFields )
         break;

        /* If at least one name was translated - recreate line back */

        if ( bOneTranslated )
	     {
	       bRetValue|=TRUE;
	       pGI->Network.Vdd.uFlags |=( UPG_FRESH + UPG_TRANSLATED );
          pGI->Network.Vdd.szFile[0] = '\0';

          for( i=0 ; i<nFields ; i++ )
           fnAddANetVXD(&pGI->Network,rszVxdNames[i]);

	     }

	     break;

     case NEW_MOUSE:

        if ( fnTranslateName(pInf, pGI->Mouse.Drv.szFile,bCheckDisk))
	     {
	       bRetValue |= TRUE;
	       pGI->Mouse.Drv.uFlags |=( UPG_FRESH + UPG_TRANSLATED );
	     }

        if ( fnTranslateName(pInf, pGI->Mouse.Vdd.szFile,bCheckDisk))
	     {
	       bRetValue |= TRUE;
	       pGI->Mouse.Vdd.uFlags |=( UPG_FRESH + UPG_TRANSLATED );

	     }

	     break;

     default:
	break;
   }

   return (bRetValue);

}

/* BOOL fnTranslateName(PINF pInf, char *szName, BOOL)
 * 
 * Function translates given name if it is present in Translate section
 * of setup.inf.
 *
 * Passed inf file is Windows setup.inf ( i.e. .inf file which consists of
 * section [Translate].
 *
 */

BOOL fnTranslateName(PINF pInf, char *szName, BOOL bCheckDisk)
{
 BOOL bRetValue  = FALSE;
 BOOL bTranslate = TRUE;
 BOOL bOEMCurrent = FALSE;
 char szTemp[MAX_FILE_SPEC];
 char szOEMWinVersion[16];
 char *pName;


 /*
  *  If current .inf object is OEM inf object - we have to compare
  *  name of disk to which it refers - to decide if we need a translation
  *  That is done because we have no other way to decide if this file is
  *  imported from windows set of disks or not.
  *
  * N.b. : names from OEM disk are translated only if they are imported from
  * Windows disks.
  *
  */

 bOEMCurrent = gbIsOEMInf || (GetDefaultInfObject() != gohSetupInf);

 if ( bOEMCurrent )
 {
   /* Validate setup.inf version information. */

  /* NOTE:
   *   We have to adjust name of translation section according to the
   *   version of Windows for which OEM prepared their files.
   *   For now we only prohibit translation if version of OEM is equal to
   *   version of Windows we are installing.
   */

   *szOEMWinVersion = '\0';
   infLookup("data.version",szOEMWinVersion,sizeof(szOEMWinVersion));

   /* Check if OEM version is equal to ours and if yes - don't translate */

   if ( strnicmp(szOEMWinVersion,INF_VERSION,3) == 0 )
     bTranslate = FALSE;
   else
    bTranslate = bCheckDisk ? IsImportedName(pInf,szName) : TRUE;
 }
 else
   if ( gbWinCurrentVerUpdate )
     bTranslate = FALSE;
   else
     bTranslate = TRUE;


/* 
 *  If decided to translate - try to get replacements from setup.inf
 *  using old name as profile name.
 */ 

 if ( IS_DRIVE_FIRST(szName) )
   pName = szName+2;
 else
   pName = szName;

 if ( bTranslate )
 {

   if ( infGetProfileString(pInf, gszTranslationSection,
                             pName,szTemp,sizeof(FILESPEC)) )
   {
      strcpy(szName, szTemp);
      bRetValue = TRUE;
   }
 }

 return bRetValue;

}

/*
 * IsImportedName
 * --------------
 *
 * Function decides if a given file name with logical disk # is imported
 * from MS disk set and therefore should be translated.
 *
 */


BOOL IsImportedName(PINF pInfFile, PSTR szName)
{

   BOOL bTranslate = TRUE;
   PINF pInf;
   char szAskDiskName[65];
   char szTmpBuf[MAX_INF_LINE_LEN];
   char szDisk[3];
   unsigned uLen;

   /* If name doesn't have logical disk number or it is reference to
    * internal Win386 file - we always translate it.
    */

   if ( ! IS_DRIVE_FIRST(szName) )
      return TRUE;

   if ( szName[2] == '*' )
      return TRUE;

    /* Now we take disk name and compare it with old windows disk name */
    szDisk[0]=szName[0];
    szDisk[1]='\0';



    /* We have to take this string from OEM setup.inf == current .inf file*/

     if (infGetProfileString( NULL, DISK_SECT,szDisk,
                              szTmpBuf,sizeof(szTmpBuf)) )
      {

        *szAskDiskName = '\0';
        infParseField(szTmpBuf, 2, szAskDiskName,sizeof(szAskDiskName));

        for (pInf = infFindSection(pInfFile, gszTranslationSection); pInf;
             pInf = infNextLine(pInf))
        {
           szTmpBuf[0] = '\0';
      
           if ( infParseField(pInf, 0, szTmpBuf,sizeof(szTmpBuf)))
             if (stricmp(szTmpBuf,GPSZWINDISKNAME) == 0 )
             {
      
#pragma message("This is dangerous if the length value is omitted!  Then the length will be 0,")
#pragma message("and strnicmp() will always indicate that the strings match.")

                infParseField(pInf, 1, szTmpBuf,sizeof(szTmpBuf));
                uLen  = atoi(szTmpBuf);     
                infParseField(pInf, 2, szTmpBuf,sizeof(szTmpBuf));
                if ( strnicmp(szAskDiskName, szTmpBuf, uLen) == 0 )
                   return TRUE;
             }
        }
      }   

   return FALSE;

}


/***************************************************************************

DoQMaxFinalActions
------------------

DESCRIPTION:

   This procedure 


HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/4/91     Created

***************************************************************************/
void DoQMaxFinalActions(void)
{
   char  szWinLod[MAXPATHLEN];

   if (!giQMax)
   {
      UpdateQMaxFile(gszQMaxVxD);

      strcpy(szWinLod, gszQMaxVxD);
      StripPathName(szWinLod);
      catpath(szWinLod, WINLOD);

      UpdateQMaxFile(szWinLod);

      /* Inform windows half to modify CONFIG.SYS appropriately. */
      fnUpdSysIniLine(GPSZBOOT_DESC_INI, QMAX_PROF, gszQMaxVxD, FALSE);
   }
}

/***************************************************************************

UpdateQMaxFile
--------------

DESCRIPTION:

   This is a procedure.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/4/91     Created

***************************************************************************/
void UpdateQMaxFile(char *pszPathName)
{
   int      iFH;
   unsigned uDateOld, uTimeOld, uDateNew, uTimeNew;
   char     szWinFile[MAXPATHLEN];
   BOOL     bUpdate = TRUE;

   strcpy(szWinFile, szSetupPath);
   catpath(szWinFile, FileName(pszPathName));

   /* Does QMax File already exist? */
   if (FindAnyFile(pszPathName))
   {
      /* Get date of VXD currently on system. */
      _dos_open(pszPathName, O_RDONLY, &iFH);
      _dos_getftime(iFH, &uDateOld, &uTimeOld);
      _dos_close(iFH);

      /* Get date of VXD we copied to windows directory. */
      _dos_open(szWinFile, O_RDONLY, &iFH);
      _dos_getftime(iFH, &uDateNew, &uTimeNew);
      _dos_close(iFH);

      if (uDateOld < uDateNew)
      {
         DosSetFileNormal(pszPathName);
         DosDelete(pszPathName);
      }
      else
         bUpdate = FALSE;
   }

   /* Make sure Qmax directory is not windows directory (before copying
      and deleting). */
   if (strcmpi(pszPathName, szWinFile))
   {
      if (bUpdate)
         PrivateDosCopy(szWinFile, pszPathName, TRUE);
      DosDelete(szWinFile);
   }
}
