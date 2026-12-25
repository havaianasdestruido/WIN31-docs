/****************************************************************************/
/*									    */
/*  WFDLGS.C -								    */
/*									    */
/*	Windows File System Dialog procedures				    */
/*									    */
/****************************************************************************/

#include "winfile.h"
#include "winnet.h"
#include "lfn.h"
#include "wfcopy.h"
#include "version.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  ChooseDriveDlgProc() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL ChooseDriveDlgProc(register HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  char szDrive[5];

  switch (wMsg)
    {
      case WM_INITDIALOG:
          {
	  int	i;
	  HWND	hwndLB;
	  lstrcpy(szDrive, "A:");

	  hwndLB = GetDlgItem(hDlg, IDD_DRIVE);

	  switch (wSuperDlgMode)
	    {
	      case IDM_SYSDISK:
	      case IDM_DISKCOPY:
FillFloppies:
		  for (i = 0; i < cDrives; i++) {
		      if (IsRemovableDrive(rgiDrive[i])) {
			  szDrive[0] = (char)('A'+rgiDrive[i]);
			  SendMessage(hwndLB, CB_ADDSTRING, 0, (DWORD)(LPSTR)szDrive);
		      }
		  }
		  if (wSuperDlgMode == IDM_DISKCOPY && hwndLB == GetDlgItem(hDlg, IDD_DRIVE)) {
			  SendMessage(hwndLB, CB_SETCURSEL, 0, 0L);
			  hwndLB = GetDlgItem(hDlg, IDD_DRIVE1);
			  goto FillFloppies;
		  }
		  break;

	      case IDM_DISCONNECT:
		  for (i=0; i < cDrives; i++)
		    {
		      wParam = rgiDrive[i];
		      if (!IsCDRomDrive(wParam))
			{
			  char szTemp[80];

			  szTemp[0] = (char)('A' + wParam);
			  szTemp[1] = ':';
			  szTemp[2] = 0;
			  lstrcpy(szDrive,szTemp);
			  szTemp[2] = ' ';

			  if (WFGetConnection(szDrive, szTemp+3, FALSE) != WN_SUCCESS)
			      continue;

			  SendMessage(hwndLB, LB_ADDSTRING, 0, (DWORD)(LPSTR)szTemp);
			}
		    }
		  SendMessage(hwndLB,LB_SETCURSEL,0,0L);
		  return TRUE;
	    }
	  SendMessage(hwndLB, CB_SETCURSEL, 0, 0L);
	  break;
	  }

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDOK:
	          {
		  char szTemp[80];

		  if (wSuperDlgMode == IDM_DISCONNECT)
		    {
		      wParam = (WORD)SendDlgItemMessage(hDlg,IDD_DRIVE,
							LB_GETCURSEL,0,0L);
		      SendDlgItemMessage(hDlg,IDD_DRIVE,LB_GETTEXT,wParam,(DWORD)(LPSTR)szTemp);
		    }
		  else
		      GetDlgItemText(hDlg, IDD_DRIVE, szTemp, sizeof(szTemp) - 1);

		  iFormatDrive = (int)(szTemp[0] - 'A');

		  if (wSuperDlgMode == IDM_DISKCOPY) {
		      GetDlgItemText(hDlg, IDD_DRIVE1, szTemp, sizeof(szTemp) - 1);
		      iCurrentDrive = (int)(szTemp[0] - 'A');
		  }

		  EndDialog(hDlg, TRUE);
		  break;
		  }

	      case IDCANCEL:
		  EndDialog(hDlg, FALSE);
		  break;

	      default:
		  return FALSE;
	    }
	  break;

       default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
     }
  return TRUE;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DiskLabelDlgProc() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL DiskLabelDlgProc(register HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  char szOldVol[13];
  char szNewVol[13];

  switch (wMsg)
    {
      case WM_INITDIALOG:

	  /* Get the current volume label */

	  szNewVol[0] = (char)(GetSelectedDrive() + 'A');
	  szNewVol[1] = ':';
	  szNewVol[2] = '\0';
	  if (!IsTheDiskReallyThere(hDlg, szNewVol, FUNC_LABEL))
	    {
	      EndDialog(hDlg, FALSE);
	      break;
	    }

	  GetVolumeLabel(szNewVol[0]-'A', szOldVol, FALSE);
	  OemToAnsi(szOldVol, szOldVol);

	  /* Display the current volume label. */
	  SetDlgItemText(hDlg, IDD_NAME, szOldVol);
	  SendDlgItemMessage(hDlg, IDD_NAME, EM_LIMITTEXT, sizeof(szNewVol)-2, 0L);
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;
	      	
	      case IDCANCEL:
		  EndDialog(hDlg, FALSE);
		  break;

	      case IDOK:
	          {
		  HWND hwnd;
		  BOOL bOldVolExists;

		  GetVolumeLabel(GetSelectedDrive(), szOldVol, FALSE);
	      	
		  bOldVolExists = (szOldVol[0] != NULL);
		  GetDlgItemText(hDlg, IDD_NAME, szNewVol, sizeof(szNewVol));

		  if (SetVolumeLabel(GetSelectedDrive(), bOldVolExists, szNewVol)) {
		      GetWindowText(hDlg, szTitle, sizeof(szTitle));
		      LoadString(hAppInstance, IDS_LABELDISKERR, szMessage, sizeof(szMessage));
		      MessageBox(hDlg, szMessage, szTitle, MB_OK | MB_ICONSTOP);
		      EndDialog(hDlg, FALSE);
		      break;
		  }

		  for (hwnd = GetWindow(hwndMDIClient, GW_CHILD);
	     	       hwnd;
	     	       hwnd = GetWindow(hwnd, GW_HWNDNEXT)) {

			// refresh windows on this drive

		        if (GetSelectedDrive() == (int)GetWindowWord(hwnd, GWW_TYPE))
				SendMessage(hwnd, FS_CHANGEDRIVES, 0, 0L);

		  }
		  EndDialog(hDlg, TRUE);
		  break;
		  }

	      default:
		  return FALSE;
	    }
	  break;

       default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
     }
  return TRUE;
}


