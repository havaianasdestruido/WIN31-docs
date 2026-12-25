
/*
 *	Windows/Network Interface
 *	Copyright (C) Microsoft 1991
 */
/*==========================================================================
SPOOLADM.C

   Contains:
	AdminDeInit
	AdminInit
	AdminSetSelection
	AdminQuerySelection
	CacheJobs
	CacheView
	FillAdminQueues
	InitAdminEntrypoints
	InsertJobs
	MakeScreenBothModes
	NetScrollWindow
	NetThumbTo
	NetVScroll
	PaintAdminLine
	RemoveJobs
	SelectNotify
	SetNetScroll
	UncacheJobs

==========================================================================*/


#include "windows.h"
#include "winexp.h"
#include "spool.h"
#include "spooler.h"

#ifdef WINBALL
#ifndef PRINT_ADMIN
#error "You must define PRINT_ADMIN if you define WINBALL."
#endif /* PRINT_ADMIN */

BOOL fNotifyChanges = FALSE;	/* TRUE if we notify winnet on q chgs */
extern BOOL fWatchingQueues;

#endif /* WINBALL */

#ifdef PRINT_ADMIN	/* for build niceness */

#include <string.h>


BOOL fPrintExt = FALSE;
BOOL fNetMode = FALSE;
BOOL fCanMove = FALSE;

HANDLE hmodNetDriver=0;

extern short far pascal DrawBitmap (HDC hdc, HBITMAP hbm, short x, short y);
extern void far pascal PaintRect (HDC hdc, LPRECT lprc);
extern void far pascal ShowJobLine (HDC hdc, LPRECT lprc, WORD status,
	LPSTR lpTitle, DWORD dwSize, DWORD dwTime, DWORD dwSent,
	LPSTR szStatusText);
extern void far pascal SetupSelection (BOOL fExplain);
extern void far pascal InvalidateSelection (int fScroll);
extern WORD far pascal BuildLine (LPSTR lpFmt, LPSTR lpLine, LPSTR lpp1,
	LPSTR lpp2, LPSTR lpp3, LPSTR lpp4);
extern void far pascal HandleOutOfMemory (void);

/*  The following manifest is the initial size of the "screen" array
    allocated for net mode, and also the amount by which it grows
    when necessary.  This is the number of elements in the array, so
    the chunk size is 8K bytes.
*/
#define SCREEN_CHUNK_SIZE	4096

LPQS2 aqRemote = NULL;			/* array of remote queues */
LPJOBSTRUCT2 far *apjRemote = NULL;	/* ptrs to arrays of remote jobs */
int cqRemote = 0;			/* # of queues in aqRemote */
short maxscreen;			/* max size, in words, of "screen" */

extern short *screen;
extern short xPortLine, xIndent, xSize, fSize, xTime, dxNoSize, dyChar;
extern short cSpoolLines, cClientLines, iFirstLine, iLine, iPort, iJob;
extern short dyButtonZone;
extern HBITMAP hbmPause;
extern BOOL fOKToRefresh;

void far pascal CacheView (short iTopLine);
void far pascal MakeScreenBothModes (void);
void near pascal CacheJobs (short iq);
void near pascal InsertJobs (short is, short cJobs);

BOOL fRefreshing = FALSE;

BOOL fNotifySelect = TRUE;	// FALSE if partially through a refresh

/*  Pointers to all of the admin-mode entrypoints.  */

void (far pascal * WNetPrintMgrSelNotify) (BYTE, LPQS2, LPQS2,
	LPJOBSTRUCT2, LPJOBSTRUCT2, LPWORD, LPSTR, WORD);
WORD (far pascal * WNetPrintMgrPrinterEnum) (LPSTR lpszQueueName,
	LPSTR lpBuffer, LPWORD pcbBuffer, LPWORD cAvail, WORD usLevel);
WORD (far pascal * WNetPrintMgrChangeMenus) (HWND, HANDLE FAR *,
			BOOL FAR *);
WORD (far pascal * WNetPrintMgrCommand) (HWND, WORD);
void (far pascal * WNetPrintMgrExiting) (void);
BOOL (far pascal * WNetPrintMgrExtHelp) (DWORD);
void (far pascal * WNetPrintMgrMoveJob) (HWND, LPSTR, WORD, int);

#ifdef WINBALL
void (far pascal * WNetPrintMgrStatusChange) (LPSTR lpszQueueName,
	LPSTR lpszPortName, WORD wQueueStatus, WORD cJobsLeft, HANDLE hJCB,
	BOOL fDeleted);
#endif


