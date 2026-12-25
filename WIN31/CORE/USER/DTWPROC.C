/****************************************************************************/
/*									    */
/*  DTWPROC.C								    */
/*									    */
/*	Desktop WndProc 						    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"
#include "version.h"

#ifdef DEBUG
#define DEBUGMSG "Debug Windows "
#endif

#include "dtbitmap.h"

#if 0
extern HBITMAP fSpecialWallpaper;
void FAR PASCAL SkipSM3(void);
#endif

void _fastcall InvalidateIconicWindows(HWND hwndParent, 
                                       HWND hwndPaletteChanging)
/* effects: Invalidates iconic windows on the desktop so that their background
 * wallpaper gets drawn using the new palette colors. 
 */
{
  HWND hwnd;

  hwnd = hwndParent->hwndChild;

  while (hwnd)
    {
      if (hwnd != hwndPaletteChanging && TestWF(hwnd, WFMINIMIZED))
          RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_NOCHILDREN);

      hwnd = hwnd->hwndNext;
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DesktopWndProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LRESULT CALLBACK DesktopWndProc(HWND hwnd, WORD message, WPARAM wParam, LPARAM lParam)
{
  RECT          rc;
  HBRUSH        hbrOld;

  switch (message)
    {
#if 0
      case WM_QUERYDROPOBJECT:
	  return TRUE;

      case WM_DROPOBJECT:
	  return 0x504D42L;     // 'BMP' tells fm to drop bitmaps
#endif

      case WM_PALETTECHANGED:
	  if (hpalWallpaper && wParam && hwnd != (HWND)wParam)
            {
              /* We need to invalidate the wallpaper if the palette changed so
	       * it is properly redrawn with new colors.
	       */
              RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_NOCHILDREN | RDW_ERASE);
              /* Invalidate iconic windows so their backgrounds draw with the
	       * new colors. To avoid recursion, don't invalidate the hwnd
	       * whose palette is changing.
	       */
              InvalidateIconicWindows(hwndDesktop, (HWND)wParam);
            }
          break;

      case WM_ERASEBKGND:
	  if (!hbmWallpaper)
	    {
              if (GetClipBox((HDC)wParam, &rc) != NULLREGION)
                {
                  hbrOld = sysClrObjects.hbrDesktop;
                  UnrealizeObject(hbrOld);
                  hbrOld = SelectObject((HDC)wParam, hbrOld);

                  PatBlt((HDC)wParam, rc.left, rc.top, rc.right - rc.left,
                        rc.bottom - rc.top, PATCOPY);

                  if (hbrOld)
                      SelectObject((HDC)wParam, hbrOld);
                }
	    }
	  else
	      PaintDesktop((HDC)wParam);

	  // Since we do all our drawing in the WM_ERASEBKGND message
	  // handling, validate ourself to prevent getting a WM_PAINT
	  // message, which we'd ignore anyhow.
	  //
	  ValidateRect(hwnd, NULL);
#ifdef DEBUG
	    {
              char  string[255];
	      DWORD lExtent;
	      int   length;

	      /* Write out Debugging Version message. */
              string[0]=0;
              if (WinFlags & WF_WIN286)
                  lstrcat((LPSTR)string, "Standard");
              if (WinFlags & WF_WIN386)
                  lstrcat((LPSTR)string, "Enhanced");

              lstrcat(string, " Mode ");


	      lstrcat(string, (LPSTR)DEBUGMSG);
	      lstrcat(string, (LPSTR)VERSION);

              length = lstrlen((LPSTR)string);
	      lExtent = GetTextExtent((HDC)wParam, string, length);

	      SetBkMode((HDC)wParam, TRANSPARENT);

              SetTextColor((HDC)wParam, RGB(0, 0, 0));
	      TextOut((HDC)wParam,
		      cxScreen - LOWORD(lExtent),
		      cyScreen - HIWORD(lExtent),
                      string, length);

	      SetTextColor((HDC)wParam, RGB(255, 255, 255));
	      TextOut((HDC)wParam,
                      cxScreen - LOWORD(lExtent) - 2,
                      cyScreen - HIWORD(lExtent) - 2,
		      string, length);
	    }
#endif

	  return((LRESULT)(LONG)TRUE);
	  break;

#if 0
      case WM_LBUTTONDOWN:
          if (fSpecialWallpaper)
              SkipSM3();
          break;
#endif

      case WM_LBUTTONDBLCLK:
	  message = WM_SYSCOMMAND;
	  wParam = (WPARAM)SC_TASKLIST;
	  /*** FALL THRU ***/

      default:
	  return(DefWindowProc(hwnd, message, wParam, lParam));
    }
  return(0L);
}
