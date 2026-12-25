//
// about.c
//
//
// common about dialog for File Manager, Program Manager, Control Panel
//

#define WIN31
#include "windows.h"
#include "version.h"
#include "shell.h"
#include "shelldlg.h"
#include "testing.h" /* For user menu handle heap stuff */

#define STRING_SEPARATOR '#'

typedef struct {
	HICON	hIcon;
	LPCSTR	szApp;
	LPCSTR	szOtherStuff;
} ABOUT_PARAMS, FAR *LPABOUT_PARAMS;

char szIntl[] = "intl";
char szsThousand[] = "sThousand";

void NEAR PASCAL Watson(HWND hwndDlg);
int FAR PASCAL AboutDlgProc(HWND hDlg, register WORD wMsg, WORD wParam, LONG lParam);


int WINAPI ShellAbout(HWND hWnd, LPCSTR szApp, LPCSTR szOtherStuff, HICON hIcon)
{
	ABOUT_PARAMS ap;

	ap.hIcon = hIcon;
	ap.szApp = szApp;
	ap.szOtherStuff = szOtherStuff;

	return DialogBoxParam(hInstance, MAKEINTRESOURCE(ABOUTDLG), hWnd, AboutDlgProc, (LONG)(LPABOUT_PARAMS)&ap);
}


// itoa with decimal comma seperators
//
// instead of ',' use international seperator from win.ini

