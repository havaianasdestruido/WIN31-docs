#include <windows.h>
#include <ver.h>
#include "mkver.h"

#define STRUCTURE_VERSION "0.31"

HANDLE hInstance;
HWND hWndMain;

/* Format strings
 */
char szHead[] = "#ifndef VS_FF_DEBUG\r\n#include <ver.h>\r\n#endif\r\n\r\nVERSIONINFO \"0.31\"\r\nBEGIN\r\n";
char szVersion[] = "\tFILEVERSION, \"";
char szSubVersion[] = "\"\r\n\tFILESUBVERSION, \"";
char szProductVersion[] = "\"\r\n\tPRODUCTVERSION, \"";
char szProductSubVersion[] = "\"\r\n\tPRODUCTSUBVERSION, \"";
char szFileFlags[] = "\"\r\n\tFILEFLAGS, 0x%04x /* %s */";
char szFileType[] = "\r\n\tFILETYPE, ";
char szFileSubtype[] = "\r\n\tFILESUBTYPE, ";
char szLanguage[] = "\r\n\tLANGUAGE, ";
char szCodePage[] = "\r\n\tCODEPAGE, ";
PSTR pszStrings[] = 
  {
    "\r\n\tCOMPANY, \"",
    "\"\r\n\tPRODUCT, \"",
    "\"\r\n\tFILENAME, \"",
    "\"\r\n\tINTERNALNAME, \"",
    "\"\r\n\tDESCRIPTION, \"",
  } ;
char szTail[] = "\"\r\n\END\r\n";

/* File flags strings
 */
PSTR pszFileFlags[] =
  {
    "VS_FF_DEBUG",
    "VS_FF_PRERELEASE",
    "VS_FF_PATCHED",
    "VS_FF_PRIVATEBUILD",
    NULL
  } ;
char szOr[] = " | ";

/* File subtype strings
 */
char szUnknownSubtype[] = "VFT2_UNKNOWN";
PSTR pszWindowsDrv[] =
  {
    "VFT2_WINDRV_PRINTER",
    "VFT2_WINDRV_KEYBOARD",
    "VFT2_WINDRV_LANGUAGE",
    "VFT2_WINDRV_DISPLAY",
    "VFT2_WINDRV_MOUSE",
    "VFT2_WINDRV_NETWORK",
    "VFT2_WINDRV_INSTALLABLE",
    NULL
  } ;
PSTR pszWindowsFont[] =
  {
    "VFT2_WINFON_RASTERFONT",
    "VFT2_WINFON_VECTORFONT",
    NULL
  } ;

/* File type strings
 */
struct tagFILETYPES
  {
    PSTR pszFileType;
    PSTR *pFileSubtypes;
  } pFileType[] =
  {
    "VFT_UNKNOWN", NULL,
    "VFT_WINDOWS_APP", NULL,
    "VFT_WINDOWS_DLL", NULL,
    "VFT_WINDOWS_DRV", pszWindowsDrv,
    "VFT_WINDOWS_FONT", pszWindowsFont,
    "VFT_WINDOWS_VXD", (PSTR *)(-1),
    "VFT_TRUETYPE_FONT", NULL,
    NULL, NULL
  } ;

BOOL NEAR PASCAL DoFileOpenDlg(HWND hWnd, WORD wTitle, WORD wFilter,
      WORD wCustomFilter, HANDLE *hCustomFilter, HANDLE *hFileName, BOOL bOpen);

void NEAR PASCAL InitMkVerDlg(void)
{
  HWND hWndList;
  int i;

  hWndList = GetDlgItem(hWndMain, ID_FILEFLAGS);
  for (i=0; pszFileFlags[i]; ++i)
      SendMessage(hWndList, LB_ADDSTRING, 0, (LONG)(LPSTR)pszFileFlags[i]);

  hWndList = GetDlgItem(hWndMain, ID_FILETYPE);
  for (i=0; pFileType[i].pszFileType; ++i)
    {
      SendMessage(hWndList, CB_ADDSTRING, 0,
	    (LONG)(LPSTR)pFileType[i].pszFileType);
    }
  SendMessage(hWndList, CB_SETCURSEL, 0, 0L);
  SendMessage(hWndMain, WM_COMMAND, ID_FILETYPE,
	MAKELONG(hWndList, CBN_SELCHANGE));
}

VOID NEAR PASCAL TextWrite(int fh, PSTR pszTitle, WORD wId)
{
  char szTemp[256];

  _lwrite(fh, pszTitle, lstrlen(pszTitle));
  GetDlgItemText(hWndMain, wId, szTemp, sizeof(szTemp));
  _lwrite(fh, szTemp, lstrlen(szTemp));
}

