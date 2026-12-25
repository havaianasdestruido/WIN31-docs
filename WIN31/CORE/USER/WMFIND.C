/****************************************************************************/
/*									    */
/*  WMFIND.C -								    */
/*									    */
/*	FindWindow() Routine						    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  FindWindow() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

#define CCHMAXNAME	80

HWND API IFindWindow(LPCSTR lpszClass, LPCSTR lpszName)

{
  PBWL		pbwl;
  register HWND *phwnd;
  register HWND hwnd;
  WORD		atomClass;
  char		rgch[CCHMAXNAME];

  /* FindAtom() won't move anyone's DS. */
  if (lpszClass != NULL && (atomClass = FindAtom(lpszClass)) == NULL)
    {
      return(NULL);
    }

  if ((pbwl = BuildHwndList(hwndDesktop->hwndChild, BWL_ENUMLIST)) == NULL)
    {
      return(NULL);
    }

  for (phwnd = pbwl->rghwnd; *phwnd != (HWND)1; phwnd++)
    {
      if (!(hwnd = *phwnd))
	  continue;

      if (lpszClass == NULL || atomClass == hwnd->pcls->atomClassName)
	{
	  if (lpszName == NULL)
	      goto Exit;

	  /* Map segment into DS handle. */
	  SwapHandle(&lpszName);

	  /* This does a SendMessage() which could move everything around. */
	  GetWindowText(hwnd, rgch, CCHMAXNAME);

	  /* Map DS handle into segment. */
	  SwapHandle(&lpszName);

	  /* Return with a window handle. */
	  if (lstrcmpi(lpszName, (LPSTR)rgch) == 0)
	      goto Exit;
	}
    }

  /* We completed the loop without finding it. */
  hwnd = NULL;

Exit:
  FreeHwndList(pbwl);

  return(hwnd);
}
