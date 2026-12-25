/*****************************************************************************
*                                                                            *
*  JUMP.C                                                                    *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1989-1991.                            *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  This module contains routines used in changing topics (jumping).          *
*                                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:                                                  *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created (from NAVSUP) 04/02/91 by RobertBu
*
*   13-Mar-1991   JohnSc    bug 956: JumpGeneric() to a Nil TLP
* 16-Dec-1991 RussPJ        See 3.1 #1355 - ulgy cast to make build work.
*
*****************************************************************************/

#define H_FRAME
#define H_ADDRESS
#define H_ASSERT
#define H_BACK
#define H_BTREE
#define H_DLL
#define H_GENMSG
#define H_HISTORY
#define H_NAV
#define H_DE
#define H_RAWHIDE

#include <help.h>
#include "navpriv.h"
_subsystem(NAV);

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

PRIVATE ADDR   NEAR PASCAL AddrMpHash       (HBT, LONG);
PRIVATE RC     NEAR PASCAL RcMapCtxToLA     (HFS, CTX, QLA, WORD);
PRIVATE RC     NEAR PASCAL RcMapITOToLA     (HF, LONG, QLA, WORD);
PRIVATE VOID   NEAR PASCAL SetTopicFlagsQde (QDE);
PRIVATE VOID   NEAR PASCAL ExecuteEntryMacro(QDE);

/***************
 *
 - JumpITO
 -
 * purpose
 *   Jump to the offset specified retrieved by the index (i) into the
 *   offset table.  Used for hotspot jumps.
 *
 * arguments
 *   HDE  hde  Handle to Display Environment
 *   LONG li   Index of offset within file
 *
 * return value
 *   void
 *
 **************/

_public VOID FAR PASCAL JumpITO(hde, li)
HDE hde;
LONG li;
  {
  QDE qde;
  LA  la;
  RC  rc;
#ifdef UDH
  HTP htpNew;
  BOOL fUDH;
#endif

  if (hde == hNil)
    return;

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

#ifdef UDH
  fUDH = fIsUDHQde(qde);
  if (fUDH) {

    // User Defined Help. Look up the topic, and set return code based on
    // success.
    //
    htpNew = DbJump (QDE_HDB(qde), JUMP_TOPIC, li);
    if (htpNew == htpOOM)
      rc = rcOutOfMemory;
    else if (htpNew == htpNil)
      rc = rcFailure;
    else
      rc = rcSuccess;
    }
  else
#endif
    {

    /*
     *	 REVIEW:   Currently, the contents topic can be specified in three
     * different ways.	In 3.0 help files, it is the first entry in
     * the hfMap file.	In 3.5 help files and beyond, it is specifed in the
     * system file, and saved in QDE_ADDRCONTENTS(qde).  And for all
     * files, the default contents may be overridden by the application,
     * in which case the context number for the index is saved in
     * QDE_CTXINDEX(qde) (this name should also change.)
     */
    if ((li == iINDEX) && (QDE_CTXINDEX(qde) != nilCTX))
      rc = RcMapCtxToLA(QDE_HFS(qde), QDE_CTXINDEX(qde), &la, QDE_HHDR(qde).wVersionNo);
    else
      {
      if ( QDE_HFMAP(qde) == hNil )
        {
        AssertF( QDE_ADDRCONTENTS(qde) != addrNil );
        CbReadMemQLA( &la, (QB) &QDE_ADDRCONTENTS(qde), QDE_HHDR(qde).wVersionNo );
        rc = rcSuccess;
        }
      else
        rc = RcMapITOToLA(QDE_HFMAP(qde), li, &la, QDE_HHDR(qde).wVersionNo);
      }
    }

    UnlockHde(hde);

    if (rc != rcSuccess)
      {
      switch (rc)
        {
        case rcOutOfMemory:
          GenerateMessage(MSG_ERROR, (LONG) wERRS_OOM, (LONG) wERRA_RETURN);
          break;
        default:
          GenerateMessage(MSG_ERROR, (LONG) wERRS_NOTOPIC, (LONG) wERRA_RETURN);
          break;
        }
        return;
      }

#ifdef UDH
    JumpQLA(hde, fUDH ? (QLA)&htpNew : &la);
#else
    JumpQLA(hde, &la);
#endif
  }