/*
    Function to initialize the addresses of the admin-mode APIs.
    We call WNetGetCaps(0xFFFF) to get a handle to the net driver,
    and GetProcAddress on each entrypoint.  If any fail, we set
    fPrintExt to FALSE so that Print Manager won't try to call any
    of them.
*/
void far InitAdminEntrypoints (void)
{
    fPrintExt = FALSE;

    hmodNetDriver = WNetGetCaps(0xFFFF);
    if (hmodNetDriver == 0)
	return;

    if ((WNetPrintMgrChangeMenus =	GetProcAddress (hmodNetDriver,
				(LPSTR)ORD_WNPM_CHANGEMENUS)) &&
	(WNetPrintMgrExiting =		GetProcAddress (hmodNetDriver,
				(LPSTR)ORD_WNPM_EXITING)) &&
	(WNetPrintMgrCommand =		GetProcAddress (hmodNetDriver,
				(LPSTR)ORD_WNPM_COMMAND)) &&
	(WNetPrintMgrMoveJob =		GetProcAddress (hmodNetDriver,
				(LPSTR)ORD_WNPM_MOVEJOB)) &&
	(WNetPrintMgrSelNotify = 	GetProcAddress (hmodNetDriver,
				(LPSTR)ORD_WNPM_SELNOTIFY)) &&
	(WNetPrintMgrPrinterEnum =	GetProcAddress (hmodNetDriver,
				(LPSTR)ORD_WNPM_PRINTERENUM)) &&
	(WNetPrintMgrExtHelp =		GetProcAddress (hmodNetDriver,
				(LPSTR)ORD_WNPM_EXTHELP)))
	fPrintExt = TRUE;

#ifdef WINBALL
    fNotifyChanges =
	(WNetGetCaps(WNNC_PRINTMGREXT) >= 0x0314 &&
	(WNetPrintMgrStatusChange = 	GetProcAddress (hmodNetDriver,
				(LPSTR)ORD_WNPM_STATUSCHG)))
	? TRUE : FALSE;

#if 0
    if (fNotifyChanges)
	OutputDebugString ("Winball extensions found!\r\n");
    else
	OutputDebugString ("Sorry, no Winball extensions found.\r\n");
#endif
#endif
}


#ifdef WINBALL

/* 
    The following is just a wrapper around the winnet API, making
    sure that we don't try to call it if it isn't supported.  This
    makes the calling code rather cleaner.
*/

void far pascal NotifyQueueStatusChange (LPSTR lpszQueueName,
	LPSTR lpszPortName, WORD wQueueStatus, WORD cJobsLeft,
	HANDLE hJCB, BOOL fDeleted)
{
    if (fNotifyChanges) {
	WORD wStatus;

	if (wQueueStatus & SP_USERPAUSE)
	    wStatus = WNPRJ_QS_PAUSED;
	else if (wQueueStatus &
		(SP_SYSTEMPAUSE | SP_ATTENTIONPAUSE | SP_PAUSE_SAMEPORT))
	    wStatus = WNPRJ_DS_INTERV;
	else if (wQueueStatus & SP_QUEUESTALL)
	    wStatus = WNPRJ_DS_ERROR;
	else
	    wStatus = 0;
	WNetPrintMgrStatusChange (lpszQueueName, lpszPortName, wStatus,
				cJobsLeft, hJCB, fDeleted);
    }
}

void far pascal NotifyQueueError (SERVER *server, WORD wErrCode)
{
    if (fNotifyChanges) {
	WORD wStatus;

	switch (wErrCode) {
	    case IDS_COMMERROR:
	    case COMM_OPEN:
	    case COMM_SETTING:
	    case COMM_HARDWARE:
	    case COMM_INVALIDPORT:
	    case IDS_TXTIMEOUT:
		wStatus = WNPRJ_DS_ERROR;
		break;

	    case IDS_OOP:
		wStatus = WNPRJ_DS_DESTNOPAPER;
		break;

	    case IDS_DNS:
		wStatus = WNPRJ_DS_DESTOFFLINE;
		break;

	    default:
		wStatus = 0;
	}
	WNetPrintMgrStatusChange (server->printername, server->portname,
				wStatus, server->jobcnt, 0, FALSE);
    }
}

WORD NEAR PASCAL StoreString (LONG lBufStart, LPSTR *plpszDest,
				WORD cbBuf, LPSTR lpszSrc)
{
    int cbSrc = lstrlen (lpszSrc) + 1;
    WORD dchRet;

    if (cbSrc > ((LPSTR)lBufStart) + cbBuf)
	return 0;

    lstrcpy (*plpszDest, lpszSrc);

    dchRet = *plpszDest - (LPSTR)lBufStart;
    *plpszDest += cbSrc;
    return dchRet;
}

WORD XlateQStatus (WORD wPause)
{
    if (wPause & SP_USERPAUSE)
	return WNPRQ_PAUSE;
    else
	return (wPause ? WNPRQ_PROBLEM : WNPRQ_ACTIVE);
}

