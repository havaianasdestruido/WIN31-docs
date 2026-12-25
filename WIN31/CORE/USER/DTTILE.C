/****************************************************************************/
/*									    */
/*  DTTILE.C -								    */
/*									    */
/*	Desktop "Stacking" Routine					    */
/*									    */
/****************************************************************************/

#include "user.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetTiledRect() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL SetTiledRect(hwnd, lprc)

HWND   hwnd;
LPRECT lprc;

{
  register int	x;
  register int	y;
  int		xT;
  int		yT;

  if (cxyGranularity > 1)
    {
      x = (((iwndStack * cxyGranularity) + (cxyGranularity/2) - 1) / cxyGranularity) * cxyGranularity;
      y = (((iwndStack * cxyGranularity) + (cxyGranularity/2) - 1) / cxyGranularity) * cxyGranularity;
    }
  else
    {
      x = iwndStack * (cxSize + cxSzBorderPlus1);
      y = iwndStack * (cyCaption + cySzBorder - cyBorder);
    }

  /* If below upper top left 1/3 of screen, reset. */
  if ((x > (((rcScreen.left*2) + rcScreen.right)/3)) ||
			     (y > (((rcScreen.top*2) + rcScreen.bottom)/3)))
    {
      iwndStack = 0;
      x = 0;
      y = 0;
    }

  /* Since MSDOS is byte aligned, we want nice desktop border
   * around everyone's top and right sides. cxCWMargin, cyCWMargin.
   */
  if (TestCF(hwnd, CFBYTEALIGNCLIENT))
       x = ((x + cxSzBorderPlus1 + 7) & 0xFFF8) - cxSzBorderPlus1;

  xT = (rcScreen.right - rcScreen.left) - cxCWMargin;
  yT = (rcScreen.bottom - rcScreen.top) - rgwSysMet[SM_CYICONSPACING];

  xT = (xT / cxyGranularity) * cxyGranularity;
  yT = (yT / cxyGranularity) * cxyGranularity;

  SetRect(lprc, x, y, xT, yT);

  /* Increment the count of stacked windows. */
  iwndStack++;
}
