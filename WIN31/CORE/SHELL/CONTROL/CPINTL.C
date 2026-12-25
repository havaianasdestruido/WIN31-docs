/*

cpintl.c
contained in Control Panel

This file holds everything to do with the "International" dialog box in the
Control Panel.

International Scheme --
   This module allows the modification of the International section of
   the WIN.INI file, it allows either to select one among the predefined
   countries or to build a new section. By magic stuff it reacts
   automatically to any number of countries declared in the resource
   file, no compilation is needed to add a new country.

*/


/*****************************************************/
/******************** include files ******************/
/*****************************************************/

#include "control.h"
#include <ver.h>


/*****************************************************/
/******************** defines ************************/
/*****************************************************/

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif

#define DRIVERNAME_LEN   130

#if 1
#define STATIC static
#else
#define STATIC
#endif

/*****************************************************/
/******************** global variables ***************/
/*****************************************************/

/* pointer to this string used by ReadNext()
 * notice it should only point to a local variable
 */
static SPSTR spszCountry;

char szKbd[] = "keyboard";
char szKbdTbls[] = "keyboard.tables";
char szPct02D[] = "%02d";
char szPctD[] = "%d";
char szQuote[] = "\"";
char szDot[] = ".";

INTLSTRUCT Current  = { "", 1, 0, 0, 0, 0, 2, 0, 1, 2, 1,
                        "AM", "PM", "$", ",", ".", "/", ":", ",",
                        "dddd, MMMM dd, yyyy", "M/d/yy",
                        "USA",
                        1, 0, 1, 0
                      };

/* default used if no WIN.INI or no [intl] section inside WIN.INI */
INTLSTRUCT IntlDef  = { "Other Country", 1, 0, 0, 0, 0, 2, 0, 1, 2, 1,
                        "AM", "PM", "$", ",", ".", "/", ":", ",",
                        "dddd, MMMM d, yyyy", "M/d/yy",
                        "USA",
                        1, 0, 1, 0
                      };

/* items definition of International section */
char *pszWinIntl[] = {
   "iCountry",
   "iDate",            /* Date and Time settings use these numbers.  Don't */
   "iTime",            /* change the order without altering cpdate.c       */
   "iTLZero",
   "iCurrency",
   "iCurrDigits",
   "iNegCurr",
   "iLzero",
   "iDigits",
   "iMeasure",
   "s1159",
   "s2359",
   "sCurrency",
   "sThousand",
   "sDecimal",
   "sDate",            /* Date and Time settings use these strings.  Don't */
   "sTime",            /* change the order without altering cpdate.c       */
   "sList",
   "sShortDate",
   "sLongDate",
   "sLanguage",
   "sCountry",
   "iDayLzero",
   "iMonLzero",
   "iCentury"
  };

int nCurCountry;            /* current Country CB selection */
int nCurLang;               /* current Language CB selection */
int nCurKbd;                /* current Keyboard CB selection */
int nConfID;

char *pszCurPat[NUM_CUR_PAT] = {"%s%s", "%s %s"};
char *pszNegCurPat[NUM_NEG_PAT] = {
	"(%s%s)", 	// the positions of these can't change
	"-%s%s", 
	"%s-%s", 
	"%s%s-", 
	"(%s%s)", 
	"-%s%s", 
	"%s-%s", 
	"%s%s-", 
	"-%s %s", 
	"-%s %s", 
	"%s %s-"
};

char *pszSymPlacement[NUM_SYM_PAT] = {
	"%s1", 
	"1%s", 
	"%s 1", 
	"1 %s"
};

WORD wFontHeight;


/*****************************************************/
/******************** external global variables ******/
/*****************************************************/

extern char szIntl[];            /* also used in cpdate.c */
extern char szSETUPINF[];
extern char szCONTROLINF[];
extern char szSetupDir[];
extern char szSharedDir[];


/*****************************************************/
/******************** external functions *************/
/*****************************************************/

BOOL CALLBACK ConflictDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam);
BOOL CALLBACK DateIntlDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam);
BOOL CALLBACK TimeIntlDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam);
BOOL CALLBACK NumIntlDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam);
BOOL CALLBACK CurIntlDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam);


/*****************************************************/
/******************** private functions **************/
/*****************************************************/


/* This helps parse a date string.  It returns the number of bytes
 * in the current token or'ed with a token identifier
 */
STATIC WORD NEAR PASCAL GetLDFToken(LPSTR lpString, LPSTR lpBuf)
{
  char cTest;
  WORD retval, wLength;
  LPSTR lpBase = lpString, lpBufBase;

  /* check the first letter of the token;
   * by default this will be a separator
   */
  switch (cTest = *lpString)
    {
      case 'd':
        retval = LDF_DAY;
        break;

      case 'M':
        retval = LDF_MONTH;
        break;

      case 'y':
        retval = LDF_YEAR;
        break;

      case '\0':
        return(0);
        break;

      case '\'':
        ++lpString;
        /* Fall through */
      default:
        retval = LDF_SEP;
        /* This is a separator; copy to the next unescaped "'" if we started
         * with a "'", otherwise to the next unescaped token marker
         */
        lpBufBase = lpBuf;
        while (1)
          {
            switch (*lpString)
              {
                case 'd':
                case 'M':
                case 'y':
                  if (cTest == '\'')
                      goto DoDefault;
                case '\0':
                  goto EndOfSep;

                case '\'':
                  ++lpString;
                  if (cTest=='\'' && *lpString!='\'')
                      goto EndOfSep;
                  /* Fall through */
                default:
DoDefault:
                  if(IsDBCSLeadByte(*lpString))
                      *lpBuf++ = *lpString++;
                  *lpBuf++ = *lpString++;
              }
          }
EndOfSep:
        if (*(lpBuf=AnsiPrev(lpBufBase, lpBuf)) != ' ')
            ++lpBuf;
        goto OutOfHere;
    }

  /* This is not a separator; see how long the thing is (up to
   * 4 bytes)
   */
  wLength = 0;
  do
    {
      ++wLength;
      *lpBuf++ = *lpString++;
    } while (*lpString==cTest && wLength<4) ;

OutOfHere:
  *lpBuf = '\0';
  return(retval + lpString - lpBase);
}


