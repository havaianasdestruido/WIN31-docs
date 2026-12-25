/****************************************************************************

    PROGRAM: WinMine  (a.k.a. Mines, BombSquad, MineSweeper...)

****************************************************************************/

#define _WINDOWS
#include <WINDOWS.H>

#include "main.h"
#include "rtns.h"
#include "grafix.h"
#include "res.h"
#include "pref.h"
#include "util.h"
#include "sound.h"
#include "context.h"
#include "string.h"
#include "stdio.h"
#include "dos.h"

#ifndef WM_ENTERMENULOOP
#define WM_ENTERMENULOOP 0x0211
#define WM_EXITMENULOOP  0x0212
#endif

BOOL bInitMinimized;  /* Bug #13328: HACK!  Don't permit MoveWindow or  */
                      /* InvalidateRect when initially minimized.       */
                      /* 19 September 1991   Clark R. Cyr               */
HANDLE hInst;
HWND   hwndMain;
HMENU  hMenu;

BOOL fButton1Down = fFalse;
BOOL fBlock       = fFalse;
BOOL fIgnoreClick = fFalse;

int dypCaption;
int dypMenu;
int dypBorder;
int dxpBorder;

int  fStatus = (fDemo + fIcon);
BOOL fLocalPause = fFalse;
BOOL fEGA;
BOOL fAllowColor;

char szClass[cchNameMax];
char szWindowTitle[cchNameMax];

char szTime[cchNameMax];
char szDefaultName[cchNameMax];
char szHelpFileName[cchNameMax];

extern BOOL fUpdateIni;

extern int xCur;
extern int yCur;
extern int iButtonCur;

extern int xBoxMac;
extern int yBoxMac;

extern PREF Preferences;
extern int  cBoxVisit;

int dxWindow;
int dyWindow;
int dypCaption;
int dypMenu;
int dypAdjust;


BOOL fEGA;	/* TRUE if running on EGA display */

int idRadCurr = 0;

#define iPrefMax 3
#define idRadMax 3

int	rgPrefEditID[iPrefMax] =
	{ID_EDIT_MINES, ID_EDIT_HEIGHT, ID_EDIT_WIDTH};

int	rgLevelData[idRadMax][iPrefMax] = {
	{10, 8,  8, },
	{40, 16, 16,},
	{99, 16, 30,}
	};


#ifndef DEBUG
#define XYZZY
#define cchXYZZY 5
int     iXYZZY = 0;
char    szXYZZY[cchXYZZY] = "XYZZY";
extern  char rgBlk[cBlkMax];
#endif


long FAR PASCAL MainWndProc(HWND,  unsigned, WORD, LONG);
BOOL FAR PASCAL PrefDlgProc(HWND,  unsigned, WORD, LONG);
BOOL FAR PASCAL BestDlgProc(HWND,  unsigned, WORD, LONG);
BOOL FAR PASCAL EnterDlgProc(HWND,  unsigned, WORD, LONG);





/****** W I N  M A I N ******/

