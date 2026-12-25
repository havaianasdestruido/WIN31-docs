/****************************************************************************

    MODULE: init.c

    FUNCTIONS:

	InitApplication() - initializes window data and registers window
	InitInstance() - saves instance handle and creates main window

    COMMENTS: Contains intialization routines

****************************************************************************/

/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOMM
#define NODEFERWINDOWPOS
#define NODRAWTEXT
#define NOGDICAPMASKS
#define NOHELP
#define NOICONS
#define NOKANJI
#define NOKEYSTATES
#define NOMETAFILE
#define NOMINMAX
#define NOOPENFILE
#define NOPROFILER
#define NORASTEROPS
#define NORESOURCE
#define NOSCROLL
#define NOSOUND
#define NOSYSCOMMANDS
#define NOVIRTUALKEYCODES
#define NOWINMESSAGES
#define NOWINOFFSETS

/* End AddDef created defines */

#define OEMRESOURCE

#define STRICT

#include <windows.h>
#include "header.h"
#include "defines.h"
#include "text.h"
#include "help.h"
#include "screen.h"

#define BUTTON_BAR_HEIGHT 21		// height of the button bar

#define PROGMAN_ICON_LEFT_POS	(rcProgman.left - offXDesktop)

#define CLR_CUE_INTERIOR (RGB(255, 255, 255))
#define CLR_CUE_BORDER	 (RGB(0, 0, 255))

static SZ txtClientClassName[] = { "tutclient" };
static SZ txtButtonBarClassName[] = { "tutbuttonbar" };
static SZ txtAccGroupClassName[] = { "tutaccgroup" };
static SZ txtProgmanClassName[] = "tutprogman";
static SZ txtWriteClassName[] = "tutwrite";
static SZ txtHelpClassName[] = "tuthelp";
static SZ txtBmpCtrlClassName[] = "TutBmpCtrl";

static HOOKPROC lpfnCBTProc;

/*
 * Note that caption and inactive caption are set to the same color. This
 * is so that the caption bar for the tutorial doesn't change color when
 * the user clicks in our psuedo progman or write window.
 */

static DWORD aRgbDefaultSysColors[COLOR_ENDCOLORS + 1] = {
	0xc0c0c0,	// COLOR_SCROLLBAR
	0xffffff,	// COLOR_BACKGROUND	 (0xc0c0c0)
	0x800000,	// COLOR_ACTIVECAPTION
	0x800000,	// COLOR_INACTIVECAPTION (0xfeffff)
	0xffffff,	// COLOR_MENU
	0xffffff,	// COLOR_WINDOW
	0x000000,	// COLOR_WINDOWFRAME
	0x000000,	// COLOR_MENUTEXT
	0x000000,	// COLOR_WINDOWTEXT
	0xffffff,	// COLOR_CAPTIONTEXT
	0xc0c0c0,	// COLOR_ACTIVEBORDER
	0xc0c0c0,	// COLOR_INACTIVEBORDER
	0xffffff,	// COLOR_APPWORKSPACE
	0x800000,	// COLOR_HIGHLIGHT
	0xffffff,	// COLOR_HIGHLIGHTTEXT
	0xc0c0c0,	// COLOR_BTNFACE
	0x7f8080,	// COLOR_BTNSHADOW
	0xc0c0c0,	// COLOR_GRAYTEXT
	0x000000,	// COLOR_BTNTEXT
	0xffffff,	// COLOR_INACTIVECAPTIONTEXT (0x00)
	0x000000	// COLOR_BTNHIGHLIGHT
};

DWORD aRgbMonoSysColors[COLOR_ENDCOLORS + 1] = {
	0xc0c0c0,   // COLOR_SCROLLBAR
	0xffffff,   // COLOR_BACKGROUND
	0x000000,   // COLOR_ACTIVECAPTION
	0x000000,   // COLOR_INACTIVECAPTION
	0xffffff,   // COLOR_MENU
	0xffffff,   // COLOR_WINDOW
	0x000000,   // COLOR_WINDOWFRAME
	0x000000,   // COLOR_MENUTEXT
	0x000000,   // COLOR_WINDOWTEXT
	0xffffff,   // COLOR_CAPTIONTEXT
	0xffffff,   // COLOR_ACTIVEBORDER
	0xffffff,   // COLOR_INACTIVEBORDER
	0xffffff,   // COLOR_APPWORKSPACE
	0x000000,   // COLOR_HIGHLIGHT
	0xffffff,   // COLOR_HIGHLIGHTTEXT
	0xffffff,   // COLOR_BTNFACE
	0x808080,   // COLOR_BTNSHADOW
	0xc0c0c0,   // COLOR_GRAYTEXT
	0x000000,   // COLOR_BTNTEXT
	0xffffff,   // COLOR_INACTIVECAPTIONTEXT (0x00)
	0x000000    // COLOR_BTNHIGHLIGHT
};

