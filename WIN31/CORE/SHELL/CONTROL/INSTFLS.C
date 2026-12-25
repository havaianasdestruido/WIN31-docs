/*

instfls.c
contained in Control Panel

This file holds all the code for installing any kind of file.

*/


/*****************************************************/
/******************** Include Files ******************/
/*****************************************************/

#include "cutout.h"
#include "control.h"
#include <ver.h>
#include <version.h>
#include <commdlg.h>
#include <dlgs.h>


/*****************************************************/
/******************** Globals ************************/
/*****************************************************/

char szTestOpen[] = "a:a";
char szDisks[] = "Disks";
char szOEMDisks[] = "OEMDisks";
char szVersion[] = VERSION;
char szInstalled[] = "installed";
BOOL bFindOEM = FALSE;

extern char szSetupDir[];
extern char szNo[];
extern char szYes[];
extern PSTR pszCtlIni;
extern HANDLE hAutoInstall;
extern WORD wBrowseDoneMessage;


/*****************************************************/
/******************** Defines ************************/
/*****************************************************/

#define RECOVERABLEERROR (VIF_SRCOLD | VIF_DIFFLANG | VIF_DIFFCODEPG | VIF_DIFFTYPE)
#define UNRECOVERABLEERROR (VIF_FILEINUSE | VIF_OUTOFSPACE | VIF_CANNOTCREATE | VIF_CANNOTDELETE | VIF_CANNOTRENAME | VIF_OUTOFMEMORY | VIF_CANNOTREADDST)
#define READONLY (1)

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif


/*****************************************************/
/******************** Functions **********************/
/*****************************************************/


/* Fill in the lpName string with the name of the disk specified
 * in the lpDisk string.  This name is retrieved from the [disks]
 * or [oemdisks] section of setup.inf.
 * Returns: TRUE if name was found, FALSE otherwise
 * Assumes: lpName buffer is at least PATHMAX bytes
 */
BOOL NEAR PASCAL GetInstDiskName(LPSTR lpDisk, LPSTR lpName)
{
  if (GetPrivateProfileString(szDisks, lpDisk, szNull, lpName,
	PATHMAX, szSetupInfPath))
      return(TRUE);
  return(GetPrivateProfileString(szOEMDisks, lpDisk, szNull, lpName,
	PATHMAX, szSetupInfPath) != 0);
}


BOOL FAR PASCAL IsDriveReady(LPSTR lpszPath)
{
  OFSTRUCT ofstruct;
  BOOL bReady;
  MSG msg;

  szTestOpen[0] = lpszPath[0];
  szTestOpen[1] = lpszPath[1];

  bReady = OpenFile(!IsDBCSLeadByte(szTestOpen[0]) && szTestOpen[1]==':' ?
	szTestOpen : szTestOpen + 2, &ofstruct, OF_PARSE) != -1;

  /* Repaint our window if necessary, and let everybody else do the same
   */
  while (PeekMessage(&msg, NULL, WM_PAINT, WM_PAINT, PM_REMOVE))
    {
      TranslateMessage(&msg);
      DispatchMessage(&msg);
    }

  return(bReady);
}


