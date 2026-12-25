/*****************************************************************************
*                                                                            *
*  ADDRESS.C                                                                 *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990, 1991.                           *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  The module intent goes here.                                              *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*  This is where testing notes goes.  Put stuff like Known Bugs here.        *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  KevynCT                                                   *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:  --/--/--                                        *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created 07/07/90 by KevynCT
*
*  90/11/04   Tomsn      Use new VA address type (enabling zeck compression)
*  90/11/26   Tomsn      Blocks are now 4K, Use 3.0 specific macro
*                         AddressToVA30() when performing address translation.
*  90/11/90   RobertBu   #ifdef'ed out a dead routine
*  90/12/03   LeoN       PDB changes
*  91/01/28   LeoN       Add FixUpBlock
*  91/01/30   Maha       VA nameless stuct named.
*  02/01/91   JohnSc     new comment header; fixed version logic to test for
*                        ver != wVersion3_0 rather than ver == wVersion3_5
*
*****************************************************************************/

#define H_ASSERT
#define H_ADDRESS
#define H_OBJECTS
#define H_FS
#define H_FCM
#define H_COMPRESS
#define H_FRCONV
#include <help.h>
#include "fcpriv.h"
#include "adrspriv.h"

_subsystem( ADDRESS );

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

/* REVIEW: private functions */

PRIVATE RC RcResolveQLA(QLA, QDE);
PRIVATE RC RcScanBlockOffset(QDE, GH, ULONG, DWORD, DWORD, QVA, QOBJRG);

/*--------------------------------------------------------------------------*
 | Public functions                                                         |
 *--------------------------------------------------------------------------*/


VA FAR PASCAL VAFromQLA(qla, qde)
QLA qla;
QDE qde;
  {
  VA vanil;
  vanil.dword = vaNil;
  Assert(FVerifyQLA(qla));
  return ((RcResolveQLA(qla, qde) == rcSuccess) ? qla->mla.va : vanil);
  }

OBJRG FAR PASCAL OBJRGFromQLA(qla, qde)
QLA qla;
QDE qde;
  {
  Assert(FVerifyQLA(qla));
  return ((RcResolveQLA(qla, qde) == rcSuccess) ? qla->mla.objrg : objrgNil);
  }

// Perform 3.0 -> 3.5 addressing translation:

VOID FAR PASCAL TranslateMBHD( QV qvDst, QV qvSrc, WORD wVersion )
{
  QMBHD qmbhdSrc = qvSrc;
  QMBHD qmbhdDst = qvDst;

  if( wVersion != wVersion3_0 )
    {
    *qmbhdDst = *qmbhdSrc;
    }
  else
    {
    OffsetToVA30( &(qmbhdDst->vaFCPPrev), qmbhdSrc->vaFCPPrev.dword );
    OffsetToVA30( &(qmbhdDst->vaFCPNext), qmbhdSrc->vaFCPNext.dword );
    OffsetToVA30( &(qmbhdDst->vaFCPTopic), qmbhdSrc->vaFCPTopic.dword );
    }
}

/***************************************************************************
 *
 -  Name: FixUpBlock
 -
 *  Purpose:
 *    Fixes up the Prev and Next pointers in the in-memory block image
 *    from the MBHD. Once upon a time the compiler would generate the
 *    wrong next and previous pointers in the block header. This routine
 *    is called after calculating the correct values to place them into
 *    the cached block image, so as not to again need recalculation should
 *    the block again be requested while still in memory.
 *
 *  Arguments:
 *    qmbhd     - pointer to MBHD containing the correct Next/Prev info
 *    qbBuf     - pointer to cached block, containing erroneous Next/Prev
 *    wVersion  - version number of the file we're dealing with
 *
 *  Returns:
 *    nothing
 *
 ***************************************************************************/
