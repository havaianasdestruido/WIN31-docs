/*

cpfont.c
contained in Control Panel

This file holds code for the items concerning fonts.:

*/

#include "control.h"
#include <spool.h>      /* to get default device timeouts */
#include <commdlg.h>
#include <shellapi.h>
#include <ver.h>

extern VOID FAR PASCAL DOS3Call(VOID);

#ifndef DBCS
#define IsDBCSLeadByte(x) (FALSE)
#endif

extern PSTR pszClose;

#define FILESONLY 0x0000
#define DIRSONLY  0xC010

HANDLE hLogFonts;
char szOldFileName[81];
short nCurSel;

char szTest[ LF_FACESIZE + 55 ]; /* size of face name + alphabet  */
char szEnable[] = "TTEnable";
char szOnly[] = "TTOnly";

BOOL bTrueTypeSave;
BOOL bTrueTypeOnly;

RECT Orig;

HWND hLBoxInstalled;

BOOL bDeleteFont;

void   NEAR PASCAL ConvertExtension(LPSTR lpszFile, LPSTR lpszExt);	// in cpfont3.c
HANDLE NEAR PASCAL InspectFontFile(LPSTR szFontFile, int FAR *pNumFonts);
HANDLE NEAR PASCAL PassedInspection(HANDLE hLogicalFont, LPSTR szFileName);

void  NEAR PASCAL FontsDropped(HWND hwnd, HANDLE hDrop);
void  NEAR PASCAL FontSelChange(HWND);
short NEAR PASCAL InitFontDlg(HWND hDlg);
void  NEAR PASCAL FixupNulls(LPSTR);
void  NEAR PASCAL DoAddFont(HWND hDlg);

BOOL  CALLBACK FontHookProc(HWND, unsigned, WORD, LONG);
BOOL  CALLBACK RemoveFontDlg(HWND hDlg, unsigned nMsg, WORD wParam, LONG lParam);
BOOL CALLBACK RestartDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam);

VOID NEAR PASCAL FilesToDescs(VOID);

#ifdef ROM
HANDLE FAR PASCAL IsROMModule(LPSTR lpName, BOOL fSelector);
#endif


/* Assumes lpDir has at least 67 characters
 */
int NEAR PASCAL GetCurrentDirectory(LPSTR lpDir)
{
/* Save DS and get the current drive in AL
 */
_asm	push	ds
_asm	mov	ah,0x19
_asm	call	DOS3Call

/* Put the current drive in DL and INC because it's 1 based;
 * Change AL into a letter and store in lpDir, then add ":\"
 */
_asm	mov	dl,al
_asm	inc	dl
_asm	add	al,'A'
_asm	lds	si,lpDir
_asm	mov	ds:[si],al
_asm	inc	si
_asm	mov	byte ptr ds:[si],':'
_asm	inc	si
_asm	mov	byte ptr ds:[si],'\\'
_asm	inc	si

/* Now make the DOS call to get the current dir
 */
_asm	mov	ah,0x47
_asm	call	DOS3Call
_asm	jc	Error1
_asm	xor	ax,ax

/* Restore DS and return with 0 in AX on success, and an error code otherwise
 */
Error1:
_asm	pop	ds

  if(0)return(0);
}


/* Assumes lpDir is a fully qualified path name with trailing backslash
 * only for the root
 */
int FAR PASCAL SetCurrentDirectory(LPSTR lpDir)
{
/* Save DS and set the current drive
 */
_asm	push	ds
_asm	lds	si,lpDir
_asm	mov	dl,byte ptr ds:[si]
_asm	sub	dl,'A'
_asm	mov	ah,0x0e
_asm	call	DOS3Call

/* Now make the DOS call to set the current dir
 */
_asm	mov	dx,si
_asm	add	dx,2
_asm	mov	ah,0x3b
_asm	call	DOS3Call
_asm	jc	Error1
_asm	xor	ax,ax

/* Restore DS and return with 0 in AX on success, and an error code otherwise
 */
Error1:
_asm	pop	ds

  if(0)return(0);
}