LONG FAR PASCAL QueryQueueData (WORD wParam, LONG lParam)
{
    WORD cbBuf = wParam;	/* get max buffer size */
    int i;
    WORD cEntries=0;
    WORD wErr=0;

    /* do we want to query queues or jobs for a queue? */

    if (!*(LPSTR)lParam) {
	LPPMQUEUE lpq = (LPPMQUEUE)lParam;
	LPSTR lpszLastEnd = (LPSTR)lParam + (MAXPORT * sizeof (PMQUEUE));
	SERVER *server;

	if (cbBuf < MAXPORT * sizeof (PMQUEUE))
	    return (LONG)ERROR_MORE_DATA << 16;

	for (i=0, cEntries=0; i<MAXPORT; i++) {
	    if (!(server = servers [i]))
		continue;

	    lpq->dchPortName = StoreString (lParam, &lpszLastEnd, cbBuf,
					    server->portname);
	    lpq->dchPrinterName = StoreString (lParam, &lpszLastEnd, cbBuf,
					    server->printername);
	    lpq->fwStatus = XlateQStatus (server->pause);
	    if (fWatchingQueues && server->remotename) {
		lpq->dchRemoteName = StoreString (lParam, &lpszLastEnd, cbBuf,
					    server->remotename);
		lpq->cJobs = 0;
	    }
	    else {
		lpq->dchRemoteName = StoreString (lParam, &lpszLastEnd,
						  cbBuf, "");
		lpq->cJobs = server->jobcnt;
	    }
	    if (!lpq->dchPortName || !lpq->dchPrinterName ||
		!lpq->dchRemoteName)
		wErr = ERROR_MORE_DATA;

	    cEntries++;
	    lpq++;
	}
    }
    else {
	LPPMJOB lpj = (LPPMJOB)lParam;
	SERVER *server;
	LPSTR lpszLastEnd;
	LPSTR lpszPortName = (LPSTR)lParam;
	LPSTR lpszPrinterName = lpszPortName + lstrlen(lpszPortName) + 1;

	for (i=0; i<MAXPORT; i++) {
	    if (!(server = servers [i]))
		continue;
	    if (!lstrcmp (server->printername, lpszPrinterName) &&
		!lstrcmp (server->portname, lpszPortName))
		break;
	}
	if (i == MAXPORT)
	    wErr = ERROR_PATH_NOT_FOUND;
	else if (fWatchingQueues && server->remotename)
	    wErr = NERR_RedirectedPath;
	else {
	    JCB FAR *lpJCB;

	    if (cbBuf < server->jobcnt * sizeof(PMJOB))
		return (LONG)ERROR_MORE_DATA << 16;

	    lpszLastEnd = (LPSTR)lParam + (server->jobcnt * sizeof(PMJOB));

	    for (i=0; i<server->jobcnt; i++, lpj++) {
		lpJCB = (FJCB)GlobalLock (server->queue [i]);
		lpj->dwTime = lpJCB->timeSpooled;
		lpj->cbJob = lpJCB->size;
		lpj->dchJobName = StoreString (lParam, &lpszLastEnd, cbBuf,
						lpJCB->jobName);
		lpj->hJCB = server->queue [i];
		GlobalUnlock (server->queue [i]);

		if (!lpj->dchJobName)
		    wErr = ERROR_MORE_DATA;
	    }

	    cEntries = i;
	}
    }

    return (((LONG)wErr) << 16) | (LONG)cEntries;
}

#endif /* WINBALL */

/* Default and maximum size for the array of QUEUESTRUCTs */
#define QUEUE_BUFFER_SIZE	16384
#define MAX_BUFFER_SIZE		65500U

void near pascal FillAdminQueues (LPQS2 *qs, HANDLE *hQueues, WORD *pBufSize)
{
    WORD rc;
    HANDLE hqNew;

    rc = WNetPrintMgrPrinterEnum (NULL, (LPSTR)(*qs), pBufSize,
				&cqRemote, 0);

    /*
	If the buffer wasn't big enough, try and reallocate it.
	On insufficient memory, we just make do with what we got.
	Other errors from both WNetPrintMgrPrinterEnum calls are
	handled below.
    */
    if (rc == WN_MORE_DATA) {
	GlobalUnlock (*hQueues);
	*pBufSize = MAX_BUFFER_SIZE;
	hqNew = GlobalReAlloc (*hQueues, *pBufSize, GMEM_MOVEABLE);
	if (hqNew != NULL) {
	    *qs = (LPQS2)GlobalLock (hqNew);
	    *hQueues = hqNew;
	    rc = WNetPrintMgrPrinterEnum (NULL, (LPSTR)(*qs), pBufSize,
					&cqRemote, 0);
	}
	else
	    *qs = (LPQS2)GlobalLock (*hQueues);
    }

    /*
	If we got the data, shrink the buffer down to what was used.
    */
    if (rc == WN_SUCCESS) {
	GlobalUnlock (*hQueues);
	hqNew = GlobalReAlloc (*hQueues, *pBufSize, GMEM_MOVEABLE);
	if (hqNew != NULL)	/* we're shrinking, so should always be so */
	    *hQueues = hqNew;
	*qs = (LPQS2)GlobalLock (*hQueues);
    }
    else if (rc != WN_MORE_DATA)
	cqRemote = 0;		/* pretend no queues */
}


/*
    Admin-mode initialization code.  This is called whenever we switch
    into admin mode.  It returns TRUE if the switch was successful.
*/

BOOL far pascal AdminInit (void)
{
    HANDLE hQueues, hJobs;
    WORD cbBuffer;

    cbBuffer = QUEUE_BUFFER_SIZE;
    hQueues = GlobalAlloc (GMEM_MOVEABLE, cbBuffer);
    if (hQueues == NULL)
	return FALSE;

    aqRemote = (LPQS2)GlobalLock (hQueues);

    /*  Note that GMEM_ZEROINIT has the nice effect of initializing
	all the pointers in apjRemote to NULL.
    */
    hJobs = GlobalAlloc (GMEM_MOVEABLE | GMEM_ZEROINIT, cbBuffer);
    if (hJobs == NULL) {
	GlobalUnlock (hQueues);
	GlobalFree (hQueues);
	return FALSE;
    }

    apjRemote = (LPJOBSTRUCT2 far *)GlobalLock (hJobs);

    FillAdminQueues (&aqRemote, &hQueues, &cbBuffer);

    if (screen) {
	HANDLE hNew;

	hNew = LocalReAlloc ((HANDLE)screen,
				sizeof(*screen) * SCREEN_CHUNK_SIZE, LPTR);
	if (hNew != NULL) {
	    screen = (short *)hNew;
	    maxscreen = SCREEN_CHUNK_SIZE;
	}
	else
	    maxscreen = SCREENSIZE;
    }
    else {
	screen = (short *)LocalAlloc (LPTR, sizeof(*screen) * SCREEN_CHUNK_SIZE);
	if (screen != NULL)
	    maxscreen = SCREEN_CHUNK_SIZE;
	else {
	    screen = (short *)LocalAlloc (LPTR, sizeof(*screen) * SCREENSIZE);
	    maxscreen = SCREENSIZE;
	    if (screen == NULL)
		return FALSE;
	}
    }

    return TRUE;
}


