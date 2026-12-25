/*----------------------------------------------------------------------------*\
|   qa.c - A template for a Windows application 			       |
|                                                                              |
|   Usage:                                                                     |
|	To make a quick windows application, modify the following files        |
|	    QA.C	    - App source code				       |
|	    MAKEFILE	    - App makefile (unix make, none of this dos crap)  |
|	    QA.H	    - App constants				       |
|	    QA.DEF	    - App exported functions and module name	       |
|	    QA.RC	    - App resources, DLG boxes, ...		       |
|	    QA.ICO	    - App icon					       |
|                                                                              |
|   History:                                                                   |
|	01/01/88 toddla     Created					       |
|                                                                              |
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
|                                                                              |
|   g e n e r a l   c o n s t a n t s                                          |
|                                                                              |
\*----------------------------------------------------------------------------*/

#define MAXSTRING   80
#define PRO_TEXT "Text" 	    /* Profile sting to search for in win.ini */
#define DEF_TEXT "Quick app!!"	    /* default value */

/*----------------------------------------------------------------------------*\
|                                                                              |
|   i n c l u d e   f i l e s                                                  |
|                                                                              |
\*----------------------------------------------------------------------------*/

#include <winenv.h>
#include <dlgopen.h>
#include "qa.h"
#include "rtf.h"

/*----------------------------------------------------------------------------*\
|                                                                              |
|   g l o b a l   v a r i a b l e s                                            |
|                                                                              |
\*----------------------------------------------------------------------------*/
static	char	acAppName[]="QA";
static	char	acText[MAXSTRING];

static	HANDLE	ghInst;
static	HWND	hwndApp;


/*----------------------------------------------------------------------------*\
|                                                                              |
|   f u n c t i o n   d e f i n i t i o n s                                    |
|                                                                              |
\*----------------------------------------------------------------------------*/

LONG FAR PASCAL AppWndProc (HWND hwnd, unsigned uiMessage, WORD wParam, LONG lParam);
void error(char *str);
HANDLE PUBLIC hread (LPSTR szFile, HANDLE h);

/*----------------------------------------------------------------------------*\
|   AppAbout( hDlg, uiMessage, wParam, lParam ) 			       |
|									       |
|   Description:							       |
|	This function handles messages belonging to the "About" dialog box.    |
|	The only message that it looks for is WM_COMMAND, indicating the use   |
|	has pressed the "OK" button.  When this happens, it takes down	       |
|	the dialog box. 						       |
|									       |
|   Arguments:								       |
|	hDlg		window handle of about dialog window		       |
|	uiMessage	message number					       |
|	wParam		message-dependent				       |
|	lParam		message-dependent				       |
|									       |
|   Returns:								       |
|	TRUE if message has been processed, else FALSE			       |
|									       |
\*----------------------------------------------------------------------------*/
BOOL FAR PASCAL AppAbout( hDlg, uiMessage, wParam, lParam )
    HWND     hDlg;
    unsigned uiMessage;
    WORD     wParam;
    long     lParam;
{
    switch (uiMessage) {
	case WM_COMMAND:
	    if (wParam == IDOK) EndDialog(hDlg,TRUE);
	    break;

	case WM_INITDIALOG:
	    return TRUE;
    }
    return FALSE;
}

/*----------------------------------------------------------------------------*\
|   fnTextDlg (hDlg, uiMessage, wParam, lParam) 			       |
|									       |
|   Description:							       |
|									       |
|   Arguments:								       |
|	hDlg		window handle of dialog window			       |
|	uiMessage	message number					       |
|	wParam		message-dependent				       |
|	lParam		message-dependent				       |
|									       |
|   Returns:								       |
|	TRUE if message has been processed, else FALSE			       |
|									       |
\*----------------------------------------------------------------------------*/
BOOL FAR PASCAL fnTextDlg( hDlg, uiMessage, wParam, lParam )
    HWND     hDlg;
    unsigned uiMessage;
    WORD     wParam;
    long     lParam;
{
    switch (uiMessage) {
	case WM_COMMAND:
	    switch (wParam) {
		case IDOK:
		     GetDlgItemText (hDlg,ID_EDIT,acText,MAXSTRING);
		     /* fall through to cancel */
		case IDCANCEL:
		    EndDialog(hDlg,TRUE);
	    }
	    break;

	case WM_INITDIALOG:
	    SetDlgItemText (hDlg,ID_EDIT,acText);
	    return TRUE;
    }
    return FALSE;
}

