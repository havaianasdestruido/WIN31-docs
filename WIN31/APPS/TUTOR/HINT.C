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
#define NOSOUND
#define NOSYSCOMMANDS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH
#define NOWINMESSAGES
#define NOWINOFFSETS
#define NOWINSTYLES

/* End AddDef created defines */

#define OEMRESOURCE	// Include OBM_ constants

#define STRICT

#include <windows.h>
#include "header.h"
#include "help.h"
#include "screen.h"
#include "text.h"
#include "busybox.h"
#include "dialogs.h"


/***************************************************************************

    FUNCTION:	doHint

    PURPOSE:	Display a hint box

    PARAMETERS:
	idString -- if non-zero, use this string id

    RETURNS:	None

    COMMENTS:
	If idString is zero, the string to display is determined by the
	current screen.

    MODIFICATION DATES:
	28-Aug-1991 [ralphw]
	15-Jan-1992 [ralphw]
	    Add the idString parameter

***************************************************************************/

void _pascal doHint(int idString)
{
    RECT    rc;
    BITMAP  bmp;
    HBITMAP hbmpReduce;
    SZ	    szBuf[20];

    if (fShowingToMe)
	goto ClickContinue;

    if (idString != 0) {	// was the string id specified?

	// Are we already showing this hint?

	if (nCueClickStr == idString && fDrawCue)
	    return;

	// If we're showing another hint, remove it

	if (fDrawCue)
	    RemoveCueMsg();

	switch (idString) {
	    case IDS_INSTRUCTION_TXT_ERROR:
	    case IDS_INSTRUCTION_ERROR:

		// Get dimensions of object to point to

		GetWindowRect(GetDlgItem(hwndCurDlg, IDCANCEL),
		    &rcClickObject);

		DrawClickCue(hdcDesktop, NULL, idString);
		break;

	    case IDH_OKAY_NO_SEL_HINT:
		 DrawClickCue(hdcDesktop, NULL, IDH_CANCEL_NO_SEL_HINT);
		 break;

	    default:
#ifdef PRIVATE
		sprintf(szErrorBuf,
		    "\n\tUnknown string id for doHint(): %d\n",
			    idString);
		AssertErrorReport(szErrorBuf, __LINE__, __FILE__);
#endif
		break;
	}

	fDrawCue = TRUE;
	return;
    }

    // No string ID, so figure it out based on the current screen

    switch (iScreen) {
	case SCREEN_OPEN_GROUP_SUMMARY:
	    if (nCueClickStr == IDH_HINT_OPEN_GROUP && fDrawCue)
		return;

	    CopyRect(&rcClickObject, &rcAccIcon);
	    OffsetRect(&rcClickObject, rcProgman.left,
		rcProgman.top + uCaptionHeight * 2);
	    DrawClickCue(hdcDesktop, NULL, IDH_HINT_OPEN_GROUP);
	    break;

	case SCREEN_APP_OPEN_SUMMARY:
	    if (nCueClickStr == IDH_HINT_OPEN_ACC && fDrawCue)
		return;

	    GetWindowRect(hwndAccGroup, &rc);

	    SetRect(&rcClickObject,
		rc.left + arcAccIcons[INDEX_WRITE].left,
		rc.top + arcAccIcons[INDEX_WRITE].top + 2 * uCaptionHeight,
		rc.left + arcAccIcons[INDEX_WRITE].right,
		rc.top + arcAccIcons[INDEX_WRITE].bottom + 2 * uCaptionHeight);

	    /*
	     * We have to use hdcDesktop in order to draw on top of the
	     * Program manager window
	     */

	    DrawClickCue(hdcDesktop, NULL, IDH_HINT_OPEN_ACC);
	    break;

	case SCREEN_MAX_BUTTON_SUMMARY:
	    if (nCueClickStr == IDH_HINT_MAXIMIZE && fDrawCue)
		return;

	    GetWindowRect(hwndWrite, &rc);
	    ScreenRectToClientRect(hwndClient, &rc);
	    hbmpReduce = LoadBitmap(NULL, (LPSTR) OBM_RESTORE);
	    GetObject(hbmpReduce, sizeof(bmp), (LPSTR) &bmp);

	    SetRect(&rcClickObject,
		rc.right - bmp.bmWidth - GetSystemMetrics(SM_CXFRAME),
		rc.top + bmp.bmHeight + GetSystemMetrics(SM_CYFRAME),
		(rc.right - bmp.bmWidth - GetSystemMetrics(SM_CXFRAME)) +
		    bmp.bmWidth,
		rc.top + bmp.bmHeight + GetSystemMetrics(SM_CYFRAME));
	    DrawClickCue(hdcDesktop, NULL, IDH_HINT_MAXIMIZE);
	    break;

	case SCREEN_RESTORE_SUMMARY:
	    if (nCueClickStr == IDH_HINT_RESTORE && fDrawCue)
		return;

	    GetWindowRect(hwndWrite, &rc);
	    ScreenRectToClientRect(hwndClient, &rc);
	    hbmpReduce = LoadBitmap(NULL, (LPSTR) OBM_RESTORE);
	    GetObject(hbmpReduce, sizeof(bmp), (LPSTR) &bmp);

	    CopyRect(&rcClickObject, &rcRestore);
	    DrawClickCue(hdcDesktop, NULL, IDH_HINT_RESTORE);
	    break;

	case SCREEN_MIN_PROGMAN:
	    if (nCueClickStr == IDH_HINT_MINIMIZE && fDrawCue)
		return;

	    GetWindowRect(hwndWrite, &rc);
	    ScreenRectToClientRect(hwndClient, &rc);
	    hbmpReduce = LoadBitmap(NULL, (LPSTR) OBM_RESTORE);
	    GetObject(hbmpReduce, sizeof(bmp), (LPSTR) &bmp);

	    SetRect(&rcClickObject,
		rc.right - bmp.bmWidth - GetSystemMetrics(SM_CXFRAME),
		rc.top + bmp.bmHeight + GetSystemMetrics(SM_CYFRAME),
		(rc.right - bmp.bmWidth - GetSystemMetrics(SM_CXFRAME)) +
		    bmp.bmWidth,
		rc.top + bmp.bmHeight + GetSystemMetrics(SM_CYFRAME));
	    OffsetRect(&rcClickObject, -bmp.bmWidth, 0);
	    DrawClickCue(hdcDesktop, NULL, IDH_HINT_MINIMIZE);
	    break;

	case SCREEN_MIN_SUMMARY:
	    if (nCueClickStr == IDH_HINT_MINIMIZE && fDrawCue)
		return;

	    GetWindowRect(hwndProgman, &rc);
	    hbmpReduce = LoadBitmap(NULL, (LPSTR) OBM_RESTORE);
	    GetObject(hbmpReduce, sizeof(bmp), (LPSTR) &bmp);

	    SetRect(&rcClickObject,
		rc.right - bmp.bmWidth - GetSystemMetrics(SM_CXFRAME),
		rc.top + bmp.bmHeight + GetSystemMetrics(SM_CYFRAME),
		(rc.right - bmp.bmWidth - GetSystemMetrics(SM_CXFRAME)) +
		    bmp.bmWidth,
		rc.top + bmp.bmHeight + GetSystemMetrics(SM_CYFRAME));
	    OffsetRect(&rcClickObject, -bmp.bmWidth, 0);
	    DrawClickCue(hdcDesktop, NULL, IDH_HINT_MINIMIZE);
	    break;

	case SCREEN_WRITE_REST_SUMMARY:
	    if (nCueClickStr == IDH_HINT_RESTORE_WRITE && fDrawCue)
		return;

	    CopyRect(&rcClickObject, &rcWriteIcon);
	    ClientRcToDesktopRc(&rcClickObject);
	    DrawClickCue(hdcDesktop, NULL, IDH_HINT_RESTORE_WRITE);
	    break;

	case SCREEN_SIZING_SUMMARY:
	case SCREEN_SIZING_AGAIN:
	    if (nCueClickStr == IDH_SIZING_HINT && fDrawCue)
		return;
	    else if (fDrawCue)
		RemoveCueMsg(); 	// also removes hilight
	    else if (fHighlightDrawn)
		FlashFrameRect();


	    GetWindowRect(hwndWrite, &rcClickObject);
	    rcClickObject.left += 15;
	    rcClickObject.top += uCaptionHeight * 2 + 15;
	    DrawClickCue(hdcDesktop, NULL, IDH_SIZING_HINT);
	    break;


	case SCREEN_MOVING_AGAIN:
	case SCREEN_MOVING_SUMMARY:
	    if (nCueClickStr == IDH_HINT_MOVING && fDrawCue)
		return;

	    CopyRect(&rcClickObject, &rcOrgWrite);
	    rcClickObject.bottom = rcClickObject.top + (int) uCaptionHeight;
	    rcClickObject.left += 150;
	    DrawClickCue(hdcDesktop, NULL, IDH_HINT_MOVING);
	    break;

	case SCREEN_FOCUS_EXPLAIN:
	    if (nCueClickStr == IDS_CLICK_CONTINUE && fDrawCue)
		return;

	    GetWindowRect(hwndContinue, &rcClickObject);

	    /*
	     * Display different message depending on whether we are
	     * showing the "Next Topic" button or the "Continue" button
	     * (same button, but different text).
	     */

	    DrawClickCue(hdcDesktop, NULL,
		(fsBusyHint != BUSY_HINT_NONE ?
		    IDS_CLICK_CONTINUE : IDS_CLICK_NEXT_TOPIC));
	    break;

	case SCREEN_FOCUS_SUMMARY:
	    SetFocus(hwndProgman);
	    if (nCueClickStr == IDS_CLICK_CONTINUE && fDrawCue)
		return;

	    GetWindowRect(hwndWrite, &rcClickObject);
	    rcClickObject.right = rcProgman.left;
	    DrawClickCue(hdcDesktop, NULL, IDH_FOCUS_HINT);
	    break;

	case SCREEN_CLOSE_SUMMARY:
	    if (nCueClickStr == IDS_DBL_CLICK_CLOSE_BOX && fDrawCue)
		return;

	    GetWindowRect(hwndWrite, &rc);
	    hbmpReduce = LoadBitmap(NULL, (LPSTR) OBM_RESTORE);
	    GetObject(hbmpReduce, sizeof(bmp), (LPSTR) &bmp);

	    SetRectUsingWidths(&rcClickObject,
		rc.left + GetSystemMetrics(SM_CXFRAME),
		rc.top + GetSystemMetrics(SM_CYFRAME),
		bmp.bmWidth, bmp.bmHeight);
	    DrawClickCue(hdcDesktop, NULL, IDS_DBL_CLICK_CLOSE_BOX);
	    break;

	case SCREEN_DIALOG_INTRO1:
	    if (nCueClickStr == IDH_CLICK_FMENU_HINT && fDrawCue)
		return;

	    GetWindowRect(hwndWrite, &rcClickObject);
	    rcClickObject.top += uCaptionHeight;
	    rcClickObject.bottom = rcClickObject.top + uCaptionHeight;
	    DrawClickCue(hdcDesktop, NULL, IDH_CLICK_FMENU_HINT);
	    break;

	case SCREEN_DIALOG_SUMMARY:
	    GetDlgItemText(hwndDlgOpen, ID_FILE_NAME, szBuf, sizeof(szBuf));

	    // Has the user chosen a filename yet?

	    if (szBuf[0] == '\0') {
		if (nCueClickStr == IDH_SELECT_FILE_HINT && fDrawCue)
		    return;
		GetWindowRect(GetDlgItem(hwndDlgOpen, IDLB_FILES),
		    &rcClickObject);
		rcClickObject.bottom = rcClickObject.top +
		    nStandardCharHeight * 3;
		DrawClickCue(hdcDesktop, NULL, IDH_SELECT_FILE_HINT);
	    }

	    // User got the file, tell them to click OK

	    else {
		if (nCueClickStr == IDH_CLICK_OK_HINT && fDrawCue)
		    return;
		GetWindowRect(GetDlgItem(hwndDlgOpen, IDOK),
		    &rcClickObject);
		DrawClickCue(hdcDesktop, NULL, IDH_CLICK_OK_HINT);
	    }
	    break;

	case SCREEN_FOCUS_INTRO:

	    // Don't include mouse click as part of the double-click

	    cClicks = 0;
	    if (nCueClickStr == IDH_DBL_CLICK_ICON_HINT && fDrawCue)
		return;
	    CopyRect(&rcClickObject, &rcProgmanIcon);
	    DrawClickCue(hdcDesktop, NULL, IDH_DBL_CLICK_ICON_HINT);
	    break;

	default:
ClickContinue:
	    if (nCueClickStr == IDS_CLICK_CONTINUE && fDrawCue)
		return;

	    if (hwndContinue != NULL && IsWindowVisible(hwndContinue)) {
		GetWindowRect(hwndContinue, &rcClickObject);

		DrawClickCue(hdcDesktop, NULL, IDS_CLICK_CONTINUE);
		break;
	    }

	    return;	// no hint is available
    }

    fDrawCue = TRUE;
}


