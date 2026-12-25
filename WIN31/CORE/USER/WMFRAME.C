/****************************************************************************/
/*									    */
/*  WMFRAME.C - 							    */
/*									    */
/*	Window Frame Drawing Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"

void    NEAR PASCAL NDD_NewMoveFrame(HDC, LPRECT, int);

#define DF_SHIFTMASK (DF_SHIFT0 | DF_SHIFT1 | DF_SHIFT2 | DF_SHIFT3)
#define DF_ROPMASK   (DF_PATCOPY | DF_PATINVERT)
#define DF_HBRMASK   ~(DF_SHIFTMASK | DF_ROPMASK)

typedef struct
 {
   WORD    fDragWindows:1;
   WORD    fWindowMoved:1;
   HBITMAP hbm1;
   HBITMAP hbmFullScreen;
   HDC     hdc1;
   HDC     hdcFullScreen;
   RECT    rc;
 } DRAGSTRUCT;

DRAGSTRUCT dragableWindow;

/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawWindowFrame() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL DrawWindowFrame(register HWND hwnd, HRGN hrgnClip)

{
  register HDC hdc;
  RECT	       rcClip;
  int	       cxFrame;
  int	       cyFrame;

  // If we are minimized, or if a parent is minimized or invisible,
  // nothing to draw.
  //
  if (TestWF(hwnd, WFMINIMIZED) || !IsVisible(hwnd, FALSE))
      return;

  if (TestWF(hwnd, WFNONCPAINT) && !TestWF(hwnd, WFMENUDRAW))
      return;

  /* We need to draw the frame even if only WS_THICKFRAME is present 
   * A part of the fix for Bug #4952 --SANKAR-- 06/14/91 --
   */
  if (TestWF(hwnd, WFBORDERMASK) == 0
	&& TestWF(hwnd, WEFDLGMODALFRAME) == 0
	&& !TestWF(hwnd, (WFMPRESENT | WFVPRESENT | WFHPRESENT))
	&& TestWF(hwnd, WFSIZEBOX) == 0)	/* Check fot THICKFRAME also */
      return;

  // Get a window DC intersected with hrgnClip,
  // but make sure that hrgnClip doesn't get deleted.
  //
  hdc = IGetDCEx(hwnd, hrgnClip,
	  DCX_USESTYLE | DCX_WINDOW | DCX_INTERSECTRGN |
	  DCX_NODELETERGN | DCX_LOCKWINDOWUPDATE);

  if (hwnd->hrgnUpdate > NULL || GetClipBox(hdc, (LPRECT)&rcClip) != NULLREGION)
    {
      cxFrame = 0;
      cyFrame = 0;

      if (TestWF(hwnd, WFSIZEBOX))
	{
	  cxFrame = cxSzBorder;
	  cyFrame = cySzBorder;
	}

      if (TestWF(hwnd, WFMPRESENT))
          MenuBarDraw(hwnd, hdc, cxFrame, cyFrame);

      /* We need to draw the frame even if WS_THICKFRAME is present 
       * A part of the fix for Bug #4952 --SANKAR-- 06/14/91 --
       */
      if ((TestWF(hwnd, WFBORDERMASK) != 0 
      		|| TestWF(hwnd, WEFDLGMODALFRAME))
		|| TestWF(hwnd, WFSIZEBOX)	/* Check for THICKFRAME also */
	   && !TestWF(hwnd, WFNONCPAINT))
	  DrawCaption(hwnd, hdc, NC_DRAWBOTH, TestWF(hwnd, WFFRAMEON));

      /* We have to inform DrawSize() whether this window has a border or not;
       * Fix for Bug #5410 --SANKAR-- 10-18-89;
       */
      if (TestWF(hwnd, WFVPRESENT) && TestWF(hwnd, WFHPRESENT))
	  DrawSize(hwnd, hdc, cxFrame, cyFrame,      
  	           (TestWF(hwnd, WFBORDERMASK) != 0 || 
		    TestWF(hwnd, WEFDLGMODALFRAME) != 0));
					      
      if (TestWF(hwnd, WFVPRESENT))
	  DrawScrollBar(hwnd, hdc, TRUE);

      if (TestWF(hwnd, WFHPRESENT))
	  DrawScrollBar(hwnd, hdc, FALSE);
    }

  InternalReleaseDC(hdc);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawDragRect() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL DrawDragRect(LPRECT lprc, WORD flags)
