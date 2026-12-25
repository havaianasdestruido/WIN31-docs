/****************************************************************************/
/*									    */
/*  LBOXCTL2.C -							    */
/*									    */
/*	List box handling routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "lb.h"
#ifdef PMODE
#undef PASCAL
#define PASCAL _loadds pascal
#endif
#include "userproc.h"
#ifdef PMODE
#undef PASCAL
#define PASCAL pascal
#endif

#define LB_KEYDOWN WM_USER+1
#define NOMODIFIER  0			    /* No modifier is down */
#define SHIFTDOWN   1			    /* Shift alone */
#define CTLDOWN	    2			    /* Ctl alone */
#define SHCTLDOWN   (SHIFTDOWN + CTLDOWN)   /* Ctrl + Shift */

/*--------------------------------------------------------------------------*/
/*									    */
/*  LBGetDC() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

HDC NEAR PASCAL LBGetDC(PLBIV plb)
/* effects: Returns a DC which can be used by a list box even if parentDC is
 * in effect.  
 */
{
  register HDC hdc;
  RECT	       rc;

  hdc = GetDC(plb->hwndCtl);

  if (plb->hFont)
      /* Select the user's font.  
       */
      SelectObject(hdc, plb->hFont);


  /* Set clip rectangle to rectClient */
  if (TestWF(plb->hwndCtl, WFVISIBLE))
    {
      GetClientRect(plb->hwndCtl, &rc);
      IntersectClipRect(hdc,rc.left, rc.top, rc.right, rc.bottom);
    }
  else
    {
      /* Clip out everything since lbox isnot visible. 
       */
      IntersectClipRect(hdc, 0, 0, 0, 0);
    }

  /* Set the window origin to the horizontal scroll position. This is so that
   * text can always be drawn at 0,0 and the view region will only start at
   * the horizontal scroll offset.  
   */
  SetWindowOrg(hdc, plb->xOrigin, 0);

  return(hdc);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBReleaseDC() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL LBReleaseDC(PLBIV plb, HDC hdc)
{
  if (plb->hFont)
      /* Restore the origional font */
      SelectObject(hdc, (HANDLE) hFontSys);

  ReleaseDC(plb->hwndCtl,hdc);
}


BOOL FAR PASCAL LBGetItemRect(register PLBIV	plb,
                              int		itemNumber,
                              LPRECT		lprc)
/* effects: Return the rectangle that the item will be drawn in with respect
 * to the listbox window. Returns TRUE if any portion of the item's rectangle
 * is visible (ie. in the listbox client rect) else returns FALSE.  
 */
{
    register int i;
    int           clientbottom;

    /* always allow an item number of 0 so that we can draw the caret which
    ** indicates the listbox has the focus even though it is empty. 
    */
    if (itemNumber && itemNumber >= plb->cMac)
        return (LB_ERR);

    GetClientRect(plb->hwndCtl, lprc);

    if (plb->fMultiColumn)
    {
        /* itemHeight * itemnumber mod numberItemsPerColumn */
        lprc->top       = plb->cyChar * mod(itemNumber, plb->itemsPerColumn);
        lprc->bottom = lprc->top+plb->cyChar/*+(plb->OwnerDraw ? 0 : 1)*/;
        lprc->left   = lprc->left + plb->cxColumn*
             /* Remember, this is integer division here... */
             ((itemNumber/plb->itemsPerColumn) - 
              (plb->iTop/plb->itemsPerColumn));

        lprc->right  = lprc->left + plb->cxColumn;
    }
    else if (plb->OwnerDraw == OWNERDRAWVAR)
    {
        /* Var height owner draw */
        lprc->right += plb->xOrigin;
        clientbottom = lprc->bottom;

        if (itemNumber >= plb->iTop)
        {
            for (i=plb->iTop; i<itemNumber; i++)
                lprc->top += LBGetVariableHeightItemHeight(plb, i);

            /* If item number is 0, it may be we are asking for the rect
            ** associated with a nonexistant item so that we can draw a caret
            ** indicating focus on an empty listbox. 
            */
            lprc->bottom = lprc->top+
                (itemNumber < plb->cMac ?
                LBGetVariableHeightItemHeight(plb, itemNumber) :
                plb->cyChar);
            return(lprc->top < clientbottom);
        }
        else
        {
            /* Item we want the rect of is before plb->iTop. Thus, negative
            ** offsets for the rect and it is never visible.  
            */
            for (i=itemNumber; i<plb->iTop; i++)
                lprc->top -= LBGetVariableHeightItemHeight(plb, i);

            lprc->bottom = lprc->top + LBGetVariableHeightItemHeight(plb, itemNumber);
            return(FALSE);
        }
    }
    else
    {
        /* For fixed height listboxes */
        lprc->right += plb->xOrigin;
        lprc->top    = (itemNumber - plb->iTop) * plb->cyChar;
        lprc->bottom = lprc->top + plb->cyChar;
    }

    /* returns if the item is visible or not */
    return((itemNumber >= plb->iTop) && (itemNumber < (plb->iTop + CItemInWindow(plb, TRUE))));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBDrawLBItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL LBDrawLBItem(PLBIV	plb,
                              int	i,
                              HDC	hdc,
                              LPRECT	lprect,
                              BOOL	fSelected)

{
    LPSTR   lpstr;
    DWORD   rgbSave;
    DWORD   rgbBkSave;
    int     xCoordinate;
    HBRUSH  hbrControl;

    /* If the item is selected, then fill with highlight color */
    if (fSelected)
    {
        FillRect(hdc, lprect, sysClrObjects.hbrHiliteBk);
        rgbSave = SetTextColor(hdc, sysColors.clrHiliteText);
        rgbBkSave = SetBkColor(hdc, sysColors.clrHiliteBk);
    }
    else
    {
        /*
        ** If fUseTabStops, we must fill the background, because later we use
        ** LBTabTheTextOutForWimps(), which fills the background only partially
        ** Fix for Bug #1509 -- 01/25/91 -- SANKAR --
        */
        if ((i == plb->iSelBase) || (plb->fUseTabStops))
        {
            /* Fill the rect if we are on the item with the caret otherwise we
            ** end up partially drawing over it and the next time we draw the
            ** caret we are screwed. 
            */
            if (!plb->hwndCtl->hwndParent || plb->hwndCtl->hwndParent == hwndDesktop)
                /* Hack so that combo boxes etc work properly, we will send
                ** the message to the parent stored in the plb struct instead
                ** of the real parent.
                */
                hbrControl = GetControlColor(plb->hwndParent, plb->hwndCtl, hdc, CTLCOLOR_LISTBOX);
            else
                hbrControl = GetControlBrush(plb->hwndCtl, hdc, CTLCOLOR_LISTBOX);

            FillRect(hdc, lprect, hbrControl);
        }
    }

    lpstr = GetLpszItem(plb, i);

    xCoordinate = (plb->fMultiColumn ? lprect->left : 2);
      
    if (TestWF(plb->hwndCtl, WFDISABLED) && !sysColors.clrGrayText)
        /* Note that this will never be called for ownerdraw items, so we don't
        ** have to worry about the height exceeding cyChar... 
        */
        IGrayString(hdc, NULL, (GRAYSTRINGPROC)LBGrayPrint,
            (LPARAM)(LPSTR)lpstr, (int)plb, xCoordinate, lprect->top, 
            lprect->right - lprect->left, plb->cyChar);
    else      
    {
        if (TestWF(plb->hwndCtl, WFDISABLED))
            SetTextColor(hdc, sysColors.clrGrayText);

        if (plb->fUseTabStops)
        {
            /* The background has been filled already */
            LBTabTheTextOutForWimps(plb, hdc, xCoordinate, lprect->top, lpstr);
        }
        else
        {
            WORD cLen = (WORD) lstrlen(lpstr);

            /*
            ** Use ExtTextOut (and opaque) for listboxes that support
            ** multiple selections
            */
            if (plb->fWin2App || plb->wMultiple)
                ExtTextOut(hdc, xCoordinate, lprect->top, ETO_OPAQUE,
                         lprect, lpstr, cLen, 0L);
            else if (plb->fMultiColumn)
                /*
                ** We need to clip the item text so it stays in the column
                ** bounds
                */
                ExtTextOut(hdc, xCoordinate, lprect->top, ETO_CLIPPED, lprect, lpstr, cLen, NULL);
            else
                TextOut(hdc, xCoordinate, lprect->top, lpstr, cLen);
        }
    }


    /* GetLpszitem locks the hStrings if it finds a match so we must unlock them
    ** here.  
    */
#ifndef PMODE
    GlobalUnlock(plb->hStrings);
#endif
    if (fSelected)
    {
        SetTextColor(hdc, rgbSave);
        SetBkColor(hdc, rgbBkSave);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CaretOn() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL CaretOn(PLBIV plb)
{
  RECT	       rc;
  register HDC hdc;

  if (plb->fCaret && !plb->fCaretOn && IsLBoxVisible(plb))
    {
      /* Turn the caret (located at plb->iSelBase) on */
      hdc = LBGetDC(plb);

      (void)LBGetItemRect(plb,plb->iSelBase, &rc);
      rc.right += plb->xOrigin;

      if (plb->OwnerDraw)
	{
	  /* Fill in the drawitem struct */
	  LBoxDrawItem(plb,
		       plb->iSelBase,
		       hdc,
		       ODA_FOCUS,
		       (IsSelected(plb,plb->iSelBase, HILITEONLY) ? 
				       ODS_SELECTED | ODS_FOCUS :
				       ODS_FOCUS),
		       (LPRECT)&rc);
	}
      else
	{
	  DrawFocusRect(hdc, &rc);
	}

      LBReleaseDC(plb, hdc);
      plb->fCaretOn = TRUE;
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CaretOff() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL CaretOff(PLBIV plb)

{
    RECT            rc;
    register HDC    hdc;

    if (plb->fCaret && plb->fCaretOn)
    {
        if (IsLBoxVisible(plb))
        {
            /* Turn the caret (located at plb->iSelBase) off */
            hdc = LBGetDC(plb);

            (void)LBGetItemRect(plb,plb->iSelBase, &rc);
            rc.right += plb->xOrigin;

            if (plb->OwnerDraw)
            {
                /* Fill in the drawitem struct */
                LBoxDrawItem(plb, plb->iSelBase, hdc, ODA_FOCUS,
                            (IsSelected(plb,plb->iSelBase, HILITEONLY) ?
                            ODS_SELECTED : 0), (LPRECT)&rc);
            }
            else
            {
                DrawFocusRect(hdc, (LPRECT)&rc);      
            }

            LBReleaseDC(plb, hdc);
        }
        plb->fCaretOn = FALSE;
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  IsSelected() -							    */
/*									    */
/*  wOpFlags = HILITEONLY   check only the hi-nibble(Display state only)    */
/*	     = SELONLY	    check only the lo-nibble(Selection state only)  */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL IsSelected(register PLBIV plb,
                           register int   i,
                           WORD	          wOpFlags)

{
  LPSTR lp;

  if ((WORD)i >= (WORD)plb->cMac)
      return(LB_ERR);

  if (plb->wMultiple == SINGLESEL)
      return(i == plb->iSel);
#ifdef PMODE
  lp = (LPSTR)MAKELONG(0,plb->rgpch);
#else
  lp = GlobalLock(plb->rgpch);
#endif

  lp = lp + 
       (plb->cMac * (plb->fHasStrings ? sizeof(lbitemrgpchData):
					sizeof(lbODitemrgpchData))) + i;
  i = *lp;

  if(wOpFlags == HILITEONLY)
	i >>= 4;
  else
	i &= 0x0F;  /* SELONLY */

#ifndef PMODE
  GlobalUnlock(plb->rgpch);
#endif

  return(i);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CItemInWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL CItemInWindow(register PLBIV plb, BOOL fPartial)

/* effects: Returns the number of items which can fit in a list box.  It
** includes the partially visible one at the bottom if fPartial is TRUE. For
** var height ownerdraw, return the number of items visible starting at iTop
** and going to the bottom of the client rect.    
*/
{
    RECT    rect;

    if (plb->OwnerDraw == OWNERDRAWVAR)
        return(CItemInWindowVarOwnerDraw(plb,fPartial));

    if (plb->fMultiColumn)
        return(plb->itemsPerColumn * (plb->numberOfColumns+(fPartial ? 1 : 0)));

    GetClientRect(plb->hwndCtl, &rect);
    // fPartial must be considered only if the listbox height is not an integral
    // multiple of character height.
    // A part of the fix for Bug #3727 -- 01/14/91 -- SANKAR --
    return((rect.bottom / plb->cyChar) + ((rect.bottom % plb->cyChar)? (fPartial ? 1 : 0) : 0));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxCtlScroll() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL LBoxCtlScroll(register PLBIV plb, int cmd, int iAmt)
/* effects: Handles vertical scrolling of the listbox. */
{
    register int    iTopNew;
    int             cItemPageScroll;

    if (plb->fMultiColumn)
        /* Don't allow vertical scrolling on a multicolumn list box. Needed in
        ** case app sends WM_VSCROLL messages to the listbox.
        */
        return;

    cItemPageScroll = plb->cItemFullMax;

    if (cItemPageScroll > 1)
        cItemPageScroll--;

    if (plb->cMac)
    {
        iTopNew = plb->iTop;
        switch (cmd)
        {
            case SB_LINEUP:
                iTopNew--;
                break;

            case SB_LINEDOWN:
                iTopNew++;
                break;

            case SB_PAGEUP:
                if (plb->OwnerDraw == OWNERDRAWVAR)
                    iTopNew = LBPage(plb, plb->iTop, FALSE);
                else
                    iTopNew -= cItemPageScroll;
                break;

            case SB_PAGEDOWN:
                if (plb->OwnerDraw == OWNERDRAWVAR)
                    iTopNew = LBPage(plb, plb->iTop, TRUE);
                else
                    iTopNew += cItemPageScroll;
                break;

            case SB_THUMBTRACK:
            case SB_THUMBPOSITION:
                iTopNew = max(MultDiv(plb->cMac - cItemPageScroll, iAmt, 100), 0);
                break;

            case SB_TOP:
                iTopNew = 0;
                break;

            case SB_BOTTOM:
                iTopNew = plb->cMac - 1;
                break;

            case SB_ENDSCROLL:
                CaretOff(plb);
                LBShowHideScrollBars(plb);
                CaretOn(plb);
                return;
        }
        CaretOff(plb);
        NewITop(plb, iTopNew);
        CaretOn(plb);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxCtlHScroll() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL LBoxCtlHScroll(plb, cmd, iAmt)

register PLBIV	 plb;
int		 cmd;
int		 iAmt;

/*
 * effects: Supports horizontal scrolling of listboxes.
 */
{
  int newOrigin = plb->xOrigin;
  int oldOrigin = plb->xOrigin;
  int windowWidth;
  RECT rc;
WORD cOverflow;
int pos;

  /* Update the window so that we don't run into problems with invalid 
     regions during the horizontal scroll. */
  if (cmd != SB_ENDSCROLL)
      UpdateWindow31(plb->hwndCtl);

  if (plb->fMultiColumn)
    {
      /* Handle multicolumn scrolling in a separate segment. */
      LBoxCtlHScrollMultiColumn(plb,cmd,iAmt);
      return;
    }

  GetClientRect(plb->hwndCtl, &rc);
  windowWidth = rc.right-rc.left;
  
  if (plb->cMac)
    {
      switch (cmd)
	{
	  case SB_LINEUP:
	      newOrigin -= plb->cxChar;;
	      break;

	  case SB_LINEDOWN:
	      newOrigin += plb->cxChar;;
	      break;

	  case SB_PAGEUP:
	      newOrigin -= (windowWidth/3)*2; 
	      break;

	  case SB_PAGEDOWN:
	      newOrigin += (windowWidth/3)*2;
	      break;

	  case SB_THUMBTRACK:
	  case SB_THUMBPOSITION:
	      newOrigin=MultDiv(max(plb->maxWidth-windowWidth,0), iAmt, 100);
	      break;

	  case SB_TOP:
	      newOrigin = 0;
	      break;

	  case SB_BOTTOM:
	      newOrigin = plb->maxWidth;
	      break;

          case SB_ENDSCROLL:
	        /* Draw or Remove the scroll bars as required now */
	        /* Fix for Bug #863 -- SANKAR -- 06/20/91 -- */
                /* Note: LBSize depends on this call here!! */
      	    CaretOff(plb);
	        LBShowHideScrollBars(plb);
      	    CaretOn(plb);

            return;
        }


      if (newOrigin > plb->maxWidth-windowWidth)
	  newOrigin = plb->maxWidth-windowWidth;

      if (newOrigin < 0)
	  newOrigin = 0;

      cOverflow = max((plb->maxWidth - windowWidth), 0);
        pos = (newOrigin) ? ((cOverflow) ? MultDiv(newOrigin, 100, cOverflow) : 100) : 0;
      SetScrollPos(plb->hwndCtl, SB_HORZ, pos, plb->fRedraw);

      CaretOff(plb);
      plb->xOrigin = newOrigin;
      ScrollWindow(plb->hwndCtl, 
		   oldOrigin-plb->xOrigin,
		   0,
		   NULL, &rc);

      UpdateWindow(plb->hwndCtl);
      CaretOn(plb);
    }
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxCtlPaint() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL LBoxCtlPaint(register PLBIV plb,
                              HDC	     hdc,
                              BOOL	     fErase,
                              LPRECT	     lprcBounds)

{
  register int	 i;
  RECT		 rect;
  RECT		 scratchRect;
  BOOL		 fIsSelected;
  int		 iLastItem;
  HBRUSH	 hbrLbSave=NULL;
  HBRUSH	 hbrControl;
  HANDLE	 hOldFont=NULL;
  BOOL           fCaretOn;


  /* Don't do anything if the control is not visible.  
   */
  if (!IsLBoxVisible(plb))
    {
      /* Set a null clip rect and draw the caret in its off state. We want to
       * do this so that the caret is marked as turned off BUT we don't really
       * want to draw anything otherwise parent dcs will screw us if the
       * window is just hidden. 
       */
      IntersectClipRect(hdc, 0, 0, 0, 0);
      CaretOff(plb);
      return;
    }

  if (fCaretOn = plb->fCaretOn)
      CaretOff(plb);  

   /* Set the mode to OPAQUE before getting a brush so that the app can
    * change it if it wants. (needed since the dc could be comming from
    * the app in a subclassed paint.)
    */
  SetBkMode(hdc, OPAQUE);

  if (!plb->hwndCtl->hwndParent || plb->hwndCtl->hwndParent == hwndDesktop)
      /* Hack so that combo boxes etc work properly, we will send the
       * message to the parent stored in the plb struct instead of the
       * real parent.
       */
      hbrControl = GetControlColor(plb->hwndParent, plb->hwndCtl, hdc, CTLCOLOR_LISTBOX);
  else
      hbrControl = GetControlBrush(plb->hwndCtl, hdc, CTLCOLOR_LISTBOX);

  hbrLbSave  = (HBRUSH) SelectObject(hdc, (HANDLE) hbrControl);

  /* Select the user setable font into the hdc */
  if (plb->hFont)
      /* Select the user's font and save the old one so that it can be
       * restored.
       */
      hOldFont = SelectObject(hdc, plb->hFont);

  /* In case this is a subclassed listbox, the hdc may come from the app
   * and not from LBGetDC so we have to make sure we clip to the listbox's
   * client rectangle since we are using parent DCs.
   */
  GetClientRect(plb->hwndCtl, &rect);
  IntersectClipRect(hdc,rect.left, rect.top, rect.right, rect.bottom);

  SetWindowOrg(hdc, plb->xOrigin, 0);

  /* Adjust width of client rect for scrolled amount */
  rect.right += plb->xOrigin;


    /* Get the index of the last item visible on the screen. This is also
    ** valid for var height ownerdraw.
    */
    iLastItem = min(plb->iTop + CItemInWindow(plb,TRUE), plb->cMac - 1);

  /*
  ** Fill in the background of the listbox if it's an empty listbox
  ** fix for bug #2274 -- jeffbog
  */
  if (iLastItem == -1)
     FillRect(hdc, &rect, hbrControl);

  for (i=plb->iTop; i <= iLastItem; i++)
    {
      /* Note that rect contains the clientrect from when we did the
       * GetClientRect so the width is correct. We just need to adjust the
       * top and bottom of the rectangle to the item of interest.
       */
      rect.bottom = rect.top + plb->cyChar;

      if ((WORD)i < (WORD)plb->cMac)
	{
	  if (plb->OwnerDraw == OWNERDRAWVAR || plb->fMultiColumn)
	      /*
	       * If var height, get the rectangle for the item.
	       */
	      LBGetItemRect(plb, i, &rect);


	  if (IntersectRect(&scratchRect, lprcBounds, &rect))
	    {
	      fIsSelected = IsSelected(plb, i, HILITEONLY);

	      if (plb->OwnerDraw)
		{
		  /* Fill in the drawitem struct */
		  LBoxDrawItem(plb,
			       i,
			       hdc,
			       ODA_DRAWENTIRE,
			       (fIsSelected ? ODS_SELECTED : 0),
			       (LPRECT)&rect);
		}
	      else
		{
		  LBDrawLBItem(plb, i, hdc, &rect, fIsSelected);
		}
	    }
	}

      rect.top = rect.bottom;
    }

  if (hbrLbSave)
      SelectObject(hdc, (HANDLE) hbrLbSave);

  /* Restore the font, if needed.
   */
  if (hOldFont)
      SelectObject(hdc, hOldFont);

  if (fCaretOn)
      CaretOn(plb);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ISelFromPt() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

long FAR PASCAL ISelFromPt(plb, pt)

register PLBIV plb;
POINT	       pt;
/* effects: In the loword, returns the closest item number the pt is on. The
 * high word is 0 if the point within bounds of the listbox client rect and is
 * 1 if it is outside the bounds.  This will allow us to make the invertrect
 * disappear if the mouse is outside the listbox yet we can still show the
 * outline around the item that would be selected if the mouse is brought back
 * in bounds...	 
 */
{
  RECT	       rect;
  register int y;
  WORD	       mouseHighWord=0;
  int	       iSel;

  GetClientRect(plb->hwndCtl, &rect);

  if (pt.y < 0)
      /* Mouse is out of bounds above listbox */
      return(MAKELONG(plb->iTop,1));
  else 
  if ((y = pt.y) > rect.bottom)
    {
      y = rect.bottom;
      mouseHighWord=1;
    }

  if (pt.x < 0 || pt.x > rect.right)
      mouseHighWord=1;

  /* Now we just need to check if the y mouse coordinate intersects an item's
   * rectange.	
   */
  if (plb->OwnerDraw != OWNERDRAWVAR)
    {
      if (plb->fMultiColumn)
	{
	  if (y < plb->itemsPerColumn*plb->cyChar)
	      iSel = plb->iTop+(y/plb->cyChar)+
			   (pt.x/plb->cxColumn)*plb->itemsPerColumn;
	  else
	    {
	      /* User clicked in blank space at the bottom of a column.
		 Just select the last item in the column. */
	      mouseHighWord=1;
	      iSel = plb->iTop+(plb->itemsPerColumn-1)+
			   (pt.x/plb->cxColumn)*plb->itemsPerColumn;
	    }
	}
      else
	{
	  iSel = plb->iTop + y / plb->cyChar;
	}
    }
  else
    {
      /* VarHeightOwnerdraw so we gotta do this the hardway...	Set the x
       * coordinate of the mouse down point to be inside the listbox client
       * rectangle since we no longer care about it.  This lets us use the
       * point in rect calls.  
       */
      pt.x = 8;
      pt.y = y;
      for (y=plb->iTop; y < plb->cMac; y++)
	 {
	   (void)LBGetItemRect(plb, y, (LPRECT)&rect);
	   if (PtInRect(&rect, pt))
	       return(MAKELONG(y,mouseHighWord));
	 }
      /* Point was at the empty area at the bottom of a not full listbox */
      return(MAKELONG(plb->cMac-1,mouseHighWord));
    }

  /* Check if user clicked on the blank area at the bottom of a not full list.
   * Assumes > 0 items in the listbox.	
   */
  if (iSel > plb->cMac - 1)
    {
      mouseHighWord=1;
      iSel = plb->cMac-1;
    }

  return(MAKELONG(iSel,mouseHighWord));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetSelected() -							    */
/*									    */
/*  fSelected : TRUE  if the item is to be set as selected, FALSE otherwise */
/*									    */
/*  wOpFlags : HILITEONLY = Modify only the Display state (hi-nibble)	    */
/*	       SELONLY	  = Modify only the Selection state (lo-nibble)	    */
/*	       HILITEANDSEL = Modify both of them;			    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL SetSelected(plb, i, fSelected, wOpFlags)

register PLBIV plb;
register int   i;
BOOL	       fSelected;
WORD	       wOpFlags;

/*
 * effects: This is used for button initiated changes of selection state.
 */

{
  LPSTR lp;
  BYTE	cMask;
  BYTE	cSelStatus;

  if (i >= plb->cMac)
      return;

  if (plb->wMultiple == SINGLESEL)
    {
      if (fSelected)
	  plb->iSel = i;
    }
  else
    {
      cSelStatus = (char)fSelected;
      switch(wOpFlags)
	{
	  case HILITEONLY:
		/* Mask out lo-nibble */
		cSelStatus = (BYTE) (cSelStatus << 4);
		cMask = 0x0F;
		break;
	  case SELONLY:
		/* Mask out hi-nibble */
		cMask = 0xF0;
		break;
	  case HILITEANDSEL:
		/* Mask the byte fully */
		cSelStatus |= (cSelStatus << 4);
		cMask = 0;
		break;
	}
#ifdef PMODE
      lp = (LPSTR)MAKELONG(0,plb->rgpch);
#else
      lp = GlobalLock(plb->rgpch);
#endif
      lp = lp +
	   (plb->cMac * (plb->fHasStrings ? sizeof(lbitemrgpchData):
					    sizeof(lbODitemrgpchData))) + i;
      *lp = (*lp & cMask)|cSelStatus;

#ifndef PMODE
      GlobalUnlock(plb->rgpch);
#endif
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LastFullVisible()							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL LastFullVisible(plb)

register PLBIV plb;

/* effects: Returns the last fully visible item in the listbox. This is valid
 * for ownerdraw var height and fixed height listboxes.	 
 */
{
    if (plb->OwnerDraw == OWNERDRAWVAR)
        return(plb->iTop + max(CItemInWindow(plb, FALSE) - 1, 0));
    else
        return(min(plb->iTop + plb->cItemFullMax - 1, plb->cMac - 1));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InvertLBItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL InvertLBItem(plb, i, fnewItemState)

register PLBIV plb;
int	       i;
BOOL	       fnewItemState; /* The new selection state of the item */

{
  register HDC	 hdc;
  RECT		 rect;
  BOOL		 fCaretOn;
  HBRUSH	 hbrLbSave;
  HBRUSH	 hbrControl;

    if ((i < plb->iTop) || (i >= (plb->iTop + CItemInWindow(plb, TRUE))))
        /*
        ** Don't bother inverting if the item is not visible
        */
        return;

  if (IsLBoxVisible(plb))
    {
      LBGetItemRect(plb, i, &rect);    
    
      if (fCaretOn = plb->fCaretOn)
	  /*
	   * Only turn off the caret if it is on. This avoids annoying caret
	   * flicker when nesting CaretOns and CaretOffs.
	   */
	  CaretOff(plb);

      hdc = LBGetDC(plb);

      /* Set the brush colors. Especially needed for ownerdraw but it doesn't
       * hurt to always do it...  
       */
      SetBkMode(hdc, OPAQUE);

        if (!plb->hwndCtl->hwndParent || plb->hwndCtl->hwndParent == hwndDesktop)
            /* Hack so that combo boxes etc work properly, we will send the
            ** message to the parent stored in the plb struct instead of the
            ** real parent.
            */
            hbrControl = GetControlColor(plb->hwndParent, plb->hwndCtl, hdc, CTLCOLOR_LISTBOX);
        else
            hbrControl = GetControlBrush(plb->hwndCtl, hdc, CTLCOLOR_LISTBOX);

        if (hbrControl)
            hbrLbSave = (HBRUSH) SelectObject(hdc, (HANDLE) hbrControl);

      if (!plb->OwnerDraw)
	{
	  if(!fnewItemState)
	     FillRect(hdc, &rect, hbrControl);

	  LBDrawLBItem(plb, i, hdc, &rect, fnewItemState);
	}
      else
	{
	  /* We are ownerdraw so fill in the drawitem struct and send off to
	   * the owner.	 
	   */
	  LBoxDrawItem(plb,
			   i,
			   hdc,
			   ODA_SELECT,
			   (fnewItemState ? ODS_SELECTED : 0),
			   (LPRECT)&rect);
	}

      SelectObject(hdc, (HANDLE) hbrLbSave);
      LBReleaseDC(plb, hdc);

      if (fCaretOn)
	  /* Turn the caret back on only if it was originally on.  
	   */
	  CaretOn(plb);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ResetWorld() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ResetWorld(plb, iStItem, iEndItem, fSelect)

register PLBIV plb;
int	iStItem;
int	iEndItem;
BOOL	fSelect;
/* effects: Resets everyone's selection and hilite state except items in the
 * range iStItem to iEndItem (Both inclusive).	
 */
{
  register int i;
  int	       iLastInWindow;
   BOOL  fCaretOn;

  /* If iStItem and iEndItem are not in correct order we swap them */
  if(iStItem > iEndItem)
  {
	i = iStItem;
	iStItem = iEndItem;
	iEndItem = i;
  }

  if (plb->wMultiple == SINGLESEL)
    {
      if (plb->iSel != -1 && 
	      ((plb->iSel < iStItem) || (plb -> iSel > iEndItem)))
	{
	  InvertLBItem(plb, plb->iSel, fSelect);
	  plb->iSel = -1;
	}
      return;
    }

    iLastInWindow = plb->iTop + CItemInWindow(plb, TRUE);

   if (fCaretOn = plb->fCaretOn)
      CaretOff(plb);

  for (i=0; i < plb->cMac; i++)
    {
      if ((i < iStItem || i > iEndItem) && plb->iTop <= i && 
	  i <= iLastInWindow && (fSelect != IsSelected(plb, i, HILITEONLY)))
	  /*
	   * Only invert the item if it is visible and present Selection
	   * state is different from what is required.
	   */
	  InvertLBItem(plb, i, fSelect);

      /*
       * Set all items except items in the range as unselected.
       */
      if (i < iStItem || i > iEndItem)
	  SetSelected(plb, i, fSelect, HILITEANDSEL);
    }

   if (fCaretOn)
      CaretOn(plb);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  NotifyOwner() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL NotifyOwner(plb, iEvt)

register PLBIV plb;
int	       iEvt;
{
  if (iEvt >= LBN_SETFOCUS && plb->fWin2App)
      /* Don't send new 3.0 notification codes to the 2.x apps. Excel is a
       * hose bag and can't take these because they only expect LBN_SELCHANGE
       * and LBN_DOUBLECLK msgs in their Fonts dialog box and they die if they
       * get other LBN_msgs.  
       */
      return;

  SendMessage(plb->hwndParent, WM_COMMAND, (WPARAM)(WORD)plb->hwndCtl->hMenu,
	      MAKELPARAM(plb->hwndCtl, iEvt));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetISelBase() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL SetISelBase(register PLBIV plb,
                             int	    iSel)

{
  CaretOff(plb);
  plb->iSelBase = iSel;
  CaretOn(plb);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TrackMouse() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL TrackMouse(PLBIV plb, int code, POINT pt)
{
  register int i;
  int	       j;
  int	       iSelFromPt;
  int	       iSelTemp;
  long	       mousetemp;
  BOOL	       fMouseInRect;
  RECT	       clientRect;
  WORD	       wModifiers = 0;
  BOOL	       fSelected;
  int	       trackPtRetn;

  mousetemp  = ISelFromPt(plb, pt);
  iSelFromPt = LOWORD(mousetemp);
  /*
   * If we allow the user to cancel his selection then fMouseInRect is true if
   * the mouse is in the listbox client area otherwise it is false. If we
   * don't allow the user to cancel his selection, then fMouseInRect will
   * always be true.  This allows us to implement cancelable selection
   * listboxes ie. The selection reverts to the origional one if the user
   * releases the mouse outside of the listbox.
   */
  fMouseInRect = !HIWORD(mousetemp) || !plb->pcbox;

  GetClientRect(plb->hwndCtl, &clientRect);

  switch (code)
    {
#ifdef LISTBOXES_CAN_USE_RIGHT_BUTTONS
      case WM_RBUTTONDOWN:
#endif
      case WM_LBUTTONDBLCLK:
      case WM_LBUTTONDOWN:
	  if (plb->pcbox)
	      /*
	       * If this listbox is in a combo box, set the focus to the combo
	       * box window so that the edit control/static text is also
	       * activated
	       */
	      SetFocus(plb->pcbox->editHwnd);
	  else
	    {
	      /*
	       * Get the focus if the listbox is clicked in and we don't
	       * already have the focus. If we don't have the focus after
	       * this, run away...
	       */
	      SetFocus(plb->hwndCtl);
	      if (!plb->fCaret)
		  return;
	    }

	  if (plb->fAddSelMode)
	    {
	      /* If it is in "Add" mode, quit it using shift f8 key...
	       * However, since we can't send shift key state, we have to turn
	       * this off directly... 
	       */
	      /*SendMessage(plb->hwndCtl,WM_KEYDOWN, (WORD)VK_F8, 0L);*/
	      /* Switch off the Caret blinking */
	      KillSystemTimer(plb->hwndCtl, 2);
	      /* Make sure the caret does not vanish */
	      CaretOn(plb);
	      plb->fAddSelMode = FALSE;
	    }

	  if (!plb->cMac)
	      /*
	       * Don't even bother handling the mouse if no items in the
	       * listbox since the code below assumes >0 items in the
	       * listbox.  We will just get the focus (the statement above) if
	       * we don't already have it.
	       */
	      break;
      
	  if (HIWORD(mousetemp))
	      /* Mouse down occurred in a empty spot. Just ignore it. */
	      break;


	  /* Update the window now so that we don't have any updating problems
	   * when scrolling.  
	   */
          UpdateWindow31(plb->hwndCtl);

	  plb->fDoubleClick = (code == WM_LBUTTONDBLCLK);

	  if (!plb->fDoubleClick &&
	      (trackPtRetn = (int)(DWORD)SendMessage(plb->hwndParent,WM_LBTRACKPOINT,
			     (WPARAM)iSelFromPt, MAKELPARAM(pt.x+plb->xOrigin,pt.y))))
	    {
	      /* This hack put in for the shell. Tell the shell where in the
	       * listbox the user clicked and at what item number. The shell
	       * can return 0 to continue normal mouse tracking or TRUE to
	       * abort mouse tracking. 
	       */
	      if (trackPtRetn == 2)
		{
		  /* Ignore double clicks */
		  timeDblClk = 0L;
		}
	      return;
	    }

	  
	  plb->fMouseDown = TRUE;

	  if (plb->pcbox)
	      /* Save the last selection if this is a combo box. So that it
	       * can be restored if user decides to cancel the selection by up
	       * clicking outside the listbox. 
	       */
	      plb->iLastSelection = plb->iSel;

	  /* Save for timer. */
	  plb->ptPrev = pt;

	  SetCapture(plb->hwndCtl);

	  if (plb->fDoubleClick)
	    {
	      /* Double click. Fake a button up and exit. */
	      TrackMouse(plb, WM_LBUTTONUP, pt);
	      return;
	    }

	  /* Set the system timer so that we can autoscroll if the mouse is
	   * outside the bounds of the listbox rectangle 
	   */
	  SetSystemTimer(plb->hwndCtl, 1, 400, (FARPROC)NULL);


	  if (plb->wMultiple == EXTENDEDSEL)
	      /* If extended multiselection listbox, are any modifier key 
		 pressed? */
	  {
	      if (GetKeyState(VK_SHIFT) < 0)
		  wModifiers = SHIFTDOWN;
#ifdef LISTBOXES_CAN_USE_RIGHT_BUTTONS
         if ((GetKeyState(VK_CONTROL) < 0) || (code == WM_RBUTTONDOWN))
#else
	      if (GetKeyState(VK_CONTROL) < 0)
#endif
		  wModifiers += CTLDOWN;
	      /* Please Note that (SHIFTDOWN + CTLDOWN) == (SHCTLDOWN) */
	  }


	  switch(wModifiers)
	  {
	    case NOMODIFIER:

MouseMoveHandler:

	     if (plb->iSelBase != iSelFromPt)
		  CaretOff(plb);

	      /* We only look at the mouse if the point it is pointing to is
	       * not selected.	Since we are not in ExtendedSelMode, anywhere
	       * the mouse points, we have to set the selection to that item.
	       * Hence, if the item isn't selected, it means the mouse never
	       * pointed to it before so we can select it.  We ignore already
	       * selected items so that we avoid flashing the inverted
	       * selection rectangle. Also, we could get WM_SYSTIMER simulated
	       * mouse moves which would cause flashing otherwise...  
	       */

	      iSelTemp = (fMouseInRect ? iSelFromPt : -1);

	      /* If the LB is either SingleSel or Extended multisel, clear all
	       * old selections except the new one being made. 
	       */
	      if(plb->wMultiple != MULTIPLESEL)
		  ResetWorld(plb, iSelTemp, iSelTemp, FALSE);

	      fSelected = IsSelected(plb, iSelTemp, HILITEONLY);
	      if (iSelTemp != -1)
		{
		  /* If it is MULTIPLESEL, then toggle; For others, only if 
		   * not selected already, select it.
		   */
		  if (((plb->wMultiple == MULTIPLESEL) && 
		       (code != WM_LBUTTONDBLCLK)) ||
		      !fSelected)
		    {
		      SetSelected(plb, iSelTemp, !fSelected, HILITEANDSEL);
		      /* And invert it */
		      InvertLBItem(plb, iSelTemp, !fSelected);
		      fSelected = !fSelected;  /* Set the new state */
		    }
		}
	      /* We have to set iSel in case this is a multisel lb. */
	      plb->iSel = iSelTemp;
	      /* Set the new anchor point */
	      plb->iMouseDown = iSelFromPt;
	      plb->iLastMouseMove=iSelFromPt;
	      plb->fNewItemState = fSelected;

	      break;

	   case SHIFTDOWN:
	      /* This is so that we can handle click and drag for multisel
	       * listboxes using Shift modifier key .  
	       */
	      plb->iLastMouseMove=plb->iSel=iSelFromPt;


	      /* Check if an anchor point already exists */
	      if (plb->iMouseDown == -1)
		{
		  plb->iMouseDown = iSelFromPt;

		  /* Reset all the previous selections */
		  ResetWorld(plb, plb->iMouseDown, plb->iMouseDown, FALSE);

		  /* Select the current position */
		  SetSelected(plb,plb->iMouseDown,TRUE, HILITEANDSEL);
		  InvertLBItem(plb, plb->iMouseDown, TRUE);
		}
	      else
		{
		  /* Reset all the previous selections */
		  ResetWorld(plb, plb->iMouseDown, plb->iMouseDown, FALSE);

		  /* Select all items from anchor point upto current click 
		     pt */
		  AlterHilite(plb, plb->iMouseDown, iSelFromPt, HILITE, 
						      HILITEONLY, FALSE);
		}
	      plb->fNewItemState = TRUE;
	      break;

	   case CTLDOWN:

	      /* This is so that we can handle click and drag for multisel
	       * listboxes using Control modifier key.	
	       */
	      /* Reset the anchor point to the current point */
	      plb->iMouseDown=plb->iLastMouseMove=plb->iSel=iSelFromPt;

	      /* The state we will be setting items to */
	      plb->fNewItemState = !IsSelected(plb,iSelFromPt, HILITEONLY);

	      /* Toggle the current point */
	      SetSelected(plb,iSelFromPt,plb->fNewItemState, HILITEANDSEL);
	      InvertLBItem(plb, iSelFromPt, plb->fNewItemState);

	      break;

	   case SHCTLDOWN:
	      /* This is so that we can handle click and drag for multisel
	       * listboxes using Shift and Control modifier keys.  
	       */

	      /* Preserve all the previous selections */
	      /* Deselect only the selection connected with the last 
	       * anchor point; If the last anchor point is associated with a
	       * de-selection, then do not do it */
	       if(plb->fNewItemState)
		   AlterHilite(plb, plb->iMouseDown, plb->iLastMouseMove, 
						FALSE, HILITEANDSEL, FALSE);
	      plb->iLastMouseMove=plb->iSel=iSelFromPt;


	      /* Check if an anchor point already exists */
	      if (plb->iMouseDown == -1)
		{
		  /* No existing anchor point; 
		     Make the current pt as anchor */
		    plb->iMouseDown = iSelFromPt;
		}
	      /* If one exists preserve the most recent anchor point */

	      /* The state we will be setting items to */
	      plb->fNewItemState = IsSelected(plb, plb->iMouseDown, 
					      HILITEONLY);

	      /* Select all items from anchor point upto current click pt */
	      AlterHilite(plb, plb->iMouseDown, 
			  iSelFromPt, plb->fNewItemState,
			  HILITEONLY, FALSE);
	      break;

	 }
	 /* Set the new base point (the outline frame caret). We do the check
	  * first to avoid flashing the caret unnecessarly.  
	  */
	 if (plb->iSelBase != iSelFromPt)
	     /*	Since SetISelBase always turns on the caret, we don't need to
	      * do it here...  
	      */
	     SetISelBase(plb, iSelFromPt);

	 if (code == WM_LBUTTONDOWN && TestWF(plb->hwndCtl, WEFDRAGOBJECT))
	   {
	     if (DragDetect(plb->hwndCtl, pt))
	       {
		 /* User is trying to drag object... */
		 /* Fake an up click so that the item is selected... */
		 TrackMouse(plb, WM_LBUTTONUP, pt);

		 /* Notify parent */
		 SendMessage(plb->hwndParent, 
			     WM_BEGINDRAG, 
			     (WPARAM)plb->iSelBase,
			     MAKELPARAM(plb->hwndCtl, 0));
	       }
	     else
		 TrackMouse(plb, WM_LBUTTONUP, pt);
	     return;
	   }
	 break;


      case WM_MOUSEMOVE:
	  if (!plb->fMouseDown)
	      break;

	  /* Save for timer. */
	  plb->ptPrev = pt;

	  if (pt.y < 0 || pt.y >= clientRect.bottom-1)
	    {
	      /* Reset timer interval based on distance from listbox. */
	      /* variable i is used as dy, j used as timer interval. */
	      i = pt.y < 0 ? -pt.y : pt.y /* - plb->rect.bottom*/;
	      j = 200 - ((WORD)i << 4);
	      if (j < 1)
		  j = 1;
	      SetSystemTimer(plb->hwndCtl, 1, j, (FARPROC)NULL);

	      /* Fake a scroll if possible. */
	      if (!(pt.y < 0  && plb->iTop == 0 ||
		  pt.y >= clientRect.bottom-1 && plb->iTop == plb->cMac - 1))
		  /* Then we can scroll further. */
		{
		  LBoxCtlScroll(plb, (pt.y < 0 ? SB_LINEUP : SB_LINEDOWN), 0);

		  if (pt.y < 0)
		      /* If we scroll up, set the new selection to be the top
		       * most item visible.  
		       */
		      iSelFromPt = plb->iTop;
		  else
		      /* If we scroll down, set the new selection to be the
		       * bottom most item visible.  
		       */
		      iSelFromPt = min(iSelFromPt+1, plb->cMac-1);
		}
	    }

	  switch(plb->wMultiple)
	    {
	      case SINGLESEL:
		/* If it is a single selection or plain multisel list box, */
		goto MouseMoveHandler;
		break;
	      case MULTIPLESEL:
	      case EXTENDEDSEL:
		/* Handle mouse movement with extended selection of items */
		if (plb->iSelBase != iSelFromPt)
		  {
		    SetISelBase(plb, iSelFromPt);
		    /* If this is an extended Multi sel list box, then 
		     * adjust the display of the range due to the mouse move */
		    if(plb->wMultiple == EXTENDEDSEL)
			LBBlockHilite(plb, iSelFromPt, FALSE);
		    plb->iLastMouseMove = iSelFromPt;
		  }
		break;
	    }
	  break;

#ifdef LISTBOXES_CAN_USE_RIGHT_BUTTONS
      case WM_RBUTTONUP:
#endif
      case WM_LBUTTONUP:
	  if (!plb->fMouseDown)
	      break;
	  /* If the list box is an Extended listbox, then change the select
	   * status of all items between the anchor and the last mouse
	   * position to the newItemState 
	   */
	  if(plb->wMultiple == EXTENDEDSEL)
	      AlterHilite(plb, plb->iMouseDown, plb->iLastMouseMove, 
					  plb->fNewItemState, SELONLY, FALSE);

	  if (plb->pcbox && HIWORD(mousetemp))
	    {
	      /* This is a combo box and user upclicked outside the listbox so
	       * we want to restor the original selection. 
	       */
	      if (plb->iSel >= 0)
		  InvertLBItem(plb, plb->iSel, FALSE);
	      plb->iSel = plb->iLastSelection;
	      InvertLBItem(plb, plb->iSel, TRUE);
	    }

	  /* Turn off the system timer we set up for scrolling the listbox.  
	   */
	  KillSystemTimer(plb->hwndCtl, 1);

	  plb->fMouseDown = FALSE;

	  ReleaseCapture();

#ifndef TANDYTROUBLES
	  if (plb->iSelBase < plb->iTop ||
	      plb->iSelBase > plb->iTop + CItemInWindow(plb, TRUE))
	      /* Don't scroll item as long as any part of it is visible */
#endif		      
	      InsureVisible(plb, plb->iSelBase, FALSE);

          if (plb->fNotify) {
                if (fMouseInRect) {
                    // ArtMaster needs this SELCHANGE notification now!
		    if ((plb->fDoubleClick) && !TestWF(plb->hwndCtl, WFWIN31COMPAT))
                        NotifyOwner(plb, LBN_SELCHANGE);

                    if (plb->fDoubleClick) {
                        /*
                         * It's o.k. for dialogs to exit on lbn_dblclk,
                         * so don't rip.
                         */
                        DONTREVALIDATE();
                    }

                    // Notify owner of click or double click on selection
                    NotifyOwner(plb, (plb->fDoubleClick) ? LBN_DBLCLK : LBN_SELCHANGE);
                } else  {
                    // Notify owner that the attempted selection was cancelled.
          	    NotifyOwner(plb, LBN_SELCANCEL);
                }
          }

	  break;
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  IncrementISel() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL IncrementISel(register PLBIV plb,
                              register int   iSel,
                              int	     i)

{
    /* Assumes cMac > 0, return iSel+i in range [0..cmac).  
    */
    iSel += i;

    if (iSel < 0)
        return(0);
    else if (iSel >= plb->cMac)
        return(plb->cMac - 1);

    return(iSel);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  NewITop() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL NewITop(plb, iTopNew)

register PLBIV plb;
register int   iTopNew;

{
    int     iAmt;
    RECT    rc;
    BOOL    fCaretOn;
    WORD    cOverflow;
    int     pos;

    if (plb->fMultiColumn)
    {
        LBMultiNewITop(plb, iTopNew);
        return;
    }

    cOverflow = max((plb->cMac - plb->cItemFullMax), 0);

    iTopNew = min(cOverflow, max(0, iTopNew));

    if (iTopNew != plb->iTop)
    {
        GetClientRect(plb->hwndCtl, &rc);

        /* Always try to turn off caret whether or not redraw is on */
        if (fCaretOn = plb->fCaretOn)
            /* Only turn it off if it is on */
            CaretOff(plb);

        if (plb->OwnerDraw == OWNERDRAWVAR)
            iAmt = LBCalcVarITopScrollAmt(plb, plb->iTop, iTopNew);
        else
            iAmt = (plb->iTop - iTopNew) * plb->cyChar;

        plb->iTop = iTopNew;

        pos = (plb->iTop) ? ((cOverflow) ? MultDiv(plb->iTop, 100, cOverflow) : 100) : 0;
        SetScrollPos(plb->hwndCtl, SB_VERT, pos, plb->fRedraw);

        if (IsLBoxVisible(plb))
        {
            /* Don't allow scrolling unless redraw is on. */

            ScrollWindow(plb->hwndCtl, 0, iAmt, NULL, (LPRECT)&rc);
            UpdateWindow(plb->hwndCtl);

            /* Note that although we turn off the caret regardless of redraw, we
            ** only turn it on if redraw is true. Slimy thing to fixup many
            ** caret related bugs...  
            */
            if (fCaretOn)
                /* Turn the caret back on only if we turned it off. This avoids
                ** annoying caret flicker.  
                */
                CaretOn(plb);
        }
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InsureVisible() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL InsureVisible(plb, iSel, fPartial)

register PLBIV plb;
register int   iSel;
BOOL	       fPartial; /* It is ok for the item to be partially visible */
{
    int iLastVisibleItem;

    if (iSel < plb->iTop)
        NewITop(plb, iSel);
    else 
    {
        if (fPartial)
            // 1 must be subtracted to get the last visible item
            // A part of the fix for Bug #3727 -- 01/14/91 -- SANKAR
            iLastVisibleItem = plb->iTop + CItemInWindow(plb, TRUE) - 1;
        else
            iLastVisibleItem = LastFullVisible(plb);

        if (plb->OwnerDraw != OWNERDRAWVAR)
        {
            if (iSel > iLastVisibleItem)
            {
                if (plb->fMultiColumn)
                    LBMultiNewITop(plb, 
                        ((iSel / plb->itemsPerColumn) - 
                        max(plb->numberOfColumns-1,0)) * plb->itemsPerColumn);
                else
                    NewITop(plb, max(0, iSel - iLastVisibleItem + plb->iTop));
            }
        }
        else if (iSel > iLastVisibleItem)
            NewITop(plb, LBPage(plb, iSel, FALSE));
    }
}
/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxCaretBlinker() -						    */
/*									    */
/*--------------------------------------------------------------------------*/
VOID CALLBACK LBoxCaretBlinker(hWnd, wMsg, nIDEvent, dwTime)
HWND   hWnd;
WORD   wMsg;
WORD   nIDEvent;
DWORD  dwTime;
{
   register PLBIV plb;
   plb = (PLBIV)GetWindowWord(hWnd, 0);

   /* Check if the Caret is ON, if so, switch it OFF */
   if (plb->fCaretOn)
       CaretOff(plb);
   else
       CaretOn(plb);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxCtlKeyInput() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL LBoxCtlKeyInput(register PLBIV plb,
                                 WORD	        msg,
                                 WORD	        wParam)

{
  register int i;
  int	       iNewISel;
  int	       cItemPageScroll;
  int	       iOldISelBase;
  BOOL	       fShiftDown=FALSE;
  PCBOX	       pcbox;
  BOOL	       fDropDownComboBox;
  BOOL         fExtendedUIComboBoxClosed;
  BOOL	       hScrollBar = TestWF(plb->hwndCtl,WFHSCROLL);
  WORD	       wModifiers = 0;
  BOOL	       fSelectKey = FALSE;  /* assume it is a navigation key */
  BOOL	       fNotify = FALSE;

  pcbox=plb->pcbox;


  /* Is this a dropdown style combo box/listbox ? */
  fDropDownComboBox = pcbox && 
			      (pcbox->CBoxStyle==SDROPDOWN || 
			       pcbox->CBoxStyle==SDROPDOWNLIST);
  /* Is this an extended ui combo box which is closed? 
   */
  fExtendedUIComboBoxClosed = fDropDownComboBox && pcbox->fExtendedUI &&
                              !pcbox->fLBoxVisible;

  if (plb->fMouseDown || (!plb->cMac && wParam != VK_F4))
      /* Ignore keyboard input if we are in the middle of a mouse down deal or
       * if there are no items in the listbox.	Note that we let F4's go
       * through for combo boxes so that the use can pop up and down empty
       * combo boxes.  
       */
      return;

   /* Modifiers are considered only in EXTENDED sel list boxes.	 
    */
   if (plb->wMultiple == EXTENDEDSEL)
     {
       /* If multiselection listbox, are any modifiers used ?*/
       if (GetKeyState(VK_SHIFT) < 0)
	   wModifiers = SHIFTDOWN;
       if (GetKeyState(VK_CONTROL) < 0)
	   wModifiers += CTLDOWN;
       /* Please Note that (SHIFTDOWN + CTLDOWN) == (SHCTLDOWN) */
     }

  if (msg == LB_KEYDOWN)
    {
       /* This is a listbox keydown message which means we want to go to a
	* particular item number (given by wParam) directly.  Ie. The user has
	* typed a character and we want to go to the item which starts with
	* that character.  
	*/
       iNewISel = wParam;
       goto TrackKeyDown;
    }

cItemPageScroll = plb->cItemFullMax;

if (cItemPageScroll > 1)
      cItemPageScroll--;

  if (plb->fWantKeyboardInput)
    {
      /* Note: msg must not be LB_KEYDOWN here or we'll be in trouble...*/
      iNewISel = (WORD)(DWORD)SendMessage(plb->hwndParent,
				   WM_VKEYTOITEM,
				   (WPARAM)wParam,
				   MAKELPARAM(plb->hwndCtl, plb->iSelBase));
      if (iNewISel == -2)
	  /* Don't move the selection... */
	  return;
      if (iNewISel != -1)
	  /* Jump directly to the item provided by the app */
	  goto TrackKeyDown;

      /* else do default processing of the character. */
    }


  switch (wParam)
    {
      case VERKEY_BACKSLASH:   /* '\' character; No VK_* available for this */
	/* Check if this is CONTROL-\ ; If so Deselect all items */
	if ((wModifiers & CTLDOWN) && (plb -> wMultiple != SINGLESEL))
	  {
	    CaretOff(plb);
	    ResetWorld(plb, plb->iSelBase, plb->iSelBase, FALSE);
	    /* And select the current item */
	    SetSelected(plb,plb->iSelBase,TRUE, HILITEANDSEL);
	    InvertLBItem(plb,plb->iSelBase,TRUE);
	    CaretOn(plb); 
	    NotifyOwner(plb, LBN_SELCHANGE);
	  }
	return;
	break;

      case VK_DIVIDE:		/* '/' character on enhanced keyboard */
      case VERKEY_SLASH:	/* '/' character;NO VK_* available for this */

	/* Check if this is CONTROL-/ ; If so select all items */
	if ((wModifiers & CTLDOWN) && (plb -> wMultiple != SINGLESEL))
	  {
	    CaretOff(plb);		
	    ResetWorld(plb, -1, -1, TRUE);
	    CaretOn(plb);	    
	    NotifyOwner(plb, LBN_SELCHANGE);
	  }
	return;
	break;


      case VK_F8:
	/* The "Add" mode is possible only in Multiselection listboxes... Get
	 * into it via SHIFT-F8... (Yes, sometimes these UI people are sillier
	 * than your "typical dumb user"...)  
	 */
	if (plb -> wMultiple != SINGLESEL && wModifiers == SHIFTDOWN)
	  {
	    /* We have to make the caret blink! Do something... */
	    if (plb->fAddSelMode)
	      {
		/* Switch off the Caret blinking */
		KillSystemTimer(plb->hwndCtl, 2);
		/* Make sure the caret does not vanish */
		CaretOn(plb);
	      }
	    else
		/* Create a timer to make the caret blink */
		SetSystemTimer(plb->hwndCtl, 2, caret.cmsBlink, LBoxCaretBlinker);

	    /* Toggle the Add mode flag */
	    plb->fAddSelMode = !plb->fAddSelMode;
	  }
	return;

      case VK_SPACE:   /* Selection key is space */
	  i = 0;
	  fSelectKey = TRUE;
	  break;

      case VK_PRIOR:
          if (fExtendedUIComboBoxClosed)
              /* Disable movement keys for TandyT. 
	       */
              return;

	  if (plb->OwnerDraw == OWNERDRAWVAR)
	      i = LBPage(plb,plb->iSelBase,FALSE)-plb->iSelBase;
	  else
	      i = -cItemPageScroll;
	  break;

      case VK_NEXT:
          if (fExtendedUIComboBoxClosed)
              /* Disable movement keys for TandyT. 
	       */
              return;

	  if (plb->OwnerDraw == OWNERDRAWVAR)
	      i = LBPage(plb,plb->iSelBase,TRUE)-plb->iSelBase;
	  else
	      i = cItemPageScroll;
	  break;

      case VK_HOME:
          if (fExtendedUIComboBoxClosed)
              /* Disable movement keys for TandyT. 
	       */
              return;

	  i = -30000;	  /* A very big negative number */
	  break;

      case VK_END:
          if (fExtendedUIComboBoxClosed)
              /* Disable movement keys for TandyT. 
	       */
              return;

	  i = 30000;	  /* A very big positive number */
	  break;

      case VK_LEFT:
	  if (plb->fMultiColumn)
	    { 
	      if (plb->iSelBase / plb->itemsPerColumn == 0)
		  i = 0;
	      else
		  i = -plb->itemsPerColumn;
	      break;
	    }

	  if (hScrollBar)
	      goto HandleHScrolling;
	  else
	      /* Fall through and handle this as if the up arrow was pressed. 
	       */
	      wParam = VK_UP;

      case VK_UP:
          if (fExtendedUIComboBoxClosed)
              /* Disable movement keys for TandyT. 
	       */
              return;

	  i = -1;
	  break;

      case VK_RIGHT:
	  if (plb->fMultiColumn)
	    { 
	      if (plb->iSelBase / plb->itemsPerColumn ==
		  plb->cMac / plb->itemsPerColumn)
		  i = 0;
	      else
		  i = plb->itemsPerColumn;
	      break;
	    }
	  if (hScrollBar)
	    {
HandleHScrolling:
	      PostMessage(plb->hwndCtl, WM_HSCROLL, 
			  (WPARAM)(wParam == VK_RIGHT ? SB_LINEDOWN : SB_LINEUP), 0L);
	      return;
	    }
	  else
	      /* Fall through and handle this as if the down arrow was
	       * pressed. 
	       */
	      wParam = VK_DOWN;

      case VK_DOWN:
          if (fExtendedUIComboBoxClosed)
            {
              /* If the combo box is closed, down arrow should open it.
	       */
              if (!pcbox->fLBoxVisible)
		  /* If the listbox isn't visible, just show it 
		   */
		  CBShowListBoxWindow(pcbox);
              return;
            }

	  i = 1;
	  break;

      case VK_F4:
	  if (fDropDownComboBox && !pcbox->fExtendedUI) 
	    {
	      /* If we are a dropdown combo box/listbox we want to process
	       * this key. BUT for TandtT, we don't do anything on VK_F4 if we
	       * are in extended ui mode.
	       */
	      if (!pcbox->fLBoxVisible)
		  /* If the listbox isn't visible, just show it */
		  CBShowListBoxWindow(pcbox);
	      else
		{
		  /* Ok, the listbox is visible.  So hide the listbox window.
		   */
		  CBHideListBoxWindow(pcbox, TRUE, TRUE);
		}
	      return;
	    }
	  /* else FALL THROUGH to the return */

      default:
	   return;
    }

  /* Find out what the new selection should be */
  iNewISel = IncrementISel(plb, plb->iSelBase, i);


  if (plb->wMultiple == SINGLESEL) 
    {
      if (plb->iSel == iNewISel)
	  /* If we are single selection and the keystroke is moving us to an
	   * item which is already selected, we don't have to do anything... 
	   */
	  return;

      if ((wParam == VK_UP || wParam == VK_DOWN) &&
	  !IsSelected(plb, plb->iSelBase, HILITEONLY))
	  /* If the caret is on an unselected item and the user just hits the
	   * up or down arrow key (ie. with no shift or ctrl modifications),
	   * then we will just select the item the cursor is at.  This is
	   * needed for proper behavior in combo boxes but do we always want
	   * to run this code???  Note that this is only used in single
	   * selection list boxes since it doesn't make sense in the
	   * multiselection case.  Note that an LB_KEYDOWN message must not be
	   * checked here because the wParam will be an item number not a
	   * VK_and we will goof. Thus, trackkeydown label is below this to
	   * fix a bug caused by it being above this...	 
	   */
	  iNewISel = plb->iSelBase;
    }

TrackKeyDown:

  /* Save the old base in case it's needed for extended sel in multilistboxes 
   */
  iOldISelBase = plb->iSelBase; 
  SetISelBase(plb, iNewISel);

  CaretOff(plb);

  fNotify = FALSE;

	switch(wModifiers)
	{
	  case NOMODIFIER:
	  case CTLDOWN:
		/* Check if this is in ADD mode */
		if ((plb->fAddSelMode) || (plb->wMultiple == MULTIPLESEL))
		  {
		    /* Preserve all pre-exisiting selections */
		    if(fSelectKey)
		    {
			/* Toggle the selection state of the current item */
			plb->fNewItemState = 
				!IsSelected(plb, iNewISel, SELONLY);
			SetSelected(plb, iNewISel, plb->fNewItemState, 
				    HILITEANDSEL);
			InvertLBItem(plb, iNewISel, plb->fNewItemState);
			fNotify = TRUE;

			/* Set the anchor point at the current location */
			plb -> iLastMouseMove = plb -> iMouseDown = iNewISel;
		    }
		  }
		else
		  {
		    /* We are NOT in ADD mode */
		    /* Remove all existing selections except iNewISel, to 
		     * avoid flickering.
		     */
		    ResetWorld(plb, iNewISel, iNewISel, FALSE);
		    
		    /* Select the current item */
		    SetSelected(plb, iNewISel, TRUE, HILITEANDSEL);
		    InvertLBItem(plb, iNewISel, TRUE);
		    fNotify = TRUE;

		    /* Set the anchor point at the current location */
		    plb->iLastMouseMove = plb->iMouseDown = iNewISel;
		  }
		break;

	  case SHIFTDOWN:
	  case SHCTLDOWN:
		/* Check if iMouseDown is un-initialised */
		if (plb->iMouseDown == -1)
		    plb->iMouseDown = iNewISel;
		if (plb->iLastMouseMove == -1)
		    plb->iLastMouseMove = iNewISel;

		/* Check if we are in ADD mode */
		if (plb -> fAddSelMode)
		  {
		    /* Preserve all the pre-existing selections except the
		     * ones connected with the last anchor point; If the last
		     * Preserve all the previous selections 
		     */
		    /* Deselect only the selection connected with the last
		     * anchor point; If the last anchor point is associated
		     * with de-selection, then do not do it 
		     */

		    if(!plb->fNewItemState)
			 plb->iLastMouseMove = plb->iMouseDown;

		    /* We haven't done anything here because, LBBlockHilite()
		     * will take care of wiping out the selection between
		     * Anchor point and iLastMouseMove and select the block
		     * between anchor point and current cursor location 
		     */
		  }
		else
		  {
		    /* We are not in ADD mode */
		    /* Remove all selections except between the anchor point
		     * and last mouse move because it will be taken care of in
		     * LBBlockHilite
		     */
		    ResetWorld(plb, plb->iMouseDown, 
			       plb->iLastMouseMove, FALSE);
		  }
		
		/* LBBlockHilite takes care to deselect the block between
		 * the anchor point and iLastMouseMove and select the block
		 * between the anchor point and the current cursor location
		 */
		/* Toggle all items to the same selection state as the item
		 * item at the anchor point) from the anchor point to the 
		 * current cursor location.
		 */
		plb->fNewItemState = IsSelected(plb, plb->iMouseDown, SELONLY);
		LBBlockHilite(plb, iNewISel, TRUE);

		plb->iLastMouseMove = iNewISel;
		fNotify = TRUE;
		/* Preserve the existing anchor point */
		break;
	}
	/* Move the cursor to the new location */
	InsureVisible(plb, iNewISel, FALSE);
    LBShowHideScrollBars(plb);

  CaretOn(plb);

  /* Should we notify our parent? */
  if (plb->fNotify)
    {
      if (fDropDownComboBox && pcbox->fLBoxVisible)
	{
	  /* If we are in a drop down combo box/listbox and the listbox is
	   * visible, we need to set the fKeyboardSelInListBox bit so that the
	   * combo box code knows not to hide the listbox since the selchange
	   * message is caused by the user keyboarding through...
	   */
	  pcbox->fKeyboardSelInListBox = 1;
	}
      NotifyOwner(plb, LBN_SELCHANGE);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  Compare() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL Compare(LPSTR lpstr1, LPSTR lpstr2)
/* effects: Compares two strings ignoring case.
 */
{
  char ch1[2];
  char ch2[2];
  int  strsort;
#ifdef DBCS
  int  leadbyte = 0;
#endif

  ch1[0]=1;
  ch1[1]=0;
  ch2[0]=1;
  ch2[1]=0;

  while (*ch1==*ch2)
    {
      if (*ch1 == 0)
	  return(*ch2 ? GT : EQ);
      *ch1 = *lpstr1++;
      *ch2 = *lpstr2++;
#ifdef DBCS
      if (leadbyte) {
          leadbyte = 0;  // no case conversion if a char is 2nd byte of DBC
      } else {
          if (*ch1==*ch2 && IsDBCSLeadByte(*ch1)) {
              leadbyte = 1;
          } else {
              AnsiUpperBuff((LPSTR)ch1,1);
              AnsiUpperBuff((LPSTR)ch2,1);
          }
      }
#else
      AnsiUpperBuff((LPSTR)ch1,1);
      AnsiUpperBuff((LPSTR)ch2,1);
#endif
    }

  if (*ch1 == 0)
      return(PREFIX);

  strsort = lstrcmpi((LPSTR)ch1,(LPSTR)ch2);
  if (strsort == -1)
      return(LT);
  else 
  if (strsort == 1)
      return(GT);
  else
      return(EQ);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  FindString() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL FindString(register PLBIV plb,
                           LPSTR	  lpstr,
                           int	          iStart,
                           int	          code,
                           BOOL	          fWrap)

/* effects: Scans through the strings in the listbox looking for a match with
 * lpstr. For OWNERDRAW listboxes without strings and without the sort style,
 * we try to match the long app supplied values.  
 */
{
  /* Search for values <= than code, e.g. LT means LT and PREFIX
   * iStart == -1 means start from beginning, else start looking at iStart+1
   * assumes cMac > 0.
   */
  register int	    i;
  int		    iStop;	    /* Look at iStop iff fWrap. */
  BYTE *FAR	    *lprgpch;
  WORD		    wSegHStr;
  int		    sortResult;
  COMPAREITEMSTRUCT cis;
  LPSTR		    listboxString;

  if (plb->fHasStrings && (!lpstr || !*lpstr))
      return (-1);

  if ((i = iStart + 1) >= plb->cMac)
      i = (fWrap ? 0 : plb->cMac -1);

  iStop = (fWrap ? i : 0);

  if ((iStart >= plb->cMac - 1 && !fWrap) || (plb->cMac < 1))
      /* If at end and no wrap, stop right away. */
      return(-1);

#ifdef PMODE
  lprgpch = (BYTE * FAR *)MAKELONG(0,plb->rgpch);
#else
  lprgpch = (BYTE * FAR *)GlobalLock(plb->rgpch);
#endif

  if (plb->fHasStrings)
    {
#ifdef PMODE
      wSegHStr = (WORD) plb->hStrings;
#else
      wSegHStr = HIWORD(GlobalLock(plb->hStrings));
#endif
    }

  do
    {
      if (plb->fHasStrings)
	{
	  /*
	   * Searching for string matches.
	   */
	  listboxString = 
		(LPSTR)MAKELONG(((lplbitemrgpchData)lprgpch)[i].stringoffset,
				wSegHStr);
	  if (code == PREFIX && 
	      listboxString && 
	      *lpstr != '[' &&
	      *listboxString == '[')
	    {
	      /* If we are looking for a prefix string and the first items
		 in this string are [- then we ignore them.  This is so
		 that in a directory listbox, the user can goto drives
		 by selecting the drive letter. */
	      listboxString ++;
	      if (*listboxString == '-')
		  listboxString ++;
	    }

	  if (Compare((LPSTR)lpstr, listboxString) <= code)
	      goto FoundIt;
	}
      else
	{
	  if (plb->fSort)
	    {
	      /* Send compare item messages to the parent for sorting */
	      cis.CtlType   = ODT_LISTBOX;
	      cis.CtlID	    = (WORD) plb->hwndCtl->hMenu;
	      cis.hwndItem  = plb->hwndCtl;
	      cis.itemID1   = -1;
	      cis.itemData1 = (DWORD)lpstr;
	      cis.itemID2   = i;
	      cis.itemData2 = ((long FAR *)lprgpch)[i];
	      sortResult = (int)(DWORD)SendMessage(plb->hwndParent,
				       WM_COMPAREITEM,
				       (WPARAM)cis.CtlID,
				       (LPARAM)(LPCOMPAREITEMSTRUCT)&cis);
	      if (sortResult == -1)
		  sortResult = LT;
	      else
	      if (sortResult == 1)
		  sortResult = GT;
	      else
		  sortResult = EQ;
	      if (sortResult <= code)
		  goto FoundIt;
	    }
	  else
	    {
	      /* Searching for app supplied long data matches. */
	      if ((long)lpstr == ((long FAR *)lprgpch)[i])
		  goto FoundIt;
	    }
	}

      if (++i == plb->cMac)
	  i = 0;
    }
  while (i != iStop);

  i = -1;

FoundIt:
#ifndef PMODE
  GlobalUnlock(plb->rgpch);
  if (plb->fHasStrings)
      GlobalUnlock(plb->hStrings);
#endif

  return(i);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxCtlCharInput() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL LBoxCtlCharInput(register PLBIV plb,
                                  WORD	         inputChar)

{
  register int iSel;
  char	       rgch[4];
  BOOL	       fShift;
  BOOL	       fControl;

  if (plb->cMac == 0 || plb->fMouseDown)
      /*
       * Get out if we are in the middle of mouse routines or if we have no
       * items in the listbox, we just return without doing anything.
       */
      return;

  fShift   = (GetKeyState(VK_SHIFT) < 0);
  fControl = (GetKeyState(VK_CONTROL) < 0);

  switch(inputChar)
  {
    case VK_SPACE:
	break;

    default:

     if (plb->fHasStrings)
       {
	 /* Move selection to first item beginning with the character the
	  * user typed. We don't want do this if we are using owner draw.  
	  */

	 /* Undo CONTROL-char to char. */
	 if (fControl && (inputChar < 0x20))
	     inputChar += 0x40;

#if defined(JAPAN) || defined(TAIWAN)
	/* IME is disabled in listbox for Korea
	 */
	if (IsDBCSLeadByte((BYTE)inputChar)) {
	    if (!(inputChar = DBCSCombine(plb->hwndCtl,inputChar)))
                break;
	}
#endif
	 /* Allows for Japanese 16 bit char in inputChar. */
	 *((WORD FAR *)rgch) = inputChar;
	 rgch[2] = 0;
	 /* Search for the item beginning with the given character starting at
	  * iSelBase+1. We will wrap the search to the beginning of the
	  * listbox if we don't find the item.	If SHIFT is down and we are a
	  * multiselection lb, then the item's state will be set to
	  * plb->fNewItemState according to the current mode. 
	  */
	 iSel = FindString(plb, (LPSTR)rgch, plb->iSelBase, PREFIX, TRUE);

	 if (iSel != -1)
CtlKeyInput:
	     LBoxCtlKeyInput(plb, LB_KEYDOWN, iSel);
       }
     else
       {
#if defined(JAPAN) || defined(TAIWAN)
	  /* IME is disabled in listbox for Korea
	   */
	  if (IsDBCSLeadByte((BYTE)inputChar)) {
	      if (!(inputChar = DBCSCombine(plb->hwndCtl,inputChar)))
                  break;
	      // First byte comes High byte....
	      inputChar = (inputChar << 8) | ((inputChar >> 8) & 0xFF);
	  }
#endif
	 iSel = (WORD)(DWORD)SendMessage(plb->hwndParent,
				  WM_CHARTOITEM,
				  (WPARAM)inputChar,
				  MAKELPARAM(plb->hwndCtl, plb->iSelBase));

	 if (iSel == -1 || iSel == -2)
	     return;
	 else
	     goto CtlKeyInput;		 
       }
     break;
  }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxGetSelItems() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
int NEAR LBoxGetSelItems(plb, fCountOnly, wParam, lParam)
register PLBIV plb;
BOOL           fCountOnly;
int	       wParam;     /* Number of integers we can fit in array */
LPINT          lParam;     /* LPTR to array of ints ... total size wParam */
/* effects: For multiselection listboxes, this returns the total number of
 * selection items in the listbox if fCountOnly is true.  or it fills an array
 * (lParam) with the items numbers of the first wParam selected items.  
 */
{
  register int i;
  int          itemsselected = 0;

  if (plb->wMultiple == SINGLESEL)
      return(LB_ERR);

  for (i=0;i<plb->cMac;i++)
     {
       if (IsSelected(plb,i, SELONLY))
         {
           if (!fCountOnly)
             {
               if (itemsselected<wParam)
                   *lParam++ = i;
               else
                   /* That's all the items we can fit in the array. */
                   goto doneselected;
             }
           itemsselected++;
         }
     }

doneselected:
  return(itemsselected);
}


// Handle WM_SETREDRAW message
//
void NEAR LboxSetRedraw(PLBIV plb, BOOL fRedraw)
{
    if (fRedraw)
        fRedraw = TRUE;

    if ((BOOL) plb->fRedraw != fRedraw)
    {
        plb->fRedraw = fRedraw;

        if (fRedraw)
        {
            CaretOn(plb);
            LBShowHideScrollBars(plb);

            if (plb->fDeferUpdate)
            {
                plb->fDeferUpdate = FALSE;
                RedrawWindow(plb->hwndCtl, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
            }
        }
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LBSelRange() -						            */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR LBSelRange(plb, i, j, fnewstate)
register PLBIV plb;
int            i;
int            j;
BOOL           fnewstate;
/* effects: Selects the range of items between i and j, inclusive.
 */
{
    int     temp;
    RECT    rc;

    if (i > j)
    {
        temp = j;
        j = i;
        i = temp;
    }

    for (temp = i; temp <= j; temp++)
    {
        if (IsSelected(plb, temp, SELONLY) != fnewstate)
        {
            SetSelected(plb, temp, fnewstate, HILITEANDSEL);
            LBGetItemRect(plb, temp, (LPRECT)&rc);

            if (IsLBoxVisible(plb))
                InvalidateRect(plb->hwndCtl, (LPRECT)&rc, FALSE);
            else if (!plb->fRedraw)
                plb->fDeferUpdate = TRUE;
        }
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBSetCurSel() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR LBSetCurSel(plb, iSel)

register PLBIV plb;
register int   iSel;

/* effects: Sets and hilites the selection in a SINGLESEL list box.  
 */
{
  if (!(plb->wMultiple || iSel < -1 || iSel >= plb->cMac))
    {
      CaretOff(plb);
      if (plb->iSel != -1)
	{
	  /* This prevents scrolling when iSel == -1 */
	  if (iSel != -1)
	      InsureVisible(plb, iSel, FALSE);
	  /* Turn off old selection */
	  InvertLBItem(plb, plb->iSel,FALSE);
	}

      if (iSel != -1)
	{
	  InsureVisible(plb, iSel, FALSE);
	  plb->iSelBase = plb->iSel = iSel;
	  /* Highlight new selection */
	  InvertLBItem(plb, plb->iSel,TRUE);
	}
      else
	{
	  plb->iSel = -1;
	  if (plb->cMac)
	      plb->iSelBase = min(plb->iSelBase, plb->cMac-1);
	  else
	      plb->iSelBase = 0;
	}

      CaretOn(plb);
      return(plb->iSel);
    }

  return(LB_ERR);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBSetItemData() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR LBSetItemData(plb, index, data)
register PLBIV plb;
int            index;
LONG           data;
/* effects: Makes the item at index contain the data given. */
{
  LPSTR lpItemText;

  if ((WORD)index >= (WORD)plb->cMac)
      return(LB_ERR);


#ifdef PMODE
  lpItemText = (LPSTR)MAKELONG(0, plb->rgpch);
#else
  lpItemText = (LPSTR)GlobalLock(plb->rgpch);
#endif

  lpItemText = (LPSTR) (lpItemText+(index *
                       (plb->fHasStrings ? sizeof(lbitemrgpchData) :
                                           sizeof(lbODitemrgpchData))));
  if (plb->fHasStrings)
      ((lplbitemrgpchData)(lpItemText))->itemData = data;
  else
      ((lplbODitemrgpchData)lpItemText)->itemData = data;

#ifndef PMODE
  GlobalUnlock(plb->rgpch);
#endif

  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CheckRedraw() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL CheckRedraw(register PLBIV plb, BOOL fConditional, int iItem)
{
    if (fConditional && plb->cMac && (iItem > (plb->iTop + CItemInWindow(plb, TRUE))))
        return;

    /* Don't do anything if the parents isn't visible */
    if (IsLBoxVisible(plb))
    {
        /* Something to consider here -- we may want to optomize here
        ** to only Invalidate the rect starting with item iItem and
        ** extending down to the bottom of the listbox (JEFFBOG 11/12/91)
        */
        InvalidateRect(plb->hwndCtl, (LPRECT)NULL, TRUE);
        UpdateWindow31(plb->hwndCtl);
    }
    else if (!plb->fRedraw)
        plb->fDeferUpdate = TRUE;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CaretCreate() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL CaretCreate(register PLBIV plb)

{
  plb->fCaret = TRUE;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CaretDestroy() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL CaretDestroy(register PLBIV plb)

{
  /* We're losing the focus.  Act like up clicks are happening so we release
   * capture, set the current selection, notify the parent, etc.  
   */
  if (plb->fMouseDown)
    {
      POINT pt;

      pt.x = pt.y = 0;
      TrackMouse(plb, WM_LBUTTONUP, pt);
    }

  if (plb->fAddSelMode)
    {
      /* If it is in "Add" mode, quit it using shift f8 key...
       * However, since we can't send shift key state, we have to turn
       * this off directly... 
       */
      /*SendMessage(plb->hwndCtl,WM_KEYDOWN, (WORD)VK_F8, 0L);*/
      /* Switch off the Caret blinking */
      KillSystemTimer(plb->hwndCtl, 2);

        CaretOff(plb);

      plb->fAddSelMode = FALSE;
    }

  if (plb->fCaret)
      plb->fCaret = FALSE;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LbSetSel() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL LbSetSel(register PLBIV plb,
                        WORD	       wParam, /* New state to set selection
						*/
                        int	       iSel)

{
    register int    i;
    RECT            rc;

    if (plb->wMultiple == SINGLESEL || iSel < -1 || iSel >= plb->cMac)
        return(LB_ERR);

    CaretOff(plb);

    if (iSel == -1)
    {
        /* Set/clear selection from all items if -1 */
        for (i = 0; i < plb->cMac; i++)
        {
            if (IsSelected(plb, i, SELONLY) != (int) wParam)
            {
                SetSelected(plb, i, wParam, HILITEANDSEL);
                if (LBGetItemRect(plb, i, (LPRECT)&rc))
                {
                    if (IsLBoxVisible(plb))
                        InvalidateRect(plb->hwndCtl, (LPRECT)&rc, TRUE);
                    else if (!plb->fRedraw)
                        plb->fDeferUpdate = TRUE;
                }
            }
        }
        CaretOn(plb);  
    }
    else
    {
        if (wParam)
        {
            /* Check if the item if fully hidden and scroll it into view if it 
            is. Note that we don't want to scroll partially visible items
            into full view because this breaks the shell... */ 
#if 0        
            if (/*(plb->OwnerDraw == OWNERDRAWVAR || plb->fMultiColumn) &&*/
                (iSel > plb->iTop + CItemInWindow(plb, TRUE) || 
                iSel < plb->iTop))
            {
#endif            
            InsureVisible(plb, iSel, TRUE);
            plb->iSelBase = plb->iSel = iSel;

            plb->iMouseDown = plb->iLastMouseMove = iSel;
        }
        SetSelected(plb, iSel, wParam, HILITEANDSEL);
        /* Note that we set the caret on bit directly so that we avoid flicker
        ** when drawing this item. ie. We turn on the caret, redraw the item and
        ** turn it back on again. 
        */
        if (!wParam && plb->iSelBase != iSel)
            CaretOn(plb);
        else if (plb->fCaret)
            plb->fCaretOn = TRUE;

        if (LBGetItemRect(plb, iSel, (LPRECT)&rc))
        {
            if (IsLBoxVisible(plb))
                InvalidateRect(plb->hwndCtl, (LPRECT)&rc, TRUE);
            else if (!plb->fRedraw)
                plb->fDeferUpdate = TRUE;
        }
    }
    return(0);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxDrawItem -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL LBoxDrawItem(register PLBIV	 plb,
                              int		 item,
                              HDC		 hdc,
                              WORD		 itemAction,
                              WORD		 itemState,
                              LPRECT		 lprect)
/* effects: This fills the draw item struct with some constant data for the
 * given item.	The caller will only have to modify a small part of this data
 * for specific needs.	
 */
{
  DRAWITEMSTRUCT dis;

  /* Fill the DRAWITEMSTRUCT with the unchanging constants */
  dis.CtlType	= ODT_LISTBOX;
  dis.CtlID	= (int) plb->hwndCtl->hMenu;
  /* Use -1 if an invalid item number is being used. This is so that the app
   * can detect if it should draw the caret (which indicates the lb has the
   * focus) in an empty listbox 
   */
  dis.itemID	= (item<plb->cMac ? item : -1);
  dis.itemAction= itemAction;
  dis.hwndItem	= plb->hwndCtl;
  dis.hDC	= hdc;
  dis.itemState = (TestWF(plb->hwndCtl, WFDISABLED) ? ODS_DISABLED : 0)|
		      itemState;
  /* Set the app supplied data */
  if (!plb->cMac)
      /* If no strings or no items, just use 0 for data. This is so that we
       * can display a caret when there are no items in the listbox.  
       */
      dis.itemData = 0L;
  else
      dis.itemData = LBGetItemData(plb, item);


  CopyRect((LPRECT)&dis.rcItem,(LPRECT)lprect);

  /*
   * Note:  Only pass the itemID in wParam for 3.1 or newer apps.  We break
   * ccMail otherwise.
   */
  SendMessage(plb->hwndParent,
	      WM_DRAWITEM,
	      TestWF(plb->hwndParent, WFWIN31COMPAT) ? (WPARAM)dis.CtlID : 0,
	      (LPARAM)(LPDRAWITEMSTRUCT)&dis);

}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBDefaultListboxDrawItem() -					    */
/*									    */
/*--------------------------------------------------------------------------*/
void FAR PASCAL LBDefaultListboxDrawItem(lpdis)
LPDRAWITEMSTRUCT lpdis;
/* effects: Does the default draw item actions for owner draw listboxes. This
 * is called by DefWindowProc.	
 */
{
  if (lpdis->itemAction == ODA_FOCUS || 
      (lpdis->itemAction == ODA_DRAWENTIRE && lpdis->itemState & ODS_FOCUS))
    {
      DrawFocusRect(lpdis->hDC, (LPRECT)&lpdis->rcItem);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBTabTheTextOutForWimps() -						    */
/*									    */
/*--------------------------------------------------------------------------*/
void FAR PASCAL LBTabTheTextOutForWimps(plb, hdc, x, y, lpstr)
register PLBIV plb;
HDC	       hdc;
int	       x;
int	       y;
LPSTR	       lpstr;
/* effects: Outputs the tabbed text. The lpstr must be null terminated.	 
 */
{
  TabbedTextOut(hdc, x, y, lpstr, lstrlen(lpstr),
		(plb->iTabPixelPositions ? plb->iTabPixelPositions[0] : 0),
		(plb->iTabPixelPositions ? (LPINT)&plb->iTabPixelPositions[1]:
					   NULL), 0);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LBBlockHilite() -							    */
/*									    */
/*	In Extended selection mode for multiselection listboxes, when	    */
/*   mouse is draged to a new position, the range being marked should be    */
/*   properly sized(parts of which will be highlighted/dehighlighted).	    */
/*   NOTE: This routine assumes that iSelFromPt and LasMouseMove are not    */
/*	   equal because only in that case this needs to be called;	    */
/*   NOTE: This routine calculates the region whose display attribute is to */
/*	   be changed in an optimised way. Instead of de-highlighting the   */
/*	   the old range completely and highlight the new range, it omits   */
/*	   the regions that overlap and repaints only the non-pverlapping   */
/*	   area.							    */
/*   fKeyBoard = TRUE if this is called for Keyboard interface		    */
/*		 FALSE if called from Mouse interface routines		    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL LBBlockHilite(plb, iSelFromPt, fKeyBoard)

PLBIV	plb;
int	iSelFromPt;
BOOL	fKeyBoard;

{
    int	 iCurPosOffset;
    int	 iLastPosOffset;
    int	 iHiliteOrSel;
    BOOL fUseSelStatus;
    BOOL DeHiliteStatus;

    if(fKeyBoard)
    {
	/* Set both Hilite and Selection states */
	iHiliteOrSel = HILITEANDSEL;
	/* Do not use the Selection state while de-hiliting */
	fUseSelStatus = FALSE;
	DeHiliteStatus = FALSE;
    }
    else
    {
	/* Set/Reset only the Hilite state */
	iHiliteOrSel = HILITEONLY;
	/* Use the selection state for de-hilighting */
	fUseSelStatus = TRUE;
	DeHiliteStatus = plb->fNewItemState;
    }
    

    /* The idea of the routine is to :
     *		1. De-hilite the old range (iMouseDown to iLastMouseDown)  and
     *		2. Hilite the new range (iMouseDwon to iSelFromPt)
     */

    /* Offset of current mouse position from the anchor point */
    iCurPosOffset = plb->iMouseDown - iSelFromPt;
    /* Offset of last mouse position from the anchor point */
    iLastPosOffset = plb->iMouseDown - plb->iLastMouseMove;

    /* Check if both current position and last position lie on the same
     * side of the anchor point.
     */
    if ((iCurPosOffset*iLastPosOffset) >= 0)
      {
	/* Yes they are on the same side; So, highlight/dehighlight only
	 * the difference.
	 */
	if (abs(iCurPosOffset) > abs(iLastPosOffset))
	    AlterHilite(plb, plb->iLastMouseMove, iSelFromPt, 
				plb->fNewItemState, iHiliteOrSel, FALSE);
	else
	    AlterHilite(plb, iSelFromPt, plb->iLastMouseMove, 
				DeHiliteStatus, iHiliteOrSel, fUseSelStatus);
      }
    else
      {
	AlterHilite(plb, plb->iMouseDown, plb->iLastMouseMove, 
				DeHiliteStatus, iHiliteOrSel, fUseSelStatus);
	AlterHilite(plb, plb->iMouseDown, iSelFromPt, 
				plb->fNewItemState, iHiliteOrSel, FALSE);
      }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  AlterHilite() -							    */
/*									    */
/*  OpFlags:  HILIEONLY	  Only change the display state of the items	    */
/*	      SELONLY	  Only Chage the selection state of the items	    */
/*	      HILITEANDSELECT  Do both.					    */
/*  newstate:								    */
/*	     HILITE/TRUE						    */
/*	     DEHILITE/FALSE						    */
/*  fSelStatus:								    */
/*	     if TRUE, use the selection state of the item to hilite/dehilite*/
/*	     if FALSE, use the newstate parameter to hilite/dehilite	    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL AlterHilite(plb, i, j, newstate, OpFlags, fSelStatus)

register PLBIV plb;
int	       i;
int	       j;
int	       newstate;
int	       OpFlags;	       
BOOL	       fSelStatus;
/*
 * effects: Changes the hilite state of (i..j] (ie. excludes i, includes j in
 * case you've forgotten this silly notation) to newstate. It inverts the item
 * only if it isn't at newstate.
 */
{
  /* Change the hilite state of (i..j] */
  register int low;
  int	       high;
  int	       iLastInWindow;
  BOOL	       fCaretOn;
  int	       selstate;

    iLastInWindow = min(plb->iTop + CItemInWindow(plb,TRUE), plb->cMac - 1);
  high = max(i, j) + 1;

  if (fCaretOn = plb->fCaretOn)
      CaretOff(plb);

  for (low=min(i, j); low < high; low++)
    {
      if(low != i)
      {
	if(OpFlags & HILITEONLY)
	{
	      if (fSelStatus)
		  selstate = IsSelected(plb, low, SELONLY);
	      else
		  selstate = newstate;

	      if (IsSelected(plb, low, HILITEONLY) != selstate)
		{
		  if (plb->iTop <= low && low <= iLastInWindow)
		  /* Invert the item only if it is visible */
		      InvertLBItem(plb, low, selstate);
		  SetSelected(plb, low, selstate, HILITEONLY);
		}
	}

	if (OpFlags & SELONLY)
	    SetSelected(plb, low, newstate, SELONLY);
      }
    }

  if (fCaretOn)
      CaretOn(plb);
}



