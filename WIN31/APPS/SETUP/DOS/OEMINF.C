/*
** oeminf.c - Functions for manipulating OEMxxxxx.INF files.  This module is
**            shared by Windows Setup and Control Panel.  The constant
**            WINSETUP is defined when compiling for Windows Setup.
*/


// Headers
///////////

#include <dos.h>
#include <fcntl.h>
#include <io.h>
#include <limits.h>
#include <malloc.h>
#include <share.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dsu_hdr.h"
#include "oeminf.h"

#define LIB             /* for DOS version of lZEXPAND.H */
#include <lzexpand.h>

int IsNewFile(LPSTR, PSTR);


/* BYTE far *ReadFileIntoBuffer(int doshSource);
 *
 * Reads up to 64K of an input file into a buffer.
 *
 * ENTRY: doshSource - DOS file handle of file open for reading
 *
 * EXIT: HANDLE - Pointer to the file buffer filled from the input
 *                file.  NULL if an error occurs.
 *
 */
BYTE far *ReadFileIntoBuffer(int doshSource)
{
   LONG lLength;
   LPSTR lpszBuffer, lpszTemp;
   int nBytesToRead;

   // How long is the file?
   if ((lLength = lseek(doshSource, 0L, 2)) < 0L)
      // Return NULL on error.
      return(NULL);

   // Return to the beginning of the file.
   if (lseek(doshSource, 0L, 0) != 0L)
      return(NULL);

   // Don't overrun the .inf buffer bound.
   if (lLength > MAX_INF_COMP_LEN)
      lLength = MAX_INF_COMP_LEN;

   // Allocate storage for the file.
   if (! (lpszTemp = lpszBuffer = FALLOC((size_t)lLength)))
      return(NULL);

   // Fill the buffer from the file.
   while (lLength > 0)
   {
      nBytesToRead = (int)min(lLength, MAX_INF_READ_SIZE);

      if (FREAD(doshSource, lpszTemp, nBytesToRead) != nBytesToRead)
      {
         FFREE(lpszBuffer);
         return(NULL);
      }

      lLength -= (LONG)nBytesToRead;
      lpszTemp += (LONG)nBytesToRead;
   }

   // File read in successfully.
   return(lpszBuffer);
}


/* int FilesMatch(LPSTR lpsz1, LPSTR lpsz2, unsigned uLength);
 *
 * Compares two files.
 *
 * ENTRY: lpsz1 - first file buffer
 *        lpsz2 - second file buffer
 *        uLength - number of bytes to compare
 *
 * EXIT: int - TRUE if first (64K - 1) bytes of the files match exactly.
 *             FALSE if not.
 *
 * The buffers need not be null-terminated.  '\0's are treated as just
 * another byte to compare.
 *
 */
int FilesMatch(LPSTR lpsz1, LPSTR lpsz2, unsigned uLength)
{
   int nReturnCode;

   // See if the files match.

   _asm
   {
      pushf                      ; Save work registers.
      push  ds
      push  si
      push  es
      push  di

      lds   si, lpsz1            ; Initialize string pointers.
      les   di, lpsz2

      mov   cx, uLength          ; Length of buffers to compare.
      cld                        ; Scan forward.
      repz  cmpsb                ; Look for the first non-match.

      mov   nReturnCode, TRUE    ; Return TRUE if no non-matches found.
      jz    Done

      mov   nReturnCode, FALSE   ; Return FALSE if any non-match found.

Done:
      pop   di                   ; Restore work registers.
      pop   es
      pop   si
      pop   ds
      popf
   }

   return(nReturnCode);
}


#pragma message("TruncateFileName() is not DBCS-aware!")

/* LPSTR TruncateFileName(LPSTR pszPathSpec);
 *
 * Finds the file name portion of a path specification.
 *
 * ENTRY: lpszPathSpec - path specification
 *
 * EXIT: LPSTR - Pointer to file name portion of string.
 *
 */
LPSTR TruncateFileName(LPSTR lpszPathSpec)
{
   LPSTR lpszStart = lpszPathSpec;

   // Find end of string.
   while (*lpszPathSpec != '\0')
      lpszPathSpec++;

   // Seek back until we find a path separator or the begining of the string.

   while (! IS_PATH_SEPARATOR(*lpszPathSpec) && lpszPathSpec != lpszStart)
      lpszPathSpec--;

   if (lpszPathSpec != lpszStart)
      lpszPathSpec++;

   // Return pointer to file name.
   return(lpszPathSpec);
}


/* int OpenFileAndGetLength(LPSTR lpszSourceFile, PLONG plFileLength);
 *
 * Opens a file into a global buffer.  Returns a handle to the file and the
 * length of the file.
 *
 * ENTRY: lpszSourceFile - source file name
 *        plFileLength   - pointer to LONG to be filled with length of source
 *                         file
 *
 * EXIT: int           - Open DOS file handle if successful.  (-1) if
 *                       unsuccessful.
 *       *plFileLength - Filled in with length of source file if successful.
 *                       Undefined if unsuccessful.
 */
