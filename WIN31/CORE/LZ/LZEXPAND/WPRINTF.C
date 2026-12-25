/*----------------------------------------------------------------------------*\
|   wprintf.c - Routines for using printf windows                              |
|                                                                              |
|   Usage:                                                                     |
|      Call CreatePrintfWindow()  to set up a window for printf messages       |
|      Use  wprintf ()            to put messages in to the window             |
|                                                                              |
|   History:                                                                   |
|       10/02/86 Todd Laney Created                                            |
|       04/14/87 Added new function CreateDebugWin                             |
|       07/08/87 brianc     added iMaxLines parm to CreateDebugWin[dow]        |
|                                                                              |
\*----------------------------------------------------------------------------*/

#define MAXBUFLEN 200         /* Maximum string length for wprintf */
#define DEBUGDX   100         /* Window sizes */
#define DEBUGDY   100
#define DEBUGX    50
#define DEBUGY    50

#define WINHTXT(hwnd)   ((HTXT)GetWindowWord(hwnd,0))
#define WINPTXT(hwnd)   (*WINHTXT(hwnd))

#define FIRST(pTxt) ((pTxt)->iFirst)
#define TOP(pTxt)   (((pTxt)->iFirst + (pTxt)->iTop) % (pTxt)->iMaxLines)
#define LAST(pTxt)  (((pTxt)->iFirst + (pTxt)->iCount-1) % (pTxt)->iMaxLines)
#define INC(pTxt,x) ((x) = ++(x) % (pTxt)->iMaxLines)
#define DEC(pTxt,x) ((x) = --(x) % (pTxt)->iMaxLines)

#define VK(vk)  ((vk) | 0x0100)

#define OFFSETX (pTxt->Tdx/2)
#define OFFSETY 1
#define VARSIZE 1

#ifdef DEBUG
    #define PRIVATE
#else
    #define PRIVATE static
#endif

#define EXPORT
#define PUBLIC

#define BOUND(x,min,max) ((x) < (min) ? (min) : ((x) > (max) ? (max) : (x)))

/*----------------------------------------------------------------------------*\
|                                                                              |
|   i n c l u d e   f i l e s                                                  |
                                                                              |
\*----------------------------------------------------------------------------*/

#include <windows.h>
#include "wprintf.h"

#define  SEEK_CUR 1
#define  SEEK_END 2
#define  SEEK_SET 0

/*----------------------------------------------------------------------------*\
|                                                                              |
|   g l o b a l   v a r i a b l e s                                            |
|                                                                              |
\*----------------------------------------------------------------------------*/
#define QUESIZE   128

typedef int      *PINT;
typedef int FAR *LPINT;

typedef struct {
    int     iLen;
    char    ach[QUESIZE];
}   QUE;

typedef QUE                *PQUE; /* pointer to a char que */
typedef PQUE               *HQUE; /* handle (**) to a char que */

typedef struct {
    int     iLen;
    char    **hText;
}   LINE;

struct TEXT_STRUCT {
    HWND    hwnd;                 /* Window displaying the text */
    int     iFirst;               /* First line in que */
    int     iCount;               /* Number of lines in que */
    int     iTop;                 /* Line at top of window */
    int     iLeft;                /* X offset of the window */
    int     MaxLen;               /* Max String Length */
    int     iMaxLines;            /* max number of LINEs */
    int     iRangeH;
    int     iRangeV;
    HFONT   hFont;                /* Font to draw with */
    int     Tdx,Tdy;              /* Font Size */
    HQUE    hQue;
    int     nTabs;
    PINT    pTabs;
    BOOL    fVisible;             /* Visible bit */
    LINE    arLines[VARSIZE];     /* array of iMaxLines LINEs */
};

typedef struct TEXT_STRUCT *PTXT; /* pointer to a text struct */
typedef PTXT               *HTXT; /* Handle (**) to a text struct */

static int  iSem=0;
static BOOL gbRedraw=TRUE;

static HWND   hwndLast = NULL;
static HANDLE ghModule;
extern BOOL   fDLL;

static char   bufTmp[MAXBUFLEN];        /* intermediate buffer */

static char     szClass[] = "WPRINTF";
static BOOL     fInit = FALSE;

static FARPROC fpfnTabOut;
static FARPROC fpfnTabExt;

static WORD out = 'W';
static int  fhOutput = -1;

/*----------------------------------------------------------------------------*\
|                                                                              |
|   f u n c t i o n   d e f i n i t i o n s                                    |
|                                                                              |
\*----------------------------------------------------------------------------*/

long FAR PASCAL _export PrintfWndProc(HWND, unsigned, WORD, LONG);

PRIVATE BOOL NEAR PASCAL EnQueChar(HTXT hTxt, WORD vk);
PRIVATE int  NEAR PASCAL InsertString (PTXT,char *);
PRIVATE int  NEAR PASCAL ChangeLine(PTXT,int,LPSTR);
PRIVATE void NEAR PASCAL WpfHScroll(HWND,PTXT,int);
PRIVATE void NEAR PASCAL WpfVScroll(HWND,PTXT,int);
PRIVATE BOOL NEAR PASCAL WpfInit(HANDLE);
PRIVATE int  NEAR PASCAL LinesInWpfWindow (HWND);
PRIVATE int  NEAR PASCAL CharsInWpfWindow (HWND);
PRIVATE void NEAR PASCAL WpfSetScrollRange (HWND,BOOL);
PRIVATE void NEAR PASCAL UpdateCursorPos(PTXT pTxt);
PRIVATE void NEAR PASCAL WpfClear(HWND);
PRIVATE void NEAR PASCAL WpfSetFont(HWND,HFONT);
PRIVATE void NEAR PASCAL WpfSetTabs(HWND,int,LPINT);
PRIVATE void NEAR PASCAL TabTextOut(HDC, LPRECT, PSTR, int, PINT, int);
PRIVATE BOOL NEAR PASCAL WpfWrtTTY(HWND hWnd, PSTR pch);

static void NEAR PASCAL MemCopy(LPVOID pDst, LPVOID pSrc, WORD cnt);
static void NEAR PASCAL MemFillW(LPVOID pDst, WORD cnt, WORD w);
static void NEAR PASCAL monWrtTTY(LPSTR sz);

