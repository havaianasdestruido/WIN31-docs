--- LONG was not typedef'd in 3.0 


#ifdef STRICT
typedef signed long	    LONG;
#else
#define LONG long
#endif

--- Ensures size of parms by using near and far
--- Typedef to force warning if there is no explicit cast

/* Types use for passing & returning polymorphic values */
#ifdef STRICT
typedef struct _WPARAM_ _near* WPARAM;
typedef struct _LPARAM_ _far*  LPARAM;
typedef struct _LRESULT_ _far* LRESULT;
#else
typedef WORD WPARAM;
typedef LONG LPARAM;
typedef LONG LRESULT;
#endif

--- Typedef HANDLE to make sure it's 16 bits

#ifdef STRICT
typedef VOID NEAR*		HANDLE;
#define DECLARE_HANDLE(name)	typedef struct _##name##_ NEAR* name
#else	    /* STRICT */
typedef WORD			HANDLE;
#define DECLARE_HANDLE(name)	typedef WORD name
#endif	    /* !STRICT */

--- Use VOID 

#ifdef STRICT
typedef VOID (FAR PASCAL*   FARPROC)(VOID);
typedef VOID (NEAR PASCAL*  NEARPROC)(VOID);
#else
typedef int (FAR PASCAL*    FARPROC)();
typedef int (NEAR PASCAL*   NEARPROC)();
#endif

#ifdef STRICT
VOID FAR* API GlobalLock(HGLOBAL);
#else
char FAR* API GlobalLock(HGLOBAL);
#endif

#ifdef STRICT
VOID FAR* API GlobalWire(HGLOBAL);
#else
char FAR* API GlobalWire(HGLOBAL);
#endif

--- Don't use FARPROC/NEARPROC for functions which don't return 
    int and which have parms.

#ifdef STRICT
typedef BOOL (FAR PASCAL* GNOTIFYPROC)(HGLOBAL);
#else
typedef FARPROC GNOTIFYPROC;
#endif

#ifdef STRICT
VOID NEAR* API LocalLock(HLOCAL);
#else
char NEAR* API LocalLock(HLOCAL);
#endif

/* LocalNotify callback */					    /* ;Internal */
#ifdef STRICT							    /* ;Internal */
typedef BOOL (FAR PASCAL* LNOTIFYPROC)(WORD, HLOCAL, VOID NEAR*);   /* ;Internal */
#else								    /* ;Internal */
typedef FARPROC LNOTIFYPROC;					    /* ;Internal */
#endif								    /* ;Internal */

--- Use DECLARE_HANDLE

#ifdef STRICT
DECLARE_HANDLE(HFILE);
#else
typedef int HFILE;
#endif

#ifdef STRICT
VOID FAR* API LockResource(HGLOBAL);
#else
char FAR* API LockResource(HGLOBAL);
#endif

#ifdef STRICT
typedef HGLOBAL (FAR PASCAL* RSRCHDLRPROC)(HGLOBAL, HINSTANCE, HRSRC);
#else
typedef FARPROC RSRCHDLRPROC;
#endif

#ifdef STRICT
typedef VOID NEAR* HGDIOBJ;
#else
DECLARE_HANDLE(HGDIOBJ);
#endif

#ifdef STRICT
typedef (FAR PASCAL* GOBJENUMPROC)(VOID FAR*, LPARAM);
#else
typedef FARPROC GOBJENUMPROC;
#endif

--- Use LPARAM not LPSTR to pass long ptr to data
 
#ifdef STRICT
int	API EnumObjects(HDC, int, GOBJENUMPROC, LPARAM);
#else
int	API EnumObjects(HDC, int, GOBJENUMPROC, LPSTR);
#endif

--- Distinguish between GDI handle types 

#ifdef STRICT
#define     DeletePen(hpen)	    DeleteObject((HGDIOBJ)(HPEN)(hpen))

#define     SelectPen(hdc, hpen)    ((HPEN)SelectObject((hdc), (HGDIOBJ)(HPEN)(hpen)))

#define     GetStockPen(i)	    ((HPEN)GetStockObject(i))
#endif

#ifdef STRICT
#define     DeleteBrush(hbr)	    DeleteObject((HGDIOBJ)(HBRUSH)(hbr))

#define     SelectBrush(hdc, hbr)   ((HBRUSH)SelectObject((hdc), (HGDIOBJ)(HBRUSH)(hbr)))

#define     GetStockBrush(i)	    ((HBRUSH)GetStockObject(i))
#endif

#ifdef STRICT
#define     DeleteRgn(hrgn)	    DeleteObject((HGDIOBJ)(HRGN)(hrgn))
#endif

#ifdef STRICT
#define     DeletePalette(hpal) 	DeleteObject((HGDIOBJ)(HPALETTE)(hpal))
#endif

#ifdef STRICT
typedef VOID (FAR PASCAL* LINEDDAPROC)(int, int, LPARAM);
#else
typedef FARPROC LINEDDAPROC;
#endif

#ifdef STRICT
typedef BOOL (FAR PASCAL* GRAYSTRINGPROC)(HDC, LPARAM, int);
#else
typedef FARPROC GRAYSTRINGPROC;
#endif

#ifdef STRICT
#define     DeleteFont(hfont)	    DeleteObject((HGDIOBJ)(HFONT)(hfont))

#define     SelectFont(hdc, hfont)  ((HFONT)SelectObject((hdc), (HGDIOBJ)(HFONT)(hfont)))

#define     GetStockFont(i)	    ((HFONT)GetStockObject(i))
#endif

#ifdef STRICT
typedef int (FAR PASCAL* FONTENUMPROC)(LPLOGFONT, LPTEXTMETRIC, int, LPARAM);
#else
typedef FARPROC FONTENUMPROC;
#endif

