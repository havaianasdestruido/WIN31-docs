/****************************************************************************

    MODULE: helper.c

    PURPOSE: Contains various 'helper' functions

    COMMENTS:
	This module is NOT compiler with -Gw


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
#define NOWINMESSAGES
#define NOWINOFFSETS

/* End AddDef created defines */

#define OEMRESOURCE	// Include OBM_ constants

#define STRICT

#include <windows.h>
#include <ctype.h>
#include "header.h"
#include "help.h"
#include "text.h"	// text typedefs and defines
#include "dialogs.h"
#include "screen.h"
#include "defines.h"
#include "menu.h"

/***************************************************************************

    FUNCTION:	ProcessInputCharacter

    PURPOSE:	Process characters sent to master window

    RETURNS:	None

    COMMENTS:

    MODIFICATION DATES:
	08-Jun-1991 [ralphw]

***************************************************************************/

static UINT PreEscapeQuery = (UINT) -1;

#ifdef PRIVATE
extern UINT uArrowType;        // used for debugging
extern RECT rcArrowObject;     // used for debugging
extern UINT uFontWidth;
#endif

// In order to get the keys to change in non-English versions, we use indexes
// into a string to get the appropriate key.

#define SKEY_R	0
#define SKEY_L	1
#define SKEY_W	2
#define SKEY_M	3
#define SKEY_Y	4