/***************
 *
 - void FAR PASCAL JumpSS(hde, gh)
 -
 * purpose
 *
 * Given a handle to a full-text search set, replaces
 * the current set in the DE (if any) and jumps to the
 * current match.
 *
 * arguments
 *
 * return value
 *   void
 *
 **************/
VOID FAR PASCAL JumpSS(hde, gh)
HDE  hde;
GH   gh;
  {
  QDE qde;

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

  /* By this point we will have called FT load for the NEW file.
   * If it failed, this jump is going nowhere.
   */
  if (FSearchModuleExists(qde) && QDE_HRHFT(qde) != hNil)
    {
    LA la;
    RC rc;

    if ((rc = RcProcessNavSrchCmd(hde, wNavSrchCurrTopic, (QLA)&la))
     == rcSuccess)
      {
      JumpQLA(hde, &la);
      }
    else
      {
      GenerateMessage(MSG_ERROR, (LONG)wERRS_NOTOPIC, (LONG)wERRA_RETURN);
      JumpITO(hde, 0L);
      }
    }
  else
    {
    GenerateMessage(MSG_ERROR, (LONG)wERRS_NOTOPIC, (LONG)wERRA_RETURN);
    JumpITO(hde, 0L);
    }

  UnlockHde(hde);
  }

/***************
 *
 - void FAR PASCAL JumpHash( hde, hash )
 -
 * purpose
 *   Jump to the offset specified by a hash of the context string.
 *   Used for hotspot jumps.
 *
 * arguments
 *   HDE hde    Handle to Display Environment
 *   ULONG hash Hash of context string.
 *
 * return value
 *   void
 *
 **************/

_public VOID FAR PASCAL JumpHash( hde, hash )
HDE hde;
LONG hash;
  {
  QDE qde;
  ADDR addr;
  LA la;

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);
  if ( QDE_HBTCONTEXT(qde) == hNil )
    {
    /* REVIEW:  Error message should say incompatable help file */
    GenerateMessage(MSG_ERROR, (LONG)wERRS_NOTOPIC, (LONG)wERRA_RETURN);
    JumpITO(hde, 0L);
    goto jumphash_return;
    }
  addr = AddrMpHash(QDE_HBTCONTEXT(qde), hash);

  if ( addr == addrNil )
    {
    GenerateMessage(MSG_ERROR, (LONG)wERRS_NOTOPIC, (LONG)wERRA_RETURN);
    /* Error(wERRS_NOTOPIC, wERRA_RETURN); */
    JumpITO(hde, 0L);
    goto jumphash_return;
    }
  else
    {
    CbReadMemQLA( &la, (QB) &addr, QDE_HHDR(qde).wVersionNo );
    JumpQLA( hde, &la );
    }

jumphash_return:
  UnlockHde(hde);
  }


/***************
 *
 - void FAR PASCAL JumpCtx( hde, ctx)
 -
 * purpose
 *   Jump to the offset specified retrieved by the index (i) into the
 *   offset table.  Used for hotspot jumps.
 *
 * arguments
 *   HDE hde Handle to Display Environment
 *   CTX ctx App generated context number
 *
 * return value
 *   void
 *
 **************/

_public VOID FAR PASCAL JumpCtx(hde, ctx)
HDE hde;
CTX ctx;
  {
  QDE qde;
  LA  la;
  RC  rc;
#ifdef UDH
  HTP htpNew;
  BOOL fUDH;
#endif

  if (hde == hNil)
    return;

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

#ifdef UDH
  fUDH = fIsUDHQde(qde);
  if (fUDH) {

    // User Defined Help. Look up the topic, and if it existed, replace the
    // Topic in the current DE with it.
    //
    assert (sizeof(LA) >= sizeof(HTP));

    htpNew = DbJump (QDE_HDB(qde), JUMP_CNINT, (DWORD)ctx);
    if (htpNew == htpOOM)
      rc = rcOutOfMemory;
    else if (htpNew == htpNil)
      rc = rcFailure;
    else
      rc = rcSuccess;
    }
  else
#endif
    rc = RcMapCtxToLA(QDE_HFS(qde), ctx, &la, QDE_HHDR(qde).wVersionNo);

  UnlockHde(hde);

  if (rc != rcSuccess)
    {
    switch (rc)
      {
      case rcOutOfMemory:
        GenerateMessage(MSG_ERROR, (LONG) wERRS_OOM, (LONG) wERRA_RETURN);
        break;
      default:
        GenerateMessage(MSG_ERROR, (LONG) wERRS_NOTOPIC, (LONG) wERRA_RETURN);
        break;
      }
      JumpITO(hde, 0L);
      return;
    }
  else
#ifdef UDH
    JumpQLA(hde, fUDH ? (QLA)&htpNew : &la);
#else
    JumpQLA(hde, &la);
#endif
  }

