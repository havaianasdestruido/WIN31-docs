/*
**  CPL.C
**
**  DLL version of the 3.1 control panel
**
**  History:
**  Wed June 26 1991 by ChrisG
**	Mutated to work directly with the 3.1 control panel
**
**  Wed Apr 18 1990 -by- MichaelE
**      Created.
**
**  Wed Mar 20 1991 -by- BruceMo/MichaelE
**      Tweaked the hack for WinExec'ing CONTROL.EXE to specifically
**      disable any user input to it.  Also changed the way we wait
**      for CONTROL.EXE's dialog to go up and then back down.
**
*/

#include "control.h"
#include <cpl.h>
#include <winnet.h>
#include <ver.h>
#include <commdlg.h>

#ifdef SOUNDAPP
#define APP_NETWORK 10
#else
#define APP_NETWORK 9
#endif
#define APP_MOUSE 3

HANDLE  hInst=0;

/* Globals for file installation
 */

BOOL fSpoolerCalling = FALSE;
HWND hwndNetPrnDlg = 0;
HWND hwndMainPrnDlg = 0;

PSTR pszContinue;
PSTR pszClose;
PSTR pszWinDir;
PSTR pszSysDir;
PSTR pszCtlIni;             /* Path to CONTROL.INI */
PSTR pszSystemIniPath;      /* Path to SYSTEM.INI */

char szSetupDir[PATHMAX];
char szSetupInfPath[PATHMAX];
char szSharedDir[PATHMAX];

char szGenErr[133];
char szErrMem[133];
char szCtlPanel[30];
char szDefNullPort[20];
char szOnString[10];
char szNull[] = "";
char szBoot[] 		= "boot";
// REVIEW change to lower case.
char szSYSTEMINI[] 	= "SYSTEM.INI";
char szSETUPINF[] 	= "SETUP.INF";
char szSCRNSAVEEXE[]	= "SCRNSAVE.EXE";
BOOL bCursorLock = FALSE;

HWND hwndColor = NULL;		// global modal dialog
HWND hRainbowDlg = NULL;
HWND hSetup = 0;		// means we are running under setup
extern HANDLE hAutoInstall;
extern BOOL fDoUpgrade;

extern HWND hwndTimeout;

char szWindows[] = "windows";
char szColors[] = "colors";
char szDevices[] = "devices";
char szFonts[] = "fonts";
char szPorts[] = "ports";
char szIntl[] = "intl";
char szDesktop[] = "Desktop";
char szFOT[] = ".FOT";		// truetype font stub
char szTrueType[] = "TrueType";

PSTR rgpszWinIni[CWININIENTRIES] =
  {
    szWindows, szColors, szDevices, szFonts, szPorts, szIntl, szDesktop,
    szTrueType
  };
HDC hDCBits;
HANDLE hUpArrow = NULL;
HANDLE hDownArrow = NULL;

short CharHeight, CharWidth; /* in screen coordinates */
short CharExternalLeading, CharDescent;

WORD	wHelpMessage;		// stuff for help
WORD	wBrowseMessage;		// stuff for help
WORD	wBrowseDoneMessage;	// stuff for browse
DWORD	dwContext = 0L;

char szControlHlp[] = "control.hlp";
char szSpoolerHlp[] = "printman.hlp";

char szCplApplet[] = "CplApplet";
APPLET_PROC lpfnMouse = NULL;


APPLET_PROC NEAR PASCAL GetDriverStuff(LPSTR szDriverMod, LPNEWCPLINFO lpCpl);
void NEAR PASCAL DoTheMouseThing(HWND hWnd);


LONG API CplApplet( HWND, unsigned int, LONG, LONG );

BOOL FAR PASCAL LibMain(HANDLE hInstance, WORD wHeapSize, LPSTR lpszCmdLine)
{
    hInst = hInstance;     /*  Remember our instance handle */
    return TRUE;
}

typedef struct {
	int idIcon;
	int idName;
	int idInfo;
	int idChild;
	BOOL bEnabled;
	DWORD dwContext;
	PSTR pszHelp;
} APPLET_INFO;

// don't change the order here without changing the hacks that let
// the mouse driver override our mouse applet

