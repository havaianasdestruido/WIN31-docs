// ************************* Defines, macros and typedefs ******************

#ifdef NOCTLMGR
typedef BOOL (FAR PASCAL* DLGPROC)(HWND, UINT, WPARAM, LPARAM);
#endif

#ifndef SZ
#define SZ		char
typedef unsigned int	UINT;
#endif

#define CHAR_NULL	'\0'
#define SPACE		' '

#define TOGGLE_SPEED	100

#define ANIMATE_SINGLE_CLICK	0
#define ANIMATE_DBL_CLICK	1
#define ANIMATE_MOVE_CLICK	2
#define ANIMATE_ALT_KEYPRESS	3
#define ANIMATE_DN_TWO		4

#define TEXT_MOUSE_LEFT 	50
#define TEXT_MOUSE_TOP		50
#define TEXT_MOUSE_RIGHT	220

#define BMP_MOUSE_LEFT	300
#define BMP_MOUSE_TOP	100

#define LEFT_MOUSE_PAD	310
#define TOP_MOUSE_PAD	170

#define MAX_STRING_RESOURCE_LEN 255
#define MAX_DRAG_TITLE_CHARS	50
#define MAX_WRONG_BUTTON_CLICKS 2

#define NUM_MOUSE_EXIT_BUTTONS 3

#define BTN_SPACE_FROM_LEFT 10
#define BTN_SEPARATION	    20
#define BTN_TO_BOTTOM_FRAME (3 + nStandardCharHeight)

#define INCLUDE_SHADOW	1
#define NO_SHADOW	0
#define INVALIDATE_RC	0x100

#define SHADOW_WIDTH	5
#define SHADOW_HEIGHT	5

#define HAMMER_LEFT_OFFSET	350
#define HAMMER_TOP_OFFSET	 50

#define FRAME_BORDER_WIDTH 4

#ifndef COLOR_ENDCOLORS
#define COLOR_BTNHIGHLIGHT	20
#define COLOR_ENDCOLORS 	COLOR_BTNHIGHLIGHT
#endif

#define HORZ_WINDOW_SIZE	 50
#define VERT_WINDOW_SIZE	 70

#define DITHER_LEFT_ACC_GROUP	 42
#define DITHER_TOP_GROUP	 20
#define SOLID_TOP_GROUP 	100

#define DITHER_LEFT_MAIN_GROUP (DITHER_LEFT_ACC_GROUP + (rcMainIcon.left - rcAccIcon.left))

#define SC_TRACK_MOVE		0xF012
#define SC_DBL_MAXIMIZE 	0xF032	// double-clicked the title bar
#define SC_DBL_MINIMIZE 	0xF022	// double-clicked the title bar
#define SC_SYS_MENU		0xF093
#define SC_DLBCLICK_CLOSE	0xF063

// Arrow pointer types

#define PTYPE_DIAG_UP		1
#define PTYPE_STRAIGHT_UP	2
#define PTYPE_STRAIGHT_LEFT	3
#define PTYPE_STRAIGHT_RIGHT	4
#define PTYPE_LEFT_DOWN 	5

// The following constants define spacing between objects

#define TOP_FRAME_TO_TEXT_SPACING	18
#define LEFT_FRAME_TO_TEXT_SPACING	28
#define RIGHT_FRAME_TO_TEXT_SPACING	14

#define PAD_TEXT_LEFT	25
#define PAD_TEXT_TOP	35
#define TEXT_STD_RIGHT	246

#define MAX_BITMAPS		5  // maximum number of bitmaps loaded
#define MAX_NAV_BUTTONS 	3  // number of navigation buttons

#define MOVE_TIMER_SPEED	30

#define NUM_DRAG_WINDOWS	7

#define POLY_SHADOW_WIDTH	5
#define POLY_SHADOW_HEIGHT	5

// Timer id's

#define ID_TIMER_HIGHLIGHT	(1 << 1)
#define ID_TIMER_SLEEP		(1 << 2)
#define ID_TIMER_MOVE_WINDOW	(1 << 3)
#define ID_TIMER_HSIZE_WINDOW	(1 << 4)