/* This fills the INTL structure with date information
 */
STATIC void NEAR PASCAL TranslateShortDate(LPINTL lpI)
{
  LDF LongDF;
  WORD wElement;
  short i;

  ParseLDF(lpI->sShortDate, &LongDF);
  lpI->iDate = ((LongDF.Order[0] & 0xF0) - LDF_MONTH) >> 4;

  for (i = 0; i < 3; i++)
    {
      wElement = LongDF.Order[i];
      switch (wElement & 0xF0)
        {
          case LDF_MONTH:
            lpI->iMonLzero = (wElement & 0x0F) - 1;
            break;

          case LDF_DAY:
            lpI->iDayLzero = (wElement & 0x0F) - 1;
            break;

          case LDF_YEAR:
            lpI->iCentury = (wElement & 0x0F) - 2;
            break;

          default:
            break;
        }
    }
}


/* This routine sets the time sample into the appropriate
 * static text item of the dialog
 */
STATIC void NEAR PASCAL SetTimeSamples(HWND hDlg, LPINTL lpI)
{
  LPSTR lpszAMPM;
  char szSample[20];

  GetTime();
  lpszAMPM = (wDateTime[HOUR] < 12) ? lpI->s1159 : lpI->s2359;
  if (!lpI->iTime)
      if (!(wDateTime[HOUR] %= 12))
          wDateTime[HOUR] = 12;

  wsprintf(szSample, lpI->iTLZero ? "%02d%s%02d%s%02d %s" : "%d%s%02d%s%02d %s",
        wDateTime[HOUR], (LPSTR)lpI->sTime, wDateTime[MINUTE],
        (LPSTR)lpI->sTime, wDateTime[SECOND], (LPSTR)lpszAMPM);
  SetDlgItemText(hDlg, INTL_TIMESAMPLE, szSample);
}


/* This routine sets the number sample into the appropriate
 * static text item of the dialog
 */
STATIC void NEAR PASCAL SetNumSamples(HWND hDlg, LPINTL lpI)
{
  char szSample[20];
  LPSTR lpsz;
  char ch;
  short i;

  /* Make the initial "1,234." */
  wsprintf(szSample, "1%s234%s", (LPSTR)(lpI->sThousand), (LPSTR)(lpI->sDecimal));
  lpsz = szSample + lstrlen(szSample);

  /* Add on the number of digits; 6 is the maximum */
  i = (lpI->iDigits < 6) ? lpI->iDigits : 6;
  ch = (char) ('0' + i);
  for ( ; i; i--)
      *lpsz++ = ch;
  *lpsz = '\0';

  SetDlgItemText(hDlg, INTL_NUMSAMPLE, szSample);
}


/* Format the date strings and put them in the dialog
 */
STATIC void NEAR PASCAL SetDateSamples(HWND hDlg, LPINTL lpI)
{
  char szDate[80];
  char szDay[3], szMonth[16], szYear[5], szDayName[16];
  LPSTR lpFirst, lpSecond, lpThird;
  LDF LongDF;
  short i, j;
  WORD wKey, wOffset;

  /* Get the three date strings: month, day, year
   */
  GetDate();
  i = wDateTime[YEAR];
  if (!(lpI->iCentury))
      i %= 100;
  itoa(i, szYear);
  wsprintf(szMonth, lpI->iMonLzero ? szPct02D : szPctD, wDateTime[MONTH]);
  wsprintf(szDay, lpI->iDayLzero ? szPct02D : szPctD, wDateTime[DAY]);

  /* Determine the order of the strings,
   * and print them to szDate
   */
  if (lpI->iDate == 2)
    {
      lpFirst = szYear;
      lpSecond = szMonth;
      lpThird = szDay;
    }
  else
    {
      lpThird = szYear;
      if (lpI->iDate == 1)
        {
          lpFirst = szDay;
          lpSecond = szMonth;
        }
      else
        {
          lpFirst = szMonth;
          lpSecond = szDay;
        }
    }
  wsprintf(szDate, "%s%s%s%s%s", (LPSTR)lpFirst, (LPSTR)(lpI->sDateSep),
        (LPSTR)lpSecond, (LPSTR)(lpI->sDateSep), (LPSTR)lpThird);
  SetDlgItemText(hDlg, INTL_DATESAMPLE, szDate);

  /* Parse the long date string
   * and get the day of week string
   */
  ParseLDF(lpI->sLongDate, &LongDF);
  if (LongDF.Leadin)
    {
      LoadString(hInst,
           DAYSOFWK + wDateTime[WEEKDAY] + ((LongDF.Leadin & 0x0F) - 4 ? 7 : 0),
           szDayName, sizeof(szDayName));
    }
  else
      szDayName[0] = '\0';

  /* Get the month, day, year strings
   */
  for (i = 2; i >= 0; i--)
    {
      wKey = LongDF.Order[i];
      switch (wKey & 0xF0)
        {
          case LDF_DAY:
            wsprintf(szDay, (wKey&0x0f)==2 ? szPct02D : szPctD, wDateTime[DAY]);
            break;

          case LDF_MONTH:
            wOffset = 0;
            switch (wKey & 0x0F)
              {
                case 3:
                  wOffset = 12;
                case 4:
                  LoadString(hInst, MON_OF_YR - 1 + wDateTime[MONTH] + wOffset,
                          szMonth, sizeof(szMonth));
                  break;

                default:
                  wsprintf(szMonth, (wKey&0x0f)==2 ? szPct02D : szPctD,
                        wDateTime[MONTH]);
                  break;
              }
            break;

          case LDF_YEAR:
            j = wDateTime[YEAR];
            if ((wKey & 0x0F) == 2)
                j %= 100;
            itoa(j, (LPSTR) szYear);
            break;
        }
    }

  /* Determine the order of the date strings
   * program management has decided that only these three
   * formats will be allowed
   */
  switch (wKey & 0xF0)
    {
      case LDF_DAY:
        lpFirst = szDay;
        lpSecond = szMonth;
        lpThird = szYear;
        break;

      case LDF_YEAR:
        lpFirst = szYear;
        lpSecond = szMonth;
        lpThird = szDay;
        break;

      case LDF_MONTH:
      default:
        lpFirst = szMonth;
        lpSecond = szDay;
        lpThird = szYear;
        break;
    }

  /* Put the string into the dialog
   */
  wsprintf(szDate, "%s%s %s%s %s%s %s", (LPSTR)szDayName,
        (LPSTR)(LongDF.LeadinSep), (LPSTR)lpFirst, (LPSTR)(LongDF.Sep[0]),
        (LPSTR)lpSecond, (LPSTR)(LongDF.Sep[1]), (LPSTR)lpThird);
  SetDlgItemText(hDlg, INTL_DATESAMPLE2, szDate);
}


