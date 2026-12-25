/****************************************************************************

    MODULE:	wutil.c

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
#define NOGDICAPMASKS
#define NOHELP
#define NOICONS
#define NOKANJI
#define NOKEYSTATES
#define NOMB
#define NOMENUS
#define NOMETAFILE
#define NOOPENFILE
#define NOPROFILER
#define NORESOURCE
#define NOSCROLL
#define NOSOUND
#define NOSYSCOMMANDS
#define NOTEXTMETRIC
#define NOWH
#define NOWINOFFSETS

/* End AddDef created defines */

#define OEMRESOURCE	// Include OBM_ constants

#define STRICT

#include <windows.h>
#include "header.h"
#include "help.h"
#include "text.h"	// text typedefs and defines
#include "dialogs.h"
#include "defines.h"
#include "screen.h"

static HBITMAP _pascal NEAR CombineBitmapWithScreen(HBITMAP hbmpSrc, HBITMAP hbmpScreen, HDC hdcWindow, HDC hdcTmp, PRECT prc, UINT iBackgroundClrIndex);
static void _pascal NEAR ShowDemoButton(void);

/***************************************************************************

    FUNCTION:	CreatePromptButtons

    PURPOSE:	Create the prompt buttons that will be used in the windows
		section (<Continue>, <Give me a hint>, <Show me>.

    RETURNS:

    COMMENTS:
	The windows are created, but they are not displayed.

    MODIFICATION DATES:
	24-Aug-1991 [ralphw]
	01-Sep-1991 [ralphw]
	    Make the size of the buttons dependent on the width and height
	    of the current font. That size will vary depending on the
	    display adapter being used.

***************************************************************************/

#define HINT_LEFT_PAD	10
#define HINT_BOTTOM_PAD 10

BOOL _pascal CreatePromptButtons(void)
{
    PSTR psz;

    if (hwndContinue == NULL) {
	psz = GetStringResource(IDS_BTN_CONTINUE);
	hwndContinue = CreateWindow("BUTTON", psz, WS_CHILD, 0, 0,
	    LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) + BTN_HORZ_PADDING,
	    cbBtnHeight, hwndClient, (HMENU) IDBTN_CONTINUE, hinstApp, NULL);
    }

    if (hwndDemo == NULL) {
	psz = GetStringResource(IDS_BTN_DEMO);
	hwndDemo = CreateWindow("BUTTON", psz, WS_CHILD, 0, 0,
	    LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) + BTN_HORZ_PADDING,
	    cbBtnHeight, hwndClient, (HMENU) IDBTN_SHOWME, hinstApp,
	    NULL);
    }

    if (fsPromptHidden != 0)
	HidePromptButtons();

    fsPromptHidden = 0; 	// Indicate that all windows are hidden

    if (hwndContinue == NULL || hwndDemo == NULL)
	return FALSE;
    else
	return TRUE;

}


/***************************************************************************

    FUNCTION:	HidePromptButtons

    PURPOSE:	Hide any prompt button that is currently visible

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	24-Aug-1991 [ralphw]

***************************************************************************/

void _pascal HidePromptButtons(void)
{
    if (fsPromptHidden & SHOW_CONTINUE) {
	ShowWindow(hwndContinue, SW_HIDE);
	fsPromptHidden &= ~SHOW_CONTINUE;
    }
    if (fsPromptHidden & SHOW_DEMO) {
	if (hwndDemo != NULL)
	    ShowWindow(hwndDemo, SW_HIDE);
	fsPromptHidden &= ~SHOW_DEMO;
    }
}

/***************************************************************************

    FUNCTION:	RestoreDemoButton

    PURPOSE:	Restores Demo button to text and width of "Demo"
		instead of "Repeat Demo"

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	28-Aug-1991 [ralphw]
	29-Dec-1991 [ralphw]
	    Now that the Demo button isn't resized, just hide it rather
	    then destroying and recreating it.

***************************************************************************/

void _pascal RestoreDemoButton(void)
{
    UINT cbWidth;
    RECT rc;
    PSTR psz;

    if (fShownToMe) {
	if (hwndDemo != NULL) {

	    // Restore size of the button to fit the "Demo" text

	    psz = GetStringResource(IDS_BTN_DEMO);
	    cbWidth = LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) +
		BTN_HORZ_PADDING;
	    GetClientRect(hwndDemo, &rc);
	    MoveWindow(hwndDemo, rc.left, rc.top, rc.left + cbWidth,
		rc.bottom, FALSE);
	    SetWindowText(hwndDemo, psz);
	}
	fsPromptHidden &= ~SHOW_DEMO;
	fShownToMe = FALSE;
    }
}

