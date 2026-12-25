/*
 * zombie.c - Routines for resurrecting a failed installation.
 * David Dickman
 * Copyright (C) Microsoft, 1991
 * September 4, 1991
 *
 *    Modification History:
 *
 *    09/04/91 - DavidDi - First cut.
 *
 *    (N.b., a "zombie" is a failed Windows installation.)
 */


/* Headers
***********/

#include <ctype.h>
#include <dos.h>
#include <fcntl.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dsu_hdr.h"    /* Standard header for DOS portion of setup. */


/* Constants
*************/

/* Boot log line classes. */

#define UNKNOWN_CLASS   0
#define LOAD_START      1
#define LOAD_DONE       2
#define INIT_START      3
#define INIT_DONE       4
#define STATUS          5

/* AnalyzeBootDesc() return codes. */

#define NO_FAILURE      0
#define LOAD_FAILURE    1
#define INIT_FAILURE    2
#define BOGUS_LOG       3


/* Types
*********/

/* Boot section line class. */
typedef BYTE LINECLASS;

/* Line description structure used in boot log parsing. */

typedef struct tagBOOTLINE
{
   PINF pinfLine;       /* Pointer to start of line. */
   LINECLASS lc;        /* Line class. */
   int nLevel;          /* Nesting level. */
} BOOTLINE, far *PBOOTLINE;

/* Line classification structure. */

typedef struct tagLINECLASS
{
   PSTR szLHS;          /* Left hand side. */
   LINECLASS lc;        /* Line class. */
} LINECLASSENTRY, far *PLINECLASSENTRY;


/* Module Variables
********************/

/* Boot line classifications. */

LINECLASSENTRY rglcBootLines[] =
{
   { "LoadStart",   LOAD_START },
   { "LoadSuccess", LOAD_DONE  },
   { "Init",        INIT_START },
   { "InitDone",    INIT_DONE  },
   { "Status",      STATUS     }
};

/* Number of boot line classifications (not including UNKNOWN_CLASS). */
#define NUM_LINE_CLASSES   (sizeof(rglcBootLines) / sizeof(LINECLASS))


/* Local Function Prototypes
*****************************/

static LINECLASS ClassifyBootLine(PINF pinfBootLine);
static PBOOTLINE DescribeBootSect(PINF pinfBootSect);
static LPTEXTLINE ClassifyFailureLine(PBOOTLINE pblFailure,
                                      char *pszInsert);
static int AnalyzeBootDesc(PBOOTLINE pblBootDesc,
                           LPTEXTLINE *plptlExplanation, char *pszInsert);
static void DestroyBootDesc(PBOOTLINE pblBootDesc);
static int CauseOfDeath(char *szBootLogSpec, LPTEXTLINE *plptlExplanation,
                        char *pszInsert);


/*
** static LINECLASS ClassifyBootLine(PINF pinfBootLine);
**
** Classifies a boot section line.
**
** Arguments:  pinfBootLine - Boot section line to classify.
**
** Returns:    LINECLASS - Boot section line class of given line, one of:
**
**                            UNKNOWN_CLASS
**                            LOAD_START
**                            LOAD_DONE
**                            INIT_START
**                            INIT_DONE
*/
static LINECLASS ClassifyBootLine(PINF pinfBootLine)
{
   int i;
   char szLHS[MAX_INF_LINE_LEN];

   /* Extract LHS. */

   if (infParseField(pinfBootLine, 0, szLHS, sizeof(szLHS)) == TRUE)
   {
      /* See if this LHS matches any of the known types. */

      for (i = 0; i < NUM_LINE_CLASSES; i++)
         if (strcmpi(rglcBootLines[i].szLHS, szLHS) == 0)
            return(rglcBootLines[i].lc);
   }

   /* No match found. */
   return(UNKNOWN_CLASS);
}


