#include <windows.h>
#include <spool.h>
#include <shellapi.h>
#include "spooler.h"
#ifdef JUMBO
#include "spqp.h"
#endif

#ifdef WINBALL

extern BOOL fNotifyChanges;

#endif

#ifdef PRINT_ADMIN

extern BOOL fPrintExt;
extern HANDLE hAdminAccTable;
extern BOOL fNetMode;

extern void far InitAdminEntrypoints (void);
extern void far AdminRefresh (void);

#endif

HANDLE hcurNormal,hcurPoint;
char chAbort, chPause, chResume;

int FAR PASCAL MessageFilter(int nCode, WORD wParam, LPMSG lpMsg);

void  NEAR PASCAL SpoolerCreate(HWND hWnd);
short NEAR PASCAL SpoolerInit(HANDLE hInstance, PSTR name);
BOOL  NEAR PASCAL checkWinIni(void);
// void  NEAR PASCAL SetupPortTable(void);
void  NEAR PASCAL CheckRedirectedPrinters(void);
int   FAR PASCAL checkconnection(short msgflag);
void  NEAR PASCAL ReDoPortTable(void);
// Pen Stuff.
static VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL) = NULL;


/*
 *	IsString()
 *
 * 	compares a string to a resource
 */
BOOL PASCAL IsString(WORD id, LPSTR lpsz)
{
    char szT[80];

    LoadString(hInst,id,szT,sizeof(szT));
    return !lstrcmpi(lpsz,szT);
}



FAR PASCAL MainInit(HANDLE hInstance, short cmdShow)
{
	HWND  hWnd;
	char SpoolerClass[NAME_LEN];
	char SpoolerName[NAME_LEN];
	LONG style;
	char szBuf[80];
	PSTR p;
	char szSection[20], szVariable[20];
	int points[4], i;
        char szSmall[2];

	SetErrorMode(1);	// turn off kernel int24 error boxes

	LoadString(hInstance,IDS_RESOOM,OutOfMemString,sizeof(OutOfMemString));

#ifdef PRINT_ADMIN
	if (WNetGetCaps(WNNC_PRINTMGREXT))
	    InitAdminEntrypoints();
#endif

	/* check win.ini for spooler = no line */
	if (checkWinIni() == TRUE)
		return NULL;

	for(i=0; i < MAXPORT; i++)
	    servers[i] = NULL;

	LoadString(hInstance, IDS_CLASS, SpoolerClass, NAME_LEN);
	LoadString(hInstance, IDS_NAME, SpoolerName, NAME_LEN);
              
        // Load accelerators.
        hAccel = LoadAccelerators(hInstance, MAKEINTRESOURCE(SPACCELS));
        if (!hAccel)
            return(FALSE);


        // Hard coded accelerators for buttons.
	LoadString(hInstance, IDS_PAUSEACCELCHAR, szSmall, 2);
        chPause = szSmall[0];
	LoadString(hInstance, IDS_RESUMEACCELCHAR, szSmall, 2);
        chResume = szSmall[0];
	LoadString(hInstance, IDS_ABORTACCELCHAR, szSmall, 2);
        chAbort = szSmall[0];

	SpoolerInit(hInstance, SpoolerClass);

	if (checkconnection(TRUE) == EOF)
		return NULL;

	LoadString(hInstance, IDS_SPOOLER, szSection, sizeof(szSection));
	LoadString(hInstance, IDS_WINDOW, szVariable, sizeof(szVariable));
	GetProfileString(szSection, szVariable, "", szBuf, sizeof(szBuf));
	points[0] = points[2] = CW_USEDEFAULT;
	points[1] = points[3] = 0;

	p = szBuf;

	for (i = 0; *p && i < 4; i++) {
		points[i] = atoi(p);

		while (*p && *p != ' ')
			p++;

		while (*p && *p == ' ')
			p++;
	}

	style = WS_TILEDWINDOW|WS_CLIPCHILDREN|WS_VSCROLL|WS_HSCROLL;

	/* prevent non-minimized size message if exec'd iconic.  Prevents
	 * unnecessary jumping up and down on the user interface.
	 */
	if ((cmdShow == SW_SHOWMINNOACTIVE) || (cmdShow == SW_SHOWMINIMIZED))
	    style |= WS_MINIMIZE;

	hWnd = CreateWindow(SpoolerClass, SpoolerName, style,
                      points[0], points[1],
                      points[2], points[3],
		      NULL, NULL, hInstance, NULL);

	if (!hWnd)
	    {
	    HandleOutOfMemory();
	    return NULL;
	    }

	SpoolerCreate(hWnd);

	DragAcceptFiles(hWnd, TRUE);

        // Register pen awarenes.
        if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),
            "RegisterPenApp"))
            (*lpfnRegisterPenApp)((WORD)1, TRUE); // be Pen-Enhanced

	SetScrollRange(hWnd,SB_HORZ,0,0,FALSE);
	SetScrollPos(hWnd,SB_HORZ,0,FALSE);
	SetScrollRange(hWnd,SB_VERT,0,0,FALSE);
	SetScrollPos(hWnd,SB_HORZ,0,FALSE);

	ShowWindow(hWnd, cmdShow);
	UpdateWindow(hWnd);

	wHelpMessage = RegisterWindowMessage("ShellHelp");

        lpfnNextHook = SetWindowsHook(WH_MSGFILTER, MakeProcInstance((FARPROC)MessageFilter,hInst));
	TimerProc = MakeProcInstance((FARPROC)SpoolerWndProc, hInst);

