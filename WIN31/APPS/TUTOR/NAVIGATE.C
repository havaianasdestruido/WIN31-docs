/****************************************************************************

    MODULE:	navigate.c

    COMMENTS:	Contains various functions for handling the navigation
		buttons (forward and back) and the menu button.

****************************************************************************/

/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOLOR
#define NOCOMM
#define NODEFERWINDOWPOS
#define NODRAWTEXT
#define NOGDICAPMASKS
#define NOHELP
#define NOICONS
#define NOKANJI
#define NOKEYSTATES
#define NOMEMMGR
#define NOMENUS
#define NOMETAFILE
#define NOMINMAX
#define NOOPENFILE
#define NOPROFILER
#define NORASTEROPS
#define NORESOURCE
#define NOSCROLL
#define NOSOUND
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOWH
#define NOWINMESSAGES
#define NOWINOFFSETS

/* End AddDef created defines */

#define STRICT

#include <windows.h>	// required for all Windows applications
#include "header.h"	// specific to this program
#include "menu.h"
#include "screen.h"
#include "help.h"
#include "defines.h"
#include "dialogs.h"

static void _pascal NEAR CreateCombinedWindows(void);
static void _pascal NEAR CreateWriteAndProgIcon(void);
static void _pascal NEAR EndBack(void);
static void _pascal NEAR ResetDemoText(UINT idText);

/***************************************************************************

    FUNCTION:	GoForward

    PURPOSE:	Move to the next screen

    COMMENTS:
	The default action is to just call NextScreen(). For screens where
	user interaction was expected, we need to take that action first.
	Usually, that action will automatically call NextScreen, so we need
	only return.

    MODIFICATION DATES:
	27-Aug-1991 [ralphw]

***************************************************************************/

void _pascal GoForward(void)
{
    RECT rc;

    StandardNavCleanup();

    RestoreDemoButton();
    if (ahwndMseEndButtons[0] != NULL)
	DestroyMouseEndButtons();

    switch (iScreen) {
	case SCREEN_CLICK_INTRO:

	    // Too much clean has to be done, so let MenuChange handle it all

	    MenuChange(CHG_MENU_CLICK_INTRO);
	    return;

	case SCREEN_OPEN_GROUP_SUMMARY:
	    ShowWindow(hwndAccGroup, SW_SHOWNORMAL);
	    InvalidateRect(hwndProgman, NULL, TRUE);
	    UpdateWindow(hwndProgman);
	    break;

	case SCREEN_MAX_BUTTON_SUMMARY:

	    // Tell write to maximize itself -- write will call NextScreen()

	    SendMessage(hwndWrite, WM_SYSCOMMAND, SC_MAXIMIZE, 0);
	    return;

	case SCREEN_MIN_PROGMAN:

	    // Tell write to minimize itself -- write will call NextScreen()

	    SendMessage(hwndWrite, WM_SYSCOMMAND, SC_MINIMIZE, 0);
	    return;

	case SCREEN_MIN_SUMMARY:

	    // Tell progman to minimize itself -- progman will call NextScreen()

	    SendMessage(hwndProgman, WM_SYSCOMMAND, SC_MINIMIZE, 0);
	    return;

	case SCREEN_WRITE_REST_SUMMARY:
	    ShowWindow(hwndWrite, SW_SHOWNORMAL);
	    break;

	case SCREEN_MOVING_AGAIN:
	case SCREEN_MOVING_SUMMARY:
	case SCREEN_SIZING_SUMMARY:
	case SCREEN_SIZING_AGAIN:
	    InflateRect(&rcMove, FRAME_BORDER_WIDTH, FRAME_BORDER_WIDTH);
	    MoveWindow(hwndWrite, rcMove.left, rcMove.top,
		RECT_WIDTH(rcMove), RECT_HEIGHT(rcMove), TRUE);
	    InflateRect(&rcMove, -FRAME_BORDER_WIDTH, -FRAME_BORDER_WIDTH);

	    /*
	     * Moving the window to the correct destination will automatically
	     * generate a WMP_NEXT_SCREEN message.
	     */

	    return;

	case SCREEN_DIALOG_SUMMARY:
	    NextScreen();
	    PopBitmaps();	// get rid of smaller Write bitmap
	    iScreen = SCREEN_BUSYBOX_INTRO;
	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndWrite);
	    ConvertWindowToBmp(hwndWrite);
	    iScreen = SCREEN_BUSYBOX_INTRO;
	    return;

	case SCREEN_DIALOG_INTRO1:
	    CallFileOpen();
	    break;

	case SCREEN_FOCUS_SUMMARY:

	    /*
	     * The mouse cursor must be over the Write window, or the change
	     * of focus will be ignored.
	     */

	    GetWindowRect(hwndWrite, &rc);
	    SetCursorPos(rc.left + 5, rc.top + 5);
	    SetFocus(hwndWrite);    // will automatically move to next screen
	    return;

	case SCREEN_CLOSE_SUMMARY:
	    SetFocus(hwndClient);
	    DestroyWindow(hwndWrite);
	    break;

	case SCREEN_TUTOR_END:
	    InvalidateRect(hwndClient, NULL, FALSE);
	    break;

	default:
	    break;
    }