/*----------------------------------------------------------------------------*\
|   WpfPaint(hWnd, hDC )                                                       |
|                                                                              |
|   Description:                                                               |
|       The paint function.                                                    |
|                                                                              |
|   Arguments:                                                                 |
|       hWnd            Window to paint to.                                    |
|       hDC             handle to update region's display context              |
|                                                                              |
|   Returns:                                                                   |
|       nothing                                                                |
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE void NEAR PASCAL
WpfPaint(HWND hwnd, HDC hdc)
{
    PTXT   pTxt;
    int    iQue;
    int    xco;
    int    yco;
    int    iLast;
    RECT   rc;
    RECT   rcClip;

    LockData(0);    /* need from spy DS not loocked! */

    pTxt = WINPTXT(hwnd);
    GetClientRect(hwnd,&rc);
    rc.left += OFFSETX;
    rc.top  += OFFSETY;
    IntersectClipRect (hdc,rc.left,rc.top,rc.right,rc.bottom);
    SetTextColor (hdc,GetSysColor(COLOR_WINDOWTEXT));
    SetBkColor   (hdc,GetSysColor(COLOR_WINDOW));
    if (pTxt->hFont)
        SelectObject (hdc,pTxt->hFont);

    iLast = LAST(pTxt);
    iQue  = TOP(pTxt);
    xco   = OFFSETX - pTxt->iLeft * pTxt->Tdx;
    yco   = OFFSETY;

    rc.left   = xco;
    rc.top    = yco;
    rc.bottom = yco + pTxt->Tdy;

    GetClipBox(hdc,&rcClip);

    for (;;) {
        if (rc.bottom >= rcClip.top) {
            if (pTxt->nTabs > 0) {
                TabTextOut(hdc,&rc,
                    (PSTR)*pTxt->arLines[iQue].hText,
                    pTxt->arLines[iQue].iLen,
                    pTxt->pTabs,pTxt->nTabs);
            }
            else {
                ExtTextOut(hdc,xco,yco,ETO_OPAQUE,&rc,
                   (LPSTR)*pTxt->arLines[iQue].hText,
                   pTxt->arLines[iQue].iLen,NULL);
            }
        }

        if (iQue == iLast)
            break;

        INC(pTxt,iQue);
        yco = rc.top = rc.bottom;
        rc.bottom += pTxt->Tdy;

        if (yco > rcClip.bottom)
             break;
    }

    UnlockData(0);
}

PRIVATE void NEAR PASCAL
TabTextOut(HDC hdc, LPRECT prc, PSTR sz, int len, PINT pTabs, int nTabs)
{
    ExtTextOut(hdc,0,0,ETO_OPAQUE,prc,NULL,0,NULL);

    if (fpfnTabOut)
    {
        // TabbedTextOut(hdc,prc->left,prc->right,sz,len,nTabs,pTabs,0);
        (*fpfnTabOut)(hdc,prc->left,prc->right,(LPSTR)sz,len,nTabs,(LPINT)pTabs,0);
    }
    else
    {
        DrawText(hdc,sz,len,prc,DT_EXPANDTABS | DT_SINGLELINE);
    }
}

/*----------------------------------------------------------------------------*\
|   WpfInit(hInstance)                                                         |
|                                                                              |
|   Description:                                                               |
|     Registers a class for a Printf window.                                   |
|                                                                              |
|   Arguments:                                                                 |
|       hInstance       instance handle of current instance                    |
|                                                                              |
|   Returns:                                                                   |
|       TRUE if successful, FALSE if not                                       |
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE BOOL PASCAL
WpfInit(hInstance)
    HANDLE hInstance;
{
    WNDCLASS rClass;

    if (!fInit) {
        rClass.hCursor        = LoadCursor(NULL,IDC_ARROW);
        rClass.hIcon          = (HICON)NULL;
        rClass.lpszMenuName   = (LPSTR)NULL;
        rClass.lpszClassName  = szClass;
        rClass.hbrBackground  = (HBRUSH)COLOR_WINDOW + 1;
        rClass.hInstance      = hInstance;
        rClass.style          = 0;
        rClass.lpfnWndProc    = PrintfWndProc;
        rClass.cbWndExtra     = sizeof(HTXT);
        rClass.cbClsExtra     = 0;

        RegisterClass(&rClass);

        fpfnTabOut = GetProcAddress(GetModuleHandle("USER"),"TabbedTextOut");
        fpfnTabExt = GetProcAddress(GetModuleHandle("USER"),"GetTabbedTextExtent");

        fInit++;
    }

    return TRUE;
}

/*----------------------------------------------------------------------------*\
|  CreatePrintfWindow (hWnd, pcText,bTiled, iMaxLines)                         |
|                                                                              |
|   Description:                                                               |
|     Creates a tiled window for the depositing of debuging messages.          |
|                                                                              |
|   Arguments:                                                                 |
|     hWnd      - Window handle of the parent window.                          |
|     pcText    - String to appear in the caption bar of the debuging window   |
|     bTiled    - FALSE => window is a popup,  Tiled otherwise.                |
|     iMaxLines - The maximum number of text lines to display in the window    |
|                                                                              |
|   Returns:                                                                   |
|     A window handle of the debuging window, or NULL if a error occured.      |
|                                                                              |
\*----------------------------------------------------------------------------*/
PUBLIC HWND FAR PASCAL
CreatePrintfWindow (hParent,lpchName,bTiled,iMaxLines)
    HWND   hParent;
    LPSTR  lpchName;
    BOOL   bTiled;
    int    iMaxLines;
{
    HWND        hWnd;
    HANDLE      hInstance;
    int         dx,dy;

    dx = GetSystemMetrics (SM_CXSCREEN);
    dy = GetSystemMetrics (SM_CYSCREEN);

    hInstance = GetWindowWord(hParent,GWW_HINSTANCE);
    hWnd = CreatePrintfWin( hParent,
                            hInstance,
                            lpchName,
                            (bTiled ? WS_TILED : WS_POPUP) |
                            WS_VSCROLL | WS_HSCROLL |
                            WS_CAPTION | WS_SYSMENU | WS_SIZEBOX | WS_VISIBLE,
                            CW_USEDEFAULT, 0,
                            dx * 3/4,
                            dy * 3/4,
                            iMaxLines
                          );
    return hWnd;
}

/*----------------------------------------------------------------------------*\
|  CreatePrintfWin (hParent, lpchName, dwStyle, x, y, dx, dy, iMaxLines)       |
|                                                                              |
|   Description:                                                               |
|     Creates a window for the depositing of debuging messages.                |
|                                                                              |
|   Arguments:                                                                 |
|     hWnd      - Window handle of the parent window.                          |
|     hInstance - Module instance handle..                                     |
|     pcName    - String to appear in the caption bar of the debuging window   |
|     dwStyle   - Window style                                                 |
|     x,y       - Location of window                                           |
|     dx,dy     - Size of the window                                           |
|     iMaxLines - The maximum number of text lines to display in the window    |
|                                                                              |
|   Returns:                                                                   |
|     A window handle of the debuging window, or NULL if a error occured.      |
|                                                                              |
\*----------------------------------------------------------------------------*/
PUBLIC HWND FAR PASCAL
CreatePrintfWin (hParent, hInstance, lpchName, dwStyle, x, y, dx, dy, iMaxLines)
    HWND   hParent;
    HANDLE hInstance;
    LPSTR  lpchName;
    DWORD  dwStyle;
    WORD   x ,y;
    WORD   dx,dy;
    int    iMaxLines;
{
    static BOOL bClass = FALSE;   /* Is the class registered */

    HWND   hWnd;

    if (fDLL)
        hInstance = ghModule;

    if (!fInit)
        WpfInit(hInstance);

    hWnd = CreateWindow((LPSTR)szClass,
                        (LPSTR)lpchName,
                        dwStyle,
                        x,y,
                        dx,dy,
                        (HWND)hParent,     /* parent window */
                        (HMENU)NULL,       /* use class menu */
                        (HANDLE)hInstance, /* handle to window instance */
                        (LPSTR)(LONG)iMaxLines
                       );

    return hWnd;
}

