/****************************************************************************/
/*									    */
/*  WMTOP.C -								    */
/*									    */
/*	NextTopWindows() and Associated Routines			    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  GNT_NextTopScan() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Starting at hwnd (or hwndDesktop->hwndChild if hwnd == NULL), find
 * the next window owned by hwndOwner.
 */

HWND NEAR _fastcall GNT_NextTopScan(HWND hwnd, HWND hwndOwner)
{
    if (hwnd == NULL)
	hwnd = hwndDesktop->hwndChild;
    else
	hwnd = hwnd->hwndNext;

    for ( ; hwnd != NULL; hwnd = hwnd->hwndNext)
    {
#ifdef DBCS
	/* bypass Kanji conversion windows */
	if (TestCF(hwnd, CFKANJIWINDOW))
	    continue;
#endif
	if (hwnd->hwndOwner == hwndOwner)
	    break;
    }
    return hwnd;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  NTW_GetNextTop() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND NEAR _fastcall NTW_GetNextTop(HWND hwnd)

{
    register HWND hwndOwner;

    /* First look for any windows owned by this window
     * If that fails, then go up one level to our owner,
     * and look for next window owned by his owner.
     * This results in a depth-first ordering of the windows.
     */
    hwndOwner = hwnd;
    hwnd      = NULL;
    while (TRUE)
    {
	hwnd = GNT_NextTopScan(hwnd, hwndOwner);
	if (hwnd != NULL)
	    return(hwnd);

	hwnd = hwndOwner;
	if (hwnd == NULL)
	    break;

	hwndOwner = hwnd->hwndOwner;
    }

    // If no more windows to enumerate, return the first unowned window.
    //
    return GNT_NextTopScan(NULL, NULL);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  NTW_GetPrevTop() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND NEAR _fastcall NTW_GetPrevTop(HWND hwndCurrent)

{
    register HWND hwnd;
    register HWND hwndPrev;

    /* Starting from beginning, loop thru the windows, saving the previous
     * one, until we find the window we're currently at.
     */
    hwndPrev = NULL;
    do
    {
	hwnd = NTW_GetNextTop(hwndPrev);
	if (hwnd == hwndCurrent && hwndPrev != NULL)
	    break;

	hwndPrev = hwnd;
    }
    while (hwndPrev != NULL);

    return(hwndPrev);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  NextTopWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND FAR PASCAL NextTopWindow(hwnd, hwndSkip, fPrev, fIncludeDisabled)
register HWND hwnd;
register HWND hwndSkip;
BOOL	      fPrev;
BOOL	      fIncludeDisabled;    /* TRUE to include disabled windows */
{
    HWND hwndStart = hwnd;

    if (hwnd == NULL)
      {
	hwndStart = hwnd = NTW_GetNextTop(NULL);
	goto Loop;
      }

    while (TRUE)
    {
	hwnd = (fPrev ? NTW_GetPrevTop(hwnd) : NTW_GetNextTop(hwnd));

	// If we've cycled to where we started, couldn't find one: return NULL
	//
	if (hwnd == hwndStart)
	    break;
Loop:
	if (hwnd == hwndSkip)
	    continue;

	// Ignore invisible windows
	//
	if (!TestWF(hwnd, WFVISIBLE))
	    continue;

	// Ignore disabled windows, unless fIncludeDisabled is set.
	//
	if (TestWF(hwnd, WFDISABLED) && !fIncludeDisabled)
	    continue;

        // Ignore icon title windows
        if (hwnd->lpfnWndProc == TitleWndProc)
            continue;

	return hwnd;
    }

    return NULL;
}
