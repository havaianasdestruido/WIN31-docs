/* test of btree smag */

#define H_BTREE
#define H_LLFILE
#include  <help.h>

#include  <stdio.h>
#include  <stdlib.h>
#include  <memory.h>
#include  <string.h>

#define wSize 128


char  rgch[ wSize ];

void main( void );


void main()
{
  char          ch;
  RC            rc;
  HBT           hbt;  /* more than one? */
  BTREE_PARAMS  btp;
  char          rgchName[ 64 ];
  BONEHEAD      bh;
  BOOL          fDone = fFalse;
  FS_PARAMS     fsp;
  BYTE          bFlags;


  printf( "BTEST - Btree Test Harness.  Btree version %d.\n", bBtreeVersion );


  fsp.wFudge  = 0;
  fsp.cbBlock = 1024;

  fm = FmNewSzDir("test.fs", dirCurrent);
  btp.hfs = HfsOpenFm( fm );

  if ( btp.hfs == hNil )
    {
    btp.hfs = HfsCreateFileSysFm( fm, &fsp );

    if ( btp.hfs == hNil )
      {
      printf( "Can't create a test file system.\n" );
      exit( 1 );
      }
    }

  while ( !fDone )
    {
    printf( "command> " );
    ch = *fgets( rgch, wSize, stdin );

    switch ( ch )
      {
      default:
      case  '?':
        {
        printf( "COMMANDS:\n\n" );
        printf( "\tC - create a btree\n" );
        printf( "\tD - Destroy a btree\n" );
        printf( "\to - open a btree\n" );
        printf( "\tc - close a btree\n" );
        printf( "\ti - insert a record into a btree\n" );
        printf( "\td - delete a record from a btree\n" );
        printf( "\tu - update a record in a btree\n" );
        printf( "\tl - look up a btree key\n" );
        printf( "\tq - quit this program\n" );
        printf( "\n" );
        break;
        }

      case 'C': /* create a btree */
        {
        printf( "Create a btree.\n" );
        
        printf( "\tbtree name: " );
        gets( rgchName );

        printf( "\tblock size: " );
        fgets( rgch, wSize, stdin );
        btp.cbBlock = atoi( rgch );
        
        memset( rgch, '\0', wMaxFormat + 1 );
        printf( "\tformat string: " );
        gets( rgch );
        memcpy( btp.rgchFormat, rgch, wMaxFormat + 1 );

        printf( "\treadonly?: " );
        fgets( rgch, wSize, stdin );
        if ( *rgch == 'y' )
          {
          btp.bFlags = fFSReadOnly;
          }
        else
          {
          btp.bFlags = 0;
          }

        hbt = HbtCreateBtreeQch( rgchName, &btp );
        printf( "Create %sed.\n", hbt == hNil ? "fail" : "succeed");
        break;
        }


      case 'D': /* destroy a btree */
        {
        printf( "Destroy btree.  Name: " );
        gets( rgchName );

        rc = RcDestroyBtreeQch( rgchName, btp.hfs );

        printf( "Destroy of btree `%s' %sed.\n", rgchName,
                rc == rcSuccess ? "succeed" : "fail" );
        break;
        }


      case 'o': /* open a btree */
        {
        printf( "open btree.\n Btree name: " );
        gets( rgchName );

        printf( "readonly? " );
        gets( rgch );
        bFlags = (BYTE)( *rgch == 'y' ? fFSOpenReadOnly : 0 );

        hbt = HbtOpenBtreeQch( rgchName, btp.hfs, bFlags );

        printf( "Open of btree `%s' %sed.\n",
                rgchName,
                hbt != hNil ? "succeed" : "fail" );
        break;
        }


      case 'c': /* close a btree */
        {
        printf( "Close Btree returned %d.\n", RcCloseBtreeHbt( hbt ) );
        break;
        }


      case 'i': /* insert a key */
        {
        printf( "insert a record.\nKey: " );
        memset( rgch, '\0', wKeySize );
        gets( rgch );
        memcpy( bh.rgchKey, rgch, wKeySize );

        printf( "lifBlock: " );
        bh.bhrec.lifBlock = atol( gets( rgch ) );

        rc = RcInsertHbt( hbt, bh.rgchKey, &bh.bhrec );
        printf( "insert of key `%s' returned %d.\n", bh.rgchKey, rc );

        break;
        }


      case 'u': /* update a record for a key */
        {
        printf( "update a record.\nKey: " );
        memset( rgch, '\0', wKeySize );
        gets( rgch );
        memcpy( bh.rgchKey, rgch, wKeySize );

        printf( "lifBlock: " );
        bh.bhrec.lifBlock = atol( gets( rgch ) );

        rc = RcUpdateHbt( hbt, bh.rgchKey, &bh.bhrec );
        printf( "update of key `%s' returned %d.\n", bh.rgchKey, rc );

        break;
        }


      case 'd': /* delete a key */
        {
        printf( "delete a record.\nKey: " );
        gets( rgch );

        printf( "delete of key `%s' returned %d.\n",
                rgch,
                RcDeleteHbt( hbt, rgch ) );
        break;
        }


      case 'l': /* look up a key */
        {
        printf( "Look up a key\nKey: " );
        gets( rgch );

        rc = RcLookupKeyHbt( hbt, rgch, &bh.bhrec );

        printf( "Lookup of key `%s' returned %d.\n", rgch, rc );
        if ( rc == rcSuccess )
          {
          printf( "lifBlock: %ld.\n", bh.bhrec.lifBlock );
          }

        break;
        }


      case 's': /* dump a btree */
        {

        break;
        }


      case 'x': /* exit the program */
      case 'X':
      case 'Q':
      case 'q':
        {
        fDone = fTrue;
        printf( "Bye.\n" );
        break;
        }
      }
    }

  if ( ( rc = RcCloseHfs( btp.hfs ) ) != rcSuccess )
    {
    printf( "Error %d closing test file system.\n" );
    }

  DisposeFm(fm);
}

/* EOF */
