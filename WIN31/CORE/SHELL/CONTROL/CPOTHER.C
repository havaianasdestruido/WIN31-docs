#define WIN31

#include "control.h"
#include "newexe.h"
#include "shellapi.h"

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif

/* Function protoypes */

BOOL FAR PASCAL OldSetDeskPattern(void);	// USER functions

void NEAR PASCAL FindSavers (HANDLE);
void NEAR PASCAL FreeSavers (HANDLE);
BOOL NEAR PASCAL GetSaverName(LPSTR pSaverName, LPSTR pSaverPath, BOOL bAcceptAny);
WORD NEAR PASCAL AddSaverName(HANDLE hCombo, LPSTR pSaverName, LPSTR pSaverPath);
void NEAR PASCAL SaverDirSearch (HANDLE, LPDOSDTA, LPSTR, LPSTR, BOOL);
LPDOSDTA FAR PASCAL DosGetDTAAddress (void);
void FAR PASCAL DosSetDTAAddress (LPDOSDTA);
BOOL FAR PASCAL DosFindFirst (LPSTR,WORD);
BOOL FAR PASCAL DosFindNext (void);
void PatternPaint (HWND,HDC,LPRECT);
void ReadPattern (LPSTR);
void PatternUpdate (HWND);
void GridInit (HWND);
void NEAR PASCAL CursorSpeedInit(HWND);
BOOL NEAR PASCAL GridOK(HWND);

#define CXYDESKPATTERN 8

#define SSDLYMIN  1	// minuetes now
#define SSDLYMAX  99
#define SSDLYDEF  5

#define WIDTHMIN   1
#define WIDTHMAX  50
#define WIDTHDEF   1

#define GRIDMIN   0
#define GRIDMAX  49
#define GRIDDEF   0

#define ICONMIN   1
#define ICONMAX 512
#define ICONDEF 100

#define NONE_LENGTH 16

short CursorRate;
RECT rCursor;
HBRUSH  hbrBkgd;                   /* window background color */
BOOL bCursorOn;
BOOL bBkgdOrText;
BOOL bCaptured;
BOOL bChanged;
short nChanged;

WORD patbits[CXYDESKPATTERN];                  /* bits for Background pattern */

ARROWVSCROLL avsSSMinutes = {1, -1, 5, -5,
                                       SSDLYMAX, SSDLYMIN, SSDLYDEF, SSDLYDEF};
ARROWVSCROLL avsIconGrid = {1, -1, 5, -5, ICONMAX, ICONMIN, ICONDEF, ICONDEF};
ARROWVSCROLL avsGridGran = {1, -1, 5, -5, GRIDMAX, GRIDMIN, GRIDDEF, GRIDDEF};
ARROWVSCROLL avsWidthGrid = {1, -1, 5, -5,
                                      WIDTHMAX, WIDTHMIN, WIDTHDEF, WIDTHDEF};
ARROWVSCROLL avsCursor    = {-CURSORRANGE/50, CURSORRANGE/50, -CURSORRANGE/4,
                             CURSORRANGE/4, CURSORMAX, CURSORMIN, 0, 0};
extern PSTR pszClose;

#ifdef SOUNDAPP
/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  SoundDlg() -                                                            */
/*                                                                          */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL SoundDlg(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  int bBeep;

  switch (wMsg)
    {
      case WM_INITDIALOG:
        SystemParametersInfo(SPI_GETBEEP, 0, (LPINT)&bBeep, FALSE);
        CheckDlgButton(hDlg, OTHER_BEEP, bBeep);
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
	      goto DoHelp;

            case IDOK:
              SystemParametersInfo(SPI_SETBEEP, IsDlgButtonChecked(hDlg, OTHER_BEEP), 0L, TRUE);

	      // fall through...

            case IDCANCEL:
              EndDialog(hDlg, wMsg == IDOK);
              break;

            default:
              return(FALSE);
          }
        break;

      default:
       	  if (wMsg == wHelpMessage) {
DoHelp:
	     CPHelp(hDlg);

	     return TRUE;
	  } else

        return(FALSE);
    }
  return(TRUE);
}

#endif
void ReadPattern(LPSTR lpStr)
{
  short i, val;

  /* Get eight groups of numbers seprated by non-numeric characters. */
  for (i = 0; i < CXYDESKPATTERN; i++)
    {
      val = 0;
      if (*lpStr != NULL)
	{
	  /* Skip over any non-numeric characters. */
	  while (!(*lpStr >= '0' && *lpStr <= '9'))
	      lpStr++;

	  /* Get the next series of digits. */
	  while (*lpStr >= '0' && *lpStr <= '9')
	      val = val*10 + *lpStr++ - '0';
	 }

      patbits[i] = val;
    }
  return;
}

HBRUSH NEAR PASCAL CreateBkPatBrush(HWND hDlg)
{
  HBITMAP hbmDesktop, hbmMem;
  HDC hdcScreen, hdcMemSrc, hdcMemDest;
  HBRUSH hbrPat = NULL;

  if (hbmDesktop=CreateBitmap(CXYDESKPATTERN, CXYDESKPATTERN, 1, 1,
	(LPSTR)patbits))
    {
      hdcScreen = GetDC(hDlg);

      if (hdcMemSrc=CreateCompatibleDC(hdcScreen))
	{
	  SelectObject(hdcMemSrc, hbmDesktop);

	  if (hbmMem=CreateCompatibleBitmap(hdcScreen,
		CXYDESKPATTERN, CXYDESKPATTERN))
	    {
	      if (hdcMemDest=CreateCompatibleDC(hdcScreen))
		{
		  SelectObject(hdcMemDest, hbmMem);
		  SetTextColor(hdcMemDest, GetSysColor(COLOR_BACKGROUND));
		  SetBkColor(hdcMemDest, GetSysColor(COLOR_WINDOWTEXT));
		  BitBlt(hdcMemDest, 0, 0, CXYDESKPATTERN, CXYDESKPATTERN,
			hdcMemSrc, 0, 0, SRCCOPY);

		  hbrPat = CreatePatternBrush(hbmMem);

		  /* Clean up */
		  DeleteDC(hdcMemDest);
		}
	      DeleteObject(hbmMem);
	    }
	  DeleteDC(hdcMemSrc);
	}

      ReleaseDC(hDlg, hdcScreen);

      DeleteObject(hbmDesktop);
    }

  return(hbrPat);
}

