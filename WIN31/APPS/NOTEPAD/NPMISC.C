/*  
 * misc functions
 *  Copyright (C) 1984-1991 Microsoft Inc.    
 */

#include "notepad.h"
#include "..\common\lstrfns.h"
#if defined(JAPAN) && defined(DBCS_IME)
#include "ime.h"
#endif

BOOL fCase = FALSE;         /* Flag specifying case sensitive search */
BOOL fReverse = FALSE;      /* Flag for direction of search */

extern HWND hDlgFind;       /* handle to modeless FindText window */

/* search forward or backward in the edit control text for the given pattern */
void FAR Search(
    char *szKey)
{
    HANDLE hText;
    char *pStart, *pMatch;
    int StartIndex, LineNum, EndIndex;
    int SelStart, SelEnd, i;
    DWORD dwSel;
    HCURSOR hOldCursor;

    if (!*szKey)
        return;

    hOldCursor = SetCursor(hWaitCursor);
    dwSel = SendMessage(hwndEdit, EM_GETSEL, 0, 0L);
    SelStart = LOWORD(dwSel);
    SelEnd = HIWORD(dwSel);

    hText = (HANDLE)SendMessage(hwndEdit, EM_GETHANDLE, 0, 0L);
    pStart = LocalLock(hText);

    if (fReverse)
    {
        /* Get current line number */
        LineNum = (int) SendMessage(hwndEdit, EM_LINEFROMCHAR, SelStart, 0);
        /* Get index to start of the line */
        StartIndex = (int) SendMessage(hwndEdit, EM_LINEINDEX, LineNum, 0);
        /* Set upper limit for search text */
        EndIndex = SelStart;
        pMatch = NULL;
        /* Search line by line, from LineNum to 0 */
        for (i = LineNum; i >= 0; i--)
        {
            if (fCase)
                pMatch = StrRStr(pStart+StartIndex, pStart+EndIndex, szKey);
            else
                pMatch = StrRStrI(pStart+StartIndex, pStart+EndIndex, szKey);
            if (pMatch)
                break;
            /* current StartIndex is the upper limit for the next search */
            EndIndex = StartIndex;
            /* Get start of the next line */
            if ((i-1) >= 0)
                StartIndex = (int) SendMessage(hwndEdit, EM_LINEINDEX, i-1, 0);
        }
    }
    else
    {
        if (fCase)
            pMatch = StrStr(pStart+SelEnd, szKey);
        else
            pMatch = StrStrI(pStart+SelEnd, szKey);
    }
    LocalUnlock(hText);
    SetCursor(hOldCursor);

    if (pMatch == NULL)
        AlertBox(hDlgFind ? hDlgFind : hwndNP, szNN, szCFS, szSearch,
                                       MB_APPLMODAL | MB_OK | MB_ICONASTERISK);
    else
    {
        SelStart = pMatch - pStart;
        SendMessage(hwndEdit, EM_SETSEL, 0, MAKELONG(SelStart, SelStart+lstrlen(szKey)));
    }
}

/* ** Return percent free space */
static int PFree(
    void)
{
    unsigned cch;

    cch = (unsigned short)SendMessage(hwndEdit, WM_GETTEXTLENGTH, 0, 0L);
    /*
     * We can't really calculate % free accurately since the edit control will
     * allow text upto the amount of memory we have. The amount of text the user
     * will be able to enter could be significantly less than CCHNPMAX.  Thus, we
     * will just report the number of bytes used thus far.
     */
    return(cch);
}

/* ** Dialog function for "About Notepad" */
int FAR AboutDlgProc(
    HWND hwnd,
    unsigned msg,
    WORD wParam,
    LONG lParam)
{
    int cch;

    switch (msg) 
    {
        case WM_INITDIALOG:
            cch = PFree();
            SetDlgItemInt(hwnd, ID_PFREE, (unsigned)cch, FALSE);
            break;

        case WM_COMMAND:
            switch (wParam) 
            {
                case IDOK:
                case IDCANCEL:
                    EndDialog(hwnd, wParam);
                    return TRUE;

                default:
                    return(FALSE);
            }
            break;

        default:
            return FALSE;
    }
    return TRUE;
}

