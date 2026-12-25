/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/*
	SScroll.C

	Scroll Bar Handling Routines
*/

#define OEMRESOURCE
#include <windows.h>
#include "sscrolli.h"
#include "sbutton.h"

#define SZCODE char _based(_segname("_CODE"))

LONG FAR PASCAL _export SBWndProc(HWND, WORD, WORD, LONG);

void FAR PASCAL CalcSBStuff();
WORD NEAR PASCAL GetWndSBDisableFlags(HWND, BOOL);

// Now it is possible to selectively Enable/Disable just one arrow of a Window
// scroll bar; Various bits in the 7th word in the rgwScroll array indicates
// which one of these arrows are disabled; The following masks indicate which 
// bit of the word indicates which arrow;

#define WSB_HORZ_LF  0x0001  // Left arrow of the horizontal scroll bar.
#define WSB_HORZ_RT  0x0002  // Right arrow of the horizontal scroll bar.
#define WSB_VERT_UP  0x0004  // Up arrow of the vert scroll bar.
#define WSB_VERT_DN  0x0008  // Down arrow of the vert scroll bar.

#define WSB_VERT   (WSB_VERT_UP | WSB_VERT_DN)
#define WSB_HORZ   (WSB_HORZ_LF | WSB_HORZ_RT)

static	SZCODE aszScrollClass[] = "SScrollBar";

/*
	ScrollInit()
		
	Initialize the scrollbar code.
*/

BOOL
FAR PASCAL
ScrollInit(

HANDLE prev,
HANDLE inst)

{
	// See if we must register a window class
	if (!prev) {
		WNDCLASS wc;
	
		// Fill in all our wonderful information
		wc.lpszClassName = aszScrollClass;
		wc.lpfnWndProc = SBWndProc;
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.hIcon = NULL;
		wc.lpszMenuName = NULL;
                wc.hbrBackground = NULL;
		wc.hInstance = inst;
		wc.style = CS_HREDRAW|CS_VREDRAW;
		wc.cbClsExtra = 0;
		wc.cbWndExtra = sizeof(WORD);
		
		// And try registering the bugger.
		if (!RegisterClass(&wc))
			return FALSE;
	}
	
	// Guess we made it
	return TRUE;
}

/*
	DrawFrame()
*/

void
NEAR PASCAL
DrawFrame(

HDC    hdc,
LPRECT lprc,
HBRUSH hbr,
int    cmd,
BOOL Notch)

{
	register int x;
	register int y;
	int	       cx;
	int	       cy;
	HANDLE       hbrSave;
	LONG	       rop;

	x = lprc->left;
	y = lprc->top;

	cx = lprc->right - x - 1;
	cy = lprc->bottom - y - 1;

	rop = cmd ? PATINVERT : PATCOPY;


#ifdef BUG_143

	/* Don't waste time unrealizing if windowframe, since its solid. */
//	if ((cmd & DF_HBRMASK) != DF_WINDOWFRAME)
//		UnRealizeObject(hbrSave);

	hbrSave = SelectObject(hdc, hbr);

#else
  
	// When a window is dragged, the Border appeared in two different 
	// colors based on the current brush alignment. To remove this bug, 
	// the brush origin is set to (0,0). UnRealiseObject() is costlier
	// than SetBrushOrg(). So, SetBrushOrg() is used. But the brush is to
	// be selected into the hdc before SetBrushOrg() is called.
	hbrSave = SelectObject(hdc, hbr);
	SetBrushOrg(hdc, 0, 0);

#endif


	// Draw the bugger.
	PatBlt(hdc, x, y, 1, cy, rop);		// Left
	PatBlt(hdc, x, y, cx, 1, rop);		// Top
	PatBlt(hdc, x, y + cy, cx, 1, rop);	// Bottom
	PatBlt(hdc, x + cx, y + 1, 1, cy, rop); // Right

	// Draw in the notch (if requested)
	if (Notch)
		PatBlt(hdc, x+cx/2, y+3, 1, cy-4, rop);

	// In case our selectobject failed, let's not select in an invalid
	// brush.
	if (hbrSave)
		SelectObject(hdc, hbrSave);
}

