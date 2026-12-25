/****************************************************************************/
/*									    */
/*  DLGMGR2.C								    */
/*									    */
/*	Dialog Management Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "dlgmgr.h"

#ifdef JAPAN
/*  KenjiK : '90-07-19      from WIN2
    Save WM_KEYDOWN character and scancode for use in xxx
    when searching for matching xxx fails with translated
    code when KanjiMenuMode=KMM_KANJI. Want to match underlined
    character with non-translated code as in the case where a
    numeric value is underlined.
*/
unsigned char	DlgKeydownChar;
unsigned char	DlgKeydownScan;
#endif

#define BUTTONSTYLE(hwnd)   ((LOBYTE(hwnd->style)) & (LOBYTE(~BS_LEFTTEXT)))
/*--------------------------------------------------------------------------*/
/*									    */
/*  RemoveDefaultButton() -						    */
/*									    */
/*--------------------------------------------------------------------------*/


void FAR RemoveDefaultButton(HWND hwndDlg, HWND hwndStart)
/* effects: Scan through all the controls in the dialog box and remove the
 * default button style from any button that has it.  This is done since at
 * times we do not know who has the default button.  
 */

{
  WORD		code;
  register HWND hwnd;

  if (!hwndStart)
    {
      hwndStart = hwndDlg->hwndChild;
      if (!hwndStart)
          return;
    }

  hwnd = hwndStart = GetFirstLevelChild(hwndDlg, hwndStart);

  do
    {
      code = (WORD)(DWORD)SendMessage(hwnd, WM_GETDLGCODE, 0, 0L);

      if (code & DLGC_DEFPUSHBUTTON)
	  SendMessage(hwnd, BM_SETSTYLE, (WPARAM)BS_PUSHBUTTON, (LPARAM)(DWORD)TRUE);

      hwnd = NextChild(hwndDlg, hwnd);

    } while (hwnd != hwndStart);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  NextDefButton() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND NextDefButton(HWND hwndDlg, HWND hwndStart)

{
  register HWND hwnd;
  WORD		code;

  hwnd = GetFirstLevelChild(hwndDlg, hwndStart);

  do
    {
      code = (WORD)(DWORD)SendMessage(hwnd, WM_GETDLGCODE, 0, 0L);
      if ((code & (DLGC_DEFPUSHBUTTON | DLGC_UNDEFPUSHBUTTON)) &&
						     !TestWF(hwnd, WFDISABLED))
	  return (hwnd);

      hwnd = NextChild(hwndDlg, hwnd);

    } while (hwnd != hwndStart);

  /* If we get here then no enabled button exists. */
  return((HWND)NULL);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CheckDefPushButton() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR CheckDefPushButton(register HWND hwndDlg,
                                   HWND          hwndOldFocus, 
                                   register HWND hwndNewFocus)

{
  WORD	   codeNewFocus;
  WORD	   styleT;
  LONG	   lT;
  WORD	   id;
  HWND	   hwndT;

   if (hwndNewFocus)
      codeNewFocus = (WORD)(DWORD)SendMessage(hwndNewFocus, WM_GETDLGCODE, 0, 0L);
   else
      codeNewFocus = 0;

   if (hwndOldFocus == hwndNewFocus)
   {
      if (codeNewFocus & DLGC_UNDEFPUSHBUTTON)
         SendMessage(hwndNewFocus, BM_SETSTYLE, (WPARAM)BS_DEFPUSHBUTTON, (LPARAM)(LONG)TRUE);
      return;
   }

  /* If the focus is changing to or from a pushbutton, then remove the default
   * style from the current default button 
   */
  if ((hwndOldFocus &&
       ((WORD)(DWORD)SendMessage(hwndOldFocus, WM_GETDLGCODE, 0, 0L)
			 & (DLGC_DEFPUSHBUTTON | DLGC_UNDEFPUSHBUTTON))) ||
       (hwndNewFocus && (codeNewFocus & (DLGC_DEFPUSHBUTTON | DLGC_UNDEFPUSHBUTTON))))
    {
      RemoveDefaultButton(hwndDlg, hwndNewFocus);
    }

  /* If moving to a button, make that button the default. */
  if (codeNewFocus & DLGC_UNDEFPUSHBUTTON)
      SendMessage(hwndNewFocus, BM_SETSTYLE, (WPARAM)BS_DEFPUSHBUTTON,
		  (LPARAM)(LONG)TRUE);
  else
    {
      /* Otherwise, make sure the original default button is default */

      /* BUG BUG BUG BUG BUG !!!!!!!  There is one case where two buttons will
       * appear to have the default style.  This is, if original def button is
       * disabled, tab through control to enable another button (the if
       * default disabled case below).  Then enable the original default and
       * tab between two non-pushbuttons.  This won't call RemoveDefaultButton
       * above since they are both not buttons.  This should be fixed
       * sometime.  
       */

      /* Get the original default button handle */
      lT = (LONG)SendMessage(hwndDlg, DM_GETDEFID, 0, 0L);
      id = (HIWORD(lT) == DC_HASDEFID ? LOWORD(lT) : IDOK);
      hwndT = GetDlgItem(hwndDlg, id);

      if (!hwndT)
	  return;

      /* If it already has the default button style, do nothing. */
      if ((styleT = (WORD)(DWORD)SendMessage(hwndT, WM_GETDLGCODE, 0, 0L))
						  & DLGC_DEFPUSHBUTTON)
	  return;

      /* Also check to make sure it is really a button. */
      if (!(styleT & DLGC_UNDEFPUSHBUTTON))
	  return;

      if (!TestWF(hwndT, WFDISABLED))
         SendMessage(hwndT, BM_SETSTYLE, (WPARAM)BS_DEFPUSHBUTTON, (LPARAM)(LONG)TRUE);
   }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  IsDialogMessage() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IIsDialogMessage(hwndDlg, lpMsg)

register HWND hwndDlg;
MSG FAR* lpMsg;

{
  register HWND hwnd;
  int		iOK;
  BOOL		fBack;
  WORD		code;
  HWND		hwnd2;
  int		id;
  LONG		lT;

#ifdef DISABLE
  // Since this routine doesn't access any of the extra DLG fields,
  // we shouldn't yell at the guy if a non-DLG class window is used.
  CheckCbDlgExtra(hwndDlg);
#endif
  if (CallMsgFilter(lpMsg, MSGF_DIALOGBOX))
      return(TRUE);

  hwnd = lpMsg->hwnd;
  if (!hwnd || hwnd != hwndDlg && !IsChild(hwndDlg, hwnd))
      return(FALSE);


  fBack = FALSE;
  iOK = IDCANCEL;
  switch (lpMsg->message)
    {
      case WM_LBUTTONDOWN:
	  /* Move the default button styles around on button clicks in the
	   * same way as TABs.  
	   */
	  if ((hwnd != hwndDlg) && ((hwnd2 = hwndFocus) != NULL))
	      CheckDefPushButton(hwndDlg, hwnd2, hwnd);
	  break;

      case WM_SYSCHAR:
	  /* If no control has focus, and Alt not down, then ignore. */
	  if ((hwndFocus == NULL) && (GetKeyState(VK_MENU) >= 0))
	    {
	      if ((WORD)lpMsg->wParam == VK_RETURN && TestWF(hwnd, WFICONIC))
                {
                  /* If this is an iconic dialog box window and the user hits
		   * return, send the message off to DefWindowProc so that it
		   * can be restored. Especially useful for apps whose top
		   * level window is a dialog box.
		   */
                  goto CallDefWindowProcAndReturnTrue;
                }
              else
  	          MessageBeep(0);

	      return(TRUE);
	    }

	  /* If alt+menuchar, process as menu.	*/
	  if ((WORD)lpMsg->wParam == MENUSYSMENU)
	    {
	      DefWindowProc(hwndDlg, lpMsg->message, 
                            lpMsg->wParam, lpMsg->lParam);
	      return(TRUE);

	    }
	  /*** FALL THRU ***/

      case WM_CHAR:
	  /* Ignore chars sent to the dialog box (rather than the control). */
	  if (hwnd == hwndDlg)
            {
	      return(TRUE);
            }

	  code = (WORD)(DWORD)SendMessage(hwnd, WM_GETDLGCODE, lpMsg->wParam,
				   (LPARAM)(LPMSG)lpMsg);

	  /* If the control wants to process the message, then don't check for
	   * possible mnemonic key.  
	   */
	  if ((lpMsg->message == WM_CHAR) && 
              (code & (DLGC_WANTCHARS | DLGC_WANTMESSAGE)))
	      break;

	  /* HACK ALERT
	   *
	   * If ALT is held down (i.e., SYSCHARs), then ALWAYS do mnemonic
	   * processing.  If we do away with SYSCHARS, then we should
	   * check key state of ALT instead.
	   */

	  /* Space is not a valid mnemonic, but it IS the char that toggles
	   * button states.  Don't look for it as a mnemonic or we will
	   * beep when it is typed....
	   */
	  if ((WORD)lpMsg->wParam == VK_SPACE)
	    {
	      return(TRUE);
	    }

#ifdef JAPAN
/*	  KenjiK : '90-07-19      from WIN2
	  Try to find an item that might have a matching mnemonic
	  with the translated code (WM_CHAR). If it fails, then
	  give it a second shot with the non-translated code saved
	  in DlgKeyDownChar if the scancode matches DlgKeydownScan.
*/
	  if ((!(hwnd2 = GotoNextMnem(hwndDlg, hwnd, (char)lpMsg->wParam))
	     && (KanjiMenuMode == KMM_KANJI)
	     && (LOBYTE(HIWORD(lpMsg->lParam))==DlgKeydownScan)
	     && !(hwnd2 = GotoNextMnem(hwndDlg, hwnd, (char)lpMsg->wParam)))
	  || ((KanjiMenuMode!=KMM_KANJI) && !hwnd2))
	      {
#else
	  if (!(hwnd2 = GotoNextMnem(hwndDlg, hwnd, (char)lpMsg->wParam)))
	    {
#endif
         /*
         ** Check if control wants to handle this message itself
         */
         if (code & DLGC_WANTMESSAGE)
            break;

         /* No mnemonic could be found so we will send the sys char over
	       * to defwindowproc so that any menu bar on the dialog box is
	       * handled properly. 
	       */

              if (lpMsg->message == WM_SYSCHAR)
                {
CallDefWindowProcAndReturnTrue:
	          DefWindowProc(hwndDlg, lpMsg->message, 
                                lpMsg->wParam, lpMsg->lParam);
                  return(TRUE);
                }
	      MessageBeep(0);
            }
	  else
	    {
	      /* hwnd2 is 1 if the menumonic took us to a pushbutton.  We
	       * don't change the default button status here since doing this
	       * doesn't change the focus.  
	       */
	      if (hwnd2 != (HWND)1)
		  CheckDefPushButton(hwndDlg, hwnd, hwnd2);
	    }

	  return(TRUE);

#ifdef JAPAN
      case WM_SYSKEYDOWN:
      /*  KenjiK : '90-07-19      from WIN2
	  Save WM_SYSKEYDOWN character and scancode. See comment
	  above in WM_CHAR case.
      */
	  if (KanjiMenuMode == KMM_KANJI)
	  {
	      DlgKeydownChar = (unsigned char)lpMsg->wParam;
	      DlgKeydownScan = LOBYTE(HIWORD(lpMsg->lParam));
	  }
	  break;
#endif

      case WM_KEYDOWN:
	  code = (WORD)(DWORD)SendMessage(hwnd, WM_GETDLGCODE,
				   lpMsg->wParam, (LPARAM)(LPMSG)lpMsg);

	  if (code & (DLGC_WANTALLKEYS | DLGC_WANTMESSAGE))
	      break;

	  switch ((WORD)lpMsg->wParam)
	    {
	      case VK_TAB:
		  if (code & DLGC_WANTTAB)
		      break;
		  DlgSetFocus(hwnd2 = GetNextDlgTabItem(hwndDlg, hwnd,
					   (GetKeyState(VK_SHIFT) & 0x8000)));
		  CheckDefPushButton(hwndDlg, hwnd, hwnd2);
		  return(TRUE);

	      case VK_LEFT:
	      case VK_UP:
		  fBack = TRUE;

		  /*** FALL THRU ***/

	      case VK_RIGHT:
	      case VK_DOWN:
		  if (code & DLGC_WANTARROWS)
		      break;

		  hwnd2 = GetNextDlgGroupItem(hwndDlg, hwnd, fBack);
		  code = (WORD)(DWORD)SendMessage(hwnd2, WM_GETDLGCODE,
					  lpMsg->wParam, (LPARAM)(LPMSG)lpMsg);

		  /* We are just moving the focus rect around! So, do not send
		   * BN_CLICK messages, when WM_SETFOCUSing.  Fix for Bug
		   * #4358.
		   */
                  if (code & (DLGC_UNDEFPUSHBUTTON | DLGC_DEFPUSHBUTTON))
                    {
     		      BUTTONSTATE(hwnd2) |= BFDONTCLICK;
  		      DlgSetFocus(hwnd2);
		      BUTTONSTATE(hwnd2) &= ~BFDONTCLICK;
		      CheckDefPushButton(hwndDlg, hwnd, hwnd2);
                    }
                  else
                  if (code & DLGC_RADIOBUTTON)
                    {
                      DlgSetFocus(hwnd2);
		      CheckDefPushButton(hwndDlg, hwnd, hwnd2);
                      if (BUTTONSTYLE(hwnd2) == BS_AUTORADIOBUTTON)
                        {
                          /* So that auto radio buttons get clicked on */
                          if (!SendMessage(hwnd2, BM_GETCHECK, 0, 0L))
			      SendMessage(hwnd2, BM_CLICK, (WPARAM)TRUE, 0L);
    		        }
                    }
                  else
                  if (!(code & DLGC_STATIC))
                    {
  		      DlgSetFocus(hwnd2);
		      CheckDefPushButton(hwndDlg, hwnd, hwnd2);
                    }
		  return(TRUE);

	      case VK_EXECUTE:
	      case VK_RETURN:
		  /* Guy pressed return - if button with focus is
		   * defpushbutton, return its ID.  Otherwise, return id
		   * of original defpushbutton.  
		   */
		  code = (WORD)(DWORD)SendMessage(hwnd=hwndFocus, WM_GETDLGCODE,
					   0, 0L);

		  id = (int)hwnd->hMenu;

		  if (code & DLGC_DEFPUSHBUTTON)
		      iOK = id;
		  else
		     {
		      lT = (LONG)SendMessage(hwndDlg, DM_GETDEFID, 0, 0L);
		      iOK = (HIWORD(lT)==DC_HASDEFID ? LOWORD(lT) : IDOK);
		    }
		  /*** FALL THRU ***/

	      case VK_ESCAPE:
	      case VK_CANCEL:
		  /* Make sure button is not disabled.*/
		  hwnd2 = GetDlgItem(hwndDlg, iOK);
		  if (hwnd2 && TestWF(hwnd2, WFDISABLED))
		      MessageBeep(0);
		  else {
                      // Note:  hwndDlg is toast after this call!
                      DONTREVALIDATE();
		      SendMessage(hwndDlg, WM_COMMAND, (WPARAM)iOK, MAKELPARAM(hwnd2, BN_CLICKED));
                  }
		  return(TRUE);
#ifdef JAPAN
	      default:
		  /*  KenjiK : '90-07-19      from WIN2
		      Save WM_KEYDOWN character and scancode. See
		      comment above in WM_CHAR case.
		   */
		  if (KanjiMenuMode == KMM_KANJI) {
		      DlgKeydownChar = (unsigned char)lpMsg->wParam;
		      DlgKeydownScan = LOBYTE(HIWORD(lpMsg->lParam));
	    	  }
	    	  break;
#endif
	    }
	  break;

    }

  TranslateMessage(lpMsg);
  DispatchMessage(lpMsg);

  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  PrevChild() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND FAR PrevChild(HWND hwndDlg, HWND hwndCurrent)

{
   register HWND  hwndPrev,
                  hwnd;

   hwndPrev = NULL;
   hwnd = hwndCurrent;

   while (TRUE)
   {
      hwnd = NextChild(hwndDlg, hwnd);

      if (hwnd == hwndCurrent && hwndPrev != NULL)
	      return(hwndPrev);

      if (!hwndCurrent)
         hwndCurrent = hwnd;

      hwndPrev = hwnd;
   }
}

                                                   
/*--------------------------------------------------------------------------*/
/*									    */
/*  NextChild() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND FAR NextChild(register HWND hwndDlg, register HWND hwnd)

{
   if (!hwnd || ((hwnd = hwnd->hwndNext) == NULL))
      hwnd = hwndDlg->hwndChild;

   return(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetFirstLevelChild() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Make sure hwndStart is a first-level child window. */
HWND FAR GetFirstLevelChild(register HWND hwndDlg, HWND hwndLevel)

{
   register HWND hwnd;

   if ((hwndLevel == hwndDlg) || !TestwndChild(hwndLevel))
      return(NULL);

   do
   {
      hwnd = hwndLevel;
   }  while ((hwndLevel = hwndLevel->hwndParent) != NULL && 
              hwndLevel != hwndDlg && TestwndChild(hwndLevel));

  return(hwnd);
}



