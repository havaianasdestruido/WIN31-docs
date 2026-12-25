/*

cpidate.c
contained in Control Panel

This file holds everything to do with the Date dialog box within
the International dialog in Control Panel.

*/


/*****************************************************/
/******************** includes ***********************/
/*****************************************************/

#include "cutout.h"
#define INCLUDE_UTILITIES
#include "control.h"


/*****************************************************/
/******************** defines ************************/
/*****************************************************/

#if 1
#define STATIC static
#else
#define STATIC
#endif

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif

#define hCBDayOfWeek (hOrder[0])
#define hECSpace1    (hOrder[1])
#define hFirst       (hOrder[2])
#define hECSpace2    (hOrder[3])
#define hSecond      (hOrder[4])
#define hECSpace3    (hOrder[5])
#define hThird       (hOrder[6])


/*****************************************************/
/******************** global variables ***************/
/*****************************************************/

HWND hOrder[7];
HWND hCBDay, hCBMonth, hCBYear;
RECT rECSpace1;
RECT rLongDate;
short nSpacing;

char szSpace[] = " ";
char szComma[] = ",";


/*****************************************************/
/******************** private functions **************/
/*****************************************************/

/* This finds the first control that is checked in the range
 * of controls (nFirst, nLast), inclusive.  If none is checked,
 * the last button will be returned.
 */
STATIC short NEAR PASCAL WhichRadioButton(HWND hDlg, short nFirst, short nLast)
{
  for ( ; nFirst<nLast; ++nFirst)
    {
      if (IsDlgButtonChecked(hDlg, nFirst))
          break;
    }
  return(nFirst);
}


/* This sets the date sample in the dialog
 */
STATIC void NEAR PASCAL ShowLongSample(HWND hDlg)
{
  char szSample[120], szTemp[41];
  short i;

  *szSample = '\0';
  for (i = 0; i < 7; i++)
    {
      SendMessage(hOrder[i], WM_GETTEXT, sizeof(szTemp), (LONG)(LPSTR)szTemp);
      lstrcat(szSample, szTemp);

      /* Only put spaces after separators
       */
      if (i&01)
          lstrcat(szSample, szSpace);
    }
  SetDlgItemText(hDlg, LDATESAMPLE, szSample);
}


/* This rearranges the date components in memory and on the screen
 */
STATIC void NEAR PASCAL ArrangeLongDate(HWND hDlg, short pattern)
{
  RECT rRect;
  short x, y, dx;
  short i;

  /* Determine the order of the date components
   * Notice that hFirst, hSecond, and hThird are macros for
   * components of the hOrder array.
   */
  switch (pattern)
    {
      case 1:
        hFirst  = hCBDay;
        hSecond = hCBMonth;
        hThird  = hCBYear;
        break;

      case 2:
        hFirst  = hCBYear;
        hSecond = hCBMonth;
        hThird  = hCBDay;
        break;

      case 0:
      default:
        hFirst  = hCBMonth;
        hSecond = hCBDay;
        hThird  = hCBYear;
        break;
    }

  /* Now move the windows to the right place and invalidate that part
   * of the dialog
   */
  x = rECSpace1.left;
  y = rECSpace1.top;
  dx = rECSpace1.right;
  for (i = 2; i < 7; i++)
    {
      x += dx + nSpacing;
      GetWindowRect(hOrder[i], &rRect);
      dx = rRect.right - rRect.left;
      SetWindowPos(hOrder[i], hOrder[i-1], x, y, 0, 0,
            SWP_NOSIZE | SWP_NOREDRAW);
    }
  InvalidateRect(hDlg, &rLongDate, TRUE);
}


/* This creates a single short date format string
 */
void NEAR PASCAL CreateShortFormat(LPSTR pszFormat)
{
  char szDay[3], szMonth[3], szYear[5];
  LPSTR first, second, third;

  /* Load in the strings corresponding to leading zero and century;
   * truncate them if necessary
   */
  if (!LoadString(hInst, DATE + 5, szDay, sizeof(szDay)) ||
        !LoadString(hInst, DATE + 6, szMonth, sizeof(szMonth)) ||
        !LoadString(hInst, DATE + 7, szYear, sizeof(szYear)))
      return;
  if (!Current.iDayLzero)
      szDay[1] = '\0';
  if (!Current.iMonLzero)
      szMonth[1] = '\0';
  if (!Current.iCentury)
      szYear[2] = '\0';

  /* Determine the order and create the format string
   */
  if (Current.iDate == 2)
    {
      first = szYear;
      second = szMonth;
      third = szDay;
    }
  else
    {
      third = szYear;
      if (Current.iDate == 1)
        {
          first = szDay;
          second = szMonth;
        }
      else
        {
          first = szMonth;
          second = szDay;
        }
    }
  wsprintf(pszFormat, "%s%s%s%s%s", (LPSTR)first, (LPSTR)(Current.sDateSep),
        (LPSTR)second, (LPSTR)(Current.sDateSep), (LPSTR)third);
}


