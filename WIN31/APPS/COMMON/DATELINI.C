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
extern int     cchTimeMax;
extern int     cchLongDateMax;
extern char    *rgszDayAbbrevs[];

int FAR PASCAL InitLongTimeDate(format)
unsigned format;
{
    int cchT;
    int i;
    char rgch[30];
    int far lstrlen();

    /* Get date/time strings into memory & lock down for all time */
    LockStrings(((unsigned)IDS_DATESTRINGS >> 4) + 0);
    LockStrings(((unsigned)IDS_DATESTRINGS >> 4) + 1);

    /* Now calculate worst case size of long date string */
    /* this is sum of separator strings, plus max of months, plus max of
       weekdays, plus 2 digits, plus 4 digits, plus zero terminator */
    cchLongDateMax = 2 + 4;
    CalcCchDateMax(IDS_MONTHS,     IDS_MONTHS+11);
#ifdef LEPPARD
    for (i = IDS_SEPSTRINGS; i <= IDS_SEPSTRINGS+4; i++) {
        cchLongDateMax += LoadString(hinstTimeDate, i, (LPSTR)rgch, 30);
    }
#else
    cchLongDateMax += 5;    /* room for spaces and commas */
#endif
    CalcCchDateMax(IDS_DAYSOFWEEK, IDS_DAYSOFWEEK+6);

#ifdef JAPAN
    cchLongDateMax += LoadString(hinstTimeDate, IDS_SEPSTRINGS+5, (LPSTR)rgch, 30);
    cchLongDateMax += LoadString(hinstTimeDate, IDS_SEPSTRINGS+6, (LPSTR)rgch, 30);
#endif

    /* Calc max size of time string */
    cchT = 0;
    if (!f24Time) {
        cchT = lstrlen((LPSTR)sz2359);
        cchTimeMax = lstrlen((LPSTR)sz1159);
        if (cchT > cchTimeMax)
            cchTimeMax = cchT;
    }
    cchTimeMax += 6;
}

CalcCchDateMax(idFirst, idLast)
unsigned idFirst;
unsigned idLast;
{
    char rgch[30];
    register int cch, cchT;

    cch = 0;
    while (idFirst <= idLast) {
        cchT = LoadString(hinstTimeDate, idFirst++, (LPSTR)rgch, 30);
        if (cchT > cch)
            cch = cchT;
    }
    cchLongDateMax += cch;
}

LockStrings(id)
unsigned id;
{
    HANDLE h;

    if (h = FindResource(hinstTimeDate, MAKEINTRESOURCE(IDS_DATESTRINGS >> 4), RT_STRING)
            && (h = LoadResource(hinstTimeDate, h))) {
        GlobalLock(h);
    }
}
