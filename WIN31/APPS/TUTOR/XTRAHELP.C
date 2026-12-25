/****************************************************************************

    MODULE:	xtrahelp.c

    COMMENTS:	Contains various functions for handling the additional
		help sections, including the Instructions section for
		the Windows portion, and the Double-Click lesson.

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
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH
#define NOWINMESSAGES
#define NOWINOFFSETS

/* End AddDef created defines */

#define STRICT

#include <windows.h>
#include "header.h"
#include "help.h"
#include "text.h"
#include "screen.h"
#include "defines.h"

#define NUM_DBLCLICK_BITMAPS 8

#define HAMMER_SPEED 300

#define INDEX_HAMMER1	0
#define INDEX_HAMMER2	1
#define INDEX_HAMMER3	2
#define INDEX_HAMMER4	3
#define INDEX_HAMMER5	4
#define INDEX_HAMMER6	5
#define INDEX_HAMMER7	6
#define INDEX_HAMMER8	7

#define HAMMER_SCREEN_INTRO	0
#define HAMMER_SCREEN_SUCCESS	1
#define HAMMER_SCREEN_FASTER	2

// The following are offsets into the master hammer bitmap

static int aOffsets[] = {
	  0,   0,
	 74, 182,
	112, 163,
	109, 143,
	 79, 117,
	 51,   4,
	 48,   4,
	 51,   4
};

static BMPDATA bmpdataDblClick[NUM_DBLCLICK_BITMAPS];
static BOOL fClickedFastEnough;
static int iHammer;
static BOOL fUpDirection;
static int SaveScreenIndex;
static RECT rcText;
static PPARA *pparaHammerText;
static HWND hwndReturn, hwndPractice;

/***************************************************************************

    FUNCTION:	InitDblClickLesson

    PURPOSE:	Initialize for the double-click lesson

    COMMENTS:

    MODIFICATION DATES:
	10-Sep-1991 [ralphw]

***************************************************************************/

void _pascal InitDblClickLesson(void)
{
    PSTR psz;
    int cbWidth;

    SetRect(&rcText, PAD_TEXT_LEFT, PAD_TEXT_TOP, PAD_TEXT_LEFT + 200,
	nScreenHeight);
    pparaHammerText = RetrieveTopic(IDH_HAMMER_INTRO, &rcText);

    if (!CreateHelpWindow()) {
	DestroyDblClick();
	return;
    }

    psz = GetStringResource(IDS_RETURN);
    cbWidth = LOWORD(GetTextExtent(hdcDesktop, psz, strlen(psz))) +
	BTN_HORZ_PADDING;

    hwndReturn = CreateWindow("BUTTON", psz, WS_CHILD,
	0, 0, cbWidth, cbBtnHeight, hwndHelp, (HMENU) IDBTN_RETURN,
	hinstApp, NULL);
    hwndPractice = CreateWindow("BUTTON",
	GetStringResource(IDS_KEEP_PRACTICING), WS_CHILD | BS_DEFPUSHBUTTON,
	0, 0, cbWidth, cbBtnHeight, hwndHelp, (HMENU) IDBTN_PRACTICE,
	hinstApp, NULL);

    ShowWindow(hwndHelp, SW_SHOW);
    ShowWindow(hwndClient, SW_HIDE);
    UpdateWindow(hwndHelp);

    SaveScreenIndex = iScreen;
    iScreen = SCREEN_DBL_DOIT;
}

/***************************************************************************

    FUNCTION:	DestroyDblClick

    PURPOSE:	Delete all bitmaps and the help window, restore the client
		window

    COMMENTS:

    MODIFICATION DATES:
	09-Sep-1991 [ralphw]

***************************************************************************/

void _pascal DestroyDblClick(void)
{
    int i;

    if (hwndHelp == NULL)
	return; 	// window was never created

    for (i = 0; i < NUM_DBLCLICK_BITMAPS; i++)
	RemoveObject(&bmpdataDblClick[i].hbmp);

    iScreen = SaveScreenIndex;	// restore current screen index

    DestroyWindow(hwndHelp);
    hwndHelp = NULL;
    ShowWindow(hwndClient, SW_SHOW);
    UpdateWindow(hwndClient);
}