/*
	EnableSBCtlArrows()

	This function can be used to selectively Enable/Disable
	the arrows of a scroll bar Control;
*/
#ifdef WOMBAT
BOOL
NEAR  PASCAL
EnableSBCtlArrows(HWND  hWnd, WORD  wArrows)

{
  WORD	wOldFlags;

  wOldFlags = (hWnd)->wDisableFlags; // Get the original status

  if(wArrows == ESB_ENABLE_BOTH)	  // Enable both the arrows
      ((PSB)hWnd)->wDisableFlags &= ~SB_DISABLE_MASK;
  else
      ((PSB)hWnd)->wDisableFlags |= wArrows;

  // Check if the status has changed because of this call
  if(wOldFlags == ((PSB)hWnd)->wDisableFlags)
      return(FALSE);
  // Else, redraw the scroll bar control to reflect the change instatus;
  InvalidateRect(hWnd, NULL, TRUE);

  return(TRUE);
}

#endif

/*
	SelectColorObjects()
*/

HBRUSH 
NEAR PASCAL
SelectColorObjects(

register HWND wnd,
register HDC  hdc,
LPScrollBar sb,
BOOL fSelect)		// If True, get new colors. If FALSE, get old colors.

{
	static HBRUSH hbrSave;
	HBRUSH hbrRet;

	if (fSelect) {
		int flags = sb->Flags;
		if ((flags & SBF_LTUPFLAG) && (flags & SBF_RGDNFLAG))
			hbrRet = GetStockObject(WHITE_BRUSH);
		else
                        hbrRet = (HBRUSH)SendMessage(GetParent(wnd), WM_CTLCOLOR,
					(WORD)hdc, 
					MAKELONG(wnd, CTLCOLOR_SCROLLBAR));

		hbrSave = SelectObject(hdc, hbrRet);
	}
	else
		SelectObject(hdc, hbrSave);

	return(hbrRet);
}

/*
	DrawThumb2()
*/

void
NEAR PASCAL
DrawThumb2(

HWND   wnd,
HDC    hdc,
LPScrollBar sb,
HBRUSH hbr)             // Brush for interior of scrollbar
{
	int cx, cy;
	HBRUSH  hbrSave;
	int cmdSB;
	RECT rc;

	// Clean out the middle of the scrollbar
	rc.left = sb->pxTop + sb->ArrowWidth;
        rc.right = sb->ThumbPos;
	rc.top = sb->pxLeft + 1;
	rc.bottom = sb->pxRight - 1;

        if (hbr)
            FillRect(hdc, &rc, hbr);

        rc.left  = sb->ThumbPos + sb->ThumbWidth;
	rc.right = sb->pxBottom - sb->ArrowWidth;

        if (hbr)
            FillRect(hdc, &rc, hbr);

	/*
		Draw the actual thumb.
	*/
        rc.left = sb->ThumbPos;
        rc.right = rc.left + sb->ThumbWidth;
	rc.top = 0;

	// Draw a frame
        DrawFrame(hdc, &rc, hbrWindowFrame, FALSE, FALSE);

	// Pull in the rectangle for the button proper
	InflateRect(&rc, -1, -1);
	
	// Draw the highlight in the left and top edges
	PatBlt(hdc, rc.left, rc.top, 1,	(cy = rc.bottom - rc.top), WHITENESS);
	PatBlt(hdc, rc.left, rc.top, (cx = rc.right - rc.left), 1, WHITENESS);

	// Draw the shadow on the bottom and right edges.
        hbrSave = SelectObject(hdc, hbrButtonShadow);
	PatBlt(hdc, rc.left, rc.bottom, cx, 1, PATCOPY);
	PatBlt(hdc, rc.right-1, rc.top, 1, cy, PATCOPY);

	// Draw the shade in the inner bottom and right edges
	InflateRect(&rc, -1, -1);
	PatBlt(hdc, rc.left, rc.bottom,	rc.right-rc.left, 1, PATCOPY);
	PatBlt(hdc, rc.right-1, rc.top, 1, rc.bottom-rc.top, PATCOPY);

	// Draw the button face color pad. If no clrBtnFace, use white to
	// clear it.
	// if fInvert we don't subtract 1 otherwise we do because up above
	// we do an inflate rect if not inverting for the shadow along the
	// bottom

        SelectObject(hdc, hbrButtonFace);
        PatBlt(hdc, rc.left, rc.top, rc.right-rc.left-1, rc.bottom-rc.top,PATCOPY);

	InflateRect(&rc, -1, -1);

	// Draw the notch (if needed).
	if (sb->Flags & SBF_NOTCH) {
		rc.left = sb->ThumbPos+sb->ThumbWidth/2-1;
                SelectObject(hdc, hbrButtonShadow);
		PatBlt(hdc, rc.left, 2, 1, cy-2, PATCOPY);
		PatBlt(hdc, rc.left+1, 2, 1, cy-2, WHITENESS);
	}
	
	if (hbrSave)
		SelectObject(hdc, hbrSave);

	// If we're tracking a page scroll, then we've obliterated the hilite.
	// We need to correct the hiliting rectangle, and rehilite it.
	cmdSB = sb->Cmd;
	if (sb->Hit && (cmdSB == SB_PAGEUP) || (cmdSB == SB_PAGEDOWN)) {
		rc = sb->Track;

		if (cmdSB == SB_PAGEUP)
			rc.right = sb->ThumbPos + 1;
		else
			rc.left = sb->ThumbPos + sb->ThumbWidth+1;

		sb->Track = rc;
		if (rc.left < rc.right)
			InvertRect(hdc, &sb->Track);
	}

	SetScrollClean(sb);
}

