/***************************************************************************

MODULE: BOOTUTIL.c - Utility functions for modifying CONFIG.SYS and
                     AUTOEXEC.BAT


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/18/91    Created from old file.c

***************************************************************************/
#ifndef DOSONLY
   #include <windows.h>    // for lstr...() prototypes
#else
   #include <malloc.h>
   #include <fcntl.h>
   #include <io.h>
#endif
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "sulib.h"

extern char *pszPATH;
extern char *pszSET;
extern BOOL bIsNetSetup;

char *gszNameDelimiters = " \n\t=/;.:\*+-";
char *pszINSTALL     = "INSTALL";
char *pszDEVICE      = "DEVICE";
char *pszDEVICEHIGH  = "DEVICEHIGH";
char *pszSIZE        = "SIZE";

/* These tokens are skipped at the beginning of an AUTOEXEC.BAT line when
 * parsing for a file specification in ExtractFileSpec().  The list should be
 * terminated by a NULL pointer. */

PSTR apszAutoLoadCookies[] = { "LH", "LOADHIGH", "LOADHI", "386LOAD", NULL };
PSTR apszConfigLoadCookies[] = { "LOADHI.SYS", "386LOAD.SYS", NULL };

void  fnTerminate(char*);
void  RemoveTailFill(LPSTR);

#ifndef DOSONLY
/* Local Prototypes */

char  *fnMyStrPath(char*, char*);
LPSTR MyExtractFileName(LPSTR);

/* fnEditPath
 *
 * Function will add the szSetupPath to the users path statement in the
 * autoexec.bat file. The szSetupPath will be the first location in the
 * path statement. The path can be in about a million fucked up forms
 * depending on the level of stupidity in the user. Here are a few to
 * think about. DOS will accept any of these.
 *
 *   PATH=C:\foo;C:\foobar;...
 *   SET PATH=C:\foo;C:\foobar;...
 *   PATH C:\foo;C:\foobar;...
 *   PATH =C:\foo;C:\foobar;...
 *   PATH= C:\foo;C:\foobar;...
 *   PATH = C:\foo;C:\foobar;...
 *
 * ENTRY: ExistingPath - near buffer containing the path statement to be
 *                       edited.
 *
 * EXIT:  BOOL, TRUE  = Path succesfully modified.
 *              FALSE = Path was too long after modification (path >= 128).
 *
 */
BOOL fnEditPath(char *ExistingPath, FPFNERR fpfnPathTooLong)
{
   char      TmpWorkSpace[3*MAXPATHLEN]; /* orig path=, sys path, win path */
   char      NewPathBuff[3*MAXPATHLEN];
   char      szSetupPath[MAXPATHLEN];
   char      szDiskPath[MAXPATHLEN];
   char      *Path;
   char      *InsertPoint;
   unsigned  i = 0;

   Path = ExistingPath;
   while ( *Path != 'h' && *Path != 'H' ) {  /* look for end of PATH */
      TmpWorkSpace[i] = *Path;
      ++Path, ++i;
   }
   TmpWorkSpace[i] = *Path++;             /* Cat on the 'h' or 'H'       */
   TmpWorkSpace[i+1] = *Path++;           /* Cat on a ' ' or an '='      */
   TmpWorkSpace[i+2] = '\0';              /* Terminate.                  */

   /* There may be extraneous crapola here so lets rid ourselvs of it. */

   while ( *Path == ' ' || *Path == '=' || *Path == '\t' )
      ++Path;

   strcpy(NewPathBuff,Path);

   /* now we have a "path =" or "path " null terminated string. Now we need
      to assure that in all cases of path editing, the users local windows
      installation directory comes before a shared windows directory. This
      of course is only relevent if we are doing a net setup. */

   ExpandFileName("0:",szSetupPath);
   strcat(TmpWorkSpace,szSetupPath);     /* Now cat the new path seg */
   strcat(TmpWorkSpace,";");             /* Cat on the seperator     */

   if ( (InsertPoint = fnMyStrPath(NewPathBuff,szSetupPath)) ) {
      *InsertPoint++ = '\0';
      while ( !ISEOL(*InsertPoint) && *InsertPoint != ';' )
         ++InsertPoint;
      if ( *InsertPoint == ';' )
         ++InsertPoint;
      strcat(NewPathBuff,InsertPoint);
   }
   if ( bIsNetSetup ) {
      ExpandFileName("1:",szDiskPath);
      strcat(TmpWorkSpace,szDiskPath);     /* Now cat the new path seg */
      strcat(TmpWorkSpace,";");            /* Cat on the seperator     */
      if ( (InsertPoint = fnMyStrPath(NewPathBuff,szDiskPath)) ) {
         *InsertPoint++ = '\0';
         while ( !ISEOL(*InsertPoint) && *InsertPoint != ';' )
            ++InsertPoint;
         if ( *InsertPoint == ';' )
            ++InsertPoint;
         strcat(NewPathBuff,InsertPoint);
      }
   }
   strcat(TmpWorkSpace,NewPathBuff);       /* Now the rest of the path */

   /* Last but not least, check to make sure we don't insert a path that
      is too long into the dudes autoexec.bat, also check to make sure
      we don't edit the path when there was no reason to */

   if ( strlen(TmpWorkSpace) > 127 ) /* DOS limit: 128 bytes - count byte */
   {
      fpfnPathTooLong();
      return FALSE;
   }
   else
   {
      if (! stricmp(TmpWorkSpace,ExistingPath) )
         return FALSE;
      strcpy(ExistingPath,TmpWorkSpace);   /* Put path back into orig buf */
      return TRUE;
   }
}

