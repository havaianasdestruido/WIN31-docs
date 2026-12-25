/****************************************************************************

    PROGRAM: CharMap

    PURPOSE: Utility providing users an easy interface for selecting special
             characters.

    COMMENTS:
        Created by MikeSch (7-16-91)
        Partially derived from WinWord 2.0 Insert.Symbol dialog.

****************************************************************************/

#define WIN31
#include "windows.h"
#include "charmap.h"
#include "stdlib.h"

/*
 * Macros
 */
#define FMagData(psycm) ((psycm)->xpMagCurr != 0)
#define abs(x) (((x) >= 0) ? (x) : (-(x)))

/*
 * Useful constants.
 */
#define STATUSPOINTSIZE          8      // Point size of status bar font.
#define DX_BITMAP               20      // Width of TT bitmap.
#define DY_BITMAP               12      // Height of TT bitmap.
#define BACKGROUND	0x000000FF	// bright blue
#define BACKGROUNDSEL	0x00FF00FF	// bright purple
#define BUTTONFACE	0x00C0C0C0	// bright grey
#define BUTTONSHADOW	0x00808080	// dark grey


/*
 * Globals.
 */
HANDLE hInst;
FARPROC lpCharMapFunc;
int cchSymRow = 32;          // Number of characters across the character grid.
int cchSymCol = 7;           // Number of rows in the character grid.
UCHAR chSymFirst = 32;
UCHAR chSymLast  = 255;
SYCM sycm;                   // Tons of data need to do char grid painting.
WORD wCFRichText = 0;        // Private clipboard format, rich text format.
HFONT hFontClipboard = NULL; // Tells us which font is in the clipboard.
HANDLE hstrClipboard = NULL; // Contains the string which is in the clipboard.
BOOL fDelClipboardFont = FALSE; // The clipboard font needs to be deleted.
int iControl = ID_CHARGRID;  // Index indicating which control has focus.
HBITMAP hbmFont = NULL;      // TT bitmap drawn before font facenames in combo.
void (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL);  // Pen windows stuff
char szPenReg[] = "RegisterPenApp";                 // Pen windows stuff
LONG lEditSel = 0;           // Contains the selection range of the EC.

// Useful window handles.
HWND hwndDialog;
HWND hwndCharGrid;

// Data used to draw the status bar.
RECT rcStatusLine;                        // Bounding rect for status bar.
int dyStatus;                             // Height of status bar.
int dxHelpField;                          // Width of help window.
int dxKeystrokeField;                     // Width of keystroke window.
char szKeystrokeText[30];                 // Buffer for keystroke text.
char szSpace[15];                         // Strings for keystroke description.
char szCtrl[15];
char szCtrlAlt[25];
char szShiftCtrlAlt[25];
char szAlt[15];
int iKeystrokeTextStart;                  // Place to start appending text to above.
HFONT hfontStatus;                        // Font used for text of status bar.

/****************************************************************************

    FUNCTION: WinMain(HANDLE, HANDLE, LPSTR, int)

    PURPOSE: calls initialization function, processes message loop, cleanup.

    COMMENTS:

****************************************************************************/

int PASCAL WinMain(hInstance, hPrevInstance, lpCmdLine, nCmdShow)
HINSTANCE hInstance;
HINSTANCE hPrevInstance;
LPCSTR lpCmdLine;
int nCmdShow;
{
    MSG msg;

    // General initialization.
    if (!hPrevInstance) {
	if (!InitApplication(hInstance))
	    return (FALSE);
    }

    #ifdef ONLY_ONE_INSTANCE
      else {
        GetInstanceData(hPrevInstance, (PSTR)&hwndDialog, sizeof(hwndDialog));
        if (IsIconic(hwndDialog))
            ShowWindow(hwndDialog, SW_RESTORE);
        else
            SetActiveWindow(hwndDialog);
        return(FALSE);
    }
    #endif

    // Perform initialization for this instance.
    if (!InitInstance(hInstance, nCmdShow)) {
        if (lpfnRegisterPenApp)
            (*lpfnRegisterPenApp)(1, FALSE);
        return (FALSE);
    }

    while (GetMessage(&msg,
	    NULL,
	    NULL,
	    NULL))
    {
        // Filter for possible tabs now to implement context sensitive help.
        if (msg.message == WM_KEYDOWN)
            if (!UpdateHelpText(&msg, NULL))
                continue;

        // Main message loop.
        if (!IsDialogMessage(hwndDialog, &msg)) {
	    TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    // Free up some stuff.
    if (lpCharMapFunc)
        FreeProcInstance(lpCharMapFunc);
    if (hfontStatus)
        DeleteObject(hfontStatus);
    if (hbmFont)
        DeleteObject(hbmFont);
    if (lpfnRegisterPenApp)
        (*lpfnRegisterPenApp)(1, FALSE);

    return (msg.wParam);
}


/****************************************************************************

    FUNCTION: InitApplication(HANDLE)

    PURPOSE: Initializes window data and registers window class

    COMMENTS:

****************************************************************************/

BOOL InitApplication(hInstance)
HANDLE hInstance;
{
    WNDCLASS  wc;

    /*
     * Register a window class that we will use to draw the character grid
     * into.
     */
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = CharGridWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = COLOR_WINDOW + 1;
    wc.lpszMenuName =  NULL;
    wc.lpszClassName = "CharGridWClass";

    if (!RegisterClass(&wc))
        return (FALSE);

    wc.style = 0;
    wc.lpfnWndProc = DefDlgProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = DLGWINDOWEXTRA;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDIC_CHARMAP));
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = COLOR_WINDOW + 1;
    wc.lpszMenuName =  NULL;
    wc.lpszClassName = "MyDlgClass";

    if (!RegisterClass(&wc))
        return (FALSE);
}

/****************************************************************************

    FUNCTION:  InitInstance(HANDLE, int)

    PURPOSE:  Does some initialization and creates main window which is a
              dialog.

    COMMENTS:

****************************************************************************/

BOOL InitInstance(hInstance, nCmdShow)
HANDLE          hInstance;
int             nCmdShow;
{
    // Let them know we're pen aware.
    if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS), szPenReg))
        (*lpfnRegisterPenApp)(1, TRUE);

    // Save the instance handle in a global variable.
    hInst = hInstance;

    // This font will be used to paint the status line.
    hfontStatus = CreateFont(-PointsToHeight(STATUSPOINTSIZE), 0, 0, 0, 400, 0, 0, 0,
                     ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                     DEFAULT_QUALITY, VARIABLE_PITCH | FF_SWISS, "Helv");
    dyStatus = 2 * PointsToHeight(STATUSPOINTSIZE);

    // Store the procedure-instance away so we can free it on exit.
    if (!(lpCharMapFunc = MakeProcInstance((FARPROC)CharMapWndProc, hInstance)))
        return (FALSE);

    // Create a main window for this application instance.
    if (!(hwndDialog = CreateDialog(hInstance, "CharMap", NULL,
                              lpCharMapFunc)))
        return (FALSE);

    /*
     * Initialize some strings used for the Keystroke status bar field.
     */
    // For international purposes, this string could be length 0.
    LoadString(hInst, IDS_KEYSTROKE, (LPSTR)szKeystrokeText,
               sizeof(szKeystrokeText));
    if (!LoadString(hInst, IDS_SPACE, (LPSTR)szSpace, sizeof(szSpace)))
        return (FALSE);
    if (!LoadString(hInst, IDS_CTRL, (LPSTR)szCtrl, sizeof(szCtrl)))
        return (FALSE);
    if (!LoadString(hInst, IDS_CTRLALT, (LPSTR)szCtrlAlt, sizeof(szCtrlAlt)))
        return (FALSE);
    if (!LoadString(hInst, IDS_SHIFTCTRLALT, (LPSTR)szShiftCtrlAlt,
                    sizeof(szShiftCtrlAlt)))
        return (FALSE);
    if (!LoadString(hInst, IDS_ALT, (LPSTR)szAlt, sizeof(szAlt)))
        return (FALSE);

    // Store the index to where we start adding status line text changes.
    iKeystrokeTextStart = lstrlen(szKeystrokeText);

    /*
     * Initialize keystroke text, make the window visible,
     * update its client area, and return "success".
     */
    UpdateKeystrokeText(NULL, sycm.chCurr, FALSE);
    ShowWindow(hwndDialog, nCmdShow);
    UpdateWindow(hwndDialog);
    return (TRUE);

}

/****************************************************************************

    FUNCTION: CharMapWndProc(HWND, UINT, WPARAM, LPARAM)

    PURPOSE:  Processes messages for the main window.

    COMMENTS: This window is a dialog box.

****************************************************************************/

