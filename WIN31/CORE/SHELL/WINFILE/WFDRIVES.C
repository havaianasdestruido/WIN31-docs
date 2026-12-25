//---------------------------------------------------------------------------
//
// wfdrives.c
//
// window procs and other stuff for the drive bar
//
//---------------------------------------------------------------------------

#define PUBLIC		 // avoid collision with shell.h
#include "winfile.h"
#include "treectl.h"
#include "lfn.h"
#include "wfcopy.h"
#include "winnet.h"


void NEAR PASCAL InvalidateDrive(HWND hwnd, int nDrive);
void NEAR PASCAL RectDrive(HWND hWnd, int nDrive, BOOL bFocusOn);
void NEAR PASCAL GetDriveRect(HWND hWnd, int nDrive, PRECT prc);
int  NEAR PASCAL DriveFromPoint(HWND hWnd, POINT pt);
void NEAR PASCAL DrawDrive(HDC hdc, int x, int y, int nDrive, BOOL bCurrent, BOOL bFocus);
int  NEAR PASCAL KeyToItem(HWND hWnd, WORD nDriveLetter);

void  NEAR PASCAL GetVolShareString(WORD wDrive, PSTR szStr);
void  NEAR PASCAL SetVolumeString(HWND hWnd, int nDrive);

void far pascal CheckEscapes(PSTR);

// create a new split tree window for the given drive
// and inherit all the properties of the current window
// the current directory is set to the DOS current directory
// for this drive.  note, this can be somewhat random given
// that windows does not keep this info for each app (it is
// global to the system)
//
// in:
//	iDrive	the driver number to create the window for
//	hWnd	the window to take all the properties from
//

void FAR PASCAL NewTree(int iDrive, HWND hWnd)
{
	HWND hwnd, hwndTree, hwndDir;
	char szDir[MAXPATHLEN * 2];
	int dxSplit;

	// make sure the floppy/net drive is still valid

	if (!CheckDrive(hWnd, iDrive))
		return;

	if (hWnd == hwndSearch)
		dxSplit = -1;
	else {
		hwndTree = HasTreeWindow(hWnd);
		hwndDir = HasDirWindow(hWnd);

		if (hwndTree && hwndDir)
			dxSplit = GetWindowWord(hWnd, GWW_SPLIT);
		else if (hwndDir)
			dxSplit = 0;
		else
			dxSplit = 10000;
	}

	// take all the attributes from the current window
	// (except the filespec, we may want to change this)
	wNewSort    = GetWindowWord(hWnd, GWW_SORT);
	wNewView    = GetWindowWord(hWnd, GWW_VIEW);
	wNewAttribs = GetWindowWord(hWnd, GWW_ATTRIBS);

	GetSelectedDirectory(iDrive + 1, szDir);
	AddBackslash(szDir);
	SendMessage(hWnd, FS_GETFILESPEC,  MAXPATHLEN, (LONG)(LPSTR)szDir+lstrlen(szDir));

	hwnd = CreateTreeWindow(szDir, CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, dxSplit);

	if (!hwnd)
		return;

	if (hwndTree = HasTreeWindow(hwnd))
		SendMessage(hwndTree, TC_SETDRIVE, FALSE, 0L);
}



void NEAR PASCAL SetVolumeString(HWND hWnd, int nDrive)
{
	PSTR pVol;
	char szVolShare[128];

	// clean up any old label

	if (pVol = (PSTR)GetWindowWord(hWnd, GWW_PSTRVOLUME)) {
		LocalFree((HANDLE)pVol);
	}

	GetVolShareString(nDrive, szVolShare);

	if (pVol = (PSTR)LocalAlloc(LPTR, lstrlen(szVolShare)+1))
		lstrcpy(pVol, szVolShare);

	SetWindowWord(hWnd, GWW_PSTRVOLUME, (WORD)pVol);
}



void NEAR PASCAL GetVolShareString(WORD wDrive, PSTR szStr)
{
	char szVolShare[128];

	GetVolShare(wDrive, szVolShare);
 	wsprintf(szStr, "%c: %s", wDrive + 'A', (LPSTR)szVolShare);
}


