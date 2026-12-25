#include "sol.h"
VSZASSERT

#define dxBord 3
#define dyBord 3

BOOL FAR PASCAL OptionsDlgProc(HANDLE hdlg, int wm, int wParam, long lParam)
{
    BOOL fNewGame;
    char sz[128];
    static int ccrdDealNew;
    static SMD smdNew;

    extern int ccrdDeal;
    extern SMD smd;
    extern BOOL fStatusBar;
    extern BOOL fTimedGame;
    extern BOOL fOutlineDrag;
    extern BOOL fKeepScore;
    extern GM *pgmCur;
    BOOL FCreateStat();
    BOOL FDestroyStat();
    void NewGame();
    void WriteIniFlags();

    switch(wm)
    {
    default:
        return fFalse;

    case WM_INITDIALOG:
        CheckRadioButton(hdlg, ideScoreStandard, ideScoreNone, smdNew = smd);
        ccrdDealNew = ccrdDeal;        
        CheckRadioButton(hdlg, ideDrawOne, ideDrawThree, ccrdDeal == 1 ? ideDrawOne : ideDrawThree);
        CheckDlgButton(hdlg, ideStatusBar, fStatusBar);
        CheckDlgButton(hdlg, ideTimedGame, fTimedGame);
        CheckDlgButton(hdlg, ideOutlineDrag, fOutlineDrag);
        CheckDlgButton(hdlg, ideKeepScore, fKeepScore);
        EnableWindow(GetDlgItem(hdlg, ideKeepScore), smd == smdVegas);
        break;
    case WM_COMMAND:
        switch(wParam)
        {
        default:
            return fFalse;
        case ideDrawOne:
        case ideDrawThree:
            ccrdDealNew = wParam == ideDrawOne ? 1 : 3;
            CheckRadioButton(hdlg, ideDrawOne, ideDrawThree, wParam);
            break;
        case ideScoreStandard:
        case ideScoreVegas:
        case ideScoreNone:
            smdNew = wParam;
            CheckRadioButton(hdlg, ideScoreStandard, ideScoreNone, wParam);
            EnableWindow(GetDlgItem(hdlg, ideKeepScore), smdNew == smdVegas);
            break;
        case IDOK:
            fNewGame = fFalse;
            if(IsDlgButtonChecked(hdlg, ideStatusBar) != fStatusBar)
            {
                if(fStatusBar ^= 1)
                    FCreateStat();
                else
                    FDestroyStat();
            }
            if(ccrdDealNew != ccrdDeal)
            {
                ccrdDeal = ccrdDealNew;
                FInitGm();
                PositionCols();
                fNewGame = fTrue;
            }
            if(IsDlgButtonChecked(hdlg, ideTimedGame) != fTimedGame)
            {
                fTimedGame ^= 1;
                fNewGame = fTrue;
            }
            if(smd != smdNew)
            {
                smd = smdNew;
                fNewGame = fTrue;
            }
            if(IsDlgButtonChecked(hdlg, ideOutlineDrag) != fOutlineDrag)
                FSetDrag(fOutlineDrag^1);

            fKeepScore = IsDlgButtonChecked(hdlg, ideKeepScore);

            WriteIniFlags(wifOpts|wifBitmap);

        /* fall thru */            
        case IDCANCEL:
            EndDialog(hdlg, wParam == IDOK && fNewGame);
            break;
        }
        break;
    }
    return fTrue;
}



void DoOptions()
{
    FARPROC lpprocOptions;
    BOOL fNewGame;
    extern HANDLE hinstApp;
    extern HWND hwndApp;

    lpprocOptions = MakeProcInstance( (FARPROC)OptionsDlgProc, hinstApp);
    if(fNewGame = DialogBox(hinstApp, MAKEINTRESOURCE(iddOptions), hwndApp, lpprocOptions))
    NewGame(fTrue, fTrue);
    FreeProcInstance(lpprocOptions);
}