/*
** static PBOOTLINE DescribeBootSect(PINF pinfBootSect);
**
** Create a boot section description, which is a list of boot line
** description structures.
**
** Arguments:  pinfBootSect - Boot section to describe.
**
** Returns:    PBOOTLINE - Pointer to list of boot line description
**                         structures describing given boot section.
**                         Terminated by BOOTLINE with NULL .inf line.
*/
static PBOOTLINE DescribeBootSect(PINF pinfBootSect)
{
   int nNumBootLines, iCurLine;
   PBOOTLINE pblBootDesc, pblCurLine;
   int nLevel;

   /* How many lines are there in this boot section? */
   nNumBootLines = infLineCount(pinfBootSect);

   /* Allocate far heap space for list of boot line descriptions. */
   if ((pblBootDesc = (PBOOTLINE)FALLOC((nNumBootLines + 1) * sizeof(BOOTLINE)))
       == NULL)
      return(NULL);

   /* Build boot section description one line at a time. */

   for (iCurLine = nLevel = 0; nNumBootLines-- > 0 && pinfBootSect != NULL;
        iCurLine++, pinfBootSect = infNextLine(pinfBootSect))
   {
      pblCurLine = pblBootDesc + iCurLine;

      pblCurLine->pinfLine = pinfBootSect;
      pblCurLine->lc = ClassifyBootLine(pinfBootSect);
      switch (pblCurLine->lc)
      {
         case LOAD_START:
         case INIT_START:
            pblCurLine->nLevel = nLevel++;
            break;

         case LOAD_DONE:
         case INIT_DONE:
            pblCurLine->nLevel = --nLevel;
            break;

         case STATUS:
         case UNKNOWN_CLASS:
         default:
            pblCurLine->nLevel = nLevel;
            break;
      }
   }

   /* Terminate list with NULL .inf line. */
   pblBootDesc[iCurLine].pinfLine = NULL;
   pblBootDesc[iCurLine].lc = UNKNOWN_CLASS;
   pblBootDesc[iCurLine].nLevel = -1;

   /* Return boot section description. */
   return(pblBootDesc);
}


/*
** static LPTEXTLINE ClassifyFailureLine(PBOOTLINE pblFailure,
**                                       char *pszInsert);
**
** Classifies a boot log failure line.  Provides an explanation screen, and
** an appropriate string to insert into the explanation screen.
**
** Arguments:  pblFailure - Boot log line indicating failing component.
**             pszInsert  - Pointer to buffer for string to be sprintf()'ed
**                          into the explanation screen.  (Only a single
**                          string may be inserted.)
**
** Returns:    LPTEXTLINE - Pointer to text screen explaining the failure
**                          condition found.
**
** *pszInsert will be set to '\0' if there is no string to insert into the
** explanation screen.
*/
static LPTEXTLINE ClassifyFailureLine(PBOOTLINE pblFailure, char *pszInsert)
{
   char szRHS[MAX_INF_LINE_LEN];

   /* Extract RHS. */

   if (infParseField(pblFailure->pinfLine, 1, szRHS, sizeof(szRHS)) == TRUE)
   {
      /* See if this LHS matches any of the known types. */

      switch (pblFailure->lc)
      {
         case LOAD_START:
            strcpy(pszInsert, szRHS);
            return(LoadFailure);
            break;

         case INIT_START:
            strcpy(pszInsert, szRHS);
            return(InitFailure);
            break;
   
         default:
            break;
      }
   }

   *pszInsert = '\0';
   return(StoppedDuringWinSetup);
}


