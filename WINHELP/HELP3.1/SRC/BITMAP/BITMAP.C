/*****************************************************************************
*                                                                            *
*  BITMAP.C                                                                  *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1989.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*     This module will read graphics in from the file system, provide        *
*  the layout engine with the correct information to lay them out, and       *
*  then display the graphic.  It currently handles bitmaps and metafiles.    *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing                                                                   *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:    RussPJ                                                  *
*                                                                            *
******************************************************************************
*                                                                            *
*  Revision History:							     *
*   22-Jun-1990 RussPJ  Changed BITMAPINFOHEADER to BMIH, since
*                       the former is defined differently in PM
*                       and Windows.
*   22-Jun-1990 RussPJ  Changed HBITMAP to HBM, as above.
*   16-Jul-1990 RussPJ  Temporary change to HbmaAlloc() and
*                       FRenderBitmap() to stub these out for
*                       PMHelp builds.
*   10-Oct-1990 Maha    Fixed problems for displaying metafile
*                       optimized both metafile and bitmap display.
*   03-Dec-1990 LeoN    PDB Changes
*   02-Jan-1991 RussPJ  Added fix for color of monochrome bitmaps.
*   14-Jan-1991 RussPJ  Fixed printing of large bitmaps.
*   18-Jan-1991 RussPJ  Checking return value of QbmhFromQbmi
*   21-Jan-1991 RussPJ  Not Deleting random DCs.
*   25-Jan-1991 RussPJ  Stole this from Larry
*   26-Jan-1991 RussPJ  Removed one Discardable allocation, which can
*                       be dangerous.  Note:  hbmh's must be explicitly
*                       made discardable after some time.
*   05-Feb-1991 LeoN    Change bitmap cache to be LRU. NOTE: I've placed
*                       all this work in this file, but in fact this file
*                       ought to be reviewed and split apart at some point.
*                       Caching seems a logical function to pull out from
*                       both this file and many of the larger routines.
*   07-Feb-1991 LeoN    Move hbmCached from the BMA to the BMI
*   08-Feb-1991 RussPJ  Deleting partial cache entry on abortions
*   13-Feb-1991 LeoN    Ensure that deleting a cache entry zero's out the
*                       appropriate fields in the DE.
* 04-Mar-1991 RussPJ	Fixed Bug #909 - Handles cache allocation failure.
* 10-May-1991 RussPJ    Fixed 3.1 bug #1090 - Metafiles not be freed.
* 10-May-1991 RussPJ    Fixed 3.1 bug #1122 - Not nilling freed objects.
* 15-May-1991 RussPJ    Checking a metafile hack to get the build running.
* 23-May-1991 RussPJ    Copying metafile information instead of aliasing.
*                       Fixing #1090 again.
* 28-May-1991 RussPJ    Fixing 3.1 #1141 and 1143.  MFs are not discardable,
*                       so why lock them?
* 31-May-1991 RussPJ    Removed hMF from bmi.
* 31-May-1991 RussPJ    Fixed 3.1 #1143 - Checking CreateBitmap() return.
* 31-May-1991 RussPJ    Fixed 3.1 #1148 - Made BM BMHs discardable.
* 02-Jun-1991 RussPJ    Fixed 3.1 #992 - Now able to display > 50 bitmaps.
* 29-Aug-1991 RussPJ    Fixed 3.1 #992 - again.  removed #ifdef RUSSPJ
*
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

#define H_ASSERT
#define H_FS
#define H_BITMAP
#define H_MEM
#define H_MISCLYR
#define H_SHED
#define H_SGL
#define H_STR      /* for CbSprintf() */
#define H_WINSPECIFIC
#define H_ZECK

#define NOCOMM
#if defined( DOS ) || defined( OS2 )
#define COMPRESSION_CODE
#endif

/* This is for the GX macros: */
#define GXONLY
#define H_FRCONV

#include <help.h>
#include "_bitmap.h"

_subsystem(bitmap)

// These calls should be included in helpwin.h
DWORD FAR PASCAL SetWindowExt(HDS, int, int);
BOOL  FAR PASCAL DeleteMetaFile( HANDLE );
HANDLE FAR PASCAL GetMetaFileBits( HANDLE );

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

/* Maximum number of cached bitmaps */
#define cBitmapMax      50    

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

#ifndef PM
/*
 * Metafile handle
 */
typedef HANDLE HMF;
#else
#define MM_ISOTROPIC	    7
#endif


/*
 * Display information for bitmaps and metafiles
 */
typedef struct
    {
    int   cxDest, cyDest;   /* Size of final layout rectangle */
    int   cxSrc, cySrc;     /* Size of source bitmap in the case of bitmaps */
			    /* Contains logical size of the picture in case */
                            /* metafiles                                    */
    int   mm;               /* Mapping mode (metafile only) */
    } DI, FAR * QDI;

/*
 *   Bitmap Access information.  Contains information necessary
 * to draw the bitmap.
 */

typedef GH  HHSI;           /* Handle to hotspot information */
typedef struct
    {
    int   cBitmap;          /* Bitmap number in filesystem (-1 if inline) */
    HBM   hbm;	            /* Bitmap handle, if already loaded */
    HMF   hmf;              /* Metafile handle. */
    DI    di;               /* Display information */
    HHSI  hhsi;             /* Hotspot information */
    int   bmFormat;         /* indicates if metafile or bitmap.           */
    
    } BMA, FAR * QBMA;

/*
 * Information about bitmaps on disk.  Used in the bitmap cache.
 */
typedef struct
    {
    int     cBitmap;        // bitmap number from disk
    WORD    ref;            // LRU reference tag
    HBMH    hbmh;
    LONG    lcbSize;
    LONG    lcbOffset;
    DI      di;             /* Display information */
    HBM     hbmCached;      /* Discardable bitmap created out of Metafile */
                            /* for performance reasons.                   */
    COLORREF hbmCachedColor;/* Cached bitmap's background color.          */
    } BMI, FAR * QBMI;

/*
 * Table of information about bitmaps on disk. This is the bitmap cache
 * kept with each DE.
 */
typedef struct
    {
    WORD    ref;            // Incrementing reference counter
    BMI     rgbmi[cBitmapMax];
    } TBMI, FAR * QTBMI;
#define HTBMI GH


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

VOID NEAR PASCAL DeallocQbmi (QBMI);
QBMI PASCAL NEAR qbmiCached (QTBMI, int);
QBMI PASCAL NEAR qbmiLRU (QTBMI);
VOID PASCAL FAR RefQbmiQtbmi (QBMI, QTBMI);

PRIVATE VOID NEAR DeleteGraphic( QBMA );
PRIVATE DI NEAR DiFromQbmh( QBMH, HDS );
PRIVATE WORD NEAR WValueQbmh( QBMH, int, int, int, int );
PRIVATE int NEAR CSelectBitmap( QBGH, int, int, int, int );
PRIVATE HBGH NEAR HbghReadBitmapHfs( HFS, int, LONG * );

PRIVATE QBMH NEAR QbmhFromQbmi( QBMI, HFS, int );
PRIVATE HBM NEAR HbmFromQbmh( QBMH, HDS );
PRIVATE HMF NEAR HmfFromQbmh( QBMH, HDS );
PRIVATE HHSI NEAR HhsiFromQbmh( QBMH );
PRIVATE VOID NEAR MakeOOMBitmap( QBMA, HDS );
PRIVATE VOID NEAR RenderOOMBitmap( QBMA, HDS, PT, BOOL );
DWORD NEAR PASCAL SizeMetaFilePict (HDS, METAFILEPICT );




/***************************************************************************
 *
 -  Name        HtbmiAlloc
 -
 *  Purpose
 *  Allocates space for the bitmaps cache, so they don't have to be
 *  read off disk every time the topic is laid out.
 *
 *  Arguments
 *    qde  - A pointer to the display environment.
 *
 *  Returns
 *    A handle to the bitmap cache.
 *
 *  +++
 *
 *  Notes
 *  Bitmaps contained in the cache are specific to the display surface
 *  used.  This should never change while using the same cache.
 * 
 ***************************************************************************/
