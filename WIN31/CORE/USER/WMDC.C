#include "user.h"

#ifdef DEBUG

BOOL fDisableCache = FALSE;	    // TRUE to disable DC cache.

#endif

WORD CALLBACK DCHook(HDC hdc, WORD code, DWORD data, DWORD lParam);

// Internal functions

void InvalidateDce(DCE* pdce);
void ResetOrg(DCE* pdce);
void SelectFixedFont(DCE* pdce);

#ifdef DISABLE

#define IsBuffered(hwnd)    \
    (hwndBuffer && IsDescendant(hwndBuffer, hwnd))

#ifdef LATER

// Create a phantom SPB for use in keeping track of the area of the bitmap
// drawn into, for use by FlushSpb() and all.
//

// Need to do an EndDrawBuffer()/BeginDrawBuffer() on visrgn change.  Try not to do
// this too late: need old visrgn to be valid for blt.	think this through.
// As an optimization in Begin, return a normal screen DC if window is invisible.
//

// Create a couple of memory cache DCs during initialization.
//

#endif	// LATER

void SelectBufferBitmap(DCE* pdce, BOOL fNewDC)
{
    if (pdceBuffer == pdce)
	return;

    if (pdceBuffer)
    {
	RECT rc;

	if (GetBoundsRect(pdceBuffer->hdc, &rc, DCB_WINDOWMGR | DCB_RESET) & DCB_DIRTY)
	    UnionRect(&rcBuffer, &rcBuffer, &rc);

	SelectBitmap(pdceBuffer->hdc, NULL);
	SetHookFlags(pdceBuffer->hdc, DCHF_INVALIDATEVISRGN);
    }

    pdceBuffer = pdce;

    // Try to select the bitmap: if it fails, throw it away.
    //
    if (pdceBuffer)
    {
	if (hbmBuffer && !(fNewDC ? SelectObject(pdce->hdc, hbmBuffer)
		: SelectBitmap(pdce->hdc, hbmBuffer)))
	{
	    DeleteObject(hbmBuffer);
	    hbmBuffer = NULL;
	}

	// If no bitmap exists, create one and select it.
	//
	if (!hbmBuffer)
	{
	    //hbmBuffer = CreateUserDiscardableBitmap(hdcScreen, cxBuffer, cyBuffer);
	    hbmBuffer = CreateCompatibleBitmap(hdcScreen, cxBuffer, cyBuffer);

	    Assert(hbmBuffer);

	    if (!(fNewDC ? SelectObject(pdce->hdc, hbmBuffer)
		    : SelectBitmap(pdce->hdc, hbmBuffer)))
		Assert(FALSE);

            SetObjectOwner(hbmBuffer, hInstanceWin);
	}
    }
}

BOOL API IBeginDrawBuffer(HWND hwnd)
{
    int dxBufferNew;
    int cxBufferNew;
    int cyBufferNew;

    if (!ValidateWindow(hwnd))
	return FALSE;

    // Only one active buffer at a time.
    //
    if (hwndBuffer)
	return FALSE;

    hwndBuffer = hwnd;
    fBufferFlushed = FALSE;

    // Compute delta to ensure that bitmap buffer is
    // byte aligned relative to its destination on the screen.
    //
    dxBufferNew = (hwnd->rcWindow.left & 0x0007);
    cxBufferNew = hwnd->rcWindow.right - hwnd->rcWindow.left + dxBuffer;
    cyBufferNew = hwnd->rcWindow.bottom - hwnd->rcWindow.top;

    // If the existing buffer is not the right size, delete it to force recreation
    //
    if (hbmBuffer)
    {
	if (dxBufferNew != dxBuffer || cxBufferNew != cxBuffer || cyBufferNew != cyBuffer)
	{
	    DeleteObject(hbmBuffer);
	    hbmBuffer = NULL;
	}
    }

    dxBuffer = dxBufferNew;
    cxBuffer = cxBufferNew;
    cyBuffer = cyBufferNew;

    // Compute visrgn offsets
    //
    dxBufferVisRgn = -hwnd->rcWindow.left + dxBuffer;
    dyBufferVisRgn = -hwnd->rcWindow.top;

    // Invalidate DCs just in case there is something lying around
    // in the cache for this window or its children.
    //
    InvalidateDCCache(hwnd, 0);

    // Reset buffer accumulation rectangle to wide-open
    // so that UnionRect() will accumulate it.
    //
    rcBuffer.left = rcBuffer.top = 32767;
    rcBuffer.right = rcBuffer.bottom = -32768;

    // Initialize the off-screen buffer bitmap, but only if
    // there is some valid area, and it's visible.
    //
    if (hwnd->hrgnUpdate != (HRGN)1 && IsVisible(hwnd, FALSE))
    {
	HDC hdc;

	hdc = GetWindowDC(hwnd);

	BitBlt(hdc,
	    dxBuffer, 0,
	    cxBuffer - dxBuffer, cyBuffer,
	    hdcScreen,
	    hwndBuffer->rcWindow.left, hwndBuffer->rcWindow.top,
	    SRCCOPY);

	InternalReleaseDC(hdc);
    }
    return TRUE;
}

BOOL API IEndDrawBuffer(HWND hwnd)
{
    HWND hwndBufferOld = hwndBuffer;

    if (!hwndBuffer)
	return FALSE;

    Assert(hwnd != hwndBuffer);
    if (hwnd != hwndBuffer)
	return FALSE;

    if (!fBufferFlushed)
	FlushDrawBuffer(hwnd);

    hwndBuffer = NULL;

    // Deselect the bitmap to accumulate any drawing
    //
    SelectBufferBitmap(NULL, FALSE);

    // Invalidate DCs just in case there is something lying around
    // in the cache for this window or its children.
    //
    InvalidateDCCache(hwndBufferOld, 0);

    return TRUE;
}