/*
** static int AnalyzeBootDesc(PBOOTLINE pblBootDesc,
**                            LPTEXTLINE *plptlExplanation,
**                            char *pszInsert);
**
** Analyzes a boot section description to find a boot failure condition.
**
** Arguments:  pblBootDesc      - Boot section description to analyze.
**             plptlExplanation - Pointer to text screen to be filled in with
**                                a failure explanation screen associated
**                                with the failure condition found.
**             pszInsert        - Pointer to buffer for string to be
**                                sprintf()'ed into the explanation screen.
**                                (Only a single string may be inserted.)
**
** Returns:    int - NO_FAILURE   if no failure condition is found.
**                   LOAD_FAILURE if a load failure was detected.
**                   INIT_FAILURE if an initialization failure was detected.
**                   BOGUS_LOG    if an error occurs while opening the boot
**                                log.
**
** Algorithm used:
**
**    1) Find the class, C, and level, N, of the last line, L.
**    2) If C is UNKNOWN_CLASS, use as L the last line above L whose class C
**          is not UNKNOWN_CLASS.
**    3) If no such L is found, return NO_FAILURE.
**    4) If C is LOAD_START or INIT_START, L indicates the failing component.
**    5) If not, and N == 0, return NO_FAILURE.
**    6) If not, find the last line, L', on level (N - 1) whose class is
**          LOAD_START or INIT_START.  L' indicates the failing component.
**    7) If no such L' is found, return NO_FAILURE.
**
** If NO_FAILURE is returned, the *plptlExplanation failure explanation
** assumes that what really happened is that Windows started correctly, and
** that Setup was stopped somewhere in Windows Setup before it was complete.
** E.g., system hung or user exited while copying files.
*/
static int AnalyzeBootDesc(PBOOTLINE pblBootDesc,
                           LPTEXTLINE *plptlExplanation, char *pszInsert)
{
   PBOOTLINE pblLastLine;
   int nLastLineLevel;

   /* 1) Find the last line in this section. */

   for (pblLastLine = pblBootDesc; pblLastLine->pinfLine != NULL;
        pblLastLine++)
      ;

   pblLastLine--;

   /* 2) Find the last line here or above whose class is LOAD_START,
    *    LOAD_DONE, INIT_START, or INIT_DONE. */

   while (pblLastLine >= pblBootDesc    &&
          pblLastLine->lc != LOAD_START &&
          pblLastLine->lc != LOAD_DONE  &&
          pblLastLine->lc != INIT_START &&
          pblLastLine->lc != INIT_DONE)
      pblLastLine--;

   /* 3) Did we search back to the beginning of the section? */

   if (pblLastLine < pblBootDesc)
   {
      *plptlExplanation = StoppedDuringWinSetup;
      *pszInsert = '\0';
      return(NO_FAILURE);
   }

   /* Assert: pblLastLine.lc is LOAD_START, LOAD_DONE, INIT_START, or
    * INIT_DONE. */

   /* 4) If class of pblLastLine is LOAD_START or INIT_START,
    *    pblLastLine.pinfLine indicates the failing component. */

   if (pblLastLine->lc == LOAD_START || pblLastLine->lc == INIT_START)
   {
      *plptlExplanation = ClassifyFailureLine(pblLastLine, pszInsert);
      return(pblLastLine->lc == LOAD_START ? LOAD_FAILURE : INIT_FAILURE);
   }

   /* 5) If level of last line == 0, there was no boot failure. */
   
   nLastLineLevel = pblLastLine->nLevel;

   if (nLastLineLevel == 0)
   {
      *plptlExplanation = StoppedDuringWinSetup;
      *pszInsert = '\0';
      return(NO_FAILURE);
   }

   /* 6) Find the last line on the previous level whose class is LOAD_START
    *    or INIT_START.  This line indicates the failing component. */

   while (pblLastLine >= pblBootDesc)
   {
      if (pblLastLine->nLevel < nLastLineLevel &&
          (pblLastLine->lc == LOAD_START || pblLastLine->lc == INIT_START))
         break;

      pblLastLine--;
   }

   /* 7) Did we search back to the beginning of the section, or out of the
    *    parent level? */

   if (pblLastLine < pblBootDesc)
   {
      *plptlExplanation = StoppedDuringWinSetup;
      *pszInsert = '\0';
      return(NO_FAILURE);
   }

   /* Assert: pblLastLine.lc is LOAD_START or INIT_START. */

   /* 6) pblLastLine.pinfLine indicates the failing component. */

   *plptlExplanation = ClassifyFailureLine(pblLastLine, pszInsert);
   return(pblLastLine->lc == LOAD_START ? LOAD_FAILURE : INIT_FAILURE);
}


/*
** static void DestroyBootDesc(PBOOTLINE pblBootDesc);
**
** Wipe out a boot section description.
**
** Arguments:  pblBootDesc - Boot section description to wipe out.
**
** Returns:    void
*/
static void DestroyBootDesc(PBOOTLINE pblBootDesc)
{
   if (pblBootDesc != NULL);
     FFREE(pblBootDesc);
}


