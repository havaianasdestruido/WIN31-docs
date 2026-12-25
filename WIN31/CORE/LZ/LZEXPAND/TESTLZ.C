/*
 * testlz.c - Test program for LZEPAND.DLL and LZEXP?.LIB.
 */


#define TEST_BLOCK_SIZE    1024 /* Number of bytes in each decoded block. */


/* Headers
***********/

#ifdef LZA_DLL
   #define WINDOWS_APP
#endif

#ifdef WINDOWS_APP
   #include <windows.h>
   #include <lzexpand.h>
   #include "wprintf.h"
#else
   #include <dos.h>
   #include <fcntl.h>
   #include <share.h>
   #include <stdio.h>
   #include <string.h>
   #include <lzdos.h>
#endif

#include <math.h>
#include <stdlib.h>

#include "..\libs\translat.h"


/* Macros and Constants
************************/

#ifdef DBCS
   #include <dbcs.c>
#else
   #define AnsiNext(p)        ((p) + 1)
   #define AnsiPrev(h, p)     ((p) - 1)
   #define IsDBCSLeadByte(c)  (FALSE)
#endif


#ifdef WINDOWS_APP
   #define ARG_PTR            far
   #define DPRINTF(args)      WinPrintf args
#else
   typedef unsigned char OFSTRUCT;
   #define ARG_PTR
   #define DPRINTF(args)      printf args
#endif


typedef char ARG_PTR *PSTRING;

#define FORWARD               TRUE
#define BACKWARD              FALSE
#define ISSLASH(c)            ((c) == '/' || (c) == '\\')


/* Module Variables
********************/

BOOL fDLL = FALSE;         /* For WPRINTF.OBJ. */


/*
** MyExtractFileName
**
** Finds the file name in a fully specified path name.
**
** Arguments:  lpszPathName - Path name from which to extract file name.
**
** Returns:    PSTRING - Pointer to file name in lpszPathName.
*/
PSTRING MyExtractFileName(PSTRING lpszPathName)
{
   PSTRING lpszLastComponent, lpsz;

   for (lpszLastComponent = lpsz = lpszPathName; *lpsz; lpsz = AnsiNext(lpsz))
   {
      if (! IsDBCSLeadByte(*lpsz) && (ISSLASH(*lpsz) || *lpsz == ':'))
         lpszLastComponent = AnsiNext(lpsz);
   }
   return(lpszLastComponent);
}


#ifdef WINDOWS_APP

/*
 * ExtractCmdLineArgs()
 *
 * Perform command line argument extraction ala CRT startup.
 *
 * Arguments:  lpCmdLine - Copy of command line.  Will be destroyed!
 *             pArgc     - Pointer to argc to be filled in with argument
 *                         count.
 *             argv      - Base of argv[] argument array.
 *
 * Returns:    void
 */
void ExtractCmdLineArgs(PSTRING lpCmdLine, PSTRING lpszName,
                        HINSTANCE hInstance, int *pArgc, PSTRING argv[])
{
   *pArgc = 1;

   while (*lpCmdLine)
   {
      /* Skip initial white space. */
      while (ISFILL(*lpCmdLine))
         lpCmdLine++;

      /* Add argument to list. */
      if (*lpCmdLine)
         argv[(*pArgc)++] = lpCmdLine;

      /* Skip argument. */
      while (*lpCmdLine && ! ISFILL(*lpCmdLine))
         lpCmdLine++;

      /* Terminate argument with null byte. */
      *lpCmdLine++ = '\0';
   }

   GetModuleFileName(hInstance, lpszName, 128);
   argv[0] = lpszName;
}

#endif


/*
 * TestCopyLZFile()
 *
 * Tests CopyLZFile().  Performs a single call.
 *
 * Arguments:  doshSource - DOS file handle of source file.
 *             doshDest   - DOS file handle of destination file.
 *
 * Returns:    long - CopyLZFile()'s return value.
 */
long TestCopyLZFile(int doshSource, int doshDest)
{
   long lRetVal;

   DPRINTF(("CopyLZFile() started.\n"));
   lRetVal = LZStart();
   if (lRetVal != TRUE)
      return(lRetVal);
   lRetVal = CopyLZFile(doshSource, doshDest);
   LZDone();
   DPRINTF(("CopyLZFile() finished.\n"));
   return(lRetVal);
}


/*
 * TestLZCopy()
 *
 * Tests LZCopy().  Performs a single call.
 *
 * Arguments:  doshSource - DOS file handle of source file.
 *             doshDest   - DOS file handle of destination file.
 *
 * Returns:    long - LZCopy()'s return value.
 */
