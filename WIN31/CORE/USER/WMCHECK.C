/****************************************************************************/
/*									    */
/*  WMCHECK.C - 							    */
/*									    */
/*	Window Checkpoint Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  CkptRestore() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

CHECKPOINT * FAR PASCAL CkptRestore(hwnd, rcWindow)

register HWND hwnd;
RECT	      rcWindow;

{
  register CHECKPOINT *pcp;

  /* If it doesn't exist, create it. */
  if ((pcp = (CHECKPOINT *)InternalGetProp(hwnd, PROP_CHECKPOINT, INTERNAL_PROP)) == NULL)
    {
      if ((pcp = (CHECKPOINT *)UserLocalAlloc(ST_CHECKPOINT, LPTR, sizeof(CHECKPOINT))) == NULL)
	  return(NULL);

      if (!InternalSetProp(hwnd, PROP_CHECKPOINT, (HANDLE)pcp, INTERNAL_PROP))
	{
	  LocalFree((HANDLE)pcp);
	  return(NULL);
	}

      /* Initialize it to -1 so first minimize will park the icon. */
      pcp->ptMin.x = -1;
      pcp->ptMin.y = -1;

      pcp->ptMax.x = -1;
      pcp->ptMax.y = -1;

      /* Initialize hwndTitle to NULL so we create a title window on the
       * first minimize of the window
       */
      pcp->hwndTitle = NULL;

      pcp->fDragged = FALSE;
      pcp->fWasMaximizedBeforeMinimized = FALSE;
      pcp->fWasMinimizedBeforeMaximized = FALSE;
      pcp->fParkAtTop = FALSE;

      CopyRect(&pcp->rcNormal, &rcWindow);
    }

  if (TestWF(hwnd, WFMINIMIZED))
    {
      pcp->ptMin.x = rcWindow.left;
      pcp->ptMin.y = rcWindow.top;
    }
  else if (TestWF(hwnd, WFMAXIMIZED))
    {
      pcp->ptMax.x = rcWindow.left;
      pcp->ptMax.y = rcWindow.top;
    }
  else if (!TestWF(hwnd, WFMAXIMIZED|WFMINIMIZED))
      /* Checkpoint the window size */
      CopyRect(&pcp->rcNormal, &rcWindow);

  return(pcp);
}
