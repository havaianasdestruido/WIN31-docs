/****************************************************************************

    MODULE:	main.c

    COMMENTS:	This module contains the window procedures for the main
		window, the drag child windows, the Program Manager window
		and the Write window.

****************************************************************************/

/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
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
#define NOSOUND
#define NOTEXTMETRIC
#define NOWINMESSAGES
#define NOWINOFFSETS

/* End AddDef created defines */

#define STRICT

#include <windows.h>	// required for all Windows applications
#include "header.h"	// specific to this program
#include "help.h"	// help context ids
#include "text.h"	// text typedefs and defines
#include "busybox.h"	// busy box declarations and defines
#include "screen.h"
#include "defines.h"

NC _pascal FAR HelpOpen(LPSTR);
int _cdecl strcmp(const PSTR, const PSTR);

#define HELPERR_MAX	10	// max help error

#define KEYMASK_TRANSITION 0x80000000

static BOOL fIgnoreUpClick;

/***************************************************************************

    FUNCTION:	WinMain

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	15-Aug-1991 [ralphw]

***************************************************************************/

int PASCAL WinMain(HINSTANCE hinstCurrent, HINSTANCE hPrevInstance,
    LPSTR lpCmdLine, int nCmdShow)
{
    hinstApp = hinstCurrent;

    // Make certain we can open the database

    if ((ncDatabase = HelpOpen(GetStringResource(IDS_TXT_DATABASE))) <
	    HELPERR_MAX) {
	wErrorReport(IDS_CANT_OPEN_DATABASE);
	return FALSE;
    }

    // Make certain we aren't already running (ultimately, this will be
    // (impossible)

    else if (hPrevInstance != NULL) {
	wErrorReport(IDS_ALREADY_RUNNING);
	return 1;
    }

    // See if there is a mouse in the system

    else if (!GetSystemMetrics(SM_MOUSEPRESENT)) {
	wErrorReport(IDS_NO_MOUSE);
	return 1;
    }

    // Make certain we have the right version of the database

    else if (strcmp(GetStringResource(IDH_VERSION), txtVersion) != 0) {
	wErrorReport(IDS_WRONG_DATABASE);
	return FALSE;
    }

    if (!InitInstance(hinstCurrent)) {
	OnMasterDestroyMsg();
	return 1;
    }

    // Acquire and dispatch messages until a WM_QUIT message is received.

    while (GetMessage(&msg, NULL, 0, 0))
	ProcessMessage(&msg);

    return ((int) msg.wParam);
}


/***************************************************************************

    FUNCTION:	ProcessMessage

    PURPOSE:	Processes the message

    PARAMETERS:
	pmsg	Pointer to the MSG structure containing the message

    RETURNS:	Does not return a value

    COMMENTS:	Called both by WinMain to process GetMessage() and by
		any function that wants to use a PeekMessage() loop.

    MODIFICATION DATES:
	06-Jan-1992 [ralphw]

***************************************************************************/

void _pascal ProcessMessage(const PMSG pmsg)
{
    if (pmsg->message == WM_CHAR &&
	    !((DWORD) pmsg->lParam & KEYMASK_TRANSITION)) {

	if (pparaError != NULL || iScreen != SCREEN_DIALOG_SUMMARY ||
		(UINT) pmsg->wParam == VK_ESCAPE)

	    // Only process the key when it is being released

	    ProcessInputCharacter(hwndClient, (UINT) pmsg->wParam);
	else

	    /*
	     * We only get here if the dialog box is open and a key was
	     * pressed.
	     */

	    IsDialogMessage(hwndDlgOpen, pmsg);
    }
    else if (hwndDlgOpen == NULL ||
	    !IsDialogMessage(hwndDlgOpen, pmsg)) {
	TranslateMessage(pmsg);
	DispatchMessage(pmsg);
    }
}


/****************************************************************************

    FUNCTION: MainWndProc(HWND, unsigned, UINT, LONG)

    PURPOSE:  Processes messages

    COMMENTS:

****************************************************************************/

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    RECT rc, rcPaint;

    switch (msg) {
	case WM_CREATE:
	    return ((LRESULT) OnMasterCreateMsg(hwnd));

	case WM_SYSCOMMAND:

	    // Don't let the user drag the window with the title bar

	    if ((UINT) wParam == SC_TRACK_MOVE)
		break;
	    else
		return (DefWindowProc(hwnd, msg, wParam, lParam));

	case WM_PAINT:
	    BeginPaint(hwnd, &ps);
	    if (hwndClient != NULL) {
		GetWindowRect(hwndClient, &rc);

		// Only paint area outside of client rectangle

		if (ps.rcPaint.left < rc.left) {
		    CopyRect(&rcPaint, &ps.rcPaint);
		    rcPaint.right = rc.left;
		    FillRect(ps.hdc, &rcPaint, hbrBlack);
		}
		if (ps.rcPaint.top < rc.top) {
		    CopyRect(&rcPaint, &ps.rcPaint);
		    rcPaint.bottom = rc.top;
		    FillRect(ps.hdc, &rcPaint, hbrBlack);
		}
		if (ps.rcPaint.right >= rc.right) {
		    CopyRect(&rcPaint, &ps.rcPaint);
		    rcPaint.left = rc.right;
		    FillRect(ps.hdc, &rcPaint, hbrBlack);
		}
		if (ps.rcPaint.bottom >= rc.bottom) {
		    CopyRect(&rcPaint, &ps.rcPaint);
		    rcPaint.top = rc.bottom;
		    FillRect(ps.hdc, &rcPaint, hbrBlack);
		}
	    }
	    else
		FillRect(ps.hdc, &ps.rcPaint, hbrBlack);

	    EndPaint(hwnd, &ps);
	    break;

	case WM_DESTROY:
	    OnMasterDestroyMsg();
	    break;

// ***************************** Private messages ************************

	case WMP_NEXT_SCREEN:	// private message
	    fNextMessageSent = FALSE;
	    NextScreen();
	    break;

	case WMP_MOUSE_MOVED:
	case WMP_WINDOW_MOVED:
	case WMP_WINDOW_SIZED:
	    NextShowMe();
	    break;

	case WMP_STOP_HAMMER_TIMER:
	    StopATimer(ID_TIMER_HAMMER);
	    break;

	case WMP_DONE_SLEEPING:
	    if (idTimers & ID_TIMER_SLEEP)
		StopATimer(ID_TIMER_SLEEP);
	    if (fShowingToMe)
		NextShowMe();
	    else
		NextScreen();
	    break;

	default:
	    return (DefWindowProc(hwnd, msg, wParam, lParam));
    }
    return 0L;
}

