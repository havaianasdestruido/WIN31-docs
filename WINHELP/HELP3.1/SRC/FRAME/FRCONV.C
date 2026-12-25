/*-------------------------------------------------------------------------
| frconv.c                                                                |
| Microsoft Confidential                                                  |
|                                                                         |
| mattb 8/8/89                                                            |
|-------------------------------------------------------------------------|
| This file contains predeclarations and definitions for the compressed   |
| data structure management code.                                         |
-------------------------------------------------------------------------*/

/* REVIEW */
#ifdef DOS
#define COMPRESS
#endif
#ifdef OS2
#define COMPRESS
#endif
#define DECOMPRESS

#define H_DE
#define H_MEM
#define H_ASSERT
#define H_OBJECTS
#define H_FRCONV
#define H_FRCHECK
#include <help.h>

/*-------------------------------------------------------------------------
| The compressed data structures are used to reduce the size of our help  |
| files.  We use six basic kinds:                                         |
|    Type     Input value     Storage size      Min         Max           |
|    GA       unsigned int    1 or 2 bytes      0           7FFF          |
|    GB       unsigned long   2 or 4 bytes      0           7FFFFFFF      |
|    GC       unsigned long   3 bytes           0           FFFFFF        |
|    GD       signed int      1 or 2 bytes      C000        3FFF          |
|    GE       signed long     2 or 4 bytes      C0000000    3FFFFFFF      |
|    GF       signed long     3 bytes           C00000      3FFFFF        |
|                                                                         |
| For more details, set the compressed data structures document.          |
|                                                                         |
| There are two kinds of procedures here: compression procedures and      |
| decompression procedures.  Only the decompression procedures will be    |
| generated unless COMPRESS is defined.                                   |
|                                                                         |
| Procedures in this file rely on data structure checkers elsewhere in    |
| help.                                                                   |
-------------------------------------------------------------------------*/


