/*
** oeminf.c - Functions for manipulating OEMxxxxx.INF files.  This module is
**            shared by Windows Setup and Control Panel.  The constant
**            WINSETUP is defined when compiling for Windows Setup.
*/


// Headers
///////////

#include <limits.h>
#include <windows.h>

#define USE_OEMINF_DEFS
#include "oeminf.h"

// Function prototype from ..\common\copy.c because I cant include
// sulib.h without total pain and suffering.  MC - 10/26/91

PSTR FAR PASCAL FileName(PSTR szPath);

/* BOOL RunningFromNet(void);
 *
 * Checks to see if the user is running on a network Windows installation.
 *
 * ENTRY: void
 *
 * EXIT: BOOL - TRUE if the user is running on a network Windows
 *              installation.  FALSE if not or if one of the
 *              Get...Directory() calls fails.
 *
 */
BOOL FAR PASCAL RunningFromNet(void)
{
   char pszWindowsDir[MAX_NET_PATH], pszSystemDir[MAX_NET_PATH];
   LPSTR pszWindowsTemp, pszSystemTemp;

   // Check the results from GetWindowsDirectory() and GetSystemDirectory().
   // If the System directory is a direct subdirectory of the Windows
   // directory, this is not a network installation.  Otherwise it is a
   // network installation.

   if (GetWindowsDirectory(pszWindowsDir, sizeof(pszWindowsDir)) == 0)
      return(FALSE);
   if (GetSystemDirectory(pszSystemDir, sizeof(pszSystemDir)) == 0)
      return(FALSE);

   pszWindowsTemp = pszWindowsDir;
   pszSystemTemp = pszSystemDir;

   AnsiUpper(pszWindowsTemp);
   AnsiUpper(pszSystemTemp);

   while ((*pszWindowsTemp != '\0') && (*pszWindowsTemp++ == *pszSystemTemp++))
      ;

   // Did the path specifications match?
   if (*pszWindowsTemp == '\0')
      return(FALSE);
   else
      return(TRUE);
}


/* HANDLE ReadFileIntoBuffer(int doshSource);
 *
 * Reads up to first (64K - 1) bytes of an input file into a buffer.
 *
 * ENTRY: doshSource - DOS file handle of file open for reading
 *
 * EXIT: HANDLE - Global handle to the file buffer filled from the input
 *                file.  NULL if an error occurs.
 *
 */
HANDLE FAR PASCAL ReadFileIntoBuffer(int doshSource)
{
   LONG lLength;
   HANDLE hBuffer;
   LPSTR lpszBuffer, lpszTemp;
   int nBytesToRead;

   // How long is the file?
   if ((lLength = _llseek(doshSource, 0L, 2)) < 0L)
      // Return NULL on error.
      return(NULL);

   // Return to the beginning of the file.
   if (_llseek(doshSource, 0L, 0) != 0L)
      return(NULL);

   // Don't overrun the .inf buffer bound.
   if (lLength > MAX_INF_COMP_LEN)
      lLength = MAX_INF_COMP_LEN;

   // Allocate storage for the file.
   if ((hBuffer = GlobalAlloc(GHND, (DWORD)lLength)) == NULL)
      return(NULL);

   // Lock the buffer in place.
   if ((lpszTemp = lpszBuffer = GlobalLock(hBuffer)) == NULL)
      return(NULL);

   // Fill the buffer from the file.
   while (lLength > 0)
   {
      nBytesToRead = (int)min(lLength, MAX_INF_READ_SIZE);

      if (_lread(doshSource, lpszTemp, nBytesToRead) != (WORD)nBytesToRead)
      {
         GlobalUnlock(hBuffer);
         GlobalFree(hBuffer);
         return(NULL);
      }

      lLength -= (LONG)nBytesToRead;
      lpszTemp += (LONG)nBytesToRead;
   }

   // Unlock the buffer.
   GlobalUnlock(hBuffer);

   // File read in successfully.
   return(hBuffer);
}


/* int FilesMatch(int dosh1, int dosh2, unsigned uLength);
 *
 * Compares two files.
 *
 * ENTRY: dosh1   - DOS file handle of first file open for reading
 *        dosh2   - DOS file handle of second file open for reading
 *        uLength - number of bytes to compare
 *
 * EXIT: int - TRUE if first (64K - 1) bytes of the files match exactly.
 *             FALSE if not.  (-1) if an error occurs.
 *
 * The buffers need not be null-terminated.  '\0's are treated as just
 * another byte to compare.
 *
 */
int FAR PASCAL FilesMatch(HANDLE h1, HANDLE h2, unsigned uLength)
{
   int nReturnCode = -1;
   LPSTR lpsz1, lpsz2;

   if ((lpsz1 = GlobalLock(h1)) == NULL)
   {
      GlobalUnlock(h1);
      return(nReturnCode);
   }

   if ((lpsz2 = GlobalLock(h2)) != NULL)
   {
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
   }

   GlobalUnlock(h1);
   GlobalUnlock(h2);
   return(nReturnCode);
}

