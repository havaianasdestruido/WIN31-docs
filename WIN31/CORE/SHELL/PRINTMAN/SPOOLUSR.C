#include "nodefs.h"
#include "windows.h"
#include "winexp.h"
#include "spool.h"
#include "spooler.h"
#include <cpl.h>
#include <shellapi.h>

#ifndef PRINT_ADMIN	/* help IDs are in WinNet if PRINT_ADMIN */
#include "sphelp.h"
#endif

#ifdef JUMBO
#include "spqp.h"
#endif

#define SPOOL1
#define DRAGLOOP

#ifdef DRAGLOOP
#define SPOOL1
#endif

#define BTNSTATE 0x4000

char szHelpFile[] = SZHELPFILE;

short diskneeded;
short beepcnt;

short fSuicide = FALSE;
short fNetwork = FALSE;
short fCloseSpooler = FALSE;

extern SERVER *servers[];

#ifdef PRINT_ADMIN

extern WORD far pascal SelectNotify (int, int, char *, WORD);
extern void far pascal PaintAdminLine (int, HDC, LPRECT);
extern void far pascal AdminRefresh (void);
extern void far pascal CacheView (short);
extern void far pascal MakeScreenBothModes (void);
extern void far pascal SetNetScroll (HWND);
extern void far pascal NetThumbTo (HWND, short, BOOL);
extern BOOL far pascal NetVScroll (HWND, WORD, LONG, BOOL);

extern BOOL fPrintExt;
extern BOOL fNetMode;
extern BOOL fCanMove;
extern LPQS2 aqRemote;
extern LPJOBSTRUCT2 far *apjRemote;
extern int cqRemote;
extern short maxscreen;

HANDLE hAdminAccTable;

BOOL fOKToRefresh=FALSE;	/* set TRUE if MakeScreen should act in
				   admin mode;  this prevents things like
				   spooler state changes from screwing up
				   the admin mode display */

#else	/* #ifdef PRINT_ADMIN, the following are in spooler.h */

#define LINE_JOB	0x100
#define LINE_PORT	0x200
#define LINE_REMOTE	0x400
#define LINE_BLANK	0x000
#define LINE_INDEX	0x0FF

#endif	/* PRINT_ADMIN */

#define F_CONTROL	0x4000
#define F_SHIFT		0x8000

#ifndef PRINT_ADMIN	/* this gets put in spooler.h for all to see */
#define SCREENSIZE	(MAXPORT * (MAXSPOOL+2))
#endif

short *screen;		/* points to array of screen line indexes */

short dyChar=0; 	/* height of character */

short dyCharClient;	/* height of characters in client area */
short dyCharControl;	/* height of characters in controls */

short dyButtonZone;	/* y extent of control ribbon */
short dxButton,dyButton;
HWND hwndPause=NULL;
HWND hwndResume=NULL;
HWND hwndAbort=NULL;
HBITMAP hbmPrinting=NULL;
HBITMAP hbmPause=NULL;
HFONT hfontControls=NULL;
HFONT hfontClient=NULL;

HWND hwndExplain=NULL;	/* window handle of explaination */

short xPortLine;	/* indentations of things on the screen */
short xJobLine;
short xSize;
short xTime;
short dxNoSize;
short dxTime;
short xIndent;
short dxWindow;
short xHScrollMax;

/* offset for bitmaps */
short iBitmaps=0;

short fTime=FALSE;
short fSize=FALSE;

short cClientLines,cSpoolLines;
short iFirstLine = 0;

TIMEFORMAT tf;

short iLine=0;	/* index of selected line */
short iPort=-1;	/* index of selected port */
short iJob=-1;	/* index of selected job */
short wNetJobid=0;  /* jobid of remote job for winnet if net job */

short wPrio;
short flashid;


void near pascal CatWord(LPSTR,WORD);
int far pascal BuildTime(LPSTR,LONG);
WORD far pascal BuildLine(LPSTR,LPSTR,LPSTR,LPSTR,LPSTR,LPSTR);
void far pascal SpoolerMouse (HWND, WORD, long);
BOOL far pascal SpoolerScroll(HWND, WORD, long);
void far pascal InitSpoolerMenu(HMENU);
void far pascal SpoolerCommand(HWND, WORD);
int far pascal OKToClose(int);
void far pascal SpoolerResize(short, long);
int far pascal DoNetDialog(WORD);
void far pascal UpdateNetQueueDisplay( void );
void far pascal SetCBTrans();
void far pascal SetupNetworkDisplay(void);
void far pascal WatchAllQueues( void );
void far pascal UnwatchAllQueues( void );
void near pascal ReDoPortTable(void);

extern int  FAR PASCAL checkconnection(short msgflag);


BOOL NEAR PASCAL PrinterSetup(HWND hwnd, WORD option)
{
   APPLET_PROC lpfnCplApplet;
   HANDLE      hCPL;

   if ((hCPL = LoadLibrary("main.cpl")) < 32)
      return FALSE;

   if (lpfnCplApplet = (APPLET_PROC)GetProcAddress(hCPL, "CplApplet"))
   {
         (*lpfnCplApplet)(0, CPL_INIT, 0L, 0L);
         // Calling with both params = 1 means it's the spooler calling.
         // Otherwise they should be NULL.  This is so the cpl module
         // can change help ID's depending on who's doing the calling.

         (*lpfnCplApplet)(hwnd, option, 1L, 1L);
         (*lpfnCplApplet)(0, CPL_EXIT, 0L, 0L);
   }

   FreeLibrary(hCPL);
   return TRUE;
}

/*
 *	JobAndPortFromLine
 *
 *	returns job number in low word, server number in high word.
 *	returns -1 for job if server line hit, or -1 for both if
 *	nothing hit.
 *
 */
long pascal JobAndPortFromLine(register short i)
{
    register int j;

    if (i<0 || i>cSpoolLines)
	return -1L;

	/* blank line is nothing */
    if (screen[i]==LINE_BLANK)
	return -1L;

    j = screen[i]&LINE_INDEX;

	/* hit a port line = return port index only */
    if (screen[i]&LINE_PORT)
	return MAKELONG(-1,j);

	/* search backwards for port containing current selected job */
    while (!(screen[i]&LINE_PORT))
	i--;

	/* return port and job */
    return MAKELONG(j,screen[i]&LINE_INDEX);

}

/*
 *	SetupSelection
 *
 *	selects a port and job based on iLine, and sets up the control
 *	states
 */
void
#ifdef PRINT_ADMIN
far
#endif
pascal SetupSelection(BOOL fExplain)
{
    register int i;
    int j;
    register SERVER * server;
    JCB FAR *lpjcb;
    LPRS lprs;
    LPRJ lprj;
    char szT[32];
    long l;
    char sz[200];
    BOOL fAllowPause=FALSE;
    BOOL fAllowResume=FALSE;
    BOOL fAllowDelete=FALSE;

    if (iLine<0)
	iLine = 0;
    else if (iLine >= cSpoolLines)
	iLine = cSpoolLines-1;

#ifdef PRINT_ADMIN
    if (fNetMode && fExplain) {
	UpdateWindow (hWnd);
	CacheView (iFirstLine);
    }

    if (!cSpoolLines)
	iLine = 0;
    else
#endif
    while (iLine && screen[iLine]==LINE_BLANK)
	iLine--;

    l = JobAndPortFromLine(iLine);
    iJob=LOWORD(l);
    iPort=HIWORD(l);

    /* don't change this text or lock the net info because we're going to
     * change it soon
     */
    if (!fExplain)
	return;

    if (hwndPause == NULL)
	return;		/* printman's minimized, don't play with buttons */
			/* admin mode won't particularly care -- gregj */

    if (iJob < 0 && iPort < 0)
        {
        // FU or no printers in list.
        // REVIEW - will aborting early FU admin mode ?
        EnableWindow(hwndPause,FALSE);
        EnableWindow(hwndResume,FALSE);
        EnableWindow(hwndAbort,FALSE);
        sz[0] = '\0';
        SetWindowText(hwndExplain,sz);
        return;
        }
        
#ifdef PRINT_ADMIN
    if (fNetMode) {

	/* Tell the network driver that the selection changed.
	   Our worker function will return the flags indicating
	   what the button states should be, and will also fill
	   our string buffer with the correct explanation text.
	*/

	WORD fwButtons;

	fwButtons = SelectNotify (iPort, iJob, sz, sizeof (sz));
	fAllowPause = fwButtons & WNPRS_CANPAUSE;
	fAllowResume = fwButtons & WNPRS_CANRESUME;
	fAllowDelete = fwButtons & WNPRS_CANDELETE;
	goto SetExplain;	/* skip all the non-admin mode stuff */
    }

#endif

    server = servers[iPort];

    wNetJobid = 0;	/* not looking at a net job */

    if (iJob<0)
      {
	/* display port comment
	 */
	if (!server)
          {
            // Clear the explanation.
            sz[0] = '\0';
            SetWindowText(hwndExplain,sz);
	    return;
          }

	if (server->remotename)
	  {
	    /* set j according to remote status
	     */
	    i = IDS_REMOTECOMMENT;

	    if (server->hRemoteJobs) 
                lprs = (LPRS)GlobalLock(server->hRemoteJobs);
            else
                lprs = NULL;

	    if (HIWORD(lprs))
	      {
		switch (lprs->wStatus)
		  {
		case (WORD)-1:
		    SetWindowText(hwndExplain,(LPSTR)(lprs+1));
		    GlobalUnlock(server->hRemoteJobs);
		    goto EnableControls;

		case WNPRQ_ACTIVE:
		case WNPRQ_PENDING:
		    j = IDS_QSTAT; break;
		case WNPRQ_PAUSE:
		    j = IDS_SERVERPAUSE; break;
		case WNPRQ_ERROR:
		case WNPRQ_PROBLEM:
		    j = IDS_SERVERSTALL; break;
		default:
		    j = IDS_SERVERUNKNOWN; break;
		  }

		GlobalUnlock(server->hRemoteJobs);
	      }
	    else
	      {
		/* no remote jobs structure... we're looking at local jobs
		 */
		fAllowPause=fAllowResume=TRUE;
		j = IDS_SERVERTEXT;
	      }

	  }
	else
	  {
	    fAllowPause=fAllowResume=TRUE;
	    i = IDS_LOCALCOMMENT;

	    if (server->pause & SP_QUEUESTALL)
		j=IDS_SERVERSTALL;
	    else if (server->pause & SP_USERPAUSE)
		j=IDS_SERVERPAUSE;
	    else if (server->pause & SP_PAUSE_SAMEPORT)
		j=IDS_SERVERWAITING;
	    else switch (server->type) {
	      case EOF:
	        j=IDS_SERVEREOF; break;
	      case TEXT:
	        j=IDS_SERVERTEXT; break;
	      case DIALOG:
	        j=IDS_SERVERDIALOG; break;
	      default:
	        j=IDS_SERVERUNKNOWN; break;
	    }
	  }

#ifdef JUMBO
	if (!server->bQPActive || !server->qpdata.aQPMsg ||
	    !GlobalGetAtomName(server->qpdata.aQPMsg, sz, sizeof(sz)))
#endif
	BuildLine((LPSTR)(DWORD)i,sz,
	    (LPSTR)server->printername,
	    (LPSTR)server->portname,
	    (LPSTR)MAKELONG(j,1),
	    (LPSTR)server->remotename);

      }
    else
      {

	if (!server)
          {
            // Clear the explanation.
            sz[0] = '\0';
            SetWindowText(hwndExplain,sz);
	    return;
          }

	if (server->remotename)
	  {
	    if (screen[iLine] & LINE_REMOTE)
	      {
		j = WNetGetCaps(WNNC_PRINTING);

		if (j&WNNC_PRT_HoldJob)
		    fAllowPause = TRUE;

		if (j&WNNC_PRT_ReleaseJob)
		    fAllowResume = TRUE;

		if (j&WNNC_PRT_CancelJob)
		    fAllowDelete = TRUE;

		lprs = (LPRS)GlobalLock(server->hRemoteJobs);
		lprj = (LPRJ)(lprs+1) + iJob;

		wNetJobid = lprj->wJobid;

		/* NOTE: job status strings are order dependant!!!
		 */
		j = (lprj->wStatus & WNPRJ_QSTATUS) + IDS_REMJOBSTATUS;
		lstrcpy(szT,lprj->szComment);
		i = lprj->wJobid;

		/* ignore device status bits for the moment.... */

		GlobalUnlock(server->hRemoteJobs);

		BuildLine((LPSTR)(DWORD)IDS_REMOTEJOB,sz,
		    (LPSTR)lprj->szComment,
		    (LPSTR)MAKELONG(j,1),server->remotename,
		    (LPSTR)MAKELONG(i,0));

	      }
	    else
	      {
		fAllowDelete = TRUE;

		if (iJob)
		    j=IDS_REMOTEWAITING;
		else
		    j=IDS_REMOTESPOOLING;
		goto buildlocaljob;
	      }
	  }
	else
	  {
	    fAllowDelete=TRUE;

	    if (!iJob)
		j=IDS_LOCALPRINTING;
	    else
		j=IDS_LOCALWAITING;

buildlocaljob:
	    lpjcb=(JCB FAR *)GlobalLock(server->queue[iJob]);

#ifdef JUMBO
	    if (!server->bQPActive || !server->qpdata.aQPMsg ||
		!GlobalGetAtomName(server->qpdata.aQPMsg, sz, sizeof(sz)))
#endif
	    BuildLine((LPSTR)(DWORD)j,sz,
		(LPSTR)lpjcb->jobName,(LPSTR)server->printername,
		(LPSTR)server->portname,(LPSTR)server->remotename);

	    GlobalUnlock(server->queue[iJob]);
	  }
      }

#ifdef PRINT_ADMIN
SetExplain:
#endif

    // lstrcat(sz, server->printer_status);

    SetWindowText(hwndExplain,sz);

EnableControls:
    if (hWnd==GetActiveWindow())
	SetFocus(hWnd);
    EnableWindow(hwndPause,fAllowPause);
    EnableWindow(hwndResume,fAllowResume);
    EnableWindow(hwndAbort,fAllowDelete);
}

