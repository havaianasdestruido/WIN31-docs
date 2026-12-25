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

int FAR PASCAL InitTimeDate(hInstance, format)
HANDLE hInstance;
unsigned format;
{
    static char szIntl[] = "intl";
    char rgch[2];

    hinstTimeDate = hInstance;

#ifdef JAPAN
    // set default value as Japanese standard format
    iDate = GetProfileInt((LPSTR)szIntl, (LPSTR)"iDate", 2);
#else
    iDate = GetProfileInt((LPSTR)szIntl, (LPSTR)"iDate", 0);
#endif

    if (format & GTS_24HOUR)
        f24Time = TRUE;
    else if (format & GTS_12HOUR)
        f24Time = FALSE;
    else
#ifdef JAPAN
	// 24hour time format is a nominal in MS-DOS environment
        f24Time = GetProfileInt((LPSTR)szIntl, (LPSTR)"iTime", 1);
#else
        f24Time = GetProfileInt((LPSTR)szIntl, (LPSTR)"iTime", 0);
#endif

    if (format & GTS_LEADINGZEROS)
        fLZero = TRUE;
    else
        fLZero  = GetProfileInt((LPSTR)szIntl, (LPSTR)"iLzero", 0);

    iYearOffset  = GetProfileInt((LPSTR)szIntl, (LPSTR)"iYearOffset", 0);

#ifdef DBCS
    GetProfileString((LPSTR)szIntl, (LPSTR)"s1159", (LPSTR)sz1159,
                           (LPSTR)sz1159, 9);

    GetProfileString((LPSTR)szIntl, (LPSTR)"s2359", (LPSTR)sz2359,
                           (LPSTR)sz2359, 9);
#else
    GetProfileString((LPSTR)szIntl, (LPSTR)"s1159", (LPSTR)sz1159,
                           (LPSTR)sz1159, 6);

    GetProfileString((LPSTR)szIntl, (LPSTR)"s2359", (LPSTR)sz2359,
                           (LPSTR)sz2359, 6);
#endif

    GetProfileString((LPSTR)szIntl, (LPSTR)"sDate", (LPSTR)"/", (LPSTR)rgch, 2);
    chSepDate = rgch[0];

    GetProfileString((LPSTR)szIntl, (LPSTR)"sTime", (LPSTR)":", (LPSTR)rgch, 2);
    chSepTime = rgch[0];
}
