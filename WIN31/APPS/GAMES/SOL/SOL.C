/***************************************************************************
 *  SOL.C
 *
 *      Main entry point for Klondike Solitaire game.
 *
 ***************************************************************************/

#define WIN31
#include "sol.h"
#include <shellapi.h>

extern int FAR PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon);

VSZASSERT

/* ----- Equates ----- */
#define rgbGreen RGB(0x00,0x80,0x00)
#define rgbWhite RGB(0xff,0xff,0xff)
#define modeNil -1
#define MIN_MARGIN  (dxCrd / 8 + 3)

/* ----- Internal function prototypes ----- */

    BOOL FSolInit(
        HANDLE hinst,
        HANDLE hinstPrev,
        LPSTR lpszCmdLine,
        int sw);

/* ----- Global variables ----- */
    PT ptNil = {0x7fff, 0x7fff};
    char szAppName[OBJSTRINGSMAX];
#ifdef JAPAN
    char szScore[20];
#else
    char szScore[10];
#endif
    FARPROC lpfnTimerProc;
    HWND hwndApp;
    HANDLE hinstApp;
    BOOL fBW;
    HBRUSH hbrTable;
    LONG rgbTable;
    BOOL fIconic = fFalse;
    int dyChar;
    int dxChar;
    int modeFaceDown = modeNil;
    GM *pgmCur = NULL;
    DEL delCrd;
    DEL delScreen;
    RC rcClient;
    int igmCur;         /* the current game #, srand seeded with this */
    int wmCardDraw;     /* window messages for external app drawing */
    HDC hdcCur = NULL;
    int usehdcCur = 0;  /* hdcCur use count */
    X xOrgCur = 0;
    Y yOrgCur = 0;
    char szClass[] = "Solitaire";
    char szOOM[60];
    BOOL fStatusBar = fTrue;
    BOOL fTimedGame = fTrue;
    BOOL fKeepScore = fFalse;
    SMD smd = smdStandard;  /* Score MoDe */
    int ccrdDeal = 3;
    BOOL fOutlineDrag = fFalse;
    BOOL fHalfCards = fFalse;
    char szNull[] = {'\000', '\000'};
    int xCardMargin;
    int iCurrency;      /* International stuff */
    char szCurrency[5];



/*  WinMain
 *      Entry point.
 */

int PASCAL WinMain(
    HANDLE hinst,
    HANDLE hinstPrev,
    LPSTR lpszCmdLine,
    int sw)
{
    MSG msg;
    BOOL FSolInit();
    int _exit();
    HWND hCtlAccel;
    VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL) = NULL;

    /* Handle the case where SOL is already running */
    if (hinstPrev)
    {
        /* Get a copy of the HWND of the previous copy of SOL */
        GetInstanceData(hinstPrev, (PSTR) &hwndApp, sizeof(HWND));

        /* Get the last active window in the other instance */
        hCtlAccel = GetLastActivePopup(hwndApp);

        /* Bring the window to the front */
        SetWindowPos(hwndApp, 0, 0, 0, 0, 0,
            SWP_NOSIZE | SWP_NOMOVE | SWP_SHOWWINDOW);

        /* Restore SOL to normal size if iconic and make it active */
        if (IsIconic(hwndApp))
            ShowWindow(hwndApp, SW_RESTORE);
        else
            SetActiveWindow(hCtlAccel);

        /* Nuke this instance as the old instance is now running */
        return FALSE;
    }

    /* Initialize SOL */
    if (!FSolInit(hinst, hinstPrev, lpszCmdLine, sw))
        return(0);

    if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),
	  "RegisterPenApp"))
	(*lpfnRegisterPenApp)(1, TRUE);

    /* Normal message loop */
    while (GetMessage((LPMSG)&msg, NULL, 0, 0))
    {
        TranslateMessage((LPMSG)&msg);
        DispatchMessage((LPMSG)&msg);
    }

    if (lpfnRegisterPenApp)
	(*lpfnRegisterPenApp)(1, FALSE);

    return (msg.wParam);
}


/*    FSolInit
 *
 *    Main program initialization.
 *
 *    Arguments:
 *        hinst - instance of this task
 *        hinstPrev - previous instance, or NULL if this is the
 *            first instance
 *        lpszCmdLine - command line argument string
 *        sw - show window command
 *
 *    Returns:
 *        fFalse on failure.
 */

