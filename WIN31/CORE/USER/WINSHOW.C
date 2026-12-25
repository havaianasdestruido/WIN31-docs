/****************************************************************************/
/*									    */
/*  WINSHOW.C -								    */
/*									    */
/*	Random Routines Semi-Related to Making a Window Visible		    */
/*									    */
/****************************************************************************/

#include  "user.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetTopWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API IGetTopWindow(HWND hwnd)

{
    if (hwnd == NULL)
	return hwndDesktop->hwndChild;
    else
	return hwnd->hwndChild;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetPrevHwnd() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND GetPrevHwnd(HWND hwndList, HWND hwndFind)

{
  register HWND hwndFound;
  register HWND hwndNext;

  if (!hwndList)
      return(NULL);

  if (!hwndList->hwndParent)
      return(NULL);

  hwndNext = hwndList->hwndParent->hwndChild;
  hwndFound = NULL;

  while (hwndNext != hwndFind)
    {
      hwndFound = hwndNext;
      hwndNext = hwndNext->hwndNext;
    }

  return(hwndFound);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/


HWND API IGetWindow(register HWND hwnd, WORD cmd)

{
  switch (cmd)
    {
      case GW_HWNDNEXT:
	  return(hwnd->hwndNext);

      case GW_HWNDFIRST:
          if (GetAppCompatFlags(NULL) & GACF_IGNORETOPMOST)
              {
                  HWND hwndTemp;

                  for (hwndTemp = hwnd->hwndParent->hwndChild;
                       hwndTemp != NULL;
                       hwndTemp = hwndTemp->hwndNext) {
                       if (!TestWF(hwndTemp, WEFTOPMOST))
                           break;
                  }

                  return (hwndTemp);
              }
          else
	      return(hwnd->hwndParent->hwndChild);

      case GW_HWNDLAST:
	  return(GetPrevHwnd(hwnd, NULL));

      case GW_HWNDPREV:
	  return(GetPrevHwnd(hwnd, hwnd));

      case GW_OWNER:
	  return(hwnd->hwndOwner);

      case GW_CHILD:
	  return(hwnd->hwndChild);
    }

  /* Return failure. */
  return((HWND)FALSE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetNextWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API GetNextWindow(HWND hwnd, WORD wFlag)
{
  return(GetWindow(hwnd, wFlag));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CheckFocus() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR CheckFocus(hwnd)

register HWND hwnd;

{
  if (hwnd == hwndFocus)
    {
      /* Set focus to parent of child window. */
      if (TestwndChild(hwnd))
	  SetFocus(hwnd->hwndParent);
      else
	  SetFocus((HWND)NULL);
    }

  if (hwnd == caret.hwnd)
      DestroyCaret();
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LinkWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR LinkWindow(hwnd, hwndInsert, phwndFirst)

register HWND hwnd;
register HWND hwndInsert;
HWND	      *phwndFirst;

{
  Assert(hwnd != hwndInsert);

  if (hwndInsert == NULL)
    {
      /* We are at the top of the list. */
LinkTop:
      hwnd->hwndNext = *phwndFirst;
      *phwndFirst = hwnd;
    }
  else
    {
      if (hwndInsert == (HWND)1)
	{
	  /* Find bottom-most window. */
	  if ((hwndInsert = *phwndFirst) == NULL)
	      goto LinkTop;

	  while (hwndInsert->hwndNext != NULL)
	      hwndInsert = hwndInsert->hwndNext;
	}

      hwnd->hwndNext = hwndInsert->hwndNext;
      hwndInsert->hwndNext = hwnd;
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  UnlinkWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR UnlinkWindow(hwndUnlink, phwndFirst)

register HWND hwndUnlink;
HWND	      *phwndFirst;

{
  register HWND hwnd;

  hwnd = *phwndFirst;
  if (hwnd == hwndUnlink)
      *phwndFirst = hwndUnlink->hwndNext;
  else
    {
      while (hwnd != NULL)
	{
	  if (hwnd->hwndNext == hwndUnlink)
	      hwnd->hwndNext = hwndUnlink->hwndNext;
	  else
	      hwnd = hwnd->hwndNext;
	}
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetLastActivePopup() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API IGetLastActivePopup(register HWND hwnd)
{
    if (!hwnd->hwndLastActive)
	return hwnd;

    return hwnd->hwndLastActive;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetParent() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API IGetParent(register HWND hwnd)

{
  /* For 1.03 compatibility reasons, we should return NULL
   * for top level "tiled" windows and owner for other popups.
   * hwndOwner is set to NULL in CreateWindow for top level
   * "tiled" windows.
   */

  if (!(TestwndTiled(hwnd)))
  {
      if (TestwndChild(hwnd))
	  return(hwnd->hwndParent);
      else
	  return(hwnd->hwndOwner);
  }

  return(NULL);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  FChildVisible() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns TRUE if all the parent windows of hwnd are visible.
 * Does NOT test the state of hwnd itself.
 */

BOOL CALLBACK FChildVisible(hwnd)

register HWND hwnd;

{
  while (TestwndChild(hwnd))
    {
      if ((hwnd = hwnd->hwndParent) == NULL)
	  break;
      if (!TestWF(hwnd, WFVISIBLE))
	  return(FALSE);
    }

  return(TRUE);
}

//**************************************************************************
//
// OffsetChildren()
//
// Offsets the window and client rects of all children of hwnd.
// Also deals with the children's update regions and SPB rects.
//
void FAR OffsetChildren(register HWND hwnd, int dx, int dy, LPRECT prcHitTest)
{
    for (hwnd = hwnd->hwndChild; hwnd != NULL; hwnd = hwnd->hwndNext)
    {
	RECT rc;

	// Skip windows that don't intersect prcHitTest...
	//
	if (HIWORD(prcHitTest) && !IntersectRect(&rc, prcHitTest, &hwnd->rcWindow))
	    continue;

	hwnd->rcWindow.left   += dx;
	hwnd->rcWindow.right  += dx;
	hwnd->rcWindow.top    += dy;
	hwnd->rcWindow.bottom += dy;

	hwnd->rcClient.left   += dx;
	hwnd->rcClient.right  += dx;
	hwnd->rcClient.top    += dy;
	hwnd->rcClient.bottom += dy;

	if (hwnd->hrgnUpdate > (HRGN)1)
	    OffsetRgn(hwnd->hrgnUpdate, dx, dy);

	if (TestWF(hwnd, WFHASSPB))
	    OffsetRect(&(FindSpb(hwnd))->rc, dx, dy);

	if (hwnd->hwndChild)
	    OffsetChildren(hwnd, dx, dy, prcHitTest);
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetTopLevelWindow() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND FAR GetTopLevelWindow(hwnd)

register HWND hwnd;

{
  while (TestwndChild(hwnd))
      hwnd = hwnd->hwndParent;

  return(hwnd);
}
