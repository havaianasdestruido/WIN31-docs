/****************************************************************************

    MODULE:	drag.c

    COMMENTS:	Contains various functions for handling the drag windows

****************************************************************************/

/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOMM
#define NOCTLMGR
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
#define NORESOURCE
#define NOSCROLL
#define NOSOUND
#define NOSYSCOMMANDS
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH
#define NOWINOFFSETS

/* End AddDef created defines */

#define OEMRESOURCE

#define STRICT

#include <windows.h>
#include "header.h"
// #include "text.h"
#include "screen.h"
#include "defines.h"
// #include "help.h"

#define ICON_TEXT_SEP	 4	// separation between icon and text

#define CLR_CAPTION	(RGB(0, 0, 128))	// Windows 3.1 default
#define CLR_MENU	(RGB(255, 255, 255))	// Windows 3.1 default

static BOOL fClassCreated;
static SZ txtDragClassName[] = "dragchild";

static BOOL _pascal NEAR InitDragData(UINT index, HBITMAP hbmp,
    UINT uSrcLeft, UINT uSrcTop, UINT uDstLeft, UINT uDstTop);
static HBITMAP _pascal NEAR CreateGroupBmp(UINT idTitle);

/***************************************************************************

    FUNCTION:	DestroyDragWindows

    PURPOSE:	Destroy all drag windows, and delete all objects related
		to the drag windows

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	07-Jun-1991 [ralphw]
	15-Jun-1991 [ralphw]
	    Don't delete system objects -- SDK docs need to be VERY clear
	    as to what should and should not be deleted.
	24-Aug-1991 [ralphw]
	    Unregister the drag window class when the drag windows are
	    destroyed.

***************************************************************************/

void _pascal DestroyDragWindows(void)
{
    int i;

    for (i = 0; i < NUM_DRAG_WINDOWS && ahwndDrag[i] != NULL; i++) {
	DestroyWindow(ahwndDrag[i]);
	REMOVEOBJECT(&dragdata[i].hbmpDither);
	REMOVEOBJECT(&dragdata[i].hbmpWindow);
	lmemset(&dragdata[i], 0, sizeof(DRAGWINDOWDATA));
	ahwndDrag[i] = NULL;
    }

    if (fClassCreated) {
	UnregisterClass(txtDragClassName, hinstApp);
	fClassCreated = FALSE;
    }
}

/***************************************************************************

    FUNCTION:	CreateDragWindows

    PURPOSE:	Create all the child drag windows

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	03-Jun-1991 [ralphw]
	    Created
	24-Aug-1991 [ralphw]
	    Create the drag window class here rather then in init.c

***************************************************************************/

