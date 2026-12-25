 /************************************************************************
 *
 * Copyright (c) 1989, Microsoft Corporation, all rights reserved.
 *
 * FILE             : MACSYNC.C
 * SUBDIR           : TOOLS
 * AUTHOR(S)        : coryr
 * LANGUAGE         : Microsoft C
 * OPERATING SYSTEM : Dos 3.3+ / OS2 1.2+
 *
 ***********************************************************************/

#include "clib.h"
#include <stdio.h>
#include <stdlib.h>

cComment
/************************************************************************
 * TOOL: MACSYNC.EXE
 *
 * PURPOSE
 *
 * This program is used to synchronize source files on a Macintosh with
 * those on its host PC.  The synchronization is actually accomplished in
 * two steps.  First, the program visits all or part of a specified project,
 * compiling a list of all of the "out-of-sync" files.  Files are usually
 * considered "out-of-sync" if their archives bits are set, but all can
 * be considered old if desired.  This has the "nice" feature that any
 * time a file has been changed, both DOS and OS/2 set the archive bit and
 * thus guarantee that this program will know that a file has been changed.
 * Once a list has been compiled, the program uses a SCSI communications 
 * program to copy files from the PC to the Mac.  Once a file has been 
 * successfully copied, its archive bit is reset.  The SCSI solution which 
 * we're currently using was provided by DS Tools.  The program is modular 
 * enough that if a better tool comes along, we can switch to it easily.
 *
 * HOW TO USE THIS PROGRAM
 *
 * usage: macsync -fc:<filename> [-a][-x][-h][<patterns>]
 *
 * where
 *        -fc:<filename> (required) specifies the project config file;
 *        -a             (optional) syncs all of a project;
 *        -x             (optional) don't check archive bit;
 *        -h             (optional) help.
 *
 * As an example, the following would be a legal invocation of macsync.
 *
 *    C:\PROJECT\ROOT >macsync -fc:c:\project\root\macsync.cfg -a -x
 *
 * This command would "sync" the entire project specified by MACSYNC.CFG.
 * That is, all files on or under the root directory of the project which
 * match the extension and subdirectory requirements will be copied over
 * to the appropriate directory on the Mac side.
 *
 * The config file specified with the "-fc" option describes the exact
 * setup of a particular project.  There can be several configs associated
 * with a particular directory, each one specifying which directories and
 * file extensions should be copied over to the Mac.  Normally, however,
 * there will be just one associated with a directory.  If more than one
 * config file is specified on the command line, only the last takes effect.
 * The syntax and semantics of the file are given below.
 *
 * <config file> ::= <PCROOT> <MACROOT> <extlist> <dirlist>
 * <PCROOT>      ::= "PCROOT=" <PC path name>
 * <MACROOT>     ::= "MACROOT=" <Mac path name (no quotes)>
 * <extlist>     ::= <extlist> <ext>
 * <ext>         ::= "EXT=" <PC extension> "," <SC COPY options>
 * <dirlist>     ::= <dirlist> <dir>
 *               ::= <null>
 * <dir>         ::= "DIR=" <PC path name>
 *
 * PCROOT specifies the PC full path name of a project's root directory.  
 * The drive letter must be specified, and all subdirectories must be 
 * separated with the '\' character.  The root should end with the '\'
 * character, but one will be appended if it is not present.  The PCROOT
 * statement should appear only once in the file.  If it appears more than
 * once, the last root specified will take effect.  PCROOT can also be
 * specified as an environment variable.  The environment setting, if
 * present, will override that in the .CFG file.
 *
 * MACROOT specifies the Mac full path name of a project's root directory.
 * Subdirectories must be separated with the ':' character.  Quotes
 * should NOT be placed around directory names.  The root should end with
 * the ':' character, but one will be appended if not present.  The MACROOT
 * statement should appear only once in the file.  If it appears more than
 * once, then only the last specified root will take effect.  MACROOT can
 * also be specified as an environment variable.  The environment setting,
 * if present, will override that in the .CFG file.
 *
 * EXT statements specify what extensions will be copied over to the Mac and
 * what options are to be used with those extensions.  Any file extensiion
 * which is non-null should begin with the '.' character, but one will be
 * prepended if not present.  The extension should be immediately followed by
 * a ',' and the SC COPY options to be used with that extension.  (Run
 * "SC HELP COPY" at the command line for a complete list of options.)
 * If the ',' is not present, one will be appended.  Only files whose
 * extensions are explicitly listed in the .CFG file will be copied over
 * to the Mac.
 *
 * DIR statements specify which subdirectories in a particular project are
 * allowed to be copied to the Mac.  If none are specified, then all directories
 * from the root down may be copied.  Specifying a directory with the DIR
 * directive makes all of its subdirectories available for copying as well.
 * Thus, if there is some directory which has children which should not be
 * copied, then only those subdirectories which should be copied should be
 * specified.
 * 
 * As an example, the following is a legal config file.
 *
 *    PCROOT=C:\PROJECT\ROOT\
 *    MACROOT=HARDDISK:PROJECT:ROOT:
 *    EXT=,-l -c "MPS "
 *    EXT=.C,-l -c "MPS " -t "TEXT"
 *    EXT=.BIN
 *    DIR=C:\PROJECT\ROOT\SUBDIR1\
 *    DIR=C:\PROJECT\ROOT\SUBDIR2\
 *
 *
 * GETTING IT ALL TO WORK
 *
 * The following are required to get this whole setup to work.
 *
 *    1) SCSI card for the PC host.
 *    2) SCSI cable to connect the PC host and the Mac.
 *    3) The Mac SCSI device driver SC.RES.
 *    4) The PC device driver SCDEV.SYS.
 *    5) The PC executable SC.EXE.
 *
 * Once the above are acquired, then ...
 * 
 *    1) Copy SC.RES into System Folder on Mac.
 *    2) Copy SCDEV.SYS to your favorite device driver directory on PC.
 *    3) Add a "DEVICE=SCDEV.SYS <addr>" line to your CONFIG.SYS.
 *       (<addr> should be replaced by C400,CC00,D000, or ... ask an expert).
 *    4) Copy SC.EXE into a directory on your search path.
 *    5) Power off both PC and Mac.
 *    6) Install SCSI card on PC (setting switches according to doc. with card).
 *    7) Connect PC and Mac.
 *    8) Power on PC and then Mac. PC must always be powered up first.
 *    9) You're done.
 *
 *************************************************************************/
