#include "user.h"

/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  MoveWindow() -                                                          */
/*                                                                          */
/*--------------------------------------------------------------------------*/

PSMWP DeferWindowPos2(BOOL FAR* pfSuccess, PSMWP psmwp, HWND hwnd, HWND hwndInsertAfter,
    int x, int y, int cx, int cy, WORD flags);

BOOL API IMoveWindow(hwnd, x, y, cx, cy, fRedraw)
HWND hwnd;
int  x;
int  y;
int  cx;
int  cy;
BOOL fRedraw;
{
    BOOL fResult;
    UINT swpFlags = SWP_NOZORDER | SWP_NOACTIVATE;

    if (hwnd == hwndDesktop || TestWF(hwnd, WFWIN31COMPAT) || hwnd->hwndParent != hwndDesktop)
    {
        fResult = SetWindowPos(hwnd, NULL, x, y, cx, cy, (fRedraw ?
                swpFlags : (swpFlags | SWP_NOREDRAW)) );

    }
    else
    {
	// BACKWARD COMPATIBILITY CODE FOR WIN 3.00 AND BELOW
	//
	// Everyone and their brother seems to depend on this behavior for
	// top-level windows. Specific examples are:
	//
	//  AfterDark help window animation
	//  Finale Speedy Note Editing
	//
	// If the window is a top-level window and fRedraw is FALSE,
	// we must call SetWindowPos with SWP_NOREDRAW CLEAR anyway so that
	// the frame and window background get drawn.  We then validate the
	// entire client rectangle to avoid repainting that.
	//

        fResult = SetWindowPos(hwnd, NULL, x, y, cx, cy, swpFlags);

        if (!fRedraw)
            ValidateRect(hwnd, NULL);

    }

    return fResult;
}

BOOL API IBringWindowToTop(HWND hwnd)
{
    return SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
}

void _fastcall FreePsmwp(PSMWP psmwp)
{
    psmwp->fInUse = FALSE;
    psmwp->signature = 0;
    if (psmwp != (PSMWP)&workspace && psmwp != (PSMWP)&msg_workspace)
        LocalFree((HLOCAL)psmwp);
}

HDWP API BeginDeferWindowPos(int cwndHint)
{
    PSMWP psmwp;

    psmwp = NULL;
    if (fMessageBox)
    {
	psmwp = (PSMWP)msg_workspace;

#ifdef DEBUG
	if (psmwp->fInUse || cwndHint > CCVR_MSG_WORKSPACE)
        {
            DebugErr(DBF_FATAL, "Too many windows positioned with tasks locked");
            return NULL;
        }
#endif
	cwndHint = CCVR_MSG_WORKSPACE;
    }
    else if (cwndHint <= CCVR_WORKSPACE && !((PSMWP)workspace)->fInUse)
    {
	psmwp = (PSMWP)workspace;
	cwndHint = CCVR_WORKSPACE;
    }
    else
    {
	// Allocate room for cwndHint CVR structures plus the SMWP header.
	//
	psmwp = (PSMWP)AllocP(ST_MWP, (sizeof(SMWP) - sizeof(CVR)) +
		(sizeof(CVR) * cwndHint));
    }

    if (psmwp)
    {
	psmwp->fInUse	 = TRUE;
	psmwp->ccvr	 = 0;
	psmwp->ccvrAlloc = cwndHint;
	psmwp->signature = SMWP_SIG;
    }
    return (HDWP)psmwp;
}

HDWP API IDeferWindowPos(HDWP hdwp, HWND hwnd, HWND hwndInsertAfter,
    int x, int y, int cx, int cy, UINT flags)
{
    BOOL fSuccess;

    (PSMWP)hdwp = DeferWindowPos2(&fSuccess, (PSMWP)hdwp,
            hwnd, hwndInsertAfter, x, y, cx, cy, flags);

    if (!fSuccess)
    {
        // Failure: throw it all away and return NULL.
        //
        FreePsmwp((PSMWP)hdwp);
        return NULL;
    }

    return hdwp;
}

// Same as DeferWindowPos, except that it doesn't free up the saved
// WINDOWPOS structures so far if a failure occurs.
//
PSMWP DeferWindowPos2(BOOL FAR* pfSuccess, PSMWP psmwp, HWND hwnd, HWND hwndInsertAfter,
    int x, int y, int cx, int cy, WORD flags)
{
    WINDOWPOS *ppos;

    if (psmwp->ccvr + 1 > psmwp->ccvrAlloc)
    {
	WORD cb;
	PSMWP psmwpNew;

#ifdef DEBUG
	// The buffer shouldn't need to grow for message boxes.
	if (fMessageBox)
        {
            DebugErr(DBF_FATAL, "Too many windows positioned with tasks locked");
            return NULL;
        }
#endif
        cb = (psmwp->ccvrAlloc + 1) * sizeof(CVR) + sizeof(SMWP) - sizeof(CVR);

	// If we've run out of room in the workspace, we need to
	// allocate a larger place, and copy the workspace to it.
	// Otherwise we just do a normal realloc.
	//
	if (psmwp == (PSMWP)workspace)
	{
	    if (!(psmwpNew = (PSMWP)AllocP(ST_MWP, cb)))
            {
                *pfSuccess = FALSE;
                return psmwp;
            }

	    LCopyStruct(psmwp, psmwpNew, CB_WORKSPACE);

            // "free" up the workspace for someone else to use.
            //
            psmwp->fInUse = FALSE;
            psmwp->signature = 0;
	}
	else
	{
            if (!(psmwpNew = (PSMWP)LocalReAlloc((HLOCAL)psmwp, cb, LMEM_MOVEABLE | LMEM_ZEROINIT)))
            {
                *pfSuccess = FALSE;
                return psmwp;
            }
	}

	psmwp = psmwpNew;
	psmwp->ccvrAlloc++;
    }

    ppos = &psmwp->rgcvr[psmwp->ccvr++].pos;

    ppos->hwnd	= hwnd;
    ppos->hwndInsertAfter = hwndInsertAfter;
    ppos->x	= x;
    ppos->y	= y;
    ppos->cx	= cx;
    ppos->cy	= cy;
    ppos->flags = flags;

    *pfSuccess = TRUE;
    return psmwp;
}

BOOL API IEndDeferWindowPos(HDWP hdwp)
{
    PSMWP psmwp = (PSMWP)hdwp;
    HWND hwndParent;
    HWND hwndNewActive;
    BOOL fClearBits;
    BOOL fSyncPaint;

    // If no windows in list, we're done.
    if (psmwp->ccvr == 0)
        goto EDWP_AllDone;

    // Validate the window pos structures and find a window to activate.
    //
    if (ValidateSmwp(psmwp, &fSyncPaint))
    {
        // Z order the windows by owner if it's a top level window.
	// This may grow the SMWP, if new CVRs are added.
	//
        hwndParent = psmwp->rgcvr[0].pos.hwnd->hwndParent;
        if (hwndParent && hwndParent == hwndDesktop)
        {
            if ((psmwp = ZOrderByOwner(psmwp)) == NULL)
                // Out of memory.
                return (FALSE);
        }

	// Calc new window positions.
	//
        CalcValidRects(psmwp, &hwndNewActive);

        // Shuffle the bits around and distribute update regions
        //
        if (!BltValidBits(psmwp))
            fSyncPaint = FALSE;

        // Deal with any activation...
        // hwndNewActive may have been destroyed.
        //
        fClearBits = FALSE;
        if (IsWindow(hwndNewActive))
            fClearBits = SwpActivate(hwndNewActive);

        // Now draw frames and erase backgrounds of all the windows involved...
        // (NOTE: DoSyncPaint won't send messages to windows of another task
        // if fTaskIsLocked or fMessageBox is set)
        //
        if (fSyncPaint && IsWindow(hwndParent))
            DoSyncPaint(hwndParent, NULL, DSP_ENUMCLIPPEDCHILDREN);

        // If SwpActivate() set the NONCPAINT bits, clear them now.
        //
        if (fClearBits)
        {
            if (hwndActive)
                ClrWF(hwndActive, WFNONCPAINT);
            if (hwndActivePrev)
                ClrWF(hwndActivePrev, WFNONCPAINT);
        }

        // Send WM_WINDOWPOSCHANGED messages
        //
        SendChangedMsgs(psmwp);
#ifdef DEBUG
        {
            void ValidateTopmost(void);
            if (hwndParent && hwndParent == hwndDesktop)
                ValidateTopmost();
        }
#endif

    }

EDWP_AllDone:

    FreePsmwp(psmwp);

    return TRUE;
}

// GetLastTopMostWindow()
//
// effects: Returns the last topmost window in the window list. Returns NULL
// if no topmost windows.  Used so that we can fill in the HwndInsertAfter
// field in various SWP calls.
//
HWND FAR GetLastTopMostWindow(void)
{
    HWND hwndT;

    hwndT = hwndDesktop->hwndChild;

    if (!hwndT || !TestWF(hwndT, WEFTOPMOST))
	return(NULL);

    while (hwndT->hwndNext)
    {
        if (!TestWF(hwndT->hwndNext, WEFTOPMOST))
	    break;

	hwndT = hwndT->hwndNext;
    }

    return(hwndT);
}

