/****************************************************************************/
/*									    */
/*  MNSYS.C -								    */
/*									    */
/*	System Menu Routines						    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "menu.h"

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetSysMenuHandle() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HMENU FAR GetSysMenuHandle(hwnd)

register HWND hwnd;

/* effects: Returns a handle to the system menu of the given window. NULL if
 * the window doesn't have a system menu.  
 */
{
  register HMENU hMenu;

  if (TestWF(hwnd, WFSYSMENU))
    {
      hMenu = hwnd->hSysMenu;

      /* If the window doesn't have a System Menu, use the default one.  
       */
      if (!hMenu)
	  hMenu = hSysMenu;
    }
  else
    hMenu = NULL;

  return(hMenu);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetSysMenu() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR SetSysMenu(hwnd)

register HWND hwnd;

{
  register HMENU hMenu;
  WORD		 wSize;
  WORD		 wMinimize;
  WORD		 wMaximize;
  WORD		 wMove;
  WORD		 wRestore;
  BOOL           fFramedDialogBox;

  /* Get the handle of the current system menu. */
  if (hMenu = GetSysMenuHandle(hwnd))
    {
      /* Are we dealing with a framed dialog box with a sys menu? */
      fFramedDialogBox = 
	      ((TestWF(hwnd, WFBORDERMASK) == (BYTE)LOBYTE(WFDLGFRAME)) ||
               (TestWF(hwnd, WEFDLGMODALFRAME)));
	      
      /* Needed for initial ALT-Space combination. */
      PositionSysMenu(hwnd, hMenu);
      hMenu = GetSubMenu(hMenu, 0);

      /* System modal window: no size, icon, zoom, or move. */
      wSize = wMaximize = wMinimize = wMove = 
                     (!hwndSysModal || hTaskLockInput ? MF_ENABLED : MF_GRAYED);
      wRestore = MF_GRAYED;

      /* Minimized exceptions: no minimize, restore. */
      if (!TestWF(hwnd, WFMINBOX))
	  wMinimize = MF_GRAYED;
      else
	{
	  if (TestWF(hwnd, WFMINIMIZED))
	    {
	      wRestore  = MF_ENABLED;
	      wMinimize = MF_GRAYED;
	      wSize	= MF_GRAYED;
            }
	}

      /* Maximized exceptions: no maximize, restore. */
      if (!TestWF(hwnd, WFMAXBOX))
	  wMaximize = MF_GRAYED;
      else
	{
	  if (TestWF(hwnd, WFMAXIMIZED))
	    {
	      wRestore  = MF_ENABLED;
	      /* If the window is maximized but it isn't larger than the
	       * screen, we allow the user to move the window around the
	       * desktop (but we don't allow resizing). 
	       */
              if (TestWF(hwnd, WFCHILD))
                {
                  wMove     = MF_GRAYED;
                }
              else
                {
  	          if (hwnd->rcWindow.bottom-hwnd->rcWindow.top >= cyScreen &&
                      hwnd->rcWindow.right - hwnd->rcWindow.left >= cxScreen)
	              wMove     = MF_GRAYED;
	          else
      	              wMove     = MF_ENABLED;
                }

	      wSize     = MF_GRAYED;
              wMaximize = MF_GRAYED;
	    }
	}

      if (!TestWF(hwnd, WFSIZEBOX))
	  wSize = MF_GRAYED;

      if (!fFramedDialogBox)
	{
	  EnableMenuItem(hMenu, SC_SIZE, wSize);
          EnableMenuItem(hMenu, SC_MINIMIZE, wMinimize);
          EnableMenuItem(hMenu, SC_MAXIMIZE, wMaximize);
          EnableMenuItem(hMenu, SC_RESTORE, wRestore);
        }

      EnableMenuItem(hMenu, SC_MOVE, wMove);
      if (hMenu == hSysMenu)
        {
          /* Enable Close if this is the global system menu. Some hosebag may
	   * have disabled it. 
	   */
          EnableMenuItem(hMenu, SC_CLOSE, MF_ENABLED);
          EnableMenuItem(hMenu, SC_TASKLIST, MF_ENABLED);
        }
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetSystemMenu() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HMENU API IGetSystemMenu(hwnd, fRevert)

register HWND hwnd;
BOOL	      fRevert;

{
  HMENU	 hMenu;

  if (CheckHwnd(hwnd))
    {
      /* Should we start with a fresh copy? */
      if (fRevert)
	{
	  /* Destroy the old system menu. */
	  if (hwnd->hSysMenu && hwnd->hSysMenu != hSysMenu)
	    {
	      DestroyMenu(hwnd->hSysMenu);
	      hwnd->hSysMenu = NULL;
	    }
	}
      else
	{
	  /* Do we need to load a new system menu? */
	  if (!hwnd->hSysMenu && TestWF(hwnd, WFSYSMENU))
	    {
	      hMenu = hwnd->hSysMenu = 
		      LoadMenu(hInstanceWin, MAKEINTRESOURCE(ID_SYSMENU));
              /*
               * We've just created a new system menu for this guy.  If
               * there's a popup out there, and it belongs to this window,
               * then we'd better update it's system menu or all the
               * changes the app makes to this one won't show up!
               */
              if (pGlobalPopupMenu && !pGlobalPopupMenu->trackPopupMenuFlags &&
                  pGlobalPopupMenu->hwndPopupMenu == hwnd)
                {
                  if (pGlobalPopupMenu->fIsSystemMenu)
                      pGlobalPopupMenu->hMenu = hMenu;
                  else
                      pGlobalPopupMenu->alternateHMenu = hMenu;
                }
	    }
	}

      /* Return the handle to the system menu. */
      if (hwnd->hSysMenu)
	  return(GetSubMenu(hwnd->hSysMenu, 0));
    }

  return(NULL);
}