/* This creates a single long date format string
 */
void NEAR PASCAL CreateLongFormat(LPSTR pszFormat)
{
  LPSTR pszEnd, pszTemp, pszBase;
  char szTemp[sizeof(Current.sLongDate)];
  short i, j;
  char ch;

  pszBase = pszFormat;
  pszEnd = pszFormat + sizeof(Current.sLongDate) - 1;

  /* Put in 0, 3, or 4 'd's to signify a leader
   */
  if (i = (short) SendMessage(hCBDayOfWeek, CB_GETCURSEL, NULL, 0L))
    {
      i += 2;
      while (i--)
          *pszFormat++ = 'd';
    }

  /* Make up the rest of the string
   * Notice the i++ in the SendMessage line
   */
  for (i = 1; i < 7; i++)        /* THREE laps */
    {
      /* Get the separator and surround it with "'" so you can
       * have M, d, or y in it
       * Notice that a space is appended to the end if necessary,
       * and "'" is changed to "''"
       */
      if (pszFormat + SendMessage(hOrder[i++], WM_GETTEXT, sizeof(szTemp),
            (LONG)(LPSTR)szTemp) < pszEnd)
        {
          *pszFormat++ = '\'';
          pszTemp = szTemp;
          while (*pszTemp)
            {
              if (*pszTemp == '\'')
                  *pszFormat++ = '\'';
              else if (IsDBCSLeadByte(*pszTemp))
                  *pszFormat++ = *pszTemp++;
              *pszFormat++ = *pszTemp++;
            }
          if (*AnsiPrev(pszBase, pszFormat) != ' ')
              *pszFormat++ = ' ';
          *pszFormat++ = '\'';
        }

      /* Now format the component; the index of the selected item
       * in the combobox plus one is the number of chars we want
       * except that year gets twice as much
       */
      j = (short) SendMessage(hOrder[i], CB_GETCURSEL, NULL, 0L) + 1;
      if (hOrder[i] == hCBYear)
        {
          j *= 2;
          ch = 'y';
        }
      else if (hOrder[i] == hCBMonth)
          ch = 'M';
      else
          ch = 'd';

      if (pszFormat + j < pszEnd)
        {
          while (j--)
              *pszFormat++ = ch;
        }
    }
  *pszFormat = '\0';
}


/* This reads the long date string into the ldf struct,
 * and selects the correct format for each component
 */
STATIC short NEAR PASCAL ReadLongDate(PSTR pszLDate)
{
  WORD wKey = 0;
  short nOrder;
  LDF LongDF;

  /* Parse the string and set the leadin
   */
  ParseLDF(pszLDate, &LongDF);
  if (LongDF.Leadin)
      wKey = (LongDF.Leadin & 0x0F) - 2;
  SendMessage(hCBDayOfWeek, CB_SETCURSEL, wKey, 0L);

  /* Set the format for each of the components
   */
  for (nOrder = 2; nOrder >= 0; nOrder--)
    {
      wKey = LongDF.Order[nOrder]; 
      switch (wKey & 0xF0)
        {
          case LDF_DAY:
            SendMessage(hCBDay, CB_SETCURSEL, (wKey & 0x0F) - 1, 0L);
            break;

          case LDF_MONTH:
            SendMessage(hCBMonth, CB_SETCURSEL, (wKey & 0x0F) - 1, 0L);
            break;

          case LDF_YEAR:
            SendMessage(hCBYear, CB_SETCURSEL, (wKey & 0x0F) / 2 - 1, 0L);
            break;

        }
    }

  /* Determine the order (only these three are allowed
   */
  if ((wKey & 0xF0) == LDF_MONTH)
      nOrder = 0;
  else if ((wKey & 0xF0) == LDF_DAY)
      nOrder = 1;
  else if ((wKey & 0xF0) == LDF_YEAR)
      nOrder = 2;
  else
      nOrder = -1;

  /* Put the separators into the appropriate controls
   */
  SendMessage(hECSpace1, WM_SETTEXT, 0, (LONG)(LPSTR) (LongDF.LeadinSep));
  SendMessage(hECSpace2, WM_SETTEXT, 0, (LONG)(LPSTR) (LongDF.Sep[0]));
  SendMessage(hECSpace3, WM_SETTEXT, 0, (LONG)(LPSTR) (LongDF.Sep[1]));

  return(nOrder);
}


