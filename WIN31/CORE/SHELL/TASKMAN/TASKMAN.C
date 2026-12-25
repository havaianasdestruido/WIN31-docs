/****************************************************************************/
/*									    */
/*  TASKMAN.C - 					    Chip Anderson   */
/*									    */
/*	Windows Desktop Manager 					    */
/*									    */
/****************************************************************************/
#include "taskman.h"
#ifdef DBCS_IME
#include <winnls.h>
#endif

int	    MyX = 0;
int	    MyY = 0;


BOOL FAR PASCAL IsWinoldapTask(HANDLE);
void FAR PASCAL SwitchToThisWindow(HWND, BOOL);
void FAR PASCAL CascadeChildWindows(HWND, WORD);
void FAR PASCAL TileChildWindows(HWND, WORD);


/*--------------------------------------------------------------------------*/
/*									    */
/*  ActivateSelectedWindow() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ActivateSelectedWindow(HWND hwndLB)

{
  int		    nIndex;
  HWND		    hwndT;
  HWND		    hwndLastActive;
  DWORD 	    lTemp;

  /* Get the hwnd of the item which was selected. */
  nIndex = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);
  hwndT = (HWND)SendMessage(hwndLB, LB_GETITEMDATA, nIndex, 0L);

  if (!IsWindow(hwndT))
      /* We gotta make sure the window is valid before doing shit with it. An
       * app may terminate itself in the background rendering these window
       * handles invalid. 
       */
      goto Beep;

  /* Switch to that task. */

  /* HACK!  Activate the window in the hwndLastActive field of the WndStruct. 
   */
  hwndLastActive = GetLastActivePopup(hwndT);

  if (!IsWindow(hwndLastActive))
      goto Beep;

  /* But only if it isn't disabled. */
  lTemp = GetWindowLong(hwndLastActive, GWL_STYLE);
  if (!(lTemp & WS_DISABLED))
      /* HACK!! Use SwitchToThisWindow() to bring dialog parents as well. */
      SwitchToThisWindow(hwndLastActive, TRUE);
  else
Beep:
      MessageBeep(0);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TaskmanDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL TaskmanDlgProc(hDlg, wMsg, wParam, lParam)

register HWND	hDlg;
register WORD	wMsg;
WORD		wParam;
LONG		lParam;