BOOL API IFlushDrawBuffer(HWND hwnd)
{
    HDC hdc;
    RECT rc;

    if (!IsBuffered(hwnd))
	return FALSE;

    fBufferFlushed = TRUE;

// REVIEW: When do these get flushed?

    if (pdceBuffer &&
	    (GetBoundsRect(pdceBuffer->hdc, &rc,
	    DCB_WINDOWMGR | DCB_RESET) & DCB_DIRTY))
    {
	UnionRect(&rcBuffer, &rcBuffer, &rc);
    }

    // Write the bits...
    //
    if (rcBuffer.right != rcBuffer.left || rcBuffer.bottom != rcBuffer.top)
    {
	RECT rc;

	hdc = GetWindowDC(hwnd);

	// Map the buffer rectangle to screen coordinates and
	// intersect with the window rect.
	//
	rc = hwndBuffer->rcWindow;
	OffsetRect(&rc, dxBufferVisRgn, dyBufferVisRgn);
	IntersectRect(&rcBuffer, &rcBuffer, &rc);

	BitBlt(hdcScreen,
	    rcBuffer.left - dxBufferVisRgn,
	    rcBuffer.top - dyBufferVisRgn,
	    rcBuffer.right - rcBuffer.left,
	    rcBuffer.bottom - rcBuffer.top,
	    hdc,
	    dxBuffer, 0,
	    SRCCOPY);

	InternalReleaseDC(hdc);
    }

    // Reset buffer accumulation rectangle to wide-open
    // so that UnionRect() will accumulate properly.
    //
    rcBuffer.left  = rcBuffer.top    = 32767;
    rcBuffer.right = rcBuffer.bottom = -32768;

    return TRUE;
}

#endif	// DISABLE


//**** CALLBACK functions

HDC API IGetDC(HWND hwnd)
{
    // Special case for NULL: For backward compatibility we wnat
    // to return a window DC for the desktop that does not
    // exclude its children.
    //
    if (hwnd == NULL)
	return IGetDCEx(hwndDesktop, NULL, DCX_WINDOW | DCX_CACHE | DCX_NEEDFONT);

    return IGetDCEx(hwnd, NULL, DCX_NEEDFONT | DCX_USESTYLE);
}

BOOL API IReleaseDC(HWND hwnd, HDC hdc)
{
#ifdef DEBUG
    // We don't use the hwnd parameter in this routine, so there
    // is no reason to validate it in the retail version.
    //
    if (hwnd == NULL)
	hwnd = hwndDesktop;

    // Ensure that the HDC matches the window.
    //
    if (WindowFromCacheDC(hdc) != hwnd)
        DebugErr(DBF_ERROR, "ReleaseDC: hwnd not same as for GetDC");
#endif

    return ReleaseCacheDC(hdc, FALSE);
}

HDC FAR PASCAL GetScreenDC()
{
    return IGetDCEx(hwndDesktop, NULL, DCX_WINDOW | DCX_CACHE);
}

HDC API IGetWindowDC(HWND hwnd)
{
    if (hwnd == NULL)
	hwnd = hwndDesktop;

    return IGetDCEx(hwnd, NULL, DCX_WINDOW | DCX_USESTYLE);
}

