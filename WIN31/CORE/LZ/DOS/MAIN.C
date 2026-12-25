/*
** main.c - Main module for DOS command line LZA file compression / expansion
**          programs.
**
** Author: DavidDi
**
** This module is compiled twice - once for COMPRESS (COMPRESS defined) and
** once for EXPAND (COMPRESS not defined).
*/


// Headers
///////////

#include <malloc.h>
#include <stdio.h>
#include <string.h>

#include "..\libs\common.h"
#include "..\libs\buffers.h"
#include "..\libs\header.h"

#include "args.h"
#include "main.h"
#include "messages.h"


// Globals
///////////

char ARG_PTR *pszInFileName,     // input file name
             *pszOutFileName,    // output file name
             *pszTargetName;     // target path name


// Module Variables
////////////////////

#ifndef COMPRESS
static BOOL bCopyingFile;        // Is current file being copied or expanded?
#endif


// Local Prototypes
////////////////////

static void DisplayErrorMessage(int fError);
static void MakeDestFileName(char ARG_PTR *argv[], char ARG_PTR *pszDest);
static BOOL GetCanonicalName(LPSTR lpszFileName, LPSTR lpszCanonicalBuf);
static BOOL ActuallyTheSameFile(char ARG_PTR *pszFile1,
                                char ARG_PTR *pszFile2);
static BOOL ProcessNotification(char ARG_PTR *pszSource,
                                char ARG_PTR *pszDest, WORD wNotification);


/*
** static void DisplayErrorMessage(int fError);
**
** Display error message for given error condition.
**
** Arguments:  LZERROR_ code
**
** Returns:    void
**
** Globals:    none
*/
static void DisplayErrorMessage(int fError)
{
#ifdef COMPRESS
   switch(fError)
   {
      case LZERROR_BADINHANDLE:
         printf(pszNO_OPEN_INPUT, pszInFileName);
         break;

      case LZERROR_BADOUTHANDLE:
         printf(pszNO_OPEN_OUTPUT, pszOutFileName);
         break;

      case LZERROR_READ:
         printf(pszNO_READ_INPUT, pszInFileName);
         break;

      case LZERROR_WRITE:
         printf(pszOUT_OF_SPACE, pszOutFileName);
         break;

      case BLANK_ERROR:
         break;

      default:
         printf(pszGEN_FAILURE, pszInFileName, pszOutFileName);
         break;
   }
#else // EXPAND
   switch(fError)
   {
      case LZERROR_BADINHANDLE:
         printf(pszNO_OPEN_INPUT, pszInFileName);
         break;

      case LZERROR_BADOUTHANDLE:
         printf(pszNO_OPEN_OUTPUT, pszOutFileName);
         break;

      case LZERROR_READ:
         printf(pszFORMAT_ERROR, pszInFileName);
         break;

      case LZERROR_WRITE:
         printf(pszOUT_OF_SPACE, pszOutFileName);
         break;

      case LZERROR_UNKNOWNALG:
         printf(pszUNKNOWN_ALG, pszInFileName);
         break;

      case BLANK_ERROR:
         break;

      default:
         printf(pszGEN_FAILURE, pszInFileName, pszOutFileName);
         break;
   }
#endif
}


/*
** static void MakeDestFileName(char ARG_PTR *argv[], char ARG_PTR *pszDest);
**
** Create the appropriate destination file name.
**
** Arguments:  argv    - like argument to main()
**             pszDest - pointer to destination file name buffer to be filled
**                       in
**
** Returns:    void
**
** Globals:    none
*/
static void MakeDestFileName(char ARG_PTR *argv[], char ARG_PTR *pszDest)
{
   char ARG_PTR *pszDestFile;

   if (nNumFileSpecs == 2 && bTargetIsDir == FALSE && bDoRename == FALSE)
      // Compress a single input file to a single output file.
      STRCPY(pszDest, pszTargetName);
   else if (bTargetIsDir == TRUE)
   {
      // Prepend output file name with destination directory path name.
      STRCPY(pszDest, pszTargetName);

      // Isolate source file name from source file specification.
      pszDestFile = ExtractFileName(pszInFileName);

      // Add destination file name to destination directory path
      // specification.
      MakePathName(pszDest, pszDestFile);
   }
   else
      // Destination file name same as source file name.  N.b., this is an
      // error condition if (bDoRename == FALSE).
      STRCPY(pszDest, pszInFileName);
}


/*
** static BOOL GetCanonicalName(LPSTR lpszFileName, LPSTR lpszCanonicalBuf);
**
** Gets the canonical name for a given file specification.
**
** Arguments:  pszFileName    - file specification
**             szCanonicalBuf - buffer to be filled with canonical name
**
** Returns:    TRUE if successful.  FALSE if unsuccessful.
**
** N.b., szCanonicalBuf must be at least 128 bytes long.  The contents of
** szCanonicalBuf are only defined if the funstion returns TRUE.
**
*/
static BOOL GetCanonicalName(LPSTR lpszFileName, LPSTR lpszCanonicalBuf)
{
   BOOL bRetVal = FALSE;

   _asm
   {
      push  ds                      ; Save registers.
      push  si
      push  di

      lds   si, lpszFileName        ; Set source and destination.
      les   di, lpszCanonicalBuf

      mov   ah, 60h                 ; Get canonical name.
      int   21h

      jc    FAILED
      mov   bRetVal, TRUE

FAILED:
      pop   di                      ; Restore registers.
      pop   si
      pop   ds
   }

   return(bRetVal);
}