{
  static BOOL   fCalledEndDialog=FALSE;
       /* Keep this static so that we know when we have called EndDialog to
	* exit.  This allows us to exit task man if it ever gets deactivated
	* prematurely without accidently calling EndDialog multiple times...
	*/
  int		dx;
  int		dy;
  int		dxScreen;
  int		dyScreen;
  int		nIndex;
  RECT		rc;
  HWND		hwndLB;
  HWND		hwndNext;
  char		szTempField[MAXTASKNAMELEN];

  hwndLB = GetDlgItem(hDlg, IDD_TASKLISTBOX);

  switch (wMsg)
    {
      case WM_INITDIALOG:
	  GetWindowRect(hDlg, (LPRECT)&rc);
	  dx = rc.right - rc.left;
	  dy = rc.bottom - rc.top;
	  dxScreen = GetSystemMetrics(SM_CXSCREEN);
	  dyScreen = GetSystemMetrics(SM_CYSCREEN);

	  /* HACK! Center the Window around the point where the user clicked.
	   *	   Use the center of the screen for CTRL-ESC.
	   */
	  if ((MyX == 0) && (MyY == 0))
	    {
	      /* Center the dialog. */
	      MyX = (dxScreen - dx) / 2;
	      MyY = (dyScreen - dy) / 2;
	    }
	  else
	    {
	      MyX = max(MyX - (dy/2), 0);
	      MyX = min(MyX, dxScreen - dx);
	      MyY = max(MyY - (GetSystemMetrics(SM_CYCAPTION)*2), 0);
	      MyY = min(MyY, dyScreen - dy);
	    }

	  MoveWindow(hDlg, MyX, MyY, dx, dy, FALSE);

	  /* Search the window list for enabled top level windows. */
	  hwndNext = GetWindow(hDlg, GW_HWNDFIRST);
	  while (hwndNext)
	    {
	      /* Only add non-owned, visible, non-Taskman, Top Level Windows. */
	      if ((hwndNext != hDlg) &&
		  (IsWindowVisible(hwndNext)) &&
		  (!GetWindow(hwndNext, GW_OWNER)))
		{
		  if (GetWindowText(hwndNext, (LPSTR)szTempField, sizeof(szTempField)))
                    {
#ifdef DBCS
		      // truncate last char, if a last char is a first byte
		      // of dbc - yukini
		      char *p = szTempField;
		      while (*p) {
			  if (IsDBCSLeadByte(*p++)) {
			      if (!*p)
				  *(--p) = '\0';
			      p++;
			  }
		      }
#endif
 		      nIndex = (int)SendMessage(hwndLB, LB_ADDSTRING, 0, (DWORD)(LPSTR)szTempField);
		      SendMessage(hwndLB, LB_SETITEMDATA, nIndex, (DWORD)hwndNext);
                    }
		}
	      hwndNext = GetWindow(hwndNext, GW_HWNDNEXT);
	    }
	  SendMessage(hwndLB, LB_SETCURSEL, 0, 0L);
          /* Make taskman a topmost window.
	   */
          SetWindowPos(hDlg, (HWND)-1, 0, 0, 0, 0,
                       SWP_NOSIZE | SWP_NOMOVE);
	  break;

      case WM_ACTIVATEAPP:
	  if (wParam)
	      return(FALSE);

          /* If we are not visible when we get this message it is because
           * we are already in the process of terminating.  If we don't
           * ignore this we get into a weird race condition and the frame
           * of the window being activated doesn't get fully drawn.  (BG)
           */
          if (!fCalledEndDialog)
              PostMessage(hDlg, WM_USER+100, 0, 0L);
	  break;

      case WM_USER+100:
          if (!fCalledEndDialog)
            {
              fCalledEndDialog = TRUE;
              EndDialog(hDlg, FALSE);
            }
          break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_TASKLISTBOX:
		  switch (HIWORD(lParam))
		    {
		      case LBN_DBLCLK:
			  EndDialog(hDlg, FALSE);
			  ActivateSelectedWindow(hwndLB);
			  break;
#ifdef DBCS_IME
		      {
		      static  BOOL bPrvIMEStat;

		      case LBN_SETFOCUS:
			  bPrvIMEStat = WINNLSEnableIME((HWND)NULL,FALSE);
			  break;

		      case LBN_KILLFOCUS:
			  if(bPrvIMEStat) WINNLSEnableIME((HWND)NULL,TRUE);
			      break;
		      }
#endif
		      default:
			  return(FALSE);
		    }
		  break;

	      case IDOK:
                  fCalledEndDialog = TRUE;
		  EndDialog(hDlg, FALSE);
		  ActivateSelectedWindow(hwndLB);
		  break;

	      case IDCANCEL:
                  fCalledEndDialog = TRUE;
		  EndDialog(hDlg, FALSE);
		  break;

	      case IDD_TERMINATE:
		{
		  LONG	    lTemp;

		  /* Get the hwnd of the item which was selected. */
		  nIndex = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);
		  hwndNext = (HWND)SendMessage(hwndLB, LB_GETITEMDATA, nIndex, 0L);

                  if (!IsWindow(hwndNext))
                    {
                      fCalledEndDialog = TRUE;
                      EndDialog(hDlg, FALSE);
                      MessageBeep(0);
                      break;
                    }
		  
	          /* Test if the toplevel window is disabled. If it is 
		   * diabled, we don't want to send a WM_CLOSE message to
		   * the parent. This is because the app could have a dialog
		   * box up and it's not expecting a CLOSE message...
		   * Nasty rips can happen... Instead, active the window so
		   * that the user can dismis any dialog box or fix whatever
		   * is causing the top level window to be disabled...
		   */

		  lTemp = GetWindowLong(hwndNext, GWL_STYLE);
                  if (lTemp & WS_DISABLED)
		    {
                      fCalledEndDialog = TRUE;
		      EndDialog(hDlg, FALSE);
		      MessageBeep(0);
		      ActivateSelectedWindow(hwndLB);
		    }
                  else
                    {
                      /* Always activate the window first.  This prevents
                       * apps from going to Beep mode.  Failing to do this
                       * can cause re-entrancy problems in the app if we
                       * do this again before activating the app.
                       *
                       * However, don't do this if it is a old app task.
                       */
		      EndDialog(hDlg, TRUE);

                      if (!IsWinoldapTask(GetWindowTask(hwndNext)))
                          ActivateSelectedWindow(hwndLB);

                      if (IsWindow(hwndNext))
                        {
                          /* If in the process of activating the window, the
			   * app decided to disable itself, 
			   */
         		  lTemp = GetWindowLong(hwndNext, GWL_STYLE);
                          if (!(lTemp & WS_DISABLED))
  		              PostMessage(hwndNext, WM_CLOSE, 0, 0L);
                        }
		    }
		  break;
		}

	      case IDD_TILE:
	      case IDD_CASCADE:
		{
		  HWND hwndDesktop;

		  ShowWindow(hDlg, SW_HIDE);

		  hwndDesktop = GetDesktopWindow();
		  if (wParam == IDD_CASCADE)
		      CascadeChildWindows(hwndDesktop, 0);
		  else
                    {
                      /* Shift down, tile vertically, else horizontally.
		       */
		      TileChildWindows(hwndDesktop, 
                        ((GetKeyState(VK_SHIFT)<0x8000) ? MDITILE_VERTICAL : MDITILE_HORIZONTAL));
                    }
                  fCalledEndDialog = TRUE;
		  EndDialog(hDlg, TRUE);
		  break;
		}

	      case IDD_ARRANGEICONS:
	          /* Let us restore the saved bits before ArrangeIcons
		   * FIX for Bug #4884; --SANKAR-- 10-02-89
		   */
	          ShowWindow(hDlg, SW_HIDE);
		  ArrangeIconicWindows(GetDesktopWindow());
                  fCalledEndDialog = TRUE;
		  EndDialog(hDlg, TRUE);
		  break;
	    }
	  break;

      default:
	  return(FALSE);
    }
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  WinMain() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL WinMain(hInstance, hPrevInstance, lpszCmdLine, nCmdShow)