int FAR PASCAL MyOpenSystemFile(LPSTR lpName, LPOFSTRUCT pof, WORD wFlags)
{
  int nGetDirErr, nRet;
  char szCurDir[PATHMAX];
  char szWinDir[PATHMAX];
  LPSTR lpEnd;

  /* Set the default dir to the Windows dir if this is not a full path name
   */
  if (IsDBCSLeadByte(*lpName) || lpName[1]!=':' || lpName[2]!='\\')
    {
      nGetDirErr = GetCurrentDirectory(szCurDir);

      /* Make sure szWinDir has a backslash, and then remove it if it
       * is not the root dir; then make the windows dir the current dir
       * so that OpenFile will not look in strange dirs for the file
       */
      lstrcpy(szWinDir, pszWinDir);
      if ((lpEnd=BackslashTerm(szWinDir))-(LPSTR)szWinDir != 3)
	  *(lpEnd-1) = '\0';
      SetCurrentDirectory(szWinDir);
    }
  else
      nGetDirErr = 1;

  nRet = OpenFileWithShare(lpName, pof, wFlags);

  /* Restore the dir and return
   */
  if (!nGetDirErr)
      SetCurrentDirectory(szCurDir);
  return(nRet);
}


// Convert hashes into nulls.
// Replace hash characters in a string with NULLS.
void NEAR PASCAL FixupNulls(LPSTR lp)
{
  while (*lp)
    {
      if (*lp == '#')
	  *lp++ = NULL;
      else
	  lp = AnsiNext(lp);
    }
}


int FAR PASCAL OpenFileWithShare(LPSTR lpszFile, LPOFSTRUCT pof, WORD wFlags)
{
  int fh;
  OFSTRUCT of;

  if (!pof)
      pof = &of;

  if ((fh=OpenFile(lpszFile, pof, wFlags | OF_SHARE_DENY_NONE)) == -1)
      fh = OpenFile(lpszFile, pof, wFlags);

  return(fh);
}


WORD NEAR PASCAL FileLength(LPSTR lpszFile)
{
  LONG lFileSize;
  int fh;

  if ((fh = OpenFileWithShare(lpszFile, NULL, OF_READ)) >= 0)
    {
      lFileSize = _llseek(fh, 0L, SEEK_END);
      _lclose(fh);
    }
  else
      return 0;

  return (WORD)((lFileSize + 1023) / 1024);
}


short NEAR PASCAL InitFontDlg(HWND hDlg)
{
  char *pszItem;                       /* pointer into buffer */
  BOOL bFonts = FALSE;
  char szTemp[200], szTemp2[81];
  BOOL bErrMem = FALSE;
  HANDLE hLocalBuf;
  PSTR pLocalBuf, pEnd;
  short nCount;

  nCount = GetSection(NULL, szFonts, &hLocalBuf);
  if (!hLocalBuf)
    {
      EnableWindow(hDlg = GetParent(hDlg), TRUE);
      ErrMemDlg(hDlg);
      return(FALSE);
    }
  pLocalBuf = LocalLock(hLocalBuf);
  pEnd = pLocalBuf+nCount;

  /* fill listbox */
  for (pszItem=pLocalBuf; pszItem<pEnd; pszItem+=lstrlen(pszItem)+1)
    {
      if (!*pszItem)
	  continue;

      GetProfileString(szFonts, pszItem, szNull, szTemp2, sizeof(szTemp2));
      if (*szTemp2)     /* there's a RHS here */
        {
          bFonts = TRUE;
          SendDlgItemMessage(hDlg, LBOX_INSTALLED, LB_ADDSTRING, NULL, (LONG)(LPSTR)pszItem);
        }
    }
  LocalUnlock(hLocalBuf);
  LocalFree(hLocalBuf);

  hLBoxInstalled = GetDlgItem(hDlg, LBOX_INSTALLED);

  if (!bFonts)
    {
      bErrMem = !LoadString(hInst, MYFONT, szTemp, sizeof(szTemp));
      /* for activation after msgbox returns */
      if (bErrMem)
        {
          EnableWindow(hDlg = GetParent(hDlg), TRUE);
          ErrMemDlg(hDlg);
        }
      else
          MessageBox(hDlg, szTemp, szCtlPanel, MB_OK | MB_ICONINFORMATION);
      return(bErrMem ? FALSE : -1);     /* ERROR EXIT */
    }

  hLogFonts = 0;
  nCurSel =  -1;      /* Demands initial paint of samples */

  LoadString(hInst, MYFONT + 13, szTemp2, sizeof(szTemp2));

  wsprintf(szTemp, szTemp2, 0L);

  SetDlgItemText(hDlg, FONT_DISKSPACE, szTemp);

  SendDlgItemMessage(hDlg, LBOX_INSTALLED, LB_SETCURSEL, 0, 0L);
  ShowWindow(hDlg, SHOW_OPENWINDOW);
  PostMessage(hDlg, WM_COMMAND, LBOX_INSTALLED, MAKELONG(0, LBN_SELCHANGE));

  return TRUE;
}

