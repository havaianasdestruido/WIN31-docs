/****************************************************************************

    MODULE:	drawdot.c

    COMMENTS:	Contains various functions for handling the first lesson
		which connects the various dots (bitmaps)

		The term "dots" is used in the comments. These are actually
		five bitmaps. The user must pass the mouse over each of the
		five bitmaps in order. When a bitmap is passed over with the
		mouse, the bitmap is removed, and a frame is drawn to the
		next bitmap.

****************************************************************************/

/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOLOR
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
#define NORESOURCE
#define NOSCROLL
#define NOSHOWWINDOW
#define NOSOUND
#define NOSYSCOMMANDS
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH
#define NOWINOFFSETS
#define NOWINSTYLES

/* End AddDef created defines */

#define STRICT

#include <windows.h>
#include "header.h"
#include "help.h"
#include "text.h"	// text typedefs and defines
#include "defines.h"

#define MAX_DOTS 5

static RECT arcDots[MAX_DOTS], arcFrame[MAX_DOTS - 1], arcTargets[MAX_DOTS];
static BOOL afDotHit[MAX_DOTS];
static HBITMAP ahbmpDots[MAX_DOTS];

/***************************************************************************

    FUNCTION:	ProcessDotMessages

    PURPOSE:	Process messages needed for the connect-the-dots lesson

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	01-Jul-1991 [ralphw]

***************************************************************************/

LRESULT _pascal ProcessDotMessages(HWND hwnd, UINT msg, WPARAM wParam,
    LPARAM lParam)
{
    POINT pt;
    int i;
    PAINTSTRUCT ps;

    switch (msg) {
	case WM_MOUSEMOVE:
	    pt.x = LOWORD(lParam);
	    pt.y = HIWORD(lParam);
	    for (i = 0; i < MAX_DOTS; i++) {
		if (!afDotHit[i] && PtInRect(&arcTargets[i], pt)) {

		    /*
		     * It's valid only if it's the first dot, or the
		     * previous dot has been set to true.
		     */

		    if (i == 0 || i > 0 && afDotHit[i - 1]) {
			afDotHit[i] = TRUE;

			// Erase the bitmap

//			ClientRcToDesktopRc(&arcDots[i]);
			FillRect(hdcClient, &arcDots[i], hbrWhite);
//			DesktopRcToClientRc(&arcDots[i]);

			// Make the frame underneath get drawn

			InvalidateRect(hwndClient, &arcDots[i], FALSE);

			if (i == MAX_DOTS - 1)
			    NextScreen();
			else
			    InvalidateRect(hwndClient, &arcFrame[i], FALSE);
		    }
		}
	    }
	    break;

	case WM_PAINT:
	    BeginPaint(hwnd, &ps);

	    if (ps.fErase && !fNoRedrawBackground)
		FillRect(ps.hdc, &ps.rcPaint, hbrWhite);

	    /*
	     * Draw the entire frame. We'll erase the portions that we
	     * don't want yet.
	     */

	    for (i = 0; i < MAX_DOTS; i++) {
		if (afDotHit[i])
		    break;
	    }
	    if (i < MAX_DOTS) {

		// Draw the frame, then erase the portions we don't want

		DrawWindowFrame(ps.hdc, &rcClientProgman, SOLID);
		for (i = 0; i < MAX_DOTS; i++) {
		    if (!afDotHit[i]) {
			FillRect(ps.hdc, &arcFrame[i], hbrWhite);
		    }
		}
	    }

	    // Draw all remaining bitmaps

	    for (i = 0; i < MAX_DOTS; i++) {
		if (!afDotHit[i]) {
		    BlitToDC(ps.hdc, hdcMemory, ahbmpDots[i],
			&arcDots[i]);
		}
	    }
	    if (pparaMaster != NULL) {

		/*
		 * Both these functions will return immediately if their
		 * respective rectangles are not in the update rectangle.
		 */

		DrawTextWindowFrame(ps.hdc, &rcMainText, &ps);
		RedrawParagraphs(pparaMaster, &ps);
	    }

	    if (pparaError != NULL)
		DrawErrorMsg(&ps);
	    EndPaint(hwnd, &ps);
	    break;

	default:	// Passes it on if unproccessed
	    return (DefWindowProc(hwnd, msg, wParam, lParam));

    }
    return 0L;
}


/***************************************************************************

    FUNCTION:	BeginDotProcessing

    PURPOSE:	Initialize everything needed for processing the
		"connect-the-dots" lesson

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	27-Jun-1991 [ralphw]
	02-Jul-1991 [ralphw]
	    Load bitmaps from database instead of resource file

***************************************************************************/

