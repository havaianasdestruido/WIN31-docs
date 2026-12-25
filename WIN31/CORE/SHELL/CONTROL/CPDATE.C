#include "control.h"


extern char szIntl[];            /* declared in cpintl.c */
extern char *pszWinIntl[];       /* declared in cpintl.c */

#define isdigit(x) ((x <= '9') && (x >= '0'))

short wDeltaDateTime[6];         /* Amount of time change */
char sz1159[4];
char sz2359[4];
BOOL bAMPM;
BOOL bPM;

WORD wTimerOn;
BOOL bLZero[6] = {FALSE, TRUE, TRUE, FALSE, FALSE, FALSE};

ARROWVSCROLL avs[6] = {
                        {1, -1, 5, -5, 23, 0, 12, 12},
                        {1, -1, 5, -5, 59, 0, 30, 30},
                        {1, -1, 5, -5, 59, 0, 30, 30},
                        {1, -1, 4, -4, 12, 1, 0, 0},
                        {1, -1, 5, -5, 31, 1, 0, 0},
                        {1, -1, 10, -10, 2099, 1980, 1990, 1990}
                      };

/* ParseDateElement assumes that the character pointed to by pszElement
                    is a 'M', 'd', or 'y', and checks if the string
                    indicates a leading zero or century.  The return
                    value is a pointer to the next character, which
                    should be a separator or NULL.  A return value of
                    NULL indicates an error.
*/

LPSTR NEAR PASCAL ParseDateElement(LPSTR pszElement, BOOL FAR *pbLZero)
{
  switch (*pszElement)  /* Check for valid character */
    {
      case 'y':
      case 'M':
      case 'd':
/*
      case 'h':
      case 'm':
      case 's':
*/
        break;
      default:
        return(NULL);
    }

  ++pszElement;
  if (*pszElement != *(pszElement-1))
      *pbLZero = 0;
  else
    {
      *pbLZero = 1;
      if (*pszElement++ == 'y')
        {
          if (!(*pszElement == 'y'))
              *pbLZero = 0;
          else
              if (!(*++pszElement == 'y'))
                  return(NULL);  /* Found 3 y's, invalid format */
              else
                  ++pszElement;
        }
    }
  return(pszElement);
}

/* AdjustDelta() alters the variables in wDeltaDateTime, allowing a
                 CANCEL button to perform its job by resetting the
                 time as if it had never been touched.  GetTime() &
                 GetDate() should already have been called.
*/

void NEAR PASCAL AdjustDelta(HWND hDlg, short nIndex)
{
  short nDelta;
  BOOL bOK;

  nDelta = GetDlgItemInt(hDlg, DATETIME_HOUR + nIndex, (BOOL FAR *)&bOK, FALSE);
  GetDate();
  GetTime();
  if (nIndex == HOUR)
    {
      if (!bAMPM)
        {
          if (nDelta == 12)
            {
              if (!bPM)
                  nDelta = 0;
            }
          else if (bPM)
              nDelta += 12;
        }
    }
  else if ((nIndex == YEAR) && !bLZero[YEAR])
    {
      if (nDelta < 80)
          nDelta += 2000;
      else
          nDelta += 1900;
//        nDelta += wDateTime[YEAR] - wDateTime[YEAR] % 100;
    }
  if (wDateTime[nIndex] != nDelta)
    {
      wDeltaDateTime[nIndex] += nDelta - wDateTime[nIndex];
      wPrevDateTime[nIndex] = wDateTime[nIndex] = nDelta;
      if (nIndex < 3)
          SetTime();
      else
          SetDate();
    }
}