/***************************************************************************

    FUNCTION:	DisplayArrow

    PURPOSE:	Display an arrow pointing at the object

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	13-Dec-1991 [ralphw]

***************************************************************************/

#define NUM_ARROW_POINTS	3
#define WIDTH_ARROW_FRAME	1

static POINT apts[NUM_ARROW_POINTS], aptsShadow[NUM_ARROW_POINTS];
static POINT apts2[NUM_ARROW_POINTS], aptsShadow2[NUM_ARROW_POINTS];

void _pascal DisplayArrowPointer(HDC hdc)
{
    HRGN hrgn;

    // Don't draw the arrow if an error message is being displayed

    if (pparaError != NULL)
	return;

    hrgn = CreatePolygonRgn(aptsShadow, NUM_ARROW_POINTS, ALTERNATE);
    FillRgn(hdc, hrgn, hbrLtGray);
    REMOVEOBJECT(&hrgn);

    hrgn = CreatePolygonRgn(apts, NUM_ARROW_POINTS, ALTERNATE);
    FillRgn(hdc, hrgn, hbrGreen);

    FrameRgn(hdc, hrgn, hbrBlack, WIDTH_ARROW_FRAME, WIDTH_ARROW_FRAME);
    REMOVEOBJECT(&hrgn);

    if (!IsRectEmpty(&rcArrow2)) {
	hrgn = CreatePolygonRgn(aptsShadow2, NUM_ARROW_POINTS, ALTERNATE);
	FillRgn(hdc, hrgn, hbrLtGray);
	REMOVEOBJECT(&hrgn);

	hrgn = CreatePolygonRgn(apts2, NUM_ARROW_POINTS, ALTERNATE);
	FillRgn(hdc, hrgn, hbrGreen);

	FrameRgn(hdc, hrgn, hbrBlack, WIDTH_ARROW_FRAME, WIDTH_ARROW_FRAME);
	REMOVEOBJECT(&hrgn);
    }
}