/* int OpenFileAndGetLength(LPSTR lpszSourceFile, PLONG plFileLength);
 *
 * Opens a file into a global buffer.  Returns a handle to the buffer and the
 * actual length of the file.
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
int FAR PASCAL OpenFileAndGetLength(LPSTR lpszSourceFile, LPLONG plFileLength)
{
   int doshSource;
   OFSTRUCT of;

   doshSource = OpenFile(lpszSourceFile, (LPOFSTRUCT)(& of),
                         OF_READ | OF_SHARE_DENY_WRITE);
   if (doshSource == -1)
      return(doshSource);

   // Keep track of the length of the new file.

   if ((*plFileLength = _llseek(doshSource, 0L, 2)) < 0L)
   {
      _lclose(doshSource);
      return(-1);
   }

   return(doshSource);
}


/* int IsNewFile(LPSTR lpszSourceFile, LPSTR lpszDestDir);
 *
 * Checks to see if a given file already exists as a file matching a given
 * file specification.
 *
 * ENTRY: pszSourceFile - path name of the new file
 *        pszSearchSpec - target directory and file specification (may
 *                        include wildcards) to use to search for duplicates
 *                        (e.g., "c:\win\system\*.inf")
 *
 * EXIT: int - TRUE if the new file doesn't already exist as a file matching
 *             the given file specification.  FALSE if it does.  (-1) if an
 *             error occurs.
 *
 */
int FAR PASCAL IsNewFile(LPSTR lpszSourceFile, LPSTR lpszSearchSpec)
{
   int nReturnCode = -1;
   int nMatchRet;
   BOOL bFound;
   FCB fcbSearch;
   LPSTR lpszReplace;
   char pszTargetFileName[128 + FILEMAX];
   int doshSource, doshTarget;
   HANDLE hSourceBuf, hTargetBuf;
   LONG lSourceLength, lTargetLength;

   // How much storage do we need for the destination file name?
   lstrcpy(pszTargetFileName, lpszSearchSpec);

   // Keep track of the start of the file name in the destination path
   // specification.
   lpszReplace = FileName(pszTargetFileName);

   // Are there any files to process?
   bFound = OEMInfDosFindFirst(& fcbSearch, lpszSearchSpec, ATTR_ALL_FILES);

   // Only open the source file if there are any existing files to compare
   // against.
   if (! bFound)
      return(TRUE);

   if ((doshSource = OpenFileAndGetLength(lpszSourceFile, & lSourceLength)) == -1 )
      return(nReturnCode);

   hSourceBuf = ReadFileIntoBuffer(doshSource);

   _lclose(doshSource);

   if (hSourceBuf == NULL)
      return(nReturnCode);

   // Check all the matching files.

   while (bFound)
   {
      // Replace the wildcard file specification with the file name of the
      // target file.
      lstrcpy(lpszReplace, fcbSearch.szName);

      // Open the target file.

      if ((doshTarget = OpenFileAndGetLength(pszTargetFileName,
                                             & lTargetLength)) == NULL)
         goto IsNewFileExit;

      // Is the target file the same size as the new file?

      if (lTargetLength == lSourceLength)
      {
         // Yes.  Read in the target file.

         hTargetBuf = ReadFileIntoBuffer(doshTarget);

         _lclose(doshTarget);

         if (hTargetBuf == NULL)
            goto IsNewFileExit;

         // ReadFileIntoBuffer() has already checked to make sure the files
         // aren't longer than (64K - 1) bytes long.
         // Assert: lSourceLength fits in an unsigned int.
         nMatchRet = FilesMatch(hSourceBuf, hTargetBuf,
                                (unsigned)lSourceLength);

         GlobalFree(hTargetBuf);

         if (nMatchRet == -1)
            goto IsNewFileExit;
         else if (nMatchRet == TRUE)
         {
            nReturnCode = FALSE;
            goto IsNewFileExit;
         }
      }

      // Look for the next matching file.
      bFound = OEMInfDosFindNext(& fcbSearch);
   }

   nReturnCode = TRUE;

IsNewFileExit:

   GlobalFree(hSourceBuf);

   return(nReturnCode);
}


/* PSTR MakeUniqueFilename(PSTR pszDirName, PSTR pszPrefix,
 *                                 PSTR pszExtension);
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
LPSTR FAR PASCAL MakeUniqueFilename(LPSTR lpszDirName, LPSTR lpszPrefix, LPSTR lpszExtension)
{
   char szOriginalDir[MAX_NET_PATH];
   char szUniqueName[FILEMAX];
   unsigned long ulUnique = 0UL;
   LPSTR lpszTemp;
   BOOL bFoundUniqueName = FALSE;
   FCB fcbSearch;

   // Check form of arguments.
   if (lstrlen(lpszPrefix) != 3 || lstrlen(lpszExtension) > 3)
      return(NULL);

   // Save current directory.
   if (OEMInfDosCwd(szOriginalDir) != 0)
      return(NULL);

   // Move to target directory.
   if ( !OEMInfDosChDir(lpszDirName) )
   {

     // Make file specification.
     lstrcpy(szUniqueName, lpszPrefix);
     lpszTemp = szUniqueName + 3;
   
     // Try to create a unique filename.
     while (! bFoundUniqueName && ulUnique <= MAX_5_DEC_DIGITS)
     {
        // Hack together next filename to try.
        wsprintf(lpszTemp, "%lu.%s", ulUnique, lpszExtension);
   
        // Is this name being used?
        if (OEMInfDosFindFirst(& fcbSearch, szUniqueName, ATTR_ALL_FD) == 0)
        {
           // Nope.
           bFoundUniqueName = TRUE;
           break;
        }
        else
           // Yes.  Keep trying.
           ulUnique++;
     }
   
   }   

   // Return to original directory.  Ignore error returns here.
   OEMInfDosChDir(szOriginalDir);

   // Have all 100,000 possibilties been exhausted?
   if (! bFoundUniqueName)
      return(NULL);

   // Add new unique filename on to end of path specification buffer.

   // Check for ending slash.
   lpszTemp = lpszDirName + lstrlen(lpszDirName);
   if (! IS_SLASH(*(lpszTemp - 1)) && *(lpszTemp - 1) != ':')
      *lpszTemp++ = '\\';

   // Append unique filename.
   lstrcpy(lpszTemp, szUniqueName);

   // Return pointer to modified buffer.
   return(lpszDirName);
}

