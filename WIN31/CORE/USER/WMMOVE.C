/****************************************************************************/
/*                                                                          */
/*  WMMOVE.C -                                                              */
/*                                                                          */
/*      Window Moving and Sizing Routines                                   */
/*                                                                          */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"
#include "menu.h"

// These values are ind exes that represent rect sides. These indexes are
// used as indexes into rgimpiwx and rgimpiwy (which are indexes into the
// the rect structure) which tell the move code where to store the new x & y
// coordinates. Notice that when two of these values that represent sides
// are added together, we get a unique list of contiguous values starting at
// 1 that represent all the ways we can size a rect. That also leaves 0 free
// a initialization value.
//
// The reason we need rgimpimpiw is for the keyboard interface - we
// incrementally decide what our 'move command' is. With the mouse interface
// we know immediately because we registered a mouse hit on the segment(s)
// we're moving.
//
//	 4	     5
//	  \ ___3___ /
//	   |	   |
//	   1	   2
//	   |_______|
//	  /    6    \
//	 7	     8
//
// NOTE: These tables depend on the order of the HT* defines.
// They are used in winmgr3.asm as well.
//
BYTE CODESEG rgimpimpiw[] = { 1, 3, 2, 6 };
BYTE CODESEG rgimpiwx[]   = { 0, 0, 2, -1, 0, 2, -1, 0, 2, 0 };
BYTE CODESEG rgimpiwy[]   = { 0, -1, -1, 1, 1, 1, 3, 3, 3, 1 };
BYTE CODESEG rgimpx[]	  = { 1, 2, 0, 1, 2, 0, 1, 2 };
BYTE CODESEG rgimpy[]	  = { 0, 0, 3, 3, 3, 6, 6, 6 };

HBITMAP FAR PASCAL CreateMonoBitmap(HBITMAP);

/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  TM_MoveDragRect() -                                                     */
/*                                                                          */
/*--------------------------------------------------------------------------*/

void TM_MoveDragRect(DWORD pt)

