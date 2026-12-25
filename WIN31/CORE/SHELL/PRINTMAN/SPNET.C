/*
 *	SPNET.C
 *
 *	Network support code for the spooler...
 *
 *
 */

#include "windows.h"
#include "winexp.h"
#include "spool.h"
#include "spooler.h"

#ifndef PRINT_ADMIN	/* help IDs are in WinNet if PRINT_ADMIN */
#include "sphelp.h"
#endif

BOOL fWatchNetQueues=FALSE;
BOOL fWatchingQueues=FALSE;

// Handy place to put debug stuff.
#ifdef DEBUG
char szDebugTmp[256];
#endif

extern int iPort;
extern BOOL fNetwork;

typedef BOOL FAR PASCAL SPL_DLGPROC(HWND, unsigned, WORD, LONG);
SPL_DLGPROC NetOptionsDlgProc, NetQueueDlgProc, OtherQueueDlgProc;

extern int far pascal BuildTime(LPSTR,long);
extern int far pascal BuildLine(LPSTR,LPSTR,LPSTR,LPSTR,LPSTR,LPSTR);
extern void far pascal memcpy(LPSTR,LPSTR,WORD);

/*
 *  GetNetError
 *
 *  Copies text of network error into buffer
 */

int near pascal GetNetError(WORD status, LPSTR lpsz, WORD cch)
{
    WORD error;

    /* we'll use the driver's error code if it supplied one, else, we'll
     * use the generic error text
     */
    if (status != WN_NET_ERROR || WNetGetError(&error) != WN_SUCCESS ||
	WNetGetErrorText(error,lpsz,&cch) != WN_SUCCESS)
	    cch=LoadString(hInst,IDS_NETERROR+status,lpsz,cch);

    return cch;
}

/*
 *  NetError
 *
 *  Reports a network error
 */

void far pascal NetError(HWND hwnd, WORD status)
{
    char sz[200];

    GetNetError(status,sz,sizeof(sz));
    MessageBox(hwnd,sz,NULL,MB_OK|MB_ICONHAND);
}


/*
 *  WatchAllQueues
 *
 *  Turns on queue watching for all remote queues being displayed
 */

void far pascal WatchAllQueues( void )
{
    int i, j;
    int status;
    char szT[128];
    WORD bsize;
    char szUsername[80];
    WORD cch=sizeof(szUsername);

    if (fWatchingQueues)
	return;

    fWatchingQueues=TRUE;

    if (!(WNetGetCaps(WNNC_PRINTING) & WNNC_PRT_WatchQueue))
	return;

    if (WNetGetUser(szUsername,&cch) != WN_SUCCESS)
	szUsername[0]=0;

    for (i = 0; i < MAXPORT; i++) {

	if (!servers[i] || !servers[i]->remotename)
	    continue;

	// only watch a port once.  this makes us watch only the first port

	if (servers[i]->bDupePort)
	    continue;

	status = WNetWatchQueue(hWnd, servers[i]->portname, szUsername, i);

	if (status != WN_SUCCESS) {
#ifdef DEBUG
            wsprintf(szDebugTmp,"sp.waq: WatchQ returned 0x%x on %s for %s\n\r", status, (LPSTR) servers[i]->portname, (LPSTR) szUsername);
            OutputDebugString(szDebugTmp);
#endif
            // This could be because a printer we thought was only 
            // temporarily available is really messed up. We don't
            // really want to stick a dialog in peoples faces as this
            // could happen a lot...
            // Special case a closed connection - don't put up an error.
            bsize = sizeof(szT);
	    if (WNetGetConnection(servers[i]->portname, szT, &bsize) != WN_CONNECTION_CLOSED)
	        NetError(hWnd,status);
	} else {
	    for (j = i + 1; j < MAXPORT; j++) {

		if (!servers[j] || !servers[j]->remotename)
		    continue;

		if (!lstrcmpi(servers[i]->portname, servers[j]->portname))
		    servers[j]->bDupePort = TRUE;
	    }
	}
    }
}


/*
 *  UnwatchAllQueues
 *
 *  Turns off queue watching for all remote queues being displayed
 */

