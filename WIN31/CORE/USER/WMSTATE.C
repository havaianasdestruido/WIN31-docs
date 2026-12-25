/*
 *  wmstate.c
 *
 *  Gets or sets the internal size and position of a window.  This
 *  consists of the normal size and position, the icon position, and
 *  the state.	Used by the shell application.
 */

#include "user.h"
#include "winmgr.h"

/**************************************************************************
 *  GetCheckpoint() -
 *
 *  Checkpoints the current window size/position and returns the checkpoint
 *  structure.
 */

CHECKPOINT * NEAR PASCAL GetCheckpoint(HWND hwnd)
{
    RECT rc;

    rc.left   = hwnd->rcWindow.left   - hwnd->hwndParent->rcClient.left;
    rc.right  = hwnd->rcWindow.right  - hwnd->hwndParent->rcClient.left;
    rc.top    = hwnd->rcWindow.top    - hwnd->hwndParent->rcClient.top;
    rc.bottom = hwnd->rcWindow.bottom - hwnd->hwndParent->rcClient.top;
    
    return CkptRestore(hwnd, rc);
}

BOOL API IGetWindowPlacement(HWND hwnd, WINDOWPLACEMENT FAR* lpp)
{
  register CHECKPOINT * pcp;

#ifdef DEBUG
      DebugFillStruct(lpp, sizeof(WINDOWPLACEMENT));
      lpp->length = sizeof(WINDOWPLACEMENT);
#endif


  /* this will set the normal or the minimize point in the checkpoint, so that
   * all elements will be up to date.
   */
  pcp = GetCheckpoint(hwnd);

  if (!pcp)
      return FALSE;

  if (TestWF(hwnd, WFMINIMIZED))
      lpp->showCmd = SW_SHOWMINIMIZED;
  else if (TestWF(hwnd, WFMAXIMIZED))
      lpp->showCmd = SW_SHOWMAXIMIZED;
  else
      lpp->showCmd = SW_SHOWNORMAL;

  lpp->ptMinPosition = pcp->ptMin;

  lpp->flags = 0;

  if (pcp->fDragged)
      lpp->flags = WPF_SETMINPOSITION;

  if (pcp->fWasMaximizedBeforeMinimized || TestWF(hwnd, WFMAXIMIZED))
      lpp->flags |= WPF_RESTORETOMAXIMIZED;

  lpp->ptMaxPosition = pcp->ptMax;

  CopyRect(&lpp->rcNormalPosition, &pcp->rcNormal);

  return TRUE;
}


