/****************************************************************************

    MODULE: global.c

    COMMENTS: This module contains all global variables

****************************************************************************/

/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOMM
#define NOCTLMGR
#define NODEFERWINDOWPOS
#define NODRAWTEXT
#define NOGDICAPMASKS
#define NOHELP
#define NOICONS
#define NOKANJI
#define NOKEYSTATES
#define NOMB
#define NOMEMMGR
#define NOMENUS
#define NOMETAFILE
#define NOMINMAX
#define NOOPENFILE
#define NOPROFILER
#define NORASTEROPS
#define NORESOURCE
#define NOSCROLL
#define NOSHOWWINDOW
#define NOSOUND
#define NOSYSCOMMANDS
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOVIRTUALKEYCODES
#define NOWH
#define NOWINMESSAGES
#define NOWINOFFSETS
#define NOWINSTYLES

/* End AddDef created defines */

#define STRICT

#include <windows.h>	// for types and constants
#include "header.h"
#include "text.h"

// The following must agree with IDH_VERSION in wintutor.ref

SZ txtVersion[] = { "2.1" };

HINSTANCE hinstApp;    // current instance

SZ txtMainClassName[] = "tutor";

PSTR pszDragTitle, pszDragMenu;
PSTR pszBtnBarText;

SZ txtSingleSpace[] = " ";
SZ txtZeroLength[] = "";     // zero-length string

// Supported face names

PSTR txtHelv, txtTmsRmn;
PSTR txtKeyString;

#ifdef PRIVATE
SZ szErrorBuf[512];
#endif

BMPDATA bmpdata[MAX_BITMAPS];
BMPDATA bpdPreload, bpdDirs, bpdDrives, bpdCombo, bpdEscKey, bpdSaveScreen;
BMPDATA bpdBullet, bpdDoit;

BOOL fMouseSwapped, fOrgMouseSwapped;
BOOL fDrawCue, fDrawArrowPointer;
BOOL fKillAnimatePointer;
BOOL fShowCursor, fShowDragWindows;
BOOL fWindowSection;	// TRUE when the windows portion is being taught
BOOL fShownToMe, fShowingToMe;
BOOL fDrawIcons, fDrawProgmanIcon, fDrawWriteIcon;
BOOL fHammerDrawing;
BOOL fExpectDoubleClick, fShownDoubleClickWarning;
BOOL fShowSection;
BOOL fNoRedrawBackground;
BOOL f8514;
BOOL fDrawMousePad;
BOOL f486, f286;
BOOL fDragDemo;
BOOL fNextMessageSent;
BOOL fSideBySideDemoBtns;
BOOL fWordDidnotFit, fAdjustRightMargin;
BOOL fBackingUp;
BOOL fMonochrome;

#ifdef PRIVATE
BOOL fCapturing;
BOOL fAsserted;
#endif

HWND hwndMaster, hwndClient, hwndButtonBar, hwndHelp;
HWND hwndContinue, hwndDemo, hwndInstructions, hwndExit;
HWND ahwndDrag[NUM_DRAG_WINDOWS];
HWND ahwndMseEndButtons[NUM_MOUSE_EXIT_BUTTONS];
HWND hwndProgman, hwndWrite, hwndAccGroup, hwndDlgOpen;
HWND ahwndNavButtons[MAX_NAV_BUTTONS];
HWND hwndDlbClick, hwndCurDlg;

HICON hiconGroup, hiconProgman, hiconWrite;

HWND ahwndMoving[NUM_DRAG_WINDOWS];
RECT arcDest[NUM_DRAG_WINDOWS];
RECT arcSrc[NUM_DRAG_WINDOWS];
TIMERPROC lpfnTimerMove, lpfnTimer;

DWORD uTickCount;
int cClicks;
DWORD idTimers;

MSG msg;	 // Can NOT be a local variable

int aSysIndex[COLOR_ENDCOLORS + 1];
DWORD aRgbSaveSysColors[COLOR_ENDCOLORS + 1];
int cSystemColors;

RECT rcMainText, rcErrorText, rcOrgWrite;
RECT rcWriteIcon, rcProgmanIcon, rcAccIcon, rcMainIcon;
RECT rcFocus, rcHilight;
RECT rcCue, rcArrow, rcArrow2;
RECT rcClickObject;
RECT rcRestore;
RECT rcMove;

// rcClientProgman is a copy of rcProgman in Client coordinates

RECT rcProgman, rcClientProgman;

int offProgmanIcon, offWriteIcon, offAccIcon, offMainIcon;

#ifdef OFFDESKTOP
int offXDesktop, offYDesktop;
#endif

int nHelv10CharHeight, nStandardCharHeight;
int cLeadCharDiff, cSmallCapCharDiff;
char chBreakChar;

DRAGWINDOWDATA dragdata[NUM_DRAG_WINDOWS];

NC ncDatabase;

PPARA *pparaMaster;
PPARA *pparaError;

HBRUSH hbrBlack, hbrWhite, hbrLtGray, hbrGreen;
HBRUSH hbrCue, hbrCueBorder, hbrMousePad;
HBRUSH hbrDitherBlack, hbrDitherLtGray, hbrDYellow, hbrDGray;

HCURSOR hcurArrow, hcurClicked, hcurFakeMou, hcurCurrent;

HDC hdcClient;		// device context for the screen display
HDC hdcMemory;		// memory device context
HDC hdcDesktop; 	// device context for the entire desktop

HFONT hfontHelv10Normal, hfontHelv8Normal, hfontTmsRmn22, hfontTmsRmn24;
HFONT hfontBold;

HBITMAP hbmpUpArrow;
HBITMAP hbmpDitherBlack, hbmpDitherLtGray, hbmpDYellow, hbmpDGray;

POINT ptSrc;
POINT ptDst;

RECT arcAccIcons[MAX_ACC_ICONS] = {
	{  16, 5,  16 + 32, 5 + 32 },
	{  76, 5,  76 + 32, 5 + 32 },
	{ 136, 5, 136 + 32, 5 + 32 },
	{ 196, 5, 196 + 32, 5 + 32 },
};

BITMAP bmpReduce;	// bitmap dimensions of the 'Reduce' control

UINT cOutOfPlace;	// number of drag windows out of position
UINT iLesson;
UINT iScreen;
UINT uCaptionHeight;
UINT uWidthTitleBmp, uHeightTitleBmp;
UINT uQueryType;
UINT idPreloadBitmap;
UINT fsPromptHidden;
UINT uWidthNumberedList;
UINT fsBusyHint;
UINT fsCurDialog;

int nScreenHeight, nScreenWidth, nClientHeight, nClientWidth;
int nCueClickStr;
int cWrongButtonClicks;
int cbBtnHeight;
int iIceCreamFile;
int nRcIncrement;
int nJournalUpdateBitmap, nJournalBitmapIndexHand, nJournalBitmapIndexGroup;
