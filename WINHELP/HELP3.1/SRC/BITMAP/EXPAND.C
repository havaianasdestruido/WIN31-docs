/*****************************************************************************
*                                                                            *
*  EXPAND.C                                                                  *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1989.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*    This code compresses and decompresses bitmap bits, as well as the code  *
*  to expand Help 3.0 format bitmaps from disk image to the memory structure.*
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing                                                                   *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:       Larry Powelson                                       *
*                                                                            *
******************************************************************************
*                                                                            *
*  Historical comments (optional):
*   26-Jan-1991 RussPJ  Made hbma's originally non-discardable, though
*                       many routines make the discardable after first use.
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:     11/13/90                                     *
*                                                                            *
*****************************************************************************/

#define H_ASSERT
#define H_BITMAP
#define H_MEM
#define H_ZECK

#define NOCOMM

/* This is for the GX macros: */
#define GXONLY
#define H_FRCONV

#include <help.h>
#include "_bitmap.h"

#include <dos.h>

_subsystem(bitmap)

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define fRLEBit  0x80
#define cbMaxRun 127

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


/***************************************************************************
 *
 -  Name        HbmhExpandQv
 -
 *  Purpose
 *    This function decompresses the bitmap from its disk format to an
 *  in memory bitmap header, including bitmap and hotspot data.
 *
 *  Arguments
 *    A pointer to a buffer containing the bitmap data as read off disk.
 *
 *  Returns
 *    A handle to the bitmap header.  Returns hbmhOOM on out of memory. 
 *  Note that this is the same as hNil.  Also returns hbmhInvalid on 
 *  invalid format.  This handle is non-discardable, but the code that
 *  deals with qbmi->hbmh can deal with discardable blocks, so after
 *  initialization this can be made discardable.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
_public
HBMH HbmhExpandQv( qv )
QV qv;
  {
  HBMH hbmh;
  QBMH qbmh;
  BMH bmh;
  QB qbBase;
  LONG lcbBits, lcbUncompressedBits;
  BYTE HUGE * rbDest;

  qbBase = qv;
  bmh.bmFormat = *((BYTE FAR *) qv);
  qv = RFromRCb( qv, sizeof( BYTE ));
  bmh.fCompressed = *((BYTE FAR *) qv);
  qv = RFromRCb( qv, sizeof( BYTE ));

  switch( bmh.bmFormat )
    {
  case bmWbitmap:
  case bmDIB:
    qv = QVSkipQGB( qv, (&bmh.w.dib.biXPelsPerMeter) );
    qv = QVSkipQGB( qv, (&bmh.w.dib.biYPelsPerMeter) );
    qv = QVSkipQGA( qv, (&bmh.w.dib.biPlanes) );
    qv = QVSkipQGA( qv, (&bmh.w.dib.biBitCount) );

    qv = QVSkipQGB( qv, (&bmh.w.dib.biWidth) );
    qv = QVSkipQGB( qv, (&bmh.w.dib.biHeight) );
    qv = QVSkipQGB( qv, (&bmh.w.dib.biClrUsed) );
    qv = QVSkipQGB( qv, (&bmh.w.dib.biClrImportant) );

    qv = QVSkipQGB( qv, (&bmh.lcbSizeBits) );
    qv = QVSkipQGB( qv, (&bmh.lcbSizeExtra) );

    bmh.lcbOffsetBits = *((DWORD FAR *) qv);
    qv = RFromRCb( qv, sizeof( DWORD ));
    bmh.lcbOffsetExtra = *((DWORD FAR *) qv);
    qv = RFromRCb( qv, sizeof( DWORD ));

    /* Fix up constant fields in DIB structure: */
    bmh.w.dib.biSize = cbFixNum;
    bmh.w.dib.biCompression = 0L;
    bmh.w.dib.biSizeImage = 0L;

    /* Determine size of bitmap header plus all data */
    if (bmh.fCompressed)
      lcbBits = LAlignLong (bmh.w.dib.biWidth * bmh.w.dib.biBitCount) *
                bmh.w.dib.biHeight;