#ifdef COMPRESS
/*-------------------------------------------------------------------------
| CbPackMOPG(qmopg, qv)                                                   |
|                                                                         |
| Purpose:  Compresses an MOPG data structure.                            |
-------------------------------------------------------------------------*/
INT PASCAL CbPackMOPG(qmopg, qv)
QMOPG qmopg;
QV qv;
{
  MPFG mpfg;
  QV qvFirst = qv;
  INT iTab;
#ifdef DEBUG
  DE de;
  MOPG mopgTest;
#endif /* DEBUG */

  FVerifyQMOPG(qmopg);

#ifdef DEBUG
  de.wXAspectMul = de.wXAspectDiv = de.wYAspectMul = de.wYAspectDiv = 1;
#endif
#ifdef MAGIC
  *((QB)qv) = qmopg->bMagic;
  qv = (((QB)qv) + 1);
  Assert(qmopg->bMagic == bMagicMOPG);
#endif /* MAGIC */

  /* REVIEW: How do we handle funny booleans? */
  mpfg.fStyle = (qmopg->fStyle != fFalse);
  Assert(!mpfg.fStyle);
  mpfg.rgf.fMoreFlags = (qmopg->fMoreFlags != fFalse);
  Assert(!mpfg.rgf.fMoreFlags);
  mpfg.rgf.fBoxed = (qmopg->fBoxed != fFalse);
  mpfg.rgf.fSpaceOver = (qmopg->ySpaceOver != 0);
  mpfg.rgf.fSpaceUnder = (qmopg->ySpaceUnder != 0);
  mpfg.rgf.fLineSpacing = (qmopg->yLineSpacing != 0);
  mpfg.rgf.fLeftIndent = (qmopg->xLeftIndent != 0);
  mpfg.rgf.fRightIndent = (qmopg->xRightIndent != 0);
  mpfg.rgf.fFirstIndent = (qmopg->xFirstIndent != 0);
  mpfg.rgf.fTabSpacing = (qmopg->xTabSpacing != 0);
  mpfg.rgf.fTabs = (qmopg->cTabs != 0);
  mpfg.rgf.wJustify = qmopg->wJustify;
  mpfg.rgf.fSingleLine = qmopg->fSingleLine;

  qv = QVMakeQGE(qmopg->libText, qv);
  *((QMPFG)qv) = mpfg;
  qv = (((QMPFG)qv) + 1);
  if (mpfg.rgf.fMoreFlags)
    qv = QVMakeQGE(qmopg->lMoreFlags, qv);
  if (mpfg.rgf.fSpaceOver)
    qv = QVMakeQGD(qmopg->ySpaceOver, qv);
  if (mpfg.rgf.fSpaceUnder)
    qv = QVMakeQGD(qmopg->ySpaceUnder, qv);
  if (mpfg.rgf.fLineSpacing)
    qv = QVMakeQGD(qmopg->yLineSpacing, qv);
  if (mpfg.rgf.fLeftIndent)
    qv = QVMakeQGD(qmopg->xLeftIndent, qv);
  if (mpfg.rgf.fRightIndent)
    qv = QVMakeQGD(qmopg->xRightIndent, qv);
  if (mpfg.rgf.fFirstIndent)
    qv = QVMakeQGD(qmopg->xFirstIndent, qv);
  if (mpfg.rgf.fTabSpacing)
    qv = QVMakeQGD(qmopg->xTabSpacing, qv);
  if (mpfg.rgf.fBoxed)
    {
    *((QMBOX)qv) = qmopg->mbox;
    qv = (((QMBOX)qv) + 1);
    }
  if (mpfg.rgf.fTabs)
    qv = QVMakeQGD(qmopg->cTabs, qv);
  for (iTab = 0; iTab < qmopg->cTabs; iTab++)
    {
    Assert(qmopg->rgtab[iTab].x >= 0);
    Assert(qmopg->rgtab[iTab].wType >= wTabTypeLeft);
    Assert(qmopg->rgtab[iTab].wType <= wTabTypeMost);
    if (qmopg->rgtab[iTab].wType == wTabTypeLeft)
      qv = QVMakeQGA(qmopg->rgtab[iTab].x, qv);
    else
      {
      qv = QVMakeQGA((qmopg->rgtab[iTab].x | 0x4000), qv);
      qv = QVMakeQGA(qmopg->rgtab[iTab].wType, qv);
      }
    }

#ifdef DEBUG
  Assert(CbUnpackMOPG((QDE)&de, (QMOPG)&mopgTest, qvFirst)
    == (INT) ((QB)qv - (QB)qvFirst));
#ifdef MAGIC
  Assert(mopgTest.bMagic == qmopg->bMagic);
#endif
  Assert(mopgTest.libText == qmopg->libText);
  if (mopgTest.fStyle)
    Assert(qmopg->fStyle);
  else
    Assert(!qmopg->fStyle);
  if (mopgTest.fMoreFlags)
    Assert(qmopg->fMoreFlags);
  else
    Assert(!qmopg->fMoreFlags);
  if (mopgTest.fBoxed)
    Assert(qmopg->fBoxed);
  else
    Assert(!qmopg->fBoxed);
  Assert(mopgTest.wJustify == qmopg->wJustify);
  Assert(mopgTest.fSingleLine == qmopg->fSingleLine);
  if (qmopg->fMoreFlags)
    Assert(mopgTest.lMoreFlags == qmopg->lMoreFlags);
  Assert(mopgTest.ySpaceOver == qmopg->ySpaceOver);
  Assert(mopgTest.ySpaceUnder == qmopg->ySpaceUnder);
  Assert(mopgTest.yLineSpacing == qmopg->yLineSpacing);
  Assert(mopgTest.xLeftIndent == qmopg->xLeftIndent);
  Assert(mopgTest.xRightIndent == qmopg->xRightIndent);
  Assert(mopgTest.xFirstIndent == qmopg->xFirstIndent);
  if (qmopg->xTabSpacing == 0)
    Assert(mopgTest.xTabSpacing == 72); /* REVIEW */
  else
    Assert(mopgTest.xTabSpacing == qmopg->xTabSpacing);
  Assert(mopgTest.cTabs == qmopg->cTabs);
  for (iTab = 0; iTab < qmopg->cTabs; iTab++)
    {
    Assert(mopgTest.rgtab[iTab].x == qmopg->rgtab[iTab].x);
    Assert(mopgTest.rgtab[iTab].wType == qmopg->rgtab[iTab].wType);
    }
#endif /* DEBUG */

  return((INT) ((QB)qv - (QB)qvFirst));
}

#endif /* COMPRESS */