_public
HANDLE HtbmiAlloc (
QDE     qde
) {
  HTBMI htbmi;
  QBMI  qbmi;
  QTBMI qtbmi;

  Unreferenced (qde);

  htbmi = GhAlloc (GMEM_ZEROINIT, LSizeOf(TBMI));
  if (htbmi)
    {
    qtbmi = QLockGh (htbmi);
    qtbmi->ref = 1;
    for (qbmi = &qtbmi->rgbmi[0];
         qbmi < &qtbmi->rgbmi[cBitmapMax];
         ++qbmi)
      {
      qbmi->cBitmap = -1;
      qbmi->hbmCachedColor = qde->coBack;
      }
    UnlockGh (htbmi);
    }
  
  return htbmi;
  }

/***************************************************************************
 *
 -  Name        DestroyHtbmi
 -
 *  Purpose
 *    Frees the bitmap cache, and all the bitmaps in it.
 *
 *  Arguments
 *    Handle to the bitmap cache.
 *
 *  Returns
 *    Nothing.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
_public
VOID DestroyHtbmi (
HTBMI   htbmi
) {
  QBMI  qbmi;
  QTBMI qtbmi;

  if (htbmi)
    {
    qtbmi = QLockGh (htbmi);
    for (qbmi = &qtbmi->rgbmi[0];
         qbmi < &qtbmi->rgbmi[cBitmapMax];
         ++qbmi)
      DeallocQbmi (qbmi);
    UnlockGh (htbmi);
    FreeGh (htbmi);
    }
  }

/***************************************************************************
 *
 -  Name: DeallocQbmi
 -
 *  Purpose:
 *    Deallocates the memory associated with a BMI
 *
 *  Arguments:
 *    qbmi      - far pointer to the bmi
 *
 *  Returns:
 *    nothing
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_private
VOID NEAR PASCAL DeallocQbmi (
QBMI    qbmi
) {

  if (qbmi->hbmh
#ifdef DEBUG  /* Handle was discarded through DiscardBitmapsHde   */
       && (qbmi->hbmh != -1)
#endif
     )
    FreeHbmh( qbmi->hbmh );

  if (qbmi->hbmCached)
    DeleteObject (qbmi->hbmCached);

  qbmi->ref = 0;
  qbmi->hbmh = hNil;
  qbmi->hbmCached = hNil;
  qbmi->cBitmap = -1;
  }

#ifdef DEBUG
/***************************************************************************
 *
 -  Name        DiscardBitmapsHde
 -
 *  Purpose
 *    Discards all the bitmaps in the bitmap cache.  For debugging
 *    purposes only.
 *
 *  Arguments
 *    Handle to the display environment.
 *
 *  Returns
 *    Nothing.
 *
 *  +++
 *
 *  Notes
 *    Since we cannot actually cause Windows to discard the handles
 *  (GlobalDiscard just reallocs it to zero length), we fake it by
 *  setting hbmh to -1.  This will cause us to execute the same
 *  code as if it were discarded.
 *
 ***************************************************************************/
_public
VOID DiscardBitmapsHde (
HDE hde
) {
  QBMI  qbmi;
  QDE   qde;
  QTBMI qtbmi;

  if (hde)
    {
    qde = QLockGh( hde );
    assert (qde);

    if (QDE_HTBMI(qde) != hNil)
      {
      qtbmi = QLockGh (QDE_HTBMI(qde));
      assert (qtbmi);

      for (qbmi = &qtbmi->rgbmi[0];
           qbmi < &qtbmi->rgbmi[cBitmapMax];
           ++qbmi)
        if (qbmi->hbmh != hNil)
          {
          FreeHbmh (qbmi->hbmh);
          qbmi->hbmh = (GH) -1;
          }

      UnlockGh( QDE_HTBMI(qde) );
      }

    UnlockGh( hde );
    }
  }
#endif /* DEBUG */


/***************************************************************************
 *
 -  Name        HbmaAlloc
 -
 *  Purpose
 *    This function is called by the layout engine to load a given
 *  bitmap and prepare it for display.  The bitmap may be selected
 *  from a group based upon the display surface given in the qde.
 *
 *  Arguments
 *    QDE:      Pointer to the display environment.
 *    QOBM:     Pointer to the bitmap object.  This may contain the 
 *                bitmap directly, or refer to a bitmap on disk.
 *
 *  Returns
 *    A handle to bitmap access information, which may later be used
 *  to get more layout information, or to display the bitmap.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
_public
HBMA FAR PASCAL
HbmaAlloc( QDE qde, QOBM qobm )
{
  HBMA hbma;
  QBMA qbma;
  HBGH hbgh;
  QBGH qbgh;
  HBMH hbmh;
  QBMH qbmh;
  BYTE bmFormat;
  int  cBest;
  LONG lcb;
  int cxAspect, cyAspect, cBitCount, cPlanes;

  AssertF( qde != qNil );
  AssertF( QDE_HFS(qde) != hNil );
  AssertF( qde->hds != hNil );

  hbma = GhAlloc(GMEM_MOVEABLE, (ULONG) sizeof( BMA ));
  if (hbma == hNil)
    return hNil;

  qbma = QLockGh( hbma );
  AssertF( qbma != qNil );

  /* Initialize other fields to nil values */
  qbma->hbm = hNil;
  qbma->hmf = hNil;
  qbma->hhsi = hNil;
  qbma->di.cxDest = 0;
  qbma->di.cyDest = 0;
  qbma->cBitmap = -1;
  /* Check for error in compile: */
  if (!qobm->fInline && qobm->cBitmap < 0)
  {
    MakeOOMBitmap( qbma, qde->hds );
    UnlockGh( hbma );
    return hbma;
  }

  cxAspect = GetDeviceCaps( qde->hds, LOGPIXELSX );
  cyAspect = GetDeviceCaps( qde->hds, LOGPIXELSY );
  cBitCount = GetDeviceCaps( qde->hds, BITSPIXEL );
  cPlanes = GetDeviceCaps( qde->hds, PLANES );

  /* Check to see if bitmap should go into cache.  Note that
   * the bitmap cache is a device specific entity, and cannot
   * be used while printing.
   */
  if (!qobm->fInline && QDE_HTBMI(qde) && (qde->deType != dePrint))
    {
    QTBMI qtbmi;
    QBMI qbmi;

    qtbmi = QLockGh( QDE_HTBMI(qde) );

    /* Point qbmi at the correct cached entry */
    qbmi = (QBMI) qbmiCached (qtbmi, qobm->cBitmap);

    /* If bitmap has not been cached, then do so */
    if (!qbmi)
      {
      qbmi = qbmiLRU (qtbmi);
      DeallocQbmi (qbmi);
      qbmi->cBitmap = qobm->cBitmap;
      RefQbmiQtbmi (qbmi, qtbmi);

      hbgh = HbghReadBitmapHfs( QDE_HFS(qde), qobm->cBitmap, &lcb );
      if (hbgh == hNil)
      {
        MakeOOMBitmap( qbma, qde->hds );
        UnlockGh( QDE_HTBMI(qde) );
        UnlockGh( hbma );
        DeallocQbmi( qbmi );
        return hbma;
      }
      qbgh = QLockGh( hbgh );

      AssertF( qbgh->wVersion == wBitmapVersion2 ||
               qbgh->wVersion == wBitmapVersion3 );

      /* Select best bitmap */
      cBest = CSelectBitmap( qbgh, cxAspect, cyAspect, cPlanes, cBitCount );
      if (cBest == -1)
        {
        MakeOOMBitmap( qbma, qde->hds );
        UnlockGh( hbgh );
        FreeGh( hbgh );
        UnlockGh( QDE_HTBMI(qde) );
        UnlockGh( hbma );
        DeallocQbmi( qbmi );
        return hbma;
        }

      /* Save size and offset of that bitmap */
      qbmi->lcbOffset = qbgh->rglcbBmh[cBest];
      if (cBest == qbgh->cbmhMac - 1)
        qbmi->lcbSize = lcb - qbmi->lcbOffset;
      else
        qbmi->lcbSize = qbgh->rglcbBmh[cBest + 1] - qbmi->lcbOffset;

      /* Expand bitmap data into discardable handle */
      qbmi->hbmh = HbmhExpandQv( RFromRCb( qbgh, qbgh->rglcbBmh[cBest] ) );
      UnlockGh( hbgh );
      FreeGh( hbgh );

      if (qbmi->hbmh == hbmhInvalid)
	qbmi->hbmh = hbmhOOM;
      if (qbmi->hbmh == hbmhOOM)
        {
        MakeOOMBitmap( qbma, qde->hds );
        UnlockGh( QDE_HTBMI(qde) );
        UnlockGh( hbma );
        DeallocQbmi( qbmi );
        return hbma;
        }

      qbmh = QLockGh( qbmi->hbmh );
      AssertF( qbmh != qNil );
      bmFormat = qbmh->bmFormat;
      qbmi->di = DiFromQbmh( qbmh, qde->hds );

      UnlockGh( qbmi->hbmh );

      if (bmFormat != bmWmetafile)
        {
        /*--------------------------------------------------------------*\
        | For efficiency, subsequent code can deal with discarded hbmh's
        | The meta file handle in a bmh, however, would be lost if
        | metafile bmh's were discarded.
        \*--------------------------------------------------------------*/
        GhResize( qbmi->hbmh, GMEM_MODIFY | GMEM_DISCARDABLE, 0 );
        }
      }
    else
      { 
      RefQbmiQtbmi (qbmi, qtbmi);
      GlobalLRUNewest( qbmi->hbmh );
      }

    /* Copy information into qbma */
    qbma->cBitmap = qobm->cBitmap;
    qbma->di = qbmi->di;
    qbmh = QbmhFromQbmi(qbmi, QDE_HFS(qde), qbma->cBitmap);
    if (qbmh != qNil)
      {
      AssertF( qbmh != qNil );
      qbma->hhsi = HhsiFromQbmh(qbmh);
      /*------------------------------------------------------------*\
      | Since we will be shortly displaying this, let's initialize
      | the stuff.  This takes care of the case where the cached
      | information is discarded before we can display it.
      \*------------------------------------------------------------*/
      qbma->hbm = HbmFromQbmh( qbmh, qde->hds );
      qbma->hmf = HmfFromQbmh( qbmh, qde->hds );
      qbma->bmFormat = qbmh -> bmFormat;

      UnlockGh( qbmi->hbmh );
      }
    else
      {
      qbma->hhsi = hNil;
      qbma->hbm = hNil;
      qbma->hmf = hNil;
      }

    UnlockGh( QDE_HTBMI(qde) );
    UnlockGh( hbma );
    return hbma;
  }
      
  /* Get pointer to group header */
  if (qobm->fInline)
    qbgh = (QBGH) &qobm->cBitmap;
  else
  {
    hbgh = HbghReadBitmapHfs( QDE_HFS(qde), qobm->cBitmap, pNil );
    if (hbgh == hNil)
    {
      MakeOOMBitmap( qbma, qde->hds );
      UnlockGh( hbma );
      return hbma;
    }
    qbgh = QLockGh( hbgh );
  }

  /* Select bitmap to use */
  cBest = CSelectBitmap( qbgh, cxAspect, cyAspect, cPlanes, cBitCount );
  if (cBest == -1 || (hbmh = HbmhExpandQv(
      RFromRCb( qbgh, qbgh->rglcbBmh[cBest] ))) == hbmhOOM || 
      hbmh == hbmhInvalid)
    MakeOOMBitmap( qbma, qde->hds );
  else
  {
    qbmh = QLockGh( hbmh );
    qbma->bmFormat = qbmh->bmFormat;
    qbma->hbm = HbmFromQbmh( qbmh, qde->hds );
    qbma->hmf = HmfFromQbmh( qbmh, qde->hds );
    qbma->di = DiFromQbmh( qbmh, qde->hds );
    qbma->hhsi = HhsiFromQbmh( qbmh );
    UnlockGh( hbmh );
    FreeHbmh( hbmh );
  }

  /* Free resources and return */
  if (!qobm->fInline)
  {
    UnlockGh( hbgh );
    FreeGh( hbgh );
  }
  UnlockGh( hbma );
  return hbma;
}

