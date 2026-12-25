/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOMM
#define NOCTLMGR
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
#define NOSHOWWINDOW
#define NOSOUND
#define NOSYSCOMMANDS
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH

/* End AddDef created defines */

/*

    This module was taken from the control panel sources. Besides a general
    cleanup, modifications were made so that SetTime isn't called on every
    timer interval, and the reliance on a global hInst variable was removed
    so that the module can more easily be used in other applications.

    This module has been changed to be self-contained. Call
    RegisterArrowClass() before creating a spin-box window, and call
    UnregisterArrowClass() when the last window using the class is destroyed.

 */

#define STRICT

#include <windows.h>	// required for all Windows applications
#include "header.h"	// specific to this program

#define SHIFT_TO_DOUBLE 1
#define DOUBLECLICK	0
#define PRESSINVERT	1
#define POINTS_PER_ARROW  3
#define ARROWXAXIS	15
#define ARROWYAXIS	15
#define BTN_DN_ARROW_TIMER_INTERVAL 500
#define HIGH_SPEED_ARROW_TIMER_INTERVAL 100

#define UNKNOWNCOMMAND	1
#define OVERFLOW	2
#define UNDERFLOW	4

static POINT aptArrowUp[POINTS_PER_ARROW] = { 7, 1, 3, 5, 11, 5 };
static POINT aptArrowDown[POINTS_PER_ARROW] = { 7, 13, 3, 9, 11, 9 };

static UINT uRight;
static RECT rcUp, rcDown;
static PRECT prcUpOrDown;
static TIMERPROC lpArrowProc;
static HANDLE hwndParent;
static UINT uTimerSpeed;
static HINSTANCE hinstArrowApp;
static SZ txtArrowClassName[] = { "cparrow" };
static BOOL fRegistered;

static UINT _pascal UpOrDown(void);
static void _pascal InvertArrow(HWND hwndArrow, UINT uScroll);

/***************************************************************************

    FUNCTION:	UpOrDown

    PURPOSE:	Determine if the mouse is in the Up or the Down arrow box

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	17-Aug-1991 [ralphw]

***************************************************************************/

static UINT _pascal UpOrDown(void)
{
    POINT pt;
    UINT  uReturnValue;

    GetCursorPos(&pt);
    if (PtInRect(&rcUp, pt))
	uReturnValue = SB_LINEUP;
    else if (PtInRect(&rcDown, pt))
	uReturnValue = SB_LINEDOWN;
    else
	uReturnValue = (UINT) -1;     // -1, because SB_LINEUP == 0

    return uReturnValue;
}


/***************************************************************************

    FUNCTION:	ArrowTimerProc

    PURPOSE:	Send a WM_VSCROLL message at every timer interval

    RETURNS:

    COMMENTS:
	The first time an interval elapses, increase the timer speed. This
	way, when the button is first clicked, the scroll bar will move, and
	after a delay, it will then move more rapidly.

    MODIFICATION DATES:
	17-Aug-1991 [ralphw]
	    Modified from control-panel sources so that SetTimer isn't
	    called for every timer interval.

***************************************************************************/

UINT CALLBACK ArrowTimerProc(HWND hwnd, UINT uMsg, WPARAM idTimer, LPARAM dwTime)
{
    UINT uScroll;

    if ((uScroll = UpOrDown()) != (UINT) -1) {
	if (uRight == WM_RBUTTONDOWN)
	    uScroll += SB_PAGEUP - SB_LINEUP;
	SendMessage(hwndParent, WM_VSCROLL, uScroll,
	    MAKELPARAM(GetWindowWord(hwnd, GWW_ID), hwnd));
    }

    /*
     * Once the initial time has elapsed, reset the timer to a higher speed.
     * Don't need to call KillTimer(), because SetTimer() will reset the
     * existing timer.
     */

    if (uTimerSpeed != HIGH_SPEED_ARROW_TIMER_INTERVAL) {
	SetTimer(hwnd, (int) idTimer, HIGH_SPEED_ARROW_TIMER_INTERVAL,
	    lpArrowProc);
	uTimerSpeed = HIGH_SPEED_ARROW_TIMER_INTERVAL;
    }

    return 0;
}

