/****************************************************************************/
/*									    */
/*  MNCHANGE.C -							    */
/*									    */
/*	Change Menu Routine						    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "menu.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  ChangeMenu() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IChangeMenu(hMenu, cmdInsert, lpNewItem, cmd, flags)

HMENU	    hMenu;
WORD	    cmdInsert;
LPCSTR	    lpNewItem;
WORD	    cmd;
WORD	    flags;
/* effects: Stub routine for compatability with the old menu code.  
 */
{
  if (!hMenu)
      return(FALSE);

  /* These next two statements take care of sleazyness needed for
   * compatability with old changemenu.  
   */
  if ((flags & MF_SEPARATOR) && cmdInsert==0 && !(flags & MF_CHANGE))
    {
      flags |= MF_APPEND;
    }

  if (!lpNewItem)
      flags |= MF_SEPARATOR;

  if (flags & MF_REMOVE)
      /* MUST be MF_BYPOSITION for Win2.x compatability. 
       */
      return(RemoveMenu(hMenu, cmdInsert, 
                        (flags & ~MF_REMOVE) | MF_BYPOSITION));

  if (flags & MF_DELETE)
      return(DeleteMenu(hMenu, cmdInsert, flags & ~MF_DELETE));

  if (flags & MF_CHANGE)
      return(ModifyMenu(hMenu, cmdInsert,
             (flags & ~MF_CHANGE) & 
             (0x07F | MF_HELP | MF_BYPOSITION | MF_BYCOMMAND | MF_SEPARATOR), 
             cmd, lpNewItem));

  if (flags & MF_APPEND)
      return(AppendMenu(hMenu, flags & ~MF_APPEND, cmd, lpNewItem));

  /* Default is insert */
  return(InsertMenu(hMenu, cmdInsert, flags & ~MF_INSERT, cmd, lpNewItem));
}


void CALLBACK FreeMenuString(HANDLE hMenuString)
{
   SetMenuStringDS();

   LocalFree(hMenuString);
}

HANDLE CALLBACK SaveMenuString(LPCSTR lpstr, int len)
{
  HANDLE hNewItem;

  SetMenuStringDS();

  hNewItem = (HANDLE)UserLocalAlloc(ST_STRING, LPTR, len+1);
  if (hNewItem)
      lstrcpy((LPSTR)(PSTR)hNewItem, lpstr);

  return(hNewItem);
}