short NEAR PASCAL ReadShortDate(LPSTR pszDate, BOOL FAR *pbMonth, BOOL FAR *pbDay,
      BOOL FAR *pbYear)
{
  short i, nOrder;
  BOOL FAR *pbOrder[3];
  char cHope[3];

  switch (cHope[0] = *pszDate)
    {
      case 'M':
        nOrder = 0;
        pbOrder[0] = pbMonth;
        break;

      case 'd':
        nOrder = 1;
        pbOrder[0] = pbDay;
        break;

      case 'y':
        nOrder = 2;
        pbOrder[0] = pbYear;
        break;

      default:
        return(FALSE);
    }
  if (nOrder)
    {
      cHope[1] = 'M';
      pbOrder[1] = pbMonth;
    }
  else
    {
      cHope[1] = 'd';
      pbOrder[1] = pbDay;
    }
  if (nOrder == 2)
    {
      cHope[2] = 'd';
      pbOrder[2] = pbDay;
    }
  else
    {
      cHope[2] = 'y';
      pbOrder[2] = pbYear;
    }
      
  for (i = 0; i < 3; i++, pszDate++)
    {
      if (*pszDate != cHope[i])
          return(-1 - nOrder);
      if (!(pszDate = ParseDateElement(pszDate, pbOrder[i])))
          return(-1 - nOrder);
    }
  return(nOrder);  /* Success.  Return MDY, DMY or YMD index */
}

/* Determine the widest digit (safety against variable pitch fonts) */
short NEAR PASCAL GetMaxCharWidth(HDC hDC)
{
  LPWORD pNumWidth;
  WORD nNumWidth[10];
  WORD nMaxNumWidth;

  GetCharWidth(hDC, (WORD)'0', (WORD)'9', nNumWidth);

  pNumWidth = nNumWidth + 1;
  for (nMaxNumWidth = nNumWidth[0]; pNumWidth < (LPWORD)(nNumWidth + 10); pNumWidth++)
    {
      if (*pNumWidth > nMaxNumWidth)
          nMaxNumWidth = *pNumWidth;
    }
  return(nMaxNumWidth);
}