// Hooks into common dialog to show only directories
BOOL CALLBACK AddFileHookProc(HWND hDlg, WORD iMessage,
      WORD wParam, LONG lParam)
{
  HWND hTemp;

  switch (iMessage)
    {
      case WM_INITDIALOG:
	{
	  char szTemp[200];

	  GetDlgItemText(((LPOPENFILENAME)lParam)->hwndOwner, IDRETRY,
		szTemp, sizeof(szTemp));
	  SetDlgItemText(hDlg, ctlLast+1, szTemp);

	  goto PostMyMessage;
	}

      case WM_COMMAND:
	switch (wParam)
	  {
	    case lst2:
	    case cmb2:
	    case IDOK:
PostMyMessage:
	      PostMessage(hDlg, WM_COMMAND, ctlLast+2, 0L);
	      break;

	    case pshHelp:
	      goto DoHelp;

	    case ctlLast+2:
	      if (SendMessage(hTemp=GetDlgItem(hDlg, lst1), LB_GETCOUNT,
		    0, 0L))
		{
		  SendMessage(hTemp, LB_SETCURSEL, 0, 0L);
		  SendMessage(hDlg, WM_COMMAND, lst1,
			MAKELONG(hTemp, LBN_SELCHANGE));
		  break;
		}

	      SetDlgItemText(hDlg, edt1, szDrv);
	      break;
	  }
	break;

      default:
	if (iMessage == wHelpMessage)
	  {
DoHelp:
	    CPHelp(hDlg);
	    return(TRUE);
	  }
	else if (iMessage == wBrowseDoneMessage)
	  {
	    OFSTRUCT of;
	    int fh;
	    LPOPENFILENAME lpOFN;

	    lpOFN = (LPOPENFILENAME)lParam;

	    if (!bFindOEM)
	      {
		lstrcpy(lpOFN->lpstrFile+lpOFN->nFileOffset, szDrv);
	      }

	    if ((fh=LZOpenFile(lpOFN->lpstrFile, &of, OF_READ)) == -1)
	      {
		MyMessageBox(hDlg, ERRORS+8, INITS+1, MB_OK|MB_ICONINFORMATION,
		      (LPSTR)szDrv);
		/* return TRUE so commdlg does not exit
		 */
		return(TRUE);
	      }
	    LZClose(fh);
	  }
    }

  return FALSE;  // commdlg, do your thing
}


VOID NEAR PASCAL FormatAddFilePrompt(LPSTR szStr2)
{
  char szString[256], szStr3[200];
  LPSTR pszStart, pszEnd;

  /* Set the prompt to specify the disk
   */
  if (nDisk && GetInstDiskName((LPSTR)&nDisk, szStr3)
	&& (pszStart=StrChr(szStr3, '"'))
	&& (pszEnd=StrChr(++pszStart, '"')))
    {
      *pszEnd = '\0';
      LoadString(hInst, INSTALLIT, szString, sizeof(szString));
      wsprintf(szStr2, szString, (LPSTR)pszStart, (LPSTR)szDrv);
    }
  else
    {
      LoadString(hInst, INSTALLIT + 1, szString, sizeof(szString));
      wsprintf(szStr2, szString, (LPSTR)szDrv);
    }
}