/* This prints to pDst, swapping pFirst and pSecond
 * if necessary
 */
void NEAR PASCAL PrtSwitch(LPSTR pDst, LPSTR pFmt, LPSTR pFirst, LPSTR pSecond, BOOL bSwitch)
{			
   if(bSwitch)
     {
       LPSTR lpTemp;
 
       lpTemp = pFirst;
       pFirst = pSecond;
       pSecond = lpTemp;
     }
  wsprintf(pDst, pFmt, (LPSTR)pFirst, (LPSTR)pSecond);
}


/* This puts the currency samples into the dialog box
 */
STATIC void NEAR PASCAL SetCurSamples(HWND hDlg, LPINTL lpI)
{
  char szTemp[30];
  char szFunds[20];
  char ch;
  LPSTR lpsz;
  short i;
  BOOL bSwitch;

  /* Make up a string with "1.n...n" (n is number of decimals)
   * to be printed later
   */
  wsprintf(szFunds, "1%s", (LPSTR)(lpI->sDecimal));
  lpsz = szFunds + lstrlen(szFunds);
  ch = (char) ('0' + lpI->iCurDec);
  for (i = lpI->iCurDec; i; i--)
      *lpsz++ = ch;
  *lpsz = '\0';

  /* Create the two strings and put them into the dialog
   */
  PrtSwitch(szTemp, pszCurPat[lpI->iCurFmt / 2], lpI->sCurrency, szFunds, lpI->iCurFmt & 1);

  SetDlgItemText(hDlg, INTL_CURSAMPLE, szTemp);

  bSwitch = (lpI->iNegCur < 4) || (lpI->iNegCur == 9);

  PrtSwitch(szTemp, pszNegCurPat[lpI->iNegCur], szFunds, lpI->sCurrency, bSwitch);

  SetDlgItemText(hDlg, INTL_NEGSAMPLE, szTemp);
}


/* This routine reads the next string from spszCountry and put the result into
 * string pointed by lpStr. It also tries to convert the string into integer.
 * Delimiter is ",", "!" means empty string, leading spaces are filtered
 * except if there is no other character (in this case the result is a
 * simple space). The routine doesn't check the validity of szCountry
 * (items number or value).
 */
STATIC short NEAR PASCAL ReadNext(LPSTR lpStr)
{
  LPSTR lpszBase;
  BOOL  SpaceCharOnly = FALSE;
  short iValue = 0;

  if (*spszCountry == ' ')          /* check 1rst char = space */
    {
      SpaceCharOnly = TRUE;            /* if yes reverse flag */
      while (*spszCountry == ' ')    /* and filter extra spaces */
          spszCountry = AnsiNext(spszCountry);
    }
  else if (*spszCountry == '"')          /* if 1rst char = '"' then */
      spszCountry = AnsiNext(spszCountry);

  lpszBase = spszCountry;
  while (*spszCountry!='"' && *spszCountry!='!' && *spszCountry!='\0')
    {
      SpaceCharOnly = FALSE;            /* being here means there is at least
                                           a no space char. */
      spszCountry = AnsiNext(spszCountry);
    }
  StrCpyN(lpStr, lpszBase, (LPSTR)spszCountry - lpszBase);

#ifndef DBCS
  if (*spszCountry)
#endif
      spszCountry = AnsiNext(spszCountry);

  if (SpaceCharOnly)
    {
      *(lpStr)   = ' ' ;                 /* create a one space string */
      *(lpStr+1) = '\0';                 /* and end the string */
    }

  while (*lpStr>='0' && *lpStr<='9')
      iValue = 10 * iValue + *(lpStr++) - '0';
  return(iValue);
}


/* This routine loads the International section of WIN.INI
 * into the structure "Current". If items are missing U.S. values
 * are used.
 */
