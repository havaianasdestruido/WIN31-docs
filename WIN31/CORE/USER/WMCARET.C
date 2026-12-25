/****************************************************************************/
/*									    */
/*  WMCARET.C - 							    */
/*									    */
/*	Cursor Handling Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"

#ifdef DBCS_IME
/*--------------------------------------------------------------------------*/
/*									    */
/*  DBCS input method manager stuff					    */
/*									    */
/*--------------------------------------------------------------------------*/
#include <ime.h>
#include <winnls.h>

// Used to detect the window is moved or not. Since Edit Control
// _never_ receives WM_MOVE message, I have to check if the window
// has moved or not in caret management routine bacause caret is
// working with the timer, can get the control by the timer interrupt.

static BOOL bCaretImeMonitor = FALSE;
static POINT ptScreenPosition;
static BOOL bKatana = FALSE;

// Used to reduce the IME call
static RECT rcBoundingRect = { -1, -1, -1, -1 };
static DWORD dwCurpos;

// IME communication structure
HANDLE hImeStruct;

// WINNLS API
int  (FAR PASCAL *lpSendIMEMessage)(HWND, DWORD);
BOOL (FAR PASCAL *lpWINNLSEnableIME)(HWND, BOOL);
BOOL (FAR PASCAL *lpWINNLSGetEnableStatus)(HWND);
BOOL (FAR PASCAL *lpIMPGetIME)(HWND, LPIMEPRO);


VOID API ControlCaretIme(bFlag)
BOOL bFlag;
{
    bCaretImeMonitor = bFlag;
}

VOID API SetImeBoundingRect(hWnd, curpos, rcRect)
HWND hWnd;
DWORD curpos;
LPRECT rcRect;
{
  LPIMESTRUCT lpmem;

  if (lpSendIMEMessage && hwndSysModal == NULL) {
      // Optimize - in order to reduce the IME call.
      if (curpos != -1) {
	  if (curpos == dwCurpos && EqualRect(rcRect,&rcBoundingRect)) {
	      //OutputDebugString("Optimize\r\n");
	      return;
	  }
      }
      lpmem = (LPIMESTRUCT)GlobalLock( hImeStruct );
      lpmem->fnc = IME_MOVECONVERTWINDOW;
      if (curpos == -1) {
	  // request to make bounding rectangle to be default
          lpmem->wParam = MCW_DEFAULT;
	  dwCurpos = -1;
      } else {
	  if (bKatana) {
              lpmem->wParam = MCW_WINDOW;
              lpmem->lParam1 = curpos;
              //lpmem->lParam2 = (DWORD)MAKELONG( rcRect->left, rcRect->top );
              //lpmem->lParam3 = (DWORD)MAKELONG( rcRect->right, rcRect->bottom );
	  } else {
              lpmem->wParam = MCW_WINDOW | MCW_RECT;
              lpmem->lParam1 = curpos;
              lpmem->lParam2 = (DWORD)MAKELONG( rcRect->left, rcRect->top );
              lpmem->lParam3 = (DWORD)MAKELONG( rcRect->right, rcRect->bottom );
	  }
	  ptScreenPosition.x = rcBoundingRect.left = rcRect->left;
	  ptScreenPosition.y = rcBoundingRect.top = rcRect->top;
	  rcBoundingRect.right = rcRect->right;
	  rcBoundingRect.bottom = rcRect->bottom;
	  dwCurpos = curpos;
	  ClientToScreen(hWnd, &ptScreenPosition);
      }
      GlobalUnlock( hImeStruct );
      (*lpSendIMEMessage)(hWnd,MAKELONG(hImeStruct,NULL));
  }
}

BOOL API ControlIME( hWnd, bFlag )
HWND	hWnd;
BOOL	bFlag;
{
    if( lpWINNLSEnableIME && hwndSysModal == NULL )
	return (*lpWINNLSEnableIME)( hWnd, bFlag );
    else
	return TRUE;
}