int OpenFileAndGetLength(LPSTR lpszSourceFile, LONG *plFileLength)
{
   char pszSourceFile[MAX_NET_PATH + FILEMAX];
   int doshSource;

   if (lstrlen(lpszSourceFile) >= sizeof(pszSourceFile))
      return(-1);

   lstrcpy(pszSourceFile, lpszSourceFile);

   doshSource = FOPEN(pszSourceFile);

   if (doshSource == -1)
      return(doshSource);

   // Keep track of the length of the new file.

   if ((*plFileLength = lseek(doshSource, 0L, 2)) < 0L)
   {
      _dos_close(doshSource);
      return(-1);
   }

   return(doshSource);
}


/* int IsNewFile(LPSTR lpszSourceFile, LPSTR lpszDestDir, LPSTR lpszMatchBuf);
 *
 * Checks to see if a given file already exists as a file matching a given
 * file specification.
 *
 * ENTRY: lpszSourceFile - path name of the new file
 *        lpszSearchSpec - target directory and file specification (may
 *                         include wildcards) to use to search for duplicates
 *                         (e.g., "c:\win\system\*.inf")
 *        lpszMatchBuf   - buffer for matching file specification
 *
 * EXIT: int - TRUE if the new file doesn't already exist as a file matching
 *             the given file specification.  FALSE if it does.  (-1) if an
 *             error occurs.
 *
 * lpszMatchBuf is filled in with the specification of the matching file if
 * one exists.  If a matching file doesn't exist or an error occurs,
 * lpszMatchBuf contains '\0'.  lpszMatchbuf must have enough room to hold
 * lpszDestDir + 13 bytes (13 = '\\' + 8.3).
 *
 */
int IsNewFile(LPSTR lpszSourceFile,PSTR pszDest)
{
   int nReturnCode = -1;
   int nMatchRet;
   char pszTargetFileName[MAX_NET_PATH + FILEMAX];
   int  doshSource, doshTarget;
   BYTE far *pbyteSourceBuf, far *pbyteTargetBuf;
   LONG lSourceLength, lTargetLength;

   OHANDLE ohInf, ohReturn = 0;
   INF_NODE_TAG InfStruc;


   if ( !(ohInf = GLGetNextObject(GetInfListHandle(),gohSetupInf)))
      return 0;

   if ((doshSource = OpenFileAndGetLength(lpszSourceFile, & lSourceLength))
       == -1)
      return(0);

   pbyteSourceBuf = ReadFileIntoBuffer(doshSource);

   _dos_close(doshSource);

   if (! pbyteSourceBuf)
      return(0);

   /* Check all the matching files.                   */

   while (ohInf)
   {

      /* Create fully qualified name of the *.inf file*/

      AssertE(OBJECT2INF(ohInf, (LPSTR) &InfStruc));
      strcpy(pszTargetFileName,pszDest);
      catpath(pszTargetFileName,InfStruc.szInfFileName);

      /* Open the target file.                        */
      if ((doshTarget = OpenFileAndGetLength(pszTargetFileName,
                                             & lTargetLength)) == -1)
         goto IsNewFileExit;

      /* Is the target file the same size as the new file? */

      if (lTargetLength == lSourceLength)
      {
         /* Yes.  Read in the target file.            */

         pbyteTargetBuf = ReadFileIntoBuffer(doshTarget);

         FCLOSE(doshTarget);

         if (! pbyteTargetBuf)
          goto IsNewFileExit;

         /*
          *  ReadFileIntoBuffer() has already checked to make sure the files
          * aren't longer than (64K - 1) bytes long.
          * Assert: lSourceLength fits in an unsigned int.
          */
         nMatchRet = FilesMatch(pbyteSourceBuf, pbyteTargetBuf,
                                (unsigned)lSourceLength);

         FFREE(pbyteTargetBuf);

         if (nMatchRet == TRUE)
            break;

      }

      /* Look for the next matching file.              */
      ohInf = GLGetNextObject(GetInfListHandle(),ohInf);
   }

   ohReturn = ohInf;

IsNewFileExit:

   FFREE(pbyteSourceBuf);
   return(ohReturn);

}


/* PSTR MakeUniqueFilename(PSTR pszDirName, PSTR pszPrefix,
 *                         PSTR pszExtension);
 *
 * Creates a unique filename in a directory given a prefix for the base of
 * the filename and an extension.  The prefix must be three characters long.
 * The extension may be zero to three characters long.  The extension should
 * not include a period.  E.g., prefix "oem" and extension "inf".
 *
 * pszDirName's buffer must have space for up to 13 extra characters to be
 * appended (a slash plus 8.3).
 *
 *
 * ENTRY: pszDirName   - buffer holding target directory, unique filename
 *                       will be appended
 *        pszPrefix    - three-character base filename prefix to use
 *        pszExtension - filename extension to use
 *
 * EXIT: PSTR - Pointer to modified path specification if successful.  NULL
 *              if unsuccessful.
 *
 */