STATIC void NEAR PASCAL LoadIntlWin(void)
{
  int item;

  item = 0;
  Current.iCountry = GetProfileInt(szIntl, pszWinIntl[item++],IntlDef.iCountry);
  Current.iDate = GetProfileInt(szIntl, pszWinIntl[item++], IntlDef.iDate);
  Current.iTime = GetProfileInt(szIntl, pszWinIntl[item++], IntlDef.iTime);
  Current.iTLZero = GetProfileInt(szIntl, pszWinIntl[item++], IntlDef.iTLZero);
  Current.iCurFmt = GetProfileInt(szIntl, pszWinIntl[item++], IntlDef.iCurFmt);
  Current.iCurDec = GetProfileInt(szIntl, pszWinIntl[item++], IntlDef.iCurDec);
  Current.iNegCur = GetProfileInt(szIntl, pszWinIntl[item++], IntlDef.iNegCur);
  Current.iLzero = GetProfileInt(szIntl, pszWinIntl[item++], IntlDef.iLzero);
  Current.iDigits = GetProfileInt(szIntl, pszWinIntl[item++], IntlDef.iDigits);
  if ((Current.iMeasure=GetProfileInt(szIntl, pszWinIntl[item++],
        IntlDef.iMeasure)) > 1)
      Current.iMeasure = 0;

  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.s1159,
        Current.s1159, sizeof(Current.s1159));
  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.s2359,
        Current.s2359, sizeof(Current.s2359));
  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.sCurrency,
        Current.sCurrency, sizeof(Current.sCurrency));
  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.sThousand,
        Current.sThousand, sizeof(Current.sThousand));
  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.sDecimal,
        Current.sDecimal, sizeof(Current.sDecimal));
  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.sDateSep,
        Current.sDateSep, sizeof(Current.sDateSep));
  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.sTime,
        Current.sTime, sizeof(Current.sTime));
  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.sList,
        Current.sList, sizeof(Current.sList));
  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.sShortDate,
        Current.sShortDate, sizeof(Current.sShortDate));
  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.sLongDate,
        Current.sLongDate, sizeof(Current.sLongDate));
  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.sLanguage,
        Current.sLanguage, sizeof(Current.sLanguage));
  GetProfileString(szIntl, pszWinIntl[item++], IntlDef.sCountry,
        Current.sCountry, sizeof(Current.sCountry));
  TranslateShortDate(&Current);
}


/* This does a total reset of all the samples in the dialog
 */
STATIC void NEAR PASCAL FillIntlDlg(HWND hDlg, LPINTL lpIntl)
{
  SetDlgItemText(hDlg, INTL_LISTSEP, lpIntl->sList);
  SendDlgItemMessage(hDlg, INTL_MEASUREMENT, CB_SETCURSEL, lpIntl->iMeasure,0L);
  SetDateSamples(hDlg, lpIntl);
  SetTimeSamples(hDlg, lpIntl);
  SetNumSamples(hDlg, lpIntl);
  SetCurSamples(hDlg, lpIntl);
}


/* This initializes all of the international dialog controls
 */
