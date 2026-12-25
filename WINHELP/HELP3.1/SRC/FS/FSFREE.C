/***************************************************************************\
*
*  FSFREE.C
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Program Description:
*
*     fsfree file-system
*
*   dump the free list of a file system.
*
*  Dependencies:
*
*****************************************************************************
*
*  Revision History: Created 10/19/89 by JohnSc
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
  QFSHR qfshr;
  FREE_HEADER free_header;
  FID   fid;
  LONG  lif;
  FM	fm;

  if ( cArg != 2 )
    {
    fprintf( stderr, "fsfree - dump the free list of an FS\n" );
    fprintf( stderr, "Usage: fsfree FS-name\n" );
    exit( 1 );
    }

  pchFS = ppchArg[1];

  fm = FmNewExistSzDir( pchFS, dirCurrent|dirPath );

  hfs = HfsOpenFm( fm, fFSOpenReadOnly );

  DisposeFm(fm);

  if ( hfs == hNil )
    {
    switch ( RcGetFSError() )
      {
      case rcOutOfMemory:
        fprintf( stderr, "fsfree: out of memory.\n" );
        break;
      case rcInvalid:
        fprintf( stderr, "fsfree: invalid FS `%s'.\n", pchFS );
        break;
      case rcNoExists:
        fprintf( stderr, "fsfree: `%s' not found.\n", pchFS );
        break;
      case rcFailure:
        fprintf( stderr, "fsfree: Can't open FS `%s'.\n", pchFS );
        break;
      case rcBadVersion:
        fprintf( stderr, "fsfree: Bad FS version.\n" );
        break;
      default:
        fprintf( stderr, "fsfree: Unknown error %d.\n", RcGetFSError() );
        break;
      }
    exit( 2 );
    }

  qfshr = QLockGh( hfs );

  if ( qfshr == qNil )
    {
    fprintf( stderr, "fsfree: error locking FS.\n" );
    exit( 3 );
    }

  printf( "File System \"%s\" free list\n", pchFS );
  printf( " offset    block size next block\n" );

  lif = qfshr->fsh.lifFirstFree;
  fid = qfshr->fid;

  while ( lif != lifNil )
    {
    if ( LSeekFid( fid, lif, wSeekSet ) != lif )
      {
      fprintf( stderr, "Error seeking.\n" );
      goto error_return;
      }
    if ( LcbReadFid( fid, &free_header, LSizeOf( FREE_HEADER ) ) != LSizeOf( FREE_HEADER ) )
      {
      fprintf( stderr, "Error reading\n" );
      goto error_return;
      }
    printf( " %9ld %9ld  %9ld\n",
            lif, free_header.lcbBlock, free_header.lifNext );
    lif = free_header.lifNext;
    }

  printf( "\n<End of free list>\n" );

  

  UnlockGh( hfs );
  rc = RcCloseHfs( hfs );

  if ( rc != rcSuccess )
    fprintf( stderr, "Error closing FS '%s'.\n", pchFS );


  error_return:
    ;
}

/* EOF */