BOOL CALLBACK AddFileDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  switch (message)
    {
      case WM_INITDIALOG:
        SetDlgItemText(hDlg, IDRETRY,  (LPSTR)lParam);
        SendDlgItemMessage(hDlg, COLOR_SAVE, EM_LIMITTEXT, PATHMAX - 20, 0L);
        SetDlgItemText(hDlg, COLOR_SAVE, szDirOfSrc);
        SendDlgItemMessage(hDlg, COLOR_SAVE, EM_SETSEL, 0, 0x7FFF0000);
        return(TRUE);

      case WM_COMMAND:
        switch(wParam)
          {
            case IDOK:
              GetDlgItemText(hDlg, COLOR_SAVE,  szDirOfSrc, PATHMAX);
	      StripBlanks(szDirOfSrc);
	      BackslashTerm(szDirOfSrc);

            case IDCANCEL:
              EndDialog(hDlg, wParam == IDOK);
              return(TRUE);

	    case IDD_BROWSE:
	      {
		OPENFILENAME OpenFileName;
		char szPath[PATHMAX];
		char szFilter[20];
		DWORD dwSave;
		int temp;
		LPSTR lpTemp;

		szFilter[0] = 'a';
		szFilter[1] = '\0';
		if (bFindOEM)
		  {
		    lstrcpy(szFilter+2, "*.dr?;*.wp?");
		  }
		else
		  {
		    lstrcpy(szFilter+2, szDrv);
		    if (!(lpTemp=StrChr(szFilter+2, '.')))
			lpTemp = szFilter+2+lstrlen(szFilter+2);
		    lstrcpy(lpTemp, ".*");
		  }

		*szPath = '\0';
		GetDlgItemText(hDlg, COLOR_SAVE, szDirOfSrc, PATHMAX);

		// Save context.
		dwSave = dwContext;
		dwContext = IDH_DLG_BROWSE;

		OpenFileName.lStructSize = sizeof(OPENFILENAME);
		OpenFileName.hwndOwner = hDlg;
		OpenFileName.hInstance = hInst;
		OpenFileName.lpstrFilter = szFilter;
		OpenFileName.lpstrCustomFilter = NULL;
		OpenFileName.nMaxCustFilter = 0;
		OpenFileName.nFilterIndex = 1;
		OpenFileName.lpstrFile = (LPSTR)szPath;
		OpenFileName.nMaxFile = sizeof(szPath);
		OpenFileName.lpstrInitialDir = (LPSTR)szDirOfSrc;
		OpenFileName.lpstrTitle = NULL;
		OpenFileName.Flags = OFN_HIDEREADONLY | OFN_ENABLEHOOK | 
				OFN_ENABLETEMPLATE | 
				OFN_SHOWHELP | OFN_NOCHANGEDIR;
		OpenFileName.lCustData = MAKELONG(hDlg, 0);
		OpenFileName.lpfnHook = AddFileHookProc;
		OpenFileName.lpTemplateName =(LPSTR)MAKEINTRESOURCE(DLG_BROWSE);
		OpenFileName.nFileOffset = 0;
		OpenFileName.nFileExtension = 0;
		OpenFileName.lpstrDefExt = NULL;
		OpenFileName.lpstrFileTitle = NULL;

		temp = GetOpenFileName(&OpenFileName);
		dwContext = dwSave;

		UpdateWindow(hDlg);	// force buttons to repaint

		if (temp)
		  {
		    szPath[OpenFileName.nFileOffset] = '\0';
		    SetDlgItemText(hDlg, COLOR_SAVE, szPath);
		  }
#ifdef DEBUG
		else
		  {
		    wsprintf(szPath, "Commdlg error = 0x%04x",
			  temp=LOWORD(CommDlgExtendedError()));
		    if (temp)
			MessageBox(hDlg, szPath, "Control",
			      MB_OK|MB_ICONINFORMATION);
		  }
#endif

		break;
	      }

	    case IDD_HELP:
	      goto DoHelp;
          }
	break;

      default:
	if (message == wHelpMessage) {
DoHelp:
		CPHelp(hDlg);
		return TRUE;
	} else
		return FALSE;

    }
  return (FALSE);                           /* Didn't process a message    */
}


LPSTR FAR PASCAL BackslashTerm(LPSTR lpszPath)
{
  LPSTR lpszEnd;

  lpszEnd = lpszPath + lstrlen(lpszPath);

#ifndef DBCS
  if (!*lpszPath)
      goto AddBackslash;
#endif

  /* Get the end of the source directory
   */
  switch(*AnsiPrev(lpszPath, lpszEnd=(lpszPath + lstrlen(lpszPath))))
    {
      case '\\':
	break;

      default:
AddBackslash:
	*lpszEnd++ = '\\';
	*lpszEnd = '\0';
    }
  return lpszEnd;
}


PSTR FAR PASCAL CopyString(LPSTR szStr)
{
  PSTR pStr;

  if(pStr=(PSTR)LocalAlloc(LMEM_FIXED, lstrlen(szStr) + 1))
     lstrcpy(pStr, szStr);
  return(pStr);
}


PSTR FAR PASCAL MyLoadString(WORD wId)
{
  char szString[258]; /* RC limits strings to 256 chars */

  if (!LoadString(hInst, wId, szString, sizeof(szString)))
      return(NULL);
  else
      return(CopyString(szString));
}