void far pascal UnwatchAllQueues( void )
{
    int i, status;
    char szT[128];
    WORD bsize;
    WORD wGCStatus;

    if (!fWatchingQueues)
	return;

    fWatchingQueues=FALSE;

    if (!(WNetGetCaps(WNNC_PRINTING) & WNNC_PRT_UnwatchQueue))
	return;

    for (i = 0; i < MAXPORT; i++) {

	if (!servers[i] || !servers[i]->remotename)
	    continue;

	if (servers[i]->hRemoteJobs) {
	    GlobalFree(servers[i]->hRemoteJobs);
	    servers[i]->hRemoteJobs=NULL;
	}

	// only unwatch a port once.  this make us unwatch the last port

	if (servers[i]->bDupePort)
		continue;

	status = WNetUnwatchQueue(servers[i]->portname);
	if (status != WN_SUCCESS)
          {
#ifdef DEBUG
            wsprintf(szDebugTmp,"sp.uaq: UnwatchQ returned 0x%x on %s\n\r", status, (LPSTR) servers[i]->portname);
            OutputDebugString(szDebugTmp);
#endif
            // This could be because a printer we thought was only 
            // temporarily available is really messed up. We don't
            // really want to stick a dialog in peoples faces as this
            // could happen a lot...
            // Similarly a closed connection could have come back so
            // we could be trying to unwatch something that never got
            // watched.
            bsize = sizeof(szT);
	    wGCStatus = WNetGetConnection(servers[i]->portname, szT, &bsize);
            // Ignore all watch errors on closed connections and ignore
            // BAD_VALUE errors on an OK connection - we assume this is
            // because a server that was down when we did a Watch has
            // come back now.
	    if (wGCStatus == WN_CONNECTION_CLOSED || (status == WN_BAD_VALUE && wGCStatus == WN_SUCCESS))
                break;
            else
	        NetError(hWnd,status);
          }
    }

    PostMessage(hWnd,SP_QUEUECHANGED,0,0L);
}



/*
 *  FillQueueListBox
 *
 *  This function calls WNetGetQueue to fill a listbox with queue information
 *
 *  hwnd - window handle of listbox control
 *  szQueue - sz containing queue name
 *
 *  returns - count of jobs
 */

int FAR PASCAL FillQueueListBox(HWND hwnd, LPSTR szQueue)
{
    LPQUEUESTRUCT lpQS;
    LPJOBSTRUCT lpJS;
    char sz[160];
    char szFmt[32];
    int i;
    int cch;
    int hLB;
    WORD parms[10];

#ifdef DEBUG
    OutputDebugString("sp.fgl: enter.\n\r");
#endif

    SetCursor(LoadCursor(NULL,IDC_WAIT));

    hLB = GetDlgItem(hwnd,IDD_LIST);

    SendMessage(hLB,LB_RESETCONTENT,0,0L);

    /* set one tab stop at 4 characters, one at 20 and one at 30 */
    parms[0]=4*4;
    parms[1]=4*20;  /* dialog units */
    parms[2]=4*30;
    SendMessage(hLB,LB_SETTABSTOPS,3,(LONG)(LPSTR)parms);

    i=WNetLockQueueData(szQueue,NULL,&lpQS);
    if (i != WN_SUCCESS)
	{
	NetError(hwnd,i);
	goto fqlb_exit;
	}

    if (!lpQS->pqJobcount)
	{
	LoadString(hInst,IDS_NETQUEUEEMPTY,sz,sizeof(sz));
	SendMessage(hLB,LB_ADDSTRING,0,(LONG)(LPSTR)sz);
	}

    for (i=0, lpJS=(LPJOBSTRUCT)(lpQS+1); (WORD)i<lpQS->pqJobcount ; i++, lpJS++)
	{
	cch=BuildLine((LPSTR)(DWORD)IDS_LISTLINE,sz,
	    (LPSTR)(DWORD)lpJS->pjPosition,
	    (LPSTR)lpQS+lpJS->pjUsername,
	    (LPSTR)(DWORD)divide(lpJS->pjSize+1023,1024),
	    NULL);

	cch+=BuildTime(sz+cch,GetUnixTime(lpJS->pjSubmitted));

	/* fix later: make the things below BuildLine calls */
	SendMessage(hLB,LB_ADDSTRING,0,(LONG)(LPSTR)sz);
	if (lpJS->pjComment && *((LPSTR)lpQS+lpJS->pjComment))
	    {
	    parms[0]=LOWORD(lpQS)+lpJS->pjComment;
	    parms[1]=HIWORD(lpQS);
	    LoadString(hInst,IDS_TITLEFMT,szFmt,32);
	    wvsprintf(sz,szFmt,(LPSTR)parms);
	    SendMessage(hLB,LB_ADDSTRING,0,(LONG)(LPSTR)sz);
	    }
	if (lpJS->pjParms && *((LPSTR)lpQS+lpJS->pjParms))
	    {
	    parms[0]=LOWORD(lpQS)+lpJS->pjParms;
	    parms[1]=HIWORD(lpQS);
	    LoadString(hInst,IDS_PARMFMT,szFmt,32);
	    wvsprintf(sz,szFmt,(LPSTR)parms);
	    SendMessage(hLB,LB_ADDSTRING,0,(LONG)(LPSTR)sz);
	    }
	}

    WNetUnlockQueueData(szQueue);

fqlb_exit:
    SetCursor(LoadCursor(NULL,IDC_ARROW));
    return i; /* = lpQS->pqJobcount */
}

