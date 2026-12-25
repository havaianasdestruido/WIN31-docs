/*----------------------------------------------------------------------------*
 |                                                                            |
 | NAVSRCH.C                                                                  |
 |                                                                            |
 | Copyright (C) Microsoft Corporation 1990.                                  |
 | All Rights reserved.                                                       |
 |                                                                            |
 |----------------------------------------------------------------------------|
 |                                                                            |
 | Module Intent:                                                             |
 |                                                                            |
 | Handles requests to navigate through the current search set.  The search   |
 | set is owned by the Match Manager.  This code in turn makes requests of    |
 | the Match Manager.  The end result of any navigation request is a return   |
 | code and a logical address.  There are other commands which may not yield  |
 | any logical address.                                                       |
 |                                                                            |
 | Current Owner: KevynCT                                                     |
 |                                                                            |
 | Revision History:                                                          |
 |                                                                            |
 | 90/07/17   kevynct   Created                                              |
 | 90/11/29   Robertbu  #ifdef'ed out a dead routine
 | 90/12/03   LeoN      PDB changes
 | 90/12/17   LeoN      Comment out UDH
 | 91/07/30   LeoN      HELP31 #1244: remove fHiliteMatches from DE. Add
 |                      FSet/GetMatchState
 | 91/08/06   LeoN      HELP31 #1251: Don't call DrawSearchMatches on the
 |                      toggle of highlight state, since the window will be
 |                      completely redrawn anyway.
 |----------------------------------------------------------------------------|
 | Released by Development:     (date)                                        |
 +----------------------------------------------------------------------------*/
#ifdef WIN
#define NOCOMM
#define H_WINSPECIFIC
#endif  /* WIN */

#define H_ASSERT
#define H_API
#define H_NAV
#define H_RC
#define H_SRCHMOD
#define H_RAWHIDE
#include <help.h>

RC FAR PASCAL RcProcessNavSrchCmd(hde, wNavSrchCmd, qla)
HDE hde;
WORD wNavSrchCmd;
QLA qla;
  {
  QDE qde;
  RC  rc;
  WORD wPos;
  LA   la;

  if (hde == hNil)
    return rcBadHandle;

  qde = QdeLockHde(hde);
  switch (wNavSrchCmd)
    {
    case wNavSrchInit:
      rc = rcSuccess;
      break;
    case wNavSrchFini:
      rc = rcSuccess;
      break;
    case wNavSrchHiliteOn:
    case wNavSrchHiliteOff:
      if (FGetMatchState() != (wNavSrchCmd == wNavSrchHiliteOn))
        {
        /* We no longer call DrawSearchMatches here. As it turns out, the
         * window will be completely redrawn anyway, since the caller will
         * do an InvalidateRect on the topic window.
         *
         * The original intent was that DrawSearchMatches would redraw ONLY
         * the highlights, and make the InvalidateRect uneccessary. However
         * there's some kind of bug that causes this call to draw the
         * highlights off position. The solution for now is to avoid that,
         * and just repaint the topic.
         *
         * 06-Aug-1991 LeoN
         */
        /* DrawSearchMatches(qde, fTrue); */
        SetMatchState (wNavSrchCmd == wNavSrchHiliteOn);
        return rcSuccess;
        }
      return rcFailure;
      break;
    case wNavSrchQuerySearchable:
      rc = (FSearchModuleExists(qde) && QDE_HRHFT(qde) != hNil
#ifdef UDH
            && !fIsUDHQde(qde)
#endif
           )
        ? rcSuccess : rcFailure;
      break;
    case wNavSrchQueryHasMatches:
      rc = (FSearchMatchesExist(qde)) ? rcSuccess : rcFailure;
      break;
    case wNavSrchCurrTopic:
      rc = RcGetCurrentMatch(qde, (QLA)&la);
      break;
    case wNavSrchFirstTopic:
    case wNavSrchLastTopic:
      wPos = (wNavSrchCmd == wNavSrchFirstTopic) ? wMMMoveFirst : wMMMoveLast;
      rc = RcMoveTopicCursor(qde, wMMMoveRelative, wPos);
      if (rc != rcFailure)
        RcGetCurrentMatch(qde, (QLA)&la);
      break;
    case wNavSrchPrevTopic:
    case wNavSrchNextTopic:
      wPos = (wNavSrchCmd == wNavSrchPrevTopic) ? wMMMovePrev : wMMMoveNext;
      rc = RcMoveTopicCursor(qde, wMMMoveRelative, wPos);
      if (rc != rcFailure)
        RcGetCurrentMatch(qde, (QLA)&la);
      break;
    case wNavSrchPrevMatch:
    case wNavSrchNextMatch:
      rc = RcGetPrevNextHiddenMatch(qde, (QLA)&la,
       wNavSrchCmd == wNavSrchPrevMatch);
      break;
    default:
     NotReached();
    }

  if (qla != qNil)
    *qla = la;

  UnlockHde(hde);
  return rc;
  }


#ifdef RAWHIDE

//////////// NOT USED ANYWHERE?
#ifdef DEADROUTINE
BOOL FAR PASCAL FRawhideSearchableHde(hde)
HDE hde;
  {
  QDE  qde;
  BOOL fRet;

  qde = (QDE) QdeLockHde(hde);
  fRet = FSearchModuleExists(qde) && QDE_HRHFT(qde) != hNil;
  fRet &= !fIsUDHQde(qde);
  UnlockHde(hde);
  return fRet;
  }
#endif
////////////////

/***************************************************************************
 *
 -  Name:       CallSearch
 -
 *  Purpose
 *
 *  Arguments
 *
 *  Returns
 *
 *  +++
 *
 *  Notes
 *
 ***************************************************************************/

_public RC FAR PASCAL RcCallSearch(hde, hwnd)
HDE hde;
HWND hwnd;
  {
  QDE qde;
  RC  rc;

  qde = (QDE) QdeLockHde(hde);
  if (FSearchModuleExists(qde) && QDE_HRHFT(qde) != hNil)
    {
    rc = RcSetMatchList(qde, hwnd);
    if (rc == rcSuccess)
      rc = RcResetMatchManager(qde);
    }
  else
    rc = rcFailure;
  UnlockHde(hde);
  return rc;
  }
#endif  /* RAWHIDE */

RC FAR PASCAL RcResetCurrMatchFile(hde)
HDE  hde;
  {
  RC   rc = rcFailure;
  QDE  qde;
  char rgch[cbName];

  qde = (QDE) QdeLockHde(hde);
  if ((rc = RcGetCurrMatchFile(qde, rgch)) == rcSuccess)
    {
    rc = (FWinHelp(rgch, cmdSrchSet, (LONG)QDE_HRHFT(qde))) ? rcSuccess :
     rcFailure;
    }
  UnlockHde(hde);
  return rc;
  }
