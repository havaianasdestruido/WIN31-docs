/****************************************************************************/
/*									    */
/*  WFSEARCH.C -							    */
/*									    */
/*	File System Search Routines					    */
/*									    */
/****************************************************************************/

#include "winfile.h"
#include "lfn.h"

int maxExt;
int iDirsRead;
DWORD LastUpdateTime;


void NEAR PASCAL SearchUpdateMaxExt(HWND hwndLB);
void NEAR PASCAL UpdateIfDirty(HWND hWnd);
WORD FAR PASCAL StackAvail(VOID);
int NEAR PASCAL FillSearchLB(HWND hwndLB, PSTR szSearchFileSpec, BOOL bSubDirOnly);
int NEAR PASCAL SearchList(HWND hwndLB, PSTR szPath, PSTR szFileSpec, BOOL bRecurse, HANDLE hMem, int iFileCount);
DWORD NEAR PASCAL SearchGetSelection(HWND hwndLB, BOOL bMostRecent);


/*--------------------------------------------------------------------------*/
/*									    */
/*  SearchList() - 							    */
/*									    */
/*  This is a recursive routine.  It returns the number of files found.     */
//  szPath	OEM
//  szFileSpec	OEM
/*									    */
/*--------------------------------------------------------------------------*/

#define GETDTASEARCH(x)	*((LPDTASEARCH)&((x).Attrib))
#define DTA_GRANULARITY 20

int NEAR PASCAL SearchList(HWND hwndLB, PSTR szPath, PSTR szFileSpec, BOOL bRecurse, HANDLE hMem, int iFileCount)
{
  int		iRetVal;
  BOOL		bFound;
  PSTR 		pszNewPath;
  PSTR		pszNextFile;
  LFNDTA	DTA;
  LPDTASEARCH	lpDTA;
  HDC hdc;
  HANDLE hOld;
  DWORD 	TimeNow;

  STKCHK();

  /* Just return 0 files so parent dirs will still be searched
   */
  if (StackAvail() < 1024)
      return(iFileCount);

  TimeNow = GetTickCount();

  if (TimeNow > LastUpdateTime+1000) {
     LastUpdateTime = TimeNow;
     if (LoadString(hAppInstance, IDS_DIRSREAD, szMessage, sizeof(szMessage)))
	   wsprintf(szStatusTree, szMessage, iDirsRead);

     InvalidateRect(hwndFrame, NULL, FALSE);
     UpdateWindow(hwndFrame);
  }

  iDirsRead++;

  if (!hMem) {
	  hMem = GlobalAlloc(GHND, (DWORD)DTA_GRANULARITY * sizeof(DTASEARCH));
	  if (!hMem)
	      return -1;
  }
  lpDTA = (LPDTASEARCH)GlobalLock(hMem);

  // allocate the buffer for this level
  pszNewPath = (PSTR)LocalAlloc(LPTR, lstrlen(szPath) + MAXFILENAMELEN + 2);
  if (!pszNewPath)
      return -1;

  lstrcpy(pszNewPath, szPath);
  AddBackslash(pszNewPath);
  pszNextFile = pszNewPath + lstrlen(pszNewPath);
  lstrcpy(pszNextFile, szFileSpec);

  bFound = !WFFindFirst(&DTA, pszNewPath, ATTR_ALL);

  hdc = GetDC(hwndLB);
  hOld = SelectObject(hdc, hFont);

  while (bFound) {

      // alow escape to exit
      if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
      	bRecurse = FALSE;
       	iFileCount = -1;
	break;
      }

      // Make sure this is not a "." or ".." directory

      if (DTA.szName[0] != '.') {
#ifdef LFN
	  BOOL bLFN;
#endif

          lstrcpy(pszNextFile, DTA.szName);
	  OemToAnsi(pszNewPath, szMessage);

#ifdef LFN
	  bLFN = IsLFN(DTA.szName);
#endif

	  iRetVal = (int)SendMessage(hwndLB, LB_ADDSTRING, 0, (LONG)(LPSTR)szMessage);
      
	  maxExt = max(maxExt, (int)GetTextExtent(hdc, szMessage, lstrlen(szMessage)));

	  if (iRetVal >= 0) {

	  	if (iFileCount && ((iFileCount % DTA_GRANULARITY) == 0)) {
			GlobalUnlock(hMem);

			if (!GlobalReAlloc(hMem, (DWORD)((iFileCount + DTA_GRANULARITY) * sizeof(DTASEARCH)), 0)) {
				GlobalLock(hMem);
				bRecurse = FALSE;	// simulate an abort
			       	iFileCount = -1;
				break;
			}

			lpDTA = (LPDTASEARCH)GlobalLock(hMem);
	  	}
          	lpDTA[iFileCount] = GETDTASEARCH(DTA);
#ifdef LFN
		if (bLFN)
			lpDTA[iFileCount].Attrib |= ATTR_LFN;
#endif
	  	SendMessage(hwndLB, LB_SETITEMDATA, iRetVal, (LONG)iFileCount);
		iFileCount++;
	  }
      }
      
      /* Search for more files in the current directory */
      bFound = !WFFindNext(&DTA);
  }

  WFFindClose(&DTA);

  if (hOld)
	SelectObject(hdc, hOld);
  ReleaseDC(hwndLB, hdc);

  GlobalUnlock(hMem);
  SetWindowWord(GetParent(hwndLB), GWW_HDTASEARCH, hMem);

  if (!bRecurse)
  	goto SearchEnd;

  /* Now see if there are any subdirectories here */
  lstrcpy(pszNextFile, szStarDotStar);

  bFound = !WFFindFirst(&DTA, pszNewPath, ATTR_DIR | ATTR_HS);
 
  while (bFound) {

      // alow escape to exit
      if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
      	bRecurse = FALSE;
       	iFileCount = -1;
	break;
      }

      /* Make sure this is not a "." or ".." directory. */
      if ((DTA.szName[0] != '.') && (DTA.Attrib & ATTR_DIR)) {
	  /* Yes, search and add files in this directory */
	  lstrcpy(pszNextFile, DTA.szName);
	  
	  /* Add all files in this subdirectory. */
	  if ((iRetVal = SearchList(hwndLB, pszNewPath, szFileSpec, bRecurse, hMem, iFileCount)) < 0) {
	      iFileCount = iRetVal;
	      break;
	  }
	  iFileCount = iRetVal;
	      
      }
      bFound = !WFFindNext(&DTA);
  }

  WFFindClose(&DTA);

