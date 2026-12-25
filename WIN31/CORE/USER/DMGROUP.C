/****************************************************************************/
/*									    */
/*  DMGROUP.C - 							    */
/*									    */
/*	Dialog Group and Tab Group Functions				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "dlgmgr.h"


/*
**----------------------------------------------------------------------------
**
** UT_PrevGroupItem() -
**
** 1) If NO current item, return the last item in the dialog window
** 2) If current item is NOT the start of a group, return the previous item
** 3) Else current item IS the start of a group --
**    Walk forward through the dialog items until the same item or the start
**    of a new group is encountered; return the item found JUST BEFORE that
**
**----------------------------------------------------------------------------
*/

HWND UT_PrevGroupItem(HWND hwndDlg, HWND hwndCurrent)
{
   register HWND  hwnd,
                  hwndPrev;

   if (!hwndCurrent || !TestWF(hwndCurrent, WFGROUP))
      return(PrevChild(hwndDlg, hwndCurrent));

   hwndPrev = hwndCurrent;

   while (TRUE)
   {
      hwnd = NextChild(hwndDlg, hwndPrev);

      if (TestWF(hwnd, WFGROUP) || hwnd == hwndCurrent)
	      return(hwndPrev);

      hwndPrev = hwnd;
   }
}


/*
**----------------------------------------------------------------------------
**
** UT_NextGroupItem() -
**
** 1) If NO current item, return the first item in the dialog window
** 2) If item after current item is NOT the start of a group, return that item
** 3) Else item after current item IS the start of a group --
**    Walk backward through the dialog items until the same item or the start
**    of a new group is encountered; return the item found JUST BEFORE that
**
**----------------------------------------------------------------------------
*/

HWND UT_NextGroupItem(HWND hwndDlg, HWND hwndCurrent)
{
   register HWND  hwnd,
                  hwndNext;
  
   hwnd = NextChild(hwndDlg, hwndCurrent);

   if (!hwndCurrent || !TestWF(hwnd, WFGROUP))
      return(hwnd);

   hwndNext = hwndCurrent;

   while (!TestWF(hwndNext, WFGROUP))
	{
      hwnd = PrevChild(hwndDlg, hwndNext);

	   if (hwnd == hwndCurrent)
         return(hwndNext);

      hwndNext = hwnd;
   }
   return(hwndNext);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetNextDlgTabItem() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API IGetNextDlgTabItem(hwndDlg, hwnd, fPrevious)

register HWND hwndDlg;
register HWND hwnd;
BOOL	      fPrevious;

{
    HWND hwndStart;

    hwnd = hwndStart = GetFirstLevelChild(hwndDlg, hwnd);
    
    if (!hwnd)
    {
        if (fPrevious)
            hwndStart = NextChild(hwndDlg, NULL);
        else
            hwndStart = PrevChild(hwndDlg, NULL);
    }

    do
    {
        if (fPrevious)
	        hwnd = PrevChild(hwndDlg, hwnd);
        else
	        hwnd = NextChild(hwndDlg, hwnd);
    }   while (hwnd != hwndStart && (!TestWF(hwnd, WFTABSTOP)  ||
				    TestWF(hwnd, WFDISABLED) ||
				   !TestWF(hwnd, WFVISIBLE)));
    return(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetNextDlgGroupItem() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API IGetNextDlgGroupItem(hwndDlg, hwnd, fBackwards)

register HWND  hwndDlg;
register HWND  hwnd;
BOOL	         fBackwards;

{
   HWND hwndCurrent;
   BOOL fOnceAround = FALSE;

   hwnd = hwndCurrent = GetFirstLevelChild(hwndDlg, hwnd);

   do
   {
      if (fBackwards)
	      hwnd = UT_PrevGroupItem(hwndDlg, hwnd);
      else
	      hwnd = UT_NextGroupItem(hwndDlg, hwnd);

      if (hwnd == hwndCurrent)
	      fOnceAround = TRUE;

      if (!hwndCurrent)
         hwndCurrent = hwnd;
  
   } while (!fOnceAround && ((TestWF(hwnd, WFDISABLED) || !TestWF(hwnd, WFVISIBLE))));

   return(hwnd);
}
