#include "sol.h"
VSZASSERT

#define dyStatMarg 1
#define dxStatMarg 4

char szStatClass[] = "Stat";

HWND hwndStat = NULL;
int dyStat;


BOOL FRegisterStat(BOOL fFirstInst)
    {
    WNDCLASS cls;
    RC rc;
    long FAR PASCAL StatWndProc();
    extern HANDLE hinstApp;
    extern int dyChar;

    /* ?? can I use static class? */
    if(fFirstInst)
        {
        cls.style = 0,
        cls.lpfnWndProc = StatWndProc;
        cls.cbClsExtra = cls.cbWndExtra = 0;
        cls.hInstance = hinstApp;
        cls.hIcon = NULL;
        cls.hCursor = LoadCursor(NULL, IDC_ARROW);
        cls.hbrBackground = GetStockObject(WHITE_BRUSH);
        cls.lpszMenuName = NULL;
        cls.lpszClassName = (LPSTR)szStatClass;
        if (!RegisterClass((LPWNDCLASS)&cls))
            return(fFalse);
        }
    return fTrue;
    }


BOOL FCreateStat()
    {
    RC rc;
    extern int dyChar;

    dyStat = dyChar+2*dyStatMarg;
    GetClientRect(hwndApp, (LPRECT) &rc);    
    hwndStat = CreateWindow((LPSTR) szStatClass, "", 
        WS_BORDER|WS_CHILD|CS_HREDRAW|CS_VREDRAW,
        rc.xLeft-1, rc.yBot-dyStat+1, rc.xRight-rc.xLeft+2, dyStat, hwndApp,
        NULL, hinstApp, NULL);


    ShowWindow(hwndStat, SW_SHOWNOACTIVATE);
    UpdateWindow(hwndStat);
    return fTrue;
    }        



BOOL FDestroyStat()
    {
    if(hwndStat)
        {
        DestroyWindow(hwndStat);
        hwndStat = NULL;
        }
    return fTrue;
    }


long FAR PASCAL StatWndProc(HWND hwnd, unsigned wm, WORD wParam, LONG lParam)
    {
    PAINTSTRUCT paint;
    RC rc;
    HDC hdc;
    void StatRender();

    switch(wm)
        {
    case WM_PAINT:
        BeginPaint(hwnd, (LPPAINTSTRUCT) &paint);
        hdc = HdcSet(paint.hdc, 0, 0);
        StatRender();
        HdcSet(hdc, 0, 0);
        EndPaint(hwnd, (LPPAINTSTRUCT) &paint);
        return(0L);
        }

    return(DefWindowProc(hwnd, wm, wParam, lParam));
    }


void StatRender()
    {
    char *pch;
    char sz[50];
    char szT[20];
    int ich;
    RC rc;
    extern GM *pgmCur;
    extern char szScore[];
    extern int smd;
    extern BOOL fTimedGame;

    if(pgmCur != NULL && hwndStat != NULL)
        {
        GetClientRect(hwndStat, (LPRECT) &rc);
        rc.xRight -= dxStatMarg;
        SendGmMsg(pgmCur, msggDrawStatus, (int) &rc, 0);
        }
    }


void StatUpdate()
    {
    HDC hdc;
    HDC hdcSav;

    if(hwndStat == NULL)
        return;
    if((hdc = GetDC(hwndStat)) != NULL)
        {
        hdcSav = HdcSet(hdc, 0, 0);
        StatRender();
        HdcSet(hdcSav, 0, 0);
        ReleaseDC(hwndStat, hdc);
        }
    }


void StatMove()
    {
    RC rc;

    if(hwndStat != NULL)
        {
        GetClientRect(hwndApp, (LPRECT) &rc);
        MoveWindow(hwndStat, rc.xLeft-1, rc.yBot-dyStat+1, rc.xRight-rc.xLeft+2, dyStat, fTrue);
        InvalidateRect(hwndStat, NULL, fTrue);
        }
    }


void StatStringSz(char *sz)
    {
    HDC hdc, hdcSav;
    RC rc;

    if(hwndStat == NULL)
        return;
    hdc = GetDC(hwndStat);
    if(hdc == NULL)
        return;
    hdcSav =    HdcSet(hdc, 0, 0);
    GetClientRect(hwndStat, (LPRECT) &rc);
    PatBlt(hdcCur, rc.xLeft, rc.yTop, rc.xRight-rc.xLeft, rc.yBot-rc.yTop, PATCOPY);
    TextOut(hdcCur, dxStatMarg, 0, sz, CchSzLen(sz));
    StatRender();
    HdcSet(hdcSav, 0, 0);
    ReleaseDC(hwndStat, hdc);
    }    


void StatString(int ids)
    {
    char sz[60];

    if(ids != idsNil)
        CchString(sz, ids);
    else
        sz[0] = '\000';

    StatStringSz(sz);
    }