/*
 *	Given a dialog box ID and a farproc, creates a dialog
 *	box which is owned by the main window, in the current instance...
 *	called only from current segment.
 */
WORD NEAR PASCAL DoDialog(WORD id, FARPROC lpfn)
{
    FARPROC lpfnDlg;
    int status;

    if (!(lpfnDlg=MakeProcInstance(lpfn,hInst)))
	return -1;

    dwContext = IDH_HELPFIRST + id;

    status = DialogBox(hInst,MAKEINTRESOURCE(id),hWnd,lpfnDlg);

    FreeProcInstance(lpfnDlg);
}

/*
 *	Takes an ID, then figures out which farproc to create a dialog for
 *	DoDialog.  Called by the SpoolerCommand in SPUSER.
 */
WORD FAR PASCAL DoNetDialog(WORD id)
{
    FARPROC lpfn;
    LPSTR lpPort;
    SERVER * server;

    switch (id)
	{
    case NETWORK:
	lpfn = NetOptionsDlgProc;
	break;

    case SHOW_QUEUE:
	lpfn = NetQueueDlgProc;

	if (iPort<0 || !(server=servers[iPort]) || !server->remotename)
	    lpPort = NULL;
	else
	    lpPort = server->portname;

CheckNetDlg:
	if (WNetGetCaps(WNNC_DIALOG) & WNNC_DLG_ViewQueueDialog)
	  {
	    return WNetViewQueueDialog(hWnd,lpPort);
	  }

	break;

    case SHOW_OTHER:
	lpfn = OtherQueueDlgProc;
	lpPort = NULL;
	goto CheckNetDlg;

    default:
	return -2;
	}

    DoDialog(id,lpfn);
}

/*
 *	NetOptionsDlgProc
 *
 *	Dialog procedure for network options
 */