/*----------------------------------------------------------------------------*\
|   WpfSetFont (hWnd,hFont)                                                    |
|                                                                              |
|   Description:                                                               |
|                                                                              |
|   Arguments:                                                                 |
|     hWnd      - Window handle of the printf window.                          |
|     hFont     - Font handle                                                  |
|                                                                              |
|   Returns:                                                                   |
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE void NEAR PASCAL
WpfSetFont(hWnd,hFont)
    HWND   hWnd;
    HFONT  hFont;
{
    PTXT       pTxt;
    HDC        hDC;
    TEXTMETRIC tm;

    pTxt  = *(HTXT)GetWindowWord(hWnd,0);
    pTxt->hFont = hFont;
    /* Find out the size of a Char in the font */
    hDC = GetDC (hWnd);
    if (hFont)
        SelectObject (hDC,hFont);
    GetTextMetrics (hDC,(LPTEXTMETRIC)&tm);
    pTxt->Tdy = tm.tmHeight;
    pTxt->Tdx = tm.tmAveCharWidth;
    ReleaseDC (hWnd,hDC);
    InvalidateRect(hWnd,NULL,TRUE);
    WpfSetScrollRange(hWnd,TRUE);
}

/*----------------------------------------------------------------------------*\
|   WpfSetupMenu (hWnd)                                                        |
|                                                                              |
|   Description:                                                               |
|                                                                              |
|       adds the following the the system menu of a WinPrintf window           |
|                                                                              |
|       Font.Fixed                                                             |
|       Font.System                                                            |
|       Output.Clear                                                           |
|       Output.Window                                                          |
|       Output.Com1                                                            |
|       Output.wpf.out                                                         |
|       Output.none                                                            |
|                                                                              |
|   Arguments:                                                                 |
|     hWnd      - Window handle of the printf window.                          |
|                                                                              |
|   Returns:                                                                   |
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE void NEAR PASCAL
WpfSetupMenu(HWND hwnd)
{
    HMENU hmenu,hmenu1,hmenu2;

    if (hmenu = GetSystemMenu(hwnd,0))
    {
        hmenu1 = CreateMenu();
        ChangeMenu(hmenu1,0,"System" ,WPF_FONT_SYSTEM,MF_APPEND|MF_STRING);
        ChangeMenu(hmenu1,0,"Fixed"  ,WPF_FONT_FIXED ,MF_APPEND|MF_STRING);

        hmenu2 = CreateMenu();
        ChangeMenu(hmenu2,0,"Clear"  ,WPF_CLEAR_WIN,  MF_APPEND|MF_STRING);
        ChangeMenu(hmenu2,0,"Window" ,WPF_OUTPUT_WIN ,MF_APPEND|MF_STRING);
        ChangeMenu(hmenu2,0,"Com1"   ,WPF_OUTPUT_COM1,MF_APPEND|MF_STRING);
        ChangeMenu(hmenu2,0,"Monitor",WPF_OUTPUT_MONITOR,MF_APPEND|MF_STRING);
        ChangeMenu(hmenu2,0,"WPF.OUT",WPF_OUTPUT_FILE,MF_APPEND|MF_STRING);
        ChangeMenu(hmenu2,0,"None"   ,WPF_OUTPUT_NONE,MF_APPEND|MF_STRING);
        
        ChangeMenu(hmenu, 0,NULL     ,0            ,MF_APPEND|MF_SEPARATOR);
        ChangeMenu(hmenu, 0,"Font"   ,hmenu1       ,MF_APPEND|MF_POPUP);
        ChangeMenu(hmenu, 0,"Output" ,hmenu2       ,MF_APPEND|MF_POPUP);
    }
}

/*----------------------------------------------------------------------------*\
|   WpfClear(hWnd)                                                             |
|                                                                              |
|   Clear all text from the window                                             |                                                |
|   Arguments:                                                                 |
|       hWnd            window handle for the Degubing window                  |
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE void NEAR PASCAL
WpfClear(hWnd)
    HWND hWnd;
{
    int   i,iQue;
    PTXT  pTxt;
    HTXT  hTxt;

    hTxt  = (HTXT)GetWindowWord(hWnd,0);

    iQue = FIRST(*hTxt);
    for (i=0; i < (*hTxt)->iCount; i++,INC(*hTxt,iQue))
      if ((*hTxt)->arLines[iQue].hText != NULL)
         LocalFree ((HANDLE)(*hTxt)->arLines[iQue].hText);

    pTxt = *hTxt;
    pTxt->iFirst            = 0;       /* Set the que up to have 1 NULL line */
    pTxt->iCount            = 1;
    pTxt->iTop              = 0;
    pTxt->iLeft             = 0;
    pTxt->MaxLen            = 0;
    pTxt->arLines[0].hText  = NULL;
    pTxt->arLines[0].iLen   = 0;

    InvalidateRect (hWnd,NULL,TRUE);
    WpfSetScrollRange(hWnd,TRUE);
    UpdateWindow (hWnd);
}

