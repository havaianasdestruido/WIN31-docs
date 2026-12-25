/****************************************************************************

    MODULE:	timer.c

    COMMENTS:	Contains various functions for handling timer events

		This module is compiled with -Gw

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
#define NOMEMMGR
#define NOMENUS
#define NOMETAFILE
#define NOMINMAX
#define NOOPENFILE
#define NOPROFILER
#define NORASTEROPS
#define NORESOURCE
#define NOSCROLL
#define NOSHOWWINDOW
#define NOSOUND
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWINMESSAGES
#define NOWINOFFSETS

/* End AddDef created defines */

#define STRICT

#include <windows.h>
#include "header.h"
#include "text.h"
#include "defines.h"

#define MOVE_WINDOW_GRANULARITY 10  // amount to move each timer click

static UINT fsClickType;
static BOOL fAnimateClick;
static int cShownClicks;
static HOOKPROC lpfnJournalPlayback;

static int cNav;

static void _pascal TestNav(void);

/*lint -e715 */ 	// ignore function parameter not being referenced

/***************************************************************************

    FUNCTION:	AnimateMoveWindow

    PURPOSE:	Moves the drag window towards its ultimate destination

    RETURNS:

    COMMENTS:
	This timer is started when the user single-clicks on a window
	element which then slowly drops to the bottom of the screen.

    MODIFICATION DATES:
	15-Jun-1991 [ralphw]

***************************************************************************/

UINT CALLBACK AnimateMoveWindow(HWND hwnd, UINT msg, int index, DWORD dwTime)
{
    int x = 0, y = 0;
    UINT dragindex;

    // Freeze when an error/query is being displayed

    if (pparaError != NULL)
	return 0;

    if (arcSrc[index].left < arcDest[index].left)
	x = MOVE_WINDOW_GRANULARITY;
    else if (arcSrc[index].left > arcDest[index].left)
	x = -MOVE_WINDOW_GRANULARITY;

    if (arcSrc[index].top < arcDest[index].top)
	y = MOVE_WINDOW_GRANULARITY;
    else if (arcSrc[index].top > arcDest[index].top)
	y = -MOVE_WINDOW_GRANULARITY;

    OffsetRect(&arcSrc[index], x, y);

    if (abs(arcSrc[index].left - arcDest[index].left) <
	    MOVE_WINDOW_GRANULARITY) {
	arcSrc[index].left = arcDest[index].left;
	arcSrc[index].right = arcDest[index].right;
    }

    if (abs(arcSrc[index].top - arcDest[index].top) <
	    MOVE_WINDOW_GRANULARITY) {
	arcSrc[index].top = arcDest[index].top;
	arcSrc[index].bottom = arcDest[index].bottom;
    }

    DesktopRcToClientRc(&arcSrc[index]);
    MoveWindow(hwnd, arcSrc[index].left,
	arcSrc[index].top,
	arcSrc[index].right - arcSrc[index].left,
	arcSrc[index].bottom - arcSrc[index].top,
	TRUE);
    UpdateWindow(hwndClient);
    ClientRcToDesktopRc(&arcSrc[index]);

    if (EqualRect(&arcSrc[index], &arcDest[index])) {
	ahwndMoving[index] = NULL;
	KillTimer(hwnd, index);

	if (iLesson == LESSON_SINGLE_CLICK) {
	    if ((dragindex = GetDataIndex(hwnd)) != INVALID_INDEX) {
		dragdata[dragindex].fInPlace = TRUE;
		dragdata[dragindex].fMoving = FALSE;

		// redraw to get dithering set

		InvalidateRect(hwnd, NULL, FALSE);
		UpdateWindow(hwnd);
		if (--cOutOfPlace == 0)
		    NextScreen();
		else {
		    for (index = 0; index < NUM_DRAG_WINDOWS; index++) {
			if (!dragdata[index].fInPlace &&
				!dragdata[index].fMoving) {
			    DrawClickCue(hdcClient, NULL, index);
			    break;
			}
		    }
		    fDrawCue = TRUE;
		}
	    }
	}
    }

    return 0;
}

/***************************************************************************

    FUNCTION:	TimedMovePointer

    PURPOSE:	Move the mouse pointer from its starting position to the
		destination position

    RETURNS:	Sends a WMP_MOUSE_MOVED message when the mouse is at its
		destination.

    COMMENTS:


    MODIFICATION DATES:
	28-Aug-1991 [ralphw]

***************************************************************************/