VOID FAR PASCAL FixUpBlock (
QV      qmbhd,
QV      qbBuf,
WORD    wVersion
) {

  if( wVersion != wVersion3_0 )
    {
    ((QMBHD)qbBuf)->vaFCPPrev = ((QMBHD)qmbhd)->vaFCPPrev;
    ((QMBHD)qbBuf)->vaFCPNext = ((QMBHD)qmbhd)->vaFCPNext;
    }
  else
    {
    ((QMBHD)qbBuf)->vaFCPPrev.dword = VAToOffset30 (&((QMBHD)qmbhd)->vaFCPPrev);
    ((QMBHD)qbBuf)->vaFCPNext.dword = VAToOffset30 (&((QMBHD)qmbhd)->vaFCPNext);
    }
  }


VOID FAR PASCAL TranslateMFCP( QV qvDst, QV qvSrc, VA va, WORD wVersion )
{
  QMFCP qmfcpSrc = qvSrc;
  QMFCP qmfcpDst = qvDst;

  // First copy whole structure to get the non-translated fields:
  *qmfcpDst = *qmfcpSrc;
  if( wVersion != wVersion3_0 ) return;

  OffsetToVA30( &(qmfcpDst->vaPrevFc),
   VAToOffset30(&va) - qmfcpSrc->vaPrevFc.dword );
  OffsetToVA30( &(qmfcpDst->vaNextFc),
   VAToOffset30(&va) + qmfcpSrc->vaNextFc.dword );
}


RC FAR PASCAL RcReadFileQLA(qla, hf, wHelpVersion)
QLA  qla;
HF  hf;
WORD wHelpVersion;
  {
  ULONG fcl;
#ifdef DEBUG
  qla->wMagic = wLAMagic;
#endif
  switch (wHelpVersion)
    {
    case wVersion3_0:
      qla->wVersion = wAdrsVerHelp3_0;
      qla->fSearchMatch = fFalse;
      SetInvalidPA(qla->pa);
      /*
       * Help 3.0 used a LONG called an FCL.  This maps directly
       * to a logical address with FCID = FCL, OBJRG = 0.
       *
       * Which then maps to a VA via the macro OffsetToVA():
       */
      if (LcbReadHf(hf, (QCH)&fcl, (LONG) sizeof(LONG)) != (LONG) sizeof(LONG))
        return RcGetFSError();
      OffsetToVA30( &(qla->mla.va), fcl );
      qla->mla.objrg = 0;
      break;

    case wVersion3_5:
    default:
      /*
       * Help 3.5 (and above) uses a LONG called a PA (Physical Address).
       */
      qla->wVersion = wAdrsVerHelp3_5;
      qla->fSearchMatch = fFalse;
      if (LcbReadHf(hf, (QCH)&qla->pa, (LONG) sizeof(PA)) != (LONG) sizeof(PA))
        return RcGetFSError();
      qla->mla.va.dword  = 0;   // Note: 0 is very magic -- first topic.
      qla->mla.objrg = objrgNil;
      break;
    }

  Assert(FVerifyQLA(qla));
  return rcSuccess;
  }

INT FAR PASCAL CbReadMemQLA(qla, qb, wHelpVersion)
QLA qla;
QB qb;
WORD wHelpVersion;
  {
#ifdef DEBUG
  qla->wMagic = wLAMagic;
#endif
  switch (wHelpVersion)
    {
    case wVersion3_0:
      qla->wVersion = wAdrsVerHelp3_0;
      qla->fSearchMatch = fFalse;
      SetInvalidPA(qla->pa);
      /*
       * Help 3.0 used a LONG called an FCL.  This maps directly
       * to a logical address with FCID = FCL, OBJRG = 0.
       *
       * Which then maps to a VA:
       */
      OffsetToVA30( &qla->mla.va, *(QL)qb );
      qla->mla.objrg = 0;
      break;

    case wVersion3_5:
    default:
      /*
       * Help 3.5 uses a LONG called a PA (Physical Address).
       */
      qla->wVersion = wAdrsVerHelp3_5;
      qla->fSearchMatch = fFalse;
      qla->pa = *(QPA)qb;
      qla->mla.va.dword  = 0;    // Note: zero is special real address
      qla->mla.objrg = objrgNil;
      break;
    }

  Assert(FVerifyQLA(qla));
  return sizeof(PA);
  }