static int nSavedBorderWith;

static BOOL _pascal NEAR RegisterWindowClasses(void);
static void _pascal NEAR AddRestOfMenu(HMENU hmenu, int cbMenu, int nFirstMenu, int nLastMenu);

/***************************************************************************

    FUNCTION:	InitInstance

    PURPOSE:	Initialize the instance

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	02-Jun-1991 [ralphw]
	15-Jun-1991 [ralphw]
	    Get handles to the system objects we will use rather then each
	    time the drag windows are created.
	24-Aug-1991 [ralphw]
	    Always register classes -- we don't allow a second instance of
	    the tutorial to run.

***************************************************************************/

BOOL _pascal InitInstance(HANDLE hInstance)
{
    WNDCLASS   wc;
    int        i, cb, cbHelpMenu;
    PSTR       psz;
    HFONT      hfontOld;
    TEXTMETRIC tm;
    SZ	       szBuf[128];
    HBITMAP    hbmp;

    hinstApp = hInstance;

    /*
     * Create a permanent DC for the desktop, so that we can
     * draw anywhere on the desktop at anytime.
     */

    hdcDesktop = CreateDC("DISPLAY", NULL, NULL, NULL);

    /*
     * We MUST have enough memory to capture the client window. The amount
     * allocated here is larger in order to be certain that we'll have enough
     * for the entire tutorial. The worst case is the screen where the Write
     * window gets maximized and the user presses the ESC key.
     */

    if ((hbmp = CreateBitmap(640, 520,
	    (BYTE) GetDeviceCaps(hdcDesktop, PLANES),
	    (BYTE) GetDeviceCaps(hdcDesktop, BITSPIXEL),
	    NULL)) == NULL) {
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
	return FALSE;
    }

    REMOVEOBJECT(&hbmp);

    DS("--------------------\n");

    iScreen = SCREEN_TUTOR_INTRO;
    iLesson = LESSON_NOCHANGE;

    // Save current border width, then force it to 3

    SystemParametersInfo(SPI_GETBORDER, 0, &nSavedBorderWith, 0);
    SystemParametersInfo(SPI_SETBORDER, 3, NULL, 0);

    // Get the width of the screen

    nScreenWidth = GetSystemMetrics(SM_CXSCREEN);
    nScreenHeight = GetSystemMetrics(SM_CYSCREEN);

    // If it isn't a VGA or better, then exit

    if (nScreenHeight < 480) {
	wErrorReport(IDS_VGA_REQUIRED);
	return FALSE;
    }

    // Find out how many colors the system is using

    cSystemColors = GetDeviceCaps(hdcDesktop, NUMCOLORS);
    fMonochrome = (cSystemColors < 16);

    // Save the current system colors, and then set our own

    for (i = 0; i <= COLOR_ENDCOLORS; i++) {
	aRgbSaveSysColors[i] = GetSysColor(i);
	aSysIndex[i] = i;
    }
    SetSysColors(COLOR_ENDCOLORS, aSysIndex, (fMonochrome ?
	aRgbMonoSysColors : aRgbDefaultSysColors));

    hcurArrow = hcurCurrent = LoadCursor(NULL, IDC_ARROW);

    hbmpDGray = LoadBitmap(hinstApp, MAKEINTRESOURCE(IDBMP_DGRAY));
    hbrDGray = CreatePatternBrush(hbmpDGray);

    hbmpDYellow = LoadBitmap(hinstApp, MAKEINTRESOURCE(IDBMP_DYELLOW));
    hbrDYellow = CreatePatternBrush(hbmpDYellow);

    hbrBlack = GetStockObject(BLACK_BRUSH);
    hbrWhite = GetStockObject(WHITE_BRUSH);
    hbrLtGray = GetStockObject(LTGRAY_BRUSH);

    hbrCue = CreateSolidBrush(CLR_CUE_INTERIOR);
    hbrCueBorder = CreateSolidBrush(CLR_CUE_BORDER);
    hbrMousePad = CreateSolidBrush(
	(fMonochrome ? RGB(0, 0, 0) : RGB(0, 128, 128)));

    hbmpDitherBlack =
	LoadBitmap(hinstApp, MAKEINTRESOURCE(IDBMP_BLKBRUSH));
    hbmpDitherLtGray =
	LoadBitmap(hinstApp, MAKEINTRESOURCE(IDBMP_LTGRAY));
    hbrDitherBlack = CreatePatternBrush(hbmpDitherBlack);
    hbrDitherLtGray = CreatePatternBrush(hbmpDitherLtGray);

    wassert(hbrDitherLtGray != NULL);

    // Register main window class

    wc.lpfnWndProc = MainWndProc;
    wc.lpszClassName = txtMainClassName;

    wc.style = CS_BYTEALIGNWINDOW | CS_CLASSDC;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = NULL;
    wc.hCursor = NULL;
    wc.hbrBackground = NULL;
    wc.lpszMenuName = NULL;

    if (!RegisterClass(&wc)) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    // Register client window class

    wc.lpfnWndProc = ClientWndProc;
    wc.lpszClassName = txtClientClassName;

    wc.style = CS_DBLCLKS | CS_BYTEALIGNWINDOW;

    if (!RegisterClass(&wc)) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

#ifdef DBL_DEMO

    // Register help window class

    wc.style = CS_BYTEALIGNWINDOW;
    wc.lpfnWndProc = HelpWndProc;
    wc.lpszClassName = txtHelpClassName;
    wc.hbrBackground = GetStockObject(WHITE_BRUSH);

    wc.hCursor = hcurArrow;

    if (!RegisterClass(&wc)) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

#endif

    // Register button bar window class

    wc.lpfnWndProc = ButtonBarWndProc;
    wc.lpszClassName = txtButtonBarClassName;

    wc.hbrBackground = GetStockObject(((cSystemColors > 4) ?
	GRAY_BRUSH : WHITE_BRUSH));

    if (!RegisterClass(&wc)) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }
    uCaptionHeight = GetSystemMetrics(SM_CYCAPTION);

    // Get handles to the system objects that we will need

    hbmpUpArrow = LoadBitmap(NULL, (LPSTR) OBM_UPARROW);

    /*
     * The main window is created as a popup window so that it will not
     * have a border or a caption.
     */