HANDLE API SetFontForIME(hWnd,hFont)
HWND	hWnd;
HFONT	hFont;
{
    LPIMESTRUCT lpmem;
    HANDLE hOldFont = NULL;

    if( lpSendIMEMessage && !hwndSysModal) {
	lpmem = (LPIMESTRUCT)GlobalLock( hImeStruct );
	lpmem->fnc = IME_SETFONT;
	lpmem->wParam = (WORD)hFont;
	GlobalUnlock( hImeStruct );
	(*lpSendIMEMessage)( hWnd, MAKELONG(hImeStruct,NULL) );
	lpmem = (LPIMESTRUCT)GlobalLock( hImeStruct );
	hOldFont = (HANDLE)lpmem->wParam;
	GlobalUnlock( hImeStruct );
    }
    return hOldFont;
}

/* IME control structure area reserve */
void FAR InitIME()
{
    /* reserve IME communication area in global memory */
    hImeStruct=GlobalAlloc(GMEM_MOVEABLE | GMEM_SHARE | GMEM_LOWER,
		(DWORD)sizeof(IMESTRUCT));

    /* get the address of SendIMEMessage(#6) function */
    lpSendIMEMessage = GetProcAddress( hWinnls,(LPCSTR)6L );
    lpWINNLSEnableIME = GetProcAddress( hWinnls,(LPCSTR)16L );
    // call IME to get the current IME enable/disable status - Yukini 070391
    lpWINNLSGetEnableStatus = GetProcAddress( hWinnls, (LPCSTR)"WINNLSGetEnableStatus");
    lpIMPGetIME = GetProcAddress( hWinnls, (LPCSTR)"IMPGetIME" );
}

static BOOL bIsIMEEnable = TRUE;

/*
  This is called to redraw IME's status line & etc while destroying
  window.
*/
VOID FAR RefreshIME(hWnd)
HWND	hWnd;
{
    LPIMESTRUCT lpmem;

    if (lpWINNLSGetEnableStatus)
	bIsIMEEnable = (*lpWINNLSGetEnableStatus)(hWnd);
    if (lpSendIMEMessage) {
      lpmem = (LPIMESTRUCT)GlobalLock( hImeStruct );
      lpmem->fnc = IME_WINDOWUPDATE;
      lpmem->wParam = bIsIMEEnable;
      GlobalUnlock( hImeStruct );
      (*lpSendIMEMessage)(hWnd,MAKELONG(hImeStruct,NULL));
    }
}

BOOL _loadds FAR EnableIME( hWnd, bFlag )
HWND	hWnd;
BOOL	bFlag;
{
	bIsIMEEnable = bFlag;
	if( lpWINNLSEnableIME && hwndSysModal == NULL )
		return (*lpWINNLSEnableIME)( hWnd, bFlag );
	return TRUE;	/* old state is "ENABLED" */
}

#ifdef KOREA

void TellPosToIME(flags)
short flags; 	/* assume MCW_DEFAULT or MCW_WINDOW */
		/* append mode at '90-11-07 by KenjiK */
		/* -1 means updating with keeping place of */
		/* 	current convert window */
{
    LPIMESTRUCT lpmem;

    if( lpSendIMEMessage && hwndSysModal == NULL ) {

	if(flags == -1)	flags = iIMEModeFlag;

	lpmem = (LPIMESTRUCT)GlobalLock( hImeStruct );
        lpmem->fnc = IME_MOVEIMEWINDOW;
        lpmem->dchSource = 0;   /* interim Window */
	lpmem->wParam = flags;
        lpmem->lParam1 = (DWORD)MAKELONG( caret.x, caret.y );
	GlobalUnlock( hImeStruct );
	(*lpSendIMEMessage)( caret.hwnd, MAKELONG(hImeStruct,NULL) );

	iIMEModeFlag = flags;
    }
}