HDC API IGetDCEx(HWND hwnd, HRGN hrgnClip, DWORD flags)
{
    HDC hdcMatch;
    HWND hwndClip;
    HWND hwndOrg;
    DCE* pdce;
    DCE** ppdce;
    DWORD flagsMatch;
    DCE** ppdceNotInUse;

    hdcMatch = NULL;
    hwndOrg = hwndClip = hwnd;

    // If necessary, compute GDC flags from window style.
    //
    if (flags & DCX_USESTYLE)
    {
	flags &= ~(DCX_CLIPSIBLINGS | DCX_CLIPCHILDREN | DCX_PARENTCLIP);

	if (!(flags & DCX_WINDOW))
	{
	    if (TestCF(hwndOrg, CFPARENTDC))
		flags |= DCX_PARENTCLIP;

	    if (!(flags & DCX_CACHE))
	    {
		// If the DCX_CACHE flag is present, override OWNDC/CLASSDC.
		// Otherwise, calculate from appropriate style bits.
		//
		flags |= DCX_CACHE;
		if (TestCF(hwndOrg, CFOWNDC))
		{
		    // Look for a non-cache entry that matches hwndOrg...
		    //
		    flags &= ~DCX_CACHE;
		}
		else if (TestCF(hwndOrg, CFCLASSDC))
		{
		    Assert(hwndOrg->pcls->pdce);

		    // Look for a non-cache entry that matches hdc...
		    //
		    hdcMatch = ((DCE*)hwndOrg->pcls->pdce)->hdc;
		    flags &= ~DCX_CACHE;
		}

	    }

	    if (TestWF(hwndOrg, WFCLIPCHILDREN))
		flags |= DCX_CLIPCHILDREN;

	    if (TestWF(hwndOrg, WFCLIPSIBLINGS))
		flags |= DCX_CLIPSIBLINGS;

	    // Minimized windows never exclude their children.
	    //
	    if (TestWF(hwndOrg, WFMINIMIZED))
		flags &= ~DCX_CLIPCHILDREN;
	}
	else
	{
	    if (TestWF(hwndClip, WFCLIPSIBLINGS))
		flags |= DCX_CLIPSIBLINGS;

	    flags |= DCX_CACHE;

	    // Window DCs never exclude children.
	    //
	}
    }

    // Deal with all the Win 3.0-compatible clipping rules:
    //
    // DCX_NOCLIPCHILDREN overrides:
    //	    DCX_PARENTCLIP/CS_OWNDC/CS_CLASSDC
    // DCX_PARENTCLIP overrides:
    //	    DCX_CLIPSIBLINGS/DCX_CLIPCHILDREN/CS_OWNDC/CS_CLASSDC
    //
    if (flags & DCX_NOCLIPCHILDREN)
    {
	flags &= ~(DCX_PARENTCLIP | DCX_CLIPCHILDREN);
	flags |= DCX_CACHE;
    }

    if (flags & DCX_PARENTCLIP)
    {
	// Always get the DC from the cache.
	//
	flags |= DCX_CACHE;

        // We can't use a shared DC if the visibility of the
        // child does not match the parent's, or if a
        // CLIPSIBLINGS or CLIPCHILDREN DC is requested.
	//
        // In 3.1, we pay attention to the CLIPSIBLINGS and CLIPCHILDREN
        // bits of CS_PARENTDC windows, by overriding CS_PARENTDC if
        // either of these flags are requested.
	//
        // BACKWARD COMPATIBILITY HACK
        //
	// If parent is CLIPCHILDREN, get a cache DC, but don't
	// use parent's DC.  Windows PowerPoint depends on this
	// behavior in order to draw the little gray rect between
	// its scroll bars correctly.
	//
        if ((TestWF(hwndOrg, WFWIN31COMPAT) || !TestWF(hwndOrg->hwndParent, WFCLIPCHILDREN)) &&
             !(flags & (DCX_CLIPSIBLINGS | DCX_CLIPCHILDREN)) &&
	     TestWF(hwndOrg->hwndParent, WFVISIBLE) == TestWF(hwndOrg, WFVISIBLE))
	{
	    hwndClip = hwndOrg->hwndParent;

	    // Make sure flags reflect hwndClip rather than hwndOrg.
            // But, we must never clip the children (since that's who
            // wants to do the drawing!)
            //
	    flags &= ~(DCX_CLIPCHILDREN | DCX_CLIPSIBLINGS);
	    if (TestWF(hwndClip, WFCLIPSIBLINGS))
		flags |= DCX_CLIPSIBLINGS;
        }
    }

#ifdef DISABLE
    if (IsBuffered(hwndOrg))
	flags |= DCX_MEMORY;
#endif

    flagsMatch = (flags & DCX_MATCHMASK);

    if (!(flags & DCX_CACHE))
    {
#ifdef DISABLE
	// Don't allow permanent memory DCs
	//
	Assert(!(flags & DCX_MEMORY));
#endif

	// Handle CS_OWNDC and CS_CLASSDC cases specially.  Based on the
	// supplied match information, we need to find the appropriate DCE.
	//
	for (ppdce = &pdceFirst; (pdce = *ppdce) != NULL; ppdce = &pdce->pdceNext)
	{
	    if (pdce->flags & DCX_CACHE)
		continue;

	    // Look for the entry that matches hdcMatch or hwndOrg...
	    //
	    if (!(pdce->hwndOrg == hwndOrg || pdce->hdc == hdcMatch))
		continue;

	    // NOTE: The "Multiple-BeginPaint()-of-OWNDC-Window" Conundrum
	    //
	    // There is a situation having to do with OWNDC or CLASSDC window
	    // DCs that can theoretically arise that is handled specially
	    // here and in ReleaseCacheDC(). These DCs are identified with
	    // the DCX_CACHE bit CLEAR.
	    //
	    // In the case where BeginPaint() (or a similar operation) is
	    // called more than once without an intervening EndPaint(), the
	    // DCX_INTERSECTRGN (or DCX_EXCLUDERGN) bit may already be set
	    // when we get here.
	    //
	    // Theoretically, the correct thing to do is to save the current
	    // hrgnClip, and set up the new one here.  In ReleaseCacheDC, the
	    // saved hrgnClip is restored and the visrgn recomputed.
	    //
	    // All of this is only necessary if BOTH calls involve an
	    // hrgnClip that causes the visrgn to be changed (i.e., the
	    // simple hrgnClip test clears the INTERSECTRGN or EXCLUDERGN bit
	    // fails), which is not at all likely.  In fact, PM causes a RIP
	    // in this case, and it has never happened, even in PortHole
	    // testing.
	    //
	    // When this code encounters this multiple-BeginPaint case it
	    // punts by honoring the new EXCLUDE/INTERSECTRGN bits, but it
	    // first restores the DC to a wide-open visrgn before doing so.
	    // This means that the first EndPaint() will restore the visrgn
	    // to a wide-open DC, rather than clipped to the first
	    // BeginPaint()'s update rgn. This is a good punt, because worst
	    // case an app does a bit more drawing than it should.
	    //
	    if ( (pdce->flags & (DCX_EXCLUDERGN | DCX_INTERSECTRGN)) &&
		    (flags & (DCX_EXCLUDERGN | DCX_INTERSECTRGN)) )
	    {
                UserLogError(DBF_WARNING, ERR_NESTEDBEGINPAINT, "Nested BeginPaint() calls");
		DeleteHrgnClip(pdce);
	    }

	    // If we matched exactly, no recomputation necessary
	    // (we found a CS_OWNDC or a CS_CLASSDC that is already set up)
	    // Otherwise, we have a CS_CLASSDC that needs recomputation.
	    //
	    if (pdce->hwndOrg == hwndOrg)
		goto HaveComputedEntry;

	    goto RecomputeEntry;
	}

	// If we got this far, we couldn't find the DC.
	//
        DebugErr(DBF_WARNING, "GetDCEx: Can't find permanent DC");
	return NULL;
    }
    else
    {
	// Make a quick pass through the cache, looking for an
	// exact match.
	//
SearchAgain:
#ifdef DEBUG
	if (fDisableCache)
	    goto SearchFailed;
#endif

	for (ppdce = &pdceFirst; (pdce = *ppdce) != NULL; ppdce = &pdce->pdceNext)
	{
	    // If we find an entry that is not in use and whose clip flags
	    // and clip window match, we can use it.
	    //
	    // NOTE: DCX_INTERSECT/EXCLUDERGN cache entries always have
	    // DCX_INUSE set, so we'll never erroneously match one here.
	    //
	    Assert(!(pdce->flags & (DCX_INTERSECTRGN | DCX_EXCLUDERGN)) ||
		    (pdce->flags & DCX_INUSE));

	    if (pdce->hwndClip == hwndClip &&
		    flagsMatch ==
		    (pdce->flags & (DCX_MATCHMASK | DCX_INUSE | DCX_INVALID)))
	    {
                // Special case for icon - bug 9103
                if (TestWF(hwndClip, WFMINIMIZED) && pdce->hwndOrg != pdce->hwndClip)
                    continue;
#ifdef DEBUG
		SetHookFlags(pdce->hdc, DCHF_VALIDATEVISRGN);
#endif
		// Set INUSE before performing any GDI operations, just
		// in case DCHook() has a mind to recalculate the visrgn...
		//
		pdce->flags |= DCX_INUSE;

		// We found an entry with the proper visrgn.
		// If the origin doesn't match, update the CE and reset it.
		//
		if (hwndOrg != pdce->hwndOrg)
		{
#ifdef DISABLE
                    // If we couldn't find an exact match, then
                    // we must bail out if NORECOMPUTE is set.
                    //
                    if (flags & DCX_NORECOMPUTE)
                        return NULL;
#endif

                    // Need to flush any dirty rectangle stuff now.
                    //
                    SpbCheckDce(pdce);
#ifdef DISABLE
		    Assert(TestWF(hwndOrg, WFVISIBLE) == TestWF(pdce->hwndOrg, WFVISIBLE));
#endif
		    pdce->hwndOrg = hwndOrg;
		    ResetOrg(pdce);
		}
		goto HaveComputedEntry;
	    }
	}

#ifdef DEBUG
SearchFailed:
#endif
#ifdef DISABLE
	// Couldn't find an exact match in the cache: return NULL if
	// the caller wants us to.
	//
	if (flags & DCX_NORECOMPUTE)
	    return NULL;
#endif

	// Couldn't find an exact match.  Find some invalid or non-inuse
	// entry we can reuse.
	//
	ppdceNotInUse = NULL;
	for (ppdce = &pdceFirst; (pdce = *ppdce) != NULL; ppdce = &pdce->pdceNext)
	{
#ifdef DISABLE
	    // Skip entries whose DCX_MEMORY bits aren't the same.
	    //
	    if ((flags ^ pdce->flags) & DCX_MEMORY)
		continue;
#endif // DISABLE

	    // Skip non-cache entries
	    //
	    if (!(pdce->flags & DCX_CACHE))
		continue;

	    if (pdce->flags & DCX_INVALID)
	    {
		break;
	    }
	    else if (!(pdce->flags & DCX_INUSE))
	    {
		// Remember the non-inuse one, but keep looking for an invalid.
		ppdceNotInUse = ppdce;
	    }
	}

	// If we broke out of the loop, we found an invalid entry to reuse.
	// Otherwise see if we found a non-inuse entry to reuse.
	//
	if (pdce == NULL && ((ppdce = ppdceNotInUse) == NULL))
	{
#ifdef DISABLE
	    // If we need a memory DC, create one
	    // and search again...
	    //
	    if (flags & DCX_MEMORY)
	    {
		if (!CreateCacheDC(hwndOrg,
			DCX_MEMORY | DCX_INVALID | DCX_CACHE | DCX_NEEDFONT))
		{
                    DebugErr(DBF_ERROR, "GetDCEx: Can't create Memory DC");
		    return NULL;
		}

		goto SearchAgain;
	    }
#endif	// DISABLE

	    // Holler if the cache is full.
	    //
            UserLogError(DBF_ERROR, ERR_DCBUSY, "DC Cache full: Too many GetDC() calls");

	    // Cache is full.  If they're all owned by the current task,
	    // deadlock will shortly ensue.  If this is the case, just
	    // give the guy one of the current entries.
	    //
	    for (pdce = pdceFirst; pdce; pdce = pdce->pdceNext)
	    {
		if (pdce->hwndOrg->hq != HqCurrent())
		    break;
	    }
	    if (pdce)
	    {
		// Some other hq owns a cache entry: Yield so he can
		// get scheduled to release it (hopefully...)
		//
		Yield();
		goto SearchAgain;
	    }
	    else
	    {
		// We've got the DC market cornered.  Just reuse
		// the first entry in the queue (it's better than
		// deadlock!).	This may definitely cause strange
		// stuff on the screen later, because if the caller
		// eventually releases DCs as many times as he called
		// GetDC, chances are he'll end up using a released DC
		// at some point.  Better than deadlock, though...
		//
		// Just reuse the first entry in the cache.
		//
		ReleaseCacheDC(pdceFirst->hdc, FALSE);
		ppdce = &pdceFirst;
	    }
	}

	// We've chosen an entry to reuse: now fill it in
	// and recompute it.
	//
	pdce = *ppdce;

RecomputeEntry:

        // If we're going to trash a valid entry,
	// handle possible SPB invalidation before we do.
	//
        if (!(pdce->flags & DCX_INVALID))
	    SpbCheckDce(pdce);

	Assert(pdce);

	// We want to compute only the matchable visrgn at first,
	// so we don't set up hrgnClip, or set the EXCLUDERGN or INTERSECTRGN
	// bits yet -- we'll deal with those later.
	//
	pdce->flags    = flagsMatch | DCX_INUSE;
	pdce->hwndOrg  = hwndOrg;
	pdce->hwndClip = hwndClip;
	pdce->hrgnClip = NULL;	    // Just in case...

	// Now recompute the visrgn (minus any hrgnClip shenanigans)
	//
	CalcVisRgn(hrgnGDC, hwndOrg, hwndClip, flagsMatch);
	SelectVisRgn(pdce->hdc, hrgnGDC);
	ResetOrg(pdce);

	// When we arrive here, pdce (and *ppdce) point to
	// a cache entry whose visrgn and origin are set up.
	// All that remains to be done is to deal with EXCLUDE/INTERSECTRGN
	// and DCX_NEEDSFONT.
	//
HaveComputedEntry:

	// Let's check these assertions just in case...
	//
	Assert(pdce);
	Assert(*ppdce == pdce);
	Assert(pdce->flags & DCX_INUSE);
	Assert(!(pdce->flags & DCX_INVALID));
	Assert((pdce->flags & DCX_MATCHMASK) == (flags & DCX_MATCHMASK));

#ifdef DISABLE
	// Select the buffer bitmap...
	//
	if (pdce->flags & DCX_MEMORY)
	    SelectBufferBitmap(pdce, FALSE);
#endif

	// Move the dce to the head of the list
	// so that it's easy to find later.
	//
	if (pdce != pdceFirst)
	{
	    *ppdce = pdce->pdceNext;
	    pdce->pdceNext = pdceFirst;
	    pdceFirst = pdce;
	}

	// Time to deal with DCX_INTERSECTRGN or DCX_EXCLUDERGN.
	//
	// We handle these two bits specially, because cache entries
	// with these bits set cannot be reused with the bits set.  This
	// is because the area described in hrgnClip would have to be
	// compared along with the bit, which is a pain, especially since
	// they'd never match very often anyhow.
	//
	// What we do instead is to save the visrgn of the window before
	// applying either of these two flags, which is then restored
	// at ReleaseCacheDC() time, along with the clearing of these bits.
	// This effectively converts a cache entry with either of these
	// bits set into a "normal" cache entry that can be matched.
	//
	if (flags & DCX_INTERSECTRGN)
	{
	    if (hrgnClip != (HRGN)1)
	    {
		// Save the visrgn for reuse on ReleaseDC().
		// (do this BEFORE we set hrgnClip & pdce->flag bit,
		// so that if a DCHook() callback occurs it recalculates
		// without hrgnClip)
		//
		SaveVisRgn(pdce->hdc);

		pdce->hrgnClip = hrgnClip;

		if (flags & DCX_NODELETERGN)
		    pdce->flags |= DCX_NODELETERGN;

		pdce->flags |= DCX_INTERSECTRGN;

		if (hrgnClip == NULL)
		{
		    SetRectRgn(hrgnGDC, 0, 0, 0, 0);
		}
		else
		{
#ifdef DISABLE
		    if (flags & DCX_MEMORY)
			OffsetRgn(hrgnClip, dxBufferVisRgn, dyBufferVisRgn);
#endif
		    IntersectRgn(hrgnGDC, InquireVisRgn(pdce->hdc),
			    hrgnClip);
#ifdef DISABLE
		    if (flags & DCX_MEMORY)
			OffsetRgn(hrgnClip, -dxBufferVisRgn, -dyBufferVisRgn);
#endif
		}

		// Clear the SAVEDRGNINVALID bit, since we're just
		// about to set it properly now.  If the dce later
		// gets invalidated, it'll set this bit so we know
		// to recompute it when we restore the visrgn.
		//
		pdce->flags &= ~DCX_SAVEDRGNINVALID;

		SelectVisRgn(pdce->hdc, hrgnGDC);
	    }
	}
	else if (flags & DCX_EXCLUDERGN)
	{
	    if (hrgnClip != NULL)
	    {
		// Save the visrgn for reuse on ReleaseDC().
		// (do this BEFORE we set hrgnClip & pdce->flag bit,
		// so that if a DCHook() callback occurs it recalculates
		// without hrgnClip)
		//
		SaveVisRgn(pdce->hdc);

		pdce->hrgnClip = hrgnClip;

		if (flags & DCX_NODELETERGN)
		    pdce->flags |= DCX_NODELETERGN;

		pdce->flags |= DCX_EXCLUDERGN;

		if (hrgnClip == (HRGN)1)
		{
		    SetRectRgn(hrgnGDC, 0, 0, 0, 0);
		}
		else
		{
#ifdef DISABLE
		    if (flags & DCX_MEMORY)
			OffsetRgn(hrgnClip, dxBufferVisRgn, dyBufferVisRgn);
#endif
		    SubtractRgn(hrgnGDC, InquireVisRgn(pdce->hdc),
			    hrgnClip);
#ifdef DISABLE
		    if (flags & DCX_MEMORY)
			OffsetRgn(hrgnClip, -dxBufferVisRgn, -dyBufferVisRgn);
#endif
		}

		SelectVisRgn(pdce->hdc, hrgnGDC);
	    }
	}
    }

    // Last but not least, check to see if we need to select in the
    // fixed-pitch system font for an old application.	We don't
    // want to diddle the font of CS_OWNDC or CS_CLASSDC guys, though.
    //
    if ((flags & DCX_NEEDFONT) && (flags & DCX_CACHE))
	SelectFixedFont(pdce);

    // Whew! Return the bloody DC.
    //
    return pdce->hdc;
}

