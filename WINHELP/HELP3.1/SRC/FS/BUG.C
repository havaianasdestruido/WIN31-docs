/*

  bug.c - test program for btree and fs.

  builds a btree of specified #keys, blocksize, keytype, record type
  in hopes of isolating the Bug From Hell.

*/

#define H_BTREE

#include <help.h>


#define ELEMENTS( array ) (sizeof(array)/sizeof(array[0]))
#define STRING_T  0
#define LONG_T    1

char *rgsz[] =
  {
#include "strings.inc"
  };

#ifdef NUM_ARRAY
long rgl[]=
  {
  #include "num.inc"
  };
#else
long rgl[ ELEMENTS( rgsz ) ];
#endif

INT debug = 1;


void cdecl main( INT, char ** );
void pascal shuffle( INT );
INT cdecl rand( void );
void cdecl srand( INT );
INT cdecl atoi( char * );
void cdecl exit( INT );

/*
  Shuffle the long and sz arrays.  Note that they're shuffled identically
  so the same string will always correspond to the same long.  This may
  want to be changed some day.
*/
void pascal
shuffle( c )
INT c;
{
  INT r;
  char *szT;
  long lT;

  while ( c > 0 )
    {
    r = rand() % c;
    c--;

    lT      = rgl[c];
    rgl[c]  = rgl[r];
    rgl[r]  = lT;

    szT     = rgsz[c];
    rgsz[c] = rgsz[r];
    rgsz[r] = szT;
    }
}



void cdecl
main( argc, argv )
INT argc;
char **argv;
{
  INT cbBlock, cKeys, wSeed, i;
  HFS hfs;
  HBT hbt;
  RC  rc;
  BTREE_PARAMS btp;
  INT c;
  KEY key;
  QB  qRec;
  char *rgchFormat;
  BOOL fStringKey, fStringRec;
  FM fm;


  if ( argc != 5 )
    {
    fprintf( stderr,
             "usage: bug <blocksize> <#keys> <random seed> <fmt string>\n" );
    exit( 0 );
    }

  cbBlock = atoi( argv[1] );
  if (cbBlock == 0 ) cbBlock = 128;
  cKeys = atoi( argv[2] );
  if ( cKeys <= 0 || cKeys > ELEMENTS( rgsz ) )
    cKeys = ELEMENTS( rgsz );
  wSeed = atoi( argv[3] );
  rgchFormat = argv[4];

  fStringKey = ( rgchFormat[0] == KT_SZ || rgchFormat[0] == KT_SZI );
  fStringRec = ( rgchFormat[1] == FMT_SZ || rgchFormat[2] != '\0' );

  fprintf( stderr,
           "cbBlock = %d; cKeys = %d; wSeed = %d; fmt string = '%s'.\n",
           cbBlock, cKeys, wSeed, rgchFormat );

#ifndef NUM_ARRAY
  for ( i = 0; i < ELEMENTS( rgl ); i++ )
    {
    rgl[i] = i;
    }
#endif

  if ( wSeed != -1 )
    {
    srand( wSeed );
    shuffle( cKeys );
    }

  if ( debug )
    {
    for ( i = 0; i < cKeys; i++ )
      {
      printf( "\"%s\",\n", rgsz[i] );
      }
    for ( i = 0; i < cKeys; i++ )
      {
      printf( "%ld,\n", rgl[i] );
      }
    }



  /* build the fs and btree */

  fm = FmNewSzDir("foo.fs", dirCurrent);
  hfs = HfsCreateFileSysFm( fm, qNil );
  DisposeFm(fm);

  if ( hfs == hNil )
    {
    fprintf( stderr, "Can't create FS 'foo.fs'.\n" );
    exit( 0 );
    }


  btp.hfs = hfs;
  btp.cbBlock = cbBlock;
  btp.bFlags = fFSReadWrite;

  if ( CbLenSz( rgchFormat ) > 16 ) rgchFormat[16] = '\0';

  SzCopy( btp.rgchFormat, rgchFormat );

  hbt = HbtCreateBtreeSz( ( "btree" ), &btp );

  if ( hbt == hNil )
    {
    fprintf( stderr, "Can't create btree 'btree'.\n" );
    exit( 0 );
    }


  for ( c = 0; c < cKeys; c++ )
    {
    key = (KEY)( fStringKey ? (QB)(rgsz[c]) : (QB)&(rgl[c]) );
    qRec = fStringRec ? (QB)(rgsz[c]) : (QB)&(rgl[c]);

    rc = RcInsertHbt( hbt, key, qRec );

    if ( rc != rcSuccess )
      {
      fprintf( stderr, "error %d inserting number %d; '%s', %ld.\n",
              rc, c, rgsz[c], rgl[c] );
      }
    }

  rc = RcCloseBtreeHbt( hbt );

  if ( rc != rcSuccess )
    {
    fprintf( stderr, "Error %d closing btree.\n", rc );
    }


  rc = RcCloseHfs( hfs );

  if ( rc != rcSuccess )
    {
    fprintf( stderr, "Error %d closing FS.\n", rc );
    }
}


/* EOF */