PRIVATE HHSI NEAR HhsiFromQbmh( qbmh )
QBMH  qbmh;
  {
  HHSI  hhsi;
  QB    qb;

  if (qbmh->lcbSizeExtra == 0L)
    return hNil;

  /* REVIEW: Should this be discardable? */
  hhsi = (HHSI) GhAlloc(0, qbmh->lcbSizeExtra);
  if (hhsi == hNil)
    return hNil;
  qb = (QB) QLockGh(hhsi);
  QvCopy(qb, RFromRCb(qbmh, qbmh->lcbOffsetExtra), qbmh->lcbSizeExtra);
  UnlockGh(hhsi);
  return hhsi;
  }

/***************************************************************************
 *
 -  Name        DiFromQbmh
 -
 *  Purpose
 *    This function calculates and returns the display information,
 *  including destination rectangle, from the bitmap header.  Works
 *  for bitmaps and metafiles.
 *
 *  Arguments
 *    A pointer to the bitmap header, and a handle to the display 
 *  surface.
 *
 *  Returns
 *    The display information for the given graphic.
 *
 *  +++
 *
 *  Notes
 *    For bitmaps, display information consists of the size of the
 *  source and destination rectangles.  For metafiles, it is the size
 *  of the destination rectangle, and the mapping mode.
 *
 ***************************************************************************/
PRIVATE DI NEAR DiFromQbmh( qbmh, hds )
QBMH qbmh;
HDS hds;
  {
  DI di;
  DWORD lext;

  switch (qbmh->bmFormat)
    {
  case bmDIB:
  case bmWbitmap:
    di.cxSrc = (WORD) qbmh->w.dib.biWidth;
    di.cySrc = (WORD) qbmh->w.dib.biHeight;
    if (qbmh->w.dib.biXPelsPerMeter == 0 ||
        qbmh->w.dib.biYPelsPerMeter == 0)
      {
      di.cxDest = di.cxSrc;
      di.cyDest = di.cySrc;
      }
    else
      {
      di.cxDest = MulDiv( (WORD) qbmh->w.dib.biWidth, 
        GetDeviceCaps( hds, LOGPIXELSX ),
        (WORD) qbmh->w.dib.biXPelsPerMeter );
      di.cyDest = MulDiv( (WORD) qbmh->w.dib.biHeight, 
        GetDeviceCaps( hds, LOGPIXELSY ),
        (WORD) qbmh->w.dib.biYPelsPerMeter );
      }
    break;
  case bmWmetafile:
    di.mm = qbmh->w.mf.mm;
    lext  = SizeMetaFilePict( hds, qbmh ->w.mf );
    di.cxDest = LOWORD( lext );
    di.cyDest = HIWORD( lext );
    di.cxSrc = (WORD) qbmh->w.mf.xExt; // logical width
    di.cySrc = (WORD) qbmh->w.mf.yExt; // logical height
    break;
    }

  return di;
  }


/***************************************************************************
 *
 -  Name        QbmhFromQbmi
 -
 *  Purpose
 *    This function is used to retrieve the bitmap header from the 
 *  cache.  As the bitmap data may have been discarded, this function
 *  might have to load it in again from disk.
 *
 *  Arguments
 *    qbmi:     A pointer to the bitmap cache entry.
 *    hfs:      A handle to the filesystem that would contain the bitmap
 *                data.
 *    cBitmap:  The bitmap number in the file system.
 *
 *  Returns
 *    This function returns a locked pointer to the bitmap header.  It
 *  is unlocked by unlocking qbmi->hbmh.
 *
 *  +++
 *
 *  Notes
 *    This function will return qNil on out of memory.
 *
 ***************************************************************************/