void SelectFixedFont(DCE* pdce)
{
    DWORD version;
    HANDLE hInstance;

    if (pdce->hwndOrg != hwndDesktop || !(hInstance = (HANDLE)HIWORD(GetTaskDS())))
	hInstance = pdce->hwndOrg->hInstance;
    version = GetExpWinVer(hInstance);

    // HIWORD of version is a flag that indicates that
    // an old application is compatible with the proportional
    // system font.
    //
    if (LOWORD(version) < VER && !HIWORD(version))
	SelectObject(pdce->hdc, hFontSysFixed);
}

BOOL FAR ReleaseCacheDC(HDC hdc, BOOL fEndPaint)
{
    DCE* pdce;

    for (pdce = pdceFirst; pdce != NULL; pdce = pdce->pdceNext)
    {
	if (pdce->hdc == hdc)
	{
	    // Check for redundant releases or release of an invalid entry
	    //
	    if ((pdce->flags & (DCX_INVALID | DCX_INUSE)) != DCX_INUSE)
            {
                DebugErr(DBF_ERROR, "ReleaseDC: DC already released");
		return FALSE;
            }

	    // If we have an EXCLUDERGN or INTERSECTRGN cache entry,
	    // convert it back to a "normal" cache entry by restoring
	    // the visrgn and blowing away hrgnClip.
	    //
	    // Note that for non-DCX_CACHE DCs, we only do this if
	    // we're being called from EndPaint().
	    //
	    if ( (pdce->flags & (DCX_EXCLUDERGN | DCX_INTERSECTRGN)) &&
		    ((pdce->flags & DCX_CACHE) || fEndPaint) )
	    {
		DeleteHrgnClip(pdce);
	    }

	    //
	    // If this is a permanent DC, then don't reset its state.
	    //
	    if (pdce->flags & DCX_CACHE)
	    {
#ifdef DISABLE
		// Deselect the buffer bitmap
		//
		if (pdce == pdceBuffer && hbmBufferSave)
		{
		    SelectObject(pdceBuffer->hdc, hbmBufferSave);
		    hbmBufferSave = NULL;
		}
#endif

#ifdef DISABLE
		// Restore the DC state and mark the entry as not in use.
		//
		if (!(pdce->flags & DCX_NORESETATTRS))
		    SetDCState(hdc, (pdce->flags & DCX_MEMORY ? hdcsMemReset : hdcsReset));
#else
                SetDCState(hdc, hdcsReset);
#endif
		pdce->flags &= ~DCX_INUSE;
#ifdef DEBUG
		// Mark the visrgn as invalid so we get a callback if
		// we try to use it.
		SetHookFlags(pdce->hdc, DCHF_INVALIDATEVISRGN);
#endif

	    }

	    return TRUE;
	}
    }

    // Yell if DC couldn't be found...
    //
    DebugErr(DBF_ERROR, "ReleaseDC: Passed DC not a window DC");

    return FALSE;
}