int PASCAL WinMain(HANDLE hInstance, HANDLE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	MSG msg;
	HANDLE hAccel;

	hInst = hInstance;

	InitConst();

        bInitMinimized = (nCmdShow == SW_SHOWMINNOACTIVE) ||
                         (nCmdShow == SW_SHOWMINIMIZED) ;

	if (hPrevInstance)
		{
		HWND hWnd = FindWindow(szClass, NULL);
		hWnd = GetLastActivePopup(hWnd);
		BringWindowToTop(hWnd);
		if (!bInitMinimized && IsIconic(hWnd))
#if 0
			ShowWindow(hWnd, SW_RESTORE);
#else
			SendMessage(hWnd, WM_SYSCOMMAND, SC_RESTORE, 0L);
#endif
		return fFalse;
		}

#ifdef NOSERVER		/*** Not in final release ***/
	{
	char  szFile[256];

	GetModuleFileName(hInst, szFile, 250);

	if (szFile[0] > 'C')
		{
		szFile[0] = 'X';
		if (!strcmp(szFile, "X:\\WINGAMES\\WINMINE\\WINMINE.EXE"))
			{
			MessageBox(GetFocus(),
				"Please copy winmine.exe and aboutwep.dll to your machine and run it from there.",
				"NO NO NO NO NO",
				MB_OK);
			return fFalse;
			}
		}
	}
#endif


#ifdef EXPIRE			/*** Not in final release ***/
	{
	struct dosdate_t ddt;

	_dos_getdate(&ddt);

	if ((ddt.month + ddt.year*12) > (9 + 1990*12))
		{
		MessageBox(GetFocus(),
			"This game has expired. Please obtain an official copy from the Windows Entertainment Package.",
			"SORRY",
			MB_OK);
		return fFalse;
		}
	}
#endif


	{
	WNDCLASS  wc;

	wc.style = NULL;
	wc.lpfnWndProc   = MainWndProc;
	wc.cbClsExtra    = 0;
	wc.cbWndExtra    = 0;
	wc.hInstance     = hInst;
	wc.hIcon         = LoadIcon(hInst, MAKEINTRESOURCE(ID_ICON_MAIN));
	wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = fEGA ? CreateSolidBrush(RGB(128, 128, 128))
		: GetStockObject(LTGRAY_BRUSH);
	wc.lpszMenuName  = NULL;
	wc.lpszClassName = szClass;

	if (!RegisterClass(&wc))
		return fFalse;
	}

	hMenu = LoadMenu(hInst, MAKEINTRESOURCE(ID_MENU));
	hAccel = LoadAccelerators(hInst, MAKEINTRESOURCE(ID_MENU_ACCEL));

	ReadPreferences();

	AdjustWindow(fCalc);

	hwndMain = CreateWindow(szClass, szWindowTitle,
		WS_OVERLAPPED | WS_MINIMIZE | WS_MINIMIZEBOX | WS_CAPTION | WS_SYSMENU,
		Preferences.xWindow-dxpBorder, Preferences.yWindow-dypAdjust,
		dxWindow+dxpBorder, dyWindow +dypAdjust,
		NULL, NULL, hInst, NULL);

	if (!hwndMain)
		{
		ReportErr(1000);
		return fFalse;
		}

	if (SetTimer(hwndMain, ID_TIMER, 1000 , NULL) == 0)
		{
		ReportErr(ID_ERR_TIMER);
		return fFalse;
		}

	if (!FInitLocal())
		{
		ReportErr(ID_ERR_MEM);
		return fFalse;
		}

	SetMenuBar(Preferences.fMenu);

	StartGame();

	if (nCmdShow == SW_MAXIMIZE)
            nCmdShow = SW_SHOWNORMAL;

	ShowWindow(hwndMain, nCmdShow);
	UpdateWindow(hwndMain);

        bInitMinimized = FALSE;

	while (GetMessage(&msg, NULL, NULL, NULL))
		{
		if (!TranslateAccelerator(hwndMain, hAccel, &msg))
			{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
			}
		}

	CleanUp();

	return (msg.wParam);
}


/****** F  L O C A L  B U T T O N ******/

BOOL FLocalButton(long lParam)
{
	BOOL fDown = fTrue;
	RECT rcCapt;
	MSG msg;

	msg.pt.x = LOWORD(lParam);
	msg.pt.y = HIWORD(lParam);

	rcCapt.right  = dxButton + (rcCapt.left = (dxWindow-dxButton) >> 1);
	rcCapt.bottom = dyButton +	(rcCapt.top = dyTopLed);

	if (!PtInRect(&rcCapt, msg.pt))
		return fFalse;

	SetCapture(hwndMain);

	DisplayButton(iButtonDown);

	ClientToScreen(hwndMain, (LPPOINT) &rcCapt.left);
	ClientToScreen(hwndMain, (LPPOINT) &rcCapt.right);

	while (fTrue)
		{
      if (PeekMessage(&msg, hwndMain, WM_MOUSEFIRST, WM_MOUSELAST, PM_REMOVE))
			{

		switch (msg.message)
			{
	   case WM_LBUTTONUP:
			if (fDown)
				{
				if (PtInRect(&rcCapt, msg.pt))
					{
					DisplayButton(iButtonCur = iButtonHappy);
					StartGame();
					}
				}
			ReleaseCapture();
			return fTrue;

	   case WM_MOUSEMOVE:
			if (PtInRect(&rcCapt, msg.pt))
		   	{
				if (!fDown)
					{
               fDown = fTrue;
					DisplayButton(iButtonDown);
					}
				}
			else
				{
				if (fDown)
					{
               fDown = fFalse;
					DisplayButton(iButtonCur);
					}
				}
		default:
			;
			}	/* switch */
		}	

    	}	/* while */
}



