/*****************************************************************************
*                                                                            *
*  MRBC.C                                                                    *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1989.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*    This file creates a standalone utility for creating Multi-Resolution    *
*  Bitmaps.                                                                  *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing                                                                   *
*    See MRBC spec.                                                          *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:       Larry Powelson                                       *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

#define H_ASSERT
#define H_LLFILE
#define H_FS
#define H_STR
#define H_SCRATCH
#define H_BITMAP
#define H_FRCONV
#define COMPRESS
#define GXONLY
#define H_HC

#include <help.h>
#include "_bitmap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys\types.h>
#include <sys\stat.h>

_subsystem(mrbc)

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define MeNotFound( sz )      printf( "Bitmap '%s' is not found.\n", sz )
#define MeNotValid( sz )      printf( "File '%s' is not a valid bitmap.\n", sz )
#define MeOutputExists( sz )  printf( "Output file '%s' exists already.\n", sz )
#define MeOOM()               printf( "Out of memory.\n" );
#define MeOOD()               printf( "Out of disk space.\n" );

#define szSignon "Microsoft (R) Multiple Resolution Bitmap Compiler Version 1.0"
#define szCopyright "Copyright (c) Microsoft Corp 1991-92. All rights reserved."

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

/* Buffer for output filenames.  Space for 8.3\0   */
PRIVATE char szOutput[ 8 + 1 + 3 + 1 ];

/* Buffer for ignoring portions of filenames */
PRIVATE char rgchIgnore[ _MAX_DIR ];

/* Usage string */
PRIVATE char szUsage[] = "Usage: mrbc [/s] [files]\n";

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

PRIVATE HBMH HbmhReadSz( char * sz );
PRIVATE void MakeOutputSz( char * szOutput, char * szInput, char * szExt );
PRIVATE void SetAspectRatio( QBMH, char *, BOOL );
void CDECL main( int cArg, char ** rgszArg );
int CDECL WCmpPrbmh( RBMH *, RBMH * );


/***************************************************************************
 *
 -  Name:        MakeOutputSz
 -
 *  Purpose:
 *    Takes an input filename and an output extention and creates 
 *  an 8.3 filename for an output file.
 *
 *  Arguments:
 *    szOutput:   Buffer for 8.3 output file name
 *    szInput:    name of input file
 *    szExt:      Extention
 *
 *  Returns:
 *    nothing.
 *
 ***************************************************************************/
PRIVATE void MakeOutputSz( szOutput, szInput, szExt )
char * szOutput, * szInput, * szExt;
  {
  _splitpath( szInput, rgchIgnore, rgchIgnore, szOutput, rgchIgnore );
  strcat( szOutput, szExt );
  }