/*
    Admin mode de-initialization code.  This is called whenever we
    switch out of admin mode.
*/

void far pascal AdminDeInit (void)
{
    HANDLE hMem;
    int i;

    hMem = GlobalHandle (HIWORD (aqRemote));
    GlobalUnlock (hMem);
    GlobalFree (hMem);
    aqRemote = NULL;

    for (i=0; i<cqRemote; i++) {
	if (apjRemote [i] == NULL)
	    continue;
	hMem = GlobalHandle (HIWORD (apjRemote [i]));
	GlobalUnlock (hMem);
	GlobalFree (hMem);
    }

    hMem = GlobalHandle (HIWORD (apjRemote));
    GlobalUnlock (hMem);
    GlobalFree (hMem);
    apjRemote = NULL;

    if (screen != NULL) {
	HANDLE hNew;

	hNew = LocalReAlloc ((HANDLE)screen, sizeof(WORD) * SCREENSIZE, LPTR);
	if (hNew != NULL)
	    screen = (short *)hNew;
    }
}


/*
    Admin mode refresh code.  This function is called to make sure the
    admin mode data is handled correctly, for refreshes of the data as
    well as mode changes.  fNetMode should be set to the destination
    mode (TRUE if admin) before calling this function.  The presence
    of non-NULL pointers to admin data indicates the previous mode.
*/
void far pascal AdminRefresh (void)
{
    char szSelQueue [MAXPATHLEN];
    WORD wSelJobID;
    BOOL fJobSelected = TRUE;
    BOOL fWasNetMode = FALSE;
    BOOL fSameQueue = TRUE;
    LONG lSelection;
    int i, iq;
    short diTop;
    LPQS2 lpq;

    fRefreshing = TRUE;		/* prevent scrolling while we're busy */

    if (aqRemote != NULL) {
	if (fNetMode) {		/* staying net mode, save the selection */
	    fWasNetMode = TRUE;
	    if (iPort == -1) {
		iPort = 0;
		szSelQueue [0] = '\0';	/* nothing selected */
	    }
	    else
		lstrcpy (szSelQueue, QNAME(aqRemote, aqRemote [iPort]));

	    if (iJob == -1)
		fJobSelected = FALSE;
	    else
		wSelJobID = apjRemote [iPort][iJob].pj2Id;
	    diTop = iLine - iFirstLine;
	}
	AdminDeInit ();
    }

    if (fNetMode) {
	if (!AdminInit ()) {

	    /*  Failed to init, so change menus back and put up
		a message box.
	    */
	    SendMessage (hWnd, WM_COMMAND, IDM_CHANGE_MENUS, 0);
	    HandleOutOfMemory ();
	}
    }

    if (fWasNetMode) {	/* try to select the correct queue again */
	for (iq=0; iq<cqRemote; iq++)
	    if (!lstrcmp (szSelQueue, QNAME(aqRemote, aqRemote [iq])))
		break;
	if (iq == cqRemote) {
	    fSameQueue = FALSE;
	    if (iPort >= cqRemote)
		iPort = cqRemote;
	    iq = iPort;
	}
	lpq = &aqRemote [iq];
	iLine = iq * 2;	/* selection on queue line for now */
	iFirstLine = iLine;
    }

    /*
	Now we need to reset the "screen" array to describe the new
	data.  In network mode, MakeScreen() will call SetupSelection(),
	which in turn will call UpdateWindow() to paint the window
	before caching.  Since nothing is cached yet, this will fail.
	The UpdateWindow() must stay so that the window will paint
	correctly when scrolling;  thus we have to avoid it in this
	particular case by validating the window area here.  MakeScreen()
	will re-invalidate the window anyway, after the SetupSelection().

	fNotifySelect is set to FALSE around this so that we won't notify
	the net driver an extra time when the queue is selected.  This
	also prevents the queue comment from showing up temporarily in
	the status window.
    */

    if (fNetMode)
	ValidateRect (hWnd, NULL);	/* don't repaint window before caching */

    fNotifySelect = FALSE;
    MakeScreenBothModes ();	/* build new screen structure */
			/* SetupSelection will cache the selected queue */
    fNotifySelect = TRUE;

    if (fWasNetMode) {	/* now find the job and correct screen positioning */
	if (fJobSelected && fSameQueue && lpq->pq2Jobcount &&
	    apjRemote[iq] != NULL) {

	    /*  This loop tries to select the old selected job ID,
		or the first one exceeding it.  Since job IDs are
		usually monotonically increasing, this does a fair
		job of keeping the selection sane.

		If we find no sane-looking jobs this way, we'll just
		leave the selection on the last job, hence the loop
		stops one short of the usual jobcount limit.
	    */
	    for (i=0; i<lpq->pq2Jobcount-1; i++)
		if (apjRemote [iq][i].pj2Id >= wSelJobID)
		    break;

	    iLine += i + 1;	/* move selection to job line */
	}

	iFirstLine = iLine - diTop;
	if (iFirstLine < 0)
	    iFirstLine = 0;

	CacheView (iFirstLine);	/* make sure later queues are definitely
				   cached, in case the earlier CacheView
				   only cached up to the selected queue */

	InvalidateRect (hWnd, NULL, FALSE);
	SetupSelection (TRUE);
    }

    fRefreshing = FALSE;
}