#ifdef PRIVATE
    if (fCapturing)
	SendMessage(hwndMaster, WMP_NEXT_SCREEN, 0, 0);
    else
#endif
	PostNextScreenMessage();
}


/***************************************************************************

    FUNCTION:	GoBackward

    PURPOSE:	Go back to the previous screen

    RETURNS:

    COMMENTS:
	The iScreen points to the NEXT screen, not the current screen.
	In other words:

	    iScreen - 1 == current screen.
	    iScreen - 2 == previous screen.

    MODIFICATION DATES:
	13-Sep-1991 [ralphw]

***************************************************************************/

void _pascal GoBackward(void)
{
    StandardNavCleanup();

    switch (iScreen) {
	case SCREEN_WIN_SECTION_INTRO:
	case SCREEN_PROG_INTRO:
	    break;	// can't go back from Windows introduction

	case SCREEN_OPEN_GROUP:
	    EndBack();
	    break;

	case SCREEN_OPEN_GROUP_SUMMARY:
	    if (fShownToMe) {
		ResetDemoText(IDH_OPEN_GROUP);
		break;
	    }

	    MenuChange(CHG_MENU_GROUP_INTRO);
	    break;

	case SCREEN_APP_OPEN:
	    MenuChange(CHG_MENU_GROUP_INTRO);
	    NextScreen();
	    break;

	case SCREEN_APP_OPEN_SUMMARY:
	    if (fShownToMe) {
		ResetDemoText(IDH_APP_OPEN);
		break;
	    }

	    PopBitmaps();	// remove the progman bitmap
	    EndBack();
	    break;

	case SCREEN_MAX_INTRO:
	    PopBitmaps();	// remove the progman bitmap
	    EndBack();
	    break;

	case SCREEN_MAX_BUTTON_INTRO:
	    PopBitmaps();	// remove the progman bitmap
	    ShowWindow(hwndProgman, SW_SHOW);
	    UpdateWindow(hwndProgman);
	    EndBack();
	    break;

	case SCREEN_MAX_BUTTON:
	    EndBack();
	    break;

	case SCREEN_MAX_BUTTON_SUMMARY:
	    if (fShownToMe) {
		ResetDemoText(IDH_MAX_BUTTON);
		break;
	    }

	    ShowWindow(hwndWrite, SW_HIDE);
	    InvalidateRect(hwndClient, NULL, TRUE);
	    bmpdata[0].fNoDisplay = FALSE;
	    bmpdata[1].fNoDisplay = TRUE;
	    iScreen -= 2;
	    RemoveTextWindowFrame();
	    PostNextScreenMessage();
	    break;

	case SCREEN_RESTORE_INTRO:
	    PopBitmaps();	// delete write bitmap
	    ShowWindow(hwndWrite, SW_NORMAL);
	    UpdateWindow(hwndWrite);
	    EndBack();
	    break;

	case SCREEN_RESTORE:
	    PopBitmaps();	// remove write bitmap
	    ShowWindow(hwndWrite, SW_SHOW);
	    EndBack();
	    break;

	case SCREEN_RESTORE_SUMMARY:
	    if (fShownToMe) {
		ResetDemoText(IDH_RESTORE);
		break;
	    }

	    EndBack();
	    break;

	case SCREEN_MIN_INTRO1:
	    bmpdata[0].fNoDisplay = TRUE;	// hide combined bitmaps
	    bmpdata[1].fNoDisplay = TRUE;	// hide progman

	    // Tell Write to maximize within client boundary

	    iScreen = SCREEN_MAX_BUTTON_SUMMARY;
	    SendMessage(hwndWrite, WM_SYSCOMMAND, SC_MAXIMIZE, 0);
	    ShowWindow(hwndWrite, SW_SHOW);
	    PushBitmaps();	// Save all bitmaps
	    ConvertWindowToBmp(hwndWrite);

	    InvalidateRect(hwndClient, NULL, FALSE);
	    RemoveTextWindowFrame();
	    iScreen = SCREEN_RESTORE;

	    // We don't post a NextScreen message because Write already did it

	    break;

	case SCREEN_MIN_INTRO2:
	    EndBack();
	    break;

	case SCREEN_MINIMIZE:
	    EndBack();
	    break;

	case SCREEN_MIN_PROGMAN:
	    if (fShownToMe) {
		ResetDemoText(IDH_MINIMIZE);
		break;
	    }

	    bmpdata[0].fNoDisplay = TRUE;      // hide progman bitmap
	    PushBitmaps();
	    ShowWindow(hwndProgman, SW_SHOW);
	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndProgman);
	    SetFocus(hwndWrite);
	    CreateWriteProgmanBmp();
	    InvalidateRect(hwndClient, NULL, TRUE);

	    EndBack();
	    break;

	case SCREEN_MIN_SUMMARY:
	    ShowWindow(hwndProgman, SW_SHOW);
	    UpdateWindow(hwndProgman);
	    ConvertWindowToBmp(hwndProgman);
	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndWrite);
	    fDrawWriteIcon = FALSE;
	    InvalidateRect(hwndClient, &rcWriteIcon, TRUE);
	    PushBitmaps();

	    EndBack();
	    break;

	case SCREEN_WRITE_RESTORE:
	    ShowWindow(hwndProgman, SW_SHOW);
	    UpdateWindow(hwndProgman);
	    fDrawProgmanIcon = FALSE;
	    InvalidateRect(hwndClient, &rcProgmanIcon, TRUE);

	    EndBack();
	    break;

	case SCREEN_WRITE_REST_SUMMARY:
	    if (fShownToMe) {
		ResetDemoText(IDH_RESTORE_MINIMIZED);
		break;
	    }

	    EndBack();
	    break;

	case SCREEN_MOVING_INTRO:
	    PopBitmaps();	// remove the write bitmap
	    fDrawIcons = TRUE;
	    fDrawWriteIcon = TRUE;
	    fDrawProgmanIcon = TRUE;
	    InvalidateRect(hwndClient, &rcWriteIcon, TRUE);

	    EndBack();
	    break;

	case SCREEN_MOVING:
	    PopBitmaps();    // Remove Write bitmap

	    EndBack();
	    break;

	case SCREEN_MOVING_AGAIN:
	    if (fShownToMe) {
		ResetDemoText(IDH_MOVE);
		break;
	    }

	    SetRectEmpty(&rcMove);
	    ShowWindow(hwndWrite, SW_NORMAL);
	    fDrawWriteIcon = FALSE;
	    InvalidateRect(hwndClient, &rcWriteIcon, TRUE);
	    ConvertWindowToBmp(hwndWrite);

	    InvalidateRect(hwndClient, NULL, TRUE);
	    EndBack();
	    break;

	case SCREEN_MOVING_SUMMARY:
	    InflateRect(&rcMove, FRAME_BORDER_WIDTH, FRAME_BORDER_WIDTH);
	    MoveWindow(hwndWrite, rcMove.left, rcMove.top,
		RECT_WIDTH(rcMove), RECT_HEIGHT(rcMove), TRUE);
	    InflateRect(&rcMove, -FRAME_BORDER_WIDTH, -FRAME_BORDER_WIDTH);
	    InvalidateRect(hwndClient, NULL, TRUE);
	    RemoveTextWindowFrame();
	    iScreen -= 2;

	    /*
	     * Moving the window to the correct destination will automatically
	     * generate a WMP_NEXT_SCREEN message.
	     */

	    break;

	case SCREEN_SIZING_INTRO:
	    PopBitmaps();	// Remove Write bitmap
	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndWrite);

	    GetWindowRect(hwndWrite, &rcMove);
	    CopyRect(&rcOrgWrite, &rcMove);
	    ScreenRectToClientRect(hwndMaster, &rcMove);
	    OffsetRect(&rcMove, HORZ_WINDOW_MOVEMENT, VERT_WINDOW_MOVEMENT);
	    MoveWindow(hwndWrite, rcMove.left, rcMove.top,
		RECT_WIDTH(rcMove), RECT_HEIGHT(rcMove), TRUE);

	    /*
	     * DrawWindowFrame will expand the rectangle by
	     * FRAME_BORDER_WIDTH before drawing the border. We shrink it
	     * first, so that the expansion will be the exact dimensions as
	     * the Write window.
	     */

	    InflateRect(&rcMove, -FRAME_BORDER_WIDTH, -FRAME_BORDER_WIDTH);
	    InvalidateRect(hwndClient, NULL, TRUE);

	    EndBack();
	    break;

	case SCREEN_SIZING:
	    PopBitmaps();
	    ShowWindow(hwndWrite, SW_SHOW);
	    EndBack();
	    break;

	case SCREEN_SIZING_AGAIN:
	    if (idTimers & ID_TIMER_HIGHLIGHT)
		StopATimer(ID_TIMER_HIGHLIGHT);
	    if (fShownToMe) {
		ResetDemoText(IDH_SIZING);
		SetDefaultWritePosition();
		InvalidateRect(hwndClient, NULL, TRUE);
		break;
	    }

	    SetDefaultWritePosition();
	    ConvertWindowToBmp(hwndWrite);
	    InflateRect(&rcMove, +FRAME_BORDER_WIDTH, +FRAME_BORDER_WIDTH);
	    InvalidateRect(hwndClient, NULL, TRUE);
	    SetRectEmpty(&rcMove);

	    EndBack();
	    break;

	case SCREEN_SIZING_SUMMARY:
	    if (idTimers & ID_TIMER_HIGHLIGHT)
		StopATimer(ID_TIMER_HIGHLIGHT);
	    iScreen = SCREEN_SIZING;
	    SetDefaultWritePosition();
	    InvalidateRect(hwndClient, NULL, TRUE);
	    NextScreen();
	    break;

	case SCREEN_MENU_INTRO1:
	    PopBitmaps();
	    DestroyWindow(hwndWrite);
	    hwndWrite = NULL;
	    CreateWriteWindow();

	    /*
	     * Normally, we call EndBack(), but for this lesson, it's so
	     * convoluted to try to get the focus rect and the Write window
	     * to the correct positions, that it's easier to start from
	     * the beginning of the sizing lesson and go forward.
	     */

	    iScreen = SCREEN_SIZING;
	    NextScreen();
	    GoForward();
	    break;

	case SCREEN_MENU_INTRO2:
	    PopBitmaps();
	    DestroyWindow(hwndWrite);
	    hwndWrite = NULL;
	    CreateWriteWindow();

	    EndBack();
	    break;

	case SCREEN_MENU_INTRO3:
	    EndBack();
	    break;

	case SCREEN_MENU_INTRO4:
	    EndBack();
	    break;

	case SCREEN_OPEN_MENU:
	    EndBack();
	    break;

	case SCREEN_DIALOG_INTRO1:
	    if (fShownToMe) {
		ResetDemoText(IDH_OPEN_MENU);
		break;
	    }

	    fBackingUp = TRUE;
	    EndBack();
	    break;

	case SCREEN_DIALOG_INTRO2:
	    PopBitmaps();
	    EndBack();
	    break;

	case SCREEN_DIALOG_INTRO3:
	    PopBitmaps();
	    PopBitmaps();
	    ShowWindow(hwndDlgOpen, SW_SHOW);
	    ShowWindow(hwndWrite, SW_SHOW);
	    SetFocus(hwndDlgOpen);
	    EndBack();
	    break;

	case SCREEN_DIALOG_INTRO4:
	case SCREEN_DIALOG:
	    EndBack();
	    break;

	case SCREEN_DIALOG_SUMMARY:
	    if (fShownToMe) {
		ResetDemoText(IDH_DIALOG_TRYIT);
		break;
	    }

	    // Remove any text in the edit box

	    SetWindowText(GetDlgItem(hwndDlgOpen, ID_FILE_NAME),
		txtZeroLength);
	    SetFocus(hwndWrite);
	    SetDefaultWritePosition();
	    ConvertWindowToBmp(hwndWrite);
	    SetFocus(hwndDlgOpen);
	    PushBitmaps();
	    UpdateWindow(hwndDlgOpen);
	    ConvertWindowToBmp(hwndDlgOpen);
	    EndBack();
	    break;

	case SCREEN_BUSYBOX_INTRO:
	    InvalidateRect(hwndClient, NULL, TRUE);

	    /*
	     * We have to get rid of the text in the Write window in case
	     * the user keeps backing up. We do that by changing the screen
	     * index so that WriteWndProc won't draw the text.
	     */

	    iScreen = SCREEN_WIN_SECTION_INTRO;
	    SetDefaultWritePosition();
	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndWrite);
	    ConvertWindowToBmp(hwndWrite);
	    iScreen = SCREEN_BUSYBOX_INTRO;

	    PushBitmaps();
	    CallFileOpen();
	    EndBack();
	    break;

	case SCREEN_FOCUS_EXPLAIN:
	    DestroyBusyBox();
	    InvalidateRect(hwndClient, NULL, TRUE);

	    /*
	     * Write will only draw the text if the screen is set to
	     * SCREEN_BUSYBOX_INTRO.
	     */

	    CreateWriteWindow();

	    // Force the window to resize itself to fit the text

	    iScreen = SCREEN_BUSYBOX_INTRO;
	    InvalidateRect(hwndWrite, NULL, TRUE);
	    UpdateWindow(hwndWrite);
	    iScreen = SCREEN_FOCUS_EXPLAIN;
	    EndBack();
	    break;

	case SCREEN_FOCUS_INTRO:
	    if (fShownToMe) {
		ResetDemoText(IDH_FOCUS_EXPLAIN);
		break;
	    }

	    PopBitmaps();
	    EndBack();
	    break;

	case SCREEN_FOCUS_DOIT:
	    PopBitmaps();
	    PopBitmaps();
	    EndBack();
	    break;

	case SCREEN_FOCUS_SUMMARY:
	    if (fShownToMe) {
		ResetDemoText(IDH_FOCUS_DOIT);
		break;
	    }

	    SetFocus(hwndWrite);
	    ShowWindow(hwndProgman, SW_SHOW);
	    SetFocus(hwndClient);
	    UpdateWindow(hwndWrite);
	    ConvertWindowToBmp(hwndWrite);
	    EndBack();
	    break;

	case SCREEN_CLOSE_INTRO:
	    EndBack();
	    break;

	case SCREEN_CLOSE_DOIT:
	    PopBitmaps();
	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndWrite);
	    ShowWindow(hwndProgman, SW_SHOW);
	    UpdateWindow(hwndProgman);
	    SetFocus(hwndWrite);
	    EndBack();
	    break;

	case SCREEN_CLOSE_SUMMARY:
	    if (fShownToMe) {
		ResetDemoText(IDH_CLOSE_DOIT);
		break;
	    }

	    PopBitmaps();
	    CreateWriteProgmanBmp();
	    EndBack();
	    break;

	case SCREEN_TUTOR_END:
	    RemoveAllBitmaps();
	    CreateWriteWindow();
	    EndBack();
	    break;

	case SCREEN_TUTOR_END + 1:
	    InvalidateRect(hwndClient, NULL, TRUE);
	    iScreen = SCREEN_CLOSE_SUMMARY;  // So repaint will include dither
	    DestroyWindow(hwndExit);
	    hwndExit = NULL;
	    DestroyWindow(hwndInstructions);
	    hwndInstructions = NULL;
	    PopBitmaps();
	    CreateProgmanWindow(SW_SHOW);
	    ConvertWindowToBmp(hwndProgman);
	    EnableWindow(ahwndNavButtons[INDEX_BTN_FWD], TRUE);
	    iScreen = SCREEN_TUTOR_END + 1;
	    EndBack();
	    break;
    }
}