/*
	DrawSB2()

	Draw the bloody scrollbar
*/

void NEAR PASCAL DrawSB2(HWND, HDC, LPScrollBar);

void
NEAR PASCAL
DrawSB2(

HWND wnd,
HDC  hdc,
LPScrollBar sb)

{
	HBRUSH hbr;
	HBRUSH hbrSave;
	int cpyArrow;
	int flags;
	RECT rcSB;
	int UpArrowID, DnArrowID;
        HBITMAP hbm, hbmT;
        BITMAP bm;
	HDC dcBits;
	RECT rc;
	
	// Make sure we're big enough for the two arrows.
	if (sb->pxBottom - sb->pxTop > 2*sb->ArrowWidth) {
		// If we're in a command mode, we may have to draw the buttons
		// down. This is in case we're redrawing from someone
		// sending messages to the scrollbar during a track.
		// This should all be absorbed into one routine for
		// drawing the LINE UP/DOWN buttons, but it is too close
		// to 1.0.
		if ((sb->Cmd == SB_LINEUP) || (sb->Cmd == SB_LINEDOWN)) {
			// Draw them buttons as they should.
			DrawInvertScrollArea(wnd, sb);
		}
		else {
			// Get our rectangle
			rc.top = sb->pxLeft;
			rc.bottom = sb->pxRight;
			rc.left = sb->pxTop;
			rc.right = sb->pxBottom;

			// We need a DC.
                        dcBits = CreateCompatibleDC(hdc);

                        if (dcBits) {
                            hbr = SelectColorObjects(wnd, hdc, sb, TRUE);
                            hbrSave = SelectObject(hdc, hbrButtonFace);

                            /*
                            First we must paint the arrows on the ends.
                            */
                            flags = sb->Flags;

                            UpArrowID = (flags & SBF_LTUPFLAG) ? OBM_LFARROWD : OBM_LFARROW;
                            DnArrowID = (flags & SBF_RGDNFLAG) ? OBM_RGARROWD : OBM_RGARROW;

                            // Load the bitmaps.
                            cpyArrow = rcSB.bottom - rcSB.top;

                            hbm = LoadBitmap(NULL,MAKEINTRESOURCE(UpArrowID));

                            if (hbm) {
                                // Actually draw the arrows in.
                                GetObject(hbm, sizeof(bm),(LPSTR)&bm);
                                hbmT = SelectObject(dcBits, hbm);
                                StretchBlt(hdc,
                                   0, 0,
                                   sb->ArrowWidth, rc.bottom,
                                   dcBits,
                                   0, 0,
                                   bm.bmWidth,
                                   bm.bmHeight,
                                   SRCCOPY);

                                SelectObject(dcBits, hbmT);
                                DeleteObject(hbm);
                            }

                            hbm = LoadBitmap(NULL,MAKEINTRESOURCE(DnArrowID));

                            if (hbm) {
                                // Actually draw the arrows in.
                                GetObject(hbm, sizeof(bm),(LPSTR)&bm);
                                hbmT = SelectObject(dcBits, hbm);

                                StretchBlt(hdc,
                                   rc.right - bm.bmWidth, 0,
                                   sb->ArrowWidth, rc.bottom,
                                   dcBits,
                                   0, 0,
                                   bm.bmWidth,
                                   bm.bmHeight,
                                   SRCCOPY);

                                SelectObject(dcBits, hbmT);
                                DeleteObject(hbm);
                            }

                            SelectObject(hdc, hbrSave);

                            DrawThumb2(wnd, hdc, sb, hbr);
                            SelectColorObjects(wnd, hdc, sb, FALSE);

                            DeleteDC(dcBits);
                        }
                }

		// Draw the frame around the entire scrollbar
                DrawFrame(hdc, &rc, hbrWindowFrame, FALSE, FALSE);
        }
}


