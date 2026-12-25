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
#define NORASTEROPS
#define NORESOURCE
#define NOSCROLL
#define NOSOUND
#define NOSYSCOMMANDS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH
#define NOWINMESSAGES
#define NOWINOFFSETS

/* End AddDef created defines */

#define OEMRESOURCE	// Include OBM_ constants

#define STRICT

#include <windows.h>
#include "header.h"
#include "help.h"
#include "text.h"
#include "screen.h"
#include "defines.h"
#include "dialogs.h"

#define ICON_WIDTH	32
#define ICON_HEIGHT	32

#define POINTER_MOVE_DELAY	200

#define LS0_TEXT_TOP	10     // left and right determined by desktop window

#define WIDTH_EXIT_BUTTON	50
#define HEIGHT_EXIT_BUTTON	30

static void _pascal NEAR GetTextInStdLeftPosition(UINT idText);
static void _pascal NEAR OffsetAndInvalidateBitamp(UINT position, int offLeft, int offRight);
static void _pascal NEAR CreateContinueScreen(UINT idText, int iNextScreen);

/***************************************************************************

    FUNCTION:	NextScreen

    PURPOSE:	Change to the next screen

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	30-Jun-1991 [ralphw]

***************************************************************************/

void _pascal NextScreen(void)
{
    RECT rc;
    int index;
    static BOOL fSlept = FALSE;
    static iWindow;
    PSTR psz;
    HFONT hfontOld, hfont;

    if (iScreen >= FIRST_WIN_SCREEN && !fWindowSection) {
	if (!InitWindowsSection())
	    return;
	if (!CreatePromptButtons())
	    return;
    }

    // Remove any cue that might be displayed

    if (fDrawCue)
	RemoveCueMsg();
    if (fDrawArrowPointer)
	DestroyArrowPointer();

    if (!fShowCursor && iScreen >= FIRST_WIN_SCREEN) {
	fShowCursor = TRUE;
	SetCursor(hcurArrow);
	ReleaseCapture();
    }
    fExpectDoubleClick = FALSE;

    switch (iScreen) {
	case SCREEN_TUTOR_INTRO:
	    if (!fSlept) {
		fSlept = TRUE;

		// Get rid of the mouse

		fShowCursor = FALSE;
		SetCursor(NULL);
		SetCursorPos(nClientWidth, nClientHeight);

		GetBmpFromTopic(IDH_BMP_FILE_MAN, &bmpdata[0]);

		SetRect(&rcMainText, 30, 50,
		    TEXT_MOUSE_RIGHT + 30, nScreenHeight);
		psz = GetStringResource(IDH_TUTORIAL_WELCOME);
		hfont = CreateLogFont(hdcClient, txtTmsRmn, 20, FALSE, FALSE);
		hfontOld = SelectObject(hdcClient, hfont);
		DrawText(hdcClient, psz, -1, &rcMainText,
		    DT_LEFT | DT_WORDBREAK);
		SelectObject(hdcClient, hfontOld);
		REMOVEOBJECT(&hfont);

		OffsetAndInvalidateBitamp(0, PROGMAN_LEFT, PROGMAN_TOP);

		UpdateWindow(hwndClient);

		if (bpdDoit.hbmp == NULL)
		    FinishInitializing();

#ifdef DEBUG
		StartSleeping(50);
#else
		StartSleeping(2000);
#endif
		break;
	    }

	    StopSleeping();
	    FadeOutText();

	    SetRect(&rcMainText, 30, 50,
		TEXT_MOUSE_RIGHT + 30, nScreenHeight);
	    pparaMaster = RetrieveTopic(IDH_TUTORIAL_BEGIN, &rcMainText);
	    InvalidateRect(hwndClient, &rcMainText, TRUE);

	    uQueryType = QUERY_SECTION;
	    idPreloadBitmap = IDH_BMP_MOUSE_WITHOUT_HAND;
	    SetShowVersion("IDH_TUTORIAL_BEGIN -- SCREEN_TUTOR_INTRO");

	    // Note that we do NOT increment iScreen

	    break;

	case SCREEN_MOUSE_INTRO1:
	    fSlept = FALSE;
	    RemoveArtAndText();
	    GetTextInStdLeftPosition(IDH_MOUSE_INTRO1);

	    GetPreloadedBitmap(IDH_BMP_MOUSE_WITHOUT_HAND);

	    /*
	     * Position the bitmap so that it lines up with the mouse
	     * within the Progman bitmap (height of the caption plus two
	     * dividing lines).
	     */

	    OffsetRect(&bmpdata[0].rc, PROGMAN_LEFT + 46, PROGMAN_TOP + 128);

	    idPreloadBitmap = IDH_BMP_SOLID_PAD;
	    SetShowVersion("Mouse Intro 1: SCREEN_MOUSE_INTRO3");
	    fDrawMousePad = TRUE;	// draw the mouse pad
	    InvalidateMousePad();  // also repaints bitmap inside of mouse pad
	    FadeOutScreen();
	    iScreen++;
	    break;

	case SCREEN_MOUSE_INTRO3:
	    CopyRect(&rc, &bmpdata[0].rc);
	    RemoveArtAndText();
	    GetTextInStdLeftPosition(IDH_MOUSE_INTRO3);

	    GetPreloadedBitmap(IDH_BMP_SOLID_PAD);

	    // Position the bitmap in the same location

	    OffsetRect(&bmpdata[0].rc, rc.left, rc.top - 10);

	    // Gets new color for mouse pad, and repaints bitmap

	    InvalidateMousePad();

	    uQueryType = QUERY_WHICH_HAND;
	    idPreloadBitmap = IDH_BMP_MONITOR;
	    SetShowVersion("Mouse Intro 3: SCREEN_POINTER_INTRO1");

	    iScreen++;
	    break;

	case SCREEN_POINTER_INTRO1:

	    // bmpdata[0] = mouse and hand

	    RemoveTextWindowFrame();
	    GetTextInStdLeftPosition(IDH_POINTER_INTRO1);

	    PushBitmaps();
	    GetPreloadedBitmap(IDH_BMP_MONITOR);

	    // Invalidate monitor bitmap

	    InvalidateRect(hwndClient, &bmpdata[0].rc, FALSE);

	    // Set initial position for the mouse pointer

	    SetRectUsingWidths(&rcArrow, 97, 20, 32, 32);

	    SetShowVersion("Mouse Pointer 1: SCREEN_POINTER_INTRO2");

	    iScreen++;
	    break;

	case SCREEN_POINTER_INTRO2:

	    // bmpdata[0] = monitor
	    // bmpdata[1] = mouse and hand

	    RemoveTextWindowFrame();
	    GetTextInStdLeftPosition(IDH_POINTER_INTRO2);

	    // Start a timer to animate the bitmap

	    fKillAnimatePointer = FALSE;
	    StartATimer(ID_TIMER_ANIMATE, POINTER_MOVE_DELAY);

	    SetShowVersion("Mouse Pointer 2: SCREEN_POINTER_INTRO3");

	    iScreen++;
	    break;

	case SCREEN_POINTER_INTRO3:

	    // Tell the timer function to kill itself

	    fKillAnimatePointer = TRUE;
	    TimedAnimateBitmap();

	    fShowCursor = TRUE;
	    SetCursorPos(offXDesktop + LEFT_MOUSE_PAD + 100,
		offYDesktop + TOP_MOUSE_PAD + 75);
	    SetCursor(hcurArrow);

	    RemoveTextWindowFrame();

	    InvalidateRect(hwndClient, NULL, TRUE);
	    GetTextInStdLeftPosition(IDH_POINTER_INTRO3);

	    SetShowVersion("Mouse Pointer 3: SCREEN_CONNECT_DOTS");

	    iScreen++;
	    break;

	case SCREEN_CONNECT_DOTS:
	    fDrawMousePad = FALSE;	 // don't draw the mouse pad
	    RemoveTextWindowFrame();
	    if (f286 || cSystemColors > 16) {
		InvalidateRect(hwndClient, NULL, TRUE);
		GetGoldenMeanRect(hwndClient, &rcMainText);
		pparaMaster = RetrieveTopic(IDS_STAND_BY, &rcMainText);
		rcMainText.bottom += 40;
		UpdateWindow(hwndClient);
		SetRectUsingWidths(&rcHilight, rcMainText.left,
		    rcMainText.bottom - 20,
		    RECT_WIDTH(rcMainText) - 15, 20);
		FrameRect(hdcClient, &rcHilight, hbrBlack);
		InflateRect(&rcHilight, -1, -1);
		nRcIncrement = RECT_WIDTH(rcHilight) / 8;
		rcHilight.right = rcHilight.left;
	    }

	    BeginDotProcessing();
	    ShowProgress();

	    SetShowVersion("Mouse Pointer 4: SCREEN_CLICK_INTRO");
	    if (!f286 && cSystemColors <= 16)
		UpdateWindow(hwndClient);

	    // While they are looking, create the drag windows

	    wassert(ahwndDrag[0] == NULL);

	    /*
	     * We need to create the drag windows now, but fool them
	     * into thinking it is the single-click lesson. Once
	     * created, we switch back to the 'real' lesson.
	     */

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

	    GetTextInStdLeftPosition(IDH_POINTER_MOVE);
	    SetCursorPos(offXDesktop + (nScreenWidth / 3) * 2,
		offYDesktop + nScreenHeight - 200);

	    InvalidateRect(hwndClient, NULL, TRUE);
	    iScreen++;
	    break;

	case SCREEN_CLICK_INTRO:
	    fShowDragWindows = TRUE;
	    if (!fSlept) {
		RemoveTextWindowFrame();
		fSlept = TRUE;
		iWindow = 0;

		StartSleeping(1000);
		break;
	    }
	    else {
		if (iWindow < NUM_DRAG_WINDOWS &&
			ahwndDrag[iWindow] != NULL) {
		    ShowWindow(ahwndDrag[iWindow], SW_SHOW);
		    UpdateWindow(ahwndDrag[iWindow++]);
		    StartSleeping(500);
		    break;
		}
		else if (iWindow == NUM_DRAG_WINDOWS) {

		    // The window's built, now sleep a bit more

		    iWindow++;
		    GetBmpFromTopic(IDH_BMP_MOUSE_AND_HAND, &bmpdata[0]);
		    GetBmpFromTopic(IDH_BMP_MOUSE_AND_HAND_CLICKED, &bmpdata[1]);
		    StartSleeping(500);
		    break;
		}
	    }
	    fShowDragWindows = FALSE;

	    StopSleeping();
	    cOutOfPlace = NUM_DRAG_WINDOWS;

	    fSlept = FALSE;

	    RemoveTextWindowFrame();

	    OffsetRect(&bmpdata[0].rc, PROGMAN_LEFT - 10, PROGMAN_TOP - 10);
	    CopyRect(&bmpdata[1].rc, &bmpdata[0].rc);

	    // First, hide the mouse

	    fShowCursor = FALSE;
	    SetCursor(NULL);

	    MergeInBitmap();

	    GetTextInStdLeftPosition(((fMouseSwapped) ?
		IDH_CLICK_INTRO_RIGHT : IDH_CLICK_INTRO_LEFT));

	    SetShowVersion("Mouse Click 1: SCREEN_CLICK_TRY");

	    // Now, move the mouse out of the way and redisplay it

	    SetCursorPos(offXDesktop + rcMainText.left +
		(RECT_WIDTH(rcMainText)) / 2,
		offYDesktop + rcMainText.bottom + 100);
	    fShowCursor = TRUE;
	    SetCursor(hcurArrow);

	    StartATimer(ID_TIMER_TOGGLE_BITMAPS, 500);

	    iScreen++;
	    break;

	case SCREEN_CLICK_TRY:
	    StopATimer(ID_TIMER_TOGGLE_BITMAPS);  // automatically pops bitmaps
	    memcpy(&bmpdata[0], &bpdSaveScreen, sizeof(BMPDATA));
	    bpdSaveScreen.hbmp = NULL;
	    CopyRect(&rc, &bmpdata[0].rc);
	    MergeInBitmap();
	    PopBitmaps();

	    // area under bitmap has already been displayed

	    ValidateRect(hwndClient, &rc);
	    fShowDragWindows = TRUE;

	    ReleaseCapture();
	    cOutOfPlace = NUM_DRAG_WINDOWS;
	    iLesson = LESSON_SINGLE_CLICK;
	    nCueClickStr = -1;	// reset click string
	    fDrawCue = TRUE;
	    DrawClickCue(hdcMemory, NULL, 0);

	    RemoveTextWindowFrame();
	    GetTextInStdLeftPosition(IDH_CLICK_TRY);
	    SetShowVersion("LESSON_SINGLE_CLICK: SCREEN_DBL_INTRO");

	    iScreen++;
	    break;

	case SCREEN_DBL_INTRO:
	    UpdateWindow(hwndClient);  // finish any repainting that is necessary
	    RemoveTextWindowFrame();
	    fDrawCue = FALSE;

	    SetShowVersion("Mouse Double-click 1: SCREEN_DBL_DOIT");

	    /*
	     * Ultimately, we shouldn't have to do this. However, we're
	     * missing some redrawing of the frame, and this will make
	     * certain everything gets drawn correctly.
	     */

	    GetBmpFromTopic(IDH_BMP_MOUSE_AND_HAND, &bmpdata[0]);
	    GetBmpFromTopic(IDH_BMP_MOUSE_AND_HAND_CLICKED, &bmpdata[1]);
	    OffsetRect(&bmpdata[0].rc, rcMainText.right + 50,
		rcMainText.bottom - 100);
	    CopyRect(&bmpdata[1].rc, &bmpdata[0].rc);

	    // First, hide the mouse

	    fShowCursor = FALSE;
	    SetCursor(NULL);

	    fShowDragWindows = FALSE;	// Hide the drag windows

	    MergeInBitmap();

	    // Now, move the mouse out of the way and redisplay it

	    SetCursorPos(rcMainText.left + (RECT_WIDTH(rcMainText)) / 2,
		rcMainText.bottom + 100);
	    fShowCursor = TRUE;
	    SetCursor(hcurArrow);

	    InvalidateRect(hwndClient, NULL, FALSE);
	    ValidateRect(hwndClient, &bmpdata[0].rc);

	    GetTextInStdLeftPosition(((fMouseSwapped) ?
		IDH_DOUBLE_CLICK_INTRO_RIGHT : IDH_DOUBLE_CLICK_INTRO_LEFT));

	    StartATimer(ID_TIMER_TOGGLE_BITMAPS, TOGGLE_SPEED);

	    iScreen++;
	    break;

	case SCREEN_DBL_DOIT:
	    StopATimer(ID_TIMER_TOGGLE_BITMAPS); // automatically pops bitmaps
	    memcpy(&bmpdata[0], &bpdSaveScreen, sizeof(BMPDATA));
	    bpdSaveScreen.hbmp = NULL;
	    CopyRect(&rc, &bmpdata[0].rc);
	    MergeInBitmap();
	    InvalidateRect(hwndClient, NULL, TRUE);
	    fShowDragWindows = TRUE;
	    PopBitmaps();

	    // area under bitmap has already been displayed

	    ValidateRect(hwndClient, &rc);

	    // Switch to a dithered Frame

	    DrawWindowFrame(hdcClient, &rcClientProgman, DITHER);

	    for (index = 0; index < NUM_DRAG_WINDOWS; index++) {
		dragdata[index].fInPlace = FALSE;
		dragdata[index].fMoving = FALSE;
		MoveWindow(ahwndDrag[index],
		    dragdata[index].rclStart.left,
		    dragdata[index].rclStart.top,
		    dragdata[index].widthWindow,
		    dragdata[index].heightWindow, TRUE);
	    }
	    cOutOfPlace = NUM_DRAG_WINDOWS;
	    iLesson = LESSON_DOUBLE_CLICK;
	    nCueClickStr = -1;	// reset click strings
	    fDrawCue = TRUE;
	    DrawClickCue(hdcMemory, NULL, 0);

	    RemoveTextWindowFrame();
	    GetTextInStdLeftPosition(IDH_DOUBLE_CLICK);

	    ExpectDoubleClick(NULL);

	    SetShowVersion("IDH_DOUBLE_CLICK -- SCREEN_DRAG_INTRO");

	    iScreen++;
	    break;

	case SCREEN_DRAG_INTRO:
	    fShowDragWindows = FALSE;	// Hide the drag windows
	    RemoveTextWindowFrame();
	    StartDragDemo();
	    UpdateWindow(hwndClient);

	    SetShowVersion("IDH_DRAG_DEMO -- SCREEN_DRAG_DOIT");
	    iScreen++;
	    doShowMe();
	    break;

	case SCREEN_DRAG_DOIT:
	    RemoveAllBitmaps();
	    InvalidateRect(hwndClient, NULL, FALSE);
	    fDrawMousePad = FALSE;	// don't draw the mouse pad
	    fShowDragWindows = TRUE;	// show the drag windows

	    for (index = 0; index < NUM_DRAG_WINDOWS; index++) {
		dragdata[index].fInPlace = FALSE;
		dragdata[index].fMoving = FALSE;
	    }

	    cOutOfPlace = NUM_DRAG_WINDOWS;

	    iLesson = LESSON_DRAG_CHILD;
	    nCueClickStr = -1;	// reset click strings
	    fDrawCue = TRUE;
	    DrawClickCue(hdcMemory, NULL, 0);

	    RemoveTextWindowFrame();
	    GetTextInStdLeftPosition(IDH_DRAG_DOIT);
	    FadeOutScreen();

	    SetShowVersion("IDH_DRAG_DOIT -- SCREEN_DRAG_INTRO");

	    iScreen++;
	    break;

	case SCREEN_MOUSE_END:
	    if (!fSlept) {

		fDrawCue = FALSE;
		iLesson = LESSON_NOCHANGE;

		// Draw a solid border around the window

		DrawWindowFrame(hdcClient, &rcProgman, SOLID);

		GetBmpFromTopic(IDH_BMP_FILE_MAN, &bmpdata[0]);
		OffsetRect(&bmpdata[0].rc,
		    BMP_MOUSE_LEFT - FRAME_BORDER_WIDTH - 4,
		    BMP_MOUSE_TOP - FRAME_BORDER_WIDTH);
		fSlept = TRUE;
		StartSleeping(500);
		break;
	    }
	    fSlept = FALSE;
	    StopSleeping();

	    fShowDragWindows = FALSE;
	    DestroyDragWindows();
	    RemoveTextWindowFrame();
	    MergeInBitmap();

	    SetRect(&rcMainText, 30, 50,
		TEXT_MOUSE_RIGHT + 30, nScreenHeight);
	    pparaMaster = RetrieveTopic(IDH_END_MOUSE, &rcMainText);

	    CreateMouseEndButtons();
	    InvalidateRect(hwndClient, NULL, FALSE);
	    SetShowVersion("IDH_END_MOUSE -- Mouse Drag 12: SCREEN_WIN_SECTION_INTRO");

	    idPreloadBitmap = IDH_BMP_FILE_MAN2;
	    iScreen++;

	    break;

// ***************************** Windows section ***************************

	case SCREEN_WIN_SECTION_INTRO:
	    fSlept = FALSE;

	    // Redraw entire area in order to get dithered background

	    GetClientRect(hwndClient, &rc);
	    FillRect(hdcClient, &rc, hbrDGray);

	    // bmpdata[0] = ??? could be blank, or could have intro art

	    iLesson = LESSON_NOCHANGE;
	    SetShowVersion("IDH_WIN_SECTION_INTRO -- Windows Intro 1: SCREEN_PROG_INTRO");

	    RemoveArtAndText();
	    GetPreloadedBitmap(IDH_BMP_FILE_MAN2);
	    OffsetAndInvalidateBitamp(0, PROGMAN_LEFT, PROGMAN_TOP);

	    SetTextDimensions();
	    UpdateWindow(hwndClient);
	    CreateInstrContScreen(IDH_WIN_SECTION_INTRO, SCREEN_PROG_INTRO);
	    EnableWindow(ahwndNavButtons[INDEX_BTN_BACK], FALSE);
	    SetCursorPos(rcMainText.right + 20, nClientHeight / 2);
	    break;

	case SCREEN_PROG_INTRO:

	    // bmpdata[0] = intro

	    CreateProgmanWindow(SW_SHOW);
	    RemoveArtAndText();

	    if (hwndInstructions != NULL) {
		DestroyWindow(hwndInstructions);
		hwndInstructions = NULL;
	    }

	    ConvertWindowToBmp(hwndProgman);
	    EnableWindow(ahwndNavButtons[INDEX_BTN_BACK], TRUE);

	    /*
	     * Note that we use the icon's width, not the width of the
	     * icon+text. This is so that the pointer will touch within
	     * the actual icon.
	     */

	    // Point to Main group

	    SetRect(&rc, PROGMAN_LEFT + rcMainIcon.left + offMainIcon,
		PROGMAN_TOP + GROUP_ICON_TOP + (2 * uCaptionHeight),
		PROGMAN_LEFT + rcMainIcon.left +
		    ICON_WIDTH_HEIGHT + offMainIcon,
		PROGMAN_TOP + GROUP_ICON_TOP +
		    RECT_HEIGHT(rcMainIcon));
	    CreateArrowPointer(&rc, PTYPE_LEFT_DOWN);

	    // Point to Accessories group

	    SetRect(&rc, PROGMAN_LEFT + rcAccIcon.left + offAccIcon,
		PROGMAN_TOP + GROUP_ICON_TOP + (2 * uCaptionHeight),
		PROGMAN_LEFT + rcAccIcon.left +
		    ICON_WIDTH_HEIGHT + offAccIcon,
		PROGMAN_TOP + GROUP_ICON_TOP +
		    RECT_HEIGHT(rcAccIcon));
	    CreateArrowPointer(&rc, PTYPE_LEFT_DOWN);

	    SetShowVersion("IDH_PROG_INTRO -- Windows Intro 2: SCREEN_OPEN_GROUP");
	    DoStandardTextWindow(IDH_PROG_INTRO);
	    break;

	case SCREEN_OPEN_GROUP:

	    // bmpdata[1] = progman

	    if (fShownToMe) {

		/*
		 * If the fShownToMe flag is TRUE, then we just came from
		 * the demo, and we must restore the program manager and
		 * the Accesories icon to their original states. The
		 * CreateProgmanWindow() won't actually recreate the windows,
		 * but it will set the Accesories window to iconized.
		 */

		RemoveArtAndText();
		CreateProgmanWindow(SW_SHOW);
	    }
	    else {
		CopyRect(&rc, &bmpdata[0].rc);
		PopBitmaps();	// remove progman bitmap
		ValidateRect(hwndClient, &rc);
	    }
	    wassert(CountBitmaps() == 0);

	    SetShowVersion("IDH_OPEN_GROUP -- Windows Group 2: SCREEN_OPEN_GROUP_SUMMARY");
	    CreateDemoTextBox((fShownToMe) ?
		IDH_OPEN_GROUP_NODEMO : IDH_OPEN_GROUP);

	    ShowWindow(hwndProgman, SW_SHOW);
	    UpdateWindow(hwndProgman);
	    ExpectDoubleClick(hwndProgman);
	    break;

	case SCREEN_OPEN_GROUP_SUMMARY:

	    wassert(CountBitmaps() == 0);
	    // bmpdata[0] = NULL

	    RestoreDemoButton();

	    // The group window won't have been displayed yet

	    UpdateWindow(hwndAccGroup);
	    ConvertWindowToBmp(hwndProgman);

	    SetShowVersion("IDH_OPEN_SUMMARY -- Windows Group 6: SCREEN_APP_OPEN");
	    DoStandardTextWindow(IDH_OPEN_SUMMARY);
	    break;

	case SCREEN_APP_OPEN:

	    // bmpdata[0] = progman

	    wassert(CountBitmaps() == 1);
	    bmpdata[0].fNoDisplay = TRUE;      // Don't display progman bitmap
	    ShowWindow(hwndProgman, SW_SHOW);
	    UpdateWindow(hwndProgman);

	    SetShowVersion("IDH_APP_OPEN -- Windows App 2: SCREEN_APP_OPEN_SUMMARY");
	    CreateDemoTextBox((fShownToMe) ?
		IDH_APP_OPEN_NODEMO : IDH_APP_OPEN);

	    ExpectDoubleClick(hwndAccGroup);
	    break;

	case SCREEN_APP_OPEN_SUMMARY:

	    // bmpdata[0] = progman (not displayed)
	    wassert(CountBitmaps() == 1);

	    RestoreDemoButton();

	    CreateWriteWindow();
	    PushBitmaps();		// Save progman-only bitmap
	    CreateWriteProgmanBmp();

	    SetShowVersion("IDH_APP_OPEN_SUMMARY -- Windows App 6: SCREEN_MAX_INTRO");
	    DoStandardTextWindow(IDH_APP_OPEN_SUMMARY);
	    break;

	case SCREEN_MAX_INTRO:

	    // bmpdata[0] = write-progman
	    // bmpdata[1] = progman (not displayed)
	    wassert(CountBitmaps() == 2);

	    SetShowVersion("IDH_MAX_INTRO -- Windows Max 1: SCREEN_MAX_BUTTON_INTRO");
	    DoStandardTextWindow(IDH_MAX_INTRO);
	    break;

	case SCREEN_MAX_BUTTON_INTRO:

	    // bmpdata[0] = write-progman
	    // bmpdata[1] = progman (not displayed)

	    wassert(CountBitmaps() == 2);
	    PositionArrow(FALSE);

	    SetShowVersion("IDH_MAX_BUTTON_INTRO -- Windows Max 2: SCREEN_MAX_BUTTON");
	    DoStandardTextWindow(IDH_MAX_BUTTON_INTRO);
	    break;

	case SCREEN_MAX_BUTTON:

	    // bmpdata[0] = write-progman
	    // bmpdata[1] = progman (not displayed)

	    InvalidateRect(hwndClient, &bmpdata[0].rc, FALSE);
	    wassert(CountBitmaps() == 2);
	    bmpdata[0].fNoDisplay = TRUE;	// Hide combined bitmaps
	    bmpdata[1].fNoDisplay = FALSE;	// Display progman bitmap

	    SetShowVersion("IDH_MAX_BUTTON -- Windows Max 3: SCREEN_MAX_BUTTON_SUMMARY");
	    CreateDemoTextBox(fShownToMe ?
		IDH_MAX_BUTTON_NODEMO : IDH_MAX_BUTTON);

	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndWrite);
	    break;

	case SCREEN_MAX_BUTTON_SUMMARY:

	    // bmpdata[0] = write-progman (not displayed)
	    // bmpdata[1] = progman

	    wassert(CountBitmaps() == 2);
	    bmpdata[1].fNoDisplay = TRUE;	// Hide progman bitmap

	    // Get rid of any current text

	    RestoreDemoButton();
	    RemoveTextWindowFrame();
	    UpdateWindow(hwndClient);

	    PushBitmaps();	// Save all bitmaps
	    ConvertWindowToBmp(hwndWrite);

	    SetShowVersion("IDH_MAX_BUTTON_SUMMARY -- Windows Max 7: SCREEN_RESTORE_INTRO");
	    DoStandardTextWindow(IDH_MAX_BUTTON_SUMMARY);
	    break;

	case SCREEN_RESTORE_INTRO:

	    wassert(CountBitmaps() == 3);
	    // bmpdata[0] = write
	    // bmpdata[1] = write-progman (not displayed)
	    // bmpdata[2] = progman (not displayed)

	    PositionArrow(FALSE);

	    SetShowVersion("IDH_RESTORE_INTRO -- Windows Max 7.9: SCREEN_RESTORE");
	    DoStandardTextWindow(IDH_RESTORE_INTRO);
	    break;

	case SCREEN_RESTORE:

	    wassert(CountBitmaps() == 3);
	    // bmpdata[0] = write
	    // bmpdata[1] = write-progman (not displayed)
	    // bmpdata[2] = progman (not displayed)

	    /*
	     * Get the size of the Restore button, and set a rectangle to
	     * that size. The Client window procedure will check to see when
	     * the mouse is clicked in this rectangle.
	     */

	    SetRect(&rcRestore,
		nScreenWidth - GetSystemMetrics(SM_CXSIZE) -
		    GetSystemMetrics(SM_CXFRAME),
		GetSystemMetrics(SM_CYFRAME),
		nScreenWidth - GetSystemMetrics(SM_CXFRAME),
		GetSystemMetrics(SM_CYFRAME) + GetSystemMetrics(SM_CYSIZE));

	    SetShowVersion("IDH_RESTORE -- Windows Max 8: SCREEN_RESTORE_SUMMARY");
	    CreateDemoTextBox((fShownToMe) ?
		IDH_RESTORE_NODEMO : IDH_RESTORE);
	    break;

	case SCREEN_RESTORE_SUMMARY:

	    // bmpdata[0] = write
	    // bmpdata[1] = write-progman (not displayed)
	    // bmpdata[2] = progman (not displayed)

	    RestoreDemoButton();

	    InvalidateRect(hwndClient, NULL, TRUE);  // redraw entire screen

	    // Don't draw any text just yet

	    if (pparaMaster != NULL) {
		LocalFree((HANDLE) pparaMaster);
		pparaMaster = NULL;
	    }

	    /*
	     * Popping the bitmaps will remove the bitmap of the maximized
	     * Write window. Turn off the NoDisplay flag so that the bitmap
	     * of the combined Write/Progman window will be displayed.
	     *
	     * Note that if ShowMe was choosen in SCREEN_MAX_BUTTON, then
	     * the write window bitmap will NOT have been created (hence
	     * we don't pop it).
	     */

	    if (bmpdata[2].hbmp != NULL)
		PopBitmaps();
	    bmpdata[0].fNoDisplay = FALSE;

	    SetShowVersion("IDH_RESTORE_SUMMARY -- Windows Max 10: SCREEN_MIN_INTRO1");
	    DoStandardTextWindow(IDH_RESTORE_SUMMARY);
	    break;

	case SCREEN_MIN_INTRO1:

	    wassert(CountBitmaps() == 2);
	    // bmpdata[0] = write-progman
	    // bmpdata[1] = progman (not displayed)

	    SetShowVersion("IDH_MIN_INTRO1 -- Windows Min 1: SCREEN_MIN_INTRO2");
	    DoStandardTextWindow(IDH_MIN_INTRO1);
	    break;

	case SCREEN_MIN_INTRO2:

	    wassert(CountBitmaps() == 2);
	    // bmpdata[0] = write-progman
	    // bmpdata[1] = progman (not displayed)

	    ShowWindow(hwndWrite, SW_SHOWNORMAL);
	    ShowWindow(hwndWrite, SW_HIDE);
	    PositionArrow(TRUE);

	    SetShowVersion("IDH_MIN_INTRO2 -- Windows Min 2: SCREEN_MINIMIZE");
	    DoStandardTextWindow(IDH_MIN_INTRO2);
	    break;

	case SCREEN_MINIMIZE:

	    // bmpdata[1] = write-progman
	    // bmpdata[2] = progman (not displayed)

	    SetShowVersion("IDH_MINIMIZE -- Windows Min 3: SCREEN_MIN_PROGMAN");
	    PopBitmaps();	// Remove the combined bitmap
	    wassert(CountBitmaps() == 1);
	    bmpdata[0].fNoDisplay = FALSE;	// Display progman bitmap

	    CreateDemoTextBox((fShownToMe) ?
		IDH_MINIMIZE_NODEMO : IDH_MINIMIZE);

	    ShowWindow(hwndWrite, SW_SHOWNORMAL);
	    UpdateWindow(hwndWrite);
	    break;

	case SCREEN_MIN_PROGMAN:

	    // bmpdata[0] = progman

	    RestoreDemoButton();

	    PopBitmaps();	// Remove progman bitmap
	    wassert(CountBitmaps() == 0);

	    /*
	     * The Progman window has already been activated -- it gets
	     * activated when Write gets minimized.
	     */

	    SetShowVersion("IDH_MIN_WRITE -- Windows Min 7: SCREEN_MIN_SUMMARY");
	    DoNonDemoTextWindow(IDH_MIN_WRITE);
	    break;

	case SCREEN_MIN_SUMMARY:

	    wassert(CountBitmaps() == 0);
	    // bmpdata[0] = NULL

	    RestoreDemoButton();

	    SetShowVersion("IDH_MIN_SUMMARY -- Windows Min 9: SCREEN_WRITE_RESTORE");
	    DoStandardTextWindow(IDH_MIN_SUMMARY);
	    break;

	case SCREEN_WRITE_RESTORE:

	    wassert(CountBitmaps() == 0);
	    // bmpdata[0] = NULL

	    SetShowVersion("IDH_RESTORE_MINIMIZED -- Windows Min 10: SCREEN_WRITE_REST_SUMMARY");
	    CreateDemoTextBox((fShownToMe) ?
		IDH_RESTORE_MINIMIZED_NODEMO : IDH_RESTORE_MINIMIZED);

	    ExpectDoubleClick(hwndClient);
	    break;

	case SCREEN_WRITE_REST_SUMMARY:

	    wassert(CountBitmaps() == 0);
	    // bmpdata[0] = NULL

	    RestoreDemoButton();
	    ShowWindow(hwndWrite, SW_NORMAL);
	    fDrawWriteIcon = FALSE;
	    InvalidateRect(hwndClient, &rcWriteIcon, TRUE);

	    ConvertWindowToBmp(hwndWrite);

	    SetShowVersion("IDH_RESTORE_WRITE_SUMMARY -- Windows Min 12: SCREEN_MOVING_INTRO");
	    DoStandardTextWindow(IDH_RESTORE_WRITE_SUMMARY);
	    break;

	case SCREEN_MOVING_INTRO:

	    wassert(CountBitmaps() == 1);
	    // bmpdata[0] = write

	    SetShowVersion("IDH_MOVE_INTRO -- Windows Move 1: SCREEN_MOVING");
	    DoStandardTextWindow(IDH_MOVE_INTRO);
	    break;

	case SCREEN_MOVING:

	    // bmpdata[0] = write

	    PopBitmaps();    // Remove Write bitmap
	    wassert(CountBitmaps() == 0);

	    ShowWindow(hwndWrite, SW_SHOW);

	    // Make certain we are in the standard position

	    SetDefaultWritePosition();
	    UpdateWindow(hwndWrite);

	    RemoveTextWindowFrame();
	    SetupMovingLesson();

	    SetShowVersion("IDH_MOVE -- Windows Move 2: SCREEN_MOVING_AGAIN");
	    CreateDemoTextBox((fShownToMe) ? IDH_MOVE_NODEMO : IDH_MOVE);
	    break;

	case SCREEN_MOVING_AGAIN:

	    // bmpdata[0] = NULL

	    wassert(CountBitmaps() == 0);
	    RestoreDemoButton();

	    InvalidateRect(hwndClient, NULL, TRUE);
	    OffsetRect(&rcMove, abs(HORZ_WINDOW_MOVEMENT),
		-VERT_WINDOW_MOVEMENT);

	    GetWindowRect(hwndWrite, &rcOrgWrite);

	    SetShowVersion("IDH_MOVE_AGAIN -- Windows Move 6: SCREEN_MOVING_SUMMARY");
	    DoNonDemoTextWindow(IDH_MOVE_AGAIN);
	    break;

	case SCREEN_MOVING_SUMMARY:

	    // bmpdata[0] = NULL

	    wassert(CountBitmaps() == 0);
	    RestoreDemoButton();

	    InvalidateRect(hwndClient, &rcMove, TRUE);
	    SetRectEmpty(&rcMove);

	    ConvertWindowToBmp(hwndWrite);

	    SetShowVersion("IDH_MOVE_SUMMARY -- Windows Move 8: SCREEN_SIZING_INTRO");
	    DoStandardTextWindow(IDH_MOVE_SUMMARY);
	    break;

	case SCREEN_SIZING_INTRO:

	    // bmpdata[0] = write

	    SetShowVersion("IDH_SIZING_INTRO -- Windows Size 1: SCREEN_SIZING");
	    DoStandardTextWindow(IDH_SIZING_INTRO);
	    break;

	case SCREEN_SIZING:

	    // bmpdata[0] = write

	    PopBitmaps();    // Remove Write bitmap
	    wassert(CountBitmaps() == 0);

	    SetupSizingLesson();

	    SetShowVersion("IDH_SIZING -- Windows Size 2: SCREEN_SIZING_AGAIN");
	    CreateDemoTextBox((fShownToMe) ?
		IDH_SIZING_NODEMO : IDH_SIZING);
	    break;

	case SCREEN_SIZING_AGAIN:

	    if (idTimers & ID_TIMER_HIGHLIGHT)
		StopATimer(ID_TIMER_HIGHLIGHT);
	    wassert(CountBitmaps() == 0);

	    CopyRect(&rcMove, &rcOrgWrite);
	    InflateRect(&rcMove, -FRAME_BORDER_WIDTH, -FRAME_BORDER_WIDTH);
	    CopyRect(&rcHilight, &rcMove);
	    InvalidateRect(hwndClient, NULL, TRUE);
	    SetShowVersion("IDH_SIZING -- Windows Size 2.1: SCREEN_SIZING_SUMMARY");
	    fShownToMe = TRUE;	// so we don't get a demo button
	    CreateDemoTextBox(IDH_SIZING_BACK);
	    break;

	case SCREEN_SIZING_SUMMARY:

	    // bmpdata[0] = NULL

	    if (idTimers & ID_TIMER_HIGHLIGHT)
		StopATimer(ID_TIMER_HIGHLIGHT);
	    RestoreDemoButton();

	    // Update the screen so that we don't move on to the next
	    // lesson when Write recieves a WM_SIZE message.

	    iScreen++;
	    SetDefaultWritePosition();
	    iScreen--;
	    ConvertWindowToBmp(hwndWrite);
	    InflateRect(&rcMove, FRAME_BORDER_WIDTH, FRAME_BORDER_WIDTH);
	    InvalidateRect(hwndClient, &rcMove, TRUE);
	    SetRectEmpty(&rcMove);

	    SetShowVersion("IDH_SIZING_SUMMARY -- Windows Size 8: SCREEN_MENU_INTRO1");
	    fShownToMe = TRUE;	// so we don't get a demo button
	    DoStandardTextWindow(IDH_SIZING_SUMMARY);
	    break;

	case SCREEN_MENU_INTRO1:

	    // bmpdata[0] = write

	    RestoreDemoButton();

	    GetWindowRect(hwndWrite, &rc);
	    DesktopRcToClientRc(&rc);
	    rc.top += uCaptionHeight + FRAME_BORDER_WIDTH;
	    rc.bottom = rc.top + uCaptionHeight;
	    CreateArrowPointer(&rc, PTYPE_STRAIGHT_RIGHT);

	    SetShowVersion("IDH_MENU_INTRO1 -- Windows Com 1: SCREEN_MENU_INTRO2");
	    DoStandardTextWindow(IDH_MENU_INTRO1);
	    break;

	case SCREEN_MENU_INTRO2:

	    // bmpdata[0] = write

	    if (!fSlept) {
		PopBitmaps();
		ShowWindow(hwndWrite, SW_SHOW);
		StartKeyboardPlayback(0, ANIMATE_ALT_KEYPRESS);
		fSlept = TRUE;
		break;
	    }
	    fSlept = FALSE;
	    ConvertWindowToBmp(hwndWrite);

	    GetWindowRect(hwndWrite, &rc);
	    DesktopRcToClientRc(&rc);
	    rc.top += uCaptionHeight + FRAME_BORDER_WIDTH;
	    rc.bottom = rc.top + uCaptionHeight;
	    CreateArrowPointer(&rc, PTYPE_STRAIGHT_RIGHT);

	    SetShowVersion("IDH_MENU_INTRO2 -- Windows Com 2: SCREEN_MENU_INTRO3");
	    DoStandardTextWindow(IDH_MENU_INTRO2);
	    break;

	case SCREEN_MENU_INTRO3:

	    // bmpdata[0] = write

	    if (!fSlept) {
		PopBitmaps();
		ShowWindow(hwndWrite, SW_SHOW);
		SetFocus(hwndWrite);
		StartKeyboardPlayback(0, ANIMATE_DN_TWO);
		fSlept = TRUE;
		break;
	    }
	    fSlept = FALSE;
	    ConvertWindowToBmp(hwndWrite);

	    GetWindowRect(hwndWrite, &rc);
	    DesktopRcToClientRc(&rc);
	    rc.top += uCaptionHeight * 3;
	    rc.bottom = rc.top + uCaptionHeight;
	    CreateArrowPointer(&rc, PTYPE_STRAIGHT_RIGHT);

	    SetShowVersion("IDH_MENU_INTRO3 -- Windows Com 3: SCREEN_MENU_INTRO4");
	    DoStandardTextWindow(IDH_MENU_INTRO3);
	    break;

	case SCREEN_MENU_INTRO4:

	    // bmpdata[0] = write

	    if (fBackingUp) {
		PopBitmaps();
		ShowWindow(hwndWrite, SW_SHOW);
		SetFocus(hwndWrite);
		StartKeyboardPlayback(0, ANIMATE_DN_TWO);
		fBackingUp = FALSE;
		fSlept = TRUE;
		break;
	    }
	    else if (fSlept) {
		fSlept = FALSE;
		ConvertWindowToBmp(hwndWrite);
	    }

	    GetWindowRect(hwndWrite, &rc);
	    DesktopRcToClientRc(&rc);
	    rc.top += uCaptionHeight * 3 + FRAME_BORDER_WIDTH;
	    rc.bottom = rc.top + uCaptionHeight;
	    CreateArrowPointer(&rc, PTYPE_STRAIGHT_RIGHT);

	    SetShowVersion("IDH_DIALOG_INTRO -- Windows Com 4: SCREEN_OPEN_MENU");
	    DoStandardTextWindow(IDH_DIALOG_INTRO);
	    break;

	case SCREEN_OPEN_MENU:

	    // bmpdata[0] = write

	    // There may be more then one bitmap if a demo was done

	    RemoveAllBitmaps();

	    SetShowVersion("IDH_OPEN_MENU -- Windows Com 5: SCREEN_DIALOG_INTRO1");
	    CreateDemoTextBox((fShownToMe) ?
		IDH_OPEN_MENU_NODEMO : IDH_OPEN_MENU);

	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndWrite);
	    break;

	case SCREEN_DIALOG_INTRO1:

	    // bmpdata[0] = NULL

	    wassert(CountBitmaps() == 0);
	    RestoreDemoButton();
	    ConvertWindowToBmp(hwndWrite);

	    // Need to be certain dialog had time to paint itself

	    PushBitmaps();
	    UpdateWindow(hwndDlgOpen);
	    ConvertWindowToBmp(hwndDlgOpen);
	    RestoreDemoButton();

	    SetShowVersion("IDH_DIALOG_INTRO1 -- Windows Dialog 1: SCREEN_DIALOG_INTRO2");
	    DoStandardTextWindow(IDH_DIALOG_INTRO1);
	    break;

	case SCREEN_DIALOG_INTRO2:

	    // bmpdata[0] = dialog box
	    // bmpdata[1] = write

	    wassert(CountBitmaps() == 2);

	    GetWindowRect(GetDlgItem(hwndDlgOpen, ID_FILE_NAME), &rc);
	    OffsetRect(&rc, 0, FRAME_BORDER_WIDTH);
	    CreateArrowPointer(&rc, PTYPE_STRAIGHT_RIGHT);

	    SetShowVersion("IDH_DIALOG_INTRO2 -- Windows Dialog 2: SCREEN_DIALOG_INTRO3");
	    DoStandardTextWindow(IDH_DIALOG_INTRO2);
	    break;

	case SCREEN_DIALOG_INTRO3:

	    // bmpdata[0] = dialog box
	    // bmpdata[1] = write

	    GetWindowRect(GetDlgItem(hwndDlgOpen, IDLB_FILES), &rc);
	    rc.bottom = rc.top + 3 * nStandardCharHeight;
	    OffsetRect(&rc, 0, FRAME_BORDER_WIDTH);
	    CreateArrowPointer(&rc, PTYPE_STRAIGHT_RIGHT);

	    SetShowVersion("IDH_DIALOG_INTRO3 -- Windows Dialog 3: SCREEN_DIALOG_INTRO4");
	    DoStandardTextWindow(IDH_DIALOG_INTRO3);
	    break;

	case SCREEN_DIALOG_INTRO4:

	    // bmpdata[0] = dialog box
	    // bmpdata[1] = write

	    GetWindowRect(GetDlgItem(hwndDlgOpen, IDOK), &rc);
	    OffsetRect(&rc, 0, FRAME_BORDER_WIDTH);
	    CreateArrowPointer(&rc, PTYPE_STRAIGHT_RIGHT);

	    SetShowVersion("IDH_DIALOG_INTRO4 -- Windows Dialog 4: SCREEN_DIALOG");
	    DoStandardTextWindow(IDH_DIALOG_INTRO4);
	    break;

	case SCREEN_DIALOG:

	    // bmpdata[0] = dialog box
	    // bmpdata[1] = write

	    PopBitmaps();	// Remove dialog box bitmap bitmap
	    wassert(CountBitmaps() == 1);

	    ShowWindow(hwndDlgOpen, SW_SHOW);
	    UpdateWindow(hwndDlgOpen);

	    SetShowVersion("IDH_DIALOG_TRYIT -- Windows Dialog 5: SCREEN_DIALOG_SUMMARY");
	    CreateDemoTextBox((fShownToMe) ?
		IDH_DIALOG_TRYIT_NODEMO : IDH_DIALOG_TRYIT);
	    break;

	case SCREEN_DIALOG_SUMMARY:

	    // bmpdata[0] = write

	    PopBitmaps();	// Remove write bitmap
	    wassert(CountBitmaps() == 0);
	    RestoreDemoButton();
	    DeleteFileOpen();
	    ShowWindow(hwndWrite, SW_SHOW);

	    // redraw so it will resize and include recipe

	    iScreen = SCREEN_BUSYBOX_INTRO;
	    InvalidateRect(hwndWrite, NULL, TRUE);
	    UpdateWindow(hwndWrite);
	    iScreen = SCREEN_DIALOG_SUMMARY;
	    ConvertWindowToBmp(hwndWrite);

	    RestoreDemoButton();

	    SetShowVersion("IDH_DIALOG_SUMMARY -- Windows Dialog 9: SCREEN_BUSYBOX_INTRO");
	    DoStandardTextWindow(IDH_DIALOG_SUMMARY);
	    break;

	case SCREEN_BUSYBOX_INTRO:

	    // bmpdata[0] = write

	    PopBitmaps();
	    wassert(CountBitmaps() == 0);

	    DestroyWindow(hwndWrite);
	    hwndWrite = NULL;

	    fDrawIcons = FALSE;
	    InvalidateRect(hwndClient, NULL, TRUE);
	    SetRectEmpty(&rcMove);

	    /*
	     * Pretend that a busy hint has been shown so that
	     * ChangeBusyHint() will change the text string for the
	     * <Continue> button to <Next Topic>.
	     */

	    CreateBusyBox();
	    psz = GetStringResource(IDS_BTN_NEXT_TOPIC);
	    HidePromptButtons();
	    SetWindowText(hwndContinue, psz);
	    MoveWindow(hwndContinue, 0, 0,
		LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) +
		    BTN_HORZ_PADDING,
		cbBtnHeight, FALSE);
	    iScreen = SCREEN_FOCUS_EXPLAIN - 1;

	    SetShowVersion("IDH_BUSYBOX_INTRO -- Windows Dialog 10: SCREEN_FOCUS_EXPLAIN");
	    DoStandardTextWindow(IDH_BUSYBOX_INTRO);
	    break;

	case SCREEN_FOCUS_EXPLAIN:

	    // bmpdata[0] = NULL

	    wassert(CountBitmaps() == 0);
	    if (!fShownToMe)
		DestroyBusyBox();

	    // Restore text for Continue button

	    psz = GetStringResource(IDS_BTN_CONTINUE);
	    HidePromptButtons();
	    SetWindowText(hwndContinue, psz);
	    MoveWindow(hwndContinue, 0, 0,
		LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) +
		    BTN_HORZ_PADDING,
		cbBtnHeight, FALSE);

	    InvalidateRect(hwndClient, NULL, TRUE);
	    fDrawIcons = TRUE;
	    fDrawProgmanIcon = TRUE;
	    CreateWriteWindow();
	    ShowWindow(hwndWrite, SW_NORMAL);
	    UpdateWindow(hwndWrite);
	    ConvertWindowToBmp(hwndWrite);

	    SetShowVersion("IDH_FOCUS_EXPLAIN -- Windows Focus 1: SCREEN_FOCUS_INTRO");
	    CreateDemoTextBox((fShownToMe) ?
		IDH_FOCUS_EXPLAIN_NODEMO : IDH_FOCUS_EXPLAIN);
	    ExpectDoubleClick(hwndClient);
	    break;

	case SCREEN_FOCUS_INTRO:

	    // bmpdata[0] = write

	    PopBitmaps();

	    wassert(CountBitmaps() == 0);

	    UseInactiveColor(TRUE);    // use normal inactive title-bar color
	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndWrite);
	    SetFocus(hwndClient);
	    ConvertWindowToBmp(hwndWrite);

	    RestoreDemoButton();
	    fDrawIcons = FALSE;
	    fDrawProgmanIcon = FALSE;
	    InvalidateRect(hwndClient, &rcProgmanIcon, TRUE);

	    ShowWindow(hwndProgman, SW_SHOW);
	    SetFocus(hwndProgman);
	    UpdateWindow(hwndProgman);
	    PushBitmaps();
	    ConvertWindowToBmp(hwndProgman);
	    InvalidateRect(hwndClient, &bmpdata[0].rc, FALSE);

	    SetShowVersion("IDH_FOCUS_INTRO -- Windows Focus 3: SCREEN_FOCUS_DOIT");
	    DoStandardTextWindow(IDH_FOCUS_INTRO);
	    break;

	case SCREEN_FOCUS_DOIT:

	    // bmpdata[0] = progman
	    // bmpdata[1] = write

	    PopBitmaps();	// remove the progman bitmap
	    PopBitmaps();	// remove the write bitmap
	    wassert(CountBitmaps() == 0);

	    UseInactiveColor(TRUE);    // use normal inactive title-bar color

	    ShowWindow(hwndWrite, SW_NORMAL);
	    UpdateWindow(hwndWrite);
	    ShowWindow(hwndProgman, SW_NORMAL);
	    UpdateWindow(hwndProgman);
	    SetFocus(hwndProgman);

	    SetShowVersion("IDH_FOCUS_DOIT -- Windows Focus 4: SCREEN_FOCUS_SUMMARY");
	    CreateDemoTextBox((fShownToMe) ?
		IDH_FOCUS_DOIT_NODEMO : IDH_FOCUS_DOIT);
	    break;

	case SCREEN_FOCUS_SUMMARY:

	    // bmpdata[0] = NULL

	    wassert(CountBitmaps() == 0);

	    /*
	     * We need to increase the screen number before doing any more
	     * processing that would affect the Write window. Otherwise,
	     * it will get another WM_FOCUS message and try to post another
	     * next screen message.
	     */

	    iScreen++;

	    // turn off normal inactive title-bar color

	    UseInactiveColor(FALSE);
	    RestoreDemoButton();
	    CreateWriteProgmanBmp();
	    iScreen--;

	    SetShowVersion("IDH_FOCUS_SUMMARY -- Windows Focus 8: SCREEN_CLOSE_INTRO");
	    DoStandardTextWindow(IDH_FOCUS_SUMMARY);
	    break;

	case SCREEN_CLOSE_INTRO:

	    // bmpdata[0] = combined write/progman

	    wassert(CountBitmaps() == 1);

	    GetWindowRect(hwndWrite, &rc);
	    DesktopRcToClientRc(&rc);
	    rc.top += FRAME_BORDER_WIDTH;
	    rc.bottom = rc.top + uCaptionHeight;
	    CreateArrowPointer(&rc, PTYPE_STRAIGHT_RIGHT);

	    SetShowVersion("IDH_CLOSE_INTRO -- Windows Close 1: SCREEN_CLOSE_DOIT");
	    DoStandardTextWindow(IDH_CLOSE_INTRO);
	    break;

	case SCREEN_CLOSE_DOIT:

	    // bmpdata[0] = combined write/progman

	    PopBitmaps();	// remove combined bitmaps
	    wassert(CountBitmaps() == 0);

	    ShowWindow(hwndProgman, SW_SHOW);
	    InvalidateRect(hwndProgman, NULL, FALSE);
	    UpdateWindow(hwndProgman);
	    ConvertWindowToBmp(hwndProgman);

	    ShowWindow(hwndWrite, SW_SHOW);
	    UpdateWindow(hwndWrite);
	    SetFocus(hwndWrite);

	    SetShowVersion("IDH_CLOSE_DOIT -- Windows Close 2: SCREEN_CLOSE_SUMMARY");
	    CreateDemoTextBox((fShownToMe) ?
		IDH_CLOSE_DOIT_NODEMO : IDH_CLOSE_DOIT);
	    break;

	case SCREEN_CLOSE_SUMMARY:

	    // bmpdata[0] = progman

	    wassert(CountBitmaps() == 1);
	    RestoreDemoButton();
	    SetShowVersion("IDH_CLOSE_SHOWME_SUM -- Windows Close 6: SCREEN_TUTOR_END");
	    DoStandardTextWindow(IDH_CLOSE_SHOWME_SUM);
	    idPreloadBitmap = IDH_BMP_FILE_MAN;
	    break;

	case SCREEN_TUTOR_END:

	    // bmpdata[0] = progman

	    PopBitmaps();	// remove the progman bitmap
	    wassert(CountBitmaps() == 0);
	    FadeOutScreen();
	    CreateEndingScreen();
	    EnableWindow(ahwndNavButtons[INDEX_BTN_FWD], FALSE);
	    break;

	default:
	    break;
    }
}

