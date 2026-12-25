#define H_BTREE
#define H_STR
#include <help.h>

char *rgszKeywords[] =
  {
  #include "kw.inc"
  };

long rgl[] =
  {
  #include "num.inc"
  };

#define ELEMENTS( array ) ( sizeof( array ) / sizeof( array[0] ) )

void CDECL exit( INT );
void CDECL main( INT, char ** );
void build( INT, INT );
void dump( void );
void reversedump( void );
INT CDECL atoi( char * );

void CDECL
main( argc, argv )
INT argc;
char **argv;
{

  if ( argc < 2 )
    {
    printf( "Usage: bb number\n" );
    printf( "  1 - create foo.fs\n" );
    printf( "  2 - dump foo.fs btree in order\n" );
    printf( "  3 - dump foo.fs btree in reverse order\n" );
    exit( 0 );
    }

  if ( !WCmpSz( "1", argv[1] ) )
    build( atoi( argv[2] ), atoi( argv[3] ) );
  else if ( !WCmpSz( "2", argv[1] ) )
    dump();
  else if ( !WCmpSz( "3", argv[1] ) )
    reversedump();
  else
    {
    printf( "Usage: bb number\n" );
    printf( "  1 - create foo.fs\n" );
    printf( "  2 - dump foo.fs btree in order\n" );
    exit( 0 );
    }
}


void
build( cbBlock, cKeys )
INT cbBlock;
INT cKeys;
{
  HFS hfs;
  HBT hbt;
  RC  rc;
  BTREE_PARAMS btp;
  INT c;
  FM fm = FmNewSzDir( "foo.fs", dirCurrent);

  hfs = HfsCreateFileSysFm( fm, qNil );

  DisposeFm(fm);

  if ( hfs == hNil )
    {
    fprintf( stderr, "Can't create FS 'foo.fs'.\n" );
    exit( 0 );
    }


  btp.hfs = hfs;
  btp.cbBlock = cbBlock ? cbBlock : 128;
  fprintf( stderr, "Btree block size %d.\n", btp.cbBlock );
  btp.bFlags = fFSReadWrite;
//  SzCopy( btp.rgchFormat, "z24" );
  SzCopy( btp.rgchFormat, "Lz" );

  hbt = HbtCreateBtreeSz( ( "btree" ), &btp );

  if ( hbt == hNil )
    {
    fprintf( stderr, "Can't create btree 'btree'.\n" );
    exit( 0 );
    }


  if ( cKeys == 0 ) cKeys = ELEMENTS( rgszKeywords );

//  for ( c = 0; c < ELEMENTS( rgszKeywords ); c++ )

  for ( c = 0; c < cKeys; c++ )
    {
//    rc = RcInsertHbt( hbt, (KEY)&c, rgszKeywords[c] );
//    rc = RcInsertHbt( hbt, (KEY)rgszKeywords[c], rgi );
    rc = RcInsertHbt( hbt, (KEY)&rgl[c], rgszKeywords[c] );

    if ( rc != rcSuccess )
      {
      fprintf( stderr, "Fuck!  Error %d inserting record '%s'.\n",
               rc, rgszKeywords[c] );
      exit( 0 );
      break;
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



void
dump()
{
  HFS hfs;
  HBT hbt;
  RC  rc;
  BTPOS btpos;
  CHAR rgch[256];
  CHAR rgchRec[256];
  struct
    {
    INT i;
    long l;
    }il;

  FM fm = FmNewSzDir("foo.fs", dirCurrent);

  hfs = HfsOpenFm( fm, fFSOpenReadWrite );

  DisposeFm(fm);

  if ( hfs == hNil )
    {
    fprintf( stderr, "Can't open FS 'foo.fs'.\n" );
    exit( 0 );
    }


  hbt = HbtOpenBtreeSz( ( "btree" ), hfs, fFSOpenReadWrite );

  if ( hbt == hNil )
    {
    fprintf( stderr, "Can't open btree 'btree'.\n" );
    exit( 0 );
    }


  rc = RcFirstHbt( hbt, (KEY)rgch, qNil, &btpos );

  while ( rc == rcSuccess )
    {
    RcFreeCacheHbt( hbt );
    rc = RcLookupByKey( hbt, (KEY)rgch, &btpos, rgchRec );

    if ( rc != rcSuccess )
      {
      printf( "error looking up key '%s' pos {%d,%d,%d}.\n",
              rgch, btpos.bk, btpos.iKey, btpos.cKey );
      break;
      }

//    printf( "%-30s '%s'\n", rgch, rgchRec );
//    printf( "%X %X %X '%s'\n", *(INT *)rgchRec, *(INT *)(rgchRec + 2), *(INT *)(rgchRec + 4), rgch );
    printf( "%8lX '%s'\n", *(LONG *)rgch, rgchRec );

    rc = RcNextPos( hbt, &btpos, &btpos );
    if ( rc != rcSuccess )
      {
      printf( "RcNextPos -> %d.\n", rc );
      break;
      }
    rc = RcLookupByPos( hbt, &btpos, (KEY)rgch, qNil );
    }

  printf( "rc -> %d.\n", rc );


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


void
reversedump()
{
  HFS   hfs;
  HBT   hbt;
  RC    rc;
  CHAR  rgch[256];
  CHAR  rgchRec[246];
  BTPOS btpos;
  INT   i;
//  struct
//    {
//    INT   i;
//    long  l;
//    }il;

  FM fm = FmNewSzDir("foo.fs", dirCurrent);

  hfs = HfsOpenFm( fm, fFSOpenReadWrite );

  DisposeFm(fm);

  if ( hfs == hNil )
    {
    fprintf( stderr, "Can't open FS 'foo.fs'.\n" );
    exit( 0 );
    }


  hbt = HbtOpenBtreeSz( ( "btree" ), hfs, fFSOpenReadWrite );

  if ( hbt == hNil )
    {
    fprintf( stderr, "Can't open btree 'btree'.\n" );
    exit( 0 );
    }

  SzCopy( rgch, "zzzzzzzzzz" );

  while ( 1 )
    {
    rc = RcLookupByKey( hbt, (KEY)rgch, &btpos, rgchRec );
    if ( rc != rcSuccess )
      {
//      printf( "lookup by key '%s' returned %d.\n", rgch, rc );
      printf( "lookup by key '%lx' returned %d.\n", *(LONG *)rgch, rc );
      break;
      }

//    printf( "%X %X %X '%s'\n", *(INT *)rgchRec, *(INT *)(rgchRec + 2), *(INT *)(rgchRec + 4), rgch );
    printf( "%8lX '%s'\n", *(LONG *)rgch, rgchRec );
    
    rc = RcOffsetPos( hbt, &btpos, -1, &i, &btpos );
    if ( rc != rcSuccess )
      {
      printf( "RcNextPos -> %d; I = %d; pos = {%d, %d, %d}.\n",
              rc, i, btpos.bk, btpos.iKey, btpos.cKey );
      break;
      }

    rc = RcLookupByPos( hbt, &btpos, (KEY)rgch, qNil );
    if ( rc != rcSuccess )
      {
      printf( "error looking up by pos {%d,%d,%d}.\n",
              btpos.bk, btpos.iKey, btpos.cKey );
      break;
      }
    
    RcFreeCacheHbt( hbt );
    }


  printf( "rc -> %d.\n", rc );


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
