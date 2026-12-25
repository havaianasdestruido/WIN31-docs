#include "nodefs.h"
#include "windows.h"
#include "winexp.h"
#include "spool.h"
#include "spooler.h"
#ifdef JUMBO
#include "spqp.h"
#endif

#ifdef PRINT_ADMIN

extern HANDLE hAdminAccTable;	// HANDLE to the accelerator table for the
				// network mode menus, if there isn't an
				// accelerator table then this well be NULL
extern BOOL fNetMode;

#endif //PRINT_ADMIN

long lLastPaint;

short fDisplay=FALSE;
extern short fSize;
short maxport = 0;
short diskneeded;
short beepcnt = 0;
short ActiveJobs = 0;
char OutOfMemString[256];
SERVER *servers[MAXPORT] = {0,0,0,0,0};

short wPrio, cbTrans;

#ifdef JUMBO
WORD wUpdTicks = TIME_REPAINT;
BOOL bRetryAutoShutdown = FALSE;
#endif

/* REVIEW: both iAlertMode and hWnd are declared in multiple modules, and
   with conflicting types (short vs. int).  The types should be settled on
   and all but one declaration should be "extern".

   -- gregj
*/

int iAlertMode = ALERT_FLASH;
short flashid = 0;

FARPROC TimerProc;
HWND  hWnd = 0;

HANDLE hInst;
HANDLE hAccel;

/* Help stuff */
WORD   menuId  =0;
LONG   menuBits=0;
LONG   dlgHelp =0;
FARPROC   lpfnNextHook;
DWORD dwContext;
WORD wHelpMessage;
int  DelayCount = 0;
BOOL fExiting = FALSE;

void NEAR PASCAL TestSpoolerKey(PMSG);

// wPrio	0 high, 1 med, 2 low

void FAR PASCAL SetCBTrans()
{
	/* high = 2048
	 * medium = 512
	 * low = 32
	 */
	cbTrans = SPOOL_LEN >> (wPrio*3);
	DelayCount = 10*wPrio*wPrio*wPrio;
}

// kinda like WinMain(), look in spstart.asm