#ifdef DECOMPRESS
/*-------------------------------------------------------------------------
| CbUnpackMOPG(qde, qmopg, qv)                                            |
|                                                                         |
| Purpose:  Unpacks an MOPG data structure.                               |
-------------------------------------------------------------------------*/
INT PASCAL CbUnpackMOPG(qde, qmopg, qv)
QDE qde;
QMOPG qmopg;
QV qv;
{
  QV qvFirst = qv;
  MPFG mpfg;
  INT iTab;

#ifdef MAGIC
  qmopg->bMagic = *((QB)qv);
  qv = (((QB)qv) + 1);
  Assert(qmopg->bMagic == bMagicMOPG);
#endif /* DEBUG */

  qv = QVSkipQGE(qv, (QL)&qmopg->libText);

  mpfg = *((QMPFG)qv);
  qv = (((QMPFG)qv) + 1);

  /* REVIEW */
  qmopg->fStyle = mpfg.fStyle;
  Assert(!qmopg->fStyle);
  qmopg->fMoreFlags = mpfg.rgf.fMoreFlags;
  Assert(!qmopg->fMoreFlags);
  qmopg->fBoxed = mpfg.rgf.fBoxed;
  qmopg->wJustify = mpfg.rgf.wJustify;
  qmopg->fSingleLine = mpfg.rgf.fSingleLine;

  if (mpfg.rgf.fMoreFlags)
    qv = QVSkipQGE(qv, (QL)&qmopg->lMoreFlags);
  else
    qmopg->lMoreFlags = 0;

  if (mpfg.rgf.fSpaceOver)
    {
    qv = QVSkipQGD(qv, (QI)&qmopg->ySpaceOver);
    qmopg->ySpaceOver = YPixelsFromPoints(qde, qmopg->ySpaceOver);
    }
  else
    qmopg->ySpaceOver = 0;

  if (mpfg.rgf.fSpaceUnder)
    {
    qv = QVSkipQGD(qv, (QI)&qmopg->ySpaceUnder);
    qmopg->ySpaceUnder = YPixelsFromPoints(qde, qmopg->ySpaceUnder);
    }
  else
    qmopg->ySpaceUnder = 0;

  if (mpfg.rgf.fLineSpacing)
    {
    qv = QVSkipQGD(qv, (QI)&qmopg->yLineSpacing);
    qmopg->yLineSpacing = YPixelsFromPoints(qde, qmopg->yLineSpacing);
    }
  else
    qmopg->yLineSpacing = 0;

  if (mpfg.rgf.fLeftIndent)
    {
    qv = QVSkipQGD(qv, (QI)&qmopg->xLeftIndent);
    qmopg->xLeftIndent = XPixelsFromPoints(qde, qmopg->xLeftIndent);
    }
  else
    qmopg->xLeftIndent = 0;

  if (mpfg.rgf.fRightIndent)
    {
    qv = QVSkipQGD(qv, (QI)&qmopg->xRightIndent);
    qmopg->xRightIndent = XPixelsFromPoints(qde, qmopg->xRightIndent);
    }
  else
    qmopg->xRightIndent = 0;

  if (mpfg.rgf.fFirstIndent)
    {
    qv = QVSkipQGD(qv, (QI)&qmopg->xFirstIndent);
    qmopg->xFirstIndent = XPixelsFromPoints(qde, qmopg->xFirstIndent);
    }
  else
    qmopg->xFirstIndent = 0;

  if (mpfg.rgf.fTabSpacing)
    qv = QVSkipQGD(qv, (QI)&qmopg->xTabSpacing);
  else
    qmopg->xTabSpacing = 72;
  qmopg->xTabSpacing = XPixelsFromPoints(qde, qmopg->xTabSpacing);

  if (mpfg.rgf.fBoxed)
    {
    qmopg->mbox = *((QMBOX)qv);
    qv = (((QMBOX)qv) + 1);
    }

  if (mpfg.rgf.fTabs)
    qv = QVSkipQGD(qv, (QI)&qmopg->cTabs);
  else
    qmopg->cTabs = 0;

  for (iTab = 0; iTab < qmopg->cTabs; iTab++)
    {
    qv = QVSkipQGA(qv, (QI)&qmopg->rgtab[iTab].x);
    if (qmopg->rgtab[iTab].x & 0x4000)
      qv = QVSkipQGA(qv, (QI)&qmopg->rgtab[iTab].wType);
    else
      qmopg->rgtab[iTab].wType = wTabTypeLeft;
    qmopg->rgtab[iTab].x = qmopg->rgtab[iTab].x & 0xBFFF;
    qmopg->rgtab[iTab].x = XPixelsFromPoints(qde, qmopg->rgtab[iTab].x);
    }

  FVerifyQMOPG(qmopg);

  return((INT) ((QB)qv - (QB)qvFirst));
}
#endif