/***************
 *
 - JumpGeneric
 -
 * purpose
 *   Jumps to a position within a topic, and presents the topic
 *   This is now a combination of a TLP and a QLA jump, with
 *   a switch indicating which parameter to use.
 *
 * arguments
 *   HDE  hde		Handle to Display Environment
 *   BOOL fIsJumpTLP	TRUE if we are passing a valid TLP, FALSE if QLA.
 *   QLA  qla		pointer to la, or pointer to htp if UDH file
 *   QTLP qtlp
 *
 * return value
 *   void for now...will assert if Applet provides bad handle.
 *
 * notes
 *   This call DOES repaint the frame, implying that SetHds() must
 *   have been done.  Might also change some state flags (ie: 'Nextable,'
 *   etc).
 *
 *   Every jump used in Help ends up calling this routine, with either
 *   a QLA or a TLP.
 *
 **************/


_public VOID FAR PASCAL JumpGeneric(hde, fIsTLPJump, qla, qtlp)
HDE   hde;
BOOL  fIsTLPJump;
QLA   qla;
QTLP  qtlp;
  {
  QDE   qde;
  VA    va;
  TLP   tlpOld;                     // tlp at time we're called
  char  rgchTitle[ cbMaxTitle+1 ];
  RC    rcB = rcSuccess,            // success of back push
        rcH = rcSuccess;            // success of history push
  TLP   tlp;


  static RC rcHistory = rcFailure,  // is history initalized
            rcBack    = rcFailure;  // is back initialized
  static INT cElements = -1;        // size of back and history stacks


  if (hde == hNil)
    return;

  /* TLP is nil; return without doing anything.
  */
  if ( fIsTLPJump && qtlp->va.dword == vaNil )
    {
    return;
    }

  if (!fIsTLPJump)
    VerifyQLA(qla);

#ifdef ADVISOR
  if (fIsUDHQde(qde) && fIsTLPJump) {
    JumpCtx (hde, (CTX)*qtlp);
    return;
    }
#endif

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);
#ifdef UDH
  AssertF (!(fIsUDHQde(qde) && fIsTLPJump));
#endif

  /* (kevynct)   90/09/17
   * Non-scrolling region support.  Here we translate
   * the request from a jump address within the topic
   * to the address of the first FC in that topic's
   * non-scrolling region.
   *
   * REVIEW:
   * The following code vaguely works, but is only a prototype
   * and can more efficient.  And should be put elsewhere.
   * It needs to be rewritten.
   */
#ifdef UDH
  if (!fIsUDHQde(qde))
