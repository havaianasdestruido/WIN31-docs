/*****************************************************************************
*
*  HDESET.C
*
*  Copyright (C) Microsoft Corporation 1989-1991.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent
*
*  This module contains routines that manipulate an HDE.  This includes
*  creation, destruction, and the changing of any fields within the HDE.
*
******************************************************************************
*
*  Current Owner: LeoN
*
******************************************************************************
*
*  Released by Development: Real Soon Now
*
******************************************************************************
*
*  Revision History:
* 04-Feb-1991 RobertBu  Created (from NAVSUP)
* 05-Feb-1991 LeoN      HBMI becomes HTBMI
* 07-Feb-1991 LeoN      Cleanup in prep for Code Review
* 17-May-1991 LeoN      Add fSystemObject flag to GhDupGh
* 21-May-1991 LeoN      HdeCreate takes "ownership" of passed Fm.
* 05-Jun-1991 LeoN      HELP31 #1164: check for FmCopyFm failure.
* 19-Jul-1991 LeoN      HELP31 #1232: disable fts hits in 2nd windows & gloss
* 30-Jul-1991 LeoN      HELP31 #1244: remove fHiliteMatches from DE. It's a
*                       global state.
* 15-Aug-1991 RussPJ    Fixed 3.1 #1269 - Copying was most hienous to
*                       hEntryMacro
*
*****************************************************************************/
#define H_ASSERT
#define H_BITMAP
#define H_GENMSG
#define H_NAV
#define H_DE
#define H_SCROLL
#define H_WINDB

#include <help.h>
#include "navpriv.h"
_subsystem(NAV);

/***************************************************************************
 *
 -  Name: HdeCreate
 -
 *  Purpose:
 *  Create a new handle to Display Environment
 *
 *  Arguments:
 *    fm	- A file moniker for the file containing the help topic.
 *                NOTE: this FM will be disposed of appropriately by this
 *                routine or subsequent actions.
 *    hdeSource - Topic DE to copy information from, as necessary.
 *    deType    - Type of DE being created (deTopic, deNote, dePrint, deCopy)
 *
 *  Returns:
 *   Handle to DE if successful, hNil otherwise.
 *
 *  +++
 *
 *  Notes:
 *  The hdeTopic is used as a "prototype" DE to copy certain fields rather
 *  than initializing them twice. If used, by passing nil values for fm, we
 *  will use values from hdeTopic instead.
 *
 *  If an error occurs, a message box is displayed (by virtue of a message
 *  being posted to ourselves).
 *
 ***************************************************************************/
