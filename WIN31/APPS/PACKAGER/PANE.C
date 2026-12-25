/* pane.c - This file contains the multi-pane handling routines.
 *
 * Copyright (c) 1991-, Microsoft Corporation.
 * All rights reserved.
 */
 /* 
     WARNING!!
     The Mail Group is currently writing code that depends on the
     structures and constants used by the Packager. Please refrain
     from making unecessary changes to the structure of Package Objects,
     and coordinate any changes with the Mail Group. A future release
     of the Packager will incorporate the OLE "object handler" code being
     written by the Mail Group.
  */

#include <windows.h>
#include <shellapi.h>
#include <ole.h>
#include "cmdlink.h"
#include "dialog.h"
#include "dialogs.h"
#include "embed.h"
#include "icon.h"
#include "olerc.h"
#include "packager.h"
#include "pane.h"
#include "picture.h"
#include "server.h"

/* #define  DRAG_DROP               Performs pop up of drag drop options */

//#define  OLESVR_SUPPORT           /* enable support for OLE server files */

/* Constants */
#define DRAG_EMBED  2               /* Ctrl + Drag */
#define DRAG_LINK   6               /* Ctrl + Shift + Drag */

/* Variables */
BOOL            fWin31 = FALSE;
void (FAR PASCAL *ESB)(HWND, int, UINT);                /* EnableScrollBar() (Windows 3.1) */
HANDLE          hbrBlack;           /* Black brush */
HCURSOR         hcurSplit;
HFONT           hfontChild;         /* Font for caption bar */
HMENU           hDragMenu = NULL;
HWND            hwndBar[CCHILDREN];
HWND            hwndDesc;
HWND            hwndInsertIcon = NULL;
HWND            hwndPane[CCHILDREN];
HWND            hwndPict;
HWND            hwndView = NULL;
char            szUser[] = "USER";
int             cxArrange;          /* Icon text wrap boundary */
int             cyArrange;
int             cxBorder;           /* WS_BORDER border width */
int             cyBorder;
int             cxFudge = 0;        /* Fudge factors for good appearance */
int             cyFudge = 0;
int             cxWidth;
int             cxMinWidth;
int             cxView;
int             cxSplit;            /* Splitter bar width */
int             cxPict;
int             cxDesc;
int             cxInsertIcon;
int             cxMin[CCHILDREN];
int             cyHeight;
int             xSplit = 0;
char            szButton[]     = "button";
char            szStatic[]     = "static";
char            szPaneClass[]  = "PaneClass";   /* Not NLS specific */
char            szSubtitle[]   = "SubTitleClass";
char            szCaption[CCHILDREN][CBMESSAGEMAX];
char            szDescription[CBMESSAGEMAX];
char            szView[CBMESSAGEMAX];
char            szPicture[CBMESSAGEMAX];
char            szInsertIcon[CBMESSAGEMAX];
char            szDropFile[CBPATHMAX];
char            szMnemonics[CBMESSAGEMAX];
LPVOID          lpobj[CCHILDREN];
LPVOID          lpobjUndo[CCHILDREN];
PANETYPE        pty[CCHILDREN];
PANETYPE        ptyUndo[CCHILDREN];

extern  char    szUndo[];


BOOL            fHScrollEnable = FALSE;
BOOL            fVScrollEnable = FALSE;

/* Private functions */
void CalcWindows(BOOL fFirst);
int  Constrain(int x, int right);
void EndInstance(void);
int  GetTextLen(HDC hdc, LPSTR lsptr);
BOOL InitApplication(HANDLE hInst);
BOOL InitInstance(HANDLE hInst, int nCmdShow);
BOOL MakeWindows(void);
void RecalibrateScroll(int iPane, DWORD lParam);
void Undo(int iPane);
void CopyOther (void);
void DeletePaneObject (int iPane, LPVOID lpobj, int objType);
void Raise(int iPane);  // packager.c

extern BOOL     IsOleServerDoc (LPSTR szFileName);
extern LPPICT   PicFromFile (BOOL fEmbedded, LPSTR szFileName);

/* Exported window procedures */
long FAR PASCAL PaneWndProc(HWND, unsigned, WORD, LONG);
long FAR PASCAL SubtitleWndProc(HWND, unsigned, WORD, LONG);

/* InitPaneClasses() - Do application "global" initialization.
 *
 * This function registers the window classes used by the application.
 * Returns:  TRUE iff successful.
 */
BOOL InitPaneClasses(HANDLE hInst) {
    WNDCLASS  wc;

    wc.style            = NULL;
    wc.lpfnWndProc      = SubtitleWndProc;
    wc.cbClsExtra       = 0;
    wc.cbWndExtra       = 0;
    wc.hInstance        = hInst;
    wc.hIcon            = LoadIcon(hInst, MAKEINTRESOURCE(ID_APPLICATION));
    wc.hCursor          = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground    = COLOR_WINDOW + 1;
    wc.lpszMenuName     = MAKEINTRESOURCE(ID_APPLICATION);
    wc.lpszClassName    = (LPSTR)szSubtitle;

    if (!RegisterClass(&wc))
        return FALSE;

    wc.style            = CS_DBLCLKS | CS_VREDRAW | CS_HREDRAW;
    wc.lpfnWndProc      = PaneWndProc;
    wc.hIcon            = NULL;
    /* Reserve space for the item specific data handle */
    wc.cbWndExtra       = sizeof(LPVOID);
    wc.lpszMenuName     = NULL;
    wc.lpszClassName    = (LPSTR)szPaneClass;
    wc.hbrBackground    = COLOR_WINDOW + 1;

    if (!RegisterClass(&wc))
        return FALSE;
}

/* InitPanes() - Handles the instance-specific initialization.
 *
 * This function creates the main application window.
 * Returns:  TRUE iff successful.
 */