APPLET_INFO applets[] = {
    { COLORICON   , CHILDREN	 , INFO     , CHILD_COLOR   , TRUE,
	  IDH_CHILD_COLOR   , szControlHlp },
    { FONTICON    , CHILDREN + 2 , INFO + 2 , CHILD_FONT    , TRUE,
	  IDH_CHILD_FONT    , szControlHlp },
    { PORTSICON   , CHILDREN + 4 , INFO + 4 , CHILD_PORTS   , TRUE,
	  IDH_CHILD_PORTS   , szControlHlp },
    { MOUSEICON   , CHILDREN + 6 , INFO + 6 , CHILD_MOUSE   , TRUE,
	  IDH_CHILD_MOUSE   , szControlHlp },
    { OTHERICON   , CHILDREN + 8 , INFO + 8 , CHILD_OTHER   , TRUE,
	  IDH_CHILD_OTHER   , szControlHlp },
#ifdef SOUNDAPP
    { SOUNDICON   , CHILDREN + 9 , INFO + 9 , CHILD_SOUND   , TRUE,
	  IDH_CHILD_SOUND   , szControlHlp },
#else
    { KEYBRDICON  , CHILDREN + 5 , INFO + 5 , CHILD_KEYBOARD, TRUE,
	  IDH_CHILD_KEYBOARD, szControlHlp },
#endif
    { PRNICON     , CHILDREN + 1 , INFO + 1 , CHILD_PRINTER , TRUE,
	  IDH_CHILD_PRINTER , szControlHlp },
    { INTLICON    , CHILDREN + 3 , INFO + 3 , CHILD_INTL    , TRUE,
	  IDH_CHILD_INTL    , szControlHlp },
#ifdef SOUNDAPP
    { KEYBRDICON  , CHILDREN + 5 , INFO + 5 , CHILD_KEYBOARD, TRUE,
	  IDH_CHILD_KEYBOARD, szControlHlp },
#endif
    { DATETIMEICON, CHILDREN + 7 , INFO + 7 , CHILD_DATETIME, TRUE,
	  IDH_CHILD_DATETIME, szControlHlp },
    { NETICON     , CHILDREN + 10, INFO + 10, CHILD_NETWORK , TRUE,
	  IDH_CHILD_NETWORK , szControlHlp }
};

#define NUM_APPLETS (sizeof(applets)/sizeof(applets[0]))


extern BOOL CALLBACK ColorDlg (HWND, unsigned, WORD, LONG);
extern BOOL CALLBACK ShortCommDlg (HWND, unsigned, WORD, LONG);
extern BOOL CALLBACK PrinterDlg (HWND, unsigned, WORD, LONG);
extern BOOL FAR PASCAL SetupDlg (HWND, unsigned, WORD, LONG);
extern BOOL CALLBACK FontDlg (HWND, unsigned, WORD, LONG);
extern BOOL CALLBACK IntlDlg (HWND, unsigned, WORD, LONG);
extern BOOL CALLBACK MouseDlg (HWND, unsigned, WORD, LONG);
#ifdef SOUNDAPP
extern BOOL FAR PASCAL SoundDlg (HWND, unsigned, WORD, LONG);
#endif
extern BOOL CALLBACK DateTimeDlg (HWND, unsigned, WORD, LONG);
extern BOOL CALLBACK KeyboardDlg (HWND, unsigned, WORD, LONG);
extern BOOL CALLBACK OtherDlg(HWND, unsigned, WORD, LONG);

extern BOOL FAR PASCAL RegisterArrowClass(HANDLE);
extern BOOL CALLBACK NetPrnDlg(HWND, unsigned, WORD, LONG);

void FAR PASCAL RunApplet(HWND hwnd, int cmd);