BOOL CALLBACK TrueTypeDlg (HANDLE hDlg,unsigned message,WORD wParam,
                                 LONG lParam)

{
   char szLHS[120];
   BOOL bTTOnlyChange;

   switch (message) {

      case WM_INITDIALOG:

         bTrueTypeSave = GetProfileInt (szTrueType,szEnable,TRUE);
         bTrueTypeOnly = GetProfileInt (szTrueType,szOnly,FALSE);
         CheckDlgButton(hDlg, FONT_TRUETYPE, bTrueTypeSave);
         CheckDlgButton(hDlg, FONT_TRUETYPEONLY, bTrueTypeOnly);
         EnableWindow(GetDlgItem(hDlg, FONT_TRUETYPEONLY), bTrueTypeSave);
         break;

      case WM_COMMAND:

         switch (wParam) {

            case FONT_TRUETYPE:

               if (!IsDlgButtonChecked (hDlg,FONT_TRUETYPE)) {
                  bTrueTypeOnly = IsDlgButtonChecked (hDlg,FONT_TRUETYPEONLY);
                  EnableWindow (GetDlgItem (hDlg,FONT_TRUETYPEONLY),FALSE);
                  CheckDlgButton (hDlg,FONT_TRUETYPEONLY,FALSE);
               } else {
                  EnableWindow (GetDlgItem (hDlg,FONT_TRUETYPEONLY),TRUE);
                  CheckDlgButton (hDlg,FONT_TRUETYPEONLY,bTrueTypeOnly);
               }

	    /* Fall through */
	    case FONT_TRUETYPEONLY:

	       SetDlgItemText(GetParent(hDlg), IDOK, pszClose);
               break;
            
            case IDOK:

               /* Write TrueType settings to WIN.INI */

               HourGlass (TRUE);
               wsprintf (szLHS,"%d",IsDlgButtonChecked (hDlg,FONT_TRUETYPE));
               WriteProfileString (szTrueType,szEnable,szLHS);

               wsprintf (szLHS,"%d",bTrueTypeOnly=IsDlgButtonChecked (hDlg, 
                                                        FONT_TRUETYPEONLY));
	       bTTOnlyChange =
		     bTrueTypeOnly != (BOOL)GetProfileInt(szTrueType, szOnly,0);
               WriteProfileString (szTrueType,szOnly,szLHS);

	       GetSpoolJob (CP_SET_TT_ONLY,
                            (long) IsDlgButtonChecked(hDlg,
                                                      FONT_TRUETYPEONLY));
	       if (bTrueTypeSave != 
                   (BOOL) IsDlgButtonChecked (hDlg,FONT_TRUETYPE)) {
                  DialogBoxParam(hInst,MAKEINTRESOURCE (DLG_RESTART),hDlg,
			RestartDlg, MAKELONG(IDS_TRUETYPECHANGE,0));
	       }
	       if (bTTOnlyChange)
		 {
		   SendWinIniChange(WININITRUETYPE);
		   SendWinIniChange(WININIFONTS);
		 }
               HourGlass(FALSE);

               /* Fall through */

            case IDCANCEL:

               EndDialog (hDlg,NULL);
               break;

            case IDD_HELP:

               goto DoHelp;

            default:

               return (FALSE);
         }
         return (TRUE);

      default:

       	 if (message == wHelpMessage || message == wBrowseMessage) {

DoHelp:
	    CPHelp (hDlg);
	    return (TRUE);
	 } else
	    return (FALSE);
   }

   return (FALSE);
}