BOOL InitPanes(HANDLE hInst) {
    LOGFONT lf;
    HANDLE  hModule = NULL;
    BOOL (FAR PASCAL *SPI)(UINT, UINT, VOID FAR *, UINT);
#ifdef DRAG_DROP
    char    szMenuItem[CBMESSAGEMAX];
#endif

    /* Miscellaneous */
    hbrBlack        = GetStockObject(BLACK_BRUSH);
    hcurSplit       = LoadCursor(hInst, MAKEINTRESOURCE(SPLIT));
    cxIcon          = GetSystemMetrics(SM_CXICON);
    cyIcon          = GetSystemMetrics(SM_CYICON);

    hModule = GetModuleHandle(szUser);

    SPI = GetProcAddress(hModule, "SystemParametersInfo");
    ESB = GetProcAddress(hModule, "EnableScrollBar");

    /* Load the Icon Font and Win 3.1 specific addresses */
    if (SPI && ESB) {

            fWin31 = TRUE;

        // don't do icon wrapping since we can't do this in
        // metafiles anyway...
            // (*SPI)(SPI_GETICONTITLEWRAP, 0, &fWrapIconTitle, FALSE);
            (*SPI)(SPI_GETICONTITLELOGFONT, sizeof(lf), &lf, FALSE);
            (*SPI)(SPI_ICONHORIZONTALSPACING, 0, &cxArrange, FALSE);
            (*SPI)(SPI_ICONVERTICALSPACING, 0, &cyArrange, FALSE);

        // go for TT "Arial" always...
        lf.lfOutPrecision = OUT_TT_PRECIS;
        lstrcpy(lf.lfFaceName, "Arial");
        lf.lfPitchAndFamily = FF_SWISS | VARIABLE_PITCH;

            hfontTitle = CreateFontIndirect(&lf);

            lf.lfWeight = FW_BOLD;

            hfontChild = CreateFontIndirect(&lf);
    } else {

        // 8 is not in points, this code is bogus

        hfontTitle = CreateFont(8, 0, 0, 0, 0, 0, 0, 0, ANSI_CHARSET,
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH, "Helv");
        hfontChild = CreateFont(8, 0, 0, 0, 700, 0, 0, 0, ANSI_CHARSET,
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH, "Helv");
        cxArrange = cxIcon;
        cyArrange = cyIcon;
    }

    if (!(hfontTitle || hfontChild)) {
        if (hfontTitle)
            DeleteObject(hfontTitle);

        return FALSE;
    }

    /* Load the string resources */
    LoadString(hInst, IDS_CONTENT, szCaption[CONTENT], CBMESSAGEMAX);
    LoadString(hInst, IDS_VIEW, szView, CBMESSAGEMAX);
    LoadString(hInst, IDS_DESCRIPTION, szDescription, CBMESSAGEMAX);
    LoadString(hInst, IDS_PICTURE, szPicture, CBMESSAGEMAX);
    LoadString(hInst, IDS_APPEARANCE, szCaption[APPEARANCE], CBMESSAGEMAX);
    LoadString(hInst, IDS_INSERTICON, szInsertIcon, CBMESSAGEMAX);
    LoadString(hInst, IDS_MNEMONICS, szMnemonics, CBMESSAGEMAX);

    /* Create the window panes */
    if (!MakeWindows())
        return FALSE;

    CalcWindows(TRUE);

    /* Give the focus to the content pane */
    PostMessage(hwndPane[CONTENT], WM_LBUTTONDOWN, 0, 0L);

#ifdef DRAG_DROP
    /* Initialize the Drag and Drop pop-up menu */
    if (!(hDragMenu = CreatePopupMenu()))
        return FALSE;

    LoadString(hInst, IDS_EMBED, szMenuItem, CBMESSAGEMAX);
    AppendMenu(hDragMenu, MF_STRING, IDM_EMBEDFILE, szMenuItem);
    LoadString(hInst, IDS_LINK, szMenuItem, CBMESSAGEMAX);
    AppendMenu(hDragMenu, MF_STRING, IDM_LINKFILE, szMenuItem);
    AppendMenu(hDragMenu, MF_SEPARATOR, 0, 0L);
    LoadString(hInst, IDS_CANCEL, szMenuItem, CBMESSAGEMAX);
    AppendMenu(hDragMenu, MF_STRING, IDCANCEL, szMenuItem);

    /* Necessary call... because menus have changed */
    DrawMenuBar(hwndFrame);
#endif
    return TRUE;
}

/* EndPaneInstance() - Instance-specific termination code.
 */
void EndPanes(void) {
    if (hfontTitle)
        DeleteObject(hfontTitle);
    if (hfontChild)
        DeleteObject(hfontChild);
#ifdef DRAG_DROP
    if (hDragMenu)
        DestroyMenu(hDragMenu);
#endif
}

/* MakeWindows() - Make the window panes.
 */