#endif
    {
    VA    va;
    HFC   hfc;
    WERR  wErr;
    VA    vaSR;
    VA    vaNSR;

    if (!fIsTLPJump)
      va = VAFromQLA(qla, qde);
    else
      va = qtlp->va;
    /* We only use the TOP info from this call. */
    /* This could be a custom call. */
    hfc = HfcNear(qde, va, (TOP FAR *)&qde->top, QDE_HPHR(qde), (QW)&wErr);

    if (qde->top.hEntryMacro != hNil)
      {
      FreeGh(qde->top.hEntryMacro);
      qde->top.hEntryMacro = hNil;
      }

    if (qde->top.hTitle != hNil)
      {
      FreeGh(qde->top.hTitle);
      qde->top.hTitle = hNil;
      }

    if (hfc != hNil)
      FreeHfc(hfc);

    if (wErr == wERRS_NO && hfc == hNil)
      wErr = wERRS_NOTOPIC;

    if (wErr != wERRS_NO)
      {
      Error(wErr, wERRA_RETURN);
      UnlockHde(hde);
      return;
      }

    vaSR = qde->top.mtop.vaSR;
    vaNSR = qde->top.mtop.vaNSR;

    if (qde->deType == deNSR)
      {
      if (vaNSR.dword == vaNil)
        {
        /* This topic has no non-scrolling region.  Invalidate any
         * existing layout for the NSR DE.
         */
        qde->tlp.va.dword = vaNil;
        qde->tlp.lScroll = 0L;

        AccessMRD(((QMRD)&qde->mrdFCM));
        AccessMRD(((QMRD)&qde->mrdLSM));
        FreeLayout(qde);
        DeAccessMRD(((QMRD)&qde->mrdLSM));
        DeAccessMRD(((QMRD)&qde->mrdFCM));
        }
      else
        {
        /* Don't layout NSR again if this is a within-topic jump */
        if (vaNSR.dword != qde->tlp.va.dword)
          {
          TLP   tlpNew;

          tlpNew.va = vaNSR;
          tlpNew.lScroll = 0L;
          LayoutDEAtTLP(qde, tlpNew, fFalse);
          }
        }
      UnlockHde(hde);
      return;
      }

    /* The following code handles the case where a jump has been
     * authored which ends up in the NSR: we map any such addresses
     * to the start of the topic, unless there is no scrolling region,
     * in which case we leave it alone; other code will take care
     * of not showing the topic window
     *
     * Except for note windows: a jump authored into an NSR will result
     * in the NSR being shown in the note window.
     */

    Assert(vaNSR.dword != vaNil || vaSR.dword != vaNil);

    if (qde->deType != deNote && qde->deType != dePrint &&
      vaNSR.dword != vaNil && vaSR.dword != vaNil)
      {
      Assert(vaNSR.dword < vaSR.dword);

      if (va.dword < vaSR.dword)
        {
        if (fIsTLPJump)
          {
          qtlp->va = vaSR;
          qtlp->lScroll = 0L;
          }
        else
          SetQLA(qla, vaSR, (OBJRG) 0);
        }
      }
    }

  if ( -1 == cElements )
    {
    cElements = WGetBackTrackStackSize();
    if ( cElements < 0 ) cElements = 0;
    }

  /* HACK REVIEW: depends on tlp being copied in FReplaceHde() */
  tlpOld = TLPGetCurrentQde( qde );

  if ( rcSuccess != rcHistory )
    {
    rcHistory = RcHistoryInit( cElements );
    }

  if ( rcSuccess != rcBack )
    {
    rcBack = RcBackInit( cElements );
    }

  if ( rcSuccess != rcHistory || rcSuccess != rcBack )
    {
    // REVIEW - any other init errors possible?
    GenerateMessage( MSG_ERROR, (LONG)wERRS_OOM, (LONG)wERRA_RETURN );
    }

  AssertF(qde->hds != hNil);            /* we die if layout gets a bad hds */

  /* We only want to infrom DLLs about */
  /* topic jumps for now	       */
  // and not UDH ones at that

  if ( deTopic == qde->deType )
    InformDLLs(DW_STARTJUMP, 0L, 0L);

  if (fIsTLPJump)
    LayoutDEAtTLP(qde, *qtlp, fFalse);
  else
#ifdef UDH
    if (!fIsUDHQde(qde))
