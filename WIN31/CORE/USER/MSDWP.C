/****************************************************************************/
/*									    */
/*  MSDWP.C -                                                               */
/*									    */
/*	DefWindowProc()							    */
/*									    */
/****************************************************************************/
#define MSDWP
#define NOSCROLL
#define NOWINOFFSETS
#define NOGDICAPMASKS
#define NOHELP
#define NOWINSTYLES
#define NORASTEROPS
#define NOOPENFILE
#define NOMETAFILE
#define NOCOMM
#define NOCLIPBOARD
#define NOSOUND
#define NOLANGUAGE
#define NOPROFILER
#define NOKEYSTATES
#define NOKEYBOARDINFO
#define NOSCALABLEFONT
#include "user.h"
#include "winmgr.h"
#include "menu.h"

#define SYS_ALTERNATE      0x2000
#define SYS_PREVKEYSTATE   0x4000

#define DO_DROPFILE 0x454C4946L;

BOOL fF10Status = FALSE;
extern PPOPUPMENU pGlobalPopupMenu;

#ifdef DEBUG
BOOL fInvalAfterRedraw = FALSE;
#endif

/* Extern proc for handling owner draw listboxes. */
void FAR PASCAL LBDefaultListboxDrawItem(LPDRAWITEMSTRUCT);
void FAR PASCAL PaintDesktop(HDC);

WORD FAR PASCAL DWP_GetHotKey(HWND);
WORD FAR PASCAL SetHotKey(HWND, WORD);

/*--------------------------------------------------------------------------*/
/*									    */
/*  DWP_SetRedraw() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR _fastcall DWP_SetRedraw(HWND hwnd, BOOL fRedraw)
{
    if (fRedraw)
    {
	if (!TestWF(hwnd, WFVISIBLE))
	{
	    SetWF(hwnd, WFVISIBLE);

	    // We made this window visible - if it is behind any SPBs,
	    // then we need to go invalidate them.
	    //
	    // We do this AFTER we make the window visible, so that
	    // SpbCheckHwnd won't ignore it.
	    //
	    if (AnySpbs())
		SpbCheckHwnd(hwnd);

	    // Now we need to invalidate/recalculate any affected cache entries
            // This call must be AFTER the window state change.
	    //
	    InvalidateDCCache(hwnd, IDC_DEFAULT);

            // Because 3.1 sometimes doesn't draw window frames when 3.1 did,
            // we need to ensure that the frame gets drawn if the window is
            // later invalidated after a WM_SETREDRAW(TRUE)
            //
            SetWF(hwnd, WFSENDNCPAINT);

#ifdef DEBUG
            if (fInvalAfterRedraw)
                IRedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
#endif
        }
    }
    else
    {
	if (TestWF(hwnd, WFVISIBLE))
	{
	    // Invalidate any SPBs.
	    //
	    // We do this BEFORE we make the window invisible, so
	    // SpbCheckHwnd() won't ignore it.
	    //
	    if (AnySpbs())
		SpbCheckHwnd(hwnd);

            if (!TestWF(hwnd, WFWIN31COMPAT))
            {
                ClrWF(hwnd, WFVISIBLE);
            }
            else
            {
                // Clear WFVISIBLE and delete any update regions lying around
                //
                SetVisible(hwnd, FALSE);
            }

	    // Now we need to invalidate/recalc affected cache entries
	    // This call must be AFTER the window state change
	    //
	    InvalidateDCCache(hwnd, IDC_DEFAULT);
        }
    }
}

void _fastcall DWP_DoNCPaint(HWND hwnd, HRGN hrgn)
{
    // Make sure the menu gets redrawn.
    //
    SetWF(hwnd, WFMENUDRAW);
    DrawWindowFrame(hwnd, hrgn);
    ClrWF(hwnd, WFMENUDRAW);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DWP_GetEnabledPopup() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND NEAR _fastcall DWP_GetEnabledPopup(HWND hwndStart)
{
  HWND		hwndT;
  HQ		hqStart;
  HWND          hwnd;

  hqStart = hwndStart->hq;
  hwnd = hwndStart->hwndNext;

  if (hwndSysModal)
      return(NULL);

  while (hwnd != hwndStart)
    {
      if (hwnd == NULL)
	{
	  hwnd = hwndDesktop->hwndChild;
	  continue;
	}

      if (hwnd->hq == hqStart)
	{
	  if (!TestWF(hwnd, WFDISABLED) && TestWF(hwnd, WFVISIBLE))
	    {
	      hwndT = hwnd->hwndOwner;

	      /* If this window is the parent of a popup window, bring up
	       *  only one.
	       */
	      while(hwndT)
		{
		  if (hwndT == hwndStart)
		      return(hwnd);

		  hwndT = hwndT->hwndOwner;
		}

	      return((HWND)0);
	    }
	}
      hwnd = hwnd->hwndNext;
    }
  return((HWND)0);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DWP_ProcessVirtKey() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR _fastcall DWP_ProcessVirtKey(WORD wKey)