void _pascal ProcessInputCharacter(HWND hwnd, UINT uChar)
{
    UINT wSaveQueryType = uQueryType;
    BOOL fPreviousError = (pparaError != NULL);
    RECT rc;

    uChar = toupper(uChar);

#ifdef PRIVATE

    if (uChar == 6) {	   // CTRL+F
	UINT index;
	HBRUSH hbr = CreateSolidBrush(RGB(255, 0, 0));

	for (index = 0; pparaMaster[index] != NULL; index++)
	    FrameRect(hdcClient, &pparaMaster[index]->rc, hbr);
	if (pparaError != NULL) {
	    for (index = 0; pparaError[index] != NULL; index++)
		FrameRect(hdcClient, &pparaError[index]->rc, hbr);
	}
	REMOVEOBJECT(&hbr);
	return;
    }

#endif

    RemoveErrorMsg();	       // Remove any existing error message

#ifdef PRIVATE

    if (uChar == 1) {	       // CTRL+A brings up super-menu
	if (iScreen == SCREEN_TUTOR_INTRO) {
	    iScreen = SCREEN_WIN_SECTION_INTRO;
	    uQueryType = QUERY_NONE;
	    NextScreen();
	    UpdateWindow(hwndClient);
	}
	uQueryType = QUERY_NONE;
	MenuChange(DoDialogBox(IDDLG_SELECT_LESSON, hwnd, ChooseLesson));
	return;
    }

#ifdef DEBUG
    else if (uChar == 2) {	// CTRL+B -- debugging break
	DebugBreak();
	return;
    }
#endif

    else if (uChar == 3) {	// CTRL+C: display count of current bitmaps
	int i;

	szErrorBuf[0] = '\0';
	for (i = 0; i < MAX_BITMAPS; i++) {
	    if (bmpdata[i].hbmp != NULL)
		sprintf(szErrorBuf + strlen(szErrorBuf), "%d: %s\n", i,
		    (bmpdata[i].fNoDisplay) ? "Not displayed" : "Displayed");
	}
	sprintf(szErrorBuf + strlen(szErrorBuf),
	    "Expect double-click: %s\ncClicks: %d\n",
	    (fExpectDoubleClick ? "Yes" : "No"), cClicks);

	MessageBox(NULL, szErrorBuf, "Debugging information", MB_OK);
	return;
    }

    else if (uChar == 4) {	// CTRL+D: run to next demo
	while (!(fsPromptHidden & SHOW_DEMO) && iScreen < SCREEN_TUTOR_END)
	    NextScreen();
	doShowMe();
	return;
    }

    else if (uChar == 5) {	// CTRL+E
	SetShowVersion("&This &is &a &Test");
	return;
    }

    else if (uChar == 7) {	// CTRL+G
	return;
    }

    else if (uChar == 9) {	// CTRL+I wider fonts
	if (uFontWidth != 0) {
	    LocalFree((HLOCAL) txtHelv);
	    txtHelv = AllocateResourceString(IDS_HELV);
	    uFontWidth = 0;
	}
	else {
	    LocalFree((HLOCAL) txtHelv);
	    txtHelv = AllocateResourceString(IDS_ARIAL);
	    uFontWidth = 10;
	}
	REMOVEOBJECT(&hfontHelv10Normal);
	hfontHelv10Normal = CreateLogFont(hdcClient, txtHelv, 10,
	    FALSE, FALSE);
	GoForward();
	GoBackward();
	return;
    }

    else if (uChar == 14) {	 // CTRL+N: run navigation test
	if (idTimers & ID_TIMER_TEST_NAV)
	    StopATimer(ID_TIMER_TEST_NAV);
	else
	    StartTestNav();
	return;
    }

    else if (uChar == 16) {	 // CTRL+P: force repaint of entire screen
	InvalidateRect(hwndClient, NULL, TRUE);
	return;
    }

    else if (uChar == 23) {	// CTRL+W
	if (!fCapturing)
	    SaveAllScreens();
	else
	    fCapturing = FALSE;
	return;
    }

#endif

    if (uChar == VK_ESCAPE) {
	// Escape will cancel an error/query message

	if (!fPreviousError) {
	    PreEscapeQuery = uQueryType;
	    CreateErrorMsg(IDH_QUERY_EXIT_KEY);
	    uQueryType = QUERY_EXIT;
	    return;
	}
	else if (wSaveQueryType == QUERY_MOUSE_SWAP) {
	    uQueryType = wSaveQueryType = QUERY_NONE;
	    PreEscapeQuery = (UINT) -1;
	}
    }

    if (!fPreviousError &&
	    wSaveQueryType == QUERY_WHICH_HAND &&
	    uChar != (UINT) txtKeyString[SKEY_R] &&
	    uChar != (UINT) txtKeyString[SKEY_L] && uChar != VK_ESCAPE) {
	CreateErrorMsg(IDS_PRESS_R_OR_L);
	return;
    }
    else if (!fPreviousError &&
	    wSaveQueryType == QUERY_SECTION &&
	    uChar != (UINT) txtKeyString[SKEY_W] &&
	    uChar != (UINT) txtKeyString[SKEY_M]) {
	CreateErrorMsg(IDS_PRESS_W_OR_M);
	return;
    }

    if (uChar == (UINT) txtKeyString[SKEY_Y]) {
	if (fPreviousError) {
	    switch (wSaveQueryType) {
		case QUERY_EXIT:
		    StandardNavCleanup();
		    if (fOrgMouseSwapped != fMouseSwapped) {

			// Erase everything in the background

			GetWindowRect(hwndClient, &rc);
			DesktopRcToClientRc(&rc);

			// Satisfy any outstanding paint requests

			UpdateWindow(hwndClient);

			// Now erase the whole window

			FillRect(hdcClient, &rc, hbrWhite);

			if (MessageBox(NULL, GetStringResource((fMouseSwapped) ?
				IDH_QUERY_RIGHT_SWAP : IDH_QUERY_LEFT_SWAP),
				txtZeroLength, MB_YESNO) != IDYES) {
			    SwapMouseButton(fOrgMouseSwapped);
			}
			fOrgMouseSwapped = fMouseSwapped;
		    }
		    DestroyWindow(hwndMaster);
		    return;

		case QUERY_MOUSE_SWAP:
		    fMouseSwapped = (fMouseSwapped) ? FALSE : TRUE;
		    SwapMouseButton(fMouseSwapped);
		    RemoveErrorMsg();
		    uQueryType = wSaveQueryType = QUERY_NONE;
		    return;

		case QUERY_NONE:
		    CreateErrorMsg(IDS_PRESS_ENTER);
		    return;

#ifdef DBL_DEMO
		case QUERY_DBL_PRACTICE:
		    InitDblClickLesson();
		    uQueryType = wSaveQueryType = QUERY_NONE;
		    return;
#endif
	    }
	}
    }
    else if (uChar == (UINT) txtKeyString[SKEY_L]) {
	if (wSaveQueryType != QUERY_WHICH_HAND &&
		wSaveQueryType != QUERY_MOUSE_SWAP) {
	    uQueryType = wSaveQueryType;
	    return;
	}
	if (wSaveQueryType == QUERY_WHICH_HAND) {

	    // We assume left handers will use the right mouse button

	    if (!fMouseSwapped) {
		fMouseSwapped = (fMouseSwapped) ? FALSE : TRUE;
		SwapMouseButton(fMouseSwapped);
	    }
	    uQueryType = QUERY_NONE;
	    NextScreen();
	    return;
	}
	else {
	    if (fMouseSwapped) {
		fMouseSwapped = (fMouseSwapped) ? FALSE : TRUE;
		SwapMouseButton(fMouseSwapped);
	    }
	}
    }
    else if (uChar == (UINT) txtKeyString[SKEY_R]) {
	if (wSaveQueryType != QUERY_WHICH_HAND &&
		wSaveQueryType != QUERY_MOUSE_SWAP) {
	    uQueryType = wSaveQueryType;
	    return;
	}
	if (wSaveQueryType == QUERY_WHICH_HAND) {

	    // Right handers normally use the left button

	    if (fMouseSwapped) {
		fMouseSwapped = (fMouseSwapped) ? FALSE : TRUE;
		SwapMouseButton(fMouseSwapped);
	    }
	    uQueryType = QUERY_NONE;
	    NextScreen();
	    return;
	}
	else {
	    if (!fMouseSwapped) {
		fMouseSwapped = (fMouseSwapped) ? FALSE : TRUE;
		SwapMouseButton(fMouseSwapped);
	    }
	}
    }
    else if (uChar == (UINT) txtKeyString[SKEY_M]) {
	if (wSaveQueryType == QUERY_SECTION) {
	    iScreen = SCREEN_MOUSE_INTRO1;
	    uQueryType = QUERY_NONE;
	    NextScreen();
	    return;
	}
    }
    else if (uChar == (UINT) txtKeyString[SKEY_W]) {
	if (wSaveQueryType == QUERY_SECTION) {
	    iScreen = SCREEN_WIN_SECTION_INTRO;
	    uQueryType = QUERY_NONE;

	    /*
	     * The preloaded bitmap is for the mouse section, so we must
	     * discard it before moving to the Windows section.
	     */

	    REMOVEOBJECT(&bpdPreload.hbmp);
	    idPreloadBitmap = 0;
	    NextScreen();
	    return;
	}
    }
    else {
	switch ((UINT) uChar) {
	    case VK_RETURN:
#if 0
		if (iScreen == SCREEN_CLICK_INTRO) {
		    if (!fPreviousError) {
			CreateErrorMsg(IDS_MUST_CONNECT);
			return;
		    }
		    break;
		}
#endif
		if (wSaveQueryType != QUERY_NONE)
		    break;	    // ENTER not accepted during a query
		else {
DoButton:
		    if (iScreen == SCREEN_MOUSE_END + 1) {
			doButtonCommand(IDBTN_GO_ON);
			return;
		    }
		    else if (iScreen == SCREEN_TUTOR_END + 1) {
			doButtonCommand(IDBTN_EXIT_TUTORIAL);
			return;
		    }

		    if (iScreen == SCREEN_MOUSE_INTRO1 ||
			    iScreen == SCREEN_MOUSE_INTRO3 ||
			    iScreen == SCREEN_POINTER_INTRO2 ||
			    iScreen == SCREEN_POINTER_INTRO3 ||
			    iScreen == SCREEN_FOCUS_EXPLAIN ||
			    iScreen == SCREEN_WIN_SECTION_INTRO ||
			    iScreen == SCREEN_CONNECT_DOTS
				) {
			NextScreen();
			return;
		    }
		    else if (hwndDemo != NULL) {
			if (IsWindowVisible(hwndDemo) &&
				!IsWindowVisible(hwndContinue)) {
			    if (fShowingToMe)
				NextShowMe();
			    else
				doShowMe();
			}
			else if (IsWindowVisible(hwndContinue)) {
			    if (fShowingToMe)
				NextShowMe();
			    else
				NextScreen();
			}
			return;
		    }
		    else if (hwndExit != NULL) {
			ProcessInputCharacter(hwnd, VK_ESCAPE);
			return;
		    }
		}
		break;

	    case VK_SPACE:
		if (wSaveQueryType != QUERY_NONE || fPreviousError)
		    break;
		goto DoButton;

	    case VK_BACK:
		if (iScreen == SCREEN_SIZING)
		    CreateErrorMsg(IDH_LAST_CONTEXT);
		break;

	    default:
		if (!fPreviousError) {
		    if (iScreen >= FIRST_WIN_SCREEN)
			doHint(0);
#if 0
		    else
			CreateErrorMsg(IDS_PRESS_ENTER);
#endif
		}
		break;
	}
    }

    if (fPreviousError) {
	if (PreEscapeQuery != (UINT) -1) {
	    uQueryType = PreEscapeQuery;
	    PreEscapeQuery = (UINT) -1;
	}
	else
	    uQueryType = wSaveQueryType;	// restore query
    }
}

