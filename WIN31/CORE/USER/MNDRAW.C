/****************************************************************************/
/*									    */
/*  MNDRAW.C -								    */
/*									    */
/*	Menu Painting Routines						    */
/*									    */
/****************************************************************************/
#include "user.h"
#include "menu.h"

#define DPO	   0x00FA0089  /* destination, pattern, or */

void MenuTextOut(PITEM	pItem,
                 HDC    hdc,
                 int    xLeft,
                 int    yTop,
                 LPSTR  lpsz,
                 int    cch,
                 HBRUSH hbrText)
{
  int	  cx;
  LONG	  result;
  char	  menuStr[255];

  /* Put the string on the stack and find where the underline starts. */
  result = GetPrefixCount(lpsz, cch, menuStr, 255);
  TextOut(hdc, xLeft, yTop, (LPSTR)menuStr, cch - HIWORD(result));

  /* Any true prefix characters to underline?  
   */
  if (LOWORD(result) == 0xFFFF)
      return;


  /* For proportional fonts, find starting point of underline.	
   */
  if (!BASEDITEM(pItem)->ulX)
      BASEDITEM(pItem)->ulX = 
	      LOWORD(GetTextExtent(hdc, (LPSTR)menuStr, LOWORD(result)));

  xLeft += BASEDITEM(pItem)->ulX;
  /* Adjust for proportional font when setting the length of the underline and
   * height of text.  
   */
#ifdef KOREA
  /* Korea may use DBCS char as mnemonic, so we always calculate the text
   * extent.  Borrow 'cx' temporarily to see how many bytes we need.
   */
  cx = IsDBCSLeadByte((BYTE)menuStr[LOWORD(result)]) ? 2 : 1;
  BASEDITEM(pItem)->ulWidth =
	 LOWORD( GetTextExtent(hdc, (LPSTR)&(menuStr[LOWORD(result)]), cx)) -
                 cxSysFontOverhang;
#else
  if (!BASEDITEM(pItem)->ulWidth)
      /* Width of underline */
      BASEDITEM(pItem)->ulWidth =
	 LOWORD(GetTextExtent(hdc, (LPSTR)&(menuStr[LOWORD(result)]), 1))-
		 cxSysFontOverhang;
#endif

  cx = BASEDITEM(pItem)->ulWidth;
  /* Get ascent of text (units above baseline) so that underline can be drawn
   * below the text 
   */
#ifdef KOREA
  /* Underline too low for Korea
   */
  yTop += cySysFontAscent;
#else
  yTop += cySysFontAscent+1; 
#endif

  hbrText = SelectObject(hdc, hbrText);
  PatBlt(hdc, xLeft, yTop, cx, 1, PATCOPY);
  if (hbrText)
      SelectObject(hdc, hbrText);
}



void DrawMenuItemCheckMark(HDC            hdc,
                           register PITEM pItem, 
                           HBRUSH         hbrText)
