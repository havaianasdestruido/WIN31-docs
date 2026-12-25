/****************************************************************************

    MODULE:	mutil.c

    PURPOSE:	Contains various 'helper' functions for the mouse portion of
		the tutorial

    COMMENTS:
	This module is NOT compiled with -Gw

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

#define OEMRESOURCE	// Include OBM_ constants

#define STRICT

#include <windows.h>
#include "header.h"
#include "help.h"
#include "defines.h"
#include "screen.h"
#include "text.h"

#define MOVE_WINDOW_DELAY	100 // milliseconds between window movements

/***************************************************************************

    FUNCTION:	StartAnimateMoveWindow

    PURPOSE:	Animates the movement of a window from its current
		position to the specified destination rectangle.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	15-Jun-1991 [ralphw]

***************************************************************************/

void _pascal StartAnimateMoveWindow(HWND hwnd, const PRECT prectDest)
{
    UINT index;

    for (index = 0; index < NUM_DRAG_WINDOWS; index++) {
	if (ahwndMoving[index] == NULL)
	    break;
    }

    wassert(index < NUM_DRAG_WINDOWS);

    GetWindowRect(hwnd, &arcSrc[index]);

    memcpy(&arcDest[index], prectDest, sizeof(RECT));
    ahwndMoving[index] = hwnd;

    if (lpfnTimerMove == NULL)
	lpfnTimerMove = (FARPROC) MakeProcInstance(
	    (FARPROC) AnimateMoveWindow, hinstApp);

    SetTimer(hwnd, index, MOVE_WINDOW_DELAY, lpfnTimerMove);
}

/***************************************************************************

    FUNCTION:	GetDataIndex

    PURPOSE:	Given a window handle, determine the index to the data for it

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	01-Jul-1991 [ralphw]

***************************************************************************/

UINT _pascal GetDataIndex(HWND hwnd)
{
    UINT i;

    for (i = 0; i < NUM_DRAG_WINDOWS; i++)
	if (ahwndDrag[i] == hwnd)
	    return i;

    return INVALID_INDEX;	// no window handle has been defined yet
}

/***************************************************************************

    FUNCTION:	CreateMouseEndButtons

    PURPOSE:	Creates the buttons used at the end of the Mouse Tutorial

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	05-Sep-1991 [ralphw]

***************************************************************************/

void _pascal CreateMouseEndButtons(void)
{
    int i;

    for (i = 0; i < NUM_MOUSE_EXIT_BUTTONS; i++) {
	ahwndMseEndButtons[i] =
	    CreateWindow("BUTTON", txtZeroLength,
	    WS_CHILD | ((i == 0) ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON),
	    rcMainText.left,
	    rcMainText.bottom + nStandardCharHeight + 30 +
		(i * (cbBtnHeight * 2)),
	    cbBtnHeight, cbBtnHeight,
	    hwndClient, (HMENU) (IDBTN_GO_ON + i), hinstApp, NULL);
	ShowWindow(ahwndMseEndButtons[i], SW_SHOW);
	UpdateWindow(ahwndMseEndButtons[i]);
    }
}


/***************************************************************************

    FUNCTION:	 DestroyMouseEndButtons

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	05-Sep-1991 [ralphw]

***************************************************************************/

void _pascal DestroyMouseEndButtons(void)
{
    int i;

    for (i = 0; i < NUM_MOUSE_EXIT_BUTTONS; i++) {
	DestroyWindow(ahwndMseEndButtons[i]);
	ahwndMseEndButtons[i] = NULL;
    }
}

/***************************************************************************

    FUNCTION:	TimedToggleBitmaps

    PURPOSE:	Toggle between two bitmaps

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	02-Sep-1991 [ralphw]

***************************************************************************/

int cToggle;

