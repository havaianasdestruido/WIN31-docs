#include "user.h"

// SPB *FindSpb(hwnd)
// HWND hwnd;
//
// Returns a pointer to the SPB structure associated with the specified window
// or NULL if there is no associated structure.
//
//
SPB* FAR FindSpb(register HWND hwnd)
{
    register SPB *pspb;

    // Walk through the list of save popup bits looking for a lMatch on window
    // handle.
    //
    for (pspb = pspbFirst; pspb != NULL; pspb = pspb->pspbNext)
    {
	if (pspb->hwnd == hwnd && !(pspb->flags & SPB_LOCKUPDATE))
            break;
    }
    return(pspb);
}

// void SpbCheck()
//
// Modifies all of the save popup bits structures to reflect changes on the
// screen. This function walks through all of the DC's, and if the DC is
// dirty, then the dirty area is removed from the associated save popup bits
// structure.
//
void FAR SpbCheck(void)
{
    DCE* pdce;

    void SpbCheckDce(DCE*);

    if (pspbFirst != NULL)
    {
	// Walk through all of the DC's, accumulating dirty areas.
	//
	for (pdce = pdceFirst; pdce != NULL; pdce = pdce->pdceNext)
	{
	    // Only check valid cache entries...
	    //
	    if (!(pdce->flags & DCX_INVALID))
		SpbCheckDce(pdce);
        }
    }
}

// void SpbCheckDce(pdce)
//
// This function retrieves the dirty area of a DC and removes the area from
// the list of SPB structures. The DC is then marked as clean.
//
void SpbCheckDce(DCE* pdce)
{
    RECT rc;

#ifdef DISABLE
    // The bounds of memory entries are used for blitting from the
    // offscreen bitmap.  SPB invalidation is handled when the dirty
    // area is blitted to the screen: skip memory entries here.
    //
    if (pdce->flags & DCX_MEMORY)
	return;
#endif

    // Query the dirty bounds rectangle.  Doing this
    // clears the bounds as well.
    //
    if (GetBoundsRect(pdce->hdc, &rc, DCB_WINDOWMGR | DCB_RESET) & DCB_DIRTY)
    {
	// Intersect the returned rectangle with the window rectangle
	// in case the guy was drawing outside his window
	//
	if (IntersectRect(&rc, &rc, &pdce->hwndOrg->rcWindow))
	    SpbCheckRect(pdce->hwndOrg, &rc, pdce->flags);
    }
}

// void SpbCheckRect(hwnd, lprc, flags)
//
// This function removes the passed rectangle from the SPB structures of any
// windows lying above hwnd. It tries to only remove this rectangle if this
// rectangle directly affects the SPB.
//
void FAR SpbCheckRect(HWND hwnd, LPRECT lprc, DWORD flags)
{
    register SPB *pspb;
    register SPB *pspbNext;

    // If this window isn't visible, we're done.
    //
    if (!IsVisible(hwnd, !(flags & DCX_WINDOW)))
	return;

    for (pspb = pspbFirst; pspb != NULL; pspb = pspbNext)
    {
	// Get the pointer to the next save popup bits structure now
	// in case SpbCheckRect2() frees the current one.
	//
	pspbNext = pspb->pspbNext;

        if (!SpbCheckRect2(pspb, hwnd, lprc, flags))
	    break;
    }
}

BOOL FAR SpbCheckRect2(register SPB* pspb, register HWND hwnd, LPRECT lprc, DWORD flags)
{
    // Make a local copy so we don't modify the passed RECT
    //
    RECT rcTouch = *lprc;

    // See if lprc touches any saved bits, taking into account what
    // window the drawing is occuring in.
    //
    if (FBitsTouch(hwnd, &rcTouch, pspb, flags))
    {
	// If no SPB region exists, make one for the whole thing
	//
	if (pspb->hrgn == NULL)
	{
	    if (pspb->hrgn = CreateRectRgnIndirect(&pspb->rc))
                SetObjectOwner(pspb->hrgn, hInstanceWin);
            else
                goto NoMem;
        }

	// Subtract the rectangle that is invalid from the SPB region
	//
	SetRectRgn(hrgnSCR, rcTouch.left, rcTouch.top, rcTouch.right, rcTouch.bottom);
	switch (SubtractRgn(pspb->hrgn, pspb->hrgn, hrgnSCR))
	{
	case ERROR:
	case NULLREGION:
NoMem:
            FreeSpb(pspb);
            return(FALSE);
            break;
        default:
            break;
        }
    }
    return(TRUE);
}

