/****************************************************************************/
/*									    */
/*  WINFILE.C - 							    */
/*									    */
/*	Windows File System Application 				    */
/*									    */
/****************************************************************************/

#include "winfile.h"
#include "winnet.h"
#include "lfn.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  Global Variables -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL	    bNetAdmin		    = FALSE;
BOOL	    bMinOnRun		    = FALSE;
BOOL	    wTextAttribs	    = TA_LOWERCASE;
BOOL	    bStatusBar		    = TRUE;
BOOL	    bExitWindows	    = FALSE;
BOOL	    bConfirmDelete	    = TRUE;
BOOL	    bConfirmSubDel	    = TRUE;
BOOL	    bConfirmReplace	    = TRUE;
BOOL	    bConfirmMouse	    = TRUE;
BOOL	    bConfirmFormat	    = TRUE;
BOOL	    bSearchSubs		    = TRUE;
BOOL	    bUserAbort		    = FALSE;
BOOL	    bConnect		    = FALSE;
BOOL	    bDisconnect 	    = FALSE;
BOOL	    bFileSysChanging	    = FALSE;
BOOL	    fShowSourceBitmaps	    = TRUE;
BOOL	bMultiple;		// used to indicate multiple selection
BOOL	bFSCTimerSet = FALSE;
BOOL	bStoleTreeData = FALSE;
BOOL	bSaveSettings = TRUE;


char	    chFirstDrive;			/* 'A' or 'a' */

char	    szExtensions[]	    = "Extensions";
char	    szFrameClass[]	    = "WFS_Frame";
char	    szTreeClass[]	    = "WFS_Tree";
char	    szDrivesClass[]	    = "WFS_Drives";
char	    szTreeControlClass[]    = "DirTree";
char	    szDirClass[]	    = "WFS_Dir";
char	    szSearchClass[]	    = "WFS_Search";

char	    szMinOnRun[]	    = "MinOnRun";
char	    szStatusBar[]	    = "StatusBar";
char	    szSaveSettings[]	    = "Save Settings";

char	    szConfirmDelete[]	    = "ConfirmDelete";
char	    szConfirmSubDel[]	    = "ConfirmSubDel";
char	    szConfirmReplace[]	    = "ConfirmReplace";
char	    szConfirmMouse[]	    = "ConfirmMouse";
char	    szConfirmFormat[]	    = "ConfirmFormat";
char	    szDirKeyFormat[]	    = "dir%d";
char	    szWindow[]		    = "Window";
char        szFace[]		    = "Face";
char        szSize[]		    = "Size";
char	    szLowerCase[]	    = "LowerCase";
char	    szFaceWeight[]	    = "FaceWeight";
char 	    szAddons[] 		    = "AddOns";
char        szUndelete[] 	    = "UNDELETE.DLL";

char	    szDefPrograms[]	    = "EXE COM BAT PIF";
char	    szINIFile[] 	    = "WINFILE.INI";
char	    szWindows[] 	    = "Windows";
char	    szPrevious[]	    = "Previous";
char	    szSettings[]	    = "Settings";
char	    szInternational[]	    = "Intl";
char	    szStarDotStar[]	    = "*.*";
char	    szNULL[]		    = "";
char	    szBlank[]		    = " ";
char	    szEllipses[]	    = "...";
char	    szReservedMarker[]	    = "FAT16   ";
char	    szNetwork[] 	    = "Network";

char	    szDirsRead[32];
char	    szCurrentFileSpec[14]   = "*.*";
#ifdef JAPAN
char	    szShortDate[11]	    = "yy/MM/dd";
#else
char	    szShortDate[11]	    = "MM/dd/yy";
#endif
char	    szTime[2]		    = ":";
#ifdef JAPAN
// Since Japanese default time format is 24-hour system,
// sz1159 and sz2359 should be null.
char	    sz1159[9]		    = "";
char	    sz2359[9]		    = "";
#else
char	    sz1159[9]		    = "AM";
char	    sz2359[9]		    = "PM";
#endif
char	    szComma[2]		    = ",";
char	    szListbox[]		    = "ListBox";	// window style

char	    szTheINIFile[64+12+3];
char	    szTitle[128];
char	    szMessage[MAXMESSAGELEN+1];
char	    szSearch[MAXPATHLEN+1];
char	    szStatusTree[80];
char	    szStatusDir[80];
char	    szOriginalDirPath[64+12+3]; /* OEM string!!!!!! */
char 	    szBytes[10];
char 	    szSBytes[10];


LPDOSDTA    lpDTAGlobal;

EFCB	    VolumeEFCB ={
			  0xFF,
			  0, 0, 0, 0, 0,
			  ATTR_VOLUME,
			  0,
			  '?','?','?','?','?','?','?','?','?','?','?',
			  0, 0, 0, 0, 0,
			  '?','?','?','?','?','?','?','?','?','?','?',
			  0, 0, 0, 0, 0, 0, 0, 0, 0
			};