BOOL _pascal CreateDragWindows(void)
{
    RECT     rc;
    HBITMAP  hbmpReduce;
    BITMAP   bitmap;
    HBITMAP  hbmp;
    WNDCLASS wc;

    if (ahwndDrag[0] != NULL)
	return TRUE;	     // they've already been created

    wc.lpfnWndProc = DragWndProc;
    wc.lpszClassName = txtDragClassName;

    wc.style = CS_DBLCLKS;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 4;
    wc.hInstance = hinstApp;
    wc.hIcon = NULL;
    wc.hCursor = NULL;
    wc.hbrBackground = NULL;
    wc.lpszMenuName = NULL;

    if (!RegisterClass(&wc)) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    fClassCreated = TRUE;

    cWrongButtonClicks = 0;

    GetObject(hbmpUpArrow, sizeof(bitmap), (LPSTR) &bitmap);

    GetWindowRect(hwndClient, &rc);    // get the parent's dimensions

    hbmpReduce = LoadBitmap(NULL, (LPSTR) OBM_REDUCE);
    GetObject(hbmpReduce, sizeof(bmpReduce), (LPSTR) &bmpReduce);

    /*
	InitDragData parameters:

	    id
	    bitmap
	    Source Left
	    Source Top
	    Dest   Left
	    Dest   Top

    */

    InitDragData(ID_DRAG_CLOSE, LoadBitmap(NULL, (LPSTR) OBM_CLOSE),
	SRC_CLOSE_LEFT, SRC_CLOSE_TOP, PROGMAN_LEFT, PROGMAN_TOP);

    dragdata[ID_DRAG_TITLE].widthWindow =
	RECT_WIDTH(rcProgman) - (3 * bmpReduce.bmWidth) + 1;
    if (f8514)
	dragdata[ID_DRAG_TITLE].widthWindow -= 2;
    dragdata[ID_DRAG_TITLE].heightWindow =
	dragdata[ID_DRAG_CLOSE].heightWindow;

    InitDragData(ID_DRAG_TITLE, NULL, SRC_TITLE_LEFT, SRC_TITLE_TOP,

	// Note that the left border overlaps button's right border

	(dragdata[ID_DRAG_CLOSE].rclDest.left +
	    dragdata[ID_DRAG_CLOSE].widthWindow) - 1,
	PROGMAN_TOP);

    InitDragData(ID_DRAG_REDUCE, hbmpReduce, SRC_MIN_LEFT, SRC_MIN_TOP,
	(dragdata[ID_DRAG_TITLE].rclDest.left +
	    dragdata[ID_DRAG_TITLE].widthWindow) - 2,
	PROGMAN_TOP);

    InitDragData(ID_DRAG_ZOOM, LoadBitmap(NULL, (LPSTR) OBM_ZOOM),
	SRC_MAX_LEFT, SRC_MAX_TOP,
	(dragdata[ID_DRAG_REDUCE].rclDest.left +
	    dragdata[ID_DRAG_REDUCE].widthWindow) - 2,
	PROGMAN_TOP);

    dragdata[ID_DRAG_MENU].widthWindow =
	RECT_WIDTH(rcProgman);
    dragdata[ID_DRAG_MENU].heightWindow = bitmap.bmHeight + 2;

    InitDragData(ID_DRAG_MENU, NULL, SRC_MENU_LEFT, SRC_MENU_TOP,
	PROGMAN_LEFT, dragdata[ID_DRAG_CLOSE].rclDest.bottom - 1);

    if ((hbmp = CreateGroupBmp(IDS_ACC_GROUP_TITLE)) == NULL)
	return FALSE;
    GetObject(hbmp, sizeof(bitmap), (LPSTR) &bitmap);

    dragdata[ID_DRAG_ACC_GROUP].widthWindow = bitmap.bmWidth;
    dragdata[ID_DRAG_ACC_GROUP].heightWindow = bitmap.bmHeight;

    InitDragData(ID_DRAG_ACC_GROUP, hbmp, SRC_ACC_GROUP_LEFT,
	SRC_ACC_GROUP_TOP, PROGMAN_LEFT + rcAccIcon.left,
	PROGMAN_TOP + GROUP_ICON_TOP + uCaptionHeight * 2);

    if ((hbmp = CreateGroupBmp(IDS_MAIN_GROUP_TITLE)) == NULL)
	return FALSE;

    GetObject(hbmp, sizeof(bitmap), (LPSTR) &bitmap);
    dragdata[ID_DRAG_MAIN_GROUP].widthWindow = bitmap.bmWidth;
    dragdata[ID_DRAG_MAIN_GROUP].heightWindow = bitmap.bmHeight;

    InitDragData(ID_DRAG_MAIN_GROUP, hbmp, SRC_MAIN_GROUP_LEFT,
	SRC_MAIN_GROUP_TOP, PROGMAN_LEFT + rcMainIcon.left,
	PROGMAN_TOP + GROUP_ICON_TOP + uCaptionHeight * 2);

    return TRUE;
}

/***************************************************************************

    FUNCTION:	InitDragData

    PURPOSE:	Initialize child drag window

    RETURNS:

    COMMENTS:
	Contains all code necessary to load the window's bitmap, create the
	window, and fill in the window's data structure (DRAGWINDOWDATA).

    MODIFICATION DATES:
	03-Jun-1991 [ralphw]
	    Created

***************************************************************************/