/*
 *	MakeScreen
 *
 *	fills in the screen structure
 *	structure is
 *		port
 *			job
 *			job
 *		space
 *		port
 *			...
 */
void far pascal MakeScreen(void)
{
    int i;
    register int j,k;
    SERVER * server;
    static int cReenter=0;
    LPRS lprs;

	/* don't want addspooljob etc messing up screen as we exit, and
	 * if we add scroll bars we don't want to try to remove them again
	 * or we could go scizoid
	 */

    // this is totally lame, but here is where we check for the screen
    // array not being allocated.  all the code below this assumes this
    // pointer is valid.

    if (fSuicide || !fDisplay || cReenter || !screen)
	return;

#ifdef PRINT_ADMIN
    if (fNetMode) {
	LPQS2 lpq;

	if (!fOKToRefresh)
	    return;	/* in admin mode, spooler updates etc. don't refresh */

	for (i=0, j=0, lpq=aqRemote; i<cqRemote; i++, lpq++) {
	    if (j)
		screen [j++] = LINE_BLANK;	/* blank line before a queue */

	    screen [j++] = i | LINE_PORT;	/* store a queue line */

	    if (lpq->pq2Jobcount == NO_JOBS)
		continue;

	    for (k=0; k<lpq->pq2Jobcount; k++)
		screen [j++] = k | LINE_JOB;
	}

	cSpoolLines = j;

	for (; j<maxscreen; j++)
	    screen [j] = LINE_BLANK;

	goto SetSelection;
    }
#endif

    if (fWatchingQueues)
      {
	SetupNetworkDisplay();
      }

    for (j=0, i=0; i<MAXPORT; i++)
	{
	if (!(server=servers[i]))
	    continue;

	if (j)
	    screen[j++]=LINE_BLANK;

	screen[j++]=LINE_PORT | i;

	if (fWatchingQueues && server->hRemoteJobs)
	    {
	    lprs=(LPRS)GlobalLock(server->hRemoteJobs);
	    for (k=0; k<lprs->wJobCount; k++)
		screen[j++]=LINE_REMOTE | k;
	    GlobalUnlock(server->hRemoteJobs);
	    }
	else
	    for (k=0; k<server->jobcnt; k++)
		screen[j++]=LINE_JOB | k;
	}

    cSpoolLines = j;

    while (j<SCREENSIZE)
	screen[j++]=LINE_BLANK;

#ifdef PRINT_ADMIN
SetSelection:
#endif

    SetupSelection(TRUE);

    /* invalidate window whenever we change this structure! */
    if (hWnd)
	{
	RECT rect;

	/* invalidate the job queue area in the window */
	GetClientRect(hWnd,&rect);
	rect.top+=dyButtonZone;
        InvalidateRect(hWnd,&rect,FALSE);

#ifdef PRINT_ADMIN
	if (fNetMode) {
	    cReenter++;
	    SetNetScroll (hWnd);
	    cReenter--;
	}
	else {
#endif
	k = cSpoolLines - cClientLines;
	if (k<0)
	    k = 0;
	if (k)
	   cReenter++;
	SetScrollRange(hWnd,SB_VERT,0,k,FALSE);
	if (k)
	   cReenter--;
	if (k<iFirstLine)
	    iFirstLine = k;
	SetScrollPos(hWnd,SB_VERT,iFirstLine,TRUE);
#ifdef PRINT_ADMIN
	}
#endif

	/* set up the horizontal scroll */
	j = xTime;
	if (fTime)
	    j += dxTime;
	if (!fSize)
	    j -= dxNoSize;
#ifdef PRINT_ADMIN
	if (fNetMode)
	    j += dxTime + (dxTime / 2);	/* error text may be about this wide */
#endif
	j -= dxWindow=(rect.right - rect.left);
	if (j<0)
	    j = 0;
	if (j)
	    cReenter++;
	SetScrollRange(hWnd,SB_HORZ,0,j,FALSE);
	if (j)
	    cReenter--;
	if (j<xIndent)
	    xIndent = j;

	xHScrollMax = j;

	SetScrollPos(hWnd,SB_HORZ,xIndent,TRUE);
	}
}

/*
 *	InvalidateSelection
 *
 *	Invalidates the rect containing the current selection
 *	If the current selection is not on the screen, this function will
 *	scroll the screen (in the interests of the keyboard interface.)
 */

void
#ifdef PRINT_ADMIN
far
#endif
pascal InvalidateSelection(int fScroll)
{
    RECT rect;
    POINT pt;

    if (fSuicide)
	return;

    SetupSelection(fScroll);

    if (cClientLines>0 && fScroll)
	{
        if (iLine<iFirstLine)
	    {
#ifdef PRINT_ADMIN
	    if (fNetMode)
		NetThumbTo (hWnd, iLine, TRUE);
	    else
#endif
	    SendMessage(hWnd,WM_VSCROLL,SB_THUMBPOSITION,(LONG)iLine);
	    }
        else if (iLine>iFirstLine+cClientLines-1)
	    {
	    if (fScroll==2)
		{
		/*
		    BUGBUG - the following is OK for moving the mouse
		    cursor, but it introduces a race condition with the
		    job drag loop.  If the user clicks very quickly on
		    the last partial job line in the window, the button-up
		    interrupt may get processed, and the cursor position
		    recorded in a WM_LBUTTONUP message, before this code
		    moves it.  The job drag loop then thinks the user is
		    trying to drag the job down one line.  It's not the
		    end of the world, but casual users will come across
		    it occasionally, especially on slower machines (where
		    it'll take longer to get here, therefore there's more
		    time for the button-up interrupt to happen).  It's not
		    hard to reproduce even on a 386/20.

		    -- gregj
		*/
	        GetCursorPos(&pt);
	        SetCursorPos(pt.x,
			pt.y-dyChar*(iLine-iFirstLine-cClientLines+1));
		}
#ifdef PRINT_ADMIN
	    if (fNetMode)
		NetThumbTo (hWnd, iLine, FALSE);
	    else
#endif
	    SendMessage(hWnd,WM_VSCROLL,SB_THUMBPOSITION,
		(LONG)(iLine+1-cClientLines));
	    }
	}

    GetClientRect(hWnd,&rect);
    rect.top += dyButtonZone + dyChar*(iLine-iFirstLine);
    rect.bottom = rect.top + dyChar;
    InvalidateRect(hWnd,&rect,FALSE);
}

#ifdef SPOOL1
/*
 *	FrameLine
 *
 *	Draws or removes a one-pixel wide frame around the given line.
 *	Returns immediately if given line already framed.
 */