STATIC BOOL NEAR PASCAL InitIntlDlg(HWND hDlg)
{
  int nLen;
  int    count;              /* iterative */
  HANDLE hLBDBase, hLBName, hTemp;
  char   szLBEntry[128];
  int nCountry;             /* number of countries available in setup.inf */
  PSTR pszTemp;

  if ((pszTemp=OFFSET(BackslashTerm(szSharedDir)))-szSharedDir > 3)
      *(pszTemp-1) = '\0';
  SetCurrentDirectory(szSharedDir);

  LoadString(hInst, PRN + 13, szSetupDir, PATHMAX);
  LoadString(hInst, PRN + 13, szDirOfSrc, PATHMAX);

  /* load Window International section into structure "Current"
   */
  LoadIntlWin();


  /* The country section is now in control.inf, so adjust
   * szSetupInfPath, get the country section, and adjust it back
   */
  ChangeFilePart(szSetupInfPath, szCONTROLINF);
  hLBName = GetDlgItem(hDlg, INTL_COUNTRY);
  hLBDBase = GetDlgItem(hDlg, INTL_COUNTRY_DBASE);
  nCountry = ReadSetupInfIntoLBs(hLBName, hLBDBase, CB_INSERTSTRING, "country", NameFromInf);
  ChangeFilePart(szSetupInfPath, szSETUPINF);
  if (!nCountry)
      goto Error1;

  /* Find the currently selected country by searching for
   * Current.sCountry in the listbox
   */
  count = -1;
  nLen = lstrlen(Current.sCountry);
  while (1)
    {
      if((nCurCountry=(short)SendMessage(hLBName, CB_FINDSTRING, count,
            (DWORD)(LPSTR)Current.sCountry)) <= count)
        {
          nCurCountry = nCountry - 1;
          break;
        }
      if((short)SendMessage(hLBName, CB_GETLBTEXTLEN, nCurCountry, 0L) == nLen)
          break;
      count = nCurCountry;
    }
  SendMessage(hLBName, CB_SETCURSEL, nCurCountry, 0L);


  /* Get the language section
   */
  hLBName = GetDlgItem(hDlg, INTL_LANGUAGE);
  hLBDBase = GetDlgItem(hDlg, INTL_LANGUAGE_DBASE);

  if (!ReadSetupInfIntoLBs(hLBName, hLBDBase, CB_INSERTSTRING, "language", NameFromInf))
      goto Error1;

  /* Get Language from system.ini; if none, select default
   * 
   */
  if (nLen=GetPrivateProfileString("boot.description", "language.dll", MYNUL,
        szLBEntry, sizeof(szLBEntry), pszSystemIniPath))
    {
      count = -1;
      while (1)
        {
          if((nCurLang=(short)SendMessage(hLBName, CB_FINDSTRING, count,
                (DWORD)(LPSTR)szLBEntry)) <= count)
              goto LangDLLFailure;
          if((short)SendMessage(hLBName, CB_GETLBTEXTLEN, nCurLang, 0L) == nLen)
              break;
          count = nCurCountry;
        }
    }
  else
    {
LangDLLFailure:
      LoadString(hInst, KBD+1, szLBEntry, sizeof(szLBEntry));
      if ((nCurLang=(short)SendMessage(hLBDBase, LB_FINDSTRING, -1,
            (DWORD)(LPSTR)szLBEntry)) < 0)
          nCurLang = 0;
    }
  SendMessage(hLBName, CB_SETCURSEL, nCurLang, 0L);


  /* Get the keyboard section
   */
  hLBName = GetDlgItem(hDlg, INTL_KEYBOARD);
  hLBDBase = GetDlgItem(hDlg, INTL_KEYBOARD_DBASE);
  if (!(count=ReadSetupInfIntoLBs(hLBName, hLBDBase, CB_INSERTSTRING, szKbdTbls, NameFromInf)))
      goto Error1;

  /* The Olivetti keyboard, type 2, requires the usadll.  If the keyboard
   * type is indeed type 2, remove the nodll listbox entry; otherwise,
   * remove the usadll entry.  15 January 1990   Clark R. Cyr
   */
  if (GetPrivateProfileInt(szKbd, "type", 1, pszSystemIniPath) == 2)
      pszTemp = "nodll";
  else
      pszTemp = "usadll";
  if ((nCurKbd=(short)SendMessage(hLBDBase, LB_FINDSTRING, -1,
        (DWORD)(LPSTR)pszTemp)) >= 0)
    {
      SendMessage(hLBName, CB_DELETESTRING, nCurKbd, 0L);
      SendMessage(hLBDBase, LB_DELETESTRING, nCurKbd, 0L);
      --count;
    }
  
  /* Get keyboard.dll from system.ini; if it isn't there, or
   * not in my list, use the default dll
   */
  if (GetPrivateProfileString(szKbd, "keyboard.dll", MYNUL,
        szLBEntry, sizeof(szLBEntry), pszSystemIniPath) &&
        (hTemp=FindRHSInf(szKbdTbls, szLBEntry)))
    {
      lstrcpy(szLBEntry, LocalLock(hTemp));
      LocalUnlock(hTemp);
      LocalFree(hTemp);

      if ((nCurKbd=(short)SendMessage(hLBDBase, LB_FINDSTRING, -1,
            (DWORD)(LPSTR)szLBEntry)) < 0)
          goto CannotFindKbdDll;
    }
  else
    {
CannotFindKbdDll:
      LoadString(hInst, KBD + 2, szLBEntry, sizeof(szLBEntry));
      if ((nCurKbd=(short)SendMessage(hLBDBase, LB_FINDSTRING, -1,
            (DWORD)(LPSTR)szLBEntry)) < 0)
          nCurKbd = 0;
    }
  SendMessage(hLBName, CB_SETCURSEL, nCurKbd, 0L);
  

  /* Set up measurement systems (English and Metric)
   */
  for (count=0; count < MEASUREMENTSYSTEMS; count++)
    {
      LoadString(hInst, count + MEASUREMENTSYS, szLBEntry, sizeof(szLBEntry));
      SendDlgItemMessage(hDlg, INTL_MEASUREMENT, CB_ADDSTRING, NULL,
            (LONG)(LPSTR)szLBEntry);
    }

/* now fill the dialog box */
  FillIntlDlg(hDlg, &Current);
  SendDlgItemMessage(hDlg, INTL_LISTSEP, EM_LIMITTEXT, 1, 0L);
  return(TRUE);            /* made it past error exits */

Error1:
  MyMessageBox(hDlg, INTL + 8, INITS + 1, MB_OK | MB_ICONINFORMATION);
  return(FALSE);
}


/* this routine reads the spszCountry string, which contains
 * the current country string read from the inf file,
 * and builds an INTLSTRUCT pointed by lpIntl.
 */
STATIC void NEAR PASCAL DecodeCountryString(LPINTL lpIntl)
{
  char szwork[20];

  ReadNext(lpIntl->sCountry);
  if(*(spszCountry=(SPSTR)OFFSET(strscan(spszCountry, szQuote))))
      ++spszCountry;
  lpIntl->iCountry = ReadNext(szwork);
  lpIntl->iDate    = ReadNext(szwork);
  lpIntl->iCurFmt  = ReadNext(szwork);
  lpIntl->iDigits  = ReadNext(szwork);
  lpIntl->iTime    = ReadNext(szwork);
  lpIntl->iLzero   = ReadNext(szwork);
  lpIntl->iMeasure = ReadNext(szwork);
  lpIntl->iCurDec  = ReadNext(szwork);
  lpIntl->iNegCur  = ReadNext(szwork);
  lpIntl->iTLZero  = ReadNext(szwork);
  ReadNext(lpIntl->s1159);
  ReadNext(lpIntl->s2359);
  ReadNext(lpIntl->sCurrency);
  ReadNext(lpIntl->sThousand);
  ReadNext(lpIntl->sDecimal);
  ReadNext(lpIntl->sDateSep);
  ReadNext(lpIntl->sTime);
  ReadNext(lpIntl->sList);
  ReadNext(lpIntl->sShortDate);
  ReadNext(lpIntl->sLongDate);
  ReadNext(lpIntl->sLanguage);
}


/* This gets the new country information and updates the dialog
 */
