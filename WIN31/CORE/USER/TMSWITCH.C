/****************************************************************************/
/*									    */
/*  TMSWITCH.C -							    */
/*									    */
/*	Task Switching Routines 					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"

#define ALT_F6      2
#define ALT_ESCAPE  1

BOOL FAR PaintIconTitle(HWND,HDC,BOOL,BOOL,BOOL);
HWND GetNextQueueWindow2(HWND hwnd, BOOL fPrev, BOOL fNoTopmost);

/*--------------------------------------------------------------------------*/
/*									    */
/*  DSW_GetTopLevelCreatorWindow() -					    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND _fastcall DSW_GetTopLevelCreatorWindow(HWND hwnd)

{
  while (hwnd->hwndOwner)
      hwnd = hwnd->hwndOwner;

  return(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  NW_DrawSwitchWindow() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This function draws the Switching feedback window. Parameter "fShow" is
 *  TRUE to show the window and FALSE to hide the window.
 */

void NW_TandyDrawSwitchWindow(HWND hwnd,
 				          BOOL fShow,
				          BOOL fEscape,
				          BOOL fShift)
{
  HDC	  hdc;
  HDC	  hdcSwitch;
  HRGN	  hrgn1;
  HRGN	  hrgn2;
  RECT	  rcRgn;
  HWND	  hwndTop;
  HWND	  hwndTopActive;
  register PEMWP pemwp;
  BOOL	  fMany;
  BOOL	  fManyActive;
  register HWND hwndLast;
  HWND	  hwndSave = 0;
  HWND	  hwndT;
  HBRUSH  hbrSwitch;
  CHECKPOINT * pcp;
  HWND	  hwndShow;

  hwndTop = DSW_GetTopLevelCreatorWindow(hwnd);
  fMany = hwnd != hwndTop;

  if (fEscape)
    {
      pemwp = BeginDeferWindowPos(4);

      pemwp = DeferWindowPos(pemwp, hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);

      if (!fShift && fEscape == ALT_ESCAPE)
	{
	  hwndTopActive = (HWND)DSW_GetTopLevelCreatorWindow(hwndActive);
	  fManyActive = (hwndTopActive != hwndActive);

          if (TestWF(hwndTopActive, WEFTOPMOST))
              hwndLast = GetLastTopMostWindow();
          else
   	      hwndLast = GetWindow(hwndActive, GW_HWNDLAST);

          if (hwndLast != hwnd)
            {
              if (hwndTopActive == hwndLast)
                  hwndLast = GetWindow(hwndLast, GW_HWNDPREV);

              pemwp = DeferWindowPos(pemwp, hwndActive, hwndLast, 0, 0, 0, 0,
                      SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOMOVE);
            }
	}
      EndDeferWindowPos(pemwp);
      return;
    }

  if (fShow)
    {
      UpdateWindow(hwndDesktop);

      /* Hide the switch windows. */
      SetWindowPos(hwndSwitch, NULL, 0, 0, 0, 0,
  	           SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | 
                   SWP_NOZORDER | SWP_HIDEWINDOW);

      /* if this is the first time through, the 'selected' window is the
       * active window
       */
      if (hwndKbd == NULL)
	{
	  hwndKbd = hwndActive;
	}

      /* Draw the currently active window's title bar/icon title as inactive.
       */
      if (TestWF(hwndKbd,WFMINIMIZED))
	{
	  pcp = (CHECKPOINT *)InternalGetProp(hwndKbd,PROP_CHECKPOINT,INTERNAL_PROP);
	  if (pcp && pcp->hwndTitle)
	    {
	      hdc = GetWindowDC(pcp->hwndTitle);
	      PaintIconTitle(pcp->hwndTitle,hdc,FALSE,TRUE,TRUE);
	      InternalReleaseDC(hdc);
	    }
	}
      else
	{
	  hdc = GetWindowDC(hwndKbd);
	  DrawCaption(hwndKbd,hdc,NC_DRAWBOTH,FALSE);
	  InternalReleaseDC(hdc);
	}

      /* by default, the switch window will show the window itself
       */
      hwndShow = hwnd;

      if (TestWF(hwnd,WFMINIMIZED))
	{
	  /* iconic window, show the icon title in the switch window
	   */
	  pcp = (CHECKPOINT*)InternalGetProp(hwnd,PROP_CHECKPOINT,INTERNAL_PROP);
	  if (pcp && pcp->hwndTitle)
	      hwndShow = pcp->hwndTitle;
	}

      /* find the extents of the switch window
       */
      hdc = GetWindowDC(hwndShow);

      IntersectRect(&rcRgn, &hwndShow->rcWindow, &rcScreen);

      hrgn2 = CreateRectRgnIndirect(&rcRgn);
      hrgn1 = CreateRectRgn(0, 0, 0, 0);

      if (hrgn1 != NULL &&  hrgn2 != NULL)
	{
	  SubtractRgn(hrgn1, hrgn2, InquireVisRgn(hdc));
	}
      InternalReleaseDC(hdc);

      /* find the dimensions of the switch window
       */
      GetRgnBox(hrgn1, &rcRgn);

      /* move the switch window there
       */

      if (!TestWF(hwndSwitch, WEFTOPMOST))
          SetWindowPos(hwndSwitch, HWND_TOPMOST,
                       0,
                       0,
                       0,
                       0,
		       SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOMOVE | SWP_NOREDRAW);

       SetWindowPos(hwndSwitch, (HWND)NULL,
   	            rcRgn.left,
		    rcRgn.top,
		    rcRgn.right - rcRgn.left,
		    rcRgn.bottom - rcRgn.top,
		    SWP_NOACTIVATE | SWP_NOREDRAW);


      /* make the switch window visible
       */
      ShowWindow(hwndSwitch, SW_SHOWNOACTIVATE);
      UpdateWindow(hwndSwitch);

      hdcSwitch = GetDC(hwndSwitch);

      if (hwnd == hwndShow)
	{
	  SaveVisRgn(hdcSwitch);

	  if (hrgn1)
	    {
	      SelectVisRgn(hdcSwitch, hrgn1);
	    }

	  /* fill in the obscured area so the window looks like its on top but
	   * not painted...
	   */
	  hbrSwitch = GetBackBrush(hwnd);

	  FillWindow(hwndSwitch, hwndSwitch, hdcSwitch, hbrSwitch);

	  RestoreVisRgn(hdcSwitch);
	}

      SaveVisRgn(hdcSwitch);

      if (hrgn2)
	{
	  SelectVisRgn(hdcSwitch,hrgn2);
	}

      SetDCOrg(hdcSwitch, hwndShow->rcWindow.left, hwndShow->rcWindow.top);

      /* now we're gonna do the nonclient frame of the window
       */
      if (hwndShow != hwnd)
	{
	  /* now paint the title window
	   */
	  PaintIconTitle(hwndShow,hdcSwitch,TRUE,TRUE,TRUE);
	}
      else
	{
	  /* everything's sort of normal...
	   */
	  DrawCaption(hwnd, hdcSwitch, NC_DRAWBOTH, TRUE);
	}

      RestoreVisRgn(hdcSwitch);

      SetDCOrg(hdcSwitch, hwndSwitch->rcClient.left, hwndSwitch->rcClient.top);

      if (hrgn2)
	  DeleteObject(hrgn2);

      if (hrgn1)
	  DeleteObject(hrgn1);

      hwndKbd = hwnd;
      InternalReleaseDC(hdcSwitch);
    }
  else
    {
      /* Hide the switch window 
       */

#ifdef DISABLE
      /* invalidate the bits, so that we do not have too many redraws 
       */
      SpbCheckRect(hwndSwitch->hwndNext, &hwndSwitch->rcWindow, DCX_WINDOW);
#endif

      if (fMany)
	  hwndT = hwnd;
      else
	  hwndT = hwndTop;

      SetWF(hwndT, WFFRAMEON);
      SetWF(hwndT, WFNONCPAINT);
      SetWF(hwndT, WFMENUDRAW);       /* Force drawing of the menu. */

      /* Only disable the frame redraw of the old active window if the
       * new "to be active" window is not the old active window and the
       * new one is not the creator of the old one (old one still on top
       * of new one).
       */
      if ((hwnd != hwndActive) && (hwnd != (HWND)DSW_GetTopLevelCreatorWindow(hwndActive)))
	{
#if 0
          if (TestWF(hwnd,WEFTOPMOST) == TestWF(hwndActive,WEFTOPMOST))
              /* A topmost window needs to have its frame repainted since it
	       * may be above the window being activated which isn't
	       * topmost...
	       */
  	      SetWF(hwndActive, WFNONCPAINT);
#endif

	  SetWF(hwndActive, WFMENUDRAW);       /* Force drawing of the menu. */
	  hwndSave = hwndActive;
	}

      pemwp = BeginDeferWindowPos(4);

      pemwp = DeferWindowPos(pemwp, hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);

      pemwp = DeferWindowPos(pemwp, hwndSwitch, NULL, 0, 0, 0, 0,
                             SWP_NOACTIVATE | SWP_HIDEWINDOW | SWP_NOZORDER |
                             SWP_NOSIZE | SWP_NOMOVE);

      EndDeferWindowPos(pemwp);

      ClrWF(hwndT, WFNONCPAINT);
      ClrWF(hwndT, WFMENUDRAW);

      if (hwndSave)
	{
	  ClrWF(hwndSave, WFNONCPAINT);
	  ClrWF(hwndActive, WFMENUDRAW);
	}

      hwndKbd = NULL;
    }
}

