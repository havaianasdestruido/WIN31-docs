#include "control.h"
#include "fontdefs.h"
#include "newexe.h"
#include <commdlg.h>
#include <shellapi.h>
#include <dlgs.h>


#define ATTRDIRLIST     0xC010  /* include directories and drives in listbox */
#define ATTRFILELIST    0x0000
#define MAXFILE         20
#define CBEXTMAX        20

#define OF_ERR_FNF 2

// #define NOTTINPLACE
#define PATCHGDI

typedef BOOL (NEAR PASCAL *NEXTFONT)(WORD, void FAR *, LPSTR, LPSTR, LPSTR);

extern short nCurSel;
extern WORD wBrowseDoneMessage;
extern char szDot[];
extern PSTR pszClose;

void  NEAR PASCAL ConvertExtension(LPSTR pszFile, LPSTR szExt);
extern void  NEAR PASCAL FontSelChange(HWND);

BOOL FAR PASCAL TTEnabled(void);



// find the extension on a file and change it to szExt

void NEAR PASCAL ConvertExtension(LPSTR lpszFile, LPSTR lpszExt)
{
  LPSTR lpch;

  if (!(lpch=StrRChr(lpszFile, NULL, '\\')))
      lpch = lpszFile;
  if (lpch=StrChr(lpch, '.'))
      *lpch = '\0';
  lstrcat(lpszFile, lpszExt);
}


BOOL NEAR PASCAL IsCompressed(LPSTR szFile)
{
  static char szCmpHdr[] = "SZDD\x88\xf0'3";

  BOOL bRet = FALSE;

  int fh;
  OFSTRUCT of;
  char buf[sizeof(szCmpHdr)];

  if ((fh=OpenFileWithShare(szFile, &of, OF_READ)) == -1)
      return(FALSE);
  buf[sizeof(buf)-1] = '\0';
  if (_lread(fh, buf, sizeof(buf)-1)==sizeof(buf)-1 && !lstrcmp(buf, szCmpHdr))
      bRet = TRUE;
  _lclose(fh);
  return(bRet);
}


short FAR PASCAL IsNewExe(LPBUFTYPE lpFile)
{
  int result = FALSE;
  int fh;
  struct exe_hdr oeHeader;
  struct new_exe neHeader;
  char cBytes;
  long lNewHeader;
  OFSTRUCT ofstruct;

  if ((fh = LZOpenFile(lpFile->name, &ofstruct, NULL)) > -1)
    {
      LZRead(fh, (LPSTR)&oeHeader, sizeof(oeHeader));
      if (oeHeader.e_magic == EMAGIC && oeHeader.e_lfanew)
          lNewHeader = oeHeader.e_lfanew;
      else
          lNewHeader = 0L;
      LZSeek(fh, lNewHeader, SEEK_BEG);
      LZRead(fh, (LPSTR)&neHeader, sizeof(neHeader));
      if (neHeader.ne_magic == NEMAGIC)
          {
            LZSeek(fh, neHeader.ne_restab+lNewHeader, SEEK_BEG);
            LZRead(fh, (LPSTR)&cBytes, 1);

/* Limit check 6 August 1990  clarkc */
            if (cBytes > MODNAMEMAX - 1)
                cBytes = MODNAMEMAX - 1;

            LZRead(fh, (LPSTR)lpFile->ModName, cBytes);
            *((lpFile->ModName)+cBytes) = 0;
          /* seek to the string (location+size of header) */
            LZSeek(fh, neHeader.ne_nrestab, SEEK_BEG);
          /* read in the description */
            LZRead(fh, (LPSTR)&cBytes, 1);
            cBytes = ((int) cBytes < DESCMAX-1) ? cBytes : (char) (DESCMAX-1);
            lpFile->desc[LZRead(fh, (LPSTR)lpFile->desc, (int)cBytes)] = 0;
            result = TRUE;
          }
      LZClose(fh);
    }
  return(result);
}

// in:
//	szFile		file name to validate
// out:
//	szDesc		on succes name of TT file or description from exehdr
//	lpbTrueType	set to TRUE if the font was a truetype font
//
// returns:
//	TRUE success, FALSE failure

