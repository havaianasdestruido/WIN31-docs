/* _makephr.h
 */

#define H_MAKEPHR
#define H_SORT
#define H_HC
#include <help.h>


#include <stdio.h>
#define pfileNull   ((FILE *) 0)

#include <stdlib.h>
#include <string.h>


#define szNull      ((char *) 0)
#define chNil       ('\0')
#define cNil        (-1)          /* Nil count (used for invalid cMaxNKeyPh) */

#define cchBuf        (2048)      /* Generic buffer size */
#define cchMaxPhrase  (255)       /* Maximum length for a phrase */
#define cchLengthPrefix (5)       /* Width of count prefix for sorting in *
                                   *   length order */

/* Global flags defined in makephr.c: */
extern BOOL fVerbose;         /* Display extra information? */


/* Function Prototypes: */
VOID OutputPhrases( char *, char * );
VOID GenerateKeyPhrases( char *, char *, char *, int );
RC RcRemoveDuplicates( char *, char * );
BOOL FSlice( char *, char * );
