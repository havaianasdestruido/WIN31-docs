/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/*
 *  PALWND.C - Palette Tool Wnd stuff
 *
 *
 */

#include <windows.h>
#include "palwnd.h"
#include "ncwnd.h"

#define rgbBlack    RGB(0,0,0)
#define rgbWhite    RGB(255,255,255)
#define rgbMenu     GetSysColor(COLOR_MENU)
#define rgbMenuText GetSysColor(COLOR_MENUTEXT)

#define szPalClass "PalWnd"

typedef struct {
    HANDLE      hpal;
    int         nColors;
    int         d;
    int         nx;
    int         nFg;
    int         nBg;
}   SPALWND;

#define SOFF(s,f)       ((WORD)(&(((s *)0)->f)))
#define GETW(hwnd,f)    GetWindowWord(hwnd,SOFF(SPALWND,f))
#define SETW(hwnd,f,w)  SetWindowWord(hwnd,SOFF(SPALWND,f),w)

LONG  FAR  PASCAL PalWndProc(HWND hwnd, short msg, WORD wParam, LONG lParam );
void  NEAR PASCAL PalPaint(HWND hwnd, HDC hdc);
void  NEAR PASCAL PalSizeWindow(HWND hwnd);
DWORD NEAR PASCAL PalMapXY(HWND hwnd, POINT pt);
void  NEAR PASCAL PalInvalidate(HWND hwnd, int n);

HWND FAR PASCAL CreatePalWnd(HWND hwndParent, HPALETTE hpal)
{
    WNDCLASS cls;
    HANDLE hInst;
    HWND hwndPal;

    if (IsWindow(hwndParent))
    {
        hInst = GetWindowWord(hwndParent,GWW_HINSTANCE);
    }
    else
    {
        hInst = hwndParent;
        hwndParent = NULL;
    }

    /* Register a class for the tool window */
    cls.hCursor = LoadCursor(NULL, IDC_ARROW);
    cls.hIcon = NULL;
    cls.lpszMenuName = NULL;
    cls.lpszClassName = szPalClass;
    cls.hbrBackground = (HBRUSH) COLOR_WINDOW + 1;
    cls.hInstance = hInst;
    cls.style = CS_VREDRAW | CS_HREDRAW;
    cls.lpfnWndProc = PalWndProc;
    cls.cbWndExtra = sizeof(SPALWND);
    cls.cbClsExtra = 0;

    RegisterClass(&cls);

    hwndPal = CreateWindow (szPalClass,szPalClass,
                    WS_POPUPWINDOW | WS_THICKFRAME | WS_VISIBLE,
                    0, 0,200,50,
                    (HWND)hwndParent,  /* no parent */
                    (HMENU)NULL,       /* use class menu */
                    (HANDLE)hInst,     /* handle to window instance */
                    (LPSTR)NULL        /* no params to pass on */
                    );

    PostMessage(hwndPal,PAL_SETPAL,hpal,0L);

    return hwndPal;
}

LONG FAR PASCAL PalWndProc(HWND hwnd, short msg, WORD wParam, LONG lParam )
{
    PAINTSTRUCT ps;
    int         n;
    DWORD       rgb;

    switch (msg) {
        case WM_CREATE:
            SendMessage(hwnd,PAL_SETPAL,NULL,0L);
            SETW(hwnd,nFg,0);
            SETW(hwnd,nBg,20);
            SETW(hwnd,nx,1);
            return 0L;

        case PAL_SETFG:
            PalInvalidate(hwnd, GETW(hwnd,nFg));
            SETW(hwnd,nFg,GetNearestPaletteIndex(GETW(hwnd,hpal),lParam));
            PalInvalidate(hwnd, GETW(hwnd,nFg));
            return 0L;

        case PAL_SETBG:
            PalInvalidate(hwnd, GETW(hwnd,nBg));
            SETW(hwnd,nBg,GetNearestPaletteIndex(GETW(hwnd,hpal),lParam));
            PalInvalidate(hwnd, GETW(hwnd,nBg));
            return 0L;

        case PAL_SETPAL:
            if (wParam == NULL)
                wParam = GetStockObject(DEFAULT_PALETTE);

            GetObject(wParam,sizeof(n),(LPSTR)&n);
            SETW(hwnd,nColors,n);
            SETW(hwnd,hpal,wParam);
            InvalidateRect(hwnd,NULL,TRUE);
            PalSizeWindow(hwnd);
            return 0L;

        case PAL_GETBG:
            return PALETTEINDEX(GETW(hwnd,nBg));

        case PAL_GETFG:
            return PALETTEINDEX(GETW(hwnd,nFg));

        case WM_SIZE:
            {
            static int fSem=0;

            if (!fSem)
            {
                fSem++;
                PalSizeWindow(hwnd);
                fSem--;
            }
            }
            break;

        case WM_RBUTTONDOWN:
            rgb = PalMapXY(hwnd,MAKEPOINT(lParam));
            SendMessage(hwnd,PAL_SETBG,0,rgb);
            PostMessage(GetParent(hwnd),PAL_BGCLK,GETW(hwnd,nBg),rgb);
	    return 0L;

        case WM_LBUTTONDOWN:
            rgb = PalMapXY(hwnd,MAKEPOINT(lParam));
            SendMessage(hwnd,PAL_SETFG,0,rgb);
            PostMessage(GetParent(hwnd),PAL_FGCLK,GETW(hwnd,nFg),rgb);
            return 0L;

        case WM_LBUTTONDBLCLK:
            PostMessage(GetParent(hwnd),PAL_FGDBLCLK,GETW(hwnd,nFg),0L);
            return 0L;

        case WM_RBUTTONDBLCLK:
            PostMessage(GetParent(hwnd),PAL_BGDBLCLK,GETW(hwnd,nBg),0L);
            return 0L;

        case WM_PAINT:
            BeginPaint(hwnd,&ps);

            PalPaint(hwnd, ps.hdc);

	    EndPaint(hwnd,&ps);
	    return 0L;
    }

    //
    //  call ncMsgFilter() insted of DefWindowProc, so we get a "thin"
    //  no-client area
    //
    return ncMsgFilter(hwnd,msg,wParam,lParam);
}