#define ID_TIMER_TOGGLE_BITMAPS (1 << 6)
#define ID_TIMER_HAMMER 	(1 << 7)
#define ID_TIMER_ANIMATE	(1 << 8)
#define ID_TIMER_VSIZE_WINDOW	(1 << 9)
#define ID_TIMER_TEST_NAV	(1 << 10)

#define DITHER TRUE
#define SOLID  FALSE

#define NAV_BUTTON_WIDTH	50	// width of each navigation button

#define ICON_TO_TEXT_SPACE	4
#define ICON_TEXT_HEIGHT	16	// approximation
#define ICON_WIDTH_HEIGHT	32	// standard icon width

// INDEX_ Button ideas must be consecutive

#define INDEX_BTN_BACK		0
#define INDEX_BTN_MENU		1
#define INDEX_BTN_FWD		2

// New lessons should also be added to error.c

#define LESSON_NOCHANGE 	0

#define LESSON_SINGLE_CLICK	2
#define LESSON_DOUBLE_CLICK	3
#define LESSON_DRAG_CHILD	4

#define HIGHLIGHT_WIDTH 	2

#define QUERY_NONE		0
#define QUERY_EXIT		1
#define QUERY_MOUSE_SWAP	2
#define QUERY_WHICH_HAND	3
#define QUERY_DBL_PRACTICE	4
#define QUERY_SECTION		5

#define ID_DRAG_CLOSE		0
#define ID_DRAG_TITLE		1
#define ID_DRAG_REDUCE		2
#define ID_DRAG_ZOOM		3
#define ID_DRAG_MENU		4
#define ID_DRAG_MAIN_GROUP	5
#define ID_DRAG_ACC_GROUP	6

#define FRAME_TO_GROUP_ICON	23
#define SPACE_BETWEEN_ICON_TEXT 30

#define SRC_CLOSE_LEFT		PROGMAN_LEFT
#define SRC_CLOSE_TOP		(PROGMAN_TOP - 50)
#define SRC_TITLE_LEFT		(PROGMAN_LEFT + 50)
#define SRC_TITLE_TOP		(PROGMAN_TOP - 70)
#define SRC_MIN_LEFT		(PROGMAN_RIGHT - 40)
#define SRC_MIN_TOP		(PROGMAN_TOP - 40)
#define SRC_MAX_LEFT		(PROGMAN_RIGHT + 10)
#define SRC_MAX_TOP		(PROGMAN_TOP - 60)
#define SRC_MAIN_GROUP_LEFT	(SRC_ACC_GROUP_LEFT + RECT_WIDTH(rcProgmanIcon) + SPACE_BETWEEN_ICON_TEXT)
#define SRC_MAIN_GROUP_TOP	(PROGMAN_BOTTOM + 50)
#define SRC_MENU_LEFT		PROGMAN_LEFT
#define SRC_MENU_TOP		(PROGMAN_BOTTOM + 20)
#define SRC_ACC_GROUP_LEFT	PROGMAN_LEFT
#define SRC_ACC_GROUP_TOP	(PROGMAN_BOTTOM + 50)

#define CLR_TITLE_TEXT	(RGB(255, 255, 255))	// Windows 3.1 default
#define CLR_MENU_TEXT	(RGB(0, 0, 0))		// Windows 3.1 default

#define SHOW_CONTINUE	(1 << 0)
#define SHOW_DEMO	(1 << 1)
#define SHOW_HINT	(1 << 2)

#define BTN_HORZ_PADDING	20  // space from text to sides
#define BTN_VERT_PADDING	6  // space from text to top and bottom
#define BTN_VERTICAL_SPACE	5

#define WMP_NEXT_SCREEN (WM_USER + 0)
#define WMP_MOUSE_MOVED (WM_USER + 1)
#define WMP_STOP_HAMMER_TIMER (WM_USER + 2)
#define WMP_WINDOW_MOVED (WM_USER + 3)
#define WMP_WINDOW_SIZED (WM_USER + 4)
#define WMP_DONE_SLEEPING (WM_USER + 5)

#define MAX_ACC_ICONS 4
#define INDEX_WRITE 2

#define RECT_WIDTH(rc)	(rc.right - rc.left)
#define RECT_HEIGHT(rc) (rc.bottom - rc.top)
#define PRECT_WIDTH(prc)  (prc->right - prc->left)
#define PRECT_HEIGHT(prc) (prc->bottom - prc->top)

