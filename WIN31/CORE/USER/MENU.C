#include "user.h"
#include "menu.h"
#include "winmgr.h"
#include "woahack.h"

BOOL FAR SwitchToAlternateMenu(PPOPUPMENU ppopupMenu)
/* effects: Switches to the alternate popupmenu. Returns TRUE if we switch
 * else FALSE.  
 */
{
  HMENU hSwap;

  if (!ppopupMenu->fIsMenuBar || !ppopupMenu->alternateHMenu)
      /* Do nothing if no menu or not top level menu bar. 
       */
      return(FALSE);

  /* Select no items in the current menu. 
   */

  MenuSelectItemHandler(ppopupMenu, -1);

  hSwap = ppopupMenu->alternateHMenu;
  ppopupMenu->alternateHMenu = ppopupMenu->hMenu;
  ppopupMenu->hMenu = hSwap;
  ppopupMenu->fFirstClick = 0;
   /*
   ** Set fSysMenu -- used in SendMenuSelect()
   */
   if (!TestWF(ppopupMenu->hwndNotify, WFSYSMENU))
      fSysMenu = FALSE;
   else if (ppopupMenu->hwndNotify->hSysMenu)
      fSysMenu = (ppopupMenu->hwndNotify->hSysMenu == ppopupMenu->hMenu);
   else
      fSysMenu = (hSysMenu == ppopupMenu->hMenu);

   ppopupMenu->fIsSystemMenu = fSysMenu;

  return(TRUE);
}


void MenuDestroyHandler(register PPOPUPMENU ppopupMenu)
/* effects: cleans up after this menu 
 */
{
  register PMENU pMenu;
  PITEM          pItem;

  if (!ppopupMenu)
      return;

  if (ppopupMenu->hwndNextPopup)
      SendMessage(ppopupMenu->hwndNextPopup, MN_CLOSEHIERARCHY, 0, 0L);


  if (ppopupMenu->hMenu)
    {
      if (ppopupMenu->posSelectedItem != -1)
        {
          pMenu = (PMENU)LockMenu(ppopupMenu->hMenu);

          /* Unset the hilite bit on the hilited item. 
	   */
          pItem = &BASEDMENU(pMenu)->rgItems[ppopupMenu->posSelectedItem];
          BASEDITEM(pItem)->fFlags &= ~MF_HILITE;

          UnlockMenu(ppopupMenu->hMenu);
        }
    }

  if (ppopupMenu->idShowTimer)
      KillTimer(ppopupMenu->hwndPopupMenu, ppopupMenu->idShowTimer);

  if (ppopupMenu->idHideTimer)
      KillTimer(ppopupMenu->hwndPopupMenu, ppopupMenu->idHideTimer);

  if (ppopupMenu->hwndPopupMenu != hwndRealPopup)
    {
      /* Careful, don't muck with the precreated popup menu window. 
       */
      SetWindowWord(ppopupMenu->hwndPopupMenu, 0, 0);

      FreePopupMenu(ppopupMenu);
    }
}


void MenuPaintHandler(HWND hwnd, PPOPUPMENU ppopupMenu, HDC hdc)
/* effects: Draws the popup menu 
 */
{
  RECT   rcWin;
  HBRUSH hbrOld;
  int    CXSHADOW = cxBorder;
  int    CYSHADOW = cyBorder;

  GetClientRect(hwnd, &rcWin);
  rcWin.right -= CXSHADOW;
  rcWin.bottom -= CYSHADOW;
  FillRect(hdc, &rcWin, sysClrObjects.hbrMenu);


  /* Now draw the frame.
   */
  DrawFrame(hdc, &rcWin, 1, DF_WINDOWFRAME);

  /* For menu shadows
   */
  hbrOld = SelectObject(hdc, sysClrObjects.hbrGrayText);  

  rcWin.top = rcWin.bottom;
  rcWin.bottom = rcWin.top + CYSHADOW;
  rcWin.left += CXSHADOW;
  PatBlt(hdc, rcWin.left, rcWin.top, rcWin.right - rcWin.left,
	 rcWin.bottom - rcWin.top, PATCOPY);


  rcWin.top = CYSHADOW;
  rcWin.left = rcWin.right;
  rcWin.right = rcWin.left + CXSHADOW;
  PatBlt(hdc, rcWin.left, rcWin.top, rcWin.right - rcWin.left,
	 rcWin.bottom - rcWin.top, PATCOPY);

  if (hbrOld)
      SelectObject(hdc, hbrOld);

  /* Draw interior of menu
   */
  MenuDraw(hwnd, hdc, ppopupMenu->hMenu);
}


void FAR MenuCharHandler(PPOPUPMENU ppopupMenu, WORD character)
/* effects: Handles char messages for the given menu. This procedure is called
 * directly if the menu char is for the top level menu bar else it is called
 * by the menu window proc on behalf of the window that should process the
 * key.
 */
{
  PMENU pMenu;
  BOOL  fHierarchyWasDropped = FALSE;
  WORD  flags;
  LRESULT result;
  int   item;
  int   item2;
  int   matchType;
  LPINT lpintMatch = (LPINT)&matchType;
  BOOL  fFoundMatch = FALSE;

  pMenu = LockMenu(ppopupMenu->hMenu);

   item = MKF_FindMenuChar(pMenu, character, ppopupMenu->posSelectedItem, lpintMatch);

   if (item != -1)
   {
      int   item1;
      int   firstItem = item;
      PITEM pItem = &BASEDMENU(pMenu)->rgItems[item];

      /* 
      ** Find first ENABLED menu item with the given mnemonic 'character'
      ** !!!  If none found, exit menu loop  !!!
      */
      while (BASEDITEM(pItem)->fFlags & MRGFDISABLED)
      {
         item = MKF_FindMenuChar(pMenu, character, item, lpintMatch);
         if (item == firstItem)
         {
            MenuCancelMenus(ppopupMenu->rootPopupMenu, 0, FALSE, 0L);
            return;
         }
         pItem = &BASEDMENU(pMenu)->rgItems[item];
      }
      item1 = item;

      /*
      ** Find next ENABLED menu item with the given mnemonic 'character'
      ** This is to see if we have a DUPLICATE MNEMONIC situation
      */
      do
      {
         item = MKF_FindMenuChar(pMenu, character, item, lpintMatch);
         pItem = &BASEDMENU(pMenu)->rgItems[item];
      } while ((BASEDITEM(pItem)->fFlags & MRGFDISABLED) && (item != firstItem));
      item2 = (firstItem == item) ? item1 : item;

      item = item1;
   }

  UnlockMenu(ppopupMenu->hMenu);

  if ((item == -1) && ppopupMenu->fIsMenuBar && character == ' ')
    {
      /* Handle the case of the user cruising through the top level menu bar
       * without any popups dropped. We need to handle switching to and from
       * the system menu.
       */
      if (ppopupMenu->fIsSystemMenu)
        {
          /* If we are on the system menu and user hits space, bring down the
	   * system menu.
	   */
          item = item2 = 0;
        }
      else
        {
          if (ppopupMenu->alternateHMenu)
            {
              /* We are not currently on the system menu but one exists. So
	       * switch to it and bring it down.
	       */
              item = item2 = 0;
              goto SwitchToAlternate;
            }
        }
    }

  if ((item == -1) && ppopupMenu->fIsMenuBar && ppopupMenu->alternateHMenu)
    {
      /* No matching item found on this top level menu (could be either the
       * system menu or the menu bar). We need to check the other menu.
       */
      pMenu = LockMenu(ppopupMenu->alternateHMenu);
      item = MKF_FindMenuChar(pMenu, character, 0, lpintMatch);
      UnlockMenu(ppopupMenu->alternateHMenu);
      if (item != -1)
        {
SwitchToAlternate:
          SwitchToAlternateMenu(ppopupMenu);
          MenuCharHandler(ppopupMenu, character);
          return;
        }
    }

  if (item == -1)
    {
      if (ppopupMenu->fIsSystemMenu)
          flags = MF_SYSMENU;
      else
          flags = 0;
      if (!ppopupMenu->fIsMenuBar)
          flags |= MF_POPUP;

      result = SendMessage(ppopupMenu->hwndNotify, WM_MENUCHAR, (WPARAM)character,
			   MAKELPARAM(flags, ppopupMenu->hMenu));

      switch (HIWORD(result))
        {
          case 0:
            MessageBeep(0);
            return;

          case 1:
            MenuCancelMenus(ppopupMenu->rootPopupMenu, 0, FALSE, 0L);
            return;

          case 2:
            item = LOWORD(result);
            fFoundMatch = TRUE;
            break;
        }
    }

  if (item != -1)
    {
      if (!fFoundMatch)
        {
          /* If two items have the same mnemonic, then we have to go through
	   * confirmation. 
	   */
          if ((item == item2))
              fFoundMatch = TRUE;
        }

      MenuSelectItemHandler(ppopupMenu, item);
      if (fFoundMatch)
          MenuKeyDownHandler(ppopupMenu, VK_RETURN);
      return;
    }
}

