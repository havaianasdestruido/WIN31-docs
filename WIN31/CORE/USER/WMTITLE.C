/****************************************************************************/
/*									    */
/*  WMTITLE.C								    */
/*									    */
/*	Title Window Routines						    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"

#define CCHTITLEMAX 80

BOOL FAR PASCAL PaintIconTitle(HWND hwnd,
                               HDC  hdc,
                               BOOL fActive,
                               BOOL fEraseBkgnd,
                               BOOL fPaint)

/* effects: Paints the icon title window 
 */

{
  HBRUSH   hbr;
  DWORD	   bkcolor, txtcolor;
  LOGBRUSH logbrush;
  char	   szTitle[CCHTITLEMAX];
  WORD	   cch;
  RECT     rc;

  /* fill the background with the closest solid color of its parent's
   * window.
   */
  if (fActive)
    {
      hbr = sysClrObjects.hbrActiveCaption;
      txtcolor = sysColors.clrCaptionText;
    }
  else
    {
      if (TestWF(hwnd, WFCHILD))
	{
	  if ((hbr = GetBackBrush(hwnd->hwndParent)) == NULL)
	      hbr = sysClrObjects.hbrAppWorkspace;
	}
      else
	{
	  hbr = sysClrObjects.hbrDesktop;
	}

      GetObject(hbr, sizeof(LOGBRUSH), (LPSTR)&logbrush);
      bkcolor = logbrush.lbColor;
      if ((WORD)(GetRValue(bkcolor) + 
		 GetGValue(bkcolor) + 
		 GetBValue(bkcolor)) > (3 * 0x7f))
	  txtcolor = 0L;
      else
	  txtcolor = 0xffffff;
    }

  if (fEraseBkgnd)
      FillWindow(hwnd->hwndParent, hwnd, hdc, hbr);

  if (fPaint)
    {
      if (fInAltTab)
	  cch = TextCopy(hwnd->hwndOwner->hName,szTitle,sizeof(szTitle));
      else
	  cch = GetWindowText(hwnd->hwndOwner,szTitle,sizeof(szTitle));

      /* We have to Validate the Window because Intermission destroys 
       * its window during the above call.
       * A Part of the fix for Bug #14105 -- SANKAR -- 11/02/91 --
       */
      if(!IsWindow(hwnd))
          return(FALSE);

      SetTextColor(hdc, txtcolor);
      SelectObject(hdc, hIconTitleFont);
      SetBkMode(hdc, TRANSPARENT);
      GetClientRect(hwnd, &rc);
      
      /* The width of the rectangle is bigger by 3*cxBorder than the width
       * calculated using DT_CALCRECT; The idea is to have a nice border 
       * around it. But, because the width is more, more words can be
       * accomodated in the width leaving a blank line at the end in some 
       * cases. This causes the problem.
       * A Part of the Fix for Bug #8947 -- SANKAR -- 08/30/91 --
       */
      rc.left += cxBorder;
      rc.right -= 2*cxBorder;
      DrawText(hdc, szTitle, cch, &rc, 
	       DT_CENTER | DT_WORDBREAK | DT_NOPREFIX | 
               (fIconTitleWrap ? 0 : DT_SINGLELINE));
#if 0
      TextOut(hdc, cxBorder, cyBorder,
		(LPSTR)szTitle,cch);
#endif
    }
  return(TRUE);  /* Success */
}



HWND NEAR PASCAL CreateIconTitle(HWND hwnd)
/* effects:  creates title window for a minimized window 
 */
{
  register HWND hwndTitle;

  if (TestWF(hwnd, WFCHILD))
    {
      if (hwndTitle = CreateWindowEx(WS_EX_NOPARENTNOTIFY,
		   (LPSTR)MAKEINTATOM(ICONTITLECLASS),
		   (LPSTR)NULL,
		   WS_CHILD | WS_CLIPSIBLINGS,
		   0, 0, 1, 1,
		   hwnd->hwndParent, NULL, hwnd->hInstance, (LPSTR)NULL))

	  hwndTitle->hwndOwner = hwnd;
    }
  else
    {
      hwndTitle = CreateWindowEx((DWORD)0,
		  (LPSTR)MAKEINTATOM(ICONTITLECLASS),
		  (LPSTR)NULL,
		  WS_POPUP,
		  0, 0, 1, 1,
		  hwnd, NULL, hwnd->hInstance, (LPSTR)NULL);
    }


  if (hwndTitle)
    {
      /* make sure the title uses the same message queue as the window it is
       * a title for 
       */
      hwndTitle->hq = hwnd->hq;
      if (TestWF(hwnd, WFDISABLE))
	  /* If owner is disabled, then disable the title window also.
	   */
	  SetWF(hwndTitle, WFDISABLE);
    }

  return(hwndTitle);
}


