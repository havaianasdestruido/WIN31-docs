/****************************************************************************/
/*									    */
/*  WINSBCTL.C -							    */
/*									    */
/*	Scroll Bar Handling Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"

#ifdef VISUAL

#define SBCLEAN 0x0001
#define FScrollClean(hwnd) (LOWORD((hwnd)->style) & SBCLEAN)
#define SetScrollDirty(hwnd) (LOWORD((hwnd)->style) &= ~SBCLEAN)
#define SetScrollClean(hwnd) (LOWORD((hwnd)->style) |= SBCLEAN)

#else

#define FScrollClean(hwnd)   FALSE
#define SetScrollDirty(hwnd) 
#define SetScrollClean(hwnd) 

#endif

void FAR CalcSBStuff();
void DrawSB2(HWND, HDC, BOOL, WORD);
void DrawThumb2(HWND, HDC, HBRUSH, BOOL, BOOL, int, WORD);
WORD GetWndSBDisableFlags(HWND, BOOL);
HBRUSH SelectColorObjects(HWND, HDC, BOOL, WORD);

// Now it is possible to selectively Enable/Disable just one arrow of a Window
// scroll bar; Various bits in the 7th word in the rgwScroll array indicates which
// one of these arrows are disabled; The following masks indicate which bit of the
// word indicates which arrow;

#define WSB_HORZ_LF  0x0001  // Represents the Left arrow of the horizontal scroll bar.
#define WSB_HORZ_RT  0x0002  // Represents the Right arrow of the horizontal scroll bar.
#define WSB_VERT_UP  0x0004  // Represents the Up arrow of the vert scroll bar.
#define WSB_VERT_DN  0x0008  // Represents the Down arrow of the vert scroll bar.

#define WSB_VERT   (WSB_VERT_UP | WSB_VERT_DN)
#define WSB_HORZ   (WSB_HORZ_LF | WSB_HORZ_RT)

/*
 * For those who need to know, here's what is stored in the rgwScroll array:
 *
 * rgw[0] = HorzSBThumbPos
 * rgw[2] = HorzSBMinPos
 * rgw[4] = HorzSBMaxPos
 * rgw[6] = VertSBThumbPos
 * rgw[8] = VertSBMinPos
 * rgw[10] = VertSBMaxPos
 * rgw[12] = the above-mentioned flags
 */


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetWndSBDisableFlags() -						    */
/*									    */
/*	This returns the scroll bar Disable flags of the scroll bars of a   */
/*  given Window.							    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD GetWndSBDisableFlags(hWnd, fVert)

HWND	hWnd;	  // The window whose scroll bar Disable Flags are to be returned;
BOOL	fVert;	  // If this is TRUE, it means Vertical scroll bar.

{
  int  *pw;
  WORD wFlags;

  if((pw = hWnd->rgwScroll) == NULL)
     return(0);	// There are no scroll bars! 
  wFlags = pw[SBFLAGSINDEX] & (fVert ? WSB_VERT : WSB_HORZ);
  if(fVert)
     wFlags >>= 2;
  return(wFlags);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*     EnableSBCtlArrows()							    */
/*		This function can be used to selectively Enable/Disable     */
/*     the arrows of a scroll bar Control;				    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL EnableSBCtlArrows(HWND  hWnd, WORD  wArrows)

{
  WORD	wOldFlags;

  wOldFlags = ((PSB)hWnd)->wDisableFlags; // Get the original status

  if(wArrows == ESB_ENABLE_BOTH)	  // Enable both the arrows
      ((PSB)hWnd)->wDisableFlags &= ~SB_DISABLE_MASK;
  else
      ((PSB)hWnd)->wDisableFlags |= wArrows;

   // Check if the status has changed because of this call
   if(wOldFlags == ((PSB)hWnd)->wDisableFlags)
      return(FALSE);

   // Else, redraw the scroll bar control to reflect the change instatus;
   if (IsVisible(hWnd, TRUE))
       InvalidateRect(hWnd, NULL, TRUE);

   return(TRUE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*     EnableWndSBArrows()							    */
/*		This function can be used to selectively Enable/Disable     */
/*     the arrows of a Window Scroll bar(s);				    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL EnableWndSBArrows(HWND  hWnd,
				      WORD  wSBflags, 
				      WORD  wArrows)

{
  WORD	wOldFlags;
  WORD  *pw;
  BOOL  bRetValue = FALSE;
  HDC	hdc;

  if(pw = hWnd->rgwScroll)
     wOldFlags = pw[SBFLAGSINDEX];
  else
    {
      // Originally everything is enabled; Check to see if this function is
      // asked to disable anything; Otherwise, no change in status; So, must 
      // return immediately;
      if(!wArrows)
          return(FALSE);	 // No change in status!
      wOldFlags = 0;		 // Both are originally enabled;
      if(!(pw = InitPwSB(hWnd))) // Allocate the rgwScroll for hWnd
         return(FALSE);	 // Allocation failed!
    }


  if(!(hdc = GetWindowDC(hWnd)))
      return(FALSE);		// Error!

  // First Take care of the Horizontal Scroll bar, if one exists.
  if((wSBflags == SB_HORZ) || (wSBflags == SB_BOTH))
    {
      if(wArrows == ESB_ENABLE_BOTH)	// Enable both the arrows
          pw[SBFLAGSINDEX] &= ~SB_DISABLE_MASK;
      else
      	  pw[SBFLAGSINDEX] |= wArrows;
      // Update the display of the Horizontal Scroll Bar;
      if(pw[SBFLAGSINDEX] != wOldFlags)
        {
	  bRetValue = TRUE;
	  wOldFlags = pw[SBFLAGSINDEX];
	  if(TestWF(hWnd, WFHSCROLL) && TestWF(hWnd, WFVISIBLE) && (!TestWF(hWnd, WFICONIC)))
	      DrawScrollBar(hWnd, hdc, FALSE);	// Horizontal Scroll Bar.
	}
    }

  // Then take care of the Vertical Scroll bar, if one exists.
  if((wSBflags == SB_VERT) || (wSBflags == SB_BOTH))
    {
      if(wArrows == ESB_ENABLE_BOTH)	// Enable both the arrows
          pw[SBFLAGSINDEX] &= ~(SB_DISABLE_MASK << 2);
      else
      	  pw[SBFLAGSINDEX] |= (wArrows << 2);
      // Update the display of the Vertical Scroll Bar;
      if(pw[SBFLAGSINDEX] != wOldFlags)
        {
	  bRetValue = TRUE;
	  if(TestWF(hWnd, WFVSCROLL) && IsVisible(hWnd, TRUE) && (!TestWF(hWnd, WFICONIC)))
              DrawScrollBar(hWnd, hdc, TRUE);	// Vertical Scroll Bar
	}
    }

  ReleaseDC(hWnd, hdc);

  return(bRetValue);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*	EnableScrollBar()						    */