PRIVATE QBMH NEAR QbmhFromQbmi( qbmi, hfs, cBitmap )
QBMI qbmi;
HFS hfs;
int cBitmap;
{
  char  szBuf[15];
  QBMH  qbmh;
  GH    gh;
  QV    qv;
  HF    hf;
  BYTE  bmFormat;

  AssertF( qbmi->hbmh != hNil );

#ifdef DEBUG
  /* This code is faking a discarded handle: 
   */
  if (qbmi->hbmh != (GH) -1)
    /* Then fall through and check if the handle can be locked */
#endif /* DEBUG */

  if  ((qbmh = QLockGh( qbmi->hbmh )) != qNil)
    return qbmh;
  else
    {
    //UnlockGh( qbmi -> hbmh );
    FreeHbmh( qbmi -> hbmh );
    qbmi->hbmh = hNil;
    }
  
  gh = GhAlloc( 0, qbmi->lcbSize );
  if (gh == hNil)
    return qNil;
  
  CbSprintf( szBuf, "|bm%d", cBitmap );
  hf = HfOpenHfs( hfs, szBuf, fFSOpenReadOnly );

  /* Check for 3.0 file naming conventions: */
  if (hf == hNil && RcGetFSError() == rcNoExists)
    hf = HfOpenHfs( hfs, szBuf+1, fFSOpenReadOnly );

  if (hf == hNil)
    {
    /* This is probably because of out of memory.  It had
     * better not be because the file was not there.
     */
    AssertF( RcGetFSError() != rcNoExists );
    FreeGh( gh );
    return qNil;
    }

  qv = QLockGh( gh );

#if 0
  /* Handle has been discarded. */
#ifdef DEBUG
  if ( qbmi->hbmh != (GH) -1 )
#endif /* DEBUG */
    {
    //UnlockGh( qbmi->hbmh );
    FreeHbmh( qbmi->hbmh );
    }
#endif
  
  LSeekHf( hf, qbmi->lcbOffset, wFSSeekSet );
  LcbReadHf( hf, qv, qbmi->lcbSize );
  RcCloseHf( hf );

  qbmi->hbmh = HbmhExpandQv( qv );
  UnlockGh( gh );
  FreeGh( gh );

  if (qbmi->hbmh == hbmhInvalid)
    qbmi->hbmh = hbmhOOM;
  if (qbmi->hbmh == hbmhOOM)
    return qNil;

  /*--------------------------------------------------------------*\
  | For efficiency, subsequent code can deal with discarded hbmh's
  | The meta file handle in a bmh, however, would be lost if
  | metafile bmh's were discarded.
  \*--------------------------------------------------------------*/
  qbmh = QLockGh( qbmi->hbmh );
  AssertF( qbmh != qNil );
  bmFormat = qbmh->bmFormat;
  UnlockGh( qbmi->hbmh );
  if (bmFormat != bmWmetafile)
    {
    GhResize( qbmi->hbmh, GMEM_MODIFY | GMEM_DISCARDABLE, 0 );
    }

  qbmh = QLockGh( qbmi->hbmh );
  if (qbmh == qNil)
    {
    /*------------------------------------------------------------*\
    | I find it very unlikely that this code fragment ever
    | would be executed.
    \*------------------------------------------------------------*/
    FreeHbmh( qbmi->hbmh );
    return qNil;
    }
  AssertF( qbmh != qNil );

  return qbmh;
}


/***************************************************************************
 *
 -  Name        DeleteGraphic
 -
 *  Purpose
 *    Deletes the hbm and/or hmf fields from the given qbma.
 *
 *  Arguments
 *    A pointer to the bitmap access information.
 *
 *  Returns
 *    Nothing.
 *
 *  +++
 *
 *  Notes
 *    I don't think that both objects can be simultaneously non-nil.
 *
 ***************************************************************************/
PRIVATE VOID NEAR DeleteGraphic( qbma )
QBMA qbma;
  {
  if (qbma->hbm != hNil)
    {
    DeleteObject( qbma->hbm );
    qbma->hbm = hNil;
    }
  if (qbma->hmf != hNil)
    {
    FreeHmf( qbma->hmf );
    qbma->hmf = hNil;
    }
  }


/***************************************************************************
 *
 -  Name       FreeHbma 
 -
 *  Purpose
 *    Frees all the resources allocated in the hbma, and then frees
 *  the hbma itself.
 *
 *  Arguments
 *    A handle to the bitmap access information.
 *
 *  Returns
 *    Nothing.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
_public
VOID FAR PASCAL FreeHbma( HBMA hbma )
{
  QBMA qbma;

  AssertF( hbma != hNil );

  qbma = QLockGh( hbma );
  AssertF( qbma != qNil );

  DeleteGraphic( qbma );

  if (qbma->hhsi != hNil)
    FreeGh(qbma->hhsi);
  
  UnlockGh( hbma );
  FreeGh( hbma );
}



/***************************************************************************
 *
 -  Name        HbghReadBitmapHfs
 -
 *  Purpose
 *    Reads in the given bitmap from the given filesystem, and optionally
 *  returns its size.
 *
 *  Arguments
 *    hfs:     The filesystem handle containing the bitmap.
 *    cBitmap: The number of the bitmap within that file system.
 *    plcb:    A pointer to a long.  This may be nil.
 *
 *  Returns
 *    A handle to the bitmap group header, followed by all the uncompressed
 *  bitmaps.  If plcb is not nil, it returns the size of all the data in
 *  *plcb.  Returns hNil on error (out of memory, or file does not exist.)
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
PRIVATE HBGH NEAR HbghReadBitmapHfs( hfs, cBitmap, plcb )
HFS hfs;
int cBitmap;
LONG * plcb;
{
  char szBuffer[15];
  HBGH hbgh;
  QBGH qbgh;
  HF   hf;
  LONG lcb;

  /* Open file in file system */
  CbSprintf( szBuffer, "|bm%d", cBitmap );
  hf = HfOpenHfs( hfs, szBuffer, fFSOpenReadOnly );

  /* Check for 3.0 file naming conventions: */
  if (hf == hNil && RcGetFSError() == rcNoExists)
    hf = HfOpenHfs( hfs, szBuffer+1, fFSOpenReadOnly );

  /* If file does not exist, just make OOM bitmap: */
  if (hf == hNil)
    return hNil;

  /* Allocate global handle */
  lcb = LcbSizeHf( hf );
  hbgh = (HBGH) GhAlloc( 0, lcb );
  if (hbgh == hNil)
  {
    RcCloseHf( hf );
    return hNil;
  }

  /* Read in data */
  qbgh = QLockGh( hbgh );
  if (LcbReadHf( hf, qbgh, lcb ) != lcb)
    AssertF( fFalse );
  if (plcb != pNil)
    *plcb = lcb;

  RcCloseHf( hf );
  UnlockGh( hbgh );
  return hbgh;
}

#ifdef CHECKMRBSELECTION   // Code to check bitmap selection 
FID fidBmLog;
char rgchUg[50];
FM fmBmLog;
#include <stdio.h>
#endif /* CHECKMRBSELECTION */

/***************************************************************************
 *
 -  Name        WValueQbmh
 -
 *  Purpose
 *    Determines the appropriateness of the given bitmap for a
 *  device with the given characteristics.
 *
 *  Arguments
 *    qbmh:   Pointer to the uncompressed bitmap header.
 *    cxAspect, cyAspect, cBitCount, cPlanes:   Characteristics of
 *      the device the bitmap will be displayed on.
 *
 *  Returns
 *    This function returns a value corresponding to the "fit" of the
 *  given bitmap to the given display device.  The lower the value,
 *  the better the fit.  A value of 0xFFFF means that this picture
 *  should not be displayed on this device, even if it is the only 
 *  one available.
 *
 *  +++
 *
 *  Notes
 *
 *   The order of priority for "fits" should be:
 *     1) Bitmaps with the correct aspect values and correct number of colors.
 *     2) Bitmaps with the correct aspect values and fewer colors.
 *     3) Metafiles.
 *     4) Bitmaps with the correct aspect values and more colors.
 *     5) Bitmaps with the wrong aspect values.
 *
 ***************************************************************************/
