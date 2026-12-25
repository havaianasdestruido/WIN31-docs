/****************************************************************************/
/*									    */
/*  WFDIR.C -								    */
/*									    */
/*	Windows File System Directory Window Proc Routines		    */
/*									    */
/****************************************************************************/

#include "winfile.h"
#include "winnet.h"
#include "lfn.h"
#include "wfcopy.h"

#define MAXDIGITSINSIZE 8

#define DATEMASK	0x001F
#define MONTHMASK	0x01E0
#define MINUTEMASK	0x07E0
#define SECONDSMASK	0x001F

#define DATESEPERATOR	'-'
#define TIMESEPERATOR	':'

char	szAttr[]	= "RHSA";
int	iLastSel = -1;

LONG FAR PASCAL DirWndProc(register HWND hWnd, WORD wMsg, WORD wParam, LONG lParam);

DWORD NEAR PASCAL DirGetSelection(HWND hwndDir, HWND hwndLB, int iSelType);
void NEAR PASCAL DirGetAnchorFocus(register HWND hwndLB, HANDLE hDTA, PSTR szAnchor, PSTR szCaret, PSTR szTopIndex, BOOL bScrollFocus);
void NEAR PASCAL FillDirList(HWND hWnd, HANDLE hDirEntries);
void NEAR PASCAL DrawItemFast(HWND hWnd, LPDRAWITEMSTRUCT lpLBItem, LPDTASTUFF lpDTA, BOOL bHasFocus);
int NEAR PASCAL GetPict(char ch, PSTR szStr);
int NEAR PASCAL DirFindIndex(HWND hwndLB, HANDLE hDTA, PSTR szFile);
int NEAR PASCAL CompareDTA(register WORD item1, WORD item2, WORD wSort, HANDLE hDTA);
void NEAR PASCAL CreateLBLine(register WORD wLineFormat, LPDTASTUFF lpDTA, PSTR szBuffer);
HANDLE NEAR PASCAL CreateDTABlock(HWND hWnd, PSTR pPath, WORD wAttribs, BOOL bAllowAbort, BOOL bDontSteal);
BOOL NEAR PASCAL SetSelection(HWND hwndLB, HANDLE hDTA, PSTR pSel);
int NEAR PASCAL CreateDate(WORD FAR *wValArray, PSTR szOutStr);
int NEAR PASCAL CreateTime(WORD FAR * wValArray, PSTR szOutStr);
void NEAR PASCAL GetDirStatus(HWND hWnd, PSTR szMsg1, PSTR szMsg2);
int NEAR PASCAL GetMaxExtent(HWND hwndLB, HANDLE hDTA);
BOOL NEAR PASCAL CheckEarlyAbort(void);
BOOL NEAR PASCAL SetDirFocus(HWND hwndDir);

void far pascal CheckEscapes(PSTR);




