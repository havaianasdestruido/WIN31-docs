/*
 *  SysEdit.C
 *
 *  System Configuration Editor
 */

#define WIN31
#include "sysedit.h"

#define USESHELLABOUT 1

/*
 * declaration of global variables used in this module or commonly among
 * more than one module (declared extern in multipad.h
 */
HANDLE hInst;			    /* instance handle */
HANDLE hAccel;			    /* main accelerator resource */

HWND hwndFrame=NULL;		    /* handle of main window */
HWND hwndMDIClient=NULL;	    /* handle of MDI client */
HWND hwndActive=NULL;		    /* handle of currently activated child */
HWND hwndActiveEdit=NULL;	    /* handle of edit control */

LONG styleDefault = WS_MAXIMIZE;    /* default style bits for child windows  */
				    /* the first window is created maximized */
				    /* to resemble Notepad.  Later children  */
				    /* are normal windows.		     */

LPSTR lpMenu=IDMULTIPAD;	    /* contains the resource id of the current
				     * frame menu
				     */

char szError[160];                  /* Used in MPError */
char szErrorFmt[128];

extern int fReverse;

/* forward declaration of helper functions in this module
 */
VOID NEAR PASCAL InitializeMenu(HANDLE);
VOID NEAR PASCAL CommandHandler(HWND,WORD);
//VOID NEAR PASCAL SetWrap(HWND,BOOL);
BOOL NEAR PASCAL QueryCloseAllChildren( VOID );
int NEAR PASCAL QueryCloseChild(HWND);
void FAR Search(char *szSearch);

extern int FAR PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon);

/*
 *  WinMain
 *
 *  Main function of application.  Recieves control fromt the startup code,
 *  calls some initialization stuff, and then enters the main message loop.
 */

int NEAR PASCAL WinMain(HANDLE hInstance, HANDLE hPrevious, LPSTR lpCmdLine,
    int nCmdShow)
    {

    MSG msg;
    VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL) = NULL;

    hInst=hInstance;

    /* first instance of app? register window classes */
    if (!hPrevious)
	{
	if (!InitializeApplication())
	    return 0;
	}
    else
        {
          HWND lastActive;

          GetInstanceData(hPrevious, (NPSTR)&hwndFrame, sizeof(HANDLE));
          lastActive = GetLastActivePopup(hwndFrame);

      SetWindowPos(hwndFrame, 0, 0, 0, 0, 0,
                                     SWP_NOSIZE | SWP_NOMOVE | SWP_SHOWWINDOW);
      if (IsIconic(hwndFrame))
          ShowWindow(hwndFrame, SW_RESTORE);
      else
          SetActiveWindow(lastActive);

          return(0);
        }

    if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),
	  "RegisterPenApp"))
	(*lpfnRegisterPenApp)(1, TRUE);

    /* create the frame and do other initialization */
    if (!InitializeInstance(lpCmdLine,nCmdShow))
	goto UnregisterPenApp;

    /* main message loop */
    while (GetMessage(&msg,NULL,0,0))
	{
	/* if a keyboard message is for the MDI stuff, let the MDI client
	 * take care of it.  Otherwise, check to see if it's a normal
	 * accel key (like F3=find next).  Otherwise, just handle the
	 * message normally
	 */
	if (!TranslateMDISysAccel(hwndMDIClient,&msg)
	    && !TranslateAccelerator(hwndFrame,hAccel,&msg))
	    {
	    TranslateMessage(&msg);
	    DispatchMessage(&msg);
	    }
	}

UnregisterPenApp:
    if (lpfnRegisterPenApp)
	(*lpfnRegisterPenApp)(1, FALSE);

    return 0;

    }

/*
 *  Multi-Pad Frame Window Proc
 *
 *  window function for the "frame window," which controls the app menu
 *  and contains the MDI client window as a child window filling its
 *  client area
 */
