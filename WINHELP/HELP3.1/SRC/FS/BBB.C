#define H_BTREE
#define H_ASSERT
#define H_LLFILE
#include <help.h>

void cdecl exit( INT );
void cdecl main( INT, char ** );
void cdecl
main( argc, argv )
INT argc;
char **argv;
{
  LONG l, cb;
  CHAR rgch[ 256 ], *pch;
  FID fidStrings;
  HBT hbt;
  BTREE_PARAMS btp;
  RC rc;
  BOOL  fDone = fFalse;

  FM fm = FmNewSzDir("test.fs", dirCurrent);

  btp.hfs = HfsCreateFileSysFm( fm, qNil );

  DisposeFm(fm);

  if ( btp.hfs == hNil )
    {
    fprintf( stderr, "Can't create FS 'test.fs'.\n" );
    exit( 0 );
    }

  btp.cbBlock = 2048;
  btp.bFlags = fFSReadWrite;
//  SzCopy( btp.rgchFormat, "Lz" );
  SzCopy( btp.rgchFormat, "i24" );

  hbt = HbtCreateBtreeSz( ( "keywords" ), &btp );

  if ( hbt == hNil )
    {
    fprintf( stderr, "Can't create btree 'btree'.\n" );
    exit( 0 );
    }

  fm = FmNewSzDir("strings", dirCurrent);
  fidStrings = FidOpenFm( fm, wRead );
//  fidLongs = FidOpenQfd( QfdFromSz( ( "ttlidx" ) ), wRead );
  DisposeFm(fm);

  if ( fidStrings == fidNil )
    {
    fprintf( stderr, "Can't open input file.\n" );
    }

  while ( !fDone )
    {
    pch = rgch;

    do
      {
      if ( LcbReadFid( fidStrings, pch, 1 ) != 1 )
        {
        fDone = fTrue;
        break;
        }
 
      if ( *pch == '\n' )
        *pch = '\0';
      } while ( *pch++ != '\0' );

    rc = RcInsertHbt( hbt, (KEY)rgch, rgch );
    if ( rc != rcSuccess )
      {
      fprintf( stderr, "Error %d inserting key '%s'.\n", rc, rgch );
      }
    }
  
  FCloseFid( fidStrings );
//  FCloseFid( fidLongs );

  rc = RcCloseBtreeHbt( hbt );

  if ( rc != rcSuccess )
    {
    fprintf( stderr, "Error %d closing btree.\n", rc );
    }

  rc = RcCloseHfs( btp.hfs );

  if ( rc != rcSuccess )
    {
    fprintf( stderr, "Error %d closing FS.\n", rc );
    }

}
