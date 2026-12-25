#include "user.h"

// void CreateSpb()
//
// This function, called after the window is created but before it is visible,
// saves the contents of the screen where the window will be drawn in a SPB
// structure, and links the structure into a linked list of SPB structures.
// popup bits. This routine is called from WinSetMultWindowPos().
//
void FAR CreateSpb(register HWND hwnd, WORD flags, HDC hdcScreen)
{
    int cx, cy, dx;

    // We don't want to allocate any memory if fMessageBox.
    //
    if (fMessageBox)
	return;

    // Non-LOCKWINDOWUPDATE SPBs can only be created for top-level windows.
    //
    // This is because of the way that the display driver RestoreBits function
    // works.  It can put bits down in places that aren't even part of the
    // window's visrgn, and these bits need to be invalidated.  The
    // SetWindowPos() code to handle this case only knows how to invalidate
    // one of windows (i.e., the window's immediate parent), but all levels
    // need to get invalidated.  See also the comments in wmswp.c, near the
    // call to RestoreSpb().
    //
    // For example: the Q&E app brings up a copyright dialog that is a child
    // of its main window.  While this is up, the user alt-f alt-l to execute
    // the file login command, which brings up another dialog that is a child
    // of the desktop.  When the copyright dialog goes away, the display driver
    // restores bits on top of the second dialog.  The SWP code knows to
    // invalidate the bogus stuff in the main window, but not in the desktop.
    //
    // LOCKUPDATE SPBs are fine, because they don't call RestoreBits.
    //
    if (!(flags & SPB_LOCKUPDATE) && hwnd->hwndParent && hwnd->hwndParent != hwndDesktop)
        return;

    // We go and check all the existing DCs at this point, to handle the
    // case where we're saving an image of a window that has a "dirty"
    // DC, which would eventually invalidate our saved image (but which
    // is really okay).
    //
    if (pspbFirst != NULL)
    {
        SpbCheck();
    }
    else
    {
	register DCE* pdce;

	// Reset the dirty areas of all of the DC's
	//
	for (pdce = pdceFirst; pdce != NULL; pdce = pdce->pdceNext)
	{
#ifdef DISABLE
	    // Don't diddle buffer DCs...
	    //
	    if (!(pdce->flags & DCX_MEMORY))
#endif
		SetBoundsRect(pdce->hdc, NULL, DCB_SET | DCB_WINDOWMGR);
	}
    }

    // Create the save popup bits structure
    {
        register SPB *pspb;

	// Allocate the SPB structure
	//
	if ((pspb = (SPB *)UserLocalAlloc(ST_SPB, LPTR, sizeof(SPB))) != NULL)
	{
	    pspb->rc = hwnd->rcWindow;

	    if (fEdsunChipSet)
	    {
		pspb->rc.left -= 2;
		pspb->rc.right += 2;
	    }

	    // Clip to the screen.  If result is empty, then nothing to do:
	    // free SPB and return.
	    //
	    if (!IntersectRect(&pspb->rc, &pspb->rc, &rcScreen))
		goto BMError2;

// REVIEW: Should probably have sys values for both x and y alignment.
// REVIEW: Should also be used by frame window byte alignment code.

	    // The following delta byte-aligns the screen bitmap
	    //
	    dx = pspb->rc.left & 0x0007;

	    cx = pspb->rc.right - pspb->rc.left;
	    cy = pspb->rc.bottom - pspb->rc.top;

	    pspb->hrgn	= NULL;
	    pspb->hbm	= NULL;
	    pspb->hwnd	= hwnd;
	    pspb->flags = flags;

	    if ((flags & SPB_LOCKUPDATE) == 0)
	    {
		// This rectangle is smashed by *lpSaveBitmap!
		//
		RECT rc = pspb->rc;

		if (fOnBoardBitmap && (*lpSaveBitmap)((LPRECT)&rc, ONBOARD_SAVE))
		{
		    // Remember that we copied this bitmap into on board memory.
		    //
		    pspb->flags |= SPB_SAVESCREENBITS;
		}
		else
		{
		    // NOTE: we don't care about setting up a visrgn in
		    // hdcScreen, because BitBlt ignores it on reads.
		    //
		    if ((pspb->hbm = CreateUserDiscardableBitmap(hdcScreen,
			    cx + dx, cy)) != NULL)
		    {
			HBITMAP hbmSave;

			hbmSave = (HBITMAP)SelectObject(hdcBits, pspb->hbm);

			if (!hbmSave)
			    goto BMError;

                        SetObjectOwner(pspb->hbm, hInstanceWin);

			// get the bits using the default palette
			//
			RealizePalette(hdcBits);

			// Copy the contents of the screen to the bitmap in the save
			// popup bits structure.
			//
			BitBlt(hdcBits, dx, 0, cx, cy,
				hdcScreen, pspb->rc.left, pspb->rc.top,
				SRCCOPY);

			SelectObject(hdcBits, (HANDLE)hbmSave);
		    }
		    else
		    {
BMError:
			// Error creating the bitmap: clean up and return.
			//
			if (pspb->hbm)
			    DeleteObject(pspb->hbm);
BMError2:
			LocalFree((HANDLE)pspb);
			pspb = NULL;
                    }

		    // If we got an error, return now.
		    //

		    if (pspb == NULL)
			return;

                }

		// Mark that the window has an SPB
		SetWF(hwnd, WFHASSPB);

		// non-LOCKUPDATE SPBs are not invalidated by
		// drawing in pspb->hwnd, so start the SPB validation
		// loop below at the sibling immediately below us.
		//
		hwnd = hwnd->hwndNext;
            }

	    // Link the new save popup bits structure into the list
            pspb->pspbNext = pspbFirst;
            pspbFirst = pspb;

	    // Here we deal with any update regions that may be
	    // pending in windows underneath the SPB.
	    //
	    // For all windows that might affect this SPB:
	    //	  - Subtract the SPB rect from the update region
	    //	  - Subtract the window from the SPB
	    //
	    // Note that we use pspb->hwnd here, in case it has
	    // no siblings.
	    //
	    if (pspb->hwnd->hwndParent == NULL ||
		    SpbValidate(pspb, pspb->hwnd->hwndParent, FALSE))
	    {
		for ( ; hwnd != NULL; hwnd = hwnd->hwndNext)
		{
		    if (!SpbValidate(pspb, hwnd, TRUE))
			break;
		}
	    }
        }
    }
}

