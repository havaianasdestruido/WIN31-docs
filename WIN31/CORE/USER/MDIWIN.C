/****************************************************************************/
/*									    */
/*  MDIWIN.C - 					                            */
/*									    */
/*	MDI Child Windows Support					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "mdiwin.h"
#include "winmgr.h"

/*--------------------------------------------------------------------------*/
/*									    */
/*  SetFrameTitle() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL SetFrameTitle(register HWND hwndFrame, 
                               register HWND hwndMDI, 
                               LPSTR lpch)
/* if lpch == 1, we redraw the whole frame. If 2, we don't do any redraw. Any
 * other value, and we redraw just the caption of the frame.
 */
{
#define TITLE_EXTRA 5
#define MAX_TITLE_LEN 160
    char    sz[MAX_TITLE_LEN];
    LPSTR   rgsz[2];
    HDC     hdc;
    static char CODESEG lftbracket[] = " - [";
    static char CODESEG rgtbracket[] = "]";

    if (HIWORD((DWORD)lpch) || !LOWORD((DWORD)lpch))
    {
        if (HTITLE(hwndMDI))
        {
            HTITLE(hwndMDI) = TextFree(HTITLE(hwndMDI));
        }

        HTITLE(hwndMDI) = TextAlloc(lpch);
    }

    if (HTITLE(hwndMDI))
    {
        if (MAXED(hwndMDI) && MAXED(hwndMDI)->hName)
        {
            rgsz[0] = TextPointer(HTITLE(hwndMDI));
            rgsz[1] = TextPointer(MAXED(hwndMDI)->hName);

            lstrcpy(sz, rgsz[0]);
            if ((lstrlen(rgsz[0]) + TITLE_EXTRA) < MAX_TITLE_LEN)
            {
                lstrcat(sz, lftbracket);
                if ((lstrlen(rgsz[0]) + lstrlen(rgsz[1]) + TITLE_EXTRA) < MAX_TITLE_LEN)
                    lstrcat(sz, rgsz[1]);
                else
                {
                    int i = lstrlen(sz);
                    LPSTR dst = sz + i;
                    LPSTR src = rgsz[1];

                    for ( ; i < MAX_TITLE_LEN - 2; ++i)
                        *dst++ = *src++;

                    *dst = 0;
                }
                lstrcat(sz, rgtbracket);
            }
        }
        else
            TextCopy(HTITLE(hwndMDI),sz,sizeof(sz));
    }
    else
    {
        sz[0] = 0;
    }

  if (hwndFrame->hName)
    {
      TextFree(hwndFrame->hName);
    }

  hwndFrame->hName = TextAlloc(sz);

#if 0
  if (lpch != (LPSTR)2L)
      RedrawFrame(hwndFrame);
#else
  if (lpch == (LPSTR)1L)
      RedrawFrame(hwndFrame);
  else
  if (lpch != (LPSTR)2L)
    {
      if (TestWF(hwndFrame, WFBORDERMASK) == (BYTE)LOBYTE(WFCAPTION))
        {
	  hdc = GetWindowDC(hwndFrame);
	  DrawCaption(hwndFrame, hdc, NC_DRAWCAPTION, TestWF(hwndFrame, WFFRAMEON));
	  InternalReleaseDC(hdc);
        }
      else
          RedrawFrame(hwndFrame);
    }
#endif

#undef TITLE_EXTRA
#undef MAX_TITLE_LEN
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TranslateMDISysAccel() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API ITranslateMDISysAccel(register HWND hWnd, LPMSG lpMsg)

{
  register int event;

  if (lpMsg->message != WM_KEYDOWN &&
      lpMsg->message != WM_SYSKEYDOWN)
      return FALSE;

  if (!hWnd)
      return FALSE;

  if (!ACTIVE(hWnd))
      return FALSE;

  if (TestWF(ACTIVE(hWnd),WFDISABLED))
      return FALSE;

  /* All of these have the control key down */
  if (GetKeyState(VK_CONTROL) >= 0)
      return FALSE;

  if (GetKeyState(VK_MENU) < 0)
      return FALSE;

  switch ((WORD)lpMsg->wParam)
    {
        case VK_F4:
            event = SC_CLOSE;
            DONTREVALIDATE();
            goto SendSysCommand;

      case VK_F6:
      case VK_TAB:
          if (GetKeyState(VK_SHIFT) < 0)
              event = SC_PREVWINDOW;
          else
  	      event = SC_NEXTWINDOW;
	  goto SendSysCommand;

      default:
	  return FALSE;
    }

SendSysCommand:
  SendMessage(ACTIVE(hWnd), WM_SYSCOMMAND, (WPARAM)event, MAKELPARAM(lpMsg->wParam, 0));

  return TRUE;
}

/*
 *  CalcChildScroll() -
 *
 *  Sets scroll bars according to the need for scrolling of child windows.
 */

void CALLBACK CalcChildScroll(HWND hwnd, WORD sb)
{
    RECT rcScroll;
    RECT rcClient;
    RECT rcRange;
    RECT rcT;
    register HWND hwndT;
    BOOL fVert;
    BOOL fHorz;
    BOOL fCheckVert;
    BOOL fCheckHorz;
    BOOL fNeedScrolls;
    BOOL fResize;
    int  *pw;
    int  dxScroll;
    int  dyScroll;

    /* do nothing if the parent is iconic.  This way, we don't add invisible
     * scrollbars which will paint and unpaint when restoring...
     */
    if (TestWF(hwnd,WFMINIMIZED))
	return;

    /* The size of a scroll bar is slightly different when the parent window
     * has a border from when it does not...  The calculation must match the
     * client area sizes exactly or wierdness will result...
     */
    if (TestWF(hwnd,WFBORDER))
      {
	dxScroll = cxVScroll - cxBorder;
	dyScroll = cyHScroll - cyBorder;
      }
    else
      {
	dxScroll = cxVScroll;
	dyScroll = cyHScroll;
      }

    fVert=FALSE;
    fHorz=FALSE;
    fCheckVert=FALSE;
    fCheckHorz=FALSE;
    fNeedScrolls=FALSE;

    switch (sb)
      {
    case SB_HORZ:
	fCheckHorz = TRUE;
	break;
    case SB_VERT:
	fCheckVert = TRUE;
	break;
    case SB_BOTH:
	fCheckHorz =
	fCheckVert = TRUE;
	break;
    default:
	return;
      }

    /* find client area without scroll bars
     */
    CopyRect(&rcClient, &hwnd->rcClient);

    if (fCheckVert && TestWF(hwnd,WFVSCROLL))
	rcClient.right += dxScroll;
    if (fCheckHorz && TestWF(hwnd,WFHSCROLL))
	rcClient.bottom += dyScroll;

    /* find the rectangle that bounds all visible child windows
     */
    SetRect(&rcScroll,0,0,0,0);
    for (hwndT = hwnd->hwndChild; hwndT; hwndT=hwndT->hwndNext)
      {
	if (TestWF(hwndT,WFVISIBLE))
	  {
	    if (TestWF(hwndT,WFMAXIMIZED))
	      {
		fNeedScrolls = FALSE;
		break;
	      }
	    else
	      {
		/* add this window to the area that has to be visible
		 */
		UnionRect(&rcScroll,&rcScroll,&hwndT->rcWindow);

		/* if it's not an icon title,
		 */
		if (!hwndT->hwndOwner)
		  {
		    /* add scroll bars if its not contained in the
		     * client area
		     */
		    UnionRect(&rcT,&rcClient,&hwndT->rcWindow);
		    if (!EqualRect(&rcClient, &rcT))
		      {
			fNeedScrolls = TRUE;
		      }
		  }
	      }
	  }
      }

    SetRect(&rcRange,0,0,0,0);

    if (!fNeedScrolls)
	goto SetScrolls;

    do
      {
	/* the range is the union of the parent client with all of its
	 * children
	 */
	CopyRect(&rcT, &rcRange);
	UnionRect(&rcRange, &rcScroll, &rcClient);

	/* minus the extent of the client
	 */
	rcRange.right -= rcClient.right-rcClient.left;
	rcRange.bottom -= rcClient.bottom-rcClient.top;

	if (fCheckVert)
	  {
	    /* subtract off space for the vertical scroll if we need it
	     */
	    if (rcRange.bottom>rcRange.top && !fVert)
	      {
		fVert++;
		rcClient.right -= dxScroll;
	      }
	  }

	if (fCheckHorz)
	  {
	    /* same for horizontal scroll
	     */
	    if (rcRange.right>rcRange.left && !fHorz)
	      {
		fHorz++;
		rcClient.bottom -= dyScroll;
	      }
	  }
      }
    while (!EqualRect(&rcRange,&rcT));

SetScrolls:

    fResize = FALSE;

    if (fCheckVert)
      {
	/* check to see if we are changing the presence of the vertical
	 * scrollbar
	 */
	if (rcRange.bottom <= rcRange.top)
	  {
	    rcClient.top = rcRange.bottom = rcRange.top = 0;
	    if (TestWF(hwnd,WFVSCROLL))
		fResize = TRUE;
	  }
	else
	  {
	    if (!TestWF(hwnd,WFVSCROLL))
		fResize = TRUE;
	  }
      }

    if (fCheckHorz)
      {
	/* same for horizontal scroll
	 */
	if (rcRange.right <= rcRange.left)
	  {
	    rcClient.left = rcRange.right = rcRange.left = 0;
	    if (TestWF(hwnd,WFHSCROLL))
		fResize = TRUE;
	  }
	else
	  {
	    if (!TestWF(hwnd,WFHSCROLL))
		fResize = TRUE;
	  }
      }

    if (fResize)
      {
	/* do this manually
	 */
	if (!(pw = hwnd->rgwScroll))
	    if (!(pw = InitPwSB(hwnd)))
		return;

	ClrWF(hwnd,WFHSCROLL);
	ClrWF(hwnd,WFVSCROLL);
	if (rcRange.bottom != rcRange.top)
	    SetWF(hwnd,WFVSCROLL);
	if (rcRange.right != rcRange.left)
	    SetWF(hwnd,WFHSCROLL);

	pw[0] = rcClient.left;
	pw[1] = rcRange.left;
	pw[2] = rcRange.right;
	pw[3] = rcClient.top;
	pw[4] = rcRange.top;
	pw[5] = rcRange.bottom;

	RedrawFrame(hwnd);
      }
    else
      {
	/* since we're not adding/removing scrollbars, these will only
	 * cause thumb redraws
	 */
	if (fCheckVert)
	  {
	    SetScrollRange(hwnd,SB_VERT,rcRange.top,rcRange.bottom,FALSE);
	    SetScrollPos(hwnd,SB_VERT,rcClient.top,TRUE);
	  }

	if (fCheckHorz)
	  {
	    SetScrollRange(hwnd,SB_HORZ,rcRange.left,rcRange.right,FALSE);
	    SetScrollPos(hwnd,SB_HORZ,rcClient.left,TRUE);
	  }
      }
}


/*
 *  ScrollChildren() -
 *
 *  Handles WM_VSCROLL and WM_HSCROLL messages
 */

void FAR PASCAL ScrollChildren(HWND hwnd, WORD wMsg, 
			       WPARAM wParam, LPARAM lParam)

{
  int		wMin;
  int		wMax;
  int		wPos;
  int		wInc;
  int		wPage;
  register int	wNewPos;

  if (wMsg == WM_HSCROLL)
    {
      GetScrollRange(hwnd, SB_HORZ, &wMin, &wMax);
      wPos = GetScrollPos(hwnd, SB_HORZ);
      wInc = cxSize;
      wPage = (hwnd->rcClient.right-hwnd->rcClient.left) / 2;
    }
  else
    {
      GetScrollRange(hwnd, SB_VERT, &wMin, &wMax);
      wPos = GetScrollPos(hwnd, SB_VERT);
      wInc = cySize;
      wPage = (hwnd->rcClient.bottom-hwnd->rcClient.top) / 2;
    }

  switch ((WORD)wParam)
    {
      case SB_BOTTOM:
	  wNewPos = wMax;
	  break;

      case SB_TOP:
	  wNewPos = wMin;
	  break;

      case SB_LINEDOWN:
	  wNewPos = wPos + wInc;
	  break;

      case SB_LINEUP:
	  wNewPos = wPos - wInc;
	  break;

      case SB_PAGEDOWN:
	  wNewPos = wPos + wPage;
	  break;

      case SB_PAGEUP:
	  wNewPos = wPos - wPage;
	  break;

      case SB_THUMBPOSITION:
	  wNewPos = LOWORD(lParam);
	  break;

      case SB_ENDSCROLL:
	  CalcChildScroll(hwnd, wMsg == WM_VSCROLL ? SB_VERT : SB_HORZ );
	  /*** FALL THRU ***/

      default:
	  return;
      }

  if (wNewPos < wMin)
      wNewPos = wMin;
  else if (wNewPos > wMax)
      wNewPos = wMax;

  if (hwnd->pcls->hbrBackground == (HBRUSH)(COLOR_APPWORKSPACE + 1))
    {
      wNewPos = wPos - wNewPos;

      if (wNewPos & 7)
	  if (wNewPos > 0)
	      wNewPos += 8;
	  else
	      wNewPos -= 8;

      wNewPos &= ~7;

      wNewPos = wPos - wNewPos;
    }

  if (wMsg == WM_VSCROLL)
      SetScrollPos(hwnd, SB_VERT, wNewPos, TRUE);
  else
      SetScrollPos(hwnd, SB_HORZ, wNewPos, TRUE);

  //SetWF(hwnd,WFNONCPAINT); - no longer needed since DoSyncPaint not called
  if (wMsg == WM_VSCROLL)
      ScrollWindow(hwnd, 0, wPos-wNewPos, NULL, NULL);
  else
      ScrollWindow(hwnd, wPos-wNewPos, 0, NULL, NULL);
  //ClrWF(hwnd,WFNONCPAINT);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RecalculateScrollRanges() - 					    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL RecalculateScrollRanges(HWND hwndParent)

{
    if (!(SCROLL(hwndParent) & (CALCSCROLL|SCROLLCOUNT)))
      {
	if (PostMessage(hwndParent,MM_CALCSCROLL,0,0L))
   	    SCROLL(hwndParent) |= CALCSCROLL;
      }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  IsPositionable() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL IsPositionable(register HWND hwnd, WORD flags)
/* flags currently only specifies MDITILE_SKIPDISABLED so that we don't
 * include disabled windows in our count.
 */
{
    /* cannot cascade or tile:
     *	minimized windows
     *	owned windows (popups, icon titles,...)
     *	switch windows
     */

    return (hwnd 
         && !TestWF(hwnd,WFMINIMIZED)
 	 && !TestWF(hwnd,WFMAXIMIZED)
	 && !hwnd->hwndOwner
	 && TestWF(hwnd,WFVISIBLE)
	 && (hwnd->pcls->atomClassName != SWITCHWNDCLASS)
         && !((flags & MDITILE_SKIPDISABLED) && TestWF(hwnd, WFDISABLED)));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CountNonIconicWindows() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL CountNonIconicWindows(register HWND hwndParent, WORD flags)
/* flags currently only specifies MDITILE_SKIPDISABLED so that we don't
 * include disabled windows in our count.
 */
{
  int		cWindows = 0;
  register HWND hwnd;

  for (hwnd=hwndParent->hwndChild; hwnd; hwnd=hwnd->hwndNext)
    {
	if (IsPositionable(hwnd, flags))
  	    cWindows++;
    }
  return(cWindows);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetCascadeWindowPos() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL GetCascadeWindowPos(HWND hwndParent, int iWindow, 
                                     int dyIcons, LPRECT lprc)


{
  RECT		rc;
  int		cStack;
  register int	xStep, yStep;
  int		dxClient, dyClient;

  /* Compute the width and breadth of the situation. */
  GetClientRect(hwndParent, &rc);

  dxClient = rc.right - rc.left;
  dyClient = max((rc.bottom - rc.top - dyIcons), 0);

  /* Compute the width and breadth of the window steps. */
  xStep = rgwSysMet[SM_CXFRAME] + cxSize;
  yStep = rgwSysMet[SM_CYFRAME] + cySize;

  /* How many windows per stack? */
  cStack = dyClient / (3 * yStep);

  lprc->right = dxClient - (cStack * xStep);
  lprc->bottom = dyClient - (cStack * yStep);

  cStack++;				/* HACK!: Mod by cStack+1 */

  lprc->left = (iWindow % cStack) * xStep;
  lprc->top = (iWindow % cStack) * yStep;
}



BOOL NEAR PASCAL UnmaximizeDesktopWindows(void)
/* effects: Helper routine used by TileChildWindows and CascadeChildWindows to
 * restore any maximized windows on the desktop only. Returns TRUE if a
 * maximized window was restored.
 */
{
  register HWND hwndMove;
  BOOL     fFoundOne = FALSE;
  PBWL     pbwl;
  HWND     *phwnd;


  if ((pbwl = BuildHwndList(hwndDesktop->hwndChild, BWL_ENUMLIST)) == NULL)
    {
      return (FALSE);
    }

  for (phwnd = pbwl->rghwnd; *phwnd != (HWND)1; phwnd++)
    {
       if (!(hwndMove = *phwnd))
	   continue;

       if (hwndMove->hwndOwner)
           continue;

       if (TestWF(hwndMove, WFMAXIMIZED) && 
	   TestWF(hwndMove, WFVISIBLE))
	 {
	   if (!fFoundOne)
	       /* If we haven't done it yet, lock the screen to prevent
		* sending paints for a cleaner update. 
		*/
	       LockWindowUpdate(hwndDesktop);

	   fFoundOne = 1;
	   ShowWindow(hwndMove, SW_SHOWNOACTIVATE);
	 }
    }

  FreeHwndList(pbwl);



  if (fFoundOne)
    {
      if (hwndActive)
	  /* Hack! Since the above showwindows cause zorder changes, we want
	   * the active window to be in front.  This makes sure...
	   */
	  SetWindowPos(hwndActive, NULL, 0, 0, 0, 0,
		       SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);

      /* Since there was a maximized window, we need to unlock paints and
       * invalidate the whole screen to bring things back in sync... 
       */
      LockWindowUpdate(NULL);
      RedrawWindow(hwndDesktop, NULL, NULL,
	    RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_ERASE | RDW_FRAME);
    }

   return(fFoundOne);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  CascadeChildWindows() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL CALLBACK CascadeChildWindows(register HWND hwndParent, WORD flags)

{
  int		i;
  int		dyIcons;
  int		cWindows;
  RECT		rc;
  WORD		wFlags;
  register HWND hwndMove;
  PEMWP 	pemwp;


  if ((hwndParent == hwndDesktop))
      UnmaximizeDesktopWindows();

  /* Arrange any icons. */
  if (ArrangeIconicWindows(hwndParent))
      dyIcons = rgwSysMet[SM_CYICONSPACING];
  else
      dyIcons = 0;

  /* Count the number of non-iconic, non-title (hwndOwner!=NULL) windows. */
  cWindows = CountNonIconicWindows(hwndParent, flags);

  /* Nothing to tile? */
  if (!cWindows)
      return(1);

  /* Get the last child of hwndParent. */
  hwndMove = GetWindow(hwndParent->hwndChild, GW_HWNDLAST);

  /* Arouse the terrible beast... */
  pemwp = BeginDeferWindowPos(cWindows);
  if (!pemwp)
      /* return false if we fail 
       */
      return(0);

  /* Position each window. */
  for (i=0; i < cWindows; i++)
    {
      /* Skip iconic and title windows... */
      while (!IsPositionable(hwndMove, flags))
	  hwndMove = GetWindow(hwndMove, GW_HWNDPREV);

      GetCascadeWindowPos(hwndParent, i, dyIcons, &rc);

      wFlags = SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS;
      if (!TestWF(hwndMove, WFSIZEBOX))
	  wFlags |= SWP_NOSIZE;

      /* Size the window. */
      pemwp = DeferWindowPos(pemwp,
			     hwndMove, NULL,
			     rc.left, rc.top,
			     rc.right, rc.bottom,
			     wFlags);

      hwndMove = GetWindow(hwndMove, GW_HWNDPREV);
    }

  /* Calm the brute. */
  EndDeferWindowPos(pemwp);

  return(1);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TileChildWindows() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL CALLBACK TileChildWindows(register HWND hwndParent, WORD flags)

{
  int		i;
  int		dx;
  int		dy;
  int		xRes;
  int		yRes;
  int		iCol;
  int		iRow;
  int		cCols;
  int		cRows;
  int		cExtra;
  int		dyIcons;
  int		cWindows;
  register HWND hwndMove;
  RECT		rcClient;
  PEMWP 	pemwp;
  WORD		wFlags;

  /* Unmaximize any maximized window. */
  if ((hwndParent != hwndDesktop) && MAXED(hwndParent))
      ShowWindow(MAXED(hwndParent), SW_SHOWNORMAL);

  if (hwndParent == hwndDesktop)
      UnmaximizeDesktopWindows();

  if (ArrangeIconicWindows(hwndParent))
      dyIcons = rgwSysMet[SM_CYICONSPACING];
  else
      dyIcons = 0;

  /* Tile only non-iconic, non-title (hwndOwner!=NULL) windows. */
  cWindows = CountNonIconicWindows(hwndParent, flags);

  /* Nothing to tile? */
  if (!cWindows)
      return(1);

  /* Compute the smallest nearest square. */
  for (i=2; i * i <= cWindows; i++);

  if (flags & MDITILE_HORIZONTAL) 
    {
      /* Horizontal tiling */
      cCols = i - 1;
      cRows = cWindows / cCols;
      cExtra = cWindows % cCols;
    } 
  else
    {
      cRows = i - 1;
      cCols = cWindows / cRows;
      cExtra = cWindows % cRows;
    }


  GetClientRect(hwndParent, &rcClient);
  xRes = rcClient.right - rcClient.left;
  yRes = rcClient.bottom - rcClient.top - dyIcons;

  /* Skip if icons fill client. */
  if (xRes<=0 || yRes<=0)
      return(0);

  hwndMove = hwndParent->hwndChild;

  pemwp = BeginDeferWindowPos(cWindows);
  if (!pemwp)
      return(0);

  for (iCol=0; iCol < cCols; iCol++)
    {
      if ((cCols-iCol) <= cExtra)
	  cRows++;

      for (iRow=0; iRow < cRows; iRow++)
	{
	  dx = xRes / cCols;
	  dy = yRes / cRows;

	  /* Skip iconic and title windows... If we are ignoring disabled
	   * windows, then ignore them...
	   */
	  while (!IsPositionable(hwndMove, flags))
	      hwndMove=hwndMove->hwndNext;

          if (!hwndMove)
              /* Sanity test. Get out of here if we reach the end.
	       */
              break;

	  wFlags = SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS;
	  if (!TestWF(hwndMove, WFSIZEBOX))
 	      wFlags |= SWP_NOSIZE;

	  /* Position and size the window. */
	  pemwp = DeferWindowPos(pemwp, hwndMove, NULL,
				 dx * iCol,
				 dy * iRow,
				 dx,
				 dy,
				 wFlags);

	  /* Get the next window. */
	  hwndMove = hwndMove->hwndNext;

          if (!hwndMove)
              /* Just in case sanity check. Should never happen...
	       */
              break;
	}

      if ((cCols-iCol) <= cExtra)
	{
	  cRows--;
	  cExtra--;
	}
    }

  EndDeferWindowPos(pemwp);

  return(1);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MDIActivate() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL MDIActivate(register HWND hWnd, HWND hwndActivate)

{
   register HWND  hwndOld;
            BOOL  fShowActivate;

   if (ACTIVE(hWnd) == hwndActivate)
      return;

   if (hwndActivate && (TestWF(hwndActivate, WFDISABLED)))
      /* Don't even try activating disabled windows. 
       */
      return;

   hwndOld = ACTIVE(hWnd);

   fShowActivate = (hWnd->hwndParent == hwndActive);

    if (hwndOld)
    {
        // Attempt to deactivate the MDI child window.
        // The MDI child window can fail deactivation by returning FALSE.
        // But this only applies if the MDI frame is the active window
        // and the app is a 3.1 app or later
        if (!SendMessage(hwndOld, WM_NCACTIVATE, FALSE, 0L) &&
            fShowActivate && TestWF(hwndOld, WFWIN31COMPAT))
            return;

        if (!TestWF(hwndOld, WFWIN31COMPAT) && TestWF(hwndOld, WFFRAMEON))
        {
            /* Error: Quicken for Windows is sort of bogus. They try to fail the
            ** WM_NCACTIVATE of their newly created window by not passing it to
            ** DefWindowProc. Bug 6412. WM_NCACTIVATE sets/unsets the WFFRAMEON
            ** bit if passed to DWP so we can double check things here.
            */
            DebugErr(DBF_ERROR, "WM_NCACTIVATE FALSE return ignored during WM_MDIACTIVATE");
            return;
        }

        SendMessage(hwndOld, WM_MDIACTIVATE, (WPARAM)FALSE, MAKELPARAM(hwndActivate, hwndOld));

        // Uncheck the old window menu entry.
        if (WINDOW(hWnd))
            CheckMenuItem(WINDOW(hWnd), (WORD)hwndOld->hMenu, MF_BYCOMMAND | MF_UNCHECKED);
    }

   /*
   ** Handle switching to a new (or NO) maximized window
   ** If NO window is to become maximized, restore the old one to
   ** it's normal size to clean up the MDI maximized menubar mess
   */
   if (MAXED(hWnd) && MAXED(hWnd) != hwndActivate)
   {
      if (hwndActivate)
      {
         ACTIVE(hWnd) = hwndActivate;
         ShowWindow(hwndActivate, SW_SHOWMAXIMIZED);
      }
      else
	 ShowWindow(MAXED(hWnd), SW_SHOWNORMAL);
   }
   ACTIVE(hWnd) = hwndActivate;

   /* We may be removing the activation entirely... */
   if (!hwndActivate)
   {
      if (fShowActivate)
          SetFocus(hWnd);
      return;
   }

   if (WINDOW(hWnd))
   {
      /* Check the new window menu entry. */
      if ((WORD)ACTIVE(hWnd)->hMenu - FIRST(hWnd) < (MAXITEMS - 1))
	  CheckMenuItem(WINDOW(hWnd), (WORD)ACTIVE(hWnd)->hMenu,
	                MF_BYCOMMAND | MF_CHECKED);
      else
        {
 	  /* the item is not in the menu at all!  Swap it with number (MAXITEMS - 1). */
	  HWND hwndOther = FindHwndChild(hWnd,FIRST(hWnd) + MAXITEMS - 2);

	  hwndOther->hMenu = hwndActivate->hMenu;
	  hwndActivate->hMenu = (HMENU)(FIRST(hWnd) + MAXITEMS - 2);
	  ModifyMenuItem(hwndActivate);
	}
   }

   /* Bring the window to the top. */
   SetWindowPos(ACTIVE(hWnd), NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
   
   if (fShowActivate)
   {
      /* Update the Caption bar. Don't muck with styles for 3.1. */
      // ACTIVE(hWnd)->style |= WS_MDICOMMANDS;
      SendMessage(ACTIVE(hWnd), WM_NCACTIVATE, (WPARAM)TRUE, 0L);

      /*
      ** The (hWnd == hwndFocus) check is kosher -- this is to
      ** handle the case when the focus is being given to the
      ** child and the client had the focus originally.
      **
      ** The (hwndOld) check is BOGUS -- this it to remedy the
      ** case where WinMail barfs at startup with only the first
      ** condition used
      **
      ** JeffBog 10/21/91
      */
      if ((hWnd == hwndFocus) && hwndOld)
         SendMessage(hWnd, WM_SETFOCUS, (WPARAM) hWnd, 0L);
      else
         SetFocus(hWnd);
   }

   /* Notify the new active window of his activation. */
   SendMessage(ACTIVE(hWnd), WM_MDIACTIVATE, (WPARAM)TRUE, MAKELPARAM(hwndActivate, hwndOld));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MDINext() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL MDINext(register HWND hwndMDI, HWND hwnd, BOOL fPrevWindow)

{
   register HWND  hwndNextGuy;
   PEMWP          pemwp;
   BOOL           fHack = FALSE;

   if (!hwnd)
   {
      /* We got NULL, use the current top child, if there is one. 
      */
      if (ACTIVE(hwndMDI))
	 hwnd = ACTIVE(hwndMDI);
      else
	 return;
   }

   /* Search for the next non-title window. */
   if (fPrevWindow)
      hwndNextGuy = GetWindow(hwnd, GW_HWNDPREV);
   else
      hwndNextGuy = hwnd->hwndNext;

   do
   {
      if (!hwndNextGuy)
      {
         if (fPrevWindow)
         {
            hwndNextGuy = GetWindow(hwndMDI->hwndChild, GW_HWNDLAST);
         }
         else
  	         hwndNextGuy = hwndMDI->hwndChild;

         continue;
      }

      if (hwndNextGuy->hwndOwner || TestWF(hwndNextGuy, WFDISABLED) ||
          !TestWF(hwndNextGuy, WFVISIBLE))
      {
         /* Icon title window if this is owned so we don't want to switch to
	      ** them either... 
	      */
         if (fPrevWindow)
            hwndNextGuy = GetWindow(hwndNextGuy, GW_HWNDPREV);
         else
            hwndNextGuy = hwndNextGuy->hwndNext;
      }
      else
         /* hwndNextGuy is our guy. 
	      */
         break;
   }
   while (hwndNextGuy != hwnd);

   /* Is there another window to switch to? */
   if (hwndNextGuy == hwnd)
      return;

   if (MAXED(hwndMDI))
   {
      SetVisible(hwndMDI, FALSE);
      fHack = TRUE;
   }

   pemwp = BeginDeferWindowPos(2);

    /* activate the new window (first, in case of maximized windows)
    */
    pemwp = DeferWindowPos(pemwp, hwndNextGuy, HWND_TOP, 0, 0, 0, 0,
	                       SWP_NOMOVE | SWP_NOSIZE    );

    if (!fPrevWindow)
        pemwp = DeferWindowPos(pemwp, hwnd, HWND_BOTTOM, 0, 0, 0, 0,
                               SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE  );

   EndDeferWindowPos(pemwp);

   if (fHack)
      ShowWindow(hwndMDI,SW_SHOW);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  CheckCascadeRect() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL CheckCascadeRect(register HWND hwndClient, LPRECT lprc)

{
  RECT		    rc;
  int		    iWindow = 0;

  iWindow = ITILELEVEL(hwndClient);

  GetCascadeWindowPos(hwndClient, iWindow, 0, &rc);

  if ((lprc->right == CW_USEDEFAULT) || !(lprc->right))
      lprc->right = rc.right;

  if ((lprc->bottom == CW_USEDEFAULT) || !(lprc->bottom))
      lprc->bottom = rc.bottom;

  if (lprc->left == CW_USEDEFAULT)
    {
      lprc->left = rc.left;
      lprc->top = rc.top;
    }

}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MDICreate() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND NEAR PASCAL MDICreate(register HWND hWnd, LPMDICREATESTRUCT lpMDICS)

{
   HWND  hwndChild;
   RECT  rcT;
   HMENU hSysMenu = NULL;
   LONG  style = lpMDICS->style;
   HWND  hwndPrevMaxed = NULL;
   BOOL  fVisible;
   BOOL  fHasOwnSysMenu;

   /* Mask off ignored style bits and add required ones. */
   style |= (WS_CHILD | WS_CLIPSIBLINGS);
   if (!(hWnd->style & MDIS_ALLCHILDSTYLES))
   {
      style &= WS_MDIALLOWED;
      /* All windows were always forced to be created visible. 
      */
      style |= (WS_MDISTYLE | WS_VISIBLE);
   }

   fVisible = ((style & WS_VISIBLE) != 0L);

   /* Save original parameters for checkpoint rectangle. */
   rcT.left = lpMDICS->x;
   rcT.top = lpMDICS->y;
   rcT.right = lpMDICS->cx;
   rcT.bottom = lpMDICS->cy;

   CheckCascadeRect(hWnd, &rcT);

   /* load the system menu
   */
   if ((style & WS_SYSMENU) && !(hSysMenu = LoadMenu(hInstanceWin, (LPSTR)(LONG)CHILDSYSMENU)))
      return NULL;

   // The window got created ok: now restore the current maximized window
   // so we can maximize ourself in its place.
   //
   hwndPrevMaxed = MAXED(hWnd);
   if (fVisible && IsWindow(hwndPrevMaxed))
     {
       if (style & WS_MAXIMIZE)
           SendMessage(hwndPrevMaxed, WM_SETREDRAW, (WPARAM)FALSE, 0L);

       MinMaximize(hwndPrevMaxed, SW_SHOWNORMAL, TRUE);

       if (style & WS_MAXIMIZE)
           SendMessage(hwndPrevMaxed, WM_SETREDRAW, (WPARAM)TRUE, 0L);
     }

   /* create the child window */
   hwndChild = CreateWindowEx(0L,
			      lpMDICS->szClass, lpMDICS->szTitle,
			      style,
			      rcT.left, rcT.top, rcT.right, rcT.bottom,
			      hWnd,
			      (HMENU)(FIRST(hWnd) + CKIDS(hWnd)),
			      lpMDICS->hOwner,
			      (LPSTR)lpMDICS);

   if (!hwndChild)
     {
       // Restore the previous maximized window if it still exists...
       //
       if (IsWindow(hwndPrevMaxed))
           ShowWindow(hwndPrevMaxed, SW_SHOWMAXIMIZED);

       if (hSysMenu)
           DestroyMenu(hSysMenu);

       return NULL;
     }

   CKIDS(hWnd)++;
   ITILELEVEL(hWnd)++;
   if (ITILELEVEL(hWnd) > 0x7ffe)
      ITILELEVEL(hWnd)=0;

   fHasOwnSysMenu = (hwndChild->hSysMenu) ? TRUE : FALSE;

   /* Update "Window" menu if this new window should be on it
    */
   if (fVisible && !(style & WS_DISABLED) && (CKIDS(hWnd) <= MAXITEMS))
      SendMessage(hWnd, WM_MDISETMENU, (WPARAM)TRUE, 0L);
   
   if (hSysMenu && (fHasOwnSysMenu || !SetSystemMenu(hwndChild, hSysMenu)))
      /* Add the MDI System Menu. Catch the case of not being able to add a
       * sys menu (ex. no sys menu style on the guy) and delete the menu to
       * avoid build up in USER's heap.
       */
      DestroyMenu(hSysMenu);

   if (fVisible)
     {
        if (!TestWF(hwndChild, WFMINIMIZED) || !ACTIVE(hWnd))
          {
             SetWindowPos(hwndChild, NULL, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);

             if (TestWF(hwndChild, WFMAXIMIZED) && !fHasOwnSysMenu)
               {
                 AddSysMenu(hWnd->hwndParent, hWnd, hwndChild);
                 RedrawFrame(hWnd->hwndParent);
               }
          }
        else
          {
             ShowWindow(hwndChild, SW_SHOWMINNOACTIVE);
          }
        UpdateWindow31(hwndChild);
     }
   return(hwndChild);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MDIDestroy() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL MDIDestroy(register HWND hWnd, register HWND hwndVictim)

{
   ShiftMenuIDs(hWnd, hwndVictim);

   if (ACTIVE(hWnd) == hwndVictim)
   {
      // Shift activation away from victim
      MDINext(hWnd, hwndVictim, FALSE);
      if (ACTIVE(hWnd) == hwndVictim)
        {
          /* Hide the victim before making activation null so we don't
           * try to activate him again.
           */
          ShowWindow(hwndVictim, SW_HIDE);
          if (MAXED(hWnd))
            {
              /* If the window is maximized, we need to remove his sys menu
	       * now otherwise it may get deleted twice. Once when the child
	       * is destroyed and once when the frame is destroyed.
	       */
              RemoveSysMenu(hWnd->hwndParent, hWnd, MAXED(hWnd), FALSE);
              MAXED(hWnd) = NULL;
              SetFrameTitle(hWnd->hwndParent, hWnd, (LPSTR)1L);
              if (TestWF(hWnd->hwndParent, WFVISIBLE))
                  /* Redraw frame so menu bar shows the removed sys menu stuff
		   */
                  RedrawFrame(hWnd->hwndParent);
            }

          // victim is only window to activate -- NULLify active
          MDIActivate(hWnd, NULL);
        }
   }

   CKIDS(hWnd)--;

   SendMessage(hWnd, WM_MDISETMENU, (WPARAM)TRUE, 0L);

   /* Destroy the window. */
   DestroyWindow(hwndVictim);

   /* Deleting a window can change the scroll ranges. */
   RecalculateScrollRanges(hWnd);
}

#ifdef DEBUG

/*--------------------------------------------------------------------------*/
/*									    */
/*  MDIClientPaint() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL MDIClientPaint(HWND hWnd)

{
  PAINTSTRUCT ps;
  HDC	      hdc;
  char	      sz[80];
  RECT	      rc;
  int	      cch;

  hdc = BeginPaint(hWnd, &ps);
  cch = GetWindowText(hWnd, sz, sizeof(sz));
  if (cch)
    {
      GetClientRect(hWnd, &rc);
      SetBkMode(hdc, TRANSPARENT);
      SetTextColor(hdc, sysColors.clrCaptionText);
      DrawText(hdc, sz, cch, &rc,
	       DT_BOTTOM | DT_RIGHT | DT_SINGLELINE | DT_NOPREFIX | DT_NOCLIP);
    }
  EndPaint(hWnd, &ps);
}

#endif

/*--------------------------------------------------------------------------*/
/*									    */
/*  MDIClientWndProc() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

LRESULT CALLBACK MDIClientWndProc(HWND hWnd, WORD wMsg, WPARAM wParam, LPARAM lParam)
{
  switch (wMsg)
    {
      case WM_NCACTIVATE:
	  /* We are changing app activation.  Fix the active child's caption. 
	   */
	  if (ACTIVE(hWnd))
	      SendMessage(ACTIVE(hWnd), WM_NCACTIVATE, wParam, lParam);
	  goto CallDWP;

      case WM_MDIGETACTIVE:
	  return(MAKELRESULT(ACTIVE(hWnd), MAXED(hWnd) != NULL));

      case WM_MDIACTIVATE:
          if (ACTIVE(hWnd) == (HWND)wParam)
              break;

	  SetWindowPos((HWND)wParam, NULL, 0,0,0,0, SWP_NOMOVE | SWP_NOSIZE);
	  break;

      case WM_MDICASCADE:
	  SCROLL(hWnd) |= SCROLLSUPPRESS;
	  ShowScrollBar(hWnd, SB_BOTH, FALSE);

	  /* Unmaximize any maximized window. */
	  if (MAXED(hWnd))
	      ShowWindow(MAXED(hWnd), SW_SHOWNORMAL);

          /* Save success/failure code to return to app
	   */
	  wMsg = CascadeChildWindows(hWnd, (WORD)wParam);
	  SCROLL(hWnd) &= ~SCROLLCOUNT;
	  return((LRESULT)(DWORD)wMsg);
	  break;

      case WM_VSCROLL:
      case WM_HSCROLL:
	  SCROLL(hWnd) |= SCROLLSUPPRESS;
	  ScrollChildren(hWnd, wMsg, wParam, lParam);
	  SCROLL(hWnd) &= ~SCROLLCOUNT;
	  break;

      case WM_MDICREATE:
	  return(MAKELRESULT(MDICreate(hWnd, (LPMDICREATESTRUCT)lParam), 0));

      case WM_MDIDESTROY:
	  MDIDestroy(hWnd, (HWND)wParam);
	  break;

      case WM_MDIMAXIMIZE:
	  ShowWindow((HWND)wParam, SW_SHOWMAXIMIZED);
	  break;

      case WM_MDIRESTORE:
	  ShowWindow((HWND)wParam, SW_SHOWNORMAL);
	  break;

      case WM_MDITILE:
	  SCROLL(hWnd) |= SCROLLSUPPRESS;
	  ShowScrollBar(hWnd, SB_BOTH, FALSE);

	  /* Unmaximize any maximized window. */
	  if (MAXED(hWnd))
	      ShowWindow(MAXED(hWnd), SW_SHOWNORMAL);

          /* Save success/failure code to return to app
	   */
	  wMsg = TileChildWindows(hWnd, (WORD)wParam);
	  SCROLL(hWnd) &= ~SCROLLCOUNT;
	  return((LRESULT)(DWORD)wMsg);
	  break;

      case WM_MDIICONARRANGE:
	  SCROLL(hWnd) |= SCROLLSUPPRESS;
	  ArrangeIconicWindows(hWnd);
	  SCROLL(hWnd) &= ~SCROLLCOUNT;
	  RecalculateScrollRanges(hWnd);
	  break;

      case WM_MDINEXT:
          /* wParam specifices NULL if ACTIVE mdi child. Else goes to next/prev
           * window from this window.
           * If lparam is 1, do a prev window instead of a next window 
	   */
	  MDINext(hWnd, (HWND)wParam, (lParam == 0 ? 0 : 1));
	  break;

      case WM_MDISETMENU:
	  return((LRESULT)MDISetMenu(hWnd, (BOOL)wParam, (HMENU)LOWORD(lParam), (HMENU)HIWORD(lParam)));

      case WM_PARENTNOTIFY:
	  if ((WORD)wParam == WM_LBUTTONDOWN)
	    {
	      HWND hwndChild;

	      /* Activate this child and bring it to the top. */
	      hwndChild = ChildWindowFromPoint(hWnd, MAKEPOINT(lParam));

	      if ((hwndChild) && (hwndChild != hWnd))
		{
		  /* Activate the icon, not the icon title! */
		  if (hwndChild->hwndOwner)
		      hwndChild = hwndChild->hwndOwner;

		  if (hwndChild != ACTIVE(hWnd))
		      SetWindowPos(hwndChild, (HWND)0, 0,0,0,0, SWP_NOMOVE | SWP_NOSIZE);
		}
	    }
	  break;

      case WM_SETFOCUS:
	  if (ACTIVE(hWnd) && !TestWF(ACTIVE(hWnd),WFMINIMIZED))
	      SetFocus(ACTIVE(hWnd));
	  break;

      case WM_SIZE:
	  if (ACTIVE(hWnd) && TestWF(ACTIVE(hWnd),WFMAXIMIZED))
	    {
	      RECT rc;

	      rc.top = rc.left = 0;
	      *(((LPPOINT)&rc)+1) = MAKEPOINT(lParam);
	      AdjustWindowRectEx(&rc, ACTIVE(hWnd)->style, FALSE, ACTIVE(hWnd)->dwExStyle);
	      MoveWindow(ACTIVE(hWnd), rc.left, rc.top, rc.right-rc.left, rc.bottom-rc.top, TRUE);
	    }
	  else
	      RecalculateScrollRanges(hWnd);
	  goto CallDWP;

      case MM_CALCSCROLL:
	{
	  WORD sb = 0;

	  if (SCROLL(hWnd) & SCROLLCOUNT)
	      break;

	  if (SCROLL(hWnd) & HAS_SBVERT)
	      sb = SB_VERT;

	  if (SCROLL(hWnd) & HAS_SBHORZ)
	      if (sb)
		sb = SB_BOTH;
	      else
		sb = SB_HORZ;

	  if (!sb)
	    break;

	  CalcChildScroll(hWnd,sb);

	  SCROLL(hWnd) &= ~CALCSCROLL;
	  break;
	}

#ifdef DEBUG
      case WM_PAINT:
	  MDIClientPaint(hWnd);
	  break;
#endif

      case WM_CREATE:
	{
	  RECT rc;

	  ACTIVE(hWnd) = NULL;
	  MAXED(hWnd) = NULL;
	  CKIDS(hWnd) = 0;
	  WINDOW(hWnd) = (*((LPCLIENTCREATESTRUCT FAR *)lParam))->hWindowMenu;
	  FIRST(hWnd) = (*((LPCLIENTCREATESTRUCT FAR *)lParam))->idFirstChild;
	  SCROLL(hWnd) = 0;
	  HTITLE(hWnd) = hWnd->hwndParent->hName;
	  hWnd->hwndParent->hName = NULL;
          SetFrameTitle(hWnd->hwndParent, hWnd, (LPSTR)2L);
	  if (TestWF(hWnd, WFVSCROLL))
	      SCROLL(hWnd) |= HAS_SBVERT;
	  if (TestWF(hWnd, WFHSCROLL))
	      SCROLL(hWnd) |= HAS_SBHORZ;
	  ClrWF(hWnd,WFVSCROLL|WFHSCROLL);

	  /* Set this dude's system menu. */
	  GetSystemMenu(hWnd->hwndParent, FALSE);
	  
	  /* make sure we have the correct window client area if scrolls are
	   * removed... hack to take care of small progman bug
	   */
	  CopyRect(&rc, &hWnd->rcWindow);
	  CalcClientRect(hWnd, &rc);
	  CopyRect(&hWnd->rcClient, &rc);
	  break;
	}

      case WM_DESTROY:
	  if (MAXED(hWnd))
	      RemoveSysMenu(hWnd->hwndParent, hWnd, MAXED(hWnd), TRUE);

	  /* delete the title
	   */
	  if (HTITLE(hWnd))
	      TextFree(HTITLE(hWnd));

	  /* Delete the menu items of the child windows in the frame.
	   * Chances are, this is called by destroying the frame, but
	   * one never knows, does one?
	   *
	   * Increase CKIDS by 1 after checking to delete the separator
	   */
	  if (CKIDS(hWnd)++ && WINDOW(hWnd))
	    {
	      int   iPosition;

	      if (CKIDS(hWnd) > (MAXITEMS + 1))
		CKIDS(hWnd) == MAXITEMS + 1;

	      iPosition = GetMenuItemCount(WINDOW(hWnd));
	      while (CKIDS(hWnd)--)
		{
		  ChangeMenu(WINDOW(hWnd),
			     --iPosition,
			     NULL, NULL, MF_BYPOSITION | MF_DELETE);
		}
	    }
	  break;

      default:
CallDWP:
	  return(DefWindowProc(hWnd, wMsg, wParam, lParam));
    }
  return(0L);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DefFrameProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LRESULT API IDefFrameProc(HWND hWnd, HWND hwndMDI, WORD wMsg, WPARAM wParam, LPARAM lParam)

{
   CHECKPOINT *pcp;

   if (!hwndMDI || !IsWindow(hwndMDI))
   {
      /* If app calls this before MDI client has been created just go to DWP.
      ** If app destroys the mdiclient and we still fall into this function,
      ** (for example WM_NCDESTROY handling of the frame) make sure we call
      ** DWP.
      */
      goto CallDWP;
   }

   switch (wMsg)
   {
      /* If there is a maximized child window, add it's window text... */
      case WM_SETTEXT:
	      SetFrameTitle(hWnd, hwndMDI, (LPSTR)lParam);
	      break;

      case WM_NCACTIVATE:
	      SendMessage(hwndMDI, WM_NCACTIVATE, wParam, lParam);
	      goto CallDWP;

      case WM_COMMAND:
	      if ((WORD)wParam == (FIRST(hwndMDI) + MAXITEMS - 1))
	      {
	         /* selected the More... item
	         */
		 if (((int)wParam = DialogBoxParam(hInstanceWin, MAKEINTRESOURCE(9),
			hWnd, MDIActivateDlgProc, (LPARAM)MAKELONG(hwndMDI,0))) >= 0)
	         {
			 (int)(wParam) += FIRST(hwndMDI);
		         goto ActivateTheChild;
	         }
	      }
	      else if (((WORD)wParam >= FIRST(hwndMDI)) && ((WORD)wParam < FIRST(hwndMDI) + CKIDS(hwndMDI)))
	      {
		 HWND hwndChild;

ActivateTheChild:
		 hwndChild = FindHwndChild(hwndMDI, (int)wParam);
		 SendMessage(hwndMDI, WM_MDIACTIVATE, (WPARAM)hwndChild, 0L);

	         /* if minimized, restore it.
	         */
		 if (TestWF(hwndChild, WFMINIMIZED))
 		     ShowWindow(hwndChild, SW_SHOWNORMAL);
	         break;
	      }

	      switch ((WORD)wParam & 0xFFF0)
	      {
                /* System menu commands on a maxed mdi child 
                 */
                 case SC_SIZE:
                 case SC_MOVE:
                 case SC_RESTORE:
                 case SC_CLOSE:
                 case SC_NEXTWINDOW:
                 case SC_PREVWINDOW:
                 case SC_MINIMIZE:
                 case SC_MAXIMIZE:
                         if (MAXED(hwndMDI)) {
                             if (wParam & 0xFFF0 == SC_CLOSE) {
                                // hwndMDI is destroyed in this case...
                                DONTREVALIDATE();
                             }
                             return (SendMessage(MAXED(hwndMDI), WM_SYSCOMMAND,
                                     wParam, lParam));
                         }
	      }
	      goto CallDWP;

      case WM_SIZE:
  	 if ((WORD)wParam != SIZEICONIC)
  	         MoveWindow(hwndMDI, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
         else
         {
            if ((pcp = (CHECKPOINT *)InternalGetProp(hWnd, PROP_CHECKPOINT, 
                                             INTERNAL_PROP)))
            {
               /* If frame is iconic, size mdi win to be size of restored
		         ** frame's client area. Thus mdi children etc created in here
               ** use the proper mdiclient size.
		         */
               int cx, cy, frameSize;

               frameSize = 2 * rgwSysMet[(TestWF(hWnd, HIWORD(WS_BORDER))) ? SM_CYBORDER : SM_CYFRAME];

               cx = pcp->rcNormal.right - pcp->rcNormal.left - frameSize;
               cy = pcp->rcNormal.bottom - pcp->rcNormal.top -
                    (frameSize + rgwSysMet[SM_CYCAPTION] + rgwSysMet[SM_CYMENU]);

               MoveWindow(hwndMDI, 0, 0, cx, cy, TRUE);
            }
         }
	      goto CallDWP;

      case WM_SETFOCUS:
	      SetFocus(hwndMDI);
	      break;

      case WM_NEXTMENU:
	      if (!TestWF(hWnd,WFMINIMIZED) && ACTIVE(hwndMDI) && !MAXED(hwndMDI))
	      {
		      /* Go to child system menu by wrapping to the left from
		      ** the first popup in the menu bar or to the right from
		      ** the frame sysmenu.
		      */
		 if (((WORD)wParam==VK_LEFT && (HMENU)LOWORD(lParam)==hWnd->hMenu) ||
		    ((WORD)wParam==VK_RIGHT && (HMENU)LOWORD(lParam)==GetSystemMenu(hWnd,FALSE)))
		      {
			 return MAKELRESULT(GetSystemMenu(ACTIVE(hwndMDI),FALSE), ACTIVE(hwndMDI));
		      }
	      }

	      /* default behaviour */
	      return 0L;

      case WM_MENUCHAR:
	      if (!TestWF(hWnd, WFMINIMIZED) && (WORD)wParam == '-')
	      {
	         if (MAXED(hwndMDI))
			 return(MAKELRESULT(0,2));
	         else if (ACTIVE(hwndMDI))
		      {
			 PostMessage(ACTIVE(hwndMDI),WM_SYSCOMMAND, (WPARAM)SC_KEYMENU, MAKELPARAM('-',0));
			 return MAKELRESULT(0,1);
		      }
	      }
	      /*** FALL THRU ***/

      default:
CallDWP:
	      return(DefWindowProc(hWnd, wMsg, wParam, lParam));
   }
   return(0L);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ChildMinMaxInfo() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ChildMinMaxInfo(register HWND hwnd, LPPOINT rgpt)

{
  RECT	    rc;

  CopyRect(&rc, &hwnd->hwndParent->rcClient);
  ScreenToClient(hwnd->hwndParent,(LPPOINT)&rc.left);
  ScreenToClient(hwnd->hwndParent,(LPPOINT)&rc.right);

  AdjustWindowRectEx(&rc, hwnd->style, FALSE, hwnd->dwExStyle);
  rc.right -= rc.left;
  rc.bottom -= rc.top;

  /* Position... */
  rgpt[2] = *(LPPOINT)&rc;
  rgpt[1] = *(((LPPOINT)&rc)+1);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ChildResize() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ChildResize(HWND hwnd, register WORD wMode, POINT ptExtent)

{
  HWND hwndT;
  register HWND hwndMDI = hwnd->hwndParent;
  HWND hwndFrame = hwndMDI->hwndParent;
  HWND hwndOldActive;

  SetSysMenu(hwnd);


  if (MAXED(hwndMDI) == hwnd && wMode != SIZEFULLSCREEN)
    {
      /* Restoring the current maximized window... */

      /* Remove the system menu from the Frame window. */
      if (!(SCROLL(hwndMDI)&OTHERMAXING))
	{
          /*
           * Need to clear this before calling RemoveSysMenu or we'll
           * recurse (and delete too many menu items!) - 7770
           */
	  MAXED(hwndMDI) = NULL;
	  RemoveSysMenu(hwndFrame, hwndMDI, hwnd, TRUE);
          /* pass in a 1 to SetFrameTitle to cause it to redraw the frame. 
	   */
	  SetFrameTitle(hwndFrame,hwndMDI,(LPSTR)1L);
/*	  RedrawFrame(hwndFrame);*/
	}
    }

  if (wMode == SIZEFULLSCREEN)
    {
      /*  Already maximized? */
      if (hwnd == MAXED(hwndMDI))
	  return;

      /* Maximizing this window... */

      SCROLL(hwndMDI) |= OTHERMAXING|SCROLLCOUNT;

      if (hwndOldActive=MAXED(hwndMDI))
	{
          SendMessage(hwndOldActive, WM_SETREDRAW, (WPARAM)FALSE, 0L);
	  RemoveSysMenu(hwndFrame,hwndMDI,hwndOldActive,FALSE);
	  MinMaximize(hwndOldActive,SW_MDIRESTORE,FALSE);
          SendMessage(hwndOldActive, WM_SETREDRAW, (WPARAM)TRUE, 0L);
	}


      MAXED(hwndMDI) = hwnd;

      /* Add the system menu to the Frame window. */
      AddSysMenu(hwndFrame, hwndMDI, hwnd);
      SetFrameTitle(hwndFrame,hwndMDI,(LPSTR)1L);

      SCROLL(hwndMDI) &= ~(OTHERMAXING|SCROLLCOUNT);

    }

  if (wMode == SIZEICONIC)
    {
      for (hwndT=hwndMDI->hwndChild; hwndT; hwndT=hwndT->hwndNext)
	{
	  if (!hwndT->hwndOwner && TestWF(hwndT, WFVISIBLE))
	      break;
	}

      if (hwndT && hwndActive && IsChild(hwndActive,hwndMDI))
	  SendMessage(hwndT, WM_CHILDACTIVATE, 0, 0L);
    }

  if (!(SCROLL(hwndMDI) & SCROLLCOUNT))
      RecalculateScrollRanges(hwndMDI);
}


#pragma optimize ("t", on)
/*--------------------------------------------------------------------------*/
/*									    */
/*  DefMDIChildProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LRESULT API IDefMDIChildProc(register HWND hWnd, WORD wMsg,
                             WPARAM wParam, LPARAM lParam)

{
  /* Check if this is a real mdi child window 
   */
  if (!hWnd->hwndParent ||
      (hWnd->hwndParent->pcls->cbwndExtra < sizeof(MDIWND) - sizeof(WND)))
    {
      DebugErr(DBF_ERROR, "DefMDIChildProc called on a non-MDIChild window");

      return DefWindowProc(hWnd, wMsg, wParam, lParam);
    }

  switch (wMsg)
    {
      case WM_SETFOCUS:
	  if (hWnd != ACTIVE(hWnd->hwndParent))
	      MDIActivate(hWnd->hwndParent,hWnd);
	  goto CallDWP;

#ifdef DISABLE
// Screws up screen when un-minimizing (neilk)...
//
      case WM_ICONERASEBKGND:
	  if (MAXED(hWnd->hwndParent))
	      return 0L;
	  else
	      goto CallDWP;
#endif

      case WM_NEXTMENU:
	  /* wrap to the frame menu bar, either left to the system menu,
	   * or right to the frame menu bar.
	   */
	  return MAKELRESULT(
	      (((WORD)wParam==VK_LEFT) ? GetSystemMenu(hWnd->hwndParent->hwndParent,FALSE)
				 : hWnd->hwndParent->hwndParent->hMenu ),
	       hWnd->hwndParent->hwndParent
		);

      case WM_CLOSE:
	  SendMessage(GetParent(hWnd), WM_MDIDESTROY, (WPARAM)hWnd, 0L);
	  break;

      case WM_MENUCHAR:
	  PostMessage(GetParent(GetParent(hWnd)), WM_SYSCOMMAND, (WPARAM)SC_KEYMENU, (LPARAM)(DWORD)(WORD)wParam);
	  return(MAKELRESULT(0, 1));

      case WM_SETTEXT:
	  DefWindowProc(hWnd, wMsg, wParam, lParam);

	  if (WINDOW(hWnd->hwndParent))
	      ModifyMenuItem(hWnd);

	  if (TestWF(hWnd, WFMAXIMIZED))
              /* Add the child's window text to the frame since it is
	       * maximized. But just redraw the caption so pass a 3L.
	       */
	      SetFrameTitle(hWnd->hwndParent->hwndParent,hWnd->hwndParent,(LPSTR)3L);
	  break;

      case WM_GETMINMAXINFO:
	  ChildMinMaxInfo(hWnd, (LPPOINT)lParam);
	  break;

      case WM_SIZE:
	  ChildResize(hWnd, (WORD)wParam, MAKEPOINT(lParam));
	  goto CallDWP;

      case WM_MOVE:
	  if (!TestWF(hWnd,WFMAXIMIZED))
	      RecalculateScrollRanges(hWnd->hwndParent);
	  goto CallDWP;

      case WM_CHILDACTIVATE:
           MDIActivate(hWnd->hwndParent, hWnd);
	   break;

      case WM_SYSCOMMAND:
	  switch ((WORD)wParam & 0xFFF0)
	    {
	      case SC_NEXTWINDOW:
		  SendMessage(GetParent(hWnd), WM_MDINEXT, (WPARAM)hWnd, 0L);
		  break;

              case SC_PREVWINDOW:
		  SendMessage(GetParent(hWnd), WM_MDINEXT, (WPARAM)hWnd, MAKELPARAM(1, 0));
                  break;

              case SC_SIZE:
              case SC_MOVE:
 		  if (hWnd == MAXED(hWnd->hwndParent))
                      /* If a maxed child gets a size or move message, blow it
                       * off.
		       */
                      break;
                  else
   		      goto CallDWP;
                  break;

              case SC_MAXIMIZE:
 		  if (hWnd == MAXED(hWnd->hwndParent))
                    {
                      /* If a maxed child gets a maximize message, forward it
		       * to the frame. Useful if the maximized child has a
		       * size box so that clicking on it then maximizes the
                       * parent.
		       */
		      return(SendMessage(hWnd->hwndParent->hwndParent, 
                                         WM_SYSCOMMAND, 
					 (WPARAM)SC_MAXIMIZE,
                                         lParam));
                    }
                  /* else fall through */
	      default:
		  goto CallDWP;
	    }
	  break;

      default:
CallDWP:
	  return(DefWindowProc(hWnd, wMsg, wParam, lParam));
    }

  return(0L);
}
#pragma optimize ("", on)
