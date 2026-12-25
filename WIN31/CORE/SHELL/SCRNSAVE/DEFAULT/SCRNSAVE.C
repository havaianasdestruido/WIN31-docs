/*
 *  SCRNSAVE.C - default screen saver.
 *
 *  this app makes a IdleWild screen saver compatible with the windows 3.1
 *  screen saver interface.
 *
 *  Usage:      SCRNSAVE.EXE saver.iw [/s] [/c]
 *
 *      the IdleWild screen saver 'saver.iw' will be loaded and told to
 *      screen save.  if '/c' is specifed the savers configure dialog will
 *      be shown.
 *
 *      when the screen saver terminates SCRNSAVE.EXE will terminate too.
 *
 *      if the saver.iw is not specifed or refuses to load then a
 *      builtin 'blackness' screen saver will be used.
 *
 *  Restrictions:
 *
 *      because only one screen saver is loaded, (not all the screen savers
 *      like IdleWild.exe does) the random screen saver will not work correctly
 *
 *  Histroy:
 *      10/15/90        ToddLa      stolen from SOS.C by BradCh
 *
 */

#define WIN31 /* For topmost windows */
#include <windows.h>
#include "strings.h"

#define BUFFER_LEN 255

char    szAppName[BUFFER_LEN];
char    szNoConfigure[BUFFER_LEN];

#define     THRESHOLD   3

#define abs(x)      ( (x)<0 ? -(x) : (x) )

//
// private stuff in IWLIB.DLL
//
HANDLE  hIdleWildDll;
char    szIdleWildDll[] = "IWLIB.DLL";

short (far pascal *FInitScrSave)(HANDLE, HWND);
void  (far pascal *TermScrSave)(void);
void  (far pascal *ScrBlank)(short);
void  (far pascal *ScrSetIgnore)(short);
short (far pascal *ScrLoadServer)(char far *);
short (far pascal *ScrSetServer)(char far *);
void  (far pascal *ScrInvokeDlg)(HANDLE, HWND);

HANDLE  hMainInstance   = NULL;
HWND    hwndApp         = NULL;
HWND    hwndActive      = NULL;
BOOL    fBlankNow       = FALSE;
BOOL    fIdleWild       = FALSE;
short   wmScrSave       = -1;

typedef LONG (FAR PASCAL *LPWNDPROC)(); // pointer to a window procedure

BOOL FInitIdleWild(LPSTR);
BOOL FTermIdleWild(void);
BOOL FInitApp(HANDLE, LPSTR, WORD);
BOOL FTermApp(void);
BOOL FInitDefault(void);
LONG FAR PASCAL _export DefaultProc (HWND, short, WORD, LONG);

BOOL PASCAL WinMain(HANDLE hInstance, HANDLE hPrev, LPSTR szCmdLine, WORD sw)
    {
    MSG msg;

    hMainInstance = hInstance;

    // If we're already running another instance, get out
    if (hPrev != NULL)
        return FALSE;

    if (!FInitApp(hInstance, szCmdLine, sw))
        {
        //MessageBox(NULL, "Cannot initialize!", szAppName, MB_OK);
        return FALSE;
        }

    while (GetMessage(&msg, NULL, 0, 0))
        {
        //
        // IWLIB.DLL will brodcast a message when the screen saving
        // is done.
        //
        if (msg.message == wmScrSave && msg.wParam == FALSE)
            break;

        TranslateMessage(&msg);
        DispatchMessage(&msg);
        }

    return FTermApp();
    }

BOOL FTermApp()
    {
////FTermDefault();
    FTermIdleWild();
    return TRUE;
    }

BOOL FInitApp(HANDLE hInstance, LPSTR szCmdLine, WORD sw)
    {
    LPSTR lpch;

    LoadString(hMainInstance, idsAppName, szAppName, BUFFER_LEN);
    LoadString(hMainInstance, idsNoConfigure, szNoConfigure, BUFFER_LEN);

    //
    //  parse command line looking for switches
    //
    while (*szCmdLine==' ')
        szCmdLine++;

    for (lpch = szCmdLine; *lpch != '\0'; lpch += 1)
        {
        if (*lpch == '/' || *lpch == '-')
            {
            if (lpch[1] == 's' || lpch[1] == 'S')
                fBlankNow = TRUE;
            if (lpch[1] == 'c' || lpch[1] == 'C')
                hwndActive = GetActiveWindow();
            lpch[0]=' ';
            lpch[1]=' ';
            }
        }

    //
    //  try to load the IdleWild screen saver, if none specifed or
    //  we are unable to load it then use the default one.
    //
    if (FInitIdleWild(szCmdLine))
        {
        if (fBlankNow)
            {
            ScrSetIgnore(1);
            ScrBlank(TRUE);
            }
        else
            {
            ScrInvokeDlg(hMainInstance, hwndActive);
            PostQuitMessage(0);
            }
        }
    else if (!fBlankNow || !FInitDefault())
        {
        MessageBox(hwndActive, szNoConfigure, szAppName, MB_OK|MB_ICONEXCLAMATION);
        PostQuitMessage(0);
        }

    return TRUE;
    }