/* fnPathline
 *
 * Function determines if the string pointed to by sStrPtr is a path statement
 * of any one of three possible forms:
 *
 *   PATH=C:\foo;C:\foobar;...
 *   SET PATH=C:\foo;C:\foobar;...
 *   PATH C:\foo;C:\foobar;...
 *
 * Function returns true or false as to whether or not the string is a path
 * or not.
 *
 */
BOOL fnPathline(LPSTR sStrPtr)
{
  char szToken[160];
  char *sPtr;
  int  l;

   if ( !strncmpinf(pszPATH,sStrPtr,strlen(pszPATH)) ) { // First, check the easy case
      if ( sStrPtr[4] == SPACE || sStrPtr[4] == EQUAL || sStrPtr[4] == '\t' )
         return TRUE;
   }
   else {
      if ( !strncmpinf(pszSET,sStrPtr,strlen(pszSET)) ) {
         sStrPtr += strlen(pszSET);            // Advance past set statement
         while ( ISFILL(*sStrPtr) )            // Seek for beginning of path
            ++sStrPtr;

         l = MIN(fnLinelenl(sStrPtr),159);

         /* Create variable name ( equal strtoken ) */
         MyLstrcpyn((LPSTR)szToken,sStrPtr,l);

         sPtr = strtok(szToken,gszNameDelimiters);

         if ( !stricmp(pszPATH,szToken) )
            return TRUE;
      }
   }
   return FALSE;
}

/* fnMyStrPath
 *
 * Function will return BOOL value as to whether the Search string exists
 * any where within the source string. The difference between this func
 * the C run time func is that this one is simpler and is also not case
 * sensitive.
 *
 * ENTRY: szPath      - Char buffer to be searched.
 *
 *        szSearchStr - String that will be searched for.
 *
 * EXIT:  char* - Returns pointer to first char of string that matches.
 *
 *
 * WARNING: Source and search strings MUST be null terminated.
 *
 *
 */
char *fnMyStrPath(char *szPath, char *szSearchStr)
{
   unsigned      len;             // Get length of search string.

   len = strlen(szSearchStr);

   while (! ISEOL(*szPath) ) {
      if ( ! strnicmp(szPath,szSearchStr,len)) {
         if ( ISEOL(*(szPath + len)) || *(szPath + len) == ';' )
            return szPath;
      }
      szPath = OFFSET(AnsiNext(szPath));
   }
   return NULL;
}

/* fnTempLine
 *
 * Function determines if the string pointed to by sStrPtr is a temp
 * environment variable definition of the following form.
 *
 *   SET TEMP=C:\foo
 *
 * Function returns true or false as to whether or not the string is a temp
 * environment variable or not.
 *
 */
BOOL fnTempLine(LPSTR sStrPtr)
{
   while ( ISWHITE(*sStrPtr) )    // May be whitespace before set statement.
      ++sStrPtr;  // DBCS OK

   if (! strncmpinf("set temp",sStrPtr,8)) {
      sStrPtr += 8;
      if ( *sStrPtr == '=' || *sStrPtr == ' ' || *sStrPtr == '\t' )
         return TRUE;
   }

   return FALSE;
}
#endif // !DOSONLY

