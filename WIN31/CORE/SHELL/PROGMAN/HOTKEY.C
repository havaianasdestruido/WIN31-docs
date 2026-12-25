//#include "windows.h"
#include "progman.h"

#define HK_SHIFT    0x0100
#define HK_CONTROL  0x0200
#define HK_ALT	    0x0400
#define HK_EXT	    0x0800

#define F_EXT	    0x01000000L

char szHotKey[] = "pmhotkey";

void near pascal SetHotKey(HWND hwnd, WORD hk)
{
    /* don't invalidate if it's the same
     */
    if (hk == GetWindowWord(hwnd,0))
	return;

    SetWindowWord(hwnd,0,hk);
    InvalidateRect(hwnd,NULL,TRUE);
}

void near pascal GetKeyName(WORD vk, PSTR psz, BOOL fExt)
{
    LONG scan;

    scan = (LONG)MapVirtualKey(vk,0) << 16;
    if (fExt)
	scan |= F_EXT;

    GetKeyNameText(scan,psz,50);
}

void near pascal PaintHotKey(register HWND hwnd)
{
    char sz[128];
    char szPlus[10];
    WORD cch;
    register HDC hdc;
    WORD hk;
    PAINTSTRUCT ps;
    int x, y;
    HANDLE hFont;
    DWORD dwColor;

    LoadString(hAppInstance, IDS_PLUS, szPlus, sizeof(szPlus));

    if (hk = GetWindowWord(hwnd,0))
      {
	sz[0] = 0;
	cch = 0;
	if (hk & HK_CONTROL)
	  {
	    GetKeyName(VK_CONTROL,sz,FALSE);
	    lstrcat(sz,szPlus);
	  }
	if (hk & HK_SHIFT)
	  {
	    GetKeyName(VK_SHIFT,sz+lstrlen(sz),FALSE);
	    lstrcat(sz,szPlus);
	  }
	if (hk & HK_ALT)
	  {
	    GetKeyName(VK_MENU,sz+lstrlen(sz),FALSE);
	    lstrcat(sz,szPlus);
	  }

	GetKeyName(LOBYTE(hk),sz+lstrlen(sz),hk & HK_EXT);
      }
    else
	LoadString(hAppInstance,IDS_NONE,sz,100);

    cch = lstrlen(sz);

    HideCaret(hwnd);

    hdc = BeginPaint(hwnd,&ps);

    SetBkMode(hdc, TRANSPARENT);

    hFont = SelectObject(hdc,GetWindowWord(hwnd,2));

    x = GetSystemMetrics(SM_CXBORDER);
    y = GetSystemMetrics(SM_CYBORDER);

    if (IsWindowEnabled(hwnd))
      {
	dwColor = GetSysColor(COLOR_WINDOWTEXT);
	dwColor = SetTextColor(hdc,dwColor);
	TextOut(hdc,x,y,sz,cch);
      }
    else if (dwColor = GetSysColor(COLOR_GRAYTEXT))
      {
	dwColor = SetTextColor(hdc,dwColor);
	TextOut(hdc,x,y,sz,cch);
	SetTextColor(hdc,dwColor);
      }
    else
      {
	GrayString(hdc,NULL,NULL,(DWORD)(LPSTR)sz,cch,x,y,0,0);
      }

    x = (WORD)GetTextExtent(hdc,sz,cch);
    if (GetFocus() == hwnd)
	SetCaretPos(x+GetSystemMetrics(SM_CXBORDER),
		    GetSystemMetrics(SM_CYBORDER));
    ShowCaret(hwnd);

    if (hFont)
	SelectObject(hdc,hFont);

    SetBkMode(hdc, OPAQUE);

    EndPaint(hwnd,&ps);
}