#ifdef PRINT_ADMIN
	if (fPrintExt) {	// hWnd valid at this point no need to check.
	    WNetPrintMgrChangeMenus (hWnd, &hAdminAccTable, &fNetMode);
	    AdminRefresh ();
	}
#endif
	return hWnd;
}

/* Procedure called when the application is loaded */
short NEAR PASCAL SpoolerInit(HANDLE hInstance, PSTR name)
{
    WNDCLASS	 SpoolerClass;

    /* get necessary resources */
    hcurNormal = SpoolerClass.hCursor = LoadCursor( NULL, IDC_ARROW);
    SpoolerClass.hIcon	 = LoadIcon(hInstance, MAKEINTRESOURCE(1));
    SpoolerClass.lpszMenuName  = MAKEINTRESOURCE(1);
    SpoolerClass.hInstance     = hInstance;
    SpoolerClass.lpszClassName = name;
    SpoolerClass.hbrBackground = NULL;
    SpoolerClass.lpfnWndProc   = SpoolerWndProc;
#ifdef PRINT_ADMIN
    SpoolerClass.style	       = CS_DBLCLKS;	// Pass on double clicks
#else
    SpoolerClass.style	       = 0L;
#endif
    SpoolerClass.cbWndExtra    =
    SpoolerClass.cbClsExtra    = 0;

    /* register this new class with WINDOWS */
    if (!RegisterClass(&SpoolerClass ))
	return FALSE;	/* Initialization failed */

    hcurPoint = LoadCursor(NULL, IDC_UPARROW);

    return TRUE;    /* Initialization succeeded */
}


void NEAR PASCAL SpoolerCreate(HWND hWnd)
{
    if (GetSpoolJob(SP_REGISTER, (long) hWnd))
	fCloseSpooler = TRUE;
    else
	fCloseSpooler = FALSE;
}


BOOL NEAR PASCAL checkWinIni()
{
    if (IsWinIni(IDS_SECTION,IDS_SPOOLER,(LPSTR)IDS_NO))
	{
	SpoolerError(IDS_NAME, IDS_NOSPOOLER, MB_OK, (LPSTR) 0);
	return TRUE;
	}

    GetWinIniSettings();
    GetDateTimeFormat(&tf);

    return FALSE;
}

/*
 *	These message boxes need to be sysmodal since if GDI started us up
 *	we don't want to yield (allow LoadModule to return) since that could
 *	result in GDI posting an add job message to us when we're not done
 *	initializing.
 *
 *	this is also called from WinIniChange() with msgflag == FALSE
 *	and SpoolerCommand()[UPDATE] with msgflag == FALSE
 */