BOOL FSolInit(
    HANDLE hinst,
    HANDLE hinstPrev,
    LPSTR lpszCmdLine,
    int sw)
{
    WNDCLASS cls;
    char *pch;
    RECT rc, *prc;
    HDC hdc;
    TEXTMETRIC tm;
    HMENU hmenu;
    HANDLE hcrsArrow;
    BOOL fStartIconic;
    char far *lpch;
    BOOL fOutline;
    char szT[20];
    int bk;
    RECT rect;
    int cdecl srand();
    int cdecl time();
    int cdecl rand();
    WORD FAR PASCAL TimerProc();
    long FAR PASCAL SolWndProc();
    long FAR PASCAL BackPushProc();
    BOOL cdtInit();
    void ChangeBack();
    void GetIniFlags();

    hinstApp = hinst;

    /* create stock objects */
    CchString(szOOM, idsOOM);
    if(!cdtInit((int FAR *)&dxCrd, (int FAR *)&dyCrd))
        goto OOMError;
    hcrsArrow = LoadCursor(NULL, IDC_ARROW);
    hdc = GetDC(NULL);
    if(hdc == NULL)
    {
OOMError:
        OOM();
        return fFalse;
    }
        
    GetTextMetrics(hdc, (LPTEXTMETRIC)&tm);
    dyChar = tm.tmHeight;
    dxChar = tm.tmMaxCharWidth;
    if (GetDeviceCaps(hdc, NUMCOLORS) == 2)
        fBW = fTrue;

    /* BUG:  if HORZRES not big enough, have to call cdtDrawExt & shrink dxCrd */
    /* BUG:  Need to check VERTRES and divide dxCrd by 2 (esp w/ lores ega) */
    dxScreen = GetDeviceCaps(hdc, HORZRES);
    dyScreen = GetDeviceCaps(hdc, VERTRES);
    if(fHalfCards = dyScreen < 300)    
        dyCrd /= 2;
    ReleaseDC(NULL, hdc);
    rgbTable = fBW ? rgbWhite : rgbGreen;
    hbrTable = CreateSolidBrush(rgbTable);

    srand((WORD) time(NULL));

    /* load strings */
    CchString(szAppName, idsAppName);
    CchString(szScore, idsScore);

    CchString(szT, idsCardDraw);
    wmCardDraw = RegisterWindowMessage(szT);

    /* scan cmd line to see if should come up iconic */
    /* this may be unnecessary with win3.0 (function may be provided to */
    /* do it automatically */

    fStartIconic = fFalse;
    for(lpch = lpszCmdLine; *lpch != '\000'; lpch++)
    {
        if(*lpch == '/' && *(lpch+1) == 'I')
        {
            fStartIconic = fTrue;
            break;
        }
    }

    /* Register window class */
    if (hinstPrev == NULL)
    {
        cls.style = CS_BYTEALIGNWINDOW | CS_DBLCLKS,
        cls.lpfnWndProc = SolWndProc;
        cls.cbClsExtra = cls.cbWndExtra = 0;
        cls.hInstance = hinstApp;
        cls.hIcon = LoadIcon(hinstApp, "Sol"); 
        cls.hCursor = hcrsArrow;
        cls.hbrBackground = hbrTable;
        cls.lpszMenuName = MAKEINTRESOURCE(idmSol);
        cls.lpszClassName = (LPSTR)szClass;
        if (!RegisterClass((LPWNDCLASS)&cls))
            goto OOMError;
    }

    /* Determine the proper starting size for the window */

    /* Card margin is just a little bigger than 1/8 of a card */
    xCardMargin = MIN_MARGIN;

    /* We need 7 card widths and 8 margins */
    rect.right = dxCrd * 7 + 8 * xCardMargin;

    /* Compute the window size we need for a client area this big */
    rect.bottom = dyCrd * 4;
    rect.left = rect.top = 0;
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, TRUE);
    rect.right -= rect.left;
    rect.bottom -= rect.top;

    /* Make sure it's not too big */
    if (rect.bottom > dyScreen)
        rect.bottom = dyScreen;

    /* Create the window */
    if (!CreateWindow((LPSTR)szClass, (LPSTR)szAppName,
        fStartIconic ? WS_OVERLAPPEDWINDOW | WS_MINIMIZE | WS_CLIPCHILDREN :
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, 0, rect.right, rect.bottom,
        (HWND)NULL, (HMENU)NULL, hinstApp, (LPSTR)NULL))
        goto OOMError;


    GetIniFlags(&fOutline);

    if((lpfnTimerProc = MakeProcInstance((FARPROC) TimerProc, hinst)) == NULL)
        return fFalse;

    if(SetTimer(hwndApp, 666, 250, lpfnTimerProc) == NULL)
        goto OOMError;

    FInitGm();
    FSetDrag(fOutline);


    ShowWindow(hwndApp, sw);
    UpdateWindow(hwndApp);

    FRegisterStat(hinstPrev == NULL);
    if(fStatusBar)
        FCreateStat();

    Assert(pgmCur != NULL);
    if(sw != SW_SHOWMINNOACTIVE && sw != SW_MINIMIZE)
        PostMessage(hwndApp, WM_COMMAND, idsInitiate, 0L); 
    return(fTrue);
}