/*============================================================================
;
; RestartDlg
;
; The following function is the dialog procedure for bringing up a system
; restart message.  This dialog is called whenever the user is advised to
; reboot the system.  The dialog contains an IDOK and IDCANCEL button, which
; instructs the function whether to restart windows immediately.
;
; Parameters:
;
; lParam - The LOWORD portion contains an index to the resource string
;          used to compose the restart message.  This string is inserted
;          before the string IDS_RESTART.
;
; Return Value: The usual dialog return value.
;
============================================================================*/

BOOL CALLBACK RestartDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
   char szMessage[200];
   char szTemp[100];

   switch (message) {

      case WM_INITDIALOG:

         /* Set up the restart message */

         LoadString (hInst,LOWORD (lParam),szMessage,sizeof (szMessage));
         if (LoadString (hInst,IDS_RESTART,szTemp,sizeof (szTemp)))
            lstrcat (szMessage,szTemp);
         SetDlgItemText (hDlg,RESTART_TEXT,szMessage);
         break;

      case WM_COMMAND:

         switch (wParam) {

            case IDOK:

               ExitWindows (EW_RESTARTWINDOWS,0);
               break;

            case IDCANCEL:

               EndDialog (hDlg,NULL);
               break;

            default:

               return (FALSE);
         }
         return (TRUE);

      default:

         return (FALSE);
   }

   return (FALSE);
}


BOOL FAR PASCAL TTEnabled(void)
{
  RASTERIZER_STATUS info;

  GetRasterizerCaps(&info, sizeof(info));
  return(info.wFlags & TT_ENABLED);
}


void NEAR PASCAL FontSelChange(HWND hDlg)
{
  short i, nNumFonts, nFonts;
  char szLHS[PATHMAX];
  char szFile[PATHMAX];
  HWND hwndSample, hwndList;
  WORD FileSize = 0, wStat;
  OFSTRUCT of;
  BOOL bTrueType;
#ifdef ROM
  BOOL bInROM = 0;
#endif
  // ProfStart();

  hwndSample = GetDlgItem(hDlg, FONT_SAMPLE);
  hwndList = GetDlgItem(hDlg, LBOX_INSTALLED);

  SendMessage(hwndSample, WM_SETREDRAW, FALSE, 0L);
  SendMessage(hwndSample, LB_RESETCONTENT, 0, 0L);

  switch (nNumFonts=(int)SendMessage(hwndList, LB_GETSELCOUNT, 0, 0L))
    {
      case 0:
	if (GetFocus() == GetDlgItem(hDlg, DELFONT))
	    SendMessage(hDlg, WM_NEXTDLGCTL, 1, 0L);
	wStat = MYFONT+24;
	break;

      case 1:
	SendMessage(hwndList, LB_GETSELITEMS, 1, (LONG)(LPSTR)&i);
	SendMessage(hwndList, LB_GETTEXT, i, (LONG)(LPSTR)szLHS);
	GetProfileString(szFonts, szLHS, szNull, szFile, sizeof(szFile));
	StripBlanks(szFile);
#ifdef ROM
	if (!(bInROM = IsROMModule(szFile, FALSE)))
#endif
	if (MyOpenSystemFile(szFile, &of, OF_EXIST) == -1)
	  {
	    lstrcat(szFile, ".fon");
	    if (MyOpenSystemFile(szFile, &of, OF_EXIST) == -1)
	      {
		wStat = MYFONT+26;
		break;
	      }
	  }
	OemToAnsi(of.szPathName, of.szPathName);

	// get rid of the old font
	PassedInspection(hLogFonts, szOldFileName);

#ifdef ROM
	if (!bInROM)
#endif
		// Get size of selected file
		FileSize = FileLength(of.szPathName);
#ifdef ROM
	else
		lstrcpy(of.szPathName, szFile); /* MyOpenSystemFile duper */
#endif
		
	if (bTrueType=GetFileResource(of.szPathName, MAKEINTRESOURCE(204),
	      MAKEINTRESOURCE(1), NULL, sizeof(szFile), szFile))
	  {
	    FileSize += FileLength(szFile);
	    wStat = MYFONT+27;
	  }
	else
	    wStat = MYFONT+28;

	if (!(hLogFonts=InspectFontFile(of.szPathName, &nFonts)))
	  {
	    if (bTrueType && !TTEnabled())
		wStat = MYFONT+1;
	    else
		// failure
		wStat = MYFONT+26;
	  }
	lstrcpy(szOldFileName, of.szPathName);
	for (i = 0; i < nFonts; i++)
	    SendMessage(hwndSample, LB_ADDSTRING, 0, MAKELONG(i, 0));

	break;


      default:
	wStat = MYFONT+25;

#if 0
        // this is way to slow!
	if (!(pLocal=(WORD *)LocalAlloc(LMEM_FIXED, nNumFonts*sizeof(WORD))))
	    break;
	SendMessage(hwndList, LB_GETSELITEMS, nNumFonts, (LONG)(LPSTR)pLocal);

	for (i=0; i<nNumFonts; ++i)
	  {
	    SendMessage(hwndList, LB_GETTEXT, pLocal[i], (LONG)(LPSTR)szLHS);
	    GetProfileString(szFonts, szLHS, szNull, szFile, sizeof(szFile));
	    StripBlanks(szFile);
	    if (MyOpenSystemFile(szFile, &of, OF_EXIST) == -1)
		continue;

	    // Get size of selected file
	    FileSize += FileLength(of.szPathName);

	    if (GetFileResource(of.szPathName, MAKEINTRESOURCE(204),
		  MAKEINTRESOURCE(1), NULL, sizeof(szFile), szFile))
		FileSize += FileLength(szFile);
	  }

	LocalFree((HANDLE)pLocal);
	break;
#endif
    }

  if (nNumFonts > 1) {
      szLHS[0] = 0;
  } else {
#ifdef ROM
      if (bInROM)
	      LoadString(hInst, MYFONT + 14, szLHS, sizeof(szLHS));
      else {
#endif
	      LoadString(hInst, MYFONT + 13, szFile, sizeof(szFile));
	      wsprintf(szLHS, szFile, FileSize);
#ifdef ROM
      }
#endif
  }
  SetDlgItemText(hDlg, FONT_DISKSPACE, szLHS);

  LoadString(hInst, wStat, szFile, sizeof(szFile));
  SetDlgItemText(hDlg, FONT_STATUS, szFile);

  EnableWindow(GetDlgItem(hDlg, DELFONT), nNumFonts>0);

  SendMessage(hwndSample, LB_SETCURSEL, 0, 0L);
  SendMessage(hwndSample, WM_SETREDRAW, TRUE, 0L);
  InvalidateRect(hwndSample, NULL, TRUE);

  // ProfStop();
}