long FAR PASCAL CharMapWndProc(hWnd, message, wParam, lParam)
HWND hWnd;
UINT message;
WPARAM wParam;
LPARAM lParam;
{
    switch (message) {
	case WM_INITDIALOG:
            {
            RECT rectParent, rectTopRightControl;

            /*
             * Create the character grid with dimensions which just fit inside
             * the space allowed in the dialog.  When it processes the
             * WM_CREATE message it will be sized and centered more accurately.
             */
            GetClientRect(hWnd, &rectParent);
            GetWindowRect(GetDlgItem(hWnd, ID_CLOSE), &rectTopRightControl);
            ScreenToClient(hWnd, (LPPOINT)&(rectTopRightControl.left));
            ScreenToClient(hWnd, (LPPOINT)&(rectTopRightControl.right));

            if (!(hwndCharGrid =
                CreateWindow("CharGridWClass", NULL, WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                         1,
                         rectTopRightControl.bottom + 1,
                         rectTopRightControl.left - 1,
                         rectParent.bottom - rectTopRightControl.bottom - dyStatus - 1,
                         hWnd, ID_CHARGRID, hInst, NULL))) {
                DestroyWindow(hWnd);
                break;
            }

            // Initialize the status line data.
            dxHelpField = 22 * rectParent.right / 32;
            dxKeystrokeField = 8 * rectParent.right / 32;
            rcStatusLine = rectParent;
            rcStatusLine.top = rcStatusLine.bottom - dyStatus;

            // Disable Copy button.
            EnableWindow(GetDlgItem(hWnd, ID_COPY), FALSE);
            }

            /* fall through to WM_FONTCHANGE */
        case WM_FONTCHANGE:
            {
            HDC hdc = GetDC(hWnd);
            FARPROC lpFontLoad = MakeProcInstance(FontLoadProc, hInst);

            /*
             * Get the fonts from the system and put them in the font selection
             * combo box.
             */
            if (message == WM_FONTCHANGE) {
                SaveCurrentFont(hWnd);
                SendDlgItemMessage(hWnd, ID_FONT, CB_RESETCONTENT, 0, 0L);
            }

            EnumFontFamilies(hdc, NULL, lpFontLoad, (LPSTR)MAKELONG(hWnd, 0));

            FreeProcInstance(lpFontLoad);

            ReleaseDC(hWnd, hdc);

            // Setup character dimensions and select this font.
            RecalcCharMap(hWnd, &sycm, SelectInitialFont(hWnd),
                          (message == WM_FONTCHANGE));
            SendDlgItemMessage(hWnd, ID_STRING, WM_SETFONT,
                               sycm.hFont, (DWORD)TRUE);

            if (message == WM_INITDIALOG)
                SetFocus(hwndCharGrid);
                /* fall through to WM_SYSCOLORCHANGE */
            else
                break;
            }

	case WM_SYSCOLORCHANGE:
            if (hbmFont)
	        DeleteObject(hbmFont);
	    hbmFont = LoadBitmaps(IDBM_TT);
	    break;

        case WM_PARENTNOTIFY:
            {
            POINT point;
            DWORD dwMsgPos;

            /*
             * We process this message to implement the context sensitive
             * help.  Downclicks to controls are found here, the help
             * message is updated in the status bar.
             */
            // BUG - The parameters with this message are unreliable!
            if (wParam == WM_LBUTTONDOWN) {
                dwMsgPos = GetMessagePos();
                point = MAKEPOINT(dwMsgPos);
                UpdateHelpText(NULL, WindowFromPoint(point));
            }

            }
            break;

        case WM_PAINT:
            {
            HBRUSH hBrush;
            RECT rcTemp;
            int dyBorder;
            PAINTSTRUCT ps;
            HDC hdc;

            /*
             * This code implements painting of the status bar.
             */
            hdc = BeginPaint(hWnd, &ps);

            rcTemp = rcStatusLine;

            dyBorder = GetSystemMetrics(SM_CYBORDER);

            // Make the whole thing grey.
            if (hBrush = CreateSolidBrush(GetSysColor(COLOR_BTNFACE))) {
                FillRect(hdc, &rcTemp, hBrush);
                DeleteObject(hBrush);
            }

            if (hBrush = CreateSolidBrush(GetSysColor(COLOR_BTNSHADOW))) {

                // Status line top.
                rcTemp.left   = 8 * dyBorder;
                rcTemp.right  = rcTemp.left + dxHelpField;
                rcTemp.top    = rcStatusLine.top + dyBorder * 2;
                rcTemp.bottom = rcTemp.top + dyBorder;
                FillRect(hdc, &rcTemp, hBrush);

                // Keystroke line top.
                rcTemp.right = rcStatusLine.right - 8 * dyBorder;
                rcTemp.left = rcTemp.right - dxKeystrokeField;
                FillRect(hdc, &rcTemp, hBrush);

                // Status line left side.
                rcTemp = rcStatusLine;
                rcTemp.left = 8 * dyBorder;
                rcTemp.right = rcTemp.left + dyBorder;
                rcTemp.top += dyBorder * 2;
                rcTemp.bottom -= dyBorder * 2;
                FillRect(hdc, &rcTemp, hBrush);

                // Keystroke line left side.
                rcTemp.left = rcStatusLine.right - 9 * dyBorder - dxKeystrokeField;
                rcTemp.right = rcTemp.left + dyBorder;
                FillRect(hdc, &rcTemp, hBrush);

                DeleteObject(hBrush);
            }

            if (hBrush = CreateSolidBrush(GetSysColor(COLOR_BTNHIGHLIGHT))) {

                // Status line bottom.
                rcTemp.left   = 8 * dyBorder;
                rcTemp.right  = rcTemp.left + dxHelpField;
                rcTemp.top    = rcStatusLine.bottom - 3 * dyBorder;
                rcTemp.bottom = rcTemp.top + dyBorder;
                FillRect(hdc, &rcTemp, hBrush);

                // Keystroke line bottom.
                rcTemp.right = rcStatusLine.right - 8 * dyBorder;
                rcTemp.left = rcTemp.right - dxKeystrokeField;
                FillRect(hdc, &rcTemp, hBrush);

                // Status line right side.
                rcTemp = rcStatusLine;
                rcTemp.left = 8 * dyBorder + dxHelpField;
                rcTemp.right = rcTemp.left + dyBorder;
                rcTemp.top += dyBorder * 2;
                rcTemp.bottom -= dyBorder * 2;
                FillRect(hdc, &rcTemp, hBrush);

                // Keystroke line right side.
                rcTemp.left = rcStatusLine.right - 8 * dyBorder;
                rcTemp.right = rcTemp.left + dyBorder;
                FillRect(hdc, &rcTemp, hBrush);

                DeleteObject(hBrush);
            }

            // solid black line across top

            if (hBrush = CreateSolidBrush(GetSysColor(COLOR_WINDOWFRAME))) {
            rcTemp = rcStatusLine;
            rcTemp.bottom = rcTemp.top;
            rcTemp.top -= dyBorder;
            FillRect(hdc, &rcTemp, hBrush);
            DeleteObject(hBrush);
            }

            PaintStatusLine(hdc, TRUE, TRUE);

            EndPaint(hWnd, &ps);

            return (TRUE);
            }

	case WM_MEASUREITEM:
            {
            HDC hDC;
            HFONT hFont;
            TEXTMETRIC tm;

	    hDC = GetDC(NULL);
	    hFont = (HFONT)SendMessage(hWnd, WM_GETFONT, 0, 0L);
	    if (hFont)
	    	hFont = SelectObject(hDC, hFont);
	    GetTextMetrics(hDC, &tm);
	    if (hFont)
	    	SelectObject(hDC, hFont);
	    ReleaseDC(NULL, hDC);

            ((LPMEASUREITEMSTRUCT)lParam)->itemHeight = max(tm.tmHeight, DY_BITMAP);
            break;
            }

	case WM_DRAWITEM:
	    if (((LPDRAWITEMSTRUCT)lParam)->itemID != -1)
                DrawFamilyComboItem((LPDRAWITEMSTRUCT)lParam);

	    break;

        case WM_ASKCBFORMATNAME:
            LoadString(hInst, IDS_RTF, (LPSTR)lParam, wParam);

            return (TRUE);

        case WM_PAINTCLIPBOARD:
            {
            LPPAINTSTRUCT lpPS;
            HANDLE hFont;
            LPSTR lpstrText;

            if (hstrClipboard) {
                // Setup.
                lpPS = (LPPAINTSTRUCT)GlobalLock((HANDLE)LOWORD(lParam));
                lpstrText = (LPSTR)GlobalLock(hstrClipboard);

                // Lets paint.
                hFont = SelectObject(lpPS->hdc, hFontClipboard);
                TextOut(lpPS->hdc, 0, 0, lpstrText,
                        lstrlen(lpstrText));
                SelectObject(lpPS->hdc, hFont);

                // Cleanup.
                GlobalUnlock(hstrClipboard);
                GlobalUnlock((HANDLE)LOWORD(lParam));
            }

            return (TRUE);
            }

        case WM_CLOSE:
            DestroyWindow(hWnd);
            return (TRUE);

	case WM_COMMAND:
            switch (wParam) {
                case IDCANCEL:
                case ID_CLOSE:
                    DestroyWindow(hWnd);
                    return (TRUE);
                    break;

                case ID_SELECT:
                    SendDlgItemMessage(hWnd, ID_STRING, WM_CHAR,
                                       (WORD)sycm.chCurr, 0L);
                    break;

                case ID_COPY:
                    CopyString(hWnd);
                    return (TRUE);
                    break;

                case ID_FONT:
                    if (HIWORD(lParam) == CBN_SELCHANGE) {
                        RecalcCharMap(hWnd, &sycm,
                                      (int)SendDlgItemMessage(hWnd, ID_FONT,
                                                              CB_GETCURSEL, 0, 0L),
                                      TRUE);
                        SendDlgItemMessage(hWnd, ID_STRING, WM_SETFONT,
                                           sycm.hFont, (DWORD)TRUE);
                    } else if (HIWORD(lParam) == CBN_SETFOCUS) {
                        // Necessary if hotkey is used to get to the CB.
                        UpdateHelpText(NULL, (HWND)LOWORD(lParam));
                    }

                    return (TRUE);
                    break;

                case ID_STRING:
                    if (HIWORD(lParam) == EN_SETFOCUS) {
                        // Necessary if hotkey is used to get to the EC.
                        UpdateHelpText(NULL, (HWND)LOWORD(lParam));
                    } else if (HIWORD(lParam) == EN_CHANGE) {
                        // Disable Copy button if there are no chars in EC.
                        int iLength;

                        iLength = GetWindowTextLength((HWND)LOWORD(lParam));
                        EnableWindow(GetDlgItem(hWnd, ID_COPY), (BOOL)iLength);
                    }

                    break;

                case ID_HELP:
                    DoHelp(hWnd, TRUE);
                    break;
	    }
            break;

	case WM_DESTROY:
            SaveCurrentFont(hWnd);
            DoHelp(hWnd, FALSE);
	    PostQuitMessage(0);
            break;

        case WM_ACTIVATEAPP:
            if (wParam) {
                SendDlgItemMessage(hWnd, ID_STRING, EM_SETSEL, 0, lEditSel);
            } else {
                lEditSel = SendDlgItemMessage(hWnd, ID_STRING, EM_GETSEL, 0, 0L);
                SendDlgItemMessage(hWnd, ID_STRING, EM_SETSEL, 0, 0L);
            }
            break;


    }
    return (FALSE);
}



