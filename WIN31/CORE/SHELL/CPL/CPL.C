/*
**  CPL.C
**
**  MM Control Panel application.
**
**
**  Future changes:
**      - Change list orientation from column to row based.
**
**  History:
**
**  Wed Apr 18 1990 -by- MichaelE
**      Created.
**  Thu May 31 1990 -by- MichaelE
**      Added temporary ghost applet.
**  Fri Jul 13 1990 -by- ToddLa
**      Removed ghost applet, added a custom row-based list box control.
**  Tue Jan 15 1991 -by- MichaelE
**      Added selecting applets from keyboard on first letter basis.
**  Tue Apr 16 1991 -by- JohnYG
**      Removed first letter selecting and replaced with fixed accelerators
**      in the name string.
*/

#define WIN31

#include <windows.h>
#include <ctype.h>
#include "dosdir.h"
#include "shellapi.h"
#include "cpl.h"
#include "cpl_defs.h"
#include "..\control\cphelp.h"

#undef   TIME_IT        // determines if we should time the boot sequence
#define  CUSTOM_LB      // should we use our own listbox class

#define ItemHeight (iIconH + ifontH + (ifontH>>1))

char	aszControlIni[] = "control.ini";
char	aszControlIniPath[256];

char szMAINCPL[]   = "MAIN.CPL";
char szClass[]     = "CtlPanelClass";	// some apps depend on this!
char szMMCPL[]     = "MMCPL";
char szNULL[]      = "";
char szCPL[]       = "*.CPL";
char szDots[]      = "...";
char szCPlApplet[] = "CPlApplet";
char szHelpFile[]  = "control.hlp";
char szText[]      = "Text";
char cBackslash    = '\\';
#ifdef CUSTOM_LB
char        szlistbox[]   = "lb";
#else
char        szlistbox[]   = "listbox";
#endif


#define NUMCPLSTRINGS 4
PSTR pStrings[NUMCPLSTRINGS];
#define szAppName   (pStrings[0])
#define szLoading   (pStrings[1])
#define szErrMem    (pStrings[2])
#define szErrNoApps (pStrings[3])

HANDLE     hCPlInst;                // MMCPL instance handle
HWND       hCPlLB, hCPlTB;          // list box and text box handles
HFONT      hCPlFont;                // handle to MMCPl font for applet names
HBRUSH     hCPlBk;                  // handle to MMCPl background brush
PCPLMODULE CPlMods[CPL_MAXMODS];    // array of ptrs to CPLMODULE struct
HWND       hCPlWnd = 0;             // MMCPL main window handle
RECT       CPlRect;                 // last valid window x,y,w,h
int        numApps = 0;             // number of lData's in lCPlApps[]
int        ifontH;                  // height of font
int        iIconX;                  // X offset to draw icons
int        iIconY;                  // Y offset to draw icons
int        iIconW;                  // icon width in pixels
int        iIconH;                  // icon height " "
int        iWidth=1;                // width of the owner-draw columns
char       *szWndDim[4] = { "X", "Y", "W", "H" };
char       szNumApps[] = "NumApps";
WORD	wHelpMessage;		// stuff for help
WORD	wMenuID = 0;
DWORD	dwMenuBits = 0L;
FARPROC lpfpNextHook = NULL;
HWND hSetup = 0;		// means we are running under setup


int  NEAR PASCAL FindApplet(LPSTR szName);
void NEAR PASCAL SetAppItems     ( PCPLMODULE, PCPLINFO, PNEWCPLINFO, PCPLAPPLET, int );
BOOL NEAR PASCAL AskModule       ( PSTR, int );
BOOL NEAR PASCAL CreatChildWindows(void);
BOOL NEAR PASCAL LoadApplets(void);
BOOL NEAR PASCAL LoadAndSizeApplets(void);
BOOL NEAR PASCAL AlreadyLoaded   ( HANDLE, int );
void NEAR PASCAL AskApps         ( PCPLMODULE, int );
void NEAR PASCAL ErrMemDlg       ( HWND );
void NEAR PASCAL FreeApps        ( void );
PCPLAPPLET NEAR PASCAL SendAppMsg      ( int, int );
int  NEAR PASCAL GetNameExtent   ( HDC, PSTR );
void NEAR PASCAL ScanName        ( PSTR );
BOOL NEAR PASCAL NameCmp         ( LPSTR, LPSTR );
void CatPath         ( PSTR, PSTR, int );
void MakeSysPath     ( PSTR, PSTR );
void MakeWinPath     ( PSTR, PSTR );
void NEAR PASCAL CPHelp(HWND hwnd, PSTR pszHelpFile, DWORD dwContext);
HWND NEAR PASCAL GetRealParent(HWND hwnd);

LONG FAR  PASCAL CPlWndProc      ( HWND, unsigned, WORD, LONG );
LONG FAR  PASCAL fnText          ( HWND, unsigned, WORD, LONG );
int  FAR  PASCAL MessageFilter(int nCode, WORD wParam, LPMSG lpMsg);


// -added- 4/13/91 to strip the "&" because DrawText with CALCRECT 
// doesn't seem to work -jyg-

int NEAR PASCAL GetNameExtent(HDC hDC, PSTR szName)
{
    char szBuffer[128];
    PSTR pstr;
    
    pstr = szBuffer;

    do 
    {
        if (*szName == '&')
            szName++;
    }
    while (*pstr++ = *szName++);
                
    return (int)GetTextExtent(hDC, szBuffer, lstrlen(szBuffer));
}

#if 1

// -added- 4/16/91 If someone has an applet without an accelerator we
// add it to the first character -jyg-