void FAR MenuKeyDownHandler(register PPOPUPMENU ppopupMenu, WORD key)
/* effects: Handles a keydown for the given menu. 
 */
{
  LRESULT dwMDIMenu;
  PMENU pMenu;
  PITEM pItem;
  int   item;
  BOOL  fHierarchyWasDropped = FALSE;
  WORD  flags;

  if (ppopupMenu->rootPopupMenu->fMouseButtonDown)
      /* Blow off keyboard if mouse down.
       */
      return;

  switch (key)
    {
      case VK_MENU:
      case VK_F10:
        if (winOldAppHackoMaticFlags & WOAHACK_CHECKALTKEYSTATE)
          {
            /* Winoldapp is telling us to put up/down the system menu.  Due to
	     * possible race conditions, we need to check the state of the alt
	     * key before throwing away the menu. 
	     */
            if (winOldAppHackoMaticFlags & WOAHACK_IGNOREALTKEYDOWN)
                return;
          }
        MenuCancelMenus(ppopupMenu->rootPopupMenu, 0, 0, 0L);
        return;
        break;

      case VK_ESCAPE:
        /* Escape key was hit. Get out of one level of menus.  If no active
	 * popups or we are minimized and there are no active popups below
	 * this or if this is a 2.x application, we need to get out of menu
	 * mode.  Otherwise, we popup up one level in the hierarchy.  
	 */
        if (LOWORD(GetExpWinVer(ppopupMenu->hwndNotify->hInstance)) < VER ||
            ppopupMenu->fIsMenuBar || 
            ppopupMenu==ppopupMenu->rootPopupMenu)
          {
            MenuCancelMenus(ppopupMenu->rootPopupMenu, 0, 0, 0L);
          }
        else
          {
            /* Pop back one level of menus. 
	     */
            if (ppopupMenu->fHasMenuBar && 
                ppopupMenu->hwndPrevPopup == ppopupMenu->hwndNotify)
              {
                PPOPUPMENU ppopupMenuRoot = ppopupMenu->rootPopupMenu;

                /* We are on a menu bar hierarchy and there is only one popup
		 * visible. We have to cancel this popup and put focus back on
		 * the menu bar.
		 */
                if (IsIconic(ppopupMenuRoot->hwndNotify))
                    /* However, if we are iconic, there really is no menu bar
		     * so lets make it easier for users and get out of menu
		     * mode completely.
		     */
                    MenuCancelMenus(ppopupMenuRoot, 0, FALSE, 0L);
                else
                    MenuCloseHierarchyHandler(ppopupMenuRoot);
              }
            else
                SendMessage(ppopupMenu->hwndPrevPopup,
                            MN_CLOSEHIERARCHY, 0, 0L);
          }
        return;
        break;

      case VK_UP:
      case VK_DOWN:
        if (ppopupMenu->fIsMenuBar)
          {
            /* If we are on the top level menu bar, try to open the popup if
	     * possible.
	     */
            if (MenuOpenHierarchyHandler(ppopupMenu) == (HWND)-1)
                // Menu was destroyed.
                return;
            if (ppopupMenu->fHierarchyDropped)
                /* If hierarchy dropped, select the first item in the
		 * hierarchy. 
		 */
                SendMessage(ppopupMenu->rootPopupMenu->hwndActivePopup, MN_SELECTFIRSTVALIDITEM, 0, 0L);
          }
        else
          {
            pMenu= LockMenu(ppopupMenu->hMenu);
            item = FindNextValidMenuItem(pMenu, ppopupMenu->posSelectedItem,
                                         (key == VK_UP ? -1 : 1), TRUE);
            UnlockMenu(ppopupMenu->hMenu);
            MenuSelectItemHandler(ppopupMenu, item);
          }
        return;
        break;

      case VK_LEFT:
      case VK_RIGHT:
        if (!ppopupMenu->fIsMenuBar && key == VK_RIGHT &&
            !ppopupMenu->hwndNextPopup)
          {
            /* Try to open the hierarchy at this item if there is one.
	     */
            if (MenuOpenHierarchyHandler(ppopupMenu) == (HWND)-1)
                // Menu was destroyed.
                return;
            if (ppopupMenu->fHierarchyDropped)
              {
                /* If hierarchy dropped, select the first item in the
		 * hierarchy. 
		 */
                SendMessage(ppopupMenu->rootPopupMenu->hwndActivePopup, MN_SELECTFIRSTVALIDITEM, 0, 0L);
                return;
              }
          }

        if (ppopupMenu->hwndNextPopup)
          {
            fHierarchyWasDropped = TRUE;
            MenuCloseHierarchyHandler(ppopupMenu);
            if (key == VK_LEFT && !ppopupMenu->fIsMenuBar)
                return;
          }


        pMenu= LockMenu(ppopupMenu->hMenu);
        item = MKF_FindMenuItemInColumn(pMenu,
                                        ppopupMenu->posSelectedItem,
                                        (key == VK_LEFT ? -1 : 1),
                                        (ppopupMenu->fHasMenuBar && (ppopupMenu == ppopupMenu->rootPopupMenu)));
        UnlockMenu(ppopupMenu->hMenu);

        if (item == -1)
          {
            /* No valid item found in the given direction so send it up to our
	     * parent to handle. 
	     */
            if (ppopupMenu->fHasMenuBar && 
                ppopupMenu->hwndPrevPopup == ppopupMenu->hwndNotify)
              {
                /* Go to next/prev item in menu bar since a popup was down and
		 * no item on the popup to go to. 
		 */
                MenuKeyDownHandler(ppopupMenu->rootPopupMenu, key);
                return;
              }

            if (ppopupMenu == ppopupMenu->rootPopupMenu)
              {
                if (!ppopupMenu->fIsMenuBar)
                    /* No menu bar associated with this menu so do nothing. 
		     */
                    return;
              }
            else
              {
		SendMessage(ppopupMenu->hwndPrevPopup, WM_KEYDOWN, (WPARAM)key, 0L);
                return;
              }
          }


         if (!ppopupMenu->fIsMenuBar)
         {
            if (item != -1)
               MenuSelectItemHandler(ppopupMenu, item);
            return;
         }
         else
         {
            /*
            ** Special handling if keydown occurred on a menu bar.
	         */
            if (item == -1)
            {
	       if (TestWF(ppopupMenu->hwndNotify, WFSYSMENU) && (dwMDIMenu = SendMessage(ppopupMenu->hwndNotify, WM_NEXTMENU, (WPARAM)key,
		  MAKELPARAM((ppopupMenu->fIsSystemMenu) ? GetSubMenu(ppopupMenu->hMenu, 0) : ppopupMenu->hMenu, 0))))
               {
                  /*
                  ** We have to switch from the frame's menu
                  ** to the client's menu or vice versa
                  */
                  HWND  hwnd  = (HWND)HIWORD(dwMDIMenu);

                  MenuSelectItemHandler(ppopupMenu, -1);

                  fSysMenu = TRUE;
                  ppopupMenu->alternateHMenu = NULL;
                  ppopupMenu->fFirstClick = 0;
                  ppopupMenu->hMenu = (HMENU)LOWORD(dwMDIMenu);

                  ppopupMenu->hwndNotify = ppopupMenu->hwndPopupMenu = hwnd;
                  
                  /* ---- NECESSARY CONFUSION ----
                  ** GetSystemMenu(hwnd, FALSE) and hwnd->hSysMenu are
                  ** NOT equivalent -- GetSystemMenu returns the 1st submenu
                  ** of hwnd->hSysMenu -- make up for that here 
                  */
                  if (GetSubMenu(hwnd->hSysMenu, 0) == ppopupMenu->hMenu)
                     ppopupMenu->hMenu = hwnd->hSysMenu;

                  if (!TestWF(hwnd, WFCHILD) && ppopupMenu->hMenu)
                  {
                     /*
                     ** This window has a system menu and a main menu bar
                     ** Set the alternate menu to the appropriate menu 
                     */
                     if (hwnd->hMenu == ppopupMenu->hMenu)
                     {
                        ppopupMenu->alternateHMenu = hwnd->hSysMenu;
                        fSysMenu = FALSE;
                     }
                     else
                        ppopupMenu->alternateHMenu = hwnd->hMenu;
                  }

                  ppopupMenu->fIsSystemMenu = fSysMenu;
                  item = 0;
               }
               else if (SwitchToAlternateMenu(ppopupMenu))
               {
                  /*
                  ** We are in the menu bar and need to go up to the system menu
		            ** or go from the system menu to the menu bar. 
		            */
                  if (ppopupMenu->fIsSystemMenu || (key == VK_RIGHT))
                     /*
                     ** We've gone up to the system menu or hit RIGHT
                     ** ARROW -- go to first menu in ppopupMenu->hMenu
                     */
                     item = 0;
                  else
                  {
                     /*
                     ** hit LEFT ARROW -- go to last menu in ppopupMenu->hMenu
                     */
                     pMenu = LockMenu(ppopupMenu->hMenu);
                     item  = BASEDMENU(pMenu)->cItems-1;
                     UnlockMenu(ppopupMenu->hMenu);
                  }
               }
            }

            if (item != -1)
               MenuSelectItemHandler(ppopupMenu, item);

            if (fHierarchyWasDropped)
            {
DropHierarchy:
               if (MenuOpenHierarchyHandler(ppopupMenu) == (HWND)-1)
                   // Menu was destroyed.
                   return;
               if (ppopupMenu->fHierarchyDropped)
                  /* If hierarchy dropped, select the first item in the
			         ** hierarchy.
			         */
                   SendMessage(ppopupMenu->rootPopupMenu->hwndActivePopup, MN_SELECTFIRSTVALIDITEM, 0, 0L);
            }
         }

         return;
         break;

      case VK_RETURN:
         /*
         ** Get the menu flags associated with this item. 
	      */
         pMenu = LockMenu(ppopupMenu->hMenu);
	      pItem = &BASEDMENU(pMenu)->rgItems[ppopupMenu->posSelectedItem];
	      item  = (int)BASEDITEM(pItem)->cmdMenu;
	      flags = (WORD)BASEDITEM(pItem)->fFlags;

         UnlockMenu(ppopupMenu->hMenu);

         if ((flags & MF_POPUP) && !(flags & MRGFDISABLED))
            goto DropHierarchy;

         /*
         ** Send the EXECUTE ITEM command if the item is not disabled
	      */
	      MenuCancelMenus(ppopupMenu->rootPopupMenu, item, !(flags & MRGFDISABLED), 0L);
         return;
    }
}