//      lcbBits = bmh.w.dib.biPlanes * bmh.w.dib.biHeight *
//        (bmh.w.dib.biBitCount * bmh.w.dib.biWidth / 8 + 5);
    else /* +5 is a fudge factor for possible alignment ^ */
      lcbBits = bmh.lcbSizeBits;

    hbmh = GhAlloc( GMEM_MOVEABLE, LcbSizeQbmh( &bmh ) + lcbBits
                    + bmh.lcbSizeExtra );
    if (hbmh == hNil)
      return hbmhOOM;
    qbmh = QLockGh( hbmh );
    AssertF( qbmh != qNil );

    /* Copy header and color table: */
    QvCopy( qbmh, &bmh, (LONG) sizeof( BMH ) - 2 * sizeof( RGBQUAD ) );
    QvCopy( qbmh->rgrgb, qv, sizeof( RGBQUAD ) * bmh.w.dib.biClrUsed );

    /* Copy bits, decompressing if necessary: */
    qbmh->lcbOffsetBits = LcbSizeQbmh( qbmh );
    if (bmh.fCompressed == BMH_COMPRESS_30)
      {
      qbmh->lcbSizeBits = LcbUncompressHb( qbBase + bmh.lcbOffsetBits,
        QFromQCb( qbmh, qbmh->lcbOffsetBits ), bmh.lcbSizeBits );
      AssertF( qbmh->lcbSizeBits <= lcbBits );
      }
    else if (bmh.fCompressed == BMH_COMPRESS_ZECK)
      {
      qbmh->lcbSizeBits = LcbUncompressZeck(
        RFromRCb (qbBase, bmh.lcbOffsetBits),
        RFromRCb (qbmh, qbmh->lcbOffsetBits), bmh.lcbSizeBits );
      AssertF( qbmh->lcbSizeBits <= lcbBits );
      }
    else
      QvCopy( QFromQCb( qbmh, qbmh->lcbOffsetBits ),
              qbBase + bmh.lcbOffsetBits,
              bmh.lcbSizeBits );
    qbmh->fCompressed = BMH_COMPRESS_NONE;  // bits are no longer compressed

    /* Copy extra info: */
    qbmh->lcbOffsetExtra = qbmh->lcbOffsetBits + qbmh->lcbSizeBits;
    QvCopy (RFromRCb (qbmh, qbmh->lcbOffsetExtra),
            RFromRCb (qbBase, bmh.lcbOffsetExtra), bmh.lcbSizeExtra );
    break;
  
  case bmWmetafile:
    qv = QVSkipQGA( qv, (&bmh.w.mf.mm) );
    bmh.w.mf.xExt = *(int FAR *) qv;
    qv = RFromRCb( qv, sizeof( int ) );
    bmh.w.mf.yExt = *(int FAR *) qv;
    qv = RFromRCb( qv, sizeof( int ) );

    qv = QVSkipQGB( qv, &lcbUncompressedBits );
    qv = QVSkipQGB( qv, (&bmh.lcbSizeBits) );
    qv = QVSkipQGB( qv, (&bmh.lcbSizeExtra) );

    bmh.lcbOffsetBits = *((DWORD FAR *) qv);
    qv = RFromRCb( qv, sizeof( DWORD ));
    bmh.lcbOffsetExtra = *((DWORD FAR *) qv);
    qv = RFromRCb( qv, sizeof( DWORD ));

    hbmh = GhAlloc( GMEM_MOVEABLE, LSizeOf( BMH ) + bmh.lcbSizeExtra );
    if (hbmh == hNil)
      return hbmhOOM;
    qbmh = QLockGh( hbmh );
    AssertF( qbmh != qNil );

    *qbmh = bmh;
    qbmh->lcbOffsetExtra = LSizeOf( BMH );
    QvCopy( RFromRCb( qbmh, qbmh->lcbOffsetExtra ),
            RFromRCb( qbBase, bmh.lcbOffsetExtra ), bmh.lcbSizeExtra );

    qbmh->w.mf.hMF = HmfAlloc( GMEM_MOVEABLE, lcbUncompressedBits );
    if (qbmh->w.mf.hMF == hNil)
      {
      UnlockGh( hbmh );
      FreeGh( hbmh );
      return hbmhOOM;
      }

    rbDest = QLockHmf (qbmh->w.mf.hMF);
    AssertF( rbDest != rNil );
    switch ( bmh.fCompressed )
      {
    case BMH_COMPRESS_NONE:
      QvCopy (rbDest, QFromQCb (qbBase, bmh.lcbOffsetBits), bmh.lcbSizeBits);
      break;
    case BMH_COMPRESS_30:
      LcbUncompressHb( qbBase + bmh.lcbOffsetBits, rbDest, bmh.lcbSizeBits );
      break;
    case BMH_COMPRESS_ZECK:
      LcbUncompressZeck( QFromQCb (qbBase, bmh.lcbOffsetBits), rbDest,
       bmh.lcbSizeBits );
      break;
    default:
      AssertF( fFalse );
      }
    UnlockHmf (qbmh->w.mf.hMF);

    // Invalidate this field, as the bits are in a separate handle:
    qbmh->lcbOffsetBits = 0L;

    qbmh->lcbSizeBits = lcbUncompressedBits;
    qbmh->fCompressed = BMH_COMPRESS_NONE;

    break;

  default:
    return hbmhInvalid;
    }

  UnlockGh( hbmh );
  return hbmh;
  }



