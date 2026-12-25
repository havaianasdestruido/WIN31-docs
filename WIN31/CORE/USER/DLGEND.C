/****************************************************************************/
/*									    */
/*  DLGEND.C -								    */
/*									    */
/*	Dialog Destruction Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "dlgmgr.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  EndDialog() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API IEndDialog(hwnd, result)

register HWND hwnd;
int	      result;

{
  register HWND hwndOwner;
  BOOL		fWasActive = FALSE;
  HWND		hwndOldSysModal;

  CheckCbDlgExtra(hwnd);
  
  /* Allow other tasks to run. */
  LockMyTask(FALSE);

  if (hwnd == hwndActive)
    fWasActive = TRUE;

  hwndOwner = GetWindowCreator(hwnd);

  /* Hide the window. */
  if (hwndOwner != NULL && !((PDLG)hwnd)->fDisabled)
    {
      /* Only enable owner hwnd if it still exists.  Careful, because in dlg
       * boxes, the owner window could be from a different task than the dlg
       * window (common with apps that do a GetActiveWindow for owner) in
       * which case, the owner could be destroyed without the ownee being
       * destroyed.
       */
      if (IsWindow(hwndOwner))
          EnableWindow(hwndOwner, TRUE);
      else
          DebugErr(DBF_WARNING, "Dialog window owner destroyed while dialog still valid");
    }

  /* Terminate Mode Loop. */
  ((PDLG)hwnd)->fEnd = TRUE;
  ((PDLG)hwnd)->result = result;

  if (hwndActive == hwnd && IsChild(hwnd,hwndFocus))
      /* Set focus to the dialog box so that any control which has the focus
       * can do an kill focus processing. Most useful for combo boxes so that
       * they can popup their dropdowns before destroying/hiding the dialog
       * box window.  Note that we only do this if the focus is currently at a
       * child of this dialog box. We also need to make sure we are the active
       * window because this may be happening while we are in a funny state.
       * ie. the activation is in the middle of changing but the focus hasn't
       * changed yet. This happens with TaskMan (or maybe with other apps that
       * change the focus/activation at funny times).
       */
      SetFocus(hwnd);


  SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
  SWP_HIDEWINDOW | SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);

  /* If this guy was sysmodal, set the sysmodal flag to previous guy so we
  * won't have a hidden sysmodal window that will screw things
  * up royally...
  * See comments for Bug #134; SANKAR -- 08-25-89 --;
  */
  if (hwnd == hwndSysModal)
  {
      hwndOldSysModal = ((PDLG)hwnd)->hwndSysModalSave;
      if (hwndOldSysModal && !IsWindow(hwndOldSysModal))
          hwndOldSysModal = NULL;

      SetSysModalWindow(hwndOldSysModal);

      // If there was a previous system modal window, we want to
      // activate it instead of this window's owner.
      //
      if (hwndOldSysModal)
          hwndOwner = hwndOldSysModal;
  }

  // Don't do any activation unless we were previously active.
  //
  if (fWasActive && hwndOwner)
  {
      ActivateWindow(hwndOwner, AW_USE);
  }
  else
  {
    /* If at this point we are still the active window it means that
     * we have fallen into the black hole of being the only visible
     * window in the system when we hid ourselves.  This is a bug and
     * needs to be fixed better later on.	 For now, though, just
     * set the active and focus window to NULL.
     */
    if (hwnd == hwndActive)
      {
        hwndActive = NULL;
        hwndFocus = NULL;
      }
  }
}