/*
** static BOOL ActuallyTheSameFile(char ARG_PTR *pszFile1,
**                                 char ARG_PTR *pszFile2);
**
** Checks to see if two file specifications point to the same physical file.
**
** Arguments:  pszFile1 - first file specification
**             pszFile2 - second file specification
**
** Returns:    BOOL - TRUE if the file specifications point to the same
**                    physical file.  FALSE if not.
**
** Globals:    none
*/
static BOOL ActuallyTheSameFile(char ARG_PTR *pszFile1,
                                char ARG_PTR *pszFile2)
{
   char szCanonicalName1[nMAX_ARG_LENGTH],
        szCanonicalName2[nMAX_ARG_LENGTH];

   if (GetCanonicalName(pszFile1, szCanonicalName1) &&
       GetCanonicalName(pszFile2, szCanonicalName2))
   {
      if (! strcmpi(szCanonicalName1, szCanonicalName2))
         return(TRUE);
   }

   return(FALSE);
}


/*
** static BOOL ProcessNotification(char ARG_PTR *pszSource,
**                                 char ARG_PTR *pszDest,
**                                 WORD wNotification);
**
** Callback function during file processing.
**
** Arguments:  pszSource     - source file name
**             pszDest       - destination file name
**             wNotification - process type query
**
** Returns:    BOOL - (wNotification == NOTIFY_START_*):
**                         TRUE if the source file should be "processed" into
**                         the destination file.  FALSE if not.
**                    else
**                         TRUE.
**
** Globals:    none
*/
static BOOL ProcessNotification(char ARG_PTR *pszSource,
                                char ARG_PTR *pszDest, WORD wNotification)
{
   switch(wNotification)
   {
#ifdef COMPRESS
      case NOTIFY_START_COMPRESS:
#else // EXPAND
      case NOTIFY_START_EXPAND:
      case NOTIFY_START_COPY:
#endif
      {
         // Fail if the source and destination files are identical.
         if (ActuallyTheSameFile(pszSource, pszDest))
         {
            printf(pszCOLLISION, pszSource);
            return(FALSE);
         }

         // Display start message.
#ifdef COMPRESS
         printf(pszCOMPRESSING, pszSource, pszDest);
#else // EXPAND
         if (wNotification == NOTIFY_START_EXPAND)
            printf(pszEXPANDING, pszSource, pszDest);
         else // NOTIFY_START_COPY
         {
            bCopyingFile = TRUE;
            printf(pszCOPYING, pszSource, pszDest);
         }
#endif
         break;
      }

      default:
         break;
   }

   return(TRUE);
}


