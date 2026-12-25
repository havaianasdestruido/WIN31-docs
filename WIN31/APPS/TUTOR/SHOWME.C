/****************************************************************************

    MODULE:	screen.c

    COMMENTS:	Contains various functions for handling the screen-only
		portions, and for changing lessons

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
#define NOMB
#define NOMENUS
#define NOMETAFILE
#define NOMINMAX
#define NOOPENFILE
#define NOPROFILER
#define NORESOURCE
#define NOSOUND
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH
#define NOWINOFFSETS

/* End AddDef created defines */

#define OEMRESOURCE	// Include OBM_ constants

#define STRICT

#include <windows.h>	// required for all Windows applications
#include "header.h"	// specific to this program
#include "help.h"
#include "screen.h"
#include "defines.h"
#include "text.h"
#include "busybox.h"
#include "dialogs.h"

/* lint -e755 */

#define SHOW_ME_GROUP_OPEN	10
#define SHOW_ME_ACC_OPEN	20
#define SHOW_ME_MAXIMIZE	30
#define SHOW_ME_RESTORE_MAX	40
#define SHOW_ME_MOVE		50
#define SHOW_ME_SIZE		60
#define SHOW_ME_RADIO		70
#define SHOW_ME_CHECK		80
#define SHOW_ME_SPIN		90
#define SHOW_ME_COMBO		100
#define SHOW_ME_RESTORE_WRITE	110
#define SHOW_ME_MINIMIZE	120
#define SHOW_ME_RESTORE_PROG	130
#define SHOW_ME_CLOSE		140
#define SHOW_ME_FOCUS		150
#define SHOW_ME_MENU		160
#define SHOW_ME_DLG		170

#define SHOW_DRAG_DEMO		180

#define SHOW_ME_FINISH		200

static int iShowMe;
static HCURSOR hcurSideSize, hcurTopSize;

static void _pascal NEAR CreateClosingTextBox(UINT idText);
static void _pascal NEAR SwitchToNextScreen(UINT idScreen);
static BOOL _pascal NEAR ChangeFinger(int indexHand);

static HWND hwndControl;

/***************************************************************************

    FUNCTION:	doShowMe

    PURPOSE:	Initialize a Show Me demonstration

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	28-Aug-1991 [ralphw]

***************************************************************************/

