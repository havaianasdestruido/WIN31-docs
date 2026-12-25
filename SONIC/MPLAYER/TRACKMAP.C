/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/*
 * trackmap.c
 *
 * This file contains the code that implements the "MPlayerTrackMap" control.
 * The control displays the list of tracks contained in the current medium, or
 * a time scale appropriate to the length of the medium, in such a way as to
 * serve as a scale for the scrollbar.
 *
 */


/* include files */

#include <windows.h>
#include <mmsystem.h>
#include "mplayer.h"
#include "sbutton.h"

typedef struct tagScale {
    DWORD	dwInterval;
    WORD	wScale;
} SCALE;

static SCALE CODEBASE aScale[] =
{
    { 1, SCALE_MSEC },
    { 2, SCALE_MSEC },
    { 5, SCALE_MSEC },
    { 10, SCALE_MSEC },
    { 25, SCALE_MSEC },
    { 50, SCALE_MSEC },
    { 100, SCALE_MSEC },
    { 250, SCALE_SECONDS },
    { 500, SCALE_SECONDS },
    { 1000, SCALE_SECONDS },
    { 2000, SCALE_SECONDS },
    { 5000, SCALE_SECONDS },
    { 10000, SCALE_SECONDS },
    { 15000, SCALE_MINUTES },
    { 30000, SCALE_MINUTES },
    { 60000, SCALE_MINUTES },
    { 120000, SCALE_MINUTES },
    { 300000, SCALE_MINUTES },
    { 600000, SCALE_HOURS },
    { 1800000, SCALE_HOURS },
    { 3600000, SCALE_HOURS },
    { 7200000, SCALE_HOURS },
    { 18000000, SCALE_HOURS },
    { 36000000, SCALE_HOURS },
    { 72000000, SCALE_HOURS }
};

static SZCODE	aszNULL[] = "";
static SZCODE	aszOneDigit[] = "0";
static SZCODE	aszTwoDigits[] = "00";
static SZCODE	aszPositionFormat[] = "%0d";
static SZCODE	aszMSecFormat[] = "%ld";
static SZCODE	aszHourFormat[] = "%d%c%02d";
static SZCODE	aszMinuteFormat[] = "%d%c%02d";
static SZCODE	aszSecondFormat[] = "%d%c%02d";
/*
 * fnMPlayerTrackMap()
 *
 * This is the window procedure for windows of class "MPlayerTrackMap".
 * This window shows the position of the start of each track of the
 * current medium or a time scale, displayed above the scrollbar which shows
 * the current play position within the medium.
 *
 */

extern WORD gwCurScale;  /* The current scale in which to draw the track map*/

LONG FAR PASCAL fnMPlayerTrackMap(

HWND	hwnd,			        /*handle to a MPlayerTrackMap window*/
WORD	wMsg,				/* message number		    */
WORD	wParam,				/* message-dependent parameter	    */
LONG	lParam)				/* message-dependent parameter	    */

