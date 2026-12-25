/**************************************************************************
 *  TESTW.C
 *
 *		Tests the version stamping API in DLL form.
 *
 **************************************************************************/

#include <stdio.h>
#undef NULL
#include <windows.h>
#include <string.h>
#include <commdlg.h>
#include "..\ver.h"
#include "testw.h"

// ** Symbols

// ** Function prototypes

#undef NOEXPORT
#define NOEXPORT static

	LONG FAR PASCAL WndProc(
		HWND hWnd,
		int iMessage,
		WORD wParam,
		LONG lParam);

	BOOL FAR PASCAL DialogProc(
		HWND hwnd,
		WORD wMessage,
		WORD wParam,
		LONG lParam);

	NOEXPORT void DisplayFileInfo(
		HWND hwnd);

	NOEXPORT void TestBase37(
		HWND hwnd);


// ** Global variables
	short xScreen;
	short yScreen;
	short xChar;
	short yChar;
	HANDLE hInst;
	HWND hwndList;
	char szText[80];
	HWND hwndMain;


//  WinMain
//		Main function called by windows startup code.
//

int PASCAL WinMain(
	HANDLE hInstance,
	HANDLE hPrevInstance,
	LPSTR lpszCmdLine,
	int nCmdShow)
{
	static char szAppName[] = "TestW";
	HWND hwnd;
	MSG msg;
	WNDCLASS wndclass;

	if (!hPrevInstance)
	{
		wndclass.style = 0L;
		wndclass.lpfnWndProc = WndProc;
		wndclass.cbClsExtra = 0;
		wndclass.cbWndExtra = 0;
		wndclass.hInstance = hInstance;
		wndclass.hIcon = LoadIcon(NULL, IDI_EXCLAMATION);
		wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
		wndclass.hbrBackground = (HBRUSH) (COLOR_WINDOW + 1);
		wndclass.lpszMenuName = MAKEINTRESOURCE(ID_MENU);
		wndclass.lpszClassName = szAppName;

		if (!RegisterClass(&wndclass))
			return FALSE;
	}

	xScreen = GetSystemMetrics(SM_CXSCREEN);
	yScreen = GetSystemMetrics(SM_CYSCREEN);

	hwnd = CreateWindow(
		szAppName,				// Window class name
		"Version Stamp Test",	// Window caption
		WS_OVERLAPPEDWINDOW,	// Window style
		CW_USEDEFAULT,			// Initial X position
		0,						// Initial Y position
		CW_USEDEFAULT,			// Initial X size
		0,						// Initial Y size
		NULL,					// Parent window handle
		NULL,					// Window menu handle
		hInstance,				// Program instance handle
		NULL);					// Create parameters

	ShowWindow(hwnd, nCmdShow);
	UpdateWindow(hwnd);

	hwndMain = hwnd;
	hInst = hInstance;

	while (GetMessage(&msg, NULL, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return msg.wParam;
}


LONG FAR PASCAL WndProc(
	HWND hwnd,
	int nMessage,
	WORD wParam,
	LONG lParam)
{
	PAINTSTRUCT ps;
	HDC hDC;
	TEXTMETRIC tm;
	WORD wLine;

	switch (nMessage)
	{
	case WM_CREATE:

		// Get static constants
		hDC = GetDC(hwnd);
		GetTextMetrics(hDC, &tm);
		xChar = tm.tmAveCharWidth;
		yChar = tm.tmHeight + tm.tmExternalLeading;
		ReleaseDC(hwnd, hDC);

		// Create child controls
		hwndList = CreateWindow(
			"listbox",
			NULL,
			WS_CHILD | WS_VISIBLE | WS_VSCROLL,
			xChar / 2, yChar / 2, 0, 0,
			hwnd, 1, hInst, NULL);
		break;

	case WM_SIZE:
		MoveWindow(hwndList, xChar / 2, yChar / 2, LOWORD(lParam) - xChar,
			(HIWORD(lParam) - yChar), TRUE);
		UpdateWindow(hwndList);
		return 0L;

	case WM_COMMAND:
		switch (wParam)
		{
		case IDM_TEST_1:
			return DisplayFileInfo(hwnd);

		case IDM_TEST_2:
			return TestBase37(hwnd);

		case IDM_EXIT:
			SendMessage(hwnd, WM_CLOSE, 0, 0L);
			break;
		}
		break;

	case WM_DESTROY:
		PostQuitMessage(0);
		break;

	default:
		return DefWindowProc(hwnd, nMessage, wParam, lParam);
	}

	return 0L;
}


/*  DisplayFileInfo
 *		Display file version information.
 */

NOEXPORT void DisplayFileInfo(
	HWND hwnd)
{
	DWORD dwResLen;
	DWORD dwResOffset;
	VS_VERSION *pVersion;
	BOOL bRetValue;
	char szBase37[8];
	BASE37 b37;
	char *pstr;
	OPENFILENAME sOpenFile;
	char szFileName[256];
	char *szFileTypes[] =
	{
		"Windows (.EXE)", "*.exe",
		"DOS (.VER)", "*.ver",
		""
	};

	// Fill the common dialog structure
	*szFileName = '\0';
	sOpenFile.lStructSize = sizeof (OPENFILENAME);
	sOpenFile.hwndOwner = hwnd;
	sOpenFile.lpstrFilter = (LPSTR)*szFileTypes;
	sOpenFile.lpstrCustomFilter = NULL;
	sOpenFile.nMaxCustFilter = 0;
	sOpenFile.nFilterIndex = 1;
	sOpenFile.lpstrFile = szFileName;
	sOpenFile.nMaxFile = 255;
	sOpenFile.lpstrInitialDir = NULL;
	sOpenFile.lpstrTitle = NULL;
	sOpenFile.Flags = 0L;

	// Call the dialog function
#if 0
	if (!GetOpenFileName(&sOpenFile))
		return;
#else
	lstrcpy(szFileName, "vertest.ver");
#endif

#if 0
	/* Get the resource length */
	dwResLen = GetFileResourceSize(szFileName, VS_FILE_INFO, VS_VERSION_INFO,
		&dwResOffset);
#else
#if 0
	dwResLen = GetFileVersionInfoSize(szFileName, &dwResOffset);
#endif
#endif

#if 0
	/* If we failed, tell the user and get out */
	if (!dwResLen)
	{
		SendMessage(hwndList, WM_SETREDRAW, FALSE, 0L);
		SendMessage(hwndList, LB_RESETCONTENT, 0, 0L);
		lstrcpy(szText, "File or version info inside file not found");
		SendMessage(hwndList, LB_ADDSTRING, 0, (LONG)(LPSTR)szText);
		SendMessage(hwndList, WM_SETREDRAW, TRUE, 0L);
		return;
	}

	/* Allocate some memory for this structure */
	pVersion = (VS_VERSION *)LocalAlloc(LMEM_FIXED | LMEM_ZEROINIT,
	      LOWORD(dwResLen));
#else
	pVersion = (VS_VERSION *)LocalAlloc(LMEM_FIXED | LMEM_ZEROINIT,
	      sizeof(VS_VERSION)+5);
#endif
	if (!pVersion)
		return;

	/* Now read the version structure */
#if 0
	bRetValue = GetFileResource(szFileName, VS_FILE_INFO, VS_VERSION_INFO,
		dwResOffset, dwResLen, (LPSTR)pVersion);
#else
        bRetValue = GetFileVersionInfo(szFileName, 0,
	      sizeof(VS_VERSION), (LPSTR)pVersion);
#endif

	/* Now display the information */
	SendMessage(hwndList, WM_SETREDRAW, FALSE, 0L);
	SendMessage(hwndList, LB_RESETCONTENT, 0, 0L);
	sprintf(szText, "Return value = %d", bRetValue);
	SendMessage(hwndList, LB_ADDSTRING, 0, (LONG)(LPSTR)szText);
	Base37ToString(szBase37, pVersion->b37Version, B37_NOPADDED);
	sprintf(szText, "Base37 version = %s", szBase37);
	SendMessage(hwndList, LB_ADDSTRING, 0, (LONG)(LPSTR)szText);
	Base37ToString(szBase37, pVersion->b37SecondaryVersion, B37_NOPADDED);
	sprintf(szText, "Base37 secondary version = %s", szBase37);
	SendMessage(hwndList, LB_ADDSTRING, 0, (LONG)(LPSTR)szText);
	sprintf(szText, "File flags = %08lX", pVersion->dwFileFlags);
	SendMessage(hwndList, LB_ADDSTRING, 0, (LONG)(LPSTR)szText);
	sprintf(szText, "File type  = %08lX", pVersion->dwFileType);
	SendMessage(hwndList, LB_ADDSTRING, 0, (LONG)(LPSTR)szText);
	sprintf(szText, "Product Name = %s", pVersion->sz);
	SendMessage(hwndList, LB_ADDSTRING, 0, (LONG)(LPSTR)szText);
	pstr = pVersion->sz + strlen(pVersion->sz) + 1;
	sprintf(szText, "Company Name = %s", pstr);
	SendMessage(hwndList, LB_ADDSTRING, 0, (LONG)(LPSTR)szText);
	pstr += strlen(pstr) + 1;
	sprintf(szText, "Original Filename = %s", pstr);
	SendMessage(hwndList, LB_ADDSTRING, 0, (LONG)(LPSTR)szText);
	SendMessage(hwndList, WM_SETREDRAW, TRUE, 0L);
}


/*  TestBase37
 *		Tests Base37 routines by converting version numbers both ways.
 */

NOEXPORT void TestBase37(
	HWND hwnd)
{
	FARPROC lpDlg;

	/* Display the dialog box */
	lpDlg = MakeProcInstance((FARPROC)DialogProc, hInst);
	DialogBox(hInst, MAKEINTRESOURCE(IDD_BASE37), hwnd, lpDlg);
	FreeProcInstance(lpDlg);
}


/*  DialogProc
 *		Handles the Base37 Test dialog box
 */

BOOL FAR PASCAL DialogProc(
	HWND hDlg,
	WORD wMessage,
	WORD wParam,
	LONG lParam)
{
	HWND hwnd;
	WORD wLen;
	WORD wFlag;
	char szBase37[8];
	BASE37 b37;

	switch (wMessage)
	{
	case WM_INITDIALOG:

		/* Clear the edit control */
		SetDlgItemText(hDlg, IDC_EDIT, "");
		
		/* Give the edit control the focus */
		SetFocus(GetDlgItem(hDlg, IDC_EDIT));

		/* Turn the Compute button off */
		EnableWindow(GetDlgItem(hDlg, IDC_COMPUTE), FALSE);

		/* Clear the targets of computation */
		SetDlgItemText(hDlg, IDC_RESULT, "");
		SetDlgItemText(hDlg, IDC_RECONVERT, "");

		/* Uncheck the leading zeros button */
		CheckDlgButton(hDlg, IDC_ZEROS, 0);

		/* Flag that we set the focus */
		return FALSE;

	case WM_COMMAND:
		switch (wParam)
		{
		case IDC_EDIT:
			/* We only care about the EN_CHANGE message */
			if (HIWORD(lParam) != EN_CHANGE)
				return FALSE;
			
			/* The buffer is being changed.  See if we should enable/disable
			 *	the compute button.
			 */
			hwnd = GetDlgItem(hDlg, IDC_EDIT);
			wLen = GetWindowTextLength(hwnd);
			wFlag = IsWindowEnabled(GetDlgItem(hDlg, IDC_COMPUTE));
			if (wLen && !wFlag)
				EnableWindow(GetDlgItem(hDlg, IDC_COMPUTE), TRUE);
			else if (!wLen && wFlag)
				EnableWindow(GetDlgItem(hDlg, IDC_COMPUTE), FALSE);

			/* Say we didn't process this */
			return FALSE;

		case IDC_COMPUTE:

			/* Output the Base37 and reconverted string output */
			GetDlgItemText(hDlg, IDC_EDIT, szBase37, 8);
			b37 = Base37FromString(szBase37);
			sprintf(szText, "0x%08lX", b37);
			SetDlgItemText(hDlg, IDC_RESULT, szText);
			Base37ToString(szBase37, b37, IsDlgButtonChecked(hDlg, IDC_ZEROS));
			SetDlgItemText(hDlg, IDC_RECONVERT, szBase37);
			EnableWindow(GetDlgItem(hDlg, IDC_COMPUTE), FALSE);
			SetDlgItemText(hDlg, IDC_EDIT, "");
			SetFocus(GetDlgItem(hDlg, IDC_EDIT));
			return FALSE;

		case IDCANCEL:
		case IDC_DONE:
			EndDialog(hDlg, NULL);
			return TRUE;
		}
		break;
	}

	/* We didn't handle the message */
	return FALSE;
}