BOOL MakeWindows(void) {
    if (hwndBar[CONTENT] = CreateWindow(szSubtitle, szCaption[CONTENT],
            WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwndFrame, NULL, hInst, NULL)) {

        hwndView = CreateWindow(szStatic, szView,
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            0, 0, 0, 0, hwndBar[CONTENT], NULL, hInst, NULL);

        hwndDesc = CreateWindow(szButton, szDescription,
            WS_CHILD | BS_AUTORADIOBUTTON | WS_VISIBLE | WS_GROUP,
            0, 0, 0, 0, hwndBar[CONTENT], IDM_DESC, hInst, NULL);

        hwndPict = CreateWindow(szButton, szPicture,
            WS_CHILD | BS_AUTORADIOBUTTON | WS_VISIBLE,
            0, 0, 0, 0, hwndBar[CONTENT], IDM_PICT, hInst, NULL);

        if (hwndView && hwndDesc && hwndPict) {
            /* Use the appropriate dialog font */
            PostMessage(hwndBar[CONTENT], WM_SETFONT, hfontChild, TRUE);
            PostMessage(hwndView, WM_SETFONT, hfontChild, TRUE);
            PostMessage(hwndDesc, WM_SETFONT, hfontChild, TRUE);
            PostMessage(hwndPict, WM_SETFONT, hfontChild, TRUE);
            CheckRadioButton(hwndBar[CONTENT], IDM_PICT, IDM_DESC, IDM_DESC);
            EnableWindow(hwndPict, FALSE);
        } else
            goto Error;
    } else
        goto Error;

    if (hwndBar[APPEARANCE] = CreateWindow(szSubtitle, szCaption[APPEARANCE],
            WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hwndFrame, NULL, hInst, NULL)) {

        hwndInsertIcon = CreateWindow(szButton, szInsertIcon,
            WS_CHILD | BS_PUSHBUTTON | WS_VISIBLE,
            0, 0, 0, 0, hwndBar[APPEARANCE], IDM_INSERTICON, hInst, NULL);

        if (hwndInsertIcon) {
            PostMessage(hwndBar[APPEARANCE], WM_SETFONT, hfontChild, TRUE);
            PostMessage(hwndInsertIcon, WM_SETFONT, hfontChild, TRUE);
        } else
            goto Error;
    } else
        goto Error;

    hwndPane[APPEARANCE] = CreateWindow(szPaneClass, NULL,
        WS_BORDER | WS_CHILD | WS_VISIBLE | WS_HSCROLL | WS_VSCROLL,
        0, 0, 0, 0, hwndFrame, NULL, hInst, NULL);

    hwndPane[CONTENT] = CreateWindow(szPaneClass, NULL,
        WS_BORDER | WS_CHILD | WS_VISIBLE | WS_HSCROLL | WS_VSCROLL,
        0, 0, 0, 0, hwndFrame, NULL, hInst, NULL);

    if (!hwndPane[APPEARANCE] || !hwndPane[CONTENT])
        goto Error;

    if (fWin31) {
        (*ESB)(hwndPane[APPEARANCE], SB_HORZ, ESB_DISABLE_BOTH);
        (*ESB)(hwndPane[APPEARANCE], SB_VERT, ESB_DISABLE_BOTH);
        (*ESB)(hwndPane[CONTENT], SB_HORZ, ESB_DISABLE_BOTH);
        (*ESB)(hwndPane[CONTENT], SB_VERT, ESB_DISABLE_BOTH);
    }

    DragAcceptFiles(hwndPane[CONTENT], TRUE);
    return TRUE;

Error:
    if (hwndBar[CONTENT]) {
        if (hwndView)
            DestroyWindow(hwndView);
        if (hwndDesc)
            DestroyWindow(hwndDesc);
        if (hwndPict)
            DestroyWindow(hwndPict);
        DestroyWindow(hwndBar[CONTENT]);
    }
    if (hwndBar[APPEARANCE]) {
        if (hwndInsertIcon)
            DestroyWindow(hwndInsertIcon);
        DestroyWindow(hwndBar[APPEARANCE]);
    }
    if (hwndPane[APPEARANCE])
        DestroyWindow(hwndPane[APPEARANCE]);
    if (hwndPane[CONTENT])
        DestroyWindow(hwndPane[CONTENT]);
    return FALSE;
}

/* SubtitleWndProc() - "Appearance" and "Content" bar window procedure.
 */
