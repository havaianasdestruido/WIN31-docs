/****************************************************************************/
/*									    */
/*  WMMINMAX.C -							    */
/*									    */
/*	Window Minimize/Maximize Routines				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"

HWND CalcMinZOrder(HWND hwndMinimize);

/*--------------------------------------------------------------------------*/
/*									    */
/*  ISV_InitMinMaxInfo() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ISV_InitMinMaxInfo(HWND hwnd)

{
  CHECKPOINT *pcp;

  /* rgpt[0] = Minimized size
   * rgpt[1] = Maximized size
   * rgpt[2] = Maximized position
   * rgpt[3] = Minimum tracking size
   * rgpt[4] = Maximum tracking size
   */

  pcp = (CHECKPOINT *)InternalGetProp(hwnd, PROP_CHECKPOINT, INTERNAL_PROP);

  rgptMinMaxWnd[0] = rgptMinMax[0];
  if (TestWF(hwnd, WFSIZEBOX))
    {
      rgptMinMaxWnd[1] = rgptMinMax[1];
      if (pcp && pcp->ptMax.x != -1)
          rgptMinMaxWnd[2] = pcp->ptMax;
      else
          rgptMinMaxWnd[2] = rgptMinMax[2];
    }
  else
    {
      rgptMinMaxWnd[1].x = cxScreen + (cxBorder << 2);
      rgptMinMaxWnd[1].y = cyScreen + (cyBorder << 2);
      if (pcp && pcp->ptMax.x != -1)
          rgptMinMaxWnd[2] = pcp->ptMax;
      else
        {
          rgptMinMaxWnd[2].x = -cxBorder;
          rgptMinMaxWnd[2].y = -cyBorder;
        }
    }

  if (TestWF(hwnd, WFCAPTION))
      /* Only enforce min tracking size for windows with captions */
      rgptMinMaxWnd[3] = rgptMinMax[3];
  else
    {
      rgptMinMaxWnd[3].x = cxBorder;
      rgptMinMaxWnd[3].y = cyBorder;
    }

  rgptMinMaxWnd[4] = rgptMinMax[4];
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ISV_ValidateMinMaxInfo() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ISV_ValidateMinMaxInfo(HWND hwnd)

