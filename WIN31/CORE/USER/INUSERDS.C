/****************************************************************************/
/*									    */
/*  INUSERDS -								    */
/*									    */
/*	User's DS Global Variables					    */
/*									    */
/****************************************************************************/

#include "user.h"

//***** Initialization globals

HINSTANCE hInstanceWin = NULL;
HMODULE   hModuleWin = NULL;

//WORD rgwSysMet[];	// Defined in winmisc2.asm

//***** System mode globals

BOOL	fDialog = 0;		// Dialog box is active
BOOL	fEndSession = FALSE;	// Shutting down system
BOOL	fTaskIsLocked = FALSE;	// LockTask() called

BOOL	fMessageBox = FALSE;	// hard message box active
HWND	hwndSysModal = NULL;

HQ      hqAppExit = NULL;       // hq of app in app termination code

//***** System option settings globals

int	nKeyboardSpeed = -1;	// keyboard repeat rate

int	iScreenSaveTimeOut=0;	// screen saver timeout

BOOL	fHires = TRUE;		/* VERTRES > 300?			    */
BOOL    fPaletteDisplay = FALSE;/* Are we on a palette display driver?      */
BOOL    fEdsunChipSet = FALSE;  /* Edsun vga chip set?                      */

//***** Window manager globals

HWND	hwndDesktop = NULL;	// Desktop window

PCLS	pclsList = NULL;	// List of registered classes

PBWL	pbwlCache = NULL;	// BuildWindowList() globals
PBWL	pbwlList = NULL;

//***** Input globals

WORD	idSysPeek = 0;		/* ID in sys queue of msg being looked at   */

DWORD	timeLastInputMessage = 1L;// Time of the last keyboard, mouse, or
				  // other input message.

HWND	hwndCursor = NULL;

HWND	hwndDblClk;		// doubleclick parsing
RECT	rcDblClk;
WORD	dtDblClk = 0;
WORD	msgDblClk;
DWORD	timeDblClk;

int	defQueueSize;		// Default msg queue size

HTASK	hTaskLockInput=NULL;	/* Task which has called LockInput() */

KBINFO	keybdInfo;
BYTE	*pState;		// Pointer to buffer for ToAscii

BOOL	fShrinkGDI = FALSE;	/* Does GDI's heap needs shrinking?	    */
BOOL	fLockNorem = FALSE;	/* PeekMsg NOREMOVE flag		    */

//***** Activation/Focus/Capture related globals

HWND	hwndActive = NULL;
HWND	hwndActivePrev = NULL;

HWND	hwndFocus = NULL;

int	codeCapture = NO_CAP_CLIENT;
HWND	hwndCapture = NULL;

int     iActivatedWindow=0; /* This global is examined in the menu/alt-tab
			     * code so that we exit from menu mode if another
			     * window was activated while we were tracking
			     * menus or alttabbing.  This global is
			     * incremented whenever we activate a new window. 
			     */
//***** SetWindowPos() related globals

HRGN hrgnInvalidSum = NULL;	    // Temps used by SetWindowPos()
HRGN hrgnVisNew = NULL;
HRGN hrgnSWP1 = NULL;
HRGN hrgnValid = NULL;
HRGN hrgnValidSum = NULL;
HRGN hrgnInvalid = NULL;

#ifdef LATER
// Are these still needed now that SysErrorBox() is working?
#endif

BYTE workspace[CB_WORKSPACE];	    // Buffers used to prevent mem alloc
BYTE msg_workspace[CB_MSG_WORKSPACE];	// failures in messagebox

//***** General graphics globals

HDC	hdcBits = NULL; 	/* DC with User's bitmaps                   */
HDC	hdcMonoBits = NULL;	/* DC with User's MONO bitmaps              */

OEMINFO 	oemInfo;
OEMINFOMONO	oemInfoMono;

RESINFO 	resInfo;
RESINFOMONO	resInfoMono;

