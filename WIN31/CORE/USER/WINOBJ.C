/*
 *  winobj.c
 *
 *  Stuff for object-oriented direct manipulation, designed first for the
 *  shell.
 */

#include "user.h"
#ifdef PMODE
#undef PASCAL
#define PASCAL _loadds pascal
#endif
#include "userproc.h"
#ifdef PMODE
#undef PASCAL
#define PASCAL pascal
#endif

/*
 *  QueryDropObject() -
 *
 *  Determines where in the window heirarchy the "drop" takes place, and
 *  sends a message to the deepest child window first.	If that window does
 *  not respond, we go up the heirarchy (recursively, for the moment) until
 *  we either get a window that does respond or the parent doesn't respond.
 *
 *  in:
 *
 *  out:
 *	lpds->ptDrop	set to the point of the query (window coordinates)
 *	lpds->hwndSink	the window that answered the query
 *
 *  returns:
 *	value from WM_QUERYDROPOBJECT (0, 1, or hCursor)
 */

HANDLE NEAR PASCAL QueryDropObject(HWND hwnd, LPDROPSTRUCT lpds)
{
    HWND   hwndT;
    HANDLE hCurT=0;
    POINT  pt;
    BOOL   fNC;

    /*	pt is in screen coordinates
     */
    pt = lpds->ptDrop;

    /* reject points outside this window or if the window is disabled
     */
    if (!PtInRect(&hwnd->rcWindow,pt) || TestWF(hwnd, WFDISABLE))
	return NULL;

    /* are we dropping in the nonclient area of the window or on an iconic
     * window?
     */
    if (TestWF(hwnd,WFMINIMIZED) || !PtInRect(&hwnd->rcClient,pt))
      {
	fNC = TRUE;
	ScreenToClient(hwnd,&lpds->ptDrop);
	goto SendQueryDrop;
      }

    /* dropping in client area
     */
    fNC = FALSE;

    for (hwndT = hwnd->hwndChild; hwndT && !hCurT; hwndT = hwndT->hwndNext)
      {

        if (!TestWF(hwndT, WFVISIBLE))
            /* Ignore invisible windows */
            continue;

        /* if point not in window... skip this window
	 */
	if (!PtInRect(&hwndT->rcWindow,pt))
	    continue;

        if (TestWF(hwndT, WFDISABLED))
            /* If point is in a disabled, visible window, get the heck out. No
	     * need to check further since no drops allowed here. 
	     */
	    break;
	
	/* recursively search child windows for the drop place
	 */
	hCurT = QueryDropObject(hwndT,lpds);

	/* don't look at windows below this one in the zorder
	 */
	break;
      }

    if (!hCurT)
      {
	/* there are no children who are in the right place or who want
	 * drops... convert the point into client coordinates of the
	 * current window.  Because of the recursion, this is already
	 * done if a child window grabbed the drop.
	 */
	ScreenToClient(hwnd,&lpds->ptDrop);

SendQueryDrop:
	lpds->hwndSink = hwnd;
	hCurT = (HANDLE)(DWORD)SendMessage(hwnd, WM_QUERYDROPOBJECT, (WPARAM)fNC, (LPARAM)lpds);

	/* restore drop point to screen coordinates if this window won't take
	 * drops
	 */
	if (!hCurT)
	    lpds->ptDrop = pt;
      }

    return hCurT;
}

/*
 *  DragObject() -
 *
 *  Contains the main dragging loop.
 */