void pascal FrameLine(int i)
{
    static int current=-1;
    RECT rect;
    HDC hdc;

    if (current==i)
	return;

    hdc=GetDC(hWnd);

drawframe:

    if (current>0 && current != iLine )
	{
	GetClientRect(hWnd,&rect);
	rect.top += dyButtonZone+dyChar*(current-iFirstLine);
	rect.bottom = rect.top + dyChar;
	DrawFocusRect(hdc,(LPRECT)&rect);
	}

    if (current==i)
	{
	ReleaseDC(hWnd,hdc);
	return;
	}
    else
	{
	current = i;
	goto drawframe;
	}
}

#endif

/*
 *	DrawBitmap
 *
 *	draws a bitmap on a DC
 */
#ifdef PRINT_ADMIN
short far pascal DrawBitmap(HDC hdc, HBITMAP hbm, short x, short y)
#else
short pascal DrawBitmap(HDC hdc, HBITMAP hbm, short x, short y)
#endif
{
    BITMAP bitmap;
    HBITMAP hbmOld;
    HDC hdcMem;

    if (!hbm)
	return 0;

    bitmap.bmWidth = 0;

    if (hdcMem = CreateCompatibleDC(hdc)) {
        if (hbmOld = SelectObject(hdcMem, hbm)) {
            GetObject(hbm, sizeof(BITMAP), &bitmap);
            BitBlt(hdc, x, y, bitmap.bmWidth, bitmap.bmHeight, hdcMem, 0, 0, SRCCOPY);
	    SelectObject(hdcMem, hbmOld);
	}
        DeleteDC(hdcMem);
    }

    return bitmap.bmWidth;
}


/*
 *	InvalidatePort
 *
 *	Invalidates the port containing the current selection (used for
 *	pause and resume).  Will not scroll.
 */
void near pascal InvalidatePort( void )
{
    RECT rect;
    int i;

    SetupSelection(TRUE);

    i = iLine;

#ifdef PRINT_ADMIN
    if (!cSpoolLines)
	return;
#endif

    while (!(screen[i]&LINE_PORT))
	i--;

    if (i>=iFirstLine && i<iFirstLine+cClientLines)
	{
	GetClientRect(hWnd,&rect);
	rect.top += dyButtonZone + dyChar*(i-iFirstLine);
	rect.bottom = rect.top + dyChar;
	InvalidateRect(hWnd,&rect,FALSE);
	}
}


HWND NEAR PASCAL CreateButtonWithFont(int idsString, int id, HFONT hfont, int x, int y, int dx, int dy)
{
    char szTemp[80];
    HWND hwndT;

    LoadString(hInst, idsString, szTemp, sizeof(szTemp));

    hwndT = CreateWindow("button", szTemp, WS_VISIBLE | WS_CHILD,
	    x, y, dx, dy, hWnd, id, hInst, NULL);

    if (hwndT) {
        EnableWindow(hwndT, FALSE);
	SendMessage(hwndT, WM_SETFONT, hfont, 0L);
    }
    return hwndT;
}

/*
 *	SpoolerWndCreate
 *
 *	Creates the child windows and other things associated with the 
 *	main window.
 */

void far pascal SpoolerWndCreate(HWND hWnd)
{
    HDC hdc;
    int i, j, dx;
    DWORD dw;
    LOGFONT lf;
    char szTemp[80];
    HANDLE hfontT = NULL;

    fCloseSpooler = FALSE;

    // this is 4k
    if (!screen)
	screen = (short *)LocalAlloc(LPTR, sizeof(short) * SCREENSIZE);

    if (!screen) {
	ShowWindow(hWnd, SW_MINIMIZE);
        HandleOutOfMemory();
        return;
    }

    hdc = GetDC(hWnd);

    SystemParametersInfo(SPI_GETICONTITLELOGFONT, sizeof(lf), &lf, FALSE);
    lf.lfWeight = FW_BOLD;

    if (!hfontControls)
	hfontControls = CreateFontIndirect(&lf);

    lf.lfHeight = -MulDiv(GetDeviceCaps(hdc,LOGPIXELSY), 10, 72);	// 10 points
    lf.lfWeight = FW_NORMAL;

    if (!hfontClient)
	hfontClient = CreateFontIndirect(&lf);

    if (!dyChar)
	{

	if (hfontControls)
	    hfontT = SelectObject(hdc,hfontControls);

	dw = GetTextExtent(hdc,"CC",2);
	dyButton = 2 * HIWORD(dw);

	dyButtonZone = dyButton + 4;

	dxButton = 0;
	for (i=IDS_PAUSEBTN; i<=IDS_ABORTBTN; i++)
	  {
	    j = LoadString(hInst,i,szTemp,sizeof(szTemp));
	    j = LOWORD(GetTextExtent(hdc,szTemp,j));
	    if (dxButton<j)
		dxButton=j;
	  }

	dxButton += LOWORD(dw);

	if (hfontT);
	    SelectObject(hdc,hfontT);

	if (hfontClient)
	    hfontT = SelectObject(hdc,hfontClient);

	dw =GetTextExtent(hdc,"CC",2);
	dyChar = HIWORD(dw);
	dx = 2*LOWORD(dw)/3;


	xPortLine = 2*dx;
	xJobLine = 4*dx;
	xSize = 30*dx;
	xTime = xSize + dx;
	dxNoSize = 4*dx;
	dxTime = 11*dx;

	xIndent = 0;

	if (dyChar > 8)
	    iBitmaps++;
	if (dyChar > 12)
	    iBitmaps++;
	if (dyChar > 16)
	    iBitmaps++;
	if (dyChar > 18)
	    iBitmaps++;
	}

    if (hfontT)
	SelectObject(hdc,hfontT);

    ReleaseDC(hWnd,hdc);

    if (!hwndPause)
	hwndPause  = CreateButtonWithFont(IDS_PAUSEBTN,  ID_PAUSE, hfontControls, 0, 0, dxButton, dyButton);

    if (!hwndResume)
	hwndResume = CreateButtonWithFont(IDS_RESUMEBTN, ID_RESUME, hfontControls, dxButton, 0, dxButton, dyButton);

    if (!hwndAbort)
	hwndAbort  = CreateButtonWithFont(IDS_ABORTBTN,  ID_ABORT, hfontControls, dxButton * 2, 0, dxButton, dyButton);

    if (!hwndExplain) {
	hwndExplain = CreateWindow("static","",WS_VISIBLE|WS_CHILD|WS_BORDER|SS_NOPREFIX,
	    0,0,0,0,hWnd,ID_EXPLAIN,hInst,NULL);
	if (hwndExplain)
	    SendMessage(hwndExplain,WM_SETFONT,hfontControls,0L);
    }

    if (!hbmPrinting)
	hbmPrinting = LoadBitmap(hInst,MAKEINTRESOURCE(IDB_PRINTING+iBitmaps));

    if (!hbmPause)
	hbmPause = LoadBitmap(hInst,MAKEINTRESOURCE(IDB_PAUSE+iBitmaps));

    fDisplay = TRUE;

    if (fWatchNetQueues)
        WatchAllQueues();

#ifdef PRINT_ADMIN
    if (fNetMode) {
	ValidateRect (hWnd, NULL);	/* avoid repaint before caching */
	AdminRefresh ();	/* AdminRefresh will do the MakeScreen. */
    }
    else
#endif

    MakeScreen();

#ifdef JUMBO
    /* Instruct queue processors to post their status to
     * the print manager's window.
     */
    vQPPublishUpdates();
#endif
}

/*
 *	SpoolerWndDestroy
 *
 *	Gets rid of all the window oriented shit...
 *
 */
void far pascal SpoolerWndDestroy(HWND hWnd)
{
    register int i;
    register SERVER * server;

    for (i = 0; i<MAXPORT; i++)
	{
	server = servers[i];
	if (!server)
	    continue;

	/* deallocate paint memory */
	if (server->hRemoteJobs)
	    {
	    GlobalFree(server->hRemoteJobs);
	    server->hRemoteJobs=NULL;
	    }
	}

    UnwatchAllQueues();

    if (screen)
	{
	LocalFree((HANDLE)screen);
	LocalShrink(0,0);
	screen=NULL;
	}

    if (hwndPause)
	{
	DestroyWindow(hwndPause);
	hwndPause=NULL;
	}

    if (hwndResume)
	{
	DestroyWindow(hwndResume);
	hwndResume=NULL;
	}

    if (hwndAbort)
	{
	DestroyWindow(hwndAbort);
	hwndAbort=NULL;
	}

    if (hwndExplain)
	{
	DestroyWindow(hwndExplain);
	hwndExplain=NULL;
	}

    if (hbmPause)
	{
	DeleteObject(hbmPause);
	hbmPause=NULL;
	}

    if (hbmPrinting)
	{
	DeleteObject(hbmPrinting);
	hbmPrinting=NULL;
	}

    if (hfontClient)
	{
	DeleteObject(hfontClient);
	hfontClient=NULL;
	}

    if (hfontControls)
	{
	DeleteObject(hfontControls);
	hfontControls=NULL;
	}

    fDisplay = FALSE;
}

/*
 *	LineFromPoint
 *
 *	converts a client area point into a screen array index
 */
short pascal LineFromPoint(HWND hwnd, POINT point)
{
	RECT rect;
	int i;

	GetClientRect(hwnd,&rect);
	if (!PtInRect(&rect,point))
	    return -1;

	if (point.y <= rect.top + dyButtonZone)
	    return -1;

	i = (point.y - rect.top - dyButtonZone)/dyChar;
	if (i<0 || i>=SCREENSIZE-iFirstLine)
	    return -1;

	return i+iFirstLine;
}

/*	PaintRect
 *
 *	Fills a rectangle with the current background color
 */
#ifdef PRINT_ADMIN
void far pascal PaintRect (HDC hdc, LPRECT lprc)
#else
void near pascal PaintRect(HDC hdc, LPRECT lprc)
#endif
{
    ExtTextOut(hdc,0,0,ETO_OPAQUE,lprc,NULL,0,NULL);
}

/*
 *  ShowJobLine
 *
 *  Paints a job line - used for both local and remote jobs
 *
 *  status > 0 -> queue position
 *	   = 0 -> printing, local
 *	   =-1 -> printing, remote
 *	   =-2 -> paused
 *	   =-3 -> error
 */

void far pascal ShowJobLine(HDC hdc, LPRECT lprc, WORD status, LPSTR lpTitle,
#ifdef PRINT_ADMIN
    DWORD dwSize, DWORD dwTime, DWORD dwSent, LPSTR szStatusText)
