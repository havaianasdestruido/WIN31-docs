/****************************************************************************/
/*									    */
/*  WMNCHIT.C								    */
/*									    */
/*	Non-Client Window Hit Testing Routine				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  FindNCHit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL FindNCHit(HWND hwnd, LONG lPt)

{
  POINT 	pt;
  register int	x;
  register int	y;
  int		wTop;
  BOOL		fMin;
  BOOL		fMax;
  RECT		rcWindow;
  RECT		rcClient;
  BOOL          fFramedDialogBox;  

  x = pt.x = MAKEPOINT(lPt).x;
  y = pt.y = MAKEPOINT(lPt).y;

  /* If the window is minimized and iconic, return HTCAPTION. */
  if (TestWF(hwnd, WFMINIMIZED))
      return(HTCAPTION);

  /* Are we dealing with a framed dialog box */
  fFramedDialogBox = 
      ((TestWF(hwnd, WFBORDERMASK) == (BYTE)LOBYTE(WFDLGFRAME)) ||
       (TestWF(hwnd, WEFDLGMODALFRAME)));
	      
  /* Get Client and Window rects in screen coordinates. */
  InternalGetClientRect(hwnd, (LPRECT)&rcClient);

  if (PtInRect((LPRECT)&rcClient, pt))
      return(HTCLIENT);

  GetWindowRect(hwnd, (LPRECT)&rcWindow);

  /* Does the window have a frame? */
  if (TestWF(hwnd, WFSIZEBOX))
    {
      /* Are we touching the frame? */
      InflateRect((LPRECT)&rcWindow, -cxSzBorderPlus1, -cySzBorderPlus1);

      if (!PtInRect((LPRECT)&rcWindow, pt))
	{
	  /* We're somewhere on the window frame. */
	  if (y >= rcWindow.bottom)
	    {
	      if (x <= rcWindow.left + cxSize)
		  return(HTBOTTOMLEFT);
	      if (x >= rcWindow.right - cxSize)
		  return(HTBOTTOMRIGHT);
	      return(HTBOTTOM);
	    }
	  else if (y <= rcWindow.top)
	    {
	      if (x <= rcWindow.left + cxSize)
		  return(HTTOPLEFT);
	      if (x >= rcWindow.right - cxSize)
		  return(HTTOPRIGHT);
	      return(HTTOP);
	    }
	  else if (x <= rcWindow.left)
	    {
	      if (y <= rcWindow.top + cySize)
		  return(HTTOPLEFT);
	      if (y >= rcWindow.bottom - cySize)
		  return(HTBOTTOMLEFT);
	      return(HTLEFT);
	    }
	  else
	    {
	      if (y <= rcWindow.top + cySize)
		  return(HTTOPRIGHT);
	      if (y >= rcWindow.bottom - cySize)
		  return(HTBOTTOMRIGHT);
	      return(HTRIGHT);
	    }
	}
    }

   if (fFramedDialogBox)
   {
      /*
      ** This is a framed dialog box. We need to shrink down the window rect
	   ** so that we ignore the frame when dealing with hit testing in the
      ** non client area.
      */
      InflateRect((LPRECT)&rcWindow, 
	          -cxBorder * CLDLGFRAME - 1, -cyBorder * CLDLGFRAME - 1);

      /*
      ** Check if point is IN dialog frame
      */
      if (!PtInRect(&rcWindow, pt))
         return(HTBORDER);
   }

  /* Are we above the client area? */
  if (y < rcClient.top)
    {
      wTop = rcWindow.top;
      if (TestWF(hwnd, WFBORDERMASK) == (BYTE)LOBYTE(WFCAPTION))
	{
	  wTop += cyCaption;
	  if (y < wTop && y >= rcWindow.top)
	    {
	      /* In caption area.  Now see if we're in the system menu box */
	      if ((TestWF(hwnd, WFSYSMENU)) && 
		  x < rcWindow.left + (cxSize + cxBorder) &&
                  x >= rcWindow.left)
		  return(HTSYSMENU);

	      fMax = TestWF(hwnd, WFMAXBOX);
	      fMin = TestWF(hwnd, WFMINBOX);

	      /* See if in the min or max boxes */
	      if (fMin || fMax)
		{
                  if (x >= rcWindow.right - (oemInfo.bmReduce.cx + cxBorder))
		    {
		      if (fMax)
			  return(HTZOOM);
		      else
			  return(HTREDUCE);
		    }

                  if (x >=
		      rcWindow.right - (oemInfo.bmReduce.cx * 2 + cxBorder))
		    {
		      if (fMin && fMax)
			  return(HTREDUCE);
		    }
		}
	      return(HTCAPTION);
	    }
	}

      if (TestWF(hwnd, WFMPRESENT) && y >= wTop)
	  return(HTMENU);

      /* We're hitting on the very top of a window without a sizing frame. */
      return(HTNOWHERE);
    }

  /* Are we below the client area? */
  if (y >= rcClient.bottom)
    {
      if (TestWF(hwnd, WFHPRESENT))
	{
	  /* Either in horiz scroll bar or grow box */
	  if (x <= rcClient.right)
	      return(HTHSCROLL);
	  else
	      return(HTGROWBOX);
	}

      /* We are on the bottom of a window without a sizing frame. */
      return(HTNOWHERE);
    }

  /* Are we to the right of the client area? */
  if (x >= rcClient.right)
    {
      if (TestWF(hwnd, WFVPRESENT))
	  return(HTVSCROLL);
    }

  /* We are on the right side of a window without a sizing frame. */
  return(HTNOWHERE);
}