PRIVATE WORD NEAR WValueQbmh( qbmh, cxAspect, cyAspect, cBitCount, cPlanes )
QBMH qbmh;
int cxAspect, cyAspect, cBitCount, cPlanes;
{
  WORD wValue = 0;
  LONG biXPelsPerMeter, biYPelsPerMeter;
  int biPlanes, biBitCount;
  QV qv;

  if( qbmh->bmFormat == bmWmetafile )
/* REVIEW? */
    return 50;

  if( qbmh->bmFormat != bmWbitmap &&
      qbmh->bmFormat != bmDIB )
    return 0xFFFF;

  qv = RFromRCb( qbmh, sizeof( WORD ));
  qv = QVSkipQGB( qv, (&biXPelsPerMeter) );
  qv = QVSkipQGB( qv, (&biYPelsPerMeter) );
  qv = QVSkipQGA( qv, (&biPlanes) );
  qv = QVSkipQGA( qv, (&biBitCount) );

  if (biXPelsPerMeter != (LONG) cxAspect || biYPelsPerMeter != (LONG) cyAspect)
    if (biXPelsPerMeter == biYPelsPerMeter && cxAspect == cyAspect)
      wValue += 100;
    else
      wValue += 200;
  if (biBitCount != cBitCount || biPlanes != cPlanes)
  {
    if (biBitCount * biPlanes <= cBitCount * cPlanes)
      wValue += 25;
    else
      wValue += 75;
  }

#ifdef CHECKMRBSELECTION   // Code to check bitmap selection 
  sprintf( rgchUg, "X = %d, Y = %d, BC = %d, P = %d, value = %d.\n\r",
    (int) biXPelsPerMeter, (int) biYPelsPerMeter, biBitCount, biPlanes, wValue );
  LcbWriteFid( fidBmLog, rgchUg, (LONG) CbLenSz( rgchUg ) );
#endif /* CHECKMRBSELECTION */

  return wValue;
}
  
    

/***************************************************************************
 *
 -  Name        CSelectBitmap
 -
 *  Purpose
 *    Chooses the most appropriate bitmap from a bitmap group.
 *
 *  Arguments
 *    qbgh:   A pointer to the bitmap group header, followed by the
 *               uncompressed bitmap headers.
 *    cxAspect, cyAspect, cPlanes, cBitCount:  Characteristics of the
 *               display surface the bitmap will be drawn on.
 *
 *  Returns
 *    The index of the most appropriate bitmap, or -1 if none are
 *  appropriate.
 *
 *  +++
 *
 *  Notes
 *    This function makes the optimization of not calling WValueQbmh
 *  if the bitmap group only contains one bitmap, but instead returning
 *  0 if the bitmap is in a supported format, and -1 if it is not.
 *
 ***************************************************************************/
PRIVATE int NEAR CSelectBitmap( qbgh, cxAspect, cyAspect, cPlanes, cBitCount )
QBGH qbgh;
int cxAspect, cyAspect, cPlanes, cBitCount;
{
  int ibmh, ibmhBest;
  WORD wValue, wValueBest;
  QBMH qbmh;

  if (qbgh->cbmhMac == 1)
  {
    qbmh = QFromQCb( qbgh, qbgh->rglcbBmh[0] );
    if (qbmh->bmFormat == bmWbitmap || qbmh->bmFormat == bmDIB
/* REVIEW */
#ifndef PM
	|| qbmh->bmFormat == bmWmetafile
#endif
	)
      return 0;
    else
      return -1;
  }

#ifdef CHECKMRBSELECTION   // Code to check bitmap selection 
  fmBmLog = FmNewSzDir( "d:\\tmp\\bmlog", dirCurrent );
  fidBmLog = FidCreateFm( fmBmLog, wReadWrite, wReadWrite );
  DisposeFm( fmBmLog );
  sprintf( rgchUg, "Monitor: X = %d, Y = %d, BC = %d, P = %d.\n\r",
    cxAspect, cyAspect, cBitCount, cPlanes );
  LcbWriteFid( fidBmLog, rgchUg, (LONG) CbLenSz( rgchUg ) );
#endif /* CHECKMRBSELECTION */

  ibmhBest = -1;
  wValueBest = (WORD) -1;

  AssertF( qbgh->wVersion == wBitmapVersion2 ||
           qbgh->wVersion == wBitmapVersion3 );

  for (ibmh = 0; ibmh < qbgh->cbmhMac; ++ibmh)
  {
    wValue = WValueQbmh( RFromRCb( qbgh, qbgh->rglcbBmh[ibmh] ),
        cxAspect, cyAspect, cBitCount, cPlanes );
    if (wValue < wValueBest)
    {
      wValueBest = wValue;
      ibmhBest = ibmh;
    }
  }
#ifdef CHECKMRBSELECTION   // Code to check bitmap selection 
  RcCloseFid( fidBmLog );
#endif /* CHECKMRBSELECTION */
  return ibmhBest;
}



/***************************************************************************
 *
 -  Name        HmgFromHbma
 -
 *  Purpose
 *    Returns information appropriate for laying out the given bitmap.
 *
 *  Arguments
 *    hbma:    A handle to the bitmap access information.
 *    qobm:    A pointer to the bitmap object (currently unused).
 *
 *  Returns
 *    A "handle" to layout information.  Currently, this is a point 
 *  containing the size of the bitmap, in pixels.
 *
 *  +++
 *
 *  Notes
 *    In future implementations, the HMG will contain hotspot information.
 *
 ***************************************************************************/
_public
HMG FAR PASCAL HmgFromHbma( HBMA hbma, QOBM qobm )
{
  QBMA qbma;
  HMG hmg;
  QMBMR qmbmr;

  Unreferenced( qobm );
  AssertF( hbma != hNil );

  hmg = (HMG) GhAlloc(0, LSizeOf(MBMR));
  if (hmg == hNil)
    return hNil;
  qbma = (QBMA) QLockGh(hbma);

  qmbmr = (QMBMR) QLockGh(hmg);
 
#ifdef MAGIC
  qmbmr->bMagic = bMagicMBMR;
#endif /* MAGIC */
  /* REVIEW. Currently unused */
  qmbmr->bVersion = 0;
  /* NOTE:  The dx,dy fields should have the same meaning whether the
   *   graphic is a bitmap or a metafile. */
  qmbmr->dxSize = qbma->di.cxDest;
  qmbmr->dySize = qbma->di.cyDest;
  /* REVIEW. Currently unused */
  qmbmr->wColor = (WORD) 0;
  qmbmr->cHotspots = 0;
  qmbmr->lcbData = 0L;
  if (qbma->hhsi != hNil)
    {
    WORD wHotspot;
    LPHSH lphsh;
    QMBHS qmbhsSHED;
    QMBHS qmbhs;

    /* NOTE: The following code parses the hotspot info following
     * the bitmap image.  It uses the structures defined in the
     * SHED directory.
     */
    lphsh = (LPHSH) QLockGh(qbma->hhsi);
    Assert(lphsh->bHotspotVersion == bHotspotVersion1);

    /* Resize the Goo handle to append the extra MBHS records */
    UnlockGh(hmg);
    hmg = (HMG) GhResize(hmg, 0, LSizeOf(MBMR) +
     lphsh->wcHotspots * LSizeOf(MBHS) + lphsh->lcbData);
    if (hmg != hNil)
      {
      qmbmr = (QMBMR) QLockGh(hmg);
      qmbhs = (QMBHS) ((QB)qmbmr + LSizeOf(MBMR));
      qmbhsSHED = (QMBHS) ((QB)lphsh + LSizeOf(HSH));

      for (wHotspot = 0; wHotspot < lphsh->wcHotspots; wHotspot++)
        {
        /* REVIEW: Future unpack? */
        *qmbhs = *qmbhsSHED;

        /* Now fix-up rectangle coordinates */
        qmbhs->xPos = MulDiv((WORD)qmbhsSHED->xPos, qbma->di.cxDest,
         (WORD)qbma->di.cxSrc);
        qmbhs->yPos = MulDiv((WORD)qmbhsSHED->yPos, qbma->di.cyDest,
         (WORD)qbma->di.cySrc);
        qmbhs->dxSize = MulDiv((WORD)qmbhsSHED->dxSize,
         qbma->di.cxDest, (WORD)qbma->di.cxSrc);
        qmbhs->dySize = MulDiv((WORD)qmbhsSHED->dySize,
         qbma->di.cyDest, (WORD)qbma->di.cySrc);

        ++qmbhs;
        ++qmbhsSHED;
        }
      if (lphsh->lcbData != 0L)
        QvCopy((QB)qmbhs, (QB)qmbhsSHED, lphsh->lcbData);

      qmbmr->cHotspots = lphsh->wcHotspots;
      qmbmr->lcbData = lphsh->lcbData;
      }
    /* REVIEW: if hmg is hNil, what then? */
    UnlockGh(qbma->hhsi);
    }

  if (hmg != hNil)
    UnlockGh(hmg);

  UnlockGh(hbma);
  return hmg;
}