void NEAR PASCAL ScanName(PSTR szName)
{
    char szBuffer[128];
    PSTR pstr1 = szName, pstr2 = szBuffer;
        
    while (*pstr1)
    {
        if (*pstr1 == '&')
        {
            if (*(pstr1+1) != '&')
                return;
            if (*(pstr1+1) == '&')
                pstr1++;
        }
        pstr1++;
    }

    // No ampersand! Tack one on the first char
    
#if defined(JAPAN) || defined(TAIWAN)
    if (!IsDBCSLeadByte(*szName)) {
        szBuffer[0] = '&';
        szBuffer[1] = '\0';
    }
#else
    szBuffer[0] = '&';
    szBuffer[1] = '\0';
#endif
    lstrcat(szBuffer,szName);
    lstrcpy(szName,szBuffer);
}
#endif
        
        
/* Init the icon handle, and ptrs to the strings.
*/
void NEAR PASCAL SetAppItems(PCPLMODULE pCPlMod, PCPLINFO pCPlInfo, PNEWCPLINFO pNewCPlInfo, PCPLAPPLET pCPlApp, int iIndex)
{
    HANDLE  hLib;
    HMENU   hMenu;
    HDC     hDC;
    HFONT   hFont;
    int     numChars;
    char    szBuffer[128];
    char    szTemp[10];

    hLib = pCPlMod->hLibrary;

    // now the help, info and icon stuff

    if (pNewCPlInfo) {
        pCPlApp->lData = pNewCPlInfo->lData;
        pCPlApp->dwContext = pNewCPlInfo->dwHelpContext;
	if (pNewCPlInfo->szHelpFile) {
	        pCPlApp->pszHelpFile = (PSTR)LocalAlloc(LMEM_FIXED, lstrlen(pNewCPlInfo->szHelpFile)+1);
		if (pCPlApp->pszHelpFile)
			lstrcpy(pCPlApp->pszHelpFile, pNewCPlInfo->szHelpFile);
	}
    	pCPlApp->hIcon = pNewCPlInfo->hIcon;
    	lstrcpy(szBuffer, pNewCPlInfo->szInfo);
	numChars = lstrlen(szBuffer);
    } else {
        pCPlApp->lData = pCPlInfo->lData;
        pCPlApp->dwContext = 0L;
        pCPlApp->pszHelpFile = NULL;

        /* get the text for the applet's description */
        pCPlApp->hIcon = LoadIcon(hLib, MAKEINTRESOURCE(pCPlInfo->idIcon));
        numChars = LoadString(hLib, pCPlInfo->idInfo, szBuffer, sizeof(szBuffer)-1);
    }

    if (pCPlApp->pszInfo = (PSTR)LocalAlloc(LMEM_FIXED, numChars+1))
        lstrcpy(pCPlApp->pszInfo, szBuffer);

    /* get the text for the applet's name */
    if (pNewCPlInfo) {
    	lstrcpy(szBuffer, pNewCPlInfo->szName);
	numChars = lstrlen(szBuffer);
    } else {
        numChars = LoadString(hLib, pCPlInfo->idName, szBuffer, sizeof(szBuffer)-5);
    }

    if (pCPlApp->pszName = (PSTR)LocalAlloc(LMEM_FIXED, numChars + 1)) {
	PSTR pIn, pOut;

	pIn = szBuffer;
	pOut = pCPlApp->pszName;
	do {
	    if (*pIn != '&')
		*pOut++ = *pIn;
	} while (*pIn++) ;

        // check to see if this is in the [don't load] section
	// after stipping & junk

        GetPrivateProfileString("don't load", pCPlApp->pszName, szNULL, szTemp, sizeof(szTemp), aszControlIniPath);
        if (szTemp[0])	// yep, don't put this in the list
            return;
    }


    if (!hCPlWnd)	// don't add the LB stuff if we aren't showing
    	return;		// the main window
    
    hDC = GetDC(NULL);
    hFont = SelectObject(hDC, hCPlFont);

    // longest name determines column width

    /* Get the name length without '&' and adjust the longest name 
       Also add & before the first char if there is none  -jyg- */
    
    if ( (pCPlApp->iNameW = GetNameExtent(hDC, szBuffer)) > iWidth)
        iWidth = pCPlApp->iNameW ;

    SelectObject(hDC, hFont);
    ReleaseDC(NULL, hDC);

    ScanName(szBuffer);	// adds '&'

    /* append a new menu item to the Settings pop-up menu */
    lstrcat( szBuffer, szDots );
    hMenu = GetMenu( hCPlWnd );
    hMenu = GetSubMenu( hMenu, 0 );
    InsertMenu( hMenu, numApps, 
                (!numApps || (numApps & 0x0F)) ?
                MF_STRING|MF_BYPOSITION : MF_STRING|MF_MENUBARBREAK|MF_BYPOSITION,
                numApps+MENU_SETTINGS, szBuffer );

    numApps++;
    SendMessage( hCPlLB, LB_ADDSTRING, 0, MAKELONG( pCPlMod, iIndex ) );
}


/* Send the inquire messages for each app and initialize necessary
   structs for them.
*/
void NEAR PASCAL AskApps(PCPLMODULE pCPlMod, int numApplets)
{
    CPLINFO CPlInfo;
    NEWCPLINFO NewCPlInfo;
    PCPLAPPLET pCPlApp;
    int i;

    for (i = 0, pCPlApp = pCPlMod->pCPlApps; i < numApplets; i++, pCPlApp++)
    {
    	// try the new method first

    	NewCPlInfo.dwSize = 0L;
    	NewCPlInfo.dwFlags = 0L;
        (*pCPlMod->lpfnCPlApplet)(hCPlWnd, CPL_NEWINQUIRE, (LONG)i, (LONG)(LPCPLINFO)&NewCPlInfo);

	if (NewCPlInfo.dwSize == sizeof(NEWCPLINFO)) {
            SetAppItems(pCPlMod, NULL, &NewCPlInfo, pCPlApp, i);
	} else {
	    // old method
	    (*pCPlMod->lpfnCPlApplet)(hCPlWnd, CPL_INQUIRE, (LONG)i, (LONG)(LPCPLINFO)&CPlInfo);
            SetAppItems(pCPlMod, &CPlInfo, NULL, pCPlApp, i);
	}
    }
}

/* Returns TRUE if lpszStr and lpszName match */

BOOL NEAR PASCAL NameCmp (LPSTR lpszStr, LPSTR lpszName)
{
    while (*lpszStr)
    {
        if (*lpszName == '&')
            lpszName++;

        // Brute force comparison.
        // Why doesn't (*lpszStr|0x20 != *lpszName|0x20) work?
            
        else if ((BYTE)(LONG)AnsiUpper((LPSTR)(LONG)*(lpszStr++)) != (BYTE)(LONG)AnsiUpper((LPSTR)(LONG)*(lpszName++)))
            return FALSE;
    }
    return !*lpszName;
}

int NEAR PASCAL FindApplet(LPSTR szName)
{
    PCPLMODULE  pCPlMod;
    PCPLAPPLET  pCPlApp;
    int         iApplet;
    int         i,n;
    LONG        lData;

    n = (int)SendMessage(hCPlLB, LB_GETCOUNT, 0, 0L);

    for (i=0; i<n; i++)
    {
        lData = SendMessage( hCPlLB, LB_GETITEMDATA, i, 0L );

        iApplet = (int)HIWORD( lData );
        pCPlMod = (PCPLMODULE)LOWORD( lData );
        pCPlApp = pCPlMod ? &pCPlMod->pCPlApps[iApplet] : NULL;

        if (pCPlApp && NameCmp(szName, pCPlApp->pszName))
            return i;
    }

    return(-1);
}


/* Return whether we already loaded this module.
*/
BOOL NEAR PASCAL AlreadyLoaded(HANDLE hLib, int numMods)
{
    int         i;

    for (i = numMods - 1; i >= 0; i--) {
        if (CPlMods[i]->hLibrary == hLib)
	    return TRUE;
    }
    return FALSE;
}


/* Pass initial messages to the indicated module, and fill in the 
   passed CPLMODULE structure.
*/
BOOL NEAR PASCAL AskModule(PSTR name, int numMods)
{
    char        szLoadingName[64+20]; /* 64 for the name, 20 for "Loading " */
    int         numApplets;
    BOOL        bLoaded=FALSE;
    PCPLMODULE  pCPlMod;
    HANDLE      hMod;
    WORD	wOldMode;

    wOldMode = SetErrorMode(SEM_NOOPENFILEERRORBOX);

    hMod = LoadLibrary(name);

    SetErrorMode(wOldMode);

    if (hMod < 32)
    	return FALSE;

    pCPlMod = CPlMods[numMods] = (PCPLMODULE)LocalAlloc(LMEM_FIXED, sizeof(CPLMODULE));
    if (!pCPlMod) {
    	FreeLibrary(hMod);
	return FALSE;
    }

    pCPlMod->hLibrary = hMod;

    if (hCPlWnd) {

	/* update feedback on what applet library is currently loading */
    
        lstrcpy(szLoadingName, szLoading);
        lstrcat(szLoadingName, name);

        SetWindowText(hCPlTB, szLoadingName);
        UpdateWindow(hCPlWnd);
    }
    
    if (!AlreadyLoaded(pCPlMod->hLibrary, numMods)         &&
        (pCPlMod->lpfnCPlApplet = (APPLET_PROC)GetProcAddress(pCPlMod->hLibrary, szCPlApplet)) &&
        (*pCPlMod->lpfnCPlApplet)(hCPlWnd, CPL_INIT, 0L, 0L)) {

        numApplets = (int)(*pCPlMod->lpfnCPlApplet)(hCPlWnd, CPL_GETCOUNT, 0L, 0L);
	pCPlMod->numApplets = numApplets;

        if (pCPlMod->pCPlApps = (PCPLAPPLET)LocalAlloc(LMEM_FIXED, numApplets*sizeof(CPLAPPLET))) {
            AskApps(pCPlMod, numApplets);
            bLoaded = TRUE;
        }
    } else
        FreeLibrary(pCPlMod->hLibrary);

    if (!bLoaded && pCPlMod)
        LocalFree((HANDLE)pCPlMod);

    return bLoaded;
}


