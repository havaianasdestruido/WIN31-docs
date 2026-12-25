/****************************************************************************/
/*									    */
/*  WINWHERE.C -							    */
/*									    */
/*	Hit Testing Routines						    */
/*									    */
/****************************************************************************/

#include "user.h"

HWND WindowHitTest(HWND hwnd, POINT pt, int FAR* ppart);

#ifdef RGNWINDOWS
#ifdef LATER
// Move initialization of hrgnHitTest to USER initialization code
#endif

static HRGN hrgnHitTest = NULL;
#endif

/*--------------------------------------------------------------------------*/
/*									    */
/*  WindowFromPoint() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API WindowFromPoint(POINT pt)
{
    return WindowHitTest(hwndDesktop, pt, NULL);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ChildWindowFromPoint() -						    */
/*									    */
/*--------------------------------------------------------------------------*/


HWND API IChildWindowFromPoint(hwnd, pt)
register HWND hwnd;
POINT	      pt;
/* effects: Returns NULL if pt is not in parent's client area at all,
 * hwnd if point is not over any children, and a child window if it is
 * over a child.  Will return hidden and disabled windows if they are at the
 * given point.  
 */
{
    pt.x += hwnd->rcClient.left;
    pt.y += hwnd->rcClient.top;

    if (PtInRect(&hwnd->rcClient, pt))
    {
	HWND hwndChild;

#ifdef RGNWINDOWS
	if (hrgnHitTest == NULL)
          {
	    hrgnHitTest = CreateRectRgn(0, 0, 0, 0);
            SetObjectOwner(hrgnHitTest, hInstanceWin);
          }

	if (CalcWindowRgn(hwnd, hrgnHitTest, TRUE) == ERROR ||
		!PtInRegion(hrgnHitTest, pt.x, pt.y))
	    return NULL;
#endif

	for (hwndChild = hwnd->hwndChild; hwndChild; hwndChild = hwndChild->hwndNext)
	{
	    if (PtInRect(&hwndChild->rcWindow, pt)
#ifdef RGNWINDOWS
		    && CalcWindowRgn(hwndChild, hrgnHitTest, FALSE) != ERROR
		    && PtInRegion(hrgnHitTest, pt.x, pt.y)
#endif
		    )
	    {
		return hwndChild;
	    }
	}
	return hwnd;
    }
    return NULL;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  WindowHitTest() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Ignores disabled and hidden windows.
 */

HWND WindowHitTest(HWND hwnd, POINT pt, int FAR* ppart)
{
    int ht;

    /* Are we at the bottom of the window chain? */
    if (hwnd == NULL)
	return NULL;

    /* Are we looking at an hidden window? */
    if (!TestWF(hwnd, WFVISIBLE))
	return NULL;

    /* Are we barking up the wrong tree? */
    if (!PtInRect(&hwnd->rcWindow, pt))
	return NULL;

#ifdef RGNWINDOWS
    if (hrgnHitTest == NULL)
	hrgnHitTest = CreateRectRgn(0, 0, 0, 0);

    if (CalcWindowRgn(hwnd, hrgnHitTest, FALSE) == ERROR ||
	    !PtInRegion(hrgnHitTest, pt.x, pt.y))
	return NULL;
#endif

    /* Are we looking at an disabled window? */
    if (TestWF(hwnd, WFDISABLE))
    {
	if (TestwndChild(hwnd))
	{
	    return NULL;
	}
	else
	{
	    ht = HTERROR;
	    goto Exit;
	}
    }

    /* If SysModal window present and we're not in it, return an error.  Be sure
     * to assign the point to the SysModal window, so the message will be sure
     * to be removed from the queue.
     */
    if (!CheckHwndFilter(hwnd, hwndSysModal))
	hwnd = hwndSysModal;

    /* Are we on a minimized window? */
    if (TestWF(hwnd, WFMINIMIZED))
    {
	ht = HTCAPTION;
	goto Exit;			  /* Don't recurse */
    }

    /* Are we in the window's client area? */
    if (PtInRect(&hwnd->rcClient, pt)
#ifdef RGNWINDOWS
	    && CalcWindowRgn(hwnd, hrgnHitTest, TRUE) != ERROR
	    && PtInRegion(hrgnHitTest, pt.x, pt.y)
#endif
	    )
    {
	HWND hwndChild;
	HWND hwndHit;

	for (hwndChild = hwnd->hwndChild; hwndChild; hwndChild = hwndChild->hwndNext)
	{
	    if (hwndHit = WindowHitTest(hwndChild, pt, ppart))
		return hwndHit;
	}
    }

    /* If window not in same task, don't send WM_NCHITTEST */
    if (hwnd->hq != HqCurrent())
    {
	ht = HTCLIENT;
	goto Exit;
    }

    /* Send the frigging message. */
    ht = (int)(DWORD)SendMessage(hwnd, WM_NCHITTEST, 0, (LPARAM)*((LONG FAR *)&pt));

    /* If window is transparent keep enumerating. */
    if (ht == HTTRANSPARENT)
	return NULL;

Exit:
    if (SELECTOROF(ppart))
	*ppart = ht;

    return hwnd;
}
