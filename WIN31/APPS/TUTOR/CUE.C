/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOMM
#define NODEFERWINDOWPOS
#define NOGDICAPMASKS
#define NOKERNEL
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
#define NOSYSCOMMANDS
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH
#define NOWINMESSAGES
#define NOWINOFFSETS
#define NOWINSTYLES

/* End AddDef created defines */

#define STRICT

#include <windows.h>
#include "header.h"
#include "help.h"
#include "dialogs.h"
#include "screen.h"

static void _pascal NEAR DrawLeftDownArrowCue(HDC hdc, PRECT prcObject);
static void _pascal NEAR DrawRightDownArrowCue(HDC hdc, PRECT prcObject);
static void _pascal NEAR DrawLeftArrowCue(HDC hdc, PRECT prcObject);
static void _pascal NEAR DrawRightArrowCue(HDC hdc, PRECT prcObject);
static void _pascal NEAR InitCueRectangle(HDC hdc, PRECT prc);
static void _pascal NEAR DrawPolygonWithText(HDC hdc, POINT *apts, int cPoints, PRECT prc);
static void _pascal NEAR DrawRightUpArrowCue(HDC hdc, PRECT prcObject);
static void _pascal NEAR DrawLeftUpArrowCue(HDC hdc, PRECT prcObject);
static void _pascal NEAR DrawNonArrowCue(HDC hdc, PRECT prcObject);
static BOOL _pascal NEAR CreatePolyShadow(HDC hdc, POINT *apts, int cPoints);

#if 0
static void _pascal NEAR DrawMiddleUpArrowCue(HDC hdc, PRECT prcObject);
static void _pascal NEAR DrawMiddleDownArrowCue(HDC hdc, PRECT prcObject);
#endif

static SZ szCueText[MAX_STRING_RESOURCE_LEN];

#define MIDDLE_CUE_ARROW	30
#define HEIGHT_CUE_ARROW	37

#define WIDTH_CUE_BORDER	2

#define WIDTH_CUE_DN_ARROW	37
#define WIDTH_CUE_LF_ARROW	20
#define CUE_SPACE_POINT_AND_OBJECT (SHADOW_HEIGHT + 3 + FRAME_BORDER_WIDTH)

#define MAX_TEXT_WIDTH			190
#define HEIGHT_CUE_POINTER		 60
#define CUE_FRAME_TO_TEXT_SPACING	 11

/***************************************************************************

    FUNCTION:	DrawClickCue

    PURPOSE:	Displays the cue telling the user where to click

    RETURNS:

    COMMENTS:
	If ppaint is NULL, then no checking is made to see if this is
	simply a repaint operation

	The shape of the pointer is determined by the index being passed in.

    MODIFICATION DATES:
	26-Jun-1991 [ralphw]

***************************************************************************/

