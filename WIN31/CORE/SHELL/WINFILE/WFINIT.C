/****************************************************************************/
/*									    */
/*  WFINIT.C -								    */
/*									    */
/*	Windows File System Initialization Routines			    */
/*									    */
/****************************************************************************/

#include "winfile.h"
#include "lfn.h"
#include <winnet.h>
#include <shellapi.h>

#ifdef DBCS_IME
#include <winnls.h>
#endif

void (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL);
char szPenReg[] = "RegisterPenApp";
char szHelv[] = "MS Sans Serif";	// default font, status line font face name
HBITMAP hbmSave;


int	NEAR PASCAL GetDriveOffset(register WORD wDrive);
DWORD   NEAR PASCAL RGBToBGR(DWORD rgb);
void    NEAR PASCAL BoilThatDustSpec(register char *pStart, BOOL bLoadIt);
void    NEAR PASCAL DoRunEquals(PINT pnCmdShow);
void    NEAR PASCAL GetSavedWindow(PSTR szBuf, PSAVE_WINDOW pwin);
void    NEAR PASCAL GetSettings(void);
void    NEAR PASCAL InitMenus(void);



int FAR PASCAL GetHeightFromPointsString(PSTR szPoints)
{
	HDC hdc;
	int height;

	hdc = GetDC(NULL);
	height = MulDiv(-atoi(szPoints), GetDeviceCaps(hdc, LOGPIXELSY), 72);
	ReleaseDC(NULL, hdc);

	return height;
}

void NEAR PASCAL BiasMenu(HMENU hMenu, int Bias)
{
	int pos, id, count;
	HMENU hSubMenu;
	char szMenuString[80];

	count = GetMenuItemCount(hMenu);

	if (count < 0)
		return;

	for (pos = 0; pos < count; pos++) {

		id = GetMenuItemID(hMenu, pos);

		if (id < 0) {
			// must be a popup, recurse and update all ID's here
			if (hSubMenu = GetSubMenu(hMenu, pos))
				BiasMenu(hSubMenu, Bias);
		} else if (id) {
			// replace the item that was there with a new
			// one with the id adjusted

			GetMenuString(hMenu, pos, szMenuString, sizeof(szMenuString), MF_BYPOSITION);
			DeleteMenu(hMenu, pos, MF_BYPOSITION);
			InsertMenu(hMenu, pos, MF_BYPOSITION | MF_STRING, id + Bias, szMenuString);
		}
	}
}


