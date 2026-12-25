/*
 * DSUSYS.C
 *
 * New functions for setup that pertain to processing system.ini file.
 *
 * Mike Colee
 * Copyright (C) Microsoft, 1989
 * March 6, 1989
 *
 * Description
 *
 * Use
 *
 * Special Information
 *
 * Modification History
 *  06/19/91 VS Changed logic to perform smart upgrade
 *  3/6/89, Mike Colee initial cut
 *
 */

#include <sys\types.h>
#include <sys\stat.h>
#include <io.h>
#include <string.h>
#include <stdio.h>
#include <dos.h>
#include <stdlib.h>
#include <malloc.h>
#include "hw_asm_c.inc"
#include "dsu_hdr.h" // standard header for DOS portion of setup

/* Local macro to improve readability */

#define UPDATE_INI_LINES(Struc) \
   if ( Struc.uFlags & UPG_EDITSYS ) \
      { \
      bRetVal &= fnUpdSysIniLine(BOOT_SECT_INI, Struc.szProf, Struc.szFile, STRIP); \
      bRetVal &= fnUpdSysIniLine(GPSZBOOT_DESC_INI, Struc.szDProf, Struc.szDesc, STRIP); \
      }

#define UPDATE_INI_LINE(Section, Struc) \
   if ( Struc.uFlags & UPG_EDITSYS ) \
     bRetVal &= fnUpdSysIniLine(Section, Struc.szProf,Struc.szFile,STRIP);

#define STR_NOT_EQUAL 1
#define WILD_SYMBOL   '?'

#define SYS_INI_LIMIT 4000U
#define WIN_INI_LIMIT 8000U



/* Static vars needed. */

BOOL gbSysIniBufValid = FALSE; // Global flag used to keep track of validity
BOOL gbWinIniBufValid = FALSE; // of the far buffer containing the system.ini
                               // and win.ini files.
// Local Prototypes

BOOL SpecialIniCompare(LPSTR, LPSTR);
BOOL fnProcess386Cookies(FILESPEC);
void fnProcessModSect(char *szOptModSect);

/* void fnWackyHackyLine(char * file, char * sec, char * tag, char * thing)
 *
 *  deals with things that get appended, like load= and drivers=
 */

BOOL fnWackyHackyLine(char * szFile, char * szSection,
		      char * szTag, char * szName)
{
    char szNew[MAX_INF_LINE_LEN];

    strcpy(szNew,szTag);
    if ( fnIniEdit(szFile,szSection,RETURN,szNew) ) {
       if (! fnMystrstr(szNew,szName) ) {
	  strcat(szNew," ");
	  strcat(szNew,szName);
	  if ( strlen(szNew) > MAXCMDLINELEN )
	     szNew[0] = '\0';
       }
       else
	  szNew[0] = '\0';
    }
    else
       fnConstructSysIniLine(szNew,szTag,szName,NO_STRIP);

    if (szNew[0])
      {
	 fnIniEdit(szFile,szSection,REMOVE,szTag);
	 if (!fnIniEdit(szFile,szSection,ADD,szNew))
	    return FALSE;
      }

    return TRUE;
}

/* BOOL fnProcess386Cookies(FILESPEC);
 *
 * Function will edit system.ini with any special win386 cookies and
 * devices that may need to be installed. This information was obtained
 * from the machine section of setup.inf.
 *
 * ENTRY: szCookies, pointer to string which describes cookies section
 *
 * EXIT: Boolean as to success of failure of function.
 *
 */
BOOL fnProcess386Cookies(szCookies)
FILESPEC szCookies;
{
   char     szSysIniLine[MAX_INF_LINE_LEN];
   char     szSystemFile[FILEMAX];
   char     szSysFileSect[MAX_PROF_LINE_LEN];
   PINF     pinfSectP;
   char     *p;
   static char szBoot[] = "boot";
   static char szDrivers[] = "drivers";

   // Find cookies section as specified at end of machine profile string
   if (!(pinfSectP = infFindSection(NULL,szCookies)))
   {
      char *sptr = SERR_013;
      fnPaintErrorText(CorruptInf,&sptr,FATAL,ExitOpt,0);
   }

   while ( pinfSectP )
      {
      infParseField(pinfSectP,COOKZ_SYS_FLD,szSystemFile,sizeof(szSystemFile));
      infParseField(pinfSectP,COOKZ_SECT_FLD,szSysFileSect,sizeof(szSysFileSect));
      infParseField(pinfSectP,COOKZ_DESC_FLD,szSysIniLine,sizeof(szSysIniLine));

      if (!strcmpi(szSystemFile,"specialdriver"))
	 {
	 // wants a special installable driver

	 // get the name
	 infParseField(pinfSectP,COOKZ_FILE_FLD,szSysIniLine,sizeof(szSysIniLine));

	 // skip drive index
	 p = szSysIniLine;
	 if (p[0] && p[1] == ':')
	    p += 2;

	 if (!fnWackyHackyLine(GPSZSYSINI,szBoot,szDrivers,p))
	    return FALSE;
	 }
      else if (szSystemFile[0])     // ignore lines with no file...
	 {
	 fnIniEdit(szSystemFile,szSysFileSect,REMOVE,szSysIniLine);
	 if (! fnIniEdit(szSystemFile,szSysFileSect,ADD,szSysIniLine) )
	    return FALSE;
	 }

      pinfSectP = infNextLine(pinfSectP);
      }
   return TRUE;
}

/* void fnConstructSysIniLine(char*, char*, char far*, BOOL);
 *
 * ENTRY:   szSysIniLine, Address of a buffer large enough to hold the
 *                        constructed system.ini line.
 *          ProfString,   The profile string to be used in constructing
 *                        the system.ini line.
 *          NameString,   The name of the driver, exe, or any string to
 *                        be placed after the profile string in the new
 *                        system.ini line.
 *          bCopyFlag,    This flag determines how the string will be con-
 *                        structed. If the flag is TRUE, the drive spec
 *                        will be stripped from the filename. If the flag is
 *                        FALSE, the drive spec will be left attached to the
 *                        string. This is done so that the windows half of
 *                        setup will be able to locate and copy the file.
 *
 * EXIT :   No exit value, newly constructed system.ini line will reside
 *          in buffer pointed to by szSysIniLine.
 *
 *
 */
void fnConstructSysIniLine(szSysIniLine,ProfString,NameString,bCopyFlag)
char        *szSysIniLine;
char        *ProfString;
char far    *NameString;
BOOL        bCopyFlag;
{
   char         szTmpString[MAX_INF_LINE_LEN];
   unsigned     end;

   strcpy(szSysIniLine,ProfString);
   end = strlen(szSysIniLine);
   szSysIniLine[end++] = EQUAL;
   szSysIniLine[end] = NULLCHAR;
   lstrcpy(szTmpString,NameString);
   if ( szTmpString[0] ) {              /* If not a null string */
      if ((szTmpString[1] == ':' && bCopyFlag && !IsDBCSLeadByte(*szTmpString) ) ||
          (szTmpString[1] == ':' && szTmpString[0] == OEM_ID && !IsDBCSLeadByte(*szTmpString)))
         strcat(szSysIniLine,(szTmpString + 2 ));
      else
         strcat(szSysIniLine,szTmpString);
   }
}

