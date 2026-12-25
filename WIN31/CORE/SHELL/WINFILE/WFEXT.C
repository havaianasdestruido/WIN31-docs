//-------------------------------------------------------------------------
// File Manager Extensions support routines
//
//
// radical
//
//-------------------------------------------------------------------------

#include "winfile.h"
#include "winnet.h"


LONG NEAR PASCAL GetExtSelection(
	HWND hWnd, 
	WORD wItem, 
	LPFMS_GETFILESEL lpSel, 
	BOOL bSearch,
	BOOL bGetCount,
	BOOL bLFNAware)
{
	HANDLE hDTA;
	LPDTASTUFF lpDTA;
	LPDTASEARCH lpDTASearch, lpDTATemp;
	int count, sel_ind, i;
	HWND hwndLB;
	HWND hwndTmp;
	DWORD dwTemp;
	char szPath[MAXPATHLEN];
	FMS_GETFILESEL file;

	if (bGetCount)
		lpSel = &file;

	if (bSearch) {
		hDTA = GetWindowWord(hWnd, GWW_HDTASEARCH);
		lpDTASearch = (LPDTASEARCH)GlobalLock(hDTA);
		hwndLB = GetDlgItem(hWnd, IDCW_LISTBOX);
	} else {
		if (!(hwndTmp = HasDirWindow(hWnd)))
		    return(0);
		if (!(hDTA = GetWindowWord(hwndTmp, GWW_HDTA)))
		    return(0);

		hwndLB = GetDlgItem(hwndTmp, IDCW_LISTBOX);
		lpDTA = (LPDTASTUFF)GlobalLock(hDTA);
	}

	count = (WORD)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

	sel_ind = 0;		// index of current selected item

	for (i = 0; i < count; i++) {

		if ((BOOL)SendMessage(hwndLB, LB_GETSEL, i, 0L)) {

			if (bSearch) {
				
				lpDTATemp = &(lpDTASearch[(int)SendMessage(hwndLB, LB_GETITEMDATA, i, 0L)]);

				SendMessage(hwndLB, LB_GETTEXT, i, (DWORD)(LPSTR)szPath);
				lpSel->bAttr = lpDTATemp->Attrib;
				lpSel->wTime = lpDTATemp->Time;
				lpSel->wDate = lpDTATemp->Date;
				lpSel->dwSize = lpDTATemp->Length;
			} else {

				SendMessage(hwndLB, LB_GETTEXT, i, (LONG)(LPSTR)&dwTemp);

				if (GETDTAPTR(lpDTA, dwTemp)->Attrib & ATTR_PARENT)
					continue;

				SendMessage(hWnd, FS_GETDIRECTORY, sizeof(szPath), (LONG)(LPSTR)szPath);
				lstrcat(szPath, GETDTAPTR(lpDTA, dwTemp)->szName);
				lpSel->bAttr = GETDTAPTR(lpDTA, dwTemp)->Attrib;
				lpSel->wTime = GETDTAPTR(lpDTA, dwTemp)->Time;
				lpSel->wDate = GETDTAPTR(lpDTA, dwTemp)->Date;
				lpSel->dwSize = GETDTAPTR(lpDTA, dwTemp)->Length;
			}
			// skip LFN stuff for non LFN aware dudes!

			if (!bLFNAware && (lpSel->bAttr & ATTR_LFN))
				continue;

			FixAnsiPathForDos(szPath);
			lstrcpy(lpSel->szName, szPath);

			if (!bGetCount) {

				if (wItem == (WORD)sel_ind)
					goto BailOutDude;
			}

			sel_ind++;
		}
	}

BailOutDude:
	GlobalUnlock(hDTA);

	return (LONG)sel_ind;
}