int FAR PASCAL FormatDiskette(HWND hwnd)
{
	FARPROC	lpfnDialog;
	int res;
	DWORD dwSave;

	// in case current drive is on floppy

	GetSystemDirectory(szMessage, sizeof(szMessage));
	SetCurrentDirectory(szMessage);

	dwSave = dwContext;
	dwContext = IDH_FORMAT;
	lpfnDialog = MakeProcInstance((FARPROC)FormatDlgProc, hAppInstance);
	res = DialogBox(hAppInstance, MAKEINTRESOURCE(FORMATDLG), hwnd, lpfnDialog);
	FreeProcInstance(lpfnDialog);
	dwContext = dwSave;

	return res;
}



WORD fFormatFlags = 0;
WORD nLastDriveInd = 0;

void NEAR PASCAL FillDriveCapacity(HWND hDlg, int nDrive)
{
	int count, cap;

	SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_RESETCONTENT, 0, 0L);

	cap = GetDriveCapacity(nDrive);

	count = 0;	// index of each string, since we are inserting at the end

	// 3.5 (720 1.44 2.88
	if ((cap >= 3) && (cap <= 5)) {

		// 1.44

		LoadString(hAppInstance, IDS_144MB, szTitle, sizeof(szTitle));
		SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_INSERTSTRING, count, (DWORD)(LPSTR)szTitle);
		SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_SETITEMDATA, count++, MAKELONG(IDS_144MB,0));

		// 720

		LoadString(hAppInstance, IDS_720KB, szTitle, sizeof(szTitle));
		SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_INSERTSTRING, count, (DWORD)(LPSTR)szTitle);
		SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_SETITEMDATA, count++, MAKELONG(IDS_720KB,0));

		if (cap == 5) {	// 2.88
			LoadString(hAppInstance, IDS_288MB, szTitle, sizeof(szTitle));
			SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_INSERTSTRING, count, (DWORD)(LPSTR)szTitle);
			SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_SETITEMDATA, count++, MAKELONG(IDS_288MB,0));
		}
	} else if ((cap >= 1) && (cap <= 2)) {

		// 1.2

		LoadString(hAppInstance, IDS_12MB, szTitle, sizeof(szTitle));
		SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_INSERTSTRING, count, (DWORD)(LPSTR)szTitle);
		SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_SETITEMDATA, count++, MAKELONG(IDS_12MB,0));

		// 360

		LoadString(hAppInstance, IDS_360KB, szTitle, sizeof(szTitle));
		SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_INSERTSTRING, count, (DWORD)(LPSTR)szTitle);
		SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_SETITEMDATA, count++, MAKELONG(IDS_360KB,0));
	} else {
		// device cap

		LoadString(hAppInstance, IDS_DEVICECAP, szTitle, sizeof(szTitle));
		SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_INSERTSTRING, count, (DWORD)(LPSTR)szTitle);
		SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_SETITEMDATA, count, MAKELONG(IDS_DEVICECAP, 0));

	}
	SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_SETCURSEL, FF_CAPMASK & fFormatFlags, 0L);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  FormatDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL FormatDlgProc(register HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
	char szLabel[13];
	char szBuf[256];
	int i, count, iCap, iDrive;
	HWND hwnd;

	switch (wMsg) {
	case WM_INITDIALOG:

		// fill drives combo

		count = 0;
		LoadString(hAppInstance, IDS_DRIVETEMP, szTitle, sizeof(szTitle));
		for (i=0; i < cDrives; i++) {
			if (IsRemovableDrive(rgiDrive[i])) {
				wsprintf(szMessage, szTitle, (char)('A'+rgiDrive[i]), ' ');

				if (count == (int)nLastDriveInd)
					iDrive = i;

				SendDlgItemMessage(hDlg, IDD_DRIVE, CB_INSERTSTRING, count, (DWORD)(LPSTR)szMessage);
				SendDlgItemMessage(hDlg, IDD_DRIVE, CB_SETITEMDATA, count++, MAKELONG(rgiDrive[i], 0));
			}
		}

		SendDlgItemMessage(hDlg, IDD_NAME, EM_LIMITTEXT, sizeof(szLabel)-2, 0L);

		if (fFormatFlags & FF_SAVED) {
			CheckDlgButton(hDlg, IDD_VERIFY, fFormatFlags & FF_QUICK);
			CheckDlgButton(hDlg, IDD_MAKESYS, fFormatFlags & FF_MAKESYS);
		}

		SendDlgItemMessage(hDlg, IDD_DRIVE, CB_SETCURSEL, nLastDriveInd, 0L);

		FillDriveCapacity(hDlg, rgiDrive[iDrive]);

		break;

	case WM_COMMAND:
		switch (wParam) {

		case IDD_HELP:
			goto DoHelp;

		case IDD_DRIVE:
			switch (HIWORD(lParam)) {
			case CBN_SELCHANGE:
				i = (int)SendDlgItemMessage(hDlg, IDD_DRIVE, CB_GETCURSEL, 0, 0L);
				i = (int)SendDlgItemMessage(hDlg, IDD_DRIVE, CB_GETITEMDATA, i, 0L);

				fFormatFlags &= ~FF_CAPMASK;
				FillDriveCapacity(hDlg, i);
				break;
			}
			break;

		case IDCANCEL:
			EndDialog(hDlg, FALSE);
			break;

		case IDOK:

			nLastDriveInd = (int)SendDlgItemMessage(hDlg, IDD_DRIVE, CB_GETCURSEL, 0, 0L);
			iFormatDrive = (int)SendDlgItemMessage(hDlg, IDD_DRIVE, CB_GETITEMDATA, nLastDriveInd, 0L);

			i = (int)SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_GETCURSEL, 0, 0L);
			fFormatFlags &= ~FF_CAPMASK;	// clear any previous bits
			fFormatFlags |= (WORD)i;	// save last selection as default

			if (i >= 0)
				iCap = (int)SendDlgItemMessage(hDlg, IDD_HIGHCAP, CB_GETITEMDATA, i, 0L);
			else
				iCap = IDS_DEVICECAP;

			if (iCap == IDS_DEVICECAP)
				iCap = -1;
			else
				iCap -= IDS_DRIVEBASE;	// normalize down to
							// indexes into bpbList[]

			fFormatFlags |= FF_SAVED;

			if (IsDlgButtonChecked(hDlg, IDD_MAKESYS))
				fFormatFlags |= FF_MAKESYS;
			else
				fFormatFlags &= ~FF_MAKESYS;

			if (IsDlgButtonChecked(hDlg, IDD_VERIFY))
				fFormatFlags |= FF_QUICK;
			else
				fFormatFlags &= ~FF_QUICK;

			GetDlgItemText(hDlg, IDD_NAME, szLabel, sizeof(szLabel));
		  	
			if (bConfirmFormat) {
				LoadString(hAppInstance, IDS_FORMATCONFIRMTITLE, szTitle, sizeof(szTitle));
				LoadString(hAppInstance, IDS_FORMATCONFIRM, szBuf, sizeof(szBuf));
				wsprintf(szMessage, szBuf, (char)('A'+iFormatDrive));

				if (MessageBox(hDlg, szMessage, szTitle, MB_ICONEXCLAMATION | MB_YESNO | MB_DEFBUTTON1) != IDYES)
					break;
			}

			if (FormatFloppy(hDlg, iFormatDrive, iCap, (fFormatFlags & FF_MAKESYS), (fFormatFlags & FF_QUICK))) {

		  	    if (szLabel[0])
			    	SetVolumeLabel(iFormatDrive, FALSE, szLabel);

			    if (fFormatFlags & FF_ONLYONE) {
			    	fFormatFlags &= ~FF_ONLYONE;	// clear the flag
			    	EndDialog(hDlg, TRUE);
			    } else {
			    	SetDlgItemText(hDlg, IDD_NAME, szNULL);	// clear it

			    	LoadString(hAppInstance, IDS_FORMATCOMPLETE, szTitle, sizeof(szTitle));
			    	LoadString(hAppInstance, IDS_FORMATANOTHER, szMessage, sizeof(szMessage));

			    	wsprintf(szBuf, szMessage, GetTotalDiskSpace(iFormatDrive), GetFreeDiskSpace(iFormatDrive));

			    	if (MessageBox(hDlg, szBuf, szTitle, MB_ICONEXCLAMATION | MB_YESNO | MB_DEFBUTTON2) != IDYES) {
			    		EndDialog(hDlg, TRUE);
			    	}
			    }
#if 0
			    // this doesn't work quite right

			    // refresh all windows open on this drive

			    for (hwnd = GetWindow(hwndMDIClient, GW_CHILD);
	     	                 hwnd;
		     	         hwnd = GetWindow(hwnd, GW_HWNDNEXT)) {

			        // refresh windows on this drive

			        if (iFormatDrive == (int)GetWindowWord(hwnd, GWW_TYPE))
			    	    SendMessage(hwnd, FS_CHANGEDRIVES, 0, 0L);

			    }
#endif

			}
			break;

		default:
			return FALSE;
		}
		break;

	default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
	}
	return TRUE;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ProgressDlgProc() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL ProgressDlgProc(register HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  switch (wMsg)
    {
      case WM_INITDIALOG:
          /* Check if this is the dialog for DISKCOPY */
          if(GetDlgItem(hDlg, IDD_DRIVE))
	    {
	      /* Yes! Then, tell the user the drive we are copying from. */
	      LoadString(hAppInstance, IDS_DRIVETEMP, szTitle, sizeof(szTitle));
	      wsprintf(szMessage, szTitle, (char)('A' + iCurrentDrive), '.');
	      SetDlgItemText(hDlg, IDD_DRIVE, szMessage);
	    }
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDCANCEL:
		  bUserAbort = TRUE;
		  break;

	      default:
		  return FALSE;
	    }
	  break;

       default:
	  return FALSE;
     }
  return TRUE;
}


