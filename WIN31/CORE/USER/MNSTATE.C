/****************************************************************************/
/*									    */
/*  MNSTATE.C - 							    */
/*									    */
/*	Menu State Routines						    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "menu.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  PositionSysMenu() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PositionSysMenu(hwnd, hSysMenu)

HWND		hwnd;
register HMENU	hSysMenu;
{
  RECT		 rc;
  PMENU 	 pMenu;
  register PITEM pItem;

  if (!hSysMenu)
      return;

  /* Setup the SysMenu hit rectangle.  
   */
  rc = rcSysMenuInvert;

  /* Are we dealing with a framed dialog box? */
  if (((TestWF(hwnd, WFBORDERMASK) == (BYTE)LOBYTE(WFDLGFRAME)) ||
       (TestWF(hwnd, WEFDLGMODALFRAME))) && 
      !TestWF(hwnd, WFMINIMIZED))
    {
      OffsetRect(&rc, 
                 cxBorder*CLDLGFRAME + cxBorder, /* Offset for frame and white
						    space */
                 cyBorder*CLDLGFRAME);
    }

  if (!TestWF(hwnd, WFSIZEBOX) || TrueIconic(hwnd))
      OffsetRect(&rc, -cxSzBorder, -cySzBorder);


  /* Offset the System popup menu.  
   */
  /* Warning, danger. You can't move memory and expect pMenu to be valid. */
  pMenu = LockMenu(hSysMenu);
#ifndef PMODE
  if (!hMenuHeap)
    {
      _asm
	{
	  mov menuBase, ds
	}
    }
#endif

  BASEDMENU(pMenu)->hwndNotify = hwnd;

  if (!TestMF(BASEDMENU(pMenu), MF_POPUP))
    {
      pItem = BASEDMENU(pMenu)->rgItems;
      BASEDITEM(pItem)->yItem = rc.top;
      BASEDITEM(pItem)->xItem = rc.left;
      BASEDITEM(pItem)->cyItem = rc.bottom - rc.top;
      BASEDITEM(pItem)->cxItem = rc.right - rc.left;
    }
  UnlockMenu(hSysMenu);
}

// Preallocated popupmenu structure -- this allows us to ensure that
// there is memory to pull down a menu, even when USER's heap is full.
//
POPUPMENU popupMenu;
BOOL fPopupInUse = FALSE;

PPOPUPMENU AllocPopupMenu(VOID)
{
    if (!fPopupInUse)
    {
        fPopupInUse = TRUE;
        LFillStruct(&popupMenu, sizeof(POPUPMENU), 0);

        return &popupMenu;
    }

    return (PPOPUPMENU)UserLocalAlloc(ST_POPUPMENU, LPTR, sizeof(POPUPMENU));
}

VOID FAR FreePopupMenu(PPOPUPMENU ppopupMenu)
{
    if (ppopupMenu == &popupMenu)
    {
        Assert(fPopupInUse);
        fPopupInUse = FALSE;
    }
    else
    {
        LocalFree((HANDLE)ppopupMenu);
    }
}

PPOPUPMENU FAR GetMenuPPopupMenu(HWND hwnd)
/* Returns a pPopupMenu struct which refers to the menu bar we are entering
 * menu mode for. 
 */
{
  PPOPUPMENU ppopupMenu;

  /* If the window doesn't have any children, return hwndActive.  
   */
  if (!TestwndChild(hwnd))
      hwnd = hwndActive;
  else
    {
      /* Search up the parents for a window with a System Menu.  
       */
      while (TestwndChild(hwnd))
        {
          if (TestWF(hwnd, WFSYSMENU))
              break;
          hwnd = hwnd->hwndParent;
        }
    }

  if (!hwnd)
      return(0);

  if (!TestwndChild(hwnd) && hwnd->hMenu)
      goto hasmenu;

  if (!TestWF(hwnd, WFSYSMENU))
      return(0);

hasmenu:
  ppopupMenu = AllocPopupMenu();

  if (!ppopupMenu)
      return(0);

  ppopupMenu->fIsMenuBar      = 1;
  ppopupMenu->fHasMenuBar     = 1;
/*ppopupMenu->fMouseButtonDown= 0;*/
  ppopupMenu->hwndNotify      = hwnd;
/*ppopupMenu->hMenu           = NULL;*/
/*ppopupMenu->parentHMenu     = NULL;*/
  ppopupMenu->posSelectedItem = -1;
/*ppopupMenu->hwndActivePopup = NULL;*/
  ppopupMenu->hwndPopupMenu   = hwnd;
  ppopupMenu->rootPopupMenu   = ppopupMenu;

  /* Notify the app we are entering menu mode. wParam is always 0 since this
   * procedure will only be called for menu bar menus not TrackPopupMenu
   * menus.  
   */
  SendMessage(hwnd, WM_ENTERMENULOOP, 0, 0L);

  return(ppopupMenu);
}