/***************************************************************************

    FUNCTION:	ClientWndProc

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	24-Aug-1991 [ralphw]

***************************************************************************/

static BOOL fClientDblClickReceived = FALSE;

LRESULT CALLBACK ClientWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    int i;
    POINT pt;
    HBRUSH hbrBackground;
#ifdef PRIVATE
    RECT rc;
#endif

    switch (msg) {
	case WM_CREATE:
	    return ((LRESULT) OnMasterCreateMsg(hwnd));

	case WM_COMMAND:
	    if ((UINT) wParam >= FIRST_BUSY_ID &&
		    (UINT) wParam <= LAST_BUSY_ID)
		ProcessBusyBoxControl((UINT) wParam, HIWORD((DWORD) lParam));
	    else
		doButtonCommand(wParam);
	    break;

	case WM_ERASEBKGND:
	    if (!fNoRedrawBackground)
		return DefWindowProc(hwnd, msg, wParam, lParam);
	    else
		return FALSE;

	case WM_PAINT:
	    if (iScreen == SCREEN_CONNECT_DOTS + 1)
		return ProcessDotMessages(hwnd, msg, wParam, lParam);

	    BeginPaint(hwnd, &ps);

	    if (ps.fErase && !fNoRedrawBackground) {
		if (!fDrawMousePad && hwndHelp == NULL &&
			(iScreen == SCREEN_TUTOR_INTRO ||
			    iScreen == SCREEN_MOUSE_END + 1 ||
			    iScreen > SCREEN_TUTOR_END))
//		    hbrBackground = hbrDYellow;
		    hbrBackground = hbrWhite;
		else if (iScreen < SCREEN_WIN_SECTION_INTRO ||
			iScreen >= SCREEN_TUTOR_END)
		    hbrBackground = hbrWhite;
		else
		    hbrBackground = hbrDGray;

		/*
		 * Don't erase the background if the background rectangle
		 * will be completely covered by the first bitmap in the
		 * stack. This is primarily for the maximized write section,
		 * where the bitmap fills the entire screen.
		 */

		if (bmpdata[0].hbmp == NULL || bmpdata[0].fNoDisplay ||
			!IsRectWithinRect(&bmpdata[0].rc, &ps.rcPaint))
		    FillRect(ps.hdc, &ps.rcPaint, hbrBackground);
	    }

	    if (fDrawMousePad)
		DrawMousePad(&ps);

	    /*
	     * Draw the drag windows first, but only if we aren't doing a
	     * toggle.
	     */

	    if (!(idTimers & ID_TIMER_TOGGLE_BITMAPS)) {

		if (ahwndDrag[0] != NULL) {
		    for (i = 0; i < NUM_DRAG_WINDOWS && ahwndDrag[i] != NULL;
			    i++)
			UpdateWindow(ahwndDrag[i]);
		}

		if (rcMove.left != 0) {
		    FillRect(ps.hdc, &rcMove, hbrLtGray);
		    DrawWindowFrame(ps.hdc, &rcMove, DITHER);
		}

		DisplayMasterBitmaps(&ps);

		if (iScreen == SCREEN_POINTER_INTRO2)
		    DrawIcon(ps.hdc, rcArrow.left - offXDesktop,
			rcArrow.top - offYDesktop, (HICON) hcurArrow);

		if (fShowDragWindows) {
		    if (IsRectInRect(&rcClientProgman, &ps.rcPaint))
			ShowDestinations(&ps);
		    DrawWindowFrame(ps.hdc, &rcClientProgman,
			((iLesson <= LESSON_SINGLE_CLICK) ?
			    SOLID : DITHER));
		}

		if (fBusyBox)
		    RePaintBusyBox(&ps);
	    }

	    if (fDrawIcons)
		DrawAppIcons(&ps);

	    /*
	     * The order that things are drawn is very important, in
	     * order to be certain that the proper objects are painted on
	     * top of any overlapping objects. The order is:
	     *
	     *	    background bitmaps
	     *	    child windows
	     *	    text (main, cue, and error in that order)
	     *
	     */

	    if (pparaMaster != NULL) {

		/*
		 * Both these functions will return immediately if their
		 * respective rectangles are not in the update rectangle.
		 */

		DrawTextWindowFrame(ps.hdc, &rcMainText, &ps);
		RedrawParagraphs(pparaMaster, &ps);
	    }

	    if (fDrawArrowPointer && IsRectInRect(&ps.rcPaint, &rcArrow))
		DisplayArrowPointer(ps.hdc);

	    if (iScreen > SCREEN_TUTOR_END ||
		    (iScreen >= SCREEN_MOUSE_END + 1 &&
		     iScreen < SCREEN_WIN_SECTION_INTRO))
		DrawTextBesideButtons(ps.hdc);

	    // Note that the cue is not drawn while an error is displayed

	    if (pparaError != NULL)
		DrawErrorMsg(&ps);
	    else if (fDrawCue) {
		if (iScreen >= FIRST_WIN_SCREEN) {
		    if (IsRectInRect(&ps.rcPaint, &rcCue))
			DrawClickCue(hdcDesktop, NULL, nCueClickStr);
		}
		else
		    DrawClickCue(ps.hdc, &ps, nCueClickStr);
	    }

	    EndPaint(hwnd, &ps);

	    /*
	     * After we've finished painting the screen, see if there
	     * is a bitmap to preload. If so, we do this now while the
	     * user is (presumably) looking at the screen we just painted.
	     */

	    if (idPreloadBitmap) {
		GetBmpFromTopic(idPreloadBitmap, &bpdPreload);
		idPreloadBitmap = 0;
	    }
	    break;

	case WM_LBUTTONUP:
	    if (fIgnoreUpClick) {
		fIgnoreUpClick = FALSE;
		break;
	    }

#ifdef PRIVATE
	    if (iScreen < FIRST_WIN_SCREEN) {
		GetWindowRect(hwndButtonBar, &rc);
		rc.left = 550;
		InvalidateRect(hwndButtonBar, NULL, TRUE);
		UpdateWindow(hwndButtonBar);
	    }
#endif

	    if (fClientDblClickReceived) {
		fClientDblClickReceived = FALSE;
		if (fExpectDoubleClick) {
		    if (iScreen == SCREEN_WRITE_REST_SUMMARY) {
			if (PtInRect(&rcWriteIcon, MAKEPOINT(lParam)))
			    PostNextScreenMessage();
			else {
			    doHint(0);
			    ExpectDoubleClick(hwnd);
			}
		    }
		    else if (iScreen == SCREEN_FOCUS_INTRO) {
			if (PtInRect(&rcProgmanIcon, MAKEPOINT(lParam)))
			    PostNextScreenMessage();
			else {
			    doHint(0);
			}
		    }
		    else {

			// we're still expecting the double click

			fExpectDoubleClick = TRUE;
		    }
		}

		break;
	    }

	    if (fShowingToMe || !ProcessButtonUp(hwnd)) {
		fClientDblClickReceived = FALSE;
		if (hwndContinue != NULL && IsWindowVisible(hwndContinue))
		    doHint(0);
		break;
	    }

	    if (iScreen == SCREEN_CLICK_TRY ||
		    iScreen == SCREEN_DBL_DOIT ||
		    iScreen == SCREEN_DRAG_INTRO + 1) {
		PostNextScreenMessage();
		break;
	    }

	    else if (iScreen == SCREEN_RESTORE_SUMMARY) {
		pt = MAKEPOINT(lParam);
		if (PtInRect(&rcRestore, pt))
		    PostNextScreenMessage();
		else
		    doHint(0);
	    }
	    else if (iScreen == SCREEN_WRITE_REST_SUMMARY) {
		if (!PtInRect(&rcWriteIcon, MAKEPOINT(lParam)))
		    doHint(0);
	    }
	    else if (iScreen == SCREEN_FOCUS_EXPLAIN + 1) {
		if (!PtInRect(&rcProgmanIcon, MAKEPOINT(lParam)))
		    doHint(0);
	    }
	    else {
		doHint(0);
	    }

	    return DefWindowProc(hwnd, msg, wParam, lParam);

	case WM_LBUTTONDBLCLK:
#ifdef PRIVATE
	    if (iScreen < FIRST_WIN_SCREEN) {
		GetWindowRect(hwndButtonBar, &rc);
		rc.left = 550;
		InvalidateRect(hwndButtonBar, &rc, TRUE);
	    }
#endif
	    if (!fShowingToMe) {
		RemoveErrorMsg();
		fClientDblClickReceived = TRUE;
	    }
	    return 0;

	case WM_RBUTTONUP:
	    if (fShowingToMe)
		return 0;

	    if (++cWrongButtonClicks >= MAX_WRONG_BUTTON_CLICKS) {
		if (iScreen > SCREEN_CONNECT_DOTS) {
		    CreateErrorMsg((fMouseSwapped) ?
			IDH_CLICK_TRY_CHANGE_RIGHT :
			IDH_CLICK_TRY_CHANGE_LEFT);
		    uQueryType = QUERY_MOUSE_SWAP;
		}
		cWrongButtonClicks = -2;
		break;
	    }
	    break;

	case WM_VSCROLL:

	    if (fBusyBox) {

		// Sent by arrow control in the busybox lesson

		ScrollArrowControl(wParam);
		ProcessBusyBoxControl(ID_SCOOP_EDIT, 0);
	    }
	    break;

	case WM_MOUSEMOVE:
	    if (!fShowCursor)
		SetCursor(NULL);
	    else
		SetCursor(hcurCurrent);
	    if (iScreen == SCREEN_CONNECT_DOTS + 1)
		return ProcessDotMessages(hwnd, msg, wParam, lParam);
	    break;

	    // Fall through into default processing

	default:	// Passes it on if unproccessed
	    return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

/***************************************************************************

    FUNCTION:	DragWndProc

    PURPOSE:	Window procedure for all child drag windows

    RETURNS:

    COMMENTS:
	Data specific to the window is contained by a pointer to a
	DRAGWINDOWDATA structure in the window's extra memory.

    MODIFICATION DATES:
	03-Jun-1991 [ralphw]
	    Created

***************************************************************************/

#define DRAG_MOVED	0
#define DRAG_NOT_MOVED	1
#define DRAG_WARNED	2

LRESULT CALLBACK DragWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    UINT index;
    PAINTSTRUCT paint;
    static BOOL fDblClickReceived = FALSE;
    static BOOL afMoved[NUM_DRAG_WINDOWS];

    switch (msg) {
	case WM_PAINT:

	    BeginPaint(hwnd, &paint);

	    // Ignore if we haven't got a valid window handle yet

	    if (fShowDragWindows &&
		    (index = GetDataIndex(hwnd)) != INVALID_INDEX)
		PaintBitmap(paint.hdc, index);

	    EndPaint(hwnd, &paint);
	    break;

	case WM_LBUTTONDOWN:
	    if (!fExpectDoubleClick)
		RemoveErrorMsg();

	    if (iScreen == SCREEN_DRAG_DOIT + 1) {
		if ((index = GetDataIndex(hwnd)) == INVALID_INDEX)
		    break;

		if (!dragdata[index].fInPlace) {

		    // Let the system handle moving the window

		    if (afMoved[index] != DRAG_WARNED)
			afMoved[index] = DRAG_NOT_MOVED;
		    DefWindowProc(hwnd, WM_SYSCOMMAND, (WPARAM) SC_TRACK_MOVE,
			lParam);

		    if (afMoved[index] == DRAG_NOT_MOVED) {
			CreateErrorMsg(IDH_DRAG_WINDOW_ERROR);
			afMoved[index] = DRAG_WARNED;
		    }
		    break;
		}
	    }
	    return (DefWindowProc(hwnd, msg, wParam, lParam));

	case WM_RBUTTONUP:
	    if (fShowingToMe)
		return 0;

	    if (++cWrongButtonClicks >= MAX_WRONG_BUTTON_CLICKS) {
		if (iScreen > SCREEN_CONNECT_DOTS) {
		    CreateErrorMsg((fMouseSwapped) ?
			IDH_CLICK_TRY_CHANGE_RIGHT :
			IDH_CLICK_TRY_CHANGE_LEFT);
		    uQueryType = QUERY_MOUSE_SWAP;
		}
		cWrongButtonClicks = -2;
		break;
	    }
	    break;

	case WM_LBUTTONUP:
	    if (fShowingToMe)
		return 0;

	    // Ignore if we haven't got a valid window handle yet

	    if ((index = GetDataIndex(hwnd)) == INVALID_INDEX)
		return (DefWindowProc(hwnd, msg, wParam, lParam));

	    /*
	     * The double-click process expects a single window, but we
	     * allow the user to double-click any of the drag windows.
	     * So, each time the button is released, we change the
	     * hwndDlbClick variable so that ProcessButtonUp thinks this
	     * is the window that is supposed to receive the double-clicks.
	     */

	    if (!dragdata[index].fInPlace || pparaError != NULL) {
		if (!ProcessButtonUp(hwndDlbClick = hwnd))
		    break;
	    }

	    if (fDblClickReceived) {
		fDblClickReceived = FALSE;
		break;
	    }

	    if (iScreen == SCREEN_CLICK_TRY) {
		PostNextScreenMessage();
		break;
	    }

	    if (iLesson == LESSON_SINGLE_CLICK &&
		    !dragdata[index].fInPlace && !dragdata[index].fMoving) {
		dragdata[index].fMoving = TRUE;
		StartAnimateMoveWindow(hwnd, &dragdata[index].rclStart);

		// Get rid of the click-cue prompt

		InvalidateRect(hwndClient, &rcCue, TRUE);
		fDrawCue = FALSE;

		break;
	    }

	    return (DefWindowProc(hwnd, msg, wParam, lParam));

	case WM_LBUTTONDBLCLK:
	    if (fShowingToMe)
		return 0;
	    RemoveErrorMsg();
	    if (iScreen == SCREEN_DBL_DOIT) {
		fExpectDoubleClick = FALSE;
		PostNextScreenMessage();
		break;
	    }

	    if ((index = GetDataIndex(hwnd)) == INVALID_INDEX)
		break;

	    if (iLesson == LESSON_DOUBLE_CLICK) {
		if (!dragdata[index].fInPlace) {
		    dragdata[index].fInPlace = TRUE;
		    InvalidateRect(hwnd, NULL, FALSE);
		    if (--cOutOfPlace == 0) {
			InvalidateRect(hwndClient, &rcCue, TRUE);
			fExpectDoubleClick = FALSE;
			PostNextScreenMessage();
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
			ExpectDoubleClick(hwnd);
		    }
		}
	    }
	    else if (iLesson == LESSON_SINGLE_CLICK) {
		CreateErrorMsg(IDH_CLICK_TRY_DOUBLE);
	    }

	    break;

	case WM_MOVE:
	    if (iLesson == LESSON_DRAG_CHILD) {
		if ((index = GetDataIndex(hwnd)) != INVALID_INDEX) {
		    DragWindowMovement(hwnd);
		    afMoved[index] = DRAG_MOVED;
		}
	    }
	    return 0;

	default:
	    return (DefWindowProc(hwnd, msg, wParam, lParam));
    }
    return 0;
}