#else
    DWORD dwSize, DWORD dwTime, DWORD dwSent)
#endif
{
    char sz[160];
    RECT rect;
    int xStatus;
    int cch;

#ifdef PRINT_ADMIN
    int xStatusText;
#endif

    rect = *lprc;

    PaintRect(hdc,lprc);

#ifdef PRINT_ADMIN
    if (fNetMode) {
	RECT rect2 = rect;

	xStatus = status;
	status = 1;	/* non-zero, to turn off size % display */

	rect2.left += xJobLine - xIndent;
	xStatusText = rect.left + xTime - xIndent - dxNoSize;
	if (fSize || fTime || *szStatusText)
	    rect2.right = xStatusText;	/* clip if anything displayed at right */
	ExtTextOut(hdc,rect.left+xJobLine-xIndent,rect.top,
		ETO_CLIPPED | ETO_OPAQUE, &rect2, lpTitle,
		lstrlen(lpTitle), NULL);
    }
    else
#endif

    TextOut(hdc,rect.left+xJobLine-xIndent,rect.top,lpTitle,lstrlen(lpTitle));
    if (fSize)
      {
	cch=BuildLine(
	    (LPSTR)(LONG)(status?IDS_SIZEFMT2:IDS_SIZEFMT1), sz,
	    status?NULL:(LPSTR)MAKELONG(lpercent(dwSize,dwSent),0),
	    (LPSTR)MAKELONG(divide(dwSize+1023,1024),0), NULL, NULL);

#ifdef PRINT_ADMIN
	if (fNetMode)
	    xStatusText = rect.left + xSize - xIndent;
#endif

	TextOut(hdc,rect.left+xSize-xIndent-LOWORD(GetTextExtent(hdc,sz,cch)),
		rect.top,sz,cch);
      }

    if (fTime)
      {
	int xActual=xTime-xIndent;

	if (!fSize)
	    xActual -= dxNoSize;

	cch=BuildTime(sz,dwTime);
#ifdef PRINT_ADMIN
	if (fNetMode)
	    xStatusText = rect.left + xActual + LOWORD(GetTextExtent(hdc,sz,cch));
#endif
	TextOut(hdc,rect.left+xActual,rect.top,sz,cch);
      }

#ifdef PRINT_ADMIN
    if (fNetMode)
	status = xStatus;	/* restore saved status */
#endif

    xStatus=rect.left+3+xJobLine-xPortLine-xIndent;

    switch (status)
      {
    case 0:
#ifdef PRINT_ADMIN
	if (fNetMode)
	    goto ShowPosition;	/* in net mode, pos. 0 may not be printing */
#endif
    case (WORD)-1:
	DrawBitmap(hdc,hbmPrinting,xStatus,rect.top);
	break;

    case (WORD)-2:
	DrawBitmap(hdc,hbmPause,xStatus,rect.top);
	break;

    case (WORD)-3:
	TextOut(hdc,xStatus,rect.top,"!",1);
	break;

    default:
#ifdef PRINT_ADMIN
ShowPosition:
#endif
	sz[0]=0;
	CatWord(sz,status);
	TextOut(hdc,xStatus,rect.top,sz,lstrlen(sz));
	break;
      }

#ifdef PRINT_ADMIN
    if (fNetMode)
	TextOut(hdc,xStatusText+4,rect.top,szStatusText,
		lstrlen(szStatusText));
#endif
}


/*
 *	SpoolerPaint
 *
 *	paints the spooler client area, ASSUMING screen is correct!
 */
void far pascal SpoolerPaint(hwnd)
{
    PAINTSTRUCT ps;
    HDC hdc;
    int i,j;
    RECT rect;
    int yBottom;
    int cch;
    SERVER * server;
    char sz[100];
    JCB FAR * lpJCB;
    HBITMAP hbm;
    LPRS lprs;
    LPRJ lprj;
    HANDLE hRemote=NULL;
    HFONT hfont;
    BOOL fNetError=FALSE;
    DWORD dwHighlightText,dwHighlight,dwWindowText,dwWindow;

    dwHighlightText = GetSysColor(COLOR_HIGHLIGHTTEXT);
    dwHighlight = GetSysColor(COLOR_HIGHLIGHT);
    dwWindowText = GetSysColor(COLOR_WINDOWTEXT);
    dwWindow = GetSysColor(COLOR_WINDOW);

    hdc=BeginPaint(hwnd,&ps);

    /* select the client area font */
    if (hfontClient)
      {
	hfont=SelectObject(hdc,hfontClient);
      }

#ifdef PRINT_ADMIN
    if (fNetMode)
	SetBkMode(hdc,OPAQUE);	/* so columnar text doesn't overlap */
    else
#endif
    SetBkMode(hdc,TRANSPARENT);

    GetClientRect(hwnd,&rect);
    yBottom = rect.bottom;

    rect.bottom = rect.top + dyButtonZone;

    if (RectVisible(hdc,&rect))
      {
	SetBkColor(hdc,dwWindow);
	PaintRect(hdc,&rect);

	/* draw separator */
	MoveTo(hdc,rect.left,dyButtonZone-2);
	LineTo(hdc,rect.right,dyButtonZone-2);
      }

    rect.top += dyButtonZone;
    rect.bottom=rect.top + dyChar;

#ifdef PRINT_ADMIN
    if (!fNetMode) {
#endif
	/* make sure jobs have valid server if scrolled... */
    for (i = 0; i<iFirstLine; i++)
	if (screen[i]&LINE_PORT)
	    server = servers[screen[i]&LINE_INDEX];

#ifdef PRINT_ADMIN
    }
    else
	i = iFirstLine;
#endif


    for (; rect.top < yBottom && i<cSpoolLines;
	rect.top+=dyChar, rect.bottom+=dyChar, i++)
      {

#ifdef PRINT_ADMIN
	if (!fNetMode) {
#endif
	if (screen[i]&LINE_PORT)
	  {
	    server = servers[screen[i]&LINE_INDEX];
	    if (hRemote)
	      {
		GlobalUnlock(hRemote);
		hRemote=NULL;
	      }
	  }
#ifdef PRINT_ADMIN
	}
#endif

	/* is this slice of the screen in the update region? */
	if (!RectVisible(hdc,&rect))
	    continue;

	/* highlight the selected line */
	if (i == iLine)
	  {
	    SetTextColor(hdc,dwHighlightText);
	    SetBkColor(hdc,dwHighlight);
	  }
	else
	  {
	    SetTextColor(hdc,dwWindowText);
	    SetBkColor(hdc,dwWindow);
	  }

#ifdef PRINT_ADMIN
	if (fNetMode) {
	    PaintAdminLine (i, hdc, &rect);
	    continue;	/* skip non-admin stuff */
	}
#endif

	if (screen[i]&LINE_PORT)
	  {
		/* paint a server status line */
	    cch=lstrlen(sz);
	    hbm = NULL;

	    if (fWatchingQueues && server->remotename)
	      {
		if (!hRemote)
		  {
		    lprs = (LPRS)GlobalLock(hRemote=server->hRemoteJobs);
		  }
		switch (lprs->wStatus)
		  {
		case (WORD)-1:
		    j = IDS_SERVERNETERR;
		    break;

		case WNPRQ_ACTIVE:
		    j = IDS_QSTAT;
		    break;

		case WNPRQ_PENDING:
		    j = IDS_QSTAT+3;
		    break;

		case WNPRQ_ERROR:
		    j = IDS_QSTAT+2;
		    break;

		case WNPRQ_PROBLEM:
		    j = IDS_QSTAT+4;
		    break;

		case WNPRQ_PAUSE:
		    j = IDS_QSTAT+1;
		    hbm=hbmPause;
		    break;

		default:
		    j=IDS_SERVERUNKNOWN;
		    break;
		  }
	      }
	    else if (server->pause & SP_QUEUESTALL)
	      {
                if (server->pause & SP_USERPAUSE)
		    hbm = hbmPause;

	        j=IDS_SERVERSTALL;
	      }
            else if (server->pause & SP_USERPAUSE)
	      {
		hbm = hbmPause;
    	        j=IDS_SERVERPAUSE;
	      }
            else if (server->pause & SP_PAUSE_SAMEPORT)
	      {
                if (server->pause & SP_USERPAUSE)
		    hbm = hbmPause;
    	        j=IDS_SERVERWAITING;
	      }
            else switch (server->type)
	      {
            case EOF:
    	        j=IDS_SERVEREOF; break;
            case TEXT:
	      {
		hbm = hbmPrinting;
    	        j=IDS_SERVERTEXT; break;
	      }
            case DIALOG:
	      {
		hbm = hbmPrinting;
    	        j=IDS_SERVERDIALOG; break;
	      }
            default:
    	        j=IDS_SERVERUNKNOWN; break;
	      }

	    PaintRect(hdc,&rect);

	    DrawBitmap(hdc,hbm,rect.left+3-xIndent,rect.top);

	    cch=BuildLine((LPSTR)(LONG)IDS_SERVERFMT,sz,
		(LPSTR)server->printername,
		(LPSTR)(server->remotename ? server->remotename :
		    server->portname),
		(LPSTR)MAKELONG(j,1),NULL);

	    ExtTextOut(hdc,rect.left+xPortLine-xIndent,rect.top,
		       0,NULL,sz,cch,NULL);
	  }
	else if (screen[i]&LINE_JOB)
	  {
		/* paint a job status line */
	    j = screen[i] & LINE_INDEX;

	    lpJCB = (FJCB)GlobalLock(server->queue[j]);

	    ShowJobLine(hdc,&rect,j ? j+1 : j,lpJCB->jobName,
		lpJCB->size,lpJCB->timeSpooled,server->cchSent
#ifdef PRINT_ADMIN
		, NULL	/* status text is admin-mode only */
#endif
		);

	    GlobalUnlock(server->queue[j]);
	  }
	else if (screen[i]&LINE_REMOTE)
	  {
	    j = screen[i] & LINE_INDEX;

	    if (!hRemote)
	      {
		lprs = (LPRS)GlobalLock(hRemote=server->hRemoteJobs);
	      }

	    lprj = (LPRJ)(lprs+1) + j;

	    switch (lprj->wStatus)
	      {
	    case WNPRJ_QS_SPOOLING:
	    case WNPRJ_QS_QUEUED:
		j = lprj->wPosition;
		break;

	    case WNPRJ_QS_PAUSED:
		j = -2;
		break;

	    case WNPRJ_QS_PRINTING:
		j = -1;
		break;

	    default:		/* if any device status bits are set */
		j = -3; 	/* error */
		break;
	      }

	    ShowJobLine(hdc,&rect,j,lprj->szComment,
		lprj->dwSize,lprj->dwSubmitted,0L
#ifdef PRINT_ADMIN
		, NULL	/* status text is admin-mode only */
#endif
		);
	  }
	else
	  {
	    /* just blank the line */
	    PaintRect(hdc,&rect);
	  }

      }

    if (rect.top < yBottom)
      {
	rect.bottom = yBottom;
	SetBkColor(hdc,dwWindow);
	PaintRect(hdc,&rect);
      }

    if (hRemote)
	GlobalUnlock(hRemote);

    if (hfont && hfontClient)
	SelectObject(hdc,hfont);

    EndPaint(hwnd,&ps);
}