LRESULT API IDragObject(HWND hwndParent, HWND hwndFrom, WORD wFmt, LPARAM dwData, HANDLE hCursor)
{
    LRESULT	    result=0;
    HANDLE	    hCursorOld;
    HANDLE	    hCursorT;
    HANDLE	    hCursorIllegal;
    MSG 	    msg;
    BOOL	    fDrag;
    HICON           hMonochromeCursor;
    LPDROPSTRUCT    lpds;
    HWND	    hwndDragging;
    HWND	    hwndTop;

    if (!ValidateWindow(hwndParent))
	return 0L;

    if (hwndFrom && !ValidateWindow(hwndFrom))
	return 0L;

    /* allocate 2 DROPSTRUCTs in shared memory, the first is passed down
     * for the queries, the second stroes the original params
     */
    lpds = (LPDROPSTRUCT)MAKELONG(0,GlobalAlloc(GPTR | GMEM_SHARE, 
                                           (DWORD)2*sizeof(DROPSTRUCT)));
    if (!(HIWORD(lpds)))
	return 0L;

    hCursorIllegal=LoadCursor(hInstanceWin,(LPSTR)100L);
    if (!hCursorIllegal)
	goto FreeExit;

    lpds->hwndSource = hwndFrom;
    lpds->wFmt = wFmt;
    lpds->dwData = dwData;

    if (hCursor) {
        // is this crap necessary?

	hMonochromeCursor = ColorToMonoIcon(hCursor);
	if (!hMonochromeCursor)
	    goto FreeExit2;

	if (hMonochromeCursor == hCursor)
	    hMonochromeCursor = NULL;
        else
            hCursor = hMonochromeCursor;

	hCursorOld = SetCursor(hCursor);
    }

    for (hwndTop=hwndFrom; TestwndChild(hwndTop); hwndTop=hwndTop->hwndParent)
	;
    UpdateWindow(hwndTop);

    SetCapture(hwndFrom);
    ShowCursor(TRUE);

#ifdef DISABLE
    modeInput = IMD_DRAGOBJECT;
#endif

    hwndDragging = NULL;
    fDrag = TRUE;

    while (fDrag) {

	while (!(PeekMessage(&msg, NULL, WM_MOUSEFIRST, WM_MOUSELAST, PM_REMOVE) ||
		 PeekMessage(&msg, NULL, WM_QUEUESYNC, WM_QUEUESYNC, PM_REMOVE) ||
		 PeekMessage(&msg, NULL, WM_KEYFIRST, WM_KEYLAST, PM_REMOVE)))
	    WaitMessage();

	// save a copy of the original DROPSTRUCT in lpds+1

	LCopyStruct((LPSTR)(lpds),(LPSTR)(lpds+1),sizeof(DROPSTRUCT));

	lpds->ptDrop = msg.pt;	/* in screen coordinates */

	// get a sink and point from someone down there...

	hCursorT = QueryDropObject(hwndParent,lpds);

    	// allow the target to override the cursor

	switch ((WORD)hCursorT) {
	case 0:
	    hCursorT = hCursorIllegal;
	    lpds->hwndSink = NULL;
	    break;

	case 1:
	    hCursorT = hCursor;
	    break;
	}

	if (hCursorT) 
	    SetCursor(hCursorT);

	// send the WM_DRAGLOOP to the source after the above SetCursor() to 
	// allow the source to change the cursor at WM_DRAGLOOP time with a 
	// SetCursor().  wParam indicates if the dest is accepting

	SendMessage(hwndFrom, WM_DRAGLOOP, (WPARAM)(hCursorT != hCursorIllegal), (LPARAM)lpds);

	// notify potential sinks that we are entering or leaving
	// them with the WM_DRAGSELECT message.  wParam == TRUE
	// means we are entering them, wParam == FALSE means we are leaving

	if (hwndDragging != lpds->hwndSink) {
	    // notify the last target that he is loosing the selection

	    if (hwndDragging)
		SendMessage(hwndDragging,WM_DRAGSELECT,(WPARAM)FALSE,(LPARAM)(lpds+1));

	    // notify new target that he is gaining the selction

	    hwndDragging = lpds->hwndSink;
	    if (hwndDragging)
		SendMessage(hwndDragging,WM_DRAGSELECT,(WPARAM)TRUE,(LPARAM)lpds);
	} else {

	    // we are moving around over the sink

	    if (hwndDragging)
		SendMessage(hwndDragging,WM_DRAGMOVE,0,(LPARAM)lpds);
	}
	// terminate the loop on mouse up 

	switch (msg.message) {
	case WM_LBUTTONUP:
	case WM_NCLBUTTONUP:
	    fDrag = FALSE;
	    break;
	}
    }

    /* before the actual drop, clean up the cursor, as the app may do
     * stuff here...
     */
    ReleaseCapture();
    ShowCursor(FALSE);

#ifdef DISABLE
    modeInput = IMD_NONE;
#endif

    if (hCursor)
      {
	SetCursor(hCursorOld);
        if (hMonochromeCursor)
            DestroyIcon(hMonochromeCursor);
      }

    if (hCursorT != hCursorIllegal) {
	// object allows drop... send drop message
	result = SendMessage(lpds->hwndSink,WM_DROPOBJECT,(WPARAM)hwndFrom,(LPARAM)lpds);
    }

FreeExit2:
    DestroyIcon(hCursorIllegal);

FreeExit:
    GlobalFree((HANDLE)HIWORD(lpds));

    return result;
}

/*
 *  DragDetect()
 *
 *  I don't think anyone calls this
 *
 */

BOOL API DragDetect(HWND hwnd, POINT pt)
{
    RECT rc;
    MSG  msg;

    SetCapture(hwnd);

    *(LPPOINT)&rc.left = pt;
    *(LPPOINT)&rc.right = pt;

    InflateRect(&rc,2*cxBorder,2*cyBorder);

#ifdef DISABLE
    modeInput = IMD_DRAGDETECT;
#endif

    for (;;)
      {
	while (!PeekMessage(&msg,(HWND)NULL,WM_MOUSEFIRST,WM_MOUSELAST, PM_REMOVE))
	    WaitMessage();

	switch (msg.message)
	  {
	case WM_LBUTTONUP:
	    ReleaseCapture();
#ifdef DISABLE
	    modeInput = IMD_NONE;
#endif
	    return FALSE;

	case WM_MOUSEMOVE:
	    if (!PtInRect(&rc,msg.pt))
	      {
		ReleaseCapture();
#ifdef DISABLE
		modeInput = IMD_NONE;
#endif
		return TRUE;
	      }
	  }
      }
}