/* Insert
 *
 * Inserts a string into a string after making room for the new string.
 *
 * ENTRY: lpszInsertionPoint - Insertion point for lpszStringToInsert.
 *        lpszStringToInsert - String to be inserted beginning at
 *                             lpszInsertionPoint.
 *
 * EXIT: LPSTR - Pointer to end of concatenated strings.
 *
 * WARNING: Insert() assumes that there are lstrlen(lpszStringToInsert)
 *          free bytes after the null terminator of lpszInsertionPoint to use
 *          to move lpszInsertionPoint into.
 *
 */
LPSTR FAR PASCAL Insert(LPSTR lpszInsertionPoint, LPSTR lpszStringToInsert)
{
   int cbInsertionLength, cbOldLength, i;
   LPSTR lpszNewStart = lpszInsertionPoint;

   // How many bytes do we have to displace?
   cbOldLength = lstrlen(lpszInsertionPoint);

   if ((cbInsertionLength = lstrlen(lpszStringToInsert)) > 0)
   {
      // What is the new starting point for the old string?
      lpszNewStart += cbInsertionLength;

      // Move old string (including null terminator) to make space for new
      // string to insert.
      for (i = cbOldLength; i >= 0; i--)
         *(lpszNewStart + i) = *(lpszInsertionPoint + i);

      // Fill in space with string to insert.
      for (i = 0; i < cbInsertionLength; i++)
         *(lpszInsertionPoint + i) = *(lpszStringToInsert + i);
   }

   // Return pointer to end of concatenated strings.
   return(lpszNewStart + cbOldLength);
}

/*
** MyExtractFileName
**
** Find the file name in a fully specified path name.
**
** Arguments:  lpszPathName - Path name from which to extract file name.
**
** Returns:    LPSTR - Pointer to file name in lpszPathName.
*/
LPSTR MyExtractFileName(LPSTR lpszPathName)
{
   LPSTR lpszLastComponent, lpsz;
   char  c;

   for ( lpszLastComponent = lpsz = lpszPathName;
         *lpsz != '\0';
         lpsz = AnsiNext(lpsz) )
   {
      c = *lpsz;
      if ( SLASH(c) || c == ':' )
         lpszLastComponent = AnsiNext(lpsz);
   }
   return(lpszLastComponent);
}

/*
** ExtractBaseFileName
**
** Extract the base file name from a full file name.  (File names only!  Not
** qualified path specifications.)
**
** Arguments:  lpszFullFileName - Full source file name.
**             lpszBaseNameBuf  - Buffer to hold base file name.
**
** Returns:    int - Length of base file name (not including null terminator).
**
** N.b., lpszBaseNameBuf must have space for 9 bytes (8-byte base name + null
** terminator).
*/
int ExtractBaseFileName(LPSTR lpszFullFileName, LPSTR lpszBaseNameBuf)
{
   int i = 0;

   while (*lpszFullFileName        &&
          *lpszFullFileName != '.' &&
          i++ < 8)
      *lpszBaseNameBuf++ = *lpszFullFileName++;

   *lpszBaseNameBuf = '\0';

   return(i);
}