BOOL FDrawFocus(HDC hdc, RC *prc, BOOL fFocus)
{
    HBRUSH hbr;
    RC rc;
    hbr = CreateSolidBrush(GetSysColor(fFocus ? COLOR_HIGHLIGHT : COLOR_WINDOW));
    if(hbr == NULL)
        return fFalse;
    rc = *prc;
    FrameRect(hdc, (LPRECT) &rc, hbr); 
    InflateRect((LPRECT) &rc, -1, -1);
    FrameRect(hdc, (LPRECT) &rc, hbr); 
    DeleteObject(hbr);
    return fTrue;
}

BOOL FAR PASCAL BackDlgProc(HANDLE hdlg, int wm, int wParam, long lParam)
{
    static int modeNew;
    int iback;
    void ChangeBack();
    extern int modeFaceDown;
    extern FARPROC lpprocButton;
    extern FARPROC lpprocBackPush;
    long FAR PASCAL BackPushProc();
    extern HANDLE hinstApp;
    MEASUREITEMSTRUCT far *lpmi;
    DRAWITEMSTRUCT far *lpdi;
    HBRUSH hbr;
    RC rc, rcCrd;
    HDC hdc;
    int cdtDrawExt();
    int i;

    switch(wm)
    {
    case WM_INITDIALOG:
        modeNew = modeFaceDown;
        SetFocus(GetDlgItem(hdlg, modeFaceDown));
        return fFalse;

    case WM_COMMAND:
            if (HIWORD(lParam)==BN_CLICKED)
            if(wParam >= IDFACEDOWNFIRST && wParam <= IDFACEDOWN12)
                {
                 modeNew = wParam;
                    break;
                }
            if (HIWORD(lParam)==BN_DOUBLECLICKED)
            if(wParam >= IDFACEDOWNFIRST && wParam <= IDFACEDOWN12)
                    wParam=IDOK;
                    // slimy fall through hack of doom (no dupe code or goto)
        switch(wParam)
        {
            case IDOK:
                ChangeBack(modeNew);
                WriteIniFlags(wifBack);
                // fall thru

            case IDCANCEL:
                EndDialog(hdlg, 0);
                break;
        }
        break;

    case WM_MEASUREITEM:
        lpmi = (MEASUREITEMSTRUCT far *)lParam;
        lpmi->CtlType = ODT_BUTTON;
        lpmi->itemWidth = 32;
        lpmi->itemHeight = 54;
        break;

    case WM_DRAWITEM:
        lpdi = (DRAWITEMSTRUCT far *)lParam;

        CopyRect((LPRECT) &rc, &lpdi->rcItem);
        rcCrd = rc;
        InflateRect((LPRECT) &rcCrd, -dxBord, -dyBord);
        hdc = lpdi->hDC;

        if (lpdi->itemAction == ODA_DRAWENTIRE)
        {
            cdtDrawExt(hdc, rcCrd.xLeft, rcCrd.yTop,
            rcCrd.xRight-rcCrd.xLeft, rcCrd.yBot-rcCrd.yTop,
            lpdi->CtlID, FACEDOWN, 0L);
            FDrawFocus(hdc, &rc, lpdi->itemState & ODS_FOCUS);
            break;
        }
        if (lpdi->itemAction == ODA_SELECT)
            InvertRect(hdc, (LPRECT)&rcCrd);

        if (lpdi->itemAction == ODA_FOCUS)
        {
        if (lpdi->itemState & ODS_FOCUS);
             modeNew = lpdi->CtlID;

            FDrawFocus(hdc, &rc, lpdi->itemState & ODS_FOCUS);
        }

        break;

    default:
        return fFalse;
    }
    return fTrue;
}



long FAR PASCAL BackPushProc(HWND hwnd, int wm, int wParam, long lParam)
{
    return 0L;
}



void DoBacks()
{
    FARPROC lpprocBacks;
    extern HANDLE hinstApp;
    extern HWND hwndApp;

    lpprocBacks = MakeProcInstance( (FARPROC)BackDlgProc, hinstApp);
    DialogBox(hinstApp, MAKEINTRESOURCE(iddBacks), hwndApp, lpprocBacks);
    FreeProcInstance(lpprocBacks);
}