/***************************************************************************

    FUNCTION:	CreateContinueScreen

    PURPOSE:	Create a text box with a continue button

    RETURNS:

    COMMENTS:
	Assumes that rcMainText already contains the correct dimensions

    MODIFICATION DATES:
	25-Aug-1991 [ralphw]

***************************************************************************/

#define MIN_VISIBLE_CLIENT_AREA 3

static void _pascal NEAR CreateContinueScreen(UINT idText, int iNextScreen)
{
    if (pparaMaster != NULL)
	LocalFree((HANDLE) pparaMaster);
    pparaMaster = RetrieveTopic(idText, &rcMainText);

    // Make room for the Continue button

    rcMainText.bottom +=
	cbBtnHeight + BTN_TO_BOTTOM_FRAME + nStandardCharHeight;

    while (rcMainText.bottom + BOTTOM_FRAME_TO_TEXT_SPACING + SHADOW_HEIGHT >
	    nClientHeight - MIN_VISIBLE_CLIENT_AREA) {
	LocalFree((HANDLE) pparaMaster);
	ShrinkTextRect(&rcMainText);
	rcMainText.bottom = nClientHeight;
	pparaMaster = RetrieveTopic(idText, &rcMainText);

	// Make room for the Continue button

	rcMainText.bottom +=
	    cbBtnHeight + BTN_TO_BOTTOM_FRAME + nStandardCharHeight;
    }

    ShowContinueButton();

    InvalidateTextWindow();
    UpdateWindow(hwndClient);
    UpdateWindow(hwndContinue);

    iScreen = iNextScreen;
}