/****************************************************************************

    FUNCTION: CharGridWndProc(HWND, UINT, WPARAM, LPARAM)

    PURPOSE:  Processes messages for the character grid window.

    COMMENTS:

****************************************************************************/

long FAR PASCAL CharGridWndProc(hWnd, message, wParam, lParam)
HWND hWnd;
UINT message;
WPARAM wParam;
LPARAM lParam;
{

    switch (message) {
        case WM_CREATE:
		{
		RECT rect;
		HDC hdcScrn;
                POINT point1, point2;

                // Setup global.
                hwndCharGrid = hWnd;

		GetClientRect(hWnd, &rect);

                /*
                 * Calculate metrics for the character grid and the
                 * magnify window.
                 */
		sycm.dxpBox = (rect.right-1)  / (cchSymRow + 1);
		sycm.dypBox = (rect.bottom-2) / (cchSymCol + 1);
		sycm.dxpCM  = sycm.dxpBox * cchSymRow+1;
		sycm.dypCM  = sycm.dypBox * cchSymCol+1;	// space inside for border

		sycm.dxpMag = sycm.dxpBox * 2 + 4;	// twice the size + 2 bit border
		sycm.dypMag = sycm.dypBox * 2 + 4;

		sycm.chCurr   = chSymFirst;
		sycm.hFontMag = NULL;
		sycm.hFont    = NULL;
		sycm.hdcMag   = NULL;
		sycm.hbmMag   = NULL;
		sycm.ypDest   = 0;
		
                sycm.fFocusState = sycm.fMouseDn = sycm.fCursorOff = FALSE;

                // Size the window precisely so the grid fits and is centered.
                MoveWindow(hWnd, (rect.right - sycm.dxpCM + 1) / 2,
                                 (rect.bottom - sycm.dypCM + 1) / 2 + ((LPCREATESTRUCT)lParam)->y - 1,
                                 sycm.dxpCM + 2,
                                 sycm.dypCM + 2,
                                 FALSE);

                /*
                 * Figure out what the offsets are between the dialog
                 * and the character grid window.
                 */
                point1.x = point1.y = point2.x = point2.y = 0;
                ClientToScreen(hWnd, &point1);
                ClientToScreen(((LPCREATESTRUCT)lParam)->hwndParent, &point2);
		sycm.xpCM = (point1.x - point2.x) - (sycm.dxpMag - sycm.dxpBox) / 2;
		sycm.ypCM = (point1.y - point2.y) - (sycm.dypMag - sycm.dypBox) / 2;


                // Create dc and bitmap for the magnify window.
		if ((hdcScrn = GetWindowDC(hWnd)) != NULL)
			{
			if ((sycm.hdcMag = CreateCompatibleDC(hdcScrn)) != NULL)
				{
                                SetTextColor(sycm.hdcMag,
                                             GetSysColor(COLOR_WINDOWTEXT));
                                SetBkColor(sycm.hdcMag,
                                           GetSysColor(COLOR_WINDOW));
                                SetBkMode(sycm.hdcMag, OPAQUE);
				if ((sycm.hbmMag = CreateCompatibleBitmap(hdcScrn,
					 sycm.dxpMag, sycm.dypMag*2)) == NULL)
					{
					DeleteObject(sycm.hdcMag);
					}
				else
					{
					SelectObject(sycm.hdcMag, sycm.hbmMag);
					}
				}
			ReleaseDC(hWnd, hdcScrn);
			}
		}
            break;

        case WM_DESTROY:
            if (sycm.fMouseDn)
                ExitMagnify(hWnd, &sycm);
            if (fDelClipboardFont)
                DeleteObject(hFontClipboard);
            if (sycm.hFont != NULL)
                DeleteObject(sycm.hFont);
            if (sycm.hFontMag != NULL)
                DeleteObject(sycm.hFontMag);
            if (sycm.hdcMag != NULL)
                DeleteDC(sycm.hdcMag);
            if (sycm.hbmMag != NULL)
                DeleteObject(sycm.hbmMag);
            break;

        case WM_SETFOCUS:
	case WM_KILLFOCUS:
            RestoreSymMag(&sycm);
            DrawSymChOutlineHwnd(&sycm, hWnd, sycm.chCurr, TRUE, message == WM_SETFOCUS);
            break;
		
	case WM_LBUTTONDOWN:
            {
            RECT rect;

            // Don't draw anything if there's an update region pending.
            if (GetUpdateRect(hWnd, (LPRECT)&rect, FALSE) != 0)
                break;

            SetFocus(hWnd);
            SetCapture(hWnd);

            sycm.fMouseDn = TRUE;

            if (!FMagData(&sycm))
                DrawSymChOutlineHwnd(&sycm, hWnd, sycm.chCurr, FALSE, FALSE);

            }

            // Fall through to WM_MOUSEMOVE

        case WM_MOUSEMOVE:
            if (sycm.fMouseDn) {
                ClientToScreen(hWnd, (LPPOINT)&lParam);
                if (WindowFromPoint(MAKEPOINT(lParam)) == hWnd) {
                    // We're in the grid, display magnified character.
                    if (!sycm.fCursorOff) {
                        sycm.fCursorOff = TRUE;
                        ShowCursor(FALSE);
                    }
                    ScreenToClient(hWnd, (LPPOINT)&lParam);
                    MoveSymbolSel(&sycm,
                                  (UCHAR)ChFromSymLParam(&sycm, lParam));
                } else {
                    // Left grid, leave magnified character and restore cursor.
                    if (sycm.fCursorOff) {
                        sycm.fCursorOff = FALSE;
                        ShowCursor(TRUE);
                    }
                }
            }
            break;

        case WM_CANCELMODE:
        case WM_LBUTTONUP:
            if (sycm.fMouseDn)
                ExitMagnify(hWnd, &sycm);

            break;

        case WM_LBUTTONDBLCLK:
            // Send this character to the entry field.
            SendDlgItemMessage(hwndDialog, ID_STRING, WM_CHAR,
                               (WORD)sycm.chCurr, 0L);
            break;

        case WM_GETDLGCODE:
            // Necessary to obtain arrow and tab messages.
            return (DLGC_WANTARROWS | DLGC_WANTCHARS);
            break;

	case WM_KEYDOWN:
		{
		unsigned int chNew = sycm.chCurr;

                if (sycm.fMouseDn)
                    break;

		switch (wParam)
			{
		case VK_LEFT:
			if (--chNew < chSymFirst)
				return 0L;
			break;

		case VK_UP:
			if ((chNew -= cchSymRow) < chSymFirst)
				return 0L;
			break;

		case VK_RIGHT:
			if (++chNew > chSymLast)
				return 0L;
			break;

		case VK_DOWN:
			if ((chNew += cchSymRow) > chSymLast)
				return 0L;
			break;

		default:
				return 0L;
			}	/* switch (wParam) */

		if (!FMagData(&sycm))
			DrawSymChOutlineHwnd(&sycm, hWnd, sycm.chCurr, FALSE, FALSE);
		MoveSymbolSel(&sycm, (UCHAR)chNew);
		}
                break;

	case WM_CHAR:
                if (sycm.fMouseDn)
                    break;

		if (wParam >= chSymFirst  &&  wParam <= chSymLast) {
                    if (!FMagData(&sycm))
			DrawSymChOutlineHwnd(&sycm, hWnd, sycm.chCurr, FALSE, FALSE);
                    MoveSymbolSel(&sycm, (UCHAR) wParam);
                    SendDlgItemMessage(hwndDialog, ID_STRING, WM_CHAR,
                                       (WORD)sycm.chCurr, 0L);
		}
                break;
		
	case WM_PAINT:
            {
            HDC hdc;
            PAINTSTRUCT ps;

            hdc = BeginPaint(hWnd, &ps);
            DrawSymbolMap(&sycm, hdc);
            EndPaint(hWnd, &ps);
                return (TRUE);
            }

	default:			  /* Passes it on if unproccessed    */
	    return (DefWindowProc(hWnd, message, wParam, lParam));
    }
    return 0L;
}


