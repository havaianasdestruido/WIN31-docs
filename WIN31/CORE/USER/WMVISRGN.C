#include "user.h"

#ifdef DISABLE
extern int dxBufferVisRgn;
extern int dyBufferVisRgn;
#endif

BOOL FAR CalcVisRgn(HRGN hrgn, HWND hwndOrg, HWND hwndClip, DWORD flags);

#ifdef DISABLE
int InternalExcludeWindowRgns(HWND hwnd, HWND hwndStop, HRGN hrgn);
#else
#define InternalExcludeWindowRgns ExcludeWindowRgns
#endif
int ExcludeWindowRgns(HWND hwnd, HWND hwndStop, HRGN hrgn);
int IntersectWindowRgn(HWND hwnd, HRGN hrgn);
int CalcWindowVisRgn(HWND hwnd, HRGN hrgn, DWORD flags);

// Resets the origin of the DC associated with *pdce.
//
void ResetOrg(DCE* pdce)
{
    int x;
    int y;

    if (pdce->flags & DCX_WINDOW)
    {
	x = pdce->hwndOrg->rcWindow.left;
	y = pdce->hwndOrg->rcWindow.top;
    }
    else
    {
	x = pdce->hwndOrg->rcClient.left;
	y = pdce->hwndOrg->rcClient.top;
    }

#ifdef DISABLE
    if (pdce->flags & DCX_MEMORY)
    {
	x += dxBufferVisRgn;
	y += dyBufferVisRgn;
    }
#endif

    SetDCOrg(pdce->hdc, x, y);
    SetBrushOrg(pdce->hdc, x, y);
}

BOOL FAR CalcVisRgn(HRGN hrgn, HWND hwndOrg, HWND hwndClip, DWORD flags)
{
    int code;

    // HACK ALERT
    // During initialization of USER, before hwndDesktop has been created,
    // GetScreenDC() gets called occasionally.	We handle that special
    // case here by computing a wide-open visrgn.
    //
    if (hwndDesktop == NULL)
    {
	SetRectRgn(hrgn, rcScreen.left, rcScreen.top, rcScreen.right, rcScreen.bottom);
	return TRUE;
    }
    Assert(hwndOrg != NULL);

    // If the window's not visible, the visrgn is empty.
    //
    if (!IsVisible(hwndOrg, (flags & DCX_WINDOW) ? FALSE : TRUE))
    {
EmptyRgn:
	SetRectRgn(hrgn, 0, 0, 0, 0);
	return FALSE;
    }

    // If LockWindowUpdate() has been called, and this window is a child
    // of the lock window, always return an empty visrgn.
    //
    if (hwndLockUpdate &&
	    !(flags & DCX_LOCKWINDOWUPDATE) && IsDescendant(hwndLockUpdate, hwndOrg))
	goto EmptyRgn;

    // Now go compute the visrgn for hwndClip.
    //
    code = CalcWindowVisRgn(hwndClip, hrgn, flags);

    if (code == ERROR || code == NULLREGION)
	return FALSE;

#ifdef DISABLE
    // If this is a memory DC, we must return the region in coordinates
    // relative to the window rectangle of the buffer bitmap.
    //
    if (flags & DCX_MEMORY)
	OffsetRgn(hrgn, dxBufferVisRgn, dyBufferVisRgn);
#endif

    return TRUE;
}

int CalcWindowVisRgn(HWND hwnd, HRGN hrgn, DWORD flags)
{
    int code;
    HWND hwndParent;
    BOOL fClipSiblings;
#ifdef DISABLE
    BOOL fHooked = IsHooked(WH_VISRGN);
#endif

    code = CalcWindowRgn(hwnd, hrgn, !(flags & DCX_WINDOW));
#ifdef RGNWINDOWS
    if (code == ERROR || code == NULLREGION)
	return code;
#endif

    if ((flags & DCX_CLIPCHILDREN) && hwnd->hwndChild)
    {
	code = InternalExcludeWindowRgns(hwnd->hwndChild, NULL, hrgn);
	if (code == ERROR || code == NULLREGION)
	    return code;
    }

    fClipSiblings = (flags & DCX_CLIPSIBLINGS) ? TRUE : FALSE;

    for (; (hwndParent = hwnd->hwndParent) != NULL; hwnd = hwndParent)
    {
	if (fClipSiblings)
	{
	    code = InternalExcludeWindowRgns(hwndParent->hwndChild, hwnd, hrgn);
	    if (code == ERROR || code == NULLREGION)
		break;
	}

#ifdef DISABLE
	if (fHooked)
	{
	    WH_VISRGN_PARAMS params;

	    params.code = VRH_INTERSECT;
	    params.hrgn = hrgn;
	    params.hwnd = hwndParent;
	    params.hwndStop = NULL;

	    code = CallVisRgnHook(&params);
	}
	else
#endif
	{
	    code = IntersectWindowRgn(hwndParent, hrgn);
	}
	if (code == ERROR || code == NULLREGION)
	    break;

	// Set this flag for next time through the loop...
	//
	fClipSiblings = TestWF(hwndParent, WFCLIPSIBLINGS);
    }
    return code;
}