void _pascal doShowMe(void)
{
    RECT rcAcc, rcWrite, rcDlg;
    int i;
    MSG msg;

    if (iScreen >= FIRST_WIN_SCREEN) {
	for (i = INDEX_BTN_BACK; i <= INDEX_BTN_FWD; i++)
	    EnableWindow(ahwndNavButtons[i], FALSE);
    }
    fShowSection = TRUE;

    if (fDrawCue)
	RemoveCueMsg();

    fShowingToMe = TRUE;
    if (iScreen != SCREEN_DRAG_INTRO + 1) {
	RemoveTextWindowFrame();
	UpdateWindow(hwndClient);
    }

    switch (iScreen) {
	case SCREEN_DRAG_INTRO + 1:
	    // bmpdata[0] = Accessories group
	    // bmpdata[1] = Main group
	    // bmpdata[2] = Hand and mouse
	    // bmpdata[3] = Monitor

	    // Flush all button up messages

	    while (PeekMessage(&msg, NULL, WM_LBUTTONUP,
		WM_LBUTTONUP, PM_REMOVE));

	    fDragDemo = TRUE;
	    iShowMe = SHOW_DRAG_DEMO;
	    fShownToMe = TRUE;

	    // Move the cursor to its starting position

	    fShowCursor = TRUE;
	    SetCursorPos(70, 20);

	    // Display the two groups

	    BlitToDC(hdcClient, hdcMemory, bmpdata[0].hbmp, &bmpdata[0].rc);
	    BlitToDC(hdcClient, hdcMemory, bmpdata[1].hbmp, &bmpdata[1].rc);

	    nJournalUpdateBitmap = 0;	// Don't move the hand bitmap

	    // Move the mouse to the middle of the Accessories group

	    StartMousePlayback(bmpdata[0].rc.left + offAccIcon +
		    (ICON_WIDTH_HEIGHT / 2),
		bmpdata[0].rc.top + (ICON_WIDTH_HEIGHT / 2),
		ANIMATE_MOVE_CLICK, TRUE);
	    break;

	case SCREEN_OPEN_GROUP_SUMMARY:
	    iShowMe = SHOW_ME_GROUP_OPEN;

	    if (fShownToMe) {
		PopBitmaps();
		CreateProgmanWindow(SW_SHOW);
	    }

	    /*
	     * When we get back to the <Do it> <Show Me> screen, we will
	     * want to change <Show me> to <Show Me Again>
	     */

	    fShownToMe = TRUE;

	    StartMousePlayback(rcProgman.left + FRAME_TO_GROUP_ICON +
		    offAccIcon + (ICON_WIDTH_HEIGHT / 2),
		rcProgman.top + GROUP_ICON_TOP + (2 * uCaptionHeight) +
		    (ICON_WIDTH_HEIGHT / 2),
		ANIMATE_DBL_CLICK, FALSE);
	    break;

	case SCREEN_APP_OPEN_SUMMARY:
	    iShowMe = SHOW_ME_ACC_OPEN;

	    if (fShownToMe) {
		PopBitmaps();
		PopBitmaps();
		DestroyWindow(hwndWrite);
		hwndWrite = NULL;
		ShowWindow(hwndProgman, SW_SHOW);
		UpdateWindow(hwndProgman);
		UpdateWindow(hwndClient);	// redraw area under Write
	    }

	    fShownToMe = TRUE;

	    GetWindowRect(hwndAccGroup, &rcAcc);

	    StartMousePlayback(
		rcAcc.left + arcAccIcons[INDEX_WRITE].left +
		    ((arcAccIcons[INDEX_WRITE].right -
		    arcAccIcons[INDEX_WRITE].left) / 2),
		rcAcc.top + uCaptionHeight +
			arcAccIcons[INDEX_WRITE].top +
		    ((arcAccIcons[INDEX_WRITE].bottom -
		    arcAccIcons[INDEX_WRITE].top) / 2),
		ANIMATE_DBL_CLICK, FALSE);
	    break;

	case SCREEN_MAX_BUTTON_SUMMARY:
	    iShowMe = SHOW_ME_MAXIMIZE;

	    if (fShownToMe) {

		// bmpdata[0] = write
		// bmpdata[1] = write-progman (not displayed)
		// bmpdata[2] = progman (not displayed)

		PopBitmaps();
		bmpdata[1].fNoDisplay = FALSE;
		bmpdata[0].fNoDisplay = FALSE;

		ShowWindow(hwndWrite, SW_RESTORE);
		ShowWindow(hwndWrite, SW_HIDE);
		InvalidateRect(hwndClient, NULL, TRUE);  // redraw entire screen
		UpdateWindow(hwndClient);
	    }

	    fShownToMe = TRUE;

	    GetWindowRect(hwndWrite, &rcWrite);

	    StartMousePlayback(
		rcWrite.right - GetSystemMetrics(SM_CXFRAME) -
		    (GetSystemMetrics(SM_CXSIZE) / 2),
		rcWrite.top + GetSystemMetrics(SM_CYFRAME) +
		    (GetSystemMetrics(SM_CYSIZE) / 2),
		ANIMATE_SINGLE_CLICK, FALSE);
	    break;

	case SCREEN_RESTORE_SUMMARY:
	    iShowMe = SHOW_ME_RESTORE_MAX;

	    if (fShownToMe) {

		// Maximize the Write window

		bmpdata[1].fNoDisplay = TRUE;	    // Hide progman bitmap
		PushBitmaps();	    // Save all bitmaps
		ConvertMaximizedWriteToBmp();
	    }

	    fShownToMe = TRUE;

	    StartMousePlayback(
		nClientWidth - GetSystemMetrics(SM_CXFRAME) -
		    (GetSystemMetrics(SM_CXSIZE) / 2),
		GetSystemMetrics(SM_CYFRAME) +
		    GetSystemMetrics(SM_CYSIZE) / 2,
		ANIMATE_SINGLE_CLICK, TRUE);
	    break;

	case SCREEN_MIN_PROGMAN:

	    iShowMe = SHOW_ME_MINIMIZE;

	    if (fShownToMe) {

		// Means we're re-running the demo

		fDrawWriteIcon = FALSE;
		InvalidateRect(hwndClient, &rcWriteIcon, TRUE);
		UpdateWindow(hwndClient);
		ShowWindow(hwndWrite, SW_NORMAL);
		SetFocus(hwndWrite);
	    }

	    fShownToMe = TRUE;

	    GetWindowRect(hwndWrite, &rcWrite);
	    i = GetSystemMetrics(SM_CXSIZE);

	    StartMousePlayback(
		rcWrite.right - GetSystemMetrics(SM_CXFRAME) -
		    (i / 2) - i,
		rcWrite.top + GetSystemMetrics(SM_CYFRAME) +
		    (GetSystemMetrics(SM_CYSIZE) / 2),
		ANIMATE_SINGLE_CLICK, FALSE);
	    break;

	case SCREEN_MOVING_AGAIN:
	    iShowMe = SHOW_ME_MOVE;

	    if (fShownToMe) {
		PopBitmaps();
		ShowWindow(hwndWrite, SW_SHOW);
		SetDefaultWritePosition();
		SetupMovingLesson();
		UpdateWindow(hwndWrite);
		UpdateWindow(hwndClient);
	    }

	    fShownToMe = TRUE;

	    GetWindowRect(hwndWrite, &rcOrgWrite);
	    CopyRect(&rcFocus, &rcOrgWrite);
	    CopyRect(&rcWrite, &rcOrgWrite);
	    ScreenRectToClientRect(hwndClient, &rcFocus);
	    PushBitmaps();	// Save all bitmaps
	    UpdateWindow(hwndWrite);
	    ConvertWindowToBmp(hwndWrite);
	    hcurCurrent = hcurFakeMou;
	    SetCursor(hcurCurrent);

	    StartMousePlayback(
		rcWrite.left + (RECT_WIDTH(rcWrite) / 3),
		(rcWrite.top + GetSystemMetrics(SM_CYFRAME) +
		    (uCaptionHeight / 2)),
		ANIMATE_MOVE_CLICK, FALSE);
	    break;

	case SCREEN_SIZING_AGAIN:
	    if (idTimers & ID_TIMER_HIGHLIGHT)
		StopATimer(ID_TIMER_HIGHLIGHT);    // stop flashing rectangle

	    iShowMe = SHOW_ME_SIZE;

	    SetDefaultWritePosition();

	    if (fShownToMe) {
		PopBitmaps();
		SetupSizingLesson();
	    }

	    fShownToMe = TRUE;

	    GetWindowRect(hwndWrite, &rcOrgWrite);
	    CopyRect(&rcFocus, &rcOrgWrite);
	    CopyRect(&rcWrite, &rcOrgWrite);
	    ScreenRectToClientRect(hwndClient, &rcFocus);
	    ConvertWindowToBmp(hwndWrite);
	    if (hcurSideSize == NULL)
		hcurSideSize = LoadCursor(hinstApp,
		    MAKEINTRESOURCE(IDCUR_SIDE_SIZE));
	    if (hcurTopSize == NULL)
		hcurTopSize = LoadCursor(hinstApp,
		    MAKEINTRESOURCE(IDCUR_TOP_SIZE));

	    hcurCurrent = hcurFakeMou;
	    SetCursor(hcurCurrent);
	    StartMousePlayback(
		rcWrite.left + 1,
		rcWrite.top + (RECT_HEIGHT(rcWrite) / 2),
		ANIMATE_MOVE_CLICK, FALSE);
	    break;

	case SCREEN_WRITE_REST_SUMMARY:

	    iShowMe = SHOW_ME_RESTORE_WRITE;

	    if (fShownToMe) {

		// Means we're re-running the demo

		PopBitmaps();
		fDrawWriteIcon = TRUE;
		InvalidateRect(hwndClient, &rcWriteIcon, TRUE);
		UpdateWindow(hwndClient);
	    }

	    fShownToMe = TRUE;

	    StartMousePlayback(
		rcWriteIcon.left + RECT_WIDTH(rcWriteIcon) / 2 + offWriteIcon,
		rcWriteIcon.top + 4 + RECT_HEIGHT(rcWriteIcon) / 2,
		ANIMATE_DBL_CLICK, TRUE);
	    break;

	case SCREEN_FOCUS_INTRO:

	    iShowMe = SHOW_ME_RESTORE_PROG;

	    if (fShownToMe) {

		// Means we're re-running the demo

		PopBitmaps();
		fDrawProgmanIcon = TRUE;
		InvalidateRect(hwndClient, &rcProgmanIcon, FALSE);
		UpdateWindow(hwndClient);
	    }

	    fShownToMe = TRUE;

	    StartMousePlayback(
		rcProgmanIcon.left + RECT_WIDTH(rcProgmanIcon) / 2,
		rcProgmanIcon.top + 4 + RECT_HEIGHT(rcProgmanIcon) / 2,
		ANIMATE_DBL_CLICK, TRUE);
	    break;

	case SCREEN_CLOSE_SUMMARY:
	    iShowMe = SHOW_ME_CLOSE;

	    if (fShownToMe) {
		ShowWindow(hwndWrite, SW_SHOW);
		UpdateWindow(hwndWrite);
	    }

	    fShownToMe = TRUE;

	    SetFocus(hwndWrite);
	    PushBitmaps();
	    GetWindowRect(hwndWrite, &rcWrite);
	    ConvertWindowToBmp(hwndWrite);
	    hcurCurrent = hcurFakeMou;
	    SetCursor(hcurCurrent);

	    StartMousePlayback(
		rcWrite.left + (GetSystemMetrics(SM_CXSIZE) / 2),
		rcWrite.top + (GetSystemMetrics(SM_CYSIZE) / 2),
		ANIMATE_DBL_CLICK, FALSE);
	    break;

	case SCREEN_FOCUS_SUMMARY:
	    iShowMe = SHOW_ME_FOCUS;

	    if (fShownToMe) {
		PopBitmaps();
		ShowWindow(hwndWrite, SW_NORMAL);
		UpdateWindow(hwndWrite);
		ShowWindow(hwndProgman, SW_NORMAL);
		UpdateWindow(hwndProgman);
	    }
	    SetFocus(hwndProgman);

	    fShownToMe = TRUE;
	    GetWindowRect(hwndWrite, &rcWrite);
	    StartMousePlayback(
		(rcWrite.left + 10) + offXDesktop,
		(rcWrite.top + RECT_HEIGHT(rcWrite) / 2) + offYDesktop,
		ANIMATE_SINGLE_CLICK, FALSE);
	    break;

	case SCREEN_DIALOG_INTRO1:
	    iShowMe = SHOW_ME_MENU;

	    if (fShownToMe) {

		/*
		 * Can't use RemoveAllBitmaps() because we need the
		 * uncovered area invalidated.
		 */

		while (bmpdata[0].hbmp != NULL)
		    PopBitmaps();
		ShowWindow(hwndWrite, SW_SHOW);
		UpdateWindow(hwndClient);
	    }

	    fShownToMe = TRUE;
	    GetWindowRect(hwndWrite, &rcWrite);

	    StartMousePlayback(rcWrite.left + 20,
		rcWrite.top + uCaptionHeight +
		    GetSystemMetrics(SM_CYMENU) / 2,
		ANIMATE_SINGLE_CLICK, FALSE);
	    break;

	case SCREEN_DIALOG_SUMMARY:
	case SCREEN_BUSYBOX_INTRO:
	    iShowMe = SHOW_ME_DLG;

	    // Remove bitmaps, but don't invalidate them

	    RemoveAllBitmaps();

	    if (fShownToMe) {
		SetDefaultWritePosition();
		ShowWindow(hwndWrite, SW_SHOW);
		ConvertWindowToBmp(hwndWrite);
		ShowWindow(hwndDlgOpen, SW_SHOW);

		// Remove text selection

		SetWindowText(GetDlgItem(hwndDlgOpen, ID_FILE_NAME),
		    txtZeroLength);

		// Remove list-box selection

		SendDlgItemMessage(hwndDlgOpen, IDLB_FILES,
		    LB_SETCURSEL, (WPARAM) -1, 0);

		InvalidateRect(hwndClient, NULL, TRUE);
		UpdateWindow(hwndDlgOpen);
		UpdateWindow(hwndClient);
		RemoveAllBitmaps();	// Get rid of the Write bitmap again
	    }

	    fShownToMe = TRUE;
	    GetWindowRect(GetDlgItem(hwndDlgOpen, IDLB_FILES), &rcDlg);

	    StartMousePlayback(
		rcDlg.left + 20,
		rcDlg.top + (nHelv10CharHeight / 2),
		ANIMATE_SINGLE_CLICK, FALSE);
	    break;

	default:
	    wassert("missing demo" == NULL);
	    iShowMe = SHOW_ME_FINISH;
	    NextShowMe();
	    break;
    }
}