/***************************************************************************

ExtractFileSpec
---------------

   This procedure will extract the file specification from a string
   which may contain a load specification, for a given device or TSR.
   The string will have been previously extracted from the CONFIG.SYS file
   or the AUTOEXEC.BAT file.  Strings extracted from CONFIG.SYS will have
   been previously stripped of their DEVICE= specification.  E.g.

      DEVICE=C:\386MAX\386LOAD.SYS /R /S:1234 C:\DOS\MOUSE.SYS
   will be passed in as:
      C:\386MAX\386LOAD.SYS /R /S:1234 C:\DOS\MOUSE.SYS

   Also,
      DEVICEHIGH SIZE=1FFF D:\WIN31\RAMDRIVE.SYS 1024 /E
   will be passed in as:
      D:\WIN31\RAMDRIVE.SYS 1024 /E


   A line may contain a load high specification as in the 386MAX
   example given above.  If a given line contains a valid load high
   specification in the first portion of the line, the device we are
   looking for can be in any other portion of the line.  If there is not
   a valid load high specification in the first portion of the line,
   it must be a load of the device we are looking for.

   This procedure will return a NULL string in lpszBuffer
   if we don't find lpszBaseFile in an appropriate location
   in lpszLine.

   "Appropriate location" is defined as lpszBaseFileName
   being in the first meaty portion of lpszLine unless the
   first meaty portion of lpszLine is a loadhigh specification,
   in which case lpszBaseFileName can be found in any other
   subsequent meaty portion of szLineBuf.



ENTRY: lpszLine     - line to extract device from (null-terminated).
       lpszBaseFile - Base filename that we are trying to extract.
       lpszBuffer   - Buffer to fill in with file specification from
                      lpszLine.
       bDoConfig    - TRUE if lpszLine was extracted from CONFIG.SYS.
                      FALSE if lpszLine was extracted from AUTOEXEC.BAT.
       bFirstOnly   - Specifies whether lpszBaseFile must be found in
                      first meaty portion.

EXIT: Returns the file specfication of the device we are looking for in
      lpszBuffer. If the device is not found to be in an appropriate
      location, lpszBuffer will be a null string.

HISTORY:

   Modified by:      Date:       Comment:

   PAK               11/27/91    Created

***************************************************************************/
void ExtractFileSpec(LPSTR lpszLine, LPSTR lpszBaseFile,
                     LPSTR lpszBuffer, BOOL bDoConfig, BOOL bFirstOnly)
{
   LPSTR lpszTmp, lpsz = lpszLine, lpszStart;
   BOOL  bFirstPass = TRUE;
   BOOL  bFndLHCookie = FALSE;
   char  szTmp[MAXCMDLINELEN];

   /* Initialize return buffer. */
   *lpszBuffer = '\0';

   /* Skip any initial spaces and tabs as well as @
      (which are used in AUTOEXEC.BAT). */
   while ( ISFILL(*lpsz) || (*lpsz == '@') )
      lpsz = AnsiNext(lpsz);

   while ( !ISEOL(*lpsz) )
   {
      /* lpszStart contains beginning of current meaty portion. */
      lpszStart = lpsz;

      /* Skip until white space (or EOL) is found. */
      while ( !ISEOL(*lpsz) && !ISFILL(*lpsz) )
         lpsz = AnsiNext(lpsz);

      /* Skip until some more meat is found (or EOL). */
      while ( ISFILL(*lpsz) )
         lpsz = AnsiNext(lpsz);

      /* lpsz now points to the beginning of next meaty portion
         or to EOL. Make sure this meaty portion will fit in szTmp. */
      if ( (lpsz - lpszStart) < sizeof(szTmp) )
      {
         /* MyLstrcpyn will NULL terminate destination. I.e szTmp. */
         MyLstrcpyn(szTmp, lpszStart, lpsz - lpszStart);
      }
      else
      {
         /* If the first meaty portion is greater than MAXCMDLINELEN
            then just return, since whether it is a Loadhigh cookie or
            a valid device or exe we cannot process it properly.
            If this is not the first meaty portion, just skip over this
            portion, and assume this portion did not contain lpszBaseFile.
            Since we cant process this portion even if it does contain a
            valid TSR or device. Setting *szTmp to 0 will essentially
            terminate this portion of the loop. */
         if ( bFirstPass )
            break;
         else
            *szTmp = '\0';
      }

      if ( bFirstPass )
      {
         int i = 0;

         bFirstPass = FALSE;
     
         if ( !bFirstOnly )
         {
            if ( bDoConfig )
            {
               while ( apszConfigLoadCookies[i] )
               {
                  if ( fnMystrstr(szTmp, apszConfigLoadCookies[i]) )
                  {
                     bFndLHCookie = TRUE;
                     break;
                  }
                  i++;
               }
            }
            else
            {
               while ( apszAutoLoadCookies[i] )
               {
                  if ( fnMystrstr(szTmp, apszAutoLoadCookies[i]) )
                  {
                     bFndLHCookie = TRUE;
                     break;
                  }
                  i++;
               }
            }
         }
         
         /* if we didn't find a load high cookie at the beginning of the
            line then the beginning of the line must contain lpszBaseFile
            for this line to be a valid load line. */
         if ( !bFndLHCookie || bFirstOnly )
         {
            lpszTmp = MyExtractFileName(szTmp);
            if ( fnMystrstr(lpszTmp, lpszBaseFile) )
            {
               RemoveTailFill(lpszTmp);
               if ( lstrlen(lpszTmp) < MAX_FILE_SPEC )
                  lstrcpy(lpszBuffer, lpszTmp);
            }
            break;
         }
      }
      else
      {
         /* We must have found an LH cookie if we get to here.
            We will look through the remaining meaty portions one at a time
            for lpszBaseFile. */
         lpszTmp = MyExtractFileName(szTmp);
         if ( fnMystrstr(lpszTmp, lpszBaseFile) )
         {
            RemoveTailFill(lpszTmp);
            if ( lstrlen(lpszTmp) < MAX_FILE_SPEC )
            {
               lstrcpy(lpszBuffer, lpszTmp);
               break;
            }
         }
      }
   }
}