static BOOL _pascal NEAR InitDragData(UINT index, HBITMAP hbmp,
    UINT uSrcLeft, UINT uSrcTop, UINT uDstLeft, UINT uDstTop)
{
    BITMAP  bitmap;
    HWND    hwnd;
    HBITMAP hbmpOld, hbmpTmp;
    HDC     hdcMemTmp;
    RECT    rc;
    HBRUSH  hbrush;

    /*
     * If we are not using a bitmap, then the width and height of the
     * window must already be set in the dragdata structure.
     */

    if (hbmp != NULL) {
	if (GetObject(hbmp, sizeof(bitmap), (LPSTR) &bitmap) == 0) {
	    wErrorReport(IDS_FATAL_ERROR);
	    return FALSE;
	}
	if (index != ID_DRAG_ACC_GROUP && index != ID_DRAG_MAIN_GROUP) {
	    bitmap.bmWidth += 2;
	    bitmap.bmHeight += 2;
	}
    }

    else {

	/*
	 * The rest of the function assumes that the bitmap width and
	 * height have been set.
	 */

	bitmap.bmWidth = dragdata[index].widthWindow;
	bitmap.bmHeight = dragdata[index].heightWindow;
    }

    /*
     * The system bitmap for the Close icon contains not one, but two
     * bitmaps -- side by side. We don't want all of it, we just want
     * the square -- so we set the width equal to the height.
     */

    if (index == ID_DRAG_CLOSE)
	bitmap.bmWidth = bitmap.bmHeight;

    /*
     * Create our child window using the bitmap dimensions for its height
     * and width
     */

    hwnd = CreateWindow(txtDragClassName, txtZeroLength,
	WS_CHILD | WS_CLIPSIBLINGS, uSrcLeft, uSrcTop, bitmap.bmWidth,
	bitmap.bmHeight, hwndClient, NULL, hinstApp, NULL);

    if (hwnd == NULL) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    dragdata[index].widthWindow = bitmap.bmWidth;
    dragdata[index].heightWindow = bitmap.bmHeight;
    GetWindowRect(hwnd, &dragdata[index].rclStart);
    if (index == ID_DRAG_ACC_GROUP || index == ID_DRAG_MAIN_GROUP) {
//	dragdata[index].rclStart.top -= bitmap.bmHeight;
//	dragdata[index].rclStart.bottom -= bitmap.bmHeight;
    }
    SetRectUsingWidths(&dragdata[index].rclDest, uDstLeft, uDstTop,
	bitmap.bmWidth, bitmap.bmHeight);
    ahwndDrag[index] = hwnd;

    /*
     * For the single-clicking lesson, we start the windows in their
     * final destination.
     */

    if (iLesson == LESSON_SINGLE_CLICK) {
	MoveWindow(hwnd, dragdata[index].rclDest.left,
	    dragdata[index].rclDest.top,
	    dragdata[index].widthWindow,
	    dragdata[index].heightWindow, FALSE);
    }
    else {
	MoveWindow(hwnd, dragdata[index].rclStart.left,
	    dragdata[index].rclStart.top,
	    dragdata[index].widthWindow,
	    dragdata[index].heightWindow, FALSE);
    }

    cOutOfPlace++;	// number of windows out of place

    dragdata[index].fInPlace = FALSE;

    /*
     * When we animate the window via the timer message, drawing
     * functions generally do not keep up, and you end up with only
     * pieces of the window being drawn before the next timer interupt
     * moves the window. We avoid this by creating a bitmap that
     * contains the entire window, with all drawing functions and bitmaps
     * already drawn/copied to the window's bitmap. The price for this
     * is a bit of memory (roughly 10K total for all drag window bitmaps)
     * and the gain is smooth movement, and greater drawing speed since
     * all we have to do is blit the bitmap to the screen.
     */

    if ((hdcMemTmp = CreateCompatibleDC(hdcMemory)) == NULL) {
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
	return FALSE;
    }

    // Load any old color bitmap, just to get the color information

    hbmpOld = SelectObject(hdcMemory, hbmpUpArrow);

    if (index == ID_DRAG_ACC_GROUP || index == ID_DRAG_MAIN_GROUP)
	dragdata[index].hbmpWindow = hbmp;
    else if ((dragdata[index].hbmpWindow = CreateCompatibleBitmap(hdcMemory,
	    bitmap.bmWidth, bitmap.bmHeight)) == NULL) {
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
	SelectObject(hdcMemory, hbmpOld);
	return FALSE;
    }

    hbmpTmp = SelectObject(hdcMemTmp, dragdata[index].hbmpWindow);

    SetRectUsingWidths(&rc, 0, 0, dragdata[index].widthWindow,
	dragdata[index].heightWindow);
    if (index != ID_DRAG_ACC_GROUP && index != ID_DRAG_MAIN_GROUP)
	FrameRect(hdcMemTmp, &rc, hbrBlack);

    // If we already have a bitmap, then blit it into position

    if (hbmp != NULL && index != ID_DRAG_ACC_GROUP &&
	    index != ID_DRAG_MAIN_GROUP) {
	SelectObject(hdcMemory, hbmp);
	BitBlt(hdcMemTmp, 1, 1, dragdata[index].widthWindow - 2,
	    dragdata[index].heightWindow - 2, hdcMemory,
	    0, 0, (DWORD) SRCCOPY);
    }
    else if (index == ID_DRAG_TITLE || index == ID_DRAG_MENU) {
	SetRect(&rc, 1, 1, dragdata[index].widthWindow - 1,
	    dragdata[index].heightWindow - 1);

	if (index == ID_DRAG_TITLE)
	    hbrush = CreateSolidBrush(CLR_CAPTION);
	else
	    hbrush = CreateSolidBrush(CLR_MENU);

	FillRect(hdcMemTmp, &rc, hbrush);
	REMOVEOBJECT(&hbrush);

	// Draw the text

	SetTextColor(hdcMemTmp,
	    ((index == ID_DRAG_TITLE) ? CLR_TITLE_TEXT : CLR_MENU_TEXT));
	SetBkMode(hdcMemTmp, TRANSPARENT);
	DrawText(hdcMemTmp,
	    ((index == ID_DRAG_TITLE) ? pszDragTitle : pszDragMenu),
	    -1, &rc,
	    ((index == ID_DRAG_TITLE) ? DT_CENTER : 0) | DT_NOCLIP);
    }

    // We now have a bitmap for our window

    SelectObject(hdcMemTmp, hbmpTmp);

    GetObject(dragdata[index].hbmpWindow, sizeof(BITMAP), (LPBYTE) &bitmap);

    // Now create a dithered version of the same bitmap

    if ((dragdata[index].hbmpDither = CreateCompatibleBitmap(hdcMemory,
	    bitmap.bmWidth, bitmap.bmHeight)) == NULL) {
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
	SelectObject(hdcMemory, hbmpOld);
	return FALSE;
    }

    hbmpTmp = SelectObject(hdcMemTmp, dragdata[index].hbmpDither);
    SelectObject(hdcMemory, dragdata[index].hbmpWindow);

    BitBlt(hdcMemTmp, 0, 0, dragdata[index].widthWindow,
	dragdata[index].heightWindow, hdcMemory,
	0, 0, (DWORD) SRCCOPY);

    SelectObject(hdcMemory, hbmpOld);
    SelectObject(hdcMemTmp, hbmpTmp);
    DeleteDC(hdcMemTmp);

    DitherBitmap(dragdata[index].hbmpDither, NULL);

    // Now display the window

    ShowWindow(hwnd,
	(iScreen <= SCREEN_CONNECT_DOTS + 1) ? SW_HIDE : SW_SHOW);

    /*
     * We call InvalidateRect instead of UpdateWindow, because UpdateWindow
     * only invalidates the client area, which means the very left border
     * won't get redrawn. Also, I suspect that UpdateWindow first draws
     * the background, which we don't need to do since our bitmap covers
     * the entire window (there is no background).
     */

    InvalidateRect(hwnd, NULL, FALSE);
    ShowProgress();

    return TRUE;
}