BOOL FAR PASCAL NetOptionsDlgProc(HWND hwnd, unsigned msg, WORD wParam, LONG lParam)
{
    BOOL fWatch;

    switch (msg)
	{
    case WM_INITDIALOG:
	if (WNetGetCaps(WNNC_PRINTING) & WNNC_PRT_WatchQueue)
	    CheckDlgButton(hwnd,IDD_NETUPDATE,
		!IsWinIni(IDS_SPOOLER,IDS_NETUPDATE,(LPSTR)IDS_NO));
	else
	    EnableWindow(GetDlgItem(hwnd,IDD_NETUPDATE),FALSE);
	CheckDlgButton(hwnd,IDD_NETSPOOL,
		!IsWinIni(IDS_SPOOLER,IDS_NETSPOOL,(LPSTR)IDS_YES));
	break;

    case WM_COMMAND:
	switch (wParam)
	    {
	case IDD_HELP:
		goto DoHelp;

	case IDD_NETUPDATE:
	case IDD_NETSPOOL:
	    CheckDlgButton(hwnd,wParam,!IsDlgButtonChecked(hwnd,wParam));
	    break;

	case IDOK:
	    SetWinIni(IDS_SPOOLER,IDS_NETUPDATE,(LPSTR)(LONG)
	     ((fWatch=IsDlgButtonChecked(hwnd,IDD_NETUPDATE))?IDS_YES:IDS_NO));

	    SetWinIni(IDS_SPOOLER,IDS_NETSPOOL,(LPSTR)(LONG)
		(IsDlgButtonChecked(hwnd,IDD_NETSPOOL)?IDS_NO:IDS_YES));

	    /* change what we're looking at on network jobs...
	     */
	    if (fWatch != fWatchNetQueues)
		{
		if (fWatch)
		    WatchAllQueues();
		else
		    UnwatchAllQueues();
		fWatchNetQueues=fWatch;
		MakeScreen();
		}

	    /* cause GDI to reinitialize its data structures, more
	     * specifically, to reset no_spooler_system and no_spool_network
	     */
	    GetSpoolJob(CP_REINIT,0L);

	/* fall through */

	case IDCANCEL:
	    EndDialog(hwnd,0);
	    break;

	default:
	    return FALSE;
	    }

    default:
       	  if (msg == wHelpMessage) {
DoHelp:
		SPHelp(hwnd);

		return TRUE;
	  } else
		return FALSE;
	}

    return TRUE;

}

/*
 *  SetTheTitle
 */

void near pascal SetTheTitle(HWND hwnd, SERVER * server)
{
    char sz[160];

    BuildLine((LPSTR)(DWORD)IDS_LISTTITLE,sz,(LPSTR)server->printername,
	(LPSTR)server->remotename,NULL,NULL);

    SetWindowText(hwnd,sz);
}

/*
 *	NetQueueDlgProc
 *
 *	Dialog procedure for the network queue display
 */
BOOL FAR PASCAL NetQueueDlgProc(HWND hwnd, unsigned msg, WORD wParam, LONG lParam)
{
    SERVER *server;

    switch (msg)
	{
    case WM_INITDIALOG:
	if (iPort<0 || !(server=servers[iPort]) || !server->remotename)
	    {
didntwork:
	    PostMessage(hwnd,WM_COMMAND,IDCANCEL,0L);
	    break;
	    }
	SetTheTitle(hwnd,server);
	if (FillQueueListBox(hwnd,server->portname) < 0)
	    goto didntwork;
	break;

    case WM_COMMAND:
	switch (wParam)
	    {
	case IDD_HELP:
		goto DoHelp;

	case IDOK:
	case IDCANCEL:
	    EndDialog(hwnd,0);
	    break;

	default:
	    return FALSE;
	    }

    default:
       	  if (msg == wHelpMessage) {
DoHelp:
		SPHelp(hwnd);

		return TRUE;
	  } else
		return FALSE;
	}

    return TRUE;

}

/*
 *	OtherQueueDlgProc
 *
 *	Dialog procedure for displaying an arbitrary net queue
 */
BOOL FAR PASCAL OtherQueueDlgProc(HWND hwnd, unsigned msg, WORD wParam, LONG lParam)
{
    char sz[120];

    switch (msg)
	{
    case WM_INITDIALOG:
	break;

    case WM_COMMAND:
	switch (wParam)
	    {
	case IDD_HELP:
		goto DoHelp;

	case IDOK:
	    GetDlgItemText(hwnd,IDD_QUEUE,sz,sizeof(sz));
	    FillQueueListBox(hwnd,sz);
	    break;

	case IDCANCEL:
	    EndDialog(hwnd,0);
	    break;

	default:
	    return FALSE;
	    }

    default:
       	  if (msg == wHelpMessage) {
DoHelp:
		SPHelp(hwnd);

		return TRUE;
	  } else
		return FALSE;
	}

    return TRUE;

}

/*
 *  SetupNetworkDisplay
 *
 *  Sets up additional information for redirected printers about the
 *  state of the user's jobs on the remote queue
 */