SearchEnd:

  LocalFree((HANDLE)pszNewPath);
  return iFileCount;
}


void NEAR PASCAL FixUpFileSpec(PSTR szFileSpec)
{
  char szTemp[MAXPATHLEN+1];
  register PSTR p;

  if (*szFileSpec == '.') {
    lstrcpy(szTemp, "*");
    lstrcat(szTemp, szFileSpec);
    lstrcpy(szFileSpec, szTemp);
  }
      

  /* HACK:  If there isn't a dot and the last char is a *, append ".*" */
  p = szFileSpec;
  while ((*p) && (*p != '.'))
#ifdef DBCS
      p = AnsiNext(p);
#else
      ++p;
#endif

  if ((!*p) && (p != szFileSpec))
    {
#ifdef DBCS
      p = AnsiPrev(szFileSpec, p);
#else
      --p;
#endif
      if (*p == '*')
	  lstrcat(p, ".*");
    }

}



/*--------------------------------------------------------------------------*/
/*									    */
/*  FillSearchLB() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/*  This parses the given string for Drive, PathName, FileSpecs and
 *  calls SearchList() with proper parameters;
 *
 *  hwndLB	     : List box where files are to be displayed;
 *  szSearchFileSpec : ANSI path to search
 *  bSubDirOnly      : TRUE, if only subdirectories are to be searched;
 */

