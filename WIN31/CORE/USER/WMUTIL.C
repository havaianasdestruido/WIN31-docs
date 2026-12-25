/****************************************************************************/
/*									    */
/*  WMUTIL.C -								    */
/*									    */
/*	Window Management Utility Routines				    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  AdjustSize() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Make sure that *lpcx and *lpcy are within the legal limits. */

void FAR PASCAL AdjustSize(hwnd, lpcx, lpcy)

HWND  hwnd;
LPINT lpcx;
LPINT lpcy;

{
  POINT	       ptmin;
  POINT	       ptmax;
  register int cx;
  register int cy;

  /* If this window is sizeable or if this window is tiled, check size */
  if (TestwndTiled(hwnd) || TestWF(hwnd, WFSIZEBOX))
    {
      /* Get size info from hwnd */
      InitSendValidateMinMaxInfo(hwnd);

      cx = *lpcx;
      cy = *lpcy;

      if (TestWF(hwnd, WFMINIMIZED))
	{
	  ptmin = rgptMinMaxWnd[0];
	  ptmax = rgptMinMaxWnd[1];
	}
      else
	{
	  ptmin = rgptMinMaxWnd[3];
	  ptmax = rgptMinMaxWnd[4];
	}

      /* Make sure we're less than the max */
      if (cx > ptmax.x)
	  cx = ptmax.x;
      if (cy > ptmax.y)
	  cy = ptmax.y;

      /* Make sure we're greater than the min */
      if (cx < ptmin.x)
	  cx = ptmin.x;
      if (cy < ptmin.y)
	  cy = ptmin.y;

      *lpcx = cx;
      *lpcy = cy;
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  BcastCopyString() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Copy strings which are going to be Broadcast into USER's DS to prevent
 * EMS problems when switching tasks.
 */

HANDLE FAR PASCAL BcastCopyString(lParam)

LPARAM lParam;

{
  LPSTR		  ptrbuf;
  register int	  len;
  register HANDLE hMem;

  len = lstrlen((LPSTR)lParam) + 1;

  if ((hMem = GlobalAlloc(GMEM_FIXED | GMEM_LOWER, (LONG)len)) == NULL)
      return(NULL);

  /* Get the address of the allocated block. */
  ptrbuf = GlobalLock(hMem);
  LCopyStruct((LPSTR)lParam, ptrbuf, len);

  return(hMem);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  InitPwSB() -							    */
/*									    */
/*  NOTE: See description of what is stored in rgwScroll in winsbctl.c      */
/*									    */
/*--------------------------------------------------------------------------*/

int * FAR PASCAL InitPwSB(hwnd)

register HWND hwnd;

{
  register int *pw;

  if (hwnd->rgwScroll)
      /* If memory is already allocated, don't bother to do it again. 
       */
      return(hwnd->rgwScroll);

  if ((hwnd->rgwScroll = pw = (int *)UserLocalAlloc(ST_WND, LPTR, 7 * sizeof(int))) != NULL)
    {
      /*  rgw[0] = 0;  */  /* LPTR zeros all 6 words */
      /*  rgw[1] = 0;  */
      /*  rgw[3] = 0;  */
      /*  rgw[4] = 0;  */
      /*  rgw[6] = 0;  Enable/Disable Flags */
      pw[2] = pw[5] = 100;
    }

  return(pw);
}



