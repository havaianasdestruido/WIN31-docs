/*
 * Creation routines for menus.
 */
#include "user.h"
#include "menu.h"

HMENU _fastcall InternalCreateMenu(BOOL fPopup)
/* effects: Creates a popup if TRUE else a normal menu.
 */
{
  register PMENU pMenu;

  SetMenuDS();

  pMenu = (PMENU)UserLocalAlloc(ST_MENU, LMEM_FIXED | LMEM_ZEROINIT, sizeof(MENU));

  if (pMenu)
    {
      if (fPopup)
	  pMenu->fFlags = MFISPOPUP;


      pMenu->hqOwner = HqCurrent();
      pMenu->signature = SIG_MENU;

      pMenu->pMenuNext = PMENULIST;
#ifdef JAPAN
      pMenu->MenuMode  = KanjiMenuMode;
#endif
      PMENULIST = pMenu;
    }
  else
    UserLogError(DBF_WARNING, ERR_CREATEMENU, "CreateMenu failed");

  return((HMENU)pMenu);
}


HMENU API CreateMenu()
/* effects: Creates and returns a handle to an empty menu structure. Returns
 * NULL if unsuccessful in allocating the memory.  
 */
{
  return(InternalCreateMenu(FALSE));
}


HMENU API CreatePopupMenu()
/* effects: Creates and returns a handle to an empty POPUP menu structure.
 * Returns NULL if unsuccessful in allocating the memory.  
 */
{
  return(InternalCreateMenu(TRUE));
}

BOOL API IDestroyMenu(HMENU hMenu)
{
    MENU*  pMenu;
    MENU** ppMenu;

    SetMenuDS();

    for (ppMenu = (MENU**)&PMENULIST; (pMenu = *ppMenu) != NULL; ppMenu = &pMenu->pMenuNext)
    {
	if (pMenu == (MENU*)hMenu)
	{
	    *ppMenu = pMenu->pMenuNext;

	    if (pMenu->rgItems)
	    {
		ITEM* pItem;

		for (pItem = &pMenu->rgItems[pMenu->cItems]; pItem-- != pMenu->rgItems; )
		    FreeItem(pItem, TRUE);

		LocalFree((HANDLE)pMenu->rgItems);

		pMenu->rgItems = NULL;
		pMenu->cItems = 0;
	    }
	    pMenu->signature = 0;

	    LocalFree((HANDLE)pMenu);
	    return TRUE;
	}
    }
    return FALSE;
}

/* effects: Loads the menu resource named by lpMenuName from the executable
 * file associated by the module specified by the hInstance parameter.  The
 * menu is loaded only if it hasn't been previously loaded. Otherwise it
 * retrieves a handle to the loaded resource. Returns NULL if unsuccessful.  
 */
HMENU API ILoadMenu(HINSTANCE hInstance, LPCSTR lpMenuName)
{
  register HANDLE menuResource;
  HMENU           hMenu;
  CONST VOID FAR* lpmenu;

  menuResource = FindResource(hInstance, lpMenuName, 
                              MAKEINTRESOURCE(RT_MENU));
  if (!menuResource)
      return(NULL);

  menuResource = LoadResource(hInstance, menuResource);
  if (!menuResource)
      return(NULL);

  /* Lock the menu resource to get a pointer to the MenuItemTemplate
   * structure.  
   */
  lpmenu = LockResource(menuResource);
  if (!lpmenu)
      return(NULL);

  /* Load the menu.  Make sure we use the proper win2/win3 format.  
   */
  hMenu = LoadMenuIndirectHelper(lpmenu, 
                                 LOWORD(GetExpWinVer(hInstance)) < VER);

  /* Unlock the menu resources.  
   */
  GlobalUnlock(menuResource);

  /* Don't call free resource on them because the app may load it again...  
   */
  /*FreeResource(menuResource);*/
  
  return(hMenu);
}

/* effects: Loads the menu resource named by the lpMenuTemplate parameter. The
 * template specified by lpMenuTemplate is a collection of one or more
 * MENUITEMTEMPLATE structures, each of which may contain one or more items
 * and popup menus. If successful, returns a handle to the menu otherwise
 * returns NULL.  
 */
HMENU API ILoadMenuIndirect(const void FAR* lpMenuTemplate)
{
  return(LoadMenuIndirectHelper((const MENUITEMTEMPLATEHEADER FAR*)lpMenuTemplate, GetAppVer() < VER));
}

HMENU LoadMenuIndirectHelper(CONST VOID FAR* lpMenuTemplate, BOOL fOldVer)
/* effects: Loads the menu resource named by the lpMenuTemplate parameter. The
 * template specified by lpMenuTemplate is a collection of one or more
 * MENUITEMTEMPLATE structures, each of which may contain one or more items
 * and popup menus. If successful, returns a handle to the menu otherwise
 * returns NULL.  If fOldVer, load win2 or win3 version. Load win2 menus if
 * true.
 */
{
  HMENU hMenu;
  WORD  menuTemplateVersion;
  WORD  menuTemplateHeaderSize;

  if (fOldVer)
    {
      /* Load win2 menus */
      if (!MenuLoadOldWinTemplates(lpMenuTemplate, (HMENU FAR *)&hMenu))
          return(NULL);
    }
  else
    {
      /* Win3 menu resource: First, strip version number word out of the menu
       * template.  This value should always be 0 for Win3.  Fail the load if
       * it is non zero.  
       */
      menuTemplateVersion = *((WORD FAR*)lpMenuTemplate)++;
      if (menuTemplateVersion)
          return(NULL);

      /* Find out how many bytes in the header we should skip.  
       */
      menuTemplateHeaderSize = *((WORD FAR*)lpMenuTemplate)++;
      (BYTE FAR*)lpMenuTemplate += menuTemplateHeaderSize;

      if (!MenuLoadWinTemplates(lpMenuTemplate, 
                                (HMENU FAR *)&hMenu, 
				menuTemplateVersion))
          return(NULL);
    }

  return(hMenu);
}