void PatternPaint(HWND hDlg, HDC hDC, LPRECT lprUpdate)
{
  short x, y;
  RECT rBox, PatRect;
  HBRUSH hbrBkgd, hbrText;

  GetWindowRect(GetDlgItem(hDlg, IDD_PATTERN), (LPRECT)&PatRect);
  PatRect.top++, PatRect.left++, PatRect.bottom--, PatRect.right--;
  ScreenToClient(hDlg, (LPPOINT) &PatRect.left);
  ScreenToClient(hDlg, (LPPOINT) &PatRect.right);
  if (IntersectRect((LPRECT)&rBox, (LPRECT)lprUpdate, (LPRECT)&PatRect))
    {
      if (hbrBkgd=CreateSolidBrush(GetNearestColor(hDC,
	    GetSysColor(COLOR_BACKGROUND))))
	{
	  if (hbrText=CreateSolidBrush(GetSysColor(COLOR_WINDOWTEXT)))
	    {
	      rBox.right = PatRect.left;
	      for (x = 0; x < CXYDESKPATTERN; x++)
		{
		  rBox.left = rBox.right;
		  rBox.right = PatRect.left+((PatRect.right-PatRect.left)*(x+1))/CXYDESKPATTERN;
		  rBox.bottom = PatRect.top;
		  for (y = 0; y < CXYDESKPATTERN; y++)
		    {
		      rBox.top = rBox.bottom;
		      rBox.bottom = PatRect.top+((PatRect.bottom-PatRect.top)*(y+1))/CXYDESKPATTERN;
		      FillRect(hDC, (LPRECT) &rBox,
			    (patbits[y] & (0x01 << 7-x)) ? hbrText : hbrBkgd);
		    }
		}
	      DeleteObject(hbrText);
	    }
	  DeleteObject(hbrBkgd);
	}
    }
  GetWindowRect(GetDlgItem(hDlg, IDD_PATSAMPLE), (LPRECT)&PatRect);
  PatRect.top++, PatRect.left++, PatRect.bottom--, PatRect.right--;
  ScreenToClient(hDlg, (LPPOINT) &PatRect.left);
  ScreenToClient(hDlg, (LPPOINT) &PatRect.right);
  if (IntersectRect((LPRECT)&rBox, (LPRECT)lprUpdate, (LPRECT)&PatRect))
    {
      if (hbrBkgd=CreateBkPatBrush(hDlg))
	{
	  FillRect(hDC, (LPRECT) &rBox, hbrBkgd);
	  DeleteObject(hbrBkgd);
	}
    }
}

void PatternUpdate(HWND hDlg)
{
  RECT rBox;
  HDC hDC = GetDC(hDlg);

  GetWindowRect(GetDlgItem(hDlg, IDD_PATTERN), (LPRECT)&rBox);
  ScreenToClient(hDlg, (LPPOINT) &rBox.left);
  ScreenToClient(hDlg, (LPPOINT) &rBox.right);
  PatternPaint(hDlg, hDC, (LPRECT)&rBox);
  GetWindowRect(GetDlgItem(hDlg, IDD_PATSAMPLE), (LPRECT)&rBox);
  ScreenToClient(hDlg, (LPPOINT) &rBox.left);
  ScreenToClient(hDlg, (LPPOINT) &rBox.right);
  PatternPaint(hDlg, hDC, (LPRECT)&rBox);
  ReleaseDC(hDlg, hDC);
  return;
}

/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  PatternDlgProc() -                                                      */
/*                                                                          */
/*--------------------------------------------------------------------------*/