void _pascal TimedToggleBitmaps(void)
{
    static int i;

    if (cToggle == -1) {
	i = 0;
	cToggle = 0;
    }

    if (i == 1)
	i = 0;
    else
	i = 1;

    /*
     * Probably not necessary, but if killing the timer doesn't stop this
     * instantly, then the bitmaps will be deleted, and we will be trying
     * to blit a null handle.
     */

    if (bmpdata[0].hbmp == NULL || bmpdata[1].hbmp == NULL) {
	i = 0;
	return;
    }

    BlitToDC(hdcClient, hdcMemory, bmpdata[i].hbmp, &bmpdata[i].rc);

    if (iScreen == SCREEN_DBL_DOIT) {

	// Slow the timer down after the second click.

	if (++cToggle == 4) {
	    StartATimer(ID_TIMER_TOGGLE_BITMAPS, 1000);
	    cToggle = 4;	// because StartATimer reset it to -1
	}

	else if (cToggle == 5) {
	    StartATimer(ID_TIMER_TOGGLE_BITMAPS, TOGGLE_SPEED);
	    cToggle = 1;
	}
    }
}


/***************************************************************************

    FUNCTION:	TimedAnimateBitmap

    PURPOSE:	Animate mouse-hand bitmap and pointer

    RETURNS:

    COMMENTS:
	Offsets must not exceed MAX_POINTER_OFFSET

    MODIFICATION DATES:
	30-Jun-1991 [ralphw]

***************************************************************************/

static int aOffsets[] = {

	3, 3,
	3, 3,
	3, 3,
	3, 3,
	3, 3,
	3, 3,
	3, 3,

	-3, -3,
	-3, -3,
	-3, -3,
	-3, -3,
	-3, -3,
	-3, -3,
	-3, -3,

	 0, 0	    // used to indicate last offset
};

static UINT wOffsetPos;

void _pascal TimedAnimateBitmap(void)
{
    RECT rc;

    // Freeze when an error/query is being displayed

    if (pparaError != NULL)
	return;

    if (fKillAnimatePointer) {
	StopATimer(ID_TIMER_ANIMATE);
	wOffsetPos = 0;
	while (bmpdata[0].hbmp != NULL)
	    PopBitmaps();
	return;
    }

    // Erase the area that is about to be uncovered

    CopyRect(&rc, &bmpdata[1].rc);
    if (aOffsets[wOffsetPos] > 0) {
	rc.right = rc.left + aOffsets[wOffsetPos];
	rc.bottom = nClientHeight;
	if (rc.right > nClientWidth)
	    rc.right = nClientWidth;
//	ClientRcToDesktopRc(&rc);
	FillRect(hdcClient, &rc, hbrMousePad);
	CopyRect(&rc, &bmpdata[1].rc);
    }

    if (aOffsets[wOffsetPos + 1] > 0) {
	rc.bottom = rc.top + aOffsets[wOffsetPos + 1];
	if (rc.right > nClientWidth)
	    rc.right = nClientWidth;
	if (rc.bottom > nClientHeight)
	    rc.bottom = nClientHeight;
//	ClientRcToDesktopRc(&rc);
	FillRect(hdcClient, &rc, hbrMousePad);
    }

    // Update the bitmap in its new position

    MoveAndDisplayBitmap(1, aOffsets[wOffsetPos], aOffsets[wOffsetPos + 1]);

    // Erase the current mouse pointer, and draw it in its new position

    FillRect(hdcClient, &rcArrow, hbrWhite);
    OffsetRect(&rcArrow, 0, aOffsets[wOffsetPos + 1] * 5);
    DrawIcon(hdcClient, rcArrow.left, rcArrow.top,
	(HICON) hcurArrow);

    UpdateWindow(hwndClient);

    wOffsetPos += 2;
    if (aOffsets[wOffsetPos] == 0 && aOffsets[wOffsetPos + 1] == 0)
	wOffsetPos = 0;
}

/***************************************************************************

    FUNCTION:	MergeInBitmap

    PURPOSE:	Slowly undisolve the bitmap onto the screen

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	16-Dec-1991 [ralphw]

***************************************************************************/

#define SCANS_PER_BLIT	100

int _cdecl rand(void);

static void _pascal doNothing(void) { }