/*		This function can be used to selectively Enable/Disable     */
/*     the arrows of a scroll bar; It could be used with Windows Scroll     */
/*     bars as well as scroll bar controls;				    */
/*									    */
/*--------------------------------------------------------------------------*/
BOOL API IEnableScrollBar(hWnd, wSBflags, wArrows)

HWND	hWnd;
int	wSBflags;  // Whether it is a Window Scroll Bar; if so, HORZ or VERT?
		   // Possible values are SB_HORZ, SB_VERT, SB_CTL or SB_BOTH
WORD	wArrows;   // Which arrows must be enabled/disabled:
		   // ESB_ENABLE_BOTH  => Enable both arrows.
		   // ESB_DISABLE_LTUP => Disable Left/Up arrow;
		   // ESB_DISABLE_RTDN => DIsable Right/Down arrow;
		   // ESB_DISABLE_BOTH => Disable both the arrows;
{
  WORD  wOldFlags;
  WORD  wEnableWindow;

  if (!CheckHwnd(hWnd))
       return(FALSE);	// Error return;

  if(wSBflags == SB_CTL)
    {
      // Let us assume that we don't have to call EnableWindow
      wEnableWindow = 0;

      wOldFlags = ((PSB)hWnd)->wDisableFlags & SB_DISABLE_MASK;

      // Check if the present state of the arrows is exactly the same
      // as what the caller wants:
      if(wOldFlags == wArrows)
          return(FALSE);	// If so, nothing needs to be done;

      // Check if the caller wants to disable both the arrows
      if(wArrows == ESB_DISABLE_BOTH)
          wEnableWindow = 1;	// Yes! So, disable the whole SB Ctl.
      else
        {
	  // Check if the caller wants to enable both the arrows 
	  if(wArrows == ESB_ENABLE_BOTH)
	    {
	      // We need to enable the SB Ctl only if it was already disabled.
	      if(wOldFlags == ESB_DISABLE_BOTH)
	          wEnableWindow = 2;	// EnableWindow(..,TRUE);
	    }
	  else
	    {
	      // Now, Caller wants to disable only one arrow;
	      // Check if one of the arrows was already disabled and we want
	      // to disable the other;If so, the whole SB Ctl will have to be
	      // disabled; Check if this is the case:
	      if((wOldFlags | wArrows) == ESB_DISABLE_BOTH)
	          wEnableWindow = 1;	// EnableWindow(, FALSE);
	    }
	}
      if(wEnableWindow)
        {
	  // EnableWindow returns old state of the window; We must return
	  // TRUE only if the Old state is different from new state.
	  if(EnableWindow(hWnd, (BOOL)(wEnableWindow - 1)))
	      return(!(TestWF(hWnd, WFDISABLED)));
	  else
	      return(TestWF(hWnd, WFDISABLED)); 
	}
      else
	  return((BOOL)(DWORD)SendMessage(hWnd, SBM_ENABLE_ARROWS, (WPARAM)wArrows, 0L));
    }
  else	// It is a Window Scroll Bar
    return(EnableWndSBArrows(hWnd, wSBflags, wArrows));
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawSize() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR DrawSize(hwnd, hdc, cxFrame, cyFrame, fBorder)

register HWND hwnd;
register HDC  hdc;
int	      cxFrame;
int	      cyFrame;
BOOL	      fBorder;

{
  int	 x;
  int	 y;
  HBRUSH hbrSave;

  x = hwnd->rcWindow.right - hwnd->rcWindow.left - oemInfo.bmUpArrow.cx - cxFrame;
  y = hwnd->rcWindow.bottom - hwnd->rcWindow.top - oemInfo.bmRgArrow.cy - cyFrame;

   UnrealizeObject(sysClrObjects.hbrScrollbar);
  hbrSave = SelectObject(hdc, sysClrObjects.hbrScrollbar);

  if ((hwnd->pcls->atomClassName == atomSysClass[ICLS_SCROLLBAR]) &&
      TestWF(hwnd, WFSIZEBOX))
    {
      PatBlt(hdc, x + cxBorder, y + cyBorder,
              oemInfo.bmUpArrow.cx - cxBorder,
              oemInfo.bmRgArrow.cy - cyBorder, PATCOPY);
    }
  else
    {
      /* If the window does not have a border frame, then the sizebox is
       * to be drawn bigger;
       * Fix for Bug #5410 --SANKAR-- 10-18-89
       */
      PatBlt(hdc, 
		x - cxBorder, 
		y - cyBorder, 
		oemInfo.bmUpArrow.cx + (fBorder ? 0 : sbiVert.cxBorder),
              	oemInfo.bmRgArrow.cy + (fBorder ? 0 : sbiHorz.cyBorder),
		PATCOPY);
    }

  if (hbrSave)
      SelectObject(hdc, hbrSave);

}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SelectColorObjects() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HBRUSH SelectColorObjects(hwnd, hdc, fSelect, wDisabledFlags)

register HWND hwnd;
register HDC  hdc;
BOOL          fSelect;
WORD          wDisabledFlags;

{
   static HBRUSH hbrSave = NULL;
   HBRUSH hbrRet;

   if (fSelect)
   {
      /* Ugly, but must see if it's a scroll bar control */
      BOOL fCtl = (hwnd->pcls->atomClassName == atomSysClass[ICLS_SCROLLBAR]);

      if ((wDisabledFlags & LTUPFLAG) && (wDisabledFlags & RTDNFLAG))
      {
         /*
         ** Scroll Bar is disabled -- if a control, use the parent's background
         ** color; otherwise use the window's background -- if no background
         ** color is found, use the default window background color
         */
         if (fCtl && hwnd->hwndParent)
            hwnd = hwnd->hwndParent;

         if (!(hbrRet = GetBackBrush(hwnd)))
             UnrealizeObject(hbrRet = sysClrObjects.hbrWindow);
      }
      else
      {
        if (!fCtl)
            hbrRet = (HBRUSH)(DWORD)DefWindowProc(hwnd, WM_CTLCOLOR, (WPARAM)hdc, (LPARAM)MAKELONG(hwnd, CTLCOLOR_SCROLLBAR));
	else
	    //#12770 - GetControlBrush sends a WM_CTLCOLOR message to owner/
	    //If the app doesn't process the message, DefWindowProc will always
	    //return the appropriate system brush. If the app. returns an invalid
	    //object, GetControlBrush will call DefWindowProc for the
	    //default brush. Thus hbrRet doesn't need any validation here.

	    hbrRet = GetControlBrush(hwnd, hdc, CTLCOLOR_SCROLLBAR);
      }

      hbrSave = SelectObject(hdc, hbrRet);
   }
   else
   {
      if (hbrSave)
          SelectObject(hdc, hbrSave);
   }

  return(hbrRet);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawThumb2() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void DrawThumb2(hwnd, hdc, hbr, fVert, fFast, posOld, wDisable)

HWND   hwnd;
HDC    hdc;
HBRUSH hbr;
BOOL   fVert;
BOOL   fFast;
int    posOld;
WORD   wDisable;  /* Disabled flags for the scroll bar */

{
  register int *pw;
  register int *pw2;

  if (pxTop >= pxBottom)
      return;

  pw = (int *)&rcSB;
  pw2 = pw + 1;
  if (fVert)
    {
      pw2 = pw;
      pw++;
    }

  if (cmdSB == SB_PAGEUP || cmdSB == SB_PAGEDOWN)
      fFast=FALSE;

  *(pw2+0) = pxLeft + psbiSB->cxBorder;
  *(pw2+2) = pxRight - psbiSB->cxBorder;

#ifdef VISUAL
  if (fFast)
    {
      /* Erase just the old thumb */
      if (pxDownArrow - pxUpArrow < psbiSB->cpxThumb)
	  /* We never drew the old thumb, so we can abort right now */
	  return;

      /* Calculate old thumb position */
      *(pw+0) = MultDiv(posOld - psbiSB->posMin, psbiSB->cpx, psbiSB->posMax - psbiSB->posMin) + psbiSB->pxMin;
      *(pw+2) = *(pw+0) + psbiSB->cpxThumb;

      /* Clip out new thumb position */
      if (*(pw+0) >= pxThumbTop && *(pw+0) < pxThumbBottom)
	  *(pw+0) = pxThumbBottom;
      if (*(pw+2) >= pxThumbTop && *(pw+2) < pxThumbBottom)
	  *(pw+2) = pxThumbTop;

      /* Make sure it fits */
      if (*(pw+0) < pxUpArrow)
	  *(pw+0) = pxUpArrow;
      if (*(pw+2) > pxDownArrow)
	  *(pw+2) = pxDownArrow;
    }
  else
#endif
    {
      /* Erase entire scroll bar */
      *(pw+0) = pxUpArrow;
      *(pw+2) = pxDownArrow;
    }

  FillRect(hdc, &rcSB, hbr);

  // If both scroll bar arrows are disabled, then we should not draw the thumb;
  // So, quit now!
  if((wDisable & LTUPFLAG) && (wDisable & RTDNFLAG))
      return;

  /* Quit now if elevator doesn't fit */
  if (pxDownArrow - pxUpArrow < psbiSB->cpxThumb)
      return;

  /* Draw elevator */
  *(pw+0) = pxThumbTop+psbiSB->cyBorder;
  *(pw+2) = pxThumbBottom-psbiSB->cyBorder;
#ifdef VISUAL
  FillRect(hdc, &rcSB, sysClrObjects.hbrWindow);
#endif
  (*(pw2+0)) -= psbiSB->cxBorder;
  (*(pw2+2)) += psbiSB->cxBorder;
  (*(pw+0)) -= psbiSB->cyBorder;
  (*(pw+2)) += psbiSB->cyBorder;
#ifdef VISUAL
  DrawFrame(hdc, &rcSB, 1, DF_WINDOWFRAME);
#endif

  DrawPushButton(hdc, &rcSB, -1, FALSE, hbrWhite, NULL);

  /* If we're tracking a page scroll, then we've obliterated the hilite.
   * We need to correct the hiliting rectangle, and rehilite it.
   */
  if ((cmdSB == SB_PAGEUP || cmdSB == SB_PAGEDOWN) &&
      hwnd == hwndSBTrack && fTrackVert == fVert)
    {
      pw = (int *)&rcTrack;

      if (fVert)
	  pw++;

      if (cmdSB == SB_PAGEUP)
	  *(pw+2) = pxThumbTop;
      else
	  *(pw+0) = pxThumbBottom;

      if (*(pw+0) < *(pw+2))
	  InvertRect(hdc, &rcTrack);
    }

  SetScrollClean(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  HideShowThumb() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void HideShowThumb(HWND  hwnd, BOOL  fVert, HDC  hdc)

{
  /* If tracking the thumb (cmdSB == SB_THUMBPOSITION)
   * and hwnd is the same as the window being tracked,
   * then invert the thumb frame.
   */
  if (cmdSB == SB_THUMBPOSITION && hwnd == hwndSBTrack && fVert == fVertSB)
      DrawFrame(hdc, (LPRECT)&rcThumb, 1, DF_PATINVERT | DF_GRAY);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawSB2() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

void DrawSB2(hwnd, hdc, fVert, wDisable)

HWND hwnd;
HDC  hdc;
BOOL fVert;
WORD wDisable;

{
  int		cpx;
  int		cpxArrow;
  int		cpyArrow;
  OEMBITMAPINFO *pbm1;
  OEMBITMAPINFO *pbm2;
  register int	*pwX;
  register int	*pwY;
  HBRUSH	hbr;
  HBRUSH	hbrSave;
  int		dxBm1;
  int		dxBm2;
  RECT		rcSBArrowEdges;
  BOOL		fStretched = FALSE;

  cpx = ((pxBottom - pxTop) >> 1) - (fVert ? cyBorder : cxBorder);

  if (cpx > 0)
    {
      hbr = SelectColorObjects(hwnd, hdc, TRUE, wDisable);
      if (cpx > psbiSB->cpxArrow)
	  cpx = psbiSB->cpxArrow;
      pwX = (int *)&rcSB;
      pwY = pwX + 1;
      if (!fVert)
	{
	  pwX = pwY;
	  pwY--;
	}
      *(pwX+0) = pxLeft;
      *(pwY+0) = pxTop;
      *(pwX+2) = pxRight;
      *(pwY+2) = pxBottom;

      rcSBArrowEdges = rcSB;
      hbrSave = SelectObject(hdc, sysClrObjects.hbrWindowText);

      if (fVert)
	{
	  if(wDisable & LTUPFLAG)	// Check if Up arrow is disabled.
	    {
	      /* Pickup the values for Inactive Up Arrow bitmap */
	      pbm1 = &oemInfo.bmUpArrowI;
	      dxBm1 = resInfo.dxUpArrowI;
	    }
	  else
	    {
	      // Enabled Up arrow; So, Use normal Up arrow;
	      pbm1 = &oemInfo.bmUpArrow;
	      dxBm1 = resInfo.dxUpArrow;
	    }
	  if(wDisable & RTDNFLAG)	  // Check if Down arrow is disabled
	    {
	      /* Pickup the values for Inactive Down Arrow bitmap */
	      pbm2 = &oemInfo.bmDnArrowI;
	      dxBm2 = resInfo.dxDnArrowI;
	    }
	  else
	    {
	      // Enabled Down arrow; So, Use normal Down arrow;
	      pbm2 = &oemInfo.bmDnArrow;
	      dxBm2 = resInfo.dxDnArrow;
	    }
	  cpxArrow = rcSB.right - rcSB.left;

          StretchBlt(hdc, rcSB.left, rcSB.top, cpxArrow, cpx,
              hdcBits, dxBm1, 0, pbm1->cx, pbm1->cy, SRCCOPY);
          StretchBlt(hdc,rcSB.left, rcSB.bottom - cpx, cpxArrow, cpx,
              hdcBits, dxBm2, 0, pbm2->cx, pbm2->cy, SRCCOPY);
	  /* Check if the arrow bitmaps are stretched; If so, we may have to
	   * draw a frame around them later; Remember the edge of these bitmaps
	   */
	  if(cpx < pbm1->cy)
	    {
	      fStretched = TRUE;
	      rcSBArrowEdges.top += cpx - cyBorder;
	    }
	}
      else
	{
	  if(wDisable & LTUPFLAG)  // Check if Left arrow is disabled
	    {
	      /* Disabled Left arrow; So, use Inactive arrows */
	      pbm1 = &oemInfo.bmLfArrowI;
	      dxBm1 = resInfo.dxLfArrowI;
	    }
	  else
	    {
	      /* Enabled Left arrow; So, use Normal arrows */
	      pbm1 = &oemInfo.bmLfArrow;
	      dxBm1 = resInfo.dxLfArrow;
	    }
	  if(wDisable & RTDNFLAG)  // Check if Right arrow is disabled
	    {
	      /* Disabled Right arrow; So, use Inactive arrows */
	      pbm2 = &oemInfo.bmRgArrowI;
	      dxBm2 = resInfo.dxRgArrowI;
	    }
	  else
	    {
	      /* Enabled Right arrow; So, use Normal arrows */
	      pbm2 = &oemInfo.bmRgArrow;
	      dxBm2 = resInfo.dxRgArrow;
	    }
	  cpyArrow = rcSB.bottom - rcSB.top;

          StretchBlt(hdc, rcSB.left, rcSB.top, cpx, cpyArrow,
              hdcBits, dxBm1, 0, pbm1->cx, pbm1->cy, SRCCOPY);
          StretchBlt(hdc, rcSB.right - cpx, rcSB.top, cpx, cpyArrow,
              hdcBits, dxBm2, 0, pbm2->cx, pbm2->cy, SRCCOPY);
	  /* Check if the arrow bitmaps are stretched; If so, we may have to
	   * draw a frame around them later; Remember the edge of these bitmaps
	   */
	  if(cpx < pbm1->cx)
	    {
	      fStretched = TRUE;
	      rcSBArrowEdges.left += cpx - cxBorder;
	    }
	}

      SelectObject(hdc, hbrSave);
      DrawFrame(hdc, (LPRECT)&rcSB, 1, DF_WINDOWFRAME);
      DrawThumb2(hwnd, hdc, hbr, fVert, FALSE, 0, wDisable);
      /* When the scrollbar length is small, the arrow bitmaps are shrunk by
       * StretchBlt. They might lose one black line at the end of the bitmaps.
       * The following DrawFrame will ensure that the black line is drawn.
       * Fix for Bug #4594 --SANKAR-- 06/15/91 -- 
       */
      if (fStretched)
          DrawFrame(hdc, &rcSBArrowEdges, 1, DF_WINDOWFRAME);
      SelectColorObjects(hwnd, hdc, FALSE, wDisable);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetSBCaretPos() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void SetSBCaretPos(register PSB psb)

{
  if ((HWND)psb == hwndFocus)
      SetCaretPos((psb->fVert ? pxLeft : pxThumbTop) + (cxBorder << 1),
			 (psb->fVert ? pxThumbTop : pxLeft) + (cyBorder << 1));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CalcSBStuff2() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void CalcSBStuff2(LPRECT    lprc,
                  int       pos, 
                  int       min, 
                  int       max, 
                  BOOL      fVert)

{
  register SBINFO *psbi;
  register int	  cpx;
  int		  ipx;

  if (fVert)
    {
      pxTop    = lprc->top;
      pxBottom = lprc->bottom;
      pxLeft   = lprc->left;
      pxRight  = lprc->right;
      psbi = &sbiVert;
      ipx = cyBorder;
    }
  else
    {
      /* For horiz scroll bars, "left" & "right" are "top" and "bottom",
       * and vice versa.
       */
      pxTop    = lprc->left;
      pxBottom = lprc->right;
      pxLeft   = lprc->top;
      pxRight  = lprc->bottom;
      psbi = &sbiHorz;
      ipx = cxBorder;
    }

  psbiSB       = psbi;
  psbi->pos    = pos;
  psbi->posMin = min;
  psbi->posMax = max;

  cpx = ((pxBottom - pxTop) >> 1) - ipx;
  if (cpx > psbi->cpxArrow)
      cpx = psbi->cpxArrow;

/*  cpx += ipx; */
  psbi->pxMin = pxTop + (cpx - psbi->cyBorder);
  psbi->cpx = pxBottom - (cpx - psbi->cyBorder) - psbi->cpxThumb - psbi->pxMin;
  pxUpArrow = pxTop + cpx;
  pxDownArrow = pxBottom - cpx;
  pxThumbTop = MultDiv(psbi->pos - psbi->posMin, psbi->cpx, psbi->posMax - psbi->posMin) + psbi->pxMin;
  pxThumbBottom = pxThumbTop + psbi->cpxThumb;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SBCtlSetup() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR SBCtlSetup(register PSB psb)

{
  RECT rc;

  GetClientRect((HWND)psb, &rc);
  CalcSBStuff2((LPRECT)&rc, psb->pos, psb->min, psb->max, psb->fVert);

  /* Store the window that these calculations were done for to prevent
   * confusing this data with data for other windows
   */
   psbiSB->nBar      = SB_CTL;
   psbiSB->calcHwnd  = (HWND) psb;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SBWndProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LRESULT CALLBACK SBWndProc(PSB psb, WORD message, WPARAM wParam, LPARAM lParam)
{
  LONG		l;
  int		cx;
  int		cy;
  WORD		cmd;
  int		posOld;
  HDC		hdc;
  RECT		rc;
  BOOL		fSizeReal;
  BOOL		fWasClean;
  HBRUSH	hbrSave;
  BOOL		fSize;
  PAINTSTRUCT	ps;
  register WORD style;
  int		iMaxOld;
  int		iMinOld;

  style = LOBYTE(psb->wnd.style);
  fSize = ((style & SBS_SIZEBOX) != 0);

   switch (message)
   {
      case WM_CREATE:
         rc.right = (rc.left = ((LPCREATESTRUCT)lParam)->x) +
                               ((LPCREATESTRUCT)lParam)->cx;
         rc.bottom = (rc.top = ((LPCREATESTRUCT)lParam)->y) +
                               ((LPCREATESTRUCT)lParam)->cy;
              
         if (!fSize)
           {
             l = (LONG)(((LPCREATESTRUCT)lParam)->lpCreateParams);
             psb->pos = psb->min = LOWORD(l);
             psb->max = HIWORD(l);
             psb->fVert = ((LOBYTE(psb->wnd.style) & SBS_VERT) != 0);
           }

         /*
         ** Initialize it as disabled if the window style indicates so
         */
         if (psb->wnd.style & WS_DISABLED)
             psb->wDisableFlags = SB_DISABLE_MASK;

              if (style & (SBS_TOPALIGN | SBS_BOTTOMALIGN))
              {
                 if (fSize)
                   {
                     if (style & SBS_SIZEBOXBOTTOMRIGHTALIGN)
                       {
                         rc.left = (rc.right - oemInfo.bmUpArrow.cx) + cxBorder;
                         rc.top = (rc.bottom - oemInfo.bmLfArrow.cy) + cyBorder;
                       }
                     rc.right = (rc.left + oemInfo.bmUpArrow.cx) - (cxBorder << 2);
                     rc.bottom = (rc.top + oemInfo.bmLfArrow.cy) - (cyBorder << 2);
                   }
                 else
                   {
                     if (style & SBS_VERT)
                       {
                         if (style & SBS_LEFTALIGN)
                             rc.right = rc.left + oemInfo.bmUpArrow.cx;
                         else
                             rc.left = rc.right - oemInfo.bmUpArrow.cx;
                       }
                     else
                       {
                         if (style & SBS_TOPALIGN)
                             rc.bottom = rc.top + oemInfo.bmLfArrow.cy;
                         else
                             rc.top = rc.bottom - oemInfo.bmLfArrow.cy;
                       }
                   }

                 MoveWindow((HWND)psb, rc.left, rc.top, rc.right - rc.left,
                                       rc.bottom - rc.top, FALSE);
              }
	  break;

      case WM_SETFOCUS:
#ifdef DBCS_IME
	  /* when scrollbar gets focus, IME should be INACTIVE */
#ifdef JAPAN                            // for special IME of Japan, 12-18-91
	  CheckKatanaInstalled((HWND)psb); // detect old Katana
#endif
	  psb->bImeStatus = EnableIME( NULL, FALSE );	// disable IME
#endif
	  cx = (psb->fVert ? psb->wnd.rcWindow.right - psb->wnd.rcWindow.left :
				     rgwSysMet[SM_CXHTHUMB]) - (cxBorder << 2);
	  cy = (psb->fVert ? rgwSysMet[SM_CYVTHUMB] :
          psb->wnd.rcWindow.bottom - psb->wnd.rcWindow.top) - (cyBorder << 2);

	  CreateCaret((HWND)psb, (HBITMAP)1, cx, cy);
	  SBCtlSetup(psb);
	  SetSBCaretPos(psb);
	  ShowCaret((HWND)psb);
	  break;

      case WM_KILLFOCUS:
	  DestroyCaret();
#ifdef DBCS_IME
	/* if button lose focus, IME must be ACTIVE */
	EnableIME( NULL, psb->bImeStatus );
#endif
	  break;

      case WM_ERASEBKGND:
	  /* Do nothing, but don't let DefWndProc() do it either.
	   * It will be erased when its painted.
	   */
	  return((LRESULT)(DWORD)TRUE);

      case WM_PAINT:
	  if ((hdc = (HDC)wParam) == NULL)
	      hdc = BeginPaint((HWND)psb, (LPPAINTSTRUCT)&ps);

	  if (!fSize)
	    {
	      fWasClean = FScrollClean((HWND)psb);
	      SBCtlSetup(psb);
	      DrawSB2((HWND)psb, hdc, psb->fVert, psb->wDisableFlags);

	      /* We can't assume that the entire scrollbar was repainted because
	       * parts may have been clipped out, so we need to preserve the
	       * fact that the scroll bar was dirty.
	       */
	      if (!fWasClean)
		  SetScrollDirty((HWND)psb);
	    }
	  else
	    {
	      fSizeReal = TestWF((HWND)psb, WFSIZEBOX);
	      SetWF((HWND)psb, WFSIZEBOX);
	      DrawSize((HWND)psb, hdc, 0, 0, FALSE);
	      if (!fSizeReal)
		  ClrWF((HWND)psb, WFSIZEBOX);
	    }

	  if (wParam == NULL)
	      EndPaint((HWND)psb, (LPPAINTSTRUCT)&ps);
	  break;

      case WM_GETDLGCODE:
	  return((LRESULT)(DWORD)DLGC_WANTARROWS);

      case WM_LBUTTONDBLCLK:
	  cmd = SC_ZOOM;
	  if (fSize)
	      goto postmsg;
	  /*** FALL THRU ***/

      case WM_LBUTTONDOWN:
	  /* Only the active application is allowed to do
	   * any scroll bar tracking.  This prevents us from
	   * trashing any of the scroll bar tracking globals.
	   */
	  if (HqCurrent() != hqActive)
	      break;

	  if (!fSize)
	    {
	      if (TestWF((HWND)psb, WFTABSTOP))
		  SetFocus((HWND)psb);
	      HideCaret((HWND)psb);
	      SBCtlSetup(psb);

	      /* SBCtlSetup enters SEM_SB, and SBTrackInit leaves it. */
	      SBTrackInit((HWND)psb, lParam, 0);
	    }
	  else
	    {
	      cmd = SC_SIZE;
postmsg:
	      ClientToScreen((HWND)psb, (POINT FAR *)&lParam);

	      /* This test was added to prevent Aldus PageMaker from sizing
	       * its window using the size box in the lower right corner.
	       */
	      if (GetAppVer() == 0x200)
		  break;

	      /* convert HT value into a move value. This is shitty,
	       * but this is purely temporary.
	       */
	      SendMessage(((HWND)psb)->hwndParent, WM_SYSCOMMAND,
			 (WPARAM)(cmd | (HTBOTTOMRIGHT - HTSIZEFIRST + 1)), lParam);
	    }
	  break;

      case WM_KEYUP:
	  switch ((WORD)wParam)
	    {
	      case VK_HOME:
	      case VK_END:
	      case VK_PRIOR:
	      case VK_NEXT:
	      case VK_LEFT:
	      case VK_UP:
	      case VK_RIGHT:
	      case VK_DOWN:
                  /* Send end scroll message when user up clicks on keyboard
		   * scrolling.
		   */
		  DoScroll((HWND)psb, ((HWND)psb)->hwndParent, SB_ENDSCROLL, 0, psb->fVert);
		  break;

	      default:
		  break;
	    }
	  break;

      case WM_KEYDOWN:
	  switch ((WORD)wParam)
	    {
	      WORD code;

	      case VK_HOME:
		  code = SB_TOP;
		  goto KeyScroll;

	      case VK_END:
		  code = SB_BOTTOM;
		  goto KeyScroll;

	      case VK_PRIOR:
		  code = SB_PAGEUP;
		  goto KeyScroll;

	      case VK_NEXT:
		  code = SB_PAGEDOWN;
		  goto KeyScroll;

	      case VK_LEFT:
	      case VK_UP:
		  code = SB_LINEUP;
		  goto KeyScroll;

	      case VK_RIGHT:
	      case VK_DOWN:
		  code = SB_LINEDOWN;
KeyScroll:
		  DoScroll((HWND)psb, ((HWND)psb)->hwndParent, code, 0, psb->fVert);
		  break;

	      default:
		  break;
	    }
	  break;

      case WM_ENABLE:
         return(SendMessage((HWND)psb, SBM_ENABLE_ARROWS,
			 (WPARAM)((BOOL)wParam ? ESB_ENABLE_BOTH : ESB_DISABLE_BOTH), 0L));

      case SBM_ENABLE_ARROWS:
      	// This is used to enable/disable the arrows in a SB ctrl
	      return(MAKELRESULT(EnableSBCtlArrows((HWND)psb, (WORD)wParam), 0));

      case SBM_GETPOS:
	      return (LRESULT)(LONG)psb->pos;

      case SBM_GETRANGE:
	      return(MAKELRESULT(psb->min, psb->max));

        case SBM_SETPOS:
            /* Check if the old pos is same as new pos; If so, don't redraw */
            posOld = psb->pos;
            psb->pos = max(min(wParam, psb->max), psb->min);
            
            fWasClean = FScrollClean((HWND)psb);
            if((posOld == psb->pos) && fWasClean)
                /* No need to redraw -- return previous position*/
                return (LRESULT)(LONG)posOld;

            (BOOL)wParam = LOWORD(lParam);    /* Take the redraw flag */
            goto RedrawSB;

      case SBM_SETRANGE:
         /* Save the old values of Max, Min and Pos */
      	iMaxOld = psb->max;
	      iMinOld = psb->min;
	      posOld = psb->pos;

	      /* Set the new values of Max, Min and Pos */
	      psb->max = HIWORD(lParam);
	      psb->min = LOWORD(lParam);
	      psb->pos = max(min(psb->pos, psb->max), psb->min);

   	   /* We don't have to draw if the thumb continues to be at the Min or
   	   ** Max position before and after SETRANGE; We will draw the
   	   ** thumb if the thumb was anywhere else.
   	   ** Fix for Bug #3377 --01/31/91-- SANKAR --
   	   */
	      if(((posOld == iMinOld) && (psb->pos == psb->min)) ||
	         ((posOld == iMaxOld) && (psb->pos == psb->max)))
	         break;   /* No need to redraw */

	      fWasClean = FALSE;
RedrawSB:
	      SetScrollDirty((HWND)psb);

	      /*  We must set the new position of the caret irrespective of
	      **  whether the window is visible or not;
	      **  Still, this will work only if the app has done a SetScrollPos
	      **  with fRedraw = TRUE; 
	      **  Fix for Bug #5188 --SANKAR-- 10-15-89
	      */
	      if (wParam)
	      {
	         HideCaret((HWND)psb);
	         SBCtlSetup(psb);
	         SetSBCaretPos(psb);
            /** The following ShowCaret() must be done after the DrawThumb2(), otherwise
             ** this caret will be erased by DrawThumb2() resulting in this bug:
             ** Fix for Bug #9263 --SANKAR-- 02-09-90
             **/
            /***********  ShowCaret((HWND)psb);   *******/
	      }

	      if (wParam && FChildVisible((HWND)psb))
	      {
	         hdc = GetWindowDC((HWND)psb);
	         hbrSave = SelectColorObjects((HWND)psb, hdc, TRUE, psb->wDisableFlags);

		 if (message != SBM_SETPOS)
		    HideShowThumb((HWND)psb, psb->fVert, hdc);
	         DrawThumb2((HWND)psb, hdc, hbrSave, psb->fVert, fWasClean, posOld, TestWF((HWND)psb, WFDISABLE));
		 if (message != SBM_SETPOS)
		    HideShowThumb((HWND)psb, psb->fVert, hdc);
	         SelectColorObjects((HWND)psb, hdc, FALSE, psb->wDisableFlags);
	         InternalReleaseDC(hdc);
	      }

	      if (wParam)
	      {
	         /* This ShowCaret() has been moved to this place from above
	         ** Fix for Bug #9263 --SANKAR-- 02-09-90
	         */
		 ShowCaret((HWND)psb);
	      }
   
         /* Return the previous position -- for SetScrollPos */
	 return((LRESULT)(LONG) posOld);

      default:
         return(DefWindowProc((HWND)psb, message, wParam, lParam));
   }

   return(0L);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawThumb() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void DrawThumb(register HWND hwnd,
			   BOOL     fVert, 
			   BOOL     fFast, 
			   int      posOld)

{ 
  HBRUSH       hbr;
  register HDC hdc;
  WORD	       wDisableFlags;

  hdc = (HDC)GetWindowDC(hwnd);
  CalcSBStuff(hwnd, fVert);
  wDisableFlags = GetWndSBDisableFlags(hwnd, fVert);
  hbr = SelectColorObjects(hwnd, hdc, TRUE, wDisableFlags);
#ifdef NEVER
  /* The following inversions are not required; This causes bug while thumb
   * tracking;
   * Fix for Bug #4935 --SANKAR-- 10-03-89;
   */
  HideShowThumb(hwnd, fVert, hdc);
#endif
  DrawThumb2(hwnd, hdc, hbr, fVert, fFast, posOld, GetWndSBDisableFlags(hwnd, fVert));
#ifdef NEVER
  HideShowThumb(hwnd, fVert, hdc);
#endif
  SelectColorObjects(hwnd, hdc, FALSE, wDisableFlags);
  InternalReleaseDC(hdc);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetScrollBar() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int SetScrollBar(register HWND  hwnd,
                 BOOL           fVert, 
                 BOOL           fRange, 
                 int            posMin, 
                 int            posMax, 
                 BOOL           fRedraw)

{
  register int *pw;
  BOOL	       fOldScroll;
  BOOL	       fScroll;
  BOOL	       fWasClean;
  int	       posOld;
  int	       iMinOld = 0;
  int	       iMaxOld = 0;

  posOld = 0;
  fWasClean = FScrollClean(hwnd);
  SetScrollDirty(hwnd);

  fOldScroll = ((fVert ? TestWF(hwnd, WFVSCROLL) : TestWF(hwnd, WFHSCROLL)) ? TRUE : FALSE);

  /* Don't do anything if we're setting position of a nonexistent scroll bar. */
  if (!fRange && !fOldScroll)
      return(0);

  fScroll = (fRange ? posMax != posMin : fOldScroll);

  if (fVert)
    {
      ClrWF(hwnd, WFVSCROLL);
      if (fScroll)
	  SetWF(hwnd, WFVSCROLL);
    }
  else
    {
      ClrWF(hwnd, WFHSCROLL);
      if (fScroll)
	  SetWF(hwnd, WFHSCROLL);
    }

  /*
   * When a visible vertical scrollbar is being made invisible, 
   * we must update the rgwScroll, because rgwScroll will not be released 
   * if the window has a horizontal scroll bar visible; Because rgwScroll is
   * not released, when GetScrollRange() is called for the vert scroll bar,
   * it continues to return the old range values taken from rgwScroll;
   * Fix for Bug #1568 --SANKAR-- 20th Sep, 1989 ---
   */
  pw = hwnd->rgwScroll;

  if(fScroll && (pw == NULL))
      pw = InitPwSB(hwnd);

  if (fScroll || fOldScroll)
    {
      if (pw)
        {
          /*
	   * Since the InitPwSB may also fail, we check pw again otherwise we
	   * will overwrite user's heap.
	   */
          if (fVert)
              pw += 3;
          posOld = pw[0];
          if (fRange)
            {
	      /* Save the old values of Min and Max */
	      iMinOld = pw[1];
	      iMaxOld = pw[2];

              pw[1] = posMin;
              pw[2] = posMax;
              fWasClean=FALSE;
	    }
          else
	      pw[0] = posMin;

          /* Clip pos to posMin, posMax. */
          pw[0] = min(max(pw[0], pw[1]), pw[2]);
       	}
    }

  if (fRedraw)
      fRedraw = IsVisible(hwnd, TRUE);

  if (fOldScroll ^ fScroll)
    {
      if (!(TestWF(hwnd, WFHSCROLL) | TestWF(hwnd, WFVSCROLL)))
	  hwnd->rgwScroll = (int *)LocalFree((HANDLE)(hwnd->rgwScroll));

      RedrawFrame(hwnd);
    }
  else if (fScroll && fRedraw && (fVert ? TestWF(hwnd, WFVPRESENT) : TestWF(hwnd, WFHPRESENT)))
         {
	   /* If we are setting range AND the scroll thumb continues to be
	    * in the Min or Max position before and after SetScrollRange,
	    * we don't have to draw the thumb.
	    * A part of the fix for Bug #3377 --02/01/91-- SANKAR --
	    */
	   if(pw)  /* If pw is valid */
	     {
	       if(fRange)       /* Are we setting the range? */
	         {
		   if (((iMinOld == posOld) && (posMin == pw[0])) || /* Is Thumb in Min Pos? */
	               ((iMaxOld == posOld) && (posMax == pw[0])))  /* Is Thumb in Max Pos? */
	               return(posOld);		/* No need to draw the thumb */
		 }
               /*
                * Removed the optimization for setting the thumb position
                * to the same place since it broke a VB app - 13655.  If
                * it turns out we really need this optimization, then we
                * need to deal with cases where a position is set with
                * fRedraw = FALSE, then set to the same position with
                * fRedraw = TRUE.  We didn't draw at all with the optimization.
                */
	     }
           DrawThumb(hwnd, fVert, fWasClean, posOld);
	 }

  return(posOld);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetScrollPos() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int API ISetScrollPos(hwnd, code, pos, fRedraw)

register HWND hwnd;
int	      code;
register int  pos;
BOOL	      fRedraw;

{
  if (!CheckHwnd(hwnd))
      return(0);

  if (code == SB_CTL)
      return((int)(DWORD)SendMessage(hwnd, SBM_SETPOS, (WPARAM)pos, MAKELPARAM(fRedraw, 0)));
  else
      return(SetScrollBar(hwnd, code, FALSE, pos, pos, fRedraw));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetScrollRange() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API ISetScrollRange(hwnd, code, posMin, posMax, fRedraw)

register HWND hwnd;
register int  code;
int	      posMin;
int	      posMax;
BOOL	      fRedraw;

{
  if (!CheckHwnd(hwnd))
       return;
  
  /* Check if the 'Range'(Max - Min) can be represented by an integer;
   * If not, it is an error;
   * Fix for Bug #1089 -- SANKAR -- 20th Sep, 1989 --.
   */
  if((unsigned int)(posMax - posMin) > 0x7FFF)
      return;

  if (code == SB_CTL)
    SendMessage(hwnd, SBM_SETRANGE, (WPARAM)fRedraw, MAKELPARAM(posMin, posMax));
  else
    SetScrollBar(hwnd, code, TRUE, posMin, posMax, fRedraw);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CalcSBStuff() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR CalcSBStuff(hwnd, fVert)

register HWND hwnd;
BOOL	      fVert;

{
  RECT	       rcT;
  register int *pw;
  int	       cxFrame;
  int	       cyFrame;

  cxFrame = 0;
  cyFrame = 0;
  if (TestWF(hwnd, WFSIZEBOX))
    {
      cxFrame = cxSzBorder;
      cyFrame = cySzBorder;
    }

  pw = hwnd->rgwScroll;
  if (fVert)
      pw += 3;

  GetWindowRect(hwnd, &rcT);
  OffsetRect(&rcT, -hwnd->rcWindow.left, -hwnd->rcWindow.top);

  if (fVert)
    {
      if ((hwnd->rcClient.top - hwnd->rcWindow.top) != 0)
	  rcT.top += (hwnd->rcClient.top - hwnd->rcWindow.top - cyBorder);

      rcT.bottom -= ((TestWF(hwnd, WFHSCROLL) && TestWF(hwnd, WFHPRESENT)) ? oemInfo.bmRgArrow.cy + cyFrame - cyBorder : cyFrame);
      rcT.right -= cxFrame;
      rcT.left = rcT.right - oemInfo.bmUpArrow.cx;
    }
  else
    {
      rcT.bottom -= cyFrame;
      rcT.top = rcT.bottom - oemInfo.bmRgArrow.cy;
      rcT.left += cxFrame;
      rcT.right -= (TestWF(hwnd, WFVSCROLL) ? oemInfo.bmUpArrow.cx + cxFrame - cxBorder : cxFrame);
    }

  CalcSBStuff2((LPRECT)&rcT, pw[0], pw[1], pw[2], fVert);

   /*
   ** Store the window that these calculations were done for
   ** to prevent confusing this data with data for other windows
   */
   psbiSB->nBar      = (fVert) ? SB_VERT : SB_HORZ;
   psbiSB->calcHwnd  = hwnd;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawScrollBar() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR DrawScrollBar(hwnd, hdc, fVert)

register HWND hwnd;
HDC	      hdc;
BOOL	      fVert;

{
  CalcSBStuff(hwnd, fVert);
  DrawSB2(hwnd, hdc, fVert, GetWndSBDisableFlags(hwnd, fVert));
}


