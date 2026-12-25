/****************************************************************************/
/*									    */
/*  WMSNAP.C -								    */
/*									    */
/*	Screen/Window SnapShotting Routines				    */
/*									    */
/****************************************************************************/

#include "user.h"

/*--------------------------------------------------------------------------*/
/*									    */
/*  SnapWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL SnapWindow(hwnd)

HWND	hwnd;
/* effects: Snaps either the desktop hwnd or the active front most window. If
 * any other window is specified, we will snap it but it will be clipped. 
 */
{
  RECT	    rc;
  HDC	    hdcScr;
  HDC	    hdcMem;
  BOOL	    ret;
  HANDLE    hOld;
  HBITMAP   hbm;
  int	    cx, cy;
  int	    dx, dy;
  HANDLE    hPalette;
  HANDLE    hPal;
  LPLOGPALETTE lppal;
  int       palsize;
  int       iFixedPaletteEntries;
  int       i;

  /* Find the corresponding window. */
  if (hwnd == NULL)
      return(FALSE);

  /* Get the parent of any child windows. */
  while (hwnd && TestWF(hwnd, WFCHILD))
         hwnd = hwnd->hwndParent;

#if 0
  /* DaviDDS: No need to run this code. This is left over from from when snap
   * window was part of the app Snap!.  User now only snaps the front most
   * window or the desktop so it is guaranteed to be the active window.
   * Otherwise this causes problems if you try to snap a sys modal window.  
   */
  /* Activate and repaint the window. */
  if (hwnd != hwndDesktop)
      SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
  UpdateWindow(hwnd);
#endif

  /* Open the clipboard and empty it. */
  /* hwndDesktop is made the owner of the clipboard, instead of the 
   * currently active window; -- SANKAR -- 20th July, 1989 --
   */
  if (hwndClipOpen || !OpenClipboard(hwndDesktop))
      return(FALSE);

  EmptyClipboard();

  /* Use the whole window and get the entire window's DC. */
  GetWindowRect(hwnd, (LPRECT)&rc);
  hdcScr = GetWindowDC(hwnd);

  /* Only snap what is on the screen. */
  cx = min(rc.right, cxScreen) - max(rc.left, 0);
  cy = min(rc.bottom, cyScreen) - max(rc.top, 0);
  dx = (rc.left < 0 ? -rc.left : 0);
  dy = (rc.top < 0 ? -rc.top : 0);

  /* Create the memory DC. */
  if (!(hdcMem = CreateCompatibleDC(hdcScr)))
      goto NoMemoryError;


  /* Create the destination bitmap. */
  hbm = CreateCompatibleBitmap(hdcScr, cx, cy);

  /* Did we have enough memory? */
  if (!hbm)
    {
      /* Try and create a monochrome bitmap 
       */
      hbm = CreateBitmap(cx, cy, 1, 1, (LPSTR)NULL);

      if (!hbm)
	{
          char      szNoMem[200];

NoMemoryError:
          /* Release the window/client DC. */
          ReleaseDC(hwnd, hdcScr);

	  /* Display an error message box. */
          LoadString(hInstanceWin, STR_NOMEMBITMAP, szNoMem ,sizeof(szNoMem));
	  MessageBox(hwndActive,
                     (LPSTR)szNoMem,
		     (LPSTR)NULL,
		     MB_OK);

	  ret = FALSE;
	  goto SnapExit;
	}
    }

  /* Select the bitmap into the memory DC. */
  hOld = SelectObject(hdcMem, hbm);

  /* Snap!!! */
  BitBlt(hdcMem, 0, 0, cx, cy, hdcScr, dx, dy, SRCCOPY);

  /* Restore the old bitmap into the memory DC. */
  SelectObject(hdcMem, hOld);

  SetClipboardData(CF_BITMAP, hbm);


  /* If this is a palette device, let's throw the current system palette into
   * the clipboard also.  Necessary! if the user just snapped a window containing
   * palette colors...  
   */
  if (fPaletteDisplay)
    {
      palsize = GetDeviceCaps(hdcScr, SIZEPALETTE);

      /* Determine the number of system colors */
      if (GetSystemPaletteUse(hdcScr) == SYSPAL_STATIC)
          iFixedPaletteEntries = GetDeviceCaps(hdcScr, NUMRESERVED);
      else
          iFixedPaletteEntries = 2;

      hPalette = GlobalAlloc(GHND, 
                             (LONG)(sizeof(LOGPALETTE)+
                             sizeof(PALETTEENTRY)*palsize));
      if (hPalette)
        {
          lppal = (LPLOGPALETTE)MAKELONG(0,hPalette);

          lppal->palVersion = 0x300;
          lppal->palNumEntries = palsize;
          if (GetSystemPaletteEntries(hdcScr, 0, palsize, lppal->palPalEntry))
            {
              for (i = iFixedPaletteEntries/2; 
                   i < palsize-iFixedPaletteEntries/2; 
                   i++)
                /* Any non system palette enteries need to have the NOCOLLAPSE
		 * flag set otherwise bitmaps containing different palette
		 * indices but same colors get messed up.  
		 */
                lppal->palPalEntry[i].peFlags=PC_NOCOLLAPSE;

              hPal = CreatePalette(lppal);
              if (hPal)
                  SetClipboardData(CF_PALETTE, hPal);
            }
         GlobalFree(hPalette);
       }
   }

  ret = TRUE;

  /* Release the window/client DC. */
  ReleaseDC(hwnd, hdcScr);

SnapExit:
  CloseClipboard();
  hwndClipOwner = NULL;

  /* Delete the memory DC. */
  if (hdcMem)
      DeleteDC(hdcMem);

  return(ret);
}