#define MOU_MOVE_INCREMENT 6

/***************************************************************************

    FUNCTION:	StartATimer

    PURPOSE:	Start a timer, keeping track of the id value in use

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	02-Nov-1991 [ralphw]

***************************************************************************/

extern int cToggle;	// defined in mutil.c

void _pascal StartATimer(UINT id, UINT timeout)
{
    idTimers |= id;

    if (id == ID_TIMER_TOGGLE_BITMAPS)
	cToggle = -1;

    if (SetTimer(hwndMaster, id, timeout, lpfnTimer) == 0)
	wErrorReport(IDS_INSUFICIENT_RESOURCES);
}


/***************************************************************************

    FUNCTION:	StopATimer

    PURPOSE:	Stop a timer, removing the id value from the list

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	02-Nov-1991 [ralphw]

***************************************************************************/

void _pascal StopATimer(UINT id)
{
    if ((idTimers & (DWORD) id) == 0)
	return;

    KillTimer(hwndMaster, id);
    idTimers &= ~(DWORD) id;

    switch (id) {
#ifdef DBL_DEMO
	case ID_TIMER_HAMMER:
	    StopHammer();
	    break;
#endif

	case ID_TIMER_TOGGLE_BITMAPS:
	    PopBitmaps();
	    PopBitmaps();
	    break;

	case ID_TIMER_HIGHLIGHT:
	    if (fHighlightDrawn)
		FlashFrameRect();
	    break;
    }
}

/***************************************************************************

    FUNCTION:	TimerProc

    PURPOSE:	General-purpose timer call-back. Action is determined by
		timer ID sent to the function.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	02-Nov-1991 [ralphw]

***************************************************************************/

UINT CALLBACK TimerProc(HWND hwnd, UINT msg, int index, DWORD dwTime)
{
    if (pparaError != NULL)
	return 0;

    switch (index) {
	case ID_TIMER_HIGHLIGHT:
	    FlashFrameRect();
	    break;

	case ID_TIMER_SLEEP:
	    PostMessage(hwndMaster, WMP_DONE_SLEEPING, 0, 0);
	    break;

	case ID_TIMER_MOVE_WINDOW:
	    TimedMoveWindow();
	    break;

	case ID_TIMER_HSIZE_WINDOW:
	    TimedHSizeWindow();
	    break;

	case ID_TIMER_VSIZE_WINDOW:
	    TimedVSizeWindow();
	    break;

	case ID_TIMER_TOGGLE_BITMAPS:
	    TimedToggleBitmaps();
	    break;

#ifdef DBL_DEMO
	case ID_TIMER_HAMMER:
	    TimedMoveHammer();
	    break;
#endif

	case ID_TIMER_ANIMATE:
	    TimedAnimateBitmap();
	    break;

	case ID_TIMER_TEST_NAV:
	    TestNav();
	    break;
    }
    return 0;
}

/***************************************************************************

    FUNCTION:	StartJournalPlayback

    PURPOSE:	Starting moving the mouse to the specified destination

    RETURNS:

    COMMENTS:
	xDst	- x destination
	yDst	- y destination
	fsType	-   what to do when destination is reached
	hwnd	- handle of window to receive private messages

    MODIFICATION DATES:
	07-Dec-1991 [ralphw]

***************************************************************************/

void _pascal StartMousePlayback(int xDst, int yDst, UINT fsType,
    BOOL fOffsetDest)
{
#ifdef PRIVATE
    if (fCapturing)
	return;
#endif

    if (lpfnJournalPlayback == NULL)
	lpfnJournalPlayback = (HOOKPROC) MakeProcInstance(
	    (FARPROC) JournalPlaybackProc, hinstApp);

    GetCursorPos(&ptSrc);
    ptDst.x = xDst;
    ptDst.y = yDst;
    if (fOffsetDest) {
	ptDst.x += offXDesktop;
	ptDst.y += offYDesktop;
    }

    fsClickType = fsType;

    fAnimateClick = FALSE;
    cShownClicks = -1;

    SetWindowsHook(WH_JOURNALPLAYBACK, lpfnJournalPlayback);

// The following should work, but doesn't -- at least not in earlier builds
// of Windows 3.1. You can't just change this -- you have to change the
// journal hook proc if you change this.

//    hhookJournal = SetWindowsHookEx(WH_JOURNALPLAYBACK,
//	  lpfnJournalPlayback, hinstDll, NULL);
}