/***************************************************************************

    FUNCTION:	ShowDestinations

    PURPOSE:	Outline the rectangles where the child drag windows are
		to be dropped

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	04-Jun-1991 [ralphw]
	    Created

***************************************************************************/

void _pascal ShowDestinations(const PPAINTSTRUCT ppaint)
{
    int index;

    // Only update the bitmap actually affected

    for (index = 0; index < NUM_DRAG_WINDOWS; index++) {
	if (ahwndDrag[index] != NULL) {
	    if (IsRectInRect(&ppaint->rcPaint,
		    &dragdata[index].rclDest)) {

		/*
		 * For the single-click lesson, we don't draw the background
		 * until the drag window has been clicked (in which case
		 * it is either moving or already in place.
		 */

		if (iLesson == LESSON_SINGLE_CLICK &&
			(!dragdata[index].fInPlace &&
			 !dragdata[index].fMoving)) {
		    continue;
		}

		else if (iLesson == LESSON_DRAG_CHILD &&
			dragdata[index].fInPlace) {
		    continue;
		}

		/*
		 * For LESSON_DOUBLE_CLICK we always draw dithered
		 * destination
		 */

		BlitToDC(ppaint->hdc, hdcMemory,
		    dragdata[index].hbmpDither, &dragdata[index].rclDest);
	    }
	}
    }
}