long TestLZCopy(int doshSource, int doshDest)
{
   long lRetVal;

   DPRINTF(("LZCopy() started.\n"));
   lRetVal = LZStart();
   if (lRetVal != TRUE)
      return(lRetVal);
   lRetVal = LZCopy(doshSource, doshDest);
   LZDone();
   DPRINTF(("LZCopy() finished.\n"));
   return(lRetVal);
}


/*
 * TestLZSeekAndLZRead()
 *
 * Tests LZSeek() and LZRead().  Copies a file in reverse order using
 * LZSeek() and LZRead().  Divides the file up into blocks of TEST_BLOCK_SIZE
 * bytes.
 *
 * Arguments:  doshSource   - DOS file handle of source file.
 *             doshDest     - DOS file handle of destination file.
 *             bForwardCopy - TRUE for forward copy.  FALSE for backward
 *                            copy.
 *
 * Returns:    long - Number of bytes written to output file if copy /
 *                    expansion is successful.  One of the LZERROR_ codes if
 *                    unsuccessful.
 */
long TestLZSeekAndLZRead(int doshSource, int doshDest, BOOL bForwardCopy)
{
   long l,
        lRetVal,
        lExpandedFileSize,
        lNumBlocks,
        lOutputSize = 0,
        lSeekPos;
   int nRetVal,
       nBytesWritten;
   BYTE szBlockBuffer[TEST_BLOCK_SIZE];

   DPRINTF(("TestLZSeekAndLZRead() started.\n"));

   if (bForwardCopy)
      DPRINTF(("Copying forward.\n"));
   else
      DPRINTF(("Copying backward.\n"));

   /* Find output file length using LZSeek().  This will decode the whole
    * file.
    */
   lExpandedFileSize = LZSeek(doshSource, 0, SEEK_END);
   if (lExpandedFileSize < 0)
      return(lExpandedFileSize);
   DPRINTF(("LZSeek() reports that the expanded file length is %ld bytes.\n",
            lExpandedFileSize));

   lNumBlocks = lExpandedFileSize / TEST_BLOCK_SIZE
                + (lExpandedFileSize % TEST_BLOCK_SIZE ? 1 : 0);
   DPRINTF(("The input file will be copied / expanded in %ld blocks of %d bytes each.\n",
            lNumBlocks, TEST_BLOCK_SIZE));

   /* Expand the input file into the output file one block at a time, from
    * end to start.  LZSeek() in expanded output file from end to start as
    * well, so the output file will look like the uncompressed version of the
    * input file.
    */

   if (bForwardCopy)
      l = 0;
   else
      l = lNumBlocks - 1;

   while ((  bForwardCopy && l <  lNumBlocks) ||
          (! bForwardCopy && l >= 0))
   {
      /* Determine next start position. */
      lSeekPos = l * TEST_BLOCK_SIZE;
      DPRINTF(("Decoding start position for block %ld is %ld.\n", l,
               lSeekPos));

      /* Seek to decoding start position in input file. */
      lRetVal = LZSeek(doshSource, lSeekPos, SEEK_SET);
      if (lRetVal < 0)
         return(lRetVal);

      /* Seek to corresponding position in output file. */
      lRetVal = LZSeek(doshDest, lSeekPos, SEEK_SET);
      if (lRetVal < 0)
         return(lRetVal);

      /* Read a block. */
      nRetVal = LZRead(doshSource, szBlockBuffer, TEST_BLOCK_SIZE);
      if (nRetVal < 0)
         return(nRetVal);
      if (nRetVal != TEST_BLOCK_SIZE)
         DPRINTF(("WARNING: Tried to LZRead() %d bytes, but could only read %d bytes.\n",
                  TEST_BLOCK_SIZE, nRetVal));

      /* Write the block. */
      nBytesWritten = FWRITE(doshDest, szBlockBuffer, nRetVal);
      if (nBytesWritten == -1)
         return(nBytesWritten);
      if (nBytesWritten != nRetVal)
         DPRINTF(("WARNING: Tried to FWRITE() %d bytes, but could only read %d bytes.\n",
                  nRetVal, nBytesWritten));

      /* Keep track of bytes written. */
      lOutputSize += nBytesWritten;

      if (bForwardCopy)
         l++;
      else
         l--;
   }

   DPRINTF(("TestLZSeekAndLZRead() finished.\n"));
   return(lOutputSize);
}


/*
 * WinMain() / main()
 *
 * Run DOS / Windows LZ library test.
 *
 */