void _pascal MergeInBitmap(void)
{
    HBITMAP hbmpOldMemory;
    int width, height, i, y, j;
    BOOL fFullScreen = (iScreen == SCREEN_DBL_DOIT);
    PBYTE afScanShown;
    HPEN hpenWhite, hpenOld;
    RECT rcText;

    CopyRect(&rcText, &rcMainText);	// get a local copy of the rectangle

    // Expand our local copy

    AddFrameToRect(&rcText, INCLUDE_SHADOW);

    /*
     * Rectangle now matches exactly the dimensions of the frame, however,
     * on a 256-color driver under build 54, the left part of the frame
     * doesn't get redrawn unless we decrement the rectangle by one.
     */

    rcText.left--;

    if (bmpdata[0].rc.left + RECT_WIDTH(bmpdata[0].rc) > nClientWidth)
	width = nClientWidth - RECT_WIDTH(bmpdata[0].rc);
    else
	width = RECT_WIDTH(bmpdata[0].rc);

    if (iScreen == SCREEN_DBL_INTRO || iScreen == SCREEN_WIN_SECTION_INTRO)
	height = SRC_MAIN_GROUP_TOP + ICON_WIDTH_HEIGHT +
	    nStandardCharHeight + ICON_TO_TEXT_SPACE;
    else
	height = PROGMAN_BOTTOM + 5;

    if (iScreen == SCREEN_DBL_INTRO || iScreen == SCREEN_CLICK_INTRO) {

	// Create a bitmap large enough to save the screen we're dissolving
	// out

	if ((bpdSaveScreen.hbmp = CreateBitmap(width, height,
		(BYTE) GetDeviceCaps(hdcClient, PLANES),
		(BYTE) GetDeviceCaps(hdcClient, BITSPIXEL),
		NULL)) == NULL) {
#ifdef PRIVATE
	    sprintf(szErrorBuf, "\n\tWidth: %d\tHeight %d\n", width, height);
	    AssertErrorReport(szErrorBuf, __LINE__, __FILE__);
#else
	    wErrorReport(IDS_INSUFFICIENT_MEMORY);
#endif
	    return;
	}

	// Blit the window into the bitmap

	hbmpOldMemory = SelectObject(hdcMemory, bpdSaveScreen.hbmp);
	wassert(hbmpOldMemory != NULL);
	BitBlt(hdcMemory, 0, 0, width, height, hdcClient,
	    bmpdata[0].rc.left, 0, SRCCOPY);
	SelectObject(hdcMemory, hbmpOldMemory);
	SetRectUsingWidths(&bpdSaveScreen.rc, bmpdata[0].rc.left,
	    0, width, height);
    }

    afScanShown = (PBYTE) LocalAlloc(LPTR, height);
    hbmpOldMemory = SelectObject(hdcMemory, bmpdata[0].hbmp);
    hpenWhite = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
    hpenOld = SelectObject(hdcDesktop, hpenWhite);

    for (j = 0; j < height; j++) {
	do
	    y = rand() & 0x1ff;
	while (y > height || afScanShown[y]);

	afScanShown[y] = TRUE;

	if (y >= bmpdata[0].rc.top && y <= bmpdata[0].rc.bottom) {
	    BitBlt(hdcDesktop, bmpdata[0].rc.left + offXDesktop,
		y + offYDesktop, width, 1, hdcMemory, 0, y - bmpdata[0].rc.top,
		SRCCOPY);
	    if (y >= rcText.top && y <= rcText.bottom) {
		MoveTo(hdcDesktop, rcText.left + offXDesktop, y + offYDesktop);
		LineTo(hdcDesktop, rcText.right + offXDesktop, y + offYDesktop);
	    }
	}
	else {
	    MoveTo(hdcDesktop, offXDesktop, y + offYDesktop);
	    LineTo(hdcDesktop, offXDesktop + nScreenWidth, y + offYDesktop);
	}

	// Slow it down a bit on 486 machines. We have to call a function,
	// or C 6.00 would optimize the loop out of existance.

	if (f486) {
	    for(i = 0; i < 1000; i++)
		doNothing();
	}
    }

    // Now display the complete bitmap

    BitBlt(hdcDesktop, bmpdata[0].rc.left + offXDesktop,
	bmpdata[0].rc.top + offYDesktop, width, RECT_HEIGHT(bmpdata[0].rc),
	hdcMemory, 0, 0, SRCCOPY);

    SelectObject(hdcMemory, hbmpOldMemory);
    SelectObject(hdcDesktop, hpenOld);
    LocalFree((HLOCAL) afScanShown);
    REMOVEOBJECT(&hpenWhite);
}