/*
** int main(int argc, char *argv[]);
**
** Run command line file compression program.
**
** Arguments:  figure it out
**
** Returns:    int - EXIT_SUCCESS if compression finished successfully,
**                   EXIT_FAILURE if not.
**
** Globals:    none
*/
int main(int argc, char *argv[])
{
   int iSourceFileName,
       fError,
       iTarget,
       nTotalFiles = 0,
       nReturnCode = EXIT_SUCCESS;
   BOOL bFirstTime = TRUE;
   char **argvUsed = argv;
   char *argvPrompt[nNUM_PROMPT_ARGS];
   char szSource[nMAX_ARG_LENGTH];
   char szDest[nMAX_ARG_LENGTH];
   char szDestFileName[nMAX_ARG_LENGTH];
   long cblTotInSize = 0L,
        cblTotOutSize = 0L;

   // Display sign-on banner.
   printf(pszBANNER_TEXT);

   // Parse command line arguments.
   if (ParseArguments(argc, argv, &iTarget) != TRUE)
      return(EXIT_FAILURE);

   if (bDisplayHelp == TRUE)
   {
      // User asked for help.
      printf(pszINSTRUCTIONS);
      return(EXIT_SUCCESS);
   }

   // Check command line entries.
   switch (CheckArguments(szSource, sizeof(szSource), szDest, sizeof(szDest)))
   {
      case nASKED_FOR_SRC_AND_DEST:
         // Fill in dummy command line.
         argvPrompt[0] = argv[0];
         argvPrompt[1] = szSource;
         argvPrompt[2] = szDest;

         // Now we're using the dummy command line.
         argvUsed = argvPrompt;

         // Fill in globals.
         bTargetIsDir = IsDir(argvPrompt[2]);
         iLastSourceArg = 1;
         nNumFileSpecs = 1;
         if (! bTargetIsDir)
            nNumFileSpecs++;

         // Fill in target name.
         pszTargetName = argvPrompt[2];

         // If the user didn't specify an existing directory as the
         // destination, assume they meant the destination as a file name and
         // turn off renaming.
         if (! bTargetIsDir)
            bDoRename = FALSE;

         break;

      case nASKED_FOR_DEST_ONLY:
         // Fill in globals.
         bTargetIsDir = IsDir(szDest);
         iLastSourceArg = iTarget;
         if (! bTargetIsDir)
            nNumFileSpecs++;

         // Fill in target name.
         pszTargetName = szDest;

         // Check to see if the user entered a directory when they were
         // supposed to.
         if (nNumFileSpecs > 2 && bDoRename == FALSE && bTargetIsDir == FALSE)
         {
            // There are multiple files to process, and the destination
            // specification argument is not a directory.  But we weren't
            // told to rename the output files.  Bail out since we don't want
            // to wipe out the input files.
            printf(pszNOT_A_DIR, pszTargetName);
            return(FALSE);
         }

         break;

      case nORIGINAL_ARGS_OK:
      default:
         // Globals already filled in by ParseArguments().

         // Set up global target path name.
         pszTargetName = argv[iTarget];

         break;
   }

   // Set up ring buffer and I/O buffers.
   if (InitGlobalBuffers() != TRUE)
   {
      printf(pszINSUFF_MEM);
      return(EXIT_FAILURE);
   }

   // Process each source file.
   while ((iSourceFileName = GetNextFileArg(argvUsed)) != FAIL)
   {
      if (bFirstTime)
         bFirstTime = FALSE;
      else
         // Separate individual file processing message blocks by a blank
         // line.
         printf(pszNEWLINE);

      // Set up global input file name.
      pszInFileName = strlwr(argvUsed[iSourceFileName]);

      // Set up global output file name.
      MakeDestFileName(argvUsed, szDestFileName);
      pszOutFileName = strlwr(szDestFileName);

#ifdef COMPRESS
      if ((fError = Compress(ProcessNotification, pszInFileName,
                             pszOutFileName, byteAlgorithm, bDoRename))
          != TRUE)
         // Deal with returned error codes.
         DisplayErrorMessage(nReturnCode = fError);
#else // EXPAND
      // Assume current file will be expanded.  The ProcessNotification()
      // callback will change this module global to TRUE if the file is being
      // copied instead of expanded.
      bCopyingFile = FALSE;

      if ((fError = Expand(ProcessNotification, pszInFileName,
                           pszOutFileName, bDoRename))
          != TRUE)
      {
         // In single file processing, if we can't find the source file as
         // specified, look for a file with the corresponding compressed
         // name.
         if (fError == LZERROR_BADINHANDLE && nNumFileSpecs < 3)
         {
            // + 2 for MakeCompressedName()
            char szSourceFileName[nMAX_ARG_LENGTH + 2];

            // Create compressed file name.
            strcpy(szSourceFileName, pszInFileName);
            MakeCompressedName(szSourceFileName);
            strlwr(szSourceFileName);

            if ((fError = Expand(ProcessNotification, szSourceFileName,
                                 pszOutFileName, bDoRename))
                != TRUE)
               // Deal with returned error codes.
               DisplayErrorMessage(nReturnCode = fError);
         }
      }
#endif
      else
      {
         // Keep track of cumulative statistics.
         cblTotInSize += cblInSize;
         cblTotOutSize += cblOutSize;
         nTotalFiles++;

         // Display report for each file.
#ifdef COMPRESS
         if (cblInSize && cblOutSize)
            printf(pszFILE_REPORT, pszInFileName, cblInSize, cblOutSize,
                   (int)(100 - 100 * cblOutSize / cblInSize));
         else
            printf(pszEMPTY_FILE_REPORT, pszInFileName, cblInSize,
                   cblOutSize);
#else // EXPAND
         if (cblInSize && cblOutSize)
         {
            if (bCopyingFile)
               printf(pszCOPY_REPORT, pszInFileName, cblInSize);
            else
               printf(pszFILE_REPORT, pszInFileName, cblInSize, cblOutSize,
                      (int)(100 * cblOutSize / cblInSize - 100));
         }
         else
            printf(pszEMPTY_FILE_REPORT, pszInFileName, cblInSize,
                   cblOutSize);
#endif
      }
   }

   // Free memory used by ring buffer and I/O buffers.
   FreeGlobalBuffers();

   // Display cumulative report for multiple files.
   if (nTotalFiles > 1)
#ifdef COMPRESS
      printf(pszTOTAL_REPORT, nTotalFiles, cblTotInSize, cblTotOutSize,
             (int)(100 - 100 * cblTotOutSize / cblTotInSize));
#else // EXPAND
      printf(pszTOTAL_REPORT, nTotalFiles, cblTotInSize, cblTotOutSize,
             (int)(100 * cblTotOutSize / cblTotInSize - 100));
#endif

   return(nReturnCode);
}

