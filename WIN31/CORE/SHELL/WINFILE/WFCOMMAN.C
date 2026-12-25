/****************************************************************************/
/*								   	    */
/*  WFCOMMAN.C -							    */
/*									    */
/*	Windows File System Command Proc				    */
/*									    */
/****************************************************************************/

#include "winfile.h"
#include "lfn.h"
#include "wfcopy.h"
#include <shellapi.h>
#include <winnet.h>


HWND NEAR PASCAL LocateDirWindow(PSTR pszPath, BOOL bDirOnly);

void NEAR PASCAL NotifySearchFSC(PSTR pszPath, WORD wFunction)
{
	char szPath[MAXPATHLEN];

	if (!hwndSearch)
		return;

	SendMessage(hwndSearch, FS_GETDIRECTORY, sizeof(szPath), (DWORD)(LPSTR)szPath);

	if (DRIVEID(pszPath) == DRIVEID(szPath)) {
	      SendMessage(hwndSearch, WM_FILESYSCHANGE, wFunction, 0L);
	}
}

void FAR PASCAL RedoDriveWindows(HWND hwndActive)
{
  HWND hwndT, hwndNext;
  RECT rc;

  cDrives = UpdateDriveList();	// updates rgiDrive[]
  InitDriveBitmaps();

  for (hwndT=GetWindow(hwndMDIClient, GW_CHILD); hwndT; hwndT=hwndNext)
    {
      hwndNext = GetWindow(hwndT, GW_HWNDNEXT);
      if (hwndT!=hwndActive && hwndT!=hwndSearch &&
	    !GetWindow(hwndT, GW_OWNER) && !IsIconic(hwndT))
	{
	  GetClientRect(hwndT, &rc);
	  SendMessage(hwndT, WM_SIZE, SIZENOMDICRAP,
		MAKELONG(rc.right, rc.bottom));
	  GetTreeWindows(hwndT, NULL, NULL, &hwndT);
	  InvalidateRect(hwndT, NULL, TRUE);
	}
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  LocateDirWindow() - 						    */
/*									    */
// bDirOnly	TRUE if pszPath does not contain a filespec
/*--------------------------------------------------------------------------*/

HWND NEAR PASCAL LocateDirWindow(PSTR pszPath, BOOL bDirOnly)
{
  register HWND hwndT;
  HWND hwndDir;
  PSTR pT2;
  char szTemp[MAXPATHLEN];
  char szPath[MAXPATHLEN];

  pT2 = pszPath;

  /* Only work with well-formed pathes. */
  if (lstrlen(pT2) < 3)
      return NULL;

#ifdef	DBCS
  if (IsDBCSLeadByte( pT2[0] ) || pT2[1] != ':')
      return NULL;
#else
  if (pT2[1] != ':')
      return NULL;
#endif

  lstrcpy(szPath, pT2);

  if (!bDirOnly)		// remove extension stuff
      StripFilespec(szPath);

  for (hwndT = GetWindow(hwndMDIClient, GW_CHILD);
       hwndT;
       hwndT = GetWindow(hwndT, GW_HWNDNEXT)) {

      if (hwndDir = HasDirWindow(hwndT)) {

	  // Get the Window's path information, remove the extension file spec

	  GetMDIWindowText(hwndT, szTemp, sizeof(szTemp));
	  StripFilespec(szTemp);

	  /* No need to worry about the window's filespec. */
	  if (!lstrcmpi(szTemp, szPath))
	      break;
      }
  }

  return hwndT;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  EnableFSC() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL EnableFSC()
{
    HWND hwnd;

    if (--cDisableFSC)
	return;

    for (hwnd = GetWindow(hwndMDIClient,GW_CHILD);
	 hwnd;
	 hwnd = GetWindow(hwnd,GW_HWNDNEXT))
      {
        // a tree or search window

	if (!GetWindow(hwnd, GW_OWNER) && GetWindowWord(hwnd,GWW_FSCFLAG))
	    SendMessage(hwnd,WM_FILESYSCHANGE,FSC_REFRESH,0L);
      }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DisableFSC() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL DisableFSC()
{
    cDisableFSC++;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ChangeFileSystem() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* There are two sources of FileSysChange messages.  They can be sent from
 * the 386 WinOldAp or they can be posted by WINFILE's callback function (i.e.
 * from Kernel).  In both cases, we are free to do processing at this point.
 * For posted messages, we have to free the buffer passed to us as well.
 *
 * we are really in the other tasks context when we get entered here.
 * (this routine should be in a DLL)
 *
 * the file names are partially qualified, they have at least a drive
 * letter and initial directory part (c:\foo\..\bar.txt) so our
 * QualifyPath() calls should work.
 */

void FAR PASCAL ChangeFileSystem(WORD wFunction, LPSTR lpszFile, LPSTR lpszTo)
{
  BOOL		bFree;
  HWND 		hwnd, hwndTC;
  HWND		hwndOld;
  char		szFrom[MAXPATHLEN];
  char		szTo[MAXPATHLEN];
  char		szTemp[MAXPATHLEN];
  char 		szPath[MAXPATHLEN + MAXPATHLEN];

  /* Kernel sets the high word of 'lpszFile' to NULL while Win386 doesn't. */
  if (HIWORD(lpszFile))
      bFree = FALSE;
  else {
      bFree = TRUE;
      lpszFile = (LPSTR)(PSTR)LOWORD(lpszFile);
  }

  OemToAnsi(lpszFile,szFrom);
  QualifyPath(szFrom);	// already partly qualified

  /* Handle cases where we're passed a DOS function number rather
   * than an FSC index (for the Kernel callback).
   */
  if (wFunction & 0x8000) {
      switch (wFunction & 0x7FFF) {
	  case 0x56:
	      wFunction = FSC_RENAME;
	      break;

	  case 0x3C:
	  case 0x5A:
	  case 0x5B:
	  case 0x6C:
	      wFunction = FSC_CREATE;
	      break;

	  case 0x41:
	      wFunction = FSC_DELETE;
	      break;

	  case 0x43:
	      wFunction = FSC_ATTRIBUTES;
	      break;

	  case 0x39:
	      wFunction = FSC_MKDIR;
	      break;

	  case 0x3A:
	      wFunction = FSC_RMDIR;
	      break;
      }
  }

  bFileSysChanging = TRUE;

  // as FSC messages come in from outside winfile
  // we set a timer, and when that expires we
  // refresh everything.  if another FSC comes in while
  // we are waiting on this timer we reset it so we
  // only refresh on the last operations.  this lets
  // the timer be much shorter

  if (cDisableFSC == 0 || bFSCTimerSet) {
  	if (bFSCTimerSet)
		KillTimer(hwndFrame, 1);		// reset the timer
	if (SetTimer(hwndFrame, 1, 1000, NULL)) {	// 1 second

		bFSCTimerSet = TRUE;
		if (cDisableFSC == 0)			// only disable once
		  	DisableFSC();
	}
  }

  switch (wFunction)
    {
      case FSC_RENAME:
	  OemToAnsi(lpszTo,szTo);
	  QualifyPath(szTo);	// already partly qualified

	  NotifySearchFSC(szFrom, wFunction);

	  /* Update the original directory window (if any). */
	  if (hwndOld = LocateDirWindow(szFrom, FALSE))
	      SendMessage(hwndOld, WM_FILESYSCHANGE, wFunction, (DWORD)(LPSTR)szFrom);

	  NotifySearchFSC(szTo, wFunction);

	  /* Update the new directory window (if any). */
	  if ((hwnd = LocateDirWindow(szTo, FALSE)) && (hwnd != hwndOld))
	      SendMessage(hwnd, WM_FILESYSCHANGE, wFunction, (DWORD)(LPSTR)szTo);

	  /* Are we renaming a directory? */
	  lstrcpy(szTemp, szTo);
	  FixAnsiPathForDos(szTemp);
	  if (GetFileAttributes(szTemp) & ATTR_DIR) {

		for (hwnd = GetWindow(hwndMDIClient, GW_CHILD);
	     	     hwnd;
	     	     hwnd = GetWindow(hwnd, GW_HWNDNEXT)) {

			if (hwndTC = HasTreeWindow(hwnd)) {

				// if the current selection is szFrom, we update the
				// selection after the rename occurs

				SendMessage(hwnd, FS_GETDIRECTORY, sizeof(szPath), (DWORD)(LPSTR)szPath);
				StripBackslash(szPath);

				// add the new name first

				SendMessage(hwndTC, WM_FILESYSCHANGE, FSC_MKDIR, (DWORD)(LPSTR)szTo);

				// update the selection if necessary, also
				// change the window text in this case to
				// reflect the new name

				if (!lstrcmpi(szPath, szFrom)) {
					SendMessage(hwndTC, TC_SETDIRECTORY, FALSE, (DWORD)(LPSTR)szTo);

					lstrcpy(szPath, szTo);

					// update the window title

					AddBackslash(szPath);
					SendMessage(hwnd, FS_GETFILESPEC, MAXPATHLEN, (DWORD)(LPSTR)szPath + lstrlen(szPath));
					// if (wTextAttribs & TA_LOWERCASE)
					//  	AnsiLower(szPath);

					SetMDIWindowText(hwnd, szPath);
				}

				SendMessage(hwndTC, WM_FILESYSCHANGE, FSC_RMDIR, (DWORD)(LPSTR)szFrom);
			}
		}
	  }
	  break;

      case FSC_RMDIR:
	  /* Close any open directory window. */
	  if ((hwnd = LocateDirWindow(szFrom, TRUE)) && !HasTreeWindow(hwnd))
	      SendMessage(hwnd, WM_CLOSE, 0, 0L);
	  /*** FALL THRU ***/

      case FSC_MKDIR:
          {
	  HWND hwnd;
	  HWND hwndTree;
	  /* Update the tree. */

	  for (hwnd = GetWindow(hwndMDIClient, GW_CHILD);
	       hwnd;
	       hwnd = GetWindow(hwnd, GW_HWNDNEXT)) {

		if (hwndTree = HasTreeWindow(hwnd)) {

	  		SendMessage(hwndTree, WM_FILESYSCHANGE, wFunction, (DWORD)(LPSTR)szFrom);
		}
	  }
	  }
	  /*** FALL THRU ***/

      case FSC_DELETE:
      case FSC_CREATE:
      case FSC_REFRESH:
      case FSC_ATTRIBUTES:

	  lFreeSpace = -1L;	// cause this stuff to be refreshed
      		
	  if (hwnd = LocateDirWindow(szFrom, FALSE))
	      SendMessage(hwnd, WM_FILESYSCHANGE, wFunction, (DWORD)(LPSTR)szFrom);

	  NotifySearchFSC(szFrom, wFunction);

	  break;
    }

  bFileSysChanging = FALSE;

  /* Free up Kernel's FSC message buffer. */
  if (bFree)
      LocalFree((HANDLE)LOWORD(lpszFile));
}

//
// HWND FAR PASCAL CreateTreeWindow(PSTR szPath, int x, int y, int dx, int dy, int dxSplit)
// 
// creates a tree window with all the extras
//
// in:
//	szPath	fully qualified ANSI path name WITH filespec
//	x, y	position
//	dx, dy	width/height (use CW_USEDEFAULTS if you desire)
//	dxSplit	split position of tree and dir windows, if this is
//		less than the threshold a tree will not be created,
//		if it is more then a dir will not be created.
//		0 to create a dir only
//		very large number for tree only
//		< 0 to have the split put in the middle
// returns:
//	the hwnd of the mdi child created
//

HWND FAR PASCAL CreateTreeWindow(PSTR szPath, int x, int y, int dx, int dy, int dxSplit)
{
	MDICREATESTRUCT MDICS;
	HWND hwnd;

	// this saves people from creating more windows than they should
	// note, when the mdi window is maximized many people don't reallize
	// how many windows they have openend.

	if (iNumWindows > 26) {
		LoadString(hAppInstance, IDS_WINFILE, szTitle, sizeof(szTitle));
		LoadString(hAppInstance, IDS_TOOMANYWINDOWS, szMessage, sizeof(szMessage));
		MessageBox(hwndFrame, szMessage, szTitle, MB_OK | MB_ICONEXCLAMATION);
		return NULL;
	}

	// if (wTextAttribs & TA_LOWERCASE)
	//	AnsiLower(szPath);

	// Create the Directory Tree window

	MDICS.szClass = szTreeClass;
	MDICS.szTitle = szPath;
	MDICS.hOwner = hAppInstance;

	MDICS.style = NULL;
	MDICS.x  = x;
	MDICS.y  = y;
	MDICS.cx = dx;
	MDICS.cy = dy;

	MDICS.lParam = MAKELONG(dxSplit, 0);	// pass the split parameter
						// on down

	if (HIWORD(SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L)))
	    MDICS.style |= WS_MAXIMIZE;

	hwnd = (HWND)SendMessage(hwndMDIClient, WM_MDICREATE, NULL, (DWORD)(LPMDICREATESTRUCT)&MDICS);

	if (!hwnd)
		return NULL;

	SetMDIWindowText(hwnd, szPath);
#if 0
	HMENU hMenu;
	hMenu = GetSystemMenu(hwnd, FALSE);
	AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
	AppendMenu(hMenu, MF_STRING, SC_SPLIT, "Sp&lit");
#endif

	return hwnd;
}



//
// HWND FAR PASCAL CreateDirWindow(register PSTR szPath, BOOL bStartUp)
//
// in:
//	szPath		fully qualified path with no filespec
//	bReplaceOpen	default replacement mode, shift always toggles this
//	hwndActive	active mdi child that we are working on
//			on open flag
// returns:
//	hwnd of window created or of existing dir window that we
//	activated or replaced if replace on open was active
//

HWND FAR PASCAL CreateDirWindow(register PSTR szPath, BOOL bReplaceOpen, HWND hwndActive)
{
	register HWND     hwndT;
	char szFileSpec[MAXPATHLEN];

	// shift toggels 'replace on open'

	if (GetKeyState(VK_SHIFT) < 0)
		bReplaceOpen = !bReplaceOpen;

  	/* Is a window with this path already open? */
	if (!bReplaceOpen && (hwndT = LocateDirWindow(szPath, TRUE)) && !HasTreeWindow(hwndT)) {

		SendMessage(hwndMDIClient, WM_MDIACTIVATE, hwndT, 0L);
      		if (IsIconic(hwndT))
	  		SendMessage(hwndT, WM_SYSCOMMAND, SC_RESTORE, 0L);
		return hwndT;
	}


	// Are we replacing the contents of the currently active child?

	if (bReplaceOpen) {

		// update the tree if necessary, before we throw on the filespec

		if (hwndT = HasTreeWindow(hwndActive))
			  SendMessage(hwndT, TC_SETDIRECTORY, FALSE, (LONG)(LPSTR)szPath);

		SendMessage(hwndActive, FS_GETFILESPEC, sizeof(szFileSpec), (LONG)(LPSTR)szFileSpec);

		AddBackslash(szPath);			// need to add this stuff to the path
		lstrcat(szPath, szFileSpec);

		SendMessage(GetDlgItem(hwndActive, IDCW_DIR), FS_CHANGEDISPLAY, CD_PATH, (LONG)(LPSTR)szPath);


		return hwndActive;
	}
     
	AddBackslash(szPath);			// default to all files
	lstrcat(szPath, szStarDotStar);

	return CreateTreeWindow(szPath, CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, 0);	// dir only tree window
}



void NEAR PASCAL OpenSelection(HWND hwndActive)
{
	PSTR p;
	BOOL bDir;
	WORD ret;
	HCURSOR hCursor;
	char szPath[MAXPATHLEN];
	HWND hwndTree, hwndDir, hwndDrives, hwndFocus;
	DWORD dwTemp;

	// Is the active MDI child minimized? if so restore it!

	if (IsIconic(hwndActive)) {
		SendMessage(hwndActive, WM_SYSCOMMAND, SC_RESTORE, 0L);
		return;
	}

	hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
	ShowCursor(TRUE);

	// set the current directory

	SetWindowDirectory();

	// get the relavant parameters

	GetTreeWindows(hwndActive, &hwndTree, &hwndDir, &hwndDrives);
	if (hwndTree || hwndDir)
		hwndFocus = GetTreeFocus(hwndActive);
	else
		hwndFocus = NULL;

	if (hwndDrives && hwndFocus == hwndDrives) {

		// open a drive by sending a <CR>

	 	SendMessage(hwndDrives, WM_KEYDOWN, VK_RETURN, 0L);

		goto OpenExit;
	}


	/* Get the first selected item. */
	dwTemp = SendMessage(hwndActive, FS_GETSELECTION, TRUE, 0L);
	p = (PSTR)LOWORD(dwTemp);
	bDir = (BOOL)HIWORD(dwTemp);

	if (!*p)
		goto OpenExit;

	GetNextFile(p, szPath, sizeof(szPath));
	LocalFree((HANDLE)p);

	if (!szPath[0])
	    goto OpenExit;

	if (bDir) {

		if (hwndDir && hwndFocus == hwndDir) {

			if (hwndTree)
				SendMessage(hwndTree, TC_EXPANDLEVEL, FALSE, 0L);

			CreateDirWindow(szPath, TRUE, hwndActive);

			SetFocus(hwndDir);	// undo some things that happen in TC_EXPANDLEVEL

		} else if (hwndTree) {

			// this came through because of
			// SHIFT open a dir only tree

	  		if (GetKeyState(VK_SHIFT) < 0) {
				CreateDirWindow(szPath, TRUE, hwndActive);
			} else {
				SendMessage(hwndTree, TC_TOGGLELEVEL, FALSE, 0L);
			}
		}


	} else {
#ifdef LFN
		if (IsLFNSelected())
		    goto OpenExit;
#endif
		QualifyPath(szPath);
		/* Attempt to spawn the selected file. */
		FixAnsiPathForDos(szPath);
		ret = ExecProgram(szPath, szNULL, NULL, (GetKeyState(VK_SHIFT) < 0));
		if (ret)
			MyMessageBox(hwndFrame, IDS_EXECERRTITLE, ret, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
		else if (bMinOnRun)
			PostMessage(hwndFrame, WM_SYSCOMMAND, SC_MINIMIZE, 0L);
	}

OpenExit:
	ShowCursor(FALSE);
	SetCursor(hCursor);
}




/*--------------------------------------------------------------------------*/
/*									    */
/*  AppCommandProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL AppCommandProc(register WORD wParam, LONG lParam)
{
  WORD		wFlags;
  BOOL		bMaxed;
  HMENU 	hMenu;
  DWORD 	dwTemp;
  register HWND hwndActive;
  FARPROC	lpfnDialog;
  BOOL		bTemp;
  HWND hwndT;
  char szPath[MAXPATHLEN];
  int ret;

  lpfnDialog = (FARPROC)NULL;

  dwTemp = SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L);
  bMaxed = HIWORD(dwTemp);
  hwndActive = (HWND)(LOWORD(dwTemp));

  dwContext = IDH_HELPFIRST + wParam;

  switch (wParam)
    {
      case IDM_SPLIT:
          SendMessage(hwndActive, WM_SYSCOMMAND, SC_SPLIT, 0L);
	  break;

      case IDM_TREEONLY:
      case IDM_DIRONLY:
      case IDM_BOTH:
      	   {
	   RECT rc;
	   int x;

      	   if (hwndActive != hwndSearch) {

		   GetClientRect(hwndActive, &rc);

		   if (wParam == IDM_DIRONLY)
		   	x = 0;
		   else if (wParam == IDM_TREEONLY)
		   	x = rc.right;
		   else
		   	x = rc.right / 2;

	  	   if (ResizeSplit(hwndActive, x))
		  	   SendMessage(hwndActive, WM_SIZE, SIZENOMDICRAP, MAKELONG(rc.right, rc.bottom));
	   }
	   break;
	   }

      case IDM_OPEN:
      	  if (GetKeyState(VK_MENU) < 0)
	  	PostMessage(hwndFrame, WM_COMMAND, IDM_ATTRIBS, 0L);
	  else
	      	OpenSelection(hwndActive);
	  break;

      case IDM_ASSOCIATE:
	  lpfnDialog = MakeProcInstance((FARPROC)AssociateDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(ASSOCIATEDLG), hwndFrame, lpfnDialog);
	  break;

      case IDM_SEARCH:
	  lpfnDialog = MakeProcInstance((FARPROC)SearchDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(SEARCHDLG), hwndFrame, lpfnDialog);
	  break;

      case IDM_RUN:
	  lpfnDialog = MakeProcInstance((FARPROC)RunDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(RUNDLG), hwndFrame, lpfnDialog);
	  break;

      case IDM_SELECT:

          // push the focus to the dir half so when they are done
	  // with the selection they can manipulate without undoing the
	  // selection.

      	  if (hwndT = HasDirWindow(hwndActive))
	  	SetFocus(hwndT);

	  lpfnDialog = MakeProcInstance((FARPROC)SelectDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(SELECTDLG), hwndFrame, lpfnDialog);
	  break;

      case IDM_MOVE:
      case IDM_COPY:
      case IDM_RENAME:
	  wSuperDlgMode = wParam;
	  lpfnDialog = MakeProcInstance((FARPROC)SuperDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(MOVECOPYDLG), hwndFrame, lpfnDialog);
	  break;

      case IDM_PRINT:
	  wSuperDlgMode = wParam;
	  lpfnDialog = MakeProcInstance((FARPROC)SuperDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(MYPRINTDLG), hwndFrame, lpfnDialog);
	  break;

      case IDM_DELETE:
	  wSuperDlgMode = wParam;
	  lpfnDialog = MakeProcInstance((FARPROC)SuperDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(DELETEDLG), hwndFrame, lpfnDialog);
	  break;

      case IDM_UNDELETE:

          if (lpfpUndelete) {
		SendMessage(hwndActive, FS_GETDIRECTORY, sizeof(szPath), (LONG)(LPSTR)szPath);
		StripBackslash(szPath);
	  	if ((*lpfpUndelete)(hwndActive, (LPSTR)szPath) == IDOK)
			RefreshWindow(hwndActive);
	  }
          break;

      case IDM_ATTRIBS:
      	  {
	  PSTR pSel, p;
	  int count;

	  // should do the multiple or single file properties

	  pSel = GetSelection(FALSE);

	  if (!pSel)
	  	break;

	  count = 0;
	  p = pSel;

	  while (p = GetNextFile(p, szPath, sizeof(szPath)))
	  	count++;

	  LocalFree((HANDLE)pSel);

	  if (count == 0)
	  	break;		// nothing selected

	  lpfnDialog = MakeProcInstance((FARPROC)AttribsDlgProc, hAppInstance);

	  if (count > 1)
		  DialogBox(hAppInstance, MAKEINTRESOURCE(MULTIPLEATTRIBSDLG), hwndFrame, lpfnDialog);
	  else	      
		  DialogBox(hAppInstance, MAKEINTRESOURCE(ATTRIBSDLG), hwndFrame, lpfnDialog);

	  break;
	  }

      case IDM_MAKEDIR:
	  lpfnDialog = MakeProcInstance((FARPROC)MakeDirDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(MAKEDIRDLG), hwndFrame, lpfnDialog);
	  break;

      case IDM_SELALL:
      case IDM_DESELALL:
          // FIX31: this code could be replace with calls to
	  // DSSetSelection()
	  {
	  int	    iSave;
	  HWND	    hwndLB;
	  HANDLE    hMem;
	  LPDTASTUFF lpDTA;

	  hwndActive = HasDirWindow(hwndActive);

	  if (!hwndActive)
	  	break;

	  hwndLB = GetDlgItem(hwndActive, IDCW_LISTBOX);

	  if (!hwndLB)
	  	break;

	  SendMessage(hwndLB, WM_SETREDRAW, FALSE, 0L);

	  iSave = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);
	  SendMessage(hwndLB, LB_SETSEL, (wParam == IDM_SELALL), -1L);

	  if (wParam == IDM_DESELALL)
	       SendMessage(hwndLB, LB_SETSEL, TRUE, (LONG)iSave);
	  else if (GetParent(hwndActive) != hwndSearch)
	    {
	      /* Is the first item the [..] directory? */
	      if (hMem = GetWindowWord(hwndActive, GWW_HDTA))
		{
		  lpDTA = (LPDTASTUFF)GlobalLock(hMem);
		  SendMessage(hwndLB, LB_GETTEXT, 0, (DWORD)(LPSTR)&dwTemp);
		  if (GETDTAPTR(lpDTA, dwTemp)->Attrib & ATTR_PARENT)
		      SendMessage(hwndLB, LB_SETSEL, 0, 0L);
		  GlobalUnlock(hMem);
		}
	    }
	  SendMessage(hwndLB, WM_SETREDRAW, TRUE, 0L);
	  InvalidateRect(hwndLB, NULL, FALSE);

	  /* Emulate a SELCHANGE notification. */
	  SendMessage(hwndActive, WM_COMMAND, 0, MAKELONG(hwndActive, LBN_SELCHANGE));

	  }
	  break;

      case IDM_EXIT:

          // SHIFT Exit saves settings, doesn't exit.

          if (GetKeyState(VK_SHIFT) < 0) {
	      SaveWindows(hwndFrame);
	      break;
	  }

	  if (iReadLevel) {
	      // don't exit now.  setting this variable will force the
	      // tree read to terminate and then post a close message 
	      // when it is safe
	      bCancelTree = 2;
	      break;
	  }

	  SetCurrentDirectory(szOriginalDirPath);

	  if (bSaveSettings)
	      SaveWindows(hwndFrame);

	  if (!bExitWindows)
	      return FALSE;

	  // this is the confirm shutdown dialog because we are the shell

	  LoadString(hAppInstance, IDS_ENDSESSION, szTitle, sizeof(szTitle));
	  LoadString(hAppInstance, IDS_ENDSESSIONMSG, szMessage, sizeof(szMessage));
	  if (MessageBox(NULL, szMessage, szTitle, MB_SYSTEMMODAL | MB_OKCANCEL | MB_ICONINFORMATION) == IDOK)
	      ExitWindows(NULL, 0);
	  break;

      case IDM_LABEL:
	  lpfnDialog = MakeProcInstance((FARPROC)DiskLabelDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(DISKLABELDLG), hwndFrame, lpfnDialog);
	  break;

      case IDM_DISKCOPY:

      	  if (nFloppies == 1) {
#ifdef JAPAN
	     int i;

	     for (i=0; i < cDrives; i++)
		if (IsRemovableDrive(rgiDrive[i]))
		    break;
	     iCurrentDrive = iFormatDrive = i;
#else
	     iCurrentDrive = iFormatDrive = rgiDrive[0];
#endif
	  } else {

 	  	wSuperDlgMode = wParam;
	  	lpfnDialog = MakeProcInstance((FARPROC)ChooseDriveDlgProc, hAppInstance);
	  	ret = DialogBox(hAppInstance, MAKEINTRESOURCE(CHOOSEDRIVEDLG), hwndFrame, lpfnDialog);
	  	FreeProcInstance(lpfnDialog);
	  	lpfnDialog = NULL;

	  	if (ret < 1)
	  		break;
	  }

	  if (bConfirmFormat) {
		LoadString(hAppInstance, IDS_DISKCOPYCONFIRMTITLE, szTitle, sizeof(szTitle));
		LoadString(hAppInstance, IDS_DISKCOPYCONFIRM, szMessage, sizeof(szMessage));
		if (MessageBox(hwndFrame, szMessage, szTitle, MB_ICONEXCLAMATION | MB_YESNO | MB_DEFBUTTON1) != IDYES)
			break;
	  }

	  if (CopyDiskette(hwndFrame, iCurrentDrive, iFormatDrive) <= 0) {
	      if (!bUserAbort) {
	          LoadString(hAppInstance, IDS_COPYDISKERR, szTitle, sizeof(szTitle));
	          LoadString(hAppInstance, IDS_COPYDISKERRMSG, szMessage, sizeof(szMessage));
	          MessageBox(hwndFrame, szMessage, szTitle, MB_OK | MB_ICONSTOP);
	      }
	  }
	  break;

      case IDM_FORMAT:
      	  FormatDiskette(hwndFrame);
	  break;

      case IDM_SYSDISK:
	  if (nFloppies == 1) {
#ifdef JAPAN
	      int i;

	      for (i=0; i < cDrives; i++)
		  if (IsRemovableDrive(rgiDrive[i]))
		      break;
	      iFormatDrive = i;
#else
	  /*** FIX30: This ASSUMEs that A: is the first floppy drive in the system! ***/
	      iFormatDrive = rgiDrive[0];
#endif

	      LoadString(hAppInstance, IDS_SYSDISK, szTitle, sizeof(szTitle));
	      LoadString(hAppInstance, IDS_SYSDISKRUSURE, szPath, sizeof(szPath));
	      wsprintf(szMessage, szPath, 'A'+iFormatDrive);
	      if (MessageBox(hwndFrame, szMessage, szTitle, MB_YESNO | MB_ICONEXCLAMATION) == IDNO)
	          break;
	  } else {
	      wSuperDlgMode = wParam;
	      lpfnDialog = MakeProcInstance((FARPROC)ChooseDriveDlgProc, hAppInstance);
	      if (DialogBox(hAppInstance, MAKEINTRESOURCE(CHOOSESYSDRIVEDLG), hwndFrame, lpfnDialog) < 1)
		  break;
	  }

	  bUserAbort = FALSE;

	  /* Display the Format dialog. */
  	  lpfnDialog = MakeProcInstance((FARPROC)ProgressDlgProc, hAppInstance);
	  hdlgProgress = CreateDialog(hAppInstance, MAKEINTRESOURCE(SYSDISKPROGRESSDLG), hwndFrame, (FARPROC)lpfnDialog);
	  if (!hdlgProgress)
	      goto SysDiskExit;

	  EnableWindow(hwndFrame, FALSE);

	  LoadString(hAppInstance, IDS_SYSDISKERR, szTitle, sizeof(szTitle));

	  if (MakeSystemDiskette(iFormatDrive, FALSE))
	    {
	       if (!bUserAbort) {
	         LoadString(hAppInstance, IDS_SYSDISKADDERR, szMessage, sizeof(szMessage));
	         MessageBox(hdlgProgress, szMessage, szTitle, MB_OK | MB_ICONSTOP);
	       }
	    }
SysDiskExit:
	  if (hdlgProgress)
	    {
	      EnableWindow(hwndFrame, TRUE);
	      DestroyWindow(hdlgProgress);
	      hdlgProgress = NULL;
	    }
	  break;

      case IDM_CONNECTIONS:
	  if (WNetGetCaps(WNNC_DIALOG) & WNNC_DLG_ConnectionDialog)
	    {
	      ret = WNetConnectionDialog(hwndFrame,WNTYPE_DRIVE);

	      if (ret == WN_SUCCESS)
		  UpdateConnections();
	      else if (ret == WN_NOT_SUPPORTED)
		  goto TryConnect;
	      else if (ret != WN_CANCEL) {
DealWithNetError:
	          WNetErrorText(ret, szMessage, sizeof(szMessage));
	          LoadString(hAppInstance, IDS_NETERR, szTitle, sizeof(szTitle));
	          MessageBox(hwndFrame, szMessage, szTitle, MB_OK | MB_ICONSTOP);
	      }
	    }
	  else
	    {
TryConnect:
	      lpfnDialog = MakeProcInstance((FARPROC)ConnectDlgProc, hAppInstance);
	      DialogBox(hAppInstance, MAKEINTRESOURCE(CONNECTDLG), hwndFrame, lpfnDialog);
	    }
	  break;


      case IDM_CONNECT:
	  ret = WNetConnectDialog(hwndFrame,WNTYPE_DRIVE);

	  if (ret == WN_SUCCESS)
		UpdateConnections();
	  else if (ret == WN_NOT_SUPPORTED)
	  	goto TryConnect;
	  else if (ret != WN_CANCEL)
	  	goto DealWithNetError;
	  break;

      case IDM_DISCONNECT:
	  ret = WNetDisconnectDialog(hwndFrame,WNTYPE_DRIVE);
	  
	  if (ret == WN_SUCCESS)
	  	UpdateConnections();
	  else if (ret == WN_NOT_SUPPORTED)
	  	goto TryConnect;
	  else if (ret != WN_CANCEL)
	  	goto DealWithNetError;

	  break;

      case IDM_EXPONE:
      	  if (hwndT = HasTreeWindow(hwndActive))
		  SendMessage(hwndT, TC_EXPANDLEVEL, FALSE, 0L);
	  break;

      case IDM_EXPSUB:
      	  if (hwndT = HasTreeWindow(hwndActive))
		  SendMessage(hwndT, TC_EXPANDLEVEL, TRUE, 0L);
	  break;

      case IDM_EXPALL:
      	  if (hwndT = HasTreeWindow(hwndActive))
		  SendMessage(hwndT, TC_SETDRIVE, TRUE, 0L);
	  break;

      case IDM_COLLAPSE:
      	  if (hwndT = HasTreeWindow(hwndActive))
		  SendMessage(hwndT, TC_COLLAPSELEVEL, 0, 0L);
	  break;

      case IDM_VNAME:
	  wFlags = VIEW_NAMEONLY | (GetWindowWord(hwndActive, GWW_VIEW) & VIEW_PLUSES);
	  wParam = CD_VIEW;
	  goto ChangeDisplay;

      case IDM_VDETAILS:
	  wFlags = VIEW_EVERYTHING | (GetWindowWord(hwndActive, GWW_VIEW) & VIEW_PLUSES);
	  wParam = CD_VIEW;
	  goto ChangeDisplay;

      case IDM_VOTHER:
	  lpfnDialog = MakeProcInstance((FARPROC)OtherDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(OTHERDLG), hwndFrame, lpfnDialog);
	  break;

      case IDM_BYNAME:
      case IDM_BYTYPE:
      case IDM_BYSIZE:
      case IDM_BYDATE:
      	  wFlags = (wParam - IDM_BYNAME) + IDD_NAME;
	  wParam = CD_SORT;

ChangeDisplay:

	  if (hwndT = HasDirWindow(hwndActive))	{
		  SendMessage(hwndT, FS_CHANGEDISPLAY, wParam, MAKELONG(wFlags, 0));
	  } else if (hwndActive == hwndSearch) {
	  	SetWindowWord(hwndActive, GWW_VIEW, wFlags);
	    SendMessage(hwndSearch, FS_CHANGEDISPLAY, CD_VIEW, 0L);
	  }

	  break;

      case IDM_VINCLUDE:
	  lpfnDialog = MakeProcInstance((FARPROC)IncludeDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(INCLUDEDLG), hwndFrame, lpfnDialog);
	  break;

      case IDM_CONFIRM:
	  lpfnDialog = MakeProcInstance((FARPROC)ConfirmDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(CONFIRMDLG), hwndFrame, lpfnDialog);
	  break;


      case IDM_STATUSBAR:
	  {
	  RECT	    rc;

	  bTemp = bStatusBar = !bStatusBar;
	  WritePrivateProfileBool(szStatusBar, bStatusBar);

	  GetClientRect(hwndFrame, &rc);
	  SendMessage(hwndFrame, WM_SIZE, SIZENORMAL, MAKELONG(rc.right, rc.bottom));
	  UpdateStatus(hwndActive);
	  InvalidateRect(hwndFrame, NULL, TRUE);

	  goto CHECK_OPTION;

	  break;
	  }

      case IDM_FONT:
	  dwContext = IDH_FONT;
      	  NewFont();
	  break;

      case IDM_ADDPLUSES:
          {
	  HWND hwnd;
	  WORD view;

	  if (!(hwnd = HasTreeWindow(hwndActive)))
	  	break;

	  // toggle pluses view bit
	  
	  view = GetWindowWord(hwndActive, GWW_VIEW) ^ VIEW_PLUSES;

	  SetWindowWord(hwndActive, GWW_VIEW, view);
	  
	  if (view & VIEW_PLUSES) {
		// need to reread the tree to do this

		SendMessage(hwndActive, FS_GETDIRECTORY, sizeof(szPath), (LONG)(LPSTR)szPath);
		SendMessage(hwnd, TC_SETDRIVE, FALSE, MAKELONG((PSTR)szPath, 0));
	  } else {
		// repaint only
		InvalidateRect(hwnd, NULL, FALSE);
	  }

	  bTemp = view & VIEW_PLUSES;
	  goto CHECK_OPTION;
	  }

      case IDM_SAVESETTINGS:
	  bTemp = bSaveSettings = !bSaveSettings;
	  WritePrivateProfileBool(szSaveSettings, bSaveSettings);
	  goto CHECK_OPTION;

      case IDM_MINONRUN:
	  bTemp = bMinOnRun = !bMinOnRun;
	  WritePrivateProfileBool(szMinOnRun, bMinOnRun);

CHECK_OPTION:
	  /* Check/Uncheck the menu item. */
	  hMenu = GetSubMenu(GetMenu(hwndFrame), IDM_OPTIONS + bMaxed);
	  CheckMenuItem(hMenu, wParam, (bTemp ? MF_CHECKED : MF_UNCHECKED));
	  break;

      case IDM_NEWWINDOW:
	  NewTree((int)SendMessage(hwndActive, FS_GETDRIVE, 0, 0L) - 'A', hwndActive);
      	  break;

      case IDM_CASCADE:
	  SendMessage(hwndMDIClient, WM_MDICASCADE, NULL, 0L);
	  break;

      case IDM_TILE:
	  SendMessage(hwndMDIClient, WM_MDITILE, GetKeyState(VK_SHIFT) < 0 ? 0 : 1, 0L);
	  break;

      case IDM_ARRANGE:
	  SendMessage(hwndMDIClient, WM_MDIICONARRANGE, NULL, 0L);
	  break;

      case IDM_REFRESH:
	{
	  int i;
#define NUMDRIVES (sizeof(rgiDrive)/sizeof(rgiDrive[0]))
	  int rgiSaveDrives[NUMDRIVES];

	  for (i=0; i<NUMDRIVES; ++i)
	      rgiSaveDrives[i] = rgiDrive[i];

	  for (i = 0; i < iNumExtensions; i++) {
	   	(extensions[i].ExtProc)(hwndFrame, FMEVENT_USER_REFRESH, 0L);
	  }

	  InvalidateVolTypes();
      	  RefreshWindow(hwndActive);

	  /* If any drive has changed, then we must resize all drive windows
	   * (done by sending the WM_SIZE below) and invalidate them so that
	   * they will reflect the current status
	   */
	  for (i=0; i<NUMDRIVES; ++i)
	    {
	      if (rgiDrive[i] != rgiSaveDrives[i])
		{
		  RedoDriveWindows(hwndActive);
		  break; /* Break out of the for loop */
		}
	    }

	  lFreeSpace = -1L;		// update free space
	  UpdateStatus(hwndActive);
	  break;
	}

      case IDM_HELPINDEX:
	  wFlags = HELP_INDEX;
	  goto ACPCallHelp;

      case IDM_HELPKEYS:
	  wFlags = HELP_PARTIALKEY;
	  goto ACPCallHelp;

      case IDM_HELPHELP:
	  wFlags = HELP_HELPONHELP;
	  goto ACPCallHelp;

ACPCallHelp:
	  SetCurrentDirectory(szOriginalDirPath);
	  if (!WinHelp(hwndFrame, szWinfileHelp, wFlags, (LONG)(LPSTR)szNULL)) {
                MyMessageBox(hwndFrame, IDS_WINFILE, IDS_WINHELPERR, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
          }      
	  break;

      case IDM_ABOUT:
      	  LoadString(hAppInstance, IDS_WINFILE, szTitle, sizeof(szTitle));
      	  ShellAbout(hwndFrame, szTitle, NULL, NULL);
	  break;

      case IDM_DRIVESMORE:
	  lpfnDialog = MakeProcInstance((FARPROC)DrivesDlgProc, hAppInstance);
	  DialogBox(hAppInstance, MAKEINTRESOURCE(DRIVEDLG), hwndFrame, lpfnDialog);
	  break;

      default:
      	  {
	  int i;

	  for (i = 0; i < iNumExtensions; i++) {
	  	WORD delta = extensions[i].Delta;

	  	if ((wParam >= delta) && (wParam < delta + 100)) {
			(extensions[i].ExtProc)(hwndFrame, wParam - delta, 0L);
			break;
		}
	  }

	  }
	  return FALSE;
    }

  if (lpfnDialog)
      FreeProcInstance(lpfnDialog);

  return TRUE;
}