#ifdef DEBUG

    // Don't make it full screen in debugging version

    hwndMaster = CreateWindow(txtMainClassName, GetStringResource(IDS_TITLE),
	WS_POPUP, 0, 0, 640,
	480, NULL, NULL, hinstApp, NULL);
#else
    hwndMaster = CreateWindow(txtMainClassName, GetStringResource(IDS_TITLE),
	WS_POPUP, 0, 0, nScreenWidth,
	nScreenHeight, NULL, NULL, hinstApp, NULL);
#endif

    wassert(hwndMaster != NULL);
    if (hwndMaster == NULL) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    // Now that we've covered up the entire window, adjust screen height
    // and width so that the client window will be centered in the main
    // window should we have a greater then 640 x 480 resolution.

    if (nScreenHeight > 480) {
	nScreenHeight = 480;
    }

    if (nScreenWidth > 640) {
	nScreenWidth = 640;
    }

#ifdef OFFDESKTOP

    offYDesktop = (nScreenHeight - 480) / 2;
    offXDesktop = (nScreenWidth - 640) / 2;

#endif

    SetRect(&rcProgman, PROGMAN_LEFT + offXDesktop,
	PROGMAN_TOP + offYDesktop, PROGMAN_RIGHT + offXDesktop,
	PROGMAN_BOTTOM + offYDesktop);
    CopyRect(&rcClientProgman, &rcProgman);
    DesktopRcToClientRc(&rcClientProgman);

    txtHelv = AllocateResourceString(IDS_HELV);
    txtTmsRmn = AllocateResourceString(IDS_TMS_RMN);

    hfontHelv10Normal = CreateLogFont(hdcClient, txtHelv, 10, FALSE, FALSE);
    hfontHelv8Normal = CreateLogFont(hdcClient, txtHelv, 8, FALSE, FALSE);
    hfontTmsRmn24 = CreateLogFont(hdcClient, txtTmsRmn, 24, FALSE, FALSE);

    /*
     * Find the size of the two fonts that we use, and the difference in
     * height between the two fonts (baseline comparison only).
     */

    hfontOld = SelectObject(hdcClient, hfontTmsRmn24);
    GetTextMetrics(hdcClient, &tm);
    cLeadCharDiff = tm.tmAscent;
    SelectObject(hdcClient, hfontHelv10Normal);
    GetTextMetrics(hdcClient, &tm);
    nHelv10CharHeight = tm.tmHeight;

    // Calculate difference between drop-cap and normal character

    cLeadCharDiff -= tm.tmAscent;
    chBreakChar = (char) tm.tmBreakChar;

    psz = GetStringResource(IDS_NLIST_TEMPLATE);
    uWidthNumberedList = LOWORD(GetTextExtent(hdcClient, psz, strlen(psz)));

    // Find the difference between small-cap baselines

    cSmallCapCharDiff = tm.tmAscent;
    SelectObject(hdcClient, hfontHelv8Normal);
    GetTextMetrics(hdcClient, &tm);
    cSmallCapCharDiff -= tm.tmAscent;

    SelectObject(hdcClient, hfontOld);

    GetTextMetrics(hdcClient, &tm);
    nStandardCharHeight = tm.tmHeight;
    if (nStandardCharHeight > 16)
	f8514 = TRUE;	// also set to true if we only have System font

    /*
     * The height of buttons needs to be determined dynamically based on
     * the size of the text on the current display adapter.
     */

    cbBtnHeight = nStandardCharHeight + BTN_VERT_PADDING;

    nClientHeight = (nScreenHeight - (cbBtnHeight + 1));
    nClientWidth = nScreenWidth;

    // Used to have a left value of 20. Why?

    hwndClient = CreateWindow(txtClientClassName, txtZeroLength,
	WS_CHILD, 0 + offXDesktop, 0 + offYDesktop, nClientWidth,
	nClientHeight, hwndMaster, NULL, hinstApp, NULL);

    wassert(hwndClient != NULL);
    if (hwndClient == NULL) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    hwndButtonBar = CreateWindow(txtButtonBarClassName, txtZeroLength,
	WS_CHILD, 0 + offXDesktop, nClientHeight + offYDesktop,
	nClientWidth, cbBtnHeight + 1, hwndMaster, NULL, hinstApp, NULL);

    wassert(hwndButtonBar != NULL);
    if (hwndButtonBar == NULL) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    // Make the window visible and update its client area.

    ShowWindow(hwndMaster, SW_SHOW);
    UpdateWindow(hwndMaster);
    ShowWindow(hwndClient, SW_SHOW);
    UpdateWindow(hwndClient);
    ShowWindow(hwndButtonBar, SW_SHOW);
    UpdateWindow(hwndButtonBar);

    SetCursor(NULL);  // remove the mouse cursor
    SetCapture(hwndClient);

    GetBmpFromTopic(IDH_BMP_BULLET, &bpdBullet);

    pszDragTitle = AllocateResourceString(IDS_PROGMAN_TITLE);

    /*
     * We need to create the menu string dynamically, since we don't know
     * ahead of time if all the menus will fit when the string has been
     * been translated into other languages.
     *
     * The English menu looks like the following:
     *
     * "  &File    &Options    &Window    &Help"
     *
     */

    psz = GetStringResource(IDS_MENU_HELP);
    cbHelpMenu = LOWORD(GetTextExtent(hdcClient, psz, strlen(psz)));

    szBuf[0] = ' ';	// start with two blank spaces
    szBuf[1] = ' ';
    strcpy(szBuf + 2, GetStringResource(IDS_MENU_FILE));
    cb = strlen(szBuf);
    for (i = cb; i < cb + 4; i++)	// add 4 trailing spaces
	szBuf[i] = ' ';
    strcpy(szBuf + i, GetStringResource(IDS_MENU_OPTIONS));
    cb = strlen(szBuf);
    for (i = cb; i < cb + 4; i++)	// add 4 trailing spaces
	szBuf[i] = ' ';

    // Only add &Window if it will fit

    if (cbHelpMenu + LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) <
	    RECT_WIDTH(rcProgman)) {
	strcpy(szBuf + i, GetStringResource(IDS_MENU_WINDOW));
	cb = strlen(szBuf);
	for (i = cb; i < cb + 4; i++)	// add 4 trailing spaces
	    szBuf[i] = ' ';
    }
    strcpy(szBuf + i, GetStringResource(IDS_MENU_HELP));

    pszDragMenu = (PSTR) LocalAlloc(NONZEROLPTR, strlen(szBuf) + 1);
    wassert(pszDragMenu != NULL);
    strcpy(pszDragMenu, szBuf);

    NextScreen();

    return TRUE;
}


