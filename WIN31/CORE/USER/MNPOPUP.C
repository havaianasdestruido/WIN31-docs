/* Supports popup menus.  
 */
#include "user.h"
#include "menu.h"

/* effects: Displays the popup menu at the given coordinates.  
 */
BOOL API ITrackPopupMenu(hMenu, wFlags, x, y, cx, hwndOwner, lpRect)
register HMENU hMenu;
WORD           wFlags;
int            x;
int            y;
int            cx;
HWND           hwndOwner;
CONST RECT FAR* lpRect;
{
  BOOL           fMouseButtonDown;
  HWND           hwndHierarchy;
  PPOPUPMENU     ppopupMenuHierarchy;
  LONG           sizeHierarchy;
  BOOL           fMoveWindow;

  if (!CheckHwnd(hwndOwner) || !hMenu || fInsideMenuLoop || pGlobalPopupMenu)
      /* Allow only one guy to have a popup menu up at a time...
       */
      return(FALSE);

  /* Set this global because it is used in SendMenuSelect() 
   */
  fSysMenu = 0;

  hwndHierarchy = 
  CreateWindowEx(WS_EX_TOPMOST, MAKEINTATOM(MENUCLASS), (LPSTR)NULL, WS_POPUP,
                 x, y, 100, 100,
                 NULL,
                 NULL,
                 hwndOwner->hInstance,
                 (LPSTR)MAKELONG((WORD)hMenu,0));

  if (!hwndHierarchy)
      return(0);

  ppopupMenuHierarchy = (PPOPUPMENU)(DWORD)SendMessage(hwndHierarchy,
                                                MN_GETPPOPUPMENU, 0, 0L);
  ppopupMenuHierarchy->hwndNotify    = hwndOwner;
  ppopupMenuHierarchy->hMenu         = hMenu;
  ppopupMenuHierarchy->rootPopupMenu = ppopupMenuHierarchy;
  ppopupMenuHierarchy->trackPopupMenuFlags = wFlags | 1;

  if (lpRect)
      /* Save the rectangle the user can click within without causing the
       * popup to disappear. (else the rect is empty since we local alloced
       * the struct and filled it with 0.)
       */
      CopyRect(&ppopupMenuHierarchy->trackPopupMenuRc,lpRect);

  if (wFlags & TPM_RIGHTBUTTON)
      fMouseButtonDown=(GetKeyState(VK_RBUTTON) & 0x8000);
  else
      fMouseButtonDown=(GetKeyState(VK_LBUTTON) & 0x8000);

  if (!fMouseButtonDown)
      /* We are not dealing with the mouse. Pretend the initial mouse click
       * stuff is over with. 
       */
      ppopupMenuHierarchy->fTrackPopupMenuInitialMouseClk = 1;

  /* Notify the app we are entering menu mode. wParam is 1 since this is a
   * TrackPopupMenu.  
   */
  SendMessage(hwndOwner, WM_ENTERMENULOOP, (WPARAM)1, 0L);

  /* Send off the WM_INITMENU, set ourselves up for menu mode etc... 
   */
  StartMenuState(ppopupMenuHierarchy, (fMouseButtonDown ? MOUSEHOLD : 
                                                          KEYBDHOLD));

  /* Send the initmenupopup message.
   */
  SendMessage(ppopupMenuHierarchy->hwndNotify, WM_INITMENUPOPUP,
	      (WPARAM)hMenu, 0L);
  if (!IsMenu(hMenu)) {
      DebugErr(DBF_ERROR, "Menu destroyed unexpectedly by WM_INITMENUPOPUP");
      goto Fail;
  }

  /* Size the menu window if needed... 
   */
  sizeHierarchy = (LONG)SendMessage(hwndHierarchy, MN_SIZEWINDOW, (WPARAM)1, 0L);
  if (!sizeHierarchy)
    {
Fail:
      /* Release the mouse capture we set when we called StartMenuState...
       */
      ReleaseCapture();

      if (IsWindow(hwndHierarchy))
          DestroyWindow(hwndHierarchy);

      /* Notify the app we have exited menu mode.  wParam is 1 since this is a
       * TrackPopupMenu.  
       */
      SendMessage(hwndOwner, WM_EXITMENULOOP, (WPARAM)1, 0L);

      return(FALSE);
    }


  fMoveWindow = FALSE;

  if ((wFlags & TPM_CENTERALIGN) || (wFlags & TPM_RIGHTALIGN))
    {
      fMoveWindow = TRUE;
      if (wFlags & TPM_CENTERALIGN)
          x = x - LOWORD(sizeHierarchy)/2;
      else
          x = x - LOWORD(sizeHierarchy);
    }

  if (x < 0)
    {
      fMoveWindow = TRUE;
      x = 0;
    }

  if (y < 0)
    {
      fMoveWindow = TRUE;
      y = 0;
    }

  if ((x + LOWORD(sizeHierarchy) + (cxBorder << 1)) > cxScreen)
    {
      fMoveWindow = TRUE;
      x = x - LOWORD(sizeHierarchy);
    }
  if ((y + HIWORD(sizeHierarchy)) > cyScreen)
    {
      fMoveWindow = TRUE;
      y = cyScreen - HIWORD(sizeHierarchy);
    }

  if (fMoveWindow)
      SetWindowPos(hwndHierarchy, NULL, x, y, 0, 0, 
                   SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);


  ShowWindow(hwndHierarchy, SW_SHOWNOACTIVATE);


  if (!fMouseButtonDown)
      /* Select the first item in the menu. 
       */
      SendMessage(hwndHierarchy, MN_SELECTITEM, 0, 0L);

  /* Set the GlobalPopupMenu variable so that EndMenu works for popupmenus so
   * that WinWart II people can continue to abuse undocumented functions. This
   * is nulled out in MenuCancelMenus.
   */
  pGlobalPopupMenu = ppopupMenuHierarchy;

  MenuLoop(ppopupMenuHierarchy,
           (fMouseButtonDown ? MAKELONG(ptCursor.x,ptCursor.y) : 
                               0x7FFFFFFFL));
  return(TRUE);
}