void _pascal DrawClickCue(HDC hdc, const PPAINTSTRUCT ppaint, UINT index)
{
    RECT rcDrag;
    int  idString;

    /*
     * If we're repainting, return immediately if the update rectangle
     * doesn't include our area.
     */

    if (ppaint != NULL && rcCue.right > 0)
	if (!IsRectInRect(&ppaint->rcPaint, &rcCue))
	    return;

    if (nCueClickStr == -1 && iLesson != LESSON_NOCHANGE)
	index = 0;

    switch (iLesson) {
	case LESSON_SINGLE_CLICK:
	    idString = index + IDS_CLICK_CLOSE_BOX;
	    rcDrag = dragdata[index].rclDest;
	    break;

	case LESSON_DOUBLE_CLICK:
	    idString = index + IDS_DBL_CLICK_CLOSE_BOX;
	    rcDrag = dragdata[index].rclStart;
	    break;

	case LESSON_DRAG_CHILD:
	    idString = index + IDS_DRAG_CLOSE_BOX;
	    rcDrag = dragdata[index].rclStart;
	    break;

	case LESSON_NOCHANGE:
	default:
	    idString = index;
    }

    wassert(idString != 0);

    if (nCueClickStr != (int) index) {
	RetrieveAdvisorString(idString, szCueText, sizeof(szCueText));
	nCueClickStr = index;
    }

    if (iLesson == LESSON_SINGLE_CLICK) {
	switch (index) {
	    case ID_DRAG_CLOSE:
		DrawLeftUpArrowCue(hdc, &rcDrag);
		break;

	    case ID_DRAG_REDUCE:
	    case ID_DRAG_ZOOM:
	    case ID_DRAG_TITLE:
	    case ID_DRAG_MENU:
		DrawRightUpArrowCue(hdc, &rcDrag);
		break;

	    case ID_DRAG_MAIN_GROUP:
		DrawRightDownArrowCue(hdc, &rcDrag);
		break;

	    case ID_DRAG_ACC_GROUP:
		DrawLeftDownArrowCue(hdc, &rcDrag);
		break;

	    default:
#ifdef PRIVATE
		sprintf(szErrorBuf, "\n\tUnknown single-click id: =%d\n", index);
		AssertErrorReport(szErrorBuf, __LINE__, __FILE__);
#endif
		break;
	}
    }
    else if (iLesson == LESSON_DRAG_CHILD) {
	switch (index) {
	    case ID_DRAG_CLOSE:
		DrawLeftArrowCue(hdc, &rcDrag);
		break;

	    case ID_DRAG_TITLE:
	    case ID_DRAG_REDUCE:
	    case ID_DRAG_ZOOM:
		DrawRightArrowCue(hdc, &rcDrag);
		break;

	    case ID_DRAG_MENU:
		DrawRightArrowCue(hdc, &rcDrag);
		break;

	    case ID_DRAG_MAIN_GROUP:
		DrawRightArrowCue(hdc, &rcDrag);
		break;

	    case ID_DRAG_ACC_GROUP:
		DrawRightArrowCue(hdc, &rcDrag);
		break;

	    default:
#ifdef PRIVATE
		sprintf(szErrorBuf, "\n\tUnknown drag id: =%d\n", index);
		AssertErrorReport(szErrorBuf, __LINE__, __FILE__);
#endif
		break;
	}
    }
    else if (iLesson == LESSON_DOUBLE_CLICK) {
	switch (index) {
	    case ID_DRAG_CLOSE:
		DrawLeftUpArrowCue(hdc, &rcDrag);
		break;

	    case ID_DRAG_REDUCE:
	    case ID_DRAG_ZOOM:
	    case ID_DRAG_TITLE:
		DrawRightUpArrowCue(hdc, &rcDrag);
		break;

	    case ID_DRAG_MENU:
	    case ID_DRAG_ACC_GROUP:
	    case ID_DRAG_MAIN_GROUP:
		DrawRightDownArrowCue(hdc, &rcDrag);
		break;

	    default:
#ifdef PRIVATE
		sprintf(szErrorBuf, "\n\tUnknown double-click id: =%d\n", index);
		AssertErrorReport(szErrorBuf, __LINE__, __FILE__);
#endif
		break;
	}
    }
    else {
	switch (index) {
	    case IDH_HINT_OPEN_GROUP:
		if (fShownToMe)
		    DrawRightUpArrowCue(hdc, &rcClickObject);
		else
		    DrawLeftUpArrowCue(hdc, &rcClickObject);
		break;

	    case IDH_HINT_OPEN_ACC:
	    case IDH_HINT_MOVING:
		DrawRightUpArrowCue(hdc, &rcClickObject);
		break;

	    case IDH_HINT_MAXIMIZE:
	    case IDH_HINT_RESTORE:
	    case IDH_HINT_MINIMIZE:
	    case IDS_CLICK_HERE:
		DrawRightUpArrowCue(hdc, &rcClickObject);
		break;

	    case IDH_HINT_RESTORE_WRITE:
		DrawLeftDownArrowCue(hdc, &rcClickObject);
		break;

	    case IDS_INSTRUCTION_ERROR:
		DrawRightDownArrowCue(hdc, &rcClickObject);
		break;

	    case IDS_MENU_ERROR:
		DrawNonArrowCue(hdc, &rcClickObject);
		break;

	    case IDS_CLICK_CONTINUE:

		if (iScreen == SCREEN_MAX_BUTTON)
		    DrawRightArrowCue(hdc, &rcClickObject);

		/*
		 * The fSideBySideDemoBtns variable is set or cleared by
		 * the CreateClosingTextBox() function. If the buttons are
		 * side by side, we want to draw an up arrow to the
		 * <Continue> button. Otherwise, we should draw a side-ways
		 * arrow. The idea is to keep from covering up the second
		 * button byt the cue.
		 */

		else if (hwndDemo != NULL && IsWindowVisible(hwndDemo)
			&& !fSideBySideDemoBtns)
		    DrawRightArrowCue(hdc, &rcClickObject);
		else if (iScreen == SCREEN_WRITE_RESTORE)
		    DrawRightArrowCue(hdc, &rcClickObject);
		else
		    DrawLeftUpArrowCue(hdc, &rcClickObject);
		break;

	    case IDS_CLICK_NEXT_TOPIC:
		DrawLeftUpArrowCue(hdc, &rcClickObject);
		break;

	    case IDS_INSTRUCTION_TXT_ERROR:
		DrawRightDownArrowCue(hdc, &rcClickObject);
		break;

	    case IDS_SIZE_TO_FLASHING:
	    case IDH_SIZING_HINT:
		DrawNonArrowCue(hdc, &rcClickObject);
		break;

	    case IDH_CLICK_FMENU_HINT:
		DrawRightArrowCue(hdc, &rcClickObject);
		break;

	    case IDH_SELECT_FILE_HINT:
		DrawLeftUpArrowCue(hdc, &rcClickObject);
		break;

	    case IDH_CLICK_OK_HINT:
		DrawRightArrowCue(hdc, &rcClickObject);
		break;

	    case IDH_DBL_CLICK_ICON_HINT:
		DrawLeftDownArrowCue(hdc, &rcClickObject);
		break;

	    case IDH_CANCEL_FILE_SEL_HINT:
		GetWindowRect(GetDlgItem(hwndDlgOpen, ID_DIRECTORIES),
		    &rcClickObject);
		rcClickObject.top += 33;
		rcClickObject.left -= 6;
		DrawNonArrowCue(hdc, &rcClickObject);
		break;

	    case IDH_OKAY_NO_SEL_HINT:
	    case IDH_CANCEL_NO_SEL_HINT:
		GetWindowRect(GetDlgItem(hwndDlgOpen, ID_DIRECTORIES),
		    &rcClickObject);
		rcClickObject.top += 70;
		rcClickObject.left -= 6;
		DrawNonArrowCue(hdc, &rcClickObject);
		break;

	    case IDH_FOCUS_HINT:
		DrawRightUpArrowCue(hdc, &rcClickObject);
		break;

	    case IDS_DBL_CLICK_CLOSE_BOX:
		DrawLeftUpArrowCue(hdc, &rcClickObject);
		break;

	    default:
#ifdef PRIVATE
		sprintf(szErrorBuf, "\n\tUnknown cue index: =%d\n", index);
		AssertErrorReport(szErrorBuf, __LINE__, __FILE__);
#endif
		break;
	}
    }
    if (hdc == hdcMemory)
	InvalidateRect(hwndClient, &rcCue, FALSE);
}