/* Copy pstrFile on top of the filename already attached pstrPath.
   Length is the length of pstrPath.
*/
void CatPath(PSTR pstrPath, PSTR pstrFile, int length )
{
    PSTR    pstr;
    
    for ( pstr = pstrPath + length;
          ( pstr >= pstrPath ) && ( *pstr != cBackslash );
#ifdef DBCS
          pstr = AnsiPrev(pstrPath,pstr)
#else
          pstr--
#endif
        )
        ;
    lstrcpy( pstr+1, pstrFile );
}



/* Return the WIN3 SYSTEM dir concatenated with the past filename.
   Assumes sizeof(pstrPath) = 256, and pstrFile begins with a '\'.
*/

void MakeSysPath(PSTR pstrPath, PSTR pstrFile)
{
    int     length;
    PSTR    pstr;

    length = GetSystemDirectory(pstrPath, 128);

#ifdef DBCS
    if ( *AnsiPrev(pstrPath, pstrPath+length) != cBackslash )
#else
    if ( *(pstr = pstrPath + length - 1) != cBackslash )
#endif
        *(++pstr) = cBackslash;  // add the trailing '\'

    lstrcpy( pstr+1, pstrFile );
}


/* Return the WIN3 dir concatenated with the past filename.
   Assumes sizeof(pstrPath) = 256, and pstrFile begins with a '\'.
*/

void MakeWinPath(PSTR pstrPath, PSTR pstrFile)
{
    int     length;
    PSTR    pstr;

    length = GetWindowsDirectory( pstrPath, 256 );

#ifdef DBCS
    if ( *AnsiPrev(pstrPath, pstrPath+length) != cBackslash )
#else
    if ( *(pstr = pstrPath + length - 1) != cBackslash )
#endif
        *(++pstr) = cBackslash;  // add the trailing '\'

    lstrcpy( pstr+1, pstrFile );
}

#if 0

BOOL NEAR PASCAL FindAppletPath(PSTR pstr )
{
    OFSTRUCT    of;

    if (OpenFile(pstr, &of, OF_EXIST ) != -1) {
    	lstrcpy(pstr, of.szPathName);
	return TRUE;
    } else
    	return FALSE;
}

#endif


/* Get the keynames under [MMCPL] in CONTROL.INI and cycle
   through all such keys to load their applets into our
   list box.  Also allocate the array of CPLMODULE structs.
   Returns early if can't load old WIN3 applets.
*/
int NEAR PASCAL LoadApplets()
{
    PSTR        pstr;
    FCB         fcb;
    int         numMods=0;
    char        szKeys[256];    // size = 256 is assumed by GetSysDir()!
    char        szName[64];
    HANDLE	hdrv;

#ifdef TIME_IT
    DWORD time;
    char buf[80];

    time = GetCurrentTime();
#endif

    /* try the SYSTEM directory */
    MakeSysPath(szKeys, szMAINCPL);

    if (AskModule(szKeys, numMods))
       numMods += 1;

    // enum all drivers and add them too

    for (hdrv=GetNextDriver(NULL, GND_FIRSTINSTANCEONLY); 
         hdrv; 
	 hdrv=GetNextDriver(hdrv, GND_FIRSTINSTANCEONLY))
    {
	 GetModuleFileName(GetDriverModuleHandle(hdrv), szKeys, sizeof(szKeys));
         if (AskModule(szKeys, numMods))
                numMods += 1;
    }
    
    // load the modules specified in CONTROL.INI under [MMCPL]

    GetPrivateProfileString(szMMCPL, NULL, szNULL, szKeys, sizeof(szKeys), aszControlIniPath);
    for (pstr = szKeys; *pstr && (numMods < CPL_MAXMODS-1); pstr += lstrlen(pstr) + 1) {

        GetPrivateProfileString(szMMCPL, pstr, szNULL, szName, sizeof(szName), aszControlIniPath);
        if ( lstrcmpi(pstr, szNumApps) &&
	      !( (*(pstr+1) == 0)  &&    // skip over Wnd size keynames
                ((*pstr == *szWndDim[0]) || (*pstr == *szWndDim[1]) ||
                (*pstr == *szWndDim[2]) || (*pstr == *szWndDim[3])) ) &&
            AskModule(szName, numMods))

            numMods += 1;
    }
#if 0
    // load applets from the windows directory 

    MakeWinPath(szKeys, szCPL);
    
    if (DosFindFirst(&fcb, szKeys, ATTR_ALL_FILES)) {
        while (numMods < CPL_MAXMODS-1) {
            CatPath(szKeys, fcb.szName, lstrlen(szKeys));
            if (AskModule(szKeys, numMods))
                numMods += 1;
            if (!DosFindNext(&fcb))
                break;
        }
    }
#endif

    // load applets from the system directory 

    MakeSysPath(szKeys, szCPL);
    
    if (DosFindFirst(&fcb, szKeys, ATTR_ALL_FILES)) {
        while (numMods < CPL_MAXMODS-1) {
            CatPath(szKeys, fcb.szName, lstrlen(szKeys));
            if (AskModule(szKeys, numMods))
                numMods += 1;
            if (!DosFindNext(&fcb))
                break;
        }
    }

    CPlMods[numMods] = NULL;        // NULL terminate CPlMods[]

#ifdef TIME_IT
    time = GetCurrentTime() - time;

    wsprintf(buf,"load time: %d.%04d sec", (WORD)(time / 1000), (WORD)(time % 1000) );

    MessageBox(hCPlWnd,buf,"load time",MB_OK);
#endif
    return numMods;
}


/* Allocate memory and load the strings that CPL must always have around
 * Assumes hCPlInst has already been set.
 */
BOOL NEAR PASCAL GetCPLStrings(void)
{
    WORD wString;
    char szTemp[256];

    for (wString=0; wString<NUMCPLSTRINGS; ++wString) {
	/* No need to deallocate memory, since it all goes away if we
	 * return FALSE
	 */
	if (!LoadString(hCPlInst, INITS+wString, szTemp, sizeof(szTemp)))
	    return(FALSE);
	if (!(pStrings[wString]=(PSTR)LocalAlloc(LMEM_FIXED,lstrlen(szTemp)+1)))
	    return(FALSE);
	lstrcpy(pStrings[wString], szTemp);
    }

    return(TRUE);
}


/* Creates the owner-draw list box for displaying the applet icons,
   the static text control for the description, and calls routines
   to load and intialize the applets.
   Returns successful if was at least able to initialize the old
   WIN3 applets.
*/
BOOL NEAR PASCAL CreatChildWindows()
{
    TEXTMETRIC  tm;
    HDC         hDC;
    HFONT	hFont;
    LOGFONT     lf;   // logical font for Applet name area

    /* init the height of the Info text box */

    // this font and brush init stuff should go somewhere else!

    SystemParametersInfo(SPI_GETICONTITLELOGFONT, sizeof(lf), &lf, FALSE);
    hCPlFont = CreateFontIndirect(&lf);

    hDC = GetDC(NULL);
    if (hCPlFont)
        hFont = SelectObject(hDC, hCPlFont);
    else
        hFont = NULL;
    GetTextMetrics(hDC, &tm);

    if (hFont)
	SelectObject(hDC, hFont);
    ReleaseDC(NULL, hDC);
    ifontH   = tm.tmHeight + tm.tmExternalLeading;

    /* create a brush to be used for painting the list box background */
    hCPlBk = CreateSolidBrush(GetSysColor(COLOR_APPWORKSPACE));

    /* create the list box to hold all the applets */
    hCPlLB = CreateWindow(szlistbox, NULL,
                           WS_CHILD | WS_VISIBLE | WS_BORDER |
                           WS_HSCROLL| LBS_NOTIFY | LBS_MULTICOLUMN     |
                           LBS_NOINTEGRALHEIGHT   | LBS_OWNERDRAWFIXED  |
                           LBS_WANTKEYBOARDINPUT,
                           0, 0, 0, 0, hCPlWnd, ID_LISTBOX, hCPlInst, NULL);

    if (!hCPlLB)
        return FALSE;

    /* create the box at bottom where applet description text is displayed */
    hCPlTB = CreateWindow(szText, szLoading,
                           WS_BORDER | SS_LEFT | WS_CHILD | WS_VISIBLE,
                           0, 0, 0, 0, hCPlWnd, ID_INFOBOX, hCPlInst, NULL);

    if (!hCPlTB)
        return FALSE;
}


