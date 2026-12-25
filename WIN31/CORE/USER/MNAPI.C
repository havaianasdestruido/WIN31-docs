/****************************************************************************/
/*									    */
/*  MNAPI.C -								    */
/*									    */
/*	Rarely Menu API Functions					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "menu.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetMenu() -                                                             */
/*									    */
/*--------------------------------------------------------------------------*/

HMENU API IGetMenu(HWND hwnd)
{
#ifdef DEBUG
    if (hwnd->hMenu && !IsMenu(hwnd->hMenu))
        DebugErr(DBF_WARNING, "GetMenu: Window menu no longer valid");
#endif
    return hwnd->hMenu;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SetMenu() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API ISetMenu(hwnd, hMenu)

register HWND hwnd;
HMENU	      hMenu;
/* effects: Sets the given window's menu to the menu specified by the hMenu
 * parameter.  If hMenu is Null, the window's current menu is removed (but not
 * destroyed).  
 */
{
  if (!TestwndChild(hwnd))
    {
      hwnd->hMenu = hMenu;
      RedrawFrame(hwnd);

      return(TRUE);
    }

  return(FALSE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetSystemMenu() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API ISetSystemMenu(hwnd, hMenu)

register HWND hwnd;
HMENU	      hMenu;

{
  if (TestWF(hwnd,WFSYSMENU))
    {
      if (hwnd->hSysMenu)
	  DestroyMenu(hwnd->hSysMenu);
      hwnd->hSysMenu = hMenu;
      PositionSysMenu(hwnd, hMenu);

      return(TRUE);
    }

  return(FALSE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetMenuString() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IGetMenuString(hMenu, cmd, lpsz, cchMax, flags)

HMENU hMenu;
WORD  cmd;
LPSTR lpsz;
int   cchMax;
WORD  flags;

{
  int            cch=0;
  register PITEM pItem;
  PMENU          pMenuItemIsOn;
  LPSTR          lpMenuString;

  if (cchMax != 0)
    {
#ifdef DEBUG
      DebugFillStruct(lpsz, cchMax);
#endif

      /* Null terminate the string to be nice if we fail.
       */
      lpsz[0] = 0;
      if ((pItem = LookupMenuItem((PMENU)hMenu, cmd, flags,
	      &pMenuItemIsOn)) != NULL)
	{
	  if (!TestMF(BASEDITEM(pItem), MF_BITMAP) && 
              !TestMF(BASEDITEM(pItem), MF_OWNERDRAW))
	    {
              if (BASEDITEM(pItem)->hItem)
                {
		    cch = min(cchMax-1, BASEDITEM(pItem)->cch);
		    lpMenuString = (LPSTR)MAKELONG(BASEDITEM(pItem)->hItem, menuStringBase);
		    LCopyStruct(lpMenuString, lpsz, cch);
		    lpsz[cch]=0;
                }
	    }
	}
    }

  return(cch);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  EndMenu() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

void CALLBACK EndMenu(void)

{
  if (!pGlobalPopupMenu)
    {
      /* We're not really in menu mode. 
       */
      return;
    }

  fInsideMenuLoop = FALSE;

  if (fMenu)
      fMenu = FALSE;

  if (hwndCapture == pGlobalPopupMenu->hwndNotify)
      /* Release mouse capture if we got it in StartMenuState 
       */
      ReleaseCapture();

  if (IsWindow(pGlobalPopupMenu->hwndNotify))
      MenuCancelMenus(pGlobalPopupMenu,0,0, 0L);
  else
    {
      /* This should do the same stuff as MenuCancelMenus but not send any
       * messages... 
       */
      fInsideMenuLoop = FALSE;
      MenuCloseHierarchyHandler(pGlobalPopupMenu);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LookupMenuHandle() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HMENU CALLBACK LookupMenuHandle(hMenu, cmd)

HMENU hMenu;
WORD  cmd;

{
  PMENU pMenuItemIsOn;

  if (LookupMenuItem((PMENU)hMenu, cmd, MF_BYCOMMAND,
		     &pMenuItemIsOn) != NULL)
    {
      return((HMENU)pMenuItemIsOn);
    }

  return(NULL);
}



int API IGetMenuItemCount(HMENU hMenu)
/* effects: Returns a count of the number of items in the menu. Returns -1 if
 * invalid menu.  
 */
{
  return BASEDMENU(hMenu)->cItems;
}