/* This copies a string up to a given char (not including the char)
 * into another string, up to a maximum number of chars
 * Notice that wMax includes the terminating NULL, while StrCpyN
 * does not
 */

LPSTR FAR PASCAL CpyToChr(LPSTR lpDest, LPSTR lpSrc, char cChr, int iMax)
{
  LPSTR lpch;
  int len;

  lpch = StrChr(lpSrc, cChr);
  if (lpch)
      len = lpch - lpSrc;
  else
      len = lstrlen(lpSrc);

  iMax--;

  if (len > iMax)
      len = iMax;

  return lpSrc + StrCpyN(lpDest, lpSrc, len);
}


/* Parse a string like '5:hppcl.drv,' into the disk and the driver
 * *nDsk gets the 5, and pszDriver gets "hppcl.drv"
 * It is assumed that the ONE byte before the ':' identifies
 * the disk, and is in '0'-'9' or 'A'-'Z'
 */
VOID FAR PASCAL GetDiskAndFile(LPSTR pszInf, int FAR *nDsk, LPSTR pszDriver, WORD wSize)
{
  LPSTR pszTmp;

  /* Determine the disk on which to find the file; note if a comma comes
   * before a colon, there is no disk specified
   */
  if (!(pszTmp=StrChr(pszInf+1, ':')) || StrRChr(pszInf+1, pszTmp, ','))
    {
      *nDsk = 0;
    }
  else
    {
      pszInf = pszTmp + 1;
      *nDsk = *(pszTmp - 1);
    }

  /* Get the driver name and terminate at the ','
   */
  CpyToChr(pszDriver, pszInf, ',', wSize);
}


/* This attempts to set the attributes of a file; dx is set to 0
 * if the call was successful, -1 otherwise.  ax gets the attributes,
 * or the DOS error.
 */
DWORD NEAR PASCAL GetSetFileAttr(LPSTR lpFileName, WORD wAttr)
{
_asm	push	ds
_asm	mov	cx,wAttr
_asm	mov	ax,0x4300
_asm	cmp	cx,0xffff
_asm	jz	NotSet
_asm	inc	ax
NotSet:
_asm	lds	dx,lpFileName
_asm	int	0x21

/* This line sets dx to 0 if the carry flag is clear, -1 otherwise
 */
_asm	sbb	dx,dx
_asm	mov	ax,cx
_asm	pop	ds

  if(0)return(0);
}


/* This installs files into the system or windows directory
 * On entry, pszFiles is an array of PSTR's of the form "n:filename,..."
 * where n is the disk number, and filename is the file to copy
 * On the first pass, we just eliminate the files that are currently
 * installed, without doing any copying
 * this returns the number of files still to be installed when the
 * user hit cancel
 */