cEnd

/*
    Revision History
    5/24/91 t-alexch	Changed to use EC instead of SC (use the CMD env var)
			Added CMD option
			Allowed partial-path DIRs
			Version 1.1
    5/29/91 t-alexch	Fixed exit(1) bug
    5/31/91 t-alexch	Changed SyncFiles to use shell command
                        Uses COPY, not CMD
    6/03/91 davidfe     added "exit" to end of temp file so EC will quit

*/

#define  INCL_DOS
#include "os2def.h"
#include "bsedos.h"

#define fTrue  1
#define fFalse 0


/*************************************************************************
 * Global Variables
 *************************************************************************/

Char szPCRoot[512];            /* PC Project Root Directory     */
Char szMacRoot[512];           /* Mac Project Root Directory    */
Char szDirs[2048];             /* Directories to be filtered    */
Char *pszDirs;                 /* Pointer into szDirs.          */
Char szExts[1024];              /* Extensions to be filtered     */

#define cbCmd	129		 /*  Max. size of OS2 command line (t-alexch)	*/
Char vszCopy[cbCmd] = "SC "; /*  Default command line  (t-alexch)	*/

Bool fSyncProject;             /* Sync entire project iff fTrue */
Bool fCheckArchive;            /* Check archive bit iff fTrue   */
Char szPatterns[512];          /* Search patterns               */
Char *pszPatterns;             /* Pointer into szPatterns       */


void SeedNextDir ()
{
   pszDirs = szDirs;
}