/***************************************************************************
 *
 -  Name        HbmhReadSz
 -
 *  Purpose
 *    Reads in a Windows 2.x, DIB, or Help 2.5 bitmap from a DOS file.
 *  If the bitmap does not have a specified aspect ratio, then the
 *  user is prompted for one.
 *
 *  Arguments
 *    Pointer to the name of a DOS file containing the bitmap.
 *
 *  Returns
 *    A huge handle to the bitmap information.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
PRIVATE HBMH HbmhReadSz( char * sz )
  {
  FID  fid;
  HBMH hbmh;
  FM   fm;

  fm = FmNewSzDir(sz, dirCurrent);
  fid = FidOpenFm( fm, wRead );
  DisposeFm(fm);
  if (fid == fidNil)
    {
    MeNotFound( sz );
    return hNil;
    }
  hbmh = HbmhReadFid( fid );

  if ( hbmh == hbmh30 )
    {
    int cbmh = 0;

    hbmh = HbmhReadHelp30Fid( fid, &cbmh );
    if ( cbmh > 1 )
      {
      FreeHbmh( hbmh );
      hbmh = hbmhInvalid;  // Can't read MRBs
      }
    }
    
  RcCloseFid( fid );

  if ( hbmh == hbmhInvalid )
    {
    MeNotValid( sz );
    return hNil;
    }

  if ( hbmh == hbmhOOM )
    {
    MeOOM();
    return hNil;
    }

  return hbmh;
  }


/***************************************************************************
 *
 -  Name:        SetAspectRatio
 -
 *  Purpose:
 *    Ensures that the given bitmap has its aspect ratio set.
 *
 *  Arguments:
 *    hbmh --        Handle to bitmap
 *    szBitmap --    Name of bitmap
 *    fSilent --     fTrue if user should not be prompted for aspect ratio.
 *
 *  Returns:
 *    nothing.
 *
 *  Globals:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
PRIVATE void SetAspectRatio( qbmh, szBitmap, fSilent )
QBMH qbmh;
char * szBitmap;
BOOL fSilent;
  {
  char rgchBuf[256];

  if ( qbmh->bmFormat == bmWmetafile )
    {
    if ( !fSilent )
      printf( "%s is a metafile.\n", szBitmap );
    return;
    }

  if ( qbmh->w.dib.biXPelsPerMeter != 0 && qbmh->w.dib.biYPelsPerMeter != 0 
         && !fSilent )
    printf( "Monitor type for %s is already specified.\n", szBitmap );

  while ( qbmh->w.dib.biXPelsPerMeter == 0 || qbmh->w.dib.biYPelsPerMeter == 0 )
    {
    if ( fSilent )
      {
      _splitpath( szBitmap, rgchIgnore, rgchIgnore, rgchIgnore, rgchBuf );
      rgchBuf[0] = rgchBuf[1];
      }
    else
      {
      printf( "Please enter the monitor type for the bitmap %s:  ", szBitmap );
      gets( rgchBuf );
      }

    switch ( rgchBuf[0] )
      {
    case 'C':
    case 'c':
      qbmh->w.dib.biXPelsPerMeter = cxAspectCGA;
      qbmh->w.dib.biYPelsPerMeter = cyAspectCGA;
      break;
    case 'E':
    case 'e':
      qbmh->w.dib.biXPelsPerMeter = cxAspectEGA;
      qbmh->w.dib.biYPelsPerMeter = cyAspectEGA;
      break;
    default:
      if ( !fSilent )
	{
        printf( "The supported monitor types are CGA, EGA, VGA, and 8514.\n" );
        /* Because aspect has not changed, loop will be repeated. */
        break;
	}
      /* else fall through to VGA as default: */
    case 'V':
    case 'v':
      qbmh->w.dib.biXPelsPerMeter = cxAspectVGA;
      qbmh->w.dib.biYPelsPerMeter = cyAspectVGA;
      break;
    case '8':
      qbmh->w.dib.biXPelsPerMeter = cxAspect8514;
      qbmh->w.dib.biYPelsPerMeter = cyAspect8514;
      break;
      }
    }
  }


/***************************************************************************
 *
 -  Name        main
 -
 *  Purpose
 *    Main entry point for bmconv utility.
 *
 *  Usage
 *    bmconv [/sib] files ...
 *      /s - silent mode.        Monitor type is based on filename.
 *      /i - individual.         Listed files are converted separately.
 *      /b - block compression.  Uses Zeck block compression (3.5 only)
 *
 *  Returns
 *    Nothing.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
void CDECL main( int cArg, char ** rgszArg )
  {
  int iArg, ich;
  RBMH rbmh, *rgrbmh;
  HBMH hbmh;
  BOOL fMultiple, fCompress, fSilent;
  struct stat statbuf;

  /* Globals: */
  fMultiple = fTrue;
  fSilent = fFalse;
  cxAspectDefault = 0;
  cyAspectDefault = 0;
  fCompress = fFalse;

  printf( szSignon );
  printf( "\n" );
  printf( szCopyright );
  printf( "\n\n" );

  if (cArg < 2 || strcmp( rgszArg[1], "?" ) == 0)
    {
    printf( szUsage );
    return;
    }

  for ( iArg = 1; rgszArg[iArg][0] == '-' || rgszArg[iArg][0] == '/'; ++iArg )
    for ( ich = 1; rgszArg[iArg][ich] != '\0'; ++ich )
      {
      if ( rgszArg[iArg][ich] == 'i' )
	fMultiple = fFalse;
#ifdef FOR_3_5_ONLY
      else if ( rgszArg[iArg][ich] == 'b' )
	fCompress = fTrue;
#endif
      else if ( rgszArg[iArg][ich] == 's' )
	fSilent = fTrue;
      else
	{
	printf( szUsage );
	exit( 1 );
	}
      }
      
  /* Adjust cArg, rgszArg */
  cArg -= iArg;
  rgszArg += iArg;
  if ( fMultiple )
    {
    rgrbmh = malloc( sizeof( RBMH ) * cArg );
    if ( rgrbmh == pNil )
      {
      MeOOM();
      exit( 1 );
      }
    }

  for ( iArg = 0; iArg < cArg; ++iArg )
    {
    hbmh = HbmhReadSz( rgszArg[iArg] );
    if ( hbmh == hNil )
      exit( 1 );
  
    if ( fMultiple )
      rgrbmh[iArg] = QLockGh( hbmh );
    else
      {
      MakeOutputSz( szOutput, rgszArg[iArg], ".cbm" );
      if ( stat( szOutput, &statbuf ) == 0 ) 
        MeOutputExists( szOutput );
      else
	{
	printf( "Converting %s to %s.\n", rgszArg[iArg], szOutput );
	rbmh = QLockGh( hbmh );
	SetAspectRatio( rbmh, rgszArg[iArg], fSilent );
	switch (RcWriteRgrbmh( 1, &rbmh, hNil, szOutput, fCompress ))
	  {
	case rcSuccess:
	  break;
	
	case rcOutOfMemory:
	  MeOOM();
	  exit( 1 );
	  break;
	
	default:
	  MeOOD();
	  exit( 1 );
	  }
	UnlockGh( hbmh );
	}
      FreeGh( hbmh );
      }
    }

  if ( fMultiple )
    {
    MakeOutputSz( szOutput, rgszArg[0], ".mrb" );

    if ( stat( szOutput, &statbuf ) == 0 ) 
      {
      MeOutputExists( szOutput );
      exit( 1 );
      }

    for ( iArg = 0; iArg < cArg; ++iArg )
      SetAspectRatio( rgrbmh[iArg], rgszArg[iArg], fSilent );

    /* Sort bitmaps by decreasing number of colors */
    qsort( rgrbmh, cArg, sizeof( RBMH ), WCmpPrbmh );

    switch( RcWriteRgrbmh( cArg, rgrbmh, hNil, szOutput, fCompress ))
      {
    case rcSuccess:
      break;
    
    case rcOutOfMemory:
      MeOOM();
      exit( 1 );
      break;
    
    default:
      MeOOD();
      exit( 1 );
      }
    }
  }


