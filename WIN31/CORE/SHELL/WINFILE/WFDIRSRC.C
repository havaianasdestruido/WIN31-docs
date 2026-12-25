/****************************************************************************/
/*									    */
/*  WFDIRSRC.C -							    */
/*									    */
/*	Routines Common to the Directory and Search Windows		    */
/*									    */
/****************************************************************************/

#include "winfile.h"
#include <shellapi.h>

#define DO_DROPFILE 0x454C4946L
#define DO_PRINTFILE 0x544E5250L
#define DO_DROPONDESKTOP 0x504D42L

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif

HWND hwndGlobalSink = NULL;

void NEAR PASCAL SelectItem(HWND hwndLB, int iItem, BOOL bSel);
void NEAR PASCAL ShowItemBitmaps(HWND hwndLB, BOOL bShow);
BYTE NEAR PASCAL GetSearchAttribs(HWND hwndLB, WORD wIndex);

HCURSOR FAR PASCAL GetMoveCopyCursor()
{
	if (fShowSourceBitmaps)
		// copy
		return LoadCursor(hAppInstance, MAKEINTRESOURCE(iCurDrag | 1));
	else
		// move
		return LoadCursor(hAppInstance, MAKEINTRESOURCE(iCurDrag & 0xFFFE));
}


BYTE NEAR PASCAL GetSearchAttribs(HWND hwndLB, WORD wIndex)
{
	BYTE Attribs;
	HANDLE hDTA;
	LPDTASEARCH lpDTA;

  	hDTA = GetWindowWord(GetParent(hwndLB), GWW_HDTASEARCH);
  	lpDTA = (LPDTASEARCH)GlobalLock(hDTA);
        Attribs = lpDTA[(int)SendMessage(hwndLB, LB_GETITEMDATA, wIndex, 0L)].Attrib;
	GlobalUnlock(hDTA);

	return Attribs;
}


// match a DOS wild card spec against a dos file name
// both strings are ANSI and Upper case

BOOL NEAR PASCAL MatchFile(LPSTR szFile, PSTR szSpec)
{
	#define IS_DOTEND(ch)	((ch) == '.' || (ch) == 0)

	if (!lstrcmp(szSpec, "*") ||		// "*" matches everything
	    !lstrcmp(szSpec, szStarDotStar))	// so does "*.*"
		return TRUE;

	while (*szFile && *szSpec) {

		switch (*szSpec) {
		case '?':
			szFile++;
			szSpec++;
			break;

		case '*':

			while (!IS_DOTEND(*szSpec))	// got till a terminator
				szSpec = AnsiNext(szSpec);

			if (*szSpec == '.')
				szSpec++;

			while (!IS_DOTEND(*szFile))	// got till a terminator
				szFile = AnsiNext(szFile);

			if (*szFile == '.')
				szFile++;

			break;

		default:
			if (*szSpec == *szFile) {
				if (IsDBCSLeadByte(*szSpec)) {
					szFile++;
					szSpec++;
					if (*szFile != *szSpec)
						return FALSE;
				}
				szFile++;
				szSpec++;
			} else
				return FALSE;
		}
	}
	return !*szFile && !*szSpec;
}