/***************************************************************************

    FUNCTION:	FadeOutScreen

    PURPOSE:	Fade out the entire screen by drawing white horizontal
		lines at randome vertical intervals

    PARAMETERS:
	void

    RETURNS:	None

    COMMENTS:

    MODIFICATION DATES:
	27-Jan-1992 [ralphw]

***************************************************************************/

void _pascal FadeOutScreen(void)
{
    PBYTE afScanShown = (PBYTE) LocalAlloc(LPTR, nClientHeight);
    int   i, j, y;
    HPEN  hpenWhite, hpenOld;

    hpenWhite = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
    hpenOld = SelectObject(hdcDesktop, hpenWhite);

    for (j = 0; j < nClientHeight - 1; j++) {
	do
	    y = rand() & 0x1ff;
	while (y > nClientHeight - 1 || afScanShown[y]);

	afScanShown[y] = TRUE;

	MoveTo(hdcDesktop, offXDesktop, y + offYDesktop);
	LineTo(hdcDesktop, offXDesktop + nScreenWidth, y + offYDesktop);

	// Slow it down a bit on 486 machines. We have to call a function,
	// or C 6.00 would optimize the loop out of existance.

	if (f486) {
	    for(i = 0; i < 1000; i++)
		doNothing();
	}
    }

    SelectObject(hdcDesktop, hpenOld);
    LocalFree((HLOCAL) afScanShown);
    REMOVEOBJECT(&hpenWhite);
}


/***************************************************************************

    FUNCTION:	FadeOutText

    PURPOSE:	Used in the beginning of the tutorial to remove only the
		text (which doesn't have a text frame).

    PARAMETERS:
	void

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	31-Jan-1992 [ralphw]

***************************************************************************/

void _pascal FadeOutText(void)
{
    PBYTE afScanShown = (PBYTE) LocalAlloc(LPTR, nClientHeight);
    int   i, j, y;
    HPEN  hpenWhite, hpenOld;

    hpenWhite = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
    hpenOld = SelectObject(hdcDesktop, hpenWhite);

    for (j = rcMainText.top; j < rcMainText.bottom; j++) {
	do
	    y = rand() & 0x1ff;
	while (y > nClientHeight - 1 || afScanShown[y]);

	afScanShown[y] = TRUE;

	MoveTo(hdcDesktop, rcMainText.left + offXDesktop, y + offYDesktop);
	LineTo(hdcDesktop, rcMainText.right + offXDesktop, y + offYDesktop);

	// Slow it down a bit on 486 machines. We have to call a function,
	// or C 6.00 would optimize the loop out of existance.

	if (f486) {
	    for(i = 0; i < 1000; i++)
		doNothing();
	}
    }

    SelectObject(hdcDesktop, hpenOld);
    LocalFree((HLOCAL) afScanShown);
    REMOVEOBJECT(&hpenWhite);
}

/***************************************************************************

    FUNCTION:	DrawMousePad

    PURPOSE:	Draw the "mouse pad"

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	23-Jan-1992 [ralphw]

***************************************************************************/

static POINT aptsPad[] = {
    280, -1,
    314, 223,
    318, 220,
    -1,  220,
    -1, -1
};

void _pascal DrawMousePad(const PAINTSTRUCT *pps)
{
    HBRUSH hbrushOld;
    RECT   rc;

    if (iScreen == SCREEN_CONNECT_DOTS) {
	SetRect(&rc, 306, 104, 582, 312);
	FillRect(pps->hdc, &rc, hbrMousePad);
    }
    else {
	aptsPad[0].y = nScreenHeight + 1;
	aptsPad[3].x = nScreenWidth + 1;
	aptsPad[4].y = nScreenHeight + 1;
	aptsPad[4].x = nScreenWidth + 1;

	hbrushOld = SelectObject(pps->hdc,
	    (iScreen > SCREEN_MOUSE_INTRO3 ?
	    hbrMousePad : hbrWhite));
	Polygon(pps->hdc, aptsPad, 5);
	SelectObject(pps->hdc, hbrushOld);
    }
}