BOOL API IInsertMenu(hMenu, nPosition, wFlags, wIDNew, lpszNew)
HMENU hMenu;
WORD  nPosition;
WORD  wFlags;
WORD  wIDNew;
LPCSTR lpszNew;
/* effects: Inserts a new menu item at position nPosition (moving the others
 * down) with ID wIDNew (or menu handle wIDNew if this is a popup) and string
 * lpszNew (or a handle to a bitmap).  
 */
{
    PITEM   pItem;
    PMENU   pMenu = (PMENU)hMenu;
    PMENU   pMenuItemIsOn;
    HANDLE  hNewItem;
    BOOL    fStringInserted = FALSE;
    int     stringLength;
    ITEM*   pitemNew;

    if (!pMenu)
	return(FALSE);

    SetMenuDS();

    /* Save off a handle to the new item we wish to insert so that we don't lose
     * it when doing local allocs.
     */
    if (wFlags & MF_BITMAP)
    {
	/* Adding a bitmap. The low word of the lpszNew string is a handle to
	 * the bitmap.
	 */
	hNewItem = (HANDLE)LOWORD(lpszNew);
    }
    else if (wFlags & MF_OWNERDRAW)
    {
	/* This is an owner draw item so allocate space for the ownerdraw
	 * structure.
	 */
	hNewItem = (HANDLE)UserLocalAlloc(ST_OWNERDRAWMENU,
		LPTR, sizeof(OWNERDRAWITEM));
	if (!hNewItem)
	    return(FALSE);
	/* Save the app supplied long value. */
	((POWNERDRAWITEM)hNewItem)->itemData = (long)lpszNew;
    }
    else if (wFlags & MF_SEPARATOR || !lpszNew)
    {
	/* This is a separator so the item handle is defined to be null. Also,
	 * make sure the separator bit is set on this item.
	 */
	wFlags |= MF_SEPARATOR;
	hNewItem = NULL;
    }
    else
    {
	/* The item being added is a string. Save it in a local handle.
	 */
	fStringInserted = TRUE;
	if (lpszNew && *lpszNew)
	{
	    stringLength = lstrlen((LPSTR)lpszNew);
            hNewItem = SaveMenuString(lpszNew, stringLength);

	    if (!hNewItem && stringLength)
		return(FALSE);
	}
	else
	{
	    stringLength = 0;
	    hNewItem = NULL;
	}
    }

    /* Find out where the item we are inserting should go.
     */
    pItem = NULL;
    if (nPosition != 0xFFFF)
    {
	pItem = LookupMenuItem(pMenu, nPosition, wFlags, &pMenuItemIsOn);

	if (pItem)
	{
	    pMenu = pMenuItemIsOn;

	    // Since pMenu will probably change value,
	    // temporarily map pItem to an offset.
	    //
	    pItem = (PITEM)(WORD)((char*)pItem - (char*)pMenu->rgItems);
	}
	else
	{
	    nPosition = 0xFFFF;
	}

#ifdef LATER
// If LookupMenuItem fails, and it was by position, this routine should
// fail, or at least warn.  This code appends to the end instead.
//
#endif
    }

    if (pMenu->rgItems)
    {
	pitemNew = (PITEM)LocalReAlloc((HLOCAL)pMenu->rgItems,
	       (pMenu->cItems + 1) * sizeof(ITEM),
	       LMEM_MOVEABLE | LMEM_ZEROINIT);
    }
    else
    {
	pitemNew = (PITEM)UserLocalAlloc(ST_MISC,
	       LMEM_FIXED | LMEM_ZEROINIT,
	       sizeof(ITEM));
    }

    if (pitemNew == NULL)
    {
	if (hNewItem && !(wFlags & MF_BITMAP))
	{
            if (wFlags & MF_OWNERDRAW)
   	        LocalFree(hNewItem);
            else
                FreeMenuString(hNewItem);
	}
	return(FALSE);
    }

    pMenu->rgItems = pitemNew;
    pMenu->cItems++;

    // if needed, remap pItem back into a real pointer based on rgItems.
    //
    if (nPosition != 0xFFFF)
	pItem = (PITEM)((char*)pMenu->rgItems + (WORD)pItem);

    if (pItem)
    {
	/* Move this item up to make room for the one we want to insert.
	 */
	LCopyStruct((LPITEM)pItem, (LPITEM)(pItem + 1),
		    (char*)&pMenu->rgItems[pMenu->cItems] - (char*)pItem - sizeof(ITEM));
    }
    else
    {
	/* If pItem is null, we will be inserting the item at the end of the
	 * menu.
	 */
	pItem = &pMenu->rgItems[pMenu->cItems - 1];
    }

    /* Take out the MF_BYPOSITION bit since there is no need to be saving it. We
     * also don't want to be sending it when we send the WM_MENUSELECT
     * message...
     */
    pItem->fFlags = wFlags & ~MF_BYPOSITION;

    if (TestMF(pItem, MF_SEPARATOR))
    {
	/* The item added was a separator so set it to be disabled.
	 */
	SetMF(pItem, MF_DISABLED);
    }

    pItem->hItem = hNewItem;
    pItem->cmdMenu = (HANDLE)wIDNew;

    /* Need to zero these fields in case we are inserting this item in the
     * middle of the item list.
     */
#ifdef NEVER
    /*	Don't zero these fields because it breaks whimper...*/
    pItem->xItem	    = 0;
    pItem->yItem	    = 0;
    pItem->cyItem	    = 0;
    pItem->cxItem	    = 0;
#endif

    pItem->dxTab	    = 0;
    pItem->hbmpCheckMarkOn  = 0;
    pItem->hbmpCheckMarkOff = 0;
    pItem->ulX		    = 0;
    pItem->ulWidth	    = 0;
    pItem->cch		    = 0;

    if (fStringInserted)
	pItem->cch = stringLength;

    if (wFlags & MF_POPUP)
    {
	/* If we are adding an item with an associated popup, the wIDNew is a
	 * handle to the popup menu to be associated with this item.  We need to
	 * mark that menu as being a popup.
	 */
	SetMF((PMENU)wIDNew, MFISPOPUP);
    }

    /* Set the size of this menu to be 0 so that it gets recomputed with this
     * new item...
     */
    pMenu->cyMenu = pMenu->cxMenu = 0;

    /* zero the owner window of this menu so that we know we have to recompute
     * the size of this.
     */
    pMenu->hwndNotify = 0;

    return(TRUE);
}
 
BOOL API IAppendMenu(hMenu, wFlags, wIDNew, lpszNew)
HMENU hMenu;
WORD  wFlags;
WORD  wIDNew;
LPCSTR lpszNew;
{
  return(InsertMenu(hMenu, 0xFFFF, wFlags | MF_BYPOSITION, wIDNew, lpszNew));
}


