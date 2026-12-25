/**************************************************************************
 *  FONTDLG.C
 *
 *      Fixed font dialog selection code.  Routines to handle reading
 *      INI file information are tacked to the end of this module.
 *
 **************************************************************************/

#define WIN31
#include <windows.h>
#include "fontdlg.h"

/* ----- Equates ----- */
#define MAX_ALT_FONTS       6
#define TABLE_START         20
#define TABLE_INC           10
#define FONT_CANCEL         0xffff
#define IDC_PREVIEWWINDOW   500
#define IDC_FONTWINDOW      501
#define PREVIEW_BORDER      1

/* INIINFO flags */
#define I_SAVESETTINGS      1

/* ----- Macros ----- */
#define HANDLEOF(a) ((HANDLE)SELECTOROF((DWORD)(a)))

/* ----- Status flags (from STATUSFL.INC) ----- */
#define STATUS_DIALOG           (1 << 11)
#define STATUS_HASCALLEDGRB     (1 << 15)

/* ----- String ID from MENU.H ----- */
#define msgNoMemFontList 0x000F

/* ----- PIF W386 bits from STATUSFL.INC ----- */
#define fNewFullScr     0x08

/* ----- Types ----- */
typedef signed short int SHORT;

typedef struct tagGRABFONT
{
    HANDLE hFont;
    WORD wHeight;
    WORD wWidth;
} GRABFONT;
typedef GRABFONT* PGRABFONT;

typedef struct tagGRABINFO
{
    GRABFONT Fonts[MAX_ALT_FONTS + 1];
} GRABINFO;
typedef GRABINFO* PGRABINFO;

#define INI_WORDS       \
    ((sizeof (WINDOWPLACEMENT) / 2 + ((sizeof (WINDOWPLACEMENT)) & 1)) + 5)

typedef struct tagINIINFO
{
    WORD wFlags;        /* This order is the same as written to file */
    WORD wFontWidth;    /* We assume that if zero width, nothing to init */
    WORD wFontHeight;
    WORD wWinWidth;
    WORD wWinHeight;
    WINDOWPLACEMENT WinPlace;    /* If normalposition.left & right are zero */
    BYTE szInvokedName[128 + 1]; /*   no position to restore */
} INIINFO;

/* ----- Prototypes ----- */
#define EXPORT _far _pascal

    BOOL PASCAL FontListCreate(
        HWND hwndList);

    void PASCAL PreviewUpdate(
        HWND hwndList);

    LPLOGFONT PASCAL FontFind(
        char* pFaceName);

    void PASCAL CopyFontTable(
        GRABINFO* pGrabInfoSrc,
        GRABINFO* pGrabInfoDest);

    BOOL PASCAL IsOriginalFont(
        HFONT hFont);

    void PASCAL InsertFont(
        HFONT hNewFont,
        WORD wWidth,
        WORD wHeight);

    BOOL EXPORT FontDlgProc(
        HWND hDlg,
        WORD wMsg,
        WORD wParam,
        LONG lParam);

    WORD PASCAL GetFont(
        HWND hDlg);

    void PASCAL ChangeFont(
        WORD wOffset);

    LONG EXPORT PreviewWndProc(
        HWND hwnd,
        WORD wMessage,
        WORD wParam,
        LONG lParam);

    LONG EXPORT FontPreviewWndProc(
        HWND hwnd,
        WORD wMessage,
        WORD wParam,
        LONG lParam);

    int EXPORT FontEnum(
        LPLOGFONT lpLogFont,
        LPTEXTMETRIC lpTextMetric,
        int nFontType,
        LPSTR lpData);

    void PASCAL PreviewPaint(
        PAINTSTRUCT* pPS,
        HWND hDlg,
        HWND hwnd);

    void PASCAL PreviewInit(
        HWND hDlg);

    void PASCAL AspectPoint(
        RECT* rectPreview,
        POINT* pt);

    SHORT PASCAL AspectScale(
        SHORT n1,
        SHORT n2,
        SHORT m);

    WORD PASCAL GetINIWords(
        LPSTR lpKey,
        WORD* pWords,
        WORD wMax);

    void PASCAL WindowInit(void);

    WORD PASCAL WindowState(void);

    WORD PASCAL AtoW(
        char* pstr);

    WORD PASCAL WriteINIWords(
        LPSTR lpKey,
        WORD* pWords,
        WORD wMax);

    void PASCAL StructCopy(
        void FAR* lpSrc,
        void FAR* lpDest,
        WORD wLen);

/* ----- Globals ----- */
    LPLOGFONT PASCAL lpFontTable;
    WORD PASCAL wNumFonts;
    WORD PASCAL wTableAllocated;
    SHORT PASCAL xChar;
    SHORT PASCAL yChar;
    SHORT PASCAL xScreen;
    SHORT PASCAL yScreen;
    char PASCAL szPreviewClass[] = "WOAWinPreview";
    char PASCAL szFontClass[] = "WOAFontPreview";
    HFONT PASCAL hFontPreview;
    INIINFO PASCAL IniInfo;
    BYTE PASCAL szWoaIni[] = "DOSAPP.INI";
    BYTE PASCAL szSection[] = "DOS Applications";
    BYTE PASCAL szDefault[] = "Default";
    BYTE PASCAL szSysIni[] = "SYSTEM.INI";
    BYTE PASCAL szNonWinApp[] = "NonWindowsApp";
    BYTE PASCAL sz386Enh[] = "386Enh";
    BYTE PASCAL szDisable[] = "DisablePositionSave";
    BYTE PASCAL szWOAFont[] = "WOAFont";
    BYTE PASCAL szFaceName[] = "Terminal";
    BYTE PASCAL szPreviewText[] = \
        "C:\\WIN31> dir\n" \
        "Directory of C:\\WIN31\n" \
        "SYSTEM       <DIR>     03-01-92   3:10a\n" \
        "WIN      COM     26926 03-01-92   3:10a\n" \
        "BEAR     EXE     46080 03-01-92   3:10a\n" \
        "SETUP    EXE    337232 03-01-92   3:10a\n" \
        "TUTOR    EXE     46080 03-01-92   3:10a\n" \
        "WIN      INI      7005 03-01-92   3:10a\n";

/* ----- Externs from other places in VMDOSAPP ----- */
    extern WORD PASCAL TitleAdjust;
    extern WORD PASCAL pCharWidth;
    extern WORD PASCAL pCharHeight;
    extern BYTE PASCAL gmode;
    extern WORD PASCAL FullScrWidth;
    extern WORD PASCAL FullScrHeight;
    extern WORD PASCAL XMaxCol;
    extern WORD PASCAL YMaxLine;
    extern HANDLE PASCAL hInst;
    extern HWND PASCAL hTTYWnd;
    extern GRABINFO PASCAL hFont;
    extern GRABINFO PASCAL OriginalFonts;
    extern DWORD PASCAL StatusFlags;
    extern DWORD PASCAL StatusFlags2;
    extern BYTE PASCAL pifW386Flags;
    extern BYTE PASCAL pifTitle;

