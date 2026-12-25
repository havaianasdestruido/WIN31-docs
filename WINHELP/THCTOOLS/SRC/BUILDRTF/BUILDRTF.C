/*****************************************************************************
*                                                                            *
*  BUILDRTF.C                                                                *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent:  This module takes as input a list of file and creates     *
*                  and RTF file that, when compiled, will 1) have the        *
*                  contents topic be a list of the first lines of each       *
*                  file (jump), 2) each file will be a topic, and 3)         *
*                  all the topics will be in a next/prev list.               *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  Robert Bunney                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created by Robert Bunney
*
*  08/29/90  RobertBu Fixed problem with NULL title.
*  02/11/91  LeoN     Enabled advisor format output and -a switch.
*
*****************************************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <malloc.h>
#include <ctype.h>
#include <io.h>
#include <assert.h>

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define MAJOR_VERSION   0
#define MINOR_VERSION   1
#define SVERSION        "0.1"
#define MAX_BUFF        1024
#define MAX_FILES        512
#define SMAX_FILES       "512"

                              /* State Defines                            */
#define S_CLEAR         0
#define S_TITLE         1      /* Next parameter is the input file name    */
#define S_IDENT         2
#define S_DEBUG         3      /* Set the debug flag                       */

                /* ############### ERRORS #############*/
#define ERR_NO_ERROR          0
#define ERR_IN_OPEN           1
#define ERR_OUT_MEM           2
#define ERR_TOO_MANY          3

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

#define HELP_SIZE (sizeof(HelpTable) / sizeof(HelpTable[0]))
char *HelpTable[] =
 {
  "Usage: BUILDRTF [option(s)] file-list",
  "/T (Title) - Specify the index title",
  "/I (Identifier) - Context string to use for root topic"
 };

                                        /* Table for outputing errors       */
char *ErrorTable[] = {
            "",                                              /*  0  */
        "Cannot open output file %s",                        /*  1  */
        "Not enough memory",                                 /*  2  */
        "Files exceeded "SMAX_FILES,                         /*  3  */
 };

/* ----------- RTF strings ----------------- */

char szIntro[] = "{\\rtf1\\ansi" ;      /* Begins AN RTF file               */
char szFinal[] = "}\n";                 /* Ends an RTF file                 */
                                        /* Font table                       */
char szFont[] = "\\deff0{\\fonttbl{\\f0\\froman Tms Rmn;}\
{\\f1\\fswiss Helv;}{\\f2\\fmodern Courier;}}";
                                        /* Color table                      */
char szColor[] = "{\\colortbl;\\red0\\green0\\blue0;\\red0\\green0\\blue255;"\
"\\red0\\green255\\blue255;\\red0\\green255\\blue0;"\
"\\red255\\green0\\blue255;\\red255\\green0\\blue0;"\
"\\red255\\green255\\blue0;\\red255\\green255\\blue255;}";
                                        /* Title for a topic                */
char szTitle1[]="\\pard\\plain\\fs24\\f1\\b\\qc ";
char szTitle2[]="\\par\\par\n";
                                        /* Line of text output              */
char szLineOut1[] = "\\pard\\plain\\keep\\fs20\\f2 ";
char szLineOut2[] = "\\par\n";
                                        /* Jump (index entry) line          */
char szJumpLineOut1[] = "\\pard\\plain\\keep\\fs20\\f1\\uldb ";
char szJumpLineOut2[] = "{\\plain\\v %s}\\par\n";
                                        /* Page break                       */
char szPage[] = "\\page\n";

                                        /* Footnote string                  */
char szFootnote[] =
   "{\\fs16\\up6 %c{\\footnote \\pard\\plain \\fs20 {\\fs16\\up6 %c} %s}}\n" ;

char szTab[] = "\\tab ";

/*------------- Other stuff ------------ */

char szEmpty[] = "";                    /* Empty string (for error output)  */

char szContext[20] = "Context";         /* Used to construct context string */
int  cContext      = 7;                 /* strlen of szContext              */

char szNextPrev[20] = "NP";             /* Used to construct next/prev tok  */
int  cNextPrev      = 2;                /* strlen of szNextPrev             */

char *rgpItemTable[MAX_FILES];          /* Table of topic titles (for index)*/
int  cItemTable = 0;                    /* Number of titles in ItemTable    */

char *pTitle = NULL;
char *pIdent = NULL;

int nFile = 0;                          /* Number to use with file          */
int fAdvisor = 0;                       /* TRUE => output advisor info      */

unsigned int State = S_CLEAR;           /* Command line parsing state       */