VOID NEAR PASCAL WriteFlags(int fh)
{
  HWND hWndList;
  BOOL bTemp;
  WORD wId, wFlags = 0;
  char szTemp[256];
  char szFlags[256];

  hWndList = GetDlgItem(hWndMain, ID_FILEFLAGS);
  for (bTemp=FALSE, *szFlags='\0',
	wId=(WORD)SendMessage(hWndList, LB_GETCOUNT, 0, 0L); wId>0; )
    {
      if (SendMessage(hWndList, LB_GETSEL, --wId, 0L) > 0)
	{
	  wFlags |= 1 << wId;
	  if (bTemp)
	      lstrcat(szFlags, szOr);
	  lstrcat(szFlags, pszFileFlags[wId]);
	  bTemp = TRUE;
	}
    }
  if (!bTemp)
      lstrcpy(szFlags, "0");
  
  wsprintf(szTemp, szFileFlags, wFlags, (LPSTR)szFlags);
  _lwrite(fh, szTemp, lstrlen(szTemp));
}

void NEAR PASCAL SaveVersionInfo(void)
{
  static HANDLE hCustom = FALSE;

  int fh;
  HANDLE hFileName;
  LPSTR lpFileName;
  PSTR *ppszTemp;
  WORD wId;
  OFSTRUCT of;

  if(!DoFileOpenDlg(hWndMain, IDS_SAVE, IDS_RCV, IDS_RCVCUSTOM, &hCustom,
	&hFileName, FALSE))
      goto Error1;
  lpFileName = GlobalLock(hFileName);

  if ((fh=OpenFile(lpFileName, &of, OF_CREATE | OF_WRITE)) == -1)
      goto Error2;

  _lwrite(fh, szHead, sizeof(szHead)-1);

  TextWrite(fh, szVersion, ID_VERSION);
  TextWrite(fh, szSubVersion, ID_SUBVERSION);
  TextWrite(fh, szProductVersion, ID_PRODUCTVERSION);
  TextWrite(fh, szProductSubVersion, ID_PRODUCTSUBVERSION);

  WriteFlags(fh);

  TextWrite(fh, szFileType, ID_FILETYPE);
  if ((int)pFileType[SendDlgItemMessage(hWndMain, ID_FILETYPE, CB_GETCURSEL,
	0, 0L)].pFileSubtypes == -1)
      wId = ID_FILESUBTYPEEDIT;
  else
      wId = ID_FILESUBTYPELIST;
  TextWrite(fh, szFileSubtype, wId);

  TextWrite(fh, szLanguage, ID_LANGUAGE);
  TextWrite(fh, szCodePage, ID_CODEPAGE);

  for (wId=ID_FIRSTSTRING, ppszTemp=pszStrings; wId<=ID_LASTSTRING;
	++wId, ++ppszTemp)
      TextWrite(fh, *ppszTemp, wId);

  _lwrite(fh, szTail, sizeof(szTail)-1);
  _lclose(fh);

Error2:
  GlobalUnlock(hFileName);
  GlobalFree(hFileName);
Error1:
  ;
}

void NEAR PASCAL GetVersionInfo(void)
{
  static HANDLE hCustom = FALSE;

  HANDLE hVersion;
  VS_VERSION *pVersion;
  DWORD dwTemp;
  BASE37 b37Temp;
  HANDLE hFileName;
  LPSTR lpFileName;
  PSTR pszTemp;
  char szTemp[256];
  WORD wSize, wId;

  if(!DoFileOpenDlg(hWndMain, IDS_OPEN, IDS_VER, IDS_VERCUSTOM, &hCustom,
	&hFileName, TRUE))
      goto Error1;
  lpFileName = GlobalLock(hFileName);

  wSize = 1024;
ReadAgain:
  /* The ID_LASTSTRING-ID_FIRSTSTRING+1 term below is so that we will be
   * sure to have enough NULL terminated strings, even if the structure
   * is bogus.
   */
  if (!(hVersion=LocalAlloc(LMEM_MOVEABLE | LMEM_ZEROINIT,
	wSize+ID_LASTSTRING-ID_FIRSTSTRING+1)))
      goto Error2;
  pVersion = (VS_VERSION *)LocalLock(hVersion);

  if (!GetFileVersionInfo(lpFileName, 0L, wSize, (LPSTR)pVersion))
      goto Error3;
  if (lstrcmp(pVersion->cSignature, "\xef\xfeVERsioN"))
      goto Error3;
  if (!Base37FromString(STRUCTURE_VERSION, &b37Temp) ||
        pVersion->b37StrucVer!=b37Temp)
      goto Error3;
  if (pVersion->wStringsOffset >= pVersion->wLength)
      goto Error3;

  if (wSize < pVersion->wLength)
    {
      wSize = pVersion->wLength;
      LocalUnlock(hVersion);
      LocalFree(hVersion);
      goto ReadAgain;
    }

  Base37ToString(szTemp, pVersion->b37Version, B37_NOPADDED);
  SetDlgItemText(hWndMain, ID_VERSION, szTemp);
  Base37ToString(szTemp, pVersion->b37SubVersion, B37_NOPADDED);
  SetDlgItemText(hWndMain, ID_SUBVERSION, szTemp);
  Base37ToString(szTemp, pVersion->b37ProductVersion, B37_NOPADDED);
  SetDlgItemText(hWndMain, ID_PRODUCTVERSION, szTemp);
  Base37ToString(szTemp, pVersion->b37ProductSubVersion, B37_NOPADDED);
  SetDlgItemText(hWndMain, ID_PRODUCTSUBVERSION, szTemp);

  SendDlgItemMessage(hWndMain, ID_FILEFLAGS, LB_SETSEL, 0, -1L);
  for (dwTemp=pVersion->dwFileFlags, wId=0; dwTemp; dwTemp>>=1, ++wId)
    {
      if (LOWORD(dwTemp)&01)
	  SendDlgItemMessage(hWndMain, ID_FILEFLAGS, LB_SETSEL, 1, wId);
    }

  SendDlgItemMessage(hWndMain, ID_FILETYPE, CB_SETCURSEL,
	(WORD)pVersion->dwFileType, 0L);
  if (pFileType[pVersion->dwFileType].pFileSubtypes == (PSTR *)-1)
      SetDlgItemInt(hWndMain, ID_FILESUBTYPEEDIT,
	    LOWORD(pVersion->dwFileSubtype), FALSE);
  else
      SendDlgItemMessage(hWndMain, ID_FILESUBTYPELIST, LB_SETCURSEL,
	    LOWORD(pVersion->dwFileSubtype), 0L);

  SetDlgItemInt(hWndMain, ID_LANGUAGE, pVersion->wLanguage, FALSE);
  SetDlgItemInt(hWndMain, ID_CODEPAGE, pVersion->wCodePage, FALSE);

  for (wId=ID_FIRSTSTRING, pszTemp=(PSTR)pVersion+pVersion->wStringsOffset;
	wId<=ID_LASTSTRING; ++wId, pszTemp+=lstrlen(pszTemp)+1)
      SetDlgItemText(hWndMain, wId, pszTemp);

Error3:
  LocalUnlock(hVersion);
  LocalFree(hVersion);
Error2:
  GlobalUnlock(hFileName);
  GlobalFree(hFileName);
Error1:
  ;
}