/***************************************************************************

    FUNCTION:	doButtonCommand

    PURPOSE:	Called in response to a WM_COMMAND message with the
		button id passed via the idButton parameter.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	18-Sep-1991 [ralphw]

***************************************************************************/

void _pascal doButtonCommand(UINT idButton)
{
    int i;

    RemoveErrorMsg();	// Remove any error message
    if (fDrawCue)
	RemoveCueMsg();

    switch (idButton) {
	case IDBTN_CONTINUE:
	    if (fShowingToMe)
		NextShowMe();
	    else {
		if (fShowSection) {
		    for (i = INDEX_BTN_BACK; i <= INDEX_BTN_FWD; i++)
			EnableWindow(ahwndNavButtons[i], TRUE);
		}
		fShowSection = FALSE;
		if (fsBusyHint == 0)
		    NextScreen();
		else
		    ChangeBusyHint();
	    }

	    break;

	case IDBTN_INSTRUCTIONS:
	    DoDialogBox(IDDLG_INSTRUCTIONS, hwndClient, InstructionDlgProc);
	    fsCurDialog = 0;
	    hwndCurDlg = NULL;
	    break;

	case IDBTN_SHOWME:
	    if (fShownToMe && !fShowSection)
		NextScreen();	// so the screen gets setup correctly
	    doShowMe();
	    break;

	case IDBTN_GO_ON:
	    DestroyMouseEndButtons();
	    iScreen = SCREEN_WIN_SECTION_INTRO;
	    fShowSection = fShowingToMe = FALSE;
	    NextScreen();
	    break;

	case IDBTN_MENU:
	    RemoveErrorMsg();
	    MenuChange(DoDialogBox(IDDLG_MENU, hwndClient, MenuDlgProc));
	    fsCurDialog = 0;
	    hwndCurDlg = NULL;
	    break;

	case IDBTN_FORWARD:
	    GoForward();
	    break;

	case IDBTN_BACK:
	    if (fShownToMe && hwndDemo != NULL && IsWindowVisible(hwndDemo)) {
		RestoreDemoButton();
		NextScreen();
	    }
	    else
		GoBackward();
	    break;

	case IDBTN_EXIT_TUTORIAL:
	    PostMessage(hwndClient, WM_CHAR, VK_ESCAPE, 0);
	    SetFocus(hwndClient);
	    break;

	case IDBTN_REPEAT_MOUSE:
	case IDBTN_RESTART:
	    MenuChange(CHG_RESTART);
	    break;

	default:
	    wassert("Unknown button id" == NULL);
	    break;
    }
}