//**************************************************************************
//
// SetWindowPos()
//
BOOL API ISetWindowPos(HWND hwnd, HWND hwndInsertAfter,
        int x, int y, int cx, int cy, UINT flags)
{
    HDWP hdwp;
    BOOL fInval = FALSE;

    // BACKWARD COMPATIBILITY HACKS
    //
    // Hack 1: For Win 3.0 and below, SetWindowPos() must ignore the
    // move and size flags if SWP_SHOWWINDOW or SWP_HIDEWINDOW
    // is specified.  KnowledgePro is one application that depends on
    // this behavior for the positioning of its MDI icons.
    //
    // Hack 2: In 3.0, if SetWindowPos() is called with SWP_SHOWWINDOW
    // and the window is already visible, then the window was
    // completely invalidated anyway.  So, we do that here too.
    //
    // NOTE: The placement of the invalidation AFTER the EndDeferWindowPos()
    // call means that if the guy is Z-ordering and showing a 3.0 window,
    // it may flash, because EndDefer calls DoSyncPaint, and we invalidate
    // again after that.  Could be fixed with some major hackery in EndDefer,
    // and it's probably not worth the trouble.
    //
    if (flags & (SWP_SHOWWINDOW | SWP_HIDEWINDOW))
    {
	if (!TestWF(hwnd, WFWIN31COMPAT))
	{
	    flags |= (SWP_NOMOVE | SWP_NOSIZE);

            if ((flags & SWP_SHOWWINDOW) && TestWF(hwnd, WFVISIBLE))
                fInval = TRUE;
	}
    }
    hdwp = BeginDeferWindowPos(1);
    if (!hdwp)
	return FALSE;

    hdwp = DeferWindowPos(hdwp, hwnd, hwndInsertAfter, x, y, cx, cy, flags);
    if (!hdwp)
	return FALSE;

    if (EndDeferWindowPos(hdwp))
    {
        if (fInval)
        {
            IRedrawWindow(hwnd, NULL, NULL,
                    RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
        }
        return TRUE;
    }
    return FALSE;
}

BOOL SwpActivate(HWND hwndNewActive)
{
    if (hwndNewActive != NULL && !fMessageBox)
    {
        if (TestwndChild(hwndNewActive))
	{
	    SendMessage(hwndNewActive, WM_CHILDACTIVATE, 0, 0L);
	}
	else if (hwndActive != hwndNewActive)
	{
            if (!ActivateWindow(hwndNewActive, AW_USE))
               return(FALSE);

	    // In order to minimize SendMessage task switching,
	    // change the task of the desktop to be the same as
	    // the new active window (which is probably the same
	    // as the current task).
	    //
	    if (hwndNewActive->hwndParent == hwndDesktop)
		ChangeToCurrentTask(hwndNewActive, hwndDesktop);

            // HACK ALERT: We set these bits to prevent
            // the frames from redrawing themselves in
            // the later call to DoSyncPaint().
            //
            // Prevent these captions from being repainted during
            // the DoSyncPaint(). (bobgu 6/10/87)
            //
            if (hwndActive)
                SetWF(hwndActive, WFNONCPAINT);
            if (hwndActivePrev)
                SetWF(hwndActivePrev, WFNONCPAINT);

	    return TRUE;    // Indicate that we diddled these bits
	}
    }

    return FALSE;
}

// Send WM_WINDOWPOSCHANGED messages as needed
//
void SendChangedMsgs(PSMWP psmwp)
{
    HWND hwnd;
    PCVR pcvr;
    int ccvr;
    WINDOWPOS pos;

    // Send all the messages that need to be sent...
    //
    for (pcvr = psmwp->rgcvr, ccvr = psmwp->ccvr; --ccvr >= 0; pcvr++)
    {
	// If the window's state didn't change, don't send the message.
	//
	if ((pcvr->pos.flags & SWP_CHANGEMASK) == SWP_NOCHANGE)
	    continue;

	hwnd = pcvr->pos.hwnd;

	// Send the WM_WINDOWPOSCHANGED message...
	//
	// Make a frame copy of the WINDOWPOS, because the pcvr
	// info may get reused if SetWindowPos()
	// is called by the message handler: see the comments in
	// AllocSmwp().
	//
	// WM_SIZE, WM_MOVE and WM_SHOW messages are sent by the
	// DefWindowProc() WM_WINDOWPOSCHANGED message processing.
	//
	// Note: It's okay to destroy
	// the window while processing this message, since this
	// is the last call made by the window manager with the
	// window handle before returning from WinSetWindowPos().
	// This also means we don't have to revalidate the hwnd.
	//
	pos = pcvr->pos;

	// If we're on the last CVR in the list, set psmwp->fInUse to FALSE,
	// which will allow the memory to be reused if SetWindowPos() is called
	// recursively in the WM_WINDOWPOSCHANGED handler.
	//
	if (ccvr == 0)
	    psmwp->fInUse = FALSE;

	SendMessage(hwnd, WM_WINDOWPOSCHANGED, 0, (LPARAM)(WINDOWPOS FAR *)&pos);

    }	// for (... pcvr ...)
}

//**************************************************************************
//
// Validate the SMWP and  figure out which window should get activated,
//
BOOL ValidateSmwp(PSMWP psmwp, BOOL FAR* pfSyncPaint)
{
    PCVR pcvr;
    HWND hwndParent;
    int ccvr;

    *pfSyncPaint = TRUE;

    hwndParent = psmwp->rgcvr[0].pos.hwnd->hwndParent;

    // Validate the passed-in WINDOWPOS structs, and find a window to activate.
    //
    for (pcvr = psmwp->rgcvr, ccvr = psmwp->ccvr; --ccvr >= 0; pcvr++)
    {
	if (!ValidateWindowPos(&pcvr->pos))
	    return FALSE;

	// All windows in the pos list must have the same parent.
	// If not, yell and return FALSE.
	//
	if (pcvr->pos.hwnd->hwndParent != hwndParent)
	{
#ifdef DEBUG
            DebugErr(DBF_ERROR, "DeferWindowPos: All windows must share same parent");
#endif
	    return FALSE;
        }

	// if SWP_DEFERDRAWING is set for any of the windows,
	// suppress DoSyncPaint() call later.
	//
	if (pcvr->pos.flags & SWP_DEFERDRAWING)
	    *pfSyncPaint = FALSE;

    }

    return TRUE;
}

// BOOL ValidateWindowPos(WINDOWPOS FAR *ppos)
//
// checks validity of SWP structure
//
BOOL ValidateWindowPos(WINDOWPOS FAR *ppos)
{
    HWND hwnd;
    HWND hwndInsertAfter;

    hwnd = ppos->hwnd;

    if (!IsWindow(hwnd))
    {
#ifdef DEBUG
        DebugErr(DBF_ERROR, "SetWindowPos: Invalid window handle");
#endif
	return(FALSE);
    }

    /*
     * If the SWP_NOZORDER bit is not set, validate the Insert behind window.
     */
    if (!(ppos->flags & SWP_NOZORDER))
    {
	hwndInsertAfter = ppos->hwndInsertAfter;

        // HWND_TOPMOST isn't allowed for child windows.
        //
        if (hwndInsertAfter == HWND_TOPMOST || hwndInsertAfter == HWND_NOTOPMOST)
            return (hwnd->hwndParent == hwndDesktop);

        if (hwndInsertAfter != HWND_TOP && hwndInsertAfter != HWND_BOTTOM)
	{
	    // Ensure hwndInsertAfter is valid
	    //
	    if (!IsWindow(hwndInsertAfter))
		return FALSE;

            // Ensure that hwndInsertAfter is not hwnd, and is a sibling of hwnd
	    //
            if (hwnd == hwndInsertAfter || hwnd->hwndParent != hwndInsertAfter->hwndParent)
	    {
#ifdef DEBUG
                DebugErr(DBF_ERROR, "SetWindowPos: Invalid hwndInsertAfter");
#endif
		return FALSE;
	    }
	}
    }

    return(TRUE);
}

//**************************************************************************
//
// BOOL BltValidBits(psmwp)
//
// This is the routine that blts the windows around on the screen, taking
// into account SPBs.
//
// Here is the basic algebra going on here:
//
// ASSUMES: - rcBlt is aligned to the DESTINATION
//          - offset() offsets from source to destination
//
// 1. hrgnSrc = offset(rcBlt) & hrgnVisOld
//
//    Source region is the blt rectangle aligned with the old visrgn,
//    intersected with the old visrgn.
//
// 2. hrgnDst = rcBlt & hrgnVisNew
//
//    Dest region is the blt rectangle intersected with the new visrgn.
//
// 3. hrgnValid = offset(hrgnSrc) & hrgnDst
//
//    Valid area is the intersection of the destination with the source
//    superimposed on the destination.
//
// 4. hrgnValid -= hrgnValidSum
//
//    This step takes into account the possibility that another window's
//    valid bits were bltted on top of this windows valid bits.  So, as we
//    blt a window's bits, we accumulate where it went, and subtract it
//    from subsequent window's valid area.
//
// 5. hrgnInvalid = (hrgnSrc | hrgnDst) - hrgnValid
//
// 6. hrgnInvalid += RestoreSpb(hrgnInvalid) (sort of)
//
//    This is the wild part, because of the shitty way that the device
//    driver SaveBits() routine works.  We call RestoreSpb() with
//    a copy of hrgnInvalid.  If the SPB valid region doesn't intersect
//    hrgnInvalid, RestoreSpb() does nothing.  But if it DOES intersect,
//    it blts down the ENTIRE saved SPB bitmap, which may include area
//    of the old window position that IS NOT part of hrgnValid!
//
//    To correct for this, hrgnValid is adjusted by subtracting off
//    the hrgnInvalid computed by RestoreSpb, if it modified it.
//
// 7. hrgnInvalidSum |= hrgnInvalid
//
//    We save up the sum of all the invalid areas, and invalidate the
//    whole schmear in one fell swoop at the end.
//
// 8. hrgnValidSum |= hrgnValid
//
//    We keep track of the valid areas so far, which are subtracted
//    in step 4.
//
// The actual steps occur in a slightly different order than above, and
// there are numerous optimizations that are taken advantage of (the
// most important having to do with hiding and showing, and complete
// SPB restoration).
//
// Returns TRUE if some drawing was done, FALSE otherwise.
//
BOOL BltValidBits(PSMWP psmwp)
{
    PCVR pcvr;
    int ccvr;
    HWND hwnd;
    HWND hwndParent;
    HRGN hrgnInvalidate;
    WORD fsRgnEmpty;
    WORD fsSumEmpty;
    HDC hdcScreen;
    int cIter;
    int cwndShowing;
    int _fastcall BltValidInit(PSMWP psmwp);
    void _fastcall ChangeStates(PSMWP psmwp);
    BOOL fSyncPaint = FALSE;

    //LockVisRegions(HWND_DESKTOP, TRUE);

    if (lpDisplayCriticalSection)
	(*lpDisplayCriticalSection)(TRUE);

    hdcScreen = NULL;

    hwndParent = psmwp->rgcvr[0].pos.hwnd->hwndParent;

    if (hwndParent == NULL)
	hwndParent = hwndDesktop;

    // Blow out if the parent is gone.
    if (!IsWindow(hwndParent))
        return FALSE;

    // Compute old visrgns and count total CVRs in list.
    //
    cIter = BltValidInit(psmwp);

    // If no SWPs require any state changing, then bail out now.
    //
    if (cIter == 0)
        goto AllDone;

    // Go account for any dirty DCs at this point, to ensure that:
    //	    - any drawing done before we create an SPB will not
    //	      later invalidate that SPB
    //	    - the SPB regions reflect the true state of the screen,
    //	      so that we don't validate parts of windows that are dirty.
    //
    // We must make this call before we change any window state.
    //
    if (AnySpbs())
	SpbCheck();

    // Change the window states.  This is a separate subroutine
    // so that the compiler can globally optimize this routine.
    //
    ChangeStates(psmwp);

    // Invalidate the DCs for the siblings of this window.
    //
    // If our parent is not clipchildren, then we don't need to
    // invalidate its DCs.
    // If it IS clipchildren, it's client visrgn
    // will be changing, so we must invalidate it too.
    //
    InvalidateDCCache(hwndParent, TestWF(hwndParent, WFCLIPCHILDREN)
	    ? IDC_CLIENTONLY : IDC_CHILDRENONLY);

    // Now, do the bltting or whatever that is required.
    //
    fsSumEmpty = RE_VALIDSUM | RE_INVALIDSUM;
    hrgnInvalidate = hrgnInvalidSum;

    // Init count of windows being shown with SWP_SHOWWINDOW
    // for our backward compatibility hack later.
    cwndShowing = 0;

    for (pcvr = psmwp->rgcvr, ccvr = psmwp->ccvr; --ccvr >= 0; pcvr++)
    {
	// Decrement loop count.  When cIter is 0, then
	// we're on the last pass through the loop.
	//
	cIter--;

	// If we're not redrawing, try the next one.
	//
	if (pcvr->pos.flags & SWP_NOREDRAW)
	    continue;

        // Some drawing has been done.
        //
        fSyncPaint = TRUE;

	hwnd = pcvr->pos.hwnd;

	fsRgnEmpty = pcvr->fsRE;

	// Calculate the new visrgn
	//
	if (!SwpCalcVisRgn(hwnd, hrgnVisNew))
	    fsRgnEmpty |= RE_VISNEW;

	// If the window is obscured by another window with an SPB,
	// we have to ensure that that SPB gets invalidated properly
	// since the app may not be getting a WM_PAINT msg or anything
	// to invalidate the bits.
	//
	if (pspbFirst != NULL)
	    SpbCheckRect(hwnd, &hwnd->rcWindow, DCX_WINDOW);

	// Calculate hrgnValid:
	//
	// hrgnValid = OffsetRgn(rcBlt, -dxBlt, -dyBlt) & hrgnVisOld
	// hrgnValid = hrgnValid - hrgnValidSum
	// OffsetRgn(hrgnValid, dxBlt, dyBlt);
	// hrgnValid = hrgnValid - hrgnUpdate
	// hrgnValid = hrgnValid & hrgnVisNew;
	//

	// If either the old or new visrgns are empty, there
	// can be no valid bits...
	//
	if (fsRgnEmpty & (RE_VISOLD | RE_VISNEW))
	    goto ValidEmpty;

	// If the entire window is already completely invalid, blow out.
	//
	if (hwnd->hrgnUpdate == (HRGN)1)
	    goto ValidEmpty;

	// If the blt rectangle is empty, there can be no valid bits.
	//
	if (pcvr->rcBlt.right <= pcvr->rcBlt.left
		|| pcvr->rcBlt.bottom <= pcvr->rcBlt.top)
	    goto ValidEmpty;

	SetRectRgn(hrgnSWP1,
		pcvr->rcBlt.left   - pcvr->dxBlt,
		pcvr->rcBlt.top    - pcvr->dyBlt,
		pcvr->rcBlt.right  - pcvr->dxBlt,
		pcvr->rcBlt.bottom - pcvr->dyBlt);

	switch (IntersectRgn(hrgnValid, hrgnSWP1, pcvr->hrgnVisOld))
	{
	case NULLREGION:
	case ERROR:
	    goto ValidEmpty;
	    break;
	}

	if (!(fsSumEmpty & RE_VALIDSUM))
	{
	    switch (SubtractRgn(hrgnValid, hrgnValid, hrgnValidSum))
	    {
	    case NULLREGION:
	    case ERROR:
		goto ValidEmpty;
		break;
	    }
	}

	if ((pcvr->dxBlt | pcvr->dyBlt) != 0)
	{
	    OffsetRgn(hrgnValid, pcvr->dxBlt, pcvr->dyBlt);
	}

	// Now subtract off the update regions of ourself and any
	// non-clipchildren parents...
	//
	{
	    HWND hwndT = hwnd;

	    do
	    {
                if (hwndT->hrgnUpdate == (HRGN)1)
                    goto ValidEmpty;

		if (hwndT->hrgnUpdate != NULL)
		{
		    switch (SubtractRgn(hrgnValid, hrgnValid, hwndT->hrgnUpdate))
		    {
		    case NULLREGION:
		    case ERROR:
			goto ValidEmpty;
			break;
		    }
		}
		hwndT = hwndT->hwndParent;

	    } while (hwndT && !TestWF(hwndT, WFCLIPCHILDREN));
	}

	switch (IntersectRgn(hrgnValid, hrgnValid, hrgnVisNew))
	{
	case NULLREGION:
	case ERROR:
ValidEmpty:
	    fsRgnEmpty |= RE_VALID;
	    break;
	}

	// Before we restore the restore bits over part of our
	// image, we need to first copy any valid bits to their
	// final destination.
	//
	if (!(fsRgnEmpty & RE_VALID) &&
		((pcvr->dxBlt | pcvr->dyBlt) != 0))
	{
	    if (hdcScreen == NULL)
		hdcScreen = GetScreenDC();

	    SelectVisRgn(hdcScreen, hrgnValid);

	    BitBlt(hdcScreen,
		    pcvr->rcBlt.left, pcvr->rcBlt.top,
		    pcvr->rcBlt.right - pcvr->rcBlt.left,
		    pcvr->rcBlt.bottom - pcvr->rcBlt.top,
		    hdcScreen,
		    pcvr->rcBlt.left - pcvr->dxBlt,
		    pcvr->rcBlt.top - pcvr->dyBlt,
		    SRCCOPY);
	}

	// Now take care of any SPB bit restoration we need to do.
	//
	// Calculate the region to clip the RestoreSpb() output to:
	//
	// hrgnInvalid = hrgnVisOld - hrgnVisNew
	//
	if (TestWF(hwnd, WFHASSPB) && !(fsRgnEmpty & RE_VISOLD) &&
		CombineOldNewVis(hrgnInvalid, pcvr->hrgnVisOld, hrgnVisNew, RGN_DIFF, fsRgnEmpty))
	{
	    // Perform SPB bits restore.  We pass RestoreSpb() the region of
	    // the part of the SPB that got uncovered by this window rearrangement.
	    // It tries to restore as much of this area as it can from the SPB,
	    // and returns the area that could not be restored from the SPB.
	    //
	    // The device driver's SaveBitmap() function does not clip at all
	    // when it restores bits, which means that it might write bits
	    // in an otherwise valid area.  This means that the invalid area
	    // returned by RestoreSpb() may actually be LARGER than the original
	    // hrgnSpb passed in.
	    //
	    // RestoreSpb() returns TRUE if some part of hrgnInvalid needs
	    // to be invalidated.
	    //
	    if (!RestoreSpb(hwnd, hrgnInvalid, &hdcScreen))
	    {
		// If hrgnVisNew is empty, then we know the whole invalid
		// area is empty.
		//
		if (fsRgnEmpty & RE_VISNEW)
		{
		    goto InvalidEmpty;
		}
	    }

	    // hrgnInvalid += hrgnVisNew
	    //
	    if (!(fsRgnEmpty & RE_VISNEW))
                UnionRgn(hrgnInvalid, hrgnInvalid, hrgnVisNew);

            // Some of the area we calculated as valid may have gotten
            // obliterated by the SPB restore.  To ensure this isn't
            // the case, subtract off the hrgnInvalid returned by RestoreSpb.
            //
            if (!(fsRgnEmpty & RE_VALIDSUM))
            {
                switch (SubtractRgn(hrgnValid, hrgnValid, hrgnInvalid))
                {
                case NULLREGION:
                case ERROR:
                    fsRgnEmpty |= RE_VALIDSUM;
                    break;
                }
            }
	}
	else
	{
	    // No SPB. Simple hrgnInvalid calculation is:
	    //
	    // hrgnInvalid = hrgnVisNew + hrgnVisOld;
	    //
            if (pcvr->hrgnVisOld == NULL)
            {
                // If we couldn't create hrgnVisOld, then
                // invalidate the entire parent
                //
                SetRectRgn(hrgnInvalid,
                        hwndParent->rcWindow.left, hwndParent->rcWindow.top,
                        hwndParent->rcWindow.right, hwndParent->rcWindow.bottom);
            }
            else
            {
                if (!CombineOldNewVis(hrgnInvalid, pcvr->hrgnVisOld, hrgnVisNew, RGN_OR, fsRgnEmpty))
                    goto InvalidEmpty;
            }
	}

        // Update hrgnValidSum (we do this AFTER the RestoreSpb() call
        // in case hrgnValid got diddled by the SPB stuff above)
	//
	// hrgnValidSum += hrgnValid
	//
	if (!(fsRgnEmpty & RE_VALID))
	{
	    // If the sum region is empty, then COPY instead of OR
	    //
	    if (fsSumEmpty & RE_VALIDSUM)
		CopyRgn(hrgnValidSum, hrgnValid);
	    else
		UnionRgn(hrgnValidSum, hrgnValid, hrgnValidSum);
	    fsSumEmpty &= ~RE_VALIDSUM;
	}

	// Subtract hrgnValidSum from hrgnInvalid if non-empty,
        // otherwise use hrgnValid. Note: hrgnValid has been OR'ed
	// into hrgnValidSum already.
	//
	if (!(fsSumEmpty & RE_VALIDSUM) || !(fsRgnEmpty & RE_VALID))
	{
	    switch (SubtractRgn(hrgnInvalid, hrgnInvalid,
		    !(fsSumEmpty & RE_VALIDSUM) ? hrgnValidSum : hrgnValid))
	    {
	    case NULLREGION:
	    case ERROR:
InvalidEmpty:
		fsRgnEmpty |= RE_INVALID;
		break;
	    }
	}

	// If there are any SPB bits left over, it wasn't just created
	// (SWP_SHOWWINDOW), and an operation occured that invalidates
	// the spb bits, get rid of the spb.  A move, size, hide, or
	// zorder operation will invalidate the bits.  Note that we do this
	// outside of the SWP_NOREDRAW case in case the guy set that flag
	// when he had some SPB bits lying around.
	//
	if ( TestWF(hwnd, WFHASSPB) && !(pcvr->pos.flags  & SWP_SHOWWINDOW) &&
		(pcvr->pos.flags &
		(SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_HIDEWINDOW))
	     != (SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER) )
	{
	    FreeSpb(FindSpb(hwnd));
	}

	// Finally, free up hrgnVisOld.
	//
	if (pcvr->hrgnVisOld)
	{
	    DeleteObject(pcvr->hrgnVisOld);
            pcvr->hrgnVisOld = NULL;
	}

        // BACKWARD COMPATIBILITY HACK
        //
        // In 3.0, a ShowWindow() NEVER invalidated any of the children.
        // It would invalidate the parent and the window being shown, but
        // no others.
        //
        // We only apply hack (a) to 3.0 apps when all the windows involved
        // are doing a SWP_SHOWWINDOW: if any aren't, then we have to make
        // sure the siblings are invalidated too.  So, we count the windows
        // doing a SHOWWINDOW and compare it to the total count in the CVR.
        //
        if (!TestWF(hwnd, WFWIN31COMPAT) && (pcvr->pos.flags & SWP_SHOWWINDOW))
            cwndShowing++;

	// Update hrgnInvalidSum:
	//
	// hrgnInvalidSum += hrgnInvalid
	//
	if (!(fsRgnEmpty & RE_INVALID))
	{
            // BACKWARD COMPATIBILITY HACK
            //
            // In many cases including ShowWindow, CS_V/HREDRAW,
            // SWP_NOCOPYBITS, etc, 3.0 always invalidated the window with
            // (HRGN)1, regardless of how it was clipped by children, siblings,
            // or parents.  Besides being more efficient, this caused child
            // windows that would otherwise not get update regions to get
            // invalidated -- see the hack notes in InternalInvalidate2.
            //
            // This is a performance hack (usually) because (HRGN)1 can save
            // a lot of region calculations in the normal case.  So, we do this
            // for 3.1 apps as well as 3.0 apps.
            //
            // We detect the case as follows: invalid area not empty,
            // valid area empty, and new visrgn not empty.
            //
            if ((fsRgnEmpty & RE_VALID) && !(fsRgnEmpty & RE_VISNEW))
                InternalInvalidate(hwnd, (HRGN)1, RDW_INVALIDATE | RDW_FRAME | RDW_ERASE | RDW_ALLCHILDREN);

	    // If the sum region is empty, then COPY instead of OR
	    //
	    if (fsSumEmpty & RE_INVALIDSUM)
	    {
		// HACK ALERT:
		// If this is the last pass through the loop (cIter == 0)
		// and hrgnInvalidSum is currently empty,
		// then instead of copying hrgnInvalid to hrgnInvalidSum,
		// just set hrgnInvalidate to hrgnInvalid.  This saves
		// a region copy in the single-window case.
		//
		if (cIter == 0)
		{
		    hrgnInvalidate = hrgnInvalid;
		}
		else
		{
		    CopyRgn(hrgnInvalidSum, hrgnInvalid);
		}
	    }
            else
	    {
		UnionRgn(hrgnInvalidSum, hrgnInvalid, hrgnInvalidSum);
	    }
	    fsSumEmpty &= ~RE_INVALIDSUM;
	}
    }	// for (... pcvr ...)

    // Now, invalidate as needed.
    //
    if (!(fsSumEmpty & RE_INVALIDSUM))
    {
        // BACKWARD COMPATIBILITY HACK (see above)
        //
        // If all the windows involved were being shown, then
        // invalidate the parent ONLY -- don't enumerate any children.
        // (the windows involved have already been invalidated above).
        // This hack is only applied to 3.0 apps (see above).
        //
	InternalInvalidate(hwndParent, hrgnInvalidate,
                (cwndShowing == psmwp->ccvr ?
                (RDW_INVALIDATE | RDW_ERASE | RDW_NOCHILDREN) :
                (RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN)) );
    }

    // All the dirty work is done. Ok to leave the semaphores we entered
    // earlier.
    //
AllDone:
    if (lpDisplayCriticalSection)
	(*lpDisplayCriticalSection)(FALSE);

    //LockVisRegions(HWND_DESKTOP, FALSE);

    // If necessary, release the screen DC
    //
    if (hdcScreen)
    {
	// Reset the visrgn before we go...
	//
	SelectVisRgn(hdcScreen, hrgnScreen);

	// Make sure that the drawing we did in this
	// DC does not affect any SPBs.  Clear the dirty rect.
	//
	SetBoundsRect(hdcScreen, NULL, DCB_SET | DCB_WINDOWMGR);

	InternalReleaseDC(hdcScreen);
    }

    return fSyncPaint;
}

int _fastcall BltValidInit(PSMWP psmwp)
{
    int cIter;
    int ccvr;
    PCVR pcvr;
    BOOL fChangeState;

    // Before we change any window state, calculate the old visrgn
    //
    cIter = 0;
    fChangeState = FALSE;
    for (pcvr = psmwp->rgcvr, ccvr = psmwp->ccvr; --ccvr >= 0; pcvr++)
    {
        WORD flags = pcvr->pos.flags;

	// Before we change any window's state, ensure that any SPBs
	// over the window's old location are invalidated if necessary.
	// This must be done because no WM_PAINT messages will be
	// sent to anyone for the covered area if the area is obscured
	// by other windows.
	//
        if (AnySpbs() && !(flags & SWP_NOREDRAW))
	    SpbCheckRect(pcvr->pos.hwnd, &pcvr->pos.hwnd->rcWindow, DCX_WINDOW);

	// Count the number of passes through the loop
	//
	cIter++;

        // Remember if any SWPs need their state changed.
        //
        if ((flags & SWP_CHANGEMASK) != SWP_NOCHANGE)
            fChangeState = TRUE;

	// If we're not redrawing, no need to calculate visrgn
	//
        if (flags & SWP_NOREDRAW)
	    continue;

	pcvr->fsRE = 0;
	pcvr->hrgnVisOld = CreateRectRgn(0, 0, 0, 0);
	if (pcvr->hrgnVisOld == NULL ||
		!SwpCalcVisRgn(pcvr->pos.hwnd, pcvr->hrgnVisOld))
	{
	    pcvr->fsRE = RE_VISOLD;
	}
    }

    // If none of the SMWPs in the list need their state changed, bail
    // out by returning a 0 count.
    //
    return (fChangeState ? cIter : 0);
}

void _fastcall ChangeStates(PSMWP psmwp)
{
    int ccvr;
    PCVR pcvr;
    HWND hwndParent;

    // Change the window states
    //
    hwndParent = psmwp->rgcvr[0].pos.hwnd->hwndParent;

    for (pcvr = psmwp->rgcvr, ccvr = psmwp->ccvr; --ccvr >= 0; pcvr++)
    {
        HWND hwnd = pcvr->pos.hwnd;

        // It's an error to have WFTOGGLETOPMOST and SWP_NOZORDER set here...
        // (since we wouldn't get to the TOGGLETOPMOST test code)
        //
        Assert(!(TestWF(hwnd, WFTOGGLETOPMOST) && (pcvr->pos.flags & SWP_NOZORDER)));

        // First quickly check to see if there is any state to change.
        // If not, just continue.
        //
        if ((pcvr->pos.flags & SWP_CHANGEMASK) == SWP_NOCHANGE)
        {
            pcvr->pos.flags |= SWP_NOREDRAW;
            continue;
        }

	// Before we do anything, check to see if we're only Z-ordering.
	// If so, then check to see if we're already in the right place,
	// and if so, clear the ZORDER flag.
	//
	// We have to make this test in the state-change loop if previous
	// windows in the WINDOWPOS list were Z-ordered, since the test depends
	// on any ordering that may have happened previously.
	//
	// We don't bother to do this redundancy check if there are
	// other bits set, because the amount of time saved in that
	// case is about as much as the amount of time it takes to
	// test for redundancy.
	//
	if ((pcvr->pos.flags & SWP_CHANGEMASK) == (SWP_NOCHANGE & ~SWP_NOZORDER))
	{
	    // If the window's Z order won't be changing, then
	    // we can clear the ZORDER bit and set NOREDRAW.
	    //
            if (!TestWF(hwnd, WFTOGGLETOPMOST) && ValidateZorder(pcvr))
	    {
		// The window's already in the right place:
		// Set SWP_NOZORDER bit, set SWP_NOREDRAW,
		// and destroy the visrgn that we created earlier.
		//
		pcvr->pos.flags |= (SWP_NOZORDER | SWP_NOREDRAW);
                if (pcvr->hrgnVisOld)
		{
		    DeleteObject(pcvr->hrgnVisOld);
                    pcvr->hrgnVisOld = NULL;
		}
                continue;
	    }
	}

	// Change the window state, as appropriate...
	//
	if ( (pcvr->pos.flags &
	     (SWP_NOMOVE | SWP_NOSIZE | SWP_NOCLIENTSIZE | SWP_NOCLIENTMOVE)) !=
	     (SWP_NOMOVE | SWP_NOSIZE | SWP_NOCLIENTSIZE | SWP_NOCLIENTMOVE) )
	{
	    // Set up the new window and client rectangles.
	    //
	    hwnd->rcWindow.left   = hwndParent->rcClient.left + pcvr->pos.x;
	    hwnd->rcWindow.right  = hwnd->rcWindow.left + pcvr->pos.cx;
	    hwnd->rcWindow.top	  = hwndParent->rcClient.top + pcvr->pos.y;
	    hwnd->rcWindow.bottom = hwnd->rcWindow.top + pcvr->pos.cy;

	    // If the client moved relative to its parent,
	    // offset the caret by the amount that rcBlt moved
	    // relative to the client rect.
	    //
	    if (pcvr->pos.hwnd == caret.hwnd)
	    {
		// Calculate the distance the contents of the client area
		// is moving, in client-relative coordinates.
		//
		// Calculates dBlt + (old position - new position)
		//
		int dx = pcvr->dxBlt +
			(hwnd->rcClient.left - hwndParent->rcClient.left) -
			pcvr->xClientNew;

		int dy = pcvr->dyBlt +
			(hwnd->rcClient.top - hwndParent->rcClient.top) -
			pcvr->yClientNew;

		if ((dx | dy) != 0)
		{
		    caret.x += dx;
		    caret.y += dy;
		}
	    }

	    // Set up the new client rect
	    // coordinates provided.
	    //
	    hwnd->rcClient.left   = pcvr->xClientNew + hwndParent->rcClient.left;
	    hwnd->rcClient.right  = hwnd->rcClient.left + pcvr->cxClientNew;
	    hwnd->rcClient.top	  = pcvr->yClientNew + hwndParent->rcClient.top;
	    hwnd->rcClient.bottom = hwnd->rcClient.top	+ pcvr->cyClientNew;

	    // Offset the absolute positions of the
	    // window's update region, and the position and update
	    // regions of its children.
	    //
	    if ((pcvr->dxBlt | pcvr->dyBlt) != 0)
	    {
		if (hwnd->hrgnUpdate > (HRGN)1)
		    OffsetRgn(hwnd->hrgnUpdate, pcvr->dxBlt, pcvr->dyBlt);

		OffsetChildren(hwnd, pcvr->dxBlt, pcvr->dyBlt, NULL);
	    }
	}

	// Change the Z order if the flag is set
	if (!(pcvr->pos.flags & SWP_NOZORDER))
	{
	    UnlinkWindow(hwnd, &hwndParent->hwndChild);
	    LinkWindow(hwnd, pcvr->pos.hwndInsertAfter,  &hwndParent->hwndChild);
	}

        // HACK ALERT
        //
        // ValidateZOrder() depends on rational, consistent setting of the
        // WEFTOPMOST bit in order for it to work properly.  What this means
        // is that we can't set or clear these bits ahead of time based on
        // where the window is moving to: instead we have to change the bit
        // after we've moved it.  Enter the WFTOGGLETOPMOST bit: that bit
        // is set in ZOrderByOwner() based on what the topmost bit will
        // eventually be set to.  To maintain a consistent state, we make
        // any changes AFTER the window has been Z-ordered.
        //
        if (TestWF(hwnd, WFTOGGLETOPMOST))
        {
            ClrWF(hwnd, WFTOGGLETOPMOST);
            ((BYTE *)&hwnd->state)[HIBYTE(WEFTOPMOST)] ^= LOBYTE(WEFTOPMOST);
        }

	// Handle SWP_HIDEWINDOW and SWP_SHOWWINDOW, by clearing or setting
	// the WS_VISIBLE bit.
	//
	if (pcvr->pos.flags & SWP_SHOWWINDOW)
	{
	    // Set the WS_VISIBLE bit.
	    //
	    SetVisible(hwnd, TRUE);

	    // If we're redrawing, create an SPB for this window if
	    // needed.
	    //
	    if (!(pcvr->pos.flags & SWP_NOREDRAW))
	    {
		// ONLY create an SPB if this window happens to be
		// on TOP of all others. NOTE: We could optimize this by
		// passing in the new vis rgn to CreateSpb() so that the
		// non-visible part of the window is automatically
		// invalid in the SPB.
		//
		if (TestCF(hwnd, CFSAVEBITS))
		{
		    // If this window is the topmost VISIBLE window,
		    // then we can create an SPB.
		    //
		    HWND hwndT = hwnd->hwndParent->hwndChild;
		    for ( ; hwndT != NULL; hwndT = hwndT->hwndNext)
		    {
			if (hwndT == hwnd)
			{
			    if (hdcScreen == NULL)
				hdcScreen = GetScreenDC();

			    CreateSpb(hwnd, FALSE, hdcScreen);
			    break;
			}
			if (TestWF(hwndT, WFVISIBLE))
			    break;
		    }
		}
	    }
	}
	else if (pcvr->pos.flags & SWP_HIDEWINDOW)
	{
	    // Clear the WS_VISIBLE bit.
	    //
	    SetVisible(hwnd, FALSE);
	}

        // BACKWARD COMPATIBILITY HACK
        //
        // Under 3.0, window frames were always redrawn, even if
        // SWP_NOREDRAW was specified.  If we've gotten this far
        // and we're visible, and SWP_NOREDRAW was specified, set
        // the WFSENDNCPAINT bit.
        //
        // Apps such as ABC Flowcharter and 123W assume this.
        // Typical offending code is MoveWindow(hwnd, ..., FALSE);
        // followed by InvalidateRect(hwnd, NULL, TRUE);
        //
        if (!TestWF(hwnd, WFWIN31COMPAT) && TestWF(hwnd, WFVISIBLE) && (pcvr->pos.flags & SWP_NOREDRAW))
            SetWF(hwnd, WFSENDNCPAINT);


    }	// for (... pcvr ...)
}

//**************************************************************************
//
// SwpCalcVisRgn(hwnd, hrgn)
//
// This routine calculates a non-clipchildren visrgn for hwnd into hrgn.
//
BOOL SwpCalcVisRgn(HWND hwnd, HRGN hrgn)
{
    // If this window is invisible, then
    // the visrgn will be empty, so return FALSE.
    //
    if (!TestWF(hwnd, WFVISIBLE))
	return FALSE;

    // Otherwise do it the hard way...
    //
    return CalcVisRgn(hrgn, hwnd, hwnd,
	    (TestWF(hwnd, WFCLIPSIBLINGS)
	    ? (DCX_CLIPSIBLINGS | DCX_WINDOW)
	    : (DCX_WINDOW)));
}

//**************************************************************************
//
// BOOL CombineOldNewVis()
//
// ORs or DIFFs hrgnOldVis and hrgnNewVis, depending on crgn, and the
// RE_* bits of fsRgnEmpty.  Basically, this routine handles the optimization
// where if either region is empty, the other can be copied.  Returns FALSE
// if the result is empty.
//
BOOL CombineOldNewVis(HRGN hrgn,
	HRGN hrgnVisOld, HRGN hrgnVisNew, WORD crgn, WORD fsRgnEmpty)
{
    switch (fsRgnEmpty & (RE_VISOLD | RE_VISNEW))
    {
    case RE_VISOLD:
	// If we're calculating old - new and old is empty, then result is empty.
	// Otherwise, result is new.
	//
	if (crgn == RGN_DIFF)
            return(FALSE);
	CopyRgn(hrgn, hrgnVisNew);
        break;

    case RE_VISNEW:
	// New is empty: result will be the old.
	//
	CopyRgn(hrgn, hrgnVisOld);
        break;

    case RE_VISNEW | RE_VISOLD:
	// Both empty: so's the result.
	//
        return(FALSE);
        break;

    case 0:
	// Neither are empty: do the real combine.
	//
	switch (CombineRgn(hrgn, hrgnVisOld, hrgnVisNew, crgn))
	{
	case NULLREGION:
	case ERROR:
            return(FALSE);
        default:
            break;
        }
        break;
    }
    return(TRUE);
}

//**************************************************************************
//
// void CalcValidRects(psmwp)
//
// Based on the WINDOWPOS flags in the fs  parameter in each WINDOWPOS structure, this
// routine calcs the new position and size of each window, determines if
// its changing Z order, or whether its showing or hiding. Any redundant
// flags are AND'ed out of the fs  parameter. If no redrawing is needed,
// SWP_NOREDRAW is OR'ed into the flags. This is called from
// WinSetMultWindowPos().
//
void CalcValidRects(PSMWP psmwp, HWND FAR* phwndNewActive)
{
    PCVR pcvr;
    HWND hwnd;
    HWND hwndParent;
    HWND hwndNewActive = NULL;
    int cxSrc, cySrc;
    int cxDst, cyDst;
    int cmd;
    int ccvr;
    BOOL fNoZorder, fForceNCCalcSize;
    NCCALCSIZE_PARAMS params;
    int xClientOld, yClientOld;
    int cxClientOld, cyClientOld;
    int xWindowOld, yWindowOld;
    int cxWindowOld, cyWindowOld;

    hwndParent = psmwp->rgcvr[0].pos.hwnd->hwndParent;

    fNoZorder = TRUE;

    // Go through the SMWP list, enumerating each WINDOWPOS, and compute
    // its new window and client rectangles.
    //
    for (pcvr = psmwp->rgcvr, ccvr = psmwp->ccvr; --ccvr >= 0; pcvr++)
    {
	hwnd = pcvr->pos.hwnd;

        // Used for 3.0 compatibility.  3.0 sent the NCCALCSIZE message even if
        // the size of the window wasn't changing.
        //
        fForceNCCalcSize = FALSE;

        if (!hwndNewActive && !(pcvr->pos.flags & SWP_NOACTIVATE))
            hwndNewActive = hwnd;

	if (!(pcvr->pos.flags & SWP_NOSENDCHANGING))
	{
	    WINDOWPOS pos;

	    // Make a copy on the stack, so that we don't
	    // hand out pointers to USER's DS...
	    //
	    pos = pcvr->pos;
	    SendMessage(hwnd, WM_WINDOWPOSCHANGING,
		    0, (LPARAM)(WINDOWPOS FAR *)&pos);

            // Make sure window still exists.
            if (!IsWindow(hwnd))
            {
                /*
                 * Set these bits so that we don't mess around with
                 * this swp in any other functions.
                 */
                pcvr->pos.flags = SWP_NOREDRAW | SWP_NOCHANGE;
                continue;
            }

	    // Put the results back...
	    //
	    pcvr->pos = pos;
        }

	// Rember the old window rectangle in parent coordinates
	//
	xWindowOld  = hwnd->rcWindow.left   - hwndParent->rcClient.left;
	yWindowOld  = hwnd->rcWindow.top    - hwndParent->rcClient.top;
	cxWindowOld = hwnd->rcWindow.right  - hwnd->rcWindow.left;
	cyWindowOld = hwnd->rcWindow.bottom - hwnd->rcWindow.top;

	// Assume the client's not moving or sizing
	//
	pcvr->pos.flags |= (SWP_NOCLIENTSIZE | SWP_NOCLIENTMOVE);

	if (!(pcvr->pos.flags & SWP_NOMOVE))
	{
	    if (pcvr->pos.x == xWindowOld && pcvr->pos.y == yWindowOld)
		pcvr->pos.flags |= SWP_NOMOVE;
	}
	else
	{
	    pcvr->pos.x = xWindowOld;
	    pcvr->pos.y = yWindowOld;
        }

	if (!(pcvr->pos.flags & SWP_NOSIZE))
	{
	    // Don't allow an invalid window rectangle.
	    //
	    if (pcvr->pos.cx < 0)
		pcvr->pos.cx = 0;

	    if (pcvr->pos.cy < 0)
		pcvr->pos.cy = 0;

	    if (pcvr->pos.cx == cxWindowOld && pcvr->pos.cy == cyWindowOld) {
		pcvr->pos.flags |= SWP_NOSIZE;
                if (!TestWF(hwnd, WFWIN31COMPAT))
                    fForceNCCalcSize = TRUE;
            }
	}
	else
	{
	    pcvr->pos.cx = cxWindowOld;
	    pcvr->pos.cy = cyWindowOld;
        }

	// If showing and already visible, or hiding and already hidden,
	// turn off the appropriate bit.
	//
	if (TestWF(hwnd, WFVISIBLE))
	{
	    pcvr->pos.flags &= ~SWP_SHOWWINDOW;
	}
	else
	{
	    pcvr->pos.flags &= ~SWP_HIDEWINDOW;

	    // If hidden, and we're NOT showing, then we won't be drawing,
	    // no matter what else is going on.
	    //
	    if (!(pcvr->pos.flags & SWP_SHOWWINDOW))
		pcvr->pos.flags |= SWP_NOREDRAW;
        }

	// If we're Z-ordering, we can try to remove the Z order
	// bit, as long as all previous windows in the WINDOWPOS list
        // SWP_NOZORDER set, or were already in the correct place.
	//
        // The reason we don't do this for each window individually
        // is that a window's eventual Z order depends on changes that
        // may have occured on windows earlier in the WINDOWPOS list,
        // so we can only call ValidateZorder if none of the previous
        // windows have changed.
        //
	if (fNoZorder && !(pcvr->pos.flags & SWP_NOZORDER))
	{
            // If the TOPMOST bit is changing, the Z order is "changing",
            // so don't clear the bit even if it's in the right place in the list.
            //
            fNoZorder = FALSE;
            if (!TestWF(hwnd, WFTOGGLETOPMOST) && ValidateZorder(pcvr))
            {
                fNoZorder = TRUE;
                pcvr->pos.flags |= SWP_NOZORDER;
            }
        }

	// If no change is occuring, or if a parent is invisible,
	// we won't be redrawing.
	//
        if (!(pcvr->pos.flags & SWP_NOREDRAW))
	{
	    if ((pcvr->pos.flags & SWP_CHANGEMASK) == SWP_NOCHANGE ||
		    !FChildVisible(hwnd))
	    {
		pcvr->pos.flags |= SWP_NOREDRAW;
	    }
	}

        // BACKWARD COMPATIBILITY HACK
        //
        // In 3.0, if a window was moving but not sizing, we'd send the
        // WM_NCCALCSIZE message anyhow.  Lotus Notes 2.1 depends on this
        // in order to move its "navigation bar" when the main window moves.
        //
        if (!(pcvr->pos.flags & SWP_NOMOVE) && !TestWF(hwnd, WFWIN31COMPAT) &&
                    (GetAppCompatFlags(LpqFromHq(hwnd->hq)->hTask) & GACF_NCCALCSIZEONMOVE))
            fForceNCCalcSize = TRUE;

	// If the window rect is sizing, or if the frame has changed,
	// send the WM_NCCALCSIZE message and deal with valid areas.
	//
        if (((pcvr->pos.flags & (SWP_NOSIZE | SWP_FRAMECHANGED)) != SWP_NOSIZE) ||
            fForceNCCalcSize)
	{
	    WINDOWPOS pos;

	    // Set up NCCALCSIZE message parameters (in parent coords)
	    // wParam = fClientOnly = TRUE
	    // lParam = &params
	    //
	    pos = pcvr->pos;	 // Make a local stack copy
	    params.lppos = &pos;

	    // params.rgrc[0] = rcWindowNew = New window rectangle
	    // params.rgrc[1] = rcWindowOld = Old window rectangle
	    // params.rgrc[2] = rcClientOld = Old client rectangle
	    //
	    #define rcWindowNew params.rgrc[0]
	    #define rcWindowOld params.rgrc[1]
	    #define rcClientOld params.rgrc[2]

	    // Set up rcWindowNew in parent relative coordinates
	    //
	    rcWindowNew.left   = pcvr->pos.x;
	    rcWindowNew.right  = rcWindowNew.left + pcvr->pos.cx;
	    rcWindowNew.top    = pcvr->pos.y;
	    rcWindowNew.bottom = rcWindowNew.top  + pcvr->pos.cy;

	    // Set up rcWindowOld in parent relative coordinates
	    //
	    rcWindowOld.left   = hwnd->rcWindow.left   - hwndParent->rcClient.left;
	    rcWindowOld.right  = hwnd->rcWindow.right  - hwndParent->rcClient.left;
	    rcWindowOld.top    = hwnd->rcWindow.top    - hwndParent->rcClient.top;
	    rcWindowOld.bottom = hwnd->rcWindow.bottom - hwndParent->rcClient.top;

	    // Set up rcClientOld in parent relative coordinates
	    //
	    rcClientOld.left   = hwnd->rcClient.left   - hwndParent->rcClient.left;
	    rcClientOld.right  = hwnd->rcClient.right  - hwndParent->rcClient.left;
	    rcClientOld.top    = hwnd->rcClient.top    - hwndParent->rcClient.top;
	    rcClientOld.bottom = hwnd->rcClient.bottom - hwndParent->rcClient.top;

	    // Keep around a copy of the old client position
	    //
	    xClientOld	= rcClientOld.left;
	    cxClientOld = rcClientOld.right  - rcClientOld.left;
	    yClientOld	= rcClientOld.top;
	    cyClientOld = rcClientOld.bottom - rcClientOld.top;

	    cmd = (WORD)(DWORD)SendMessage(hwnd, WM_NCCALCSIZE, (WPARAM)TRUE,
		    (LPARAM)(LPNCCALCSIZE_PARAMS)&params);

            // Make sure window still exists.
            if (!IsWindow(hwnd))
            {
                /*
                 * Set these bits so that we don't mess around with
                 * this swp in any other functions.
                 */
                pcvr->pos.flags = SWP_NOREDRAW | SWP_NOCHANGE;
                continue;
            }

	    // Upon return from NCCALCSIZE:
	    //
	    // params.rgrc[0] = rcClientNew = New client rect
            // params.rgrc[1] = rcValidDst  = Destination valid rectangle
            // params.rgrc[2] = rcValidSrc  = Source valid rectangle
	    //
	    #undef rcWindowNew
	    #undef rcWindowOld
	    #undef rcClientOld

	    #define rcClientNew params.rgrc[0]
            #define rcValidDst  params.rgrc[1]
            #define rcValidSrc  params.rgrc[2]

	    // Calculate the distance the window contents are
	    // moving.	If 0 or an invalid value was returned
	    // from the WM_NCCALCSIZE message, assume the
	    // entire client area is valid and top-left aligned.
	    //
	    if (cmd < WVR_MINVALID || cmd > WVR_MAXVALID)
	    {
		// We don't need to copy rcValidSrc to rcClientOld,
		// because it's already stored in rgrc[2].
		//
		// rcValidSrc = rcClientOld
		rcValidDst = rcClientNew;

		cmd = WVR_ALIGNTOP | WVR_ALIGNLEFT;
	    }

	    // Calculate the distance we'll be shifting bits...
	    //
	    pcvr->dxBlt = rcValidDst.left - rcValidSrc.left;
	    pcvr->dyBlt = rcValidDst.top  - rcValidSrc.top;

	    // Calculate new client rect size and position
	    //
	    pcvr->xClientNew = rcClientNew.left;
	    pcvr->yClientNew = rcClientNew.top;

	    pcvr->cxClientNew = rcClientNew.right  - rcClientNew.left;
	    pcvr->cyClientNew = rcClientNew.bottom - rcClientNew.top;

	    // Figure out whether the client rectangle is moving or sizing,
	    // and diddle the appropriate bit if not.
	    //
	    if (xClientOld != rcClientNew.left || yClientOld != rcClientNew.top)
		pcvr->pos.flags &= ~SWP_NOCLIENTMOVE;

	    if (cxClientOld != pcvr->cxClientNew || cyClientOld != pcvr->cyClientNew)
		pcvr->pos.flags &= ~SWP_NOCLIENTSIZE;

	    // If the caller doesn't want us to save any bits, then don't.
	    //
	    if (pcvr->pos.flags & SWP_NOCOPYBITS)
	    {
AllInvalid:
		// The entire window is invalid: Set the blt rectangle
		// to empty, to ensure nothing gets bltted.
		//
		pcvr->rcBlt.left  = pcvr->rcBlt.top    =
		pcvr->rcBlt.right = pcvr->rcBlt.bottom = 0;

		continue;
            }

	    // If this is a transparent window, be sure to invalidate
	    // everything, because only some of the window's bits are
	    // blittable.
	    //
	    if (TestWF(hwnd, WEFTRANSPARENT))
		goto AllInvalid;

	    // If both client and window did not change size, the frame didn't
	    // change, and the blt rectangle moved the same distance as the
	    // rectangle, then the entire window area is valid.
	    //
	    if ( ((pcvr->pos.flags &
		    (SWP_NOSIZE | SWP_NOCLIENTSIZE | SWP_FRAMECHANGED))
		    == (SWP_NOSIZE | SWP_NOCLIENTSIZE)) &&
		    pcvr->dxBlt == (pcvr->pos.x - xWindowOld) &&
		    pcvr->dyBlt == (pcvr->pos.y - yWindowOld) )
	    {
		goto AllValid;
	    }

	    // Now compute the valid blt rectangle.
	    //
	    // Check for horz or vert client size changes
	    //
	    // NOTE: Assumes WVR_REDRAW == WVR_HREDRAW | WVR_VREDRAW
	    //
	    if (cxClientOld != pcvr->cxClientNew)
	    {
		if ((cmd & WVR_HREDRAW) || TestCF(hwnd, CFHREDRAW))
		    goto AllInvalid;
	    }

	    if (cyClientOld != pcvr->cyClientNew)
	    {
		if ((cmd & WVR_VREDRAW) || TestCF(hwnd, CFVREDRAW))
		    goto AllInvalid;
	    }

	    cxSrc = rcValidSrc.right  - rcValidSrc.left;
	    cySrc = rcValidSrc.bottom - rcValidSrc.top;

	    cxDst = rcValidDst.right  - rcValidDst.left;
	    cyDst = rcValidDst.bottom - rcValidDst.top;

	    if (cmd & WVR_ALIGNRIGHT)
		rcValidDst.left += (cxDst - cxSrc);

	    if (cmd & WVR_ALIGNBOTTOM)
		rcValidDst.top += (cyDst - cySrc);

	    // Superimpose the source on the destination, and intersect
	    // the rectangles.	This is done by looking at the
	    // extent of the rectangles, and pinning as appropriate.
	    //
	    if (cxSrc < cxDst)
		rcValidDst.right = rcValidDst.left + cxSrc;

	    if (cySrc < cyDst)
		rcValidDst.bottom = rcValidDst.top + cySrc;

	    // Finally map the blt rectangle to screen coordinates.
	    //
	    pcvr->rcBlt.left   = rcValidDst.left   + hwndParent->rcClient.left;
	    pcvr->rcBlt.right  = rcValidDst.right  + hwndParent->rcClient.left;
	    pcvr->rcBlt.top    = rcValidDst.top    + hwndParent->rcClient.top;
            pcvr->rcBlt.bottom = rcValidDst.bottom + hwndParent->rcClient.top;
	}
	else	    // if !SWP_NOSIZE or SWP_FRAMECHANGED
	{
AllValid:
	    // No client size change: Blt the entire window,
	    // including the frame.  Offset everything by
	    // the distance the window rect changed.
	    //
	    if (!(pcvr->pos.flags & SWP_NOCOPYBITS))
              {
   	        pcvr->rcBlt.left   = pcvr->pos.x + hwndParent->rcClient.left;
	        pcvr->rcBlt.right  = pcvr->rcBlt.left + pcvr->pos.cx;
	        pcvr->rcBlt.top    = pcvr->pos.y + hwndParent->rcClient.top;
	        pcvr->rcBlt.bottom = pcvr->rcBlt.top + pcvr->pos.cy;
              }

	    // Offset everything by the distance the window moved.
	    //
	    pcvr->dxBlt = pcvr->pos.x - xWindowOld;
	    pcvr->dyBlt = pcvr->pos.y - yWindowOld;

            // If we're moving, we need to set up the client.
            //
            if (!(pcvr->pos.flags & SWP_NOMOVE))
            {
                pcvr->pos.flags &= ~SWP_NOCLIENTMOVE;

                pcvr->xClientNew  = hwnd->rcClient.left - hwndParent->rcClient.left + pcvr->dxBlt;
                pcvr->yClientNew  = hwnd->rcClient.top  - hwndParent->rcClient.top + pcvr->dyBlt;
                pcvr->cxClientNew = hwnd->rcClient.right - hwnd->rcClient.left;
                pcvr->cyClientNew = hwnd->rcClient.bottom - hwnd->rcClient.top;
            }
	}
    }	// for (... pcvr ...)

    *phwndNewActive = hwndNewActive;
}

//**************************************************************************

//***************************************************************************
// ValidateZorder()
//
// Checks to see if the specified window is already in the specified Z order
// position, by comparing the current Z position with the specified hwndInsertAfter
//
BOOL ValidateZorder(PCVR pcvr)
{
    HWND hwnd;
    HWND hwndPrev;
    HWND hwndInsertAfter;
    BYTE bTopmost;

    hwnd = pcvr->pos.hwnd;
    hwndInsertAfter = pcvr->pos.hwndInsertAfter;

    if (hwndInsertAfter == HWND_BOTTOM)
        return (hwnd->hwndNext == NULL);

    hwndPrev = hwnd->hwndParent->hwndChild;
    if (hwndInsertAfter == HWND_TOP)
        return (hwndPrev == hwnd);

    // If we are not topmost, but hwndInsertAfter is, OR
    // if we are topmost, but hwndInsertAfter is not,
    // we need to adjust hwndInsertAfter to be the last of
    // the topmost windows.
    //
    // When we compare the state of the window, we must use
    // the EVENTUAL state of the window that is moving, but
    // the CURRENT state of the window it's inserted behind.
    //
    Assert(IsWindow(hwndInsertAfter));
    bTopmost = TestWF(hwnd, WEFTOPMOST);
    if (TestWF(hwnd, WFTOGGLETOPMOST))
        bTopmost ^= LOBYTE(WEFTOPMOST);
    if (bTopmost != (BYTE)TestWF(hwndInsertAfter, WEFTOPMOST))
    {
        hwndInsertAfter = GetLastTopMostWindow();

        // We're correctly positioned if we're already at the bottom
        //
        if (hwndInsertAfter == hwnd)
            return TRUE;

        pcvr->pos.hwndInsertAfter = hwndInsertAfter;
    }

    // Look for our previous window in the list...
    //
    if (hwndPrev != hwnd)
    {
        for ( ; hwndPrev != NULL; hwndPrev = hwndPrev->hwndNext)
        {
            if (hwndPrev->hwndNext == hwnd)
                return (hwndInsertAfter == hwndPrev);
        }
        Assert(FALSE);
    }

    return FALSE;
}

//**************************************************************************
//
// HandleWindowPosChanged(ppos)
//
// DefWindowProc() HandleWindowPosChanged handler.
//
void FAR HandleWindowPosChanged(HWND hwnd, WINDOWPOS FAR* ppos)
{
    if (!(ppos->flags & SWP_NOCLIENTMOVE))
    {
	HWND hwndParent = hwnd->hwndParent;

	SendMessage(hwnd, WM_MOVE, FALSE,
	    MAKELPARAM(hwnd->rcClient.left - hwndParent->rcClient.left,
		     hwnd->rcClient.top  - hwndParent->rcClient.top));
    }

    if (!(ppos->flags & SWP_NOCLIENTSIZE))
    {
	if (TestWF(hwnd, WFMINIMIZED))
	    SendSizeMessage(hwnd, SIZEICONIC);
	else if (TestWF(hwnd, WFMAXIMIZED))
	    SendSizeMessage(hwnd, SIZEFULLSCREEN);
	else
	    SendSizeMessage(hwnd, SIZENORMAL);
    }
}

#ifdef DISABLE

// NOTE: this is a semi-translated version of the PM SetParent() function

//**************************************************************************
//
// BOOL SetParent(hwnd, hwndNewParent, fRedraw)
//
// This routine disassociates hwnd with its current parent and reassociates
// it with hwndNewParent, becoming the first child. If hwndNewParent is
// HWND_OBJECT, hwnd becomes an object window, with a parent of NULL.
// If fRedraw is TRUE, the appropriate redrawing is performed. If FALSE,
// The window isn't redrawn at all.
//
BOOL FAR SetParent(HWND hwnd, HWND hwndNewParent, BOOL fRedraw)
{
    int x, y;
    HWND hwndOldParent;
    HWND hwndNewParent, hwndOldParent;
    BOOL fVisible;

#ifdef DEBUG
    // Make sure the new parent is not ourself or one of our
    // children, which could hang the system.
    //
    if (IsDescendant(hwndNewParent, hwnd))
        return FALSE; // Parent is child !!! refuse to do it
#endif

    // If this window is already of the correct parent, we're done.
    //
    if (hwndNewParent == hwnd->hwndParent)
        return TRUE;

    // If the window is invisible, no drawing necessary.
    //
    if (!(fVisible = TestWF(hwnd, WFVISIBLE)))
        fRedraw = FALSE;

    // If we need to redraw, hide the window on old parent.
    // Only need to redraw if window is truly visible.
    //
    if (fRedraw && (hwnd->fs & WF_TRUEVIS))
	ShowWindow(hwnd, FALSE);

    // Turn off the visible bit. This will destroy any update
    // regions, and clear the WF_TRUEVIS bits as appropriate.
    //
    SetVisible(hwnd, FALSE);

    hwndOldParent = hwnd->hwndParent;

    x = hwnd->rcWindow.left - hwndOldParent->rcWindow.left;
    y = hwnd->rcWindow.top - hwndOldParent->rcWindow.top;

    UnlinkWindow(hwnd, &hwndOldParent->hwndChild);
    hwnd->hwndParent = hwndNewParent;
    LinkWindow(hwnd, HWND_TOP, &hwndNewParent->hwndChild);

    // If we're not going to be showing the window, then we must
    // make sure that the WF_TRUEVIS bits are up to date, since it
    // won't be done by WinSetWindowPos().
    //
    if (!fRedraw && fVisible)
	SetVisible(hwnd, TRUE);

    return SetWindowPos(hwnd, NULL, x, y, 0, 0,
            (fRedraw ? (SWP_MOVE | SWP_SHOWWINDOW) : (SWP_NOREDRAW | SWP_MOVE)));
}

#endif	// DISABLE

//**************************************************************************
//
// ClrFTrueVis()
//
// Called when making a window invisible.  This routine destroys any update
// regions that may exist, and clears the WF_TRUEVIS of all windows below
// the passed in window.
//
void FAR ClrFTrueVis(register HWND hwnd)
{
    // Destroy hwnd and its children's update regions.
    // We do this here to guarantee that a hidden window
    // and its children don't have update regions.
    //
    // This fixes bugs when destroying windows that have
    // update regions (SendDestroyMessages) among others
    // and allows us to simplify WinSetParent().  This was
    // deemed better than hacking DoPaint() and/or
    // WinDestroyWindow().
    //
    // We can stop recursing when we find a window that doesn't
    // have the visible bit set, because by definition it won't
    // have any update regions below it (this routine will have been called)
    //
    if (NEEDSPAINT(hwnd))
    {
	if (hwnd->hrgnUpdate > (HRGN)1)
          {
            MakeObjectPrivate(hwnd->hrgnUpdate, FALSE);
	    DeleteObject(hwnd->hrgnUpdate);
          }
	ClrWF(hwnd, WFINTERNALPAINT);
	hwnd->hrgnUpdate = NULL;
	DecPaintCount(hwnd);
    }
    for (hwnd = hwnd->hwndChild; hwnd != NULL; hwnd = hwnd->hwndNext)
    {
	if (TestWF(hwnd, WFVISIBLE))
	{
	    // hwnd->fs &= ~WF_TRUEVIS;
	    ClrFTrueVis(hwnd);
        }
    }
}

PSMWP ZOrderByOwner(PSMWP psmwp);
PSMWP ZOrderByOwner2(BOOL FAR* pfSuccess, PSMWP psmwp, int iTop);
BOOL IsBehind(HWND hwnd, HWND hwndReference);
PSMWP AddSelfAndOwnees(BOOL FAR* pfSuccess, PSMWP psmwp, HWND hwnd, HWND hwndChange, HWND hwndInsertAfter, int iTop);
BOOL IsOwnee(HWND hwndOwnee, HWND hwndOwner);
HWND NextOwnedWindow(HWND hwnd, HWND hwndOwner, HWND hwndParent);
HWND GetRealOwner(HWND hwnd);

/* CheckTopmost return codes */
#define CTM_NOCHANGE        0
#define CTM_TOPMOST         1
#define CTM_NOTOPMOST       2
int _fastcall CheckTopmost(WINDOWPOS* ppos);
void _fastcall SetTopmost(HWND hwnd, BOOL fTopmost);

// Ensure that all windows in this list are sorted by owner.
//
PSMWP ZOrderByOwner(PSMWP psmwp)
{
    int i;
    WINDOWPOS pos;

    // For each SWP in the array, move it to the end of the array
    // and generate its entire owner tree in sorted order.
    //
    for (i = psmwp->ccvr; i-- != 0; )
    {
        int iScan;
        int iTop;
        BOOL fSuccess;
        int code;
        WINDOWPOS* ppos;

        code = CheckTopmost(&psmwp->rgcvr[0].pos);

        // Make a local copy for later...
        //
        pos = psmwp->rgcvr[0].pos;

        // Move the CVR to the end (if it isn't already)
        //
        iTop = psmwp->ccvr - 1;

        if (iTop != 0)
        {
            LCopyStruct(&psmwp->rgcvr[1], &psmwp->rgcvr[0], iTop * sizeof(CVR));
            psmwp->rgcvr[iTop].pos = pos;
        }

        psmwp = ZOrderByOwner2((BOOL FAR*)&fSuccess, psmwp, iTop);
        if (!fSuccess)
            break;

        // Now scan the list forwards (from the bottom of the
        // owner tree towards the root) looking for the window
        // we were positioning originally (it may have been in
        // the middle of the owner tree somewhere).  Update the
        // window pos structure stored there with the original
        // information (though the z-order info is retained from
        // the sort).
        //
        for (iScan = iTop; iScan != psmwp->ccvr; iScan++)
        {
            ppos = &psmwp->rgcvr[iScan].pos;

            if (ppos->hwnd == pos.hwnd)
            {
                ppos->x  = pos.x;
                ppos->y  = pos.y;
                ppos->cx = pos.cx;
                ppos->cy = pos.cy;
                ppos->flags ^= ((ppos->flags ^ pos.flags) & ~SWP_NOZORDER);
                break;
            }
        }

        // Deal with WEFTOPMOST bits.  If we're SETTING the TOPMOST bits,
        // we want to set them for this window and
        // all its owned windows -- the owners stay unchanged.  If we're
        // CLEARING, though, we need to enumerate ALL the windows, since
        // they all need to lose the topmost bit when one loses it.
        //
        // Note that since a status change doesn't necessarily mean that
        // the true Z order of the windows have changed, so ZOrderByOwner2
        // may not have enumerated all of the owned and owner windows.
        // So, we enumerate them separately here.
        //
        if (code != CTM_NOCHANGE)
        {
            HWND hwndRoot = pos.hwnd;

            // If we're CLEARING the topmost, then we want to enumerate
            // the owners and ownees, so start our enumeration at the root.
            //
            if (code == CTM_NOTOPMOST)
            {
                HWND hwnd;

                while (hwnd = GetRealOwner(hwndRoot))
                    hwndRoot = hwnd;
            }

            SetTopmost(hwndRoot, code == CTM_TOPMOST);
        }
    }
    return psmwp;
}

// Recursively enumerate owned windows starting from hwndRoot,
// to set the state of WEFTOPMOST.  Doesn't actually diddle
// this bit yet: the work gets done in ChangeStates():
// instead we just set the WFTOGGLETOPMOST bit as appropriate.
//
// We can't diddle the state until the Z order changes are done,
// or else GetTopMostWindow() and the like will do the wrong thing.
//
void _fastcall SetTopmost(HWND hwndRoot, BOOL fTopmost)
{
    HWND hwnd;

    // If the new state is different than the current state,
    // then set the TOGGLETOPMOST bit, so it'll get toggled
    // in ChangeStates().
    //
    ClrWF(hwndRoot, WFTOGGLETOPMOST);
    if ((TestWF(hwndRoot, WEFTOPMOST) && !fTopmost) ||
            (!TestWF(hwndRoot, WEFTOPMOST) && fTopmost))
        SetWF(hwndRoot, WFTOGGLETOPMOST);

    hwnd = NULL;
    while (hwnd = NextOwnedWindow(hwnd, hwndRoot, hwndRoot->hwndParent))
        SetTopmost(hwnd, fTopmost);
}

// This routine maps the special HWND_* values of ppos->hwndInsertAfter,
// and returns whether or not the window's owner group should be labelled
// TOPMOST or not, or left alone.
//
// Here are the TOPMOST rules.  If hwndInsertAfter is:
//
// 1. HWND_BOTTOM == (HWND)1:
//
//    The group is made non-TOPMOST.
//
// 2. HWND_TOPMOST == (HWND)-1:
//
//    hwndInsertAfter is set to HWND_TOP, and the group is made TOPMOST.
//
// 3. HWND_NOTOPMOST == (HWND)-2:
//
//    Treated same as HWND_TOP, except that the TOPMOST bit is cleared.
//    and the entire group is made non-topmost.
//    Used to make a topmost window non-topmost, but still leave it at
//    the top of the non-topmost pile.
//    The group is not changed if the window is already non-topmost.
//
// 4. HWND_TOP == (HWND)NULL:
//
//    hwndInsertAfter is set to the last TOPMOST window if hwnd
//    is not itself TOPMOST.  If hwnd IS TOPMOST, then hwndInsertAfter
//    remains HWND_TOP.
//
// 5. A TOPMOST window:
//
//    If a window is being inserted among the TOPMOST windows, then
//    the group becomes topmost too, EXCEPT if it's being inserted behind
//    the bottom-most topmost window: in that case the window retains
//    its current TOPMOST bit.
//
// 6. A non-TOPMOST window:
//
//    If a window is being inserted among non-TOPMOST windows, the group is made
//    non-TOPMOST and inserted there.
//
// Whenever a group is made TOPMOST, only that window and its ownees are made
// topmost.  When a group is made NOTOPMOST, the entire window is made non-topmost.
//
// This routine must NOT set SWP_NOZORDER if the topmost state is changing:
// this would prevent the topmost bits from getting toggled in ChangeStates.
//
int _fastcall CheckTopmost(WINDOWPOS* ppos)
{
    // BACKWARD COMPATIBILITY HACK
    //
    // If we're activating a window and Z-ordering too, we must ignore the
    // specified Z order and bring the window to the top, EXCEPT in the
    // following conditions:
    //
    // 1. The window is already active (in which case, the activation code
    //    will not be bringing the window to the top)
    //
    // 2. HWND_TOP or HWND_NOTOPMOST is specified.  This allows us to
    //    activate and move to topmost or nontopmost at the same time.
    //
    // NOTE: It would have been possible to modify ActivateWindow() to
    // take a flag to prevent it from ever doing the BringWindowToTop,
    // thus allowing SetWindowPos() to properly honor hwndInsertBehind
    // AND activation, but this change was considered too late in the
    // game -- there could be problems with existing 3.1 apps, such as
    // PenWin, etc.
    //
    if (!(ppos->flags & SWP_NOACTIVATE) &&
        !(ppos->flags & SWP_NOZORDER) &&
        (ppos->hwndInsertAfter != HWND_TOPMOST &&
         ppos->hwndInsertAfter != HWND_NOTOPMOST) )
    {
        if (ppos->hwnd != hwndActive)
        {
            ppos->hwndInsertAfter = HWND_TOP;
        }
    }

    // If we're not Z-ordering, don't do anything.
    //
    if (ppos->flags & SWP_NOZORDER)
        return CTM_NOCHANGE;

    if (ppos->hwndInsertAfter == HWND_BOTTOM)
    {
        return CTM_NOTOPMOST;
    }
    else if (ppos->hwndInsertAfter == HWND_NOTOPMOST)
    {
        // If currently topmost, move to top of non-topmost list.
        // Otherwise, no change.
        //
        // Note that we don't set SWP_NOZORDER -- we still need to
        // check the TOGGLETOPMOST bits in ChangeStates()
        //
        if (TestWF(ppos->hwnd, WEFTOPMOST))
        {
            ppos->hwndInsertAfter = GetLastTopMostWindow();
            if (ppos->hwndInsertAfter == ppos->hwnd)
                ppos->hwndInsertAfter = GetWindow(ppos->hwnd, GW_HWNDPREV);
        }
        else
        {
            ppos->hwndInsertAfter = GetWindow(ppos->hwnd, GW_HWNDPREV);
        }
        return CTM_NOTOPMOST;
    }
    else if (ppos->hwndInsertAfter == HWND_TOPMOST)
    {
        ppos->hwndInsertAfter = HWND_TOP;
        return CTM_TOPMOST;
    }
    else if (ppos->hwndInsertAfter == HWND_TOP)
    {
        // If we're not topmost, position ourself after
        // the last topmost window.
        //
        if (!TestWF(ppos->hwnd, WEFTOPMOST))
            ppos->hwndInsertAfter = GetLastTopMostWindow();

        return CTM_NOCHANGE;
    }

    // If we're being inserted after the last topmost window,
    // then don't change the topmost status.
    //
    if (ppos->hwndInsertAfter == GetLastTopMostWindow())
        return CTM_NOCHANGE;

    // Otherwise, if we're inserting a TOPMOST among non-TOPMOST,
    // or vice versa, change the status appropriately.
    //
    if (TestWF(ppos->hwndInsertAfter, WEFTOPMOST))
    {
        if (!TestWF(ppos->hwnd, WEFTOPMOST))
            return CTM_TOPMOST;
    }
    else
    {
        if (TestWF(ppos->hwnd, WEFTOPMOST))
            return CTM_NOTOPMOST;
    }
    return CTM_NOCHANGE;
}

#ifdef DEBUG
//
// Check to ensure that the topmost Z-ordering rules haven't been violated.
//
void ValidateTopmost(void)
{
    BOOL fInTopmost = TRUE;
    HWND hwnd;

    if (!hwndDesktop)
        return;

    for (hwnd = hwndDesktop->hwndChild; hwnd; hwnd = hwnd->hwndNext)
    {
        if (!TestWF(hwnd, WEFTOPMOST))
        {
            fInTopmost = FALSE;
        }
        else if (!fInTopmost)
        {
            DebugErr(DBF_ERROR, "SetWindowPos: WS_EX_TOPMOST window positioned incorrectly");
            break;
        }
    }
}
#endif

/**************************** Private Function  ***************************\
* ZOrderByOwner2 - Add the current window and all it owns to the SWP list,
* and arrange them in the new Z ordering.  Called only if the Z order of the
* window is changing.
*
* History:
*  03-Mar-88 by NeilK   Created
\***************************************************************************/

PSMWP ZOrderByOwner2(BOOL FAR* pfSuccess, PSMWP psmwp, int iTop)
{
    HWND hwndT;
    HWND hwndOwnerRoot;
    HWND hwndTopInsert;
    WINDOWPOS *ppos;
    HWND hwnd;
    HWND hwndInsertAfter;
    BOOL fSuccess;
    BOOL fHasOwnees;

    ppos = &psmwp->rgcvr[iTop].pos;

    // If inside message box processing, not Z ordering,
    // or if SWP_NOOWNERZORDER specified, all done.
    //
    if (fMessageBox || (ppos->flags & SWP_NOZORDER) || (ppos->flags & SWP_NOOWNERZORDER))
    {
        *pfSuccess = TRUE;
        return psmwp;
    }

    hwnd = ppos->hwnd;
    hwndInsertAfter = ppos->hwndInsertAfter;

    fHasOwnees = (BOOL)NextOwnedWindow(NULL, hwnd, hwnd->hwndParent);

    // If the window isn't owned, and it doesn't own any other window,
    // do nothing.
    //
    if (!hwnd->hwndOwner && !fHasOwnees)
    {
        *pfSuccess = TRUE;
        return psmwp;
    }

    // Find the unowned window to start building the tree from.
    // This is easy: just zip upwards until we find a window with no owner.
    //
    hwndOwnerRoot = hwndT = hwnd;
    while ((hwndT = GetRealOwner(hwndT)) != NULL)
        hwndOwnerRoot = hwndT;

    // We need to calculate what hwndInsertAfter should be for
    // the first (topmost) window of the SWP list.
    //
    // If hwndInsertAfter is part of the owner tree we'll be building,
    // then we want to reorder windows within the owner group, so the
    // entire group should maintain it's relative order.
    //
    // If hwndInsertAfter is part of another owner tree, then we want
    // the whole group relative to that.
    //
    // If hwndInsertAfter is HWND_BOTTOM, then we want the whole
    // group to go to the bottom, so we position it relative to
    // the bottom most window that is not part of the tree.  We also
    // want to put hwnd on the bottom relative to its owner siblings.
    //
    // If hwndInsertAfter is HWND_TOP, then bring the whole group
    // to the top, as well as bringing hwnd to the top relative to its
    // owner siblings.
    //
    // Assume the topmost of group is same as topmost
    // (true for all cases except where rearranging subtree of group)
    //
    hwndTopInsert = hwndInsertAfter;
    if (hwndInsertAfter == HWND_TOP)
    {
        // Bring the whole group to the top: nothing fancy to do.
        //
    }
    else if (hwndInsertAfter == HWND_BOTTOM)
    {
        // Put the whole group on the bottom.  hwndTopInsert should
        // be the bottommost window unowned by hwndOwnerRoot.
        //
        for (hwndT = hwnd->hwndParent->hwndChild; hwndT != NULL; hwndT = hwndT->hwndNext)
        {
            // If it's not owned, then this is the bottommost so far.
            //
            if (!IsOwnee(hwndT, hwndOwnerRoot))
                hwndTopInsert = hwndT;
        }

        // If there were no other windows not in our tree,
        // then there is no Z ordering change to be done.
        //
        if (hwndTopInsert == (HWND)HWND_BOTTOM)
        {
            ppos->flags |= SWP_NOZORDER;
        }
    }
    else
    {   // hwndInsertAfter is a window.  Compute hwndTopInsert
        //
        if (IsOwnee(hwndInsertAfter, hwndOwnerRoot))
        {
            // SPECIAL CASE: If we do not own any windows, and we're
            // being moved within our owner group in such a way that
            // we remain above our owner, then no other windows will
            // be moving with us, and we can just exit
            // without building our tree.  This can save a LOT of
            // extra work, especially with the MS apps CBT tutorials,
            // which do this kind of thing a lot.
            //
            if (!fHasOwnees)
            {
                // Make sure we will still be above our owner by searching
                // for our owner starting from hwndInsertAfter.  If we
                // find our owner, then hwndInsertAfter is above it.
                //
                for (hwndT = hwndInsertAfter; hwndT != NULL; hwndT = hwndT->hwndNext)
                {
                    if (hwndT == hwnd->hwndOwner)
                    {
                        *pfSuccess = TRUE;
                        return psmwp;
                    }
                }
            }

            // Part of same group: Find out which window the topmost
            // of the group is currently inserted behind.
            //
            hwndTopInsert = (HWND)HWND_TOP;
            for (hwndT = hwnd->hwndParent->hwndChild; hwndT != NULL; hwndT = hwndT->hwndNext)
            {
                if (IsOwnee(hwndT, hwndOwnerRoot))
                    break;
                hwndTopInsert = hwndT;
            }
        }
    }

    // Okay, now go recursively build the owned window list...
    //
    if (!(ppos->flags & SWP_NOZORDER))
    {
        // First "delete" the last entry (the one we're sorting with)
        //
        psmwp->ccvr--;

        psmwp = AddSelfAndOwnees(&fSuccess, psmwp,
                hwndOwnerRoot, hwnd, hwndInsertAfter, iTop);

        // Now set the place where the whole group is going.
        //
        psmwp->rgcvr[iTop].pos.hwndInsertAfter = hwndTopInsert;
    }

    *pfSuccess = TRUE;
    return psmwp;
}

BOOL IsBehind(HWND hwnd, HWND hwndReference)
{
    // Starting at hwnd, move down until we reach the end of the window
    // list, or until we reach hwndReference.  If we encounter hwndReference,
    // then hwnd is above hwndReference, so return FALSE.  If we get to the
    // end of the window list, hwnd is behind, so return TRUE.
    //
    if (hwndReference == (HWND)HWND_TOP)
        return TRUE;

    if (hwndReference == (HWND)HWND_BOTTOM)
        return FALSE;

    for ( ; hwnd != NULL; hwnd = hwnd->hwndNext)
    {
        if (hwnd == hwndReference)
            return FALSE;
    }
    return TRUE;
}

// Add hwnd to the SMWP.  hwndChange is the "real" hwnd being repositioned
// and hwndInsertAfter is the place where it's being inserted.
//
// hwndTopInsert is the window handle where the top of the owner tree should be
// inserted.  The special value of (HWND)-2 is used to indicate recursion, in
// which case newly added SWPs are added to the previous element.
//
PSMWP AddSelfAndOwnees(BOOL FAR* pfSuccess, PSMWP psmwp, HWND hwnd, HWND hwndChange, HWND hwndInsertAfter, int iTop)
{
    HWND hwndChgOwnee;
    HWND hwndT;
    BOOL fChgOwneeInserted;
    BOOL fSuccess;
    CVR* pcvr;

    // The general idea here is to first add our ownees, then add ourself.
    // When we add our ownees though, we add them as appropriate based
    // on the hwndInsertAfter parameter.
    //
    // Find out if any of our ownees are on a direct path between hwndChange
    // and the root of the owner tree.  If one is, then its Z order relative
    // to its owner-siblings will be changing.  If none are, then
    // we want to add our ownees to the list in their current order.
    //
    hwndChgOwnee = hwndChange;
    while (hwndChgOwnee != NULL)
    {
        hwndT = GetRealOwner(hwndChgOwnee);
        if (hwnd == hwndT)
            break;
        hwndChgOwnee = hwndT;
    }

    // Now enumerate all other ownees, and insert them in their
    // current order.
    //
    fChgOwneeInserted = FALSE;
    hwndT = NULL;
    while ((hwndT = NextOwnedWindow(hwndT, hwnd, hwnd->hwndParent)) != NULL)
    {
        // If these siblings are to be reordered, compare the sibling's
        // current Z order with hwndInsertAfter.
        //
        if (hwndChgOwnee == NULL)
        {
            // No Z change for our ownees: just add them in their current order
            //
            psmwp = AddSelfAndOwnees(&fSuccess, psmwp, hwndT, NULL, NULL, iTop);
        }
        else
        {
            // If we haven't already inserted the ChgOwnee, and the
            // enumerated owner-sibling is behind hwndInsertAfter, then
            // add ChgOwnee.
            //
            if (!fChgOwneeInserted && IsBehind(hwndT, hwndInsertAfter))
            {
                psmwp = AddSelfAndOwnees(&fSuccess, psmwp, hwndChgOwnee, hwndChange, hwndInsertAfter, iTop);
                fChgOwneeInserted = TRUE;
            }
            if (hwndT != hwndChgOwnee)
            {
                // Not the change ownee: add it in its current order.
                //
                psmwp = AddSelfAndOwnees(&fSuccess, psmwp, hwndT, NULL, NULL, iTop);
            }
        }
    }

    // If we never added the change ownee in the loop, add it now.
    //
    if (hwndChgOwnee != NULL && !fChgOwneeInserted)
        psmwp = AddSelfAndOwnees(&fSuccess, psmwp, hwndChgOwnee, hwndChange, hwndInsertAfter, iTop);

    // Finally, add this window to the list.
    //
    psmwp = DeferWindowPos2(&fSuccess, psmwp, hwnd, NULL,
            0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);

    if (!fSuccess)
    {
        *pfSuccess = FALSE;
        return psmwp;
    }

    // If we aren't inserting the topmost entry,
    // link this entry to the previous one.
    // The topmost entry will get set by our caller.
    //
    if (iTop != psmwp->ccvr - 1)
    {
        pcvr = &psmwp->rgcvr[psmwp->ccvr - 1];
        pcvr->pos.hwndInsertAfter = (pcvr - 1)->pos.hwnd;
    }

    *pfSuccess = TRUE;
    return psmwp;
}

/**************************** Private Function  ***************************\
* IsOwnee(hwndOwnee, hwndOwner)
*
* Returns TRUE if hwndOwnee is owned by hwndOwner
*
* History:
*  04-Mar-88 by NeilK   Created
\***************************************************************************/

BOOL IsOwnee(HWND hwndOwnee, HWND hwndOwner)
{
    HWND hwnd;

    while (hwndOwnee != NULL)
    {
        // See if hwndOwnee is a child of hwndOwner...
        //
        for (hwnd = hwndOwnee; hwnd != NULL; hwnd = hwnd->hwndParent)
        {
            if (hwnd == hwndOwner)
                return TRUE;
        }

#ifdef DISABLE
        // Not needed because of DestroyOwnedWindows()
        //
        // Validate the owner field before using it.
        //
        if (hwnd->hwndOwner && !IsWindow(hwndOwnee->hwndOwner))
            hwndOwnee->hwndOwner = NULL;
#endif
        // If the window doesn't own itself, then set the owner
        // to itself.
        //
        hwndOwnee = (hwndOwnee->hwndOwner != hwndOwnee ?
                hwndOwnee->hwndOwner : NULL);
    }
    return FALSE;
}

/**************************** Private Function ***************************\
* HWND GetRealOwner(hwnd)
*
* Returns the owner of hwnd, normalized so that it shares the same parent
* of hwnd.
*
* History:
\***************************************************************************/

HWND GetRealOwner(HWND hwnd)
{
    HWND hwndParent;

    hwndParent = hwnd->hwndParent;

    // Validate the owner field before using it.
    //
    if (hwnd->hwndOwner && !IsWindow(hwnd->hwndOwner))
        hwnd->hwndOwner = NULL;

    // A frame window owned by itself is "unowned"
    //
    if (hwnd != hwnd->hwndOwner && (hwnd = hwnd->hwndOwner) != NULL)
    {

        // The NULL test is in case the owner is higher than the
        // passed in window (e.g. your owner IS your parent)
        //
        while (hwnd != NULL && hwnd->hwndParent != hwndParent)
            hwnd = hwnd->hwndParent;
    }
    return(hwnd);
}

// Starting at hwnd (or hwndParent->hwndChild if hwnd == NULL), find
// next window owned by hwndOwner
//
HWND NextOwnedWindow(HWND hwnd, HWND hwndOwner, HWND hwndParent)
{
    if (hwnd == NULL)
    {
        hwnd = hwndParent->hwndChild;
        goto loop;
    }
    while ((hwnd = hwnd->hwndNext) != NULL)
    {
loop:
        // If owner of hwnd is hwndOwner, break out of here...
        //
        if (hwndOwner == GetRealOwner(hwnd))
            break;
    }
    return(hwnd);
}