/***************************************************************************

    FUNCTION:	DrawLeftDownArrowCue

    PURPOSE:	Displays cue message with a pointer

    RETURNS:	Does not return a value, but does update the rcCue rectangle

    COMMENTS:
	prcObject is the rectangle containing the object we want to point
	to.

	szCueText must have been set ahead of time

    MODIFICATION DATES:
	27-Jun-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR DrawLeftDownArrowCue(HDC hdc, PRECT prcObject)
{
    RECT  rc;
    POINT apts[6];
    HFONT hfontOld = SelectObject(hdc, hfontHelv10Normal);

    InitCueRectangle(hdc, &rc);

    // reposition to point at the object

    OffsetRect(&rc,
	prcObject->left + (PRECT_WIDTH(prcObject) / 2),
	prcObject->top - rc.bottom - HEIGHT_CUE_ARROW -
	CUE_SPACE_POINT_AND_OBJECT);

    // Keep a copy of the rectangle the cue will occupy

    CopyRect(&rcCue, &rc);
    rcCue.bottom += HEIGHT_CUE_ARROW + SHADOW_HEIGHT;
    rcCue.right += SHADOW_WIDTH;

    // The pen draws outside of the rectangle, so add the extra width

    InflateRect(&rcCue, WIDTH_CUE_BORDER, WIDTH_CUE_BORDER);

#   ifdef COMMENT
    _____________
   +		 +
   |		 |
   |  ___________+
   | /
   |/


#   endif

    // Set up the points for the polygon

    apts[0].x = rc.left;
    apts[0].y = rc.top;
    apts[1].x = rc.right;
    apts[1].y = rc.top;
    apts[2].x = rc.right;
    apts[2].y = rc.bottom;
    apts[3].x = rc.left + WIDTH_CUE_DN_ARROW;
    apts[3].y = rc.bottom;
    apts[4].x = rc.left;
    apts[4].y = rc.bottom + HEIGHT_CUE_ARROW;

    CreatePolyShadow(hdc, apts, 5);
    DrawPolygonWithText(hdc, apts, 5, &rc);


    SelectObject(hdc, hfontOld);
}

/***************************************************************************

    FUNCTION:	DrawRightDownArrowCue

    PURPOSE:	Displays cue message with a pointer

    RETURNS:	Does not return a value, but does update the rcCue rectangle

    COMMENTS:
	prcObject is the rectangle containing the object we want to point
	to.

	szCueText must have been set ahead of time

    MODIFICATION DATES:
	27-Jun-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR DrawRightDownArrowCue(HDC hdc, PRECT prcObject)
{
    RECT  rc;
    POINT apts[6];
    HFONT hfontOld = SelectObject(hdc, hfontHelv10Normal);

    InitCueRectangle(hdc, &rc);

    // reposition to point at the object

    OffsetRect(&rc, prcObject->left + (PRECT_WIDTH(prcObject) / 2) - rc.right,
	prcObject->top - rc.bottom - HEIGHT_CUE_ARROW -
	CUE_SPACE_POINT_AND_OBJECT);

    // Keep a copy of the rectangle the cue will occupy

    CopyRect(&rcCue, &rc);
    rcCue.bottom += HEIGHT_CUE_ARROW + SHADOW_HEIGHT;
    rcCue.right += SHADOW_WIDTH;

    // The pen draws outside of the rectangle, so add the extra width

    InflateRect(&rcCue, WIDTH_CUE_BORDER, WIDTH_CUE_BORDER);

#   ifdef COMMENT
    ______________
   +		 +
   |		 |
   +___________  |
	       \ |
		\|
		 +
#   endif

    apts[0].x = rc.left;
    apts[0].y = rc.top;
    apts[1].x = rc.right;
    apts[1].y = rc.top;
    apts[2].x = rc.right;
    apts[2].y = rc.bottom + HEIGHT_CUE_ARROW;
    apts[3].x = rc.right - WIDTH_CUE_DN_ARROW;
    apts[3].y = rc.bottom;
    apts[4].x = rc.left;
    apts[4].y = rc.bottom;

    CreatePolyShadow(hdc, apts, 5);
    DrawPolygonWithText(hdc, apts, 5, &rc);

    SelectObject(hdc, hfontOld);
}

static void _pascal NEAR DrawRightUpArrowCue(HDC hdc, PRECT prcObject)
{
    RECT  rc;
    POINT apts[8];
    HFONT hfontOld = SelectObject(hdc, hfontHelv10Normal);

    InitCueRectangle(hdc, &rc);

    // reposition to point at the object

    OffsetRect(&rc, prcObject->left + (PRECT_WIDTH(prcObject) / 2) - rc.right,
	prcObject->bottom + 3 + HEIGHT_CUE_ARROW);

    // If the cue doesn't fit, draw it sideways

    if (rcCue.bottom > nClientHeight - 3) {
	SelectObject(hdc, hfontOld);
	DrawRightArrowCue(hdc, prcObject);
	return;
    }

    // Keep a copy of the rectangle the cue will occupy

    CopyRect(&rcCue, &rc);
    rcCue.top -= HEIGHT_CUE_ARROW;
    rcCue.bottom += SHADOW_HEIGHT;
    rcCue.right += SHADOW_WIDTH;

    // The pen draws outside of the rectangle, so add the extra width

    InflateRect(&rcCue, WIDTH_CUE_BORDER, WIDTH_CUE_BORDER);

#   ifdef COMMENT
	       +
	      /|
    _________/ |
   +	       +
   |	       |
   +___________+



#   endif

    apts[0].x = rc.left;
    apts[0].y = rc.top;
    apts[1].x = rc.right - WIDTH_CUE_DN_ARROW;
    apts[1].y = rc.top;
    apts[2].x = rc.right;
    apts[2].y = rc.top - HEIGHT_CUE_ARROW;
    apts[3].x = rc.right;
    apts[3].y = rc.bottom;
    apts[4].x = rc.left;
    apts[4].y = rc.bottom;

    CreatePolyShadow(hdc, apts, 5);
    DrawPolygonWithText(hdc, apts, 5, &rc);

    SelectObject(hdc, hfontOld);
}

static void _pascal NEAR DrawLeftUpArrowCue(HDC hdc, PRECT prcObject)
{
    RECT  rc;
    POINT apts[8];
    HFONT hfontOld = SelectObject(hdc, hfontHelv10Normal);

    InitCueRectangle(hdc, &rc);

    // reposition to point at the object

    OffsetRect(&rc, prcObject->left + (PRECT_WIDTH(prcObject) / 2),
	prcObject->bottom + 3 + HEIGHT_CUE_ARROW);

    // Keep a copy of the rectangle the cue will occupy

    CopyRect(&rcCue, &rc);
    rcCue.top -= HEIGHT_CUE_ARROW;

    rcCue.bottom += SHADOW_HEIGHT;
    rcCue.right += SHADOW_WIDTH;

    // If the cue doesn't fit, draw it sideways

    if (rcCue.bottom > nClientHeight - 3) {
	SelectObject(hdc, hfontOld);
	DrawRightArrowCue(hdc, prcObject);
	return;
    }

    // The pen draws outside of the rectangle, so add the extra width

    InflateRect(&rcCue, WIDTH_CUE_BORDER, WIDTH_CUE_BORDER);

#   ifdef COMMENT

   |\
   | \
   |  \
   |   ----------+
   |		 |
   +_____________+



#   endif

    apts[0].x = rc.left;
    apts[0].y = rc.top - HEIGHT_CUE_ARROW;
    apts[1].x = rc.left + WIDTH_CUE_DN_ARROW;
    apts[1].y = rc.top;
    apts[2].x = rc.right;
    apts[2].y = rc.top;
    apts[3].x = rc.right;
    apts[3].y = rc.bottom;
    apts[4].x = rc.left;
    apts[4].y = rc.bottom;

    CreatePolyShadow(hdc, apts, 5);
    DrawPolygonWithText(hdc, apts, 5, &rc);

    SelectObject(hdc, hfontOld);
}

/***************************************************************************

    FUNCTION:	DrawLeftArrowCue

    PURPOSE:	Displays cue telling user where to click

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	27-Jun-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR DrawLeftArrowCue(HDC hdc, PRECT prcObject)
{
    RECT  rc;
    POINT apts[5];
    HFONT hfontOld = SelectObject(hdc, hfontHelv10Normal);

    InitCueRectangle(hdc, &rc);

    OffsetRect(&rc,
	prcObject->right + WIDTH_CUE_LF_ARROW + WIDTH_CUE_BORDER + 3,
	(PRECT_HEIGHT(prcObject) / 2) + prcObject->top -
	(RECT_HEIGHT(rc) / 2));

    CopyRect(&rcCue, &rc);
    rcCue.left -= WIDTH_CUE_LF_ARROW;
    rcCue.right += SHADOW_WIDTH;
    rcCue.bottom += SHADOW_HEIGHT;

    // If the cue doesn't fit, draw it from the top

    if (rcCue.bottom > nClientHeight - 3) {
	SelectObject(hdc, hfontOld);
	DrawRightDownArrowCue(hdc, prcObject);
	return;
    }

    InflateRect(&rcCue, WIDTH_CUE_BORDER, WIDTH_CUE_BORDER);

#   ifdef COMMENT
    ________
   /	    |
   \________|

#   endif

    apts[0].x = rc.left;
    apts[0].y = rc.top;
    apts[1].x = rc.right;
    apts[1].y = rc.top;
    apts[2].x = rc.right;
    apts[2].y = rc.bottom;
    apts[3].x = rc.left;
    apts[3].y = rc.bottom;
    apts[4].x = rc.left - WIDTH_CUE_LF_ARROW;
    apts[4].y = rc.top + (RECT_HEIGHT(rc) / 2);

    CreatePolyShadow(hdc, apts, 5);
    DrawPolygonWithText(hdc, apts, 5, &rc);
    SelectObject(hdc, hfontOld);
}

/***************************************************************************

    FUNCTION:	DrawRightArrowCue

    PURPOSE:	Displays cue telling user where to click

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	27-Jun-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR DrawRightArrowCue(HDC hdc, PRECT prcObject)
{
    RECT  rc;
    POINT apts[5];
    HFONT hfontOld = SelectObject(hdc, hfontHelv10Normal);

    InitCueRectangle(hdc, &rc);

    OffsetRect(&rc,
	prcObject->left - WIDTH_CUE_LF_ARROW -
	    WIDTH_CUE_BORDER - rc.right - 3,
	(prcObject->top - rc.bottom / 2) +
	    (PRECT_HEIGHT(prcObject) / 2));

    // If the cue doesn't fit, draw it on the other side

    if (rc.left < 3) {
	SelectObject(hdc, hfontOld);
	DrawLeftArrowCue(hdc, prcObject);
	return;
    }

    CopyRect(&rcCue, &rc);
    rcCue.right += WIDTH_CUE_LF_ARROW;
    rcCue.right += SHADOW_WIDTH;
    rcCue.bottom += SHADOW_HEIGHT;

    InflateRect(&rcCue, WIDTH_CUE_BORDER, WIDTH_CUE_BORDER);

#   ifdef COMMENT
    ________
   |	    \
   |________/

#   endif

    apts[0].x = rc.left;
    apts[0].y = rc.top;
    apts[1].x = rc.right;
    apts[1].y = rc.top;
    apts[2].x = rc.right + WIDTH_CUE_LF_ARROW;
    apts[2].y = rc.top + (RECT_HEIGHT(rc) / 2);
    apts[3].x = rc.right;
    apts[3].y = rc.bottom;
    apts[4].x = rc.left;
    apts[4].y = rc.bottom;

    CreatePolyShadow(hdc, apts, 5);
    DrawPolygonWithText(hdc, apts, 5, &rc);
    SelectObject(hdc, hfontOld);
}

/***************************************************************************

    FUNCTION:	DrawNonArrowCue

    PURPOSE:	Does not contain a pointer. Instead, the upper left corner
		of the object is where the rectangle should be placed.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	04-Dec-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR DrawNonArrowCue(HDC hdc, PRECT prcObject)
{
    RECT  rc;
    POINT apts[4];
    HFONT hfontOld = SelectObject(hdc, hfontHelv10Normal);

    InitCueRectangle(hdc, &rc);

    // reposition to point at the object

    OffsetRect(&rc, prcObject->left, prcObject->top);

    // Keep a copy of the rectangle the cue will occupy

    CopyRect(&rcCue, &rc);
    rcCue.bottom += SHADOW_HEIGHT;
    rcCue.right += SHADOW_WIDTH;

    // The pen draws outside of the rectangle, so add the extra width

    InflateRect(&rcCue, WIDTH_CUE_BORDER, WIDTH_CUE_BORDER);

#   ifdef COMMENT
    _______
   +	   +
   |	   |
   +_______+


#   endif

    // Set up the points for the polygon
    apts[0].x = rc.left;
    apts[0].y = rc.top;
    apts[1].x = rc.right;
    apts[1].y = rc.top;
    apts[2].x = rc.right;
    apts[2].y = rc.bottom;
    apts[3].x = rc.left;
    apts[3].y = rc.bottom;

    CreatePolyShadow(hdc, apts, 4);
    DrawPolygonWithText(hdc, apts, 4, &rc);

    SelectObject(hdc, hfontOld);
}

/***************************************************************************

    FUNCTION:	CreatePolyShadow

    PURPOSE:	Given an array of points, create a shadow of the polygon
		region by moving the region to the right and down, and
		filling the region with light gray.

    RETURNS:	FALSE if the region could not be created

    COMMENTS:

    MODIFICATION DATES:
	04-Sep-1991 [ralphw]

***************************************************************************/