/* effects: Draws the proper check mark for the given item. Note that
 * ownerdraw items shouldnot be passed to this procedure otherwise it will
 * draw a check mark for them and this shouldn't be the case.  
 */
{
  int		   cyCenter;
  register HBITMAP hbm;
  HBITMAP	   hbmSave;
  HBRUSH	   hbrSave;
  HDC		   hdcSrc;
  DWORD		   textColorSave;
  DWORD		   bkColorSave;
  BOOL		   fGrayString = (BOOL)(hdc == hdcGray);

  cyCenter = BASEDITEM(pItem)->cyItem - oemInfoMono.bmCheck.cy;
  if (cyCenter < 0)
      cyCenter = 0;

  if (TestMF(BASEDITEM(pItem), MF_USECHECKBITMAPS))
    {
      /* Use the app supplied bitmaps if available.  
       */
      if (TestMF(BASEDITEM(pItem), MF_CHECKED))
	  hbm = BASEDITEM(pItem)->hbmpCheckMarkOn;
      else
	  hbm = BASEDITEM(pItem)->hbmpCheckMarkOff;

      if (!hbm)
      	goto UseDefaultBitmaps;

      if (hdc == (hdcSrc = hdcBits))
	{
	  if (!(hdcSrc = CreateCompatibleDC(hdcBits)))
	      return;
	}

      if (hbmSave = SelectObject(hdcSrc, hbm))
	{
	  if (!fGrayString)
	    {
	      textColorSave = SetTextColor(hdc, 0x00000000L);
	      bkColorSave   = SetBkColor(hdc, 0x00FFFFFFL);		
	    }

	  hbrSave = SelectObject(hdc, hbrText);

	  /* Magic numbers from BltColor */
	  BitBlt(hdc,
		 (fGrayString ? 0 : BASEDITEM(pItem)->xItem), 
		 (fGrayString ? 0 : BASEDITEM(pItem)->yItem) + (cyCenter / 2),
		 oemInfoMono.bmCheck.cx, oemInfoMono.bmCheck.cy,
		 hdcSrc, 0, 0, 0x00B8074AL);

	  if (!fGrayString)
	    {
	      SetTextColor(hdc, textColorSave);
	      SetBkColor(hdc, bkColorSave);	 
	    }

	  SelectObject(hdcSrc, hbmSave);

	  if (hbrSave)
	      SelectObject(hdc, hbrSave);
	}

      if (hdc == hdcBits)
	  DeleteDC(hdcSrc);
    }
  else
UseDefaultBitmaps:
  if (TestMF(BASEDITEM(pItem), MF_CHECKED))
    {
      /* Use default check mark if no app supplied check mark bits.  
       */
      if (!fGrayString)
	{
	  textColorSave = SetTextColor(hdc, 0x00000000L);
	  bkColorSave	= SetBkColor(hdc, 0x00FFFFFFL);		
	}

      BltColor(hdc, 
	       hbrText,
	       hdcMonoBits,
	       (fGrayString ? 0 : BASEDITEM(pItem)->xItem), 
	       (fGrayString ? 0 : BASEDITEM(pItem)->yItem) + (cyCenter / 2),
	       oemInfoMono.bmCheck.cx, oemInfoMono.bmCheck.cy,
	       resInfoMono.dxCheck, 0, TRUE);	   

      if (!fGrayString)
	{
	  SetTextColor(hdc, textColorSave);
	  SetBkColor(hdc, bkColorSave);	 
	}
    }
}



void SendMenuDrawItemMessage(HDC      hdc,
                             HWND     hwndNotify,
                             WORD     itemAction,
                             HMENU    hMenu,
                             PITEM    pItem)
/* effects: Sends a WM_DRAWITEM message to the owner of the menu (hwndMenu).
 * All state is determined in this routine so HILITE state must be properly
 * set befor entering this routine..  
 */
{
  DRAWITEMSTRUCT dis;

  dis.CtlType	 = ODT_MENU;
  dis.CtlID	 = 0;
  dis.itemID	 = (WORD)BASEDITEM(pItem)->cmdMenu;
  dis.itemAction = itemAction;
  dis.itemState	 =   (TestMF(BASEDITEM(pItem), MF_GRAYED) ? ODS_GRAYED : 0)
		   | (TestMF(BASEDITEM(pItem), MF_CHECKED) ? ODS_CHECKED : 0)
		   | (TestMF(BASEDITEM(pItem), MF_DISABLED) ? ODS_DISABLED : 0)
		   | (TestMF(BASEDITEM(pItem), MF_HILITE) ? ODS_SELECTED : 0);
  dis.hwndItem	 = (HWND)hMenu;
  dis.hDC	 = hdc;
  SetRect(&dis.rcItem, 
          BASEDITEM(pItem)->xItem, 
	  BASEDITEM(pItem)->yItem, 
	  BASEDITEM(pItem)->cxItem+BASEDITEM(pItem)->xItem, 
	  BASEDITEM(pItem)->cyItem+BASEDITEM(pItem)->yItem);
  dis.itemData  = BASEDVAR(menuBase, OWNERDRAWITEM, (BASEDITEM(pItem)->hItem))->itemData;

  SendMessage(hwndNotify, WM_DRAWITEM, 0, (LPARAM)(LPDRAWITEMSTRUCT)&dis);
}



BOOL FAR DrawMenuItem(hdc, hMenu, pMenu, pItem, xLeft, yTop, fInvert)

HDC		hdc;
HMENU		hMenu;
PMENU		pMenu;
register PITEM	pItem;
int		xLeft;
int		yTop;
BOOL		fInvert; /* True if we are being called by MenuInvert */