BOOL CALLBACK PatternDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  HWND hWndCombo, hWndComboSrc;
  HWND hDlgParent;
  short nPats;
  short x, y;
  char szPattern[10];
  char szPats[81];
  char szNone[NONE_LENGTH];
  char szLHS[81], szRHS[81];
  short nOldBkMode;
  RECT rBox;
  PAINTSTRUCT ps;

  switch (wMsg)
    {
      case WM_INITDIALOG:
        bChanged = bCaptured = FALSE;

	GetWindowText(hDlg, szPats, sizeof(szPats));

        hWndCombo = GetDlgItem(hDlg, IDD_PATTERNCOMBO);

        hDlgParent = GetWindowWord(hDlg, GWW_HWNDPARENT);
        hWndComboSrc = GetDlgItem(hDlgParent, IDD_PATTERNCOMBO);
        for (nPats = (WORD)SendMessage(hWndComboSrc, CB_GETCOUNT, 0, 0L) - 1;
                                                          nPats > 0; nPats--)
          {
            SendMessage(hWndComboSrc, CB_GETLBTEXT,nPats,(LONG)(LPSTR)szPats);
            SendMessage(hWndCombo, CB_ADDSTRING, 0, (LONG)(LPSTR)szPats);
          }

/* This is kind of cute.  Since the NULL selection is index 0 in the parent,
   the indexes are 1 less than in the parent, and the user won't be editing
   a NULL bitmap, selecting (nPats - 1) highlights the appropriate item, or
   no item at all if the index was 0.  */

        nChanged = (WORD)SendMessage(hWndComboSrc, CB_GETCURSEL, NULL, 0L),
        SendMessage(hWndCombo, CB_SETCURSEL, --nChanged, 0L);
        if (nChanged >= 0)
          {
            SendMessage(hWndCombo, CB_GETLBTEXT, nChanged, (LONG)(LPSTR)szPats);
            LoadString(hInst, DESKTOP+1, szPattern, 10);
            GetPrivateProfileString(szPattern, szPats, szNull, szPats, 81, pszCtlIni);
            ReadPattern(szPats);
          }
        else
          {
            patbits[0] = patbits[1] = patbits[2] = patbits[3] =
            patbits[4] = patbits[5] = patbits[6] = patbits[7] = 0;
          }
/* Both ADD and CHANGE are always disabled, since no new scheme has been
   entered and no change to an old scheme has been made.  DELETE is
   enabled only if an old scheme is selected. */
        EnableWindow(GetDlgItem(hDlg, IDD_DELPATTERN), nChanged >= 0);
        EnableWindow(GetDlgItem(hDlg, IDD_ADDPATTERN), FALSE);
        EnableWindow(GetDlgItem(hDlg, IDD_CHANGEPATTERN), FALSE);
        break;

      case WM_PAINT:
        BeginPaint(hDlg, &ps);
        nOldBkMode = SetBkMode(ps.hdc, TRANSPARENT);
        PatternPaint(hDlg,  ps.hdc, &ps.rcPaint);
        SetBkMode(ps.hdc, nOldBkMode);
        EndPaint(hDlg, &ps);
        return FALSE;		// let defdlg proc see this
        break;

      case WM_MOUSEMOVE:
        if (!bCaptured)
            return(FALSE);     /* Let it fall through to the DefDlgProc */

      case WM_LBUTTONDOWN:
        GetWindowRect(GetDlgItem(hDlg, IDD_PATTERN), (LPRECT)&rBox);
        ScreenToClient(hDlg, (LPPOINT) &rBox.left);
        ScreenToClient(hDlg, (LPPOINT) &rBox.right);
        if (PtInRect((LPRECT) &rBox, MAKEPOINT(lParam)))
          {
            x = ((MAKEPOINT(lParam).x - rBox.left) * CXYDESKPATTERN)
                                                   / (rBox.right - rBox.left);
            y = ((MAKEPOINT(lParam).y - rBox.top) * CXYDESKPATTERN)
                                                   / (rBox.bottom - rBox.top);

            nPats = patbits[y];     /* Save old value */
            if (wMsg == WM_LBUTTONDOWN)
              {
                SetCapture(hDlg);
                EnableWindow(GetDlgItem(hDlg, IDD_DELPATTERN), FALSE);
                bChanged = bCaptured = TRUE;
                bBkgdOrText = patbits[y] & (0x01 << (7-x));
                if (nChanged >= 0 && nChanged == 
                    (short) SendDlgItemMessage (hDlg,IDD_PATTERNCOMBO,
                                                CB_GETCURSEL,0,0L))
                    EnableWindow(GetDlgItem(hDlg,IDD_CHANGEPATTERN),TRUE); 
              }
            if (bBkgdOrText)
                patbits[y] &= (~(0x01 << (7-x)));
            else
                patbits[y] |= (0x01 << (7-x));
            if (nPats != (short) patbits[y])
                PatternUpdate(hDlg);
          }
        return(FALSE);     /* Let it fall through to the DefDlgProc */
        break;

      case WM_LBUTTONUP:
        if (bCaptured)
          {
            ReleaseCapture();
            bCaptured = FALSE;
          }
        return(FALSE);     /* Let it fall through to the DefDlgProc */
        break;

      case WM_COMMAND:
        switch (wParam)
          {
            case IDD_PATTERNCOMBO:
              hWndCombo = GetDlgItem(hDlg, IDD_PATTERNCOMBO);
              if (HIWORD(lParam) == CBN_SELCHANGE)
                {
                  nChanged=x=(short)SendMessage(hWndCombo, CB_GETCURSEL, 0, 0L);
                  SendMessage(hWndCombo, CB_GETLBTEXT, x, (LONG)(LPSTR)szLHS);
                  LoadString(hInst, DESKTOP+1, szPattern, 10);
                  GetPrivateProfileString(szPattern, szLHS, szNull, szPats, 80, pszCtlIni);
                  ReadPattern(szPats);
                  PatternUpdate(hDlg);
                  EnableWindow(GetDlgItem(hDlg, IDD_ADDPATTERN),bChanged=FALSE);
                  EnableWindow(GetDlgItem(hDlg, IDD_CHANGEPATTERN), FALSE);
                  EnableWindow(GetDlgItem(hDlg, IDD_DELPATTERN), TRUE);
                }
              else if (HIWORD(lParam) == CBN_EDITCHANGE)
                {
                  if (!(x = (short) SendMessage(hWndCombo, WM_GETTEXTLENGTH, 0, 0L)))
                    {
                      EnableWindow(GetDlgItem(hDlg, IDD_DELPATTERN), FALSE);
                      EnableWindow(GetDlgItem(hDlg, IDD_CHANGEPATTERN), FALSE);
                      EnableWindow(GetDlgItem(hDlg, IDD_ADDPATTERN), FALSE);
                    }
                  else
                    {
                      SendMessage(hWndCombo, WM_GETTEXT,80,(LONG)(LPSTR)szLHS);
                      y = (short) SendMessage(hWndCombo, CB_FINDSTRING, -1,
                                                          (DWORD)(LPSTR)szLHS);
                      if (y >= 0)
                        {
                          nPats = (short)SendMessage(hWndCombo, CB_GETLBTEXTLEN,
                                                                         y, 0L);
                        }
                      else
                          nPats = --y;
                      EnableWindow(GetDlgItem(hDlg,IDD_DELPATTERN),
                                                  !bChanged && (nChanged == y));
                      EnableWindow(GetDlgItem(hDlg,IDD_CHANGEPATTERN),
                                 ((nChanged != y) || bChanged) && (x == nPats));
                      EnableWindow(GetDlgItem(hDlg, IDD_ADDPATTERN), x !=nPats);
                    }
                }
              break;

            case IDD_ADDPATTERN:
            case IDD_CHANGEPATTERN:
              SetDlgItemText (hDlg,IDCANCEL,pszClose);
              hWndCombo = GetDlgItem(hDlg, IDD_PATTERNCOMBO);
              SendMessage(hWndCombo, WM_GETTEXT, 80, (LONG)(LPSTR)szLHS);
              if (wParam == IDD_ADDPATTERN) {
                  nChanged = (short) SendMessage(hWndCombo, CB_ADDSTRING, 0, 
                                                 (LONG)(LPSTR)szLHS);
                  SendMessage (hWndCombo,CB_SETCURSEL,nChanged,0L);
              }
              wvsprintf((LPSTR)szRHS, (LPSTR)"%d %d %d %d %d %d %d %d", 
                        (LPSTR)patbits);
 
              LoadString(hInst, DESKTOP+1, (LPSTR) szPattern, 10);
              WritePrivateProfileString((LPSTR)szPattern, (LPSTR) szLHS,
                                              (LPSTR) szRHS, (LPSTR) pszCtlIni);
              bChanged = FALSE;
                                   
              /* Disable the add button so we don't add duplicates */

              EnableWindow (GetDlgItem (hDlg, IDD_ADDPATTERN), FALSE);

              /* Disable the change button since we just saved */

              EnableWindow (GetDlgItem (hDlg, IDD_CHANGEPATTERN), FALSE);

              /* Enable the delete button since we have a current selection */

              EnableWindow(GetDlgItem(hDlg, IDD_DELPATTERN),TRUE);
              break;

            case IDD_DELPATTERN:
              hWndCombo = GetDlgItem(hDlg, IDD_PATTERNCOMBO);
              if ((x = (short)SendMessage(hWndCombo, CB_GETCURSEL, 0, 0L)) >= 0)
                {
                  SendMessage(hWndCombo, WM_GETTEXT, 80, (LONG)(LPSTR)szLHS);
                  LoadString(hInst, DESKTOP+1, (LPSTR) szPattern, 10);
                  if (RemoveMsgBox(hDlg, (LPSTR)szLHS, REMOVEMSG_PATTERN)) {
                      SetDlgItemText (hDlg,IDCANCEL,pszClose);
                      SendMessage(hWndCombo, CB_DELETESTRING, x, 0L);
                      WritePrivateProfileString (szPattern,szLHS,NULL,
                                                 pszCtlIni);

                      /* Since this will cause the current combobox ]
                         selection to be cancelled, we'd better disable the
                         remove button */

                      EnableWindow (GetDlgItem (hDlg,IDD_DELPATTERN),FALSE);
                   }
                }
              break;

            case IDCANCEL:
            case IDOK:

              hWndCombo = GetDlgItem(hDlg, IDD_PATTERNCOMBO);
              hDlgParent = GetWindowWord(hDlg, GWW_HWNDPARENT);
              hWndComboSrc = GetDlgItem(hDlgParent, IDD_PATTERNCOMBO);

              /* Save current selection in parent combobox */

              nChanged = (int)SendMessage (hWndComboSrc,CB_GETCURSEL,0,0L);
              SendMessage (hWndComboSrc,CB_GETLBTEXT,nChanged,
                           (LONG)(LPSTR) szLHS);

              /* Now rebuild parent combobox */

              SendMessage(hWndComboSrc, CB_RESETCONTENT, 0, 0L);
              for (nPats = (WORD) SendMessage (hWndCombo,CB_GETCOUNT,
                                               0,0L) - 1;nPats >= 0; 
                   nPats--) {
                 SendMessage(hWndCombo,CB_GETLBTEXT,nPats,
                             (LONG)(LPSTR)szPats);
                 SendMessage(hWndComboSrc, CB_ADDSTRING,0,
                             (LONG)(LPSTR)szPats);
              }
              LoadString(hInst, DESKTOP, szNone, sizeof(szNone));
              SendMessage(hWndComboSrc, CB_INSERTSTRING,0,
                          (DWORD)(LPSTR)szNone);

              if (wParam == IDOK) {

                 /* Select new pattern into parent combobox */

                 nPats = (WORD)SendMessage(hWndCombo, CB_GETCURSEL, NULL, 0L);
                 SendMessage(hWndComboSrc, CB_SETCURSEL, ++nPats, 0L);
              } else {

                 /* Attempt to find old selection in parent combobox */

                 nChanged = (int)SendMessage (hWndComboSrc,CB_FINDSTRING,-1,
                                         (LONG)(LPSTR) szLHS);
                 if (nChanged > 0)
                    SendMessage(hWndComboSrc, CB_SETCURSEL,nChanged, 0L);
                 else
                    SendMessage(hWndComboSrc, CB_SETCURSEL,0, 0L);
              }
              EndDialog(hDlg, wParam == IDOK);
              break;

            case IDD_HELP:
               goto DoHelp;

            default:
              return(FALSE);
          }
        break;

      default:
        if (wMsg == wHelpMessage) {
DoHelp:

           /* Note: The help context has already been set in the parent
              window. */

	        CPHelp(hDlg);
	        return TRUE;
    	  } else
	        return FALSE;
    }
  return(TRUE);
}