// Validate the SPB rectangle from a window's update region, after
// subtracting the window's update region from the SPB.
//
// Returns FALSE if the SPB vanished.
//
BOOL SpbValidate(register SPB* pspb, register HWND hwnd, BOOL fChildren)
{
    RECT rc;

    // If the window has an update region...
    //
    if (hwnd->hrgnUpdate != NULL)
    {
	// Invalidate its update region rectangle from the SPB
	//
	if (hwnd->hrgnUpdate > (HRGN)1)
	    GetRgnBox(hwnd->hrgnUpdate, &rc);
	else
	    rc = hwnd->rcWindow;

	// Intersect the update region bounds with the parent client rects,
	// to make sure we don't invalidate more than we need to.
	//
	if (IntersectWithParents(hwnd, &rc))
	{
	    // Validate the SPB rectangle from this window.
	    //
	    SetRectRgn(hrgnSPB2, pspb->rc.left, pspb->rc.top,
		    pspb->rc.right, pspb->rc.bottom);
	    InternalInvalidate(hwnd, hrgnSPB2, RDW_VALIDATE | RDW_NOCHILDREN);

	    // If the SPB vanished, return FALSE.
	    //
	    if (!SpbCheckRect2(pspb, hwnd, &rc, DCX_WINDOW))
		return FALSE;
	}
    }

    if (fChildren)
    {
	for (hwnd = hwnd->hwndChild; hwnd != NULL; hwnd = hwnd->hwndNext)
	{
	    if (!SpbValidate(pspb, hwnd, TRUE))
		return FALSE;
        }
    }
    return TRUE;
}