/* void fnTypeStrings(char *szType, char *szSubType, PKEYBOARDTYPE pKeyb);
 *
 * ENTRY: szType    - This must be a buffer of sufficent size to hold
 *                    a type=# string.
 *
 *        szSubType - This must be a buffer of sufficent size to hold
 *                    a subtype=# string.
 *
 *        pKeyb     - Pointer to keyboard information structure, needed
 *                    to gain access to type/subtype/profile information.
 *
 * DBCS Note - The type and subtype values are numerical and not subject to
 *             translation. (No DBCS Work needed here.)
 *
 * EXIT:  buffers provided will be filled with correct strings ready to
 *        be added to system.ini.
 *
 */
void fnTypeStrings(szType, szSubType, pKeyb)
char          *szType;
char          *szSubType;
PKEYBOARDTYPE  pKeyb;
{
   strcpy(szType,pKeyb->szTypeprof);
   strcat(szType,"=");
   if ( pKeyb->szTypesubtype[1] != '0' ) {
      *(szType + strlen(szType)) = pKeyb->szTypesubtype[1];
      *(szType + strlen(pKeyb->szTypeprof) + 2 ) = '\0';
   }
   strcpy(szSubType,pKeyb->szSubtypeprof);
   strcat(szSubType,"=");
   if ( pKeyb->szTypesubtype[3] != '0' ) {
      *(szSubType + strlen(szSubType)) = pKeyb->szTypesubtype[3];
      if ( ISDIGIT(pKeyb->szTypesubtype[4]) ) {
         *(szSubType + strlen(pKeyb->szSubtypeprof) + 2 ) = pKeyb->szTypesubtype[4];
         *(szSubType + strlen(pKeyb->szSubtypeprof) + 3 ) = '\0';
      }
      else
         *(szSubType + strlen(pKeyb->szSubtypeprof) + 2 ) = '\0';
   }
}

/* BOOL fnIniEdit(PSTR szIni,PSTR szSection,int iAction,PSTR szSysIniLine);
 *
 *  This function will either add or remove an entire line from the
 *  system.ini or win.ini file.
 *
 * ENTRY:    szIni - Name of the .ini file that is to be modified. Must
 *           be either win.ini or system.ini
 *
 *           szSection - section string, [boot], [system], or [win386]
 *           specifies section from which line will be added to. Ignored
 *           when removing an entry.
 *
 *           iAction, ADD | REMOVE | WRITE | RETURN | DISCARD_FIRST depending
 *           upon action(s) desired.
 *           PROF_LIST code means returning list of profile names for section
 *           szSysIniLine parameter supposed to be beginnning of array of
 *           strings with length MAX_NAME_LENGTH
 *
 *           szSysIniLine, buffer containing line to be added to .ini file.
 *           In the case of RETURN, this buffer will contain the line from
 *           system.ini; fnIniEdit() assumes szSysiniLine[] is at least
 *           MAX_INF_LINE_LEN bytes long. The line returned will be truncated
 *           to MAX_INF_LINE_LEN bytes (including the null terminator) if it
 *           exceeds this length.
 *
 * EXIT:     Returns bool value as to success or failure of function.
 *
 *
 */
BOOL fnIniEdit(szIni,szSection,iAction,szSysIniLine)
PSTR szIni;
PSTR szSection;
PSTR szSysIniLine;
int iAction;
{
#define ADD_CR_LF(lp)  *lp=CR,++lp,*lp=LF,++lp;

   BOOL            Result;
   BOOL            *pbBufValid;
   LPSTR           *szIniBuf, lpBuf;
   LPSTR static    szSysIniBuf;     // Points to system.ini buffer.
   LPSTR static    szWinIniBuf;     // Points to win.ini buffer.
   LPSTR           lpFileOffset;
   LPSTR           lpTo;
   int             fhDst, iLen, iBufLen;
   PSTR            szIniPath;
   char            szSect[20];
   char static     szWinIniPath[MAXPATHLEN];
   char static     szSysIniPath[MAXPATHLEN];

   char            szTemp[MAX_INF_LINE_LEN];
   char            *pTemp;
   unsigned        uSizeLimit = 0U, *puSize;
   unsigned        uBytesToMove;
   unsigned static uSysIniSize= 0U;
   unsigned static uWinIniSize= 0U; 


   /* First, setup for proper .ini file edit. Will be either win.ini or
      system.ini */

   if (!strcmpi(szIni,GPSZSYSINI)) {
      pbBufValid = &gbSysIniBufValid;
      szIniBuf  = &szSysIniBuf;
      szIniPath = szSysIniPath;
      puSize    = &uSysIniSize;
      uSizeLimit = SYS_INI_LIMIT;
   }
   else {
      pbBufValid = &gbWinIniBufValid;
      szIniBuf  = &szWinIniBuf;
      szIniPath = szWinIniPath;
      puSize    = &uWinIniSize;
      uSizeLimit = WIN_INI_LIMIT;
   }

   /* Were we asked to discard any current buffer contents before proceeding
    * with any other operations?
    */
   if ((iAction & DISCARD_FIRST) && *pbBufValid)
   {
      FFREE(*szIniBuf);             // Free the buffer.
      *pbBufValid = FALSE;          // Invalidate the buffer.
      iAction &= ~DISCARD_FIRST;    // Clear discard flag and continue.
      if (! iAction)
         return(Result);
   }

   /* Early out, if buffer not valid and the only request is a write. */
   if ((iAction == WRITE) && ! *pbBufValid)
      return TRUE;

   if (! *pbBufValid)
   {

      /* Read in file. If buffer is passed - don't allocate         */

      ExpandFileName(GPSZROOT,szIniPath);            // Get path to root
      catpath(szIniPath,szIni);                      // Cat with system.ini.
      if (!(lpBuf = fnLoadFile(szIniPath,uSizeLimit,puSize)))
      {
         ExpandFileName(GPSZSYS,szIniPath);          // Get path to installation.
         catpath(szIniPath,szIni);                   // Cat with system.ini.
         if (!(lpBuf = fnLoadFile(szIniPath,uSizeLimit,puSize)))
         {
           if ( gbIsMaint )
           {
              DosCwd(szIniPath);
              catpath(szIniPath,szIni);
              lpBuf = fnLoadFile(szIniPath,uSizeLimit,puSize);
           }
         }

         if (!lpBuf)
         {
            FFREE(*szIniBuf);
            return FALSE;
         }
      }
      *pbBufValid = TRUE;             // File loaded, buffer now valid !
      *szIniBuf = lpBuf;
   }


   lpFileOffset = *szIniBuf;
   /* Bypass any extraneous whitespace and seek to first line. */
   while ( ISWHITE(*lpFileOffset) && *lpFileOffset != 0 )
      lpFileOffset = AnsiNext(lpFileOffset);
   if (! (*lpFileOffset) )
      return FALSE;

   // Prepare section name.

   strcpy(szSect,"[");
   if (szSection)
      strcat(szSect,szSection);
   strcat(szSect,"]");

   /* Perform ADD operation if required                        */

   if (iAction & ADD)
   {
      Result = FALSE;

      /* Search for a given section in buffer                  */
      while ( !ISEOF(*lpFileOffset) &&
              strncmpinf(szSect,lpFileOffset,strlen(szSect)) )
         lpFileOffset = fnNextConfigLine(lpFileOffset);

      /* Create string which we want to insert in buffer       */
      szTemp[0] = '\0';
      lpTo = szTemp;
      *lpTo = '\0';

      /* If section was not found - insert it's name first, otherwise
       * skip line with section name to add after it
       */
      if ( ISEOF(*lpFileOffset) )
      {
         ADD_CR_LF(lpTo);
         lpTo = fnCopyBuf((LPSTR) szSect,lpTo,strlen(szSect));
         ADD_CR_LF(lpTo);
         *lpTo = '\0';
      }
      else
         lpFileOffset = fnNextConfigLine(lpFileOffset);

      /* Now add line content to the inserted string and CR_LF */
      lpTo = fnCopyBuf((LPSTR)szSysIniLine,lpTo,strlen(szSysIniLine));
      ADD_CR_LF(lpTo);
      *lpTo = '\0';

      /* Check if we are able to insert without overwriting    */
      if ( (unsigned)(lstrlen(*szIniBuf) + strlen(szTemp) + 1 ) > *puSize )
         return FALSE;

      /* Now for all cases lpFileOffset is the place to insert */
      iLen = strlen(szTemp);

      /* The length includes null byte in the end              */
      iBufLen = lstrlen(lpFileOffset)+1;

      /* Move tail part ( right to the point ) safely to avoid
       * internal overwriting. It means copying starts from the end
       * of the block and is going toward beginning.
       */
      lmemcpyb(lpFileOffset+iLen,lpFileOffset,iBufLen);
      lmemcpy(lpFileOffset,(LPSTR) szTemp, iLen);

      return TRUE;

   }

   /* Process Other action codes                               */

   if ( iAction & ( REMOVE + RETURN + PROF_LIST ) ) {
      Result = FALSE;
      while ( strncmpinf(szSect,lpFileOffset,strlen(szSect)) && !ISEOF(*lpFileOffset) )
         lpFileOffset = fnNextConfigLine(lpFileOffset);
      if (!(*lpFileOffset))
         return FALSE;
      if ( iAction & PROF_LIST )
        lpFileOffset = fnNextConfigLine(lpFileOffset);
      while ( !ISEOF(*lpFileOffset) && Result == FALSE ) {
         lpTo = lpFileOffset;

         if ( iAction & PROF_LIST )
          {

#pragma message("No one calls fnIniEdit() with iAction == PROF_LIST any more.  The code to")
#pragma message("process this case may be safely removed.")

            pTemp = szTemp;
            uBytesToMove = MIN(fnLinelenl(lpFileOffset),MAX_INF_LINE_LEN-1);
            fnCopyBuf(lpFileOffset,szTemp,uBytesToMove);
            while (uBytesToMove-- > 0 && ! ISCRLF(*pTemp) )
                pTemp = OFFSET(AnsiNext(pTemp));
            *pTemp = '\0';

            infParseField(szTemp,0,szSysIniLine,MAX_NAME_LENGTH);
            szSysIniLine+=MAX_NAME_LENGTH;
            *szSysIniLine = '\0';
          }
         else
          if ( !SpecialIniCompare(szSysIniLine,lpFileOffset) ){
            if (iAction & RETURN)
            {
               /* Make certain the line copied from SYSTEM.INI is limited to
                * min(MAX_INF_LINE_LEN, fnLinelenl(line)), including the null
                * terminator.  We don't want to overflow a buffer here.
                */
               uBytesToMove = MIN(MAX_INF_LINE_LEN - 1,
                                  fnLinelenl(lpFileOffset));
               fnCopyBuf(lpFileOffset,szSysIniLine,uBytesToMove);
               while (uBytesToMove-- > 0 && ! ISCRLF(*szSysIniLine))
                  szSysIniLine = OFFSET(AnsiNext(szSysIniLine));
               *szSysIniLine = '\0';
               Result = TRUE;
            }
            if (iAction & REMOVE) {
               lpFileOffset = fnNextConfigLine(lpFileOffset);
               fnCopyBuf(lpFileOffset,lpTo,0xffff);
               Result = TRUE;
            }
          }
         lpFileOffset = fnNextConfigLine(lpFileOffset);

         if ( *lpFileOffset == '[' )
            break;

      }
   }

   if (iAction & WRITE && *pbBufValid) {
      Result = FALSE;
      if ((fhDst = FCREATE(szIniPath)) == -1) {       // Create file.
         if ( DosExtError() == ERROR_ACCESSDENIED ) {
            pTemp=FileName(szIniPath);
            fnPaintErrorText(SysIniReadOnlyErr, &pTemp, NON_FATAL, ExitOpt, 0);
         }
         return Result;
      }
      if ( fnWriteFile(*szIniBuf,fhDst) != 0 )       // Write file.
         return Result;
      FFREE(*szIniBuf);                              // Free the buffer
      *pbBufValid = FALSE;                           // Invalidate buffer
      Result = TRUE;
   }
   return Result;
}