LPCSTR MenuLoadOldWinTemplates(LPCSTR lpMenuTemplate,
                                          HMENU FAR *phMenu)

/* effects: Loads in the Win 2.1 style menu template and builds the menu.  
 */
{
  register HMENU hMenu;
  register WORD  menuFlags=0;
  long           menuId=0;
  LPCSTR	 lpmenuText;


  if (!(hMenu = CreateMenu()))
      goto memoryerror;

readanitem:
  /* Get the menu flags.  
   */
  menuFlags = (WORD)(*(BYTE FAR *)lpMenuTemplate);
  lpMenuTemplate++;

  if (!(menuFlags & MF_POPUP))
    {
      menuId = *(WORD FAR *)lpMenuTemplate;
      lpMenuTemplate += 2;
    }

  lpmenuText = lpMenuTemplate;

  if (*lpmenuText)
    {
      /* If a string exists, then skip to the end of it.  
       */
      lpMenuTemplate += lstrlen(lpmenuText);
    }
  else
      lpmenuText = NULL;

  /* Skip over terminating NULL of the string (or the single NULL if empty
   * string).  
   */
  lpMenuTemplate++;

  if (menuFlags & MF_POPUP)
    {
      lpMenuTemplate = MenuLoadOldWinTemplates(lpMenuTemplate, 
                                                    (HMENU FAR *)&menuId);
      if (!lpMenuTemplate)
          goto memoryerror;
    }

  if (
      /* Lots of junk going on here to keep compatability with the old one
       * byte menu flag deal in old resource files.  
       */
      !(ChangeMenu(hMenu, 
          0,
          (LPSTR)lpmenuText,
          (WORD)menuId,
          (WORD)(menuFlags & MF_BITMAP) ? (MF_ALLSTATE - MF_BITMAP - MF_HILITE) & menuFlags | MF_APPEND | MF_HELP:
           (MF_ALLSTATE - MF_BITMAP - MF_HILITE) & menuFlags | MF_APPEND))
     )
    {
      goto memoryerror;
    }

  if (!(menuFlags & MFENDMENU))
      goto readanitem;

  /* we're done */
  *phMenu = hMenu;
  return(lpMenuTemplate);


memoryerror:
  if (hMenu)
      DestroyMenu(hMenu);
  return(NULL);
}



LPCSTR	MenuLoadWinTemplates(LPCSTR lpMenuTemplate,
                                       HMENU FAR *phMenu, 
                                       WORD  menuTemplateVers)
/* effects: Recursive routine that loads in the new style menu template and
 * builds the menu. Assumes that the menu template header has already been
 * read in and processed elsewhere...  
 */
{
  register HMENU hMenu;
  register WORD  menuFlags=0;
  long           menuId=0;
  LPCSTR	  lpmenuText;


  if (!(hMenu = CreateMenu()))
      goto memoryerror;

readanitem:
  /* Get the menu flags.  
   */
  menuFlags = (WORD)(*(WORD FAR *)lpMenuTemplate);
  lpMenuTemplate+=2;

  if (!(menuFlags & MF_POPUP))
    {
      menuId = *(WORD FAR *)lpMenuTemplate;
      lpMenuTemplate += 2;
    }

  lpmenuText = lpMenuTemplate;

  if (*lpmenuText)
    {
      /* If a string exists, then skip to the end of it.  
       */
      lpMenuTemplate += lstrlen(lpmenuText);
    }
  else
      lpmenuText = NULL;

  /* Skip over terminating NULL of the string (or the single NULL if empty
   * string).  
   */
  lpMenuTemplate++;

  if (menuFlags & MF_POPUP)
    {
      lpMenuTemplate = MenuLoadWinTemplates(lpMenuTemplate, 
                                            (HMENU FAR *)&menuId,
                                            menuTemplateVers);
      if (!lpMenuTemplate)
          goto memoryerror;
    }

  /* We have to take out MF_HILITE since that bit marks the end of a menu in a
   * resource file.  Since we shouldn't have any pre hilited items in the menu
   * anyway, this is no big deal.  
   */
  if (menuFlags & MF_BITMAP)
      /* Don't allow bitmaps from the resource file.  
       */
      menuFlags = (menuFlags | MF_HELP) & ~MF_BITMAP;

  if (!AppendMenu(hMenu, 
                  menuFlags & ~MF_HILITE, 
                  (WORD)menuId, 
                  (LPSTR)lpmenuText))
      goto memoryerror;

  if (!(menuFlags & MFENDMENU))
      goto readanitem;

  /* we're done */
  *phMenu = hMenu;
  return(lpMenuTemplate);


memoryerror:
  if (hMenu)
      DestroyMenu(hMenu);
  return(NULL);
}