int	    cDrives;
int	    dxDrive;
int	    dyDrive;
int	    dxDriveBitmap;
int	    dyDriveBitmap;
int	    dxEllipses;
int	    dxFolder;
int	    dyFolder;
int	    dyBorder;			/* System Border Width/Height	    */
int	    dyBorderx2; 		/* System Border Width/Height * 2   */
int	    dyStatus;			/* Status Bar height		    */
int	    dxStatusField;
int	    dxText;			/* System Font Width 'M'	    */
int	    dyText;			/* System Font Height		    */
//int	    dxFileName;
int	    dyFileName;
int	    iCurrentDrive;		/* Logical # of the current drive   */
int	    iFormatDrive;		/* Logical # of the drive to format */
int	    nFloppies;			/* Number of Removable Drives	    */
int	    rgiDrive[26];
int	    rgiInt13Drive[26];
int	    rgiDrivesOffset[26];
int	    iSelHilite		    = -1;
#ifdef JAPAN
int	    iTime		    = 1;	/* Default to 24-hour time  */
int	    iTLZero		    = FALSE;	/* Default to non-leading zeros */
#else
int	    iTime		    = 0;	/* Default to 12-hour time  */
int	    iTLZero		    = TRUE;	/* Default to leading zeros */
#endif
int	    cDisableFSC 	    = 0;	/* has fsc been disabled?   */
int	    dxFrame;
int	    dxClickRect;
int	    dyClickRect;
int	    iNumWindows = 0;

HANDLE	hAccel		    = NULL;
HANDLE	hAppInstance;

HBITMAP hbmBitmaps	= NULL;
HDC	hdcMem		= NULL;

int iCurDrag = 0;

HICON	hicoTree 	= NULL;
HICON	hicoTreeDir 	= NULL;
HICON	hicoDir 	= NULL;

HWND    hdlgProgress;
HWND    hwndFrame	= NULL;
HWND    hwndMDIClient	= NULL;
HWND    hwndSearch	= NULL;
HWND    hwndDragging	= NULL;

PSTR    szPrograms;
PSTR    szDocuments;

WORD    wSuperDlgMode;
WORD    wFATSector	= -1;
WORD    wFATMode	= 0;
WORD    wDOSversion;
WORD	wHelpMessage;
WORD	wBrowseMessage;
WORD	xTreeMax = 0; // current width of widest tree window

WORD    wNewView 	= VIEW_NAMEONLY;
WORD    wNewSort	= IDD_NAME;
WORD    wNewAttribs	= ATTR_DEFAULT;

LONG lFreeSpace = -1L;
LONG lTotalSpace = -1L;

HFONT hFont;
HFONT hFontStatus;
char szWinfileHelp[] = "WINFILE.HLP";

int iNumExtensions = 0;
EXTENSION extensions[MAX_EXTENSIONS];

FM_UNDELETE_PROC lpfpUndelete = NULL;
BOOL NEAR PASCAL EnablePropertiesMenu (HWND);
FARPROC lpfpNextHook = NULL;

WORD wMenuID = 0;
DWORD dwMenuBits = 0L;
DWORD dwContext = 0L;

HANDLE hModUndelete = NULL;


/*--------------------------------------------------------------------------*/
/*									    */
/*  WinMain() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL WinMain(HANDLE hInst, HANDLE hPrevInst, LPSTR lpCmdLine, int nCmdShow)
{
  MSG	    msg;

  if (!InitFileManager(hInst, hPrevInst, lpCmdLine, nCmdShow)) {
      FreeFileManager();
      return FALSE;
  }

  while (GetMessage(&msg, NULL, 0, 0)) {

      // since we use RETURN as an accelerator we have to manually
      // restore ourselves when we see VK_RETURN and we are minimized

      if (msg.message == WM_SYSKEYDOWN && msg.wParam == VK_RETURN && IsIconic(hwndFrame)) {
          ShowWindow(hwndFrame, SW_NORMAL);
      } else {
      	  if (!TranslateMDISysAccel(hwndMDIClient, &msg) &&
	      (!hwndFrame || !TranslateAccelerator(hwndFrame, hAccel, &msg))) {
	  	TranslateMessage(&msg);
	  	DispatchMessage(&msg);
      	  }
      }
  }

  FreeFileManager();

  return msg.wParam;
}


#ifdef LFN
VOID NEAR PASCAL NoRunInLongDir(HWND hwndActive, HMENU hMenu)
{
  char szTemp[MAXPATHLEN];
  WORD wMenuFlags;

  // cannot run in a long directory
  SendMessage(hwndActive, FS_GETDIRECTORY, MAXPATHLEN,
	    (DWORD)(LPSTR)szTemp);
  StripBackslash(szTemp);
  wMenuFlags = IsLFN(szTemp) ? MF_BYCOMMAND | MF_GRAYED
				  : MF_BYCOMMAND | MF_ENABLED;
  EnableMenuItem(hMenu, IDM_RUN, wMenuFlags);
}
#endif


/*--------------------------------------------------------------------------*/
/*									    */
/*  FrameWndProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL FrameWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam)
{
  RECT	   rc;
  HMENU    hMenu;

  STKCHK();

  switch (wMsg)
    {
      case WM_CREATE:
	{
	  CLIENTCREATESTRUCT	ccs;

	  /* Store the Frame's hwnd. */
	  hwndFrame = hWnd;

	  // ccs.hWindowMenu = GetSubMenu(GetMenu(hWnd), IDM_WINDOW);
	  // the extensions haven't been loaded yet so the window
	  // menu is in the position of the first extensions menu
	  ccs.hWindowMenu = GetSubMenu(GetMenu(hWnd), IDM_EXTENSIONS);
	  ccs.idFirstChild = IDM_CHILDSTART;

	  // create the MDI client at aproximate size to make sure
	  // "run minimized" works

	  GetClientRect(hwndFrame, &rc);

	  hwndMDIClient = CreateWindow("MDIClient", NULL,
				       WS_CHILD | WS_CLIPCHILDREN | WS_VSCROLL | WS_HSCROLL | WS_BORDER,
 				       // -dyBorder, -dyBorder,
 				       // rc.right + dyBorder, 
 				       // rc.bottom - dyBorder - (bStatusBar ? dyStatus + dyBorder : 0),
				       0, 0, rc.right, rc.bottom,
				       hWnd, 1, hAppInstance, (LPSTR)&ccs);
	  if (!hwndMDIClient)
	      return -1L;

	  break;
	}

      case WM_INITMENUPOPUP:
	{
	  BOOL	    bMaxed;
	  WORD	    wSort;
	  WORD	    wView;
	  WORD	    wMenuFlags;
	  HWND	    hwndActive;
	  DWORD     dwTemp;
	  HWND	    hwndTree, hwndDir;
#ifdef LFN
	  BOOL	    bLFN;
#endif

	  dwTemp = SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L);
	  hwndActive = (HWND)(LOWORD(dwTemp));
	  bMaxed = HIWORD(dwTemp);

	  hwndTree = HasTreeWindow(hwndActive);
	  hwndDir = HasDirWindow(hwndActive);
	  wSort = GetWindowWord(hwndActive, GWW_SORT);
	  wView = GetWindowWord(hwndActive, GWW_VIEW);

	  hMenu = (HMENU)wParam;

	  wMenuFlags = MF_BYCOMMAND | MF_ENABLED;