/*----------------------------------------------------------------------------*\
|   GetProfile()							       |
|                                                                              |
|   Description:                                                               |
|	Reads the options from WIN.INI					       |
|                                                                              |
|   Arguments:                                                                 |
|                                                                              |
|   Returns:                                                                   |
|	TRUE if successfull, FALSE otherwise				       |
\*----------------------------------------------------------------------------*/
BOOL GetProfile()
{
    GetProfileString(acAppName,PRO_TEXT,DEF_TEXT,acText,MAXSTRING);
    return TRUE;
}

/*----------------------------------------------------------------------------*\
|   PutProfile()							       |
|                                                                              |
|   Description:                                                               |
|	Writes the current options to WIN.INI				       |
|									       |
|   Arguments:                                                                 |
|                                                                              |
|   Returns:                                                                   |
|	TRUE if successfull, FALSE otherwise				       |
\*----------------------------------------------------------------------------*/
BOOL PutProfile()
{
    WriteProfileString(acAppName,PRO_TEXT,acText);
    return TRUE;
}

/*----------------------------------------------------------------------------*\
|   AppInit( hInst, hPrev)						       |
|									       |
|   Description:							       |
|	This is called when the application is first loaded into	       |
|	memory.  It performs all initialization that doesn't need to be done   |
|	once per instance.						       |
|									       |
|   Arguments:								       |
|	hInstance	instance handle of current instance		       |
|	hPrev		instance handle of previous instance		       |
|									       |
|   Returns:								       |
|	TRUE if successful, FALSE if not				       |
|									       |
\*----------------------------------------------------------------------------*/
BOOL AppInit(hInst,hPrev, fpcCmdLine, iCmdShow)
    HANDLE  hInst;
    HANDLE  hPrev;
    LPSTR   fpcCmdLine;
    int     iCmdShow;
{
    WNDCLASS rClass;
    int dx,dy;

    GetProfile();	/* get our state from WIN.INI */
    if (!hPrev) {
	/*
	 *  Register a class for the main application window
	 */
	rClass.hCursor	      = LoadCursor(NULL,IDC_ARROW);
	rClass.hIcon	      = LoadIcon(hInst,"AppIcon");
	rClass.lpszMenuName   = "AppMenu";
	rClass.lpszClassName  = acAppName;
	rClass.hbrBackground  = (HBRUSH)COLOR_WINDOW + 1;
	rClass.hInstance      = hInst;
	rClass.style	      = CS_BYTEALIGNCLIENT | CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS;
	rClass.lpfnWndProc    = AppWndProc;
	rClass.cbWndExtra     = 0;
	rClass.cbClsExtra     = 0;

	if (!RegisterClass(&rClass))
	    return FALSE;
    }

    dx = GetSystemMetrics (SM_CXSCREEN);
    dy = GetSystemMetrics (SM_CYSCREEN);

    if (!rtfInit(hInst,hPrev))
	return FALSE;

    hwndApp = CreateWindow (acAppName,acAppName,
			    WS_OVERLAPPEDWINDOW,
			    CW_USEDEFAULT, 0,dx/2,dy/2,
                            (HWND)NULL,        /* no parent */
                            (HMENU)NULL,       /* use class menu */
			    (HANDLE)hInst,     /* handle to window instance */
                            (LPSTR)NULL        /* no params to pass on */
                           );
    ShowWindow (hwndApp,iCmdShow);

    return TRUE;
}