/***************************************************************************

    FUNCTION:	 StartKeyboardPlayback

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	11-Dec-1991 [ralphw]

***************************************************************************/

void CALLBACK StartKeyboardPlayback(char ch, UINT fsType)
{
    if (lpfnJournalPlayback == NULL)
	lpfnJournalPlayback = (HOOKPROC) MakeProcInstance(
	    (FARPROC) JournalPlaybackProc, hinstApp);

    fsClickType = fsType;

    fAnimateClick = FALSE;
    cShownClicks = -1;

    SetWindowsHook(WH_JOURNALPLAYBACK, lpfnJournalPlayback);

// The following should work, but doesn't -- at least not in earlier builds
// of Windows 3.1. You can't just change this -- you have to change the
// journal hook proc if you change this.

//    hhookJournal = SetWindowsHookEx(WH_JOURNALPLAYBACK,
//	  lpfnJournalPlayback, hinstDll, NULL);
}

/***************************************************************************

    FUNCTION:	JournalPlaybackProc

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	08-Dec-1991 [ralphw]

***************************************************************************/

#define WAIT_A_WHILE	350
#define ACT_NOW 	 0

#define FIRST_DN_CLICK_SHOW	0
#define FIRST_DN_CLICK_PAUSE	1
#define FIRST_UP_CLICK_SHOW	2
#define FIRST_UP_CLICK_PAUSE	3
#define SECOND_DN_CLICK_SHOW	4
#define SECOND_DN_CLICK_PAUSE	5

#define END_CLICKING		99