/***************************************************************************
 *
 -  Name	HbmFromQbmh
 -
 *  Purpose
 *    Used to obtain a bitmap handle from the bitmap header.
 *
 *  Arguments
 *    qbmh:    Pointer to bitmap header.
 *    hds:     Display surface that the bitmap will be drawn on.
 *
 *  Returns
 *    A bitmap handle.  Will return hNil if qbmh is nil, or if it
 *  points to a metafile.
 *
 *  +++
 *
 *  Notes
 *    If the bitmap is a DIB, containing the two colors white and 
 *  black, we will create a monochrome bitmap (resulting in using
 *  default foreground and background colors) rather than a two
 *  color bitmap.
 *
 ***************************************************************************/
PRIVATE HBM NEAR HbmFromQbmh( qbmh, hds )
QBMH qbmh;
HDS hds;
{
  if (qbmh == qNil)
    return hNil;
  switch (qbmh->bmFormat)
  {
  case bmWbitmap:
    return CreateBitmap( (WORD) qbmh->w.dib.biWidth,
                         (WORD) qbmh->w.dib.biHeight,
                         (BYTE) qbmh->w.dib.biPlanes,
                         (BYTE) qbmh->w.dib.biBitCount,
                         (LPSTR) RFromRCb( qbmh, qbmh->lcbOffsetBits ) );
  case bmDIB:
    if (qbmh->w.dib.biClrUsed == 2 &&
        qbmh->rgrgb[0].rgbRed == 0 &&
        qbmh->rgrgb[0].rgbGreen == 0 &&
        qbmh->rgrgb[0].rgbBlue == 0 &&
        qbmh->rgrgb[1].rgbRed == 0xff &&
        qbmh->rgrgb[1].rgbGreen == 0xff &&
        qbmh->rgrgb[1].rgbBlue == 0xff)
      {
      HBM hbm = CreateBitmap( (WORD) qbmh->w.dib.biWidth,
                                      (WORD) qbmh->w.dib.biHeight, 1, 1, qNil );
      if (hbm != hNil)
        SetDIBits( hds, hbm, 0, (WORD) qbmh->w.dib.biHeight,
          RFromRCb( qbmh, qbmh->lcbOffsetBits ),
          (QV) &qbmh->w.dib,
          DIB_RGB_COLORS );
      return hbm;
      }

    return CreateDIBitmap( hds,
                           &qbmh->w.dib,
                           (DWORD) CBM_INIT,
                           RFromRCb( qbmh, qbmh->lcbOffsetBits ),
                           (QV) &qbmh->w.dib,
                           DIB_RGB_COLORS );
    break;
  case bmWmetafile:
    return hNil;
  default:
    AssertF( fFalse );
  }
}



/***************************************************************************
 *
 -  Name        HmfFromQbmh
 -
 *  Purpose
 *    Creates a metafile handle from a bitmap header, if that header
 *  contains a metafile.
 *
 *  Arguments
 *    qbmh:    A pointer to a bitmap header.
 *    hds:     The display surface the bitmap will be drawn on.
 *
 *  Returns
 *    A handle to a playable metafile.
 *
 *  +++
 *
 *  Notes
 *    Will return hNil if the bitmap data contains a bitmap rather than
 *  a metafile.  Will also return hNil if this is compiled under PM.
 *  REVIEW:  Could this be moved to the layer directory?
 *    A Windows MetaFile is an alias for the bits that describe it.
 *  Since we would rather treat the metafile as separate from the
 *  description, like bitmaps are, we actually copy the description
 *  before aliasing it.
 *
 ***************************************************************************/
PRIVATE HMF NEAR HmfFromQbmh( qbmh, hds )
QBMH qbmh;
HDS hds;
  {
  HANDLE  hbits;
  HMF     hmf;
  HMF     hmfReturn = hNil;
  LONG    lcb;
  QV      qvBits;
  QV      qvMf;

  Unreferenced( hds );
  if (qbmh != qNil && qbmh->bmFormat == bmWmetafile)
    {
    hbits = qbmh->w.mf.hMF;
    lcb = GlobalSize( hbits );
    hmf = GlobalAlloc( GMEM_MOVEABLE, lcb );
    if (hmf)
      {
      qvBits = GlobalLock( hbits );
      AssertF( qvBits != qNil );
      qvMf = GlobalLock( hmf );
      AssertF( qvMf != qNil );
      QvCopy( qvMf, qvBits, lcb );
      GlobalUnlock( hbits );
      GlobalUnlock( hmf );
      hmfReturn = SetMetaFileBits( hmf );
      if (hmfReturn == hNil)
        GlobalFree( hmf );
      }
    }
  return hmfReturn;
  }


/***************************************************************************
 *
 -  Name        MakeOOMBitmap
 -
 *  Purpose
 *    Fills the given qbma with the right information to display the
 *  "Unable to display picture" graphic.
 *
 *  Arguments
 *    qbma:    A pointer to the bitmap access information.
 *    hds:     A handle to the display surface to draw the bitmap.
 *
 *  Returns
 *    Nothing.  This function will fill the qbma with the layout 
 *  values for this graphic.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
PRIVATE VOID NEAR MakeOOMBitmap( qbma, hds )
QBMA qbma;
HDS hds;
{
  DWORD lExtent;

  lExtent = LGetOOMPictureExtent( hds );
  qbma->di.cxDest = LOWORD( lExtent );
  qbma->di.cyDest = HIWORD( lExtent );
}


/***************************************************************************
 *
 -  Name        RenderOOMBitmap
 -
 *  Purpose
 *    Draws the "Unable to display bitmap" string, with a box around it.
 *
 *  Arguments
 *    qbma:        A pointer to the bitmap access information.
 *    hds:         Display surface to draw on.
 *    pt:          Point at which to draw the OOM bitmap.
 *    fHighlight:  Flag indicating whether the bitmap should be 
 *                    highlighted for hotspot tabbing.
 *
 *  Returns
 *    Nothing.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
PRIVATE VOID NEAR RenderOOMBitmap( qbma, hds, pt, fHighlight )
QBMA qbma;
HDS hds;
PT pt;
BOOL fHighlight;
{
  RCT rct;

  rct.left = pt.x;
  rct.top = pt.y;
  rct.right = pt.x + qbma->di.cxDest;
  rct.bottom = pt.y + qbma->di.cyDest;
  RenderOOMPicture( hds, &rct, fHighlight );
}


/***************************************************************************
 *
 -  Name        FRenderBitmap
 -
 *  Purpose
 *    Draws the bitmap or metafile in the given display environment.
 *
 *  Arguments
 *    hbma:        Handle to bitmap access information.
 *    qde:         Pointer to the display environment.
 *    pt:          Point at which to draw the bitmap, in device units.
 *    fHighlight:  Flag indicating whether the bitmap should be 
 *                    highlighted for hotspot tabbing.
 *
 *  Returns
 *    fTrue if successful, fFalse if we had to draw the OOM bitmap.
 *
 *  +++
 *
 *  Notes         I think I know how this is working, and I think it would
 *                be valuable to record my experience.  -russpj
 *                The bma has two fields for bitmaps, hbm and hbmCached.
 *                The hbm holds the bitmap in Windows format just as it came
 *                off of the disk.  The hbmCached is a discardable bitmap
 *                that has the disk imaged resized and formatted (color-
 *                wise) for the display.  If the hbmCached does not exist,
 *                then an attempt is made to create it (from the hbm or
 *                metafile).  If this fails (low memory, perhaps), the
 *                desired rendering can still work, but the cached bitmap
 *                will not be saved for future rendering.  Since printing
 *                is assumed to be a one-time wonder, we will not even
 *                attempt to create the cached bitmap for the object.
 *                In fact, some drivers seem to have trouble with the very
 *                large bitmaps that would be created by such an effort.
 *
 ***************************************************************************/
