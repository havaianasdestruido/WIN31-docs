/****************************************************************************/
/*									    */
/*  WMGETSET.C -							    */
/*									    */
/*	Window Manager Information Routines				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  DefSetText() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Processes WM_SETTEXT messages by text-alloc'ing a string in the alternate
 * ds and setting 'hwnd->hName' to it's handle.  
 */

BOOL FAR PASCAL DefSetText(register HWND hwnd, LPCSTR lpsz)
{
  /* Free the old caption. */
  if (hwnd->hName)
      TextFree(hwnd->hName);

  if (lpsz != NULL && (lstrlen(lpsz) > 0))
    {
      hwnd->hName = TextAlloc(lpsz);
    }
  else
    {
       /* Set hName to null since the user is setting NULL/empty text for this
	* window.  
	*/
       hwnd->hName = NULL;
       return (TRUE);
    }

  return(hwnd->hName != NULL);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetBackBrush() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HBRUSH FAR PASCAL GetBackBrush(HWND hwnd)

{
  register HBRUSH hbr;
  register HBRUSH hbrt;

  /* Fill the LVB with the background color. */
  if ((hbrt = hbr = hwnd->pcls->hbrBackground) != NULL)
    {
      if ((WORD)hbr <= COLOR_ENDCOLORS+1)
	  hbr = *(((HBRUSH *)&sysClrObjects) + ((WORD)hbr)-1);

      if (hbrt != (HBRUSH)(COLOR_BACKGROUND+1))
	  UnrealizeObject(hbr);
    }
  return(hbr);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetWindowCreator() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND FAR PASCAL GetWindowCreator(hwnd)

register HWND hwnd;

{
  return(TestwndChild(hwnd) ? hwnd->hwndParent : hwnd->hwndOwner);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetTopLevelTiled() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This function returns the window handle of the top level "tiled"
 * parent/owner of the window specified.
 */

HWND FAR PASCAL GetTopLevelTiled(hwnd)

register HWND hwnd;

{
  while (TestWF(hwnd, WFCHILD) || hwnd->hwndOwner != NULL)
      hwnd = GetWindowCreator(hwnd);

  return(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TrueIconic() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL TrueIconic(hwnd)

register HWND	 hwnd;

{
  hwnd = GetTopLevelTiled(hwnd);
  return(TestWF(hwnd, WFMINIMIZED));
}
