/****************************************************************************/
/*									    */
/*  WMDSTROY.C -							    */
/*									    */
/*	Window Destruction Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"
#include "menu.h"

/*--------------------------------------------------------------------------*/
/*									    */
/*  ChangeToCurrentTask() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR ChangeToCurrentTask(register HWND hwnd1,
                                    register HWND hwnd2)

{
  if (hwnd1 && hwnd2 && hwnd1->hq != hwnd2->hq)
    {
      if (NEEDSPAINT(hwnd2))
	  DecPaintCount(hwnd2);

      hwnd2->hq = hwnd1->hq;

      if (NEEDSPAINT(hwnd2))
	  IncPaintCount(hwnd2);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DestroyOwnedWindows() -						 */
/*									    */
/*--------------------------------------------------------------------------*/

void DestroyOwnedWindows(HWND hwndDestroying)
{
    register HWND hwnd;

    // Enumerate all top-level windows looking for
    // windows owned by hwndDestroying, and destroy them.
    //
    while (TRUE)
    {
	for (hwnd = hwndDesktop->hwndChild; hwnd; hwnd = hwnd->hwndNext)
	{
	    if (hwnd->hwndOwner != hwndDestroying)
		continue;

	    // If window is owned by same hq, we found one to delete: exit loop.
	    //
	    if (hwnd->hq == hwndDestroying->hq)
		break;

	    // Window is owned by hwndDestroying, but was created by
	    // another hq.  All we can do is set its owner to NULL
	    // and keep searching.
	    //
	    hwnd->hwndOwner = NULL;
	}

	// If no owned windows found, exit loop.
	//
	if (hwnd == NULL)
	    break;

	DestroyWindow(hwnd);
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SDM_DisownClipboard() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void SDM_DisownClipboard(void)
{
    int 	   iFmt;
    int 	   cFmts;
    register PCLIP pClip;
    register PCLIP pClipOut;
    BOOL	   fKeepDummyHandle;

    if (!SendClipboardMessage(WM_RENDERALLFORMATS))
	return;

    cFmts = 0;
    pClipOut = pClip = pClipboard;
    fKeepDummyHandle = FALSE;
    for (iFmt = cNumClipFormats; iFmt-- != 0; )
    {
	/* We have to remove the Dummy handles also if the corresponding valid
	 * handles are NULL; We should not remove the dummy handles if the
	 * corresponding valid handles are not NULL; The following code assumes
	 * that only one dummy handle is possible and that can appear only after
	 * the corresponding valid handle in the pClip linked list; Fix for Bug
	 * #???? --SANKAR-- 10-19-89 --OPUS BUG #3252--
	 */
	if (pClip->hData != NULL)
	{
	    if ((pClip->hData != (HANDLE)DUMMY_TEXT_HANDLE) ||
	       ((pClip->hData == (HANDLE)DUMMY_TEXT_HANDLE) && fKeepDummyHandle))
	    {
		cFmts++;
		*pClipOut++ = *pClip;
		if ((pClip->hData != (HANDLE)DUMMY_TEXT_HANDLE) &&
		   ((pClip->fmt == CF_TEXT) || (pClip->fmt == CF_OEMTEXT)))
		    fKeepDummyHandle = TRUE;
	    }
	}
	pClip++;
    }

    hwndClipOwner = NULL;

    /* If number of formats changed, redraw. */
    if (cFmts != cNumClipFormats)
	fClipboardChanged = TRUE;
    cNumClipFormats = cFmts;

    /* If anything changed, redraw. */
    if (fClipboardChanged)
	DrawClipboard();
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SendDestroyMessages() -						 */
/*									    */
/*--------------------------------------------------------------------------*/

void SendDestroyMessages(HWND hwnd)
{
    HWND hwndT = hwnd;

    /* Be sure the window gets any resulting messages before being destroyed.
     */
    CheckFocus(hwnd);

    if (hwnd == hwndClipOwner)
	SDM_DisownClipboard();

    /* Send the WM_DESTROY message. */

    SendMessage(hwnd, WM_DESTROY, 0, 0L);

    // Make sure window still exists.
    if (!IsWindow(hwnd)) {
        DebugErr(DBF_ERROR, "Window destroyed itself during WM_DESTROY processing");
        return;
    }

    for (hwnd = hwnd->hwndChild; hwnd != NULL; hwnd = hwnd->hwndNext)
	SendDestroyMessages(hwnd);

    /* Repeat this in case he reset it to himself. */
    CheckFocus(hwndT);
}

/*------------------------------------------------------------------------- */
/*									    */
/*  DestroyWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IDestroyWindow(HWND hwnd)
{
    CHECKPOINT *pcp;

    /* Make sure the current task is allowed to destroy this window. */
    if (HqCurrent() != hwnd->hq)
      {
        DebugErr(DBF_ERROR, "DestroyWindow: hwnd not created by the current task");
	return(FALSE);
      }

    // If we've locked the current task, we need to unlock now since we're
    // about to send messages that might go to other tasks.
    //
    if (fTaskIsLocked)
	LockMyTask(FALSE);

    /* First ask the CBT hook if we can Destroy this Window. */
    if ((BOOL)(DWORD)CallHook(HCBT_DESTROYWND, (WPARAM)hwnd, (LPARAM)NULL, WH_CBT))
	return(FALSE);

    /* If the window we are destroying is in menu mode, get out
     */
    if (pGlobalPopupMenu && hwnd == pGlobalPopupMenu->hwndNotify)
    {
	/* Kill hwnd notify so we don't call into the app again.
	 */
	pGlobalPopupMenu->hwndNotify = NULL;

	EndMenu();
    }

    if (!TestWF(hwnd, WFCHILD) && !hwnd->hwndOwner)
    {
	/* Destroying a top level unowned window. Let's tell everyone.
	 */
        CallHook(HSHELL_WINDOWDESTROYED, (WPARAM)hwnd, (LPARAM)0, WH_SHELL);

	if (TestWF(hwnd, WFHASPALETTE))
	{
	    /* if the app is going away (ie we are destoying its top-level
	     * window), and the app was palette-using (at least the top-level
	     * window was), free up the system palette and send out a
	     * PALETTECHANGED message.
	     */
	    RealizeDefaultPalette(hdcBits);

            // We can't send any messages if we're inside app termination code.
            //
            if (!hqAppExit)
            {
                SendMessage((HWND)0xFFFF, WM_PALETTECHANGED, (WPARAM)hwnd, 0L);
                SendMessage(hwndDesktop,  WM_PALETTECHANGED, (WPARAM)hwnd, 0L);
            }
	}
    }

    /* If we are a child window without the WS_NOPARENTNOTIFY style, send
     * the appropriate notification message.
     */
    if (!hqAppExit && TestWF(hwnd, WFCHILD) && !TestWF(hwnd, WEFNOPARENTNOTIFY))
	SendMessage(hwnd->hwndParent, WM_PARENTNOTIFY, (WPARAM)WM_DESTROY,
		    MAKELPARAM(hwnd, hwnd->hMenu));

    // Make sure window still exists.
    if (!IsWindow(hwnd))
        return(TRUE);

    /* Hide the window. */
    if (TestWF(hwnd, WFVISIBLE))
    {
	if (TestWF(hwnd, WFCHILD))
	{
	    ShowWindow(hwnd, SW_HIDE);
	}
	else
	{
            // Hide the window without activating anyone else.
            // If we're inside the application exit code, set SWP_DEFERDRAWING
            // to suppress sending of any inter-app messages.
            //
            if (hqAppExit == hwnd->hq)
            {
                SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
                        SWP_DEFERDRAWING | SWP_HIDEWINDOW | SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
            }
            else
            {
                SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
                        SWP_HIDEWINDOW | SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
            }
	}
        // Make sure window still exists.
        if (!IsWindow(hwnd))
            return(TRUE);
    }

    /* Find the window's property list. */
    if (hwnd->pproptab && (pcp = (CHECKPOINT *)InternalGetProp(hwnd, PROP_CHECKPOINT,
					     INTERNAL_PROP)) != NULL)
    {
	if (pcp->hwndTitle != NULL)
	{
	    // Destroy the icon title window.  We check to see if it's a valid
	    // window before we do this, since there is a chance that the title
	    // window is already gone (as might occur during abnormal app
	    // termination).
	    //
	    // This also must be done AFTER the window is hidden, to ensure
	    // that a new checkpoint does not get created.
	    //
	    if (IsWindow(pcp->hwndTitle))
		DestroyWindow(pcp->hwndTitle);

	    pcp->hwndTitle = NULL;
	}
    }

    /* Destroy any owned windows. */
    if (!TestWF(hwnd, WFCHILD))
	DestroyOwnedWindows(hwnd);

    // If we've just hidden the active window, try to activate someone else.
    //
    // Note that we do this AFTER DestroyOwnedWindows()
    // to ensure we don't try to activate our owner.
    //
    if (!fMessageBox)
    {
	if (hwnd == hwndActive)
	{
	    if (TestWF(hwnd, WFPOPUP) && hwnd->hwndOwner)
	    {
		if (!ActivateWindow(hwnd->hwndOwner, AW_TRY))
		{
		    hwndActive = NULL;
		    hqActive = NULL;
		    hwndFocus = NULL;
		    /* caret.hwnd = NULL;*/
                    InternalDestroyCaret();
		}
	    }
	    else
	    {
		if (!ActivateWindow(hwnd, AW_SKIP))
		{
		    hwndActive = NULL;
		    hqActive = NULL;
		    hwndFocus = NULL;
		    /* caret.hwnd = NULL;*/
                    InternalDestroyCaret();
		}
	    }
	}
        // If there is currently no active window, and we're not
        // inside the app exit code, then activate the window that
        // would have been activated if hwnd were active.
        //
        else if (hwndActive == NULL && hqAppExit != hwnd->hq)
	{
	    if (!ActivateWindow(hwnd, AW_SKIP))
	    {
		hwndActive = NULL;
		hqActive = NULL;
		hwndFocus = NULL;
		/*caret.hwnd = NULL;*/
                InternalDestroyCaret();
	    }
	}

	// If the new active window is iconic, redraw its title window.
	//
	if (hwndActive && hwndActive != hwnd && TestWF(hwndActive, WFMINIMIZED))
	    RedrawIconTitle(hwndActive);
    }

    /* Send destroy messages before the WindowLockStart in case he tries to
     * destroy windows as a result
     */
    SendDestroyMessages(hwnd);

    // Make sure window still exists.
    if (!IsWindow(hwnd))
        return(TRUE);

#ifdef DISABLE
    // NOTE: the following code was disabled since ReceiveMessage has been
    // modified to check the validity of the receiver window before it calls
    // the window proc.  It's better to blow off the message entirely than
    // it is to call the window proc of a window that has already received
    // its WM_DESTROY message.
    //
    // This call was added to prevent a task from destroying a window while the
    // window has an outstanding SendMessage waiting to be processed.  If this
    // is not done, an invalid window handle RIP will result.  The routine
    // simply prosesses all sent messages and then returns.
    //
    while (ReceiveMessage())
	;
#endif

    if (hwnd->hwndParent == NULL)
    {
	// If the desktop is owned by the same task as this window,
	// reset its hq to be that of the active window.
	//
	if (hwnd->hq == hwndDesktop->hq)
	    ChangeToCurrentTask(hwndActive, hwndDesktop);
    }
    else
    {
	// Unlink this window from its parent's child list.
	//
	UnlinkWindow(hwnd, &(hwnd->hwndParent)->hwndChild);
    }

    FreeWindow(hwnd);

#ifdef DBCS_IME
    /* We must enable IME here,update IME window when system
     * modal window is closed.
     */
    {
    extern  VOID FAR RefreshIME(HWND);
    RefreshIME(NULL);
    }
#endif

    return(TRUE);
}
