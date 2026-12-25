#include <windows.h>
#include <commdlg.h>
#include <dlgs.h>
#include "shell.h"
#include "shelldlg.h"
#include "..\progman\pmhelp.h"

#ifndef DBCS
#define AnsiNext(x)   ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#endif

extern char szPrograms[];

char szProgmanHelp[] = "progman.hlp";
char szCommdlgHelp[] = "commdlg_help";
char szNull[] = "";

WORD wBrowseHelp = WM_USER; /* Set to an unused value */

#if 0
char szGetOpenFileName[] = "GetOpenFileName";
#else
#define szGetOpenFileName MAKEINTRESOURCE(1)
#endif

typedef struct {
	LPSTR   lpszExe;
	LPSTR   lpszPath;
	LPSTR   lpszName;
} FINDEXE_PARAMS, FAR *LPFINDEXE_PARAMS;


// Hooks into common dialog to allow size of selected files to be displayed.
BOOL _loadds FAR PASCAL LocateHookProc(HWND hDlg, WORD iMessage,
      WORD wParam, LONG lParam)
{
  char szTemp[40];
  WORD wID;

  switch (iMessage)
    {
      case WM_INITDIALOG:
	PostMessage(hDlg, WM_COMMAND, ctlLast+1, 0L);
	break;

      case WM_COMMAND:
	switch (wParam)
	  {
	    case ctlLast+1:
	      GetDlgItemText(hDlg, edt1, szTemp, sizeof(szTemp));
	      if (SendDlgItemMessage(hDlg, lst1, LB_FINDSTRING, -1,
		    (LONG)(LPSTR)szTemp) >= 0)
		  wID = IDS_PROGFOUND;
	      else
		  wID = IDS_PROGNOTFOUND;
	      LoadString(hInstance, wID, szTemp, sizeof(szTemp));
	      SetDlgItemText(hDlg, ctlLast+2, szTemp);
	      break;

	    case lst2:
	      if (HIWORD(lParam) == LBN_DBLCLK)
		  PostMessage(hDlg, WM_COMMAND, ctlLast+1, 0L);
	      break;

	    case cmb2:
	      switch (HIWORD(lParam))
		{
		  case CBN_SELCHANGE:
		    PostMessage(hDlg, WM_COMMAND, ctlLast+1, 1L);
		    break;

		  case CBN_CLOSEUP:
		    PostMessage(hDlg, WM_COMMAND, cmb2,
			  MAKELONG(GetDlgItem(hDlg, cmb2), CBN_SELCHANGE));
		    break;
		}
	      break;

	    case IDOK:
	    case IDCANCEL:
	    case IDABORT:
	      PostMessage(hDlg, WM_COMMAND, ctlLast+1, 0L);
	      break;
	  }
	break;
    }

  return FALSE;  // commdlg, do your thing
}