_public
BOOL FAR PASCAL FRenderBitmap( hbma, qde, pt, fHighlight )
HBMA hbma;
QDE qde;
PT pt;
BOOL fHighlight;
  {
  QBMA    qbma;
  HDS     hds = hNil;
  HDS     hdsDest = hNil;
  HTBMI   htbmi;                    /* bitmap cache of DE             */
  QTBMI   qtbmi;
  QBMI    qbmi;                     /* cached BMI of bitmap requested */
  QBMH    qbmh;
  HDS     hdsMem = hNil;
  POINT   ptDest;

  AssertF( hbma != hNil );

  /* Lock the bitmap access data */
  qbma = QLockGh( hbma );
  AssertF( qbma != qNil );

  htbmi = QDE_HTBMI(qde);
  if (htbmi != hNil)
    qtbmi = QLockGh( htbmi );
  else
    qtbmi = qNil;

  if (qtbmi != qNil)
    qbmi = qbmiCached (qtbmi, qbma->cBitmap);
  else
    qbmi = qNil;

  /* Check for rendering OOM bitmap */
  if (qbma->cBitmap < 0 && qbma->hbm == hNil && qbma->hmf == hNil )
    {
    RenderOOMBitmap( qbma, qde->hds, pt, fHighlight );
    UnlockGh( hbma );
    if (qtbmi != qNil)
      UnlockGh( htbmi );
    return fFalse;
    }

  if (qbmi)
    {
    if (qbmi->hbmCached)
      {
      // see if discarded
      hdsMem = CreateCompatibleDC( qde -> hds );

      if ( qbmi ->hbmCachedColor != qde -> coBack )
        goto DeleteCache;

      if ( hdsMem )
        {
        if ( !SelectObject( hdsMem, qbmi -> hbmCached ) )
          {
DeleteCache:
          DeleteObject( qbmi -> hbmCached );
          qbmi -> hbmCached = hNil;
          if ( qbma -> bmFormat == bmWmetafile )
            {
            // check if the hmf is discarded?
#ifdef DEBUG
            if (( qbma->hmf == -1 ))
#endif
              goto BuildFromDisk;
            }
          }
        else goto DoBitBlt;
        }
      }
    } /* if (qbmi) */

  /* If bitmap hasn't been created yet, then create it now. */
  if ((qbma->hbm == hNil && qbma->hmf == hNil)
#ifdef DEBUG
        ||  (qbma->hmf == -1 ) || ( qbma -> hbm == -1 )
#endif
     )
    {
BuildFromDisk:
    AssertF( qbma->cBitmap >= 0 );

    if (qtbmi)
      {
      qbmi = qbmiCached (qtbmi, qbma->cBitmap);
      if (qbmi)
        qbmh = QbmhFromQbmi( qbmi, QDE_HFS(qde), qbma->cBitmap );
      else
        qbmh = qNil;
      }
    else
      qbmh = qNil;

    AssertF( qbma->hbm == hNil );
    AssertF( qbma->hmf == hNil );
    if (qbmh != qNil)
      {
      qbma->hbm = HbmFromQbmh( qbmh, qde->hds );
      qbma->hmf = HmfFromQbmh( qbmh, qde->hds );
      /* qbma->hhsi = HhsiFromQbmh( qbmh ); ptr 1077: this don't get discarded. -Tom*/
      qbma->bmFormat = qbmh -> bmFormat;

      UnlockGh( qbmi->hbmh );
      }
    else
      {
      qbma->hbm = hNil;
      qbma->hmf = hNil;
      qbma->hhsi = hNil;
      qbma->bmFormat = 0;
      }

    if (qbma->hbm == hNil && qbma->hmf == hNil)
      {
      RenderOOMBitmap( qbma, qde->hds, pt, fHighlight );
      UnlockGh( hbma );
      if (hdsMem != hNil)
        DeleteDC( hdsMem );
      if (qtbmi != qNil)
        UnlockGh( htbmi );
      return fFalse;
      }
    }

  /* Select proper colors for monochrome bitmaps */
  SetTextColor( qde->hds, qde->coFore );
  SetBkColor( qde->hds, qde->coBack );

  if (( qbma -> bmFormat == bmDIB ) || ( qbma -> bmFormat == bmWbitmap ))
    {

    if ((hds = CreateCompatibleDC( qde->hds )) == hNil || 
	SelectObject( hds, qbma->hbm ) == hNil)
      {
      RenderOOMBitmap( qbma, qde->hds, pt, fHighlight );
      if (qbma->cBitmap >= 0)
        DeleteGraphic( qbma );
      UnlockGh( hbma );
      if (hds != hNil)
        DeleteDC( hds );
      if (qtbmi != qNil)
        UnlockGh( htbmi );
      return fFalse;
      }

    hdsDest = qde -> hds;
    ptDest  = pt;
    // create a discardable bitmap.
    if (qbmi)
      {
      if (qde->deType != dePrint)
        qbmi->hbmCached = CreateDiscardableBitmap( qde -> hds,
                                     qbma -> di.cxDest, qbma -> di.cyDest );
      if ( qbmi -> hbmCached )
        {
        if ( !hdsMem )
          hdsMem = CreateCompatibleDC( qde -> hds );

        if ( hdsMem && SelectObject( hdsMem, qbmi -> hbmCached ) )
          {
          RECT rct;
          HBRUSH hBrush;

          hdsDest = hdsMem;
          ptDest.x = ptDest.y  = 0;

          // initialize memory

          qbmi -> hbmCachedColor = qde -> coBack;

          // set the background color.
          if ( hBrush = CreateSolidBrush( qde -> coBack ))
            {
            rct.left = rct.top = 0;
            rct.right = qbma ->di.cxDest;
            rct.bottom= qbma ->di.cyDest;
            FillRect( hdsDest, &rct, hBrush );
            DeleteObject( hBrush );
            }
          else
            {
            // just don't bother as we may be OOM.
            // take whatever default color we have already set.
            }
          }
        else
          {
          // we don't have memory, so try to play the metafile.
          DeleteObject( qbmi -> hbmCached );
          qbmi -> hbmCached = hNil;
          }
        }
      }

    /*------------------------------------------------------------*\
    | I think that hdsDest is used to create the target size
    | cached bitmap.  It is a color bitmap, and the source bitmap
    | is strblted into it if necessary.  -RussPJ
    \*------------------------------------------------------------*/
    /* Select proper colors for monochrome bitmaps */
    SetTextColor( hdsDest, qde->coFore );
    SetBkColor( hdsDest, qde->coBack );

    if (qbma->di.cxDest == qbma->di.cxSrc && qbma->di.cyDest == qbma->di.cySrc)
      BitBlt( hdsDest, ptDest.x, ptDest.y, qbma->di.cxDest, qbma->di.cyDest, 
        hds, 0, 0, SRCCOPY );
    else
      {
      SetStretchBltMode( hdsDest, COLORONCOLOR );
      StretchBlt( hdsDest, ptDest.x, ptDest.y, qbma->di.cxDest, qbma->di.cyDest,
        hds, 0, 0, qbma->di.cxSrc, qbma->di.cySrc, SRCCOPY );
      }
    DeleteDC( hds );
    if ( hdsDest == hdsMem )
      goto DoBitBlt;
    }
  else
    {
    int level;
    BOOL fPlay;

    AssertF( qbma->hmf != hNil );

    // initialize the display context handle on which metafile will be played.
    hdsDest = qde -> hds;


    if (qbmi)
      {
      if ( qbmi -> hbmCached )
        {

        // check if discarded
        if ( hdsMem )
          goto DoBitBlt;
        else
          {
          // we don't have memory, so try to play the metafile.
          DeleteObject( qbmi -> hbmCached );
          qbmi -> hbmCached = hNil;
          goto PlayMeta;
          }
        }
      }

    if (qbmi && !qbmi -> hbmCached && qde->deType != dePrint )
      {
      // Try to create a discardable bitmap.
      qbmi -> hbmCached = CreateDiscardableBitmap( qde -> hds,
                                   qbma -> di.cxDest, qbma -> di.cyDest );
      if ( qbmi -> hbmCached )
        {
        if ( hdsMem == hNil )
          hdsMem = CreateCompatibleDC( qde -> hds );
        if ( hdsMem && (SelectObject( hdsMem, qbmi -> hbmCached )))
          {
          RECT rct;
          HBRUSH hBrush;

          hdsDest = hdsMem;
          qbmi -> hbmCachedColor = qde -> coBack;

          // set the background color.
          if ( hBrush = CreateSolidBrush( qde -> coBack )) 
            {
            rct.left = rct.top = 0;
            rct.right = qbma ->di.cxDest;
            rct.bottom= qbma ->di.cyDest;
            FillRect( hdsDest, &rct, hBrush );
            DeleteObject( hBrush );
            }
          else
            {
            // just don't bother as we may be OOM.
            // accept whatever default color we have already set.
            }
	  }
        else goto OOM;
        }
        // else play the metafile and don't cache as we cannot due to OOM.
      }
    
PlayMeta:
    fPlay = fFalse;
    if ( (level = SaveDC( hdsDest )) != 0 )
      {
      SetMapMode( hdsDest, qbma->di.mm );
      if ( hdsDest == qde -> hds )
        SetViewportOrg( hdsDest, pt.x, pt.y );
      if ( qbma ->di.mm == MM_ISOTROPIC )
        {
        // set the window extent.
        SetWindowExt( hdsDest, qbma -> di.cxSrc, qbma -> di.cySrc );
        }
      if (qbma->di.mm == MM_ISOTROPIC || qbma->di.mm == MM_ANISOTROPIC)
        {
        // set the viewport extent.
        SetViewportExt( hdsDest, qbma->di.cxDest, qbma->di.cyDest );
        }
      fPlay = PlayMetaFile( hdsDest, qbma->hmf );
      RestoreDC( hdsDest, level );
      }

// OOM case
    if ( !fPlay )
      {
OOM:
      // metafile cannot be played because of OOM may be.
      RenderOOMBitmap( qbma, qde->hds, pt, fHighlight );
      if ( hdsDest == hdsMem )
        {
        DeleteDC( hdsDest );
        }
      if (qbmi && qbmi -> hbmCached )
        {
        DeleteObject( qbmi -> hbmCached );
        qbmi -> hbmCached = hNil;
        }
      UnlockGh( hbma );
      if (qtbmi != qNil)
        UnlockGh( htbmi );
      return fFalse;
      }


    if ( hdsDest == hdsMem )
      {
DoBitBlt:
      // copy the bitmap
      BitBlt( qde->hds, pt.x, pt.y, qbma -> di.cxDest, qbma -> di.cyDest,
                        hdsMem, 0, 0, SRCCOPY );
      }
    }

  if ( hdsMem != hNil )
    DeleteDC( hdsMem );

  if (fHighlight)
    {
    RCT rct;
    SetRect( &rct, pt.x, pt.y, pt.x + qbma->di.cxDest, pt.y + qbma->di.cyDest );
    InvertRect( qde->hds, &rct );
    }

  UnlockGh( hbma );
  if (qtbmi != qNil)
    UnlockGh( htbmi );
  return fTrue;
  }

