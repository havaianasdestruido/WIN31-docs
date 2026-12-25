/****************************************************************************

    MODULE:	error.c

    COMMENTS:	Contains various functions for handling error messages.
		Also includes function for querying whether the user
		really wants to exit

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
#define NOPROFILER
#define NORESOURCE
#define NOSCROLL
#define NOSHOWWINDOW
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
#include "text.h"	// text typedefs and defines
#include "help.h"
#include "screen.h"
#include "defines.h"

#define WIDTH_ERROR_BORDER		 4
#define ERROR_FRAME_TO_TEXT_SPACING	36

static RECT rcErrorFrame;
static BMPDATA bmpdataError;
static HBRUSH hbrError;

PSTR _cdecl itoa(int, PSTR, int);

/***************************************************************************

    FUNCTION:	CreateErrorMsg

    PURPOSE:	Create an error/query message

    RETURNS:

    COMMENTS:
	Because the error message must be placed on top of everything,
	including frame windows, we must use the hdcDesktop DC for drawing.
	To make restoring this less painful, we create a bitmap of what
	was underneath the error message, and when the error message is
	removed, we blit this bitmap back to the screen. This is necessary
	because it is insufficient to invalidate the client area, since
	the overlapped windows won't get redrawn.

    MODIFICATION DATES:
	30-Jun-1991 [ralphw]

***************************************************************************/

void _pascal CreateErrorMsg(UINT id)
{
    HBITMAP hbmpOldMemory;
    int width, height, index;

    RemoveObject(&bmpdataError.hbmp);

    if (id != IDS_MENU_ERROR && id != IDH_LAST_CONTEXT) {
	GetGoldenMeanRect(hwndClient, &rcErrorText);
	hbrError = hbrBlack;
    }
    else {
	SetRect(&rcErrorText,
	    640 / 2 + 100, 480 / 2, (640 / 7) * 6, (480 / 4) * 3);
	hbrError = hbrCueBorder;
    }
    pparaError = RetrieveTopic(id, &rcErrorText);
    for (index = 0; pparaError[index] != NULL; index++)
	ClientRcToDesktopRc(&pparaError[index]->rc);

    // Calculate what portion of the screen needs redrawing

    CopyRect(&rcErrorFrame, &rcErrorText);
    InflateRect(&rcErrorFrame,
	ERROR_FRAME_TO_TEXT_SPACING + WIDTH_ERROR_BORDER,
	ERROR_FRAME_TO_TEXT_SPACING + WIDTH_ERROR_BORDER);

    CopyRect(&bmpdataError.rc, &rcErrorFrame);

    // Create a bitmap of whatever is under the error message

    width = RECT_WIDTH(rcErrorFrame);
    height = RECT_HEIGHT(rcErrorFrame);

    if ((bmpdataError.hbmp = CreateBitmap(width, height,
	    (BYTE) GetDeviceCaps(hdcClient, PLANES),
	    (BYTE) GetDeviceCaps(hdcClient, BITSPIXEL),
	    NULL)) == NULL) {
	wErrorReport(IDS_INSUFFICIENT_MEMORY);
	return;
    }

    // Blit the window into the bitmap

    hbmpOldMemory = SelectObject(hdcMemory, bmpdataError.hbmp);
    wassert(hbmpOldMemory != NULL);
    BitBlt(hdcMemory, 0, 0, width, height, hdcDesktop,
	offXDesktop + rcErrorFrame.left, offYDesktop + rcErrorFrame.top,
	SRCCOPY);
    SelectObject(hdcMemory, hbmpOldMemory);

    InvalidateRect((hwndHelp != NULL ? hwndHelp : hwndClient), &rcErrorFrame,
	FALSE);

    if (fDrawCue)
	InvalidateRect(hwndClient, &rcCue, TRUE);
}


/***************************************************************************

    FUNCTION:	RemoveErrorMsg

    PURPOSE:	Remove any existing error/query message

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	30-Jun-1991 [ralphw]

***************************************************************************/

void _pascal RemoveErrorMsg(void)
{
    if (pparaError == NULL)
	return;
    wassert(bmpdataError.hbmp != NULL);

    LocalFree((HANDLE) pparaError);
    pparaError = NULL;

    BlitToDC(hdcDesktop, hdcMemory, bmpdataError.hbmp, &bmpdataError.rc);

    RemoveObject(&bmpdataError.hbmp);

    uQueryType = QUERY_NONE;
    InvalidateRect((hwndHelp != NULL ? hwndHelp : hwndClient), &rcErrorFrame,
	TRUE);

    if (fDrawCue)
	InvalidateRect(hwndClient, &rcCue, FALSE);
}


/***************************************************************************

    FUNCTION:	DrawErrorMsg

    PURPOSE:	Draw error box and text in response to WM_PAINT message

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	30-Jun-1991 [ralphw]

***************************************************************************/