void FAR SetLevel(hwnd)   // Set Hangeul conv level 3 for user edit control
register HWND	 hwnd;
{
    LPIMESTRUCT lpmem;

    if( lpSendIMEMessage ){
        lpmem = (LPIMESTRUCT)GlobalLock( hImeStruct );
        lpmem->fnc = IME_SETLEVEL;
        lpmem->wParam = 3;
        GlobalUnlock( hImeStruct );
        (*lpSendIMEMessage)( hwnd, MAKELONG(hImeStruct,NULL) );
    }
    return;
}


int FAR GetLevel(hwnd)	  // For level 2, to move interim window, 90.7.19
register HWND	 hwnd;
{
    LPIMESTRUCT lpmem;

    if( lpSendIMEMessage ){
        lpmem = (LPIMESTRUCT)GlobalLock( hImeStruct );
        lpmem->fnc = IME_GETLEVEL;
        GlobalUnlock( hImeStruct );
        (*lpSendIMEMessage)( hwnd, MAKELONG(hImeStruct,NULL) );
        return( lpmem->wParam );
    }
}


BOOL FAR RequestHanjaMode( hwnd, lpHangeul )
register HWND    hwnd;
LPSTR            lpHangeul;
{
    LPIMESTRUCT lpmem;
    LPSTR lp;
    int i;
    char szNull[2];

    szNull[0] = NULL;

    if( lpSendIMEMessage ){
        lpmem = (LPIMESTRUCT)GlobalLock( hImeStruct );
        lpmem->fnc = IME_HANJAMODE;
        lpmem->wParam = IME_REQUEST_CONVERT;
        lpmem->dchSource = (WORD)( &(lpmem->lParam1) );
        lp = lpSource( lpmem );
        LCopyStruct( lpHangeul, (LPSTR)lp, 2);
        LCopyStruct( (LPSTR)szNull, (LPSTR)lp + 2, 1);

        GlobalUnlock( hImeStruct );
        return( (*lpSendIMEMessage)( hwnd, MAKELONG(hImeStruct,NULL) ) );
    } else
        return( FALSE );

}


void FAR SetOpenInterim(hwnd, fOpen)
register HWND	 hwnd;
BOOL    fOpen;
{
    LPIMESTRUCT lpmem;

    if( lpSendIMEMessage ){
        lpmem = (LPIMESTRUCT)GlobalLock( hImeStruct );
        lpmem->fnc = IME_SETOPEN;
        lpmem->dchSource = INTERIM_WINDOW;
        lpmem->wParam = fOpen;
        GlobalUnlock( hImeStruct );
        (*lpSendIMEMessage)( hwnd, MAKELONG(hImeStruct,NULL) );
    }
    return;
}
#endif //KOREA
#endif //DBCS_IME

/*--------------------------------------------------------------------------*/
/*									    */
/*  UT_CaretSet() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL _fastcall UT_CaretSet(HWND hwnd)
{
    return(caret.hwnd != NULL && hqCaret == HqCurrent() &&
	    (hwnd == NULL || hwnd == caret.hwnd));
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  UT_InvertCaret() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void UT_InvertCaret()
{
    HWND hwnd = caret.hwnd;

    if (IsVisible(hwnd, TRUE))
    {
	HBRUSH hbrSave;
	HBITMAP hbmSave;
	BOOL fRestore;
	HDC hdc = GetDC(hwnd);

	// Don't draw into any invalid window areas.  Be sure to
	// save and restore the DC in case of CS_OWNDC or CS_CLASSDC.
	//
	if (fRestore = (hwnd->hrgnUpdate ? TRUE : FALSE))
	{
	    SaveDC(hdc);
	    // so we don't break old apps 
	    if (TestWF(hwnd, WFWIN31COMPAT)) 
	    	ExcludeUpdateRgn(hdc, hwnd);
	}

	if ((WORD)caret.hBitmap > 1)
	{
	    hbmSave = SelectObject(hdcBits, caret.hBitmap);
	    BitBlt(hdc, caret.x, caret.y, caret.cx,
			caret.cy, hdcBits, 0, 0, SRCINVERT);
            if (hbmSave)
   	        SelectObject(hdcBits, hbmSave);
	}
	else
	{
	    /* Make sure it gets re-aligned. */
	    UnrealizeObject(hbrGray);

	    hbrSave = SelectObject(hdc,
		((WORD)caret.hBitmap == 1) ? hbrGray : hbrWhite);
	    PatBlt(hdc, caret.x, caret.y, caret.cx, caret.cy, PATINVERT);
            if (hbrSave)
   	        SelectObject(hdc, hbrSave);
	}