/***************************************************************************

    FUNCTION:	ProgmanWndProc

    PURPOSE:	Emulates the Program Manager

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	08-Jun-1991 [ralphw]

***************************************************************************/

LRESULT CALLBACK ProgmanWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rc;
    PAINTSTRUCT ps;
    static BOOL fDblClickReceived = FALSE;

    switch (msg) {
	case WM_SYSCOMMAND:
	    switch ((UINT) wParam) {
		case SC_DBL_MAXIMIZE:
		case SC_DBL_MINIMIZE:
		    break;	// double-clicking title bar not allowed

		case SC_MINIMIZE:
		    if (iScreen == SCREEN_MIN_SUMMARY) {
			fDrawProgmanIcon = TRUE;
			ShowWindow(hwnd, SW_HIDE);
			SetFocus(hwndClient);
			InvalidateRect(hwndClient, &rcProgmanIcon, TRUE);
			PostNextScreenMessage();
		    }
		    else
			doHint(0);
		    break;

		case SC_RESTORE:
		    if (iScreen == SCREEN_MIN_SUMMARY)
			doHint(0);
		    break;

		default:
		    doHint(0);
		    break;
	    }
	    break;

	case WM_LBUTTONDBLCLK:
	    if (fShowingToMe)
		return 0;
	    RemoveErrorMsg();
	    fDblClickReceived = TRUE;
	    break;

	case WM_LBUTTONUP:
	    if (fShowingToMe)
		return 0;
	    if (fDblClickReceived) {
		fDblClickReceived = FALSE;
		if (fExpectDoubleClick &&
			iScreen == SCREEN_OPEN_GROUP_SUMMARY) {
		    fExpectDoubleClick = FALSE;
		    CopyRect(&rc, &rcAccIcon);
		    if (PtInRect(&rc, MAKEPOINT(lParam))) {
			ShowWindow(hwndAccGroup, SW_NORMAL);
			UpdateWindow(hwndAccGroup);
			PostNextScreenMessage();
			rc.left = 0;
			InvalidateRect(hwnd, &rc, TRUE);
			UpdateWindow(hwnd);
		    }
		    else {
			doHint(0);
			ExpectDoubleClick(hwnd);
		    }
		}
		break;
	    }

#if 0
	    if (pparaError == NULL && fExpectDoubleClick) {
		GetWindowRect(hwndAccGroup, &rc);
		ScreenRectToClientRect(hwnd, &rc);
		rc.bottom += ICON_TO_TEXT_SPACE + nStandardCharHeight;
		if (!PtInRect(&rc, MAKEPOINT(lParam))) {
		    doHint(0);
		    break;
		}
	    }
#endif

	    if (!ProcessButtonUp(hwnd))
		break;

	    if (iScreen == SCREEN_MIN_SUMMARY ||
		    iScreen == SCREEN_FOCUS_SUMMARY)
		doHint(0);
	    break;

	case WM_PAINT:
	    BeginPaint(hwnd, &ps);

	    if (iScreen > SCREEN_APP_OPEN_SUMMARY &&
		    IsWindowVisible(hwndAccGroup))
		ShowWindow(hwndAccGroup, SW_HIDE);

	    if (!IsWindowVisible(hwndAccGroup)) {
		DrawIconText(ps.hdc, &rcAccIcon,
		    GetStringResource(IDS_ACC_GROUP_TITLE));
		DrawIcon(ps.hdc, rcAccIcon.left + offAccIcon, rcAccIcon.top,
		    hiconGroup);
	    }

	    // We always draw the Main group icon.

	    DrawIconText(ps.hdc, &rcMainIcon,
		GetStringResource(IDS_MAIN_GROUP_TITLE));
	    DrawIcon(ps.hdc, rcMainIcon.left + offMainIcon, rcMainIcon.top,
		hiconGroup);

	    EndPaint(hwnd, &ps);
	    return 0;

	default:
	    return (DefWindowProc(hwnd, msg, wParam, lParam));
    }
    return 0;
}