/***************************************************************************

    FUNCTION:	PaintHammerScreen

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	15-Oct-1991 [ralphw]

***************************************************************************/

void _pascal PaintHammerScreen(const PPAINTSTRUCT pps)
{
    int i;

    if (bmpdataDblClick[INDEX_HAMMER1].hbmp == NULL) {
	GetBmpFromTopic(IDH_BMP_HAMMER1, &bmpdataDblClick[INDEX_HAMMER1]);
	OffsetRect(&bmpdataDblClick[INDEX_HAMMER1].rc,
	    HAMMER_LEFT_OFFSET, HAMMER_TOP_OFFSET);

	// Display the first bitmap, then load the rest

	PaintHammerScreen(pps);

	for (i = 1; i < NUM_DBLCLICK_BITMAPS; i++) {
	    GetBmpFromTopic(IDH_BMP_HAMMER1 + i, &bmpdataDblClick[i]);
	    OffsetRect(&bmpdataDblClick[i].rc,
		aOffsets[i * 2] + HAMMER_LEFT_OFFSET,
		aOffsets[(i * 2) + 1] + HAMMER_TOP_OFFSET);
	}

    }

    else {

	// Display the hammer

	BlitToDC(hdcClient, hdcMemory, bmpdataDblClick[INDEX_HAMMER1].hbmp,
	    &bmpdataDblClick[INDEX_HAMMER1].rc);

	/*
	 * Both these functions will return immediately if their
	 * respective rectangles are not in the update rectangle.
	 */

	if (pparaHammerText != NULL) {
	    DrawTextWindowFrame(pps->hdc, &rcText, pps);
	    RedrawParagraphs(pparaHammerText, pps);
	}
    }

    // Update the buttons before drawing any error message

    UpdateWindow(hwndPractice);
    UpdateWindow(hwndReturn);

    if (pparaError != NULL)
	DrawErrorMsg(pps);
}

/***************************************************************************

    FUNCTION:	StartHammer

    PURPOSE:	Start the timer that will animate the hammer

    COMMENTS:
	The hammer speed is determined by the time that elapsed between
	mouse clicks.

    MODIFICATION DATES:
	10-Sep-1991 [ralphw]

***************************************************************************/

void _pascal StartHammer(int TimeBetweenClicks)
{
    SZ szSectionName[100];
    int DefTimeBetweenClicks;

    fHammerDrawing = TRUE;

    // Get Windows' setting for double-click speed

    strcpy(szSectionName, GetStringResource(IDS_WINDOWS_SECTION));
    DefTimeBetweenClicks = GetProfileInt(szSectionName,
	GetStringResource(IDS_DBL_CLICK_SPEED), 400);

    // Set flag based on whether user clicked fast enough or not

    fClickedFastEnough = (TimeBetweenClicks <= DefTimeBetweenClicks);

    iHammer = 2;

    // Start the timer

    fUpDirection = TRUE;
    StartATimer(ID_TIMER_HAMMER, HAMMER_SPEED);
}

/***************************************************************************

    FUNCTION:	MoveHammer

    PURPOSE:	Animate the hammer

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	09-Sep-1991 [ralphw]

***************************************************************************/

void _pascal TimedMoveHammer(void)
{
    if (iHammer >= 0 && iHammer < NUM_DBLCLICK_BITMAPS)
	BlitToDC(hdcClient, hdcMemory,
	    bmpdataDblClick[INDEX_HAMMER1 + iHammer].hbmp,
	    &bmpdataDblClick[INDEX_HAMMER1 + iHammer].rc);

    if (fUpDirection)
	iHammer++;
    else
	iHammer--;

    if (iHammer > 2 && fUpDirection && !fClickedFastEnough)
	fUpDirection = FALSE;
    else if (iHammer < 2 || iHammer >= NUM_DBLCLICK_BITMAPS)
	PostMessage(hwndMaster, WMP_STOP_HAMMER_TIMER, 0, 0);

    if (iHammer == 5 && fClickedFastEnough)
	MessageBeep(-1);
}


