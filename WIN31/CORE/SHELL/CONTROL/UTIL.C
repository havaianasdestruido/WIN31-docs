#include "cutout.h"
#define NOUTIL 1
#include "control.h"

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif


FARPROC lpprocStatic;


int FAR cdecl MyMessageBox(HWND hWnd, WORD wText, WORD wCaption, WORD wType, ...)
{
  char szText[256+PATHMAX], szCaption[256];

  if (wText == INITS)
      goto NoMem;
  if (!LoadString(hInst, wText, szCaption, sizeof (szCaption)))
      goto NoMem;
  wvsprintf(szText, szCaption, (LPSTR)(&wType+1));
  if (!LoadString(hInst, wCaption, szCaption, sizeof (szCaption)))
      goto NoMem;

  wText = (WORD)MessageBox(hWnd, szText, szCaption, wType);
  if (wText == -1)
      goto NoMem;
  return((int)wText);

NoMem:
  ErrMemDlg(hWnd);
  return(-1);
}


/* This does what is necessary to bring up a dialog box
 */
int FAR PASCAL DoDialogBoxParam(int nDlg, HWND hParent, FARPROC lpProc,
      DWORD dwHelpContext, DWORD dwParam)
{
  DWORD dwSave;

  dwSave = dwContext;
  dwContext = dwHelpContext;
  nDlg = DialogBoxParam(hInst, MAKEINTRESOURCE(nDlg), hParent, lpProc, dwParam);
  dwContext = dwSave;

  if (nDlg == -1)
      MyMessageBox(hParent, INITS, INITS+1, IDOK);

  return(nDlg);
}


LONG CALLBACK WantArrows(HWND hWnd, WORD msg, WORD wParam, LONG lParam)
{
  switch (msg)
    {
      case WM_GETDLGCODE:
        return DLGC_WANTARROWS | DLGC_WANTCHARS;
        break;

      case WM_KEYDOWN:
      case WM_CHAR:
        return(SendMessage(GetParent(hWnd), msg, wParam, lParam));
        break;

      case WM_SETFOCUS:
      case WM_KILLFOCUS:
        return(SendMessage(GetParent(hWnd),
              WM_USER + 0x0401 + msg - WM_SETFOCUS, wParam, MAKELONG(hWnd, 0)));
        break;

      default:
        return(CallWindowProc(lpprocStatic, hWnd, msg, wParam, lParam));
    }
}

LPSTR FAR PASCAL strscan(LPSTR lpszString, LPSTR lpszTarget)
{
  LPSTR lpsz;

  if (lpsz = StrStr(lpszString, lpszTarget))
      return lpsz;
  else
      return lpszString + lstrlen(lpszString);
}


/* StripBlanks()
   Strips leading and trailing blanks from a string.
   Alters the memory where the string sits.
*/

void FAR PASCAL StripBlanks(LPSTR lpszString)
{
   LPSTR lpszPosn;

   /* strip leading blanks */
   lpszPosn = lpszString;
   while(*lpszPosn == ' ')
     {
       lpszPosn++;
     }
   if (lpszPosn != lpszString)
      lstrcpy(lpszString, lpszPosn);

   /* strip trailing blanks */
   if ((lpszPosn=lpszString+lstrlen(lpszString)) != lpszString)
     {
       lpszPosn = AnsiPrev(lpszString, lpszPosn);
       while(*lpszPosn == ' ')
           lpszPosn = AnsiPrev(lpszString, lpszPosn);
       lpszPosn = AnsiNext(lpszPosn);
       *lpszPosn = '\0';
     }

}



void FAR PASCAL itoa(int intValue, LPSTR lpStr)
{
  LPSTR lpString;
  char  c;

  lpString = lpStr;                   /* lpString points on 1rst char */
  do
    {
      *lpStr++ = (char) (intValue % 10 + '0');
    }  while ( (intValue /= 10) > 0 );
  *lpStr-- = '\0';                   /* lpStr points on last char */

  /* now reverse the string */
  while (lpString < lpStr)
    {
      c = *lpString;
      *(lpString++) = *lpStr;
      *(lpStr--) = c;
    }
}

PSTR rgpszWinIni[CWININIENTRIES];

// USER special cases WM_WININICHANGE and reallocs a copy low
// for seperate address space modes like EMS

void FAR PASCAL SendWinIniChange(int iSection)
{
    SendMessage((HWND)-1, WM_WININICHANGE, NULL, (LONG)(LPSTR)rgpszWinIni[iSection]);

    if (iSection == WININIFONTS) {
        SendMessage((HWND)-1, WM_FONTCHANGE, NULL, 0L);
    }
}


int FAR PASCAL lstrncmp(LPSTR lpszString1, LPSTR lpszString2, int nLength)
{
   int nResult = 0;
   int i;

   for (i = 0; i < nLength && lpszString1[i] && lpszString2[i]; i++) {
      if (lpszString1[i] < lpszString2[i]) {
         nResult = -1;
         break;
      } else if (lpszString1[i] > lpszString2[i]) {
         nResult = 1;
         break;
      }
   }

   return nResult;
}


int FAR PASCAL lstrpos(LPSTR string, char chr)
{
  LPSTR lpTmp;

  if (!(lpTmp=StrChr(string, chr)))
      return(-1);
  else
      return (lpTmp - string);
}


void FAR PASCAL AddBackslash(LPSTR lpszFile)
{
  LPSTR lpsz;

  if (*AnsiPrev(lpszFile, lpsz=lpszFile+lstrlen(lpszFile)) != '\\')
    {
      *lpsz     = '\\';
      *(lpsz+1) = '\0';
    }
}