{
  switch(cmd)
    {
      case MVMOVE:
	  MoveRect(pt);
          break;

      case MVKEYSIZE:
          break;

      default:
	  SizeRect(pt);
    }
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  MS_TrackMove() -                                                        */
/*                                                                          */
/*--------------------------------------------------------------------------*/

void MS_TrackMove(register HWND hwnd,
                              WORD          message,
			      WPARAM	    wParam,
			      LPARAM	    lParam,
                              LPRECT        lpRect)
{
  int     dxMove;
  int     dyMove;
  POINT   pt;
  BOOL    fSlower;
  RECT    rc;
  RECT    rcT;
  CHECKPOINT * pcp;

  /* Sleazy Desktop Grid Hack-o-rama.  Only work on TopLevel Windows. */
  if ((cxyGranularity > 1) &&
      (hwnd->hwndParent == hwndDesktop) &&
      (!TestWF(hwnd, WFMINIMIZED)))
    {
#ifdef WHATISTHISDOING
      pt.x = ((LOWORD(lParam) + (cxyGranularity/2)-1) / 
	                   cxyGranularity) * cxyGranularity + cxSzBorderPlus1;
      pt.y = ((HIWORD(lParam) + (cxyGranularity/2)-1) / 
	                   cxyGranularity) * cxyGranularity;
#else
      pt.x = ((LOWORD(lParam)/cxyGranularity) * cxyGranularity);
      pt.y = ((HIWORD(lParam)/cxyGranularity) * cxyGranularity);
#endif

      lParam = MAKELPARAM(pt.x, pt.y);
    }
  else
    {
      pt.x = LOWORD(lParam);
      pt.y = HIWORD(lParam);
    }


  switch (message)
    {
      case WM_LBUTTONUP:

          /* Don't reset the mouse position when done. */
          fmsKbd = FALSE;
Accept:
          /* Turn off rect, unlock screen, release capture, and stop tracking.
	   * 1 specifies end and accept drag. 
	   */
          DrawDragRect(NULL, 1);

Cancel:
          ClipCursor((LPRECT)NULL);
	  LockWindowUpdate(NULL);
          ReleaseCapture();

#ifdef DISABLE
          LockMyTask(FALSE);
#endif
          fTrack = FALSE;
          if (hdragIcon)
            {
              fdragIcon = FALSE;
              SetCursor(hCursNormal);
            }

          /* If using the keyboard, restore the initial mouse position. 
	   */
          if (fmsKbd)
            {
              if (TestWF(hwnd, WFMINIMIZED))
                  SetCursor(hCursNormal);
              SetCursorPos(ptRestore.x, ptRestore.y);
            }


          if (!fSysMenu)
            {
              /* If we haven't sized this guy then SWP will just bring him to
	       * the top and activate him.  Otherwise, we must ask the CBT
	       * hook if it's OK.  If not, just reset the drag rect.  If OK,
	       * clear the minimized bit (or maximized bit) if we're sizing.  
	       */
              if (!EqualRect(&rcDrag, &rcWindow))
                {
		  if (!CallHook(HCBT_MOVESIZE, (WPARAM)(WORD)hwnd,
				(LPARAM)(LPRECT)&rcDrag, WH_CBT))
                    {
                      if (cmd != MVMOVE)
                        {
                          if (TestWF(hwnd, WFMINIMIZED))
                            {
                              /* Save the minimized position. */
			      CkptRestore(hwnd, rcWindow);
                              ClrWF(hwnd, WFMINIMIZED);
                            }
                          else if (TestWF(hwnd, WFMAXIMIZED))
                              ClrWF(hwnd, WFMAXIMIZED);
			}
		      else if (TestWF(hwnd,WFMINIMIZED))
			{
			  pcp = CkptRestore(hwnd,rcWindow);
			  if (pcp)
			      pcp->fDragged = TRUE;
			}
                    }
                  else
                      CopyRect(&rcDrag, &rcWindow);
                }

              /* Move to new location relative to parent. */
              InternalGetClientRect(hwnd->hwndParent, (LPRECT)&rc);
              OffsetRect(&rcDrag, -rc.left, -rc.top);

	      /* if minimized, compute the new position
	       */
              if (TestWF(hwnd, WFMINIMIZED))
                {
                  /* For parking lot, use mouse position, and then compute the
                   * upper left corner of the icon.
		   */
                  SetRect(&rcT, 
			  (LOWORD(lParam) - (rgptMinMax[0].x>>1)) - rc.left,
			  (HIWORD(lParam) - (rgptMinMax[0].y>>1)) - rc.top,
                          0, 0);

		  SetRect(&rcDrag, rcT.left, rcT.top,
			  rcT.left + rgwSysMet[SM_CXICON],
			  rcT.top + rgwSysMet[SM_CYICON]);

		}
	      else
                {
                  /* Byte align the client area (if necessary). */
                  CheckByteAlign(hwnd, (LPRECT)&rcDrag);
                }


              if (!hwnd->hwndParent)
                  /* For top level windows, make sure at least part of the
		   * caption is always visible on the screen.
		   */
                  rcDrag.top = max(rcDrag.top, -(cyCaption+cxBorder)+1);

              /* OR in SWP_NOSIZE so it doesn't redraw if we're just moving. */
              SetWindowPos(hwnd, NULL, rcDrag.left, rcDrag.top,
                                       rcDrag.right - rcDrag.left,
                                       rcDrag.bottom - rcDrag.top,
                                       (cmd == MVMOVE) ? SWP_NOSIZE : 0);

              if (hdragIcon)
                {
                  CkptRestore(hwnd, rcDrag);
                  DisplayIconicWindow(hwnd, TRUE, TRUE);
	          hwndDragIcon = NULL;
                }
		
              /* Send this message for winoldapp support */
              SendMessage(hwnd, WM_EXITSIZEMOVE, 0, 0L);

            }


          /* Do not post another menu if we just destroyed the icon menu. */
	  if (fSysMenu)
	    {
              if (TestWF(hwnd, WFCHILD))
		  SendMessage(hwnd, WM_SYSCOMMAND, (WPARAM)SC_KEYMENU, (LPARAM)(DWORD)'-');
              else
		  SendMessage(hwnd, WM_SYSCOMMAND, (WPARAM)SC_KEYMENU,
			      (LPARAM)(DWORD)MENUSYSMENU);
	    }
          break;

      case WM_KEYDOWN:
      case WM_SYSKEYDOWN:
          /* Assume we're not moving the drag rectangle. */
          dxMove = dyMove = 0;

          /* We move or size slower if the control key is down. */
          fSlower = (GetKeyState(VK_CONTROL) < 0);

	  switch ((WORD)wParam)
            {
              case VK_RETURN:
		  lParam = (LPARAM)GetMessagePos();
                  goto Accept;

              case VK_ESCAPE:
                  /* 2 specifies end and cancel drag. 
		   */
                  DrawDragRect(NULL, 2);
                  CopyRect(&rcDrag, &rcWindow);
                  if (TestWF(hwnd, WFMINIMIZED))
                    {
                      /* If window is minimized, we need to offset the lParam
		       * by half an icon width/height because we need to fake
		       * the mouse being in the center of the icon so that
		       * things are restored to their old state properly. 
		       */
		      /* At this point lParam DOES NOT contain the mouse
		       * co-ordinates because what we got is a KEYDOWN message
		       * and so, we generate lParam from old window location;
		       * Fix for Bug #5506 --SANKAR-- 10-22-89 Fixed the fix
		       * for size difference, --CRAIGC-- 
		       */
		      lParam = MAKELPARAM(rcDrag.left + (rgptMinMax[0].x>>1),
					rcDrag.top + (rgptMinMax[0].y>>1));
                    }
                  goto Cancel;

              case VK_LEFT:
	      case VK_RIGHT:
                  if (impx == 0)
		    {
		      impx = rgimpimpiw[(WORD)wParam - VK_LEFT];
                      goto NoOffset;
                    }
                  else
		    {
                      if (fSlower)
                          dxMove = 1;
                      else
                          dxMove = max(cxSize >> 1, cxyGranularity);

		      if ((WORD)wParam == VK_LEFT)
                          dxMove = -dxMove;

                      goto KeyMove;
                    }

              case VK_UP:
	      case VK_DOWN:
                  if (impy == 0)
		    {
		      impy = rgimpimpiw[(WORD)wParam - VK_LEFT];
NoOffset:
                      dxMouse = dyMouse = 0;
                    }
                  else
		    {
                      if (fSlower)
                          dyMove = 1;
                      else
                          dyMove = max(cySize >> 1, cxyGranularity);

		      if ((WORD)wParam == VK_UP)
                          dyMove = -dyMove;
                    }

KeyMove:
                  if (cmd == MVMOVE)
		    {
                      /* Use the current rect position as the current mouse
		       * position 
		       */
		      lParam = (LPARAM)*((DWORD *)&rcDrag);
                    }
                  else
		    {
                      /* Get the current mouse position */
		      lParam = (LPARAM)GetMessagePos();
                    }

                  /* Calc the new 'mouse' pos */
                  if (impx != 0)
                      *((WORD FAR *)&lParam + 0) = *((WORD *)&rcDrag + 
                                                  rgimpiwx[impx]) + dxMove;

                  if (impy != 0)
                      *((WORD FAR *)&lParam + 1) = *((WORD *)&rcDrag + 
                                                   rgimpiwy[impy]) + dyMove;

                  if (cmd != MVMOVE)
                    {
                      /* Calculate the new move command. */
                      cmd = impx + impy;

                      /* Change the mouse cursor for this condition. */
		      SendMessage(hwnd, WM_SETCURSOR, (WPARAM)(WORD)hwnd,
				  MAKELPARAM(cmd + HTSIZEFIRST - MVSIZEFIRST,
                                           WM_MOUSEMOVE));
                    }

                  /* We don't want to call SetCursorPos() if the rect position
		   * is outside of rcParent because that'll generate a mouse
		   * move which will jerk the rect back again. This is here so
		   * we can move rects partially off screen without regard to
		   * the mouse position.  
		   */
                  pt.x = LOWORD(lParam) - dxMouse;
                  pt.y = HIWORD(lParam) - dyMouse;
                  if (PtInRect((LPRECT)&rcParent, pt) || hdragIcon)
                      SetCursorPos(pt.x, pt.y);

                  /* Move or size the rect using lParam as our mouse 
                     coordinates */
		  TM_MoveDragRect((DWORD)lParam);
                  break;

            } /* of inner switch */

          break;

      case WM_MOUSEMOVE:
	  if (hdragIcon)
            {
              pt.x -= dxMouse;
              pt.y -= dyMouse;

              if (!PtInRect(lpRect, pt))
                {
                  /* We come here if we are really moving, not just clicking. 
		   */
                  if (fSysMenu)
                    {
                      ReleaseCapture();
                      dxMouse = dyMouse = 0;

                      /* Change the cursor to the icon image. */
                      SetCursor(hdragIcon);
                      fdragIcon = TRUE;

                      /* Hide the title window and the iconic window. */
		      ShowIconTitle(hwnd, FALSE);

		      /* When an Iconic window is moved around, remember
		       * its hwnd and use it in IsWindowVisible().
  		       * Fix for Bug #57 -- SANKAR -- 08-08-89 -- 
		       */
		      hwndDragIcon = hwnd;
                      SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
                          SWP_HIDEWINDOW | SWP_NOMOVE |
                          SWP_NOSIZE | SWP_NOACTIVATE);

#ifdef DISABLE
                      UpdateWindow(hwndDesktop);
#endif
#ifdef DISABLE
                      /* No need to LockWindowUpdate since we are only moving
		       * iconic windows here and we turn them into cursors.
		       * This also allows the WM_PAINT messages from the above
		       * SWP to go through and we paint whatever window the
		       * icon happens to be over. DavidDS
		       */
                      /* Lock Screen so nobody draws while we move/size, 
                         capture mouse. */
		      LockWindowUpdate(hwndDesktop);
#endif

#ifdef DISABLE
                      /* Prevent other tasks from running. */
                      LockMyTask(TRUE);
#endif
                      SetCapture(hwnd);
                      fSysMenu = FALSE;
                    }
                }
            }

	  TM_MoveDragRect((DWORD)lParam);
          break;
    }
}