BOOL NEAR PASCAL GridOK(HWND hDlg)
{
  char szLHS[PATHMAX];
  char szBuf[PATHMAX];
  char szPat[PATHMAX];
  char szNone[NONE_LENGTH];
  HWND hwndCombo;
  WORD wGridGran;
  BOOL bOK;
  BOOL bTiled;
  OFSTRUCT ofstruct;

  SystemParametersInfo(SPI_SETFASTTASKSWITCH,
	IsDlgButtonChecked(hDlg, IDD_FASTSWITCH), 0L,
	SPIF_UPDATEINIFILE);

  LoadString(hInst, DESKTOP, szNone, NONE_LENGTH);

  /* Get the Grid Granularity setting. */
  wGridGran = GetDlgItemInt(hDlg, IDD_GRIDGRAN, (BOOL FAR *)&bOK, FALSE);

  SystemParametersInfo(SPI_SETGRIDGRANULARITY, wGridGran, 0L, TRUE);

  /* Get the Icon Spacing setting. */
  wGridGran = GetDlgItemInt(hDlg, IDD_ICONSPACE, (BOOL FAR *)&bOK, FALSE);

  SystemParametersInfo(SPI_ICONHORIZONTALSPACING, wGridGran, 0L, TRUE);
  SystemParametersInfo(SPI_SETICONTITLEWRAP, IsDlgButtonChecked(hDlg, IDD_ICONWRAP), 0L, TRUE);

  /* Get the selected pattern. */
  hwndCombo = GetDlgItem(hDlg, IDD_PATTERNCOMBO);
  SendMessage(hwndCombo, WM_GETTEXT, PATHMAX, (DWORD)(LPSTR)szBuf);
  LoadString(hInst, DESKTOP+1, szLHS, sizeof(szLHS));
  GetPrivateProfileString(szLHS, szBuf, szNull, szPat, 80, pszCtlIni);

/* Patterns --> Pattern */
  szLHS[lstrlen(szLHS) - 1] = '\0';
  WriteProfileString(szDesktop, szLHS, szPat);

  /* Get the Tile/Center setting. */
  szBuf[0] = '0';
  szBuf[1] = NULL;
  if (IsDlgButtonChecked(hDlg, IDD_TILE))
      szBuf[0] = '1';
  LoadString(hInst, DESKTOP+5, szLHS, 15);
  bTiled = (((char) GetProfileInt(szDesktop, szLHS, 1) + '0') != szBuf[0]);
  WriteProfileString(szDesktop, szLHS, szBuf);

  /* Update the screen.  Do this BEFORE changing win.ini, because if the
     bitmap cannot be loaded and is evil enough in format to GP Fault the
     system, we don't want it to be set within the boot.
                                                    10 Oct 1989  clarkc */
  /* Get the selected wallpaper.
   * return FALSE if it does not exist
   */
  hwndCombo = GetDlgItem(hDlg, IDD_WALLCOMBO);
  SendMessage(hwndCombo, WM_GETTEXT, PATHMAX, (DWORD)(LPSTR)szBuf);
  lstrcpy(ofstruct.szPathName, szNone);
  if (lstrcmp(szBuf, szNone))
    {
      if (MyOpenSystemFile(szBuf, &ofstruct, OF_EXIST) == -1)
	{
	  MyMessageBox(hDlg, DESKTOP+9, INITS+1, MB_OK|MB_ICONINFORMATION);
	  return(FALSE);
	}
      OemToAnsi(ofstruct.szPathName, ofstruct.szPathName);
    }

/* Get the old pattern name, in case the call to SetDeskWallpaper fails.
   If so, call SetDeskWallpaper with the old pattern and hope it works. */

  LoadString(hInst, DESKTOP + 4, szLHS, 10);
  GetProfileString(szDesktop, szLHS, szNone, szPat, PATHMAX);

  /* if the bitmap or its position has changed */
  if ((bTiled || lstrcmpi(szBuf, szPat)) &&
	!SystemParametersInfo(SPI_SETDESKWALLPAPER, 0,
	(LPSTR)ofstruct.szPathName, NULL))
    {
      /* Inform user of error displaying bitmap;
       * I assume it is a memory error, since I verified the file exists
       * BUG: We can also get here if it is an invalid file.
       */
      MyMessageBox(hDlg, INITS, INITS+1, MB_OK|MB_ICONINFORMATION);
      return FALSE;
    }
  else
    {
      WriteProfileString(szDesktop, szLHS, szBuf);

      // Send a win.ini change message.
      SendWinIniChange(WININIDESKTOP);
      return TRUE;
    }
}

void GridInit(HWND hDlg)
{
  WORD nSize;
  PSTR pstrT, pszBuffer;
  char szBuf[PATHMAX];
  char szWallPaper[PATHMAX];
  char szLHS[20];
  char szNone[NONE_LENGTH];
  HWND hwndCombo;
  WORD wGridGran;
  HANDLE hPat;
  HANDLE hTemp;
  short nCount, i, j;

  /* Initialize the Grid Granularity field. */
  SystemParametersInfo(SPI_GETGRIDGRANULARITY, 0, (LPINT)&wGridGran, FALSE);
  SetDlgItemInt(hDlg, IDD_GRIDGRAN, wGridGran, FALSE);

  /* Initialize the Desktop Pattern fields. */
  hwndCombo = GetDlgItem(hDlg, IDD_PATTERNCOMBO);

  /* Get the patterns out of CONTROL.INI. */
  nSize = 512;
  pszBuffer = (PSTR)LocalAlloc(LPTR, nSize);
  LoadString(hInst, DESKTOP+1, szLHS, 10);
  while ((WORD)GetPrivateProfileString(szLHS, NULL, szNull,  pszBuffer, nSize, pszCtlIni) == nSize)
    {
      nSize += 512;
      if (!(hTemp = LocalReAlloc((HANDLE) pszBuffer, nSize, LMEM_MOVEABLE))) {
          LocalFree ((HANDLE) pszBuffer);
          return;
      }
      pszBuffer = (PSTR) hTemp;
    }

  /* Put the patterns into the combo box. */
  pstrT = pszBuffer;
  while (*pstrT)
    {
      /* if there's a right-hand side, add it to the list box */
      if (GetPrivateProfileString(szLHS, pstrT, szNull, szBuf,2, pszCtlIni))
          SendMessage(hwndCombo, CB_ADDSTRING, 0, (DWORD)(LPSTR)pstrT);
      while (*pstrT)
          pstrT++;
      pstrT++;
    }
  LocalFree((HANDLE)pszBuffer);

  szLHS[lstrlen(szLHS) - 1] = '\0';
  LoadString(hInst, DESKTOP, szNone, NONE_LENGTH);
  GetProfileString(szDesktop, szLHS, szNone, szBuf, PATHMAX);
  if (!(*szBuf))
      lstrcpy(szBuf, szNone);
  szLHS[lstrlen(szLHS)] = 's';
  if (hPat = FindRHSIni(pszCtlIni, szLHS, szBuf))
    {
      SendMessage(hwndCombo, CB_SELECTSTRING, -1,(DWORD)(LPSTR)LocalLock(hPat));
      LocalUnlock(hPat);
      LocalFree(hPat);
    }
  else
    {
      LoadString(hInst, DESKTOP+13, szLHS, 10);
      SendMessage(hwndCombo, WM_SETTEXT, 0, (DWORD)(LPSTR)szLHS);
    }

  /* Initialize the Wallpaper Combo. */
  LoadString(hInst, DESKTOP+4, szLHS, 10);
  GetProfileString(szDesktop, szLHS, szNone, szWallPaper, PATHMAX);
  if (!(*szWallPaper))
      lstrcpy(szWallPaper, szNone);

  hwndCombo = GetDlgItem(hDlg, IDD_WALLCOMBO);
  LoadString(hInst, DESKTOP+6, szLHS, 10);  /*  "\\*.BMP"  */

  lstrcpy(szBuf, pszSysDir);
  lstrcat(szBuf, szLHS);
  SendMessage(hwndCombo, CB_DIR, 0, (DWORD)(LPSTR) szBuf);
  lstrcpy((LPSTR) szBuf, (LPSTR) pszWinDir);
  lstrcat((LPSTR) szBuf, (LPSTR) szLHS);
  SendMessage(hwndCombo, CB_DIR, 0, (DWORD)(LPSTR) szBuf);
  SendMessage(hwndCombo, CB_INSERTSTRING, 0, (DWORD)(LPSTR)szNone);

/* Clean out duplicate items.  This code depends on there being at most
   1 duplicate of a given filename, since there were only 2 CB_DIR messages
   sent.  It's trivial to change it if needed, but there's also no point in
   adding additional tests until it actually is necessary.
                                             12 October 1989   clarkc  */

  nCount = (short) SendMessage(hwndCombo, CB_GETCOUNT, 0, 0L) - 1;
  for (i = 0; i < nCount; i++)
    {
      SendMessage(hwndCombo, CB_GETLBTEXT, i, (LONG)(LPSTR)szBuf);
      if ((j = (short) SendMessage(hwndCombo, CB_FINDSTRING, i,
                                                      (LONG)(LPSTR)szBuf)) > i)
        {
          SendMessage(hwndCombo, CB_DELETESTRING, j, 0L);
          nCount--;
        }
    }

  SendMessage(hwndCombo, CB_SELECTSTRING, -1, (DWORD)(LPSTR)szWallPaper);
  SendMessage(hwndCombo, WM_SETTEXT, 0, (DWORD)(LPSTR)szWallPaper);

  LoadString(hInst, DESKTOP+5, szLHS, 15);
  if (GetProfileInt(szDesktop, szLHS, 1))
      CheckRadioButton(hDlg, IDD_CENTER, IDD_TILE, IDD_TILE);
  else
      CheckRadioButton(hDlg, IDD_CENTER, IDD_TILE, IDD_CENTER);

  SystemParametersInfo(SPI_GETFASTTASKSWITCH, 0, &wGridGran,FALSE);
  CheckDlgButton(hDlg, IDD_FASTSWITCH, wGridGran);

  return;
}