/* ----- External VMDOSAPP functions -------- */
    void FAR PASCAL ChangeFontOfDosApp(void);

    void FAR PASCAL AssignKeyBrd(void);

    void NEAR PASCAL ComputeMax(void);

/*  FontDlgInit
 *      On the first instance of VMDOSAPP, retains a copy of the original
 *      font table which includes hFont's and dimensions of the fonts.
 *      On successive instances, we just copy this table back to the
 *      active font table to give the default font each time a dos box
 *      is opened.
 */

void FAR PASCAL FontDlgInit(
    HANDLE hPrevInst)
{
    WNDCLASS wndclass;
    HANDLE hUser;
    BYTE szBuffer[128];

    /* Get some static values */
    xScreen = GetSystemMetrics(SM_CXSCREEN);
    yScreen = GetSystemMetrics(SM_CYSCREEN);

    /* If first instance, save the current fonts as the original fonts */
    if (!hPrevInst)
    {
        CopyFontTable(&hFont, &OriginalFonts);

        /* Set up our preview window class only in the first instance */
        wndclass.style = 0L;
        wndclass.lpfnWndProc = (WNDPROC)PreviewWndProc;
        wndclass.cbClsExtra = 0;
        wndclass.cbWndExtra = 4;
        wndclass.hInstance = hInst;
        wndclass.hIcon = NULL;
        wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
        wndclass.hbrBackground = (HBRUSH) (COLOR_BACKGROUND + 1);
        wndclass.lpszMenuName = NULL;
        wndclass.lpszClassName = szPreviewClass;
        RegisterClass(&wndclass);

        /* Set up our font preview window class only in the first instance */
        wndclass.style = 0L;
        wndclass.lpfnWndProc = (WNDPROC)FontPreviewWndProc;
        wndclass.cbClsExtra = 0;
        wndclass.cbWndExtra = 4;
        wndclass.hInstance = hInst;
        wndclass.hIcon = NULL;
        wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
        wndclass.hbrBackground = GetStockObject(BLACK_BRUSH);
        wndclass.lpszMenuName = NULL;
        wndclass.lpszClassName = szFontClass;
        RegisterClass(&wndclass);

        /* Get fonts installed in SYSTEM.INI */
        GetPrivateProfileString(sz386Enh, szWOAFont, "", szBuffer, 128,
            szSysIni);
        if (*szBuffer)
            AddFontResource(szBuffer);
    }

    /* Otherwise, just get the default fonts */
    else
        CopyFontTable(&OriginalFonts, &hFont);
}


/*  FontDlgCleanup
 *      Cleans up after having changed the fonts by deleting the current
 *      font and resetting the default fonts.
 */

void FAR PASCAL FontDlgCleanup(
    BOOL fAbortedRun)
{
    WORD wCS;
    BYTE szBuffer[128];

    /* If this was an aborted run, we just want to free the font resource */
    if (!fAbortedRun)
    {
        /* Save the INI information */
            SaveINIData();

        /* We only have to do this if the font has been changed */
        if (!IsOriginalFont(hFont.Fonts[0].hFont))
        {
            DeleteObject(hFont.Fonts[0].hFont);
            CopyFontTable(&OriginalFonts, &hFont);
        }

        /* If we still have a font, delete it */
        if (hFontPreview)
        {
            DeleteObject(hFontPreview);
            hFontPreview = NULL;
        }
    }

    /* See if this is the last instance running */
	_asm
    {
        push    cs
        call    GetModuleUsage      ;Get usage count
        dec     ax                  ;Last one?
        jnz     NotLastWOA          ;No
    }

    /* Last instance:  Remove fonts installed from SYSTEM.INI */
    GetPrivateProfileString(sz386Enh, szWOAFont, "", szBuffer, 128,
        szSysIni);
    if (*szBuffer)
        RemoveFontResource(szBuffer);
    _asm NotLastWOA:
}


/*  FontDlgShow
 *      Displays the font dialog and sets the window to the chosen font,
 *      if any.
 */

void FAR PASCAL FontDlgShow(void)
{
    FARPROC lpfn;
    WORD wFontOffset;

    /* Set "dialoging" status bit.  Indicate app doesn't own keyboard */
    StatusFlags |= STATUS_DIALOG;

    /* Display the dialog */
    lpfn = MakeProcInstance((FARPROC)FontDlgProc, hInst);
    wFontOffset =
        DialogBox(hInst, MAKEINTRESOURCE(IDD_FONTDLG), hTTYWnd, lpfn);
    FreeProcInstance(lpfn);

    /* Clear status bit and say we own the keyboard */
    StatusFlags &= ~STATUS_DIALOG;

    /* Set the keyboard back to the VM */
    AssignKeyBrd();

    /* Now set the font if necessary */
    if (wFontOffset != FONT_CANCEL)
        ChangeFont(wFontOffset);

    /* We're now done with the font table */
    GlobalFree(HANDLEOF(lpFontTable));
    lpFontTable = NULL;
}


/*  GetINIData
 *      Gets the data from the INI file relating to the name passed
 *      as a parameter here.  If the name is not in the INI file,
 *      we just put in default data.
 */

WORD FAR PASCAL GetINIData(
    LPSTR lpFileName,
    SHORT nCmdShow)
{
    WORD wCount;
    INIINFO TempIniInfo;

    /* Get default information in case we bail */
    IniInfo.WinPlace.length = sizeof (WINDOWPLACEMENT);
    if (GetPrivateProfileInt(szNonWinApp, szDisable, 0, szSysIni))
        IniInfo.wFlags = 0;
    else
        IniInfo.wFlags = I_SAVESETTINGS;

    /* Read the default INI information from the INI file.
     *  We only really use the information if we recognize the number of
     *  WORDs read.
     */
    wCount = GetINIWords(szDefault, (WORD*)&TempIniInfo, INI_WORDS);
    if (wCount == 1 || wCount == 3 || wCount == 5 || wCount == INI_WORDS)
        StructCopy(&TempIniInfo, &IniInfo, wCount * 2);

    /* Try to read file-specific information.  Note that any information is
     *  found will replace the information just read.  We only really use
     *  the information if we recognize the number of WORDs read.
     */
    wCount = GetINIWords(lpFileName, (WORD*)&TempIniInfo, INI_WORDS);
    if (wCount == 1 || wCount == 3 || wCount == 5 || wCount == INI_WORDS)
        StructCopy(&TempIniInfo, &IniInfo, wCount * 2);

    /* Only restore the maximized state if the app was launched RESTORED and
     *  the saved command was MAXIMIZED.  Also, if the app was minimized
     *  before and had been maximized before being minimized, maximize also.
     */
    if (nCmdShow == SW_SHOWNORMAL &&
        (IniInfo.WinPlace.showCmd == SW_SHOWMAXIMIZED ||
        (IniInfo.WinPlace.showCmd == SW_SHOWMINIMIZED &&
        IniInfo.WinPlace.flags & WPF_RESTORETOMAXIMIZED)))
        nCmdShow = SW_SHOWMAXIMIZED;

    /* Use these new values to set up the window */
    WindowInit();

    /* Save the real show value in the structure */
    IniInfo.WinPlace.showCmd = nCmdShow;

    /* Copy the filename */
    lstrcpy(IniInfo.szInvokedName, lpFileName);

    return nCmdShow;
}


