#include "user.h"
#include "menu.h"
#include "woahack.h"

PPOPUPMENU pGlobalPopupMenu = NULL;

void HandleMenuMessages(LPMSG lpmsg, PPOPUPMENU ppopupMenu)
{
  register HWND hwnd;
  MSG           msg;
  WORD          ch;
  LONG          cmdHitArea;
  LONG          lParam;
    unsigned    msgRightButton;

  /* Get things out of the structure so that we can access them quicker.  
   */
  hwnd   = lpmsg->hwnd;
  ch	 = (WORD)lpmsg->wParam;
  lParam = (LONG)lpmsg->lParam;

  /* In this switch statement, we only look at messages we want to handle and
   * swallow.  Messages we don't understand will get translated and
   * dispatched. 
   */
  switch (lpmsg->message)
    {
      case WM_RBUTTONDOWN:
        if ((ppopupMenu->trackPopupMenuFlags & TPM_RIGHTBUTTON))
            goto HandleButtonDown;
        if (ppopupMenu->rootPopupMenu->fMouseButtonDown)
        {
            msgRightButton = WM_RBUTTONDOWN;
EatRightButtons:
	        PeekMessage(&msg, NULL, 0, 0, PM_NOYIELD);
            if (msg.message == msgRightButton)
	            GetMessage(&msg, NULL, msgRightButton, msgRightButton);
            return;
        }
        break;
 

      case WM_LBUTTONDOWN:
// Commented out due to TandyT whinings...
//        if ((ppopupMenu->trackPopupMenuFlags & TPM_RIGHTBUTTON))
//            break;

HandleButtonDown:
        /* Find out where this mouse down occurred. 
	 */
         mnFocus = MOUSEHOLD;
        cmdHitArea = MenuFindMenuWindowFromPoint(ppopupMenu,
                                                 MAKEPOINT(lParam));

        if (ppopupMenu->fHasMenuBar)
          {
            BOOL  fSwitchedMenus=FALSE;

            if (LOWORD(cmdHitArea) == -2)
              {
                /* User clicked in the other menu so switch to it. 
		 */
                fSwitchedMenus = TRUE;
                SwitchToAlternateMenu(ppopupMenu);
                cmdHitArea = MAKELONG(-1,HIWORD(cmdHitArea));
              }
            else
            if (!cmdHitArea)
              {
                /* User hit in some random spot. Terminate menus and don't
		 * swallow the message. 
		 */
                MenuCancelMenus(ppopupMenu, 0, 0, 0L);
                return;
              }
          }
        else
          {
            /* This is a non menu bar menu ie. a TrackPopupMenu menu.
	     */
            if (!cmdHitArea)
              {
                if (!ppopupMenu->fTrackPopupMenuInitialMouseClk)
                  {
                    /* In 3.0, when the app did a trackpopupmenu and the mouse
		     * wasn't on the menu when it was initially brought up,
		     * the popup menu would still stay up and the menu would
		     * be track mode.  We now keep track of this fact for
		     * backwards compatibility by forcing us into a mouse down
                     * state. 
		     */
                    ppopupMenu->fTrackPopupMenuInitialMouseClk  = 1;
                    ppopupMenu->rootPopupMenu->fMouseButtonDown = 1;
                    goto SwallowMessage;
                  }

                /* User hit in some random spot. Terminate menus and don't
		 * swallow the message. 
		 */
#if 0
                SendMessage(ppopupMenu->hwndPopupMenu, 
                            MN_CANCELMENUS,
                            0, 0L);
#else
                MenuCancelMenus(ppopupMenu, 0, FALSE, 0L);
#endif
                return;
              }
            ppopupMenu->fTrackPopupMenuInitialMouseClk = 1;
          }


        if (LOWORD(cmdHitArea) == -1)
          {
            /* This is a system menu or a top level menu bar and the hit on
	     * the system menu icon or on a item in the main menu of the
	     * window.  
	     */
            MenuButtonDownHandler(ppopupMenu, HIWORD(cmdHitArea));
            if (!IsMenu(ppopupMenu->hMenu))
                return;
          }
        else
          {
            SendMessage((HWND)LOWORD(cmdHitArea), MN_BUTTONDOWN,
			(WPARAM)HIWORD(cmdHitArea), 0L);
          }



        /* Swallow the message since we handled it. 
	 */
SwallowMessage:
	PeekMessage(&msg, NULL, 0, 0, PM_NOYIELD);
        if (ppopupMenu->trackPopupMenuFlags & TPM_RIGHTBUTTON)
          {
            if (msg.message == WM_RBUTTONDOWN)
    	        /* Eat away the mouse click.  
		 */
	        GetMessage(&msg, NULL, WM_RBUTTONDOWN, WM_RBUTTONDOWN);
          }
        else
          {
            if (msg.message == WM_LBUTTONDOWN)
 	        /* Eat away the mouse down click.
		 */
	        GetMessage(&msg, NULL, WM_LBUTTONDOWN, WM_LBUTTONDOWN);
          }
        return;
        break;


      case WM_MOUSEMOVE:
        if (!ppopupMenu->fMouseButtonDown)
            /* Don't care about this mouse move since the button is up. 
	     */
            return;

        MenuMouseMoveHandler(ppopupMenu, MAKEPOINT(lParam));
        return;
        break;


      case WM_RBUTTONUP:
        if ((ppopupMenu->trackPopupMenuFlags & TPM_RIGHTBUTTON))
            goto HandleButtonUp;
        if (ppopupMenu->rootPopupMenu->fMouseButtonDown)
        {
            msgRightButton = WM_RBUTTONUP;
            goto EatRightButtons;
        }
        break;

 
      case WM_LBUTTONUP:
// Commented out due to TandyT whinings...
//        if ((ppopupMenu->trackPopupMenuFlags & TPM_RIGHTBUTTON))
//            break;

HandleButtonUp:
        if (!ppopupMenu->fMouseButtonDown)
            /* Don't care about this mouse up since we never saw the button
	     * down for some reason.  
	     */
            return;

        /* Find out where this mouse up occurred. 
	 */
        cmdHitArea = MenuFindMenuWindowFromPoint(ppopupMenu,
                                                 MAKEPOINT(lParam));

        if (ppopupMenu->fHasMenuBar)
          {
#if 0
            cmdHitArea = MenuFindMenuWindowFromPoint(
                                          ppopupMenu,
                                          MAKEPOINT(lParam));
#endif
            if (!cmdHitArea)
              {
                /* Button up occurred in some random spot. Terminate menus and
		 * swallow the message. 
		 */
                MenuCancelMenus(ppopupMenu, 0, 0, 0L);
                return;
              }
          }
        else
          {
#if 0
            cmdHitArea = SendMessage(ppopupMenu->hwndPopupMenu, 
				     MN_FINDMENUWINDOWFROMPOINT,
				     0, (LPARAM)lParam);
#endif

            if (!cmdHitArea)
              {
                /* User upclicked in some random spot. Terminate menus and
		 * don't swallow the message. 
		 */
                if (ppopupMenu->trackPopupMenuFlags && 
                    !ppopupMenu->fHierarchyDropped  &&
                    !IsRectEmpty(&ppopupMenu->trackPopupMenuRc) &&
                    PtInRect(&ppopupMenu->trackPopupMenuRc, 
                             MAKEPOINT(lParam)))
                  {
                    /* If a trackpopupmenu, let the app specify a rectangle in
		     * which the user is allowed to upclick and the menu
		     * doesn't go away.  We just select the first item in the
                     * menu and get out of mouse mode.
		     */
                    SendMessage(ppopupMenu->hwndPopupMenu, MN_SELECTITEM, 0, 0L);
                    ppopupMenu->rootPopupMenu->fMouseButtonDown = 0;
                  }
                else
                  {
                    /* Don't do anything with HWND here because the window is
		     * destroyed after this sendmessage. 
		     */
                    DONTREVALIDATE();
                    SendMessage(ppopupMenu->hwndPopupMenu, 
                                MN_CANCELMENUS,
                                0, 0L); 
                  }
                return;
              }
          }
        if (LOWORD(cmdHitArea) == -1)
          {
            /* This is a system menu or a top level menu bar and the button up
	     * occurred on the system menu icon or on a item in the main menu
	     * of the window.  
	     */
            MenuButtonUpHandler(ppopupMenu, HIWORD(cmdHitArea), 0L);
          }
        else
          {
            /*
             * Warning:  It's common for the popup to go away during
             * the processing of this message, so don't add any
             * code that messes with hwnd after this call!
             */
            DONTREVALIDATE();
	    /* we send lParam (that has the mouse co-ords ) for the
	     * app to get it in its SC_RESTORE/SC_MINIMIZE messages
	     * 3.0 compat
	     */
            SendMessage((HWND)LOWORD(cmdHitArea), MN_BUTTONUP,
			(WPARAM)HIWORD(cmdHitArea), lParam);// lParam was zero
          }
        return;
        break;


      case WM_RBUTTONDBLCLK:
      case WM_NCRBUTTONDBLCLK:
        if (!(ppopupMenu->trackPopupMenuFlags & TPM_RIGHTBUTTON))
        {
            if (ppopupMenu->rootPopupMenu->fMouseButtonDown)
            {
                msgRightButton = lpmsg->message;
                goto EatRightButtons;
            }
            break;
        }
        else
        {
            cmdHitArea = MenuFindMenuWindowFromPoint(
                                          ppopupMenu,
                                          MAKEPOINT(lParam));
            if (LOWORD(cmdHitArea) == 0)
              {
                /* Double click on no menu, cancel out and don't swallow so
                 * that double clicks get us out.
                 */
                MenuCancelMenus(ppopupMenu, 0, 0, 0L);
                return;
              }
        }

        /* Swallow the message since we handled it. 
	 */
	PeekMessage(&msg, NULL, 0, 0, PM_NOYIELD);
   	if (msg.message == WM_RBUTTONDBLCLK ||
            msg.message == WM_NCRBUTTONDBLCLK)
	    /* Eat away the mouse click.  
	     */
	    GetMessage(&msg, NULL, 0, 0);
        return;
        break;

      case WM_LBUTTONDBLCLK:
      case WM_NCLBUTTONDBLCLK:
        if ((ppopupMenu->trackPopupMenuFlags & TPM_RIGHTBUTTON))
            break;

        if (ppopupMenu->fHasMenuBar)
          {
            cmdHitArea = MenuFindMenuWindowFromPoint(
                                          ppopupMenu,
                                          MAKEPOINT(lParam));
            if (LOWORD(cmdHitArea) == -1)
              {
                /* Double click on menu, cancel out and don't swallow so
                 * that double clicks on the sysmenu can work.
                 */
                MenuCancelMenus(ppopupMenu, 0, 0, 0L);
                return;
              }
          }
        else
          {
            cmdHitArea = MenuFindMenuWindowFromPoint(
                                          ppopupMenu,
                                          MAKEPOINT(lParam));
            if (LOWORD(cmdHitArea) == 0)
              {
                /* Double click out side menu, cancel out and don't swallow so
		 * that double clicks on the sysmenu can work.
                 */
                MenuCancelMenus(ppopupMenu, 0, 0, 0L);
                return;
              }
          }

        /*
         * Swallow the message since we handled it.
	 */
	PeekMessage(&msg, NULL, 0, 0, PM_NOYIELD);
   	if (msg.message == WM_LBUTTONDBLCLK ||
            msg.message == WM_NCLBUTTONDBLCLK)
	    /* Eat away the mouse click.  
	     */
	    GetMessage(&msg, NULL, 0, 0);

        return;
        break;

      case WM_KEYDOWN:
      case WM_SYSKEYDOWN:
        if (ppopupMenu->rootPopupMenu->fMouseButtonDown)
            return;
        mnFocus = KEYBDHOLD;
        switch (ch)
          {
            case VK_UP:
            case VK_DOWN:
            case VK_LEFT:
            case VK_RIGHT:
            case VK_RETURN:
            case VK_CANCEL:
            case VK_ESCAPE:
            case VK_MENU:
            case VK_F10:
              if (ppopupMenu->hwndActivePopup)
                {
                  /* TrackPopupMenus go away after this sendmessage.
		   */
                  DONTREVALIDATE();
                  SendMessage(ppopupMenu->hwndActivePopup, lpmsg->message, 
			      (WPARAM)ch, 0L);
                }
              else
                  MenuKeyDownHandler(ppopupMenu, ch);
              break;

            default:
TranslateKey:
              TranslateMessage(lpmsg);
              break;
          }

        return;
        break;

      case WM_CHAR:
      case WM_SYSCHAR:
        if (ppopupMenu->hwndActivePopup)
        {
            DONTREVALIDATE();
            SendMessage(ppopupMenu->hwndActivePopup, lpmsg->message, 
			(WPARAM)ch, 0L);
        }
        else
            MenuCharHandler(ppopupMenu, ch);
        return;
        break;


      case WM_SYSKEYUP:
        /* Ignore ALT and F10 keyup messages since they are handled on
	 * the KEYDOWN message.  
	 */
        if (ch==VK_MENU || ch == VK_F10)
	  {
            if (winOldAppHackoMaticFlags & WOAHACK_CHECKALTKEYSTATE)
	      {
		if (winOldAppHackoMaticFlags & WOAHACK_IGNOREALTKEYDOWN)
		  {
                    winOldAppHackoMaticFlags &= ~WOAHACK_IGNOREALTKEYDOWN;
                    winOldAppHackoMaticFlags &= ~WOAHACK_CHECKALTKEYSTATE;
	          }
                else
                    winOldAppHackoMaticFlags |= WOAHACK_IGNOREALTKEYDOWN;
              }

            return;
          }
        /*** fall thru ***/

      case WM_KEYUP:
        /* Do RETURNs on the up transition only 
	 */
        goto TranslateKey;

      case WM_SYSTIMER:
        /* Prevent the caret from flashing by eating all WM_SYSTIMER messages.
	 */
        return;

      default:
        break;
    }

  if (codeCapture == NO_CAP_CLIENT)
      /* Lotus Freelance demo programs depend on GetCapture returning their
       * hwnd when in menumode.
       */
      Capture(ppopupMenu->hwndNotify, SCREEN_CAPTURE);

  TranslateMessage(lpmsg);
  DispatchMessage(lpmsg);
}