SYSCLROBJECTS	sysClrObjects;
SYSCOLORS	sysColors;

HFONT	 hFontSys = NULL;	// alias for GetStockObject(SYSTEM_FONT)
HFONT	 hFontSysFixed = NULL;	// alias for GetStockObject(SYSTEM_FIXED_FONT)
HBRUSH	 hbrWhite = NULL;	// alias for GetStockObject(WHITE_BRUSH);
HBRUSH	 hbrBlack = NULL;	// alias for GetStockObject(BLACK_BRUSH);
HPALETTE hPalDefaultPalette = NULL;// alias for GetStockObject(DEFAULT_PALETTE);

//***** DC Cache related globals

DCE*	pdceFirst = NULL;	 /* Ptr to first entry in cache */

HRGN	hrgnEWL = NULL; 	    // Temp used by ExcludeWindowList()
HRGN	hrgnGDC = NULL; 	    // Temp used by GetCacheDC() et al
HRGN	hrgnDCH = NULL; 	    // Temp used by DCHook()

HRGN	hrgnNull;		    // empty rgn
HRGN	hrgnScreen;		    // rcScreen-sized rgn

HDCS	hdcsReset = NULL;

HDC	hdcScreen = NULL;

//***** Begin/EndDrawBuffer() globals

#ifdef DISABLE
HWND	hwndBuffer = NULL;
HBITMAP hbmBuffer  = NULL;
HBITMAP hbmBufferSave = NULL;
int	cxBuffer   = 0;
int	cyBuffer   = 0;
int	dxBuffer   = 0;
DCE*	pdceBuffer = NULL;
int	dxBufferVisRgn = 0;
int	dyBufferVisRgn = 0;
BOOL	fBufferFlushed = FALSE;
RECT	rcBuffer;

HDCS	hdcsMemReset = NULL;
#endif

//***** LockWindowUpdate related globals

HQ	hqLockUpdate = NULL;
HWND	hwndLockUpdate = NULL;

//***** SPB related globals

SPB	*pspbFirst = NULL;

HRGN	hrgnSCR = NULL; 	    // Temp used by SpbCheckRect()
HRGN	hrgnSPB1 = NULL;
HRGN	hrgnSPB2 = NULL;

HRGN    hrgnInv0 = NULL;            // InternalInvalidate globals
HRGN    hrgnInv1 = NULL;
HRGN    hrgnInv2 = NULL;

//***** General Metrics

RECT	rcScreen;		// Screen rectangle
int	cxScreen;		// Screen height/width
int	cyScreen;

BOOL	fBeep = TRUE;		/* Warning beeps allowed?		    */

int	cxSysFontChar;		// System font metrics
int     cxSysFontOverhang;
int	cySysFontAscent;
int	cySysFontChar;
int	cySysFontExternLeading;

int	cxBorder;		// Nominal border width/height
int	cyBorder;

int	cyCaption;		// height of caption

int	cxSize; 		// dimensions of system menu bitmap
int	cySize;

int	cyHScroll;		// scroll bar dimensions
int	cxVScroll;

int	cxSlot; 		// icon slot dimensions
int	cySlot;

//***** ScrollWindow/ScrollDC related globals

HRGN	hrgnSW = NULL;		// Temps used by ScrollDC/ScrollWindow
HRGN	hrgnScrl1 = NULL;
HRGN	hrgnScrl2 = NULL;
HRGN	hrgnScrlVis = NULL;
HRGN	hrgnScrlSrc = NULL;
HRGN	hrgnScrlDst = NULL;
HRGN	hrgnScrlValid = NULL;
HRGN	hrgnScrlUpdate = NULL;

//***** Clipboard globals

