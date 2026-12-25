/*
 *	mpinit.c
 *
 *	Initialization for multipad
 */

#include "sysedit.h"

char szFrame[]="mpframe";
char szChild[]="mpchild";

/*
 *  InitializeApplication
 *
 *  Does one-time initialization of the application, registers window
 *  class structures
 */

BOOL FAR PASCAL InitializeApplication()
{
    WNDCLASS	wc;

    /* register the frame class */
    wc.style=0;
    wc.lpfnWndProc=MPFrameWndProc;
    wc.cbClsExtra=0;
    wc.cbWndExtra=0;
    wc.hInstance=hInst;
    wc.hIcon=LoadIcon(hInst,IDMULTIPAD);
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);
		wc.hbrBackground=COLOR_APPWORKSPACE+1;
    wc.lpszMenuName=IDMULTIPAD;
    wc.lpszClassName=szFrame;

    if (!RegisterClass(&wc))
	return FALSE;

    /* register the MDI child class */
    wc.lpfnWndProc=MPMDIChildWndProc;
    wc.hIcon=LoadIcon(hInst,IDNOTE);
    wc.lpszMenuName=NULL;
    wc.cbWndExtra=CBWNDEXTRA;
    wc.lpszClassName=szChild;

    if (!RegisterClass(&wc))
	return FALSE;

    return TRUE;

}

/*
 *  InitializeInstance
 *
 *  performs per-instance initialization of Multipad,
 *  creates the frame and the mdi client window
 */
BOOL FAR PASCAL InitializeInstance(LPSTR lpCmdLine, WORD nCmdShow)
{
    extern HWND hwndMDIClient;
    char sz[80];
    char szFileBuf[128];
    HDC hdc;
    HMENU hmenu;

    /* get the base window title */
    LoadString(hInst,IDS_APPNAME,sz,sizeof(sz));

    /* create the frame */
    hwndFrame=CreateWindow(szFrame,sz,WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
	CW_USEDEFAULT,0,CW_USEDEFAULT,0,NULL,NULL,hInst,NULL);

    if (!hwndFrame)
	return FALSE;

    /* created by main window WM_CREATE, should be here */
    if (!hwndMDIClient)
	return FALSE;

#ifdef DEBUG
    /* set the client title (lower right corner */
    wsprintf((LPSTR)sz,(LPSTR)"Multipad Version %s, %s, %s",(LPSTR)"3.00.131",
	(LPSTR)__TIME__,(LPSTR)__DATE__);
    SetWindowText(hwndMDIClient,sz);
#endif

    /* load main menu accelerators */
    if (!(hAccel=LoadAccelerators(hInst,IDMULTIPAD)))
	return FALSE;

    /* set up printer stuff */
    if (hdc=GetPrinterDC())
	DeleteDC(hdc);

    /* display the frame window */
    ShowWindow(hwndFrame,nCmdShow);
    UpdateWindow(hwndFrame);

    /* were we passed a file name to edit? */
    if (lpCmdLine && !*lpCmdLine)
	lpCmdLine=NULL;

		/* default to non-maximized windows after first */
		styleDefault = 0L;

#ifdef JAPAN
  /* Ask user to get the correct boot drive. Japanse OEM is still selling
     DOS 3.1 and 3.2 - there is no way to to know the correct boot drive.
     Also, unlike the AT architecture, the hard drive can be changed to A:
  */
  {
    BYTE KKAskUser();
    extern BYTE FAR PASCAL KKGetBootDrive();
    extern BYTE _osmajor;
    // use SYSTEM.JapanInquireSystem to get the boot drive.

    BYTE cDrive;
    FARPROC lpInquireSystem = GetProcAddress(GetModuleHandle((LPSTR)"SYSTEM"),
				(LPSTR)"JapanInquireSystem");

    if (_osmajor >= 4 && _osmajor <= 9)
	cDrive = KKGetBootDrive();
    else {
        if (lpInquireSystem)
           cDrive = (BYTE)(*lpInquireSystem)(1,0);
        else
           cDrive = 2; // drive C: is default
    }

    if ((cDrive & 0xFF) == 0xff) {
	/* unknwon boot drive - ask user for boot drive */
	cDrive = KKAskUser();
    }

    wsprintf(szFileBuf, "%c:\\config.sys", cDrive + 'A');
    AddFile(szFileBuf);
    wsprintf(szFileBuf, "%c:\\autoexec.bat", cDrive + 'A');
    AddFile(szFileBuf);
  }

    GetWindowsDirectory(szFileBuf, 128);
    if (szFileBuf[lstrlen(szFileBuf)-1] != '\\')
        lstrcat(szFileBuf, "\\");
    lstrcat( szFileBuf, "system.ini" );

	/* add the first window */
    AddFile(szFileBuf);

    GetWindowsDirectory( szFileBuf, 128 );
    if (szFileBuf[lstrlen(szFileBuf)-1] != '\\')
        lstrcat(szFileBuf, "\\");
    lstrcat( szFileBuf, "win.ini" );

	AddFile(szFileBuf);
#else

    GetWindowsDirectory(szFileBuf, 128);
    if (szFileBuf[lstrlen(szFileBuf)-1] != '\\')
        lstrcat(szFileBuf, "\\");
    lstrcat( szFileBuf, "system.ini" );

	/* add the first window */
    AddFile(szFileBuf);

    GetWindowsDirectory( szFileBuf, 128 );
    if (szFileBuf[lstrlen(szFileBuf)-1] != '\\')
        lstrcat(szFileBuf, "\\");
    lstrcat( szFileBuf, "win.ini" );

	AddFile(szFileBuf);
	AddFile("c:\\config.sys");
	AddFile("c:\\autoexec.bat");
#endif

    return TRUE;

}