#if 0 // currently unused, -Tom

RC FAR PASCAL RcWriteFileQLA(qla, hf, hfTopic)
QLA qla;
HF  hf;
HF  hfTopic;
  {
  RC  rc;

  Assert(FVerifyQLA(qla));
  switch (qla->wVersion)
    {
    case wAdrsVerHelp3_0:

      /* Convert to a Help 3.5 address */
      if ((rc = RcCreateQLA(qla, qla->mla.va, qla->mla.objrg, hfTopic)) != rcSuccess)
        return rc;
      qla->wVersion = wAdrsVerHelp3_5;
      /* Fall through */

    case wAdrsVerHelp3_5:
    default:
      if (LcbWriteHf(hf, (QV)&qla->pa, (LONG) sizeof(PA)) != (LONG) sizeof(PA))
        return RcGetFSError();
      break;
    }
  return rcSuccess;
  }
#endif
#ifdef DEADROUTINE

/* This is possibly messy.  Writing to memory could fail
 * if something bad happens with the topic file.
 */
INT FAR PASCAL CbWriteMemQLA(qla, qb, qde)
QLA qla;
QB qb;
QDE qde;
  {
  Assert(FVerifyQLA(qla));
  switch (qla->wVersion)
    {
    case wAdrsVerHelp3_0:

      /* Convert to a Help 3.5 address */
      if (RcCreateQLA(qla, qla->mla.va, qla->mla.objrg, qde) != rcSuccess)
        return 0;

      qla->wVersion = wAdrsVerHelp3_5;
      /* Fall through */

    case wAdrsVerHelp3_5:
    default:
      *((QPA)qb) = qla->pa;
      break;
    }
  return sizeof(PA);
  }
#endif

/* REVIEW: returns -1 if LA1 < LA2, 0 if LA1 == LA2, 1 if LA1 > LA2 */
#ifdef NOTUSED
INT FAR PASCAL ICmpQLA(qla1, qla2)
QLA qla1;
QLA qla2;
  {
  INT i;
  LONG dl;

  Assert(FVerifyQLA(qla1));
  Assert(FVerifyQLA(qla2));
  Assert(qla1->wVersion == qla2->wVersion);

  switch (qla1->wVersion)
    {
    case wAdrsVerHelp3_0:
      if (qla1->mla.va.dword == qla2->mla.va.dword)
        i = 0;
      else
        i = (qla1->mla.va.dword > qla2->mla.va.dword) ? 1 : -1;
      break;

    case wAdrsVerHelp3_5:
    default:
      dl = (LONG) (qla1->pa.blknum - qla2->pa.blknum);
      if (dl == (LONG) 0)
        i = ((LONG)(qla1->pa.objoff - qla2->pa.objoff) > 0) ? 1 : -1;
      else
        i = (dl > 0) ? 1 : -1;
      break;
    }

  return i;
  }

#endif /* NOT USED */

RC FAR PASCAL RcCreateQLA(qla, va, objrg, qde)
QLA qla;
VA va;
OBJRG objrg;
QDE qde;
  {
  DWORD dwOffset;
  WORD wErr;
  GH gh;
  RC rc;
  ULONG lcbRead;

  if (QDE_HFTOPIC(qde) == hNil || va.dword == vaNil || objrg == objrgNil)
    return rcBadArg;

  dwOffset = 0L;

  /* REVIEW: error return types? */
  gh = GhFillBuf(qde, va.bf.blknum, &lcbRead, &wErr);
  if (gh == hNil)
    return rcFailure;

  rc = RcScanBlockVA(gh, lcbRead, qNil, va, objrg, &dwOffset, QDE_HHDR(qde).wVersionNo);
  if (rc != rcSuccess)
    {
    return rc;
    }

#ifdef DEBUG
  qla->wMagic = wLAMagic;
#endif
  qla->wVersion = wAdrsVerHelp3_5;
  qla->fSearchMatch = fFalse;
  qla->pa.blknum = va.bf.blknum;
  qla->pa.objoff = dwOffset;
  qla->mla.va = va;
  qla->mla.objrg = objrg;
  Assert(FVerifyQLA(qla));
  return rcSuccess;
  }

