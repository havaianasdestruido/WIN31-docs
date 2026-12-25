#define WIN31
#include "nodefs.h"
#include "windows.h"
#include "winexp.h"
#include "spool.h"
#include "spooler.h"

#ifndef PRINT_ADMIN	/* help IDs are in WinNet if PRINT_ADMIN */
#include "sphelp.h"
#endif

#ifdef JUMBO
#include "spqp.h"
extern long lLastPaint;
extern void far pascal SetupSelection(BOOL fExplain);
#endif


short diskneeded;
short beepcnt;
BOOL fOutOfDisk = FALSE;// Set when the Spooler has put up the OutOfDisk
                        // Space error.
short fSuicide;

extern SERVER *servers[];
extern HWND hwndPause, hwndResume, hwndAbort;
extern BOOL fNetwork;
extern LONG menuBits;
extern WORD menuId;

short flashid;

extern int iAlertMode;
extern TIMEFORMAT tf;

FARPROC TimerProc;

/* REVIEW: hWnd is declared in multiple modules.  All but one declaration
   should be "extern".

   -- gregj
*/

HWND  hInst, hWnd;

#ifdef PRINT_ADMIN
extern void far pascal AdminDeInit (void);
extern BOOL far pascal AdminSetSelection (LPSTR);
extern LONG far pascal AdminQuerySelection (LPWNPMSEL);
extern BOOL far pascal ValidDblClick(HWND, LONG);

extern BOOL fNetMode;
extern BOOL fPrintExt;
#endif

void far pascal SpoolerMouse (HWND, WORD, long);
BOOL far pascal SpoolerScroll(HWND, WORD, long);
BOOL far pascal SpoolerHorzScroll(WORD, LONG);
void far pascal InitSpoolerMenu(HMENU);
void far pascal SpoolerCommand(HWND, WORD);
int far pascal OKToClose(int);
void far pascal SpoolerResize(short, long);
void far pascal WinIniChange(LPSTR);
BOOL far pascal About(HWND, unsigned, WORD, LONG);
void far pascal SpoolerWndCreate(HWND);
void far pascal SpoolerWndDestroy(HWND);
void far pascal SpoolerPaint(HWND);
long far pascal SpoolerKey(short,WORD,LONG);
// Pen Stuff.
static VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL) = NULL;


void FAR PASCAL SPHelp(HWND hwnd)
{
#ifdef DEBUG
        char szTemp[128];
#endif

#ifdef PRINT_ADMIN
	if (fNetMode)
	   WNetPrintMgrExtHelp (dwContext);
	else
#endif

#ifdef DEBUG
        wsprintf(szTemp,"sp.sph: Help on %d\n\r", dwContext);
        OutputDebugString(szTemp);
#endif

	if (!WinHelp(hwnd, szHelpFile, HELP_CONTEXT, dwContext))
          {
	    SpoolerError(IDS_NOHELPTITLE,IDS_NOHELPMSG,MB_OK|MB_ICONEXCLAMATION,NULL);
          }  
}

HWND NEAR PASCAL GetRealParent(HWND hwnd)
{
	// run up the parent chain until you find a hwnd 
	// that doesn't have WS_CHILD set

	while (GetWindowLong(hwnd, GWL_STYLE) & WS_CHILD)
		hwnd = GetWindowWord(hwnd, GWW_HWNDPARENT);

	return hwnd;
}

void near pascal CheckStartingJobs()
{
    int i;

    for (i = 0; i < MAXPORT; i++) {
	if (!servers[i])
	    continue;
	StartWaitingJobs(servers[i]);
    }
}

/*
 *	Main window proc for spooler
 *
 *	This ought to be resident when things are going since GDI
 *	will send and post messages to the window
 */