void FAR PASCAL InitExtensions()
{
	char szBuf[300];
	char szPath[MAXPATHLEN];
	PSTR p;
	HANDLE hMod;
	FM_EXT_PROC fp;
	HMENU hMenu;
	int iMax;
	HMENU hMenuFrame;

	hMenuFrame = GetMenu(hwndFrame);

        iMax = HIWORD(SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L));

	GetPrivateProfileString(szAddons, NULL, szNULL, szBuf, sizeof(szBuf), szTheINIFile);

	for (p = szBuf; *p && iNumExtensions < MAX_EXTENSIONS; p += lstrlen(p) + 1) {

		GetPrivateProfileString(szAddons, p, szNULL, szPath, sizeof(szPath), szTheINIFile);

		hMod = LoadLibrary(szPath);

		if (hMod >= 32) {
			fp = (FM_EXT_PROC)GetProcAddress(hMod, "FMExtensionProc");

			if (fp) {
				WORD bias;
				FMS_LOAD ls;

				bias = (IDM_EXTENSIONS + iNumExtensions + 1)*100;
				ls.wMenuDelta = bias;
				if ((*fp)(hwndFrame, FMEVENT_LOAD, (LONG)(LPFMS_LOAD)&ls)) {

					if (ls.dwSize != sizeof(FMS_LOAD) || !ls.hMenu)
						goto LoadFail;

					hMenu = ls.hMenu;

					extensions[iNumExtensions].ExtProc = fp;
					extensions[iNumExtensions].Delta = bias;
					extensions[iNumExtensions].hModule = hMod;
					extensions[iNumExtensions].hMenu = hMenu;

					BiasMenu(hMenu, bias);
					
					InsertMenu(hMenuFrame, 
						IDM_EXTENSIONS + iNumExtensions + iMax, 
						MF_BYPOSITION | MF_POPUP, 
						hMenu, ls.szMenuName);

					iNumExtensions++;
				} else {
				        goto LoadFail;
				}
			} else {
LoadFail:
				FreeLibrary(hMod);
			}
		}
	}
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetSettings() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL GetSettings()
{
  char szTemp[128];
  int size;
  int weight;

  /* Get the flags out of the INI file. */
  bMinOnRun	  = GetPrivateProfileInt(szSettings, szMinOnRun,      bMinOnRun,      szTheINIFile);
  wTextAttribs	  = GetPrivateProfileInt(szSettings, szLowerCase,     wTextAttribs,   szTheINIFile);
  bStatusBar	  = GetPrivateProfileInt(szSettings, szStatusBar,     bStatusBar,     szTheINIFile);
  bConfirmDelete  = GetPrivateProfileInt(szSettings, szConfirmDelete, bConfirmDelete, szTheINIFile);
  bConfirmSubDel  = GetPrivateProfileInt(szSettings, szConfirmSubDel, bConfirmSubDel, szTheINIFile);
  bConfirmReplace = GetPrivateProfileInt(szSettings, szConfirmReplace,bConfirmReplace,szTheINIFile);
  bConfirmMouse   = GetPrivateProfileInt(szSettings, szConfirmMouse,  bConfirmMouse,  szTheINIFile);
  bConfirmFormat  = GetPrivateProfileInt(szSettings, szConfirmFormat, bConfirmFormat, szTheINIFile);
  bSaveSettings   = GetPrivateProfileInt(szSettings, szSaveSettings,  bSaveSettings, szTheINIFile);

  weight = wTextAttribs & TA_BOLD ? 700 : 400;
  wTextAttribs &= ~TA_BOLD;
  weight	  = GetPrivateProfileInt(szSettings, szFaceWeight,    weight,         szTheINIFile);
  // test font for now

  GetPrivateProfileString(szSettings, szSize, "8", szTemp, sizeof(szTemp), szTheINIFile);
  size = GetHeightFromPointsString(szTemp);

  GetPrivateProfileString(szSettings, szFace, szHelv, szTemp, sizeof(szTemp), szTheINIFile);

  hFont = CreateFont(size, 0, 0, 0, weight, 
	(BYTE)(wTextAttribs & TA_ITALIC), 0, 0, 
  	ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
	DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, szTemp);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  GetInternational() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL GetInternational()

{
  GetProfileString(szInternational, "sShortDate", szShortDate, szShortDate, 11);
  AnsiUpper(szShortDate);
  GetProfileString(szInternational, "sTime", szTime, szTime, 2);
  GetProfileString(szInternational, "s1159", sz1159, sz1159, 9);
  GetProfileString(szInternational, "s2359", sz2359, sz2359, 9);
  GetProfileString(szInternational, "sThousand", szComma, szComma, sizeof(szComma));
  iTime   = GetProfileInt(szInternational, "iTime", iTime);
  iTLZero = GetProfileInt(szInternational, "iTLZero", iTLZero);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  BuildDocumentString() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Create a string which contains all of the extensions the user wants us to
 * display with document icons.  This consists of any associated extensions
 * as well as any extensions listed in the "Documents=" WIN.INI line.
 */

void FAR PASCAL BuildDocumentString()

{
  register PSTR     p;
  register int      len;
  int		    lenDocs;
  char		    szT[10];
  int		    i;
  HKEY hk;

  len = 32;

  /* Get all of the "Documents=" stuff. */
  szDocuments = (PSTR)LocalAlloc(LPTR, len);
  if (!szDocuments)
      return;

  while ((lenDocs = GetProfileString(szWindows, "Documents", szNULL, szDocuments, len-1)) == len-1)
    {
      len += 32;
      szDocuments = (PSTR)LocalReAlloc((HANDLE)szDocuments, len, LMEM_MOVEABLE);
      if (!szDocuments)
	  return;
    }

  lstrcat(szDocuments, szBlank);
  lenDocs++;
  p = (PSTR)(szDocuments + lenDocs);

  /* Read all of the [Extensions] keywords into 'szDocuments'. */
  while (GetProfileString(szExtensions, NULL, szNULL, p, len-lenDocs) > len-lenDocs-3)
    {
      len += 32;
      szDocuments = (PSTR)LocalReAlloc((HANDLE)szDocuments, len, LMEM_MOVEABLE);
      if (!szDocuments)
	  return;
      p = (PSTR)(szDocuments + lenDocs);
    }

  /* Step through each of the keywords in 'szDocuments' changing NULLS into
   * spaces until a double-NULL is found.
   */
  p = szDocuments;
  while (*p)
    {
      /* Find the next NULL. */
      while (*p)
	  p++;

      /* Change it into a space. */
      *p = ' ';
      p++;
    }

  
  if (RegOpenKey(HKEY_CLASSES_ROOT,szNULL,&hk) == ERROR_SUCCESS)
    {
      /* now enumerate the classes in the registration database and get all
       * those that are of the form *.ext
       */
      for (i = 0; RegEnumKey(hk,(DWORD)i,szT,sizeof(szT))
	    == ERROR_SUCCESS; i++)
	{
	  if (szT[0] != '.' ||
	     (szT[1] && szT[2] && szT[3] && szT[4]))
	    {
	      /* either the class does not start with . or it has a greater
	       * than 3 byte extension... skip it.
	       */
	      continue;
	    }

	  if (FindExtensionInList(szT+2,szDocuments))
	    {
	      // don't add it if it's already there!
	      continue;
	    }

	  len += 4;
	  szDocuments = (PSTR)LocalReAlloc((HANDLE)szDocuments, len,
		LMEM_MOVEABLE);
	  if (!szDocuments)
	      break;
	  lstrcat(szDocuments, szT+1);
	  lstrcat(szDocuments, szBlank);
	}

      RegCloseKey(hk);
    }

}




int NEAR PASCAL GetDriveOffset(register WORD wDrive)
{
  if (IsCDRomDrive(wDrive))
      return dxDriveBitmap * 0;

  switch (IsNetDrive(wDrive)) {
  case 1:
      return dxDriveBitmap * 4;
  case 2:
      return dxDriveBitmap * 5;
  }

  if (IsRemovableDrive(wDrive))
      return dxDriveBitmap * 1;

  if (IsRamDrive(wDrive))
      return dxDriveBitmap * 3;

  return dxDriveBitmap * 2;
}


void FAR PASCAL InitDriveBitmaps()
{
	int nDrive;

	// and now add all new ones
	for (nDrive=0; nDrive < cDrives; nDrive++) {
		// refresh/init this here as well
		rgiDrivesOffset[nDrive] = GetDriveOffset(rgiDrive[nDrive]);
	}
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  InitMenus() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL InitMenus()
{
  WORD i;
  HMENU hMenu;
  int iMax;
  char szValue[MAXPATHLEN];

  iMax = HIWORD(SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L));

  GetPrivateProfileString(szSettings, szUndelete, szNULL, szValue, sizeof(szValue), szTheINIFile);

  if (szValue[0]) {

      hModUndelete = LoadLibrary(szValue);

      if (hModUndelete >= 32) {
  	  lpfpUndelete = (FM_UNDELETE_PROC)GetProcAddress(hModUndelete, "UndeleteFile");

	  if (lpfpUndelete) {
	      hMenu = GetSubMenu(GetMenu(hwndFrame), IDM_FILE + iMax);
	      LoadString(hAppInstance, IDS_UNDELETE, szValue, sizeof(szValue));
	      InsertMenu(hMenu, 4, MF_BYPOSITION | MF_STRING, IDM_UNDELETE, szValue);
	  } else {
	      FreeLibrary(hModUndelete);
	      hModUndelete = 0;
	  }
      }
  }

  /* Init the Disk menu. */
  hMenu = GetMenu(hwndFrame);

  if (nFloppies == 0)
    {
      EnableMenuItem(hMenu, IDM_DISKCOPY, MF_BYCOMMAND | MF_GRAYED);
      EnableMenuItem(hMenu, IDM_FORMAT,   MF_BYCOMMAND | MF_GRAYED);
      EnableMenuItem(hMenu, IDM_SYSDISK,  MF_BYCOMMAND | MF_GRAYED);
    }

  bNetAdmin = WNetGetCaps(WNNC_ADMIN) & WNNC_ADM_GetDirectoryType;

  /* Should we enable the network items? */
  i = WNetGetCaps(WNNC_DIALOG);
  bConnect    = (i & WNNC_DLG_ConnectDialog);	// note, these should both
  bDisconnect = (i & WNNC_DLG_DisconnectDialog);	// be true or both false

  // use submenu because we are doing this by position

  hMenu = GetSubMenu(GetMenu(hwndFrame), IDM_DISK + iMax);

  if (i)
	InsertMenu(hMenu, 5, MF_BYPOSITION | MF_SEPARATOR, 0, NULL);

  if (bConnect && bDisconnect) {

  	// lanman style double connect/disconnect

	LoadString(hAppInstance, IDS_CONNECT, szValue, sizeof(szValue));
	InsertMenu(hMenu, 6, MF_BYPOSITION | MF_STRING, IDM_CONNECT, szValue);
	LoadString(hAppInstance, IDS_DISCONNECT, szValue, sizeof(szValue));
	InsertMenu(hMenu, 7, MF_BYPOSITION | MF_STRING, IDM_DISCONNECT, szValue);
  } else if (WNetGetCaps(WNNC_CONNECTION)) {

  	// our style

	LoadString(hAppInstance, IDS_CONNECTIONS, szValue, sizeof(szValue));
	InsertMenu(hMenu, 6, MF_BYPOSITION | MF_STRING, IDM_CONNECTIONS, szValue);
  }

  hMenu = GetMenu(hwndFrame);

  if (bStatusBar)
      CheckMenuItem(hMenu, IDM_STATUSBAR, MF_BYCOMMAND | MF_CHECKED);
  if (bMinOnRun)
      CheckMenuItem(hMenu, IDM_MINONRUN,  MF_BYCOMMAND | MF_CHECKED);
  if (bSaveSettings)
      CheckMenuItem(hMenu, IDM_SAVESETTINGS,  MF_BYCOMMAND | MF_CHECKED);

  InitDriveBitmaps();

  InitExtensions();

}


/*--------------------------------------------------------------------------*/
/*									    */
/*  BoilThatDustSpec() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Parses the command line (if any) passed into WINFILE and exec's any tokens
 * it may contain.
 */

void NEAR PASCAL BoilThatDustSpec(register char	*pStart, BOOL bLoadIt)
{
  register char *pEnd;
  WORD		ret;
  BOOL		bFinished;

  if (*pStart == NULL)
      return;

  bFinished = FALSE;
  while (!bFinished)
    {
      pEnd = pStart;
      while ((*pEnd) && (*pEnd != ' ') && (*pEnd != ','))
#ifdef DBCS
	  pEnd = AnsiNext(pEnd);
#else
	  ++pEnd;
#endif

      if (*pEnd == NULL)
	  bFinished = TRUE;
      else
	  *pEnd = NULL;

      ret = ExecProgram(pStart, szNULL, NULL, bLoadIt);
      if (ret)
	  MyMessageBox(NULL, IDS_EXECERRTITLE, ret, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);

      pStart = pEnd+1;
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DoRunEquals() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Handle the "Run=" and "Load=" lines in WIN.INI. */

void NEAR PASCAL DoRunEquals(PINT pnCmdShow)
{
  char	    szBuffer[128];

  /* "Load" apps before "Run"ning any. */
  GetProfileString(szWindows, "Load", szNULL, szBuffer, 128);
  if (*szBuffer)
      BoilThatDustSpec(szBuffer, TRUE);

  GetProfileString(szWindows, "Run", szNULL, szBuffer, 128);
  if (*szBuffer)
    {
      BoilThatDustSpec(szBuffer, FALSE);
      *pnCmdShow = SW_SHOWMINNOACTIVE;
    }
}


//
// BOOL FAR PASCAL LoadBitmaps()
//
// this routine loads DIB bitmaps, and "fixes up" their color tables
// so that we get the desired result for the device we are on.
//
// this routine requires:
//	the DIB is a 16 color DIB authored with the standard windows colors
//	bright blue (00 00 FF) is converted to the background color!
//	light grey  (C0 C0 C0) is replaced with the button face color
//	dark grey   (80 80 80) is replaced with the button shadow color
//	
// this means you can't have any of these colors in your bitmap
//	

#define BACKGROUND	0x000000FF	// bright blue
#define BACKGROUNDSEL	0x00FF00FF	// bright blue
#define BUTTONFACE	0x00C0C0C0	// bright grey
#define BUTTONSHADOW	0x00808080	// dark grey

DWORD NEAR PASCAL FlipColor(DWORD rgb)
{
	return RGB(GetBValue(rgb), GetGValue(rgb), GetRValue(rgb));
}


BOOL FAR PASCAL LoadBitmaps()
{
  HDC			hdc;
  HANDLE		h;
  DWORD FAR		*p;
  LPSTR 		lpBits;
  HANDLE		hRes;
  LPBITMAPINFOHEADER	lpBitmapInfo;
  int numcolors;
  DWORD rgbSelected;
  DWORD rgbUnselected;

  rgbSelected = FlipColor(GetSysColor(COLOR_HIGHLIGHT));
  rgbUnselected = FlipColor(GetSysColor(COLOR_WINDOW));

  h = FindResource(hAppInstance, MAKEINTRESOURCE(BITMAPS), RT_BITMAP);
  hRes = LoadResource(hAppInstance, h);

  /* Lock the bitmap and get a pointer to the color table. */
  lpBitmapInfo = (LPBITMAPINFOHEADER)LockResource(hRes);

  if (!lpBitmapInfo)
  	return FALSE;

  p = (DWORD FAR *)((LPSTR)(lpBitmapInfo) + lpBitmapInfo->biSize);

  /* Search for the Solid Blue entry and replace it with the current
   * background RGB.
   */
  numcolors = 16;

  while (numcolors-- > 0) {
      if (*p == BACKGROUND)
	  *p = rgbUnselected;
      else if (*p == BACKGROUNDSEL)
	  *p = rgbSelected;
      else if (*p == BUTTONFACE)
          *p = FlipColor(GetSysColor(COLOR_BTNFACE));
      else if (*p == BUTTONSHADOW)
          *p = FlipColor(GetSysColor(COLOR_BTNSHADOW));
      
      p++;
  }
  UnlockResource(hRes);

  /* Now create the DIB. */
  lpBitmapInfo = (LPBITMAPINFOHEADER)LockResource(hRes);

  /* First skip over the header structure */
  lpBits = (LPSTR)(lpBitmapInfo + 1);

  /* Skip the color table entries, if any */
  lpBits += (1 << (lpBitmapInfo->biBitCount)) * sizeof(RGBQUAD);

  /* Create a color bitmap compatible with the display device */
  hdc = GetDC(NULL);
  if (hdcMem = CreateCompatibleDC(hdc)) {

  	if (hbmBitmaps = CreateDIBitmap(hdc, lpBitmapInfo, (DWORD)CBM_INIT, lpBits, (LPBITMAPINFO)lpBitmapInfo, DIB_RGB_COLORS))
		hbmSave = SelectObject(hdcMem, hbmBitmaps);

  }
  ReleaseDC(NULL, hdc);

  GlobalUnlock(hRes);
  FreeResource(hRes);

  return TRUE;
}

//
// void NEAR PASCAL GetSavedWindow(PSTR szBuf, PSAVE_WINDOW pwin)
//
// in:
//	szBuf	buffer to parse out all the saved window stuff
//		if NULL pwin is filled with all defaults
// out:
//	pwin	this structure is filled with all fields from
//		szBuf.  if any fields do not exist this is
//		initialized with the standard defaults
//

void NEAR PASCAL GetSavedWindow(PSTR szBuf, PSAVE_WINDOW pwin)
{
	PINT pint;
	int count;

	// defaults

	pwin->rc.right = pwin->rc.left = CW_USEDEFAULT;
	pwin->pt.x = pwin->pt.y = pwin->rc.top = pwin->rc.bottom = 0;
	pwin->sw = SW_SHOWNORMAL;
	pwin->sort = IDD_NAME;
	pwin->view = VIEW_NAMEONLY;
	pwin->attribs = ATTR_DEFAULT;
	pwin->split = 0;

	pwin->szDir[0] = 0;

	if (!szBuf)
		return;

	count = 0;
	pint = (PINT)&pwin->rc;		// start by filling the rect

	while (*szBuf && count < 11) {

#if 0
		case (count)

		case 4:
			pint = (PINT)&pwin->pt;	// now fill the point
			break;
		case 6:
			pint = &pwin->sw;		// and the show window
			break;
		case 7:
			pint = &pwin->view;
			break;
		case 8:
			pint = &pwin->sort;
			break;
		case 9:
			pint = &pwin->attribs;
			break;
		}
#endif


		*pint++ = atoi(szBuf);	// advance to next field

		while (*szBuf && *szBuf != ',')
			szBuf++;

		while (*szBuf && *szBuf == ',')
			szBuf++;

		count++;
	}

	lstrcpy(pwin->szDir, szBuf);	// this is the directory
}


// szDir (OEM) path to check for existance

BOOL NEAR PASCAL CheckDirExists(PSTR szDir)
{
	BOOL bRet = FALSE;

	if (IsNetDrive(DRIVEID(szDir)) == 2)
		return FALSE;

	if (IsValidDisk(DRIVEID(szDir)))
		bRet = !SetCurrentDirectory(szDir);

	return bRet;
}



// return the tree directory in szTreeDir

BOOL FAR PASCAL CreateSavedWindows()
{
	char buf[MAXPATHLEN+7*7], key[10];
	int dir_num;
	HWND hwnd;
	SAVE_WINDOW win;
	int iNumTrees;
	WINDOWPLACEMENT wp;

	// make sure this thing exists so we don't hit drives that don't
	// exist any more

	dir_num = 1;
	iNumTrees = 0;

	do {
		wsprintf(key, szDirKeyFormat, dir_num++);

		GetPrivateProfileString(szSettings, key, szNULL, buf, sizeof(buf), szTheINIFile);

		if (*buf) {
			char szDir[MAXPATHLEN];

			GetSavedWindow(buf, &win);
			AnsiUpperBuff(win.szDir, 1);

			// clean off some junk so we
			// can do this test

			lstrcpy(szDir, win.szDir);
			StripFilespec(szDir);
			StripBackslash(szDir);
			FixAnsiPathForDos(szDir);

			wNewView = win.view;
			wNewSort = win.sort;
			wNewAttribs = win.attribs;

			if (!CheckDirExists(szDir))
				continue;

			hwnd = CreateTreeWindow(win.szDir, win.rc.left, win.rc.top, 
				win.rc.right - win.rc.left,
				win.rc.bottom - win.rc.top,
				win.split);

			if (!hwnd)
				continue;

			iNumTrees++;

			// keep track of this for now...
			// SetInternalWindowPos(hwnd, win.sw, &win.rc, &win.pt);

			wp.length = sizeof(wp);
			switch (win.sw)
			  {
			    case SW_MINIMIZE:
			    case SW_RESTORE:
			    case SW_SHOW:
			    case SW_SHOWMAXIMIZED:
			    case SW_SHOWMINIMIZED:
			    case SW_SHOWMINNOACTIVE:
			    case SW_SHOWNA:
			    case SW_SHOWNOACTIVATE:
			    case SW_SHOWNORMAL:
			      /* These should be valid values */
			      wp.showCmd = win.sw;
			      wp.rcNormalPosition = win.rc;
			      wp.ptMinPosition = win.pt;
			      break;

			    default:
			      /* Use some default values if sw is bad */
			      wp.showCmd = SW_SHOWNORMAL;
			      wp.rcNormalPosition.left =
				    wp.rcNormalPosition.top =
				    wp.ptMinPosition.x =
				    wp.ptMinPosition.y = 0;
			      wp.rcNormalPosition.right =
				    wp.rcNormalPosition.bottom = 300;
			      break;
			  }

			wp.ptMaxPosition.x = wp.ptMaxPosition.y = 0;
			SetWindowPlacement(hwnd, &wp);
		}

	} while (*buf);

	// if nothing was saved create a tree for the current drive

	if (!iNumTrees) {

		lstrcpy(buf, szOriginalDirPath);
		AddBackslash(buf);
		lstrcat(buf, szStarDotStar);

		hwnd = CreateTreeWindow(buf, CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, -1);// default to split window
		if (!hwnd)	
			return FALSE;

		// ShowWindow(hwnd, SW_MAXIMIZE);

		iNumTrees++;
	}

	return TRUE;
}


// void FAR PASCAL GetTextStuff(HDC hdc)
//
// this computues all the globals that are dependant on the
// currently selected font
//
// in:
//	hdc	DC with font selected into it
//

void FAR PASCAL GetTextStuff(HDC hdc)
{
  DWORD dwText;

  dwText = GetTextExtent(hdc, "M", 1);
  dyText = HIWORD(dwText);
  dxText = LOWORD(dwText);
  dxEllipses = LOWORD(GetTextExtent(hdc, szEllipses, 3));

  // these are all dependant on the text metrics

  dxDrive = dxDriveBitmap + dxText + (4*dyBorderx2);
  dyDrive = max(dyDriveBitmap + (4*dyBorderx2), dyText);

  // dxFileName = dxFolder + (12*dxText);
  dyFileName = max(dyText, dyFolder);	//  + dyBorder;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InitFileManager() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL InitFileManager(HANDLE hInstance, HANDLE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
  int  		i;
  WORD		ret;
  int		nHardDisk;
  HDC		hdcScreen;
  char		szBuffer[128];
  HCURSOR	hcurArrow;
  FARPROC	lpfnKCFS;
  WNDCLASS	wndClass;
  SAVE_WINDOW   win;
  HWND		hwnd;
  HANDLE hOld;
  LPSTR 	lpT;
  TEXTMETRIC	tm;
  RECT		rcT, rcS;
  char szTemp[80];

  // ProfStart();

  hAppInstance = hInstance;	// Preserve this instance's module handle

  /* Set the Global DTA Address. This must be done before ExecProgram. */
  DosGetDTAAddress();

#if 0
  // close up all file handles, we don't need them.
  for (i = 0; i < 5; i++)
      _lclose(i);
#endif

  // increase the # of file handles we can open.  leave 10 as a fudge
  // factor since someone seems be be opening files on our PSP.

  nCopyMaxQueue = SetHandleCount(30);

#ifdef DEBUG
  {
  char szMsg[80];
  wsprintf(szMsg, "SetHandleCount() -> %d\r\n", nCopyMaxQueue);
  OutputDebugString(szMsg);
  }
#endif
  nCopyMaxQueue = (nCopyMaxQueue - 10) / 2;

  if (*lpCmdLine)
      nCmdShow = SW_SHOWMINNOACTIVE;

  if (hPrevInstance) {

	// if we are already running bring up the other instance

	GetInstanceData(hPrevInstance, (NPSTR)&hwndFrame, sizeof(HWND));

	if (hwndFrame) {

	      hwnd = GetLastActivePopup(hwndFrame);

	      BringWindowToTop(hwndFrame);

	      if (IsIconic(hwndFrame))
        	  ShowWindow(hwndFrame, SW_RESTORE);
	      else
		  SetActiveWindow(hwnd);
	}
      return FALSE;
  }

  // turn off critical error bullshit
  SetErrorMode(SEM_NOOPENFILEERRORBOX | SEM_FAILCRITICALERRORS);

  if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS), szPenReg))
      (*lpfnRegisterPenApp)(1, TRUE);

  /* Remember the current directory. */
  GetCurrentDirectory(NULL, szOriginalDirPath);

  GetWindowsDirectory(szTheINIFile, sizeof(szTheINIFile));
  AddBackslash(szTheINIFile);
  lstrcat(szTheINIFile, szINIFile);

#ifdef DBCS_IME
  {
  //
  // In DBCs Windows, input method editors are loaded before the
  // first first Windows app is started.  And they should be
  // discounted in setting up the bExitWindows flag.
  //

  IMEPRO    IMEPro;
  WORD	    nTask;

  nTask = GetNumTasks();
  *IMEPro.szName = NULL;
  while( IMPQueryIME( &IMEPro ) )
      if( GetModuleHandle( IMEPro.szName ))
          nTask--;
  bExitWindows = ( nTask == 1 );
  }
#else
  bExitWindows = (GetNumTasks() == 1);
#endif

  if (!bExitWindows)
    {
      /* Check if we should be the shell by looking at system.ini shell= line 
       */
      char  replacechar;
      int   lenWinfile;
      LPSTR lpsz;
      char  szwinfile[]="WINFILE.EXE";


      GetPrivateProfileString("boot", "shell", "",
                              szBuffer, sizeof(szBuffer),
                              "system.ini");

      lenWinfile = lstrlen(szwinfile);
      lpsz = szBuffer;
      while (lstrlen(lpsz) >= lenWinfile)
        {
          replacechar = lpsz[lenWinfile];
          lpsz[lenWinfile] = 0;
          if (!lstrcmpi(lpsz, szwinfile))
            {
              bExitWindows = TRUE;
              break;
            }
          lpsz[lenWinfile] = replacechar;
          lpsz++;
        }
    }

  GetProfileString(szWindows, "Programs", szDefPrograms, szTemp, sizeof(szTemp));
  szPrograms = (PSTR)LocalAlloc(LPTR, lstrlen(szTemp));
  if (!szPrograms)
      szPrograms = szNULL;
  else
      lstrcpy(szPrograms, szTemp);

  BuildDocumentString();

  /* Deal with any RUN= or LOAD= lines in WIN.INI. */
  if (bExitWindows)
      DoRunEquals(&nCmdShow);

  if (*lpCmdLine) {
      // skip spaces
      while (*lpCmdLine == ' ')
	  lpCmdLine++;

#ifdef DBCS
      for (lpT = lpCmdLine; *lpT; lpT = AnsiNext(lpT)) {
#else
      for (lpT = lpCmdLine; *lpT; ++lpT) {
#endif
	  if (*lpT == ' ')
	      break;
      }
      if (*lpT == ' ')
	  *lpT++ = 0;

      ret = ExecProgram(lpCmdLine, lpT, NULL, FALSE);
      if (ret)
	  MyMessageBox(NULL, IDS_EXECERRTITLE, ret, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
      else
	  nCmdShow = SW_SHOWMINNOACTIVE;
  }

  /* Read WINFILE.INI and set the approriate variables. */
  GetSettings();

  /* Read the International constants out of WIN.INI. */
  GetInternational();

  dyBorder = GetSystemMetrics(SM_CYBORDER);
  dyBorderx2 = dyBorder * 2;
  dxFrame = GetSystemMetrics(SM_CXFRAME) - dyBorder;

  dxDriveBitmap = DRIVES_WIDTH;
  dyDriveBitmap = DRIVES_HEIGHT;
  dxFolder = FILES_WIDTH;
  dyFolder = FILES_HEIGHT;

  if (!LoadBitmaps())
  	return FALSE;

  hicoTree = LoadIcon(hAppInstance, MAKEINTRESOURCE(TREEICON));
  hicoTreeDir = LoadIcon(hAppInstance, MAKEINTRESOURCE(TREEDIRICON));
  hicoDir = LoadIcon(hAppInstance, MAKEINTRESOURCE(DIRICON));

  chFirstDrive = (char)((wTextAttribs & TA_LOWERCASE) ? 'a' : 'A');

  // now build the parameters based on the font we will be using

  hdcScreen = GetDC(NULL);

  hOld = SelectObject(hdcScreen, hFont);
  GetTextStuff(hdcScreen);
  if (hOld)
    SelectObject(hdcScreen, hOld);

  dxClickRect = max(GetSystemMetrics(SM_CXDOUBLECLK) / 2, 2 * dxText);
  dyClickRect = max(GetSystemMetrics(SM_CYDOUBLECLK) / 2, dyText);

  hFontStatus = CreateFont(GetHeightFromPointsString("10"), 0, 0, 0, 400, 0, 0, 0, 
  	ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
	DEFAULT_QUALITY, VARIABLE_PITCH | FF_SWISS, szHelv);

  if (hFontStatus)
      hOld = SelectObject(hdcScreen, hFontStatus);
  else
      hOld = NULL;

  GetTextMetrics(hdcScreen, &tm);

  if (hOld)
    SelectObject(hdcScreen, hOld);

  dyStatus = tm.tmHeight + tm.tmExternalLeading + 7 * dyBorder;
  dxStatusField = GetDeviceCaps(hdcScreen, LOGPIXELSX) * 3;

  ReleaseDC(NULL, hdcScreen);

  cDrives = UpdateDriveList();

  /* Create an array of INT 13h drive numbers (floppies only). */
  nFloppies = 0;
  nHardDisk = 0x80;
  for (i=0; i < cDrives; i++) {
      if (IsRemovableDrive(rgiDrive[i])) {
	  /* Avoid Phantom B: problems. */
	  if ((nFloppies == 1) && (i > 1))
	      nFloppies = 2;
	  rgiInt13Drive[rgiDrive[i]] = nFloppies;
	  nFloppies++;
      } else {
	  rgiInt13Drive[rgiDrive[i]] = nHardDisk;
	  nHardDisk++;
      }
  }

	/* Load the accelerator table. */
	hAccel = LoadAccelerators(hInstance, MAKEINTRESOURCE(WFACCELTABLE));

	LoadString(hInstance, IDS_DIRSREAD, szDirsRead, sizeof(szDirsRead));
	LoadString(hInstance, IDS_BYTES, szBytes, sizeof(szBytes));
	LoadString(hInstance, IDS_SBYTES, szSBytes, sizeof(szSBytes));

	/* Set the DOS version number */
	wDOSversion = GetDOSVersion();

	wHelpMessage = RegisterWindowMessage("ShellHelp");
	wBrowseMessage = RegisterWindowMessage("commdlg_help");

	lpfpNextHook = SetWindowsHook(WH_MSGFILTER, MakeProcInstance((FARPROC)MessageFilter, hInstance));

	hcurArrow = LoadCursor(NULL, IDC_ARROW);

	wndClass.lpszClassName	= szFrameClass;
	wndClass.style		= NULL;
	wndClass.lpfnWndProc	= FrameWndProc;
	wndClass.cbClsExtra	= 0;
	wndClass.cbWndExtra	= 0;
	wndClass.hInstance	= hInstance;
	wndClass.hIcon		= LoadIcon(hInstance, MAKEINTRESOURCE(APPICON));
	wndClass.hCursor	= hcurArrow;
	wndClass.hbrBackground	= COLOR_APPWORKSPACE + 1; // COLOR_WINDOW+1;
	wndClass.lpszMenuName	= MAKEINTRESOURCE(FRAMEMENU);

	if (!RegisterClass(&wndClass))
		return FALSE;

	wndClass.lpszClassName	= szTreeClass;
	wndClass.style		= 0;
	wndClass.lpfnWndProc	= TreeWndProc;
//	wndClass.cbClsExtra	= 0;
	wndClass.cbWndExtra	= sizeof(WORD) +// GWW_TYPE
  				sizeof(WORD) +	// wViewStyle GWW_VIEW
  				sizeof(WORD) +	// wSortStyle GWW_SORT
  				sizeof(WORD) + 	// wAttrStyle GWW_ATTRIBS
  				sizeof(WORD) + 	// FSC flag GWW_FSCFLAG
  				sizeof(WORD) +	// hwndLastFocus GWW_LASTFOCUS
  				sizeof(WORD);	// dxSplit GWW_SPLIT

//	wndClass.hInstance	= hInstance;
	wndClass.hIcon		= NULL;
	wndClass.hCursor	= LoadCursor(hInstance, MAKEINTRESOURCE(SPLITCURSOR));
	wndClass.hbrBackground	= COLOR_WINDOW+1;
	wndClass.lpszMenuName	= NULL;

	if (!RegisterClass(&wndClass))
		return FALSE;

	wndClass.lpszClassName	= szDrivesClass;
	wndClass.style		= CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	wndClass.lpfnWndProc	= DrivesWndProc;
//	wndClass.cbClsExtra	= 0;
	wndClass.cbWndExtra	= sizeof(WORD) +// GWW_CURDRIVEIND
  				sizeof(WORD) +	// GWW_CURDRIVEFOCUS
  				sizeof(PSTR);	// GWW_PSTRVOLUME

//	wndClass.hInstance	= hInstance;
//	wndClass.hIcon		= NULL;
	wndClass.hCursor	= hcurArrow;
	wndClass.hbrBackground	= COLOR_BTNFACE+1;
//	wndClass.lpszMenuName	= NULL;

	if (!RegisterClass(&wndClass))
		return FALSE;

	wndClass.lpszClassName	= szTreeControlClass;
	wndClass.style		= CS_DBLCLKS;
	wndClass.lpfnWndProc	= TreeControlWndProc;
//	wndClass.cbClsExtra	= 0;
	wndClass.cbWndExtra	= sizeof(WORD);		// GWW_READLEVEL
//	wndClass.hInstance	= hInstance;
//	wndClass.hIcon		= NULL;
	wndClass.hCursor	= hcurArrow;
	wndClass.hbrBackground	= NULL;
//	wndClass.lpszMenuName	= NULL;

	if (!RegisterClass(&wndClass))
		return FALSE;

	wndClass.lpszClassName	= szDirClass;
	wndClass.style		= 0;
	wndClass.lpfnWndProc	= DirWndProc;
//	wndClass.cbClsExtra	= 0;
	wndClass.cbWndExtra	= sizeof(HANDLE)+	// DTA data GWW_HDTA
  				sizeof(WORD);		// GWW_TABARRAY

//	wndClass.hInstance	= hInstance;
	wndClass.hIcon		= NULL;
//	wndClass.hCursor	= hcurArrow;
	wndClass.hbrBackground	= COLOR_WINDOW+1;
//	wndClass.lpszMenuName	= NULL;

	if (!RegisterClass(&wndClass))
		return FALSE;

	wndClass.lpszClassName	= szSearchClass;
	wndClass.style		= NULL;
	wndClass.lpfnWndProc	= SearchWndProc;
//	wndClass.cbClsExtra	= 0;
	wndClass.cbWndExtra	= sizeof(WORD) +	// GWW_TYPE
  				  sizeof(WORD) +	// wViewStyle GWW_VIEW
  				  sizeof(WORD) +	// wSortStyle GWW_SORT
  				  sizeof(WORD) + 	// wAttrStyle GWW_ATTRIBS
  				  sizeof(WORD) + 	// FSC flag GWW_FSCFLAG
	  			  sizeof(WORD) + 	// GWW_HDTASEARCH
	  			  sizeof(WORD) + 	// GWW_TABARRAYSEARCH
	  			  sizeof(WORD); 	// GWW_LASTFOCUSSEARCH

//	wndClass.hInstance	= hInstance;
	wndClass.hIcon		= LoadIcon(hInstance, MAKEINTRESOURCE(DIRICON));
//	wndClass.hCursor		= NULL;
	wndClass.hbrBackground	= NULL;
//	wndClass.lpszMenuName	= NULL;

  	if (!RegisterClass(&wndClass))
		return FALSE;


	if (!LoadString(hInstance, IDS_WINFILE, szTitle, 32))
		return FALSE;

	GetPrivateProfileString(szSettings, szWindow, szNULL, szBuffer, sizeof(szBuffer), szTheINIFile);
	GetSavedWindow(szBuffer, &win);

	/* Check that at least some portion of the window is visible;
	 * set to screen size if not
	 */
	rcT.left = rcT.top = 0;
	rcT.right = GetSystemMetrics(SM_CXSCREEN);
	rcT.bottom = GetSystemMetrics(SM_CYSCREEN);

	/* right and bottom are width and height, so convert to coordinates
	 */
	win.rc.right += win.rc.left;
	win.rc.bottom += win.rc.top;

	if (!IntersectRect(&rcS, &rcT, &win.rc))
	    win.rc = rcT;

	/* Now convert back again
	 */
	win.rc.right -= win.rc.left;
	win.rc.bottom -= win.rc.top;

	if (!CreateWindowEx(NULL, szFrameClass, szTitle,WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
	    	win.rc.left, win.rc.top, win.rc.right, win.rc.bottom,
		NULL, NULL, hInstance, NULL))

		return FALSE;

	InitMenus();		// after the window/menu has been created

	// support forced min or max

	if (nCmdShow == SW_SHOWNORMAL && win.sw == SW_SHOWMAXIMIZED)
		nCmdShow = SW_SHOWMAXIMIZED;

	ShowWindow(hwndFrame, nCmdShow);
	UpdateWindow(hwndFrame);

	LFNInit();

	if (!CreateSavedWindows())
	  	return FALSE;

	ShowWindow(hwndMDIClient, SW_NORMAL);

	lpfnKCFS = MakeProcInstance(KernelChangeFileSystem, hInstance);
	FileCDR(lpfnKCFS);

	// now refresh all tree windows (start background tree read)
	//
	// since the tree reads happen in the background the user can
	// change the Z order by activating windows once the read
	// starts.  to avoid missing a window we must restart the
	// search through the MDI child list, checking to see if the
	// tree has been read yet (if there are any items in the
	// list box).  if it has not been read yet we start the read

	hwnd = GetWindow(hwndMDIClient, GW_CHILD); 
	
	while (hwnd) {
	        HWND hwndTree;

		if ((hwndTree = HasTreeWindow(hwnd)) && 
		    (int)SendMessage(GetDlgItem(hwndTree, IDCW_TREELISTBOX), LB_GETCOUNT, 0, 0L) == 0) {
		    	SendMessage(hwndTree, TC_SETDRIVE, FALSE, 0L);
		    	hwnd = GetWindow(hwndMDIClient, GW_CHILD);
	     	} else {
			hwnd = GetWindow(hwnd, GW_HWNDNEXT);
		}
	}

	// ProfStop();

	return TRUE;
}


void FAR PASCAL DeleteBitmaps()
{
	if (hdcMem) {

		SelectObject(hdcMem, hbmSave);

  		if (hbmBitmaps)
			DeleteObject(hbmBitmaps);
	  	DeleteDC(hdcMem);
	}
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  FreeFileManager() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL FreeFileManager()
{

  if (lpfnRegisterPenApp)
      (*lpfnRegisterPenApp)(1, FALSE);

  DeleteBitmaps();

  if (hFont)
  	DeleteObject(hFont);

  if (hFontStatus)
  	DeleteObject(hFontStatus);

}