/***************************************************************************

    FUNCTION:	AccGroupWndProc

    PURPOSE:	Emulates the Accesories group window in Progam Manager

    RETURNS:

    COMMENTS:
	Unlike Program manager, the Accesories Group window is NOT an MDI
	window. For the purposes of this tutorial, we don't need the
	functionality normally provided by an MDI window.

    MODIFICATION DATES:
	26-Aug-1991 [ralphw]

***************************************************************************/

static HICON ahicon[MAX_ACC_ICONS];

LRESULT CALLBACK AccGroupWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int i;
    PAINTSTRUCT ps;
    PSTR psz;
    HFONT hfontOld;
    RECT rc;
    static RECT rcAccIconized;
    static BOOL fDblClickReceived = FALSE;

    if (msg == WM_SYSCOMMAND) {
	if (wParam <= SC_TRACK_MOVE || wParam == SC_MINIMIZE ||
		wParam == SC_MAXIMIZE || wParam == SC_SYS_MENU ||
		wParam == SC_CLOSE || wParam == SC_DLBCLICK_CLOSE ||
		wParam == SC_DBL_MAXIMIZE || wParam == SC_DBL_MINIMIZE) {
	    doHint(0);
	    return 0;
	}
    }

    switch (msg) {
	case WM_CREATE:
	    for (i = 0; i < MAX_ACC_ICONS; i++)
		ahicon[i] = LoadIcon(hinstApp,
		    MAKEINTRESOURCE(i + FIRST_ICON));
	    return 0;

	case WM_LBUTTONUP:
	    if (fShowingToMe)
		return 0;

	    if (fDblClickReceived) {
		fDblClickReceived = FALSE;
		if (fExpectDoubleClick) {
		    fExpectDoubleClick = FALSE;
		    if (iScreen == SCREEN_APP_OPEN_SUMMARY) {
			if (PtInRect(&arcAccIcons[INDEX_WRITE],
				MAKEPOINT(lParam))) {
			    PostNextScreenMessage();
			}
			else {
			    doHint(0);
			    ExpectDoubleClick(hwnd);
			}
		    }
		}
		break;
	    }

	    if (pparaError == NULL && fExpectDoubleClick) {
		if (iScreen == SCREEN_APP_OPEN_SUMMARY &&
			!PtInRect(&arcAccIcons[INDEX_WRITE], MAKEPOINT(lParam))) {
		    doHint(0);
		    break;
		}
	    }

	    ProcessButtonUp(hwnd);
	    break;

	case WM_LBUTTONDBLCLK:
	    if (!fShowingToMe) {
		RemoveErrorMsg();
		fDblClickReceived = TRUE;
	    }
	    return 0;

	case WM_SIZE:
	    if ((UINT) wParam == SIZENORMAL) {
		CopyRect(&rc, &rcAccIconized);

		rc.top = rc.bottom + ICON_TO_TEXT_SPACE;
		rc.bottom += nStandardCharHeight;
		psz = GetStringResource(IDS_ACC_GROUP_TITLE);

		hfontOld = SelectObject(hdcClient, hfontHelv8Normal);

		rc.right = rc.left + LOWORD(GetTextExtent(hdcClient,
		    psz, strlen(psz)));

		SelectObject(hdcClient, hfontOld);

		// erase the text under the Accessories group

		InvalidateRect(hwndProgman, &rc, TRUE);
		UpdateWindow(hwndProgman);
	    }
	    else if ((UINT) wParam == SIZEICONIC) {
		GetWindowRect(hwndAccGroup, &rcAccIconized);
		ScreenRectToClientRect(hwndProgman, &rcAccIconized);
	    }
	    return 0;

	case WM_PAINT:

	    BeginPaint(hwnd, &ps);
	    if (IsWindowVisible(hwnd)) {
		// If not minimized, draw all the app icons

		for (i = 0; i < MAX_ACC_ICONS; i++) {
		    DrawIconText(ps.hdc, &arcAccIcons[i],
			GetStringResource(IDS_CALC + i));
		    DrawIcon(ps.hdc, arcAccIcons[i].left, arcAccIcons[i].top,
			ahicon[i]);
		}
	    }

	    EndPaint(hwnd, &ps);
	    return 0;

	default:
	    return (DefWindowProc(hwnd, msg, wParam, lParam));
    }
    return 0;
}