/***************************************************************************

    FUNCTION:	FinishInitializing

    PURPOSE:	Called after the first screen is displayed to finish
		any initialization that hasn't been done yet.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	05-Nov-1991 [ralphw]

***************************************************************************/

void _pascal FinishInitializing(void)
{
    RECT rc, rcTmp;
    PSTR psz;
    UINT cbBtnWidth;

    hcurFakeMou = LoadCursor(hinstApp, MAKEINTRESOURCE(IDCUR_MOU_POINTER));
    hcurClicked = LoadCursor(hinstApp, MAKEINTRESOURCE(IDCUR_CLICKED));

    uWidthTitleBmp = GetSystemMetrics(SM_CXSIZE) + 1;
    uHeightTitleBmp = GetSystemMetrics(SM_CYSIZE) + 1;

    lpfnTimer = (TIMERPROC) MakeProcInstance((FARPROC) TimerProc, hinstApp);

    fOrgMouseSwapped = fMouseSwapped = GetSystemMetrics(SM_SWAPBUTTON);

    // Create the navigation buttons

    GetWindowRect(hwndButtonBar, &rc);

    psz = GetStringResource(IDS_NAV_MENU);
    cbBtnWidth = LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) +
	BTN_HORZ_PADDING;

    ahwndNavButtons[INDEX_BTN_MENU] =
	CreateWindow("BUTTON", psz,
	WS_CHILD | BS_PUSHBUTTON,
	rc.right - NAV_BUTTON_WIDTH - cbBtnWidth - offXDesktop, 1,
	cbBtnWidth, cbBtnHeight, hwndButtonBar, (HMENU) IDBTN_MENU,
	hinstApp, NULL);

    ahwndNavButtons[INDEX_BTN_BACK] =
	CreateWindow("BUTTON", GetStringResource(IDS_NAV_BACK),
	WS_CHILD | BS_PUSHBUTTON,
	rc.right - (2 * NAV_BUTTON_WIDTH) - cbBtnWidth - offXDesktop, 1,
	NAV_BUTTON_WIDTH, cbBtnHeight, hwndButtonBar, (HMENU) IDBTN_BACK,
	hinstApp, NULL);

    ahwndNavButtons[INDEX_BTN_FWD] =
	CreateWindow("BUTTON", GetStringResource(IDS_NAV_FORWARD),
	WS_CHILD | BS_PUSHBUTTON,
	rc.right - (1 * NAV_BUTTON_WIDTH) - offXDesktop, 1,
	NAV_BUTTON_WIDTH, cbBtnHeight, hwndButtonBar, (HMENU) IDBTN_FORWARD,
	hinstApp, NULL);

    if (ahwndNavButtons[INDEX_BTN_BACK] == NULL ||
	    ahwndNavButtons[INDEX_BTN_MENU] == NULL ||
	    ahwndNavButtons[INDEX_BTN_FWD] == NULL) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return;
    }
    SetRectUsingWidths(&rcProgmanIcon, PROGMAN_ICON_LEFT_POS,
	nClientHeight -
	    ICON_WIDTH_HEIGHT - ICON_TO_TEXT_SPACE - (nStandardCharHeight * 2),
	ICON_WIDTH_HEIGHT,
	ICON_WIDTH_HEIGHT + ICON_TO_TEXT_SPACE + (nStandardCharHeight));

    CopyRect(&rcTmp, &rcProgmanIcon);
    DrawIconText(NULL, &rcProgmanIcon, pszDragTitle);

    if (rcTmp.left > rcProgmanIcon.left)
	offProgmanIcon = (rcTmp.left - rcProgmanIcon.left);

    SetRectUsingWidths(&rcWriteIcon, rcProgmanIcon.right + 16,
	rcProgmanIcon.top, ICON_WIDTH_HEIGHT, RECT_HEIGHT(rcProgmanIcon));

    psz = GetStringResource(IDS_WRITE_TITLE);
    CopyRect(&rcTmp, &rcWriteIcon);
    DrawIconText(NULL, &rcWriteIcon, psz);

    if (rcTmp.left > rcWriteIcon.left)
	offWriteIcon = (rcTmp.left - rcWriteIcon.left);

    // Set dimensions of Accesories group icon

    SetRectUsingWidths(&rcAccIcon, 100, GROUP_ICON_TOP,
	ICON_WIDTH_HEIGHT,
	RECT_HEIGHT(rcProgmanIcon));

    // Call DrawIconText to adjust dimensions to allow for the text

    psz = GetStringResource(IDS_ACC_GROUP_TITLE);
    CopyRect(&rcTmp, &rcAccIcon);
    DrawIconText(NULL, &rcAccIcon, psz);

    if (rcTmp.left > rcAccIcon.left)
	offAccIcon = (rcTmp.left - rcAccIcon.left);

    rcAccIcon.right = FRAME_TO_GROUP_ICON + RECT_WIDTH(rcAccIcon);
    rcAccIcon.left = FRAME_TO_GROUP_ICON;

    // Set dimensions of Main group icon

    SetRectUsingWidths(&rcMainIcon, 100, GROUP_ICON_TOP,
	ICON_WIDTH_HEIGHT,
	RECT_HEIGHT(rcProgmanIcon));

    psz = GetStringResource(IDS_MAIN_GROUP_TITLE);
    CopyRect(&rcTmp, &rcMainIcon);
    DrawIconText(NULL, &rcMainIcon, psz);

    if (rcTmp.left > rcMainIcon.left)
	offMainIcon = (rcTmp.left - rcMainIcon.left);

    rcMainIcon.right = rcAccIcon.right + 30 + RECT_WIDTH(rcMainIcon);
    rcMainIcon.left = rcAccIcon.right + 30;

    GetBmpFromTopic(IDH_BMP_DOIT, &bpdDoit);

    f486 = (BOOL) (GetWinFlags() & WF_CPU486);
    f286 = (BOOL) (GetWinFlags() & WF_CPU286);

    // For a color system, use a green brush. For monochrome, use white.

    hbrGreen = CreateSolidBrush(cSystemColors > 2 ?
	RGB(0, 255, 0) : RGB(255, 255, 255));

    txtKeyString = AllocateResourceString(IDS_KEYS);

    lpfnCBTProc = (HOOKPROC) MakeProcInstance((FARPROC) CBTProc, hinstApp);

    SetWindowsHook(WH_CBT, CBTProc);
}