Char *PSZNextDir ()
{
   Char       *psz;

   if (*pszDirs == 0) {

      return (NULL);
   }
   else {

      psz = pszDirs;
      pszDirs += strlen(pszDirs)+1;
      return (psz);
   };
}


void SeedNextPattern()
{
   pszPatterns = szPatterns;
}

Char *PSZNextPattern ()
{
   Char       *psz;

   if (*pszPatterns == 0) {

      return (NULL);
   }
   else {

      psz = pszPatterns;
      pszPatterns += strlen(pszPatterns)+1;
      return (psz);
   };
}


/*************************************************************************
 *************************************************************************
 * File utilities definitions.
 *************************************************************************
 *************************************************************************/

Char           FF_sz[128];
Word           FF_cLevels = 0;

struct {

   Char        *psz;
   Word         cMatches;
   PFILEFINDBUF pffb;
   PFILEFINDBUF pffbCur;

}               FF_rg[10];

#define         FF_psz      (FF_rg[FF_cLevels-1].psz)
#define         FF_cMatches (FF_rg[FF_cLevels-1].cMatches)
#define         FF_pffb     (FF_rg[FF_cLevels-1].pffb)
#define         FF_pffbCur  (FF_rg[FF_cLevels-1].pffbCur)

#define         FF_cbMaxBuf 4096


Word NestNextFile (Char *szPath,Word wAttr)
{
   Char       *p;
   Char       *psz;
   HDIR        hdir = 1;

   if (FF_cLevels == 10) {

      fprintf (stderr,"macsync: error: Too many nesting levels.\n");
      return (1);
   };

   if ((p = malloc(FF_cbMaxBuf)) == NULL) {

      fprintf (stderr,"macsync: error: Out of heap space.\n");
      exit (1);
   };

   FF_cLevels++;
   FF_pffb    = (PFILEFINDBUF)p;
   FF_pffbCur = (PFILEFINDBUF)p;

   /**********************************************************************
    * Stick search pattern into szFF.
    **********************************************************************/

   strcpy (FF_sz,szPath);
   for (psz = FF_sz+strlen(FF_sz);  psz != FF_sz;  psz--) {

      if (*psz == '\\') {

         psz++;
         break;
      };
   };
   FF_psz = psz;

   /**********************************************************************
    * Now find all the matching patterns.
    **********************************************************************/

   FF_cMatches = 0xFFFF;

   DosFindFirst (
      szPath,    /* Pathname to search for (may include wildcard chars). */
      &hdir,     /* Directory search handle.                             */
      wAttr,     /* Search attributes.                                   */
      (PFILEFINDBUF)FF_pffb,  /* Buffer to hold search results.          */
      FF_cbMaxBuf,/* Size of buffer.                                     */
      &FF_cMatches, /* Sends requested # of matches, receives # found.    */
      0L         /* DWORD Reserved.                                      */
   );

   return (0);
}


Char *PSZNextFile ()
{

   while (FF_cMatches != 0) {

      FF_cMatches--;
      strcpy (FF_psz,(char *)FF_pffbCur->achName);
      FF_pffbCur = (PFILEFINDBUF) (FF_pffbCur->achName+FF_pffbCur->cchName+1);
      if (strcmp (FF_psz,".") != 0 && strcmp (FF_psz,"..") != 0)
        return (FF_sz);
   };

   return (NULL);
}


void UnnestNextFile()
{
   free ((void *)FF_pffb);
   FF_cLevels--;
}


Word RunCommand (PSZ szCommand,Word *wChildRC)
{
  char         szArgs[512];
  char        *psz;
  char         szExec[512];
  RESULTCODES  rc;
  Word         wRC;

  /***********************************************************************
   * Generate argument string just the way CMD.EXE likes it.
   ***********************************************************************/

  strcpy (szArgs,(char *)szCommand);
  for (psz = szArgs;  *(psz++) != ' ';  );
  *(psz-1) = 0;
  
  strcpy (szExec,szArgs);
  strupr (szExec);
  if (strstr(szExec, ".EXE") == NULL)
      strcat (szExec,".EXE");

  /***********************************************************************
   * Now try to run the sucker.
   ***********************************************************************/

  if ((wRC = DosExecPgm (NULL,0,EXEC_SYNC,szArgs,NULL,&rc,szExec)) == 0)
     *wChildRC = rc.codeResult;

  return (wRC);
}