/****** F I X  M E N U S ******/

void FixMenus(void)
{
	CheckEm(IDM_BEGIN,  Preferences.iGameType == iGameBegin);
	CheckEm(IDM_INTER,  Preferences.iGameType == iGameInter);
	CheckEm(IDM_EXPERT, Preferences.iGameType == iGameExpert);
	CheckEm(IDM_CUSTOM, Preferences.iGameType == iGameOther);

        if (fAllowColor)
	    CheckEm(IDM_COLOR,  Preferences.fColor);
        else
	    EnableMenuItem(hMenu, IDM_COLOR,
                                  MF_BYCOMMAND | MF_DISABLED | MF_GRAYED);

	CheckEm(IDM_MARK,   Preferences.fMark);

#ifdef NOISEY
	CheckEm(IDM_SOUND,  Preferences.fSound);
#endif
}



/****** D O  P R E F ******/

void DoPref(void)
{
	FARPROC lpProcPref = MakeProcInstance(PrefDlgProc, hInst);

	DialogBox(hInst, MAKEINTRESOURCE(ID_DLG_PREF), hwndMain, lpProcPref);
	FreeProcInstance(lpProcPref);
	Preferences.iGameType = iGameOther;
	FixMenus();
	fUpdateIni = fTrue;
	StartGame();
}


/****** D O  E N T E R  N A M E ******/

void DoEnterName(void)
{
	FARPROC lpProcEnter = MakeProcInstance(EnterDlgProc, hInst);
	DialogBox(hInst, MAKEINTRESOURCE(ID_DLG_ENTER), hwndMain, lpProcEnter);
	FreeProcInstance(lpProcEnter);
	fUpdateIni = fTrue;
}


/****** D O  D I S P L A Y  B E S T ******/

void DoDisplayBest(void)
{
	FARPROC lpProcBest = MakeProcInstance(BestDlgProc, hInst);
	DialogBox(hInst, MAKEINTRESOURCE(ID_DLG_BEST), hwndMain, lpProcBest);
	FreeProcInstance(lpProcBest);
}

				
/****** M A I N  W N D  P R O C ******/