void FAR DeleteHrgnClip(DCE* pdce)
{
    // Clear these flags first in case we get a DCHook() callback...
    //
    pdce->flags &= ~(DCX_EXCLUDERGN | DCX_INTERSECTRGN);

    // Blow away pdce->hrgnClip and clear the associated flags.
    // Do not delete hrgnClip if DCX_NODELETERGN is set!
    //
    if (!(pdce->flags & DCX_NODELETERGN))
    {
	if (pdce->hrgnClip > (HRGN)1)
          {
            MakeObjectPrivate(pdce->hrgnClip, FALSE);
	    DeleteObject(pdce->hrgnClip);
          }

	pdce->hrgnClip = NULL;
    }
    else
    {
	pdce->flags &= ~DCX_NODELETERGN;
    }

    RestoreVisRgn(pdce->hdc);

    // If the saved visrgn was invalidated by an InvalidateDC()
    // while we had it checked out, then invalidate the entry now.
    //
    if (pdce->flags & DCX_SAVEDRGNINVALID)
	InvalidateDce(pdce);
}

HDC FAR CreateCacheDC(HWND hwndOrg, DWORD flags)
{
    DCE* pdce;
    HDC hdc;

    if (!hdcScreen)
      {
	hdcScreen = CreateDC((LPSTR)szDISPLAY, 0L, 0L, 0L);
        SetObjectOwner(hdcScreen, hInstanceWin);
        MakeObjectPrivate(hdcScreen, TRUE);
      }

    if (!(pdce = (DCE*)UserLocalAlloc(ST_DCE, LPTR, sizeof(DCE))))
	return NULL;

#ifdef DISABLE
    if (flags & DCX_MEMORY)
    {
	hdc = CreateCompatibleDC(hdcScreen);

	if (!hdcsMemReset)
	    hdcsMemReset = GetDCState(hdc);
    }
    else
#endif
    {
	hdc = CreateDC((LPSTR)szDISPLAY, 0L, 0L, 0L);
    }

    if (!hdc)
    {
	LocalFree((HANDLE)pdce);
	return NULL;
    }

    if (!SetDCHook(hdc, DCHook, (DWORD)(WORD)pdce))
    {
	DeleteDC(hdc);
	LocalFree((HANDLE)pdce);
	return NULL;
    }


    SetObjectOwner(hdc, hInstanceWin);
    MakeObjectPrivate(hdc, TRUE);

    // Link this entry into the cache entry list.
    //
    pdce->pdceNext = pdceFirst;
    pdceFirst = pdce;

    pdce->hdc	   = hdc;
    pdce->flags    = flags;
    pdce->hwndOrg  = hwndOrg;
    pdce->hwndClip = hwndOrg;
    pdce->hrgnClip = NULL;

#ifdef DISABLE
    // If we're creating a memory DC, then create and select bitmap
    //
    if (flags & DCX_MEMORY)
	SelectBufferBitmap(pdce, TRUE);
#endif

    // If we're creating a permanent DC, then compute it now.
    //
    if (!(flags & DCX_CACHE))
    {
	// Set up the class DC now...
	//
	if (TestCF(hwndOrg, CFCLASSDC))
	    hwndOrg->pcls->pdce = pdce;

	// Finish setting up DCE and force eventual visrgn calculation.
	//
	Assert(!(flags & DCX_WINDOW));

	pdce->flags |= DCX_INUSE;

        // pdce->flags gets set up by InvalidateDce().
	//
	InvalidateDce(pdce);
    }

    if (flags & DCX_NEEDFONT)
	SelectFixedFont(pdce);

    return(pdce->hdc);
}