/***************************************************************************

    FUNCTION:	ShowContinueButton

    PURPOSE:	Hide all other buttons and show Continue button

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	24-Aug-1991 [ralphw]

***************************************************************************/

void _pascal ShowContinueButton(void)
{
    RECT rc;

    HidePromptButtons();
    GetClientRect(hwndContinue, &rc);

    MoveWindow(hwndContinue, rcMainText.left,
	(rcMainText.bottom - cbBtnHeight - BTN_TO_BOTTOM_FRAME) + 2,
	rc.right, rc.bottom, FALSE);

    ShowWindow(hwndContinue, SW_SHOW);

    fsPromptHidden |= SHOW_CONTINUE;
}

/***************************************************************************

    FUNCTION:	ShowDemoButton

    PURPOSE:	Show <Demo> button

    RETURNS:

    COMMENTS:
	Demo buttons get moved down a bit more then the Continue button,
	because spacing after the last sentence is smaller then normal,
	since it is a procedure.

    MODIFICATION DATES:
	25-Aug-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR ShowDemoButton(void)
{
    RECT rc;

    HidePromptButtons();      // Hide the continue button, if currently shown
    GetClientRect(hwndDemo, &rc);

    MoveWindow(hwndDemo, rcMainText.left,
	(rcMainText.bottom - cbBtnHeight - BTN_TO_BOTTOM_FRAME) + 7,
	rc.right, rc.bottom, FALSE);

    ShowWindow(hwndDemo, SW_SHOW);
    UpdateWindow(hwndDemo);

    fsPromptHidden |= SHOW_DEMO;
}

/***************************************************************************

    FUNCTION:	ConvertWindowToBmp

    PURPOSE:	Given a window handle, create a bitmap copy of the window,
		hide the window and display the bitmap instead

    RETURNS:

    COMMENTS:
	Converting a window to a bitmap will make it impossible for the user
	to click any element of the window until we are ready for them to do
	so.

    MODIFICATION DATES:
	25-Aug-1991 [ralphw]

***************************************************************************/

void _pascal ConvertWindowToBmp(HWND hwnd)
{
    RECT rc;
    HBITMAP hbmpOldMemory;
    int width, height;

    REMOVEOBJECT(&bmpdata[0].hbmp);

    wassert(hwnd != NULL);

    // Get the dimensions of the window

    GetWindowRect(hwnd, &rc);

    width = RECT_WIDTH(rc) + 1;
    height = RECT_HEIGHT(rc);

    // Create an empty bitmap with same dimensions

    if ((bmpdata[0].hbmp = CreateBitmap(width, height,
	(BYTE) GetDeviceCaps(hdcClient, PLANES),
	(BYTE) GetDeviceCaps(hdcClient, BITSPIXEL),
	NULL)) == NULL) {
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
	return;
    }

    // Blit the window into the bitmap

    hbmpOldMemory = SelectObject(hdcMemory, bmpdata[0].hbmp);
    wassert(hbmpOldMemory != NULL);
    BitBlt(hdcMemory, 0, 0, width, height, hdcDesktop,
	rc.left, rc.top, SRCCOPY);
    SelectObject(hdcMemory, hbmpOldMemory);

    CopyRect(&bmpdata[0].rc, &rc);    // save the dimensions
    DesktopRcToClientRc(&bmpdata[0].rc);

    UpdateWindow(hwndClient);

    // Make certain master has the focus. Otherwise, progman or another
    // application can receive the focus.

    SetFocus(hwndMaster);
    fNoRedrawBackground = TRUE;
    ShowWindow(hwnd, SW_HIDE);

    /*
     * The dialog window restores the screen underneath it when it is
     * hidden, so we must invalidate the area underneath in order to draw
     * the bitmap version of the dialog box.
     */

    if (hwnd != hwndDlgOpen)
	ValidateRect(hwndClient, &bmpdata[0].rc);
    else
	InvalidateRect(hwndClient, &bmpdata[0].rc, FALSE);

    // Call UpdateWindow again to validate the background and clear the flag

    UpdateWindow(hwndClient);
    fNoRedrawBackground = FALSE;
}

/***************************************************************************

    FUNCTION:	CreateWriteProgmanBmp

    PURPOSE:	Create a single bitmap including both Progman and Write
		windows

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	09-Sep-1991 [ralphw]

***************************************************************************/