/*
** ------------------------------------------------------------------
**                       |
**  CheckPlacementBounds |
**                       |
** ----------------------+ ensures that the window placement for the
**  normal window (rc), iconic window (ptMin), and maximized window
**  (ptMax) can be seen on the desktop.  If any of them are TOTALLY
**  outside the desktop bounds, they are moved FULLY in bounds
**
** ------------------------------------------------------------------
*/
void CheckPlacementBounds(LPRECT lprc, LPPOINT ptMin, LPPOINT ptMax)
{
    int xMax, yMax;
    int xIcon, yIcon;
    int sTop, sBottom, sLeft, sRight;

    /*
    ** ---------------------------------------------------------
    ** Check Normal Window Placement
    ** ---------------------------------------------------------
    */
    xMax = rgwSysMet[SM_CXSCREEN];
    yMax = rgwSysMet[SM_CYSCREEN];

    /*
    ** Possible values for these sign variables are :
    ** -1 : less than the minimum for that dimension
    **  0 : within the range for that dimension
    **  1 : more than the maximum for that dimension
    */
    sTop    = (lprc->top    < 0) ? -1 : ((lprc->top    > yMax) ? 1 : 0);
    sBottom = (lprc->bottom < 0) ? -1 : ((lprc->bottom > yMax) ? 1 : 0);
    sLeft   = (lprc->left   < 0) ? -1 : ((lprc->left   > xMax) ? 1 : 0);
    sRight  = (lprc->right  < 0) ? -1 : ((lprc->right  > xMax) ? 1 : 0);

    if ((sTop * sBottom > 0) || (sLeft * sRight > 0))
    {
        /*
        ** Window is TOTALLY outside desktop bounds;
        ** slide it FULLY into the desktop at the closest position
        */
        int size;

        if (sTop < 0)
        {
            lprc->bottom -= lprc->top;
            lprc->top     = 0;
        }
        else if (sBottom > 0)
        {
            size = lprc->bottom - lprc->top;
            lprc->top    = max(yMax - size, 0);
            lprc->bottom = lprc->top + size;
        }
     
        if (sLeft < 0)
        {
            lprc->right -= lprc->left;
            lprc->left   = 0;
        }
        else if (sRight > 0)
        {
            size = lprc->right - lprc->left;
            lprc->left  = max(xMax - size, 0);
            lprc->right = lprc->left + size;
        }
    }

    /*
    ** ---------------------------------------------------------
    ** Check Iconic Window Placement
    ** ---------------------------------------------------------
    */
    if (ptMin->x != -1)
    {
        xIcon = rgwSysMet[SM_CXICONSPACING];
        yIcon = rgwSysMet[SM_CYICONSPACING];

        sTop    = (ptMin->y         < 0) ? -1 : ((ptMin->y         > yMax) ? 1 : 0);
        sBottom = (ptMin->y + yIcon < 0) ? -1 : ((ptMin->y + yIcon > yMax) ? 1 : 0);
        sLeft   = (ptMin->x         < 0) ? -1 : ((ptMin->x         > xMax) ? 1 : 0);
        sRight  = (ptMin->x + xIcon < 0) ? -1 : ((ptMin->x + xIcon > xMax) ? 1 : 0);

        if ((sTop * sBottom > 0) || (sLeft * sRight > 0))
            // Icon is TOTALLY outside desktop bounds; repark it
            ptMin->x = ptMin->y = -1;
    }

    /*
    ** ---------------------------------------------------------
    ** Check Maximized Window Placement
    ** ---------------------------------------------------------
    */
    if ((ptMax->x != -1) && ((ptMax->x > xMax) || (ptMax->y > yMax)))
        // window is TOTALLY below beyond maximum dimensions; rezero it
        ptMax->x = ptMax->y = 0;
}



