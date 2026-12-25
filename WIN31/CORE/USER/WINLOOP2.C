/****************************************************************************/
/*									    */
/*  WINLOOP2.C -							    */
/*									    */
/*      Activation and Focus Functions                                      */
/*									    */
/****************************************************************************/

#include "user.h"

/*---------------------------------------------------------------------------*/
/*									     */
/*  SendFocusMessages() -                                                    */
/*									     */
/*---------------------------------------------------------------------------*/

// Send WM_KILLFOCUS and WM_SETFOCUS messages around.
//
// Note that the focus is actually changed BEFORE the WM_KILLFOCUS message
// is sent.
//
// hwndOldFocus may be destroyed during WM_KILLFOCUS processing!
//
void SendFocusMessages(register HWND hwndOldFocus, register HWND hwndNewFocus)
{
  hwndFocus = hwndNewFocus;

  if (hwndOldFocus != NULL)
  {
      DONTREVALIDATE();
      SendMessage(hwndOldFocus, WM_KILLFOCUS, (WPARAM)hwndNewFocus, 0L);
  }

  // Send the WM_SETFOCUS message, but only if the window we're setting
  // the focus to still has the focus!  This allows apps to prevent themselves
  // from losing the focus by catching the WM_NCACTIVATE message and returning
  // FALSE or by calling SetFocus() inside their WM_KILLFOCUS handler.
  //
  if (hwndNewFocus != NULL && hwndFocus == hwndNewFocus)
      SendMessage(hwndNewFocus, WM_SETFOCUS, (WPARAM)hwndOldFocus, 0L);
}

/*---------------------------------------------------------------------------*/
/*									     */
/*  ActivateApp() -							     */
/*									     */
/*---------------------------------------------------------------------------*/

/* ActivateApp() - EnumWindows call-back function to send the WM_ACTIVATEAPP
 *          message to the appropriate windows.
 *
 *          We search for windows whos HQ == HIWORD(lParam).  Once we find
 *	    one, we send a WM_ACTIVATEAPP message to that window.  The wParam
 *	    of the message is FALSE if the app is losing the activation and
 *          TRUE if the app is gaining the activation.  The lParam is the
 *          task handle of the app gaining the activation if wParam is FALSE
 *	    and the task handle of the app losing the activation if wParam
 *          is TRUE.
 *
 */

typedef struct
{
    HQ hqNotify;
    HQ hqActDeact;
    BOOL fActivating;
} AAS;
typedef AAS FAR* LPAAS;

BOOL CALLBACK ActivateApp(HWND hwnd, LPARAM lParam)
{
    LPAAS lpaas = (LPAAS)lParam;

    // Don't bother sending a message to these system windows
    //
    if (hwnd == hwndDesktop || hwnd == hwndSwitch || hwnd == hwndRealPopup)
	return(TRUE);

    if (hwnd->hq == lpaas->hqNotify)
    {
	HANDLE hTask = NULL;
	LPQ lpqActDeact;
	BOOL API IsBadWritePtr(LPVOID lp, WORD cb);

	// If the app losing the activation has exited since we started
	// the enumeration, the hq may no longer be valid.  If it isn't valid,
	// pass an hTask value of NULL along.
	//
	lpqActDeact = LpqFromHq(lpaas->hqActDeact);
	if (lpqActDeact && !IsBadWritePtr(lpqActDeact, sizeof(HQ)))
	    hTask = lpqActDeact->hTask;

	SendMessage(hwnd,
		    WM_ACTIVATEAPP,
		    (WPARAM)lpaas->fActivating,
		    MAKELPARAM(hTask, 0));
    }

    return(TRUE);
}


/*---------------------------------------------------------------------------*/
/*									     */
/*  FBadWindow() -							     */
/*									     */
/*---------------------------------------------------------------------------*/

BOOL _fastcall FBadWindow(HWND hwnd)
/* effects: returns true if this window shouldn't be a candidate for
 * activation.
 */
{
  return(hwnd == NULL
            || !IsWindow(hwnd)
            || !TestWF(hwnd, WFVISIBLE)
            || TestWF(hwnd, WFDISABLED)
#ifdef DBCS
            || TestCF(hwnd, CFKANJIWINDOW)
#endif
            || (hwnd->lpfnWndProc == TitleWndProc));
}