/*
** FileNamesMatch
**
** Determines whether or not a secondary file name matches a primary file
** name.  The primary file name must be fully specified.  The secondary file
** name may or may not include its extension.  The secondary matches the
** primary if the strings are identical (case-insensitive), or if the
** secondary matches the base name of the primary.
**
** Arguments:  lpszPrimary   - Primary (fully-specified) file name, e.g.,
**                             "MOUSE.COM".
**             lpszSecondary - Secondary file name, e.g., "MOUSE".
**
** Returns:    BOOL - TRUE if the secondary matches the primary.  FALSE if
**                    not.
*/
BOOL FileNamesMatch(LPSTR lpszPrimary, LPSTR lpszSecondary)
{
   char szBaseFileName[MAXFILESPECLEN];

   /* If secondary file is NULL then filenames cannot possibly match. */
   if ( !*lpszSecondary )
      return FALSE;

   /* Do the file names match exactly (case-insensitive)? */
   if ( !lstrcmpi(lpszPrimary, lpszSecondary) )
      return(TRUE);

   /* Get the base name of the primary. */
   ExtractBaseFileName(lpszPrimary, szBaseFileName);

   /* Does the base name of the primary match the secondary? */
   if ( !lstrcmpi(szBaseFileName, lpszSecondary) )
      return(TRUE);

   /* The file names do not match. */
   return(FALSE);
}

/*
** IsFileLine
**
** Determines if an AUTOEXEC.BAT line is an installation line for a given
** file.
**
** Arguments:  lpLine           - AUTOEXEC.BAT line to check (may end in
**                                CR / LF or '\0'), e.g.,
**                                "LH MOUSE /Y<CR><LF>".
**             lpszFullFileName - Full file name to check for, e.g.,
**                                "MOUSE.COM".
**
** Returns:    BOOL - TRUE if the given line is an installation line for the
**                    given file name.  FALSE if not.
*/
BOOL IsFileLine(LPSTR lpLine, LPSTR lpszFullFileName)
{
   char  szBaseFileName[MAX_FILE_SPEC];
   char  szLineBuf[MAXCMDLINELEN];
   char  szFileSpec[MAX_FILE_SPEC];

   if ( fnLinelenl(lpLine) > sizeof(szLineBuf) )
      return(FALSE);

   fnCopyBuf(lpLine, szLineBuf, fnLinelenl(lpLine));
   fnTerminate(szLineBuf);

   ExtractBaseFileName(lpszFullFileName, szBaseFileName);

   if ( fnMystrstr(szLineBuf, szBaseFileName) )
   {
      /* ExtractFileSpec will look for szBaseFileName in szLineBuf.
         If it is not found in an appropriate location, szFileSpec
         will be a NULL string. See ExtractFileSpec for a definition
         of "Appropriate location".  */
      ExtractFileSpec(szLineBuf, szBaseFileName, szFileSpec, DO_AUTOEXEC,
                      FALSE);

      if ( FileNamesMatch(lpszFullFileName, szFileSpec) )
         return(TRUE);
   }
   return(FALSE);
}