BOOL API ISetWindowPlacement(HWND hwnd, const WINDOWPLACEMENT FAR* lpp)
{
    register CHECKPOINT * pcp;
    RECT    rc;
    POINT   ptMin, ptMax;

    CopyRect(&rc, &lpp->rcNormalPosition);
    ptMin = lpp->ptMinPosition;
    ptMax = lpp->ptMaxPosition;

    if (!TestWF(hwnd, WFCHILD))
        CheckPlacementBounds(&rc, &ptMin, &ptMax);

    if (pcp = GetCheckpoint(hwnd))
    {
        /* Save settings in the checkpoint struct 
         */
        CopyRect(&pcp->rcNormal, &rc);
        pcp->ptMin = ptMin;
        pcp->ptMax = ptMax;

        if (lpp->flags & WPF_SETMINPOSITION)
            pcp->fDragged = TRUE;
        else
            pcp->fDragged = FALSE;

        pcp->fWasMaximizedBeforeMinimized = FALSE;
    }

    if (TestWF(hwnd, WFMINIMIZED))
    {
        ShowIconTitle(hwnd, FALSE);

        if ((!pcp || pcp && pcp->fDragged) && ptMin.x != -1)
            SetWindowPos(hwnd, NULL, ptMin.x, ptMin.y, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    else if (TestWF(hwnd, WFMAXIMIZED))
    {
        if (ptMax.x != -1)
            SetWindowPos(hwnd, NULL, ptMax.x, ptMax.y, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    else
    {
        SetWindowPos(hwnd, NULL, rc.left, rc.top, rc.right - rc.left,
                     rc.bottom - rc.top, SWP_NOZORDER | SWP_NOACTIVATE);
    }
  
    ShowWindow(hwnd, lpp->showCmd);

    if (TestWF(hwnd, WFMINIMIZED))
      {
        ShowIconTitle(hwnd, TRUE);

	if (pcp = GetCheckpoint(hwnd))
	{
	    /* Save settings in the checkpoint struct 
	     */
	    if (lpp->flags & WPF_SETMINPOSITION)
		pcp->fDragged = TRUE;

	    if (lpp->flags & WPF_RESTORETOMAXIMIZED)
		pcp->fWasMaximizedBeforeMinimized = TRUE;
	    else
		pcp->fWasMaximizedBeforeMinimized = FALSE;
	}
      }
    return(TRUE);
}


/**************************************************************************
 *  GetInternalWindowPos() -
 *
 *  Copies the normal window position and size and the icon position to the
 *  rect and point passed, returns the state of the window (min, max, norm)
 *
 */

WORD API GetInternalWindowPos(
    register HWND hwnd,
    LPRECT lprcWin,
    LPPOINT lpptMin)
{
    WINDOWPLACEMENT wp;

    DebugErr(DBF_ERROR, "Obsolete function GetInternalWindowPos() called");

    if (!IsWindow(hwnd) || TestWF(hwnd, WFWIN31COMPAT))
	return NULL;



    wp.length = sizeof(WINDOWPLACEMENT);

    IGetWindowPlacement(hwnd, &wp);

    /* if the user is interested in the normal size and position of the window,
     * return it in parent client coordinates.
     */
    if (lprcWin)
	CopyRect(lprcWin, &wp.rcNormalPosition);

    /* get him the minimized position as well
     */
    if (lpptMin)
	*lpptMin = wp.ptMinPosition;

    /* return the state of the window
     */
    return wp.showCmd;
}


/*****************************************************************
 *  SetInternalWindowPos()
 *
 *  Sets a window to the size, position and state it was most recently
 *  in.  Side effect (possibly bug): shows and activates the window as well.
 */

BOOL API SetInternalWindowPos(
    register HWND hwnd,
    WORD cmdShow,
    LPRECT lprcWin,
    LPPOINT lpptMin)
{
    register CHECKPOINT * pcp;

    DebugErr(DBF_ERROR, "Obsolete function SetInternalWindowPos() called");

    if (!IsWindow(hwnd) || TestWF(hwnd, WFWIN31COMPAT))
	return FALSE;

    pcp = GetCheckpoint(hwnd);

    if (!pcp)
	return FALSE;

    if (lprcWin)
      {
	CopyRect(&pcp->rcNormal,lprcWin);
      }

    if (lpptMin && (lpptMin->x != -1))
      {
	pcp->ptMin = *lpptMin;
	pcp->fDragged = TRUE;
      }
    else
      {
	pcp->ptMin.x = pcp->ptMin.y = -1;
	pcp->fDragged = FALSE;
      }

    if (TestWF(hwnd,WFMINIMIZED))
      {
	/* need to move the icon
	 */
	if (pcp->fDragged)
	    SetWindowPos(hwnd,NULL,pcp->ptMin.x,pcp->ptMin.y,0,0,
		SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
      }
    else if (!TestWF(hwnd,WFMAXIMIZED) && lprcWin)
      {
	/* need to set the size and the position
	 */
	SetWindowPos(hwnd,NULL,lprcWin->left,lprcWin->top,
	    lprcWin->right - lprcWin->left,
	    lprcWin->bottom - lprcWin->top,
	    SWP_NOZORDER);
      }

    ShowIconTitle(hwnd,FALSE);
    ShowWindow(hwnd,cmdShow);

    switch (cmdShow)
      {
    case SW_MINIMIZE:
    case SW_SHOWMINIMIZED:
    case SW_SHOWMINNOACTIVE:
	ShowIconTitle(hwnd,TRUE);
      }

    return TRUE;
}