/* This initializes the international date dialog
 */
BOOL NEAR PASCAL InitDateIntlDlg(HWND hDlg)
{
  int i;
  char szInput[41];
  LDF LongDF;

  /* Initialize these globals
   */
  hCBDayOfWeek = GetDlgItem(hDlg, DAYOFWEEK);
  hFirst = hCBDay = GetDlgItem(hDlg, DAYLONG);
  hSecond = hCBMonth = GetDlgItem(hDlg, MONTHLONG);
  hThird = hCBYear = GetDlgItem(hDlg, YEARLONG);
  hECSpace1 = GetDlgItem(hDlg, SPACE1);
  hECSpace2 = GetDlgItem(hDlg, SPACE2);
  hECSpace3 = GetDlgItem(hDlg, SPACE3);

  /* Set the limits on the separators
   */
  SendMessage(hECSpace1, EM_LIMITTEXT, sizeof(LongDF.LeadinSep)-1, 0L);
  SendMessage(hECSpace2, EM_LIMITTEXT, sizeof(LongDF.Sep[0])-1, 0L);
  SendMessage(hECSpace3, EM_LIMITTEXT, sizeof(LongDF.Sep[1])-1, 0L);

  /* rLongDate will be a (hDlg client) rectangle that covers all of the
   * "moveable" dialog controls, wherever they move; this is a
   * rect from the top left of Day to the bottom right of Year
   */
  GetWindowRect(hCBDay, &rLongDate);
  ScreenToClient(hDlg, (LPPOINT) &rLongDate.left);
  GetWindowRect(hCBYear, &rECSpace1);
  ScreenToClient(hDlg, (LPPOINT) &rECSpace1.right);
  rLongDate.right = rECSpace1.right;
  rLongDate.bottom = rECSpace1.bottom;

  /* rECSpace1 has the (hDlg client) upper left point of hECSpace1
   * plus the width and the height.
   */
  GetWindowRect(hECSpace1, (LPRECT) &rECSpace1);
  ScreenToClient(hDlg, (LPPOINT) &rECSpace1.left);
  ScreenToClient(hDlg, (LPPOINT) &rECSpace1.right);
  if (rLongDate.bottom < rECSpace1.bottom)
      rLongDate.bottom = rECSpace1.bottom;

  /* This will be used as spacing between controls when moving
   */
  nSpacing = rLongDate.left - rECSpace1.right;

  /* Change (right, bottom) to (width, height)
   */
  rECSpace1.bottom -= rECSpace1.top;
  rECSpace1.right -= rECSpace1.left;

  /* Initialize the year combobox with the current year
   */
  GetDate();
  itoa(wDateTime[YEAR] % 100, szInput);
  SendMessage(hCBYear, CB_ADDSTRING, NULL,(LONG)(LPSTR)szInput);
  itoa(wDateTime[YEAR], szInput);
  SendMessage(hCBYear, CB_ADDSTRING, NULL,(LONG)(LPSTR)szInput);

  /* Initialize the DayOfWeek combobox
   */
  for (i = 0; i < 3; i++)
    {
      if (!LoadString(hInst, DATE + i, szInput, sizeof(szInput)))
          return(FALSE);
      SendMessage(hCBDayOfWeek, CB_ADDSTRING, NULL,(LONG)(LPSTR)szInput);
    }

  /* Initialize the Day combobox
   */
  szInput[0] = '0';
  szInput[1] = '5';
  szInput[2] = '\0';
  SendMessage(hCBDay, CB_ADDSTRING, 0, (LONG)(LPSTR)szInput+1);
  SendMessage(hCBDay, CB_ADDSTRING, 0, (LONG)(LPSTR)szInput);

  /* Initialize the Month combobox; note that we assume szInput has
   * "03" in it at this time.
   */
  szInput[1] = '3';
  SendMessage(hCBMonth, CB_ADDSTRING, 0, (LONG)(LPSTR)szInput+1);
  SendMessage(hCBMonth, CB_ADDSTRING, 0, (LONG)(LPSTR)szInput);
  for (i = 0; i < 2; i++)
    {
      if (!LoadString(hInst, DATE + 3 + i, szInput, sizeof(szInput)))
          return(FALSE);
      SendMessage(hCBMonth, CB_ADDSTRING, 0, (LONG)(LPSTR)szInput);
    }

  /* Parse the long date string, get the order, and set defaults if invalid
   */
  Current.iLDate = ReadLongDate(Current.sLongDate);
  switch (Current.iDate)
    {
      case 0:
      case 1:
      case 2:
        i = Current.iDate;
        break;

      default:
        SendMessage(hCBDayOfWeek, CB_SETCURSEL, 2, 0L);
        SendMessage(hCBDay, CB_SETCURSEL, 0, 0L);
        SendMessage(hCBMonth, CB_SETCURSEL, 3, 0L);
        SendMessage(hCBYear, CB_SETCURSEL, 1, 0L);

        SetDlgItemText(hDlg, SPACE1, szComma);
        SetDlgItemText(hDlg, SPACE3, szComma);

        i = 0;
        break;
    }
  CheckRadioButton(hDlg, MDY, YMD, i + MDY);

  /* Initialize the rest of the controls and arrange the dialog
   */
  SetDlgItemText(hDlg, DATE_SEP, Current.sDateSep);
  SendDlgItemMessage(hDlg, DATE_SEP, EM_LIMITTEXT, 1, 0L);

  CheckDlgButton(hDlg, DAY_LEADINGZERO, Current.iDayLzero);
  CheckDlgButton(hDlg, MONTH_LEADINGZERO, Current.iMonLzero);
  CheckDlgButton(hDlg, CENTURY, Current.iCentury);
  switch (Current.iLDate)
    {
      case 0:
      case 1:
      case 2:
        i = Current.iLDate;
        break;

      default:
        i = 0;
        break;
    }
  CheckRadioButton(hDlg, LONG_MDY, LONG_YMD, i + LONG_MDY);
  ArrangeLongDate(hDlg, i);
}

