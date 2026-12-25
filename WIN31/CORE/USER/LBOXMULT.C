/****************************************************************************/
/* LBOXMULT.C                                                               */
/*									    */
/* Multi column list box routines.                                          */
/****************************************************************************/
#include "user.h"
#include "lb.h"


void FAR PASCAL LBCalcItemRowsAndColumns(plb)
register PLBIV  plb;
/* effects: Calculates the number of columns (including partially visible)
   in the listbox and calculates the number of items per column. */
{
  RECT rc;

  GetClientRect(plb->hwndCtl, (LPRECT)&rc);

  if ((rc.bottom-rc.top) && (rc.right-rc.left))
    {
      /* Only make these calculations if the width & height are positive
         values. */
      plb->itemsPerColumn = max((rc.bottom-rc.top)/plb->cyChar,1);
      plb->numberOfColumns= max((rc.right-rc.left)/plb->cxColumn,1);

        plb->cItemFullMax = plb->itemsPerColumn * plb->numberOfColumns;
      /* Adjust iTop so it's at the top of a column */
      LBMultiNewITop(plb, plb->iTop);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxCtlHScrollMultiColumn() -  				            */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL LBoxCtlHScrollMultiColumn(plb, cmd, iAmt)

register PLBIV	 plb;
int		 cmd;
int		 iAmt;

/*
 * effects: Supports horizontal scrolling of multicolumn listboxes.
 */
{
  int  iTop = plb->iTop;
  
  if (plb->cMac)
    {
      switch (cmd)
	{
	  case SB_LINEUP:
              iTop -= plb->itemsPerColumn;
	      break;

	  case SB_LINEDOWN:
              iTop += plb->itemsPerColumn;
	      break;

	  case SB_PAGEUP:
              iTop -= plb->itemsPerColumn*plb->numberOfColumns;
	      break;

	  case SB_PAGEDOWN:
              iTop += plb->itemsPerColumn*plb->numberOfColumns;
	      break;

          case SB_THUMBTRACK:
	  case SB_THUMBPOSITION:
	      iTop = MultDiv((plb->cMac-1) / plb->itemsPerColumn, 
		             iAmt,
                             100) * plb->itemsPerColumn;
	      break;

	  case SB_TOP:
              iTop = 0;
	      break;

	  case SB_BOTTOM:
              iTop = plb->cMac-1 - ((plb->cMac-1) % plb->itemsPerColumn);
	      break;

          case SB_ENDSCROLL:
              /* Note: LBSize depends on this call here!! */
              LBShowHideScrollBars(plb);
              break;
	}

      if (iTop > plb->cMac-1 - ((plb->cMac-1) % plb->itemsPerColumn))
          iTop = plb->cMac-1 - ((plb->cMac-1) % plb->itemsPerColumn);

      if (iTop < 0)
          iTop = 0;

      if (iTop != plb->iTop)
	  LBMultiNewITop(plb, iTop);
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LBMultiNewITop() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL LBMultiNewITop(plb, iTopNew)

register PLBIV plb;
register int   iTopNew;

{
   int   iAmt;
   RECT  rc;
   BOOL  fCaretOn;
   int   columnsFilled;

   if (plb->cMac)
   {
      /*
      ** Shift top item back to align it with the top of it's column
      */
      iTopNew = min( plb->cMac-1 - ((plb->cMac-1) % plb->itemsPerColumn), 
	                  max(0, iTopNew - (iTopNew % plb->itemsPerColumn))  );

      /*
      ** (Columns Filled calculations added for fix to bug #8490)
      **
      ** Compute the number of columns in the listbox that contain items
      */
      columnsFilled =   ((plb->cMac - iTopNew) + (plb->itemsPerColumn - 1))
                        / plb->itemsPerColumn;

      /*
      ** Shift top item back if there are empty columns in listbox (now only
      ** case for empty columns is when not enough items to fill listbox)
      */ 
      if (columnsFilled < plb->numberOfColumns)
         iTopNew -= min(   (plb->numberOfColumns - columnsFilled)
                           * plb->itemsPerColumn, iTopNew);
   }
   else
      iTopNew = 0;


  if (iTopNew != plb->iTop)
    {
      /* Always try to turn off caret whether or not redraw is on */
      if (fCaretOn = plb->fCaretOn)
          /* Only turn it off if it is on */
          CaretOff(plb);

      if (abs(iTopNew/plb->itemsPerColumn - plb->iTop/plb->itemsPerColumn) >
          plb->numberOfColumns)
          /* Handle scrolling a large number of columns properly so that
             we don't overflow the size of a rect. */
          iAmt = 32000;
      else
          iAmt = (plb->iTop - iTopNew)/plb->itemsPerColumn * plb->cxColumn;

      plb->iTop = iTopNew;

      /*
      ** Don't redraw the scroll bar if we have no redraw false, just update
      ** its position.
      ** (bug fix #8490 -- incorporate plb->numberOfColumns into calculations)
      */
        SetScrollPos(plb->hwndCtl, SB_HORZ,
            MultDiv(plb->iTop / plb->itemsPerColumn, 100, 
		           ((plb->cMac-1) / plb->itemsPerColumn) - (plb->numberOfColumns - 1)), 
		    plb->fRedraw);

      if (IsLBoxVisible(plb))
        {
          /* Don't allow scrolling unless redraw is on. */
          GetClientRect(plb->hwndCtl, (LPRECT)&rc);
          ScrollWindow(plb->hwndCtl, iAmt, 0, NULL, (LPRECT)&rc);
          UpdateWindow(plb->hwndCtl);
          /*
	   * Note that although we turn off the caret regardless of redraw, we
	   * only turn it on if redraw is true. Slimy thing to fixup many
	   * caret related bugs...
	   */
          if (fCaretOn)
              /*
	       * Turn the caret back on only if we turned it off. This avoids
	       * annoying caret flicker.
	       */
              CaretOn(plb);
        }
    }
}