long FAR PASCAL SubtitleWndProc(HWND hWnd, unsigned msg, WORD wParam, LONG lParam) {
    PAINTSTRUCT ps;
    RECT    rcCaption;
    int     iPane;

    iPane = (hWnd == hwndBar[CONTENT]);

    switch (msg) {
#ifdef STUPIDITY
        case WM_CTLCOLOR:
            SetTextColor(wParam, GetSysColor(COLOR_BTNTEXT));
            SetBkColor(wParam, GetSysColor(COLOR_BTNFACE));
            UnrealizeObject(hbrBackground);
            return hbrBackground;
            break;
#endif

        case WM_COMMAND:
            switch (wParam) {
                case IDM_INSERTICON:
                    Raise(APPEARANCE);
                    DeletePane(APPEARANCE, FALSE);
                    if (ptyUndo[APPEARANCE] != ICON)
                        lpobj[APPEARANCE] = IconCreateFromFile(szNull);
                    else
                        lpobj[APPEARANCE] = IconClone(lpobjUndo[APPEARANCE]);

                    if (lpobj[APPEARANCE])
                        pty[APPEARANCE] = ICON;

                    if (lpobj[APPEARANCE] && IconDialog(lpobj[APPEARANCE])) {
                        InvalidateRect(hwndPane[APPEARANCE], NULL, TRUE);
                        Dirty();
                    } else {
                        IconDelete(lpobj[APPEARANCE]);
                        pty[APPEARANCE] = NOTHING;
                        lpobj[APPEARANCE] = NULL;
                        SendMessage (hwndPane[APPEARANCE], WM_COMMAND, 
                            IDM_UNDO, 0L);
                    }
                    break;
                    
                case IDM_DESC:
                    if (!IsDlgButtonChecked(hwndBar[CONTENT], IDM_DESC)) 
                        CheckRadioButton(hwndBar[CONTENT], IDM_PICT, 
                                IDM_DESC, IDM_DESC); 
                        
                    /* If Windows 3.1, just disable the scroll bars */
                    if (fWin31) {
                        if (fHScrollEnable)
                            (*ESB)(hwndPane[iPane], SB_HORZ,ESB_DISABLE_BOTH);
                        if (fVScrollEnable)
                            (*ESB)(hwndPane[iPane], SB_VERT,ESB_DISABLE_BOTH);
                    }
                    
                    InvalidateRect(hwndPane[CONTENT], NULL, TRUE);
                    goto defProcess;
                    
                case IDM_PICT:
                    if (!IsDlgButtonChecked(hwndBar[CONTENT], IDM_PICT)
                            && IsWindowEnabled(GetDlgItem(hwndBar[CONTENT], 
                                IDM_PICT)))
                        CheckRadioButton(hwndBar[CONTENT], IDM_PICT, 
                               IDM_DESC, IDM_PICT);
                           
                    /* If Windows 3.1, enable the scroll bars if necessary */
                    if (fWin31) {
                        if (fHScrollEnable)
                            (*ESB)(hwndPane[iPane], SB_HORZ,ESB_ENABLE_BOTH);
                        if (fVScrollEnable)
                            (*ESB)(hwndPane[iPane], SB_VERT,ESB_ENABLE_BOTH);
                    }       
                    
                    InvalidateRect(hwndPane[CONTENT], NULL, TRUE);
                    /* Fall through */                  
                    
                default:
defProcess:
                    if (GetTopWindow(hwndFrame) != hwndPane[iPane]) {
                        BringWindowToTop(hwndPane[iPane]);
                        InvalidateRect(hwndBar[APPEARANCE], NULL, TRUE);
                        InvalidateRect(hwndBar[CONTENT], NULL, TRUE);
                        if ((wParam == IDM_PICT) || (wParam == IDM_DESC))
                            UpdateWindow (hwndPane[CONTENT]);
                    }
            }
            break;

        case WM_LBUTTONDOWN:
            if (GetTopWindow(hwndFrame) != hwndPane[iPane])
                SendMessage(hwndPane[iPane], WM_LBUTTONDOWN, 0, 0L);
            break;

        case WM_PAINT:
            GetClientRect(hWnd, &rcCaption);
            BeginPaint(hWnd, &ps);

            if (GetTopWindow(hwndFrame) == hwndPane[iPane]) {
                SetTextColor(ps.hdc, GetSysColor(COLOR_HIGHLIGHTTEXT));
                SetBkColor(ps.hdc, GetSysColor(COLOR_HIGHLIGHT));
            } else {
                SetTextColor(ps.hdc, GetSysColor(COLOR_WINDOWTEXT));
                SetBkColor(ps.hdc, GetSysColor(COLOR_WINDOW));
            }

            SelectObject(ps.hdc, hfontChild);

            rcCaption.left += cxFudge;
            DrawText(ps.hdc, szCaption[iPane], -1, &rcCaption,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP);

            EndPaint(hWnd, &ps);
            break;

        case WM_SIZE:
            if (iPane == APPEARANCE) {
                if (hwndInsertIcon) {
                    GetClientRect(hWnd, &rcCaption);

                    SetWindowPos(hwndInsertIcon, 0,
                             rcCaption.right - cxInsertIcon, cyFudge,
                             0, 0, SWP_NOSIZE | SWP_NOZORDER);

                    InvalidateRect(hwndBar[APPEARANCE], NULL, TRUE);
                }
            } else {
                if (hwndView) {
                    GetClientRect(hWnd, &rcCaption);
                    SetWindowPos(hwndView, 0,
                             rcCaption.right - cxDesc - cxPict - cxView, cyFudge * 2,
                             0, 0, SWP_NOSIZE | SWP_NOZORDER);

                    SetWindowPos(hwndDesc, 0,
                             rcCaption.right - cxDesc - cxPict, cyFudge,
                             0, 0, SWP_NOSIZE | SWP_NOZORDER);

                    SetWindowPos(hwndPict, 0,
                             rcCaption.right - cxPict, cyFudge,
                             0, 0, SWP_NOSIZE | SWP_NOZORDER);

                    InvalidateRect(hwndBar[CONTENT], NULL, TRUE);
                }
            }
            break;

        default:
            return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    return 0L;
}

int GetTextLen(HDC hdc, LPSTR lpstr) {
    return (int) ((GetTextExtent(hdc, lpstr, lstrlen(lpstr)) & 0xffff) + cxFudge * 2);
}

long FAR PASCAL PaneWndProc(HWND hwnd, unsigned msg, WORD wParam, LONG lParam) {
    BOOL    fFocus;
    LPVOID  lpobjTemp;
    PAINTSTRUCT ps;
    RECT    rc;
    char    szFile[CBPATHMAX];
    int     iOld;
    int     iPane;
    int     iPos;
    int     Max;
    int     Min;
    int     nBar;

    iPane = (hwnd == hwndPane[CONTENT]);

    switch (msg) {
        case WM_HSCROLL:
        case WM_VSCROLL:
            /* If not the content pane in picture mode, break */
            if (pty[iPane] == PICTURE
             && iPane == CONTENT
             && !IsDlgButtonChecked(hwndBar[CONTENT], IDM_PICT))
              break;

            /* Can't scroll anything but cmd line and picture */
            if (pty[iPane] != PICTURE && pty[iPane] != CMDLINK)
                break;

            nBar = (msg == WM_HSCROLL ? SB_HORZ : SB_VERT);
            iOld = iPos = GetScrollPos(hwnd, nBar);

            switch (wParam) {
                case SB_LINEUP:
                    --iPos;
                    break;

                case SB_LINEDOWN:
                    iPos++;
                    break;

                case SB_PAGEUP:
                case SB_PAGEDOWN:
                    GetClientRect(hwnd, &rc);
                    if (wParam == SB_PAGEUP)
                        iPos -= (rc.bottom - rc.top + 1);
                    else
                        iPos += (rc.bottom - rc.top + 1);
                    break;

                case SB_THUMBPOSITION:
                    iPos = (int)lParam;
                    break;
            }

            /* Make sure that iPos is in the range */
            GetScrollRange(hwnd, nBar, &Min, &Max);

            if (iPos < Min)
                iPos = Min;
            if (iPos > Max)
                iPos = Max;

            SetScrollPos(hwnd, nBar, iPos, TRUE);

            if (msg == WM_HSCROLL)
                ScrollWindow(hwnd, iOld - iPos, 0, NULL, NULL);
            else
                ScrollWindow(hwnd, 0, iOld - iPos, NULL, NULL);

            UpdateWindow(hwnd);
            break;

        case WM_LBUTTONDOWN:
            if (GetTopWindow(hwndFrame) != hwnd) {
                BringWindowToTop(hwnd);
                InvalidateRect(hwndBar[APPEARANCE], NULL, TRUE);
                InvalidateRect(hwndBar[CONTENT], NULL, TRUE);
                InvalidateRect(hwndPane[APPEARANCE], NULL, TRUE);
                InvalidateRect(hwndPane[CONTENT], NULL, TRUE);
            }
            break;

        case WM_PAINT:
            GetClientRect(hwnd, &rc);
            BeginPaint(hwnd, (LPPAINTSTRUCT)&ps);
            if (fFocus = (hwndPane[iPane] == GetTopWindow(hwndFrame))) {
                SetTextColor(ps.hdc, GetSysColor(COLOR_HIGHLIGHTTEXT));
                SetBkColor(ps.hdc, GetSysColor(COLOR_HIGHLIGHT));
            } else {
                SetTextColor(ps.hdc, GetSysColor(COLOR_WINDOWTEXT));
                SetBkColor(ps.hdc, GetSysColor(COLOR_WINDOW));
            }

            switch (pty[iPane]) {
                case CMDLINK:   
                    CmlDraw(lpobj[iPane], ps.hdc, &rc,
                        GetScrollPos(hwnd,SB_HORZ), fFocus); 
                    break;
                    
                case PEMBED:    
                    EmbDraw(lpobj[iPane], ps.hdc, &rc, fFocus); 
                    break;
                    
                case ICON:      
                    IconDraw(lpobj[iPane], ps.hdc, &rc, fFocus, 0, 0);  
                    break;
                    
                case PICTURE:   
                    PicDraw(lpobj[iPane], ps.hdc, &rc,
                       GetScrollPos(hwnd, SB_HORZ),
                       GetScrollPos(hwnd, SB_VERT),
                       hwnd == hwndPane[APPEARANCE] ||
                               IsDlgButtonChecked(hwndBar[CONTENT], IDM_PICT),
                       fFocus);
                    break;
                    
                default:        
                    FillRect(ps.hdc, &rc, hbrBackground); 
                    break;
            }
            
            EndPaint(hwnd, (LPPAINTSTRUCT)&ps);
            break;

        case WM_FIXSCROLL:
            GetClientRect(hwnd, &rc);
            lParam = ((DWORD)rc.bottom << 16) | (DWORD)rc.right;

            /* Fall through */

        case WM_SIZE:
            if (pty[iPane] == PICTURE || pty[iPane] == CMDLINK)
                RecalibrateScroll(iPane, lParam);
            break;

        case WM_DESTROY:
            DeletePane(iPane, TRUE);
            break;

        case WM_DROPFILES: {
            BYTE    bKeyState = 0;
#ifdef DRAG_DROP
            POINT   pt;
#endif
            /* Retrieve the file name */
            DragQueryFile(wParam, 0, szDropFile, CBPATHMAX);
#ifdef DRAG_DROP
            DragQueryPoint(wParam, &pt);
#endif
            DragFinish(wParam);

            /* We got dropped on, so bring ourselves to the top */
            BringWindowToTop(hwndFrame);
            BringWindowToTop(hwnd);

            /* See what the user wants us to do */
            bKeyState = ((GetKeyState(VK_SHIFT) < 0) << 2)
                      | ((GetKeyState(VK_CONTROL) < 0) << 1)
                      | ((GetKeyState(VK_MENU) < 0));

            switch (bKeyState) {
                case DRAG_LINK:
                    PostMessage(hwnd, WM_COMMAND, IDM_LINKFILE, 0L);
                    break;

                default:
#ifdef DRAG_DROP
                    GetWindowRect(hwnd, &rc);
                    pt.x += rc.left;
                    pt.y += rc.top;
                    TrackPopupMenu(hDragMenu, 0, pt.x, pt.y, 0, hwnd, NULL);
                    break;
#else
                case DRAG_EMBED:
                    PostMessage(hwnd, WM_COMMAND, IDM_EMBEDFILE, 0L);
                    break;
#endif
            }
            break;
        }

        case WM_LBUTTONDBLCLK:
            /* Alt + Double Click = Properties */
            if (pty[iPane] == PICTURE && GetKeyState(VK_MENU) < 0)
                wParam = IDM_LINKS;
            else {
                if (pty[iPane] == PEMBED) {
                    // If the server is a OLE server, we want to activate in
                    // OLE fashion. But from users perspective it should not
                    // look like an object. So for non-objects double-click
                    // implies show the server. We should try to do the same 
                    // thing while editing ole server files.
                    wParam = IDD_EDIT;
                }
                else
                    wParam  = IDD_PLAY;
            }
            
            msg     = WM_COMMAND;
            lParam  = 0L;

            /* Fall through */

        case WM_COMMAND:
            switch (wParam) {
                case IDM_COPY:
                case IDM_CUT:
                    switch (pty[iPane]) {
                        case PICTURE:
                            PicCopy(lpobj[iPane]);

                        default:
                            if (iPane == APPEARANCE)
                                CopyOther();
                            break;
                    }
                    if (wParam == IDM_COPY)
                        break;

                    /* Fall through to delete the selection */

                case IDM_CLEAR:
                    DeletePane(iPane, FALSE);
                    break;

                case IDM_LINKS:
                    {
                    LONG objtype;

                    OleQueryType(((LPPICT)lpobj[iPane])->lpObject, &objtype);
                    if(objtype == OT_LINK)
                        DialogBoxAfterBlock (hInst, MAKEINTRESOURCE(DTPROP),
                            hwndPane[iPane], lpfnProperties);
                    break;
                    }
                case IDM_LINKFILE:
                    lstrcpy(szFile, szDropFile);
                    wParam = IDM_PASTELINK;
                    goto CreateFromFile;

                case IDM_EMBEDFILE:
                    lstrcpy(szFile, szDropFile);
                    wParam = IDM_PASTE;
                    goto CreateFromFile;

                case IDM_PASTE:
                case IDM_PASTELINK:
                    /* Try to paste a file name from the File Manager */
                    if (iPane == CONTENT) {
                        HANDLE  hdata;
                        LPSTR   lpstrFile;

                        if (IsClipboardFormatAvailable(vcfFileName)) {
                            if (!OpenClipboard(hwndFrame))
                                break;

                            if (!(hdata = GetClipboardData(vcfFileName))
                             || !(lpstrFile = GlobalLock(hdata))) {
                                CloseClipboard();
                                break;
                            }
                            lstrcpy(szFile, lpstrFile);
                            GlobalUnlock(hdata);
                            CloseClipboard();

CreateFromFile:         

#ifdef OLESVR_SUPPORT
                            if (IsOleServerDoc (szFile)) {
                                lpobjTemp = PicFromFile ((wParam==IDM_PASTE),
                                                    szFile);
                                if (!lpobjTemp) {                   
                                    ErrorMessage(E_GET_FROM_CLIPBOARD_FAILED);
                                    break;
                                }
                                goto StuffNewObject;
                            }
                            else {
#endif                              
                                DeletePane(CONTENT, FALSE);
                                if (wParam == IDM_PASTE) {
                                    if (lpobj[CONTENT] = EmbCreate(szFile))
                                        pty[CONTENT] = PEMBED;
                                } else {
                                    if (lpobj[CONTENT] = CmlCreate(szFile, 
                                                                TRUE))
                                    pty[CONTENT] = CMDLINK;
                                }
#ifdef OLESVR_SUPPORT
                            }
#endif                          
                            InvalidateRect(hwndPane[CONTENT], NULL, TRUE);
                            Dirty();

                            if (!pty[APPEARANCE]) {
                                if (lpobj[APPEARANCE] = IconCreateFromFile(szFile)) {
                                    pty[APPEARANCE] = ICON;
                                    InvalidateRect(hwndPane[APPEARANCE], NULL, TRUE);
                                }
                            }
                            break;
                        }
                    }

                    /* Not a file name, try to paste an OLE object */
                    if (!(lpobjTemp = PicPaste(wParam == IDM_PASTE,
                                               szCaption[iPane]))) {
                        ErrorMessage(E_GET_FROM_CLIPBOARD_FAILED);
                        break;
                    }
#ifdef OLESVR_SUPPORT

StuffNewObject:

#endif
                    DeletePane(iPane, FALSE);
                    lpobj[iPane] = lpobjTemp;
                    pty[iPane] = PICTURE;
                    SendMessage(hwndPane[iPane], WM_FIXSCROLL, 0, 0L);
                    InvalidateRect(hwndPane[iPane], NULL, TRUE);
                    Dirty();

                    if (iPane == CONTENT) {
                        EnableWindow(hwndPict, TRUE);
                        if (!pty[APPEARANCE]) {
                            if (lpobj[APPEARANCE] = IconCreateFromObject(((LPPICT)lpobj[iPane])->lpObject)) {
                                pty[APPEARANCE] = ICON;
                                InvalidateRect(hwndPane[APPEARANCE],NULL,TRUE);
                            }
                        }
                    }
                    Dirty();
                    break;

                case IDD_EDIT:          /* Edit the icon form */
                case IDD_PLAY:
                    switch (pty[iPane]) {
                        case CMDLINK:   
                            CmlActivate(lpobj[iPane]);   
                            break;
                            
                        case PEMBED:    
                            EmbActivate(lpobj[iPane], wParam); 
                            break;
                            
                        case PICTURE:   
                            PicActivate(lpobj[iPane], wParam); 
                            break;
                            
                        default:        
                            break;
                    }
                    break;

                case IDD_UPDATE:        /* Update the (link) object */
                    if (pty[iPane] == PICTURE)
                        PicUpdate(lpobj[iPane]);
                    break;

                case IDD_FREEZE:        /* Make the object static */
                    if (pty[iPane] == PICTURE)
                        PicFreeze(lpobj[iPane]);
                    break;

                case IDD_CHANGE:
                    if (pty[iPane] == PICTURE)
                        PicChangeLink(lpobj[iPane]);
                    break;

                case IDM_UNDO:
                    Undo(iPane);
                    break;

                case IDD_AUTO:          /* Change the (link) update options */
                case IDD_MANUAL:
                    if (pty[iPane] == PICTURE
                     && !PicSetUpdateOptions(lpobj[iPane], wParam))
                        break;

                case IDD_LINKDONE:      /* The link update has completed */
                    PostMessage(hwndError, WM_REDRAW, 0, 0L);

                default:
                    break;
            }
            break;

        default:
            return (DefWindowProc(hwnd, msg, wParam, lParam));
    }
    
    return 0L;
}


BOOL FAR SplitterFrame(HWND hWnd, unsigned msg, WORD wParam, LONG lParam) {
    RECT rc;

    switch (msg) {
        case WM_SIZE:
            if (wParam != SIZEICONIC && hwndBar[APPEARANCE]) {
                GetClientRect(hWnd, &rc);

                /* Make sure the splitter bar is still valid */
                xSplit = Constrain(xSplit, rc.right);
                CalcWindows(FALSE);

                /* Invalidate the splitter bar, forcing a repaint */
                rc.left = xSplit - cxSplit / 2 - cxBorder;
                rc.right = xSplit + cxSplit / 2 + cxBorder;
                InvalidateRect(hWnd, &rc, TRUE);
            }
            break;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            RECT        rcBlack;

            BeginPaint(hWnd, &ps);
            GetClientRect(hWnd, &rc);

            SetRect(&rcBlack, xSplit - cxSplit / 2 - cxBorder, rc.top,
                              xSplit + cxSplit / 2 + cxBorder, rc.top + cyHeight + cyBorder);
            FillRect(ps.hdc, &rcBlack, hbrBlack);

            SetRect(&rcBlack, xSplit - cxSplit / 2 - cxBorder, rc.bottom - GetSystemMetrics(SM_CYHSCROLL) + 1,
                              xSplit + cxSplit / 2 + cxBorder, rc.bottom);
            FillRect(ps.hdc, &rcBlack, hbrBlack);

            EndPaint(hWnd, &ps);
            break;
        }

        case WM_GETMINMAXINFO: {
            LPPOINT rgpt = (LPPOINT)lParam;

            rgpt[3].x = cxMinWidth;
            rgpt[3].y = cyHeight * 6;
            break;
        }

        case WM_LBUTTONDOWN: {
            MSG msg1;
            int x, y, dy;
            HDC hdc;
            HCURSOR hcurOld;

            if (IsIconic(hWnd))
                break;

            x  = LOWORD(lParam);
            GetClientRect(hWnd, &rc);
            y  = 0;
            dy = rc.bottom;

            /* Constrain the splitter bar... */
            x = Constrain(x, rc.right);
            hdc = GetDC(hWnd);

            // split bar loop
            PatBlt(hdc, x - cxSplit / 2, y, cxSplit, dy, PATINVERT);
            SetCapture(hWnd);
            hcurOld = SetCursor(hcurSplit);

            while (GetMessage(&msg1, NULL, 0, 0)) {
                if (msg1.message >= WM_MOUSEFIRST && msg1.message <= WM_MOUSELAST) {
                    if (msg1.message == WM_LBUTTONUP || msg1.message == WM_LBUTTONDOWN)
                        break;

                    if (msg1.message == WM_MOUSEMOVE) {
                        ScreenToClient(hWnd, &msg1.pt);
                        x = Constrain(x, rc.right);

                        // erase old
                        PatBlt(hdc, x - cxSplit / 2, y, cxSplit, dy, PATINVERT);

                        // put down new
                        x = Constrain(msg1.pt.x, rc.right);
                        PatBlt(hdc, x - cxSplit / 2, y, cxSplit, dy, PATINVERT);
                    }
                } else {
                    DispatchMessage(&msg1);
                }
            }
            SetCursor(hcurOld);
            ReleaseCapture();

            /* Constrain the splitter bar... */
            x = Constrain(x, rc.right);

            // erase old
            PatBlt(hdc, x - cxSplit / 2, y, cxSplit, dy, PATINVERT);

            ReleaseDC(hWnd, hdc);

            if (msg1.wParam != VK_ESCAPE) {
                xSplit = x;
                CalcWindows(FALSE);
                InvalidateRect(hwndBar[APPEARANCE], NULL, TRUE);
                InvalidateRect(hwndBar[CONTENT], NULL, TRUE);
            }
            break;
        }

        default:
            return FALSE;
    }
    return TRUE;
}