int	cNumClipFormats = 0;	    // Number of formats in clipboard
CLIP	*pClipboard = NULL;	    // Clipboard data
HQ	hqClipLock = NULL;	    // hq of app accessing clipboard
HWND	hwndClipOwner = NULL;	    // clipboard owner
HWND	hwndClipViewer = NULL;	    // clipboard viewer
BOOL	fClipboardChanged = FALSE;  // TRUE if DrawClipboard needs to be called
BOOL	fDrawingClipboard = FALSE;  // TRUE if inside DrawClipboard()
HWND	hwndClipOpen = NULL;	    // hwnd of app accessing clipboard
BOOL	fCBLocked = FALSE;      /* Is clibboard locked? */

//***** Fast frame drawing globals

#ifdef FASTFRAME

BOOL    fFastFrame=FALSE;
FRAMEDETAILS   Frame;

#endif  /* FASTFRAME */

//***** WinOldAppHackoMaticFlags

WORD    winOldAppHackoMaticFlags=0; /* Flags for doing special things for 
                                       winold app */
//***** TaskManager exec globals

PSTR	pTaskManName=NULL;	    // Task manager file name

//***** atom management globals

HGLOBAL hWinAtom;		    // global atom manager heap

//***** WM_HOTKEY globals

PSTR	pHotKeyList = NULL; /* Pointer to list of hot keys in system. */
int	cHotKeyCount= 0;    /* Count of hot keys in list. */

//***** WinHelp() globals

WORD	msgWinHelp = 0;

//***** SetWindowsHook() system hook table

HOOKNODE*  rgphkSysHooks[WH_CHOOKS];
HOOKNODE*  phkDeleted = NULL;

//***** Driver management globals

int	cInstalledDrivers =0;	    /* Count of installed driver structs allocated*/
HDRVR	hInstalledDriverList =NULL; /* List of installable drivers */
int     idFirstDriver=-1;           /* First driver in load order */
int     idLastDriver=-1;            /* Last driver in load order */


//***** Display driver globals

HINSTANCE hInstanceDisplay;

BOOL	fOnBoardBitmap; 	/* Can display save bitmaps onboard?	    */
BOOL	(CALLBACK *lpSaveBitmap)(LPRECT lprc, WORD flags) = NULL;
VOID	(CALLBACK *lpDisplayCriticalSection)(BOOL fLock) = NULL;
VOID	(CALLBACK *lpWin386ShellCritSection)(VOID) = NULL;
FARGETDRIVERPROC          lpfnGetDriverResourceId;

//***** Comm driver globals

int (FAR PASCAL *lpCommWriteString)(int, LPCSTR, WORD);
			       /* Ptr to the comm driver's
				* commwritestring function. Only
				* exists in 3.1 drivers.
				*/
int (FAR PASCAL *lpCommReadString)(int, LPSTR, WORD);
			       /* Ptr to the comm driver's
				* commreadstring function. Only
				* exists in 3.1 drivers.
				*/
BOOL (FAR PASCAL *lpCommEnableNotification)(int, HWND, int, int);
			       /* Ptr to the comm driver's
				* commwritestring function. Only
				* exists in 3.1 drivers.
				*/
//***** PenWindows globals 

void (CALLBACK *lpRegisterPenAwareApp)(WORD i, BOOL fRegister) = NULL; /* Register dlg box as pen aware */

//***** Resource handler globals

RSRCHDLRPROC lpDefaultResourceHandler;

//***** NLS related globals

HINSTANCE hLangDrv;    /* The module handle of the language driver */
FARPROC  fpLangProc;  /* The entry point into the language driver */

#ifdef DBCS_IME
HINSTANCE hWinnls = (HINSTANCE)NULL;	/* WINNLS.DLL module handle */
#endif

//***** Caret globals

CARET	caret;
HQ	hqCaret;

//***** Cursor globals

CURSORINFO cursInfo;

#ifdef LATER
// Is this array big enough?
#endif

HCURSOR rghCursor[9];

HBITMAP hbmCursorBitmap;	/* Pre created bitmap for SetCursor */
HGLOBAL hPermanentCursor;	/* Precreated permanent cursor resource */

HCURSOR hCurCursor = NULL;