HWND FAR WindowFromCacheDC(HDC hdc)
{
    DCE* pdce;

    for (pdce = pdceFirst; pdce != NULL; pdce = pdce->pdceNext)
    {
	if (pdce->hdc == hdc)
	    return pdce->hwndOrg;
    }
    return NULL;
}

BOOL FAR DestroyCacheDC(HDC hdc)
{
    DCE* pdce;
    DCE** ppdce;

    // Zip through the cache looking for

    for (ppdce = &pdceFirst; (pdce = *ppdce) != NULL; ppdce = &pdce->pdceNext)
    {
	if (pdce->hdc == hdc)
	{
	    *ppdce = pdce->pdceNext;

	    SetDCHook(hdc, NULL, 0L);

	    LocalFree((HANDLE)pdce);

            MakeObjectPrivate(hdc, FALSE);
	    DeleteDC(hdc);

	    return TRUE;
	}
    }
    return FALSE;
}

WORD CALLBACK DCHook(HDC hdc, WORD code, DWORD data, DWORD lParam)
{
    DCE* pdce;

    switch (code)
    {
    case DCHC_INVALIDVISRGN:
	//
	// Prevent any further callbacks...
	//
	SetHookFlags(hdc, DCHF_VALIDATEVISRGN);

	pdce = (DCE*)(WORD)data;

	if (pdce->flags & DCX_INUSE)
	{
	    CalcVisRgn(hrgnDCH, pdce->hwndOrg, pdce->hwndClip, pdce->flags);

	    // Deal with INTERSECTRGN and EXCLUDERGN.
	    //
	    if (pdce->flags & DCX_INTERSECTRGN)
	    {
		Assert(pdce->hrgnClip != (HRGN)1);

		if (pdce->hrgnClip == NULL)
		    SetRectRgn(hrgnDCH, 0, 0, 0, 0);
		else
		    IntersectRgn(hrgnDCH, hrgnDCH, pdce->hrgnClip);
	    }
	    else if (pdce->flags & DCX_EXCLUDERGN)
	    {
		Assert(pdce->hrgnClip != NULL);

		if (pdce->hrgnClip == (HRGN)1)
		    SetRectRgn(hrgnDCH, 0, 0, 0, 0);
		else
		    SubtractRgn(hrgnDCH, hrgnDCH, pdce->hrgnClip);
	    }

	    SelectVisRgn(pdce->hdc, hrgnDCH);
	    ResetOrg(pdce);

#ifdef DISABLE
	    if (pdce->flags & DCX_MEMORY)
		SelectBufferBitmap(pdce, FALSE);
#endif
	}
	else
	{
	    // The DC isn't in use, but the guy's using it anyway.
	    // Holler at him...
	    //
            DebugErr(DBF_ERROR, "Use of DC after ReleaseDC or EndPaint");
	}
	break;

    default:
	Assert(FALSE);
	break;
    }
    return TRUE;
}

