/****************************************************************************/
/*									    */
/*  WMSHOW.C -								    */
/*									    */
/*	ShowWindow() Routines						    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*---------------------------------------------------------------------------*/
/*									     */
/*  ShowWindow() -							     */
/*									     */
/*---------------------------------------------------------------------------*/

/*  This function changes the "state" of a window based upon the cmdShow
 *  parameter.	The action taken is:
 *
 *  SW_HIDE		0  Hide the window and pass avtivation to someone else
 *
 *  SW_SHOWNORMAL	1  Show a window in its most recent "normal"
 *  SW_RESTORE		   size and position.  This will "restore" a iconic
 *			   or zoomed window.  This is compatible with 1.03
 *			   SHOW_OPENWINDOW.  This will also activate the window.
 *
 *  SW_SHOWMINIMIZED	2  Show the window as iconic and make it active.
 *
 *  SW_SHOWMAXIMIZED	3  Show the window as maximized and make it active.
 *
 *  SW_SHOWNOACTIVATE	4  Same as SW_SHOWNORMAL except that it doesn't change
 *			   the activation (currently active window stays active).
 *
 *  -----------------------------------------------------------------------------
 *  All the above are compatible with 1.03 ShowWindow parameters.  Now here are
 *  the new ones:
 *
 *  SW_SHOW		5  Show the window in its current state (iconic, etc.)
 *			   That is, if the window is iconic when hidden, it will
 *			   still be iconic. This will activate the window.
 *			   (This is one we don't have today)
 *
 *  SW_MINIMIZE		6  minimize the window, activate the toplevel open window
 *
 *  SW_SHOWMINNOACTIVE	7  show the icon, don't change activation.
 *
 *  SW_SHOWNA		8  Same as SW_SHOW except that it doesn't change
 *			   the activation.
 */

BOOL API IShowWindow(hwnd, cmdShow)

register HWND hwnd;
register int  cmdShow;

{
  BOOL	fVisOld;
  BOOL	fVisNew;
  WORD	swpFlags = SWP_NOMOVE | SWP_NOSIZE;

  if (!CheckHwnd(hwnd))
      return(FALSE);

  fVisOld = TestWF(hwnd, WFVISIBLE);

  /* Take case of all the OLD show commands with columns & iconslot. */
  if (cmdShow & 0xFF00)
    {
      if ((cmdShow & 0xFF80) == (int)0xFF80)
	  cmdShow = SW_SHOWMINNOACTIVE;
      else
	  cmdShow = SW_SHOW;
    }

  switch (cmdShow)
    {
      case SW_SHOWNOACTIVATE:
      case SW_SHOWNORMAL:
      case SW_RESTORE:
	  /* If min/max, let MinMaximize() do all the work. */
	  if (TestWF(hwnd, WFMINIMIZED) || TestWF(hwnd, WFMAXIMIZED))
	    {
	      MinMaximize(hwnd, cmdShow, FALSE);
	      return(fVisOld);
	    }
	  else
	    {
	      /* Ignore if the window is already visible. */
	      if (fVisOld)
	        {
		  return(fVisOld);
	        }

	      swpFlags |= SWP_SHOWWINDOW;
              if (cmdShow == SW_SHOWNOACTIVATE)
                {
                  swpFlags |= SWP_NOZORDER;
                  if (hwndActive != NULL)
                      swpFlags |= SWP_NOACTIVATE;
                }
	    }
	  break;

      case SW_SHOWMINNOACTIVE:
      case SW_SHOWMINIMIZED:
      case SW_SHOWMAXIMIZED:
      case SW_MINIMIZE:
	  MinMaximize(hwnd, cmdShow, FALSE);
	  return(fVisOld);

      case SW_SHOWNA:
          swpFlags |= SWP_SHOWWINDOW;
          if (hwndActive != NULL)
              swpFlags |= SWP_NOACTIVATE;
	  break;

      case SW_SHOW:
	  /* Don't bother if it is already visible. */
	  if (fVisOld)
	    {
	      return(fVisOld);
            }

	  swpFlags |= SWP_SHOWWINDOW;
	  break;

      case SW_HIDE:
	  /* Don't bother if it is already hidden */
	  if (!fVisOld)
	    {
	      return(fVisOld);
	    }
	  swpFlags |= SWP_HIDEWINDOW;
	  if (hwnd != hwndActive)
	      swpFlags |= (SWP_NOACTIVATE | SWP_NOZORDER);
	  break;

      default:
          DebugErr(DBF_ERROR, "Invalid ShowWindow command");
	  return(fVisOld);
    }

  /* If we are changing from visible to hidden or visa-versa, send WM_SHOWWINDOW */
  fVisNew = !(cmdShow == SW_HIDE);
  if (fVisNew != fVisOld)
    {
      SendMessage(hwnd, WM_SHOWWINDOW, (WPARAM)fVisNew, 0L);

      if (!TestWF(hwnd, WFWIN31COMPAT))
          /* Don't send to 3.1 apps since this is outdated.
	   */
          SendMessage(hwnd, WM_SETVISIBLE, (WPARAM)fVisNew, 0L);
    }

  // Make sure window still exists.
  if (!IsWindow(hwnd))
      return(fVisOld);

  if (!TestwndChild(hwnd))
    {
      if (TestCF(hwnd, CFSAVEPOPUPBITS))
	{
	  /* Activate to prevent discarding saved bits??? */
	  if (cmdShow == SW_SHOW || cmdShow == SW_SHOWNORMAL)
	    {
	      ActivateWindow(hwnd, AW_USE);
              // Make sure window still exists.
              if (!IsWindow(hwnd))
                  return(fVisOld);
	      swpFlags |= SWP_NOZORDER | SWP_NOACTIVATE;
	    }
	}
    }
  else
      /* Children can't get activation... */
      swpFlags |= (SWP_NOACTIVATE | SWP_NOZORDER);

  /* If our parent is hidden, don't bother to call SetWindowPos. */
  if (FChildVisible(hwnd))
    {
      SetWindowPos(hwnd, (HWND)NULL, 0, 0, 0, 0, swpFlags);
      // Make sure window still exists.
      if (!IsWindow(hwnd))
          return(fVisOld);
    }
  else
    {
      if (cmdShow == SW_HIDE)
          ClrWF(hwnd, WFVISIBLE);
      else
          SetWF(hwnd, WFVISIBLE);
    }

  /* Send size and move messages AFTER repainting */
  if (TestWF(hwnd, WFSENDSIZEMOVE))
    {
      ClrWF(hwnd, WFSENDSIZEMOVE);

      if (TestWF(hwnd, WFMINIMIZED))
	  SendSizeMessage(hwnd, SIZEICONIC);
      else if (TestWF(hwnd, WFMAXIMIZED))
	  SendSizeMessage(hwnd, SIZEFULLSCREEN);
      else
	  SendSizeMessage(hwnd, SIZENORMAL);

      SendMessage(hwnd, WM_MOVE, 0,
	    MAKELPARAM(hwnd->rcClient.left - hwnd->hwndParent->rcClient.left,
		     hwnd->rcClient.top  - hwnd->hwndParent->rcClient.top));

      // Make sure window still exists.
      if (!IsWindow(hwnd))
          return(fVisOld);

    }

  /* If hiding and is active window, activate someone else.
   * If hiding a active window make someone active.
   */
  if (cmdShow == SW_HIDE && hwnd == hwndActive) {
      ActivateWindow(hwnd, AW_SKIP);
      // Make sure window still exists.
      if (!IsWindow(hwnd))
          return(fVisOld);
  }

  if (cmdShow == SW_HIDE)
      CheckFocus(hwnd);

  if (TestWF(hwnd,WFMINIMIZED))
      ShowIconTitle(hwnd, (cmdShow != SW_HIDE));

  return(fVisOld);
}