/***************************************************************************

DetermineDeviceExtent
---------------------

DESCRIPTION:

   This procedure will return the extent of a device from the given
   config.sys line.  This procedure is used when all the information
   (except the device path) contained in a config line needs to be
   maintained.

   ENTRY:  pszConfigLine e.g. "DEVICEHIGH SIZE=800 C:\windows\ramdrive.sys"
           pszDevice     e.g. "ramdrive.sys"

   EXIT:  returns TRUE if pszDevice is found in pszConfigLine and
          *ppszBegin and *ppszEnd wil point to the beginning and the end
          of the fully qualified path of the given device

HISTORY:

   Modified by:      Date:       Comment:

   PAK               10/17/91    Created

***************************************************************************/
BOOL FAR PASCAL DetermineDeviceExtent(char *pszConfigLine, char *pszDevice,
                                      char **ppszBegin, char **ppszEnd)
{
   char  c,*psz1,*psz2;

   *ppszBegin = pszConfigLine;
   *ppszEnd = NULL;

   if (!(psz1 = (char *)LOWORD((DWORD)fnMystrstr(pszConfigLine, pszDevice))))
      return FALSE;

   /* If we get to here pszDevice was found in pszConfigLine. */
   psz2 = pszConfigLine;

   /* Find beginning of fully qualified device. */
   while (psz2 < psz1)
   {
      c = *psz2;
      if (ISSEP(c) || ISFILL(c))
         *ppszBegin = psz2 + 1;
      psz2 = OFFSET(AnsiNext(psz2));
   }

   /* Find end of fully qualified device. */
   psz2 = psz1;
   c = *psz2;

   while (c && !ISWHITE(c))
   {
      psz2 = OFFSET(AnsiNext(psz2));
      c = *psz2;
   }
   *ppszEnd = psz2; /* point to character following last character in
                       device (either NULL or WHITE). */
   return TRUE;
}

/* strncmpinf
 *
 * Function compares N chars of strings without regard to case. I needed
 * this so that I could compare a string in near mem with a string in far
 * mem.
 *
 * ENTRY: Near string pointer, far string pointer, number of chars to comp.
 *
 * RETURNS: 0 if compare == ok. non zero if strings do not compare.
 *
 */
int FAR PASCAL strncmpinf(PSTR pch1, LPSTR pch2, int n)
{
   while (*pch1 && --n > 0 && toupper(*pch1) == toupper(*pch2))
      *pch1++,*pch2++;
   return toupper(*pch1) != toupper(*pch2);
}

/* fnCopyBuf
 *
 * Function moves the remaining contents of a text buffer from one location
 * within the buffer to a new location within the buffer. This is used to
 * either remove or make room for an entry in the file buffer.
 *
 * ENTRY: pointers To and From designate where the remaining portion of the
 *        buffer will be moved to. The new buffer will be NULL terminated.
 *
 * EXIT:  Returns pointer to next available char position in the buffer.
 *
 */
LPSTR fnCopyBuf(LPSTR pFrom, LPSTR pTo, unsigned iCnt)
{
   // While not End of buffer or end of count.

   while ( *pFrom && iCnt )
   {
      *pTo++ = *pFrom++;   /* Do the move.     */
      iCnt--;              /* Decrement count. */
   }

   /* If we copied all of pFrom, append NULL to destination (pTo). */
   if ( !*pFrom )
      *pTo = '\0';

   return pTo;
}

/* fnWriteFile
 *
 *  Function will determine length of buffer, write buffer out to file
 *  handle provided. Close the files, return condition of opertion.
 *
 */
int fnWriteFile(LPSTR szBuffer, int fh)
{
   unsigned   len;
   int        condition;

   len = lstrlen(szBuffer);
   if ( (unsigned)FWRITE(fh,szBuffer,len) != len )   /* Write Error ! */
      condition = FERROR();
   else
      condition = ERROR_OK;

   FCLOSE(fh);
   return condition;
}

/* fnLinelenl
 *
 * Returns length of buffer line up to and including any LF and CR chars.
 *
 * (far pointer version).
 *
 * ENTRY:    LPSTR to buffer
 * EXIT:     length of line.
 * WARNING:
 * EFFECTS:  No global data affected.
 *
 */
int fnLinelenl(LPSTR lpBuf)
{
   unsigned i = 0;

   while (!ISEOL(*lpBuf))
      {
      if (IsDBCSLeadByte(*lpBuf))
         {
         ++i;
         ++lpBuf;
         }
      ++i;
      ++lpBuf;
      }


   if ( ISCRLF(*lpBuf) )
   {
      ++i; ++lpBuf;
   }

   if ( ISCRLF(*lpBuf) )
   {
      ++i; ++lpBuf;
   }
   return i;
}