/***************************************************************************

    FUNCTION:	NextShowMe

    PURPOSE:	Continue a Show Me demonstration

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	28-Aug-1991 [ralphw]

***************************************************************************/

#define INDEX_HAND_BMP	2

void _pascal NextShowMe(void)
{
    RECT rcWrite, rc;
    int i;
    MSG msg;

    if (fDragDemo && PeekMessage(&msg, NULL, WM_LBUTTONUP,
	    WM_LBUTTONUP, PM_REMOVE)) {
	if (iShowMe == SHOW_DRAG_DEMO + 4)
	    StopSleeping();

	// Make certain we have the correct cursor

	hcurCurrent = hcurArrow;
	SetCursor(hcurCurrent);

	fShowSection = fShowingToMe = fShownToMe = FALSE;
	fDragDemo = FALSE;
	nJournalBitmapIndexHand = nJournalBitmapIndexGroup =
	    nJournalUpdateBitmap = 0;
	PostNextScreenMessage();
	return;
    }

    switch (iShowMe) {
	case SHOW_DRAG_DEMO:

	    // Move the Accessories group to its destinatiion

	    // bmpdata[0] = Accessories group
	    // bmpdata[1] = Main group
	    // bmpdata[2] = Hand and mouse (INDEX_HAND_BMP)
	    // bmpdata[3] = Monitor

	    // Change the mouse to the clicked variety

	    hcurCurrent = hcurClicked;
	    SetCursor(hcurCurrent);

	    // Make certain that the finger bitmap got loaded

	    if (bpdPreload.hbmp == NULL)
		GetBmpFromTopic(IDH_BMP_FINGER, &bpdPreload);

	    // Change the bitmap of the hand to use depressed finger

	    ChangeFinger(INDEX_HAND_BMP);    // 2 is the bitmap index

	    //	Tell the journal proc to move the hand bitmap as well as the
	    //	mouse

	    nJournalUpdateBitmap = -5;	// Vertical increment to use
	    nJournalBitmapIndexHand = INDEX_HAND_BMP;
	    nJournalBitmapIndexGroup = 0;	// Index to group bitmap
	    iShowMe++;

	    // Make certain the user didn't move the mouse out of position

	    SetCursorPos(ptDst.x, ptDst.y);
	    StartMousePlayback(DITHER_LEFT_ACC_GROUP + offAccIcon +
		    (ICON_WIDTH_HEIGHT / 2),
		DITHER_TOP_GROUP + (ICON_WIDTH_HEIGHT / 2),
		ANIMATE_MOVE_CLICK, TRUE);

	    break;

	case SHOW_DRAG_DEMO + 1:

	    // Move the mouse to the Main group

	    // Change the cursor back into an arrow

	    hcurCurrent = hcurArrow;
	    SetCursor(hcurCurrent);

	    // Get rid of the hand with the clicked mouse

	    REMOVEOBJECT(&bmpdata[INDEX_HAND_BMP].hbmp);

	    // Load the unclicked hand

	    GetBmpFromTopic(IDH_BMP_SOLID_PAD, &bpdPreload);

	    // Same position, different bitmap

	    bmpdata[INDEX_HAND_BMP].hbmp = bpdPreload.hbmp;
	    bpdPreload.hbmp = NULL;

	    // Display the new hand

	    BlitToDC(hdcClient, hdcMemory, bmpdata[INDEX_HAND_BMP].hbmp,
		&bmpdata[INDEX_HAND_BMP].rc);
	    nJournalUpdateBitmap = 5;		// Vertical increment to use
	    nJournalBitmapIndexHand = INDEX_HAND_BMP;
	    nJournalBitmapIndexGroup = -1;	// don't move group
	    iShowMe++;

	    SetCursorPos(ptDst.x, ptDst.y);
	    StartMousePlayback(bmpdata[1].rc.left + offMainIcon +
		    (ICON_WIDTH_HEIGHT / 2),
		bmpdata[1].rc.top + (ICON_WIDTH_HEIGHT / 2),
		ANIMATE_MOVE_CLICK, TRUE);

	    break;

	case SHOW_DRAG_DEMO + 2:

	    // Move the main group to its destination

	    // bmpdata[0] = Accessories group
	    // bmpdata[1] = Main group
	    // bmpdata[2] = Hand and mouse
	    // bmpdata[3] = Monitor

	    // Change the mouse to the clicked variety

	    hcurCurrent = hcurClicked;
	    SetCursor(hcurCurrent);

	    GetBmpFromTopic(IDH_BMP_FINGER, &bpdPreload);

	    // Change the bitmap of the hand to use depressed finger

	    ChangeFinger(INDEX_HAND_BMP);    // 2 is the bitmap index

	    //	Tell the journal proc to move the hand bitmap as well as the
	    //	mouse

	    nJournalUpdateBitmap = -5;	// Vertical increment to use
	    nJournalBitmapIndexHand = INDEX_HAND_BMP;
	    nJournalBitmapIndexGroup = 1;	// Index to group bitmap
	    iShowMe++;

	    SetCursorPos(ptDst.x, ptDst.y);
	    StartMousePlayback(DITHER_LEFT_MAIN_GROUP + offMainIcon +
		    (ICON_WIDTH_HEIGHT / 2),
		DITHER_TOP_GROUP + (ICON_WIDTH_HEIGHT / 2),
		ANIMATE_MOVE_CLICK, TRUE);

	    break;

	case SHOW_DRAG_DEMO + 3:

	    // End of demo

	    // Change the cursor back into an arrow

	    hcurCurrent = hcurArrow;
	    SetCursor(hcurCurrent);

	    // Get rid of the hand with the clicked mouse

	    REMOVEOBJECT(&bmpdata[INDEX_HAND_BMP].hbmp);

	    // Load the unclicked hand

	    GetBmpFromTopic(IDH_BMP_SOLID_PAD, &bpdPreload);

	    // Same position, different bitmap

	    bmpdata[INDEX_HAND_BMP].hbmp = bpdPreload.hbmp;
	    bpdPreload.hbmp = NULL;

	    // Display the new hand

	    BlitToDC(hdcClient, hdcMemory, bmpdata[INDEX_HAND_BMP].hbmp,
		&bmpdata[INDEX_HAND_BMP].rc);

	    nJournalUpdateBitmap = 5;		// Vertical increment to use
	    nJournalBitmapIndexHand = INDEX_HAND_BMP;
	    nJournalBitmapIndexGroup = -1;	// don't move group
	    iShowMe++;

	    StartSleeping(500);
	    break;

	case SHOW_DRAG_DEMO + 4:

	    // bmpdata[0] = Accessories group
	    // bmpdata[1] = Main group
	    // bmpdata[2] = Hand and mouse
	    // bmpdata[3] = Monitor

	    StopSleeping();

	    /*
	     * Restart the demo loop by resetting the position of all
	     * bitmaps, invalidating the entire window, and starting over.
	     */

	    OffsetRect(&bmpdata[0].rc, -bmpdata[0].rc.left, -bmpdata[0].rc.top);
	    OffsetRect(&bmpdata[1].rc, -bmpdata[1].rc.left, -bmpdata[1].rc.top);

	    OffsetRect(&bmpdata[1].rc, DITHER_LEFT_MAIN_GROUP, SOLID_TOP_GROUP);
	    OffsetRect(&bmpdata[0].rc, DITHER_LEFT_ACC_GROUP, SOLID_TOP_GROUP);

	    SetRectUsingWidths(&bmpdata[2].rc, PROGMAN_LEFT + 46,
		PROGMAN_TOP + 118 + (SOLID_TOP_GROUP - DITHER_TOP_GROUP),
		RECT_WIDTH(bmpdata[2].rc), RECT_HEIGHT(bmpdata[2].rc));

	    // Redraw the monitor

	    InvalidateRect(hwndClient, &bmpdata[3].rc, FALSE);
	    InvalidateMousePad();
	    UpdateWindow(hwndClient);
	    doShowMe();
	    break;

	case SHOW_ME_GROUP_OPEN:

	    // bmpdata[0] = NULL

	    SetShowVersion("IDH_SHOWME_OPEN_GROUP -- Windows Group 2");
	    ShowWindow(hwndProgman, SW_SHOW);
	    ShowWindow(hwndAccGroup, SW_SHOWNORMAL);
	    UpdateWindow(hwndAccGroup);
	    InvalidateRect(hwndProgman, NULL, TRUE);
	    UpdateWindow(hwndProgman);
	    ConvertWindowToBmp(hwndProgman);

	    CreateClosingTextBox(IDH_SHOWME_OPEN_GROUP);
	    break;

	case SHOW_ME_GROUP_OPEN + 1:
	    SwitchToNextScreen(SCREEN_OPEN_GROUP);
	    break;

	case SHOW_ME_ACC_OPEN:

	    // bmpdata[0] = progman (not displayed)

	    PushBitmaps();
	    SetShowVersion("IDH_SHOWME_OPEN_ACC -- Windows App 3.1");
	    ConvertWindowToBmp(hwndProgman);
	    PushBitmaps();
	    CreateWriteWindow();
	    ConvertWindowToBmp(hwndWrite);

	    CreateClosingTextBox(IDH_SHOWME_OPEN_ACC);
	    break;

	case SHOW_ME_ACC_OPEN + 1:
	    PopBitmaps();
	    PopBitmaps();
	    DestroyWindow(hwndWrite);
	    hwndWrite = NULL;
	    SwitchToNextScreen(SCREEN_APP_OPEN);
	    break;

	case SHOW_ME_MAXIMIZE:

	    // bmpdata[0] = write-progman (not displayed)
	    // bmpdata[1] = progman

	    SetShowVersion("IDH_SHOWME_MAX_BUTTON -- Windows Maximize 4.1: SHOW_ME_MAXIMIZE + 0");

	    bmpdata[1].fNoDisplay = TRUE;	// Hide progman bitmap

	    PushBitmaps();	// Save all bitmaps
	    ConvertMaximizedWriteToBmp();

	    /*
	     * Set lesson so that DoStandardTextWindow will set the text
	     * box size correctly.
	     */

	    CreateClosingTextBox(IDH_SHOWME_MAX_BUTTON);
	    break;

	case SHOW_ME_MAXIMIZE + 1:

	    // bmpdata[0] = write
	    // bmpdata[1] = write-progman (not displayed)
	    // bmpdata[2] = progman (not displayed)

	    PopBitmaps();
	    bmpdata[1].fNoDisplay = FALSE;
	    bmpdata[0].fNoDisplay = FALSE;

	    ShowWindow(hwndWrite, SW_RESTORE);
	    ShowWindow(hwndWrite, SW_HIDE);
	    InvalidateRect(hwndClient, NULL, TRUE);  // redraw entire screen
	    SwitchToNextScreen(SCREEN_MAX_BUTTON);
	    break;

	case SHOW_ME_RESTORE_MAX:
	    SetShowVersion("IDH_SHOWME_RESTORE_SUMMARY -- Windows Maximize 4.5");

	    PopBitmaps();
	    bmpdata[1].fNoDisplay = FALSE;
	    bmpdata[0].fNoDisplay = FALSE;

	    ShowWindow(hwndWrite, SW_RESTORE);
	    ShowWindow(hwndWrite, SW_HIDE);
	    InvalidateRect(hwndClient, NULL, TRUE);  // redraw entire screen
	    CreateClosingTextBox(IDH_SHOWME_RESTORE_SUMMARY);
	    break;

	case SHOW_ME_RESTORE_MAX + 1:
	    PushBitmaps();	// Save all bitmaps
	    bmpdata[1].fNoDisplay = TRUE;	// Hide progman bitmap
	    ConvertMaximizedWriteToBmp();
	    SwitchToNextScreen(SCREEN_RESTORE);
	    break;

	case SHOW_ME_MOVE + 0:

	    // Cursor has landed on the Title bar

	    hcurCurrent = hcurClicked;
	    SetCursor(hcurCurrent);
	    DrawFocusFrameRect(hdcClient, &rcFocus);
	    StartSleeping(500);
	    iShowMe++;
	    break;

	case SHOW_ME_MOVE + 1:

	    // we've paused, now start moving the focus rectangle

	    StopSleeping();
	    SetCapture(hwndClient);

	    // Set the starting cursor position

	    ptSrc.x = ptDst.x;
	    ptSrc.y = ptDst.y;

	    StartATimer(ID_TIMER_MOVE_WINDOW, MOVE_TIMER_SPEED);
	    iShowMe++;
	    break;

	case SHOW_ME_MOVE + 2:

	    // focus rectangle has been moved to destination

	    StopATimer(ID_TIMER_MOVE_WINDOW);
	    InflateRect(&rcMove, FRAME_BORDER_WIDTH, FRAME_BORDER_WIDTH);
	    OffsetRect(&bmpdata[0].rc, -(bmpdata[0].rc.left - rcMove.left),
		(rcMove.top - bmpdata[0].rc.top));
	    InflateRect(&rcMove, -FRAME_BORDER_WIDTH, -FRAME_BORDER_WIDTH);
	    OffsetRect(&rcMove, abs(HORZ_WINDOW_MOVEMENT),
		-VERT_WINDOW_MOVEMENT);
	    CopyRect(&rcFocus, &rcMove);	// save move rectangle
	    SetRectEmpty(&rcMove);     // don't redraw move rectangle

	    // normal cursor

	    hcurCurrent = hcurFakeMou;
	    SetCursor(hcurCurrent);
	    InvalidateRect(hwndClient, NULL, TRUE);
	    ValidateRect(hwndClient, &rcProgmanIcon);
	    UpdateWindow(hwndClient);
	    StartSleeping(1000);
	    iShowMe++;
	    break;

	case SHOW_ME_MOVE + 3:

	    // display the destination rectangle

	    StopSleeping();
	    CopyRect(&rcMove, &rcFocus);	// restore move rectangle
	    CopyRect(&rcFocus, &bmpdata[0].rc);
	    InflateRect(&rcMove, FRAME_BORDER_WIDTH, FRAME_BORDER_WIDTH);
	    InvalidateRect(hwndClient, &rcMove, FALSE);
	    InflateRect(&rcMove, -FRAME_BORDER_WIDTH, -FRAME_BORDER_WIDTH);
	    UpdateWindow(hwndClient);
	    StartSleeping(1000);
	    iShowMe++;
	    break;

	case SHOW_ME_MOVE + 4:

	    // we've shown them the dest rect, now show them the down click

	    StopSleeping();
	    hcurCurrent = hcurClicked;
	    SetCursor(hcurCurrent);
	    DrawFocusFrameRect(hdcClient, &rcFocus);  // draw focus rectangle

	    StartSleeping(500);
	    iShowMe++;
	    break;

	case SHOW_ME_MOVE + 5:

	    // we paused to show the click, now start moving the focus rect.

	    StopSleeping();
	    StartATimer(ID_TIMER_MOVE_WINDOW, MOVE_TIMER_SPEED);
	    iShowMe++;
	    break;

	case SHOW_ME_MOVE + 6:
	    StopATimer(ID_TIMER_MOVE_WINDOW);
	    hcurCurrent = hcurFakeMou;
	    SetCursor(hcurCurrent);
	    InflateRect(&rcMove, FRAME_BORDER_WIDTH, FRAME_BORDER_WIDTH);
	    OffsetRect(&bmpdata[0].rc, (rcMove.left - bmpdata[0].rc.left),
		-(bmpdata[0].rc.top - rcMove.top));
	    SetRectEmpty(&rcMove);
	    InvalidateRect(hwndClient, NULL, TRUE);
	    ValidateRect(hwndClient, &rcProgmanIcon);
	    UpdateWindow(hwndClient);
	    StartSleeping(1000);
	    iShowMe++;
	    break;

	case SHOW_ME_MOVE + 7:
	    StopSleeping();
	    hcurCurrent = hcurArrow;
	    SetCursor(hcurCurrent);
	    GetWindowRect(hwndWrite, &rcWrite);
	    SetCursorPos(rcWrite.left + (RECT_WIDTH(rcWrite) / 2),
		rcWrite.top - 50);
	    iScreen = SCREEN_MOVING;
	    CreateClosingTextBox(IDH_SHOWME_MOVING);
	    iScreen = SCREEN_MOVING_AGAIN;
	    ReleaseCapture();
	    break;

	case SHOW_ME_MOVE + 8:
	    PopBitmaps();
	    SwitchToNextScreen(SCREEN_MOVING);
	    break;

	case SHOW_ME_SIZE + 0:

	    // Cursor has landed on the border

	    hcurCurrent = hcurSideSize;
	    SetCursor(hcurCurrent);
	    DrawFocusFrameRect(hdcClient, &rcFocus);
	    StartSleeping(500);
	    iShowMe++;
	    break;

	case SHOW_ME_SIZE + 1:

	    // we've paused, now start moving the focus rectangle

	    StopSleeping();
	    SetCapture(hwndClient);

	    // Set the starting cursor position

	    ptSrc.x = ptDst.x;
	    ptSrc.y = ptDst.y;

	    StartATimer(ID_TIMER_HSIZE_WINDOW, MOVE_TIMER_SPEED);
	    iShowMe++;
	    break;

	case SHOW_ME_SIZE + 2:

	    // focus rectangle has been moved to destination

	    StopATimer(ID_TIMER_HSIZE_WINDOW);

	    // normal cursor

	    hcurCurrent = hcurFakeMou;
	    SetCursor(hcurCurrent);

//	      InflateRect(&rcMove, FRAME_BORDER_WIDTH, FRAME_BORDER_WIDTH);
	    PopBitmaps();
//	      UpdateWindow(hwndClient);
	    MoveWindow(hwndWrite, rcMove.left, rcMove.top,
		RECT_WIDTH(rcMove), RECT_HEIGHT(rcOrgWrite), TRUE);
	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndWrite);
	    ConvertWindowToBmp(hwndWrite);
//	      InflateRect(&rcMove, -FRAME_BORDER_WIDTH, -FRAME_BORDER_WIDTH);

	    // normal cursor

//	      InvalidateRect(hwndClient, NULL, TRUE);
//	      ValidateRect(hwndClient, &rcProgmanIcon);
//	      UpdateWindow(hwndClient);
	    StartSleeping(1000);
	    iShowMe++;
	    break;

	case SHOW_ME_SIZE + 3:

	    StopSleeping();

	    // Move to the bottom of the write window

	    SetCursorPos(ptDst.x, ptDst.y);
	    StartMousePlayback(
		rcOrgWrite.left + (RECT_WIDTH(rcOrgWrite) / 2),
		rcOrgWrite.bottom - 1,
		ANIMATE_MOVE_CLICK, FALSE);
	    iShowMe++;
	    break;

	case SHOW_ME_SIZE + 4:

	    // Cursor has landed on the border

	    hcurCurrent = hcurTopSize;
	    SetCursor(hcurCurrent);
	    DrawFocusFrameRect(hdcClient, &rcFocus);
	    StartSleeping(500);
	    iShowMe++;
	    break;

	case SHOW_ME_SIZE + 5:

	    // we've paused, now start moving the focus rectangle

	    StopSleeping();
	    StartATimer(ID_TIMER_VSIZE_WINDOW, MOVE_TIMER_SPEED);
	    iShowMe++;
	    break;

	case SHOW_ME_SIZE + 6:

	    StopATimer(ID_TIMER_VSIZE_WINDOW);

	    // focus rectangle has been moved to destination, timer has
	    // been killed.

	    InflateRect(&rcMove, FRAME_BORDER_WIDTH, FRAME_BORDER_WIDTH);
	    PopBitmaps();
	    MoveWindow(hwndWrite, rcMove.left, rcMove.top,
		RECT_WIDTH(rcMove), RECT_HEIGHT(rcMove), TRUE);
	    SetRectEmpty(&rcMove);
	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndWrite);
	    ConvertWindowToBmp(hwndWrite);

	    // Restore the real cursor

	    hcurCurrent = hcurArrow;
	    SetCursor(hcurCurrent);
	    InvalidateRect(hwndClient, NULL, TRUE);
	    ValidateRect(hwndClient, &rcProgmanIcon);
	    UpdateWindow(hwndClient);
	    StartSleeping(1000);
	    iShowMe++;
	    break;

	case SHOW_ME_SIZE + 7:
	    StopSleeping();
	    SetShowVersion("IDH_SHOWME_SIZING -- Windows Size ?.?");
	    CreateClosingTextBox(IDH_SHOWME_SIZING);
	    ReleaseCapture();
	    break;

	case SHOW_ME_SIZE + 8:
	    SetWindowPos(hwndWrite, NULL, rcOrgWrite.left,
		rcOrgWrite.top, RECT_WIDTH(rcOrgWrite),
		RECT_HEIGHT(rcOrgWrite), SWP_NOZORDER);
	    SwitchToNextScreen(SCREEN_SIZING);
	    break;

	case SHOW_ME_CHECK + 0:
	    StartSleeping(500);
	    iShowMe++;
	    break;

	case SHOW_ME_CHECK + 1:
	    StopSleeping();
	    if (hwndControl == ahwndDlg[INDEX_HWND_SAUCE]) {
		hwndControl = ahwndDlg[INDEX_HWND_NUTS];
		GetWindowRect(hwndControl, &rc);
		StartMousePlayback(
		    rc.left + 6,
		    rc.top + (RECT_HEIGHT(rc) / 2),
		    ANIMATE_SINGLE_CLICK, FALSE);
		iShowMe--;
	    }
	    else {
		hwndControl = ahwndDlg[INDEX_HWND_SAUCE];
		GetWindowRect(hwndControl, &rc);
		StartMousePlayback(
		    rc.left + 6,
		    rc.top + (RECT_HEIGHT(rc) / 2),
		    ANIMATE_SINGLE_CLICK, FALSE);
		iShowMe = SHOW_ME_FINISH;
	    }
	    break;

	case SHOW_ME_COMBO + 0:
	    StartSleeping(500);
	    iShowMe++;
	    break;

	case SHOW_ME_COMBO + 1:
	    StopSleeping();
	    GetWindowRect(hwndControl, &rc);

	    // Click on the scroll bar button

	    StartMousePlayback(
		rc.right - 5,
		(rc.top + COMBOBOX_HEIGHT) - 20,
		ANIMATE_SINGLE_CLICK, FALSE);
	    iShowMe++;
	    break;

	case SHOW_ME_COMBO + 2:
	    StartSleeping(500);
	    iShowMe++;
	    break;

	case SHOW_ME_COMBO + 3:
	    StopSleeping();
	    GetWindowRect(hwndControl, &rc);

	    // Click on the bottom item

	    StartMousePlayback(
		rc.left + RECT_WIDTH(rc) / 2,
		(rc.top + COMBOBOX_HEIGHT) - 20,
		ANIMATE_SINGLE_CLICK, FALSE);
	    iShowMe = SHOW_ME_FINISH;
	    break;

	case SHOW_ME_SPIN + 0:
	    StartSleeping(400);
	    iShowMe++;
	    break;

	case SHOW_ME_SPIN + 1:
	    StopSleeping();
	    GetWindowRect(hwndControl, &rc);
	    StartMousePlayback(
		rc.left + 6,
		rc.top + (RECT_HEIGHT(rc) / 4),
		ANIMATE_SINGLE_CLICK, FALSE);
	    iShowMe++;
	    break;

	case SHOW_ME_SPIN + 2:
	    StartSleeping(400);
	    iShowMe++;
	    break;

	case SHOW_ME_SPIN + 3:
	    StopSleeping();
	    GetWindowRect(hwndControl, &rc);
	    StartMousePlayback(
		rc.left + 6,
		rc.bottom - (RECT_HEIGHT(rc) / 4),
		ANIMATE_SINGLE_CLICK, FALSE);
	    iShowMe = SHOW_ME_FINISH;
	    break;

	case SHOW_ME_RESTORE_WRITE:

	    ShowWindow(hwndWrite, SW_NORMAL);
	    UpdateWindow(hwndWrite);
	    ConvertWindowToBmp(hwndWrite);
	    fDrawWriteIcon = FALSE;
	    InvalidateRect(hwndClient, &rcWriteIcon, TRUE);

	    CreateClosingTextBox(IDH_RESTORE_WRITE_SUMMARY);
	    break;

	case SHOW_ME_RESTORE_WRITE + 1:
	    PopBitmaps();
	    fDrawWriteIcon = TRUE;
	    InvalidateRect(hwndClient, &rcWriteIcon, TRUE);
	    SwitchToNextScreen(SCREEN_WRITE_RESTORE);
	    break;

	case SHOW_ME_RESTORE_PROG:
	    ShowWindow(hwndProgman, SW_SHOW);
	    UpdateWindow(hwndProgman);
	    PushBitmaps();
	    ConvertWindowToBmp(hwndProgman);
	    fDrawProgmanIcon = FALSE;
	    InvalidateRect(hwndClient, &rcProgmanIcon, TRUE);

	    CreateClosingTextBox(IDH_FOCUS_SHOWME_SUMMARY);
	    break;

	case SHOW_ME_RESTORE_PROG + 1:
	    PopBitmaps();
	    PopBitmaps();
	    fDrawProgmanIcon = TRUE;
	    InvalidateRect(hwndClient, &rcProgmanIcon, TRUE);
	    SwitchToNextScreen(SCREEN_FOCUS_EXPLAIN);
	    break;

	case SHOW_ME_MINIMIZE:
	    ShowWindow(hwndWrite, SW_HIDE);
	    fDrawWriteIcon = TRUE;
	    fDrawIcons = TRUE;
	    InvalidateRect(hwndClient, &rcWriteIcon, TRUE);

	    CreateClosingTextBox(IDH_SHOWME_MINIMIZE);
	    break;

	case SHOW_ME_MINIMIZE + 1:
	    fDrawWriteIcon = FALSE;
	    InvalidateRect(hwndClient, &rcWriteIcon, TRUE);
	    PushBitmaps();
	    SwitchToNextScreen(SCREEN_MINIMIZE);
	    break;

	case SHOW_ME_CLOSE:
	    PopBitmaps();
	    InvalidateRect(hwndClient, NULL, TRUE);
	    CreateClosingTextBox(IDH_CLOSE_SHOWME_SUM);
	    break;

	case SHOW_ME_CLOSE + 1:
	    PopBitmaps();	// Remove write bitmap
	    SwitchToNextScreen(SCREEN_CLOSE_DOIT);
	    break;

	case SHOW_ME_FOCUS + 0:
	    SetFocus(hwndWrite);
	    CreateWriteProgmanBmp();
	    CreateClosingTextBox(IDH_FOCUS_WRITE_SHOWME_SUM);
	    break;

	case SHOW_ME_FOCUS + 1:
	    PopBitmaps();
	    SwitchToNextScreen(SCREEN_FOCUS_DOIT);
	    break;

	case SHOW_ME_FINISH:
	    hcurCurrent = hcurArrow;
	    SetCursor(hcurCurrent);
	    fShowingToMe = FALSE;
	    fShowSection = FALSE;
	    for (i = INDEX_BTN_BACK; i <= INDEX_BTN_FWD; i++)
		EnableWindow(ahwndNavButtons[i], TRUE);
	    break;

	case SHOW_ME_MENU:
	    StartSleeping(500);
	    iShowMe++;
	    break;

	case SHOW_ME_MENU + 1:
	    StopSleeping();

	    GetWindowRect(hwndWrite, &rcWrite);
	    SetCursorPos(ptDst.x, ptDst.y);
	    StartMousePlayback(
		rcWrite.left + 20,
		rcWrite.top + uCaptionHeight +
		    GetSystemMetrics(SM_CYMENU) / 2 +
		    (2 * GetSystemMetrics(SM_CYMENU) + 4),
		ANIMATE_SINGLE_CLICK, FALSE);
	    iShowMe++;
	    break;

	case SHOW_ME_MENU + 2:

	    /*
	     * We need to sleep for a bit to give the system time to get
	     * the Open menu command sent to the Write window and processed
	     * into the Open file dialog box.
	     */

	    StartSleeping(200);
	    iShowMe++;
	    break;

	case SHOW_ME_MENU + 3:
	    StopSleeping();
	    if (hwndDlgOpen != NULL) {
		ConvertWindowToBmp(hwndWrite);
		PushBitmaps();
		UpdateWindow(hwndDlgOpen);
		ConvertWindowToBmp(hwndDlgOpen);
		DeleteFileOpen();
	    }
	    CreateClosingTextBox(IDH_SHOWME_OPEN_MENU);
	    break;

	case SHOW_ME_MENU + 4:
	    InvalidateRect(hwndClient, NULL, TRUE);
	    SwitchToNextScreen(SCREEN_OPEN_MENU);
	    break;

	case SHOW_ME_DLG:
	    StartSleeping(500);
	    iShowMe++;
	    break;

	case SHOW_ME_DLG + 1:
	    StopSleeping();
	    GetWindowRect(GetDlgItem(hwndDlgOpen, IDOK), &rc);
	    SetCursorPos(ptDst.x, ptDst.y);
	    StartMousePlayback(
		rc.left + (RECT_WIDTH(rc) / 2),
		rc.top + (RECT_HEIGHT(rc) / 2),
		ANIMATE_SINGLE_CLICK, FALSE);
	    iShowMe++;
	    break;

	case SHOW_ME_DLG + 2:
	    InvalidateRect(hwndClient, NULL, TRUE);
	    ShowWindow(hwndDlgOpen, SW_HIDE);
	    iScreen = SCREEN_BUSYBOX_INTRO;
	    CreateWriteWindow();
	    ConvertWindowToBmp(hwndWrite);
	    CreateClosingTextBox(IDH_SHOWME_DIALOG);
	    break;

	case SHOW_ME_DLG + 3:
	    iScreen = SCREEN_DIALOG_SUMMARY;
	    SetDefaultWritePosition();
	    ShowWindow(hwndWrite, SW_SHOW);
	    ConvertWindowToBmp(hwndWrite);
	    PushBitmaps();
	    ShowWindow(hwndDlgOpen, SW_SHOW);

	    // Remove text selection

	    SetWindowText(GetDlgItem(hwndDlgOpen, ID_FILE_NAME),
		txtZeroLength);

	    // Remove list-box selection

	    SendDlgItemMessage(hwndDlgOpen, IDLB_FILES,
		LB_SETCURSEL, (WPARAM) -1, 0);

	    InvalidateRect(hwndClient, NULL, TRUE);
	    SwitchToNextScreen(SCREEN_DIALOG);
	    break;
    }
}