BOOL FAR PASCAL ValidFontFile(LPSTR lpszFile, LPSTR lpszDesc, BOOL FAR *lpbTrueType)
{
  BUFTYPE File;
  LPSTR lpch;

  *lpszDesc = 0;
  *lpbTrueType = FALSE;
  lstrcpy(File.name, lpszFile);

  if (IsTrueType(&File)) {
      *lpbTrueType = TRUE;
      wsprintf(lpszDesc, "%s (%s)", (LPSTR)File.desc, (LPSTR)szTrueType);
      return TRUE;
  }

  if (IsNewExe(&File)) {

      File.desc[7] = '\0';                      /* This does not requre DBCS */
      if (!lstrcmp(File.desc, "FONTRES")) {
          lpch = strscan(File.desc + 8, ":");
          if (*lpch)
              StripBlanks(++lpch);
          lstrcpy(lpszDesc, lpch);

	  return TRUE;
      }
      return FALSE;
  }

  return FALSE;
}


BOOL NEAR PASCAL UniqueFilename(LPSTR lpszDst, LPSTR lpszSrc, LPSTR lpszDir)
{
  char szFullPath[PATHMAX];
  LPSTR lpszFile, lpszSrcExt, lpszDstExt;
  OFSTRUCT of;
  WORD digit = 0;

  lstrcpy(szFullPath, lpszDir);
  lstrcpy(lpszFile=BackslashTerm(szFullPath), lpszSrc);
  if (!(lpszSrcExt=StrChr(lpszSrc, '.')))
      lpszSrcExt = szDot;

  if (OpenFileWithShare(szFullPath, &of, OF_EXIST)==-1
	&& of.nErrCode==OF_ERR_FNF
	&& GetModuleHandle(lpszFile)<=1)
      goto AllDone;

  if (!(lpszDstExt=StrChr(lpszFile, '.')))
      lpszDstExt = lpszFile + lstrlen(lpszFile);
  while (lpszDstExt-lpszFile < 7)
      *lpszDstExt++ = '_';

  do
    {
      char szTemp[8];

      wsprintf(szTemp, "%X", digit++);
      if (digit++ > 0x4000)
	  return(FALSE);
      lstrcpy(lpszFile+8-lstrlen(szTemp), szTemp);
      lstrcat(lpszFile, lpszSrcExt);
    }
  while (OpenFileWithShare(szFullPath, &of, OF_EXIST)!=-1
	|| of.nErrCode!=OF_ERR_FNF
	|| GetModuleHandle(lpszFile)>1) ;

AllDone:
  lstrcpy(lpszDst, lpszFile);
  return(TRUE);
}


/* We now have a callback, so that this function is called before the
 * browse dialog is dismissed, so that we don't have to do everything twice
 */