/***************************************************************************

    FUNCTION:	EndBack

    PURPOSE:	Standard ending for goBackward() function

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	04-Nov-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR EndBack(void)
{
    iScreen -= 2;
    RemoveTextWindowFrame();
    PostNextScreenMessage();
}

/***************************************************************************

    FUNCTION:	MenuChange

    PURPOSE:	Change screen/lesson to the specified screen/lesson

    COMMENTS:
	We can come here at any point in the tutorial. We play it safe by
	destroying any objects that might have been created at this point,
	hiding any active windows, etc. In many cases, this won't be
	necessary, but this general purpose cleanup will prevent us from
	having to write a large amount of conditional code.

    MODIFICATION DATES:
	13-Sep-1991 [ralphw]

***************************************************************************/

void _pascal MenuChange(UINT iChange)
{
    int i;

#ifdef PRIVATE
    int index;

    if (iScreen == SCREEN_POINTER_INTRO3) {

	// Kill the timer and remove the bitmap

	fKillAnimatePointer = TRUE;
	TimedAnimateBitmap();
    }
#endif

    RemoveObject(&hfontTmsRmn22);

    if (iChange == CHG_MENU_NOCHANGE) {
	if (iScreen == SCREEN_FOCUS_SUMMARY)
	    SetFocus(hwndProgman);
	return;
    }
    else if (iChange == CHG_MENU_INSTRUCTIONS) {
	UpdateWindow(hwndClient);	// finish removing dialog box
	DoDialogBox(IDDLG_INSTRUCTIONS, hwndClient, InstructionDlgProc);
	return;
    }

    StandardNavCleanup();
    RestoreDemoButton();
    fShowSection = fShowingToMe = fShownToMe = FALSE;
    iLesson = LESSON_NOCHANGE;

    if (ahwndMseEndButtons[0] != NULL)
	DestroyMouseEndButtons();
    else if (iChange == CHG_MENU_EXIT_TUTORIAL) {
	PostMessage(hwndClient, WM_CHAR, VK_ESCAPE, 0);
	SetFocus(hwndClient);
	return;
    }

    SetRectEmpty(&rcMove);

    fDrawIcons = fDrawProgmanIcon = fDrawWriteIcon = FALSE;

    if (iScreen >= FIRST_WIN_SCREEN && iChange < CHG_MENU_WINDOW_INTRO) {
	EnableWindow(ahwndNavButtons[INDEX_BTN_BACK],
	    (iChange != CHG_MENU_WINDOW_INTRO));
	if (iScreen >= SCREEN_TUTOR_END)
	    EnableWindow(ahwndNavButtons[INDEX_BTN_FWD], TRUE);
	SetRect(&rcProgman, PROGMAN_LEFT + offXDesktop, PROGMAN_TOP + offYDesktop,
	    PROGMAN_RIGHT + offXDesktop, PROGMAN_BOTTOM + offYDesktop);
    }
    else if (iScreen < FIRST_WIN_SCREEN && iChange >= CHG_MENU_WINDOW_INTRO) {
	for (i = INDEX_BTN_BACK; i <= INDEX_BTN_FWD; i++)
	    ShowWindow(ahwndNavButtons[i], SW_HIDE);
    }
    else if (iScreen == SCREEN_WIN_SECTION_INTRO + 1)
	EnableWindow(ahwndNavButtons[INDEX_BTN_BACK], TRUE);

    // Get rid of all bitmaps and any text

    RemoveArtAndText();

    // Destroy or hide any windows

    if (hwndInstructions != NULL) {
	DestroyWindow(hwndInstructions);
	hwndInstructions = NULL;
    }
    if (hwndExit != NULL) {
	DestroyWindow(hwndExit);
	hwndExit = NULL;
    }
    if (hwndProgman != NULL)
	ShowWindow(hwndProgman, SW_HIDE);

    if (ahwndDrag[0] != NULL)
	DestroyDragWindows();

    /*
     * The Write window could be in so many different states that it is
     * easier to destroy and recreate it.
     */

    if (hwndWrite != NULL) {
	DestroyWindow(hwndWrite);
	hwndWrite = NULL;
    }

    if (hwndDlgOpen != NULL) {
	DestroyWindow(hwndDlgOpen);
	hwndDlgOpen = NULL;
    }

#ifdef DBL_CLICK

    // End any special processing

    DestroyDblClick();

#endif

#ifdef PRIVATE
    EndDotProcessing();
#endif

    if (iChange >= CHG_MENU_WINDOW_SECTION) {
	if (!InitWindowsSection())
	    return;
	if (!CreatePromptButtons())
	    return;

	if (hwndProgman == NULL && iChange >= CHG_MENU_GROUP_INTRO) {
	    CreateProgmanWindow(SW_HIDE);
	}
    }
    else {

	// Navigation buttons are hidden during the mouse portion

	for (i = INDEX_BTN_BACK; i <= INDEX_BTN_FWD; i++)
	    ShowWindow(ahwndNavButtons[i], SW_HIDE);
	fWindowSection = FALSE;
    }

    if (iChange < CHG_MENU_POINTER_INTRO || iChange == CHG_RESTART) {
	fShowCursor = FALSE;
	SetCursor(NULL);  // remove the mouse cursor
	SetCapture(hwndClient);
    }
    else {
	fShowCursor = TRUE;
	SetCursor(hcurArrow);
	ReleaseCapture();
    }

    RemoveObject(&bpdPreload.hbmp);
    idPreloadBitmap = 0;

    iLesson = LESSON_NOCHANGE;
    InvalidateRect(hwndClient, NULL, TRUE);
    if (iChange >= CHG_MENU_WINDOW_INTRO)
	UpdateWindow(hwndClient);

    switch (iChange) {

/************************* Mouse portion ******************************/

	case CHG_RESTART:
	    RemoveAllBitmaps();
	    RemoveTextWindowFrame();
	    iScreen = SCREEN_TUTOR_INTRO;

	    /*
	     * We need to erase the background and update it before we
	     * restart the tutorial, because the first part of the tutorial
	     * contains text drawn to the window that won't get repainted.
	     * It's followed with a brief timer which when it elapses,
	     * erases the text (which is why it isn't handled by the
	     * WM_PAINT handler.
	     */

	    InvalidateRect(hwndClient, NULL, TRUE);
	    UpdateWindow(hwndClient);

	    PostNextScreenMessage();
	    break;

	case CHG_MENU_MOUSE_INTRO:
	    iScreen = SCREEN_MOUSE_INTRO1;
	    PostNextScreenMessage();
	    break;

#ifdef PRIVATE

	case CHG_MENU_POINTER_INTRO:
	    RemoveAllBitmaps();
	    iScreen = SCREEN_CONNECT_DOTS;
	    PostNextScreenMessage();
	    break;

	case CHG_MENU_CLICK_INTRO:
	    iLesson = LESSON_SINGLE_CLICK;
	    CreateDragWindows();

	    for (index = 0; index < NUM_DRAG_WINDOWS; index++) {
		dragdata[index].fInPlace = FALSE;
		dragdata[index].fMoving = FALSE;
		MoveWindow(ahwndDrag[index],
		    dragdata[index].rclDest.left,
		    dragdata[index].rclDest.top,
		    dragdata[index].widthWindow,
		    dragdata[index].heightWindow, TRUE);
	    }
	    iScreen = SCREEN_CLICK_INTRO;
	    PostNextScreenMessage();
	    break;

	case CHG_MENU_DBL_INTRO:
	    UpdateWindow(hwndClient);
	    iLesson = LESSON_SINGLE_CLICK;
	    CreateDragWindows();

	    iScreen = SCREEN_DBL_INTRO;
	    iLesson = LESSON_SINGLE_CLICK;
	    PostNextScreenMessage();
	    break;

	case CHG_MENU_DRAG_CHILD:
	    iLesson = LESSON_SINGLE_CLICK;
	    CreateDragWindows();
	    for (index = 0; index < NUM_DRAG_WINDOWS; index++) {
		MoveWindow(ahwndDrag[index],
		    dragdata[index].rclStart.left,
		    dragdata[index].rclStart.top,
		    dragdata[index].widthWindow,
		    dragdata[index].heightWindow, TRUE);
	    }

	    iScreen = SCREEN_DRAG_INTRO;
	    InvalidateRect(hwndClient, NULL, TRUE);
	    UpdateWindow(hwndClient);
	    PostNextScreenMessage();
	    break;

#ifdef DBL_DEMO

	case CHG_MENU_DBL_PRACTICE:
	    InitDblClickLesson();
	    break;
#endif

	case CHG_MOUSE_END:
	    fShowDragWindows = FALSE;
	    iScreen = SCREEN_MOUSE_END;
	    PostNextScreenMessage();
	    break;

/************************* Windows portion ******************************/

	case CHG_MENU_WINDOW_INTRO:
	    iScreen = SCREEN_WIN_SECTION_INTRO;
	    if (fCapturing)
		SendMessage(hwndMaster, WMP_NEXT_SCREEN, 0, 0);
	    else
		PostNextScreenMessage();
	    break;

#endif

	case CHG_MENU_GROUP_INTRO:

	    // iScreen must be set BEFORE calling CreateProgmanWindow

	    iScreen = SCREEN_PROG_INTRO;
	    PostNextScreenMessage();
	    break;

#ifdef PRIVATE

	case CHG_MENU_APP_OPEN_INTRO:
	    CreateProgmanWindow(SW_SHOW);
	    iScreen = 0;
	    ShowWindow(hwndAccGroup, SW_SHOWNORMAL);
	    UpdateWindow(hwndAccGroup);
	    ConvertWindowToBmp(hwndProgman);
	    iScreen = SCREEN_APP_OPEN;
	    PostNextScreenMessage();
	    break;

#endif

	case CHG_MENU_MAX_INTRO:
	    CreateCombinedWindows();
	    bmpdata[1].fNoDisplay = TRUE;     // Don't display progman window

	    iScreen = SCREEN_MAX_INTRO;
	    PostNextScreenMessage();
	    break;

#ifdef PRIVATE

	case CHG_MENU_RESTORE_MAX_INTRO:
	    CreateCombinedWindows();
	    bmpdata[0].fNoDisplay = TRUE;   // Don't display combined windows
	    bmpdata[1].fNoDisplay = TRUE;   // Don't display progman window

	    iScreen = SCREEN_MAX_BUTTON_SUMMARY;
	    GoForward();

	    // iScreen is now SCREEN_RESTORE_INTRO

	    break;

	case CHG_MENU_MIN_INTRO:
	    CreateCombinedWindows();
	    bmpdata[1].fNoDisplay = TRUE;     // Don't display progman window

	    iScreen = SCREEN_MIN_INTRO1;
	    PostNextScreenMessage();
	    break;

	case CHG_MENU_RESTORE_MIN_INTRO:
	    iScreen = 0;
	    CreateWriteWindow();
	    ShowWindow(hwndWrite, SW_HIDE);
	    fDrawIcons = fDrawProgmanIcon = fDrawWriteIcon = TRUE;

	    iScreen = SCREEN_WRITE_RESTORE;
	    PostNextScreenMessage();
	    break;

#endif

	case CHG_MENU_MOVING_INTRO:
	    CreateWriteAndProgIcon();

	    iScreen = SCREEN_MOVING_INTRO;
	    PostNextScreenMessage();
	    break;

#ifdef PRIVATE

	case CHG_MENU_SIZING_INTRO:
	    CreateWriteAndProgIcon();

	    iScreen = SCREEN_SIZING_INTRO;
	    PostNextScreenMessage();
	    break;

#endif

	case CHG_MENU_MENU_INTRO:
	    CreateWriteAndProgIcon();

	    iScreen = SCREEN_MENU_INTRO1;
	    PostNextScreenMessage();
	    break;

	case CHG_MENU_DIALOG_INTRO:
	    CreateWriteAndProgIcon();

	    iScreen = SCREEN_MENU_INTRO4;
	    PostNextScreenMessage();
	    break;

	case CHG_MENU_DLG_CONTROLS_INTRO:
	    iScreen = SCREEN_BUSYBOX_INTRO;
	    PostNextScreenMessage();
	    break;

	case CHG_MENU_FOCUS_INTRO:
	    CreateWriteWindow();
	    iScreen = SCREEN_FOCUS_EXPLAIN;
	    PostNextScreenMessage();
	    break;

	case CHG_MENU_CLOSING_INTRO:
	    CreateWriteWindow();
	    ShowWindow(hwndProgman, SW_NORMAL);
	    SetFocus(hwndWrite);
	    CreateWriteProgmanBmp();

	    iScreen = SCREEN_CLOSE_INTRO;
	    PostNextScreenMessage();
	    break;

#ifdef PRIVATE

	case CHG_MENU_TUTORIAL_ENDING:
	    iScreen = SCREEN_TUTOR_END;
	    PostNextScreenMessage();
	    break;

#endif
    }
}