void FAR DeletePane(int iPane, BOOL fDeleteUndo) {
    /* Delete the last Undo object */
    if (lpobjUndo[iPane]) 
        DeletePaneObject (iPane, lpobjUndo[iPane], ptyUndo[iPane]);

    /* If we don't wish to keep an undo, delete the object too! */
    if (fDeleteUndo) {
        DeletePaneObject (iPane, lpobj[iPane], pty[iPane]);     
        ptyUndo[iPane] = NOTHING;
        lpobjUndo[iPane] = NULL;
    } else {
        ptyUndo[iPane] = pty[iPane];
        lpobjUndo[iPane] = lpobj[iPane];
    }
    
//we may want to have this here >>> lpobj[iPane] = NULL;

    /* Handle the buttons and such */
    if (pty[iPane] == PICTURE || pty[iPane] == CMDLINK) {
        char    szUndoName[CBMESSAGEMAX];

        if (fWin31) {
            (*ESB)(hwndPane[iPane], SB_HORZ, ESB_DISABLE_BOTH);
            (*ESB)(hwndPane[iPane], SB_VERT, ESB_DISABLE_BOTH);
        }

        if (pty[iPane] == PICTURE) {
            if (iPane == CONTENT) {
                CheckRadioButton(hwndBar[CONTENT], IDM_PICT, IDM_DESC, IDM_DESC);
                EnableWindow(hwndPict, FALSE);
            }

            /* If the Undo object isn't deleted already, rename it */
            if (!fDeleteUndo) {
                wsprintf(szUndoName, szUndo, (LPSTR)szCaption[iPane]);
                OleRename(((LPPICT)lpobjUndo[iPane])->lpObject, szUndoName);
            }
        }
    }

    lpobj[iPane] = NULL;
    pty[iPane]   = NOTHING;

    if (IsWindow(hwndPane[iPane]))
        InvalidateRect(hwndPane[iPane], NULL, TRUE);
//    Dirty();
}