// BOOL FAR InvalidateDCCache(HWND hwnd, WORD flags)
//
// This function is called when the visrgn of a window is changing for
// some reason.  It is responsible for ensuring that all of the cached
// visrgns in the DC cache that are affected by the visrgn change are
// invalidated.
//
// Operations that affect the visrgn of a window (i.e., things that better
// call this routine one way or another:)
//
//   Hiding or showing self or parent
//   Moving, sizing, or Z-order change of self or parent
//   Minimizing or unminimizing self or parent
//   Screen or paint locking of self or parent
//   LockWindowUpdate of self or parent
//
// Invalidates any cache entries associated with hwnd and/or any children of
// hwnd by either recalcing them on the fly if they're inuse, or causing
// them to be recalced later.
//
#ifdef DISABLE
BOOL API IInvalidateDCCache(HWND hwndInvalid, WORD flags)
#else
BOOL FAR InvalidateDCCache(HWND hwndInvalid, WORD flags)
#endif
{
    HWND hwnd;
    DCE* pdce;

    if (!ValidateWindow(hwndInvalid))
	return FALSE;

    // Invalidation implies screen real estate is changing so we must
    // jiggle the mouse, because the a different window may be underneath
    // the mouse, which needs to get a mouse move in order to change the
    // mouse pointer.
    //
    SetFMouseMoved();

    // The visrgn of hwnd is changing.	First see if a change to this
    // visrgn will also affect other window's visrgns:
    //
    // 1) if parent is clipchildren, we need to invalidate parent
    // 2) if clipsiblings, we need to invalidate our sibling's visrgns.
    //
    // We don't optimize the case where we're NOT clipsiblings, and our
    // parent is clipchildren: very rare case.
    // We also don't optimize the fact that a clipsiblings window visrgn
    // change only affects the visrgns of windows BELOW it.
    //
    if (flags & IDC_DEFAULT)
    {
	flags = 0;
	if (hwndInvalid != hwndDesktop)
	{
	    // If the parent is a clip-children window, then
	    // a change to our visrgn will affect his visrgn, and
	    // possibly those of our siblings.	So, invalidate starting
	    // from our parent.  Note that we don't need to invalidate
	    // any window DCs associated with our parent.
	    //
	    if (TestWF(hwndInvalid->hwndParent, WFCLIPCHILDREN))
	    {
		flags = IDC_CLIENTONLY;
		hwndInvalid = hwndInvalid->hwndParent;
	    }

	    // If we are clip-siblings, chances are that our siblings are
	    // too.  A change to our visrgn might affect our siblings,
	    // so invalidate all of our siblings.
	    //
	    // NOTE! This code assumes that if hwndInvalid is NOT CLIPSIBLINGs,
	    // that either it does not overlap other CLIPSIBLINGs windows,
	    // or that none of the siblings are CLIPSIBLINGs.  This is a
	    // reasonable assumption, because mixing CLIPSIBLINGs and non
	    // CLIPSIBLINGs windows that overlap is generally unpredictable
	    // anyhow.
	    //
	    else if (TestWF(hwndInvalid, WFCLIPSIBLINGS))
	    {
		flags = IDC_CHILDRENONLY;
		hwndInvalid = hwndInvalid->hwndParent;
	    }
	}
    }

    // Go through the list of DCE's, looking for any that need to be
    // invalidated or recalculated.  Basically, any DCE that contains
    // a window handle that is equal to hwndInvalid or a child of hwndInvalid
    // needs to be invalidated.
    //
    for (pdce = pdceFirst; pdce != NULL; pdce = pdce->pdceNext)
    {
	if (pdce->flags & DCX_INVALID)
            continue;

	// HACK ALERT
	//
	// A minimized client DC must never exclude its children, even if
	// its WS_CLIPCHILDREN bit is set.  For CS_OWNDC windows we must
	// update the flags of the DCE to reflect the change in window state
	// when the visrgn is eventually recomputed.
	//
	if (!(pdce->flags & (DCX_CACHE | DCX_WINDOW)))
	{
	    if (TestWF(pdce->hwndOrg, WFCLIPCHILDREN))
		pdce->flags |= DCX_CLIPCHILDREN;
	    if (TestWF(pdce->hwndOrg, WFMINIMIZED))
		pdce->flags &= ~DCX_CLIPCHILDREN;
	}

	// This code assumes that if pdce->hwndClip != pdce->hwndOrg,
	// that pdce->hwndClip == pdce->hwndOrg->hwndParent.  To ensure
	// that both windows are visited, we start the walk upwards from
	// the lower of the two, or hwndOrg.
	//
	Assert((pdce->hwndClip == pdce->hwndOrg ||
		pdce->hwndClip == pdce->hwndOrg->hwndParent));

	// Walk upwards from pdce->hwndOrg, to see if we encounter
	// hwndInvalid.
	//
	for (hwnd = pdce->hwndOrg; hwnd != NULL; hwnd = hwnd->hwndParent)
	{
	    if (hwnd == hwndInvalid)
	    {
		if (hwndInvalid == pdce->hwndOrg)
		{
		    // Ignore DCEs for hwndInvalid if IDC_CHILDRENONLY.
		    //
		    if (flags & IDC_CHILDRENONLY)
			continue;

		    // Ignore window DCEs for hwndInvalid if IDC_CLIENTONLY
		    //
		    if ((flags & IDC_CLIENTONLY) && (pdce->flags & DCX_WINDOW))
			continue;
		}
		InvalidateDce(pdce);
            }
        }
    }
    return TRUE;
}