void far pascal InitSpoolerMenu(HMENU hmenu)
{
    register int i;

	/* select the appropriate priority setting */
    for (i=0; i<=IDS_PLOW-IDS_PHIGH; i++)
	CheckMenuItem(hmenu,PRIORITY+i,(wPrio==i)?MF_CHECKED:MF_UNCHECKED);

	/* set up the display options */
    CheckMenuItem(hmenu,SHOW_TIME,fTime?MF_CHECKED:MF_UNCHECKED);
    CheckMenuItem(hmenu,SHOW_SIZE,fSize?MF_CHECKED:MF_UNCHECKED);

#ifdef SWITCHBOX
    CheckMenuItem(hmenu,WARN_SWITCH,bWarnSwitch ? MF_CHECKED : MF_UNCHECKED);
#endif

	/* set the alert mode */
    for (i=ALERT_ALWAYS; i<=ALERT_IGNORE; i++)
	CheckMenuItem(hmenu,i,
	    iAlertMode==i?MF_CHECKED:MF_UNCHECKED);

    i = MF_ENABLED;

    /* is there a net driver at all? */
    if (!WNetGetCaps(WNNC_SPEC_VERSION))
	i = MF_GRAYED;

    EnableMenuItem(hmenu,NETWORK,i);
    EnableMenuItem(hmenu,NETWK_CONNECTIONS,i);

    /* check to see if any get-queue operation allowed */
    if (!(WNetGetCaps(WNNC_PRINTING)&WNNC_PRT_LockQueueData))
      {
	i = MF_GRAYED;
	goto SetPrntItems;
      }
    else
      {
	if (WNetGetCaps(WNNC_PRINTING)&WNNC_PRT_NoArbitraryLock)
	    EnableMenuItem(hmenu,SHOW_OTHER,MF_GRAYED);
	else
SetPrntItems:
	    EnableMenuItem(hmenu,SHOW_OTHER,i);

	EnableMenuItem(hmenu,UPDATE,i);

#ifdef PRINT_ADMIN
	if (fNetMode)
	    i = MF_GRAYED;
	else
#endif
	/* do not allow these selections for a local port */
	if (iPort<0 || !servers[iPort] || !servers[iPort]->remotename)
	    i = MF_GRAYED;

	EnableMenuItem(hmenu,SHOW_QUEUE,i);
      }

#ifdef JUMBO
	if (iPort >= 0 && servers[iPort] && servers[iPort]->bQPActive)
	    i = MF_ENABLED;
	else
	    i = MF_GRAYED;
	EnableMenuItem(hmenu, IDM_QP_SETUP, i);
#endif
}

BOOL far pascal SpoolerScroll( HWND hWnd, WORD wParam, LONG lParam)
{
    register int i;
    RECT rect;

    if (cClientLines<=0)
	return FALSE;

#ifdef SPOOL1
    FrameLine(-1);
#endif

#ifdef PRINT_ADMIN
    if (fNetMode)
	return NetVScroll (hWnd, wParam, lParam, FALSE);
#endif

    switch (wParam)
	{
    case SB_LINEUP:
	i = iFirstLine - 1;
	break;

    case SB_LINEDOWN:
	i = iFirstLine + 1;
	break;

    case SB_PAGEUP:
	i = iFirstLine - cClientLines;
	break;

    case SB_PAGEDOWN:
	i = iFirstLine + cClientLines;
	break;

    case SB_TOP:
	i = 0;
	break;

    case SB_BOTTOM:
	i = cSpoolLines - cClientLines;
	break;

    case SB_THUMBPOSITION:
	i = LOWORD(lParam);
	break;

    default:
	return FALSE;
	}

    if (i<0)
	i = 0;

    if (i>(cSpoolLines - cClientLines))
	i = cSpoolLines - cClientLines;

    UpdateWindow(hWnd);

    GetClientRect(hWnd,&rect);
    rect.top+=dyButtonZone;
    ScrollWindow(hWnd,0,(iFirstLine-i)*dyChar,&rect,&rect);

    SetScrollPos(hWnd,SB_VERT,iFirstLine=i,TRUE);

    return TRUE;
}

/*
 *	SpoolerHorzScroll
 *
 *	Deals with the WM_HSCROLL message to the main window,
 *	which scrolls the job list back and forth.
 */

BOOL far pascal SpoolerHorzScroll(WORD wParam, LONG lParam)
{
    register int i;
    RECT rect;

    if (xHScrollMax<=0)
	return FALSE;

    switch (wParam)
	{
    case SB_LINEUP:
	i = xIndent - dyChar;
	break;

    case SB_LINEDOWN:
	i = xIndent + dyChar;
	break;

    case SB_PAGEUP:
	i = xIndent - dxWindow;
	break;

    case SB_PAGEDOWN:
	i = xIndent + dxWindow;
	break;

    case SB_TOP:
	i = 0;
	break;

    case SB_BOTTOM:
	i = xHScrollMax;
	break;

    case SB_THUMBPOSITION:
	i = LOWORD(lParam);
	break;

    default:
	return FALSE;
	}

    if (i<0)
	i = 0;

    if (i>xHScrollMax)
	i = xHScrollMax;

    UpdateWindow(hWnd);

    GetClientRect(hWnd,&rect);
    rect.top+=dyButtonZone;
    ScrollWindow(hWnd,xIndent-i,0,&rect,&rect);

    SetScrollPos(hWnd,SB_HORZ,xIndent=i,TRUE);

    return TRUE;
}

#ifdef DRAGLOOP
/*
 *  JobDragLoop()
 *
 *  Modal loop for dragging jobs about
 */

void near pascal JobDragLoop(int iInitial, BOOL fKey)
{
    int i;
    register int j;
    register SERVER * server;
    HANDLE hT;
    MSG msg;
    LONG l;
    RECT rc;
    int first,last;

#ifdef PRINT_ADMIN
    LPQS2 lpq;
    short iJobDrag = iJob;

    if (fNetMode) {
	UpdateWindow (hWnd);	/* make sure window's good, for scrolling */
	lpq = &aqRemote [iPort];
    }
    else
#endif

    server = servers[iPort];

    j = iInitial;

    SetCapture(hWnd);

    FrameLine(j);

    if (!fKey)
      {
	SetCursor(hcurPoint);
	first = WM_MOUSEFIRST;
	last = WM_MOUSELAST;
      }
    else
      {
	first = WM_KEYFIRST;
	last = WM_KEYLAST;
      }

    do
      {
	GetMessage(&msg,NULL,first,last);

	switch (msg.message)
	  {
	case WM_KEYUP:
	    if (!fKey)
		break;
	    if (msg.wParam == VK_CONTROL)
		goto EndDragLoop;
	    break;

	case WM_KEYDOWN:
	    if (!fKey)
		break;

	    if (msg.wParam == VK_UP)
	      {
		if ((screen[j-1] & LINE_JOB) &&
#ifdef PRINT_ADMIN
			(fNetMode || (screen[j-1] & LINE_INDEX)))
#else
			(screen[j-1] & LINE_INDEX))
#endif
		  {
		    j--;
		  }
	      }
	    else if (msg.wParam == VK_DOWN)
	      {
		if (screen[j+1] & LINE_JOB)
		  {
		    j++;
		  }
	      }
	    else
		goto CancelDragLoop;

#ifdef PRINT_ADMIN
	    if (j < iFirstLine)
		SendMessage(hWnd,WM_VSCROLL,SB_LINEUP,0L);
	    else if (j > iFirstLine+cClientLines-1)
		SendMessage(hWnd,WM_VSCROLL,SB_LINEDOWN,0L);
#endif
	    break;

	case WM_LBUTTONUP:
	case WM_MOUSEMOVE:
	    if (fKey)
		break;

	    GetClientRect(hWnd,&rc);

#ifdef PRINT_ADMIN
	    if (fNetMode) {
		if ((int)HIWORD(msg.lParam)<rc.top+dyButtonZone)
		    j = iFirstLine;
		else if ((int)HIWORD(msg.lParam)>rc.bottom)
		    j = iFirstLine+cClientLines-1;
		else
		    j = -1;

		if (j != -1) {
		    l = JobAndPortFromLine(j);
		    if (HIWORD(l) != iPort)
			goto SkipScroll;
		}
	    }
#endif

	    if (cSpoolLines > cClientLines)
		if ((int)HIWORD(msg.lParam)<rc.top+dyButtonZone)
		    SendMessage(hWnd,WM_VSCROLL,SB_LINEUP,0L);
		else if ((int)HIWORD(msg.lParam)>rc.bottom)
		    SendMessage(hWnd,WM_VSCROLL,SB_LINEDOWN,0L);

#ifdef PRINT_ADMIN
SkipScroll:
#endif

	    j = LineFromPoint(hWnd,MAKEPOINT(msg.lParam));
	    l = JobAndPortFromLine(j);

		/* different mouse pointer if looking at a place to move to */
	    if (HIWORD(l)==iPort &&
#ifdef PRINT_ADMIN
		(int)LOWORD(l)+(fNetMode?1:0)>0)  // iJob>=0 if net, else >0
#else
		(int)LOWORD(l)>0)
#endif
	      {
		SetCursor(hcurPoint);
	      }
	    else
	      {
	      	// move outside
		SetCursor(hcurNormal);
		j = -1;
	      }

	    if (msg.message == WM_LBUTTONUP)
	      {
		if (j==-1)
		    goto CancelDragLoop;
		else
		    goto EndDragLoop;
	      }

	    break;

	  }

	FrameLine(j);

      } while (1);

EndDragLoop:
    j = screen[j] & LINE_INDEX;