/* Return FALSE iff the user canceled the operation
 */
BOOL NEAR PASCAL DelSharedFile(HWND hDlg, LPSTR pszFontName, LPSTR pszFile,
      LPOFSTRUCT pof, BOOL bCheckShared)
{
  LPSTR lpLastBS;
  char szLocalSharedDir[PATHMAX];
  int fh;

  /* Find the system file and make sure we can delete it; if not in the
   * system dir (and we care), then warn the user (with No as default)
   * before deleting
   */
  if ((fh=MyOpenSystemFile(pszFile, pof, OF_WRITE)) == -1)
      return(TRUE);
  _lclose(fh);

  if (bCheckShared)
    {
      AnsiToOem(szSharedDir, szLocalSharedDir);
      *(BackslashTerm(szLocalSharedDir) - 1) = '\0';
      *(lpLastBS = StrRChr(pof->szPathName, NULL, '\\')) = '\0';
      if (lstrcmpi(szLocalSharedDir, pof->szPathName))
	{
	  switch (MyMessageBox(hDlg, ERRORS+7, INITS+1,
		MB_ICONEXCLAMATION|MB_YESNOCANCEL|MB_DEFBUTTON2, pszFontName))
	    {
	      case IDCANCEL:
		  return(FALSE);

	      case IDYES:
		  break;

	      default:
		  return(TRUE);
	    }
	}
      *lpLastBS = '\\';
    }
  OpenFile(pszFile, pof, OF_REOPEN|OF_DELETE);

  return(TRUE);
}