/***************************************************************************

    FUNCTION:	SwitchToNextScreen

    PURPOSE:	Clear flags, re-enable navigation windows, and post
		a message to move on to the next screen.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	09-Nov-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR SwitchToNextScreen(UINT idScreen)
{
    int i;

    iScreen = idScreen;
    for (i = INDEX_BTN_BACK; i <= INDEX_BTN_FWD; i++)
	EnableWindow(ahwndNavButtons[i], TRUE);
    fShowSection = fShowingToMe = FALSE;
    PostNextScreenMessage();
}



/***************************************************************************

    FUNCTION:	DrawFocusFrameRect

    PURPOSE:	Draw a frame focus rectangle (larger then a normal focus
		rectangle)

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	01-Nov-1991 [ralphw]

***************************************************************************/

void _pascal DrawFocusFrameRect(HDC hdc, const PRECT prc)
{
    RECT rc;

    CopyRect(&rc, prc);
    DrawFocusRect(hdc, &rc);
    InflateRect(&rc, -1, -1);
    DrawFocusRect(hdc, &rc);
    InflateRect(&rc, -1, -1);
    DrawFocusRect(hdc, &rc);
}


/***************************************************************************

    FUNCTION:	CreateClosingTextBox

    PURPOSE:	Create box with Continue and Demo buttons

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	02-Nov-1991 [ralphw]
	03-Jan-1992 [ralphw]
	    Stack buttons vertically if they don't fit side by side

***************************************************************************/

