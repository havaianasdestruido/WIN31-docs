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

char * FAR PASCAL Int2Ascii();
char * PASCAL LoadDateString();

#define LDS_DAYOFWEEK   0
#define LDS_MONTH       1
#define LDS_DAY         2
#define LDS_YEAR        3

BYTE mpIFmt[3][4] = {
    { LDS_DAYOFWEEK, LDS_MONTH, LDS_DAY, LDS_YEAR },
    { LDS_DAYOFWEEK, LDS_DAY, LDS_MONTH, LDS_YEAR },
    { LDS_YEAR, LDS_MONTH, LDS_DAY, LDS_DAYOFWEEK }
};

int FAR PASCAL GetLongDateString(pdd, pch, format)
DOSDATE *pdd;
register char *pch;
unsigned format;
{
    register int i;
    char *pchSave = pch;
    char *szMonth;
    int i1, i2, i3;
    int y;

    for (i = 1; i <= 4; i++) {
        switch (mpIFmt[iDate][i - 1]) {
        case LDS_DAYOFWEEK:
            if ((format & GDS_DAYOFWEEK)) {
                if (pdd->dayofweek == 0xff && ValidateDosDate(pdd) < 0)
                    return(0);
                pch = LoadDateString(pch, IDS_DAYSOFWEEK + pdd->dayofweek);
                /* If day of week is at start of string, stick in comma */
                if (i == 1)
                    *pch++ = ',';
                if (i != 4)
                    *pch++ = ' ';
            }
            break;
        case LDS_MONTH:
            pch = LoadDateString(pch, pdd->month - 1 + IDS_MONTHS);
            *pch++ = ' ';
            break;
        case LDS_DAY:
            if (!(format & GDS_NODAY)) {
                pch = Int2Ascii(pdd->day, pch, fLZero);
#ifdef JAPAN
                pch = LoadDateString(pch, IDS_SEPSTRINGS + 6);
#endif
                if (iDate == 0) {
                    *pch++ = ',';
                }
                *pch++ = ' ';
            }
            break;
        case LDS_YEAR:
            y = pdd->year - iYearOffset;
            pch = Int2Ascii(y / 100, pch, TRUE);
            pch = Int2Ascii(y % 100, pch, TRUE);
#ifdef JAPAN
            pch = LoadDateString(pch, IDS_SEPSTRINGS + 5);
#endif
            if (i != 4)
                *pch++ = ' ';
            break;
        }
    }
    *pch = 0;
    return(pch - pchSave);
}

char * PASCAL LoadDateString(pch, id)
register char *pch;
int id;
{
    return(pch + LoadString(hinstTimeDate, id, (LPSTR)pch, 30));
}
