/***************************************************************************\
*
*  FSPUT.C
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Program Description:
*
*     fsput file-system dos-file [fs-file]
*
*   Insert a dos file into a FS.  Create the FS if necessary.
*
*  Dependencies:
*
*****************************************************************************
*
*  Revision History: Created 04/07/89 by JohnSc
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
  PCH   pchDosFile;
  PCH   pchFsFile;
  RC    rc;
  HFS   hfs;
  FID   fid;
  GH    gh;
  QV    qv;
  LONG  lcb;
  HF	hf;
  FM	fm;


  if ( cArg < 3 || cArg > 4 )
    {
    fprintf( stderr, "Usage: fsput FS-name DOS-file [fs-file]\n" );
    exit( 1 );
    }

  pchFS       = ppchArg[1];
  pchDosFile  = ppchArg[2];
  pchFsFile   = cArg == 4 ? ppchArg[3] : ppchArg[2];


  fm = FmNewExistSzDir ( pchFS, dirCurrent|dirPath );
  hfs = HfsOpenFm( fm, fFSOpenReadWrite );
  DisposeFm(fm);

  if ( hfs == hNil )
    {
    fm = FmNewSzDir( pchFS, dirCurrent );
    hfs = HfsCreateFileSysFm(fm, qNil );
    DisposeFm(fm);

    if ( hfs == hNil )
      {
      fprintf( stderr, "fsput: couldn't open FS '%s'.\n", pchFS );
      exit( 7 );
      }
    else
      {
      printf( "fsput: creating FS '%s'.\n", pchFS );
      }
    }

  fm = FmNewSzDir( pchDosFile, dirCurrent );
  fid = FidOpenFm( fm, wRead );
  DisposeFm(fm);

  if ( fid == fidNil )
    {
    printf( "Can't open DOS file %s.\n", pchDosFile );
    goto close_fs;
    }

  hf = HfCreateFileHfs( hfs, ( pchFsFile ), 0 );

  if ( hf == hNil )
    {
    printf( "Can't create FS file '%s'.\n", pchFsFile );
    goto close_fs;
    }

  printf( "Turning DOS file %s into FS file %s in FS %s.\n",
          pchDosFile, pchFsFile, pchFS );

  gh = GhAlloc( 0, 0x8000L );
  qv = QLockGh( gh );

  do
    {
    if ( ( lcb = LcbReadFid( fid, qv, (LONG)0x8000 ) ) == (LONG)-1 )
      {
      printf( "fsput: error reading DOS file.\n" );
      break;
      }
    if ( ( lcb = LcbWriteHf( hf, qv, lcb ) ) == (LONG)-1 )
      {
      printf( "fsput: error writing FS file.\n" );
      break;
      }
    }
  while ( lcb == (LONG)0x8000 );

  rc = RcCloseHf( hf );

  if ( rc != rcSuccess )
    fprintf( stderr, "fsput: error closing FS file '%s'.\n", pchDosFile );


  UnlockGh( gh );
  FreeGh( gh );

close_fs:
  RcCloseHfs( hfs );
}

/* EOF */