Bool FIsDirectory (Char *szPath)
{
   Char        szTemp[128];
   Char       *psz;
   unsigned uAttr;

   strcpy (szTemp,szPath);
   psz = szTemp+strlen(szTemp);

   if (psz != szTemp) {

      if (*(psz-1) == '\\') *(psz-1) = 0;
   };

   return (
      (DosQFileMode (szTemp,&uAttr,0L) != 0)
    ? fFalse
    : ((uAttr & FILE_DIRECTORY) != 0)
   );
}


Bool FSyncDirectory (Char *szPath)
{
   Char        szTemp[512];
   Char       *psz;

   strcpy (szTemp,szPath);
   strupr (szTemp);
   psz = szTemp+strlen(szTemp);

   if (psz != szTemp) {

      if (*(psz-1) != '\\') {

         *(psz++) = '\\';
         *psz = 0;
      };
   };

   if (strstr (szTemp,szPCRoot) == NULL)
      return (fFalse);

   if (strcmp (szTemp,szPCRoot) == 0)
      return (fTrue);

   SeedNextDir ();

   while (psz = PSZNextDir ()) {

      if (strstr (szTemp,psz) != NULL) return (fTrue);
   };

   return (fFalse);
}


Bool FSyncFile (Char *szFile)
{
   Word        uAttr;
   Char        szDrive[3];
   Char        szDir[128];
   Char        szName[9];
   Char        szExt[4];

   if (DosQFileMode (szFile,&uAttr,0L) != 0 ||
       fCheckArchive && (uAttr & FILE_ARCHIVED) == 0)

      return (fFalse);

   _splitpath (szFile,szDrive,szDir,szName,szExt);
   strupr (szExt);
   strcat (szExt,",");
   return (strstr (szExts,szExt) != NULL);
}


/*************************************************************************
 * CFG_Read
 *
 * This function reads the config file specified by pszFile.  It returns
 * 0 if the read was successful, and some non-zero value if not.
 *
 * 
 *************************************************************************/