HCURSOR hCursNormal;
HCURSOR hCursUpArrow;
HCURSOR hCursIBeam;
HCURSOR hCursSizeAll;

//INT iLevelCursor; NOTE: overlays sys metrics array (winmisc2.asm)

//***** Icon globals

HICON	hIconBang;
HICON	hIconHand;
HICON	hIconNote;
HICON	hIconQues;
HICON	hIconSample;
HICON	hIconWarn;
HICON	hIconErr;

HBITMAP hbmDrawIconMono;	/* Pre created bitmaps for drawicon */
HBITMAP hbmDrawIconColor;	/* Pre created bitmaps for drawicon */

HTASK	hTaskGrayString=NULL; /* Task in graystring */

//***** Desktop/Wallpaper globals

HBITMAP hbmDesktop;		/* Monochrome Desktop pattern */
HBITMAP hbmWallpaper;		/* Bitmap that will be drawn on the desktop */

//***** Window move/size tracking globals

RECT	rcDrag;
RECT	rcWindow;
RECT	rcParent;
WORD	cmd;
HICON	hdragIcon = NULL;
BOOL	fTrack;
int	dxMouse;
int	dyMouse;
int	impx;
int	impy;
HWND	hwndTrack = NULL;
BOOL	fInitSize;
POINT	ptMinTrack;
POINT	ptMaxTrack;
BOOL	fmsKbd;
POINT	ptRestore;
HCURSOR hIconWindows;		/* Default for Cool Switch */
BOOL    fDragFullWindows=FALSE; /* Drag xor rect or full windows */

/* Added flag to stop anyone from setting the cursor while
 * we are moving the hDragIcon.  This was done to fix a bug in micrografix
 * Draw (They are doing a Setcursor() whenever they get a paint message).
 */
BOOL	fdragIcon = FALSE;	// Prevent SetCursor while dragging icon

/* When an iconic window is moved around with a mouse, IsWindowVisible() call
 * returns FALSE! This is because, the window is internally hidden and what is
 * visible is only a mouse cursor! But how will the Tracer guys know this?
 * They won't! So, when an Icon window is moved around, its hwnd is preserved
 * in this global and IsWindowVisible() will return a true for
 * this window!
 */
HWND	hwndDragIcon = NULL;

//***** MessageBox globals

int	cntMBox = 0;		// Nesting level for overlap tiling of mboxes
WORD	wDefButton = 0; 	// index of current default button
WORD	wMaxBtnSize;		// width of biggest button in any message box

//***** Size border metric globals

int	clBorder;		/* # of logical units in window frame	    */
int	cxSzBorder;		/* Window border width (cxBorder*clBorder)  */
int	cySzBorder;		/* Window border height (cyBorder*clBorder) */
int	cxSzBorderPlus1;	/* cxBorder*(clBorder+1). We overlap a line */
int	cySzBorderPlus1;	/* cyBorder*(clBorder+1). We overlap a line */

//***** Window tiling/cascading globals

int	cxyGranularity; /* Top-level window grid granularity */
int	cyCWMargin;	/* Space on top of toplevel window 'stack'  */
int	cxCWMargin;	/* Space on right of toplevel window 'stack'*/
int	iwndStack = 0;

int	cxHalfIcon;		// rounding helpers for icon positioning
int	cyHalfIcon;

//***** Alt-tab switching globals

HWND	hwndAltTab = NULL;
HWND	hwndSwitch = NULL;
HWND	hwndKbd = NULL;
BOOL    fFastAltTab=TRUE;       /* Don't use Tandy's switcher? */
BOOL	fInAltTab = FALSE;

//***** Icon title globals

int	cyTitleSpace;
BOOL    fIconTitleWrap=FALSE;   /* Wrap icon titles or just use single line? */
LOGFONT iconTitleLogFont;	/* LogFont struct for icon title font */
HFONT	hIconTitleFont = NULL;	/* Font used in icon titles */

//***** GrayString globals