int NEAR PASCAL LoadAndSizeApplets()
{
    int         iLoaded;
    int         nNumApps;
    HCURSOR     hCur;

    hCur = SetCursor(LoadCursor(NULL, IDC_WAIT));

    SendMessage( hCPlLB, WM_SETREDRAW, FALSE, 0L);

    if ( (iLoaded = LoadApplets()) != 0 )
    {
        /* Set the column width from the widest name */
        SendMessage( hCPlLB, LB_SETCOLUMNWIDTH, iWidth, 0L );
        iIconX = (iWidth - iIconW) / 2;
        iIconY = ifontH >> 1;

        SendMessage( hCPlLB, LB_SETCURSEL, 0, 0L );
    }

    if (!IsMinimized(hCPlWnd) &&
        (nNumApps = (int)SendMessage(hCPlLB, LB_GETCOUNT, 0, 0L)) !=
	  (int)GetPrivateProfileInt(szMMCPL, szNumApps, 0, aszControlIniPath))
    {
	char szTemp[20];
	int nx, nWidth, nMaxWidth;
	int ny, nHeight, nMaxHeight;
	RECT rLB, rCPl;

	wsprintf(szTemp, "%d", nNumApps);
	WritePrivateProfileString(szMMCPL, szNumApps, szTemp,aszControlIniPath);

	GetClientRect(hCPlLB, &rLB);
	nx = rLB.right / iWidth;
	if (!nx)
	    nx = 1;
	ny = (nNumApps + nx - 1) / nx;
	nHeight = ny * ItemHeight;
	if (nHeight > rLB.bottom)
	{
	    /* At this point, there must be a scroll bar, which makes
	     * out calculation of nWidth 16 pixels too large, but I like
	     * the effect, so I'm going to leave it.
	     */
	    GetWindowRect(hCPlWnd, &rCPl);
	    nWidth = 6*iWidth;
	    nWidth += rCPl.right-rCPl.left - rLB.right;

	    nMaxWidth = GetSystemMetrics( SM_CXSCREEN );
	    if (nWidth > nMaxWidth)
		nWidth = nMaxWidth;
	    if (rCPl.left > nMaxWidth-nWidth)
		rCPl.left = nMaxWidth-nWidth;

	    nx = nWidth / iWidth;
	    if (!nx)
	        nx = 1;
	    ny = (nNumApps + nx - 1) / nx;
	    nHeight = ny * ItemHeight;
	    nHeight += rCPl.bottom-rCPl.top - rLB.bottom;

	    nMaxHeight = GetSystemMetrics( SM_CYSCREEN );
	    if (nHeight > nMaxHeight)
		nHeight = nMaxHeight;
	    if (rCPl.top > nMaxHeight-nHeight)
		rCPl.top = nMaxHeight-nHeight;

	    SetWindowPos(hCPlWnd, NULL, rCPl.left, rCPl.top,
		  nWidth, nHeight, SWP_NOZORDER);
	}
    }

    SendMessage( hCPlLB, WM_SETREDRAW, TRUE, 0L);
    InvalidateRect( hCPlWnd, NULL, TRUE );

    SetCursor( hCur );
    return( iLoaded );
}


PCPLAPPLET NEAR PASCAL SendAppMsg( int Msg, int i)
{
    // a semaphore to make sure no applet launches twice (simultaneously)
    static BOOL bStayAway=FALSE;

    HCURSOR     hCur;
    PCPLMODULE  pCPlMod;
    PCPLAPPLET  pCPlApp;
    int         iApplet;
    LONG        lData;

    if (bStayAway)
        return NULL;

    bStayAway = TRUE;

    lData = SendMessage( hCPlLB, LB_GETITEMDATA, i, 0L );

    if (Msg == CPL_DBLCLK)
        hCur = SetCursor( LoadCursor( NULL, IDC_WAIT ) );

    iApplet = (int)HIWORD( lData );
    pCPlMod = (PCPLMODULE)LOWORD( lData );
    pCPlApp = pCPlMod ? &pCPlMod->pCPlApps[iApplet] : NULL;

    if (pCPlApp)
        (*pCPlMod->lpfnCPlApplet)( hCPlWnd, Msg, (LONG)iApplet, pCPlApp->lData );

    if (Msg == CPL_DBLCLK)
        SetCursor( hCur );

    bStayAway = FALSE;

    return( pCPlApp );
}

BOOL NEAR PASCAL RunCommandLineApplet(LPSTR szCmdLine)
{
    char        szKeys[255];
    char        szName[200];
    HCURSOR     hCur;
    PCPLMODULE  pCPlMod;
    PCPLAPPLET  pCPlApp;
    int         iApplet;
    PSTR	pszName;

    if (!szCmdLine[0])
        return FALSE;
	
    lstrcpy(szKeys, szCmdLine);

#ifdef DBCS
    for (pszName = szKeys; *pszName && *pszName != ' '; pszName = AnsiNext(pszName));
#else
    for (pszName = szKeys; *pszName && *pszName != ' '; pszName++);
#endif

    if (*pszName) {
    	*pszName++ = 0;
	lstrcpy(szName, pszName);
    }

    hCur = SetCursor(LoadCursor(NULL, IDC_WAIT));

    // something like this

    if (!AskModule(szKeys, 0)) {
        SetCursor(hCur);
    	return FALSE;
    }

    pCPlMod = CPlMods[0];

    for (iApplet = 0; iApplet < pCPlMod->numApplets; iApplet++) {
    	if (NameCmp(szName, pCPlMod->pCPlApps[iApplet].pszName))
	    break;
    }

    if (iApplet >= pCPlMod->numApplets)
    	iApplet = 0;

    pCPlApp = &pCPlMod->pCPlApps[iApplet];

    if (pCPlApp)
        (*pCPlMod->lpfnCPlApplet)(NULL, CPL_DBLCLK, (LONG)iApplet, pCPlApp->lData);

    FreeLibrary(pCPlMod->hLibrary);

    SetCursor(hCur);

    return TRUE;
}



/* Set the initial position and size of CPl app window, and return
   whether the window was last closed as an icon.
*/
void NEAR PASCAL GetCPlWndPos(int *CPlWndPos)
{
    int     i, iX, iY;

    // Set the default position and size.

    // Default sizing is normally determined by the profile.  In the
    // event that the profile is munged, we default to fixed sizes.
    // We should add a resize message based on the icon metrics to be
    // nice to developers adding their own CPL applets. -jyg 4/9/91
		
    // System position defaults (better than fixed).
		
    CPlWndPos[0] = CW_USEDEFAULT;
    CPlWndPos[1] = 0;
	
    // Fixed size defaults.  The spec says we should be big enough to hold 
    // all of our own (1.0) icons.
		
    CPlWndPos[2] = CPL_DEFDIMW;
    CPlWndPos[3] = CPL_DEFDIMH;

    // Let CONTROL.INI defines initial position and size
    for ( i=0; i<4; i++ )
        CPlWndPos[i] = GetPrivateProfileInt(szMMCPL,
            szWndDim[i], CPlWndPos[i], aszControlIniPath);

    // Make sure CONTROL.INI position didn't put us off the screen

    iX = GetSystemMetrics( SM_CXSCREEN );
    iY = GetSystemMetrics( SM_CYSCREEN );

    // Remember, CW_USEDEFAULT is ((int)0x8000) (-1) 

    while ( CPlWndPos[0] >= iX )
            CPlWndPos[0] /= 2 ;
           
    while ( CPlWndPos[1] >= iY )
        CPlWndPos[1] /= 2 ;
}