// update all the windows and things after drives have been connected
// or disconnected.

void FAR PASCAL UpdateConnections()
{
	HWND hwnd, hwndNext, hwndDrive;
	int i, iDrive;
	HCURSOR hCursor;
	char szVol[128];

	hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
	ShowCursor(TRUE);

	cDrives = UpdateDriveList();	// updates rgiDrive[]
	InitDriveBitmaps();

	// close all windows that have the current drive set to
	// the one we just disconnected

	for (hwnd = GetWindow(hwndMDIClient, GW_CHILD);	hwnd; hwnd = hwndNext) {

		hwndNext = GetWindow(hwnd, GW_HWNDNEXT);

		// ignore the titles and search window
		if (GetWindow(hwnd, GW_OWNER) || hwnd == hwndSearch)  
			continue;

		iDrive = GetWindowWord(hwnd, GWW_TYPE);

		if (IsValidDisk(iDrive)) {
			GetVolShare(iDrive, szVol);
			GetTreeWindows(hwnd, NULL, NULL, &hwndDrive);
			if (lstrcmpi(szVol,
			      (PSTR)GetWindowWord(hwndDrive, GWW_PSTRVOLUME)+3))
			    goto KillWindow;

			// refresh drive bar only
			SendMessage(hwnd, FS_CHANGEDRIVES, 0, 0L);
		} else {
KillWindow:
			// this drive has gone away
			if (IsLastWindow()) {
				// disconecting the last drive
				// set this guy to the first non floppy
				for (i = 0; i < cDrives; i++) {
					if (!IsRemovableDrive(rgiDrive[i])) {
						SendMessage(HasDrivesWindow(hwnd), FS_SETDRIVE, i, 0L);
						break;
					}
				}
			} else
				SendMessage(hwnd, WM_SYSCOMMAND, SC_CLOSE, 0L);
		}
	}
	ShowCursor(FALSE);
	SetCursor(hCursor);
}