PSTR MakeUniqueFilename(PSTR pszDirName, PSTR pszPrefix, PSTR pszExtension)
{
   char pszOriginalDir[MAX_NET_PATH];
   char pszUniqueName[FILEMAX];
   unsigned long ulUnique = 0UL;
   PSTR pszTemp;
   BOOL bFoundUniqueName = FALSE;
   FCB fcbSearch;

   // Check form of arguments.
   if (strlen(pszPrefix) != 3 || strlen(pszExtension) > 3)
      return(NULL);

   // Save current directory.
   if (OEMInfDosCwd(pszOriginalDir) != 0)
      return(NULL);

   // Move to target directory.
   if (OEMInfDosChDir(pszDirName) != 0)
      return(NULL);

   // Make file specification.
   strcpy(pszUniqueName, pszPrefix);
   pszTemp = pszUniqueName + 3;

   // Try to create a unique filename.
   while (! bFoundUniqueName && ulUnique <= MAX_5_DEC_DIGITS)
   {
      // Hack together next filename to try.
      sprintf(pszTemp, "%lu.%s", ulUnique, pszExtension);

      // Is this name being used?
      if (OEMInfDosFindFirst(&fcbSearch, pszUniqueName, ATTR_ALL) == 0)
      {
         // Nope.
         bFoundUniqueName = TRUE;
         break;
      }
      else
         // Yes.  Keep trying.
         ulUnique++;
   }

   // Have all 100,000 possibilties been exhausted?
   if (! bFoundUniqueName)
      return(FALSE);

   // Add new unique filename on to end of path specification buffer.

   // Check for ending slash.
   pszTemp = pszDirName + strlen(pszDirName);
   if (! IS_SLASH(*(pszTemp - 1)) && *(pszTemp - 1) != ':')
      *pszTemp++ = '\\';

   // Append unique filename.
   strcpy(pszTemp, pszUniqueName);

   // Return pointer to modified buffer.
   return(pszDirName);
}


/* BOOL CopyNewOEMInfFile(PSTR pszOEMInfPath, PSTR pszOEMInfFileNameBuf);
 *
 * Copies a new OEMSetup.inf file into the user's Windows (network) or System
 * (non-network) directory.  Gives the new .inf file a unique name of the
 * form 'OEMxxxxx.INF'.  Only copies it in if it is really a new .inf file.
 *
 * ENTRY: pszOEMInfPath        - path name of the new .inf file to be copied
 *        pszOEMInfFileNameBuf - buffer to hold destination name of new or
 *                               existing .inf file
 *
 * EXIT: BOOL - TRUE if the new .inf file was copied successfully or had
 *              already been added.  FALSE if the copy failed.
 *
 * pszOEMInfFileNameBuf is filled in with the destination name of the new or
 * existing .inf file if the copy is successful.  If a matching file doesn't
 * exist or the copy is unsuccessful, pszOEMInfFileNameBuf contains '\0'.
 * pszOEMInfFileNameBuf must have enough room to hold pszOEMInfPath + 13
 * bytes (13 = '\\' + 8.3).
 *
 */
BOOL CopyNewOEMInfFile(PSTR pszOEMInfPath, PSTR pszOEMInfFileNameBuf)
{
   char pszDest[MAX_NET_PATH + FILEMAX];
   int doshSource, doshDest;
   OHANDLE ohNewFile, ohPath;

   /*  Where should we be looking for the .inf file?   */

   ohPath = bIsNetSetup ? gohSetupPath : gohSetupSystemPath;
   OBJECT2PATH(ohPath,(LPSTR) pszDest);

   /* Has this .inf file already been copied to the user's Windows or System
    * directory?
    */

   ohNewFile = IsNewFile(pszOEMInfPath, pszDest);

   *pszOEMInfFileNameBuf = '\0';

   if ( !ohNewFile )
   {
      // We need to copy this file.

      // Create a unique name for the new .inf file.
      if (! MakeUniqueFilename(pszDest, INF_PREFIX, INF_EXTENSION))
         return(FALSE);

      // Copy .inf file.

      if ((doshSource = FOPEN(pszOEMInfPath)) == -1)
         return(FALSE);
      if ((doshDest = FCREATE(pszDest)) == -1)
      {
         FCLOSE(doshSource);
         return(FALSE);
      }

      // All LZERROR_ return codes are < 0.
      if (LZCopy(doshSource, doshDest) < 0L)
         return(0);

      // Close the files.
      FCLOSE(doshSource);
      FCLOSE(doshDest);

      strcpy(pszOEMInfFileNameBuf,pszDest);

      return TRUE;
   }

   return ohNewFile;
}