/* REVIEW: Non-API public functions.  Perhaps these function go somewhere else */

/* REVIEW: Do the Scan functions belong in the fcmanager? */
/* Takes a block, and given an FC with an FC object space co-ordinate
 * within the block, returns the block object space co-ordinate in qwOffset.
 */
RC FAR PASCAL RcScanBlockVA(gh, lcbRead, qmbhd, va, objrg, qdwOffset, wVersion)
GH gh;
ULONG lcbRead;
QV qmbhd;  // MBHD at head of block, passed in cause a caller mucks w/ it.
VA va;
OBJRG objrg;
QDW qdwOffset;
WORD wVersion;
  {
  DWORD dwCount = (DWORD)0;
  VA    vaCur;
  MOBJ  mobj;
  QMFCP qmfcp;
  MFCP  mfcp;
  DWORD dwBlock;
  QB    qb;
  MBHD  mbhd;

  dwBlock = va.bf.blknum;
  qb = QLockGh( gh );
  if( !qmbhd ) {
    TranslateMBHD( &mbhd, qb, wVersion );
    vaCur = mbhd.vaFCPNext;
  } else {
    vaCur = ((QMBHD)qmbhd)->vaFCPNext;
  }
  qb += vaCur.bf.byteoff;

  while (vaCur.bf.blknum == va.bf.blknum && vaCur.bf.byteoff < lcbRead ) {
    if (vaCur.dword == va.dword)
      break;

    /*
     * Move on to the next FC in the block, adding the current
     * FC's object space size to the running total.
     */
    qmfcp = (QMFCP)qb;
    TranslateMFCP( &mfcp, qmfcp, vaCur, wVersion );
    CbUnpackMOBJ((QMOBJ)&mobj, (QB)qmfcp + sizeof(MFCP));
    /* REVIEW: Add this:   Assert(mobj.wObjInfo !=  */

    dwCount += mobj.wObjInfo;
    //Assert(qmfcp->ldichNextFc != (LONG) 0);
    qb += mfcp.vaNextFc.bf.byteoff - vaCur.bf.byteoff;
    vaCur = mfcp.vaNextFc;
    }
  UnlockGh( gh );

  if (vaCur.dword != va.dword)
    {
    *qdwOffset = (DWORD) 0;
    return rcBadArg;
    }

  *qdwOffset = dwCount + objrg;
  return rcSuccess;
  }


/*--------------------------------------------------------------------------*
 | Private functions                                                        |
 *--------------------------------------------------------------------------*/

PRIVATE RC RcResolveQLA(qla, qde)
QLA qla;
QDE qde;
  {
  RC  rc;
  WORD wErr;
  GH gh;
  ULONG lcbRead;

  Assert(FVerifyQLA(qla));

  if (FResolvedQLA(qla))
    return rcSuccess;
  if (QDE_HFTOPIC(qde) == hNil)
    return rcBadHandle;

  /* Read in the (possibly cached) block */
  /* REVIEW: error return types? */

  gh = GhFillBuf(qde, qla->pa.blknum, &lcbRead, &wErr);
  if (gh == hNil)
    return rcFailure;

  rc = RcScanBlockOffset(qde, gh, lcbRead, qla->pa.blknum,
   qla->pa.objoff, &qla->mla.va, &qla->mla.objrg );

  if (rc != rcSuccess)
    {
    return rc;
    }

  Assert(FVerifyQLA(qla));

  return rcSuccess;
  }