//
//  run-time link to IWLIB.DLL
//
BOOL FInitIdleWild(LPSTR szCmdLine)
    {
    OFSTRUCT of;

    while (*szCmdLine == ' ')
        szCmdLine++;

    if (*szCmdLine == 0)
        return FALSE;

    if (-1 == OpenFile(szIdleWildDll, &of, OF_EXIST | OF_SHARE_DENY_NONE) ||
        -1 == OpenFile(szCmdLine, &of, OF_EXIST | OF_SHARE_DENY_NONE))
        return FALSE;

    if ((hIdleWildDll = LoadLibrary(szIdleWildDll)) <= 32)
        return FALSE;

    FInitScrSave  = GetProcAddress(hIdleWildDll,"FInitScrSave" );
    TermScrSave   = GetProcAddress(hIdleWildDll,"TermScrSave"  );
    ScrBlank      = GetProcAddress(hIdleWildDll,"ScrBlank"     );
    ScrSetIgnore  = GetProcAddress(hIdleWildDll,"ScrSetIgnore" );
    ScrLoadServer = GetProcAddress(hIdleWildDll,"ScrLoadServer");
    ScrSetServer  = GetProcAddress(hIdleWildDll,"ScrSetServer" );
    ScrInvokeDlg  = GetProcAddress(hIdleWildDll,"ScrInvokeDlg" );

    //
    // must be a invalid dll?
    //
    if (!FInitScrSave || !TermScrSave)
        {
        FreeLibrary(hIdleWildDll);
        return FALSE;
        }

    //
    // init iwlib.dll
    //
    if (!FInitScrSave(hMainInstance, NULL))     // NULL hwnd???
        {
        FreeLibrary(hIdleWildDll);
        return FALSE;
        }

    //
    //  load the screen saver on the command line.
    //  if the load fails, abort
    //
    if (!ScrLoadServer(szCmdLine))
        {
        TermScrSave();
        FreeLibrary(hIdleWildDll);
        return FALSE;
        }

    wmScrSave = RegisterWindowMessage("SCRSAVE"); // REVIEW: for win 3.1
    fIdleWild = TRUE;

    return TRUE;
    }

BOOL FTermIdleWild()
    {
    if (fIdleWild)
        {
        TermScrSave();
        FreeLibrary(hIdleWildDll);
        }
    return TRUE;
    }

//
//  init the default screen saver
//
BOOL FInitDefault()
    {
    WNDCLASS    cls;
    HWND        hwnd;

    cls.style           = NULL;
    cls.lpfnWndProc     = (LPWNDPROC)DefaultProc;
    cls.cbClsExtra      = 0;
    cls.cbWndExtra      = 0;
    cls.hInstance       = hMainInstance;
    cls.hIcon           = NULL;
    cls.hCursor         = NULL;
    cls.hbrBackground   = GetStockObject(BLACK_BRUSH);
    cls.lpszMenuName    = NULL;
    cls.lpszClassName   = szAppName;

    if (!RegisterClass(&cls))
        return FALSE;

    hwnd = CreateWindowEx(WS_EX_TOPMOST,szAppName,szAppName,WS_POPUP|WS_VISIBLE,0,0,
        GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN),
        NULL,NULL,hMainInstance,NULL);

    return hwnd != NULL;
    }

LONG FAR PASCAL _export DefaultProc ( HWND hwnd, short msg, WORD wParam, LONG lParam )
    {
    static POINT    ptLast;
    POINT  ptMouse;

    switch(msg)
        {
        case WM_CREATE:
            GetCursorPos(&ptLast);
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            break;

        case WM_ACTIVATE:
        case WM_ACTIVATEAPP:
            if(wParam)
                break;
        case WM_LBUTTONDOWN:
        case WM_MBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_KEYDOWN:
        case WM_CHAR:
            PostMessage(hwnd,WM_CLOSE,0,0L);
            break;

        case WM_MOUSEMOVE:
            GetCursorPos(&ptMouse);
            if (abs(ptMouse.x-ptLast.x) + abs(ptMouse.y-ptLast.y) > THRESHOLD)
                PostMessage(hwnd,WM_CLOSE,0,0L);
            break;

        case WM_SETCURSOR:
            SetCursor(NULL);
            return 0L;
        }

    return DefWindowProc(hwnd,msg,wParam,lParam);
    }
