/*****************************************************************************
*
*  HDEGET.C
*
*  Copyright (C) Microsoft Corporation 1989-1991.
*  All Rights reserved.
*
******************************************************************************
*
*  Module Intent
*
*  This module contains routines that get information from an HDE.  Note
*  that all routines in this file are non-destructive.
*
******************************************************************************
*
*  Current Owner: LeoN
*
******************************************************************************
*
*  Revision History:
* 02-Mar-1991 RobertBu  Created (from Navsup.c)
* 16-May-1991 LeoN      HELP31 #1063: Added FmGetHde
*
*****************************************************************************/

#define H_ASSERT
#define H_NAV
#define H_DE
#define H_RAWHIDE

#include <help.h>
#include "navpriv.h"
_subsystem(NAV);


/***************
 *
 - FShowTitles
 -
 * purpose
 *
 * Return fTrue if the file can have a non-scrolling region
 * and fFalse if it can't.
 * (3.0 files can't have non-scrolling regions.)
 *
 * arguments
 *   hde      Handle to Display Environment
 *
 * return value
 *   fTrue iff there can be a non-scrolling region
 *
 * note
 *   The reference to "titles" is an anachronism referring to the olden
 *   days when we just had a title instead of an authorable region.
 *
 **************/
_public BOOL FAR PASCAL FShowTitles(hde)
HDE   hde;
  {
  QDE qde;
  BOOL fRet;

  if (hde == nilHDE)
    return fFalse;
  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);
  fRet = QDE_HHDR(qde).wVersionNo != wVersion3_0;
  UnlockHde(hde);
  return fRet;
  }   /* FShowTitles */



/***************
 *
 - FShowBrowsebuttons
 -
 * purpose
 *   Figures out if the browse buttons should be displayed (i.e. is a 3.0
 *   help file.
 *
 * arguments
 *   hde      Handle to Display Environment
 *
 * return value
 *   fTrue iff the title window should display the title
 *
 **************/

_public BOOL FAR PASCAL FShowBrowseButtons( hde )
HDE   hde;
  {
  QDE qde;
  BOOL fRet;

  if (hde == nilHDE)
    return fFalse;

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

  if (QDE_HHDR(qde).wVersionNo == wVersion3_0)
    fRet = fTrue;
  else
    fRet = fFalse;

  UnlockHde(hde);
  return fRet;
  }   /* FShowBrowseButtons */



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

PUBLIC VOID FAR PASCAL GetRectSizeHde(hde, qrct)
HDE  hde;
QRCT qrct;
  {
  QDE  qde;

  Assert(hde != hNil);
  qde = QdeLockHde(hde);
  Assert(qde != qNil);
  if (qrct != qNil)
    *qrct = qde->rct;
  UnlockHde(hde);
  }


/***************
 *
 * FNextTopicHde
 *
 * purpose
 *   Retrieve address of next/prev topic
 *
 * arguments
 *   HDE   hde   Handle to Display Environment
 *   BOOL  fnext fTrue to go to next topic, fFalse to go to previous topic
 *
 * notes
 *   Asserts if bad handle is provided
 *   Accessed with macros in nav.h
 *
 **************/
_public BOOL FAR PASCAL FNextTopicHde( hde, fNext, qito, qla )

HDE   hde;
BOOL  fNext;
QI    qito;
QLA   qla;
  {
  QDE qde;

  qde = QdeLockHde(hde);
  AssertF(qde != qdeNil);

  if (qde->top.fITO)
    {
    Assert(qito != qNil);
    if (fNext)
      *qito = (INT) qde->top.mtop.next.ito;
    else
      *qito = (INT) qde->top.mtop.prev.ito;
    }
  else
    {
    Assert(qla != qNil);
    CbReadMemQLA( qla,
      (QB) (fNext ? &qde->top.mtop.next.addr : &qde->top.mtop.prev.addr), 
      QDE_HHDR(qde).wVersionNo );
    }

  UnlockHde(hde);
  return (qde->top.fITO);
  }


/***************
 *
 - GetCurrentTitleHde
 -
 * purpose
 *   Places upto cb-1 characters of the current title in a buffer.
 *   The string is then null terminated.  Written because we want
 *   procedures to take HDE parms instead of QDEs.
 *
 * arguments
 *   HDE   hde  - handle to the DE.
 *   QCH   qch  - pointer to buffer for title
 *   INT   cb   - size of the buffer.
 *
 * return value
 *   Nothing.
 *
 **************/

_public VOID FAR PASCAL GetCurrentTitleHde(hde, qch, cb)
HDE hde;
QCH qch;
INT cb;
  {
  QDE qde;

  qde = QdeLockHde( hde );

  // REVIEW: this test is redundant. It is repeated in GetCurrentTitleQde.
  // REVIEW: error test required for lock call above?
  // 16-Apr-1990 LN
  //
  if (qde->top.hTitle == hNil)          /* hNil means no topic title        */
    {
    *qch = '\0';
    UnlockHde( hde );
    return;
    }
  GetCurrentTitleQde( qde, qch, cb );
  UnlockHde( hde );
  }



/***************
 *
 - GetDETypeHde
 -
 * purpose
 *   Gets the DE type from the passed HDE
 *
 * arguments
 *   HDE   hde  - handle to the DE.
 *
 * return value
 *   The DE type.
 *
 **************/

_public WORD FAR PASCAL GetDETypeHde(hde)
HDE hde;
  {
  QDE qde;
  WORD wRet;

  if (hde == nilHDE)
    return deNone;

  qde = QdeLockHde( hde );
  wRet = qde->deType;
  UnlockHde( hde );
  return wRet;
  }

/***************************************************************************
 *
 -  Name: FmGetHde
 -
 *  Purpose:
 *  Returns the fm associated with the hde passed
 *
 *  Arguments:
 *  hde         - hde in which we are interested
 *
 *  Returns:
 *  Current fm from that hde
 *
 ***************************************************************************/
_public
FM FAR PASCAL FmGetHde (
HDE     hde
) {
  FM    fm;                             /* fm to return                     */

  fm = QDE_FM((QDE)QdeLockHde(hde));
  UnlockHde (hde);
  return fm;
  }