/***************************************************************************
 *
 -  Name        SizeMetaFilePict()
 -
 *  Purpose
 *    Finds out the metafile size in pixels when drawn.
 *
 *  Arguments
 *    hds:         Display context handle.
 *    mfp:         Metafile picture structure.
 *
 *  Returns
 *    Returns the size as DWORD where the LOWORD contains width and 
 *    HIWORD contains the height.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
DWORD NEAR PASCAL SizeMetaFilePict (hds, mfp)
HDS     hds;
METAFILEPICT   mfp;
  {
  int            level;
  DWORD          dwExtent = 0L;
  POINT          pt;


  if ((level = SaveDC (hds)) != 0)
    {
    /*
     *  Compute size of picture to be displayed
     */
    switch (mfp.mm) 
      {
      default:
        SetMapMode(hds, mfp.mm);
        SetWindowOrg(hds, 0, 0);
        pt.x = mfp.xExt;
        pt.y = mfp.yExt;
        LPtoDP(hds, (LPPOINT)&pt, 1);
        if (mfp.mm != MM_TEXT)
          pt.y *= -1;
        break;

      case MM_ISOTROPIC:
      case MM_ANISOTROPIC:
        if (mfp.xExt > 0 && mfp.yExt > 0) 
          {
          /* suggested a size */
          /* They are in HI-METRICS unit */
          pt.x = MulDiv( mfp.xExt, GetDeviceCaps( hds, LOGPIXELSX ), 2540 );
          pt.y = MulDiv(mfp.yExt, GetDeviceCaps ( hds, LOGPIXELSY ), 2540 );
          }
        else
          {
          /* no suggested sizes, use a default size
                  like the current window size. etc...*/
          pt.x = pt.y = 100;
          }
        break;
      }
    dwExtent = MAKELONG(pt.x, pt.y);
    RestoreDC( hds, level );
    }
  return dwExtent;
  }

/***************************************************************************
 *
 -  Name: qbmiCached
 -
 *  Purpose:
 *   Locates the referenced bitmap in the cache.
 *
 *  Arguments:
 *   qtbmi      - table of bitmap information.
 *   cBitmap    - bitmap number desired
 *
 *  Returns:
 *   a qbmi if successfull, else NULL
 *
 ***************************************************************************/
_private
QBMI PASCAL NEAR qbmiCached (
QTBMI   qtbmi,
int     cBitmap
) {
  QBMI  qbmi;

  for (qbmi = &qtbmi->rgbmi[0];
       qbmi < &qtbmi->rgbmi[cBitmapMax];
       qbmi++)
    if ((qbmi->cBitmap == cBitmap) && (cBitmap != -1))
      return qbmi;

  return NULL;
  }

/***************************************************************************
 *
 -  Name: qbmiLRU
 -
 *  Purpose:
 *   Locates the LRU slot in the bitmap cache
 *
 *  Arguments:
 *   qtbmi      - pointer to bitmap cache
 *
 *  Returns:
 *   qbmi of LRU position.
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
_private
QBMI PASCAL NEAR qbmiLRU (
QTBMI   qtbmi
) {
  QBMI  qbmi;
  QBMI  qbmiLRU;

  for (qbmiLRU = qbmi = &qtbmi->rgbmi[0];
       qbmi < &qtbmi->rgbmi[cBitmapMax];
       qbmi++)
    if (qbmi->ref < qbmiLRU->ref)
      qbmiLRU=qbmi;

  return qbmiLRU;
  }

/***************************************************************************
 *
 -  Name: RefQbmiQtbmi
 -
 *  Purpose:
 *   Notes a reference to a QBMI for caching purposes.
 *
 *  Arguments:
 *   qbmi       - pointer to BMI being referenced
 *   qtbmi      - pointer to the bitmap cache from which it came
 *
 *  Returns:
 *   nothing.
 *
 *  +++
 *
 *  Notes:
 *   We do LRU by a simple reference tag kept with each item. A global
 *   reference tag is kept for the cache, and incremented on each reference.
 *   Individual items get current reference tag on each reference, and thus
 *   those most recently referenced have higher tags than those not as
 *   recently referenced.
 *
 *   One scuzzy situation that ocurrs is when the global reftag rolls over.
 *   As I write this it's an unsigned int, meaning that after reference
 *   65,535, the tag rolls to zero, invalidating the highest-is-latest
 *   assumption outlined above. What we do right now is to zero out the refs
 *   in the entire cache, and let subsequent access reestablish new ref
 *   values. 65 thousand references is large, but conceivable. If this ever
 *   makes sense to be a long, then this special case could be eliminated.
 *   After 4 billion references, they deserve what they get.
 *
 ***************************************************************************/
_private
VOID PASCAL FAR RefQbmiQtbmi (
QBMI    qbmi,
QTBMI   qtbmi
) {
  qbmi->ref = qtbmi->ref;
  qtbmi->ref++;
  if (qtbmi->ref == 0xffff)
    {

    // Refcount rollover. See comments above.
    //
    for (qbmi = &qtbmi->rgbmi[0];
         qbmi < &qtbmi->rgbmi[cBitmapMax];
         qbmi++)
      qbmi->ref = 0;
    qtbmi->ref = 1;
    }
  }