/***************************************************************************

    FUNCTION:	RegisterWindowClasses

    PURPOSE:	Register all classes used by the Windows portion of the
		tutorial.

    RETURNS:

    COMMENTS:
	Don't change the order the classes are registered! Not all the class
	fields are set each time, relying instead on the setting for the
	previous class.

    MODIFICATION DATES:
	24-Aug-1991 [ralphw]

***************************************************************************/

static BOOL _pascal NEAR RegisterWindowClasses(void)
{
    WNDCLASS wc;
    static BOOL fRegistered = FALSE;

    if (fRegistered)
	return TRUE;
    hiconProgman = LoadIcon(hinstApp, MAKEINTRESOURCE(ID_PROGMAN_ICON));
    hiconWrite = LoadIcon(hinstApp, MAKEINTRESOURCE(ID_WRITE_ICON));
    hiconGroup = LoadIcon(hinstApp, MAKEINTRESOURCE(ID_GROUP_ICON));;

    wc.lpfnWndProc = ProgmanWndProc;
    wc.lpszClassName = txtProgmanClassName;

    wc.style = CS_DBLCLKS | CS_BYTEALIGNCLIENT;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinstApp;
    wc.hIcon = NULL;
    wc.hCursor = hcurArrow;
    wc.hbrBackground = GetStockObject(WHITE_BRUSH);
    wc.lpszMenuName = MAKEINTRESOURCE(IDPGM_PROGMANMENU);

    if (!RegisterClass(&wc)) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    // Register write window class

    wc.lpfnWndProc = WriteWndProc;
    wc.lpszClassName = txtWriteClassName;

    wc.lpszMenuName = MAKEINTRESOURCE(IDM_WRITEMENU);

    if (!RegisterClass(&wc)) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    // Register Accessories window class

    wc.lpfnWndProc = AccGroupWndProc;
    wc.lpszClassName = txtAccGroupClassName;

    wc.style = CS_DBLCLKS | CS_BYTEALIGNCLIENT;
    wc.hIcon = NULL;
    wc.lpszMenuName = NULL;

    if (!RegisterClass(&wc)) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    // Register bitmap-control window class

    wc.style = CS_VREDRAW | CS_HREDRAW; 	// Class style(s).
    wc.lpfnWndProc = BmpCtrlProc;

    wc.hbrBackground = NULL;
    wc.lpszClassName = txtBmpCtrlClassName;

    if (!RegisterClass(&wc)) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    return (fRegistered = TRUE);
}