/*
 * SpecialIniCompare
 * -----------------
 *
 * This function perform specialized comparizon if wild_card symbol is
 * present. For now it is limited to %P == path replacement.
 *
 * ENTRY:
 *        Pattern string used for search
 *        Current .ini file string
 *
 * EXIT:  Returns bool value analoque to string comparison functions
 *        0 - strings are considered matched
 *        non-zero - strings are unmatched
 *
 */

BOOL SpecialIniCompare(LPSTR lpszSysIniLine,LPSTR lpFileOffset)
{
  char   szEditField[MAX_INF_LINE_LEN];
  char   szFileField[MAX_INF_LINE_LEN];
  char   szFileString[MAX_INF_LINE_LEN];
  LPSTR  lpPathPtr = NULL;
  LPSTR  lpFileName = NULL;
  LPSTR  lpFilePtr = NULL;
  unsigned uBytesToMove;

  /* Check if our wild_symbole is present in pattern string               */
  lpPathPtr = lstrchr(lpszSysIniLine,WILD_SYMBOL);

  /* If not - return result of case-insensitive compare for whole strings */
  if ( ! lpPathPtr || toupper(*(lpPathPtr+1)) != 'P' )
     return(lstrcmpni(lpszSysIniLine,lpFileOffset,lstrlen(lpszSysIniLine)));

  /* Skip wild_symbol and next ( we use double character combinations
   * analoque to printf
   */
  lpPathPtr += 2;

  /* Grab content of file current line and cut off CR/LF if present       */
  uBytesToMove = MIN(fnLinelenl(lpFileOffset),MAX_INF_LINE_LEN-1);
  fnCopyBuf(lpFileOffset,szFileString,uBytesToMove);
  lpFilePtr = szFileString;
  while (uBytesToMove-- > 0 && ! ISCRLF(*lpFilePtr) )
     lpFilePtr = OFFSET(AnsiNext(lpFilePtr));
  *lpFilePtr = '\0';

  /* Compare profile strings in pattern and file strings                  */
  if (!infParseField(lpszSysIniLine,0,szEditField,sizeof(szEditField)) )
     return STR_NOT_EQUAL;

  if ( !infParseField(szFileString,0,szFileField,sizeof(szFileField)) )
     return STR_NOT_EQUAL;

  if ( stricmp(szEditField, szFileField) )
     return STR_NOT_EQUAL;

  /* If they are the same - compare the rest of pattern and file string   */

  if ( !infParseField(szFileString,1,szFileField,sizeof(szFileField)) )
     return STR_NOT_EQUAL;

  /* Determine actual file name in parsed .ini line                       */
  lpFileName = (LPSTR) FileName(szFileField);
  if ( ! lpFileName )
     return STR_NOT_EQUAL;

  /* lpPathPtr now contain pointer to required file name                  */
  return(lstrcmpi(lpFileName,lpPathPtr));

}

/*
 * BOOL fnGetIniRHS(char *, char *, char *, char *);
 *
 * Function will return right-hand string from .ini file with given profile
 *
 *
 */