void _pascal DrawErrorMsg(const PPAINTSTRUCT ppaint)
{
    RECT rc;
    int i, index;

    CopyRect(&rc, &rcErrorFrame);	 // get a local copy of the rectangle

    if (!IsRectInRect(&ppaint->rcPaint, &rc))
	return;

    ClientRcToDesktopRc(&rc);

    // Draw a wide frame

    for (i = 0; i < WIDTH_ERROR_BORDER; i++) {
	FrameRect(hdcDesktop, &rc, hbrError);
	InflateRect(&rc, -1, -1);
    }

    FillRect(hdcDesktop, &rc, hbrWhite);

    for (index = 0; pparaError[index] != NULL; index++)
	DrawParagraph(pparaError[index], hdcDesktop);

    /*
     * If we don't validate our rectangle, then child windows can paint
     * on top of it.
     */

    DesktopRcToClientRc(&rc);
    ValidateRect(hwndClient, &rcErrorFrame);
}

/***************************************************************************

    FUNCTION:	ErrorReport

    PURPOSE:	Report the error to the user

    RETURNS:

    COMMENTS:
	For non-release versions, the error message will include the file
	and line number where the error occurred.

    MODIFICATION DATES:
	16-Jun-1991 [ralphw]

***************************************************************************/

#ifdef PRIVATE
BOOL _pascal ErrorReport(UINT idString, UINT wLine, PSTR pszFile)
#else
BOOL _pascal ErrorReport(UINT idString)
#endif
{
    SZ szBuf[350];

#ifdef PRIVATE

    strcpy(szBuf, GetStringResource(idString));
    AssertErrorReport(szBuf, wLine, pszFile);

#else

    /*
     * We may be low on memory/resources. So, try to free up some
     * resources before we tell the user they're hosed.
     */

    DeleteAllObjects();

    if (ahwndDrag[0] != NULL)
	DestroyDragWindows();

    strcpy(szBuf, GetStringResource(idString));
    LoadString(hinstApp, IDS_ENTER_TO_EXIT, szBuf + strlen(szBuf), sizeof(szBuf));
    MessageBox(NULL, szBuf, txtZeroLength, MB_OK | MB_ICONEXCLAMATION);

    if (hwndMaster != NULL)
	DestroyWindow(hwndMaster);

#endif

    return FALSE;
}

#ifdef PRIVATE

/***************************************************************************

    FUNCTION:	AssertErrorReport

    PURPOSE:	Write the assertion information to a file, with instructions
		to copy the file to \\ralphw\scratch.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	01-Sep-1991 [ralphw]

***************************************************************************/

static SZ txtErrorFile[] = { "c:\\error.tut" };

static PSTR ppszLessons[] = {
	"LESSON_NOCHANGE",
	"LESSON_CONNECT_DOTS",
	"LESSON_SINGLE_CLICK",
	"LESSON_DOUBLE_CLICK",
	"LESSON_DRAG_CHILD",
};

static PSTR ppszWinScreen[] = {
	"SCREEN_WIN_SECTION_INTRO",
	"SCREEN_PROG_INTRO",
	"SCREEN_OPEN_GROUP",
	"SCREEN_OPEN_GROUP_SUMMARY",
	"SCREEN_APP_OPEN",
	"SCREEN_APP_OPEN_SUMMARY",
	"SCREEN_MAX_INTRO",
	"SCREEN_MAX_BUTTON_INTRO",
	"SCREEN_MAX_BUTTON",
	"SCREEN_MAX_BUTTON_SUMMARY",
	"SCREEN_RESTORE_INTRO",
	"SCREEN_RESTORE",
	"SCREEN_RESTORE_SUMMARY",
	"SCREEN_MIN_INTRO1",
	"SCREEN_MIN_INTRO2",
	"SCREEN_MINIMIZE",
	"SCREEN_MIN_PROGMAN",
	"SCREEN_MIN_SUMMARY",
	"SCREEN_WRITE_RESTORE",
	"SCREEN_WRITE_REST_SUMMARY",
	"SCREEN_MOVING_INTRO",
	"SCREEN_MOVING",
	"SCREEN_MOVING_AGAIN",
	"SCREEN_MOVING_SUMMARY",
	"SCREEN_SIZING_INTRO",
	"SCREEN_SIZING",
	"SCREEN_SIZING_AGAIN",
	"SCREEN_SIZING_SUMMARY",
	"SCREEN_MENU_INTRO1",
	"SCREEN_MENU_INTRO2",
	"SCREEN_MENU_INTRO3",
	"SCREEN_MENU_INTRO4",
	"SCREEN_OPEN_MENU",
	"SCREEN_DIALOG_INTRO1",
	"SCREEN_DIALOG_INTRO2",
	"SCREEN_DIALOG_INTRO3",
	"SCREEN_DIALOG_INTRO4",
	"SCREEN_DIALOG",
	"SCREEN_DIALOG_SUMMARY",
	"SCREEN_BUSYBOX_INTRO",
	"SCREEN_FOCUS_EXPLAIN",
	"SCREEN_FOCUS_INTRO",
	"SCREEN_FOCUS_DOIT",
	"SCREEN_FOCUS_SUMMARY",
	"SCREEN_CLOSE_INTRO",
	"SCREEN_CLOSE_DOIT",
	"SCREEN_CLOSE_SUMMARY",
	"SCREEN_TUTOR_END"
};