/***************************************************************************

    FUNCTION:	InitWindowsSection

    PURPOSE:	Initialize the Windows portion of the tutorial

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	24-Aug-1991 [ralphw]
	19-Sep-1991 [ralphw]
	    Moved navigation button create to the main initialization
	    section, since they are now part of the mouse section as well.

***************************************************************************/

BOOL _pascal InitWindowsSection(void)
{
    int i;

    if (!RegisterWindowClasses())
	return FALSE;

    for (i = INDEX_BTN_BACK; i <= INDEX_BTN_FWD; i++)
	ShowWindow(ahwndNavButtons[i], SW_SHOW);

    return (fWindowSection = TRUE);
}

/***************************************************************************

    FUNCTION:	CreateProgmanWindow

    PURPOSE:	Creates the Program Manager window

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	08-Jun-1991 [ralphw]

***************************************************************************/

BOOL _pascal CreateProgmanWindow(int nShowFlag)
{
    RECT rc;

    // In the mouse section, the window is much smaller

    if (hwndProgman == NULL) {

	// Note that only the mouse section uses a vertical scroll bar

	hwndProgman = CreateWindow(txtProgmanClassName, pszDragTitle,
	    WS_OVERLAPPEDWINDOW,
	    rcProgman.left, rcProgman.top,
	    RECT_WIDTH(rcProgman), RECT_HEIGHT(rcProgman),
	    hwndClient, NULL, hinstApp, NULL);

	wassert(hwndProgman != NULL);
	if (hwndProgman == NULL) {
	    wErrorReport(IDS_INSUFICIENT_RESOURCES);
	    return FALSE;
	}

	GetClientRect(hwndProgman, &rc);

	hwndAccGroup = CreateWindow(txtAccGroupClassName,
	    GetStringResource(IDS_ACC_GROUP_TITLE),
	    (WS_OVERLAPPEDWINDOW & ~WS_OVERLAPPED) | WS_CHILD,
	    rc.left, rc.top + 5, RECT_WIDTH(rc) - 10,
	    RECT_HEIGHT(rcProgmanIcon) + 40,
	    hwndProgman, NULL,
	    hinstApp, NULL);

	wassert(hwndAccGroup != NULL);
	if (hwndAccGroup == NULL) {
	    wErrorReport(IDS_INSUFICIENT_RESOURCES);
	    return FALSE;
	}

	AddRestOfMenu(GetMenu(hwndProgman), RECT_WIDTH(rcProgman),
	    IDS_MENU_OPTIONS, IDS_MENU_WINDOW);
    }

    if (iScreen < SCREEN_APP_OPEN || iScreen > SCREEN_BUSYBOX_INTRO) {
	ShowWindow(hwndAccGroup, SW_HIDE);
	ShowWindow(hwndAccGroup, SW_HIDE);
    }
    else
	ShowWindow(hwndAccGroup, SW_SHOW);

    ShowWindow(hwndProgman, nShowFlag);
    if (nShowFlag == SW_SHOW) {
	InvalidateRect(hwndProgman, NULL, FALSE);
	UpdateWindow(hwndProgman);
    }

    /*
     * The Group window has already been repainted as part of the painting
     * of the Progman window.
     */

    return TRUE;
}