static BOOL _pascal NEAR CreatePolyShadow(HDC hdc, POINT *apts, int cPoints)
{
    HRGN hrgn;
    int  i;

    // Adjust the points for the shadow and draw a filled gray region

    for (i = 0; i < cPoints; i++) {
	apts[i].x += POLY_SHADOW_WIDTH;
	apts[i].y += POLY_SHADOW_HEIGHT;
    }

    if ((hrgn = CreatePolygonRgn(apts, cPoints, ALTERNATE)) != NULL) {

	if (hdc != hdcMemory)
	    FillRgn(hdc, hrgn, hbrLtGray);

	REMOVEOBJECT(&hrgn);
    }

    // Reset the points to their original values

    for (i = 0; i < cPoints; i++) {
	apts[i].x -= POLY_SHADOW_WIDTH;
	apts[i].y -= POLY_SHADOW_HEIGHT;
    }

    return (hrgn != NULL);
}


/***************************************************************************

    FUNCTION:	InitCueRectangle

    PURPOSE:	Initialize the Cue rectangle to fit the text in szCueText

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	04-Sep-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR InitCueRectangle(HDC hdc, PRECT prc)
{
    /*
     * Create an initial rectangle the size of the screen, and then call
     * DrawText to resize the rectangle to fit the Cue text.
     */

    SetRectUsingWidths(prc, 0, 0, 640, 480);
