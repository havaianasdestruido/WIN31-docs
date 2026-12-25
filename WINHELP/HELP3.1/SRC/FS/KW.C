/*****************************************************************************
*                                                                            *
*  KW.C                                                                      *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1991.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  Produce a keyword report from a help file.                                *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*  Error messages could be lots better.                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  JohnSc                                                    *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:  --/--/--                                        *
*                                                                            *
*****************************************************************************/

#define H_FS
#define H_MEM
#define H_LLFILE
#define H_BTREE
#define H_ASSERT
#define H_STR
#include <help.h>
#include "fspriv.h"



/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/
void  _CDECL  exit(INT);
int  cdecl   main( INT, char ** );
void PASCAL   KeywordReport( FM );


int cdecl
main( argc, argv )
INT argc;
char **argv;
  {
  FM    fmFs;

  if ( argc != 2 )
    {
    fprintf( stderr, "Produces a keyword report for a help file\n\n" );
    fprintf( stderr, "Usage: kw [helpfilename]\n\n" );
    fprintf( stderr, "One line is produced for each occurrance of\n" );
    fprintf( stderr, "a keyword in a topic.  The format is:\n" );
    fprintf( stderr, "  topicid, topic title, keyword, keyword table\n\n" );
    fprintf( stderr, "The fields are tab separated.\n\n" );
    exit( 1 );
    }

  fmFs = FmNewExistSzDir( argv[1], dirCurrent|dirPath );
  if ( fmFs == fmNil )
    {
    switch ( RcGetIOError() )
      {
      case rcNoExists:
        fprintf( stderr, "kw: file %s not found.\n", argv[1] );
        break;
      default:
        fprintf( stderr, "kw: fm error %d.\n", RcGetIOError() );
        break;
      }
    exit( 1 );
    }

  KeywordReport( fmFs );
  DisposeFm( fmFs);
  return 0;
  }


void PASCAL
KeywordReport( FM fmFs )
  {
  INT   cb;
  LH    lh;
  SZ    szFs;

  QFSHR qfshr;
  HFS   hfs;
  RC    rc;
  char  rgch[ 512 ];
  char  rgchTitle[ 512 ];
  struct
    {
    int  cpa;
    long ib;
    } xx;

  BTPOS btposDir, btpos;
  char  chTable;
  HBT   hbtKW, hbtTTL;
  HF    hf;
  LONG  pa;


  lh = LhAlloc( 0, cb = CbPartsFm( fmFs, partAll ) );
  if ( lh == hNil )
    {
    fprintf( stderr, "kw: out of memory\n" );
    exit( 1 );
    }

  szFs = PLockLh( lh );

  if ( ( hfs = HfsOpenFm( fmFs, fFSOpenReadOnly ) ) == hNil )
    {
    (void)SzPartsFm(fmFs, szFs, cb, partAll);

    switch ( RcGetFSError() )
      {
      case rcOutOfMemory:
        fprintf( stderr, "kw: out of memory.\n" );
        break;
      case rcInvalid:
        fprintf( stderr, "kw: invalid FS `%s'.\n", szFs );
        break;
      case rcNoExists:
        fprintf( stderr, "kw: `%s' not found.\n", szFs );
        break;
      case rcFailure:
        fprintf( stderr, "kw: can't open FS `%s'.\n", szFs );
        break;
      case rcNoPermission:
        fprintf( stderr, "kw: permission denied.\n" );
        break;
      default:
        fprintf( stderr, "kw: Unknown error %d.\n", RcGetFSError() );
        break;
      }
    exit( 1 );
    }


  hbtTTL = HbtOpenBtreeSz( "|TTLBTREE", hfs, fFSOpenReadOnly );

  if ( !hbtTTL )
    {
    fprintf( stderr, "kw: error %d opening title btree.\n", RcGetBtreeError() );
    exit( 1 );
    }

  qfshr = QLockGh( hfs );

  rc = RcFirstHbt( qfshr->hbt, (KEY)rgch, qNil, &btposDir );

  while ( rc == rcSuccess )
    {
    if ( rgch[0] == '|' && rgch[1] && !WCmpSz( rgch + 2, "WBTREE" ) )
      {
      chTable = rgch[1];
      hbtKW = HbtOpenBtreeSz( rgch, hfs, fFSOpenReadOnly );
      if ( !hbtKW )
        {
        fprintf( stderr, "kw: error %d opening %s.\n", RcGetBtreeError(), rgch );
        exit( 1 );
        }

      SzCopy( rgch + 3, "DATA" );
      hf = HfOpenHfs( hfs, rgch, fFSOpenReadOnly );
      if ( hf == hNil )
        {
        fprintf( stderr, "kw: error %d opening %s.\n", RcGetFSError(), rgch );
        exit( 1 );
        }

      for ( rc = RcFirstHbt( hbtKW, (KEY)0, qNil, &btpos );
            rc == rcSuccess;
            rc = RcNextPos( hbtKW, &btpos, &btpos ) )
        {
        rc = RcLookupByPos( hbtKW, &btpos, (KEY)rgch, &xx );
        if ( rc != rcSuccess )
          {
          fprintf( stderr, "kw: error %d in RcLookupByPos().\n", rc );
          exit( 1 );
          }

        LSeekHf( hf, xx.ib, wFSSeekSet );
        while ( xx.cpa-- > 0 )
          {
          LcbReadHf( hf, &pa, sizeof( LONG ) );

          RcLookupByKey( hbtTTL, (KEY)&pa, qNil, rgchTitle );
          printf( "0x%08lx\t%s\t%s\t%c\n", pa, rgchTitle, rgch, chTable );
          }
        }
      rc = RcCloseBtreeHbt( hbtKW );
      if ( rc != rcSuccess )
        break;
      rc = RcCloseHf( hf );
      if ( rc != rcSuccess )
        break;
      }
    rc = RcNextPos( qfshr->hbt, &btposDir, &btposDir );
    if ( rc != rcSuccess ) break;

    rc = RcLookupByPos( qfshr->hbt, &btposDir, (KEY)rgch, qNil );
    }

  RcCloseBtreeHbt( hbtTTL );
  RcCloseHfs( hfs );
  }

/* EOF */