BOOL fnGetIniRHS(szIni, szSection, szProf, szRHS)
char *szIni;
char *szSection;
char *szProf;
char *szRHS;
{
   char szTemp[MAX_INF_LINE_LEN];
   char *pStr;

   strcpy(szTemp, szProf);
   szRHS[0] = '\0';

   if (! fnIniEdit(szIni, szSection, RETURN, szTemp))
      return FALSE;
   else
   {
      pStr = szTemp;
      while (*pStr != '=')
         pStr = OFFSET(AnsiNext(pStr));
      pStr = OFFSET(AnsiNext(pStr));

      strcpy(szRHS, pStr);
   }

   return(TRUE);
}


/* BOOL fnUpdSysIniLine(char* ,char*, char*, BOOL);
 *
 * Function will update a given system.ini profile string. This is done in
 * the following steps. First, the original prof string will be removed.
 * secondly, a new profile string will be constructed. Lastly, the newly
 * constructed profile string will be added to the system.ini file.
 *
 * ENTRY: szSect     - Pointer to string describing the section in
 *                     system.ini that this function will operate on.
 *
 *        szProfile  - Pointer to profile string that will be operated upon
 *                     by this function.
 *
 *        szRHS      - Pointer to right hand side string for the new profile
 *                     string.
 *
 *        bStripFlag - Booleen variable used to control whether the drive
 *                     spec is to be stripped from a filespec type RHS.
 *                     Value TRUE will strip. Value FALSE will not strip.
 *
 * EXIT:     function returns Boolean status as to sucess or failure of the
 *           update process.
 *
 * CALLS:    fnConstructSysIniLine(), to create the new system.ini entry.
 *           fnIniEdit(), to add the newly constructed system.ini line
 *             to the system.ini file, even if RHS is empty.
 *
 */
BOOL fnUpdSysIniLine(szSect,szProfile,szRHS,bStripFlag)
char     *szSect;
char     *szProfile;
char far *szRHS;
BOOL     bStripFlag;
{
   char szSysIniLine[MAX_INF_LINE_LEN];

   /* First, construct new system.ini string. */
   fnConstructSysIniLine(szSysIniLine, szProfile, szRHS, bStripFlag);

   /* Second, remove the old profile string from system.ini. */
   fnIniEdit(GPSZSYSINI, szSect, REMOVE, szProfile);

   /* Lastly, insert the new profile string into the system.ini file. */
   if (! fnIniEdit(GPSZSYSINI, szSect, ADD, szSysIniLine))
      return FALSE;

   return TRUE;
}

/* BOOL fnUpdateSysIniLine(char* ,char *, far char*, BOOL);
 *
 * Function will update a given system.ini profile string. This is done in
 * the following steps. First, the original prof string will be removed.
 * secondly, a new profile string will be constructed. Lastly, the newly
 * constructed profile string will be added to the system.ini file.
 *
 * ENTRY: szSect     - Pointer to string describing the section in
 *		       system.ini that this function will operate on.
 *
 *        szProfile  - Pointer to profile string that will be operated upon
 *                     by this function.
 *
 *        szRHS      - Pointer to right hand side string for the new profile
 *                     string.
 *
 *        bStripFlag - Booleen variable used to control whether the drive
 *                     spec is to be striped from a filespec type RHS.
 *                     Value TRUE will strip. Value FALSE will not strip.
 *
 * EXIT:     function returns Boolean status as to sucess or failure of the
 *           update process.
 *
 * CALLS:    fnConstructSysIniLine(), to create the new system.ini entry.
 *	     fnIniEdit(), to add the newly constructed system.ini line
 *			     to the system.ini file.
 *
 */
BOOL fnUpdateSysIniLine(char *,char*,char far*,BOOL);
BOOL fnUpdateSysIniLine(szSect,szProfile,szRHS,bStripFlag)
char       *szSect;
char       *szProfile;
char far   *szRHS;
BOOL       bStripFlag;
{
   char      szSysIniLine[MAX_INF_LINE_LEN];

   /* First, construct new system.ini string. */

   fnConstructSysIniLine(szSysIniLine,szProfile,szRHS,bStripFlag);

   /* Second, remove the old profile string from system.ini. */

   fnIniEdit(GPSZSYSINI,szSect,REMOVE,szProfile);

   /* Lastly, insert the new profile string into the system.ini file. */

   if (! fnIniEdit(GPSZSYSINI,szSect,ADD,szSysIniLine) )
      return FALSE;

   return TRUE;
}
/* BOOL fnUpdateWinIniLine(char* ,char *, far char*, BOOL);
 *
 * Function will update a given win.ini profile string. This is done in
 * the following steps. First, the original prof string will be removed.
 * secondly, a new profile string will be constructed. Lastly, the newly
 * constructed profile string will be added to the win.ini file.
 *
 * ENTRY: szSect     - Pointer to string describing the section in
 *                     win.ini that this function will operate on.
 *
 *        szProfile  - Pointer to profile string that will be operated upon
 *                     by this function.
 *
 *        szRHS      - Pointer to right hand side string for the new profile
 *                     string.
 *
 *        bStripFlag - Booleen variable used to control whether the drive
 *                     spec is to be striped from a filespec type RHS.
 *                     Value TRUE will strip. Value FALSE will not strip.
 *
 * EXIT:     function returns Boolean status as to sucess or failure of the
 *           update process.
 *
 * CALLS:    fnConstructSysIniLine(), to create the new win.ini entry.
 *           fnIniEdit(), to add the newly constructed win.ini line
 *                           to the win.ini file.
 *
 */
BOOL fnUpdateWinIniLine(szSect,szProfile,szRHS,bStripFlag)
char       *szSect;
char       *szProfile;
char far   *szRHS;
BOOL       bStripFlag;
{
   char      szWinIniLine[MAX_INF_LINE_LEN];

   /* First, construct new win.ini string. */

   fnConstructSysIniLine(szWinIniLine,szProfile,szRHS,bStripFlag);

   /* Second, remove the old profile string from win.ini. */

   fnIniEdit(GPSZWININI,szSect,REMOVE,szProfile);

   /* Lastly, insert the new profile string into the system.ini file. */

   if (! fnIniEdit(GPSZWININI,szSect,ADD,szWinIniLine) )
      return FALSE;

   return TRUE;
}

/* BOOL fnUpdDisplay(PDISPLAYTYPE pDisp);
 *
 * Function updates all system.ini and win.ini related variables required
 * for installing first time or changing the display type in maint mode
 * of setup.
 *
 * ENTRY: pDisp        - Pointer to Display info structure. Contains all
 *                       necessary information for installing a display.
 *
 * EXIT: BOOL - True == success. FALSE == Failure.
 */