/***************************************************************************

    FUNCTION:	CreateWriteWindow

    PURPOSE:	Create the Write window

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	27-Aug-1991 [ralphw]

***************************************************************************/

#define WRITE_OVERLAP	20	// amount write window overlaps progman

BOOL _pascal CreateWriteWindow(void)
{
    RECT  rc;

    if (hwndWrite == NULL) {
	hwndWrite = CreateWindow(txtWriteClassName,
	    GetStringResource(IDS_WRITE_TITLE), WS_OVERLAPPEDWINDOW,
	    offXDesktop + WRITE_LEFT, offYDesktop + WRITE_TOP,
	    WRITE_RIGHT - WRITE_LEFT,
	    WRITE_BOTTOM - WRITE_TOP, hwndClient, NULL, hinstApp, NULL);

	wassert(hwndWrite != NULL);
	if (hwndWrite == NULL) {
	    wErrorReport(IDS_INSUFICIENT_RESOURCES);
	    return FALSE;
	}

	// Must set the window position before adding the menu

//	  SetDefaultWritePosition();
	GetWindowRect(hwndWrite, &rc);
	AddRestOfMenu(GetMenu(hwndWrite), RECT_WIDTH(rc),
	    IDS_MENU_EDIT, IDS_MENU_PARAGRAPH);
    }
    else
	SetDefaultWritePosition();

    ShowWindow(hwndWrite, SW_SHOW);
    UpdateWindow(hwndWrite);

    return TRUE;
}


/***************************************************************************

    FUNCTION:	SetDefaultWritePosition

    PURPOSE:	Change the Write window to the default position and size

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	08-Nov-1991 [ralphw]

***************************************************************************/

void _pascal SetDefaultWritePosition(void)
{
    wassert(hwndWrite != NULL);

    MoveWindow(hwndWrite, offXDesktop + WRITE_LEFT,
	offYDesktop + WRITE_TOP,
	WRITE_RIGHT - WRITE_LEFT,
	WRITE_BOTTOM - WRITE_TOP, TRUE);
}

/***************************************************************************

    FUNCTION:	CreateHelpWindow

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	09-Sep-1991 [ralphw]

***************************************************************************/

BOOL _pascal CreateHelpWindow(void)
{
    wassert(hwndHelp == NULL);

    hwndHelp = CreateWindow(txtHelpClassName, txtZeroLength,
	WS_POPUP, offXDesktop, offYDesktop, nScreenWidth,
	nScreenHeight, hwndMaster, NULL, hinstApp, NULL);

    wassert(hwndHelp != NULL);
    if (hwndHelp == NULL) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }
    return TRUE;
}


/***************************************************************************

    FUNCTION:	OnMasterCreateMsg

    PURPOSE:	Process WM_CREATE for hwndMaster

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	18-Sep-1991 [ralphw]

***************************************************************************/

int _pascal OnMasterCreateMsg(HWND hwnd)
{
    /*
     * Create a permanent DC for the screen, so that we can
     * always draw to the client area. We don't have to release it
     * because the class has its own dc (CS_CLASSDC).
     */

    hdcClient = GetDC(hwnd);

    // We need a memory DC whenever we draw bitmaps

    hdcMemory = CreateCompatibleDC(hdcClient);

    if (hdcClient == NULL || hdcDesktop == NULL || hdcMemory == NULL) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return -1;    // do not create the window
    }

    return 0;
}


/***************************************************************************

    FUNCTION:	OnMasterDestroyMsg

    PURPOSE:	Process WM_DESTROY for hwndMaster

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	18-Sep-1991 [ralphw]
	01-Feb-1992 [ralphw]
	    Moved the check for swapped mouse buttons to where
	    ProcessInputCharacter(VK_ESCAPE)

***************************************************************************/