DWORD FAR PASCAL GetVolShareExtent(HWND hwndDrives)
{
	HDC hdc;
	char szVolShare[128];
	HFONT hOld;
	DWORD dw;

	lstrcpy(szVolShare, (LPSTR)(PSTR)GetWindowWord(hwndDrives, GWW_PSTRVOLUME));

	hdc = GetDC(hwndDrives);

	hOld = SelectObject(hdc, hFont);

	dw = GetTextExtent(hdc, szVolShare, lstrlen(szVolShare));

	if (hOld)
	  SelectObject(hdc, hOld);

	ReleaseDC(hwndDrives, hdc);

	return dw;
}


void NEAR PASCAL GetDriveRect(HWND hWnd, int nDrive, PRECT prc)
{
	RECT rc;
	int nDrivesPerRow;

	GetClientRect(hWnd, &rc);

	if (!dxDrive)		// avoid div by zero
		dxDrive++;

	nDrivesPerRow = rc.right / dxDrive;

	if (!nDrivesPerRow)	// avoid div by zero
		nDrivesPerRow++;

	prc->top = dyDrive * (nDrive / nDrivesPerRow);
	prc->bottom = prc->top + dyDrive;

	prc->left = dxDrive * (nDrive % nDrivesPerRow);
	prc->right = prc->left + dxDrive;
}

int NEAR PASCAL DriveFromPoint(HWND hWnd, POINT pt)
{
	RECT rc, rcDrive;
	int x, y, nDrive;

	GetClientRect(hWnd, &rc);

	x = 0;
	y = 0;
	nDrive = 0;

	for (nDrive = 0; nDrive < cDrives; nDrive++) {
		rcDrive.left = x;
		rcDrive.right = x + dxDrive;
		rcDrive.top = y;
		rcDrive.bottom = y + dyDrive;
		InflateRect(&rcDrive, -dyBorder, -dyBorder);

		if (PtInRect(&rcDrive, pt))
			return nDrive;

        	x += dxDrive;

		if (x + dxDrive > rc.right) {
			x = 0;
			y += dyDrive;
		}
	}

	return -1;	// no hit
}

void NEAR PASCAL InvalidateDrive(HWND hwnd, int nDrive)
{
    RECT rc;

    GetDriveRect(hwnd, nDrive, &rc);
    InvalidateRect(hwnd, &rc, TRUE);
}


//
// void NEAR PASCAL RectDrive(HWND hWnd, int nDrive, BOOL bDraw)
//
// draw the hilight rect around the drive to indicate that it is
// the target of a drop action.
//
// in:
//	hWnd	Drives window
//	nDrive	the drive to draw the rect around
//	bDraw	if TRUE, draw a rect around this drive
//		FALSE, erase the rect (draw the default rect)
//

void NEAR PASCAL RectDrive(HWND hWnd, int nDrive, BOOL bDraw)
{
	RECT rc, rcDrive;
	HBRUSH hBrush;
	HDC hdc;

	GetDriveRect(hWnd, nDrive, &rc);
	rcDrive = rc;
	InflateRect(&rc, -dyBorder, -dyBorder);

	if (bDraw) {

		hdc = GetDC(hWnd);

		if (hBrush = CreateSolidBrush(GetSysColor(COLOR_WINDOWTEXT))) {
		    FrameRect(hdc, &rc, hBrush);
		    DeleteObject(hBrush);
		}

		ReleaseDC(hWnd, hdc);

	} else {
		InvalidateRect(hWnd, &rcDrive, TRUE);
		UpdateWindow(hWnd);
	}
}

//
// void NEAR PASCAL DrawDrive(HDC hdc, int x, int y, int nDrive, BOOL bCurrent, BOOL bFocus)
//
// paint the drive icons in the standard state, given the
// drive with the focus and the current selection
//
// in:
//	hdc		dc to draw to
//	x, y		position to start (dxDrive, dyDrive are the extents)
//	nDrive		the drive to paint
//	bCurrent	draw as the current drive (pushed in)
//	bFocus		draw with the focus
//