void NEAR PASCAL AddFonts(HWND hwndFontDlg, BOOL bInPlace,
      NEXTFONT lpfnNextFont, void FAR *lpData)
{
  char szDesc[DESCMAX];
  char szDir[PATHMAX];
  char szTemp[PATHMAX];
  char szSrcName[MAXFILE];
  char szDstName[PATHMAX];
  LPSTR lpszDstDir;
  LPSTR lpszDstName;
  BOOL bTrueType;
  BOOL bThisOneInPlace;
  HWND hListFonts;
  OFSTRUCT of;
  WORD wSrcDirLen, wCount;

  BOOL bInShared = FALSE;
  BOOL bFontsInstalled = FALSE;

  szDir[0] = '.';
  szDir[1] = '\\';
  szDir[2] = '\0';
  wSrcDirLen = 2;

  hListFonts = GetDlgItem(hwndFontDlg, LBOX_INSTALLED);
  SendMessage(hListFonts, LB_SETSEL, 0, -1L);

  BackslashTerm(szSharedDir);

  for (wCount=0; ; ++wCount)
    {
      bTrueType = (*lpfnNextFont)(wCount, lpData, szDstName, szSrcName, szDesc);

      /* Check that a file name was given
       */
      if (!*szSrcName)
	  break;

      /* If they gave us a new dir, then check if it is remote
       */
      if (*szDstName && (BackslashTerm(szDstName), lstrcmp(szDstName, szDir)))
	{
	  lstrcpy(szDir, szDstName);
	  wSrcDirLen = lstrlen(szDir);

	  if (bInPlace)
	    {
	      switch (GetDriveType((*szDir-'A')&31))
		{
		  case DRIVE_REMOTE:
		  case DRIVE_REMOVABLE:
		    if (MyMessageBox(hwndFontDlg, ERRORS+6, INITS+1,
			  MB_YESNO|MB_ICONEXCLAMATION) != IDYES)
			goto NoMoreFonts;
		}
	    }

	  bInShared = !lstrcmpi(szDir, szSharedDir);
	}

      AnsiUpper(szSrcName);
      lstrcpy(szDstName, szDir);
      lstrcat(szDstName, szSrcName);

      if (!*szDesc)
	{
	  /* Check if its a valid font file */
	  if (!ValidFontFile(szDstName, szDesc, &bTrueType)) 
	    {
	      /* This is an invalid font
	       */
	      if (MyMessageBox(hwndFontDlg, bTrueType ? MYFONT+12 : MYFONT+11,
		    MYFONT+7, MB_OKCANCEL|MB_ICONEXCLAMATION,
		    (LPSTR)(*szDesc?szDesc:szSrcName)) == IDCANCEL)
		  goto NoMoreFonts;
	      goto NextSelection;
	    }
	}

      if (GetProfileString(szFonts, szDesc, szNull, szTemp, sizeof(szTemp)))
	{
	  /* "Font is already loaded"
	   */
	  if (MyMessageBox(hwndFontDlg, MYFONT+21, INITS+1,
		MB_OKCANCEL|MB_ICONEXCLAMATION, (LPSTR)szDesc) == IDCANCEL)
	      goto NoMoreFonts;
	  goto NextSelection;
	}

      if (bThisOneInPlace = bInPlace || bInShared)
	{
	  if (IsCompressed(szDstName))
	    {
	      if (bInPlace)
		{
		  /* "Font is compressed"
		   */
		  switch (MyMessageBox(hwndFontDlg, ERRORS+9, INITS+1,
			MB_YESNOCANCEL|MB_ICONEXCLAMATION, (LPSTR)szDesc))
		    {
		      case IDCANCEL:
			goto NoMoreFonts;

		      case IDNO:
			goto NextSelection;

		      default:
		      /* This is IDYES or NOMEM */
			break;
		    }
		}

	      bThisOneInPlace = FALSE;
	    }
	}

#ifdef NOTTINPLACE
      if (bThisOneInPlace && (GetModuleHandle(szSrcName)>=1 ||
	    (!bInShared && bTrueType)))
#else
      if (bThisOneInPlace && !bTrueType && !bInShared &&
	    GetModuleHandle(szSrcName)>1)
#endif
	{
	  /* BUG: We still need to write win.ini line
	   */
	  if (bInShared)
	      goto NextSelection;

	  /* "Cannot use font in place; do you want to install in
	   * the shared dir?"
	   */
	  bThisOneInPlace = FALSE;
	}

      /* szDstName should already have the full source file name
       */
      if (bThisOneInPlace)
	{
	  if (bTrueType && !bInShared)
	    {
	      lpszDstDir = szNull;
	    }
	  else
	    {
	      lstrcpy(szDstName, szSrcName);
	      lpszDstDir = szDir;
	    }
	}
      else
	{
	  LPSTR pszFiles[2];
	  DWORD dwIF;

	  /* Let LZ tell us what the name should have been
	   */
	  GetExpandedName(szDstName, szDstName);
	  lstrcpy(szDstName, szDstName+wSrcDirLen);

	  if (!(UniqueFilename(szDstName, szDstName, szSharedDir)))
	    {
	      if (MyMessageBox(hwndFontDlg, MYFONT+19, MYFONT+7,
		    MB_OKCANCEL | MB_ICONEXCLAMATION, (LPSTR)szDesc) ==IDCANCEL)
		  goto NoMoreFonts;
	      goto NextSelection;
	    }
	  lpszDstDir = szSharedDir;

	  pszFiles[0] = szSrcName;
	  pszFiles[1] = szDstName;

	  lstrcpy(szDirOfSrc, szDir);
	  if ((dwIF=InstallFiles(hwndFontDlg, pszFiles, 1, NULL, IFF_SRCANDDST))
		&01)
	      goto NoMoreFonts;
	  if (dwIF & 02)
	      goto NextSelection;
	}

      /* If it is a TrueType font, generate a *.FOT file
       */
      if (bTrueType) 
	{
	  HDC hDC;

	  hDC = GetDC(NULL);

	  lstrcpy(szTemp, szSharedDir);
	  ConvertExtension(szSrcName, szFOT);

#ifdef PATCHGDI
	  if (*lpszDstDir)
	      *(BackslashTerm(lpszDstDir)-1) = '\0';
#endif
	  if (!UniqueFilename(lpszDstName=BackslashTerm(szTemp),
		szSrcName, szSharedDir) ||
		!CreateScalableFontResource(NULL, szTemp, szDstName, lpszDstDir))
	    {
	      ReleaseDC(NULL, hDC);

#ifndef NOTTINPLACE
	      if (!bThisOneInPlace)
#endif
		{
		  lstrcpy(szTemp, szSharedDir);
		  lstrcpy(BackslashTerm(szTemp), szDstName);
		  OpenFile(szTemp, &of, OF_DELETE);
		}

	      if (MyMessageBox(hwndFontDlg, TTEnabled() ? MYFONT+16 : MYFONT+22,
		    MYFONT+7, MB_OKCANCEL | MB_ICONEXCLAMATION, (LPSTR)szDesc)
		    == IDCANCEL)
		  goto NoMoreFonts;

	      goto NextSelection;
	    }

	  ReleaseDC(NULL, hDC);
	}
      else
	{
	  lpszDstName = szDstName;
	  lstrcpy(szTemp, lpszDstDir);
	  lstrcpy(BackslashTerm(szTemp), szDstName);
	}

      /* Add the font resource */
      if (!AddFontResource(szTemp)) 
	{
	  if (bTrueType || !bThisOneInPlace)
	    {
	      OpenFile(szTemp, &of, OF_DELETE);

#ifdef NOTTINPLACE
	      if (bTrueType)
#else
	      if (bTrueType && !bThisOneInPlace)
#endif
		{
		  lstrcpy(szTemp, szSharedDir);
		  lstrcpy(BackslashTerm(szTemp), szDstName);
		  OpenFile(szTemp, &of, OF_DELETE);
		}
	    }

	  /* Report error adding font resource */
	  if (MyMessageBox(hwndFontDlg, MYFONT+19, MYFONT+20,
		MB_OKCANCEL | MB_ICONEXCLAMATION, (LPSTR)szDesc) == IDCANCEL)
	      goto NoMoreFonts;

	  goto NextSelection;
	}

      WriteProfileString(szFonts, szDesc,
	    bInShared || !bInPlace ? lpszDstName : szTemp);

      SendMessage(hListFonts, LB_SETSEL, 1, SendMessage(hListFonts,
	    LB_ADDSTRING, NULL, (LONG)(LPSTR)szDesc));
      UpdateWindow(hListFonts);

      bFontsInstalled = TRUE;

NextSelection:
      ;
    }
NoMoreFonts:

  if (bFontsInstalled)
    {
      SendWinIniChange(WININIFONTS);
      SetDlgItemText(hwndFontDlg, IDOK, pszClose);
      nCurSel = -1;
      FontSelChange(hwndFontDlg);
    }
}