/* Record the last valid size of the CPL window.
*/
void NEAR PASCAL SetCPlWndPos(HWND hWnd)
{
    int     i, dim[4];
    char    szBuffer[64];
    WINDOWPLACEMENT wp;

    wp.length = sizeof(wp);
    GetWindowPlacement(hWnd, &wp);

    dim[0] = wp.rcNormalPosition.left;
    dim[1] = wp.rcNormalPosition.top;
    dim[2] = wp.rcNormalPosition.right - wp.rcNormalPosition.left;
    dim[3] = wp.rcNormalPosition.bottom - wp.rcNormalPosition.top;
    for ( i = 0; i < 4; i++ )
    {
	wsprintf( szBuffer, "%d", dim[i] );
	WritePrivateProfileString(szMMCPL,
	    szWndDim[i], szBuffer, aszControlIniPath);
    }
}


/* For each CPLMODULE free its CPLAPPLET array, and library handle
   and then free the CPLMODULE array.
*/
void NEAR PASCAL FreeApps()
{
    PCPLMODULE  pCPlMod;
    int         i;

    // free lib handles and CPLMod array here 
    for ( i = 0; pCPlMod = CPlMods[i]; i++ )
    {
        LocalFree( (HANDLE)pCPlMod->pCPlApps );

        // no longer in need of your services
        (*pCPlMod->lpfnCPlApplet)( hCPlWnd, CPL_EXIT, 0L, 0L );

        FreeLibrary( pCPlMod->hLibrary );
        LocalFree( (HANDLE)pCPlMod );
    }
    if ( hCPlFont )
        DeleteObject( hCPlFont );
    if ( hCPlBk )
        DeleteObject( hCPlBk );
}



/* Taken from old WIN3 UTILTEXT.C.
*/
void NEAR PASCAL ErrMemDlg(HWND hParent )
{
   MessageBox( hParent, szErrMem, szAppName, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL );
}


int NEAR PASCAL ChngSelApp(int iApplet,char chKey)
{
    PSTR pstr;
    LONG lItemData;
    PCPLAPPLET pCPlApp;
    int i;
    //
    // change selected applet to the next one whose accelerator
    // matches the character just pressed
    //
    //
 
    for ( i = iApplet + 1; i != iApplet; i++ )
    {
        if ( i == numApps )
            //
            // wrap search around to the first applet
            //
            if ( iApplet )
                i = 0;
            else
                //
                // started with the first applet so outta here
                //
                return -1;

        //
        // compare the accelerator letter of this applet with user key
        //
        if ( (lItemData = SendMessage( hCPlLB, LB_GETITEMDATA, i, 0L )) != LB_ERR )
        {
            pCPlApp = ((PCPLMODULE)LOWORD(lItemData))->pCPlApps + HIWORD(lItemData);
            pstr = pCPlApp->pszName;

	    // look for accelerator part "&x"
               
            while ((*pstr) != NULL)
            {
                if ( *pstr == '&')
                {
                    if (*(pstr+1) == '&')
                        pstr++;
                    else if ((*(pstr+1)|0x20) == chKey)
                        // 
                        // found a match, make it the current selection
                        // 
                        return( i );
                }
                pstr++;
            }

	    // now look for first char only

            if ((*pCPlApp->pszName | 0x20) == chKey)
                return i;
        }   
    }
    return -1;
}


/* Main Window Procedure for MMCPl.*/

