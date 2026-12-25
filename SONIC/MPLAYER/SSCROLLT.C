/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/*
	SScrollT.C

	Scroll Bar Tracking Routines
*/

#define OEMRESOURCE
#include <windows.h>
#include "sbutton.h"
#include "sscrolli.h"

/*
	DrawInvertScrollArea()

	Something is going on in the scroll area. Make sure we do the right
	thing.
*/

void
NEAR PASCAL
DrawInvertScrollArea(

HWND wnd,
LPScrollBar sb)

{
	int id;
        HBITMAP bm,tbm;
	BITMAP bmi;
	HDC wdc, dc;
	int x;
	int cmd = sb->Cmd;
	
	if ((cmd == SB_LINEUP || cmd == SB_LINEDOWN)) {
		if (cmd == SB_LINEUP) {
			// The left arrow is being used.
	
			// If we are now inside, draw depressed.
			id = (sb->Hit) ? OBM_LFARROWD :	OBM_LFARROW;

			// Where left arrow starts.
			x = 0;
			
		}
		else {
			// If we are inside, draw depressed.
			id = (sb->Hit) ? OBM_RGARROWD :	OBM_RGARROW;

			x = sb->pxBottom-sb->ArrowWidth;
		}

		// Get our DCs
		wdc = GetDC(wnd);
                dc = CreateCompatibleDC(wdc);

                if (dc) {
                    // Get the bitmap and associated info
                    bm = LoadBitmap(NULL, MAKEINTRESOURCE(id));

                    if (bm) {
                        GetObject(bm, sizeof(bmi), (LPSTR)&bmi);

                        // Draw the bitmap
                        tbm = SelectObject(dc, bm);
                        StretchBlt(wdc, x, 0, sb->ArrowWidth, sb->pxRight-sb->pxLeft,
                                                dc,
                                                0, 0, bmi.bmWidth, bmi.bmHeight,
                                                SRCCOPY);
                        SelectObject(dc,tbm);
                        DeleteObject(bm);
                    }
                    DeleteDC(dc);
                }

		// Frame the bugger again
                DrawFrame(wdc, &sb->Track, hbrWindowFrame, FALSE, FALSE);

		// Clean up our mess
		ReleaseDC(wnd, wdc);
	}
	else {
		// Don't invert if the thumb is all the way at the top or
		// bottom or you will end up inverting the line between the
		// arrow and the thumb.
		if (sb->Track.left < sb->Track.right &&
					sb->Track.top < sb->Track.bottom) {
			wdc = GetDC(wnd);
			InvertRect(wdc, &sb->Track);
			ReleaseDC(wnd, wdc);
		}
	}
}

/*
	DoScroll()
*/

void
NEAR PASCAL
DoScroll(

HWND wnd,	// The scroll bar
int  cmd,	// What are we telling Mom?
int  pos)	// Position we're reporting.

{
	SendMessage(GetParent(wnd), WM_HSCROLL, cmd, MAKELONG(pos, wnd));
}

/*
	SBTrackInit()
*/

void
NEAR PASCAL
SBTrackInit(

HWND wnd,	// Scroll bar
LONG lParam)	// lParam from initial mouse message.