void RecalibrateScroll(int iPane, DWORD lParam) {
    int     cxDel, cyDel;
    BOOL    bDesc = FALSE;
    LPPICT  lppict = (LPPICT)lpobj[iPane];

    /* Compute the amount of scrolling possible */
    cxDel = lppict->rc.right - lppict->rc.left - (int) (lParam & 0xffff);
    cyDel = lppict->rc.bottom - lppict->rc.top - (int) (lParam >> 16);

    /* Normalize the scroll bar lengths */
    if (cxDel < 0)
        cxDel = 0;

    if (cyDel < 0)
        cyDel = 0;

    /* If Windows 3.1, just disable the scroll bars */
    if (fWin31) {
        if (iPane == CONTENT) {
            bDesc = IsDlgButtonChecked(hwndBar[iPane], IDM_DESC);   
            fHScrollEnable = cxDel;
            fVScrollEnable = cyDel;
        }
        
        (*ESB) (hwndPane[iPane], SB_HORZ,
            (cxDel && !bDesc) ? ESB_ENABLE_BOTH : ESB_DISABLE_BOTH);
        
        (*ESB) (hwndPane[iPane], SB_VERT,
            (cyDel && !bDesc) ? ESB_ENABLE_BOTH : ESB_DISABLE_BOTH);
    }

    /* If not Windows 3.1, if the Delta = 0 the scroll bars vanish! */
    if (cxDel || !fWin31)
        SetScrollRange(hwndPane[iPane], SB_HORZ, 0, cxDel, TRUE);

    if (cyDel || !fWin31)
        SetScrollRange(hwndPane[iPane], SB_VERT, 0, cyDel, TRUE);

    /* Ensure that the thumb is at a meaningful position */
    if (GetScrollPos(hwndPane[iPane], SB_HORZ) > cxDel)
        SetScrollPos(hwndPane[iPane], SB_HORZ, cxDel, TRUE);

    if (GetScrollPos(hwndPane[iPane], SB_VERT) > cyDel)
        SetScrollPos(hwndPane[iPane], SB_VERT, cyDel, TRUE);
}