Word CFG_Read (Char *pszFile)
{
   FILE       *pf;
   Word        cLines;
   Char        szLine[512];
   Char        szTkn[512];
   Char       *psz;
   
   /**********************************************************************
    * Initialize global variables.
    **********************************************************************/

   szPCRoot[0]  = 0;
   szMacRoot[0] = 0;
   szDirs[0]    = 0;
   pszDirs      = szDirs;
   szExts[0]	= 0;

    /****
    Read in initial values from environment
    ****/
   if ((psz = getenv ("PCROOT")) != NULL) {

      strcpy (szPCRoot,psz);

      if (*(szPCRoot+strlen(szPCRoot)-1) != '\\')
         strcat (szPCRoot,"\\");

      /* Make szPCRoot uppercase - (t-alexch)	*/
      strupr(szPCRoot);

   };

   if ((psz = getenv("MACROOT")) != NULL) {

      strcpy (szMacRoot,psz);
      if (*(szMacRoot+strlen(szMacRoot)-1) != ':')
         strcat (szMacRoot,":");
   };

   if ((psz = getenv("COPY")) != NULL)
    {
	strcpy(vszCopy, psz);
	if (*(vszCopy+strlen(vszCopy)-1) != ' ')
	    strcat (vszCopy, " ");
    };

   /**********************************************************************
    * Try to open INI file.
    **********************************************************************/
   
   if ((pf = fopen (pszFile,"rt")) == NULL) {

      fprintf (stderr,"macsync: Can't open \"%s\".\n",pszFile);
      return (1);
   };

   /**********************************************************************
    * Parse the file.
    **********************************************************************/

   cLines = 0;

   while (fgets (szLine,sizeof(szLine),pf)) {

      cLines++;

      for (psz = szLine;  *psz && *psz <= ' ';  psz++);
      if (*psz == 0) continue;

      if ((psz = strtok (szLine,"=")) == NULL)
      {
	fprintf(stderr,"macsync: the \'=\' is missing\n");
	goto CFG_ReadError;
      }

      strcpy (szTkn,psz);
      strupr (szTkn);

      /*    If there is a COPY option, use it instead of vszCopy	(t-alexch) */
      if (strcmp (szTkn,"COPY") == 0)
      {

	if ((psz = strtok (NULL, "\n")) == NULL)
	{
	    fprintf(stderr, "macsync: error reading COPY\n");
	    goto CFG_ReadError;
	}

	if (strlen(psz) >= cbCmd)
	{
	    fprintf(stderr, "macsync: error: command line too long\n");
	    goto CFG_ReadError;
	}

	if (*vszCopy == '\0')
	    strcpy( vszCopy, psz );

      }

      else if (strcmp (szTkn,"EXT") == 0) {

         if ((psz = strtok (NULL,"\n")) != NULL)  {

            if (*psz != '.' && *psz != ',') 
               strcat (szExts,".");
            strcat (szExts,psz);
         };

         if (psz == NULL || strchr (psz,',') == NULL)
            strcat (szExts,",");

         strcat (szExts,"\t");
      }
      else if (strcmp (szTkn,"PCROOT") == 0) {

	 if ((psz = strtok (NULL,"\n")) == NULL)
	 {
	    fprintf(stderr, "macsync: error reading PCROOT\n");
	    goto CFG_ReadError;
	 }

	 if (*szPCRoot == '\0')
	 {
	   strcpy (szPCRoot,psz);

	   if (*(szPCRoot+strlen(szPCRoot)-1) != '\\')
	     strcat (szPCRoot,"\\");
	 }
      }
      else if (strcmp (szTkn,"MACROOT") == 0) {

	 if ((psz = strtok (NULL,"\n")) == NULL)
	 {
	    fprintf(stderr, "macsync: error reading MACROOT\n");
	    goto CFG_ReadError;
	 }

	 if (*szMacRoot == '\0')
	 {
	    strcpy (szMacRoot,psz);

	    if (*(szMacRoot+strlen(szMacRoot)-1) != ':')
	       strcat (szMacRoot,":");

	  }
      }
      else if (strstr (szLine,"DIR") == szLine) {

	 if ((psz = strtok (NULL," \n")) == NULL)
	 {
	    fprintf(stderr, "macsync: error reading DIR\n");
	    goto CFG_ReadError;
	 }

	 strupr(psz);		/* make it uppercase -(t-alexch) */

	 /* If the dir isn't rooted, root it in szPCRoot */
	 if (!( (*(psz+1)==':') || (*psz == '\\') ))
	    strcat (pszDirs, szPCRoot);

	 strcat (pszDirs,psz);

         if (*(pszDirs+strlen(pszDirs)-1) != '\\')
            strcat (pszDirs,"\\");

         pszDirs += strlen(pszDirs)+1;
         *pszDirs = 0;
      }
      else {
	 fprintf(stderr, "macsync: error: unrecognized config variable\"%s\"\n", szTkn);
         goto CFG_ReadError;
      };
   };

   fclose (pf);

   /**********************************************************************
    * Make sure we have a PC root, a Mac root, and some extensions.
    **********************************************************************/


   if (szPCRoot[0] == 0 || szMacRoot[0] == 0 || szExts[0] == 0 || vszCopy[0] == 0) {

      fprintf (stderr,"macsync: error: Missing PCROOT,MACROOT, EXT, or COPY.\n");
      return (1);
   };


   if (szDirs[0] == 0) {

      strcpy (szDirs,szPCRoot);
      *(szDirs+strlen(szDirs)+1) = 0;
   };

   return (0);

CFG_ReadError :

   fprintf (stderr,"macsync: error: %s (%u).\n",pszFile,cLines);
   return (1);
}


/*************************************************************************
 * Script Definitions.
 *************************************************************************/

#define ipszMaxInvalidFiles 5000