BOOL NEAR PASCAL DisconnectDrive(HWND hDlg, int iDrive)
{
	char szTemp[MAXPATHLEN];
	char szDrive[5];
	int ret, nIsNet;

	// don't allow disconnecting from the system directory

	GetSystemDirectory(szTemp, sizeof(szTemp));
	SetCurrentDirectory(szTemp);	// to fix confused lanman

	if (iDrive == (int)(*szTemp - 'A')) {
		LoadString(hAppInstance, IDS_NETERR, szTitle, sizeof(szTitle));
		LoadString(hAppInstance, IDS_NETDISCONWINERR, szMessage, sizeof(szMessage));
		MessageBox(hDlg, szMessage, szTitle, MB_OK | MB_ICONSTOP);
		return FALSE;
	}

	lstrcpy(szDrive, "A:");
	szDrive[0] = (char)('A'+iDrive);

	nIsNet = IsNetDrive(iDrive);
	ret = WNetCancelConnection(szDrive, FALSE);	// don't force this

	// remove from the permanent connection list (even in error case)
	WriteProfileString(szNetwork, szDrive, szNULL);

	if (nIsNet != 2 && ret != WN_SUCCESS && ret != WN_NOT_CONNECTED) {

		LoadString(hAppInstance, IDS_NETERR, szTitle, sizeof(szTitle));

		if (ret == WN_OPEN_FILES)
			LoadString(hAppInstance, IDS_NETDISCONOPEN, szMessage, sizeof(szMessage));
		else
		        WNetErrorText(ret, szMessage, sizeof(szMessage));

		MessageBox(hDlg, szMessage, szTitle, MB_OK | MB_ICONSTOP);
		return FALSE;
	}
	return TRUE;
}