LONG FAR PASCAL CPlWndProc(HWND hWnd, unsigned iMessage, WORD wParam, LONG lParam )
{
    LPDRAWITEMSTRUCT    drwI;
    LPMEASUREITEMSTRUCT measI;
    PCPLAPPLET          pCPlApp;
    PCPLMODULE          pCPlMod;
    HBRUSH              hBrush;
    HFONT               hFont;
    RECT                Rect;
    LONG                rgbBG, rgbFG;
    BOOL                bLaunchedOK;
    unsigned int        Msg;
    int                 i, dx, dy, iBkMode;
    DWORD dwContext;
    PSTR pHelpFile;

    char		szTitle[40];

    switch( iMessage )
    {
        //  
        //  wParam is HWND of calling app
        //  lParam points to name of applet to run.
        //  when done call back the caller, unless it was us
        //
        case WM_CPL_LAUNCH:
            bLaunchedOK = FALSE;

            if (lParam)
            {
                i = FindApplet((LPSTR)lParam);

                if (i >= 0)
                {
                    if (wParam)
                        EnableWindow((HWND)wParam, FALSE);
        
                    SendMessage( hCPlLB, LB_SETCURSEL, i, 0L );
                    bLaunchedOK = SendAppMsg( CPL_DBLCLK, i ) != NULL;

                    if (wParam)
                        EnableWindow((HWND)wParam, TRUE);
                }
            }
            
            //
            // if called from another app let 'em know it completed
            //
            if (wParam)
            {
                PostMessage(wParam, WM_CPL_LAUNCHED, bLaunchedOK, 0L);

                // if the message is from us then it must have been from
                // the command line, so exit

                if ((wParam == hWnd) && bLaunchedOK)
                    PostMessage(hWnd, WM_CLOSE, 0, 0L);
            }

            return (LONG)bLaunchedOK;

        case WM_COMMAND:
            if ( LOWORD( lParam ) && (wParam == ID_LISTBOX) )
            {
                // it's a list box message
                if ( HIWORD(lParam) == LBN_DBLCLK )
                    Msg = CPL_DBLCLK;
                else if ( HIWORD(lParam) == LBN_SELCHANGE )
                    Msg = CPL_SELECT;
                else
                    break;

                i = (int)SendMessage( hCPlLB, LB_GETCURSEL, 0, 0L );

                if ( i >= 0 ) {
                    pCPlApp = SendAppMsg( Msg, i);
		}
            }
            else if ( (wParam >= MENU_SETTINGS) &&
                      (wParam < (WORD)(MENU_SETTINGS + numApps)) )
            {
                /* it's a menu selection to launch an applet */
                i = wParam - MENU_SETTINGS;
                SendMessage( hCPlLB, LB_SETCURSEL, i, 0L );
                SendAppMsg( CPL_DBLCLK, i );
                return TRUE;
            }
            else
            {
                /* it's some other menu message */
                switch ( wParam )
                {
		    case MENU_F1:
	                i = (int)SendMessage(hCPlLB, LB_GETCURSEL, 0, 0L);
        	        if (i >= 0) {
				pCPlApp = SendAppMsg(CPL_SELECT, i);
				dwContext = pCPlApp->dwContext;
				pHelpFile = pCPlApp->pszHelpFile;
				CPHelp(hWnd, pHelpFile, dwContext);
			}
		        break;

                    /* help stuff taken from old WIN3 source: CONTROL.C */
                    case MENU_EXIT:
                        PostMessage( hCPlWnd, WM_CLOSE, 0, 0L );
                        break;

                    case MENU_USEHELP:
                        if ( !WinHelp( hWnd, NULL, HELP_HELPONHELP, 0L ) )
                            ErrMemDlg( hWnd );
                        break;

                    case MENU_INDHELP:
                        if ( !WinHelp( hWnd, szHelpFile, HELP_INDEX, 0L ) )
                            ErrMemDlg( hWnd );
                        break;

                    case MENU_SCHHELP:
                        if (!WinHelp(hWnd, szHelpFile, HELP_PARTIALKEY, (DWORD)(LPSTR)""))
                            ErrMemDlg(hWnd);
                        break;

                    case MENU_ABOUT:
		    	LoadString(hCPlInst, CONTROLABOUT, szTitle, sizeof(szTitle));
		      	ShellAbout(hWnd, szTitle, NULL, LoadIcon(hCPlInst, MAKEINTRESOURCE(MMCPL)));
                        break;
                }

            }
            break;

        case WM_CHARTOITEM:

#ifndef CUSTOM_LB
            if ( (wParam == VK_RETURN) &&
                ((i = (int)SendMessage( hCPlLB, LB_GETCURSEL, 0, 0L )) >= 0) ) 
            {
                SendAppMsg( CPL_DBLCLK, i);
                return( -2 );   // indicate we handled it ourselves
            }
            else
                return( -1 );   // indicate we handled nothing

#else
            //
            // Select the applet according to the accelerator -jyg-
            //
            return(ChngSelApp((int)HIWORD(lParam),(char)(wParam|0x20)));
#endif

#if 0
            // We removed this behavior in favor of static accelerator characters
            // -jyg-
                
            //
            // change selected applet to the next one whose first character
            // matches the character just pressed
            //
            // Note this should be added to the above CUSTOM_LB if clause
            //
            //
            Applet = HIWORD( lParam );
            wParam = wParam | 0x20;  //!!! fix this for DBCS shit

            for ( i = Applet + 1; i != Applet; i++ )
            {
                if ( i == numApps )
                //
                // wrap search around to the first applet
                //
                    if ( Applet )
                        i = 0;
                    else
                        //
                        // started with the first applet so outta here
                        //
                        break;

                //
                // compare the first letter of this applet with user key
                //
                if ( (lItemData = SendMessage( hCPlLB, LB_GETITEMDATA, i, 0L )) != LB_ERR )
                {
                    pCPlApp = ((PCPLMODULE)LOWORD(lItemData))->pCPlApps + HIWORD(lItemData);
                    if ( (*(pCPlApp->pszName) | 0x20) == wParam )
                    {
                        // 
                        // found a match, make it the current selection
                        // 
                        return( i );
                        break;
                    }
                }
            }
            break;
#endif

        case WM_CREATE:
            hCPlWnd = hWnd;
            if (!CreatChildWindows())
	        return -1L;
            break;

        case WM_DELETEITEM:
            // free memory for applets
            if (pCPlApp = SendAppMsg( CPL_STOP,
                          ((LPDELETEITEMSTRUCT)lParam)->itemID ) )
            {
                LocalFree((HANDLE)pCPlApp->pszName);
                LocalFree((HANDLE)pCPlApp->pszInfo);
		if (pCPlApp->pszHelpFile)
                    LocalFree((HANDLE)pCPlApp->pszHelpFile);
            }
            if ( --numApps == 0 )
                FreeApps();
            break;

	case WM_CLOSE:
	case WM_ENDSESSION:
	    SetCPlWndPos( hWnd );
	    break;

        case WM_DESTROY:
            WinHelp( hWnd, szHelpFile, HELP_QUIT, 0L );
            PostQuitMessage( 0 );
            break;

        case WM_CTLCOLOR:
            if ( HIWORD( lParam ) == CTLCOLOR_LISTBOX )
            {
                rgbBG = GetSysColor(COLOR_APPWORKSPACE);
                if ((WORD)GetRValue(rgbBG) + (WORD)GetGValue(rgbBG)
                                      + (WORD)GetBValue(rgbBG)  > 383)
                    rgbFG = RGB(0,0,0);
                else
                    rgbFG = RGB(255,255,255);

                SetBkColor((HDC)wParam, rgbBG);
                SetTextColor((HDC)wParam, rgbFG);
                UnrealizeObject(hCPlBk);
                return( hCPlBk );
            }
            break;

        case WM_DRAWITEM:
            drwI = (LPDRAWITEMSTRUCT)lParam;

            if ( ((int)drwI->itemID >= 0)                       &&
                 (pCPlMod = (PCPLMODULE)LOWORD(drwI->itemData)) &&
                 (pCPlApp = pCPlMod->pCPlApps + HIWORD(drwI->itemData)) )
            {
                // Draw the icon if we must
                if ( drwI->itemAction & ODA_DRAWENTIRE )
                    DrawIcon( drwI->hDC,
                              (drwI->rcItem).left + iIconX,
                              (drwI->rcItem).top + iIconY,
                              pCPlApp->hIcon );

                // Draw the Name text under the icon
                //dx = (iWidth - pCPlApp->iNameW) / 2;

                if ( drwI->itemState & ODS_SELECTED )
                {
                    rgbBG = SetBkColor(   drwI->hDC,
                                          GetSysColor( COLOR_ACTIVECAPTION ) );
                    rgbFG = SetTextColor( drwI->hDC, 
                                          GetSysColor( COLOR_CAPTIONTEXT ) );
                }
                else
                {   /* erase underneath text with background color */
                    CopyRect( &Rect, &drwI->rcItem );
                    Rect.top += iIconH + iIconY;
                    hBrush = SelectObject( drwI->hDC, hCPlBk );
                    FillRect( drwI->hDC, &Rect, hCPlBk );
                    SelectObject( drwI->hDC, hBrush );
                    iBkMode = SetBkMode( drwI->hDC, TRANSPARENT );
                }

                hFont = SelectObject( drwI->hDC, hCPlFont );
                CopyRect( &Rect, &drwI->rcItem );
                Rect.top += iIconH + iIconY;
                DrawText( drwI->hDC,pCPlApp->pszName,-1, (LPRECT)&Rect, DT_CENTER|DT_NOCLIP|DT_SINGLELINE );
                SelectObject( drwI->hDC, hFont );

                // Draw the Info text at the bottom of the window
                if ( drwI->itemState & ODS_SELECTED )
                {
                    SetBkColor(   drwI->hDC, rgbBG );
                    SetTextColor( drwI->hDC, rgbFG );
                    SetWindowText(hCPlTB,pCPlApp->pszInfo); //!!!
                }
                else
                    SetBkMode( drwI->hDC, iBkMode );
            }
            return( TRUE );

        case WM_MEASUREITEM:
            measI = ((LPMEASUREITEMSTRUCT)lParam);

            measI->itemHeight = ItemHeight;
            return( TRUE );

        case WM_MOVE:
            if ( !IsIconic( hCPlWnd ) && !IsZoomed( hCPlWnd ) )
                GetWindowRect( hCPlWnd, &CPlRect );
            break;

        case WM_SETFOCUS:
            SetFocus( hCPlLB );
            break;
           
        case WM_SIZE:
            if ( wParam != SIZEICONIC )
            {
		int cx, cy;
		cx = GetSystemMetrics(SM_CXBORDER);
		cy = GetSystemMetrics(SM_CYBORDER);
		
                dx = LOWORD(lParam);
                dy = HIWORD(lParam);
#if	0
		//
		//	This code assumes that the listbox window has a one-
		//	pixel wide border around it, it moves the window such
		//	that the border is off the edge of the main window on
		//	the top, left side, and right side.  It does this so
		//	you don't get a double border along those edges.  It
		//	assumes that the text window does not have a border,
		//	so the border along the bottom edge divides the two
		//	windows nicely.
		//
		//	The only problem is that this code rips for some
		//	reason (bug #2453).  This may be due to some sort of
		//	recursive scrollbar death in LB.C.
		//
		//	brucemo, 08-Apr-91.
		//
                SetWindowPos( hCPlLB, NULL, -cx, -cy, dx+cx+cx, dy-ifontH+cx, 0 );
                SetWindowPos( hCPlTB, NULL, 0, dy-ifontH, dx, ifontH, 0 );
#endif
#if 0
		//
		//	This code assumes that the text window has a border
		//	and the listbox window doesn't, and offsets the two
		//	windows accordingly.
		//
		//	It does not appear to rip.
		//
		//	brucemo, 08-Apr-91.
		//
		GetClientRect(hCPlTB, &Rect);
                MoveWindow( hCPlLB, 0, 0, dx, dy-Rect.bottom-cy, TRUE );
                MoveWindow( hCPlTB, -cx, dy-Rect.bottom-cy, dx+cx+cx, Rect.bottom+cy+cy,
		      TRUE);
#endif
#if 1
		//
		//	This code assumes that the text window has a border
		//	and the listbox window does too, and offsets the two
		//	windows accordingly.  The listbox is given a border,
		//	then inflated so that the border is hidden by the
		//	surrounding window parts; this avoids the common but
		//	ugly double-border-around-scrollbar syndrome.
		//
		//	edh, 24-Sep-91.
		//
		GetClientRect(hCPlTB, &Rect);
                MoveWindow(hCPlLB, -cx, -cy, dx+cx+cx, dy-Rect.bottom+cy, TRUE);
                MoveWindow(hCPlTB, -cx, dy-Rect.bottom-cy, dx+cx+cx, Rect.bottom+cy+cy, TRUE);
#endif
                if ( wParam != SIZEFULLSCREEN )
                    GetWindowRect( hCPlWnd, &CPlRect );
            }
            break;

        case WM_SYSCOLORCHANGE:
            if ( hCPlBk )
                DeleteObject( hCPlBk );
            hCPlBk = CreateSolidBrush( GetSysColor( COLOR_APPWORKSPACE ) );
            break;

        case WM_MENUSELECT:
            if (HIWORD(lParam)) {
                // Save the menu the user selected 
                wMenuID = wParam;
                dwMenuBits = lParam;
            }
            break;

        default:
      	  if (iMessage == wHelpMessage) {

	  	if (hSetup) {
			// trap F1 for setup and pass it on

			PostMessage(hSetup, WM_COMMAND, 3, 0L);

		} else if (wParam == MSGF_MENU) {
		
			// Get outta menu mode if help for a menu item 

			if (wMenuID && HIWORD(dwMenuBits)) {
				WORD m = wMenuID;	// save
				DWORD mb = dwMenuBits;

				SendMessage(hWnd, WM_CANCELMODE, 0, 0L);

				wMenuID   = m;		// restore
				dwMenuBits = mb;
			}

			if (!(LOWORD(dwMenuBits) & MF_POPUP)) {

				dwContext = 0L;
				pHelpFile = NULL;

				if (LOWORD(dwMenuBits) & MF_SYSMENU) {
				    dwContext = IDH_SYSMENU;
				} else if ((wMenuID >= MENU_SETTINGS) &&
		                           (wMenuID < (WORD)(MENU_SETTINGS + numApps))) {
				    pCPlApp = SendAppMsg(CPL_SELECT, wMenuID - MENU_SETTINGS);
				    dwContext = pCPlApp->dwContext;
				    pHelpFile = pCPlApp->pszHelpFile;
				} else {
				    dwContext = wMenuID + IDH_HELPFIRST;
				}

				CPHelp(hWnd, pHelpFile, dwContext);
			}

		} else if (wParam == MSGF_DIALOGBOX) {

			// let dialog box deal with it

			PostMessage(GetRealParent((HWND)lParam), wHelpMessage, 0, 0L);
		}
	  } else
	        return DefWindowProc(hWnd, iMessage, wParam, lParam);
            break;
    }
    return DefWindowProc( hWnd, iMessage, wParam, lParam );
}