BOOL FAR PASCAL FindExeDlgProc(HWND hDlg, register WORD wMsg, WORD wParam,
      LONG lParam)
{
  /* Notice this is OK as a global, because it will be reloaded
   * when needed
   */
  static HANDLE hCommDlg = NULL;

  char szPath[CBCOMMAND]; /* This must be the same size as lpfind->lpszPath */
  char szBuffer[CBCOMMAND + 100];
  LPFINDEXE_PARAMS lpfind;
  int temp;
  LPSTR lpTemp;
    
  switch (wMsg)
    {
      case WM_INITDIALOG:
	wBrowseHelp = RegisterWindowMessage(szCommdlgHelp);

	lpfind = (LPFINDEXE_PARAMS)lParam;

	SetWindowLong(hDlg, DWL_USER, (LONG)lpfind);

	GetDlgItemText(hDlg, IDD_TEXT1, szPath, sizeof(szPath));
	wsprintf(szBuffer, szPath, lpfind->lpszExe, lpfind->lpszName);
	SetDlgItemText(hDlg, IDD_TEXT1, szBuffer);

	GetDlgItemText(hDlg, IDD_TEXT2, szPath, sizeof(szPath));
	wsprintf(szBuffer, szPath, lpfind->lpszExe);
	SetDlgItemText(hDlg, IDD_TEXT2, szBuffer);

	SetDlgItemText(hDlg, IDD_PATH, lpfind->lpszPath);

	break;

      case WM_DESTROY:
	if (hCommDlg >= 32)
	  {
	    FreeLibrary(hCommDlg);
	    hCommDlg = NULL;
	  }
	break;

      case WM_COMMAND:
	switch (wParam)
	  {
	    case IDD_BROWSE:
	      {
		int (FAR PASCAL *lpfnGetOpenFileName)(LPOPENFILENAME);
		char szExts[10];
		OPENFILENAME ofn;

		GetDlgItemText(hDlg, IDD_PATH, szBuffer, sizeof(szBuffer));

		lpfind = (LPFINDEXE_PARAMS)GetWindowLong(hDlg, DWL_USER);
		lstrcpy(szPath, lpfind->lpszExe);

		/* Make up a file types string
		 */
		szExts[0] = 'A';
		szExts[1] = '\0';
		szExts[2] = '*';
		szExts[3] = '.';
		szExts[4] = '\0';
		if (lpTemp=StrChr(szPath, '.'))
		    StrCpyN(szExts+3, lpTemp, 4);
		szExts[3+lstrlen(szExts+3)+1] = '\0';

		ofn.lStructSize = sizeof(OPENFILENAME);
		ofn.hwndOwner = hDlg;
		ofn.hInstance = hInstance;
		ofn.lpstrFilter = szExts;
		ofn.lpstrCustomFilter = NULL;
		ofn.nMaxCustFilter = 0;
		ofn.nFilterIndex = 1;
		ofn.lpstrFile = szPath;
		ofn.nMaxFile = sizeof(szPath);
		ofn.lpstrInitialDir = szBuffer;
		ofn.lpstrTitle = NULL;
		ofn.Flags = OFN_HIDEREADONLY | OFN_FILEMUSTEXIST | 
		      OFN_ENABLETEMPLATE | OFN_ENABLEHOOK | OFN_SHOWHELP;
		ofn.lCustData = MAKELONG(hDlg, 0);
		ofn.lpfnHook = LocateHookProc;
		ofn.lpTemplateName = (LPSTR)MAKEINTRESOURCE(DLG_BROWSE);
		ofn.nFileOffset = 0;
		ofn.nFileExtension = 0;
		ofn.lpstrDefExt = NULL;
		ofn.lpstrFileTitle = NULL;

		if (hCommDlg<32 && (hCommDlg=LoadLibrary("commdlg.dll"))<32)
		  {
CommDlgError:
		    LoadString(hInstance, IDS_NOCOMMDLG, szBuffer,
			  sizeof(szBuffer));
		    GetWindowText(hDlg, szPath, sizeof(szPath));
		    MessageBox(hDlg, szBuffer, szPath, MB_ICONHAND|MB_OK);
		    break;
		  }
		if (!(lpfnGetOpenFileName=GetProcAddress(hCommDlg,
		      szGetOpenFileName)))
		    goto CommDlgError;

		temp = lpfnGetOpenFileName(&ofn);

		if (temp)
		  {
		    *StrRChr(szPath, NULL, '\\') = '\0';
		    SetDlgItemText(hDlg, IDD_PATH, szPath);
		  }
#ifdef DEBUG
		else
		  {
		    DWORD (FAR PASCAL *lpfnCommDlgExtendedError)(void);
		    DWORD dw;

		    // ignored!
		    if (lpfnCommDlgExtendedError=GetProcAddress(hCommDlg,
			  MAKEINTRESOURCE(26)))
			dw = lpfnCommDlgExtendedError();
		  }
#endif

		break;
	      }

	    case IDOK:
	      {
		OFSTRUCT of;

		lpfind = (LPFINDEXE_PARAMS)GetWindowLong(hDlg, DWL_USER);
		GetDlgItemText(hDlg, IDD_PATH, lpfind->lpszPath, CBCOMMAND);

		switch (*AnsiPrev(lpfind->lpszPath,
		      lpTemp=lpfind->lpszPath+lstrlen(lpfind->lpszPath)))
		  {
		    case '\\':
		    case ':':
			break;

		    default:
			*lpTemp++ = '\\';
			break;
		  }

		lstrcpy(lpTemp, lpfind->lpszExe);
		if (OpenSharedFile(lpfind->lpszPath, &of, OF_EXIST) == -1)
		  {
		    LoadString(hInstance, IDS_STILLNOTFOUND, szPath,
			  sizeof(szPath));
		    wsprintf(szBuffer, szPath, lpfind->lpszPath);
		    GetWindowText(hDlg, szPath, sizeof(szPath));
		    MessageBox(hDlg, szBuffer, szPath, MB_ICONHAND|MB_OK);
		    break;
		  }

		WriteProfileString(szPrograms, lpfind->lpszExe,
		      lpfind->lpszPath);
	      }

	      // fall through
	    case IDCANCEL:
	      EndDialog(hDlg, wParam);
	      break;

	    case IDD_HELP:
	      WinHelp(hDlg, szProgmanHelp, HELP_CONTEXT, IDH_PROG_NOT_FOUND);
	      break;
	  }

	break;

      default:
	if (wMsg == wBrowseHelp)
	  {
	    WinHelp(hDlg, szProgmanHelp, HELP_CONTEXT, IDH_PROG_NOT_FOUND_BROWSE);
	    return(TRUE);
	  }
	return FALSE;
    }

  return TRUE;
}

