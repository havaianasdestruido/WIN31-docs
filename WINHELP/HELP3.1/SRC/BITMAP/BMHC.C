/*****************************************************************************
*                                                                            *
*  BMHC.C                                                                    *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  This is the bitmap code used only by the help compiler.                   *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  Larry Powelson                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:  11/12/90                                        *
*                                                                            *
*****************************************************************************/

#define H_ASSERT
#define H_LLFILE
#define H_MEM
#define H_BITMAP
#define H_STR
#define H_FS
#define H_SHED

#include <help.h>
#include "_bitmap.h"

_subsystem(bitmap)

/* REVIEW:  Shed needs to export this information. */
#if 0
#include "..\shed\hsmgr.h"
#define FVerifyShedQbmh( qbmh )    ( bHotspotVersion1 ==    \
        ((LPHSH) RFromRCb( qbmh, qbmh->lcbOffsetExtra ))->bHotspotVersion )
#endif

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                                Macros                                      *
*                                                                            *
*****************************************************************************/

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

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

void CallbackLphs( LPHS, HANDLE );


/***************************************************************************
 *
 -  Name        FWritePbitmap
 -
 *  Purpose
 *    This routine writes out the given graphic, as parsed from
 *  RTF, into the given filesystem file.
 *
 *  Arguments
 *    pbitmap:      A pointer to the extended bitmap structure as
 *                    returned by the RTF parser.
 *    art:          artWbitmap for windows bitmap, artWmetafile for
 *                    a metafile.
 *    hf:           Handle to filesystem file to save bitmap.
 *
 *  Returns
 *    fTrue if successful.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
_public
RC RcWritePbitmap( RTF_BITMAP * pbitmap, ART art, HF hf, BOOL fCompress )
  {
  RBMH rbmh;
  GH hbmh;
  long lcbBits;
  RC rc;

  lcbBits = pbitmap->lcbBits;

  hbmh = GhAlloc( 0, sizeof( BMH ) + lcbBits );
  if (hbmh == hNil)
    return rcOutOfMemory;
  rbmh = QLockGh( hbmh );

  switch (art)
    {
  case artWbitmap:
    rbmh->bmFormat = bmWbitmap;
    rbmh->fCompressed = BMH_COMPRESS_NONE;
    rbmh->lcbSizeBits = lcbBits;
    rbmh->lcbOffsetBits = sizeof( BMH );
    rbmh->lcbSizeExtra = 0L;
    rbmh->lcbOffsetExtra = 0L;

    rbmh->w.dib.biSize = cbFixNum;
    rbmh->w.dib.biWidth = pbitmap->bmWidth;
    rbmh->w.dib.biHeight = pbitmap->bmHeight;
    rbmh->w.dib.biPlanes = pbitmap->bmPlanes;
    rbmh->w.dib.biBitCount = pbitmap->bmBitsPixel;
    rbmh->w.dib.biCompression = 0L;
    rbmh->w.dib.biSizeImage = 0L;
    rbmh->w.dib.biClrUsed = 0L;
    rbmh->w.dib.biClrImportant = 0L;

    if (pbitmap->ptGoal.x < 0 || pbitmap->ptGoal.y < 0)
      {
      rbmh->w.dib.biXPelsPerMeter = cxAspectDefault;
      rbmh->w.dib.biYPelsPerMeter = cyAspectDefault;
      }
    else
      {
      rbmh->w.dib.biXPelsPerMeter = (144000L * (DWORD) pbitmap->bmWidth) 
          / ((DWORD) pbitmap->ptGoal.x * (DWORD) pbitmap->ptScale.x);
      rbmh->w.dib.biYPelsPerMeter = (144000L * (DWORD) pbitmap->bmHeight) 
          / ((DWORD) pbitmap->ptGoal.y * (DWORD) pbitmap->ptScale.y);
      }
    break;
  case artWmetafile:
    rbmh->bmFormat = bmWmetafile;
    rbmh->fCompressed = BMH_COMPRESS_NONE;

    rbmh->lcbSizeBits = pbitmap->lcbBits;
    rbmh->lcbOffsetBits = (QB)(&rbmh->w.mf.hMF) - (QB)(rbmh);
    rbmh->lcbSizeExtra = 0L;
    rbmh->lcbOffsetExtra = 0L;

    rbmh->w.mf.mm = pbitmap->bmType;
    rbmh->w.mf.xExt = MulDiv( pbitmap->bmWidth, pbitmap->ptScale.x, 100 );
    rbmh->w.mf.yExt = MulDiv( pbitmap->bmHeight, pbitmap->ptScale.y, 100 );
    break;
  default:
    AssertF( fFalse );
    }

  QvCopy( QFromQCb( rbmh, rbmh->lcbOffsetBits ), pbitmap->bmBits, lcbBits );

  rc = RcWriteRgrbmh( 1, &rbmh, hf, fmNil, fCompress );
  UnlockGh( hbmh );
  FreeHbmh( hbmh );
  return rc;
  }


void CallbackLphs( lphs, hData )
LPHS lphs;
HANDLE hData;
  {
  VerifyShedBinding( lphs->bBindType, lphs->szBinding, (PCH) hData );
  }


/***************************************************************************
 *
 -  Name:	 RcLoadBitmapFm
 -
 *  Purpose:
 *    Converts a bitmap file to a help 3.0 format DOS file.
 *
 *  Arguments:
 *    fmSource:    Name of file containing bitmap.
 *    pfmDest:	   Place to put name of converted file.
 *    fCompress:   flag indicating to compress the bitmap.
 *
 *  Returns:
 *    rcInvalid if source file was not a valid bitmap file; rcFailure
 *  if we ran out of memory while compressing a graphic.  Otherwise,
 *  rcSuccess, rcOutOfMemory, or I/O error code.  If a new temporary
 *  file was created, then *pfmDest will contain the fm of the new
 *  file.  Otherwise, it will not be modified.
 *
 *  +++
 *
 *  Notes:
 *    This has been modified to read and write Help 3.0 files, including
 *  MRBs.  Thus, if it returns rcSuccess, then *pfmDest will always
 *  refer to the newly created file.
 *    If we do not have enough memory to compress the graphic when
 *  we write it to disk, return rcFailure.
 *
 ***************************************************************************/
