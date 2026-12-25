/***************************************************************************\
*
*  FSLS.C
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Program Description:
*
*     fsls file-system
*
*   List the files in a file system.
*
*  Dependencies:
*
*****************************************************************************
*
*  Revision History: Created 05/31/89 by JohnSc
*  02/04/91  Maha   changed ints to INT
*
*
*****************************************************************************
*
*  Known Bugs: None
*
\***************************************************************************/

#define H_LLFILE
#define H_FS
#define H_BTREE
#define H_MEM
#include  <help.h>
#include  "fspriv.h"


void CDECL exit( INT );

VOID CDECL main( INT, PCH * );



VOID CDECL
main( cArg, ppchArg )
INT cArg;
PCH *ppchArg;
{
  PCH   pchFS;
  RC    rc;
  HFS   hfs;
  HF    hf;
  CHAR  rgch[ 257 ];
  QFSHR qfshr;
  QRWFO qrwfo;
  BTPOS btpos;
  FH fh;
  FM fm;


  if ( cArg != 2 )
    {
    fprintf( stderr, "Usage: fsls FS-name\n" );
    exit( 1 );
    }

  pchFS = ppchArg[1];

  fm = FmNewExistSzDir( pchFS, dirCurrent );
  hfs = HfsOpenFm( fm, fFSOpenReadOnly );
  DisposeFm(fm);

  if ( hfs == hNil )
    {
    switch ( RcGetFSError() )
      {
      case rcOutOfMemory:
        fprintf( stderr, "fsls: out of memory.\n" );
        break;
      case rcInvalid:
        fprintf( stderr, "fsls: invalid FS `%s'.\n", pchFS );
        break;
      case rcNoExists:
        fprintf( stderr, "fsls: `%s' not found.\n", pchFS );
        break;
      case rcFailure:
        fprintf( stderr, "fsls: Can't open FS `%s'.\n", pchFS );
        break;
      case  rcBadVersion:
        fprintf( stderr, "fsls: Bad FS version.\n" );
        break;
      default:
        fprintf( stderr, "fsls: Error %d.\n", RcGetFSError() );
        break;
      }
    exit( 2 );
    }

  qfshr = QLockGh( hfs );

  if ( qfshr == qNil )
    {
    fprintf( stderr, "fsls: error locking FS.\n" );
    exit( 3 );
    }

  printf( "File System \"%s\"\n", pchFS );
  printf( "    offset block size  file size filename\n" );

  rc = RcFirstHbt( qfshr->hbt, (KEY)rgch, qNil, &btpos );

  if ( rc != rcSuccess )
    {
    printf( "no files\n" );
    exit( 0 );
    }

  while ( rc == rcSuccess )
    {
    hf = HfOpenHfs( hfs, ( rgch ), fFSOpenReadOnly );

    if ( hf == hNil )
      {
      fprintf( stderr, "fsls: couldn't open file '%s'.\n", rgch );
      exit( 4 );
      }

    qrwfo = QLockGh( hf );

    if ( LSeekFid( qfshr->fid, qrwfo->lifBase, wSeekSet ) != qrwfo->lifBase
          ||
         LcbReadFid( qfshr->fid, &fh, (LONG)sizeof( FH ) )  != (LONG)sizeof( FH )
          ||
         fh.lcbFile != qrwfo->lcbFile )
      {
      fprintf( stderr, "Error reading header of file `%s'.\n",
               qrwfo->rgchKey );
      exit( 5 );
      }

    printf( "%10ld %10ld %10ld %s\n",
            qrwfo->lifBase, fh.lcbBlock, qrwfo->lcbFile, qrwfo->rgchKey );

    UnlockGh( hf );
    rc = RcCloseHf( hf );
    if ( rc != rcSuccess )
      {
      fprintf( stderr, "error closing file '%s'.\n", rgch );
      exit( 5 );
      }

    rc = RcNextPos( qfshr->hbt, &btpos, &btpos );
    if ( rc != rcSuccess ) break;

    rc = RcLookupByPos( qfshr->hbt, &btpos, (KEY)rgch, qNil );
    }
  


  UnlockGh( hfs );
  rc = RcCloseHfs( hfs );

  if ( rc != rcSuccess )
    fprintf( stderr, "Error closing FS '%s'.\n", pchFS );
}

/* EOF */
