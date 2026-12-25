/****************************************************************************

    MODULE:  drawtext.c

    PURPOSE: Contains code used to draw all text in both master and child
	     windows.

    COMMENTS:
	This module is NOT compiled with -Gw


****************************************************************************/

/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOLOR
#define NOCOMM
#define NOCTLMGR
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
#define NOSHOWWINDOW
#define NOSOUND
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
#include "text.h"	// text typedefs and defines
#include "screen.h"
#include <ctype.h>

// Change OUTDENT if we allow hanging indents

#define OUTDENT 		14

#define CLR_ERROR_INTERIOR (RGB(0, 255, 0))

static void _pascal NEAR DrawCurrentText(HDC hdc, PSTR pszText, int nLeftPos, int nMaxWidth, UINT uLeftIndent);

/***************************************************************************

    FUNCTION:	DrawTextWindowFrame

    PURPOSE:	Given a rectangle, draw a frame around the rectangle,
		and add shading around the bottom and right sides

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	21-Jun-1991 [ralphw]
	17-Jan-1992 [ralphw]
	    Use hdcDesktop for the destination in order to be able to
	    draw the frame when the double-click practice window is open,
	    and also to allow drawing a frame within a window such as Write.
	02-Feb-1992 [ralphw]
	    Changed drawing to hdcDesktop to drawing to the supplied hdc.
	    This fixes the problem with the sizing lesson uncovering parts
	    of the text box.

***************************************************************************/

void _pascal DrawTextWindowFrame(HDC hdc, const PRECT prc, const PPAINTSTRUCT ppaint)
{
    RECT rc, rcShade;

    // We need to check for fDrawMousePad until we get the drag demo
    // into the mouse lessons

    // Intro and ending screens don't contain a text box

    if (!fDrawMousePad && hwndHelp == NULL &&
	(iScreen == SCREEN_TUTOR_INTRO || iScreen == SCREEN_MOUSE_END + 1 ||
	    iScreen > SCREEN_TUTOR_END))
	return;

    CopyRect(&rc, prc);     // get a local copy of the rectangle

    // Expand our local copy

    AddFrameToRect(&rc, NO_SHADOW);

    if (ppaint != NULL) {
	rc.right += SHADOW_WIDTH;
	rc.bottom += SHADOW_HEIGHT;
	if (!IsRectInRect(&ppaint->rcPaint, &rc))
	    return;

	rc.right -= SHADOW_WIDTH;
	rc.bottom -= SHADOW_HEIGHT;

	/*
	 * Erase any existing background. We need to do this, because
	 * the text is always the last thing drawn, and MUST cover up
	 * anything underneath it.
	 */


	if (prc == &rcErrorText) {
	    FillRect(hdc, &rc, hbrWhite);
	}
	else {
	    FillRect(hdc, &rc, hbrDYellow);
	}
    }

    // Offset to desktop position

    FrameRect(hdc, &rc, (fsBusyHint == 0) ? hbrBlack : hbrCueBorder);

    SetRect(&rcShade, rc.left + SHADOW_WIDTH, rc.bottom,
	rc.right + SHADOW_WIDTH, rc.bottom + SHADOW_HEIGHT);
    FillRect(hdc, &rcShade, hbrLtGray);    // create bottom shade

    SetRect(&rcShade, rc.right, rc.top + SHADOW_HEIGHT,
	rc.right + SHADOW_WIDTH, rc.bottom);
    FillRect(hdc, &rcShade, hbrLtGray);    // create right shade

    if (fsBusyHint != 0) {
	int i;

	for (i = 1; i < HIGHLIGHT_WIDTH; i++) {
	    InflateRect(&rc, -1, -1);
	    FrameRect(hdcDesktop, &rc, hbrCueBorder);
	}
    }
}

/***************************************************************************

    FUNCTION:	RemoveTextWindowFrame

    PURPOSE:	Remove the specifed window frame and any text within it
		Removal is done by repainting the rectangle with a white
		brush.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	28-Jun-1991 [ralphw]
	09-Sep-1991 [ralphw]
	    Delete the text buffer as well

***************************************************************************/

void _pascal RemoveTextWindowFrame(void)
{
    RECT rc;

    HidePromptButtons();	// Hide any prompt buttons that may be shown

    CopyRect(&rc, &rcMainText); 	// get a local copy of the rectangle

    // Expand our local copy

    AddFrameToRect(&rc, INCLUDE_SHADOW);

    /*
     * Rectangle now matches exactly the dimensions of the frame, however,
     * on a 256-color driver under build 54, the left part of the frame
     * doesn't get redrawn unless we decrement the rectangle by one.
     */

    rc.left--;
    InvalidateRect(hwndClient, &rc, TRUE);

    if (pparaMaster != NULL) {
	LocalFree((HANDLE) pparaMaster);
	pparaMaster = NULL;
    }
}