/***************************************************************************

    FUNCTION:	PaintBitmap

    PURPOSE:	Paint the child window using a bitmap

    RETURNS:

    COMMENTS:
	The bitmap is drawn just inside a framing rectangle. Hence, it
	starts at 1, 1 and is 2 less then the actual width of the window to
	allow for the border.

    MODIFICATION DATES:
	04-Jun-1991 [ralphw]
	    Created

***************************************************************************/

void _pascal PaintBitmap(HDC hdc, UINT index)
{
    HBITMAP hbmpOld;

    if (
	(iLesson == LESSON_SINGLE_CLICK && dragdata[index].fInPlace &&
	    !dragdata[index].fMoving) ||
	    (iLesson == LESSON_DOUBLE_CLICK && !dragdata[index].fInPlace))
	hbmpOld = SelectObject(hdcMemory, dragdata[index].hbmpDither);
    else
	hbmpOld = SelectObject(hdcMemory, dragdata[index].hbmpWindow);

    BitBlt(hdc, 0, 0, dragdata[index].widthWindow,
	dragdata[index].heightWindow, hdcMemory,
	0, 0, (DWORD) SRCCOPY);

    SelectObject(hdcMemory, hbmpOld);
}


/***************************************************************************

    FUNCTION:	DragWindowMovement

    PURPOSE:	Handles a WM_MOVE message sent to a drag window

    RETURNS:

    COMMENTS:
	We need to determine if we are within range of the destination
	rectangle, and if so, snap the window into place. We also update
	a counter used to indicate if all windows are in place or not.

    MODIFICATION DATES:
	08-Jun-1991 [ralphw]
	    Created (code moved out of main.c)

***************************************************************************/

void _pascal DragWindowMovement(HWND hwnd)
{
    UINT index;
    RECT rc;

    if (iLesson != LESSON_DRAG_CHILD)
	return;

    /*
     * We get the WM_MOVE message when the window is first created, and
     * before we've had time to set up our array of hwnd indexes. So, if we
     * get an invalid index, just return.
     */

    if ((index = GetDataIndex(hwnd)) == INVALID_INDEX ||
	    dragdata[index].fInPlace)
	return;

    GetWindowRect(hwnd, &rc);

    /*
     * If any point of the window is in the destination rectangle, then
     * snap the window into position.
     */

    if (IsRectInRect(&dragdata[index].rclDest, &rc)) {

	// indicate this window is now in place

	dragdata[index].fInPlace = TRUE;

	MoveWindow(hwnd,
	    dragdata[index].rclDest.left,
	    dragdata[index].rclDest.top,
	    dragdata[index].widthWindow,
	    dragdata[index].heightWindow, TRUE);

	// Tell our parent to redraw the area where we just were

	InvalidateRect(hwndClient, &rc, TRUE);

	// reduce total number of windows out of place

	if (--cOutOfPlace == 0) {
	    PostNextScreenMessage();
	    return;
	}
	else {

	    // Get rid of the current click-cue prompt

	    InvalidateRect(hwndClient, &rcCue, TRUE);

	    // draw the new prompt

	    for (index = 0; index < NUM_DRAG_WINDOWS; index++) {
		if (!dragdata[index].fInPlace) {
		    DrawClickCue(hdcMemory, NULL, index);
		    break;
		}
	    }
	}
    }
    else {
	MoveWindow(hwnd,
	    dragdata[index].rclStart.left,
	    dragdata[index].rclStart.top,
	    dragdata[index].widthWindow,
	    dragdata[index].heightWindow, TRUE);

	// Tell our parent to redraw the area where we just were

	rc.left--;    // beats me why you have to do this...
	DesktopRcToClientRc(&rc);
	InvalidateRect(hwndClient, &rc, TRUE);
    }
}

