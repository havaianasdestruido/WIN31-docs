/****************************************************************************/
/*									    */
/*  STATCTL.C -								    */
/*									    */
/*	Static Dialog Controls Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"

void DrawDlgIcon(HDC, HBRUSH, HICON, int, int, int, int);

BOOL NEAR _fastcall IsTextStaticCtrl(HWND hwnd)
/* effects: Returns TRUE if this static text control contains text. For
 * example, the greyframe, whiteframe etc don't have text.
 */
{
  register WORD style;

  style = (WORD)(LOBYTE(hwnd->style) & ~SS_NOPREFIX);
  if (style < SS_ICON || style == SS_SIMPLE || style == SS_LEFTNOWORDWRAP)
      return(TRUE);

  return(FALSE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ClipStaticCtlDC() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
VOID ClipStaticCtlDC(HWND hwnd, register HDC hdc)

/* effects: This procedure clips the dc for static control items.  This is
 * since we are using parent dcs for the control.  
 */
{
   RECT rectClient;

   GetClientRect(hwnd, &rectClient);
   IntersectClipRect(hdc,
                     rectClient.left, rectClient.top,
		     rectClient.right, rectClient.bottom);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  StaticPrint() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL CALLBACK StaticPrint(HDC hdc, LPRECT lprc, HWND hwnd)

{
  WORD	style;
  LPSTR lpszName;
  DWORD oldTextColor;

  if (!hwnd->hName)
      return (TRUE);

#ifndef PMODE
  if (!(WinFlags & WF_PMODE))
      GlobalLock(hWinAtom);
#endif


  lpszName = TextPointer(hwnd->hName);
  
  if ((LOBYTE(hwnd->style) & ~SS_NOPREFIX) == SS_LEFTNOWORDWRAP)
      style = DT_NOCLIP | DT_EXPANDTABS;
  else
    {
      style = DT_NOCLIP | DT_WORDBREAK | DT_EXPANDTABS;
      style |= ((LOBYTE(hwnd->style) & ~SS_NOPREFIX) - SS_LEFT);
    }

  if (LOBYTE(hwnd->style) & SS_NOPREFIX)
      style |= DT_NOPREFIX;

  if (TestWF(hwnd, WFDISABLED) && sysColors.clrGrayText)
      oldTextColor = SetTextColor(hdc, sysColors.clrGrayText);

  DrawText(hdc, lpszName, -1, lprc, style);

  if (TestWF(hwnd, WFDISABLED) && sysColors.clrGrayText)
      SetTextColor(hdc, oldTextColor);

#ifndef PMODE
  if (!(WinFlags & WF_PMODE))
      GlobalUnlock(hWinAtom);
#endif

  return(TRUE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GrayStaticPrint() -                                                     */
/*									    */
/*--------------------------------------------------------------------------*/

/* This function is the target of the GrayString() callback */

BOOL CALLBACK GrayStaticPrint(hdc, lprc, hwnd)

register HDC  hdc;
LPRECT	      lprc;
HWND          hwnd;

{
  register HFONT    hOldFont = NULL;

  if (((PSTAT)hwnd)->hFont)
      /*
       * If the user has done a WM_SETFONT, then use his font for the 
       * graystring.
       */
      hOldFont = SelectObject(hdc, ((PSTAT)hwnd)->hFont);

  StaticPrint(hdc, lprc, hwnd);

  if (hOldFont)
      SelectObject(hdc, hOldFont);

  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  StaticPaint() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void StaticPaint(HWND hwnd, HDC hdc)

{
  RECT	 rc;
  WORD	 cmd;
  WORD	 style;
  HBRUSH hbr;
  HBRUSH hbrSave;
  HBRUSH hbrControl;
  HANDLE hFontOld=NULL;

  /* If we are hidden, don't paint. */
  if (!FChildVisible(hwnd) || !TestWF(hwnd, WFVISIBLE))
      return;

  style = (WORD)(LOBYTE(hwnd->style) & ~SS_NOPREFIX);
  GetClientRect(hwnd, &rc);
  
  if (IsTextStaticCtrl(hwnd) &&
      ((PSTAT)hwnd)->hFont != NULL)
      /* If this is an icon, don't select in a font. The hFont value is used
       * as a flag to tell us if this is a user supplied icon or an icon
       * extracted from a resource which we must free when we destroy this
       * control. 
       */
      hFontOld = SelectObject(hdc, ((PSTAT)hwnd)->hFont);

  /* Send WM_CTLCOLOR to all statics (even frames) for 1.03 compatibility. */
  SetBkMode(hdc, OPAQUE);
  if (style != SS_SIMPLE)
      hbrControl = GetControlBrush(hwnd, hdc, CTLCOLOR_STATIC);

  switch (style)
    {
      case SS_ICON:
      case SS_LEFT:
      case SS_CENTER:
      case SS_RIGHT:
      case SS_LEFTNOWORDWRAP:
	  PaintRect(hwnd->hwndParent, hwnd, hdc, hbrControl, (LPRECT)&rc);
  	  UnrealizeObject(hbrControl);
	  hbrSave = SelectObject(hdc, hbrControl);
	  if (style == SS_ICON)
	    {
              /*  The following change is done because, of two reasons:
                  1. GrayString creates a monochrome bitmap; But Icons can 
		     be in color
                  2. using DrawIcon() is more straight forward than 
                     GrayString() for icons */

	      /* DrawIcon() is called instead of DrawDlgIcon();
	       * Fix for Bug #5411 --SANKAR-- 10-18-89
	       */
	      if (((PSTAT)hwnd)->hIcon)
		  DrawIcon(hdc, 0, 0, ((PSTAT)hwnd)->hIcon);
	    }
	  else
	    {
	      if (hwnd->hName)
		{
		  if (TestWF(hwnd, WFDISABLED) && !sysColors.clrGrayText)
		    {
		      IGrayString(hdc,
				 NULL,
				 (GRAYSTRINGPROC)GrayStaticPrint,
				 (LPARAM)(LPRECT)&rc,
				 (int)hwnd, 0, 0,
				 rc.right-rc.left, rc.bottom-rc.top);
		    }
		  else
		      StaticPrint(hdc, (LPRECT)&rc, hwnd);

		}

	    }
          if (hbrSave)
              SelectObject(hdc, hbrSave);
	  break;

      case SS_SIMPLE:
	{
	  LPSTR lpName;

	  /* The "Simple" style assumes everything, including the following:
	   *	 1. The Text exists and fits on one line.
	   *	 2. The Static item is always enabled.
	   *	 3. The Static item is never changed to be a shorter string.
	   *	 4. The Parent never responds to the CTLCOLOR message
	   */
	  if (!hwnd->hName)
              lpName = szNullString;
          else
	      lpName = TextPointer(hwnd->hName);

	  SetBkColor(hdc, sysColors.clrWindow);
	  SetTextColor(hdc, sysColors.clrWindowText);

          if (LOBYTE(hwnd->style) & SS_NOPREFIX)
            {
              /* If this is a no prefix simple static text control, use
	       * ExtTextOut for speed and to prevent flicker. Thus, you can
	       * change a simple no prefix static control without causing
	       * flicker.
	       */
              // GetClientRect(hwnd, &rc); This is set at top of proc
              ExtTextOut(hdc, 0, 0, ETO_OPAQUE | ETO_CLIPPED, 
                         &rc, lpName, lstrlen(lpName), 0L);
            }
          else
   	      PSMTextOut(hdc, 0, 0, lpName, lstrlen(lpName));
	  break;
	}

      case SS_BLACKFRAME:
	  cmd = DF_WINDOWFRAME;
	  goto StatFrame;

      case SS_GRAYFRAME:
	  cmd = DF_BACKGROUND;
	  goto StatFrame;

      case SS_WHITEFRAME:
	  cmd = DF_WINDOW;
StatFrame:
	  DrawFrame(hdc, &rc, 1, cmd);
	  break;

      case SS_BLACKRECT:
	  hbr = sysClrObjects.hbrWindowFrame;
	  goto StatRect;

      case SS_GRAYRECT:
	  hbr = sysClrObjects.hbrDesktop;
	  goto StatRect;

      case SS_WHITERECT:
	  hbr = sysClrObjects.hbrWindow;
StatRect:
          PaintRect(hwnd->hwndParent, hwnd, hdc, hbr, (LPRECT)&rc);
    }


  if (IsTextStaticCtrl(hwnd) && ((PSTAT)hwnd)->hFont != NULL && hFontOld)
      /* If this is an icon, don't select in a font. The hFont value is used
       * as a flag to tell us if this is a user supplied icon or an icon
       * extracted from a resource which we must free when we destroy this
       * control. 
       */
      SelectObject(hdc, hFontOld);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  StaticWndProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LRESULT CALLBACK StaticWndProc(HWND hwnd, WORD message, WPARAM wParam, LPARAM lParam)
{
  HDC		hdc;
  PAINTSTRUCT	ps;
  register WORD style;

  /* Ignore the SS_NOPREFIX style bit. */
  style = (WORD)(LOBYTE(hwnd->style) & ~SS_NOPREFIX);

  switch (message)
    {
      case STM_SETICON:
          if (style == SS_ICON)
            {
              /* HACK: Set this value to 1 so that we know that the user gave
	       * us an icon and we shouldn't free it when we destroy this
	       * window. Since icons don't have fonts associated with them, we
	       * don't have to worry about this value changing.  
	       */
	      ((PSTAT)hwnd)->hFont = (HFONT)1;
	      /* The app is trying to change the icon for this. Save old icon
	       * in hdc so we can return it.
	       */
	      hdc = (HDC)((PSTAT)hwnd)->hIcon;
              ((PSTAT)hwnd)->hIcon = (HICON)wParam;
	      
              SetWindowPos(hwnd, NULL, 0, 0,
                           oemInfo.cxIcon, oemInfo.cyIcon,
                           SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
	      /* Invalidate the rect so that the new icon is redrawn. */
              if (TestWF(hwnd,WFVISIBLE))
   	          InvalidateRect(hwnd, (LPRECT)NULL, TRUE);

              /* Return old icon */
	      return((LRESULT)(DWORD)(WORD)hdc);
            }
          /* Error, not a icon static control 
	   */
          return(0L);
          break;

      case STM_GETICON:
          if (style == SS_ICON)
	      return((LRESULT)(DWORD)(WORD)((PSTAT)hwnd)->hIcon);

          return(0L);
          break;

      case WM_ERASEBKGND:
	  /* The control will be erased in StaticPaint(). */
	  return((LRESULT)(LONG)TRUE);

      case WM_PAINT:
	  if ((hdc = (HDC)wParam) == NULL)
            {
	      hdc = BeginPaint(hwnd, (PAINTSTRUCT FAR *)&ps);
              ClipStaticCtlDC(hwnd,hdc);
            }

	  StaticPaint(hwnd, hdc);

	  if (wParam == NULL)
	      EndPaint(hwnd, (PAINTSTRUCT FAR *)&ps);
	  break;

      case WM_CREATE:
	  if (style == SS_ICON)
	    {
	      LPCSTR lpsz = ((LPCREATESTRUCT)lParam)->lpszName;
	      if (lpsz && *lpsz)
		{
		  /* Only try to load the icon if the string is non null. */
   	          if (*(BYTE FAR *)lpsz == 0xFF)
		      lpsz = MAKEINTRESOURCE(*((WORD FAR *)(lpsz + 1)));

                  /* Load the icon.  If it can't be found in the app, try
                   * the display driver (for predefined icons).
                   */
                  if (lpsz && 
                      (((PSTAT)hwnd)->hIcon = 
			 LoadIcon(hwnd->hInstance, lpsz)) == NULL)
                      ((PSTAT)hwnd)->hIcon = LoadIcon(NULL, lpsz);

	          /* Size the window to be the size of the icon. */
	          MoveWindow(hwnd,
			     ((LPCREATESTRUCT)lParam)->x,
			     ((LPCREATESTRUCT)lParam)->y,
			     oemInfo.cxIcon, oemInfo.cyIcon,
			     FALSE);
		}
              else
                  ((PSTAT)hwnd)->hIcon = NULL;
	    }
	  break;

      case WM_DESTROY:
	  if (style == SS_ICON && 
              ((PSTAT)hwnd)->hIcon &&
              !((PSTAT)hwnd)->hFont)
              /* Only free the icon resource if it is non zero and if it
                 wasn't set by the app (as indicated by a nonzero hFont 
                 value. */
	      FreeResource(((PSTAT)hwnd)->hIcon);
	  break;

      case WM_NCCREATE:
	  if (IsTextStaticCtrl(hwnd))
              /* Let user store text in the ctrl. 
	       */
	      goto CallDWP;
	  return((LRESULT)(LONG)TRUE);

      case WM_NCHITTEST:
	  return((LRESULT)(LONG)-1);

      case WM_SETTEXT:
#ifdef DISABLE
          if (style == SS_ICON)
            {
              /* HACK: Set this value to 1 so that we know that the user gave
	       * us an icon and we shouldn't free it when we destroy this
	       * window. Since icons don't have fonts associated with them, we
	       * don't have to worry about this value changing.  
	       */
	      ((PSTAT)hwnd)->hFont = (HFONT)1;
	      /* The app is trying to change the icon for this */
	      ((PSTAT)hwnd)->hIcon = (HICON)LOWORD(lParam);
	      
              SetWindowPos(hwnd, NULL, 0, 0,
                           oemInfo.cxIcon, oemInfo.cyIcon,
                           SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
	      /* Invalidate the rect so that the new icon is redrawn. */
              if (TestWF(hwnd,WFVISIBLE))
   	          InvalidateRect(hwnd, (LPRECT)NULL, TRUE);
              break;
            }
#endif

	  if (IsTextStaticCtrl(hwnd))
	    {
	      DefSetText(hwnd, (LPSTR)lParam);

StaticEnablePaint:
	      if (FChildVisible(hwnd))
		{
		  hdc = GetDC(hwnd);
                  ClipStaticCtlDC(hwnd, hdc);
		  StaticPaint(hwnd, hdc);
		  ReleaseDC(hwnd, hdc);
		}
	    }
	  break;

      case WM_ENABLE:
          goto StaticEnablePaint;
	  
      case WM_GETDLGCODE:
	  return((LRESULT)(LONG)DLGC_STATIC);

      case WM_SETFONT:
          /* wParam - handle to the font 
             lParam - if true, redraw else don't */
          if (IsTextStaticCtrl(hwnd))
            {
              ((PSTAT)hwnd)->hFont = (HANDLE)wParam;
              if (lParam)
                {
                  InvalidateRect(hwnd, NULL, TRUE);
                  UpdateWindow31(hwnd);
                }
            }
          break;

      case WM_GETFONT:
          if (IsTextStaticCtrl(hwnd))
	      return((LRESULT)(DWORD)(WORD)((PSTAT)hwnd)->hFont);
          break;


      case WM_GETTEXT:
#ifdef DISABLE
          if (style == SS_ICON && ((PSTAT)hwnd)->hFont)
            {
              /* If the app set the icon, then return it to him if he asks for
	       * it. 
	       */
              *((HICON FAR *)lParam) = ((PSTAT)hwnd)->hIcon;
              /* The size is 2 bytes. */
	      return((LRESULT)(DWORD)2);
            }
#endif
          /* Else defwindowproc */
          goto CallDWP;

      case WM_NCDESTROY:
	  if (IsTextStaticCtrl(hwnd))
              goto CallDWP;
          /* else */
          break;

      case WM_GETTEXTLENGTH:
#ifdef DISABLE
          if (style == SS_ICON && ((PSTAT)hwnd)->hFont)
              /* If the app set the icon, then return its size to him if he
	       * asks for it. 
	       */
	      return((LRESULT)(DWORD)2);
#endif
	  if (!IsTextStaticCtrl(hwnd))
	      break;
	  /*** FALL THRU ***/

      default:
CallDWP:
	  return(DefWindowProc(hwnd, message, wParam, lParam));
    }

  return(0L);
}
