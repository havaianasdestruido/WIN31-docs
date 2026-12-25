/* phrmain.c
 *
 *    main() entry point for DOS utility version of makephr.  Parses
 * arguments and calls MakePhr().
 */


#include "_makephr.h"


/* Default input file name: */
#define szInputDefault  "help.tom"


/* Function prototypes: */
void PrintUsage( void );
void cdecl main( int, char ** );


void PrintUsage()
/* Prints usage line */
{
    printf("Usage: makephr [input file] [output file] [# of phrases]\n");
}



void cdecl main(cArg, rgszArg)
int cArg;
char ** rgszArg;
{
    char * szInputFile = szNull;
    char * szOutputFile = szNull;
    int cMaxNKeyPh = cNil;
    int iArg;

    /* Process arguments */

    for (iArg = 1; iArg < cArg; ++iArg)
    {
        if (rgszArg[iArg][0] == '?')
        {
            PrintUsage();
            exit(0);
        }

        if (rgszArg[iArg][0] >= '0' && rgszArg[iArg][1] <= '9')
        {
            if (cMaxNKeyPh == cNil)
                cMaxNKeyPh = atoi (rgszArg[iArg]);
            else
            {
                PrintUsage();
                exit(1);
            }
        }
        else
        {
            /* Check for undocumented "Verbose" flag */
            if (rgszArg[iArg][0] == '/' && rgszArg[iArg][1] == 'V')
                fVerbose = fTrue;

            /* Check for undocumented "Optimize" flag */
            else if (rgszArg[iArg][0] == '/' && rgszArg[iArg][1] == 'O')
                fOptimize = fTrue;

            else if (szInputFile == szNull)
                szInputFile = rgszArg[iArg];
            else if (szOutputFile == szNull)
                szOutputFile = rgszArg[iArg];
            else
            {
                PrintUsage();
                exit(1);
            }
        }
    }
    if (szInputFile == szNull)
        szInputFile = szInputDefault;


#ifdef DEBUG
    printf ("Input file is %s.\n", szInputFile);
    printf ("Output file is %s.\n", szOutputFile);
    printf ("Number of phrases is %d.\n", cMaxNKeyPh);
#endif /* DEBUG */

    RcMakePhr( szInputFile, szOutputFile, cMaxNKeyPh );
}


/* Filler code for standalone version. */
BOOL CDECL FShowProgress( iFoo )
int iFoo;
{
  Unreferenced( iFoo );
  return fFalse;
}