#ifdef LFN
	  bLFN = IsLFNSelected();
#else
#define bLFN FALSE
#endif

	  switch (LOWORD(lParam)-bMaxed)
	    {
	      case IDM_FILE:
		{
		  PSTR	   pSel;

		  if (!hwndDir)
		      wMenuFlags = MF_BYCOMMAND | MF_GRAYED;

		  // EnableMenuItem(hMenu, IDM_PRINT,    wMenuFlags);
		  EnableMenuItem(hMenu, IDM_SELALL,   wMenuFlags);
		  EnableMenuItem(hMenu, IDM_DESELALL, wMenuFlags);

		  if (hwndActive == hwndSearch || hwndDir)
		  	wMenuFlags = MF_BYCOMMAND;
		  else
		  	wMenuFlags = MF_BYCOMMAND | MF_GRAYED;

		  // EnableMenuItem(hMenu, IDM_ATTRIBS, wMenuFlags);
		  EnableMenuItem(hMenu, IDM_SELECT, wMenuFlags);

		  dwTemp = SendMessage(hwndActive, FS_GETSELECTION, 1, 0L);

		  pSel = (PSTR)LOWORD(dwTemp);

		  // can't print an lfn thing or a directory.
		  wMenuFlags = (bLFN || HIWORD(dwTemp))
			     ? MF_BYCOMMAND | MF_DISABLED | MF_GRAYED
			     : MF_BYCOMMAND | MF_ENABLED;

		  EnableMenuItem(hMenu, IDM_PRINT, wMenuFlags);

		  // can't open an LFN file but can open an LFN dir
		  wMenuFlags = (bLFN && !HIWORD(dwTemp))
			     ? MF_BYCOMMAND | MF_DISABLED | MF_GRAYED
			     : MF_BYCOMMAND | MF_ENABLED;

		  EnableMenuItem(hMenu, IDM_OPEN, wMenuFlags);

                  // See if we can enable the Properties... menu
                  if (EnablePropertiesMenu (hwndActive))
                     wMenuFlags = MF_BYCOMMAND;
                  else
                     wMenuFlags = MF_BYCOMMAND | MF_GRAYED;
                  EnableMenuItem (hMenu, IDM_ATTRIBS, wMenuFlags);

		  LocalFree((HANDLE)pSel);

                 
#ifdef LFN
		  NoRunInLongDir(hwndActive, hMenu);
#endif
		  break;
		}

	      case IDM_DISK:

		  /* Don't allow Format/DiskCopy/Label/SysDisk under OS/2! */
		  if (HIBYTE(wDOSversion) >= 10) {
		      EnableMenuItem(hMenu, IDM_DISKCOPY, MF_BYCOMMAND | MF_GRAYED);
		      EnableMenuItem(hMenu, IDM_LABEL, MF_BYCOMMAND | MF_GRAYED);
		      EnableMenuItem(hMenu, IDM_FORMAT, MF_BYCOMMAND | MF_GRAYED);
		      EnableMenuItem(hMenu, IDM_SYSDISK, MF_BYCOMMAND | MF_GRAYED);
		  }

		  // be sure not to allow disconnect while any trees
		  // are still being read (iReadLevel != 0)

		  if (bDisconnect) {
		      int i;

		      wMenuFlags = MF_BYCOMMAND | MF_GRAYED;

		      if (!iReadLevel) {
		          for (i=0; i < cDrives; i++) {
			      wParam = rgiDrive[i];
			      if ((!IsCDRomDrive(wParam)) && (IsNetDrive(wParam)))  {
			          wMenuFlags = MF_BYCOMMAND | MF_ENABLED;
			          break;
			      }
			  }
		      }
		      EnableMenuItem(hMenu, IDM_DISCONNECT, wMenuFlags);
		  } else {
		      if (iReadLevel)
		          EnableMenuItem(hMenu, IDM_CONNECTIONS, MF_BYCOMMAND | MF_GRAYED);
		      else
		          EnableMenuItem(hMenu, IDM_CONNECTIONS, MF_BYCOMMAND | MF_ENABLED);
		  }

		  break;

	      case IDM_TREE:
		  if (!hwndTree || iReadLevel)
		      wMenuFlags = MF_BYCOMMAND | MF_GRAYED;

		  EnableMenuItem(hMenu, IDM_EXPONE,	wMenuFlags);
		  EnableMenuItem(hMenu, IDM_EXPSUB,	wMenuFlags);
		  EnableMenuItem(hMenu, IDM_EXPALL,	wMenuFlags);
		  EnableMenuItem(hMenu, IDM_COLLAPSE,	wMenuFlags);
		  EnableMenuItem(hMenu, IDM_ADDPLUSES,	wMenuFlags);

		  if (hwndTree)
			  CheckMenuItem(hMenu, IDM_ADDPLUSES, GetWindowWord(hwndActive, GWW_VIEW) & VIEW_PLUSES ? MF_CHECKED | MF_BYCOMMAND : MF_UNCHECKED | MF_BYCOMMAND);

		  break;

	      case IDM_VIEW:
		  EnableMenuItem(hMenu, IDM_VNAME,    wMenuFlags);
		  EnableMenuItem(hMenu, IDM_VDETAILS, wMenuFlags);
		  EnableMenuItem(hMenu, IDM_VOTHER,   wMenuFlags);

		  if (hwndActive == hwndSearch || IsIconic(hwndActive))
		      wMenuFlags = MF_BYCOMMAND | MF_GRAYED;
		  else {
		      CheckMenuItem(hMenu, IDM_BOTH, hwndTree && hwndDir ? MF_CHECKED | MF_BYCOMMAND : MF_UNCHECKED | MF_BYCOMMAND);
		      CheckMenuItem(hMenu, IDM_DIRONLY, !hwndTree && hwndDir ? MF_CHECKED | MF_BYCOMMAND : MF_UNCHECKED | MF_BYCOMMAND);
		      CheckMenuItem(hMenu, IDM_TREEONLY, hwndTree && !hwndDir ? MF_CHECKED | MF_BYCOMMAND : MF_UNCHECKED | MF_BYCOMMAND);
		  }

		  EnableMenuItem(hMenu, IDM_BOTH,      wMenuFlags);
		  EnableMenuItem(hMenu, IDM_TREEONLY,  wMenuFlags);
		  EnableMenuItem(hMenu, IDM_DIRONLY,   wMenuFlags);
		  EnableMenuItem(hMenu, IDM_SPLIT,     wMenuFlags);

		  EnableMenuItem(hMenu, IDM_VINCLUDE, wMenuFlags);

		  wView &= VIEW_EVERYTHING;

		  CheckMenuItem(hMenu, IDM_VNAME,   (wView == VIEW_NAMEONLY) ? MF_CHECKED | MF_BYCOMMAND : MF_UNCHECKED | MF_BYCOMMAND);
		  CheckMenuItem(hMenu, IDM_VDETAILS,(wView == VIEW_EVERYTHING) ? MF_CHECKED | MF_BYCOMMAND : MF_UNCHECKED | MF_BYCOMMAND);
		  CheckMenuItem(hMenu, IDM_VOTHER,  (wView != VIEW_NAMEONLY && wView != VIEW_EVERYTHING) ? MF_CHECKED | MF_BYCOMMAND : MF_UNCHECKED | MF_BYCOMMAND);

		  CheckMenuItem(hMenu, IDM_BYNAME, (wSort == IDD_NAME) ? MF_CHECKED | MF_BYCOMMAND : MF_UNCHECKED | MF_BYCOMMAND);
		  CheckMenuItem(hMenu, IDM_BYTYPE, (wSort == IDD_TYPE) ? MF_CHECKED | MF_BYCOMMAND : MF_UNCHECKED | MF_BYCOMMAND);
		  CheckMenuItem(hMenu, IDM_BYSIZE, (wSort == IDD_SIZE) ? MF_CHECKED | MF_BYCOMMAND : MF_UNCHECKED | MF_BYCOMMAND);
		  CheckMenuItem(hMenu, IDM_BYDATE, (wSort == IDD_DATE) ? MF_CHECKED | MF_BYCOMMAND : MF_UNCHECKED | MF_BYCOMMAND);

		  if (hwndDir)
		      wMenuFlags = MF_BYCOMMAND | MF_ENABLED;
		  else
		      wMenuFlags = MF_BYCOMMAND | MF_GRAYED;

		  EnableMenuItem(hMenu, IDM_BYNAME, wMenuFlags);
		  EnableMenuItem(hMenu, IDM_BYTYPE, wMenuFlags);
		  EnableMenuItem(hMenu, IDM_BYSIZE, wMenuFlags);
		  EnableMenuItem(hMenu, IDM_BYDATE, wMenuFlags);

	      	  break;

		case IDM_OPTIONS:
		  if (iReadLevel)
		      wMenuFlags = MF_BYCOMMAND | MF_GRAYED;

		  EnableMenuItem(hMenu, IDM_ADDPLUSES, wMenuFlags);
		  EnableMenuItem(hMenu, IDM_EXPANDTREE, wMenuFlags);

		  break;

		default:
		  {
		  int pos = (int)LOWORD(lParam) - bMaxed;
		  int index;

		  if ((pos >= IDM_EXTENSIONS) && (pos < (iNumExtensions + IDM_EXTENSIONS))) {
		  	// HIWORD(lParam) is the menu handle
			// LOWORD(lParam) is menu item delta.  DLL should
			// add this to it's menu id if it want's to
			// change the menu.

			index = pos - IDM_EXTENSIONS;

		  	(extensions[index].ExtProc)(hwndFrame, FMEVENT_INITMENU, MAKELONG(extensions[index].Delta, hMenu));
		  }
		  break;
		  }
	    }
	  break;
	}

      case WM_PAINT:
	{
	  HDC		hdc;
	  RECT		rcTemp;
	  HBRUSH	hBrush;
	  PAINTSTRUCT	ps;
	  BOOL bEGA;
	  HFONT hFontOld;

	  hdc = BeginPaint(hWnd, &ps);

	  if (!IsIconic(hWnd) && bStatusBar) {

	  	GetClientRect(hWnd, &rc);
		hFontOld = SelectObject(hdc, hFontStatus);

		// status area, leave room for the top border
  		rc.top = rc.bottom - dyStatus + dyBorder;

	  	bEGA = GetNearestColor(hdc, GetSysColor(COLOR_BTNHIGHLIGHT)) ==
		       GetNearestColor(hdc, GetSysColor(COLOR_BTNFACE));

		if (!bEGA) {

			// displays with button shadows

			// draw the frame

	  		if (hBrush = CreateSolidBrush(GetSysColor(COLOR_BTNFACE))) {

				// top bottom

				rcTemp = rc;
				rcTemp.bottom = rcTemp.top + dyBorderx2;
				FillRect(hdc, &rcTemp, hBrush);

				rcTemp = rc;
				rcTemp.top = rcTemp.bottom - dyBorderx2;
				FillRect(hdc, &rcTemp, hBrush);

				// left right

				rcTemp = rc;
				rcTemp.right = 8 * dyBorder;
				FillRect(hdc, &rcTemp, hBrush);

				rcTemp = rc;
				rcTemp.left = dxStatusField * 2 - 8 * dyBorder;
				FillRect(hdc, &rcTemp, hBrush);

				// middle

				rcTemp = rc;
				rcTemp.left  = dxStatusField - 4 * dyBorder;
				rcTemp.right = dxStatusField + 4 * dyBorder; 
				FillRect(hdc, &rcTemp, hBrush);

				DeleteObject(hBrush);
			}

			// shadow

	  		if (hBrush = CreateSolidBrush(GetSysColor(COLOR_BTNSHADOW))) {

				// left

				rcTemp.left   = 8 * dyBorder;
				rcTemp.right  = dxStatusField - 4 * dyBorder;
				rcTemp.top    = rc.top + dyBorderx2;
				rcTemp.bottom = rcTemp.top + dyBorder;
				FillRect(hdc, &rcTemp, hBrush);

				// right

				rcTemp.left   = dxStatusField + 4 * dyBorder;
				rcTemp.right  = dxStatusField * 2 - 8 * dyBorder;
				FillRect(hdc, &rcTemp, hBrush);

				// left side 1

				rcTemp = rc;
				rcTemp.left = 8 * dyBorder;
				rcTemp.right = rcTemp.left + dyBorder;
				rcTemp.top += dyBorderx2;
				rcTemp.bottom -= dyBorderx2;
				FillRect(hdc, &rcTemp, hBrush);

				// left side 2

				rcTemp.left = dxStatusField + 4 * dyBorder;
				rcTemp.right = rcTemp.left + dyBorder;
				FillRect(hdc, &rcTemp, hBrush);

	  			DeleteObject(hBrush);
			}
			// the hilight

			// hilight

	  		if (hBrush = CreateSolidBrush(GetSysColor(COLOR_BTNHIGHLIGHT))) {

				// left

				rcTemp.left   = 8 * dyBorder;
				rcTemp.right  = dxStatusField - 4 * dyBorder;
				rcTemp.top    = rc.bottom - 3 * dyBorder;
				rcTemp.bottom = rcTemp.top + dyBorder;
				FillRect(hdc, &rcTemp, hBrush);

				// right

				rcTemp.left   = dxStatusField + 4 * dyBorder;
				rcTemp.right  = dxStatusField * 2 - 8 * dyBorder;
				FillRect(hdc, &rcTemp, hBrush);

				// left side 1

				rcTemp = rc;
				rcTemp.left = dxStatusField - 5 * dyBorder;
				rcTemp.right = rcTemp.left + dyBorder;
				rcTemp.top += dyBorderx2;
				rcTemp.bottom -= dyBorderx2;
				FillRect(hdc, &rcTemp, hBrush);

				// left side 2

				rcTemp.left = 2 * dxStatusField - 9 * dyBorder;
				rcTemp.right = rcTemp.left + dyBorder;
				FillRect(hdc, &rcTemp, hBrush);

	  			DeleteObject(hBrush);
			}
		}

		// solid black line across top (above the status rc)

	  	if (hBrush = CreateSolidBrush(GetSysColor(COLOR_BTNTEXT))) {
			rcTemp = rc;
			rcTemp.bottom = rcTemp.top;
			rcTemp.top -= dyBorder;
			FillRect(hdc, &rcTemp, hBrush);
			DeleteObject(hBrush);
		}
		
		// set the text and background colors

		SetTextColor(hdc, GetSysColor(COLOR_BTNTEXT));
		SetBkColor(hdc, GetSysColor(COLOR_BTNFACE));

	  	// now the text, with a gray background

		rcTemp.top    = rc.top + 3 * dyBorder;
		rcTemp.bottom = rc.bottom - 3 * dyBorder;
		rcTemp.left   = 9 * dyBorder;
		rcTemp.right  = dxStatusField - 5 * dyBorder;

     	  	ExtTextOut(hdc, rcTemp.left + dyBorderx2, rcTemp.top, 
	  		ETO_OPAQUE | ETO_CLIPPED, bEGA ? &rc : &rcTemp, szStatusTree, lstrlen(szStatusTree), NULL);

		rcTemp.left    = dxStatusField + 5 * dyBorder;
		rcTemp.right   = dxStatusField * 2 - 9 * dyBorder;

     	  	ExtTextOut(hdc, rcTemp.left + dyBorderx2, rcTemp.top, 
	  		bEGA ? ETO_CLIPPED : ETO_OPAQUE | ETO_CLIPPED, &rcTemp, szStatusDir, lstrlen(szStatusDir), NULL);

		if (hFontOld)
			SelectObject(hdc, hFontOld);
	  }

	  EndPaint(hWnd, &ps);
	  break;
	}

      case WM_DESTROY:
	  FileCDR(NULL);
	  if (!WinHelp(hwndFrame, szWinfileHelp, HELP_QUIT, 0L)) {
                MyMessageBox(hwndFrame, IDS_WINFILE, IDS_WINHELPERR, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
          }      
	  hwndFrame = NULL;
	  PostQuitMessage(0);
	  break;

      case WM_SIZE:
	  if (wParam != SIZEICONIC) {
		int dx, dy;

		// make things look good by putting WS_BORDER on the
		// client, then adjust the thing so it gets clipped

		dx = LOWORD(lParam) + 2 * dyBorder;
		dy = HIWORD(lParam) + 2 * dyBorder;
		if (bStatusBar)
			dy -= dyStatus;

		MoveWindow(hwndMDIClient, -dyBorder, -dyBorder, dx, dy, TRUE);

		if (bStatusBar) {
			GetClientRect(hwndFrame, &rc);
			rc.top = rc.bottom - dyStatus;
			InvalidateRect(hWnd, &rc, TRUE);
		}
	    }
	  break;

      case WM_TIMER:

      	  // this came from a FSC that wasn't generated by us
	  bFSCTimerSet = FALSE;
	  KillTimer(hWnd, 1);
	  EnableFSC();
	  break;

      case WM_FILESYSCHANGE:
	{
	  LPSTR lpTo;

	  // if its a rename (including those trapped by kernel)
	  // find the destination
	  if (wParam == FSC_RENAME || wParam == 0x8056)
	    {
	      if (wParam == 0x8056)
		  lpTo = (LPSTR)(PSTR)LOWORD(lParam);
	      else
		  lpTo = (LPSTR)lParam;
	      while (*lpTo++)
		  ;
	    }
	  else
	      lpTo = NULL;

	  ChangeFileSystem(wParam, (LPSTR)lParam, lpTo);
	  break;
	}

      case WM_SYSCOLORCHANGE:
      case WM_WININICHANGE:
	  if (!lParam || !lstrcmpi((LPSTR)lParam, szInternational))
	    {
	      HWND hwnd;
	      GetInternational();

    	      for (hwnd = GetWindow(hwndMDIClient,GW_CHILD);
	 	   hwnd;
	 	   hwnd = GetWindow(hwnd,GW_HWNDNEXT)) {

			if (!GetWindow(hwnd, GW_OWNER))
			      InvalidateRect(hwnd, NULL, TRUE);
	      }
	    }
	  if (!lParam || !lstrcmpi((LPSTR)lParam, "colors"))	// win.ini section [colors]
	    {
	      HWND hwnd;

	      DeleteBitmaps();
	      LoadBitmaps();

	      InitDriveBitmaps();	// reset the drive bitmaps

	      // we need to recread the drives windows to change
	      // the bitmaps

    	      for (hwnd = GetWindow(hwndMDIClient,GW_CHILD);
	 	   hwnd;
	 	   hwnd = GetWindow(hwnd,GW_HWNDNEXT)) {

			if (!GetWindow(hwnd, GW_OWNER))
			      SendMessage(hwnd, FS_CHANGEDRIVES, 0, 0L);
	      }
	    }
	  break;

      case FM_GETFOCUS:
      case FM_GETDRIVEINFO:
      case FM_GETSELCOUNT:	
      case FM_GETSELCOUNTLFN:	
      case FM_GETFILESEL:
      case FM_GETFILESELLFN:
      case FM_REFRESH_WINDOWS:
      case FM_RELOAD_EXTENSIONS:
      	 return ExtensionMsgProc(wMsg, wParam, lParam);
      	 break;

      case WM_MENUSELECT:
         if (HIWORD(lParam)) {
                // Save the menu the user selected 
                wMenuID = wParam;
                dwMenuBits = lParam;
		if (wMenuID >= IDM_CHILDSTART && wMenuID < IDM_HELPINDEX)
			wMenuID = IDM_CHILDSTART;
         }
         break;

      case WM_ENDSESSION:
      	  if (wParam) {
		/* Yeah, I know I shouldn't have to save this, but I don't
		 * trust anybody
		 */
		BOOL bSaveExit = bExitWindows;
		bExitWindows = FALSE;

		/* Simulate an exit command to clean up, but don't display
		 * the "are you sure you want to exit", since somebody should
		 * have already taken care of that, and hitting Cancel has no
		 * effect anyway.
		 */
		AppCommandProc(IDM_EXIT, 0L);
		bExitWindows = bSaveExit;
	  }
	  break;

      case WM_CLOSE:

	  if (iReadLevel) {
		bCancelTree = 2;
	  	break;
	  }

	  wParam = IDM_EXIT;

	  /*** FALL THRU ***/

      case WM_COMMAND:
	  if (AppCommandProc(wParam, lParam))
	      break;
	  if (wParam == IDM_EXIT)
	    {

	      FreeExtensions();
	      if (hModUndelete >= 32)
		  FreeLibrary(hModUndelete);

	      DestroyWindow(hWnd);
	      break;
	    }
	  /*** FALL THRU ***/

      default:

      	  if (wMsg == wHelpMessage) {

		if (wParam == MSGF_MENU) {
		
			// Get outta menu mode if help for a menu item 

			if (wMenuID && HIWORD(dwMenuBits)) {
				WORD m = wMenuID;	// save
				DWORD mb = dwMenuBits;

				SendMessage(hWnd, WM_CANCELMODE, 0, 0L);

				wMenuID   = m;		// restore
				dwMenuBits = mb;
			}

			if (!(LOWORD(dwMenuBits) & MF_POPUP)) {

				if (LOWORD(dwMenuBits) & MF_SYSMENU)
					dwContext = IDH_SYSMENU;
				else 
					dwContext = wMenuID + IDH_HELPFIRST;

				WFHelp(hWnd);
			}

		} else if (wParam == MSGF_DIALOGBOX) {

			// context range for message boxes

			if (dwContext >= IDH_MBFIRST && dwContext <= IDH_MBLAST)
				WFHelp(hWnd);
			else
				// let dialog box deal with it
				PostMessage(GetRealParent((HWND)lParam), wHelpMessage, 0, 0L);
		}

	  } else {
	  	return DefFrameProc(hWnd, hwndMDIClient, wMsg, wParam, lParam);
	  }
    }

  return 0L;
}


