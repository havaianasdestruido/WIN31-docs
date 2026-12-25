/***************************************************************************\
*
*  FSRM.C
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Program Description:
*
*     fsrm file-system {fs-file}
*
*   Cat a file from inside a FS.
*
*  Dependencies:
*
*****************************************************************************
*
*  Revision History: Created 07/04/89 by JohnSc
*  02/04/91  Maha   changed ints to INT
*
*
*****************************************************************************
*
*  Known Bugs: None
*
\***************************************************************************/

#define H_FS
#define H_MEM
#define H_LLFILE
#include  <help.h>


void CDECL exit( INT );

VOID CDECL main( INT, PCH * );



VOID CDECL
main( cArg, ppchArg )
INT cArg;
PCH *ppchArg;
{
  PCH   pchFS;
  PCH   pchFile;
  RC    rc;
  HFS	hfs;
  FM	fm;


  if ( cArg < 2 )
    {
    fprintf( stderr, "Usage: fsrm FS-name {fs-file}\n" );
    exit( 1 );
    }

  pchFS = ppchArg[1];

  fm = FmNewExistSzDir( pchFS, dirCurrent|dirPath );
  hfs = HfsOpenFm( fm, fFSOpenReadWrite );
  DisposeFm(fm);

  if ( hfs == hNil )
    {
    switch ( RcGetFSError() )
      {
      case rcOutOfMemory:
        fprintf( stderr, "fsrm: out of memory.\n" );
        break;
      case rcInvalid:
        fprintf( stderr, "fsrm: invalid FS '%s'.\n", pchFS );
        break;
      case rcNoExists:
        fprintf( stderr, "fsrm: '%s' not found.\n", pchFS );
        break;
      case rcFailure:
        fprintf( stderr, "fsrm: Bogus directory in FS '%s'.\n", pchFS );
        break;
      default:
        fprintf( stderr, "fsrm: Unknown error %d.\n", RcGetFSError() );
        break;
      }
    exit( 2 );
    }


  for ( pchFile = *( ppchArg += 2 ), cArg -= 2;
        cArg > 0;
        pchFile = *( ++ppchArg ), cArg-- )
    {
    if ( ( rc = RcUnlinkFileHfs( hfs, ( pchFile ) ) ) != rcSuccess )
      {
      fprintf( stderr, "fsrm: error %d unlinking FS file '%s'.\n",
               rc, pchFile );
      }
    }


  rc = RcCloseHfs( hfs );

  if ( rc != rcSuccess )
    fprintf( stderr, "fsrm: error %d closing FS '%s'.\n", rc, pchFS );

  }

/* EOF */