{
    PAINTSTRUCT	    ps;			/* paint structure for the window   */
    RECT	    rc;			/* dimensions of the window	    */
    POINT	    ptExtent;		/* extent of the track marks	    */
    DWORD	    dwTemp;		/* temporary variable		    */
    char	    szLabel[5];		/* string holding the current label */
    char	    szInfo[23];		/* string holding scale information */
    char	    szTemp[23];		/* temporary string for storage     */
    WORD	    wMaxNumMarks,
		    wMarkNo,
		    wMarkHeight,
		    wMarkStart,
		    wTemp,
		    wThumbWidth,
		    wHour,
		    wMin,
		    wSec,
		    wMsec;
    int		    iOldPosition = -1000;
    int		    iNewPosition;
    WORD	    wScale;
    DWORD	    dwMarkValue;
    WORD	    wTableIndex;
    int		    iLargeMarkSize;
    BOOL            fDidLastMark = FALSE;
    HBRUSH          hbr;

#ifdef GRAYUI
    #define DrawNotch(x)  \
            SelectObject(ps.hdc,hbrButtonHighLight);                \
            PatBlt(ps.hdc,(x),wMarkStart,1,wMarkHeight,PATCOPY);    \
            SelectObject(ps.hdc, hbrButtonShadow);                  \
            PatBlt(ps.hdc,(x)-1,wMarkStart,1,wMarkHeight,PATCOPY);
#else
    #define DrawNotch(x)  \
            PatBlt(ps.hdc,iNewPosition+rc.left,wMarkStart,1,wMarkHeight,BLACKNESS);
#endif

    switch(wMsg) {

	case WM_PAINT:

            BeginPaint(hwnd, &ps);

            GetClientRect(hwnd, &rc);

            /* Set up the colours */

            if (hbr = (HBRUSH)SendMessage(GetParent(hwnd), WM_CTLCOLOR, (WORD)ps.hdc, MAKELONG(hwnd, CTLCOLOR_STATIC)))
                FillRect(ps.hdc, &rc, hbr);

	    /*
	     * Check to see if we actually have a valid device loaded up;
	     * if not, don't display anything
	     *
	     */

	    if (gwDeviceID == NULL || gwStatus == STATUS_EJECTED
		    || gwStatus == STATUS_ERROR || gdwMediaLength == 0
		    || !gfValidMediaInfo) {
		EndPaint(hwnd,&ps);
		SetDlgItemText(ghwndApp, ID_STATIC, aszNULL);
		return 0L;
	    }

	    /* Select the font to use */

	    if (ghfontMap != NULL)
		SelectObject(ps.hdc, ghfontMap);

	    /*
	     * Because the scrollbar thumb takes up space in the inner part
	     * of the scrollbar, compute its width so that we can compensate
	     * for it while displaying the trackmap.
	     *
	     */

	    wThumbWidth = GetSystemMetrics(SM_CXHTHUMB);

            /*
	     * Get the child window rectangle and reduce it such that
	     * it is the same width as the inner part of the scrollbar.
	     *
	     */
            rc.left += GetSystemMetrics(SM_CXHSCROLL);
	    rc.right -= (GetSystemMetrics(SM_CXHSCROLL) + wThumbWidth);

	    /* Compute the extents of the index number text */

	    if (gwCurScale == IDM_TRACKS) {

		dwTemp = GetTextExtent(ps.hdc, aszTwoDigits, 2);
		ptExtent.x = LOWORD(dwTemp);
		ptExtent.y = HIWORD(dwTemp);
		wMarkHeight = (rc.bottom - rc.top) - ptExtent.y;
		wMarkStart = rc.top + ptExtent.y;
	
		/*
		 * Based on the width of the child window, compute the positions
		 * to place the track markers.
		 *
		 */

		for(wMarkNo = 0; wMarkNo < gwNumTracks; wMarkNo++) {

		    /* If this track is zero length, don't mark it, unless it is the end */
		    if ((wMarkNo < gwNumTracks - 1) && (gadwTrackStart[wMarkNo] == gadwTrackStart[wMarkNo + 1]))
			continue;

		    /* Compute the centre point and place a marker there */

		    if (gdwMediaLength == 0)
			iNewPosition = wThumbWidth / 2;
		    else
			iNewPosition = (WORD)muldiv32(
			    gadwTrackStart[wMarkNo] - gdwMediaStart,
			    (DWORD) (rc.right - rc.left), gdwMediaLength) +
			    wThumbWidth / 2;

                    DrawNotch(rc.left + iNewPosition);

		    /*
		     * Get the text ready for printing and centre it above the
		     * marker.
		     *
		     */

		    iNewPosition -= ((wMarkNo + gwFirstTrack) < 10) 
			    ? ptExtent.x / 4 : ptExtent.x / 2;

		    /*
		     * Check to make sure that we are not overwriting the
		     * text from the previous marker.
		     *
		     */

		    if (iNewPosition > iOldPosition) {

			wsprintf(szLabel, aszPositionFormat, wMarkNo + gwFirstTrack);
			TextOut(ps.hdc, iNewPosition+rc.left, 0,
			    szLabel, (wMarkNo < 9) ? 1 : 2 );
			iOldPosition = iNewPosition + ((wMarkNo < 9)
			    ? ptExtent.x / 2 : ptExtent.x);

		    }
		}

                DrawNotch(rc.right + wThumbWidth / 2);

                /* Set the information string correctly */

		wScale = (gwNumTracks > 0) ? SCALE_TRACKS : SCALE_NOTRACKS;
  	        LoadString(ghInst, wScale, szInfo, sizeof(szInfo));
	    }
	    else {

		/*
		 * The scale is set to display time - find out what units
		 * (msec, sec, min, or hour) are most appropriate, for the
		 * scale. This requires us to look at both the overall length
		 * of the medium and the distance between markers (or
		 * granularity).
		 *
		 */
		
		/*
		 * Find the maximum number of markers that we can draw without
		 * cluttering the display too badly, and find the granularity
		 * between these markers.
		 *
		 */
		
		dwTemp = GetTextExtent(ps.hdc, aszOneDigit, 1);
		
		if (gdwMediaLength < 10)
		    iLargeMarkSize = 1;
		else if (gdwMediaLength < 100)
		    iLargeMarkSize = 2;
		else if (gdwMediaLength < 1000)
		    iLargeMarkSize = 3;
		else if (gdwMediaLength < 10000)
		    iLargeMarkSize = 4;
		else
		    iLargeMarkSize = 5;
		
		ptExtent.x = LOWORD(dwTemp);
		ptExtent.y = HIWORD(dwTemp);
		wMarkHeight = (rc.bottom - rc.top) - ptExtent.y;
		wMarkStart = rc.top + ptExtent.y;

		wMaxNumMarks = (rc.right - rc.left) 
			/ (ptExtent.x * (iLargeMarkSize + 4));
		
		for (wTableIndex = sizeof(aScale) / sizeof(SCALE); wTableIndex > 0; 
							wTableIndex--) {
		    if ((aScale[wTableIndex].dwInterval * 6)
							    <= gdwMediaLength)
			break;
		}
		
		if (gfUsesFrames) {
		    wScale = SCALE_FRAMES;
		} else {
		    wScale = aScale[wTableIndex].wScale;
		}
		
		dwMarkValue = gdwMediaStart;
		
		do {
		    
		    /* Compute the centre point and place a marker there */

		    if (gdwMediaLength == 0)
			iNewPosition = wThumbWidth / 2;
		    else
			iNewPosition = (WORD)
			    muldiv32(dwMarkValue - gdwMediaStart,
				(DWORD) (rc.right - rc.left), 
				gdwMediaLength) 
			    + wThumbWidth / 2;

                    DrawNotch(rc.left + iNewPosition);

		    /*
		     * Get the text ready for printing and centre it above the
		     * marker.
		     *
		     */

		    switch ( wScale ) {

			case SCALE_FRAMES:
			case SCALE_MSEC:
			    wsprintf(szLabel, aszMSecFormat, dwMarkValue);
			    LoadString(ghInst, wScale, szInfo, sizeof(szInfo));
			    break;
			    
			case SCALE_HOURS:

			    wHour = (WORD)(dwMarkValue / 3600000);
			    wMin = (WORD)((dwMarkValue % 3600000) / 60000);
                            wsprintf(szLabel, aszHourFormat, wHour, chTime, wMin);

			    LoadString(ghInst, wScale, szTemp, sizeof(szTemp));
                            wsprintf(szInfo, szTemp, chTime);
			    break;

			case SCALE_MINUTES :

			    wMin = (WORD)(dwMarkValue / 60000);
			    wSec = (WORD)((dwMarkValue % 60000) / 1000);
                            wsprintf(szLabel, aszMinuteFormat, wMin, chTime, wSec);
			    LoadString(ghInst, wScale, szTemp, sizeof(szTemp));
                            wsprintf(szInfo, szTemp, chTime);
			    break;

			case SCALE_SECONDS :

			    wSec = (WORD)((dwMarkValue + 5) / 1000);
			    wMsec = (WORD)(((dwMarkValue + 5) % 1000) / 10);
                            wsprintf(szLabel, aszSecondFormat, wSec, chDecimal, wMsec);
			    LoadString(ghInst, wScale, szTemp, sizeof(szTemp));
                            wsprintf(szInfo, szTemp, chDecimal);
			    break;

		    }

		    wTemp = lstrlen((LPSTR)szLabel);
		    iNewPosition -= ptExtent.x * wTemp / 2;

		    if ((iNewPosition < iOldPosition) && fDidLastMark) {
			iNewPosition = iOldPosition;
		    }
		    
		    /* Display the mark if we can without overlapping either
			the previous mark or the final mark. */
		    if ((iNewPosition >= iOldPosition)
			  && (fDidLastMark 
			      || (iNewPosition 
				  < (rc.right - rc.left - (ptExtent.x * (iLargeMarkSize+3)))))) {
			TextOut(ps.hdc, iNewPosition+rc.left, 0,
			    szLabel, wTemp );
			iOldPosition = iNewPosition + ptExtent.x * (wTemp+1);
		    }
		    
		    /* If this is the first mark, adjust so it's going
			by the right interval. */
		    if (dwMarkValue == gdwMediaStart) {
			dwMarkValue += 
				aScale[wTableIndex].dwInterval 
				    - (dwMarkValue 
					% aScale[wTableIndex].dwInterval);
		    } else {
			dwMarkValue += aScale[wTableIndex].dwInterval;
		    }
		    
		    /* If we're almost done, do the final mark. */
		    if ((dwMarkValue >= (gdwMediaLength + gdwMediaStart))
			    && !(fDidLastMark)) {
			fDidLastMark = TRUE;
			dwMarkValue = gdwMediaLength + gdwMediaStart;
		    }	

		} while (dwMarkValue <= gdwMediaStart + gdwMediaLength);

            }
            SetDlgItemText(ghwndApp, ID_STATIC, (LPSTR)szInfo);
	    EndPaint(hwnd, &ps);
            return 0L;

        case WM_ERASEBKGND:
            return 0L;
    }

    /* Let DefWindowProc() process all other window messages */

    return DefWindowProc(hwnd, wMsg, wParam, lParam);

}