void Undo(int iPane) {
    DWORD   ot;
    LPPICT  lppict;
    LPVOID  lpobjTemp;
    int     ptyTemp;

    if (pty[iPane] == PICTURE) {

        lppict = lpobj[iPane];

        /* Close the old object */
        if (lppict->lpObject) {
            OleQueryType(lppict->lpObject, &ot);
            if (ot != OT_STATIC)
                Error(OleClose(lppict->lpObject));
        }

        OleRename(lppict->lpObject, szTemp);
    }

    if (ptyUndo[iPane] == PICTURE) {
        lppict = lpobjUndo[iPane];

        /* Try to reconnect the new object if it's a link */
        if (lppict->lpObject) {
            OleQueryType(lppict->lpObject, &ot);

            if (ot == OT_LINK
             && Error(OleReconnect(lppict->lpObject)))
                 ErrorMessage(E_FAILED_TO_RECONNECT_OBJECT);
        }
        OleRename(lppict->lpObject, szCaption[iPane]);
    }

    if (pty[iPane] == PICTURE) {
    char    szUndoName[CBMESSAGEMAX];

        lppict = lpobj[iPane];
        wsprintf(szUndoName, szUndo, (LPSTR)szCaption[iPane]);
        OleRename(lppict->lpObject, szUndoName);
    }

    /* Handle the buttons and enable/disable scroll bars
     */

    /* Going from picture to non-picture, disable all special things */
    if (ptyUndo[iPane] != PICTURE && pty[iPane] == PICTURE) {
        if (iPane == CONTENT) {
            CheckRadioButton(hwndBar[CONTENT], IDM_PICT, IDM_DESC, IDM_DESC);
            EnableWindow(hwndPict, FALSE);
        }
        if (fWin31) {
            (*ESB)(hwndPane[iPane], SB_HORZ, ESB_DISABLE_BOTH);
            (*ESB)(hwndPane[iPane], SB_VERT, ESB_DISABLE_BOTH);
        }
    }

    if (ptyUndo[iPane] == PICTURE || ptyUndo[iPane] == CMDLINK) {
        SendMessage(hwndPane[iPane], WM_FIXSCROLL, 0, 0L);

        if (ptyUndo[iPane] == PICTURE) {
             /* Going from non-picture to picture, enable button */
             if (pty[iPane] != PICTURE && iPane == CONTENT)
                 EnableWindow(hwndPict, TRUE);
        }
    }

    lpobjTemp = lpobj[iPane];
    lpobj[iPane] = lpobjUndo[iPane];
    lpobjUndo[iPane] = lpobjTemp;

    ptyTemp = pty[iPane];
    pty[iPane] = ptyUndo[iPane];
    ptyUndo[iPane] = ptyTemp;

    InvalidateRect(hwndPane[iPane], NULL, TRUE);
    Dirty();
}