/***************************************************************************
 *
 -  Name:        FreeHbmh
 -
 *  Purpose:
 *    This function frees a bitmap handle, whether it was created in
 *  FWritePbitmap() or HbmhExpandQv().  In the first case, metafile
 *  bits will be stored at the end of the bitmap handle, while in
 *  the second case, they will be stored in a separate handle.
 *
 *  Arguments:
 *    hbmh -- handle to a bitmap.
 *
 *  Returns:
 *    nothing.
 *
 ***************************************************************************/
void FreeHbmh( hbmh )
HBMH hbmh;
  {
  QBMH qbmh;

  AssertF( hbmh );

  qbmh = QLockGh( hbmh );

  if (qbmh)
    {
    /*------------------------------------------------------------*\
    | The bmh has not been discarded.
    \*------------------------------------------------------------*/
    if ( qbmh->bmFormat == bmWmetafile && qbmh->lcbOffsetBits == 0L )
      {
      /*------------------------------------------------------------*\
      | Get rid of the current description of the metafile.
      \*------------------------------------------------------------*/
      if ( qbmh->w.mf.hMF != hNil )
        FreeHmf( qbmh->w.mf.hMF );
      }

    UnlockGh( hbmh );
    }

  FreeGh( hbmh );
  }


/***************************************************************************
 *
 -  Name        LcbCompressHb
 -
 *  Purpose
 *    Compresses bitmap bits using RLE.
 *
 *  Arguments
 *    hbSrc:     Huge pointer to source bits.
 *    hbDest:    Huge pointer to destination bits.
 *    lcbSrc:    Number of bytes in source.
 *
 *  Returns
 *    Number of bytes in the destination.  Guaranteed not to be
 *  more than 128/127 times lcbSrc.
 *
 *  +++
 *
 *  Notes
 *    This function is used by bmconv, hc, and shed, but not by 
 *  winhelp.
 *    Also, until LcbDiffHb is written to work correctly, this 
 *  function will not work in protect mode with bitmaps over 64K.
 *
 ***************************************************************************/