_public HDE FAR PASCAL HdeCreate(
FM    fm,
HDE   hdeSource,
short deType
) {
  HDE   hde;                            // handle to the de we're creating
  QDE   qde       = qNil;               // pointer to the de we're creating
  QDE   qdeSource = qNil;               // pointer to the template de
  WORD  wError    = wERRS_OOM;          // error return from called funcs

  // Allocate the memory for the de and bomb if not possible.
  //
  hde = HdeAlloc (GMEM_ZEROINIT, (ULONG)sizeof(DE));
  if (!hde)
    goto HdeErrorMess;
  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

  // Note that many of the fields of the DE MUST be initialized to NULL
  // We depend on the fact that 1) the memory allocation zeros out the
  // block and 2) the nil value for many of the fields is 0.  If a
  // nil value changes, then initialization must occur.
  //
  qde->ifnt               = ifntNil;
  QDE_PREVSTATE(qde)      = NAV_UNINITIALIZED;

  if (hdeSource)
    {
    qdeSource = QdeLockHde( hdeSource );
    AssertF (qdeSource);
    if (fm == fmNil)
      fm = FmCopyFm(QDE_FM(qdeSource));
    }

  /* if we got here without an fm, it's because the FmCopyFm above failed.
   * However, this is a nicer, safer place to put the check just in case
   * there is ever a path around that conditional that results in fm==fmNil
   */
  if (fm == fmNil)
    goto HdeErrorMess;

  qde->deType = deType;

  // get information into the database structure for the file.
  //
  QDE_PDB(qde) = pdbAllocFm (fm, &wError);
  if (!QDE_PDB(qde))
    goto HdeErrorMess;

  // Init the font cache
  //
  if (!FInitFntInfoQde (qde))
    goto HdeErrorMess;

#ifdef UDH
  // If the file openned as a UDH file, set that flag in the deType
  //
  if (QDE_WFILETYPE(qde) == wFileTypeUDH)
    {
    deType |= deUDH;
    qde->deType |= deUDH;
    }
#endif

  if (qdeSource)
    {
    // This DE is to receive a bunch of information from another DE.
    // Copy over the appropriate stuff, and/or initialize other fields
    // appropriately.
    //
#ifdef UDH
    if (fIsUDHQde(qdeSource))
      {
      deType |= deUDH;
      qde->deType |= deUDH;
      }

    qde->hvw = qdeSource->hvw;
    qde->htp = qdeSource->htp;
#endif

    qde->coFore = qdeSource->coFore;
    qde->coBack = qdeSource->coBack;
    }

  else
    {
    // This DE is being created from scatch. Initialize fields otherwise
    // copied.
    //
    qde->coFore = CoGetDefFore();
    qde->coBack = CoGetDefBack();
    }

  // Initialize or override some fields based on the DE type.
  //
  if (deType == deTopic)
    {
    // Topic DE
    //
    qde->FFlags |= FBROWSEABLE | FINDEX;
    if (FAccessHfs(QDE_HFS(qde), ("|KWBTREE"), 0))
      qde->FFlags |= FSEARCHABLE;

    }

  if (deType == dePrint)
    {
    // printing DE. Override colors with blank and white.
    //
    qde->coFore = coBLACK;
    qde->coBack = coWHITE;
    }

  // The following Frame Mgr call fills frame manager fields of the DE
  //
  FInitLayout (qde);

  // For deCopy and dePrint, we want to already be at a topic, rather than
  // jump to it. Therefore, we copy over the fields that determine the help
  // topic. The top.hTitle handle must be duplicated, as it will get freed
  // in DestroyHde, and also in layout code. Also, as a minor hack, to be
  // able to distinguish NSR Copy from SR Copy, copy and print DEs use
  // top.mtop.vaTopic to hold the address of the first FC in the layout.
  //
  if (deType == deCopy || deType == dePrint)
    {
    assert (qdeSource);

    qde->tlp = qdeSource->tlp;
    qde->top = qdeSource->top;

    if (qdeSource->top.hTitle)
      qde->top.hTitle = GhDupGh (qdeSource->top.hTitle, fFalse);
    if (qdeSource->top.hEntryMacro)
      qde->top.hEntryMacro = GhDupGh (qdeSource->top.hEntryMacro, fFalse);
    qde->rct = qdeSource->rct;
    }

  // Printing de's need a new bitmap cache, because they use a different
  // display device.
  //
  if (deType == deTopic || deType == dePrint || qdeSource == qNil)
    QDE_HTBMI(qde) = HtbmiAlloc( qde );
  else
    {
#ifdef UDH
    if (!fIsUDH(deType))
#endif
      {
      AssertF(qdeSource);
      QDE_HTBMI(qde) = QDE_HTBMI(qdeSource);
      qde->FFlags |= FCOPYBMCACHE;
      }
    }

  // normal exit handling
  //
  UnlockHde (hde);

  if (qdeSource)
    UnlockHde (hdeSource);

  return hde;

  // Abnormal exit handling
  //
HdeErrorMess:

  GenerateMessage (MSG_ERROR, (LONG)wError, (LONG)wERRA_RETURN);

  if (qdeSource)
    UnlockHde (hdeSource);
  if (qde)
    UnlockHde (hde);
  if (hde)
    FreeHde (hde);

  return nilHDE;

  }   /* HdeCreate() */

/***************************************************************************
 *
 -  Name: DestroyHde
 -
 *  Purpose:
 *  Destory a handle to Display Environment
 *
 *  Arguments:
 *    hde       - Hde to be destroyed.
 *
 *  Returns:
 *    nothing
 *
 *  +++
 *
 *  Notes:
 *  This will be performed once for each Help Window, when it is closed.
 *  Asserts if given a bad handle. Might want to make this thing
 *  ensure that hds has been cleared, and assert if not...probably not worth
 *
 ***************************************************************************/