int FAR PASCAL MessageFilter(int nCode, WORD wParam, LPMSG lpMsg)
{

  if (nCode < 0)
      goto DefHook;

  if (nCode == MSGF_MENU) {

      if (lpMsg->message == WM_KEYDOWN && lpMsg->wParam == VK_F1) {
          // Window of menu we want help for is in loword of lParam.

          PostMessage(hwndFrame, wHelpMessage, MSGF_MENU, MAKELONG((WORD)lpMsg->hwnd,0));
          return 1;
      }

  } else if (nCode == MSGF_DIALOGBOX) {

      if (lpMsg->message == WM_KEYDOWN && lpMsg->wParam == VK_F1) {
          // Dialog box we want help for is in loword of lParam 

          PostMessage(hwndFrame, wHelpMessage, MSGF_DIALOGBOX, MAKELONG(lpMsg->hwnd, 0));
          return 1;
      }

  } else

DefHook:
     return (int)DefHookProc(nCode, wParam, (DWORD)lpMsg, &lpfpNextHook);

  return 0;
}

#ifdef DEBUG

void far cdecl DebugF(LPSTR sz, ...)
{
    char szfoo[400];

    wvsprintf(szfoo,sz,(LPSTR)(&sz+1));
    OutputDebugString(szfoo);
}