BOOL MenuSelHasDropableHierarchy(register PPOPUPMENU ppopupMenu)
/* effects: Returns TRUE if the selected item in the popup has a valid
 * hierarchy we can drop else returns false. 
 */
{
  PMENU          pMenu;
  register PITEM pItem;
  BOOL           ret = FALSE;

  if (ppopupMenu->posSelectedItem == -1)
      /* No selection so fail. 
       */
      return(0);

  pMenu = LockMenu(ppopupMenu->hMenu);

  /* Get a pointer to the currently selected item in this menu. 
   */
  pItem = &(BASEDMENU(pMenu)->rgItems[ppopupMenu->posSelectedItem]);

  if (!TestMF(BASEDITEM(pItem), MF_POPUP))
    {
      /* Item isn't a popup so fail.  
       */
      goto Exit;
    }

  if (TestMF(BASEDITEM(pItem), MRGFDISABLED))
      /* Item is disabled. 
       */
      goto Exit;

  ret = TRUE;

Exit:
  UnlockMenu(ppopupMenu->hMenu);
  return(ret);
}


HWND FAR MenuOpenHierarchyHandler(register PPOPUPMENU ppopupMenu)
/*
 * Note:  This function returns -1 if the menu has been destroyed by the
 *        application during WM_INITMENUPOPUP processing.
 * effects: Drops one level of the hierarchy at the selection.
 */
{
  HWND       ret = 0;
  PMENU      pMenu;
  PMENU      pMenuPopup;
  PITEM      pItem;
  int        count;
  HWND       hwndHierarchy;
  PPOPUPMENU ppopupMenuHierarchy;
  DWORD      sizeHierarchy;
  int        xLeft;
  int        yTop;
  BOOL       fMenuPinnedToBottom=FALSE;


  if (ppopupMenu->posSelectedItem == -1)
      /* No selection so fail. 
       */
      return(0);

  if (ppopupMenu->fHierarchyDropped)
      /* Hierarchy already dropped so fail 
       */
      return(0);

  if (ppopupMenu->idShowTimer)
    {
      KillTimer(ppopupMenu->hwndPopupMenu, ppopupMenu->idShowTimer);
      ppopupMenu->idShowTimer=NULL;
    }


  pMenu = LockMenu(ppopupMenu->hMenu);

  /* Get a pointer to the currently selected item in this menu. 
   */
  pItem = &(BASEDMENU(pMenu)->rgItems[ppopupMenu->posSelectedItem]);

  if (!TestMF(BASEDITEM(pItem), MF_POPUP))
    {
      /* Item isn't a popup so fail.  
       */
      goto Exit;
    }

  if (!BASEDITEM(pItem)->cmdMenu)
    {
      /* Item handle is null.
       */
      goto Exit;
    }

  /* Send the initmenupopup message.
   */
  SendMessage(ppopupMenu->hwndNotify, WM_INITMENUPOPUP,
	     (WPARAM)(WORD)BASEDITEM(pItem)->cmdMenu,
	     MAKELPARAM(ppopupMenu->posSelectedItem,ppopupMenu->fIsSystemMenu));

  // Make sure menu still exists.
  if (!IsMenu((HMENU)pMenu)) {
      DebugErr(DBF_ERROR, "Menu destroyed unexpectedly by WM_INITMENUPOPUP");
      return ((HWND)-1);
  }

  if (TestMF(BASEDITEM(pItem), MRGFDISABLED) || 
      !TestMF(BASEDITEM(pItem), MF_POPUP) || 
      !BASEDITEM(pItem)->cmdMenu)
      /* The item is disabled, no longer a popup, or empty so don't drop. 
       */
      goto Exit;

  pMenuPopup = LockMenu(BASEDITEM(pItem)->cmdMenu);
  count = BASEDMENU(pMenuPopup)->cItems;
  UnlockMenu(BASEDITEM(pItem)->cmdMenu);
  
  if (!count)
      /* No items in menu. 
       */
      goto Exit;


  if (ppopupMenu->fIsMenuBar && !TestWF(hwndRealPopup, WFVISIBLE))
    {
      hwndHierarchy = hwndRealPopup;
      hwndRealPopup->hwndOwner = ppopupMenu->hwndNotify;
      /* Slime off the application's hqueue. Needed to avoid excessive task
       * switches and so that hard mode works without intertask sendmessages.
       * We need to do this before the setwindowpos to avoid intertask
       * sendmessages...
       */
      hwndRealPopup->hq = ppopupMenu->hwndNotify->hq;

      if (!TestWF(hwndRealPopup, WEFTOPMOST))
          /* If menu hwnd isn't topmost, make it so
	   */
          SetWindowPos(hwndRealPopup,
              HWND_TOPMOST,
              0,0,0,0,
              SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOMOVE | SWP_NOREDRAW | SWP_NOOWNERZORDER);



      ppopupMenuHierarchy = (PPOPUPMENU)(DWORD)SendMessage(hwndRealPopup,
                                                    MN_GETPPOPUPMENU, 0, 0L);
      ppopupMenuHierarchy->posSelectedItem = -1;
      ppopupMenuHierarchy->hwndPopupMenu = hwndRealPopup;
    }
  else
    {
      hwndHierarchy = CreateWindowEx(WS_EX_TOPMOST, MAKEINTATOM(MENUCLASS),
                                     (LPSTR)NULL,
                                     WS_POPUP,
                                     0, 0, 100, 100,
                                     ppopupMenu->hwndNotify, 
                                     NULL, 
                                     ppopupMenu->hwndNotify->hInstance,
                                (LPSTR)MAKELONG((WORD)BASEDITEM(pItem)->cmdMenu, 0));

      if (!hwndHierarchy)
          goto Exit;

      ppopupMenuHierarchy = (PPOPUPMENU)(DWORD)SendMessage(hwndHierarchy,
                                                    MN_GETPPOPUPMENU, 0, 0L);
    }

  ppopupMenu->hwndNextPopup = hwndHierarchy;
  ppopupMenuHierarchy->hwndPrevPopup = ppopupMenu->hwndPopupMenu;
  ppopupMenuHierarchy->rootPopupMenu = ppopupMenu->rootPopupMenu;
  ppopupMenuHierarchy->fHasMenuBar = ppopupMenu->fHasMenuBar;
  ppopupMenuHierarchy->fIsSystemMenu = ppopupMenu->fIsSystemMenu;
  ppopupMenuHierarchy->hwndNotify = ppopupMenu->hwndNotify;
  ppopupMenuHierarchy->hMenu = (HMENU)BASEDITEM(pItem)->cmdMenu;


  /* Find the size of the menu window and actually size it (wParam =1)
   */
  sizeHierarchy = (DWORD)SendMessage(hwndHierarchy, MN_SIZEWINDOW, (WPARAM)1, 0L);
  if (!sizeHierarchy)
    {
      /* No size for this menu so zero it and blow off. 
       */
      DestroyWindow(hwndHierarchy);
      ppopupMenu->hwndNextPopup = NULL;
      goto Exit;
    }

  ppopupMenu->fHierarchyDropped = 1;

  if (ppopupMenu->fIsMenuBar)
    {
      /* This is a menu being dropped from the top menu bar. We need to
       * position it differently than hierarchicals which are dropped from
       * another popup. 
       */
      if (!rgwSysMet[SM_MENUDROPALIGNMENT])
          xLeft = BASEDITEM(pItem)->xItem +
                  ppopupMenu->hwndPopupMenu->rcWindow.left;
      else
          xLeft = ppopupMenu->hwndPopupMenu->rcWindow.left+
                  BASEDITEM(pItem)->xItem+BASEDITEM(pItem)->cxItem-
                  ((cxBorder)+LOWORD(sizeHierarchy));

      /* Make sure the menu doesn't go off right side of screen?
       */
      if ((xLeft + ((int) LOWORD(sizeHierarchy)) + (cxBorder << 1)) > cxScreen)
	  xLeft = cxScreen - (LOWORD(sizeHierarchy)+(cxBorder <<1));

      yTop  = BASEDITEM(pItem)->yItem+BASEDITEM(pItem)->cyItem+
              ppopupMenu->hwndPopupMenu->rcWindow.top;


      if (IsIconic(ppopupMenu->hwndPopupMenu))
        {
          /* If the window is iconic, pop the menu up. Note that we add in the
	   * height of the caption because the menu was originally computed
	   * assuming there is a system menu box. But since we are iconic,
	   * this isn't really there thus, the fudge factor...  
	   */
          yTop=ppopupMenu->hwndPopupMenu->rcWindow.top - 
                  HIWORD(sizeHierarchy);

          if (yTop < 0)
              yTop = ppopupMenu->hwndPopupMenu->rcWindow.bottom +
                     HIWORD(GetIconTitleSize(ppopupMenu->hwndPopupMenu));
        }
    }
  else
    {
      /* Now position the hierarchical menu window.  
       */
      /* Overlap the arrow bitmap on our parent when positioning the left side
       * of the hierarchical window. 
       */
      xLeft=BASEDITEM(pItem)->xItem + BASEDITEM(pItem)->cxItem + 
            ppopupMenu->hwndPopupMenu->rcWindow.left - oemInfo.bmMenuArrow.cx;
      yTop=BASEDITEM(pItem)->yItem + ppopupMenu->hwndPopupMenu->rcWindow.top - cyBorder;
 
      if (ppopupMenu->fDroppedLeft)
        {
          int xTmp;
          /* If this menu has dropped left, see if our hierarchy can be made
	   * to drop to the left also.  
	   */
          xTmp = ppopupMenu->hwndPopupMenu->rcWindow.left - 
                 LOWORD(sizeHierarchy);
 
          if (xTmp >= 0)
            {
              xLeft = xTmp;
              ppopupMenuHierarchy->fDroppedLeft = 1;
            }
        }
      /* Make sure the menu doesn't go off right side of screen.  Make it drop
       * left if it does.  
       */
      if ((xLeft + ((int) LOWORD(sizeHierarchy)) + (cxBorder << 1)) > cxScreen)
        {
          xLeft = ppopupMenu->hwndPopupMenu->rcWindow.left - 
                  LOWORD(sizeHierarchy);
          ppopupMenuHierarchy->fDroppedLeft = 1;
        }
    }



  /* Does the menu extend beyond bottom of screen?  
   */
  if ((yTop + ((int) HIWORD(sizeHierarchy))) > cyScreen)
    {
      int yTmp;
      /* Is there enough room for the whole thing above?
       */
      yTmp = yTop - HIWORD(sizeHierarchy);
      if (ppopupMenu->fIsMenuBar)
          yTmp = yTmp - rgwSysMet[SM_CYMENU];

      if (yTmp >= 0)
	  yTop = yTmp;
      else
        {
	  /* Pin it to the bottom.  
	   */
	  yTop = cyScreen - HIWORD(sizeHierarchy);
        }
      fMenuPinnedToBottom=TRUE;

    }

  /* Make sure Upper Left corner of menu is always visible.  
   */
  if (xLeft < 0)
      xLeft = 0;
  if (yTop < 0)
      yTop = 0;

  if (fMenuPinnedToBottom && ppopupMenu->fIsMenuBar && 
      GetAsyncKeyState(VK_LBUTTON) & 0x8000)
    {
      /* If the menu had to be pinned to the bottom of the screen and the
       * mouse button is down, make sure the mouse isn't over the menu rect.
       */
      RECT rc;
      RECT rcParent;
      int  xrightdrop;
      int  xleftdrop;

      /* Get rect of hierarchical */
      GetWindowRect(hwndHierarchy, &rc);
      OffsetRect(&rc, -rc.left, -rc.top);
      OffsetRect(&rc, xLeft, yTop);

      /* Get the rect of the menu bar popup item */
      rcParent.left  = BASEDITEM(pItem)->xItem+ppopupMenu->hwndPopupMenu->rcWindow.left;
      rcParent.top   = BASEDITEM(pItem)->yItem+ppopupMenu->hwndPopupMenu->rcWindow.top;
      rcParent.right = rcParent.left + BASEDITEM(pItem)->cxItem;
      rcParent.bottom= rcParent.top + BASEDITEM(pItem)->cyItem;
      InflateRect(&rcParent, -cxBorder, -cyBorder);

      /* Check if they overlap */
      if (IntersectRect(&rc, &rc, &rcParent))
        {
          /* Oh, oh... The cursor will sit right on top of a menu item. If the
	   * user up clicks, a menu will be accidently selected.
	   */

          /* Calc x position of hierarchical if we dropped it to the
	   * right/left of the menu bar item.
	   */
          xrightdrop= BASEDITEM(pItem)->xItem+BASEDITEM(pItem)->cxItem + 
                      ppopupMenu->hwndPopupMenu->rcWindow.left +
                      LOWORD(sizeHierarchy) + (cxBorder << 1);

	  if (xrightdrop > cxScreen)
              xrightdrop = 0;

          xleftdrop = BASEDITEM(pItem)->xItem +
                      ppopupMenu->hwndPopupMenu->rcWindow.left - 
                      (LOWORD(sizeHierarchy) + (cxBorder << 1));

          if (xleftdrop < 0)
              xleftdrop = 0;

          if ((rgwSysMet[SM_MENUDROPALIGNMENT] && xleftdrop) || !xrightdrop)
              xLeft = BASEDITEM(pItem)->xItem + 
                      ppopupMenu->hwndPopupMenu->rcWindow.left -
                      (LOWORD(sizeHierarchy)+(cxBorder<<1));
          else
          if (xrightdrop)
              xLeft = BASEDITEM(pItem)->xItem+BASEDITEM(pItem)->cxItem +
                      ppopupMenu->hwndPopupMenu->rcWindow.left;
        }
    }

  /* Make the menu popup a topmost window.
   */
  SetWindowPos(hwndHierarchy, 
               HWND_TOPMOST,
               xLeft, yTop,
               0,
               0,
               SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOOWNERZORDER);

  ret = hwndHierarchy;

  if (ppopupMenu->rootPopupMenu->hwndActivePopup &&
      !TestWF(ppopupMenu->rootPopupMenu->hwndActivePopup,WFVISIBLE))
      /* If the previously active popup wasn't visible, now is a good time to
       * make it visible.
       */
      SendMessage(ppopupMenu->rootPopupMenu->hwndActivePopup, 
                  MN_SHOWPOPUPWINDOW,
                  0, 0L);

  (ppopupMenu->rootPopupMenu)->hwndActivePopup = hwndHierarchy;

Exit:
  UnlockMenu(ppopupMenu->hMenu);
  return(ret);
}


