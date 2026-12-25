/* test of fs smag */

#define H_FS
#define H_MEM
#define H_ASSERT
#define H_LLFILE
#include  <help.h>

#include  <stdio.h>
#include  <stdlib.h>
#include  <memory.h>

/* #include "fspriv.h" */


#define wSize 1024


char  rgch[ wSize ];

void main( void );
void Dumpbuf( QCH, LONG );
void  Dump( QCH, LONG );



#if 1

void
Dumpbuf( rgch, lcb )
QCH   rgch;
LONG  lcb;
{
  QCH qch;


  for ( qch = rgch; qch < rgch + lcb; qch++ )
    putchar( *qch );
}

#else

void
Dumpbuf( rgch, lcb )
QCH   rgch;
LONG  lcb;
{
  LONG  ib;
  QCH   qch;
  CHAR  rgchT[ 20 ];


  rgchT[ 16 ] = '\0';

  for ( qch = rgch, ib = 0; ib < lcb; qch++, ib++ )
    {
    printf( "%02X ", *qch );
    rgchT[ ib % 16 ] = (*qch >= ' ' && *qch <= '~') ? *qch : '.';

    if ( ! ( ( ib + 1 ) % 8 ) ) printf( " " );
    if ( ! ( ( ib + 1 ) % 16 ) )
      {
      printf( "  %s\n", rgchT );
      }

    }

  if ( (ib +1) % 16 )
    {
    rgchT[ ib + 1 ] = '\0';

    while ( (ib + 1) % 16 )
      {
      printf( "  " );
      ib++;
      }

    printf( "%s\n", rgchT );
    }
}

#endif