/*
	SetSBCaretPos()
*/

void
NEAR PASCAL
SetSBCaretPos(

HWND wnd,
LPScrollBar sb)

{
	// We only get the caret if we have the focus.
	if (wnd == GetFocus())
		SetCaretPos(sb->ThumbPos+3, 3);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SBWndProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG 
FAR PASCAL _export
SBWndProc(

HWND wnd,
WORD	     message,
WORD	     wParam,
LONG	     lParam)

{
	LPScrollBar sb;
	LONG		l;
	WORD w;
	HDC		hdc;
	RECT		rc;
	BOOL		fWasClean;
        HBRUSH          hbr;
	PAINTSTRUCT	ps;
	int		OThumbPos;
        register WORD   style;
        HBITMAP         hbm;
        BITMAP          bm;

	switch (message) {
	case WM_CREATE:
		// Get us our window structure.
		ScrollBarNew(wnd);
		sb = ScrollBarLock(wnd);

		sb->Cmd = -1;
		sb->Timer = 0;
		
		rc.right = (rc.left = ((LPCREATESTRUCT)lParam)->x) +
						((LPCREATESTRUCT)lParam)->cx;
		rc.bottom = (rc.top = ((LPCREATESTRUCT)lParam)->y) +
						((LPCREATESTRUCT)lParam)->cy;

		l = (LONG)(((LPCREATESTRUCT)lParam)->lpCreateParams);
		sb->LogPos = sb->LogMin = LOWORD(l);
		sb->LogMax = HIWORD(l);

		// Mark if we're a vertical scrollbar
		style = LOBYTE(GetWindowLong(wnd, GWL_STYLE));
		if (style & SBS_VERT) {
			sb->Flags = SBF_VERT;
		}
		else {
			sb->Flags = 0;
			sb->ArrowWidth = GetSystemMetrics(SM_CXHSCROLL);
			sb->ThumbWidth = GetSystemMetrics(SM_CXHTHUMB);
		}

		// Mark us with a notch if we got one.
		if (style & SBS_NOTCH)
			sb->Flags |= SBF_NOTCH;

                if (style & (SBS_TOPALIGN | SBS_BOTTOMALIGN)) {

                        hbm = LoadBitmap(NULL,MAKEINTRESOURCE(OBM_LFARROW));
                        GetObject(hbm, sizeof(bm), (LPVOID)&bm);
                        DeleteObject(hbm);

                        if (style & SBS_VERT) {
                                if (style & SBS_LEFTALIGN)
                                        rc.right = rc.left + bm.bmWidth;
				else
                                        rc.left = rc.right - bm.bmWidth;
			}
			else {
				if (style & SBS_TOPALIGN)
                                        rc.bottom = rc.top + bm.bmHeight;
				else
                                        rc.top = rc.bottom - bm.bmHeight;
			}

			MoveWindow(wnd, rc.left, rc.top, rc.right - rc.left,
						rc.bottom - rc.top, FALSE);
		}
		ScrollBarUnlock(wnd);

		break;
		
	case WM_DESTROY:
		// Free up our data
		ScrollBarDestroy(wnd);

		break;

	case WM_SIZE:
		sb = ScrollBarLock(wnd);
		GetClientRect(wnd, &rc);

		// Set up our rectangles correctly.
		if (sb->Flags & SBF_VERT) {
			sb->pxTop    = rc.top;
			sb->pxBottom = rc.bottom;
			sb->pxLeft   = rc.left;
			sb->pxRight  = rc.right;
		}
		else {
			// For horiz scroll bars, "left" & "right" are
			// "top" and "bottom", and vice versa.
			sb->pxTop    = rc.left;
			sb->pxBottom = rc.right;
			sb->pxLeft   = rc.top;
			sb->pxRight  = rc.bottom;
		}

		// Elevator isn't there if there's no room.
		if (sb->pxBottom-sb->pxTop-2*sb->ArrowWidth <= 
						    (int) sb->ThumbWidth) {
			// Lost our thumb.
			sb->Flags |= SBF_NOTHUMB;

			sb->SizePhys = 1;
		}
		else {
			// Ah. We have a thumb.
			sb->Flags &= ~SBF_NOTHUMB;
			
			// Figure out how much room we have to move the
			// thumb in.
			sb->SizePhys = sb->pxBottom-sb->pxTop + 1 - 
					2*sb->ArrowWidth - sb->ThumbWidth;
		}

		ScrollBarUnlock(wnd);

		break;

	case WM_SETFOCUS:
		// We gots the focus. We need a caret.
		sb = ScrollBarLock(wnd);

		CreateCaret(wnd, (HBITMAP)1, sb->ThumbWidth-6, 
						sb->pxRight-sb->pxLeft-6);
		SetSBCaretPos(wnd, sb);
		ShowCaret(wnd);

		ScrollBarUnlock(wnd);

		break;

	case WM_KILLFOCUS:
		DestroyCaret();

		break;

	case WM_ERASEBKGND:

		// Do nothing, but don't let DefWndProc() do it either.
		// It will be erased when its painted.
		return((LONG)TRUE);

	case WM_PAINT:
		sb = ScrollBarLock(wnd);

		if ((hdc = (HDC)wParam) == NULL)
			hdc = BeginPaint(wnd, &ps);

		fWasClean = FScrollClean(sb);
		DrawSB2(wnd, hdc, sb);

		// We can't assume that the entire scrollbar was
		// repainted because parts may have been clipped out,
		// so we need to preserve the fact that the scroll
		// bar was dirty.
		if (!fWasClean)
			SetScrollDirty(sb);

		if (wParam == NULL)
			EndPaint(wnd, &ps);

		ScrollBarUnlock(wnd);

		break;

	case WM_GETDLGCODE:
		return(DLGC_WANTARROWS);

	case WM_TIMER:
		// The only way we get a timer message is if we're
		// autoscrolling.
		AutoScroll(wnd, GetMessagePos());

		break;

	case WM_LBUTTONDOWN:

		// Get the focus if we're a TABSTOP. (Otherwise, we couldn't
		// get the focus).
		if (GetWindowLong(wnd, GWL_STYLE) & WS_TABSTOP)
			SetFocus(wnd);
		HideCaret(wnd);

		SBTrackInit(wnd, lParam);

		break;

	case WM_LBUTTONUP:

		// We're through doing whatever we were doing with the
		// button down.

		SBTrackEnd(wnd, lParam);

		break;

	case WM_MOUSEMOVE:
		// We only care that the mouse is moving if we're tracking
		// the bloody thing.
		sb = ScrollBarLock(wnd);
		
		if (sb->Cmd != -1)
			TrackThumb(wnd, sb, lParam);

		ScrollBarUnlock(wnd);
		
	case WM_KEYUP:
                // If key was any of the keyboard accelerators, send end
		// scroll message when user up clicks on keyboard
		switch (wParam) {
		case VK_HOME:
		case VK_END:
		case VK_PRIOR:
		case VK_NEXT:
		case VK_LEFT:
		case VK_UP:
		case VK_RIGHT:
		case VK_DOWN:

			DoScroll(wnd, SB_ENDSCROLL, 0);

			break;

		default:
			break;
		}

		break;

	case WM_KEYDOWN:
		switch (wParam) {
		case VK_HOME:
			wParam = SB_TOP;

			goto KeyScroll;

		case VK_END:
			wParam = SB_BOTTOM;

			goto KeyScroll;

		case VK_PRIOR:
			wParam = SB_PAGEUP;

			goto KeyScroll;

		case VK_NEXT:
			wParam = SB_PAGEDOWN;

			goto KeyScroll;

		case VK_LEFT:
		case VK_UP:
			wParam = SB_LINEUP;

			goto KeyScroll;

		case VK_RIGHT:
		case VK_DOWN:
			wParam = SB_LINEDOWN;
KeyScroll:
			DoScroll(wnd, wParam, 0);

			break;

		default:
			break;
		}

		break;

	case WM_ENABLE:
		return(SendMessage(wnd, SBM_ENABLE_ARROWS,
				(wParam ? ESB_ENABLE_BOTH : ESB_DISABLE_BOTH),
				0L));

	case SBM_ENABLE_ARROWS:
		// This is used to enable/disable the arrows in a SB ctrl
//		return ((LONG)EnableSBCtlArrows(wnd, wParam));
		return 0L;
		
	case SBM_GETPOS:
		sb = ScrollBarLock(wnd);
		w = sb->LogPos;
		ScrollBarUnlock(wnd);
		
		return ((LONG)w);

	case SBM_GETRANGE:
		sb = ScrollBarLock(wnd);
		l = MAKELONG(sb->LogMin, sb->LogMax);
		ScrollBarUnlock(wnd);

		return l;

	case SBM_SETPOS:
		// Get our scrollbar data
		sb = ScrollBarLock(wnd);

		// Set our new logical position.
		sb->LogPos = wParam;
		
		// Since we're falling through, wParam has to tell us whether
		// or not we redraw.
		wParam = (WORD)lParam;

		// We're we OK before. We're going to dirty the thing anyway
		// and we might be able to save some redraw time.
		fWasClean = FScrollClean(sb);

		// Now redraw the bugger.
		goto RedrawSB;

	case SBM_SETRANGE:
		sb = ScrollBarLock(wnd);

		sb->LogMin = LOWORD(lParam);
		sb->LogMax = HIWORD(lParam);
		fWasClean = FALSE;
RedrawSB:
		SetScrollDirty(sb);
		sb->LogPos = max(min(sb->LogPos, sb->LogMax), sb->LogMin);

		// We must set the new position of the caret irrespective of
		// whether the window is visible or not;
		// Still, this will work only if the app has done a
		// SetScrollPos with fRedraw = TRUE; 

                if (sb->Cmd != SB_THUMBTRACK) {
                    // Need to calculate a new thumb position
                    OThumbPos = sb->ThumbPos;
                    sb->ThumbPos = MulDiv(sb->SizePhys, sb->LogPos-sb->LogMin,
                                                    sb->LogMax-sb->LogMin) +
                                                    sb->ArrowWidth;

                    if (wParam && (OThumbPos != sb->ThumbPos)) {
                            HideCaret(wnd);

                            SetSBCaretPos(wnd, sb);

                            if (IsWindowVisible(wnd)) {
                                    hdc = GetDC(wnd);
                                    hbr = SelectColorObjects(wnd, hdc, sb, TRUE);

                                    DrawThumb2(wnd, hdc, sb, hbr);

                                    SelectColorObjects(wnd, hdc, sb, FALSE);

                                    ReleaseDC(wnd, hdc);
                            }

                            ShowCaret(wnd);
                    }
                }
		ScrollBarUnlock(wnd);

		break;

	default:
		return(DefWindowProc(wnd, message, wParam, lParam));
	}

	return(0L);
}