int FAR PASCAL checkconnection(short msgflag)
{
	/* only show the msg when msgflag == true */

	if (msgflag && GetSpoolJob(SP_LISTEDPORTCNT, 0L) > MAXPORT)
	    SpoolerError(IDS_NAME, IDS_TOOMANYPORTS, MB_SYSTEMMODAL | MB_ICONEXCLAMATION | MB_OK, (LPSTR)0);

	maxport = (int)GetSpoolJob(SP_CONNECTEDPORTCNT, 0L);
        
	UnwatchAllQueues();
        ReDoPortTable();
	CheckRedirectedPrinters();
	if (fWatchNetQueues && fDisplay)
	    WatchAllQueues();
        
	return TRUE;
}

// REVIEW Redundant - replaced by ReDoPortTable which swaps things about
// better.
#if 0
// init the servers[] array

void NEAR PASCAL SetupPortTable(void)
{
    char buf[BUFFERLENGTH];
    char * pPrinterName, * pPort;
    short i;
    register SERVER *server;

    // this basically copies the [devices] section info into this buffer
    *(short *)buf = sizeof(buf);
    GetSpoolJob(SP_PRINTERNAME, (long)(LPSTR)buf);

    pPrinterName = buf;
    for (i = 0; i < MAXPORT; i++) {

	pPort = pPrinterName;
	while (*pPrinterName++)
	    ;

	if (*pPrinterName && !IsString(IDS_FILEPORT,pPort)) {
	    /* has printer connection */
	    if (!servers[i]) {
		if (!(servers[i] = (SERVER *)LocalAlloc(LPTR, sizeof(SERVER)))) {
		    HandleOutOfMemory();
		    continue;
		}

		server = servers[i];
		server->buffer    = NULL;
		server->portfn    = (SPPORT *)SP_RETRY;
		server->valid     = SRV_VALID;
		server->type      = EOF;
		server->bDupePort = NULL;
	    }

	    lstrcpy(servers[i]->printername, pPrinterName);
	    lstrcpy(servers[i]->portname, pPort);
	} else {
	    if (servers[i]) {
		if (servers[i]->jobcnt)
		    servers[i]->valid = FALSE;
		else
		    FreePort(i);
	    }
	}

	while (*pPrinterName++)
	    ;
    }

}
#endif

// Delete all the jobs queued on a particular port.
// Bit harsh.
void near pascal DeleteAllServerJobs(SERVER *server)
{
    short job_num;

    for (job_num = 0; job_num < server->jobcnt; job_num++)
        {
        DeleteSpoolJob(server, server->queue[job_num]);
        }
}