{
  HDC		hdcSrc;
  HBITMAP	hbmSave;
  HBRUSH	hbrText = sysClrObjects.hbrMenuText;
  DWORD		clrText;
  DWORD		size;
  BOOL		fPopUp;
  BITMAP	bitmap;
  int		cch;
  int		dxTab;
  int		xBeg;
  int		tp;
  int		rp;
  LPSTR		lpsz;
  int		cyTemp;
  RECT		rcItem;
  BOOL		fGrayString; /* True if graystring is calling us. */
  
  /* Are we being called for GrayString?? */
  fGrayString = (BOOL)(hdc == hdcGray);

  /* Is the menu a popup?  
   */
  fPopUp = TestMF(BASEDMENU(pMenu), MFISPOPUP);

  if (TestMF(BASEDITEM(pItem), MF_OWNERDRAW))
    {
      /* If ownerdraw, just set the default menu colors since the app is
       * responsible for handling the rest. 
       */
      SetTextColor(hdc, sysColors.clrMenuText);
      SetBkColor(hdc, sysColors.clrMenu);
    }
  else
  if (!fGrayString)
    {
      /* If we are being called on behalf of graystring, don't set these
       * colors in the graystring hdc otherwise we will mess things up. 
       */

      if (TestMF(BASEDITEM(pItem), MF_HILITE))
	{
	  clrText = sysColors.clrHiliteText;
	  hbrText = sysClrObjects.hbrHiliteText;
	}
      else
	{
	  if (TestMF(BASEDITEM(pItem), MRGFGRAYED))
	    {
	       clrText = sysColors.clrGrayText;
	       hbrText = sysClrObjects.hbrGrayText;
	    }
	  else
	    {
	       clrText = sysColors.clrMenuText;
	       hbrText = sysClrObjects.hbrMenuText;
	    }
	}
 
      SetTextColor(hdc, clrText);

      SetBkColor(hdc, TestMF(BASEDITEM(pItem), MF_HILITE) ? sysColors.clrHiliteBk :
						            sysColors.clrMenu);

      if (fInvert || TestMF(BASEDITEM(pItem), MF_HILITE))
	{
	  /* Only fill the background if we are being called on behalf of of
	   * MenuInvert. This is so that we don't waste time filling the
	   * unselected rect when the menu is first pulled down. 
	   */
	  SetRect((LPRECT)&rcItem,
		  BASEDITEM(pItem)->xItem,
		  BASEDITEM(pItem)->yItem,
		  BASEDITEM(pItem)->xItem + BASEDITEM(pItem)->cxItem,
		  BASEDITEM(pItem)->yItem + BASEDITEM(pItem)->cyItem);

	  FillRect(hdc, &rcItem, 
		   (TestMF(BASEDITEM(pItem), MF_HILITE) ? sysClrObjects.hbrHiliteBk : 
					                  sysClrObjects.hbrMenu));
	}
    }

  if (fPopUp && !TestMF(BASEDITEM(pItem), MF_OWNERDRAW) &&
      (TestMF(BASEDITEM(pItem), MF_CHECKED) || TestMF(BASEDITEM(pItem), MF_USECHECKBITMAPS)))
      /* Draw the check mark for this item if needed. Note that we don't draw
       * check marks for ownerdraw items.  
       */
      DrawMenuItemCheckMark(hdc, pItem, hbrText);



  if (TestMF(BASEDITEM(pItem), MF_BITMAP))
    {
      /* The item is a bitmap so just blt it on the screen.  
       */
      if ((WORD)BASEDITEM(pItem)->hItem >= MENUHBM_MAX)
	{
	  if (hdc == (hdcSrc = hdcBits))
	    {
	      if ((hdcSrc = CreateCompatibleDC(hdcBits)) == NULL)
		  return(FALSE);
	    }

	  GetObject(BASEDITEM(pItem)->hItem, sizeof(bitmap), (LPSTR)&bitmap);

	  if (fPopUp)
	      size = MAKELONG(bitmap.bmWidth, bitmap.bmHeight);
	  else
	      size = MAKELONG(bitmap.bmWidth, 
			  max(bitmap.bmHeight, rgwSysMet[SM_CYMENU]));

	  if (hbmSave = SelectObject(hdcSrc, BASEDITEM(pItem)->hItem))
	    {
	      /* Draw the bitmap leaving some room on the left for the
	       * optional check mark if we are in a popup menu. (as opposed to
	       * a top level menu bar. 
	       */
	      BitBlt(hdc, 
		     xLeft+(fPopUp ? oemInfoMono.bmCheck.cx : 0),
		     yTop, 
		     MAKEPOINT(size).x,
		     ((bitmap.bmHeight < MAKEPOINT(size).y) ? 
				      bitmap.bmHeight : MAKEPOINT(size).y),
		     hdcSrc, 0, 0, SRCCOPY);
	      SelectObject(hdcSrc, hbmSave);

	    }

	  if (hdc == hdcBits)
	      DeleteDC(hdcSrc);

InvertBitmap:
	  if (TestMF(BASEDITEM(pItem), MF_HILITE) && 
	      bitmap.bmPlanes * bitmap.bmBitsPixel > 1)
	    {
	      /* We can't paint the background on color bitmaps... So we will
	       * invert them instead. 
	       */
	      SetRect(&rcItem,
		      BASEDITEM(pItem)->xItem,
		      BASEDITEM(pItem)->yItem,
		      BASEDITEM(pItem)->xItem + BASEDITEM(pItem)->cxItem,
		      BASEDITEM(pItem)->yItem + BASEDITEM(pItem)->cyItem);
	      InvertRect(hdc, &rcItem);
	    }

	}
      else
	{
	  /* This is an internal bitmap code. Can be one of MENUHBM_CHILDCLOSE
	   * or MENUHBM_RESTORE. These are both the same width and height.  
	   */
	  bitmap.bmHeight = rgwSysMet[SM_CYMENU];
	  bitmap.bmWidth  = oemInfo.bmRestore.cx;
	  bitmap.bmPlanes = 1;
	  bitmap.bmBitsPixel = 4;
	  switch ((WORD)BASEDITEM(pItem)->hItem)
	    {
	      case MENUHBM_RESTORE:
		 /* Sleeze so that the restore bitmap will depress instead of
		  * invert when pressed in, just like in the caption of the
		  * main window. 
		  */
		 if (TestMF(BASEDITEM(pItem), MF_HILITE))
		     xBeg = resInfo.dxRestoreD;
		 else
		     xBeg = resInfo.dxRestore;
		 break;

	      case MENUHBM_CHILDCLOSE:
		 xBeg = resInfo.dxClose+cxSize;
		 break;

	      case MENUHBM_MINIMIZE:
		 if (TestMF(BASEDITEM(pItem), MF_HILITE))
		     xBeg = resInfo.dxReduceD;
		 else
		     xBeg = resInfo.dxReduce;
		 break;
	    }

	  BitBlt(hdc,
		 xLeft+(fPopUp ? oemInfoMono.bmCheck.cx : 0),
		 yTop, 
		 bitmap.bmWidth,
		 bitmap.bmHeight,
		 hdcBits, 
		 xBeg,
		 0, SRCCOPY);

	  if ((WORD)BASEDITEM(pItem)->hItem != MENUHBM_RESTORE &&
	       (WORD)BASEDITEM(pItem)->hItem != MENUHBM_MINIMIZE)
	      /* Check if the bitmap needs to be inverted */
	      goto InvertBitmap;
	}
    }
  else
  if (TestMF(BASEDITEM(pItem), MF_OWNERDRAW))
    {
      /* Send drawitem message since this is an ownerdraw item.	 
       */
      SendMenuDrawItemMessage(hdc, 
                              BASEDMENU(pMenu)->hwndNotify,
			      (fInvert ? ODA_SELECT : ODA_DRAWENTIRE),
			      hMenu, 
			      pItem);
    }
  else
    {
      /* This item is a text string item. Display it.  
       */
      yTop += cySysFontExternLeading;

      cyTemp = BASEDITEM(pItem)->cyItem - (cySysFontChar + cySysFontExternLeading + 1);

      if (cyTemp > 0)
	  yTop += (cyTemp >> 1);

#if 0
      if (pItem->hItem == NULL)
	  return(TRUE);
#endif

      /* BYTE ALIGNMENT OF STRINGS: If the window is byte aligned, then this
       * will put the string out on byte boundaries.  Note that we must take
       * into account cxBorder since the rcWindow is byte aligned, but the DC
       * is with respect to rcClient.  
       */

      xBeg = xLeft + (fPopUp ?
	     (((oemInfoMono.bmCheck.cx + cxBorder + 7) & 0xFFF8) - cxBorder) :
		cxSysFontChar);

      dxTab = BASEDITEM(pItem)->dxTab;

      if (BASEDITEM(pItem)->hItem)
	{
          lpsz = (LPSTR)MAKELONG(BASEDITEM(pItem)->hItem, menuStringBase);

          cch = lstrlen(lpsz);
	  if (*lpsz == CH_HELPPREFIX  && !fPopUp)
	    {
   	      /* Skip help prefix character.
	       */
  	      lpsz++;
	      cch--;
    	    }
	}
      else
	  lpsz = NULL;

      if (lpsz) 
	{
	  /* tp will contain the character position of the \t indicator
	   * in the menu string.  This is where we add a tab to the string.
	   *
	   * rp will contain the character position of the \a indicator
	   * in the string.  All text following this is right aligned.
	   */
	  tp = FindCharPosition((LPSTR)lpsz, '\t');
	  rp = FindCharPosition((LPSTR)lpsz, '\t' - 1);

	  if (rp && rp != cch)
	    {
	      /* Display all the text up to the \a */
	      MenuTextOut(pItem, hdc, xBeg, yTop, (LPSTR)lpsz, rp, hbrText);
	      /* Do we also have a tab beyond the \a ?? */
	      if (tp > rp + 1)
		{
		  /*Menu*/PSTextOut(hdc, dxTab -
		    (int)PSMGetTextExtent(hdc, (LPSTR)lpsz + rp + 1, 
					  tp - rp - 1), yTop,
		      (LPSTR)lpsz + rp + 1, tp - rp - 1);
		}
	    }
	  else
	    {
	      /* Display text up to the tab position */
	      if (tp && rp == cch)
		  MenuTextOut(pItem, hdc, 
			      xBeg, yTop, (LPSTR)lpsz, tp, hbrText);
	    }

	  /* Any text left to display (like after the tab) ?? */
	  if (tp < cch - 1)
	      /*Menu*/PSTextOut(hdc, dxTab + /*dxSpc*/cxSysFontChar, yTop, 
				(LPSTR)lpsz + tp + 1, cch - tp - 1);

	}
    }

  if (fPopUp && TestMF(BASEDITEM(pItem), MF_POPUP))
    {
      /* This item has a hierarchical popup associated with it. Draw the
       * bitmap dealy to signify its presence. Note we check if fPopup is set
       * so that this isn't drawn for toplevel menus that have popups.	
       */
      BltColor(hdc,
	       hbrText,
	       hdcBits,
	       BASEDITEM(pItem)->xItem+BASEDITEM(pItem)->cxItem-oemInfo.bmMenuArrow.cx-1,
	       (fGrayString ? 0 : BASEDITEM(pItem)->yItem)+
			max((BASEDITEM(pItem)->cyItem-oemInfo.bmMenuArrow.cy)/2,0),
	       oemInfo.bmMenuArrow.cx,
	       oemInfo.bmMenuArrow.cy,
	       resInfo.dxMenuArrow,
	       0,
	       TRUE);
    }

  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MenuPrint() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL CALLBACK MenuPrint(hdc, lParam, cch)

HDC  hdc;
LPARAM lParam;
int  cch;
/* effects: This is the call back function for graystring. It is used when we
 * need to gray disabled menu items and we don't have a solid gray brush. It
 * isn't used for ownerdraw items since they should handle their own graying.
 */
{
  BOOL	returnValue;
  PMENU pMenu = LockMenu((HANDLE)HIWORD(lParam));


  returnValue = DrawMenuItem(hdc, (HMENU)HIWORD(lParam), pMenu,
			     (PITEM)LOWORD(lParam), 0, 0, FALSE);

  UnlockMenu((HANDLE)HIWORD(lParam));

  return(returnValue);
}

// This function is called by DrawWindowFrame() to draw the menu bar.
// cxFrame and cyFrame are the window border inset amounts.
//
void FAR MenuBarDraw(HWND hwnd, HDC hdc, int cxFrame, int cyFrame)
{
    int cxMenuMax;
    int yTop;
    PMENU pMenu = (PMENU)hwnd->hMenu;
    RECT rc;
    BOOL fClipped = FALSE;

    cxFrame += cxBorder;
    yTop = cyFrame;
    if (TestWF(hwnd, WFCAPTION))
        yTop += cyCaption;

    // Calculate maximum available horizontal real estate
    //
    cxMenuMax = (hwnd->rcWindow.right - hwnd->rcWindow.left) - cxFrame * 2;

    // If the menu has switched windows, or if either count is 0,
    // then we need to recompute the menu width.
    //
    if (hwnd != BASEDMENU(pMenu)->hwndNotify ||
            BASEDMENU(pMenu)->cxMenu == 0 ||
            BASEDMENU(pMenu)->cyMenu == 0)
    {
        BASEDMENU(pMenu)->hwndNotify = hwnd;

        MenuBarCompute((HMENU)pMenu, hwnd, yTop, cxFrame, cxFrame + cxMenuMax);
    }

    SetRect(&rc, cxFrame, yTop, cxFrame + BASEDMENU(pMenu)->cxMenu,
            yTop + BASEDMENU(pMenu)->cyMenu);

    // If the menu rectangle is wider than allowed, or the
    // bottom would overlap the size border, we need to clip.
    //
    if (BASEDMENU(pMenu)->cxMenu > cxMenuMax ||
            rc.bottom > ((hwnd->rcWindow.bottom - hwnd->rcWindow.top)
            - cyFrame - cyBorder))
    {
        fClipped = TRUE;

        SaveVisRgn(hdc);
        IntersectVisRect(hdc, hwnd->rcWindow.left + rc.left,
                              hwnd->rcWindow.top,
                              hwnd->rcWindow.left + rc.left + cxMenuMax,
                              hwnd->rcWindow.bottom - cyFrame - cyBorder);
    }

    // Erase the menu background
    //
    rc.bottom = rc.bottom - cyBorder;
    FillRect(hdc, &rc, sysClrObjects.hbrMenu);

    // Draw in border below menu
    //
    rc.top = rc.bottom;
    rc.bottom += cyBorder;
    FillRect(hdc, &rc, sysClrObjects.hbrWindowFrame);

    // Finally, draw the menu itself.
    //
    MenuDraw(hwnd, hdc, (HMENU)pMenu);

    if (fClipped)
        RestoreVisRgn(hdc);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  MenuDraw() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void MenuDraw(hwnd, hdc, hMenu)

HWND  hwnd;
HDC   hdc;
HMENU hMenu;
/* effects: Draws the menu.  
 */
{
  register PITEM pItem;
  register PMENU pMenu;
  int		 i;
  RECT		 rcItem;
  BOOL		 fCheapGray;
#ifdef JAPAN
  BOOL		 fMenuModeChanged = FALSE;
#endif

  if (!hMenu)
      return;

  pMenu = LockMenu(hMenu);
  pItem = (PITEM)&BASEDMENU(pMenu)->rgItems[0];

#ifdef JAPAN
  /* set menu changed flag */
  if (KanjiMenuMode != BASEDMENU(pMenu)->MenuMode) {
      BASEDMENU(pMenu)->MenuMode = KanjiMenuMode;   // update menu mode
      fMenuModeChanged = TRUE;			    // recompute underline width
  }
#endif

  SetBkMode(hdcBits, TRANSPARENT);

  for (i=0; i < BASEDMENU(pMenu)->cItems; i++)
    {
      SetRect((LPRECT)&rcItem, 
	      BASEDITEM(pItem)->xItem, BASEDITEM(pItem)->yItem,
	      BASEDITEM(pItem)->xItem + BASEDITEM(pItem)->cxItem,
	      BASEDITEM(pItem)->yItem + BASEDITEM(pItem)->cyItem);

#ifdef JAPAN
      /* Need to recompute mnemonic underline's width if kanjimode
       * is changed
       */
      if (fMenuModeChanged) {
	  BASEDITEM(pItem)->ulX = 0;
	  BASEDITEM(pItem)->ulWidth = 0;
      }
#endif

      if (TestMF(BASEDITEM(pItem), MRGFBREAK) == (MRGFBREAK & (MRGFBREAK >> 1)) &&
	  TestMF(BASEDMENU(pMenu), MFISPOPUP))
	{
	  /* Draw the vertical menu separator between columns of items.	 
	   */
	  SelectObject(hdc, sysClrObjects.hbrWindowFrame);
	  PatBlt(hdc, BASEDITEM(pItem)->xItem - cxBorder, 0, cxBorder, 
		 BASEDMENU(pMenu)->cyMenu, PATCOPY);
	}

      if (TestMF(BASEDITEM(pItem), MF_SEPARATOR))
	{
	  /* Draw the horizontal seperating line.  
	   */
	  SelectObject(hdc, sysClrObjects.hbrWindowFrame);
	  PatBlt(hdc, BASEDITEM(pItem)->xItem, 
                 BASEDITEM(pItem)->yItem + (BASEDITEM(pItem)->cyItem / 2),
		 BASEDITEM(pItem)->cxItem, 1, PATCOPY);
	}
      else
	{
	  /* For grayed menu items in color.  
	   */
	  fCheapGray = TRUE;
	  if (TestMF(BASEDITEM(pItem), MRGFGRAYED) && !TestMF(BASEDITEM(pItem), MF_OWNERDRAW))
	    {
	      if (sysColors.clrGrayText)
		{
		  if (TestMF(BASEDITEM(pItem),MF_HILITE))
		      /* If we have a solid gray brush, use it instead of
		       * GrayString. However, if we are hiliting a grayed
		       * item, we always want to GrayString it so that it is
		       * more obvious to the user that the item in disabled.
		       */
		      goto GrayStringHilitedItem;

                  if (sysColors.clrMenu == sysColors.clrGrayText)
                      /* Also, if the user wants grey menus, use GrayString so
		       * that disabled items show up better.
		       */
                      goto GrayStringItem;

		  
		  fCheapGray = FALSE;
		  goto Draw;
		}

	      if (TestMF(BASEDITEM(pItem), MF_HILITE))
		{
GrayStringHilitedItem:
		  /* Note that this has been skipped if we are ownerdraw */
		  SetTextColor(hdc, sysColors.clrHiliteText);
		  SetBkColor(hdc, sysColors.clrHiliteBk);
		  FillRect(hdc, (LPRECT)&rcItem, sysClrObjects.hbrHiliteBk);
		}
GrayStringItem:
	      if (!(IGrayString(hdc,
			       TestMF(BASEDITEM(pItem),MF_HILITE) ? 
				      sysClrObjects.hbrHiliteText :
				      sysClrObjects.hbrMenuText,
			       (GRAYSTRINGPROC)MenuPrint,
			       MAKELPARAM(pItem, hMenu),
			       TRUE,
			       BASEDITEM(pItem)->xItem, BASEDITEM(pItem)->yItem, 
			       BASEDITEM(pItem)->cxItem, BASEDITEM(pItem)->cyItem)))
		  goto Draw;
	    }
	  else
	    {
	      fCheapGray = FALSE;
Draw:
	      DrawMenuItem(hdc, hMenu, pMenu, pItem, 
			   BASEDITEM(pItem)->xItem, BASEDITEM(pItem)->yItem, 
			   FALSE);

	      /* If cheap gray, do the best we can. */

	      if (fCheapGray)
		{
		  SelectObject(hdc, hbrGray);
		  PatBlt(hdc, BASEDITEM(pItem)->xItem, BASEDITEM(pItem)->yItem, 
			 BASEDITEM(pItem)->cxItem, BASEDITEM(pItem)->cyItem, DPO);
		}

	    }
	}

      ++pItem;
    }

  SetBkMode(hdc, OPAQUE);
  UnlockMenu(hMenu);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawMenuBar() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API IDrawMenuBar(register HWND hwnd)

{
  if (CheckHwnd(hwnd) && !TestwndChild(hwnd))
      RedrawFrame(hwnd);
}



WORD FAR MenuInvert(hwnd, hMenu, itemNumber, hwndNotify, fOn)
HWND  hwnd;
HMENU hMenu;
int   itemNumber;
HWND  hwndNotify;
BOOL  fOn;
/* effects: returns the item flags of the item being inverted. 0 if no item.  
 */
{
  PMENU         pMenu;
  PITEM         pItem;
  HDC           hdc;
  int           y;
  RECT          rcItem;
  BOOL          fSysMenuIcon=FALSE;
  HMENU         hSysMenu;
  WORD          ret;
  BOOL          fClipped = FALSE;

  if (itemNumber < 0)
    {
      SendMenuSelect(hwndNotify, hMenu, itemNumber);
      return(0);
    }


  pMenu = LockMenu(hMenu);

  if (!TestMF(BASEDMENU(pMenu), MFISPOPUP))
    {
      hSysMenu = GetSysMenuHandle(hwndNotify);
      if (hMenu == hSysMenu)
	{
	  PositionSysMenu(hwndNotify, hSysMenu);
	  fSysMenuIcon = TRUE;
	}
    }


  pItem = &BASEDMENU(pMenu)->rgItems[itemNumber];

  ret = BASEDITEM(pItem)->fFlags;

  if (!TestMF(BASEDMENU(pMenu), MFISPOPUP) && IsIconic(hwndNotify))
      /* Skip inverting top level menus if the window is iconic.  
       */
      goto JustUnlockMenu;


  /* Is this a separator? */
  if (TestMF(BASEDITEM(pItem), MF_SEPARATOR))
      goto SendSelectMsg;

  if ((BOOL)TestMF(BASEDITEM(pItem), MF_HILITE) == (BOOL)fOn)
    {
      /* Item's state isn't really changing. Just return.  
       */
      goto JustUnlockMenu;
    }

  y = BASEDITEM(pItem)->cyItem;
  SetRect(&rcItem,
      BASEDITEM(pItem)->xItem,
      BASEDITEM(pItem)->yItem,
      BASEDITEM(pItem)->xItem + BASEDITEM(pItem)->cxItem,
      BASEDITEM(pItem)->yItem + y);

  if (TestMF(BASEDMENU(pMenu), MFISPOPUP))
      hdc = GetDC(hwnd);
  else
    {
      hdc = GetWindowDC(hwnd);
      if (TestWF(hwnd, WFSIZEBOX) && !fSysMenuIcon)
	{
	  /* If the window is small enough that some of the menu bar has been
	   * obscured by the frame, we don't want to draw on the bottom of the
	   * sizing frame.  Note that we don't want to do this if we are
	   * inverting the system menu icon since that will be clipped to the
	   * window rect.  (otherwise we end up with only half the sys menu
	   * icon inverted) 
	   */
          int xMenuMax = (hwnd->rcWindow.right - hwnd->rcWindow.left) - cxSzBorderPlus1;

          if (rcItem.right > xMenuMax ||
                  rcItem.bottom > ((hwnd->rcWindow.bottom - hwnd->rcWindow.top)
                  - cySzBorderPlus1))
            {
              fClipped = TRUE;
              SaveVisRgn(hdc);
              IntersectVisRect(hdc, hwnd->rcWindow.left + rcItem.left,
                                    hwnd->rcWindow.top + rcItem.top,
                                    hwnd->rcWindow.left + xMenuMax,
                                    hwnd->rcWindow.bottom - cySzBorderPlus1);
            }
	}
    }


  if (fOn)
      SetMF(BASEDITEM(pItem), MF_HILITE);
  else
      ClearMF(BASEDITEM(pItem), MF_HILITE);

  if (fSysMenuIcon)
    {
      InvertRect(hdc, &rcItem);
    }
  else
    {
       if (TestMF(BASEDITEM(pItem), MRGFGRAYED) &&
	   !TestMF(BASEDITEM(pItem),MF_OWNERDRAW) &&
	   (!sysColors.clrGrayText || TestMF(BASEDITEM(pItem), MF_HILITE) ||
            (sysColors.clrGrayText == sysColors.clrMenu)))
	 {
	   SetBkColor(hdc, 
		      TestMF(BASEDITEM(pItem),MF_HILITE) ? sysColors.clrHiliteBk :
						sysColors.clrMenu);
	   SetTextColor(hdc,
			(TestMF(BASEDITEM(pItem), MF_HILITE)) ? sysColors.clrHiliteText :
						     sysColors.clrMenuText);
	   FillRect(hdc, 
		    &rcItem, 
		    TestMF(BASEDITEM(pItem),MF_HILITE) ? sysClrObjects.hbrHiliteBk :
					      sysClrObjects.hbrMenu);

	   if (!(IGrayString(hdc,
			    TestMF(BASEDITEM(pItem),MF_HILITE) ? 
				    sysClrObjects.hbrHiliteText :
				    sysClrObjects.hbrMenuText,
			    (GRAYSTRINGPROC)MenuPrint,
			    MAKELPARAM(pItem, hMenu),
			    TRUE,
			    BASEDITEM(pItem)->xItem, BASEDITEM(pItem)->yItem, 
			    BASEDITEM(pItem)->cxItem, BASEDITEM(pItem)->cyItem)))
	       goto Draw;
	 }
       else
	 {
Draw:
	    DrawMenuItem(hdc, hMenu, pMenu, pItem, 
		   BASEDITEM(pItem)->xItem, BASEDITEM(pItem)->yItem, TRUE);
	 }
    }

  if (fClipped)
      RestoreVisRgn(hdc);

  if (TestMF(BASEDMENU(pMenu), MFISPOPUP))
      ReleaseDC(hwnd, hdc);
  else
      InternalReleaseDC(hdc);


SendSelectMsg:
  /* Unlock the menu before sending the WM_MENUSELECT message so that we don't
   * get rips for freeing a locked object if app gp faults while processing
   * MENUSELECT... 
   */
  UnlockMenu(hMenu);
  if (fOn)
      /* Just send select msg if we are selecting an item. 
       */
      SendMenuSelect(hwndNotify, hMenu, itemNumber);

  return(ret);

JustUnlockMenu:
  UnlockMenu(hMenu);

  return(ret);
}