{
  WORD	    sysMsg;


  switch (wKey)
    {
      case VK_F4:
 	  if (TestCF(hwndActive, CFNOCLOSE))
 	      break;
          sysMsg = SC_CLOSE;
 	  /* Don't change the focus if the child window has it. */
 	  if (hwndFocus == NULL || GetTopLevelWindow(hwndFocus) != hwndActive)
 	      SetFocus(hwndActive);
	  PostMessage(hwndActive, WM_SYSCOMMAND, (WPARAM)sysMsg, 0L);
 	  break;
	  
      case VK_TAB:
      case VK_ESCAPE:
      case VK_F6:
	  SendMessage(hwndActive,
		      WM_SYSCOMMAND,
		      (WPARAM)(GetKeyState(VK_SHIFT) < 0
		      ? SC_NEXTWINDOW : SC_PREVWINDOW),
		      (LPARAM)(DWORD)(WORD)wKey);
	  break;

    }
    
}

// Handle WM_PAINT and WM_PAINTICON messages.
//
void DWP_Paint(unsigned message, HWND hwnd)
{
    PAINTSTRUCT ps;

    // For WM_PAINTICON messages, we want to do a normal BeginPaint,
    // but use a Window DC instead of
    // a client DC for iconic windows.	This is necessary for two reasons:
    //
    //	- If CS_OWNDC or CS_CLASSDC, the client DC may be in a
    //	  incorrect map mode
    //	- Iconic windows with class icons aren't allowed to draw
    //	  in their client areas (so a normal beginpaint would return empty DC)
    //
    // We need to do this in case BeginPaint() sends a WM_ERASEBKGND message.
    //
    /* Intermission app destroys itself during the Following call and if so
     * the following call will return a NULL. We shouldn't do further 
     * processing and so we return.
     * A part of the fix for Bug #14105 -- SANKAR -- 11/02/91 --
     */
    if (!InternalBeginPaint(hwnd, (LPPAINTSTRUCT)&ps, (message == WM_PAINTICON)))
        return; 

    if (message == WM_PAINTICON)
    {
	RECT rc;

	GetClientRect(hwnd, &rc);

	rc.left = (rc.right - rgwSysMet[SM_CXICON]) >> 1;
	rc.top = (rc.bottom - rgwSysMet[SM_CYICON]) >> 1;

	DrawIcon(ps.hdc, rc.left, rc.top, (HICON)hwnd->pcls->hIcon);
    }
    EndPaint(hwnd, &ps);
}

BOOL DWP_EraseBkgnd(HWND hwnd, unsigned msg, HDC hdc)
{
    HBRUSH hbr;

    switch (msg)
    {
    case WM_ERASEBKGND:
	if ((hbr = GetBackBrush(hwnd)) != NULL)
	{
	    FillWindow(hwnd, hwnd, hdc, hbr);
	    return TRUE;
	}
	break;

    case WM_ICONERASEBKGND:
	//
	// First erase the background, then draw the icon.
	//
	if (TestWF(hwnd, WFCHILD))    /* for MDI child icons */
	{
	    if ((hbr = GetBackBrush(hwnd->hwndParent)) != NULL)
	    {
		FillWindow(hwnd->hwndParent, hwnd, hdc, hbr);
	    }
	}
	else if (hbmWallpaper)
	{
	    /* Since desktop bitmaps are done on a wm_paint message (and not
	     * erasebkgnd), we need to call the paint proc with our dc
	     */
	    PaintDesktop(hdc);
	    /* SendMessage(hwndDesktop, WM_ERASEBKGND, hdc, 0L);*/
	}
	else
	{
	    hbr = sysClrObjects.hbrDesktop;
	    FillWindow(hwnd->hwndParent, hwnd, hdc, hbr);
	}

#ifdef DISABLE
	// NOTE: The following is a speedy hack, but it doesn't work
	// with FlashWindow().	The following code has been
	// moved to the WM_PAINTICON handler.
	//
	GetClientRect(hwnd, &rc);

	rc.left = (rc.right - rgwSysMet[SM_CXICON]) >> 1;
	rc.top = (rc.bottom - rgwSysMet[SM_CYICON]) >> 1;

	DrawIcon(hdc, rc.left, rc.top, (HICON)hwnd->pcls->hIcon);

	// Since we won't be needing a WM_PAINT message, validate
	// our entire window now.
	//
	ValidateRect(hwnd, NULL);
#endif

	return TRUE;
    }

    return FALSE;
}

