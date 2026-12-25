/****************************************************************************/
/*									    */
/*  WMMISC.C -								    */
/*									    */
/*	Miscellaneous Rarely-Used Window Routines			    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  AnyPopup() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API AnyPopup(void)

{
  register HWND hwnd;

  for (hwnd=hwndDesktop->hwndChild; hwnd != NULL; hwnd = hwnd->hwndNext)
    {
      if (hwnd->hwndOwner != NULL && TestWF(hwnd, WFVISIBLE))
	{
	  return(TRUE);
	}
    }

  return(FALSE);
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  SetParent() -                                                           */
/*                                                                          */
/*--------------------------------------------------------------------------*/

HWND API ISetParent(HWND hwnd, HWND hwndNewParent)
/* NOTE: If you have a child window and set its parent to be NULL (the
 * desktop), the WS_CHILD style isn't removed from the window. This bug has
 * been in windows since 2.x. It turns out the apps group depends on this for
 * their combo boxes to work.  Basically, you end up with a top level window
 * that never gets activated (our activation code blows it off due to the
 * WS_CHILD bit).
 */

{
  int  x;
  int  y;
  BOOL fVisible;
  HWND hwndOldParent;
  HWND hwndT;

  /* In 1.0x, an app's parent was null, but now it is hwndDesktop. */
  if (!hwndNewParent)
      hwndNewParent = hwndDesktop;

  if (!CheckHwnd(hwnd) || !CheckHwnd(hwndNewParent))
      return(NULL);

#ifdef NEVER
SetParent() must be callable for any arbitrary window.
Bug #1560 Dated:07-17-89. SANKAR
------------------------------------
  if (!TestwndChild(hwnd))
    {
      return(NULL);
    }
------------------------------------
#endif

  /* Make the thing disappear from original parent. */
  fVisible = ShowWindow(hwnd, FALSE);

  hwndOldParent = hwnd->hwndParent;

  x = hwnd->rcWindow.left - hwndOldParent->rcClient.left;
  y = hwnd->rcWindow.top  - hwndOldParent->rcClient.top;

  UnlinkWindow(hwnd, &hwndOldParent->hwndChild);
  hwnd->hwndParent = hwndNewParent;

  // Make sure a child who's owner is topmost inherits the topmost bit. - 7568
  if (TestWF(hwnd, WFCHILD) && hwnd->hwndOwner &&
      TestWF(hwnd->hwndOwner, WEFTOPMOST))
      SetWF(hwnd, WEFTOPMOST);


  // BACKWARD COMPATIBILITY HACK ALERT
  //
  // All top level windows must be WS_CLIPSIBLINGs bit set.
  // The SDM ComboBox() code calls SetParent() with a listbox
  // window that does not have this set.  This causes problems
  // with InternalInvalidate2() because it does not subtract off
  // the window from the desktop's update region.
  //
  // We must invalidate the DC cache here, too, because if there is
  // a cache entry lying around, its clipping region will be incorrect.
  //
  if ((hwndNewParent == hwndDesktop) && !TestWF(hwnd, WFCLIPSIBLINGS))
    {
      SetWF(hwnd, WFCLIPSIBLINGS);
      InvalidateDCCache(hwnd, IDC_DEFAULT);
    }

  if (hwndNewParent == hwndDesktop && !TestWF(hwnd, WEFTOPMOST))
    {
      /* This is a top level window but it isn't a topmost window so we have
       * to link it below all topmost windows. 
       */
      hwndT=GetLastTopMostWindow();
      LinkWindow(hwnd, hwndT, &hwndNewParent->hwndChild);
    }
  else
      /* If this is a child window or if this is a TOPMOST window, we can link
       * at the head of the parent chain.  
       */
      LinkWindow(hwnd, NULL, &hwndNewParent->hwndChild);

  SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOZORDER | SWP_NOSIZE);

  if (fVisible)
      ShowWindow(hwnd, TRUE);

  return(hwndOldParent);
}

/****************************************************************************/
/* Window Hot Key Support                                                   */
/****************************************************************************/

/* Hot key routines. Hot keys are stored in the pHotKeyList as follows: */
typedef struct
{
  HWND hwnd;
  WORD key;
} HOTKEYSTRUCT;
typedef HOTKEYSTRUCT NEAR *PHOTKEYSTRUCT;