void NEAR PASCAL DrawDrive(HDC hdc, int x, int y, int nDrive, BOOL bCurrent, BOOL bFocus)
{
	RECT rc;
	char szTemp[2];
	DWORD rgb;

	rc.left = x;
	rc.right = x + dxDrive;
	rc.top = y;
	rc.bottom = y + dyDrive;

	rgb = GetSysColor(COLOR_BTNTEXT);

	if (bCurrent) {
		HBRUSH hbr;

		if (hbr = CreateSolidBrush(GetSysColor(COLOR_HIGHLIGHT)))
		{
			if (bFocus) {
				rgb = GetSysColor(COLOR_HIGHLIGHTTEXT);
				FillRect(hdc, &rc, hbr);
			} else {
				InflateRect(&rc, -dyBorder, -dyBorder);
				FrameRect(hdc, &rc, hbr);
			}
			DeleteObject(hbr);
		}
	}

	if (bFocus)
		DrawFocusRect(hdc, &rc);


	szTemp[0] = (char)(chFirstDrive + rgiDrive[nDrive]);

	SetBkMode(hdc, TRANSPARENT);

	rgb = SetTextColor(hdc, rgb);
	TextOut(hdc, x + dxDriveBitmap+(dyBorder*6), y + (dyDrive - dyText) / 2, szTemp, 1);
	SetTextColor(hdc, rgb);

	BitBlt(hdc, x + 4*dyBorder, y + (dyDrive - dyDriveBitmap) / 2, dxDriveBitmap, dyDriveBitmap, 
		hdcMem, rgiDrivesOffset[nDrive], 2 * dyFolder, SRCCOPY);
}


// check net/floppy drives for validity, sets the net drive bitmap
// when the thing is not available
//
// note: IsTheDiskReallyThere() has the side effect of setting the
// current drive to the new disk if it is successful

BOOL FAR PASCAL CheckDrive(HWND hwnd, int nDrive)
{
    WORD err;
    char szDrive[5];
    int iDriveInd;

    szDrive[0] = (char)('A' + nDrive);
    szDrive[1] = ':';
    szDrive[2] = 0;

    // find index for this drive

    iDriveInd = 0;
    while ((iDriveInd < cDrives) && (rgiDrive[iDriveInd] != nDrive))
    	iDriveInd++;

    switch (IsNetDrive(nDrive)) {
    case 2:
	err = WNetRestoreConnection(hwnd, szDrive);
	if (err != WN_SUCCESS)
	  {
	    if (!(err == WN_CANCEL || err == WN_CONTINUE))
	      {
		WNetErrorText(err, szMessage, sizeof(szMessage));
		LoadString(hAppInstance, IDS_COPYERROR + FUNC_SETDRIVE, szTitle, sizeof(szTitle));
		MessageBox(hwnd, szMessage, szTitle, MB_OK | MB_ICONEXCLAMATION);
	      }

	    rgiDrivesOffset[iDriveInd] = dxDriveBitmap * 5;
	    InvalidateDrive(hwnd, iDriveInd);
	    return FALSE;
	  }

	  // fall through...

    case 1:
        rgiDrivesOffset[iDriveInd] = dxDriveBitmap * 4;
	InvalidateDrive(hwnd, iDriveInd);
	break;

    default:
	return IsTheDiskReallyThere(hwnd, szDrive, FUNC_SETDRIVE);
    }

    return TRUE;
}