/* effects: Draws the drag rect for sizing and moving windows. When moving
 * windows, can move full windows including client area. lprc new rect to move
 * to. if lprc is null, flags specify why. Flags - 0 start drag. 1 end and
 * accept 2 end and cancel.
 */
{
  register HDC hdc;
  int	       lvBorder;
  HRGN	       hrgnClip;
  HBITMAP      hbmOld;
  HBRUSH       hbrOld;
  RECT         rc;

  if (!hdragIcon)
    {
#ifdef DRAGFULL
      if (cmd == MVMOVE && !lprc)
        {
          if (dragableWindow.fDragWindows)
            {
              /* We are ending our drag. Clean up!
	       */
              dragableWindow.fDragWindows = 0;

              /* Set this to NULL so that we can make sure it is set properly
	       * to the handle of the mono bitmap later
	       */
              hbmOld = NULL;

	      if (dragableWindow.fWindowMoved)
                {
		  hdc = IGetDCEx(hwndDesktop, NULL, DCX_WINDOW | DCX_LOCKWINDOWUPDATE | DCX_CACHE);

		  /* Blt from save under memory to where window was last
                   * dragged.
		   */
                  SaveDC(hdc);

                  if (flags != 2)
                    {
                      /* To eliminate flash, don't bother covering new window
		       * areas we will be redrawing soon anyway. However, we
		       * need to redraw over new window areas if we are
		       * canceling the drag.
		       */
                      IntersectRect(&rc, 
                                    &hwndTrack->hwndParent->rcClient, &rcDrag);
                      ExcludeClipRect(hdc, rc.left, rc.top, 
                                           rc.right, rc.bottom);
                    }

		  BitBlt(hdc, rcDrag.left, rcDrag.top,
			 rcDrag.right-rcDrag.left, rcDrag.bottom-rcDrag.top,
			 dragableWindow.hdcFullScreen, 
                         rcDrag.left, rcDrag.top, SRCCOPY);

                  RestoreDC(hdc, -1);

		  hbmOld = SelectObject(dragableWindow.hdc1, 
                                        dragableWindow.hbm1);

                  /* Blt original window back to where it was so that we don't
		   * leave the greyed window.
		   */
                  IntersectRect(&rc, &hwndTrack->hwndParent->rcClient, 
                                &dragableWindow.rc);

                  IntersectClipRect(hdc, rc.left, rc.top,
                                         rc.right, rc.bottom);
	          BitBlt(hdc, dragableWindow.rc.left, dragableWindow.rc.top,
		 	      rcDrag.right-rcDrag.left, rcDrag.bottom-rcDrag.top,
			      dragableWindow.hdc1, 0, 0, SRCCOPY);

		  SelectObject(dragableWindow.hdc1, hbmOld);

		  InternalReleaseDC(hdc);
                }



              if (!hbmOld)
                {
                  /* Cons up a handle to the monochrome bitmap if we don't yet
                   * have one
          	   */
     	          hbmOld = SelectObject(dragableWindow.hdc1, 
                                    dragableWindow.hbm1);
                  SelectObject(dragableWindow.hdc1, hbmOld);

                }

              if (dragableWindow.hbm1)
                  DeleteObject(dragableWindow.hbm1);

              /* Make our bitmap discardable again.
	       */
              SelectObject(dragableWindow.hdcFullScreen, hbmOld);

              return;
            }
          else
            {
              if (!fDragFullWindows)
                  goto PuntDragFullWindows;

	      dragableWindow.fDragWindows = 1;
	      dragableWindow.fWindowMoved = 0;
	      GetWindowRect(hwndTrack, &dragableWindow.rc);

	      if (!dragableWindow.hdc1)
		  dragableWindow.hdc1 = CreateCompatibleDC(hdcBits);
	      if (!dragableWindow.hdcFullScreen)
		  dragableWindow.hdcFullScreen = CreateCompatibleDC(hdcBits);

              if (!dragableWindow.hdc1 || !dragableWindow.hdcFullScreen)
                {
		  dragableWindow.fDragWindows = 0;
                  goto PuntDragFullWindows;
                }

	      dragableWindow.hbm1 = CreateCompatibleBitmap(hdcBits, 
						  rcDrag.right-rcDrag.left,
						  rcDrag.bottom-rcDrag.top);
	      if (dragableWindow.hbm1)
		{
                  if (dragableWindow.hbmFullScreen)
                    {
                      if (!SelectObject(dragableWindow.hdcFullScreen,
                                        dragableWindow.hbmFullScreen))
                        { 
                          /* Our bitmap has been discarded. Try again.
			   */
                          DeleteObject(dragableWindow.hbmFullScreen);
                          dragableWindow.hbmFullScreen=NULL;
                        }
                    }
                  if (!dragableWindow.hbmFullScreen)
                    {
           	      dragableWindow.hbmFullScreen = 
                                     CreateUserDiscardableBitmap(hdcBits, 
						        rgwSysMet[SM_CXSCREEN],
						        rgwSysMet[SM_CYSCREEN]);
                      if (dragableWindow.hbmFullScreen &&
                          !SelectObject(dragableWindow.hdcFullScreen,
                                        dragableWindow.hbmFullScreen))
                        { 
                          DeleteObject(dragableWindow.hbmFullScreen);
                          dragableWindow.hbmFullScreen=NULL;
                        }
                    }
		}

	      if (!dragableWindow.hbm1 || !dragableWindow.hbmFullScreen)
		{
                  /* Couldn't create the bitmaps. Punt and use frame dragging.
		   * Note that if hbm1 couldn't be created, we didn't bother
		   * selecting in the full screen bitmap.
		   */
		  if (dragableWindow.hbm1)
		    {
		      DeleteObject(dragableWindow.hbm1);
		      dragableWindow.hbm1 = NULL;
		    }
		  dragableWindow.fDragWindows = 0;
                  goto PuntDragFullWindows;
		}

	      hbmOld = SelectObject(dragableWindow.hdc1, 
				    dragableWindow.hbm1);

	      if (dragableWindow.rc.left < hwndTrack->hwndParent->rcClient.left || 
		  dragableWindow.rc.right >= hwndTrack->hwndParent->rcClient.right ||
		  dragableWindow.rc.top < hwndTrack->hwndParent->rcClient.top || 
		  dragableWindow.rc.bottom >= hwndTrack->hwndParent->rcClient.bottom)
		{
		  /* Some of this window is offscreen. Fake something up.
		   */
		  hbrOld = SelectObject(dragableWindow.hdc1,
					sysClrObjects.hbrWindow);
		  PatBlt(dragableWindow.hdc1, 0, 0,
			 rcDrag.right-rcDrag.left,
			 rcDrag.bottom-rcDrag.top,
			 (hbrOld ? PATCOPY : WHITENESS));
		  if (hbrOld)
		      SelectObject(dragableWindow.hdc1, hbrOld);
		  DefWindowProc(hwndTrack, WM_ERASEBKGND,
				(WPARAM)(HDC)dragableWindow.hdc1, 0L);
		  DrawCaption(hwndTrack, dragableWindow.hdc1, NC_DRAWBOTH, TRUE);
		}

	      hdc = IGetDCEx(hwndDesktop, NULL, DCX_WINDOW | DCX_LOCKWINDOWUPDATE | DCX_CACHE);

	      /* Copy visible part of window to memory bitmap.
	       */
//	      IntersectRect(&rc, &rcDrag, &hwndTrack->hwndParent->rcClient);
              CopyRect(&rc, &rcDrag);
              IntersectWithParents(hwndTrack, &rc);
	      BitBlt(dragableWindow.hdc1,
		     rc.left-rcDrag.left, rc.top - rcDrag.top,
		     rc.right-rc.left, rc.bottom-rc.top,
		     hdc, rc.left, rc.top, SRCCOPY);

	      SelectObject(dragableWindow.hdc1, hbmOld);

	      /* Copy screen to save under bitmap. 
	       */
	      BitBlt(dragableWindow.hdcFullScreen, 0, 0,
		     rgwSysMet[SM_CXSCREEN],rgwSysMet[SM_CYSCREEN],
		     hdc, 0, 0, SRCCOPY);

	      /* Gray the original window location in the memory bitmap.
	       * Note that we handle case for dragging windows within
	       * another window aka mdi children.
	       */
              if (!(fDragFullWindows & 2))
                {
  	          hbrOld = SelectObject(dragableWindow.hdcFullScreen, hbrGray);
//   	          IntersectRect(&rc, &rcDrag, &hwndTrack->hwndParent->rcClient);
                  CopyRect(&rc, &rcDrag);
                  IntersectWithParents(hwndTrack, &rc);
	          PatBlt(dragableWindow.hdcFullScreen, 
		         rc.left, rc.top,
		         rc.right-rc.left, rc.bottom-rc.top,
		         0x00A000C9L);
	          SelectObject(dragableWindow.hdcFullScreen, hbrOld);
                }

	      InternalReleaseDC(hdc);
	    }
        }

PuntDragFullWindows:
#endif /* DRAGFULL */



      /* If it already equals, just return. */
      if (lprc != NULL && EqualRect((LPRECT)&rcDrag, (LPRECT)lprc))
	  return;

      if (!dragableWindow.fDragWindows)
        {
          /* Clip to client rect of parent. (Client given in screen coords.) 
	   */
	  hrgnClip = CreateRectRgnIndirect(&rcParent);
	  if (!hrgnClip)
	      hrgnClip = (HRGN)1;

	  /* If lprc == NULL, just draw rcDrag once.
	   * If lprc != NULL, draw *lprc, draw rcDrag, copy in *lprc.
	   */
	  if(TestWF(hwndTrack, WFSIZEBOX))
	      lvBorder = clBorder;
	  else
	      lvBorder = 1;

          /* Get a screen DC clipped to the parent, select in a gray brush. */
	  hdc = IGetDCEx(hwndDesktop, hrgnClip,
		  DCX_WINDOW | DCX_CACHE |
		  DCX_INTERSECTRGN | DCX_LOCKWINDOWUPDATE);

	  // Align the brush origin to the window rectangle of the window
	  // we're tracking.  This way the gray pattern will be aligned
	  // with the frame's dithered borders.
	  //
	  SetBrushOrg(hdc, hwndTrack->rcWindow.left, hwndTrack->rcWindow.top);

          if (lprc != NULL)
            {
  	      /* Move the frame to a new location by delta drawing */
	      NDD_NewMoveFrame(hdc, lprc, lvBorder);
	      CopyRect((LPRECT)&rcDrag, lprc);
            }
          else
  	      DrawFrame(hdc, (LPRECT)&rcDrag, lvBorder, DF_PATINVERT | DF_GRAY);

	  // Release the DC & delete hrgnClip
	  //
	  InternalReleaseDC(hdc);
        }
#ifdef DRAGFULL
      else
        {
          if (lprc)
            {
              /* Byte align this rectangle if needed. 
	       */
              CheckByteAlign(hwndTrack, lprc);

	      if (hwndTrack->hwndParent != hwndDesktop)
		{
		  /* Do this to fix a "bug" where the mdi client extends outside
		   * the frame window in progman and winfile.
		   */
		  IntersectRect(&rc,
				&rcParent,
				&hwndTrack->hwndParent->hwndParent->rcClient);
		  hrgnClip = CreateRectRgnIndirect(&rc);
		}
	      else
		  hrgnClip = CreateRectRgnIndirect(&rcParent);

	      if (!hrgnClip)
		  hrgnClip = (HRGN)1;

	      /* Get a screen DC clipped to the parent, select in a gray brush. */
	      hdc = IGetDCEx(hwndDesktop, hrgnClip,
		      DCX_WINDOW | DCX_CACHE |
		      DCX_INTERSECTRGN | DCX_LOCKWINDOWUPDATE);

		  hbmOld = SelectObject(dragableWindow.hdc1, dragableWindow.hbm1);

	      /* Blt new window pos
	       */
	      if (rcDrag.left >= hwndTrack->hwndParent->rcClient.left &&
		  rcDrag.right < hwndTrack->hwndParent->rcClient.right &&
		  rcDrag.top >= hwndTrack->hwndParent->rcClient.top &&
		  rcDrag.bottom < hwndTrack->hwndParent->rcClient.bottom &&
		  (dragableWindow.fWindowMoved ||
		   hwndTrack->hwndParent == hwndDesktop))
		{
		  /* If source is visible on screen, do a screen to screen
		   * blt. Now we don't want to do the screen to screen blt the
		   * first time when dragging mdi windows, thus the
		   * fWindowMoved and is parent the desktop check.
		   */
		  BitBlt(hdc, lprc->left, lprc->top,
			 rcDrag.right-rcDrag.left, rcDrag.bottom-rcDrag.top,
			 hdc, rcDrag.left,rcDrag.top, SRCCOPY);
		}
	      else
		{
		  BitBlt(hdc, lprc->left, lprc->top,
			 rcDrag.right-rcDrag.left, rcDrag.bottom-rcDrag.top,
			 dragableWindow.hdc1, 0,0, SRCCOPY);
		}

	      SelectObject(dragableWindow.hdc1, hbmOld);

	      /* Blt from memory to where window was
	       */
	      /* Exclude new rectangle
	       */
	      ExcludeClipRect(hdc, lprc->left,	lprc->top,
				   lprc->right, lprc->bottom);

	      /* Blt save under image to screen
	       */
	      BitBlt(hdc, rcDrag.left, rcDrag.top,
		     rcDrag.right-rcDrag.left, rcDrag.bottom-rcDrag.top,
		     dragableWindow.hdcFullScreen,
		     rcDrag.left, rcDrag.top, SRCCOPY);


	      // Release hdc & delete hrgnClip.
	      //
	      InternalReleaseDC(hdc);

	      dragableWindow.fWindowMoved = 1;
   	      CopyRect(&rcDrag, lprc);
	    }
        }
#endif /* DRAGFULL */
    }
  else
    {
      if (lprc != NULL)
	  CopyRect(&rcDrag, lprc);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  NDD_NewMoveFrame() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* 
 *  Notes:  1. Each rectangular frame is split-up into 4 segments.
 *	    2. Each segment of the old rect is compared with the
 *	       corresponding one in the new rect. The overlapping region
 *	       is found out.
 *	    3. (New - Overlap) is drawn.
 *	    4. (Old - Overlap) is erased.
 *	    5. Steps 2 to 4 are repeated for all four segments.
 *	    6. When a subtraction results in a non-rectangular area,
 *	       the smallest rectangle that contains that area is returned.
 */

void NEAR PASCAL NDD_NewMoveFrame(hdc, prclNew, clFrame)

register HDC    hdc;
LPRECT prclNew;
int    clFrame;

{
  int	       i;
  int	       cx;
  int	       cy;
  int	       cEqual;
  HANDLE       hbrSave;
  RECT	       arclOld[4];
  RECT	       arclNew[4];
  RECT	       rclOldNew;
  RECT	       rclNewOld;
  register BOOL	       fOldNewWhole;
  BOOL	       fNewOldWhole;

  cx = clFrame * cxBorder;
  cy = clFrame * cyBorder;

  /* First create 8 rectangles, 2 for each side of the tracking rectangle;
   * 1 for the old position of that side and 1 for the new position.
   * When we break the tracking rect down to its component sides like this,
   * we don't have to do any special casing, just find the differences
   * between a side at its old and new positions and then update those
   * differences.
   */

  /*** FIX30: WE MUST RE-WRITE THIS IN ASSEMBLER!!!  IT'S TOO BIG!!! ***/
  
  /** SplitRectangle is written in assembler -- WinRect.Asm -- ***/

  SplitRectangle((LPRECT)&rcDrag, (LPRECT)arclOld, cx, cy);
  SplitRectangle(prclNew, (LPRECT)arclNew, cx, cy);

  // Realign hbrGray to the DC's brush origin.
  //
  UnrealizeObject(hbrGray);
  hbrSave = SelectObject(hdc, hbrGray);

  for (i=0; i < 4; i++)
    {
      /* rclNewOld is the result of a new_rect - old_rect subtraction and
       * is basically the part of a side that we want to draw.
       * rclOldNew is the result of a old_rect - new_rect subtraction and
       * is basically the part of a side that we want to erase.
       * fNewOldWhole and fOldNewWhole are true if the corresponding
       * subtraction results in a whole (non-empty) rectangle.
       */
      fNewOldWhole = SubtractRect((LPRECT)&rclNewOld, (LPRECT)&arclNew[i],
	      (LPRECT)&arclOld[i]);
      fOldNewWhole = SubtractRect((LPRECT)&rclOldNew, (LPRECT)&arclOld[i],
	      (LPRECT)&arclNew[i]);

      /* If the results of both subtractions are whole, this might be the
       * nasty case where the rect is both moving and sizing.  We punt on
       * this case because it's both rare enough and innocuous enough that
       * it isn't worth all the additional special-case code.
       */
      if (fNewOldWhole && fOldNewWhole)
	{
	  cEqual = EqualRect((LPRECT)&rclNewOld, (LPRECT)&arclNew[i]) +
			    EqualRect((LPRECT)&rclOldNew, (LPRECT)&arclOld[i]);

	  /* If one (and only one) of the delta rects is the same as the
	   * rect it was derived from, we've hit the moving & sizing case.
	   * Copying the whole old & new rects over the delta rects results
	   * in the entire old rect being erased and the entire new rect
	   * being drawn (i.e. punting).
	   */
	  if (cEqual == 1)
	    {
	      CopyRect((LPRECT)&rclNewOld, (LPRECT)&arclNew[i]);
	      CopyRect((LPRECT)&rclOldNew, (LPRECT)&arclOld[i]);
	    }
	}

      /* Draw the new piece of this side (if there is one). */
      if (fNewOldWhole)
	  PatBlt(hdc, rclNewOld.left, rclNewOld.top, rclNewOld.right -
		   rclNewOld.left, rclNewOld.bottom - rclNewOld.top, PATINVERT);

      /* Erase the old piece of this side (if there is one). */
      if (fOldNewWhole)
	  PatBlt(hdc, rclOldNew.left, rclOldNew.top, rclOldNew.right -
		   rclOldNew.left, rclOldNew.bottom - rclOldNew.top, PATINVERT);
    }
  if (hbrSave)
      SelectObject(hdc, hbrSave);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RedrawFrame() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Called by scrollbars and menus to redraw a windows scroll bar or menu. */

void FAR PASCAL RedrawFrame(HWND hwnd)

{
  /* We always want to call SetWindowPos, even if invisible or iconic,
   * because we need to make sure the WM_NCCALCSIZE message gets sent.
   */
  SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE | SWP_DRAWFRAME);
}