/*****************************************************/
/******************** public functions ***************/
/*****************************************************/

/* This is the dialog procedure for the
 * international date dialog
 */
BOOL CALLBACK DateIntlDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  BOOL bShowLongDate = FALSE;
  char szInput[3];

  switch (message)
    {
      case WM_INITDIALOG:
        HourGlass(TRUE);
        InitDateIntlDlg(hDlg);
        bShowLongDate = TRUE;
        HourGlass(FALSE);
        break;

      case WM_COMMAND:
        switch (wParam)
          {
            case IDD_HELP:
              goto DoHelp;

            case MDY:
            case DMY:
            case YMD:
              CheckRadioButton(hDlg, MDY, YMD, wParam);
              break;

            case DAY_LEADINGZERO:
            case MONTH_LEADINGZERO:
            case CENTURY:
              CheckDlgButton(hDlg, wParam, !IsDlgButtonChecked(hDlg, wParam));
              break;

            case LONG_MDY:
            case LONG_DMY:
            case LONG_YMD:
              if (!IsDlgButtonChecked(hDlg, wParam))
                {
                  CheckRadioButton(hDlg, LONG_MDY, LONG_YMD, wParam);
                  ArrangeLongDate(hDlg, wParam - LONG_MDY);
                  bShowLongDate = TRUE;
                }
              break;

            case DAYOFWEEK:
            case DAYLONG:
            case MONTHLONG:
            case YEARLONG:
              if (HIWORD(lParam) == LBN_SELCHANGE)
                  bShowLongDate = TRUE;
              break;

            case SPACE1:
            case SPACE2:
            case SPACE3:
              if (HIWORD(lParam) == EN_CHANGE)
                  bShowLongDate = TRUE;
              break;

            case PUSH_OK:
              if (!GetDlgItemText(hDlg, DATE_SEP, szInput, 2))
                {
                  MyMessageBox(hDlg, INTL + 2, INITS + 1,
                        MB_OK | MB_ICONINFORMATION);
                  SetFocus(GetDlgItem(hDlg, DATE_SEP));
                  break;
                }
              lstrcpy(Current.sDateSep, szInput);

              Current.iDate = WhichRadioButton(hDlg, MDY, YMD) - MDY;
              Current.iLDate = WhichRadioButton(hDlg, LONG_MDY, LONG_YMD)
                    - LONG_MDY;
              Current.iDayLzero = IsDlgButtonChecked(hDlg, DAY_LEADINGZERO);
              Current.iMonLzero = IsDlgButtonChecked(hDlg, MONTH_LEADINGZERO);
              Current.iCentury = IsDlgButtonChecked(hDlg, CENTURY);
              CreateLongFormat(Current.sLongDate);
              CreateShortFormat(Current.sShortDate);

            case PUSH_CANCEL:
              EndDialog(hDlg, NULL);
              break;
          }
        break;

      default:
        if (message == wHelpMessage)
          {
DoHelp:
            CPHelp(hDlg);
          } else
            return FALSE;
        break;
    }

  if (bShowLongDate)
      ShowLongSample(hDlg);
  return(TRUE);
}

