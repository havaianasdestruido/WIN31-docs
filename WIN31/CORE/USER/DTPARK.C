/****************************************************************************/
/*									    */
/*  DTPARK.C -                                                              */
/*									    */
/*	Parking Lot Management Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"

void FAR PASCAL PositionIconTitle(HWND, CHECKPOINT *, LPRECT);

void FAR PASCAL ParkIcon(HWND hwnd, CHECKPOINT * pcp)
/* effects: Called when minimizing a window. Parks the icon in the position
 * given in the check point stuct or calculates a new position for it. 
 */
{
    WORD          iPosition;
    RECT          rcTest;
    RECT          rcT;
    WORD          xIconPositions;
    WORD          xClient;
    WORD          yClient;
    register HWND hwndTest;
    CHECKPOINT *  pNonIconiccp;

    xClient = hwnd->hwndParent->rcClient.right-hwnd->hwndParent->rcClient.left;
    yClient = hwnd->hwndParent->rcClient.bottom-hwnd->hwndParent->rcClient.top;

    xIconPositions = max(1,xClient / rgwSysMet[SM_CXICONSPACING]);

    for (iPosition=0;;iPosition++)
      {
	/* make a rectangle representing this position
	 */
	rcTest.left = (iPosition%xIconPositions) * rgwSysMet[SM_CXICONSPACING];
	rcTest.right = rcTest.left + rgwSysMet[SM_CXICONSPACING];

        rcTest.top = yClient - rgwSysMet[SM_CYICONSPACING]*
                     (iPosition/xIconPositions + 1);
	rcTest.bottom = rcTest.top + rgwSysMet[SM_CYICONSPACING];

	/* put into screen coordinates
	 */
	OffsetRect(&rcTest,hwnd->hwndParent->rcClient.left,
			   hwnd->hwndParent->rcClient.top);

	/* look for intersections with existing iconic windows
	 */
	for (hwndTest = hwnd->hwndParent->hwndChild;
	     hwndTest;
	     hwndTest = hwndTest->hwndNext)
	  {
	    if (!TestWF(hwndTest,WFVISIBLE))
		continue;
	    if (hwndTest == hwnd)
		continue;

	    if (!TestWF(hwndTest,WFMINIMIZED))
              {
                /* This is a non-iconic window. See if it has a check point
		 * struct and find out where it would be if it were minimized.
		 * We will try not to park an icon in this spot.
		 */
                pNonIconiccp = (CHECKPOINT *)InternalGetProp(hwndTest,
                                                             PROP_CHECKPOINT,
                                                             INTERNAL_PROP);
                if (!pNonIconiccp)
   		    continue;
                if (!pNonIconiccp->fDragged || 
                    pNonIconiccp->ptMin.x == -1 ||
                    pNonIconiccp->ptMin.y == -1)
                    continue;

                rcT.left = pNonIconiccp->ptMin.x +
                           cxHalfIcon - rgwSysMet[SM_CXICONSPACING]/2;
                rcT.top  = pNonIconiccp->ptMin.y;
                rcT.right = rcT.left+rgwSysMet[SM_CXICONSPACING];
                rcT.bottom= rcT.top +rgwSysMet[SM_CYICONSPACING];

    	        OffsetRect(&rcT, 
                           hwndTest->hwndParent->rcClient.left,
		 	   hwndTest->hwndParent->rcClient.top);

                /* Deflate the rect a little to make up for errors in the user
		 * positioning things not exactly in an icon slot. 
		 */
                InflateRect(&rcT, -cxHalfIcon/2, -cyHalfIcon/2);

              }
            else
              {
                /* This is an iconic window. Find out its rectangle. 
		 */
   	        rcT.left = hwndTest->rcWindow.left + 
                           cxHalfIcon - rgwSysMet[SM_CXICONSPACING]/2;
  	        rcT.right = rcT.left + rgwSysMet[SM_CXICONSPACING];
	        rcT.top = hwndTest->rcWindow.top;
	        rcT.bottom = rcT.top + rgwSysMet[SM_CYICONSPACING];
              }

	    /* get out of loop if this icon overlaps
	     */
	    if (IntersectRect(&rcT,&rcT,&rcTest))
		break;
	  }

	/* found a position that doesn't overlap; get out of search loop
	 */
	if (!hwndTest)
	    break;
      }

    /* put into parent client coordinates
     */
    OffsetRect(&rcTest,-hwnd->hwndParent->rcClient.left,
		       -hwnd->hwndParent->rcClient.top);

    pcp->ptMin.x = rcTest.left + rgwSysMet[SM_CXICONSPACING]/2 - cxHalfIcon;
    pcp->ptMin.y = rcTest.top;
}