// void SpbCheckHwnd(hwnd)
// HWND hwnd;
//
// This routine checks to see if the window rectangle of HWND affects any SPBs.
// It is called if hwnd or its children are being hidden or shown without
// going through WinSetWindowPos().
//
// Any SPBs for children of hwnd are destroyed.
//
// It must be called while hwnd is still visible.
//
void FAR SpbCheckHwnd(HWND hwnd)
{
    register SPB *pspb;
    register HWND hwndSpb;
    SPB* pspbNext;

    // First blow away any SPBs owned by this window or its children.
    //
    for (pspb = pspbFirst; pspb != NULL; pspb = pspbNext)
    {
	// Get pspbNext now in case we free the SPB
	//
        pspbNext = pspb->pspbNext;

	// If pspb->hwnd is == hwnd or a child of hwnd, then free the SPB
	//
	for (hwndSpb = pspb->hwnd; hwndSpb != NULL; hwndSpb = hwndSpb->hwndParent)
	{
	    if (hwnd == hwndSpb)
	    {
                FreeSpb(pspb);
            }
        }
    }

    // Then see if any other SPBs are affected...
    //
    if (pspbFirst != NULL)
	SpbCheckRect(hwnd, &hwnd->rcWindow, 0);
}

// BOOL FBitsTouch()
//
// This routine checkes to see if the rectangle *lprcDirty in hwndDirty
// invalidates any bits in the SPB structure at *pspb.
//
// hwndDirty "touches" hwndSpb if:
//   1. hwndDirty is visible AND:
//   2. hwndDirty == or descendent of hwndSpb, and hwndSpb is a LOCKUPDATE spb.
//   3. hwndDirty is hwndSpb's parent.  (e.g., drawing in the
//	desktop window, behind a dialog box).
//   4. hwndSpb is above the parent of hwndDirty that is a sibling of hwndSpb
//	(read that through a few times and it will make sense).
//
BOOL FBitsTouch(
	HWND hwndDirty,
	LPRECT lprcDirty,
	SPB* pspb,
	DWORD flags)
{
    HWND hwndSpb;
    HWND hwndDirtySave;

    // If hwndDirty or its parents are invisible,
    // then it can't invalidate any SPBs
    //
    if (!IsVisible(hwndDirty, !(flags & DCX_WINDOW)))
	return FALSE;

    hwndSpb = pspb->hwnd;

    if (pspb->flags & SPB_LOCKUPDATE)
    {
	// If the guy is drawing through a locked window via DCX_LOCKWINDOWUPDATE
	// and the spb is a LOCKUPDATE SPB, then don't do any invalidation of the
	// SPB.  Basically we're trying to avoid having the tracking rectangle
	// invalidate the SPB since it's drawn via a WinGetClipPS() ps.
	//
	if (flags & DCX_LOCKWINDOWUPDATE)
            return(FALSE);
    }

    // If hwndDirty is hwndSpb's immediate parent (e.g., drawing in the desktop window
    // behind a dialog box), then we may touch: do the intersection.
    //
    if (hwndDirty == hwndSpb->hwndParent)
        goto ProbablyTouch;

    // We know that hwndDirty != hwndSpb or hwndSpb->hwndParent.
    // Now find the parent of hwndDirty that is a sibling of hwndSpb.
    //
    hwndDirtySave = hwndDirty;

    while (hwndSpb->hwndParent != hwndDirty->hwndParent)
    {
	hwndDirty = hwndDirty->hwndParent;

	// If we get to the top of the tree, it's because:
	//  1. hwndSpb == hwndDesktop
	//  2. hwndDirty is a parent of hwndSpb
	//  3. hwndDirty == hwndDesktop
	//  4. hwndDirty is a child of some other desktop
	//
	// In all these cases, hwndDirty can't touch hwndSpb.
	//
	if (hwndDirty == NULL)
            return(FALSE);
    }

    // If hwndSpb is the same as hwndDirty, then it will invalidate
    // only if the SPB is LOCKUPDATE.
    //
    // Non-LOCKUPDATE SPB's can't be invalidated by their
    // own windows, but LOCKUPDATE SPB's can.
    //
    if (hwndDirty == hwndSpb)
    {
	if (pspb->flags & SPB_LOCKUPDATE)
	{
	    // If hwndSpb itself was drawn in, then we can't
	    // try subtracting children.
	    //
	    if (hwndDirtySave == hwndSpb)
                goto ProbablyTouch;

	    // We want to calculate the immediate child of hwndSpb
	    // on the path from hwndDirty to hwndSpb, so we can
	    // subtract off the rectangles of the children of hwndSpb
	    // in case there are intervening windows.
	    //
	    while (hwndSpb != hwndDirtySave->hwndParent)
		hwndDirtySave = hwndDirtySave->hwndParent;

	    // The SubtractIntervening loop subtracts the
	    // window rects starting from hwndSpb and ending
	    // at the window before hwndDirty, so set up
	    // our variables appropriately.
	    //
	    hwndDirty = hwndDirtySave;
	    hwndSpb = hwndSpb->hwndChild;

            goto SubtractIntervening;
        }

        return(FALSE);
    }

    // Now compare the Z order of hwndDirty and hwndSpb.
    // If hwndDirty is above hwndSpb, then the SPB can't be touched.
    //
    hwndDirtySave = hwndDirty;

    // Compare the Z order by searching starting at hwndDirty,
    // moving DOWN the Z order list.  If we encounter hwndSpb,
    // then hwndDirty is ABOVE or EQUAL to hwndSpb.
    //
    for ( ; hwndDirty != NULL; hwndDirty = hwndDirty->hwndNext)
    {
	if (hwndDirty == hwndSpb)
	{
            return(FALSE);
        }
    }
    hwndDirty = hwndDirtySave;

    // We don't want to subtract the SPB window itself
    //
    hwndSpb = hwndSpb->hwndNext;

SubtractIntervening:

    // hwndDirty is below hwndSpb.  If there are any intervening
    // windows, subtract their window rects from lprcDirty to see if hwndDirty
    // is obscured.
    //
    while (hwndSpb && hwndSpb != hwndDirty)
    {
	if (TestWF(hwndSpb, WFVISIBLE))
	{
            if (!SubtractRect(lprcDirty, lprcDirty, &hwndSpb->rcWindow))
                return(FALSE);
        }
	hwndSpb = hwndSpb->hwndNext;
    }

ProbablyTouch:
    // If the rectangles don't intersect, there is no invalidation.
    // (we make this test relatively late because it's expensive compared
    // to the tests above).
    //
    if (!IntersectRect(lprcDirty, lprcDirty, &pspb->rc))
    {
        return(FALSE);
    }

    // *lprcDirty now has the area of bits not obscured by intervening windows.
    //
    return(TRUE);
}

// void FreeSpb(pspb)
// SPB *pspb;
//
// This function deletes the bitmap and region assocaited with a save popup
// bits structure and then unlinks and destroys the spb structure itself.
//
void FAR FreeSpb(register SPB* pspb)
{
    register SPB **ppspb;

    if (pspb == NULL)
        return;

    // Delete the bitmap. If saved in screen memory, make special call.
    //
    if (pspb->flags & SPB_SAVESCREENBITS)
    {
	(*lpSaveBitmap)((LPRECT)NULL, ONBOARD_CLEAR);
    }
    else if (pspb->hbm != NULL)
    {
	DeleteObject(pspb->hbm);
    }

    // Destroy the region.
    //
    if (pspb->hrgn != NULL)
	DeleteObject((HANDLE)pspb->hrgn);

    // Forget that there is an attached SPB.
    //
    if (pspb->hwnd != NULL)
	ClrWF(pspb->hwnd, WFHASSPB);

    // unlink the spb.
    //
    ppspb = &pspbFirst;
    while (*ppspb != pspb)
    {
        ppspb = &(*ppspb)->pspbNext;
    }
    *ppspb = pspb->pspbNext;

    // Free the save popup bits structure.
    //
    LocalFree((HANDLE)pspb);
}