void DoPaint(HWND hwnd)
    {
    PAINTSTRUCT paint;
    extern GM *pgmCur;

    BeginPaint(hwnd, (LPPAINTSTRUCT) &paint);
    if(pgmCur)
        SendGmMsg(pgmCur, msggPaint, (int) &paint, 0); 
    EndPaint(hwnd, (LPPAINTSTRUCT) &paint);
    }

/*    SolWndProc
 *
 *    Window procedure for main Sol window.
 *
 *    Arguments:
 *        hwnd - window handle receiving the message - should 
 *            be hwndSol
 *        wm - window message
 *        wParam, lParam - more info as required by wm
 *
 *    Returns:
 *        depends on the message
 */
long FAR PASCAL SolWndProc(HWND hwnd, int wm, int wParam, long lParam)
    {
    HMENU hmenu;
    PT pt;
    int msgg;
    extern GM *pgmCur;
    extern HWND hwndStat;
    void NewGame();
    void PrintCardMacs();
    void DoBacks();
    void DdeInitiate();
    void DdeRequest();
    void DdePoke();
    void SetTitle();
    void DoHelp();
    void Fonts();
    void StatString();
    void DoOptions();
    BOOL FSetGameNo();
    int cdecl srand();
    BOOL FAR PASCAL cdtDraw();


    switch (wm)
        {
    default:
        if(wm == wmCardDraw)
            {
            switch(wParam)
                {
            case drwInit:
                return MAKELONG(dxCrd, dyCrd);
            
            case drwDrawCard:
#define lpcddr ((CDDR far *)lParam)
                return cdtDraw(lpcddr->hdc, lpcddr->x, lpcddr->y, lpcddr->cd, lpcddr->mode, lpcddr->rgbBgnd);
#undef lpcddr

            case drwClose:
                PostMessage(hwndApp, WM_SYSCOMMAND, SC_CLOSE, 0L);
                return fTrue;
                }
            }
        break;
    case WM_CREATE:
        hwndApp = hwnd;
        break;

    case WM_DESTROY:
        KillTimer(hwndApp, 666);
        FreeProcInstance(lpfnTimerProc);
        SendGmMsg(pgmCur, msggEnd, 0, 0);
        FSetDrag(fTrue);        // Free up screen bitmaps if we made em
        cdtTerm();
/* Already taken care of by system when window destroyed */
/* 15 December 1991                Clark Cyr             */
#if 0
        DeleteObject(hbrTable);
#endif
        PostQuitMessage(0);
        break;

    case WM_CLOSE:
    {
        char sz[100];
        CchString(sz, idsHelpFile);

        WinHelp(hwndApp, (LPSTR)sz, HELP_QUIT, 0);
        break;
    }

    case WM_ACTIVATE:
        if(wParam)
            DoPaint(hwnd);
        break;

    case WM_KILLFOCUS:
        if(pgmCur->fButtonDown)
            SendGmMsg(pgmCur, msggMouseUp, NULL, fTrue);
        /* Fall through. */
    case WM_SETFOCUS:
        ShowCursor(wm == WM_SETFOCUS);
        break;


    case WM_SIZE:
    {
        int nNewMargin;
        int nMinMargin;

        fIconic = IsIconic(hwnd);
        GetClientRect(hwnd, (LPRECT) &rcClient);

        /* Compute the new margin size if any and if necessary, redraw */
        nNewMargin = ((short)lParam - 7 * (short)dxCrd) / 8;
        nMinMargin = MIN_MARGIN;
        if (nNewMargin < nMinMargin && xCardMargin != nMinMargin)
            nNewMargin = nMinMargin;
        if (nNewMargin >= nMinMargin)
        {
            xCardMargin = nNewMargin;
            PositionCols();
            InvalidateRect(hwnd, NULL, TRUE);
        }

        /* Code always falls through here */
    }

    case WM_MOVE:
        StatMove();
        break;


    case WM_MENUSELECT:
/* Cases to clear the status line:
 *  wParam == 0       Menubreak bar selected, never a valid ID for anything
 *  lParam == 0xFFFF  Esc hit or mouse clicked outside menu
 *  MF_POPUP          Messages only exist for menu items, not popups
 *  MF_SYSMENU        No messages exist for the system menu
 *  MF_SEPARATOR      Menu separator, in case wParam changes for separators
 *
 * The reason the status line is cleared instead of simply ignoring the
 * WM_MENUSELECT message is that these messages can only be sent when
 * a menuitem deserving a status line is no longer selected, thus the
 * line should be cleared.  27 October 1991    Clark Cyr
 */

        if (!wParam || (lParam == 0x0000FFFF) ||
                     (LOWORD(lParam) & (MF_SYSMENU | MF_POPUP | MF_SEPARATOR)))
          {
            wParam = idsNil;
            lParam = 0L;
          }
        StatString(wParam);
        break;
            
    case WM_KEYDOWN:
        Assert(pgmCur);
        SendGmMsg(pgmCur, msggKeyHit, wParam, 0);
        break;

    case WM_LBUTTONDOWN:
        SetCapture(hwnd);
        if(pgmCur->fButtonDown)
            break;
        msgg = msggMouseDown;
        goto DoMouse;

    case WM_LBUTTONDBLCLK:
        msgg = msggMouseDblClk;
        if(pgmCur->fButtonDown)
            break;
        goto DoMouse;

    case WM_LBUTTONUP:
        ReleaseCapture();
        msgg = msggMouseUp;
        if(!pgmCur->fButtonDown)
            break;
        goto DoMouse;

    case WM_MOUSEMOVE:
        msgg = msggMouseMove;
        if(!pgmCur->fButtonDown)
            break;
DoMouse:
        pt = *(PT *)&lParam;
        SendGmMsg(pgmCur, msgg, (int) &pt, 0);
        break;


    case WM_COMMAND:
        switch (wParam)
        {
        /* Game menu */
        case idsInitiate:
            NewGame(fTrue, fFalse);
            break;

        case idsUndo:
            Assert(pgmCur);
            SendGmMsg(pgmCur, msggUndo, 0, 0);
            break;

        case idsBacks:
            DoBacks();
            break;

        case idsOptions:
            DoOptions();
            break;

        case idsExit:
            PostMessage(hwnd, WM_SYSCOMMAND, SC_CLOSE, 0L);
            break;

        /* Help Menu */
        case idsHelpIndex:
        case idsHelpSearch:
        case idsHelpUsing:
            DoHelp(wParam);
            break;

        case idsAbout:
        {
            char szExtraInfo[100];
            LoadString(hinstApp, idsExtraInfo, szExtraInfo, 100);
            ShellAbout(hwnd, szAppName, szExtraInfo, LoadIcon(hinstApp, "Sol"));
            break;
        }
        default:
            break;
        }
        break;

    case WM_INITMENU:
        hmenu = GetMenu(hwnd);
        Assert(pgmCur);
        EnableMenuItem(hmenu, idsUndo, 
            pgmCur->udr.fAvail && !FSelOfGm(pgmCur) ? MF_ENABLED : MF_DISABLED|MF_GRAYED);
        EnableMenuItem(hmenu, idsInitiate, FSelOfGm(pgmCur) ? MF_DISABLED|MF_GRAYED : MF_ENABLED);
        EnableMenuItem(hmenu, idsBacks,    FSelOfGm(pgmCur) ? MF_DISABLED|MF_GRAYED : MF_ENABLED);
        EnableMenuItem(hmenu, idsAbout,    FSelOfGm(pgmCur) ? MF_DISABLED|MF_GRAYED : MF_ENABLED);
        break;

    case WM_PAINT:
        if(!fIconic)
            {
            DoPaint(hwnd);
            return(0L);
            }
        break;
        }

    return(DefWindowProc(hwnd, wm, wParam, lParam));
    }