/***************************************************************************

    FUNCTION:	CreateAccGroupBmp

    PURPOSE:	Create a bitmap for the Accessories Group

    RETURNS:

    COMMENTS:
	The accessories group icon is combined with the "Accessories" text
	into a bitmap which is used for the drag window.

    MODIFICATION DATES:
	23-Jul-1991 [ralphw]

***************************************************************************/

static HBITMAP _pascal NEAR CreateGroupBmp(UINT idTitle)
{
    HICON   hicon = LoadIcon(hinstApp, MAKEINTRESOURCE(ID_GROUP_ICON));
    RECT    rc;
    HBITMAP hbmp, hbmpOld;
    int     xIconPos;
    HFONT   hfontOld;
    int     width;
    PSTR    pszTitle;

    if (hicon == NULL)
	return NULL;

    pszTitle = GetStringResource(idTitle);

    // Calculate the dimensions of the bitmap

    SetRect(&rc, 0, 0, ICON_WIDTH_HEIGHT,
	ICON_WIDTH_HEIGHT + ICON_TO_TEXT_SPACE + nStandardCharHeight);
    hfontOld = SelectObject(hdcMemory, hfontHelv8Normal);
    width = LOWORD(GetTextExtent(hdcMemory, pszTitle, strlen(pszTitle)));
    while (width > RECT_WIDTH(rc))
	rc.right++;
    SelectObject(hdcMemory, hfontOld);

    if (RECT_WIDTH(rc) % 2)
	rc.right++;	// avoid redrawing problems on some display units

    // Select in any old bitmap so CreateCompatibleBitmap will have something
    // to work with.

    hbmpOld = SelectObject(hdcMemory, hbmpUpArrow);

    /*
     * The DrawText function above will have adjusted rc to the
     * dimensions of the text. We add the height of the icon (width and
     * height are identical) plus some space between the icon and the text.
     */

    hbmp = CreateCompatibleBitmap(hdcMemory, RECT_WIDTH(rc),
	RECT_HEIGHT(rc));

    if (hbmp == NULL) {
	SelectObject(hdcMemory, hbmpOld);
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
	REMOVEOBJECT(&hicon);
	return FALSE;
    }

    SelectObject(hdcMemory, hbmp);

    // Fill the bitmap with white

    FillRect(hdcMemory, &rc, hbrWhite);

    xIconPos = (rc.right - ICON_WIDTH_HEIGHT) / 2;	// center the icon

    DrawIconText(hdcMemory, &rc, pszTitle);
    DrawIcon(hdcMemory, xIconPos, 0, hicon);

    SelectObject(hdcMemory, hbmpOld);

// RemoveObject fails because DeleteObject fails. Cause unknown...

//    RemoveObject(&hicon);

    return hbmp;
}


/***************************************************************************

    FUNCTION:	ShowProgress

    PURPOSE:	Update rectangle to show progress of internal setup

    PARAMETERS:

    RETURNS:	None

    COMMENTS:
	No action is taken if this is a 486 with 16 or fewer colors

    MODIFICATION DATES:
	23-Jan-1992 [ralphw]

***************************************************************************/

void _pascal ShowProgress(void)
{
    if (f286 || cSystemColors > 16) {
	rcHilight.right += nRcIncrement;
	FillRect(hdcClient, &rcHilight, hbrCueBorder);
    }
}
