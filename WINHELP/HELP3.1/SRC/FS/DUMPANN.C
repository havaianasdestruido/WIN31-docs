/*****************************************************************************
*                                                                            *
*  DUMPANN.C                                                                 *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  Dumps the fils in a .ANN file system.                                     *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  RobertBu                                                  *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:                                                  *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created from fsls on 11/12/90 by Robertbu
*
*  11/13/90  RobertBu Added additional path handling code.
*  02/04/91  Maha   changed ints to INT
*
*****************************************************************************/

#define H_LLFILE
#define H_FS
#define H_BTREE
#define H_MEM
#define H_VERSION

#include  <help.h>
#include  "fspriv.h"
#include  "vernum.h"

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define MaxAnnoTextLen 2048

#define ERR_OOM         1
#define ERR_NAF         2
#define ERR_FNF         3
#define ERR_NOOPEN      4
#define ERR_BADVERSION  5
#define ERR_UNKNOWN     6
#define ERR_MEMORY      7
#define ERR_BADREAD     8
#define ERR_BADCLOSE    9

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

VOID CDECL exit( INT );
VOID CDECL main( INT, PCH * );
VOID NEAR PASCAL FatalError(INT, char *, LONG);

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

char *nszVersion = "@VERSION";
char *nszLink    = "@LINK";

char rgchBuffer[MaxAnnoTextLen];

char *ErrorTable[] =
 {
  "",                                                  /*  0  */
  "out of memory.",                                    /*  1  */
  "not a valid annotation file.",                      /*  2  */
  "file not found:  %s.",                              /*  3  */
  "cannot open file:  %s.",                            /*  4  */
  "Bad file version",                                  /*  5  */
  "Unknow error.  Code: %ld.",                         /*  6  */
  "Problem with memory handling.",                     /*  7  */
  "Problem reading the file.",                         /*  8  */
  "Problem closing the file.",                         /*  9  */
 };


/***************************************************************************
 *
 -  Name:        main
 -
 ***************************************************************************/

VOID CDECL
main( cArg, ppchArg )
INT cArg;
PCH *ppchArg;
  {
  PCH   pchFS;
  RC    rc;
  HFS   hfs = hNil;
  HF    hf;
  CHAR  rgch[ 257 ];
  QFSHR qfshr;
  BTPOS btpos;
  FM    fm;
  LONG  lcb;

  sprintf(rgchBuffer, "%d.%d.%d", rmj, rmm, rup);
  fprintf(stderr,"Microsoft (R) DUMPANN Version %s\n", rgchBuffer);
  fprintf(stderr, "Copyright (C) Microsoft Corp 1990.  All rights reserved.\n\n");

  if ( cArg != 2 )
    {
    fprintf( stderr, "Usage: DUMPANN <annotation file>\n" );
    exit( 1 );
    }

  pchFS = ppchArg[1];

  if (fm = FmNewExistSzDir( pchFS, dirCurrent ))
    {
    hfs = HfsOpenFm( fm, fFSOpenReadOnly );
    DisposeFm(fm);
    }

  if (hfs == hNil)
    {
    SzCopy(rgch, pchFS);
    SzCat(rgch, ".ann");
    if (fm = FmNewExistSzDir( rgch, dirCurrent ))
      {
      hfs = HfsOpenFm( fm, fFSOpenReadOnly );
      DisposeFm(fm);
      }
    else
      {
      FatalError( ERR_FNF, pchFS, 0L);
      }
    }

  if ( hfs == hNil )
    {
    switch ( RcGetFSError() )
      {
      case rcOutOfMemory:
        FatalError( ERR_OOM, NULL, 0L);
      case rcInvalid:
        FatalError( ERR_NAF, NULL, 0L);
      case rcNoExists:
        FatalError( ERR_FNF, pchFS, 0L);
      case rcFailure:
        FatalError( ERR_NOOPEN, pchFS, 0L);
      case  rcBadVersion:
        FatalError( ERR_BADVERSION, NULL, 0L);
      default:
        FatalError(ERR_UNKNOWN, NULL, RcGetFSError());
      }
    }

  qfshr = QLockGh( hfs );

  if ( qfshr == qNil )
    FatalError(ERR_MEMORY, NULL, 0L);

  printf( "Annotation File: \"%s\"\n", pchFS );
  printf("__________________\n\n");

  rc = RcFirstHbt( qfshr->hbt, (KEY)rgch, qNil, &btpos );

  if ( rc != rcSuccess )
    printf( "no files\n" );

  if ((hf = HfOpenHfs( hfs, ( nszVersion ), fFSOpenReadOnly )) == hNil)
    FatalError (ERR_NAF, NULL, 0L);

  RcCloseHf( hf );

  while ( rc == rcSuccess )
    {
    if (!WCmpSz( rgch, nszVersion ) || !WCmpSz(rgch, nszLink ) )
      {
      rc = RcNextPos( qfshr->hbt, &btpos, &btpos );
      continue;
      }

    hf = HfOpenHfs( hfs, ( rgch ), fFSOpenReadOnly );

    if ( hf == hNil )
      FatalError(ERR_BADREAD, NULL, 0L);

    if ( ( lcb = LcbReadHf( hf, rgchBuffer, (LONG)MaxAnnoTextLen ) ) == (LONG)-1 )
      {
      FatalError(ERR_BADREAD, NULL, 0L);
      break;
      }
    rgchBuffer[lcb] = '\0';

    printf(rgchBuffer);
    printf("\n__________________\n\n");

    UnlockGh( hf );
    rc = RcCloseHf( hf );
    if ( rc != rcSuccess )
      FatalError(ERR_BADCLOSE, NULL, 0L);

    rc = RcNextPos( qfshr->hbt, &btpos, &btpos );
    if ( rc != rcSuccess ) break;

    rc = RcLookupByPos( qfshr->hbt, &btpos, (KEY)rgch, qNil );
    }

  UnlockGh( hfs );
  rc = RcCloseHfs( hfs );

  if ( rc != rcSuccess )
    FatalError(ERR_BADCLOSE, NULL, 0L);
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
 *  Returns    Never returns.  Does an Exit with the error code.
 *
 ***************************************************************************/

VOID NEAR PASCAL FatalError(n, p, l)
INT n;
char *p;
long l;
  {
  printf("DUMPANN Error #%d: ", n+1000);
  printf(ErrorTable[n], p, l);
  printf("\n");
  exit ( n );
  }


/* EOF */