/***************************************************************************

    FUNCTION:	ArrowControlProc

    PURPOSE:	Window procedure for the spin-button arrow control

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	17-Aug-1991 [ralphw]
	    Taken from control-panel sources

***************************************************************************/

LRESULT CALLBACK ArrowControlProc(HWND hwndArrow, UINT uMsg, WPARAM wParam,
    LPARAM lParam)
{
    PAINTSTRUCT ps;
    RECT	rcArrow;
    HBRUSH	hbr;
    int 	fUpDownOut;
    UINT	uScroll;

    switch (uMsg) {
	case WM_MOUSEMOVE:
	    if (uRight == 0)	// If not captured, don't worry about it
		break;

	    if (prcUpOrDown == &rcUp)
		fUpDownOut = SB_LINEUP;
	    else if (prcUpOrDown == &rcDown)
		fUpDownOut = SB_LINEDOWN;
	    else
		fUpDownOut = -1;

	    switch (uScroll = UpOrDown()) {
		case SB_LINEUP:
		    if (fUpDownOut == SB_LINEDOWN)
			InvertArrow(hwndArrow, SB_LINEDOWN);
		    if (fUpDownOut != SB_LINEUP)
			InvertArrow(hwndArrow, uScroll);
		    break;

		case SB_LINEDOWN:
		    if (fUpDownOut == SB_LINEUP)
			InvertArrow(hwndArrow, SB_LINEUP);
		    if (fUpDownOut != SB_LINEDOWN)
			InvertArrow(hwndArrow, uScroll);
		    break;

		default:
		    if (prcUpOrDown != NULL) {
			InvertArrow(hwndArrow, fUpDownOut);
			prcUpOrDown = NULL;
		    }
		    break;
	    }
	    break;

	case WM_RBUTTONDOWN:
	case WM_LBUTTONDOWN:
	    if (uRight != 0)	// ignore if we already got a button down
		break;
	    uRight = uMsg;
	    SetCapture(hwndArrow);
	    hwndParent = GetParent(hwndArrow);
	    GetWindowRect(hwndArrow, (LPRECT) &rcUp);
	    CopyRect((LPRECT)&rcDown, (LPRECT) &rcUp);
	    rcUp.bottom = (rcUp.top + rcUp.bottom) / 2;
	    rcDown.top = rcUp.bottom + 1;
	    uScroll = UpOrDown();
	    InvertArrow(hwndArrow, uScroll);
	    if (uMsg == WM_RBUTTONDOWN)
		uScroll += SB_PAGEUP - SB_LINEUP;
	    SendMessage(hwndParent, WM_VSCROLL, uScroll,
		MAKELPARAM(GetWindowWord(hwndArrow, GWW_ID), hwndArrow));

	    /*
	     * Start a timer with an initial delay. If the button is
	     * still down after that delay, the timer speed is increased.
	     * With each timer interval, we change the value (see
	     * ArrowTimerProc)
	     */

	    lpArrowProc = (FARPROC) MakeProcInstance((FARPROC) ArrowTimerProc,
		hinstArrowApp);
	    uTimerSpeed = BTN_DN_ARROW_TIMER_INTERVAL;
	    SetTimer(hwndArrow, GetWindowWord(hwndArrow, GWW_ID),
		uTimerSpeed, lpArrowProc);
	    break;

	case WM_LBUTTONUP:
	case WM_RBUTTONUP:
	    if ((uRight - WM_LBUTTONDOWN + WM_LBUTTONUP) == uMsg) {
		uRight = 0;
		ReleaseCapture();
		if (prcUpOrDown != NULL)
		    InvertArrow(hwndArrow,
			(UINT) (prcUpOrDown == &rcUp) ? SB_LINEUP : SB_LINEDOWN);
		if (lpArrowProc) {
		    SendMessage(hwndParent, WM_VSCROLL, SB_ENDSCROLL,
			MAKELPARAM(GetWindowWord(hwndArrow, GWW_ID), hwndArrow));
		    KillTimer(hwndArrow, GetWindowWord(hwndArrow, GWW_ID));
		    FreeProcInstance((FARPROC) lpArrowProc);
		    ReleaseCapture();
		    lpArrowProc = NULL;
		}
	    }
	    break;

	case WM_LBUTTONDBLCLK:
	    uScroll = UpOrDown() + SB_TOP - SB_LINEUP;
	    SendMessage(hwndParent, WM_VSCROLL, uScroll,
		MAKELPARAM(GetWindowWord(hwndArrow, GWW_ID), hwndArrow));
	    SendMessage(hwndParent, WM_VSCROLL, SB_ENDSCROLL,
		MAKELPARAM(GetWindowWord(hwndArrow, GWW_ID), hwndArrow));
	    break;

	case WM_RBUTTONDBLCLK:
	    uScroll = UpOrDown() + SB_THUMBPOSITION - SB_LINEUP;
	    SendMessage(hwndParent, WM_VSCROLL, uScroll,
		MAKELPARAM(GetWindowWord(hwndArrow, GWW_ID), hwndArrow));
	    SendMessage(hwndParent, WM_VSCROLL, SB_ENDSCROLL,
		MAKELPARAM(GetWindowWord(hwndArrow, GWW_ID), hwndArrow));
	    break;

	case WM_PAINT:
	    BeginPaint(hwndArrow, &ps);
	    GetClientRect(hwndArrow, (LPRECT) &rcArrow);
	    if ((hbr = CreateSolidBrush(GetSysColor(COLOR_BTNFACE))) != 0) {
		FillRect(ps.hdc, (LPRECT) &rcArrow, hbr);
		RemoveObject(&hbr);
	    }
	    hbr = SelectObject(ps.hdc, GetStockObject(BLACK_BRUSH));
	    SetTextColor(ps.hdc, GetSysColor(COLOR_WINDOWFRAME));

	    SetMapMode(ps.hdc, MM_ANISOTROPIC);
	    SetWindowOrg(ps.hdc, 0, 0);
	    SetWindowExt(ps.hdc, ARROWXAXIS, ARROWYAXIS);
	    SetViewportOrg(ps.hdc, 0, 0);
	    SetViewportExt(ps.hdc, RECT_WIDTH(rcArrow),
		RECT_HEIGHT(rcArrow));

	    MoveTo(ps.hdc, 0, (ARROWYAXIS / 2));
	    LineTo(ps.hdc, ARROWXAXIS, (ARROWYAXIS / 2));
	    Polygon(ps.hdc, (LPPOINT) aptArrowUp, POINTS_PER_ARROW);
	    Polygon(ps.hdc, (LPPOINT) aptArrowDown, POINTS_PER_ARROW);

	    SelectObject(ps.hdc, hbr);
	    EndPaint(hwndArrow, &ps);
	    break;

	default:
	    return(DefWindowProc(hwndArrow, uMsg, wParam, lParam));
    }
    return(0L);
}