/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawItemFast() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL DrawItemFast(HWND hWnd, LPDRAWITEMSTRUCT lpLBItem, LPDTASTUFF lpDTA, BOOL bHasFocus)
{   
  int x, y, i;
  HDC hDC;
  BOOL bDrawSelected;
  HWND hwndLB;
  RECT rc;
  HBRUSH hbr;
  char szBuf[MAXFILENAMELEN+2];

  hDC = lpLBItem->hDC;
  hwndLB = lpLBItem->hwndItem;

  bDrawSelected = (lpLBItem->itemState & ODS_SELECTED);

  // set colors up for text and focus rect (it is a mono brush)

  if (bHasFocus && bDrawSelected) {
      SetTextColor(hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
      SetBkColor(hDC, GetSysColor(COLOR_HIGHLIGHT));
  } else {
      SetTextColor(hDC, GetSysColor(COLOR_WINDOWTEXT));
      SetBkColor(hDC, GetSysColor(COLOR_WINDOW));
  }

  if (lpLBItem->itemAction == ODA_FOCUS)
      goto FocusOnly;

  /* Draw the black/white background. */

  x = lpLBItem->rcItem.left + 1;
  y = lpLBItem->rcItem.top + (dyFileName/2);


  lstrcpy(szBuf, lpDTA->szName);
  if ((wTextAttribs & TA_LOWERCASE) && !(lpDTA->Attrib & ATTR_LFN))
      AnsiLower(szBuf);

  ExtTextOut(hDC, x + dxFolder + dyBorderx2 + dyBorder, y-(dyText/2), ETO_OPAQUE, &lpLBItem->rcItem, szBuf, lstrlen(szBuf), NULL);

  if (fShowSourceBitmaps || (hwndDragging != hwndLB) || !bDrawSelected) {

	i = lpDTA->iBitmap;

	BitBlt(hDC, x + dyBorderx2, y-(dyFolder/2), dxFolder, dyFolder, hdcMem, 
		i * dxFolder, (bHasFocus && bDrawSelected) ? dyFolder : 0, SRCCOPY);
  }

  if (lpLBItem->itemState & ODS_FOCUS)
FocusOnly:
      DrawFocusRect(hDC, &lpLBItem->rcItem);	// toggles focus (XOR)

  /* Restore the normal drawing colors. */
  if (bDrawSelected && !bHasFocus) {

	 if (hbr = CreateSolidBrush(GetSysColor(COLOR_HIGHLIGHT))) {
	 	      rc = lpLBItem->rcItem;
	       rc.left += dyBorder;
	       rc.right -= dyBorder;

	       if (lpLBItem->itemID > 0 &&
	           (BOOL)SendMessage(hwndLB, LB_GETSEL, lpLBItem->itemID - 1, 0L))
	       	  rc.top -= dyBorder;

	       FrameRect(hDC, &rc, hbr);
	       DeleteObject(hbr);
	 }
  }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  FillDirList() -							    */
/*									    */
/* HANDLE	hDirEntries;			 Array of directory entries */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL FillDirList(HWND hWnd, HANDLE hDTA)
{
  register WORD count;
  LPDTASTUFF	lpDTA;

  if (!hDTA)
    {
      SendMessage(hWnd, LB_ADDSTRING, 0, 0L);	// tolken for no items
      return;
    }

  lpDTA = (LPDTASTUFF)GlobalLock(hDTA);
  count = (WORD)lpDTA->Length;

  if (count == 0) {
	SendMessage(hWnd, LB_ADDSTRING, 0, 0L);	// tolken for no items
  } else {

  	while (count > 0) {
  		// advance to next
		lpDTA = GETDTAPTR(lpDTA, lpDTA->wSize);
		// USER sorts on insert
		SendMessage(hWnd, LB_ADDSTRING, 0, (LONG)LOWORD(lpDTA));	
		count--;
  	}
  }

  GlobalUnlock(hDTA);
}



BOOL NEAR PASCAL CheckEarlyAbort()
{
	MSG msg;

	if (PeekMessage(&msg, NULL, WM_KEYDOWN, WM_KEYDOWN, PM_NOREMOVE | PM_NOYIELD)) {

		if (msg.wParam == VK_UP ||
		    msg.wParam == VK_DOWN) {
			return TRUE;
		}
	}
	return FALSE;
}



HANDLE NEAR PASCAL CopyDTABlock(HANDLE hDTASrc)
{
	LPDTASTUFF lpDTASrc, lpDTADst;
	HANDLE hDTADst;
	DWORD dwSize;

	lpDTASrc = (LPDTASTUFF)GlobalLock(hDTASrc);

	dwSize = GlobalSize(hDTASrc);

	if (hDTADst = GlobalAlloc(GHND, dwSize)) {

		lpDTADst = (LPDTASTUFF)GlobalLock(hDTADst);

		lmemcpy(lpDTADst, lpDTASrc, (WORD)dwSize);

		GlobalUnlock(hDTASrc);
		GlobalUnlock(hDTADst);

		return hDTADst;

	} else {
		GlobalUnlock(hDTASrc);
		return NULL;
	}
}


HANDLE NEAR PASCAL StealDTABlock(HWND hWnd, PSTR pPath, WORD wAttribs)
{
	HWND hwnd;
	HWND hwndDir;
	HANDLE hDTA;
	char szPath[MAXPATHLEN];

	for (hwnd = GetWindow(hwndMDIClient, GW_CHILD); hwnd;
	     hwnd = GetWindow(hwnd, GW_HWNDNEXT)) {

	     if ((hwndDir = HasDirWindow(hwnd)) && (hwndDir != hWnd)) {

			GetMDIWindowText(hwnd, szPath, sizeof(szPath));

			if ((wAttribs == GetWindowWord(hwnd, GWW_ATTRIBS)) &&
			    !lstrcmpi(pPath, szPath) &&
			    (hDTA = GetWindowWord(hwndDir, GWW_HDTA)))
				return CopyDTABlock(hDTA);
	     }
	}

	return NULL;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateDTABlock() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Builds a global memory block full of DTAs for the path 'pPath'.	    */

/* Returns:
 *	An unlocked global memory handle to DTA block with first DTA
 *	Length field indicating the number of DTA blocks that follow
 *
 * This builds a global memory block that has DTA entries for all
 * of the files with wAttributes in pPath.  The first DTA entry's
 * Length field indicates the number of actual DTA areas found
 */

HANDLE NEAR PASCAL CreateDTABlock(HWND hWnd, PSTR pPath, WORD wAttribs, BOOL bAllowAbort, BOOL bDontSteal)
{
	register PSTR pName;
	WORD wPathLen;
	BOOL bDoc, bProgram;
	DWORD dwCurrentSize, dwBlockSize;
	WORD wSize, wLastSize;
	LFNDTA DTA;
	HANDLE hMem;
	LPDTASTUFF lpDTA, lpStart;
	char szPathOEM[MAXPATHLEN];
	BYTE iBitmap;
	WORD wDrive;

	LPSTR lpTemp;
	BOOL bChangedDir = FALSE;
	HWND hwndTree;
	WORD wFF;
#if 0
	DWORD dwStartTime;
#endif

#if 0
	dwStartTime = GetTickCount();
#endif

	#define BLOCK_SIZE_GRANULARITY	512	// must be larger than DTASTUFF

	// get the drive index assuming path is
	// fully qualified...
	wDrive = (*pPath - 'A') & 31;

	if (bAllowAbort && CheckEarlyAbort())
		return 0xFFFF;

	if (!bDontSteal && (hMem = StealDTABlock(hWnd, pPath, wAttribs)))
		return hMem;

	dwBlockSize = BLOCK_SIZE_GRANULARITY;

#ifdef DEBUG
	if (GetAsyncKeyState(VK_F12) & 0x8000)
	    hMem = NULL;
	else
#endif
	    hMem = GlobalAlloc(GHND, (DWORD)dwBlockSize);
	if (!hMem)
		return NULL;
	lpDTA = lpStart = (LPDTASTUFF)GlobalLock(hMem);

	lpStart->Length = 0;
	wLastSize = sizeof(DTASTUFF) - 1;
	lpStart->wSize = wLastSize;
	dwCurrentSize = (DWORD)wLastSize;

CDBTryAgain:
	lstrcpy(szPathOEM, pPath);

	FixAnsiPathForDos(szPathOEM);

	if (!IsTheDiskReallyThere(hWnd, pPath, FUNC_EXPAND))
		goto CDBDiskGone;

	/* break out of this loop if we were returned something
	 * other than PATHNOTFOUND
	 */
	if ((wFF=WFFindFirst(&DTA, szPathOEM, wAttribs & ATTR_ALL))
	      == DE_PATHNOTFOUND)
	  {
	    /* If the path is not found, but the disk is there, then go to
	     * the root and try again; if already at the root, then exit
	     */
	    if (!(lpTemp=StrRChr(pPath, NULL, '\\')))
		goto CDBDiskGone;
	    if (lpTemp - (LPSTR)pPath <= 2)
		goto CDBDiskGone;

	    if (hwndTree=HasTreeWindow(GetParent(hWnd)))
	      {
		/* If we changed dirs, and there is a tree window, set the
		 * dir to the root and collapse it
		 * Note that lpTemp-pPath>2, pPath[3] is not in the file spec
		 */
		pPath[3] = '\0';
		SendMessage(hwndTree, TC_SETDIRECTORY, 0, (LONG)(LPSTR)pPath);
		SendMessage(hwndTree, TC_COLLAPSELEVEL, 0, 0L);
	      }

	    lstrcpy(pPath+3, lpTemp+1);

	    goto CDBTryAgain;
	  }

	// Find length of directory and trailing backslash.
	if (!(lpTemp=StrRChr(szPathOEM, NULL, '\\')))
	    goto CDBDiskGone;
	wPathLen = lpTemp - (LPSTR)szPathOEM;

	// Always show .. if this is not the root directory.
	if (wPathLen > 3)
	{
		// Add a DTA to the list.
		// Note that this is the first entry, so we forego the
		// usual realloc code.
		//
		wSize = sizeof(DTASTUFF);
		lpStart->Length++;
		dwCurrentSize += wSize;
		lpDTA = GETDTAPTR(lpDTA, wLastSize);
		wLastSize = wSize;

		// Fill the new DTA with a fudged ".." entry.
		lpDTA->wSize = wSize;
		lpDTA->Attrib = ATTR_DIR | ATTR_PARENT;
		lpDTA->Time = 0;
		lpDTA->Date = 0;
		lpDTA->Length = 0L;
		lpDTA->iBitmap = BM_IND_DIRUP;
		lpDTA->szName[0] = '\0';
	}

	if (wFF)
	  {
#if 0
	    // Try again if the disk is available
	    if (!IsTheDiskReallyThere(hWnd, pPath, FUNC_EXPAND) ||
		  WFFindFirst(&DTA, szPathOEM, wAttribs & ATTR_ALL))
#endif
		goto CDBDone;
	  }

	while (TRUE) {

		pName = DTA.szName;
		OemToAnsi(pName, pName);

		// be safe, zero unused DOS dta bits

		DTA.Attrib &= ATTR_USED;	

		// filter unwanted stuff here based on current view settings

		if (!(DTA.Attrib & ATTR_DIR)) {

			bProgram = IsProgram(pName);
			bDoc	 = IsDocument(pName);

			// filter programs and documents

			if (!(wAttribs & ATTR_PROGRAMS) && bProgram)
				goto CDBCont;
			if (!(wAttribs & ATTR_DOCS) && bDoc)
				goto CDBCont;
			if (!(wAttribs & ATTR_OTHER) && !(bProgram || bDoc))
				goto CDBCont;
		} 

		// figure out the bitmap type here

		if (DTA.Attrib & ATTR_DIR) {

			// ignore the "." and ".." directories

			if (pName[0] == '.')
				goto CDBCont;

			// Check to see if we are looking at a 
			// directory that is longer than 66 chars.
			// The problem is DOS won't allow a CHDIR 
			// to one of these  directories. thus other 
			// code in Winfile that sets the current 
			// directory before doing things will break.

			if (
#ifdef LFN
			    (GetNameType(pPath) == FILE_83_CI) &&
#endif
			    ((wPathLen + lstrlen(pName)) > MAXPATHLEN))
				goto CDBCont;

		  	iBitmap = BM_IND_CLOSE;

		} else if (DTA.Attrib & (ATTR_HIDDEN | ATTR_SYSTEM))
      			iBitmap = BM_IND_RO;
		else if (bProgram)
			iBitmap = BM_IND_APP;
		else if (bDoc)
        		iBitmap = BM_IND_DOC;
		else
        		iBitmap = BM_IND_FIL;

		// calc the size of this portion

		wSize = sizeof(DTASTUFF) + lstrlen(pName);

		if ((wSize + dwCurrentSize) > dwBlockSize) {
			// grow the block

			dwBlockSize += BLOCK_SIZE_GRANULARITY;

			GlobalUnlock(hMem);

			// detect > 64k case!
			// actually we could deal with this, but I
			// don't think this will ever be the case

			if (dwBlockSize > 65535L)
				goto CDBTooManyErr;

			if (!GlobalReAlloc(hMem, dwBlockSize, 0))
				goto CDBMemoryErr;

			lpStart = (LPDTASTUFF)GlobalLock(hMem);

			// in case this thing moved in real mode
			// reset this guys segment!

			lpDTA = (LPDTASTUFF)MAKELONG(LOWORD(lpDTA), HIWORD(lpStart));
		}

		lpStart->Length++;
		dwCurrentSize += wSize;

		// now it is safe to advance the pointer

		lpDTA = GETDTAPTR(lpDTA, wLastSize);
		wLastSize = wSize;

		lpDTA->wSize = wSize;
		lpDTA->Attrib = DTA.Attrib;
		lpDTA->Time = DTA.Time;
		lpDTA->Date = DTA.Date;
		lpDTA->Length = DTA.Length;
		lpDTA->iBitmap = iBitmap;

#ifdef LFN
		if (IsLFN(pName)) {
			lpDTA->Attrib |= ATTR_LFN;
		} 
#endif
		lstrcpy(lpDTA->szName, pName);

CDBCont:
		if (bAllowAbort && CheckEarlyAbort()) {
        		GlobalUnlock(hMem);
			GlobalFree(hMem);
			WFFindClose(&DTA);
			return 0xFFFF;
		}

		if (WFFindNext(&DTA)) {
      			break;
		}
	}

#if 0
	{
	char buf[80];
	wsprintf(buf, "msec to read dir = %ld\r\n", GetTickCount() - dwStartTime);
	OutputDebugString(buf);
	}
#endif

CDBDone:
        // NB Don't do a FindClose when the disks gone away.
	WFFindClose(&DTA);

CDBDiskGone:
	GlobalUnlock(hMem);
	return hMem;

CDBTooManyErr:
	WFFindClose(&DTA);
	MyMessageBox(hwndFrame, IDS_TOOMANYTITLE, IDS_OOMREADINGDIRMSG, MB_OK | MB_ICONEXCLAMATION);
	return hMem;

CDBMemoryErr:
	WFFindClose(&DTA);
	MyMessageBox(hwndFrame, IDS_OOMTITLE, IDS_OOMREADINGDIRMSG, MB_OK | MB_ICONEXCLAMATION);
	return hMem;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DirGetSelection() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Takes a Listbox and returns a string containing the names of the selected
 * files seperated by spaces.
 *
 * bSingle == 1 return only the first file
 * bSingle == 2 test for LFN files in the selection, doesn't return string
 * bSingle == 3	return fully qualified names
 *
 * returns:
 *	if (bSingle == 1)
 *		TRUE/FALSE if LFN is in the selection
 *	else
 *		LOWORD	near pointer to the list of names (ANSI strings)
 *			(must be freed by caller!)
 *		HIWORD	bool indicating directories are 
 *			contained in the selection
 *
 * NOTE: The caller must free the returned pointer!
 */

DWORD NEAR PASCAL DirGetSelection(HWND hwndDir, HWND hwndLB, int iSelType)
{
  PSTR p, pT;
  WORD i;
  WORD		cch;
  WORD		iMac;
  DWORD 	dwTemp;
  HANDLE	hMem;
  LPDTASTUFF	lpDTA;
  char		szFile[MAXPATHLEN];
  char		szPath[MAXPATHLEN];
  BOOL		bDir, bPropertyDialog;

#ifdef LFN
  BOOL		bLFNTest;

  if (bLFNTest = (iSelType == 2))
    {
      // determine if the directory it self is long...
      iSelType = FALSE;
      SendMessage(hwndDir, FS_GETDIRECTORY, sizeof(szPath), (DWORD)(LPSTR)szPath);
      StripBackslash(szPath);
      if (IsLFN(szPath))
	  return TRUE;
    }
#endif

  if (bPropertyDialog = (iSelType == 3))
    {
      iSelType = FALSE;
    }

  bDir = FALSE;

#ifdef LFN
  if (!bLFNTest)
#endif
    {
      cch = 1;
      p = (PSTR)LocalAlloc(LPTR, cch);
      if (!p)
      	return NULL;
      *p = NULL;
    }
#ifdef LFN
#ifdef DEBUG
      else
      	p = (PSTR)0xFFFF;	// force a GP fault with bogus p use below
#endif
#endif


  if (!(hMem = GetWindowWord(hwndDir, GWW_HDTA)))
      goto OopsNoDTA;
  lpDTA = (LPDTASTUFF)GlobalLock(hMem);

  iLastSel = -1;

  iMac = (WORD)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);
  for (i=0; i < iMac; i++) {

      if ((BOOL)SendMessage(hwndLB, LB_GETSEL, i, 0L)) {

	  if (iLastSel == -1)	// remember the first selection
	  	iLastSel = i;

	  /* Get the DTA index. */
	  SendMessage(hwndLB, LB_GETTEXT, i, (LONG)(LPSTR)&dwTemp);

	  lstrcpy(szFile, GETDTAPTR(lpDTA, dwTemp)->szName);

	  if (GETDTAPTR(lpDTA, dwTemp)->Attrib & ATTR_DIR) {  // is this a dir

	      SendMessage(hwndDir, FS_GETDIRECTORY, sizeof(szPath), (DWORD)(LPSTR)szPath);

	      if (GETDTAPTR(lpDTA, dwTemp)->Attrib & ATTR_PARENT) {	// parent dir?

		  // if we are getting a full selection don't
		  // return the parent ".." entry (avoid deleting
		  // and other nasty operations on the parent)

		  if (!iSelType)
		      continue;

		  StripBackslash(szPath);	// trim it down
		  StripFilespec(szPath);

	      } else {
		  lstrcat(szPath, szFile);	// fully qualified
	      }

	      lstrcpy(szFile, szPath);
	      bDir = TRUE;
	  }

	if (bPropertyDialog)
	    QualifyPath(szFile);

#ifdef LFN
	if (bLFNTest && GETDTAPTR(lpDTA,dwTemp)->Attrib & ATTR_LFN)
	  {
	    return TRUE;
	  }

	CheckEscapes(szFile);

	if (!bLFNTest)
#endif
	  {
	    cch += lstrlen(szFile) + 1;
	    pT = (PSTR)LocalReAlloc((HANDLE)p, cch, LMEM_MOVEABLE | LMEM_ZEROINIT);
	    if (!pT)
		goto GDSExit;
	    p = pT;
	    lstrcat(p, szFile);
	  }

	if (iSelType)
	    goto GDSExit;

#ifdef LFN
	if (!bLFNTest)
#endif
	  lstrcat(p, szBlank);
      }
  }

GDSExit:
  GlobalUnlock(hMem);

OopsNoDTA:
#ifdef LFN
  if (bLFNTest)
      return FALSE;
#endif

  return MAKELONG(p, bDir);
}



// compute the max extent of all the files in this DTA block
// and update the case to match (wTextAttribs & TA_LOWERCASE)

int NEAR PASCAL GetMaxExtent(HWND hwndLB, HANDLE hDTA)
{
	LPDTASTUFF lpDTA;
	HDC hdc;
	int nItems;
	int maxWidth = 0;
	HFONT hOld;
	char szPath[MAXPATHLEN];

	if (!hDTA)
	    goto OopsNoDTA;

	lpDTA = (LPDTASTUFF)GlobalLock(hDTA);
	nItems = (int)lpDTA->Length;

	hdc = GetDC(hwndLB);

	hOld = SelectObject(hdc, hFont);

	while (nItems-- > 0) {
		lpDTA = GETDTAPTR(lpDTA, lpDTA->wSize);

		lstrcpy(szPath, lpDTA->szName);

		// set the case of the file names here!
#ifdef LFN
		if (!(lpDTA->Attrib & ATTR_LFN)) {
#endif
			if (wTextAttribs & TA_LOWERCASE)
				AnsiLower(szPath);
			else
				AnsiUpper(szPath);
#ifdef LFN
		}
#endif

		maxWidth = max(maxWidth, (int)GetTextExtent(hdc, szPath, lstrlen(szPath)));
	}

	if (hOld)
		SelectObject(hdc, hOld);
	
	ReleaseDC(hwndLB, hdc);

	GlobalUnlock(hDTA);

OopsNoDTA:
	return maxWidth + 3;	// pad it out
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DirFindIndex() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL DirFindIndex(HWND hwndLB, HANDLE hDTA, PSTR szFile)
{
  register int i;
  int		nSel;
  DWORD 	dwTemp;
  LPDTASTUFF	lpDTA;

  lpDTA = (LPDTASTUFF)GlobalLock(hDTA);
  nSel = (int)lpDTA->Length;

  for (i = 0; i < nSel; i++) {
      SendMessage(hwndLB, LB_GETTEXT, (WORD)i, (LONG)(LPSTR)&dwTemp);

      if (!lstrcmpi(szFile, GETDTAPTR(lpDTA, dwTemp)->szName))
	  goto DFIExit;
  }
  i = -1;		// not found, return this

DFIExit:
  GlobalUnlock(hDTA);
  return i;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DirGetAnchorFocus() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL DirGetAnchorFocus(register HWND hwndLB, HANDLE hDTA, PSTR szAnchor, PSTR szCaret, PSTR szTopIndex, BOOL bScrollFocus)
{
  register int      iSel, iCount;
  DWORD 	    dwTemp;
  LPDTASTUFF	    lpDTA;

  *szAnchor = NULL;
  *szCaret = NULL;
  *szTopIndex = NULL;

  if (!hDTA)
      return;

  lpDTA = (LPDTASTUFF)GlobalLock(hDTA);
  iSel = (int)SendMessage(hwndLB, LB_GETANCHORINDEX, 0, 0L);

  iCount = (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

  if (iSel >= 0 && iSel < iCount)
    {
      SendMessage(hwndLB, LB_GETTEXT, (WORD)iSel, (LONG)(LPSTR)&dwTemp);

      lstrcpy(szAnchor, GETDTAPTR(lpDTA, dwTemp)->szName);
    }

  iSel = (int)SendMessage(hwndLB, LB_GETCARETINDEX, 0, 0L);
  if (iSel >= 0 && iSel < iCount)
    {
      SendMessage(hwndLB, LB_GETTEXT, (WORD)iSel, (LONG)(LPSTR)&dwTemp);
      lstrcpy(szCaret, GETDTAPTR(lpDTA, dwTemp)->szName);
    }

  if (bScrollFocus)
    {
      RECT rc;
      int iHeight;

      /* Set the top index to the top of the column with the caret
       */
      GetClientRect(hwndLB, &rc);
      iHeight = rc.bottom / dyFileName;
      iSel = (iSel/iHeight) * iHeight;
    }
  else
      iSel = (WORD)SendMessage(hwndLB, LB_GETTOPINDEX, 0, 0L);
  if (iSel >= 0 && iSel < iCount)
    {
      SendMessage(hwndLB, LB_GETTEXT, (WORD)iSel, (LONG)(LPSTR)&dwTemp);
      lstrcpy(szTopIndex, GETDTAPTR(lpDTA, dwTemp)->szName);
    }

  GlobalUnlock(hDTA);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SetSelection() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL SetSelection(HWND hwndLB, HANDLE hDTA, PSTR pSel)
{
  WORD i;
  char szFile[MAXPATHLEN];
  BOOL bDidSomething = FALSE;

  while (pSel = GetNextFile(pSel, szFile, sizeof(szFile))) {

      i = DirFindIndex(hwndLB, hDTA, szFile);

      if (i != -1) {
	  SendMessage(hwndLB, LB_SETSEL, TRUE, (DWORD)i);
	  bDidSomething = TRUE;
      }
  }
  return bDidSomething;
}


/*** FIX30: Why do we use LONG buffer ptrs here? ***/

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetPict() -                                                             */
/*									    */
/*--------------------------------------------------------------------------*/

/*  This gets the number of consecutive chrs of the same kind.	This is used
 *  to parse the time picture.	Returns 0 on error.
 */

int NEAR PASCAL GetPict(char ch, PSTR szStr)
{
  register int	count;

  count = 0;
  while (ch == *szStr++)
      count++;

  return(count);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateDate() -                                                          */
/*									    */
/*--------------------------------------------------------------------------*/

/*  This picks up the values in wValArray, converts them
 *  in a string containing the formatted date.
 *  wValArray should contain Month-Day-Year (in that order).
 */

int NEAR PASCAL CreateDate(WORD FAR *wValArray, PSTR szOutStr)
{
  int           i;
  int		cchPictPart;
  WORD		wDigit;
  WORD		wIndex;
  WORD          wTempVal;
  register PSTR pszPict;
  register PSTR pszInStr;

  pszPict = szShortDate;
  pszInStr = szOutStr;

  for (i=0; i < 3; i++)
    {
      cchPictPart = GetPict(*pszPict, pszPict);
      switch (*pszPict)
	{
	  case 'M':
	      wIndex = 0;
	      goto CDDoIt;

	  case 'D':
	      wIndex = 1;
	      goto CDDoIt;

	  case 'Y':
	      wIndex = 2;
	      if (cchPictPart == 4)
		{
		  *pszInStr++ = '1';
		  *pszInStr++ = '9';
		}
CDDoIt:
	      /* This assumes that the values are of two digits only. */
	      wTempVal = wValArray[wIndex];

	      wDigit = wTempVal / 10;
	      if (wDigit)
		  *pszInStr++ = (char)(wDigit + '0');
	      else if (cchPictPart > 1)
		  *pszInStr++ = '0';
#if 0
	      else
		{
		  *pszInStr++ = ' ';
		  *pszInStr++ = ' ';
		}
#endif

	      *pszInStr++ = (char)((wTempVal % 10) + '0');

	      pszPict += cchPictPart;

	      /* Add the separator. */
	      if (*pszPict)
		  *pszInStr++ = *pszPict;

	      break;
	}
      pszPict++;
    }

  *pszInStr = NULL;

  return(lstrlen(szOutStr));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateTime() -                                                          */
/*									    */
/*--------------------------------------------------------------------------*/

/*  This picks up the values in wValArray, converts them
 *  in a string containing the formatted time.
 *  wValArray should contain Hour-Min-Sec (in that order).
 */

int NEAR PASCAL CreateTime(WORD FAR * wValArray, PSTR szOutStr)
{
  int		i;
  BOOL		bAM;
  WORD		wHourMinSec;
  register WORD wDigit;
  register PSTR pszInStr;

  pszInStr = szOutStr;

  wDigit = wValArray[0];
  bAM = (wDigit < 12);

  if (!iTime)
    {
      if (wDigit >= 12)
	  wDigit -= 12;

      if (!wDigit)
	  wDigit = 12;
    }

  wValArray[0] = wDigit;

  for (i=0; i < 3; i++)
    {
      wHourMinSec = wValArray[i];

      /* This assumes that the values are of two digits only. */
      wDigit = wHourMinSec / 10;

      if (i > 0)
	  *pszInStr++ = (char)(wDigit + '0');
      else if (wDigit || iTLZero)
	  *pszInStr++ = (char)(wDigit + '0');
#if 0
      else
	{
	  /* NOTE: 2 blanks is the same width as one digit. */
	  // wrong!
	  *pszInStr++ = ' ';
	  *pszInStr++ = ' ';
	}
#endif

      *pszInStr++ = (char)((wHourMinSec % 10) + '0');

      if (i < 2)
	  *pszInStr++ = *szTime;     /* Assumes time sep. is 1 char long */
    }

  // *pszInStr++ = ' ';

  if (bAM)
      lstrcpy(pszInStr, sz1159);
  else
      lstrcpy(pszInStr, sz2359);

  return lstrlen(szOutStr);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  PutSize() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL PutSize(DWORD dwSize, PSTR szOutStr)
{
  // PSTR szStr;
  // int  cBlanks;
  // char szTemp[30];

  // Convert it into string

  return wsprintf(szOutStr, "%lu", dwSize);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  PutDate() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL PutDate(register WORD wDate, PSTR szStr)
{
  WORD	wValArray[3];

  wValArray[0] = (wDate & MONTHMASK) >> 5;		/* Month */
  wValArray[1] = (wDate & DATEMASK);			/* Date  */
  wValArray[2] = (wDate >> 9) + 80;			/* Year  */

  return(CreateDate((WORD FAR *)wValArray, szStr));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  PutTime() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL PutTime(register WORD wTime, PSTR szStr)
{
  WORD          wValArray[3];

  wValArray[0] = (wTime >> 0x0B);
  wValArray[1] = ((wTime & MINUTEMASK) >> 5);
  wValArray[2] = (wTime & SECONDSMASK) << 1;

  return(CreateTime((WORD FAR *)wValArray, szStr));

}


/*--------------------------------------------------------------------------*/
/*									    */
/*  PutAttributes() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL PutAttributes(register WORD wAttribute, register PSTR pszStr)
{
  WORD	i;
  int	cch = 0;

  for (i=0; i < 4; i++)
    {
      if (wAttribute & 1)
	{
	  *pszStr++ = szAttr[i];
	  cch++;
	}
      else
	{
#if 0
	  *pszStr++ = '-';
	  *pszStr++ = '-';
	  cch += 2;
#endif
	}

      if (i == 2)
	  wAttribute >>= 3;		     /* Skip next two bits */
      else
	  wAttribute >>= 1;		     /* Goto next bit */
    }
  *pszStr = 0;
  return(cch);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateLBLine() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This creates a character string that contains all the required
 * details of a file;  (Name, Size, Date, Time, Attr)
 */

void NEAR PASCAL CreateLBLine(register WORD wLineFormat, LPDTASTUFF lpDTA, PSTR szBuffer)
{
    register PSTR pch;
    BYTE chAttribute;

    pch = szBuffer;

    chAttribute = lpDTA->Attrib;

    /* Copy the file name. */
    lstrcpy(pch, lpDTA->szName);
    pch += lstrlen(pch);

    *pch = NULL;

    /* Should we show the size? */
    if (wLineFormat & VIEW_SIZE) {
	*pch++ = TABCHAR;
	if (!(chAttribute & ATTR_DIR))
	    pch += PutSize(lpDTA->Length, pch);
	else
            *pch = 0;
    }

    if (!(chAttribute & ATTR_PARENT)) {

	/* Should we show the date? */
	if (wLineFormat & VIEW_DATE) {
	    *pch++ = TABCHAR;
	    pch += PutDate(lpDTA->Date, pch);
	}

	/* Should we show the time? */
	if (wLineFormat & VIEW_TIME) {
	    *pch++ = TABCHAR;
	    pch += PutTime(lpDTA->Time, pch);
	}

	/* Should we show the attributes? */
	if (wLineFormat & VIEW_FLAGS) {
	    *pch++ = TABCHAR;
	    pch += PutAttributes((WORD)chAttribute, pch);
	}
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CompareDTA() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL CompareDTA(register WORD item1, WORD item2, WORD wSort, HANDLE hDTA)
{
  LPDTASTUFF	lpDTA;
  LPDTASTUFF	lpItem1, lpItem2;
  register int	ret;


  if (!hDTA)
      return -1;

  lpDTA = (LPDTASTUFF)GlobalLock(hDTA);
  lpItem1 = GETDTAPTR(lpDTA, item1);
  lpItem2 = GETDTAPTR(lpDTA, item2);

  if (lpItem1->Attrib & ATTR_PARENT) {
      ret = -1;
      goto CDDone;
  }

  if (lpItem2->Attrib & ATTR_PARENT) {
      ret = 1;
      goto CDDone;
  }

  if ((lpItem1->Attrib & ATTR_DIR) > (lpItem2->Attrib & ATTR_DIR)) {
      ret = -1;
      goto CDDone;
  } else if ((lpItem1->Attrib & ATTR_DIR) < (lpItem2->Attrib & ATTR_DIR)) {
      ret = 1;
      goto CDDone;
  }

  switch (wSort)
    {
      case IDD_TYPE:
	{
	  LPSTR ptr1;
	  LPSTR ptr2;

	  for (ptr1=lpItem1->szName; *ptr1 && *ptr1 != '.'; ptr1++)
	      ;
	  for (ptr2=lpItem2->szName; *ptr2 && *ptr2 != '.'; ptr2++)
	      ;

	  ret = lstrcmpi(ptr1, ptr2);

	  if (ret == 0)
	      goto CompareNames;
	  break;
	}

      case IDD_SIZE:
	  if (lpItem1->Length > lpItem2->Length)
	      ret = -1;
	  else if (lpItem1->Length < lpItem2->Length)
	      ret = 1;
	  else
	      goto CompareNames;
	  break;

      case IDD_DATE:
	{
	  DWORD d1;
	  DWORD d2;

	  d1 = *(DWORD FAR *)&(lpItem1->Time);	// time & date
	  d2 = *(DWORD FAR *)&(lpItem2->Time);

	  if (d1 > d2)
	      ret = -1;
	  else if (d1 < d2)
	      ret = 1;
	  else
	      goto CompareNames;
	  break;
	}

      case IDD_NAME:
CompareNames:
	  ret = lstrcmpi(lpItem1->szName, lpItem2->szName);
	  break;
    }

CDDone:
  GlobalUnlock(hDTA);
  return ret;
}


// load the status buffers with the appropriate stuff and invalidates
// the status area causing it to repaint.

void FAR PASCAL UpdateStatus(HWND hWnd)
{
	char szTemp[128];
	char szNumBuf1[40];
	char szNumBuf2[40];
	WORD wDrive;
	HWND hwndDir;
	RECT rc;
	WORD sec_per_clus, bytes_per_sec, free, total;

	if (!bStatusBar)
	    return;

	if (hWnd != (HWND)SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L))
		return;

	hwndDir = HasDirWindow(hWnd);

	if (HasTreeWindow(hWnd)) {

		wDrive = GetWindowWord(hWnd, GWW_TYPE);
		LoadString(hAppInstance, IDS_DRIVEFREE, szTemp, sizeof(szTemp));

		if (lFreeSpace == -2L) {
			
			LoadString(hAppInstance, IDS_TREEABORT, szStatusTree, 80);

		} else {
			if (lFreeSpace == -1L) {
				void FAR PASCAL DOS3Call(void);
				_asm {
	    			    mov   dx,wDrive
	    			    inc   dx		; 1 based drive #
	    			    mov   ah,36h	; this call is SLOW
	    			    call  DOS3Call
	    			    cmp   ax,0FFFFh
	    			    je    err
	    			    mov	  sec_per_clus,ax
				    mov	  bytes_per_sec,cx
				    mov   free,bx
				    mov   total,dx
	    			    jmp	  short exit
				err:
				    xor   ax,ax		; zero on error
	    			    mov	  sec_per_clus, ax
				exit:
				}
#if 0
				lFreeSpace = (sec_per_clus * bytes_per_sec) * (LONG)free;
				lTotalSpace = (sec_per_clus * bytes_per_sec) * (LONG)total;
#else
				lFreeSpace = lmul(sec_per_clus * bytes_per_sec, free);
				lTotalSpace = lmul(sec_per_clus * bytes_per_sec, total);
#endif
			}

			wsprintf(szStatusTree, szTemp, 'A' + wDrive, 
				(LPSTR)AddCommas(szNumBuf1, LongShift(lFreeSpace, 10)), 
				(LPSTR)AddCommas(szNumBuf2, LongShift(lTotalSpace, 10)));
		}
	} else
		szStatusTree[0] = NULL;

	if (hwndDir)
		GetDirStatus(hwndDir, szStatusTree, szStatusDir);
	else
		szStatusDir[0] = NULL;

	// force the status area to update

	GetClientRect(hwndFrame, &rc);
	rc.top = rc.bottom - dyStatus;
	InvalidateRect(hwndFrame, &rc, FALSE);
}


HWND NEAR PASCAL GetDirSelData(HWND hWnd, 
	DWORD *pdwSelSize, int *piSelCount,
	DWORD *pdwTotalSize, int *piTotalCount)
{
	int i;
	DWORD dwTemp;
	HANDLE hMem;
	LPDTASTUFF lpDTA;
	HWND hwndLB;
	int count;

  	if (!(hwndLB = GetDlgItem(hWnd, IDCW_LISTBOX))) {	// fast scroll
		return NULL;
  	}

  	*pdwSelSize = *pdwTotalSize = 0L;
  	*piSelCount = *piTotalCount = 0;
  	count = (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

	hMem = GetWindowWord(hWnd, GWW_HDTA);

	if (!hMem)
		return hwndLB;

  	lpDTA = (LPDTASTUFF)GlobalLock(hMem);

  	for (i = 0; i < count; i++) {

	      	SendMessage(hwndLB, LB_GETTEXT, (WORD)i, (DWORD)(LPSTR)&dwTemp);

		if (GETDTAPTR(lpDTA, dwTemp)->Attrib & ATTR_PARENT)
			continue;

	      	if ((BOOL)SendMessage(hwndLB, LB_GETSEL, (WORD)i, 0L)) {
			(*piSelCount)++;
		  	*pdwSelSize += GETDTAPTR(lpDTA, dwTemp)->Length;
	      	}
		(*piTotalCount)++;
	      	*pdwTotalSize += GETDTAPTR(lpDTA, dwTemp)->Length;
  	}

  	GlobalUnlock(hMem);

	return hwndLB;
}



void NEAR PASCAL GetDirStatus(HWND hWnd, PSTR szMessage1, PSTR szMessage2)
{
  int iSelCount, iCount;
  DWORD dwSelSize, dwSize;
  char szNumBuf[40];
  HWND hwndLB;

  szMessage2[0] = 0;

  hwndLB = GetDirSelData(hWnd, &dwSelSize, &iSelCount, &dwSize, &iCount);

  if (LoadString(hAppInstance, IDS_STATUSMSG, szMessage, sizeof(szMessage)))
      wsprintf(szMessage2, szMessage, iCount, (LPSTR)AddCommas(szNumBuf, dwSize));

  if (GetWindowWord(GetParent(hWnd), GWW_LASTFOCUS) == hwndLB) {
	  if (LoadString(hAppInstance, IDS_STATUSMSG2, szMessage, sizeof(szMessage)))
	      wsprintf(szMessage1, szMessage, iSelCount, (LPSTR)AddCommas(szNumBuf, dwSelSize));
  }
}


// given a descendant of an MDI child (or an MDI child) return
// the MDI child in the descendant chain.  returns NULL if not
// found.


HWND FAR PASCAL GetMDIChildFromDecendant(HWND hwnd)
{
	HWND hwndT;

	while (hwnd && ((hwndT = GetParent(hwnd)) != hwndMDIClient))
	       hwnd = hwndT;

	return hwnd;
}



// setup the defTabStops[] array for subsequent TabbedTextOut() calls.
//
// in:
//	iMaxWidthFileName	the largest dx width of files to be
//				displayed
//
// returns:
//	total extent of the "File Details" view.  used to
//	set scroll extents


int FAR PASCAL FixTabsAndThings(HWND hwndLB, WORD *pwTabs, int iMaxWidthFileName, WORD wViewOpts)
{
	int i;
	HDC hdc;
	HFONT hOld;
	char szBuf[30];

	i = iMaxWidthFileName;	// the widest filename

    if (pwTabs == NULL)
        return i;

	hdc = GetDC(NULL);
	hOld = SelectObject(hdc, hFont);

	// max size digits field
    if (wViewOpts & VIEW_SIZE)
    {
        i += LOWORD(GetTextExtent(hdc, "99999999", 8)) + dxText;
        *pwTabs++ = i;	// Size
    }

    if (wViewOpts & VIEW_DATE)
    {
	    PutDate((19 << 9) | (12 << 5) | 30, szBuf);
	    // max date digits
	    i += LOWORD(GetTextExtent(hdc, szBuf, lstrlen(szBuf))) + dxText;
	    *pwTabs++ = i;	// Date
    }

	// max time digits
    if (wViewOpts & VIEW_TIME)
    {
	    PutTime(0xFFFF, szBuf);
	    i += LOWORD(GetTextExtent(hdc, szBuf, lstrlen(szBuf))) + dxText;
	    *pwTabs++ = i;	// Time
    }

	// max attris digits
    if (wViewOpts & VIEW_FLAGS)
    {
	    PutAttributes(ATTR_ALL, szBuf);
	    i += LOWORD(GetTextExtent(hdc, szBuf, lstrlen(szBuf))) + dxText;
	    *pwTabs++ = i;	// Attributes
    }

	if (hOld)
	    SelectObject(hdc, hOld);

	ReleaseDC(NULL, hdc);

	SendMessage(hwndLB, LB_SETHORIZONTALEXTENT, 
         i + dxFolder + 4 * dyBorderx2, 0L);

	return i;		// total extent
}


// sets the font and adjusts the dimension parameters for the
// new font
//
// in:
//	hWnd		hwnd of a dir window
//	hwndLB		and it's listbox
//	hFont		the font to set
//	
// uses:
//	dyFileName	GLOBAL; set based on new font height
//	GWW_VIEW	window word of hWnd for either full or name view
//	GWW_HDTA			    to compute the max extent 
//					    given the new font
//
// sets:
//  Listbox tabs array
//	LB_SETCOLUMNWIDTH
//	or
//	LB_SETHORIZONTALEXTENT


void FAR PASCAL SetLBFont(HWND hWnd, HWND hwndLB, HANDLE hNewFont)
{
	int dxMaxExtent;
	HANDLE hDTA;
    WORD wViewFlags = GetWindowWord(GetParent(hWnd), GWW_VIEW);

	SendMessage(hwndLB, WM_SETFONT, hNewFont, 0L);

	// this is needed when changing the font. when creating
	// the return from WM_MEASUREITEM will set the cell height

	SendMessage(hwndLB, LB_SETITEMHEIGHT, 0, (LONG)dyFileName);

	hDTA = GetWindowWord(hWnd, GWW_HDTA);

	dxMaxExtent = (int)GetMaxExtent(hwndLB, hDTA);

	// if we are in name only view we change the width

	if ((VIEW_EVERYTHING & wViewFlags) == VIEW_NAMEONLY) {
		SendMessage(hwndLB, LB_SETCOLUMNWIDTH, dxMaxExtent + dxFolder + dyBorderx2, 0L);
	} else {
        FixTabsAndThings(hwndLB,(WORD *)GetWindowWord(hWnd, GWW_TABARRAY),
               dxMaxExtent, wViewFlags);
	}
}

void FAR PASCAL UpdateSelection(HWND hwndLB)
{
	int count, i;
	RECT rc;

	count = (WORD)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);
	for (i=0; i < count; i++) {

     		if ((BOOL)SendMessage(hwndLB, LB_GETSEL, i, 0L)) {
			SendMessage(hwndLB, LB_GETITEMRECT, i, (LONG)(LPRECT)&rc);
			InvalidateRect(hwndLB, &rc, TRUE);
		}
	}
}



LONG NEAR PASCAL CreateFSCChangeDisplayMess(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam)
{
      char	   szCaret[MAXFILENAMELEN+1];
      char	   szAnchor[MAXFILENAMELEN+1];
      char	   szTopIndex[MAXFILENAMELEN+1];
      char	   szPath[256];
      HCURSOR  hCursor;
      HWND     hwndLB, hwndT;
      HANDLE   hDTA;
      LPDTASTUFF lpDTA;
      DWORD ws;
      PSTR  pSel;
      int   iSel,iTop=0;
      RECT  rc;
      BOOL  bResetFocus;
      DWORD dwTemp;
      WORD *pwTabs;

      hwndLB = GetDlgItem(hWnd, IDCW_LISTBOX);

      switch (wMsg) {

      case WM_FILESYSCHANGE:

	  if (cDisableFSC) {
	      // I need to be updated
	      SetWindowWord(GetParent(hWnd), GWW_FSCFLAG, TRUE);
	      break;
	  }

	  wParam = CD_PATH;
	  lParam = 0L;
	  /*** FALL THRU ***/

      case FS_CHANGEDISPLAY:

  	  SetWindowWord(GetParent(hWnd), GWW_FSCFLAG, FALSE);

	  hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
	  ShowCursor(TRUE);

	  pSel = NULL;		// init this

	  bResetFocus = (GetFocus() == hwndLB);

	  hDTA = GetWindowWord(hWnd, GWW_HDTA);

	  switch (wParam) {
	  case CD_SORT:

	      	  // change the sort order of the listbox

		  // we want to save the current selection and things here
		  // and restore them once the listbox has been rebuilt

		  // But first, save a list of the selected items FIX31

		  pSel = (PSTR)DirGetSelection(hWnd, hwndLB, 0);
		  DirGetAnchorFocus(hwndLB, hDTA, szAnchor, szCaret, szTopIndex, FALSE);
		  iTop = (int)SendMessage(hwndLB, LB_GETTOPINDEX, 0, 0L);

		  SetWindowWord(GetParent(hWnd), GWW_SORT, LOWORD(lParam));

		  SendMessage(hwndLB, LB_RESETCONTENT, 0, 0L);

		  SendMessage(hwndLB, WM_SETREDRAW, FALSE, 0L);
		  FillDirList(hwndLB, hDTA);

		  goto ResetSelection;

	  case CD_VIEW:
		  {
		  WORD	    wCurView;

		  // change the view type (name only, vs full details)
		  // Warning! Convoluted Code!	We want to destroy the
		  // listbox only if we are going between Name Only view
		  // and Details view.

		  wNewView = LOWORD(lParam);
		  wCurView = GetWindowWord(GetParent(hWnd), GWW_VIEW);

		  if (wNewView == wCurView)
		      break;	// NOP

		  // special case the long and partial view change
		  // this doesn't require us to recreate the listbox

		  if ((VIEW_EVERYTHING & wNewView) && (VIEW_EVERYTHING & wCurView)) {
		      SetWindowWord(GetParent(hWnd), GWW_VIEW, wNewView);
              FixTabsAndThings(hwndLB,(WORD *)GetWindowWord(hWnd, GWW_TABARRAY),
                      GetMaxExtent(hwndLB, hDTA), wNewView);

		      InvalidateRect(hwndLB, NULL, TRUE);
		      break;
		  }

		  /* Things are a changing radically.  Destroy the listbox. */

		  // But first, save a list of the selected items

		  pSel = (PSTR)DirGetSelection(hWnd, hwndLB, 0);
		  DirGetAnchorFocus(hwndLB, hDTA, szAnchor, szCaret, szTopIndex, TRUE);
		  iTop = (int)SendMessage(hwndLB, LB_GETTOPINDEX, 0, 0L);
#if 0
		  /* According to bug #4372, the caret should NOT necessarily
		   * be the top index
		   */
		  lstrcpy(szTopIndex, szCaret);
#endif

		  if (GetWindowWord(GetParent(hWnd), GWW_LASTFOCUS) == hwndLB)
		  	SetWindowWord(GetParent(hWnd), GWW_LASTFOCUS, NULL);

		  DestroyWindow(hwndLB);

		  /* Create a new one (preserving the Sort setting). */
		  wNewSort = GetWindowWord(GetParent(hWnd), GWW_SORT);
		  wNewAttribs = GetWindowWord(GetParent(hWnd), GWW_ATTRIBS);

		  goto CreateLB;
		  }

	  case CD_PATH | CD_ALLOWABORT:
	  case CD_PATH:
	  case CD_PATH_FORCE:

		  // bad shit happens if we change the path
		  // while we are reading the tree.  bounch this
		  // in that case.  this causes the steal data
		  // code in the tree to barf because we would
		  // free the hDTA while it is being traversed 
		  // (very bad thing)

		  hwndT = HasTreeWindow(GetParent(hWnd));
		  if (hwndT && GetWindowWord(hwndT, GWW_READLEVEL))
		  	break;

	      	  // change the path of the current directory window (basically 
		  // recreate the whole thing)

	      	  // if lParam == NULL this is a refresh, otherwise
		  // check for short circut case to avoid rereading
		  // the directory

	          GetMDIWindowText(GetParent(hWnd), szPath, sizeof(szPath));

		  if (lParam) {

			// get out early if this is a NOP
			// make sure there was a DTA from a previous call

			if ((wParam != CD_PATH_FORCE) && hDTA &&
			    !lstrcmpi(szPath, (LPSTR)lParam))
				break;

			lstrcpy(szPath, (LPSTR)lParam);

			iLastSel = -1;		// invalidate the last selection
		  }

		  // if this is a refresh save the current selection, anchor stuff, etc

		  if (!lParam) {
		  	pSel = (PSTR)DirGetSelection(hWnd, hwndLB, 0);
		    iTop = (int)SendMessage(hwndLB, LB_GETTOPINDEX, 0, 0L);
		  	DirGetAnchorFocus(hwndLB, hDTA, szAnchor, szCaret, szTopIndex, FALSE);
		  } 

		  // Create a new one (preserving the Sort setting)

		  wNewSort = GetWindowWord(GetParent(hWnd), GWW_SORT);
		  wNewView = GetWindowWord(GetParent(hWnd), GWW_VIEW);
		  wNewAttribs = GetWindowWord(GetParent(hWnd), GWW_ATTRIBS);

		  if (hDTA) {	  // fast scroll case
			GlobalFree(hDTA);
			hDTA = NULL;
		  }
		  SendMessage(hwndLB, LB_RESETCONTENT, 0, 0L);
		  goto CreateNewPath;
	  }

	  SetCursor(hCursor);
	  ShowCursor(FALSE);
	  break;

      case WM_CREATE:

          // wNewView, wNewSort and wNewAttribs define the viewing
	  // parameters of the new window (GLOBALS)
	  // the window text of the parent window defines the
	  // filespec and the directory to open up

	  hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
	  ShowCursor(TRUE);

	  wParam = 0;		// don't allow abort in CreateDTABlock()
	  lParam = 1L;		// allow DTA steal optimization
	  pSel = NULL;		// no selection to restore
	  bResetFocus = FALSE;	// no focus to restore

	  // get the dir to open from our parent window text

	  GetMDIWindowText(GetParent(hWnd), szPath, sizeof(szPath));

        if ((pwTabs = (WORD *)LocalAlloc(LPTR,sizeof(WORD) * 4)) == NULL)
	        return -1L;

        SetWindowWord(hWnd, GWW_TABARRAY, (WORD)pwTabs);

CreateNewPath:

	  // at this point szPath has the directory to read.  this
	  // either came from the WM_CREATE case or the 
	  // FS_CHANGEDISPLAY (CD_PATH) directory reset

#ifdef DEBUG
	  {
	  char buf[80];

	  wsprintf(buf, "attribs %4.4X\r\n", wNewAttribs);
	  OutputDebugString(buf);

	  }
#endif

	  if (!wNewAttribs)
	  	wNewAttribs = ATTR_DEFAULT;

	  hDTA = CreateDTABlock(hWnd, szPath, wNewAttribs, wParam & CD_ALLOWABORT, lParam == 0L);

	  // check for user abort (fast scroll case)

	  if (hDTA == 0xFFFF) {
		SetWindowWord(hWnd, GWW_HDTA, NULL);
	  	goto FastScrollExit;
	  }

	  // for the FS_CHANGEDISPLAY case we set this now, to avoid
	  // multiple title repaints when the user is fast scrolling

	  if (wMsg != WM_CREATE)
	  	SetMDIWindowText(GetParent(hWnd), szPath);

	  SetWindowWord(hWnd, GWW_HDTA, hDTA);

	  if (!hDTA)
	    {
	      FillDirList(hwndLB, hDTA);
	      goto CDAbort;
	    }

	  if (wMsg != WM_CREATE)
	  	goto SkipWindowCreate;

CreateLB:
	  if ((wNewView & VIEW_EVERYTHING) == VIEW_NAMEONLY)
	      ws = WS_DIRSTYLE | LBS_MULTICOLUMN | WS_HSCROLL | WS_VISIBLE | WS_BORDER | LBS_DISABLENOSCROLL;
	  else
	      ws = WS_DIRSTYLE | WS_HSCROLL | WS_VSCROLL |  WS_VISIBLE | WS_BORDER | LBS_DISABLENOSCROLL;

	  GetClientRect(hWnd, &rc);

	  // the border crap is for the non initial create case
	  // I don't know why

	  hwndLB = CreateWindowEx(NULL, szListbox, NULL, ws, 
	  		dyBorder, dyBorder, 
			rc.right - 2*dyBorder, rc.bottom - 2*dyBorder,
			hWnd, IDCW_LISTBOX,
			hAppInstance, NULL);

	  if (!hwndLB) {
	      if (hDTA)
		  GlobalFree(hDTA);

	      if (wMsg != WM_CREATE)
		  SendMessage(hWnd, WM_SYSCOMMAND, SC_CLOSE, 0L);
CDAbort:
	      ShowCursor(FALSE);
	      SetCursor(hCursor);
	      return -1L;
	  }

	  // set all the view/sort/include parameters here

	  SetWindowWord(GetParent(hWnd), GWW_VIEW, wNewView);
	  SetWindowWord(GetParent(hWnd), GWW_SORT, wNewSort);
	  SetWindowWord(GetParent(hWnd), GWW_ATTRIBS, wNewAttribs);

	  // restore the last focus stuff if we are recreating here
	  if (!GetWindowWord(GetParent(hWnd), GWW_LASTFOCUS))
		  SetWindowWord(GetParent(hWnd), GWW_LASTFOCUS, hwndLB);

	  // set the font and dimensions here

SkipWindowCreate:
	  SetLBFont(hWnd, hwndLB, hFont);

	  SendMessage(hwndLB, WM_SETREDRAW, FALSE, 0L);
	  FillDirList(hwndLB, hDTA);

	  if (pSel) {
	      BOOL bDidSomething;

ResetSelection:
	      /* Give the selected item the focus rect and anchor pt. */
	      bDidSomething = SetSelection(hwndLB, hDTA, pSel);
	      LocalFree((HANDLE)pSel);

	      if (!bDidSomething)
		    goto SelectFirst;

	      iSel = DirFindIndex(hwndLB, hDTA, szTopIndex);
	      if (iSel == -1)
		  iSel = 0;
	      SendMessage(hwndLB, LB_SETTOPINDEX, iSel, 0L);

	      iSel = DirFindIndex(hwndLB, hDTA, szAnchor);
	      if (iSel == -1)
		  iSel = 0;
	      SendMessage(hwndLB, LB_SETANCHORINDEX, iSel, 0L);

	      iSel = DirFindIndex(hwndLB, hDTA, szCaret);
	      if (iSel == -1)
		  iSel = 0;
          /* SETCARETINDEX will scroll item into view */
	      SendMessage(hwndLB, LB_SETCARETINDEX, iSel, 0L);

	  } else {
	      int iLBCount;
SelectFirst:
	      iLBCount = (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

	      if (iLastSel != -1 && (iLastSel <= iLBCount)) {

		  iSel = iLastSel;

		  // check the case of the last item being deleted

		  if (iSel == iLBCount)
		  	iSel--;

	          SendMessage(hwndLB, LB_SETSEL, TRUE, (DWORD)iSel);

	      } else {

		  if (hDTA)
		    {
		      lpDTA = (LPDTASTUFF)GlobalLock(hDTA);

		      // Select the first non-directory item

		      iSel = 0;
		      while (iSel < iLBCount) {
			  SendMessage(hwndLB, LB_GETTEXT, iSel, (LONG)(LPSTR)&dwTemp);
			  if (!(GETDTAPTR(lpDTA, dwTemp)->Attrib & ATTR_PARENT))
			    {
			      iTop = iSel;
			      break;
			    }
			  iSel++;
		      }
		      GlobalUnlock(hDTA);

		      if (iSel == iLBCount)
			    iSel = 0;
		    }
		  else
		    {
		      iSel = iTop = 0;
		    }
	      }

	      SendMessage(hwndLB, LB_SETTOPINDEX, iTop, 0L);
	      // and select this item if no tree window
	      if (!HasTreeWindow(GetParent(hWnd)))
	      	SendMessage(hwndLB, LB_SETSEL, TRUE, (DWORD)iSel);
	      SendMessage(hwndLB, LB_SETANCHORINDEX, iSel, 0L);
          /* SETCARETINDEX will scroll item into view */
	      SendMessage(hwndLB, LB_SETCARETINDEX, iSel, 0L);
	  }

	  if (bResetFocus)
        if (SetDirFocus(hWnd))
	        SetFocus(hWnd);

	  SendMessage(hwndLB, WM_SETREDRAW, TRUE, 0L);

	  InvalidateRect(hwndLB, NULL, TRUE);

	  lFreeSpace = -1;		// force status update
	  UpdateStatus(GetParent(hWnd));

FastScrollExit:

	  ShowCursor(FALSE);
	  SetCursor(hCursor);
	  break;
    }

    return 0L;
}


LONG FAR PASCAL DirWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam)
{
  int	   iSel, i;
  PSTR	   pSel;
  HWND     hwndLB;
  DWORD    dwTemp;
  HANDLE   hDTA;
  LPDTASTUFF lpDTA;
  char szTemp[MAXPATHLEN];
  char szSourceFile[MAXPATHLEN];

  static HANDLE     hDTAOwnerDraw;
  static LPDTASTUFF  lpDTAOwnerDraw;
  static HWND	    hwndOwnerDraw = NULL;

  STKCHK();

  /* Here we generate OWNERDRAWBEGIN and OWNERDRAWEND messages
   * to speed up the painting operations.  We do the expensive stuff
   * at the beginning instead of on ever DRAWITEM message.
   */

  if (hwndOwnerDraw == hWnd && wMsg != WM_DRAWITEM)
    {
      hwndOwnerDraw = NULL;
      SendMessage(hWnd, WM_OWNERDRAWEND, 0, 0L);
    }
  else if (wMsg == WM_DRAWITEM && hwndOwnerDraw != hWnd)
    {
      SendMessage(hWnd, WM_OWNERDRAWBEGIN, wParam, lParam);
      hwndOwnerDraw = hWnd;
    }

  hwndLB = GetDlgItem(hWnd, IDCW_LISTBOX);

  switch (wMsg)
    {
      // returns in lParam upper case ANSI directory string with
      // a trailing backslash.  if you want to do a SetCurrentDirecotor()
      // you must first StripBackslash() the thing!

      case FS_GETDIRECTORY:
	  
	  GetMDIWindowText(GetParent(hWnd), (LPSTR)lParam, (int)wParam);	// get the string

	  StripFilespec((LPSTR)lParam);	// Remove the trailing extention

	  AddBackslash((LPSTR)lParam);	// terminate with a backslash

	  //AnsiUpper((LPSTR)lParam);	  // and upper case
	  break;

      case FS_GETDRIVE:
	  // Returns the letter of the corresponding directory

	  GetWindowText(GetParent(hWnd), szTemp, sizeof(szTemp));
	  AnsiUpper(szTemp);
	  return szTemp[0];	// first character

      case FS_GETFILESPEC:
          // returns the current filespec (from View.Include...).  this is
          // an uppercase ANSI string

          GetMDIWindowText(GetParent(hWnd), szTemp, sizeof(szTemp));
          StripPath(szTemp);
          StrCpyN((LPSTR)lParam, szTemp, (int) wParam);
          break;

      case FS_SETSELECTION:
      	  // wParam is the select(TRUE)/unselect(FALSE) param
	  // LOWORD(lParam) is the filespec to match against

	  SendMessage(hwndLB, WM_SETREDRAW, FALSE, 0L);
	  DSSetSelection(hwndLB, wParam, (PSTR)lParam, FALSE);
	  SendMessage(hwndLB, WM_SETREDRAW, TRUE, 0L);
	  InvalidateRect(hwndLB, NULL, TRUE);
	  break;

      case FS_GETSELECTION:
      	  // wParam TRUE means return a single selection
	  return DirGetSelection(hWnd, hwndLB, wParam);

      case WM_CREATE:
      case WM_FILESYSCHANGE:
      case FS_CHANGEDISPLAY:
      	  return CreateFSCChangeDisplayMess(hWnd, wMsg, wParam, lParam);


      case WM_DESTROY:
        {
            HANDLE hMem;
            HWND hwnd;

            if (hwndLB == GetFocus()) 
                if (hwnd = HasTreeWindow(GetParent(hWnd))) 
	                SetFocus(hwnd);

            if (hMem = GetWindowWord(hWnd, GWW_TABARRAY))
	            LocalFree(hMem);
	     }
	  break;

      case WM_CHARTOITEM:
	{
	  WORD	    i, j;
	  WORD	    cItems;
#ifdef DBCS
	  char	    szW[3];

	  if (wParam <= ' ')
	      return(-1L);

     	  i = HIWORD(lParam);
	  cItems = (WORD)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

	  if (!(hDTA = GetWindowWord(hWnd, GWW_HDTA)))
	      return -2L;
	  lpDTA = (LPDTASTUFF)GlobalLock(hDTA);

	  /* Swap byte order so that lead byte is in low byte */
	  if (wParam > 255)
	      wParam = (wParam << 8) | ((wParam >> 8) & 0xFF);
	  szW[0] = LOBYTE(wParam);
	  szW[1] = HIBYTE(wParam);
	  szW[2] = NULL;
	  szTemp[2] = NULL;

	  for (j=1; j <= cItems; j++) {
	      SendMessage(hwndLB, LB_GETTEXT, (i + j) % cItems, (LONG)(LPSTR)&dwTemp);

	      szTemp[0] = GETDTAPTR(lpDTA, dwTemp)->szName[0];
	      if (IsDBCSLeadByte(szTemp[0]))
		  szTemp[1] = GETDTAPTR(lpDTA, dwTemp)->szName[1];
	      else
		  szTemp[1] = NULL;

	      if (!lstrcmpi(szW, szTemp))
		  break;
	  }
#else
	  // The following SBCS code assumes the high byte of wParam
	  // is zero, which is invalid for DBCS.  Not a good practice.

	  if ((char)wParam <= ' ')
	      return(-1L);

     	  i = HIWORD(lParam);
	  cItems = (WORD)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

	  if (!(hDTA = GetWindowWord(hWnd, GWW_HDTA)))
	      return -2L;
	  lpDTA = (LPDTASTUFF)GlobalLock(hDTA);

	  szTemp[1] = NULL;
	  wParam &= 255;

	  for (j=1; j <= cItems; j++) {
	      SendMessage(hwndLB, LB_GETTEXT, (i + j) % cItems, (LONG)(LPSTR)&dwTemp);

	      szTemp[0] = GETDTAPTR(lpDTA, dwTemp)->szName[0];

	      /* Do it this way to be case insensitive. */
	      if (!lstrcmpi((LPSTR)&wParam, szTemp))
		  break;
	  }
#endif
	  GlobalUnlock(hDTA);

	  if (j > cItems)
	      return -2L;

	  return(MAKELONG((i + j) % cItems, 0));
	}

      case WM_COMPAREITEM:
	  {
	  #define lpci ((LPCOMPAREITEMSTRUCT)lParam)

	  return (LONG)CompareDTA((WORD)lpci->itemData1,
		                  (WORD)lpci->itemData2, 
			          GetWindowWord(GetParent(hWnd), GWW_SORT),
			          GetWindowWord(hWnd, GWW_HDTA));
	  }

      case WM_NCDESTROY:

	  if (hDTA = GetWindowWord(hWnd, GWW_HDTA)) {
	      GlobalFree(hDTA);
	  }

	  break;

      case WM_DRAGLOOP:
	  /* WM_DRAGLOOP is sent to the source window as the object is moved.
	   *
	   *	wParam: TRUE if the object is currently over a droppable sink
	   *	lParam: LPDROPSTRUCT
	   */

	  /* DRAGLOOP is used to turn the source bitmaps on/off as we drag. */

	  DSDragLoop(hwndLB, wParam, (LPDROPSTRUCT)lParam, FALSE);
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
	  DSRectItem(hwndLB, iSelHilite, (BOOL)wParam, FALSE);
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
	  DSRectItem(hwndLB, iSelHilite, FALSE, FALSE);

	  /* Select the new one. */
	  iSelHilite = iSel;
	  DSRectItem(hwndLB, iSel, TRUE, FALSE);
	  break;

      case WM_OWNERDRAWBEGIN:
#if 0
      	  {
	  char szBuf[80];

	  wsprintf(szBuf, "WM_OWNERDRAWBEGIN %d\r\n", hWnd);
	  OutputDebugString(szBuf);
	  }
#endif

	  #define lpLBItem ((LPDRAWITEMSTRUCT)lParam)

	  /* Lock down the DTA data for a burst of ownerdraws. */
	  if (hDTAOwnerDraw=GetWindowWord(hWnd, GWW_HDTA))
	      lpDTAOwnerDraw = (LPDTASTUFF)GlobalLock(hDTAOwnerDraw);

	  break;

      case WM_OWNERDRAWEND:
#if 0
      	  {
	  char szBuf[80];

	  wsprintf(szBuf, "WM_OWNERDRAWEND %d\r\n", hWnd);
	  OutputDebugString(szBuf);
	  }
#endif
	  if (hDTAOwnerDraw)
	      GlobalUnlock(hDTAOwnerDraw);

	  hDTAOwnerDraw = NULL;

          break;

      case WM_DRAWITEM:
          {
	  WORD wViewFlags;
	  LPDTASTUFF lpDTA;
#if 0
	  #undef lpLBItem
	  LPDRAWITEMSTRUCT lpLBItem;	// for debugging

	  lpLBItem = (LPDRAWITEMSTRUCT)lParam;
#endif

	  /* Don't do anything to empty listboxes. */
	  if (lpLBItem->itemID == -1)
	      break;

	  if (LOWORD(lpLBItem->itemData) == 0) {

	        LoadString(hAppInstance, IDS_NOFILES, szTemp, sizeof(szTemp));

      		TextOut(lpLBItem->hDC, lpLBItem->rcItem.left,lpLBItem->rcItem.top,
			szTemp, lstrlen(szTemp));
	  } else {

	  	wViewFlags = GetWindowWord(GetParent(hWnd), GWW_VIEW);

	  	// if any of the wViewFlags bits set, we are in slow mode

		if (!hDTAOwnerDraw)
		    break;

	  	lpDTA = GETDTAPTR(lpDTAOwnerDraw, lpLBItem->itemData);

	  	if (wViewFlags & VIEW_EVERYTHING) {
		      	CreateLBLine(wViewFlags, lpDTA, szTemp);
	      		DrawItem(lpLBItem, szTemp, lpDTA->Attrib, lpDTA->iBitmap, 
			    GetFocus()==lpLBItem->hwndItem,
                            (WORD *)GetWindowWord(hWnd, GWW_TABARRAY));
	  	} else
		      	DrawItemFast(hWnd, lpLBItem, lpDTA, GetFocus()==lpLBItem->hwndItem);
	  }
	  break;
	  }

      case WM_DROPOBJECT:
	{
	  WORD	    ret;
	  PSTR	    pFrom;
	  WORD	    wAttrib = 0;	// init this to not a dir
	  WORD	    iSelSink;

	  #define lpds	((LPDROPSTRUCT)lParam)

	  /* WM_DROPOBJECT is sent to a sink when the user releases an
	   * acceptable object over it
	   *
	   *	wParam: TRUE if over the non-client area, FALSE if over the
	   *		client area.
	   *	lParam: LPDROPSTRUCT
	   */

	  // this is the listbox index of the destination
	  iSelSink = LOWORD(lpds->dwControlData);	

	  /* Are we dropping onto ourselves? (i.e. a selected item in the
	   * source listbox OR an unused area of the source listbox)  If
	   * so, don't do anything. */

	  if (hWnd == lpds->hwndSource) {
	      if ((iSelSink == 0xFFFF) || SendMessage(hwndLB, LB_GETSEL, iSelSink, 0L))
		  return TRUE;
	  }

	  // set the destination, assume move/copy case below (c:\foo\)
	  SendMessage(hWnd, FS_GETDIRECTORY, sizeof(szTemp), (DWORD)(LPSTR)szTemp);

	  // Are we dropping on a unused portion of some listbox?
	  if (iSelSink == 0xFFFF)
	      goto NormalMoveCopy;

	  // check for drop on a directory
	  if (!(hDTA = GetWindowWord(hWnd, GWW_HDTA)))
	      goto NormalMoveCopy;
	  lpDTA = (LPDTASTUFF)GlobalLock(hDTA);
	  SendMessage(hwndLB, LB_GETTEXT, iSelSink, (DWORD)(LPSTR)&dwTemp);
	  lstrcpy(szSourceFile, GETDTAPTR(lpDTA, dwTemp)->szName);
	  wAttrib = GETDTAPTR(lpDTA, dwTemp)->Attrib;
	  GlobalUnlock(hDTA);

	  if (wAttrib & ATTR_DIR) {
	      if (wAttrib & ATTR_PARENT) {	// special case the parent
	      	  StripBackslash(szTemp);
	      	  StripFilespec(szTemp);
	      } else {
		  lstrcat(szTemp, szSourceFile);
	      }
	      goto DirMoveCopy;
	  }

	  // dropping on a program?

	  if (!IsProgram(szSourceFile))
	      goto NormalMoveCopy;		// no, normal stuff

	  // directory drop on a file? this is a NOP

	  if (lpds->wFmt == DOF_DIRECTORY) {
	      DSRectItem(hwndLB, iSelHilite, FALSE, FALSE);
	      break;
	  }

	  // We're dropping a file onto a program.
	  // Exec the program using the source file as the parameter.

	  // set the directory to that of the program to exec

	  SendMessage(hWnd, FS_GETDIRECTORY, sizeof(szTemp), (DWORD)(LPSTR)szTemp);
	  StripBackslash(szTemp);
	  FixAnsiPathForDos(szTemp);
	  SetCurrentDirectory(szTemp);

	  // get the selected file

	  pSel = (PSTR)SendMessage(lpds->hwndSource, FS_GETSELECTION, TRUE, 0L);

	  if (lstrlen(pSel) > MAXPATHLEN)	// don't blow up below!
	  	goto DODone;

	  if (bConfirmMouse) {

	      LoadString(hAppInstance, IDS_MOUSECONFIRM, szTitle, sizeof(szTitle));
	      LoadString(hAppInstance, IDS_EXECMOUSECONFIRM, szTemp, sizeof(szTemp));

	      wsprintf(szMessage, szTemp, (LPSTR)szSourceFile, (LPSTR)pSel);
	      if (MessageBox(hwndFrame, szMessage, szTitle, MB_YESNO | MB_ICONEXCLAMATION) != IDYES)
	          goto DODone;
	  }


	  // create an absolute path to the argument (search window alaready
	  // is absolute)

	  if (lpds->hwndSource == hwndSearch) {
	      szTemp[0] = NULL;
	  } else {
	      SendMessage(lpds->hwndSource, FS_GETDIRECTORY, sizeof(szTemp), (DWORD)(LPSTR)szTemp);
	  }

	  lstrcat(szTemp, pSel);	// this is the parameter to the exec

	  // put a "." extension on if none found
	  if (*GetExtension(szTemp) == 0)
	      lstrcat(szTemp, ".");

	  FixAnsiPathForDos(szSourceFile);
	  FixAnsiPathForDos(szTemp);
	  ret = ExecProgram(szSourceFile, szTemp, NULL, FALSE);

	  if (ret)
	      MyMessageBox(hwndFrame, IDS_EXECERRTITLE, ret, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);

DODone:
	  DSRectItem(hwndLB, iSelHilite, FALSE, FALSE);
	  LocalFree((HANDLE)pSel);
	  return TRUE;

NormalMoveCopy:
	  /* Make sure that we don't move into same dir. */
	  if (GetParent(hWnd) == (HWND)SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L))
	      return TRUE;
DirMoveCopy:

	  // the source filename is in the loword
	  pFrom = (PSTR)LOWORD(lpds->dwData);
	  // SetSourceDir(lpds);

	  AddBackslash(szTemp);
	  lstrcat(szTemp, szStarDotStar);	// put files in this dir

	  CheckEscapes(szTemp);
	  ret = DMMoveCopyHelper(pFrom, szTemp, fShowSourceBitmaps);

	  DSRectItem(hwndLB, iSelHilite, FALSE, FALSE);

	  if (ret)
	      return TRUE;

	  if (!fShowSourceBitmaps)
	      SendMessage(lpds->hwndSource, WM_FILESYSCHANGE, FSC_REFRESH, 0L);

	  // we got dropped on, but if this is a dir we don't need to refresh

	  if (!(wAttrib & ATTR_DIR))
		  SendMessage(hWnd, WM_FILESYSCHANGE, FSC_REFRESH, 0L);

	  return TRUE;
	}

#if 0
      case WM_GETTEXT:
	{
	  HDC	    hDC;
	  RECT	    rc;

	  /* This is where we make sure that the Directory's caption fits
	   * inside the caption bar.
	   */

	  /* Get the full path name. */
	  DefWindowProc(hWnd, wMsg, wParam, lParam);

	  GetClientRect(hWnd, (LPRECT)&rc);
	  hDC = GetDC(hWnd);
	  CompactPath(hDC, (LPSTR)lParam, rc.right-rc.left-(dxText * 6));
	  ReleaseDC(hWnd, hDC);

	  return((LONG)lstrlen((LPSTR)lParam)); /* Don't call DefWindowProc()! */
	}
#endif

      case WM_LBTRACKPOINT:
	  return DSTrackPoint(hWnd, hwndLB, wParam, lParam, FALSE);

      case WM_MEASUREITEM:
	  #define pLBMItem ((LPMEASUREITEMSTRUCT)lParam)

	  pLBMItem->itemHeight = dyFileName;	// the same as in SetLBFont()
	  break;

      case WM_QUERYDROPOBJECT:

      	  // lParam LPDROPSTRUCT
	  //
      	  // return values:
	  //	0	don't accept (use ghost buster)
	  //	1	accept, use cursor from DragObject()
	  //	hCursor	accept, change to this cursor
	  //

	  /* Ensure that we are dropping on the client area of the listbox. */
	  #define lpds ((LPDROPSTRUCT)lParam)

	  /* Ensure that we can accept the format. */
	  switch (lpds->wFmt) {
	  case DOF_EXECUTABLE:
	  case DOF_DIRECTORY:
	  case DOF_DOCUMENT:
	  case DOF_MULTIPLE:
		if (lpds->hwndSink == hWnd)
			lpds->dwControlData = -1L;

		return GetMoveCopyCursor();
	  }
	  return FALSE;

      case WM_SETFOCUS:

         // Fall through
 
      case WM_LBUTTONDOWN:
	  SetFocus(hwndLB);
	  break;

      case WM_COMMAND:
	  switch (HIWORD(lParam))
	    {
	      case LBN_DBLCLK:
		  /* Double-click... Open the blasted thing. */
		  SendMessage(hwndFrame, WM_COMMAND, IDM_OPEN, 0L);
		  break;

	      case LBN_SELCHANGE:
	  	  for (i = 0; i < iNumExtensions; i++) {
	   	       (extensions[i].ExtProc)(hwndFrame, FMEVENT_SELCHANGE, 0L);
	  	  }
		  UpdateStatus(GetParent(hWnd));
		  break;

	      case LBN_SETFOCUS:

                  // Make sure there are files in this window.  If not, set 
                  // the focus to the tree or drives window.  Note:  This
                  // message was caused by a mouse click and not an
                  // accelerator, because these were handled in the window
                  // routine that was losing the focus.
                  if (SetDirFocus(hWnd))
                  {
	                SetWindowWord(GetParent(hWnd), GWW_LASTFOCUS, LOWORD(lParam));
		            UpdateSelection(LOWORD(lParam));
                  }
		  break;

	      case LBN_KILLFOCUS:
	          SetWindowWord(GetParent(hWnd), GWW_LASTFOCUS, 0);
		  UpdateSelection(LOWORD(lParam));
	          SetWindowWord(GetParent(hWnd), GWW_LASTFOCUS, LOWORD(lParam));
		  break;
	    }
	  break;

      case WM_VKEYTOITEM:
	  switch (wParam)
	    {
	      case VK_ESCAPE:
		  bCancelTree = TRUE;
		  return -2L;

	      case 0xBF:	/* Ctrl-/ */
		  SendMessage(hwndFrame, WM_COMMAND, IDM_SELALL, 0L);
		  return -2;

	      case 0xDC:	/* Ctrl-\ */
		  SendMessage(hwndFrame, WM_COMMAND, IDM_DESELALL, 0L);
		  return -2;

	      case VK_F6:	// like excel
	      case VK_TAB:
	          {
		  HWND hwndTree, hwndDrives;

	      	  GetTreeWindows(GetParent(hWnd), &hwndTree, NULL, &hwndDrives);

		  if (GetKeyState(VK_SHIFT) < 0)
		  	SetFocus(hwndTree ? hwndTree : hwndDrives);
		  else 
		  	SetFocus(hwndDrives);
                  break;
		  }

	      case VK_BACK:
		  SendMessage(hWnd, FS_GETDIRECTORY, sizeof(szTemp), (DWORD)(LPSTR)szTemp);

		  // are we already at the root?
		  if (lstrlen(szTemp) <= 3)
		  	return -1;

		  StripBackslash(szTemp);
		  StripFilespec(szTemp);

		  CreateDirWindow(szTemp, TRUE, GetParent(hWnd));
		  return -2;

	      default:
	      	  {
		  HWND hwndDrives;

	      	  // check for Ctrl-[DRIVE LETTER] and pass on to drives
		  // window

	      	  if ((GetKeyState(VK_CONTROL) < 0) && (hwndDrives = HasDrivesWindow(GetParent(hWnd)))) {
		      return SendMessage(hwndDrives, wMsg, wParam, lParam);
		  }

		  break;
		  }
	    }
	  return -1;

      case WM_SIZE:
	  if (!IsIconic(GetParent(hWnd))) {
	      int iMax;

	      MoveWindow(hwndLB, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);

	      iMax = (int)SendMessage(hwndLB, LB_GETCARETINDEX, 0, 0L);
	      if (iMax >= 0) // scroll item into view 
              /* SETCARETINDEX will scroll item into view */
	          SendMessage(hwndLB, LB_SETCARETINDEX, iMax, 0L);
              //MakeItemVisible(iMax, hwndLB);
	  }
	  break;

      default:
	  return DefWindowProc(hWnd, wMsg, wParam, lParam);
    }

  return 0L;
}

BOOL NEAR PASCAL SetDirFocus(HWND hwndDir)
/*  
    Set the focus to whoever deserves it if not the directory window.
    Return whether focus needs to be set to directory window. 
*/
{
    DWORD dwTemp;
    HWND hwndLB = GetDlgItem(hwndDir, IDCW_LISTBOX);

    SendMessage (hwndLB,LB_GETTEXT,0,(LONG)(LPSTR) &dwTemp);

    if (!dwTemp) 
    {
        HWND hwndFocus,hwndTree,hwndDrives,hwndParent = GetParent(hwndDir);

        GetTreeWindows(hwndParent,&hwndTree,NULL,&hwndDrives);

        if ((hwndFocus = GetTreeFocus(hwndParent)) == hwndDir)
            SetFocus(hwndTree ? hwndTree : hwndDrives);
        else
            SetFocus(hwndFocus);

        return FALSE;
    }
    else
        return TRUE;
}