/*
    Subroutine to notify WinNet of a selection change.  This function
    will give the caller the allowed actions for the selected item,
    and will fill the given string buffer with the correct explanation
    text for the selected item.
*/

WORD far pascal SelectNotify (int iPort, int iJob, char *szExplain,
				WORD cbExplain)
{
    WORD wFlags;
    LPSTR lpszStatusText;

    if (!fNotifySelect) {	/* halfway through a refresh? */
	*szExplain = '\0';	/* empty status string */
	fCanMove = FALSE;
	return 0;		/* disable all buttons */
    }

    if (iJob >= 0) {		/* a job is selected */
	LPJOBSTRUCT2 lpjbase = apjRemote [iPort];
	LPJOBSTRUCT2 lpj = lpjbase + iJob;

	WNetPrintMgrSelNotify (WNPMSEL_JOB, &aqRemote[iPort],
				aqRemote, lpj, lpjbase, (LPWORD)(&wFlags),
				szExplain, cbExplain);
    }
    else if (iPort >= 0) {	/* a queue is selected */
	LPQS2 lpq = &aqRemote [iPort];

	if (lpq->pq2Jobcount == NO_JOBS) {
	    CacheJobs (iPort);
	    InsertJobs (iLine, lpq->pq2Jobcount);
	}

	WNetPrintMgrSelNotify (WNPMSEL_QUEUE, lpq, aqRemote, NULL, NULL,
				(LPWORD)(&wFlags), szExplain, cbExplain);
    }
    else			/* nothing is selected */
	WNetPrintMgrSelNotify (WNPMSEL_NOTHING, NULL, NULL, NULL, NULL,
				&wFlags, szExplain, cbExplain);

    fCanMove = wFlags & WNPRS_CANMOVE;

    return wFlags;
}


/*
    Function to paint a single line of the screen in admin mode.
    Called by SpoolerPaint repeatedly, once for each line.  This
    is in response to a WM_PAINT message.
*/
void far pascal PaintAdminLine (int index, HDC hdc, LPRECT lpRect)
{
    char sz [MAXLINELEN];
    LPSTR lpszStatusText = "";
    short scr;
    int i, xStatus;

    /*  Invalid screen indexes are actually possible, since "screen" is
	padded out with blank lines.  So if we get one, just pretend it's
	a blank line.  */
    if (index < 0 || index >= cSpoolLines)
	scr = LINE_BLANK;
    else
	scr = screen [index];

    if (scr & LINE_PORT) {		/* paint a queue line */
	LPQS2 lpq = &aqRemote [scr & LINE_INDEX];

#ifdef DEBUG
	/*  Assert that we have jobs to paint. */
	if (lpq->pq2Jobcount == NO_JOBS)
	    MessageBox (GetFocus (), "Painting uncached queue!", "",
			MB_OK);
#endif

	PaintRect(hdc,lpRect);

	xStatus=lpRect->left+3-xIndent;

	if (lpq->pq2Status == WNPRQ_PAUSE)
	    DrawBitmap (hdc, hbmPause, xStatus, lpRect->top);
	else if (lpq->pq2Status != WNPRQ_ACTIVE)
	    TextOut (hdc, xStatus, lpRect->top, "!", 1);

	wsprintf (sz, "%s (%s)", QNAME(aqRemote,*lpq),
		QDRIVER(aqRemote,*lpq));

	ExtTextOut(hdc,lpRect->left+xPortLine-xIndent,lpRect->top,
		       0,NULL,sz,lstrlen(sz),NULL);

	if (lpq->pq2Jobcount) {
	    int cch;
	    int xActual;

	    if (lpq->pq2Jobcount == 1)
		cch = BuildLine ((LPSTR)(DWORD)IDS_A_ONEJOB, sz,
				NULL, NULL, NULL, NULL);
	    else
		cch = BuildLine ((LPSTR)(DWORD)IDS_A_NJOBS, sz,
			(LPSTR)(DWORD)lpq->pq2Jobcount, NULL, NULL, NULL);

	    cch = lstrlen (sz);

	    if (fSize)	/* job size shows, right-justify jobcount to match */
		xActual = xSize - xIndent - LOWORD(GetTextExtent(hdc,sz,cch));
	    else	/* no job size, left-justify to match date/time */
		xActual = xTime - xIndent - dxNoSize;

	    ExtTextOut (hdc, lpRect->left+xActual, lpRect->top, 0, NULL,
			sz, cch, NULL);
	}
    }
    else if (scr & LINE_JOB) {
	LPJOBSTRUCT2 lpj, lpjbase;
	WORD status;
	int iq;

	for (i=index; i>0; i--)
	    if (screen [i] & LINE_PORT)
		break;

	iq = screen [i] & LINE_INDEX;

	lpjbase = apjRemote [iq];

	lpj = &lpjbase [scr & LINE_INDEX];

	wsprintf (sz, "%s: %s %s", JOBNAME(lpjbase,*lpj),
		JOBCOMMENT(lpjbase,*lpj), JOBDOCUMENT(lpjbase,*lpj));

	status = lpj->pj2Status;

	if (status & WNPRJ_DS_ERROR)
	    lpszStatusText = JOBSTATUS(lpjbase,*lpj);

	if ((status & WNPRJ_QSTATUS) == WNPRJ_QS_PRINTING)
	    status = -1;	/* "printing, remote" for ShowJobLine */
	else if ((status & WNPRJ_QSTATUS) == WNPRJ_QS_PAUSED)
	    status = -2;	/* "paused" code for ShowJobLine */
	else if (status & WNPRJ_DS_ERROR)
	    status = -3;	/* "error" code for ShowJobLine */
	else
	    status = lpj->pj2Id;

	ShowJobLine (hdc, lpRect, status, sz, lpj->pj2Size,
			GetUnixTime(lpj->pj2Submitted), 0L,
			lpszStatusText);
    }
    else
	PaintRect (hdc, lpRect);	/* just blank the line */

}