/***************************************************************************

    FUNCTION:	InvalidateMousePad

    PURPOSE:	Invalidate the area occupied by the mouse pad

    RETURNS:

    COMMENTS:
	Does not force a redraw of the background

    MODIFICATION DATES:
	23-Jan-1992 [ralphw]

***************************************************************************/

void _pascal InvalidateMousePad(void)
{
    RECT rc;

    SetRect(&rc, aptsPad[0].x, aptsPad[2].y, nClientWidth, nClientHeight);
    InvalidateRect(hwndClient, &rc, FALSE);
}

#if 0

This function does not work correctly on an 8514 monitor.

/***************************************************************************

    FUNCTION:	ChangeMouHandBackground

    PURPOSE:	Fill in the background of the bitmap with the mouse pad color

    PARAMETERS:
	index	offset to which bitmap has the mouse/hand

    RETURNS:	None

    COMMENTS:

    MODIFICATION DATES:
	23-Jan-1992 [ralphw]

***************************************************************************/

void _pascal ChangeMouHandBackground(UINT index)
{
    HBITMAP hbmpOld;
    HBRUSH hbrushOld;

    hbmpOld = SelectObject(hdcMemory, bmpdata[index].hbmp);
    hbrushOld = SelectObject(hdcMemory, CreateSolidBrush(RGB(0, 128, 128)));
    ExtFloodFill(hdcMemory, 1, 1, RGB(255, 255, 255), FLOODFILLSURFACE);
    ExtFloodFill(hdcMemory, 5, RECT_HEIGHT(bmpdata[index].rc) - 5,
	RGB(255, 255, 255), FLOODFILLSURFACE);
    ExtFloodFill(hdcMemory, RECT_WIDTH(bmpdata[index].rc) - 1, 1,
	RGB(255, 255, 255), FLOODFILLSURFACE);
    SelectObject(hdcMemory, hbmpOld);
    SelectObject(hdcMemory, hbrushOld);
}

#endif

/***************************************************************************

    FUNCTION:	StartDragDemo

    PURPOSE:	Starts the drag demo in the mouse section

    PARAMETERS:
	void

    RETURNS:	None

    COMMENTS:

    MODIFICATION DATES:
	13-Jan-1992 [ralphw]

***************************************************************************/