/*---------------------------------------------------------------------------*/
/*									     */
/*  ActivateThisWindow()                                                     */
/*									     */
/*---------------------------------------------------------------------------*/

/* This function is the workhorse for window activation.  It will attempt to
 * activate the hwnd specified.  The other parameters are defined as:
 *
 *  fMouse      This is TRUE if activation is changing due to a mouse click
 *              and FALSE if some other action caused this window to be
 *              activated.  This parameter determines the value of wParam
 *              on the WM_ACTIVATE message.
 *
 *  fSetFocus   This parameter is TRUE if this routine should set the focus
 *              to NULL.  If we are called from the SetFocus() function this
 *              will be FALSE indicating that we shouldn't screw with the
 *              focus.  Normally (if we are NOT called from SetFocus), we
 *              set the focus to NULL here and either the app or DefWindowProc
 *              sets the focus to the appropriate window.  If fSetFocus is
 *              FALSE, we don't want to do anything with focus.  The app may
 *              still do a SetFocus() when the WM_ACTIVATE comes through, but
 *              it will just be redundant on its part.
 */

BOOL FAR ActivateThisWindow(register HWND hwnd,
				   BOOL		 fMouse, 
				   BOOL		 fSetFocus)

{
  LPARAM lParam;
  register HWND     hwndT;
  CBTACTIVATESTRUCT CbtActivateParams;

  /* If hwnd is NULL, then we can't do anything */
  /* We shouldn't try to activate hwndDesktop; Otherwise, we end up 
   * screwing the z-order link lists miserably resulting in this
   * infinite loop hang.
   * Fix for Bug #11681 --SANKAR-- 09/13/91 --
   */
  if ((hwnd == NULL) || (hwnd == hwndDesktop))
      return FALSE;

  // If there is a system modal window up, and it's not the window
  // we're activating, don't let any other app perform any activation.
  // We have to let strange stuff like this occur during EndSession(),
  // because at this time apps will randomly try to activate themselves
  // (and become system modal at the same time).
  //
  if (!fEndSession && hwndSysModal && hwnd != hwndSysModal && HqCurrent() != hwndSysModal->hq)
    {
      DebugErr(DBF_WARNING, "Activation failed: system modal window is present");
      return(FALSE);
    }

  if (hwnd != hwndActive)
    {
      /* Ask the CBT hook whether it is OK to activate this window */
      if(IsHooked(WH_CBT))
        {
	  CbtActivateParams.fMouse = fMouse;
	  CbtActivateParams.hWndActive = hwndActive;
	  if((BOOL)(DWORD)CallHook(HCBT_ACTIVATE, (WPARAM)hwnd, (LPARAM)(LPSTR)&CbtActivateParams, WH_CBT))
              return(FALSE);
	}

      /* HACK HACK HACK...
       *
       *    If we're in ALT-TAB, then post the previously active window a
       *    ALT-key up message so the damned thing will exit...
       *
       *    CraigC
       */
      if (fInAltTab)
	{
	  PostMessage(hwndActive, WM_SYSKEYUP, (WPARAM)VK_MENU, 0L);
	}

      hwndActivePrev = hwndActive;

      /* Deactivate currently active window if possible. */
      if (hwndActivePrev != NULL)
	{
          /* The active window can prevent itself from loosing the
           * activation by returning FALSE to this WM_NCACTIVATE message
           */
          lParam = MAKELPARAM(hwnd, TestWF(hwndActivePrev, WFICONIC));
          if (!(BOOL)SendMessage(hwndActivePrev, WM_NCACTIVATE, (WPARAM)FALSE, lParam))
            {
              // If we are activating the system modal window, we must
              // allow it to be activated.  Otherwise, fail the
              // activation.
              //
              if (hwndSysModal && hwnd == hwndSysModal)
                {
                  DebugErr(DBF_WARNING, "WM_NCACTIVATE FALSE return ignored: activating sys modal window");
                }
              else
                {
                  return(FALSE);
                }
            }

          SendMessage(hwndActivePrev, WM_ACTIVATE, FALSE, lParam);
	}

      // If the activation changed while we were gone, we'd better
      // not send any more messages, since they'd go to the wrong window.
      // (and, they've already been sent anyhow)
      //
      if (hwndActivePrev != hwndActive)
          return FALSE;

      hwndActive = hwnd;

      // Make sure these guys are valid window handles.
      if (!IsWindow(hwndActivePrev))
          hwndActivePrev = NULL;

      if (!IsWindow(hwndActive))
          hwnd = hwndActive = NULL;

      if (fPaletteDisplay && (BOOL)SendMessage(hwnd, WM_QUERYNEWPALETTE, 0, 0L))
        {
	  SendMessage((HWND)0xFFFF, WM_PALETTEGONNACHANGE, (WPARAM)hwnd, 0L);
        }

      /* If the previously active window was minimized, it the icon and title
       * need to be redrawn in the inactive color.
       */
      if (hwndActivePrev && 
          TestWF(GetTopLevelWindow(hwndActivePrev), WFMINIMIZED))
	{
          RedrawIconTitle(hwndActivePrev);
	}

      /* If doing an end session, make new active window system modal. */
      if (fEndSession)
	  SetSysModalWindow(hwnd);

      /* If the window becoming active is not already the top window in the
       * Z-order, then call BringWindowToTop() to do so.
       */
      if (!TestWF(hwnd, WFCHILD))
        {
          /* Look for the first visible child of the desktop */
          hwndT = hwndDesktop->hwndChild;
          while (hwndT && (!TestWF(hwndT, WFVISIBLE)))
              hwndT = hwndT->hwndNext;

          if (hwnd != hwndT)
              BringWindowToTop(hwnd);
        }

      // Make sure window still exists.
      if (!IsWindow(hwnd))
          return(FALSE);

      /* If the new active window is associated with a different task than
       * the current active window, we need to send WM_ACTIVATEAPP message
       * to both.  We must send the deactivate message before the activate
       * message.  That is why we do two EnumWindows() calls.  We send these
       * messages to all top-level windows associated with the task in
       * question.
       */
      if (!fMessageBox && hwnd->hq != hqActive)
      {
	  AAS aas;
	  HQ hqActivePrev = hqActive;

          /* The WFNONCPAINT flag is set while these messages are being
           * sent so that frames are not changed while this happens.  I
           * don't know exactly why, but I didn't want to remove it.
           */
          if ((hwndT = hwndActivePrev) != NULL)
              SetWF(hwndActivePrev, WFNONCPAINT);

	  aas.hqNotify	  = hqActive;
	  aas.hqActDeact  = hwnd->hq;
	  aas.fActivating = FALSE;
	  EnumWindows(ActivateApp, (LPARAM)(LPAAS)&aas);

          hqActive = hwnd->hq;

	  aas.hqNotify	  = hwnd->hq;
	  aas.hqActDeact  = hqActivePrev;
	  aas.fActivating = TRUE;
	  EnumWindows(ActivateApp, (LPARAM)(LPAAS)&aas);

          if (hwndT != NULL)
              ClrWF(hwndT, WFNONCPAINT);

          // Make sure window still exists.
          if (!IsWindow(hwnd))
              return(FALSE);
      }

      /* If this window has already been drawn as active, set the
       * flag so that we don't draw it again.
       */
      if (TestWF(hwnd, WFFRAMEON))
	  SetWF(hwnd, WFNONCPAINT);

      /* Set most recently active window in owner/ownee list */
      hwndT = hwnd;
      while (hwndT->hwndOwner)
          hwndT = hwndT->hwndOwner;
      hwndT->hwndLastActive = hwnd;

      lParam = MAKELPARAM(hwndActivePrev, TestWF(hwndActive, WFICONIC));
      SendMessage(hwnd, WM_NCACTIVATE, (WPARAM)TRUE, lParam);
      SendMessage(hwnd, WM_ACTIVATE, (WPARAM)(fMouse ? 2 : 1), lParam);

      // Make sure window still exists.
      if (!IsWindow(hwnd))
          return(FALSE);

      ClrWF(hwnd, WFNONCPAINT);

      /* If ActivateThisWindow() is called from SetFocus() then fSetFocus
       * is FALSE.  In this case, we don't screw with the focus since the
       * SetFocus() function will do that for us.  Otherwise, we set the
       * focus to the newly activated window if the window with the focus
       * is not the new active window or one of its children.  Normally,
       * DefWindowProc() will set the focus.
       */
      if (fSetFocus && hwndFocus &&
	  hwndActive != GetTopLevelWindow(hwndFocus))
	{
          // Note that we set the focus to NULL if the new active window
          // is minimized.
          //
	  SendFocusMessages(hwndFocus, TestWF(hwndActive,WFMINIMIZED)
				     ? NULL : hwndActive);
	}

      /* If the newly active window is iconic, redraw its title in the
       * active color.
       */
      if (hwndActive && TestWF(hwndActive, WFMINIMIZED))
        {
          RedrawIconTitle(hwndActive);
        }

      /* Increment iActivatedWindow since we have activated a new window.
       * This global is examined in the menu loop and alt-tab code so that we
       * exit from menu mode if another window was activated while we were
       * doing whatever.
       */
      iActivatedWindow++;

      if (!timeLastInputMessage)
          /* If activation change occurred, reset the time we last received
           * input.
	   */
          timeLastInputMessage = GetCurrentTime();

      return(hwndActive == hwnd);
    }
  return(FALSE);
}