/*  SaveINIData
 *      Saves the current state of the VM in the INI settings
 *      wAsDefault is setup to make a Default app setting.  This is
 *      currently unused, but could allow a "Save As Default" UI.
 */

void FAR PASCAL SaveINIData(void)
{
    WORD wOldCount;
    WORD wNewCount;
    WORD wCount;
    WORD wIniFlags;
    INIINFO TempIniInfo;

    /* Get the old data we originally read.  Note that we only want it
     *  in the INIINFO structure if the data is valid.
     *  Note that we never want the old wFlags value so we save it.
     */
    wIniFlags = IniInfo.wFlags;
    wOldCount = GetINIWords(szDefault, (WORD*)&TempIniInfo, INI_WORDS);
    if (wOldCount == 1 || wOldCount == 3 || wOldCount == 5 ||
        wOldCount == INI_WORDS)
        StructCopy(&TempIniInfo, &IniInfo, wOldCount * 2);
    wCount = GetINIWords(IniInfo.szInvokedName,
        (WORD*)&TempIniInfo, INI_WORDS);
    if (wCount == 1 || wCount == 3 || wCount == 5 ||
        wCount == INI_WORDS)
        StructCopy(&TempIniInfo, &IniInfo, wCount * 2);
    if (wCount > wOldCount)
        wOldCount = wCount;
    IniInfo.wFlags = wIniFlags;
    wNewCount = 0;

    /* We only get the current position and save it if the save settings
     *  bit is set.
     */
    if (IniInfo.wFlags & I_SAVESETTINGS)
        wNewCount = WindowState();

    /* Get the number of words to write out.  Note that we always write out
     *  at least as many WORDs as we read in and at minimum, at least the flags
     */
    wCount = max(wNewCount, wOldCount);
    wCount = wCount < 1 ? 1 : wCount;

    /* Write out the appropriate number of words */
    WriteINIWords(IniInfo.szInvokedName, (WORD*)&IniInfo, wCount);
}


/*  ComputeINIMax
 *      Computes Min/Max info for the WM_GETMINMAXINFO message.  The
 *      data is filled in, when possible, from the IniInfo structure
 */

LONG FAR PASCAL ComputeINIMax(
    LPPOINT lpPoint)
{
    /* If we didn't get information, ignore this */
    if (!IniInfo.WinPlace.rcNormalPosition.right)
        return 0L;

    /* Insert just the maximized width.  We insert whatever the size
     *  of the window was when it was closed.  We assume that if we're
     *  being maximized, it's only because the window is being
     *  restored to this.  If another shell launches the app as
     *  maximized when the app was not saved this way, there will
     *  be a blink, but it's less annoying than the one we get
     *  without this!
     */
    lpPoint[1].x = IniInfo.wWinWidth;
    lpPoint[1].y = IniInfo.wWinHeight;

    return 0L;
}


/*  RestoreOldMaximizedState
 *      Restores maximized-before-minimized state that is destroyed
 *      by the ShowWindow(, SW_SHOWMINIMIZED) we just did.
 */

void FAR PASCAL RestoreOldMaximizedState(void)
{
    WINDOWPLACEMENT WinPlace;

    /* If the bit isn't set, don't do anything */
    if (!(IniInfo.WinPlace.flags & WPF_RESTORETOMAXIMIZED))
        return;

    /* Set the bit in the internal WINDOWPLACEMENT struct */
    WinPlace.length = sizeof (WINDOWPLACEMENT);
    if (GetWindowPlacement(hTTYWnd, &WinPlace))
    {
        WinPlace.flags |= WPF_RESTORETOMAXIMIZED;
        SetWindowPlacement(hTTYWnd, &WinPlace);
    }
}

/* ----- Window proc ----- */

/*  FontDlgProc
 *      Dialog proc for the font selection dialog box.
 *      Returns the near offset into the far table of LOGFONT structures.
 */