{
  int	iNoOfBitmaps = 0;
  int	cx, cy;

  /* The minimized size may not be set by the user.
   *
   * The minimun tracking size may not be smaller than user's default.
   *
   * lppoint[0] = Minimized size
   * lppoint[1] = Maximized size
   * lppoint[2] = Maximized position
   * lppoint[3] = Minimum tracking size
   * lppoint[4] = Maximize tracking size
   */

  if (TestWF(hwnd, WFMINBOX))
    {
      /* Don't let user set minimized size */
      rgptMinMaxWnd[0].x = rgptMinMax[0].x;
      rgptMinMaxWnd[0].y = rgptMinMax[0].y;
    }

  /* Now the min track size is determined by the number of bitmaps present
   * in the caption;
   * Fix for Bug #7986 --SANKAR-- 06/12/91 --
   */
  if(TestWF(hwnd, WFSYSMENU))
      iNoOfBitmaps++;
  if(TestWF(hwnd, WFMAXBOX))
      iNoOfBitmaps++;
  if(TestWF(hwnd, WFMINBOX))
      iNoOfBitmaps++;

  /* WFCAPTION == WFBORDER | WFDLGFRAME; So, when we want to test for the 
   * presence of CAPTION, we must test for both the bits. Otherwise we 
   * might mistake WFBORDER or WFDLGFRAME to be a CAPTION.
   */
  if (TestWF(hwnd, WFBORDERMASK) == (BYTE)LOBYTE(WFCAPTION))
    {
      /* Only enforce min tracking size for windows with captions */
      rgptMinMaxWnd[3].x = max(rgptMinMaxWnd[3].x, (cxSzBorderPlus1 * 2) + 
	                     (oemInfo.bmFull.cx * iNoOfBitmaps));
      rgptMinMaxWnd[3].y = max(rgptMinMaxWnd[3].y, rgptMinMax[3].y);
    }
  else
    {
      /* We must not allow a window to be sized smaller 
       * than the border thickness -- SANKAR -- 06/12/91 --
       */
      if(TestWF(hwnd, WFSIZEBOX))
        {
	  cx = cxSzBorderPlus1;
	  cy = cySzBorderPlus1;
	} 
      else
        {
	  cx = cxBorder;
	  cy = cyBorder;
	}
      rgptMinMaxWnd[3].x = max(rgptMinMaxWnd[3].x, cx * 2);
      rgptMinMaxWnd[3].y = max(rgptMinMaxWnd[3].y, cy * 2);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InitSendValidateMinMaxInfo() -					    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Common routine used in User to initialize the minmax structure, send the
 * WM_GETMINMAXINFO message to the window, and then validate the minmax
 * structure.  We must lock User's DS before we send the message since we
 * are passing a long pointer to the structure which is in our DS.
 */

void FAR PASCAL InitSendValidateMinMaxInfo(hwnd)

HWND hwnd;

{
  ISV_InitMinMaxInfo(hwnd);
  SendMessage(hwnd, WM_GETMINMAXINFO, 0, (LPARAM)(LPPOINT)rgptMinMaxWnd);
  ISV_ValidateMinMaxInfo(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MinMaximize() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* cmd = SW_MINIMIZE, SW_SHOWMINNOACTIVE, SW_SHOWMINIZED,
 *	 SW_SHOWMAXIMIZED, SW_SHOWNOACTIVE, SW_NORMAL
 *
 * fKeepHidden = TRUE means keep it hidden. FALSE means show it.
 *	this is always false, except in the case we call it from
 *	createwindow(), where the wnd is iconic, but hidden.  we
 *	need to call this func, to set it up correctly so that when
 *	the app shows the wnd, it is displayed correctly.
 */

HWND FAR PASCAL MinMaximize(hwnd, cmd, fKeepHidden)
register HWND hwnd;
WORD	      cmd;
BOOL	      fKeepHidden;
{
  RECT	rc;
  RECT	rcWindow;
  RECT	rcRestore;
  BOOL	fShow = FALSE;
  BOOL	fSetFocus = FALSE;
  BOOL	fShowOwned = FALSE;
  BOOL	fSendActivate = FALSE;
  BOOL  fShowIconTitle = FALSE;
  int	swpFlags = 0;
  HWND	hwndAfter = NULL;
  HWND	hwndT;
  register CHECKPOINT *pcp;

  rcWindow = hwnd->rcWindow;
  OffsetRect(&rcWindow,
	      -hwnd->hwndParent->rcClient.left,
	      -hwnd->hwndParent->rcClient.top);

  if ((pcp = CkptRestore(hwnd, rcWindow)) == NULL)
      goto Exit;

  /* Save the restore size before we set it to the new value. */
  CopyRect(&rcRestore, &pcp->rcNormal);

  /* First ask the CBT hook if we can do this operation. */
  if ((BOOL)(DWORD)CallHook(HCBT_MINMAX, (WPARAM)hwnd, (LPARAM)(DWORD)cmd, WH_CBT))
      goto Exit;

  /* rgpt[0] = Minimized size
   * rgpt[1] = Maximized size
   * rgpt[2] = Maximized position
   * rgpt[3] = Minimum tracking size
   * rgpt[4] = Maximize tracking size
   */

  /* another MDI window is being maximized, and we want to restore this one
   * to it's pre-maximization state... if we change the zorder or the
   * activation, we'll screw things up.  SW_MDIRESTORE is defined in
   * winmgr.h, not windows.h, since it can only be used inside USER
   */
  if (cmd==SW_MDIRESTORE)
    {
      swpFlags |= SWP_NOZORDER | SWP_NOACTIVATE;
      if (pcp->fWasMinimizedBeforeMaximized)
	  cmd=SW_SHOWMINIMIZED;
      else
	  cmd=SW_SHOWNORMAL;
    }

  switch (cmd)
    {
      case SW_MINIMIZE:	       /* Bottom of zorder, make top-level active */
      case SW_SHOWMINNOACTIVE: /* Bottom of zorder, don't change activation */
          if (hwndActive != NULL)
              swpFlags |= SWP_NOACTIVATE;

          hwndAfter = CalcMinZOrder(hwnd);

          if (hwndAfter == NULL)
              swpFlags |= SWP_NOZORDER;

	  /*** FALL THRU ***/

      case SW_SHOWMINIMIZED:	  /* Top of zorder, make active */
	  /* If already minimized and visible, go away now... */
	  if (TestWF(hwnd, WFMINIMIZED) && TestWF(hwnd, WFVISIBLE))
	      return(NULL);

	  /* Force a show. */
	  fShow = TRUE;

	  /* show the icon title
	   */
	  fShowIconTitle = TRUE;

	  /* If already minimized, then don't change parking spot (just show).
	   */
	  if (TestWF(hwnd, WFMINIMIZED))
	    {
	      swpFlags |= SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE;
	      goto Showit;
	    }

	  SetRect(&rc, 0, 0, rgptMinMax[0].x, rgptMinMax[0].y);

	  if (!pcp->fDragged)
	    {
	      pcp->ptMin.x = pcp->ptMin.y = -1;
	    }

	  if (pcp->ptMin.x == -1)
	    {
	      ParkIcon(hwnd, pcp);
	    }

	  OffsetRect(&rc, pcp->ptMin.x, pcp->ptMin.y);
	  ShowOwnedWindows(hwnd, SW_PARENTCLOSING);

	  for (hwndT = hwndFocus; hwndT; hwndT = hwndT->hwndParent)
	    {
	      /* if we or any child has the focus, punt it away
	       */
	      if (hwndT == hwnd)
		{
		  if (TestwndChild(hwnd))
		      SetFocus(hwnd->hwndParent);
		  else
		      SetFocus(NULL);
		  break;
		}
	    }

          /* Save the maximized state so that we can restore the window to
	   * its maximized state.
	   */
	  if (TestWF(hwnd,WFMAXIMIZED))
	      pcp->fWasMaximizedBeforeMinimized = 1;
	  else
	      pcp->fWasMaximizedBeforeMinimized = 0;

	  SetWF(hwnd, WFMINIMIZED);
	  ClrWF(hwnd, WFMAXIMIZED);

	  // The children of this window are now no longer visible.
	  // Ensure that they no longer have any update regions...
	  //
	  for (hwndT = hwnd->hwndChild; hwndT; hwndT = hwndT->hwndNext)
	      ClrFTrueVis(hwndT);

	  // Ensure that the client area gets recomputed, and make
	  // sure that no bits are copied when the size is changed.
	  //
	  swpFlags |= (SWP_DRAWFRAME | SWP_NOCOPYBITS);
	  break;

      case SW_SHOWNOACTIVATE:
          if (hwndActive != NULL)
              swpFlags |= SWP_NOACTIVATE;
	  /*** FALL THRU ***/

      case SW_RESTORE:
          /* If restoring a minimized window that was maximized before
           * being minimized, go back to being maximized.
           */
          if (TestWF(hwnd, WFMINIMIZED) && pcp->fWasMaximizedBeforeMinimized)
              cmd = SW_SHOWMAXIMIZED;
          else
              cmd = SW_NORMAL;
	  /*** FALL THRU ***/

      case SW_NORMAL:
      case SW_SHOWMAXIMIZED:
	  if (cmd == SW_SHOWMAXIMIZED)
	    {
	      /* If already maximized and visible, go away now... */
	      if (TestWF(hwnd, WFMAXIMIZED) && TestWF(hwnd, WFVISIBLE))
		  return(NULL);

              /* If calling from CreateWindow, don't let the thing become
               * activated by the SWP call below.  Acitvation will happen
               * on the ShowWindow done by CreateWindow or the app.
               */
              if (fKeepHidden)
                  swpFlags |= SWP_NOACTIVATE;

	      /* needed for MDI's auto-restore behaviour
	       * craigc
	       */
	      pcp->fWasMinimizedBeforeMaximized
		  = (TestWF(hwnd,WFMINIMIZED) != 0);

	      InitSendValidateMinMaxInfo(hwnd);
	    }

	  /* If currently minimized, show windows' popups. */
	  if (TestWF(hwnd, WFMINIMIZED))
	    {
	      /* Send WM_QUERYOPEN to make sure this window should be 
		 unminimized. */
	      if (!SendMessage(hwnd, WM_QUERYOPEN, 0, 0L))
                  return(NULL);

	      fShowOwned = TRUE;
	      fSetFocus = TRUE;
         /*
         ** Condition added before setting fSendActivate prevents
         ** WM_ACTIVATE message from reaching a child window
         ** Fix for bug #2868 -- JEFFBOG
         ** Possible backwards compatability problems if a pre-3.1
         ** app relies on WM_ACTIVATE reaching the child
         */
	      if (!TestWF(hwnd, WFCHILD))
            fSendActivate = TRUE;
	      swpFlags |= SWP_NOCOPYBITS;
	      ShowIconTitle(hwnd,FALSE);
	    }

	  if (cmd == SW_SHOWMAXIMIZED)
	    {
	      SetRect(&rc, 0, 0, rgptMinMaxWnd[1].x, rgptMinMaxWnd[1].y);
	      OffsetRect(&rc, rgptMinMaxWnd[2].x, rgptMinMaxWnd[2].y);
	      SetWF(hwnd, WFMAXIMIZED);
	    }
	  else
	    {
	      CopyRect(&rc, &rcRestore);
	      ClrWF(hwnd, WFMAXIMIZED);
	    }

	  ClrWF(hwnd, WFMINIMIZED);

	  // Ensure that client area gets recomputed, and that
	  // the frame gets redrawn to reflect the new state.
	  //
	  swpFlags |= SWP_DRAWFRAME;
    }

  // For the iconic case, we need to also show the window because it
  // might not be visible yet.
  //
Showit:
  if (!fKeepHidden && (fShow || !TestWF(hwnd, WFVISIBLE)))
      swpFlags |= SWP_SHOWWINDOW;

  // BACKWARD COMPATIBILITY HACK:
  //
  // Because SetWindowPos() won't honor sizing, moving and SWP_SHOWWINDOW
  // at the same time in version 3.0 or below, we call DeferWindowPos()
  // directly here.
  //
  EndDeferWindowPos(
      DeferWindowPos(
	  BeginDeferWindowPos(1),
	      hwnd, hwndAfter, rc.left, rc.top,
	      rc.right - rc.left, rc.bottom - rc.top, swpFlags));

  if (fShowOwned)
      ShowOwnedWindows(hwnd, SW_PARENTOPENING);

    /*
    ** For SW_MINIMIZE, activate the previously active window,
    ** provided that window still exists and is a NORMAL window
    ** (NORMAL = not minimized, disabled, or invisible).  If it
    ** is not NORMAL, then activate the first non-WS_EX_TOPMOST
    ** window that is NORMAL.
    */
    if ((cmd == SW_MINIMIZE) && (hwnd->hwndParent == hwndDesktop))
    {
        BOOL fPrevCheck = (hwndActivePrev != NULL);
        HWND hwndFirstNormal;

        if (!(hwndFirstNormal = GetLastTopMostWindow()))
            hwndFirstNormal = hwnd->hwndParent->hwndChild;

        hwndT = (fPrevCheck) ? hwndActivePrev : hwndFirstNormal;

        for ( ; hwndT ; hwndT = hwndT->hwndNext)
        {
#ifdef DBCS
            /* Bypass Kanji conversion windows */
            if (TestCF(hwndT, CFKANJIWINDOW))
                continue;
#endif
            if (!TestWF(hwndT, WFMINIMIZED) && TestWF(hwndT, WFVISIBLE) && !TestWF(hwndT, WFDISABLED))
                break;

            if (fPrevCheck)
            {
                fPrevCheck = FALSE;
                hwndT = hwndFirstNormal;
            }
        }

        if (hwndT)
            ActivateWindow(hwndT, AW_USE);
        else
            ActivateWindow(hwnd, AW_SKIP);
    }

  /* If we need to show the icon title.... */
  if (fShowIconTitle && !fKeepHidden)
      ShowIconTitle(hwnd, TRUE);

  /* If going from iconic, insure the focus is in the window. */
  if (fSetFocus)
      SetFocus(hwnd);

  /* This was added for 1.03 compatibility reasons.  If apps watch
   * WM_ACTIVATE to set their focus, sending this message will appear
   * as if the window just got activated (like in 1.03).  Before this
   * was added, opening an iconic window never sent this message since
   * it was already active (but HIWORD(lParam) != 0).
   */
  if (fSendActivate)
      SendMessage(hwnd, WM_ACTIVATE, (WPARAM)TRUE, 0L);
Exit:
  return(NULL);
}

// Compute the Z-order of a window to be minimized.
//
// The strategy is to find the bottom-most sibling of hwndMinimize that
// shares the same owner, and insert ourself behind that.  We must also
// take into account that a TOPMOST window should stay among other TOPMOST,
// and vice versa.
//
// This code works for child windows too, since they don't have owners
// and never have WEFTOPMOST set.
//
// If NULL is returned, the window shouldn't be Z-ordered.
//
HWND CalcMinZOrder(HWND hwndMinimize)
{
    BYTE wTopmost = TestWF(hwndMinimize, WEFTOPMOST);
    HWND hwndAfter = NULL;
    HWND hwnd;

    for (hwnd = hwndMinimize->hwndNext; hwnd != NULL; hwnd = hwnd->hwndNext)
    {
        // If we've enumerated a window with that isn't the same topmost-wise
        // as hwndMinimize, we've gone as far as we can.
        //
        if (TestWF(hwnd, WEFTOPMOST) != wTopmost)
            break;

        if (hwnd->hwndOwner == hwndMinimize->hwndOwner)
            hwndAfter = hwnd;
    }
    return hwndAfter;
}