LONG FAR PASCAL MPFrameWndProc(
    register HWND hwnd,
    WORD msg,
    register WORD wParam,
    LONG lParam)
{
    switch (msg)
	{
    case WM_CREATE:
	{
	CLIENTCREATESTRUCT ccs;
	HDC hdc;

	/* find window menu where children will be listed
	 */
	ccs.hWindowMenu = GetSubMenu(GetMenu(hwnd),WINDOWMENU);
	ccs.idFirstChild = IDM_WINDOWCHILD;

	/* create the MDI client filling the client area */
	hwndMDIClient = CreateWindow(
	    "mdiclient",
	    NULL,
	    WS_CHILD|WS_CLIPCHILDREN|WS_VSCROLL|WS_HSCROLL,
	    CW_USEDEFAULT,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            CW_USEDEFAULT,			/* WM_SIZE will set correct size */
	    hwnd,
	    0xCAC,
	    hInst,
	    (LPSTR)&ccs
	    );

	ShowWindow(hwndMDIClient,SW_SHOW);

	/* Check if printer can be initialized */
	if (hdc = GetPrinterDC ()){
		DeleteDC (hdc);
	}

	break;
    }

    /* set up the menu state... */
    case WM_INITMENU:
	InitializeMenu((HMENU)wParam);
	break;

    /*	If control panel changes default printer characteristics,
     *	reinitialize our printer information...
     */
    case WM_WININICHANGE:
    case WM_DEVMODECHANGE:{
	HDC hdc;

	if (hdc=GetPrinterDC())
	    DeleteDC(hdc);
	break;
    }

    /*	menu selection or accelerator key.
     */
    case WM_COMMAND:
	CommandHandler(hwnd,wParam);
	break;

    /* don't close if any children cancel the operation
     */
    case WM_CLOSE:
	if (!QueryCloseAllChildren())
	    break;

	/* destroy everything */
	DestroyWindow(hwnd);
	break;

    /*	Before session ends, check that all files are saved
     */
    case WM_QUERYENDSESSION:
	return QueryCloseAllChildren();

    /* exit app when frame goes away
     */
    case WM_DESTROY:
	PostQuitMessage(0);
	break;

    default:
	/*  use DefFrameProc() instead of DefWindowProc() since there are some
	 *  things that have to be handled differently because of MDI
	 */
	return DefFrameProc(hwnd,hwndMDIClient,msg,wParam,lParam);
	}
    return 0;
}



/*
 *  Multi-Pad MDI Window Proc
 *
 *  This is the window function for the individual document windows, each of
 *  which contains one "note."	These windows each contain one multi-line edit
 *  control filling their client area.	Using a multi-line edit control
 *  relieves the application of considerable effort in providing simple text
 *  editting.
 */

LONG FAR PASCAL MPMDIChildWndProc
    (
    register HWND hwnd,
    WORD msg,
    register WORD wParam,
    LONG lParam
    )

{
    HWND hwndEdit;

    switch (msg)
	{
    case WM_CREATE:
	/* create an edit control
	 */
	hwndEdit=CreateWindow("edit",NULL,
	    WS_CHILD|WS_HSCROLL|WS_MAXIMIZE|WS_VISIBLE|WS_VSCROLL|ES_AUTOHSCROLL|ES_AUTOVSCROLL|ES_MULTILINE,
	    0,0,CW_USEDEFAULT,CW_USEDEFAULT,
	    hwnd,ID_EDIT,hInst,NULL);

	/* remember the window handle and initialize stuff
	 */
	SetWindowWord(hwnd,GWW_HWNDEDIT,(WORD)hwndEdit);
	SetWindowWord(hwnd,GWW_CHANGED,FALSE);
	SetWindowWord(hwnd,GWW_WORDWRAP,FALSE);
	SetWindowWord(hwnd,GWW_UNTITLED,TRUE);
    SetFocus (hwndEdit);
	break;

    /* if we're activating this child, remember it
     */
    case WM_MDIACTIVATE:
	if (wParam)
	    {
	    hwndActive=hwnd;
	    hwndActiveEdit=(HWND)GetWindowWord(hwnd,GWW_HWNDEDIT);
	    }
	else
	    {
	    hwndActive=NULL;
	    hwndActiveEdit=NULL;
	    }
	break;

    /* is it ok to close this child, they ask?
     */
    case WM_QUERYENDSESSION:
	return !QueryCloseChild(hwnd);

    /* if its OK to close the child, do so, else ignore
     */
    case WM_CLOSE:
	if (QueryCloseChild(hwnd))
	    goto CallDCP;
	else
	    break;

    /* on create or resize, resize the edit control.
     */
    case WM_SIZE:
	{
	RECT rc;

	hwndEdit=GetWindowWord(hwnd,GWW_HWNDEDIT);
	GetClientRect(hwnd,&rc);
	MoveWindow(hwndEdit,rc.left,rc.top,rc.right-rc.left,
	    rc.bottom-rc.top,TRUE);
	goto CallDCP;
	}

    /* set focus to the edit control whenever we get it */
    case WM_SETFOCUS:
	SetFocus(GetWindowWord(hwnd,GWW_HWNDEDIT));
	break;

    case WM_COMMAND:
	switch (wParam)
	    {

	/* edit control's been changed, remember to ask for a save */
	case ID_EDIT:
	    switch (HIWORD(lParam))
		{
	    case EN_CHANGE:
		SetWindowWord(hwnd,GWW_CHANGED,TRUE);
		break;

	    case EN_ERRSPACE:
		MessageBeep(0);
		break;

	    default:
		goto CallDCP;
		}
	    break;

	/* save the contents of the edit control */
	case IDM_FILESAVE:
	    if (GetWindowWord(hwnd,GWW_UNTITLED))
		if (!ChangeFile(hwnd))
		    break;
	    SaveFile(hwnd);
	    SetWindowWord(hwnd,GWW_CHANGED,FALSE);
	    break;
#if 0
	/* set the wrap state, or report it */
	case IDM_EDITWRAP:
	    {
	    int fWrap = GetWindowWord(hwnd,GWW_WORDWRAP);

	    /* if lParam non-zero, toggle it */
	    if (LOWORD(lParam))
		{
		fWrap=!fWrap;
		SetWrap(hwnd,fWrap);
		}

	    /* return wrap state */
	    return fWrap;
	    }
#endif
	default:
	    goto CallDCP;
	    }
	break;

    default:
CallDCP:
	/* again, since the MDI default behaviour is a little different,
	 * call DefMDIChildProc instead of DefWindowProc()
	 */
	return DefMDIChildProc(hwnd,msg,wParam,lParam);
	}
    return FALSE;
}


