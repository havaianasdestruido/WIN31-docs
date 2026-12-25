/****************************************************************************/
/*									    */
/*  LBOXRARE.C -							    */
/*									    */
/*	Infrequently Used List Box Routines				    */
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

void  FAR PASCAL LBSetCItemFullMax(PLBIV plb)
{
    if (plb->OwnerDraw != OWNERDRAWVAR)
        plb->cItemFullMax = CItemInWindow(plb, FALSE);
    else if (plb->cMac < 2)
        plb->cItemFullMax = 1;
    else
    {
        int     height;
        RECT    rect;
        int     i;
        int     j = 0;

        GetClientRect(plb->hwndCtl, (LPRECT)&rect);
        height = rect.bottom;

        plb->cItemFullMax = 0;
        for (i = plb->cMac - 1; i >= 0; i--, j++)
        {
            height -= LBGetVariableHeightItemHeight(plb, i);

            if (height < 0)
            {
                plb->cItemFullMax = j;
                break;
            }
        }
        if (!plb->cItemFullMax)
            plb->cItemFullMax = j;
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateLBox() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR CreateLBox(hwnd, lpcstruct)

register HWND  hwnd;
LPCREATESTRUCT lpcstruct;

{
  register PLBIV    plb;
  WORD		    style;
  HDC               hdc;
  MEASUREITEMSTRUCT measureItemStruct;
  TEXTMETRIC        TextMetric;

  if ((plb = AllocPLBIV(ST_LBIV, (WORD)sizeof(LBIV))) == NULL)
      return(-1L);

  /*
   * Set the hwnd's windowword to point to the PLBIV.
   */
  SetPLBIV(hwnd, plb);

  plb->hwndParent  = hwnd->hwndParent;
  if (!hwnd->hwndParent)
      /* Compatability hack. 
       */
      plb->hwndParent = hwndDesktop;

  plb->hwndCtl	   = hwnd;

  /*
   * Get the low word of the style for listbox specific styles.
   */
  style = LOWORD(hwnd->style);

  /* Break out the style bits. */
  plb->fRedraw = TRUE;
  plb->fDeferUpdate = FALSE;

  if (style & LBS_NOREDRAW)
      plb->fRedraw = FALSE;

  plb->fNotify	       = ((style & LBS_NOTIFY) != 0);
  plb->fDoScrollBarsExist = ((hwnd->style & WS_VSCROLL) != 0) ||
                            ((hwnd->style & WS_HSCROLL) != 0);
  plb->fAutoEnableDisableScrollBars = ((style & LBS_DISABLENOSCROLL) != 0);

  /* LBS_EXTENDEDSEL bit is given higher priority over LBS_MULTIPLESEL,
   * if both the bits are set 
   */
  if(style & LBS_EXTENDEDSEL)
      plb->wMultiple = EXTENDEDSEL;
  else
      plb->wMultiple = ((style & LBS_MULTIPLESEL) ? MULTIPLESEL : SINGLESEL);

  plb->fNoIntegralHeight = ((style & LBS_NOINTEGRALHEIGHT) != 0);
  plb->fWantKeyboardInput = ((style & LBS_WANTKEYBOARDINPUT) != 0);
  plb->fUseTabStops    = ((style & LBS_USETABSTOPS) != 0);
  if (plb->fUseTabStops)
    {
      /*
       * Set tab stops every <default> dialog units.
       */
      LBSetTabStops(plb, 0, NULL);
    }
  plb->fMultiColumn    = ((style & LBS_MULTICOLUMN) != 0);
  plb->fHasStrings     = TRUE;
  plb->iLastSelection  = -1;
  plb->iMouseDown      = -1;  /* Anchor point for multi selection */
  plb->iLastMouseMove  = -1;

  plb->fWin2App        = (LOWORD(GetExpWinVer(hwnd->hInstance)) < VER);
  
  /* Get ownerdraw style bits */
  if ((style & LBS_OWNERDRAWFIXED))
      plb->OwnerDraw = OWNERDRAWFIXED;
  else if ((style & LBS_OWNERDRAWVARIABLE) && !plb->fMultiColumn)
         {
           plb->OwnerDraw = OWNERDRAWVAR;
           /* Integral height makes no sense with var height owner draw. */
           plb->fNoIntegralHeight = TRUE;
         }

  if (plb->OwnerDraw && !(style & LBS_HASSTRINGS))
      /*
       * If owner draw, do they want the listbox to maintain strings?
       */
      plb->fHasStrings = FALSE;

  /* If user specifies sort and not hasstrings, then we will send 
     WM_COMPAREITEM messages to the parent. */
  plb->fSort	       = ((style & LBS_SORT) != 0);

  /* Check if this is part of a combo box */
  if ((style & LBS_COMBOBOX) != 0)
    {
      /*
       * Get the pcbox structure contained in the parent window's extra data
       * pointer.
       */
      if (plb->hwndParent->pcls->cbwndExtra != 0)  // This check is for SQL windows.
          plb->pcbox = (PCBOX)GetWindowWord(plb->hwndParent,0);
    }

  /*
   * No need to set these to 0 since that was done for us when we LocalAlloced
   * the PLBIV.
   */
  /* plb->rgpch	      = (HANDLE)0;     */
  /* plb->iSelBase    = plb->iTop = 0; */
  /* plb->fMouseDown  = FALSE;         */
  /* plb->fCaret      = FALSE;         */
  /* plb->fCaretOn    = FALSE;         */
  /* plb->maxWidth    = 0;             */

  plb->iSel	      = -1;


  /* Set the keyboard state so that when the user keyboard clicks he selects
   * an item.  
   */
  plb->fNewItemState  = TRUE;

  InitHStrings(plb);

  hdc = GetDC(hwnd);
  plb->cxChar = GetCharDimensions(hdc, &TextMetric);
  ReleaseDC(hwnd,hdc);
  
  if (!plb->OwnerDraw)
    {
      plb->cyChar = TextMetric.tmHeight/*+1*/;
    }

  if (plb->OwnerDraw == OWNERDRAWFIXED)
    {
      /* Query for item height only if we are fixed height owner draw. Note
       * that we don't care about an item's width for listboxes.  
       */
      measureItemStruct.CtlType    = ODT_LISTBOX;
      measureItemStruct.CtlID	   = (WORD)plb->hwndCtl->hMenu;
      /* System font height is default height. */
      measureItemStruct.itemHeight = TextMetric.tmHeight;
      measureItemStruct.itemWidth  = 0;


      SendMessage(plb->hwndParent, WM_MEASUREITEM, (WPARAM)measureItemStruct.CtlID,
		(LPARAM)(LPMEASUREITEMSTRUCT)&measureItemStruct);

      plb->cyChar = measureItemStruct.itemHeight;

      if (plb->fMultiColumn)
        {
          /* Get default column width from measure items struct if we are a
	   * multicolumn listbox. 
	   */
          plb->cxColumn = measureItemStruct.itemWidth;
        }
    }

  if (plb->fMultiColumn)
    {
      /* Set these default values till we get the WM_SIZE message and we
       * calculate them properly. This is because some people create a 0
       * width/height listbox and size it later. We don't want to have
       * problems with invalid values in these fields. 
       */
      if (plb->cxColumn <= 0)
          plb->cxColumn = 15*plb->cxChar;

      plb->numberOfColumns = plb->itemsPerColumn = 1;
    }

    LBSetCItemFullMax(plb);

  /* Move the listbox slightly to make room for the border.  
   */
  MoveWindow(hwnd,
             lpcstruct->x - cxBorder,
             lpcstruct->y - cyBorder,
             lpcstruct->cx + (cxBorder << 1),
             lpcstruct->cy + (cyBorder << 1),
             FALSE);

  if (!plb->fNoIntegralHeight)
      /* Send a message to ourselves to resize the listbox to an integral
       * height. We need to do it this way because at create time we are all
       * mucked up with window rects etc... 
       */
      PostMessage(plb->hwndCtl, WM_SIZE, 0, 0L);

  return(1L);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxDoDeleteItems() -						    */
/*									    */
/*--------------------------------------------------------------------------*/
void FAR LBoxDoDeleteItems(plb)
register PLBIV plb;
/* effects: Send DELETEITEM message for all the items in the ownerdraw
 * listbox.  
 */
{
   register int i;

   /* Send WM_DELETEITEM message for ownerdraw listboxes which are 
      being deleted. */
   if (plb->OwnerDraw && plb->cMac)
     {	
       for (i=plb->cMac-1;i>=0; i--)
            LBoxDeleteItem(plb, i);
     }
	
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DestroyLBox() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR DestroyLBox(plb, hwnd, wParam, lParam)

register PLBIV plb;
HWND	hwnd;
WPARAM	wParam;
LPARAM	lParam;

{
  if (plb)
    {
      /* If ownerdraw, send deleteitem messages to parent */
      LBoxDoDeleteItems(plb);

      if (plb->rgpch)
          GlobalFree(plb->rgpch);

      if (plb->hStrings)
	  GlobalFree(plb->hStrings);

      if (plb->iTabPixelPositions)
          LocalFree((HANDLE)plb->iTabPixelPositions);

      if (plb->pcbox)
        {
          /* If this listbox is part of a combo box, set the reference to it
	   * in the combo box struct to NULL, This allows the combo box to be
	   * made aware of the destruction of the listbox.  
	   */
          plb->pcbox->listboxHwnd = NULL;
        }

      LocalFree((HANDLE)plb);
    }

  /* Call dwp to free out little chunks of memory such as scroll bar stuff */
  DefWindowProc(hwnd, WM_DESTROY, wParam, lParam);

  /* Set a -1 for the plbiv so that we can ignore rogue messages. */
  SetPLBIV(hwnd, (WPARAM)-1);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBSetFont() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
void FAR LBSetFont(plb, hFont, fRedraw)
register PLBIV plb;
HANDLE         hFont;
BOOL           fRedraw;
{
  register HWND   hwnd = plb->hwndCtl;
  HDC             hdc;
  HANDLE          hOldFont=NULL;
  TEXTMETRIC      TextMetric;

  plb->hFont = hFont;

  hdc = GetDC(hwnd);

  if (hFont)
    {
      hOldFont = SelectObject(hdc, hFont);
      if (!hOldFont)
          plb->hFont = NULL;
    }

  plb->cxChar = GetCharDimensions(hdc, &TextMetric);

  if (!plb->OwnerDraw)
    {
      /* We don't want to mess up the cyChar height for owner draw listboxes
       * so don't do this.  
       */
      plb->cyChar = TextMetric.tmHeight/*+1*/;
    }

  if (hOldFont)
      SelectObject(hdc, hOldFont); 

  ReleaseDC(hwnd, hdc);

  if (plb->fMultiColumn)
      LBCalcItemRowsAndColumns(plb);

    LBSetCItemFullMax(plb);

    if (fRedraw)
        CheckRedraw(plb, FALSE, 0);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBSize() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR LBSize(plb, cx, cy)

register PLBIV plb;
int	       cx;
int	       cy;

{
   RECT rc;
   int iTopOld;

   if (!plb->fNoIntegralHeight)
   {
      GetWindowRect(plb->hwndCtl, (LPRECT) &rc);
      /* We gotta size the listbox to an integral number of items */
      if ((rc.bottom - rc.top - (cyBorder << 1)) % plb->cyChar)
      {
         SetWindowPos(plb->hwndCtl, NULL, 0, 0, rc.right - rc.left,
            ((rc.bottom - rc.top) / plb->cyChar) * plb->cyChar + (cyBorder << 1),
            SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOZORDER);
      }
   }

   if (plb->fMultiColumn)
   {
      /*
      ** Compute the number of DISPLAYABLE rows and columns in the listbox
      */
      LBCalcItemRowsAndColumns(plb);
   }
   else
   {
      /*
      ** Adjust the current horizontal position to eliminate as much
      ** empty space as possible from the right side of the items
      ** (fix for bug #8490)
      */
      GetClientRect(plb->hwndCtl, (LPRECT) &rc);
      if ((plb->maxWidth - plb->xOrigin) < (rc.right - rc.left))
         plb->xOrigin = max(0, plb->maxWidth - (rc.right - rc.left));
   }

    LBSetCItemFullMax(plb);

   /*
   ** Adjust the top item in the listbox to eliminate as much empty space
   ** after the last item as possible
   ** (fix for bugs #8490 & #3836)
   */
   iTopOld = plb->iTop;
   NewITop(plb, plb->iTop);

   if (IsLBoxVisible(plb))
     {
       /*
        * This code no longer blows because it's fixed right!!!  We could
        * optimize the fMultiColumn case with some more code to figure out
        * if we really need to invalidate the whole thing but note that some
        * 3.0 apps depend on this extra invalidation (AMIPRO 2.0, bug 14620)
        *
        * For 3.1 apps, we blow off the invalidaterect in the case where
        * cx and cy are 0 because this happens during the processing of
        * the posted WM_SIZE message when we are created which would otherwise
        * cause us to flash.
        *
        */
       if ((plb->fMultiColumn &&
               !(TestWF(plb->hwndCtl, WFWIN31COMPAT) && cx == 0 && cy == 0))
               || plb->iTop != iTopOld)
         {
             InvalidateRect(plb->hwndCtl, NULL, TRUE);
         }
       else if (plb->iSelBase >= 0)
         /*
          * Invalidate the item with the caret so that if the listbox
          * grows horizontally, we redraw it properly.
          */
         {
             LBGetItemRect(plb, plb->iSelBase, (LPRECT)&rc);
             InvalidateRect(plb->hwndCtl, (LPRECT)&rc, FALSE);
         }

     }
    else if (!plb->fRedraw)
        plb->fDeferUpdate = TRUE;


  /* Send "fake" scroll bar messages to update the scroll positions since we
   * changed size. 
   */
  if (TestWF(plb->hwndCtl, WFVSCROLL))
      LBoxCtlScroll (plb, SB_ENDSCROLL, 0);
  // We count on this to call LBShowHideScrollBars except when plb->cMac == 0!
  LBoxCtlHScroll(plb, SB_ENDSCROLL, 0);

  /*
   * Show/hide scroll bars depending on how much stuff is visible...
   *
   * Note:  Now we only call this guy when cMac == 0, because it is
   * called inside the LBoxCtlHScroll with SB_ENDSCROLL otherwise.
   */
  if (plb->cMac == 0)
    LBShowHideScrollBars(plb);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBoxCtlEnable() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR LBoxCtlEnable(plb, wParam)

register PLBIV plb;
WORD	       wParam;

{
  /* Don't do anything if the control is not visible. */
  if (!IsLBoxVisible(plb))
      return(0);

  /* Cause a repaint so we can grey the strings. If ownerdraw, don't erase
   * background since the app should do it. 
   */
  InvalidateRect(plb->hwndCtl, NULL, !plb->OwnerDraw);

  return(0);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  LBSetTabStops() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
BOOL FAR LBSetTabStops(plb, count, lptabstops)

register PLBIV plb;
int            count;
LPINT          lptabstops;
/* effects: Sets the tab stops for this listbox. Returns TRUE if successful
 * else FALSE.
 */
{
  register int NEAR *ptabs;
  int NEAR *poldtabs;

  if (!plb->fUseTabStops)
      return(FALSE);

  if (count)
    {
      poldtabs = plb->iTabPixelPositions;
      
      /* Allocate memory for the tab stops.  The first byte in the
       * plb->iTabPixelPositions array will contain a count of the number tab
       * stop positions we have.  
       */
      ptabs = plb->iTabPixelPositions = (int NEAR *)UserLocalAlloc(ST_STRING, LPTR, 
                                                    (count+1)*sizeof(int));
      if (!ptabs)
        {
          /* Couldn't alloc space for new tabs. Continue to use the old ones.
	   */
          plb->iTabPixelPositions = poldtabs;
          return(FALSE);
        }

      if (poldtabs)
          LocalFree((HANDLE)poldtabs);

      /* Set the count of tab stops */
      *ptabs++ = count;

      for (; count > 0; count--)
         {
           /*
	    * Convert the dialog unit tabstops into pixel position tab stops.
	    */
           *ptabs++ = MultDiv(*lptabstops, plb->cxChar, 4);
           lptabstops++;
         }
    }
  else
    {
      /* Set default 8 system font ave char width tabs. So free the memory
       * associated with the tab stop list.  
       */
      if (plb->iTabPixelPositions)
          plb->iTabPixelPositions = 
                 (int NEAR *)LocalFree((HANDLE)plb->iTabPixelPositions);
    }

  return(TRUE);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  LBGrayPrint() -                                                         */
/*									    */
/*--------------------------------------------------------------------------*/

/* This function is the target of the GrayString() callback for listboxes.  
 */

BOOL CALLBACK LBGrayPrint(hdc, lpstr, plb)

register HDC   hdc;
LPSTR          lpstr;
register PLBIV plb;
{
  HFONT    hOldFont = NULL;

  if (plb->hFont)
      /* If the user has done a WM_SETFONT, then don't select in the system
       * bolding font.  
       */
      hOldFont = SelectObject(hdc, plb->hFont);

  if (plb->fUseTabStops)
      LBTabTheTextOutForWimps(plb, hdc, 0, 0, lpstr);
  else
      TextOut(hdc, 0, 0, lpstr, lstrlen(lpstr));

  if (hOldFont)
      SelectObject(hdc, hOldFont);

  return(TRUE);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  InitHStrings() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR InitHStrings(plb)

register PLBIV plb;

{
  if (plb->fHasStrings)
    {
      plb->cchStrings  = 0;
      plb->ichAlloc    = 0;
      plb->hStrings    = GlobalAlloc(GHND | GMEM_SHARE, 0L);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LBDropObjectHandler() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR LBDropObjectHandler(plb, lpds)
register PLBIV plb;
LPDROPSTRUCT   lpds;
/* effects: Handles a WM_DROPITEM message on this listbox. */
{
  LONG mouseDropped;

  mouseDropped =ISelFromPt(plb, lpds->ptDrop);
  
  if (HIWORD(mouseDropped))
    {
      /* User dropped in empty space at bottom of listbox. */
      lpds->dwControlData = (LPARAM)-1L;
    }
  else
     lpds->dwControlData = (LPARAM)(DWORD)LOWORD(mouseDropped);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  LBGetSetItemHeightHandler()                                             */
/*									    */
/*--------------------------------------------------------------------------*/
int FAR LBGetSetItemHeightHandler(PLBIV plb, WORD message,
                                         int item,  WORD height)
/* effects: Sets/Gets the height associated with each item.  For non ownerdraw
 * and fixed height ownerdraw, the item number is ignored.  
 */
{
  if (message == LB_GETITEMHEIGHT)
    {
      /* All items are same height for non ownerdraw and for fixed height
       * ownerdraw. 
       */
      if (plb->OwnerDraw != OWNERDRAWVAR)
          return(plb->cyChar);

      if (plb->cMac && item >= plb->cMac)
          return(LB_ERR);

      return(LBGetVariableHeightItemHeight(plb, item));
    }

  if (!height || height > 255)
      return(LB_ERR);

  if (plb->OwnerDraw != OWNERDRAWVAR)
    {
      plb->cyChar = height;
    }
  else
    {
      if (item < 0 || item >= plb->cMac)
          return(LB_ERR);

      LBSetVariableHeightItemHeight(plb, item, height);
    }

  if (plb->fMultiColumn)
      LBCalcItemRowsAndColumns(plb);

    LBSetCItemFullMax(plb);

  return(0);
}


