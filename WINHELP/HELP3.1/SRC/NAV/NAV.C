/*****************************************************************************
*                                                                            *
*  NAV.C								     *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent:  Provide services and processes messages in an environment *
*                  independent way.                                          *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:                                                            *
*                                                                            *
******************************************************************************
*
*  Revision History:
*
* 11-Jul-1990 leon      Additions for UDH support
* 01-Aug-1990 leon      Allow null UDH htp in Refreshhde (valid in some cases)
* 04-Nov-1990 Tomsn     FCL is gone (new VA address type supercedes)
* 29-Nov-1990 RobertBu  #ifdef out a dead routine
* 03-Dec-1990 LeoN      PDB changes
* 17-Dec-1990 LeoN      Comment out UDH
* 04-Jan-1991 RussPJ    Fixed some scrolling logic for printing.
* 04-Feb-1991 RobertBu  Added a comment to MouseInFrame()
* 04-Feb-1991 Maha      chnaged ints to INT
* 08-Feb-1991 RobertBu  Removed comments to MouseInFrame() (no longer valid).
* 18-Mar-1991 LeoN      HELP31 #986: Added checkes for scroll bars in
*                       FScrollHde home/end code
* 19-Mar-1991 RussPJ	Stopped scrolling glossaries - 3.1 bug #967.
*
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

/* REVIEW:  This file contains a call to MessageBox() and DeleteDC(), 
 *   which are windows specific and should be layered. */

#ifdef WIN
#define NOCOMM
#define H_WINSPECIFIC
#endif  /* WIN */

#define H_ANNO
#define H_SGL
#define H_NAV
#define H_ASSERT
#define H_SCROLL
#define H_CURSOR
#define H_GENMSG

#include <help.h>
_subsystem(NAV);

#define SCROLL_YAMOUNT 15               /* One line scroll amount           */
#define SCROLL_XAMOUNT 15
#define MAX_SCROLL     0x7FFF


/***************
 -
 - CloseNav
 *
 * purpose
 *   De-initialize Navigator.
 *
 * notes
 *   Currently, the Navigator does nothing.
 *   This is intended to be called once per Help session.
 *
 **************/

_public VOID FAR PASCAL CloseNav()
  {
  return;
  }


/***************
 *
 - MouseInFrame
 -
 * purpose
 *   What Applet calls when any mouse event occurs in the topic window
 *
 * arguments
 *   HDE hde   Handle to Display Environment
 *   QPT qpt   Pointer to PT structure containing local coords of mousedown
 *   INT wtype Type of mouse event:  NAV_MOUSEDOWN, NAV_MOUSEUP, NAV_MOUSEMOVED
 *
 * notes:
 *   With mouse moved events, the cursor may change.  It might be nice
 *   to remember the previous cursor state to avoid flicker, but (1)
 *   we're not sure if flicker will occur, and (2) some other application
 *   might change the cursor, invalidating our state information.
 *   Mouse downs are relayed to Frame Mgr, and mouse ups are ignored.
 *   (Will this work?)
 *
 **************/

_public VOID FAR PASCAL MouseInFrame( hde, qpt, wtype )
HDE   hde;
QPT   qpt;
INT   wtype;
  {
  QDE qde;
  INT icurs;

  if (hde == nilHDE)
    return;

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

#ifdef UDH
  if (fIsUDHQde(qde))
    VwAction (qde->hvw, ACT_MOUSE | wtype, (DWORD)qpt);
  else
#endif
    {

    switch (wtype)
      {
      case NAV_MOUSEMOVED:
        icurs = IcursTrackLayout( qde, *qpt );

        /* Fix for bug 59 (kevynct 90/05/23)
         *
         * The point pt is relative to the client area
         * of the DE being passed.  Any mouse action outside
         * the DE will cause IcursTrackLayout to return icurNil.
         * This means: do not change the current cursor.
         * So we are assuming that the correct cursor has been set
         * upon display of the DE which has captured the mouse.
         *
         * See also the comments in ShowNote (hmessage.c) for how
         * the cursor is set when creating a note.
         */

        FSetCursor(icurs);
        break;

      case NAV_MOUSEDOWN:
        ClickLayout( qde, *qpt );    /* Tell Frame Mgr. about click */
        break;

      case NAV_MOUSEUP:   /* This is where our dilemma occurs */
        break;

      default:
        ;
      }
    }
  UnlockHde(hde);

  return;
  }   /* MouseInFrame() */