VOID NEAR PASCAL DrivesDropObject(HWND hWnd, LPDROPSTRUCT lpds)
{
    int nDrive;
    char szPath[MAXPATHLEN * 2];
    PSTR pFrom;
    BOOL bIconic;

    bIconic = IsIconic(GetParent(hWnd));

    if (bIconic) {
UseCurDir:
	  SendMessage(GetParent(hWnd), FS_GETDIRECTORY, sizeof(szPath), (LONG)(LPSTR)szPath);
    } else {

	  nDrive = DriveFromPoint(hWnd, lpds->ptDrop);

	  if (nDrive < 0)
		  goto UseCurDir;
	  // this searches windows in the zorder then asks dos
	  // if nothing is found...

	  GetSelectedDirectory(rgiDrive[nDrive] + 1, szPath);
    }
    AddBackslash(szPath);			// add spec part
    lstrcat(szPath, szStarDotStar);

    pFrom = (PSTR)LOWORD(lpds->dwData);

    CheckEscapes(szPath);
    DMMoveCopyHelper(pFrom, szPath, fShowSourceBitmaps);

    if (!bIconic)
	    RectDrive(hWnd, nDrive, FALSE);
}


VOID NEAR PASCAL DrivesPaint(HWND hWnd, int nDriveFocus, int nDriveCurrent)
{
    RECT rc;
    int nDrive;
    char szPath[MAXPATHLEN * 2];

    HDC hdc;
    PAINTSTRUCT ps;
    DWORD dw;
    WORD dxAfterDrives;
    int x, y;
    HANDLE hOld;
    int cDriveRows, cDrivesPerRow;

    GetClientRect(hWnd, &rc);

    if (!rc.right)
	  return;

    hdc = BeginPaint(hWnd, &ps);

    hOld = SelectObject(hdc, hFont);

    cDrivesPerRow = rc.right / dxDrive;

    if (!cDrivesPerRow)
	  cDrivesPerRow++;

    cDriveRows = ((cDrives-1) / cDrivesPerRow) + 1;

    x = 0;
    y = 0;
    for (nDrive = 0; nDrive < cDrives; nDrive++) {

	  if (GetFocus() != hWnd)
		  nDriveFocus = -1;

	  DrawDrive(hdc, x, y, nDrive, nDriveCurrent == nDrive, nDriveFocus == nDrive);
	  x += dxDrive;

	  if (x + dxDrive > rc.right) {
		  x = 0;
		  y += dyDrive;
	  }
    }

    // now figure out where to put that stupid volume string

    lstrcpy(szPath, (PSTR)GetWindowWord(hWnd, GWW_PSTRVOLUME));

    dw = GetTextExtent(hdc, szPath, lstrlen(szPath));

    dxAfterDrives = rc.right - x;

    // does it fit after the drives in the last row?

    if (dxAfterDrives < LOWORD(dw)) {
	  x = dxText;				// no, flush left
	  y = rc.bottom - dyText - dyBorderx2;
    } else {
	  x += (dxAfterDrives - LOWORD(dw)) / 2;	// yes, centered
	  y = rc.bottom - (dyDrive + dyText) / 2;
    }

    SetBkMode(hdc, TRANSPARENT);

    TextOut(hdc, x, y, szPath, lstrlen(szPath));

    if (hOld)
      SelectObject(hdc, hOld);

    EndPaint(hWnd, &ps);
}

// set the current window to a new drive
//
//