{
	LPScrollBar sb;
	WORD flags;
	int	       px;
	int cmdSB;
	RECT rc;
	int posStart = 0;

	// Get our data
	sb = ScrollBarLock(wnd);
	flags = sb->Flags;
	
	// Get the scroll position.
	flags = sb->Flags;
	px = LOWORD(lParam);

	// Save parts of our rectangle.
	rc.top = sb->pxLeft;
	rc.bottom = sb->pxRight;

	/*
		Find out where click took place.
	*/
	// See if on up arrow.
	if (px < (int) sb->ArrowWidth) {
		// The click occurred on Left/Up arrow; Check if it is
		// disabled
		if (flags & SBF_LTUPFLAG) {
			// show the caret before returning;
			ShowCaret(wnd);
			return;
		}

		// Mark us as a line up
		cmdSB = SB_LINEUP;

		// Get ends of button.
		rc.left = 0;
		rc.right = sb->ArrowWidth;
	}
	else if (px >= sb->pxBottom - sb->ArrowWidth) {
		// The click occurred on Right/Down arrow; Check if it is
		// disabled
		if (flags & SBF_RGDNFLAG) {
			// show the caret before returning;
			ShowCaret(wnd);
			return;
		}

		// Mark as line down
		cmdSB = SB_LINEDOWN;

		// Get ends of button.
		rc.right = sb->pxBottom;
		rc.left = rc.right - sb->ArrowWidth;
	}
	else if (px < sb->ThumbPos) {
		// On left side of thumb. Got a pageup.
		cmdSB = SB_PAGEUP;
	
		// Make sure we have rectangle from the arrow to the left
		// edge of the thumb.
		rc.left = sb->ArrowWidth;
		rc.right = sb->ThumbPos+1;
		rc.top += 1;
		rc.bottom -= 1;
	}
	else if (px > sb->ThumbPos+sb->ThumbWidth) {
		// We get to page down.

		cmdSB = SB_PAGEDOWN;
		rc.top=sb->pxLeft;
		rc.bottom = sb->pxRight;
		rc.left = sb->ThumbPos+sb->ThumbWidth+1;
		rc.right = sb->pxBottom-sb->ArrowWidth;
		rc.top += 1;
		rc.bottom -= 1;
	}
	// If no thumb, just leave now.
	else if (flags & SBF_NOTHUMB)
		return;
	else {
		// Hit the thumb. Got to start tracking the bugger.

		// Say we're tracking
		cmdSB = SB_THUMBTRACK;

		// Set up our limits. Minimum is button width + amount into
		// the thumb. Max is button width + amount from cursor to end
		// of thumb.
		sb->pxMin = sb->ArrowWidth + px - sb->ThumbPos;
		sb->pxMax = sb->pxBottom - sb->ArrowWidth - sb->ThumbWidth +
                                                        px - sb->ThumbPos + 1;

		// Save the rectangle of the thumb
		rc.left = sb->ThumbPos;
		rc.right = rc.left + sb->ThumbWidth;

		// Remember where the cursor is at this moment.
		sb->pxOld = px;
	}
  
	// Take that mouse.
	SetCapture(wnd);

	// Copy the tracking rectangle and our current command.
	CopyRect(&sb->Track, &rc);
	sb->Cmd = cmdSB;
	sb->Hit = TRUE;
	
	// Set up for auto-scroll (if needed).
	if (cmdSB == SB_THUMBTRACK) {
		// Redraw the thumb
                //InvertThumb(wnd, sb);
	}
	else {
		// If one of the buttons are hit, we aren't likely to
		// get it painted before the scrollbar is marked clean
		// so let's hit it now.
		if ((cmdSB == SB_LINEUP) || (cmdSB == SB_LINEDOWN))
			DrawInvertScrollArea(wnd, sb);
		else
			// We'll mark the scroll bar as dirty in
			// case it gets redrawn by someone else.
			SetScrollDirty(sb);

		// Alright tell 'em what we're doing.
		DoScroll(wnd, cmdSB, 0);

		// Set our timer up
		sb->Timer = SetTimer(wnd, 1, AUTOTIME, NULL);

		// Get our first mark if the scrollbar is still dirty.
		if (!FScrollClean(sb)) {
			DrawInvertScrollArea(wnd, sb);

			// We want it clean again.
			SetScrollClean(sb);
		}
	}

	ScrollBarUnlock(wnd);
}


/*
	EndScroll()

	We're through with the mouse.
*/

void
near PASCAL
SBTrackEnd(

HWND wnd,	// Scrollbar
long lParam)	// lParam from mouse up message.