Char          *rgpszInvalidFiles[ipszMaxInvalidFiles];
Word           ipszInvalidFiles = 0;
FILE          *pfScript;


void DumpInvalidFiles ()
{
   Word        i;

   for (i = 0;  i < ipszInvalidFiles;  i++) {

      fprintf (stdout,"rgpszInvalidFiles[%u] = \"%s\".\n",i,
         rgpszInvalidFiles[i]
      );
   };
}
        

/*************************************************************************
 * AddInvalidFile
 *
 * This function adds the file name specified by psz to the list of invalid
 * file names.
 *
 *************************************************************************/

Word AddInvalidFile (Char *psz)
{
#define ichMax 5000

   static Char *pch = NULL;
   static Word  ich = ichMax;

   if (ich+strlen(psz)+1 >= ichMax) {

      if ((pch = malloc (ichMax)) == NULL) {

         fprintf (stderr,"macsync: out of heap space.\n");
         exit (1);
      };
      ich = 0;
   };

   rgpszInvalidFiles[ipszInvalidFiles++] = pch+ich;
   strcpy (pch+ich,psz);
   ich += strlen (psz) + 1;
   return (0);
}


/*************************************************************************
 * FindInvalidFiles
 *
 * This function finds all of the invalid files in the specified project.
 * It traverses the directory structure of the project inorder, starting
 * with the directory specified by szPath, and adds the name of each file
 * which is considered out of date.  A directory will only be traversed
 * if it is specified as updateable in the config.  Likewise, a file will
 * only be listed if it meets all the update requirements.
 * 
 *************************************************************************/

Word FindInvalidFiles (Char *szPath)
{
   Char       *psz,*psz2;
   Char        sz[128];

   if (FIsDirectory (szPath)) {

      if (FSyncDirectory (szPath)) {

         SeedNextPattern();

         while (psz = PSZNextPattern()) {

            strcpy (sz,szPath);
            psz2 = sz+strlen(sz);
            if (psz2 != sz) {

               if (*(psz2-1) != '\\') {

                  *(psz2++) = '\\';
                  *(psz2) = 0;
               };
            };
            strcat (sz,psz);

            if (NestNextFile (sz,FILE_NORMAL|FILE_READONLY|FILE_DIRECTORY) != 0) {

               fprintf (stderr,"macsync: error: Out of heap space.\n");
               exit (1);
            };

            while (psz = PSZNextFile()) {

               FindInvalidFiles (psz);
            };

            UnnestNextFile();
         };
       };
   }
   else {

      if (FSyncFile (szPath)) {

         fprintf (stdout,"macsync: \"%s\" is out of date.\n",szPath);
         AddInvalidFile (szPath);
      };
   };

   return (0);
}


/*************************************************************************
 * CompFileNames
 *
 * This function compares file names, using the directory path as the primary
 * key, the file name extension as the secondary key, and the file name
 * as the tertiary key.
 *
 *************************************************************************/

int CompFileNames (Char **ppsz1,Char **ppsz2)
{
   Char        szDrive1[3],szDrive2[3];
   Char        szDir1[128],szDir2[128];
   Char        szName1[9],szName2[9];
   Char        szExt1[10],szExt2[10];
   Int         i;

   _splitpath (*ppsz1,szDrive1,szDir1,szName1,szExt1);
   _splitpath (*ppsz2,szDrive2,szDir2,szName2,szExt2);

   if ((i = strcmpi (szDir1,szDir2)) != 0)
      return (i);

   if ((i = strcmpi (szExt1,szExt2)) != 0)
      return (i);

   return (strcmpi (szName1,szName2));
}

int CbStripChQvCb( Char ch, void* qv, Int cbOld )
{
  register CHAR  *pchSrc;
  register CHAR  *pchDst;
  register CHAR  *pchMax;
  register INT   cb;
  
  pchSrc = pchDst = (PCH)qv;
  pchMax = (PCH)qv + cbOld;
  cb = 0;
	
  while (pchSrc < pchMax)
  {
    if (*pchSrc != ch)
    {
      *pchDst++ = *pchSrc;
      cb++;
    }
    pchSrc++;
  }
  return cb;
}