/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  MS_DragIconic() -                                                       */
/*                                                                          */
/*--------------------------------------------------------------------------*/

DWORD MS_DragIconic(register HWND hwnd)

/* effects: Returns a long value. The lowword is an icon the hiword is a bool
 * which if true means we should destroy the icon when we are done with it. 
 */
{
  register HICON   hIcon;
  HICON            hIconMono;



  if (TestWF(hwnd, WFMINIMIZED))
    {
      hIcon = (HICON)((PCLS)(hwnd->pcls)->hIcon);
      if (!hIcon)
        {
	  hIcon = (HICON)(DWORD)SendMessage(hwnd, WM_QUERYDRAGICON, 0, 0L);
          if (!hIcon)
	    {
	      return(MAKELONG(hIconSample, FALSE));
            }
        }

      /* Convert the icon to monochrome if needed. */
      hIconMono = ColorToMonoIcon(hIcon);

      if (hIconMono)
	  return(MAKELONG(hIconMono,(hIconMono==hIcon ? FALSE : TRUE)));
      else
          return(MAKELONG(hIconSample,FALSE));
    }
  return(NULL);
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  MS_FlushWigglies() -						    */
/*                                                                          */
/*--------------------------------------------------------------------------*/
void MS_FlushWigglies(void)
{
    MSG msg;

    /* HACK!
     *
     * Calling SetCursorPos() while initializing the cursor position appears
     * to be posting a bogus MouseMove message... don't really have the time
     * now to figure out why... so spit out all the mouse move messages
     * before entering the main move/size loop.  CraigC.
     */

    while (PeekMessage(&msg, NULL, WM_MOUSEMOVE, WM_MOUSEMOVE,
		       PM_REMOVE | PM_NOYIELD))
	;
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  MoveSize() -                                                            */
/*                                                                          */
/*--------------------------------------------------------------------------*/

void FAR PASCAL MoveSize(hwnd, cmdMove)

register HWND hwnd;
register WORD cmdMove;

{
  MSG   msg;
  int   x;
  int   y;
  RECT  rcClient;
  RECT  rcSys;
  LONG	dwDragIcon=0L;
  HWND	hwndTop;
#ifdef DBCS_IME
  BOOL  bOldImeState;
#endif

  static BYTE CODESEG rgcmdmpix[] = { 0, 1, 2, 0, 1, 2, 0, 1, 2, 1 };
  static BYTE CODESEG rgcmdmpiy[] = { 0, 0, 0, 3, 3, 3, 6, 6, 6, 3 };

  /* Get the client and window rects. */
  GetWindowRect(hwnd, &rcWindow);
  CopyRect(&rcSys, &rcWindow);
  InternalGetClientRect(hwnd, &rcClient);

  InternalGetClientRect(hwnd->hwndParent, &rcParent);
  ClipCursor(&rcParent);

  if (TestWF(hwnd, WFMINIMIZED))
    {
      /* No need to send WM_GETMINMAXINFO since we know the minimized size. */
      ptMinTrack = rgptMinMax[0];
      ptMaxTrack = rgptMinMax[0];
    }
  else
    {
      /* Get the Min and the Max tracking size.
       * rgpt[0] = Minimized size
       * rgpt[1] = Maximized size
       * rgpt[2] = Maximized position
       * rgpt[3] = Minimum tracking size
       * rgpt[4] = Maximum tracking size
       */
      InitSendValidateMinMaxInfo(hwnd);
      ptMinTrack = rgptMinMaxWnd[3];
      ptMaxTrack = rgptMinMaxWnd[4];
    }

  /* Set up the drag rectangle. */
  CopyRect(&rcDrag, &rcWindow);
  hwndTrack = hwnd;

  fInitSize = FALSE;  /* Assume a move. */
  fmsKbd = FALSE;     /* Assume Move/Size from mouse. */

  /* Get the mouse position for this move/size command. */
  switch (cmd = cmdMove)
    {
      case MVKEYMOVE:
          cmd = cmdMove = MVMOVE;
          /*** FALL THRU ***/

      case MVKEYSIZE:
	  msg.lParam = (LPARAM)GetMessagePos();
          SetCursor(hCursSizeAll);

          if (!TestWF(hwnd, WFMINIMIZED))
              fInitSize = TRUE;

          if (menuSelect == KEYBDHOLD)
            {
              fmsKbd = TRUE;
              ptRestore.x = LOWORD(msg.lParam);
              ptRestore.y = HIWORD(msg.lParam);

              /* Center cursor in caption area of window */
	      if (TestWF(hwnd,WFMINIMIZED))
		{
		  msg.lParam = MAKELPARAM(rcDrag.left + (rgptMinMax[0].x>>1),
					rcDrag.top + (rgptMinMax[0].y>>1));
		}
	      else if (cmd == MVMOVE)
		{
		  msg.lParam = MAKELPARAM((rcDrag.right + rcDrag.left) >> 1,
			    (rcDrag.top + (cyCaption >> 1) + (cyBorder * 3)));
		}
	      else
		{
		  msg.lParam = MAKELPARAM((rcDrag.right + rcDrag.left) >> 1,
					   (rcDrag.bottom + rcDrag.top) >> 1);
		}

	      SetCursorPos(LOWORD(msg.lParam), HIWORD(msg.lParam));
	      MS_FlushWigglies();
            }
          break;

      default:
	  msg.lParam = (LPARAM)GetMessagePos();
          break;
    }

  fSysMenu = FALSE;

  if (dwDragIcon = MS_DragIconic(hwnd))
    {
      hdragIcon = (HICON)LOWORD(dwDragIcon);

      /* Calculate the small box that determines if the user is actually
       * moving the window or just clicking on it.  If the cursor moves
       * outside of this rect, it means that we are moving (detected in
       * WM_MOUSEMOVE in TrackMove()).  Base the size of this rectangle off
       * the size of a double click rectangle.  Only makes sense since users
       * either double click icons or want to move them.  
       */
      fSysMenu = TRUE;
      SetRect(&rcSys, 
              LOWORD(msg.lParam) - (rgwSysMet[SM_CXDOUBLECLK] >> 1),
              HIWORD(msg.lParam) - (rgwSysMet[SM_CYDOUBLECLK] >> 1),
              LOWORD(msg.lParam) + (rgwSysMet[SM_CXDOUBLECLK] >> 1),
	      HIWORD(msg.lParam) + (rgwSysMet[SM_CYDOUBLECLK] >> 1));
    }
  else
      hdragIcon = NULL;    

  /* If we hit with the mouse, set up impx and impy so that we
   * can use the keyboard too.
   */
  impx = rgcmdmpix[cmdMove];
  impy = rgcmdmpiy[cmdMove];

  /* Setup dxMouse and dyMouse - If we're sizing with the keyboard these
   * guys are set to zero down in the keyboard code.
   */
  dxMouse = *((WORD FAR *)&rcWindow + rgimpiwx[cmdMove]) - LOWORD(msg.lParam);
  dyMouse = *((WORD FAR *)&rcWindow + rgimpiwy[cmdMove]) - HIWORD(msg.lParam);

  // make sure this window's top level window is fully painted, so that the update
  // regions lying around don't cause double invalidation later when we
  // do a LockWindowUpdate(NULL).
  //
  for (hwndTop=hwnd; hwndTop->hwndParent && hwndTop->hwndParent != hwndDesktop; hwndTop = hwndTop->hwndParent)
      ;
  UpdateWindow(hwndTop);

  /* Turn the drag rect on. 0 specifies start drag.
   */
  DrawDragRect(NULL, 0);

#ifdef DBCS_IME
  /* we disable IME,so that IME doesn't eat keyboard message
   * during Move command
   */
  bOldImeState = EnableIME( NULL, FALSE );
#endif

  if (!hdragIcon)
    {
      /* Lock Screen so nobody draws while we move/size, capture mouse */
      /* (this is done later for icons). */
      LockWindowUpdate(hwndDesktop);
#ifdef DISABLE
      LockMyTask(TRUE);
#endif
    }
  
  /* Send this message for winoldapp support */
  SendMessage(hwnd, WM_ENTERSIZEMOVE, 0, 0L);

  SetCapture(hwnd);

  /* Show the move cursor for non-mouse systems. */
  ShowCursor(TRUE);

  fTrack = TRUE;
  while (fTrack)
    {
      while (!
	 (PeekMessage(&msg, NULL, WM_MOUSEFIRST, WM_MOUSELAST, PM_REMOVE) ||
	  PeekMessage(&msg, NULL, WM_QUEUESYNC, WM_QUEUESYNC, PM_REMOVE)  ||
	  PeekMessage(&msg, NULL, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE)))
          WaitMessage();

      /* If we get a WM_QUEUESYNC, let the CBT hook know. */
      if (msg.message == WM_QUEUESYNC)
          CallHook(HCBT_QS, 0, 0L, WH_CBT);


      if (fInitSize)
          if (!TrackInitSize(hwnd, msg.message, msg.wParam, msg.lParam))
              break;

      /* Convert captured mouse into screen coordinates. */
      x = rcClient.left + LOWORD(msg.lParam) + dxMouse;
      y = rcClient.top + HIWORD(msg.lParam) + dyMouse;

      /* This is checked twice so the same message is processed both places. */
      if (!fInitSize)
          MS_TrackMove(hwnd, msg.message, msg.wParam, 
		       MAKELPARAM(x, y), (LPRECT)&rcSys);
    }


  if (HIWORD(dwDragIcon))
    {
      /* Destroy the icon since it came from out color to mono 
	 convert routine. */
      DestroyIcon((HICON)LOWORD(dwDragIcon));
    }
	  
  ShowCursor(FALSE);
#ifdef DISABLE
  LockMyTask(FALSE);
#endif
  
#ifdef DBCS_IME
  /* Restore IME status */
  EnableIME( NULL, bOldImeState );
#endif
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TrackInitSize() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL TrackInitSize(hwnd, message, wParam, lParam)

register HWND hwnd;
WORD	      message;
WPARAM	      wParam;
LPARAM	      lParam;

{
  register int ht;
  POINT	       pt;
  RECT	       rc;


  pt = MAKEPOINT(lParam);
  ClientToScreen(hwnd, (LPPOINT)&pt);
  ht = FindNCHit(hwnd, *((LONG FAR *)&pt));

  switch (message)
    {
      case WM_KEYDOWN:
	  if (cmd == MVMOVE)
	      SendMessage(hwnd, WM_SETCURSOR, (WPARAM)hwnd, MAKELPARAM(MVKEYSIZE, WM_MOUSEMOVE));
	  fInitSize = FALSE;
	  return(TRUE);

      case WM_LBUTTONDOWN:
	  if (!PtInRect((LPRECT)&rcDrag, pt))
	    {
	      /*** FALL THRU ***/

      case WM_LBUTTONUP:
	      /* Cancel everything. */
	      DrawDragRect(NULL, 2);
	      fInitSize = FALSE;
	      ClipCursor((LPRECT)NULL);
	      LockWindowUpdate(NULL);
	      ReleaseCapture();
	      fTrack = FALSE;
	      return(FALSE);
	    }
	  else
	      /* Now start hit testing for a border. */
	      goto CheckFrame;

      case WM_MOUSEMOVE:
	  /* The mouse is down, hit test for a border on mouse moves. */
	  if ((WORD)wParam == MK_LBUTTON)
	    {
CheckFrame:
	      switch (cmd)
		{
		  case MVMOVE:
		      /* If we are on the caption bar, exit. */
		      if (ht == HTCAPTION)
			{
			  /* Change the mouse cursor. */
			  SendMessage(hwnd, WM_SETCURSOR, (WPARAM)(WORD)hwnd,
					    MAKELPARAM(MVKEYSIZE, WM_MOUSEMOVE));
			  dxMouse = rcWindow.left - pt.x;
			  dyMouse = rcWindow.top - pt.y;
			  fInitSize = FALSE;
			  return(TRUE);
			}
		      break;

		  case MVKEYSIZE:
		      /* If we are on a frame control, change the cursor and exit. */
		      if (ht >= HTSIZEFIRST && ht <= HTSIZELAST)
			{
			  /* Change the mouse cursor */
			  SendMessage(hwnd, WM_SETCURSOR, (WPARAM)(WORD)hwnd, MAKELPARAM(ht, WM_MOUSEMOVE));
			  fInitSize = FALSE;

			  /* Set the proper cmd for SizeRect(). */
			  /* HACK! Depends on order of HTSIZE* defines! */
			  impx = rgimpx[ht - HTSIZEFIRST];
			  impy = rgimpy[ht - HTSIZEFIRST];
			  cmd = impx + impy;

			  dxMouse = *((WORD FAR *)&rcWindow + rgimpiwx[cmd]) - pt.x;
			  dyMouse = *((WORD FAR *)&rcWindow + rgimpiwy[cmd]) - pt.y;

			  return(TRUE);
			}
		}
	    }
	  else
	    {
	      /* If button not down, and we are moving the window, change the
	       * cursor shape depending upon where the mouse is pointing.
	       * This allows the cursor to change to the arrows when over the
	       * window frame.  
	       */
	      GetWindowRect(hwnd, &rc);
	      if (PtInRect(&rc, pt))
		{
		  if ((ht >= HTSIZEFIRST) && (ht <= HTSIZELAST))
		    {
		      SendMessage(hwnd, WM_SETCURSOR, (WPARAM)(WORD)hwnd, MAKELPARAM(ht, WM_MOUSEMOVE));
		      break;
		    }
		}

	      SetCursor(hCursSizeAll);
	    }
	  break;
    }

  return(TRUE);
}