void NEAR PASCAL FillDrives(HWND hDlg)
{
	int i, iDrive, count = 0;
	char szDrive[4];
	char szTemp[120];
	HWND hwndLB, hwndCB;

	hwndLB = GetDlgItem(hDlg, IDD_DRIVE1);
	hwndCB = GetDlgItem(hDlg, IDD_DRIVE);

	SendMessage(hwndCB, CB_RESETCONTENT, 0, 0L);
	SendMessage(hwndLB, LB_RESETCONTENT, 0, 0L);

	// fill the list of drives to connect to...

	lstrcpy(szDrive, "A:");

	iDrive = 0;
	for (i = 0; i < 26; i++) {
		if (rgiDrive[iDrive] == i) {
			iDrive++;
		}  else {
			if (i == 1)
				continue;	// skip B:?

			szDrive[0] = (char)('A'+i);

			// WN_BAD_LOCALNAME means the drive is not sutable for
			// making a connection to (lastdrive limit, etc).

			if (WFGetConnection(szDrive, szTemp, TRUE) == WN_BAD_LOCALNAME)
				continue;

			SendMessage(hwndCB, CB_ADDSTRING, 0, (DWORD)(LPSTR)szDrive);
		}
	}

	SendMessage(hwndCB, CB_SETCURSEL, 0, 0L);

	SendMessage(hwndLB, WM_SETREDRAW, FALSE, 0L);
	for (i = 0; i < cDrives; i++) {
		if (!IsCDRomDrive((WORD)rgiDrive[i])) {

			szTemp[0] = (char)('A' + rgiDrive[i]);
			szTemp[1] = ':';
			szTemp[2] = 0;
			lstrcpy(szDrive,szTemp);
			szTemp[2] = ' ';

			if (WFGetConnection(szDrive, szTemp+3, FALSE) != WN_SUCCESS)
				continue;

			count++;
	      		SendMessage(hwndLB, LB_ADDSTRING, 0, (DWORD)(LPSTR)szTemp);
		}
	}
	SendMessage(hwndLB, WM_SETREDRAW, TRUE, 0L);
	InvalidateRect(hwndLB, NULL, TRUE);

	SendMessage(hwndLB, LB_SETCURSEL, 0, 0L);

	EnableWindow(GetDlgItem(hDlg, IDD_DISCONNECT), count);
}

