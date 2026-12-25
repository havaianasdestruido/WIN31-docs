/****************************************************************************/
/*									    */
/*  MSSYSCMD.C	-							    */
/*									    */
/*	System Command Routines 					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"
#include "menu.h"

extern PPOPUPMENU pGlobalPopupMenu;
VOID FAR PASCAL SwitchToThisWindow(HWND, BOOL);

/*--------------------------------------------------------------------------*/
/*									    */
/*  HandleNCMouseGuys() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL HandleNCMouseGuys(hwnd, message, htArea, lParam)
register HWND hwnd;
register WORD message;
int	      htArea;
LPARAM	      lParam;
{
  WORD      syscmd;
  MSG       msg;

  syscmd = 0xFFFF;
  switch ((WORD)htArea)
    {
      case HTCAPTION:
	  switch (message)
	    {
	      case WM_NCLBUTTONDBLCLK:
		  if (TestWF(hwnd, WFMINIMIZED) || TestWF(hwnd, WFMAXIMIZED))
		      syscmd = SC_RESTORE;
		  else if (TestWF(hwnd, WFMAXBOX))
		      syscmd = SC_MAXIMIZE;
		  break;

         case WM_NCLBUTTONDOWN:
            if ((ActivateWindow((HWND)GetTopLevelWindow(hwnd), AW_USE2)) ||
               (hwndActive == (HWND)GetTopLevelWindow(hwnd))               )
		         syscmd = SC_MOVE;
		      break;
	    }
	  break;

      case HTSYSMENU:
      case HTMENU:
      case HTHSCROLL:
      case HTVSCROLL:
	  if (message == WM_NCLBUTTONDOWN || message == WM_NCLBUTTONDBLCLK)
	    {
	      switch (htArea)
		{
		  case HTSYSMENU:
		      if (message == WM_NCLBUTTONDBLCLK)
			{
			  syscmd = SC_CLOSE;
			  break;
			}
		      /*** FALL THRU ***/

		  case HTMENU:
		      syscmd = SC_MOUSEMENU;
		      break;

		  case HTHSCROLL:
		      syscmd = SC_HSCROLL;
		      break;

		  case HTVSCROLL:
		      syscmd = SC_VSCROLL;
		      break;
		}
	    }
	  break;
    }

  switch (syscmd)
    {
      case SC_MINIMIZE:
      case SC_MAXIMIZE:
      case SC_CLOSE:
	  /* Only do double click commands on an upclick.
	   * This code is very sensitive to changes from this state.
	   * Eat any mouse messages.
	   */
	  if (rgbKeyState[VK_LBUTTON] & 0x8000)
	    {
	      Capture(hwnd, WINDOW_CAPTURE);

	      while (rgbKeyState[VK_LBUTTON] & 0x8000)
		  PeekMessage((LPMSG)&msg, NULL,
			      WM_MOUSEFIRST, WM_MOUSELAST, PM_REMOVE);

	      ReleaseCapture();
	    }
	  /*** FALL THRU ***/

      case SC_SIZE:
      case SC_MOVE:
	  /* For SysCommands on system menu, don't do if menu item is
	   * disabled.  
	   */
	  if (TestWF(hwnd, WFSYSMENU))
	    {
	      /* skip this check for old app child menus (opus)
	       */
	      if (LOWORD(GetExpWinVer(hwnd->hInstance)) >= VER || 
		  !TestwndChild(hwnd))
		{
		  SetSysMenu(hwnd);
		  if (GetMenuState(GetSysMenuHandle(hwnd), (syscmd & 0xFFF0),
		                MF_BYCOMMAND) & (MF_DISABLED | MF_GRAYED))
		      return;
		}
	    }
	  break;
    }

    if (syscmd != 0xFFFF)
    {
        if (syscmd == SC_CLOSE)
            /*
            ** We're closing this window so it shouldn't be too big a
            ** surprise if the hwnd is invalid when we come back
            */
            DONTREVALIDATE();
        SendMessage(hwnd, WM_SYSCOMMAND, (WPARAM)(syscmd | htArea), lParam);
    }
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  SysCommand() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