LPSTR NEAR PASCAL AddCommas(LPSTR szBuf, DWORD dw)
{
	char szTemp[40];
	char cThousand;
	LPSTR pTemp;
	int count, len;
	LPSTR p;

	GetProfileString(szIntl, szsThousand, ",", szTemp, sizeof(szTemp));
	cThousand = szTemp[0];

	len = wsprintf(szTemp, "%ld", dw);

	pTemp = szTemp + len - 1;

	p = szBuf + len + ((len - 1) / 3);

	*p-- = NULL;	// null terimnate the string we are building

	count = 1;
	while (pTemp >= (LPSTR)szTemp) {
		*p-- = *pTemp--;
		if (count == 3) {
			count = 1;
			if (p > szBuf)
				*p-- = cThousand;
		} else
			count++;
	}

	return szBuf;
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  BytesToK() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Converts the "byte count in the DWORD pointed to by pDW" into a K-count
 * by shifting it right by ten.
 */

void NEAR PASCAL BytesToK(DWORD	FAR *pDW)
{
  *((WORD FAR *)pDW) = (LOWORD(*pDW) >> 10) + (HIWORD(*pDW) << 6);
  *(((WORD FAR *)pDW)+1) >>= 10;
}


DWORD FAR PASCAL GetEMSFree(DWORD FAR *);
DWORD FAR PASCAL GetHeapSpaces(HANDLE);

/*--------------------------------------------------------------------------*/
/*									    */
/*  AboutDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL AboutDlgProc(HWND hDlg, register WORD wMsg, WORD wParam, LONG lParam)
{
  switch (wMsg) {
      case WM_INITDIALOG:
	{
	  BOOL	    bPMode;
	  DWORD     dwWinFlags;
	  DWORD     bEMS;
	  DWORD     cbFree;
	  DWORD     cbAboveLine;
	  LONG	    cbEMSFree;
	  LONG	    cbSmartUsing;
          HANDLE    hUser;
	  char	    szldK[16];
	  char	    szBuffer[64];
	  char	    szTitle[64];
	  char	    szMessage[200];
	  char      szNumBuf1[32], szNumBuf2[32];
	  DWORD	dwVer;
          WORD      wSystemResourcesFree;
          LPSTR     lpTemp;

#if 0
	  dwVer = GetVersion();
	  GetDlgItemText(hDlg, IDD_DOSVER, szNumBuf1, sizeof(szNumBuf1));
	  wsprintf(szMessage, szNumBuf1, HIWORD(dwVer) >> 8, HIWORD(dwVer) & 0xFF);
	  SetDlgItemText(hDlg, IDD_DOSVER, szMessage);
#endif

          hUser = GetModuleHandle("USER");

	  #define lpap ((LPABOUT_PARAMS)lParam)

	  for (lpTemp=lpap->szApp; ; lpTemp=AnsiNext(lpTemp))
	    {
	      if (*lpTemp == '\0')
		{
		  GetWindowText(hDlg, szBuffer, sizeof(szBuffer));
		  wsprintf(szTitle, szBuffer, (LPSTR)lpap->szApp);
		  SetWindowText(hDlg, szTitle);
		  break;
		}
	      if (*lpTemp == STRING_SEPARATOR)
		{
		  *lpTemp++ = '\0';
		  SetWindowText(hDlg, lpap->szApp);
		  lpap->szApp = lpTemp;
		  break;
		}
	    }

	  GetDlgItemText(hDlg, IDD_APPNAME, szBuffer, sizeof(szBuffer));
	  wsprintf(szTitle, szBuffer, lpap->szApp);
	  SetDlgItemText(hDlg, IDD_APPNAME, szTitle);

	  // other stuff goes here...

	  SetDlgItemText(hDlg, IDD_OTHERSTUFF, lpap->szOtherStuff);

	  SendDlgItemMessage(hDlg, IDD_ICON, STM_SETICON, lpap->hIcon, 0L);
	  if (!lpap->hIcon)
		  ShowWindow(GetDlgItem(hDlg, IDD_ICON), SW_HIDE);

	  Watson(hDlg);

	  LoadString(hUser, 516, szldK, sizeof(szldK));
	  LoadString(hInstance, IDS_VERSIONMSG, szBuffer, sizeof(szBuffer));

	  LoadString(hUser, 517, szMessage, sizeof(szMessage));
	  SetDlgItemText(hDlg, IDD_SERIALNUM, szMessage);

	  *szTitle = NULL;
	  if (GetSystemMetrics(SM_DEBUG))
	      LoadString(hInstance, IDS_DEBUG, szTitle, sizeof(szTitle));
	  wsprintf(szMessage, szBuffer, (LPSTR)szldK, (LPSTR)szTitle);
	  SetDlgItemText(hDlg, IDD_VERSION, szMessage);

	  LoadString(hInstance, IDS_LDK, szldK, sizeof(szldK));

	  dwWinFlags = GetWinFlags();

	  /* Are we running on an EMS System? */
	  bEMS = dwWinFlags & (WF_LARGEFRAME | WF_SMALLFRAME);

	  bPMode = FALSE;
	  if (!(dwWinFlags & WF_PMODE)) {
	      if (dwWinFlags & WF_LARGEFRAME)
		  wParam = IDS_REALMODELARGE;
	      else if (dwWinFlags & WF_SMALLFRAME)
		  wParam = IDS_REALMODESMALL;
	      else
		  wParam = IDS_REALMODE;
	  } else {
	      bPMode = TRUE;
	      if (dwWinFlags & WF_WIN286)
		  wParam = IDS_286PMODE;
	      else
		  wParam = IDS_386PMODE;
	  }

	  LoadString(hInstance, wParam, szBuffer, sizeof(szBuffer));
	  SetDlgItemText(hDlg, IDD_CONFIG, szBuffer);

	  /* Get the number of free bytes below the line. */
	  cbFree = GetFreeSpace(GMEM_NOT_BANKED);

	  if (bEMS) {
	      /* Get the number of free bytes above the line. */
	      cbAboveLine = GetFreeSpace(0);
	      cbFree += cbAboveLine;
	  }

	  /* Convert cbFree from bytes to K. */
	  BytesToK(&cbFree);

	  /* Convert cbAboveLine from bytes to K. */
	  BytesToK(&cbAboveLine);

	  if (bEMS) {
	      if (LoadString(hInstance, IDS_LDKEMS, szTitle, sizeof(szTitle)))
		  wsprintf(szBuffer, szTitle, AddCommas(szNumBuf1, cbFree), AddCommas(szNumBuf2, cbAboveLine));
	  } else
	      wsprintf(szBuffer, szldK, AddCommas(szNumBuf1, cbFree));

	  SetDlgItemText(hDlg, IDD_CONVENTIONAL, szBuffer);

	  if (bEMS) {
	      /* Find out how much EMS memory is free and how much is used by SD. */
	      cbEMSFree = GetEMSFree((DWORD FAR *)&cbSmartUsing);
	      BytesToK(&cbEMSFree);

	      wsprintf(szBuffer, szldK, cbEMSFree);
	      SetDlgItemText(hDlg, IDD_EMSFREE, szBuffer);

	      if (cbSmartUsing != -1L) {
		  BytesToK(&cbSmartUsing);
		  wsprintf(szBuffer, szldK, cbSmartUsing);
		  SetDlgItemText(hDlg, IDD_SDUSING, szBuffer);
	      } else
		  ShowWindow(GetDlgItem(hDlg, IDD_SDTEXT), SW_HIDE);
	  } else
	      /* Hide the SMARTDrive line. */
	      ShowWindow(GetDlgItem(hDlg, IDD_SDTEXT), SW_HIDE);

	  if (bPMode && !(dwWinFlags & WF_WLO)) {
              dwVer = GetVersion();

              if (LOBYTE(LOWORD(dwVer)) > 3 || HIBYTE(LOWORD(dwVer))>0)
                {
                  /* If this happens to get run under 3.0, don't terminate the
		   * app.
		   */
                  wSystemResourcesFree = GetFreeSystemResources(0);
                }
              else
                  wSystemResourcesFree = 50;

	      /* Add in the System Resources line. */
	      LoadString(hInstance, IDS_FREESYSRESOURCES, szBuffer, sizeof(szBuffer));
	      SetDlgItemText(hDlg, IDD_EMSTEXT, szBuffer);
	      LoadString(hInstance, IDS_PERCENTFREE, szBuffer, sizeof(szBuffer));
	      wsprintf(szMessage, szBuffer, wSystemResourcesFree);
	      SetDlgItemText(hDlg, IDD_EMSFREE, szMessage);
	  } else if (!bEMS)
	      ShowWindow(GetDlgItem(hDlg, IDD_EMSTEXT), SW_HIDE);

     	  // get the user/company name from user

	  LoadString(hUser, 514, szBuffer, sizeof(szBuffer));
	  SetDlgItemText(hDlg, IDD_USERNAME, szBuffer);

	  LoadString(hUser, 515, szBuffer, sizeof(szBuffer));
	  SetDlgItemText(hDlg, IDD_COMPANYNAME, szBuffer);

	  break;
	}

      case WM_PAINT:
	  {
	  HBITMAP hbm;
	  HDC hdc, hdcMem;
	  PAINTSTRUCT ps;
	  WORD wIcon;

          hdc = BeginPaint(hDlg, &ps);

	  // check if the IDD_ICON text is something, thus don't
	  // paint the bitmap

	  wIcon = 0;
          wIcon = (HICON)SendDlgItemMessage(hDlg, IDD_ICON, STM_GETICON, 0, 0L);

	  if (wIcon == NULL) {

	  	if (hdcMem = CreateCompatibleDC(hdc)) {

	  		if (hbm = LoadBitmap(hInstance, MAKEINTRESOURCE(WINBMP))) {

          			hbm = SelectObject(hdcMem, hbm);

	  			BitBlt(hdc, 10, 10, 64, 64, hdcMem, 0, 0, SRCCOPY);

          			DeleteObject(SelectObject(hdcMem, hbm));
			}

	  		DeleteDC(hdcMem);
	  	}
	  }

          EndPaint(hDlg, &ps);
      	  
      	  break;
	  }

      case WM_COMMAND:
      	  EndDialog(hDlg, TRUE);
	  break;

      default:
	  return FALSE;
  }
  return TRUE;
}