VOID NEAR PASCAL CtrlDeleteFont(HWND hDlg)
{
  HWND hListFonts;
  char szLHS[81];
  char szFile[PATHMAX];
  char szTTFile[PATHMAX];
  OFSTRUCT of;
  LPSTR pszFileName;
  WORD *pLocal;
  int nNumFonts, i, j;
  BOOL bYesAll;

  SetDlgItemText(hDlg, IDOK, pszClose);

  hListFonts = GetDlgItem(hDlg, LBOX_INSTALLED);

  nNumFonts = (int)SendMessage(hListFonts, LB_GETSELCOUNT, 0, 0L);
  if (!(pLocal=(WORD *)LocalAlloc(LMEM_FIXED, nNumFonts*sizeof(WORD))))
      return;
  SendMessage(hListFonts, LB_GETSELITEMS, nNumFonts, (LONG)(LPSTR)pLocal);

  SendDlgItemMessage(hDlg, FONT_SAMPLE, LB_RESETCONTENT, 0, 0L);
  PassedInspection(hLogFonts, szOldFileName);
  hLogFonts = 0;

  HourGlass(TRUE);

  for (i=0, bYesAll=bDeleteFont=FALSE; i<nNumFonts; ++i)
    {
      SendMessage(hListFonts, LB_GETTEXT, pLocal[i], (LONG)(LPSTR)szLHS);

      /* ask if we should remove this font (and delete it) unless the user
       * has said yes to all
       */
      if (!bYesAll)
	{
	  HourGlass(FALSE);

	  switch (DoDialogBoxParam(DLG_REMOVEFONT, hDlg, RemoveFontDlg,
		IDH_DLG_REMOVEFONT, (DWORD)(LPSTR)szLHS))
	    {
	      case IDNO:
		/* Note that we do not do HourGlass (TRUE), but that
		 * should be harmless, since we are either going to come
		 * right back here, or we are going to exit
		 */
		continue;

	      case IDD_YESALL:
		bYesAll = TRUE;
	      case IDYES:
		break;

	      default:
		/* CANCEL and NOMEM (user already warned) */
		goto NoMoreFonts;
	    }

	  HourGlass(TRUE);
	}

      // yes, delete it

      GetProfileString(szFonts, szLHS, szNull, szFile, sizeof(szFile));
      StripBlanks(szFile);

      // remove from win.ini
      
      WriteProfileString(szFonts, szLHS, 0L);

      // and the listbox

      /* We just want to make sure the listbox doesn't update until a
       * WM_PAINT message, so we don't get lots of flashes on a Yes to All
       */
      SendMessage(hListFonts, WM_SETREDRAW, FALSE, 0L);
      SendMessage(hListFonts, LB_DELETESTRING, pLocal[i], 0L);
      SendMessage(hListFonts, WM_SETREDRAW, TRUE, 0L);
      InvalidateRect(hListFonts, NULL, TRUE);

      for (j=i+1; j<nNumFonts; ++j)
	  if (pLocal[j] > pLocal[i])
	      --pLocal[j];

      // remove the font as listed

      RemoveFontResource(szFile);

      // check to see if the font was not really removed
      // from the system

      if (pszFileName=StrRChr(szFile, NULL, '\\'))
	  ++pszFileName;
      else
	  pszFileName = szFile;

      if (GetModuleHandle(pszFileName) <= 1)
	{
	  if (GetFileResource(szFile, MAKEINTRESOURCE(204), MAKEINTRESOURCE(1),
		NULL, sizeof(szTTFile), szTTFile))
	    {
	      DelSharedFile(hDlg, szLHS, szFile, &of, FALSE);
	      lstrcpy(szFile, szTTFile);
	    }

	  // now delete the font file(s) from disk if necessary
	  if (bDeleteFont)
	      if (!DelSharedFile(hDlg, szLHS, szFile, &of, TRUE))
		  goto NoMoreFonts;
	}
    }
NoMoreFonts:

  HourGlass(FALSE);

  LocalFree((HANDLE)pLocal);

  FontSelChange(hDlg);
  InvalidateRect(GetDlgItem(hDlg, LBOX_INSTALLED), NULL, TRUE);
  SendWinIniChange(WININIFONTS);
}


