/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/*
	SScrollI.h
		
	Internal crap for scrollbars.
		
	Todd will probably hate this, but so what.
		
	Written by Keith Hughes
*/

#include "sscroll.h"

/*
	ScrollBar
	
	All the useful information for a scrollbar.
*/

typedef struct {
	int LogMin;		// Logical minimum
	int LogMax;		// Logical maximum
	int LogPos;		// Logical position

	// These are here for when I start supporting vertical scroll
	WORD ArrowWidth;		// Width of our arrows
	WORD ThumbWidth;		// Width of the thumb

	WORD SizePhys;		// Size of where thumb lives
	int ThumbPos;		// Thumb position in scrollbar rect in pixels.

	int pxTop;		// Client rect of the window, mixed up.
	int pxBottom;
	int pxLeft;
	int pxRight;

	// Dragging stuff
	int pxMin;		// When dragging, the mimimum and maximum
	int pxMax;		//	positions we can drag to.
	int pxOld;		// Old physical position

	RECT Thumb;		// Where the thumb lives

	RECT Track;		// Rectangle we current allow operations in.
	BOOL Hit;		// Mouse hit in traccking region

	WORD Flags;		// Flags for our window
	UINT Timer;		// Our timer.
	int Cmd;		// The command we're repeating.
} ScrollBar;

typedef ScrollBar far *LPScrollBar;

// Scrollbar flags

// Scroll bar is vertical.
#define SBF_VERT	0x0001

// The scroll bar is clean
#define SBF_CLEAN	0x0002

// Up disabled.
#define SBF_LTUPFLAG	0x0004

// Down disabled.
#define SBF_RGDNFLAG	0x0008

// No thumb because not wide enough.
#define SBF_NOTHUMB	0x0010

// We have a notch in the thumb
#define SBF_NOTCH	0x0020

/*
	useful constants.
*/

// How often we bump the scrollbar while autoscrolling (msec).
#define AUTOTIME        100

/*
	Useful defines.
*/

#define FScrollClean(sb)	((sb)->Flags & SBF_CLEAN)
#define SetScrollDirty(sb)	{(sb)->Flags &= ~SBF_CLEAN;}
#define SetScrollClean(sb)	{(sb)->Flags |= SBF_CLEAN;}


#define ScrollBarNew(w)		SetWindowWord((w), 0, (WORD)GlobalAlloc( \
						GMEM_MOVEABLE, \
						sizeof(ScrollBar)))
#define ScrollBarDestroy(w)	GlobalFree((HGLOBAL)GetWindowWord((w), 0))
#define ScrollBarLock(w)	((LPScrollBar)GlobalLock((HGLOBAL)GetWindowWord( \
								(w), 0)))
#define ScrollBarUnlock(w)	GlobalUnlock((HGLOBAL)GetWindowWord((w), 0))

#define MulDiv(a,b,c)	((WORD)(((DWORD)(a)*(DWORD)(b))/(DWORD)(c)))

/*
	And, of course, our function prototypes.
*/

void NEAR PASCAL DoScroll(HWND ScrollBar, int Command, int Position);
void NEAR PASCAL SBTrackInit(HWND ScrollBar, LONG lParam);
void NEAR PASCAL SBTrackEnd(HWND ScrollBar, LONG lParam);
void NEAR PASCAL AutoScroll(HWND ScrollBar, LONG CursorPos);
void NEAR PASCAL TrackThumb(HWND ScrollBar, LPScrollBar ScrollData,
							LONG lParam);
void NEAR PASCAL DrawFrame(HDC, LPRECT, HBRUSH, BOOL, BOOL);
void NEAR PASCAL DrawThumb2(HWND ScrollBar, HDC ScrollBarDC,
                LPScrollBar ScrollbarData, HBRUSH Interior);
HBRUSH NEAR PASCAL SelectColorObjects(HWND ScrollBar, HDC ScrollbarDC,
				LPScrollBar ScrollData, BOOL GetNewColors);
void NEAR PASCAL SetSBCaretPos(HWND ScrollBar, LPScrollBar ScrollbarData);

void NEAR PASCAL DrawInvertScrollArea(HWND ScrollBar, LPScrollBar ScrollData);