void FAR MenuCloseHierarchyHandler(PPOPUPMENU ppopupMenu)
/* effects: Close all hierarchies from this window down. 
 */
{
  /* If a hierarchy exists, close all childen below us.  Do it in reversed
   * order so savebits work out.  
   */
  if (!ppopupMenu->fHierarchyDropped)
      return;

  if (ppopupMenu->hwndNextPopup)
    {
      PPOPUPMENU ppopupMenuReal;

      SendMessage(ppopupMenu->hwndNextPopup, MN_CLOSEHIERARCHY, 0, 0L);

      if (ppopupMenu->hwndNextPopup == hwndRealPopup)
        {
          /* If this is our precreated real popup window, initialize ourselves
	   * and just hide. 
	   */
          ShowWindow(hwndRealPopup, FALSE);
          hwndRealPopup->hwndOwner            = NULL;
	  ppopupMenuReal = (PPOPUPMENU)(DWORD)SendMessage(hwndRealPopup,
                                                  MN_GETPPOPUPMENU,
                                                  0, 0L);
          MenuDestroyHandler(ppopupMenuReal);
          LFillStruct((LPSTR)ppopupMenuReal, sizeof(POPUPMENU), 0);
          ppopupMenuReal->fHasMenuBar    = 1;
          ppopupMenuReal->posSelectedItem=-1;
        }
      else
          DestroyWindow(ppopupMenu->hwndNextPopup);

      ppopupMenu->hwndNextPopup = NULL;
      ppopupMenu->fHierarchyDropped = 0;
      ppopupMenu->fHierarchyVisible = 0;
    }

  if (ppopupMenu->fIsMenuBar)
      ppopupMenu->hwndActivePopup = NULL;
  else
      ppopupMenu->rootPopupMenu->hwndActivePopup=ppopupMenu->hwndPopupMenu;

  if (fInsideMenuLoop && (ppopupMenu->posSelectedItem != -1))
      /* Send a menu select as if this item had just been selected.  This
       * allows people to easily update their menu status bars when a
       * hierarchy from this item has been closed.  Unless, of course,
       * we're leaving the menu loop -- then this would just throw them
       * off by dumping out extra WM_MENUSELECTs for every menu closing
       */
      SendMenuSelect(ppopupMenu->rootPopupMenu->hwndNotify, 
                     ppopupMenu->hMenu, 
                     ppopupMenu->posSelectedItem);
}