BOOL CALLBACK FontDlg(HWND hDlg, unsigned message, WORD wParam, LONG lParam)
{
  int temp;
  LPLOGFONT lpLogFont;
  HFONT hFont, hFontTemp;
  HDC hDC;
  TEXTMETRIC TM;
  HWND hWndTmp;

  switch (message)
    {
      case WM_DROPFILES:
      	FontsDropped(hDlg, wParam);
	break;

      case WM_INITDIALOG:
        HourGlass(TRUE);

	DragAcceptFiles(hDlg, TRUE);

        temp = InitFontDlg(hDlg);

        HourGlass(FALSE);

        if ((temp == -1) || hSetup)
          {
            PostMessage(hDlg, WM_COMMAND, ADDFONT, -1L);
          }

/* This is to draw all controls before the sample control */
        for (hWndTmp=GetWindow(hDlg, GW_CHILD); hWndTmp;
              hWndTmp=GetWindow(hWndTmp, GW_HWNDNEXT))
            if (GetWindowWord(hWndTmp, GWW_ID) != FONT_SAMPLE)
                UpdateWindow(hWndTmp);
        break;

      case WM_ENTERIDLE:
	FilesToDescs();
	break;

      case WM_DRAWITEM:
        #define lpdis ((LPDIS)lParam)
        if (lpdis->itemAction == ODA_DRAWENTIRE)
          {
	    HDC hdc = lpdis->hDC;

	    HourGlass(TRUE);

            lpLogFont = (LPLOGFONT) GlobalLock(hLogFonts);
            lpLogFont += lpdis->itemID;
            hFont = CreateFontIndirect(lpLogFont);

	    if (hFont)
	            hFontTemp = SelectObject(hdc, hFont);

            GetTextMetrics(hdc, &TM);

	    // create sample string

	    // pt size = (height) * 72 / pix_per_inch

#if 0
            wsprintf(szTest, "%s %d AaBbCcXxYyZz 123",
	    	(LPSTR)lpLogFont->lfFaceName,
	    	MulDiv(TM.tmHeight - TM.tmInternalLeading, 72, GetDeviceCaps(hdc, LOGPIXELSY)));
#else
            lstrcpy(szTest, "AaBbCcXxYyZz 123");
#endif

            ExtTextOut(hdc, lpdis->rcItem.left, 
                   lpdis->rcItem.top, ETO_OPAQUE,
                   &(lpdis->rcItem), szTest, lstrlen(szTest), NULL);

	    if (hFont) {
	        SelectObject(hdc, hFontTemp);
            	DeleteObject(hFont);
	    }
            GlobalUnlock(hLogFonts);

	    HourGlass(FALSE);
          }
        break;

      case WM_MEASUREITEM:
        lpLogFont = (LPLOGFONT)GlobalLock(hLogFonts);
        lpLogFont += ((LPMIS)lParam)->itemID;

        hDC = GetDC(NULL);
        hFont = CreateFontIndirect(lpLogFont);
	if (hFont) {
	        hFontTemp = SelectObject(hDC, hFont);
	        GetTextMetrics(hDC, &TM);
        	((LPMIS)lParam)->itemHeight = TM.tmHeight;
	} else
        	((LPMIS)lParam)->itemHeight = 1;

	if (hFont) {
	        SelectObject(hDC, hFontTemp);
	        DeleteObject(hFont);
	}
        ReleaseDC(NULL, hDC);
        GlobalUnlock(hLogFonts);
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
	    	goto DoHelp;

            case LBOX_INSTALLED:
              if (HIWORD(lParam) == LBN_SELCHANGE)
                  FontSelChange(hDlg);
              return(FALSE);
              break;

            case DELFONT:
	      CtrlDeleteFont(hDlg);
	      break;

            case ADDFONT:
	       DoAddFont(hDlg);
	       break;

            case FONT_TRUETYPE:
	      DoDialogBoxParam(DLG_TRUETYPE, hDlg, TrueTypeDlg,
		    IDH_DLG_TRUETYPE, 0L);
              break;
               
            case PUSH_OK:
            case PUSH_CANCEL:
               PassedInspection(hLogFonts, szOldFileName);
               EndDialog(hDlg, NULL);
               break;
          }
        break;       

      default:
       	  if (message == wHelpMessage || message == wBrowseMessage) {
DoHelp:
	     CPHelp(hDlg);

	     return TRUE;
	  } else
	     return(FALSE);
        break;
    }
  return TRUE;
}