HWND FAR PASCAL HotKeyToWindow(WORD key)
/* effects: Scans the hotkey table and returns the hwnd corresponding to the
 * given hot key.  Returns NULL if no such hot key in the list.  Looks at the
 * current key state array.  
 */
{
  register PHOTKEYSTRUCT phk;
  register int           ckeys=cHotKeyCount;

  if (!ckeys)
      return(0);

  phk = (PHOTKEYSTRUCT)pHotKeyList;

  while (ckeys)
    {
      if (phk->key == key)
          return((TestWF(phk->hwnd, WFVISIBLE)) ? phk->hwnd : NULL);
      /* else */
      phk++;
      ckeys--;
    }

  return(0);
}


PHOTKEYSTRUCT NEAR PASCAL HotKeyHelper(register HWND hwnd)
/* effects: Scans the hot key list and returns a pointer to the entry for the
 * window. 
 */
{
  register PHOTKEYSTRUCT phk;
  int count = cHotKeyCount;

  if (!pHotKeyList)
      return(0);

  phk = (PHOTKEYSTRUCT)pHotKeyList;

  while (count)
    {
      if (phk->hwnd == hwnd)
          return(phk);
      /* else */
      phk++;
      count--;
    }

  return(0);
}

LONG FAR PASCAL SetHotKey(HWND hwnd, WORD key)
/* effects: Set the hot key for this window handle. Replace existing hot key
 * or if key is NULL, delete entry from hot key list.  Return 2 if valid hot
 * key and the hot key already exits and set it, 1 if valid hot key which
 * doesn't exist and set it, 0 if failed and -1 if invalid hot key.  
 */

{
  PHOTKEYSTRUCT phk;
  BOOL          fHotKeyAlreadyExists = FALSE;
  HWND          hwndTemp;

  if (LOBYTE(key) == VK_ESCAPE || 
      LOBYTE(key) == VK_SPACE  ||
      LOBYTE(key) == VK_TAB)
      /* Filter out invalid hotkeys 
       */
      return(-1L);

  if (TestWF(hwnd, WFCHILD))
      /* No hot keys for child windows. 
       */
      return(0L);

  if (!pHotKeyList)
    {
      pHotKeyList = (PSTR)UserLocalAlloc(ST_HOTKEYLIST,
                                         LPTR, sizeof(HOTKEYSTRUCT));
      if (!pHotKeyList)
          return(NULL);
    }

  if (key)
    {
       /* Check if the hot key already exists in the hot key list with a
	* different hwnd that we are currently using... 
	*/
       hwndTemp = HotKeyToWindow(key);
       if (hwndTemp && hwnd != hwndTemp)
           fHotKeyAlreadyExists = TRUE;
    }

  phk = HotKeyHelper(hwnd);

  if (!phk)
    {
      if (!key)
          /* Window doesn't exist in hot key list and key is being set to null
	   * so just return.
	   */
          return(1L);

      /* This window doesn't exist in the hot key struct. We need to alloc a
       * spot for it and point phk at it.  
       */
      phk = (PHOTKEYSTRUCT)LocalReAlloc((HANDLE)pHotKeyList, 
                                        sizeof(HOTKEYSTRUCT)*(cHotKeyCount+1),
                                        LMEM_MOVEABLE| LMEM_ZEROINIT);
      if (phk)
        {
          pHotKeyList = (PSTR)phk;
          phk += cHotKeyCount;
          cHotKeyCount++;
        }
      else
          return(0L);
    }

  if (!key)
    {
      /* Null key so delete this item from the hot key list by copying the
       * last item in the list on top of this item. 
       */
      cHotKeyCount--;
      phk->hwnd = ((PHOTKEYSTRUCT)pHotKeyList)[cHotKeyCount].hwnd;
      phk->key  = ((PHOTKEYSTRUCT)pHotKeyList)[cHotKeyCount].key;
      ((PHOTKEYSTRUCT)pHotKeyList)[cHotKeyCount].hwnd = 0;
      if (!cHotKeyCount)
        {
          LocalFree((HANDLE)pHotKeyList);
          pHotKeyList = NULL;
        }
    }
  else
    {
      /* Add this key to the list */
      phk->hwnd = hwnd;
      phk->key  = key;
    }

  /* Return success 
   */
  if (fHotKeyAlreadyExists)
      return(2L);
  else
      return(1L);
}


WORD FAR PASCAL DWP_GetHotKey(HWND hwnd)
/* effects: Return the hot key for this window if it exists else return NULL. 
 */
{
  PHOTKEYSTRUCT hk;

  hk = HotKeyHelper(hwnd);
  if (!hk)
      return(0L);

  return(hk->key);
}