HWND _fastcall GetChildParent(HWND hwnd)
{
    return(TestwndChild(hwnd) ? hwnd->hwndParent : NULL);
}

// Handle WM_SETCURSOR message for hwnd.
//
BOOL DWP_SetCursor(HWND hwnd, HWND hwndHit, int codeHT, unsigned msg)
{
    HWND hwndParent;
    HWND hwndPopup;

    //
    // wParam  == hwndHit == hwnd that cursor is over
    // lParamL == codeHT  == Hit test area code (result of WM_NCHITTEST)
    // lParamH == msg	  == Mouse message number
    //
    if (msg != 0 &&
	codeHT >= HTSIZEFIRST &&
	codeHT <= HTSIZELAST)
    {
	SetCursor(rghCursor[codeHT - HTSIZEFIRST + MVSIZEFIRST]);
	return FALSE;
    }

    if ( (hwndParent = GetChildParent(hwnd)) != NULL &&
	    (BOOL)(DWORD)SendMessage(hwndParent, WM_SETCURSOR,
	    (WPARAM)(WORD)hwndHit, MAKELPARAM(codeHT, msg)) )
    {
	return TRUE;
    }

    if (msg == 0)
    {
	SetCursor(hCursNormal);
    }
    else
    {
	switch (codeHT)
        {
        case HTCLIENT:
            if (hwndHit->pcls->hCursor != NULL)
                SetCursor((HCURSOR)hwndHit->pcls->hCursor);
            break;

        case HTERROR:
            switch (msg)
            {
            case WM_LBUTTONDOWN:
                if ((hwndPopup = DWP_GetEnabledPopup(hwnd)) != NULL)
                {
                    if (hwndPopup != hwndDesktop->hwndChild)
                    {
                        HWND hwndActiveOld;
                        hwndActiveOld = hwndActive;

                        SetWindowPos(hwnd, NULL,
                                     0, 0, 0, 0,
                                     SWP_NOMOVE | SWP_NOSIZE |
                                     SWP_NOACTIVATE);

                        SetActiveWindow(hwndPopup);

                        // If activation didn't change, just beep. We
                        // need to do this because the first child of
                        // the desktop may be a hidden topmost window
                        // or combo box or something like that.
                        //
                        if (hwndActiveOld != hwndActive)
                            break;
                        /*** ELSE FALL THRU ***/
                    }
                }
                /*** FALL THRU ***/

            case WM_RBUTTONDOWN:
            case WM_MBUTTONDOWN:
                MessageBeep(0);
                break;
            }
            /*** FALL THRU ***/

        default:
            SetCursor(hCursNormal);
            break;
        }
    }
    return(FALSE);
}