/*----------------------------------------------------------------------------*\
|   WinMain( hInst, hPrev, lpszCmdLine, cmdShow )			       |
|                                                                              |
|   Description:                                                               |
|       The main procedure for the App.  After initializing, it just goes      |
|       into a message-processing loop until it gets a WM_QUIT message         |
|       (meaning the app was closed).                                          |
|                                                                              |
|   Arguments:                                                                 |
|	hInst		instance handle of this instance of the app	       |
|	hPrev		instance handle of previous instance, NULL if first    |
|       lpszCmdLine     ->null-terminated command line                         |
|       cmdShow         specifies how the window is initially displayed        |
|                                                                              |
|   Returns:                                                                   |
|       The exit code as specified in the WM_QUIT message.                     |
|                                                                              |
\*----------------------------------------------------------------------------*/
int PASCAL WinMain( hInst, hPrev, fpcCmdLine, iCmdShow )
    HANDLE  hInst, hPrev;
    LPSTR   fpcCmdLine;
    int     iCmdShow;
{
    MSG     rMsg;

    /* Save instance handle for DialogBoxs */
    ghInst = hInst;

    /* Call initialization procedure */
    if (!AppInit(hInst,hPrev,fpcCmdLine,iCmdShow))
        return FALSE;

    /*
     * Polling messages from event queue
     */

    while (GetMessage(&rMsg,NULL,0,0))	{
	TranslateMessage(&rMsg);
	DispatchMessage(&rMsg);
    }

    return((int)rMsg.wParam);
}

/*----------------------------------------------------------------------------*\
|   AppPaint(hwnd, hdc) 						       |
|                                                                              |
|   Description:                                                               |
|       The paint function.  Right now this does nothing.                      |
|                                                                              |
|   Arguments:								       |
|	hwnd		 window painting into				       |
|	hdc		 display context to paint to			       |
|                                                                              |
|   Returns:                                                                   |
|       nothing                                                                |
|                                                                              |
\*----------------------------------------------------------------------------*/
AppPaint (HWND hwnd, HDC hdc)
{
    RECT  rc;
    int   x,y;
    DWORD dw;
    LPSTR lpRtf;

    SetTextColor (hdc,GetSysColor(COLOR_WINDOWTEXT));
    SetBkColor	 (hdc,GetSysColor(COLOR_WINDOW));
    GetClientRect (hwnd,&rc);

    return TRUE;
}