HDC HdcSet(HDC hdc, X xOrg, Y yOrg)
    {
    HDC hdcT = hdcCur;
    hdcCur = hdc;
    xOrgCur = xOrg;
    yOrgCur = yOrg;
    return hdcT;
    }



BOOL FGetHdc(void)
    {
    HDC hdc;

    Assert(hwndApp);
    if(hdcCur != NULL)
        {
        usehdcCur++;
        return fTrue;
        }

    hdc = GetDC(hwndApp);
    if(hdc == NULL)
        return fFalse;
    HdcSet(hdc, 0, 0);
    usehdcCur = 1;
    return fTrue;
    }


void ReleaseHdc()
    {
    if(hdcCur == NULL)
        return;
    if(--usehdcCur == 0)
        {
        ReleaseDC(hwndApp, hdcCur);
        hdcCur = NULL;
        }
    }


WORD FAR PASCAL TimerProc(HWND hwnd, int wm, int id, DWORD dwTime)
    {
    extern GM *pgmCur;

    if(pgmCur != NULL)
        SendGmMsg(pgmCur, msggTimer, NULL, NULL);
    return fTrue;
    }





void ChangeBack(int mode)
    {
    extern HWND hwndApp;
    extern int modeFaceDown;

    if(mode == modeFaceDown)
        return;
    modeFaceDown = mode;
    InvalidateRect(hwndApp, NULL, fTrue);
    }