WORD FAR MenuSelectItemHandler(register PPOPUPMENU ppopupMenu,
                                      int itemPos)
/* Unselects the old selection, selects the item at itemPos and highlights it.
 * -1 if no item is to be selected.  Returns the item flags of the item being
 * selected.  
 */
{
   WORD  ret = 0;
   PMENU pMenu;
   PITEM pItem;

   if (ppopupMenu->posSelectedItem == itemPos)
   {
      /* If this item is already selectected, just return its flags.
      */
      if (itemPos != -1)
      {
         pMenu = LockMenu(ppopupMenu->hMenu);

         pItem = &BASEDMENU(pMenu)->rgItems[itemPos];
         ret = BASEDITEM(pItem)->fFlags;
         UnlockMenu(ppopupMenu->hMenu);
      }
      return(ret);
   }

   if (ppopupMenu->idShowTimer)
   {
      KillTimer(ppopupMenu->hwndPopupMenu, ppopupMenu->idShowTimer);
      ppopupMenu->idShowTimer = NULL;
   }

   if (ppopupMenu->idHideTimer)
   {
      KillTimer(ppopupMenu->hwndPopupMenu, ppopupMenu->idHideTimer);
      ppopupMenu->idHideTimer = NULL;
   }

   if (ppopupMenu->posSelectedItem != -1)
   {
      /* Something else is selected so we need to unselect it.
      */
      if (ppopupMenu->hwndNextPopup)
         MenuCloseHierarchyHandler(ppopupMenu);

      MenuInvert( ppopupMenu->hwndPopupMenu, ppopupMenu->hMenu,
                  ppopupMenu->posSelectedItem, ppopupMenu->hwndNotify, FALSE  );
   }

   ppopupMenu->posSelectedItem = itemPos;

   if (itemPos != -1)
      ret = MenuInvert( ppopupMenu->hwndPopupMenu, ppopupMenu->hMenu, 
                        itemPos, ppopupMenu->hwndNotify, TRUE        );
   else if (ppopupMenu->hwndPrevPopup)
   {
      PPOPUPMENU pp;
      
      /*
      ** Get the popupMenu data for the previous menu
      ** Use the root popupMenu if the previous menu is the menu bar
      */
      if (ppopupMenu->fHasMenuBar && (ppopupMenu->hwndPrevPopup == ppopupMenu->hwndNotify))
         pp = ppopupMenu->rootPopupMenu;
      else
	 pp = (PPOPUPMENU)(DWORD)SendMessage(ppopupMenu->hwndPrevPopup, MN_GETPPOPUPMENU, 0, 0L);

      /*
      ** Generate a WM_MENUSELECT for the previous menu to re-establish
      ** it's current item as the SELECTED item
      */
      SendMenuSelect(pp->hwndNotify, pp->hMenu, pp->posSelectedItem);
   }

   return(ret);
}


int MFMWFP_CheckPointInMenu(HMENU hMenu, POINT clientPt)
/* effects: Given a hMenu and a point in the same client coordinates as the
 * hmenu, returns the position of the item the point is in. Returns -1 if no
 * item at the given position.  
 */
{
  PMENU          pMenu;
  register PITEM pItem;
  register int   i;
  int            itemHit;
  RECT           rect;

  /* Lock down the menu and get a pointer to its first item.  
   */
  pMenu = LockMenu(hMenu);

  pItem = (PITEM)&BASEDMENU(pMenu)->rgItems[0];

  /* Step through all the items in the menu. */
  itemHit=-1;
  for (i=0; i < BASEDMENU(pMenu)->cItems; pItem++, i++)
     {
       /* Is the mouse inside this item's rectangle? 
	*/
       SetRect(&rect, 
               BASEDITEM(pItem)->xItem, BASEDITEM(pItem)->yItem,
	       BASEDITEM(pItem)->xItem + BASEDITEM(pItem)->cxItem + 1,
	       BASEDITEM(pItem)->yItem + BASEDITEM(pItem)->cyItem + 1);

       if (PtInRect(&rect, clientPt))
         {
           /* Yes, save the item's position.  
	    */
           itemHit = i;
           break;
	 }
     }
  UnlockMenu(hMenu);

  return(itemHit);
}

LONG MenuFindMenuWindowFromPoint(PPOPUPMENU ppopupMenu,
                                             POINT screenPt)
/* effects: Determines in which window the point lies. Returns -1 in LOWORD if
 * point lies on mainmenu bar if ppopupMenu is a main menu bar.  Returns HWND
 * of the hierarchical menu point is on in the LOWORD. Returns the position of
 * the item hit in the high word (returns -1 if there is no item at that point
 * on the menu). Returns 0 if point lies elsewhere.  
 */
{
  HWND           hwndMenu = ppopupMenu->hwndPopupMenu;
  register HWND  hwnd;
  POINT          pt;
  RECT           rect;
  DWORD 	 longHit;
  int            itemHit;
#if 0
  CHECKPOINT     *pcp;
#endif

  if (ppopupMenu->hwndNextPopup)
    {
      /* Check if this point is on any of our children before checking if it
       * is on ourselves.
       */
      longHit = (DWORD)SendMessage(ppopupMenu->hwndNextPopup,
                            MN_FINDMENUWINDOWFROMPOINT,
                            0,
			    MAKELPARAM(screenPt.x,screenPt.y));
      if (longHit)
          /* Hit occurred on one of our children.  
	   */
          return(longHit);
    }


  if (ppopupMenu->fIsMenuBar)
    {
      /* Check if this point is on the menu bar 
       */

      hwnd = ppopupMenu->hwndNotify;

      /* Compute the mouse location relative to the menu window.  
       */
      pt.x = screenPt.x - hwnd->rcWindow.left;
      pt.y = screenPt.y - hwnd->rcWindow.top;


      if (ppopupMenu->fIsSystemMenu)
        {
          /* Check if this is a click on the system menu icon.  
	   */
          if (TestWF(hwnd, WFMINIMIZED))
            {
              /* If the window is minimized, then check if there was a hit in
	       * the client area of the icon's window.  
	       */
  	      GetClientRect(hwnd, &rect);
  	      if (PtInRect(&rect, pt))
                  return(MAKELONG(-1,0));

#if 0
/* This breaks double clicking on icon title.*/
              /* Check if hit was on icon title window.
	       */
              pcp = (CHECKPOINT *)InternalGetProp(hwnd, PROP_CHECKPOINT,
                                                 INTERNAL_PROP);
              if (pcp)
                {
    	          GetWindowRect(pcp->hwndTitle, &rect);
  	          if (PtInRect(&rect, screenPt))
                      return(MAKELONG(-1,0));
                }
#endif
              /* It's an iconic window, so can't be hitting anywhere else. 
	       */
              return(0L);
            }

          /* Check if we are hitting on the system menu rectangle on the top
	   * left of windows. 
	   */
          rect = rcSysMenuInvert;
          if ((TestWF(hwnd, WFBORDERMASK) == (BYTE)LOBYTE(WFDLGFRAME)) ||
              (TestWF(hwnd, WEFDLGMODALFRAME)))
            {
              /* Are we dealing with a framed dialog box? */
              OffsetRect(&rect, 
                         cxBorder*CLDLGFRAME + cxBorder, /* Offset for frame
                                                          * and white space
							  */
                         cyBorder*CLDLGFRAME);
            }

	  if (!TestWF(hwnd, WFSIZEBOX))
	      /* If the window doesn't have a frame, adjust the SysMenu rc
	       * since rcSysMenuInvert includes space for a sizing frame. 
	       */ 
	      OffsetRect(&rect, -cxSzBorder, -cySzBorder);

	  /* Are we in the SysMenu rectangle?  
	   */
	  if (PtInRect(&rect, pt))
              return(MAKELONG(-1,0));


          /* Check if we hit in the alternate menu if available. 
	   */
          if (ppopupMenu->alternateHMenu)
            {
              itemHit = MFMWFP_CheckPointInMenu(ppopupMenu->alternateHMenu,
                                                pt);
              if (itemHit != -1)
                  return(MAKELONG(-2, itemHit));
            }
          return(0L);
        }
      else
        {
          if (TestWF(ppopupMenu->hwndNotify, WFMINIMIZED))
              /* If we are minimized, we can't hit on the main menu bar.  
	       */
              return(0L);
        }
    }
  else
    {
      /* else this is a popup window and we need to check if we are hitting
       * anywhere on this popup window.  
       */
      hwnd = ppopupMenu->hwndPopupMenu;

      if (!PtInRect(&hwnd->rcWindow, screenPt))
        {
          /* Point completely outside the popup menu window so return 0. 
	   */
          return(0L);
        }
    }

  /* Compute the mouse location relative to the popup window.  
   */
  pt.x = screenPt.x - hwnd->rcWindow.left;
  pt.y = screenPt.y - hwnd->rcWindow.top;

  itemHit = MFMWFP_CheckPointInMenu(ppopupMenu->hMenu, pt);

  if (ppopupMenu->fIsMenuBar)
    {
      /* If hit is on menu bar but no item is there, treat it as if the user
       * hit nothing. 
       */
      if (itemHit == -1)
        {
          /* Check if we hit in the alternate menu if available. 
	   */
          if (ppopupMenu->alternateHMenu)
            {
              itemHit = MFMWFP_CheckPointInMenu(ppopupMenu->alternateHMenu,
                                                pt);
              if (itemHit != -1)
                  return(MAKELONG(-2, itemHit));
            }
          return(0L);
        }

      return(MAKELONG(-1,itemHit));
    }
  else
      /* If hit is on popup menu but no item is there, itemHit will be -1
       */
      return(MAKELONG((WORD)hwnd,itemHit));

  return(0L);
}