/* ** Recreate notepad edit window, get text from old window and put in
      new window.  Called when user changes style from wrap on/off */
BOOL FAR NpReCreate(
    long style)
{
    RECT    rcT1;
    HWND    hwndT1;
    int     iScrollMax = (style&ES_AUTOHSCROLL ? 100 : 0);
    HANDLE  hT1;
    int     cchTextNew;
    char    *pchText;
    BOOL    fWrap = ((style & ES_AUTOHSCROLL) == 0);

        /* if wordwrap, remove soft carriage returns */
    if (!fWrap)
        SendMessage(hwndEdit, EM_FMTLINES, FALSE, 0L);
    cchTextNew = (int) SendMessage(hwndEdit, WM_GETTEXTLENGTH, 0, 0L);
    if (cchTextNew > CCHNPMAX || !(hT1 = LocalAlloc(LHND, cchTextNew+1))) 
    {
        /* failed, was wordwrap; insert soft carriage returns */
        if (!fWrap)
            SendMessage(hwndEdit, EM_FMTLINES, TRUE, 0L);
        return FALSE;
    }

    SetScrollRange(hwndNP, SB_HORZ, 0,iScrollMax, TRUE);
    GetClientRect(hwndNP, (LPRECT)&rcT1);

    if (!(hwndT1 = CreateWindow("Edit",  "",
        style,
        CXMARGIN, CYMARGIN, rcT1.right-CXMARGIN-CXMARGIN+1, rcT1.bottom - CYMARGIN-CYMARGIN,
        hwndNP, (HMENU)ID_EDIT, hInstanceNP, NULL))) 
    {
        LocalFree(hT1);
        return FALSE;
    }
    /* Keep the old fixed font. Sat 06-May-1989, c-kraigb */
    SendMessage(hwndT1, WM_SETFONT, hFont, (LONG) FALSE);

    pchText = LocalLock(hT1);
    SendMessage(hwndEdit, WM_GETTEXT, cchTextNew+1, (LONG)(LPSTR)pchText);
    LocalUnlock(hT1);

    DestroyWindow(hwndEdit);
    hwndEdit = hwndT1;
    SendMessage(hwndEdit, EM_SETHANDLE, (WORD)hEdit = hT1, 0L);
    /* limit text to 16k for safety's sake. */
    /* added 01-Jul-1987 by davidhab. */
    PostMessage(hwndEdit, EM_LIMITTEXT, (WORD)CCHNPMAX, 0L);

    ShowWindow(hwndNP, SW_SHOW);
    SetTitle(fUntitled ? szUntitled : szFileName);
    if (cchTextNew)
    SendMessage(hwndEdit, EM_SETMODIFY, TRUE, 0L);
    SetFocus(hwndEdit);
    /* Sat  06-May-1989 c-kraigb, a newly created control shouldn't have any
     * selection anyway, so avoid the repaint. */
    SetScrollPos(hwndNP,  SB_VERT, 0, TRUE);
    if (!fWrap)
        SetScrollPos(hwndNP,  SB_HORZ, 0, TRUE);
#ifdef JAPAN
    {
	extern FARPROC lpEditSubClassProc;
	extern FARPROC lpEditClassProc;

	/* Sub Classing again */
	lpEditClassProc = (FARPROC)GetWindowLong(hwndEdit,GWL_WNDPROC);
	SetWindowLong(hwndEdit,GWL_WNDPROC,(LONG)lpEditSubClassProc);
    }
#endif
    return TRUE;
}

#ifdef JAPAN

/* Edit Control tune up routine */

WORD NEAR PASCAL EatOneCharacter(HWND);

FARPROC lpEditClassProc;
FARPROC lpEditSubClassProc;

/* routine to retrieve WM_CHAR from the message queue associated with hwnd.
 * this is called by EatString.
 */
WORD NEAR PASCAL EatOneCharacter(hwnd)
register HWND hwnd;
{
    MSG msg;
    register int i = 10;

    while(!PeekMessage((LPMSG)&msg, hwnd, WM_CHAR, WM_CHAR, PM_REMOVE)) {
        if (--i == 0)
            return -1;
        Yield();
    }
    return msg.wParam & 0xFF;
}