static void _pascal NEAR CreateClosingTextBox(UINT idText)
{
    RECT rc;
    PSTR psz;
    UINT cbWidth;
    int  nContinueRightSide;

    RemoveTextWindowFrame();
    SetTextDimensions();

    // Make certain the buttons will fit in the text box

    GetWindowRect(hwndDemo, &rc);
    if (RECT_WIDTH(rc) > RECT_WIDTH(rcMainText))
	rcMainText.right = rcMainText.left + RECT_WIDTH(rc);
    GetWindowRect(hwndContinue, &rc);
    if (RECT_WIDTH(rc) > RECT_WIDTH(rcMainText))
	rcMainText.right = rcMainText.left + RECT_WIDTH(rc);
    nContinueRightSide = rc.right;

    if (pparaMaster != NULL)
	LocalFree((HANDLE) pparaMaster);
    pparaMaster = RetrieveTopic(idText, &rcMainText);

    psz = GetStringResource(IDS_BTN_REPEAT_DEMO);
    cbWidth = LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) +
	BTN_HORZ_PADDING;

    // Make room for the buttons

    rcMainText.bottom +=
	cbBtnHeight + BTN_TO_BOTTOM_FRAME + nStandardCharHeight;

    while (rcMainText.bottom + SHADOW_HEIGHT > nClientHeight - 5) {
DoesntFit:
	ShrinkTextRect(&rcMainText);
	LocalFree((HANDLE) pparaMaster);
	rcMainText.bottom = nClientHeight;
	pparaMaster = RetrieveTopic(idText, &rcMainText);
	rcMainText.bottom +=
	    cbBtnHeight + BTN_TO_BOTTOM_FRAME + nStandardCharHeight;
    }

    GetClientRect(hwndContinue, &rc);

    MoveWindow(hwndContinue, rcMainText.left,
	(rcMainText.bottom - cbBtnHeight - BTN_TO_BOTTOM_FRAME) + 2,
	rc.right, rc.bottom, FALSE);

    GetClientRect(hwndDemo, &rc);

    /*
     * If font size or internationalization makes the buttons too large,
     * then stack them vertically.
     */

    if (nContinueRightSide + rcMainText.left + 10 >
	    rcMainText.right - cbWidth) {
	fSideBySideDemoBtns = FALSE;

	GetClientRect(hwndContinue, &rc);
	rcMainText.bottom -= 5;
	MoveWindow(hwndContinue, rcMainText.left,
	    rcMainText.bottom - cbBtnHeight - nStandardCharHeight,
		rc.right, rc.bottom, FALSE);

	rcMainText.bottom += cbBtnHeight + BTN_TO_BOTTOM_FRAME;

	// Hack for international

	if (rcMainText.bottom + SHADOW_HEIGHT > nClientHeight - 5)
	    goto DoesntFit;

	MoveWindow(hwndDemo, rcMainText.left,
	    (rcMainText.bottom - cbBtnHeight - BTN_TO_BOTTOM_FRAME) + 2,
	    cbWidth, rc.bottom, FALSE);
    }
    else {
	fSideBySideDemoBtns = TRUE;
	MoveWindow(hwndDemo, rcMainText.left + nContinueRightSide + 20,
	    (rcMainText.bottom - cbBtnHeight - BTN_TO_BOTTOM_FRAME) + 2,
	    cbWidth, rc.bottom, FALSE);
    }

    InvalidateTextWindow();

    SetWindowText(hwndDemo, psz);

    ShowWindow(hwndDemo, SW_SHOW);
    ShowWindow(hwndContinue, SW_SHOW);

    fsPromptHidden |= (SHOW_DEMO | SHOW_CONTINUE);
    iShowMe++;
}