/***************************************************************************

    FUNCTION:	DrawWindowFrame

    PURPOSE:	Draws a window frame border

    RETURNS:

    COMMENTS:
	It is assumed the the supplied rectangle includes the border

    MODIFICATION DATES:
	28-Jun-1991 [ralphw]
	02-Jul-1991 [ralphw]
	    Change frame-drawing algorithm

***************************************************************************/

void _pascal DrawWindowFrame(HDC hdc, const PRECT prc, BOOL fDither)
{
    HPEN hpenOld;
    RECT rc, rcFrame;
    int i;

    CopyRect(&rc, prc);
    InflateRect(&rc, FRAME_BORDER_WIDTH, FRAME_BORDER_WIDTH);

    // Beats me as to why, but the increment is required...

    rc.left++;
    rc.top++;

    CopyRect(&rcFrame, &rc);

    // Draw outside border

    FrameRect(hdc, &rc, ((fDither) ? hbrDitherBlack : hbrBlack));
    for (i = FRAME_BORDER_WIDTH - 2; i > 0; i--) {
	InflateRect(&rc, -1, -1);

	// draw interior

	FrameRect(hdc, &rc, ((fDither) ? hbrDitherLtGray : hbrLtGray));
    }
    InflateRect(&rc, -1, -1);

    // Draw inside border

    FrameRect(hdc, &rc, ((fDither) ? hbrDitherBlack : hbrBlack));

    // Draw the lines separating the corners

    hpenOld = SelectObject(hdc, GetStockObject(BLACK_PEN));

    MoveTo(hdc, rcFrame.left, rc.top + uHeightTitleBmp);
    LineTo(hdc, rc.left, rc.top + uHeightTitleBmp);

    MoveTo(hdc, rc.left + uWidthTitleBmp, rcFrame.top);
    LineTo(hdc, rc.left + uWidthTitleBmp, rc.top);

    MoveTo(hdc, rc.right - uWidthTitleBmp - 1, rcFrame.top);
    LineTo(hdc, rc.right - uWidthTitleBmp - 1, rc.top);

    MoveTo(hdc, rc.right, rc.top + uHeightTitleBmp);
    LineTo(hdc, rcFrame.right, rc.top + uHeightTitleBmp);

    MoveTo(hdc, rc.right, rc.bottom - uHeightTitleBmp);
    LineTo(hdc, rcFrame.right, rc.bottom - uHeightTitleBmp);

    MoveTo(hdc, rc.right - uWidthTitleBmp, rc.bottom);
    LineTo(hdc, rc.right - uWidthTitleBmp, rcFrame.bottom);

    MoveTo(hdc, rc.left + uWidthTitleBmp, rc.bottom);
    LineTo(hdc, rc.left + uWidthTitleBmp, rcFrame.bottom);

    MoveTo(hdc, rcFrame.left, rc.bottom - uHeightTitleBmp);
    LineTo(hdc, rc.left, rc.bottom - uHeightTitleBmp);

    SelectObject(hdc, hpenOld);
}

/***************************************************************************

    FUNCTION:	CreateBitmapInfoStruct

    PURPOSE:	Given the handle of a bitmap, create a locally allocated
		pointer to a BITMAPINFO structure.

    RETURNS:	Local fixed pointer to a BITMAPINFO structure.

    COMMENTS:
	Assumes a function called ReportProblem(id) that will report errors.
	Assumes the following string resource id:

	    IDS_OUT_OF_MEMORY

    MODIFICATION DATES:
	08-Aug-1991
	    Created.

***************************************************************************/

PBITMAPINFO _pascal CreateBitmapInfoStruct(HBITMAP hbmp)
{
    BITMAP	bmp;
    PBITMAPINFO pbmi;
    UINT	cClrBits;

    GetObject(hbmp, sizeof(BITMAP), (LPSTR) &bmp);
//    cClrBits = 1 << (UINT) (bmp.bmPlanes * bmp.bmBitsPixel);
    cClrBits = 1 << (UINT) (1 * 4);

    if ((pbmi = (PBITMAPINFO) LocalAlloc(LPTR, sizeof(BITMAPINFOHEADER) +
	    sizeof(RGBQUAD) * cClrBits)) == NULL) {
	return NULL;
    }

    pbmi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    pbmi->bmiHeader.biWidth = bmp.bmWidth;
    pbmi->bmiHeader.biHeight = bmp.bmHeight;

    /*
     * Note that these values are reversed from the BITMAP structure
     * values
     */

//    pbmi->bmiHeader.biPlanes = bmp.bmBitsPixel;
//    pbmi->bmiHeader.biBitCount = bmp.bmPlanes;

    // Force 16-color mode

    pbmi->bmiHeader.biPlanes = 1;
    pbmi->bmiHeader.biBitCount = 4;

    pbmi->bmiHeader.biCompression = BI_RGB;
    pbmi->bmiHeader.biSizeImage =
	(pbmi->bmiHeader.biWidth + 7) / 8 *
	pbmi->bmiHeader.biHeight * cClrBits;

    /* Leave everything else zero'd out */

    return pbmi;
}

/***************************************************************************

    FUNCTION:	DisplayMasterBitmaps

    PURPOSE:	Display any bitmaps destined for the master window

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	21-Jun-1991 [ralphw]
	28-Aug-1991 [ralphw]
	    Draw the bitmaps in reverse order that they were added to
	    the array.

***************************************************************************/