BOOL FAR PASCAL EatString(HWND,LPSTR,WORD);
/* This routine is called when the Edit Control receives WM_IME_REPORT
 * with IR_STRINGSTART message. The purpose of this function is to eat
 * all WM_CHARs between IR_STRINGSTART and IR_STRINGEND and to build a
 * string block.
 */
BOOL FAR PASCAL EatString(hwnd, lpSp, cchLen)
register HWND   hwnd;
LPSTR lpSp;
WORD cchLen;
{
    MSG msg;
    int i = 10; // loop counter for avoid infinite loop
    int	w;

    *lpSp = '\0';
    if (cchLen < 4)
	return NULL;	// not enough
    cchLen -= 2;

    while(i--) {
        while(PeekMessage((LPMSG)&msg, hwnd, NULL, NULL, PM_REMOVE)) {
	    i = 10;
	    switch(msg.message) {
	        case WM_CHAR:
		    *lpSp++ = (BYTE)msg.wParam;
		    cchLen--;
		    if (IsDBCSLeadByte((BYTE)msg.wParam)) {
			if ((w = EatOneCharacter(hwnd)) == -1) {
			    /* Bad DBCS sequence - abort */
			    lpSp--;
			    goto WillBeDone;
			}
			*lpSp++ = (BYTE)w;
			cchLen--;
		    }
		    if (cchLen <= 0)
			goto WillBeDone;   // buffer exhausted
		    break;
	        case WM_IME_REPORT:
		    if (msg.wParam == IR_STRINGEND) {
			if (cchLen <= 0)
			    goto WillBeDone; // no more room to stuff
			if ((w = EatOneCharacter(hwnd)) == -1)
			    goto WillBeDone;
			*lpSp++ = (BYTE)w;
			if (IsDBCSLeadByte((BYTE)w)) {
			    if ((w = EatOneCharacter(hwnd)) == -1) {
			        /* Bad DBCS sequence - abort */
			        lpSp--;
			        goto WillBeDone;
			    }
			    *lpSp++ = (BYTE)w;
			}
			goto WillBeDone;
		    }
		    /* Fall through */
	        default:
		    TranslateMessage(&msg);
		    DispatchMessage(&msg);
		    break;
	    }
        }
    }
    /* We don't get WM_IME_REPORT + IR_STRINGEND
     * But received string will be OK
     */

WillBeDone:

    *lpSp = '\0';
    return TRUE;
}

long far pascal EditSubClassProc(hWnd,wMessage,wParam,lParam)
HWND hWnd;
WORD wMessage, wParam;
DWORD lParam;
{
    LPSTR lpP;
    HANDLE hMem;
    HANDLE hClipSave;

    if (wMessage == WM_IME_REPORT) {
	if (wParam == IR_STRING) {
	    //OutputDebugString("IR_STRING\r\n");
	    if (lpP = GlobalLock((HANDLE)LOWORD(lParam))) {
		CallWindowProc(lpEditClassProc,hWnd,EM_REPLACESEL,0,(DWORD)lpP);
		GlobalUnlock((HANDLE)LOWORD(lParam));
		return 1L; // processed
	    }
	    return 0L;
	}
	if (wParam == IR_STRINGSTART) {
	    //OutputDebugString("IR_STRINGSTART\r\n");
	    if ((hMem = GlobalAlloc(GMEM_MOVEABLE,512L)) == NULL) {
	        //OutputDebugString("Ga failed\r\n");
		goto DoProc;
	    }
	    if ((lpP = GlobalLock(hMem)) == NULL) {
	        //OutputDebugString("Lock failed\r\n");
		GlobalFree(hMem);
		goto DoProc;
	    }
	    if (EatString(hWnd, lpP, 512)) {
	        //OutputDebugString("Eat ok\r\n");
		CallWindowProc(lpEditClassProc,hWnd,EM_REPLACESEL,0,(DWORD)lpP);
		GlobalUnlock(hMem);
		GlobalFree(hMem);
		return 0L;
	    }
	    GlobalUnlock(hMem);
	    GlobalFree(hMem);
	}
    }
DoProc:
    return CallWindowProc(lpEditClassProc,hWnd,wMessage,wParam,lParam);
}
#endif