/* Given a block and an offset, return the FCID and OBJRG */
/* OBJRG is relative to the FC */
/***************************************************************************
 *
 -  Name:         RcScanBlockOffset
 -
 *  Purpose:      ?
 *
 *  Arguments:    hf        ?
 *                qb        This is originally a QchFillBuf() object, which
 *                          must be released by this procedure.
 *                fcidMax   ?
 *                dwBlock   ?
 *                dwOffset  ?
 *                qfcid     ?
 *                qobjrg    ?
 *
 *  Returns:      rcSuccess or rcFailure
 *
 *  Globals Used: rcFailure, rcSuccess, etc?
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/
PRIVATE RC RcScanBlockOffset(qde, gh, lcbRead, dwBlock, dwOffset, qva, qobjrg)
QDE qde;
GH  gh;
ULONG lcbRead;
DWORD dwBlock;
DWORD dwOffset;
QVA   qva;
QOBJRG qobjrg;
  {
  DWORD dwPrev;
  VA   vaCur, vaT;
  MOBJ mobj;
  QMFCP qmfcp;
  MFCP  mfcp;
  WORD wErr;
  QB qb, qbBlock;
  MBHD mbhd;

  qbBlock = QLockGh( gh );
  TranslateMBHD( &mbhd, qbBlock, QDE_HHDR(qde).wVersionNo );
  vaCur = mbhd.vaFCPNext;
  dwPrev  = (DWORD) 0;

  for (;;) {
    /* Before using qb, we ensure that we will still be looking inside the blk */
    while (vaCur.bf.blknum == dwBlock && vaCur.bf.byteoff < lcbRead) {
      qb = qbBlock + vaCur.bf.byteoff;
      qmfcp = (QMFCP)qb;
      TranslateMFCP( &mfcp, qmfcp, vaCur, QDE_HHDR(qde).wVersionNo );

      CbUnpackMOBJ((QMOBJ)&mobj, (QB)qmfcp + sizeof(MFCP));
      /* REVIEW: Add this!!    Assert(mobj.wObjInfo !=  */
      /*
       * Does our given offset fall in this FC's range of object-region numbers?
       */
      if (dwOffset < dwPrev + mobj.wObjInfo)
        goto found_it;
      dwPrev += mobj.wObjInfo;
      vaT = vaCur;
      //Assert(qmfcp->ldichNextFc != (LONG) 0);
      vaCur = mfcp.vaNextFc;
    }

    /* NOTE:
     * In the case that a topic FC begins in the given block and ends
     * in the next, the object FC following it will also begin in the NEXT
     * block.  But to make Larry's life easier we say that this object FC
     * belongs to our given block (as well as the block it lives in).  So
     * if we are given an object offset bigger than the total object space
     * of the given block, we continue counting in the next block(s).
     *
     * So we increment the block num, read the next block, and prepare to
     * re-do the above WHILE loop until we find the FC we need.
     */
    ++dwBlock;
    UnlockGh( gh );
    gh = GhFillBuf(qde, dwBlock, &lcbRead, &wErr);
    if ( gh == hNil ) {
      qva->dword = vaNil;
      *qobjrg = objrgNil;
      return rcFailure;
    }
    qbBlock = QLockGh( gh );
  }

found_it:
  Assert(dwOffset >= dwPrev);
  *qva = vaCur;
  *qobjrg = (OBJRG)(dwOffset - dwPrev);

  UnlockGh( gh );

  return rcSuccess;
  }

#ifdef DEBUG
BOOL FVerifyQLA(qla)
QLA qla;
  {
  Assert(qla != NULL);
  Assert(qla->wMagic == wLAMagic);
  if (FResolvedQLA(qla))
    {
    Assert(qla->mla.va.dword != vaNil);
    Assert(qla->mla.objrg != objrgNil);
    if (qla->wVersion != wAdrsVerHelp3_0)
      Assert(!FIsInvalidPA(qla->pa));
    }
  return fTrue;
  }
#endif