/***************
 *
 - FScrollHde
 -
 * purpose
 *   Scroll topic window
 *
 * arguments
 *   HDE     hde     Handle to Display Environment
 *   SCRLAMT amount  amount to scroll by.  See 'navcnst.h' for values
 *   SCRLDIR dir     direction in which to scroll.  See 'navcnst.h'
 *   WORD    wMult   Amout to multiply scroll by (i.e. two lines or 3 lines)
 *
 * return value
 *   Returns fTrue if it actually scrolled the amount requested, and
 *   fFalse otherwise (generally due to reaching the end of the document.)
 *
 * notes
 *   This WILL NOT update the topic window, or the scroll bar.
 *   The new scroll bar position will be communicated to the Applet
 *   somehow.  (TBD:  Will Applet ask for it?)
 *   Expose/refresh events will be generated from (the graphics layer?)
 *   (Under Win, this is done automatically by Scroll function.  On
 *   Mac, the blitting operation (which calls Toolbox Scroll fcn) will
 *   itself post expose events!  This implies that Nav's RefreshHde()
 *   will be called.
 *   Scrolling down in the helpfile means that what's on the screen
 *   goes UP!
 *
 **************/
#ifdef SCROLL_TUNE
#pragma alloc_text(SCROLLER_TEXT, FScrollHde)
#endif
_public BOOL FAR PASCAL FScrollHde( hde, scrlamt, scrldir, wMult )
HDE       hde;
SCRLAMT   scrlamt;
SCRLDIR   scrldir;
WORD      wMult;
  {
  QDE qde;
  PT  dpt;                              /* amount in pixels to scroll       */
  PT dptActual;                         /* Amount actually scrolled         */
  BOOL fSucceed;                        /* Return result                    */
  INT amtGross;                         // amount of gross movement

  if (hde == nilHDE)
    return fFalse;

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

  /*  Don't even try to scroll a glossary */
  if (qde->deType == deNote)
    {
    UnlockHde( hde );
    return fFalse;
    }

#ifdef UDH
  if (fIsUDHQde(qde)) {
    fSucceed = VwAction (qde->hvw, ACT_SCROLL | (scrldir << 4) | scrlamt, (DWORD)0);
    if (fSucceed)
       InvalidateLayoutRect(qde);
    }
  else
#endif
    {

    amtGross = 0;
    switch (scrlamt)
      {
      case SCROLL_END:
        amtGross = MAX_SCROLL;

      case SCROLL_HOME:   /* Equivalent to placing thumb at beginning */
        if (   (scrldir & SCROLL_VERT)
            && ((qde->deType != deTopic) || qde->fVerScrollVis)
           )
          {
          MoveLayoutToThumb(qde, amtGross, SCROLL_VERT);
          InvalidateLayoutRect(qde);
          }
        if (   (scrldir & SCROLL_HORZ)
            && ((qde->deType != deTopic) || qde->fHorScrollVis)
           )
          {
          MoveLayoutToThumb(qde, amtGross, SCROLL_HORZ);
          InvalidateLayoutRect(qde);
          }
        fSucceed = fTrue;
        break;

      default:
        /* All of these involve a scroll command to Frame Manager */
        dpt.x = dpt.y = 0;

        switch (scrlamt)    /* Check for other scroll amounts */
          {
          case SCROLL_LINEDN:
            if (scrldir & SCROLL_VERT)
              dpt.y = -SCROLL_YAMOUNT * wMult;
            if (scrldir & SCROLL_HORZ)
              dpt.x = -SCROLL_YAMOUNT * wMult;
            break;

          case SCROLL_LINEUP:
            if (scrldir & SCROLL_VERT)
              dpt.y = SCROLL_YAMOUNT * wMult;
            if (scrldir & SCROLL_HORZ)
              dpt.x = SCROLL_YAMOUNT * wMult;
            break;

          case SCROLL_PAGEUP:
            if (scrldir & SCROLL_VERT)
              {
              dpt.y = qde->rct.bottom - qde->rct.top;
              if (dpt.y >= 2 * SCROLL_YAMOUNT)
                dpt.y -= SCROLL_YAMOUNT;
              }
            if (scrldir & SCROLL_HORZ)
              {
              dpt.x = qde->rct.right - qde->rct.left;
              if (dpt.x >= 2 * SCROLL_YAMOUNT)
                dpt.x -= SCROLL_XAMOUNT;
              }
            break;

          case SCROLL_PAGEDN:
            if (scrldir & SCROLL_VERT)
              {
              dpt.y = qde->rct.top - qde->rct.bottom;
              if (dpt.y <= 2 * -SCROLL_YAMOUNT)
                dpt.y += SCROLL_YAMOUNT;
              }
            if (scrldir & SCROLL_HORZ)
              {
              dpt.x = qde->rct.left - qde->rct.right;
              if (dpt.x <= 2 * -SCROLL_XAMOUNT)
                dpt.x += SCROLL_XAMOUNT;
              }
            break;

          default:
            AssertF( fFalse ); /* Bad scroll amount! */
          }

        /*------------------------------------------------------------*\
        | Check to see what scrolling is allowed for this de.
        \*------------------------------------------------------------*/
        if (qde->deType == deTopic && !qde->fHorScrollVis)
          dpt.x = 0;
        if (qde->deType == deTopic && !qde->fVerScrollVis)
          dpt.y = 0;

        /* dpt contains the amount we *want* to scroll by! */
        dptActual = DptScrollLayout(qde, dpt);
        ScrollLayoutRect(qde, dptActual);
        fSucceed = (dpt.x == dptActual.x && dpt.y == dptActual.y);

        break;
      }
    }
  UnlockHde(hde);

  return fSucceed;
  }   /* ScrollHde() */