/* fnNextConfigLine
 *
 * Advances Far pointer into config.sys files to the first non-white char
 * of the next line in the buffer containing the file. Will return null
 * in the EOF case.
 *
 * ENTRY: Far pointer into buffer holding file.
 *
 * EXIT:  Far pointer into buffer holding file. NULL on EOF.
 *
 */
LPSTR FAR PASCAL fnNextConfigLine(LPSTR lpFileOffset)
{
   while ( !ISEOL(*lpFileOffset) )   //seek end of line.
      lpFileOffset = AnsiNext(lpFileOffset);

   /* seek to beginning of next line, or end of buffer. */

   if ( ISCRLF(*lpFileOffset) )
      lpFileOffset = AnsiNext(lpFileOffset);
   if ( ISCRLF(*lpFileOffset) )
      lpFileOffset = AnsiNext(lpFileOffset);

   while ( ISFILL(*lpFileOffset) )
      lpFileOffset = AnsiNext(lpFileOffset);

   return lpFileOffset;
}

/* fnTerminate
 *
 * Function seeks to the end of the buffer
 * appended and NULL terminates the buffer.
 *
 * ENTRY: buffer - Pointer to buffer containing path.
 *
 * EXIT:  None
 *
 */
void fnTerminate(char *Buffer)
{
   PSTR pszTmp;

   // Point to last character (probably LF)
   pszTmp = OFFSET(AnsiPrev(Buffer, Buffer + fnLinelenl(Buffer)));

   while(ISWHITE(*pszTmp))  // Back up to some meat.
      pszTmp = OFFSET(AnsiPrev(Buffer, pszTmp));

   pszTmp = OFFSET(AnsiNext(pszTmp));

   *pszTmp = '\0';
}

/* fnMystrstr
 *
 * Function will look for the search string in the source string.  Returns a
 * pointer to the start of the search string in the source string, if found.
 * If not found, returns NULL.  (Comparison is not case-sensitive.)
 *
 * ENTRY: szSrcStr    - Char buffer to be searched.
 *
 *        szSearchStr - String that will be searched for.
 *
 * EXIT:  Pointer to position in szSrcStr where first occurrence of
 *        szSearchStr was found.  NULL if szSearchStr is not found in
 *        szSrcStr.
 *
 * WARNING: Source and search strings MUST be null terminated.
 */
LPSTR fnMystrstr(LPSTR lpszSrcStr, LPSTR lpszSearchStr)
{
   unsigned len;              // Get length of search string.

   len = lstrlen(lpszSearchStr);

   while ( !ISEOL(*lpszSrcStr) )
   {
      if ( !lstrcmpni(lpszSrcStr, lpszSearchStr, len) )
         return(lpszSrcStr);

      lpszSrcStr = OFFSET(AnsiNext(lpszSrcStr));
   }

   return(NULL);
}

/*
 * StrHasMeat - Returns TRUE if input String has NON-WHITE characters.
 *
 * WHITE == /t || /n || /r || ' '
 *
 */
BOOL StrHasMeat(PSTR pstr)
{
   char c = *pstr;

   /* Skip All WHITE space. */
   for (c = *pstr; ISWHITE(c) ; c = *++pstr)
      ;

   if (c)
      return TRUE;
   else
      return FALSE;
}
      