void NewGame(BOOL fNewSeed, BOOL fZeroScore)
    {
    extern GM *pgmCur;

    if(fNewSeed)
        srand( igmCur = ((WORD) time(NULL)) & 0x7fff);
        
    SendGmMsg(pgmCur, msggDeal, fZeroScore, 0);
    }



void DoHelp(int idContext)
    {
    char sz[100];
    BOOL fResult;
    CchString(sz, idsHelpFile);
    switch(idContext)
      {
        case idsHelpUsing:
          fResult = WinHelp(hwndApp, (LPSTR)NULL, HELP_HELPONHELP, (DWORD)0);
          break;
        case idsHelpIndex:
          fResult = WinHelp(hwndApp, sz, HELP_INDEX, (DWORD)0);
          break;
        case idsHelpSearch:
          fResult = WinHelp(hwndApp, sz, HELP_PARTIALKEY, (DWORD)(LPSTR)"");
          break;
      }
    if(!fResult)
        ErrorIds(idsNoHelp);
    }


void GetIniFlags(BOOL *pfOutline)
    {
    char szBmp[128];
    INI ini;
    int mode;
    extern char szAppIniKey[];

    ini.w = 0;
    ini.grbit.fStatusBar = fStatusBar;
    ini.grbit.fTimedGame = fTimedGame;
    ini.grbit.fOutlineDrag = fOutlineDrag;
    ini.grbit.fDrawThree = ccrdDeal == 3;
    ini.grbit.fKeepScore = fKeepScore;
    ini.grbit.fSMD = 0;

    ini.w = GetIniInt(idsAppIniKey, idsOpts, ini.w); 

    fStatusBar = ini.grbit.fStatusBar;
    fTimedGame = ini.grbit.fTimedGame;
    *pfOutline = ini.grbit.fOutlineDrag;
    ccrdDeal = ini.grbit.fDrawThree ? 3 : 1;
    fKeepScore = ini.grbit.fKeepScore;
    switch(ini.grbit.fSMD)
        {
    default:
        smd = smdStandard;
        break;
    case 1:
        smd = smdVegas;
        break;
    case 2:
        smd = smdNone;
        break;
        }

    mode = GetIniInt(idsAppIniKey, idsBack, rand() % cIDFACEDOWN) + IDFACEDOWNFIRST-1;
    ChangeBack(PegRange(mode, IDFACEDOWNFIRST, IDFACEDOWN12));
    iCurrency = GetIniInt(idsIntl, idsiCurrency, 0);
    FGetIniString(idsIntl, idssCurrency, szCurrency, "$", sizeof(szCurrency));
    }
    

void WriteIniFlags(int wif)
    {
    char szIni[128];
    INI ini;
    extern char szAppName[];

    if(wif & wifOpts)
        {
        ini.w = 0;
        ini.grbit.fStatusBar = fStatusBar;
        ini.grbit.fTimedGame = fTimedGame;
        ini.grbit.fOutlineDrag = fOutlineDrag;
        ini.grbit.fDrawThree = ccrdDeal == 3;
        ini.grbit.fKeepScore = fKeepScore;
        switch(smd)
            {
        default:
            Assert(fFalse);
            break;
        case smdStandard:
            ini.grbit.fSMD = 0;
            break;
        case smdVegas:
            ini.grbit.fSMD = 1;
            break;
        case smdNone:
            ini.grbit.fSMD = 2;
            break;
            }
    
        FWriteIniInt(idsAppIniKey, idsOpts, ini.w);
        }
    if(wif & wifBack)
        FWriteIniInt(idsAppIniKey, idsBack, modeFaceDown-IDFACEDOWNFIRST+1);
    }