/*
    Function to cache the jobs for a single queue.  This allocates
    memory for the jobs and sets the correct pointer in apjRemote.
    It also sets the queue's job count and status correctly.  It
    does not modify the screen array;  InsertJobs does that.
*/
void near pascal CacheJobs (short iq)
{
    HANDLE hMem, hMemNew;
    WORD rc;
    QUEUESTRUCT2 qs;
    WORD cbQS = sizeof (qs);

    hMem = GlobalAlloc (GMEM_MOVEABLE, QUEUE_BUFFER_SIZE);
    if (hMem == NULL) {			/* insufficient memory! */
	aqRemote[iq].pq2Jobcount = 0;	/* pretend no jobs */
	return;
    }

    apjRemote [iq] = (LPJOBSTRUCT2)GlobalLock (hMem);

    if (WNetPrintMgrPrinterEnum (QNAME(aqRemote,aqRemote[iq]),
				(LPSTR)&qs, &cbQS, NULL, 2) != WN_SUCCESS) {
	aqRemote [iq].pq2Status = WNPRQ_ERROR;
	aqRemote [iq].pq2Jobcount = 0;
	return;
    }
    aqRemote [iq].pq2Status = qs.pq2Status;

    cbQS = QUEUE_BUFFER_SIZE;
    rc = WNetPrintMgrPrinterEnum (QNAME(aqRemote,aqRemote[iq]),
				(LPSTR)(apjRemote [iq]),
				&cbQS, &aqRemote[iq].pq2Jobcount, 1);

    if (rc == WN_MORE_DATA) {
	GlobalUnlock (hMem);
	hMemNew = GlobalReAlloc (hMem, MAX_BUFFER_SIZE, GMEM_MOVEABLE);
	if (hMemNew != NULL) {
	    apjRemote [iq] = (LPJOBSTRUCT2)GlobalLock (hMemNew);
	    cbQS = MAX_BUFFER_SIZE;
	    rc = WNetPrintMgrPrinterEnum (QNAME(aqRemote,aqRemote[iq]),
					(LPSTR)(apjRemote [iq]),
					&cbQS, &aqRemote[iq].pq2Jobcount, 1);
	    hMem = hMemNew;
	}
	else
	    apjRemote [iq] = (LPJOBSTRUCT2)GlobalLock (hMem);
    }

    /*  If either enumeration worked, shrink down the buffer
	to what was used.  If an error other than MORE_DATA,
	set an error status in the queue and pretend no jobs.
    */
    if (rc == WN_SUCCESS) {
	GlobalUnlock (hMem);
	hMemNew = GlobalReAlloc (hMem, cbQS, GMEM_MOVEABLE);
	if (hMemNew != NULL)	// we're shrinking, so should always be so
	    hMem = hMemNew;
	apjRemote [iq] = (LPJOBSTRUCT2)GlobalLock (hMem);
    }
    else if (rc != WN_MORE_DATA) {
	aqRemote [iq].pq2Status = WNPRQ_ERROR;
	aqRemote [iq].pq2Jobcount = 0;
    }
}


/*
    Routine to discard job information for a queue.  It frees the job
    memory and sets the queue's job count to the special NO_JOBS value.
    RemoveJobs is the function that modifies the "screen" array.

    CODEWORK: Instead of freeing the memory, we could make it discardable.
    Could be a moderate win when we have lots and lots of memory available.
*/
void near pascal UncacheJobs (short iq)
{
    HANDLE hMem;

    if (apjRemote [iq] != NULL) {
	hMem = GlobalHandle (HIWORD (apjRemote [iq]));
	GlobalUnlock (hMem);
	GlobalFree (hMem);
	apjRemote [iq] = NULL;
    }
    aqRemote [iq].pq2Jobcount = NO_JOBS;
}


/*
    Function to insert job description lines into "screen" for a newly
    cached queue.  This function handles growing the array if necessary.
*/
void near pascal InsertJobs (short is, short cJobs)
{
    short *ipt = screen + is;
    short i;
    short *newscreen;

    if (cSpoolLines + cJobs > maxscreen) {
	newscreen = (short *)LocalReAlloc ((HANDLE)screen,
					maxscreen + SCREEN_CHUNK_SIZE, LPTR);
	if (newscreen == NULL)
	    return;

	maxscreen += SCREEN_CHUNK_SIZE;
	screen = newscreen;
	ipt = newscreen + is;
    }

    /*  make a hole in the array  */
    _fmemmove (ipt + cJobs, ipt, sizeof (*ipt) * (cSpoolLines - is));
    ipt++;	/* point at blank line */
    for (i=0; i < cJobs; i++, ipt++)
	*ipt = i | LINE_JOB;	/* fill with JOB lines, 0-based indexes */
    cSpoolLines += cJobs;

    if (iLine > is)
	iLine += cJobs;
}


/*
    Function to remove job description lines from the "screen" array
    after uncaching the jobs for a queue.
*/
void near pascal RemoveJobs (short is, short cJobs)
{
    short *ipt;

    is++;
    ipt = screen + is;

    if (*ipt == LINE_BLANK)
	return;

    _fmemmove (ipt, ipt + cJobs, sizeof (*ipt) * (cSpoolLines - is - cJobs));
    cSpoolLines -= cJobs;

    if (iLine > is)
	iLine -= cJobs;
}