/***************************************************************************

    FUNCTION:	doBusyShowMe

    PURPOSE:	Initialize a demo for the busy box

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	05-Nov-1991 [ralphw]

***************************************************************************/

#include "wndmacro.h"

void _pascal doBusyShowMe(UINT idBusyDemo)
{
    RECT rc;
    int i;

    for (i = INDEX_BTN_BACK; i <= INDEX_BTN_FWD; i++)
	EnableWindow(ahwndNavButtons[i], FALSE);
    fShowSection = TRUE;
    fShowingToMe = TRUE;

    hcurCurrent = hcurFakeMou;
    SetCursor(hcurCurrent);

    switch (idBusyDemo) {
	case ID_SHOW_RADIO:
	    hwndControl = wndButton_GetCheck(
		ahwndDlg[INDEX_HWND_RADIO_STRAWBERRY]) ?
		    ahwndDlg[INDEX_HWND_RADIO_CHOCOLATE] :
		    ahwndDlg[INDEX_HWND_RADIO_STRAWBERRY],

	    GetWindowRect(hwndControl, &rc);
	    StartMousePlayback(rc.left + 6, rc.top + (RECT_HEIGHT(rc) / 2),
		ANIMATE_SINGLE_CLICK, FALSE);
	    iShowMe = SHOW_ME_FINISH;
	    break;

	case ID_SHOW_CHECK:
	    hwndControl = ahwndDlg[INDEX_HWND_SAUCE];
	    GetWindowRect(hwndControl, &rc);
	    StartMousePlayback(rc.left + 6, rc.top + (RECT_HEIGHT(rc) / 2),
		ANIMATE_SINGLE_CLICK, FALSE);
	    iShowMe = SHOW_ME_CHECK;
	    break;

	case ID_SHOW_SCOOPS:
	    hwndControl = ahwndDlg[INDEX_HWND_SCOOP_ARROW];
	    GetWindowRect(hwndControl, &rc);
	    StartMousePlayback(rc.left + 6, rc.top + (RECT_HEIGHT(rc) / 4),
		ANIMATE_SINGLE_CLICK, FALSE);
	    iShowMe = SHOW_ME_SPIN;
	    break;

	case ID_SHOW_COMBOBOX:
	    hwndControl = ahwndDlg[INDEX_HWND_COMBOBOX];
	    GetWindowRect(hwndControl, &rc);
	    StartMousePlayback(rc.right - 5, rc.top + (RECT_HEIGHT(rc) / 2),
		ANIMATE_SINGLE_CLICK, FALSE);
	    iShowMe = SHOW_ME_COMBO;
	    break;
    }
}