BOOL fnUpdDisplay(pDisp)
PDISPLAYTYPE pDisp;
{
   OHANDLE      ohNew;
   INF_NODE_TAG InfObject;
   FILESPEC     szInfFile;
   register BOOL bRetVal = TRUE;

   /*
    * Open a new .inf file if necessary.
    * (Don't save the current defualt .inf file here since it will be set
    *  back to setup.inf at the end, anyway.)
    */
   ohNew = SetDefaultInfObject(pDisp->ohInfFile);

   /* Update display and display description in system.ini. */
   UPDATE_INI_LINES(pDisp->Drv)

   /* HACK :
    *   If displays profile entry was hacked ( FE by ATM or FaceLift )
    *   we want to write description line with profile name
    *   which is different from [boot] section.
    *   It should be separate entry in GI structure but it cause
    *   too many changes
    */
   if ( ( pDisp->uFlags & UPG_EDITSYS )&&
        (stricmp(pDisp->Drv.szProf,"display.drv") != 0 ) )
      bRetVal &= fnUpdSysIniLine(GPSZBOOT_DESC_INI,"display.drv",
                                 pDisp->Drv.szDesc,STRIP);

   /* END HACK */

   /* Put name of oem*.inf file into description section    */
   if ( (pDisp->ohInfFile != gohSetupInf) &&
        pDisp->uFlags & ( UPG_EDITSYS | UPG_OEM_DRIVER ) &&
        (! (pDisp->uFlags & UPG_OEM_PRESERVED) ) )
   {

         szInfFile[0] = '\0';
         AssertE(OBJECT2INF(pDisp->ohInfFile, (LPSTR)&InfObject));
         strcpy(szInfFile, InfObject.szInfFileName);
         strupr(szInfFile);

         if ( *szInfFile )
            bRetVal &= fnUpdSysIniLine(GPSZBOOT_DESC_INI,
                                       DISPLAY_INF_PROF,
                                       szInfFile,STRIP);
   }
   else
   {
      if ( *szInfFile )
         fnIniEdit(GPSZSYSINI,GPSZBOOT_DESC_INI,REMOVE,DISPLAY_INF_PROF);
   }

   /* Update display related files in system.ini. */
   UPDATE_INI_LINE(BOOT_SECT_INI, pDisp->Sysfon)
   UPDATE_INI_LINE(BOOT_SECT_INI, pDisp->Fixfon)
   UPDATE_INI_LINE(BOOT_SECT_INI, pDisp->Grb286)
   UPDATE_INI_LINE(BOOT_SECT_INI, pDisp->Oemfon)

   /* Save current display aspect ratio. */
   bRetVal &= fnUpdSysIniLine(GPSZBOOT_DESC_INI, ASPECT_PROF, pDisp->szAspect,
                              STRIP);

   /* If there is an optional mod section then let's process it. */

   if (pDisp->uFlags & UPG_EDITSYS)
     if (pDisp->szOptModSect[0])
        fnProcessModSect(pDisp->szOptModSect);

   /* Now, special case VDD, only if we're dealing with win386. */
   if (gbIs386)
   {
      /* Process entries for oldapp fonts. Because oldapp fonts
       * are not copied for preserved display - we will not edit
       * system.ini for their entries
       */

      if (! ((pDisp->uFlags & UPG_OEM_PRESERVED) && gbWin3to31))
         bRetVal &= fnGetOldAppFonts(pDisp);

      UPDATE_INI_LINE(GPSZSYSTEM_SECT_INI, pDisp->Vdd)
      UPDATE_INI_LINE(BOOT_SECT_INI, pDisp->Grb386)
   }

   if (gbIsMaint)
      bRetVal &= fnUpdateUserFonts(pDisp->szAspect);

#pragma message("Why don't we restore ohNew as the current default .inf file here?")
#pragma message("Why always SETUP.INF?")

   /* Restore SETUP.INF as the default .inf file. */
   SetDefaultInfObject(gohSetupInf);
   return bRetVal;
}

/* void fnProcessModSect(char *szOptModSect);
 *
 * Function will process an OptionalModSection idnetified by the function arg. The processing
 * involves parsing the .inf file section and making the specified changes to the specified
 * .ini file.
 *
 * EMTRY: szOptModSect - String pointer to section name to be processed.
 *
 * EXIT: None.
 *
 */
void fnProcessModSect(szOptModSect)
char *szOptModSect;
{
   PINF      pinf;
   char      szIniFile[MAX_SYS_INF_LEN];
   char      szSect[MAX_SYS_INF_LEN];
   char      szOld[MAX_INF_LINE_LEN];
   char      szNew[MAX_INF_LINE_LEN];

   if ( pinf = infFindSection(NULL,szOptModSect) )
   {  // Can we find named section ?
      do {
         // Is there a .ini file to be edited ?
         if ( infParseField(pinf,3,szIniFile,sizeof(szIniFile)) )
         {
            infParseField(pinf,4,szSect,sizeof(szSect));
            infParseField(pinf,5,szOld,sizeof(szOld));
            infParseField(pinf,6,szNew,sizeof(szNew));

            if ( szOld[0] )
               fnIniEdit(szIniFile,szSect,REMOVE,szOld);
            if ( szNew[0] )
            {
               if (! fnIniEdit(szIniFile,szSect,RETURN,szNew) )
                  fnIniEdit(szIniFile,szSect,ADD,szNew);
            }
         }
      } while ( pinf = infNextLine(pinf) );

      fnIniEdit(GPSZWININI,NULL,WRITE,NULL);
      fnIniEdit(GPSZSYSINI,NULL,WRITE,NULL);
   }
}

/*
 * Function checks if we really need to edit system.ini line
 * corresponding with pointed driver.
 * If flag FILECOPY is set - we decide to override existing line
 * if not - we look if flag EDITSYS is set.
 * If both flags are not set - it indicates that line should be preserved
 *
 */
BOOL fnDoWeEditIniLine(WINSYSFILE_PROF_INF *pIniStruc)
{
  char  szTmpBuff[MAX_INF_LINE_LEN];
  char  szSysFileName[MAX_FILE_SPEC];
  char  *pcName;

if (  *pIniStruc->szFile )

  if ( pIniStruc->uFlags & UPG_COPYFILE )
     return TRUE;

  else
    if ( pIniStruc->uFlags & UPG_EDITSYS )
       {
	  return TRUE;   // I disabled this function until we will get
	                 // clear understanding VS


	  strcpy(szTmpBuff, pIniStruc->szProf);
          fnIniEdit(GPSZSYSINI, BOOT_SECT_INI, RETURN, szTmpBuff);
          infParseField(szTmpBuff, 1, szSysFileName,sizeof(FILESPEC));

          pcName = FileName(pIniStruc->szFile);

          if ( strnicmp(szSysFileName, pcName,
                        strlen(szSysFileName) ) == 0 )



            return TRUE;
        }

   return FALSE;
}

/* BOOL fnUpdMachine(PMACHINETYPE pMachine);
 *
 * Function updates all system.ini and win.ini related variables required
 * for installing first time or changing the machine type in maint mode
 * of setup. Function will also copy all needed machine related files.
 *
 * ENTRY: pMachine - Pointer to Machine info structure. Contains all
 *                   necessary information for installing a machine.
 *
 * EXIT: BOOL - True == success. FALSE == Failure.
 *
 */
BOOL fnUpdMachine(pMachine)
PMACHINETYPE  pMachine;
{
   char         szTmpBuff[256];         // Scratch buffer
   register     BOOL bRetVal = TRUE;

   // Before changing system.drv line in system.ini file we will look into
   // existing line and if it is replaced by somebody - won't do it.

   UPDATE_INI_LINES(pMachine->Sysdrv)

   UPDATE_INI_LINE(BOOT_SECT_INI, pMachine->Keydrv)
   UPDATE_INI_LINE(BOOT_SECT_INI, pMachine->Comm)
   UPDATE_INI_LINE(BOOT_SECT_INI, pMachine->Sound)

   if ( gbIs386 && ( pMachine->Ebios.uFlags & UPG_EDITSYS ))
     {

      // Do the ebios VXD.

      fnStripList(pMachine->Ebios.szFile, szTmpBuff);
      bRetVal &= fnUpdSysIniLine(GPSZSYSTEM_SECT_INI,pMachine->Ebios.szProf,szTmpBuff,STRIP);

      }

   if ( gbIs386 && ( pMachine->uFlags & UPG_EDITSYS ))
   {
      if (pMachine->szCookies[0])
      {

         // Open a new .inf file if necessary.
         // (Don't save the current defualt .inf file here since it will be
         // set back to setup.inf at the end, anyway.)
         SetDefaultInfObject(pMachine->ohInfFile);

         bRetVal &= fnProcess386Cookies(pMachine->szCookies);

      }
   }
   SetDefaultInfObject(gohSetupInf);    // Make sure we're using the correct .inf file.
   return bRetVal;

}