DWORD CALLBACK JournalPlaybackProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    LPEVENTMSG	lpemsg;
    RECT	rc;

    if (nCode >= 0) {
	if (nCode == HC_GETNEXT) {
	    lpemsg = (LPEVENTMSG) lParam;
	    lpemsg->message = WM_MOUSEMOVE;	// default message
	    lpemsg->paramL = ptSrc.x;
	    lpemsg->paramH = ptSrc.y;
	    lpemsg->time = GetTickCount();

	    if (fsClickType == ANIMATE_ALT_KEYPRESS) {
		lpemsg->message = (cShownClicks == -1) ?
		    WM_SYSKEYDOWN : WM_SYSKEYUP;

		/*
		 * Frankly, I don't know what the 0x3812 and 0x0001 are
		 * for -- I ran a hook trapping functions, and these are the
		 * values that got recorded.
		 */

		lpemsg->paramL = 0x3812;
		lpemsg->paramH = 0x0001;
		cShownClicks++;
		return 0;
	    }
	    else if (fsClickType == ANIMATE_DN_TWO) {
		lpemsg->paramH = 0x0001;
		switch (cShownClicks++) {
		    case -1:
			lpemsg->message = WM_SYSKEYDOWN;

			/*
			 * Frankly, I don't know what the 0x3812 and 0x0001 are
			 * for -- I ran a hook trapping functions, and these are the
			 * values that got recorded.
			 */

			lpemsg->paramL = 0x3812;
			break;

		    case 0:
			lpemsg->message = WM_SYSKEYUP;

			lpemsg->paramL = 0x3812;
			break;

		    case 1:
			lpemsg->message = WM_KEYDOWN;
			lpemsg->paramL = 0x5028;
			lpemsg->paramH = 0x001;
			break;

		    case 2:
			lpemsg->message = WM_KEYDOWN;
			lpemsg->paramL = 0x5028;
			lpemsg->paramH = 0x001;
			break;

		    case 3:
			lpemsg->message = WM_KEYUP;
			lpemsg->paramL = 0x5028;
			lpemsg->paramH = 0x8001;
			break;

		    case 4:
			lpemsg->message = WM_KEYDOWN;
			lpemsg->paramL = 0x5028;
			lpemsg->paramH = 0x001;
			break;

		    case 5:
			lpemsg->message = WM_KEYDOWN;
			lpemsg->paramL = 0x5028;
			lpemsg->paramH = 0x001;

			/*
			 * We need to put in a pause to leave time for
			 * the menu to be drawn.
			 */

			return WAIT_A_WHILE;
			break;

		    case 6:
			lpemsg->message = WM_KEYDOWN;
			lpemsg->paramL = 0x5028;
			lpemsg->paramH = 0x001;
			break;

		    default:
			lpemsg->message = WM_KEYUP;
			lpemsg->paramL = 0x5028;
			lpemsg->paramH = 0x8001;
			cShownClicks = END_CLICKING;
			break;
		}
		return 0;
	    }
	    else if (!fAnimateClick) {
		if (ptSrc.x == ptDst.x && ptSrc.y == ptDst.y) {
		    fAnimateClick = TRUE;

		    if (fsClickType == ANIMATE_MOVE_CLICK) {
			cShownClicks = END_CLICKING;
			return ACT_NOW;
		    }
		    else {
			cShownClicks = FIRST_DN_CLICK_SHOW;

			return WAIT_A_WHILE;
		    }
		}

		else {	// keep moving the mouse
		    if (nJournalUpdateBitmap == 0) {

			if (ptSrc.x < ptDst.x)
			    ptSrc.x++;
			else if (ptSrc.x > ptDst.x)
			    ptSrc.x--;

			if (ptSrc.y < ptDst.y)
			    ptSrc.y++;
			else if (ptSrc.y > ptDst.y)
			    ptSrc.y--;

		    }
		    else {

			if (nJournalUpdateBitmap > 0 &&
				ptSrc.x + nJournalUpdateBitmap < ptDst.x)
			    ptSrc.x += nJournalUpdateBitmap;
			else if (ptSrc.x < ptDst.x)
			    ptSrc.x++;
			else if (ptSrc.x > ptDst.x)
			    ptSrc.x--;

			/*
			 * Since the y movement can be more then one, we
			 * need to prevent overshooting our target.
			 */

			if (nJournalUpdateBitmap < 0) {
			    ptSrc.y += nJournalUpdateBitmap;
			    if (ptSrc.y < ptDst.y)
				ptSrc.y = ptDst.y;
			}
			else {
			    ptSrc.y += nJournalUpdateBitmap;
			    if (ptSrc.y > ptDst.y)
				ptSrc.y = ptDst.y;
			}

			/*
			 * nJournalUpdateBitmap is the amount to move
			 * vertically one of the bitmaps in the bmpdata
			 * stack. The nJournalBitmapIndex variable is the
			 * index into the bmpdata stack for the bitmap to
			 * move.
			 */

			if (nJournalUpdateBitmap < 0) {

			    /*
			     * If we're moving up, just blit the hand
			     * bitmp into the new location. The bitmap is
			     * larger then can actually be displayed, so it
			     * will automatically erase itself.
			     */

			    MoveAndDisplayBitmap(nJournalBitmapIndexHand,
				0, nJournalUpdateBitmap);

			    /*
			     * For the group bitmap, we always have to
			     * erase what's uncovered.
			     */

			    if (nJournalBitmapIndexGroup >= 0) {

				CopyRect(&rc,
				    &bmpdata[nJournalBitmapIndexGroup].rc);

				/*
				 * nJournalUpdateBitmap is negative, so it
				 * while it looks as if we're adding, we're
				 * actually subtracting.
				 */

				rc.top = rc.bottom + nJournalUpdateBitmap;
				FillRect(hdcClient, &rc, hbrWhite);

				MoveAndDisplayBitmap(nJournalBitmapIndexGroup,
				    0, nJournalUpdateBitmap);
			    }
			}
			else {

			    // First erase the area about to be uncovered

			    CopyRect(&rc,
				&bmpdata[nJournalBitmapIndexHand].rc);
			    rc.bottom = rc.top + nJournalUpdateBitmap;
			    if (rc.right > nClientWidth)
				rc.right = nClientWidth;
//			    ClientRcToDesktopRc(&rc);
			    FillRect(hdcClient, &rc, hbrMousePad);

			    // Now blit the hand bitmap into its new position

			    MoveAndDisplayBitmap(nJournalBitmapIndexHand,
				0, nJournalUpdateBitmap);

			    if (nJournalBitmapIndexGroup >= 0) {

				// Erase the area about to be uncovered

				CopyRect(&rc,
				    &bmpdata[nJournalBitmapIndexGroup].rc);
				rc.bottom = rc.top + nJournalUpdateBitmap;
				FillRect(hdcClient, &rc, hbrWhite);

				// Display the group icon in its new position

				MoveAndDisplayBitmap(nJournalBitmapIndexGroup,
				    0, nJournalUpdateBitmap);
			    }
			}
		    }
		    return ACT_NOW;
		}
	    }
	    else if (fsClickType != ANIMATE_MOVE_CLICK) {

		// We're animating the click sequence

		switch (cShownClicks++) {

		    /*
		     * When we first depressed the mouse, we returned
		     * WAIT_A_WHILE, with the result that the
		     * message didn't actually get processed.
		     */

		    case FIRST_DN_CLICK_SHOW:
			lpemsg->message = WM_LBUTTONDOWN;
			return ACT_NOW;

		    case FIRST_DN_CLICK_PAUSE:
			SetCursor(hcurCurrent = hcurClicked);
			return WAIT_A_WHILE;

		    case FIRST_UP_CLICK_SHOW:
			SetCursor(hcurCurrent = hcurArrow);
			lpemsg->message = WM_LBUTTONUP;
			if (fsClickType == ANIMATE_SINGLE_CLICK)
			    cShownClicks = END_CLICKING;
			return ACT_NOW;

		    case FIRST_UP_CLICK_PAUSE:
			return WAIT_A_WHILE;

		    case SECOND_DN_CLICK_SHOW:
			lpemsg->message = WM_LBUTTONDOWN;
			return ACT_NOW;

		    case SECOND_DN_CLICK_PAUSE:
			SetCursor(hcurCurrent = hcurClicked);
			return WAIT_A_WHILE;	// pause...

		    default:
			SetCursor(hcurCurrent = hcurArrow);
			lpemsg->message = WM_LBUTTONUP;

			return ACT_NOW;
		}
	    }
	    else {
		return ACT_NOW;
	    }
	}
	else if (nCode == HC_SKIP) {
	    if (fsClickType == ANIMATE_ALT_KEYPRESS && cShownClicks > 0) {
		UnhookWindowsHook(WH_JOURNALPLAYBACK, lpfnJournalPlayback);
		PostNextScreenMessage();
	    }
	    else if (fsClickType == ANIMATE_DN_TWO &&
		    cShownClicks == END_CLICKING) {
		UnhookWindowsHook(WH_JOURNALPLAYBACK, lpfnJournalPlayback);
		PostNextScreenMessage();
	    }

	    else if (cShownClicks > SECOND_DN_CLICK_PAUSE + 1) {
		UnhookWindowsHook(WH_JOURNALPLAYBACK, lpfnJournalPlayback);
		PostMessage(hwndMaster, WMP_MOUSE_MOVED, 0, 0);
	    }
	}
    }

    // We do not call any other chained hook function -- we don't want
    // anything interfering with the tutorial at this point.

    return ACT_NOW;
}