void NEAR PASCAL DateTimeInit(HWND hDlg, WORD nBaseID, WORD nSepID,
      LPSTR pszSep, short nMaxDigitWidth, BOOL bDate)
{
  HWND hAMPMList;
  HWND hDay, hMonth, hYear;        /* also used as hHour, hMinute, & hSecond */
  HWND hOrder[5];
  HDC hDC;
  short nWidth, nHeight, X;
  DWORD dwSepExt;
  RECT Rect;
  short i;
  short nAMPMlength;

  hMonth = GetDlgItem(hDlg, nBaseID);
  hDay = GetDlgItem(hDlg, nBaseID + 1);
  hYear = GetDlgItem(hDlg, nBaseID + 2);
  hOrder[1] = GetDlgItem(hDlg, nSepID);
  hOrder[3] = GetDlgItem(hDlg, nSepID + 1);
  if (bDate)
      i = GetProfileInt((LPSTR)szIntl, (LPSTR)pszWinIntl[1], 0);
  else
    {
      if (!(bAMPM = (BOOL) GetProfileInt((LPSTR)szIntl,(LPSTR)pszWinIntl[2],0)))
        {
            GetProfileString((LPSTR)szIntl, (LPSTR)pszWinIntl[10],
                             (LPSTR)IntlDef.s1159, (LPSTR)sz1159, 4);
            GetProfileString((LPSTR)szIntl, (LPSTR)pszWinIntl[11],
                             (LPSTR)IntlDef.s2359, (LPSTR)sz2359, 4);
        }
      i = 0;
    }

  switch (i)
    {
      case 1:
        hOrder[0] = hDay;
        hOrder[2] = hMonth;
        hOrder[4] = hYear;
        break;
 
      case 2:
        hOrder[0] = hYear;
        hOrder[2] = hMonth;
        hOrder[4] = hDay;
        break;

      case 0:
      default:
        hOrder[0] = hMonth;
        hOrder[2] = hDay;
        hOrder[4] = hYear;
        break;
    }
  if (bDate)
    {
      SetWindowPos(hOrder[0], GetDlgItem(hDlg, bDate ? DATEBOX : TIMEBOX), 0, 0, 0, 0,
                                        SWP_NOMOVE | SWP_NOSIZE | SWP_NOREDRAW);
      SetWindowPos(hOrder[2], hOrder[0], 0, 0, 0, 0,
                                        SWP_NOMOVE | SWP_NOSIZE | SWP_NOREDRAW);
      SetWindowPos(hOrder[4], hOrder[2], 0, 0, 0, 0,
                                        SWP_NOMOVE | SWP_NOSIZE | SWP_NOREDRAW);
    }

  hDC = GetDC(hDlg);
  if (!bDate)
    {
      dwSepExt = GetTextExtent(hDC, (LPSTR)sz1159, lstrlen((LPSTR)sz1159));
      nAMPMlength = LOWORD(GetTextExtent(hDC, (LPSTR)sz2359,
                                                  lstrlen((LPSTR)sz2359)));
      if (nAMPMlength < (int)LOWORD(dwSepExt))
          nAMPMlength = (int)LOWORD(dwSepExt);
    }
  dwSepExt = GetTextExtent(hDC, (LPSTR)pszSep, lstrlen((LPSTR)pszSep));
  ReleaseDC(hDlg, hDC);

  GetWindowRect(hYear, (LPRECT) &Rect);
  ScreenToClient(hDlg, (LPPOINT) &Rect.left);
  ScreenToClient(hDlg, (LPPOINT) &Rect.right);
  nHeight = Rect.bottom - Rect.top;
  nWidth = Rect.top;
  GetWindowRect(GetDlgItem(hDlg, bDate ? DATEBOX : TIMEBOX), (LPRECT) &Rect);
  ScreenToClient(hDlg, (LPPOINT) &Rect.left);
  ScreenToClient(hDlg, (LPPOINT) &Rect.right);
  Rect.top = nWidth;
  X = (Rect.left + Rect.right - 6 * nMaxDigitWidth - 2 * LOWORD(dwSepExt)) / 2;
  if (bDate)
    {
      if (bLZero[YEAR])
          X -= nMaxDigitWidth;
    }
  else if (!bAMPM)
      X -= nAMPMlength / 2;
  
  for (i = 0; i < 5; i++)
    {
      nWidth = (i % 2) ? LOWORD(dwSepExt) : 2 * nMaxDigitWidth;
      if ((hOrder[i] == hYear) && bDate && bLZero[YEAR])
          nWidth *= 2;
      nWidth += 2;                     /* allow for centering in edit control*/
      MoveWindow(hOrder[i], X, Rect.top, nWidth, nHeight, FALSE);
      X += nWidth;
    }

  hAMPMList = GetDlgItem(hDlg, DATETIME_AMPM);
  if (!bDate && !bAMPM)
    {
      MoveWindow(hAMPMList, X, Rect.top, nAMPMlength, nHeight, FALSE);
      SendMessage(hAMPMList, LB_INSERTSTRING, -1, (DWORD)(LPSTR)sz1159);
      SendMessage(hAMPMList, LB_INSERTSTRING, -1, (DWORD)(LPSTR)sz2359);
      SendMessage(hAMPMList, LB_SETCURSEL, -1, 0);
    }
  EnableWindow(hAMPMList, !bAMPM);

  SendMessage(hYear, EM_LIMITTEXT, (bDate && bLZero[YEAR]) ? 4 : 2, 0L);
  SendMessage(hMonth, EM_LIMITTEXT, 2, 0L);
  SendMessage(hDay, EM_LIMITTEXT, 2, 0L);
  SetDlgItemText(hDlg, nSepID, (LPSTR)pszSep);
  SetDlgItemText(hDlg, nSepID + 1, (LPSTR)pszSep);
  return;
}

BOOL NEAR _fastcall CheckNum(HWND hDlg, WORD nID)
{
  short i;
  char szNum[5];

  GetDlgItemText(hDlg, nID, (LPSTR)szNum, 5);
  for (i = 0; szNum[i]; i++)
      if (!isdigit(szNum[i]))
          return(FALSE);
  return(TRUE);
}

short NEAR _fastcall MonthUpperBound(short nMonth, short nYear)
{
  switch (nMonth)
    {
      case 2:
/* The following line accounts for leap years every 4 years, except
 * every 400 years
 */
        return((nYear&03) || !(nYear%400) ? 28 : 29);
        break;

      case 4:
      case 6:
      case 9:
      case 11:
        return(30);
        break;
    }
  return(31);
}