#ifdef PRINT_ADMIN
    if (fNetMode)
	i = iJobDrag;
    else
#endif
    i = iJob;

    if (i==j)
	goto CancelDragLoop;

#ifdef PRINT_ADMIN
    if (fNetMode) {
	WNetPrintMgrMoveJob (hWnd, QNAME(aqRemote,*lpq),
				apjRemote [iPort][i].pj2Id, j - i);
    }
    else {
#endif
    hT = server->queue[i];
    if (j<i)
      {
	for (; j<i; i--)
	    server->queue[i]=server->queue[i-1];
      }
    else if (j>i)
      {
	for (; j>i; i++)
	    server->queue[i]=server->queue[i+1];
      }

    server->queue[j]=hT;

    iLine += i-iJob;

    MakeScreen();
#ifdef PRINT_ADMIN
    }	/* else if (fNetMode) */
#endif

CancelDragLoop:
    FrameLine(-1);
    ReleaseCapture();
    SetCursor(hcurNormal);
}

#endif

/*
 *  SpoolerKey()
 *
 *  Handles the keyboard interface to the three buttons
 */
LONG far pascal SpoolerKey(short msg, WORD wParam, LONG lParam)
{
    register HWND hwndBtn=NULL;
    register int i;
    int j;

    /* don't accelerate any keys if we are dragging a job with the mouse
     */
    if (GetCapture())
	return FALSE;

    if (msg==WM_KEYDOWN)
	{

	if (GetKeyState(VK_SHIFT) & 0x8000)
	    wParam |= F_SHIFT;

	if (GetKeyState(VK_CONTROL) & 0x8000)
	    wParam |= F_CONTROL;

	i = iLine;

	switch (wParam)
	    {
	case VK_F1:
	    SendMessage(hWnd, WM_COMMAND, HELP_NDEX, 0L);
	    break;

		/* move up one line */
	case VK_UP:
	    if (!i)
		break;
	    if (screen[--i]==LINE_BLANK)
		--i;
	    goto MoveSelection;

	case VK_DOWN:
		/* down one line */
	    if (i>=cSpoolLines)
		break;
	    if (screen[++i]==LINE_BLANK)
		++i;
	    goto MoveSelection;

        case VK_PRIOR:
		/* move up one port */
	    if (i<=0)
		break;
	    while (!(screen[--i]&LINE_PORT))
		;
	    goto MoveSelection;

	case VK_NEXT:
		/* move down one port, or to the end of the last port */
	    while (i<cSpoolLines-1 && !(screen[++i]&LINE_PORT))
		;
	    goto MoveSelection;

	case VK_HOME:
		/* move to the first job in the current queue */
#ifdef PRINT_ADMIN
	    if (!cSpoolLines)
		goto MoveSelection;	/* nothing at all in display */
#endif
	    while (!(screen[i]&LINE_PORT))
		i--;
	    if (screen[i+1]&LINE_JOB)
		i++;
	    goto MoveSelection;

	case VK_END:
		/* move to the last job in the current queue */
#ifdef PRINT_ADMIN
	    if (!cSpoolLines)
		goto MoveSelection;	/* nothing at all in display */
#endif
	    while (!(screen[i]&LINE_PORT))
		i--;
	    while (screen[i+1]&LINE_JOB)
		i++;
	    goto MoveSelection;

	case F_SHIFT|VK_HOME:
		/* move the the first line (a port line, incidentally) */
	    i=0;
	    goto MoveSelection;

	case F_SHIFT|VK_END:
		/* move to the last port */
#ifdef PRINT_ADMIN
	    if (fNetMode) {
		SendMessage (hWnd, WM_VSCROLL, SB_THUMBPOSITION,
				cqRemote-1L);
		break;
	    }

	    if (!cSpoolLines)
		goto MoveSelection;	/* nothing at all in display */
#endif
	    i = cSpoolLines-1;
	    while (!(screen[i]&LINE_PORT))
		i--;

		/* goto MoveSelection; */
MoveSelection:
	    InvalidateSelection(FALSE);
	    iLine = i;
	    InvalidateSelection(TRUE);
	    break;

	case VK_LEFT:
	    SendMessage(hWnd,WM_HSCROLL,SB_LINEUP,0L);
	    break;

	case VK_RIGHT:
	    SendMessage(hWnd,WM_HSCROLL,SB_LINEDOWN,0L);
	    break;

	case F_CONTROL|VK_HOME:
	    SendMessage(hWnd,WM_HSCROLL,SB_TOP,0L);
	    break;

	case F_CONTROL|VK_END:
	    SendMessage(hWnd,WM_HSCROLL,SB_BOTTOM,0L);
	    break;

	case F_CONTROL|VK_UP:
	    j=-1;
	    goto SwapWaiting;

	case F_CONTROL|VK_DOWN:
	    j=1;
SwapWaiting:
#ifdef DRAGLOOP

#ifdef PRINT_ADMIN
	    if (fNetMode) {
		if (fCanMove)
		    JobDragLoop(j+iLine,TRUE);
	    }
	    else
#endif // PRINT_ADMIN
	    if (screen[iLine]&LINE_JOB && screen[iLine]&LINE_INDEX
		&& screen[iLine+j]&LINE_JOB && screen[iLine+j]&LINE_INDEX)
	      {
		JobDragLoop(j+iLine,TRUE);
	      }
	    break;
#else
	server = servers[iPort];
	j += i = iLine;
	if (screen[i]&LINE_JOB && screen[j]&LINE_JOB
	 && screen[i]&LINE_INDEX && screen[j]&LINE_INDEX)
	    {
	    InvalidateSelection(FALSE);
	    iLine = j;
	    hT = server->queue[i=screen[i]&LINE_INDEX];
	    server->queue[i]=server->queue[j=screen[j]&LINE_INDEX];
	    server->queue[j]=hT;
	    InvalidateSelection(TRUE);
	    }
	else
	    MessageBeep(0);
	break;
#endif

	default:
	    return FALSE;
	    }

	return TRUE;
	}

    /* upper case */
    if (msg==WM_SYSCHAR || msg==WM_CHAR)
	wParam &= ~0x20;

    // Check for accelerators.
    if (wParam == chAbort)
        hwndBtn = hwndAbort;
    else if (wParam == chResume)
        hwndBtn = hwndResume;
    else if (wParam == chPause)
        hwndBtn = hwndPause;
    else
        return FALSE;

    switch (msg)
	{
    case WM_SYSCHAR:	/* eat char messages so menubar doesn't beep */
	break;

    case WM_SYSKEYDOWN:	/* hilite when the key goes down */
#ifdef PRINT_ADMIN
	if (IsWindowEnabled (hwndBtn))
#endif
	SendMessage(hwndBtn,BM_SETSTATE,TRUE,0L);
	break;

    case WM_KEYUP:
    case WM_SYSKEYUP:	/* unhilite and do the command when the key goes up */
	if (!SendMessage(hwndBtn,BM_GETSTATE,0,0L))
	    return FALSE;
	SendMessage(hwndBtn,BM_SETSTATE,FALSE,0L);
	SendMessage(hWnd,WM_COMMAND,GetWindowWord(hwndBtn,GWW_ID),0L);
	break;

    default:		/* anyone else, let DWP handle it */
	return FALSE;
	}

    return TRUE;

}


/*
 *  SpoolerMouse()
 *
 *  Handles the interesting mouse messages
 */
void far pascal SpoolerMouse(HWND hWnd, WORD msg, LONG lParam)
{
    register int i;
    long l;

    switch (msg)
	{
	case WM_LBUTTONDOWN:
	    i = LineFromPoint(hWnd,MAKEPOINT(lParam));
	    if (i<0)
		break;
	    l = JobAndPortFromLine(i);
	    if (l==-1L)
		break;
	    InvalidateSelection(FALSE);
	    iLine = i;
	    InvalidateSelection(2);

		/* trap mouse stuff so we can move shit around */
#ifdef PRINT_ADMIN
	    if (fNetMode) {
		if (fCanMove)
		    JobDragLoop(iLine,FALSE);
	    }
	    else
#endif // PRINT_ADMIN
	    if (iJob>0 && screen[iLine]&LINE_JOB)
	      {
#ifdef DRAGLOOP
		JobDragLoop(iLine,FALSE);
#else
		SetCursor(hcurPoint);
		SetCapture(hWnd);
		servers[iPort]->pause |= SP_SYSTEMPAUSE;
#ifdef SPOOL1
		FrameLine(iLine);
#endif
#endif	/* dragloop */
	      }
	    break;

#ifndef DRAGLOOP

	case WM_MOUSEMOVE:
	    if (!GetCapture())
		{
		DefWindowProc(hWnd,msg,0,lParam);
		break;
		}

	    GetClientRect(hWnd,&rect);

	    if (cSpoolLines > cClientLines)
	        if ((int)HIWORD(lParam)<rect.top+dyButtonZone)
		    SendMessage(hWnd,WM_VSCROLL,SB_LINEUP,0L);
	        else if ((int)HIWORD(lParam)>rect.bottom)
		    SendMessage(hWnd,WM_VSCROLL,SB_LINEDOWN,0L);

	    i=LineFromPoint(hWnd,MAKEPOINT(lParam));
	    l = JobAndPortFromLine(i);

		/* different mouse pointer if looking at a place to move to */
	    if (HIWORD(l)==iPort && (int)LOWORD(l)>0)
		{
		SetCursor(hcurPoint);
#ifndef SPOOL1
		if (i != iLine)
		    {
		    HANDLE hT;
		    server = servers[iPort];
		    hT = server->queue[iJob];
		    server->queue[iJob]=server->queue[iJob+i-iLine];
		    server->queue[iJob+i-iLine]=hT;
		    InvalidateSelection(FALSE);
		    iLine = i;
		    InvalidateSelection(2);
		    }
#else
		FrameLine(i);
#endif	/* spool 1 */
		}
	    else
		{
MoveOutside:
		SetCursor(hcurNormal);
#ifdef SPOOL1
		FrameLine(-1);
#endif
		}
	    break;

	case WM_LBUTTONUP:
	    if (!SetCapture(NULL))
		break;

	    server = servers[iPort];
	    server->pause &= ~SP_SYSTEMPAUSE;

#ifdef SPOOL1
	    FrameLine(-1);
#endif
	    SetCursor(hcurNormal);

#ifdef SPOOL1
		/* found out where to drop */
	    l = JobAndPortFromLine(LineFromPoint(hWnd,MAKEPOINT(lParam)));

		/* is it valid? */
	    if (HIWORD(l)!=iPort || (i=(int)LOWORD(l))<=0)
		break;

	    j = iJob;
	    hT = server->queue[j];
	    if (i<j)
		{
		for (; i<j; j--)
		    server->queue[j]=server->queue[j-1];
		}
	    else if (i>j)
		{
		for (; i>j; j++)
		    server->queue[j]=server->queue[j+1];
		}
	    else
		break;
	    server->queue[i]=hT;

	    iLine += i-iJob;

	    MakeScreen();

#endif	    /* spool 1 */
	    break;

#endif	    /* dragloop */

	default:
	    DefWindowProc(hWnd,msg,0,lParam);
	    break;
	}

}