/***************************************************************************

    FUNCTION:	CreateCombinedWindows

    PURPOSE:	Create Progman, Accessories, and Write windows

    RETURNS:
		bmpdata[0] == combined progman/write
		bmpdata[1] == progman

    COMMENTS:

    MODIFICATION DATES:
	13-Sep-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR CreateCombinedWindows(void)
{
    iScreen = 0;

    UpdateWindow(hwndClient);

    CreateProgmanWindow(SW_SHOW);
    ShowWindow(hwndAccGroup, SW_SHOWNORMAL);
    ConvertWindowToBmp(hwndProgman);
    CreateWriteWindow();
    PushBitmaps();		// Save progman-only bitmap
    CreateWriteProgmanBmp();
}


/***************************************************************************

    FUNCTION:	CreateWriteAndProgIcon

    PURPOSE:	Create progman icon and write window

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	14-Sep-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR CreateWriteAndProgIcon(void)
{
    iScreen = FIRST_WIN_SCREEN;
    fDrawProgmanIcon = TRUE;
    fDrawIcons = TRUE;
    rcProgman.right = PROGMAN_RIGHT + offXDesktop;
    rcProgman.left  = PROGMAN_LEFT + offXDesktop;
    CreateWriteWindow();
    ConvertWindowToBmp(hwndWrite);
}


/***************************************************************************

    FUNCTION:	ResetDemoText

    PURPOSE:	Called by GoBackward when a Demo has been shown -- this
		displays the text that is shown before the demo (includes
		the demo button).

    PARAMETERS:
	idText	Id of the paragraph to display

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	04-Jan-1992 [ralphw]

***************************************************************************/