/* BOOL fnUpdLanguage(PLANGTYPE pLang);
 *
 * Function updates all system.ini and win.ini related variables required
 * for installing first time or changing the language type in maint mode
 * of setup. Function will also copy all needed language related files.
 *
 * ENTRY: pLang - Pointer to Language info structure. Contains all
 *                necessary information for installing a Language.
 *
 * EXIT: BOOL - True == success. FALSE == Failure.
 *
 */
BOOL fnUpdLanguage(pLang)
PLANGTYPE pLang;
{
   register  BOOL bRetVal = TRUE;

   // We don't need to change to a different .inf file here.

   if ( pLang->LangDLL.uFlags & UPG_EDITSYS )
   {

       UPDATE_INI_LINES(pLang->LangDLL)

       bRetVal &= fnUpdateWinIniLine(INTL_SECT,S_LANG,pLang->szLang,STRIP);
   }

   SetDefaultInfObject(gohSetupInf); // Make sure we're using the correct .inf file.

   return bRetVal;
}

/* BOOL fnUpdMouse(PMOUSETYPE pMouse);
 *
 * Function updates all system.ini and win.ini related variables required
 * for installing first time or changing the mouse type in maint mode
 * of setup. Function will also copy all needed mouse related files.
 *
 * ENTRY: pMouse - Pointer to Mouse info structure. Contains all
 *                 necessary information for installing a Mouse.
 *
 * EXIT: BOOL - True == success. FALSE == Failure.
 *
 */
BOOL fnUpdMouse(pMouse)
PMOUSETYPE  pMouse;
{
   char      szMouseVxdList[MAX_VDD_LEN];
   register  BOOL bRetVal = TRUE;


   if ( gbIs386 && (pMouse->Vdd.uFlags & UPG_EDITSYS) ) {
      fnStripList(pMouse->Vdd.szFile,szMouseVxdList);

      bRetVal &= fnUpdSysIniLine(GPSZSYSTEM_SECT_INI,pMouse->Vdd.szProf,szMouseVxdList,STRIP);
   }

   UPDATE_INI_LINES(pMouse->Drv)

   /* If there is an optional mod section then lets process it ! */

   if ( pMouse->szOptModSect[0] && (pMouse->uFlags & UPG_EDITSYS))
   {

      // Open a new .inf file if necessary.
      // (Don't save the current defualt .inf file here since it will be set
      // back to setup.inf at the end, anyway.)
      SetDefaultInfObject(pMouse->ohInfFile);

      fnProcessModSect(pMouse->szOptModSect);
   }

   SetDefaultInfObject(gohSetupInf); // Make sure we're using the correct .inf file.

   return bRetVal;
}

/* FindDescriptionString()
 *
 * Searches the for an entry in a given section in the default .inf file
 * whose description string matches the given description string.
 *
 * ENTRY:   pszSect - Section to search.
 *          pszDesc - Description string to search for.
 *
 * EXIT:    PINF - Pointer to line with matching description string.  NULL if
 *                 none found.
 */
PINF FindDescriptionString(char *pszSect, char *pszDesc, unsigned uField)
{
   PINF pinfSectP;
   char szInfLine[MAX_INF_LINE_LEN];

   /* Look for requested section. */
   pinfSectP = infFindSection(NULL, pszSect);

   /* Search through section, one line at a time, looking for a match for the
    * given description string.
    */
   while (pinfSectP != NULL)
   {
      /* Parse line. */
      infParseField(pinfSectP, uField, szInfLine, sizeof(szInfLine));

      /* Does the description match? */
      if (! strcmp(szInfLine, pszDesc))
         return(pinfSectP);

      /* No match.  Advance to next line in section. */
      pinfSectP = infNextLine(pinfSectP);
   }

   /* No match found. */
   return(NULL);
}

/* DredgeUpSourceInfFile()
 *
 * Sets the source .inf file associated with a given description string as
 * the default .inf file.  Searches first SETUP.INF, then all other OEM*.INF
 * files.  Reuses logic used to fill device choice list boxes.
 *
 * ENTRY:   pszDescProfile - LHS of desciption string to look up in
 *                           SYSTEM.INI![boot.description].
 *          pszSect        - .inf file section to search for entry with
 *                           matching description string.
 *          uField         - .inf line index of description field.
 *
 * EXIT:    PINF - Pointer to first entry with matching description string.
 *                 NULL if none found.
 *
 * Restores original default .inf file if NULL is returned.  We guarantee
 * that the pointer returned is valid if the function is successful since the
 * current .inf file is always loaded.  But DON'T use the pointer returned if
 * you do anything that might cause the associated .inf file to be unloaded,
 * e.g., changing the default .inf object
 */
PINF DredgeUpSourceInfFile(char *pszSect, char *pszDescProfile,
                           unsigned uField)
{
   OHANDLE ohOriginal;
   OHANDLE ohSearchPath;
   OHANDLE ohInf;
   PINF pinfRetVal;
   char szDesc[MAX_DESC_LEN];

   if (fnGetSysIniDescString(szDesc, pszDescProfile))
   {
      /* Look in SETUP.INF, then in all OEM*.INF files, for an entry in the
       * given section whose description string exactly matches the
       * description string of the current setting.
       */

#pragma message("DON'T SEARCH SETUP.INF FIRST!  Only search the OEM*.INF files.")

      /* Keep track of the original default .inf file.  Check SETUP.INF
       * first.
       */
      ohOriginal = SetDefaultInfObject(gohSetupInf);

      /* Search section. */
      if ((pinfRetVal = FindDescriptionString(pszSect, szDesc, uField))
          != NULL)
         /* Found it! */
         return(pinfRetVal);

      /* We didn't find a matching description string in SETUP.INF.  Now
       * we'll check the OEM*.INF files.  Where should we be looking for the
       * OEM*.INF files?
       */
      ohSearchPath = bIsNetSetup ? gohSetupPath : gohSetupSystemPath;

      /* Create objects for each oem*.inf file in that directory.
       * N.b. : This function just adds objects, doesn't open files.
       */
      AddAllOEMToList(ohSearchPath);

      /* SETUP.INF is always the first .inf object - so begin with next. */
      ohInf = GLGetNextObject(GetInfListHandle(), gohSetupInf);

      /* Process all the OEM*.INF files. */
      while (ohInf)
      {
         if (! SetDefaultInfObject(ohInf))
         {
            char *pStr[1];
            INF_NODE_TAG InfObject;
            char szInfFile[MAX_FILE_SPEC];

            /* Can't read this .INF file, or out of memory!  Get associated
             * object to use its attributes.
             */
            AssertE(OBJECT2INF(ohInf, (LPSTR)&InfObject));
            strcpy(szInfFile, InfObject.szInfFileName);
            strupr(szInfFile);
            pStr[0] = szInfFile;
            fnPaintErrorText(OEMInfOpenFailure, pStr, NON_FATAL, ExitOpt,
                             EnterOpt, 0);
         }
         else if ((pinfRetVal = FindDescriptionString(pszSect, szDesc, uField))
                  != NULL)
            /* Found it! */
            return(pinfRetVal);

         ohInf = GLGetNextObject(GetInfListHandle(), ohInf);
      }

      /* Restore original default .inf file only if we didn't find the
       * desired source .inf file.
       */
      SetDefaultInfObject(ohOriginal);
   }

   return(NULL);
}