HBRUSH	hbrGray = NULL; 	// GrayString globals.
HBITMAP hbmGray = NULL;
HDC	hdcGray = NULL;
int	cxGray = 0;		// current dimensions of hbmGray
int	cyGray = 0;

//***** WM_GETMINMAXINFO globals

POINT	rgptMinMaxWnd[5];
POINT	rgptMinMax[5];

//***** Menu globals

int	menuSelect = 0;
int     mnFocus=0;

HGLOBAL hMenuHeap = NULL;	/* Menu heap */
_segment menuBase;
HGLOBAL hMenuStringHeap = NULL;
_segment menuStringBase;

//PPOPUPMENU pGlobalPopupMenu = NULL;	// mnloop.c

HWND	hwndRealPopup = NULL;

BOOL	fMenu = 0;		/* Using a menu?			    */
BOOL	fSysMenu = FALSE;
BOOL	fInsideMenuLoop = FALSE;/* MenuLoop capture?			    */

BOOL	fMenuStatus = FALSE;

WORD    iDelayMenuShow;         /* Delay till the hierarchical menu is shown*/
WORD    iDelayMenuHide;         /* Delay till the hierarchical menu is hidden
				   when user drags outside of it */
HMENU	hSysMenu;

HBITMAP hbmSysMenu;
RECT	rcSysMenuInvert;

#if defined(JAPAN) || defined(KOREA)
int  KanjiMenuMode = KMM_ENGLISH;
char szJWordBreak[64];
#endif

//***** Scroll bar globals

ATOM	atomScrollBar;		/* Atom for the scrollbar control wnd class */
HWND	hwndSB = NULL;
HWND	hwndSBNotify = NULL;
HWND	hwndSBTrack = NULL;
int	dpxThumb;
int	posOld;
int	posStart;
int	pxBottom;
int	pxDownArrow;
int	pxLeft;
int	pxOld;
int	pxRight;
int	pxStart;
int	pxThumbBottom;
int	pxThumbTop;
int	pxTop;
int	pxUpArrow;
BOOL	fHitOld;
int	cmdSB;
VOID	(*pfnSB)(HWND, WORD, WPARAM, LPARAM);
RECT	rcSB;
RECT	rcThumb;
RECT	rcTrack;
BOOL	fTrackVert;
BOOL    fCtlSB;     // TRUE if tracking is for an SB control; FALSE if for a window
WORD	hTimerSB;
BOOL	fVertSB;
SBINFO	*psbiSB;
SBINFO	sbiHorz;
SBINFO	sbiVert;
int	cmsTimerInterval;

//***** Control globals

ATOM	atomSysClass[ICLS_MAX];   // System class name atoms

//***** Constant strings

char    szUNTITLED[15];
char    szERROR[10];
char    szOK[10];
char    szCANCEL[15];
#ifndef DBCS
char    szABORT[15];
char    szRETRY[15];
char    szIGNORE[15];
char    szYYES[10];
char    szCLOSE[15];
char    szNO[10];
#else
// DBCS needs bigger buffers
char	szABORT[20];
char	szRETRY[20];
char	szIGNORE[20];
char	szYYES[20];
char	szCLOSE[20];
char	szNO[20];
#endif
char    szAM[10];
char    szPM[10];
PSTR	pTimeTagArray[] = { szAM, szPM };

char	szAttr[]	     = "ASHR";	 /* Arichive, System, Hidden, Read only */
char	szOEMBIN[]	     = "OEMBIN";
char	szDISPLAY[]	     = "DISPLAY";
char	szOneChar[]	     = "0";
char	szSLASHSTARDOTSTAR[] = "\\*.*";  /* This is a single "\"  */
char	szYes[] 	     = "Y";
char	szNullString[]	     = "";

#ifdef DEBUG

char CODESEG ErrAssertFailed[] = "USER: Assertion failed";

BOOL fRevalidate = TRUE;   // Determines whether internal debug sendmessages revalidate hwnd.

#endif