void _pascal BeginDotProcessing()
{
    BITMAP bmp;
    int i;
    BMPDATA bpdTmp;

    GetBmpFromTopic(IDH_BMP_DOT1, &bpdTmp);
    ahbmpDots[0] = bpdTmp.hbmp;
    GetBmpFromTopic(IDH_BMP_DOT2, &bpdTmp);
    ahbmpDots[1] = bpdTmp.hbmp;
    GetBmpFromTopic(IDH_BMP_DOT3, &bpdTmp);
    ahbmpDots[2] = bpdTmp.hbmp;
    GetBmpFromTopic(IDH_BMP_DOT4, &bpdTmp);
    ahbmpDots[3] = bpdTmp.hbmp;
    GetBmpFromTopic(IDH_BMP_DOT5, &bpdTmp);
    ahbmpDots[4] = bpdTmp.hbmp;

    // Make certain they all got loaded

    for (i = 0; i < MAX_DOTS; i++) {
	if (ahbmpDots[i] == NULL) {
	    wErrorReport(IDS_INSUFFICIENT_MEMORY);
	    return;
	}
    }

    GetObject(ahbmpDots[0], sizeof(BITMAP), (LPBYTE) &bmp);

    // All bitmaps had better be the same size! Set their destinations.

    SetRect(&arcDots[0],
	PROGMAN_LEFT - (bmp.bmWidth / 2),
	PROGMAN_TOP - (bmp.bmHeight / 2),
	PROGMAN_LEFT + (bmp.bmWidth / 2),
	PROGMAN_TOP + (bmp.bmHeight / 2));
    SetRect(&arcDots[1],
	PROGMAN_RIGHT - (bmp.bmWidth / 2),
	PROGMAN_TOP - (bmp.bmHeight / 2),
	PROGMAN_RIGHT + (bmp.bmWidth / 2),
	PROGMAN_TOP + (bmp.bmHeight / 2));
    SetRect(&arcDots[2],
	PROGMAN_RIGHT - (bmp.bmWidth / 2),
	PROGMAN_BOTTOM - (bmp.bmHeight / 2),
	PROGMAN_RIGHT + (bmp.bmWidth / 2),
	PROGMAN_BOTTOM + (bmp.bmHeight / 2));
    SetRect(&arcDots[3],
	PROGMAN_LEFT - (bmp.bmWidth / 2),
	PROGMAN_BOTTOM - (bmp.bmHeight / 2),
	PROGMAN_LEFT + (bmp.bmWidth / 2),
	PROGMAN_BOTTOM + (bmp.bmHeight / 2));

    SetRect(&arcDots[4],
	PROGMAN_LEFT + ((PROGMAN_RIGHT - PROGMAN_LEFT) / 2 -
	    (bmp.bmWidth / 2)),
	PROGMAN_TOP + (RECT_HEIGHT(rcProgman) / 2 -
	    (bmp.bmHeight / 2)),
	PROGMAN_LEFT + ((PROGMAN_RIGHT - PROGMAN_LEFT) / 2 +
	    (bmp.bmWidth / 2)),
	PROGMAN_TOP + (RECT_HEIGHT(rcProgman) / 2 +
	    (bmp.bmHeight / 2)));

    // Set the frame drawing positions

    SetRect(&arcFrame[3], PROGMAN_LEFT - FRAME_BORDER_WIDTH,
	PROGMAN_TOP - FRAME_BORDER_WIDTH,
	PROGMAN_LEFT + 1, PROGMAN_BOTTOM + FRAME_BORDER_WIDTH);
    SetRect(&arcFrame[0], PROGMAN_LEFT - FRAME_BORDER_WIDTH,
	PROGMAN_TOP - FRAME_BORDER_WIDTH,
	PROGMAN_RIGHT + FRAME_BORDER_WIDTH, PROGMAN_TOP + 1);
    SetRect(&arcFrame[1], PROGMAN_RIGHT, PROGMAN_TOP - FRAME_BORDER_WIDTH,
	PROGMAN_RIGHT + FRAME_BORDER_WIDTH,
	PROGMAN_BOTTOM + FRAME_BORDER_WIDTH);
    SetRect(&arcFrame[2], PROGMAN_LEFT - FRAME_BORDER_WIDTH, PROGMAN_BOTTOM,
	PROGMAN_RIGHT + FRAME_BORDER_WIDTH,
	PROGMAN_BOTTOM + FRAME_BORDER_WIDTH);

    lmemset(afDotHit, FALSE, sizeof(afDotHit)); 	// clear all flags

    // Set the target rectangle to be smaller then the actual bitmap

    memcpy(arcTargets, arcDots, sizeof(arcDots));
    for (i = 0; i < MAX_DOTS; i++)
	InflateRect(&arcTargets[i], -15, -15);

}


/***************************************************************************

    FUNCTION:	EndDotProcessing

    PURPOSE:	Free resources associated with dot processing

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	27-Jun-1991 [ralphw]

***************************************************************************/

void _pascal EndDotProcessing(void)
{
    int i;

    for (i = 0; i < MAX_DOTS; i++)
	RemoveObject(&ahbmpDots[i]);
}