// Re-read the ports stuff, transferring the queues over.
// It reads the ports stuff into a local array of servers.
// Goes through the global servers array transferring the data over.
// Copies the local server stuff over the old server stuff.
void NEAR PASCAL ReDoPortTable(void)
{
    char buf[BUFFERLENGTH];
    char * pPrinterName, * pPort;
    short i, j;
    register SERVER *server;
    SERVER *myserver;
    SERVER *myservers[MAXPORT];
    BOOL   bStuffDeleted=FALSE;

    // Init the array
    for (i = 0; i < MAXPORT; i++) 
        myservers[i] = NULL;

    // this basically copies the [devices] section info into this buffer
    *(short *)buf = sizeof(buf);
    GetSpoolJob(SP_PRINTERNAME, (long)(LPSTR)buf);

    pPrinterName = buf;
    for (i = 0; i < MAXPORT; i++) {

	pPort = pPrinterName;
	while (*pPrinterName++)
	    ;

	if (*pPrinterName && !IsString(IDS_FILEPORT,pPort)) {
            if (!(myservers[i] = (SERVER *)LocalAlloc(LPTR, sizeof(SERVER)))) {
                HandleOutOfMemory();
		continue;
            }

            server = myservers[i];
	    server->buffer    = NULL;
	    server->portfn    = (SPPORT *)SP_RETRY;
	    server->valid     = SRV_VALID;
	    server->type      = EOF;
	    server->bDupePort = NULL;
#ifdef JUMBOBLOCKS
	    server->nBlockFlag = BLOCK_TEST;
#endif
#ifdef JUMBO
	    server->bQPActive = FALSE;
	    lstrcpy(server->printername, pPrinterName);
	    lstrcpy(server->portname, pPort);
#else
	    lstrcpy(myservers[i]->printername, pPrinterName);
	    lstrcpy(myservers[i]->portname, pPort);
#endif
	}

	while (*pPrinterName++)
	    ;
    }

    // Transfer queues from the global server structure to the local
    // one (merge).

    // For (each local server):
    //     For (each global server):
    //         If (the ports are not the same)
    //             continue;
    //
    //         if (the printers are the same)
    //             move the global data onto the local data
    //         else
    //             [no warning, the printers gone away tough...]
    //     
   
    for (i=0; i<MAXPORT; i++) {   // myservers
        for (j=0; j<MAXPORT; j++) {    // servers
            myserver = myservers[i];
            server = servers[j];
            if (myserver && server) {
                if (lstrcmp(myserver->portname, server->portname) == 0) {
                    // We have a match on the ports
                    if (lstrcmp(myserver->printername, server->printername) == 0) {
                        // Match on the printer name too - move the data.
                        LocalFree((HANDLE)myservers[i]);
                        LocalShrink(0,0);
                        myservers[i] = servers[j];
                        // Stomp on the src data.
                        servers[j] = NULL;
                    } 
                    else {
                        // The ports changed - bugger
                        // Don't move it over, it will be freed later.
                    }
                } 
            }
        }
    }


    // Now all the old queues have been transferred to the local server 
    // structure.
    // Go through and copy the local server info over to the global server
    // structure.

    // For (i = 0 to MAXPORTS)
    //     Free all data allocated to global server structure [i]
    //     Make the global server array entry point to the local one.  
    for (i=0; i<MAXPORT; i++) {
        if (server = servers[i]) {
            // Free the port.
#ifdef DEBUG
OutputDebugString("sp.rpt: Port had to be freed.\n\r");
#endif

            if (server->jobcnt > 0)
                bStuffDeleted = TRUE;
            DeleteAllServerJobs(server);
#ifndef JUMBO
	    ResetPort(server->portfn);
	    ClosePort(server->portfn);
#endif
            FreePort(i);
        }
#ifdef JUMBO
	if ((myserver = myservers[i]) && !myserver->bQPActive) {
	    // This may potentially be a new printer/port combination,
	    // so test to see if there is a queue processor we can load
	    // for it.
	    myserver->bQPActive = bQPTestLoad(&myserver->qpdata, i,
		myserver->printername, myserver->portname);
	}
#endif
        // Move the thing over.
        servers[i] = myservers[i];
    }        

    // Did we stomp on some printer files ? If so tell the user not to 
    // do it again.
    // NB This has to be SYSMODAL because printman can be in the middle of a 
    // WinIniChange when we get to this point and yielding would be bad.
    if (bStuffDeleted)
        SpoolerError(IDS_NAME, IDS_WHOLEQUEUEDELETED, MB_OK|MB_SYSTEMMODAL, (LPSTR) 0L);
        
}

// init all servers that are redirected net connections

void NEAR PASCAL CheckRedirectedPrinters( void )
{
    register int i;
    WORD bsize;
    SERVER * server;
    char szT[128];
    WORD wStatus;
#ifdef DEBUG
    char szTmp[256];
#endif


    for (i = 0; i < MAXPORT; i++)
      {
	if (!(server=servers[i]))
	    continue;

	if (server->remotename)
	  {
	    LocalFree((HANDLE)server->remotename);
	    server->remotename = NULL;
	  }

        szT[0] = '\0';
	bsize = sizeof(szT);
	wStatus = WNetGetConnection(server->portname, szT, &bsize);

        // We treat a closed connection as an open one and just keep our 
        // fingers crossed when it comes time to print something.
	if (wStatus == WN_SUCCESS || wStatus == WN_CONNECTION_CLOSED)
	  {
	    server->remotename = (PSTR)LocalAlloc(LPTR, bsize+1);
	    if (server->remotename) 
              {
		    lstrcpy(server->remotename,szT);
		    fNetwork = TRUE;
	      }
	  }
#ifdef DEBUG
        if (wStatus == WN_NOT_CONNECTED)
          {
            wsprintf(szTmp,"sp.crp: Port %s not connected.\n\r", (LPSTR)server->portname);
            OutputDebugString(szTmp);
          }
        else if (wStatus == WN_CONNECTION_CLOSED)
          {
            wsprintf(szTmp,"sp.crp: Port %s connection closed.\n\r", (LPSTR)server->portname);
            OutputDebugString(szTmp);
          }
        else if (wStatus == WN_SUCCESS)
          {
            wsprintf(szTmp,"sp.crp: Port %s fine.\n\r", (LPSTR)server->portname);
            OutputDebugString(szTmp);
          }
        else 
          {
            wsprintf(szTmp,"sp.crp: Port %s has error %x (hex)\n\r", (LPSTR)server->portname, wStatus);
            OutputDebugString(szTmp);
          }
#endif
      }
}



