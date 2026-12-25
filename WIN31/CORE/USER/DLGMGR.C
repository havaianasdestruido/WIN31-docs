/****************************************************************************/
/*									    */
/*  DLGMGR.C -								    */
/*									    */
/*	Dialog Box Manager Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "dlgmgr.h"

void FAR RemoveDefaultButton(HWND hwndDlg, HWND hwndStart);

/*--------------------------------------------------------------------------*/
/*									    */
/*  DlgSetFocus() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR DlgSetFocus(register HWND hwnd)
{
  if (((WORD)(DWORD)SendMessage(hwnd, WM_GETDLGCODE, 0, 0L)) & DLGC_HASSETSEL)
      /* Do a EM_SETSEL for almost 64K of text.... We just want to avoid -1
       * problems here.  This is ok since we will never get this much of text
       * in the editcontrol anyway... Only select 32K of text for old apps
       * since some (like Excel) expect signed numbers.  
       */
      SendMessage(hwnd, EM_SETSEL, 0, 
		  LOWORD(GetExpWinVer(hwnd->hInstance)) < VER ?
		  MAKELPARAM(0, 0x7fff) :
		  MAKELPARAM(0, 0xfffe) );
  SetFocus(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetDlgCtrlID() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IGetDlgCtrlID(register HWND hwnd)
{
  if (CheckHwnd(hwnd))
      return((int)hwnd->hMenu);

  return(NULL);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetDlgItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API IGetDlgItem(register HWND hwnd, int id)

{
  if (CheckHwnd(hwnd))
    {
      hwnd = hwnd->hwndChild;
      while (hwnd != NULL && (int)hwnd->hMenu != id)
	  hwnd = hwnd->hwndNext;

      return(hwnd);
    }

  return(NULL);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetFirstTab() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND FAR GetFirstTab(hwnd)

register HWND hwnd;

{
  register HWND hwndStart;

  if ((hwndStart = hwnd->hwndChild) == NULL)
      return(hwnd);

  hwnd = hwndStart;
  while (hwnd != NULL && 
	 (!TestWF(hwnd, WFTABSTOP) || TestWF(hwnd, WFDISABLED) || 
	  !TestWF(hwnd, WFVISIBLE)))
      hwnd = hwnd->hwndNext;

  return(hwnd == NULL ? hwndStart : hwnd);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetDlgItemRIP() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND NEAR _fastcall GetDlgItemRIP(HWND hwnd, int id)
/* effects: Rips if the dialog item id can't be found (in debug). 
 */
{

  hwnd = hwnd->hwndChild;
  while (hwnd != NULL && (int)hwnd->hMenu != id)
         hwnd = hwnd->hwndNext;

  if (!hwnd)
      DebugErr(DBF_WARNING, "Dialog control id not found");

  return(hwnd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetDlgItemText() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IGetDlgItemText(hwnd, id, lpch, cchMax)

register HWND hwnd;
int	      id;
LPSTR	      lpch;
int	      cchMax;

{
  if ((hwnd = GetDlgItemRIP(hwnd, id)) != NULL)
    {
      return(GetWindowText(hwnd, lpch, cchMax));
    }

  /* If we couldn't find the window, just null terminate lpch so that the app
   * doesn't gp fault if it tries to run through the text. 
   */
  if (cchMax)
      *lpch = 0;

  return(0);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetDlgItemText() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API ISetDlgItemText(hwnd, id, lpch)

register HWND hwnd;
int	      id;
LPCSTR	       lpch;

{
  if ((hwnd = GetDlgItemRIP(hwnd, id)) == NULL)
    {
      return;
    }

  SetWindowText(hwnd, lpch);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SendDlgItemMessage() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

LRESULT API ISendDlgItemMessage(hwnd, id, message, wParam, lParam)
register HWND hwnd;
int	      id;
WORD	      message;
WPARAM		wParam;
LPARAM		lParam;
{
  if ((hwnd = GetDlgItemRIP(hwnd, id)) != NULL)
    {
      return(SendMessage(hwnd, message, wParam, lParam));
    }

  return(0L);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CheckDlgButton() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API ICheckDlgButton(hwnd, id, cmdCheck)

register HWND hwnd;
int	      id;
WORD	      cmdCheck;

{
  if ((hwnd = GetDlgItemRIP(hwnd, id)) == NULL)
    {
      return;
    }

  SendMessage(hwnd, BM_SETCHECK, (WPARAM)cmdCheck, 0L);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CvtDec() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

void CvtDec(register WORD u, LPSTR FAR *lplpch)

{
  if (u >= 10)
    {
      CvtDec(u / 10, lplpch);
      u %= 10;
    }

  *(*lplpch)++ = (char)(u + '0');
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SetDlgItemInt() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API ISetDlgItemInt(hwnd, item, u, fSigned)

HWND	      hwnd;
int	      item;
register WORD u;
BOOL	      fSigned;

{
  LPSTR lpch;
  char	rgch[8];

  lpch = (LPSTR)rgch;
  if (fSigned && (int)u < 0)
    {
      *lpch++ = '-';
      u = (WORD)(-(int)u);
    }

  CvtDec(u, (LPSTR FAR *)&lpch);
  *lpch = 0;

  SetDlgItemText(hwnd, item, (LPSTR)rgch);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetDlgItemInt() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD API IGetDlgItemInt(hwnd, item, lpfValOK, fSigned)

HWND	 hwnd;
int	 item;
BOOL FAR *lpfValOK;
BOOL	 fSigned;

{
  register WORD i;
  register int  ch;
  BOOL	        fNeg;
  LPSTR	        lpch;
  char	        rgch[32];
  BOOL	        fOk;


  fOk = FALSE;
  if (lpfValOK != NULL)
      *lpfValOK = FALSE;

  if (!GetDlgItemText(hwnd, item, (LPSTR)rgch, 31))
      return(0);

  lpch = (LPSTR)rgch;

  /* Skip leading white space. */
  while (*lpch == ' ')
      lpch++;

  fNeg = FALSE;
  if (fSigned && *lpch == '-')
    {
      lpch++;
      fNeg = TRUE;
    }

  i = 0;
  while ((ch = *lpch++) >= '0' && ch <= '9')
    {
      fOk = TRUE;

      /* Check for overflow */
      if (i > (WORD)6553)
          return(0);
      if ((WORD)i == 6553 && ch > '5')
          return(0);

      i = ((WORD)i * 10) + ch - '0';

      /* Check for overflow if we are signed. */
      if (fSigned && i > (WORD)(65535/2))
	{
          return(0);
	}
    }

  if (fNeg)
      i = -i;

  if (lpfValOK != NULL)
      *lpfValOK = (ch == 0 && fOk);

  return(i);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CheckRadioButton() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void API ICheckRadioButton(hwndDlg, idFirst, idLast, id)

HWND	     hwndDlg;
register int idFirst;
register int idLast;
int	     id;

{
  while (idFirst <= idLast)
    {
      CheckDlgButton(hwndDlg, idFirst, (idFirst == id));
      idFirst++;
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  IsDlgButtonChecked() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD API IIsDlgButtonChecked(register HWND hwnd, int id)

{
  if ((hwnd = GetDlgItemRIP(hwnd, id)) != NULL)
    {
      return((WORD)(DWORD)SendMessage(hwnd, BM_GETCHECK, 0, 0L));
    }

  return(FALSE);
}


#ifndef PMODE

/*--------------------------------------------------------------------------*/
/*									    */
/*  ReleaseEditDS() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This routine is called to release a global block that has been used as a DS
 * for an edit control in a dialog box.	 It first checks to see if the handle
 * is one of our cached handles and, if so, returns it to the cache.
 * Otherwise it simply GlobalFree's the block.	
 */

void NEAR PASCAL ReleaseEditDS(register HGLOBAL hDS)

{
  register int i;

  /* Check for a cache handle. */
  for (i=0; i < MAXCACHEHANDLES; i++)
    {
      if (DSCache.fDSinuse[i] && DSCache.hDS[i] == hDS)
	{
	  DSCache.fDSinuse[i] = FALSE;
	  GlobalReAlloc(hDS, 0L, GMEM_MODIFY | GMEM_DISCARDABLE);
	  GlobalReAlloc(hDS, 0L, GMEM_MOVEABLE);
	  return;
	}
    }

  GlobalFree(hDS);
}
#else	// !PMODE

#define ReleaseEditDS(h)    GlobalFree((HANDLE)h)

#endif	// PMODE


/*--------------------------------------------------------------------------*/
/*									    */
/*  DefDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

#pragma optimize("gle", off)

BOOL CallDlgProc(HWND hwnd, WORD msg, WPARAM wParam, LPARAM lParam)
{
    register BOOL fResult;
    BOOL (FAR PASCAL* lpfndp)(HWND, WORD, WPARAM, LPARAM);

    lpfndp = ((PDLG)hwnd)->lpfnDlg;

    _asm
    {
	push	ds
	mov	ax,ss
	mov	ds,ax
	mov	es,ax
    }

    fResult = (*lpfndp)(hwnd, msg, wParam, lParam);

    _asm
    {
	pop	ds
    }
    return fResult;
}

#pragma optimize("", on)

#ifdef DEBUG
HWND hwndCbDlgExtra = NULL;

VOID FAR CheckCbDlgExtra(HWND hwnd)
{
    if (hwnd->pcls->cbwndExtra < DLGWINDOWEXTRA)
    {
        // Only RIP once per window!
        //
        if (hwnd == hwndCbDlgExtra)
            return;

        hwndCbDlgExtra = hwnd;

        DebugErr(DBF_ERROR,
                "Dialog class registered with cbWndExtra < DLGWINDOWEXTRA");
    }
}
#endif

#define pdlg    ((PDLG) hwnd)

BOOL SaveDlgFocus(HWND hwnd)
{

    if (hwndFocus && IsChild(hwnd, hwndFocus) && !pdlg->hwndFocusSave)
    {
        pdlg->hwndFocusSave = hwndFocus;
        RemoveDefaultButton(hwnd, hwndFocus);
        return(TRUE);
    }
    return(FALSE);
}

BOOL RestoreDlgFocus(HWND hwnd)
{
    BOOL fRestored = FALSE;

    if (pdlg->hwndFocusSave && !TestWF(hwnd, WFMINIMIZED))
    {
        if (IsWindow(pdlg->hwndFocusSave))
        {
            CheckDefPushButton(hwnd, hwndFocus, pdlg->hwndFocusSave);
            SetFocus(pdlg->hwndFocusSave);
            fRestored = TRUE;
        }

        pdlg->hwndFocusSave = NULL;
    }
    return(fRestored);
}

LRESULT API IDefDlgProc(HWND hwnd, WORD message, WPARAM wParam, LPARAM lParam)
{
  HWND	      hwndT1;
  HWND	      hwndT2;
  int	      result;

  CheckCbDlgExtra(hwnd);

  ((PDLG)hwnd)->resultWP = 0L;

  result = 0;   // in case there is no dialog proc
  if (((PDLG)hwnd)->lpfnDlg == NULL || 
      !(result = CallDlgProc(hwnd, message, wParam, lParam)))
    {
      // Make sure window still exists.
      if (!IsWindow(hwnd))
      {
          DebugErr(DBF_ERROR, "Dialog window destroyed in dialog callback");
          goto ReturnIt;
      }

      switch (message)
	{
        case WM_ERASEBKGND:
            FillWindow(hwnd, hwnd, (HDC)wParam, (HBRUSH)CTLCOLOR_DLG);
            return((LRESULT)(LONG)TRUE);

        case WM_SHOWWINDOW:
            /* If hiding the window, save the focus. If showing the window
            ** by means of a SW_* command and the fEnd bit is set, do not
            ** pass to DWP so it won't get shown.
            */
            if (!wParam)
                SaveDlgFocus(hwnd);
            else if (LOWORD(lParam) && pdlg->fEnd)
                break;
            goto CallDWP;

        case WM_SYSCOMMAND:
            /*
            ** If we're minimizing and a dialog control has the focus,
            ** save the hwnd for that control
            */
            if ((int) wParam == SC_MINIMIZE)
                SaveDlgFocus(hwnd);
            goto CallDWP;

        case WM_ACTIVATE:
            if (fDialog = (wParam != 0))
                RestoreDlgFocus(hwnd);
            else
                SaveDlgFocus(hwnd);
            break;

        case WM_SETFOCUS:
            if (!pdlg->fEnd && !RestoreDlgFocus(hwnd))
                DlgSetFocus(GetFirstTab(hwnd));
            break;

      case WM_CLOSE:
	      /* Make sure cancel button is not disabled before sending the
	       * IDCANCEL.  Note that we need to do this as a message instead
	       * of directly calling the dlg proc so that any dialog box
	       * filters get this. 
	       */
	      hwndT1 = GetDlgItem(hwnd, IDCANCEL);
	      if (hwndT1 && TestWF(hwndT1, WFDISABLED))
		  MessageBeep(0);
	      else
                  PostMessage(hwnd, WM_COMMAND, (WPARAM)IDCANCEL, MAKELPARAM(hwndT1, BN_CLICKED));
	      break;

	  case WM_NCDESTROY:
              fDialog = FALSE;      /* clear this flag */
              /*
               * Make sure we are going to terminate the mode loop, in case
               * DestroyWindow was called instead of EndDialog.  We'll RIP
               * in DialogBox2.
               */
              ((PDLG)hwnd)->fEnd = TRUE;

	      if (!(hwnd->style & DS_LOCALEDIT))
		{
		  if (((PDLG)hwnd)->hData)
		    {
#ifdef PMODE
		      GlobalUnlock(((PDLG)hwnd)->hData);
#else
		      GlobalUnWire(((PDLG)hwnd)->hData);
#endif
		      ReleaseEditDS(((PDLG)hwnd)->hData);
                      ((PDLG)hwnd)->hData = NULL;
		    }
		}
	      /* Delete the user defined font if any */
	      if (((PDLG)hwnd)->hUserFont)
                {
		  DeleteObject((HANDLE)((PDLG)hwnd)->hUserFont);
                  ((PDLG)hwnd)->hUserFont = NULL;
                }

	      /* Gotta let DefWindowProc do its thing here or we won't
	       * get all of the little chunks of memory freed for this
	       * window (szName and rgwScroll).
	       */
	      DefWindowProc(hwnd, message, wParam, lParam);
	      break;

      case DM_SETDEFID:
	      if (!(((PDLG)hwnd)->fEnd))
         {
            /*
            ** Make sure that the new default button has the highlight.
		      ** We need to blow this off if we are ending the dialog box
		      ** because hwnd->result is no longer a default window id but
		      ** rather the return value of the dialog box.  
		      */

            /*
            ** Catch the case of setting the defid to null or setting
		      ** the defid to something else when it was initially null. 
		      */
            CheckDefPushButton(hwnd, 
                 (((PDLG)hwnd)->result ? GetDlgItem(hwnd, ((PDLG)hwnd)->result) : NULL),
		           (wParam               ? GetDlgItem(hwnd, (int) wParam        ) : NULL)   );
		      ((PDLG)hwnd)->result = (int)wParam;
         }
	      return((LRESULT)(DWORD)TRUE);

	  case DM_GETDEFID:
              if (!((PDLG)hwnd)->fEnd && ((PDLG)hwnd)->result)
		  return(MAKELRESULT(((PDLG)hwnd)->result, DC_HASDEFID));
              else
                  return(0L);

	  /* This message was added so that user defined controls that want 
	   * tab keys can pass the tab off to the next/previous control in the
	   * dialog box.  Without this, all they could do was set the focus
	   * which didn't do the default button stuff.
	   */
	  case WM_NEXTDLGCTL:
	      hwndT2 = hwndFocus;
	      if (LOWORD(lParam))
		{
		  if (hwndT2 == NULL)
		      hwndT2 = hwnd;

		  /* wParam contains the hwnd of the ctl to set focus to. */
		  hwndT1 = (HWND)wParam;
		}
	      else
		{
		  if (hwndT2 == NULL)
		    {
		      /* Set focus to the first tab item. */
		      hwndT1 = GetFirstTab(hwnd);
		      hwndT2 = hwnd;
		    }
		  else
		    {
		      /* If window with focus not a dlg ctl, ignore message. */
		      if (!IsChild(hwnd, hwndT2))
			  return((LRESULT)(LONG)TRUE);

		      /* wParam = TRUE for previous, FALSE for next */
		      hwndT1 = GetNextDlgTabItem(hwnd, hwndT2, (BOOL)wParam);
		    }
		}

	      DlgSetFocus(hwndT1);
	      CheckDefPushButton(hwnd, hwndT2, hwndT1);
	      return((LRESULT)(LONG)TRUE);

	  case WM_ENTERMENULOOP:
	      /* We need to pop up the combo box window if the user brings
	       * down a menu. 
	       */
	  case WM_LBUTTONDOWN:
	  case WM_NCLBUTTONDOWN:
              if (hwndT1 = hwndFocus) {
	          if (hwndT1->pcls->lpfnWndProc == ComboBoxCtlWndProc)
	              /*
                       * If user clicks anywhere in dialog box and a combo box (or
	               * the editcontrol of a combo box) has the focus, then hide
	               * it's listbox.
	               */
	              SendMessage(hwndT1,CB_SHOWDROPDOWN, FALSE, 0L);
	          else
	              if (hwndT1->pcls->lpfnWndProc == EditWndProc &&
	      	          hwndT1->hwndParent->pcls->lpfnWndProc==ComboBoxCtlWndProc)
	         	{
	         	  SendMessage(hwndT1->hwndParent,CB_SHOWDROPDOWN, FALSE, 0L);
	         	}
              }

	      /* Always send the message off to DefWndProc */
	      goto CallDWP;

	  case WM_GETFONT:
	      return (LRESULT)(DWORD)(WORD)((PDLG)hwnd)->hUserFont;

          // We don't want to pass the following messages to DefWindowProc:
          // instead, return the value returned by the dialog proc (FALSE)
          //
	  case WM_VKEYTOITEM:
	  case WM_COMPAREITEM:
	  case WM_CHARTOITEM:
          case WM_INITDIALOG:
	      break;

	  default:
CallDWP:
	      return(DefWindowProc(hwnd, message, wParam, lParam));
	}
    }

  // These messages are special cased in a hackish way: the return value
  // of the dialog function is not BOOL fProcessed, but instead it's the
  // return value of these messages.
  //
ReturnIt:
  if (message == WM_CTLCOLOR ||
      message == WM_COMPAREITEM ||
      message == WM_VKEYTOITEM ||
      message == WM_CHARTOITEM ||
      message == WM_QUERYDRAGICON ||
      message == WM_INITDIALOG)
      return((LRESULT)(DWORD)result);

  return(((PDLG)hwnd)->resultWP);
}
#undef pdlg


/*--------------------------------------------------------------------------*/
/*									    */
/*  DialogBox2() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int DialogBox2(register HWND hwnd,
               register HWND hwndOwner,
               BOOL	     fDisabled,
               BOOL	     fHwndOwnerIsActiveWindow)
{
  MSG  msg;
  int  result;
  BOOL fShown;
  BOOL fWantIdleMsgs;
  BOOL fSentIdleMessage=FALSE;

  if (hwnd == NULL)
    {
      if (hwndOwner && !fDisabled && IsWindow(hwndOwner))
	{
	  EnableWindow(hwndOwner, TRUE);
	  if (fHwndOwnerIsActiveWindow)
	      /* The dialog box failed but we disabled the owner is the
	       * DialogBoxIndirectParam function and if it had the focus, the
	       * focus is was set to NULL. Now, when we enable the window, it
	       * doesn't get the focus back if it had it previously so we need
	       * to correct this. 
	       */
	      SetFocus(hwndOwner);
	}
      return(-1);
    }

   /* Cancel any existing modes. */
   if (hwndCapture)
      SendMessage(hwndCapture, WM_CANCELMODE, 0, 0L);

  /* Set the 'parent disabled' flag for EndDialog(). */
  ((PDLG)hwnd)->fDisabled = fDisabled;

  fShown = TestWF(hwnd, WFVISIBLE);
  /* Should the WM_ENTERIDLE messages be sent? */
  fWantIdleMsgs = !TestWF(hwnd, WFNOIDLEMSG);

#ifdef DISABLE
  modeInput = IMD_DIALOGBOX;
#endif

  while (!((PDLG)hwnd)->fEnd)
    {
      if (!PeekMessage((LPMSG)&msg, NULL, 0, 0, PM_REMOVE))
	{
ShowIt:
	  if (!fShown)
	    {
	      fShown = TRUE;
	      if (hwnd == hwndSysModal)
                  /* Make this a topmost window 
		   */
                  SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                               SWP_NOSIZE | SWP_NOMOVE |
                               SWP_NOREDRAW | SWP_NOACTIVATE);

	      ShowWindow(hwnd, SHOW_OPENWINDOW);
	      UpdateWindow(hwnd);

	      /* If system modal, don't let any other task run. */

              // BOGOSITY ALERT
              //
              // It's too late to change any of this, but this code
              // is bogus during end session time: normally during
              // end session, we don't lock tasks (see dlgbegin.c).
              // But here, we do for some reason.
              //
	      if (hwnd == hwndSysModal)
		  LockMyTask(TRUE);
	    }
	  else
	    {
              // Make sure window still exists.
              if (hwndOwner && !IsWindow(hwndOwner))
                  hwndOwner = NULL;

	      if ((hwndOwner != NULL) && fWantIdleMsgs && !fSentIdleMessage)
                {
                  fSentIdleMessage = TRUE;
		  SendMessage(hwndOwner, WM_ENTERIDLE,
			      (WPARAM)MSGF_DIALOGBOX, MAKELPARAM(hwnd, 0));
                }
              else
  	          WaitMessage();
	    }
	}
      else
	{
          /*
           * We got a real message. Reset fSentIdleMessage so that we send one
	   * next time things are calm.
	   */
          fSentIdleMessage = FALSE;

	  if (msg.message == WM_QUIT)
	    {
	      PostQuitMessage((int)msg.wParam);
	      break;
	    }

	  /*
           * Moved the msg filter hook call to IsDialogMessage to allow
	   * messages to be hooked for both modal and modeless dialog
	   * boxes.
	   */
	  if (!IsDialogMessage(hwnd, &msg))
	    {
	      TranslateMessage(&msg);
	      DispatchMessage(&msg);
	    }

	  /*
           * If we get a timer message, go ahead and show the window. We
	   * may continuously get timer msgs if there are zillions of apps
	   * running. 
	   *
	   * If we get a syskeydown message, show the dialog box because the
	   * user may be bringing down a menu and we want the dialog box to
	   * become visible. 
	   */
          if (!fShown && (msg.message == WM_SYSTIMER || msg.message == WM_SYSKEYDOWN))
              goto ShowIt;
	}

        if (!IsWindow(hwnd))
        {
            // Bogus case - we've already been destroyed somehow (by app, GP, etc.)
            DebugErr(DBF_ERROR,
                    "Dialog should be dismissed with EndDialog, not DestroyWindow");
            return 0;
        }
    }

#ifdef DISABLE
  modeInput = IMD_NONE;
#endif

  result = ((PDLG)hwnd)->result;

  DestroyWindow(hwnd);

  return(result);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DialogBoxIndirect() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IDialogBoxIndirect(hInstance, hdt, hwndOwner, pfnDialog)

HINSTANCE	hInstance;
register HGLOBAL hdt;
register HWND	hwndOwner;
DLGPROC 	pfnDialog;

{
  return(DialogBoxIndirectParam(hInstance, hdt, hwndOwner, pfnDialog, 0L));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DialogBoxIndirectParam() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IDialogBoxIndirectParam(hInstance, hdt, hwndOwner,
		  	             pfnDialog, lParam)

HINSTANCE	hInstance;
register HGLOBAL hdt;
register HWND	hwndOwner;
DLGPROC 	pfnDialog;
LPARAM		lParam;
{
  BOOL		fDisabled;
  LPDLGTEMPLATE lpdt;
  HWND		hwnd;
  BOOL		fHwndOwnerIsActiveWindow = FALSE;

  if (hwndOwner)
    {
      if (!CheckHwnd(hwndOwner))
	  return(-1);

      /* Fix for Bug #1897 -- SANKAR -- 08-09-89 ---  */
      /* Cannot really have a popup owned by a child. */
      if (TestwndChild(hwndOwner))
	  hwndOwner = GetTopLevelTiled(hwndOwner);

      fDisabled = TestWF(hwndOwner, WFDISABLED);
      fHwndOwnerIsActiveWindow = (hwndOwner == hwndActive);
      EnableWindow(hwndOwner, FALSE);
    }

  hwnd = NULL;
  if (lpdt = (LPDLGTEMPLATE)LockResource(hdt))
    {
      hwnd = CreateDialogIndirectParam(hInstance, (LPSTR)lpdt,
			hwndOwner, pfnDialog, lParam);
      UnlockResource(hdt);
    }

  return(DialogBox2(hwnd, hwndOwner,
		    fDisabled, fHwndOwnerIsActiveWindow));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DialogBox() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IDialogBox(hInstance, lpszDlgName, hwndOwner, pfnDialog)

HINSTANCE     hInstance;
LPCSTR	      lpszDlgName;
register HWND hwndOwner;
DLGPROC       pfnDialog;

{
  return(DialogBoxParam(hInstance, lpszDlgName, hwndOwner, pfnDialog, 0L));
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DialogBoxParam() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int API IDialogBoxParam(hInstance, lpszDlgName, hwndOwner, pfnDialog, lParam)

HINSTANCE     hInstance;
LPCSTR	      lpszDlgName;
register HWND hwndOwner;
DLGPROC       pfnDialog;
LPARAM	      lParam;
{
  int		ret;
  register HWND hwnd;
  BOOL		fDisabled;
  BOOL		fHwndOwnerIsActiveWindow = FALSE;
  HCURSOR	hWaitCursor;
  
  if (hwndOwner)
    {
      if (!CheckHwnd(hwndOwner))
	  return(-1);

      /* Cannot really have a popup owned by a child. */
      if (TestwndChild(hwndOwner))
	  hwndOwner = GetTopLevelTiled(hwndOwner);

      fDisabled = TestWF(hwndOwner, WFDISABLED);
      fHwndOwnerIsActiveWindow = (hwndOwner == hwndActive);	 
      EnableWindow(hwndOwner, FALSE);
    }

  /* Don't show cursors on a mouseless system. */
  if (rgwSysMet[SM_MOUSEPRESENT])
    {
      extern HCURSOR	  hCurCursor;

      hWaitCursor = LoadCursor(NULL, IDC_WAIT);

      /* Don't put up another hourglass, the app's handling it already. 
       */
      if (hCurCursor != hWaitCursor)
	{
	  SetCursor(hWaitCursor);
	}
    }

  /* The lParam value is passed to the dialog proc in the lParam parameter of
   * the WM_INTIDIALOG message.  
   */

  hwnd = CreateDialogParam(hInstance, lpszDlgName, hwndOwner, pfnDialog, lParam);
  ret = DialogBox2(hwnd, hwndOwner, fDisabled, fHwndOwnerIsActiveWindow);

  return(ret);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  MapDialogRect() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API IMapDialogRect(hwnd, lprc)

register HWND hwnd;
LPRECT	      lprc;

{
  lprc->left   = MultDiv(lprc->left,   ((PDLG)hwnd)->cxChar, 4);
  lprc->right  = MultDiv(lprc->right,  ((PDLG)hwnd)->cxChar, 4);
  lprc->top    = MultDiv(lprc->top,    ((PDLG)hwnd)->cyChar, 8);
  lprc->bottom = MultDiv(lprc->bottom, ((PDLG)hwnd)->cyChar, 8);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetDialogBaseUnits() -  					            */
/*									    */
/*--------------------------------------------------------------------------*/
DWORD API GetDialogBaseUnits()
/* effects: Returns the base height used for dialog box units in the
 * high-order word and the width in the low-order word.  
 */
{
  return(MAKELONG(cxSysFontChar,cySysFontChar));
}