DWORD FAR PASCAL GetIconTitleSize(HWND hwnd)
/* effects: Returns the extent of the title window needed for the window
 * specified.  X extent is in low word and Y extent in high word.  
 */
{
  HDC hdc;
  char szTitle[CCHTITLEMAX];
  RECT rc;
  int  len;
  int  lenspace;

  GetWindowText(hwnd,szTitle,CCHTITLEMAX);

  hdc = GetScreenDC();
  SelectObject(hdc, hIconTitleFont);

  GetClientRect(hwnd, &rc);
  rc.right = rgwSysMet[SM_CXICONSPACING]-cxBorder*2;
  rc.bottom = rc.top+2;
  len = lstrlen(szTitle);

  if (len)
    {
      /* Strip spaces off the end of titles so that it isn't included in the
       * icon title otherwise we end up with larger titles than needed on some
       * apps.
       */
      lenspace = len-1;
      while (lenspace && szTitle[lenspace] == ' ')
        {
          len--;
          szTitle[len]=0;
          lenspace--;
        }
      /* Because the "rc" will be used to display text later with DT_CENTER,
       * DT_CENTER is included here as a part of the format.
       * A part of the fix for Bug #11617 -- SANKAR -- 08/22/91 --
       */
      DrawText(hdc, szTitle, len, &rc, 
	       DT_CENTER | DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX |
               (fIconTitleWrap ? 0 : DT_SINGLELINE));
    }
  else
    {
      rc.bottom = rc.top+HIWORD(GetTextExtent(hdc, szOneChar, 1));
    }


  InternalReleaseDC(hdc);

  return(MAKELONG(rc.right-rc.left,rc.bottom-rc.top));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  PositionIconTitle() -						    */
/*									    */
/*--------------------------------------------------------------------------*/
void FAR PASCAL PositionIconTitle(HWND hwnd, CHECKPOINT * pcp, LPRECT lprc)
{
  register int x,y;
  int          cx,cy;
  DWORD        extent;

  if (hwnd)
    {
      x = hwnd->hwndOwner->rcWindow.left - hwnd->hwndParent->rcClient.left;
      y = hwnd->hwndOwner->rcWindow.top - hwnd->hwndParent->rcClient.top;
    }
  else
    {
      x = pcp->ptMin.x;
      y = pcp->ptMin.y;
      hwnd = pcp->hwndTitle;

      if (!hwnd)
	  /* If no icon title, there's nothing we can do. Just return. This
	   * can happen in low memory. 
	   */
	  return;
    }



  extent = GetIconTitleSize(hwnd->hwndOwner);

  x += (rgptMinMax[0].x >> 1) - LOWORD(extent)/2 - cxBorder*2;
  y += rgptMinMax[0].y;

  cx = LOWORD(extent) + 4*cxBorder;

  cy = HIWORD(extent);


  lprc->left = x;
  lprc->top = y;
  lprc->right = cx;			/* second point is extent... */
  lprc->bottom = cy;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TitleWndProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LRESULT CALLBACK TitleWndProc(HWND hwnd, WORD message, WPARAM wParam, LPARAM lParam)
{
  BOOL	      fActive;
  RECT	      rcClient;

  switch (message)
    {

      case WM_ACTIVATE:
	  if (wParam)
	      SetActiveWindow(hwnd->hwndOwner);
	  break;

      case WM_CLOSE:
	  break;

      case WM_ERASEBKGND:
	  if (TestwndChild(hwnd->hwndOwner))
	      fActive = (BOOL)(DWORD)SendMessage(hwnd->hwndOwner,
                                          WM_ISACTIVEICON, 0, 0L);
	  else
	      fActive = (hwnd->hwndOwner == hwndActive);

	  if(PaintIconTitle(hwnd, (HDC)wParam, fActive, TRUE, TRUE))
	    {
	      // We do all our painting in handling this message:
	      // validate our window so we don't get the WM_PAINT message.
	      //
	      ValidateRect(hwnd, NULL);
	    }
	  return (LRESULT)(LONG)TRUE;

      case WM_SHOWWINDOW:
	  if ((BOOL)wParam != 0)
	    {
              HWND hwndAfter;
              WORD flags = SWP_NOACTIVATE | SWP_NOZORDER;

              // Position this window immediately above its owner.
              // Since the Z-ordering of top-level icon windows is
              // handled automatically by ZOrderByOwner(), we only
              // do this for child windows.
              //
              hwndAfter = NULL;
              if (hwnd->hwndParent != hwndDesktop)
                {
                  hwndAfter = GetWindow(hwnd->hwndOwner, GW_HWNDPREV);
                  if (hwndAfter != hwnd)
                      flags &= ~SWP_NOZORDER;
                }

	      PositionIconTitle(hwnd, NULL, &rcClient);

              SetWindowPos(hwnd, hwndAfter,
  		           rcClient.left,
		           rcClient.top,
		           rcClient.right,
		           rcClient.bottom,
                           flags);
            }
          break;

      case WM_NCHITTEST:
	  return((LRESULT)(LONG)HTCAPTION);

      case WM_NCLBUTTONDOWN:
      case WM_NCLBUTTONDBLCLK:
      case WM_NCLBUTTONUP:
      case WM_NCMOUSEMOVE:
	  return(SendMessage(hwnd->hwndOwner, message, wParam, lParam));
	  break;


      default:
	  return(DefWindowProc(hwnd, message, wParam, lParam));
    }

  return(0L);
}


void FAR PASCAL RedrawIconTitle(HWND hwnd)
{
  CHECKPOINT    *pcp;

  if ((pcp = (CHECKPOINT *)InternalGetProp(hwnd, PROP_CHECKPOINT, 
                                             INTERNAL_PROP)) != NULL)
    {
      if (pcp->hwndTitle)
        {
          // Force the title window to bring itself to the top if needed.
          //
          SendMessage(pcp->hwndTitle, WM_SHOWWINDOW, (WPARAM)1, 0L);
          InvalidateRect(pcp->hwndTitle, NULL, TRUE);
        }
    }
}

void FAR PASCAL ShowIconTitle(HWND hwnd, BOOL fShow)
{
  CHECKPOINT *pcp;
  HWND        hwndPrev;
  register HWND hwndTitle;

    if ((pcp = (CHECKPOINT *)InternalGetProp(hwnd, PROP_CHECKPOINT, 
                                             INTERNAL_PROP)) != NULL)
      {
        if (!(hwndTitle = pcp->hwndTitle))
            hwndTitle = pcp->hwndTitle = CreateIconTitle(hwnd);

        if (hwndTitle != NULL)
          {
            if (fShow)
              {
		/* tell the title window to position itself
		 */
		SendMessage(hwndTitle, WM_SHOWWINDOW, (WPARAM)1, 0L);

                if ((hwndPrev = GetWindow(hwnd, GW_HWNDPREV)) != hwndTitle)
                  {
                    SetWindowPos(hwndTitle, hwndPrev, 0, 0, 0, 0,
                        SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOMOVE);
                  }
                else
                  {
                    SetWindowPos(hwndTitle, NULL, 0, 0, 0, 0,
                        SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE |
                        SWP_NOZORDER);
                  }
              }
	    else
                ShowWindow(hwndTitle, SW_HIDE);
	  }
      }
}

void FAR PASCAL DisplayIconicWindow(HWND hwnd, BOOL fActivate, BOOL fShow)
{
    register WORD swpf = SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER;

    if (fShow)
        if (fActivate)
            swpf |= SWP_SHOWWINDOW;
        else
            swpf |= SWP_SHOWWINDOW | SWP_NOACTIVATE;
    else
        swpf |= SWP_HIDEWINDOW | SWP_NOACTIVATE;

    SetWindowPos(hwnd, 0, 0, 0, 0, 0, swpf);
    ShowIconTitle(hwnd, fShow);
}