LONG FAR PASCAL fnText(HWND hwnd, unsigned msg, WORD wParam, LONG lParam)
{
    static HFONT hStatFont = NULL;

    char ach[128];

    switch (msg)
    {
    case WM_CREATE:
      {
	HDC hDC;
	HFONT hOldFont;
	TEXTMETRIC tm;

	hDC = GetDC(hwnd);

#ifdef DBCS
        hStatFont = GetStockObject(SYSTEM_FONT);
#else
	hStatFont = CreateFont(-10 * GetDeviceCaps(hDC, LOGPIXELSY) / 72,
	      0, 0, 0, 400, 0, 0, 0, ANSI_CHARSET, OUT_DEFAULT_PRECIS,
	      CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, VARIABLE_PITCH | FF_SWISS,
	      "MS Sans Serif");
#endif

	if (hStatFont)
	    hOldFont = SelectObject(hDC, hStatFont);
	else
	    hOldFont = 0;

	GetTextMetrics(hDC, &tm);
	SetWindowPos(hwnd, NULL, 0, 0, 0, tm.tmHeight+6*GetSystemMetrics(SM_CYBORDER)+2,
	    SWP_NOZORDER | SWP_NOMOVE);

	SelectObject(hDC, hOldFont);

	ReleaseDC(hwnd, hDC);
	break;
      }

    case WM_DESTROY:
	if (hStatFont)
	    DeleteObject(hStatFont);
	break;

    case WM_SETTEXT:
	/* Do nothing if the text does not change
	 * This prevents flicker on PAINT messages
	 */
	GetWindowText(hwnd, ach, sizeof(ach));
	if (lstrcmp(ach, (LPSTR)lParam))
	  {
	    DefWindowProc(hwnd, msg, wParam, lParam);
	    InvalidateRect(hwnd,NULL,FALSE);
	    UpdateWindow(hwnd);
	  }
        return 0L;

    case WM_PAINT:
      {
	PAINTSTRUCT ps;
	RECT rc;
	int  len, nxBorder, nyBorder;
	HFONT hOldFont = NULL;
	HBRUSH hBrush, hOldBrush;
	int nOldMode;
	DWORD dwOldColor;

        BeginPaint(hwnd, &ps);

        GetClientRect(hwnd,&rc);

	nxBorder = GetSystemMetrics(SM_CXBORDER);
	rc.left += 9*nxBorder;
	rc.right -= 9*nxBorder;

	nyBorder = GetSystemMetrics(SM_CYBORDER);
	rc.top += 3*nyBorder;
	rc.bottom -= 3*nyBorder;

	if (hBrush=CreateSolidBrush(GetSysColor(COLOR_BTNHIGHLIGHT)))
	  {
	    if (hOldBrush = SelectObject(ps.hdc, hBrush))
	      {
		PatBlt(ps.hdc, rc.left-nxBorder, rc.bottom,
		      rc.right-rc.left+2*nxBorder, nyBorder, PATCOPY);
		PatBlt(ps.hdc, rc.right, rc.top-nyBorder,
		      nxBorder, rc.bottom-rc.top+2*nxBorder, PATCOPY);
		SelectObject(ps.hdc, hOldBrush);
	      }
	    DeleteObject(hBrush);
	  }

	if (hBrush=CreateSolidBrush(GetSysColor(COLOR_BTNSHADOW)))
	  {
	    if (hOldBrush = SelectObject(ps.hdc, hBrush))
	      {
		PatBlt(ps.hdc, rc.left-nxBorder, rc.top-nyBorder,
		      rc.right-rc.left+nxBorder, nyBorder, PATCOPY);
		PatBlt(ps.hdc, rc.left-nxBorder, rc.top-nyBorder,
		      nxBorder, rc.bottom-rc.top+nxBorder, PATCOPY);
		SelectObject(ps.hdc, hOldBrush);
	      }
	    DeleteObject(hBrush);
	  }

	if (hBrush=CreateSolidBrush(GetSysColor(COLOR_BTNFACE)))
	  {
	    if (hOldBrush = SelectObject(ps.hdc, hBrush))
	      {
		PatBlt(ps.hdc, rc.left, rc.top,
		      rc.right-rc.left, rc.bottom-rc.top, PATCOPY);
		SelectObject(ps.hdc, hOldBrush);
	      }
	    DeleteObject(hBrush);
	  }

        len = GetWindowText(hwnd, ach, sizeof(ach));
	nOldMode = SetBkMode(ps.hdc, TRANSPARENT);
        dwOldColor = SetTextColor(ps.hdc, GetSysColor(COLOR_BTNTEXT));

	if (hStatFont)
	    hOldFont = SelectObject(ps.hdc, hStatFont);
        ExtTextOut(ps.hdc, rc.left+2*nxBorder, rc.top, ETO_CLIPPED,
	      &rc, ach, len, NULL);
	if (hOldFont)
	    SelectObject(ps.hdc, hOldFont);

	SetBkMode(ps.hdc, nOldMode);
        SetTextColor(ps.hdc, dwOldColor);

        EndPaint(hwnd, &ps);
        return 0L;
      }
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

//
//
// CONTROL.EXE [FILE.CPL] [Applet Name]
//
// if given a CPL file to load and an optional applet name we
// will load that CPL (and not create the main window) and then
// run the appropriate applet.  if the applet name is not found 
// (or not specified) we will run the first applet in the .CPL file
//
// if no parameters are given we will run normally, if another instance
// is already running (minimized or not) we will bring it to the
// foreground.  If given an applet name we will activate that applet
//
//

int NEAR PASCAL WinMain(HANDLE hInstance, HANDLE hPrevInstance, LPSTR szCmdLine, int iCmdShow )
{
    WNDCLASS    rClass;
    MSG         rMsg;
    int         CPlWndPos[4];
    HANDLE      hAccel;
    VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL);

    hCPlInst = hInstance;

    if (!GetCPLStrings())
	return(FALSE);

    while (szCmdLine && *szCmdLine == ' ')
        szCmdLine++;

    MakeWinPath(aszControlIniPath, aszControlIni);

    if (RunCommandLineApplet(szCmdLine))
    	return TRUE;

    if (hPrevInstance) {

        GetInstanceData(hPrevInstance, (NPSTR)(&hCPlWnd), sizeof(HWND));

        if (!hCPlWnd)
	    goto DoRegisterStuff;
	    
        if (IsIconic(hCPlWnd))
            ShowWindow(hCPlWnd, SW_RESTORE);
        else 
            SetActiveWindow(GetLastActivePopup(hCPlWnd));

	// see if they specified the name of an applet to run
	// this only works in there are no other dialogs up

        if (IsWindowEnabled(hCPlWnd)) {
            if (*szCmdLine)
                SendMessage(hCPlWnd, WM_CPL_LAUNCH, 0, (LONG)(LPSTR)szCmdLine);

	    return TRUE;
        }
	return FALSE;
	

    } else {

    	// we haven't registered our window classes yet

#ifdef CUSTOM_LB
        extern far pascal lbInit(HANDLE);
#endif

DoRegisterStuff:

#ifdef CUSTOM_LB
        lbInit(hInstance);
#endif
        rClass.style            = CS_HREDRAW | CS_VREDRAW;
        rClass.lpfnWndProc      = CPlWndProc;
        rClass.cbClsExtra       = 0;
        rClass.cbWndExtra       = 0;
        rClass.hInstance        = hInstance;
        rClass.hIcon            = LoadIcon( hInstance, MAKEINTRESOURCE(MMCPL) );
        rClass.hCursor          = LoadCursor( NULL, IDC_ARROW );
        rClass.hbrBackground    = (HBRUSH)(COLOR_APPWORKSPACE+1);
        rClass.lpszMenuName     = MAKEINTRESOURCE(MMCPL);
        rClass.lpszClassName    = szClass;
        if (!RegisterClass(&rClass))
            return FALSE;

        rClass.style            = CS_HREDRAW | CS_VREDRAW;
        rClass.lpfnWndProc      = fnText;
        rClass.cbClsExtra       = 0;
        rClass.cbWndExtra       = 0;
        rClass.hInstance        = hInstance;
        rClass.hIcon            = NULL;
        rClass.hCursor          = LoadCursor( NULL, IDC_ARROW );
        rClass.hbrBackground    = (HBRUSH)(COLOR_BTNFACE+1);
        rClass.lpszMenuName     = NULL;
        rClass.lpszClassName    = szText;
        if (!RegisterClass(&rClass))
            return FALSE;

        hAccel = LoadAccelerators (hInstance, MAKEINTRESOURCE(MMCPL));
            
        GetCPlWndPos( CPlWndPos );

        // how big are icons around here anyway?
        iIconH = GetSystemMetrics( SM_CYICON );
        iIconW = GetSystemMetrics( SM_CXICON );

	/* This must be done before the creation of any windows
	 */
	if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS), "RegisterPenApp"))
	    (*lpfnRegisterPenApp)(1, TRUE); // be Pen-Enhanced

        hCPlWnd = CreateWindow(szClass, szAppName,
                      WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,  // Style bits
                      CPlWndPos[0],         // x, y position
                      CPlWndPos[1],
                      CPlWndPos[2],         // width/height
                      CPlWndPos[3],
                      NULL, NULL, hInstance, NULL);

	if (!hCPlWnd)
	    return FALSE;

        ShowWindow(hCPlWnd, iCmdShow);

        if (!LoadAndSizeApplets()) {
            MessageBox( hCPlWnd, szErrNoApps, szAppName,
		  MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL );
	    rMsg.wParam = 1;
            goto DeregisterPen;
        }

    }

    wHelpMessage = RegisterWindowMessage("ShellHelp");
    lpfpNextHook = SetWindowsHook(WH_MSGFILTER,
    MakeProcInstance((FARPROC)MessageFilter, hCPlInst));

    //
    // bring up any app on the cmd line
    //
    if (*szCmdLine)
        PostMessage(hCPlWnd, WM_CPL_LAUNCH, hCPlWnd, (LONG)(LPSTR)szCmdLine);

    while (GetMessage(&rMsg,NULL, 0, 0)) {
            
        if (!TranslateAccelerator(hCPlWnd, hAccel, &rMsg)) {
            TranslateMessage(&rMsg);
            DispatchMessage(&rMsg);
        }
    }