LONG NEAR PASCAL GetDriveInfo(HWND hwnd, LPFMS_GETDRIVEINFO lpSel)
{
	char szPath[MAXPATHLEN];
	char szVol[14];

	// this has to work for hwnd a tree or search window

	SendMessage(hwnd, FS_GETDIRECTORY, sizeof(szPath), (LONG)(LPSTR)szPath);
	StripBackslash(szPath);
	FixAnsiPathForDos(szPath);

	lstrcpy(lpSel->szPath, szPath);
	lpSel->dwTotalSpace = lTotalSpace;
	lpSel->dwFreeSpace = lFreeSpace;
	GetVolumeLabel(szPath[0] - 'A', szVol, TRUE);
	// strip bogus [ ] stuff
	szVol[lstrlen(szVol) - 1] = 0;
	lstrcpy(lpSel->szVolume, szVol + 1);
	szPath[2] = 0;
	if (WFGetConnection(szPath, lpSel->szShare, FALSE) != WN_SUCCESS)
		lpSel->szShare[0] = 0;

	return 1L;
}


void FAR PASCAL FreeExtensions()
{
	int i;
	HMENU hMenuFrame;
	int iMax;

	hMenuFrame = GetMenu(hwndFrame);
        iMax = HIWORD(SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L));

	for (i = 0; i < iNumExtensions; i++) {
		(extensions[i].ExtProc)(NULL, FMEVENT_UNLOAD, 0L);
		DeleteMenu(hMenuFrame, IDM_EXTENSIONS + iMax, MF_BYPOSITION);
		FreeLibrary(extensions[i].hModule);
	}
	iNumExtensions = 0;
}


LONG FAR PASCAL ExtensionMsgProc(WORD wMsg, WORD wParam, LONG lParam)
{
	HWND hwndActive;
	HWND hwndTree, hwndDir, hwndDrives, hwndFocus;

	hwndActive = (HWND)SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L);
	GetTreeWindows(hwndActive, &hwndTree, &hwndDir, &hwndDrives);

	switch (wMsg) {

	case FM_RELOAD_EXTENSIONS:
		SendMessage(hwndFrame, WM_CANCELMODE, 0, 0L);
		FreeExtensions();
		InitExtensions();
		DrawMenuBar(hwndFrame);
		break;

	case FM_GETFOCUS:
		// wParam	unused
		// lParam	unused
		// return	window tyep with focus

		if (hwndActive == hwndSearch)
			return FMFOCUS_SEARCH;

		hwndFocus = GetTreeFocus(hwndActive);

		if (hwndFocus == hwndTree)
			return FMFOCUS_TREE;
		else if (hwndFocus == hwndDir)
			return FMFOCUS_DIR;
		else if (hwndFocus == hwndDrives)
			return FMFOCUS_DRIVES;
		break;

	case FM_GETDRIVEINFO:
		// wParam	unused
		// lParam	LPFMS_GETDRIVEINFO structure to be filled in

		return GetDriveInfo(hwndActive, (LPFMS_GETDRIVEINFO)lParam);

		break;

	case FM_REFRESH_WINDOWS:
		// wParam	0 refresh the current window
		//		non zero refresh all windows
		// lParam	unused

		if (wParam == 0)
			RefreshWindow(hwndActive);
		else {
			HWND hwndT, hwndNext;

			hwndT = GetWindow(hwndMDIClient, GW_CHILD);
			while (hwndT) {
				hwndNext = GetWindow(hwndT, GW_HWNDNEXT);
				if (!GetWindow(hwndT, GW_OWNER))
					RefreshWindow(hwndT);
				hwndT = hwndNext;
			}
		}
		lFreeSpace = -1L;
		UpdateStatus(hwndActive);
		break;

	case FM_GETSELCOUNT:
	case FM_GETSELCOUNTLFN:
		// wParam	unused
		// lParam	unused
		// return	# of selected items

	case FM_GETFILESEL:
	case FM_GETFILESELLFN:
		// wParam	index of selected item to get
		// lParam	LPFMS_GETFILESEL structure to be filled in

		if (hwndActive != hwndSearch && !hwndDir)
			return 0L;

		// note, this uses the fact that LFN messages are odd!

		return GetExtSelection(hwndActive, wParam, (LPFMS_GETFILESEL)lParam, 
				hwndActive == hwndSearch, (wMsg & ~1) == FM_GETSELCOUNT, 
				(BOOL)(wMsg & 1));
	}
}