long FAR PASCAL SpoolerWndProc(HWND hwnd, unsigned message, WORD wParam, LONG lParam)
{
    short i;

    switch (message)
    {

#ifdef PRINT_ADMIN

	case PM_REFRESH:
	    PostMessage(hwnd, WM_COMMAND, IDM_CHANGE_MENUS, 0);
	    break;

	case PM_SELQUEUE:
	    return AdminSetSelection ((LPSTR)lParam);
	    break;

	case PM_QUERYSEL:
	    return AdminQuerySelection ((LPWNPMSEL)lParam);
#endif

#ifdef WINBALL
	case PM_QUERYQDATA:
	    return QueryQueueData (wParam, lParam);
#endif

	/* winnet alerted queue change - invalidate screen */

	case SP_QUEUECHANGED:
	    if ((int)wParam < 0) {
		for (i=0; i<MAXPORT; i++) {
		    if (servers[i] && servers[i]->hRemoteJobs) {
			GlobalFree(servers[i]->hRemoteJobs);
			servers[i]->hRemoteJobs = NULL;
		    }
		}
	    } else if (wParam < MAXPORT) {
		if (servers[wParam] && servers[wParam]->hRemoteJobs) {
		    GlobalFree(servers[wParam]->hRemoteJobs);
		    servers[wParam]->hRemoteJobs = NULL;

		    // and free all the stuff on the same port
		    for (i = wParam + 1; i < MAXPORT; i++) {

			if (!servers[i] || !servers[i]->remotename || !servers[i]->bDupePort)
			    continue;

		    	if (!lstrcmpi(servers[wParam]->portname, servers[i]->portname)) {
			    GlobalFree(servers[i]->hRemoteJobs);
			    servers[i]->hRemoteJobs = NULL;
			}
		    }
		}
	    } else
		break;

	    if (fDisplay)
		MakeScreen();
	    break;

	// GDI calls us here to figure out how much disk space
	// we can free up.

	case SP_QUERYDISKAVAIL:
            if (fOutOfDisk)
                return 0L;

	    CheckStartingJobs();
	    if (!wParam)
	        return CalcDiskAvail();
	    if (fDisplay)
		MakeScreen();
	    break;

	case SP_DELETEJOB:
	    if (!servers[(short)lParam])
		break;

	    if (GlobalSize(wParam) < sizeof(JCB)) {
		GlobalFree(wParam);
		break;
	    }

	    if (flashid) {
		KillTimer(hwnd, hwnd);
		flashid = 0;
		FlashWindow(hwnd, FALSE);
	    }

	    if (servers[(short)lParam]->hJCB == wParam) {
#ifdef JUMBO
		if (servers[(short)lParam]->bQPActive)
		    servers[(short)lParam]->qpdata.bQPAbort = TRUE;
		else
#endif
		ResetPort(servers[(short)lParam]->portfn);
		servers[(short)lParam]->type = EOF;
		break;
	    }

#ifdef WINBALL
	    NotifyQueueStatusChange (servers[(short)lParam]->printername,
					servers[(short)lParam]->portname,
					servers[(short)lParam]->pause,
					servers[(short)lParam]->jobcnt-1,
					wParam, TRUE);
#endif
	    DeleteSpoolJob(servers[(short)lParam], wParam);
	    break;

	case SP_NEWJOB:
	    if (!servers[(short)lParam])
		return SP_ERROR;
	    	
	    if (!AddSpoolJob(servers[(short)lParam], wParam))
		return SP_ERROR;
	    else
		return TRUE;

	case SP_ISPORTFREE:
	    return !servers[wParam]->jobcnt;


	// GDI sends this to query disk needed and to have us
	// post the out of disk dialog.

	case SP_DISKNEEDED:
	    if (diskneeded = wParam)
	      {
		CheckStartingJobs();
	      }
	    ReplyMessage(0L);	    /* let the printing guy run */

	    if (lParam)
                {
                if (!fOutOfDisk)
                    {
                    // The dialog hasn't been posted yet...
                    fOutOfDisk = TRUE;
		    SpoolerError(IDS_NAME, IDS_OUTOFDISK, MB_APPLMODAL|MB_OK|MB_ICONEXCLAMATION, (LPSTR)lParam);
                    fOutOfDisk = FALSE;
                    }
                else
                    {
                    // The out of disk dialog is already up for another job.
                    SetActiveWindow(GetLastActivePopup(hWnd));
                    }
                }
	    break;

#ifdef JUMBO
	case WMSP_QPUPDATE:
	    vQPRecieveUpdateString(wParam, LOWORD(lParam));
	    if (fDisplay)
		SetupSelection(TRUE);
	    break;
#endif

	case WM_DESTROY:
	    if (fDisplay)
		SpoolerWndDestroy(hwnd);

#ifdef PRINT_ADMIN
	    if (fNetMode)
		AdminDeInit ();	/* deallocate admin-mode memory */
#endif

	    WinHelp(hwnd,szHelpFile,HELP_QUIT,0L);

	    PostQuitMessage(0);
	    break;

	case WM_VSCROLL:
	    if (fDisplay)
	        return SpoolerScroll(hwnd,wParam,lParam);
	    else
		break;

	case WM_HSCROLL:
	    if (fDisplay)
		return SpoolerHorzScroll(wParam,lParam);
	    else
		break;

	case WM_PAINT:
	    if (fDisplay)
	        SpoolerPaint(hwnd);
	    else
		return DefWindowProc(hwnd,WM_PAINT,wParam,lParam);
	    break;

	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_MOUSEMOVE:
	    if (fDisplay)
	        SpoolerMouse(hwnd,message,lParam);
	    break;

#ifdef PRINT_ADMIN
	case WM_LBUTTONDBLCLK:
	    if (fNetMode)
	       if (ValidDblClick (hwnd, lParam))
	          PostMessage (hWnd, WM_COMMAND, IDM_PROPERTIES, 0);
	    break;
#endif
	case WM_SYSKEYDOWN:
	case WM_SYSKEYUP:
	case WM_SYSCHAR:
	case WM_KEYDOWN:
	case WM_KEYUP:
	case WM_CHAR:
	    if (!fDisplay || !SpoolerKey(message,wParam,lParam))
		return DefWindowProc(hwnd,message,wParam,lParam);

	case WM_CREATE:
	    hWnd = hwnd;
	    break;

	case WM_SIZE:
	    if (wParam==SIZEICONIC && fDisplay)
		SpoolerWndDestroy(hwnd);
	    if (wParam!=SIZEICONIC && !fDisplay)
		SpoolerWndCreate(hwnd);
	    if (fDisplay)
		SpoolerResize(wParam,lParam);
	    break;

	case WM_INITMENU:
	    if (fDisplay)
	        InitSpoolerMenu((HMENU)wParam);
	    break;

#ifdef JUMBO
	case WMSP_QPPOSTUPD:
	    /* A tick count of -1 means reset.
	     */
	    if (LOWORD(lParam) == (WORD)-1) {
		KillTimer(hWnd, WMSP_QPUPDATE);
	        wUpdTicks = TIME_REPAINT;
		break;
	    }
	    /* Get the tick count and set a minimum delay
	     * to 1/10 second.
	     */
	    if ((wUpdTicks = LOWORD(lParam) & ~(0x8000)) < 100) {
		wUpdTicks = 100;
	    }
	    /* A 1 in the high word means keep the delay period
	     * until changed, a 0 means use it once.  We flag
	     * this by setting the high bit of the tick count.
	     * The timer is set in PrintManMain in spooler.c.
	     */
	    if (HIWORD(lParam)) {
		wUpdTicks |= 0x8000;
	    }
	    break;
#endif

	case WM_TIMER:
#ifdef JUMBO
	    if (wParam == WMSP_QPUPDATE) {
		KillTimer(hWnd, WMSP_QPUPDATE);
		lLastPaint = GetCurrentTime();
		vQPPublishUpdates();
		break;
	    }
#endif
	    FlashWindow(hwnd, TRUE);
	    if (!--beepcnt)
		    {
		    MessageBeep(1);
		    beepcnt = BEEPFREQ;
		    }
	    break;

	case WM_ACTIVATE:

	    if (wParam && ! HIWORD(lParam))
		SetFocus(hwnd);

	    for (i = 0; i < MAXPORT; i++)
		    if (servers[i])
			    servers[i]->pause &= ~SP_ATTENTIONPAUSE;
	    if (flashid)
		    {
		    KillTimer(hwnd, hwnd);
		    flashid = 0;
		    FlashWindow(hwnd, FALSE);
		    }
	    break;

	case WM_COMMAND:
#ifndef WINBALL			/* WINBALL always needs command msgs */
	    if (fDisplay)
#endif
	        SpoolerCommand(hwnd, wParam);
	    break;

	case WM_QUERYENDSESSION:
	    return OKToClose(MB_SYSTEMMODAL);

	case WM_ENDSESSION:
	    if (wParam)
	      goto SaveWindowPos;
	    break;

	case WM_CLOSE:
	    {
	    WINDOWPLACEMENT wp;
	    char szBuf[80];

#ifdef WINBALL	/* check winball first, OKToClose tears down stuff */
	    if (fPrintExt &&
		WNetPrintMgrCommand (hwnd, EXIT) != WN_SUCCESS)
		return TRUE;	/* WINBALL says please don't exit */
#endif

	    if (!OKToClose(FALSE))
		    return TRUE;

            fExiting = TRUE;

	    GetSpoolJob(SP_REGISTER,(long)0);

SaveWindowPos:

	    wp.length = sizeof(wp);
	    GetWindowPlacement(hWnd, &wp);

	    wsprintf(szBuf, "%d %d %d %d", wp.rcNormalPosition.left, wp.rcNormalPosition.top, wp.rcNormalPosition.right - wp.rcNormalPosition.left, wp.rcNormalPosition.bottom - wp.rcNormalPosition.top);
	    SetWinIni(IDS_SPOOLER, IDS_WINDOW, szBuf);

#ifdef PRINT_ADMIN
	    if (fPrintExt)
                WNetPrintMgrExiting();
#endif 

            // Deregester pen awareness.
            if (lpfnRegisterPenApp)      // global
                (*lpfnRegisterPenApp)((WORD)1, FALSE);   // deregister

	    DestroyWindow(hwnd);
            break;
	    }

	case WM_WININICHANGE:
	    WinIniChange((LPSTR)lParam);
	    break;

        case WM_MENUSELECT:
            if (HIWORD(lParam))
              {
                /* Save the menu the user selected 
		 */
                menuId = wParam;
                menuBits = lParam;
              }
            break;

	case WM_DROPOBJECT:
	    return 0x544E5250L;     // 'PRNT' tells fm to print

	default:
      	  if (message == wHelpMessage) {

		if (wParam == MSGF_MENU) {
		
			// Get outta menu mode if help for a menu item 

			if (menuId && HIWORD(menuBits)) {
				WORD m = menuId;	// save
				DWORD mb = menuBits;

				SendMessage(hWnd, WM_CANCELMODE, 0, 0L);

				menuId   = m;		// restore
				menuBits = mb;
			}

			if (!(LOWORD(menuBits) & MF_POPUP)) {

				if (LOWORD(menuBits) & MF_SYSMENU)
					dwContext = IDH_SYSMENU;
				else 
					dwContext = menuId + IDH_HELPFIRST;

				SPHelp(hWnd);
			}

		} else if (wParam == MSGF_DIALOGBOX) {

			// context range for message boxes

			if (dwContext >= IDH_MBFIRST && dwContext <= IDH_MBLAST)
				SPHelp(hWnd);

			// let dialog box deal with it

			PostMessage(GetRealParent((HWND)lParam), wHelpMessage, 0, 0L);
		}
	  } else
	        return DefWindowProc(hwnd, message, wParam, lParam);
    }

    return(0L);
}
