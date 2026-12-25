/*

cpicur.c
contained in Control Panel

This file holds everything to do with the Currency dialog box inside
the International Dialog of Control Panel

*/

#include "cutout.h"
#define INCLUDE_UTILITIES
#include "control.h"

#define DRIVERNAME_LEN   130

extern HANDLE  hInst;
extern INTLSTRUCT Current;



void NEAR PASCAL SetupPlacementCB(HWND hCB, LPSTR szSymbol)
{
  char szFormat[20];
  short i;

  SendMessage(hCB, CB_RESETCONTENT, 0, 0L);
  for (i = 0; i < NUM_SYM_PAT; i++)
    {
      wsprintf(szFormat, (LPSTR)pszSymPlacement[i], (LPSTR)szSymbol);
      SendMessage(hCB, CB_ADDSTRING, NULL, (LONG)(LPSTR)szFormat);
    }
}

void NEAR PASCAL SetupNegativeCB(HWND hCB, LPSTR szSymbol, LPSTR szDecSep, int nDecimal)
{
  short i;
  char szFormat[20];
  char szTemp[20];
  char ch;
  LPSTR lpch;

  ch = '0';
  ch += (char) nDecimal;
  if (nDecimal > 8)
      nDecimal = 8;
  lstrcpy(szTemp, "123");
  lstrcat(szTemp, szDecSep);
  for (i = 0, lpch = szTemp + lstrlen(szTemp); i < nDecimal; i++)
      *lpch++ = ch;
  *lpch = '\0';

  SendMessage(hCB, CB_RESETCONTENT, 0, 0L);

  for (i = 0; i < NUM_NEG_PAT; i++) {
      // flip the format for these guys
      if (i < 4 || i == 9)
          wsprintf(szFormat, pszNegCurPat[i], (LPSTR)szSymbol, (LPSTR)szTemp);
      else
          wsprintf(szFormat, pszNegCurPat[i], (LPSTR)szTemp, (LPSTR)szSymbol);

      SendMessage(hCB, CB_ADDSTRING, NULL, (LONG)(LPSTR)szFormat);
  }
  return;
}

BOOL CALLBACK CurIntlDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  HWND hCB;
  short nDec;
  short nIndex;
  static BOOL bSymbolChange;
  BOOL bOK;
  char szTemp[20];

  switch (message)
    {
      case WM_INITDIALOG:
        HourGlass(TRUE);
        SetDlgItemText(hDlg, CUR_SYMBOL, Current.sCurrency);
        SendDlgItemMessage(hDlg, CUR_SYMBOL, EM_LIMITTEXT,
	      sizeof(Current.sCurrency)-1, 0L);
        SetDlgItemInt(hDlg, CUR_DECDIGITS, Current.iCurDec, FALSE);
        hCB = GetDlgItem(hDlg, CUR_FORMAT1);
        SetupPlacementCB(hCB, Current.sCurrency);
        SendMessage(hCB, CB_SETCURSEL, Current.iCurFmt, 0L);

        hCB = GetDlgItem(hDlg, CUR_NEG);
        SetupNegativeCB(hCB, Current.sCurrency, Current.sDecimal, Current.iCurDec);
        SendMessage(hCB, CB_SETCURSEL, Current.iNegCur, 0L);
        bSymbolChange = FALSE;
        HourGlass(FALSE);
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
	    	goto DoHelp;

            case CUR_DECDIGITS:
            case CUR_SYMBOL:
              if (HIWORD(lParam) == EN_CHANGE)
                  bSymbolChange = TRUE;
              else if (bSymbolChange && (HIWORD(lParam) == EN_KILLFOCUS))
                {
                  bSymbolChange = FALSE;
                  if (!GetDlgItemText(hDlg, CUR_SYMBOL, szTemp,
			sizeof(Current.sCurrency)))
                      break;

                  nDec = GetDlgItemInt(hDlg, CUR_DECDIGITS, &bOK, FALSE);
                  hCB = GetDlgItem(hDlg, CUR_NEG);
                  nIndex = (short) SendMessage(hCB, CB_GETCURSEL, NULL, 0L);
                  SetupNegativeCB(hCB, (LPSTR)szTemp, Current.sDecimal, nDec);
                  SendMessage(hCB, CB_SETCURSEL, nIndex, 0L);

                  hCB = GetDlgItem(hDlg, CUR_FORMAT1);
                  nIndex = (short) SendMessage(hCB, CB_GETCURSEL, NULL, 0L);
                  SetupPlacementCB(hCB, (LPSTR)szTemp);
                  SendMessage(hCB, CB_SETCURSEL, nIndex, 0L);
                }
              break;

            case CUR_FORMAT1:
            case CUR_NEG:
              break;

            case PUSH_OK:
              nDec = GetDlgItemInt(hDlg, CUR_DECDIGITS, &bOK, FALSE);
              if (!bOK)
                {
		  MyMessageBox(hDlg, INTL+4, INITS+1, MB_OK|MB_ICONINFORMATION);
		  SendMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, CUR_DECDIGITS), 1L);
                  SendDlgItemMessage(hDlg, CUR_DECDIGITS, EM_SETSEL, NULL, MAKELONG(0, 32767));
                  break;
                }

              if (!GetDlgItemText(hDlg, CUR_SYMBOL, szTemp, sizeof(Current.sCurrency)))
		{
		  MyMessageBox(hDlg, INTL+3, INITS+1, MB_OK|MB_ICONINFORMATION);
		  SendMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, CUR_SYMBOL), 1L);
                  break;
                }
	      lstrcpy(Current.sCurrency, szTemp);

              Current.iCurDec = nDec;
              Current.iCurFmt = (short)SendMessage(GetDlgItem(hDlg,CUR_FORMAT1),
                                                        CB_GETCURSEL, NULL, 0L);
              Current.iNegCur = (short)SendMessage(GetDlgItem(hDlg, CUR_NEG),
                                                        CB_GETCURSEL, NULL, 0L);
	      // fall through...

            case PUSH_CANCEL:
              EndDialog(hDlg, NULL);
              break;
          }
        break;
      default:
       	  if (message == wHelpMessage) {
DoHelp:
	     CPHelp(hDlg);

	     return TRUE;
	  } else
	     return FALSE;
        break;
    }
  return TRUE;
}