long FAR PASCAL MainWndProc(HWND hWnd, unsigned message, WORD wParam, LONG lParam)
{
	switch (message)
		{
	case WM_MOVE:
		if (!fStatusIcon)
			{
			Preferences.xWindow = 1+LOWORD(lParam);
			Preferences.yWindow = 1+HIWORD(lParam);
			}	
		break;

	case WM_SYSCOMMAND:
		switch (wParam & 0xFFF0)
			{
		case SC_MINIMIZE:
			PauseGame();
			SetStatusPause;
			SetStatusIcon;
			break;
			
		case SC_RESTORE:
			ClrStatusPause;
			ClrStatusIcon;
			ResumeGame();
			break;

		default:
			break;
			}
			
		break;


	case WM_COMMAND:

{	/**** MENUS ****/

		switch (wParam)
			{
	case IDM_NEW:
		StartGame();
		break;
				 	 	
/** IDM_NEW **/
	case IDM_EXIT:
		DestroyWindow(hWnd);
		break;

/** IDM_SKILL **/
	case IDM_BEGIN:
	case IDM_INTER:
	case IDM_EXPERT:
		Preferences.iGameType = wParam - IDM_BEGIN;
		Preferences.Mines  = rgLevelData[Preferences.iGameType][0];
		Preferences.Height = rgLevelData[Preferences.iGameType][1];
		Preferences.Width  = rgLevelData[Preferences.iGameType][2];
		StartGame();
		goto LUpdateMenu;

	case IDM_CUSTOM:
		DoPref();
		break;

/** IDM_OPTIONS **/
#ifdef NOISEY
	case IDM_SOUND:
		if (Preferences.fSound)
			{
			EndTunes();
			Preferences.fSound = fFalse;
			}
		else
			{
			Preferences.fSound = FInitTunes();
			}
		goto LUpdateMenu;
#endif

	case IDM_COLOR:
		Preferences.fColor = !Preferences.fColor;
		//FreeBitmaps();
		if (!FLoadBitmaps())
			{
			ReportErr(ID_ERR_MEM);
			DestroyWindow(hWnd);
			break;
			}
		DisplayScreen();
		goto LUpdateMenu;

	case IDM_MARK:
		Preferences.fMark = !Preferences.fMark;
/* IE	goto LUpdateMenu;	*/

LUpdateMenu:
		fUpdateIni = fTrue;
		FixMenus();
		break;

	case IDM_BEST:
		DoDisplayBest();
		break;


/** IDM_HELP **/
	case IDM_INDEX:
		DoHelp(HELP_INDEX, 0L);
		break;

	case IDM_SEARCH:
		DoHelp(HELP_PARTIALKEY, (DWORD)(LPSTR)"");
		break;

	case IDM_HELP_HELP:
		DoHelp(HELP_HELPONHELP, 0L);
		break;

	case IDM_HELP_ABOUT:
		DoAbout();
		return NULL;

	default:
		break;
			}

} /**** END OF MENUS ****/

		break;



	case WM_KEYDOWN:
		switch (wParam)
			{
		case VK_ESCAPE:
			SetStatusPanic;
			PostMessage(hwndMain, WM_SYSCOMMAND, SC_MINIMIZE, 0L);
			break;

#if 0
		case VK_F1:
			DoHelp(HELP_INDEX, 0L);
			break;

		case VK_F2:
			StartGame();
			break;

		case VK_F3:
			break;

#endif
		case VK_F4:
			if (FSoundSwitchable())
				if (FSoundOn())
					{
					EndTunes();
					Preferences.fSound = fsoundOff;
					}
				else
					Preferences.fSound = FInitTunes();
			break;

		case VK_F5:
			if (FMenuSwitchable())
				SetMenuBar(fmenuOff);
			break;

		case VK_F6:
			if (FMenuSwitchable())
				SetMenuBar(fmenuOn);
			break;

#ifdef XYZZY
		case VK_SHIFT:
			if (iXYZZY >= cchXYZZY)
				iXYZZY ^= 20;
			break;

		default:
			if (iXYZZY < cchXYZZY)
				iXYZZY = (szXYZZY[iXYZZY] == (char) wParam) ? iXYZZY+1 : 0;
			break;

#else
		default:
			break;
#endif
			}	
		break;

	case WM_DESTROY:
		KillTimer(hwndMain, ID_TIMER);
		DoHelp(HELP_QUIT, 0L);
		PostQuitMessage(0);
		// FALL THROUGH to WM_ENDSESSION

	case WM_ENDSESSION:
		if (fUpdateIni)
			WritePreferences();
		break;


	case WM_MBUTTONDOWN:
		if (fIgnoreClick)
			{
			fIgnoreClick = fFalse;
			return NULL;
			}

		if (!fStatusPlay)
			break;

		fBlock = fTrue;
		goto LBigStep;

	case WM_LBUTTONDOWN:

		if (fIgnoreClick)
			{
			fIgnoreClick = fFalse;
			return NULL;
			}

		if (FLocalButton(lParam))
			return NULL;

		if (!fStatusPlay)
			break;
		fBlock = (wParam & (MK_SHIFT | MK_RBUTTON)) ? fTrue : fFalse;

LBigStep:
		SetCapture(hWnd);
		fButton1Down = fTrue;

		xCur = -1;
		yCur = -1;
		DisplayButton(iButtonCaution);

	case WM_MOUSEMOVE:
		if (fButton1Down)
			{
			if (fStatus & fPlay)
				TrackMouse(xBoxFromXpos(LOWORD(lParam)), yBoxFromYpos(HIWORD(lParam)) );
			else
				goto LFixTimeOut;
			}
#ifdef XYZZY
		else if (iXYZZY != 0)
			if (((iXYZZY == cchXYZZY) && (wParam & MK_CONTROL))
			   ||(iXYZZY > cchXYZZY))
			{
			xCur = xBoxFromXpos(LOWORD(lParam));
			yCur = yBoxFromYpos(HIWORD(lParam));
			if (fInRange(xCur, yCur))
				{
				HDC hDC = GetDC(GetDesktopWindow());
				SetPixel(hDC, 0, 0, fISBOMB(xCur, yCur) ? 0L : 0x00FFFFFFL);
				ReleaseDC(GetDesktopWindow(), hDC);
				}
			}
#endif
		break;

	case WM_RBUTTONUP:
	case WM_MBUTTONUP:
	case WM_LBUTTONUP:
		if (fButton1Down)
			{
LFixTimeOut:
			fButton1Down = fFalse;
			ReleaseCapture();
			if (fStatus & fPlay)
				DoButton1Up();
			else
				TrackMouse(-2,-2);
			}
		break;

	case WM_RBUTTONDOWN:
		if (fIgnoreClick)
			{
			fIgnoreClick = fFalse;
			return NULL;
			}

		if(!fStatusPlay)
			break;

		if (fButton1Down)
			{
			TrackMouse(-3,-3);
			fBlock = fTrue;
			PostMessage(hwndMain, WM_MOUSEMOVE, wParam, lParam);
			}
		else if (wParam & MK_LBUTTON)
			goto LBigStep;
		else if (!fLocalPause)
			MakeGuess(xBoxFromXpos(LOWORD(lParam)), yBoxFromYpos(HIWORD(lParam)) );
		return NULL;

	case WM_ACTIVATE:
		if (wParam == 2)	/* Window is being activated by a mouse click */
			fIgnoreClick = fTrue;
		break;

	case WM_TIMER:
#ifdef CHEAT
		if (!fLocalPause)
#endif
			DoTimer();
		return NULL;

	case WM_ENTERMENULOOP:
		fLocalPause = fTrue;
		break;

	case WM_EXITMENULOOP:
		fLocalPause = fFalse;
		break;

	case WM_PAINT:
		{
		PAINTSTRUCT ps;
		HDC hDC = BeginPaint(hWnd,&ps);

		DrawScreen(hDC);

		EndPaint(hWnd, &ps);
		}
		return NULL;

	default:
		break;

    }

	return (DefWindowProc(hWnd, message, wParam, lParam));
}




