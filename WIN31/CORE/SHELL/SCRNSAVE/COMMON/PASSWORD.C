#define WIN31
#include <windows.h>

#include "scrnsave.dlg"
#include "scrnsave.h"
#include "comstrin.h"
#include "password.h"

extern char szName[];
extern char szHelpFile[];
extern char szNoHelpMemory[];
extern WORD MyHelpMessage;
#define PASSWORDLEN 20

/* prototypes required for encryption */

void    Encrypt (LPSTR);
void    Decrypt (LPSTR);
BOOL    TwiddleBits (char *, int);


/* definitions required for encryption, used in TwiddleBits() */

#define InvalidBottom1      0
#define InvalidTop1        32
#define InvalidBottom2    127
#define InvalidTop2       144
#define InvalidBottom3    147
#define InvalidTop3       159

#define MagicNumber        42


BOOL FAR PASCAL DlgChangePassword(hDlg, message, wParam, lParam)
HWND            hDlg;
unsigned        message;
WORD            wParam;
LONG            lParam;
{
  static char szCurrentPassword[PASSWORDLEN+1];
  static HWND hOld, hNew, hAgain, hOK, hOldText, hNewText, hAgainText;
  static BOOL fHelpActive=FALSE;

  switch (message)
  {
    case WM_INITDIALOG:
      // Get handles to items in dialog box (static variables...)
      hOld=GetDlgItem(hDlg, ID_ETOLD);
      hNew=GetDlgItem(hDlg, ID_ETNEW);
      hAgain=GetDlgItem(hDlg, ID_ETAGAIN);
      hOK=GetDlgItem(hDlg, IDOK);
      hOldText=GetDlgItem(hDlg, ID_OLDTEXT);
      hNewText=GetDlgItem(hDlg, ID_NEWTEXT);
      hAgainText=GetDlgItem(hDlg, ID_AGAIN);

      //Limit the number of characters that can be entered in edit field
      PostMessage(hOld,   EM_LIMITTEXT, PASSWORDLEN, (LONG)NULL);
      PostMessage(hNew,   EM_LIMITTEXT, PASSWORDLEN, (LONG)NULL);
      PostMessage(hAgain, EM_LIMITTEXT, PASSWORDLEN, (LONG)NULL);

      // check to see if there is currently a password set:
      GetPrivateProfileString(szScreenSaver, szPassword, "",
          szCurrentPassword, PASSWORDLEN+1, szIniFile);

      if (*szCurrentPassword)
      {
        EnableWindow(hNew, FALSE);
        EnableWindow(hNewText, FALSE);
        EnableWindow(hAgain, FALSE);
        EnableWindow(hAgainText, FALSE);
        SetFocus(hOld);
      }
      else
      {
        EnableWindow(hOld, FALSE);
        EnableWindow(hOldText, FALSE);
        SendMessage(hDlg, DM_SETDEFID, IDCANCEL, 0l);
        EnableWindow(hOK, FALSE);
        SetFocus(hNew);
      }
      break;

    case WM_COMMAND:
      switch (wParam)
      {
        case IDOK:              // OK button pressed.
        {
          char szOld[PASSWORDLEN+1], szNew[PASSWORDLEN+1], szAgain[PASSWORDLEN+1];
          GetDlgItemText(hDlg, ID_ETOLD, (LPSTR)szOld, PASSWORDLEN+1);
          ConvertString(szOld);// encrypt so we can compare to current.
          GetDlgItemText(hDlg, ID_ETNEW, (LPSTR)szNew, PASSWORDLEN+1);
          GetDlgItemText(hDlg, ID_ETAGAIN, (LPSTR)szAgain, PASSWORDLEN+1);

          if (! *szCurrentPassword)
            if (!lstrcmpi((LPSTR)szNew, (LPSTR)szAgain))
            {
              EndDialog(hDlg, TRUE);
              ConvertString(szNew);
              WritePrivateProfileString(szScreenSaver, szPassword, szNew, 
                  szIniFile);
              if (fHelpActive)
                WinHelp(hDlg, szHelpFile, HELP_QUIT, NULL);
              return TRUE;
            }
            else
            {
              MessageBox(hDlg, szDifferentPW, szChangePW, MB_OK|MB_ICONSTOP);
              SetDlgItemText(hDlg, ID_ETNEW, (LPSTR)"");
              SetDlgItemText(hDlg, ID_ETAGAIN, (LPSTR)"");
              SetFocus(hNew);
              break;
            }
          else
            if (!lstrcmpi((LPSTR)szOld, (LPSTR)szCurrentPassword))
              if (!lstrcmpi((LPSTR)szNew, (LPSTR)szAgain))
              {
                EndDialog(hDlg, TRUE);
                ConvertString(szNew);
                WritePrivateProfileString(szScreenSaver, szPassword, szNew,
                    szIniFile);
                if (fHelpActive)
                  WinHelp(hDlg, szHelpFile, HELP_QUIT, NULL);
                return TRUE;
              }
              else
              {
                MessageBox(hDlg, szDifferentPW, szChangePW, MB_OK|MB_ICONSTOP);
                SetDlgItemText(hDlg, ID_ETNEW, (LPSTR)"");
                SetDlgItemText(hDlg, ID_ETAGAIN, (LPSTR)"");
                SetFocus(hNew);
                break;
              }
            else
            {
              MessageBox(hDlg, szBadOldPW, szChangePW, MB_OK|MB_ICONSTOP);
              SetDlgItemText(hDlg, ID_ETNEW, (LPSTR)"");
              SetDlgItemText(hDlg, ID_ETAGAIN, (LPSTR)"");
              SetDlgItemText(hDlg, ID_ETOLD, (LPSTR)"");
              SetFocus(hOld);
              break;
            }
        }

        case IDCANCEL:                  // Cancel button pressed
          EndDialog(hDlg, FALSE);
          if (fHelpActive)
            WinHelp(hDlg, szHelpFile, HELP_QUIT, NULL);
          return FALSE;

        case ID_PASSWORDHELP:
DoHelp:
          fHelpActive=WinHelp(hDlg, szHelpFile, HELP_CONTEXT, IDH_DLG_CHANGEPASS);
          if (!fHelpActive)
            MessageBox(hDlg, szNoHelpMemory, szName, MB_OK);
          break;

        case ID_ETNEW:                  // Text into NewPassword Edit
        {
          char szTemp[PASSWORDLEN+1];

          GetDlgItemText(hDlg, ID_ETNEW, (LPSTR)szTemp, PASSWORDLEN+1);
          if (*szCurrentPassword)
            EnableWindow(hOK, TRUE);
          else
          {
            SendMessage(hDlg, DM_SETDEFID, *szTemp?IDOK:IDCANCEL, 0l);
            EnableWindow(hOK, *szTemp);
          }
          break;
        }

        case ID_ETOLD:                  // Text into OldPassword Edit
        {
          char szTemp[PASSWORDLEN+1];

          GetDlgItemText(hDlg, ID_ETOLD, (LPSTR)szTemp, PASSWORDLEN+1);
          EnableWindow(hNew, *szTemp);
          EnableWindow(hNewText, *szTemp);
          EnableWindow(hAgain, *szTemp);
          EnableWindow(hAgainText, *szTemp);
          break;
        }

      }
      break;
    default:
      if (message==MyHelpMessage)
        goto DoHelp;
  }
  return FALSE;
}