/*---------------------------------------------------------------------------*/
/*									     */
/*  SOW_SendZoom() -							     */
/*									     */
/*---------------------------------------------------------------------------*/

BOOL CALLBACK SOW_SendZoom(hwnd, lParam)

register HWND hwnd;
LONG	      lParam;

{
  DWORD       lTemp;

  /* Send message to all "top-level" windows. */
  if (hwnd->hwndParent == NULL)
    {
      if (((HWND)HIWORD(lParam)) != hwnd)
	{
	  lTemp = MAKELONG(hwnd->rcClient.right - hwnd->rcClient.left,
				  hwnd->rcClient.bottom - hwnd->rcClient.top);
	  SendMessage(hwnd, WM_SIZE, (WPARAM)LOWORD(lParam), (LPARAM)lTemp);
	}
    }

  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ShowOwnedWindow() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Hide or Show popup windows associated with a window. */

/****************************************************************************/
//
// ShowOwnedWindows is used to hide or show associated popups for the
// following reasons:
//
//     1. Window going iconic
//     2. Popup window being hidden
//     3. Iconic window being opened
//     4. Popup window being shown
//     5. Window being zoomed or unzoomed
//
// For cases 1 and 2, all popups associated with that window are hidden,
// and the WFHIDDENPOPUP bit is set.  This bit is used to differentiate
// between windows hidded by ShowOwnedWindows and those hidden by the
// application.
//
// For cases 3 and 4, all popups associated with that window that have the
// WFHIDDENPOPUP bit set are shown.
//
// For case 5, all popups associated with any window BUT the supplied
// window are hidden or shown.	In this case as well, the SW_OTHERZOOM
// or SW_OTHERUNZOOM message is send to all tiled windows to notify them
// that they are being covered or uncovered by the zoomed window.
//
// In all cases, the WM_SHOWWINDOW message is sent to the window to hide or
// show it.
//
// This routine works by simply enumerating all popup windows checking to see
// if the owner of the popup matches the hwndOwner parameter, and taking the
// appropriate action.
//
// We will eventually want 3 separate hide bits: one each for other zoom/unzoom,
// owner iconic/open, owner hide/show.	Right now, there is only one bit, so
// we show windows sometimes when we shouldn't
//
/****************************************************************************/

void FAR ShowOwnedWindows(hwndOwner, cmdShow)

HWND hwndOwner;
WORD cmdShow;

{
  BOOL		fShow;
  int		cmdZoom;
  HWND		*phwnd;
  PBWL		pbwl;
  register HWND hwnd;
  register HWND hwndTopOwner;

  /* Not interested in child windows */
  if (TestwndChild(hwndOwner))
      return;

  if ((pbwl = BuildHwndList(hwndDesktop->hwndChild, BWL_ENUMLIST)) == NULL)
      return;

  /* NOTE: The following code assumes the values of SW_* are 1, 2, 3, and 4 */
  fShow = (cmdShow >= SW_PARENTOPENING);

  cmdZoom = NULL;
  if (cmdShow == SW_OTHERZOOM)
      cmdZoom = SIZEZOOMHIDE;

  if (cmdShow == SW_OTHERUNZOOM)
      cmdZoom = SIZEZOOMSHOW;

  /* If zoom/unzoom, then open/close all popups owned by all other
   *  windows.	Otherwise, open/close popups owned by hwndOwner.
   */
  for (phwnd=pbwl->rghwnd; *phwnd != (HWND)1; phwnd++)
    {
      /* Lock the window before we play with it. */
      if (!(hwnd = *phwnd))
	  continue;

      /* Kanji windows can't be owned, so skip it. */
      if (TestCF(hwnd, CFKANJIWINDOW))
	  continue;

      /* If same as window passed in, skip it. */
      if (hwnd == hwndOwner)
	  continue;

      /* Find ultimate owner of popup, but only go up as far as hwndOwner. */
      if ((hwndTopOwner = hwnd->hwndOwner) != NULL)
	{
	  /* The TestwndHI is needed since if it has an icon, hwndOwner is invalid. */
	  while (!TestwndHI(hwndTopOwner) && hwndTopOwner != hwndOwner &&
						   hwndTopOwner->hwndOwner != NULL)
	      hwndTopOwner = hwndTopOwner->hwndOwner;
	}

      /* Zoom/Unzoom case. */
      if (cmdZoom != 0)
	{
	  /* If no parent, or parents are the same, skip. */
	  if (hwndTopOwner == NULL || hwndTopOwner == hwndOwner)
	      continue;

	  /* If owner is iconic, then this window should stay hidden,
	   * UNLESS the iconic window is disabled, in which case we'd
	   * better show the window.
	   */
	  if (cmdShow == SW_OTHERUNZOOM && hwndTopOwner != NULL
					&& TestWF(hwndTopOwner, WFICONIC)
					&& !TestWF(hwndTopOwner, WFDISABLED))
	      continue;
	}

      /* Hide/Iconize/Show/Open case. */
      else
	{
	  /* If parents aren't the same, skip. */
	  if (hwndTopOwner != hwndOwner)
	      continue;
	}

      /* Hide or show if:
       * Showing & this is a hidden popup
       *   OR
       * Hiding & this is a visible window
       */
      if ((fShow && TestWF(hwnd, WFHIDDENPOPUP)) || (!fShow && TestWF(hwnd, WFVISIBLE)))
	  SendMessage(hwnd, WM_SHOWWINDOW, (WPARAM)fShow, (LPARAM)(LONG)cmdShow);
  }

  /* Free the window list. */
  FreeHwndList(pbwl);

  /* If zoom/unzoom, send SW_OTHER*ZOOM to all windows */
  if (cmdZoom != 0)
      EnumWindows(SOW_SendZoom, (LPARAM)MAKELONG(cmdZoom, hwndOwner));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ShowOwnedPopups() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This routine is accessable to the user.  It will either show or
 * hide all popup windows owned by the window handle specified.	 If
 * fShow if TRUE, all hidden popups will be shown.  If it is FALSE, all
 * visible popups will be hidden.
 */

void API IShowOwnedPopups(hwndOwner, fShow)

HWND hwndOwner;
BOOL fShow;

{
  ShowOwnedWindows(hwndOwner, fShow ? SW_PARENTOPENING : SW_PARENTCLOSING);
}

#ifdef LATER
// Move OpenIcon, ShowOwnedPopups, CloseWindow to another segment
#endif

/*--------------------------------------------------------------------------*/
/*									    */
/*  OpenIcon() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IOpenIcon(hwnd)

register HWND hwnd;

{
  if (TestWF(hwnd, WFMINIMIZED))
  {
      return(ShowWindow(hwnd, SW_NORMAL));
  }

  return(FALSE);
}


/*---------------------------------------------------------------------------*/
/*									     */
/*  CloseWindow() -							     */
/*									     */
/*---------------------------------------------------------------------------*/

void API ICloseWindow(hwnd)

register HWND hwnd;

{
  if (!TestWF(hwnd, WFMINIMIZED))
      ShowWindow(hwnd, SW_MINIMIZE);
}