void _pascal DisplayMasterBitmaps(const PPAINTSTRUCT ppaint)
{
    int i;

    for (i = MAX_BITMAPS - 1; i >= 0; i--) {
	if (bmpdata[i].hbmp != NULL &&
		IsRectInRect(&ppaint->rcPaint, &bmpdata[i].rc) &&
		!bmpdata[i].fNoDisplay) {
	    BlitToDC(ppaint->hdc, hdcMemory, bmpdata[i].hbmp, &bmpdata[i].rc);
	}
    }
}

/***************************************************************************

    FUNCTION:	PushBitmaps

    PURPOSE:	Pushes all current bitmaps one down into the array of
		bitmaps

    RETURNS:

    COMMENTS:
	Bitmaps are drawn in reverse order -- so to draw a second bitmap
	on top of any current bitmaps, first push the bitmaps before
	loading the new bitmap.

    MODIFICATION DATES:
	03-Sep-1991 [ralphw]

***************************************************************************/

void _pascal PushBitmaps(void)
{
    int i;

    wassert(bmpdata[MAX_BITMAPS - 1].hbmp == NULL);
    for (i = MAX_BITMAPS - 1; i >= 0; i--) {
	if (bmpdata[i].hbmp != NULL)
	    memcpy(&bmpdata[i + 1], &bmpdata[i], sizeof(BMPDATA));
    }

    // Now clear the first bitmap position

    memset(&bmpdata[0], 0, sizeof(BMPDATA));
}


/***************************************************************************

    FUNCTION:	PopBitmaps

    PURPOSE:	The opposite of PushBitmaps, this one deletes the topmost
		bitmap, and moves the rest up one index.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	06-Sep-1991 [ralphw]

***************************************************************************/

void _pascal PopBitmaps(void)
{
    int i;

    if (bmpdata[0].hbmp != NULL) {
	InvalidateRect(hwndClient, &bmpdata[0].rc, TRUE);
	REMOVEOBJECT(&bmpdata[0].hbmp);
    }

    for (i = 1; i < MAX_BITMAPS; i++)
	memcpy(&bmpdata[i - 1], &bmpdata[i], sizeof(BMPDATA));
}

#ifdef USED

/***************************************************************************

    FUNCTION:	FlipBitmapPosition

    PURPOSE:	Change the position of two bitmaps

    RETURNS:

    COMMENTS:
	Used to flip Write and OpenDlg bitmaps

    MODIFICATION DATES:
	09-Dec-1991 [ralphw]

***************************************************************************/

void _pascal FlipBitmapPosition(int index1, int index2)
{
    BMPDATA bpdTmp;

    memcpy(&bpdTmp, &bmpdata[index1], sizeof(BMPDATA));
    memcpy(&bmpdata[index1], &bmpdata[index2], sizeof(BMPDATA));
    memcpy(&bmpdata[index1], &bpdTmp, sizeof(BMPDATA));
}

#endif

/***************************************************************************

    FUNCTION:	GetGoldenMeanRect

    PURPOSE:	Fill in dimensions of the rectangle such that the left,
		right and top are positioned at the "Golden Mean" point
		which is 2/3 from the bottom, and centered in the middle

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	30-Jun-1991 [ralphw]
	26-Sep-1991 [ralphw]
	    At designers request, the error message is no longer at the
	    golden mean point.

***************************************************************************/

void _pascal GetGoldenMeanRect(HWND hwnd, PRECT prc)
{
    GetWindowRect(hwnd, prc);
    DesktopRcToClientRc(prc);
    prc->left += (PRECT_WIDTH(prc) / 3);
    prc->top += (PRECT_HEIGHT(prc) / 3);
    prc->right -= (PRECT_WIDTH(prc) / 3);
}

/***************************************************************************

    FUNCTION:	RemoveCueMsg

    PURPOSE:	Removes the current cue message

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	26-Sep-1991 [ralphw]

***************************************************************************/

void _pascal RemoveCueMsg(void)
{
    BOOL fSaveNoRedrawBackground;

    fDrawCue = FALSE;

    /*
     * Invalidate the main window in case the cue extends outside of the
     * client window on hi-res screens. This will automatically invalidate
     * the portion of the client window that is affected by rcCue.
     */

    InvalidateRect(hwndMaster, &rcCue, TRUE);

    /*
     * The most reliable way to repaint the affected portion of a dialog
     * box is to redraw the whole thing.
     */

    if (hwndCurDlg != NULL) {
	InvalidateRect(hwndCurDlg, NULL, TRUE);

	/*
	 * We have to update the dialog box immediately, because we may be
	 * drawing a new cue. The new cue would end up being drawn before
	 * the dialog box got repainted if we didn't update it now, and
	 * since the cue draws to the desktop, it would get erased.
	 */

	UpdateWindow(hwndCurDlg);
    }

    /*
     * Cues paint on the desktop covering up everything, including
     * the windows. To redraw the window, not only must the window's
     * client area be redrawn, but also the window's borders, caption,
     * menu, etc.
     */

    if (hwndProgman != NULL && IsWindowVisible(hwndProgman)) {
	InvalidateRect(hwndProgman, NULL, TRUE);

	// Paint the non-client area

	ShowWindow(hwndProgman, SW_HIDE);
	ShowWindow(hwndProgman, SW_SHOW);
	UpdateWindow(hwndProgman);
    }
    if (hwndWrite != NULL && IsWindowVisible(hwndWrite)) {
	InvalidateRect(hwndWrite, NULL, TRUE);

	// Paint the non-client area

	ShowWindow(hwndWrite, SW_HIDE);
	ShowWindow(hwndWrite, SW_SHOW);
	UpdateWindow(hwndWrite);
    }
    if (hwndDlgOpen != NULL && IsWindowVisible(hwndDlgOpen)) {
	InvalidateRect(hwndDlgOpen, NULL, TRUE);

	// Paint the non-client area

	ShowWindow(hwndDlgOpen, SW_HIDE);
	ShowWindow(hwndDlgOpen, SW_SHOW);
	UpdateWindow(hwndDlgOpen);
    }

    // This works, but why???

    fSaveNoRedrawBackground = fNoRedrawBackground;
    fNoRedrawBackground = FALSE;
    UpdateWindow(hwndClient);
    fNoRedrawBackground = fSaveNoRedrawBackground;
}