#endif
      LayoutDEAtQLA(qde, qla);

  ResetLayout(qde);
  if ((deTopic == qde->deType)
#ifdef UDH
      || (deUDHTopic == qde->deType)
#endif
     )                                  /* REVIEW: HACK ALERT */
    {
#ifdef UNIMPLEMENTED
    RcSetMatchCursor(qde, WUniqueTopicID(qde));
#endif
    // We don't care that tlpOld is uninitialized on the first jump.
    if (fIsTLPJump)
      tlp = *qtlp;
    else
#ifdef UDH
      if (!fIsUDHQde(qde))
#endif
        tlp = TLPGetCurrentQde(qde);
#ifdef UDH
    else {

      // UDH file. Replace the current tp being displayed, replace it, and
      // destroy any current view. View will be regenerated later when
      // refeshed
      //
      assert (fIsUDHQde(qde));
      TpDestroy (qde->htp);
      qde->htp = *(QHTP)qla;
      VwDestroy (qde->hvw);
      qde->hvw = 0;

      // Ensure that we do not attempt to add this to the backtrace list
      // by making it nil.
      //
      tlp.va.dword = vaNil;
      tlp.lScroll = 0;
      qde->tlp = tlp;
      }

    /* We only want to infrom DLLs about */
    /* topic jumps for now               */

    if (!fIsUDHQde(qde))
#endif
      InformDLLs(DW_ENDJUMP, tlp.va.dword, tlp.lScroll);

    ExecuteEntryMacro(qde);

    if ( rcSuccess == rcBack )
      {
      // This, my friend, is a HACK. -- REVIEW
      if ( fBackMagic && !WCmpTlp( tlpBackMagic, tlp) )
        {
        fBackMagic = fFalse;
        }
      else
        {
        // record old tlp and new fm
        //
#ifdef UDH
        rcB = RcBackPush (fIsUDHQde(qde), tlpOld, CtxFromHtp(qde->htp), QDE_FM(qde) );
#else
        rcB = RcBackPush (fFalse, tlpOld, 0, QDE_FM(qde) );
#endif
        }
      }

#ifndef ADVISOR
    if ( (rcSuccess == rcHistory)
#ifdef UDH
        && !fIsUDHQde(qde)
#endif
       )
      {
      GetCurrentTitleQde( qde, (QCH)rgchTitle, cbMaxTitle+1 );
      va = VaFirstQde( qde );
      rcH = RcHistoryPush( tlpOld, va, (SZ)rgchTitle, QDE_FM(qde) );
      }
#else
    if (rcSuccess == rcHistory) {
      if (fIsUDHQde(qde)) {
        DWORD ncTopic;

        if (TpTitle(qde->htp, &ncTopic, rgchTitle, sizeof (rgchTitle)))
          rcH = RcHistoryPush( tlpOld, TRUE, ncTopic, (SZ)rgchTitle, QDE_FM(qde) );
        }
      else {
        GetCurrentTitleQde( qde, (QCH)rgchTitle, cbMaxTitle+1 );
        va = VaFirstQde( qde );
        rcH = RcHistoryPush( tlpOld, FALSE, va, (SZ)rgchTitle, QDE_FM(qde) );
        }
      }
#endif
    }

  if ( rcSuccess != rcB || rcSuccess != rcH )
    {
    // REVIEW - any other push errors possible?
    GenerateMessage( MSG_ERROR, (LONG)wERRS_OOM, (LONG)wERRA_RETURN );
    }

  SetTopicFlagsQde( qde );              /* Make sure flags are up-to-date  */

  UnlockHde(hde);
  return;
  }   /* JumpGeneric */



/***************************************************************************
 *
 -  Name:        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

PRIVATE RC NEAR PASCAL RcMapITOToLA(hf, li, qla, wVersion)
HF hf;
LONG li;
QLA qla;
WORD wVersion;
  {
  RC rc;

  /* REVIEW: This function goes away very soon. */

  if (li + 1 > LcbSizeHf(hf) / CbSizeQLA(qla))
    return rcBadArg;

  LSeekHf(hf, li*CbSizeQLA(qla), wFSSeekSet);
  if ((rc = RcGetFSError()) != rcSuccess)
    return rc;

  rc = RcReadFileQLA(qla, hf, wVersion);
  return rc;
  }

/***************
 *
 - RcMapCtxToLA
 -
 * purpose
 *   Maps a ctx to an LA
 *
 * arguments
 *   HFS   hfs   Handle to the file system to use for the lookup
 *   CTX   ctx   Context number sent by application.
 *   QLA   qla   The logical address location
 *
 * return value
 *   A Return Code
 *
 * notes
 *   The CTX map will start with a WORD containing the number of
 *   entries in the table.  This WORD will be followed by that
 *   number of CTX/PA pairs.
 *
 **************/