_public
RC PASCAL RcLoadBitmapFm( fmSource, pfmDest, pwObjrg, fCompress )
FM   fmSource;
FM   * pfmDest;
WORD * pwObjrg;
BOOL fCompress;
  {
  FID fid;
  HBMH hbmh;
  RBMH rbmh;
  RC rc = rcSuccess;
  WORD wObjrgT;
  FM fmT;

  *pwObjrg = 0;

  fid = FidOpenFm( fmSource, wReadOnly );
  if ( fid == fidNil )
    return RcGetIOError();
  
  /* To avoid memory fragmentation, we create the temp
   * file name now, even though we may have to free
   * it without using it.
   */
  fmT = FmNewTemp();
  if ( fmT == fmNil )
    {
    RcCloseFid( fid );
    return rcOutOfMemory;
    }

  /* Read in single bitmap from a variety of formats: */
  hbmh = HbmhReadFid( fid );

  /* If the bitmap is in Help 3.0 format, then it may contain
   * multiple bitmaps, which must be read in individually.
   */
  if ( hbmh == hbmh30 )
    {
    int ibmh, cbmh = 0;
    RBMH * prbmh;
    HBMH * phbmh;

    /* Read in first bitmap, and determine how many bitmaps
     * there are total.
     */
    hbmh = HbmhReadHelp30Fid( fid, &cbmh );
    if ( hbmh == hbmhOOM || hbmh == hbmhInvalid )
      {
      RcCloseFid( fid );
      DisposeFm( fmT );
      return ( hbmh == hbmhOOM ? rcOutOfMemory : rcInvalid );
      }

    prbmh = malloc( cbmh * sizeof( RBMH ) );
    phbmh = malloc( cbmh * sizeof( HBMH ) );

    if ( prbmh == pNil || phbmh == pNil )
      {
      FreeHbmh( hbmh );
      RcCloseFid( fid );
      DisposeFm( fmT );
      return rcOutOfMemory;
      }

    phbmh[0] = hbmh;
    prbmh[0] = QLockGh( hbmh );

    /* Read in the rest of the bitmaps */
    for ( ibmh = 1; ibmh < cbmh; ++ibmh )
      {
      hbmh = HbmhReadHelp30Fid( fid, &ibmh );
      if ( hbmh == hbmhOOM || hbmh == hbmhInvalid )
	{
	cbmh = ibmh;  // number we have to free
	break;
	}
      phbmh[ibmh] = hbmh;
      prbmh[ibmh] = QLockGh( hbmh );
      }
    
    RcCloseFid( fid );

    if ( hbmh == hbmhOOM )
      rc = rcOutOfMemory;
    else if ( hbmh == hbmhInvalid )
      rc = rcInvalid;
    else
      {
      /* Check SHED information */
      int cbParts = CbPartsFm( fmSource, partBase | partExt );
      LH lh = LhAlloc( 0, cbParts );
      PCH pchFile;

      if ( lh == hNil )
	rc = rcOutOfMemory;
      else
	{
	pchFile = PLockLh( lh );
        SzPartsFm( fmSource, pchFile, cbParts, partBase | partExt );

        for ( ibmh = 0; ibmh < cbmh; ++ibmh )
	  {
	  if ( prbmh[ibmh]->lcbSizeExtra == 0L )
	    continue;

	  /* Extract number of hotspots.  Data may cross 64K boundary */
	  QvCopy( &wObjrgT, RFromRCb( prbmh[ibmh], 
	    prbmh[ibmh]->lcbOffsetExtra + &((LPHSH) 0)->wcHotspots ),
	    LSizeOf( WORD ) );
	  *pwObjrg = MAX( *pwObjrg, wObjrgT );

	  if ( !FEnumHotspotsLphsh( 
	    RFromRCb( prbmh[ibmh], prbmh[ibmh]->lcbOffsetExtra ),
	    prbmh[ibmh]->lcbSizeExtra,
	    CallbackLphs, (HANDLE) pchFile ) )
	    {
	    rc = rcInvalid;
	    break;
	    }
	  }
	UnlockLh( lh );
	FreeLh( lh );
	}

      if ( rc == rcSuccess )
        rc = RcWriteRgrbmh( cbmh, prbmh, hNil, fmT, fCompress );
      }

    for ( ibmh = 0; ibmh < cbmh; ++ibmh )
      {
      UnlockGh( phbmh[ibmh] );
      FreeHbmh( phbmh[ibmh] );
      }
    
    free( phbmh );
    free( prbmh );

    /* rcFailure indicates success without compression */
    if ( rc == rcSuccess || rc == rcFailure )
      *pfmDest = fmT;
    else
      DisposeFm( fmT );

    return rc;
    }

  RcCloseFid( fid );

  if ( hbmh == hbmhInvalid )
    rc = rcInvalid;
  else if ( hbmh == hbmhOOM )
    rc = rcOutOfMemory;
  else
    {
    rbmh = QLockGh( hbmh );
    rc = RcWriteRgrbmh( 1, &rbmh, hNil, fmT, fCompress );

    UnlockGh( hbmh );
    FreeHbmh( hbmh );
    }

  /* rcFailure indicates success without compression */
  if ( rc == rcSuccess || rc == rcFailure )
    *pfmDest = fmT;
  else
    DisposeFm( fmT );

  return rc;
  }