/*----------------------------------------------------------------------------*\
|   WpfSetTabs(hWnd,nTabs,pTabs)                                               |
|                                                                              |
|   Clear all text from the window                                             |                                                |
|   Arguments:                                                                 |
|       hWnd            window handle for the Degubing window                  |
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE void NEAR PASCAL
WpfSetTabs(HWND hwnd, int nTabs, LPINT pTabs)
{
    PTXT  pTxt;
    HTXT  hTxt;
    int   i;

    hTxt = (HTXT)GetWindowWord(hwnd,0);
    pTxt = (PTXT)LocalLock((HANDLE)hTxt);

    if (pTxt->pTabs)
        LocalFree((HANDLE)pTxt->pTabs);

    pTxt->pTabs = (PINT)LocalAlloc(LPTR,nTabs * sizeof(int));
    pTxt->nTabs = nTabs;

    if (pTxt->pTabs) {
        for (i=0; i<nTabs; i++)
            pTxt->pTabs[i] = *pTabs++;
    }

    LocalUnlock((HANDLE)hTxt);
}

/*----------------------------------------------------------------------------*\
|                                                                              |
|   w i n d o w   p r o c s                                                    |
|                                                                              |
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
|   PrintfWndProc( hWnd, uiMessage, wParam, lParam )                               |
|                                                                              |
|   Description:                                                               |
|       The window proc for the debuging window.  This processes all           |
|       of the window's messages.                                              |
|                                                                              |
|   Arguments:                                                                 |
|       hWnd            window handle for the parent window                    |
|       uiMessage       message number                                         |
|       wParam          message-dependent                                      |
|       lParam          message-dependent                                      |
|                                                                              |
|   Returns:                                                                   |
|       0 if processed, nonzero if ignored                                     |
|                                                                              |
\*----------------------------------------------------------------------------*/
PUBLIC long FAR PASCAL _export
PrintfWndProc( hWnd, uiMessage, wParam, lParam )
    HWND     hWnd;
    unsigned uiMessage;
    WORD     wParam;
    long     lParam;
{
    PAINTSTRUCT rPS;
    PTXT        pTxt;
    HTXT        hTxt;
    int         iMaxLines;

    hTxt  = WINHTXT(hWnd);
    pTxt  = *hTxt;

    #define lpCreate ((LPCREATESTRUCT)lParam)

    switch (uiMessage) {
        case WM_CREATE:
            iMaxLines = (int)((long)(lpCreate->lpCreateParams));

            hTxt = (HTXT)LocalAlloc(LHND,sizeof(struct TEXT_STRUCT)+(iMaxLines-VARSIZE)*sizeof(LINE));

            if (!hTxt)
                return 0L;

            pTxt=*hTxt;
            pTxt->hwnd              = hWnd;
            pTxt->iFirst            = 0;       /* Set the que up to have 1 NULL line */
            pTxt->iCount            = 1;
            pTxt->iTop              = 0;
            pTxt->iLeft             = 0;
            pTxt->MaxLen            = 0;
            pTxt->iMaxLines         = iMaxLines;
            pTxt->nTabs             = 0;
            pTxt->fVisible          = TRUE;
            if (lpCreate->style & WPF_CHARQUE)
                pTxt->hQue          = (HQUE)LocalAlloc(LHND,sizeof(QUE));
            else
                pTxt->hQue          = NULL;
            pTxt->arLines[0].hText  = NULL;
            pTxt->arLines[0].iLen   = 0;

            SetWindowWord(hWnd,0,(WORD)hTxt); /* Store the structure pointer with the
                                                 window handle */
            WpfSetFont(hWnd,NULL);
            WpfSetupMenu(hWnd);
            return 0L;

        case WM_DESTROY: {
            int i,iQue;
            HTXT  hTxt  = (HTXT)GetWindowWord(hWnd,0);

            if (hwndLast == hWnd)
                hwndLast = NULL;

            iQue = FIRST(*hTxt);
            for (i=0; i < (*hTxt)->iCount; i++,INC(*hTxt,iQue))
              if ((*hTxt)->arLines[iQue].hText != NULL)
                 LocalFree ((HANDLE)(*hTxt)->arLines[iQue].hText);

            if ((*hTxt)->hQue)
                LocalFree ((HANDLE)(*hTxt)->hQue);
            if ((*hTxt)->pTabs)
                LocalFree ((HANDLE)(*hTxt)->pTabs);
            LocalFree ((HANDLE)hTxt);
            break;
        }

        case WM_SETREDRAW:
            if (pTxt->fVisible = wParam)
                WpfSetScrollRange (hWnd,TRUE);
            break;

        case WM_INITMENUPOPUP:
            if (HIWORD(lParam) != 0)        // is is the system menu?
            {
                CheckMenuItem(wParam, WPF_OUTPUT_WIN,
                    out == 'W' ? MF_CHECKED : MF_UNCHECKED);
                CheckMenuItem(wParam, WPF_OUTPUT_COM1,
                    out == 'C' ? MF_CHECKED : MF_UNCHECKED);
                CheckMenuItem(wParam, WPF_OUTPUT_FILE,
                    out == '>' ? MF_CHECKED : MF_UNCHECKED);
                CheckMenuItem(wParam, WPF_OUTPUT_MONITOR,
                    out == '2' ? MF_CHECKED : MF_UNCHECKED);
                CheckMenuItem(wParam, WPF_OUTPUT_NONE,
                    out == '!' ? MF_CHECKED : MF_UNCHECKED);
                CheckMenuItem(wParam, WPF_FONT_SYSTEM,
                    pTxt->hFont == NULL ? MF_CHECKED : MF_UNCHECKED);
                CheckMenuItem(wParam, WPF_FONT_FIXED,
                    pTxt->hFont != NULL ? MF_CHECKED : MF_UNCHECKED);
            }
            break;

        case WM_SYSCOMMAND:
            switch (wParam & 0xFFF0)
            {
                case WPF_CLEAR_WIN:
                    WinPrintf("%CLS");
                    break;

                case WPF_OUTPUT_NONE:
                    WinPrintf("%!");
                    break;

                case WPF_OUTPUT_WIN:
                    WinPrintf("%W");
                    break;

                case WPF_OUTPUT_MONITOR:
                    WinPrintf("%2");
                    break;

                case WPF_OUTPUT_FILE:
                    WinPrintf("%>WPF.OUT");
                    break;

                case WPF_OUTPUT_COM1:
                    WinPrintf("%C");
                    break;

                case WPF_FONT_SYSTEM:
                    WpfSetFont(hWnd,NULL);
                    break;

                case WPF_FONT_FIXED:
                    WpfSetFont(hWnd,GetStockObject(SYSTEM_FIXED_FONT));
                    break;
            }
            break;

        case WPF_SETNLINES:
            return 0L;

        case WPF_GETNLINES:
            return pTxt->iMaxLines;

        case WPF_GETFONT:
            return pTxt->hFont;

        case WPF_SETFONT:
            WpfSetFont(hWnd,wParam);
            return 0L;

        case WPF_CLEAR:
            WpfClear(hWnd);
            return 0L;

        case WPF_SETTABS:
            WpfSetTabs(hWnd,wParam,(LPINT)lParam);
            return 0L;

        case WM_SIZE:
            if (!iSem && pTxt->fVisible) {
               iSem++;
               WpfSetScrollRange (hWnd,TRUE);
               UpdateCursorPos(pTxt);
               iSem--;
            }
            return 0L;
            break;

        case WM_VSCROLL:
            switch (wParam) {
               case SB_LINEDOWN:
                  WpfVScroll (hWnd,pTxt,1);
                  break;
               case SB_LINEUP:
                  WpfVScroll (hWnd,pTxt,-1);
                  break;
               case SB_PAGEUP:
                  WpfVScroll (hWnd,pTxt,-LinesInWpfWindow(hWnd));
                  break;
               case SB_PAGEDOWN:
                  WpfVScroll (hWnd,pTxt,LinesInWpfWindow(hWnd));
                  break;
               case SB_THUMBTRACK:
                  WpfVScroll (hWnd,pTxt,LOWORD(lParam)-pTxt->iTop);
                  break;

               case SB_THUMBPOSITION:
                  WpfVScroll (hWnd,pTxt,LOWORD(lParam)-pTxt->iTop);
               case SB_ENDSCROLL:
                  WpfSetScrollRange(hWnd,TRUE);
                  UpdateCursorPos(pTxt);
                  break;
            }
            return 0L;
            break;

        case WM_HSCROLL:
            switch (wParam) {
               case SB_LINEDOWN:
                  WpfHScroll (hWnd,pTxt,1);
                  break;
               case SB_LINEUP:
                  WpfHScroll (hWnd,pTxt,-1);
                  break;
               case SB_PAGEUP:
                  WpfHScroll (hWnd,pTxt,-CharsInWpfWindow(hWnd));
                  break;
               case SB_PAGEDOWN:
                  WpfHScroll (hWnd,pTxt,CharsInWpfWindow(hWnd));
                  break;
               case SB_THUMBTRACK:
                  WpfHScroll (hWnd,pTxt,LOWORD(lParam)-pTxt->iLeft);
                  break;

               case SB_THUMBPOSITION:
                  WpfHScroll (hWnd,pTxt,LOWORD(lParam)-pTxt->iLeft);
               case SB_ENDSCROLL:
                  WpfSetScrollRange(hWnd,TRUE);
                  UpdateCursorPos(pTxt);
                  break;
            }
            return 0L;
            break;

        case WM_PAINT:
            BeginPaint(hWnd,&rPS);
            if (pTxt->fVisible)
                WpfPaint (hWnd,rPS.hdc);
            EndPaint(hWnd,&rPS);
            return 0L;

        case WM_KEYDOWN:
            switch (wParam) {
               case VK_UP:    PostMessage (hWnd,WM_VSCROLL,SB_LINEUP,0L);   break;
               case VK_DOWN:  PostMessage (hWnd,WM_VSCROLL,SB_LINEDOWN,0L); break;
               case VK_PRIOR: PostMessage (hWnd,WM_VSCROLL,SB_PAGEUP,0L);   break;
               case VK_NEXT:  PostMessage (hWnd,WM_VSCROLL,SB_PAGEDOWN,0L); break;

               case VK_HOME:  PostMessage (hWnd,WM_HSCROLL,SB_PAGEUP,0L);   break;
               case VK_END:   PostMessage (hWnd,WM_HSCROLL,SB_PAGEDOWN,0L); break;
               case VK_LEFT:  PostMessage (hWnd,WM_HSCROLL,SB_LINEUP,0L);   break;
               case VK_RIGHT: PostMessage (hWnd,WM_HSCROLL,SB_LINEDOWN,0L); break;
            }
            return 0L;
            break;

        case WM_SETFOCUS:
            if (pTxt->hQue)
            {
                CreateCaret(hWnd,0,1,pTxt->Tdy);
                UpdateCursorPos(pTxt);
                ShowCaret(hWnd);
            }
            return 0L;

        case WM_KILLFOCUS:
            if (pTxt->hQue)
                DestroyCaret();
            return 0L;

        case WM_CHAR:
            EnQueChar(hTxt,wParam);
            return 0L;
            break;

        case WM_KEYUP:
            switch (wParam) {
               case VK_F3:
                  EnQueChar(hTxt,VK(wParam));
                  break;

               case VK_UP:
               case VK_DOWN:
               case VK_PRIOR:
               case VK_NEXT:
                  PostMessage (hWnd,WM_VSCROLL,SB_ENDSCROLL,0L);
                  break;

               case VK_HOME:
               case VK_END:
               case VK_LEFT:
               case VK_RIGHT:
                  PostMessage (hWnd,WM_HSCROLL,SB_ENDSCROLL,0L);
                  break;
            }
            return 0L;
            break;
    }
    return DefWindowProc(hWnd,uiMessage,wParam,lParam);
}