void FAR PASCAL FreePort(register short i)
{
    register SERVER * server;

    server = servers[i];
    if (!server)
	return;

#ifdef JUMBOBLOCKS
    if (server->block.hBlockBuf)
	GlobalFree(server->block.hBlockBuf);
#endif
#ifdef JUMBO
    if (server->bQPActive) {
	server->qpdata.bQPAbort = TRUE;
	bQPTerminate(&server->qpdata);
    }
#endif
    if (server->buffer)
	LocalFree((HANDLE)server->buffer-DPCHDLG);
    if (server->remotename)
	LocalFree((HANDLE)server->remotename);
    if (server->hRemoteJobs)
	GlobalFree(server->hRemoteJobs);
    LocalFree((HANDLE)servers[i]);
    LocalShrink(0,0);

    servers[i] = 0;
}

/*
 *	GetDateTimeFormat
 *
 *	reads the WIN.INI settings into a TIMEFORMAT structure for
 *	displaying times.  The defaults are US settings.
 *
 *	The defaults string is in the format,
 *
 *	intl@idate@0@iTime@0...
 *
 */
void FAR PASCAL GetDateTimeFormat(TIMEFORMAT FAR * lptf)
{
    char szDef[100];
    LPSTR lpch,lpchD;

	/* read the defaults and variable names */
    LoadString(hInst,IDS_TIMEFORMAT,szDef,100);
    for (lpch=szDef; *lpch; lpch++)
	if (*lpch=='@')
	    *lpch=0;

	/* point to date format variable and default */
    for (lpch=szDef; *lpch++;);
    for (lpchD=lpch; *lpchD++;);
    lptf->iDate=GetProfileInt(szDef,lpch,*lpchD-'0');

	/* point to time format variable and default */
    for (lpch=lpchD; *lpch++;);
    for (lpchD=lpch; *lpchD++;);
    lptf->iTime=GetProfileInt(szDef,lpch,*lpchD-'0');

	/* point to morning suffix variable and default */
    for (lpch=lpchD; *lpch++;);
    for (lpchD=lpch; *lpchD++;);
    GetProfileString(szDef,lpch,lpchD,lptf->s1159,sizeof(lptf->s1159));

	/* point to afternoon suffix variable and default */
    for (lpch=lpchD; *lpch++;);
    for (lpchD=lpch; *lpchD++;);
    GetProfileString(szDef,lpch,lpchD,lptf->s2359,sizeof(lptf->s2359));

	/* point to data seperator variable and default */
    for (lpch=lpchD; *lpch++;);
    for (lpchD=lpch; *lpchD++;);
    GetProfileString(szDef,lpch,lpchD,lptf->sDate,sizeof(lptf->sDate));

	/* point to time seperator variable and default */
    for (lpch=lpchD; *lpch++;);
    for (lpchD=lpch; *lpchD++;);
    GetProfileString(szDef,lpch,lpchD,lptf->sTime,sizeof(lptf->sTime));
}