//    if (hdc != hdcMemory)
	DrawText(hdc, szCueText, -1, prc,
	    DT_CALCRECT | DT_NOCLIP | DT_LEFT | DT_WORDBREAK);
    if (prc->right > MAX_TEXT_WIDTH) {
	prc->bottom = 480;
	prc->right = MAX_TEXT_WIDTH;
	DrawText(hdc, szCueText, -1, prc,
	    DT_CALCRECT | DT_NOCLIP | DT_LEFT | DT_WORDBREAK);
    }

    // Make room for the border of the window, and spacing around the text

    prc->right += (2 * WIDTH_CUE_BORDER) + (2 * CUE_FRAME_TO_TEXT_SPACING);
    prc->bottom += (2 * WIDTH_CUE_BORDER) + (2 * CUE_FRAME_TO_TEXT_SPACING);
}


/***************************************************************************

    FUNCTION:	DrawPolygonWithText

    PURPOSE:	Draw the Cue polygon with the text

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	04-Sep-1991 [ralphw]
	19-Sep-1991 [ralphw]
	    Use rcText for drawing the text. This rectangle is set by
	    InitCueRectangle and contains only the rectangle that will
	    contain the text, excluding the pointer portion of the rcCue
	    rectangle.
	29-Jan-1992 [ralphw]
	    Changed from region functions to polygon function. Turns out
	    that the polygon function is considerably faster then the region
	    functions. The disadvantage is that Polygon centers the pen,
	    which means that if it is greater then 1 (and it is), it draws
	    outside of the polygon specified.

***************************************************************************/