void InvalidateDce(DCE* pdce)
{
    if (!(pdce->flags & DCX_INUSE))
    {
	// Accumulate any bounds for this CE
	// since we're about to mark it invalid.
	//
	SpbCheckDce(pdce);

#ifdef DISABLE
	// If this is a NORESETATTRS DC, then better reset it now
	// so it's in a virgin state when we reuse it.
	//
	if (pdce->flags & DCX_NORESETATTRS)
	    SetDCState(pdce->hdc, (pdce->flags & DCX_MEMORY ? hdcsMemReset : hdcsReset));
#endif

	// Mark this cache entry as invalid
	// (and clear all the other flags)
	//
#ifdef DISABLE
	pdce->flags &= (DCX_MEMORY | DCX_CACHE);  // Don't clear these bits!
#else
	pdce->flags &= (DCX_CACHE);		  // Don't clear this bit!
#endif
	pdce->flags |= DCX_INVALID;

	pdce->hwndClip = pdce->hwndOrg = NULL;
	pdce->hrgnClip = NULL;
    }
    else
    {
        // In case the window's clipping style bits changed,
        // reset the DCE flags from the window style bits.
        // Note that minimized windows never exclude their children.
        //
        pdce->flags &= ~(DCX_CLIPCHILDREN | DCX_CLIPSIBLINGS);
        if (TestWF(pdce->hwndOrg, WFCLIPCHILDREN) && !TestWF(pdce->hwndOrg, WFMINIMIZED))
	    pdce->flags |= DCX_CLIPCHILDREN;
        if (TestWF(pdce->hwndOrg, WFCLIPSIBLINGS))
	    pdce->flags |= DCX_CLIPSIBLINGS;

	// Mark that any saved visrgn needs to be recomputed.
	//
	pdce->flags |= DCX_SAVEDRGNINVALID;

	SetHookFlags(pdce->hdc, DCHF_INVALIDATEVISRGN);
    }
}

// BOOL FAR IntersectWithParents(pwnd, lprc)
//
// This routine calculates the intersection of a rectangle
// with the client rectangles of all of hwnd's parents.  Returns FALSE
// if the intersection is empty, a window is invisible, or a parent
// is minimized.
//
BOOL FAR IntersectWithParents(HWND hwnd, LPRECT lprc)
{
    if (!TestWF(hwnd, WFVISIBLE))
        return FALSE;

    while ((hwnd = hwnd->hwndParent) != NULL)
    {
	if (!TestWF(hwnd, WFVISIBLE) || TestWF(hwnd, WFMINIMIZED))
	    return FALSE;

	if (!IntersectRect(lprc, lprc, &hwnd->rcClient))
	    return FALSE;
    }
    return TRUE;
}
