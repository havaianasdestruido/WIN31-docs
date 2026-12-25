/*****************************************************************************/
/*									     */
/*  WMALIGN.C								     */
/*									     */
/*	Client Area Alignment Routines					     */
/*									     */
/*****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*---------------------------------------------------------------------------*/
/*									     */
/*  CheckByteAlign() -							     */
/*									     */
/*---------------------------------------------------------------------------*/

/* This function checks that windows whose class specify byte alignment have
 * their window rects or client areas (depending on which class flag) aligned
 * on byte boundaries.	It favors byte aligning the window rect over the client
 * area, if both class flags are on.
 */

void FAR PASCAL CheckByteAlign(hwnd, lprc)

register HWND	hwnd;
LPRECT		lprc;

{
  register int xClient;
  int	       cl = 0;
  int	       xByte;
  BYTE	       cMask;

  if (oemInfo.ScreenBitCount >= 8)
      /* If 8 bpp or greater depth, byte alignment really doesn't buy us much.
       * We should query the driver for the type of alignment it wants but...
       */
      return;

  if (TestCF(hwnd, CFBYTEALIGNWINDOW))
      xClient = lprc->left;
  else if (TestCF(hwnd, CFBYTEALIGNCLIENT))
    {
      /* Check if a SizeBox exists */
      if (TestWF(hwnd, WFSIZEBOX))
	 cl = clBorder + 1;
      else
	{
	    /* Check if a border exists */
	    if(((cMask = (TestWF(hwnd, WFBORDERMASK))) == LOBYTE(WFCAPTION)) ||
	       (cMask == LOBYTE(WFBORDER)))
			cl = 1;
	}

      /* If it is a DLG frame, it should over-ride the THICK FRAME */
      /* Check if a DLGFRAME exists */
      if((TestWF(hwnd, WFBORDERMASK) == LOBYTE(WFDLGFRAME)) ||
         TestWF(hwnd, WEFDLGMODALFRAME))
	    cl = (CLDLGFRAME + 2*CLDLGFRAMEWHITE + 1);

      xClient = lprc->left + (cxBorder * cl);
    }
  else
      return;

  xByte = ((xClient + 4) & 0xFFF8) - xClient;
  OffsetRect(lprc, xByte, 0);
}