// c compiler sets this symbol to the address after the last ds variable,
// that is, the limit of the stack
// assumes less than 32k stack

extern WORD end;
extern WORD PASCAL pStackTop;

void far pascal StackCheck(void)
{
    int diff;

    _asm {
	;; lea	ax, end
	mov	ax, pStackTop
	sub	ax, sp
	mov	diff, ax
	}

    if (diff >= 0)
      {
	OutputDebugString("WINFILE FATAL ERROR ** STACK OVERFLOW **\r\n");
	_asm { int 3 };
	FatalExit(0x0CAC);
	PostQuitMessage(0);
      }
    else if (diff > -1024) 
      {
      	wsprintf(szMessage, "WARNING: low stack %x\r\n", -diff);
	OutputDebugString(szMessage);
      }
}

#endif

/*============================================================================
;
; EnablePropertiesMenu
;
; The following function checks to see if we can enable the Properties...
; item in the File menu.  The Properties... menu should be disabled if:
;
; 1) The root directory is selected in the current tree window.
; 2) ONLY the .. directory is selected in the current directory window.
; 3) Nothing is selected in the window having the focus.
;
; Parameters:
;
; hwndActive    - Currently active window, contains a listbox in LASTFOCUS
;
; Return Value: This function returns TRUE if the Properties... menu item
;               should be enabled.
;
============================================================================*/