static void _pascal NEAR DrawPolygonWithText(HDC hdc, POINT *apts,
    int cPoints, PRECT prc)
{
    RECT   rc;
    HBRUSH hbrOld;
    HPEN   hpenOld;
    HPEN   hpenCueBorder;

    if (hdc != hdcMemory) {
	CopyRect(&rc, prc);
	InflateRect(&rc, -CUE_FRAME_TO_TEXT_SPACING,
	    -CUE_FRAME_TO_TEXT_SPACING);
	if (RECT_HEIGHT(rc) < 2 * nStandardCharHeight) {
	    while (RECT_HEIGHT(rc) > nStandardCharHeight) {
		rc.bottom--;
		rc.top++;
	    }
	}
	else if (RECT_HEIGHT(rc) < 3 * nStandardCharHeight) {
	    while (RECT_HEIGHT(rc) > 2 * nStandardCharHeight) {
		rc.bottom--;
		rc.top++;
	    }
	}

	// Create a blue pen

	hpenCueBorder = CreatePen(PS_SOLID, WIDTH_CUE_BORDER,
	    RGB(0, 0, 255));

	hbrOld = SelectObject(hdc, hbrCue);
	hpenOld = SelectObject(hdc, hpenCueBorder);
	Polygon(hdc, apts, cPoints);
	DrawText(hdc, szCueText, -1, &rc, DT_NOCLIP | DT_LEFT | DT_WORDBREAK);
	SelectObject(hdc, hbrOld);
	SelectObject(hdc, hpenOld);
	REMOVEOBJECT(&hpenCueBorder);
    }
}
