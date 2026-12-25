/*
** args.c - Command line argument manipulation functions.
**
** Author:  DavidDi
**
** N.b., setargv.obj must be linked with this module for the command line
** parsing to function properly.
*/


// Headers
///////////

#include <conio.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "..\libs\common.h"
#ifdef COMPRESS
#include "..\libs\header.h"
#endif

#include "args.h"
#include "main.h"
#include "messages.h"


// Globals
///////////

// All the globals defined in this module are set by ParseArguments().

BOOL bDoRename,         // flag for performing compressed file renaming
     bDisplayHelp,      // flag for displaying help information
     bTargetIsDir;      // flag telling whether or not files are being
                        // compressed to a directory

int nNumFileSpecs,      // number of non-switch, non-directory command line
                        // arguments, assumed to be file specifications
    iLastSourceArg;     // index of last source argument that should be used

#ifdef COMPRESS
BYTE byteAlgorithm;     // compression / expansion algorithm to use
#endif


// Module Variables
////////////////////
static BOOL bWildcardsInDest; // Are there wilcards in the destination spec?


// Local Prototypes
////////////////////
static int ReadString(char ARG_PTR *chBuf, int iBufSiz);
static BOOL PromptUser(char ARG_PTR *pszPrompt1, char ARG_PTR *pszPrompt2,
                       char szResponse[], int nLength);


/*
** ParseArguments()
**
** Parse command line arguments.
**
** Arguments:             like arguments to main(), plus
**             piTarget - Pointer to int to be filled in with index of
**                        "target" on command line.  The target is the last
**                        non-switch argument on the command line, not
**                        including the program name.
**
** Returns:    TRUE if command line arguments parsed successfully.  FALSE if
**             not.
**
** Globals:    All globals defined in this module are set in this function,
**             as described above.
*/
BOOL ParseArguments(int argc, char ARG_PTR *argv[], int *piTarget)
{
   int i;
   char chSwitch;
   LPSTR lpPSPCmdLineArgs, lpLastArg, lpNextArg;
   int nPSPCmdLineArgsLen;

   // Initialize target index to none.
   *piTarget = 0;

   // Set up default values for globals.

   bTargetIsDir = FALSE;
   iLastSourceArg = 0;
   nNumFileSpecs = 0;
   bWildcardsInDest = FALSE;

   bDoRename = FALSE;
   bDisplayHelp = FALSE;
#ifdef COMPRESS
   byteAlgorithm = DEFAULT_ALG;
#endif

   // Look at each command line argument.
   for (i = 1; i < argc; i++)
   {
      if (ISSWITCH(*(argv[i])))
      {
         // Get switch character.
         chSwitch = *(argv[i] + 1);

         // Classify switch.
         if (toupper(chSwitch) == toupper(chRENAME_SWITCH))
            bDoRename = TRUE;
         else if (toupper(chSwitch) == toupper(chHELP_SWITCH))
            bDisplayHelp = TRUE;
         else
         {
            // Unrecognized switch.
            printf(pszBAD_SWITCH, chSwitch);
            return(FALSE);
         }
      }
      else
      {
         // Keep track of last non-switch command line argument as
         // destination argument.
         iLastSourceArg = *piTarget;
         *piTarget = i;

         if (IsDir(argv[i]) == FALSE)
            // Non-switch arguments are assumed to be file specifications.
            nNumFileSpecs++;
      }
   }

   // Watch out for wildcard expansion here.  Set bTargetIsDir to TRUE only
   // if the last original non-switch command line argument was a directory
   // (WILDCARDS NOT ACCEPTED HERE).
   lpPSPCmdLineArgs = MAKE_FAR_POINTER(_psp, 0x80);
   nPSPCmdLineArgsLen = *lpPSPCmdLineArgs;

   // Find last non-switch argument.

   lpLastArg = lpNextArg = lpPSPCmdLineArgs + 1;

   while(*lpNextArg != chPSP_CMD_LINE_END)
   {
      // Skip initial white space.
      while (ISFILL(*lpNextArg))
#ifdef DBCS
         lpNextArg = AnsiNext(lpNextArg);
#else
         lpNextArg++;
#endif

      // Keep track of start of previous non-switch argument.
      if (! ISSWITCH(*lpNextArg) && *lpNextArg != chPSP_CMD_LINE_END)
         lpLastArg = lpNextArg;

      // Skip meat of argument.
      while (! ISFILL(*lpNextArg) && *lpNextArg != chPSP_CMD_LINE_END)
#ifdef DBCS
         lpNextArg = AnsiNext(lpNextArg);
#else
         lpNextArg++;
#endif
   }

   // Here, *lpNextArg == chPSP_CMD_LINE_END.

   // Did we find any non-switch arguments?

   if (lpLastArg > lpPSPCmdLineArgs + 1)
   {
      // Yes.  Null-terminate the last argument and see if it's a directory.
      // Use lpNextArg as a dummy work pointer.

      lpNextArg = lpLastArg;

      while (! ISFILL(*lpNextArg) && *lpNextArg != chPSP_CMD_LINE_END)
      {
         if (ISWILDCARD(*lpNextArg))
            bWildcardsInDest = TRUE;

#ifdef DBCS
         lpNextArg = AnsiNext(lpNextArg);
#else
         lpNextArg++;
#endif
      }

      // Wilcards not allowed in destination.

      if (! bWildcardsInDest)
      {
         char chSwiped;

         chSwiped = *lpNextArg;
         *lpNextArg = '\0';
         bTargetIsDir = IsDir(lpLastArg);
         *lpNextArg = chSwiped;
      }
   }

   // Bump up iLastSourceArg if necessary.
   if (bDoRename && ! bTargetIsDir)
      iLastSourceArg = *piTarget;

   // Command line arguments parsed successsfully.
   return(TRUE);
}