#if USESHELLABOUT
#else
/*
 *  AboutDlgProc
 *
 *  Dialog function for the ubiquitous ABOUT box
 */
BOOL FAR PASCAL AboutDlgProc(
    HWND hwnd,
    register WORD msg,
    register WORD wParam,
    LONG lParam)
{
    switch (msg)
	{
    /* nothing to initialize */
    case WM_INITDIALOG:
	break;

    case WM_COMMAND:
	switch (wParam)
	    {	    /* go away */
	case IDOK:
	case IDCANCEL:
	    EndDialog(hwnd,0);
	    break;
	default:
	    return FALSE;
	    }
	break;

    default:
	return FALSE;
	}

    return TRUE;
}
#endif /* USESHELLABOUT */

/*
 *  InitializeMenu
 *
 *  Setups greying, enabling and checking of main menu items based
 *  on the app's state
 */
VOID NEAR PASCAL InitializeMenu(register HANDLE hmenu)
{
    register WORD status;
    int i;
    long l;

    /* is there any active child to talk to? */
    if (hwndActiveEdit)
	{
	/* set the undo selection */
	if (SendMessage(hwndActiveEdit,EM_CANUNDO,0,0L))
	    status=MF_ENABLED;
	else
	    status=MF_GRAYED;
	EnableMenuItem(hmenu,IDM_EDITUNDO,status);

	/* if non-empty selection, allow cut/copy/clear */
	l = SendMessage(hwndActiveEdit,EM_GETSEL,0,0L);
	status = (HIWORD(l)==LOWORD(l)) ? MF_GRAYED : MF_ENABLED;
	EnableMenuItem(hmenu,IDM_EDITCUT,status);
	EnableMenuItem(hmenu,IDM_EDITCOPY,status);
	EnableMenuItem(hmenu,IDM_EDITCLEAR,status);

	/* if the clipboard contains some CF_TEXT data, allow paste */
	status=MF_GRAYED;
	if (OpenClipboard(hwndFrame))
	    {
	    int wFmt=0;

	    while (wFmt = EnumClipboardFormats(wFmt))
		if (wFmt==CF_TEXT)
		    {
		    status=MF_ENABLED;
		    break;
		    }

	    CloseClipboard();
	    }
	EnableMenuItem(hmenu,IDM_EDITPASTE,status);

	/* set the word wrap state for the window */
	if ((WORD)SendMessage(hwndActive,WM_COMMAND,IDM_EDITWRAP,0L))
	    status=MF_CHECKED;
	else
	    status=MF_UNCHECKED;

	CheckMenuItem(hmenu,IDM_EDITWRAP,status);

	/* can only do next/previous if there is string to search for */
	if (*szSearch)
	    status=MF_ENABLED;
	else
	    status=MF_GRAYED;

	EnableMenuItem(hmenu,IDM_SEARCHNEXT,status);
	EnableMenuItem(hmenu,IDM_SEARCHPREV,status);

	status = iPrinter ? MF_ENABLED : MF_GRAYED;
	EnableMenuItem(hmenu,IDM_FILEPRINT,status);

	/* select all and wrap toggle always enabled */
	status=MF_ENABLED;
	EnableMenuItem(hmenu,IDM_EDITSELECT,status);
	EnableMenuItem(hmenu,IDM_EDITWRAP,status);
	EnableMenuItem(hmenu,IDM_SEARCHFIND,status);
	}
    else
	{
	status=MF_GRAYED;

	/* no active window, disable everything */
	for (i=IDM_EDITFIRST; i<=IDM_EDITLAST; i++)
	    EnableMenuItem(hmenu,i,status);

	CheckMenuItem(hmenu,IDM_EDITWRAP,MF_UNCHECKED);

	for (i=IDM_SEARCHFIRST; i<=IDM_SEARCHLAST; i++)
	    EnableMenuItem(hmenu,i,status);

	EnableMenuItem(hmenu,IDM_FILEPRINT,status);

	}

    /* enabled if there is an active window */
    EnableMenuItem(hmenu,IDM_FILESAVE,status);
    EnableMenuItem(hmenu,IDM_FILESAVEAS,status);
    EnableMenuItem(hmenu,IDM_WINDOWTILE,status);
    EnableMenuItem(hmenu,IDM_WINDOWCASCADE,status);
    EnableMenuItem(hmenu,IDM_WINDOWICONS,status);
    EnableMenuItem(hmenu,IDM_WINDOWCLOSEALL,status);

    /* setting up printer allowed only if printer
     * supports ExtDeviceMode()
     */
    if (iPrinter<2)
	status = MF_GRAYED;
    EnableMenuItem(hmenu,IDM_FILESETUP,status);

}