/* we have an extra param lParam that is supposed to be passed to the
 * app in the Postmessage of SC_RESTORE: 3.0 compat
 */
void FAR MenuCancelMenus(PPOPUPMENU ppopupMenu,
                         WORD cmd, BOOL fSend, LPARAM lParam)
/* Should only be sent to the top most ppopupmenu/menu window in the
 * hierarchy. 
 */
{
  BOOL trackPopupMenuLocal = ppopupMenu->trackPopupMenuFlags;
  BOOL fIsSysMenu = ppopupMenu->fIsSystemMenu;
  HWND hwndNotify = ppopupMenu->hwndNotify;

  if (ppopupMenu->hwndPrevPopup)
    {
#ifdef DEBUG
      FatalExit(200);
#endif
      return;
    }
  
  fInsideMenuLoop = FALSE;

  /* Close all hierarchies from this point down. */
  MenuCloseHierarchyHandler(ppopupMenu);

  /* Unselect any items on this top level window */
  MenuSelectItemHandler(ppopupMenu,-1);

  fMenu = FALSE;
  SetCapture(NULL);
  if (trackPopupMenuLocal)
    {
      /* Set this back to NULL in case app brings up another TrackPopupMenu. 
       */
      pGlobalPopupMenu = NULL;

      DestroyWindow(ppopupMenu->hwndPopupMenu);
    }

  if (!hwndNotify)
      return;

  /* Hack so we can send MenuSelect messages with loword(lparam) = -1 when the
   * menu pops back up for the CBT people. In 3.0, all WM_MENUSELECT messages
   * went through the message filter so go through the function
   * SendMenuSelect. We need to do this in 3.1 since WordDefect for Windows
   * depends on this.
   */
#if 0
  SendMessage(hwndNotify, 
              WM_MENUSELECT, 0, 
	      MAKELPARAM(-1, 0));
#endif
  SendMenuSelect(hwndNotify, (HMENU)-1, -1);


  /* Notify app we are exiting the menu loop.  Mainly for WinOldApp 386.
   * wParam is 1 if a TrackPopupMenu else 0.  
   */
  SendMessage(hwndNotify, WM_EXITMENULOOP, (WPARAM)(trackPopupMenuLocal ? 1 : 0), 0L);

  if (fSend)
    {
      if (fIsSysMenu)
	  PostMessage(hwndNotify, WM_SYSCOMMAND, (WPARAM)cmd, lParam);
      else
        {
          if (trackPopupMenuLocal && !TestWF(hwndNotify, WFWIN31COMPAT))
            {
              /* For 3.0 compatability we need to sendmessage this deal. 
	       */
   	      SendMessage(hwndNotify, WM_COMMAND, (WPARAM)cmd, 0L);
            }
          else
            {
   	      PostMessage(hwndNotify, WM_COMMAND, (WPARAM)cmd, 0L);
            }
        }
    }
}


void FAR MenuShowPopupMenuWindow(PPOPUPMENU ppopupMenu)
{
  PPOPUPMENU ppopupMenuParent;

  if (ppopupMenu->fIsMenuBar)
      return;

  ShowWindow(ppopupMenu->hwndPopupMenu, SW_SHOWNOACTIVATE);

  /* In the parent ppopupMenu, mark the hierarchy as being visible (and
   * dropped).
   */
  if (ppopupMenu->fHasMenuBar && 
      ppopupMenu->hwndPrevPopup == ppopupMenu->hwndNotify)
    {
      ppopupMenuParent = ppopupMenu->rootPopupMenu;
    }
  else
    {
      ppopupMenuParent = (PPOPUPMENU)(WORD)(DWORD)SendMessage(
                                  ppopupMenu->hwndPrevPopup,
                                  MN_GETPPOPUPMENU,
                                  0, 0L);
    }


  ppopupMenuParent->fHierarchyVisible = 1;
}


void FAR MenuButtonDownHandler(PPOPUPMENU ppopupMenu, int posItemHit)
/* effects: Handles a mouse down on the menu associated with ppopupMenu at
 * item index posItemHit.  posItemHit could be -1 if user hit on a menu where
 * no item exists.  
 */
{
  WORD itemFlags;

  if (ppopupMenu->fIsMenuBar)
    {
      /* Handle menu bar items specially. 
       */
      if (ppopupMenu->posSelectedItem != posItemHit)
        {
          /* A different item was hit than is currently selected so select the
	   * new item and drop its menu if available. Make sure first click is
	   * set to 0.  
	   */
          if (!ppopupMenu->rootPopupMenu->fMouseButtonDown)
              /* Only set this if the mouse button is not set down. This way,
	       * we know we are really being called on a mouse down and not
	       * being simulated from a mouse move. 
	       */
              ppopupMenu->fFirstClick = 0;

          itemFlags = MenuSelectItemHandler(ppopupMenu, posItemHit);

          if ((itemFlags & MF_POPUP) && !(itemFlags & MRGFDISABLED))
              /* If item has a popup and is not disabled, open it. 
	       */
              if (MenuOpenHierarchyHandler(ppopupMenu) == (HWND)-1) {
                  // Menu was destroyed.
                  return;
              }
        }
      else
        {
          /* The same item was hit. If there is more than one level of menu
	   * hierarchies, we need to popup up other levels and just keep this
	   * one level up.  Then, set no selection on the first hierarchy.
	   * Set firstclick to 1 so that if user upclicks on this same item,
	   * we get out of menu mode.  
	   */
          if (!ppopupMenu->rootPopupMenu->fMouseButtonDown)
              /* Only set this if the mouse button is not set down. This way,
	       * we know we are really being called on a mouse down and not
	       * being simulated from a mouse move. 
	       */
              ppopupMenu->fFirstClick = 1;

          if (ppopupMenu->hwndNextPopup)
            {
              if (ppopupMenu->hwndNextPopup != ppopupMenu->hwndActivePopup)
                  SendMessage(ppopupMenu->hwndNextPopup, 
                           MN_CLOSEHIERARCHY, 0, 0L);

	      SendMessage(ppopupMenu->hwndNextPopup, MN_SELECTITEM, (WPARAM)-1, 0L);
            }
        }

      goto ExitButtonDown;
    }



  /* Handle dropping hierarchies from a popupmenu window (as opposed to
   * dropping them from the menu bar. Set fFirstClick to 0 so that if the user
   * down clicks,up clicks twice on the same item, we will close up its
   * hierarchy just like with top level menu bars... 
   */
  ppopupMenu->fFirstClick = 0;
  if (ppopupMenu->posSelectedItem != posItemHit)
    {
      /* A different item was hit than is currently selected so select the new
       * item. 
       */
RetryOpen:
      itemFlags = MenuSelectItemHandler(ppopupMenu, posItemHit);
      if (itemFlags & MF_POPUP)
          if (MenuOpenHierarchyHandler(ppopupMenu) == (HWND)-1)
              // Menu was destroyed.
              return;
    }
  else
    {
      /* The same item was hit. If there is more than one level of menu
       * hierarchies, we need to popup up other levels and just keep this one
       * level up.  Then, set no selection on the first hierarchy.  
       */
      if (ppopupMenu->hwndNextPopup)
        {
          if (ppopupMenu->hwndNextPopup != ppopupMenu->hwndActivePopup)
              SendMessage(ppopupMenu->hwndNextPopup, 
                          MN_CLOSEHIERARCHY, 0, 0L);

          ppopupMenu->fFirstClick = 1;

	  SendMessage(ppopupMenu->hwndNextPopup, MN_SELECTITEM, (WPARAM)-1, 0L);
        }
      else
          if (posItemHit != -1)
              /* If this item is selected but is a hierarchy, we need to make
	       * sure we drop the hierarchy if the user clicks on it again. 
	       */
              goto RetryOpen;
    }


ExitButtonDown:
  /* Set the flag at the root ppopupmenu that the mouse button is down. 
   */
  ppopupMenu->rootPopupMenu->fMouseButtonDown = 1;
}