_public VOID FAR PASCAL DestroyHde (
HDE   hde
) {
  QDE qde;                              // pointer to the de we're destroying

  if (hde) {

    qde = QdeLockHde(hde);
    AssertF (qde);

#ifdef UDH
    // If UDH, discard hdb, hvw and htp
    //
    if (fIsUDHQde(qde)) {
      if (qde->deType != deUDHPrint) {
        if (QDE_HDB(qde))
          DbDestroy (QDE_HDB(qde));
        if (qde->hvw)
          VwDestroy (qde->hvw);
        if (qde->htp)
          TpDestroy (qde->htp);
        }
      }
    else
      {
      assert (!QDE_HDB(qde) && !qde->htp && !qde->hvw);
#else
      {
#endif

      // dealloc all the file related information
      //
      FDeallocPdb (QDE_PDB(qde));

      // deallocate cached font information
      //
      DestroyFntInfoQde (qde);

      // Fix for bug 81  (kevynct)
      //
      // If we die for any reason, do not attempt to free potentially
      // inconsistent layout structure. This is a HACK which must live until
      // our general error scheme is improved. GI_FFatal is set to FALSE in
      // FInitialize, and set TRUE in Error() in the case that a DIE is
      // received
      //
      if (!(BOOL)GenerateMessage(MSG_GETINFO, GI_FFATAL, NULL))
        DiscardLayout(qde);

      /* H3.1 1144 (kevynct)  91/05/27
       *
       * The handles stored in the TOP structure are initially hNil when
       * the DE is created, allocated in HfcNear (a.k.a. HfcFindPrevFc), and
       * freed either on the next call to HfcNear with the same DE, or here
       * when the DE is destroyed.  (Or when the macro is executed.)  This
       * is a fragile scheme but seems to work.
       */
      if (qde->top.hEntryMacro != hNil)
        {
        FreeGh(qde->top.hEntryMacro);
        }

      if (qde->top.hTitle != hNil)
        {
        FreeGh(qde->top.hTitle);
        }
      }

    if (!(qde->FFlags & FCOPYBMCACHE))
      DestroyHtbmi (QDE_HTBMI(qde));         // Destroy bitmaps

    if (qde->hss != hNil)
      FreeGh(qde->hss);      /* Free the keyword search set hit list */

    UnlockHde(hde);
    FreeHde(hde);
    }
  }   /* DestroyHde */


/***************************************************************************
 *
 -  Name: SetHdeHwnd
 -
 *  Purpose:
 *   Set the hwnd field of the Hde to a particular value
 *
 *  Arguments:
 *    hde       = hde to update
 *    hwnd      = hwnd to place there
 *
 *  Returns:
 *    nothing
 *
 ***************************************************************************/
_public VOID FAR PASCAL SetHdeHwnd (
HDE     hde,
HWND    hwnd
) {
  QDE     qde;                          // pointer to locked DE

  if (hde)
    {
    qde = QdeLockHde(hde);
    AssertF(qde != qdeNil);

    qde->hwnd = hwnd;

    if ((qde->deType == deTopic)
#ifdef UDH
        || (fIsUDHQde(qde))
#endif
       )

      // Once we've actually set an hwnd to associate with this DE, it turns
      // out that this is also the appropriate time to initialize the scroll
      // bars.
      //
      InitScrollQde(qde);

    UnlockHde(hde);
    }
  }   /* SetHdeHwnd */


/***************************************************************************
 *
 -  Name: SetHdeCoBack
 -
 *  Purpose:
 *   Sets the HDE's background color field
 *
 *  Arguments:
 *   hde          - handle to de
 *   color        - color to put in it
 *
 *  Returns:
 *   nothing.
 *
 ***************************************************************************/
_public VOID PASCAL FAR SetHdeCoBack (
HDE     hde,
DWORD   coBack
) {
  QDE qde;                              // Pointer to locked DE to work on

  if (hde)
    {
    qde = QdeLockHde (hde);
    Assert (qde);

    qde->coBack = coBack;

    UnlockHde (hde);
    }
  }   /* SetHdeCoBack */

/***************************************************************************
 *
 -  Name: SetSizeHdeQrct
 -
 *  Purpose:
 *   Set/Change size of client window
 *
 *  Arguments:
 *   hde        - Handle to Display Environment
 *   qrct       - Pointer to rect structure
 *   fLayout    - Forces a new layout iff TRUE
 *
 *  Returns:
 *   void for now.  Asserts if Applet accidentally gives a bad HDE.
 *
 ***************************************************************************/
_public VOID FAR PASCAL SetSizeHdeQrct (
HDE     hde,
QRCT    qrct,
BOOL    fLayout
) {
  QDE   qde;                            // Pointer to locked DE to work on

  if (hde) {

    qde = QdeLockHde(hde);
    AssertF(qde != qdeNil);

    qde->rct = *qrct;

    // This routine can be called before there is a valid FM, and I presume
    // the layout manager may read the file, thus we must make sure that we
    // have a good one before proceding.
    //
    if ( (FValidFm (QDE_FM(qde)) && fLayout)
#ifdef UDH
         && (!fIsUDHQde (qde))
#endif
       )
      ResizeLayout (qde);

    UnlockHde(hde);
    }
  }   /* SetSizeHdeQrct() */

/***************************************************************************
 *
 -  Name: StateGet
 -
 *  Purpose:
 *   Get current state
 *
 *  Arguments:
 *   hde        - handle to de from which to get state
 *
 *  Returns:
 *   The current setting of the state flags for the passed hde.  If
 *   HDE is hNil, then 0 is returned.
 *
 ***************************************************************************/
_public STATE FAR PASCAL StateGetHde (
HDE     hde
) {
  STATE state;                          // state value to be returned
  QDE   qde;                            // Pointer to locked DE to work on

  state = (STATE)0;
  if (hde)
    {
    qde = QdeLockHde(hde);
    AssertF(qde);

    state = QDE_THISSTATE(qde);

    UnlockHde(hde);
    }
  return state;
  }   /* StateGetHde() */

/***************************************************************************
 *
 -  Name: SetIndex
 -
 *  Purpose:
 *   Set a context to use as an index other than the default index.
 *
 *  Arguments:
 *   hde        - handle to display environment
 *   ctx        - ctx to set
 *
 *  Returns:
 *   Nothing
 *
 ***************************************************************************/
_public VOID FAR PASCAL SetIndex (
HDE     hde,
CTX     ctx
) {
  QDE   qde;                            // Pointer to locked DE to work on

  if (hde)
    {
    qde = QdeLockHde(hde);
    AssertF(qde);

    QDE_CTXINDEX(qde) = ctx;

    UnlockHde(hde);
    }
  }   /* SetIndex */

/***************************************************************************
 *
 -  Name: FGetStateHde
 -
 *  Purpose:
 *   Get current state and changed information
 *
 *  Arguments:
 *   hde            - handle to display environment
 *   qstatechanged  - Where to put flags that have changed since
 *                    previous call, or qNil
 *   qstatecurrent  - Where to put current state, or qNil
 *
 *  Returns:
 *   fTrue if something's changed (statechanged != 0)
 *
 *  Notes:
 *   Asserts if bad handle is passed.
 *   This is a distructive read in that the previous state structure
 *   is updated on calling this routine.
 *
 ***************************************************************************/
_public BOOL FAR PASCAL FGetStateHde (
HDE     hde,
QSTATE  qstatechanged,
QSTATE  qstatecurrent
) {
  BOOL  fChanged;                       // TRUE => state changed
  QDE   qde;                            // Pointer to locked DE to work on

  // default: all flags are changed to off when there's no de's!
  //
  fChanged = FALSE;
  if (qstatechanged)
    *qstatechanged = NAV_TOPICFLAGS;
  if (qstatecurrent)
    *qstatecurrent = ~NAV_TOPICFLAGS;

  if (hde)
    {
    qde = QdeLockHde(hde);
    AssertF (qde);

    fChanged = QDE_PREVSTATE(qde) != QDE_THISSTATE(qde);

    if (qstatechanged)

      // If we aren't initialized then consider EVERYTHING to be changed,
      // otherwise, XOR past and current states!  How clever!
      //
      *qstatechanged = (QDE_PREVSTATE(qde) == NAV_UNINITIALIZED)
                       ? NAV_ALLFLAGS
                       : QDE_PREVSTATE(qde) ^ QDE_THISSTATE(qde);

    if (qstatecurrent)
      *qstatecurrent = QDE_THISSTATE(qde);

    // Finally, update the previous state
    //
    QDE_PREVSTATE(qde) = QDE_THISSTATE(qde);

    UnlockHde(hde);
    }

  return fChanged;
  }   /* FGetStateHde() */