//****************************************************************************
//
// ConvertString(szString)
//
// string is converted IN PLACE.
//

void ConvertString(szString)
char *szString;
{
  AnsiUpper(szString);
  Encrypt(szString);
}

//****************************************************************************

void Encrypt (LPSTR lpszPass)
{
  short   iStrLen, iCharPos, iDirLoop;
  short   iDirLoopLimit = 2;    /* Standard limit of 2 loops */
  char    cNowChar, cPrevChar;

  /* If the string length is 0, fall out.  If 1, only single pass */
  if ((iStrLen = lstrlen (lpszPass)) < 2)
    iDirLoopLimit = iStrLen;

  /* direction control loop */
  for (iDirLoop = 0; iDirLoop < iDirLoopLimit ; iDirLoop++)
  {
    /* character position loop */
    for (iCharPos = iDirLoop ? (iStrLen - 1) : 0;
       iDirLoop ? (iCharPos >= 0) : (iCharPos < iStrLen);
       iDirLoop ? iCharPos-- : iCharPos++)
    {
      /* get current character */
      cNowChar = *(lpszPass + iCharPos);

      /* if 1st one in pass, only encrypt a little */
      if (iDirLoop ? (iCharPos == iStrLen - 1) : (!iCharPos))
      {
        TwiddleBits (&cNowChar, iStrLen);
        TwiddleBits (&cNowChar, MagicNumber);
      }
      else
      {
        cPrevChar = *(lpszPass + iCharPos + (iDirLoop ? 1 : -1));
        TwiddleBits (&cNowChar, iStrLen);
        TwiddleBits (&cNowChar, iCharPos);
        TwiddleBits (&cNowChar, cPrevChar);
      }

      *(lpszPass + iCharPos) = cNowChar;

    } /* end character position loop */
  } /* end direction control loop */

  return;
}