/*
** ReadString()
**
** Read a line from stdin into a buffer.
**
** Arguments:  szBuffer - destination buffer
**             nLength  - maximum buffer size, including null terminator
**
** Returns:    int - The number of characters read into szBuffer, not
**                   including the null terminator, or nRS_ABORT if the
**                   chABORT character is encountered.
**
** This function does not handle the case of strings which wrap.  So, in
** order for the BACKSPACE key to erase all the input characters, the value
** of nLength should limit input to one screen row.
**
** The line is terminated when the buffer is full, when a newline is
** encountered ('\n'), or when a Control-Z or chABORT is encountered.  The
** line is terminated by a NULL character ('\0'); any newline ('\n') is not
** retained.
*/
static int ReadString(char ARG_PTR *szBuffer, int nLength)
{
   int i = 0;
   char chIn;
   int iBufEnd = nLength - 1;

   /* Store characters in szBuffer[] until it's full.  Don't exit loop until
    * CR or CTRL-Z or chABORT received.
    */

   while (((chIn = (char)getch()) != CTRL_Z) &&
          (chIn != CR) &&
          (chIn != ESCAPE))
   {
      if (isprint(chIn))
      {
         // Store and display the character if possible.  Ring the bell if
         // the buffer is already full.

         if (i < iBufEnd)
         {
            putch(chIn);
            szBuffer[i++] = chIn;
         }
         else
            putch(BELL);
      }
      else if (chIn == BKSP)
      {
         // Backspace - wipe out previous character.

         if (i > 0)
         {
            putch(BKSP);
            putch(SPACE);
            putch(BKSP);
            szBuffer[i--] = '\0';
            continue;
         }
      }
      else
         // Unacceptable character.  Ring the bell.
         putch(BELL);
   }

   // Null-terminate string.
   szBuffer[i] = '\0';

   // Did the user abort the entry?
   if (chIn == ESCAPE)
      i = nRS_ABORT;

   printf(pszNEWLINE);

   // Flush input buffer.
   fflush(stdin);

   return(i);
}