/****************************************************************************

    FUNCTION: ChFromSymLParam(PSYCM, long)

    PURPOSE:  Determine the character to select from the mouse
              position (lParam)

    COMMENTS:

****************************************************************************/

int ChFromSymLParam(psycm, lParam)
PSYCM psycm;
long lParam;
{
	return min(cchSymRow-1, max(0, ((int) LOWORD(lParam)-1) / psycm->dxpBox))
		 + min(cchSymCol-1, max(0, ((int) HIWORD(lParam)-1) / psycm->dypBox))
			* cchSymRow + chSymFirst;
}


/****************************************************************************

    FUNCTION: DrawSymChOutlineHwnd(PSYCM, HWND, UCHAR, BOOL, BOOL);

    PURPOSE:  Gets a DC for hwnd, calls DrawSymChOutline.

    COMMENTS:

****************************************************************************/

void DrawSymChOutlineHwnd(psycm, hwnd, ch, fVisible, fFocus)
PSYCM psycm;
HWND    hwnd;
UCHAR ch;
BOOL    fVisible;
BOOL    fFocus;
{
	HDC hdc = GetDC(hwnd);
	DrawSymChOutline(psycm, hdc, ch, fVisible, fFocus);
	ReleaseDC(hwnd, hdc);
}

/****************************************************************************

    FUNCTION: RecalcCharMap(HWND, PSYCM, int, BOOL);

    PURPOSE:  Recalculate fixed character map data (font info, sizes, etc.)

    COMMENTS:

****************************************************************************/

void RecalcCharMap(hwndDlg, psycm, iCombo, fRedraw)
HWND hwndDlg;
PSYCM psycm;
int iCombo;
BOOL fRedraw;
{
	HDC          hdc;
	TEXTMETRIC   tm;
	unsigned int ch;
	LPINT        lpdxp;
	HFONT        hFont;
        LOGFONT      LogFont;

        // Get rid of the old font handles.
        if (hFontClipboard && hFontClipboard == psycm->hFont)
            fDelClipboardFont = TRUE;
        if (psycm->hFont && hFontClipboard != psycm->hFont)
            DeleteObject(psycm->hFont);
        if (psycm->hFontMag)
            DeleteObject(psycm->hFontMag);

	hdc = GetDC(hwndCharGrid);

        /*
         * Set up the LogFont structure.
         */
        // Make sure it fits in the grid.
        LogFont.lfHeight = psycm->dypBox - 3; // Allow for whitespace.
        // Set these guys to zero.
        LogFont.lfWidth = LogFont.lfEscapement = LogFont.lfOrientation =
                          LogFont.lfWeight = 0;
        // Set these at zero too.
        LogFont.lfItalic = LogFont.lfUnderline = LogFont.lfStrikeOut =
            LogFont.lfOutPrecision = LogFont.lfClipPrecision =
            LogFont.lfQuality = LogFont.lfPitchAndFamily = 0;
        // Let the facename and size define the font.
        LogFont.lfCharSet = DEFAULT_CHARSET;
        // Get the facename from the combo box.
        SendDlgItemMessage(hwndDlg, ID_FONT, CB_GETLBTEXT, iCombo,
                           (LONG)(LPSTR)LogFont.lfFaceName);

        // Create the font.
        psycm->hFont = CreateFontIndirect(&LogFont);
	hFont = SelectObject(hdc, psycm->hFont);

        // Create the magnify font.
        LogFont.lfHeight = psycm->dypMag - 5;  // Allow for whitespace.
        psycm->hFontMag = CreateFontIndirect(&LogFont);

        /*
         * Calculate new values and place in window data structure.
         */
        GetTextMetrics(hdc, &tm);
        psycm->xpCh = 2;
        psycm->ypCh = (4 + psycm->dypBox - tm.tmHeight) / 2;

	lpdxp = (LPINT) psycm->rgdxp;

	GetCharWidth(hdc, chSymFirst, chSymLast, lpdxp);

	SelectObject(hdc, hFont);
	
	for (ch = chSymFirst; ch <= chSymLast; ch++, lpdxp++)
		{
                    *lpdxp = (psycm->dxpBox - *lpdxp) / 2 - 1;
		}
	ReleaseDC(hwndCharGrid, hdc);

	psycm->xpMagCurr = 0;	// No magnification data

        if (fRedraw)
            InvalidateRect(hwndCharGrid, NULL, TRUE);
}

/****************************************************************************

    FUNCTION: DrawSymbolMap(PSYCM, HDC);

    PURPOSE:  Draw all of the pieces of the symbol character map

    COMMENTS:

****************************************************************************/

void DrawSymbolMap(psycm, hdc)
PSYCM psycm;
HDC     hdc;
{
        BOOL fFocus;

	DrawSymbolGrid(psycm, hdc);
	DrawSymbolChars(psycm, hdc);
        /*
         * We need to force the focus rect to paint if we have the focus
         * since the old focus rect has been drawn over already.
         */
        if (fFocus = psycm->fFocusState)
            psycm->fFocusState = FALSE;
	DrawSymChOutline(psycm, hdc, psycm->chCurr, TRUE, fFocus);
}

/****************************************************************************

    FUNCTION: DrawSymbolGrid(PSYCM, HDC);

    PURPOSE:  Draw the symbol character map grid.

    COMMENTS:

****************************************************************************/

void DrawSymbolGrid(psycm, hdc)
PSYCM psycm;
HDC hdc;
{
	int    cli;		/* Count of lines */
	int    xp, yp;
	int    dxpBox  = psycm->dxpBox;
	int    dypBox  = psycm->dypBox;
	HPEN   hpenOld;

	hpenOld = SelectObject(hdc, CreatePen(PS_SOLID, 1,
                                              GetSysColor(COLOR_WINDOWFRAME)));

	// Draw horizontal lines.
	xp = psycm->dxpCM + 1;
	yp = 1;
	cli = cchSymCol+1;
	while (cli--)
		{
		MoveTo(hdc, 1, yp);
		LineTo(hdc, xp, yp);
		yp += dypBox;
		}

        // Draw vertical lines.
	yp = psycm->dypCM;
	xp = 1;
	cli = cchSymRow+1;
	while (cli--)
		{
		MoveTo(hdc, xp, 1);
		LineTo(hdc, xp, yp);
		xp += dxpBox;
		}

	DeleteObject(SelectObject(hdc, hpenOld));
}

/****************************************************************************

    FUNCTION: DrawSymbolChars(PSYCM, HDC);

    PURPOSE:  Draw the symbol character map.

    COMMENTS:

****************************************************************************/