/*
 *  CloseAllChildren
 *
 *  To be called after QueryCloseAllChildren(), destroys all MDI child
 *  windows
 */

VOID NEAR PASCAL CloseAllChildren()
{
    register HWND hwndT;

    /* no need to show when we're closing */
    ShowWindow(hwndMDIClient,SW_HIDE);

    /* so long as the MDI client, has a child, destroy it */
    while (hwndT=GetWindow(hwndMDIClient,GW_CHILD))
	{
	/* skip those pesky icon titles
	 */
	while (hwndT && GetWindow(hwndT,GW_OWNER))
	    hwndT = GetWindow(hwndT,GW_HWNDNEXT);

	if (!hwndT)
	    break;

	SendMessage(hwndMDIClient,WM_MDIDESTROY,(WORD)hwndT,0L);
	}
}


/*
 *  CommandHandler
 *
 *  Handles all Frame WM_COMMAND messages
 */

VOID NEAR PASCAL CommandHandler(
    register HWND hwnd,
    register WORD wParam)
{
    switch (wParam)
      {
    case IDM_FILEOPEN:	    /* new MDI child with file */
	ReadFile(hwnd);
	break;

    case IDM_FILESAVE:	    /* save active child */
	SendMessage(hwndActive,WM_COMMAND,IDM_FILESAVE,0L);
	break;

    case IDM_FILESAVEAS:    /* save active child under another name */
	if (ChangeFile(hwndActive))
	    SendMessage(hwndActive,WM_COMMAND,IDM_FILESAVE,0L);
	break;

    case IDM_FILEPRINT:     /* print active child */
	PrintFile(hwndActive);
	break;

    case IDM_FILESETUP:     /* set up the printer environment for this app */
	GetInitializationData(hwnd);
	break;

#if 0
    case IDM_FILEMENU:
      {
	HMENU hMenu;
	HMENU hWindowMenu;
	int i;

	if (lpMenu == IDMULTIPAD)
	  {
	    lpMenu = IDMULTIPAD2;
	    i = SHORTMENU;
	  }
	else
	  {
	    lpMenu = IDMULTIPAD;
	    i = WINDOWMENU;
	  }

	hMenu = LoadMenu(hInst,lpMenu);
	hWindowMenu = GetSubMenu(hMenu,i);

	hMenu = (HMENU)SendMessage(hwndMDIClient,WM_MDISETMENU,0,
				   MAKELONG(hMenu,hWindowMenu));

	DestroyMenu(hMenu);
	DrawMenuBar(hwndFrame);
	break;
      }
#endif

    case IDM_FILEEXIT:	    /* close Multipad */
	SendMessage(hwnd,WM_CLOSE,0,0L);
	break;

    case IDM_FILEABOUT:     /* ubiquitous Ego box */
#if USESHELLABOUT
        LoadString(hInst, IDS_SHORTAPPNAME, (LPSTR)szError, sizeof(szError));
        ShellAbout(hwnd, szError, "", 
                       LoadIcon(hInst, MAKEINTRESOURCE(IDMULTIPAD)));
#else
	{
	FARPROC lpfn;

	lpfn=MakeProcInstance(AboutDlgProc,hInst);
	DialogBox(hInst,IDD_ABOUT,hwnd,lpfn);
	FreeProcInstance(lpfn);
	break;
	}
#endif /* USESHELLABOUT */

    /* pass off editing commands to the active child's edit control window
     */

    case IDM_EDITCOPY:
	SendMessage(hwndActiveEdit,WM_COPY,0,0L);
	break;

    case IDM_EDITPASTE:
	SendMessage(hwndActiveEdit,WM_PASTE,0,0L);
	break;

    case IDM_EDITCUT:
	SendMessage(hwndActiveEdit,WM_CUT,0,0L);
	break;

    case IDM_EDITCLEAR:
	SendMessage(hwndActiveEdit,EM_REPLACESEL,0,(LONG)(LPSTR)"");
	break;

    case IDM_EDITSELECT:
	SendMessage(hwndActiveEdit,EM_SETSEL,0,MAKELONG(0,0xe000));
	break;

    case IDM_EDITUNDO:
	SendMessage(hwndActiveEdit,EM_UNDO,0,0L);
	break;
#if 0
    case IDM_EDITWRAP:
	SendMessage(hwndActive,WM_COMMAND,IDM_EDITWRAP,1L);
	break;
#endif
    /* search commands
     */

    case IDM_SEARCHFIND:	/* find dialog box */
        Find();
	break;

    case IDM_SEARCHNEXT:	/* find next */
        fReverse = FALSE;
        Search(szSearch);
       	break;

    case IDM_SEARCHPREV:	/* find previous */
        fReverse = TRUE;
        Search(szSearch);
        break;

    /* window commands - handled by MDI Client
     */

    case IDM_WINDOWTILE:
	SendMessage(hwndMDIClient,WM_MDITILE,0,0L);
	break;

    case IDM_WINDOWCASCADE:
	SendMessage(hwndMDIClient,WM_MDICASCADE,0,0L);
	break;

    case IDM_WINDOWICONS:
	SendMessage(hwndMDIClient,WM_MDIICONARRANGE,0,0L);
	break;

    case IDM_WINDOWCLOSEALL:
	/* abort operation if something not saved */
	if (!QueryCloseAllChildren())
	    break;

	/* it's OK to close...
	 */
	CloseAllChildren();

	/* CloseAllChildren() hides the window for fewer repaints */
	ShowWindow(hwndMDIClient,SW_SHOW);

	break;

    /*
     *	it is essential to call DefFrameProc() for frame commands, since there
     *	are frame WM_COMMANDS generated by the MDI system, for activating
     *	child windows via the window menu
     */
    default:
	DefFrameProc(hwnd,hwndMDIClient,WM_COMMAND,wParam,0L);
      }

}