void NEAR PASCAL CursorSpeedInit(HWND hDlg)
{
  char szLHS[16];
  HWND hCursorScroll, hCursor;

  hCursorScroll = GetDlgItem(hDlg, OTHER_BLINK);

/* get scrollbar values */
  LoadString(hInst, DESKTOP+7, szLHS, 16);
  CursorRate = CURSORSUM - GetProfileInt(szWindows, szLHS,  CURSORMIN + CURSORRANGE/2);

   /* set up scrollbar */
  SetScrollRange(hCursorScroll, SB_CTL, CURSORMIN, CURSORMAX, FALSE);
  SetScrollPos(hCursorScroll, SB_CTL, CursorRate, TRUE);

  hCursor = GetDlgItem(hDlg, OTHER_CURSOR);
  GetWindowRect(hCursor, &rCursor);
  ScreenToClient(hDlg, (LPPOINT)&rCursor.left);
  ScreenToClient(hDlg, (LPPOINT)&rCursor.right);

  if (!SetTimer(hDlg, BLINK, CURSORSUM - CursorRate, NULL)) {
      char szErrClocks[133];

      LoadString(hInst, INITS+5,  szErrClocks, sizeof(szErrClocks));
      MessageBox(hDlg, szErrClocks, szCtlPanel, MB_OK | MB_ICONINFORMATION);
  }

  SetCaretBlinkTime(CURSORSUM - CursorRate);
  hbrBkgd = CreateSolidBrush(GetSysColor(COLOR_WINDOW));
  bCursorOn = FALSE;
  return;
}

// this is really confused...

void NEAR PASCAL CreateSaverExecString(LPSTR szTemp, LPSTR pSaverPath, WORD wParam)
{
	LPSTR psz;

	/* Check for IdleWild Screen Saver */
	if ((psz=StrChr(pSaverPath, '.')) && !lstrcmpi(psz, ".IW")) {
		LoadString(hInst, DESKTOP+17, szTemp, PATHMAX);
		lstrcat(szTemp, pSaverPath);
	} else {
		lstrcpy(szTemp, pSaverPath);
	}
	if (wParam == OTHER_TEST)
		lstrcat(szTemp," /s");	// save (run the thing)
	else if (wParam == OTHER_SETUP)
		lstrcat(szTemp," /c");	// configure with CP as parent

	// USER will stick on the "/s" before execing the saver
}


BOOL NEAR PASCAL CheckVal(HWND hDlg, WORD wID, WORD wMin, WORD wMax,
      WORD wMsgID)
{
  WORD nVal;
  BOOL bOK;
  HWND hVal;

  if (wMin > wMax)
    {
      nVal = wMin;
      wMin = wMax;
      wMax = nVal;
    }

  nVal = (WORD)GetDlgItemInt(hDlg, wID, &bOK, FALSE);

  if (!bOK || (nVal < wMin) || (nVal > wMax))
    {
      MyMessageBox(hDlg, wMsgID, INITS+1, MB_OK|MB_ICONINFORMATION, wMin, wMax);
      SendMessage(hDlg, WM_NEXTDLGCTL, hVal=GetDlgItem(hDlg, wID), 1L);
      SendMessage(hVal, EM_SETSEL, NULL, MAKELONG(0, 32767));
      return(FALSE);
    }

  return(TRUE);
}