/***************************************************************************

    FUNCTION:	RegisterArrowClass

    PURPOSE:	Register the cpArrow class for "spin" button control

    RETURNS:	Result of the registration

    COMMENTS:

    MODIFICATION DATES:
	16-Aug-1991 [ralphw]
	    Taken from control panel source, modified to save the instance
	    handle for when we create a timer. This eliminates the need
	    for a global instance handle with the name "hInst" if you use
	    this module.

***************************************************************************/

BOOL _pascal RegisterArrowClass(HINSTANCE hinst)
{
    WNDCLASS wcArrow;

    if (fRegistered)
	return TRUE;	// class already registered

    hinstArrowApp = hinst;

    wcArrow.lpfnWndProc   = ArrowControlProc;
    wcArrow.lpszClassName = txtArrowClassName;

    wcArrow.hInstance	  = hinst;
    wcArrow.hCursor	  = LoadCursor(NULL, IDC_ARROW);
    wcArrow.hIcon	  = NULL;
    wcArrow.lpszMenuName  = NULL;
    wcArrow.hbrBackground = NULL;
    wcArrow.style	  = CS_HREDRAW | CS_VREDRAW;
    wcArrow.cbClsExtra	  = 0;
    wcArrow.cbWndExtra	  = 0;

    return (fRegistered = RegisterClass(&wcArrow));
}