BOOL EXPORT FontDlgProc(
    HWND hDlg,
    WORD wMsg,
    WORD wParam,
    LONG lParam)
{
    HWND hwndList;
    WORD wReturn;
    PAINTSTRUCT ps;
    RECT rect;
    HPEN hPenOld;
    HPEN hPenFrame;

    switch (wMsg)
    {
    case WM_INITDIALOG:
        /* Create the list of appropriate fonts */
        hwndList = GetDlgItem(hDlg, IDC_FONTLIST);
        SendMessage(hwndList, WM_SETFONT, GetStockObject(SYSTEM_FIXED_FONT),
            FALSE);
        if (!FontListCreate(hwndList))
        {
            _asm
            {
            ;** We use _asm here because we want this 256 byte buffer on the
            ;**     *ONLY* when we're doing the message box, not each time
            ;**     we enter this function as the C compiler so thoughtfully
            ;**     does for us.
            push    di
            mov     bx, 256     ;Max message length
            sub     sp, bx      ;Make room on stack
            dec     bx          ;Zero terminator room
            mov     di, sp      ;Point to the stack buffer
            mov     BYTE PTR ss:[di], bh ;Zero terminate buffer
            push    hInst
            push    msgNoMemFontList ;String ID
            push    ss          ;LPSTR to stack buffer
            push    di
            push    bx          ;Max string length
            call    LoadString
            or      ax, ax      ;Did we get the string?
            jz      NoString    ;No

            ;** We got the string, so display the message box
            push    hTTYWnd
            push    ss          ;LPSTR to stack buffer
            push    di
            push    ds          ;Point to caption string
            push    OFFSET pifTitle
            push    MB_ICONEXCLAMATION OR MB_OK
            call    MessageBox
        NoString:
            add     sp, 256     ;Clear stack variable
            pop     di
            }

            /* Get out of the dialog */
            EndDialog(hDlg, FONT_CANCEL);
            return FALSE;
        }

        /* Set the initial state of the checkbox */
        CheckDlgButton(hDlg, IDC_SAVEFONT, IniInfo.wFlags & I_SAVESETTINGS);

        /* Initialize the preview window */
        PreviewInit(hDlg);
        PreviewUpdate(GetDlgItem(hDlg, IDC_FONTLIST));

        /* Make sure the list box has the focus */
        SetFocus(hwndList);
        return FALSE;

    case WM_PAINT:
        BeginPaint(hDlg, &ps);
        GetWindowRect(GetDlgItem(hDlg, IDC_PREVIEWWINDOW), &rect);
        ScreenToClient(hDlg, (LPPOINT)&rect.left);
        ScreenToClient(hDlg, (LPPOINT)&rect.right);
        --rect.left;
        --rect.top;
        hPenFrame = CreatePen(PS_SOLID, 1, GetSysColor(COLOR_WINDOWFRAME));
        hPenOld = SelectObject(ps.hdc, hPenFrame);
        MoveTo(ps.hdc, rect.left, rect.top);
        LineTo(ps.hdc, rect.right, rect.top);
        LineTo(ps.hdc, rect.right, rect.bottom);
        LineTo(ps.hdc, rect.left, rect.bottom);
        LineTo(ps.hdc, rect.left, rect.top);
        SelectObject(ps.hdc, hPenOld);
        DeleteObject(hPenFrame);
        EndPaint(hDlg, &ps);
        break;

    case WM_COMMAND:
        switch (wParam)
        {
        case IDC_FONTLIST:
            if (HIWORD(lParam) == LBN_SELCHANGE)
            {
                PreviewUpdate(GetDlgItem(hDlg, IDC_FONTLIST));
                return TRUE;
            }
            else if (HIWORD(lParam) != LBN_DBLCLK)
                return FALSE;
            /* Fall through to IDOK */

        case IDOK:
            /* Set the state of the Save Settings check box */
            IniInfo.wFlags &= ~I_SAVESETTINGS;
            IniInfo.wFlags |= (IsDlgButtonChecked(hDlg, IDC_SAVEFONT) ?
                I_SAVESETTINGS : 0);

            /* Cause the window to be repainted */
            EndDialog(hDlg, GetFont(hDlg));
            return TRUE;

        case IDCANCEL:
            EndDialog(hDlg, FONT_CANCEL);
            return TRUE;

        default:
            return FALSE;
        }
    default:
        return FALSE;
    }
}


/* ----- Helper functions ----- */

/*  FontListCreate
 *      Initializes the font list by enumerating all fonts and picking the
 *      proper ones for our list.
 */

BOOL PASCAL FontListCreate(
    HWND hwndList)
{
    HDC hDC;
    FARPROC lpfn;
    HANDLE hTemp;

    /* Create a global block for all the LOGFONT structures */
    wTableAllocated = TABLE_START * sizeof (LOGFONT);
    hTemp = GlobalAlloc(GMEM_MOVEABLE, wTableAllocated);
    if (!hTemp)
        return FALSE;
    lpFontTable = (LPLOGFONT)GlobalLock(hTemp);

    /* Initialize list box */
    wNumFonts = 0;
    SendMessage(hwndList, WM_SETREDRAW, FALSE, 0L);
    SendMessage(hwndList, LB_RESETCONTENT, 0, 0L);

    /* Use EnumFonts to get all fonts from the system.  Our FontEnum
     *  proc puts just the ones we want into an array
     */
    hDC = GetDC(hwndList);
    lpfn = MakeProcInstance((FARPROC)FontEnum, hInst);
    EnumFonts(hDC, szFaceName, lpfn, (LPSTR)MAKELONG(hwndList, hDC));
    FreeProcInstance(lpfn);
    ReleaseDC(hwndList, hDC);
    SendMessage(hwndList, WM_SETREDRAW, TRUE, 0L);
    return TRUE;
}


/*  FontEnum
 *      Is called exactly once by GDI for each font in the system.  This
 *      routine is used to store the LOGFONT structure and to put this
 *      font into the list box.
 */

int EXPORT FontEnum(
    LPLOGFONT lpLogFont,
    LPTEXTMETRIC lpTextMetric,
    int nFontType,
    LPSTR lpData)
{
    LPLOGFONT lpStructLogFont;
    HWND hwndList;
    char szText[80];
    WORD wListIndex;
    WORD i;

    /* If we have to grow our font table, do it */
    if (wNumFonts * sizeof (LOGFONT) >= wTableAllocated)
    {
        HANDLE hTemp;

        wTableAllocated += TABLE_INC * sizeof (LOGFONT);
        hTemp = GlobalReAlloc(HANDLEOF(lpFontTable), wTableAllocated, 0);
        lpFontTable = (LPLOGFONT)GlobalLock(hTemp);
    }

    /* See if we even want this font */
    if (lpLogFont->lfCharSet != OEM_CHARSET ||
        (lpLogFont->lfPitchAndFamily & 3) != FIXED_PITCH)
        return 1;

    /* Make sure that we don't already have this */
    if (wNumFonts)
    {
        /* Compare this font to the fonts before it */
        i = wNumFonts;

        /* Loop until there are no more fonts or until the facename changes */
        do
        {
            --i;

            /* Check the face name.  If different, we're done */
            if (lstrcmp(lpLogFont->lfFaceName, lpFontTable[i].lfFaceName))
                break;

            /* If the sizes BOTH match, we don't want the font so get out */
            if (lpLogFont->lfHeight == lpFontTable[i].lfHeight &&
                lpLogFont->lfWidth == lpFontTable[i].lfWidth)
                return 1;
        }
        while (i);
    }

    /* Copy the LOGFONT */
    lpStructLogFont = &lpFontTable[wNumFonts];
    StructCopy(lpLogFont, lpStructLogFont, sizeof (LOGFONT));

    /* Put in the list box */
    hwndList = (WORD)(DWORD)lpData;
    wsprintf(szText, "%2d x %2d", lpLogFont->lfWidth, lpLogFont->lfHeight);
    wListIndex = SendMessage(hwndList, LB_ADDSTRING, 0, (DWORD)(LPSTR)szText);
    SendMessage(hwndList, LB_SETITEMDATA, wListIndex, (LONG)lpStructLogFont);
    ++wNumFonts;

    return 1;
}


/*  GetFont
 *      Returns the offset of the matching LOGFONT structure for the
 *      currently selected font.
 */

WORD PASCAL GetFont(
    HWND hDlg)
{
    HWND hwndList;
    WORD wListIndex;

    /* Find the new font in the LOGFONT array */
    hwndList = GetDlgItem(hDlg, IDC_FONTLIST);
    wListIndex = (WORD)SendMessage(hwndList, LB_GETCURSEL, 0, 0L);
    return OFFSETOF(SendMessage(hwndList, LB_GETITEMDATA, wListIndex, 0L));
}


