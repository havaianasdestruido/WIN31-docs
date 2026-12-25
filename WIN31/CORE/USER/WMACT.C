/****************************************************************************/
/*									    */
/*  WMACT.C -								    */
/*									    */
/*	Window Activation Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  EnableWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IEnableWindow(hwnd, fEnable)

register HWND hwnd;
BOOL	      fEnable;

{
  BOOL		fOldState;
  register BOOL fChange;
  CHECKPOINT    *pcp;

  fOldState = TestWF(hwnd, WFDISABLE);

  /* Look for the icon title associated with this window and disable/enable it
   * as necessary.  
   */
  pcp = (CHECKPOINT *)InternalGetProp(hwnd, PROP_CHECKPOINT, INTERNAL_PROP);

  if (!fEnable)
    {
      fChange = !TestWF(hwnd, WFDISABLE);
      SendMessage(hwnd, WM_CANCELMODE, 0, 0L);
      if (hwnd == hwndFocus)
	  SetFocus((HWND)NULL);
      SetWF(hwnd, WFDISABLE);
      if (pcp && pcp->hwndTitle)
          SetWF(pcp->hwndTitle, WFDISABLE);
    }
  else
    {
      fChange = TestWF(hwnd, WFDISABLE);
      ClrWF(hwnd, WFDISABLE);
      if (pcp && pcp->hwndTitle)
          ClrWF(pcp->hwndTitle, WFDISABLE);
    }

  if (fChange)
      SendMessage(hwnd, WM_ENABLE, (WPARAM)fEnable, 0L);

  return(fOldState);
}
