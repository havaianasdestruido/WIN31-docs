/****************************************************************************/
/*									    */
/*  WMLIST.C -								    */
/*									    */
/*	Window List Management Routines 				    */
/*									    */
/****************************************************************************/

#include "user.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  InternalBuildHwndList() -				 		    */
/*									    */
/*--------------------------------------------------------------------------*/

PBWL InternalBuildHwndList(PBWL pbwl, HWND* phwnd, HWND hwnd, int flags)
{
  PBWL pbwlT;

  /* NOTE: pbwl->pbwlNext is used as a place to keep
   *	   the phwnd across calls to InternalBuildHwndList().
   *	   This is OK since we don't link pbwl into the list
   *	   of pbwl's until after we've finished enumerating windows.
   */
  for ( ; hwnd != NULL; hwnd = hwnd->hwndNext)
    {
      *phwnd++ = hwnd;

      if (phwnd == pbwl->phwndMax)
	{
	  /* Map phwnd to an offset. */
	  (WORD)phwnd = (WORD)phwnd - (WORD)pbwl;

	  /* Increase size of BWL by CHWND_BWLGROW slots.
	   * (CHWND_BWLGROW + 1) is
	   * added since phwnd is "sizeof(hwnd)" less
	   * than actual size of handle.
	   */
	  pbwlT = (PBWL)LocalReAlloc((HANDLE)pbwl,
		(WORD)phwnd + (CHWND_BWLGROW + 1) * sizeof(HWND),
		LMEM_MOVEABLE);

	  /* Did LocalReAlloc() succeed? */
	  if (pbwlT != NULL)
	      pbwl = pbwlT;		    /* Yes, use new block. */

	  /* Map phwnd back into a pointer. */
	  phwnd = (HWND *)((WORD)pbwl + (WORD)phwnd);

	  /* Did LocalReAlloc() fail? */
	  if (pbwlT == NULL)
	     break;

	  /* Reset phwndMax. */
	  pbwl->phwndMax = phwnd + CHWND_BWLGROW;
	}

      /* Should we step through the Child windows? */
      if ((flags & BWL_ENUMCHILDREN) && hwnd->hwndChild != NULL)
	{
	  pbwl = InternalBuildHwndList(pbwl, phwnd, hwnd->hwndChild, BWL_ENUMLIST | BWL_ENUMCHILDREN);
	  phwnd = (HWND *)pbwl->pbwlNext;
	}

      /* Are we enumerating only one window? */
      if (!(flags & BWL_ENUMLIST))
	  break;
    }

  /* Store phwnd in case it moved. */
  pbwl->pbwlNext = (PBWL)phwnd;

  return(pbwl);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  BuildHwndList() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

#define CHWND_BWLCREATE 32

PBWL FAR PASCAL BuildHwndList(HWND hwnd, int flags)
{
    PBWL pbwl;

    if ((pbwl = pbwlCache) != NULL)
    {
	// We're using the cache now: zero it out.
	//
	pbwlCache = NULL;
    }
    else
    {
	// sizeof(BWL) includes size of one HWND...
	pbwl = (PBWL)UserLocalAlloc(ST_BWL, LMEM_FIXED,
		sizeof(BWL) - sizeof(HWND) + (sizeof(HWND) * CHWND_BWLCREATE));

	if (pbwl == NULL)
	    return pbwl;

	// NOTE: phwndMax is always one less than the actual number
	// of available slots in the BWL to ensure there is room for
	// the (HWND)1 terminator.
	//
	pbwl->phwndMax = &pbwl->rghwnd[CHWND_BWLCREATE - 1];
    }

    pbwl = InternalBuildHwndList(pbwl, pbwl->rghwnd, hwnd, flags);

    // Terminate the end of the list with an (HWND)1
    //
    *((HWND*)pbwl->pbwlNext) = (HWND)1;

    // Link this guy into the list of pbwl's...
    //
    pbwl->pbwlNext = pbwlList;
    pbwlList = pbwl;

    return pbwl;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  FreeHwndList() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL FreeHwndList(PBWL pbwl)
{
    PBWL *ppbwl;

    // Unlink this pbwl from the list...
    //
    for (ppbwl = &pbwlList; *ppbwl; ppbwl = &(*ppbwl)->pbwlNext)
    {
	if (*ppbwl == pbwl)
	{
	    *ppbwl = pbwl->pbwlNext;

	    // If the cache is empty, just save the pbwl there.
	    //
	    if (pbwlCache == NULL)
		pbwlCache = pbwl;
	    else
		LocalFree((HANDLE)pbwl);
	    return;
	}
    }

    // Assert if we couldn't find pbwl in the list...
    //
    Assert(FALSE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  InternalEnumWindow() -				 		    */
/*									    */
/*--------------------------------------------------------------------------*/

typedef BOOL (FAR* LPFNWENUM)(HWND, LONG);

BOOL InternalEnumWindow(HWND hwndNext, WNDENUMPROC lpfn, LPARAM lParam, WORD flags)
{
    register HWND* phwnd;
    register PBWL pbwl;
    BOOL fSuccess = TRUE;

    pbwl = BuildHwndList(hwndNext, flags);

    if (pbwl == NULL)
	return FALSE;

    for (phwnd = pbwl->rghwnd; *phwnd != (HWND)1; phwnd++)
    {
	register HWND hwnd = *phwnd;

	if (hwnd == NULL)
	    continue;

	_asm
	{
	    push    ds
	    mov     ax,ss
	    mov     ds,ax
	    mov     es,ax
	}

	fSuccess = (*lpfn)(hwnd, lParam);

	_asm
	{
	    pop     ds
	}

	if (!fSuccess)
	    break;
    }

    FreeHwndList(pbwl);

    return(fSuccess);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  EnumWindows() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IEnumWindows(WNDENUMPROC lpfn, LPARAM lParam)
{
    /* Loop thru all top-level windows on the screen, passing each hwnd
     * along with lParam to 'lpfn'.
     */
    return(InternalEnumWindow(hwndDesktop->hwndChild, lpfn, lParam,
	    BWL_ENUMLIST));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  EnumChildWindows() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IEnumChildWindows(HWND hwnd, WNDENUMPROC lpfn, LPARAM lParam)
{
    /* Loop thru all child windows of hwnd, passing each child's hwnd
     * along with lParam to 'lpfn'.
     */
    if (hwnd->hwndChild == NULL)
	return FALSE;

    return InternalEnumWindow(hwnd->hwndChild, lpfn, lParam,
	    BWL_ENUMLIST | BWL_ENUMCHILDREN);
}