char szNoTitle[] = "No Title";          /* No title on .RD file             */


/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

void   near pascal OutputIndex  (void);
void   cdecl       main         (int, char**);
void   near pascal OutputFile   (char *);
char * near pascal PMalloc      (char *);
void   near pascal Error        (int, char*, long);
void   near pascal SwitchCheck  (char **);
void   near pascal StripEnd     (char *);
void   near pascal LineOut      (char *);

/*###########################################################################
################################## M A I N ##################################
###########################################################################*/

void cdecl main(argc, argv)
int argc;
char *argv[];
 {
  int i;
  int fIntro;

  fprintf(stderr,"Microsoft (R) BUILDRTF Version "SVERSION"\n");
  fprintf(stderr, "Copyright (C) Microsoft Corp 1990.  All rights reserved.\n\n");

                                        /* Executed without parameters      */
  if (isatty(fileno(stdin)) && (argc <= 1))
   {
    for (i = 0; i < HELP_SIZE; i++)
      printf("%s\n", HelpTable[i]);
    exit(1);
   }
                                        /* Output intro, font table, and    */
                                        /*   color table                    */
  for(i=1; i<argc; i++)
    {
    SwitchCheck(&argv[i]);
    if (argv[i][0] == '\0') continue;

    if (State & S_TITLE)                 /* Look for title for index        */
      {
      State &= ~S_TITLE;
      pTitle = PMalloc(argv[i]);
      continue;
      }

    if (State & S_IDENT)                 /* Look for title for index        */
      {
      State &= ~S_IDENT;
      pIdent = PMalloc(argv[i]);
      continue;
      }

    if (!fIntro && !fAdvisor)
      {
      fIntro = 1;
      printf("%s%s%s", szIntro,szFont,szColor);
      }

    OutputFile(argv[i]);                /* Output file as topic             */
    }

  OutputIndex();
  if (!fAdvisor)
    printf(szFinal);
  exit(0);
  }

/***************************************************************************
 *
 -  Name       LineOut
 -
 *  Purpose    Sends a string of ASCII to output as as a string of RTF
 *
 *  Arguments  pch - pointer to string to output
 *
 *  Returns    Nothing.
 *
 ***************************************************************************/

void near pascal LineOut(pch)
char *pch;
    {
    register int ch;

    for (;;)
      {
      ch = *pch++;
      if (!ch)
        break;

      if (   (!fAdvisor && ((ch == '{') || (ch == '}')))
          || (ch == '\\'))
        putchar('\\');

      if (!fAdvisor && (ch == '\x9'))
        {
        printf(szTab);
        continue;
        }

      putchar(ch);
      }
    if (fAdvisor)
      putchar ('\n');
    }


/***************************************************************************
 *
 -  Name       OutputIndex
 -
 *  Purpose    Output the index topic for the files
 *
 *  Arguments  None.
 *
 *  Returns    Nothing.
 *
 ***************************************************************************/

void near pascal OutputIndex(void)
  {
  int i;
  char *pch;

  if (fAdvisor)
    {
    LineOut (".context @release.index");
    for (i = 0; i < cItemTable; i++)
      {
      pch = rgpItemTable[i];
      if (pch == NULL)
        continue;
      StripEnd(pch);
      while (isspace(*pch))
        pch++;
      printf ("\\a%s\\v@L%i\\v\n", pch, i);
      }
    }
  else
    {
    if (pTitle)
      {
      printf(szFootnote,'$', '$', pTitle);
      puts(szTitle1);
      LineOut(pTitle);
      puts(szTitle2);
      }

    printf(szFootnote,'+', '+', "AAA");

    if (pIdent)
      printf(szFootnote,'#', '#', pIdent);
    else
      printf(szFootnote,'#', '#', "Root_Topic");

    for (i = 0; i < cItemTable; i++)
      {
      pch = rgpItemTable[i];
      if (pch == NULL)
        continue;
      StripEnd(pch);
      while (isspace(*pch)) pch++;
      itoa(i, &szContext[cContext], 10);
      puts(szJumpLineOut1);
      LineOut(pch);
      printf(szJumpLineOut2, szContext);
      }
    printf(szPage);
    }
  }


/***************************************************************************
 *
 -  Name       OutputFile
 -
 *  Purpose    Output a text file as a page in a RTF file
 *
 *  Arguments  szFile - name of file to output.
 *
 *  Returns    Nothing.
 *
 ***************************************************************************/