/*  ChangeFont
 *      Inserts the new font into the font table and forces a repaint of
 *      the DOS box.
 */

void PASCAL ChangeFont(
    WORD wOffset)
{
    WORD i;
    HFONT hTempFont;
    char szText[80];
    LPLOGFONT lpFont;
    RECT rect;

    /* Get the full pointer */
    lpFont = MAKELP(HANDLEOF(lpFontTable), wOffset);

    /* Delete the now unneeded font */
    if (!IsOriginalFont(hFont.Fonts[0].hFont))
        DeleteObject(hFont.Fonts[0].hFont);

    if (gmode != 0)  { /* do this iff in text mode */
    /* Make the window display the same number of characters as it did
     *  before (but only if non-maximized or minimized)
     */
     if (!IsZoomed(hTTYWnd) && !IsIconic(hTTYWnd))
      {
        /* Compute new size of window with same # rows & cols */
        GetClientRect(hTTYWnd, &rect);
        rect.right = rect.right / pCharWidth * lpFont->lfWidth;
        FullScrWidth = rect.right;
        rect.bottom = rect.bottom / pCharHeight * lpFont->lfHeight;
        FullScrHeight = rect.bottom;
        if (rect.right < XMaxCol * lpFont->lfWidth)
            rect.right += GetSystemMetrics(SM_CXVSCROLL);
        if (rect.bottom < YMaxLine * lpFont->lfHeight)
            rect.bottom += GetSystemMetrics(SM_CYHSCROLL);
        AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
        rect.right -= rect.left;
        rect.bottom -= rect.top;

        /* Put the window there */
        SetWindowPos(hTTYWnd, NULL, 0, 0, rect.right, rect.bottom,
            SWP_NOMOVE | SWP_NOZORDER);
      }
    }
    /* Create the new font and put it where WINOLDAP can get it */
    lpFont->lfOutPrecision = OUT_RASTER_PRECIS;
    InsertFont(CreateFontIndirect(lpFont), lpFont->lfWidth, lpFont->lfHeight);

    /* Cause the window to be repainted */
    if (gmode != 0)  /* Do iff text mode */
     ChangeFontOfDosApp();
}


/*  IsOriginalFont
 *      Returns TRUE/FALSE based on whether the given hFont can be found
 *      in the original font table.
 */

BOOL PASCAL IsOriginalFont(
    HFONT hFont)
{
    WORD i;

    /* Loop through all the fonts in the original table.  The first font
     *  in the table is a duplicate of another in the table
     */
    for (i = 0 ; i < MAX_ALT_FONTS ; ++i)
        if (hFont == OriginalFonts.Fonts[i + 1].hFont)
            break;

    /* Return found / not found */
    return i != MAX_ALT_FONTS;
}


/*  CopyFontTable
 *      Copies a font table
 */

void PASCAL CopyFontTable(
    GRABINFO* pGrabInfoSrc,
    GRABINFO* pGrabInfoDest)
{
    WORD wSizeFontTable = sizeof (GRABINFO);

    /* Copy the table */
    _asm {
        push    si
        push    di
        mov     si,pGrabInfoSrc     ;Offset of table to copy from
        mov     di,pGrabInfoDest    ;Offset of table to copy to
        push    ds                  ;DS and ES both in auto data seg
        pop     es
        mov     cx,wSizeFontTable   ;Copy length in bytes
        rep     movsb               ;Do it
        pop     di
        pop     si
    }
}


/*  InsertFont
 *      Makes the given hFont the current font for the DOS box
 *      and refreshes it if the font actually changed.
 */

void PASCAL InsertFont(
    HFONT hNewFont,
    WORD wWidth,
    WORD wHeight)
{
    WORD i;

    /* Copy the font in */
    for (i = 0 ; i <= MAX_ALT_FONTS ; ++i)
    {
        hFont.Fonts[i].hFont = hNewFont;
        hFont.Fonts[i].wWidth = wWidth;
        hFont.Fonts[i].wHeight = wHeight;
    }

    /* Set up some WINOLDAP globals */
    if (gmode != 0) {	/* do this iff in text mode */
	    pCharWidth = wWidth;
	    pCharHeight = wHeight;
    }
}


/* ----- Preview routines ----- */


/*  PreviewWndProc
 *      Handles the preview window
 */

LONG EXPORT PreviewWndProc(
    HWND hwnd,
    WORD wMessage,
    WORD wParam,
    LONG lParam)
{
    PAINTSTRUCT ps;

    switch (wMessage)
    {
    case WM_PAINT:
        BeginPaint(hwnd, &ps);
        PreviewPaint(&ps, GetParent(hwnd), hwnd);
        EndPaint(hwnd, &ps);
        break;

    default:
        return DefWindowProc(hwnd, wMessage, wParam, lParam);
    }
}


/*  FontPreviewWndProc
 *      Handles the font preview window
 */

LONG EXPORT FontPreviewWndProc(
    HWND hwnd,
    WORD wMessage,
    WORD wParam,
    LONG lParam)
{
    PAINTSTRUCT ps;
    RECT rect;

    switch (wMessage)
    {
    case WM_PAINT:
        BeginPaint(hwnd, &ps);

        /* Draw the font sample */
        SelectObject(ps.hdc, hFontPreview);
        SetTextColor(ps.hdc, RGB(192, 192, 192));
        SetBkColor(ps.hdc, RGB(0, 0, 0));
        GetClientRect(hwnd, &rect);
        rect.left += 2;
        rect.top += 2;
        rect.bottom -= 2;
        rect.right -= 2;
        DrawText(ps.hdc, szPreviewText, -1, &rect, 0);

        EndPaint(hwnd, &ps);
        break;

    default:
        return DefWindowProc(hwnd, wMessage, wParam, lParam);
    }
}


/*  PreviewInit
 *      Prepares the preview code, sizing the window and the dialog to
 *      make an attractive preview.
 */