BOOL CALLBACK OtherDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  short wBorderWidth;
  short nDelta;
  char szTemp[PATHMAX];
  char szTemp2[40];
  HDC hDC;
  short nVal, nOldVal;
  BOOL bOK;
  LPARROWVSCROLL lpAVS;
  static HANDLE hSavers;
  HANDLE hSaverString;
  WORD wIndex;
  PSTR pSaverPath;

  switch (message)
    {
      case WM_INITDIALOG:
        {
        HourGlass(TRUE);

	DragAcceptFiles(hDlg, TRUE);

	/* This feature requires a mouse
	 */
	if (!GetSystemMetrics(SM_MOUSEPRESENT))
	    EnableWindow(GetDlgItem(hDlg, IDD_EDITPATTERN), FALSE);

        SendDlgItemMessage(hDlg, OTHER_SAVERTIME, EM_LIMITTEXT, 2, 0L);
        SendDlgItemMessage(hDlg, IDD_GRIDGRAN, EM_LIMITTEXT, 2, 0L);
        SendDlgItemMessage(hDlg, OTHER_BORDER, EM_LIMITTEXT, 2, 0L);

        SystemParametersInfo(SPI_GETBORDER, 0, (LPINT)&wBorderWidth, FALSE);
        SetDlgItemInt(hDlg, OTHER_BORDER, wBorderWidth, TRUE);
        GridInit(hDlg);   
        avsIconGrid.bottom = GSM(SM_CXICON);
        SystemParametersInfo(SPI_ICONHORIZONTALSPACING, 0, (LPINT)&nVal, FALSE);
        SetDlgItemInt(hDlg, IDD_ICONSPACE, nVal, TRUE);

        SystemParametersInfo(SPI_GETICONTITLEWRAP, 0, (LPINT)&nVal, FALSE);
        CheckDlgButton(hDlg, IDD_ICONWRAP, nVal);
       
        /* Get Screen Saver Information.  Added by C. Stevens, Oct. 90 */

        hSavers = GetDlgItem(hDlg, OTHER_SAVER);
        FindSavers(hSavers);
        SystemParametersInfo(SPI_GETSCREENSAVETIMEOUT, 0, (LPINT)&nVal, FALSE);
	nVal = (nVal + 59) / 60;
        SetDlgItemInt(hDlg, OTHER_SAVERTIME, nVal, TRUE);

	// (None) is index 0

	wIndex = (int)SendMessage(hSavers, CB_GETCURSEL, 0, 0L);

        if (wIndex == 0) {
           EnableWindow(GetDlgItem(hDlg, OTHER_SETUP), FALSE);
           EnableWindow(GetDlgItem(hDlg, OTHER_TEST), FALSE);
        }

        OddArrowWindow(GetDlgItem(hDlg, OTHER_BDRSCROLL));
        OddArrowWindow(GetDlgItem(hDlg, IDD_GRIDGRANSCROLL));
        OddArrowWindow(GetDlgItem(hDlg, IDD_ICONSPACESCROLL));
        OddArrowWindow(GetDlgItem(hDlg, OTHER_SAVERSCROLL));
        CursorSpeedInit(hDlg);
       
        HourGlass(FALSE);
        break;
	}

      case WM_DESTROY:
	DragAcceptFiles(hDlg, FALSE);
	break;

      case WM_DROPFILES:
	DragQueryFile(wParam, 0, szTemp, sizeof(szTemp));
	SetDlgItemText(hDlg, IDD_WALLCOMBO, szTemp);
	DragFinish(wParam);
	break;

      case WM_HSCROLL:
        switch(wParam)
          {
            case SB_THUMBPOSITION:
              nDelta = 0;
              CursorRate = LOWORD(lParam);
              break;

            case SB_THUMBTRACK:
            case SB_ENDSCROLL:
              return(TRUE);
              break;

            default:
              CursorRate = ArrowVScrollProc(wParam, CursorRate,
                                                 (LPARROWVSCROLL) &avsCursor);
              break;
          }

        SetScrollPos(HIWORD(lParam), SB_CTL, CursorRate, TRUE);

   /* set system var */
        KillTimer(hDlg, BLINK);
        SetTimer(hDlg, BLINK, CURSORSUM - CursorRate, NULL);

        SetCaretBlinkTime(CURSORSUM - CursorRate);
        break;

      case WM_TIMER:
        if (wParam == BLINK)
          {
            hDC = GetDC(hDlg);
	    if (hbrBkgd)
		FillRect(hDC, &rCursor, hbrBkgd);
            if (bCursorOn = !bCursorOn)
                InvertRect(hDC, &rCursor);
            ReleaseDC(hDlg,hDC);
            ValidateRect(hDlg, &rCursor);
          }
        break;

      case WM_VSCROLL:
        LOWORD(lParam) -= OTHER_BDRSCROLL - OTHER_BORDER;
        if (wParam == SB_ENDSCROLL)
          {
            SendDlgItemMessage(hDlg, LOWORD(lParam), EM_SETSEL,
                                                     0, MAKELONG(0, 32767));
            break;
          }
        switch (LOWORD(lParam))
          {

            /* Screen Saver scrollbar enabled by C. Stevens, Oct. 90 */

            case OTHER_SAVERTIME:
              lpAVS = (LPARROWVSCROLL) &avsSSMinutes;
              break;

            case OTHER_BORDER:
              lpAVS = (LPARROWVSCROLL) &avsWidthGrid;
              break;

            case IDD_GRIDGRAN:
              lpAVS = (LPARROWVSCROLL) &avsGridGran;
              break;

            case IDD_ICONSPACE:
              lpAVS = (LPARROWVSCROLL) &avsIconGrid;
              break;

            default:
              return(FALSE);
              break;
          }

        nOldVal = nVal = GetDlgItemInt(hDlg, LOWORD(lParam),
                                                   (BOOL FAR *)&bOK, FALSE);
        if (!bOK && ((nVal < lpAVS->bottom) || (nVal > lpAVS->top)))
          {
            nVal = lpAVS->thumbpos;
          }
        else
            nVal = ArrowVScrollProc(wParam, nVal, lpAVS);
        
        if ((nOldVal != nVal) || !bOK)
          {
            SetDlgItemInt(hDlg, LOWORD(lParam), nVal, FALSE);
          }
        SetFocus(GetDlgItem(hDlg, LOWORD(lParam)));
        break;

      case WM_COMMAND:
        switch (wParam)
          {
            case IDD_EDITPATTERN:
	      DoDialogBoxParam(DLG_PATTERN, hDlg, PatternDlgProc,
		    IDH_DLG_PATTERN, 0L);
              break;

            case IDD_CENTER:
            case IDD_TILE:
              CheckRadioButton(hDlg, IDD_CENTER, IDD_TILE, wParam);
              break;

            case OTHER_BEEP:
              CheckDlgButton(hDlg, OTHER_BEEP,
                                 !IsDlgButtonChecked(hDlg, OTHER_BEEP));
              break;

            case PUSH_OK:
	      {
              wIndex = (WORD) SendMessage (hSavers,CB_GETCURSEL,0,0L);

	      /* Only check SAVERTIME if there is a screen saver selected
	       */
	      if (wIndex && !CheckVal(hDlg, OTHER_SAVERTIME, SSDLYMIN, SSDLYMAX,
		    DESKTOP+14))
		  break;
	      if (!CheckVal(hDlg, OTHER_BORDER   , WIDTHMIN, WIDTHMAX,
		    DESKTOP+8 ))
		  break;
	      if (!CheckVal(hDlg, IDD_GRIDGRAN   , GRIDMIN , GRIDMAX ,
		    DESKTOP+2 ))
		  break;
	      if (!CheckVal(hDlg, IDD_ICONSPACE  , avsIconGrid.top ,
		    avsIconGrid.bottom , DESKTOP+12))
		  break;

              HourGlass(TRUE);

              if (!GridOK(hDlg))
                  break;

/* Write the Border Width */
              nVal = GetDlgItemInt(hDlg, OTHER_BORDER, (BOOL FAR *)&bOK, FALSE);
              if (bOK)
                {
                  SystemParametersInfo(SPI_SETBORDER, nVal, 0L, TRUE);
                }
/* Write the cursor  Speed value */
              itoa(CURSORSUM - CursorRate, szTemp);
              LoadString(hInst, DESKTOP+7, szTemp2, sizeof(szTemp2));
              WriteProfileString(szWindows, szTemp2, szTemp);

              /* Update the Screen Saver Info. Added by C. Stevens, Oct. 90 */

              hSaverString = (HANDLE) SendMessage (hSavers,CB_GETITEMDATA, wIndex,0L);
              if (hSaverString) {
                 pSaverPath = LocalLock (hSaverString);
                 if (pSaverPath) {
		    CreateSaverExecString(szTemp, pSaverPath, 0);
                    WritePrivateProfileString(szBoot, szSCRNSAVEEXE, szTemp, szSYSTEMINI);
#if 0
                    if (lstrcmp(pSaverPath, szNone)) {
                       SystemParametersInfo(SPI_SETSCREENSAVEACTIVE, TRUE, 0L, TRUE);
                    } else {
                       SystemParametersInfo(SPI_SETSCREENSAVEACTIVE, FALSE, 0L, TRUE);
                    }
#else
	            // use the fact that (None) is at index 0
                    SystemParametersInfo(SPI_SETSCREENSAVEACTIVE, wIndex != 0, 0L, TRUE);
#endif
                    LocalUnlock (hSaverString);
                 }
              }


              nVal = GetDlgItemInt(hDlg, OTHER_SAVERTIME, (BOOL FAR *)&bOK, FALSE);
	      nVal *= 60;	// convert to seconds
	      /* Note that the last SystemParametersInfo call must have the
	       * SPIF_SENDWININICHANGE flag.
	       */
              SystemParametersInfo(SPI_SETSCREENSAVETIMEOUT, nVal, 0L,
		    SPIF_UPDATEINIFILE | SPIF_SENDWININICHANGE);
              // Tell user to read pattern out of win.ini
              SystemParametersInfo(SPI_SETDESKPATTERN,-1,(LPSTR) 0L,
                                   FALSE);
              
              HourGlass(FALSE);
	      }

	      // fall through...

            case PUSH_CANCEL:
              if (hbrBkgd)
                  DeleteObject(hbrBkgd);
              KillTimer(hDlg, BLINK);

              /* Free memory handles associated with screen savers. */

              FreeSavers (hSavers);
              EndDialog(hDlg, NULL);
              break;

           /* The following cases added to provide screen saver support.
              Added by C. Stevens, Oct. 90 */

            case OTHER_TEST:	// run the thing now
            case OTHER_SETUP:	// configure the thing
	      {

              wIndex = (WORD) SendMessage (hSavers,CB_GETCURSEL,0,0L);
              hSaverString = (HANDLE) SendMessage (hSavers,CB_GETITEMDATA,
                                                   wIndex,0L);
              if (hSaverString) {
                 pSaverPath = LocalLock (hSaverString);
                 if (pSaverPath) {

		    if (wIndex == 0)	// (None) is at index zero
		    	break;

#if 0
                    /* Do not execute "(None)" */
                    if (!lstrcmp(pSaverPath, szNone))
                       break;
#endif

		    CreateSaverExecString(szTemp, pSaverPath, wParam);
                    LocalUnlock(hSaverString);

                    WinExec(szTemp, SW_SHOW);
                 }
              }
              break;
	      }

              case OTHER_SAVER:
	         {
                 if (HIWORD(lParam) == CBN_SELCHANGE) {

                    /* If user has selected "(None)", disable test and
                       setup buttons */

                    wIndex = (WORD) SendMessage (hSavers,CB_GETCURSEL,0,0L);
#if 0
                    SendMessage (hSavers,CB_GETLBTEXT,wIndex,
                                 (LONG)(LPSTR) szTemp);

                    if (lstrcmp(szTemp, szNone)) {
                       EnableWindow(GetDlgItem(hDlg,OTHER_TEST),TRUE);
                       EnableWindow(GetDlgItem(hDlg,OTHER_SETUP),TRUE);
                    } else {
                       EnableWindow(GetDlgItem(hDlg,OTHER_TEST),FALSE);
                       EnableWindow(GetDlgItem(hDlg,OTHER_SETUP),FALSE);
                    }
#else
                    EnableWindow(GetDlgItem(hDlg,OTHER_TEST), wIndex);
                    EnableWindow(GetDlgItem(hDlg,OTHER_SETUP), wIndex);
#endif


		    /* if user has not selected (none) and the delay is 0,
		     * set it to 2
		     */
		    if (SendDlgItemMessage(hDlg, wParam, CB_GETCURSEL, 0, 0L)!=0
			&& GetDlgItemInt(hDlg, OTHER_SAVERTIME, &bOK, FALSE)==0
			&& bOK)
		      SetDlgItemInt(hDlg, OTHER_SAVERTIME, 2, FALSE);
                 }
                 break;
		 }

	    case IDD_HELP:
	      goto DoHelp;

	    default:
	      break;
          }
        break;
      default:
        if (message == wHelpMessage) {
DoHelp:
            CPHelp(hDlg);
        } else
            return FALSE;
        break;
    }
  return(TRUE);
}