void near pascal OutputFile(szFile)
char *szFile;
  {
  FILE *pfileIn;
  char rgchBuffer[MAX_BUFF];
  char *pch;

  if (!(pfileIn = fopen(szFile, "r")))
    {
    Error(ERR_IN_OPEN, szFile, 0L);
    return;
    }
                                        /* First line assumed to be title   */
  if (!fgets(rgchBuffer, MAX_BUFF, pfileIn))
    {
    fclose(pfileIn);
    return;
    }

  StripEnd(rgchBuffer);
  pch = rgchBuffer;
  while (isspace(*pch)) pch++;

  if (strlen(pch) == 0)
    pch = szNoTitle;

  if (cItemTable < MAX_FILES)
    rgpItemTable[cItemTable++] = PMalloc(pch);
  else
    {
    fclose(pfileIn);
    Error(ERR_TOO_MANY, szEmpty, 0L);
    return;
    }

  if (fAdvisor)
    {
    printf (".context @L%d\n", nFile);
    }
  else
    {
    printf(szFootnote,'$', '$', pch);
    itoa(nFile, &szNextPrev[cNextPrev], 10);
    printf(szFootnote,'+', '+', szNextPrev);
    itoa(nFile, &szContext[cContext], 10);
    printf(szFootnote,'#', '#', szContext);
    puts(szTitle1);
    }
  LineOut(pch);

  if (!fAdvisor)
    puts(szTitle2);

  while (fgets(rgchBuffer, MAX_BUFF, pfileIn))
    {
    StripEnd(rgchBuffer);
    if (!fAdvisor)
      puts(szLineOut1);
    LineOut(rgchBuffer);
    if (!fAdvisor)
      puts(szLineOut2);
    }

  if (!fAdvisor)
    printf(szPage);
  nFile++;
  fclose(pfileIn);
  }

/***************************************************************************
 *
 -  Name       StripEnd
 -
 *  Purpose    Strips trailing white space from the string
 *
 *  Arguments  szString - string to store.
 *
 *  Returns    Nothing.
 *
 ***************************************************************************/

void near pascal StripEnd(szString)
char *szString;
  {
  char *p;

  p = szString + strlen(szString) - 1;

  for (;;)
    {
    if (p < szString)                   /* No more string to process        */
      return;

    if (isspace(*p))                    /* Remove trailing white space      */
      {
      *p = '\0';
      p--;
      }
     else
       return;
    }
  }


/***************************************************************************
 *
 -  Name       PMalloc
 -
 *  Purpose    Place the specified string in a memory block
 *
 *  Arguments  szString - string to store.
 *
 *  Returns    Nothing.
 *
 ***************************************************************************/

char * near pascal PMalloc(szString)
char *szString;
  {
  int c;
  char *p;

  if ((c = strlen(szString)) <= 0)
    return NULL;

  if ((p = malloc(c+1)) == NULL)
    return NULL;

  strcpy(p, szString);
  return p;
  }


/***************************************************************************
 *
 -  Name       SwitchCheck
 -
 *  Purpose    SwitchCheck() looks at the passed pointer to a string and
 *             checks to see if the head of the string is a switch.
 *             If a switch is found, the switch is used to change a state
 *             variable, and the string is modified so that the switches
 *             is removed.
 *
 *  Arguments  Line - current argv position.
 *
 *  Returns    Nothing.
 *
 ***************************************************************************/

void near pascal SwitchCheck(Line)
char *Line[];
  {
  int i;

  assert(Line != NULL);

  if (*Line[0] != '-' && *Line[0] != '/') return;
  (*Line)++;

  while (isalpha(*Line[0]) || (*Line[0] == '?'))
    {
    switch(tolower(*Line[0]))
       {
      case 'a' :
        fAdvisor = 1;
        break;
      case 'd' :
        State |= S_DEBUG;
        break;
      case 't' :
        State |= S_TITLE;
        break;
      case 'i' :
        State |= S_IDENT;
        break;
      case 'h' :
      case '?' :
        for (i=0; i < HELP_SIZE; i++)
          printf("%s\n", HelpTable[i]);
        exit(1);
      default :
        printf("Warning : Unknown switch %c\n", *Line[0]);
      }
    (*Line)++;
    }
  }


/***************************************************************************
 *
 -  Name       Error
 -
 *  Purpose    Displays an error message
 *
 *  Arguments  n - index of message to display.
 *             p - aux. string that may be used by the message
 *             w - aux. long that may be used by the message.
 *
 *  Returns    Nothing.
 *
 ***************************************************************************/

void near pascal Error(n, p, l)
int n;
char *p;
long l;
  {
  printf("Error #%d: ", n);
  printf(ErrorTable[n], p, l);
  }