BOOL _fastcall RemoveDeleteMenuHelper(HMENU hMenu,
				      WORD  nPosition,
				      WORD  wFlags,
				      BOOL  fDeleteMenu)
/* effects: This removes the menu item from the given menu.  If
 * fDeleteMenuItem, the memory associted with the popup menu associated with
 * the item being removed is freed and recovered.  
 */
{
  register PITEM  pItem;
  PMENU           pMenu;
  ITEM* 	  pitemNew;


  if (!hMenu)
      return(FALSE);

  pItem = LookupMenuItem((PMENU)hMenu, nPosition, wFlags, &pMenu);
  if (!pItem)
      return(FALSE);

  SetMenuDS();

  FreeItem(pItem, fDeleteMenu);

  /* Reset the menu size so that it gets recomputed next time.  
   */
  pMenu->cyMenu = pMenu->cxMenu = 0;

  /* zero the owner window of this menu so that we know we have to recompute
   * the size of this.
   */
  pMenu->hwndNotify = 0;

  if (pMenu->cItems == 1)
  {
      LocalFree((HANDLE)pMenu->rgItems);
      pitemNew = NULL;
  }
  else
  {
      /* Move things up since we removed/deleted the item
       */
      LCopyStruct((LPITEM)(pItem+1), (LPITEM)pItem,
	    (char*)&pMenu->rgItems[pMenu->cItems] - (char*)(pItem + 1));

      pitemNew = (ITEM*)LocalReAlloc((HLOCAL)pMenu->rgItems,
	    (pMenu->cItems - 1) * sizeof(ITEM), LMEM_MOVEABLE);

      if (pitemNew == NULL)
	  return FALSE;
  }

  pMenu->rgItems = pitemNew;
  pMenu->cItems--;

  return TRUE;
}

// NOTE: MUST BE CALLED WITH DS == MENU HEAP!!
void FAR FreeItem(PITEM pItem, BOOL fFreePopups)
{
    // Free up hItem unless it's a bitmap handle or nonexistent.
    // Apps are responsible for freeing their bitmaps.
    //
    if (!(pItem->fFlags & MF_BITMAP) && pItem->hItem != NULL)
      {
        if (pItem->fFlags & MF_OWNERDRAW)
   	    LocalFree(pItem->hItem);
        else
            FreeMenuString(pItem->hItem);
      }

    if (fFreePopups && (pItem->fFlags & MF_POPUP))
	DestroyMenu((HMENU)pItem->cmdMenu);

    // Zap these pointers in case we try to free or reference them again...
    //
    pItem->hItem = NULL;
    pItem->cmdMenu = NULL;
}

BOOL API IRemoveMenu(hMenu, nPosition, wFlags)
register HMENU hMenu;
WORD           nPosition;
WORD           wFlags;
/* effects: Removes and item but doesn't delete it. Only useful for items with
 * an associated popup since this will remove the item from the menu with
 * destroying the popup menu handle.  
 */
{
  return(RemoveDeleteMenuHelper(hMenu, nPosition, wFlags, FALSE));
}


BOOL API IDeleteMenu(hMenu, nPosition, wFlags)
register HMENU hMenu;
WORD           nPosition;
WORD           wFlags;
/* effects: Deletes an item. ie. Removes it and recovers the memory used by
 * it.  
 */
{
  return(RemoveDeleteMenuHelper(hMenu, nPosition, wFlags, TRUE));
}