/****** DIALOG PROCEDURES ******/

/*** P R E F  D L G  P R O C ***/

BOOL FAR PASCAL PrefDlgProc(HWND hDlg, unsigned message, WORD wParam, LONG lParam)
{
	switch (message)
		{
	case WM_INITDIALOG:
		SetDlgItemInt(hDlg, ID_EDIT_HEIGHT, Preferences.Height ,fFalse);
		SetDlgItemInt(hDlg, ID_EDIT_WIDTH,  Preferences.Width  ,fFalse);
		SetDlgItemInt(hDlg, ID_EDIT_MINES,  Preferences.Mines  ,fFalse);
		return (fTrue);

	case WM_COMMAND:
		switch(wParam)
			{
		case ID_BTN_OK:
		case IDOK:
			{
			Preferences.Height = GetDlgInt(hDlg, ID_EDIT_HEIGHT, 8, fEGA ? 16 : 24);
			Preferences.Width  = GetDlgInt(hDlg, ID_EDIT_WIDTH,  8, 30);
			Preferences.Mines  = GetDlgInt(hDlg, ID_EDIT_MINES,  10,
				min(999, (Preferences.Height-1) * (Preferences.Width-1) ) );

			}

			/* Fall Through & Exit */

		case ID_BTN_CANCEL:
		case IDCANCEL:
			EndDialog(hDlg, fTrue);	      /* Exits the dialog box	     */
			return fTrue;

		default:
			break;
			}
		}

	return (fFalse);			/* Didn't process a message    */
}


/*** S E T  D T E X T ***/

void SetDText(HWND hDlg, int id, int time, char far * szName)
{
	char sz[cchNameMax];

	wsprintf(sz, szTime, time);
	SetDlgItemText(hDlg, id, (LPSTR) sz);
	SetDlgItemText(hDlg, id+1, szName);
}


/****** B E S T  D L G  P R O C ******/