/***************************************************************************

    FUNCTION:	WriteWndProc

    PURPOSE:	Emulates Windows Write

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	08-Jun-1991 [ralphw]

***************************************************************************/

#define WITHIN_RANGE	20

LRESULT CALLBACK WriteWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    RECT rc;
    static BOOL fMoved = FALSE;
    static BOOL fSized = FALSE;
    PPARA *ppara;
    PAINTSTRUCT ps;
    int i, bottom, nNewBottom;
    POINT pt;

    if (msg == WM_SYSCOMMAND) {

	if (iScreen == SCREEN_FOCUS_DOIT + 1)
	    return 0;

	// Don't allow double-clicking the title bar to have an effect

	if (wParam == SC_DBL_MAXIMIZE || wParam == SC_DBL_MINIMIZE)
	    return 0;

	// In a demo loop, almost anything is allowed

	if (fShowingToMe)
	    return DefWindowProc(hwnd, msg, wParam, lParam);

	// Don't allow resizing unless that portion of the lesson is active

	if (wParam >= 0xF001 && wParam <= 0xF008) {
	    if ((iScreen == SCREEN_SIZING_AGAIN ||
			iScreen == SCREEN_SIZING_SUMMARY) &&
		    wParam >= 0xF001 && wParam <= 0xF008) {

		// Restore the screen if the frame is flashing

		if ((idTimers & ID_TIMER_HIGHLIGHT) && fHighlightDrawn)
		    FlashFrameRect();

		DefWindowProc(hwnd, msg, wParam, lParam);
	    }
	    return 0;
	}

	// Ignore any moving or sizing messages unless the lesson allows it.

	if (!(iScreen == SCREEN_MOVING_AGAIN ||
		iScreen == SCREEN_MOVING_SUMMARY) &&
		(UINT) wParam <= SC_TRACK_MOVE)
	    return 0;

	switch (wParam) {
	    case 0xF095:      // menu command
		if (iScreen == SCREEN_DIALOG_INTRO1)
		    return DefWindowProc(hwnd, msg, wParam, lParam);
		break;

	    case SC_CLOSE:
	    case SC_SYS_MENU:
		doHint(0);
		break;

	    case SC_DLBCLICK_CLOSE:
		if (iScreen == SCREEN_CLOSE_SUMMARY) {

		    /*
		     * Windows will send the second up-click to the
		     * underlying window, in this case, hwndClient. We need
		     * to tell it to ignore the up-click.
		     */

		    fIgnoreUpClick = TRUE;
		    SetFocus(hwndClient);
		    PostNextScreenMessage();
		    return DefWindowProc(hwnd, msg, wParam, lParam);
		}
		break;

	    case SC_MAXIMIZE:
		if (fShowingToMe || iScreen == SCREEN_MAX_BUTTON_SUMMARY) {
		    if (fDrawCue)
			RemoveCueMsg();
		    fNoRedrawBackground = TRUE;
		    DefWindowProc(hwnd, msg, wParam, lParam);
		    fNoRedrawBackground = FALSE;
		    MoveWindow(hwnd, offXDesktop, offYDesktop, nClientWidth,
			nClientHeight, TRUE);
		    if (!fShowingToMe)
			PostNextScreenMessage();
		}
		else
		    doHint(0);
		break;

	    case SC_MINIMIZE:
		if (iScreen == SCREEN_MIN_PROGMAN) {
		    fDrawWriteIcon = TRUE;
		    ShowWindow(hwnd, SW_HIDE);
		    InvalidateRect(hwndClient, &rcWriteIcon, TRUE);
		    fDrawIcons = TRUE;
		    ShowWindow(hwndAccGroup, SW_SHOW);
		    ShowWindow(hwndProgman, SW_SHOW);
		    UpdateWindow(hwndProgman);
		    UpdateWindow(hwndClient);
		    PostNextScreenMessage();
		}
		else
		    doHint(0);

		break;

	    default:
		if (fDrawCue) {
		    RemoveCueMsg();
		    UpdateWindow(hwndClient);
		}

		return (DefWindowProc(hwnd, msg, wParam, lParam));
	}
	return 0;
    }

    switch (msg) {
	case WM_LBUTTONUP:
	    if (fShowingToMe)
		return 0;
	    if (!ProcessButtonUp(hwnd))
		break;

	    if (iScreen != SCREEN_FOCUS_SUMMARY)
		doHint(0);
	    else
		PostNextScreenMessage();
	    break;

	case WM_COMMAND:
	    switch ((UINT) wParam) {
		case IDM_OPEN:
		    if (iScreen == SCREEN_DIALOG_INTRO1) {
			CallFileOpen();
			if (!fShowingToMe)
			    PostNextScreenMessage();
		    }
		    break;

		case IDM_INVALID:
		    break;

		default:
		    break;
	    }
	    break;

	case WM_MOVE:
	    if (fMoved)
		fMoved = FALSE;
	    else if (fShowingToMe)
		return (DefWindowProc(hwnd, msg, wParam, lParam));
	    else if ((iScreen == SCREEN_MOVING_AGAIN ||
		    iScreen == SCREEN_MOVING_SUMMARY) && !fShowingToMe) {

		GetWindowRect(hwnd, &rc);
		DesktopRcToClientRc(&rc);

		if (rc.left + WITHIN_RANGE < rcMove.left ||
			rc.left - WITHIN_RANGE > rcMove.left ||
			rc.top + WITHIN_RANGE < rcMove.top ||
			rc.top - WITHIN_RANGE > rcMove.top) {
		    fMoved = TRUE;
		    MoveWindow(hwnd, rcOrgWrite.left, rcOrgWrite.top,
			RECT_WIDTH(rcOrgWrite), RECT_HEIGHT(rcOrgWrite),
			TRUE);
		    doHint(0);
		}
		else {

		    // Restore original size

		    InflateRect(&rcMove, FRAME_BORDER_WIDTH,
			FRAME_BORDER_WIDTH);

		    /*
		     * Prevent recursion by setting a flag saying we've
		     * already tracked the WM_MOVE message.
		     */

		    fMoved = TRUE;
		    MoveWindow(hwnd, offXDesktop + rcMove.left,
			offXDesktop + rcMove.top,
			RECT_WIDTH(rcOrgWrite), RECT_HEIGHT(rcOrgWrite),
			TRUE);
		    PostNextScreenMessage();
		}
	    }
	    break;

	case WM_SIZE:
	    if (fShowingToMe)
		return (DefWindowProc(hwnd, msg, wParam, lParam));

	    // Is SIZEICONIC and SIZENORMAL used any more?

	    if ((UINT) wParam == SIZEICONIC) {
		GetWindowRect(hwnd, &rc);
		MoveWindow(hwnd, rc.left, rc.top - 20, LOWORD(lParam),
		    HIWORD(lParam), TRUE);
		break;
	    }
	    else if ((UINT) wParam == SIZENORMAL &&
		    iScreen == SCREEN_WRITE_REST_SUMMARY) {
		PostNextScreenMessage();
		break;
	    }

	    if (fSized)
		fSized = FALSE;
	    else if ((iScreen == SCREEN_SIZING_AGAIN ||
		    iScreen == SCREEN_SIZING_SUMMARY)
		    && !fShowingToMe) {

		if (fDrawCue)
		    RemoveCueMsg();

		GetWindowRect(hwnd, &rc);

		if (rc.left + WITHIN_RANGE < rcMove.left ||
			rc.left - WITHIN_RANGE > rcMove.left ||
			rc.right + WITHIN_RANGE < rcMove.right ||
			rc.right - WITHIN_RANGE > rcMove.right ||
			rc.bottom + WITHIN_RANGE < rcMove.bottom ||
			rc.bottom - WITHIN_RANGE > rcMove.bottom ||
			rc.top - WITHIN_RANGE > rcMove.top ||
			rc.top + WITHIN_RANGE < rcMove.top) {
		    if (rc.left < rcMove.left &&
			    rc.bottom > rcMove.bottom) {

			// Make certain flashing rectangle isn't currently
			// visible.

			if (fHighlightDrawn)
			    FlashFrameRect();

			// Put up hint about flashing rectangle

			CopyRect(&rcClickObject, &rcHilight);
			rcClickObject.left += 15;
			rcClickObject.top += uCaptionHeight * 2 + 15;
			DrawClickCue(hdcDesktop, NULL, IDS_SIZE_TO_FLASHING);
			fDrawCue = TRUE;

			StartATimer(ID_TIMER_HIGHLIGHT, 500);
		    }
		    else if (idTimers & ID_TIMER_HIGHLIGHT)
			StopATimer(ID_TIMER_HIGHLIGHT);

		    /*
		     * If the user tries to move the window off the screen,
		     * then snap it back to its original position, and put
		     * up a hint.
		     */

		    if (rc.left < 1 ||
			    rc.right > nScreenWidth - 1 ||
			    rc.bottom > nClientHeight - 1 ||
			    rc.top < 1) {
			SetDefaultWritePosition();
			doHint(0);
		    }

		    break;	// do nothing if the size isn't right
		}
		else {

		    if (idTimers & ID_TIMER_HIGHLIGHT)
			StopATimer(ID_TIMER_HIGHLIGHT);

		    // Restore original size

		    InflateRect(&rcMove, FRAME_BORDER_WIDTH,
			FRAME_BORDER_WIDTH);

		    /*
		     * Prevent recursion by setting a flag saying we've
		     * already tracked the WM_MOVE message.
		     */

		    fSized = TRUE;
		    MoveWindow(hwnd, rcMove.left, rcMove.top,
			RECT_WIDTH(rcMove), RECT_HEIGHT(rcMove), TRUE);
		    UpdateWindow(hwnd);
		    PostNextScreenMessage();
		}
	    }
	    break;


	case WM_PAINT:
	    if (iScreen != SCREEN_BUSYBOX_INTRO)
		return (DefWindowProc(hwnd, msg, wParam, lParam));
	    BeginPaint(hwnd, &ps);
	    GetClientRect(hwnd, &rc);
	    rc.left += 5;
	    rc.right -= 5;
	    rc.top += 5;
	    bottom = rc.bottom;
	    rc.bottom = nClientHeight;
	    ppara = RetrieveTopic(IDH_OPEN_FILE_CHOCOLATE + iIceCreamFile,
		&rc);

	    // If the text doesn't fit, enlarge the window

	    if (rc.bottom > bottom) {
		bottom = rc.bottom - bottom;	// save the difference
		GetWindowRect(hwnd, &rc);
		nNewBottom = RECT_HEIGHT(rc) + bottom + nStandardCharHeight;

		/*
		 * If the text pushed the window off the bottom of the
		 * client area, then move the window up so that it fits
		 * within the client area.
		 */

		if (nNewBottom + 10 > nClientHeight - 15)
		    OffsetRect(&rc, 0,
			-((nNewBottom - (nClientHeight - 15))) + 10);
		MoveWindow(hwnd, rc.left, rc.top, RECT_WIDTH(rc),
		    RECT_HEIGHT(rc) + bottom + nStandardCharHeight, TRUE);
	    }

	    for (i = 0; ppara[i] != NULL; i++)
		DrawParagraph(ppara[i], ps.hdc);
	    LocalFree((HANDLE) ppara);
	    EndPaint(hwnd, &ps);
	    break;

	case WM_SETFOCUS:
	    if (fShowingToMe)
		return DefWindowProc(hwnd, msg, wParam, lParam);
	    if (iScreen == SCREEN_FOCUS_DOIT + 1) {

		/*
		 * Oddly enough, Write gets the focus when the user clicks
		 * the Demo button. So, we don't change lessons unless the
		 * mouse is actually within the Write window.
		 */

		GetCursorPos(&pt);
		GetWindowRect(hwnd, &rc);
		if (PtInRect(&rc, pt)) {
		    PostNextScreenMessage();
		    fIgnoreUpClick = TRUE;
		}
		else {
		    SetFocus(hwndProgman);
		    break;
		}
	    }
	    return DefWindowProc(hwnd, msg, wParam, lParam);

	case WM_NCPAINT:
	case WM_ERASEBKGND:
	    if (fNoRedrawBackground)
		return FALSE;
	    else
		return (DefWindowProc(hwnd, msg, wParam, lParam));

	case WM_DESTROY:
	    hwndWrite = NULL;
	    return (DefWindowProc(hwnd, msg, wParam, lParam));

	default:
	    return (DefWindowProc(hwnd, msg, wParam, lParam));
    }
    return 0;
}

