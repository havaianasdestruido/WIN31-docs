/****************************************************************************/
/*									    */
/*  WINMGR1.C								    */
/*									    */
/*	Resident Windows Management Routines				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  CalcClientRect() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL CalcClientRect(hwnd, lprc)
register HWND hwnd;
LPRECT	      lprc;

{
  register int cp = 0;
  int	       cxFrame;
  int	       cyFrame;
  int	       yTopOld;
  RECT	       rcTemp;
  BOOL	       fBorder;
  HMENU	       hMenu;

  /* Clear all the frame bits. NOTE: The HIBYTE of all these #defines
   * must stay the same for this line to work.
   */
  ClrWF(hwnd, (WFHPRESENT | WFVPRESENT | WFCPRESENT | WFMPRESENT));

  /* If the window is iconic, the client area is the whole window. */
  if (TestWF(hwnd, WFMINIMIZED))
      return;

  /* Calculate the logical width of the border */
  /* Find out if it is a Dlg frame */
  if(TestWF(hwnd, WEFDLGMODALFRAME))
  	cp = (CLDLGFRAME + 2*CLDLGFRAMEWHITE + 1);
  else
  {
      switch(TestWF(hwnd, WFBORDERMASK))
      {
	case LOBYTE(WFCAPTION):
	case LOBYTE(WFBORDER):
		cp = 1;		/* Single border case */
		break;
	case LOBYTE(WFDLGFRAME):
  		cp = (CLDLGFRAME + 2*CLDLGFRAMEWHITE + 1);
		break;		/* Dlg border case */

	/* cp is already 0 for no frame case */
      }
  }

  /* Copy the rect into rcTemp for easy calculations. */
  rcTemp = *lprc;

  /* Save the top so we will know how tall the caption is later */
  yTopOld = rcTemp.top;

  /* Adjustment for the caption */
  if(TestWF(hwnd, WFBORDERMASK) == LOBYTE(WFCAPTION))
      rcTemp.top += (cyCaption - cyBorder);

  /* Consider the thick frame only if no DLG frame */
  if(TestWF(hwnd, WFSIZEBOX) &&
     (!TestWF(hwnd, WEFDLGMODALFRAME)) && 
     (TestWF(hwnd, WFBORDERMASK) != LOBYTE(WFDLGFRAME)))
	cp = clBorder + 1;	

  cxFrame = cxBorder * cp;
  cyFrame = cyBorder * cp;

  InflateRect((LPRECT)&rcTemp, -cxFrame, -cyFrame);

  if (!TestwndChild(hwnd) && (hMenu = GetMenu(hwnd)))
    {
      SetWF(hwnd, WFMPRESENT);
      rcTemp.top += MenuBarCompute(hMenu, hwnd, 
                                   rcTemp.top - yTopOld,
                                   cxFrame,
			           rcTemp.right - rcTemp.left);
    }
  /* Check if there is room for the client area. Need to do this for child and
   * top level windows.
   */
  if (rcTemp.top >= rcTemp.bottom)
    {
      /* There isn't any room for the client area - make it empty */

      // for a window with WS_CAPTION and/or menu and no client area,
      // coords of bottom should get the adjusted value of rcTemp.top
      // fix for #10975 - [lalithar] - 1/9/92
      rcTemp.bottom = rcTemp.top;
      goto end;
    }

  /* Even if WS_THICKFRAME is set, we must treat it as a border; So, the 
   * following check to find the presence of a border automatically removes
   * the need for the sleazy hack commented out below.
   * A part of the fix for Bug #4952 -- SANKAR -- 06/14/91 --
   */
  fBorder = (TestWF(hwnd, WFBORDER) || TestWF(hwnd, WFSIZEBOX)) 
  	    && (!TestWF(hwnd, WEFDLGMODALFRAME));

  if (TestWF(hwnd, WFHSCROLL) && (rcTemp.bottom - rcTemp.top > cyHScroll))
    {
      SetWF(hwnd, WFHPRESENT);
      rcTemp.bottom -= (cyHScroll - (fBorder ? cyBorder : 0));
    }

  if (TestWF(hwnd, WFVSCROLL))
    {
      SetWF(hwnd, WFVPRESENT);
      rcTemp.right -= (cxVScroll - (fBorder ? cxBorder : 0));
    }

  SetWF(hwnd, WFCPRESENT);

#ifdef NEVER
  /*-------------------------COMMENTED OUT --------------------------------*/
  /* The following hack is commented out: It is not required anymore because
   * of the fix made above for Bug #4952.
   */
  /* This sleazy hack is to solve a bug with sizeable multiline edit controls
   * and sizeable child windows which don't have a border.  both we getting
   * a client area which was too small by a border width on the right and
   * bottom sides.
   */
  if (TestWF(hwnd, WFSIZEBOX) && 
      !(TestWF(hwnd, WFBORDER) && (!TestWF(hwnd, WEFDLGMODALFRAME))))
    {
      rcTemp.bottom += cyBorder;
      rcTemp.right += cxBorder;
    }
  /*----------------------------------------------------------------------*/
#endif

end:
  /* Now copy the rect back into lprc */
  *lprc = rcTemp;
}
