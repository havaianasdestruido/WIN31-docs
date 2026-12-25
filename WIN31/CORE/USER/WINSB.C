/****************************************************************************/
/*									    */
/*  WINSB.C -								    */
/*									    */
/*	Scroll Bar Handling Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"

void TrackBox(HWND, WORD, WPARAM, LPARAM);
void TrackThumb(HWND, WORD, WPARAM, LPARAM);
void FAR SBCtlSetup(PSB);
RECT    rcThumbSave;


/*--------------------------------------------------------------------------*/
/*									    */
/*  SBPosFromPx() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int SBPosFromPx(HWND hwnd, register int px)

{
  register SBINFO *psbi;

  psbi = psbiSB;
  if (px < psbi->pxMin)
      return(psbi->posMin);

  if (px >= psbi->pxMin + psbi->cpx)
      return(psbi->posMax);

  return(psbi->posMin + MultDiv(psbi->posMax - psbi->posMin, px - psbi->pxMin, psbi->cpx));
}


#ifndef PMODE
/*--------------------------------------------------------------------------*/
/*									    */
/*  PSInvertRect() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PSInvertRect(hdc, lprc)

HDC    hdc;
LPRECT lprc;

{
  RECT rc;

  CopyRect((LPRECT)&rc, lprc);
  InvertRect(hdc, (LPRECT)&rc);
}

#endif


/*--------------------------------------------------------------------------*/
/*									    */
/*  InvertScrollHilite() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void InvertScrollHilite(HWND  hwnd)

{
  register HDC hdc;

  /* Don't invert if the thumb is all the way at the top or bottom
   * or you will end up inverting the line between the arrow and the thumb.
   */
  if (rcTrack.left < rcTrack.right && rcTrack.top < rcTrack.bottom)
    {
      hdc = (HDC)GetWindowDC(hwnd);
      PSInvertRect(hdc, (LPRECT)&rcTrack);
      InternalReleaseDC(hdc);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DoScroll() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR DoScroll(hwnd, hwndNotify, cmd, pos, fVert)

HWND hwnd;
HWND hwndNotify;
int  cmd;
int  pos;
BOOL fVert;
{
    SendMessage(hwndNotify, (fVert ? WM_VSCROLL : WM_HSCROLL), (WPARAM)cmd, MAKELPARAM(pos, hwnd));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ContScroll() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

VOID CALLBACK ContScroll(HWND hwnd, WORD message, WORD id, DWORD time)
{
  LONG pt;

#ifdef DEBUG
  ValidateWindow(hwnd);
#endif

  pt = GetMessagePos();
  *(((WORD FAR *)&pt) + 0) -= hwnd->rcWindow.left;
  *(((WORD FAR *)&pt) + 1) -= hwnd->rcWindow.top;
  TrackBox(hwnd, WM_NULL, 0, (LPARAM)pt);
  cmsTimerInterval = 50;
  if (fHitOld)
    {
      hTimerSB = SetSystemTimer(hwnd, -2, cmsTimerInterval, ContScroll);
      DoScroll(hwndSB, hwndSBNotify, cmdSB, 0, fVertSB);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InvertThumb() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void InvertThumb(HWND  hwnd)

{
  register HDC hdc;

  hdc = GetWindowDC(hwnd);
  DrawFrame(hdc, (LPRECT)&rcThumb, 1, DF_PATINVERT | DF_GRAY);
  InternalReleaseDC(hdc);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MoveThumb() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR MoveThumb(hwnd, px, fCancel)

HWND hwnd;
int  px;
BOOL fCancel;

{
  register int pos;
  register int dpx;

  if ((dpx = px - pxOld) != 0)
    {
      if (!fCancel)
	  InvertThumb(hwnd);

      OffsetRect((LPRECT)&rcThumb, fVertSB ? 0 : dpx, fVertSB ? dpx : 0);
      if (!fCancel)
	{
	  pos = SBPosFromPx(hwnd, px);

	  /* Tentative position changed -- notify the guy. */
	  if (pos != posOld)
	    {
	      DoScroll(hwndSB, hwndSBNotify, SB_THUMBTRACK, pos, fVertSB);
	      posOld = pos;
	    }
	  InvertThumb(hwnd);
	}
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawInvertScrollArea() -                                                     */
/*									    */
/*--------------------------------------------------------------------------*/

void DrawInvertScrollArea(HWND		hwnd,
				      register BOOL fHit, 
				      WORD	    cmd)

{
  HDC           hdc;

  register int	dxStart;
  register int	cxWidth;
  int		cyHeight;
  RECT          rcTemp;

  if ((cmd == SB_LINEUP || cmd == SB_LINEDOWN))
    {
      if (cmd == SB_LINEUP)
        {
          if (fHit)  /* we are now inside - draw depressed */
	    {
	      if(fVertSB)
	        {
		  dxStart = resInfo.dxUpArrowD;
		  cxWidth = oemInfo.bmUpArrowD.cx;
		  cyHeight = oemInfo.bmUpArrowD.cy;
		}
	      else
	        {
		  dxStart = resInfo.dxLfArrowD;
		  cxWidth = oemInfo.bmLfArrowD.cx;
		  cyHeight = oemInfo.bmLfArrowD.cy;
		}
	    }
          else      /* we were inside now outside - draw normal */
	    {
	      if(fVertSB)
	        {
		  dxStart = resInfo.dxUpArrow;
		  cxWidth = oemInfo.bmUpArrow.cx;
		  cyHeight = oemInfo.bmUpArrow.cy;
		}
	      else
	        {
		  dxStart = resInfo.dxLfArrow;
		  cxWidth = oemInfo.bmLfArrow.cx;
		  cyHeight = oemInfo.bmLfArrow.cy;
		}
	    }
        }
      else
        {
          if (fHit)  /* we are now inside - draw depressed */
	    {
	      if(fVertSB)
	        {
		  dxStart = resInfo.dxDnArrowD;
		  cxWidth = oemInfo.bmDnArrowD.cx;
		  cyHeight = oemInfo.bmDnArrowD.cy;
		}
	      else
	        {
		  dxStart = resInfo.dxRgArrowD;
		  cxWidth = oemInfo.bmRgArrowD.cx;
		  cyHeight = oemInfo.bmRgArrowD.cy;
		}
	    }
          else      /* we were inside now outside - draw normal */
	    {
	      if(fVertSB)
	        {
		  dxStart = resInfo.dxDnArrow;
		  cxWidth = oemInfo.bmDnArrow.cx;
		  cyHeight = oemInfo.bmDnArrow.cy;
		}
	      else
	        {
		  dxStart = resInfo.dxRgArrow;
		  cxWidth = oemInfo.bmRgArrow.cx;
		  cyHeight = oemInfo.bmRgArrow.cy;
		}
	    }
        }
      hdc = GetWindowDC(hwnd);
      StretchBlt(hdc, rcTrack.left - cxBorder, rcTrack.top - cyBorder,
             rcTrack.right - rcTrack.left + (cxBorder << 1),
             rcTrack.bottom - rcTrack.top + (cyBorder << 1),
             hdcBits, dxStart, 0, cxWidth, cyHeight, SRCCOPY);
      CopyRect(&rcTemp, &rcTrack);
      InflateRect(&rcTemp, cxBorder, cyBorder);
      DrawFrame(hdc, &rcTemp, 1, DF_WINDOWFRAME);
      ReleaseDC(hwnd, hdc);
      return;
    }

  /* If running with old display driver or not hitting on arrow, invert */
  InvertScrollHilite(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  EndScroll() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR EndScroll(hwnd, fCancel)

register HWND hwnd;
BOOL	      fCancel;

{
  WORD          oldcmd;

  if (hwndCapture == hwnd && pfnSB != NULL)
    {
      oldcmd = cmdSB;
      cmdSB = 0;
      ReleaseCapture();

      if (pfnSB == TrackThumb)
	{
	  if (fCancel)
	      MoveThumb(hwnd, pxStart, TRUE);

	  InvertThumb(hwnd);
	  DoScroll(hwndSB, hwndSBNotify, SB_THUMBPOSITION, posOld, fVertSB);
	}
      else if (pfnSB == TrackBox)
	{
	  DWORD 	lpt;
	  POINT 	pt;

	  if (hTimerSB)
	      KillSystemTimer(hwnd, -2);

	  lpt = GetMessagePos();

	  pt.x = LOWORD(lpt) - hwnd->rcWindow.left;
	  pt.y = HIWORD(lpt) - hwnd->rcWindow.top;

	  if (PtInRect(&rcTrack, pt))
              DrawInvertScrollArea(hwnd, FALSE, oldcmd);

	  if (fCancel)
	      MoveThumb(hwnd, pxStart, TRUE);
	}

      /* Always send SB_ENDSCROLL message. */
      DoScroll(hwndSB, hwndSBNotify, SB_ENDSCROLL, 0, fVertSB);

      /* If this is a Scroll Bar Control, turn the caret back on. */
      if (hwndSB != NULL)
	  ShowCaret(hwndSB);

      /*
      ** Reset window identification in SBINFO structure
      ** so it doesn't try to use old data later on
      */
      psbiSB->calcHwnd = NULL;
        
      pfnSB = NULL;
#ifdef DISABLE
      modeInput = IMD_NONE;
#endif
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TrackBox() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void TrackBox(HWND hwnd, WORD message, WPARAM wParam, LPARAM lParam)
{
  register BOOL fHit;

  if (message != WM_NULL && HIBYTE(message) != HIBYTE(WM_MOUSEFIRST))
      return;

  fHit = PtInRect(&rcTrack, MAKEPOINT(lParam));

  if (fHit != fHitOld)
      DrawInvertScrollArea(hwnd, fHit, cmdSB);

  switch (message)
    {
      case WM_LBUTTONUP:
	  EndScroll(hwnd, FALSE);
	  break;

      case WM_LBUTTONDOWN:
	  hTimerSB = NULL;
	  cmsTimerInterval = 200;
	  /*** FALL THRU ***/

      case WM_MOUSEMOVE:
	  if (fHit && fHit != fHitOld)
	    {
	      /* We moved back into the normal rectangle: reset timer */
	      hTimerSB = SetSystemTimer(hwnd, -2, cmsTimerInterval, ContScroll);
	      DoScroll(hwndSB, hwndSBNotify, cmdSB, 0, fVertSB);
	    }
    }

  fHitOld = fHit;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TrackThumb() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void TrackThumb(HWND hwnd, WORD message, WPARAM wParam, LPARAM lParam)
{
  register int px;

  if (HIBYTE(message) != HIBYTE(WM_MOUSEFIRST))
      return;

    /*
    ** Make sure that the SBINFO structure contains data for the
    ** window being tracked -- if not, recalculate data in SBINFO
    */
    if ((psbiSB->calcHwnd != hwnd) || ((psbiSB->nBar != SB_CTL) && (psbiSB->nBar != ((fVertSB) ? SB_VERT : SB_HORZ))))
    {
        // Calculate SB stuff based on whether it's a control or in a window
        if (fCtlSB)
            SBCtlSetup((PSB) hwnd);
        else
            CalcSBStuff(hwnd, fVertSB);
    }

  if (!PtInRect(&rcTrack, MAKEPOINT(lParam)))
      px = pxStart;
  else
    {
      px = (fVertSB ? HIWORD(lParam) : LOWORD(lParam)) + dpxThumb;
      if (px < psbiSB->pxMin)
	  px = psbiSB->pxMin;

      if (px >= psbiSB->pxMin + psbiSB->cpx)
	  px = psbiSB->pxMin + psbiSB->cpx;
    }

  MoveThumb(hwnd, px, FALSE);

  if (message == WM_LBUTTONUP)
      EndScroll(hwnd, FALSE);

  pxOld = px;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SBTrackLoop() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void SBTrackLoop(register HWND hwnd,
			     LPARAM lParam)

{
  MSG	       msg;
  register int cmd;

  (*pfnSB)(hwnd, WM_LBUTTONDOWN, 0, lParam);

  while (hwndCapture == hwnd)
    {
      if (!GetMessage(&msg, NULL, 0, 0))
	  break;

      if (!CallMsgFilter(&msg, MSGF_SCROLLBAR))
	{
	  cmd = msg.message;

	  if (msg.hwnd == hwnd &&
		   ((cmd >= WM_MOUSEFIRST && cmd <= WM_MOUSELAST) ||
		    (cmd >= WM_KEYFIRST   && cmd <= WM_KEYLAST  )    ))
	    {
	      cmd = SystoChar(cmd, msg.lParam);
	      (*pfnSB)(hwnd, cmd, msg.wParam, msg.lParam);
	    }
	  else
	    {
	      TranslateMessage((LPMSG)&msg);
	      DispatchMessage((LPMSG)&msg);
	    }
	}
    }
#ifdef DISABLE
  modeInput = IMD_NONE;
#endif
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SBTrackInit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR SBTrackInit(hwnd, lParam, curArea)

HWND hwnd;
LPARAM lParam;
int  curArea;

{
  int	       px;
  register int *pwX;
  register int *pwY;
  WORD	wDisable;	// Scroll bar disable flags;

  hTimerSB = NULL;
  fHitOld = FALSE;

  pfnSB = TrackBox;

  hwndSBTrack = hwnd;

    // curArea = 0 indicates a scroll bar control
    // otherwise, curArea will have the hit test area 
    fCtlSB = (!curArea);

    if (fCtlSB)
    {
        /* This is a scroll bar control. */
        hwndSB = hwnd;
        hwndSBNotify = hwnd->hwndParent;
        fVertSB = ((SB *)hwnd)->fVert;
        wDisable = ((PSB)hwnd)->wDisableFlags;
    }
    else
    {
        /* This is a scroll bar that is part of the window frame. */
        *(((WORD FAR *)&lParam) + 0) -= hwnd->rcWindow.left;
        *(((WORD FAR *)&lParam) + 1) -= hwnd->rcWindow.top;
        hwndSBNotify = hwnd;
        hwndSB = NULL;
        fVertSB = (curArea - HTHSCROLL);
        wDisable = GetWndSBDisableFlags(hwnd, fVertSB);
    }

  // Check if the whole scroll bar is disabled
  if((wDisable & SB_DISABLE_MASK) == SB_DISABLE_MASK)
      return;  // It is a disabled scroll bar; So, do not respond.

  if (curArea != 0)
      CalcSBStuff(hwnd, fVertSB = (curArea - HTHSCROLL));

  pwX = (int *)&rcSB;
  pwY = pwX + 1;
  if (!fVertSB)
    {
      pwX = pwY;
      pwY--;
    }

  px = (fVertSB ? HIWORD(lParam) : LOWORD(lParam));

  *(pwX + 0) = pxLeft;
  *(pwY + 0) = pxTop;
  *(pwX + 2) = pxRight;
  *(pwY + 2) = pxBottom;
  if (px < pxUpArrow)
    {
      // The click occurred on Left/Up arrow; Check if it is disabled
      if(wDisable & LTUPFLAG)
        {
	  if(hwndSB)		  // If this is a scroll bar control,
	      ShowCaret(hwndSB);  // show the caret before returning;
          return;	// Yes! disabled. Do not respond.
	}

      cmdSB = SB_LINEUP;
      *(pwY + 2) = pxUpArrow;
    }
  else if (px >= pxDownArrow)
    {
      // The click occurred on Right/Down arrow; Check if it is disabled
      if(wDisable & RTDNFLAG)
        {
	  if(hwndSB)		  // If this is a scroll bar control,
	      ShowCaret(hwndSB);  // show the caret before returning;
          return;	// Yes! disabled. Do not respond.
	}

      cmdSB = SB_LINEDOWN;
      *(pwY + 0) = pxDownArrow;
    }
  else if (px < pxThumbTop)
    {
      cmdSB = SB_PAGEUP;
      *(pwY + 0) = pxUpArrow - psbiSB->cyBorder;
      *(pwY + 2) = pxThumbTop + psbiSB->cyBorder;
    }
  else if (px < pxThumbBottom)
    {
      /* Elevator isn't there if there's no room. */
      if (pxDownArrow - pxUpArrow <= psbiSB->cpxThumb)
	  return;

      cmdSB = SB_THUMBPOSITION;
      fTrackVert = fVertSB;
      CopyRect((LPRECT)&rcTrack, (LPRECT)&rcSB);

      /* BUG!!! Should make these constants device independent */
      InflateRect((LPRECT)&rcTrack, cxBorder<<2, cyBorder);

      *(pwY + 0) = pxThumbTop;
      *(pwY + 2) = pxThumbBottom;
      pfnSB = TrackThumb;
      pxOld  = pxStart = pxThumbTop;
      posOld = posStart = psbiSB->pos;
      dpxThumb = pxStart - px;
      CopyRect((LPRECT)&rcThumb, (LPRECT)&rcSB);
      CopyRect((LPRECT)&rcThumbSave, (LPRECT)&rcThumb);

#ifdef DISABLE
      modeInput = IMD_SCROLLBAR;
#endif
      Capture(hwnd, WINDOW_CAPTURE);

      DoScroll(hwndSB, hwndSBNotify, SB_THUMBTRACK, posStart, fVertSB);
      InvertThumb(hwnd);
    }
  else if (px < pxDownArrow)
    {
      cmdSB = SB_PAGEDOWN;
      *(pwY + 0) = pxThumbBottom - psbiSB->cyBorder;
      *(pwY + 2) = pxDownArrow + psbiSB->cyBorder;
    }
  
#ifdef DISABLE
  modeInput = IMD_SCROLLBAR;
#endif
  Capture(hwnd, WINDOW_CAPTURE);

  if (cmdSB != SB_THUMBPOSITION)
    {
      fTrackVert = fVertSB;
      CopyRect((LPRECT)&rcTrack, (LPRECT)&rcSB);
      InflateRect((LPRECT)&rcTrack, -cxBorder, -cyBorder);
    }

  SBTrackLoop(hwnd, lParam);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetScrollRange() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API IGetScrollRange(hwnd, code, lpposMin, lpposMax)
register HWND hwnd;
int code;
int FAR* lpposMin;
int FAR* lpposMax;
{
  LRESULT l;
  register int *pw;

  if (!CheckHwnd(hwnd))
      goto Error;

  if (code == SB_CTL)
    {
      l = SendMessage(hwnd, SBM_GETRANGE, 0, 0L);
      *lpposMin = (int)LOWORD(l);
      *lpposMax = (int)HIWORD(l);
    }
  else
    {
      if (pw = hwnd->rgwScroll)
	{
	  if (code)
	      pw += 3;
	  *lpposMin = pw[1];
	  *lpposMax = pw[2];
	}
      else
	{
Error:
	  *lpposMin = 0;
	  *lpposMax = 0;
	}
    }
}