void CalcWindows(BOOL fFirst) {
    if (fFirst) {
        HDC hdc;

        /* Figure out the length of the text strings, and all dimensions */
        hdc = GetWindowDC(hwndFrame);
        cxBorder        = GetSystemMetrics(SM_CXBORDER);
        cyBorder        = GetSystemMetrics(SM_CYBORDER);
        cxFudge         = cxBorder * 2;
        cyFudge         = cyBorder * 2;
        cxSplit         = cxBorder * 4;

        cxPict          = GetTextLen(hdc, szPicture) + cxFudge * 2;
        cxDesc          = GetTextLen(hdc, szDescription);
        cxView          = GetTextLen(hdc, szView);
        cxInsertIcon    = GetTextLen(hdc, szInsertIcon) + cxFudge;

        cxMin[CONTENT]    = cxPict + cxDesc + cxView + GetTextLen(hdc, szCaption[CONTENT]) + cxFudge;
        cxMin[APPEARANCE] = cxInsertIcon + GetTextLen(hdc, szCaption[APPEARANCE]) + cxFudge;
        cyHeight          = GetSystemMetrics(SM_CYMENU) + cyFudge * 2;
        ReleaseDC(hwndFrame, hdc);

        cxMinWidth = cxMin[APPEARANCE] + cxMin[CONTENT] + cxSplit + GetSystemMetrics(SM_CXFRAME) + cxFudge;

        /* Compute all the window sizes that we can */
        SetWindowPos(hwndFrame, 0, 0, 0,
                     cxMinWidth + cxFudge * 20, cxMinWidth * 7 / 18,
                     SWP_NOMOVE | SWP_NOZORDER);
        SetWindowPos(hwndInsertIcon, 0, 0, 0,
                     cxInsertIcon - cxFudge, GetSystemMetrics(SM_CYMENU), SWP_NOMOVE | SWP_NOZORDER);
        SetWindowPos(hwndView, 0, 0, 0,
                     cxView, cyHeight - cyFudge, SWP_NOMOVE | SWP_NOZORDER);
        SetWindowPos(hwndPict, 0, 0, 0,
                     cxPict - cxFudge << 1, GetSystemMetrics(SM_CYMENU), SWP_NOMOVE | SWP_NOZORDER);
        SetWindowPos(hwndDesc, 0, 0, 0,
                     cxDesc, GetSystemMetrics(SM_CYMENU), SWP_NOMOVE | SWP_NOZORDER);
    } else {
        RECT rc;

        GetClientRect(hwndFrame, &rc);

        /* Move the windows to the appropriate locations */
        SetWindowPos(hwndBar[APPEARANCE], 0,
                     0, 0, xSplit - cxSplit / 2 - cxBorder, cyHeight, SWP_NOZORDER);

        SetWindowPos(hwndBar[CONTENT], 0, xSplit + cxSplit / 2 + cxBorder, 0,
                     rc.right - (xSplit + cxSplit / 2) + 1 - cxBorder,
                     cyHeight, SWP_NOZORDER);

        SetWindowPos(hwndPane[APPEARANCE], 0,
                     -cxBorder, cyHeight,
                     cxBorder + xSplit - cxSplit / 2,
                     rc.bottom + cyBorder - cyHeight, SWP_NOZORDER);

        SetWindowPos(hwndPane[CONTENT], 0,
                     xSplit + cxSplit / 2, cyHeight,
                     cxBorder + rc.right - (xSplit + cxSplit / 2) + 1,
                     rc.bottom + cyBorder - cyHeight, SWP_NOZORDER);
    }
}

int Constrain(int x, int right) {
    /* Constrain the splitter bar... */
    if (x < cxMin[APPEARANCE] + cxSplit / 2 - 1)
        return cxMin[APPEARANCE] + cxSplit / 2 - 1;
    else if (x > (right - cxMin[CONTENT] - cxSplit / 2 + 1))
        return right - cxMin[CONTENT] - cxSplit / 2 + 1;

    return x;
}

/* CopyOther() - Copies the picture in appearance pane
 *
 * Returns:  none
 */
void CopyOther () {
    HANDLE  hdata;
    
    if (OpenClipboard(hwndFrame)) {
        Hourglass(TRUE);
        EmptyClipboard();
        if (hdata = GetMF())
            SetClipboardData(CF_METAFILEPICT, hdata);
        CloseClipboard();
        Hourglass(FALSE);    
    }
}


void DeletePaneObject (int iPane, LPVOID lpobj, int objType) {

    switch (objType) {
        case CMDLINK:   
            CmlDelete(lpobj);   
            break;
                
        case PEMBED:    
            EmbDelete(lpobj); 
            break;
            
        case ICON:      
            IconDelete(lpobj);  
            break;
            
        case PICTURE:   
            PicDelete(lpobj);
            break;
            
        default:       
            return;
    }
}