/***************************************************************************

    FUNCTION:	GetPreloadedBitmap

    PURPOSE:	Put preloaded bitmap into bmpdata structure. If bitmap
		hasn't been preloaded, then retreive it from the database

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	02-Sep-1991 [ralphw]

***************************************************************************/

void _pascal GetPreloadedBitmap(UINT idBmp)
{
    if (bpdPreload.hbmp == NULL)
	GetBmpFromTopic(idBmp, &bmpdata[0]);
    else {
	memcpy(&bmpdata[0], &bpdPreload, sizeof(BMPDATA));
	memset(&bpdPreload, 0, sizeof(BMPDATA));
    }
}

/***************************************************************************

    FUNCTION:	GetTextInStdLeftPosition

    PURPOSE:	Get text in rectangle in upper left corner

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	02-Sep-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR GetTextInStdLeftPosition(UINT idText)
{
    int i;

    if (pparaMaster != NULL)
	LocalFree((HLOCAL) pparaMaster);
    SetTextDimensions();
    pparaMaster = RetrieveTopic(idText, &rcMainText);

    // Find the last paragraph

    for (i = 0; pparaMaster[i] != NULL; i++);
    i--;

    // Fixed padding on bottom of 21 pels

    rcMainText.bottom = pparaMaster[i]->rc.bottom + 18;

    InvalidateTextWindow();
}


/***************************************************************************

    FUNCTION:	DoStandardTextWindow

    PURPOSE:	Standard text processing for a Continue-button screen

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	25-Oct-1991 [ralphw]

***************************************************************************/