/*--------------------------------------------------------------------------*/
/*						    		            */
/*  SetFocus() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API ISetFocus(HWND hwnd)
{
  register HWND hwndTemp = NULL;

  if (!CheckHwndNull(hwnd))
      return((HWND)NULL);


  /* Special case if we are setting the focus to a null window */
  if (hwnd == NULL)
    {
      if ((BOOL)(DWORD)CallHook(HCBT_SETFOCUS, (WPARAM)hwnd, MAKELPARAM(hwndFocus, NULL), WH_CBT))
          return((HWND)NULL);
      /* Save old focus so that we can return it */
      hwndTemp = hwndFocus;
      SendFocusMessages(hwndFocus, hwnd);
      return(hwndTemp);
    }

  /* if the window recieving the focus or any of its ancestors is either
   * minimized or disabled, don't set the focus.
   */
  if (GetAppVer() < VER)
    {
      /* For 2.x app, we only want to check the very top level window. This is
       * because we will break Excel when try to set the focus to their mdi
       * children. Excel sometimes disables the background window on which the
       * mdi children lie so you would never be able to set the focus back to
       * the children.  
       */
      if (TestWF((hwndTemp=GetTopLevelWindow(hwnd)), WFDISABLED))
          return (NULL);
    }
  else
  for (hwndTemp = hwnd;; hwndTemp=hwndTemp->hwndParent)
    {
      if (TestWF(hwndTemp,WFMINIMIZED) || TestWF(hwndTemp,WFDISABLED))
          /* Don't change the focus if going to a minimized or disabled
	   * window.
	   */
	  return((HWND)NULL);

      if (!TestwndChild(hwndTemp))
	  break;
    }

  /* hwndTemp should now be the top level ancestor of hwnd
   */

  if (hwnd != hwndFocus)
    {
      if((BOOL)(DWORD)CallHook(HCBT_SETFOCUS, (WPARAM)hwnd, MAKELPARAM(hwndFocus, NULL), WH_CBT))
          return((HWND)NULL);

      /* Activation must follow the focus.  That is, setting the focus to
       * a particualr window means that the top-level parent of this window
       * must be the active window (top-level parent is determined by
       * following the parent chain until you hit a top-level guy).  So,
       * we must activate this top-level parent if it is different than
       * the current active window.
       */

      /* Only change activation if top-level parent is not the currently
       * active window.
       */
      if (hwndTemp != hwndActive)
        {
          if (!ActivateThisWindow(hwndTemp, FALSE, FALSE))
              return((HWND)NULL);

          // What if hwnd was destroyed?
          if (!IsWindow(hwnd))
              return (NULL);
        }

      /* Save current hwndFocus since we must return this.
       */
      hwndTemp = hwndFocus;

      /*
       * Change the global hwndFocus and send the WM_{SET/KILL}FOCUS
       * messages.
       */
      SendFocusMessages(hwndFocus, hwnd);
    }
  else
      hwndTemp = hwndFocus;

  /* Return the hwnd of the window that lost the focus.
   */
  return(hwndTemp);
}


