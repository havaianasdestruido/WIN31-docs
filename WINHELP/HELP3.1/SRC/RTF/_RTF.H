/* _rtf.h
 *
 *    Private header file for RTF parser routines.
 */

#define HELP30
#ifdef HELP30   /* Header for Help 3.0 project */

#define H_RTF
#include <help.h>

/* Definitions from cstd.h: */

#define FOREVER     while (fTrue)
#define szNull      ((char *) 0)
#define pchNull     ((char *) 0)
#define chNil       ('\0')
/****************************/

#define AssertData      /* Unused for Help 3.0 */

#else         /* Header for other than Help 3.0 project */

#define CC
#define NOMINMAX
#include <cstd.h>

typedef char FAR *    LPSTR;
#define pNil          ((void *) 0)
#define AssertF(f)    Assert(f)

#include <rtf.h>  /* in \inc directory of Help 3.0 project.  Also
                   * includes token.h in the same directory.      */

#endif


#define chEOF       ((char) -1)
#define chEOFAlt    ((char) 0x1A)   /* Alternative EOF symbol used by
                                     * certain bogus editors. */
#define chLeft      '{'
#define chCommand   '\\'
#define chRight     '}'


#define pfileNull         ((FILE *) 0)
#define psymNull          ((SYM *) 0)
#define pfteNull          ((PFTE) 0)


/* Buffer for parsing, defined in lex.c: */
#define cchParseBuffer        2001  /* for weird reasons, should be odd */
extern char rgchParseBuffer[];


/*   Memory allocation routines.  A specialized version of these 
 * routines is provided in rtfmem.c, designed to reduce memory 
 * fragmentation.  
 */
PV    PvAlloc(unsigned int);
VOID  FreePv(PV);
PV    PvReallocPv(PV, unsigned int);
SZ    SzDup(SZ);


/* Symbol table entry.
 */
typedef struct
  {
  SZ sz;    /* Name of symbol */
  LEX lex;  /* lex.arg contains default value for this symbol */
  } SYM, * PSYM;


/* Functions in scan.c: */
TOK TokScanPbuf(PBUF pbuf, char * sz, int cch);
VOID UnscanToken(PBUF pbuf);

/* Functions in symbol.c: */
LEX LexFromCommandSz(char * sz);
#ifdef DEBUG
VOID VerifySymbolTable(void);
#endif

/* Functions in rtfio.c: */
char ChGet(PBUF pbuf);
VOID UngetCh(char ch, PBUF pbuf);

/* Functions in parsearg.c: */
VOID ParseHexnum (PLEX plex, PBUF pbuf);
VOID ParseSectionIgnore (PBUF pbuf);
VOID ParseArgs (PLEX plex, char * sz, PBUF pbuf);