void _pascal CreateWriteProgmanBmp(void)
{
    RECT rc, rcTmpProgman, rcWrite;
    HBITMAP hbmpOldMemory;
    int width, height;

    REMOVEOBJECT(&bmpdata[0].hbmp);

    // Get the dimensions of the window

    wassert(hwndProgman != NULL);
    wassert(hwndWrite != NULL);

    GetWindowRect(hwndWrite, &rcWrite);
    GetWindowRect(hwndProgman, &rcTmpProgman);

    // Expand rectangle as necessary to include both windows

    SetRect(&rc,
	min(rcWrite.left, rcTmpProgman.left),
	min(rcWrite.top, rcTmpProgman.top),
	max(rcWrite.right, rcTmpProgman.right),
	max(rcWrite.bottom, rcTmpProgman.bottom));

    width = RECT_WIDTH(rc) + 1;
    height = RECT_HEIGHT(rc);

    // Create an empty bitmap with same dimensions

    if ((bmpdata[0].hbmp = CreateBitmap(width, height,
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

    hbmpOldMemory = SelectObject(hdcMemory, bmpdata[0].hbmp);
    wassert(hbmpOldMemory != NULL);
    BitBlt(hdcMemory, 0, 0, width, height, hdcDesktop,
	rc.left, rc.top, SRCCOPY);
    SelectObject(hdcMemory, hbmpOldMemory);

    CopyRect(&bmpdata[0].rc, &rc);	// save the dimensions
    DesktopRcToClientRc(&bmpdata[0].rc);

    UpdateWindow(hwndClient);

    // Make certain master has the focus. Otherwise, progman or another
    // application can receive the focus.

    SetFocus(hwndMaster);
    fNoRedrawBackground = TRUE;
    ShowWindow(hwndProgman, SW_HIDE);
    ShowWindow(hwndWrite, SW_HIDE);

    // Call UpdateWindow again to validate the background and clear the flag

    UpdateWindow(hwndClient);
    fNoRedrawBackground = FALSE;
}

/***************************************************************************

    FUNCTION:	PositionArrow

    PURPOSE:	Load and position an arrow bitmap to point at the maximize,
		restore, or minimize button

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	12-Sep-1991 [ralphw]

***************************************************************************/

void _pascal PositionArrow(BOOL fMinimizeButton)
{
    RECT rc, rcObject;
    int cBmpWidth, cBmpHeight, cFrameWidth, cFrameHeight;

    GetWindowRect(hwndWrite, &rc);
    DesktopRcToClientRc(&rc);
    cBmpWidth = GetSystemMetrics(SM_CXSIZE);
    cBmpHeight = GetSystemMetrics(SM_CYSIZE);
    cFrameWidth = GetSystemMetrics(SM_CXFRAME);
    cFrameHeight = GetSystemMetrics(SM_CYFRAME);

    SetRect(&rcObject, rc.right - (cFrameWidth + cBmpWidth),
	rc.top + cFrameHeight, rc.right - cFrameWidth,
	rc.top + cFrameHeight + cBmpHeight);

    if (fMinimizeButton)
	OffsetRect(&rcObject, -(cBmpWidth + 1), 0);

    CreateArrowPointer(&rcObject, PTYPE_DIAG_UP);
}

/***************************************************************************

    FUNCTION:	DrawAppIcons

    PURPOSE:	Draw Progman and Write icons

    RETURNS:

    COMMENTS:
	We draw the minimized icons ourself in order to get the position
	correct, to prevent any desktop bitmap from being drawn, and to
	handle error tracking (double-click is too slow).

    MODIFICATION DATES:
	16-Sep-1991 [ralphw]

***************************************************************************/

void _pascal DrawAppIcons(const PPAINTSTRUCT pps)
{
    wassert(hiconProgman != NULL);

    if (fDrawProgmanIcon && IsRectInRect(&pps->rcPaint, &rcProgmanIcon)) {
	DrawIcon(pps->hdc, rcProgmanIcon.left + offProgmanIcon,
	    rcProgmanIcon.top, hiconProgman);
	DrawIconText(pps->hdc, &rcProgmanIcon, pszDragTitle);
    }

    if (fDrawWriteIcon && IsRectInRect(&pps->rcPaint, &rcWriteIcon)) {
	DrawIcon(pps->hdc, rcWriteIcon.left + offWriteIcon,
	    rcWriteIcon.top, hiconWrite);
	DrawIconText(pps->hdc, &rcWriteIcon,
	    GetStringResource(IDS_WRITE_TITLE));
    }
}

/***************************************************************************

    FUNCTION:	DrawIconText

    PURPOSE:	Draw the text underneath a group icon

    PARAMETERS:
	hdc	  DC to draw to -- set to NULL if calculation is desired
	prcIcon   pointer to the RECT containing the icon and text
	pszTitle  String to display

    RETURNS:	Does not return a value

    COMMENTS:
	If hdc is NULL, prcIcon will have the left and right values updated
	to reflect the width necessary to draw the icon.

    MODIFICATION DATES:
	17-Sep-1991 [ralphw]
	06-Jan-1992 [ralphw]
	    When hdc is NULL, calculate the width

***************************************************************************/

void _pascal DrawIconText(HDC hdc, const PRECT prcIcon, const PSTR pszTitle)
{
    HFONT hfontOld;
    RECT rc;
    int width;

    CopyRect(&rc, prcIcon);
    rc.top += ICON_WIDTH_HEIGHT + ICON_TO_TEXT_SPACE;

    hfontOld = SelectObject(((hdc != NULL) ? hdc : hdcClient), hfontHelv8Normal);
    width = LOWORD(GetTextExtent(((hdc != NULL) ? hdc : hdcClient), pszTitle,
	strlen(pszTitle)));
    while (width > RECT_WIDTH(rc)) {
	rc.left--;
	rc.right++;
    }

    if (hdc != NULL) {
	DrawText(hdc, pszTitle, strlen(pszTitle), &rc,
	    DT_CENTER | DT_NOCLIP);
	SelectObject(hdc, hfontOld);
    }
    else {
	prcIcon->left = rc.left;
	prcIcon->right = rc.right;
	SelectObject(hdcClient, hfontOld);
    }
}

/***************************************************************************

    FUNCTION:	CallFileOpen

    PURPOSE:	Create Fake Dialog Open

    COMMENTS:
	The dialog box is created as a modeless dialog box.

    MODIFICATION DATES:
	16-Sep-1991 [ralphw]
	12-Jan-1992 [ralphw]
	    Draw the text into the Dirs, Drive, and Combo bitmaps

***************************************************************************/

static DLGPROC lpfnDlgOpen;

void _pascal CallFileOpen(void)
{
    HBITMAP hbmpMemOld;
    HFONT   hfontOld;
    RECT    rc;
    HFONT   hfont;

    hfont = CreateLogFont(hdcClient, txtHelv, 8, TRUE, FALSE);

    SetTextColor(hdcMemory, CLR_MENU_TEXT);	// set text color and opacity
    SetBkMode(hdcMemory, OPAQUE);
    hfontOld = SelectObject(hdcMemory, hfont);

    GetBmpFromTopic(IDH_BMP_DRIVES, &bpdDrives);   // get the original bitmap

    hbmpMemOld = SelectObject(hdcMemory, bpdDrives.hbmp);
    wassert(hbmpMemOld != NULL);

    CopyRect(&rc, &bpdDrives.rc);
    rc.top += 2;
    rc.bottom -= 3;
    rc.left = 28;
    rc.right -= SM_CXHSCROLL;
    DrawText(hdcMemory, GetStringResource(IDS_VOL_ID), -1, &rc,
	DT_SINGLELINE | DT_VCENTER);

    SelectObject(hdcMemory, hbmpMemOld);	// save the updated bitmap

    // Now use the same bitmap, but as the File Type bitmap -- they are
    // the same bitmap, only the text covers up the drive icon, and of
    // course it is different text.

    GetBmpFromTopic(IDH_BMP_DRIVES, &bpdCombo); // get the original bitmap

    hbmpMemOld = SelectObject(hdcMemory, bpdCombo.hbmp);
    wassert(hbmpMemOld != NULL);

    // hdcMemory contains new bitmap, hdcMemory contains the old

    CopyRect(&rc, &bpdCombo.rc);
    InflateRect(&rc, -3, -2);
    rc.right -= (SM_CXHSCROLL - 2);
    rc.bottom--;				// tweak
    DrawText(hdcMemory, GetStringResource(IDS_WRITE_FILE_TYPES), -1, &rc,
	DT_SINGLELINE | DT_VCENTER);

    SelectObject(hdcMemory, hbmpMemOld);	// release the old bitmap

    // Now get the directories bitmap

    GetBmpFromTopic(IDH_BMP_DIRECTORIES, &bpdDirs);

    hbmpMemOld = SelectObject(hdcMemory, bpdDirs.hbmp);
    wassert(hbmpMemOld != NULL);

    CopyRect(&rc, &bpdDirs.rc);
    rc.left = 35;
    rc.top = 2;
    rc.right -= 2;
    rc.bottom = rc.top + 14;
    DrawText(hdcMemory, GetStringResource(IDS_DRIVE_LETTER), -1, &rc,
	DT_SINGLELINE | DT_VCENTER);
    OffsetRect(&rc, 0, 16);
    DrawText(hdcMemory, GetStringResource(IDS_WINDOWS_DIR), -1, &rc,
	DT_SINGLELINE | DT_VCENTER);
    OffsetRect(&rc, 0, 16);
    DrawText(hdcMemory, GetStringResource(IDS_SYSTEM_DIR), -1, &rc,
	DT_SINGLELINE | DT_VCENTER);

    SelectObject(hdcMemory, hbmpMemOld);	// release the old bitmap

    SelectObject(hdcMemory, hfontOld);
    REMOVEOBJECT(&hfont);

    lpfnDlgOpen = (DLGPROC) MakeProcInstance((FARPROC) FakeFileOpen, hinstApp);
    hwndDlgOpen = CreateDialog(hinstApp,
	MAKEINTRESOURCE(IDDLG_FAKE_OPEN), hwndClient, lpfnDlgOpen);
}


/***************************************************************************

    FUNCTION:	DeleteFileOpen

    PURPOSE:	Delete File Open Dialog box and all associated resources

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	22-Oct-1991 [ralphw]

***************************************************************************/

void _pascal DeleteFileOpen(void)
{
    if (hwndDlgOpen != NULL) {
	DestroyWindow(hwndDlgOpen);
	hwndDlgOpen = NULL;
	REMOVEOBJECT(&bpdDirs.hbmp);
	REMOVEOBJECT(&bpdDrives.hbmp);
	REMOVEOBJECT(&bpdCombo.hbmp);
	FreeProcInstance((FARPROC) lpfnDlgOpen);
    }
}

/***************************************************************************

    FUNCTION:	TimedMoveWindow

    PURPOSE:	Move the Write window until it matches the destination
		rectangle

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	31-Oct-1991 [ralphw]

***************************************************************************/

void _pascal TimedMoveWindow(void)
{
    int offLeft, offTop;

    DrawFocusFrameRect(hdcClient, &rcFocus);	// remove current focus rect.

    if (rcFocus.left > rcMove.left) {
	if (rcFocus.left - rcMove.left < 5)
	    offLeft = -(rcFocus.left - rcMove.left);
	else
	    offLeft = -4;
    }
    else {
	if (rcMove.left - rcFocus.left < 5)
	    offLeft = rcMove.left - rcFocus.left;
	else
	    offLeft = 4;
    }

    if (rcFocus.top > rcMove.top) {
	if (rcFocus.top - rcMove.top < 5)
	    offTop = -(rcFocus.top - rcMove.top);
	else
	    offTop = -4;
    }
    else {
	if (rcMove.top - rcFocus.top < 5)
	    offTop = rcMove.top - rcFocus.top;
	else
	    offTop = 4;
    }

    if (offLeft == 0 && offTop == 0) {
	PostMessage(hwndMaster, WMP_WINDOW_MOVED, 0, 0);
	return;
    }

    OffsetRect(&rcFocus, offLeft, offTop);
    DrawFocusFrameRect(hdcClient, &rcFocus);	// draw focus rectangle

    /*
     * We need to set ptSrc in case the user tries to move the mouse.
     * This enaables the MouseMoveMsg() function to move the pointer back to
     * where it belongs.
     */

    ptSrc.x += offLeft;
    ptSrc.y += offTop;
    SetCursorPos(ptSrc.x, ptSrc.y);
}


/***************************************************************************

    FUNCTION:	TimedHSizeWindow

    PURPOSE:	Resize the focus rectangle horizontally

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	04-Nov-1991 [ralphw]

***************************************************************************/

void _pascal TimedHSizeWindow(void)
{
    int offLeft;

    DrawFocusFrameRect(hdcClient, &rcFocus);	// remove current focus rectangle

    if (rcFocus.left < rcMove.left) {
	if (rcMove.left - rcFocus.left < 5)
	    offLeft = rcMove.left - rcFocus.left;
	else
	    offLeft = 4;
    }

    else {
	PostMessage(hwndMaster, WMP_WINDOW_MOVED, 0, 0);
	return;
    }

    rcFocus.left += offLeft;
    DrawFocusFrameRect(hdcClient, &rcFocus);	// draw focus rectangle
    ptSrc.x += offLeft;
    SetCursorPos(ptSrc.x, ptSrc.y);
}


/***************************************************************************

    FUNCTION:	TimedVSizeWindow

    PURPOSE:	Resize the focus rectangle vertically

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	04-Nov-1991 [ralphw]

***************************************************************************/

void _pascal TimedVSizeWindow(void)
{
    int offTop;

    DrawFocusFrameRect(hdcClient, &rcFocus);	// remove current focus rect.

    if (rcFocus.bottom < rcMove.bottom) {
	if (rcMove.bottom - rcFocus.bottom < 5)
	    offTop = rcMove.bottom - rcFocus.bottom;
	else
	    offTop = 4;
    }

    else {
	PostMessage(hwndMaster, WMP_WINDOW_MOVED, 0, 0);
	return;
    }

    rcFocus.bottom += offTop;
    DrawFocusFrameRect(hdcClient, &rcFocus);	// draw focus rectangle
    ptSrc.y += offTop;
    SetCursorPos(ptSrc.x, ptSrc.y);
}


/***************************************************************************

    FUNCTION:	FlashFramRect

    PURPOSE:	Called by timerproc to flash the highlighting rectangle.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	06-Dec-1991 [ralphw]

***************************************************************************/

#define HIGHLIGHT_FRAME_WIDTH 5

BOOL fHighlightDrawn;

void _pascal FlashFrameRect(void)
{
    int  i;
    RECT rc;

    CopyRect(&rc, &rcHilight);

    for (i = 0; i < HIGHLIGHT_FRAME_WIDTH; i++) {
	DrawFocusRect(hdcDesktop, &rc);
	InflateRect(&rc, -1, -1);
    }

    fHighlightDrawn = !fHighlightDrawn;
}


/***************************************************************************

    FUNCTION:	UseInactiveColor

    PURPOSE:	Changes inactive title bar to be normal or the same color
		as the active title bar.

    PARAMETERS:
	fUse  -- TRUE uses normal inactive title bar colors, FALSE
		 uses the same colors as the active title bar.

    RETURNS:	Does not return a value

    COMMENTS:	A static flag is maintained of the current state -- the
		returns immediately if the current state is the same as
		requested. This makes it possible for the function to be
		called by the navigation functions without their knowing
		ahead of time what the state is.

    MODIFICATION DATES:
	06-Jan-1992 [ralphw]

***************************************************************************/

void _pascal UseInactiveColor(BOOL fUse)
{
    int aiDspElements[2];
    DWORD aRgbValues[2];
    static BOOL fCurState = FALSE;

    if (fUse == fCurState)
	return;

    aiDspElements[0] = COLOR_INACTIVECAPTION;
    aiDspElements[1] = COLOR_INACTIVECAPTIONTEXT;
    if (fUse) {
	if (fMonochrome) {
	    aRgbValues[0] = 0xffffff;
	    aRgbValues[1] = 0x000000;
	}
	else {
	    aRgbValues[0] = 0xfeffff;
	    aRgbValues[1] = 0x000000;
	}
	fCurState = TRUE;
    }
    else {
	if (fMonochrome) {
	    aRgbValues[0] = 0x000000;
	    aRgbValues[1] = 0xffffff;
	}
	else {
	    aRgbValues[0] = 0x800000;
	    aRgbValues[1] = 0xffffff;
	}
	fCurState = FALSE;
    }
    SetSysColors(2, aiDspElements, aRgbValues);
}

/***************************************************************************

    FUNCTION:	CreateDemoTextBox

    PURPOSE:	Create a text box with Show/Hint buttons

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	25-Aug-1991 [ralphw]

***************************************************************************/

void _pascal CreateDemoTextBox(UINT idText)
{
    if (fShownToMe) {
	DoNonDemoTextWindow(idText);
	return;
    }

    RemoveTextWindowFrame();
    SetTextDimensions();

    pparaMaster = RetrieveTopic(idText, &rcMainText);
    rcMainText.bottom += (cbBtnHeight + nHelv10CharHeight);

    while (rcMainText.bottom + SHADOW_HEIGHT > nClientHeight - 5) {
	ShrinkTextRect(&rcMainText);
	LocalFree((HANDLE) pparaMaster);
	rcMainText.bottom = nClientHeight;
	pparaMaster = RetrieveTopic(idText, &rcMainText);
	rcMainText.bottom += (cbBtnHeight + nHelv10CharHeight);
    }

    iScreen++;
    InvalidateTextWindow();
    ShowDemoButton();
}

/***************************************************************************

    FUNCTION:	CreateEndingScreen

    PURPOSE:	Create ending screen text and buttons

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	25-Oct-1991 [ralphw]

***************************************************************************/

void _pascal CreateEndingScreen(void)
{
    RemoveTextWindowFrame();

    GetPreloadedBitmap(IDH_BMP_FILE_MAN);

    OffsetRect(&bmpdata[0].rc,
	(BMP_MOUSE_LEFT - FRAME_BORDER_WIDTH - 4) + 50,
	BMP_MOUSE_TOP - FRAME_BORDER_WIDTH - uCaptionHeight - 2);

    SetRect(&rcMainText, TEXT_MOUSE_LEFT - 10, TEXT_MOUSE_TOP - 10,
	TEXT_MOUSE_RIGHT + 50, nScreenHeight);
    if (pparaMaster != NULL)
	LocalFree((HANDLE) pparaMaster);
    pparaMaster = RetrieveTopic(IDH_TUTORIAL_END, &rcMainText);

    rcMainText.bottom += (cbBtnHeight * 2) + (BTN_VERTICAL_SPACE * 3);

    while (rcMainText.bottom + SHADOW_HEIGHT > nClientHeight - 5) {
	ShrinkTextRect(&rcMainText);
	LocalFree((HANDLE) pparaMaster);
	rcMainText.bottom = nClientHeight;
	pparaMaster = RetrieveTopic(IDH_TUTORIAL_END, &rcMainText);
	rcMainText.bottom += (cbBtnHeight * 3) + (BTN_VERTICAL_SPACE * 3);
    }

    HidePromptButtons();

    hwndExit = CreateWindow("BUTTON", txtZeroLength,
	WS_CHILD | BS_DEFPUSHBUTTON,
	rcMainText.left,
	rcMainText.bottom - (cbBtnHeight * 2) - BTN_VERTICAL_SPACE,
	cbBtnHeight, cbBtnHeight, hwndClient, (HMENU) IDBTN_EXIT_TUTORIAL,
	hinstApp, NULL);

    hwndInstructions = CreateWindow("BUTTON", txtZeroLength,
	WS_CHILD | BS_PUSHBUTTON, rcMainText.left,
	rcMainText.bottom - cbBtnHeight, cbBtnHeight, cbBtnHeight,
	hwndClient, (HMENU) IDBTN_RESTART, hinstApp, NULL);

    ShowWindow(hwndExit, SW_SHOW);
    ShowWindow(hwndInstructions, SW_SHOW);
    InvalidateRect(hwndClient, NULL, TRUE);
    iScreen++;
}


/***************************************************************************

    FUNCTION:	DrawTextBesideButtons

    PURPOSE:	Draw the text beside the buttons on the end of the mouse
		lessons and the end of the Windows Basics lesson

    PARAMETERS:
	hdc	DC to draw to

    RETURNS:	None

    COMMENTS:

    MODIFICATION DATES:
	21-Jan-1992 [ralphw]

***************************************************************************/

void _pascal DrawTextBesideButtons(HDC hdc)
{
    RECT rc;
    PSTR psz;
    HFONT hfontOld, hfont;
    int offVertical, i;

    // Create a bold font and select it in

    hfont = CreateLogFont(hdc, txtHelv, 10, TRUE, FALSE);
    hfontOld = SelectObject(hdc, hfont);

    if (iScreen > SCREEN_TUTOR_END) {
	GetWindowRect(hwndExit, &rc);
	ScreenRectToClientRect(hwndClient, &rc);
	if (nStandardCharHeight < RECT_HEIGHT(rc))
	    offVertical = (RECT_HEIGHT(rc) - nStandardCharHeight) / 2;
	else
	    offVertical = 0;
	psz = GetStringResource(IDS_BTN_EXIT);
	TextOut(hdc, rc.right + 10, rc.top + offVertical, psz, strlen(psz));

	GetWindowRect(hwndInstructions, &rc);
	ScreenRectToClientRect(hwndClient, &rc);
	psz = GetStringResource(IDS_BTN_RERUN);
	TextOut(hdc, rc.right + 10, rc.top + offVertical, psz, strlen(psz));
    }
    else {
	GetWindowRect(ahwndMseEndButtons[0], &rc);
	ScreenRectToClientRect(hwndClient, &rc);
	if (nStandardCharHeight < RECT_HEIGHT(rc))
	    offVertical = (RECT_HEIGHT(rc) - nStandardCharHeight) / 2;
	else
	    offVertical = 0;
	for (i = 0; i < NUM_MOUSE_EXIT_BUTTONS; i++) {
	    GetWindowRect(ahwndMseEndButtons[i], &rc);
	    ScreenRectToClientRect(hwndClient, &rc);
	    rc.top += 3;
	    rc.left = rc.right + 10;
	    rc.right = PROGMAN_LEFT - 20;
	    rc.bottom = nScreenHeight;
	    psz = GetStringResource(i + IDS_BTN_GO_ON);
	    DrawText(hdc, psz, -1, &rc, DT_LEFT | DT_WORDBREAK);
	}
    }

    SelectObject(hdc, hfontOld);
    REMOVEOBJECT(&hfont);
}

/***************************************************************************

    FUNCTION:	CreateInstrContScreen

    PURPOSE:	Create <Instructions> <Continue> buttons with text

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	03-Sep-1991 [ralphw]

***************************************************************************/

void _pascal CreateInstrContScreen(UINT idText, int iNextScreen)
{
    RECT rc;
    PSTR psz;
    int cbRightButton, i;

    RemoveTextWindowFrame();

    for(;;) {
	pparaMaster = RetrieveTopic(idText, &rcMainText);

	rcMainText.bottom += (cbBtnHeight * 2) + (BTN_TO_BOTTOM_FRAME * 2) +
	    (nStandardCharHeight * 2);

	// Find the last paragraph

	for (i = 1; pparaMaster[i] != NULL; i++);
	i--;

	// Bump the last paragraph down to make room for the button

	pparaMaster[i]->rc.top +=
	    (cbBtnHeight + BTN_TO_BOTTOM_FRAME + nStandardCharHeight + 2);
	pparaMaster[i]->rc.bottom +=
	    (cbBtnHeight + BTN_TO_BOTTOM_FRAME + nStandardCharHeight + 2);

	if (rcMainText.bottom < nClientHeight - SHADOW_HEIGHT - 5)
	    break;	// It fits!
	if (rcMainText.top > TOP_FRAME_TO_TEXT_SPACING + 10) {
	    rcMainText.top = TOP_FRAME_TO_TEXT_SPACING + 10;
	    rcMainText.left = LEFT_FRAME_TO_TEXT_SPACING + 10;
	    rcMainText.bottom = nClientHeight;
	    LocalFree((HLOCAL) pparaMaster);
	    continue;	// try again with new dimensions
	}

	// It doesn't fit top or bottom, so start increasing the right side

	else {
	    rcMainText.right += 10;
	    rcMainText.bottom = nClientHeight;
	    LocalFree((HLOCAL) pparaMaster);
	    continue;	// try again with new dimensions
	}
    }


    GetClientRect(hwndContinue, &rc);

    MoveWindow(hwndContinue, rcMainText.left + BLIST_INDENT,
	(rcMainText.bottom - cbBtnHeight - BTN_TO_BOTTOM_FRAME) + 2,
	rc.right, rc.bottom, FALSE);

    psz = GetStringResource(IDS_BTN_INSTRUCTIONS);
    cbRightButton = LOWORD(GetTextExtent(hdcClient, psz, strlen(psz))) +
	BTN_HORZ_PADDING;
    hwndInstructions = CreateWindow("BUTTON", psz, WS_CHILD | BS_PUSHBUTTON,
	rcMainText.left + BLIST_INDENT,
	pparaMaster[i - 1]->rc.bottom + nStandardCharHeight + 2,
	cbRightButton, cbBtnHeight, hwndClient, (HMENU) IDBTN_INSTRUCTIONS,
	hinstApp, NULL);

    fsPromptHidden |= SHOW_CONTINUE;

    iScreen = iNextScreen;
    InvalidateTextWindow();

    // Draw the text box before drawing the buttons, or they will get
    // painted twice.

    UpdateWindow(hwndClient);

    ShowWindow(hwndInstructions, SW_SHOW);
    UpdateWindow(hwndInstructions);
    ShowWindow(hwndContinue, SW_SHOW);
    UpdateWindow(hwndContinue);
}

/***************************************************************************

    FUNCTION:	DoNonDemoTextWindow

    PURPOSE:	Display standard window, but without a continue or demo button

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	02-Nov-1991 [ralphw]

***************************************************************************/

void _pascal DoNonDemoTextWindow(UINT idText)
{
    int i;

    RemoveTextWindowFrame();
    SetTextDimensions();
    if (pparaMaster != NULL)
	LocalFree((HANDLE) pparaMaster);
    pparaMaster = RetrieveTopic(idText, &rcMainText);
    iScreen++;

    // Find the last paragraph

    for (i = 0; pparaMaster[i] != NULL; i++);
    i--;

    // Fixed padding on bottom of 21 pels

    rcMainText.bottom = pparaMaster[i]->rc.bottom + 18;
    InvalidateTextWindow();
}