HWND API ISetActiveWindow(HWND hwnd)
{
    HWND hwndSave = hwndActive;

    ActivateWindow(hwnd, AW_USE);

    return hwndSave;
}

/*--------------------------------------------------------------------------*/
/*								            */
/*  ActivateWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* ActivateWindow() - Changes the active window.  Given the hwnd and cmd
 *      parameters, changes the activation according to the following
 *      rules:
 *
 *  If cmd ==
 *      AW_USE  Use the hwnd passed as the new active window.  If this
 *              window cannot be activated, return a FALSE.
 *      AW_TRY  Try to use the hwnd passed as the new active window.  If
 *              this window cannot be activated activate another window
 *              using the rules for AW_SKIP.
 *      AW_SKIP Activate any other window than hwnd passed.  The order of
 *              searching for a candidate is as follows:
 *              -   If hwnd is a popup, try its owner
 *              -   else use the previously active window (hwndActivePrev)
 *              -   else scan the top-level window list for the first
 *                  window that is not hwnd that can be activated.
 *
 *      AW_TRY2 Same as AW_TRY except that the wParam on the WM_ACTIVATE
 *              message will be set to 2 rather than the default of 1. This
 *              indicates the activation is being changed due to a mouse
 *              click.
 *
 *      AW_SKIP2 Same as AW_SKIP, but we skip the first check that AW_SKIP
 *              performes (the hwndOwner test).  This is used when
 *              the hwnd parameter is NULL when this function is called.
 *
 *  This function returns TRUE if the activation changed and FALSE if
 *  it did not change.
 *
 *  This function calls ActivateThisWindow() to actually do the activation.
 */