void NEAR PASCAL DrivesSetDrive(HWND hWnd, int iDriveInd, int nDriveCurrent)
{
    char szPath[MAXPATHLEN * 2];

    HWND	    hwndTree;
    HWND	    hwndDir;

    InvalidateRect(hWnd, NULL, TRUE);

    // save the current directory on this drive for later so
    // we don't have to hit the drive to get the current directory
    // and other apps won't change this out from under us

    GetSelectedDirectory(0, szPath);
    SaveDirectory(szPath);

    // this also sets the current drive if successful

    if (!CheckDrive(hWnd, rgiDrive[iDriveInd]))
	return;

    // cause current tree read to abort if already in progress

    hwndTree = HasTreeWindow(GetParent(hWnd));
    if (hwndTree && GetWindowWord(hwndTree, GWW_READLEVEL)) {

	  // bounce any clicks on a drive that is currently being read

	  if (iDriveInd != nDriveCurrent)
		  bCancelTree = TRUE;
	  return;
    }

    // do again after in case a dialog cause the drive bar
    // to repaint

    InvalidateRect(hWnd, NULL, TRUE);

    // get this from our cache if possible

    GetSelectedDirectory(rgiDrive[iDriveInd] + 1, szPath);

    // set the drives window parameters and repaint

    SetWindowWord(hWnd, GWW_CURDRIVEIND, (WORD)iDriveInd);
    SetWindowWord(hWnd, GWW_CURDRIVEFOCUS, (WORD)iDriveInd);
    SetVolumeString(hWnd, rgiDrive[iDriveInd]);

    // this is set in TC_SETDRIVE as well but the FS_CHANGEDISPLAY
    // likes to have this set before for the UpdateStatus() call

    SetWindowWord(GetParent(hWnd), GWW_TYPE, rgiDrive[iDriveInd]);

    // reset the dir first to allow tree to steal data
    // if szPath is not valid the TC_SETDRIVE will reinit 
    // the files half (if there is no tree we are dicked)

    if (hwndDir = HasDirWindow(GetParent(hWnd))) {

	  AddBackslash(szPath);
	  SendMessage(hwndDir, FS_GETFILESPEC, MAXFILENAMELEN, (LONG)(LPSTR)szPath + lstrlen(szPath));
	  SendMessage(hwndDir, FS_CHANGEDISPLAY, CD_PATH_FORCE, (LONG)(LPSTR)szPath);

	  StripFilespec(szPath);
    }

    // do this before TC_SETDRIVE incase the tree read 
    // is aborted and lFreeSpace gets set to -2L

    lFreeSpace = -1L;	// force status info refresh

    // tell the tree control to do it's thing
    if (hwndTree)
	  SendMessage(hwndTree, TC_SETDRIVE, GetKeyState(VK_SHIFT) < 0, MAKELONG((PSTR)szPath, 0));
    else // at least resize things
    {
        RECT rc;
	    GetClientRect(GetParent(hWnd), &rc);
        ResizeWindows(GetParent(hWnd),rc.right+1,rc.bottom+1);
    }

    UpdateStatus(GetParent(hWnd));
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  DrivesWndProc() -                                                       */
/*                                                                          */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL DrivesWndProc(HWND hWnd, WORD wMsg, WORD wParam, LONG lParam)
{
  int nDrive, nDriveCurrent, nDriveFocus;
  RECT rc;
  static int nDriveDragging = -1;
  static int nDriveCapture = -1;

  nDriveCurrent = GetWindowWord(hWnd, GWW_CURDRIVEIND);
  nDriveFocus = GetWindowWord(hWnd, GWW_CURDRIVEFOCUS);

  switch (wMsg) {
      case WM_CREATE:
      	  {
	  int i;

  	  // Find the current drive, set the drive bitmaps

	  nDrive = GetWindowWord(GetParent(hWnd), GWW_TYPE);

	  SetVolumeString(hWnd, nDrive);

          for (i=0; i < cDrives; i++) {

      	      if (rgiDrive[i] == nDrive) {
	          SetWindowWord(hWnd, GWW_CURDRIVEIND, i);
	          SetWindowWord(hWnd, GWW_CURDRIVEFOCUS, i);
	      }

          }
          break;
	  }

      case WM_DESTROY:
      	  LocalFree(GetWindowWord(hWnd, GWW_PSTRVOLUME));
	  break;

      case WM_VKEYTOITEM:
          KeyToItem(hWnd, wParam);
          return -2L;
          break;

      case WM_KEYDOWN:
	  switch (wParam) {

	  case VK_ESCAPE:
		bCancelTree = TRUE;
		break;

	  case VK_F6:	// like excel
	  case VK_TAB:
		{
		HWND hwndTree, hwndDir;
                BOOL bDir;
                DWORD dwTemp;

		GetTreeWindows(GetParent(hWnd), &hwndTree, &hwndDir, NULL);

                // Check to see if we can change to the directory window

                bDir = (BOOL) hwndDir;
                if (bDir) {
                   HWND hwndLB; /* Local scope ONLY */

                   hwndLB = GetDlgItem (hwndDir,IDCW_LISTBOX);
                   if (hwndLB) {
                      SendMessage (hwndLB,LB_GETTEXT,0,(LONG)(LPSTR) &dwTemp);
                      bDir = (BOOL) dwTemp;
                   }
                }

		if (GetKeyState(VK_SHIFT) < 0) {
                   if (bDir)
                      SetFocus (hwndDir);
                   else
                      SetFocus (hwndTree ? hwndTree : hWnd);
		} else
                   SetFocus (hwndTree ? hwndTree : 
                             (bDir ? hwndDir : hWnd));
		break;
		}

	  case VK_RETURN:		// same as double click
		NewTree(rgiDrive[nDriveFocus], GetParent(hWnd));
        	break;

	  case VK_SPACE:		// same as single click
        	SendMessage(hWnd, FS_SETDRIVE, nDriveFocus, 0L);
        	break;

	  case VK_LEFT:
        	nDrive = max(nDriveFocus-1, 0);
        	break;

	  case VK_RIGHT:
        	nDrive = min(nDriveFocus+1, cDrives-1);
        	break;
	  }

	  if ((wParam == VK_LEFT) || (wParam == VK_RIGHT)) {

		SetWindowWord(hWnd, GWW_CURDRIVEFOCUS, nDrive);

		GetDriveRect(hWnd, nDriveFocus, &rc);
		InvalidateRect(hWnd, &rc, TRUE);
		GetDriveRect(hWnd, nDrive, &rc);
		InvalidateRect(hWnd, &rc, TRUE);
	  } else if ((wParam >= 'A') && (wParam <= 'Z'))
                KeyToItem(hWnd, wParam);

	  break;

      case FS_GETDRIVE:
      	  nDrive = DriveFromPoint(hWnd, MAKEPOINT(lParam));

	  if (nDrive < 0)
	  	nDrive = nDriveCurrent;

      	  return rgiDrive[nDrive] + 'A';

      case WM_DRAGMOVE:
	  #define lpds ((LPDROPSTRUCT)lParam)

	  nDrive = DriveFromPoint(hWnd, lpds->ptDrop);

#if 0
	  {
	  char buf[100];

	  wsprintf(buf, "WM_DRAGSELECT nDrive=%d nDriveDragging=%d\r\n", nDrive, nDriveDragging);
	  OutputDebugString(buf);
	  }
#endif
	  // turn off?

	  if ((nDrive != nDriveDragging) && (nDriveDragging >= 0)) {

		  RectDrive(hWnd, nDriveDragging, FALSE);
		  nDriveDragging = -1;
	  }

	  // turn on?

	  if ((nDrive >= 0) && (nDrive != nDriveDragging)) {
		  RectDrive(hWnd, nDrive, TRUE);
		  nDriveDragging = nDrive;
	  }

	  break;

      case WM_DRAGSELECT:
	  #define lpds ((LPDROPSTRUCT)lParam)

#if 0
	  {
	  char buf[100];

	  wsprintf(buf, "WM_DRAGSELECT wParam=%d\r\n", wParam);
	  OutputDebugString(buf);
	  }
#endif
      	  if (wParam) {
	      // entered, turn it on
	      nDriveDragging = DriveFromPoint(hWnd, lpds->ptDrop);
	      if (nDriveDragging >= 0)
	          RectDrive(hWnd, nDriveDragging, TRUE);
	  } else {
	      // leaving, turn it off
	      if (nDriveDragging >= 0)
		  RectDrive(hWnd, nDriveDragging, FALSE);
	  }

	  break;

      case WM_QUERYDROPOBJECT:
          /* Validate the format. */
	  #define lpds ((LPDROPSTRUCT)lParam)

	  // if (DriveFromPoint(hWnd, lpds->ptDrop) < 0)
	  //	return FALSE;

          switch (lpds->wFmt) {
          case DOF_EXECUTABLE:
          case DOF_DIRECTORY:
          case DOF_MULTIPLE:
          case DOF_DOCUMENT:
		return GetMoveCopyCursor();
	  default:
	        return FALSE;
          }
	  break;

      case WM_DROPOBJECT:
	  DrivesDropObject(hWnd, (LPDROPSTRUCT)lParam);
	  return TRUE;

      case WM_SETFOCUS:
	  SetWindowWord(GetParent(hWnd), GWW_LASTFOCUS, hWnd);
	  // fall through

      case WM_KILLFOCUS:

	  GetDriveRect(hWnd, nDriveFocus, &rc);
	  InvalidateRect(hWnd, &rc, TRUE);
          break;

      case WM_PAINT:
	  DrivesPaint(hWnd, nDriveFocus, nDriveCurrent);
	  break;

      // the following handlers deal with mouse actions on
      // the drive bar. they support the following:
      // 1) single click on a drive sets the window to that drive
      //    (on the upclick like regular buttons)
      // 2) double click on a drive creates a new window for
      //    that drive
      // 3) double click on empty area brings up
      //    the list of drive labels/share names
      //
      // since we see the up of the single click first we need to
      // wait the double click time to make sure we don't get the
      // double click. (we set a timer) since there is this
      // delay it is important to provide instant feedback
      // to the user by framing the drive when the mouse first hits it

      case WM_MDIACTIVATE:
          nDriveCapture = -1;	// invalidate any cross window drive actions
	  break;

      case WM_TIMER:

	  KillTimer(hWnd, wParam);	// single shot timer
	  if (nDriveCapture >= 0) {
	      // do the single click action
              SendMessage(hWnd, FS_SETDRIVE, nDriveCapture, 0L);
	      nDriveCapture = -1;
	  }
	  break;

      case WM_LBUTTONDOWN:

	  SetCapture(hWnd);	// make sure we see the WM_LBUTTONUP
          nDriveCapture = DriveFromPoint(hWnd, MAKEPOINT(lParam));

	  // provide instant user feedback
	  if (nDriveCapture >= 0)
	      RectDrive(hWnd, nDriveCapture, TRUE);
          break;

      case WM_LBUTTONUP:

          ReleaseCapture();
          nDrive = DriveFromPoint(hWnd, MAKEPOINT(lParam));

	  if (nDriveCapture >= 0) {
	      InvalidateDrive(hWnd, nDriveCapture);

	      if (nDrive == nDriveCapture)
	          SetTimer(hWnd, 1, GetDoubleClickTime(), NULL);
	  }
          break;

      case WM_LBUTTONDBLCLK:

          nDrive = DriveFromPoint(hWnd, MAKEPOINT(lParam));
          if (nDriveCapture == nDrive) {
              nDriveCapture = -1;	
	      // the double click is valid
	      if (nDrive >= 0)
                  NewTree(rgiDrive[nDrive], GetParent(hWnd));
	      else
	          PostMessage(hwndFrame, WM_COMMAND, IDM_DRIVESMORE, 0L);
	  }
	  // invalidate the single click action
	  // ie. don't let the timer do a FS_SETDRIVE
          nDriveCapture = -1;	
          break;

      case FS_SETDRIVE:
      	  // wParam	the drive index to set
	  // lParam	not used

	  DrivesSetDrive(hWnd, wParam, nDriveCurrent);
	  break;

      default:
          return DefWindowProc(hWnd, wMsg, wParam, lParam);
  }

  return 0L;
}

/* Returns nDrive if found, else -1 */
int NEAR PASCAL KeyToItem(HWND hWnd, WORD nDriveLetter)
{
    int nDrive;

    if (nDriveLetter > 'Z')
        nDriveLetter -= 'a';
    else
        nDriveLetter -= 'A';

    for (nDrive = 0; nDrive < cDrives; nDrive++) {
        if (rgiDrive[nDrive] == (int)nDriveLetter) {
    	    SendMessage(hWnd, FS_SETDRIVE, nDrive, 0L);
            return nDrive;
        }
    }
    return -1;
}