int NEAR PASCAL FillSearchLB(HWND hwndLB, PSTR szSearchFileSpec, BOOL bRecurse)
{
  int		iRet;
  HCURSOR	hCursor;
  char		szFileSpec[MAXPATHLEN+1];
  char		szPathName[MAXPATHLEN+1];

  FixAnsiPathForDos(szSearchFileSpec);
  /* Get the file specification part of the string. */
  lstrcpy(szFileSpec, szSearchFileSpec);
  lstrcpy(szPathName, szSearchFileSpec);
  StripPath(szFileSpec);
  StripFilespec(szPathName);

  FixUpFileSpec(szFileSpec);

  hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
  ShowCursor(TRUE);
  maxExt = 0;
  iDirsRead = 1;
  LastUpdateTime = 0;
  iRet = SearchList(hwndLB, szPathName, szFileSpec, bRecurse, NULL, 0);
  ShowCursor(FALSE);
  SetCursor(hCursor);

  SendMessage(hwndLB, LB_SETSEL, TRUE, 0L);

  return(iRet);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SearchGetSelection() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns a string containing the names of the selected
 * files seperated by spaces.  If bMostRecent is TRUE, it only returns the
 * most recently selected file.
 *
 * The string is returned in the LOWORD and a BOOL indicating if it points
 * to a directory is returned in the HIWORD.
 *
 * NOTE: The caller must free the returned pointer!
 */

DWORD NEAR PASCAL SearchGetSelection(HWND hwndLB, BOOL bMostRecent)
{
  register PSTR p;
  PSTR		pT;
  register WORD i;
  WORD		iMac;
  WORD		cch = 1;
  BOOL		bDir;
  HANDLE hMem;
  LPDTASEARCH lpDTA;
  char szTemp[MAXPATHLEN];

#ifdef LFN
  BOOL bLFNTest;

  if (bLFNTest = (bMostRecent == 2))
    {
      bMostRecent = FALSE;
    }
  else
#endif
    {
      p = (PSTR)LocalAlloc(LPTR, 1);
    }

  if (bMostRecent == 3)
      bMostRecent = 0;

  bDir = TRUE;

  iMac = (WORD)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

  hMem = GetWindowWord(GetParent(hwndLB), GWW_HDTASEARCH);

  lpDTA = (LPDTASEARCH)GlobalLock(hMem);

  for (i=0; i < iMac; i++)
    {
      if (!(BOOL)SendMessage(hwndLB, LB_GETSEL, i, 0L))
	  continue;

      cch += (WORD)SendMessage(hwndLB, LB_GETTEXT, i, (DWORD)(LPSTR)szTemp);
      cch++;

#ifdef LFN
      if (bLFNTest)
	{
	  if (IsLFN(szTemp))
	      return TRUE;
	}
      else
#endif
	{
	  pT = (PSTR)LocalReAlloc((HANDLE)p, cch, LMEM_MOVEABLE | LMEM_ZEROINIT);
	  if (!pT)
	      goto SGSExit;
	  p = pT;
	  lstrcat(p, szTemp);

	  bDir = lpDTA[(int)SendMessage(hwndLB, LB_GETITEMDATA, i, 0L)].Attrib & ATTR_DIR;

	  if (bMostRecent)
	      break;

	  lstrcat(p, szBlank);
	}
    }
SGSExit:
  GlobalUnlock(hMem);

#ifdef LFN
  if (bLFNTest)
      return FALSE;
#endif

  return(MAKELONG(p, bDir));
}


void NEAR PASCAL CreateLine(WORD wLineFormat, PSTR szFile, LPDTASEARCH lpDTA, PSTR szBuffer)
{
  PSTR pch;
  BYTE chAttribute;

  pch = szBuffer;

  chAttribute = lpDTA->Attrib;

  /* Copy the file name. */
  lstrcpy(pch, szFile);
  pch += lstrlen(pch);

  *pch = NULL;

  /* Should we show the size? */
  if (wLineFormat & VIEW_SIZE)
    {
      *pch++ = TABCHAR;
      if (!(chAttribute & ATTR_DIR))
	    pch += PutSize(lpDTA->Length, pch);
      else
        *pch = NULL;
    }

  /* Should we show the date? */
  if (wLineFormat & VIEW_DATE)
    {
      *pch++ = TABCHAR;
      pch += PutDate(lpDTA->Date, pch);
    }

  /* Should we show the time? */
  if (wLineFormat & VIEW_TIME)
    {
      *pch++ = TABCHAR;
      pch += PutTime(lpDTA->Time, pch);
    }

  /* Should we show the attributes? */
  if (wLineFormat & VIEW_FLAGS)
    {
      *pch++ = TABCHAR;
      pch += PutAttributes((WORD)chAttribute, pch);
    }
}


// the window text looks like "Search Window: C:\FOO\BAR\*.*"

void NEAR PASCAL GetSearchPath(HWND hWnd, PSTR pszPath)
{
	PSTR p;

	char szTemp[MAXPATHLEN+32];

	// the search window doesn't have a current directory
	GetWindowText(hWnd, szTemp, sizeof(szTemp));

	// the window text looks like "Search Window: C:\FOO\BAR\*.*"
	p = szTemp;
	while (*p && *p != ':')	// find the :
#ifdef DBCS
		p = AnsiNext(p);
#else
		++p;
#endif

	p += 2;			// skip the ": "

	lstrcpy(pszPath, p);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  UpdateSearchStatus() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL UpdateSearchStatus(HWND hwndLB)
{
	int nCount;

	nCount = (WORD)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);
	if (LoadString(hAppInstance, IDS_SEARCHMSG, szMessage, sizeof(szMessage)))
		wsprintf(szStatusTree, szMessage, nCount);
	szStatusDir[0] = '\0';
	InvalidateRect(hwndFrame, NULL, FALSE);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SearchWndProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL SearchWndProc(register HWND hWnd, WORD wMsg, WORD wParam, LONG lParam)
{
  int  iRet;
  int  iSel;
  HWND hwndLB;
  char szTemp[MAXPATHLEN + 32];
  char szPath[MAXPATHLEN];

  STKCHK();

  hwndLB = GetDlgItem(hWnd, IDCW_LISTBOX);

  switch (wMsg)
    {
      case FS_GETDRIVE:
	  // Returns the letter of the corresponding directory

	  SendMessage(hWnd, FS_GETDIRECTORY, sizeof(szPath), (DWORD)(LPSTR)szPath);
	  return szPath[0];	// first character

      case FS_GETDIRECTORY:

      	  GetSearchPath(hWnd, szPath);

	  StripFilespec(szPath);       	// remove the filespec
	  AddBackslash(szPath);		// to be the same as DirWndProc
	  lstrcpy((LPSTR)lParam, szPath);
	  break;

      case FS_GETFILESPEC:

	  // the search window doesn't have a current directory
	  GetSearchPath(hWnd, szPath);
	  StripPath(szPath);			// remove the path (leave the filespec)
	  lstrcpy((LPSTR)lParam, szPath);
	  break;

      case FS_SETSELECTION:
      	  // wParam is the select(TRUE)/unselect(FALSE) param
	  // LOWORD(lParam) is the filespec to match against

	  SendMessage(hwndLB, WM_SETREDRAW, FALSE, 0L);
	  DSSetSelection(hwndLB, wParam, (PSTR)lParam, TRUE);
	  SendMessage(hwndLB, WM_SETREDRAW, TRUE, 0L);
	  InvalidateRect(hwndLB, NULL, TRUE);
	  break;

        case FS_GETSELECTION:
        return SearchGetSelection(hwndLB, wParam);
        break;

        case WM_MDIACTIVATE:
        if (wParam)
        {
            UpdateSearchStatus(hwndLB);

            // if we are dirty, ask if we should update

            UpdateIfDirty(hWnd);
        }
        break;

      case WM_FILESYSCHANGE:
	  SetWindowWord(hWnd, GWW_FSCFLAG, TRUE);	// I need updating

	  // if the search window is not active or FSCs are disabled
	  // don't prompt now, wait till we get the end FSC or are
	  // activated (above in WM_MDIACTIVATE)
	  if (cDisableFSC ||
	      (GetActiveWindow() != hwndFrame) || 
	      (hWnd != (HWND)SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L)))
	      break;

	  PostMessage(hWnd, FS_CHANGEDISPLAY, CD_SEARCHUPDATE, 0L);
	  break;

      case FS_CHANGEDISPLAY:

        SetWindowWord(hWnd, GWW_FSCFLAG, FALSE);	// I am clean

        if (wParam == CD_VIEW)
        {
            wNewView = GetWindowWord(hWnd, GWW_VIEW);
            SearchUpdateMaxExt(hwndLB); // in case font changed, update maxExt
            FixTabsAndThings(hwndLB,(WORD *)GetWindowWord(hWnd, GWW_TABARRAYSEARCH), 
                maxExt + dxText,wNewView);
            InvalidateRect(hwndLB, NULL, TRUE);
        }
        else {
        if (wParam == CD_SEARCHUPDATE) {
	        LoadString(hAppInstance, IDS_SEARCHTITLE, szTitle, sizeof(szTitle));
	        LoadString(hAppInstance, IDS_SEARCHREFRESH, szMessage, sizeof(szMessage));
	        if (MessageBox(hWnd, szMessage, szTitle, MB_YESNO | MB_ICONQUESTION) != IDYES)
	            break;
        }

        // is this a refresh?

        if (!lParam) {
	        GetSearchPath(hWnd, szPath);
        } else {
	        lstrcpy(szPath, (LPSTR)lParam);	// explicit re-search
        }

        LoadString(hAppInstance, IDS_SEARCHTITLE, szMessage, 32);
        lstrcat(szMessage, szPath);
        SetWindowText(hWnd, szMessage);

        SendMessage(hwndLB, WM_SETREDRAW, FALSE, 0L);
        SendMessage(hwndLB, LB_RESETCONTENT, 0, 0L);

        iRet = FillSearchLB(hwndLB, szPath, bSearchSubs);

        FixTabsAndThings(hwndLB,(WORD *)GetWindowWord(hWnd, GWW_TABARRAYSEARCH), 
                maxExt + dxText,wNewView);

        SendMessage(hwndLB, WM_SETREDRAW, TRUE, 0L);
        InvalidateRect(hwndLB, NULL, TRUE);
        if (iRet == 0) {
	        LoadString(hAppInstance, IDS_SEARCHTITLE, szTitle, sizeof(szTitle));
	        LoadString(hAppInstance, IDS_SEARCHNOMATCHES, szMessage, sizeof(szMessage));
	        MessageBox(hwndFrame, szMessage, szTitle, MB_OK | MB_ICONINFORMATION);

	        ShowWindow(hWnd, SW_HIDE);
	        PostMessage(hWnd, WM_CLOSE, 0, 0L);
	        return FALSE;
        }
        else
        {
            UpdateSearchStatus(hwndLB);
        }
        }

        if (GetFocus() != hwndLB)
	        return(iRet);

	  /*** FALL THRU ***/

      case WM_SETFOCUS:
	  SetFocus(hwndLB);
      UpdateIfDirty(hWnd);
	  return SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

      case WM_CLOSE:
	  hwndSearch = NULL;
	  goto DefChildProc;

      case WM_COMMAND:
	  /* Was this a double-click? */
	  if (HIWORD(lParam) == LBN_DBLCLK)
	      SendMessage(hwndFrame, WM_COMMAND, IDM_OPEN, 0L);
	  else if (HIWORD(lParam) == LBN_SELCHANGE) {
	      int i;
	      for (i = 0; i < iNumExtensions; i++) {
	           (extensions[i].ExtProc)(hwndFrame, FMEVENT_SELCHANGE, 0L);
	      }
	  }
	  break;

        case WM_DESTROY:
        {
            HANDLE hMem;

            if (hMem = GetWindowWord(hWnd, GWW_HDTASEARCH))
                GlobalFree(hMem);

            if (hMem = GetWindowWord(hWnd, GWW_TABARRAYSEARCH))
	            LocalFree(hMem);
        }
        break;

      case WM_CREATE:
	{
	  // globals used:
	  //    szSearch	path to start search at
	  //	bSearchSubs	tells us to do a recursive search

	  RECT	    rc;
      WORD      *pwTabs;

	  #define lpcs ((LPCREATESTRUCT)lParam)
	  #define lpmdics ((LPMDICREATESTRUCT)(lpcs->lpCreateParams))

	  GetClientRect(hWnd, &rc);
	  hwndLB = CreateWindowEx(NULL, szListbox, NULL,
				WS_CHILD | WS_BORDER | LBS_SORT | LBS_NOTIFY | 
				LBS_OWNERDRAWFIXED | LBS_EXTENDEDSEL |
				LBS_NOINTEGRALHEIGHT | LBS_WANTKEYBOARDINPUT | 
				LBS_HASSTRINGS | WS_VSCROLL | WS_HSCROLL | WS_VISIBLE,
				-1, -1, rc.right+2, rc.bottom+2,
				hWnd, IDCW_LISTBOX,
				hAppInstance, NULL);

	  if (!hwndLB)
	      return -1L;

        if ((pwTabs = (WORD *)LocalAlloc(LPTR,sizeof(WORD) * 4)) == NULL)
	        return -1L;

        hwndSearch = hWnd;
        SetWindowWord(hWnd, GWW_TYPE,   TYPE_SEARCH);
        SetWindowWord(hWnd, GWW_VIEW,   wNewView);
        SetWindowWord(hWnd, GWW_SORT,   IDD_NAME);
        SetWindowWord(hWnd, GWW_ATTRIBS,ATTR_DEFAULT);
        SetWindowWord(hWnd, GWW_FSCFLAG,   FALSE);
        SetWindowWord(hWnd, GWW_HDTASEARCH, NULL);
        SetWindowWord(hWnd, GWW_TABARRAYSEARCH, (WORD)pwTabs);
        SetWindowWord(hWnd, GWW_LASTFOCUSSEARCH, hwndLB);

	  // Fill the listbox
	  if (!FillSearchLB(hwndLB, szSearch, bSearchSubs)) {
	      LoadString(hAppInstance, IDS_SEARCHTITLE, szTitle, sizeof(szTitle));
	      LoadString(hAppInstance, IDS_SEARCHNOMATCHES, szMessage, sizeof(szMessage));
	      MessageBox(hwndFrame, szMessage, szTitle, MB_OK | MB_ICONINFORMATION);
	      hwndSearch = NULL;
	      return -1L;
	  } else {
            FixTabsAndThings(hwndLB,pwTabs, maxExt + dxText,wNewView);

	      SendMessage(hwndLB, WM_SETFONT, hFont, 0L);

	      ShowWindow(hwndSearch, SW_SHOWNORMAL);
	  }

	  break;
	}

      case WM_DRAGLOOP:
	  /* WM_DRAGLOOP is sent to the source window as the object is moved.
	   *
	   *	wParam: TRUE if the object is currently over a droppable sink
	   *	lParam: LPDROPSTRUCT
	   */

	  /* DRAGLOOP is used to turn the source bitmaps on/off as we drag. */

	  DSDragLoop(hwndLB, wParam, (LPDROPSTRUCT)lParam, TRUE);
	  break;

      case WM_DRAGSELECT:
	  /* WM_DRAGSELECT is sent to a sink whenever an new object is dragged
	   * inside of it.
	   *
	   *	wParam: TRUE if the sink is being entered, FALSE if it's being
	   *		exited.
	   *	lParam: LPDROPSTRUCT
	   */

	  /* DRAGSELECT is used to turn our selection rectangle on or off. */
	  #define lpds ((LPDROPSTRUCT)lParam)

	  iSelHilite = LOWORD(lpds->dwControlData);
	  DSRectItem(hwndLB, iSelHilite, (BOOL)wParam, TRUE);
	  break;

      case WM_DRAGMOVE:
	  /* WM_DRAGMOVE is sent to a sink as the object is being dragged
	   * within it.
	   *
	   *	wParam: Unused
	   *	lParam: LPDROPSTRUCT
	   */

	  /* DRAGMOVE is used to move our selection rectangle among sub-items. */

	  #define lpds ((LPDROPSTRUCT)lParam)

	  /* Get the subitem we are over. */
	  iSel = LOWORD(lpds->dwControlData);

	  /* Is it a new one? */
	  if (iSel == iSelHilite)
	      break;

	  /* Yup, un-select the old item. */
	  DSRectItem(hwndLB, iSelHilite, FALSE, TRUE);

	  /* Select the new one. */
	  iSelHilite = iSel;
	  DSRectItem(hwndLB, iSel, TRUE, TRUE);
	  break;

      case WM_DRAWITEM:
	{
	  LPDRAWITEMSTRUCT	lpLBItem;
	  HANDLE hMem;
	  LPDTASEARCH lpDTA;

	  lpLBItem = (LPDRAWITEMSTRUCT)lParam;
	  iSel = lpLBItem->itemID;

	  if (iSel < 0)
	  	break;

	  SendMessage(hwndLB, LB_GETTEXT, iSel, (DWORD)(LPSTR)szPath);

	  hMem = GetWindowWord(hWnd, GWW_HDTASEARCH);
	  lpDTA = (LPDTASEARCH)GlobalLock(hMem);

	  iSel = (int)SendMessage(hwndLB, LB_GETITEMDATA, iSel, 0L);
	  CreateLine(GetWindowWord(hWnd, GWW_VIEW), szPath, &(lpDTA[iSel]), szTemp);
	  DrawItem(lpLBItem, szTemp, lpDTA[iSel].Attrib, -1, TRUE, 
            (WORD *)GetWindowWord(hWnd,GWW_TABARRAYSEARCH));
	  GlobalUnlock(hMem);

	  break;
	}

      case WM_DROPOBJECT:
	{
	  PSTR	    pFrom;
	  WORD	    ret;
	  WORD	    iSelSink;
	  HANDLE hMem;
	  LPDTASEARCH lpDTA;
	  WORD attrib;

	  /* WM_DROPOBJECT is sent to a sink when the user releases an
	   * acceptable object over it
	   *
	   *	wParam: TRUE if over the non-client area, FALSE if over the
	   *		client area.
	   *	lParam: LPDROPSTRUCT
	   */

	  #define lpds ((LPDROPSTRUCT)lParam)

	  iSelSink = LOWORD(lpds->dwControlData);

	  /* Are we dropping onto ourselves? (i.e. a selected item in the
	   * source listbox OR an unused area of the source listbox)  If
	   * so, don't do anything.
	   */
	  if (hWnd == lpds->hwndSource)
	    {
	      if ((iSelSink == 0xFFFF) || (SendMessage(hwndLB, LB_GETSEL, iSelSink, 0L)))
		  return TRUE;
	    }

	  /* Are we dropping on a unused portion of the listbox? */
	  if (iSelSink == 0xFFFF)
	      return TRUE;

	  /* Get the sink's filename. */
	  SendMessage(hwndLB, LB_GETTEXT, iSelSink, (DWORD)(LPSTR)szPath);

	  hMem = GetWindowWord(hWnd, GWW_HDTASEARCH);
	  lpDTA = (LPDTASEARCH)GlobalLock(hMem);
	  attrib = lpDTA[(int)SendMessage(hwndLB, LB_GETITEMDATA, iSelSink, 0L)].Attrib;
	  GlobalUnlock(hMem);

	  /* Are we dropping on a subdirectory? */
	  if (attrib & ATTR_DIR)
	      goto DirMoveCopy;

	  /* Are we not dropping on a Program file? */
	  if (!IsProgram(szPath))
	      return TRUE;

	  if (lpds->wFmt == DOF_DIRECTORY)
	    {
	      goto DODone;
	    }

	  /* We're dropping a file onto a program.
	   * Exec the program using the source file as the parameter.
	   */

	  /* Should we confirm it first? */
	  if (bConfirmMouse)
	    {
	      LoadString(hAppInstance, IDS_MOUSECONFIRM, szTitle, MAXTITLELEN);
	      LoadString(hAppInstance, IDS_EXECMOUSECONFIRM, szTemp, sizeof(szTemp));

	      wsprintf(szMessage, szTemp, (LPSTR)szPath, (LPSTR)(PSTR)LOWORD(lpds->dwData));
	      if (MessageBox(hwndFrame, szMessage, szTitle, MB_YESNO | MB_ICONEXCLAMATION) == IDNO)
		  goto DODone;
	    }


	  /* If we dragged from a Dir Window, add path information. */
	  if (lpds->hwndSource == hWnd)
	      szTemp[0] = NULL;
	  else
	      SendMessage(lpds->hwndSource, FS_GETDIRECTORY, sizeof(szTemp), (DWORD)(LPSTR)szTemp);

	  lstrcat(szTemp, (PSTR)LOWORD(lpds->dwData));
	  // put a "." extension on if none found
	  if (*GetExtension(szTemp) == 0)
	       lstrcat(szTemp, ".");
	  FixAnsiPathForDos(szTemp);

	  FixAnsiPathForDos(szPath);
	  ret = ExecProgram(szPath,szTemp,NULL,FALSE);
	  if (ret)
	      MyMessageBox(hwndFrame, IDS_EXECERRTITLE, ret, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
DODone:
	  DSRectItem(hwndLB, iSelHilite, FALSE, TRUE);
	  return TRUE;

DirMoveCopy:
	  pFrom = (PSTR)LOWORD(lpds->dwData);

	  AddBackslash(szPath);		// add filespec filter
	  lstrcat(szPath, szStarDotStar);

	  DMMoveCopyHelper(pFrom, szPath, fShowSourceBitmaps);

	  DSRectItem(hwndLB, iSelHilite, FALSE, TRUE);
	  return TRUE;
	}

      case WM_LBTRACKPOINT:
	  return(DSTrackPoint(hWnd, hwndLB, wParam, lParam, TRUE));

      case WM_MEASUREITEM:
	{
	  #define pLBMItem ((LPMEASUREITEMSTRUCT)lParam)

	  pLBMItem->itemHeight = dyFileName;
	  break;
	}

      case WM_QUERYDROPOBJECT:
	  /* Ensure that we are dropping on the client area of the listbox. */
	  #define lpds ((LPDROPSTRUCT)lParam)

	  /* Ensure that we can accept the format. */
	  switch (lpds->wFmt)
	    {
	      case DOF_EXECUTABLE:
	      case DOF_DIRECTORY:
	      case DOF_DOCUMENT:
	      case DOF_MULTIPLE:
		  if (lpds->hwndSink == hWnd)
		      lpds->dwControlData = -1L;
		  return TRUE;
	    }
	  return FALSE;

      case WM_SIZE:
	  if (wParam != SIZEICONIC)
	    {
	      MoveWindow(GetDlgItem(hWnd, IDCW_LISTBOX),
			 -1, -1,
			 LOWORD(lParam)+2,
			 HIWORD(lParam)+2,
			 TRUE);
	    }
	  /*** FALL THRU ***/

      default:
DefChildProc:
	  return(DefMDIChildProc(hWnd, wMsg, wParam, lParam));
    }
  return(0L);
}

void NEAR PASCAL UpdateIfDirty(HWND hWnd)
{
    if (GetWindowWord(hWnd, GWW_FSCFLAG))
    {
	    PostMessage(hWnd, FS_CHANGEDISPLAY, CD_SEARCHUPDATE, 0L);
        SetWindowWord(hWnd, GWW_FSCFLAG, FALSE);	// I am clean
    }
}

void NEAR PASCAL SearchUpdateMaxExt(HWND hwndLB)
/* 
    Set maxExt, the # of pels in pathname.  hFont must be set for hwndLB
    prior to calling.
*/
{
    register WORD i;
    WORD		iMac;
    char szTemp[MAXPATHLEN+70];
    HDC hdc;
    HFONT hOld = NULL;

    maxExt = 0;

    if ((iMac = (WORD)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L)) <= 0)
        return;

    hdc = GetDC(hwndLB);
    hOld = SelectObject(hdc, hFont);

    for (i = iMac; i--; )
    {
        char *p = szTemp;

        SendMessage(hwndLB, LB_GETTEXT, i, (DWORD)(LPSTR)szTemp);

        /* get length of path */
        while (*p && (*p != '\t')) 
            ++p;

	    maxExt = max(maxExt, (int)GetTextExtent(hdc, szTemp, p - szTemp));
    }

    if (hOld)
	    SelectObject(hdc, hOld);
    ReleaseDC(hwndLB, hdc);
}

