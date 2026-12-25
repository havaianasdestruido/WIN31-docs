/****************************************************************************/
/*									    */
/*  WMCAP.C -								    */
/*									    */
/*	Caption Management Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"

#define CCHCAPTIONMAX  80

#pragma optimize("t",on)



/*--------------------------------------------------------------------------*/
/*									    */
/*  DepressTitleButton() -                                                  */
/*									    */
/*--------------------------------------------------------------------------*/

/*
 * Used for handling clicking and dragging on the Minimize/Maximize icons.
 *
 * Draw the appropriate depressed button image or invert if we are working
 * with an old display driver with no depressed image.  Then sit around and
 * wait for the mouse to go up.  If we move outside the capture rectangle,
 * put the image back to normal.  Return TRUE if the mouse went up inside
 * capture rectangle and FALSE if not.  On the way out, put the image back
 * to normal.
 */

BOOL FAR PASCAL DepressTitleButton(hwnd, rcCapt, rcInvert, hit)

HWND	     hwnd;
RECT	     rcCapt;
RECT	     rcInvert;
WORD         hit;

{
  MSG		msg;
  register HDC	hdc;
  int		dxNormal;
  int		dxDepressed;
  WORD          x, y, cx, cy;
  BOOL          fDown;


  /* Determine the bitmap that we are to use for the normal and depressed
   * states.  If we are running on an old display driver just invert the
   * image.
   */
  if (hit == HTREDUCE)
    {
      dxNormal = resInfo.dxReduce;
      dxDepressed = resInfo.dxReduceD;
    }
  else if (TestWF(hwnd, WFMAXIMIZED))
    {
      dxNormal = resInfo.dxRestore;
      dxDepressed = resInfo.dxRestoreD;
    }
  else
    {
      dxNormal = resInfo.dxZoom;
      dxDepressed = resInfo.dxZoomD;
    }

  x = rcInvert.left;
  y = rcInvert.top;
  cx = oemInfo.bmRestore.cx;
  cy = oemInfo.bmRestore.cy;


  hdc = GetWindowDC(hwnd);

  /* draw the image in its depressed state. */
  BitBlt(hdc, x, y, cx, cy, hdcBits, dxDepressed, 0, SRCCOPY);

  fDown = TRUE;

  SetCapture(hwnd);
#ifdef DISABLE
  modeInput = IMD_TITLEBUTTONTRACK;
#endif

  while (TRUE)
    {
      if (PeekMessage((LPMSG)&msg, NULL, WM_MOUSEFIRST, WM_MOUSELAST, PM_REMOVE))
	{
	  switch (msg.message)
	    {
	      case WM_LBUTTONUP:
                  if (fDown)
                    {
                      BitBlt(hdc, x, y, cx, cy, hdcBits, dxNormal, 0, SRCCOPY);
                    }

		  ReleaseCapture();
#ifdef DISABLE
		  modeInput = IMD_NONE;
#endif

		  InternalReleaseDC(hdc);
		  return(PtInRect(&rcCapt, msg.pt));

	      case WM_MOUSEMOVE:
		  if (PtInRect(&rcCapt, msg.pt))
		    {
                      if (!fDown)
			{
                          BitBlt(hdc, x, y, cx, cy, hdcBits, dxDepressed, 0, SRCCOPY);
                          fDown = TRUE;
			}
		    }
		  else
		    {
                      if (fDown)
			{
                          BitBlt(hdc, x, y, cx, cy, hdcBits, dxNormal, 0, SRCCOPY);
                          fDown = FALSE;
			}
		    }
		  break;
	    }
	}
    }

  InternalReleaseDC(hdc);
}