void _pascal StartDragDemo(void)
{
    HBITMAP hbmpOldMemory, hbmpOldTmp;
    HDC     hdcMemTmp;
    int     i;

    fShowCursor = FALSE;
    SetCursor(NULL);
    fDrawMousePad = TRUE;

    GetPreloadedBitmap(IDH_BMP_MONITOR);

    if ((hdcMemTmp = CreateCompatibleDC(hdcMemory)) == NULL) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return;
    }

    hbmpOldMemory = SelectObject(hdcMemory, bmpdata[0].hbmp);
    hbmpOldTmp = SelectObject(hdcMemTmp,
	dragdata[ID_DRAG_ACC_GROUP].hbmpDither);

    // Add the Accessories group

    BitBlt(hdcMemory, DITHER_LEFT_ACC_GROUP, DITHER_TOP_GROUP,
	dragdata[ID_DRAG_ACC_GROUP].widthWindow,
	dragdata[ID_DRAG_ACC_GROUP].heightWindow, hdcMemTmp,
	0, 0, (DWORD) SRCCOPY);

    // Add the Main group

    SelectObject(hdcMemTmp, dragdata[ID_DRAG_MAIN_GROUP].hbmpDither);
    BitBlt(hdcMemory, DITHER_LEFT_MAIN_GROUP, DITHER_TOP_GROUP,
	dragdata[ID_DRAG_ACC_GROUP].widthWindow,
	dragdata[ID_DRAG_ACC_GROUP].heightWindow, hdcMemTmp,
	0, 0, (DWORD) SRCCOPY);

    PushBitmaps();
    GetBmpFromTopic(IDH_BMP_SOLID_PAD, &bmpdata[0]);

    OffsetRect(&bmpdata[0].rc, PROGMAN_LEFT + 46, PROGMAN_TOP + 118 +
	(SOLID_TOP_GROUP - DITHER_TOP_GROUP));

    PushBitmaps();

    if ((bmpdata[0].hbmp = CreateBitmap(
	    dragdata[ID_DRAG_MAIN_GROUP].widthWindow,
	    dragdata[ID_DRAG_MAIN_GROUP].heightWindow,
	    (BYTE) GetDeviceCaps(hdcClient, PLANES),
	    (BYTE) GetDeviceCaps(hdcClient, BITSPIXEL),
	    NULL)) == NULL) {
	wassert(bmpdata[0].hbmp != NULL);
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
	return;
    }

    // Create a bitmap of the Main group

    SelectObject(hdcMemTmp, dragdata[ID_DRAG_MAIN_GROUP].hbmpWindow);
    SelectObject(hdcMemory, bmpdata[0].hbmp);
    bmpdata[0].rc.right = dragdata[ID_DRAG_MAIN_GROUP].widthWindow;
    bmpdata[0].rc.bottom = dragdata[ID_DRAG_MAIN_GROUP].heightWindow;
    BitBlt(hdcMemory, 0, 0, bmpdata[0].rc.right,
	bmpdata[0].rc.bottom, hdcMemTmp, 0, 0, (DWORD) SRCCOPY);

    OffsetRect(&bmpdata[0].rc, DITHER_LEFT_MAIN_GROUP, SOLID_TOP_GROUP);

    PushBitmaps();

    if ((bmpdata[0].hbmp = CreateBitmap(
	    dragdata[ID_DRAG_ACC_GROUP].widthWindow,
	    dragdata[ID_DRAG_ACC_GROUP].heightWindow,
	    (BYTE) GetDeviceCaps(hdcClient, PLANES),
	    (BYTE) GetDeviceCaps(hdcClient, BITSPIXEL),
	    NULL)) == NULL) {
	wassert(bmpdata[0].hbmp != NULL);
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
	return;
    }

    SelectObject(hdcMemTmp, dragdata[ID_DRAG_ACC_GROUP].hbmpWindow);
    SelectObject(hdcMemory, bmpdata[0].hbmp);
    bmpdata[0].rc.right = dragdata[ID_DRAG_ACC_GROUP].widthWindow;
    bmpdata[0].rc.bottom = dragdata[ID_DRAG_ACC_GROUP].heightWindow;
    BitBlt(hdcMemory, 0, 0, bmpdata[0].rc.right,
	bmpdata[0].rc.bottom, hdcMemTmp, 0, 0, (DWORD) SRCCOPY);

    OffsetRect(&bmpdata[0].rc, DITHER_LEFT_ACC_GROUP, SOLID_TOP_GROUP);

    SelectObject(hdcMemory, hbmpOldMemory);
    SelectObject(hdcMemTmp, hbmpOldTmp);
    DeleteDC(hdcMemTmp);

    rcMainText.left = 400;
    rcMainText.right = 600;
    rcMainText.bottom = nClientHeight;
    pparaMaster = RetrieveTopic(IDH_DRAG_DEMO, &rcMainText);

    // Find the last paragraph

    for (i = 0; pparaMaster[i] != NULL; i++);
    i--;

    // Fixed padding on bottom of 21 pels

    rcMainText.bottom = pparaMaster[i]->rc.bottom + 18;

    FadeOutScreen();
    InvalidateRect(hwndClient, NULL, FALSE);
    idPreloadBitmap = IDH_BMP_FINGER;
}

/***************************************************************************

    FUNCTION:	MoveAndDisplayBitmap

    PURPOSE:	Move and display one of the bitmaps in the bmpdata stack

    PARAMETERS:
	index	-- index into the bmpdata stack
	offX	-- horizontal offset to move the bitmap
	offY	-- vertical offset to move the bitmap

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	28-Jan-1992 [ralphw]

***************************************************************************/

void _pascal MoveAndDisplayBitmap(int index, int offX, int offY)
{
    OffsetRect(&bmpdata[index].rc, offX, offY);
    BlitToDC(hdcClient, hdcMemory, bmpdata[index].hbmp, &bmpdata[index].rc);
}