HANDLE	    hInstance;
HANDLE	    hPrevInstance;
LPSTR	    lpszCmdLine;
int	    nCmdShow;

{
  int	    ret=0;
  FARPROC   lpfnDialog;
  VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL);

  /* Only one copy at a time. */
  if (hPrevInstance)
      return(FALSE);

  if (*lpszCmdLine)
    {
      /* FIX30: Center the Window where the user downclicked. */
      while ((*lpszCmdLine) && (*lpszCmdLine != ' '))
	{
	  MyX *= 10;
	  MyX += (*lpszCmdLine - '0');
	  lpszCmdLine++;
	}

      if (*lpszCmdLine)
	  lpszCmdLine++;

      while ((*lpszCmdLine))
	{
	  MyY *= 10;
	  MyY += (*lpszCmdLine - '0');
	  lpszCmdLine++;
	}
    }

  if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),
	"RegisterPenApp"))
      (*lpfnRegisterPenApp)((WORD)1, TRUE); // be Pen-Enhanced

  lpfnDialog = MakeProcInstance((FARPROC)TaskmanDlgProc, hInstance);
  if (lpfnDialog)
    {
      ret = DialogBox(hInstance, MAKEINTRESOURCE(TASKMANDLG), (HWND)NULL, lpfnDialog);
      FreeProcInstance(lpfnDialog);
    }

  if (lpfnRegisterPenApp)
	(*lpfnRegisterPenApp)(1, FALSE);   // deregister

  return(ret);
}