//****************************************************************************

/****************************************************************************
 *                                                                          *
 *  FUNCTION   : TwiddleBits (char * cOld, int iOperand)                    *
 *                                                                          *
 *  PURPOSE    : Encrypts the string found in lpszPass                      *
 *                                                                          *
 ****************************************************************************/

BOOL TwiddleBits (char * cOld, int iOperand)
{
  unsigned char   cTest;

  /* XOR with low byte of operand */
  cTest = (unsigned char)(*cOld ^ iOperand);

  /* These compares return prematurely if the XOR'd char is out of range */
  /* These ranges prevent characters not allowed in win.ini              */

  if (cTest <= InvalidTop1)
  {
#if InvalidBottom1
    /* no point in test if it's zero */
    if (cTest >= InvalidBottom1)
#endif
      return(FALSE);
  }
  else if (cTest <= InvalidTop2)
  {
    if (cTest >= InvalidBottom2)
      return(FALSE);
  }
  else if (cTest <= InvalidTop3)
  {
    if (cTest >= InvalidBottom3)
      return(FALSE);
  }

  if ((cTest == '[') || (cTest == ']') || (cTest == '='))
    return(FALSE);

  /* replace character */
  *cOld = cTest;

  return(TRUE);
}

//****************************************************************************

BOOL FAR PASCAL DlgGetPassword(hDlg, message, wParam, lParam)
HWND            hDlg;
unsigned        message;
WORD            wParam;
LONG            lParam;
{
  static BOOL bSwitchOK=FALSE;
  static FARPROC fpDlgBox;
  HANDLE hInst;
  extern char szName[];

  hInst=GetWindowWord(hDlg, GWW_HINSTANCE);

  switch(message)
  {
    case WM_INITDIALOG:
    {
      HICON  hIcon;
      RECT   rTemp;
      HWND   hEditField;
      HMENU  hMenu;

      hIcon=LoadIcon(NULL, IDI_EXCLAMATION);
      SendDlgItemMessage(hDlg, ID_ICON, STM_SETICON, hIcon, 0L);
      SetWindowText(hDlg, (LPSTR)szName);
      GetWindowRect(hDlg, (LPRECT)&rTemp);
      MoveWindow(hDlg,
          (GetSystemMetrics(SM_CXSCREEN)/2) - ((rTemp.right - rTemp.left)/2),
          (GetSystemMetrics(SM_CYSCREEN)/2) - ((rTemp.bottom - rTemp.top)/2),
          rTemp.right - rTemp.left, rTemp.bottom - rTemp.top, FALSE);

      // Limit text length in edit field to max length of password.
      hEditField=GetDlgItem(hDlg, ID_ETPASSWORD);
      PostMessage(hEditField, EM_LIMITTEXT, PASSWORDLEN, (LONG)NULL);
      ShowWindow(hDlg, SW_SHOWNORMAL);    // bug 10872

      hMenu=GetSystemMenu(hDlg, FALSE);
      EnableMenuItem(hMenu, SC_CLOSE, MF_BYCOMMAND|MF_GRAYED|MF_DISABLED);

      return TRUE;
      break;
    }

    case WM_COMMAND:
      switch (wParam)
      {
        case IDOK:
        {
          char szKeyName[PASSWORDLEN+1], szEditText[PASSWORDLEN+1];

          GetDlgItemText(hDlg, ID_ETPASSWORD, (LPSTR)szEditText, PASSWORDLEN+1);
          GetPrivateProfileString(szScreenSaver,
                      szPassword,
                      (LPSTR)"",
                      (LPSTR)szKeyName, PASSWORDLEN+1,
                      szIniFile);
          ConvertString(szEditText);
          if (!lstrcmpi((LPSTR)szKeyName, (LPSTR)szEditText))
          {
            EndDialog(hDlg, TRUE);
            return TRUE;
          }
          else
          {
            bSwitchOK=TRUE;
            fpDlgBox=MakeProcInstance((FARPROC)DlgInvalidPassword, hInst);
            DialogBox(hInst, MAKEINTRESOURCE(DLG_INVALIDPASSWORD),
                  hDlg, fpDlgBox);
            FreeProcInstance(fpDlgBox);
            bSwitchOK=FALSE;
          }
            // fall through...
        }
        case IDCANCEL:
          GetSystemMenu(hDlg, TRUE);
          EndDialog(hDlg, FALSE);
          return FALSE;
      }
      break;

    case WM_ACTIVATE:
    case WM_ACTIVATEAPP:
    case WM_NCACTIVATE:
      if (wParam==FALSE && !bSwitchOK)
        return TRUE;
      break;

    case WM_SYSCOMMAND:
      switch (wParam)
      {
        case SC_CLOSE:
        case SC_HOTKEY:
          return 1l;

        case SC_NEXTWINDOW:
        case SC_PREVWINDOW:
          if (bSwitchOK)
            break;
          else
            return hDlg;

        case SC_TASKLIST:
          return 1l;
      }
      break;
  }
  return FALSE;
}

