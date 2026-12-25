/****************************Module*Header******************************\
* Module Name: fixedpt.c                                                *
*                                                                       *
*                                                                       *
*                                                                       *
* Created: 1989                                                         *
*                                                                       *
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
*                                                                       *
* A general description of how the module is used goes here.            *
*                                                                       *
* Additional information such as restrictions, limitations, or special  *
* algorithms used if they are externally visible or effect proper use   *
* of the module.                                                        *
\***********************************************************************/

#include   <windows.h>
#define    NOEXTERN
#include   "pbrush.h"
#include   "fixedpt.h"

extern pbrushWnd[];
extern int uAttrUnit;

char    cDecimal;
char    cThousand;
BOOL	iLzero;
int	iDigits;
char    szIntl[] = "intl";
char    sDecimal[] = "sDecimal";
char    szLzero[] = "iLzero";
char    szDigits[] = "iDigits";
char    sThousand[] = "sThousand";
char    szMeasure[] = "iMeasure";
int     iMeasure = 1;   /* default system of measurement is English, 0 for metric */

void FAR InitDecimal(LPSTR szkey) {
    char szVal[3];

    if (!szkey || 0==lstrcmpi(szkey, szIntl)) {
        iMeasure = GetProfileInt(szIntl, szMeasure, 1);
	if (uAttrUnit != IDPELS)
	    uAttrUnit = iMeasure ? IDIN : IDCM;
        iLzero = !!GetProfileInt(szIntl, szLzero, 1);
        iDigits = GetProfileInt(szIntl, szDigits, 2);
	GetProfileString(szIntl, sDecimal, ".", szVal, 2); cDecimal = *szVal;
	GetProfileString(szIntl, sThousand, ",", szVal, 2); cThousand = *szVal;
    }
}

LONG NumToPels(LONG lNum, BOOL bHoriz, BOOL bInches)
{
   short nLogPixels;
   HDC   hDC;

   hDC = GetDisplayDC(pbrushWnd[PARENTid]);
   nLogPixels = GetDeviceCaps(hDC, bHoriz ? LOGPIXELSX : LOGPIXELSY);
   ReleaseDC(pbrushWnd[PARENTid], hDC);

   if (!bInches)
      lNum = CMToInches(lNum);

   return lNum * nLogPixels;
}

LONG PelsToNum(LONG lNum, BOOL bHoriz, BOOL bInches)
{
   short nLogPixels;
   HDC   hDC;
   LONG  lResult;

   hDC = GetDisplayDC(pbrushWnd[PARENTid]);
   nLogPixels = GetDeviceCaps(hDC, bHoriz ? LOGPIXELSX : LOGPIXELSY);
   ReleaseDC(pbrushWnd[PARENTid], hDC);

   lResult = (lNum + (nLogPixels >> 1)) / nLogPixels;
   if (!bInches)
      lResult = InchesToCM(lResult);

   return lResult;
}

BOOL StrToNum(LPSTR num, LONG FAR *lpNum)
{
   LPSTR s;
   LONG  lNum = 0;
   BOOL  fSign;

   // Note that the fixed-pt scheme assumes a factor of 100, so don't heed
   // the Intl iDigits value here!

   /* assume we have an invalid number */
   *lpNum = -1;


   /* find the decimal point or EOS */
   for (s = num; *s && *s != cDecimal; ++s)
      ;

   /* add enough zeros on end of string */
   lstrcat(num, "00");

   /* delete decimal point from string, and any excessive digits */
   s[3] = '\0';
   if (*s == cDecimal)
      lstrcpy(s, s + 1);


   /* find beginning of number */
   for (s = num; *s == ' ' || *s == '\t'; ++s)
      ;

   /* save sign */
   if (*s == '-') {
       fSign = TRUE;
       ++s;
   } else
       fSign = FALSE;

   /* convert the number to a long; note that it must skip over cThousand */
   while (*s) {
      if (*s >= '0' && *s <= '9')
	 lNum = lNum * 10 + *s - '0';
      else if (*s != cThousand)
	 return FALSE;
      s++;
   }

   /* negate result if we saw negative sign */
   if (fSign)
       lNum = -lNum;

   *lpNum = lNum;
   return TRUE;
}

BOOL GetDlgItemNum(HWND hDlg, int nItemID, LONG FAR * lpNum)
{
   char num[20];

   /* get the edit text */
   if (!GetDlgItemText(hDlg, nItemID, num, 20))
      return FALSE;

   return StrToNum(num, lpNum);
}

BOOL NumToStr(LPSTR num, LONG lNum, BOOL bDecimal)
{
   char szFormat[10];
   short sFloor = FLOOR(lNum);
   *num = '\0';

   // safe assumption: FLOOR(lNum) won't be in the millions...

   if (bDecimal)
   {
   	if (iLzero || sFloor != 0)
	{
		if (sFloor >= 1000)
			wsprintf(num, "%d%c%03d", sFloor / 1000, cThousand, sFloor % 1000);
		else
			wsprintf(num, "%d", sFloor);
	}

	wsprintf((LPSTR)szFormat, (LPSTR)"%d", NumRemToShort(lNum));
	szFormat[iDigits] = '\0';
	wsprintf((LPSTR)num+lstrlen(num), "%c%s", cDecimal, (LPSTR)szFormat);
   }
   else
   {
   	sFloor = ROUND(lNum);

	if (sFloor > 1000)
		wsprintf(num, "%d%c%03d", sFloor / 1000, cThousand, sFloor % 1000);
	else
		wsprintf(num, "%d", sFloor);
   }

   return TRUE;
}

BOOL SetDlgItemNum(HWND hDlg, int nItemID, LONG lNum, BOOL bDecimal)
{
   char  num[20];

   NumToStr(num, lNum, bDecimal);
   SetDlgItemText(hDlg, nItemID, num);

   return TRUE;
}