/***************************************************************************

GetUnusedName
-------------

DESCRIPTION:

   This procedure will rename a file by replacing the extension with a
   sequence of digits starting at 000.  The procedure will keep incrementing
   the extension until an unexisting file is found.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               7/9/91      Created

***************************************************************************/
int FAR PASCAL GetUnusedName(char *pszOldName, char *pszNewName)
{
   char  *pszTmp, *pszExt;

   /* if not fully qualified, fail */
   if ((pszOldName[1] != ':') || (pszOldName[2] != '\\'))
   {
      *pszNewName = '\0';
      return GUN_FAILURE;
   }

   /* Create New File name from old file name */
   lstrcpy(pszNewName, pszOldName);

   if (!FindAnyFile(pszOldName))
      return GUN_SAME;

   /* skip over drive and root specifier */
   pszTmp = pszNewName + 3;

   /* initialize pointer to extension */
   pszExt = NULL;

   /* look for last '.' after last '\' */
   while (*pszTmp)
   {
      if (*pszTmp == '\\')
         pszExt = NULL;
      else if (*pszTmp == '.')
         pszExt = pszTmp;

      pszTmp = OFFSET(AnsiNext(pszTmp));
   }

   /* if no extension has been specified use end of Filename */
   if (!pszExt)
      pszExt = pszTmp;

   /* Replace (or add) extension with .000 */
   lstrcpy(pszExt, ".000");

   /* point to first character of extension */
   pszExt++;

   /* while filename already exists increment through all possible
      extensions. */
   while (FindAnyFile(pszNewName))
   {
      if (pszExt[2] != '9')
         pszExt[2]++;
      else
      {
         if (pszExt[1] != '9')
         {
            pszExt[2] = '0';
            pszExt[1]++;
         }
         else
         {
            if (pszExt[0] != '9')
            {
               pszExt[2] = '0';
               pszExt[1] = '0';
               pszExt[0]++;
            }
            else
               /* we have gone through all possible extensions (000 - 999).
                  Return FILENAME.999 as pszNewName. */
               return GUN_FAILURE;
         }
      }
   }
   return GUN_RENAMED;
}

BOOL IsValidConfigLine(LPSTR lpszLine, LPSTR *plpsz, BOOL bDoDevice)
{
   LPSTR lpsz;
   char  c;
   BOOL  bSizePresent = FALSE, bHighPresent = FALSE;
   char  szTmp[MAXCMDLINELEN];

   if ( bDoDevice )
   {
      /* If beginning of line != "DEVICE", this is not a valid device line. */
      if ( lstrcmpni(lpszLine, pszDEVICE, lstrlen(pszDEVICE)) )
         return FALSE;
   }
   else
   {
      /* If beginning of line != "INSTALL", this is not a valid device line. */
      if ( lstrcmpni(lpszLine, pszINSTALL, lstrlen(pszINSTALL)) )
         return FALSE;
   }
   lpsz = lpszLine;

   /* Look for '='. */
   c = *lpsz;
   while ( c != '=' )
   {
      /* If we encounter EOL before finding '=', this is not a valid
         device line. */
      if ( ISEOL(c) )
         return FALSE;
      lpsz = AnsiNext(lpsz);
      c = *lpsz;
   }

   if ( bDoDevice )
   {
      /* lpsz now points to '=' in lpszLine.
         Make temporary copy of beginning of line up to, but not including
         the '='. */
      if ( (lpsz - lpszLine) >= MAXCMDLINELEN )
         return FALSE;

      MyLstrcpyn(szTmp, lpszLine, lpsz - lpszLine);

      if ( fnMystrstr(szTmp, pszDEVICEHIGH) )
         bHighPresent = TRUE;

      if ( fnMystrstr(szTmp, pszSIZE) )
         bSizePresent = TRUE;
   }

   if ( !bDoDevice || !bSizePresent )
   {
      c = *++lpsz;
      /* lpsz now points to char after =, did not need to do AnsiNext. */
      while ( ISFILL(c) )
      {
         lpsz = AnsiNext(lpsz);
         c = *lpsz;
      }
      /* lpsz now points to meaty portion after '='. */
      *plpsz = lpsz;
      return TRUE;
   }
   else if ( bHighPresent && bSizePresent )
   {
      c = *++lpsz;
      while ( ISFILL(c) )
      {
         lpsz = AnsiNext(lpsz);
         c = *lpsz;
      }
      /* lpsz now points to meaty portion after '=' (which should be
         size parameter). Now we will skip over size parameter. */
      while ( ISHEX(c) )
      {
         lpsz = AnsiNext(lpsz);
         c = *lpsz;
      }
      /* Skip over all possible separators between size parameter and
         specification of device.  Apparently, this can be any one of
         the following: ' ' ; , = / \t */
      while ( DEVICESEP(c) )
      {
         lpsz = AnsiNext(lpsz);
         c = *lpsz;
      }
      /* lpsz now points to meaty portion after size parameter. */
      *plpsz = lpsz;
      return TRUE;
   }
   return FALSE;
}

void RemoveTailFill(LPSTR lpsz)
{
   char  c;

   c = *lpsz;

   while ( c )
   {
      if ( ISFILL(c) )
      {
         *lpsz = '\0';
         break;
      }
      lpsz = AnsiNext(lpsz);
      c = *lpsz;
   }
}
