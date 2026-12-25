/****************************************************************************/
/*									    */
/*  WMFREE.C -								    */
/*									    */
/*	Window Deallocation Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"
#include "menu.h"

LONG FAR PASCAL SetHotKey(HWND, WORD);

/*--------------------------------------------------------------------------*/
/*									    */
/*  FreeWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FreeWindow(HWND hwnd)
{
    MSG   msg;
    DCE*  pdce;
    DCE*  pdceNext;
    PBWL  pbwl;
    HWND* phwnd;


#ifdef DEBUG
    /* Double check hwnd to catch any bugs internally...
     */
    Assert(IsWindow(hwnd));
#endif

#ifdef DEBUG
    {
        extern HWND hwndCbDlgExtra;

        // If we're freeing the window handle we yelled about in the
        // dialog manager, clear it out now.
        //
        if (hwnd == hwndCbDlgExtra)
            hwndCbDlgExtra = NULL;
    }
#endif

    /* Zero out all instances of this window in all window lists
     */
    for (pbwl = pbwlList; pbwl; pbwl = pbwl->pbwlNext)
    {
	for (phwnd = pbwl->rghwnd; *phwnd != (HWND)1; phwnd++)
	{
#ifdef DEBUG
	    /* Double check hwnds to catch any bugs internally...
	     */
	    Assert(*phwnd == NULL || IsWindow(*phwnd));
#endif
	    if (*phwnd == hwnd)
		*phwnd = NULL;
	}
    }

    // Free up the children.
    //
    {
	HWND hwndNext;
	HWND hwndChild;

	for (hwndChild = hwnd->hwndChild; hwndChild; hwndChild = hwndNext)
	{
	    hwndNext = hwndChild->hwndNext;
	    FreeWindow(hwndChild);
	}
	hwnd->hwndChild = NULL;
    }

    // Now send the WM_NCDESTROY message.  Since we recurse on our children
    // first, these get sent bottom-up.
    //
    SendMessage(hwnd, WM_NCDESTROY, 0, 0L);

    // If the mouse is over the window that just got destroyed, then
    // mouse input might lock up if this thread does not call WinGetMsg()
    // again right away.  So, give the mouse wake notification up to
    // the app with the focus, which will re-hittest the mouse as appropriate.
    //
    if (hwnd == hwndCursor)
    {
	hwndCursor = NULL;

	if (hqKeyboard)
	    FarSetWakeBit(hqKeyboard, QS_MOUSEMOVE);
    }

    /* Check to clear the most recently active window in owned list. */
    if (hwnd->hwndOwner && hwnd->hwndOwner->hwndLastActive == hwnd)
	hwnd->hwndOwner->hwndLastActive = hwnd->hwndOwner;

    // Check various globals to see if we need to clear them out...
    //
    if (hwnd == hwndSysModal)
	SetSysModalWindow(NULL);
    if (hwnd == hwndActivePrev)
	hwndActivePrev = NULL;
    if (hwnd == hwndActive)
    {
        hwndActive = NULL;
        DebugErr(DBF_ERROR, "Attempt to activate destroyed window");
    }
    if (hwnd == hwndClipViewer)
	hwndClipViewer = NULL;
    if (hwnd == hwndFocus)
	hwndFocus = NULL;
    if (hwnd == hwndCapture)
	ReleaseCapture();
    if (hwnd == psbiSB->calcHwnd)
	psbiSB->calcHwnd = NULL;

    DestroyTimers(NULL, hwnd);

    /* Blow away any update region lying around. */
    if (NEEDSPAINT(hwnd))
    {
	DecPaintCount(hwnd);
	if (hwnd->hrgnUpdate > (HRGN)1)
	    DeleteObject(hwnd->hrgnUpdate);
    }

    /* Eat any remaining messages destined for this window. */
    while (ReadMessage(hwnd->hq, (LPMSG)&msg, hwnd, 0, 0xFFFF, TRUE))
    {
	if (msg.message == WM_QUIT)
	{
	    PostQuitMessage((int)msg.wParam);
	    break;
	}
    }

    // Get rid of the menu, if it still exists and is valid...
    //
    if (!TestwndChild(hwnd) && hwnd->hMenu)
    {
        if (IsMenu(hwnd->hMenu))
            DestroyMenu(hwnd->hMenu);
#ifdef DEBUG
        else
            DebugErr(DBF_WARNING, "DestroyWindow: Window menu no longer valid");
#endif
    }

    if (hwnd->hSysMenu)
    {
	if (IsMenu(hwnd->hSysMenu))
	    DestroyMenu(hwnd->hSysMenu);
#ifdef DEBUG
        else
            DebugErr(DBF_WARNING, "DestroyWindow: System menu handle no longer valid");
#endif
    }

    /* Scan the DC cache to find any DCs for this window.  If any are there,
     * then invalidate them.  We don't need to worry about calling SpbCheckDC
     * because the window has been hidden by this time.
     */
    for (pdce = pdceFirst; pdce != NULL; pdce = pdceNext)
    {
	// Because we could be destroying a DCE, we need to get the
	// next pointer before the memory is invalidated!
	//
	pdceNext = pdce->pdceNext;

	if (pdce->flags & DCX_INVALID)
	    continue;

	if (pdce->hwndOrg == hwnd || pdce->hwndClip == hwnd)
	{
	    if (!(pdce->flags & DCX_CACHE))
	    {
		if (TestCF(hwnd, CFCLASSDC))
		{
		    // If there is a clip rgn in the DCE, free it up.
		    //
		    if (pdce->flags & (DCX_EXCLUDERGN | DCX_INTERSECTRGN))
			DeleteHrgnClip(pdce);

#ifdef DISABLE
		    pdce->flags &= DCX_MEMORY;
		    pdce->flags |= DCX_INVALID;
#else
		    pdce->flags = DCX_INVALID;
#endif
		    pdce->hwndOrg = pdce->hwndClip = NULL;
		    pdce->hrgnClip = NULL;
		}
		else if (TestCF(hwnd, CFOWNDC))
		{
		    DestroyCacheDC(pdce->hdc);
		}
	    }
	    else
	    {
		// If the DC is checked out, release it before
		// we invalidate.
		//
		if (pdce->flags & DCX_INUSE)
		{
                    DebugErr(DBF_ERROR, "GetDC without ReleaseDC");
		    InternalReleaseDC(pdce->hdc);
		}

		// Invalidate the cache entry.
		//
#ifdef DISABLE
		pdce->flags &= DCX_MEMORY;
		pdce->flags |= (DCX_INVALID | DCX_CACHE);
#else
		pdce->flags = DCX_INVALID | DCX_CACHE;
#endif
		pdce->hwndOrg = pdce->hwndClip = NULL;
		pdce->hrgnClip = NULL;
	    }
	}
    }

    /* Free any hot keys set for this window */
    if (!TestWF(hwnd, WFCHILD))
	SetHotKey(hwnd, 0);

    /* Free window text if any */
    if (hwnd->hName)
	TextFree(hwnd->hName);

    // If this is the LockUpdate() window, unlock it now.
    //
    if (hwnd == hwndLockUpdate)
    {
        FreeSpb(FindSpb(hwnd));

        hwndLockUpdate = NULL;
        hqLockUpdate = NULL;
    }

    /* Free the SPB if we still have one. */
    if (TestWF(hwnd, WFHASSPB))
    {
	FreeSpb(FindSpb(hwnd));
    }

    /* Clean up any memory allocated for scroll bars... */
    if (hwnd->rgwScroll)
	LocalFree((HANDLE)(hwnd->rgwScroll));

    /* Blow away any properties connected to the window. */
    if (hwnd->pproptab)
	DeleteProperties(hwnd);

    /*----------------------------------------------------------------*/
    /*	 Decrement the Window Reference Count in the Class structure  */
    /*----------------------------------------------------------------*/

    hwnd->pcls->cWndReferenceCount--;

#ifdef DEBUG
    if (hwnd->pcls->cWndReferenceCount < 0)	   /* Check for Underflow */
        DebugErr(DBF_ERROR, "Window class reference count underflow");
#endif

    /* Destroy ptr to class structure.	This marks the window as deleted. */
    hwnd->pcls = NULL;

    /* Free the WND struct */
    LocalFree((HANDLE)hwnd);
}