void FAR PASCAL MenuLoop(ppopupMenu, lParam)
register PPOPUPMENU ppopupMenu;
LONG                lParam;
/* effects: The menu processing entry point.  
 */
{
  MSG          msg;
  register int hit;
  BOOL         fSendIdle = TRUE;
  BOOL         fInQueue  = FALSE;
  int          menuState;
  HWND         hwndNotify;
  /* Save this in a local so we can see if a window was activated since
   * entering this loop. 
   */
  int          iLocalActivatedWindow = iActivatedWindow;

  fInsideMenuLoop  = TRUE;
  /* Were we called from MenuKeyFilter? If not, simulate a LBUTTONDOWN message
   * to bring up the popup.  
   */
  if (lParam != 0x7FFFFFFFL)
    {
      if (GetKeyState(((ppopupMenu->trackPopupMenuFlags & TPM_RIGHTBUTTON) ? 
                        VK_RBUTTON : VK_LBUTTON)) >= 0)
        {
          /* We think the mouse button should be down but the call to get key
	   * state says different so we need to get outta menu mode. This
	   * happens if clicking on the menu causes a sys modal message box to
	   * come up before we can enter this stuff.  For example, run
	   * winfile, click on drive a: to see its tree. Activate some other
	   * app, then open drive a: and activate winfile by clicking on the
	   * menu. This causes a sys modal msg box to come up just before
	   * entering menu mode.  The user may have the mouse button up but
	   * menu mode code thinks it is down...  
	   */
          /* Need to notify the app we are exiting menu mode because we told
	   * it we were entering menu mode just before entering this function
	   * in SysCommand()... wParam is 1 if this is a TrackPopupMenu.  
	   */
          SendMessage(ppopupMenu->hwndNotify, WM_EXITMENULOOP, 
		       (WPARAM)(ppopupMenu->trackPopupMenuFlags ? 1 : 0), 0L);
          fInsideMenuLoop = FALSE;
          return;
        }

      /* Simulate a WM_LBUTTONDOWN message if not a trackpopupmenu. 
       */
      if (!ppopupMenu->trackPopupMenuFlags)
          /* For TrackPopupMenus, we do it in the TrackPopupMenu function
	   * itself so we don't want to do it again.  
	   */
          if (!StartMenuState(ppopupMenu, MOUSEHOLD))
              goto ExitMenuLoop;

      if ((ppopupMenu->trackPopupMenuFlags & TPM_RIGHTBUTTON))
          msg.message = WM_RBUTTONDOWN;
      else
          msg.message = WM_LBUTTONDOWN;
      msg.lParam = (LPARAM)lParam;
      msg.hwnd = ppopupMenu->hwndPopupMenu;
      goto DoMsg;
    }

  while (fInsideMenuLoop)
    {
      /* Is a message waiting for us? 
       */

      if (PeekMessage(&msg, NULL, 0, 0, PM_NOYIELD))
        {
          hwndNotify = ppopupMenu->hwndNotify;
          if ((!ppopupMenu->trackPopupMenuFlags && 
	       hwndActive != hwndNotify  && 
               !IsChild(hwndActive, hwndNotify)))
            {
	      /* End menu processing if we are no longer the active window.
	       * This is needed in case a system modal dialog box pops up
	       * while we are tracking the menu code for example. It also
	       * helps out Tracer if a macro is executed while a menu is down.
	       */
              /* Also, end menu processing if we think the mouse button is
	       * down but it really isn't. (Happens if a sys modal dialog int
	       * time dlg box comes up while we are in menu mode.)
	       */
              EndMenu();
              ReleaseCapture();
              /* We don't want to have to check the fInsideMenuLoop variable
	       * when exiting this...  
	       */
              goto ExitMenuLoop;
            }


         if (ppopupMenu->fIsMenuBar && msg.message == WM_LBUTTONDBLCLK)
         {
            HWND hWnd;
            HMENU hMenu;
            WORD  menuItem = SC_CLOSE;

            /* Was the double click on the system menu or caption?  
	         */
            hit = FindNCHit(hwndNotify, (LONG) msg.lParam);
            
            if (hit == HTSYSMENU || hit == HTCAPTION)
            {
               /* Get the message out of the queue since we're gonna
		         ** process it.  
		         */

               if (hit == HTCAPTION)
                  menuItem = SC_RESTORE;
               hMenu = GetSysMenuHandle(hwndNotify);
               hWnd = hwndNotify;

PerformSysCommand:
		         GetMessage(&msg, NULL, 0, 0);

		         menuState = GetMenuState(hMenu, menuItem & 0xFFF0, MF_BYCOMMAND);

               if (!(menuState & (MF_DISABLED | MF_GRAYED)) ||
		            (TestwndChild(hwndNotify) && LOWORD(GetExpWinVer(hwndNotify->hInstance)) < VER))
		            /* Only send the sys command if the item is valid.  If
		            ** the item doesn't exist or is disabled, then don't
		            ** post the syscommand. Note that for win2 apps, we
		            ** always send the sys command if it is a child window.
		            ** This is so hosebag apps can change the sys menu. 
		            */
                  PostMessage(hWnd, WM_SYSCOMMAND, (WPARAM) menuItem, 0L);

               MenuCancelMenus(ppopupMenu->rootPopupMenu, 0, 0, 0L);
               return;
            }
            else if (hit == HTMENU)
            {
               if (!TestWF(hwndNotify, WFWIN31COMPAT) &&
                   GetAppCompatFlags(NULL) & GACF_SENDMENUDBLCLK)
                 {
                   /* Hack for JustWrite. If double click on menu bar, get out
		    * of menu mode, and don't swallow the double click
		    * message. This way the message goes to the app and it can
		    * process it however it pleases.
		    */
                   DebugErr(DBF_ERROR, "Menu: 3.0 compat dependency on DBLCLK in menu mode");
                   MenuCancelMenus(ppopupMenu->rootPopupMenu, 0, 0, 0L);
                   return;
                 }

               /*
               ** Jeff's official "Double Click in Maxed MDI child
               ** window's system menu box" HACK -- enacted 10/18/91
               **
               ** If   the first item in the menu is the selected item,
               ** and  the notify window (MDI frame) has a child (MDI client),
               ** and  that client window has a child (MDI child),
               ** and  that child window has a system menu,
               ** and  that child window is maximized,
               ** and  the frame window's first sub menu is the child window's
               **      system menu,
               ** then CHANCES ARE THIS IS AN MDI APP THAT JUST GOT A
               **      DOUBLE CLICK TO CLOSE IT'S MAXIMIZED CHILD WINDOW
               **
               ** I never said it was pretty
               */
               if (  !ppopupMenu->posSelectedItem     &&
                     (hWnd = hwndNotify->hwndChild)   &&
                     (hWnd = hWnd->hwndChild)         &&
                     (hMenu = hWnd->hSysMenu)         &&
                     TestWF(hWnd, WFMAXIMIZED)        &&
                     (GetSubMenu(hwndNotify->hMenu, 0) == GetSubMenu(hWnd->hSysMenu, 0)))
               {
                  goto PerformSysCommand;
               }
            }

         }

          if ((ppopupMenu->trackPopupMenuFlags & TPM_RIGHTBUTTON))
            {
              fInQueue = (msg.message == WM_RBUTTONDOWN ||
                          msg.message == WM_RBUTTONDBLCLK ||
                          msg.message == WM_NCRBUTTONDBLCLK ||
                          msg.message == WM_RBUTTONDBLCLK);
            }
          else
              fInQueue = (msg.message == WM_LBUTTONDOWN ||
                          msg.message == WM_LBUTTONDBLCLK ||
                          msg.message == WM_NCLBUTTONDBLCLK ||
                          msg.message == WM_LBUTTONDBLCLK);

          if (!fInQueue)
	      GetMessage(&msg, NULL, 0, 0);

          if (!CallMsgFilter(&msg, MSGF_MENU))
            {
DoMsg:
              HandleMenuMessages(&msg, ppopupMenu);
              // Make sure the menu is still around after this call.
              if (!fInsideMenuLoop)
                  goto ExitMenuLoop;

              if ((iActivatedWindow != iLocalActivatedWindow) && fInsideMenuLoop)
                {
                  /* Run away and exit menu mode if another window has become
		   * active while a menu was up. 
		   */
                  DebugErr(DBF_WARNING, "Exiting menu mode: another window activated");

                  if (ppopupMenu->trackPopupMenuFlags)
                      MenuCancelMenus(ppopupMenu, 0, 0, 0L);
                  else
                      EndMenu();

                  ReleaseCapture();
                  goto ExitMenuLoop;
                }

              if (hwndCapture != ppopupMenu->hwndNotify)
                {
                  /* We dispatched a message to the app while in menu mode,
                   * but the app released the mouse capture when it never
                   * owned it and now, we will cause menu mode to screw up
                   * unless we fix ourselves up. Set the capture back to 
                   * what we set it to in StartMenuState. (WinWorks does this)
                   */
                  /* Lotus Freelance demo programs depend on GetCapture
		   * returning their hwnd when in menumode.
		   */
                  Capture(ppopupMenu->hwndNotify, SCREEN_CAPTURE);
                  SendMessage(ppopupMenu->hwndNotify, WM_SETCURSOR, (WPARAM)(WORD)ppopupMenu->hwndNotify, MAKELPARAM(MSGF_MENU, 0));
                }

              if (msg.message == WM_SYSTIMER || 
                  msg.message == WM_TIMER ||
                  msg.message == WM_PAINT)
                  goto ShowPopup;
            }
          else
            {
              if (fInQueue)
		  GetMessage(&msg, NULL, 0, 0);
            }

          /* Reenable WM_ENTERIDLE messages. */
          fSendIdle = TRUE;

	} /* if (PeekMessage(&msg, NULL, 0, 0, PM_NOYIELD)) */
      else
        {
ShowPopup:
          /* Is a non visible popup menu around waiting to be shown? 
	   */
          if (ppopupMenu->hwndActivePopup &&
              !TestWF(ppopupMenu->hwndActivePopup, WFVISIBLE))
            {
              /* Paint the owner window before the popup menu comes up so that
	       * the proper bits are saved.  
	       */
              if (ppopupMenu->hwndNotify)
                  UpdateWindow(ppopupMenu->hwndNotify);

              SendMessage(ppopupMenu->hwndActivePopup, MN_SHOWPOPUPWINDOW,
                          0, 0L);

              /* This is needed so that popup menus are properly drawn on sys
	       * modal dialog boxes. 
	       */
              UpdateWindow(ppopupMenu->hwndActivePopup);
              continue;
            }

          if (msg.message == WM_PAINT || msg.message == WM_TIMER)
            {
              /* We don't want to send enter idle messages if we came here via
	       * a goto ShowPopup on paint/Timer message because there may be
	       * other paint/timer messages for us to handle. Zero out the
	       * msg.message field so that if PeekMessage returns null next
	       * time around, this outdated WM_PAINT won't be left over in the
	       * message struct.  
	       */
              msg.message = 0;
              continue;
            }

	  /* We need to send the WM_ENTERIDLE message only the first time
	   * there are no messages for us to process.  Subsequent times we
	   * need to yield via WaitMessage().  This will allow other tasks to
	   * get some time while we have a menu down.  
	   */
	  if (fSendIdle)
	    {
	      SendMessage(ppopupMenu->hwndNotify, WM_ENTERIDLE, (WPARAM)MSGF_MENU,
			  MAKELPARAM(ppopupMenu->hwndActivePopup, 0));
	      fSendIdle = FALSE;
	    }
	  else
	      WaitMessage();

	} /* if (PeekMessage(&msg, NULL, 0, 0, PM_NOYIELD)) else */

    } /* end while (fInsideMenuLoop) */

ExitMenuLoop:
;

} /* MenuLoop() */