/***************************************************************************

    FUNCTION:	 StopHammer

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	15-Oct-1991 [ralphw]

***************************************************************************/

void _pascal StopHammer(void)
{
    RECT rc;

    fHammerDrawing = FALSE;

    StopATimer(ID_TIMER_HAMMER);
    BlitToDC(hdcClient, hdcMemory,
	bmpdataDblClick[INDEX_HAMMER1].hbmp,
	&bmpdataDblClick[INDEX_HAMMER1].rc);

    RemoveHammerText();
    rcText.bottom = nScreenHeight;

    pparaHammerText = RetrieveTopic(
	(fClickedFastEnough ? IDH_HAMMER_SUCCESS : IDH_HAMMER_FASTER),
	&rcText);

    SetWindowText(hwndPractice, GetStringResource(
	(fClickedFastEnough ? IDS_KEEP_PRACTICING : IDS_TRY_AGAIN)));

    rcText.bottom += (cbBtnHeight * 2) + (BTN_VERTICAL_SPACE * 2) +
	BTN_TO_BOTTOM_FRAME;

    CopyRect(&rc, &rcText);
    AddFrameToRect(&rc, INCLUDE_SHADOW);
    InvalidateRect(hwndHelp, &rc, FALSE);

    // Center the button at the bottom of the text window

    GetClientRect(hwndReturn, &rc);

    MoveWindow(hwndPractice,
	rcText.left + BTN_SPACE_FROM_LEFT,
	rcText.bottom - (2 * cbBtnHeight) -
	    BTN_VERTICAL_SPACE - (BTN_TO_BOTTOM_FRAME - nStandardCharHeight),
	rc.right, rc.bottom, FALSE);

    MoveWindow(hwndReturn,
	rcText.left + BTN_SPACE_FROM_LEFT,
	rcText.bottom - cbBtnHeight -
	    (BTN_TO_BOTTOM_FRAME - nStandardCharHeight),
	rc.right, rc.bottom, FALSE);

    ShowWindow(hwndReturn, SW_NORMAL);
    ShowWindow(hwndPractice, SW_NORMAL);
    UpdateWindow(hwndPractice);
    UpdateWindow(hwndReturn);
}


/***************************************************************************

    FUNCTION:	RemoveHammerText

    PURPOSE:	Hide buttons and remove text

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	16-Oct-1991 [ralphw]

***************************************************************************/

void _pascal RemoveHammerText(void)
{
    RECT rc;
    HDC hdc;

    ShowWindow(hwndReturn, SW_HIDE);
    ShowWindow(hwndPractice, SW_HIDE);

    CopyRect(&rc, &rcText);		// get a local copy of the text box

    // Expand our local copy

    AddFrameToRect(&rc, INCLUDE_SHADOW);

    hdc = GetDC(hwndHelp);
    FillRect(hdc, &rc, hbrWhite);
    ReleaseDC(hwndHelp, hdc);

    LocalFree((HLOCAL) pparaHammerText);
    pparaHammerText = NULL;
    InvalidateRect(hwndHelp, &rcText, TRUE);
}


/***************************************************************************

    FUNCTION:	DrawDownClick

    PURPOSE:	Draw the bitmap with the base depressed

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	16-Oct-1991 [ralphw]

***************************************************************************/

void _pascal DrawDownClick(void)
{
    BlitToDC(hdcClient, hdcMemory, bmpdataDblClick[INDEX_HAMMER2].hbmp,
	&bmpdataDblClick[INDEX_HAMMER2].rc);
}


/***************************************************************************

    FUNCTION:	DrawUpClick

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	23-Oct-1991 [ralphw]

***************************************************************************/

void _pascal DrawUpClick(void)
{
    BlitToDC(hdcClient, hdcMemory, bmpdataDblClick[INDEX_HAMMER1].hbmp,
	&bmpdataDblClick[INDEX_HAMMER1].rc);
}