/*
 *  SpoolerCommand
 *
 *  Handles WM_COMMAND messages to the main window
 */

void far pascal SpoolerCommand(hWnd, id)
HWND hWnd;
WORD id;
{
	register short i;
	JCB far * jcb;
	register SERVER * server;
	char sz[80];
#ifdef PRINT_ADMIN
	WORD rc;
#endif

	dwContext = IDH_HELPFIRST + id;

#ifdef PRINT_ADMIN
   if (fPrintExt)
   {
       rc = WNetPrintMgrCommand (hWnd, id & ~BTNSTATE);
       switch (rc) {
       case WN_CONTINUE:
       		return;
       case WN_SUCCESS:
       		break;
       default:
       		return;
       }
   }
#endif
	
	switch(id & ~BTNSTATE)
	{

#ifdef PRINT_ADMIN
	case IDM_CHANGE_MENUS:

	    rc = WNetPrintMgrChangeMenus (hWnd, &hAdminAccTable, &fNetMode);

	    // Regardless of the return code, we still want to finish
	    // the message processing, since AdminRefresh() will handle
	    // changing the internal state from Admin to User mode and
	    // vice-versa.
	    //
	    // NOTE: WE ARE GUARANTEED THAT fNetMode WILL ALWAYS BE VALID
	    //       EVEN WITH AN ERROR RETURN CODE.

	    AdminRefresh ();

	    break;
#endif


	case SHOW_QUEUE:
	case SHOW_OTHER:
	case NETWORK:
	    DoNetDialog(id);
	    break;

	case UPDATE:
            // Be cleverer about matching jobs to ports when queues get 
            // changed.  We do this on a refresh because not all 3rd-party
            // network dialogs bother to tell printman when the queues
            // get changed.  This way the user only has to hit F5.
            checkconnection(FALSE);

	    /* -1 => update all queues
             */
	    PostMessage(hWnd,SP_QUEUECHANGED,-1,0L);
#ifdef PRINT_ADMIN
	    if (fPrintExt && !fNetMode)     // If we are in admin mode then let
	    				// PM_REFRESH handle things.
	       PostMessage(hWnd, WM_COMMAND, IDM_CHANGE_MENUS, 0);
#endif
	    break;
		
	case ID_PAUSE:
	    server = servers[iPort];

	    if (wNetJobid)
		{
		i = WNetHoldJob(server->portname,wNetJobid);
		if (i != WN_SUCCESS)
		    NetError(hWnd,i);
		}
	    else if (!fWatchingQueues || !server->remotename)
		{
		server->pause |= SP_USERPAUSE;
		InvalidatePort();
		}
	    break;

	case ID_RESUME:
	    server = servers[iPort];

	    if (wNetJobid)
		{
		i = WNetReleaseJob(server->portname,wNetJobid);
		if (i != WN_SUCCESS)
		    NetError(hWnd,i);
		}
	    else if (!fWatchingQueues || !server->remotename)
		{
		servers[iPort]->pause &= ~(SP_USERPAUSE|SP_QUEUESTALL);
		InvalidatePort();
		}
	    break;

	case ID_ABORT:
	    if (iJob==-1)
		break;

	    server = servers[iPort];

	    if (wNetJobid)
		{
		i = WNetCancelJob(server->remotename,wNetJobid);
		if (i != WN_SUCCESS)
		    NetError(hWnd,i);
		break;
		}

	    if (fWatchingQueues && server->remotename)
		break;

	    server->pause |= SP_SYSTEMPAUSE;
	    jcb = (FJCB)GlobalLock(server->queue[iJob]);
	    lstrcpy(sz,jcb->jobName);
	    GlobalUnlock(server->queue[iJob]);

	    if (SpoolerError(IDS_NAME,IDS_TERMINATE, MB_ICONEXCLAMATION | MB_OKCANCEL, sz) == IDCANCEL) {
	        server->pause &= ~SP_SYSTEMPAUSE;
	    } else if (iJob) {
		// kill a waiting job
		server->pause &= ~SP_SYSTEMPAUSE;
#ifdef WINBALL
		NotifyQueueStatusChange (server->printername,
					server->portname, server->pause,
					server->jobcnt-1,
					server->queue[iJob], TRUE);
#endif
	        DeleteSpoolJob(server, server->queue[iJob]);
	    } else {
		// abort current job, this evenutally gets to DeleteSpoolJob()
#ifdef JUMBO
		if (server->bQPActive)
		    server->qpdata.bQPAbort = TRUE;
		else
#endif
	        ResetPort(server->portfn);
	        server->type = EOF;
	    }
	    break;

        case ABOUT:
	    {
	    char szTitle[80];

      	    GetWindowText(hWnd, szTitle, sizeof(szTitle));
      	    ShellAbout(hWnd, szTitle, NULL, LoadIcon(hInst, MAKEINTRESOURCE(1)));
            break;
	    }

        case EXIT:
            PostMessage(hWnd, WM_CLOSE, 0, 0L);
            break;

	case PRIORITY+0:
	case PRIORITY+1:
	case PRIORITY+2:
	    wPrio=id-PRIORITY;
	    SetWinIni(IDS_SPOOLER,IDS_PRIO,(LPSTR)(LONG)(wPrio+IDS_PHIGH));
	    SetCBTrans();
	    break;

#ifdef SWITCHBOX
	case WARN_SWITCH:
	    bWarnSwitch = !bWarnSwitch;
	    SetWinIni(IDS_SPOOLER, IDS_WARN_SWITCH, bWarnSwitch ? MAKEINTRESOURCE(IDS_YES) : MAKEINTRESOURCE(IDS_NO));
	    break;
#endif

	case ALERT_ALWAYS:
	case ALERT_FLASH:
	case ALERT_IGNORE:
		iAlertMode=id;
		SetWinIni(IDS_SPOOLER,IDS_ALERT,
		    (LPSTR)(LONG)(id-ALERT_ALWAYS+IDS_FIRSTALERT));
		break;

	case SHOW_TIME:
	     fTime=!fTime;
	     SetWinIni(IDS_SPOOLER,IDS_DISPTIME,(LPSTR)IDS_NO+fTime);
#ifdef PRINT_ADMIN
	     MakeScreenBothModes();	/* always update, even in admin mode */
#else
	     MakeScreen();
#endif
	     break;

	case SHOW_SIZE:
	     fSize=!fSize;
	     SetWinIni(IDS_SPOOLER,IDS_DISPSIZE,(LPSTR)IDS_NO+fSize);
#ifdef PRINT_ADMIN
	     MakeScreenBothModes();	/* always update, even in admin mode */
#else
	     MakeScreen();
#endif
	     break;

        case PRT_SETUP:
             PrinterSetup(hWnd, CPL_DO_PRINTER_SETUP);
             break;

        case NETWK_CONNECTIONS:
             PrinterSetup(hWnd, CPL_DO_NETPRN_SETUP);
	     SendMessage(hWnd, WM_COMMAND, UPDATE, 0L);
             break;

#ifdef JUMBO
	case IDM_QP_SETUP:
	    vQPPublishDetailedUpdate(iPort);
	    break;
#endif

	case HELP_NDEX:
	    if (!WinHelp(hWnd,szHelpFile,HELP_INDEX, 0))
		goto HelpError;
            break;

	case HELP_HELP:
	    if (!WinHelp(hWnd,NULL,HELP_HELPONHELP,0))
		goto HelpError;
            break;

	case HELP_SEARCH:
  	    if (!WinHelp(hWnd, szHelpFile, HELP_PARTIALKEY, (DWORD)(LPSTR)""))
                goto HelpError;
            break;

HelpError:

#ifdef PRINT_ADMIN
	     if (fPrintExt && !WNetPrintMgrExtHelp (MAKELONG(i,0)))
#endif
           SpoolerError(IDS_NOHELPTITLE,IDS_NOHELPMSG,MB_OK|MB_ICONEXCLAMATION,NULL);
	   break;

	default:
	     break;
	}
}

/*
 *	SpoolerResize()
 *
 *	Recalculates the dimensions and positions of everything
 */
void far pascal SpoolerResize(short State, long xyExtent)
{
    switch (LOWORD(xyExtent)/dxButton)
	{
    case 0:
    case 1:	    /* can fit only one or part of one button one line */
	SetWindowPos(hwndAbort,NULL,0,2*dyButton,0,0,SWP_NOSIZE);
	SetWindowPos(hwndResume,NULL,0,dyButton,0,0,SWP_NOSIZE);
	SetWindowPos(hwndExplain,NULL,dxButton+2,-1,LOWORD(xyExtent)-dxButton-1,3*dyButton+3,0);
	dyButtonZone = 3*dyButton;
	break;

    case 2:
	SetWindowPos(hwndResume,NULL,dxButton,0,0,0,SWP_NOSIZE);
	SetWindowPos(hwndAbort,NULL,0,dyButton,0,0,SWP_NOSIZE);
	SetWindowPos(hwndExplain,NULL,-1,2*dyButton,LOWORD(xyExtent)+2,dyButton+2,0);
	dyButtonZone = 3*dyButton;
	break;

    case 3:
    case 4:
	SetWindowPos(hwndResume,NULL,dxButton,0,0,0,SWP_NOSIZE);
	SetWindowPos(hwndAbort,NULL,2*dxButton,0,0,0,SWP_NOSIZE);
	SetWindowPos(hwndExplain,NULL,-1,dyButton,LOWORD(xyExtent)+2,dyButton+2,0);
	dyButtonZone = 2*dyButton;
	break;

    default:
	SetWindowPos(hwndResume,NULL,dxButton,0,0,0,SWP_NOSIZE);
	SetWindowPos(hwndAbort,NULL,2*dxButton,0,0,0,SWP_NOSIZE);
#ifdef JAPAN
	// [yutakan:05/22/91] 
	// 	In JAPAN, especialy when using 'CANON LBP'driver, Explain string can 
	//	be wrap into 3 lines. So we have to prepare 3 lines height for Explain 
	//	Window.
	SetWindowPos(hwndExplain,NULL,3*dxButton+2,-1,LOWORD(xyExtent)-3*dxButton,dyButton+3+dyChar,0);
	dyButtonZone = dyButton+dyChar;
#else
	SetWindowPos(hwndExplain,NULL,3*dxButton+2,-1,LOWORD(xyExtent)-3*dxButton,dyButton+3,0);
	dyButtonZone = dyButton;
#endif
	break;
	}

    dyButtonZone+=3;

    cClientLines = (HIWORD(xyExtent)-dyButtonZone)/dyChar;

    InvalidateRect(hWnd,NULL,FALSE);

#ifdef PRINT_ADMIN
    if (fNetMode) {
	CacheView (iFirstLine);
	if (iLine - iFirstLine >= cClientLines)
	    iLine = iFirstLine + cClientLines - 1;
	MakeScreenBothModes ();
    }
    else
#endif
    MakeScreen();
}