int FAR PASCAL PrintManMain(void)
{
    register SERVER *server;
    MSG msg;
    short fActive;		/* do we have any data for output? */
    short j;

    while (TRUE)
      {

    	fActive=FALSE;
    	for (j = 0; j < MAXPORT; j++)
	  {
	    // is there a server here?
	    if (!(server = servers[j]))
		continue;

	    // does the server have an unpaused job?
	    if (!server->hJCB || (server->pause && server->type != EOF))
		continue;

	    // we have job to output.  Write data to port
#ifdef JUMBO
	    if ((!server->bQPActive && !Output(server)) ||
		(server->bQPActive && !bQPOutput(&server->qpdata, server)))
#else
	    if (!Output(server))
#endif
	      {
		// is this the end of the job?
		if (server->type == EOF || !GetMorePageData(server))
		  {
		    server->type = EOF;  /* for second condition */
		    server->cchSent = 0L;
		    server->pause &= SP_RMVJOB;
#ifdef WINBALL
		    NotifyQueueStatusChange (server->printername,
					server->portname, server->pause,
					server->jobcnt-1, server->hJCB, FALSE);
#endif
		    DeleteSpoolJob(server, server->hJCB);
		  }

		fActive=TRUE;
	      }
	    else
	      {
		// if enough time went by, repaint percentages
	        if (fDisplay && fSize && (GetCurrentTime()-lLastPaint)>TIME_REPAINT)
		  {
		    lLastPaint = GetCurrentTime();
#ifdef JUMBO
		    vQPPublishUpdates();
#endif
		    MakeScreen();
		  }

		// buffer non-empty: don't wait for message
		fActive=TRUE;
	      }
	  }

	/* if we left data in a buffer, either by not emptying it or
	 * by refilling it, we don't wait to wait for another message,
	 * so just handle one if we have it, and continue regardless.
	 * if there isn't any data in the buffers, we don't want to 
	 * chew up CPU time other apps need to finish printing.  GDI
	 * will post a message when data is ready.
	 */
	if (fActive)
	  {
	    int DelayLoop;

GetAnotherMessage:
	    // check for messages, yield to others

	    DelayLoop = DelayCount;
	    while (DelayLoop && !PeekMessage(&msg, NULL, 0, 0, 0))
		 DelayLoop--;

	    if (!PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		continue;
	  }
	else
#ifdef JUMBO
	  {
	    /* For JUMBO, when the print manager is inactive, send
	     * a periodic message to get status updates from the
	     * queue processors.  This timer is in effect only when
	     * there are no jobs queued.
	     */
	    WORD wTicks;

	    /* The high bit of the ticks count is set if the queue
	     * processor changed the default delay and wants it to
	     * remain in effect until it changes it again.  Otherwise,
	     * it may have changed the tick count but only wants it
	     * to effect one call.
	     */
	    if (wUpdTicks & 0x8000) {
		wTicks = wUpdTicks & ~(0x8000);
	    } else {
		wTicks = wUpdTicks;
		wUpdTicks = TIME_REPAINT;
	    }
	    if (wTicks != 0)
		SetTimer(hWnd, WMSP_QPUPDATE, wTicks, TimerProc);
	    GetMessage(&msg, NULL, 0, 0);
	  }
#else
	    GetMessage(&msg, NULL, 0, 0);
#endif

	// exit if we got a quit message
	if (msg.message == WM_QUIT)
	    return 0;

	// handle the message...
	TestSpoolerKey(&msg);

#ifdef PRINT_ADMIN
	if (fNetMode && (hAdminAccTable != NULL)) {
	  if (!TranslateAccelerator (hWnd, hAdminAccTable, &msg)) {
 	     TranslateMessage(&msg);
	     DispatchMessage(&msg);
	  }
	}
	else {
          if (!TranslateAccelerator(hWnd, hAccel, &msg)) {
 	      TranslateMessage(&msg);
	      DispatchMessage(&msg);
          }
	}
#else
        if (!TranslateAccelerator(hWnd, hAccel, &msg)) {
	    TranslateMessage(&msg);
	    DispatchMessage(&msg);
        }
#endif //PRINT_ADMIN

	// empty the message queue before doing more output
	if (fActive)
	    goto GetAnotherMessage;

#ifdef JUMBO
	/* If we delayed auto shutdown because a queue processor is
	 * still sending data, then attempt to shutdown now.
	 */
    	if (!ActiveJobs && bRetryAutoShutdown)
	    TryAutoShutdown();
#endif
      }
} 


/*
 *	TestSpoolerKey
 *
 *	This function forces keyboard messages to go to the main window
 *	even if the window with the input focus is one of the client buttons,
 *	which removes a number of mouse-related bugs and/or quirks.
 */

void NEAR PASCAL TestSpoolerKey(PMSG pmsg)
{
     if (!fDisplay)
	return;

     switch (pmsg->message)
	{
     case WM_KEYDOWN:
     case WM_SYSKEYDOWN:
     case WM_CHAR:
     case WM_SYSCHAR:
     case WM_KEYUP:
     case WM_SYSKEYUP:
	if (GetActiveWindow() == hWnd)
	    pmsg->hwnd = hWnd;
	}

     return;
}
        
// sends data out to the proper port
//
// returns:
//	FALSE	the server buffer is empty
//	TRUE	there is still data in the server buffers

// much of this code is cloned in bQPOutput() and wPMWrite() in
// spqp.c for JUMBO, if you change something here then check those
// two routines to see if it makes sense to make the same changes

BOOL JUMBONEARFAR PASCAL Output(register SERVER *server)
{
    short i, charcnt, charsent, err, res;
    register PSTR buf;
    SPPORT *pport;

    if (!(i = server->bufend - server->bufstart))
	return FALSE;

    if (server->type == EOF)
	return FALSE;

    if (server->type == DIALOG)
      {
	HWND hwndT=hWnd;

	if (!server->remotename)
	  {
	    /* only alert on net jobs
	     */
	    if (GetActiveWindow() != hWnd)
	      {
		switch (iAlertMode)
		  {
		case ALERT_IGNORE:
		    return FALSE;

		case ALERT_ALWAYS:
		    SetActiveWindow(hWnd);
		    return TRUE;
		    break;

		case ALERT_FLASH:
		default:
		    server->pause |= SP_ATTENTIONPAUSE;
		    MessageBeep(1);
		    MessageBeep(1);
		    if (!flashid)
			    flashid = SetTimer(hWnd, hWnd, 500, TimerProc);
		    return TRUE;
		  }
	      }

	    server->valid |= SRV_JCBLOCKED;
	    if (MessageBox(hwndT, server->buffer-DPCHDLG, server->portname, MB_OKCANCEL) == IDCANCEL)
		server->type = EOF;
	    server->valid &= ~SRV_JCBLOCKED;
	  }
	return FALSE;
      }

#ifdef JUMBOBLOCKS
    /* This routine may modify i and server->bufstart.  It can also do
     * some funky stuff if it reads in the block header that it should
     * be using a queue processor -- it will return here and the next
     * time through the main loop PrintManMain will call bQPOutput
     * instead of Output.
     */
    if ((server->nBlockFlag != BLOCK_INACTIVE) &&
	!(i = wBLOCKHandleBlocks(server))) {
	return TRUE;
    }
#endif

    buf = &server->buffer[server->bufstart];

    if (server->portfn == SPP_RETRY)
      {
	JCB FAR * jcb = (JCB FAR *)GlobalLock(server->hJCB);

	pport = OpenPort(server, jcb);
	GlobalUnlock(server->hJCB);

	if (pport == SPP_RETRY)
	    return i;

	if (pport == SPP_CANCEL)
	  {
	    server->pause |= SP_QUEUESTALL;
	    if (fDisplay)
		MakeScreen();
	    return 0;
	  }

	server->portfn = pport;
      }
    else
	pport = server->portfn;

    if (diskneeded || (pport->type & SP_FILE_PORT))
	charcnt = i;
    else
	charcnt = (i > cbTrans? cbTrans: i);

TryAgain:

    if ((charsent = WritePort(server, pport, buf, charcnt, &err)) & COMM_ERR_BIT)
      {
#ifdef WINBALL
	NotifyQueueError (server, err);
#endif
	server->pause |= SP_SYSTEMPAUSE;
	res = SpoolerError(IDS_NAME, err, MB_RETRYCANCEL | MB_ICONHAND, (LPSTR)server->portname);
	server->pause &= ~SP_SYSTEMPAUSE;
        
        // It's possible to be here while the printmanager is shutting down,
        // it's not a sensible idea to retry writing to the port while 
        // things are collapsing around printman's ears. Hence the fExiting.
	if (res == IDRETRY && !fExiting)
	    goto TryAgain;

	server->pause |= SP_QUEUESTALL;

	charsent &= ~COMM_ERR_BIT;
	if (fDisplay)
	    MakeScreen();
      }

    server->bufstart += charsent;

    server->cchSent += charsent;

#ifdef JUMBOBLOCKS
    if (server->nBlockFlag != BLOCK_INACTIVE)
	vBLOCKIgnoreBlocks(server, charsent);
#endif

    return i - charsent;
}


void FAR PASCAL HandleOutOfMemory()
{
	MessageBox(hWnd, OutOfMemString, NULL, MB_SYSTEMMODAL | MB_ICONHAND);
}



int FAR PASCAL MessageFilter(int nCode, WORD wParam, LPMSG lpMsg)
{

  if (nCode < 0)
      goto DefHook;

  if (nCode == MSGF_MENU) {

      if (lpMsg->message == WM_KEYDOWN && lpMsg->wParam == VK_F1) {
          // Window of menu we want help for is in loword of lParam.

          PostMessage(hWnd, wHelpMessage, MSGF_MENU, MAKELONG((WORD)lpMsg->hwnd,0));
          return 1;
      }

  } else if (nCode == MSGF_DIALOGBOX) {

      if (lpMsg->message == WM_KEYDOWN && lpMsg->wParam == VK_F1) {
          // Dialog box we want help for is in loword of lParam 

          PostMessage(hWnd, wHelpMessage, MSGF_DIALOGBOX, MAKELONG(lpMsg->hwnd, 0));
          return 1;
      }

  } else

DefHook:
     return (int)DefHookProc(nCode, wParam, (LONG)lpMsg, &lpfnNextHook);

  return 0;
}