/***************************************************************************

    FUNCTION:	ButtonBarWndProc

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	24-Aug-1991 [ralphw]

***************************************************************************/

LRESULT CALLBACK ButtonBarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    PSTR	psz;
    RECT	rc;
#ifdef PRIVATE
    HFONT	hfontOld;
#endif

    switch (msg) {
	case WM_CREATE:
	    pszBtnBarText = AllocateResourceString(IDS_BUTTON_BAR_TEXT);
	    return 0;

	case WM_COMMAND:
	    doButtonCommand(wParam);
	    break;

	case WM_PAINT:
	    BeginPaint(hwnd, &ps);
	    MoveTo(ps.hdc, 0, 0);
	    LineTo(ps.hdc, nScreenWidth, 0);
	    GetClientRect(hwnd, &rc);
	    rc.left += 5;
	    SetBkMode(ps.hdc, TRANSPARENT);
#ifdef PRIVATE
	    hfontOld = SelectObject(ps.hdc, hfontHelv8Normal);
#endif
	    if (idTimers & ID_TIMER_TEST_NAV) {
		psz = "Test mode";
		DrawText(ps.hdc, psz, strlen(psz), &rc,
		    DT_SINGLELINE | DT_VCENTER | DT_LEFT);
	    }
	    else
		DrawText(ps.hdc, pszBtnBarText, strlen(pszBtnBarText), &rc,
		    DT_SINGLELINE | DT_VCENTER | DT_LEFT);
#ifdef PRIVATE
	    if (iScreen < FIRST_WIN_SCREEN) {
		sprintf(szErrorBuf, "%s:%d", (fClientDblClickReceived ?
		    "TRUE" : "FALSE"), cClicks);
		rc.left = 550;
		DrawText(ps.hdc, szErrorBuf, strlen(szErrorBuf), &rc,
		    DT_SINGLELINE | DT_VCENTER | DT_LEFT);
	    }

	    SelectObject(ps.hdc, hfontOld);
#endif
	    EndPaint(hwnd, &ps);
	    break;

	case WM_MOUSEMOVE:
	    if (fShowCursor)
		SetCursor(hcurArrow);
	    else
		SetCursor(NULL);	// remove the mouse cursor
	    break;

#ifdef PRIVATE

	/*
	 * For internal version, a right button click in the button bar
	 * brings up the internal menu.
	 */

	case WM_LBUTTONUP:
	    MenuChange(DoDialogBox(IDDLG_SELECT_LESSON, hwnd, ChooseLesson));
	    break;
#endif

	default:
	    return (DefWindowProc(hwnd, msg, wParam, lParam));
    }
    return 0;
}