#define CUR_DIALOG_INSTRUCTIONS 1
#define CUR_DIALOG_CONTENTS	2
#define CUR_DIALOG_OPEN 	3

#define StartSleeping(timeout) SetTimer(hwndMaster, ID_TIMER_SLEEP, timeout, lpfnTimer)
#define StopSleeping() KillTimer(hwndMaster, ID_TIMER_SLEEP)

#define SCANLINEWIDTH(width, bitcount) (((width + 31) & ~31) * bitcount / 8)

typedef unsigned long NC;	// context number for Help engine functions

/*
 * The type FLAG must be used whenever checking the return value of
 * HelpDecomp, since the AH register will contain garbage on return
 * from HelpDecomp. It can also be used when space is at a premium.
 */

typedef char FLAG;

typedef struct {	// child drag window data
	HBITMAP hbmpWindow;
	HBITMAP hbmpDither;
	UINT	widthWindow;
	UINT	heightWindow;
	RECT	rclStart;
	RECT	rclDest;
	BOOL	fInPlace;
	BOOL	fMoving;
} DRAGWINDOWDATA;

typedef struct {
	HBITMAP hbmp;		// handle to the bitmap
	RECT rc;		// bitmap position in client window
	BOOL fNoDisplay;	// TRUE to prevent display of the bitmap
} BMPDATA;

typedef struct {
	short lineup;		// lineup/down, pageup/down are relative
	short linedown; 	// changes.  top/bottom and the thumb
	short pageup;		// elements are absolute locations, with
	short pagedown; 	// top & bottom used as limits.
	short top;
	short bottom;
	short thumbpos;
	short thumbtrack;
	BYTE  flags;		// flags set on return
} ARROWVSCROLL;

#define INVALID_INDEX 0xFFFF

#define DRAG_BOTTOM_MARGIN	75
#define DRAG_SEPARATION 	15

#if 0

#define PROGMAN_LEFT	290
#define PROGMAN_TOP	100
#define PROGMAN_RIGHT	560
#define PROGMAN_BOTTOM	300

#endif

#define PROGMAN_LEFT	304
#define PROGMAN_TOP	105
#define PROGMAN_RIGHT	576
#define PROGMAN_BOTTOM	312

#define WRITE_LEFT	288
#define WRITE_TOP	 88
#define WRITE_RIGHT	592
#define WRITE_BOTTOM	274

#define ACC_GROUP_LEFT	 13
#define GROUP_ICON_TOP ((PROGMAN_BOTTOM - PROGMAN_TOP - (uCaptionHeight * 2) - 12) - (ICON_WIDTH_HEIGHT + ICON_TO_TEXT_SPACE + nStandardCharHeight))
#define MAIN_GROUP_LEFT  76

#define VERT_WINDOW_MOVEMENT	(90)
#define HORZ_WINDOW_MOVEMENT	(-60)

// if the dropped window is within + or - DRAG_PROXIMATY range,
// it's a valid placement

#define DRAG_PROXIMATY	50

#define DRAG_TITLE_WIDTH	200
#define DRAG_VSCROLL_HEIGHT	250

// ************************* Global Variables ******************************

extern HINSTANCE hinstApp;	    // current instance

extern SZ txtMainClassName[];
extern SZ txtSingleSpace[];
extern SZ txtZeroLength[];		// zero-length string
extern SZ txtVersion[];

extern PSTR txtKeyString;

extern SZ szErrorBuf[512];

extern PSTR pszDragTitle, pszDragMenu;
extern PSTR pszBtnBarText;

extern BMPDATA bmpdata[MAX_BITMAPS];
extern BMPDATA bpdPreload, bpdDirs, bpdDrives, bpdCombo, bpdEscKey, bpdSaveScreen;
extern BMPDATA bpdBullet, bpdDoit;