DWORD FAR PASCAL InstallFiles(HWND hwnd, LPSTR FAR *pszFiles, int nCount, 
      INSTALL_PROC lpfnNewFile, WORD wIFFlags)
{
  char szFile[20];
  char szTmpFile[256];
  LPSTR lpDstEnd;
  WORD wOldMode, wFlags, wFF, wErrMsg;
  int i, j, nPass;
  DWORD dwVIF, dwRetVal = 0xffffffffL, dwInWinDir=0, dwMask;
  OFSTRUCT ofstruct;
  BOOL bFilesInUse = FALSE, bOnNet;
  WORD wTmpLen, wDstLen;
  DWORD dwObj = 0L;

  GetPrivateProfileString(szInstalled, szVersion, szNo,
	szFile, sizeof(szFile), pszCtlIni);
  if (lstrcmp(szFile, szYes))
    {
      WritePrivateProfileString(szInstalled, NULL, NULL, pszCtlIni);
      WritePrivateProfileString(szInstalled, szVersion, szYes, pszCtlIni);
    }

  lpDstEnd = BackslashTerm(szSharedDir);
  bOnNet = !lstrcmp(pszWinDir, szSharedDir);

  if (nCount > 31)
      nCount = 31;

  HourGlass(TRUE);

  // Install files.
  for (nPass=0; ; ++nPass)
    {
      for (i=0, dwMask=2; i<nCount; ++i, dwMask<<=1)
	{
	  // Check if already installed.
	  if (!(dwRetVal & dwMask))
	      continue;

	  // Determine the disk and driver name, and check if driver is
	  // already installed.
	  GetDiskAndFile(pszFiles[wIFFlags&IFF_SRCANDDST ? 2*i : i], &nDisk,
		szFile, sizeof(szFile));
	  StripBlanks(szFile);

	  if (nPass == 0)
	    {
	      BOOL bInstalled;

	      if (wIFFlags&IFF_SRCANDDST)
		  lstrcpy(szFile, pszFiles[i*2+1]);

	      GetPrivateProfileString(szInstalled, szFile, szNo,
		    szTmpFile, sizeof(szTmpFile), pszCtlIni);
	      bInstalled = !lstrcmp(szTmpFile, szYes);

	      /* Find the file to see if it is running or currently
	       * installed.
	       */
	      wTmpLen = sizeof(szTmpFile);
	      wDstLen = 0;
	      wFF = VerFindFile(VFFF_ISSHAREDFILE, szFile, NULL, NULL,
		    szTmpFile, &wTmpLen, NULL, &wDstLen);

	      if (wFF & VFF_FILEINUSE)
		{
		  if (lpfnNewFile && (*lpfnNewFile)(hwnd, IF_ALREADY_RUNNING,
			i, pszFiles, szTmpFile)==-1)
		      goto GetOut;
		  bFilesInUse = TRUE;
		  goto FileInstalled;
		}

	      BackslashTerm(szTmpFile);
	      if (!lstrcmpi(szTmpFile, pszWinDir))
		  dwInWinDir |= dwMask;

	      /* Continue if we don't want to see if it has already
	       * been installed
	       */
	      if (!(wIFFlags&IFF_CHECKINI))
		  continue;

	      /* If it is already installed in the destination dir
	       */
	      if (bOnNet)
		{
		  if (!lstrcmpi(szTmpFile, pszSysDir) ||
			((dwInWinDir*dwMask) && bInstalled))
		      goto FileAlreadyInstalled;
		}
	      else if (!lstrcmpi(szTmpFile, pszSysDir) && bInstalled)
		{
FileAlreadyInstalled:
		  if (lpfnNewFile)
		    {
		      switch((*lpfnNewFile)(hwnd, IF_ALREADY_INSTALLED,
			    i, pszFiles, szTmpFile))
			{
			  case (1):
			    break;

			  case (0):
			    continue;

			  case (-1):
			    goto GetOut;
			}
		    }
		  goto FileInstalled;
		}
	      continue;
	    }
	  else if (nPass == 1)
	    {
	      LPSTR pszEnd;

	      if (!nDisk || !GetInstDiskName((LPSTR)&nDisk, szDirOfSrc)
		    || !(pszEnd=StrChr(szDirOfSrc, ',')))
		  continue;
	      *pszEnd = '\0';
	      StripBlanks(szDirOfSrc);

	      /* "." is special, and means there is no default dir.
	       */
	      if (*(WORD *)szDirOfSrc == '.')
		  continue;
	    }

	  /* Notice that this is after the first pass
	   * If the file is currently installed in the Windows dir,
	   * make sure to delete it (or else a file installed in the
	   * system dir will not be found)
	   */
	  wFlags = (dwInWinDir&dwMask) ? 0 : VIFF_DONTDELETEOLD;
	  *szTmpFile = '\0';
	  AnsiUpper(szFile);

DoInstall:
	  wTmpLen = sizeof(szTmpFile);
	  dwVIF = VerInstallFile(wFlags, szFile,
		wIFFlags&IFF_SRCANDDST ? pszFiles[2*i+1] : (LPSTR)szFile,
		szDirOfSrc, szSharedDir, pszWinDir, szTmpFile, &wTmpLen);

	  if (dwVIF & VIF_CANNOTREADSRC)
	      continue;
	  else if (dwVIF & VIF_WRITEPROT)
	    {
	      /* Ask: "Do you want to change attributes?"
	       */
	      switch (MyMessageBox(hwnd, INSTALL+0, INITS+1,
		    MB_YESNOCANCEL|MB_DEFBUTTON2|MB_ICONEXCLAMATION,
		    (LPSTR)szFile))
		{
		  case IDYES:
		    lstrcpy(lpDstEnd, szFile);
		    GetSetFileAttr(szSharedDir,
			  LOWORD(GetSetFileAttr(szSharedDir, 0xffff))
			  & (~READONLY));
		    *lpDstEnd = '\0';
		    goto DoInstall;

		  case IDNO:
DelTempFileInstalled:
		    if (dwVIF & VIF_TEMPFILE)
		      {
			lstrcpy(lpDstEnd, szTmpFile);
			OpenFile(szSharedDir, &ofstruct, OF_DELETE);
			*lpDstEnd = '\0';
		      }
		    goto FileInstalled;

		  default:
DelTempRetCancel:
		    if (dwVIF & VIF_TEMPFILE)
		      {
			lstrcpy(lpDstEnd, szTmpFile);
			OpenFile(szSharedDir, &ofstruct, OF_DELETE);
			*lpDstEnd = '\0';
		      }
		    goto GetOut;
		}
	    }
	  else if (dwVIF & UNRECOVERABLEERROR)
	    {
	      /* Inform about error and quit
	       */
	      if (dwVIF & VIF_FILEINUSE)
		  wErrMsg = INSTALL+1;
	      else if (dwVIF & VIF_OUTOFSPACE)
		  wErrMsg = INSTALL+2;
	      else if (dwVIF & VIF_OUTOFMEMORY)
		  wErrMsg = INSTALL+3;
	      else
		  wErrMsg = INSTALL+4;

	      MyMessageBox(hwnd, wErrMsg, INITS+1, MB_OK|MB_ICONINFORMATION,
		    (LPSTR)szFile);
	      goto DelTempRetCancel;
	    }
	  else if ((dwVIF&RECOVERABLEERROR) && !(wFlags&VIFF_FORCEINSTALL))
	    {
	      static DWORD dwFlags[] =
		{
		  VIF_SRCOLD, VIF_DIFFLANG|VIF_DIFFCODEPG, VIF_DIFFTYPE
		} ;
#define NUMFLAGS (sizeof(dwFlags)/sizeof(dwFlags[0]))
	      PSTR pErr[NUMFLAGS];
	      int nMsgRet, nTemp;

	      for (nTemp=0; nTemp<NUMFLAGS; ++nTemp)
		  if (!(dwVIF&dwFlags[nTemp]) ||
			!(pErr[nTemp]=MyLoadString(INSTALL+5+nTemp)))
		      pErr[nTemp] = szNull;

	      nMsgRet = MyMessageBox(hwnd, INSTALL+8, INITS+1,
		    MB_YESNOCANCEL|MB_DEFBUTTON2|MB_ICONEXCLAMATION,
		    (LPSTR)szFile, (LPSTR)pErr[0],
		    (LPSTR)pErr[1], (LPSTR)pErr[2]);

	      for (nTemp=0; nTemp<NUMFLAGS; ++nTemp)
		  if (pErr[nTemp] != szNull)
		      LocalFree((HANDLE)pErr[nTemp]);

	      switch (nMsgRet)
		{
		  case IDYES:
		    wFlags |= VIFF_FORCEINSTALL;
		    goto DoInstall;

		  case IDNO:
		    goto DelTempFileInstalled;

		  default:
		    goto DelTempRetCancel;
		}
	    }
	  else if (dwVIF)
	    {
	      MyMessageBox(hwnd, INSTALL+9, INITS+1, MB_OK|MB_ICONINFORMATION);
	      goto DelTempRetCancel;
	    }

          if (lpfnNewFile && (*lpfnNewFile)(hwnd, IF_JUST_INSTALLED, i,
		pszFiles, szSharedDir)==-1)
	      goto GetOut;
	  WritePrivateProfileString(szInstalled, szFile,
		(wIFFlags&IFF_CHECKINI) ? (LPSTR)szYes : (LPSTR)NULL,pszCtlIni);

FileInstalled:
	  dwRetVal &= ~dwMask;
	}

      // All done if there are no remaining files; otherwise, get the user to
      // insert a new disk.
      for (i=0, dwMask=2; ; ++i, dwMask<<=1)
	{
	  if (i >= nCount)
	    {
	      dwRetVal &= ~01L;
	      goto GetOut;
	    }
	  if (dwRetVal & dwMask)
	      break;
	}

      /* First pass: save szDirOfSrc and try to use the [disks] directory
       * Second pass: try the setup dir if during setup and not "unlisted"
       * Third pass: restore szDirOfSrc and try that
       * Other passes: prompt for directory
       */
      if (nPass == 0)
	{
	  dwObj = AddStringToObject(0L, szDirOfSrc, ASO_EXACT);
	  continue;
	}
      else if (nPass == 1)
	{
	  if ((hSetup || hAutoInstall) && (wIFFlags&IFF_CHECKINI))
	    {
	      lstrcpy(szDirOfSrc, szSetupDir);
	      continue;
	    }
	  nPass = 2;
	}
      if (nPass == 2)
	{
	  if (HIWORD(dwObj))
	    {
	      lstrcpy(szDirOfSrc, LocalLock(HIWORD(dwObj)));
	      LocalUnlock(HIWORD(dwObj));
	      LocalFree(HIWORD(dwObj));
	      dwObj = 0L;

	      // Check the setup dir (or a:) first; if it is ready, then try to
	      // read the files from it.  Determine if the drive is ready by
	      // parsing "drive:a".

	      if (!(hSetup || hAutoInstall) || !(wIFFlags&IFF_CHECKINI) ||
		    lstrcmpi(szDirOfSrc, szSetupDir))
		{
		  wOldMode = SetErrorMode(1);
		  j = IsDriveReady(szDirOfSrc);
		  SetErrorMode(wOldMode);
		  if (j)
		      continue;
		}
	    }
	  else
	    {
	      lstrcpy(szDirOfSrc, szSetupDir);
	    }
	}

      GetDiskAndFile(pszFiles[wIFFlags&IFF_SRCANDDST ? 2*i:i], &nDisk,szDrv,80);
      AnsiUpper(szDrv);

      HourGlass(FALSE);
      do
	{
	  FormatAddFilePrompt(szTmpFile);
	  i = DoDialogBoxParam(DLG_INSTALL, hwnd, AddFileDlg,
		IDH_DLG_INSERT_DISK, (DWORD)(LPSTR)szTmpFile);
	  if (i <= 0)
	    {
	      if (i == 0)
		  dwRetVal &= ~01L;
	      goto GetOut;
	    }
	} while (!IsDriveReady(szDirOfSrc)) ;
      HourGlass(TRUE);
    }  // while (1)

GetOut:
  if (HIWORD(dwObj))
    {
      lstrcpy(szDirOfSrc, LocalLock(HIWORD(dwObj)));
      LocalUnlock(HIWORD(dwObj));
      LocalFree(HIWORD(dwObj));
    }

  HourGlass(FALSE);
  return(dwRetVal);
}