/*
** static int CauseOfDeath(char *szBootLogSpec, LPTEXTLINE *plptlExplanation,
**                         char *pszInsert);
**
** Opens a boot log, and parses it looking for a boot failure condition.
**
** Arguments:  szBootLogSpec    - File specification of boot log to parse.
**             plptlExplanation - Pointer to text screen to be filled in with
**                                a failure explanation screen associated
**                                with the failure condition found.
**
** Returns:    int - One of the AnalyzeBootDesc() return codes.
*/
static int CauseOfDeath(char *szBootLogSpec, LPTEXTLINE *plptlExplanation,
                        char *pszInsert)
{
   int doshBootLog;
   int nFailureType;
   PINF pinfBootLog;
   PINF pinfBootSect;
   PBOOTLINE pblBootDesc;

   /* Try to open the boot log. */

   if ((doshBootLog = FOPEN(szBootLogSpec)) == -1)
   {
      *plptlExplanation = FailedToOpenBootLog;
      *pszInsert = '\0';
      return(BOGUS_LOG);
   }

   /* Read in the boot log. */

#pragma message("Hey!  We're collapsing white space on the RHSs of BOOTLOG.TXT lines.")
#pragma message("This will make multiple-word RHSs look squished and silly.")
#pragma message("How about adding a parameter to infLoadFile() that tells it whether")
#pragma message("to delete white space on the RHS or not?")

   pinfBootLog = infLoadFile(doshBootLog);

   FCLOSE(doshBootLog);

   if (pinfBootLog == NULL)
   {
      *plptlExplanation = FailedToOpenBootLog;
      *pszInsert = '\0';
      return(BOGUS_LOG);
   }

   /* Find the last boot section in the boot log. */

   pinfBootSect = infFindLastSection(pinfBootLog, BOOTLOG_SECT);

   if (pinfBootSect == NULL)
   {
      *plptlExplanation = CorruptBootLog;
      *pszInsert = '\0';
      return(BOGUS_LOG);
   }

   /* Create a boot section description on a line-by-line basis. */
   pblBootDesc = DescribeBootSect(pinfBootSect);

   /* Use the boot section description to determine what went wrong. */
   nFailureType = AnalyzeBootDesc(pblBootDesc, plptlExplanation, pszInsert);

   /* Done with analysis.  Wipe out the boot section description. */
   DestroyBootDesc(pblBootDesc);

   /* Free the boot log buffer. */
   infClose(pinfBootLog);

   /* Indicate what class of boot failure occurred. */
   return(nFailureType);
}


/*
** BOOL DestIsZombie(char *szZombiePath);
**
** Checks to see if a directory is a zombie installation (i.e., a failed
** Windows installation).
**
** Arguments:  szZombiePath - Directory to check.
**
** Returns:    BOOL - TRUE if szZombiePath is a zombie.  FALSE if not.
**
** A zombie directory is defined as a directory that contains gszTempWinCom and
** gszBootLog and GPSZSYSINI, and has a STATE_PROF entry in the BOOT_DESC_INI
** section.
*/
BOOL DestIsZombie(char *szZombiePath)
{
   FCB fcbSearch;
   char szFileSpec[MAXPATHLEN];
   char *pszFileNameStart;
   char szProfLine[MAX_INF_LINE_LEN];

#ifdef DEBUG
   if (gbIgnoreZombie)
      return(FALSE);
#endif

   /* No zombie detection during auto install. */
   if (gInstallMode == AUTO)
      return(FALSE);

   /* Set up zombie path specification. */
   strcpy(szFileSpec, szZombiePath);

   /* Keep track of end of zombie path. */
   pszFileNameStart = szFileSpec + strlen(szFileSpec);

   /* Set up WIN.COM search specification. */
   catpath(szFileSpec, gszTempWinCom);

   /* Look for WIN.COM. */
   if (DosFindFirst(&fcbSearch, szFileSpec, ATTR_FILES))
   {
      /* Found WIN.COM.  Set up BOOTLOG.TXT search specification. */
      *pszFileNameStart = '\0';
      catpath(szFileSpec, gszBootLog);

      /* Look for BOOTLOG.TXT. */
      if (DosFindFirst(&fcbSearch, szFileSpec, ATTR_FILES))
      {
         BOOL bFoundProf;
         char szOldSetupPath[MAXPATHLEN];
         char szOldSetupSystemPath[MAXPATHLEN];
         char szNewSetupSystemPath[MAXPATHLEN];

         /* Found BOOTLOG.TXT.  Check for a STATE_PROF profile under the
          * BOOT_DESC_INI section.
          */
         strcpy(szProfLine, STATE_PROF);

         /* Save old Setup and System paths.  We must replace them
          * temporarily to try to read in the target's SYSTEM.INI.
          */
         OBJECT2PATH(gohSetupPath, szOldSetupPath);
         OBJECT2PATH(gohSetupSystemPath, szOldSetupSystemPath);

         /* Set the target as the new Setup directory and its system
          * subdirectory as the System subdirectory.
          */
         PATH2OBJECT(gohSetupPath, szZombiePath);
         strcpy(szNewSetupSystemPath, szZombiePath);
         catpath(szNewSetupSystemPath, GPSZSYS);
         PATH2OBJECT(gohSetupSystemPath, szNewSetupSystemPath);

         /* Look for profile. */
         bFoundProf = fnIniEdit(GPSZSYSINI, GPSZBOOT_DESC_INI,
                                DISCARD_FIRST | RETURN, szProfLine);

         /* Forcibly discard the buffer just read in, so someone doesn't use
          * it by accident later.
          */
         fnIniEdit(GPSZSYSINI, NULL, DISCARD_FIRST, NULL);

         /* Restore original paths. */
         PATH2OBJECT(gohSetupSystemPath, szOldSetupPath);
         PATH2OBJECT(gohSetupSystemPath, szOldSetupSystemPath);

         if (bFoundProf)
            /* Found the profile we were looking for.  This is a zombie. */
            return(TRUE);
      }
   }

   /* Not a zombie. */
   return(FALSE);
}