/* Returns -1 if we found the file (and it was not in an obvious place)
 * or an error code which will be returned to the app (see the error
 * returns for ShellExecute)
 */

WORD FAR PASCAL FindAssociatedExe(HWND hwnd, LPSTR lpCommand, LPSTR lpName)
{
  FINDEXE_PARAMS find;
  char szPath[CBCOMMAND];
  char szExe[CBCOMMAND];
  LPSTR lpSpace, lpTemp;
  OFSTRUCT of;

  // find the param list
  lpSpace = StrChr(lpCommand, ' ');

  if (lpSpace)
    {
      *lpSpace = 0;
      lstrcpy(szPath, lpCommand);
      *lpSpace = ' ';
    }
  else
    {
      lpSpace = szNull;
      lstrcpy(szPath, lpCommand);
    }

  /* Add ".exe" if there is no extension
   * Check if the file can be opened; if it can, then some DLL could not
   * be found during the WinExec, so return file not found
   */
  if ((lpTemp=StrRChr(szPath, NULL, '\\'))
	|| (lpTemp=StrRChr(szPath, NULL, ':')))
      ++lpTemp;
  else
      lpTemp = szPath;

  if (!StrChr(lpTemp, '.'))
      lstrcat(lpTemp, ".exe");
  if (OpenSharedFile(szPath, &of, OF_EXIST) != -1)
      return(2);

  // store the file name component
  lstrcpy(szExe, lpTemp);

  // look in win.ini
  GetProfileString(szPrograms, szExe, szNull, szPath, sizeof(szPath));
  if (szPath[0])
    {
      if (OpenSharedFile(szPath, &of, OF_EXIST) != -1)
	{
	  lstrcat(szPath, lpSpace);     // add the parameters
	  lstrcpy(lpCommand, szPath);   // return the new path
	  return(-1);                   // this means to try again
	}

      /* Strip off the file part */
      if (lpTemp=StrRChr(szPath, NULL, '\\'))
	{
	  if (*AnsiPrev(szPath, lpTemp) == ':')
	      ++lpTemp;
	  *lpTemp = '\0';
	}
      else if (lpTemp=StrRChr(szPath, NULL, ':'))
	  *(lpTemp+1) = '\0';
    }
  else
    {
      /* Prompt with the disk that Windows is on */
      GetWindowsDirectory(szPath, sizeof(szPath)-1);
      szPath[3] = '\0';
    }

  find.lpszExe = szExe;
  find.lpszPath = szPath;
  find.lpszName = lpName;

  switch (DialogBoxParam(hInstance, MAKEINTRESOURCE(FINDEXEDLG), hwnd,
	FindExeDlgProc, (LONG)(LPFINDEXE_PARAMS)&find))
    {
      case IDOK:
	lstrcat(szPath, lpSpace);       // add the parameters
	lstrcpy(lpCommand, szPath);     // return the new path
	return(-1);

      case IDCANCEL:
	return(15);                     // This is the user cancel return

      default:
	return(2);                      // stick with the file not found
    }
}