void FAR PASCAL GetWinIniSettings()
{
	/* find the priority */
	/* 0 == high, 1 == med, 2 == low */
   for (wPrio=0; wPrio<=IDS_PLOW-IDS_PHIGH; wPrio++)
	if (IsWinIni(IDS_SPOOLER,IDS_PRIO,(LPSTR)(LONG)(wPrio+IDS_PHIGH)))
	    break;

   if (wPrio > IDS_PLOW-IDS_PHIGH)
	wPrio = IDS_PMEDIUM-IDS_PHIGH;	/* if priority not found, use medium */

   SetCBTrans();		/* sets the amount of data to transmit */

	/* find the alert mode */
   if (IsWinIni(IDS_SPOOLER,IDS_ALERT,(LPSTR)IDS_ALERTALWAYS))
	iAlertMode=ALERT_ALWAYS;
   else if (IsWinIni(IDS_SPOOLER,IDS_ALERT,(LPSTR)IDS_ALERTIGNORE))
	iAlertMode=ALERT_IGNORE;
   else
	iAlertMode=ALERT_FLASH;

   /* default to YES */
   fSize = !IsWinIni(IDS_SPOOLER,IDS_DISPSIZE,(LPSTR)IDS_NO);
   fTime = !IsWinIni(IDS_SPOOLER,IDS_DISPTIME,(LPSTR)IDS_NO);

#ifdef SWITCHBOX
   bWarnSwitch = !IsWinIni(IDS_SPOOLER,IDS_WARN_SWITCH,MAKEINTRESOURCE(IDS_NO));
#endif

   if (!(WNetGetCaps(WNNC_PRINTING) & WNNC_PRT_WatchQueue))
       fWatchNetQueues = FALSE;
   else
       fWatchNetQueues = !IsWinIni(IDS_SPOOLER,IDS_NETUPDATE,(LPSTR)IDS_NO);
}


/*
 *	IsWinIni
 *	checks to see if a variable contains the given value
 *	after loading values from string table
 */
int FAR PASCAL IsWinIni(short iSection,short iVariable, LPSTR lpText)
{
	char szSection[CCHWININI];
	char szVariable[CCHWININI];
	char szText[CCHWININI];
	char szValue[80];

	LoadString(hInst,iSection,szSection,CCHWININI);
	LoadString(hInst,iVariable,szVariable,CCHWININI);
	if (!HIWORD(lpText))
		{
		LoadString(hInst,LOWORD(lpText),szText,CCHWININI);
		lpText=szText;
		}

	GetProfileString(szSection,szVariable,"",szValue,sizeof(szValue));
	return (!lstrcmpi(szValue,lpText));
}


/*
 *	WinIniChange
 *
 *	Handles WM_WININICHANGE messages - check changed ports, timeouts,
 *	or intl
 */

void FAR PASCAL WinIniChange(LPSTR lpSection)
{
    register int i;

    if (!lpSection)
	return;

    if (IsString(IDS_WINDOWS,lpSection))
	{
	if (IsWinIni(IDS_SECTION,IDS_SPOOLER,(LPSTR)IDS_NO))
	    PostMessage(hWnd,WM_CLOSE,0,0L);
	return;
        }

    if (IsString(IDS_INTL,lpSection))
	{
	GetDateTimeFormat(&tf);
	if (fDisplay)
	    MakeScreen();
	return;
	}

    if (IsString(IDS_DEVICES,lpSection))
      {

// REVIEW - don't stomp on the ports when we don't have to, checkconn. 
// calls ReDoPortTable which should do all the tidying up for ports that
// have gone away while leaving all the others alone.
#if 0
	for (i = 0; i < MAXPORT; i++)
	  {
	    if (server = servers[i])
	      {
#ifdef JUMBO
		/* For queue processors, the port will be closed (and
		 * the print job aborted) from ReDoPortTable() if we
		 * determine it has changed.
		 */
		if (server->bQPActive)
		    server->qpdata.bQPAbort = TRUE;
		else {
#endif
		ResetPort(server->portfn);
		ClosePort(server->portfn);
		server->portfn = SPP_RETRY;
#ifdef JUMBO
		}
#endif
	      }
	  }
#endif

	GetSpoolJob(SP_INIT, (long)0);

	i = checkconnection(FALSE);

	SpoolerCreate(hWnd);

	if (fDisplay)
	    MakeScreen();
      }
}