BOOL API IModifyMenu(hMenu, nPosition, wFlags, wIDNew, lpszNew)
HMENU          hMenu;
WORD           nPosition;
WORD           wFlags;
WORD           wIDNew;
LPCSTR	       lpszNew;
/* effects: This changes the old item at nPosition to be the new one
 * specified.  
 */
{
  register PITEM  pItem;
  PMENU           pMenu;
  HANDLE          hNewItem;
  BOOL            fString = FALSE;
  int             stringLength;

  if (!hMenu)
      return(FALSE);

  /* Find out where the item we are modifying is.  
   */
  pItem = LookupMenuItem((PMENU)hMenu, nPosition, wFlags, &pMenu);

  if (!pItem)
      /* Item not found. Return false.  
       */
      return(FALSE);


  SetMenuDS();

  /* Save off a handle to the new item we will be adding so that we don't lose
   * it when doing local allocs.  
   */
  if (wFlags & MF_BITMAP)
    {
      /* Changing to a bitmap. The low word of the lpszNew string is a handle
       * to the bitmap.  
       */
      hNewItem = (HANDLE)LOWORD((LONG)lpszNew);
    }
  else
  if (wFlags & MF_OWNERDRAW)
    {
      /* This is an owner draw item so allocate space for the ownerdraw
       * structure.  
       */
      hNewItem = (HANDLE)UserLocalAlloc(ST_OWNERDRAWMENU, LPTR,sizeof(OWNERDRAWITEM));
      if (!hNewItem)
          goto UnlockMenuAndReturnFalse;

      /* Save the app supplied long value. */
      ((POWNERDRAWITEM)hNewItem)->itemData = (long)lpszNew;	
    }
  else
  if (wFlags & MF_SEPARATOR || !lpszNew)
    {
      /* Changing this item to a separator so the item handle is defined to be
       * null.  Also, make sure the separator bit is set in the flags.  
       */
      wFlags |= MF_SEPARATOR;
      hNewItem = NULL;
    }
  else
    {
      /* The item is a string. Save it off in user's ds and get a local handle
       * to it.  
       */
      fString = TRUE;
      if (lpszNew && *lpszNew)
        {
          stringLength = lstrlen(lpszNew);
          hNewItem = SaveMenuString(lpszNew, stringLength);

          if (!hNewItem)
            {
UnlockMenuAndReturnFalse:
              return(FALSE);
            }
        }
      else
        {
          hNewItem = 0;
          stringLength = 0;
        }
    }

  /* Free the popup associated with this item, if any and if needed.
   */
  FreeItem(pItem, (pItem->cmdMenu == (HANDLE) wIDNew ? FALSE : TRUE));
  pItem->hItem = hNewItem;
  pItem->cmdMenu = (HANDLE)wIDNew;
  if (fString)
    {
      pItem->cch = stringLength;
      pItem->dxTab = 0;
      pItem->ulX = 0;
      pItem->ulWidth = 0;
    }
  else
    {
      pItem->dxTab = 0;
      pItem->cch = 0;
      pItem->ulX = 0;
      pItem->ulWidth = 0;
    }
  /* Take out the MF_BYPOSITION bit since there is no need to be saving it. We
   * also don't want to be sending it when we send the WM_MENUSELECT
   * message...  
   */
  pItem->fFlags = (wFlags | TestMF(pItem,MF_HILITE)) & ~MF_BYPOSITION;

  if (wFlags & MF_SEPARATOR)
    {
      /* The item added was a separator so set it to be disabled.  
       */
      SetMF(pItem, MF_DISABLED);
    }
  else
  if (wFlags & MF_POPUP)
    {
      /* If we are adding an item with an associated popup, the wIDNew is a
       * handle to the popup menu to be associated with this item.  We need to
       * mark that menu as being a popup.  
       */
      SetMF((PMENU)wIDNew, MFISPOPUP);
    }

  /* Set the size of this menu to be 0 so that it gets recomputed with this
   * new item...  
   */
  pMenu->cyMenu = pMenu->cxMenu = 0;
  /* zero the owner window of this menu so that we know we have to recompute
   * the size of this.
   */
  pMenu->hwndNotify = 0;

  return(TRUE);
}


BOOL API ISetMenuItemBitmaps(hMenu, nPosition, wFlags,
                                  hbmpCheckMarkOff, hbmpCheckMarkOn)
HMENU          hMenu;
WORD           nPosition;
WORD           wFlags;
HBITMAP        hbmpCheckMarkOff;
HBITMAP        hbmpCheckMarkOn;
/* effects: Adds the userdefinable bitmaps to the menu item. These bitmaps
 * will be used when the menu item is not checked or checked.  If both bitmaps
 * are null, then the default of using the WIN2 style check mark/blank space
 * is used.  
 */
{
  PMENU 	  pMenu;
  register PITEM  pItem;

  pItem = LookupMenuItem((PMENU)hMenu, nPosition, wFlags, &pMenu);

  if (!pItem)
      /* Item wasn't found. LookupMenuItem leaves the hMenu unlocked.  
       */
      return(FALSE);

  SetMenuDS();

  pItem->hbmpCheckMarkOn  = hbmpCheckMarkOn;
  pItem->hbmpCheckMarkOff = hbmpCheckMarkOff;

  if (!hbmpCheckMarkOn && !hbmpCheckMarkOff)
      ClearMF(pItem, MF_USECHECKBITMAPS);
  else
      SetMF(pItem, MF_USECHECKBITMAPS);

  return(TRUE);
}


DWORD API GetMenuCheckMarkDimensions()
/* effects: Returns the dimensions of the checkmark bitmap used for menu
 * items. The width is in the LOWORD and the height in the HIWORD.  
 */
{
  return((DWORD)MAKELONG(oemInfoMono.bmCheck.cx,oemInfoMono.bmCheck.cy));
}