/*----------------------------------------------------------------------------*\
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE void NEAR PASCAL
WpfVScroll (hWnd,pTxt,n)
    HWND hWnd;
    PTXT pTxt;
    int  n;
{
    RECT rect;
    int  iRange;

    /* GetScrollRange (hWnd,SB_VERT,&iMinPos,&iMaxPos); */
    iRange = pTxt->iRangeV;
    GetClientRect (hWnd,&rect);
    rect.left += OFFSETX;
    rect.top  += OFFSETY;

    n = BOUND(pTxt->iTop+n,0,iRange) - pTxt->iTop;
    pTxt->iTop += n;
    ScrollWindow (hWnd,0,-n*pTxt->Tdy,&rect,&rect);
    SetScrollPos (hWnd,SB_VERT,pTxt->iTop,gbRedraw);
    UpdateWindow(hWnd);
}

/*----------------------------------------------------------------------------*\
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE void NEAR PASCAL
WpfHScroll (hWnd,pTxt,n)
    HWND hWnd;
    PTXT pTxt;
    int  n;
{
    RECT rect;
    int  iRange;

    /* GetScrollRange (hWnd,SB_HORZ,&iMinPos,&iMaxPos); */
    iRange = pTxt->iRangeH;
    GetClientRect (hWnd,&rect);
    rect.left += OFFSETX;
    rect.top  += OFFSETY;

    n = BOUND(pTxt->iLeft+n,0,iRange) - pTxt->iLeft;
    pTxt->iLeft += n;
    ScrollWindow (hWnd,-n*pTxt->Tdx,0,&rect,&rect);
    SetScrollPos (hWnd,SB_HORZ,pTxt->iLeft,gbRedraw);
    UpdateWindow(hWnd);
}

/*----------------------------------------------------------------------------*\
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE int NEAR PASCAL
LinesInWpfWindow (hWnd)
    HWND hWnd;
{
    RECT rRect;
    PTXT pTxt;
    int  iLines;

    pTxt = *(HTXT)GetWindowWord (hWnd,0);
    GetClientRect(hWnd,&rRect);
    iLines = 0;
    if (pTxt) {
       iLines = (rRect.bottom-rRect.top-OFFSETY) / pTxt->Tdy;
       iLines = min(iLines,pTxt->iMaxLines);
    }
    return iLines;
}

/*----------------------------------------------------------------------------*\
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE int NEAR PASCAL
CharsInWpfWindow (hWnd)
    HWND hWnd;
{
    RECT rRect;
    PTXT pTxt;

    pTxt = *(HTXT)GetWindowWord (hWnd,0);
    GetClientRect(hWnd,&rRect);
    return pTxt ? (rRect.right-rRect.left-OFFSETX) / pTxt->Tdx : 0;
}

/*
 *   __WinAssert(szFile, iLine)
 *
 *   Description:
 *       called when a WinAssert has trigered
 *
 *   Arguments:
 *       szFile          file name of assert
 *       iLine           line number of assert
 *
 *   Return Value:  0
 *
 */