/*
    Function to cache jobs around a particular queue.  iTopLine is the
    desired SCREEN index to put at the top of the window.  At least a
    pageful of jobs before that line, and up to the first queue past the
    end of the window, will be cached.  All other cached job information
    will be discarded.
*/
void far pascal CacheView (short iTopLine)
{
    short i, j, iq, iqFirst, iscrFirst;

    /*	We need to cache a pageful of stuff before the desired
	position, so that page-up with the scroll bar will work.
	So, start with the desired position and walk backwards,
	caching queues.
    */
    for (i=iTopLine; i >= 0; i--) {
	if (!(screen [i] & LINE_PORT))
	    continue;		/* skip until a port line */
	iq = screen [i] & LINE_INDEX;

	if (aqRemote [iq].pq2Jobcount == NO_JOBS) {
	    CacheJobs (iq);
	    InsertJobs (i, aqRemote [iq].pq2Jobcount);
	    if (i<iTopLine)
		iTopLine += aqRemote [iq].pq2Jobcount;
	}
	
	if (i + cClientLines < iTopLine)
	    break;
    }

    if (i<0)
	i=0;
    iscrFirst = i;
    iqFirst = screen [i] & LINE_INDEX;

    /*  Now iqFirst is the queue index of the first queue to cache,
	and iscrFirst is its screen index.  Uncache everything before
	that, keeping the screen index and the desired position correct.
    */
    for (j=0; j<iscrFirst; j++) {
	if (screen [j] & LINE_PORT) {
	    iq = screen [j] & LINE_INDEX;
	    if (aqRemote [iq].pq2Jobcount != NO_JOBS) {
		i -= aqRemote [iq].pq2Jobcount;
		iscrFirst -= aqRemote [iq].pq2Jobcount;
		iTopLine -= aqRemote [iq].pq2Jobcount;
		RemoveJobs (j, aqRemote [iq].pq2Jobcount);
		UncacheJobs (iq);
	    }
	}
    }

    /*  Now cache jobs until we run out of queues or fill up the
	client area.
    */
    iFirstLine = iTopLine;	/* global variable, for later reference */

    for (i=iFirstLine; i<iFirstLine+cClientLines+1 && i<cSpoolLines; i++) {
	if (!(screen [i] & LINE_PORT))
	    continue;
	iq = screen [i] & LINE_INDEX;
	if (aqRemote [iq].pq2Jobcount != NO_JOBS)
	    continue;
	CacheJobs (iq);
	InsertJobs (i, aqRemote [iq].pq2Jobcount);
    }

    /*  If we reached the end of the queue list, we should fill out
	the screen with blank lines.  Otherwise, we need to see if
	the very next line is a port, and cache that if so.
    */
    if (i == cSpoolLines) {		/* end of queue list */
	for (; i<iFirstLine+cClientLines+1; i++)
	    screen [i] = LINE_BLANK;
    }
    else if (screen [i] & LINE_PORT) {
	iq = screen [i] & LINE_INDEX;
	if (aqRemote [iq].pq2Jobcount == NO_JOBS) {
	    CacheJobs (iq);
	    InsertJobs (i, aqRemote [iq].pq2Jobcount);
	}
    }

    /*  Uncache all the rest of the queues. */

    for (++i; i<cSpoolLines; i++) {
	if (!(screen [i] & LINE_PORT))
	    continue;
	iq = screen [i] & LINE_INDEX;
	if (aqRemote [iq].pq2Jobcount == NO_JOBS)
	    continue;

	RemoveJobs (i, aqRemote [iq].pq2Jobcount);
	UncacheJobs (iq);
    }
}


/*
    Function to scroll the client area in admin mode.
*/
void near pascal NetScrollWindow (HWND hWnd, int iOldTop, int iNewTop)
{
    RECT rect;

    UpdateWindow(hWnd);
    GetClientRect(hWnd,&rect);
    rect.top+=dyButtonZone;
    ScrollWindow(hWnd,0,(iOldTop-iNewTop)*dyChar,&rect,&rect);
}


/*
    Function to set up the vertical scroll bar's position and range
    in admin mode.  Note that in this mode the scroll bar increments
    correspond to queues, not to lines in the display.  This is because
    the number of "lines" in the display is constantly changing as the
    user scrolls about, due to caching and uncaching.
*/
void far pascal SetNetScroll (HWND hWnd)
{
    int i, pos;

    /*
	Set the scroll bar position to the first queue index at or
	below the top of the screen.  This way if the first queue
	has lots of jobs and our window is in the middle of those
	jobs, we'll leave a pgup area above the thumb.  Similar
	comments for at the end;  although it's impossible to set
	the thumb position to cqRemote (because there isn't a queue
	with that index) we allow it in the range to provide page-
	down functionality always.
    */

    if (iFirstLine == 0)
	pos = 0;
    else if (iFirstLine == cSpoolLines - 1)
	pos = cqRemote + 1;
    else {
	for (i=iFirstLine; !(screen [i] & LINE_PORT) && i < cSpoolLines; i++)
	    ;
	if (i < cSpoolLines)
	    pos = (screen [i] & LINE_INDEX);
	else
	    pos = cqRemote;
    }

    SetScrollRange (hWnd, SB_VERT, 0, cqRemote+1, FALSE);
    SetScrollPos (hWnd, SB_VERT, pos, TRUE);
}