#ifdef DBL_DEMO

/***************************************************************************

    FUNCTION:	HelpWndProc

    PURPOSE:	Used when a special 'help' window is laid on top of the
		client window.

    RETURNS:

    COMMENTS:
	The area that the user can double-click is a rectangle, skewed to
	give the illusion of 3-D (upper-right is higher then lower-left). To
	find out if the user clicked within this area, we create a region
	containing the four corners of the are, and then use the
	PtInRegion() function.

    MODIFICATION DATES:
	09-Sep-1991 [ralphw]

***************************************************************************/

// initialized in init.c for caption height

#define NUMBER_HOTSPOT_PTS	4

static POINT aptsHotSpot[NUMBER_HOTSPOT_PTS] = {
	{ 85 + HAMMER_LEFT_OFFSET,  220 + HAMMER_TOP_OFFSET },
	{ 164 + HAMMER_LEFT_OFFSET, 181 + HAMMER_TOP_OFFSET },
	{ 200 + HAMMER_LEFT_OFFSET, 213 + HAMMER_TOP_OFFSET },
	{ 114 + HAMMER_LEFT_OFFSET, 266 + HAMMER_TOP_OFFSET }
};

//	  { 92 + HAMMER_LEFT_OFFSET,  231 + HAMMER_TOP_OFFSET },
//	  { 171 + HAMMER_LEFT_OFFSET, 192 + HAMMER_TOP_OFFSET },
//	  { 208 + HAMMER_LEFT_OFFSET, 225 + HAMMER_TOP_OFFSET },
//	  { 121 + HAMMER_LEFT_OFFSET, 278 + HAMMER_TOP_OFFSET }

