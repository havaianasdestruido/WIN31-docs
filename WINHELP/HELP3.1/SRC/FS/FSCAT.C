/***************************************************************************\
*
*  FSCAT.C
*
*  Copyright (C) Microsoft Corporation 1989.
*  All Rights reserved.
*
*****************************************************************************
*
*  Program Description:
*
*     fscat file-system fs-file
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

/* file modes from fcntl.h */

#define O_TEXT      0x4000  /* file mode is text (translated) */
#define O_BINARY    0x8000  /* file mode is binary (untranslated) */

void cdecl exit( INT );
INT cdecl setmode( INT, INT );
void cdecl main( INT, PCH * );



void cdecl
main( cArg, ppchArg )
INT cArg;
PCH *ppchArg;
{
  PCH   pchFS;
  PCH   pchFile;
  RC    rc;
  HFS   hfs;
  GH    gh;
  QV    qv;
  LONG  lcb;
  HF    hf;
  FM	fm;

  if ( cArg < 2 )
    {
    fprintf( stderr, "Usage: fscat FS-name {fs-file}\n" );
    exit( 1 );
    }

  pchFS = ppchArg[1];

  fm = FmNewExistSzDir(pchFS, dirCurrent|dirPath);
  hfs = HfsOpenFm(fm, fFSOpenReadOnly );
  DisposeFm(fm);

  if ( hfs == hNil )
    {
    fprintf( stderr, "fscat: invalid or missing FS '%s'.\n", pchFS );
    exit( 2 );
    }

  gh = GhAlloc( 0, 0x8000L );
  qv = QLockGh( gh );

  setmode( fileno( stdout ), O_BINARY );

  for ( pchFile = *( ppchArg += 2 ), cArg -= 2;
        cArg > 0;
        pchFile = *++ppchArg, cArg-- )
    {
    hf = HfOpenHfs( hfs, ( pchFile ), fFSOpenReadOnly );

    if ( hf == hNil )
      {
      fprintf( stderr, "fscat: couldn't open FS file '%s'.\n", pchFile );
      }
    else
      {
      do
        {
        if ( ( lcb = LcbReadHf( hf, qv, (LONG)0x8000 ) ) == (LONG)-1 )
          {
          fprintf( stderr, "fscat: error during FS file read.\n" );
          break;
          }
        if ( LcbWriteFid( (FID)fileno( stdout ), qv, lcb ) != lcb )
          {
          fprintf( stderr, "fscat: error during file write.\n" );
          break;
          }
        }
      while ( lcb == (LONG)0x8000 );

      if ( ( rc = RcCloseHf( hf ) ) != rcSuccess )
        fprintf( stderr, "Error closing FS file '%s'.\n", pchFile );
      }
    }


  UnlockGh( gh );
  FreeGh( gh );

  rc = RcCloseHfs( hfs );

  setmode( fileno( stdout ), O_TEXT );

  if ( rc != rcSuccess )
    fprintf( stderr, "Error closing FS '%s'.\n", pchFS );
}

/* EOF */