/***************************************************************************

    FUNCTION:	RedrawParagraphs

    PURPOSE:	Called when a WM_PAINT message is received

    RETURNS:

    COMMENTS:
	We have to copy the paint rectangle to a local copy, because
	IsRectInRect expects near pointers


    MODIFICATION DATES:
	16-Jun-1991 [ralphw]

***************************************************************************/

void _pascal RedrawParagraphs(PPARA * ppara, PPAINTSTRUCT ppaint)
{
    UINT index;
    RECT rect;

    CopyRect(&rect, &ppaint->rcPaint);	// convert to a near rectangle

    for (index = 0; ppara[index] != NULL; index++) {
	if (IsRectInRect(&rect, &ppara[index]->rc))
	    DrawParagraph(ppara[index], ppaint->hdc);
    }
}


/***************************************************************************

    FUNCTION:	DrawParagraph

    PURPOSE:	Draws a single paragraph

    RETURNS:

    COMMENTS:
	Eventually, this will have to handle such fun things as BOLD

    MODIFICATION DATES:
	16-Jun-1991 [ralphw]

***************************************************************************/

void _pascal DrawParagraph(PPARA ppara, HDC hdc)
{
    HFONT hfontOld;
    HFONT hfont = NULL;
    char ch;
    FONTCHANGE *pFntChange = ppara->pFntChange;
    UINT wCurOffset = 0, wOldAlignment;
    DWORD uCurPos;
    int nCharPos, VertOffset = 0;
    BOOL fCalculating = (hdc == hdcMemory);
    HBITMAP hbmpOld;

    SetBkMode(hdc, TRANSPARENT);

    hfontOld = SelectObject(hdc, hfontHelv10Normal);

    if (ppara->fParaType == PARA_DROP_CAP) {
	SelectObject(hdc, hfontTmsRmn24);
	wOldAlignment = SetTextAlign(hdc, TA_UPDATECP);

	// set our initial position

	MoveTo(hdc, ppara->rc.left - OUTDENT, ppara->rc.top - 11);

	TextOut(hdc, 0, 0, ppara->szText, 1);

	uCurPos = GetCurrentPosition(hdc);

	SelectObject(hdc, hfontHelv10Normal);

	nCharPos = LOWORD(uCurPos);

	/*
	 * Find out if we can squeeze the second letter further under the
	 * previous letter's overhang.
	 */

	if ((	 *ppara->szText == 'P' ||
		 *ppara->szText == 'T' ||
		 *ppara->szText == 'F' ||
		 *ppara->szText == 'Y'))
	    nCharPos -= 3;
	else if (*ppara->szText == 'W')
	    nCharPos -= 4;

	MoveTo(hdc, nCharPos, ppara->rc.top + (cLeadCharDiff - 11));

	if (pFntChange == NULL) {
	    DrawCurrentText(hdc, ppara->szText + 1,
		ppara->rc.left, ppara->rc.right - ppara->rc.left,
		ppara->uLeftIndent);
	    SetTextAlign(hdc, wOldAlignment);
	    SelectObject(hdc, hfontOld);
	    return;
	}
	else {
	    wCurOffset = 1;

	    // If the entire paragraph is bold, skip over the first character

	    if (pFntChange->offPara == 0) {
		pFntChange->offPara++;
		pFntChange->cch--;
	    }

	    goto SendTheRest;
	}
    }

    // set our initial position

    MoveTo(hdc, ppara->rc.left, ppara->rc.top);
    wOldAlignment = SetTextAlign(hdc, TA_UPDATECP);

    if (ppara->fParaType == PARA_NLIST) {
	if (!fCalculating && isdigit(ppara->szText[0])) {
	    TextOut(hdc, 0, 0, ppara->szText, 1);
	}
	if (pFntChange == NULL) {
	    DrawCurrentText(hdc, ppara->szText + 2,
		ppara->rc.left, RECT_WIDTH(ppara->rc), ppara->uLeftIndent);
	    SetTextAlign(hdc, wOldAlignment);
	    SelectObject(hdc, hfontOld);
	    return;
	}
	wCurOffset = 3;
    }

    else if (ppara->fParaType == PARA_BLIST) {
	if (ppara->szText[0] == ' ') {
	    DrawCurrentText(hdc, ppara->szText,
		ppara->rc.left, RECT_WIDTH(ppara->rc),
		ppara->uLeftIndent);
	    goto SendTheRest;
	}
	if (!fCalculating && ppara->szText[0] != ' ') {
	    hbmpOld = SelectObject(hdcMemory, bpdBullet.hbmp);

	    /*
	     * Note that the bitmap always has a starting position of 0,0
	     * and therefore .right and .bottom are the width and height
	     * respectively.
	     */

	    BitBlt(hdc, ppara->rc.left, ppara->rc.top +
		(nHelv10CharHeight - bpdBullet.rc.bottom) / 2,
		bpdBullet.rc.right, bpdBullet.rc.bottom,
		hdcMemory, 0, 0, (DWORD) SRCCOPY);
	    SelectObject(hdcMemory, hbmpOld);
	}
    }

    else if (ppara->fParaType == PARA_PROC_LIST) {
	if (!fCalculating && ppara->szText[0] != ' ') {
	    hbmpOld = SelectObject(hdcMemory, bpdDoit.hbmp);

	    /*
	     * Note that the bitmap always has a starting position of 0,0
	     * and therefore .right and .bottom are the width and height
	     * respectively.
	     */

	    BitBlt(hdc, ppara->rc.left - OUTDENT, ppara->rc.top +
		(nHelv10CharHeight - bpdBullet.rc.bottom) / 2,
		bpdBullet.rc.right, bpdBullet.rc.bottom,
		hdcMemory, 0, 0, (DWORD) SRCCOPY);
	    SelectObject(hdcMemory, hbmpOld);
	}
    }
    else if (ppara->fParaType == PARA_LIST) {
	if (pFntChange == NULL) {
	    DrawCurrentText(hdc, ppara->szText,
		ppara->rc.left + uWidthNumberedList,
		RECT_WIDTH(ppara->rc), ppara->uLeftIndent);
	    SetTextAlign(hdc, wOldAlignment);
	    SelectObject(hdc, hfontOld);

	    // Move the cursor back up half a line

	    uCurPos = GetCurrentPosition(hdc);
	    MoveTo(hdc, (int) LOWORD(uCurPos), (int) HIWORD(uCurPos) -
		nStandardCharHeight / 2);
	    return;
	}
	wCurOffset = 3;
    }

    if (pFntChange == NULL)
	DrawCurrentText(hdc, ppara->szText,
	    ppara->rc.left, RECT_WIDTH(ppara->rc), ppara->uLeftIndent);
    else {

SendTheRest:
	while (pFntChange->uType != FNTCHG_END_FONT_CHANGES) {

	     /*
	      * Null-terminate the paragraph where our font change is about
	      * to begin, and draw everything up to that point.
	      */

	    if (pFntChange->offPara > wCurOffset) {
		ch = ppara->szText[pFntChange->offPara];
		ppara->szText[pFntChange->offPara] = '\0';
		DrawCurrentText(hdc, ppara->szText + wCurOffset,
		    ppara->rc.left, RECT_WIDTH(ppara->rc),
		    ppara->uLeftIndent);
		ppara->szText[pFntChange->offPara] = ch;
	    }

	    // update offset to current character

	    wCurOffset = pFntChange->offPara;

	    switch (pFntChange->uType) {
		case FNTCHG_BOLD:

		    // create a logical bold font and select it

		    wassert(hfont == NULL);
		    hfont = CreateLogFont(hdc, txtHelv, 10, TRUE, FALSE);
		    SelectObject(hdc, hfont);
		    break;

		case FNTCHG_SMALLCAPS:

		    // create a logical small-caps font and select it

		    SelectObject(hdc, hfontHelv8Normal);

		    // Adjust the baseline for smallcaps

		    uCurPos = GetCurrentPosition(hdc);
		    VertOffset = HIWORD(uCurPos);
		    MoveTo(hdc, LOWORD(uCurPos), HIWORD(uCurPos) +
			cSmallCapCharDiff);
		    break;

		case FNTCHG_BOLD_SMALLCAPS:

		    // create a logical bold small-caps font and select it

		    hfont = CreateLogFont(hdc, txtHelv, 8, TRUE, FALSE);
		    SelectObject(hdc, hfont);
		    uCurPos = GetCurrentPosition(hdc);
		    VertOffset = HIWORD(uCurPos);
		    MoveTo(hdc, LOWORD(uCurPos), HIWORD(uCurPos) +
			cSmallCapCharDiff);
		    break;

		default:
		    break;
	    }

	    ch = ppara->szText[pFntChange->offPara + pFntChange->cch];
	    ppara->szText[pFntChange->offPara + pFntChange->cch] = '\0';

	    /*
	     * We call the DrawCurrentText even for font changes. The dc
	     * will contain the actual font to use at this point.
	     */

	    DrawCurrentText(hdc, ppara->szText + wCurOffset,
		ppara->rc.left, RECT_WIDTH(ppara->rc), ppara->uLeftIndent);

	    wCurOffset = pFntChange->offPara + pFntChange->cch;
	    ppara->szText[wCurOffset] = ch;
	    if (hfont != NULL) {
		SelectObject(hdc, hfontHelv10Normal);
		REMOVEOBJECT(&hfont);
		if (VertOffset != 0) {
		    uCurPos = GetCurrentPosition(hdc);
		    MoveTo(hdc, LOWORD(uCurPos), VertOffset);
		    VertOffset = 0;
		}
	    }

	    pFntChange++;	// point to the next font change (if any)
	}

	DrawCurrentText(hdc, ppara->szText + wCurOffset,
	    ppara->rc.left, RECT_WIDTH(ppara->rc), ppara->uLeftIndent);

    }

    SetTextAlign(hdc, wOldAlignment);
    SelectObject(hdc, hfontOld);
}