BOOL NEAR PASCAL EnablePropertiesMenu (HWND hwndActive)

{
  DWORD dwTemp;     /* Long pointer to DTA item */
  HANDLE hMem;      /* Handle to list box DTA data */
  WORD wHighlight;  /* Number of highlighted entries in listbox */
  LPDTASTUFF lpDTA; /* Pointer to listbox DTA data */
  BOOL bRet;        /* Return value */
  HWND hwndLB;
  HWND hwndDir;
  HWND hwndTree;
  HWND hwndParent;

  bRet = FALSE;

  if (hwndActive == hwndSearch)
      hwndLB = GetWindowWord(hwndActive, GWW_LASTFOCUSSEARCH);
  else
      hwndLB = GetWindowWord(hwndActive, GWW_LASTFOCUS);

  if (!hwndLB) 
      return (FALSE);

  wHighlight = (WORD) SendMessage (hwndLB,LB_GETSELCOUNT,0,0L);

  /* This is OK since the search window can never contain the root
   */
  if (hwndActive == hwndSearch)
      return (wHighlight >= 1);

  hwndTree = HasTreeWindow(hwndActive);
  hwndDir = HasDirWindow(hwndActive);
  hwndParent = GetParent(hwndLB);

  if (hwndParent == hwndDir)
    {
      /* Lock down DTA data */
      if (!(hMem = GetWindowWord (hwndParent,GWW_HDTA)))
	  return (FALSE);

      if (!(lpDTA = (LPDTASTUFF) GlobalLock (hMem)))
	  return (FALSE);

      if (wHighlight <= 0)
	  goto ReturnFalse;

      if (wHighlight > 1)
	  goto ReturnTrue;

      /* If exactly one element is highlighted, make sure it is not .. */

      if (!(BOOL) SendMessage (hwndLB,LB_GETSEL,0,0L)) 
	  goto ReturnTrue;

      /* Get the DTA index. */

      SendMessage (hwndLB,LB_GETTEXT,0,(LONG)(LPSTR) &dwTemp);
      if ((GETDTAPTR (lpDTA,dwTemp)->Attrib & ATTR_DIR) &&
	    (GETDTAPTR (lpDTA,dwTemp)->Attrib & ATTR_PARENT))
	  goto ReturnFalse;

ReturnTrue:

      bRet = TRUE;

ReturnFalse:

      GlobalUnlock (hMem);
      return (bRet);
    }

  /* If this is the tree window and we are not in the middle of ReadDirLevel
   * and it is not the root, then it is OK to change properties
   */
  if (hwndParent == hwndTree)
    {
      if (SendMessage(hwndLB, LB_GETCURSEL, 0, 0L)>0 &&
	    !GetWindowWord(hwndTree, GWW_READLEVEL))
	  return(TRUE);
    }

  return(FALSE);
}