void FAR PASCAL DSSetSelection(HWND hwndLB, BOOL bSelect, PSTR szSpec, BOOL bSearch)
{
	WORD		i;
	WORD		iMac;
	DWORD 		dwTemp;
	HANDLE		hMem;
	LPDTASTUFF	lpDTA;
	char		szTemp[MAXPATHLEN];

	AnsiUpper(szSpec);

	if (bSearch)
		hMem = GetWindowWord(GetParent(hwndLB), GWW_HDTASEARCH);
	else
		if (!(hMem = GetWindowWord(GetParent(hwndLB), GWW_HDTA)))
			return;

	lpDTA = (LPDTASTUFF)GlobalLock(hMem);

	iMac = (WORD)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);
	for (i = 0; i < iMac; i++) {

		if (bSearch) {
			SendMessage(hwndLB, LB_GETTEXT, i, (DWORD)(LPSTR)szTemp);
			StripPath(szTemp);
		} else {

			SendMessage(hwndLB, LB_GETTEXT, i, (LONG)(LPSTR)&dwTemp);

			if (GETDTAPTR(lpDTA, dwTemp)->Attrib & ATTR_PARENT)
				continue;

			lstrcpy(szTemp, GETDTAPTR(lpDTA, dwTemp)->szName);
		}

		AnsiUpper(szTemp);

		if (MatchFile(szTemp, szSpec))
			SendMessage(hwndLB, LB_SETSEL, bSelect, MAKELONG(i, 0));
	}

	GlobalUnlock(hMem);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ShowItemBitmaps() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ShowItemBitmaps(HWND hwndLB, BOOL bShow)
{
  int	    iSel;
  RECT	    rc;

  if (bShow == fShowSourceBitmaps)
      return;

  fShowSourceBitmaps = bShow;

  /* Invalidate the bitmap parts of all visible, selected items. */
  iSel = (WORD)SendMessage(hwndLB, LB_GETTOPINDEX, 0, 0L);

  while (SendMessage(hwndLB, LB_GETITEMRECT, iSel, (DWORD)(LPRECT)&rc) != LB_ERR)
    {
      /* Is this item selected? */
      if ((BOOL)SendMessage(hwndLB, LB_GETSEL, iSel, 0L))
	{
	  /* Invalidate the bitmap area. */
	  rc.right = rc.left + dxFolder + dyBorderx2 + dyBorder;
	  InvalidateRect(hwndLB, &rc, FALSE);
	}
      iSel++;
    }
  UpdateWindow(hwndLB);
}


int NEAR PASCAL CharCountToTab(PSTR pStr)
{
	PSTR pTmp = pStr;

	while (*pStr && *pStr != '\t') {
		pStr = AnsiNext(pStr);
	}

	return pStr-pTmp;
}


// use transparent mode with this

