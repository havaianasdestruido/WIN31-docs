#include "user.h"

// Problems so far:
// DCs not at origin (0, 0)
// funny coordinate systems
//
int GetTrueClipRgn(HDC hdc, HRGN hrgnClip);

int InternalScrollDC(HDC hdc, int dx, int dy, CONST RECT FAR* prcSrc, CONST RECT FAR* prcClip,
        HRGN hrgnInvalid, HRGN hrgnUpdate, LPRECT prcUpdate, BOOL fLogUnits);

void API IScrollWindow(HWND hwnd, int dx, int dy, LPRECT prcScroll, LPRECT prcClip)
{
    IScrollWindowEx(hwnd, dx, dy, prcScroll, prcClip, NULL, NULL,
	SELECTOROF(prcScroll) == NULL ?
	(SW_SCROLLWINDOW | SW_INVALIDATE | SW_ERASE | SW_SCROLLCHILDREN) :
	(SW_SCROLLWINDOW | SW_INVALIDATE | SW_ERASE));
}

BOOL API IScrollDC(HDC hdc, int dx, int dy, CONST RECT FAR* prcSrc,
	CONST RECT FAR* prcClip, HRGN hrgnUpdate, LPRECT prcUpdate)
{
    BOOL fResult = FALSE;

    if (InternalScrollDC(hdc, dx, dy, prcSrc, prcClip,
            NULL, hrgnUpdate, prcUpdate, TRUE) != ERROR)
    {
	fResult = TRUE;
    }

    return fResult;
}