BOOL FAR ActivateWindow(hwnd, cmd)

register HWND hwnd;
register WORD cmd;

{
  BOOL fMouse = FALSE;

  /* See if this window is OK to activate (Cannot activate child windows) */
  if (TestwndChild(hwnd))
      return(FALSE);

  if (hwnd == NULL)
      cmd = AW_SKIP2;

  switch (cmd)
    {
      case AW_TRY2:
	  fMouse = TRUE;

	  /*** FALL THRU ***/

      case AW_TRY:
	  /* See if this window is OK to activate. */
	  if (!FBadWindow(hwnd))
	      break;

          /* If hwnd can not be activated, drop into the AW_SKIP case. */

      case AW_SKIP:

	  /* Try the owner of this popup */
          if (TestwndPopup(hwnd) && !FBadWindow(hwnd->hwndOwner))
            {
              hwnd = hwnd->hwndOwner;
              break;
            }
          /* fall through */

      case AW_SKIP2:

	  /* Try the previously active window */
          if (!FBadWindow(hwndActivePrev))
            {
              hwnd = hwndActivePrev;
	      break;
            }

          /* Find a new active window from the top-level window list */
	  hwnd = NextTopWindow(hwnd,
                               (cmd == AW_SKIP ? hwnd : NULL),
				FALSE, FALSE);
          if (hwnd && !FBadWindow(hwnd->hwndLastActive))
              hwnd = hwnd->hwndLastActive;

      case AW_USE:
	  break;

      case AW_USE2:
	  fMouse = TRUE;
	  break;

      default:
          return(FALSE);

    }

    if (hwnd != NULL)
	return(ActivateThisWindow(hwnd, fMouse, TRUE));
}