int FAR PASCAL __WinAssert(LPSTR szFile, int iLine)
{
    int     id;
    extern  pascal DosExit();
    extern  pascal Int3();

    wsprintf(bufTmp,"%ls : %d",szFile,iLine);
    id = MessageBox(NULL,bufTmp,"WinAssert",MB_ABORTRETRYIGNORE | MB_TASKMODAL |
            MB_ICONEXCLAMATION | MB_DEFBUTTON3 /*|MB_SYSTEMMODAL*/ );
    switch (id)
    {
        case IDABORT:
            _asm    mov ax,4cffh
            _asm    int 21h
            break;

        case IDRETRY:
            _asm    int 3
            break;

        case IDIGNORE:
            break;
    }
    return 0;
}


/*-------------------------------------------------------------------------*\
|   WinPrintf (str,...)                                                     |
|                                                                           |
|   Description:                                                            |
|       Writes formated string to either window or com1                     |
|       follows the normal C printf definition.                             |
|                                                                           |
|   special string format:                                                  |
|       %W      - Enable output to window                                   |
|       %C      - Enable output to COM1:                                    |
|       %!      - Turn off output                                           |
|       %>file  - Write output to file                                      |
|       %>>file - Append output to file                                     |
|       %2      - Output to secondary Monitor (ingnored if none)            |
|                                                                           |
|       %M      - place output in a Message Box                             |
|       %A      - place output in a Assert Box                              |
|                                                                           |
|   Arguments:                                                              |
|       hWnd            window handle for the Debugging window              |
|       str             printf control string                               |
|       ...             extra parameters as required by the contol string   |
|                                                                           |
|   Return Value:                                                           |
|       Number of chars output (IDOK/IDCANCEL, for %M)                      |
|                                                                           |
\*-------------------------------------------------------------------------*/
PUBLIC int FAR cdecl wpfDbgOut(format,...)
    LPSTR format;
{
    return vWinPrintf(format,(LPSTR)(&format+1));
}

PUBLIC int FAR cdecl WinPrintf(format,...)
    LPSTR format;
{
    return vWinPrintf(format,(LPSTR)(&format+1));
}

PUBLIC int FAR cdecl vWinPrintf(format,pargs)
    LPSTR format;
    LPSTR pargs;
{
    HWND        hwnd;

    WORD    ret;
    PSTR    szTitle = "WinPrintf";
    LPSTR   p,q;
    int     dy;
    char    save;
    int     fh;
    #define COM1_FH (3)

    if (*format == '%')
    {
        switch (format[1])
        {
            case 'A':
                {
                LPSTR szFile;
                int   iLine;

                szFile = *((LPSTR FAR *)pargs)++;
                iLine  = *((int FAR *)pargs)++;

                __WinAssert(szFile,iLine);
                }
                return 0;

            case 'M':
                format += 2;
                wvsprintf(bufTmp,format,pargs);
                ret = MessageBox(NULL,bufTmp,szTitle,MB_YESNOCANCEL | MB_ICONEXCLAMATION);
                return ret;

            case '>':
                if (fhOutput != -1)
                    _lclose(fhOutput);

                fhOutput = -1;

                if (format[2] == '>')  /* handle >> */
                    fhOutput = OpenFile(format+3,(OFSTRUCT*)bufTmp,OF_WRITE);

                if (fhOutput == -1)
                    fhOutput = OpenFile(format+2,(OFSTRUCT*)bufTmp,OF_CREATE|OF_WRITE);

                if (fhOutput != -1)
                {
                    out = '>';
                   _llseek(fhOutput,0L,SEEK_END);
                }
                else
                {
                    MessageBeep(0);
                }
                return 0;

            case 'C':
                if ( format[2] == 'L' && format[3] == 'S')
                {
                    if(out == 'W' && IsWindow(hwndLast))
                        WpfClear(hwndLast);
                    else if (out=='2')
                        monWrtTTY("\x1b[2J");
                    return 0;
                }
            case '2':
            case 'W':
            case '!':
                out = format[1];
                format += 2;

                if (fhOutput != -1)
                    _lclose(fhOutput);
                fhOutput = -1;
                break;

            case 'T':       // Tabs

            default:
                ;
        }
    }

    if (!*format)
        return 0;

    ret = wvsprintf(bufTmp,format,pargs);

    switch (out)
    {
        default:
        case '!':
            break;
            
        case '2':
            monWrtTTY(bufTmp);
            break;

        case 'W':
            hwnd = hwndLast;

            if (!hwnd || !IsWindow(hwnd))
            {
                dy = GetSystemMetrics(SM_CYSCREEN) / 5;
                #define NLINES 150
                hwnd = CreatePrintfWin (NULL,
                        GetWindowWord(GetActiveWindow(),GWW_HINSTANCE)
                        ,szTitle
                        ,WS_OVERLAPPEDWINDOW | WS_VSCROLL | WS_HSCROLL | WS_VISIBLE
                        ,0,GetSystemMetrics(SM_CYSCREEN)-dy,GetSystemMetrics(SM_CXSCREEN),dy
                        ,NLINES
                    );
            }
            WpfWrtTTY(hwnd, bufTmp);
            break;

        case '>':
            fh = fhOutput;
            goto write;
        case 'C':
            fh = COM1_FH;
write:
            /* output to COM1:, but must convert \n's to \n\r's;
             * code below is designed to minimize calls to write()
             */
            for (p = q = bufTmp; *p != 0; p++)
            {
                    /* e.g. bufTmp="hello\nabc", q->'h', p->'\n' */
                    if (*p == '\n')
                    {
                            /* hack: temporarily replace next char by \r */
                            save = *++p;            /* remember it */
                            p[0] = '\n';              /* replace by \r */
                            p[-1]= '\r';              /* replace by \r */
                            _lwrite(fh, q, p - q + 1);
                            q = p;                  /* for next write() */
                            *p-- = save;            /* un-hack */
                            *p   = '\n';
                    }
            }
            if (p > q)              /* any part of <bufTmp> left to write */
                    _lwrite(fh, q, p - q);
            break;
    }
    return ret;
}

/*----------------------------------------------------------------------------*\
|   wprintf (hWnd,str,...)                                                     |
|                                                                              |
|   Description:                                                               |
|       Writes data into the window hWnd (hWnd must be created with            |
|       CreateDebugWindow ())                                                  |
|       follows the normal C printf definition.                                |
|                                                                              |
|   Arguments:                                                                 |
|       hWnd            window handle for the Degubing window                  |
|       str             printf control string                                  |
|       ...             extra parameters as required by the contol string      |
|                                                                              |
|   NOTE: if hWnd == NULL text will be printed in the window used in the last  |
|         call to WpfPrintf.                                                 |
\*----------------------------------------------------------------------------*/
PUBLIC int FAR cdecl
wprintf (hWnd,format,...)
    HWND  hWnd;
    LPSTR format;
{
    return vwprintf (hWnd,format,(LPSTR)(&format+1));
}