/***************************************************************************

    FUNCTION:	ConvertMaximizedWriteToBmp

    PURPOSE:	Maximize the Write window within the Client window, then
		convert it to a bitmap.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	25-Jan-1992 [ralphw]

***************************************************************************/

void _pascal ConvertMaximizedWriteToBmp(void)
{
    fNoRedrawBackground = TRUE;
    SendMessage(hwndWrite, WM_SYSCOMMAND, SC_MAXIMIZE, 0);
    fNoRedrawBackground = FALSE;
    MoveWindow(hwndWrite, offXDesktop, offYDesktop, nClientWidth,
	nClientHeight, TRUE);
    ConvertWindowToBmp(hwndWrite);
}


/***************************************************************************

    FUNCTION:	ChangeFinger

    PURPOSE:	Change the finger on the hand bitmap to indicate a depressed
		mouse button

    PARAMETERS:
	indexHand -- index to the hand bitmap

    RETURNS:	FALSE if a fatal error occured

    COMMENTS:
	The finger bitmap must be in bpdPreload before this function is
	called.

    MODIFICATION DATES:
	28-Jan-1992 [ralphw]

***************************************************************************/

static BOOL _pascal NEAR ChangeFinger(int indexHand)
{
    HBITMAP hbmpOldMemory, hbmpOldTmp;
    HDC     hdcMemTmp;

    if ((hdcMemTmp = CreateCompatibleDC(hdcMemory)) == NULL) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    // Select in the hand

    hbmpOldMemory = SelectObject(hdcMemory, bmpdata[indexHand].hbmp);

    // Select in the updated finger

    hbmpOldTmp = SelectObject(hdcMemTmp, bpdPreload.hbmp);
    BitBlt(hdcMemory, 0, 0, bpdPreload.rc.right,
	bpdPreload.rc.bottom, hdcMemTmp, 0, 0, (DWORD) SRCCOPY);
    SelectObject(hdcMemory, hbmpOldMemory);
    SelectObject(hdcMemTmp, hbmpOldTmp);

    REMOVEOBJECT(&bpdPreload.hbmp);

    DeleteDC(hdcMemTmp);
}