#ifdef COMPRESS
/*-------------------------------------------------------------------------
| CbPackMOBJ(qmobj, qv)                                                   |
|                                                                         |
| Purpose:  Pack an MOBJ data structure.                                  |
-------------------------------------------------------------------------*/
INT PASCAL CbPackMOBJ(qmobj, qv)
QMOBJ qmobj;
QV qv;
{
  QV qvFirst = qv;
#ifdef DEBUG
  MOBJ mobjTest;
#endif /* DEBUG */

  /* Topic MOBJs are not packed, because they need to be back-patched
   * with the topic size. */
  if (qmobj->bType == bTypeTopic || qmobj->bType == bTypeTopicCounted)
    {
    *((QMOBJ)qv) = *qmobj;

    qv = ((QMOBJ) qv) + 1;

    /* Uncounted topics do not contain the last field, wObjInfo. */
    if (qmobj->bType <= MAX_UNCOUNTED_OBJ_TYPE)
      qv = ((QB) qv) - sizeof( WORD );

    return((INT) ((QB)qv - (QB)qvFirst));
    }

#ifdef MAGIC
  *((QB)qv) = qmobj->bMagic;
  qv = (((QB)qv) + 1);
  Assert(qmobj->bMagic == bMagicMOBJ);
  Assert(qmobj->lcbSize >= 0);
#endif /* DEBUG */
  *((QB)qv) = qmobj->bType;
  qv = (((QB)qv) + 1);
  qv = QVMakeQGE(qmobj->lcbSize, qv);
  if (qmobj->bType > MAX_UNCOUNTED_OBJ_TYPE)
    qv = QVMakeQGA(qmobj->wObjInfo, qv);

#ifdef DEBUG
  Assert(CbUnpackMOBJ((QMOBJ)&mobjTest, qvFirst) == (INT) ((QB)qv - (QB)qvFirst));
  Assert(mobjTest.bType == qmobj->bType);
  Assert(mobjTest.lcbSize == qmobj->lcbSize);
  if (qmobj->bType > MAX_UNCOUNTED_OBJ_TYPE)
    Assert(mobjTest.wObjInfo == qmobj->wObjInfo);
#endif /* DEBUG */
#ifdef MAGIC
  Assert(mobjTest.bMagic == bMagicMOBJ);
#endif /* MAGIC */

  return((INT) ((QB)qv - (QB)qvFirst));
}

#endif

#ifdef DECOMPRESS
/*-------------------------------------------------------------------------
| CbUnpackMOBJ(qmobj, qv)                                                 |
|                                                                         |
| Purpose:  Unpack an MOBJ data structure.                                |
-------------------------------------------------------------------------*/
INT PASCAL CbUnpackMOBJ(qmobj, qv)
QMOBJ qmobj;
QV qv;
{
  QV qvFirst = qv;

#ifdef OLDCODE
  /* Topic FCs are not packed, because the topic size needs to be
   * backpatched by the compiler. */
  if (((QMOBJ)qv)->bType == bTypeTopic ||
      ((QMOBJ)qv)->bType == bTypeTopicCounted )
    {
    *qmobj = *((QMOBJ)qv);
    qv = (((QMOBJ)qv) + 1);

    /* If FC is uncounted, then it doesn't contain the last field in 
     * the MOBJ, and we need to set wObjInfo to 0.
     */
    if (qmobj->bType <= MAX_UNCOUNTED_OBJ_TYPE)
      {
      qmobj->wObjInfo = 0;
      qv = ((QB) qv) - sizeof( WORD );
      }
    return((INT) ((QB)qv - (QB)qvFirst));
    }
#endif /* OLDCODE */

  /* Topic FCs are not packed, because the topic size needs to be
   * backpatched by the compiler.
   */
  if (((QMOBJ)qv)->bType == bTypeTopic ||
      ((QMOBJ)qv)->bType == bTypeTopicCounted)
    {
    qmobj->bType = *((QB)qv);
    qv = (((QB)qv) + 1);
    qmobj->lcbSize = *((QL)qv);
    qv = (((QL)qv) + 1);
    /* If FC is uncounted, then it doesn't contain the last field in 
     * the MOBJ, and we need to set wObjInfo to 0.  Note that
     * we cannot simply copy the MOBJ structure because it is longer
     * in Help 3.5: the MOBJ for a Help 3.0 file (and any structure
     * in general) may happen right at the end of a segment. (See H3.5 739)
     */
    if (qmobj->bType == bTypeTopicCounted)
      {
      qmobj->wObjInfo = *((QW)qv);
      qv = (((QW)qv) + 1);
      }
    else
      qmobj->wObjInfo = 0;
    return ((INT)((QB)qv - (QB)qvFirst));
    }

#ifdef MAGIC
  qmobj->bMagic = *((QB)qv);
  qv = (((QB)qv) + 1);
  Assert(qmobj->bMagic == bMagicMOBJ);
#endif /* DEBUG */

  qmobj->bType = *((QB)qv);
  qv = (((QB)qv) + 1);
  qv = QVSkipQGE(qv, (QL)&qmobj->lcbSize);
  Assert(qmobj->lcbSize >= 0);

  if (qmobj->bType > MAX_UNCOUNTED_OBJ_TYPE)
    qv = QVSkipQGA(qv, (QW)&qmobj->wObjInfo);
  else
    qmobj->wObjInfo = 0;

  return((INT) ((QB)qv - (QB)qvFirst));
}