/* UseDisplaysInfFile()
 *
 * Sets up the current display's source .inf file as the default .inf file.
 * If the display's source .inf file cannot be found, uses SETUP.INF.
 *
 * ENTRY:   pDisplay - Pointer to display information structure.
 *
 * EXIT:    OHANDLE - Original default .inf file.
 */
OHANDLE UseDisplaysInfFile(PDISPLAYTYPE pDisplay)
{
   BOOL bNewDisplay;
   OHANDLE ohOriginal;

   /* Keep track of original .inf file. */
   ohOriginal = GetDefaultInfObject();

   /* Are we also installing new display files?  We are if the current
    * display is an OEM display that is not being preserved, and there is no
    * display driver file entry.
    */
   bNewDisplay = ! (pDisplay->uFlags & UPG_OEM_PRESERVED) &&
                 pDisplay->Drv.szFile[0];

   /* Do we already know which .inf file to use? */
   if (bNewDisplay && pDisplay->ohInfFile)
      /* Yes.  The user must have changed the display already. */
      SetDefaultInfObject(pDisplay->ohInfFile);
   else
   {
      /* No.  Have we already looked for the display's source .inf file? */
      if (pDisplay->ohCPInfFile)
         /* Yes.  Use it.  This .inf file is either SETUP.INF or the
          * display's source .inf file.
          */
         SetDefaultInfObject(pDisplay->ohCPInfFile);
      else
      {
         /* No.  Go dredge up the .inf file associated with the current
          * display description string in SYSTEM.INI.  This sets the default
          * .inf file.
          */
         if (! DredgeUpSourceInfFile(GPSZDISPLAY_SECT, pDisplay->Drv.szDProf,
                                     GENERAL_DESCRIPTION_FIELD))
         {
            /* Couldn't find an .inf file with a matching description.  Whine
             * about it in maintenance mode.  Just use SETUP.INF in first-
             * time Setup.
             */
            if (gbIsMaint)
               fnPaintErrorText(NoMatchingDesc, NULL, NON_FATAL, ExitOpt,
                                EnterOpt, 0);

            /* User said it was ok to use SETUP.INF by default. */
            SetDefaultInfObject(gohSetupInf);
         }

         /* Save the display's source .inf file, so we don't have to dredge
          * it up again.
          */
         pDisplay->ohCPInfFile = GetDefaultInfObject();

         /* If the description string was found in an .inf file other than
          * SETUP.INF, set flag indicating that the current display is an OEM
          * display.
          */
         if (pDisplay->ohCPInfFile != gohSetupInf)
            pDisplay->uFlags |= UPG_OEM_DRIVER;
      }
   }

   /* Return the original default .inf file. */
   return(ohOriginal);
}

/* fnUpdCodepage()
 *
 * Function updates all system.ini and win.ini related variables required
 * for installing first time or changing the codepage in maintenance mode
 * Setup. Function will also copy all needed codepage-related files.
 *
 * ENTRY:   pDisplay - Pointer to display information structure.  Contains
 *                     all necessary information for installing a codepage.
 *
 * EXIT:    BOOL - True == success. FALSE == Failure.
 *
 * N.b., fnUpdCodepage() skips some processing that will be performed by
 * fnUpdDisplay() if bNewDisplay is TRUE.
 */
BOOL fnUpdCodepage(pDisplay)
PDISPLAYTYPE pDisplay;
{
   OHANDLE ohNew;
   BOOL bNewDisplay;
   register BOOL bRetVal = TRUE;

   /* Set up display's source .inf file before processing. */
   ohNew = GetDefaultInfObject();
   UseDisplaysInfFile(pDisplay);

   /* Are we also installing new display files?  We are if the current
    * display is an OEM display that is not being preserved, and there is no
    * display driver file entry.
    */
   bNewDisplay = ! (pDisplay->uFlags & UPG_OEM_PRESERVED) &&
                 pDisplay->Drv.szFile[0];

   if (! bNewDisplay)
      UPDATE_INI_LINE(BOOT_SECT_INI, pDisplay->Oemfon)

   UPDATE_INI_LINE(GPSZKEYB_SECT_INI, pDisplay->Oemansibin)

   UPDATE_INI_LINE(GPSZSYSTEM_SECT_INI, pDisplay->WOAfon)
   bRetVal &= fnUpdSysIniLine(GPSZBOOT_DESC_INI, pDisplay->WOAfon.szDProf,
                              pDisplay->WOAfon.szDesc, STRIP);

   if (gbIs386 && ! bNewDisplay)
      bRetVal &= fnGetOldAppFonts(pDisplay);

   bRetVal &= fnUpdSysIniLine(GPSZBOOT_DESC_INI, CODEPAGE_PROF, pDisplay->szCodepage,
                              STRIP);

#pragma message("Why don't we restore ohNew as the current default .inf file here?")
#pragma message("Why always SETUP.INF?")

   /* Restore SETUP.INF as the default .inf file. */
   SetDefaultInfObject(gohSetupInf);

   return(bRetVal);
}

/* BOOL fnUpdKeyboard(PKEYBOARDTYPE pKeyb);
 *
 * Function updates all system.ini and win.ini related variables required
 * for installing first time or changing the keuboard type in maint mode
 * of setup. Function will also copy all needed keyboard related files.
 *
 * ENTRY: pKeyb - Pointer to Keyboard info structure. Contains all
 *                necessary information for installing a keyboard.
 *
 * EXIT: BOOL - True == success. FALSE == Failure.
 *
 */
BOOL fnUpdKeyboard(pKeyb)
PKEYBOARDTYPE  pKeyb;
{
   char      szType[8];
   char      szSubType[11];
   register  BOOL bRetVal = TRUE;

#if 0

   /* First, update oemansi.bin file for current code page. */

   if (gbIsMaint)
   {
      // Open a new .inf file if necessary.
      // (Don't save the current defualt .inf file here since it will be set
      // back to setup.inf at the end, anyway.)
      SetDefaultInfObject(pKeyb->ohInfFile);

      fnGetXlat(pKeyb->Oemansibin.szFile);
   }

#endif

   /* For the keyboard section we need to get the type / subtype        */
   /* entries into system.ini. So, first prepare the strings, and then  */
   /* write them into the system.ini buffer.                            */

   if ( pKeyb->uFlags && UPG_EDITSYS )
   {
      fnTypeStrings(szType,szSubType,pKeyb);

      fnIniEdit(GPSZSYSINI,GPSZKEYB_SECT_INI,REMOVE,pKeyb->szTypeprof);
      fnIniEdit(GPSZSYSINI,GPSZKEYB_SECT_INI,ADD,szType);

      fnIniEdit(GPSZSYSINI,GPSZKEYB_SECT_INI,REMOVE,pKeyb->szSubtypeprof);
      fnIniEdit(GPSZSYSINI,GPSZKEYB_SECT_INI,ADD,szSubType);

      bRetVal &= fnUpdSysIniLine(GPSZBOOT_DESC_INI,pKeyb->szDescprof,pKeyb->szDrvdesc,STRIP);
   }

   SetDefaultInfObject(gohSetupInf);
   return bRetVal;
}