//---------------------------------------------------------------------------
// Network Connections.
VOID FAR PASCAL DoNetworkConnects(HWND hDlg, LPSTR pszPort)
{
  int temp = !WN_SUCCESS;

  if (WNetGetCaps(WNNC_DIALOG) & WNNC_DLG_ConnectionDialog)
    {
      // Check for this dialog.
      if (hwndNetPrnDlg)
	{
	  MyMessageBox(hDlg, PRN+21, INITS+1, MB_OK|MB_ICONINFORMATION);
	}
      else
	{
	  hwndNetPrnDlg = 1; // Anything but zero. We don't know what the
			     // handle is for the winnet dialog so we just
			     // use any old number.
	  temp = WNetConnectionDialog(hDlg,WNTYPE_PRINTER);
	  hwndNetPrnDlg = 0; // Dialog is down.
	  if (temp == WN_NOT_SUPPORTED)
	      goto DoOurs;
	}
    }
  else
    {
DoOurs:
      if (hwndNetPrnDlg)
	{
	  HWND hwndParent, hwndTemp;
	  PSTR pText;
	  WORD wLen;

	  // A connections dialog is already up somewhere.
	  for (hwndParent=hwndNetPrnDlg; ; hwndParent=hwndTemp)
	      if (!(hwndTemp=GetWindow(hwndParent, GW_OWNER)))
		  break;

	  /* We are allocing this instead of putting it on the stack so
	   * we don't waste precious stack space (we keep running out).
	   */
	  if (!(pText=(PSTR)LocalAlloc(LMEM_FIXED,
		wLen=GetWindowTextLength(hwndParent)+1)))
	      ErrMemDlg(hDlg);
	  else
	    {
	      GetWindowText(hwndParent, pText, wLen);
	      if (MyMessageBox(hDlg, ERRORS+3, INITS+1,
		    MB_OKCANCEL|MB_ICONEXCLAMATION, (LPSTR)pText) == IDOK)
		{
		  SetWindowPos(hwndParent, NULL, 0, 0, 0, 0,
			SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
		  SetActiveWindow(GetLastActivePopup(hwndParent));
		}
	      LocalFree((HANDLE)pText);
	    }
	}
      else 
	{
	  temp = DoDialogBoxParam(DLG_NETPRN, hDlg, NetPrnDlg,
		IDH_DLG_NETPRINT, (LONG)(LPSTR)pszPort);
	  hwndNetPrnDlg = 0;
	}
    }

  if (temp==WN_SUCCESS && hwndTimeout)
      PostMessage(hwndTimeout, WM_COMMAND, PRN_RESET, 0L);
}


//---------------------------------------------------------------------------
BOOL NEAR PASCAL InitControlPanel(HWND hwndParent)
{
	TEXTMETRIC tm;
	char szTemp[PATHMAX];
	OFSTRUCT os;
	WORD wClass, wShare;
	char szClass[40];

	hDCBits = CreateCompatibleDC(NULL);

	if (!hDCBits)
	    return FALSE;

	if (!RegisterArrowClass(hInst))
	  {
	      DeleteDC(hDCBits);
	      return FALSE;
	  }

	GetTextMetrics(hDCBits, &tm);
	CharHeight = tm.tmHeight;
	CharWidth  = tm.tmMaxCharWidth;
	CharExternalLeading = tm.tmExternalLeading;
	CharDescent = tm.tmDescent;

	LoadString(hInst, INITS+0,  szErrMem, sizeof(szErrMem));
	LoadString(hInst, INITS+1,  szCtlPanel, sizeof(szCtlPanel));
	LoadString(hInst, INITS+7,  szDefNullPort, sizeof(szDefNullPort));
	LoadString(hInst, INITS+8,  szOnString, sizeof(szOnString));

	/* Get the "Close" and "Continue" strings
	 */
	LoadString(hInst, INITS+9,  szTemp, sizeof(szTemp));
	pszClose = (PSTR)HIWORD(AddStringToObject(0L, szTemp,
	      ASO_FIXED | ASO_EXACT));
	LoadString(hInst, INITS+10,  szTemp, sizeof(szTemp));
	pszContinue = (PSTR)HIWORD(AddStringToObject(0L, szTemp,
	      ASO_FIXED | ASO_EXACT));

	/* Get the Windows and the System dirs, plus the directory for
	 * installing shared files, and the full system.ini, control.ini,
	 * and setup.inf paths
	 */
	GetWindowsDirectory(szTemp, sizeof(szTemp));
	BackslashTerm(szTemp);
	pszWinDir = (PSTR)HIWORD(AddStringToObject(0L, szTemp,
	      ASO_FIXED | ASO_EXACT));
	GetSystemDirectory(szTemp, sizeof(szTemp));
	BackslashTerm(szTemp);
	pszSysDir = (PSTR)HIWORD(AddStringToObject(0L, szTemp,
	      ASO_FIXED | ASO_EXACT));

	wClass = sizeof(szClass);
	wShare = sizeof(szSharedDir);
	VerFindFile(VFFF_ISSHAREDFILE, szNull, NULL, szNull, szClass, &wClass,
	      szSharedDir, &wShare);

	wsprintf(szTemp, "%s%s", (LPSTR)pszWinDir, (LPSTR)szSYSTEMINI);
	pszSystemIniPath = (PSTR)HIWORD(AddStringToObject(0L, szTemp,
	      ASO_FIXED | ASO_EXACT));
	wsprintf(szTemp, "%s%s", (LPSTR)pszWinDir, (LPSTR)"control.ini");
	pszCtlIni = (PSTR)HIWORD(AddStringToObject(0L, szTemp,
	      ASO_FIXED | ASO_EXACT));

	if (OpenFile(szSETUPINF, &os, OF_EXIST) >= 0)
		lstrcpy(szSetupInfPath, os.szPathName);
	else
		lstrcpy(szSetupInfPath, szSETUPINF);	// not found, use this anyway?

	wHelpMessage = RegisterWindowMessage("ShellHelp");
	wBrowseMessage = RegisterWindowMessage(HELPMSGSTRING);
	wBrowseDoneMessage = RegisterWindowMessage(FILEOKSTRING);

	return TRUE;
}


void NEAR PASCAL TermControlPanel()
{
  if (hDCBits)
      DeleteDC(hDCBits);
  if (hUpArrow)
      DeleteObject(hUpArrow);
  if (hDownArrow)
      DeleteObject(hDownArrow);
}


LONG API CplApplet(HWND hWnd, WORD Msg, LONG lParam1, LONG lParam2)
{
    int i, count;
    LPNEWCPLINFO lpCPlInfo;
    LPCPLINFO lpOldCPlInfo;
    static iInitCount = 0;

    switch (Msg)
    {
        case CPL_INIT:

	    if (!iInitCount) {

	        if (!InitControlPanel(hWnd))
	    		return FALSE;

	        if (!WNetGetCaps(WNNC_NET_TYPE))
	    	    applets[APP_NETWORK].bEnabled = FALSE;
	    }
	    	
	    iInitCount++;
            return TRUE;

        case CPL_GETCOUNT:
	    for (i = count = 0; i < NUM_APPLETS; i++)
	    	if (applets[i].bEnabled)
		    count++;

            return (LONG)count;

        case CPL_INQUIRE:
	    
            lpOldCPlInfo = (LPCPLINFO)lParam2;

	    // find the proper applet not counting those that are disabled
	    for (i = count = 0; i < NUM_APPLETS; i++) {
	    	if (applets[i].bEnabled) {
		    if (count == (int)lParam1)
			break;
		    count++;
		}
	    }

            lpOldCPlInfo->idIcon = applets[i].idIcon;
            lpOldCPlInfo->idName = applets[i].idName;
            lpOldCPlInfo->idInfo = applets[i].idInfo;
            lpOldCPlInfo->lData = (LONG)applets[i].idChild;
	    return TRUE;

        case CPL_NEWINQUIRE:
	    
            lpCPlInfo = (LPNEWCPLINFO)lParam2;

	    // find the proper applet not counting those that are disabled
	    for (i = count = 0; i < NUM_APPLETS; i++) {
	    	if (applets[i].bEnabled) {
		    if (count == (int)lParam1)
			break;
		    count++;
		}
	    }

            lpCPlInfo->hIcon = LoadIcon(hInst, MAKEINTRESOURCE(applets[i].idIcon));
            LoadString(hInst, applets[i].idName, lpCPlInfo->szName, sizeof(lpCPlInfo->szName));
            if (!LoadString(hInst, applets[i].idInfo, lpCPlInfo->szInfo,
		  sizeof(lpCPlInfo->szInfo)))
		lpCPlInfo->szInfo[0] = 0;

            lpCPlInfo->dwSize = sizeof(NEWCPLINFO);
            lpCPlInfo->lData = (LONG)applets[i].idChild;
            lpCPlInfo->dwHelpContext = applets[i].dwContext;
            lstrcpy(lpCPlInfo->szHelpFile, applets[i].pszHelp);

	    // let the mouse driver override any of this
	    if (i == APP_MOUSE)
		lpfnMouse = GetDriverStuff("MOUSE", lpCPlInfo);

	    return TRUE;

	case CPL_DO_PRINTER_SETUP:
	{
	    LPSTR lpszSetupDir;

	    // LOWORD(lParam1) is the default setup path
	    // HIWORD(lParam1) is NULL for regular setup, double null list
	    // of printers for quick install
            // LOWORD(lParam2) is 1 if it's spooler calling.
	    // HIWORD(lParam2) is 1 if we should upgrade existing printers

	    hSetup = hWnd;

	    dwContext = IDH_CHILD_PRINTER;

            // Print Manager calls us with lParam1&2 of 1
            if (LOWORD(lParam2) == 1 && lParam1 == 1)
              {
#ifdef DEBUG
                OutputDebugString("cp.ca: Printmanager calling...\n\r");
#endif
                fSpoolerCalling = TRUE;
              }
            else
              {
#ifdef DEBUG
                OutputDebugString("cp.ca: Something else calling...\n\r");
#endif
                fSpoolerCalling = FALSE;
              }

	    if (LOWORD(lParam1) && (lpszSetupDir=GlobalLock(LOWORD(lParam1))))
	    {
                lstrcpy(szSetupDir, lpszSetupDir);
		GlobalUnlock(LOWORD(lParam1));
	    }
	    else
		LoadString(hInst, PRN + 13, szSetupDir, PATHMAX);
	    hAutoInstall = HIWORD(lParam1);
	    fDoUpgrade = HIWORD(lParam2);

	    // george, do your think here if lParam2 is non null

	    RunApplet(hWnd, CHILD_PRINTER);	// printer setup

	    /* In case somebody calls us again for a regular printer setup,
	     * these variables get re-initialized.
	     */
	    hSetup = hAutoInstall = NULL;
	    LoadString(hInst, PRN + 13, szSetupDir, PATHMAX);
	    break;
	}

        case CPL_DBLCLK:
            fSpoolerCalling = FALSE;
	    dwContext = applets[(int)lParam1].dwContext;
            RunApplet(hWnd, (int)lParam2);
            break;

        case CPL_EXIT:
	    iInitCount--;
	    if (!iInitCount)
	        TermControlPanel();
            break;

        case CPL_DO_NETPRN_SETUP:
            // if lParam1 is 1 then we're being called by print manager
            // and we should use the print manager help id's

            // Print Manager calls us with lParam1&2f == 1
            if (lParam1 == 1 && lParam2 == 1)
              {
#ifdef DEBUG
                OutputDebugString("cp.cpa: Printmanager calling...\n\r");
#endif
                fSpoolerCalling = TRUE;
              }
            else
              {
                fSpoolerCalling = FALSE;
              }

            // Call the dialog.
            DoNetworkConnects(hWnd, szNull);
            break;

            
        default:
            break;
    }
    return 0L;
}


/* We pass in a pointer to a global variable, which gets set to NULL
 * when the dialog is destroyed
 */
void NEAR PASCAL MessageLoop(HWND hwnd, HWND NEAR *phwndDlg)
{
    MSG msg;

    if (hwnd)
        EnableWindow(hwnd, FALSE);

    while (*phwndDlg && GetMessage(&msg, NULL, 0, 0)) {
        if (!IsDialogMessage(*phwndDlg, &msg)) {
	    if (!hRainbowDlg || !IsDialogMessage(hRainbowDlg, &msg)) {
	        TranslateMessage(&msg);
	        DispatchMessage(&msg);
	    }
        }
    }

    if (hwnd)
        EnableWindow(hwnd, TRUE);
}



void FAR PASCAL RunApplet(HWND hwnd, int cmd)
{
	switch (cmd) {

        case CHILD_PORTS:
		DialogBox(hInst, MAKEINTRESOURCE(DLG_PORTS),
		      hwnd, ShortCommDlg);
                break;

        case CHILD_COLOR:
		/* This dialog MUST be modeless because it brings up a
		* modeless dialog (the Rainbow dialog) and we need the
		* main message loop to process its messages
		*/
		if (hwndColor = CreateDialog(hInst, MAKEINTRESOURCE(DLG_COLOR),
		      hwnd, ColorDlg))
		    MessageLoop(hwnd, &hwndColor);

                break;

        case CHILD_PRINTER:

                // This dialog could already be up.
                if (hwndMainPrnDlg)
		  {
		    HWND hwndParent, hwndTemp;
		    PSTR pText;
		    WORD wLen;

		    // A printer dialog is already up somewhere.
		    for (hwndParent=hwndMainPrnDlg; ; hwndParent=hwndTemp)
			if (!(hwndTemp=GetWindow(hwndParent, GW_OWNER)))
			    break;

		    /* We are allocing this instead of putting it on the
		     * stack so we don't waste precious stack space (we keep
		     * running out).
		     */
		    if (!(pText=(PSTR)LocalAlloc(LMEM_FIXED,
			  wLen=GetWindowTextLength(hwndParent)+1)))
			ErrMemDlg(hwnd);
		    else
		      {
			GetWindowText(hwndParent, pText, wLen);
			if (MyMessageBox(hwnd, ERRORS+4, INITS+1,
			      MB_OKCANCEL|MB_ICONEXCLAMATION, (LPSTR)pText)
			      == IDOK)
			  {
			    SetWindowPos(hwndParent, NULL, 0, 0, 0, 0,
				  SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
			    SetActiveWindow(GetLastActivePopup(hwndParent));
			  }
			LocalFree((HANDLE)pText);
		      }
		  }
                else
                  {
		    DialogBox(hInst, MAKEINTRESOURCE(DLG_PRINTER), hwnd,
			  PrinterDlg);
                  }

                break;

        case CHILD_FONT:

		DialogBox(hInst, MAKEINTRESOURCE(DLG_FONT), hwnd, FontDlg);
                break;

        case CHILD_INTL:

		DialogBox(hInst, MAKEINTRESOURCE(DLG_INTL), hwnd, IntlDlg);
                break;

#ifdef SOUNDAPP
        case CHILD_SOUND:
		lpproc = MakeProcInstance((FARPROC)SoundDlg, hInst);
		if (lpproc) {
		        DialogBox(hInst, MAKEINTRESOURCE(DLG_SOUND),  hwnd, lpproc);
			FreeProcInstance(lpproc);
		}
                break;

#endif
        case CHILD_DATETIME:

		DialogBox(hInst, MAKEINTRESOURCE(DLG_DATETIME), hwnd,
		      DateTimeDlg);
                break;

        case CHILD_KEYBOARD:

		DialogBox(hInst, MAKEINTRESOURCE(DLG_KEYBOARD), hwnd,
		      KeyboardDlg);
                break;

        case CHILD_OTHER:

		DialogBox(hInst, MAKEINTRESOURCE(DLG_OTHER), hwnd, OtherDlg);
                break;


        case CHILD_NETWORK:
                WNetDeviceMode(hwnd);
                break;

        case CHILD_MOUSE:
	        DoTheMouseThing(hwnd);
                break;
	}

}


APPLET_PROC NEAR PASCAL GetDriverStuff(LPSTR szDriverMod, LPNEWCPLINFO lpCpl)
{
  CPLINFO ci;
  HANDLE hMod;
  APPLET_PROC lpfnDriver;
  HICON hIcon;

  hMod = GetModuleHandle(szDriverMod);

  if (hMod >= 32) {
      lpfnDriver = (APPLET_PROC)GetProcAddress(hMod, szCplApplet);

      if (lpfnDriver) {

	  // try the new method first

	  lpCpl->dwSize = 0;

	  (*lpfnDriver)(NULL, CPL_NEWINQUIRE, 0L, (LONG)lpCpl);

	  if (lpCpl->dwSize != sizeof(NEWCPLINFO)) {

	      lpCpl->dwSize = sizeof(NEWCPLINFO);

	      /* Initialize to an invalid value; JonT tells me 0 is an
	       * invalid ID for all resources
	       */
	      ci.idIcon = 0;
	      (*lpfnDriver)(NULL, CPL_INQUIRE, 0L, (LONG)(LPSTR)&ci);

	      if (ci.idIcon
		    && (hIcon=LoadIcon(hMod, MAKEINTRESOURCE(ci.idIcon)))) {
		  lpCpl->hIcon = hIcon;
		  LoadString(hMod, ci.idName, lpCpl->szName, sizeof(lpCpl->szName));
	      }
	  }
	  return lpfnDriver;
      }
  }

  return NULL;
}


void NEAR PASCAL DoTheMouseThing(HWND hWnd)
{
	if (lpfnMouse) {

		// call the mouse driver!

		if (!(*lpfnMouse)(hWnd, CPL_DBLCLK, 0L, 0L))
			goto NormalCase;
	} else if (!GetSystemMetrics(SM_MOUSEPRESENT)) {
		MyMessageBox(hWnd, MOUSE+0, INITS+1, MB_OK|MB_ICONINFORMATION);
	} else {

NormalCase:
		DoDialogBoxParam(DLG_MOUSE, hWnd, MouseDlg,
		      IDH_CHILD_MOUSE, 0L);
	}
}

void FAR PASCAL CPHelp(HWND hwnd)
{
        PSTR szHelpFile = szControlHlp;
	DWORD dwHelp = dwContext;

#ifdef DEBUG
        char szTemp[128];

        wsprintf(szTemp,"cp.cph: Help Now (%d) \n\r", dwContext);
        OutputDebugString(szTemp);
#endif

        // If we're being called by spooler then re-map the context id's
        if (fSpoolerCalling)
          {
#ifdef DEBUG
OutputDebugString("cp.cph: Spooler help.\n\r");
#endif
            switch (dwHelp)
              {
                case IDH_CHILD_PRINTER:
#ifdef DEBUG
OutputDebugString("cp.cph: Remapping help strings...\n\r");
#endif
                    dwHelp = IDH_PRINTER;
                    szHelpFile = szSpoolerHlp;
                    break;
                
                case IDH_DLG_CONFIGURE:     
#ifdef DEBUG
OutputDebugString("cp.cph: Remapping help strings...\n\r");
#endif
                    dwHelp = IDH_DLG_CONNECT;
                    szHelpFile = szSpoolerHlp;
                    break;

                case IDH_DLG_NETPRINT:
#ifdef DEBUG
OutputDebugString("cp.cph: Remapping help strings...\n\r");
#endif
                    dwHelp = IDH_DLG_NETCONNECT;
                    szHelpFile = szSpoolerHlp;
                    break;

                case IDH_DLG_PREVIOUSCON:
#ifdef DEBUG
OutputDebugString("cp.cph: Remapping help strings...\n\r");
#endif
                    dwHelp = IDH_DLG_PREVCON;
                    szHelpFile = szSpoolerHlp;
                    break;

                case IDH_DLG_UNLIST:
#ifdef DEBUG
OutputDebugString("cp.cph: Remapping help strings...\n\r");
#endif
                    dwHelp = IDH_DLG_UNLISTED_PRINTER;
                    szHelpFile = szSpoolerHlp;
                    break;

                case IDH_DLG_INSERT_DISK:
#ifdef DEBUG
OutputDebugString("cp.cph: Remapping help strings...\n\r");
#endif
                    dwHelp = IDH_DLG_INS_PRINTER_DISK;
                    szHelpFile = szSpoolerHlp;
                    break;

                case IDH_DLG_PORTS2:
#ifdef DEBUG
OutputDebugString("cp.cph: Remapping help strings...\n\r");
#endif
                    dwHelp = IDH_DLG_COM_SET;
                    szHelpFile = szSpoolerHlp;
                    break;

                case IDH_DLG_PORTS3:
#ifdef DEBUG
OutputDebugString("cp.cph: Remapping help strings...\n\r");
#endif
                    dwHelp = IDH_DLG_ADVANCED_COMSET;
                    szHelpFile = szSpoolerHlp;
                    break;

                case IDH_DLG_BROWSE:
#ifdef DEBUG
OutputDebugString("cp.cph: Remapping help strings...\n\r");
#endif
                    dwHelp = IDH_DLG_PRINTER_BROWSE;
                    szHelpFile = szSpoolerHlp;
                    break;

              }
          }
  
	WinHelp(hwnd, szHelpFile, HELP_CONTEXT, dwHelp);
}