//
//  Find d = sqrt(dx*dy/nColors)
//
int NEAR PASCAL CalcSize(int dx, int dy, int nColors)
{
    int d;
    long dxdy;

    dxdy = ((long)dx * dy) / nColors;

    for (d=0; d*d <= dxdy; d++)
        ;

    d--;

    return d;
}

DWORD NEAR PASCAL PalMapXY(HWND hwnd, POINT pt)
{
    int     d, nx, n, nColors;

    d       = GETW(hwnd,d);
    nx      = GETW(hwnd,nx);
    nColors = GETW(hwnd,nColors);

    n = (pt.y / d) * nx + (pt.x / d);

    if (n >= nColors)
        n = nColors-1;

    return PALETTEINDEX(n);
}

void NEAR PASCAL PalSizeWindow(HWND hwnd)
{
    RECT    rc;
    int     nColors;
    int     dx, dy, d, nx, ny;

    GetClientRect(hwnd,&rc);

    nColors = GETW(hwnd,nColors);

    d = CalcSize(rc.right, rc.bottom, nColors);

    nx = rc.right / d;
    ny = (nColors+nx-1)/nx;

    SETW(hwnd,d,d);
    SETW(hwnd,nx,nx);

    dx = rc.right  - nx*d;
    dy = rc.bottom - ny*d;

    GetWindowRect(hwnd,&rc);
    rc.right  -= dx;
    rc.bottom -= dy;

    SetWindowPos(hwnd,NULL,0,0,
        rc.right-rc.left,rc.bottom-rc.top,
        SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
}

void NEAR PASCAL PalRect(HWND hwnd, int n, PRECT prc)
{
    int d,nx;

    d  = GETW(hwnd,d);
    nx = GETW(hwnd,nx);

    prc->left   = d*(n%nx);
    prc->top    = d*(n/nx);
    prc->right  = prc->left + d;
    prc->bottom = prc->top + d;
}

void NEAR PASCAL PalInvalidate(HWND hwnd, int n)
{
    RECT rc;

    PalRect(hwnd,n,&rc);
    InvalidateRect(hwnd,&rc,FALSE);
}

void NEAR PASCAL PalPaint(HWND hwnd, HDC hdc)
{
    HPALETTE hpal;
    HBRUSH  hbr, hbrT;
    RECT    rc, rcClip;
    int     nColors;
    int     x, y, d, n, nx, ny;

    GetClientRect(hwnd,&rc);
    GetClipBox(hdc,&rcClip);

    hpal    = GETW(hwnd,hpal);
    nColors = GETW(hwnd,nColors);
    d       = GETW(hwnd,d);
    nx      = GETW(hwnd,nx);

    rcClip.left -= d;
    rcClip.top  -= d;

    SelectPalette(hdc, hpal, FALSE);
    RealizePalette(hdc);

    for (y=d-1; y<=rc.bottom; y+=d)
        PatBlt(hdc,0,y,rc.right,1,BLACKNESS);

    for (x=d-1; x<=rc.right; x+=d)
        PatBlt(hdc,x,0,1,rc.bottom,BLACKNESS);

    n = x = y = 0;

    while (y < rcClip.top)
    {
        y += d;
        n += nx;
    }

    for (; n<nColors; n++)
    {
        if (y > rcClip.bottom)
            break;

        if (x >= rcClip.left && x <= rcClip.right)
        {
            hbr = SelectObject(hdc,CreateSolidBrush(PALETTEINDEX(n)));
            PatBlt(hdc,x,y,d-1,d-1,PATCOPY);
            DeleteObject(SelectObject(hdc,hbr));
        }

        x += d;
        if (x+d>rc.right)
        {
            x = 0;
            y += d;
        }
    }

    if (y < rc.bottom)
    {
        hbr = SelectObject(hdc,CreateHatchBrush(HS_DIAGCROSS,RGB(255,0,0)));
        for (; x<rc.right; x+=d)
            PatBlt(hdc,x,y,d-1,d-1,PATCOPY);
        DeleteObject(SelectObject(hdc,hbr));
    }

    // hilight the foreground color
    PalRect(hwnd, GETW(hwnd,nFg), &rc);
    for (n=0; n<2; n++)
    {
        FrameRect(hdc, &rc, GetStockObject(WHITE_BRUSH));
        InflateRect(&rc,-1,-1);
    }

    // hilight the background color
    PalRect(hwnd, GETW(hwnd,nBg), &rc);
    for (n=0; n<2; n++)
    {
        FrameRect(hdc, &rc, GetStockObject(GRAY_BRUSH));
        InflateRect(&rc,-1,-1);
    }
}