STATIC void NEAR PASCAL ChangeCountry(HWND hDlg)
{
  short nNation;
  char szCountry[256];

  /* First check if this is the current country, and if we have enough room
   * in the buffer for the string (all reasonable strings will be OK)
   * Notice that LB_ERR >= any WORD
   */
  if((nNation=(short)SendDlgItemMessage(hDlg, INTL_COUNTRY, CB_GETCURSEL, 0,0L))
        == nCurCountry ||
	(WORD)SendDlgItemMessage(hDlg, INTL_COUNTRY_DBASE, LB_GETTEXTLEN,
	nNation, 0L) >= (WORD)sizeof(szCountry))
      return;

  SendDlgItemMessage(hDlg, INTL_COUNTRY_DBASE, LB_GETTEXT, nCurCountry=nNation,
	(DWORD)(LPSTR)(spszCountry=szCountry));
  DecodeCountryString(&Current);
  TranslateShortDate(&Current);
  FillIntlDlg(hDlg, &Current);
}


int FAR PASCAL AddDriver(HWND hDlg, WORD wMsg, int i, LPSTR FAR *pszFiles, LPSTR lpszDir)
{
  /* Check whether driver exists on disk.  If so, ask the user whether
   * they want to replace the driver.  Added by C. Stevens, Nov. 90
   */
  if (wMsg == IF_ALREADY_INSTALLED)
    {
      nConfID = INTL + 5;
      switch (DoDialogBoxParam(DLG_CONFLICT, hDlg, ConflictDlg,
	    IDH_DLG_CONFLICT, 0L))
        {
          case IDNO:
            return (1);

	  case IDYES:
	    return (0);

          default:
	    /* CANCEL or NOMEM (user already warned) */
            return (-1);
        }
    }
}


/* This changes the system and ini files to reflect the new choice
 * for language or keyboard driver
 */
STATIC BOOL NEAR ChangeDriver(HWND hDlg, short nID)
{
  char szDriverName[DRIVERNAME_LEN];
  char szTemp[PATHMAX];
  LPSTR pszDName;
  char szSection[20];                   /* holder for system.ini section */
  char szDriver[20];                 /* holder for system.ini LHS entry */
  short nOriginal, nCurrent, nDBase;
  HWND hCB, hLB;

  /* Determine what we are talking about, and get the two windows
   */
  if (nID == INTL_LANGUAGE)
    {
      nOriginal = nCurLang;
      nDBase = INTL_LANGUAGE_DBASE;
    }
  else
    {
      nOriginal = nCurKbd;
      nDBase = INTL_KEYBOARD_DBASE;
    }
  hCB = GetDlgItem(hDlg, nID);
  hLB = GetDlgItem(hDlg, nDBase);

  /* Get the current data string
   */
  if ((nCurrent=(short)SendMessage(hCB, CB_GETCURSEL, NULL, 0L)) == nOriginal)
      return(TRUE);
  SendMessage(hLB, LB_GETTEXT, nCurrent, (DWORD)(LPSTR)(pszDName=szDriverName));

  if (StrChr(szDriverName, ':'))
    {
      if (InstallFiles(hDlg, &pszDName, 1, AddDriver, IFF_CHECKINI) & 0x03L)
	{
	  SetFocus(hCB);
	  return(FALSE);
	}
      GetDiskAndFile(szDriverName, &nDisk, szDrv, PATHMAX);
    }
  else
    {
      *szDrv = '\0';
      lstrcpy(Current.sLanguage, IntlDef.sLanguage);
    }

  /* Load the strings "boot", "Lang Driver" from the resources
   * and update system.ini
   * BUG: note that we update the language section of system.ini
   * before knowing if the keyboard section may be updated, so a
   * "Cancel" will not cancel the language changes
   */
  if (nID == INTL_LANGUAGE)
    {
      if (SystemParametersInfo(SPI_LANGDRIVER, 0, (LPSTR)szDrv, TRUE))
	{
	  SendMessage(hCB, CB_GETLBTEXT, nCurrent, (LONG)(LPSTR)szTemp);
	  LoadString(hInst, UTILS + 7, szSection, sizeof(szSection));
	  LoadString(hInst, UTILS + 4, szDriver, sizeof(szDriver));
	  WritePrivateProfileString(szSection, szDriver, szTemp,
		pszSystemIniPath);
	}
      else
	{
	  SetFocus(hCB);
	  return(FALSE);
	}
    }
  else
    {
      HANDLE hKeyboardModule;
      WORD (FAR PASCAL *lpfnNewTable)(VOID);
      char szCurDir[PATHMAX];
      WORD wCur, wDst;

      LoadString(hInst, UTILS + 5, szSection, sizeof(szSection));
      LoadString(hInst, UTILS + 6, szDriver, sizeof(szDriver));
      GetPrivateProfileString(szSection, szDriver, szNull, szTemp,
	    sizeof(szTemp), pszSystemIniPath);
      WritePrivateProfileString(szSection, szDriver, szDrv, pszSystemIniPath);

      /* Immediately use the new keyboard driver
       */
      hKeyboardModule = GetModuleHandle(szKbd);

      lpfnNewTable = (FARPROC)GetProcAddress(hKeyboardModule, "NewTable");

      if (lpfnNewTable)
	{
	  (*lpfnNewTable)();

	  /* If the module was not loaded, then go back to the previous
	   * keyboard driver
	   */
	  wCur = sizeof(szCurDir);
	  wDst = 0;
	  if (*szDrv && !(VerFindFile(0, szDrv, NULL, szSharedDir,
		szCurDir, &wCur, NULL, &wDst)&VFF_FILEINUSE))
	    {
	      WritePrivateProfileString(szSection, szDriver, szTemp,
		    pszSystemIniPath);
	      (*lpfnNewTable)();

	      SetFocus(hCB);
	      return(FALSE);
	    }
	}
    }

  return(TRUE);
}