#define DGF_NODRAW 0x0001

void NW_DrawGreyFrame(HDC  hdc, LPRECT lprc,
                                  int  cxHilight, int cyHilight,
                                  int  thickness,
                                  WORD flags)
{
  RECT rcTemp,rc;

  if (flags & DGF_NODRAW)
      goto CalcInside;

  rc = *lprc;

  /* Draw a frame around the status bar. */
  DrawFrame(hdc, &rc, 1, (COLOR_WINDOWFRAME << 3));
  InflateRect(&rc, -cxBorder, -cyBorder);

  /* Fill the inside */
  FillRect(hdc, &rc, sysClrObjects.hbrBtnFace);


  /* Draw the hilight across top */
  rcTemp = rc;
  rcTemp.top = rcTemp.top+cyHilight;
  rcTemp.bottom = rcTemp.top + cyBorder*thickness;
  rcTemp.left = rcTemp.left + cxHilight;
  rcTemp.right = rcTemp.right - cxHilight;
  FillRect(hdc, &rcTemp, sysClrObjects.hbrBtnShadow);
  
  /* Draw the hilight on left */
  rcTemp.top = rc.top+cyHilight;
  rcTemp.left = rc.left + cxHilight;
  rcTemp.right = rcTemp.left + thickness*cxBorder;
  rcTemp.bottom = rc.bottom - cyHilight;
  FillRect(hdc, &rcTemp, sysClrObjects.hbrBtnShadow);

  /* Draw the hilight across bottom */
  rcTemp = rc;
  rcTemp.bottom = rcTemp.bottom - cyHilight;
  rcTemp.top    = rcTemp.bottom - thickness*cyBorder;
  rcTemp.left = rcTemp.left + cxHilight;
  rcTemp.right = rcTemp.right - cxHilight;
//  if (sysColors.clrWindow == sysColors.clrBtnFace)
//      FillRect(hdc, &rcTemp, sysClrObjects.hbrBtnShadow);
//  else
//      FillRect(hdc, &rcTemp, sysClrObjects.hbrWindow);
  FillRect(hdc, &rcTemp, sysClrObjects.hbrBtnHilite);


  /* Draw the hilight on right */
  rcTemp = rc;
  rcTemp.right = rcTemp.right - cxHilight;
  rcTemp.left  = rcTemp.right - thickness*cxBorder;
  rcTemp.top = rc.top+cyHilight;
  rcTemp.bottom = rc.bottom - cyHilight;
//  if (sysColors.clrWindow == sysColors.clrBtnFace)
//      FillRect(hdc, &rcTemp, sysClrObjects.hbrBtnShadow);
//  else
//      FillRect(hdc, &rcTemp, sysClrObjects.hbrWindow);
  FillRect(hdc, &rcTemp, sysClrObjects.hbrBtnHilite);

CalcInside:
  /* Return the interior of the box since everyone will need this.
   */
  InflateRect(lprc, -(cxBorder+2*cxHilight+2*thickness*cxBorder),
                    -(cyBorder+2*cyHilight+2*thickness*cyBorder));
}