#if 0
/*
 *  SetWrap
 *
 *  Changes the word wrapping in an edit control.  Since this can't
 *  really be done, the function creates a new edit control, moves the
 *  data to the edit control, and destroys the original edit control.
 *  Note the function assumes that the child being modified is currently
 *  active.
 */

VOID NEAR PASCAL SetWrap(HWND hwnd, BOOL fWrap)
{
    HWND hwndEdit;
    LONG ws;
    HANDLE hT,hTT;
    HWND hwndNew;

    /* what's the current edit control? */
    hwndEdit = GetWindowWord(hwnd,GWW_HWNDEDIT);

    /* change us */
    SetWindowWord(hwnd,GWW_WORDWRAP,fWrap);

    /* create the appropriate window style */
    ws=WS_CHILD|WS_VSCROLL|ES_AUTOVSCROLL|ES_MULTILINE;
    if (!fWrap)
	ws |= WS_HSCROLL|ES_AUTOHSCROLL;

    /* create a new child window */
    hwndNew=CreateWindow("edit",NULL,ws,0,SW_SHOW,0,0,
	hwnd,ID_EDIT,hInst,NULL);

    /* exchange the handles... */
    hT=(HANDLE)SendMessage(hwndEdit,EM_GETHANDLE,0,0L);

    /* make a dummy handle, and destroy it with the old edit control */
    hTT=LocalAlloc(LHND,0);
    SendMessage(hwndEdit,EM_SETHANDLE,hTT,0L);

    /* make the new window the window of interest */
    SetWindowWord(hwnd,GWW_HWNDEDIT,hwndNew);
    hwndActiveEdit = hwndNew;

    DestroyWindow(hwndEdit);

    /* cause the window to be properly sized */
    SendMessage(hwnd,WM_SIZE,0,0L);

    /* free the old handle and set the new one */
    LocalFree((HANDLE)SendMessage(hwndNew,EM_GETHANDLE,0,0L));
    SendMessage(hwndNew,EM_SETHANDLE,hT,0L);

    ShowWindow(hwndNew,SW_SHOW);

    /* set focus to new edit control */
    SetFocus(hwndNew);

}
#endif