DeregisterPen:
    if (lpfnRegisterPenApp)
	(*lpfnRegisterPenApp)(1, FALSE);   // deregister

    return (int)rMsg.wParam;
}


void NEAR PASCAL CPHelp(HWND hwnd, PSTR pszHelpFile, DWORD dwContext)
{
	WORD w;

	// no help file?  use our default help file
	if (!pszHelpFile)
	    pszHelpFile = szHelpFile;

	if (dwContext == 0L)
	    w = HELP_INDEX;
	else
	    w = HELP_CONTEXT;
		
	WinHelp(hwnd, pszHelpFile, w, dwContext);
}


HWND NEAR PASCAL GetRealParent(HWND hwnd)
{
	// run up the parent chain until you find a hwnd 
	// that doesn't have WS_CHILD set

	while (GetWindowLong(hwnd, GWL_STYLE) & WS_CHILD)
		hwnd = GetWindowWord(hwnd, GWW_HWNDPARENT);

	return hwnd;
}


int FAR PASCAL MessageFilter(int nCode, WORD wParam, LPMSG lpMsg)
{

  if (nCode < 0)
      goto DefHook;

  if (nCode == MSGF_MENU) {

      if (lpMsg->message == WM_KEYDOWN && lpMsg->wParam == VK_F1) {
          // Window of menu we want help for is in loword of lParam.

	  // We don't want to process messages for somebody else's menu
	  if (IsWindowEnabled(hCPlWnd)) {
	      PostMessage(hCPlWnd, wHelpMessage, MSGF_MENU,
		    MAKELONG((WORD)lpMsg->hwnd,0));
	      return 1;
	  }
      }

  } else if (nCode == MSGF_DIALOGBOX) {

      if (lpMsg->message == WM_KEYDOWN && lpMsg->wParam == VK_F1) {
          // Dialog box we want help for is in loword of lParam 

          PostMessage(hCPlWnd, wHelpMessage, MSGF_DIALOGBOX, MAKELONG(lpMsg->hwnd, 0));
          return 1;
      }

  } else

DefHook:
     return((int)DefHookProc(nCode, wParam, (LONG)lpMsg, &lpfpNextHook));

  return 0;
}