/* The following function searches the Windows directory and System 
   subdirectory for Screen Savers.  These files are identified by the 
   extension contained in SAVERSPEC (currently defined as "*.SCR").  The
   function SaverDirSearch () is called to search the subdirectories and
   add any screen savers to the Screen Saver Combobox.

   Written by C. Stevens, Oct. 90

   PARAMETERS:

   hCombo - Handle to the Screen Saver Combobox */

void NEAR PASCAL FindSavers (HANDLE hCombo)
{
   char szWindowsPath[120]; /* Path to Windows directory */
   char szSystemPath[120];  /* Path to System subdirectory */
   char szSaverPath[120];   /* Path to currently selected Screen Saver */
   char szSaverSpec[10];    /* Pattern to match during file search */
   PSTR pszComboPath;       /* Path associated with current Combobox entry */
   WORD wCount;             /* Number of entries in Combobox */
   WORD wIndex;             /* Current Combobox entry */
   HANDLE hSaver;           /* Handle associated with Combobox entry */
   LPDOSDTA lpDTASave;      /* Permanent location of DOS DTA */
   DOSDTA DTALocal;         /* Local copy of DOS DTA */
   register short i;        /* Loop index */
   LPSTR pch;               /* Pointer into szSaverPath */
   OFSTRUCT ofstruct;       /* OpenFile struct for seaching for IdleWild
                               files */
   char szNone[NONE_LENGTH];

   LoadString(hInst, DESKTOP, szNone, sizeof(szNone));

   /* Get Windows directory and System subdirectory paths */

   GetWindowsDirectory(szWindowsPath, sizeof(szWindowsPath));
   GetSystemDirectory(szSystemPath, sizeof(szSystemPath));
   LoadString(hInst, DESKTOP+15, szSaverSpec, sizeof(szSaverSpec));

   /* Search directories for files with Screen Saver extension */

   lpDTASave = DosGetDTAAddress();
   DosSetDTAAddress ((LPDOSDTA)&DTALocal);
   SaverDirSearch(hCombo, &DTALocal, szWindowsPath, szSaverSpec, FALSE);
   SaverDirSearch(hCombo, &DTALocal, szSystemPath, szSaverSpec, FALSE);

   /* Search for IWLIB.DLL in current path (windows and windows\system are
      included in this search) */

   LoadString(hInst, DESKTOP+16, szSaverSpec, sizeof(szSaverSpec));
   if (OpenFile("IWLIB.DLL", &ofstruct, OF_EXIST) != -1) {
      lstrcpy(szSaverPath, ofstruct.szPathName);
      AnsiUpper(szSaverPath);

      if (!(pch = StrRChr(szSaverPath, NULL, '\\')))
	{
	  if (pch = StrRChr(szSaverPath, NULL, ':'))
	      ++pch;
	  else
	      pch = szSaverPath;
	}
      *pch = '\0';

      SaverDirSearch(hCombo, &DTALocal, szSaverPath, szSaverSpec, TRUE);
   }
   
   DosSetDTAAddress (lpDTASave);
   
   /* Add "(None)" option to disable screen save, this will be the first
      item in the list box (index 0) because it is sorted! */

   wIndex = AddSaverName(hCombo, szNone, szNone);

   /* Attempt to find the current screen saver in the listbox and set this
      as the current listbox selection */

   GetPrivateProfileString(szBoot, szSCRNSAVEEXE, szNone, szSaverPath, sizeof(szSaverPath), szSYSTEMINI);
   wCount = (WORD) SendMessage (hCombo,CB_GETCOUNT,0,0L);
   for (i = 0; i < (short) wCount; i++) {
      hSaver = (HANDLE) SendMessage (hCombo,CB_GETITEMDATA,i,0L);
      if (hSaver) {
         pszComboPath = (PSTR)LocalLock(hSaver);

         if (pszComboPath) {
            if (StrStrI(szSaverPath,pszComboPath)) {
               wIndex = i;
               LocalUnlock (hSaver);
               break;
            }
         }
         LocalUnlock (hSaver);
      }
   } 

   /* Set the default selection */

   SendMessage(hCombo, CB_SETCURSEL, wIndex, 0L);
}

