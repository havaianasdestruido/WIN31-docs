/* User stuff to support gdi's palette.
 */
#include "user.h"
#include "winmgr.h"

HANDLE FAR PASCAL GDISelectPalette(HDC, HPALETTE,BOOL);
DWORD  FAR PASCAL GDIRealizePalette(HDC);
BOOL   FAR PASCAL IsDCCurrentPalette(HDC);

HPALETTE API ISelectPalette(HDC hDC, HPALETTE hPalette, BOOL bForceBackground)
{
  HWND hwnd = NULL;
  BOOL fBackgroundPalette = TRUE;	/* assume background */
  LPQ  lpqWindow;

  /* if we are not forcing palette into background, find out where it does
   * actually belong. Don't ever select the default palette in as a foreground
   * palette because this confuses gdi. Many apps do a oldPal = SelectPalette
   * (myPal); Draw; SelectObject(oldPal). and we don't want to allow this to
   * go through.
   */
  if (!bForceBackground && (hPalette != GetStockObject(DEFAULT_PALETTE)))
    {
      if (hwnd = WindowFromCacheDC(hDC))
	{
	  /* don't "select" palette unless on a palette device */
	  if (fPaletteDisplay)
	    {
              if (hwnd != hwndDesktop)
                {
                  /* If this isn't the desktop window, set the palette bit in
		   * the hq so that we can clean up when this app exits. 
		   */
                  lpqWindow = LpqFromHq(hwnd->hq);
                  lpqWindow->flags |= QF_PALETTEAPP;
                }

	      ClrWF(hwnd, WFHASPALETTE);
	      if (hPalette && (hPalette != hPalDefaultPalette))
		  SetWF(hwnd, WFHASPALETTE);
	    }
	}

      if (hwnd && hwndActive && (hwnd==hwndActive || IsChild(hwndActive,hwnd)))
          fBackgroundPalette = FALSE;
    }
      
  return(GDISelectPalette(hDC,hPalette, fBackgroundPalette));
}


WORD API IRealizePalette(HDC hDC)
{
  HWND          hwnd = NULL;
  DWORD		dwNumChanged;
  
  dwNumChanged = GDIRealizePalette(hDC);
  if (HIWORD(dwNumChanged) && IsDCCurrentPalette(hDC))
    {
      hwnd = WindowFromCacheDC(hDC);

      /* if there is no associated window, don't send the palette change
       * messages since this is a memory hdc. 
       */
      if (hwnd)
        {
	  /* Ok, send WM_PALETTECHANGED message to everyone. The wParam contains a
	   * handle to the currently active window.  Send message to the desktop
	   * also, so things on the desktop bitmap will paint ok.
	   */
	  SendMessage(HWND_BROADCAST, WM_PALETTECHANGED, (WPARAM)hwnd, 0L);
	  SendMessage(hwndDesktop,    WM_PALETTECHANGED, (WPARAM)hwnd, 0L);

	  /* in dealing with the WM_PALETTECHANGED, an app could have realized its
	   * own palette and left a meaningless translate table lying around as
	   * the current table.  we need to insure the caller app gets ITS table
	   * in there.
	   */
	  GDIRealizePalette(hDC);
        }
    }

  /* Walk through the SPB list (the saved bitmaps under windows with the
   * CS_SAVEBITS style) discarding all bitmaps
   */
  if (HIWORD(dwNumChanged))
    {
      while (pspbFirst)
             FreeSpb(pspbFirst);
    }

  return(LOWORD(dwNumChanged));
}