void _pascal OnMasterDestroyMsg(void)
{
    if (lpfnCBTProc != NULL)
	UnhookWindowsHook(WH_CBT, lpfnCBTProc);

    /*
     * If the user swapped the mouse buttons, find out if they
     * want it to be permanent. If they don't, swap them back
     * to their original state.
     */

    wassert (fOrgMouseSwapped == fMouseSwapped);

    DestroyDragWindows();
    RemoveArtAndText();
    if (iScreen == SCREEN_CONNECT_DOTS + 1)
	EndDotProcessing();

    DeleteAllObjects();

    // Restore the system colors

    SetSysColors(COLOR_ENDCOLORS, aSysIndex, aRgbSaveSysColors);

    // Restore the original border width

    SystemParametersInfo(SPI_SETBORDER, nSavedBorderWith, NULL, 0);

    if (hwndMaster != NULL)
	PostQuitMessage(0);
}


/***************************************************************************

    FUNCTION:	DeleteAllObjects

    PURPOSE:	Delete all objects before exiting

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	01-Feb-1992 [ralphw]

***************************************************************************/

void _pascal DeleteAllObjects(void)
{
    static BOOL fAlreadyDeleted = FALSE;
    int i;

    if (fAlreadyDeleted)
	return;
    fAlreadyDeleted = TRUE;

    // Kill any active timers before we remove what they may be using

    for (i = 1; i < 15; i++) {
	if (idTimers & (1 << i))
	    StopATimer(1 << i);
    }

    RemoveAllBitmaps();

    // RemoveObject() only deletes the object if it is non-NULL.
    // It also zeros the handle.

    REMOVEOBJECT(&hfontHelv10Normal);
    REMOVEOBJECT(&hfontTmsRmn24);
    REMOVEOBJECT(&hfontTmsRmn22);
    REMOVEOBJECT(&hfontBold);

    if (hdcMemory != NULL)
	DeleteDC(hdcMemory);
    if (hdcDesktop != NULL)
	DeleteDC(hdcDesktop);
    if (hdcClient != NULL)
	DeleteDC(hdcClient);

    REMOVEOBJECT(&hbrDitherBlack);
    REMOVEOBJECT(&hbrDitherLtGray);
    REMOVEOBJECT(&hbrCue);
    REMOVEOBJECT(&hbrGreen);
    REMOVEOBJECT(&hbrCueBorder);
    REMOVEOBJECT(&hbrCueBorder);

    REMOVEOBJECT(&hbmpDitherBlack);
    REMOVEOBJECT(&hbmpDitherLtGray);
    REMOVEOBJECT(&hbmpDGray);
    REMOVEOBJECT(&hbmpDYellow);

    REMOVEOBJECT(&bpdBullet.hbmp);
    REMOVEOBJECT(&bpdDoit.hbmp);
    REMOVEOBJECT(&bpdPreload.hbmp);
    REMOVEOBJECT(&bpdSaveScreen.hbmp);
    REMOVEOBJECT(&bpdDirs.hbmp);
    REMOVEOBJECT(&bpdDrives.hbmp);
    REMOVEOBJECT(&bpdCombo.hbmp);
    REMOVEOBJECT(&bpdEscKey.hbmp);
}


/***************************************************************************

    FUNCTION:	AddRestOfMenu

    PURPOSE:	Add menus for as long as there is room

    PARAMETERS:
	hmenu	    handle of the menu
	cbMenu	    width of the menu bar
	nFirstMenu  first menu it
	nLastMenu   last menu id

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	03-Jan-1992 [ralphw]

***************************************************************************/

#define MENU_SEPARATION 	12

static void _pascal NEAR AddRestOfMenu(HMENU hmenu, int cbMenu,
    int nFirstMenu, int nLastMenu)
{
    int   cbMenuText, i, cb;
    HMENU hmenuPopup;
    PSTR  psz;

    psz = GetStringResource(IDS_MENU_HELP);

    // Help and File menu are approximately the same size

    cbMenuText = (LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) * 2) +
	MENU_SEPARATION;

    // Add menus only as long as they fit

    for (i = nFirstMenu; i <= nLastMenu; i++) {
	psz = GetStringResource(i);
	cb = LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) +
	    MENU_SEPARATION;
	if (cb + cbMenuText > cbMenu)
	    break;
	hmenuPopup = CreatePopupMenu();
	AppendMenu(hmenu, MF_ENABLED | MF_POPUP, (UINT) hmenuPopup, psz);
	cbMenuText += cb;
    }

    // We always add the help menu

    hmenuPopup = CreatePopupMenu();
    AppendMenu(hmenu, MF_ENABLED | MF_POPUP, (UINT) hmenuPopup,
	GetStringResource(IDS_MENU_HELP));
}
