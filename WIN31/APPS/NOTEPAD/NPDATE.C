/* npdate - Code for getting and inserting current date and time. 
 *   Copyright (C) 1984-1991 Microsoft Inc.    
 */

#include "notepad.h"

#define CCHDATE         11
#define CCHTIME         12

TIME Time = {
    ':',        /* Separator character for time string */
    "AM",       /* Time string suffix for morning hours */
    "PM",       /* Time string suffix for afternoon */
    FALSE,      /* True if military time, else False */
    FALSE};     /* TRUE if Leading zero for hour */

DATE Date = {
    0,          /* 0 => MDY */
    '/',        /* '/' */
    "d/M/yy",   /* Short Date format */
    0,          /* Century - 1990 vs. 90, lead zeros for day and month */
};

static void GetDateTime(char *szTime, char *szDate);

/* ** Replace current selection with date/time string.
      if fCrlf is true, date/time string should begin with crlf */
void FAR InsertDateTime(
    BOOL fCrlf)
{
    char szTime[CCHTIME];
    char szDate[CCHDATE];
    char szBuf[60];

    GetDateTime(szTime, szDate);
    if (fCrlf) 
        wsprintf(szBuf, "\r\n%s  %s\r\n", (LPSTR)szTime, (LPSTR)szDate);
    else
        wsprintf(szBuf, "%s  %s", (LPSTR)szTime, (LPSTR)szDate);
        
    SendMessage(hwndEdit, EM_REPLACESEL, 0, (long)(LPSTR)szBuf);
}

void FAR GetDateTimeWrapper(LPSTR lpszTime, LPSTR lpszDate)
{
  char szTime[CCHTIME];
  char szDate[CCHDATE];

  GetDateTime(szTime, szDate);
  if (lpszTime)
      lstrcpy(lpszTime, szTime);
  if (lpszDate)
      lstrcpy(lpszDate, szDate);
}

/* ** Get current date and time from dos, and build string showing same.
      String must be formatted according to country info obtained from
      win.ini. */
static void GetDateTime(char *szTime, char *szDate)
{
    extern  char doscl,dosdh,dosah,dosch,dosdl;
    extern int doscx;
    char szMonth[3], szDay[3], szYear[5];
    char szHour[3];
    int fPM = FALSE;

    /* Get Time */
  if (szTime)
    {
      dosah = 0x2C;
      DosCall();
      if (dosch >= 12)
          fPM = TRUE;
      if (!Time.f24Hr)
        {
          if (dosch == 0)
              dosch = 12;
          else if (dosch > 12)
              dosch -= 12;
        }
      if (Time.fLeadZeroHour)
          wsprintf(szHour, "%02d", dosch);
      else
          wsprintf(szHour, "%d", dosch);
        
      wsprintf(szTime, "%s%c%02d%s", (LPSTR)szHour, Time.chSep, doscl, 
                fPM ? (LPSTR)Time.sz2359 : (LPSTR)Time.sz1159);
    }

    /* Get Date */
  if (szDate)
    {
      dosah = 0x2A;
      DosCall();

      if (Date.Flags & LEADZEROMONTH)
          wsprintf(szMonth, "%02d", dosdh);
      else
          wsprintf(szMonth, "%d", dosdh);
    
      if (Date.Flags & LEADZERODAY)
          wsprintf(szDay, "%02d", dosdl);
      else
          wsprintf(szDay, "%d", dosdl);

      wsprintf(szYear, "%04d", doscx);
      if (!(Date.Flags & CENTURY))
        {
          szYear[0] = szYear[2];
          szYear[1] = szYear[3];
          szYear[2] = 0;
        }

      if (Date.Order == 0)
          wsprintf(szDate, "%s%c%s%c%s", (LPSTR)szMonth, Date.chSep, 
                (LPSTR)szDay, Date.chSep, (LPSTR)szYear);
      else if (Date.Order == 1)
          wsprintf(szDate, "%s%c%s%c%s", (LPSTR)szDay, Date.chSep, 
                (LPSTR)szMonth, Date.chSep, (LPSTR)szYear);
      else
          wsprintf(szDate, "%s%c%s%c%s", (LPSTR)szYear, Date.chSep, 
                (LPSTR)szMonth, Date.chSep, (LPSTR)szDay);
    }
}