/*----------------------------------------------------------------------------*\
|                                                                              |
|   w i n d o w   p r o c s                                                    |
|                                                                              |
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
|   AppWndProc( hwnd, uiMessage, wParam, lParam )			       |
|                                                                              |
|   Description:                                                               |
|       The window proc for the app's main (tiled) window.  This processes all |
|       of the parent window's messages.                                       |
|                                                                              |
|   Arguments:                                                                 |
|	hwnd		window handle for the window			       |
|       uiMessage       message number                                         |
|       wParam          message-dependent                                      |
|       lParam          message-dependent                                      |
|                                                                              |
|   Returns:                                                                   |
|       0 if processed, nonzero if ignored                                     |
|                                                                              |
\*----------------------------------------------------------------------------*/
LONG FAR PASCAL AppWndProc (hwnd, uiMessage, wParam, lParam)
    HWND     hwnd;
    unsigned uiMessage;
    WORD     wParam;
    long     lParam;
{
    FARPROC	fpfn;
    HANDLE	h;
    LPSTR	lpch;
    PAINTSTRUCT rPS;
    HWND	hwndRtf;
    RECT	rc;

    switch (uiMessage) {
	case WM_COMMAND:
	    switch (wParam) {
		case MENU_ABOUT:
		    fpfn = MakeProcInstance((FARPROC)AppAbout,ghInst);
		    DialogBox(ghInst,MAKEINTRESOURCE(ABOUTBOX),hwnd,fpfn);
		    FreeProcInstance (fpfn);
		    break;

		case MENU_TEXT:
		    fpfn = MakeProcInstance((FARPROC)fnTextDlg,ghInst);
		    DialogBox(ghInst,MAKEINTRESOURCE(TEXTDLG),hwnd,fpfn);
		    FreeProcInstance (fpfn);
		    InvalidateRect (hwnd,NULL,TRUE);
		    break;

		case MENU_EXIT:
		    PostMessage (hwnd,WM_SYSCOMMAND,SC_CLOSE,0L);
		    break;

		case MENU_EMPTY:
		    if (OpenClipboard(hwnd)) {
			EmptyClipboard();
			CloseClipboard();
		    }
		    break;

		case MENU_OPEN:
		    {
			char ach[128];
			int fh;
			ach[0] = 0;

			fh = DlgOpenFile (
			       hwnd,"open rtf",
			       OF_OPEN | OF_READ | OF_EXIST | OF_MUSTEXIST,
			       "*.rtf",
			       sizeof(ach),ach
			     );

			if (fh > 0 && (hwndRtf = GetWindow(hwnd,GW_CHILD)))
			{
			    h = hread(ach,NULL);

			    if (h)
			    {
				SendMessage(hwndRtf,RTF_SETHANDLE,h,0L);
#if 0
				lpch = GlobalLock(h);
				SetWindowText(hwndRtf,lpch);
				GlobalUnlock(h);
				GlobalFree(h);
#endif
			    }
			}
		    }
		    break;
	    }
	    return 0L;

#ifdef DEBUG
	case WM_CHAR:
	    if (wParam == ' ' && (GetKeyState(VK_CONTROL) < 0))
		fDebug ^= 1;
	    break;
#endif

	case WM_LBUTTONDBLCLK:
	    WinPrintf("Test %s %Fs %d,%d\n","NEAR String",(LPSTR)"FAR String",lParam);
	    break;

	case WM_CREATE:
	    hwndRtf = CreateWindow ("rtf","{\\b\\fs48 RTF Control}",
		    WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_BORDER,
		    0,0,0,0,hwnd,NULL,GetWindowWord(hwnd,GWW_HINSTANCE),NULL);
	    break;

	case WM_DESTROY:
	    PostQuitMessage(0);
	    break;

	case WM_CLOSE:
	    break;

	case WM_PAINT:
	    BeginPaint(hwnd,&rPS);
	    AppPaint (hwnd,rPS.hdc);
	    EndPaint(hwnd,&rPS);
	    return 0L;

	case WM_SIZE:
	    hwndRtf = GetWindow(hwnd,GW_CHILD);
	    if (hwndRtf)
	    {
		GetClientRect (hwnd,&rc);
		MoveWindow (hwndRtf,10,10,rc.right-20,rc.bottom-20,TRUE);
	    }
	    break;
    }
    return DefWindowProc(hwnd,uiMessage,wParam,lParam);
}

void error (char *str)
{
    MessageBox(NULL,str,"QA - ERROR",MB_OK|MB_ICONEXCLAMATION);
}

HANDLE PUBLIC hread (LPSTR szFile, HANDLE h)
{
    int    fh;
    LPSTR  pch;
    LONG   len;
    WORD   cb;
    OFSTRUCT rOF;
    HCURSOR  hcur;

    fh = OpenFile(szFile,&rOF,OF_READ);
    if (fh == -1)
	return NULL;

    hcur = SetCursor(LoadCursor(NULL,IDC_WAIT));

    len = _llseek(fh,0L,SEEK_END);
    _llseek(fh,0L,SEEK_SET);

    if (h)
	h = GlobalReAlloc(h,len+1,0);
    else
	h = GlobalAlloc(GHND,len+1);

    WinAssert(h);
    pch = GlobalLock(h);
    WinAssert(pch);
    cb = _lread(fh,pch,(WORD)len);
    pch[cb] = 0;
    GlobalUnlock(h);

    _lclose(fh);

    SetCursor(hcur);
    return h;
}