/***************************************************************************
 *
 -  Name:        WCmpPrbmh
 -
 *  Purpose:
 *    Compares two bitmaps based on number of colors.  Used for 
 *  comparison function to qsort.
 *
 *  Arguments:
 *    prbmh1, prbmh2:   Two pointers to pointers to bitmaps.
 *
 *  Returns:
 *    < 0 if *prbmh1 has more colors than *prbmh2, 0 if same, > 0
 *  if *prbmh2 has more colors.
 *
 ***************************************************************************/
int CDECL WCmpPrbmh( prbmh1, prbmh2 )
RBMH * prbmh1, * prbmh2;
  {
  if ((*prbmh1)->bmFormat == bmWmetafile )
    return 1;
  if ((*prbmh2)->bmFormat == bmWmetafile )
    return -1;
  return ( ( (*prbmh2)->w.dib.biPlanes * (*prbmh2)->w.dib.biBitCount ) -
           ( (*prbmh1)->w.dib.biPlanes * (*prbmh1)->w.dib.biBitCount ) );
  }


/*********************************************************************
**
**   NOTE:  The following is "dummy" stuff defined in the layer and
** the help compiler, that we need to define here to link with the
** bitmap library, but that shouldn't be used.
**
*********************************************************************/

_hidden
char FAR * rgchScratch = (QV) -1;
_hidden
GH ghScratch = hNil;

_hidden
BOOL FAR PASCAL FInitScratch()
  {
  AssertF( fFalse );
  return fFalse;
  }

void cdecl VCheckFSError( void );
_hidden
void cdecl VCheckFSError()
  {
  AssertF( fFalse );
  }

_hidden
LONG  PASCAL  LcbWriteHf         ( HF hf, QV qv, LONG l )
  {
  Unreferenced( hf );
  Unreferenced( qv );
  Unreferenced( l );
  AssertF( fFalse );
  return 0L;
  }

_hidden
LONG  PASCAL  LTellHf            ( HF hf )
  {
  Unreferenced( hf );
  AssertF( fFalse );
  return 0L;
  } 

_hidden
LONG  PASCAL  LSeekHf            ( HF hf, LONG l, WORD w )
  {
  Unreferenced( hf );
  Unreferenced( l );
  Unreferenced( w );
  AssertF( fFalse );
  return 0L;
  }

_hidden
BOOL CDECL FShowProgress( iFoo )
int iFoo;
{
  Unreferenced( iFoo );
  return fFalse;
}