BOOL FAR PASCAL BestDlgProc(HWND hDlg, unsigned message, WORD wParam, LONG lParam)
{
	switch (message)
		{
	case WM_INITDIALOG:
LReset:	
		SetDText(hDlg, ID_TIME_BEGIN, Preferences.rgTime[iGameBegin],   (LPSTR) Preferences.szBegin);
		SetDText(hDlg, ID_TIME_INTER, Preferences.rgTime[iGameInter],   (LPSTR) Preferences.szInter);
		SetDText(hDlg, ID_TIME_EXPERT, Preferences.rgTime[iGameExpert], (LPSTR) Preferences.szExpert);
		return (fTrue);

	case WM_COMMAND:
		switch(wParam)
			{
		case ID_BTN_RESET:
			Preferences.rgTime[iGameBegin] = Preferences.rgTime[iGameInter]
				= Preferences.rgTime[iGameExpert] = 999;
			lstrcpy((LPSTR) Preferences.szBegin,  (LPSTR) szDefaultName);
			lstrcpy((LPSTR) Preferences.szInter,  (LPSTR) szDefaultName);
			lstrcpy((LPSTR) Preferences.szExpert, (LPSTR) szDefaultName);
			fUpdateIni = fTrue;
			goto LReset;
			
		case ID_BTN_OK:
		case IDOK:
		case ID_BTN_CANCEL:
		case IDCANCEL:
			EndDialog(hDlg, fTrue);	      /* Exits the dialog box	     */
			return fTrue;

		default:
			break;
			}
		}

	return (fFalse);			/* Didn't process a message    */
}



/****** E N T E R  D L G  P R O C ******/

BOOL FAR PASCAL EnterDlgProc(HWND hDlg, unsigned message, WORD wParam, LONG lParam)
{

	switch (message)
		{
	case WM_INITDIALOG:
		{
		char sz[cchMsgMax];

		LoadSz(Preferences.iGameType+ID_MSG_BEGIN, sz);

		SetDlgItemText(hDlg, ID_TEXT_BEST, sz);

		SetDlgItemText(hDlg, ID_EDIT_NAME, 
			(Preferences.iGameType == iGameBegin) ? (LPSTR) Preferences.szBegin :
			(Preferences.iGameType == iGameInter) ? (LPSTR) Preferences.szInter :
			 (LPSTR) Preferences.szExpert);
		}
		return (fTrue);

	case WM_COMMAND:
		switch(wParam)
			{
		case ID_BTN_OK:
		case IDOK:
		case ID_BTN_CANCEL:
		case IDCANCEL:

			GetDlgItemText(hDlg, ID_EDIT_NAME,
				(Preferences.iGameType == iGameBegin) ? (LPSTR) Preferences.szBegin :
				(Preferences.iGameType == iGameInter) ? (LPSTR) Preferences.szInter :
				 (LPSTR) Preferences.szExpert, cchNameMax);

			EndDialog(hDlg, fTrue);	      /* Exits the dialog box	     */
			return fTrue;

		default:
			break;
			}
		}

	return (fFalse);			/* Didn't process a message    */
}





/****** A D J U S T  W I N D O W ******/

void AdjustWindow(int fAdjust)
{
	REGISTER t;
	RECT rect;

	dypAdjust = dypCaption;
	if (FMenuOn())
		dypAdjust += dypMenu;

	dxWindow = dxBlk * xBoxMac + dxGridOff + dxRightSpace;
	dyWindow = dyBlk * yBoxMac + dyGridOff + dyBottomSpace;

	if ((t = Preferences.xWindow+dxWindow - GetSystemMetrics(SM_CXSCREEN)) > 0)
		{
		fAdjust |= fResize;
		Preferences.xWindow -= t;
		}

	if ((t = Preferences.yWindow+dyWindow - GetSystemMetrics(SM_CYSCREEN)) > 0)
		{
		fAdjust |= fResize;
		Preferences.yWindow -= t;
		}

        if (!bInitMinimized)
          {
	if (fAdjust & fResize)
		{
		MoveWindow(hwndMain, Preferences.xWindow - dxpBorder,
			Preferences.yWindow - dypAdjust,
			dxWindow+dxpBorder, dyWindow + dypAdjust, fTrue);
		}

	if (fAdjust & fDisplay)
		{
		SetRect(&rect, 0, 0, dxWindow, dyWindow);
		InvalidateRect(hwndMain, &rect, fTrue);
		}
          }
}