// BOOL fInvalidate = RestoreSpb()
//
// Restores the bits associated with hwnd's SPB onto the screen, clipped
// to hrgnUncovered if possible.
//
// Upon return, hrgnUncovered is modified to contain the part of hrgnUncovered
// that must be invalidated by the caller.  FALSE is returned if the area
// to be invalidated is empty.
//
// NOTE: Because the device driver SaveBitmap() function can not clip, this
// function may write bits into an area of the screen larger than the passed-in
// hrgnUncovered.  In this case, the returned invalid region may be larger
// than the passed-in hrgnUncovered.
//
BOOL FAR RestoreSpb(register HWND hwnd, HRGN hrgnUncovered, HDC FAR* phdcScreen)
{
    register SPB *pspb;
    BOOL fInvalidate;
    HRGN hrgnRestorable;

    // Note that we DON'T call SpbCheck() here --
    // SpbCheck() is called by WinSetWindowPos().
    //
    pspb = FindSpb(hwnd);

    // Assume all of hrgnUncovered was restored, and there's nothing
    // for our caller to invalidate.
    //
    fInvalidate = FALSE;
    hrgnRestorable = hrgnUncovered;

    // First determine whether or not there is any area at all to restore.
    // If hrgnUncovered & pspb->hrgn is empty, then all of hrgnUncovered
    // needs to be invalidated, and there's nothing to restore.
    //
    if (pspb->hrgn != NULL)
    {
	// At least some of hrgnUncovered needs to be invalidated.
	//
	fInvalidate = TRUE;

	// Calculate the true area of bits to be restored.  If it becomes
	// empty, then just free the SPB without changing hrgnUncovered,
	// which is the area that must be invalidated.
	//
	hrgnRestorable = hrgnSPB1;
	switch (IntersectRgn(hrgnRestorable, hrgnUncovered, pspb->hrgn))
	{
	case ERROR:
	    goto Error;

	case NULLREGION:
Error:
            FreeSpb(pspb);
	    return TRUE;
            break;
        default:
            break;
        }
    }

    // Some part of hrgnUncovered can be restored from the SPB.
    //
    // Force-realize the default palette to get an identity
    // translate table happening for the blt.
    //
    RealizePalette(hdcBits);

    if (pspb->flags & SPB_SAVESCREENBITS)
    {
	RECT rc = pspb->rc;

	// Since the restore frees the onboard memory, clear this
	// bit so FreeSpb() won't try to free it again (regardless of
	// whether we get an error or not)
	//
	pspb->flags &= ~SPB_SAVESCREENBITS;
	if (!(*lpSaveBitmap)((LPRECT)&rc, ONBOARD_RESTORE))
	    goto Error;

	// The ONBOARD_RESTORE call will always restore the entire SPB
	// rectangle, part of which may fall outside of hrgnUncovered.
	// The area that must be invalidated by our caller is simply
	// the SPB rectangle minus the area of restorable bits.
	//
	// If this region is not empty, then the SPB was not completely
	// restored, so we must return FALSE.
	//
	SetRectRgn(hrgnSPB2, pspb->rc.left, pspb->rc.top, pspb->rc.right, pspb->rc.bottom);
	if (SubtractRgn(hrgnUncovered, hrgnSPB2, hrgnRestorable) != NULLREGION)
	    fInvalidate = TRUE;
    }
    else
    {
	HDC hdcScreen;
	HBITMAP hbmSave;

	// In the unlikely event we need a screen DC and one wasn't passed in,
	// get it now.	If we get one, we return the handle in *phdcScreen
	// so that our caller can release it later.
	//
	hdcScreen = *phdcScreen;
	if (!hdcScreen)
	    *phdcScreen = hdcScreen = GetScreenDC();

	hbmSave = (HBITMAP)SelectObject(hdcBits, (HANDLE)pspb->hbm);

	if (hbmSave == NULL)
	    goto Error;

	// Be sure to clip to the area of restorable bits.
	//
	SelectVisRgn(hdcScreen, hrgnRestorable);

	BitBlt(hdcScreen,
	       pspb->rc.left, pspb->rc.top,
	       pspb->rc.right - pspb->rc.left,
	       pspb->rc.bottom - pspb->rc.top,
	       hdcBits,
	       pspb->rc.left & 0x0007,
	       0,
	       SRCCOPY);

	// Restore hdcScreen's visrgn to a wide-open visrgn.
	//
	SelectVisRgn(hdcScreen, hrgnScreen);

	SelectObject(hdcBits, (HANDLE)hbmSave);

	// Now compute the area to be invalidated for return.
	// This is simply the original hrgnUncoverd - hrgnRestorable
	//
	SubtractRgn(hrgnUncovered, hrgnUncovered, hrgnRestorable);
    }

    // Free this save popup bits structure.
    //
    FreeSpb(pspb);

    return fInvalidate;
}

