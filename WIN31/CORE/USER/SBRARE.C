/****************************************************************************/
/*									    */
/*  SBRARE.C -								    */
/*									    */
/*	Rarely Used Scroll Bar Routines 				    */
/*									    */
/****************************************************************************/

#include "user.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetScrollPos() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IGetScrollPos(hwnd, code)

register HWND hwnd;
register int code;

{
  if (CheckHwnd(hwnd))
    {
      if (code == SB_CTL)
	  return((int)(DWORD)SendMessage(hwnd, SBM_GETPOS, 0, 0L));
      else if (hwnd->rgwScroll)
	        return((hwnd->rgwScroll)[(code ? 3 : 0)]);
    }

  return(0);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ShowScrollBar() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Shows and hides standard scroll bars or scroll bar controls.  If wBar is
 * SB_HORZ, SB_VERT, or SB_BOTH, hwnd is assumed to be the handle of the window
 * which has the standard scroll bars as styles.  If wBar is SB_CTL, hwnd is
 * assumed to be the handle of the scroll bar control.
 *
 * It does not destroy hwnd->rgwScroll like SetScrollBar() does, so that the
 * app can hide a standard scroll bar and then show it, without having to reset
 * the range and thumbposition.
 */

void API IShowScrollBar(hwnd, wBar, fShow)
register HWND hwnd;
register int  wBar;		    /* SB_HORZ, SB_VERT, SB_BOTH , SB_CTL */
BOOL	      fShow;		    /* Show or Hide. */
{
    BOOL fChanged = FALSE;

    if (wBar == SB_CTL)
    {
	ShowWindow(hwnd, (fShow ? SHOW_OPENWINDOW : HIDE_WINDOW));
    }
    else
    {
	if (!fShow)
	{
	    if (wBar == SB_HORZ || wBar == SB_BOTH)
	    {
		if (TestWF(hwnd, WFHSCROLL))
		    fChanged = TRUE;
		ClrWF(hwnd, WFHSCROLL);
	    }

	    if (wBar == SB_VERT || wBar == SB_BOTH)
	    {
		if (TestWF(hwnd, WFVSCROLL))
		    fChanged = TRUE;
		ClrWF(hwnd, WFVSCROLL);
	    }
	}
	else
	{
	    if (wBar == SB_HORZ || wBar == SB_BOTH)
	    {
		if (!TestWF(hwnd, WFHSCROLL))
		    fChanged = TRUE;
		SetWF(hwnd, WFHSCROLL);
	    }

	    if (wBar == SB_VERT || wBar == SB_BOTH)
	    {
		if (!TestWF(hwnd, WFVSCROLL))
		    fChanged = TRUE;
		SetWF(hwnd, WFVSCROLL);
	    }

	    // Make sure that pwsb is initialized...
	    //
	    if (hwnd->rgwScroll == NULL)
		InitPwSB(hwnd);
	}

	// If the state changed, redraw the frame and force WM_NCPAINT
	//
	if (fChanged)
	    RedrawFrame(hwnd);
    }
}