{
	LPScrollBar sb;
        BOOL fHit;
        int pos;

	// Get our data.
	sb = ScrollBarLock(wnd);
	
	// Let the mouse go.
	ReleaseCapture();

	// Turn off hit flag
	fHit = sb->Hit;
	sb->Hit = FALSE;

	// Decide how we're ending this thing.
	if (sb->Cmd == SB_THUMBTRACK) {
                // Calculate the new logical position. The left side
                // of the thumb tells us where to go.
                pos = MulDiv(sb->Track.left-sb->ArrowWidth,
                                        sb->LogMax-sb->LogMin,
                                        sb->SizePhys) +
                                        sb->LogMin;

		// And tell them what we end with.
                DoScroll(wnd, SB_THUMBPOSITION, pos);

                // Turn off that we're tracking before we notify the user
		// otherwise our redrawing can get screwed up.
                sb->Cmd = -1;

                SendMessage(wnd, SBM_SETPOS, sb->LogPos, 1L);

                // We want the caret moved, too.
		SetSBCaretPos(wnd, sb);
	}
	else {
		// We must have an auto-repeat

		// If we have a timer, kill it.
		if (sb->Timer)
			KillTimer(wnd, 1);

//		if (PtInRect(&sb->Track, MAKEPOINT(lParam)) && fHit)
		if (fHit)
			DrawInvertScrollArea(wnd, sb);

		// Nothing going on anymore
		sb->Cmd = -1;
	}

	// Always send SB_ENDSCROLL message.
	DoScroll(wnd, SB_ENDSCROLL, 0);

	// Give the caret back.
	ShowCaret(wnd);

	// Let our data go
	ScrollBarUnlock(wnd);
}

/*
	AutoScroll()
		
	We're autoscrolling.
*/

void
NEAR PASCAL
AutoScroll(

HWND wnd,	// Scrollbar
LONG where)	// Cursor position when timer happened.

{
	BOOL OHit;
	LPScrollBar sb;
	POINT pt = MAKEPOINT(where);
	
	sb = ScrollBarLock(wnd);
	
	// See if we are still there
	ScreenToClient(wnd, &pt);
	OHit = sb->Hit;
	sb->Hit = PtInRect(&sb->Track, pt);

	// Got to update the scrolling rectangle. The thumb may have moved,
	// so we must update the tracking rectangle.
	if (sb->Cmd == SB_PAGEUP)
                sb->Track.right = sb->ThumbPos;
	else if (sb->Cmd == SB_PAGEDOWN)
                sb->Track.left = sb->ThumbPos + sb->ThumbWidth;
	
	if (OHit != sb->Hit)
		DrawInvertScrollArea(wnd, sb);

	
	// Tell 'em to do whatever it was again.
	if (sb->Hit)
		DoScroll(wnd, sb->Cmd, 0);
	
	ScrollBarUnlock(wnd);
}

/*
	TrackThumb()

	The thumb is moving. Track where it is going.
*/

void
NEAR PASCAL
TrackThumb(

HWND wnd,		// Scrollbar
LPScrollBar sb,		// Scrollbar data
LONG lParam)		// Mouse message lParam

{
	int px;
	int pos;
        int dpx;
        HDC dc;

	// See if we're tracking the thumb
	if (sb->Cmd == SB_THUMBTRACK) {
		// We track the thing whether or not it is in the actual
		// scrollbar. Get its X coordinate and adjust for going
		// beyond the ends.
		px = LOWORD(lParam);
		if (px < sb->pxMin)
			px = sb->pxMin;
		else if (px > sb->pxMax)
			px = sb->pxMax;

		if ((dpx = px - sb->pxOld) != 0) {
			// Save the new old position
			sb->pxOld = px;
	
			// Move where we say the thumb is.
                        OffsetRect(&sb->Track, dpx, 0);

                        // Redraw the thumb after updating to its new position
                        sb->ThumbPos = sb->Track.left;

                        dc = GetDC(wnd);
                        DrawThumb2(wnd, dc, sb, SelectColorObjects(wnd, dc, sb,
                                                                TRUE));
                        SelectColorObjects(wnd, dc, sb, FALSE);
                        ReleaseDC(wnd, dc);

			// Calculate the new logical position. The left side
			// of the thumb tells us where to go.
			pos = MulDiv(sb->Track.left-sb->ArrowWidth,
                                                sb->LogMax-sb->LogMin,
                                                sb->SizePhys) +
						sb->LogMin;

			// Tentaative position changed -- notify the guy.
                        DoScroll(wnd, SB_THUMBTRACK, pos);
		}
	}
	else {
		BOOL OHit;
		
		// We're just in one of the tracking areas. We need to turn
		// off the highlight at appropriate times.
		OHit = sb->Hit;
		sb->Hit = PtInRect(&sb->Track, MAKEPOINT(lParam));
		
		if (sb->Hit != OHit)
			DrawInvertScrollArea(wnd, sb);
	}
}