void PASCAL PreviewInit(
    HWND hDlg)
{
    HDC hDC;
    TEXTMETRIC tm;
    SHORT nMaxWidth;
    RECT rectButton;
    RECT rectClient;
    RECT rectPreview;
    RECT rectLabel;
    RECT rectGroup;
    char szText[80];
    LPLOGFONT lpLogFont;
    LOGFONT* pLogFont;
    WORD wCount;
    HWND hwndList;

    /* Get the system char size */
    hDC = GetDC(hDlg);
    GetTextMetrics(hDC, &tm);
    ReleaseDC(hDlg, hDC);
    xChar = tm.tmAveCharWidth;
    yChar = tm.tmHeight + tm.tmExternalLeading;

    /* Compute the size of our preview rectangle */
    GetWindowRect(GetDlgItem(hDlg, IDC_PREVIEWLABEL), &rectLabel);
    ScreenToClient(hDlg, (LPPOINT)&rectLabel);
    ScreenToClient(hDlg, (LPPOINT)&rectLabel.right);
    rectPreview.left = rectLabel.left;
    rectPreview.top = rectLabel.bottom + yChar / 2;
    rectPreview.right = rectLabel.right - rectLabel.left;
    rectPreview.bottom = AspectScale(yScreen, xScreen, rectPreview.right);

    /* Make sure it's not too tall.  If we're going to be clipped by the
     *  group box, then resize but use the height as the basis for
     *  the aspect ratio calculation
     */
    GetWindowRect(GetDlgItem(hDlg, IDC_GROUP), &rectGroup);
    rectGroup.bottom -= rectGroup.top;
    ScreenToClient(hDlg, (LPPOINT)&rectGroup);
    if (rectPreview.bottom + rectPreview.top > rectGroup.top - yChar)
    {
        rectPreview.bottom = rectGroup.top - rectLabel.bottom - 3 * yChar / 2;
        rectPreview.right = AspectScale(xScreen, yScreen, rectPreview.bottom);
    }

    /* Create the preview window */
    CreateWindow(szPreviewClass, NULL,
        WS_CHILD | WS_VISIBLE,
        rectPreview.left, rectPreview.top,
        rectPreview.right, rectPreview.bottom,
        hDlg, IDC_PREVIEWWINDOW, hInst, NULL);

    /* Compute the size of the font preview */
    GetWindowRect(GetDlgItem(hDlg, IDC_STATIC2), &rectLabel);
    ScreenToClient(hDlg, (LPPOINT)&rectLabel);
    
    /* Create the font preview */
    CreateWindow(szFontClass, NULL,
        WS_CHILD | WS_VISIBLE,
        rectGroup.left + xChar, rectGroup.top + 3 * yChar / 2,
        rectLabel.left - rectGroup.left - 2 * xChar,
        rectGroup.bottom -  2 * yChar,
        hDlg, IDC_FONTWINDOW, hInst, NULL);

    /* Find the correct font to start with */
    for (lpLogFont = lpFontTable, wCount = 0 ; wCount < wNumFonts ;
        ++wCount, ++lpLogFont)
        if (lpLogFont->lfWidth == pCharWidth &&
            lpLogFont->lfHeight == pCharHeight)
            break;
    
    /* If we didn't find it for some reason, just select the first one */
    hwndList = GetDlgItem(hDlg, IDC_FONTLIST);
    if (wCount == wNumFonts)
        SendMessage(hwndList, LB_SETCURSEL, 0, 0L);

    /* Otherwise we find this font's entry in the list box */
    else
    {
        pLogFont = (LOGFONT*)LOWORD((DWORD)lpLogFont);
        for (wCount = 0 ; wCount < wNumFonts ; ++wCount)
            if (LOWORD(SendMessage(hwndList, LB_GETITEMDATA, wCount, 0L)) ==
                (WORD)pLogFont)
                break;
        SendMessage(hwndList, LB_SETCURSEL, wCount == wNumFonts ? 0 : wCount,
            0L);
    }
}


/*  PreviewUpdate
 *      Does the preview of the selected font.
 */

void PASCAL PreviewUpdate(
    HWND hwndList)
{
    LPLOGFONT lpFont;
    HWND hwndSample;
    WORD wIndex;
    HWND hwnd;
    char szText[20];
    HWND hDlg;

    /* Delete the old font if necessary */
    if (hFontPreview)
    {
        DeleteObject(hFontPreview);
        hFontPreview = NULL;
    }

    /* When we select a font, we do the font preview by setting it into
     *  the appropriate list box
     */
    wIndex = (WORD)SendMessage(hwndList, LB_GETCURSEL, 0, 0L);
    lpFont = (LPLOGFONT)SendMessage(hwndList, LB_GETITEMDATA, wIndex, 0L);

    /* Make the new font */
    lpFont->lfOutPrecision = OUT_RASTER_PRECIS;
    hFontPreview = CreateFontIndirect(lpFont);

    /* Put the font size in the static boxes */
    hDlg = GetParent(hwndList);
    wsprintf(szText, "%u", lpFont->lfWidth);
    hwnd = GetDlgItem(hDlg, IDC_FONTWIDTH);
    SetWindowText(hwnd, szText);
    InvalidateRect(hwnd, NULL, TRUE);
    wsprintf(szText, "%u", lpFont->lfHeight);
    hwnd = GetDlgItem(hDlg, IDC_FONTHEIGHT);
    SetWindowText(hwnd, szText);
    InvalidateRect(hwnd, NULL, TRUE);

    /* Force the preview windows to repaint */
    hwnd = GetDlgItem(hDlg, IDC_PREVIEWWINDOW);
    SetWindowLong(hwnd, 0, (LONG)lpFont);
    InvalidateRect(hwnd, NULL, TRUE);
    hwnd = GetDlgItem(hDlg, IDC_FONTWINDOW);
    InvalidateRect(hwnd, NULL, TRUE);
}


/*  PreviewPaint
 *      Paints the font preview.  This is called inside the paint message
 *      handler for the preview window
 */

