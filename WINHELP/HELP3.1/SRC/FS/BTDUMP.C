/*****************************************************************************
*                                                                            *
*  BTDUMP.C                                                                  *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  Dump the contents of a btree.                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*  Error messages could be lots better.                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  JohnSc                                                    *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:  05/16/90                                        *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created 07/16/89 by JohnSc
*
*  11/08/90  JohnSc   Added comment header;
*                     added -q option (don't free cache after every op);
*                     use RcGetBtreeInfo() rather than #including btpriv.h;
*                     got rid of NSZs.
*
*****************************************************************************/

#define H_FS
#define H_MEM
#define H_LLFILE
#define H_BTREE
#define H_ASSERT
#define H_STR
#include <help.h>

_subsystem( btdump );

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

char rgchFormat[ 20 ];
BOOL fQuick = fFalse;

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/
void  _CDECL  exit(INT);

void  cdecl   main( INT, char ** );

void  PASCAL  dump( FM, SZ );
QCH   PASCAL  QchPrintKey( QCH );
QCH   PASCAL  QchPrintRec( QCH );


void CDECL
main( argc, argv )
INT argc;
char **argv;
{
  FM    fmFs;
  SZ    szBtree;

  if ( argc == 4 && !WCmpiSz( argv[1], "-q" ) )
    {
    fQuick = fTrue;
    ++argv; --argc;
    }

  if ( argc != 3 )
    {
    fprintf( stderr, "Usage: btdump [-q] <fs> <btree>\n" );
    exit( 1 );
    }

  fmFs = FmNewExistSzDir( argv[1], dirCurrent|dirPath );
  szBtree = ( argv[2] );

  dump( fmFs, szBtree );

  DisposeFm(fmFs);

}


void PASCAL
dump( fmFs, szBtree )
FM fmFs;
SZ  szBtree;
{
  HFS   hfs;
  HBT   hbt;
  RC    rc;
  BTPOS btpos;
  CHAR  rgch[256];
  CHAR  rgchRec[256];
  INT   cb;
  LH    lh;
  SZ    szFs;
  LONG  lcKeys;
  INT   cbBlock;


  lh = LhAlloc(0, cb = CbPartsFm(fmFs, partAll));
  szFs = PLockLh(lh);

  if ( ( hfs = HfsOpenFm( fmFs, fFSOpenReadOnly ) ) == hNil )
    {
    (void)SzPartsFm(fmFs, szFs, cb, partAll);

    switch ( RcGetFSError() )
      {
      case rcOutOfMemory:
        fprintf( stderr, "btdump: out of memory.\n" );
        break;
      case rcInvalid:
        fprintf( stderr, "btdump: invalid FS `%s'.\n", szFs );
        break;
      case rcNoExists:
        fprintf( stderr, "btdump: `%s' not found.\n", szFs );
        break;
      case rcFailure:
        fprintf( stderr, "btdump: can't open FS `%s'.\n", szFs );
        break;
      default:
        fprintf( stderr, "btdump: Unknown error %d.\n", RcGetFSError() );
        break;
      }
    exit( 0 );
    }


  if ( ( hbt = HbtOpenBtreeSz( szBtree, hfs, fFSOpenReadOnly ) ) == hNil )
    {
    fprintf( stderr, "Can't open btree `%s'.\n", szBtree );
    exit( 0 );
    }


  rc = RcGetBtreeInfo( hbt, rgchFormat, &lcKeys, &cbBlock );
  if ( rc != rcSuccess )
    {
    fprintf( stderr, "Error %d getting btree info.\n", rc );
    exit( 0 );
    }

  fprintf( stderr, "Block size: %d; # keys: %ld; Format string: \"%s\"\n",
           cbBlock, lcKeys, rgchFormat );

  rc = RcFirstHbt( hbt, (KEY)rgch, qNil, &btpos );

  while ( rc == rcSuccess )
    {
    if ( !fQuick )
      {
      if ( ( rc = RcFreeCacheHbt( hbt ) ) != rcSuccess )
        {
        fprintf( stderr, "Error %d freeing btree cache.\n", rc );
        break;
        }
      }

    if ( ( rc = RcLookupByKey( hbt, (KEY)rgch, &btpos, rgchRec ) ) != rcSuccess )
      {
      fprintf( stderr, "Error %d looking up key %s pos {%d,%d,%d}.\n",
               rc, QchPrintKey( rgch ), btpos.bk, btpos.iKey, btpos.cKey );
      break;
      }

    printf( "%s  %s\n", QchPrintKey( rgch ), QchPrintRec( rgchRec ) );

    rc = RcNextPos( hbt, &btpos, &btpos );
    if ( rc != rcSuccess )
      {
      if ( rc != rcNoExists )
        fprintf( stderr, "RcNextPos -> %d.\n", rc );
      break;
      }
    rc = RcLookupByPos( hbt, &btpos, (KEY)rgch, qNil );
    }

  if ( rc != rcNoExists )
    fprintf( stderr, "rc -> %d.\n", rc );

  if ( ( rc = RcCloseBtreeHbt( hbt ) ) != rcSuccess )
    {
    fprintf( stderr, "Error %d closing btree.\n", rc );
    }

  if ( ( rc = RcCloseHfs( hfs ) ) != rcSuccess )
    {
    fprintf( stderr, "Error %d closing FS.\n", rc );
    }

  exit( 0 );
}


QCH PASCAL
QchPrintKey( qchKey )
QCH qchKey;
{
  static char rgch[ 100 ];

  switch ( rgchFormat[0] )
    {
    case KT_SZ:
    case KT_SZI:
      sprintf( rgch, "%-30s", qchKey );
      break;

    case KT_LONG:
      sprintf( rgch, "0x%08lx", *(long far *)qchKey );
      break;
    }
  return rgch;
}

QCH PASCAL
QchPrintRec( qchRec )
QCH qchRec;
{
  QCH qchFormat, qch;
  static char rgch[ 100 ];


  qch = rgch;

  for ( qchFormat = rgchFormat + 1; *qchFormat != '\0'; qchFormat++ )
    {
    switch ( *qchFormat )
      {
      case FMT_SZ:
        sprintf( qch, "`%s' ", qchRec );
        qchRec += CbLenSz( qchRec ) + 1;
        qch += CbLenSz( qch );
        break;

      case '2':
        sprintf( qch, "%6d ", *(QI)qchRec );
        qchRec += sizeof( int );
        qch += CbLenSz( qch );
        break;

      case '4':
        sprintf( qch, "0x%08lx ", *(QL)qchRec );
        qchRec += sizeof( long );
        qch += CbLenSz( qch );
        break;

      default:
        SzCopy( qch, ">>unsupported<<" );
        break;
      }
    }
  return rgch;
}

/* EOF */