PUBLIC int FAR cdecl
vwprintf (hWnd,format,lpi)
    HWND  hWnd;
    LPSTR format;
    LPSTR lpi;
{
    int   iRet;

    LockData(0);
    iRet = wvsprintf(bufTmp,format,lpi);
    UnlockData(0);

    if (!WpfWrtTTY(hWnd, bufTmp))
        return 0;

    return iRet;       /* return the count of arguments printed */
}


/* WpfWrtTTY(hWnd, pch)
 *
 * Write <pch> to wprintf window <hWnd>.
 *
 */
PRIVATE BOOL NEAR PASCAL
WpfWrtTTY(hWnd, pch)
    HWND  hWnd;
    PSTR  pch;
{
    RECT  rect;
    int   iLine;
    PTXT  pTxt;
    HTXT  hTxt;

    if (!hWnd) hWnd = hwndLast;

    if (!hWnd || !IsWindow(hWnd))
        return FALSE;  /* fail if bad window handle */

    hwndLast = hWnd;

    hTxt = (HTXT)GetWindowWord (hWnd,0);
    pTxt = (PTXT)LocalLock((HANDLE)hTxt);

    iLine = pTxt->iCount - pTxt->iTop;
    /*
     *  invalidate the last line to the bottom of window so
     *  new text will be painted.
     */
    if (pTxt->fVisible)
    {
        GetClientRect(hWnd,&rect);
        rect.top += (iLine-1) * pTxt->Tdy;
        InvalidateRect (hWnd,&rect,FALSE);
    }

    InsertString (pTxt,pch);  /* Insert text in the que */
    iLine = (pTxt->iCount - pTxt->iTop) - iLine;

    if (iLine > 0 && pTxt->fVisible) {
        WpfSetScrollRange (hWnd,FALSE);
        WpfVScroll (hWnd,pTxt,pTxt->iCount);  /* scroll all the way to bottom */
    }
#if 0
    else {
        WpfSetScrollRange (hWnd,TRUE);
    }
#endif

    if (pTxt->fVisible) {
        UpdateCursorPos(pTxt);
        UpdateWindow (hWnd);
    }

    LocalUnlock((HANDLE)hTxt);
    return TRUE;
}

/*----------------------------------------------------------------------------*\
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE void WpfMaxLen(PTXT pTxt)
{
    int    iQue;
    int    iLast;
    int    iLen;
    HDC    hdc;

    hdc = GetDC(NULL);

    if (pTxt->hFont)
        SelectObject (hdc,pTxt->hFont);

    iLast = LAST(pTxt);
    iQue  = TOP(pTxt);
    pTxt->MaxLen = 0;
    for (;;) {
        iLen = pTxt->arLines[iQue].iLen;

#if 0
        if (pTxt->nTabs && fpfnTabExt)
            dwLen = (*fpfnTabExt)(hdc,(LPSTR)*pTxt->arLines[iQue].hText,iLen,pTxt->nTabs,(LPINT)pTxt->pTabs);
        else
            dwLen = GetTextExtent(hdc,(LPSTR)*pTxt->arLines[iQue].hText,iLen);
        iLen = LOWORD(dwLen) / pTxt->Tdx + 1;
#endif
        if (iLen > pTxt->MaxLen)
            pTxt->MaxLen = iLen;
        if (iQue == iLast) break;
        INC(pTxt,iQue);
    }

    ReleaseDC(NULL,hdc);
}

PRIVATE void NEAR PASCAL
WpfSetScrollRange (hWnd,bRedraw)
    HWND hWnd;
    BOOL bRedraw;
{
    PTXT pTxt;
    int  iRange;

    if ((pTxt = *(HTXT)GetWindowWord (hWnd,0)) && pTxt->fVisible) {
        gbRedraw = bRedraw;
        /* Update the scroll bars */

        iRange = pTxt->iCount - LinesInWpfWindow(hWnd) + 1;

        if (pTxt->arLines[LAST(pTxt)].iLen == 0);
            iRange -= 1;

        if (iRange < 0) iRange = 0;
        pTxt->iRangeV = iRange;
        SetScrollRange (hWnd,SB_VERT,0,iRange,FALSE);
        WpfVScroll (hWnd,pTxt,0);

        WpfMaxLen(pTxt);
        iRange = pTxt->MaxLen - CharsInWpfWindow (hWnd) + 1;
        if (iRange < 0) iRange = 0;
        pTxt->iRangeH = iRange;
        SetScrollRange (hWnd,SB_HORZ,0,iRange,FALSE);
        WpfHScroll (hWnd,pTxt,0);
        gbRedraw=TRUE;
    }
}

PRIVATE void NEAR PASCAL
NewLine (PTXT pTxt)
{
    int iLast = LAST(pTxt);
    RECT rect;

    if (pTxt->iCount == pTxt->iMaxLines) {
       LocalFree ((HANDLE)pTxt->arLines[pTxt->iFirst].hText);
       pTxt->arLines[pTxt->iFirst].hText = NULL;
       INC (pTxt,pTxt->iFirst);
       if (pTxt->iTop > 0)
          pTxt->iTop--;
       else if (pTxt->fVisible) {
          GetClientRect (pTxt->hwnd,&rect);
          rect.left += OFFSETX;
          rect.top  += OFFSETY;
          ScrollWindow (pTxt->hwnd,0,-pTxt->Tdy,&rect,&rect);
       }
    }
    else {
       pTxt->iCount++;
    }
    iLast = LAST(pTxt);
    pTxt->arLines[iLast].hText = NULL;
    pTxt->arLines[iLast].iLen  = 0;
}

/*----------------------------------------------------------------------------*\
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE int NEAR PASCAL
ChangeLine (pTxt,iLine,lpch)
    PTXT  pTxt;
    int   iLine;
    LPSTR lpch;
{
    int iLen;

    if (pTxt->arLines[iLine].hText != NULL)
       LocalFree ((HANDLE)pTxt->arLines[iLine].hText);

    iLen = lstrlen(lpch);
    if ((pTxt->arLines[iLine].hText = (char**)LocalAlloc (LHND,iLen+1)) == NULL)
        return FALSE;

    pTxt->arLines[iLine].iLen = iLen;
    lstrcpy(*pTxt->arLines[iLine].hText,lpch);
    return TRUE;
}

/*----------------------------------------------------------------------------*\
|                                                                              |
\*----------------------------------------------------------------------------*/
PRIVATE int NEAR PASCAL
InsertString (pTxt,str)
    PTXT  pTxt;
    char  *str;
{
    int    iBuf;
    int    iLast = LAST(pTxt);
    int    cLine = 0;
    PSTR   pch;
    char   buf[MAXBUFLEN];

    /*
     *  copy the string already there
     */
    pch  = *(pTxt->arLines[iLast].hText);
    iBuf = lstrlen(pch);
    lstrcpy(buf,pch);

    while (*str != '\0') {
        while (*str != '\n' && *str != '\0' && iBuf < MAXBUFLEN-2)
            switch (*str)
            {
            case '\b':
                iBuf--;
                str++;
                break;
            case '\r':
                iBuf = 0;
                str++;
                break;
            default:
                buf[iBuf++] = *str++;
                break;
            }
        buf[iBuf++] = 0;

        ChangeLine(pTxt,iLast,buf);  /* buf must be a asciiz string */

        if (*str == '\n') {   /* Now do the next string after the \n */
            str++;
            iBuf = 0;
            cLine++;
            NewLine (pTxt);
            INC(pTxt,iLast);
        }
    }
    return cLine;   /* the number of new lines added to list */
}