/*
 *  MPError
 *
 *  MessageBox a message to the user.  Uses format string in STRINGTABLE
 */
short FAR PASCAL MPError(HWND hwnd, WORD flags, WORD id, LPSTR lpstrMsg)
{
    LoadString(hInst, id, (LPSTR)szErrorFmt, sizeof(szErrorFmt));
    wsprintf((LPSTR)szError, (LPSTR)szErrorFmt, (LPSTR)lpstrMsg);
    LoadString(hInst, IDS_APPNAME, (LPSTR)szErrorFmt, sizeof(szErrorFmt));
    return MessageBox(hwndFrame, (LPSTR)szError, (LPSTR)szErrorFmt, flags);
}



/*
 *  QueryCloseAllChildren
 *
 *  Ask the kids if its OK to shut down
 *  Shouldn't change ZOrder or destroy anything at this point
 */
BOOL NEAR PASCAL QueryCloseAllChildren( VOID )
{
    register HWND hwndT;

    for (hwndT=GetWindow(hwndMDIClient,GW_CHILD);
	hwndT;
	hwndT=GetWindow(hwndT,GW_HWNDNEXT))
	{
	/* skip if icon title window */
	if (GetWindow(hwndT,GW_OWNER))
	    continue;

	if (SendMessage(hwndT,WM_QUERYENDSESSION,0,0L))
	    return FALSE;
	}

    return TRUE;
}

/*
 *  QueryCloseChild
 *
 *  If the child is unsaved, allow the user to save, ignore, or cancel
 *  the the close operation
 */
BOOL NEAR PASCAL QueryCloseChild(register HWND hwnd)
{
    char sz[64];
    register int i;

    /* OK if no changes */
    if (!GetWindowWord(hwnd,GWW_CHANGED))
	return TRUE;

    GetWindowText(hwnd,sz,sizeof(sz));

    /* ask user */
    i = MPError(hwnd,MB_YESNOCANCEL|MB_ICONQUESTION,IDS_CLOSESAVE,(LPSTR)sz);

    switch (i)
	{
    case IDYES: 	    /* user wants file saved */
	SaveFile(hwnd);
	break;

    case IDNO:		    /* user doesn't want file saved */
	break;

    default:		    /* user is indecisive wimp, or we couldn't do the messagebox */
	return FALSE;	    /* not ok to close */
	}

    /* ok to close child */
    return TRUE;
}


/**** HACK (sort of)
 *
 *  The C runtime startup code contains Xenix-compatible command line and
 *  environment string parsing code which adds code to the _TEXT segment
 *  and which makes fixed allocations in DGROUP.  Since this app does not
 *  use __argv or __envp, we'll put stub functions here to prevent the
 *  excess code from being linked in and executed.
 */

VOID NEAR CDECL _setargv( VOID )
{
    /*** DO NOTHING ***/
}

VOID NEAR CDECL _setenvp( VOID )
{
    /*** DO NOTHING ***/
}