void NEAR PASCAL UpdateItem(HWND hDlg, short i)
{
  char szNum[5];
  short nNum = wDateTime[i];

  if (i == YEAR)
    {
      if (!bLZero[i])
          nNum %= 100;
    }
  else if ((i == HOUR) && !bAMPM)
    {
      bPM = (nNum >= 12) ? 1 : 0;
      SendDlgItemMessage(hDlg, DATETIME_AMPM, LB_SETTOPINDEX, bPM, 0L);
      if (bPM)
          nNum -= 12;
      if (!nNum)
          nNum = 12;
    }
  if ((nNum < 10) && (bLZero[i] || (i == YEAR)))
    {
      szNum[0] = '0';
      szNum[1] = (char)('0' + nNum);
      szNum[2] = '\0';
    }
  else
    itoa(nNum, szNum);
  SetDlgItemText(hDlg, DATETIME_HOUR + i, (LPSTR)szNum);
  SendDlgItemMessage(hDlg, DATETIME_HOUR + i, EM_SETSEL, 0, MAKELONG(0, 32767));
  if (i == MONTH || i == YEAR)
      avs[DAY].top = MonthUpperBound(wDateTime[MONTH], wDateTime[YEAR]);
}

BOOL CALLBACK DateTimeDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  short nNewNum;  /* Temporary */
  short nMaxDigitWidth;
  short i;
  short nDelta;
  char szNum[5];
  char szShortDate[12];
  HDC hDC;
  HFONT hFont;
  BOOL bOK;

  switch (message)
    {
      case WM_INITDIALOG:
        HourGlass(TRUE);

	bLZero[HOUR] = bLZero[MONTH] = bLZero[DAY] = bLZero[YEAR] = FALSE;
	bLZero[MINUTE] = bLZero[SECOND] = TRUE;

        hDC = GetDC(hDlg);
        if (hFont = (HFONT) SendMessage(hDlg, WM_GETFONT, 0, 0L))
            hFont = SelectObject(hDC, hFont);
        nMaxDigitWidth = GetMaxCharWidth(hDC);
        if (hFont)
            SelectObject(hDC, hFont);
        ReleaseDC(hDlg, hDC);

        bLZero[HOUR] = GetProfileInt(szIntl, pszWinIntl[3], 0);
        GetProfileString(szIntl, pszWinIntl[18], IntlDef.sShortDate, szShortDate, 12);
        ReadShortDate(szShortDate, bLZero + MONTH, bLZero + DAY, bLZero + YEAR);

        GetProfileString(szIntl, pszWinIntl[15], IntlDef.sDateSep, szNum, 3);
        DateTimeInit(hDlg, DATETIME_MONTH, DATETIME_DSEP1, szNum,
                                              nMaxDigitWidth, TRUE);
        GetProfileString(szIntl, pszWinIntl[16], IntlDef.sTime, szNum, 3);
        DateTimeInit(hDlg, DATETIME_HOUR, DATETIME_TSEP1, szNum, nMaxDigitWidth, FALSE);
        OddArrowWindow(GetDlgItem(hDlg, DATETIME_DARROW));
        OddArrowWindow(GetDlgItem(hDlg, DATETIME_TARROW));

        GetTime();
        GetDate();
        avs[DAY].top = MonthUpperBound(wDateTime[MONTH], wDateTime[YEAR]);
        if (!bLZero[YEAR])
          {
            wDateTime[YEAR] %= 100;
            avs[YEAR].top = 99;
            avs[YEAR].bottom = 0;
            avs[YEAR].thumbpos = avs[YEAR].thumbtrack = 90;
          }
        else
          {
            avs[YEAR].top = 2099;
            avs[YEAR].bottom = 1980;
            avs[YEAR].thumbpos = avs[YEAR].thumbtrack = 1990;
          }
        for (i = 0; i < 6; i++)
          {
            wPrevDateTime[i] = -1;
            wDeltaDateTime[i] = 0;
          }
        wTimerOn = TRUE;
        SendMessage(hDlg, WM_TIMER, SECOND, 0L);
        wTimerOn = SetTimer(hDlg, SECOND, 950, (FARPROC)NULL);
        
        HourGlass(FALSE);
        break;

      case WM_VSCROLL:
        switch (nDelta = GetWindowWord(GetFocus(), GWW_ID))
          {
            case DATETIME_AMPM:
            case DATETIME_HOUR:
            case DATETIME_MINUTE:
            case DATETIME_SECOND:
              if(LOWORD(lParam) != DATETIME_TARROW)
                  return(FALSE);
              break;

            case DATETIME_MONTH:
            case DATETIME_DAY:
            case DATETIME_YEAR:
              if(LOWORD(lParam) != DATETIME_DARROW)
                  return(FALSE);
              break;

            default:
              return(FALSE);
          }

        i = nDelta - DATETIME_HOUR;
        GetDate();
        GetTime();
        switch(wParam)
          {
            case SB_THUMBTRACK:
            case SB_ENDSCROLL:
              return(TRUE);
              break;

            default:
              if (nDelta == DATETIME_AMPM)
                {
                  HWND hWndAMPM;

                  hWndAMPM = GetFocus();
                  SendMessage(hWndAMPM, LB_SETCURSEL,
                        1 - (WORD)SendMessage(hWndAMPM, LB_GETCURSEL, 0, 0L),
                        0L);
                  return(TRUE);
                }
              else
                {
                  nNewNum = GetDlgItemInt(hDlg, nDelta, &bOK, FALSE);
                  if ((i == HOUR) && !bAMPM)
                    {
                      if (bPM)
                          nNewNum += 12;
                      if (!(nNewNum % 12))
                          nNewNum -= 12;
                    }
                  wDateTime[i] = ArrowVScrollProc(wParam, nNewNum,
                        (LPARROWVSCROLL) (avs + i));

                  /* Wrap around if exceeded limit */
                  if (avs[i].flags & UNDERFLOW)
                      wDateTime[i] = avs[i].top;
                  else if (avs[i].flags & OVERFLOW)
                      wDateTime[i] = avs[i].bottom;

                  if (i == HOUR)
                    {
                      bPM = (wDateTime[i] >= 12);
                    }
                }
              break;
          }

   /* set system var */
        UpdateItem(hDlg, i);

        break;

      case WM_TIMER:
        if (wTimerOn && (wParam == SECOND))
          {
            GetTime();
            GetDate();
            if (!bLZero[YEAR])
                wDateTime[YEAR] %= 100;
            for (i = 0; i < 6; i++)
              {
                if ((wDateTime[i] != wPrevDateTime[i]) && 
                     (GetFocus() != GetDlgItem(hDlg, DATETIME_HOUR + i)))
                  {
                    wPrevDateTime[i] = wDateTime[i]; /* update prev date-time */
                    UpdateItem(hDlg, i);
                  }
              }
          }
        break;

      case WM_COMMAND:
        switch (wParam)
          {
	    case IDD_HELP:
              goto DoHelp;

            case DATETIME_AMPM:
              {
                switch (HIWORD(lParam))
                  {
                    case LBN_SETFOCUS:
                      SendMessage(LOWORD(lParam), LB_SETCURSEL,
                            (WORD)SendMessage(LOWORD(lParam), LB_GETTOPINDEX,
                            0, 0L), 0L);
                      break;

                    case LBN_KILLFOCUS:
                      SendMessage(LOWORD(lParam), LB_SETCURSEL, -1, 0L);
                      bPM = (BOOL)SendMessage(LOWORD(lParam), LB_GETTOPINDEX,
                            0, 0L);
                      AdjustDelta(hDlg, HOUR);
                      break;
                  }
                break;
              }

            case DATETIME_HOUR:
            case DATETIME_MINUTE:
            case DATETIME_SECOND:
            case DATETIME_YEAR:
            case DATETIME_MONTH:
            case DATETIME_DAY:
              if (HIWORD(lParam) == EN_UPDATE)
                {
                  if (!CheckNum(hDlg, wParam))
                      SendMessage(LOWORD(lParam), EM_UNDO, 0, 0L);
                }
              else if (HIWORD(lParam) == EN_KILLFOCUS)
                {
                  AdjustDelta(hDlg, wParam - DATETIME_HOUR);
                }
              break;

            case PUSH_CANCEL:
              SetFocus(GetDlgItem(hDlg, wParam));
              GetDate();
              GetTime();
              for (i = 0; i < 6; i++)
                  wDateTime[i] -= wDeltaDateTime[i];
              SetDate();
              SetTime();
              goto KillTheTimer;

            case PUSH_OK:
              HourGlass(TRUE);
	      SendMessage((HWND)-1, WM_TIMECHANGE, NULL, (LONG)NULL);
              HourGlass(FALSE);
KillTheTimer:
              KillTimer(hDlg, SECOND);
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