void DrawSymbolChars(psycm, hdc)
PSYCM psycm;
HDC     hdc;
{
	int    dxpBox  = psycm->dxpBox;
	int    dypBox  = psycm->dypBox;

	int    cch;
	int    x, y;
	int    yp;
	char   ch;
	
	HFONT  hFontOld;
	
	RECT   rect;
	LPRECT lprect = (LPRECT) &rect;
        LPINT lpdxp;

	// Setup the font and colors.
	hFontOld = (HFONT) SelectObject(hdc, psycm->hFont);
	SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));
        SetBkColor(hdc, GetSysColor(COLOR_WINDOW));
        SetBkMode(hdc, OPAQUE);

	// Draw characters.
	cch = 1;
	ch = chSymFirst;

	lpdxp = (LPINT) psycm->rgdxp;
	
        rect.top = 2;
        yp = psycm->ypCh;
        rect.bottom = rect.top + dypBox - 1;

	for (y = 0; y++ < cchSymCol;)
		{
		rect.left  = psycm->xpCh;
		rect.right = rect.left + dxpBox - 1;
		for (x = 0; x++ < cchSymRow;)
			{
			ExtTextOut(hdc, rect.left + (*lpdxp++), yp,
				ETO_OPAQUE | ETO_CLIPPED, lprect, &ch, 1, NULL);
			ch++;
			rect.left  += dxpBox;
			rect.right += dxpBox;
			}
		yp += dypBox;
		rect.top += dypBox;
		rect.bottom += dypBox;
		}

	SelectObject(hdc, hFontOld);
}

/****************************************************************************

    FUNCTION: DrawSymChOutline(PSYCM, HDC, UCHAR, BOOL, BOOL);

    PURPOSE:  Draw an outline around the symbol in the character map

    COMMENTS: If fVisible, draw outline else erase it.

****************************************************************************/

void DrawSymChOutline(psycm, hdc, ch, fVisible, fFocus)
PSYCM   psycm;
HDC     hdc;
UCHAR    ch;
BOOL    fVisible;
BOOL    fFocus;
{
	HBRUSH hbrOld;
	RECT rc;
	int dxpBox = psycm->dxpBox;
	int dypBox = psycm->dypBox;

	hbrOld = SelectObject(hdc,
                              CreateSolidBrush(GetSysColor(fVisible ?
                                                           COLOR_WINDOWFRAME :
                                                           COLOR_WINDOW)));
	ch -= chSymFirst;

	rc.left   = (ch % cchSymRow) * dxpBox +2;
	rc.right  = rc.left + dxpBox -1;
	rc.top    = (ch / cchSymRow) * dypBox +2;
	rc.bottom = rc.top  + dypBox -1;

        // Draw selection rectangle.
	PatBlt( hdc, rc.left,    rc.top-2,    dxpBox-1, 1, PATCOPY);
	PatBlt( hdc, rc.left,    rc.bottom+1, dxpBox-1, 1, PATCOPY);
	PatBlt( hdc, rc.left-2,  rc.top,      1, dypBox-1, PATCOPY);
	PatBlt( hdc, rc.right+1, rc.top,      1, dypBox-1, PATCOPY);

        DeleteObject(SelectObject(hdc, GetStockObject(NULL_BRUSH)));

        // Deal with the focus rectangle.
	if (fFocus != psycm->fFocusState) {
            DrawFocusRect(hdc, &rc);
            psycm->fFocusState = fFocus;
	}

        SelectObject(hdc, hbrOld);
}


/****************************************************************************

    FUNCTION: MoveSymbolSel(PSYCM, UCHAR);

    PURPOSE:  Change the current symbol selection.  Handles drawing of
              magnified characters.

    COMMENTS:

****************************************************************************/

void MoveSymbolSel(psycm, chNew)
PSYCM psycm;
UCHAR chNew;
{
	HDC    hdc;
	HDC    hdcMag  = psycm->hdcMag;
	DWORD  dwText;
	RECT   rc;
	HFONT  hFontOld;
	HFONT  hFontMag;	// old font in memory dc
	HPEN   hpenOld;

	int dxpMag = psycm->dxpMag;	// for quick reference
	int dypMag = psycm->dypMag;
	int ypMemSrc  = psycm->ypDest;
	int ypMemDest = ypMemSrc ^ dypMag;
	int xpCurr  = psycm->xpMagCurr;
	int ypCurr  = psycm->ypMagCurr;
	int xpNew   = psycm->xpCM + (psycm->dxpBox *  (chNew % cchSymRow));
	int ypNew   = psycm->ypCM + (psycm->dypBox * ((chNew / cchSymRow) - 1));
	int dxpCh;	// width of extra character space (used to center char in box)
	int dypCh;

	if (((chNew == (UCHAR)psycm->chCurr) && FMagData(psycm)))
		return;

        /*
         * Don't draw a magnified character if the char grid has an update
         * region or is not visible.
         */
        if (!IsWindowVisible(hwndCharGrid) || GetUpdateRect(hwndCharGrid, &rc, FALSE))
            return;

	hdc = GetDC(hwndDialog);
	
	// Setup the magnified font character.
	hFontMag = SelectObject(hdcMag, psycm->hFontMag);
		
 	dwText = GetTextExtent(hdcMag, &chNew, 1);
 	
 	dxpCh = (dxpMag - (int)LOWORD(dwText)) / 2 - 1;
 	dypCh = (dypMag - (int)HIWORD(dwText)) / 2 - 1;
 	
	hpenOld = SelectObject(hdc, CreatePen(PS_SOLID, 1,
                                              GetSysColor(COLOR_WINDOWFRAME)));
	hFontOld = SelectObject(hdc, psycm->hFontMag);

	// Copy screen data to offscreen bitmap.
	BitBlt(hdcMag, 0, ypMemDest, dxpMag, dypMag, hdc, xpNew, ypNew, SRCCOPY);
	
        // Setup DC.
        SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));
        SetBkColor(hdc, GetSysColor(COLOR_WINDOW));
        SetBkMode(hdc, OPAQUE);

        if (FMagData(psycm))
                {
		int xpT  = xpNew - xpCurr;		// point of overlap in offscreen data
		int ypT  = ypNew - ypCurr;
		int dxpT = dxpMag - abs(xpT);	// size of overlap
		int dypT = dypMag - abs(ypT);

		if ((dxpT > 0) && (dypT > 0))
			{
			int xpTmax,  ypTmax;   // max(0, xpT);
			int xpTmin,  ypTmin;   // min(0, xpT);
			int xpTnmin, ypTnmin;  // min(0, -xpT);

			if (xpT < 0)
				{
				xpTnmin = - (xpTmin = xpT);
				xpTmax  = 0;
				}
			else
				{
				xpTmax  = xpT;
				xpTnmin = xpTmin = 0;
				}
			if (ypT < 0)
				{
				ypTnmin = - (ypTmin = ypT);
				ypTmax  = 0;
				}
			else
				{
				ypTmax  = ypT;
				ypTnmin = ypTmin = 0;
				}
				
			rc.left  = xpTmax;
			rc.right = xpTmin + dxpMag;
			rc.top   = ypTmax + ypMemSrc;
			rc.bottom= ypTmin + dypMag + ypMemSrc;
			
			// Copy overlapping offscreen data.
			BitBlt(hdcMag, xpTnmin, ypTnmin + ypMemDest, dxpT, dypT,
				   hdcMag, xpTmax,  ypTmax  + ypMemSrc, SRCCOPY);

			// Print part of char over old screen data.
		 	ExtTextOut(hdcMag, xpT + dxpCh, ypT + dypCh + ypMemSrc,
				ETO_OPAQUE | ETO_CLIPPED, (LPRECT) &rc, &chNew, 1, NULL);

			}
			
		// Restore old screen data.
		BitBlt(hdc, xpCurr, ypCurr, dxpMag, dypMag, hdcMag, 0, ypMemSrc, SRCCOPY);
		
		}

	rc.right  = (psycm->xpMagCurr = rc.left = xpNew) + dxpMag - 2;
	rc.bottom = (psycm->ypMagCurr = rc.top  = ypNew) + dypMag - 2;

	
        // The rectangle.
        MoveTo(hdc, rc.left, rc.top);
        LineTo(hdc, rc.left, rc.bottom - 1);
        LineTo(hdc, rc.right - 1, rc.bottom - 1);
        LineTo(hdc, rc.right - 1, rc.top);
        LineTo(hdc, rc.left, rc.top);

	// The shadow.
	MoveTo(hdc, rc.right, rc.top + 1);
	LineTo(hdc, rc.right, rc.bottom);
	LineTo(hdc, rc.left, rc.bottom);
	MoveTo(hdc, rc.right + 1, rc.top + 2);
	LineTo(hdc, rc.right + 1, rc.bottom + 1);
	LineTo(hdc, rc.left + 1, rc.bottom + 1);

        rc.left++;
        rc.top++;
        rc.right--;
        rc.bottom--;

	// Draw magnified character on screen.
 	ExtTextOut(hdc, xpNew + dxpCh, ypNew + dypCh,
		   ETO_OPAQUE | ETO_CLIPPED, (LPRECT) &rc, &chNew, 1, NULL);

	psycm->ypDest = ypMemDest;
	
	DeleteObject(SelectObject(hdc, hpenOld));
	SelectObject(hdc, hFontOld);
	SelectObject(hdcMag, hFontMag);

        UpdateKeystrokeText(hdc, chNew, TRUE);

	ReleaseDC(hwndDialog, hdc);

        psycm->chCurr = chNew;
}