/***************
 *
 - VOID FAR PASCAL MoveToThumbHde(hde, scrlpos, scrldir)
 -
 * purpose
 *   Requests an update of the window to match the thumb
 *
 * arguments
 *   HDE     hde     Handle to Display Environment
 *   UWORD   scrlpos New position of scroll bar
 *   SCRLDIR scrldir SCROLL_HORZ or SCROLL_VERT
 *
 **************/

_public VOID FAR PASCAL MoveToThumbHde(hde, scrlpos, scrldir)
HDE     hde;
UWORD   scrlpos;
SCRLDIR scrldir;
  {
  QDE qde;

  AssertF(hde != nilHDE);
  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

  InvalidateLayoutRect(qde);

#ifdef UDH
  if (fIsUDHQde(qde))
    VwAction (qde->hvw, ACT_THUMB | scrldir, (DWORD)scrlpos);
  else
#endif
    MoveLayoutToThumb(qde, scrlpos, scrldir);

  UnlockHde(hde);
  }


/***************
 *
 - SetScrollQde
 -
 * purpose
 *   Set the position of the scroll bar thumb
 *
 * arguments
 *   QDE     qde     Pointer to Display Environment
 *   UWORD   scrlpos New position of scroll bar
 *   SCRLDIR scrldir SCROLL_HORZ or SCROLL_VERT
 *
 **************/
#ifdef SCROLL_TUNE
#pragma alloc_text(SCROLLER_TEXT, SetScrollQde)
#endif
_public VOID FAR PASCAL SetScrollQde( qde, scrlpos, scrldir )
QDE     qde;
UWORD   scrlpos;
SCRLDIR scrldir;
  {
  if (scrldir & SCROLL_VERT)
    SetScrollPosQde(qde, (LONG)scrlpos, SBR_VERT);
  else
    SetScrollPosQde(qde, (LONG)scrlpos, SBR_HORZ);
  }

#if 0
// REVIEW: as far as I can tell, this is unused. 16-Apr-1990 LN
//
/***************
 *
 - IGetScrollQde
 -
 * purpose
 *   Get current location of scroll bar
 *
 * arguments
 *   QDE qde         Pointer to Display Environment
 *   SCRLDIR scrldir Which bar?  SCROLL_HORZ or SCROLL_VERT?
 *
 * return value
 *   Position on scroll bar -- range is assumed to be 32K.
 *
 **************/

_public UWORD FAR PASCAL IGetScrollQde(qde, scrldir)
QDE     qde;
SCRLDIR scrldir;
  {
  return (UWORD)IGetScrollPosQde(qde, scrldir);
  }
#endif


/***************
 *
 - RefreshHde
 -
 * purpose
 *   Refresh part or all of topic window
 *
 * arguments
 *   HDE   Hde   Handle to Display Environment
 *   QRCT  qrct  Rectangle to be updated
 *
 * return value
 *   None.  Will assert if bad handle is passed down.
 *
 * notes
 *   Should this default to the whole region if qrct is qNil?
 *
 **************/