void PASCAL PreviewPaint(
    PAINTSTRUCT* pPS,
    HWND hDlg,
    HWND hwnd)
{
    LPLOGFONT lpLogFont;
    RECT rectWin;
    RECT rectPreview;
    RECT rectClip;
    RECT rectDosBox;
    RECT rectClient;
    HBRUSH hbrFrame;
    HBRUSH hbrTitle;
    HBRUSH hbrOld;
    HBRUSH hbrClient;
    HBRUSH hbrBorder;
    HBRUSH hbrButton;
    POINT ptButton;
    WINDOWPLACEMENT WinPlace;

    /* If we don't have a font, get out */
    if (!hFontPreview)
        return;

    /* Get the font pointer */
    lpLogFont = (LPLOGFONT)GetWindowLong(hwnd, 0);

    /* Get the width of the preview "screen" */
    GetClientRect(hwnd, &rectPreview);

    /* Get the proper window size.  This is our current window unless we
     *  are minimized, in which case, we want the restored size
     */
    if (IsIconic(hTTYWnd))
    {
        WinPlace.length = sizeof (WINDOWPLACEMENT);
        GetWindowPlacement(hTTYWnd, &WinPlace);
        rectWin.left = WinPlace.rcNormalPosition.left;
        rectWin.top = WinPlace.rcNormalPosition.top;
        rectWin.right = WinPlace.rcNormalPosition.right - rectWin.left;
        rectWin.bottom = WinPlace.rcNormalPosition.bottom - rectWin.top;
        AspectPoint(&rectPreview, (POINT*)&rectWin.left);
        AspectPoint(&rectPreview, (POINT*)&rectWin.right);
    }
    else
    {
        GetWindowRect(hTTYWnd, &rectWin);
        rectWin.right -= rectWin.left;
        rectWin.bottom -= rectWin.top;

        /* Compute new size of window with same # rows & cols */
        GetClientRect(hTTYWnd, &rectClient);
        rectWin.right -= rectClient.right -
            rectClient.right / pCharWidth * lpLogFont->lfWidth;
        rectWin.bottom -= rectClient.bottom -
            rectClient.bottom / pCharHeight * lpLogFont->lfHeight;
        AspectPoint(&rectPreview, (POINT*)&rectWin.right);

        /* Compute the top-left position of the current window */
        GetWindowRect(hTTYWnd, &rectDosBox);
        AspectPoint(&rectPreview, (POINT*)&rectDosBox.left);
        rectWin.left = rectDosBox.left;
        rectWin.top = rectDosBox.top;
    }


    /* Get the brushes */
    hbrBorder = CreateSolidBrush(GetSysColor(COLOR_ACTIVEBORDER));
    hbrTitle = CreateSolidBrush(GetSysColor(COLOR_ACTIVECAPTION));
    hbrFrame = CreateSolidBrush(GetSysColor(COLOR_WINDOWFRAME));
    hbrButton = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
    hbrClient = CreateSolidBrush(RGB(0, 0, 0));

    /* Draw the window frame */
    hbrOld = SelectObject(pPS->hdc, hbrFrame);
    PatBlt(pPS->hdc, rectWin.left, rectWin.top, 1, rectWin.bottom - 1,
        PATCOPY);
    PatBlt(pPS->hdc, rectWin.left, rectWin.top, rectWin.right - 1, 1, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left, rectWin.top + rectWin.bottom - 2,
        rectWin.right - 1, 1, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left + rectWin.right - 2,
        rectWin.top, 1, rectWin.bottom - 1, PATCOPY);

    /* Draw the border */
    SelectObject(pPS->hdc, hbrBorder);
    PatBlt(pPS->hdc, rectWin.left + 1, rectWin.top + 1, PREVIEW_BORDER,
        rectWin.bottom - 3, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left + 1, rectWin.top + 1, rectWin.right - 3,
        PREVIEW_BORDER, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left + 1,
        rectWin.top + rectWin.bottom - 2 - PREVIEW_BORDER,
        rectWin.right - 3, PREVIEW_BORDER, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left + rectWin.right - 2 - PREVIEW_BORDER,
        rectWin.top + 1, PREVIEW_BORDER, rectWin.bottom - 3, PATCOPY);

    /* Draw the framed caption area */
    ptButton.x = GetSystemMetrics(SM_CXSIZE);
    ptButton.y = GetSystemMetrics(SM_CYSIZE);
    AspectPoint(&rectPreview, &ptButton);
    ptButton.y *= 2;       /* Double the computed size for "looks" */
    SelectObject(pPS->hdc, hbrFrame);
    PatBlt(pPS->hdc, rectWin.left + PREVIEW_BORDER + 1,
        rectWin.top + PREVIEW_BORDER + 1, 1, ptButton.y, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left + PREVIEW_BORDER + 1,
        rectWin.top + PREVIEW_BORDER + 1,
        rectWin.right - 3 - 2 * PREVIEW_BORDER, 1, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left + PREVIEW_BORDER + 1,
        rectWin.top + PREVIEW_BORDER + ptButton.y,
        rectWin.right - 3 - 2 * PREVIEW_BORDER, 1, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left + rectWin.right - 3 - PREVIEW_BORDER,
        rectWin.top + 1 + PREVIEW_BORDER, 1,
        ptButton.y, PATCOPY);

    /* Draw the "buttons" */
    SelectObject(pPS->hdc, hbrButton);
    PatBlt(pPS->hdc, rectWin.left + PREVIEW_BORDER + 2,
        rectWin.top + PREVIEW_BORDER + 2,
        ptButton.x, ptButton.y - 2, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left + rectWin.right - PREVIEW_BORDER - 3 -
        ptButton.x, rectWin.top + PREVIEW_BORDER + 2,
        ptButton.x, ptButton.y - 2, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left + rectWin.right - PREVIEW_BORDER - 3 -
        2 * ptButton.x - 1, rectWin.top + PREVIEW_BORDER + 2,
        ptButton.x, ptButton.y - 2, PATCOPY);
    SelectObject(pPS->hdc, hbrFrame);
    PatBlt(pPS->hdc, rectWin.left + PREVIEW_BORDER + 2 + ptButton.x,
        rectWin.top + PREVIEW_BORDER + 2, 1, ptButton.y - 2, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left + rectWin.right - PREVIEW_BORDER - 3 -
        ptButton.x - 1, rectWin.top + PREVIEW_BORDER + 2, 1,
        ptButton.y - 2, PATCOPY);
    PatBlt(pPS->hdc, rectWin.left + rectWin.right - PREVIEW_BORDER - 3 -
        2 * ptButton.x - 2, rectWin.top + PREVIEW_BORDER + 2, 1,
        ptButton.y - 2, PATCOPY);

    /* Draw the filled in caption bar */
    SelectObject(pPS->hdc, hbrTitle);
    PatBlt(pPS->hdc,
        rectWin.left + PREVIEW_BORDER + 2 + ptButton.x + 1,
        rectWin.top + PREVIEW_BORDER + 2,
        rectWin.right - 2 * PREVIEW_BORDER - 8 - 3 * ptButton.x,
        ptButton.y - 2, PATCOPY);

    /* Draw the client area */
    SelectObject(pPS->hdc, hbrClient);
    PatBlt(pPS->hdc, rectWin.left + PREVIEW_BORDER + 1, 
        rectWin.top + PREVIEW_BORDER + ptButton.y + 1,
        rectWin.right - 3 - 2 * PREVIEW_BORDER,
        rectWin.bottom - 3 - 2 * PREVIEW_BORDER - ptButton.y, PATCOPY);

    /* Clean up everything */
    SelectObject(pPS->hdc, hbrOld);
    DeleteObject(hbrBorder);
    DeleteObject(hbrFrame);
    DeleteObject(hbrTitle);
    DeleteObject(hbrClient);
    DeleteObject(hbrButton);
}


/*  AspectScale
 *      Performs the following calculation in LONG arithmetic to avoid
 *      overflow:
 *          return = n1 * m / n2
 *      This can be used to make an aspect ration calculation where n1/n2
 *      is the aspect ratio and m is a known value.  The return value will
 *      be the value that corresponds to m with the correct apsect ratio.
 */