void NEAR PASCAL DWP_NCMouse(HWND hwnd, unsigned msg, WPARAM wParam, LPARAM lParam)
{
    WORD cmd;
    RECT rcWindow;
    RECT rcCapt;
    RECT rcInvert;
    RECT rcWindowSave;
    WORD codeHT = (WORD)wParam;

    cmd = 0;
    switch (msg)
    {
    case WM_NCLBUTTONDOWN:

	switch(codeHT)
	{
	case HTZOOM:
	case HTREDUCE:

	    GetWindowRect(hwnd, &rcWindow);
	    CopyRect(&rcWindowSave, &rcWindow);

	    if (TestWF(hwnd, WFSIZEBOX))
		InflateRect(&rcWindow,
			    -cxSzBorderPlus1, -cySzBorderPlus1);
	    else
		InflateRect(&rcWindow, -cxBorder, -cyBorder);

	    rcCapt.right = rcWindow.right + cxBorder;
	    rcCapt.left = rcWindow.right - oemInfo.bmReduce.cx-cxBorder;

	    if (codeHT == HTREDUCE)
		cmd = SC_MINIMIZE;
	    else if (TestWF(hwnd, WFMAXIMIZED))
		cmd = SC_RESTORE;
	    else
		cmd = SC_MAXIMIZE;

	    if (codeHT == HTREDUCE && TestWF(hwnd, WFMAXBOX))
		OffsetRect(&rcCapt, -oemInfo.bmReduce.cx, 0);

	    rcCapt.top = rcWindow.top;
	    rcCapt.bottom = rcCapt.top + cyCaption;

	    CopyRect(&rcInvert, &rcCapt);
	    InflateRect(&rcInvert, -cxBorder, -cyBorder);

	    rcInvert.right += cxBorder;
	    rcInvert.left += cxBorder;

	    /* Converting to window coordinates. */
	    OffsetRect(&rcInvert,
		       -(rcWindowSave.left + cxBorder),
		       -(rcWindowSave.top + cyBorder));
	    /* Wait for the BUTTONUP message and see if cursor is still
	     * in the Minimize or Maximize box.
	     *
	     * NOTE: rcInvert is in window coords, rcCapt is in screen
	     * coords
	     */
	    if (!DepressTitleButton(hwnd, rcCapt, rcInvert, codeHT))
		cmd = 0;

	    break;

	default:
	    if (codeHT >= HTSIZEFIRST && codeHT <= HTSIZELAST)
		/* Change HT into a MV command. */
		cmd = SC_SIZE + (codeHT - HTSIZEFIRST + MVSIZEFIRST);
	    break;
	}	    // switch (codeHT)

	if (cmd != 0)
	{
	    /* For SysCommands on system menu, don't do if
	     * menu item is disabled.
	     */
	    if (TestWF(hwnd, WFSYSMENU))
	    {
		/* don't check old app child windows (for opus)
		 */
		if (LOWORD(GetExpWinVer(hwnd->hInstance)) >= VER ||
			!TestwndChild(hwnd))
		{
		    SetSysMenu(hwnd);
		    if (GetMenuState(GetSysMenuHandle(hwnd), cmd & 0xFFF0,
			      MF_BYCOMMAND) & (MF_DISABLED | MF_GRAYED))
		    {
			break;
		    }
		}
	    }
	    SendMessage(hwnd, WM_SYSCOMMAND, (WPARAM)cmd, lParam);
	    break;
	}
	/*** FALL THRU ***/

    case WM_NCMOUSEMOVE:
    case WM_NCLBUTTONUP:
    case WM_NCLBUTTONDBLCLK:
	HandleNCMouseGuys(hwnd, msg, codeHT, lParam);
	break;
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  AreNonClientAreasToBePainted() -					    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD NEAR PASCAL AreNonClientAreasToBePainted(HWND  hWnd)
{
  WORD	wRetValue = NC_DRAWNONE;

  /* Check if Active and Inactive captions have same color */
  if (((LONG *)&sysColors)[COLOR_ACTIVECAPTION] != ((LONG *)&sysColors)[COLOR_INACTIVECAPTION])
      wRetValue = NC_DRAWCAPTION;

  /* Check if the given window has a modal dialog frame */
  if ((TestWF(hWnd, WFBORDERMASK) == (BYTE)LOBYTE(WFDLGFRAME)) ||
      (TestWF(hWnd, WEFDLGMODALFRAME)))
    {
      if (wRetValue)                     /* If we have to draw the caption, */
          wRetValue |= NC_DRAWFRAME;	/* we need to draw the border also.*/
    }
  else
    {
      /* Check if Active and Inactive frames have the same color */
      if (((LONG *)&sysColors)[COLOR_ACTIVEBORDER] != ((LONG *)&sysColors)[COLOR_INACTIVEBORDER])
          wRetValue |= NC_DRAWFRAME;
    }

  /* Check if Active and Inactive caption text have same color */
  if (((LONG *)&sysColors)[COLOR_CAPTIONTEXT] != ((LONG *)&sysColors)[COLOR_INACTIVECAPTIONTEXT])
      wRetValue |= NC_DRAWCAPTION;

  return(wRetValue);
}

HICON NEAR PASCAL DWP_QueryDragIcon(HWND hwnd)
{
  int i;
  HICON h = NULL;

  /* Hack and sleaze so we make a reasonable attempt to find an icon for query
   * drag icon if the app doesn't have one and it doesn't answer the
   * WM_QUERYDRAGICON message.
   */
  for (i=1; i < 100; i++)
   {
     h = LoadIcon(hwnd->hInstance, MAKEINTRESOURCE(i));
     if (h)
         break;
   }
  return(h);
}

// Window text changed: redraw the icon title or caption as appropriate.
//
void DWP_RedrawTitle(HWND hwnd)
{
    if (TestWF(hwnd, WFVISIBLE))
    {
        if (TestWF(hwnd,WFMINIMIZED))
        {
            ShowIconTitle(hwnd, FALSE);
            ShowIconTitle(hwnd, TRUE);
        }
        else if (TestWF(hwnd, WFBORDERMASK) == (BYTE)LOBYTE(WFCAPTION))
        {
            HDC hdc = GetWindowDC(hwnd);
            DrawCaption(hwnd, hdc, NC_DRAWCAPTION, TestWF(hwnd, WFFRAMEON));
            InternalReleaseDC(hdc);
        }
    }
}

void _fastcall DWP_DoNCActivate(HWND hwnd, BOOL fActivate)
{
    ClrWF(hwnd, WFFRAMEON);
    if (fActivate)
        SetWF(hwnd, WFFRAMEON);

    if (TestWF(hwnd, WFVISIBLE) && !TestWF(hwnd, WFNONCPAINT))
    {
        HDC hdc;
        WORD wBorderOrCap;

        hdc = GetWindowDC(hwnd);

        wBorderOrCap = AreNonClientAreasToBePainted(hwnd);
        if (wBorderOrCap)
            DrawCaption(hwnd, hdc, wBorderOrCap, fActivate);

        InternalReleaseDC(hdc);

        if (TestWF(hwnd, WFMINIMIZED))
            RedrawIconTitle(hwnd);
    }
}

void _fastcall DWP_DoCancelMode(HWND hwnd)
{
    if (hwndCapture == hwnd && pfnSB != NULL)
        EndScroll(hwnd, TRUE);

    if (pGlobalPopupMenu &&
        pGlobalPopupMenu->hwndNotify == hwnd)
        EndMenu();

    /* If the capture is still set, just release at this point.
     * Can put other End* functions in later.
     */
    if (hwnd == hwndCapture)
        ReleaseCapture();
}

#pragma optimize ("t", on)
/*--------------------------------------------------------------------------*/
/*									    */
/*  DefWindowProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LRESULT API IDefWindowProc(HWND hwnd, WORD message, WPARAM wParam, LPARAM lParam)
{
    int     i;
    HBRUSH  hbr;
    HWND    hwndT;

    switch (message)
    {
    case WM_NCCREATE:
        // If WS_HSCROLL or WS_VSCROLL, initialize storage for scroll positions.
        //
        // NOTE: Scroll bar storage and text storage will be freed automatically
        // by Windows during CreateWindow()
        //
        if (TestWF(hwnd, (WFHSCROLL | WFVSCROLL)))
        {
            // Initialize extra storage for

            if (InitPwSB(hwnd) == NULL)
                return((LONG)FALSE);
        }
        // Store window text if present.
        //
        return((LRESULT)(LONG)DefSetText(hwnd, ((LPCREATESTRUCT)lParam)->lpszName));

    case WM_NCCALCSIZE:
        //
        // wParam = fCalcValidRects
        // lParam = LPRECT rgrc[3]:
        //        lprc[0] = rcWindowNew = New window rectangle
        //    if fCalcValidRects:
        //        lprc[1] = rcWindowOld = Old window rectangle
        //        lprc[2] = rcClientOld = Old client rectangle
        //
        // On return:
        //        rgrc[0] = rcClientNew = New client rect
        //    if fCalcValidRects:
        //        rgrc[1] = rcValidDst  = Destination valid rectangle
        //        rgrc[2] = rcValidSrc  = Source valid rectangle
        //
        CalcClientRect(hwnd, (LPRECT)lParam);
        break;

    case WM_NCHITTEST:
        //
        // Determine what area the passed coordinate is in.
        //
        return((LRESULT)(DWORD)FindNCHit(hwnd, (LONG)lParam));

    case WM_NCPAINT:
        //
        // Do non-client area drawing.
        //
        DWP_DoNCPaint(hwnd, (HRGN)wParam);
        break;

    case WM_NCACTIVATE:
        //
        // Do non-client drawing in response to
        // activation or deactivation.
        //
        DWP_DoNCActivate(hwnd, (BOOL)wParam);
        return (LRESULT)(DWORD)TRUE;

    case WM_CANCELMODE:
        //
        // Terminate any modes the system might
        // be in, such as scrollbar tracking, menu mode,
        // button capture, etc.
        //
        DWP_DoCancelMode(hwnd);
        break;

    case WM_SETTEXT:
        // Set the new text and redraw the caption or icon title window.
        //
        DefSetText(hwnd, (LPCSTR)lParam);
        DWP_RedrawTitle(hwnd);
        break;

    case WM_GETTEXT:
        //
        // If the buffer size is > 0, copy as much of the window text as
        // will fit (making sure to zero terminate the result).
        //
        if (wParam)
        {
            if (hwnd->hName)
                return (LRESULT)(LONG)TextCopy(hwnd->hName, (LPSTR)lParam, (int)wParam);

            // No string: make sure we return an empty string.
            //
            ((LPSTR)lParam)[0] = 0;
        }
        return (0L);

    case WM_GETTEXTLENGTH:
        //
        // Just return the length of the window text (excluding 0 terminator)
        //
        if (hwnd->hName)
            return((LRESULT)(LONG)lstrlen(TextPointer(hwnd->hName)));
        return(0L);

    case WM_PAINT:
    case WM_PAINTICON:
        DWP_Paint(message, hwnd);
        break;

    case WM_ERASEBKGND:
    case WM_ICONERASEBKGND:
        return (LRESULT)(LONG)DWP_EraseBkgnd(hwnd, message, (HDC)wParam);

    case WM_SYNCPAINT:
        //
        // This message is sent when SetWindowPos() is trying
        // to get the screen looking nice after window rearrangement,
        // and one of the windows involved is of another task.
        // This message avoids lots of inter-app message traffic
        // by switching to the other task and continuing the
        // recursion there.
        //
        // wParam         = flags
        // LOWORD(lParam) = hrgnClip
        // HIWORD(lParam) = hwndSkip  (not used; always NULL)
        //
        // hwndSkip is now always NULL.
        //
        // NOTE: THIS MESSAGE IS FOR INTERNAL USE ONLY! ITS BEHAVIOR
        // IS DIFFERENT IN 3.1 THAN IN 3.0!!
        //
        DoSyncPaint(hwnd, NULL, ((WORD)wParam | DSP_WM_SYNCPAINT));
        break;

    case WM_SYSCOMMAND:
        SysCommand(hwnd, (int)wParam, lParam);
        break;

    case WM_ACTIVATE:
        //
        // By default, windows set the focus to themselves when activated.
        //
        if ((BOOL)wParam)
            SetFocus(hwnd);
        break;

    case WM_SETREDRAW:
        //
        // Set or clear the WS_VISIBLE bit, without invalidating the window.
        // (Also performs some internal housekeeping to ensure that window
        // DC clip regions are computed correctly).
        //
        DWP_SetRedraw(hwnd, (BOOL)wParam);
        break;

    case WM_WINDOWPOSCHANGING:
        //
        // If the window's size is changing, and the window has
        // a size border (WS_THICKFRAME) or is a main window (WS_OVERLAPPED),
        // then adjust the new width and height by sending a WM_MINMAXINFO message.
        //
        #define ppos ((WINDOWPOS FAR *)lParam)
        if (!(ppos->flags & SWP_NOSIZE))
            AdjustSize(hwnd, &ppos->cx, &ppos->cy);
        #undef ppos
        break;

    case WM_WINDOWPOSCHANGED:
        //
        // If (!(lpswp->flags & SWP_NOCLIENTMOVE)
        //    send WM_MOVE message
        //
        // If (!(lpswp->flags & SWP_NOCLIENTSIZE)
        //    send WM_SIZE message with wParam set based on
        //    current WS_MINIMIZED/WS_MAXIMIZED style.
        //
        // If DefWindowProc() is not called, WM_MOVE and WM_SIZE messages
        // will not be sent to the window.
        //
        HandleWindowPosChanged(hwnd, (WINDOWPOS FAR *)lParam);
        break;

    case WM_CTLCOLOR:
        //
        // Set up the supplied DC with the foreground and background
        // colors we want to use in the control, and return a brush
        // to use for filling.
        //
        switch (HIWORD(lParam))
        {
        case CTLCOLOR_SCROLLBAR:
            //
            // Background = white
            // Foreground = black
            // brush = COLOR_SCROLLBAR.
            //
            SetBkColor((HDC)wParam, RGB(255, 255, 255));
            SetTextColor((HDC)wParam, RGB(0, 0, 0));
            hbr = sysClrObjects.hbrScrollbar;

            // The scroll bar color may be dithered, so unrealize it.
            //
            UnrealizeObject(hbr);
            break;

        default:
            //
            // Background = COLOR_WINDOW
            // Foreground = COLOR_WINDOWTEXT
            // Brush = COLOR_WINDOW
            //
            SetBkColor((HDC)wParam, sysColors.clrWindow);
            SetTextColor((HDC)wParam, sysColors.clrWindowText);
            hbr = sysClrObjects.hbrWindow;
        }
        return((LRESULT)(DWORD)(WORD)hbr);

    case WM_SETCURSOR:
        //
        // wParam  == hwndHit == hwnd that cursor is over
        // lParamL == codeHT  == Hit test area code (result of WM_NCHITTEST)
        // lParamH == msg     == Mouse message number (may be 0)
        //
        // Strategy: First forward WM_SETCURSOR message to parent.  If it
        // returns TRUE (i.e., it set the cursor), just return.  Otherwise,
        // set the cursor based on codeHT and msg.
        //
        return (LRESULT)(LONG)DWP_SetCursor(hwnd, (HWND)wParam,
                LOWORD(lParam), HIWORD(lParam));

    case WM_MOUSEACTIVATE:
        //
        // First give the parent a chance to process the message.
        //
        hwndT = GetChildParent(hwnd);
        if (hwndT)
        {
            i = (int)(DWORD)SendMessage(hwndT, WM_MOUSEACTIVATE,
                wParam, lParam);

            if (i != 0)
                return (LRESULT)(LONG)i;
        }

        // If the user clicked in the title bar, don't activate now:
        // the activation will take place later when the move or size
        // occurs.
        //
        if (LOWORD(lParam) == HTCAPTION)
            return((LRESULT)(LONG)MA_NOACTIVATE);

        return((LRESULT)(LONG)MA_ACTIVATE);

    case WM_SHOWWINDOW:
        //
        // If we are being called because our owner window is being shown,
        // hidden, minimized, or un-minimized, then we must hide or show
        // show ourself as appropriate.
        //
        // This behavior occurs for popup windows or owned windows only.
        // It's not designed for use with child windows.
        //
        if (LOWORD(lParam) != 0 && (TestwndPopup(hwnd) || hwnd->hwndOwner))
        {
            // The WFHIDDENPOPUP flag is an internal flag that indicates
            // that the window was hidden because its owner was hidden.
            // This way we only show windows that were hidden by this code,
            // not intentionally by the application.
            //
            // Go ahead and hide or show this window, but only if:
            //
            // a) we need to be hidden, or
            // b) we need to be shown, and we were hidden by
            //    an earlier WM_SHOWWINDOW message
            //
            if ((!wParam && TestWF(hwnd, WFVISIBLE)) ||
               (wParam && !TestWF(hwnd, WFVISIBLE) && TestWF(hwnd, WFHIDDENPOPUP)))
            {
                // Remember that we were hidden by WM_SHOWWINDOW processing
                //
                ClrWF(hwnd, WFHIDDENPOPUP);
                if (!wParam)
                    SetWF(hwnd, WFHIDDENPOPUP);

                ShowWindow(hwnd, (wParam ? SW_SHOWNOACTIVATE : SW_HIDE));
            }
        }
        break;

    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONUP:
    case WM_NCLBUTTONDBLCLK:
    case WM_NCMOUSEMOVE:
        //
        // Deal with mouse messages in the non-client area.
        //
        DWP_NCMouse(hwnd, message, wParam, lParam);
        break;

    case WM_KEYDOWN:
        // Windows 2.0 backward compatibility:
        // Alias F10 to the menu key
        // (only for apps that don't handle WM_KEY* messages themselves)
        //
        if ((WORD)wParam == VK_F10)
            fF10Status = TRUE;
        break;

    case WM_SYSKEYDOWN:
        // Is the ALT key down?
        if (HIWORD(lParam) & SYS_ALTERNATE)
        {
            // Toggle only if this is not an autorepeat key
            //
            if ((HIWORD(lParam) & SYS_PREVKEYSTATE) == 0)
            {
                if (((WORD)wParam == VK_MENU) && (!fMenuStatus))
                    fMenuStatus = TRUE;
                else
                    fMenuStatus = FALSE;
            }

            fF10Status = FALSE;

            DWP_ProcessVirtKey((WORD)wParam);
        }
        else
        {
            if ((WORD)wParam == VK_F10)
            {
                fF10Status = TRUE;
            }
            else
            {
                if ((WORD)wParam == VK_ESCAPE)
                {
                    if (GetKeyState(VK_SHIFT) < 0)
                    {
                        SendMessage(hwnd, WM_SYSCOMMAND,
                                (WPARAM)SC_KEYMENU, (LPARAM)(DWORD)MENUSYSMENU);
                    }
                }
            }
        }
        break;

    case WM_KEYUP:
    case WM_SYSKEYUP:
        // Press and release F10 or ALT. Send this only to top-level
        // windows, otherwise MDI gets confused.  The fix in which
        // DefMDIChildProc() passed up the message was insufficient in the
        // case a child window of the MDI child had the focus.
        //
        if ( ((WORD)wParam == VK_MENU && (fMenuStatus == TRUE)) ||
                ((WORD)wParam == VK_F10 && fF10Status) )
        {
            SendMessage(GetTopLevelWindow(hwnd), WM_SYSCOMMAND,
                    (WPARAM)SC_KEYMENU, 0L);
        }
        fF10Status = fMenuStatus = FALSE;
        break;

    case WM_SYSCHAR:
        // If syskey is down and we have a char... */
        fMenuStatus = FALSE;

        if ((WORD)wParam == VK_RETURN && TestWF(hwnd, WFMINIMIZED))
        {
            // If the window is iconic and user hits RETURN, we want to
            // restore this window.
            //
            PostMessage(hwnd, WM_SYSCOMMAND, (WPARAM)SC_RESTORE, 0L);
            break;
        }

        if ((HIWORD(lParam) & SYS_ALTERNATE) && wParam)
        {
            if ((WORD)wParam == VK_TAB || (WORD)wParam == VK_ESCAPE)
                break;

            // Send ALT-SPACE only to top-level windows.
            if (((WORD)wParam == MENUSYSMENU) && (TestwndChild(hwnd)))
                SendMessage(hwnd->hwndParent, message, wParam, lParam);
            else
                SendMessage(hwnd, WM_SYSCOMMAND, (WPARAM)SC_KEYMENU, (LPARAM)(DWORD)(WORD)wParam);
        }
        else
        {
            // Ctrl-Esc produces a WM_SYSCHAR, but should not beep
            if ((WORD)wParam != VK_ESCAPE)
                MessageBeep(0);
        }
        break;

    case WM_CLOSE:
        //
        // Default WM_CLOSE handling is to destroy the window.
        //
        DestroyWindow(hwnd);
        break;

    case WM_QUERYOPEN:
    case WM_QUERYENDSESSION:
        return((LRESULT)(LONG)TRUE);

    case WM_ISACTIVEICON:
        return ((LRESULT)(DWORD)(BOOL)(TestWF(hwnd, WFFRAMEON) != 0));

    case WM_CHARTOITEM:
    case WM_VKEYTOITEM:
        //
        // Return -1 to cause default processing
        //
        return((LRESULT)-1L);

    case WM_DRAWITEM:
        #define lpdis   ((LPDRAWITEMSTRUCT)lParam)
        if (lpdis->CtlType == ODT_LISTBOX)
            LBDefaultListboxDrawItem(lpdis);
        #undef  lpdis
        break;

    case WM_GETHOTKEY:
        return((LRESULT)(LONG)DWP_GetHotKey(hwnd));
        break;

    case WM_SETHOTKEY:
        return((LRESULT)(LONG)SetHotKey(hwnd, (WORD)wParam));
        break;

    case WM_QUERYDRAGICON:
        return((LRESULT)(DWORD)(WORD)DWP_QueryDragIcon(hwnd));
        break;

    case WM_QUERYDROPOBJECT:
        //
        // If the application is WS_EX_ACCEPTFILES, return TRUE.
        //
        if (TestWF(hwnd, WEFACCEPTFILES))
            return (LRESULT)(DWORD)TRUE;

        return (LRESULT)(DWORD)FALSE;

    case WM_DROPOBJECT:
        return (LRESULT)(DWORD)DO_DROPFILE;

    }   // end switch
    return(0L);
}

#pragma optimize ("", on)

/*--------------------------------------------------------------------------*/
/*									    */
/*  SwitchWndProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LRESULT CALLBACK SwitchWndProc(HWND hwnd, WORD message, WPARAM wParam, LPARAM lParam)
{
  if (message == WM_ERASEBKGND)
      return(0L);

  return(DefWindowProc(hwnd, message, wParam, lParam));
}
