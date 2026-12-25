/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/*
	SScroll.h
		
	Stuff for people using the scroll thingie.
		
	Written by Keith Hughes.
*/

/*
	Extra style bits.
*/

// Give the thumb a notch.
#define SBS_NOTCH	0x0010L

/*
	The scrollbar messages
*/

//
// SBM_GETPOS
//
//	Returns WORD
//		Current position of scrollbar
//
//
// SBM_GETRANGE
//
//	Returns DWORD
//		LOWORD
//			The current minimum allowed position.
//		HIWORD
//			The current maximum allowed position.
//
// SBM_SETPOS
//
//	wParam
//		New position for the scrollbar
//	lParam
//		TRUE - Redraw the scrollbar
//		FALSE - Don't redraw the scrollbar
//
//	Returns WORD
//		Old position of scrollbar
//
//
// SBM_SETRANGE
//
//	wParam
//		TRUE - Redraw the scrollbar
//		FALSE - Don't redraw the scrollbar
//	lParam
//		LOWORD
//			The new minimum allowed position.
//		HIWORD
//			The new maximum allowed position.
//
//	Returns void
//

#define SBM_ENABLE_ARROWS	(WM_USER)
#define SBM_GETPOS		(WM_USER+1)
#define SBM_GETRANGE		(WM_USER+2)
#define SBM_SETPOS		(WM_USER+3)
#define SBM_SETRANGE		(WM_USER+4)



BOOL FAR PASCAL ScrollInit(HANDLE, HANDLE);