/***************************************************************************

    FUNCTION:	CreateArrowPointer

    PURPOSE:	Creates the array of points for drawing the arrow, and
		sets up the rcArrow rectangle to invalidate to draw/erase

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	14-Dec-1991 [ralphw]

***************************************************************************/

/*
 * The OJBECT_????_INDENT constants determine how far into the object the
 * pointer will be drawn.
 */

#define OBJECT_HORZ_INDENT 6
#define OBJECT_VERT_INDENT 8

#ifdef PRIVATE

UINT uArrowType;	// used for debugging
RECT rcArrowObject;	// used for debugging

#endif

#define ARROW_UP_WIDTH	12

void _pascal CreateArrowPointer(const PRECT prcObject, UINT uPointerType)
{
    int i, left, height;

    // For the SCREEN_PROG_INTRO screen, we want two arrows

    if (iScreen == SCREEN_PROG_INTRO && !IsRectEmpty(&rcArrow)) {
	CopyRect(&rcArrow2, &rcArrow);
	memcpy(apts2, apts, sizeof(apts2));
	memcpy(aptsShadow2, aptsShadow, sizeof(apts2));
    }

    switch (uPointerType) {

#if 0
	case PTYPE_STRAIGHT_UP:
	    apts[0].x = ARROW_UP_WIDTH;
	    apts[0].y =  0 - OBJECT_VERT_INDENT;
	    apts[1].x =  0;
	    apts[1].y = 29 - OBJECT_VERT_INDENT;
	    apts[2].x = ARROW_UP_WIDTH * 2;
	    apts[2].y = 29 - OBJECT_VERT_INDENT;

	    left = (prcObject->left + (PRECT_WIDTH(prcObject) / 2)) -
		ARROW_UP_WIDTH;

	    aptsShadow[0].x = apts[0].x + left;
	    aptsShadow[0].y = apts[0].y + prcObject->bottom;

	    for (i = 1; i < NUM_ARROW_POINTS; i++) {
		aptsShadow[i].x = apts[i].x + POLY_SHADOW_WIDTH + left;
		aptsShadow[i].y = apts[i].y + POLY_SHADOW_HEIGHT +
		    prcObject->bottom;
	    }

	    SetRect(&rcArrow, apts[1].x, apts[0].y,
		apts[2].x + 1, apts[2].y + 1);
	    break;

	case PTYPE_STRAIGHT_LEFT:
	    height = PRECT_HEIGHT(prcObject) + (12 / 2);

	    apts[0].x =  0 - OBJECT_HORZ_INDENT;
	    apts[0].y = height;
	    apts[1].x = 30 - OBJECT_HORZ_INDENT;
	    apts[1].y = height - 29;
	    apts[2].x = 30 - OBJECT_HORZ_INDENT;
	    apts[2].y = height - 14;

	    left = prcObject->right;

	    aptsShadow[0].x = apts[0].x + left;
	    aptsShadow[0].y = apts[0].y + prcObject->bottom;

	    for (i = 1; i < NUM_ARROW_POINTS; i++) {
		aptsShadow[i].x = apts[i].x + POLY_SHADOW_WIDTH + left;
		aptsShadow[i].y = apts[i].y + POLY_SHADOW_HEIGHT +
		    prcObject->bottom;
	    }
	    aptsShadow[1].y -= 6;	// a bit o' tweaking

	    SetRect(&rcArrow, apts[0].x, apts[1].y,
		apts[1].x + 1, apts[1].y + 1);
	    DRC(rcArrow);
	    break;

#endif

	case PTYPE_DIAG_UP:
	    apts[0].x = 32 + OBJECT_HORZ_INDENT;
	    apts[0].y =  0 - OBJECT_VERT_INDENT;
	    apts[1].x = 18 + OBJECT_HORZ_INDENT;
	    apts[1].y = 29 - OBJECT_VERT_INDENT;
	    apts[2].x =  3 + OBJECT_HORZ_INDENT;
	    apts[2].y = 14 - OBJECT_VERT_INDENT;

	    left = prcObject->left - 32;

	    aptsShadow[0].x = apts[0].x + left;
	    aptsShadow[0].y = apts[0].y + prcObject->bottom;

	    for (i = 1; i < NUM_ARROW_POINTS; i++) {
		aptsShadow[i].x = apts[i].x + POLY_SHADOW_WIDTH + left;
		aptsShadow[i].y = apts[i].y + POLY_SHADOW_HEIGHT +
		    prcObject->bottom;
	    }

	    SetRect(&rcArrow, apts[2].x, apts[0].y,
		apts[0].x + 1, apts[1].y + 1);
	    break;

	case PTYPE_STRAIGHT_RIGHT:
	    height = PRECT_HEIGHT(prcObject) + (12 / 2);

	    apts[0].x = 30 + OBJECT_HORZ_INDENT;
	    apts[0].y = 12 - height;
	    apts[1].x =  0 + OBJECT_HORZ_INDENT;
	    apts[1].y =  0 - height;
	    apts[2].x =  0 + OBJECT_HORZ_INDENT;
	    apts[2].y = 24 - height;

	    left = prcObject->left - 30;

	    aptsShadow[0].x = apts[0].x + left;
	    aptsShadow[0].y = apts[0].y + prcObject->bottom;

	    for (i = 1; i < NUM_ARROW_POINTS; i++) {
		aptsShadow[i].x = apts[i].x + POLY_SHADOW_WIDTH + left;
		aptsShadow[i].y = apts[i].y + POLY_SHADOW_HEIGHT +
		    prcObject->bottom;
	    }

	    SetRect(&rcArrow, apts[1].x - 1, apts[1].y,
		apts[0].x + 1, apts[2].y + 1);
	    break;

	case PTYPE_LEFT_DOWN:
	    height = OBJECT_VERT_INDENT - PRECT_HEIGHT(prcObject);

	    apts[0].x = 3 - OBJECT_HORZ_INDENT;
	    apts[0].y = height;
	    apts[1].x = 18 - OBJECT_HORZ_INDENT;
	    apts[1].y = height - 29;
	    apts[2].x = 33 - OBJECT_HORZ_INDENT;
	    apts[2].y = height - 14;

	    left = prcObject->right;

	    for (i = 0; i < NUM_ARROW_POINTS; i++) {
		aptsShadow[i].x = apts[i].x + POLY_SHADOW_WIDTH + left;
		aptsShadow[i].y = apts[i].y + POLY_SHADOW_HEIGHT +
		    prcObject->bottom;
	    }
	    aptsShadow[0].y -= 6;

	    SetRect(&rcArrow, apts[0].x, apts[1].y,
		apts[2].x + 1, apts[0].y + 1);
	    break;

	default:
	    wassert("Unknown pointer type" == NULL);
	    break;
    }

    for (i = 0; i < NUM_ARROW_POINTS; i++) {
	apts[i].x += left;
	apts[i].y += prcObject->bottom;
    }
    OffsetRect(&rcArrow, left, prcObject->bottom);
    rcArrow.right += POLY_SHADOW_WIDTH;
    rcArrow.bottom += POLY_SHADOW_HEIGHT;

    fDrawArrowPointer = TRUE;
    InvalidateRect(hwndClient, &rcArrow, FALSE);
}


/***************************************************************************

    FUNCTION:	DestroyArrowPointer

    PURPOSE:	Remove the arrow pointer

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	13-Dec-1991 [ralphw]

***************************************************************************/

void _pascal DestroyArrowPointer(void)
{
    if (fDrawArrowPointer) {
	InvalidateRect(hwndClient, &rcArrow, TRUE);
	SetRectEmpty(&rcArrow);
	if (!IsRectEmpty(&rcArrow2)) {
	    InvalidateRect(hwndClient, &rcArrow2, TRUE);
	    SetRectEmpty(&rcArrow2);
	}
    }
    fDrawArrowPointer = FALSE;
}