#ifdef JAPAN

#define DRIVEBOX 101	// drive combo box control id

char SyseditAppname[] = "Sysedit";
char SyseditDrive[] = "BootDrive";

BOOL FAR PASCAL KKAskUserDlgProc(hDlg,wMsg,wParam,lParam)
HWND hDlg;
WORD wMsg;
WORD wParam;
DWORD lParam;
{
    int i, ix;
    FARPROC lpInquireSystem;
    char szTemp[10];

    switch(wMsg) {
	case WM_INITDIALOG:
	    // fill up list box of combo box with existing disk drive
            lpInquireSystem = GetProcAddress(GetModuleHandle((LPSTR)"SYSTEM"),
				(LPSTR)"InquireSystem");
	    for (i = 0; i < 26; i++) {
		if (lpInquireSystem) {
                    if ((*lpInquireSystem)(1,i) <= 1)
			continue; // drive doesn't exist
		}
		wsprintf(szTemp,"%c:",i+'A');
		SendDlgItemMessage(hDlg,DRIVEBOX,CB_ADDSTRING,NULL,(DWORD)(LPSTR)szTemp);
	    }
	    // get boot drive defined in win.ini
	    i = GetProfileInt(SyseditAppname,SyseditDrive,0); // 'A' is default
	    // find boot drive in the combo box list
	    wsprintf(szTemp,"%c:",(i >= 0 && i <= 25) ? i+'A' : 'A');
	    ix = (WORD)SendDlgItemMessage(hDlg,DRIVEBOX,CB_FINDSTRING,-1,(DWORD)(LPSTR)szTemp);
	    if (ix == CB_ERR) {
		// no boot drive defined. first encounterd drive as boot drive
		ix = 0;
	    }
	    // get boot drive string from list box of combo box
	    //SendDlgItemMessage(hDlg,DRIVEBOX,CB_GETLBTEXT,ix,(LPSTR)szTemp);
	    // highlist the boot drive
	    SendDlgItemMessage(hDlg,DRIVEBOX,CB_SETCURSEL,ix,(DWORD)NULL);
	    break;

	case WM_COMMAND:
	    if (wParam == IDOK) {
		// get selected drive string
		ix = SendDlgItemMessage(hDlg,DRIVEBOX,CB_GETCURSEL,0,(DWORD)0);
		SendDlgItemMessage(hDlg,DRIVEBOX,CB_GETLBTEXT,ix,(DWORD)(LPSTR)szTemp);
		// obtain binary drive number
		i = szTemp[0] - 'A';
		// update win.ini
		wsprintf(szTemp,"%d", i);
		WriteProfileString(SyseditAppname,SyseditDrive,szTemp);
		// tell caller with boot drive
		EndDialog(hDlg,i);
		break;
	    }
	    // fall thru...

	default:
	    return 0;
    }
    return 1;
}

BYTE KKAskUser()
{
    FARPROC lpDlgFp;
    int     rv;

    lpDlgFp = MakeProcInstance(KKAskUserDlgProc,hInst);
    rv = DialogBox(hInst,"BOOTDRIVE",hwndFrame,lpDlgFp);
    FreeProcInstance(lpDlgFp);
    return (rv == -1) ? (BYTE)2 : (BYTE)rv;
}

#endif