static void _pascal NEAR ResetDemoText(UINT idText)
{
    RestoreDemoButton();
    iScreen--;	    // because CreateDemo will incremented
    CreateDemoTextBox(idText);
}


/***************************************************************************

    FUNCTION:	StandardNavCleanup

    PURPOSE:	Standard cleanup for moving forward, backwards, or jumping

    PARAMETERS: None

    RETURNS:	None

    COMMENTS:

    MODIFICATION DATES:
	06-Jan-1992 [ralphw]

***************************************************************************/

void _pascal StandardNavCleanup(void)
{
    int i;
    PSTR psz;

    // Kill any active timers

    for (i = 1; i < 15; i++) {
	if (idTimers & (1 << i) && (1 << i) != ID_TIMER_TEST_NAV)
	    StopATimer(1 << i);
    }

    UseInactiveColor(FALSE);
    RemoveErrorMsg();
    SetFocus(hwndClient);
    if (fDrawCue)
	RemoveCueMsg();
    if (fDrawArrowPointer)
	DestroyArrowPointer();
    uQueryType = QUERY_NONE;
    fsBusyHint = 0;

    idPreloadBitmap = 0;
    REMOVEOBJECT(&bpdPreload.hbmp);

    if (fBusyBox) {
	DestroyBusyBox();
	psz = GetStringResource(IDS_BTN_CONTINUE);
	HidePromptButtons();
	SetWindowText(hwndContinue, psz);
	MoveWindow(hwndContinue, 0, 0,
	    LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) +
		BTN_HORZ_PADDING,
	    cbBtnHeight, FALSE);
    }
}