/*----------------------------------------------------------------------------*\
| EnQueChar()                                                                  |
|                                                                              |
|   Place a character into the que                                             |
\*----------------------------------------------------------------------------*/
PRIVATE BOOL NEAR PASCAL EnQueChar(HTXT hTxt, WORD vk)
{
    PTXT pTxt;
    PQUE pQue;
    int  i;
    HWND hwndP;

    pTxt = (PTXT)LocalLock((HANDLE)hTxt);

    if (!pTxt->hQue)
        goto noque;

    pQue = (PQUE)LocalLock((HANDLE)pTxt->hQue);

    i = pQue->iLen;

    switch (vk)
    {
    case '\b':
        if (i > 0)
        {
           --i;
           wprintf(pTxt->hwnd,"\b");
        }
        break;
    case VK(VK_F3):
        wprintf(pTxt->hwnd,pQue->ach + i);
        i += lstrlen(pQue->ach + i);
        break;
    case '\r':
    case '\n':
        if (GetKeyState(VK_CONTROL) < 0)
        {
            wprintf(pTxt->hwnd,"\\\n");
        }
        else
        {
            wprintf(pTxt->hwnd,"\n");
            pQue->ach[i] = '\0';
            if (hwndP = GetParent(pTxt->hwnd))
                SendMessage(hwndP,WPF_NTEXT,pTxt->hwnd,(LONG)(LPSTR)pQue->ach);
            i = 0;
        }
        break;
    default:
        if (i < QUESIZE)
        {
            pQue->ach[i]   = (char)vk;
            wprintf(pTxt->hwnd,"%c",vk);
            if (hwndP = GetParent(pTxt->hwnd))
                SendMessage(hwndP,WPF_NCHAR,pTxt->hwnd,(LONG)vk);
            i++;
        }
        else
        {
            MessageBeep(0);
        }
        break;
    }

    pQue->iLen = i;
    LocalUnlock((HANDLE)pTxt->hQue);

noque:
    LocalUnlock((HANDLE)hTxt);
    return TRUE;
}

PRIVATE void NEAR PASCAL UpdateCursorPos(PTXT pTxt)
{
    int    iLine;
    int    y,x;
    int    iLen;
    DWORD  dw;
    HDC    hdc;
    char   **h;

    if (!pTxt->hQue || GetFocus() != pTxt->hwnd)
        return;

    hdc   = GetDC(NULL);
    SelectObject(hdc,pTxt->hFont);
    iLen  = pTxt->arLines[LAST(pTxt)].iLen - pTxt->iLeft;
    h     = pTxt->arLines[LAST(pTxt)].hText;
    dw    = GetTextExtent(hdc,(LPSTR)*h + pTxt->iLeft,iLen);
    iLine = pTxt->iCount - pTxt->iTop;
    ReleaseDC(NULL,hdc);

    y = OFFSETY + (iLine-1) * pTxt->Tdy;
    x = OFFSETX + LOWORD(dw);
    SetCaretPos(x,y);
}

///////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////

/*
 * Character and attribute (CA) type
 */
typedef struct {
    unsigned char ch;
    unsigned char attr;
}   CA;
typedef CA far *PCA;

#define DEFATTR         0x07
#define SPACE           0x0720
#define nNumCols        80
#define nNumRows        25
#define ScreenSel       (WORD)(&__B000h)

#define PXY(row,col) ((PCA)MAKELONG(0,ScreenSel) + (col) + (row)*nNumCols)

extern WORD pascal __B000h;         // fixed up by KERNEL

int nCurRow=nNumRows-1;
int nCurCol=0;

static void NEAR PASCAL monWrtTTY(LPSTR sz)
{
    PCA     pStr;
    WORD    row,col;
    char    c;
    BYTE    attr;

    attr = DEFATTR;
    row  = nCurRow;
    col  = nCurCol;
    pStr = PXY(row,col);

    for (; *sz; sz++)
    {
        switch (c = *sz)
        {
            case '\b':
                if (col > 0)
                {
                    col--;
                    pStr--;
                    pStr->ch = ' ';
                    pStr->attr = attr;
                }
                break;

            case (char)7:
                MessageBeep(0);
                break;

            case '\t':
                pStr += 8 - col % 8;
                col  += 8 - col % 8;
                break;

            case '\r':
                col = 0;
                pStr = PXY(row,col);
                break;

            default:
                pStr->ch = c;
                pStr->attr = attr;
                pStr++;
                col++;

                if (col < nNumCols)
                    break;

                // fall through

            case '\n':
                col = 0;
                row++;

                if (row >= nNumRows)
                {
                    MemCopy(PXY(0,0),PXY(1,0),nNumCols*sizeof(CA)*(nNumRows-1));
                    MemFillW(PXY(nNumRows-1,0),nNumCols*sizeof(CA),SPACE);
                    row--;
                }

                pStr = PXY(row,col);
                break;
    // ANSI esapes
            case 27:
                if (sz[1] != '[')
                    break;

                if (sz[2] == '2' && sz[3] == 'J')
                {
                    //
                    //  Clear screen
                    //
                    MemFillW(PXY(0,0),nNumCols*sizeof(CA)*nNumRows,SPACE);
                    row = col = 0;
                    sz += 3;
                }
        }
    }

    nCurRow = row;
    nCurCol = col;
}

static void NEAR PASCAL MemCopy(LPVOID pDst, LPVOID pSrc, WORD cnt)
{ _asm {
        push    ds
;       push    si
;       push    di

        mov     cx,cnt
        lds     si,pSrc
        les     di,pDst

        shr     cx,1
        rep     movsw
        adc     cl,cl
        rep     movsb

;       pop     di
;       pop     si
        pop     ds
}}

static void NEAR PASCAL MemFillW(LPVOID pDst, WORD cnt, WORD w)
{ _asm {
;       push    di

        mov     ax,w
        mov     cx,cnt
        les     di,pDst

        shr     cx,1
        rep     stosw
        adc     cl,cl
        rep     stosb

;       pop     di
}}