/***************************************************************************

    FUNCTION:	ExpectDoubleClick

    PURPOSE:	Initialize variables in preparation for an expected
		double-click.

    RETURNS:

    COMMENTS:
	The hwnd parameter contains the window handle of the window that
	should receive the double-click.

    MODIFICATION DATES:
	23-Oct-1991 [ralphw]

***************************************************************************/

void _pascal ExpectDoubleClick(HWND hwnd)
{
    cClicks = 0;
    fExpectDoubleClick = TRUE;
    fShownDoubleClickWarning = FALSE;
    hwndDlbClick = hwnd;
}


/***************************************************************************

    FUNCTION:	ProcessDblButtonUp

    PURPOSE:	Process a button-up message when a double-click was
		expected.

    RETURNS:	TRUE if window proc should continue processing the message

    COMMENTS:
	If fExpectDoubleClick is TRUE, and the sender's window handle is the
	same as the window handle that should be receiving the double-click,
	then check to see if this is a second up-button, in which case tell
	the user to click faster. If it happens a second time, then ask the
	user if they want to take the remedial loop.

    MODIFICATION DATES:
	23-Oct-1991 [ralphw]

***************************************************************************/
static POINT ptLast, ptCur;

BOOL _pascal ProcessButtonUp(HWND hwnd)
{
    // If an error was displayed, the click dismisses the error box

    if (pparaError != NULL) {
	RemoveErrorMsg();
	cClicks = 0;
	return FALSE;
    }

    if (fExpectDoubleClick) {
	if (hwnd == hwndDlbClick) {
	    if (cClicks == 1) {
		cClicks = 0;
		if (fDrawCue && iLesson != LESSON_DOUBLE_CLICK)
		    RemoveCueMsg();

		/*
		 * If the mouse has moved between clicks, then start over.
		 */

		GetCursorPos(&ptCur);
		if (ptLast.x != ptCur.x || ptLast.y != ptCur.y)
		    return TRUE;

#ifdef DBL_DEMO
		if (fShownDoubleClickWarning) {
		    uQueryType = QUERY_DBL_PRACTICE;
		    CreateErrorMsg(IDH_DC_PRACTICE);
		    ExpectDoubleClick(hwnd);	// clear variables
		    return FALSE;
		}
		else {
#else
                {
#endif
		    CreateErrorMsg(IDH_DC_ERROR);
		    fShownDoubleClickWarning = TRUE;
		    return FALSE;
		}
	    }
	    else {
		GetCursorPos(&ptLast);
		cClicks++;
	    }
	}
	else if (iScreen > FIRST_WIN_SCREEN) {
	    DS("Clicked in wrong window\n");
	    doHint(0);	 // user clicked outside of the window
	}
    }
    return TRUE;
}

/***************************************************************************

    FUNCTION:	SetTextDimensions

    PURPOSE:	Set text window dimensions

    RETURNS:

    COMMENTS:
	Note that the SCREEN_ constant shown here is for the screen
	preceeding the one shown on the status bar in the private version,
	with the exception of the Demos, where it is the same SCREEN_
	constant that was displayed when doShowMe() was called.

    MODIFICATION DATES:
	25-Aug-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR SetRcMainText(int left, int top, int right);

void _pascal SetTextDimensions(void)
{
    RECT rc;

    switch (iScreen) {
	case SCREEN_POINTER_INTRO1:
	case SCREEN_POINTER_INTRO2:
	    SetRcMainText(305, 20, nClientWidth - 40);
	    break;

	case SCREEN_DRAG_DOIT - 1:
	    SetRcMainText(343, 20, nClientWidth - 40);
	    break;

	case SCREEN_WIN_SECTION_INTRO:
	    SetRcMainText(30, 64, 30 + 220);
	    break;

	case SCREEN_PROG_INTRO:
	    SetRcMainText(30, 38, 30 + 220);
	    break;

	case SCREEN_OPEN_GROUP:
	    if (fShownToMe)
		SetRcMainText(30, 146, 30 + 220);
	    else
		SetRcMainText(30, 146, 30 + 220);
	    break;

	case SCREEN_OPEN_GROUP_SUMMARY:
	    if (fShowSection)
		SetRcMainText(82, 270, 82 + 259);   // IDH_SHOWME_OPEN_GROUP
	    else
		SetRcMainText(174, 250, 467);
	    break;

	case SCREEN_APP_OPEN:
	    if (fShownToMe)
		SetRcMainText(30, 127, 30 + 220);
	    else
		SetRcMainText(30, 57, 30 + 220);
	    break;

	case SCREEN_APP_OPEN_SUMMARY:
	    if (fShowSection)
		SetRcMainText(191, 215, 450);	// IDH_SHOWME_OPEN_ACC
	    else
		SetRcMainText(121, 225, 374);
	    break;

	case SCREEN_MAX_INTRO:
	    SetRcMainText(167, 194, 167 + 220);
	    break;

	case SCREEN_MAX_BUTTON_INTRO:
	    SetRcMainText(193, 151, 193 + 259);
	    break;

	case SCREEN_MAX_BUTTON:
	    if (fShownToMe)
		SetRcMainText(30, 79, 30 + 259);
	    else
		SetRcMainText(30, 125, 30 + 220);
	    break;

	case SCREEN_MAX_BUTTON_SUMMARY:
	    if (fShowSection)
		SetRcMainText(327, 179, 511);
	    else
		SetRcMainText(164, 142, 489);
	    break;

	case SCREEN_RESTORE_INTRO:
	    SetRcMainText(333, 76, 557);
	    break;

	case SCREEN_RESTORE:
	    if (fShownToMe)
		SetRcMainText(164, 158, 489);
	    else
		SetRcMainText(164, 158, 489);
	    break;

	case SCREEN_RESTORE_SUMMARY:
	    if (fShowSection)
		SetRcMainText(179, 256, 438);
	    else
		SetRcMainText(173, 240, 173 + 220);
	    break;

	case SCREEN_MIN_INTRO1:
	    SetRcMainText(173, 175, 480);
	    break;

	case SCREEN_MIN_INTRO2:
	    SetRcMainText(233, 212, 233 + 220);
	    break;

	case SCREEN_MINIMIZE:
	    if (fShownToMe)
		SetRcMainText(30, 76, 30 + 220);
	    else
		SetRcMainText(30, 105, 30 + 220);
	    break;

	case SCREEN_MIN_PROGMAN:
	    if (fShowSection)
		SetRcMainText(135, 209, 394);
	    else
		SetRcMainText(30, 146, 30 + 220);
	    break;

	case SCREEN_MIN_SUMMARY:
	    SetRcMainText(30, 152, 30 + 220);
	    break;

	case SCREEN_WRITE_RESTORE:
	    if (fShownToMe)
		SetRcMainText(30, 197, 30 + 220);
	    else
		SetRcMainText(30, 143, 30 + 220);
	    break;

	case SCREEN_WRITE_REST_SUMMARY:
	    if (fShowSection)
		SetRcMainText(165, 187, 424);
	    else
		SetRcMainText(153, 185, 424);
	    break;

	case SCREEN_MOVING_INTRO:
	    SetRcMainText(153, 185, 424);
	    break;

	case SCREEN_MOVING:
	    if (fShownToMe)
		SetRcMainText(25, 77, 203);
	    else
		SetRcMainText(25, 39, 203);
	    break;

	case SCREEN_MOVING_AGAIN:
	    if (fShowSection)
		SetRcMainText(220, 205, 220 + 220);
	    else
		SetRcMainText(30, 60, 30 + 220);
	    break;

	case SCREEN_MOVING_SUMMARY:
	    SetRcMainText(197, 193, 197 + 220);
	    break;

	case SCREEN_SIZING_INTRO:
	    SetRcMainText(166, 51, 166 + 220);
	    break;

	case SCREEN_SIZING:
	    if (fShownToMe)
		SetRcMainText(30, 147, 30 + 220);
	    else
		SetRcMainText(30, 30, 30 + 220);
	    break;

	case SCREEN_SIZING_AGAIN:
	    if (fShowSection)
		SetRcMainText(146, 203, 405);
	    else
		SetRcMainText(30, 147, 30 + 220);
	    break;

	case SCREEN_SIZING_SUMMARY:
	    SetRcMainText(158, 171, 492);
	    break;

	case SCREEN_MENU_INTRO1:
	    SetRcMainText(220, 160, 500);
	    break;

	case SCREEN_MENU_INTRO2:
	    SetRcMainText(177, 172, 177 + 220);
	    break;

	case SCREEN_MENU_INTRO3:
	    SetRcMainText(25, 109, 203);
	    break;

	case SCREEN_MENU_INTRO4:
	    SetRcMainText(25, 109, 203);
	    break;

	case SCREEN_OPEN_MENU:
	    if (fShownToMe)
		SetRcMainText(30, 173, 30 + 220);
	    else
		SetRcMainText(30, 165, 30 + 220);
	    break;

	case SCREEN_DIALOG_INTRO1:
	    if (fShowSection)
		SetRcMainText(25, 155, 25 + 209);
	    else
		SetRcMainText(25, 92, 203);
	    break;

	case SCREEN_DIALOG_INTRO2:
	    GetWindowRect(GetDlgItem(hwndDlgOpen, ID_FILE_NAME), &rc);
	    OffsetRect(&rc, 0, FRAME_BORDER_WIDTH);
	    DesktopRcToClientRc(&rc);
	    SetRcMainText(132, rc.bottom + 4, 132 + 220);
	    break;

	case SCREEN_DIALOG_INTRO3:
	    SetRcMainText(165, 190, 165 + 220);
	    break;

	case SCREEN_DIALOG_INTRO4:
	    SetRcMainText(275, 100, 275 + 220);
	    break;

	case SCREEN_DIALOG:
	    if (fShownToMe)
		SetRcMainText((f8514 ? 5 : 25), 63, (f8514 ? 183 : 203));
	    else
		SetRcMainText((f8514 ? 5 : 25), 63, (f8514 ? 183 : 203));
	    break;

	case SCREEN_DIALOG_SUMMARY:
	    if (fShowSection)
		SetRcMainText(107, 40, 366);
	    else
		SetRcMainText(30, 167, 30 + 220);
	    break;

	case SCREEN_BUSYBOX_INTRO:
	    SetRcMainText(30, 37, 30 + 220);
	    break;

	case SCREEN_FOCUS_EXPLAIN:

	    /*
	     * If the Busy Box is still being shown, then use the
	     * text dimension specified for SCREEN_FOCUS_EXPLAIN.
	     */

	    if (fBusyBox)
		SetRcMainText(PAD_TEXT_LEFT, PAD_TEXT_TOP + 7, TEXT_STD_RIGHT);
	    else if (fShownToMe)
		SetRcMainText(30, 236, 30 + 220);
	    else
		SetRcMainText(30, 30, 30 + 220);
	    break;

	case SCREEN_FOCUS_INTRO:
	    if (fShowSection)
		SetRcMainText(117, 215, 117 + 220);
	    else
		SetRcMainText(145, 183, 145 + 220);
	    break;

	case SCREEN_FOCUS_DOIT:
	    if (fShownToMe)
		SetRcMainText(30, 147, 30 + 220);
	    else
		SetRcMainText(30, 105, 30 + 220);
	    break;

	case SCREEN_FOCUS_SUMMARY:
	    if (fShowSection)
		SetRcMainText(104, 197, 363);
	    else
		SetRcMainText(183, 226, 183 + 220);
	    break;

	case SCREEN_CLOSE_INTRO:
	    SetRcMainText(175, 159, 436);
	    break;

	case SCREEN_CLOSE_DOIT:
	    if (fShownToMe)
		SetRcMainText(30, 125, 30 + 220);
	    else
		SetRcMainText(30, 125, 30 + 220);
	    break;

	case SCREEN_CLOSE_SUMMARY:
	    if (fShowSection)
		SetRcMainText(158, 191, 417);
	    else
		SetRcMainText(186, 250, 186 + 220);
	    break;

	default:
	    if (iScreen >= SCREEN_DIALOG_INTRO1 &&
		    iScreen <= SCREEN_BUSYBOX_INTRO)
		SetRcMainText(PAD_TEXT_LEFT, PAD_TEXT_TOP,
		    TEXT_STD_RIGHT - 30);
	    else
		SetRcMainText(PAD_TEXT_LEFT, PAD_TEXT_TOP, TEXT_STD_RIGHT);
	    break;
    }
}

