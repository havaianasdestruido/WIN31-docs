/****************************************************************************/
/*   LBOXVAR.C -                                                            */
/*									    */
/*	List Box variable height owner draw routines.                       */
/****************************************************************************/
#include "user.h"
#include "lb.h"



int FAR PASCAL LBGetVariableHeightItemHeight(PLBIV plb, int itemNumber)
/* effects: Returns the height of the given item number. Assumes variable
 * height owner draw.  
 */
{
  BYTE itemHeight;
  int  offsetHeight;

  if (plb->cMac)
    {
      if (plb->fHasStrings)
          offsetHeight = plb->cMac * sizeof(lbitemrgpchData);
      else
          offsetHeight = plb->cMac * sizeof(lbODitemrgpchData);

      if (plb->wMultiple)
          offsetHeight += plb->cMac;

      offsetHeight += itemNumber;

      itemHeight = *((BYTE FAR*)MAKELP(plb->rgpch, offsetHeight));

      return((int)itemHeight);
    }

  /* Default, we return the height of the system font.  This is so we can draw
   * the focus rect even though there are no items in the listbox. 
   */
  return(cySysFontChar);
}

void FAR PASCAL LBSetVariableHeightItemHeight(plb, itemNumber, itemHeight)
register PLBIV  plb;
register int    itemNumber;
int             itemHeight;
/* effects: Sets the height of the given item number. Assumes variable height
 * owner draw, a valid item number and valid height.
 */
{
  int offsetHeight;

  if (plb->fHasStrings)
      offsetHeight = plb->cMac * sizeof(lbitemrgpchData);
  else
      offsetHeight = plb->cMac * sizeof(lbODitemrgpchData);

  if (plb->wMultiple)
      offsetHeight += plb->cMac;

  offsetHeight += itemNumber;

  *((BYTE FAR*)MAKELP(plb->rgpch, offsetHeight)) = (BYTE)itemHeight;
}


int FAR PASCAL CItemInWindowVarOwnerDraw(plb, fPartial)
register PLBIV plb;
BOOL           fPartial;

/* effects: Returns the number of items which can fit in a variable height
 * ownerdraw list box. If fDirection, then we return the number of items which
 * fit starting at iTop and going forward (for page down), otherwise, we are
 * going backwards (for page up). (Assumes var height ownerdraw) If fPartial,
 * then include the partially visible item at the bottom of the listbox.  
 */
{
  RECT	        rect;
  register int  i;
  int           clientbottom;

  GetClientRect(plb->hwndCtl, (LPRECT)&rect);
  clientbottom = rect.bottom;

  /* Find the number of var height ownerdraw items which are visible starting
   * from plb->iTop.  
   */
  for (i=plb->iTop; i<plb->cMac; i++)
     {
       /* Find out if the item is visible or not */
       if (!LBGetItemRect(plb, i, (LPRECT)&rect))
         {
           /*
	    * This is the first item which is completely invisible, so return
	    * how many items are visible.
	    */
           return(i-plb->iTop);
         }

       if (!fPartial && rect.bottom > clientbottom)
         /*
	  * If we only want fully visible items, then if this item is visible,
	  * we check if the bottom of the item is below the client rect, so we
	  * return how many are fully visible.
	  */
           return(i-plb->iTop-1);
     }

  /* All the items are visible */
  return(plb->cMac-plb->iTop);
}


int FAR PASCAL LBPage(plb, startItem, fPageForwardDirection)
register PLBIV plb;
int            startItem;
BOOL           fPageForwardDirection;
/* effects: For variable height ownerdraw listboxes, calaculates the new iTop
 * we must move to when paging (page up/down) through variable height
 * listboxes.  
 */
{
    int     i;
    int     height;
    RECT    rect;

    if (fPageForwardDirection)
    {
        /* Return the number of items visible in the listbox.  If only 0 or 1
        ** items are visible, then return the next invisible item.  This is used
        ** for paging through the items in the listbox.  
        */
        if (plb->iTop != startItem)
            /*
            ** Make the base selection the new itop if it isn't already
            */
            return(startItem);

        /* Otherwise make the last fully visible item the new itop.  
        */
        i = max(CItemInWindowVarOwnerDraw(plb, FALSE), 1);

        return(plb->iTop+i);
    }

    /* else page backwards direction. We want to find a new iTop such that the
    ** current startItem is the last item visible on the screen.  
    */

    GetClientRect(plb->hwndCtl, (LPRECT)&rect);

    /* Find the number of var height ownerdraw items which are visible starting
    ** from startItem; 
    */
    height = LBGetVariableHeightItemHeight(plb, startItem);
    for (i = startItem - 1; i >= 0; i--)
    {
        height += LBGetVariableHeightItemHeight(plb, i);

        if (height > rect.bottom)
            return((i + 1 == startItem) ? i : i + 1);
    }
    return(0);
}


int FAR PASCAL LBCalcVarITopScrollAmt(plb, iTopOld, iTopNew)
register PLBIV plb;
int            iTopOld;
int            iTopNew;
/* effects: Changing the top most item in the listbox from iTopOld to iTopNew
 * we want to calculate the number of pixels to scroll so that we minimize the
 * number of items we will redraw.  
 */
{
  RECT rc;
  RECT rcClient;

  GetClientRect(plb->hwndCtl, (LPRECT)&rcClient);

  /* Just optimize redrawing when move +/- 1 item.  We will redraw all items
   * if moving more than 1 item ahead or back. This is good enough for now.  
   */
  if (iTopOld + 1 == iTopNew)
    {
      /* We are scrolling the current iTop up off the top off the listbox so
       * return a negative number.  
       */
      LBGetItemRect(plb, iTopOld, (LPRECT)&rc);
      return(rcClient.top-rc.bottom);
    }

  if (iTopOld - 1 == iTopNew)
    {
      /* We are scrolling the current iTop down and the previous item is
       * becomming the new iTop so return a positive number.  
       */
      LBGetItemRect(plb, iTopNew, (LPRECT)&rc);
      return(-rc.top);
    }

  return(rcClient.bottom-rcClient.top);
}
