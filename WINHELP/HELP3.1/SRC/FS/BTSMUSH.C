/*****************************************************************************
*                                                                            *
*  BTSMUSH.C                                                                 *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  Usage: btsmush <fs> <btree> <new btree>                                   *
*   Smush an existing btree by using the fill routines.                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*   This program has assertions instead of error checking.                   *
*   Use it at your own risk.                                                 *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  JohnSc                                                    *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:  01/01/90                                        *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created 11/04/90 by JohnSc
*
*  01/02/90  JohnD  Sample revision history comment.
*  02/04/91  Maha   changed ints to INT
*
*****************************************************************************/

#define H_LLFILE
#define H_FS
#define H_BTREE
#define H_ASSERT
#define H_STR
#include <help.h>
#include <stdlib.h>

//_subsystem( );

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

INT cdecl main( INT, char ** );
//void _CDECL exit(INT);

INT cdecl
main( argc, argv )
INT  argc;
char **argv;
  {
  FM    fm;
  SZ    szBtreeOld, szBtreeNew;
  HBT   hbtOld, hbtNew;
  RC    rc;
  BTPOS btpos;
  char  rgchKey[ 100 ], rgchRec[ 100 ];
  INT   cbBlock = 0;

  BTREE_PARAMS  btp;


  if ( argc == 5 && argv[1][0] == '-' )
    {
    cbBlock = atoi( &argv[1][1] );
    ++argv; --argc;
    }

  if ( argc != 4 )
    {
    fprintf( stderr, "Usage: btsmush [-#] <fs> <old btree> <new btree>\n" );
    exit( 1 );
    }

  fm = FmNewExistSzDir( argv[1], dirCurrent|dirPath );

  AssertF( fm != fmNil );           // REVIEW: FINISH

  szBtreeOld = argv[2];
  szBtreeNew = argv[3];

  btp.hfs = HfsOpenFm( fm, fFSOpenReadWrite );
  AssertF( btp.hfs != hNil );           // REVIEW: FINISH

  hbtOld = HbtOpenBtreeSz( szBtreeOld, btp.hfs, fFSOpenReadOnly );
  AssertF( hbtOld != hNil );        // REVIEW: FINISH

  btp.bFlags  = fFSReadWrite;

  rc = RcGetBtreeInfo( hbtOld, btp.rgchFormat, qNil, &btp.cbBlock );
  AssertF( rc == rcSuccess );       // REVIEW: FINISH

  if ( cbBlock ) btp.cbBlock = cbBlock;

  hbtNew = HbtInitFill( szBtreeNew, &btp );
  AssertF( hbtNew != hNil );        // REVIEW: FINISH

  for ( rc = RcFirstHbt( hbtOld, (KEY)qNil, qNil, &btpos );
        rc == rcSuccess;
        rc = RcNextPos( hbtOld, &btpos, &btpos ) )
    {
    rc = RcLookupByPos( hbtOld, &btpos, (KEY)rgchKey, rgchRec );
    AssertF( rc == rcSuccess );     // REVIEW: FINISH

    rc = RcFillHbt( hbtNew, (KEY)rgchKey, rgchRec );
    AssertF( rc == rcSuccess );     // REVIEW: FINISH
    }

  rc = RcCloseBtreeHbt( hbtOld );
  AssertF( rc == rcSuccess );       // REVIEW: FINISH

  rc = RcFiniFillHbt( hbtNew );
  AssertF( rc == rcSuccess );       // REVIEW: FINISH

  rc = RcCloseBtreeHbt( hbtNew );
  AssertF( rc == rcSuccess );       // REVIEW: FINISH

  rc = RcCloseHfs( btp.hfs );
  AssertF( rc == rcSuccess );       // REVIEW: FINISH

  DisposeFm( fm );
  return 0;
  }

/* EOF */