void NW_DrawSwitchWindow(HWND hwnd,
				     BOOL fShow,
				     BOOL fEscape,
				     BOOL fShift)
{
  HDC	  hdcSwitch;
  RECT	  rcRgn;
  HWND	  hwndTop;
  HWND	  hwndTopActive;
  register PEMWP pemwp;
  BOOL	  fMany;
  register HWND hwndLast;
  HWND	  hwndSave = 0;
  HWND	  hwndT;
  CHECKPOINT * pcp;
  HWND	  hwndShow;
  HICON   hIcon;
  BOOL    fQuickSwitch = fFastAltTab && !fEscape;
  int     cxSwitch;
  int     cySwitch;
  int     cxIconSlt;
  int     cyIconSlt;
  BOOL    fFirstTime = FALSE;

  if (!fFastAltTab || !fQuickSwitch)
    {
      NW_TandyDrawSwitchWindow(hwnd, fShow, fEscape, fShift);
      return;
    }

  hwndTop = (HWND)DSW_GetTopLevelCreatorWindow(hwnd);
  fMany = hwnd != hwndTop;

  if (fEscape)
    {
      pemwp = BeginDeferWindowPos(4);

      pemwp = DeferWindowPos(pemwp, hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);

      if (!fShift && fEscape == ALT_ESCAPE)
	{
          if (TestWF(hwndTopActive, WEFTOPMOST))
              hwndLast = GetLastTopMostWindow();
          else
   	      hwndLast = GetWindow(hwndActive, GW_HWNDLAST);

          if (hwndLast != hwnd)
            {
              if (hwndTopActive == hwndLast)
                  hwndLast = GetWindow(hwndLast, GW_HWNDPREV);

              pemwp = DeferWindowPos(pemwp, hwndActive, hwndLast, 0, 0, 0, 0,
                      SWP_NOREPOSITION | SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOMOVE);
            }
	}
      EndDeferWindowPos(pemwp);
      return;
    }

  if (fShow)
    {
      UpdateWindow(hwndDesktop);

      /* if this is the first time through, the 'selected' window is the
       * active window
       */
      if (hwndKbd == NULL)
	{
	  hwndKbd = hwndActive;
          fFirstTime = TRUE;
	}

      /* by default, the switch window will show the window itself
       */
      hwndShow = hwnd;

      if (TestWF(hwnd,WFMINIMIZED))
	{
	  /* iconic window, show the icon title in the switch window
	   */
	  pcp = (CHECKPOINT*)InternalGetProp(hwnd,PROP_CHECKPOINT,INTERNAL_PROP);
	  if (pcp && pcp->hwndTitle)
	      hwndShow = pcp->hwndTitle;
	}


      /* find the dimensions of the switch window
       */
      /* Width is 50 ave char widths. */
      cxSwitch = cxSysFontChar*50;
      /* Max of height is 5 lines or height of icon plus shadow height 
       */
      cySwitch = max(cySysFontChar*5, rgwSysMet[SM_CYICON]+cyBorder*8);

      rcRgn.left = (cxScreen-cxSwitch)/2;
      rcRgn.top  = (cyScreen-cySwitch)/2;
      rcRgn.bottom = rcRgn.top+cySwitch;
      rcRgn.right = rcRgn.left+cxSwitch;


      /* move the switch window there
       */
      if (!TestWF(hwndSwitch, WFVISIBLE))
          SetWindowPos(hwndSwitch, HWND_TOPMOST,
		       rcRgn.left,
		       rcRgn.top,
		       rcRgn.right - rcRgn.left,
		       rcRgn.bottom - rcRgn.top,
		       SWP_NOACTIVATE);

      if (fQuickSwitch && !(GetAsyncKeyState(VK_MENU) & 0x8000))
        { 
          /* Alt key when back up. so don't bother showing the switch window.
	   * Nice for slow machines
	   */
          goto FinishShowNoRelease;
        }

      /* make the switch window visible
       */
      if (!TestWF(hwndSwitch, WFVISIBLE))
          ShowWindow(hwndSwitch, SW_SHOWNOACTIVATE);
      UpdateWindow(hwndSwitch);

      hdcSwitch = GetDC(hwndSwitch);


      if (fQuickSwitch && !(GetAsyncKeyState(VK_MENU) & 0x8000))
        { 
          /* Alt key when back up. so don't bother showing the switch window.
	   * Nice for slow machines
	   */
          goto FinishShow;
        }


      if (fQuickSwitch)
        {
          int cch;
          int cx;
          int cy;
          char rgch[50];
          DWORD clrOldText, clrOldBk;
	  /* fill in the obscured area so the window looks like its on top
	   * but not painted...
	   */
	
          cch = TextCopy(hwndTop->hName,rgch,sizeof(rgch) - 1);

          cx = (int)(LOWORD(GetTextExtent(hdcSwitch, (LPSTR)rgch, cch)));

        
	  clrOldText = SetTextColor(hdcSwitch, sysColors.clrBtnText);
	  clrOldBk   = SetBkColor(hdcSwitch,   sysColors.clrBtnFace);
	  OffsetRect(&rcRgn, -rcRgn.left, -rcRgn.top);
       
          NW_DrawGreyFrame(hdcSwitch, &rcRgn, cxBorder*3, cyBorder*3, 1, 
                           (fFirstTime ? 0 : DGF_NODRAW));

          cxIconSlt = max((rcRgn.right-rcRgn.left)/4, 
                          rgwSysMet[SM_CXICON]+cxBorder*2);
          cyIconSlt = rcRgn.bottom-rcRgn.top;


          cx = ((rcRgn.right-rcRgn.left)-cx)/2;

	  ExtTextOut(hdcSwitch, 
                     max(rcRgn.left+cx,rcRgn.left+cxIconSlt), 
                     (cySwitch-cySysFontChar)/2,
		     ETO_CLIPPED | ETO_OPAQUE,
		     &rcRgn, (LPSTR)rgch, cch, (LPINT)NULL);

	  hIcon = (HICON)(PCLS)(hwndTop->pcls)->hIcon;
	  if (!hIcon)
	      hIcon = (HICON)(DWORD)SendMessage(hwndTop, WM_QUERYDRAGICON, 0, 0L);

	  if (!hIcon)
	      hIcon = hIconWindows;

	  /* Center icon in box */
	  cx = (cxIconSlt-rgwSysMet[SM_CXICON])/2;
	  cy = (cyIconSlt-rgwSysMet[SM_CYICON])/2;
	  DrawIcon(hdcSwitch, rcRgn.left+cx, rcRgn.top+cy, hIcon);


	  SetBkColor(hdcSwitch, clrOldBk);
	  SetTextColor(hdcSwitch, clrOldText);

          goto FinishShow;
        }



FinishShow:
      InternalReleaseDC(hdcSwitch);
FinishShowNoRelease:
      hwndKbd = hwnd;
    }
  else /* if (fShow) */
    {
      if (fMany)
	  hwndT = hwnd;
      else
	  hwndT = hwndTop;

      if (!fQuickSwitch)
        {
          SetWF(hwndT, WFFRAMEON);
          SetWF(hwndT, WFNONCPAINT);
          SetWF(hwndT, WFMENUDRAW);       /* Force drawing of the menu. */
        }


      /* Only disable the frame redraw of the old active window if the
       * new "to be active" window is not the old active window and the
       * new one is not the creator of the old one (old one still on top
       * of new one).
       */
      if ((hwnd != hwndActive) && (hwnd != (HWND)DSW_GetTopLevelCreatorWindow(hwndActive)))
	{
	  SetWF(hwndActive, WFMENUDRAW);       /* Force drawing of the menu. */
	  hwndSave = hwndActive;
	}

      pemwp = BeginDeferWindowPos(4);

      pemwp = DeferWindowPos(pemwp, hwndSwitch, NULL, 0, 0, 0, 0, SWP_HIDEWINDOW | SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOSIZE | SWP_NOMOVE);

      pemwp = DeferWindowPos(pemwp, hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);

      EndDeferWindowPos(pemwp);

      if (!pemwp)
        {
          /* If due to low memory the SWP failed, just hide the switch window
	   * and chirp.
	   */
          MessageBeep(0xFFFF);
          ShowWindow(hwndSwitch, SW_HIDE);
        }

      if (!fQuickSwitch)
        {
          ClrWF(hwndT, WFNONCPAINT);
          ClrWF(hwndT, WFMENUDRAW);

          if (hwndSave)
	    {
	      ClrWF(hwndSave, WFNONCPAINT);
	      ClrWF(hwndActive, WFMENUDRAW);
            }
	}

      hwndKbd = NULL;
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  NextWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR NextWindow(WORD flags)

{
  MSG		msg;
  register HWND hwndSel;
  register HWND hwndNewSel;
  BOOL          fType = 0;
  HANDLE	hq;
  BOOL		fDrawIcon;
  WORD		vk;
  /* Save this in a local so we can see if a window was activated since
   * entering this loop.
   */
  int           iLocalActivatedWindow = iActivatedWindow;

  if (WinFlags & WF_WIN386)
      DisableVKD(1);


  Capture(hwndActive, SCREEN_CAPTURE);

  hwndAltTab = hwndSel = hwndActive;
  hq = hwndSel->hq;

  vk = (WORD)flags;
  msg.wParam = (WPARAM)flags;
  goto StartTab;

  while (TRUE)
    {
      /* Wait for a message without getting it out of the queue. */
      while (!PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE | PM_NOYIELD))
	     WaitMessage();

      if (iActivatedWindow != iLocalActivatedWindow)
          goto Abort;

      if (CallMsgFilter(&msg, MSGF_NEXTWINDOW))
	  continue;

      /* If we are doing Alt+Tab and some other key comes in (other than
       * tab, escape or shift), then bomb out of this loop and leave that
       * key in the queue.
       */
      if ((msg.message == WM_SYSKEYDOWN) && fInAltTab)
	{
	  vk = (WORD)msg.wParam;

	  if ((vk != VK_TAB) && (vk != VK_ESCAPE)
		  && (vk != VK_SHIFT))
	    {
Abort:
              hwndSel = hwndActive;
	      NW_DrawSwitchWindow(hwndSel, TRUE, FALSE, FALSE);
              fType = 0;
	      goto Exit;
	    }
	}

      switch (msg.message)
	{
	  /* If mouse message, cancel and get out of loop. */
	  case WM_LBUTTONDOWN:
	  case WM_LBUTTONUP:
	  case WM_RBUTTONDOWN:
	  case WM_RBUTTONUP:
	  case WM_MBUTTONDOWN:
	  case WM_MBUTTONUP:
              fType = 0;
	      goto Exit;

	  /* Swallow keystrokes. */
	  case WM_KEYUP:
	  case WM_KEYDOWN:
	  case WM_SYSCHAR:
	  case WM_SYSKEYUP:
	  case WM_MOUSEMOVE:
	      GetMessage(&msg, NULL, 0, 0);
	      if (msg.message == WM_KEYUP || msg.message == WM_SYSKEYUP)
		{
		  vk = (WORD)msg.wParam;

		  /* If alt-tab up, then exit. */
		  if (vk == VK_MENU)
		    {
		      /* if doing Alt+Esc, wait for up of ESC to get out */
		      if (!fInAltTab)
			  break;
                      fType = 0;
		      goto Exit;
		    }
		  else if (vk == VK_ESCAPE || vk == VK_F6)
		    {
		      /* Get out on up transition of ESC or F6 keys. */
		      if (fInAltTab)
			{
			  hwndSel = hwndActive;
			  NW_DrawSwitchWindow(hwndSel, TRUE, FALSE, FALSE);
                          fType = 0;
			}
		      else
			{
			  if (vk ==  VK_ESCAPE)
			      fType = ALT_ESCAPE;
			  else
			      fType = ALT_F6;
			}

		      goto Exit;
		    }
		}
	      break;

	  case WM_SYSKEYDOWN:
	      vk = (WORD)msg.wParam;

	      switch (vk)
		{
		  case VK_SHIFT:
		  case VK_TAB:
		  case VK_ESCAPE:
		  case VK_F6:
		      GetMessage(&msg, NULL, 0, 0);
		      if (!(vk == VK_TAB))
			  break;
StartTab:
		      if (vk == VK_ESCAPE)
			{
                          hwndNewSel = GetNextQueueWindow2(hwndSel,
                                  GetKeyState(VK_SHIFT) < 0, TRUE);

                          if (hwndNewSel == NULL)
                              break;
                          fType = ALT_ESCAPE;
			  hwndSel = hwndNewSel;

			  /* Wait until ESC goes up to activate new window. */
			  break;
			}

skip1:
		      if (vk == VK_F6)
			{
			  /* Try the same task active wins. */
			  hwndNewSel = (HWND)NextTopWindow(hwndSel, NULL,
                                  GetKeyState(VK_SHIFT) < 0, FALSE);

			  /* If hwndNewSel is NULL, hwndSel is the only candidate. */
			  if (hwndNewSel == NULL)
			     break;

			  hwndSel = hwndNewSel;
			  if (hwndSel->hq != hq)
			      goto skip1;

			  /* Wait until F6 goes up to activate new window. */
			  break;
			}

		      /* Here for the Alt+Tab case */
		      if (!fInAltTab)
			  fInAltTab = TRUE;

                      hwndNewSel = GetNextQueueWindow2(hwndSel,
                              GetKeyState(VK_SHIFT) < 0, FALSE);

                      if (hwndNewSel == NULL)
			  break;

		      if (hwndNewSel != hwndSel)
			{
			  NW_DrawSwitchWindow(hwndNewSel, TRUE, FALSE, FALSE);
			  hwndAltTab = hwndSel = hwndNewSel;
			}
		      break;

		  default:
		      fInAltTab = FALSE;
		      goto Exit;
		}
	      break;

	  default:
	      GetMessage(&msg, NULL, 0, 0);
	      TranslateMessage(&msg);
	      DispatchMessage(&msg);
	      break;
	}
    }

Exit:
  ReleaseCapture();

  if (WinFlags & WF_WIN386)
      DisableVKD(0);

  fDrawIcon = fInAltTab;
  fInAltTab = FALSE;

  NW_DrawSwitchWindow(hwndSel, FALSE, fType, (GetKeyState(VK_SHIFT) < 0));

  if (hwndActive == hwndSel)
    {
      if (IsWinoldapTask(GetCurrentTask()))
	  PostMessage(hwndSel, WM_ALTTABACTIVE, 0, 0L);
    }

  if (TestWF(hwndActive, WFMINIMIZED))
    {
      if (fType == 0  && fDrawIcon)
	  PostMessage(hwndActive, WM_SYSCOMMAND, (WPARAM)SC_RESTORE, 0L);
      else
          RedrawIconTitle(hwndActive);
    }

  hwndAltTab = NULL;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetNextQueueWindow() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This routine is used to implement the Alt+Esc feature.  This feature lets
 * the user switch between windows for different applications (a.k.a. "Tasks")
 * currently running.  We keep track of the most recently active window in
 * each task.  This routine starts with the window passed and searches for the
 * next window, in the "top-level" window list, that is from a different task
 * than the one passed.  We then return the most recenly active window from
 * that task (or the window we found if the most recently active has been
 * destroyed or is currently disabled or hidden).  This routine returns NULL
 * if no other enabled, visible window for another task can be found.  
 */

HWND API IGetNextQueueWindow(HWND hwnd, BOOL fPrev)
{
    return GetNextQueueWindow2(hwnd, fPrev, FALSE);
}

HWND GetNextQueueWindow2(register HWND hwnd, BOOL fPrev, BOOL fAltEsc)
{
  register HWND hwndNext;
  HWND		hwndOwner = NULL;

  hwnd = hwndNext = GetTopLevelWindow(hwnd);

//  if (hwndOwner = hwnd->hwndOwner)
//      while (hwndOwner->hwndOwner)
//          hwndOwner = hwndOwner->hwndOwner;

  while (TRUE)
    {
      hwndNext = GetWindow(hwndNext, fPrev ? GW_HWNDPREV : GW_HWNDNEXT);
      if (hwndNext == NULL)
	{
	  hwndNext = fPrev ? GetWindow(hwndDesktop->hwndChild,GW_HWNDLAST)
			  : hwndDesktop->hwndChild;
	}

      /* If we have gone all the way around with no success, return NULL. */
      if (hwndNext == hwnd)
	  return(NULL);

      /* Ignore :
       * - the switch window
       * - hidden windows
       * - disabled windows
       * - topmost windows (if alt-esc enumeration)
       * - kanji conversion windows
       */

      // If we're doing Alt-Esc processing, we have to skip topmost windows.
      //
      // Because topmost windows don't really go to the back when we
      // send them there, alt-esc would never enumerate non-topmost windows.
      // So, although we're allowed to start enumeration at a topmost window,
      // we only allow enumeration of non-topmost windows, so the user can
      // enumerate his presumably more important applications.
      //
      if ((hwndNext != hwndSwitch)
	     && (TestWF(hwndNext, WFVISIBLE))
             && (!fAltEsc || !TestWF(hwndNext, WEFTOPMOST))
#ifdef DBCS
             // Ignore KANJI conversion windows.
             //
             && !TestCF(hwndNext, CFKANJIWINDOW)
#endif
             && (!TestWF(hwndNext->hwndLastActive, WFDISABLE)))
	{
          /* If this window is owned, don't return it unless it is the most
           * recently active window in its owner/ownee group.
           */
          if (hwndOwner = hwndNext->hwndOwner)
            {
              while (hwndOwner->hwndOwner)
                  hwndOwner = hwndOwner->hwndOwner;
              if (hwndNext != hwndOwner->hwndLastActive)
                  continue;
            }
          /* If this is not an owned window, don't return it unless it is
           * the most recently active window in its owner/ownee group.
           */
          else if (hwndNext->hwndLastActive != hwndNext)
              continue;

          return(hwndNext);
	}
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SwitchToThisWindow() -                                                  */
/*									    */
/*--------------------------------------------------------------------------*/

/*
 * This function was added specifically for Win386.  It is called to tell
 * USER that a particular window has been switched to via Alt+Tab or
 * Alt+Esc in the Win386 environment.  They call this function to maintain
 * Z-ordering and consistent operation of these two functions.  This function
 * must be exported, but need not be documented.
 *
 * The parameter fAltTab is TRUE if this window is to be switched to via an
 * Alt+Tab key sequence otherwise it must be FALSE.
 */

VOID API SwitchToThisWindow(register HWND hwnd, BOOL fAltTab)
{
    HDWP hdwp;
    BOOL fPush;

    /* if ALT-ESC, and the window brought forward is the next one in the
     * list, we must be rotating the zorder forward, so push the current
     * window to the back
     */
    fPush = !fAltTab && GetNextQueueWindow2(hwndActive, FALSE, !fAltTab);

    hdwp = BeginDeferWindowPos(4);

    hdwp = DeferWindowPos(hdwp, hwnd, HWND_TOP, 0, 0, 0,0,
              SWP_NOSIZE | SWP_NOMOVE);

    if (fPush && !TestWF(hwndActive, WEFTOPMOST))
      {
        hdwp = DeferWindowPos(hdwp, hwndActive, HWND_BOTTOM, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
      }

    EndDeferWindowPos(hdwp);

    if (fAltTab && TestWF(hwnd, WFMINIMIZED))
	SendMessage(hwnd, WM_SYSCOMMAND, (WPARAM)SC_RESTORE, 0L);
}