#if defined(DBCS_IME) && defined(JAPAN)
	if (caret.fVisible && bCaretImeMonitor)
	{
	    if (rcBoundingRect.left == -1) {
		//OutputDebugString("Hey it's -1\r\n");
	    }
	    else
	    {
		POINT ptPt;

		ptPt.x = rcBoundingRect.left;
		ptPt.y = rcBoundingRect.top;
		ClientToScreen(caret.hwnd,&ptPt);
		if (ptPt.x != ptScreenPosition.x || ptPt.y != ptScreenPosition.y) {
		    //OutputDebugString("Ok need to update\r\n");
		    dwCurpos = -1;
		    SetImeBoundingRect(caret.hwnd, (DWORD)MAKELONG(caret.x,caret.y), &rcBoundingRect);
		}
	    }
	}
#endif
	if (fRestore)
	    RestoreDC(hdc, -1);

	ReleaseDC(hwnd, hdc);
    }
    else
    {
	caret.fVisible = FALSE;
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DestroyCaret() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API DestroyCaret()
{
    if (UT_CaretSet(NULL))
	InternalDestroyCaret();
}

void FAR PASCAL InternalDestroyCaret()
{
    InternalHideCaret();
    KillSystemTimer(caret.hwnd, -1);
    caret.hTimer = NULL;
    caret.hwnd = NULL;
    if ((WORD)caret.hBitmap > 1)
        MakeObjectPrivate(caret.hBitmap, FALSE);
    caret.hBitmap = NULL;
    caret.iHideLevel = 0;

#if defined(DBCS_IME) && defined(KOREA)
   if( GetLevel( caret.hwnd ) == 2 )	// Move interim win only for Level 2
       TellPosToIME( MCW_DEFAULT);
#endif
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateCaret() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API ICreateCaret(hwnd, hBitmap, cx, cy)

register HWND hwnd;
HBITMAP       hBitmap;
int	      cx;
int	      cy;

{
  BITMAP      bitmap;

  if (!CheckHwnd(hwnd))
       return;

  if (caret.hwnd != NULL)
      InternalDestroyCaret();

  caret.hwnd = hwnd;
  caret.iHideLevel = 1;
  caret.fOn = TRUE;
  caret.fVisible = FALSE;
  hqCaret = HqCurrent();

  if (cy == 0)
    cy = cyBorder;
  if (cx == 0)
    cx = cxBorder;

  if ((WORD)(caret.hBitmap = hBitmap) > 1)
  {
    MakeObjectPrivate(caret.hBitmap, TRUE);
    GetObject(hBitmap, sizeof(BITMAP), (LPSTR)&bitmap);
    cy = bitmap.bmHeight;
    cx  = bitmap.bmWidth;
  }

  caret.cy = cy;
  caret.cx = cx;
  caret.hTimer = SetSystemTimer(hwnd, -1, caret.cmsBlink, CaretBlinkProc);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InternalShowCaret() -							   */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR InternalShowCaret(void)
{
  if (caret.iHideLevel == 0 ? !caret.fVisible : --caret.iHideLevel == 0)
    {
      if ((caret.fVisible = caret.fOn) != 0)
	  UT_InvertCaret();
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ShowCaret() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API IShowCaret(hwnd)

HWND hwnd;

{
  if (UT_CaretSet(hwnd))
      InternalShowCaret();
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InternalHideCaret() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR InternalHideCaret(void)
{
  if (caret.fVisible)
      UT_InvertCaret();
  caret.fVisible = FALSE;
  caret.iHideLevel++;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  HideCaret() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API IHideCaret(hwnd)

HWND hwnd;

{
  if (UT_CaretSet(hwnd))
      InternalHideCaret();
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CaretBlinkProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

VOID CALLBACK CaretBlinkProc(hwnd, message, id, time)
HWND	 hwnd;
WORD	 message;
WORD	 id;
DWORD	 time;
{
  if (hwnd == caret.hwnd)
    {
      caret.fOn ^= 1;
      if (caret.iHideLevel == 0)
	{
	  caret.fVisible ^= 1;
	  UT_InvertCaret();
	}
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetCaretBlinkTime() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD API GetCaretBlinkTime()

{
  return(caret.cmsBlink);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetCaretPos() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API GetCaretPos(lppt)

LPPOINT lppt;

{
  lppt->x = caret.x;
  lppt->y = caret.y;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetCaretPos() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API SetCaretPos(int x, int y)

{
  if (UT_CaretSet(NULL))
    {
      /* If it doesn't move, don't flicker. */
      if (caret.x != x || caret.y != y)
	{
	  if (caret.fVisible)
	      UT_InvertCaret();

	  caret.x = x;
	  caret.y = y;
	  KillSystemTimer(caret.hwnd, -1);
	  caret.hTimer = SetSystemTimer(caret.hwnd, -1, caret.cmsBlink, CaretBlinkProc);
	  caret.fOn = TRUE;

	  if (caret.fVisible = (caret.iHideLevel == 0))
	      UT_InvertCaret();

#if defined(DBCS_IME) && defined(KOREA)
	  if( GetLevel( caret.hwnd ) == 2 ) // Move interim win only for Level 2
	      TellPosToIME( MCW_WINDOW );
#endif
	}
    }
}


#ifdef JAPAN
/*--------------------------------------------------------------------------*/
/*									    */
/*  CheckKatanaInstalled() -						    */
/*									    */
/*  kludge - for Something Good's Katana.                                   */
/*	     Since First version of Katana doesn't handle                   */
/*	     MCW_WINDOW|WCW_RECT, we use MCW_WINDOW during		    */
/*	     Katana is selected as current KKC				    */
/*									    */
/*--------------------------------------------------------------------------*/

VOID API CheckKatanaInstalled(hwnd)
HWND hwnd;
{
    LPSTR p, pbase;
    LPIMESTRUCT lpImeStruct;
    IMEPRO  imp;

    bKatana = FALSE;
    if (lpIMPGetIME) {
	if ((*lpIMPGetIME)( NULL, (LPIMEPRO)&imp )) {
	    p = pbase = imp.szName;
	    p += lstrlen(p);
	    while (p != pbase && *p != '\\')
		p = AnsiPrev(pbase,p);
	    if (*p == '\\') p++;
	    //OutputDebugString(p);
	    //OutputDebugString("\r\n");
	    if (!lstrcmpi(p, "ktn35.exe") && lpSendIMEMessage) {
		/* active IME is Katana. See if it is old version */
                lpImeStruct = (LPIMESTRUCT)GlobalLock( hImeStruct );
                lpImeStruct->fnc = IME_SENDKEY;
                lpImeStruct->wParam = -1;
                lpImeStruct->wCount = VK_DBE_IME_DIALOG;
		GlobalUnlock( hImeStruct );
                (*lpSendIMEMessage)(hwnd , (LONG)hImeStruct );
		lpImeStruct = (LPIMESTRUCT)GlobalLock(hImeStruct);
		if (lpImeStruct->wParam == -1) {
		    bKatana = TRUE;
		    //OutputDebugString("It is old katana\r\n");
		}
		GlobalUnlock( hImeStruct );
	    }
	}
    }
}
#endif //JAPAN