VOID FAR SysCommand(HWND hwnd, int cmd, LPARAM lParam)
{
  int	     htArea;
  CHECKPOINT *pcp;
  char       szBuff[150];

  htArea = (cmd & 0x0F);
  cmd -= htArea;
  pcp  = (CHECKPOINT *)InternalGetProp(hwnd, PROP_CHECKPOINT, INTERNAL_PROP);
  
  /* Intense hack o' death. */
  if ((LONG)lParam == 0x00010000L)
      lParam = 0L;

  /* If some other tracking is going on, then cancel it. */
  if (hwndCapture == hwndDesktop)
      SendMessage(hwndDesktop, WM_CANCELMODE, 0, (DWORD)0);

  /* If for some reason the CANCELMODE didn't do anything,
   * or the window is disabled, ignore the SysCommand.
   */
  if (hwndCapture == NULL && !TestWF(hwnd, WFDISABLED))
    {
      if (hwndSysModal != NULL)
	{
	  switch ((WORD)cmd)
	    {
	      case SC_SIZE:
	      case SC_MOVE:
	      case SC_MINIMIZE:
	      case SC_MAXIMIZE:
                  if (hTaskLockInput)
                      /* If in hard mode, allow these commands to go through 
		       */
                      break;

	      case SC_NEXTWINDOW:
	      case SC_PREVWINDOW:
              case SC_SCREENSAVE:
		  return;
	    }
	}

      /* Ask CBT, if present, whether it is OK to carryout this command */

      if (IsHooked(WH_CBT) &&
	      (BOOL)(DWORD)CallHook(HCBT_SYSCOMMAND, (WPARAM)cmd, (LPARAM)lParam, WH_CBT))
      {
	  return;  /* Not allowed by CBT; So, return. */
      }

      switch ((WORD)cmd)
	{
	  case SC_RESTORE:
              cmd = SW_RESTORE;
	      goto MinMax;

	  case SC_MINIMIZE:
	      cmd = SW_MINIMIZE;

	      /* Are we already minimized? */
	      if (TestWF(hwnd, WFMINIMIZED))
		  break;
	      goto MinMax;

	  case SC_MAXIMIZE:
	      cmd = SW_MAXIMIZE;

	      /* Are we already maximized? */
	      if (TestWF(hwnd, WFMAXIMIZED))
		  break;

MinMax:
              ShowWindow(hwnd, cmd);
	      break;

	  case SC_SIZE:
	      MoveSize(hwnd, htArea);
	      break;

	  case SC_MOVE:
	      MoveSize(hwnd, (htArea == NULL) ? MVKEYMOVE : MVMOVE);
	      break;

	  case SC_CLOSE:
              DONTREVALIDATE();
              // WARNING: hwnd is history after this call!
	      SendMessage(hwnd, WM_CLOSE, 0, 0L);

              break;

	  case SC_NEXTWINDOW:
	  case SC_PREVWINDOW:
	      NextWindow((BOOL)LOWORD(lParam));
	      break;

	  case SC_KEYMENU:
              if (!pGlobalPopupMenu)
                {
                  /* A menu was selected via keyboard. Find out who the owner
		   * of the menu is before handing it off to the
		   * MenuKeyFilter. Also notify the window that it is entering
		   * menumode.  
		   */
                  if (pGlobalPopupMenu = GetMenuPPopupMenu(hwnd))
                    {
		      MenuKeyFilter(pGlobalPopupMenu, (int)LOWORD(lParam));
                      FreePopupMenu((HANDLE)pGlobalPopupMenu);
                      pGlobalPopupMenu = NULL;
                    }
                }
	      break;

	  case SC_MOUSEMENU:
              /* A mouse click occurred on a toplevel menu. Find out who the
	       * owner of the menu is before calling MenuLoop. (ie.  find out
	       * who should get the WM_COMMAND messages when the user makes a
	       * selection.) Also notify window it is entering menu mode.  
	       */
              if (!pGlobalPopupMenu)
                {
                  if (pGlobalPopupMenu = GetMenuPPopupMenu(hwnd))
                    {
		      MenuLoop(pGlobalPopupMenu, (LONG)lParam);
                      FreePopupMenu(pGlobalPopupMenu);
                      pGlobalPopupMenu = NULL;
                    }
                }
	      break;

	  case SC_VSCROLL:
	  case SC_HSCROLL:
	      SBTrackInit(hwnd, lParam, htArea);
	      break;

	  case SC_TASKLIST:
	    {
	      HCURSOR	hCursor=NULL;
              HCURSOR   hCursorLast;


	      hCursor = LoadCursor(NULL, IDC_WAIT);
              if (hCursor)
                {
   	          ShowCursor(TRUE);
                  hCursorLast = SetCursor(hCursor);
                }

              // Try in the windows directory first.
              GetWindowsDirectory(szBuff, sizeof(szBuff));
              if (szBuff[lstrlen(szBuff) - 1] != '\\')
                  lstrcat(szBuff, "\\");
              lstrcat(szBuff, (LPSTR)pTaskManName);
              wvsprintf(szBuff+lstrlen(szBuff),
                        " %d %d", (LPSTR)&lParam);

	      if (WinExec((LPSTR)szBuff, SW_SHOWNORMAL) <= 32) {
                  // If it wasn't in the windows directory then try
                  // searching the full path.
                  lstrcpy(szBuff, pTaskManName);
                  wvsprintf(szBuff+lstrlen(szBuff),
                            " %d %d", (LPSTR)&lParam);
                  WinExec((LPSTR)szBuff, SW_SHOWNORMAL);
              }

              if (hCursor)
                {
  	          ShowCursor(FALSE);
	          SetCursor(hCursorLast);
                }
	      break;
	    }

          case SC_SCREENSAVE:
            {
              char    szBoot[10];
              char    szSystemINI[20];
              char    szScreenSave[20];

	      if (fMessageBox || fMenu || hwndSysModal)
                  /* Do nothing if hard message box or screen is locked or
		   * menu is up. 
		   */
                  break;

              /* Load the strings "boot", "scrnsave.exe" from the resources.
	       * Since we are idle, who cares how much time this really takes.
	       */
              LoadString(hInstanceWin, STR_SYSTEMINI, szSystemINI, 
                         sizeof(szSystemINI));
              LoadString(hInstanceWin, STR_BOOT, szBoot, sizeof(szBoot));
              LoadString(hInstanceWin, STR_SCREENSAVEEXE, szScreenSave, 
                         sizeof(szScreenSave));

              /* Load the scrnsave.exe name from SYSTEM.INI (-3 for the /s
	       * parameter)
	       */
              GetPrivateProfileString(szBoot, szScreenSave, szScreenSave,
			szBuff, sizeof(szBuff)-3,
			szSystemINI);

	      lstrcat(szBuff, " /s");

	      WinExec((LPSTR)szBuff, SW_SHOWNORMAL);

	      break;
            }

          case SC_HOTKEY:
            {
              /* Loword of the lparam is window to switch to 
	       */
              if (IsWindow((HWND)LOWORD(lParam)))
                {
                  hwnd = GetLastActivePopup((HWND)LOWORD(lParam));

                  if (!IsWindow(hwnd))
                      hwnd = (HWND)LOWORD(lParam);

                  SwitchToThisWindow(hwnd, TRUE);
                }
            }
	}
    }
}