_section(io)
LONG LcbCompressHb( hbSrc, hbDest, lcbSrc )
BYTE HUGE * hbSrc;
BYTE HUGE * hbDest;
LONG lcbSrc;
{
  BYTE HUGE * hbStart;
  LONG lcbRun, lcb;
  BYTE ch;

  hbStart = hbDest;

  while (lcbSrc > 0)
  {
    /* Find next run of dissimilar bytes: */
    lcbRun = 0;
    if (lcbSrc <= 2)
      lcbRun = lcbSrc;
    else
      while ( hbSrc[lcbRun] != hbSrc[lcbRun + 1] ||
              hbSrc[lcbRun] != hbSrc[lcbRun + 2] )
        if (++lcbRun >= lcbSrc - 2)
        {
          lcbRun = lcbSrc;
          break;
        }

    lcbSrc -= lcbRun;

    /* Output run of dissimilar bytes: */
    while (lcbRun > 0)
    {
      lcb = MIN( lcbRun, cbMaxRun );
      *hbDest++ = (BYTE) ((ULONG) lcb | fRLEBit);
      lcbRun -= lcb;
      while (lcb-- > 0)
        *hbDest++ = *hbSrc++;
    }

    if (lcbSrc == 0)
      break;

    /* Find next run of identical bytes: */
    ch = *hbSrc;
    lcbRun = 1;
    while (lcbRun < lcbSrc && ch == hbSrc[lcbRun])
      lcbRun++;
    
    lcbSrc -= lcbRun;
    hbSrc += lcbRun;

    /* Output run of identical bytes: */
    while (lcbRun > 0)
    {
      lcb = MIN( lcbRun, cbMaxRun );
      *hbDest++ = (BYTE) lcb;
      *hbDest++ = ch;
      lcbRun -= lcb;
    }
  }

  return LcbDiffHb( hbDest, hbStart );
}



/***************************************************************************
 *
 -  Name        LcbUncompressHb
 -
 *  Purpose
 *    Decompresses the bits in hbSrc.
 *
 *  Arguments
 *    hbSrc:     Huge pointer to compressed bits.
 *    hbDest:    Buffer to copy decompressed bits to.
 *    lcbSrc:    Number of bytes in hbSrc.
 *
 *  Returns
 *    Number of bytes copied to hbDest.  This can only be used for
 *  real mode error checking, as the maximum size of hbDest must
 *  be determined before decompression.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
_section(runtime)
LONG LcbUncompressHb( hbSrc, hbDest, lcbSrc )
BYTE HUGE * hbSrc;
BYTE HUGE * hbDest;
LONG lcbSrc;
{
  BYTE HUGE * hbStart;
  WORD cbRun;
  BYTE ch;

  hbStart = hbDest;

  while (lcbSrc-- > 0)
  {
    cbRun = *hbSrc++;
    if (cbRun & fRLEBit)
    {
      cbRun -= fRLEBit;
      lcbSrc -= cbRun;
      while (cbRun-- > 0)
        *hbDest++ = *hbSrc++;
    }
    else
    {
      ch = *hbSrc++;
      while (cbRun-- > 0)
        *hbDest++ = ch;
      lcbSrc--;
    }
  }

  return LcbDiffHb( hbDest, hbStart );
}



/***************************************************************************
 *
 -  Name        LcbOldUncompressHb
 -
 *  Purpose
 *    This function is used only to decompress Help 2.5 bitmaps.
 *
 *  Arguments
 *    hbSrc:     Huge pointer to source bits.
 *    hbDest:    Huge pointer to beginning of destination buffer.
 *    lcbSrc:    Number of compressed bytes in source.
 *    lcbDest:   Size of destination buffer.
 *
 *  Returns
 *    Actual number of bytes copied to destination buffer, or -1 if
 *  buffer is too small.
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/
_section(io)
LONG LcbOldUncompressHb( hbSrc, hbDest, lcbSrc, lcbDest )
BYTE HUGE * hbSrc;
BYTE HUGE * hbDest;
LONG lcbSrc;
LONG lcbDest;
{
  BYTE HUGE * hbStart;
  WORD cbRun;
  BYTE ch;

  /* Move pointers to the end of the buffers: */
  hbSrc += lcbSrc;
  hbDest += lcbDest;
  hbStart = hbDest;

  while (lcbSrc-- > 0)
  {
    cbRun = *(--hbSrc);
    lcbDest -= (cbRun & ~fRLEBit);
    if (lcbDest < 0)
      return -1;

    if (cbRun & fRLEBit)
    {
      cbRun -= fRLEBit;
      lcbSrc -= cbRun;
      while (cbRun-- > 0)
        *(--hbDest) = *(--hbSrc);
    }
    else
    {
      ch = *(--hbSrc);
      while (cbRun-- > 0)
        *(--hbDest) = ch;
      lcbSrc--;
    }
  }

  return LcbDiffHb( hbStart, hbDest );
}