_public VOID FAR PASCAL RefreshHde( hde, qrct )
HDE   hde;
QRCT  qrct;
  {
  QDE qde;

  if (hde == nilHDE)
    return;

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

  /*--------------------------------------------------------------------------*\
  | Set up the default foreground and background colors.                       |
  \*--------------------------------------------------------------------------*/
  FSetColors( qde );

#ifdef UDH
  if (fIsUDHQde(qde))
    {
    assert (QDE_HDB(qde));

    // There's a valid case when a context of the form "filename!123" is
    // requested, and 123 does not exist, in which case the "htp" will not
    // have been set.
    //
    if (qde->htp)
      {
      if (!qde->hvw)
        qde->hvw = VwCreate (qde->htp, qrct, qde->hwnd, qde->coFore, qde->coBack);
      assert (qde->hvw != hvwNil);
      if (qde->hvw == hvwOOM)
        {
        qde->hvw = hvwNil;
        GenerateMessage(MSG_ERROR, (LONG) wERRS_OOM, (LONG) wERRA_RETURN);
        }
      }
    if (qde->hvw)
      VwDisplay (qde->hvw, &qde->rct, qde->hds);
    }
  else
#endif
    DrawLayout( qde, qrct);

  UnlockHde(hde);

  return;
  }

/***************
 *
 - SetHds
 -
 * purpose
 *   Set the Display Surface field of DE
 *
 * argumnts
 *   HDE hde   Handle to Display Environment
 *   HDS hds   Handle to Display Surface, or (HDS)hNil to clear it
 *
 * notes
 *   Under Windows (where HDS's are HDC's), HDS's are a scarce resource.
 *   The Applet is responsible for setting the HDS associated with a
 *   DE using this call, and for releasing it appropriately (unnecessary
 *   on Mac, where HDS's are grafports).  This means that Applet
 *   (the Windows applet in particular) needs to know which Nav fcns
 *   might try to do some drawing.  See the other headers for this info.
 *
 **************/
#ifdef SCROLL_TUNE
#pragma alloc_text(SCROLLER_TEXT,SetHds)
#endif
_public VOID FAR PASCAL SetHds( hde, hds )
HDE hde;
HDS hds;
  {
  QDE qde;

  if (hde == nilHDE)
    return;

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

  if ( qde -> hds )
    DeSelectFont(qde->hds);

  qde->hds = hds;

#if 1
  FSetColors( qde );
#endif

  UnlockHde( (GH)hde );

  return;
  }
#ifdef DEADROUTINE

/***************
 *
 - CbTopicQde
 -
 * purpose
 *   Gives the size of the topic NOT including the topic FC.  That is
 *   the return value represents the size of all the displayable FCs.
 *
 * arguments
 *   QDE   qde  - far pointer to the de.
 *
 * return value
 *   size of the topic
 *
 **************/

_public ULONG FAR PASCAL CbTopicQde(qde)
QDE qde;
  {
                                        /* REVIEW:  Rewrite as a macro      */
  AssertF(qde->top.cbTopic > 0L);
  return qde->top.cbTopic;
  }
#endif

#if 0
// REVIEW: as far as I can tell, this is unused. 16-Apr-1990 LN
//

/***************
 *
 * TLPCurrentHde
 *
 * purpose
 *   Gives a TLP that will allow the layout manager to recreate the
 *   the current screen (given the windows is not resized).
 *
 * arguments
 *   HDE   hde  - handle to a display environment.
 *
 * return value
 *   Current TLP.
 *
 **************/

_public TLP FAR PASCAL TLPCurrentHde(hde)
HDE hde;
  {
  TLP tlp;
  QDE qde;

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

  tlp = TLPGetCurrentQde(qde);

  UnlockHde(hde);

  return tlp;
  }
#endif

/***************
 *
 - PtGetLayoutSizeHde
 -
 * purpose
 *   Gets the size of the current text layout
 *
 * arguments
 *   HDE  hde - handle to display environment
 *
 * return value
 *   Point with the width as the x value and the height as the y.
 *
 *
 **************/

POINT FAR PASCAL PtGetLayoutSizeHde(hde)
HDE hde;
  {
  QDE qde;
  POINT pt;


  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

  pt = PtGetLayoutSize(qde);

  UnlockHde(hde);

  return pt;
  }

/* EOF */