/* Checks if string pointed by pStr is empty, then fills it with a ""
 * string or if string is filled only by space, fills with a " " string.
 */
STATIC void NEAR PASCAL CheckEmptyString(LPSTR lpStr)
{
  int Size;
  LPSTR lpString;

  if (!(*lpStr))
      lstrcpy(lpStr, "\"\"");       /* pointed strings contains "" */
  else
    {
      for (lpString=lpStr, Size=lstrlen(lpStr); Size>0;
            --Size, lpString=AnsiNext(lpString))
        {
          if (*lpString != ' ')
              return;
        }
      lstrcpy(lpStr, "\" \"");  /* pointed strings contains " " */
    }
}


/* This routine updates the international section of WIN.INI.  If
 * there are any problems with WriteProfileString(), an error
 * message is given to the user.
 */
STATIC BOOL NEAR PASCAL WriteIntlWin(HWND hDlg)
{
  int      item;        /* iterative */
  char  szCountry[128];   /* needed for strings storage */
  char  sziCountry[6];
  char  sziDate[2];
  char  sziTime[2];
  char  sziTLZero[2];
  char  sziCurFmt[2];
  char  sziCurDec[3];
  char  sziNegCur[3];
  char  sziLzero[2];
  char  sziDigits[2];
  char  sziMeasure[2];

  /* get country code
   */
  item = (short)SendDlgItemMessage(hDlg, INTL_COUNTRY, CB_GETCURSEL, 0, 0L);
  if (item != CB_ERR)
    {
      SendDlgItemMessage(hDlg, INTL_COUNTRY, CB_GETLBTEXT, item,
            (LONG)(LPSTR)szCountry);
    }
  else
    {
      lstrcpy(szCountry, IntlDef.sCountry);
    }

  /* Change the language and keyboard drivers
   */
  if (!ChangeDriver(hDlg, INTL_LANGUAGE) || !ChangeDriver(hDlg, INTL_KEYBOARD))
      return(FALSE);

  /* Make all of these strings from ints, and then
   * blast everything into win.ini.
   */
  HourGlass (TRUE);
  itoa(Current.iCountry, sziCountry);
  itoa(Current.iDate, sziDate);
  itoa(Current.iTime, sziTime);
  itoa(Current.iTLZero, sziTLZero);
  itoa(Current.iCurFmt, sziCurFmt);
  itoa(Current.iCurDec, sziCurDec);
  itoa(Current.iNegCur, sziNegCur);
  itoa(Current.iLzero, sziLzero);
  itoa(Current.iDigits, sziDigits);

  item = (short)SendDlgItemMessage(hDlg, INTL_MEASUREMENT, CB_GETCURSEL, 0, 0L);
  itoa(item, sziMeasure);

  item = 0;
  WriteProfileString(szIntl, pszWinIntl[item++], sziCountry);
  WriteProfileString(szIntl, pszWinIntl[item++], sziDate);
  WriteProfileString(szIntl, pszWinIntl[item++], sziTime);
  WriteProfileString(szIntl, pszWinIntl[item++], sziTLZero);
  WriteProfileString(szIntl, pszWinIntl[item++], sziCurFmt);
  WriteProfileString(szIntl, pszWinIntl[item++], sziCurDec);
  WriteProfileString(szIntl, pszWinIntl[item++], sziNegCur);
  WriteProfileString(szIntl, pszWinIntl[item++], sziLzero);
  WriteProfileString(szIntl, pszWinIntl[item++], sziDigits);
  WriteProfileString(szIntl, pszWinIntl[item++], sziMeasure);
  WriteProfileString(szIntl, pszWinIntl[item++], Current.s1159);
  WriteProfileString(szIntl, pszWinIntl[item++], Current.s2359);
  WriteProfileString(szIntl, pszWinIntl[item++], Current.sCurrency);

  CheckEmptyString(Current.sThousand);
  WriteProfileString(szIntl, pszWinIntl[item++], Current.sThousand);
  CheckEmptyString(Current.sDecimal);
  WriteProfileString(szIntl, pszWinIntl[item++], Current.sDecimal);
  CheckEmptyString(Current.sDateSep);
  WriteProfileString(szIntl, pszWinIntl[item++], Current.sDateSep);
  CheckEmptyString(Current.sTime);
  WriteProfileString(szIntl, pszWinIntl[item++], Current.sTime);

  GetDlgItemText(hDlg, INTL_LISTSEP, Current.sList, 3);
  CheckEmptyString(Current.sList);
  WriteProfileString(szIntl, pszWinIntl[item++], Current.sList);

  WriteProfileString(szIntl, pszWinIntl[item++], Current.sShortDate);
  WriteProfileString(szIntl, pszWinIntl[item++], Current.sLongDate);

  // WriteProfileString(szIntl, pszWinIntl[item++], Current.sLanguage);
  SendDlgItemMessage(hDlg, INTL_LANGUAGE_DBASE, LB_GETTEXT,
	(WORD)SendDlgItemMessage(hDlg, INTL_LANGUAGE, CB_GETCURSEL, NULL, 0L),
	(LONG)(LPSTR)szCountry);
  /* We know that our inf parsing code strips off leading blanks, and the
   * language code is exactly 3 chars
   */
  szCountry[3] = '\0';
  WriteProfileString(szIntl, pszWinIntl[item++], szCountry);

  WriteProfileString(szIntl, pszWinIntl[item++], Current.sCountry);
  HourGlass (FALSE);

  /* broadcast */
  SendWinIniChange(WININIINTL);
  return(TRUE);       /* everything OK */
}