// drag drop file install.  with SHIFT key pressed we do in place.

BOOL NEAR PASCAL NextDropFont(WORD wCount, HANDLE FAR *lphDrop,
      LPSTR szDir, LPSTR szFile, LPSTR szDesc)
{
  LPSTR lpTemp;

  /* Return no file if there is an error; always return no description
   */
  *szFile = *szDesc = '\0';

  if (!DragQueryFile(*lphDrop, wCount, szDir, PATHMAX))
      return(0);
  if (!(lpTemp=StrRChr(szDir, NULL, '\\')))
      return(0);

  /* Get the file name, and terminate the dir name
   */
  ++lpTemp;
  lstrcpy(szFile, lpTemp);
  *lpTemp = '\0';

  /* The return value means nothing since there is no description
   */
  return(0);
}

void NEAR PASCAL FontsDropped(HWND hwnd, HANDLE hDrop)
{
  AddFonts(hwnd, GetKeyState(VK_SHIFT)<0, NextDropFont, &hDrop);
  DragFinish(hDrop);
}


int nFontsToGo = 0;
int nNumFonts;
HWND hWndAddFonts = NULL;
int nSelItem = -1;

VOID NEAR PASCAL FilesToDescs(VOID)
{
  int nItem;
  char szFileName[MAXFILE];
  char szDesc[DESCMAX];
  char szTemp[DESCMAX];
  char szFontsRead[PATHMAX];
  BOOL bTrueType;
  MSG msg;
  HWND hListFiles, hListDesc, hStat, hwndAll;

  if (!hWndAddFonts || !nFontsToGo)
      return;

  hListFiles = GetDlgItem(hWndAddFonts, lst1);
  hListDesc = GetDlgItem(hWndAddFonts, ctlLast+1);
  hStat = GetDlgItem(hWndAddFonts, ctlLast+3);
  hwndAll = GetDlgItem(hWndAddFonts, psh16);

  if (nFontsToGo < 0)
    {
      if (GetFocus()==hListDesc || GetFocus()==hwndAll)
	  SendMessage(hWndAddFonts, WM_NEXTDLGCTL,
		GetDlgItem(hWndAddFonts, lst2), 1L);

      EnableWindow(hListDesc, FALSE);
      EnableWindow(hwndAll, FALSE);
      SendMessage(hListDesc, LB_RESETCONTENT, 0, 0L);
      UpdateWindow(hListDesc);

      SendMessage(hStat, WM_SETTEXT, 0, (LONG)(LPSTR)szNull);

      if (!(nNumFonts=nFontsToGo=(int)SendMessage(hListFiles, LB_GETCOUNT,
	    0, 0L)))
	  goto ThereAreNoFonts;

      SendMessage(hListDesc, WM_SETREDRAW, 0, 0L);
    }

  LoadString(hInst, MYFONT+23, szFontsRead, sizeof(szFontsRead));
  /* We want to read at least one
   */
  goto ReadNext;

  for ( ; nFontsToGo; )
    {
      if (PeekMessage(&msg, NULL, 0, 0, PM_NOREMOVE))
	  return;

ReadNext:
      if (SendMessage(hListFiles, LB_GETTEXT, --nFontsToGo,
	    (LONG)(LPSTR)szFileName) == LB_ERR)
	  continue;

      wsprintf(szDesc, szFontsRead,
	    (int)((long)(nNumFonts-nFontsToGo)*100/nNumFonts));
      SendMessage(hStat, WM_SETTEXT, 0, (LONG)(LPSTR)szDesc);

      if (!ValidFontFile(szFileName, szDesc, &bTrueType) || !szDesc[0])
	  continue;

      if ((nItem=(int)SendMessage(hListDesc, LB_ADDSTRING, 0,
	    (LONG)(LPSTR)szDesc)) == LB_ERR)
	  continue;

      if ((SendMessage(hListDesc, LB_GETTEXT, nItem-1, (LONG)(LPSTR)szTemp)
	    !=LB_ERR && !lstrcmp(szTemp, szDesc)) ||
	    (SendMessage(hListDesc, LB_GETTEXT, nItem+1, (LONG)(LPSTR)szTemp)
	    !=LB_ERR && !lstrcmp(szTemp, szDesc)))
	  SendMessage(hListDesc, LB_DELETESTRING, nItem, 0L);
      SendMessage(hListDesc, LB_SETITEMDATA, nItem,
	    MAKELONG(nFontsToGo, bTrueType));
    }

  SendMessage(hStat, WM_SETTEXT, 0, (LONG)(LPSTR)szNull);

  if ((int)SendMessage(hListDesc, LB_GETCOUNT, 0, 0L) > 0) {
      EnableWindow(hListDesc, TRUE);
      EnableWindow(hwndAll, TRUE);
  } else {
ThereAreNoFonts:
      LoadString(hInst, MYFONT+29, szFontsRead, sizeof(szFontsRead));
      SendMessage(hListDesc, LB_ADDSTRING, 0, (LONG)(LPSTR)szFontsRead);
  }

  SendMessage(hListDesc, WM_SETREDRAW, 1, 0L);
  InvalidateRect(hListDesc, NULL, TRUE);
}