void NEAR PASCAL RightTabbedTextOut(
	HDC hdc, int x, int y, 
	PSTR pLine, PINT pTabStops, int x_offset)
{
	int len, cch;
	int x_ext;
	int x_initial;
	// RECT rc;

	len = lstrlen(pLine);

	// setup opaquing rect (we adjust the right border as we
	// output the string)

	// rc.left = x;
	// rc.top  = y;
	// rc.bottom = y + dyText;	// global max char height

	x_initial = x;

	cch = CharCountToTab(pLine);
	x_ext = (int)LOWORD(GetTextExtent(hdc, pLine, cch));

	// first position is left alligned so bias initial x value
	x += x_ext;

	while (len) {

		len -= cch + 1;

		// rc.right = x;
		ExtTextOut(hdc, x - x_ext, y, 0, NULL, pLine, cch, NULL);
		// ExtTextOut(hdc, x - x_ext, y, ETO_OPAQUE, &rc, pLine, cch, NULL);

		if (len <= 0)
			return;

		// rc.left = rc.right;
		pLine += cch + 1;

		cch = CharCountToTab(pLine);
		x_ext = (int)LOWORD(GetTextExtent(hdc, pLine, cch));

		x = *pTabStops + x_offset;
		pTabStops++;
	}
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  DrawItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/


void FAR PASCAL DrawItem(LPDRAWITEMSTRUCT lpLBItem, PSTR szLine, BYTE Attrib, int iBitmap, BOOL bHasFocus, WORD *pTabs)
{
  int x, y;
  char ch;
  PSTR pTmp;
  HDC hDC;
  BOOL bDrawSelected;
  HWND hwndLB;
  HBRUSH hbr;
  RECT rc;
//  int iBitmap;

  hwndLB = lpLBItem->hwndItem;

  bDrawSelected = (lpLBItem->itemState & ODS_SELECTED);

  hDC = lpLBItem->hDC;

  // set colors up for text and focus rect (it is a mono brush)

  if (bHasFocus && bDrawSelected)
    {
      SetTextColor(hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
      SetBkColor(hDC, GetSysColor(COLOR_HIGHLIGHT));
    }
  else
    {
      SetTextColor(hDC, GetSysColor(COLOR_WINDOWTEXT));
      SetBkColor(hDC, GetSysColor(COLOR_WINDOW));
    }

  if (lpLBItem->itemAction == ODA_FOCUS)
      goto FocusOnly;

  // fill the selection or background color (note, this flashes because
  // we don't do the text with the background, to avoid the
  // flash, combine this in the RightTabedTextOut() routine).

  ExtTextOut(hDC, 0, 0, ETO_OPAQUE, &lpLBItem->rcItem, NULL, 0, NULL);

  x = lpLBItem->rcItem.left + 1;
  y = lpLBItem->rcItem.top + (dyFileName/2);

  if (fShowSourceBitmaps || (hwndDragging != hwndLB) || !bDrawSelected) {

      // if the caller hasn't determined the bitmap type do it here

      if (iBitmap == -1) {

          if (Attrib & ATTR_DIR) {
              if (Attrib & ATTR_PARENT) {
                  iBitmap = BM_IND_DIRUP;
          	      szLine = szNULL;	// no date/size stuff!
              } else
                  iBitmap = BM_IND_CLOSE;
          } else {
          
              // isolate the name so we can see what type of file this is
          
              pTmp = szLine + CharCountToTab(szLine);
              ch = *pTmp;
              *pTmp = NULL;
          
              if (Attrib & (ATTR_HIDDEN | ATTR_SYSTEM))
          	      iBitmap = BM_IND_RO;
              else if (IsProgram(szLine))
                  iBitmap = BM_IND_APP;
              else if (IsDocument(szLine))
                  iBitmap = BM_IND_DOC;
              else
                  iBitmap = BM_IND_FIL;
          
              *pTmp = ch;				// resore the old character
          }
      }

      BitBlt(hDC, x + dyBorder, y-(dyFolder/2), dxFolder, dyFolder, hdcMem, 
      	iBitmap * dxFolder, (bHasFocus && bDrawSelected) ? dyFolder : 0, SRCCOPY);
  }

  x += dxFolder + dyBorderx2;

  if ((wTextAttribs & TA_LOWERCASE) && !(Attrib & ATTR_LFN))
      AnsiLower(szLine);

  SetBkMode(hDC, TRANSPARENT);

  RightTabbedTextOut(hDC, x, y-(dyText/2), szLine, (PINT)pTabs, x);

  SetBkMode(hDC, OPAQUE);

  if (lpLBItem->itemState & ODS_FOCUS)
FocusOnly:
      DrawFocusRect(hDC, &lpLBItem->rcItem);	// toggles focus (XOR)


  if (bDrawSelected && !bHasFocus) {
	if (hbr = CreateSolidBrush(GetSysColor(COLOR_HIGHLIGHT))) {
       	      rc = lpLBItem->rcItem;
             rc.right = rc.left + (int)SendMessage(hwndLB, LB_GETHORIZONTALEXTENT, 0, 0L);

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
/*  SelectItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL SelectItem(HWND hwndLB, int iItem, BOOL bSel)
{
  /* Add the current item to the selection. */

  SendMessage(hwndLB, LB_SETSEL, bSel, (DWORD)iItem);

  /* Give the selected item the focus rect and anchor pt. */
  SendMessage(hwndLB, LB_SETCARETINDEX, (WORD)iItem, 0L);
  SendMessage(hwndLB, LB_SETANCHORINDEX, (WORD)iItem, 0L);
}


//
// void FAR PASCAL DSDragLoop(register HWND hwndLB, WORD wParam, LPDROPSTRUCT lpds, BOOL bSearch)
//
// called by for the directory and search drag loops. this must handle
// detecting all kinds of different destinations.
//
// in:
//	hwndLB	source listbox (either the dir or the sort)
//	wParam	same as sent for WM_DRAGLOOP (TRUE if we are on a dropable sink)
//	lpds	drop struct sent with the message
//	bSearch	TRUE if we are in the search listbox
//

void FAR PASCAL DSDragLoop(HWND hwndLB, WORD wParam, LPDROPSTRUCT lpds, BOOL bSearch)
{
  BOOL		bTemp;
  BOOL		bShowBitmap;
  DWORD 	dwTemp;
  HANDLE	hDTA;
  LPDTASTUFF	lpDTA;
  HWND		hwndMDIChildSink, hwndDir;


  // bShowBitmap is used to turn the source bitmaps on or off to distinguish
  // between a move and a copy or to indicate that a drop can
  // occur (exec and app)

  // hack: keep around for drop files!
  hwndGlobalSink = lpds->hwndSink;

  bShowBitmap = TRUE;	// default to copy

  if (!wParam)
      goto DragLoopCont;	// can't drop here

  // Is the user holding down the CTRL key (which forces a copy)?
  if (GetKeyState(VK_CONTROL) < 0) {
      bShowBitmap = TRUE;
      goto DragLoopCont;
  }

  // Is the user holding down the ALT or SHIFT key (which forces a move)?
  if (GetKeyState(VK_MENU)<0 || GetKeyState(VK_SHIFT)<0) {
      bShowBitmap = FALSE;
      goto DragLoopCont;
  }

  hwndMDIChildSink = GetMDIChildFromDecendant(lpds->hwndSink);

  // Are we over the source listbox? (sink and source the same)

  if (lpds->hwndSink == hwndLB) {

      // Are we over a valid listbox entry?
      if (LOWORD(lpds->dwControlData) == 0xFFFF) {
	  goto DragLoopCont;
      } else {
	  /* Yup, are we over a directory entry? */
	  if (bSearch) {
	  	
	      bTemp = GetSearchAttribs(hwndLB, (WORD)(lpds->dwControlData)) & ATTR_DIR;

	  } else {

	      SendMessage(hwndLB, LB_GETTEXT, (WORD)(lpds->dwControlData), (DWORD)(LPSTR)&dwTemp);

	      if (!(hDTA = GetWindowWord(GetParent(hwndLB), GWW_HDTA)))
		  goto DragLoopCont;
	      lpDTA = (LPDTASTUFF)GlobalLock(hDTA);
	      bTemp = (GETDTAPTR(lpDTA, dwTemp)->Attrib) & ATTR_DIR;
	      GlobalUnlock(hDTA);

	  }
	  if (!bTemp)
	      goto DragLoopCont;
      }
  }

  /* Now we need to see if we are over an Executable file.  If so, we
   * need to force the Bitmaps to draw.
   */

  /* Are we over a directory window? */

  if (hwndMDIChildSink)
  	hwndDir = HasDirWindow(hwndMDIChildSink);
  else
  	hwndDir = NULL;

  if (hwndDir && (hwndDir == GetParent(lpds->hwndSink))) {

      // Are we over an occupided part of the list box?

      if (LOWORD(lpds->dwControlData) != 0xFFFF) {

	  // Are we over an Executable?

	  SendMessage(lpds->hwndSink, LB_GETTEXT, (WORD)(lpds->dwControlData), (DWORD)(LPSTR)&dwTemp);

	  if (!(hDTA = GetWindowWord(GetParent(lpds->hwndSink), GWW_HDTA)))
	      goto DragLoopCont;
	  lpDTA = (LPDTASTUFF)GlobalLock(hDTA);
	  bTemp = IsProgram(GETDTAPTR(lpDTA, dwTemp)->szName);
	  GlobalUnlock(hDTA);

	  if (bTemp)
	      goto DragLoopCont;
      }
  }

  // Are we dropping into the same drive (check the source and dest drives)

  bShowBitmap = ((int)SendMessage(GetParent(hwndLB), FS_GETDRIVE, 0, 0L) != 
  	         GetDrive(lpds->hwndSink, lpds->ptDrop));

DragLoopCont:

  ShowItemBitmaps(hwndLB, bShowBitmap);

  // hack, set the cursor to match the move/copy state
  if (wParam)
      	SetCursor(GetMoveCopyCursor());
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DSRectItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL DSRectItem(HWND hwndLB, int iItem, BOOL bFocusOn, BOOL bSearch)
{
  RECT	    rc;
  RECT	    rcT;
  HDC	    hDC;
  BOOL	    bSel;
  WORD	    wColor;
  DWORD     dwTemp;
  HANDLE    hMem;
  HBRUSH    hBrush;
  LPDTASTUFF lpDTA;
  char szTemp[MAXPATHLEN];

  /* Are we over an unused part of the listbox? */
  if (iItem == 0xFFFF)
      return;

  /* Are we over ourselves? (i.e. a selected item in the source listbox) */
  bSel = (BOOL)SendMessage(hwndLB, LB_GETSEL, iItem, 0L);
  if (bSel && (hwndDragging == hwndLB))
      return;

  /* We only put rectangles around directories and program items. */
  if (bSearch)
    {
      SendMessage(hwndLB, LB_GETTEXT, iItem, (DWORD)(LPSTR)szTemp);

      // this is bused, we must test this as attributes

      if (!(BOOL)(GetSearchAttribs(hwndLB, iItem) & ATTR_DIR) && !IsProgram(szTemp))
	  return;
    }
  else
    {
      if (!(hMem = GetWindowWord(GetParent(hwndLB), GWW_HDTA)))
	  return;
      lpDTA = (LPDTASTUFF)GlobalLock(hMem);
      SendMessage(hwndLB, LB_GETTEXT, iItem, (DWORD)(LPSTR)&dwTemp);

      if (!(GETDTAPTR(lpDTA, dwTemp)->Attrib & ATTR_DIR) && !IsProgram(GETDTAPTR(lpDTA, dwTemp)->szName))
	{
	  GlobalUnlock(hMem);
	  return;
	}

      GlobalUnlock(hMem);
    }

  /* Turn the item's rectangle on or off. */

  SendMessage(hwndLB, LB_GETITEMRECT, iItem, (DWORD)(LPRECT)&rc);
  GetClientRect(hwndLB,&rcT);
  IntersectRect(&rc,&rc,&rcT);

  if (bFocusOn)
    {
      hDC = GetDC(hwndLB);
      if (bSel)
	{
	  wColor = COLOR_WINDOW;
	  InflateRect(&rc, -1, -1);
	}
      else
	  wColor = COLOR_WINDOWFRAME;

      if (hBrush = CreateSolidBrush(GetSysColor(wColor))) {
      	FrameRect(hDC, &rc, hBrush);
      	DeleteObject(hBrush);
      }
      ReleaseDC(hwndLB, hDC);
    }
  else
    {
      InvalidateRect(hwndLB, &rc, FALSE);
      UpdateWindow(hwndLB);
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DropFilesOnApplication() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* this function will determine whether the application we are currently
 * over is a valid drop point and drop the files
 */

WORD near pascal DropFilesOnApplication(PSTR pszFiles)
{
    POINT pt;
    HWND hwnd;
    RECT rc;
    HANDLE hDrop,hT;
    LPSTR lpList;
    WORD cbList = 2;
    OFSTRUCT ofT;
    WORD cbT;
    LPDROPFILESTRUCT lpdfs;
    char szFile[MAXPATHLEN];

    if (!(hwnd = hwndGlobalSink))
	return 0;

    hwndGlobalSink = NULL;

    GetCursorPos(&pt);

    cbList = 2 + sizeof (DROPFILESTRUCT);
    hDrop = GlobalAlloc(GMEM_DDESHARE|GMEM_MOVEABLE|GMEM_ZEROINIT,2);
    if (!hDrop)
	return 0;

    lpdfs = (LPDROPFILESTRUCT)GlobalLock(hDrop);

    GetClientRect(hwnd,&rc);
    ScreenToClient(hwnd,&pt);
    lpdfs->pt = pt;
    lpdfs->fNC = !PtInRect(&rc,pt);
    lpdfs->pFiles = sizeof(DROPFILESTRUCT);

    GlobalUnlock(hDrop);

    while (pszFiles = GetNextFile(pszFiles, szFile, sizeof(szFile))) {

	OpenFile(szFile, &ofT, OF_PARSE);

	cbT = lstrlen(ofT.szPathName)+1;
	hT = GlobalReAlloc(hDrop,cbList+cbT,GMEM_MOVEABLE|GMEM_ZEROINIT);
	if (!hT)
	    break;
	lpList = GlobalLock(hDrop);
        OemToAnsi(ofT.szPathName, lpList+cbList-2);
	GlobalUnlock(hDrop);
	cbList += cbT;
    }

    PostMessage(hwnd,WM_DROPFILES,hDrop,0L);

    return 1;
}

#if 0
void NEAR PASCAL DeselectAllButOne(HWND hwndLB, int item)
{
    int count, i;

    count = (int)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

    for (i = 0; i < count; i++)
        if ((BOOL)SendMessage(hwndLB, LB_GETSEL, i, 0L) != (i == item))
	    SendMessage(hwndLB, LB_SETSEL, i == item, (DWORD)i);
}
#endif


/*--------------------------------------------------------------------------*/
/*									    */
/*  DSTrackPoint() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Return 0 for normal mouse tracking, 1 for no mouse single-click processing,
 * and 2 for no mouse single- or double-click tracking.
 */

int FAR PASCAL DSTrackPoint(HWND hWnd, HWND hwndLB, WORD wParam, LONG lParam, BOOL bSearch)
{
  int	    iSel;
  MSG	    msg;
  RECT	    rc;
  WORD	    wAnchor;
  DWORD     dwTemp;
  PSTR	    pch;
  HANDLE    hDTA;
  BOOL	    bDir;
  BOOL	    bSelected;
  BOOL	    bSelectOneItem;
  BOOL	    bUnselectIfNoDrag;
  char	    szFileName[MAXPATHLEN+1];
  int iNoYieldCount;
  WORD wYieldFlags;
  HANDLE hHackForHDC = NULL;	// hDC Express editor relies on this

  bSelectOneItem = FALSE;
  bUnselectIfNoDrag = FALSE;

  bSelected = (BOOL)SendMessage(hwndLB, LB_GETSEL, wParam, 0L);

  if (GetKeyState(VK_SHIFT) < 0)
    {
      /* What is the state of the Anchor point? */
      wAnchor = (WORD)SendMessage(hwndLB, LB_GETANCHORINDEX, 0, 0L);
      bSelected = (BOOL)SendMessage(hwndLB, LB_GETSEL, wAnchor, 0L);

      /* If Control is up, turn everything off. */
      if (!(GetKeyState(VK_CONTROL) < 0))
	  SendMessage(hwndLB, LB_SETSEL, FALSE, -1L);

      /* Select everything between the Anchor point and the item. */
      SendMessage(hwndLB, LB_SELITEMRANGE, bSelected, MAKELONG(wParam, wAnchor));

      /* Give the selected item the focus rect. */
      SendMessage(hwndLB, LB_SETCARETINDEX, wParam, 0L);
    }
  else if (GetKeyState(VK_CONTROL) < 0)
    {
      if (bSelected)
	  bUnselectIfNoDrag = TRUE;
      else
	  SelectItem(hwndLB, (int)wParam, TRUE);
    }
  else
    {
      if (bSelected)
	  bSelectOneItem = TRUE;
      else {
	  SendMessage(hwndLB, LB_SETSEL, FALSE, -1L);
	  SendMessage(hwndLB, LB_SETSEL, TRUE, (DWORD)wParam);
	  // DeselectAllButOne(hwndLB, (int)wParam);
      }
    }

  if (!bSearch)
      UpdateStatus(GetParent(hWnd));

  ClientToScreen(hwndLB, (LPPOINT)&lParam);
  ScreenToClient(hWnd, (LPPOINT)&lParam);

  // See if the user moves a certain number of pixels in any direction

  SetRect(&rc, LOWORD(lParam) - dxClickRect, HIWORD(lParam) - dyClickRect,
	       LOWORD(lParam) + dxClickRect, HIWORD(lParam) + dyClickRect);

  SetCapture(hWnd);
  wYieldFlags = PM_NOYIELD | PM_REMOVE;
  iNoYieldCount = 50;
  for (;;)
    {
#if 0
      {
      char szBuf[80];
      
      wsprintf(szBuf, "Message %4.4X\r\n", msg.message);
      OutputDebugString(szBuf);
      }
#endif

      if (PeekMessage(&msg, NULL, 0, 0, wYieldFlags))
	      DispatchMessage(&msg);

      if (iNoYieldCount <= 0)
	wYieldFlags = PM_REMOVE;
      else
        iNoYieldCount--;

      // WM_CANCELMODE messages will unset the capture, in that
      // case I want to exit this loop

      if (GetCapture() != hWnd) {
          msg.message = WM_LBUTTONUP;	// don't proceed below
      	  break;
      }

      if (msg.message == WM_LBUTTONUP)
	  break;

      if ((msg.message == WM_MOUSEMOVE) && !(PtInRect(&rc, MAKEPOINT(msg.lParam))))
	  break;
    }
  ReleaseCapture();

  /* Did the guy NOT drag anything? */
  if (msg.message == WM_LBUTTONUP)
    {
      if (bSelectOneItem) {
	  SendMessage(hwndLB, LB_SETSEL, FALSE, -1L);
	  SendMessage(hwndLB, LB_SETSEL, TRUE, (DWORD)wParam);
	  // DeselectAllButOne(hwndLB, (int)wParam);
      }

      if (bUnselectIfNoDrag)
	  SelectItem(hwndLB, (int)wParam, FALSE);

      // notify the appropriate people

      SendMessage(hWnd, WM_COMMAND, 0, MAKELONG(hwndLB, LBN_SELCHANGE));

      return 1;
    }

  /* Enter Danger Mouse's BatCave. */
  if ((WORD)SendMessage(hwndLB, LB_GETSELCOUNT, 0, 0L) == 1)
    {
      /* There is only one thing selected.
       * Figure out which cursor to use.
       */
      if (bSearch)
	{
	  SendMessage(hwndLB, LB_GETTEXT, wParam, (DWORD)(LPSTR)szFileName);
          bDir = GetSearchAttribs(hwndLB, wParam) & ATTR_DIR;
	}
      else
	{
	  LPDTASTUFF lpDTA;

	  /* If an item is selected, there had better be a DTA
	   */
	  hDTA = GetWindowWord(hWnd, GWW_HDTA);
	  lpDTA = (LPDTASTUFF)GlobalLock(hDTA);

	  SendMessage(hwndLB, LB_GETTEXT, wParam, (DWORD)(LPSTR)&dwTemp);

	  lstrcpy(szFileName, GETDTAPTR(lpDTA, dwTemp)->szName);
	  bDir = GETDTAPTR(lpDTA, dwTemp)->Attrib & ATTR_DIR;

	  // avoid dragging the parrent dir

	  if (GETDTAPTR(lpDTA, dwTemp)->Attrib & ATTR_PARENT) {
	  	GlobalUnlock(hDTA);
	  	return 1;
	  }

	  GlobalUnlock(hDTA);

	}

      if (bDir) {
	  iSel = DOF_DIRECTORY;
      } else if (IsProgram(szFileName)) {
	  iSel = DOF_EXECUTABLE;
	  goto HDC_HACK_FROM_HELL;
      } else if (IsDocument(szFileName)) {
	  iSel = DOF_DOCUMENT;
HDC_HACK_FROM_HELL:
          hHackForHDC = GlobalAlloc(GHND | GMEM_DDESHARE, sizeof(OFSTRUCT));
	  if (hHackForHDC) {
	      LPOFSTRUCT lpof;

	      lpof = (LPOFSTRUCT)GlobalLock(hHackForHDC);
	      QualifyPath(szFileName);
	      lstrcpy(lpof->szPathName, szFileName);
	      GlobalUnlock(hHackForHDC);
	  }
      } else
	  iSel = DOF_DOCUMENT;

      iCurDrag = SINGLECOPYCURSOR;
    }
  else
    {
      /* Multiple files are selected. */
      iSel = DOF_MULTIPLE;
      iCurDrag = MULTCOPYCURSOR;
    }


  /* Get the list of selected things. */
  if(pch = (PSTR)SendMessage(hWnd, FS_GETSELECTION, FALSE, 0L))
  {

    /* Wiggle things around. */
    hwndDragging = hwndLB;
    dwTemp = DragObject(GetDesktopWindow(),hWnd,iSel,MAKELONG(pch,hHackForHDC),GetMoveCopyCursor());

    if (hHackForHDC)
        GlobalFree(hHackForHDC);

    SetWindowDirectory();

    if (dwTemp == DO_PRINTFILE)
      {
        // print these suckers
        hdlgProgress = NULL;
        WFPrint(pch);
      }
    else if (dwTemp == DO_DROPFILE)
      {
        // try and drop them on an application
        DropFilesOnApplication(pch);
      }

    LocalFree((HANDLE)pch);
  }

  if (IsWindow(hWnd))
      ShowItemBitmaps(hwndLB, TRUE);

  hwndDragging = NULL;

  if (!bSearch && IsWindow(hWnd))
      UpdateStatus(GetParent(hWnd));

  return 2;
}