static PSTR ppszMouseScreen[] = {
	"SCREEN_TUTOR_INTRO",
	"SCREEN_MOUSE_INTRO1",
	"SCREEN_MOUSE_INTRO3",
	"SCREEN_POINTER_INTRO1",
	"SCREEN_POINTER_INTRO2",
	"SCREEN_POINTER_INTRO3",
	"SCREEN_CONNECT_DOTS",
	"SCREEN_CLICK_INTRO",
	"SCREEN_CLICK_TRY",
	"SCREEN_DBL_INTRO",
	"SCREEN_DBL_DOIT",
	"SCREEN_DRAG_INTRO",
	"SCREEN_DRAG_DOIT"
};

#include <dos.h>
int _cdecl strncmp(PSTR, PSTR, int);

void _pascal AssertErrorReport(PSTR pszExpression, UINT line, PSTR pszFile)
{
    SZ szBuf[200], szLesson[50], szScreen[50], szErrorFile[30];
    HFILE hf;
    OFSTRUCT of;
    struct find_t find;

    // Avoid an infinite assertion loop

    if (fAsserted)
	return;
    else
	fAsserted = TRUE;

    DeleteAllObjects();

    if (strncmp(pszExpression, "CountBitmaps", 11) == 0) {
	int i;
	PSTR psz = (PSTR) LocalAlloc(NONZEROLPTR, 200);

	strcpy(psz, pszExpression);
	pszExpression = psz;
	for (i = MAX_BITMAPS - 1; i >= 0; i--) {
	    if (bmpdata[i].hbmp != NULL)
		break;
	}
	i++;
	szBuf[0] = ':';
	szBuf[1] = (SZ) i + (SZ) '0';
	szBuf[2] = '\0';
	strcat(pszExpression, szBuf);
    }

    if (_dos_findfirst("c:*.*", _A_VOLID, &find) != 0)
	strcpy(szErrorFile, txtErrorFile);
    else {
	strcpy(szErrorFile, "c:\\");
	strlwr(find.name);
	strcat(szErrorFile, find.name);
	szErrorFile[10] = '\0';
	strcat(szErrorFile, ".tut");
    }

    of.cBytes = sizeof(OFSTRUCT);
    hf = OpenFile(szErrorFile, &of, OF_CREATE | OF_WRITE);
    if (hf >= 0) {
	sprintf(szBuf, "Version: %s\n%s(%u) : Assertion failure: %s\n",
	    txtVersion, pszFile, line, pszExpression);
	_lwrite(hf, szBuf, strlen(szBuf));

	strcpy(szLesson, ppszLessons[iLesson]);
	if (iScreen >= SCREEN_WIN_SECTION_INTRO)
	    strcpy(szScreen, ppszWinScreen[iScreen - SCREEN_WIN_SECTION_INTRO]);
	else if (iScreen <= SCREEN_DBL_DOIT)
	    strcpy(szScreen, ppszMouseScreen[iScreen]);
	else
	    itoa(iScreen, szScreen, 10);

	sprintf(szBuf, "\tScreen: %s    Lesson: %s\n\tHint: %d\n",
	    szScreen, szLesson, nCueClickStr);
	_lwrite(hf, szBuf, strlen(szBuf));
	_lclose(hf);

	sprintf(szBuf, "An internal error has occurred. Please copy %s to \\\\ralphw\\scratch and send mail to ralphw telling him that you did so.",
	    szErrorFile);
	MessageBox(NULL, szBuf, txtZeroLength, MB_OK);
    }
    else {
	MessageBox(NULL, GetStringResource(IDS_FATAL_ERROR), txtZeroLength,
	    MB_OK);
    }

    DestroyWindow(hwndMaster);
}

#endif

#ifdef DEBUG

void _pascal doDRC(PSTR pszRcName, PRECT prc)
{
    sprintf(szErrorBuf, "%s: %d %d %d %d\n", pszRcName,
	prc->left, prc->top, prc->right, prc->bottom);
    OutputDebugString(szErrorBuf);
}

void _pascal doDI(PSTR pszIntName, int i)
{
    sprintf(szErrorBuf, "%s: %d\n", pszIntName, i);
    OutputDebugString(szErrorBuf);
}

void _pascal doDHex(PSTR pszIntName, UINT ui)
{
    sprintf(szErrorBuf, "%s: %x\n", pszIntName, ui);
    OutputDebugString(szErrorBuf);
}

#endif
