#ifndef WIN31
#define WIN31
#endif
#include "windows.h"
#include "date.h"

extern char    chSepDate;
extern char    chSepTime;
extern char    sz1159[];
extern char    sz2359[];
extern int     iDate;
extern int     iYearOffset;
extern BOOL    f24Time;
extern BOOL    fLZero;
extern HANDLE  hinstTimeDate;

char * PASCAL Int2Ascii();
char * FAR PASCAL Ascii2Int();
char * PASCAL SkipDateSep();
char * PASCAL GetMonthString();
char * PASCAL GetWeekString();

int  FAR PASCAL ParseTimeString(pdt, pch)
DOSTIME *pdt;
register char *pch;
{
    int h, m;
    char ch;
    BOOL fPM;

    if ((pch = Ascii2Int(pch, &h)) == NULL)
        return(PD_ERRFORMAT);
    if (*pch++ != chSepTime)
        return(PD_ERRFORMAT);
    if ((pch = Ascii2Int(pch, &m)) == NULL)
        return(PD_ERRFORMAT);

    /* Now look for match against AM or PM string */
    fPM = FALSE;
    if (*pch != 0) {
        AnsiUpper((LPSTR)pch);
        /* try AM first */
        if (!StrCmpi(pch, sz1159))
        {
            if (!StrCmpi(pch, sz2359))
                return(PD_ERRFORMAT);
            else
               fPM = TRUE;
        }
    }

    if (!f24Time) {
        if (h > 12)
            return PD_ERRSUBRANGE;

        if (!fPM) {
            /* Convert 12:xx am to 0:xx */
            if (h == 12)
                h = 0;
        } else {
            if (h == 0)
                return(PD_ERRSUBRANGE);
            /* convert 0..11 to 12..23 */
            if (h < 12)
                h += 12;
        }
    }
    if (h >= 24 || m >= 60)
        return(PD_ERRSUBRANGE);
    pdt->hour = h;
    pdt->minutes = m;
    pdt->seconds = 0;
    pdt->hundredths = 0;
    return(0);
}

/* key is null terminated */
int StrCmpi(
    char *str,
    char *key)
{
    char szKey[15];
    char *p;

    lstrcpy(szKey, key);
    AnsiUpper(szKey);
    p = szKey;
    while (*p)
    {
        if (*p++ != *str++)
            return FALSE;
    }
    return TRUE;
}

BOOL FAR PASCAL ParseDateString(pdd, pch)
DOSDATE *pdd;
register char *pch;
{
    int m, d, y;
    register int t;
    int cDays;

    if ((pch = Ascii2Int(pch, &m)) == NULL)
        return(PD_ERRFORMAT);
    if ((pch = SkipDateSep(pch, chSepDate)) == NULL)
        return(PD_ERRFORMAT);
    if ((pch = Ascii2Int(pch, &d)) == NULL)
        return(PD_ERRFORMAT);
    if ((pch = SkipDateSep(pch, chSepDate)) == NULL)
        return(PD_ERRFORMAT);
    if ((pch = Ascii2Int(pch, &y)) == NULL)
        return(PD_ERRFORMAT);

    if (*pch != 0)
        return(PD_ERRFORMAT);

    switch (iDate) {
    case 1:                 /* mdy->dmy */
        t = m; m = d; d = t;
        break;
    case 2:                 /* mdy->ymd */
        t = y; y = m; m = d; d = t;
        break;
    }
    y += iYearOffset;
    /* if y < 100, assume he's specifying the last two digits of 19xx */
    if (y < 100)
        y += 1900;
    pdd->month = m;
    pdd->year  = y;
    pdd->day   = d;

    return(ValidateDosDate(pdd));   /* validate the date */
}

char * PASCAL SkipDateSep(pch, ch)
char *pch;
char ch;
{
    if (*pch == ch || *pch == '-' || *pch == '/')
        return(++pch);
    return(NULL);
}

char * FAR PASCAL Ascii2Int(pch, pw)
register char *pch;
unsigned *pw;
{
    register int ch;
    unsigned n;
    char *pchStart;

    /* skip leading spaces */
    while (*pch == ' ')
        pch++;

    pchStart = pch;
    n = 0;
    while (n < 3000 && !IsDBCSLeadByte(ch = *pch) && ch >= '0' && ch <= '9') {
        n = n * 10 + ch - '0';
        pch++;
    }
    if (pch == pchStart)        /* return NULL if nothing parsed */
        return(NULL);

    /* skip trailing spaces */
    while (*pch == ' ')
        pch++;
    *pw = n;
    return(pch);
}

int FAR PASCAL ValidateDosDate(pdd)
PDOSDATE pdd;
{
    register unsigned d;
    register unsigned y;
    static int cDaysAccum[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    static BYTE rgbDaysMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    /* Make sure this is a valid date:
       - The year must be in the range 1980 through 2099 inclusive.
       - The month must be in the range 1 through 12 inclusive.
       - The day must be in the range 1 through the number of days
         of the specified month (which may need adjustment for leap year).
    */
    /* months are from 1..12 */
    if (pdd->month == 0 || pdd->month > 12)
        return(PD_ERRSUBRANGE);
    y = pdd->year - 1980;
    if (y > 119)
        return(PD_ERRRANGE);

    d = rgbDaysMonth[pdd->month - 1];
    if ((y & (4-1)) == 0 && pdd->month == 2)
        d++;

    if ((unsigned)(pdd->day) > (unsigned)d || (pdd->day == 0))
        return(PD_ERRSUBRANGE);

    /* We have a legal date.  Now calculate day of week and store in pdd->dayofweek */

    /* calc no. days in previous years plus total up to beginning of month */
    d = y * 365 + cDaysAccum[pdd->month - 1];

    /* Add in the days for the preceding leap years. */
    if (y != 0)
        d += 1 + (y - 1) / 4;

    /* if this is a leap year and we're past feb, add in extra day. */
    if ((y & (4-1)) == 0 && pdd->month > 2)
        d++;

    /* add 2 since jan 1 1980 was a tuesday */
    pdd->dayofweek = ((d + pdd->day - 1 + 2) % 7);
    return(0);
}
