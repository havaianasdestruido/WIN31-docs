/*

cpinum.c
contained in Control Panel

This file holds everything to do with the Number dialog box inside the
International Dialog in Control Panel.

*/

#include "cutout.h"
#define INCLUDE_UTILITIES
#include "control.h"


extern INTLSTRUCT Current;


BOOL CALLBACK NumIntlDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  BOOL bOK;
  short nDigits;
  char szDecimal[2];

  switch (message)
    {
      case WM_INITDIALOG:
        HourGlass(TRUE);
        CheckRadioButton(hDlg, NUM_NOLEAD0, NUM_LEAD0, NUM_NOLEAD0 + Current.iLzero);
        SetDlgItemInt(hDlg, NUM_DECDIGITS, Current.iDigits, FALSE);
        SetDlgItemText(hDlg, NUM_1000SEP, Current.sThousand);
        SetDlgItemText(hDlg, NUM_DECSEP, Current.sDecimal);
        SendDlgItemMessage(hDlg, NUM_DECDIGITS, EM_LIMITTEXT, 1, 0L);
        SendDlgItemMessage(hDlg, NUM_1000SEP, EM_LIMITTEXT, 1, 0L);
        SendDlgItemMessage(hDlg, NUM_DECSEP, EM_LIMITTEXT, 1, 0L);
        HourGlass(FALSE);
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
	    	goto DoHelp;

            case NUM_NOLEAD0:
            case NUM_LEAD0:
              CheckRadioButton(hDlg, NUM_NOLEAD0, NUM_LEAD0, wParam);
              break;

            case NUM_DECDIGITS:
            case NUM_1000SEP:
            case NUM_DECSEP:
              break;

            case PUSH_OK:
              if (!GetDlgItemText(hDlg, NUM_DECSEP, szDecimal, 2))
                {
                  LoadString(hInst, INTL, szGenErr, 132);
                  MessageBox(hDlg, szGenErr, szCtlPanel, MB_OK | MB_ICONINFORMATION);
                  SetFocus(GetDlgItem(hDlg, NUM_DECSEP));
                  break;
                }

              nDigits = GetDlgItemInt(hDlg, NUM_DECDIGITS, &bOK, FALSE);
              if (!bOK)
                {
                  LoadString(hInst, INTL + 1, szGenErr, 132);
                  MessageBox(hDlg, szGenErr, szCtlPanel, MB_OK | MB_ICONINFORMATION);
                  SetFocus(GetDlgItem(hDlg, NUM_DECDIGITS));
                  SendDlgItemMessage(hDlg, NUM_DECDIGITS, EM_SETSEL, NULL, MAKELONG(0, 32767));
                  break;
                }

/* No need to error check, since empty 1000 separator is valid */
              GetDlgItemText(hDlg, NUM_1000SEP, Current.sThousand, 2);
              Current.iLzero = IsDlgButtonChecked(hDlg,NUM_LEAD0) ? TRUE :FALSE;

              Current.iDigits = nDigits;
              lstrcpy(Current.sDecimal, szDecimal);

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
  return(TRUE);
}