/***************************************************************************

    FUNCTION:	DrawCurrentText

    PURPOSE:	Draw the specified string starting from the current point

    RETURNS:

    COMMENTS:
	This function is used when the paragraph string must be drawn in
	bits and pieces in order to change fonts (bold or italics) within
	the paragraph. The current position (left by the last
	DrawCurrentText or MoveTo) is used as the starting point.

    MODIFICATION DATES:
	02-Aug-1991 [ralphw]

***************************************************************************/

static void _pascal NEAR DrawCurrentText(HDC hdc, PSTR pszText,
    int nLeftPos, int nMaxWidth, UINT uLeftIndent)
{
    int nWidth, nCurLeftPos, nCurTopPos, nCurMaxWidth;
    PSTR psz, pszCur;
    DWORD dwCurPos;
    BOOL fCalculating = (hdc == hdcMemory);

    if (*pszText == '\0')
	return; 	// zero-length string

    if (uLeftIndent != 0) {
	nMaxWidth -= uLeftIndent;
	nLeftPos +=  (int) uLeftIndent;
    }

    /*
     * Get the current position and determine the current maximum width.
     * If the string will fit, draw it and return.
     */

    dwCurPos = GetCurrentPosition(hdc);
    nCurLeftPos = (int) LOWORD(dwCurPos);
    nCurTopPos = (int) HIWORD(dwCurPos);

    if (nCurLeftPos < nLeftPos) {
	MoveTo(hdc, nLeftPos, nCurTopPos);
	nCurLeftPos = nLeftPos;
    }

    nCurMaxWidth = nMaxWidth - (nCurLeftPos - nLeftPos);
    nWidth = (int) LOWORD(GetTextExtent(hdc, pszText, strlen(pszText)));

    /*
     * Unfortunately, TextOut does not correctly update the position if
     * the currently selected font is bold (probably italics as well),
     * so we must update the position manualy by calling GetTextExtent
     * to determine the width of the string.
     */

    if (nWidth < nCurMaxWidth) {
	if (!fCalculating)
	    TextOut(hdc, 0, 0, pszText, strlen(pszText));
	nWidth = (int) LOWORD(GetTextExtent(hdc, pszText, strlen(pszText)));
	MoveTo(hdc, nCurLeftPos + nWidth, nCurTopPos);
	return;
    }

    pszCur = pszText;

    for(;;) {
	psz = pszCur + strlen(pszCur);

	for(;;) {

	    // Look for white space at the end of the string

	    while (*psz != chBreakChar && psz > pszCur)
		psz--;

	    if (psz == pszCur) {

		// It won't fit, so find the first space, and break it there

		if ((psz = strchr(pszCur, chBreakChar)) != NULL) {
		    *psz = '\0';

		    if (fAdjustRightMargin &&
			    nCurMaxWidth < (int) LOWORD(GetTextExtent(hdc,
				pszCur, strlen(pszCur))))
			fWordDidnotFit = TRUE;
		    goto DrawItAnyway;
		}
		else {
		    if (!fCalculating)
			TextOut(hdc, 0, 0, pszCur, strlen(pszCur));
		    if (fAdjustRightMargin &&
			    nCurMaxWidth < (int) LOWORD(GetTextExtent(hdc,
				pszCur, strlen(pszCur))))
			fWordDidnotFit = TRUE;
		    return;
		}
	    }

	    *psz = '\0';

	    // If it fits, draw it

	    if ((int) LOWORD(GetTextExtent(hdc, pszCur, strlen(pszCur))) <
		    nCurMaxWidth) {

DrawItAnyway:
		if (!fCalculating)
		    TextOut(hdc, 0, 0, pszCur, strlen(pszCur));
		*psz = chBreakChar;
		pszCur = psz + 1;	// skip over the space
		MoveTo(hdc, nLeftPos,
		    (int) HIWORD(GetCurrentPosition(hdc)) + nHelv10CharHeight);
		nCurMaxWidth = nMaxWidth;

		break;	// break out of the inner for loop
	    }
	    else
		*psz-- = chBreakChar;
	}

	if ((int) LOWORD(GetTextExtent(hdc, pszCur, strlen(pszCur))) <
		nCurMaxWidth) {
	    dwCurPos = GetCurrentPosition(hdc);
	    nCurLeftPos = (int) LOWORD(dwCurPos);
	    nCurTopPos = (int) HIWORD(dwCurPos);
	    if (!fCalculating)
		TextOut(hdc, 0, 0, pszCur, strlen(pszCur));

	    // Correct the position in case the font is bold or italics

	    nWidth = (int) LOWORD(GetTextExtent(hdc, pszCur, strlen(pszCur)));
	    MoveTo(hdc, nCurLeftPos + nWidth, nCurTopPos);
	    return;
	}
    }
}