#endif

#ifdef COMPRESS
/*-------------------------------------------------------------------------
| CbPackMTOP(qmtop, qv)                                                   |
|                                                                         |
| Purpose:  Compresses an MTOP data structure.                            |
-------------------------------------------------------------------------*/
#if 0  // no longer used w/ 3.5

INT PASCAL CbPackMTOP(qmtop, qv)
QMTOP qmtop;
QV qv;
{
  MFTP mftp;
  QV qvFirst = qv;
#ifdef DEBUG
  MTOP mtopTest;
#endif /* DEBUG */

  /* !!!!! WARNING !!!!! 
   *   If the fMoreFlags bit ever gets set, then we
   *   will have to change the logic in hc\nextlist.c, where
   *   it assumes a constant offset to next.pa and 
   *   prev.pa.
   */
  mftp.fMoreFlags = fFalse;
  mftp.fNextPrev = 1; //(qmtop->next.addr != addrNil) ||
		      //(qmtop->prev.addr != addrNil) ;
  mftp.fTopicNo = fTrue;

  mftp.fHasNSR = 1; //(qmtop->vaNSR.dword != 0L);
  mftp.fHasSR  = 1; //(qmtop->vaSR.dword  != 0L);
  mftp.fHasNextSeqTopic  = 1; //(qmtop->vaNextSeqTopic.dword != 0L);
  mftp.fUnused = 0;

#ifdef MAGIC
  * (QB) qv = bMagicMTOP;
  qv = ((QB) qv) + 1;
#endif

  * (QMFTP) qv = mftp;
  qv = ((QMFTP) qv) + 1;
  if (mftp.fNextPrev)
    {
    * (QL) qv = qmtop->prev.addr;
    qv = ((QL) qv) + 1;
    * (QL) qv = qmtop->next.addr;
    qv = ((QL) qv) + 1;
    }

  if (mftp.fHasNSR)
    {
    * (QL) qv = qmtop->vaNSR.dword;
    qv = ((QL) qv) + 1;
    }
  if (mftp.fHasSR)
    {
    * (QL) qv = qmtop->vaSR.dword;
    qv = ((QL) qv) + 1;
    }
  if (mftp.fHasNextSeqTopic )
    {
    * (QL) qv = qmtop->vaNextSeqTopic.dword;
    qv = ((QL) qv) + 1;
    }

  if (mftp.fTopicNo)
      qv = QVMakeQGB(qmtop->lTopicNo, qv);

#ifdef DEBUG
  { VA vaDummy;
  Assert(CbUnpackMTOP((QMTOP)&mtopTest, qvFirst, wVersion3_5,vaDummy,0,0)
    == (INT) ((QB)qv - (QB)qvFirst));
  Assert( mtopTest.prev.addr == qmtop->prev.addr );
  Assert( mtopTest.next.addr == qmtop->next.addr );
  Assert( mtopTest.lTopicNo == qmtop->lTopicNo );
  Assert( mtopTest.vaNSR.dword == qmtop->vaNSR.dword );
  Assert( mtopTest.vaSR.dword == qmtop->vaSR.dword );
  Assert( mtopTest.vaNextSeqTopic.dword == qmtop->vaNextSeqTopic.dword );
  }
#ifdef MAGIC
  AssertF( mtopTest.bMagic == bMagicMTOP );
#endif /* MAGIC */
#endif /* DEBUG */

  return((INT) ((QB)qv - (QB)qvFirst));
}
#endif

