/* Time and date stuff                                              */
/* NOTE: Date & time input routines work only if SS == DS */

#include "windows.h"
#include "date.h"

char    chSepDate = '/';        /* Separator character for date string */
char    chSepTime = ':';        /* Separator character for time string */
#ifdef	DBCS					
/*	the suffix may be 8byte plus NULL at max when DBCS [yutakan:07/03/91]
*/
char    sz1159[9] = "AM";       /* Time string suffix for morning hours */
char    sz2359[9] = "PM";       /* Time string suffix for afternoon */
#else
char    sz1159[6] = "AM";       /* Time string suffix for morning hours */
char    sz2359[6] = "PM";       /* Time string suffix for afternoon */
#endif
int     iYearOffset = 0;        /* Japanese year offset */
#ifdef JAPAN
// Japanese standard data format for default
int     iDate = 2;              /* short date format code */
#else
int     iDate = 0;              /* short date format code */
#endif
BOOL    f24Time = FALSE;        /* True if military time, else False */
BOOL    fLZero = FALSE;         /* True iff date values get leading zeros */
HANDLE  hinstTimeDate;
int     cchTimeMax;             /* Size of time string */
int     cchLongDateMax;

char * FAR PASCAL Int2Ascii();
char * PASCAL Ascii2Int();
char * PASCAL SkipSep();

int FAR PASCAL GetTimeString(pdt, pch, format)
DOSTIME *pdt;
register char *pch;
unsigned format;
{
    char *pchSave = pch;
    char *szAMPM;
    int h;

    h = pdt->hour;
    if (!f24Time) {       /* want 12 hour clock */
        if (h >= 12) {     /* PM */
            h -= 12;
            szAMPM = sz2359;
        } else {
            szAMPM = sz1159;
        }
        if (h == 0)
            h = 12;
    }
/* Bug 8872: Suffix permitted on military time.  25 Jun 1991  Clark Cyr */
    else {                /* want 24 hour clock */
        szAMPM = sz2359;
    }

/* Bug 10009: If requested format doesn't match the format specified in
 * win.ini, then we can't know the appropriate suffix, so leave it blank.
 * 18 December 1991          Clark R. Cyr
 */
    if (f24Time != GetProfileInt((LPSTR)"intl", (LPSTR)"iTime", -1))
      {
        szAMPM = NULL;
      }

    pch = Int2Ascii(h, pch, fLZero || (format & GTS_LEADINGZEROS));
    *pch++ = chSepTime;
    pch = Int2Ascii(pdt->minutes, pch, TRUE);
#ifdef DISABLE
    if (format & (GTS_SECONDS | GTS_HUNDREDTHS)) {
        *pch++ = chSepTime;
        pch = Int2Ascii(pdt->seconds, pch, TRUE);
    }
    if (format & GTS_HUNDREDTHS) {
        *pch++ = chSepTime;
        pch = Int2Ascii(pdt->hundredths, pch, TRUE);
    }
#endif
    if (szAMPM) {
        *pch++ = ' ';
        while (*szAMPM != NULL)
            *pch++ = *szAMPM++;
    }
    if ((format & GTS_LEADINGSPACE) && *pchSave == '0')
        *pchSave = ' ';

    *pch = 0;
    return(pch - pchSave);
}

int FAR PASCAL GetDateString(pdd, pch, format)
DOSDATE *pdd;
register char *pch;
unsigned format;
{
    char *pchSave = pch;
    char *szMonth;
    int i1, i2, i3;
    BOOL fLZeroSave;

#ifdef	JAPAN	/* for supporting GDS_LONG for calendar */
	pdd->year = pdd->year - iYearOffset;
	if(format != GDS_LONG)
		pdd->year %= 100;
#else
    pdd->year = (pdd->year - iYearOffset) % 100;
#endif
    i1 = pdd->month;            /* assume mdy */
    i2 = pdd->day;
    i3 = pdd->year;
    if (iDate != 0) {
        i1 = pdd->day;          /* dmy or ymd */
        i2 = pdd->month;
        if (iDate == 2) {  /* ymd */
            i1 = pdd->year;
            i3 = pdd->day;
        }
    }
#ifdef	JAPAN	/* for supporting GDS_LONG for calendar */
        if ((iDate == 2)&&(format == GDS_LONG))
        {
		pch = Int2Ascii(i1/100, pch, fLZero);
		pch = Int2Ascii(i1%100, pch, TRUE);
        }
	else
#endif
    pch = Int2Ascii(i1, pch, fLZero);
    *pch++ = chSepDate;
    pch = Int2Ascii(i2, pch, fLZero);
    *pch++ = chSepDate;
#ifdef	JAPAN	/* for supporting GDS_LONG for calendar */
        if ((iDate != 2)&&(format == GDS_LONG))
        {
		pch = Int2Ascii(i3/100, pch, fLZero);
		pch = Int2Ascii(i3%100, pch, TRUE);
        }
	else
#endif
    pch = Int2Ascii(i3, pch, fLZero);
    *pch = 0;

    return(pch - pchSave);
}

char * FAR PASCAL Int2Ascii(val, pch, fLeadingZeros)
register int val;
register char *pch;
BOOL fLeadingZeros;
{
    int tens;

    if ((tens = val / 10) != 0 || fLeadingZeros) {
        *pch++ = tens + '0';
    }
    *pch++ = (val % 10) + '0';
    return(pch);
}