/* StartMenuState() 
 */
BOOL FAR StartMenuState(PPOPUPMENU ppopupMenu, int mn)
{
  HWND hwndMenu = ppopupMenu->hwndNotify;
  PMENU pMenu;

  menuSelect = mnFocus = mn;
  fMenu = TRUE;

  /* Lotus Freelance demo programs depend on GetCapture returning their hwnd
   * when in menumode.
   */
  Capture(ppopupMenu->hwndNotify, SCREEN_CAPTURE);
  SendMessage(hwndMenu, WM_SETCURSOR, (WPARAM)(WORD)hwndMenu, MAKELPARAM(MSGF_MENU, 0));

  
  if (ppopupMenu->fIsMenuBar)
    {
      /* We are starting menu mode for a menu that is part of the menu bar of
       * some window. Set the system menu of the window.
       */
      SetSysMenu(hwndMenu);

      /* Find out what menu we should be displaying */
      if (TestWF(hwndMenu, WFICONIC) || TestwndChild(hwndMenu))
        {
GetSysMenu:
          if (!(ppopupMenu->hMenu = GetSysMenuHandle(hwndMenu))) {
              fMenu = FALSE;
              SetCapture(NULL);
              return (FALSE);
          }
          ppopupMenu->fIsSystemMenu = 1;
          /* Set this global because it is used in SendMenuSelect() 
	   */
          fSysMenu = 1;
        }
      else
        {
          /* Set this global because it is used in SendMenuSelect() 
	   */
          fSysMenu = 0;
          ppopupMenu->fIsSystemMenu = 0;
          if (!(ppopupMenu->hMenu = hwndMenu->hMenu))
            {
              goto GetSysMenu;
            }

          pMenu = LockMenu(hwndMenu->hMenu);
#ifndef PMODE
	  if (!hMenuHeap)
	    {
	      _asm
		{
		  mov menuBase, ds
		}
	    }
#endif

          if (!(BASEDMENU(pMenu)->cItems))
            {
              /* If no items in this windows menu bar, just set up for the
	       * system menu. 
	       */
              UnlockMenu(hwndMenu->hMenu);
              goto GetSysMenu;
            }
          UnlockMenu(hwndMenu->hMenu);
          ppopupMenu->alternateHMenu = GetSysMenuHandle(hwndMenu);
        }
    }

  SendMessage(hwndMenu, WM_INITMENU, (WPARAM)(WORD)ppopupMenu->hMenu, 0L);
  if (!IsMenu(ppopupMenu->hMenu)) {
      DebugErr(DBF_ERROR, "Menu destroyed unexpectedly by WM_INITMENU");
      fMenu = FALSE;
      SetCapture(NULL);
      return (FALSE);
  }

  if (ppopupMenu->fIsMenuBar && !ppopupMenu->fIsSystemMenu)
    {
      RecomputeMenuBarIfNeeded(hwndMenu, ppopupMenu->hMenu);
      PositionSysMenu(hwndMenu, ppopupMenu->alternateHMenu);
    }
  else
  if (ppopupMenu->fIsSystemMenu)
      PositionSysMenu(hwndMenu, ppopupMenu->hMenu);

  ChangeToCurrentTask(hwndMenu, hwndDesktop);

  return(TRUE);
}