void FAR MenuMouseMoveHandler(PPOPUPMENU ppopupMenu, POINT screenPt)
/* effects: Handles a mouse move to the given point. 
 */
{
   LONG cmdHitArea;
   HWND hwndPopup;
   WORD flags;

   if (ppopupMenu->hwndPrevPopup)
   {
#ifdef DEBUG
      FatalExit(200);
#endif
      return;
   }

   if (!ppopupMenu->fMouseButtonDown)
      /* Don't care about mouse moves which occur with button up.
      */
      return;

   /* Find out where this mouse move occurred.  
   */
   cmdHitArea = MenuFindMenuWindowFromPoint(ppopupMenu, screenPt);

   if (LOWORD(cmdHitArea) == -2)
   {
      /* User clicked in the other menu so switch to it. 
      */
      SwitchToAlternateMenu(ppopupMenu);
      cmdHitArea = MAKELONG(-1,HIWORD(cmdHitArea));
   }

   if (LOWORD(cmdHitArea) == -1)
   {
      /* Mouse move occurred to an item in the main menu bar. If the item is
      ** different than the one already selected, close up the current one,
      ** select the new one and drop its menu. But if the item is the same as
      ** the one currently selected, we need to pull up any popups if needed
      ** and just keep the current level visible.  Hey, this is the same as a
      ** mousedown so lets do that instead.  
      */
      MenuButtonDownHandler(ppopupMenu, HIWORD(cmdHitArea));

      return;
   }
   else if (LOWORD(cmdHitArea))
   {
      /* This is a popup window we moved onto. 
      */
      hwndPopup = (HWND)LOWORD(cmdHitArea);
      if (!TestWF(hwndPopup, WFVISIBLE))
      {
         /* We moved onto this popup and it isn't visible yet so show it. 
	      */
         SendMessage(hwndPopup, MN_SHOWPOPUPWINDOW, 0, 0L);
      }
      /* Select the item we are on. HIWORD(cmdHitArea) could be -1 if there is
      ** no item at this point. 
      */
      flags = (WORD)(DWORD)SendMessage(hwndPopup, MN_SELECTITEM, (WPARAM)HIWORD(cmdHitArea), 0L);

      if (cmdHitArea != -1 && (flags & MF_POPUP))
      {
         /*
         ** User moved onto an item with a hierarchy. Set a timer to show it
	      ** if the user doesn't move off it.  
	      */
         if (!SendMessage(hwndPopup, MN_SETTIMERTOOPENHIERARCHY, 0, 0L) && !(flags & MRGFDISABLED))
         {
            /*
            ** This item's hierarchy is already open -- re-establish this
            ** item as the SELECTED item and make sure there's only one
            ** level of menus open below it
            */
	    PPOPUPMENU pp = (PPOPUPMENU)(WORD)(DWORD)SendMessage(hwndPopup, MN_GETPPOPUPMENU, 0, 0L);

            if (pp->hwndNextPopup && (pp->hwndNextPopup != pp->hwndActivePopup))
               SendMessage(pp->hwndNextPopup, MN_CLOSEHIERARCHY, 0, 0L);

	    SendMessage(pp->hwndNextPopup, MN_SELECTITEM, (WPARAM)-1, 0L);
         }
      }
   }
   else
   {
      /* We moved off all menu windows... 
      */
      if (ppopupMenu->hwndActivePopup)
	 SendMessage(ppopupMenu->hwndActivePopup, MN_SELECTITEM, (WPARAM)-1, 0L);
      else
         MenuSelectItemHandler(ppopupMenu, -1);
   }
}


/* we have an extra param lParam that is to be eventually passed to
 * the app on PostMessage of SC_RESTORE/SC_MINIMIZE: 3.0 compat
 */
void FAR MenuButtonUpHandler(register PPOPUPMENU ppopupMenu,
                                    int posItemHit, LPARAM lParam)
/* effects: Handles a mouse button up at the given point.  
 */
{
  PMENU      pMenu;
  PITEM      pItem;
  WORD       cmd;
  WORD       itemFlags;

  if (!ppopupMenu->rootPopupMenu->fMouseButtonDown)
      /* Ignore if button was never down... Really shouldn't happen...
       */
      return;

  if (ppopupMenu->posSelectedItem != posItemHit)
    {
      /* RIP WE SHOULDN'T GET THIS because we should have receive a mouse move
       * which selected this item.  
       */
      Assert(FALSE);
      goto ExitButtonUp;
    }

  if (ppopupMenu->idHideTimer)
    {
      KillTimer(ppopupMenu->hwndPopupMenu, ppopupMenu->idHideTimer);
      ppopupMenu->idHideTimer = NULL;
    }


  if (ppopupMenu->fIsMenuBar)
    {
      /* Handle button up in menubar specially. 
       */
      if (ppopupMenu->fFirstClick)
        {
          /* User has upclicked on this top level menu bar item twice. Get out
	   * of menu mode without sending any command. 
	   */
          ppopupMenu->fFirstClick = 0;
          ppopupMenu->rootPopupMenu->fMouseButtonDown = 0;
          MenuCancelMenus(ppopupMenu->rootPopupMenu, 0, 0, lParam);
          return;
        }

      if (ppopupMenu->fHierarchyDropped)
        {
          /* Hierarchy has already been dropped and the mouse button is up so
	   * select the first item in the hierarchy. This is done for both
	   * menu bar hierarchies and popup hierarchies.  
	   */
         SendMessage(ppopupMenu->hwndNextPopup, MN_SELECTFIRSTVALIDITEM, 0, 0L);
          goto ExitButtonUp;
        }
      else
        {
          /* This has no dropped popup so send wm_command if item is not
	   * disabled and not a failed hierarchy.  
	   */
        }
    }

  if (ppopupMenu->fHierarchyDropped)
    {
      /* Hierarchy has already been dropped and the mouse button is up so
       * select the first item in the hierarchy. This is done for both menu
       * bar hierarchies and popup hierarchies.  If the user has down/up
       * clicked twice on the same item with a hierarchy, we want to close up
       * its hierarchy and just keep the item selected.
       */
      if (!ppopupMenu->fIsMenuBar && ppopupMenu->fFirstClick)
          SendMessage(ppopupMenu->hwndPopupMenu, MN_CLOSEHIERARCHY, 0, 0L);
      else
         SendMessage(ppopupMenu->hwndNextPopup, MN_SELECTFIRSTVALIDITEM, 0, 0L);
      goto ExitButtonUp;
    }


  if (ppopupMenu->idShowTimer)
    {
      /* A show timer to show the hierarchy for this item has been set. We
       * need to force the show. Note that this won't happen for menu bar
       * ppopupMenu structs.  
       */
     SendMessage(ppopupMenu->hwndPopupMenu, WM_TIMER, (WPARAM)ppopupMenu->idShowTimer,
                 0L);
     if (ppopupMenu->hwndNextPopup)
         /* And select the first item in the popup hierarchy. */
         SendMessage(ppopupMenu->hwndNextPopup, MN_SELECTFIRSTVALIDITEM, 0, 0L);

     goto ExitButtonUp;
    }

  /* Send WM_COMMAND if this is a nondisabled item. 
   */

  if (ppopupMenu->posSelectedItem == -1)
      /* If no item is selected, get out. This occurs mainly on (unbalanced)
       * multicolumn menus where one of the menu columns isn't completely
       * full.
       */
      goto ExitButtonUp;


  pMenu = LockMenu(ppopupMenu->hMenu);
  /* Get a pointer to the currently selected item in this menu. 
   */
  pItem = &(BASEDMENU(pMenu)->rgItems[ppopupMenu->posSelectedItem]);
  itemFlags = BASEDITEM(pItem)->fFlags;
  cmd = (WORD)BASEDITEM(pItem)->cmdMenu;
  UnlockMenu(ppopupMenu->hMenu);

  if (((itemFlags & MF_POPUP) && ppopupMenu->fIsMenuBar) ||
       (itemFlags & MRGFDISABLED))
    {
      /* Item is a menubar popup but we couldn't drop its hierarchy for some
       * reason (low memory or disabled) so just exit.  Also, if this is a
       * disabled item, we don't want to do anything so just exit.  
       */
      if ((itemFlags & MRGFDISABLED) && !(itemFlags & MF_POPUP))
          MenuSelectItemHandler(ppopupMenu, 0);
      goto ExitButtonUp;
    }

  if (itemFlags &  MF_POPUP)
    {
      /* This is a non-disabled item with a hierarchy associated with it. On
       * this button up, we need to show its hierarchy and select the first
       * item in it.  
       */
      ppopupMenu->rootPopupMenu->fMouseButtonDown = 0;
      MenuKeyDownHandler(ppopupMenu, VK_RETURN);
      return;
    }

  ppopupMenu->rootPopupMenu->fMouseButtonDown = 0;
  MenuCancelMenus(ppopupMenu->rootPopupMenu, cmd, TRUE,lParam);
  return;

ExitButtonUp:
  ppopupMenu->rootPopupMenu->fMouseButtonDown = 0;
}