static void _pascal NEAR SetRcMainText(int left, int top, int right)
{
    SetRect(&rcMainText, left + LEFT_FRAME_TO_TEXT_SPACING,
	top + TOP_FRAME_TO_TEXT_SPACING,
	rcMainText.right = ((right == 0) ?
	    TEXT_STD_RIGHT : (right - RIGHT_FRAME_TO_TEXT_SPACING)),
	nClientHeight);
}



/***************************************************************************

    FUNCTION:	DesktopRcToClientRc

    PURPOSE:	Convert a desktop rectangle into client coordinates

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	25-Jan-1992 [ralphw]

***************************************************************************/

void _pascal DesktopRcToClientRc(PRECT prc)
{
    prc->left	-= offXDesktop;
    prc->right	-= offXDesktop;
    prc->top	-= offYDesktop;
    prc->bottom -= offYDesktop;
}

void _pascal ClientRcToDesktopRc(PRECT prc)
{
    prc->left	+= offXDesktop;
    prc->right	+= offXDesktop;
    prc->top	+= offYDesktop;
    prc->bottom += offYDesktop;
}

/***************************************************************************

    FUNCTION:	RemoveAllBitmaps

    PURPOSE:	Removes all bitmaps from the stack

    PARAMETERS:
	void

    RETURNS:	None

    COMMENTS:
	Unlike PopBitmaps(), this function does not invalidate the bitmaps
	being removed.

    MODIFICATION DATES:
	26-Jan-1992 [ralphw]

***************************************************************************/

