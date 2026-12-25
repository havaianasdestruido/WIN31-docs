/****************************************************************************/
/*									    */
/*  WMFLASH.C - 							    */
/*									    */
/*	Window Flashing Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  FlashWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IFlashWindow(register HWND hwnd, BOOL fFlash)
{
  BOOL fStatePrev;

  if (CheckHwnd(hwnd))
    {
      if (TestWF(hwnd, WFMINIMIZED))
	{
	  /* For icons, we flash the window by alternately drawing the
	   * background and painting the icon.	In this case, the window
	   * flag WFFRAMEON is set when only the background is being
	   * shown ("hidden") and clear when the icon is fully shown.
	   */
	  if (!fFlash || TestWF(hwnd, WFFRAMEON))
	    {
              RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_UPDATENOW);
	      ClrWF(hwnd, WFFRAMEON);
	    }
	  else
	    {
	      SendEraseBkgnd(hwnd, NULL, (HRGN)1);
	      SetWF(hwnd, WFFRAMEON);
	    }

	  return(TRUE);
	}
      else
	{
	  fStatePrev = TestWF(hwnd, WFFRAMEON);
	  if (hwnd != hwndAltTab)
	    {
	      SendMessage(hwnd, WM_NCACTIVATE,
			    (WPARAM)(fFlash ? !fStatePrev : (hwnd == hwndActive)), 0L);
	    }

	  return(fStatePrev);
	}
    }

  return(FALSE);
}