SHORT PASCAL AspectScale(
    SHORT n1,
    SHORT n2,
    SHORT m)
{
    _asm {
        mov     ax,WORD PTR n1
        imul    WORD PTR m
        idiv    WORD PTR n2
    }
}

/*  AspectPoint
 *      Scales a point to be preview-sized instead of screen-sized.
 *      Depends on the global var RECT rectPClient set in FontPreviewPaint().
 */

void PASCAL AspectPoint(
    RECT* rectPreview,
    POINT* pt)
{
    pt->x = AspectScale(rectPreview->right, xScreen, pt->x);
    pt->y = AspectScale(rectPreview->bottom, yScreen, pt->y);
}


/*  GetINIWords
 *      Gets up to wMax WORDs from the INI file at key "lpKey"
 */

WORD PASCAL GetINIWords(
    LPSTR lpKey,
    WORD* pWords,
    WORD wMax)
{
    BYTE szBuffer[256];
    WORD wLen;
    BYTE* pstr;
    BYTE* pstrMarker;
    WORD wValue;
    WORD wCount;

    /* Read the profile entry as a string from the correct file */
    if (!(wLen = GetPrivateProfileString(szSection, lpKey, "",
        szBuffer, 256, szWoaIni)))
        return 0;

    /* Parse the WORDs */
    for (wCount = 0, pstr = szBuffer ; wMax ; --wMax, ++wCount)
    {
        /* Skip whitespace */
        for (; *pstr == ' ' || *pstr == '\t' ; ++pstr)
            ;
        if (!*pstr)
            return wCount;

        /* Scan until we get a non-numeric */
        for (wValue = 0; *pstr >= '0' && *pstr <= '9' ; ++pstr)
        {
            wValue *= 10;
            wValue += *pstr - '0';
        }

        /* Save this value */
        *pWords++ = wValue;
    }

    return wCount;
}


/*  WriteINIWords
 *      Writes up to wMax WORDs from the INI file at key "lpKey"
 */

WORD PASCAL WriteINIWords(
    LPSTR lpKey,
    WORD* pWords,
    WORD wMax)
{
    BYTE szBuffer[256];
    BYTE* pstr;

    /* Write the words one at a time */
    for (pstr = szBuffer ; wMax ; --wMax)
        pstr += wsprintf(pstr, "%u ", *pWords++);

    /* Write the string */
    WritePrivateProfileString(szSection, lpKey, szBuffer, szWoaIni);
}


/*  WindowInit
 *      Positions the window and sets up the font according to the
 *      information in the INI file entry
 */

void PASCAL WindowInit(void)
{
    HFONT hTempFont;
    LOGFONT LogFont;
    RECT rect;

    /* If we didn't get a font, there's nothing to initialize */
    if (!IniInfo.wFontWidth)
        return;

    /* Now set the font correctly */
    hTempFont = CreateFont(IniInfo.wFontHeight, IniInfo.wFontWidth,
        0, 0, 0, 0, 0, 0, OEM_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        0, FIXED_PITCH | FF_DONTCARE, szFaceName);
    GetObject(hTempFont, sizeof (LOGFONT), &LogFont);
    InsertFont(hTempFont, LogFont.lfWidth, LogFont.lfHeight);
    pCharWidth = LogFont.lfWidth;
    pCharHeight = LogFont.lfHeight;

    /* Make sure we got a window position to initialize */
    if ((!IniInfo.WinPlace.rcNormalPosition.left &&
        !IniInfo.WinPlace.rcNormalPosition.right))
        return;

    /* Never restore the show command */
    IniInfo.WinPlace.showCmd = SW_HIDE;

    /* Set the window in the right place */
    IniInfo.WinPlace.length = sizeof (WINDOWPLACEMENT);
    SetWindowPlacement(hTTYWnd, &IniInfo.WinPlace);
}


/*  WindowState
 *      Sets the current state of the window into the IniInfo structure
 */

WORD PASCAL WindowState(void)
{
    RECT rect;
    WORD wCount;

    /* If we haven't called the grabber yet, save only what we read when
     *  the box was initialized.
     */
    if (!(StatusFlags2 & STATUS_HASCALLEDGRB))
        return 0;

    /* Get the state if possible */
    wCount = INI_WORDS;
    IniInfo.WinPlace.length = sizeof (WINDOWPLACEMENT);
    if (!GetWindowPlacement(hTTYWnd, &IniInfo.WinPlace))
    {
        IniInfo.WinPlace.rcNormalPosition.left = 0;
        IniInfo.WinPlace.rcNormalPosition.right = 0;
        wCount -= sizeof (WINDOWPLACEMENT) / 2 +
            (sizeof (WINDOWPLACEMENT) & 1);
    }

    /* Even when we get the placement, don't save the minimized position */
    else
    {
        IniInfo.WinPlace.ptMinPosition.x = -1;
        IniInfo.WinPlace.ptMinPosition.y = -1;
    }

    /* If we have slid the title bar off the screen, slide the saved
     *  position back down.
     */
    if (IniInfo.WinPlace.showCmd == SW_SHOWMAXIMIZED && TitleAdjust)
        IniInfo.WinPlace.ptMaxPosition.y += TitleAdjust;

    /* Get window width and height */
    _asm
    {
        push    di
        push    si
        call    ComputeMax      ;Compute size of maximized window
        jz      Bogus
        mov     IniInfo.wWinWidth, ax
        mov     IniInfo.wWinHeight, si
    Bogus:
        pop     si
        pop     di
    }

    /* ComputeMax is too big by a scroll bar width and height
     *  minus a frame width.
     */
    if (IniInfo.wWinWidth && IniInfo.wWinHeight)
    {
        IniInfo.wWinWidth +=
            GetSystemMetrics(SM_CXBORDER) - GetSystemMetrics(SM_CXVSCROLL);
        IniInfo.wWinHeight +=
            GetSystemMetrics(SM_CYBORDER) - GetSystemMetrics(SM_CYHSCROLL);
    }

    /* Get font height and width */
    IniInfo.wFontWidth = pCharWidth;
    IniInfo.wFontHeight = pCharHeight;

    return wCount;
}


/*  StructCopy
 *      Does a BYTE memory copy used to copy structures.
 */

void PASCAL StructCopy(
    void FAR* lpSrc,
    void FAR* lpDest,
    WORD wLen)
{
    _asm {
        push    ds
        push    si
        push    di
        lds     si,lpSrc
        les     di,lpDest
        mov     cx,wLen
        rep     movsb
        pop     di
        pop     si
        pop     ds
    }
}