WORD MenuSetTimerToOpenHierarchy(PPOPUPMENU ppopupMenu)
/* effects: Given the current selection, set a timer to show this hierarchy if
 * valid else return 0. If a timer should be set but couldn't return -1.  
 */
{
  if (!MenuSelHasDropableHierarchy(ppopupMenu))
      return(0);

  if (ppopupMenu->fHierarchyDropped)
      return(0);

  if (ppopupMenu->idShowTimer)
      /* A timer is already set. 
       */
      return(1);


  if (SetTimer(ppopupMenu->hwndPopupMenu, 0xFFFE, iDelayMenuShow, NULL))
      ppopupMenu->idShowTimer = 0xFFFE;

  if (!ppopupMenu->idShowTimer)
      return(-1);

  return(1);
}


LRESULT CALLBACK MenuWindowProc(HWND hwnd, WORD message,
			      WPARAM wParam, LPARAM lParam)
{
  PAINTSTRUCT ps;
  register PPOPUPMENU  ppopupMenu;
  PMENU       pMenu;

  ppopupMenu = (PPOPUPMENU)GetWindowWord(hwnd, 0);

  switch (message)
  {
    case WM_NCCREATE:
      /* To avoid setting the window text lets do nothing on nccreates. 
       */
      return((LRESULT)1L);

    case WM_CREATE:
      ppopupMenu = (PPOPUPMENU)UserLocalAlloc(ST_POPUPMENU,
                                              LPTR, sizeof(POPUPMENU));
      if (!ppopupMenu)
	  return((LRESULT)-1L);

      SetWindowWord(hwnd, 0, (WPARAM)ppopupMenu);
      ppopupMenu->hMenu = (HANDLE)LOWORD(lParam);
      ppopupMenu->hwndNotify = hwnd->hwndOwner;
      ppopupMenu->posSelectedItem = -1;
      ppopupMenu->hwndPopupMenu = hwnd;
      break;

    case WM_DESTROY:
      MenuDestroyHandler(ppopupMenu);
      break;

    case WM_PAINT:
      BeginPaint(hwnd, &ps);
      MenuPaintHandler(hwnd, ppopupMenu, ps.hdc);
      EndPaint(hwnd, &ps);
      break;

    case WM_LBUTTONDBLCLK:
    case WM_NCLBUTTONDBLCLK:
    case WM_RBUTTONDBLCLK:
    case WM_NCRBUTTONDBLCLK:
      /* Ignore double clicks on these windows. 
       */
      break;

    case WM_CHAR:
    case WM_SYSCHAR:
      MenuCharHandler(ppopupMenu, (WORD)wParam);
      break;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
      MenuKeyDownHandler(ppopupMenu, (WORD)wParam);
      break;

    case WM_TIMER:
      if ((WORD)wParam == ppopupMenu->idShowTimer)
        {
          /* Open the window and kill the show timer.
	   */
          MenuOpenHierarchyHandler(ppopupMenu);
        }
      else
      if ((WORD)wParam == ppopupMenu->idHideTimer)
        {
          KillTimer(ppopupMenu->hwndPopupMenu, ppopupMenu->idHideTimer);
          ppopupMenu->idHideTimer = NULL;
        }
      break;

    /* Menu messages.
     */
    case MN_SETHMENU:
      /* wParam - new hmenu to associate with this menu window */
      ppopupMenu->hMenu = (HMENU)wParam;
      break;

    case MN_GETHMENU:
      /* returns the hmenu associated with this menu window 
       */
      return((LRESULT)(DWORD)(WORD)ppopupMenu->hMenu);
      break;

    case MN_SIZEWINDOW:
      /* Computes the size of the menu associated with this window and resizes
       * it if needed. Size is returned x in loword, y in highword. WParam is
       * 0 to just return new size. WParam is 1 if we should also resize
       * window.  
       */
      {
        int cx,cy;

        /* call menucomputeHelper directly since this is the entry point for
	 * non toplevel menu bars. 
	 */
        pMenu=LockMenu(ppopupMenu->hMenu);
        MenuComputeHelper(pMenu, ppopupMenu->hwndNotify,
                          0, 0, 0, 0);

        cx = BASEDMENU(pMenu)->cxMenu;
        cy = BASEDMENU(pMenu)->cyMenu;
        UnlockMenu(ppopupMenu->hMenu);

        if (wParam)
          {
            SetWindowPos(hwnd, NULL, 0, 0,
                         cx+cxBorder+cxBorder,  /* For shadow */
                         cy+cyBorder,           /* For shadow */
                         SWP_NOZORDER | SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
          }
	return(MAKELRESULT(cx,cy));
      }
      break;

    case MN_OPENHIERARCHY:
      /* Opens one level of the hierarchy at the selected item, if present.
       * returns 0 if error else hwnd of opened hierarchy. 
       */
      return((LRESULT)(DWORD)(WORD)MenuOpenHierarchyHandler(ppopupMenu));
      break;

    case MN_CLOSEHIERARCHY:
      MenuCloseHierarchyHandler(ppopupMenu);
      break;

    case MN_SELECTITEM:
      /* wParam - the item to select. Returns the item flags of the wParam.  
       */
      return((LRESULT)(DWORD)MenuSelectItemHandler(ppopupMenu, (int)wParam));
      break;

    case MN_SELECTFIRSTVALIDITEM:
    {
       int    item;

       item = FindNextValidMenuItem(LockMenu(ppopupMenu->hMenu), -1, 1, TRUE);
       UnlockMenu(ppopupMenu->hMenu);
       SendMessage(hwnd, MN_SELECTITEM, (WPARAM)item, 0L);
       return(MAKELRESULT(item, 0));
    }

    case MN_CANCELMENUS:
      /* Cancels all menus, unselects everything, destroys windows, and cleans
       * everything up for this hierarchy.  wParam is the command to send and
       * lParam says if it is valid or not.  
       */
      MenuCancelMenus(ppopupMenu, (WORD)wParam, LOWORD(lParam), 0L);
      break;


    /* Private messages */
    case MN_GETPPOPUPMENU:
      return((LRESULT)(DWORD)(WORD)ppopupMenu);
      break;

    case MN_FINDMENUWINDOWFROMPOINT:
      /* lParam is point to search for from this hierarchy down.  
       */
      return((LRESULT)MenuFindMenuWindowFromPoint(ppopupMenu,
                                         MAKEPOINT(lParam)));
      break;

    case MN_SHOWPOPUPWINDOW:
      /* Forces the dropped down popup to be visible. 
       */
      MenuShowPopupMenuWindow(ppopupMenu);
      break;

    case MN_BUTTONDOWN:
      /* wParam is position (index) of item the button was clicked on. 
       */
      MenuButtonDownHandler(ppopupMenu, (int)wParam);
      break;

    case MN_MOUSEMOVE:
      /* lParam is mouse move coordinate wrt screen.
       */
      MenuMouseMoveHandler(ppopupMenu, MAKEPOINT(lParam));
      break;

    case MN_BUTTONUP:
      /* wParam is position (index) of item the button was up clicked on. 
       */
      MenuButtonUpHandler(ppopupMenu, (int)wParam, lParam);
      break;

    case MN_SETTIMERTOOPENHIERARCHY:
      /* Given the current selection, set a timer to show this hierarchy if
       * valid else return 0. 
       */
      return((LRESULT)(DWORD)(WORD)MenuSetTimerToOpenHierarchy(ppopupMenu));
      break;

    /* We must make sure that the menu window does not get activated.
     * Powerpoint 2.00e activates it deliberately and this causes problems.
     * We try to activate the previously active window in such a case.
     * Fix for Bug #13961 --SANKAR-- 09/26/91--
     */
    case WM_ACTIVATE:
      if (wParam)
        {
          DebugErr(DBF_ERROR, "Popup menu incorrectly activated by application");
	  /* Activate the previously active wnd */
          ActivateWindow(hwnd, AW_SKIP2);
        }
      break;

    default:
      return(DefWindowProc(hwnd, message, wParam, lParam));
  }
  return(0L);
}