#ifdef STRICT
int	API EnumFonts(HDC, LPCSTR, FONTENUMPROC, LPARAM);
int	API EnumFontFamilies(HDC, LPCSTR, FONTENUMPROC, LPARAM);
#else
int	API EnumFonts(HDC, LPCSTR, FONTENUMPROC, LPSTR);
int	API EnumFontFamilies(HDC, LPCSTR, FONTENUMPROC, LPSTR);
#endif

#ifdef STRICT
#define     DeleteBitmap(hbm)		DeleteObject((HGDIOBJ)(HBITMAP)(hbm))

#define     SelectBitmap(hdc, hbm)	((HBITMAP)SelectObject((hdc), (HGDIOBJ)(HBITMAP)(hbm)))
#endif

#ifdef STRICT
typedef int (FAR PASCAL* MFENUMPROC)(HDC, LPHANDLETABLE, LPMETARECORD, int, LPARAM);
#else
typedef FARPROC MFENUMPROC;
#endif

#ifdef STRICT
typedef BOOL (FAR PASCAL* ABORTPROC)(HDC, int);
#else
typedef FARPROC ABORTPROC;
#endif

#ifdef STRICT
typedef LRESULT (FAR PASCAL* WNDPROC)(HWND, WORD, WPARAM, LPARAM);
#else
typedef FARPROC WNDPROC;
#endif

typedef struct tagWNDCLASS
{
    WORD	style;
#ifdef STRICT
    WNDPROC	lpfnWndProc;
#else
    LRESULT	(FAR PASCAL* lpfnWndProc)();
#endif
    int 	cbClsExtra;
    int 	cbWndExtra;
    HINSTANCE	hInstance;
    HICON	hIcon;
    HCURSOR	hCursor;
    HBRUSH	hbrBackground;
    LPCSTR	lpszMenuName;
    LPCSTR	lpszClassName;
} WNDCLASS;

#ifdef STRICT
WPARAM	API GetWindowWord(HWND, int);
WPARAM	API SetWindowWord(HWND, int, WPARAM);
LPARAM	API GetWindowLong(HWND, int);
LPARAM	API SetWindowLong(HWND, int, LPARAM);
#else
WORD	API GetWindowWord(HWND, int);
WORD	API SetWindowWord(HWND, int, WORD);
LONG	API GetWindowLong(HWND, int);
LONG	API SetWindowLong(HWND, int, LONG);
#endif

#ifdef STRICT
#define     SubclassWindow(hwnd, lpfn)	\
		((WNDPROC)SetWindowLong((hwnd), GWL_WNDPROC, (LPARAM)(WNDPROC)(lpfn)))
#else
#define     SubclassWindow(hwnd, lpfn)	\
		((WNDPROC)SetWindowLong((hwnd), GWL_WNDPROC, (LONG)(WNDPROC)(lpfn)))
#endif

#ifdef STRICT
typedef BOOL (FAR PASCAL* WNDENUMPROC)(HWND, LPARAM);
#else
typedef FARPROC WNDENUMPROC;
#endif

#ifdef STRICT
typedef BOOL (PASCAL FAR* PROPENUMPROC)(HWND, LPCSTR, HANDLE);
#else
typedef FARPROC PROPENUMPROC;
#endif

/****** Timer support *******************************************************/

#ifdef STRICT
typedef VOID (FAR PASCAL* TIMERPROC)(HWND, WORD, WORD, DWORD);
#else
typedef FARPROC TIMERPROC;
#endif

#ifdef STRICT
HMENU	API LoadMenuIndirect(CONST MENUITEMTEMPLATEHEADER FAR*);
#else
HMENU	API LoadMenuIndirect(CONST char FAR*);
#endif

#ifdef STRICT
typedef BOOL (FAR PASCAL* DLGPROC)(HWND, WORD, WPARAM, LPARAM);
#else
typedef FARPROC DLGPROC;
#endif

#ifdef STRICT
#define     SubclassDialog(hwndDlg, lpfn) \
		((DLGPROC)SetWindowLong(hwndDlg, DWL_DLGPROC, (LPARAM)(DLGPROC)(lpfn)))

#define     SetDlgMsgResult(hwnd, msg, result)	 \
    (((msg) == WM_CTLCOLOR || (msg) == WM_COMPAREITEM || (msg) == WM_VKEYTOITEM ||  \
    (msg) == WM_CHARTOITEM || (msg) == WM_QUERYDRAGICON || (msg) == WM_INITDIALOG)  \
    ? (BOOL)LOWORD(result) : (SetWindowLong((hwnd), DWL_MSGRESULT, (LPARAM)(LRESULT)(result)), TRUE))

#else
#define     SubclassDialog(hwndDlg, lpfn) \
		((DLGPROC)SetWindowLong(hwndDlg, DWL_DLGPROC, (LONG)(DLGPROC)(lpfn)))

#define     SetDlgMsgResult(hwnd, msg, result)	 \
    (((msg) == WM_CTLCOLOR || (msg) == WM_COMPAREITEM || (msg) == WM_VKEYTOITEM ||  \
    (msg) == WM_CHARTOITEM || (msg) == WM_QUERYDRAGICON || (msg) == WM_INITDIALOG)  \
    ? (BOOL)LOWORD(result) : (SetWindowLong((hwnd), DWL_MSGRESULT, (LONG)(LRESULT)(result)), TRUE))

#endif

#ifdef STRICT
typedef LRESULT (API *HOOKPROC)(int code, WPARAM wParam, LPARAM lParam);
#else
typedef FARPROC HOOKPROC;
#endif