extern BOOL fMouseSwapped, fOrgMouseSwapped;
extern BOOL fDrawCue, fDrawArrowPointer;
extern BOOL fKillAnimatePointer;
extern BOOL fShowCursor, fShowDragWindows;
extern BOOL fWindowSection;  // TRUE when the windows portion is being taught
extern BOOL fShownToMe, fShowingToMe;
extern BOOL fDrawIcons, fDrawProgmanIcon, fDrawWriteIcon;
extern BOOL fHammerDrawing;
extern BOOL fExpectDoubleClick, fShownDoubleClickWarning;
extern BOOL fShowSection;
extern BOOL fBusyBox;
extern BOOL fBusyHint;
extern BOOL fNoRedrawBackground;
extern BOOL fHighlightDrawn;
extern BOOL f8514;
extern BOOL fDrawMousePad;
extern BOOL f486, f286;
extern BOOL fDragDemo;
extern BOOL fNextMessageSent;
extern BOOL fSideBySideDemoBtns;
extern BOOL fBackingUp;
extern BOOL fMonochrome;

extern BOOL fCapturing;
extern BOOL fAsserted;

extern HWND hwndMaster, hwndClient, hwndButtonBar, hwndHelp;
extern HWND hwndContinue, hwndDemo, hwndInstructions, hwndExit;
extern HWND ahwndDrag[NUM_DRAG_WINDOWS];
extern HWND ahwndMseEndButtons[NUM_MOUSE_EXIT_BUTTONS];
extern HWND hwndProgman, hwndWrite, hwndAccGroup, hwndDlgOpen;
extern HWND ahwndNavButtons[MAX_NAV_BUTTONS];
extern HWND hwndDlbClick, hwndCurDlg;

extern HWND ahwndMoving[NUM_DRAG_WINDOWS];
extern RECT arcDest[NUM_DRAG_WINDOWS];
extern RECT arcSrc[NUM_DRAG_WINDOWS];
extern TIMERPROC lpfnTimerMove, lpfnTimerPointer, lpfnTimer;

extern DWORD uTickCount;
extern int cClicks;

extern int aSysIndex[COLOR_ENDCOLORS + 1];
extern DWORD aRgbSaveSysColors[COLOR_ENDCOLORS + 1];
extern int cSystemColors;
extern int offProgmanIcon, offWriteIcon, offAccIcon, offMainIcon;

#ifdef OFFDESKTOP
extern int offXDesktop, offYDesktop;
#else
#define offXDesktop 0
#define offYDesktop 0
#endif

extern RECT rcMainText, rcErrorText, rcOrgWrite;
extern RECT rcWriteIcon, rcProgmanIcon, rcAccIcon, rcMainIcon;
extern RECT rcProgman, rcClientProgman;
extern RECT rcCue, rcArrow, rcArrow2;
extern RECT rcClickObject;
extern RECT rcRestore;
extern RECT arcAccIcons[MAX_ACC_ICONS];
extern RECT rcMove;
extern RECT rcFocus, rcHilight;

extern NC ncDatabase;

extern MSG msg; 	// Can NOT be a local variable

extern DRAGWINDOWDATA dragdata[NUM_DRAG_WINDOWS];

extern HCURSOR hcurArrow, hcurClicked, hcurFakeMou, hcurCurrent;

extern HFONT hfontHelv10Normal, hfontHelv8Normal, hfontTmsRmn22, hfontTmsRmn24;
extern HFONT hfontBold;

extern POINT ptSrc;
extern POINT ptDst;

extern HDC hdcClient;	// device context for the screen display
extern HDC hdcMemory;	// memory device context
extern HDC hdcDesktop;	// device context for the entire desktop

extern HBRUSH hbrBlack, hbrWhite, hbrLtGray, hbrGreen;
extern HBRUSH hbrCue, hbrCueBorder, hbrMousePad;
extern HBRUSH hbrDitherBlack, hbrDitherLtGray, hbrDYellow, hbrDGray;

extern HBITMAP hbmpUpArrow;
extern HBITMAP hbmpDitherBlack, hbmpDitherLtGray, hbmpDYellow, hbmpDGray;

extern HICON hiconGroup, hiconProgman, hiconWrite;

extern BITMAP bmpReduce;	// bitmap dimensions of the 'Reduce' control

extern UINT cOutOfPlace;	// number of drag windows out of position
extern UINT iLesson;		// the current lesson
extern UINT iScreen;		// the current screen
extern UINT uCaptionHeight;
extern UINT uWidthTitleBmp, uHeightTitleBmp;
extern UINT uQueryType;
extern UINT idPreloadBitmap;
extern UINT fsPromptHidden;
extern UINT uWidthNumberedList;
extern UINT fsBusyHint;
extern UINT fsCurDialog;