void main()
{
  char  ch;
  RC    rc;
  HFS   hfs;
  HF    hf;
  char  rgchName[ 64 ];
  BOOL  fDone = fFalse;
  LONG  l;
  WORD  w;
  FS_PARAMS fsp;
  BOOL	fFSOpen = fFalse, fFileOpen = fFalse;
  FM	fm;


  printf( "FSTEST - File System Manager Test Harness.  FS Version %d.\n\n",
          bFileSysVersion );

  while ( !fDone )
    {
    printf( "command> " );
    ch = *fgets( rgch, wSize, stdin );

    switch ( ch )
      {
      case '?':
      default:
        {
        printf( "COMMANDS:\n\n" );
        printf( "\tC - Create file system\n" );
        printf( "\tD - Destroy file system\n" );
        printf( "\tO - Open file system\n" );
        printf( "\tL - cLose file system\n" );
        printf( "\n" );
        printf( "\tc - create a file\n" );
        printf( "\tu - unlink a file\n" );
        printf( "\to - open a file\n" );
        printf( "\tl - close a file\n" );
        printf( "\tr - read from a file\n" );
        printf( "\tw - write to a file\n" );
        printf( "\tt - tell file position\n" );
        printf( "\ts - seek to a file position\n" );
        printf( "\n" );
        printf( "\tq - quit this program\n\n" );
        break;
        }

      case 'C': /* create a fs */
        {
        if ( fFSOpen )
          {
          printf( "Note: a fs was already open.\n" );
          }
        fFSOpen = fTrue;

        printf( "Create a fs.\n" );
        
        printf( "\tfs name: " );
        gets( rgchName );

        fsp.wFudge = 0;
	fsp.cbBlock = 1024;

	fm = FmNewSzDir( rgchName, dirCurrent );
	hfs = HfsCreateFileSysFm( fm, &fsp );
	DisposeFm(fm);	// we can do this 'cause HfsCreate... makes a copy

        printf( "Create %sed.\n", hfs == hNil ? "fail" : "succeed");
        break;
        }


      case 'D': /* destroy a fs */
        {
        printf( "Destroy fs.  Name: " );
        gets( rgchName );

	fm = FmNewExistSzDir( rgchName, dirCurrent );
	rc = RcDestroyFileSysFm( fm );
	DisposeFm(fm);

        printf( "Destroy of fs `%s' %sed.\n", rgchName,
                rc == rcSuccess ? "succeed" : "fail" );
        break;
        }


      case 'O': /* open a fs */
        {
        if ( fFSOpen )
          {
          printf( "Note: a fs was already open.\n" );
          }
        fFSOpen = fTrue;

        printf( "open fs.\nfs name: " );
        gets( rgchName );

	fm = FmNewExistSzDir( rgchName, dirCurrent );
	hfs = HfsOpenFm( fm );
	DisposeFm(fm);

        printf( "Open of fs `%s' %sed.\n",
                rgchName,
                hfs != hNil ? "succeed" : "fail" );
        break;
        }


      case 'L': /* close a fs */
        {
        if ( !fFSOpen )
          {
          printf( "No fs was open:  ignoring.\n" );
          break;
          }

        fFSOpen = fFalse;
        printf( "Close Fs returned %d.\n", RcCloseHfs( hfs ) );
        break;
        }


      case 'c':
        {
        if ( !fFSOpen )
          {
          printf( "No fs was open:  ignoring.\n" );
          break;
          }

        if ( fFileOpen )
          {
          printf( "note: a file was open.\n" );
          }
        fFileOpen = fTrue;

        printf( "create a file.\nFile name: " );
        gets( rgch );

        hf = HfCreateFileHfs( hfs, rgch, 0 );
        printf( "create of file `%s' %sed.\n",
                rgch,
                hf == hNil ? "fail" : "succeed" );

        break;
        }


      case 'u':
        {
        printf( "unlink a file.\nfile name: " );
        gets( rgch );

        printf( "unlink of file `%s' returned %d.\n",
                rgch,
                RcUnlinkFileHfs( hfs, rgch ) );
        break;
        }

      case 'o':
        {
        if ( fFileOpen )
          {
          printf( "note: a file was open.\n" );
          }
        fFileOpen = fTrue;

        printf( "open a file.\nFile name: " );
        gets( rgch );
        printf( "open of file `%s' %sed.\n",
                rgch,
                ( hf = HfOpenHfs( hfs, rgch, 0 ) ) == hNil
                  ? "fail" : "succeed" );

        break;
        }

      case 'l':
        {
        if ( !fFileOpen )
          {
          printf( "No file was open:  ignoring.\n" );
          break;
          }

        fFileOpen = fFalse;
        printf( "close file returned %d.\n", RcCloseHf( hf ) );
        break;
        }

      case 'r':
        {
        if ( !fFileOpen )
          {
          printf( "No file was open:  ignoring.\n" );
          break;
          }

        printf( "read from a file.\n#bytes to read: " );
        gets( rgch );

        l = atol( rgch );

        memset( rgch, '\0', 1024 );

        printf( "read returned %ld.\n",
                l = LcbReadHf( hf, rgch, l ) );

        if ( l >= 0 )
          {
          printf( ">>>" );
          Dumpbuf( rgch, l );
          printf( "<<<\n" );
          }
        break;
        }

      case 'w':
        {
        if ( !fFileOpen )
          {
          printf( "No file was open:  ignoring.\n" );
          break;
          }

        printf( "write to a file.\n#bytes to write: " );
        gets( rgch );
        l = atol( rgch );

        printf( "enter data to write (all on one line):\n" );

        gets( rgch );

        printf( "write returned %ld\n", LcbWriteHf( hf, rgch, l ) );
        break;
        }

      case 't':
        {
        if ( !fFileOpen )
          {
          printf( "No file was open:  ignoring.\n" );
          break;
          }

        printf( "tell: current file pos is %ld.\n", LTellHf( hf ) );
        break;
        }

      case 's':
        {
        if ( !fFileOpen )
          {
          printf( "No file was open:  ignoring.\n" );
          break;
          }

        printf( "seek to a file position.\n" );
        printf( "seek offset: " );
        gets( rgch );
        l = atol( rgch );
        printf( "seek origin (0,1,2 for set, cur,end):" );
        gets( rgch );
        w = atoi( rgch );

        printf( "seek returned %ld\n",
                LSeekHf( hf, l, w ) );

        break;
        }

      case 'x': /* test stub */
      case 'X':
        {
        break;
        }

      case 'Q':
      case 'q': /* quit the program */
        {
        fDone = fTrue;
        printf( "Bye.\n" );
        break;
        }
      }
    }
}

/* EOF */