struct tagDlgFontInfo
  {
    HWND hListDesc;
    HWND hListFiles;
    LPOPENFILENAME lpOfn;
  } ;

BOOL NEAR PASCAL NextDlgFont(WORD wCount,
      struct tagDlgFontInfo FAR *lpDlgFontInfo,
      LPSTR szDir, LPSTR szFile, LPSTR szDesc)
{
  int nSel;
  DWORD dwSel;
  LPSTR lpTemp;

  /* If we bug out early, then return with no file (meaning the end)
   */
  *szDir = *szFile = *szDesc = '\0';

  /* Check that some file is still selected
   */
  if (!(WORD)SendMessage(lpDlgFontInfo->hListDesc, LB_GETSELITEMS, 1,
	(LONG)(LPSTR)&nSel))
      return(0);

  /* Fill in the directory if this is the first time through
   */
  if (wCount == 0)
    {
      lstrcpy(szDir, lpDlgFontInfo->lpOfn->lpstrFile);
      if (!(lpTemp=StrRChr(szDir, NULL, '\\')))
	  return(0);
      lpTemp[1] = '\0';
    }

  /* Unselect the first selected file, and get its desc, filename,
   * and return whether it is truetype
   */
  SendMessage(lpDlgFontInfo->hListDesc, LB_SETSEL, 0, (LONG)nSel);
  SendMessage(lpDlgFontInfo->hListDesc, LB_GETTEXT, nSel, (LONG)szDesc);
  dwSel = SendMessage(lpDlgFontInfo->hListDesc, LB_GETITEMDATA, nSel, 0L);
  SendMessage(lpDlgFontInfo->hListFiles, LB_GETTEXT, LOWORD(dwSel),
	(LONG)szFile);

  return(HIWORD(dwSel));
}


