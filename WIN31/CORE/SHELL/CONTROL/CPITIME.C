/*

cpintl.c
contained in Control Panel

This file holds everything to do with the Time dialog box within the
International dialog of Control Panel.

*/

#include "cutout.h"
#define INCLUDE_UTILITIES
#include "control.h"

extern short wModulos[3];     	 /* highest value for each; actually mod n+ 1 */

HWND hOrder[6];
char  szPST[8];                  /* 24 Hour clock string */


BOOL CALLBACK TimeIntlDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  switch (message)
    {
      case WM_INITDIALOG:
        HourGlass(TRUE);
        SendDlgItemMessage(hDlg, TIME_AM, EM_LIMITTEXT, TIMESUF_LEN - 1, 0L);
        SendDlgItemMessage(hDlg, TIME_PM, EM_LIMITTEXT, TIMESUF_LEN - 1, 0L);
        if (Current.iTime == 0)
          {
            CheckRadioButton(hDlg, TIME_12, TIME_24, TIME_12);
            SetDlgItemText(hDlg, TIME_AM, Current.s1159);
            SetDlgItemText(hDlg, TIME_MERIDIAN, "00:00-11:59");
            SetDlgItemText(hDlg, TIME_MERIDIAN2, "12:00-23:59");
            szPST[0] = '\0';
          }
        else
          {
            CheckRadioButton(hDlg, TIME_12, TIME_24, TIME_24);
            SetDlgItemText(hDlg, TIME_MERIDIAN, szNull);
            SetDlgItemText(hDlg, TIME_MERIDIAN2, "00:00-23:59");
            SetDlgItemText(hDlg, TIME_AM, szNull);
            EnableWindow(GetDlgItem(hDlg, TIME_AM), FALSE);
            ShowWindow(GetDlgItem(hDlg, TIME_AM), SW_HIDE);
            lstrcpy(szPST, Current.s2359);
          }
        SetDlgItemText(hDlg, TIME_PM, Current.s2359);
        SetDlgItemText(hDlg, TIME_SEP, Current.sTime);
        CheckRadioButton(hDlg, TIME_NOHOUR0, TIME_HOUR0, Current.iTLZero ? TIME_HOUR0 : TIME_NOHOUR0);
        HourGlass(FALSE);
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
	    	goto DoHelp;

            case TIME_12:
              if (!IsDlgButtonChecked(hDlg, TIME_12))
                {
                  GetDlgItemText(hDlg, TIME_PM, szPST, TIMESUF_LEN);
                  CheckRadioButton(hDlg, TIME_12, TIME_24, TIME_12);
                  EnableWindow(GetDlgItem(hDlg, TIME_AM), TRUE);
                  ShowWindow(GetDlgItem(hDlg, TIME_AM), SW_SHOW);
                  SetDlgItemText(hDlg, TIME_MERIDIAN, "00:00-11:59");
                  SetDlgItemText(hDlg, TIME_MERIDIAN2, "12:00-23:59");
                  SetDlgItemText(hDlg, TIME_AM, Current.s1159);
                  SetDlgItemText(hDlg, TIME_PM, Current.s2359);
                }
              break;

            case TIME_24:
              if (!IsDlgButtonChecked(hDlg, TIME_24))
                {
                  GetDlgItemText(hDlg, TIME_AM, Current.s1159, TIMESUF_LEN);
                  GetDlgItemText(hDlg, TIME_PM, Current.s2359, TIMESUF_LEN);
                  CheckRadioButton(hDlg, TIME_12, TIME_24, TIME_24);
                  SetDlgItemText(hDlg, TIME_MERIDIAN, szNull);
                  SetDlgItemText(hDlg, TIME_MERIDIAN2, "00:00-23:59");
                  SetDlgItemText(hDlg, TIME_AM, szNull);
                  SetDlgItemText(hDlg, TIME_PM, szPST);
                  EnableWindow(GetDlgItem(hDlg, TIME_AM), FALSE);
                  ShowWindow(GetDlgItem(hDlg, TIME_AM), SW_HIDE);
                }
              break;

            case TIME_NOHOUR0:
            case TIME_HOUR0:
              CheckRadioButton(hDlg, TIME_NOHOUR0, TIME_HOUR0, wParam);
              break;

            case PUSH_OK:
              GetDlgItemText(hDlg, TIME_SEP, Current.sTime, 4);
              if (Current.iTime = (IsDlgButtonChecked(hDlg, TIME_24) ? 1 : 0))
                {
                  GetDlgItemText(hDlg, TIME_PM, Current.s2359, TIMESUF_LEN);
                  lstrcpy((LPSTR)Current.s1159, Current.s2359);
                }
              else
                {
                  GetDlgItemText(hDlg, TIME_AM, Current.s1159, TIMESUF_LEN);
                  GetDlgItemText(hDlg, TIME_PM, Current.s2359, TIMESUF_LEN);
                }
              Current.iTLZero = IsDlgButtonChecked(hDlg, TIME_HOUR0) ? 1 : 0;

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