// Compute the region corresponding to a given window.
//
#ifdef RGNWINDOWS
int CalcWindowRgn2(HWND hwnd, HRGN hrgn, BOOL fClient);

int CalcWindowRgn(HWND hwnd, HRGN hrgn, BOOL fClient)
{
    if (IsHooked(WH_VISRGN))
    {
	WH_VISRGN_PARAMS params;

	params.code = (fClient ? VRH_CLIENTRGN : VRH_WINDOWRGN);
	params.hrgn = hrgn;
	params.hwnd = hwnd;
	params.hwndStop = NULL;
	return CallVisRgnHook(&params);
    }
    else
    {
	return CalcWindowRgn2(hwnd, hrgn, fClient);
    }
}

int CalcWindowRgn2(HWND hwnd, HRGN hrgn, BOOL fClient)
#else
int CalcWindowRgn(HWND hwnd, HRGN hrgn, BOOL fClient)
#endif
{
    if (fClient)
    {
	SetRectRgn(hrgn,
		hwnd->rcClient.left, hwnd->rcClient.top,
		hwnd->rcClient.right, hwnd->rcClient.bottom);
    }
    else
    {
	SetRectRgn(hrgn,
		hwnd->rcWindow.left, hwnd->rcWindow.top,
		hwnd->rcWindow.right, hwnd->rcWindow.bottom);
    }
    return SIMPLEREGION;
}

#ifdef DISABLE
int InternalExcludeWindowRgns(HWND hwnd, HWND hwndStop, HRGN hrgn)
{
    if (IsHooked(WH_VISRGN))
    {
	WH_VISRGN_PARAMS params;

	params.code	= VRH_EXCLUDE;
	params.hrgn	= hrgn;
	params.hwnd	= hwnd;
	params.hwndStop = hwndStop;
	return CallVisRgnHook(&params);
    }
    else
    {
	return ExcludeWindowRgns(hwnd, hwndStop, hrgn);
    }
}
#endif

int ExcludeWindowRgns(HWND hwnd, HWND hwndStop, HRGN hrgn)
{
    int code;
    RECT rc;
    RECT rcResult;

    code = GetRgnBox(hrgn, &rc);
    for (; hwnd != NULL && hwnd != hwndStop; hwnd = hwnd->hwndNext)
    {
	if (!TestWF(hwnd, WFVISIBLE))
	    continue;

	// Don't subtract off transparent windows...
	//
	if (TestWF(hwnd, WEFTRANSPARENT))
	    continue;

	// Skip if the window rectangle doesn't intersect the
	// region's bounds.
	//
	if (!IntersectRect(&rcResult, &rc, &hwnd->rcWindow))
	    continue;

	// Subtract the window region from the region...
	//
#ifdef RGNWINDOWS
	code = CalcWindowRgn(hwnd, hrgnEWL, FALSE);
	if (code == ERROR)
	    break;

	if (code == NULLREGION)
	    continue;
#else
	CalcWindowRgn(hwnd, hrgnEWL, FALSE);
#endif

	code = SubtractRgn(hrgn, hrgn, hrgnEWL);
	if (code == ERROR || code == NULLREGION)
	    break;

	// Recompute the bounding box now that we've diddled the region...
	//
	GetRgnBox(hrgn, &rc);
    }
    return code;
}

int IntersectWindowRgn(HWND hwnd, HRGN hrgn)
{
#ifdef RGNWINDOWS
    if (CalcWindowRgn(hwnd, hrgnEWL, TRUE) == ERROR)
	return ERROR;
#else
    CalcWindowRgn(hwnd, hrgnEWL, TRUE);
#endif
    return IntersectRgn(hrgn, hrgn, hrgnEWL);
}

#ifdef DISABLE
DWORD API IDefVisRgnHook(WH_VISRGN_PARAMS FAR *params)
{
    switch (params->code)
    {
    case VRH_INTERSECT:
	return IntersectWindowRgn(params->hwnd, params->hrgn);

    case VRH_EXCLUDE:
	return ExcludeWindowRgns(params->hwnd, params->hwndStop, params->hrgn);

#ifdef RGNWINDOWS
#ifdef LATER
// BUG: Not all calls to CalcWindowRgn() check error conditions
//	properly.  This is important only for the RGNWINDOWS case,
//	where the function might fail or run out of memory.
#endif
    case VRH_CLIENTRGN:
    case VRH_WINDOWRGN:
	return CalcWindowRgn2(params->hwnd, params->hrgn,
		(params->code == VRH_CLIENTRGN);
#endif

    }
    return ERROR;
}
#endif