/***************************************************************************

    FUNCTION:	UnregisterArrowClass

    PURPOSE:	Remove the class

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	24-Aug-1991 [ralphw]

***************************************************************************/

void _pascal UnregisterArrowClass(void)
{
    UnregisterClass(txtArrowClassName, hinstArrowApp);
    fRegistered = FALSE;
}

/***************************************************************************

    FUNCTION:	ArrowVScrollProc

    PURPOSE:

    RETURNS:
	returns a short value of the final amount
	     the flags element in the pAVS struct is
		     0 if no problems found
	      OVERFLOW set if the change exceeded upper limit
		(limit is returned)
	     UNDERFLOW set if the change exceeded lower limit
		(limit is returned)
	UNKNOWNCOMMAND set if uScroll is not a known SB_* message

    COMMENTS:

	uScroll is an SB_* message
	nCurrent is the base value to change
	pAVS is a pointer to the structure containing change amounts
	      and limits to be used, along with a flags location for errors

	NOTE: Only one of OVERFLOW or UNDERFLOW may be set. If you send in
	    values that would allow both to be set, that's your problem.
	    Either can be set in combination with UNKNOWNCOMMAND (when the
	    command is not known and the input value is out of bounds).

    MODIFICATION DATES:
	16-Aug-1991 [ralphw]

***************************************************************************/

int _pascal ArrowVScrollProc(UINT uScroll, int nCurrent, ARROWVSCROLL *pAVS)
{
    int nDelta;

    /*
     * Find the message and put the relative change in nDelta. If the
     * message is an absolute change, put 0 in nDelta and set nCurrent to the
     * value specified. If the command is unknown, set error flag, set nDelta
     * to 0, and proceed through checks.
     */

    switch (uScroll) {
	case SB_LINEUP:
	    nDelta = pAVS->lineup;
	    break;
	case SB_LINEDOWN:
	    nDelta = pAVS->linedown;
	    break;
	case SB_PAGEUP:
	    nDelta = pAVS->pageup;
	    break;
	case SB_PAGEDOWN:
	    nDelta = pAVS->pagedown;
	    break;
	case SB_TOP:
	    nCurrent = pAVS->top;
	    nDelta = 0;
	    break;
	case SB_BOTTOM:
	    nCurrent = pAVS->bottom;
	    nDelta = 0;
	    break;
	case SB_THUMBTRACK:
	    nCurrent = pAVS->thumbtrack;
	    nDelta = 0;
	    break;
	case SB_THUMBPOSITION:
	    nCurrent = pAVS->thumbpos;
	    nDelta = 0;
	    break;
	case SB_ENDSCROLL:
	    nDelta = 0;
	    break;
	default:
	    pAVS->flags = UNKNOWNCOMMAND;
	    nDelta = 0;
	    break;
    }
    if (nCurrent + nDelta > pAVS->top) {
	nCurrent = pAVS->top;
	nDelta = 0;
	pAVS->flags = OVERFLOW;
    }
    else if (nCurrent + nDelta < pAVS->bottom) {
	nCurrent = pAVS->bottom;
	nDelta = 0;
	pAVS->flags = UNDERFLOW;
    }
    else
	pAVS->flags = 0;

    return(nCurrent + nDelta);
}

/***************************************************************************

    FUNCTION:	InvertArrow

    PURPOSE:	Invert the arrow box while it is depressed

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	17-Aug-1991 [ralphw]

***************************************************************************/

static void _pascal InvertArrow(HWND hwndArrow, UINT uScroll)
{
    HDC hdc;

    prcUpOrDown = (uScroll == SB_LINEUP) ? &rcUp : &rcDown;
    hdc = GetDC(hwndArrow);
    ScreenToClient(hwndArrow, (LPPOINT) &(prcUpOrDown->left));
    ScreenToClient(hwndArrow, (LPPOINT) &(prcUpOrDown->right));
    InvertRect(hdc, prcUpOrDown);
    ClientToScreen(hwndArrow, (LPPOINT) &(prcUpOrDown->left));
    ClientToScreen(hwndArrow, (LPPOINT) &(prcUpOrDown->right));
    ReleaseDC(hwndArrow, hdc);
    ValidateRect(hwndArrow, prcUpOrDown);

    return;
}