/* The following function verifies that the user wishes to delete a font
   resource.  It also allows the user to have the font file deleted from
   the disk.

   PARAMETERS:  The usual Dialog box parameters */

BOOL CALLBACK RemoveFontDlg (HWND hDlg, unsigned nMsg, WORD wParam, LONG lParam)
{
   char szFormat[120];
   char szTemp[120];

   switch (nMsg) {

      case WM_INITDIALOG:
         /* Set Dialog message text */
         LoadString(hInst, MYFONT + 18, szFormat, 120);
         wsprintf(szTemp, szFormat, (LPSTR)lParam);
         SetDlgItemText(hDlg, FONT_REMOVEMSG, szTemp);

	 CheckDlgButton(hDlg, FONT_REMOVECHECK, bDeleteFont);
	 break;

      case WM_COMMAND:
         switch (wParam) {
	    case IDD_HELP:
	       goto DoHelp;
 
            case IDYES:
            case IDD_YESALL:
               bDeleteFont = IsDlgButtonChecked(hDlg, FONT_REMOVECHECK);
            case IDNO:
            case IDCANCEL:
               EndDialog (hDlg, wParam);
	       break;

            default:
               return FALSE;
         }
         break;

      default:
       	  if (nMsg == wHelpMessage) {
DoHelp:
	     CPHelp(hDlg);
	     return TRUE;
	  } else
	     return FALSE;
   }

   return TRUE;
}



void NEAR PASCAL DoAddFont(HWND hDlg)             
{
  char szFilter[80];
  char szFileTemp[PATHMAX];
  OPENFILENAME OpenFileName;
  DWORD dwSave;
  static PSTR pFontDir = NULL;

  if (!pFontDir) {
      pFontDir = (PSTR)LocalAlloc(LPTR, PATHMAX+1);
      GetWindowsDirectory(pFontDir, PATHMAX);
  }

  // If TT enabled load one filter, else load the other.  The default
  // is for TT to be ON in WIN3.1.
  if (GetProfileInt (szTrueType,szEnable,1))
      LoadString(hInst, IDS_ALLFONTSFILTER, szFilter, sizeof(szFilter));
  else 
      LoadString(hInst, IDS_NORMALFONTSFILTER, szFilter, sizeof(szFilter));
  FixupNulls(szFilter);

  *szFileTemp = '\0';

  // Save context.
  dwSave = dwContext;
  dwContext = IDH_DLG_FONT2;

  OpenFileName.lStructSize = sizeof(OPENFILENAME);
  OpenFileName.hwndOwner = hDlg;
  OpenFileName.hInstance = hInst;
  OpenFileName.lpstrFilter = szFilter;
  OpenFileName.lpstrCustomFilter = NULL;
  OpenFileName.nMaxCustFilter = 0;
  OpenFileName.nFilterIndex = 1;
  OpenFileName.lpstrFile = szFileTemp;
  OpenFileName.nMaxFile = sizeof(szFileTemp);
  OpenFileName.lpstrInitialDir = pFontDir ? (LPSTR)pFontDir : NULL;
  OpenFileName.lpstrTitle = NULL;	// szCaption;
  OpenFileName.Flags = OFN_HIDEREADONLY | OFN_ENABLEHOOK | 
		  OFN_ENABLETEMPLATE | OFN_SHOWHELP;
  OpenFileName.lCustData = MAKELONG(hDlg, 0);
  OpenFileName.lpfnHook = FontHookProc;
  OpenFileName.lpTemplateName = MAKEINTRESOURCE(DLG_FONT2);
  OpenFileName.nFileOffset = 0;
  OpenFileName.nFileExtension = 0;
  OpenFileName.lpstrDefExt = NULL;
  OpenFileName.lpstrFileTitle = NULL;

  GetOpenFileName(&OpenFileName);
  dwContext = dwSave;

  // save the current dir so we can restore this
  if (pFontDir)
      GetCurrentDirectory(pFontDir);

  // set the current dir back to windows so we don't hit the floppy
  GetWindowsDirectory(szFileTemp, sizeof(szFileTemp));
  SetCurrentDirectory(szFileTemp);
}

