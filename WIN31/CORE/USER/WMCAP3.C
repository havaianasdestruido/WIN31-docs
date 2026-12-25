/************************************************************************/
/*	File: WMCap3.c							*/
/*		This file contains the routines for the Fast Window     */
/*	frame drawing stuff.						*/
/*	Written by: Sankar.						*/
/*	Written on: 03/28/91.						*/
/************************************************************************/

#include  "user.h"

#ifdef FASTFRAME
/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawHorPartOfFrame() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/
void NEAR PASCAL DrawHorPartOfFrame(HDC		 hdc, 
				    int		 iTop, 
				    int		 iWidth, 
				    PFRAMEBITMAP pFrameInfo)
{
  int   iLeft = 0;
  /* Draw the left part of the Horizontal part of Window Frame */
  BitBlt(hdc, 0, iTop, pFrameInfo->dx, pFrameInfo->dy, 
  	 hdcBits, pFrameInfo->x, pFrameInfo->y, SRCCOPY);
  iLeft = pFrameInfo->dx;
  iWidth -= pFrameInfo->dx;
  pFrameInfo++; /* Move the ptr to the right hand side bitmap */
  BitBlt(hdc, iLeft, iTop, iWidth, pFrameInfo->dy,
  	 hdcBits, pFrameInfo->x+pFrameInfo->dx - iWidth, pFrameInfo->y, 
	 SRCCOPY);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawVertPartOfFrame() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/
void NEAR PASCAL DrawVertPartOfFrame(HDC	  hdc, 
				     int	  iTop,
				     int	  iLeft, 
				     int	  iHeight, 
				     PFRAMEBITMAP pFrameInfo)
{
  /* Draw the top part of the vertical part of Window Frame */
  BitBlt(hdc, iLeft, iTop, pFrameInfo->dx, pFrameInfo->dy, 
  	 hdcBits, pFrameInfo->x, pFrameInfo->y, SRCCOPY);
  iHeight -= (pFrameInfo->dy + iTop*2);
  iTop += pFrameInfo->dy;
  pFrameInfo += 2; /* Move the ptr to the bottom side bitmap */
  BitBlt(hdc, iLeft, iTop, pFrameInfo->dx, iHeight,
  	 hdcBits, pFrameInfo->x, pFrameInfo->y + (pFrameInfo->dy - iHeight), 
	 SRCCOPY);
}
#endif  /* FASTFRAME */

/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawCaption() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

#define CCHCAPTIONMAX  80

void FAR PASCAL DrawCaption(hwnd, hdc, wDrawBorderOrCap, fActive)

register HWND hwnd;
register HDC  hdc;
WORD	      wDrawBorderOrCap;
BOOL	      fActive;

{
  int	  cx;
  int	  cy;
  int	  cch;
  int	  dxBmZ;
  int	  cxFull;
  int	  cxHalf;
  int     cxRight;
  int	  cybmTop;
  BOOL	  fMin;
  BOOL	  fMax;
  RECT	  rcWindow;
  RECT	  rctemp;
  HBRUSH  hBrush;
  char	  rgch[CCHCAPTIONMAX];
  int     cxBmR, cxBmZ;
  LONG    clrOldText;
  LONG    clrOldBk;

#ifdef FASTFRAME
  int     iActive;
  HBITMAP hOldBitmap;
  BOOL    fUseFastFrame = TRUE;

  iActive = (fActive ? 0 : 1);
#endif

  // If we are minimized, or if a parent is minimized or invisible,
  // nothing to draw.
  //
  if (TestWF(hwnd, WFMINIMIZED) || !IsVisible(hwnd, FALSE))
      return;

  /* Get the window rect offset at 0,0. */
  GetWindowRect(hwnd, &rcWindow);
  OffsetRect(&rcWindow, -rcWindow.left, -rcWindow.top);

#ifdef FASTFRAME
  /* If Check if the FastFrame bitmaps we have are large enough to frame
   * the given window;
   */
  if(fFastFrame)
    {
      /* Check if the Window is too small or too big to draw with the
       * FastFrame bitmaps. If so, resort to old method of drawing.
       * Fix for Bug #7186 -- SANKAR -- 05-07-91 --
       */
      /* Also, if window is too small and we use FastFrame code, then the 
       * notchings we draw may not be symmetric. That's why we multiply by 2.
       */
      if((rcWindow.right  < (Frame.ActBorderH[0].dx * 2)) ||
         (rcWindow.bottom < ((Frame.ActBorderH[0].dy+Frame.ActBorderV[0].dy) * 2)) ||
         (rcWindow.right > rgptMinMax[1].x) || 
         (rcWindow.bottom > rgptMinMax[1].y))
          fUseFastFrame = FALSE;  /* Don't attempt to use fast frame code */
    }
  else
    fUseFastFrame=FALSE;
#endif	/* FASTFRAME */

  /* Draw the Window frame. */
  /* Are we dealing with a framed dialog box? */
  if ((TestWF(hwnd, WFBORDERMASK) == (BYTE)LOBYTE(WFDLGFRAME)) ||
      (TestWF(hwnd, WEFDLGMODALFRAME)))
    {
#ifdef FASTFRAME
      if(fUseFastFrame)
        {
          if(!(hOldBitmap = SelectObject(hdcBits, Frame.hFrameBitmap[FB_DLG_HORZ][iActive])))
	      goto FreeFrameBitmaps;
      	  DrawHorPartOfFrame(hdc, 0, rcWindow.right, &Frame.DlgFrameH[0]);
      	  DrawHorPartOfFrame(hdc, rcWindow.bottom - Frame.DlgFrameH[0].dy, 
      			         rcWindow.right, &Frame.DlgFrameH[2]);
      	  SelectObject(hdcBits, Frame.hFrameBitmap[FB_DLG_VERT][iActive]);
      	  DrawVertPartOfFrame(hdc, Frame.DlgFrameH[0].dy, 0, rcWindow.bottom, &Frame.DlgFrameV[0]);
     	  DrawVertPartOfFrame(hdc, Frame.DlgFrameH[0].dy, rcWindow.right - Frame.DlgFrameV[0].dx, 
      				rcWindow.bottom, &Frame.DlgFrameV[1]);
      	  InflateRect(&rcWindow, -(1+CLDLGFRAME)*cxBorder, -(1+CLDLGFRAME)*cyBorder);
	  if(hOldBitmap)
      	      SelectObject(hdcBits, hOldBitmap);
        }
      else  /* fUseFastFrame */
        {
#endif  /* FASTFRAME */
  	  if ((wDrawBorderOrCap & NC_DRAWFRAME) && ((TestWF(hwnd, WFBORDERMASK) != 0) ||
		      (TestWF(hwnd, WEFDLGMODALFRAME) != 0)))
      	      DrawFrame(hdc, &rcWindow, 1, DF_WINDOWFRAME);
      	  /* Draw the double-sided fixed dialog border. */

      	  InflateRect(&rcWindow, -cxBorder, -cyBorder);

      	  DrawFrame(hdc, &rcWindow, CLDLGFRAME,
                            (fActive ? DF_ACTIVECAPTION : DF_INACTIVECAPTION));
      	  /* Draw the Active/Inactive border. */
      	  InflateRect(&rcWindow, -(cxBorder * CLDLGFRAME),
                             -(cyBorder * CLDLGFRAME));

#ifdef FASTFRAME      
    	}
#endif

      /* If no caption so return. */
      if(TestWF(hwnd, WFBORDERMASK) != LOBYTE(WFCAPTION))
          return;

      /* Below the caption, we patblt a black line which separates the caption
       * from the client area of the window. We are off by a border width when
       * dealing with these captioned dialog boxes so we fix it here.
       * Otherwise, we end up drawing the black border in the client area and
       * it gets erased in ERASEBACKGROUND processing... 
       */
      rcWindow.top -= cyBorder;
      /* Fill in the window background color border around the caption */
      /* There are really 3 rects surrounding the caption text. To eliminate
         flicker we may want to draw the three rects individually ... */
      /* Let's see how this looks before adding the extra code... */
      rctemp = rcWindow;
      rctemp.bottom = rctemp.top + cyCaption;
      FillRect(hdc, &rctemp, sysClrObjects.hbrWindow);
    }
  else   /* WFSIZEBOX to be ignored if it has a DLG frame */
    {
#ifdef FASTFRAME
      if (fUseFastFrame)
        {
   	  /* Does the Window have a sizing frame? */
          if (TestWF(hwnd, WFSIZEBOX))
     	    {
              if (wDrawBorderOrCap & NC_DRAWFRAME)
                {
                  if(!(hOldBitmap = SelectObject(hdcBits, Frame.hFrameBitmap[FB_HORZ][iActive])))
                      goto FreeFrameBitmaps;
                  DrawHorPartOfFrame(hdc, 0, rcWindow.right, &Frame.ActBorderH[0]);
                  DrawHorPartOfFrame(hdc, rcWindow.bottom - Frame.ActBorderH[0].dy,
                                 rcWindow.right, &Frame.ActBorderH[2]);
                  SelectObject(hdcBits, Frame.hFrameBitmap[FB_VERT][iActive]);

                  DrawVertPartOfFrame(hdc, Frame.ActBorderH[0].dy, 0, rcWindow.bottom, &Frame.ActBorderV[0]);
                  DrawVertPartOfFrame(hdc, Frame.ActBorderH[0].dy, rcWindow.right - Frame.ActBorderV[0].dx,
                                rcWindow.bottom, &Frame.ActBorderV[1]);
                  if(hOldBitmap)
                      SelectObject(hdcBits, hOldBitmap);
                }
            }
    	  else	/* Does not have a thick border */
     	    {
       	      /* Draw the outer Window frame if it is neither a Modal dialog frame
               * nor a sizing border */
	      /* A part of the Fix for Bug #6787 --SANKAR-- 05/3/91 -- */
              if ((wDrawBorderOrCap & NC_DRAWFRAME) && ((TestWF(hwnd, WFBORDERMASK) != 0) ||
		      (TestWF(hwnd, WEFDLGMODALFRAME) != 0)))
                  DrawFrame(hdc, &rcWindow, 1, DF_WINDOWFRAME);
     	    }
        }
      else
        {
#endif  /* FASTFRAME */
          // Draw the border...
          //
          if ((wDrawBorderOrCap & NC_DRAWFRAME) &&
                  ((TestWF(hwnd, WFBORDERMASK) != 0) ||
                   (TestWF(hwnd, WEFDLGMODALFRAME) != 0)) )
            {
      	      DrawFrame(hdc, &rcWindow, 1, DF_WINDOWFRAME);
            }

          // Draw the size border...
          //
          if (TestWF(hwnd, WFSIZEBOX) && (wDrawBorderOrCap & NC_DRAWFRAME))
     	    {
              InflateRect(&rcWindow, -cxBorder, -cyBorder);
              DrawFrame(hdc, &rcWindow, clBorder,
                      (fActive ? DF_ACTIVEBORDER : DF_INACTIVEBORDER));

              InflateRect(&rcWindow, -(cxSzBorder - cxBorder), -(cySzBorder - cyBorder));
              DrawFrame(hdc, &rcWindow, 1, DF_WINDOWFRAME);
              InflateRect(&rcWindow, cxSzBorder, cySzBorder);

              hBrush = SelectObject(hdc, sysClrObjects.hbrWindowFrame);

#define CornBlt(x, y, cx, cy) PatBlt(hdc, x, y, cx, cy, PATCOPY);

              // Now separate off the diagonal drag areas of the size border.
              //
              // Top edge lines...
              //
              CornBlt(rcWindow.left + cxSize + cxSzBorderPlus1,
                      rcWindow.top + cyBorder,
                      cxBorder,
                      cySzBorder - cyBorder);
              CornBlt(rcWindow.right - cxSize - cxSzBorderPlus1 - cxBorder,
                      rcWindow.top + cyBorder,
                      cxBorder,
                      cySzBorder - cyBorder);

              // Right edge lines...
              //
              CornBlt(rcWindow.right - cxSzBorder,
                      rcWindow.top + cySize + cySzBorderPlus1,
                      cxSzBorder - cxBorder,
                      cyBorder);
              CornBlt(rcWindow.right - cxSzBorder,
                      rcWindow.bottom - cySize - cySzBorderPlus1 - cyBorder,
                      cxSzBorder - cxBorder,
                      cyBorder);

              // Bottom edge lines...
              //
              CornBlt(rcWindow.left + cxSize + cxSzBorderPlus1,
                      rcWindow.bottom - cySzBorder,
                      cxBorder,
                      cySzBorder - cyBorder);
              CornBlt(rcWindow.right - cxSize - cxSzBorderPlus1 - cxBorder,
                      rcWindow.bottom - cySzBorder,
                      cxBorder,
                      cySzBorder - cyBorder);

              // Left edge lines...
              //
              CornBlt(rcWindow.left + cxBorder,
                      rcWindow.top + cySize + cySzBorderPlus1,
                      cxSzBorder - cxBorder,
                      cyBorder);
              CornBlt(rcWindow.left + cxBorder,
                      rcWindow.bottom - cySize - cySzBorderPlus1 - cyBorder,
                      cxSzBorder - cxBorder,
                      cyBorder);

              SelectObject(hdc, hBrush);
#undef CornBlt
     	    }
#ifdef FASTFRAME
    	}
#endif  /* FASTFRAME */

        // Inset rcWindow if we have a size border...
        //
        if (TestWF(hwnd, WFSIZEBOX))
            InflateRect(&rcWindow, -cxSzBorder, -cySzBorder);

    } /* else */

  /* Doth the Window need a caption? */
  if ((TestWF(hwnd, WFBORDERMASK) != (BYTE)LOBYTE(WFCAPTION)) ||
      !(wDrawBorderOrCap & NC_DRAWCAPTION))
      return;

  /* Rules: 1) We want the caption, including the text, to overlap
   *	       the frame by cyBorder pixels.
   *	    2) When we draw active/deactive window information, we
   *	       don't want to overlap the frame at all.
   *	    3) We want rcWindow.left to be inside the frame.
   *	    4) We want rcWindow.right to share cxBorder pixels with the frame.
   */

  rcWindow.left += cxBorder;

  /* Calc the y for the bitmaps, calc where the bottom is, calc
   * the y for the text.
   */
  cybmTop = rcWindow.top + cyCaption - cySize - cyBorder;
  rcWindow.bottom = rcWindow.top + cyCaption - cyBorder;

  /* Save the width of bmFull.cx + border. */
  cxFull = cxSize + cxBorder;
  fMin = (TestWF(hwnd, WFMINBOX) != 0);
  fMax = (TestWF(hwnd, WFMAXBOX) != 0);
  cxRight = cxBorder + ((fMin + fMax) * cxFull);

#ifdef FASTFRAME
  if (fUseFastFrame)
    {
      int   iIndex;
      int   iWidth;
      int   xOffset;

      /* Check if the caption has a SYS MENU bitmap */
      iIndex = 0;	/* Pickup the Area 0 */
      xOffset = 0;
      if (TestWF(hwnd, WFSYSMENU))
        {
	  if (TestwndChild(hwnd))
            /* Use the child system menu icon */
	    iIndex = 2; /* Pick up the Area 2 */
	}
      else
        /* Skip the SysMenu bitmap */
	xOffset = cxSize+cxBorder;

      rcWindow.right -= ((fMax ? oemInfo.bmZoom.cx : 0) + (fMin ? oemInfo.bmReduce.cx :0) + cxBorder);

      iWidth = rcWindow.right - rcWindow.left;

      /* Select the bitmap into hdcBits */
      if(!(hOldBitmap = SelectObject(hdcBits, Frame.hFrameBitmap[FB_CAPTION][(fActive ? FB_ACTIVE : FB_INACTIVE)])))
          goto FreeFrameBitmaps;
      /* BitBlt the SYSMENU and the Caption bar */
      BitBlt(hdc, rcWindow.left, rcWindow.top+cyBorder, iWidth, Frame.CaptionInfo[iIndex].dy,
      	     hdcBits, Frame.CaptionInfo[iIndex].x + xOffset, Frame.CaptionInfo[iIndex].y, SRCCOPY);

      /* Now we must select the Min/Max/Restore buttons at the end of caption */
      /* Pickup the index of the correct bitmaps:
       * The index corresponds to the area of Caption bitmap to be used.
       * 0 => No bitmap
       * 1 => Min and Max bitmaps 
       * 3 => Min and Restore Bitmaps
       * 4 => Min bitmap alone
       * 5 => Max bitmap alone.
       * 6 => Restore bitmap alone
       */
      if(fMax)
        {
      	  if(TestWF(hwnd, WFMAXIMIZED))
	      iIndex = (fMin ? 3 : 6);
	  else
	      iIndex = (fMin ? 1 : 5);
	}
      else
	  iIndex = (fMin ? 4 : 0);

      if(iIndex)
        {
	  /* Draw the bitmaps */
	  BitBlt(hdc, rcWindow.right, rcWindow.top+cyBorder, Frame.CaptionInfo[iIndex].dx, Frame.CaptionInfo[iIndex].dy,
	  	 hdcBits, Frame.CaptionInfo[iIndex].x, Frame.CaptionInfo[iIndex].y, SRCCOPY);
	}
      if(hOldBitmap)
          SelectObject(hdcBits, hOldBitmap);
      /* Adjust rcWindow.left only if there is a SYSMENU; Otherwise, the 
       * caption text will not be centered.
       * Fix for Bug #7629 --SANKAR-- 05/28/91 --
       */
      if (TestWF(hwnd, WFSYSMENU))
          rcWindow.left += cxSize + cxBorder;
    }
  else
    {
#endif  /* FASTFRAME */
      /* Old code */
      /* Store the deselected brush in hBrush. */
      hBrush = SelectObject(hdc, sysClrObjects.hbrWindowFrame);

      /* Draw the line between the caption and the menu. */
      PatBlt(hdc, rcWindow.left, rcWindow.bottom, 
			     rcWindow.right - rcWindow.left - cxBorder,
			     cyBorder, PATCOPY);

      /* Draw the system menu and size box if needed. */
      clrOldBk   = SetBkColor(hdc, sysColors.clrWindowText);
      clrOldText = SetTextColor(hdc, sysColors.clrWindow);

      /* bmFull bitmap is twice as long as cySize: it has both the system
       * menu bitmap and the MDI sysmenu bitmap (a minus sign).
       */
      if (TestWF(hwnd, WFSYSMENU))
        {
      	  cxHalf = 0;
      	  if (TestwndChild(hwnd))
            /* Use the child system menu icon
	     */
	      cxHalf = cxSize;


      	  /* Paint vertical line between system menu and caption bar text box.
       	   */
      	  PatBlt(hdc, 
             rcWindow.left+cxFull-cxBorder, rcWindow.top+cyBorder, 
             cxBorder, cyCaption-cyBorder, PATCOPY);


      	  /* Blt the system menu icon.
       	   */
      	  BitBlt(hdc, rcWindow.left, cybmTop, cxSize, cySize,
                hdcBits, resInfo.dxClose + cxHalf, 0, SRCCOPY);

      	  rcWindow.left += cxFull;
    	}

      /* Add the zoom and reduce bitmaps. */
      if (fMin || fMax)
    	{
      	  if (TestWF(hwnd, WFMAXIMIZED))
	    {
	      /* Window is maximized so draw the restore bitmap. */
	      dxBmZ = resInfo.dxRestore;
              cxBmZ = oemInfo.bmRestore.cx;
	    }
      	  else
	    {
	      /* Draw the zoom bitmap. */
	      dxBmZ = resInfo.dxZoom;
              cxBmZ = oemInfo.bmZoom.cx;
	    }
      
          cxBmR = oemInfo.bmReduce.cx;  /* The width of Reduce bitmap */
      	  rcWindow.right -= (fMin ? cxBmR : 0) + (fMax ? cxBmZ : 0) + cxBorder;

      	  if (fMin)
            {
              BitBlt(hdc, rcWindow.right, cybmTop, cxBmR, cySize,
                    hdcBits, resInfo.dxReduce, 0, SRCCOPY);
            }
      	  if (fMax)
            {
              BitBlt(hdc, rcWindow.right + (fMin ? cxBmR : 0),
                    cybmTop, cxBmZ, cySize, hdcBits, dxBmZ, 0, SRCCOPY);
            }
    	}
      else
          rcWindow.right -= cxBorder;

      /* Restore the original brush. */
      SelectObject(hdc, hBrush);
      /* And colors */
      SetBkColor(hdc, clrOldBk);
      SetTextColor(hdc, clrOldText);
#ifdef FASTFRAME
    }  /* Old code ends here */
#endif  /* FASTFRAME */

  /* Compute the space the text will use, and what's left over. */
  cx = rcWindow.right - rcWindow.left;

  if (cx <= 0)
      return;       /* nothing to do - no room for text */

  /* ***** HACK HACK HACK HACK..... (cough)
   * If this is coming from the Atl+Tab handler, don't send the
   * message to get the window text, just get it from the window
   * structure directly.  This prevents task switches which
   * screws up extended memory stack management.
   */
  if (hwndAltTab != NULL)
    {
      cch = TextCopy(hwnd->hName, rgch, CCHCAPTIONMAX - 1);
    }
  else
      cch = GetWindowText(hwnd, (LPSTR)rgch, CCHCAPTIONMAX - 1);

  /* Calculate the size of the caption box. */
  if (cch != 0)
    {
      /* Subtract one for rounding off when we divide by 2 */
      if ((cy = (cyCaption - cySysFontChar - 1) / 2) < 0)
          cy = 0;

      /* Allow proportional fonts. */
      cx = ((cx - (int)(LOWORD(GetTextExtent(hdc,
                                             (LPSTR)rgch, cch)))) / 2)
                                                            - cxBorder;
      if (cx < 0)
          cx = 0;
    }

#ifdef FASTFRAME
  if(!fUseFastFrame)
    {
#endif  /* FASTFRAME */

      /* Draw the area on the sides of the text, the inactive/active indicators.*/
      hBrush = fActive ? sysClrObjects.hbrActiveCaption : 
	             sysClrObjects.hbrInactiveCaption;
      UnrealizeObject(hBrush);

      /* Add cyBorder to rcWindow.top so we don't draw on the frame. */
      rcWindow.top += cyBorder;
      FillRect(hdc, &rcWindow, hBrush);

#ifdef FASTFRAME
    }
  else
      rcWindow.top += cyBorder;
#endif  /* FASTFRAME */

  /* Draw the Text and the background underneath it. Draw after we
   * draw the other bars in case the IntersectClipRect returns.
   */
  if (cch != 0)
    {
      /* We want text on the y frame part of the caption too, so inflate
       * by cyBorder.  Inflate inwards by -cx to center in on the text box.
       */
      InflateRect(&rcWindow, -cx, 0);

      clrOldText = SetTextColor(hdc, fActive ? sysColors.clrCaptionText : 
                                            sysColors.clrInactiveCaptionText);

      SetBkMode(hdc, TRANSPARENT);

      ExtTextOut(hdc, rcWindow.left + cxBorder, rcWindow.top + cy,
                 ETO_CLIPPED, 
                 &rcWindow, (LPSTR)rgch, cch, (LPINT)NULL);

      SetTextColor(hdc, clrOldText);
    }
  return;

#ifdef FASTFRAME
FreeFrameBitmaps:
  /* We failed in using the FastFrame bitmaps; So, let us free them and
   * then try to draw the frames using the old code.
   */
  DeleteFrameBitmaps(FB_HORZ, FB_CAPTION);
  Frame.clBorderWidth = 0;  /* No bitmaps exist */
  fFastFrame = FALSE;
  /* Now attempt to draw the frame the way */
  DrawCaption(hwnd, hdc, wDrawBorderOrCap, fActive); /* Call it recursively */
#endif  /* FASTFRAME */
}