/*
** PromptUser()
**
** Prompts the user for an entry.
**
** Arguments:  pszPrompt1 - First prompt to display.
**             pszPrompt2 - Entry prompt to display.
**             szResponse - Buffer to be filled in with user's response to
**                          prompt.
**             nLength    - Length of szResponse[] in bytes.
**
** Returns:    int - The number of characters read into szBuffer, not
**                   including the null terminator.
*/
static BOOL PromptUser(char ARG_PTR *pszPrompt1, char ARG_PTR *pszPrompt2,
                       char szResponse[], int nLength)
{
   int iPromptRet = 0;

   /* Display banner prompt. */
   printf(pszPrompt1);

   /* Display the entry prompt over and over until the user enters a string
    * of non-zero length.
    */
   while (! iPromptRet || iPromptRet == nRS_ABORT)
   {
      printf(pszPrompt2);
      iPromptRet = ReadString(szResponse, nLength);
   }

   printf(pszNEWLINE);

   return(iPromptRet);
}


/*
** CheckArguments()
**
** Check command line arguments.  Prompt for source and destination if
** necessary.  Fill in argv[] entries with user's response if prompting was
** necessary.  Indicate which arguments (argv[] entries) were filled in.
**
** Arguments:  szSource      - Buffer to be filled in with user's response to
**                             source prompt, if necessary.
**             nSourceLength - Length of szSource in bytes.
**             szDest        - Buffer to be filled in with user's response to
**                             destination prompt, if necessary.
**             nDestLength   - Length of szDest in bytes.
**
** Returns:    int - nORIGINAL_ARGS_OK:       Original command line arguments
**                                            acceptable.  szSource[] == "".
**                                            szDest[] == "".
**
**                   nASKED_FOR_DEST:         Only source specified on
**                                            command line.  szSource == "".
**                                            szDest[] filled in with user's
**                                            response to destination prompt.
**
**                   nASKED_FOR_SRC_AND_DEST: No files specified on command
**                                            line.  szSource[] and szDest[]
**                                            filled in with user's responses
**                                            to prompts.
**
** Globals:    none
*/
int CheckArguments(char szSource[], int nSourceLength,
                   char szDest[], int nDestLength)
{
   if (nNumFileSpecs < 1)
   {
      // No file specifications given.
      PromptUser(pszSOURCE_PROMPT1, pszSOURCE_PROMPT2, szSource, nSourceLength);
      PromptUser(pszDEST_PROMPT1, pszDEST_PROMPT2, szDest, nDestLength);

      return(nASKED_FOR_SRC_AND_DEST);
   }
   // Here, we have one or more arguments.
   else if ((nNumFileSpecs != 2 || bWildcardsInDest == TRUE) &&
            bTargetIsDir == FALSE &&
            bDoRename == FALSE)
   {
      // We don't want to process source files on to themselves.  Ask for a
      // destination.
      szSource[0] = '\0';

      // Can we accept either a file or a directory as the destination, or
      // only a directory?
      if (nNumFileSpecs > 1)
         // Only a directory for multiple source specs.
         PromptUser(pszDIR_DEST_PROMPT1, pszDIR_DEST_PROMPT2, szDest, nDestLength);
      else
         // Either a file or a directory for a single source spec.
         PromptUser(pszDEST_PROMPT1, pszDEST_PROMPT2, szDest, nDestLength);

      return(nASKED_FOR_DEST_ONLY);
   }
   else
   {
      // Original command line arguments acceptable.
      szSource[0] = '\0';
      szDest[0] = '\0';
      return(nORIGINAL_ARGS_OK);
   }
}


/*
** GetNextFileArg()
**
** Find the next file name argument on the command line.
**
** Arguments:  argv             - like argument to main()
**
** Returns:    int - Index in argv[] of next file name argument.  FAIL if
**                   none found.
**
** Globals:    none
**
** Only returns arguments up to and including the last source argument (as
** defined by iLastSourceArg).  Doesn't return switch or directory arguments.
*/
int GetNextFileArg(char ARG_PTR *argv[])
{
   int i;
   static int iPrevArg = 0;

   for (i = iPrevArg + 1; i <= iLastSourceArg; i++)
      if (! ISSWITCH(*(argv[i])) && ! IsDir((LPSTR)argv[i]))
         return(iPrevArg = i);

   return(FAIL);
}