extern DWORD idTimers;

extern int nScreenHeight, nScreenWidth, nClientHeight, nClientWidth;
extern int nCueClickStr;
extern int cWrongButtonClicks;
extern int cbBtnHeight;
extern int iIceCreamFile;
extern int nRcIncrement;
extern int nJournalUpdateBitmap, nJournalBitmapIndexHand, nJournalBitmapIndexGroup;

extern int nHelv10CharHeight, nStandardCharHeight;
extern int cLeadCharDiff, cSmallCapCharDiff;
extern char chBreakChar;

// ************************* Function prototypes ***************************

// These are the various functions in the tutorial modules

void _pascal	AddFrameToRect(PRECT prc, BOOL fIncludeShadow);
PSTR _pascal	AllocateResourceString(UINT idString);
void _pascal	BeginDotProcessing(void);
void _pascal	BlitToDC(HDC hdcClient, HDC hdcTmp, HBITMAP hbmp, const PRECT prc);
void _pascal	CallFileOpen(void);
void _pascal	ChangeBusyHint(void);
void _pascal	ClientRcToDesktopRc(PRECT prc);
void _pascal	ConvertMaximizedWriteToBmp(void);
void _pascal	ConvertWindowToBmp(HWND hwnd);
void _pascal	CreateArrowPointer(const PRECT prcObject, UINT uPointerType);
BOOL _pascal	CreateBusyBox(void);
void _pascal	CreateDemoTextBox(UINT idText);
BOOL _pascal	CreateDragWindows(void);
void _pascal	CreateEndingScreen(void);
void _pascal	CreateErrorMsg(UINT id);
BOOL _pascal	CreateHelpWindow(void);
void _pascal	CreateInstrContScreen(UINT idText, int iNextScreen);
void _pascal	CreateMouseEndButtons(void);
BOOL _pascal	CreateProgmanWindow(int ShowFlag);
BOOL _pascal	CreatePromptButtons(void);
void _pascal	CreateWriteProgmanBmp(void);
BOOL _pascal	CreateWriteWindow(void);
void _pascal	DeleteAllObjects(void);
void _pascal	DeleteFileOpen(void);
void _pascal	DesktopRcToClientRc(PRECT prc);
void _pascal	DestroyArrowPointer(void);
void _pascal	DestroyBusyBox(void);
void _pascal	DestroyDblClick(void);
void _pascal	DestroyDragWindows(void);
void _pascal	DestroyMouseEndButtons(void);
void _pascal	DisplayArrowPointer(HDC hdc);
void _pascal	DisplayMasterBitmaps(const PPAINTSTRUCT pps);
BOOL _pascal	DitherBitmap(HBITMAP hbmp, const PRECT prc);
void _pascal	doBusyShowMe(UINT idBusyDemo);
void _pascal	doButtonCommand(UINT idButton);
UINT _pascal	DoDialogBox(UINT id, HWND hwndParent, const DLGPROC lpfnDlgProc);
void _pascal	doHint(int idString);
void _pascal	DoNonDemoTextWindow(UINT idText);
void _pascal	doShowMe(void);
void _pascal	DoStandardTextWindow(UINT idText);
void _pascal	DragWindowMovement(HWND hwnd);
void _pascal	DrawAppIcons(const PPAINTSTRUCT pps);
void _pascal	DrawClickCue(HDC hdc, const PPAINTSTRUCT pps, UINT index);
void _pascal	DrawDownClick(void);
void _pascal	DrawErrorMsg(const PPAINTSTRUCT pps);
void _pascal	DrawFocusFrameRect(HDC hdc, const PRECT prc);
void _pascal	DrawIconText(HDC hdc, const PRECT prcIcon, const PSTR pszTitle);
void _pascal	DrawMousePad(const PAINTSTRUCT *pps);
void _pascal	DrawTextBesideButtons(HDC hdc);
void _pascal	DrawTextWindowFrame(HDC hdc, const PRECT prect, const PPAINTSTRUCT pps);
void _pascal	DrawUpClick(void);
void _pascal	DrawWindowFrame(HDC hdc, const PRECT prc, BOOL fDither);
void _pascal	EndDotProcessing(void);
void _pascal	ExpectDoubleClick(HWND hwnd);
void _pascal	FadeOutScreen(void);
void _pascal	FadeOutText(void);
void _pascal	FinishInitializing(void);
void _pascal	FlashFrameRect(void);
void _pascal	FlipBitmapPosition(int index1, int index2);
BOOL _pascal	GetBmpFromTopic(UINT wTopicNumber, BMPDATA *pbmpdata);
UINT _pascal	GetDataIndex(HWND hwnd);
void _pascal	GetGoldenMeanRect(HWND hwnd, PRECT prc);
void _pascal	GetPreloadedBitmap(UINT idBmp);
PSTR _pascal	GetStringResource(UINT idString);
void _pascal	GoBackward(void);
void _pascal	GoForward(void);
void _pascal	HidePromptButtons(void);
void _pascal	InitDblClickLesson(void);
BOOL _pascal	InitInstance(HANDLE hInstance);
BOOL _pascal	InitWindowsSection(void);
void _pascal	InvalidateMousePad(void);
void _pascal	InvalidateTextWindow(void);
BOOL _pascal	IsRectInRect(const PRECT prect1, const PRECT prect2);
BOOL _pascal	IsRectWithinRect(const PRECT prect1, const PRECT prect2);
LPBYTE _pascal	lmemset(LPVOID lpvDst, BYTE bSetVal, UINT wCount);
void _pascal	MenuChange(UINT iChange);
void _pascal	MergeInBitmap(void);
void _pascal	MoveAndDisplayBitmap(int index, int offX, int offY);
void _pascal	NextScreen(void);
void _pascal	NextShowMe(void);
int  _pascal	OnMasterCreateMsg(HWND hwnd);
void _pascal	OnMasterDestroyMsg(void);
void _pascal	PaintBitmap(HDC hdc, UINT index);
void _pascal	PaintHammerScreen(const PPAINTSTRUCT pps);
void _pascal	PopBitmaps(void);
void _pascal	PositionArrow(BOOL fMinimizeButton);
void _pascal	PostNextScreenMessage(void);
BOOL _pascal	ProcessButtonUp(HWND hwnd);
LRESULT _pascal ProcessDotMessages(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void _pascal	ProcessInputCharacter(HWND hwnd, UINT uChar);
void _pascal	ProcessMessage(const PMSG pmsg);
void _pascal	PushBitmaps(void);
BOOL _pascal	RegisterArrowClass(HINSTANCE hinstApp);
void _pascal	RemoveAllBitmaps(void);
void _pascal	RemoveArtAndText(void);
void _pascal	RemoveCueMsg(void);
void _pascal	RemoveErrorMsg(void);
void _pascal	RemoveHammerText(void);
void _pascal	RemoveObject(HGDIOBJ *phobj);
void _pascal	RemoveTextWindowFrame(void);
void _pascal	RePaintBusyBox(const PPAINTSTRUCT pps);
void _pascal	RestoreDemoButton(void);
BOOL _pascal	RetrieveAdvisorString(UINT wTopicNumber, PSTR pszDest, UINT cbDest);
void _pascal	SaveAllScreens(void);
void _pascal	ScreenRectToClientRect(HWND hwndClient, RECT * prc);
void _pascal	SetDefaultWritePosition(void);
void _pascal	SetRectUsingWidths(PRECT prc, int left, int top, int width, int height);
void _pascal	SetTextDimensions(void);
void _pascal	SetupMovingLesson(void);
void _pascal	SetupSizingLesson(void);
void _pascal	ShowContinueButton(void);
void _pascal	ShowDestinations(const PPAINTSTRUCT pps);
void _pascal	ShowProgress(void);
void _pascal	ShrinkTextRect(PRECT prc);
void _pascal	StandardNavCleanup(void);
void _pascal	StartAnimateMoveWindow(HWND hwnd, const PRECT prectDest);
void _pascal	StartATimer(UINT id, UINT timeout);
void _pascal	StartDragDemo(void);
void _pascal	StartHammer(int TimeBetweenClicks);
void _pascal	StartMousePlayback(int xDst, int yDst, UINT fsType, BOOL fOffsetDest);
void _pascal	StartTestNav(void);
void _pascal	StopATimer(UINT id);
void _pascal	StopHammer(void);
void _pascal	TimedAnimateBitmap(void);
void _pascal	TimedHSizeWindow(void);
void _pascal	TimedMoveHammer(void);
void _pascal	TimedMoveWindow(void);
void _pascal	TimedToggleBitmaps(void);
void _pascal	TimedVSizeWindow(void);
void _pascal	UnregisterArrowClass(void);
void _pascal	UseInactiveColor(BOOL fUse);

#ifdef PRIVATE
int _pascal	CountBitmaps(void);
#endif

#ifdef DEBUG
#define DS(string) OutputDebugString(string)
#define DRC(rc) doDRC(#rc, &rc)
#define DI(i) doDI(#i, i)
#define DHEX(i) doDHex(#i, i)
void _pascal doDRC(PSTR pszRcName, PRECT prc);
void _pascal doDI(PSTR pszIntName, int i);
void _pascal doDHex(PSTR pszIntName, UINT ui);
#else
#define DS(string)
#define DRC(rc)
#define DI(i)
#define DHEX(i)
#endif

PBITMAPINFO _pascal CreateBitmapInfoStruct(HBITMAP hbmp);

#ifdef PRIVATE

#define wErrorReport(msg) ErrorReport(msg, __LINE__, __FILE__)
BOOL _pascal ErrorReport(UINT idString, UINT wLine, PSTR pszFile);
void _pascal AssertErrorReport(PSTR pszExpression, UINT line, PSTR pszFile);
void _pascal ShowVersion(HDC hdc);
void _pascal SetShowVersion(PSTR psz);
void _pascal debugRemoveObject(HGDIOBJ *phobj, UINT wLine, PSTR pszFile);

#define wassert(exp) \
{ \
	if (!(exp)) \
	    AssertErrorReport(#exp, __LINE__, __FILE__); \
}

#define REMOVEOBJECT(phobj) debugRemoveObject(phobj, __LINE__, __FILE__)

#else

#define wErrorReport(msg) ErrorReport(msg)
BOOL _pascal ErrorReport(UINT idString);
#define wassert(exp)
#define SetShowVersion(psz)
#define REMOVEOBJECT(phobj) RemoveObject(phobj)

#endif

// These are the window procedures for the various windows

LRESULT CALLBACK ArrowControlProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK ButtonBarWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK ClientWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK DragWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK MainWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK ProgmanWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK WriteWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK AccGroupWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK HelpWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK DummyWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK BmpCtrlProc(HWND, UINT, WPARAM, LPARAM);

// These are the dialog procedures for the various dialogs

int  CALLBACK FakeFileOpen(HWND hwndDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK ChooseLesson(HWND hwndDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK MenuDlgProc(HWND hwndDlg, UINT msg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK InstructionDlgProc(HWND hwndDlg, UINT msg, WPARAM wParam, LPARAM lParam);

// These are various callback functions

UINT  CALLBACK AnimateMoveWindow(HWND hwnd, UINT msg, int index, DWORD dwTime);
UINT  CALLBACK ArrowTimerProc(HWND hwnd, UINT uMsg, WPARAM idTimer, LPARAM dwTime);
UINT  CALLBACK TimerProc(HWND hwnd, UINT msg, int index, DWORD dwTime);
int   CALLBACK WEP(int nSystemExit);
void  CALLBACK StartKeyboardPlayback(char ch, UINT fsType);
DWORD CALLBACK JournalPlaybackProc(int nCode, WPARAM wParam, LPARAM lParam);
DWORD CALLBACK CBTProc(int nCode, WPARAM wParam, LPARAM lParam);

// The following functions are modified from the various C header files
// We use these to reduce the total number of header files loaded, and
// thereby reduce the demands on the compiler's far heap space (always a
// problem due to the size of windows.h).

UINT _cdecl sprintf(PSTR, PSTR, ...);
PSTR _cdecl strcpy(PSTR, PSTR);
PSTR _cdecl strchr(PSTR, char);
UINT _cdecl strlen(PSTR);
void _cdecl strcat(PSTR, PSTR);
PSTR _cdecl strlwr(PSTR);
int  _cdecl  stricmp(PSTR, PSTR);
int  _cdecl abs(int);
PSTR _cdecl strupr(PSTR);
void * _cdecl memcpy(void *, const void *, UINT);
void * _cdecl memset(void *, int, int);