/* Handle any button pushing or listbox changes in the intl dialog
 */
STATIC void NEAR PASCAL IntlDlgCommand(HWND hDlg, int id, HWND hWndCtl, int codeCtl)
{
  BOOL  bOK;

  switch (id)
    {
      case IDOK:
        HourGlass(TRUE);
        bOK = WriteIntlWin(hDlg);             /* update WIN.INI */
        HourGlass(FALSE);

        if (!bOK)
            break;
        /* fall through */
      case IDCANCEL:
        wFontHeight = 0;            /* Clear out global variable */
        EndDialog(hDlg, NULL);       /* end this party (was OK) */
        break;

      case INTL_COUNTRY:
        if (codeCtl == CBN_SELCHANGE)
            ChangeCountry(hDlg);
        break;

      case INTL_DATECHANGE:
      case INTL_DATECHANGE2:
      case INTL_DATEACCEL:
        DoDialogBoxParam(DLG_INTLDATE, hDlg, DateIntlDlg, IDH_DLG_INTLDATE, 0L);
        SetDateSamples(hDlg, &Current);
        break;

      case INTL_TIMECHANGE:
      case INTL_TIMECHANGE2:
      case INTL_TIMEACCEL:
        DoDialogBoxParam(DLG_INTLTIME, hDlg, TimeIntlDlg, IDH_DLG_INTLTIME, 0L);
        SetTimeSamples(hDlg, &Current);
        break;

      case INTL_NUMCHANGE:
      case INTL_NUMCHANGE2:
      case INTL_NUMACCEL:
        DoDialogBoxParam(DLG_INTLNUM, hDlg, NumIntlDlg, IDH_DLG_INTLNUM, 0L);
        SetNumSamples(hDlg, &Current);
        break;

      case INTL_CURCHANGE:
      case INTL_CURCHANGE2:
      case INTL_CURACCEL:
        DoDialogBoxParam(DLG_INTLCUR, hDlg, CurIntlDlg, IDH_DLG_INTLCUR, 0L);
        SetCurSamples(hDlg, &Current);
        break;

      case INTL_LANGUAGE:
      case INTL_KEYBOARD:
      default:
        break;
   }
}


/*****************************************************/
/******************** public functions ***************/
/*****************************************************/

/* This takes a pointer to a string, finds the first
 * piece of the string surrounded by quotation marks,
 * and copies it to another string.
 * 
 * return: length of the copied string
 */
WORD FAR PASCAL NameFromInf(LPSTR lpszName, LPSTR lpszInf)
{
  LPSTR lpszBase;
  WORD size;

  *lpszName = 0;

  if(!(lpszBase=StrChr(lpszInf, '"')))
      return 0;

  if(!(lpszInf=StrChr(++lpszBase, '"')))
      return 0;

  size = lpszInf - lpszBase;
  StrCpyN(lpszName, lpszBase, size);
  return size;
}


/* This routine parses the date format string into the pLDF structure
 */
void FAR PASCAL ParseLDF(LPSTR lpszLDate, LPLDF lpLDF)
{
  short i;
  WORD wLen;
  char szBuf[128];

  /* Check for a leading day and separator
   * (like "Mon, 26 June")
   */
  wLen = GetLDFToken(lpszLDate, szBuf);
  if (((wLen & 0xF0) == LDF_DAY) && ((wLen & 0x0F) > 2))
    {
      lpLDF->Leadin = wLen;
      wLen = GetLDFToken(lpszLDate += (wLen & 0x0F), szBuf);
    }
  else
      lpLDF->Leadin = 0;

  if ((wLen & 0xF0) >= LDF_SEP)
    {
      StrCpyN(lpLDF->LeadinSep, szBuf, sizeof(lpLDF->LeadinSep)-1);
      wLen = GetLDFToken(lpszLDate += (wLen - LDF_SEP), szBuf);
    }
  else
      lpLDF->LeadinSep[0] = '\0';

  /* Get the order of the date parts, the lengths,
   * and the separators
   */
  for (i = 0; i < 3 && wLen; i++)
    {
      switch (wLen & 0xF0)
        {
          case LDF_DAY:
          case LDF_MONTH:
          case LDF_YEAR:
            lpLDF->Order[i] = wLen;
            break;
          default:
            lpLDF->Order[i] = ((MONTH + i) << 4) & 1;
            break;
        }

      /* Get the separator if another field to go;
       * set to null string if no separator
       */
      if (i < 2)
        {
          wLen = GetLDFToken(lpszLDate += (wLen & 0x0F), szBuf);
          if ((wLen & 0xF0) >= LDF_SEP)
            {
              StrCpyN((lpLDF->Sep[i]), szBuf, sizeof(lpLDF->Sep[0])-1);
              wLen = GetLDFToken(lpszLDate += (wLen - LDF_SEP), szBuf);
            }
          else
              lpLDF->Sep[i][0] = '\0';
        }
    }
}


/* This is the dialog procedure for the international dialog
 */
BOOL CALLBACK IntlDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  switch (message)
    {
      case WM_INITDIALOG:
        {
          BOOL bSuccess;

          HourGlass(TRUE);
          bSuccess = InitIntlDlg(hDlg);
          HourGlass(FALSE);

          if (!bSuccess)
              EndDialog(hDlg, OUT_OF_MEM);
          break;
        }

      case WM_COMMAND:
        if (wParam == IDD_HELP)
            goto DoHelp;
        else
            IntlDlgCommand(hDlg, wParam, LOWORD(lParam), HIWORD(lParam));
        break;

      default:
        if (message == wHelpMessage) {
DoHelp:
            CPHelp(hDlg);
        } else
            return FALSE;
    }
  return TRUE;
}