/* The following function adds a Screen Saver entry to the Screen Saver
   Combobox.  Each Combobox entry contains the description of the Screen
   Saver in its text field, and a handle used to reference the pathname
   of the Screen Saver executable.

   Written by C. Stevens, Oct. 90

   PARAMETERS:

   hCombo     - Handle to the Screen Saver Combobox
   pSaverName - Description of the Screen Saver
   pSaverPath - Pathname of the Screen Saver executable

   RETURN:  This function returns the index of the Combobox item just 
            created.  The function returns -1 if unsuccessful */

WORD NEAR PASCAL AddSaverName(HANDLE hCombo, LPSTR pSaverName, LPSTR pSaverPath)
{
   HANDLE hSaverItem; /* Handle to memory for Screen Saver description */
   PSTR pComboItem; /* Combobox copy of Screen Saver description */
   WORD wIndex = -1;  /* Index of current Combobox entry */

   hSaverItem = LocalAlloc (LMEM_MOVEABLE, lstrlen(pSaverPath) + 1);
   if (hSaverItem) {
      pComboItem = (PSTR)LocalLock(hSaverItem);
      if (pComboItem) {
         lstrcpy(pComboItem, pSaverPath);
         wIndex = (WORD)SendMessage(hCombo,CB_ADDSTRING,0, (LONG)(LPSTR)pSaverName);
         SendMessage(hCombo, CB_SETITEMDATA, wIndex, MAKELONG(hSaverItem,0));
      }
      LocalUnlock (hSaverItem);
   }

   return wIndex;
}

/* The following function extracts a description of the Screen Saver from
   the DESCRIPTION field of the executable.

   Stolen from Control Panel - CPFONT3.C, Oct. 90

   PARAMETERS:

   pSaverName - The Screen Saver description extracted from the 
                   DESCRIPTION field of the exeutable
   pSaverPath - Path of the Screen Saver executable file
   bAcceptAny - Flag indicating accept any description string

   RETURN:  This function returns TRUE when a description is successfully
            extracted from the Screen Saver executable */

BOOL NEAR PASCAL GetSaverName(LPSTR pSaverName, LPSTR pSaverPath, BOOL bAcceptAny)
{
   BOOL bResult = FALSE;    /* Description successfully extracted */
   OFSTRUCT ofstruct;       /* Openfile structure of OpenFile () call */
   struct exe_hdr oeHeader; /* Old style executable header structure */
   struct new_exe neHeader; /* New style executable header structure */
   int fh;                  /* File handle to Screen Saver executable */
   char cBytes;             /* Byte count (string length) */
   char szSaverName[120];   /* local Screen Saver description */
   long lNewHeader;         /* Byte count (structure length) */
   int nPos;                /* Used to strip extra crap from pSaverName */

   /* We always set pSaverName if we return TRUE */
   *pSaverName = '\0';

   if ((fh = OpenFile(pSaverPath, &ofstruct, OF_READ)) > -1) {

      /* Read old style header structure */

      _lread(fh, (LPSTR)&oeHeader, sizeof(oeHeader));

      /* Check for old style header */

      if (oeHeader.e_magic == EMAGIC && oeHeader.e_lfanew)
         lNewHeader = oeHeader.e_lfanew;
      else
         lNewHeader = 0L;

      _llseek(fh,lNewHeader,0);

      /* Read new style header structure */

      _lread(fh, (LPSTR) &neHeader, sizeof(neHeader));
      
      /* Verify new style header */

      if (neHeader.ne_magic == NEMAGIC) {

         /* Find file description location */

         _llseek (fh,neHeader.ne_nrestab,0);

         /* Read description size */

         _lread (fh,(LPSTR) &cBytes,1);
         cBytes = ((int) cBytes < 119) ? cBytes : (char) 119;

         /* Read file description */

         _lread (fh,szSaverName,cBytes);
         szSaverName[cBytes] = 0;

         /* Verify SCRNSAVE before description and convert to ANSI */

         if (szSaverName[0] != NULL) {

            if (!lstrncmp (szSaverName,"SCRNSAVE",8)) {
               nPos = lstrpos ((LPSTR) &szSaverName[8],':');
               OemToAnsi(&szSaverName[9 + nPos], pSaverName);

               /* Strip extra crap from description */

               nPos = lstrpos(pSaverName, ':');
               if (nPos)
                  pSaverName[nPos] = 0;

               StripBlanks(pSaverName);
               bResult = TRUE;
            } else if (bAcceptAny) {
               OemToAnsi(szSaverName, pSaverName);
               bResult = TRUE;
            }
         }
      }
      _lclose (fh);
   }

   return bResult;
}

/* The following function searches a directory (non-recursively) for files
   matching SAVERSPEC (currently defined as "*.SCR").  The description of
   each Screen Saver is found by calling GetSaverName ().  The Screen Saver
   is added to the Combobox by calling AddSaverName ().

   Written by C. Stevens, Oct. 90

   PARAMETERS:

   hCombo     - Handle to Screen Saver Combobox
   lpDTALocal - Local DOS DTA address 
   lpszPath   - Directory in which to search for files
   lpszSpec   - Pattern to match for file search
   bAcceptAny - Flag indicating to accept any saver name */
   
void NEAR PASCAL SaverDirSearch(HANDLE hCombo, LPDOSDTA lpDTALocal, LPSTR pPath, LPSTR pSpec, BOOL bAcceptAny)
{
   BOOL bFound;         	/* Flag indicating file match found */
   char szNewPath[128]; 	/* Screen Saver path */
   LPSTR pNextFile;  		/* Screen Saver file name */
   char szMessage[120]; 	/* Storage for conversion to OEM format */

   AnsiUpper(pPath);
   AnsiUpper(pSpec);

   /* Concatenate file spec onto path string */

   lstrcpy(szNewPath,pPath);
   AddBackslash(szNewPath);
   pNextFile = szNewPath + lstrlen(szNewPath);
   lstrcpy(pNextFile,pSpec);

   /* Search for the first file satisfying the file specs */

   AnsiToOem(szNewPath, szMessage);
   bFound = DosFindFirst(szMessage, ATTR_ALL);

   while (bFound) {

      /* Add the file to the ComboBox */

      OemToAnsi(lpDTALocal->szName, pNextFile);

      /* Make sure file is not . or .. */

      if (lpDTALocal->szName[0] != '.') {
         if (GetSaverName(szMessage, szNewPath, bAcceptAny))
            AddSaverName(hCombo, szMessage, szNewPath);
      }

      /* Search for next file */

      bFound = DosFindNext();
   }
}

/*============================================================================
;
; FreeSavers
;
; The following function frees the local handles associated with stings
; stored in the screen savers combobox.
;
; Parameters:
;
; hSavers - Handle to screen saver combobox
;
; Return Value: None
;
============================================================================*/

void NEAR PASCAL FreeSavers(HANDLE hSavers)
{
   WORD wCount;     /* Number of items in combobox */
   register WORD i; /* Counter */
   HANDLE hTemp;    /* Handle stored as combobox itemdata */

   wCount = (WORD) SendMessage (hSavers,CB_GETCOUNT,0,0L);
   for (i = 0; i < wCount; i++) {
      hTemp = (HANDLE) SendMessage (hSavers,CB_GETITEMDATA,i,0L);
      if (hTemp)
         LocalFree (hTemp);
   }
}