PRIVATE RC NEAR PASCAL RcMapCtxToLA(hfs, ctx, qla, wVersion)
HFS hfs;
CTX ctx;
QLA qla;
WORD wVersion;
  {
  HF    hf;
  GH    gh;
  QB    qb;
  INT   cEntries;
  INT   cbRec;
  RC    rc;
  LONG  lcb;

  if ((hf = HfOpenHfs(hfs, "|CTXOMAP", fFSOpenReadOnly)) == hNil)
    return RcGetFSError();

  if ((lcb = LcbSizeHf(hf)) == 0L)
    {
    rc = rcNoExists;
    goto error_return;
    }

  if ((gh = GhAlloc(0, lcb)) == hNil)
    {
    rc = rcOutOfMemory;
    goto error_return;
    }

  qb = (QB) QLockGh(gh);
  AssertF(qb != NULL);

  if (LcbReadHf(hf, (QB)&cEntries, (LONG)sizeof(INT)) != (LONG)sizeof(INT))
    {
    rc = RcGetFSError();
    goto error_cleanup;
    }

  cbRec = sizeof(CTX) + CbSizeQLA(qla);
  lcb = (LONG)cEntries * cbRec;

  if (LcbReadHf(hf, qb, lcb) != lcb)
    {
    rc = RcGetFSError();
    goto error_cleanup;
    }

  rc = rcNoExists;
  while (cEntries-- > 0)
    {
    /*
     * Read the table, looking first at the CTX entry, and
     * then loading the LA if the CTX is found.
     */
    if (*(CTX FAR *)qb == ctx)
      {
      ++(CTX FAR *)qb;
      CbReadMemQLA(qla, qb, wVersion);

        /* The author may have declared a context id but never identified
         * where it was in the help file. If the location was not specified,
         * hc recorded an invalid address. In help 3.0, the FCL was 0
         * and in help 3.1, the PA was set to -1. We use ADDR type here
         * as defined in helpmisc.h as a generic address type for those who
         * don't care if it's a PA or FCL. Note that rc is still rcNoExists.
         */
      AssertF(wVersion == wVersion3_0 || wVersion == wVersion3_5);
      if (wVersion == wVersion3_0 && *((ADDR FAR *)qb) == 0)
        break;
      if (wVersion == wVersion3_5 && *((ADDR FAR *)qb) == addrNil)
        break;

      rc = rcSuccess;
      break;
      }
    qb += cbRec;
    }

error_cleanup:
  UnlockGh(gh);
  FreeGh(gh);

error_return:
  RcCloseHf(hf);
  return rc;
  }


/***************
 *
 - AddrMpHash
 -
 * purpose
 *   Maps a hash value to a TO
 *
 * arguments
 *   HBT   hbt   Handle to btree of hash values.
 *   ULONG hash  Hash value to look up.
 *
 * return value
 *   TO to jump to.
 *
 **************/

PRIVATE ADDR NEAR PASCAL AddrMpHash( hbt, hash )
HBT hbt;
LONG hash;
  {
  ADDR addr;

  addr = addrNil;

  RcLookupByKey( hbt, (KEY)(QV)&hash, qNil, &addr );
  return addr;
  }


/***************
 *
 - void SetTopicFlagsQde( qde )
 -
 * purpose
 *   Adjust the topic flags in the 'thisstate' field of the de
 *
 * arguments
 *   qde   Far pointer to display environment
 *
 * notes
 *   This is a Navigator internal, called when a nav function changes topics,
 *   by JumpTLP() and BacktrackHde().
 *   The "topic flags" are: next/prevable and back/forwardable, and topicsable.
 *   A potential flag which does not fit into this category is "Edit
 *   Annotation-able," which may depend not on the current topic, but whether
 *   the user has declared a position where an annotation should be inserted.
 *   >> This call does not affect the prevstate field!  The prevstate field
 *   is changed only by HdeCreate() and FGetStateHde()! <<
 *
 **************/

PRIVATE VOID NEAR PASCAL SetTopicFlagsQde( qde )
QDE   qde;
  {
  /* First blank out all the topic flags in the state field,
     then set the ones that are applicable.  Fields not topic-related
     are not affected. */

  QDE_THISSTATE(qde) &= (STATE)~NAV_TOPICFLAGS;

  /* Compile time assert.  If this changes, we will need to switch
   * on fITO for whether to check the ito or the pa.
   */
  AssertF( addrNil == itoNil );
  QDE_THISSTATE(qde) |=
    (FHasIndex(qde)?NAV_INDEX : 0)
    | (((qde->top.mtop.next.addr != addrNil) && FBrowseableQde(qde)) ?
        NAV_NEXTABLE : 0)
    | (((qde->top.mtop.prev.addr != addrNil) && FBrowseableQde(qde)) ?
        NAV_PREVABLE : 0)
    | (FSearchableQde(qde)? NAV_SEARCHABLE : 0);

  return;
  }


/***************
 *
 * ExecuteEntryMacro
 *
 * purpose
 *   Execute the topic entry macro associated with the topic (if any).
 *
 * arguments
 *   QDE   qde   Far pointer to Display Environment
 *
 * notes
 *   Frees the handle containing the text.
 *
 **************/

PRIVATE VOID NEAR PASCAL ExecuteEntryMacro( qde )
QDE qde;
  {
  QCH    qch;
  HANDLE h;

  h = qde->top.hEntryMacro;

  if (h)                                /* Execute the entry macro and then */
    {                                   /*   free the handle.               */
    qch = QLockGh(h);
    Execute(qch);
    UnlockGh(h);
    FreeGh(h);
    qde->top.hEntryMacro = hNil;
    }
  }