// BOOL LockWindowUpdate(hwndLockUpdate)
// HWND hwndLockUpdate;
//
// Locks hwndLockUpdate and it's children from updating.  If hwndLockUpdate
// is NULL, then all windows will be unlocked.	When unlocked, the portions
// of the screen that would have been written to are invalidated so they get
// repainted. TRUE is returned if the routine is successful.
//
// If called when another app has something locked, then this function fails.
//
BOOL API ILockWindowUpdate(HWND hwndLock)
{
    SPB *pspb;
    BOOL fInval;
    BOOL fSuccess;
    HRGN hrgn;

    // If the screen is already locked, and it's being locked
    // by some other app, then fail.
    //
    if (hqLockUpdate && hqLockUpdate != HqCurrent())
	return FALSE;

    fSuccess = FALSE;

    // This work must be done inside a display driver critical section
    //
    if (lpDisplayCriticalSection)
        (*lpDisplayCriticalSection)(TRUE);

    if (hwndLock != NULL)
    {
	// If locking and already locked, error.
	//
	if (hqLockUpdate != NULL)
            goto Error;

	// We're about to make hwndLock and its siblings invisible:
	// go invalidate any other affected SPBs.
	//
	SpbCheckHwnd(hwndLock);

	CreateSpb(hwndLock, SPB_LOCKUPDATE, NULL);

	hwndLockUpdate = hwndLock;
	hqLockUpdate  = HqCurrent();

	InvalidateDCCache(hwndLock, IDC_DEFAULT);

	fSuccess = TRUE;
    }
    else
    {
	if (hqLockUpdate == NULL)
            goto Error;

        SpbCheck();

	// Save this in a local before we set it to NULL
	//
	hwndLock = hwndLockUpdate;

	hqLockUpdate  = NULL;
	hwndLockUpdate = NULL;

	InvalidateDCCache(hwndLock, IDC_DEFAULT);

#ifdef DISABLE
	// Wake up any threads waiting LockWindowUpdate().
	//
	FSRSemLeave(&fsrsLockUpdate);
#endif

	// Assume SPB doesn't exist, or couldn't be created, and that we
	// must invalidate the entire window.
	//
        fInval = TRUE;
        hrgn = (HRGN)1;

	// Find the LOCKUPDATE spb in the list, and if present calculate
	// the area that has been invalidated, if any.
	//
	for (pspb = pspbFirst; pspb != NULL; pspb = pspb->pspbNext)
	{
	    if (pspb->flags & SPB_LOCKUPDATE)
	    {
		if (pspb->hrgn == NULL)
		{
		    // If no invalid area, then no invalidation needed.
		    //
                    fInval = FALSE;
		}
		else
		{
		    // Subtract SPB valid region from SPB rectangle, to
		    // yield invalid region.
		    //
		    hrgn = hrgnSPB1;
		    SetRectRgn(hrgn, pspb->rc.left, pspb->rc.top,
			    pspb->rc.right, pspb->rc.bottom);

		    // If spb rect minus the spb valid rgn is empty,
		    // then there is nothing to invalidate.
		    //
                    fInval = TRUE;
		    switch (SubtractRgn(hrgn, hrgn, pspb->hrgn))
		    {
		    case NULLREGION:
                        fInval = FALSE;
                        break;
		    case ERROR:
                    default:
                        break;
                    }
                }

                FreeSpb(pspb);

		// Exit this loop (there can be only one LOCKUPDATE spb)
		//
                break;
            }
        }

	if (fInval)
	    InternalInvalidate(hwndDesktop, hrgn, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);

	// Invalidate any other SPBs affected by the fact that this window
	// and its children are being made visible.
	//
	SpbCheckHwnd(hwndLock);

	fSuccess = TRUE;
    }

Error:
    if (lpDisplayCriticalSection)
        (*lpDisplayCriticalSection)(FALSE);

    // Return TRUE for success.
    //
    return(fSuccess);
}