//***************************************************************************

BOOL FAR PASCAL DlgInvalidPassword(hDlg, message, wParam, lParam)
HWND            hDlg;
unsigned        message;
WORD            wParam;
LONG            lParam;
{
  static BOOL bSwitchOK;
  extern char szName[];

  switch(message)
  {
    case WM_INITDIALOG:
    {
      HICON  hIcon;

      bSwitchOK=FALSE;
      hIcon=LoadIcon(NULL, IDI_HAND);
      SendDlgItemMessage(hDlg, ID_ICON, STM_SETICON, hIcon, 0L);
      ShowWindow(hDlg, SW_SHOWNORMAL);
      SetWindowText(hDlg, (LPSTR)szName);
      return TRUE;
      break;
    }

    case WM_COMMAND:
      bSwitchOK=TRUE;
      EndDialog(hDlg, TRUE);
      return TRUE;

    case WM_NCACTIVATE:
      if (wParam==FALSE && !bSwitchOK)
        return TRUE;

    case WM_SYSCOMMAND:
      switch (wParam)
      {
        case SC_HOTKEY:
          return 1l;

        case SC_NEXTWINDOW:
        case SC_PREVWINDOW:
          return hDlg;        // disable alt+tab
        case SC_TASKLIST:
          return 1l;          // disable taskman
      }
  }
  return FALSE;
}