void _pascal DoStandardTextWindow(UINT idText)
{
    RemoveTextWindowFrame();
    SetTextDimensions();
    CreateContinueScreen(idText, iScreen + 1);
}


/***************************************************************************

    FUNCTION:	 OffsetAndInvalidateBitamp

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	02-Nov-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR OffsetAndInvalidateBitamp(UINT position,
    int offLeft, int offRight)
{
    OffsetRect(&bmpdata[position].rc, offLeft, offRight);
    InvalidateRect(hwndClient, &bmpdata[position].rc, FALSE);
}


/***************************************************************************

    FUNCTION:	InvalidateTextWindow

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	02-Nov-1991 [ralphw]

***************************************************************************/

void _pascal InvalidateTextWindow(void)
{
    RECT rc;

    CopyRect(&rc, &rcMainText); 	// get a local copy of the rectangle

    // Expand our local copy

    AddFrameToRect(&rc, INCLUDE_SHADOW | INVALIDATE_RC);
}


/***************************************************************************

    FUNCTION:	SetupMovingLesson

    PURPOSE:	Prep the screen for the moving lesson

    PARAMETERS:
	void

    RETURNS:

    COMMENTS:
	Note that rcMove is in client coordinates, while rcOrgWrite is in
	screen coordinates

    MODIFICATION DATES:
	29-Jan-1992 [ralphw]

***************************************************************************/