WORD API IArrangeIconicWindows(HWND hwnd)
/* effects: Function to arrange all icons for a particular window.  Does this
 * by Returns 0 if no icons or the height of one icon row if there are any
 * icons.
 */
{
    PBWL	   pbwl;
    PEMWP	   pemwp;
    register HWND  hwndTest;
    HWND	   hwndSort;
    register HWND *phwnd;
    HWND	  *phwndSort;
    CHECKPOINT	  *pcp;
    CHECKPOINT	  *pcpSort;
    RECT	   rc;
    int 	   xIconSlots;
    int 	   iParkTop;
    int 	   iParkBottom;
    WORD	   nIcons = 0;


    /* Create a window list of all children of hwnd */

    if ((pbwl = BuildHwndList(hwnd->hwndChild, BWL_ENUMLIST)) == NULL)
	return(0);

    /* find all icons
     */
    for (phwnd=pbwl->rghwnd; *phwnd != (HWND)1; phwnd++)
      {
	if (!(hwndTest=*phwnd) ||
	    !TestWF(hwndTest,WFVISIBLE) ||
	    hwndTest == hwndSwitch ||
	    (pcp = (CHECKPOINT *)InternalGetProp(hwndTest, PROP_CHECKPOINT, INTERNAL_PROP)) == NULL)
	  {
            /* Note, we blow off windows which don't have a check point struct
	     * so that we don't have to check for it when we make the next
	     * pass through the icon list.
	     */
	    *phwnd = NULL;
	    continue;
	  }

    if (!TestWF(hwndTest, WFMINIMIZED))
    {
        pcp->ptMin.x = pcp->ptMin.y = -1;
        *phwnd = NULL;
        continue;
    }

	/* get count of icons
	 */
	nIcons++;

	/* we will park in default position again...
	 */
	pcp->fDragged = FALSE;

	/* get the checkpoint and the park mode
	 */
	//pcp = (CHECKPOINT *)InternalGetProp(hwndTest, PROP_CHECKPOINT, INTERNAL_PROP);
	pcp->fParkAtTop = 0;

	/* ensure the original position is up to date
	 */
	pcp->ptMin.x = hwndTest->rcWindow.left
			- hwndTest->hwndParent->rcClient.left;
	pcp->ptMin.y = hwndTest->rcWindow.top
			- hwndTest->hwndParent->rcClient.top;

	/* slide the icon into the nearest row
	 */
	if (!pcp->fParkAtTop)
	    pcp->ptMin.y = hwnd->rcClient.bottom - hwnd->rcClient.top
			 - pcp->ptMin.y;

	pcp->ptMin.y = pcp->ptMin.y + rgwSysMet[SM_CYICONSPACING]/2;
	pcp->ptMin.y -= pcp->ptMin.y % rgwSysMet[SM_CYICONSPACING];

	if (!pcp->fParkAtTop)
	    pcp->ptMin.y = hwnd->rcClient.bottom - hwnd->rcClient.top
			 - pcp->ptMin.y;
      }

    if (!nIcons)
      {
	/* no icons were found... break out
	 */
	FreeHwndList(pbwl);
	return(0);
      }

    /* insertion sort of windows by y, and by x within a row.
     */
    for (phwnd=pbwl->rghwnd; *phwnd != (HWND)1; phwnd++)
      {
        /* Check for a NULL (window has gone away) */
        if (!(hwndTest = *phwnd))
	    continue;

	pcp = (CHECKPOINT *)InternalGetProp(hwndTest, PROP_CHECKPOINT, INTERNAL_PROP);

	for (phwndSort=pbwl->rghwnd; phwndSort<phwnd; phwndSort++)
	  {
	    if (!(hwndSort=*phwndSort))
		continue;

	    pcpSort = (CHECKPOINT*)InternalGetProp(hwndSort, PROP_CHECKPOINT,
						    INTERNAL_PROP);
            pcpSort->fParkAtTop = 0;

	    /* determine if this is the position in which to sort this
	     * icon
	     */
	    if (pcpSort->ptMin.y == pcp->ptMin.y
		&& pcpSort->fParkAtTop == pcp->fParkAtTop)
	      {
		/* parking in same row... sort by x position
		 */
		if (pcpSort->ptMin.x > pcp->ptMin.x)
		    break;
	      }
	    else if (pcpSort->fParkAtTop == pcp->fParkAtTop)
	      {
		/* parking in different rows
		 */
		if (pcp->fParkAtTop)
		  {
		    /* parking at top, sort by decreasing y
		     */
		    if (pcpSort->ptMin.y > pcp->ptMin.y)
			break;
		  }
		else
		  {
		    /* parking at bottom, sort by increasing y
		     */
		    if (pcpSort->ptMin.y < pcp->ptMin.y)
			break;
		  }
	      }
	    else if (pcpSort->fParkAtTop)
	      {
		/* unusual but possible... icons with different park modes.
		 * do bottom icons followed by top icons
		 */
		break;
	      }

	  }

	/* insert the window at this position by sliding
	 * the rest up.
	 */
	while (phwndSort < phwnd)
	  {
	    hwndSort = *phwndSort;
	    *phwndSort = hwndTest;
	    hwndTest = hwndSort;
	    phwndSort++;
	  }

	/* replace the window handle in the original position
	 */
	*phwnd = hwndTest;
      }

    /* now park the icons along the top or bottom of the screen, depending
     * on the park mode.
     */
    xIconSlots = (hwnd->rcClient.right - hwnd->rcClient.left) / 
                 rgwSysMet[SM_CXICONSPACING];
    if (xIconSlots < 1)
	xIconSlots = 1;

    iParkTop = iParkBottom = 0;
    for (phwnd=pbwl->rghwnd; *phwnd != (HWND)1; phwnd++)
      {
	int i;

	if (!(hwndTest=*phwnd))
	    continue;

	pcp = (CHECKPOINT*)InternalGetProp(hwndTest,PROP_CHECKPOINT, 
                                           INTERNAL_PROP);

	if (pcp->fParkAtTop)
	    i = iParkTop++;
	else
	    i = iParkBottom++;

	pcp->ptMin.y = (i/xIconSlots)*rgwSysMet[SM_CYICONSPACING];
	if (!pcp->fParkAtTop)
	    pcp->ptMin.y = hwnd->rcClient.bottom-hwnd->rcClient.top
			    - rgwSysMet[SM_CYICONSPACING] - pcp->ptMin.y;

	pcp->ptMin.x = (i%xIconSlots)*rgwSysMet[SM_CXICONSPACING] + 
                       rgwSysMet[SM_CXICONSPACING]/2 - cxHalfIcon;
      }

    pemwp = (PEMWP)BeginDeferWindowPos(2*nIcons);
    if (pemwp)
      {
	for (phwnd = pbwl->rghwnd; *phwnd != (HWND)1; phwnd++)
	{
	    /* Check for a NULL (window has gone away) */
	    if (!(hwndTest = *phwnd))
		continue;

	    pcp = (CHECKPOINT *)InternalGetProp(hwndTest, PROP_CHECKPOINT, 
						INTERNAL_PROP);

	    PositionIconTitle(NULL, pcp, &rc);

	    pemwp = (PEMWP)DeferWindowPos((HANDLE)pemwp, hwndTest, NULL,
		    pcp->ptMin.x, pcp->ptMin.y,
		    rgptMinMax[0].x, rgptMinMax[0].y,
		    SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);

            if (!pemwp)
                break;

	    if (pcp->hwndTitle)
	    {
		/* Only if the icon title exists do we position it. In low memory
		 * conditions, we may not have been able to create the icon title.
		 */
		pemwp = DeferWindowPos((HANDLE)pemwp, pcp->hwndTitle, NULL,
			rc.left, rc.top,
			rc.right, rc.bottom,
			SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);

                if (!pemwp)
                    break;
	    }
	}
        if (pemwp)
   	    EndDeferWindowPos((HANDLE)pemwp);
    }

    FreeHwndList(pbwl);
    return(nIcons);
}
