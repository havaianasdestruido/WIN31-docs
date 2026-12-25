/****************************************************************************/
/*									    */
/*  MNCOMPUT.C -							    */
/*									    */
/*	Menu Layout Calculating Routines				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "menu.h"

#define DPO	   0x00FA0089  /* destination, pattern, or */

int menuHeight;

/*--------------------------------------------------------------------------*/
/*									    */
/*  ItemSize() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

DWORD ItemSize(pMenu, hwndNotify, pItem, fPopup)
register PMENU pMenu;
HWND           hwndNotify;
register PITEM pItem;
BOOL           fPopup;
/* effects: Calc the dimensions of bitmaps and strings. Loword of returned
 * value contains width, high word contains height of item.  
 */
{
  HDC               hdc;
  BITMAP            bmp;
  register WORD     width  = 0;
  WORD              height = 0;
  int               rightJustifyPosition;
  MEASUREITEMSTRUCT mis;
  LPSTR             lpMenuString;

  if (!fPopup)
      /* Save off the height of the top menu bar since we will used this often
       * if the pItem is not in a popup. (ie. it is in the top level menu bar)
       */
      height = rgwSysMet[SM_CYMENU];


  if (TestMF(BASEDITEM(pItem), MF_BITMAP))
    {
      /* Item is a bitmap so compute its dimensions.  
       */
      if ((WORD)BASEDITEM(pItem)->hItem >= MENUHBM_MAX)
        {
          GetObject(BASEDITEM(pItem)->hItem, sizeof(BITMAP), (LPSTR)&bmp);
          width = bmp.bmWidth;
        }
      else
        {
          /* This is one of our special internal bitmaps. Set the width and
	   * height for MENUHBM_CHILDCLOSE, MENUHBM_MINIMIZE, and
	   * MENUHBM_RESTORE. (since these are same width and height, we don't
	   * have to do anything special but in the future, this could
	   * change.) 
	   */
          bmp.bmHeight = rgwSysMet[SM_CYMENU];
          width = bmp.bmWidth = oemInfo.bmRestore.cx;
        }

      if (fPopup)
          height = bmp.bmHeight;
      else
          height = max(bmp.bmHeight, height);

    }
  else
  if (TestMF(BASEDITEM(pItem), MF_OWNERDRAW))
    {
      /*
       * This is an ownerdraw item.
       */
      width = BASEDVAR(menuBase, OWNERDRAWITEM, (BASEDITEM(pItem)->hItem))->width;
#if 0
      width = ((POWNERDRAWITEM)pItem->hItem)->width;
#endif
      if (!width)
        {
          /*
	   * Send a measure item message to the owner
	   */
          mis.CtlType   = ODT_MENU;
          mis.CtlID     = 0;
	  mis.itemID	= (WORD)BASEDITEM(pItem)->cmdMenu;
#ifdef COPTIMIZERSUCKS
The stupid optimizer generates code assuming itemWidth is 0 even
after the SendMessage function call...
          mis.itemWidth = 0;
#endif  
          mis.itemHeight= cySysFontChar;
          mis.itemData  = BASEDVAR(menuBase, OWNERDRAWITEM, (BASEDITEM(pItem)->hItem))->itemData;
#if 0
          mis.itemData  = ((POWNERDRAWITEM)pItem->hItem)->itemData;
#endif
          SendMessage(hwndNotify, WM_MEASUREITEM, 0, 
		      (LPARAM)(LPMEASUREITEMSTRUCT)&mis);

          width = mis.itemWidth;

          BASEDVAR(menuBase, OWNERDRAWITEM, (BASEDITEM(pItem)->hItem))->width =
                      mis.itemWidth;
          BASEDVAR(menuBase, OWNERDRAWITEM, (BASEDITEM(pItem)->hItem))->height =
                      mis.itemHeight;

#if 0
          ((POWNERDRAWITEM)pItem->hItem)->width  = mis.itemWidth;  
          ((POWNERDRAWITEM)pItem->hItem)->height = mis.itemHeight;
#endif
        }

      if (fPopup)
          height = BASEDVAR(menuBase, OWNERDRAWITEM, 
                            (BASEDITEM(pItem)->hItem))->height;
      else
          height = max(BASEDVAR(menuBase, OWNERDRAWITEM, (BASEDITEM(pItem)->hItem))->height,
                       height);
    }
  else
    {
      /* This menu item contains a string 
       */
      /* We want to keep the menu bar height if this isn't a popup. */
      if (fPopup)
          height = cySysFontChar+cySysFontExternLeading;

      if (BASEDITEM(pItem)->hItem)
        { 
          lpMenuString = (LPSTR)MAKELONG(BASEDITEM(pItem)->hItem, menuStringBase);

          rightJustifyPosition = 
	        FindCharPosition(lpMenuString, '\t');
      
          hdc = GetScreenDC();
          width = LOWORD(PSMGetTextExtent(hdc, lpMenuString, 
	                 rightJustifyPosition));
          InternalReleaseDC(hdc);
        }
      else
          width = 0;

      /* Add a line for the mneumic underscore if this isn't in the toplevel
       * menubar. 
       */
      if (fPopup)      
          height++;

      if (fHires && fPopup)
        {
          /* Add an extra line for the underscore */
          height++;
        }

    }

  if (fPopup && TestMF(BASEDITEM(pItem), MF_POPUP))
    {
      /* If this item has a popup (hierarchical) menu associated with it, then
       * reserve room for the bitmap that tells the user that a hierarchical
       * menu exists here.  
       */
     width = width + (cxSysFontChar << 1);
    }

  /* Loword contains width, high word contains height of item.  
   */
  return(MAKELONG(width,height));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MenuComputeHelper() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR MenuComputeHelper(pMenu, hwndNotify,
                                 yMenuTop, xMenuLeft, cxMax, yDelta)
PMENU pMenu;
HWND  hwndNotify;
int   yMenuTop;
int   xMenuLeft;
int   cxMax;
int   yDelta;
/* effects: Computes the size of a menu.  If this is a popup menu, only hMenu
 * and hwndNotify need be valid.  
 */
{
  int		 cItem;
  int		 cxItem;
  int		 cyItem;
  int		 cyItemKeep;
  int		 yPopupTop;
  int		 cMaxWidth;
  int		 cMaxHeight;
  int		 temp;
  int		 ret;
  register PITEM pCurItem;
  int		 cItemBegCol;
  LONG		 lItemSize;
  BOOL		 fMenuBreak;
  LPSTR		 lpsz;
  BOOL		 fPopupMenu;
#ifdef JAPAN
  BOOL		 fMenuModeChanged = FALSE;
#endif

  BASEDMENU(pMenu)->hwndNotify = hwndNotify;

  /* Empty menus have a height of zero. */
  if (BASEDMENU(pMenu)->cItems == 0)
      return(0);

  /* Try to make a non-multirow menu first. */
  BASEDMENU(pMenu)->fFlags &= (~MFMULTIROW);

  fPopupMenu = TestMF(BASEDMENU(pMenu), MFISPOPUP);
  if (fPopupMenu)
      /* Reset the menu bar height to 0 if this is a popup since we are being
       * called from menu.c MN_SIZEWINDOW 
       */
      menuHeight = 0;

  if (!fPopupMenu && hwndNotify != NULL)
      BASEDMENU(pMenu)->cxMenu = cxMax;

#ifdef JAPAN
  /* set menu changed flag */
  if (KanjiMenuMode != BASEDMENU(pMenu)->MenuMode) {
      BASEDMENU(pMenu)->MenuMode = KanjiMenuMode;// update menu mode to current
      fMenuModeChanged = TRUE;		// recompute underline's width
  }
#endif

  /* Initialize the computing variables. */
  cMaxWidth = cItemBegCol = cyItemKeep = 0;

  /* SHADOW */
  cyItem = yPopupTop = yMenuTop + (fPopupMenu ? cyBorder : 0);
  cxItem = xMenuLeft + (fPopupMenu ? cxBorder : 0);

  pCurItem = &BASEDMENU(pMenu)->rgItems[0];

  /* Process each item in the menu. */
  for (cItem=0; cItem < BASEDMENU(pMenu)->cItems; cItem++)
    {
#ifdef JAPAN
      /* Need to recompute mnemonic underline's width if kanjimode is
	 changed */
      if (fMenuModeChanged) {
          BASEDITEM(pCurItem)->ulX = 0;
	  BASEDITEM(pCurItem)->ulWidth = 0;
      }
#endif
      /* If it's not a separator, find the dimensions of the object. */
      if (!TestMF(BASEDITEM(pCurItem),MF_SEPARATOR)) /*pCurItem->hItem*/
	{
	  /* Get the item's X and Y dimensions. */
	  lItemSize = ItemSize(pMenu, hwndNotify, pCurItem, fPopupMenu);

	  BASEDITEM(pCurItem)->cxItem = MAKEPOINT(lItemSize).x;
	  BASEDITEM(pCurItem)->cyItem = MAKEPOINT(lItemSize).y;

	  /* Byte Align the item. */
	  if (fPopupMenu)
	    {
              /* If this item is in a popup menu and not ownerdraw, add space 
	       * for the optional check mark.
	       */
              if (!(TestMF(BASEDITEM(pCurItem), MF_OWNERDRAW)))
		{
                  BASEDITEM(pCurItem)->cxItem += (((oemInfoMono.bmCheck.cx + 
                                         cxBorder + 7) & 0xFFF8) - cxBorder);
                }
            }
	  else
	    {
	      if (!(TestMF(BASEDITEM(pCurItem), MF_BITMAP) && !fPopupMenu))
	          BASEDITEM(pCurItem)->cxItem += (cxSysFontChar * 2);

	      /* Align cxItem to the next byte boundary if specified. However,
	       * if it is a right justified item or a bitmap, we can't do
	       * this. 
	       */
	      if (TestCF(hwndNotify, CFBYTEALIGNCLIENT) && 
                  !TestMF(BASEDITEM(pCurItem), MF_HELP) &&
                  !TestMF(BASEDITEM(pCurItem), MF_BITMAP))
		  BASEDITEM(pCurItem)->cxItem = (BASEDITEM(pCurItem)->cxItem + 4) & 0xFFF8;
	    }

	}
      else
	{
	  /* This is a seperator.  Compute its size.  Use SYSMETS for height.
	   */
	  BASEDITEM(pCurItem)->cxItem = 0;
	  BASEDITEM(pCurItem)->cyItem = rgwSysMet[SM_CYMENU] / 2;

	  /* Toplevel menus are taller than popdowns. */
	  if (fHires)
	      BASEDITEM(pCurItem)->cyItem -= 2;
	}

      if (yDelta)
	  BASEDITEM(pCurItem)->cyItem += yDelta;

      if (menuHeight)
	  BASEDITEM(pCurItem)->cyItem = menuHeight;

      /* If this is the first item, initialize cMaxHeight.  
       */
      if (cItem == 0)
	  cMaxHeight = BASEDITEM(pCurItem)->cyItem;

      /* Is this a Pull-Down menu? */
      if (fPopupMenu)
	{
	  /* If this item has a break or is the last item... */
	  if ((fMenuBreak = TestMF(BASEDITEM(pCurItem), MRGFBREAK)) || 
	      BASEDMENU(pMenu)->cItems == cItem+1)
	    {
	      /* Keep cMaxWidth around if this is not the last item. */
	      temp = cMaxWidth;
	      if (BASEDMENU(pMenu)->cItems == cItem+1)
		{
		  if (BASEDITEM(pCurItem)->cxItem > cMaxWidth)
		      temp = BASEDITEM(pCurItem)->cxItem;
		}

	      /* Get new width of string from RecalcTabStrings. */
	      temp = RecalcTabStrings(pMenu,
				      cItemBegCol,
				      cItem + (fMenuBreak ? 0 : 1),
				      temp,
				      cxItem);

	      /* If this item has a break, account for it. */
	      if (fMenuBreak)
		{
		  /* Add on the divider line. */
		  cxItem = temp + cxBorder;

		  /* Reset the cMaxWidth to the current item. */
		  cMaxWidth = BASEDITEM(pCurItem)->cxItem;

		  /* Start at the top. */
		  cyItem = yPopupTop;

		  /* Save the item where this column begins. */
		  cItemBegCol = cItem;

		  /* If this item is also the last item, recalc for this 
		     column. */
		  if (BASEDMENU(pMenu)->cItems == cItem+1)
		      temp = RecalcTabStrings(pMenu, cItem, cItem+1, 
                                              cMaxWidth, cxItem);
		}

	      /* If this is the last entry, supply the width. */
	      if (BASEDMENU(pMenu)->cItems == cItem+1)
		  BASEDMENU(pMenu)->cxMenu = temp;
	    }

	  BASEDITEM(pCurItem)->xItem = cxItem;
	  BASEDITEM(pCurItem)->yItem = cyItem;

	  cyItem += BASEDITEM(pCurItem)->cyItem;

	  if (cyItemKeep < cyItem)
	      cyItemKeep = cyItem;
	}
      else
	{
	  /* This a Top Level menu, not a Pull-Down.  
	   */
	  /* Adjust right aligned items before testing for multirow */
	  if (!TestMF(BASEDITEM(pCurItem), MF_BITMAP) && 
              !TestMF(BASEDITEM(pCurItem), MF_OWNERDRAW))
	    {
 	      lpsz = (LPSTR)MAKELONG(BASEDITEM(pCurItem)->hItem, menuStringBase);

	      if (lpsz && *lpsz == CH_HELPPREFIX)
		  BASEDITEM(pCurItem)->cxItem -= cxSysFontChar;
	    }

	  /* If this is a new line or a menu break.  
	   */
	  if ((TestMF(BASEDITEM(pCurItem), MRGFBREAK)) ||
	     (((cxItem + BASEDITEM(pCurItem)->cxItem + cxSysFontChar) > 
		     BASEDMENU(pMenu)->cxMenu) && cItem))
	    {
	      cyItem += cMaxHeight;
	      cyItem += cyBorder;   /* Add space for Help item's top line. */
	      cxItem = xMenuLeft;
	      cMaxHeight = BASEDITEM(pCurItem)->cyItem;
	      BASEDMENU(pMenu)->fFlags |= MFMULTIROW;
	    }

	  BASEDITEM(pCurItem)->yItem = cyItem;

          if (yDelta)
  	    {
	      BASEDITEM(pCurItem)->yItem = cyItem + cyBorder;
	      if (cMaxHeight < BASEDITEM(pCurItem)->cyItem + cyBorder)
		  menuHeight = cMaxHeight = BASEDITEM(pCurItem)->cyItem + cyBorder;
	      else
		{
		  if (cMaxHeight > BASEDITEM(pCurItem)->cyItem)
		      menuHeight = cMaxHeight;
  	        }
	    }

	  BASEDITEM(pCurItem)->xItem = cxItem;
	  cxItem += BASEDITEM(pCurItem)->cxItem;
	}

      if (cMaxWidth < BASEDITEM(pCurItem)->cxItem)
	  cMaxWidth = BASEDITEM(pCurItem)->cxItem;

      if (cMaxHeight != BASEDITEM(pCurItem)->cyItem)
	{
	  if (cMaxHeight < BASEDITEM(pCurItem)->cyItem)
	      cMaxHeight = BASEDITEM(pCurItem)->cyItem;

	  if (!fPopupMenu)
	      menuHeight = BASEDITEM(pCurItem)->cyItem;
	}

      if (!fPopupMenu)
	  cyItemKeep = cyItem + cMaxHeight;

      pCurItem++;

    } /* of for loop */

  BASEDMENU(pMenu)->cyMenu = cyItemKeep + cyBorder - yMenuTop;

  ret = BASEDMENU(pMenu)->cyMenu;

  return(ret);
}

void MBC_RightJustifyMenu(PMENU pMenu)
/* right justifies the menu bar menu. 
 */
{
  register PITEM pItem;
  int            cItem;
  int            iFirstRJItem=-1;
  int            xMenuPos;
  LPSTR          lpMenuString;
  BOOL           fFound = FALSE;

  for (cItem = 0; cItem < BASEDMENU(pMenu)->cItems; cItem++)
    {
      pItem = (PITEM)&BASEDMENU(pMenu)->rgItems[cItem];

      if (iFirstRJItem == -1)
        {
          if (!TestMF(BASEDITEM(pItem), MF_BITMAP) && 
              !TestMF(BASEDITEM(pItem), MF_OWNERDRAW) &&
              BASEDITEM(pItem)->cch)
            {
 	      lpMenuString = (LPSTR)MAKELONG(BASEDITEM(pItem)->hItem, menuStringBase);

              if (*lpMenuString == CH_HELPPREFIX)
                  fFound = TRUE;
            }

          /* Find the first item which is right justified. */
          if (TestMF(BASEDITEM(pItem), MF_HELP) || fFound)
              iFirstRJItem = cItem;
        }
    }

  if (iFirstRJItem != -1)
    {
      xMenuPos = BASEDMENU(pMenu)->cxMenu + BASEDITEM(BASEDMENU(pMenu)->rgItems)->xItem;
      for (cItem = BASEDMENU(pMenu)->cItems-1; cItem >= iFirstRJItem; cItem--)
        {
           pItem = (PITEM)&BASEDMENU(pMenu)->rgItems[cItem];
	   if (BASEDITEM(pItem)->xItem < xMenuPos - BASEDITEM(pItem)->cxItem)
               BASEDITEM(pItem)->xItem = xMenuPos - BASEDITEM(pItem)->cxItem;
           xMenuPos = xMenuPos - BASEDITEM(pItem)->cxItem;
        }
    }    
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  MenuBarCompute() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR MenuBarCompute(register HMENU hMenu,
                              HWND hwndNotify,
                              int yMenuTop, int xMenuLeft, int cxMax)
/* effects: returns the height of the menubar menu. yMenuTop, xMenuLeft, and
 * cxMax are used when computing the height/width of top level menu bars in
 * windows.  
 */
{
  int	 size;
  PMENU  pMenu;

  menuHeight = 0;

  pMenu = (PMENU)LockMenu(hMenu);

  BASEDMENU(pMenu)->hwndNotify = hwndNotify;
  size = MenuComputeHelper(pMenu, hwndNotify, yMenuTop, xMenuLeft, cxMax, 0);

  if (!TestMF(BASEDMENU(pMenu), MFISPOPUP))
    {
      if (menuHeight || TestMF(BASEDMENU(pMenu), MFMULTIROW))
          /* Add a border for the multi-row case. */
          size = MenuComputeHelper(pMenu, hwndNotify, 
                                   yMenuTop, xMenuLeft, cxMax,
                 /* Comment out cyBorder for now because multicolumn top level
		  * menus look better without it. Let's see how this goes. 
		  */
 		 (TestMF(BASEDMENU(pMenu), MFMULTIROW) ? /*cyBorder*/0 :
                                                             0));

      /* Right justification of HELP items is only needed on top level menus. 
       */
      MBC_RightJustifyMenu(pMenu);
    }

  UnlockMenu(hMenu);

  return(size);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RecomputeMenuBarIfNeeded() -					    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR RecomputeMenuBarIfNeeded(hwndNotify, hMenu)

register HWND	hwndNotify;
HMENU		hMenu;
{
  register PMENU    pMenu;
  int		    cxFrame;
  int		    cyFrame;

  pMenu  = LockMenu(hMenu);


  if ((!TestMF(BASEDMENU(pMenu), MFISPOPUP)) &&
      (hMenu != hSysMenu) && (BASEDMENU(pMenu)->hwndNotify != hwndNotify))
    {
      BASEDMENU(pMenu)->hwndNotify = hwndNotify;

      if (TestWF(hwndNotify, WFSIZEBOX))
	{
	  cxFrame = cxSzBorderPlus1;
	  cyFrame = cySzBorder;
	}
      else
	{
	  cxFrame = cxBorder;
	  cyFrame = 0;
	}
      UnlockMenu(hMenu);

      /* The width passed in this call was larger by cxFrame;
       * Fix for Bug #11466 - Fixed by SANKAR - 01/06/92 --
       */
      MenuBarCompute(hMenu, hwndNotify, cyCaption + cyFrame, cxFrame,
              ((hwndNotify->rcWindow.right - hwndNotify->rcWindow.left) - cxFrame * 2) );
    }
  else
      UnlockMenu(hMenu);
}