PSTR pszPrevPath;

/*--------------------------------------------------------------------------*/
/*									    */
/*  ConnectDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL ConnectDlgProc(register HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  BOOL		    bPrevs;
  char		    szDrive[4];
  char		    szPath[WNBD_MAX_LENGTH], szPathSave[WNBD_MAX_LENGTH];
  char		    szPassword[32];

  switch (wMsg)
    {
      case WM_INITDIALOG:
	  FillDrives(hDlg);

	  if (!(WNetGetCaps(WNNC_CONNECTION) & WNNC_CON_BrowseDialog))
	      EnableWindow(GetDlgItem(hDlg, IDD_NETBROWSE), FALSE);

	  SendDlgItemMessage(hDlg, IDD_PATH, EM_LIMITTEXT, sizeof(szPath)-1, 0L);
	  SendDlgItemMessage(hDlg, IDD_PASSWORD, EM_LIMITTEXT, sizeof(szPassword)-1, 0L);

	  /* Are there any Previous connections? */
	  bPrevs = (GetPrivateProfileString(szPrevious, NULL, szNULL, 
	  	szPath, sizeof(szPath)-1, szTheINIFile) != 0);

	  EnableWindow(GetDlgItem(hDlg, IDD_PREV), bPrevs);
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDOK:
		  {
		  HCURSOR   hCursor;
		  PSTR p;

		  hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
		  ShowCursor(TRUE);

		  GetDlgItemText(hDlg, IDD_DRIVE, szDrive, sizeof(szDrive));
		  GetDlgItemText(hDlg, IDD_PATH, szPath, sizeof(szPath));
		  GetDlgItemText(hDlg, IDD_PASSWORD, szPassword, sizeof(szPassword));
		  lstrcpy(szPathSave, szPath);	// may have comments

		  // support saving extra stuff after the first double space
		  // put a NULL in at the first double space

		  p = szPath;
		  while (*p && *p != ' ')
#ifdef DBCS
		  	p = AnsiNext(p);
#else
		  	++p;
#endif
		  if (*(p + 1) == ' ')
		  	*p = 0;

		  if ((wParam = WNetAddConnection(szPath, szPassword, szDrive)) != WN_SUCCESS) {
		      ShowCursor(FALSE);
		      SetCursor(hCursor);

		      LoadString(hAppInstance, IDS_NETERR, szTitle, sizeof(szTitle));
		      WNetErrorText(wParam, szMessage, sizeof(szMessage));
		      MessageBox(hDlg, szMessage, szTitle, MB_OK | MB_ICONSTOP);
		      break;
		  }

#if 0
		  UpdateConnections();
#else
		  RedoDriveWindows(NULL);
#endif
		  InvalidateVolTypes();

		  FillDrives(hDlg);

		  SetDlgItemText(hDlg, IDD_PATH, szNULL);
		  SetDlgItemText(hDlg, IDD_PASSWORD, szNULL);

		  // always add to previous...
		  WritePrivateProfileString(szPrevious, szPathSave, szNULL, szTheINIFile);

		  // store the connection in win.ini for reconect at
		  // startup if the winnet driver does not support this
		  // itself
		  //
		  // allow SHIFT to make the connection not permenent

		  if (!(WNetGetCaps(WNNC_CONNECTION) & WNNC_CON_RestoreConnection) &&
		      (GetKeyState(VK_SHIFT) >= 0))
			  WriteProfileString(szNetwork, szDrive, szPath);

		  ShowCursor(FALSE);
		  SetCursor(hCursor);
		  break;
		  }

	      case IDCANCEL:
		  UpdateConnections();
		  EndDialog(hDlg, TRUE);
		  break;

	      case IDD_NETBROWSE:

		  if (WNetBrowseDialog(hDlg, WNBD_CONN_DISKTREE, szPath) == WN_SUCCESS)
		      SetDlgItemText(hDlg, IDD_PATH, szPath);
		  break;

	      case IDD_DISCONNECT:

		  wParam = (WORD)SendDlgItemMessage(hDlg, IDD_DRIVE1, LB_GETCURSEL, 0, 0L);
		  SendDlgItemMessage(hDlg, IDD_DRIVE1, LB_GETTEXT, wParam, (DWORD)(LPSTR)szPath);

		  if (DisconnectDrive(hDlg, (int)(szPath[0] - 'A'))) {
			  SendDlgItemMessage(hDlg, IDD_DRIVE1, LB_DELETESTRING, wParam, 0L);
#if 0
			  UpdateConnections();
#else
			  RedoDriveWindows(NULL);
#endif
			  FillDrives(hDlg);
                          SendMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDD_PATH), 1L);
		  }
	      	  break;

	      case IDD_PREV:
		  {
		  FARPROC   lpfnDialog;
		  DWORD dwSave = dwContext;

		  dwContext = IDH_DLG_PREV;

		  pszPrevPath = szPath;

		  lpfnDialog = MakeProcInstance((FARPROC)PreviousDlgProc, hAppInstance);
		  if (DialogBox(hAppInstance, MAKEINTRESOURCE(PREVIOUSDLG), hDlg, lpfnDialog) > 0) {
		      SetDlgItemText(hDlg, IDD_PATH, pszPrevPath);
		      GetPrivateProfileString(szPrevious, pszPrevPath, szNULL, szPassword, 12, szTheINIFile);
		      SetDlgItemText(hDlg, IDD_PASSWORD, szNULL);
		      SendMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDD_PASSWORD), 1L);
		  }
		  FreeProcInstance(lpfnDialog);
		  dwContext = dwSave;
		  break;
		  }

	      case IDD_DRIVE:
		  if (HIWORD(lParam) == CBN_SELCHANGE)
		    {
		      if (GetDlgItemText(hDlg,IDD_DRIVE,szDrive,3))
			{
			  if (WFGetConnection(szDrive,szPath,FALSE) == WN_SUCCESS)
			      SetDlgItemText(hDlg,IDD_PATH,szPath);
			}
		    }
		  break;

	      case IDD_PATH:
		  if (!(wParam = GetDlgItemText(hDlg,IDD_PATH,szPath,64)) &&
			GetFocus()==GetDlgItem(hDlg, IDOK))
		      SendMessage(hDlg, WM_NEXTDLGCTL,
			    GetDlgItem(hDlg, IDCANCEL), 1L);
		  EnableWindow(GetDlgItem(hDlg,IDOK),wParam);
		  SendMessage(hDlg, DM_SETDEFID, wParam ? IDOK : IDCANCEL, 0L);
		  break;

	      default:
		  return FALSE;
	    }
	  break;

       default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
     }
  return TRUE;
}