/***************************************************************************

    FUNCTION:	StartTestNav

    PURPOSE:	Starts a timer for testing the forward/backward navigation
		buttons. The will step forward two screens, and then
		back one.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	07-Nov-1991 [ralphw]

***************************************************************************/

void _pascal StartTestNav(void)
{
    cNav = 2;	// go backwards first
    StartATimer(ID_TIMER_TEST_NAV, 2000);
    InvalidateRect(hwndButtonBar, NULL, TRUE);
}

/***************************************************************************

    FUNCTION:	TestNav

    PURPOSE:	Used for testing -- steps two screens forward, and one
		backwards

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	07-Nov-1991 [ralphw]

***************************************************************************/

#include "screen.h"

static void _pascal TestNav(void)
{
    if (idTimers & ~ID_TIMER_TEST_NAV)
	return; 	// disable while any other timer is active

#if LATER
    if (fsPromptHidden & SHOW_DEMO && fsPromptHidden & SHOW_CONTINUE) {
	doButtonCommand(IDBTN_CONTINUE);
	return;
    }
    else if (fsPromptHidden & SHOW_DEMO) {
	doButtonCommand(IDBTN_SHOWME);
	return;
    }
#endif

    // For internal testing, step one forward, and two back

    if (cNav >= 2) {
	cNav = 0;
	GoBackward();
    }
    else {
	GoForward();
	if (iScreen == SCREEN_TUTOR_END)
	    cNav = 2;
	else
	    cNav++;
    }

    if (iScreen == SCREEN_TUTOR_END)
	StopATimer(ID_TIMER_TEST_NAV);
}