/****************************************************************************

    FUNCTION: RestoreSymMag(PSYCM);

    PURPOSE:  Restore the screen data under the magnifier.

    COMMENTS:

****************************************************************************/

void RestoreSymMag(psycm)
PSYCM psycm;
{

	if (FMagData(psycm))
		{
		HDC hdc = GetDC(hwndDialog);

		BitBlt(hdc, psycm->xpMagCurr, psycm->ypMagCurr,
			psycm->dxpMag, psycm->dypMag,
			psycm->hdcMag, 0, psycm->ypDest, SRCCOPY);
			
		ReleaseDC(hwndDialog, hdc);
	
		psycm->xpMagCurr = 0;	// flag - no data offscreen (see FMagData)
		}
}


/****************************************************************************

    FUNCTION: FontLoadProc(LPLOGFONT, LPTEXTMETRIC, short, LPSTR);

    PURPOSE:  Used by EnumFonts to load our combo box with all the fonts
              installed in the system.

    COMMENTS:

****************************************************************************/

int FAR PASCAL FontLoadProc(LPLOGFONT lpLogFont, LPTEXTMETRIC lpTextMetric, short nFontType, LPSTR lpData)
{
    int iPos;
    char szFace[LF_FACESIZE];

    // Check for duplicates.
    iPos = (int)SendDlgItemMessage((HWND)LOWORD(lpData), ID_FONT, CB_FINDSTRING, -1,
                                  (DWORD)&lpLogFont->lfFaceName);

    if (iPos == CB_ERR) {
NotInListYet:
        // Doesn't exist, insert the facename into the combo box.
        iPos = (int)SendDlgItemMessage((HWND)LOWORD(lpData), ID_FONT,
                                       CB_ADDSTRING, 0,
                                       (DWORD)&lpLogFont->lfFaceName);
    } else {

        // make sure it is not just a substring (want a full match)
        SendDlgItemMessage((HWND)LOWORD(lpData), ID_FONT, CB_GETLBTEXT, iPos, (LONG)(LPSTR)szFace);
	if (lstrcmpi(szFace, lpLogFont->lfFaceName))
	    goto NotInListYet;

        // Already exists, blow out now if this is not a true type font.
        if (!(nFontType & TRUETYPE_FONTTYPE))
            return (1);
    }

    /*
     * Store the pertinant font information in the combo item data.
     */
    if ((iPos != CB_ERR) && (iPos != CB_ERRSPACE)) {
        ITEMDATA ItemData;

        ItemData.FontType = nFontType;
        ItemData.CharSet = lpLogFont->lfCharSet;
        ItemData.PitchAndFamily = lpLogFont->lfPitchAndFamily;

        SendDlgItemMessage((HWND)LOWORD(lpData), ID_FONT, CB_SETITEMDATA, iPos,
                           *(DWORD *)&ItemData);
    }

    // Continue enumeration.
    return (1);
}

/****************************************************************************

    FUNCTION: GetEditText(HWND);

    PURPOSE:  Returns HANDLE containing the text in the edit control.

    COMMENTS: Caller is responsible for freeing this handle!

****************************************************************************/

HANDLE GetEditText(hwndDlg)
HWND hwndDlg;
{
    int cchText;
    HWND hwndEditCtl;
    HANDLE hmem;
    LPSTR lpstrText;
    DWORD dwSel;

    hwndEditCtl = GetDlgItem(hwndDlg, ID_STRING);

    cchText = GetWindowTextLength(hwndEditCtl);

    hmem = GlobalAlloc(0, cchText + 1);

    lpstrText = (LPSTR)GlobalLock(hmem);

    cchText = GetWindowText(hwndEditCtl, lpstrText, cchText+1);

    dwSel = SendMessage(hwndEditCtl, EM_GETSEL, 0, 0L);

    if (LOWORD(dwSel) != HIWORD(dwSel)) {
        // If there is a selection, then only get the selected text.
        *(lpstrText + HIWORD(dwSel)) = '\0';
        lstrcpy(lpstrText, lpstrText + LOWORD(dwSel));
    }

    GlobalUnlock(hmem);

    if (cchText == 0)
        hmem = GlobalFree(hmem);

    return (hmem);
}

/****************************************************************************

    FUNCTION: CopyString(HWND);

    PURPOSE:  Implement the Copy function.

    COMMENTS:

****************************************************************************/

void CopyString(hwndDlg)
HWND hwndDlg;
{
    HANDLE hmem;
    LPSTR lpstrText;

    if (hmem = GetEditText(hwndDlg)) {
        lpstrText = (LPSTR)GlobalLock(hmem);

        // Copying string to clipboard.
        if (OpenClipboard(hwndDlg)) {
            EmptyClipboard();
            SendRTFToClip(hwndDlg, lpstrText);
            SetClipboardData(CF_TEXT, hmem);
            CloseClipboard();
        } else {
            // If we couldn't open the clipboard, then we need to free memory.
            GlobalUnlock(hmem);
            GlobalFree(hmem);
        }
    }
}

/****************************************************************************

    FUNCTION: SendRTFToClip(HWND, LPSTR);

    PURPOSE:  Put the string in the clipboard using Rich Text Format.

    COMMENTS: Assumes that the clipboard has already been opened.

****************************************************************************/

void SendRTFToClip(hwndDlg, lpstrText)
HWND hwndDlg;
LPSTR lpstrText;
{
    int iCurrFont;
    ITEMDATA ItemData;
    char szFaceName[LF_FACESIZE];
    HANDLE hmemRTF, hmemClip;
    LPSTR lpstrClipString;
    char achHeader[] = "{\\rtf1\\ansi {\\fonttbl{\\f0\\";
    char achMiddle[] = ";}}\\sectd\\pard\\plain\\f0 ";

    #define MAXLENGTHFONTFAMILY 8
    #define ALITTLEEXTRA 10    // Covers extra characters + length of font size.

    iCurrFont = (int)SendDlgItemMessage(hwndDlg, ID_FONT, CB_GETCURSEL, 0, 0L);

    // Get the item data - contains fonttype, charset, and pitchandfamily.
    *(DWORD *)&ItemData = SendDlgItemMessage(hwndDlg, ID_FONT, CB_GETITEMDATA,
                                             iCurrFont, 0L);

    // Get the facename from the combo box.
    SendDlgItemMessage(hwndDlg, ID_FONT, CB_GETLBTEXT, iCurrFont,
                       (LPARAM)(LPSTR)szFaceName);

    hmemRTF = GlobalAlloc(0, lstrlen((LPSTR)achHeader) +
                          MAXLENGTHFONTFAMILY +
                          lstrlen(szFaceName) +
                          lstrlen((LPSTR)achMiddle) +
                          4 * lstrlen(lpstrText) +  // 4 times in case they're all > 7 bits
                          ALITTLEEXTRA);
    if (hmemRTF == NULL)
        return;

    // Allocate memory for local storage of clipboard string for owner draw.
    if (hmemClip  = GlobalAlloc(0, lstrlen(lpstrText) + 1)) {
        // Get rid of old guys.
        if (hstrClipboard)
            GlobalFree(hstrClipboard);
        if (fDelClipboardFont) {
            fDelClipboardFont = FALSE;
            DeleteObject(hFontClipboard);
        }

        // Save this stuff away for owner drawing in a clipboard viewer.
        hFontClipboard = sycm.hFont;
        hstrClipboard = hmemClip;
        lstrcpy(GlobalLock(hstrClipboard), lpstrText);
        GlobalUnlock(hstrClipboard);
    } else {
        GlobalFree(hmemRTF);
        return;
    }

    lpstrClipString = GlobalLock(hmemRTF);

    lstrcpy(lpstrClipString, achHeader);

    if (ItemData.CharSet == SYMBOL_CHARSET) {
        lstrcat(lpstrClipString, (LPSTR)"ftech ");
    } else {
        // top four bits specify family
        switch (ItemData.PitchAndFamily & 0xf0) {
            case FF_DECORATIVE:
                lstrcat(lpstrClipString, (LPSTR)"fdecor ");
                break;

            case FF_MODERN:
                lstrcat(lpstrClipString, (LPSTR)"fmodern ");
                break;

            case FF_ROMAN:
                lstrcat(lpstrClipString, (LPSTR)"froman ");
                break;

            case FF_SCRIPT:
                lstrcat(lpstrClipString, (LPSTR)"fscript ");
                break;

            case FF_SWISS:
                lstrcat(lpstrClipString, (LPSTR)"fswiss ");
                break;

            default:
                break;
        }
    }

    lstrcat(lpstrClipString, szFaceName);

    lstrcat(lpstrClipString, (LPSTR)achMiddle);

    /*
     * We need to do the text character by character, making sure
     * that we output a special sequence \'hh for characters bigger
     * than 7 bits long!
     */
    lpstrClipString = (LPSTR)(lpstrClipString + lstrlen(lpstrClipString));
    while (*lpstrText) {
        if ((UCHAR)*lpstrText < 128) {
            if (*lpstrText == '\\' || *lpstrText == '{' || *lpstrText == '}')
                /*
                 * Need to preface these symbols with a '\' since they are
                 * special control characters for RTF.
                 */
                *lpstrClipString++ = '\\';

            *lpstrClipString++ = *lpstrText++;
        } else {
            *lpstrClipString++ = '\\';
            *lpstrClipString++ = '\'';
            itoa(*(UCHAR FAR *)lpstrText++, achMiddle, 16);
            *lpstrClipString++ = achMiddle[0];
            *lpstrClipString++ = achMiddle[1];
        }
    }
    *lpstrClipString++ = '}';
    *lpstrClipString = '\0';

    if (!wCFRichText) {
         char szRTF[80];

         LoadString(hInst, IDS_RTF, szRTF, sizeof(szRTF) - 1);
         wCFRichText = RegisterClipboardFormat(szRTF);
    }

    // Put RTF and OwnerDisplay formats in the clipboard.
    SetClipboardData(wCFRichText, hmemRTF);
    SetClipboardData(CF_OWNERDISPLAY, NULL);
}