// Hooks into common dialog to allow size of selected files to be displayed.
BOOL CALLBACK FontHookProc(HWND hDlg, WORD iMessage, WORD wParam, LONG lParam)
{
  HWND hListFiles, hListDesc;
  int nCount;

  switch (iMessage)
    {
      case WM_INITDIALOG:
	hWndAddFonts = hDlg;
	CheckDlgButton(hDlg, chx2, TRUE);
	nFontsToGo = -1;
	break;

      case WM_DESTROY:
	hWndAddFonts = NULL;
	break;

      case WM_COMMAND:
	switch (wParam)
	  {
	    case ctlLast+1:
	      switch (HIWORD(lParam))
		{
		  case LBN_DBLCLK:
		    PostMessage(hDlg, WM_COMMAND, IDOK,
			  MAKELONG(GetDlgItem(hDlg, IDOK), BN_CLICKED));
		    break;

		  case LBN_SELCHANGE:
DescToFiles:
		    hListFiles = GetDlgItem(hDlg, lst1);
		    hListDesc = GetDlgItem(hDlg, ctlLast+1);

		    if (SendMessage(hListDesc, LB_GETSELCOUNT, 0, 0L) > 0)
		      {
			/* Just select the first file if there is any selection
			 */
			SendMessage(hListDesc, LB_GETSELITEMS, 1,
			      (LONG)(LPSTR)&nCount);
			nCount = (int)SendMessage(hListDesc, LB_GETITEMDATA,
			      nCount, 0L);
			SendMessage(hListFiles, LB_SETCURSEL, nCount, 0L);
		      }
		    else
		      {
			/* Select no files and clear the edit field
			 */
			SendMessage(hListFiles, LB_SETCURSEL, -1, 0L);
			SendDlgItemMessage(hDlg, edt1, WM_SETTEXT, 0,
			      (LONG)(LPSTR)szNull);
		      }

		    SendMessage(hDlg, WM_COMMAND, lst1,
			  MAKELONG(hListFiles, LBN_SELCHANGE));
		  }
	      break;

	    case psh16:	// select all
	      SendDlgItemMessage(hDlg, ctlLast+1, LB_SETSEL, TRUE, -1L);
	      goto DescToFiles;

	    case lst2:
	      if (HIWORD(lParam) == LBN_DBLCLK)
		  nFontsToGo = -1;
	      break;

	    case cmb2:
	      switch (HIWORD(lParam))
		{
		  case CBN_DROPDOWN:
		    nSelItem = (int)SendMessage(LOWORD(lParam), CB_GETCURSEL,
			  0, 0L);
		    break;

		  case CBN_CLOSEUP:
		    if (nSelItem != (int)SendMessage(LOWORD(lParam),
			  CB_GETCURSEL, 0, 0L))
			nFontsToGo = -1;
		    nSelItem = -1;
		    break;

		  case CBN_SELCHANGE:
		    if (nSelItem == -1)
			nFontsToGo = -1;
		    break;
		}
	      break;

	    case IDOK:
	    case IDCANCEL:
	    case IDABORT:
	      nFontsToGo = -1;
	      break;
	  }
	break;

      default:
	if (iMessage == wBrowseDoneMessage)
	  {
	    HWND hFontDlg;
	    struct tagDlgFontInfo DlgFontInfo;

	    DlgFontInfo.lpOfn = (LPOPENFILENAME)lParam;
	    EnableWindow(hFontDlg=DlgFontInfo.lpOfn->hwndOwner, TRUE);
	    SetFocus(hFontDlg);
	    DlgFontInfo.hListFiles = GetDlgItem(hDlg, lst1);
	    DlgFontInfo.hListDesc = GetDlgItem(hDlg, ctlLast+1);

	    ShowWindow(hDlg, SW_HIDE);

	    // force buttons to repaint
	    UpdateWindow(hFontDlg);

	    AddFonts(hFontDlg, !IsDlgButtonChecked(hDlg, chx2), NextDlgFont,
		  &DlgFontInfo);
	  }
	break;
    }

  return FALSE;  // commdlg, do your thing
}