/***************************************************************************

fnUpdNetwork
------------

DESCRIPTION:

   Function handles any network related setup work required for a specific
   type of network.

   ENTRY: pNet - Pointer to Network information structure. All network
                related information can be found here.

   EXIT: Booleen as to success or failure of function call.



HISTORY:

   Modified by:      Date:       Comment:

   PAK               1/28/91     Removed Maintenance mode check before
                                 before updating Vdd.szFile, Win.ini, and
                                 System.ini.

***************************************************************************/
BOOL fnUpdNetwork(pNet)
PNETWORKTYPE  pNet;
{
   char      szNetVxdList[MAX_VDD_LEN];
   register  BOOL bRetVal = TRUE;

   // Open a new .inf file if necessary.
   // (Don't save the current defualt .inf file here since it will be
   // set back to setup.inf at the end, anyway.)
   SetDefaultInfObject(pNet->ohInfFile);

   if ( gbIs386 && (pNet->Vdd.uFlags & UPG_EDITSYS))
   {
      szNetVxdList[0] = '\0';
      fnStripList(pNet->Vdd.szFile,szNetVxdList);
      bRetVal &= fnUpdSysIniLine(GPSZSYSTEM_SECT_INI,pNet->Vdd.szProf,szNetVxdList,STRIP);
   }

   /* Update description string and network driver entry. */

   UPDATE_INI_LINES(pNet->Drv)

   /* Now, do we have any Win.ini work to do for this net ? */

   if ( pNet->uFlags & UPG_EDITSYS )
     {
       if ( pNet->szWininisect[0] )
          bRetVal &=  fnProcessNetSection(pNet->szWininisect,GPSZWININI);

       /* Now, do we have any System.ini work to do for this net ? */

       if ( pNet->szSysinisect[0] )
	  bRetVal &= fnProcessNetSection(pNet->szSysinisect,GPSZSYSINI);

       /* look for version specific .INI information */

       if ( pNet->szVersionSection[0] )
	  bRetVal &= fnProcessNetSection(pNet->szVersionSection,GPSZSYSINI);

     }

   SetDefaultInfObject(gohSetupInf);     // Make sure we're using the correct .inf file.
   return bRetVal;

}

/* BOOL fnProcessNetSection(char *szSectName, char *szIniFileName);
 *
 * Given a pointer to a special network section in setup.inf, this function
 * will process the information in that section. The special network
 * sections consist of:
 *
 * [SECT_NAME]
 * IniSect,LHS,RHS
 * IniSect,LHS,RHS
 * n ...
 *
 * Where: IniSect = The section of the .ini file where the information will
 *                  be added.
 *        LHS     = The left hand side information.
 *        RHS     = The right hand side information.
 *
 * ENTRY: szSectName    - The name of the setup.inf section to process.
 *
 *        szIniFileName - Name of .ini file to edit. (system.ini or win.ini).
 *
 * EXIT: Boolean value as to success or failure of the function.
 *
 * NOTES: This function special cases the load= entry in win.ini. If this
 *        entry is being modified, it will be appended to rather than
 *	  replaced.
 *
 * Craig's NOTES: This function has been expanded to allow the syntax,
 *
 *   command=IniSec,LHS,RHS
 *
 * where the command is <name>.INI.  If the command does not end in .INI then
 * the command is ignored.  This is for the new network version installation
 * format.  The command then overrides the default ini name.
 *
 */
BOOL fnProcessNetSection(szSectName,szIniFileName)
PSTR   szSectName;
PSTR   szIniFileName;
{
   PINF      pinfSectP;
   char      szLHS[MAX_INF_LINE_LEN];
   char      szRHS[MAX_INF_LINE_LEN];
   char      szNewIniLine[MAX_INF_LINE_LEN];
   char      szIniSect[MAX_SECT_NAME_LEN];
   char      szCommand[MAX_INF_LINE_LEN];
   char    * p;
   char    * pIniFile;

   for (pinfSectP = infFindSection(NULL,szSectName);
       pinfSectP;		       /* While not end of section */
       pinfSectP = infNextLine(pinfSectP))
   {
      infParseField(pinfSectP,2,szLHS,sizeof(szLHS));
      infParseField(pinfSectP,3,szRHS,sizeof(szRHS));
      infParseField(pinfSectP,1,szIniSect,sizeof(szIniSect));

      szCommand[0] = '\0';
      infParseField(pinfSectP,0,szCommand,sizeof(szCommand));
      if (szCommand[0])
   {
	  for (p = szCommand; *p && *p != '.'; p++)
	      ;
	  if (strcmpi(p,".INI"))
	      continue;

	  pIniFile = szCommand;
	}
      else
	  pIniFile = szIniFileName;

      /* If we need to add name to the "load=" profile string in win.ini
         we need to concatenate given name. Otherwise we will check if line
         with given LHS exist in given section and if not - add it.
         If it exist we will always replace it because it is quite possible
         that user had value set for other purposes and network .drvs are
         very sensitive to the settings in system.ini
         */

      if ( strcmpi(szLHS,"load") || strcmpi(pIniFile,GPSZWININI) ) {

         fnConstructSysIniLine(szNewIniLine,szLHS,szRHS,NO_STRIP);

	 if ( szNewIniLine[0] ) {

	    // do not remove if adding a device= line to system.ini
	    if (strcmpi(szIniSect,"386Enh") || strcmpi(szLHS,"device"))
		fnIniEdit(pIniFile,szIniSect,REMOVE,szLHS);

	    if (! fnIniEdit(pIniFile,szIniSect,ADD,szNewIniLine) )
	       return FALSE;
	 }
      } else {
	 if (!fnWackyHackyLine(pIniFile,szIniSect,szLHS,szRHS))
	    return FALSE;
      }
   }
   return TRUE;
}

/* void fnSpecial_Processing(void);
 *
 * Function will make any necessary "special" modifications to system.ini
 * that may be required by some hardware/software.
 *
 * ENTRY: None.
 *
 * EXIT: None.
 *
 */
void fnSpecial_Processing(void)
{
   char    szBuf[MAX_INF_LINE_LEN];
   char    szProfileStr[MAX_PROF_LINE_LEN];
   char    szRHS[MAX_PROF_LINE_LEN];

   /* To assure that boneheads will not try to print the readme file from notepad
      in the windows half of setup and dick themselves, we set spooler=no here. */

   fnUpdateWinIniLine(WINDOWS_SECT,SPOOLER,NO,FALSE);

   /*
    * Special processing code for 3-Com eitherlink cards in MicroChannel
    *  PS/2 machines. They need a DMA Buffer Size adjustment.
    */

   if ( gbRunDiagnosisTests )
   {
      if ( fnIsMicroChannel() )
      {
         if ( fnLocate_PS2adapter(EITHER_NET) )
         {
            if (infGetProfileString(NULL,GPSZSPECIAL_ADAPT_SECT,"eitherlink",
                                    szBuf,sizeof(szBuf)))
            {
               infParseField(szBuf,1,szProfileStr,sizeof(szProfileStr));
               infParseField(szBuf,2,szRHS,sizeof(szRHS));
               fnUpdSysIniLine(GPSZSYSTEM_SECT_INI,szProfileStr,szRHS,STRIP);
            }
         }
      }
   }
   if ( gbUseMonoAttr )
      fnUpdSysIniLine(GPSZSYSTEM_SECT_INI,"MessageBackColor","0",NO_STRIP);

   /* Put the next "special process" code segment here. */
}