int API IScrollWindowEx(
	register HWND hwnd,
	int dx,
	int dy,
	CONST RECT FAR* prcScroll,
	CONST RECT FAR* prcClip,
	HRGN hrgnUpdate,
	LPRECT prcUpdate,
	WORD flags)
{
    WORD code;
    HDC  hdc;
    int dxDev;
    int dyDev;
    RECT rcSpb;
    RECT rcSrc;
    RECT rcSrcDev;
    BOOL fHideCaret;
    DWORD org;
    BOOL fRcScroll = (BOOL)SELECTOROF(prcScroll);
    DWORD flagsDCX;
    HRGN hrgnInvalid;

    if (hwnd == NULL)
	hwnd = hwndDesktop;

    // If nothing's moving or the window's invisible, nothing to do.
    //
    if ((dx | dy) == 0 || !IsVisible(hwnd, TRUE))
    {
	if (hrgnUpdate != NULL)
	    SetRectRgn(hrgnUpdate, 0, 0, 0, 0);

	if (SELECTOROF(prcUpdate))
	    SetRect(prcUpdate, 0, 0, 0, 0);

	return(NULLREGION);
    }

    // Hide the caret.
    //
    fHideCaret = FALSE;
    if (caret.hwnd != NULL && IsDescendant(caret.hwnd, hwnd))
    {
	fHideCaret = TRUE;
	InternalHideCaret();
    }

    // Enter a critical region to ensure that no one changes visrgns
    // or update regions while we scroll bits around.
    //
    //LockVisRegions(HWND_DESKTOP, TRUE);

    if (lpDisplayCriticalSection)
	(*lpDisplayCriticalSection)(TRUE);

    // Determine what kind of DC we'll be needing.  If the DCX_CACHE bit
    // isn't set, it means that we'll be operating in logical coordinates.
    //
    if (flags & SW_SCROLLWINDOW)
    {
	// ScrollWindow() call: use the cache if not OWNDC or CLASSDC.
	//
	flagsDCX = DCX_USESTYLE;
	if (!TestCF(hwnd, CFOWNDC) && !TestCF(hwnd, CFCLASSDC))
	    flagsDCX |= DCX_CACHE;

	// If SW_SCROLLCHILDREN (i.e., lprcScroll == NULL) and CLIPCHILDREN,
	// then use the cache and don't clip children.
	// This is screwy, but 3.0 backward compatible.
	//
	if ((flags & SW_SCROLLCHILDREN) && TestWF(hwnd, WFCLIPCHILDREN))
	    flagsDCX |= DCX_NOCLIPCHILDREN | DCX_CACHE;
    }
    else
    {
	// ScrollWindowEx() call: always use the cache
	//
	flagsDCX = DCX_USESTYLE | DCX_CACHE;

	// if SW_SCROLLCHILDREN, always use noclipchildren.
	//
	if (flags & SW_SCROLLCHILDREN)
	    flagsDCX |= DCX_NOCLIPCHILDREN;
    }

    hdc = IGetDCEx(hwnd, NULL, flagsDCX);

    if (flags & SW_INVALIDATE)
    {
	// Get device origin while DC is valid, for later offsetting
	//
	org = GetDCOrg(hdc);

	// If the user didn't give us a region to use, use hrgnSW.
	//
	if (hrgnUpdate == NULL)
	    hrgnUpdate = hrgnSW;
    }

    if (!fRcScroll)
    {
	prcScroll = (CONST RECT FAR*)&rcSrc;

	GetClientRect(hwnd, (RECT FAR*)prcScroll);

	// If the DC might be a screwy one, then map the
	// rect to logical units.
	//
	if (!(flagsDCX & DCX_CACHE))
	    DPtoLP(hdc, (LPPOINT)&rcSrc, 2);
    }

    // If the DC is in logical coordinates, map *prcScroll and dx, dy
    // to device units for use later.
    //
    dxDev = dx;
    dyDev = dy;
    rcSrcDev = *prcScroll;
    if (!(flagsDCX & DCX_CACHE))
    {
        POINT rgpt[2];

        LPtoDP(hdc, (POINT FAR*)&rcSrcDev, 2);

	// The delta values must be treated as a vector from
	// the point (0, 0) to (dx, dy).  Scale it as such, then
	// compute the difference.  This handles flipped coordinate systems.
	//
	rgpt[0].x = rgpt[0].y = 0;
	rgpt[1].x = dx;
	rgpt[1].y = dy;

	LPtoDP(hdc, rgpt, 2);

        dxDev = rgpt[1].x - rgpt[0].x;
        dyDev = rgpt[1].y - rgpt[0].y;
    }

    hrgnInvalid = hwnd->hrgnUpdate;
    if ((flags & SW_SCROLLWINDOW) && !TestWF(hwnd, WFWIN31COMPAT))
    {
        // 3.0 Backward compatibility hack:
        // The following incorrect code is what 3.0 used to do, and
        // there are apps such as Finale and Scrapbook+ that have worked
        // around this bug in ways that don't work with the "correct" code.
        //
        if (hwnd->hrgnUpdate > (HRGN)1)
        {
            RECT rc;

            GetRgnBox(hwnd->hrgnUpdate, &rc);
            OffsetRect(&rc, dxDev - hwnd->rcClient.left, dyDev - hwnd->rcClient.top);

            RedrawWindow(hwnd, &rc, NULL,
                RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        }

        hrgnInvalid = NULL;
    }

    code = InternalScrollDC(hdc, dx, dy, prcScroll, prcClip,
            hrgnInvalid, hrgnUpdate, prcUpdate, (flagsDCX & DCX_CACHE) ? FALSE : TRUE);

    // Release the hdc we used.
    //
    InternalReleaseDC(hdc);

    // Check the union of the src and dst rectangle against any SPBs.
    // We do this because the window
    // might be completely obscured by some window with an SPB, but
    // since we're completely covered no BitBlt call will be made
    // to accumulate bounds in that area.
    //
    if (AnySpbs())
    {
	if (fRcScroll)
	{
            rcSrc = rcSrcDev;
	    OffsetRect(&rcSrc, hwnd->rcClient.left, hwnd->rcClient.top);

            rcSpb = rcSrc;
            OffsetRect(&rcSpb, dxDev, dyDev);
	    UnionRect(&rcSpb, &rcSpb, &rcSrc);
	}
	else
	{
	    // Use the entire client area.
	    //
	    rcSpb = hwnd->rcClient;
        }
	SpbCheckRect(hwnd, &rcSpb, 0);
    }

    // If this guy wants to scroll his children, go at it. Only scroll those
    // children intersecting rcSrcDev. Then invalidate any vis rgns
    // calculated for these child windows.
    //
    if (flags & SW_SCROLLCHILDREN)
    {
	RECT rc;

        // If this window has the caret then offset it if:
        // a) The whole window is scrolling
        // b) The rectangle scrolled contains the caret rectangle
        //
        if (hwnd == caret.hwnd)
        {
            if (fRcScroll)
                SetRect(&rc, caret.x, caret.y,
                        caret.x + caret.cx, caret.y + caret.cy);

            if (!fRcScroll || IntersectRect(&rc, &rc, &rcSrcDev))
            {
                caret.x += dxDev;
                caret.y += dyDev;
            }
        }

	if (fRcScroll)
	{

            // Create a copy of rcSrcDev and map to absolute coordinates...
	    //
            rc = rcSrcDev;
	    OffsetRect(&rc, hwnd->rcClient.left, hwnd->rcClient.top);
	}

        OffsetChildren(hwnd, dxDev, dyDev, (fRcScroll ? (LPRECT)&rc : NULL));

	// If we're clipchildren, then shuffling our children
	// will affect our client visrgn (but not our window visrgn).
	// Otherwise, only our children's
	// visrgns were affected by the scroll.
	//
	if (hwnd->hwndChild != (HWND)NULL)
	{
	    InvalidateDCCache(hwnd, TestWF(hwnd, WFCLIPCHILDREN)
		    ? IDC_CLIENTONLY : IDC_CHILDRENONLY);
	}
    }

    if (flags & SW_INVALIDATE)
    {
	// If the caller supplied a region, invalidate using a copy,
	// because InternalInvalidate may trash the passed-in region.
	//
	if (hrgnUpdate != hrgnSW)
	    CopyRgn(hrgnSW, hrgnUpdate);

	// Make hrgnSW screen-relative before invalidation...
	//
	OffsetRgn(hrgnSW, LOWORD(org), HIWORD(org));

	InternalInvalidate(hwnd, hrgnSW, (flags & SW_ERASE)
		? (RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_ERASE)
		: (RDW_INVALIDATE | RDW_ALLCHILDREN));
    }

    // We're out of the critical section now...
    //
    if (lpDisplayCriticalSection)
	(*lpDisplayCriticalSection)(FALSE);
    //LockVisRegions(HWND_DESKTOP, FALSE);

    // Send child move messages if needed.
    //
    if (flags & SW_SCROLLCHILDREN)
    {
	HWND hwndChild;
	RECT rc;
	RECT rcScrolledChildren;

	// NOTE: the following code will send MOVE messages
	// to windows that didn't move but were in the source rectangle.
	// This is not a big deal, and definitely not worth fixing.
	//
	if (fRcScroll)
	{
            rcScrolledChildren = rcSrcDev;
	    OffsetRect(&rcScrolledChildren,
                    dxDev + hwnd->hwndParent->rcClient.left,
                    dyDev + hwnd->hwndParent->rcClient.top);
	}

	for (hwndChild = hwnd->hwndChild; hwndChild; hwndChild = hwndChild->hwndNext)
	{
	    if (!fRcScroll || IntersectRect(&rc,
			&rcScrolledChildren, &hwndChild->rcWindow))
	    {
		// NOTE: Win 3.0 and below passed wParam == TRUE here.
		// This was not documented or used, so it was changed
		// to be consistent with the documentation.
		//
		SendMessage(hwndChild, WM_MOVE, 0,
		    MAKELPARAM(hwndChild->rcClient.left - hwnd->rcClient.left,
			     hwndChild->rcClient.top  - hwnd->rcClient.top));
	    }
	}
    }

    if (fHideCaret)
        /* Show the caret again.
	 */
	InternalShowCaret();

    // Return the region code.
    //
    return(code);
}

// This function requires all input parameters in device coordinates (NOT screen!)
//
int InternalScrollDC(
	HDC hdc,
	int dx,
	int dy,
	CONST RECT FAR* prcSrc,
	CONST RECT FAR* prcClip,
	HRGN hrgnInvalid,
	HRGN hrgnUpdate,
	LPRECT prcUpdate,
        BOOL fLogUnits)
{
    register int wClip;
    RECT rcVis;
    RECT rcSrc;
    RECT rcClip;
    RECT rcUnclippedSrc;
    RECT rcDst;
    RECT rcUpdate;
    RECT rcValid;
    BOOL fSrcNotEmpty;
    BOOL fHaveVisRgn;
    int wClipValid;
    POINT rgpt[2];
    int dxLog;
    int dyLog;

    fHaveVisRgn = FALSE;

    wClip = GetClipBox(hdc, &rcVis);

    if (SELECTOROF(prcSrc))
	CopyRect(&rcSrc, prcSrc);
    else
	CopyRect(&rcSrc, &rcVis);

    if (SELECTOROF(prcClip))
	CopyRect(&rcClip, prcClip);

    dxLog = dx;
    dyLog = dy;
    if (fLogUnits)
    {
	// Convert input parameters to device coordinates
	//
	LPtoDP(hdc, (LPPOINT)&rcVis, 2);
	LPtoDP(hdc, (LPPOINT)&rcSrc, 2);
        if (SELECTOROF(prcClip))
            LPtoDP(hdc, (LPPOINT)&rcClip, 2);

	// The delta values must be treated as a vector from
	// the point (0, 0) to (dx, dy).  Scale it as such, then
	// compute the difference.  This handles flipped coordinate systems.
	//
	rgpt[0].x = rgpt[0].y = 0;
	rgpt[1].x = dx;
	rgpt[1].y = dy;

	LPtoDP(hdc, rgpt, 2);

	dx = rgpt[1].x - rgpt[0].x;
	dy = rgpt[1].y - rgpt[0].y;
    }

    switch (wClip)
    {
    case NULLREGION:
NullExit:
	if (hrgnUpdate != NULL)
	    SetRectRgn(hrgnUpdate, 0, 0, 0, 0);
	if (SELECTOROF(prcUpdate))
	    SetRect(prcUpdate, 0, 0, 0, 0);
	return (NULLREGION);

    case ERROR:
	return ERROR;

    case COMPLEXREGION:
	GetTrueClipRgn(hdc, hrgnScrlVis);
	fHaveVisRgn = TRUE;
	break;
    }

    // First compute the source and destination rectangles.
    //
    // rcDst = Offset(rcSrc, dx, dy)
    //
    rcDst.left	 = rcSrc.left	+ dx;
    rcDst.right  = rcSrc.right	+ dx;
    rcDst.top	 = rcSrc.top	+ dy;
    rcDst.bottom = rcSrc.bottom + dy;

    // If necessary, intersect with caller-supplied clip rect.
    //
    if (SELECTOROF(prcClip))
    {
        if (wClip == SIMPLEREGION && (hrgnInvalid == NULL || hrgnInvalid == (HRGN)1))
	{
	    // Simple clip region: just a rect intersection
	    //
	    if (!IntersectRect(&rcVis, &rcVis, &rcClip))
                goto NullExit;
	}
	else
	{
	    if (!fHaveVisRgn)
	    {
		if (GetTrueClipRgn(hdc, hrgnScrlVis) == ERROR)
		    return ERROR;

		fHaveVisRgn = TRUE;
	    }

	    SetRectRgn(hrgnScrl1,
		    rcClip.left, rcClip.top,
		    rcClip.right, rcClip.bottom);

	    wClip = IntersectRgn(hrgnScrlVis, hrgnScrl1, hrgnScrlVis);
	    switch (wClip)
	    {
	    case ERROR:
		return ERROR;

	    case NULLREGION:
		goto NullExit;

	    case SIMPLEREGION:
		// If the clipped region is simple, we're back in fat rect city.
		//
		GetRgnBox(hrgnScrlVis, &rcVis);
		break;

	    case COMPLEXREGION:
		break;
	    }
        }
    }

    // Time for basic scrolling area calculations:
    //
    // Dst    = Offset(Src, dx, dy) & Vis
    // Src    = Src & Vis
    // Valid  = Offset(Src, dx, dy) & Dst
    // Valid  = Valid - Invalid - Offset(Invalid, dx, dy)
    // Update = (Src | Dst) - Valid
    //
    // If the vis region is simple, then we know that the valid region
    // will be rectangular.
    //
    // The rectangular calculation case can only deal with
    // hrgnInvalid == NULL or (HRGN)1: the region case is handled the hard way.
    //
    if (wClip == SIMPLEREGION && (hrgnInvalid == NULL || hrgnInvalid == (HRGN)1))
    {
	// Save a copy of this for update rect calc optimization
	//
	CopyRect(&rcUnclippedSrc, &rcSrc);

	// Dst = Offset(Src, dx, dy) & Vis
	//
	IntersectRect(&rcDst, &rcDst, &rcVis);

	// Src = Src & Vis.
	//
	fSrcNotEmpty = IntersectRect(&rcSrc, &rcSrc, &rcVis);

	// Valid = Offset(Src, dx, dy) & Dst.
	// If hrgnInvalid is (HRGN)1, then no valid area.
	//
	if (hrgnInvalid == (HRGN)1)
	{
	    SetRectEmpty(&rcValid);
	}
	else
	{
	    rcValid.left   = rcSrc.left   + dx;
	    rcValid.right  = rcSrc.right  + dx;
	    rcValid.top    = rcSrc.top	  + dy;
	    rcValid.bottom = rcSrc.bottom + dy;
	    IntersectRect(&rcValid, &rcValid, &rcDst);
	}

	// Now calculate the update area.
	//
	// There are two cases where the result will be a rectangle:
	//
	// 1) The source rectangle lies completely within the visrgn,
	//    and the source and destination don't overlap.  In this
	//    case the update region is equal to the source rect.
	//
	// 2) The clipped source rectangle is empty, in which case
	//    the update region is equal to the clipped dest rect.
	//
	// 3) We're scrolling in one dimension only, and the source
	//    and destination DO overlap.  In this case we can use
	//    UnionRect() and SubtractRect() to do the area arithmetic.
	//
	if (!fSrcNotEmpty)
	{
	    // Clipped source is empty.  Update area is the clipped dest.
	    //
	    CopyRect(&rcUpdate, &rcDst);
	    goto RectUpdate;
	}
	else if (IntersectRect(&rcUpdate, &rcSrc, &rcDst))
	{
	    // They overlap.  If we're scrolling in one dimension only
	    // then we can use rect arithmetic...
	    //
	    if (dx == 0 || dy == 0)
	    {
		UnionRect(&rcUpdate, &rcSrc, &rcDst);
		SubtractRect(&rcUpdate, &rcUpdate, &rcValid);
		goto RectUpdate;
	    }
	}
	else if (EqualRect(&rcSrc, &rcUnclippedSrc))
	{
	    // They don't overlap, and the source lies completely
	    // within the visible region.  Update region is the source.
	    //
	    CopyRect(&rcUpdate, &rcSrc);
RectUpdate:
	    if (SELECTOROF(prcUpdate))
		CopyRect(prcUpdate, &rcUpdate);

	    if (hrgnUpdate != NULL)
		SetRectRgn(hrgnUpdate,
			rcUpdate.left, rcUpdate.top,
			rcUpdate.right, rcUpdate.bottom);

	    wClip = SIMPLEREGION;
	    if (rcUpdate.left >= rcUpdate.right || rcUpdate.top >= rcUpdate.bottom)
		wClip = NULLREGION;
	    goto DoRectBlt;
	}

	// The update region isn't rectangular.  Need to do our
	// area calculations with region calls.  Skip all this
	// if the caller doesn't care about the update region.
	//
	// If he wants a rectangle but no region, use hrgnScrl2 as a temp.
	//
	if (hrgnUpdate == NULL && SELECTOROF(prcUpdate))
	    hrgnUpdate = hrgnScrl2;

	if (hrgnUpdate != NULL)
	{
	    // hrgnUpdateCalc = (rcSrc | rcDst) - rcBltDst
	    //
	    SetRectRgn(hrgnScrl1,
		    rcSrc.left,  rcSrc.top,
		    rcSrc.right, rcSrc.bottom);

	    SetRectRgn(hrgnUpdate,
		    rcDst.left,  rcDst.top,
		    rcDst.right, rcDst.bottom);

	    if (UnionRgn(hrgnUpdate, hrgnUpdate, hrgnScrl1) == ERROR)
		return ERROR;

	    SetRectRgn(hrgnScrl1,
		    rcValid.left,  rcValid.top,
		    rcValid.right, rcValid.bottom);

	    wClip = SubtractRgn(hrgnUpdate, hrgnUpdate, hrgnScrl1);

	    if (wClip == ERROR)
		return ERROR;

	    if (SELECTOROF(prcUpdate) != NULL)
		GetRgnBox(hrgnUpdate, prcUpdate);
	}

DoRectBlt:
	// If the valid rectangle's not empty, then copy those bits...
	//
	if (rcValid.left < rcValid.right && rcValid.top < rcValid.bottom)
	{
	    // If the DC is in a funny map mode, then be sure to map from
	    // device to logical coordinates for BLT call...
	    //
            if (fLogUnits)
		DPtoLP(hdc, (LPPOINT)&rcValid, 2);

	    BitBlt(
		    hdc,
		    rcValid.left, rcValid.top,
		    rcValid.right - rcValid.left,
		    rcValid.bottom - rcValid.top,
		    hdc,
		    rcValid.left - dxLog,
		    rcValid.top - dyLog,
		    SRCCOPY);
	}
    }
    else
    {
	DWORD org = GetDCOrg(hdc);

	// Get the true visrgn if we haven't already.
	//
	if (!fHaveVisRgn)
	{
	    if (GetTrueClipRgn(hdc, hrgnScrlVis) == ERROR)
		return ERROR;

	    fHaveVisRgn = TRUE;
	}

	// The visrgn is not empty.  Need to do all our calculations
	// with regions.
	//
	// hrgnSrc = hrgnSrc & hrgnScrlVis
	//
	SetRectRgn(hrgnScrlSrc, rcSrc.left, rcSrc.top, rcSrc.right, rcSrc.bottom);
	if (IntersectRgn(hrgnScrlSrc, hrgnScrlSrc, hrgnScrlVis) == ERROR)
	    return ERROR;

	// hrgnDst = hrgnDst & hrgnScrlVis
	//
	SetRectRgn(hrgnScrlDst, rcDst.left, rcDst.top, rcDst.right, rcDst.bottom);
	if (IntersectRgn(hrgnScrlDst, hrgnScrlDst, hrgnScrlVis) == ERROR)
	    return ERROR;

	// Now compute the valid region:
	//
	// Valid = Offset(Src, dx, dy) & Dst.
	// Valid = Valid & Invalid & Offset(Invalid, dx, dy)
	//
	// If hrgnInvalid is (HRGN)1, then the valid area is empty.
	//
	wClipValid = NULLREGION;
	if (hrgnInvalid != (HRGN)1)
	{
	    // Valid = Offset(Src, dx, dy) & Dst
	    //
	    if (CopyRgn(hrgnScrlValid, hrgnScrlSrc) == ERROR)
		return ERROR;

	    OffsetRgn(hrgnScrlValid, dx, dy);
	    wClipValid = IntersectRgn(hrgnScrlValid, hrgnScrlValid, hrgnScrlDst);

            // Valid = Valid - Invalid - Offset(Invalid, dx, dy)
	    // We need bother only if hrgnInvalid is a real region.
	    //
	    if (hrgnInvalid > (HRGN)1)
	    {
		if (wClipValid != ERROR && wClipValid != NULLREGION)
		{
		    // hrgnInvalid is in screen coordinates: map to dc coords
		    //
		    CopyRgn(hrgnScrl2, hrgnInvalid);
		    OffsetRgn(hrgnScrl2, -(int)LOWORD(org), -(int)HIWORD(org));

                    wClipValid = SubtractRgn(hrgnScrlValid, hrgnScrlValid, hrgnScrl2);
		}

		if (wClipValid != ERROR && wClipValid != NULLREGION)
		{
		    OffsetRgn(hrgnScrl2, dx, dy);
                    wClipValid = SubtractRgn(hrgnScrlValid, hrgnScrlValid, hrgnScrl2);
		}
	    }

	    if (wClipValid == ERROR)
		return ERROR;
	}

	// If he wants a rectangle but no region, use hrgnScrl2 as a temp.
	//
	if (hrgnUpdate == NULL && SELECTOROF(prcUpdate))
	    hrgnUpdate = hrgnScrl2;

	if (hrgnUpdate != NULL)
	{
	    // Update = (Src | Dst) - Valid.
	    //
	    wClip = UnionRgn(hrgnUpdate, hrgnScrlDst, hrgnScrlSrc);
	    if (wClip == ERROR)
		return wClip;

	    if (wClipValid != NULLREGION)
		wClip = SubtractRgn(hrgnUpdate, hrgnUpdate, hrgnScrlValid);

	    if (SELECTOROF(prcUpdate))
		GetRgnBox(hrgnUpdate, prcUpdate);
        }

	if (wClipValid != NULLREGION)
	{
	    // Visrgn is expected in screen coordinates: offset as appropriate.
	    //
            OffsetRgn(hrgnScrlValid, LOWORD(org), HIWORD(org));

            SaveVisRgn(hdc);
            SelectVisRgn(hdc, hrgnScrlValid);

	    // If the DC is in a funny map mode, then be sure to map from
	    // device to logical coordinates for BLT call...
	    //
            if (fLogUnits)
		DPtoLP(hdc, (LPPOINT)&rcDst, 2);

	    BitBlt(
		    hdc,
		    rcDst.left, rcDst.top,
		    rcDst.right - rcDst.left,
		    rcDst.bottom - rcDst.top,
		    hdc,
		    rcDst.left - dxLog,
		    rcDst.top - dyLog,
		    SRCCOPY);

	    RestoreVisRgn(hdc);
        }
    }

    // If necessary, convert the resultant update rect back
    // to logical coordinates.
    //
    if ((fLogUnits) && SELECTOROF(prcUpdate))
	DPtoLP(hdc, (LPPOINT)prcUpdate, 2);

    return (wClip);
}

// Get copy of true clip region and its bounds.
//
int GetTrueClipRgn(HDC hdc, HRGN hrgnClip)
{
    DWORD org;
    int code;
    HRGN hrgn;
    HRGN API GetClipRgn(HDC hdc);    // Internal GDI call

    // Compute (visrgn & cliprgn) in screen cordinates
    //
    code = CopyRgn(hrgnClip, InquireVisRgn(hdc));
    if (hrgn = GetClipRgn(hdc))
	code = IntersectRgn(hrgnClip, hrgnClip, hrgn);

    // Finally convert the result to DC coordinates
    //
    org = GetDCOrg(hdc);
    OffsetRgn(hrgnClip, -LOWORD(org), -HIWORD(org));

    return code;
}
