/* test.c
 *
 *    Testing suites for the RTF parser.
 */

#include <stdio.h>
#include <stdlib.h>

#define HELP30
#ifdef HELP30

#define H_RTF
#include <help.h>

#else 

#define CC
#define NOMINMAX
#include <cstd.h>
#include <string.h>
#include <io.h>

typedef char FAR *    LPSTR;
#define pNil          ((void *) 0)
#include <rtf.h>  /* in \inc directory of Help 3.0 project */

#endif


#define pfileNull         ((FILE *) 0)

/* From _rtf.h: */
typedef struct
  {
  char * sz;    /* Name of symbol */
  LEX lex;  /* lex.arg contains default value for this symbol */
  } SYM, * PSYM;

/* From symbol.c: */
extern SYM rgsymTable[];

void PrintUsage(void);

void PrintUsage()
  {
  printf ("Usage: test [/q] [/o <error file>] files...\n");
  }


void cdecl main(int cArg, char ** rgszArg)
  {
  BUF buf;
  LEX lex;
  int i, j, indent;
  int ifte, icte;
  PFTE pfte;
  int iArg, isym;
  BOOL fQuiet = fFalse;

  /* Error file output.  Used for easy redirection of stderr. */
  FILE * pfileError;


  if ((iArg = 1) == cArg || rgszArg[iArg][0] == '?')
    {
    PrintUsage();
    exit(0);
    }

  if ((rgszArg[iArg][0] == '/' || rgszArg[iArg][0] == '-') &&
       rgszArg[iArg][1] == 'q')
    {
    fQuiet = fTrue;
    if (++iArg == cArg)
      exit(0);
    printf( "Quiet mode." );
    }

  if ((rgszArg[iArg][0] == '/' || rgszArg[iArg][0] == '-') &&
       rgszArg[iArg][1] == 'o')
    {
    pfileError = fopen (rgszArg[++iArg], "at");
    if (pfileError == pfileNull)
      {
      fprintf (stderr, "error:  Could not open %s.\n", rgszArg[iArg]);
        exit (1);
      }
    ++iArg;
    }
  else
    pfileError = stderr;

  for( ; iArg < cArg; ++iArg )
    {
    indent = 0;
    buf = BufOpenSz(rgszArg[iArg]);
    if (FBufError(buf))
      {
      fprintf (pfileError,"error:  %s not an RTF file.\n",rgszArg[iArg]);
      continue;
      }
    
    if (fQuiet)
      printf( "." );
    else
      printf( "\nRTF Tokens in file %s:\n", rgszArg[iArg] ); 

    for (lex = LexFromPbuf(&buf); lex.tok != tokEnd; lex =LexFromPbuf(&buf))
      {
      if (!fQuiet)
	{
	if (lex.tok == tokRight)
	  --indent;
	for (i = 0; i < indent; ++i)
	  printf("  ");
	if (lex.tok == tokLeft)
	  ++indent;
	      
	switch (lex.tok)
	{
	case tokLeft:
	  printf ("Left brace\n");
	  break;
	
	case tokRight:
	  printf ("Right brace\n");
	  break;
	
	case tokText:
	  printf ("Text token: >>%s<<\n", lex.arg.sz);
	  break;
      
	case tokUnknown:
	  fprintf (pfileError, "Unknown command: >>%s<< in %s\n", 
	    lex.arg.sz, rgszArg[iArg]);
	  break;
      
	case tokError:
	  fprintf (pfileError, "Bad RTF file.\n");
	  exit (1);

	case tokOOM:
	  fprintf( pfileError, "Parser has run out of memory.\n" );
	  exit (1);

	case tokFonttbl:
	  printf("Font table:\n");
	  printf("Number\tType\tName\n");
	  for (ifte = 0; ifte < lex.arg.pfntbl->cfte; ++ifte)
	    {
	    pfte = &lex.arg.pfntbl->rgfte[ifte];
	    printf ("%5d\t", pfte->fid);
	    switch (pfte->tokType)
	      {
	      case tokFnil:   printf("nil\t"); break;
	      case tokFroman:  printf("roman\t"); break;
	      case tokFswiss:  printf("swiss\t"); break;
	      case tokFmodern: printf("modern\t"); break;
	      case tokFscript: printf("script\t"); break;
	      case tokFdecor:  printf("decor\t"); break;
	      case tokFtech:  printf("tech\t"); break;
	      }
	    printf ("%s\n", pfte->szName);
	    }
	  break;

	case tokColortbl:
	  printf ("Color table:\n");
	  printf ("Number\tRed\tGreen\tBlue\n");
	  for (icte = 0; icte < lex.arg.pctbl->ccte; ++icte)
	    {
	    printf("%5d\t%3u\t%3u\t%3u\n", icte,
	      (unsigned) lex.arg.pctbl->rgcte[icte].red,
	      (unsigned) lex.arg.pctbl->rgcte[icte].green,
	      (unsigned) lex.arg.pctbl->rgcte[icte].blue );
	    }
	  break;
    
	case tokPict:
	  if (lex.art == artWbitmap)
	    {
	    printf ("Windows bitmap.\n");
	    printf ("bmType:    %d\n", lex.arg.pbitmap->bmType);
	    printf ("bmWidth:   %d\n", lex.arg.pbitmap->bmWidth);
	    printf ("bmHeight:   %d\n", lex.arg.pbitmap->bmHeight);
	    printf ("bmWidthBytes: %d\n", lex.arg.pbitmap->bmWidthBytes);
	    printf ("bmPlanes:   %d\n", lex.arg.pbitmap->bmPlanes);
	    printf ("bmBitsPixel: %d\n", lex.arg.pbitmap->bmBitsPixel);
	    for (i=0; i<lex.arg.pbitmap->bmHeight; ++i)
	      {
	      for (j = 0; j < lex.arg.pbitmap->bmWidthBytes; ++j)
		{
		printf( "%.2x", lex.arg.pbitmap->bmBits
		  [i*lex.arg.pbitmap->bmWidthBytes+j]);
		}
	      printf( "\n");
	      }
	    }
	  else if (lex.art == artWmetafile)
	    {
	    printf ("Windows metafile.\n");
	    printf ("mmType:    %d\n", lex.arg.pmetafile->mm);
	    printf ("cxExt:    %d\n", lex.arg.pmetafile->cxExt);
	    printf ("cyExt:    %d\n", lex.arg.pmetafile->cyExt);
	    printf ("cxGoal:    %d\n", lex.arg.pmetafile->ptGoal.x);
	    printf ("cyGoal:    %d\n", lex.arg.pmetafile->ptGoal.y);
	    for (i=0; i<lex.arg.pmetafile->cbBits; ++i)
	      printf( "%.2x", lex.arg.pmetafile->qBits[i]);
	    printf( "\n" );
	    }
	  else
	    printf ("Picture -- unknown type.\n");
	  break;

	default:
	  printf ("Command token: ");
	  isym = 0;
	  do
	    {
	    if (rgsymTable[isym].lex.tok == lex.tok)
	      {
	      printf( "'%s'.  ", rgsymTable[isym].sz );
	      break;
	      }
	    ++isym;
	    }
	  while (rgsymTable[isym-1].lex.tok != tokNBSpace);

	  switch (lex.art)
	    {
	    case artNone: printf("No argument.\n"); break;
	    case artInt:  printf("Integer: %d.\n", lex.arg.num); break;
	    case artString:printf("String: >>%s<<\n", lex.arg.sz);break;
	    default:    printf("\n"); break;
	    }
	  break;
	  } /* switch (lex.tok) */

	}  /* if (fQuiet) */

	FreeLexArg (&lex);
      }  /* for LexFromPbuf() */

    CloseBuf(buf);
    }  /* for each file */
  }


/*******************************************************************/
/*** The remaining code is only needed for non-Help 3.0 projects ***/
/*******************************************************************/

#ifndef HELP30

CALLBACK( VOID ) AssertFailedLine(NSZ nszFile, int wLine)
  {
  char szBuf[128];
  char * pch;

  strcpy (szBuf, "Assert failed: file ");
  strcat (szBuf, nszFile);
  strcat (szBuf, ", line ");

  pch = strchr (szBuf, chNil);
  *pch++ = (char) (wLine / 1000) + '0';
  wLine = wLine % 1000;
  *pch++ = (char) (wLine / 100) + '0';
  wLine = wLine % 100;
  *pch++ = (char) (wLine / 10) + '0';
  wLine = wLine % 10;
  *pch++ = (char) wLine + '0';

  strcat (szBuf, ".\n");

  AssertFailedSz(szBuf);
  }



CALLBACK(VOID) AssertFailedSz(NSZ nsz)
  {
  write (2, nsz, strlen(nsz));
  exit(1);
  }

#endif /* !HELP30 */
