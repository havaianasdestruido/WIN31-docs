/****************************************************************************/
/*									    */
/*  CBVIEWER.C -							    */
/*									    */
/*	Clipboard Viewer Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetClipboardOwner() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

#ifdef LATER
// Assemblyize this and some of the other rinky-dink clipboard routines
#endif

HWND API GetClipboardOwner()

{
  return(hwndClipOwner);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetClipboardViewer() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API GetClipboardViewer()

{
  return(hwndClipViewer);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetClipboardViewer() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API ISetClipboardViewer(register HWND hwndNewClipViewer)

{
  register HWND hwndOld;

  if (CheckHwndNull(hwndNewClipViewer))
    {
      hwndOld = hwndClipViewer;
      hwndClipViewer = hwndNewClipViewer;
      DrawClipboard();

      return(hwndOld);
    }

  return(NULL);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ChangeClipboardChain() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IChangeClipboardChain(hwndRemove, hwndNewNext)

register HWND hwndRemove;
register HWND hwndNewNext;

{
  BOOL result;

  /* hwndRemove should be this task's window, hwndNewNext will
   * either be NULL or another task's window.
   */

  if (!CheckHwnd(hwndRemove))
      return(FALSE);

  if (!CheckHwndNull(hwndNewNext))
      return(FALSE);

  if (hwndClipViewer == NULL)
      return(FALSE);

  if (hwndRemove == hwndClipViewer)
    {
      hwndClipViewer = hwndNewNext;
      return(TRUE);
    }

  /* If we have the task locked (for whatever reason) we need to unlock
   * it before we send messages.
   * This will prevent hangs if clipboard viewer up while cutting/copying
   * from a sysmodal window (like a dialog box).
   */
  if (fCBLocked = fTaskIsLocked)
      LockMyTask(FALSE);

  result = (BOOL)(DWORD)SendMessage(hwndClipViewer, WM_CHANGECBCHAIN,
				  (WPARAM)(WORD)hwndRemove,  MAKELPARAM(hwndNewNext, 0));
  if (fCBLocked)
      LockMyTask(TRUE);

  return(result);
}