LONG FAR PASCAL HotKeyWndProc(
    register HWND hwnd,
    WORD wMsg,
    register WORD wParam,
    LONG lParam)
{
    HDC hdc;
    WORD wT;

    switch (wMsg)
      {
    case WM_CREATE:
	SetHotKey(hwnd,0);
	SendMessage(hwnd,WM_SETFONT,GetStockObject(SYSTEM_FONT),0L);
	break;

    case WM_SETFOCUS:
	InvalidateRect(hwnd,NULL,TRUE);
	CreateCaret(hwnd,NULL,0,GetWindowWord(hwnd,4));
	ShowCaret(hwnd);
	break;

    case WM_KILLFOCUS:
	if (!LOBYTE(GetWindowWord(hwnd,0)))
	    SetHotKey(hwnd,0);
	DestroyCaret();
	break;

    case WM_GETDLGCODE:
	return DLGC_WANTCHARS | DLGC_WANTARROWS;

    case WM_SETTEXT:
	SetHotKey(hwnd,LOWORD(lParam));
	break;

    case WM_GETTEXT:
	*(LPINT)lParam = GetWindowWord(hwnd,0);
	break;

    case WM_SETHOTKEY:
	SetHotKey(hwnd,wParam);
	break;

    case WM_GETHOTKEY:
	return GetWindowWord(hwnd,0);

    case WM_LBUTTONDOWN:
	SetFocus(hwnd);
	break;

    case WM_SYSKEYDOWN:
    case WM_KEYDOWN:
	switch (wParam)
	  {
	case VK_RETURN:
	case VK_TAB:
	case VK_SPACE:
	case VK_DELETE:
	case VK_ESCAPE:
	case VK_BACK:
	    SetHotKey(hwnd,0);
	    return DefWindowProc(hwnd,wMsg,wParam,lParam);

	case VK_MENU:
	case VK_SHIFT:
	case VK_CONTROL:
	    wParam = 0;
	    /*** fall thru ***/

	default:
	    if (GetKeyState(VK_CONTROL) < 0)
		wParam |= HK_CONTROL;
	    if (GetKeyState(VK_SHIFT) < 0)
		wParam |= HK_SHIFT;
	    if (GetKeyState(VK_MENU) < 0)
		wParam |= HK_ALT;
	    if (lParam & F_EXT)
		wParam |= HK_EXT;

	    // more than one shift key must be specified.  That is,
	    // CONTROL+ALT, CONTROL+SHIFT, SHIFT+ALT
	    // get the bitmask of shift keys and then determine whether
	    // it has at least two bits set via the bitcount trick

	    // if not enough control things are present we add them
	    // in.  so the user gets the idea.

            if ((wParam & HK_ALT) && !(wParam & HK_CONTROL) 
              && !(wParam & HK_SHIFT))
                {
                break;
                }
            else
                {
	        wT = wParam & (HK_CONTROL|HK_SHIFT|HK_ALT);
	        if (!wT || !(wT & (wT - 1)))
		    wParam |= HK_CONTROL | HK_ALT;

	        SetHotKey(hwnd,wParam);
	        break;
                }
	  }
	break;

    case WM_SYSKEYUP:
    case WM_CHAR:
    case WM_SYSCHAR:
    case WM_KEYUP:
	if (!LOBYTE(GetWindowWord(hwnd,0)))
	    SetHotKey(hwnd,0);
	break;

    case WM_GETFONT:
	return GetWindowWord(hwnd,2);

    case WM_SETFONT:
	lParam = GetWindowWord(hwnd,2);
	SetWindowWord(hwnd,2,wParam);
	hdc = GetDC(hwnd);
	wParam = SelectObject(hdc,wParam);
	SetWindowWord(hwnd,4,HIWORD(GetTextExtent(hdc,"C",1)));
	if (wParam)
	    SelectObject(hdc,wParam);
	ReleaseDC(hwnd,hdc);
	InvalidateRect(hwnd,NULL,TRUE);
	return lParam;

    case WM_PAINT:
	PaintHotKey(hwnd);
	break;

    case WM_ERASEBKGND:
	HideCaret(hwnd);
	lParam = DefWindowProc(hwnd,wMsg,wParam,lParam);
	ShowCaret(hwnd);
	return lParam;

    default:
	return DefWindowProc(hwnd,wMsg,wParam,lParam);
      }
    return 0L;
}

BOOL FAR PASCAL RegisterHotKey(HANDLE hInstance)
{
    WNDCLASS wc;

    wc.style = 0;
    wc.lpfnWndProc = HotKeyWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 10;
    wc.hInstance = hInstance;
    wc.hIcon = NULL;
    wc.hCursor = NULL;
    wc.hbrBackground = COLOR_WINDOW + 1;
    wc.lpszMenuName = NULL;
    wc.lpszClassName = szHotKey;

    return RegisterClass(&wc);
}