void _pascal RemoveAllBitmaps(void)
{
    int i;

    for (i = MAX_BITMAPS - 1; i >= 0; i--)
	REMOVEOBJECT(&bmpdata[i].hbmp);
}

#ifdef PRIVATE

int _pascal CountBitmaps(void)
{
    int i;

    for (i = MAX_BITMAPS - 1; i >= 0; i--) {
	if (bmpdata[i].hbmp != NULL)
	    break;
    }
    return i + 1;
}

/***************************************************************************

    FUNCTION:	SetShowVersion

    PURPOSE:	Display text on button bar

    RETURNS:

    COMMENTS:
	Only used in the internal version. This tells what the screen is,
	what context string is being displayed and what iScreen is currently
	set to.

    MODIFICATION DATES:
	26-Nov-1991 [ralphw]

***************************************************************************/

void _pascal SetShowVersion(PSTR psz)
{
    if (pszBtnBarText != NULL)
	LocalFree((HLOCAL) pszBtnBarText);
    pszBtnBarText = (PSTR) LocalAlloc(NONZEROLPTR, strlen(psz) + 1);
    wassert(pszBtnBarText != NULL);
    strcpy(pszBtnBarText, psz);
    InvalidateRect(hwndButtonBar, NULL, TRUE);
}

#endif