#ifdef WINDOWS_APP
int PASCAL WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPCSTR lpCmdLine, int nShowCmd)
#else
int main(int argc, char *argv[])
#endif
{
#ifdef WINDOWS_APP
   OFSTRUCT ofsSource,
            ofsDest;
   char szCmdLineCopy[128];
   int argc;
   PSTRING argv[128];
   char szName[128];
#endif
#ifdef WINDOWS_APP
   PSTRING lpszErrorName;
#else
   PSTRING lpszErrorName;
#endif
   int doshSource,
       doshDest;
   LONG lTestRetVal;
   BOOL bRetVal = TRUE;
   int nTestNum;

#ifdef WINDOWS_APP
   DPRINTF(("%C\nCommand line: '%s'.\n", lpCmdLine));
   STRCPY(szCmdLineCopy, lpCmdLine);
   ExtractCmdLineArgs(szCmdLineCopy, szName, hInstance, & argc, argv);
#endif

   if (argc != 4)
   {
DISPLAY_INSTRUCTIONS:
      DPRINTF(("Usage: %s <test_number> <compressed input file> <expanded output file>\n",
               STRLWR(MyExtractFileName(argv[0]))));
      DPRINTF(("     <test_number>: 1 - CopyLZFile() test\n"));
      DPRINTF(("                    2 - LZCopy() test\n"));
      DPRINTF(("                    3 - LZSeek() and LZRead() forward test\n"));
      DPRINTF(("                    4 - LZSeek() and LZRead() backward test\n"));
      goto PUERTO_VALLARTA;
   }

   nTestNum = *argv[1] - '0';

   if (nTestNum < 1 || nTestNum > 4)
      goto DISPLAY_INSTRUCTIONS;

#ifdef WINDOWS_APP
   doshSource = LZOpenFile(argv[2], & ofsSource,
                           OF_READ | OF_SHARE_DENY_WRITE);
#else
   doshSource = LZOpenFile(argv[2], NULL, O_RDONLY | SH_DENYWR);
#endif

   if (doshSource == -1)
   {
      DPRINTF(("Can't open input file: %s.\n", STRLWR(argv[2])));
      bRetVal = FALSE;
      goto PUERTO_VALLARTA;
   }

#ifdef WINDOWS_APP
   doshDest = LZOpenFile(argv[3], & ofsDest,
                         OF_CREATE | OF_WRITE | OF_SHARE_EXCLUSIVE);
#else
   doshDest = FCREATE(argv[3]);
#endif

   if (doshDest == -1)
   {
      DPRINTF(("Can't open output file: %s.\n", STRLWR(argv[3])));
      bRetVal = FALSE;
      goto PUERTO_VALLARTA;
   }

/******************************** Test Call ********************************/

   switch (nTestNum)
   {
      case 1:
         lTestRetVal = TestCopyLZFile(doshSource, doshDest);
         break;

      case 2:
         lTestRetVal = TestLZCopy(doshSource, doshDest);
         break;

      case 3:
         lTestRetVal = TestLZSeekAndLZRead(doshSource, doshDest, FORWARD);
         break;

      case 4:
      default:
         lTestRetVal = TestLZSeekAndLZRead(doshSource, doshDest, BACKWARD);
         break;
   }

/***************************************************************************/

   if (lTestRetVal < 0)
   {
      switch(lTestRetVal)
      {
         case LZERROR_BADINHANDLE:
            lpszErrorName = "LZERROR_BADINHANDLE";
            break;

         case LZERROR_BADOUTHANDLE:
            lpszErrorName = "LZERROR_BADOUTHANDLE";
            break;

         case LZERROR_READ:
            lpszErrorName = "LZERROR_READ";
            break;

         case LZERROR_WRITE:
            lpszErrorName = "LZERROR_WRITE";
            break;

         case LZERROR_GLOBALLOC:
            lpszErrorName = "LZERROR_GLOBALLOC";
            break;

         case LZERROR_GLOBLOCK:
            lpszErrorName = "LZERROR_GLOBLOCK";
            break;

         case LZERROR_BADVALUE:
            lpszErrorName = "LZERROR_BADVALUE";
            break;

         case LZERROR_UNKNOWNALG:
            lpszErrorName = "LZERROR_UNKNOWNALG";
            break;
      }

      DPRINTF(("Test failed, returning %s.\n", lpszErrorName));
      bRetVal = FALSE;
      goto PUERTO_VALLARTA;
   }

   DPRINTF(("Test succeeded.  %ld bytes in output file.\n", lTestRetVal));

PUERTO_VALLARTA:
   return(bRetVal);
}