void far pascal TryAutoShutdown()
{
#ifndef JUMBO
    if (fCloseSpooler && IsIconic(hWnd) && hWnd != GetActiveWindow())
	PostMessage(hWnd, WM_CLOSE, 0, 0L);
#else
    bRetryAutoShutdown = FALSE;
    if (fCloseSpooler && IsIconic(hWnd) && hWnd != GetActiveWindow()) {
	if (bQPTryTermAll())
	    PostMessage(hWnd, WM_CLOSE, 0, 0L);
	else
	    bRetryAutoShutdown = TRUE;
    }
#endif
}


int FAR PASCAL OkToClose(unsigned flag)
{
	short i;
	char buf[MAX_PROF_LEN];
	char buf2[NAME_LEN];

	for (i = 0; i < MAXPORT; i++)
	    if (servers[i] && servers[i]->jobcnt) {
		LoadString(hInst, IDS_TERMALL, buf, MAX_PROF_LEN);
		LoadString(hInst, IDS_NAME, buf2, NAME_LEN);
		if (MessageBox(hWnd, buf, buf2, flag | MB_ICONEXCLAMATION | MB_OKCANCEL) != MB_OKCANCEL)
		    return FALSE;
		break;
	    }

#ifdef JUMBO
	/* For JUMBO, it is possible for the print manager to finish
	 * sending data but the queue processor has not completed
	 * sending it to the device.  Report a similar "terminate?"
	 * message if the queue processor is still busy (and the user
	 * has not already cancelled from the above dialog box).
	 */
	if ((i >= MAXPORT) && !bQPTryTermAll()) {
	    LoadString(hInst, IDS_QPTERMALL, buf, MAX_PROF_LEN);
	    LoadString(hInst, IDS_NAME, buf2, NAME_LEN);
	    if (MessageBox(hWnd, buf, buf2, flag |
		MB_ICONEXCLAMATION | MB_OKCANCEL) != IDOK) {
		return FALSE;
	    }
	}
#endif

	UnwatchAllQueues();

	fSuicide = TRUE;

	for (i = 0; i < MAXPORT; i++) {

	    if (!servers[i])
	        continue;

#ifndef JUMBO
	    if (servers[i]->portfn > 0) {
		ResetPort(servers[i]->portfn);
		ClosePort(servers[i]->portfn);
		servers[i]->portfn = SPP_RETRY;
	    }
#endif

	    if (servers[i]->valid & SRV_JCBLOCKED)
		GlobalUnlock(servers[i]->hJCB);

	    while (servers[i]->jobcnt)
#ifdef WINBALL
	    {
		NotifyQueueStatusChange (servers[i]->printername,
					servers[i]->portname,
					servers[i]->pause,
					servers[i]->jobcnt-1,
					servers[i]->queue[servers[i]->jobcnt-1],
					TRUE);
#endif
		DeleteSpoolJob(servers[i], servers[i]->queue[servers[i]->jobcnt - 1]);
#ifdef WINBALL
	    }
#endif
#ifdef JUMBO
	    if (servers[i]->bQPActive) {
		servers[i]->qpdata.bQPAbort = TRUE;
		bQPTerminate(&servers[i]->qpdata);
		servers[i]->bQPActive = FALSE;
	    }
#endif
	}
	return TRUE;
}


/*
 *	SetWinIni
 *	sets a profile string after pulling stuff out of the stringtables
 */
VOID FAR PASCAL SetWinIni(short iSection, short iVariable, LPSTR lpText)
{
	char szSection[CCHWININI];
	char szVariable[CCHWININI];
	char szText[CCHWININI];

	LoadString(hInst,iSection,szSection,CCHWININI);
	LoadString(hInst,iVariable,szVariable,CCHWININI);
	if (!HIWORD(lpText)) {
	    LoadString(hInst,LOWORD(lpText),szText,CCHWININI);
	    lpText=szText;
	}

	WriteProfileString(szSection,szVariable,lpText);
}


/*
 *	CatWord
 *
 *	Adds an integer to the end of a string
 */
void near pascal CatWord(LPSTR lpch, WORD i)
{

    LPSTR lpch2;
    char chT;

	/* point at the end of the string */
    while (*lpch)
	lpch++;

	/* remember where number starts */
    lpch2=lpch;

	/* stick in characters */
    do {
	*lpch++ = (char)(i%10) + '0';
	i /= 10;
	} while (i);

	/* null terminate */
    *lpch=0;

	/* reverse characters in number */
    while (lpch2<lpch)
	{
	chT=*--lpch;
	*lpch=*lpch2;
	*lpch2++=chT;
	}
}

/*
 *	BuildTime
 *
 *	Adds a time and a date to the end of a string.
 *	Format of date/time is time in low order word, date in high order,
 *	in DOS file-time format
 *
 *	References the tf time format structure for intl settings.
 */
int far pascal BuildTime(LPSTR lpch, LONG ltime)
{
    WORD hours,minutes,day,month,year;
    int id;
    int offset=0;
    int cch;

	/* ltime in DOS file time format */
    minutes = 63 & (LOWORD(ltime)>>5);
    hours = 31 & (LOWORD(ltime)>>11);
    day = 31 & HIWORD(ltime);
    month = 15 & (HIWORD(ltime)>>5);
    year = (127 & (HIWORD(ltime)>>9)) + 1980;

	/* add the time */
    if (tf.iTime)
	id=IDS_TIME24;
    else
	{
	if (hours%12)
	    id=IDS_TIME12;
	else
	    id=IDS_TIME12B;
	if (hours>12)
	    offset=12;
	}

    if (minutes<10)
	id++;

    cch=BuildLine((LPSTR)(DWORD)id,lpch,
	(LPSTR)MAKELONG((hours-offset),0),
	tf.sTime,
	(LPSTR)MAKELONG(minutes,0),
	hours>11&&!tf.iTime ? tf.s2359 : tf.s1159 );

	/* add the date */
    cch+=BuildLine((LPSTR)(DWORD)(IDS_MDY+tf.iDate), lpch+cch,
	(LPSTR)MAKELONG(month,0),
	(LPSTR)MAKELONG(day,0),
	(LPSTR)MAKELONG(year,0),
	tf.sDate);

    return cch;
}

/*
 *	BuildLine()
 *
 *	Constructs a line with three replaceable parameters
 *
 */
WORD far pascal BuildLine(LPSTR lpFmt, LPSTR lpLine, LPSTR lpp1, LPSTR lpp2, LPSTR lpp3, LPSTR lpp4)
{
    char szFmt[300];
    LPSTR lp1;
    LPSTR lp2;
    LPSTR lp3;

    if (!HIWORD(lpFmt))
	{
        LoadString(hInst,LOWORD(lpFmt),szFmt,sizeof(szFmt));
	lpFmt=szFmt;
	}

    lp1=lpFmt, lp2=lpLine;

    while (*lp1)
	{
	if (*lp1=='%')
	    switch (*++lp1)
		{
	    case 0:
		continue;		/* breaks all the way out */

	    case '%':
		*lp2++='%'; break;

	    case '1':
	    case '2':
	    case '3':
	    case '4':
		lp3 = *((LPSTR*)&lpp1-(int)(*lp1-'1'));

		*lp2=0;
		switch (HIWORD(lp3))
		    {
		case 0:
		    CatWord(lp2,LOWORD(lp3));
		    break;

		case 1:
				/* '50' is a little random, but... */
		    LoadString(hInst,LOWORD(lp3),lp2,50);
		    break;

		default:
		    lstrcat(lp2,lp3);
		    }

		/* leave lp2 pointing at the zero terminator */
		while (*lp2)
		    lp2++;

		break;

	    default:
		*lp2++=*lp1;
		break;
		}
	else
	    *lp2++=*lp1;

	lp1++;

	}
    *lp2=0;
    return lp2-lpLine;
}


int far pascal SpoolerError(short caption_id, short msg_id, short flag, LPSTR name)
{
        HWND    hwndParent;
	char	buf1[80], buf3[300];

        if (!hWnd || (IsIconic(hWnd) && hWnd != GetActiveWindow()))
            hwndParent = NULL;
	else
	    hwndParent=hWnd;

	LoadString(hInst, caption_id, buf1, sizeof(buf1));

	BuildLine((LPSTR)(LONG)msg_id, buf3, name, NULL, NULL, NULL);

        return MessageBox(hwndParent, buf3, buf1, flag);
}


#ifdef PRINT_ADMIN
/*
	Validate a double click.

	This function will return TRUE if the double click occurred
	on a valid line of data in the display window.  It will return
	FALSE if a blank line was clicked, or the double click occurred
	on any other protion of the print manager's window.
*/
BOOL far pascal ValidDblClick(HWND hWnd, LONG lParam)
{
    int nMouse;
    long lMouseLine;
    long lSelectLine;

    nMouse = LineFromPoint(hWnd,MAKEPOINT(lParam));

    if (nMouse < 0)
       return (FALSE);

    lSelectLine = JobAndPortFromLine(iLine);
    lMouseLine  = JobAndPortFromLine(nMouse);

    if (lSelectLine == -1L || lMouseLine == -1L)
      return (FALSE);

    if (lSelectLine == lMouseLine)
       return (TRUE);
    else
       return (FALSE);
}
#endif