int FAR PASCAL DrivesDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
	int nDrive, iSel;
	HWND hwndDrives, hwndActive;
	char szTemp[MAXPATHLEN];
	char szVolShare[MAXPATHLEN];

	switch (wMsg) {
	case WM_INITDIALOG:
		{
		int nCurDrive;
		int nIndex;

	        nCurDrive = GetSelectedDrive();
		nIndex = 0;

		for (nDrive=0; nDrive < cDrives; nDrive++) {

			if (IsRemovableDrive(rgiDrive[nDrive]))	// avoid flopies
				szVolShare[0] = NULL;
			else
				GetVolShare(rgiDrive[nDrive], szVolShare);

			if (nCurDrive == rgiDrive[nDrive])
				nIndex = nDrive;

			wsprintf(szTemp, "%c: %s", rgiDrive[nDrive] + 'A', (LPSTR)szVolShare);

			SendDlgItemMessage(hDlg, IDD_DRIVE, LB_ADDSTRING, 0, (LONG)(LPSTR)szTemp);
		}
		SendDlgItemMessage(hDlg, IDD_DRIVE, LB_SETCURSEL, nIndex, 0L);
		break;
		}

	case WM_COMMAND:

		switch (wParam) {
		case IDD_HELP:
			goto DoHelp;

		case IDD_DRIVE:
			if (HIWORD(lParam) != LBN_DBLCLK)
				break;

			// fall through
		case IDOK:
			iSel = (int)SendDlgItemMessage(hDlg, IDD_DRIVE, LB_GETCURSEL, 0, 0L);
			EndDialog(hDlg, TRUE);

			hwndActive = (HWND)SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L);
		  	if (hwndDrives = HasDrivesWindow(hwndActive)) {
				SendMessage(hwndDrives, FS_SETDRIVE, iSel, 0L);
			}
			break;

		case IDCANCEL:
			EndDialog(hDlg, FALSE);
			break;

		}
		break;
	default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
	}
	return TRUE;
}