/****************************************************************************

    FUNCTION: PointsToHeight(int);

    PURPOSE:  Calculates the height in pixels of the specified point
              size for the current display.

    COMMENTS:

****************************************************************************/

int PointsToHeight(iPoints)
int iPoints;
{
    HDC hdc;
    int iHeight;

    hdc = GetDC(HWND_DESKTOP);
    iHeight = MulDiv(iPoints, GetDeviceCaps(hdc, LOGPIXELSY), 72);
    ReleaseDC(HWND_DESKTOP, hdc);
    return(iHeight);
}

/****************************************************************************

    FUNCTION: UpdateKeystrokeText(HDC, UCHAR, BOOL);

    PURPOSE:  Calculates and updates the text string displayed in the
              Keystroke field of the status bar.

    COMMENTS:  Repaints status field if fRedraw == TRUE.

****************************************************************************/

void UpdateKeystrokeText(hdc, chNew, fRedraw)
HDC hdc;
UCHAR chNew;
BOOL fRedraw;
{
    char szUnshifted[2];
    int vkRes;

    if (chNew == ' ') {
        lstrcpy((LPSTR)(szKeystrokeText + iKeystrokeTextStart), szSpace);
    } else {
        vkRes = VkKeyScan(chNew);
        szUnshifted[0] = LOBYTE(MapVirtualKey(LOBYTE(vkRes), 2));
        szUnshifted[1] = '\0';

        switch(HIBYTE(vkRes)) {
            case 0: // Unshifted char.
            case 1: // Character is shifted, just display the shifted char.
                szKeystrokeText[iKeystrokeTextStart] = chNew;
                szKeystrokeText[iKeystrokeTextStart + 1] = '\0';
                break;

            case 2: // Character is control character.
                lstrcpy((LPSTR)(szKeystrokeText + iKeystrokeTextStart), szCtrl);
                lstrcat(szKeystrokeText, (LPSTR)szUnshifted);
                break;

            case 6: // Character is CONTROL+ALT.
                lstrcpy((LPSTR)(szKeystrokeText + iKeystrokeTextStart), szCtrlAlt);
                lstrcat(szKeystrokeText, (LPSTR)szUnshifted);
                break;

            case 7: // Character is SHIFT+CONTROL+ALT.
                lstrcpy((LPSTR)(szKeystrokeText + iKeystrokeTextStart), szShiftCtrlAlt);
                lstrcat(szKeystrokeText, (LPSTR)szUnshifted);
                break;

            default: // Character created via Alt + Numpad
                lstrcpy((LPSTR)(szKeystrokeText + iKeystrokeTextStart), szAlt);
                wsprintf((LPSTR)(szKeystrokeText + lstrlen(szKeystrokeText)), "%d", chNew);
                break;
        }
    }

    if (fRedraw)
        PaintStatusLine(hdc, FALSE, TRUE);
}


/****************************************************************************

    FUNCTION: UpdateHelpText(LPMSG, HWND);

    PURPOSE:  Calculates if the Help string needs to be updated, and does
              so if necessary.

    COMMENTS:  If hwndCtrl is not NULL, then it specifies the window handle
               of the control gaining focus, and lpmsg is ignored.

               If hwndCtrl is NULL, then lpmsg must point to a valid message
               structure.  If it is a tab character, then we calculate
               what the next control is that will receive the focus.
****************************************************************************/

BOOL UpdateHelpText(lpmsg, hwndCtrl)
LPMSG lpmsg;
HWND hwndCtrl;
{
    HDC hdc;
    BOOL fPaintStatus = FALSE;
    BOOL fRet = TRUE;

    if (hwndCtrl != NULL) {
        fPaintStatus = TRUE;
        iControl = GetDlgCtrlID(hwndCtrl);
    } else  if (lpmsg->message == WM_KEYDOWN) {
        if (lpmsg->wParam == VK_TAB) {
            fPaintStatus = TRUE;
            hwndCtrl = GetNextDlgTabItem(hwndDialog,
                                         GetDlgItem(hwndDialog, iControl),
                                         (BOOL)(GetKeyState(VK_SHIFT) & 0x8000));
            iControl = GetDlgCtrlID(hwndCtrl);
            if (iControl == ID_STRING) {
                /*
                 * Do this ourselves, otherwise default action will select
                 * the whole edit control.
                 */
                SetFocus(hwndCtrl);
                fRet = FALSE;
            }
        } else if (lpmsg->wParam == VK_F1) {
            PostMessage(hwndDialog, WM_COMMAND, ID_HELP, 0L);
        }
    }

    if (fPaintStatus) {
        hdc = GetDC(hwndDialog);
        PaintStatusLine(hdc, TRUE, FALSE);
        ReleaseDC(hwndDialog, hdc);
    }

    return (fRet);
}

/****************************************************************************

    FUNCTION: PaintStatusLine(HDC, BOOL, BOOL);

    PURPOSE:  Paints the Help and Keystroke fields in the status bar.

    COMMENTS:  Repaints Help field if fHelp == TRUE, repaints the Keystroke
               field if fKeystroke == TRUE.

****************************************************************************/

void PaintStatusLine(hdc, fHelp, fKeystroke)
HDC hdc;
BOOL fHelp;
BOOL fKeystroke;
{
    HFONT hfontOld = NULL;
    RECT rect;
    int dyBorder;
    char szHelpText[100];

    dyBorder = GetSystemMetrics(SM_CYBORDER);

    if (hfontStatus)
        hfontOld = SelectObject(hdc, hfontStatus);

    // set the text and background colors

    SetTextColor(hdc, GetSysColor(COLOR_BTNTEXT));
    SetBkColor(hdc, GetSysColor(COLOR_BTNFACE));

    if (fHelp) {
        // now the help text, with a gray background

        rect.top    = rcStatusLine.top + 3 * dyBorder;
        rect.bottom = rcStatusLine.bottom - 3 * dyBorder;
        rect.left   = 9 * dyBorder;
        rect.right  = rect.left + dxHelpField - 2 * dyBorder;

        LoadString(hInst, iControl, szHelpText, sizeof(szHelpText) - 1);

        ExtTextOut(hdc, rect.left + dyBorder * 2, rect.top,
                   ETO_OPAQUE | ETO_CLIPPED, &rect, szHelpText,
                   lstrlen(szHelpText), NULL);
    }

    if (fKeystroke) {
        // now the keystroke text, with a gray background
        rect.top    = rcStatusLine.top + 3 * dyBorder;
        rect.bottom = rcStatusLine.bottom - 3 * dyBorder;
        rect.right = rcStatusLine.right - 9 * dyBorder;
        rect.left = rect.right - dxKeystrokeField + 2 * dyBorder;

        ExtTextOut(hdc, rect.left + dyBorder * 2, rect.top,
                   ETO_OPAQUE | ETO_CLIPPED, &rect, szKeystrokeText,
                   lstrlen(szKeystrokeText), NULL);
    }

    if (hfontOld)
        SelectObject(hdc, hfontOld);

}