LRESULT CALLBACK HelpWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    static HRGN hrgn = NULL;

    switch (msg) {
	case WM_CREATE:
	    wassert(hrgn == NULL);
	    hrgn = CreatePolygonRgn(aptsHotSpot, NUMBER_HOTSPOT_PTS, ALTERNATE);
	    cClicks = 0;
	    break;

	case WM_DESTROY:
	    REMOVEOBJECT(&hrgn);
	    break;

	case WM_PAINT:
	    BeginPaint(hwnd, &ps);
	    PaintHammerScreen(&ps);
	    EndPaint(hwnd, &ps);
	    break;

	case WM_LBUTTONUP:
	    if (!fHammerDrawing && iScreen == SCREEN_DBL_DOIT) {
		if (PtInRegion(hrgn, LOWORD(lParam), HIWORD(lParam))) {
		    DrawUpClick();

		    if (cClicks == 0) {
			uTickCount = GetTickCount();
			cClicks++;
		    }
		    else {
			uTickCount = GetTickCount() - uTickCount;
			cClicks = 0;
			StartHammer((int) uTickCount);
		    }
		}
		else {
		    cClicks = 0;

		    // Should probably put an error message here since the
		    // user clicked outside of the hotspot area

		}
	    }

	    break;

	case WM_LBUTTONDOWN:
	    if (!fHammerDrawing && iScreen == SCREEN_DBL_DOIT &&
		    PtInRegion(hrgn, LOWORD(lParam), HIWORD(lParam)))
		DrawDownClick();
	    break;

	case WM_COMMAND:
	    switch ((UINT) wParam) {
		case IDBTN_RETURN:
		    DestroyDblClick();
		    break;

		case IDBTN_PRACTICE:
		    RemoveHammerText();
		    break;
	    }
	    break;

	default:	// Passes it on if unproccessed
	    return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

#endif

/***************************************************************************

    FUNCTION:	CBTProc

    PURPOSE:	CBT callback function

    PARAMETERS:
	code	cbt code
	wParam
	lParam

    RETURNS:	1 to prevent processing of message

    COMMENTS:

    MODIFICATION DATES:
	21-Jan-1992 [ralphw]

***************************************************************************/

DWORD CALLBACK CBTProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    switch (nCode) {
	case HCBT_ACTIVATE:
	    return 0;

	case HCBT_CREATEWND:
	    return 0;

	case HCBT_DESTROYWND:
	    return 0;

	case HCBT_MINMAX:
	    return 0;

	case HCBT_MOVESIZE:
	    return 0;

	case HCBT_SYSCOMMAND:

	    // Alt+Esc generates SC_PREVWINDOW

	    if (wParam == SC_PREVWINDOW || wParam == SC_NEXTWINDOW ||
		    (wParam >= SC_TASKLIST && wParam <= SC_HOTKEY + 0x0f)) {
#ifdef PRIVATE
		return 0;
#else
		return 1;   // Don't allow
#endif
	    }
	    else if (iScreen == SCREEN_DIALOG_SUMMARY)
		return 1;
	    else
		return 0;
	    break;

	default:
	    return 0;
    }
}