/*************************************************************************
 * SyncFiles
 *
 * This function synchronizes the source files.
 *************************************************************************/

Word SyncFiles(void)
{
    Char szDrive[_MAX_DRIVE], szDir[_MAX_DIR], szName[_MAX_FNAME], szExt[_MAX_EXT+1];
    Char	szTempFile[L_tmpnam];
    FILE *	pfileTemp;
    Int     ipsz, ipszCur;
    Word    wRC = 0,
	    wRCChild;
    Word    uAttr;
    Char    szLine[256];
    Char    szCmd[128];

    if (ipszInvalidFiles < 1)
	return (0);

    /* Create temp file */
    (void)tmpnam( szTempFile );
    if ( (pfileTemp = fopen( szTempFile, "w" )) == NULL )
    {
	fprintf(stderr, "macsync: Can't open temp file\n");
	return(1);
    }

    for (ipsz=0; ipsz<ipszInvalidFiles; ipsz++)
    {
#ifdef DEBUG
	fprintf(stderr, "debug: [%d]=\"%s\"\n",ipsz,rgpszInvalidFiles[ipsz]);
#endif
	_splitpath ( rgpszInvalidFiles[ipsz], szDrive, szDir, szName, szExt );

	/* Start making the line for this file */

	strcpy( szLine, "copy " );

	/* Add the options per extension    */

	{
	    Char *pch1, *pch2;
	    strcat(szExt, ",");
	    pch1 = strstr (szExts,szExt) + strlen(szExt);
	    pch2 = strchr (pch1, '\t');
	    *pch2 = '\0';
	    strcat(szLine, pch1);
	    *pch2 = '\t';
	}

	strcat(szLine, " ");

	/* Add the PC file name */

	strcat(szLine, rgpszInvalidFiles[ipsz]);

	/*  Add the Mac destination */
	{
	    Char sz[128];
	    Char *psz;
	    strcpy(sz, ":\"");				/* :"                 */
	    strcat(sz, szMacRoot);			/* :"Frog:Help:       */
	    strcat(sz, szDir + strlen(szPCRoot) - 2);	/* :"Frog:Help:Inc\   */
	    strcat(sz,"\"");				/* :"Frog:Help:Inc\"  */
	    for (psz = sz; *psz; psz++)
		if (*psz == '\\') *psz = ':';		/* :"Frog:Help:Inc: */
	    *(sz + CbStripChQvCb( '\"', sz, strlen(sz))) = '\0';	/* strip quotes */

	    strcat (szLine, " \"");			/* "        */
	    strcat (szLine, sz);			/* "blah    */
	    strcat (szLine, "\"");			/* "blah"   */
	}
#ifdef DEBUG
	fprintf(stderr, "debug: %s\n", szLine);
#endif

	/*  Write the line to the file	*/
	fprintf(pfileTemp, "%s\n", szLine);
    } /* for */

    /* add an "exit" command to the end of the file */
    fprintf(pfileTemp, "exit\n");

    fclose( pfileTemp );

    /* Send the copy command */

#ifdef DEBUG
    fprintf( stderr, "cmd /c %s shell < %s\n", vszCopy, szTempFile );
#endif

    /* Get the location of CMD.EXE */
    if (getenv("COMSPEC") == NULL)
    {
	fprintf(stderr, "macsync: can't read COMSPEC\n");
	goto finish;
    }

    sprintf( szCmd, "%s /c %s shell < %s",
	getenv("COMSPEC"),
	vszCopy, szTempFile );

    if ((wRC = RunCommand(szCmd, &wRCChild)) != 0)
    {
	fprintf(stderr, "macsync: error %d: can't run \"%s\".\n", wRC, szCmd);
	goto finish;
    }

    /*	If the child completed okay */
    if (wRCChild == 0)
    {
	for (ipsz=0; ipsz<ipszInvalidFiles; ipsz++)
	{
	    if (wRC = DosQFileMode (rgpszInvalidFiles[ipsz], &uAttr, 0L))
	    {
		fprintf(stderr, "macsync: error: can't get file attribute for \"%s\"\n",rgpszInvalidFiles[ipsz]);
		goto finish;
	    }

	    if (wRC = DosSetFileMode (rgpszInvalidFiles[ipsz], uAttr & ~FILE_ARCHIVED,0L))
	    {
		fprintf(stderr, "macsync: error: can't set file attribute for \"%s\"\n",rgpszInvalidFiles[ipsz]);
		goto finish;
	    }
	} /* for */
    } /* if wRCChild == 0 */
    else
    {
	fprintf(stderr,"macsync: error in file transfer, so I didn't reset the archive bits\n");
    }

finish:
    remove(szTempFile);

    return(wRC);
}