/****************************************************************************

    FUNCTION: DrawFamilyComboItem(LPDRAWITEMSTRUCT)

    PURPOSE:  Paints the font facenames and TT bitmap in the font combo box.

    COMMENTS:

****************************************************************************/

BOOL DrawFamilyComboItem(lpdis)
LPDRAWITEMSTRUCT lpdis;
{
    HDC hDC, hdcMem;
    DWORD rgbBack, rgbText;
    char szFace[LF_FACESIZE];
    HBITMAP hOld;
    int dy;

    hDC = lpdis->hDC;

    if (lpdis->itemState & ODS_SELECTED) {
        rgbBack = SetBkColor(hDC, GetSysColor(COLOR_HIGHLIGHT));
        rgbText = SetTextColor(hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
    } else {
        rgbBack = SetBkColor(hDC, GetSysColor(COLOR_WINDOW));
        rgbText = SetTextColor(hDC, GetSysColor(COLOR_WINDOWTEXT));
    }

    SendMessage(lpdis->hwndItem, CB_GETLBTEXT, lpdis->itemID, (LONG)(LPSTR)szFace);
    ExtTextOut(hDC, lpdis->rcItem.left + DX_BITMAP, lpdis->rcItem.top, ETO_OPAQUE | ETO_CLIPPED, &lpdis->rcItem, szFace, lstrlen(szFace), NULL);

    hdcMem = CreateCompatibleDC(hDC);
    if (hdcMem) {
    	if (hbmFont) {
	    hOld = SelectObject(hdcMem, hbmFont);

	    if (((ITEMDATA FAR *)&(lpdis->itemData))->FontType & TRUETYPE_FONTTYPE) {
                // TrueType case.
	        dy = ((lpdis->rcItem.bottom - lpdis->rcItem.top) - DY_BITMAP) / 2;

                BitBlt(hDC, lpdis->rcItem.left, lpdis->rcItem.top + dy, DX_BITMAP, DY_BITMAP, hdcMem,
	        	0, lpdis->itemState & ODS_SELECTED ? DY_BITMAP : 0, SRCCOPY);
            }

	    SelectObject(hdcMem, hOld);
	}
        DeleteDC(hdcMem);
    }

    SetTextColor(hDC, rgbText);
    SetBkColor(hDC, rgbBack);

    return TRUE;
}

/****************************************************************************

    FUNCTION: LoadBitmaps(int)

    PURPOSE:  This routine loads DIB bitmaps, and "fixes up" their color tables
              so that we get the desired result for the device we are on.

    COMMENTS: This routine requires:
              - The DIB is a 16 color DIB authored with the standard windows colors.
              - bright blue (00 00 FF) is converted to the background color.
              - light grey  (C0 C0 C0) is replaced with the button face color.
              - dark grey   (80 80 80) is replaced with the button shadow color.

              This means you can't have any of these colors in your bitmap.

****************************************************************************/

HBITMAP LoadBitmaps(id)
int id;
{
  HDC			hdc;
  HANDLE		h;
  DWORD FAR		*p;
  LPSTR 		lpBits;
  HANDLE		hRes;
  LPBITMAPINFOHEADER	lpBitmapInfo;
  int numcolors;
  DWORD rgbSelected;
  DWORD rgbUnselected;
  HBITMAP hbm;

  rgbSelected = GetSysColor(COLOR_HIGHLIGHT);
  // Flip the colors.
  rgbSelected = RGB(GetBValue(rgbSelected),
                    GetGValue(rgbSelected),
                    GetRValue(rgbSelected));
  rgbUnselected = GetSysColor(COLOR_WINDOW);
  // Flip the colors.
  rgbUnselected = RGB(GetBValue(rgbUnselected),
                      GetGValue(rgbUnselected),
                      GetRValue(rgbUnselected));


  h = FindResource(hInst, MAKEINTRESOURCE(id), RT_BITMAP);
  hRes = LoadResource(hInst, h);

  /* Lock the bitmap and get a pointer to the color table. */
  lpBitmapInfo = (LPBITMAPINFOHEADER)LockResource(hRes);

  if (!lpBitmapInfo)
  	return FALSE;

  p = (DWORD FAR *)((LPSTR)(lpBitmapInfo) + lpBitmapInfo->biSize);

  /* Search for the Solid Blue entry and replace it with the current
   * background RGB.
   */
  numcolors = 16;

  while (numcolors-- > 0) {
      if (*p == BACKGROUND)
	  *p = rgbUnselected;
      else if (*p == BACKGROUNDSEL)
	  *p = rgbSelected;
      p++;
  }
  UnlockResource(hRes);

  /* Now create the DIB. */
  lpBitmapInfo = (LPBITMAPINFOHEADER)LockResource(hRes);

  /* First skip over the header structure */
  lpBits = (LPSTR)(lpBitmapInfo + 1);

  /* Skip the color table entries, if any */
  lpBits += (1 << (lpBitmapInfo->biBitCount)) * sizeof(RGBQUAD);

  /* Create a color bitmap compatible with the display device */
  hdc = GetDC(NULL);
  hbm = CreateDIBitmap(hdc, lpBitmapInfo, (DWORD)CBM_INIT, lpBits, (LPBITMAPINFO)lpBitmapInfo, DIB_RGB_COLORS);
  ReleaseDC(NULL, hdc);

  GlobalUnlock(hRes);
  FreeResource(hRes);

  return hbm;
}


/****************************************************************************

    FUNCTION: DoHelp(HWND, BOOL)

    PURPOSE:  This routine invokes help if BOOL is true, or dismisses help
              if BOOL is false.

    COMMENTS:

****************************************************************************/

void DoHelp(hWnd, fInvokeHelp)
HWND hWnd;
BOOL fInvokeHelp;
{
    char szHelp[80];

    if (LoadString(hInst, IDS_HELP, szHelp, sizeof(szHelp) - 1)) {
        if (fInvokeHelp)
            WinHelp(hWnd, (LPSTR)szHelp, HELP_INDEX, 0L);
        else
            WinHelp(hWnd, (LPSTR)szHelp, HELP_QUIT, 0L);
    }

}

/****************************************************************************

    FUNCTION: SaveFont(HWND)

    PURPOSE:  Used to save the current font facename in win.ini, so that
              it can be selected the next time charmap comes up.

    COMMENTS:

****************************************************************************/

void SaveCurrentFont(hWndDlg)
HWND hWndDlg;
{
    char szFaceName[LF_FACESIZE] = "";

    SendDlgItemMessage(hWndDlg, ID_FONT, CB_GETLBTEXT,
                       (WORD)SendDlgItemMessage(hWndDlg, ID_FONT, CB_GETCURSEL,
                                                0, 0L),
                       (LONG)(LPSTR)szFaceName);

    WriteProfileString("MSCharMap", "Font", (LPSTR)szFaceName);
}


/****************************************************************************

    FUNCTION: SelectInitialFont(HWND)

    PURPOSE:  Used to select the initial font by getting a saved facename
              from win.ini and selecting it in the combo box.

    COMMENTS: Returns index to font selected.

****************************************************************************/

int SelectInitialFont(hWndDlg)
HWND hWndDlg;
{
    char szFaceName[LF_FACESIZE] = "";
    int iIndex;

    if ((GetProfileString("MSCharMap", "Font", NULL, (LPSTR)szFaceName,
                          sizeof(szFaceName)) == 0) ||
        ((iIndex = (int)SendDlgItemMessage(hWndDlg, ID_FONT, CB_SELECTSTRING, -1,
                               (LONG)(LPSTR)szFaceName)) == CB_ERR)) {
        /*
         * If there was no profile or the selection failed then try selecting
         * the symbol font, if that fails then select the first one.
         */
        if ((iIndex = (int)SendDlgItemMessage(hWndDlg, ID_FONT, CB_SELECTSTRING,
                                  -1, (LONG)(LPSTR)"Symbol")) == CB_ERR)
            SendDlgItemMessage(hWndDlg, ID_FONT, CB_SETCURSEL, iIndex = 0, 0L);
    }

    return(iIndex);
}


/****************************************************************************

    FUNCTION: ExitMagnify(HWND, SYCM)

    PURPOSE:  Used to release mouse capture, exit magnify mode,
              and restore the cursor.

    COMMENTS:

****************************************************************************/

void ExitMagnify(hWnd, psycm)
HWND hWnd;
PSYCM psycm;
{
    // Release capture, remove magnified character, restore cursor.
    ReleaseCapture();
    RestoreSymMag(psycm);
    DrawSymChOutlineHwnd(psycm, hWnd, psycm->chCurr, TRUE, TRUE);
    if (psycm->fCursorOff)
        ShowCursor(TRUE);
    psycm->fMouseDn = psycm->fCursorOff = FALSE;
}