LONG FAR PASCAL lmul(WORD w1, WORD w2)
{
	return (LONG)w1 * (LONG)w2;
}

#ifdef JAPAN
#undef LoadString
int FAR PASCAL LoadString(HANDLE, WORD, LPSTR, int);
/*
   pre-process for LoadString functions. Detect message
   overflow and report to user
*/
int FAR PASCAL _LoadString(hInst, wID, lpStr, iMax)
HANDLE hInst;
WORD wID;
LPSTR lpStr;
int iMax;
{
    int i;
    char szBuf[80];
    LPSTR lpsz;
    HANDLE hM;

    i = LoadString(hInst, wID, lpStr, iMax);
    if (i < (iMax-1))
	return i;	// loaded succesfully.

    // try load again with more big room
    if ((hM = GlobalAlloc(GMEM_MOVEABLE,iMax+1)) == NULL)
	return i;
    lpsz = GlobalLock(hM);
    if (LoadString(hInst, wID, lpsz, iMax+1) != i) {
	// make sure DBCS character is not separeted
	lpsz = lpStr;
	while(*lpsz) {
	    if (IsDBCSLeadByte(*lpsz) && lpsz[1] == '\0') {
		*lpsz = '\0';
		break;
	    }
	    lpsz = AnsiNext(lpsz);
	}
	wsprintf(szBuf,"Possible message overflow. ID=%d Str='%10.10s'",
	    wID, (LPSTR)lpStr);
	MessageBox(NULL,szBuf,"LoadString",MB_OK|MB_SYSTEMMODAL);
    }
    GlobalUnlock(hM);
    GlobalFree(hM);
    return i;
}
#endif