BOOL FAR PASCAL MkVerDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam)
{
  switch(message)
    {
      case WM_INITDIALOG:
	hWndMain = hDlg;
	InitMkVerDlg();
	break;

      case WM_COMMAND:
	switch(wParam)
	  {
            case ID_FILETYPE:
	      if (HIWORD(lParam) == CBN_SELCHANGE)
		{
		  PSTR *pTemp;
		  HWND hWndList, hWndEdit;

		  hWndList = GetDlgItem(hDlg, ID_FILESUBTYPELIST);
		  hWndEdit = GetDlgItem(hDlg, ID_FILESUBTYPEEDIT);

		  pTemp = pFileType[SendMessage(LOWORD(lParam), CB_GETCURSEL,
			0, 0L)].pFileSubtypes;
		  if ((WORD)pTemp == -1)
		    {
		      ShowWindow(hWndEdit, SW_SHOW);
		      ShowWindow(hWndList, SW_HIDE);
		    }
		  else
		    {
		      ShowWindow(hWndList, SW_SHOW);
		      ShowWindow(hWndEdit, SW_HIDE);

		      SendMessage(hWndList, CB_RESETCONTENT, 0, 0L);
		      SendMessage(hWndList, CB_ADDSTRING, 0,
			    (LONG)(LPSTR)szUnknownSubtype);

		      if (pTemp)
			{
			  for ( ; *pTemp; ++pTemp)
			      SendMessage(hWndList, CB_ADDSTRING, 0,
				    (LONG)(LPSTR)*pTemp);
			}
		      SendMessage(hWndList, CB_SETCURSEL, 0, 0L);
		    }
		}
	      break;

            case ID_SAVEAS:
	      SaveVersionInfo();
	      break;

            case ID_OPEN:
	      GetVersionInfo();
	      break;

	    case IDCANCEL:
	    case ID_DONE:
	      if (MessageBox(hDlg, "Are you sure you want to exit?",
		    "MkVer", MB_YESNO) == IDYES)
		  EndDialog(hDlg, TRUE);
	      break;

	    default:
	      return(FALSE);
	  }
	break;

      default:
	return(FALSE);
    }

  return(TRUE);
}

int NEAR PASCAL DoDialogBoxParam(LPSTR lpDialog, HWND hWnd, FARPROC lpfnProc,
      DWORD dwParam)
{
   int result = -1;

   if(!(lpfnProc = MakeProcInstance(lpfnProc, hInstance)))
      goto Error1;
   result = DialogBoxParam(hInstance, lpDialog, hWnd, lpfnProc, dwParam);
   FreeProcInstance(lpfnProc);

Error1:
   return(result);
}

int NEAR PASCAL DoDialogBox(LPSTR lpDialog, HWND hWnd, FARPROC lpfnProc)
{
   return(DoDialogBoxParam(lpDialog, hWnd, lpfnProc, 0L));
}

int PASCAL WinMain (HANDLE hInst, HANDLE hPrevInstance,
      LPSTR lpszCmdLine, int nCmdShow)
{
  if(hPrevInstance) {
    GetInstanceData(hPrevInstance, (PSTR)&hWndMain, sizeof(hWndMain));
    SetWindowPos(hWndMain, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    return(TRUE);
  }

  hInstance = hInst;
  DoDialogBox(MAKEINTRESOURCE(MKVER), NULL, MkVerDlg);
}