/*--------------------------------------------------------------------------*/
/*									    */
/*  PreviousDlgProc() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL PreviousDlgProc(register HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  HWND hwndLB;
  int iSel;
  char szTemp[64];

  hwndLB = GetDlgItem(hDlg, IDD_PREV);

  switch (wMsg)
    {
      case WM_INITDIALOG:
	{
	  WORD	    nSize;
	  PSTR	    pstrT;
	  PSTR	    szBuffer;

	  /*** FIX30: We should be able to process a partial buffer here. ***/

	  /* Get the connections out of WINFILE.INI. */
	  nSize = 256;
	  if (!(szBuffer = (PSTR)LocalAlloc(LPTR, nSize)))
	    {
PreviousDlgExit:
	      EndDialog(hDlg, FALSE);
	      break;
	    }

	  while (GetPrivateProfileString(szPrevious,
					 NULL, szNULL,
					 szBuffer, nSize,
					 szTheINIFile) == (int)nSize-2)
	    {
	      nSize += 512;
	      LocalFree((HANDLE)szBuffer);
	      if (!(szBuffer = (PSTR)LocalAlloc(LPTR, nSize)))
		  goto PreviousDlgExit;
	    }

	  /* Put the connections into the list box. */
	  pstrT = szBuffer;
	  while (*pstrT)
	    {
	      SendMessage(hwndLB, LB_ADDSTRING, 0, (DWORD)(LPSTR)pstrT);
	      while (*pstrT)
		  pstrT++;
	      pstrT++;
	    }

	  LocalFree((HANDLE)szBuffer);

	  SendMessage(hwndLB, LB_SETCURSEL, 0, 0L);
	  break;
	}

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDD_DELETE:
		  iSel = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);
		  if (iSel == LB_ERR)
		      break;
		  SendMessage(hwndLB, LB_GETTEXT, iSel, (LONG)(LPSTR)szTemp);
		  SendMessage(hwndLB, LB_DELETESTRING, iSel, 0L);
		  SendMessage(hwndLB, LB_SETCURSEL, 0, 0L);
		  WritePrivateProfileString(szPrevious, szTemp, NULL, szTheINIFile);
		  break;

	      case IDD_PREV:
		  if (HIWORD(lParam) != LBN_DBLCLK)
		      return FALSE;
		  /*** FALL THRU ***/

	      case IDOK:
	          // return the selection through this global

		  *pszPrevPath = NULL;
		  iSel = (int)SendMessage(hwndLB, LB_GETCURSEL, 0, 0L);
		  if (iSel != LB_ERR)
		      SendMessage(hwndLB, LB_GETTEXT, iSel, (LONG)(LPSTR)pszPrevPath);
		  EndDialog(hDlg, TRUE);
		  break;

	      case IDCANCEL:
		  EndDialog(hDlg, FALSE);
		  break;

	      default:
		  return FALSE;
	    }
	  break;

      default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
    }
  return TRUE;
}
