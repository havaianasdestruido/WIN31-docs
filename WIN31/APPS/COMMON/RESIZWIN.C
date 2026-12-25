/****************************************************************************
*                                                                           *
*  NAME - ResizeWindow                                                      *
*                                                                           *
*  AUTHOR - David Armour              Jan. 22, 1992                         *
*                                                                           *
*  DESCRIPTION - this function uses a binary search algorithm to find an    *
*                optimal window size where the menu length does not cause   *
*                the menu to be wrapped. The search ends when a good width  *
*                is followed by a bad width. If the window size passed to   *
*                this function does not cause the menu to wrap no resizing  *
*                is done. Resizing is done by trying to center the window,  *
*                if the menu is unwrapped before the window is centered the *
*                position is left alone. If the window is centered before   *
*                the menu is unwrapped alternate sides are widened until    *
*                the menu is unwrapped. If the menu is wider than the       *
*                screen the resizing terminates at the full screen width    *
*                even if the menu is still wrapped.                         *
*                                                                           *
*  ARGUMENTS:                                                               *
*           hWnd = handle of the window to be resized.                      *
*                                                                           *
*  RETURN VALUE - HWND - The handle to the resized window.                  *
*                                                                           *
*  ASSUMPTIONS - All arguments passed to this function are valid.           *
*                                                                           *
*****************************************************************************/

#include <windows.h>
#define  EPSILON   10

/*******************************************************************/
HWND PASCAL FAR ResizeWindow(HWND hWnd)
{

RECT   rcWinRect,		/** created window's screen coordinates **/
       rcClientRect;	/** client area coordinates **/

POINT  ptPoint;			/** client area's top left point to be converted
						    to screen coordinates **/

int    goodWidth,		/** good window width where the screen doesn't wrap **/
       maxX,     		/** maximum screen width returned by the system **/
       width,           /** the test width during the binary search **/
       height,          /** the height of the window being resized **/
       left,            /** last good left window border value **/
       lastIncrease,    /** the last increase in width that has to be divided in two
                            if there is more resizing to do **/
       topArea,		    /** the height of the present window's caption area
                            plus the menu bar **/
       shouldBe,		/** the size that the caption height plus the menu
                            height should be if it weren't wrapped **/
       good,			/** flag to tell us that we have seen a good window width **/
       bad,				/** flag to tell us that we have seen a bad window width **/
       caption,			/** caption height returned by the system **/
       menu,			/** menu height for a non-wrapped menu returned by
                            the system **/
       frame,			/** window frame height returned by the system **/
       border;			/** window border height returned by the system **/

/****************************************************************************/

  /*** get the maximum screen width for this screen type ***/

  maxX = GetSystemMetrics(SM_CXSCREEN);

  /*** get the values of what a non-wrapped menu should have ***/

  caption = GetSystemMetrics(SM_CYCAPTION);
  menu = GetSystemMetrics(SM_CYMENU);
  frame = GetSystemMetrics(SM_CYFRAME);
  border = GetSystemMetrics(SM_CYBORDER);
  shouldBe = caption + menu + frame + menu/2;

  /*** get the actual window values ***/

  GetWindowRect(hWnd, &rcWinRect);
  GetClientRect(hWnd, &rcClientRect);
  ptPoint.x = ptPoint.y = 0;
  ClientToScreen(hWnd, &ptPoint);
  topArea = ptPoint.y - rcWinRect.top;

  width = rcWinRect.right - rcWinRect.left;
  height = rcWinRect.bottom - rcWinRect.top;

  /*** do we need to resize the window? ***/

  if (topArea > shouldBe)
  {

      /*** initialize everything to start the binary search ***/

      bad = FALSE;
      good = FALSE;

      if (rcWinRect.left > (maxX - rcWinRect.right))
          lastIncrease = rcWinRect.left / 2;
      else
          lastIncrease = (maxX - rcWinRect.right) / 2;

      goodWidth = width = width + lastIncrease;
      left = rcWinRect.left;

      /*** while we don't have a good width followed by a bad width
           continue trying ***/

      while (!good || !bad)
      {
	  MoveWindow(hWnd, rcWinRect.left, rcWinRect.top, width, height, FALSE);

          /*** calculate this window's top area height ***/

          GetWindowRect(hWnd, &rcWinRect);
          GetClientRect(hWnd, &rcClientRect);

          ptPoint.x = ptPoint.y = 0;
          ClientToScreen(hWnd, &ptPoint);
          topArea = ptPoint.y - rcWinRect.top;

          if (topArea > shouldBe)
          {
              /*** this window width causes a menu wrap, reflect it in the bad
                   flag and increase the shorter side ***/

              bad = TRUE;

              /*** if the left and right sides of the resized window are within
                   an EPSILON value from the screen edges, make the resized
                   window a full screen width window ***/

              if ((rcWinRect.left <= EPSILON) && (rcWinRect.right >= (maxX - EPSILON)))
              {
                  good = TRUE;
                  goodWidth = maxX;
                  left = 0;
              }
              else
                  if (rcWinRect.left > (maxX - rcWinRect.right))
                  {
                      lastIncrease = rcWinRect.left / 2;
                      width += lastIncrease;
                      rcWinRect.left -= lastIncrease;
                  }
                  else
                  {
                      lastIncrease = (maxX - rcWinRect.right) / 2;
                      width += lastIncrease;
                      rcWinRect.right += lastIncrease;
                  }
          }
          else
          {
              /*** this window width does not cause a menu wrap, clear the bad
                   flag, set the good flag, store this width and decease the
                   longer side ***/

              bad = FALSE;
              good = TRUE;
              goodWidth = width;
              left = rcWinRect.left;

              if (lastIncrease == 0)
                  lastIncrease++;
              else
                  lastIncrease /= 2;

              width -= lastIncrease;

              if (rcWinRect.left > (maxX - rcWinRect.right))
                  rcWinRect.right -= lastIncrease;
              else
                  rcWinRect.left += lastIncrease;
          }
      }

      MoveWindow(hWnd, left, rcWinRect.top, goodWidth, height, TRUE);
  }
  return(hWnd);
}

/****************************************************************************/