/***************************************************************************

    FUNCTION:	RemoveArtAndText

    PURPOSE:

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	04-Jul-1991 [ralphw]
	    Remove any art and main text from the screen

***************************************************************************/

void _pascal RemoveArtAndText(void)
{
    while (bmpdata[0].hbmp != NULL)
	PopBitmaps();
    RemoveTextWindowFrame();
}

/***************************************************************************

    FUNCTION:	CreateLogFont

    PURPOSE:	Get a handle to the font using specified point size and
		facename

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	26-Jul-1991 [ralphw]

***************************************************************************/

#ifdef PRIVATE
UINT uFontWidth = 0;
#endif

HFONT _pascal CreateLogFont(HDC hdc, PSTR pszFace, int nPtSize,
    BOOL fBold, BOOL fItalics)
{
    int nRatio;
    HFONT hfont;
    PLOGFONT plf = (PLOGFONT) LocalAlloc(LMEM_FIXED | LMEM_ZEROINIT,
	sizeof(LOGFONT));

    SetMapMode(hdc, MM_TEXT);

    // Calculate pixels per logical point. Multiple and dived by 100 fir
    // greater accuracy.

    nRatio = (GetDeviceCaps(hdc, LOGPIXELSY) * 100) / 72;

    // create "logical" points

    plf->lfHeight = MulDiv(nPtSize, nRatio, 100);
    if ((nPtSize * nRatio) % 100 >= 50)
	plf->lfHeight++;		// round up, if required

    plf->lfHeight = -plf->lfHeight;	// negative to get char height
    plf->lfItalic = (BYTE) fItalics;
    if (fBold)
	plf->lfWeight = FW_BOLD;
    strcpy((PSTR) plf->lfFaceName, pszFace);

#ifdef PRIVATE

    // Used for testing Internationalization

    plf->lfWidth = uFontWidth;
#endif

    hfont = CreateFontIndirect(plf);
    LocalFree((HLOCAL) plf);

    return hfont;
}


/***************************************************************************

    FUNCTION:	AddFrameToRect

    PURPOSE:	Adjust the Frame to fit around the text

    PARAMETERS:
	prc	current rectangle containing all text
	fsFlags
	    INCLUDE_SHADOW -- include shadow in the rectangle
	    NO_SHADOW	   -- no shadow

	    INVALIDATE_RC  -- invalidate RC

    RETURNS:	None

    COMMENTS:

    MODIFICATION DATES:
	22-Jan-1992 [ralphw]

***************************************************************************/

void _pascal AddFrameToRect(PRECT prc, BOOL fsFlags)
{
    prc->left -= LEFT_FRAME_TO_TEXT_SPACING;
    prc->top -= TOP_FRAME_TO_TEXT_SPACING;
    prc->right += RIGHT_FRAME_TO_TEXT_SPACING;
    prc->bottom += BOTTOM_FRAME_TO_TEXT_SPACING;

    if (fsFlags & INCLUDE_SHADOW) {
	prc->right += SHADOW_WIDTH + 1;
	prc->bottom += SHADOW_HEIGHT;
    }

    if (fsFlags & INVALIDATE_RC)
	InvalidateRect(hwndClient, prc, FALSE);
}