#endif /* COMPRESS */

#ifdef DECOMPRESS
/*-------------------------------------------------------------------------
| CbUnpackMTOP(qmtop, qv, wHelpVer)                                       |
|                                                                         |
| Purpose:  Unpacks an MTOP data structure.                               |
-------------------------------------------------------------------------*/
INT PASCAL CbUnpackMTOP(qmtop, qv, wHelpVer, vaTopic, lcbTopic, vaPostTopicFC, lcbTopicFC)
QMTOP qmtop;
QV qv;
WORD wHelpVer;
VA vaTopic;
ULONG lcbTopic;
VA vaPostTopicFC;
ULONG lcbTopicFC;
{
  QV qvFirst = qv;

  if (wHelpVer == wVersion3_0)
    {
    /* In Help 3.0, FCLs were int's cast to signed longs.  Scary!
     * This is important because itoNil was (WORD) -1, not (LONG) -1.
     */
    qmtop->prev.ito = * ((QI) qv);
    qv = ((QL) qv) + 1;
    qmtop->next.ito = * ((QI) qv);
    qv = ((QL) qv) + 1;
    AssertF( itoNil == -1L); /* If this changes, we need to add some code *
                              * here to translate                         */
    qmtop->lTopicNo = -1;   /* REVIEW: We really need a topic number type */

    // Must manufacture the new 3.5 VA fields:
    // If the topic FC is the last FC in a block, and there is padding
    // between it and the end of the block, vaTopic + lcbTopic
    // will be #paddingbytes too small, but the scrollbar code should
    // handle this.
    //
    // In the case that there is no next sequential topic, we manufacture
    // an address by adding the length of the topic FC to the VA of the
    // topic FC.
    //
    OffsetToVA30( &(qmtop->vaNextSeqTopic), VAToOffset30(&vaTopic) + lcbTopic);
    qmtop->vaNSR.dword    = vaNil;
    if (vaPostTopicFC.dword != vaNil)
      qmtop->vaSR = vaPostTopicFC;
    else
      OffsetToVA30( &(qmtop->vaSR), VAToOffset30(&vaTopic) + lcbTopicFC);

    return((INT) ((QB)qv - (QB)qvFirst));
    }

  // No Packing with 3.5 -- just copy it whole-hog:
  *qmtop = *(QMTOP)qv;
  return( sizeof( MTOP ) );

#if 0
#ifdef MAGIC
  qmtop->bMagic = * (QB) qv;
  qv = ((QB) qv) + 1;
  AssertF( qmtop->bMagic == bMagicMTOP );
#endif /* MAGIC */

  mftp = *((QMFTP)qv);
  qv = (((QMFTP)qv) + 1);

  if (mftp.fMoreFlags)
    qv = QVSkipQGE(qv, (QL)&lMoreFlags);
  else
    lMoreFlags = 0L;

  if (mftp.fNextPrev)
    {
    qmtop->prev.addr = * ((QL) qv);
    qv = ((QL) qv) + 1;
    qmtop->next.addr = * ((QL) qv);
    qv = ((QL) qv) + 1;
    }
  else
    qmtop->prev.addr = qmtoJp->next.addr = addrNil;

  if( mftp.fHasNSR ) {
    qmtop->vaNSR = *((QVA)qv);
    qv = ((QVA)qv) + 1;
  }
  else {
    qmtop->vaNSR.dword = vaNil;
  }
  if( mftp.fHasSR ) {
    qmtop->vaSR = *((QVA)qv);
    qv = ((QVA)qv) + 1;
  }
  else {
    qmtop->vaSR.dword = vaNil;
  }
  if( mftp.fHasNextSeqTopic ) {
    qmtop->vaNextSeqTopic = *((QVA)qv);
    qv = ((QVA)qv) + 1;
  }
  else {
    qmtop->vaNextSeqTopic.dword = vaNil; AssertF( 0 );// should not reach.
  }

  if (mftp.fTopicNo)
    qv = QVSkipQGB(qv, (QL)&qmtop->lTopicNo);
  else
    qmtop->lTopicNo = -1;

  return((INT) ((QB)qv - (QB)qvFirst));
#endif
}
#endif /* DECOMPRESS */