/*
    Function to jump to a particular position in the data stream.
    fTop indicates whether the specified index should be placed at
    the top of the screen or the bottom.
*/
void far pascal NetThumbTo (HWND hWnd, short index, BOOL fTop)
{
    int iOldTop=iFirstLine;

    if (!fTop) {
	index -= cClientLines-1;
	if (index < 0)
	    index = 0;
    }
    CacheView (index);
    SetNetScroll (hWnd);
    NetScrollWindow (hWnd, iOldTop, index);
}


/*
    Handler for vertical scroll bar messages in admin mode.  The extra
    parameter on the end specifies whether a particular queue should be
    forced to the top of the display and selected;  this is for the
    benefit of the PM_SELQUEUE message.
*/
BOOL far pascal NetVScroll (HWND hWnd, WORD wParam, LONG lParam,
				BOOL fForceToTop)
{
    int delta=0;
    int iq;
    int i;
    int iOldTop = iFirstLine;
    RECT rect;

    if (fRefreshing)
	return FALSE;

    switch (wParam) {
    case SB_LINEUP:
	delta = -1;
	break;

    case SB_LINEDOWN:
	delta = 1;
	break;

    case SB_PAGEUP:
	delta = -cClientLines;
	break;

    case SB_PAGEDOWN:
	delta = cClientLines;
	break;

    case SB_TOP:
	iq = 0;
	break;

    case SB_BOTTOM:
	iq = cqRemote - 1;
	break;

    case SB_THUMBPOSITION:
	iq = LOWORD (lParam);
	break;

    default:
	return FALSE;
    }

    if (delta == 0) {		/* put particular queue at top */
	if (iq == GetScrollPos (hWnd, SB_VERT))
	    return FALSE;	/* thumb didn't move, don't do anything */

	if (iq >= cqRemote)
	    iq = cqRemote-1;	/* at end of SB means last queue */

	for (i=0; i<cSpoolLines; i++) {
	    if ((screen [i] & LINE_PORT) &&
		((screen [i] & LINE_INDEX) == iq))
		break;
	}
	if (i == cSpoolLines)
	    return FALSE;	/* blow out if the queue wasn't found,
				   which should never happen... */

	CacheView (i);
	GetClientRect (hWnd, &rect);
	rect.top += dyButtonZone;
	InvalidateRect (hWnd, &rect, FALSE);
	SetNetScroll (hWnd);
    }
    else {		/* scroll by a delta */
	if (delta + iFirstLine < 0)
	    delta = -iFirstLine;
	else if (iFirstLine == cSpoolLines-1 && delta > 0)
	    delta = 0;

	CacheView (iFirstLine + delta);

	/*  If a page-up uncached the job/queue that was selected, force
	    the selection to the bottom of the screen.
	*/
	if (iPort >= 0 && aqRemote [iPort].pq2Jobcount == NO_JOBS)
	    iLine = iFirstLine + cClientLines - 1;

	NetScrollWindow (hWnd, iOldTop, iOldTop+delta);
	SetNetScroll (hWnd);
    }

    InvalidateSelection (FALSE);

    if (fForceToTop || iLine < iFirstLine)
	iLine = iFirstLine;
    else if (iLine > iFirstLine + cClientLines - 1)
	iLine = iFirstLine + cClientLines - 1;

    SetupSelection (FALSE);

    if (iLine < iFirstLine) {
	iLine++;
	while (iLine < cSpoolLines - 1 && screen [iLine] == LINE_BLANK)
	    iLine++;
    }
    InvalidateSelection (TRUE);

    return TRUE;
}


BOOL far pascal AdminSetSelection (LPSTR lpszQueueName)
{
    int i;

    for (i=0; i<cqRemote; i++)
	if (!lstrcmp (lpszQueueName, QNAME(aqRemote,aqRemote[i])))
	    break;

    if (i < cqRemote) {
	NetVScroll (hWnd,SB_THUMBPOSITION,(LONG)i,TRUE);
	return TRUE;
    }
    else
	return FALSE;
}


LONG far pascal AdminQuerySelection (LPWNPMSEL lpSel)
{
    WORD rc;

    if (iPort != -1) {
	if (iJob != -1) {
	    lpSel->wJobID = apjRemote [iPort][iJob].pj2Id;
	    rc = WNPMSEL_JOB;
	}
	else
	    rc = WNPMSEL_QUEUE;

	lstrcpy (lpSel->szQueueName, QNAME(aqRemote,aqRemote[iPort]));
    }
    else
	rc = WNPMSEL_NOTHING;

    return (LONG)rc;
}


/*
    The following function is a wrapper for MakeScreen (spoolusr.c),
    the function which re-initializes the "screen" array and refreshes
    the display.  Many calls to MakeScreen from various parts of the
    Print Manager should not occur in admin mode, since they would
    cause spurious refreshing of the display.  So, in admin mode,
    MakeScreen checks the flag fOKToRefresh, and if it isn't TRUE,
    just returns.  This prevents things like spooler state changes
    from screwing with the admin-mode display.  MakeScreenBothModes
    is the version which should be called anyplace the screen needs
    refreshing regardless of the admin-mode state (for example, when
    the user toggles the "Show job size" menu item).  It simply sets
    the fOKToRefresh flag, calls MakeScreen, and resets the flag.
*/

void far pascal MakeScreenBothModes (void)
{
    fOKToRefresh = TRUE;
    MakeScreen ();
    fOKToRefresh = FALSE;
}


#endif /* PRINT_ADMIN */