/*************************************************************************
 * main
 *************************************************************************/

Word cdecl main (Word cszArgs, Char *rgszArgs[])
{
   Word        wRC,wRCChild;
   Word        isz;
   Char       *psz;
   Bool        fReadINI;
   Char        szDir[128];

   fprintf (stdout,"MacSync v1.1, (C) Microsoft Corp., 1990-1, all rights reserved.\n");

   /**********************************************************************
    * Initialize global variables.
    **********************************************************************/

   fSyncProject  = fFalse;
   fCheckArchive = fTrue;
   szPatterns[0] = 0;
   pszPatterns   = szPatterns;

   /**********************************************************************
    * Parse the command line.
    **********************************************************************/

   wRC           = 0;
   fReadINI      = fFalse;  

   for (isz = 1;  isz < cszArgs;  isz++) {

      psz = rgszArgs[isz];

      if (strcmp (psz,"-a") == 0) {

         fSyncProject = fTrue;
      }
      else if (strcmp (psz,"-x") == 0) {

         fCheckArchive = fFalse;
      }
      else if (strstr (psz,"-fc:") == psz) {

         if (!fReadINI) {

            if (wRC = CFG_Read (psz+4)) return (wRC);
            fReadINI = fTrue;
         }
         else {

            fprintf (stdout,"macsync: warning: \"%s\" ignored.\n",psz);
         }
      }
      else if (*psz != '-') {

         strcpy (pszPatterns,psz);
         pszPatterns += strlen(pszPatterns)+1;
         *pszPatterns = 0;
      }
      else {

         goto main_Error;
      }
   };

   if (!fReadINI) goto main_Error;

   if (szPatterns[0] == 0) {

      strcpy (szPatterns,"*.*");
      *(szPatterns+strlen(szPatterns)+1) = 0;
   };

   if (fSyncProject) {

      strcpy (szDir,szPCRoot);
   }
   else if (getcwd (szDir,sizeof(szDir)) == NULL) {

      fprintf (stderr,"macsync: error: Can't get current working directory.\n");
      return (1);
   };

   /**********************************************************************
    * Generate script, run script, and die.
    **********************************************************************/

   fprintf (stdout,"macsync: Generating invalid file list.\n");

   FindInvalidFiles (szDir);

   fprintf (stdout,"macsync: Optimizing invalid file list.\n");

   qsort (rgpszInvalidFiles,ipszInvalidFiles,sizeof (Char far *),CompFileNames);

   fprintf (stdout,"macsync: Synchronizing invalid file list.\n");

   wRC = SyncFiles ();

   return (wRC);

   /**********************************************************************
    * Fabulous on-line help system.
    **********************************************************************/

main_Error :

   fprintf (stderr,"usage: macsync -fc:<filename> [-a][-x][-h][<patterns>].\n");
   fprintf (stderr,"\n");
   fprintf (stderr,"where  -fc:<filename> specifies project config file;\n");
   fprintf (stderr,"       -a             syncs entire project;\n");
   fprintf (stderr,"       -x             specifies to ignore archive bit;\n");
   fprintf (stderr,"       -h             gives this nifty help message;\n");
   fprintf (stderr,"       <patterns>     specifies files/patterns to be updated.\n\n");

   return (1);
}