void far pascal SetupNetworkDisplay( void )
{
    register SERVER * server;
    int i,j;
    LPQUEUESTRUCT lpQS;
    LPJOBSTRUCT lpJS;
    int status;
    char szUsername[32];
    WORD cb;
    LPRS lprs;
    LPRJ lprj;
    char szT[128];
    WORD bsize;

    SetCursor(LoadCursor(NULL,IDC_WAIT));

    szUsername[0]=0;

    for (i = 0; i<MAXPORT; i++)
	{
	server = servers[i];
	if (!server)
	    continue;

	if (server->hRemoteJobs)
	    continue;

	if (!server->remotename)
	    continue;

	if (!*szUsername)
	    {
	    cb = sizeof(szUsername);
	    status = WNetGetUser(szUsername,&cb);
	    if (status != WN_SUCCESS)
		goto networkerror;
	    }


	status = WNetLockQueueData(server->portname,szUsername,&lpQS);
	if (status != WN_SUCCESS && status != WN_MORE_DATA)
	    {
networkerror:
#ifdef DEBUG
            wsprintf(szDebugTmp,"sp.snd: Un/LockQ returned 0x%x on %s for %s\n\r", status, (LPSTR) server->portname, (LPSTR) szUsername);
            OutputDebugString(szDebugTmp);
#endif
	    server->hRemoteJobs = GlobalAlloc(GHND,128L);
	    if (server->hRemoteJobs) {
	        lprs = (LPRS)GlobalLock(server->hRemoteJobs);
                // If we get a BAD_QUEUE with a closed connection then
                // ignore it...
                bsize = sizeof(szT);
                if (status == WN_BAD_QUEUE && WNetGetConnection(server->portname, szT, &bsize) == WN_CONNECTION_CLOSED) 
                    lprs->wStatus = WNPRQ_ACTIVE;
                else 
	            lprs->wStatus = -1;
	        lprs->wJobCount = 0;
	        lprj = (LPRJ)(lprs+1);
	        GetNetError(status,(LPSTR)lprj,128-sizeof(REMOTESERVER));
	        GlobalUnlock(server->hRemoteJobs);
	    }
	    continue;
	    }

	server->hRemoteJobs = GlobalAlloc(GHND,
	    (DWORD)(sizeof(REMOTESERVER)+lpQS->pqJobcount*sizeof(REMOTEJOB)));

	if (server->hRemoteJobs)
	    {
	    lprs = (LPRS)GlobalLock(server->hRemoteJobs);
	    lprj = (LPRJ)(lprs+1);
	    lprs->wStatus = lpQS->pqStatus;

	    lpJS=(LPJOBSTRUCT)(lpQS+1);

	    for (j=0; (WORD)j<lpQS->pqJobcount; j++, lpJS++)
		{
		if (lstrcmpi(szUsername,(LPSTR)lpQS+lpJS->pjUsername))
		    continue;
		lprj->wJobid = lpJS->pjId;
		lprj->wStatus = lpJS->pjStatus;
		lprj->wPosition = lpJS->pjPosition;
		lprj->dwSubmitted = GetUnixTime(lpJS->pjSubmitted);
		lprj->dwSize = lpJS->pjSize;
		if (lpJS->pjComment && ((LPSTR)lpQS)[lpJS->pjComment])
		    {
#if 0
		    memcpy(lprj->szComment,(LPSTR)lpQS+lpJS->pjComment,32);
		    lprj->szComment[31]=0;
#else
		    int cch;

		    cch = lstrlen((LPSTR)lpQS+lpJS->pjComment);
		    if (cch > 31)
			cch = 31;
		    memcpy(lprj->szComment,(LPSTR)lpQS+lpJS->pjComment,cch);
		    lprj->szComment[cch]=0;
#endif
		    }
		else
		    LoadString(hInst,IDS_NOTITLE,lprj->szComment,32);

		lprj++;
		lprs->wJobCount++;
		}
	    GlobalUnlock(server->hRemoteJobs);
	    GlobalReAlloc(server->hRemoteJobs,
		(DWORD)((LPSTR)lprj-(LPSTR)lprs),GHND);
	    }
	status = WNetUnlockQueueData(server->portname);
	if (status != WN_SUCCESS)
	    goto networkerror;
	}
    SetCursor(LoadCursor(NULL,IDC_ARROW));
    return;
}