/*
** BOOL PromptForResurrection(char *szZombiePath);
**
** Ask the user if they want to try to resurrect a zombie.
**
** Arguments:  szZombiePath - Directory of zombie to resurrect.
**
** Returns:    BOOL - TRUE if user wants to try resurrection.  FALSE if not.
*/
BOOL PromptForResurrection(char *szZombiePath)
{
   unsigned iKey;
   BOOL bReturn;

   /* Set up prompt screen. */

   CLEARSCREEN(STDWINDOWCOLOR);
   fnDrawStandardFooter(STDFOOTERTEXTCOLOR, RecoverOpt, NoRecoverOpt,
                        HelpOpt, ExitOpt, NULL);
   fnDrawInfoText(ZombiePrompt, &szZombiePath, &StdColors);

   /* Poll for user's response
    * (ENTER ==> resurrect, N ==> don't resurrect). */

   fnFlushKeys();

   for (iKey = fnMyGetc(); ; iKey = fnMyGetc())
   {
      if (iKey == ENTER)
      {
         bReturn = TRUE;
         break;
      }
      else if (tolower(iKey) == 'n')
      {
         bReturn = FALSE;
         break;
      }
      else if (iKey == F3)
         fnPaintErrorText(WindowsNotInstalled, NULL, NON_FATAL, ExitOpt,
                          EnterOpt, 0);
      else if (iKey == F1)
         fnHelp(ZombieHelp, NULL);
   }

   CLRALLFOOTER(STDFOOTERCOLOR);
   return(bReturn);
}


/*
** void ExplainZombie(char *szZombiePath);
**
** Displays an explanation of the installation failure, perhaps suggesting a
** remedy.
**
** Arguments:  szZombiePath - Directory of zombie to resurrect.
**
** Returns:    int - One of the return codes from CauseOfDeath().
**
** Currently, we only support a single variable string, pszInsert, to be
** sprintf()'ed into the explanation screen.
*/
int ExplainZombie(char *szZombiePath)
{
   LPTEXTLINE lptlExplanation;
   int nFailureType;
   char szInsert[MAX_INF_LINE_LEN];
   char *pszInsert = szInsert;
   char szBootLogSpec[MAXPATHLEN];

   /* Create the boot log file specification. */

   strcpy(szBootLogSpec, szZombiePath);
   catpath(szBootLogSpec, gszBootLog);

   /* Parse the boot log to determine what, if anything, went wrong during
    * Windows boot-up. */
   nFailureType = CauseOfDeath(szBootLogSpec, &lptlExplanation, szInsert);

   /* Process all the error conditions the same way.  Just display the
    * failure explanation, and wait for the user to hit ENTER. */
   fnPaintErrorText(lptlExplanation, &pszInsert, NON_FATAL, EnterOpt,
                    ExitOpt, 0);

   /* Move to the zombie directory. */
   if (DosChDir(szZombiePath))
      /* Couldn't change to zombie directory.  Bail out. */
      fnPaintErrorText(ChangeDirFailed, NULL, FATAL, ExitOpt, 0);

   /* Indicate what type of failure occurred. */
   return(nFailureType);
}

