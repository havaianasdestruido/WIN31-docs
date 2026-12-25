/****************************************************************************/
/*									    */
/*  MDIWIN.H -								    */
/*									    */
/*	Include for MDI Support Code					    */
/*									    */
/****************************************************************************/

/*--------------------------------------------------------------------------*/
/*									    */
/*  Typedefs								    */
/*									    */
/*--------------------------------------------------------------------------*/

typedef struct tagMDIWND
  {
    WND     wnd;
    int     cKids;
    HWND    hwndMaxedChild;
    HWND    hwndActiveChild;
    HMENU   hmenuWindow;
    WORD    idFirstChild;
    WORD    wScroll;
    HANDLE  hTitle;
    int     ichildTileLevel;
  } MDIWND;

typedef MDIWND NEAR * HMDIWND;


/*--------------------------------------------------------------------------*/
/*									    */
/*  Defines								    */
/*									    */
/*--------------------------------------------------------------------------*/

#define WS_MDISTYLE	    (WS_CHILD|WS_CLIPSIBLINGS|WS_SYSMENU|WS_CAPTION|WS_THICKFRAME|WS_MAXIMIZEBOX|WS_MINIMIZEBOX)
#define WS_MDICOMMANDS	    (WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX)
#define WS_MDIALLOWED	    (WS_MINIMIZE|WS_MAXIMIZE|WS_CLIPCHILDREN|WS_DISABLED|WS_HSCROLL|WS_VSCROLL|0x0000FFFFL)

#define HAS_SBVERT	    0x0100
#define HAS_SBHORZ	    0x0200
#define OTHERMAXING	    0x0400
#define CALCSCROLL	    0x0800

#define SCROLLSUPPRESS	    0x0003
#define SCROLLCOUNT	    0x00FF

#define CHILDSYSMENU	    2

#define CKIDS(hwnd)	    (((HMDIWND)hwnd)->cKids)
#define MAXED(hwnd)	    (((HMDIWND)hwnd)->hwndMaxedChild)
#define ACTIVE(hwnd)	    (((HMDIWND)hwnd)->hwndActiveChild)
#define WINDOW(hwnd)	    (((HMDIWND)hwnd)->hmenuWindow)
#define FIRST(hwnd)	    (((HMDIWND)hwnd)->idFirstChild)
#define SCROLL(hwnd)	    (((HMDIWND)hwnd)->wScroll)
#define ITILELEVEL(hwnd)    (((HMDIWND)hwnd)->ichildTileLevel)
#define HTITLE(hwnd)	    (((HMDIWND)hwnd)->hTitle)

#define PROP_MDICLIENT	    MAKEINTRESOURCE(0x8CAC)

#define MM_CALCSCROLL	    (WM_USER+0xCAC)

#define CCHTITLEMAX	    80

/* maximum number of MDI children windows listed in "Window" menu */
#define MAXITEMS         10

/*--------------------------------------------------------------------------*/
/*									    */
/*  Externs								    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR  PASCAL AppendToWindowsMenu(HWND hwndMDI, HWND hwndChild);
HWND FAR  PASCAL FindHwndChild(HWND hwndMDI, WORD wChildID);
WORD FAR  PASCAL MakeMenuItem(LPSTR lpOut, HWND hwnd);
void FAR  PASCAL ModifyMenuItem(HWND hwnd);
BOOL FAR  PASCAL AddSysMenu(HWND hwndFrame, HWND hwndMDI, HWND hwndChild);
BOOL FAR  PASCAL RemoveSysMenu(HWND hwndFrame, HWND hwndMDI, HWND hwndChild, BOOL fRedraw);
BOOL CALLBACK MDIActivateDlgProc(HWND, WORD, WPARAM, LPARAM);
LONG FAR  PASCAL MDISetMenu(HWND, BOOL, HMENU, HMENU);
void FAR  PASCAL ShiftMenuIDs(HWND, HWND);
void NEAR PASCAL MDIActivate(HWND, HWND);
void NEAR PASCAL MDINext(HWND, HWND, BOOL);