void _pascal SetupMovingLesson(void)
{
    GetWindowRect(hwndWrite, &rcMove);
    CopyRect(&rcOrgWrite, &rcMove);
    DesktopRcToClientRc(&rcMove);
    OffsetRect(&rcMove, HORZ_WINDOW_MOVEMENT, VERT_WINDOW_MOVEMENT);

    /*
     * DrawWindowFrame will expand the rectangle by
     * FRAME_BORDER_WIDTH before drawing the border. We shrink it
     * first, so that the expansion will be the exact dimensions as
     * the Write window.
     */

    InvalidateRect(hwndClient, &rcMove, FALSE);
    InflateRect(&rcMove, -FRAME_BORDER_WIDTH, -FRAME_BORDER_WIDTH);
}

/***************************************************************************

    FUNCTION:	SetupSizingLesson

    PURPOSE:	Prep the screen for the sizing lesson

    PARAMETERS:
	void

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	29-Jan-1992 [ralphw]

***************************************************************************/

void _pascal SetupSizingLesson(void)
{
    ShowWindow(hwndWrite, SW_SHOW);
    UpdateWindow(hwndWrite);
    GetWindowRect(hwndWrite, &rcMove);
    CopyRect(&rcOrgWrite, &rcMove);
    ScreenRectToClientRect(hwndClient, &rcMove);
    rcMove.left += HORZ_WINDOW_SIZE;
    rcMove.bottom += VERT_WINDOW_SIZE;
    while (rcMove.left % 8)
	rcMove.left++;	// line up on an 8 pel boundary
    rcMove.left += FRAME_BORDER_WIDTH;
    InvalidateRect(hwndClient, &rcMove, TRUE);
    CopyRect(&rcHilight, &rcMove);
    InflateRect(&rcMove, -FRAME_BORDER_WIDTH, -FRAME_BORDER_WIDTH);
}
