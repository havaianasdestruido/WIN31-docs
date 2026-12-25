/*
 * npprint.c -- Code for printing from notepad.
 * Copyright (C) 1984-1991 Microsoft Inc.    
 */
#define NOMINMAX
#include "notepad.h"
#include <ctype.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <stdio.h>
#include "dlgs.h"
#include "drivinit.h"

NOEXPORT BOOL NEAR SetDlgItemNum(
    HWND hDlg, 
    int nItemID, 
    LONG lNum, 
    BOOL bDecimal);

NOEXPORT BOOL NEAR StrToNum(
    LPSTR lpNumStr, 
    LONG FAR *lpNum);

NOEXPORT BOOL NEAR NumToStr(
    LPSTR lpNumStr, 
    LONG lNum, 
    BOOL bDecimal);

/* define a type for NUM and the base */
typedef long NUM;
#define BASE 100L

/* converting in/out of fixed point */
#define  NumToShort(x,s)   (LOWORD(((x) + (s)) / BASE))
#define  NumRemToShort(x)  (LOWORD((x) % BASE))

/* rounding options for NumToShort */
#define  NUMFLOOR      0
#define  NUMROUND      (BASE/2)
#define  NUMCEILING    (BASE-1)

#define  ROUND(x)  NumToShort(x,NUMROUND)
#define  FLOOR(x)  NumToShort(x,NUMFLOOR)

/* Unit conversion */
#define  InchesToCM(x)  (((x) * 254L + 50) / 100)
#define  CMToInches(x)  (((x) * 100L + 127) / 254)

#define HEADER 0
#define FOOTER 1

int     tabSize;                    /* Size of a tab for print device */
HWND    hAbortDlgWnd;
int     fAbort, xPrintChar, yPrintChar;;
FARPROC lpfnAbortProc;
int     ExtPrintLeading;

/* Character width of page excluding margins. */
int    xCharPage;
/* We'll dynamically allocate this */
HANDLE hHeadFoot=NULL;
LPSTR  szHeadFoot;

int xPrintRes;
int yPrintRes;
int yPixInch;       /* pixels/inch */
int xPixInch;       /* pixels/inch */

int xLeftSpace, xRightSpace; /* Space of margins */

int dyTop;          /* width of top border */
int dyBottom;       /* width of bottom border */
int dxLeft;         /* width of left border */
int dxRight;        /* width of right border (this doesn't get used) */
int dyHeadFoot;     /* height from top/bottom of headers and footers */

int iPageNum;       /* global page number currently being printed */
HMENU hSysMenu;

BOOL fEnglish = 1;  /* Using English or Metric system of measure? */

void FAR GetDateTimeWrapper(LPSTR, LPSTR);

NOEXPORT int CheckMarginNums(
    HWND hWnd);

NOEXPORT void DestroyAbortWnd(
    void);

NOEXPORT short TranslateString(
    char *src);

NOEXPORT long atopix(
    char *ptr, 
    int pix_per_in);

NOEXPORT int ExpandTabs(
    char *pLine,    /* start of the line */
    int nChars,     /* number of chars in the line */
    LPSTR lpBuffer, /* buffer for the expanded text */
    int PageWidth); /* Page width in chars */


    
int FAR AbortProc(
    HDC hPrintDC, 
    int reserved)
{
    MSG msg;

    while (!fAbort && PeekMessage(&msg, NULL, NULL, NULL, TRUE))
        if (!hAbortDlgWnd || !IsDialogMessage(hAbortDlgWnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    return(!fAbort);
}

int FAR AbortDlgProc(
    HWND hwnd,
    unsigned msg,
    WORD wParam,
    LONG lParam)
{
    switch(msg)
    {
        case WM_COMMAND:
            fAbort = TRUE;
            DestroyAbortWnd();
            return(TRUE);

        case WM_INITDIALOG:
            hSysMenu = GetSystemMenu(hwnd, FALSE);
            if (!fUntitled)
            SetDlgItemText(hwnd, ID_FILENAME,
                fUntitled ? szUntitled : PFileInPath(szFileName));
            SetFocus(hwnd);
            return(TRUE);

        case WM_INITMENU:
            EnableMenuItem(hSysMenu, SC_CLOSE, MF_GRAYED);
            return(TRUE);
    }
    return(FALSE);
}

/*
 * print out the translated header/footer string in proper position.
 * uses globals xPrintChar, dyHeadFoot...
 */
NOEXPORT void PrintHeaderFooter(
    HDC hDC, 
    short nHF)
{
    char    buf[80];
    short   len;

    lstrcpy(buf, chPageText[nHF]);

    szHeadFoot=GlobalLock(hHeadFoot);
    len=TranslateString(buf);

    if (*szHeadFoot)
    {
        if (nHF==HEADER)
            TabbedTextOut(hDC, dxLeft, dyHeadFoot - yPrintChar, szHeadFoot, len, 1, &tabSize, dxLeft);
        else
            TabbedTextOut(hDC, dxLeft, yPrintRes-yPrintChar-dyHeadFoot, szHeadFoot, len, 1, &tabSize, dxLeft);
    }
    GlobalUnlock(hHeadFoot);
}

#ifdef DBCS
/*
 * Returns TRUE if the pointer points middle of DB character
 */
BOOL IsMiddleOfDBC(unsigned char *, unsigned char *); // prototype

BOOL IsMiddleOfDBC(pchBase, pch)
unsigned char *pchBase, *pch;
{
    /*
      Simple algorhythm (but may be slow)
      ===================================

      while(pchBase < pch) {
         pchBase = AnsiNext(pchBase);
      }
      return (pchBase == pch) ? FALSE : TRUE;
    */

    unsigned char *newpch = pch;

    if ( newpch == pchBase )
	return FALSE;

    if ( !IsDBCSLeadByte( *(--newpch) ))
	return FALSE;		// previous char is SBCS

    while(1) {
	if (!IsDBCSLeadByte( *newpch )) {
	    newpch++;
	    break;
	}
	if (newpch != pchBase)
	    newpch--;
	else
	    break;
    }
    return ((pch - newpch) & 1) ? TRUE : FALSE;
}
#endif

int FAR NpPrint(void)
{
    TEXTMETRIC Metrics;
    BOOL    bLongLine;
    char    msgbuf[128];
    int     hPrintDC;
    int     nLinesPerPage;
    int     y; 
    char    *pStartText;
    HANDLE  hText;
    unsigned   Offset;          /* Line Offset into edit control's buffer */
    int     LineNum, nPrintedLines;
    int     nSpace;
    int     nChars, nPrintedChars;
    int     iErr;
    FARPROC lpfnAbortPrinterProc;
    LPSTR   lpLine;
    HANDLE  hBuffer;

    SetCursor(hWaitCursor);
    fAbort = FALSE;
    hBuffer = 0;

    hPrintDC = GetPrinterDC();

    if(!hPrintDC)
    	return SP_OUTOFMEMORY;

    if (hPrintDC < 0)
        return SP_ERROR;

    SetBkMode(hPrintDC, TRANSPARENT);
    GetTextMetrics(hPrintDC, &Metrics);  /* find out what kind of font it really is */
    yPrintChar = Metrics.tmHeight + Metrics.tmExternalLeading;    /* the height */
    xPrintChar = Metrics.tmAveCharWidth;          /* the average width */

    tabSize = xPrintChar*8; /* 8 ave char width pixels for tabs */
    ExtPrintLeading = Metrics.tmExternalLeading;
    xPrintRes = GetDeviceCaps(hPrintDC, HORZRES);
    yPrintRes = GetDeviceCaps(hPrintDC, VERTRES);
    xPixInch  = GetDeviceCaps(hPrintDC, LOGPIXELSX);
    yPixInch  = GetDeviceCaps(hPrintDC, LOGPIXELSY);

    dyHeadFoot = yPixInch/4;

    dyTop      = (int) atopix(chPageText[4], yPixInch);
    dyBottom   = (int) atopix(chPageText[5], yPixInch);
    dxLeft     = (int) atopix(chPageText[2], xPixInch);
    dxRight    = (int) atopix(chPageText[3], xPixInch);

    /* Number of lines on a page with margins */
    nLinesPerPage = (yPrintRes-dyTop-dyBottom)/yPrintChar;

    nSpace = (int)(WORD)GetTextExtent(hPrintDC, " ", 1);
    xLeftSpace=dxLeft/nSpace;
    xRightSpace=dxRight/nSpace;

    /* Number of characters between margins */
    xCharPage=(xPrintRes/xPrintChar)-xLeftSpace-xRightSpace;

    lpfnAbortPrinterProc = MakeProcInstance(AbortProc, hInstanceNP);
    lpfnAbortProc = MakeProcInstance(AbortDlgProc, hInstanceNP);
    if (!lpfnAbortPrinterProc || !lpfnAbortProc) {
        DeleteDC(hPrintDC);
        return SP_OUTOFMEMORY;
    }

    Escape(hPrintDC, SETABORTPROC, 0, (LPSTR)lpfnAbortPrinterProc, NULL);

    lstrcat(lstrcpy(msgbuf, szNpTitle), fUntitled ? szUntitled
                                                  : PFileInPath(szFileName));

    EnableWindow(hwndNP, FALSE);    // Disable window to prevent reentrancy

    hAbortDlgWnd = CreateDialog(hInstanceNP, MAKEINTRESOURCE(IDD_ABORTPRINT), hwndNP, lpfnAbortProc);

    if (!hAbortDlgWnd) {
    	iErr = SP_OUTOFMEMORY;
ErrorExit:
        DeleteDC(hPrintDC);
        if (!fAbort)
	    DestroyAbortWnd();
        FreeProcInstance(lpfnAbortPrinterProc);
        FreeProcInstance(lpfnAbortProc);

        if (hHeadFoot) {
            GlobalFree(hHeadFoot);
    	    hHeadFoot = NULL;		// this is a global
	}

	if (hBuffer)
            GlobalFree(hBuffer);

        return iErr;
    }

    if ((iErr = Escape(hPrintDC, STARTDOC, lstrlen(msgbuf), msgbuf, (LPSTR)0)) < 0)
    	goto ErrorExit;

    hText = (HANDLE) SendMessage(hwndEdit, EM_GETHANDLE, 0, 0L);
    y       = 0;
    Offset  = 0;
    LineNum = 0;
    nPrintedLines = 0;
    iPageNum = 1;

    /* Allocate memory for the header.footer string.  Will allow any size
     * of paper and still have enough for the string.
     */
    hHeadFoot=GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, (DWORD)xCharPage+2);
    /* assuming lines won't be longer than 4K after expanding the TABs */
    hBuffer = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, 1024*4);
    if (!hHeadFoot || !hBuffer) {
	iErr = SP_OUTOFMEMORY;
	goto ErrorExit;
    }

    lpLine = GlobalLock(hBuffer);
    pStartText = LocalLock(hText);
        
    do {
        if (nPrintedLines == 0)
            PrintHeaderFooter(hPrintDC, HEADER);

        nChars = (int)(WORD) SendMessage(hwndEdit, EM_LINELENGTH, Offset, 0L);
        nChars = ExpandTabs(pStartText + Offset, nChars, lpLine, xCharPage);
        nPrintedChars=0;

        if (nChars > xCharPage)
            bLongLine = TRUE;

FinishLine:
        if (nChars > xCharPage)
        {
#ifdef DBCS
	/* Adjust length of print string to avoid separating
	   Double Byte character */
	   if (IsMiddleOfDBC(lpLine+nPrintedChars,lpLine+nPrintedChars+xCharPage))
	   {
                TabbedTextOut(hPrintDC, dxLeft, y+dyTop-yPrintChar, lpLine+nPrintedChars, xCharPage-1, 1, &tabSize, dxLeft);
                nPrintedChars+=xCharPage-1;
                nChars -=xCharPage-1;
	   }
	   else
	   {
                TabbedTextOut(hPrintDC, dxLeft, y+dyTop-yPrintChar, lpLine+nPrintedChars, xCharPage, 1, &tabSize, dxLeft);
                nPrintedChars+=xCharPage;
                nChars -=xCharPage;
	   }
#else
            TabbedTextOut(hPrintDC, dxLeft, y+dyTop-yPrintChar, lpLine+nPrintedChars, xCharPage, 1, &tabSize, dxLeft);
            nPrintedChars+=xCharPage;
            nChars -=xCharPage;
#endif
        }
        else
        {
            TabbedTextOut(hPrintDC, dxLeft, y+dyTop-yPrintChar, lpLine+nPrintedChars, nChars, 1, &tabSize, dxLeft);
            bLongLine=FALSE;
        }

        y += yPrintChar;
        if (++nPrintedLines >= nLinesPerPage)
        {
            PrintHeaderFooter(hPrintDC, FOOTER);
            nPrintedLines = 0;
            y = 0;
            iPageNum++;

	    if ((iErr = Escape(hPrintDC, NEWFRAME, 0, NULL, (LPSTR)0)) < 0) {
		LocalUnlock(hText);
		GlobalUnlock(hBuffer);
	    	goto ErrorExit;
	    }

            if (bLongLine)
                PrintHeaderFooter(hPrintDC, HEADER);
        }

        if (bLongLine)
            goto FinishLine;
    } while (!fAbort &&
          ((Offset=(unsigned)SendMessage(hwndEdit, EM_LINEINDEX, ++LineNum, 0L)) != 0xFFFF));

    LocalUnlock(hText);
    GlobalUnlock(hBuffer);
    GlobalFree(hBuffer);
    hBuffer = NULL;

    if (nPrintedLines)
        PrintHeaderFooter(hPrintDC, FOOTER);

    if (!fAbort)
	if ((iErr = Escape(hPrintDC, NEWFRAME, 0, NULL, (LPSTR)0) < 0))
	    goto ErrorExit;

    if (!fAbort) {
        Escape(hPrintDC, ENDDOC, 0, 0, 0);
        DestroyAbortWnd();
    }

    DeleteDC(hPrintDC);
    FreeProcInstance(lpfnAbortPrinterProc);
    FreeProcInstance(lpfnAbortProc);

    /* Bye, bye memory. */
    GlobalFree(hHeadFoot);
    hHeadFoot = NULL;

    return 0;
}

/* 
 * Expand TABs in the line to TAB_WIDTH spaces.
 */
int ExpandTabs(
    char *pLine,    /* start of the line */
    int nChars,     /* number of chars in the line */
    LPSTR lpBuffer, /* buffer for the expanded text */
    int PageWidth)  /* Page width in chars */
{   
#define TAB_WIDTH       8
    int i,      /* Char count in pLine */
        count,  /* Char count in lpBuffer */ 
        t,      /* Index into the Temp[] */
        n, k;   
    char Temp[200]; /* accomodates PageWidth chars */

    /* replace TABs with appropriate number of spaces */
    count = 0; 
    t = 0;
    for (i = 0; i < nChars; pLine++, i++)
    {
        /* If line is full flush it into lpBuffer */
        if (t >= PageWidth)
        {
            Temp[PageWidth] = 0;
            lstrcpy(lpBuffer, Temp);
            lpBuffer += PageWidth;
            t = 0;
        }
        /* process the char */
        if (*pLine == '\t')
        {
            n = ((t+TAB_WIDTH)/TAB_WIDTH)*TAB_WIDTH;        /* get next multiple of TAB_WIDTH */
            if (n >= PageWidth)     /* atmost it can be PageWidth */
                n = PageWidth;
            for (k = t; k < n; k++)
                Temp[k] = ' ';
            count += n - t;
            t = n;
        }
        else
        {
            Temp[t++] = *pLine;
            count++;
        }
    }

    /* flush last partial line into lpBuffer */
    Temp[t] = 0;
    lstrcpy(lpBuffer, Temp);

    return count;
}                               

NOEXPORT void DestroyAbortWnd(void)
{
    EnableWindow(hwndNP, TRUE);
    DestroyWindow(hAbortDlgWnd);
    hAbortDlgWnd = NULL;
}

/*
 * dialog procedure for page setup
 *
 * set global variables that define how printing is to be done
 * (ie margins, headers, footers)
 */
BOOL FAR PageSetupDlgProc(
    HWND hwnd,
    unsigned msg,
    WORD wParam,
    LONG lParam)
{
    int id;         /* ID of dialog edit controls */
    long Num;

    switch (msg)
    {
        case WM_INITDIALOG:
            fEnglish = GetProfileInt(chIntl, "iMeasure", 1);
            for (id = ID_HEADER; id <= ID_FOOTER; id++)
            {
                /* Allow longer strings. */
                SendDlgItemMessage(hwnd, id, EM_LIMITTEXT, PT_LEN-1, 0L);
                SetDlgItemText(hwnd, id, chPageText[id - ID_HEADER]);
            }
            for (id = ID_LEFT; id <= ID_BOTTOM; id++)
            {
                SendDlgItemMessage(hwnd, id, EM_LIMITTEXT, PT_LEN-1, 0L);
                if (!fEnglish)
                {
                    StrToNum(chPageText[id-ID_HEADER], &Num);
                    Num = InchesToCM(Num);
                    SetDlgItemNum(hwnd, id, Num, TRUE);
                }
                else
                    SetDlgItemText(hwnd, id, chPageText[id-ID_HEADER]);
            }

            SendDlgItemMessage(hwnd, ID_HEADER, EM_SETSEL, 0, MAKELONG(0, PT_LEN-1));
            return(TRUE);

        case WM_COMMAND:
            switch (wParam)
            {
                case IDOK:
                    /* Check if margin values are valid. */
                    id = CheckMarginNums(hwnd);
                    if ( id <= 0)   /* invalid */
                    {
                        AlertBox(hwnd, szNN, szBadMarg, 0, MB_APPLMODAL | MB_OK | MB_ICONEXCLAMATION);
                        if (id == 0)    /* can't guess which margin is invalid */
                            return TRUE;    /* continue the dialog */
                        else if (id < 0)    /* -id is the ID of the child with invalid value */
                        {
                            SetFocus(GetDlgItem(hwnd, -id));
                            return FALSE;
                        }
                    }
                    /* store the changes made only if valid. */
                    for (id = ID_HEADER; id <= ID_FOOTER; id++)
                        GetDlgItemText(hwnd, id, chPageText[id - ID_HEADER], PT_LEN);
                    for (id = ID_LEFT; id <= ID_BOTTOM; id++)
                    {
                        GetDlgItemText(hwnd, id, chPageText[id-ID_HEADER], PT_LEN);
                        if (!fEnglish)  /* metric system, convert to inches before storing */
                            if (StrToNum(chPageText[id-ID_HEADER], &Num))
                                NumToStr(chPageText[id-ID_HEADER], CMToInches(Num), TRUE);
                    }


                /* fall through... */

                case IDCANCEL:
                    EndDialog(hwnd, NULL);
                    break;
            }
            return(TRUE);
    }

    return(FALSE);
}


/*
 * convert floating point strings (like 2.75 1.5 2) into number of pixels
 * given the number of pixels per CM
 */
long CMToPixels(
    char *ptr, 
    int pix_per_CM)
{
    char *dot_ptr;
    char sz[20];
    int decimal;

    lstrcpy(sz, ptr);
    dot_ptr = strchr(sz, szDec[0]);
    if (dot_ptr)
    {
        *dot_ptr++ = 0;        /* terminate the inches */
        if (*(dot_ptr + 1) == 0)
        {
            *(dot_ptr + 1) = '0';   /* convert decimal part to hundredths */
        }
        *(dot_ptr + 2) = 0;         /* Not more than hundredths */
        decimal = ((int)atol(dot_ptr) * pix_per_CM) / 100;    /* first part */
    }
    else
        decimal = 0;        /* there is not fraction part */

    return (atol(sz) * pix_per_CM) + decimal;     /* second part */
}


/* Check valididity of margin values specified.
 *  return TRUE if margins are valid.
 *
 *  returns  -ID_LEFT if Left margin is invalid, 
 *           -ID_RIGHT if Right margin is invalid
 *           -ID_TOP   if Top margin is invalid
 *           -ID_BOTTOM if Bottom margin is invalid 
 *           0/FALSE if it cannot guess the invalid margin 
 */

NOEXPORT int CheckMarginNums(
    HWND hWnd)
{
    short   n;
    LPSTR    pStr;
    char    szStr[PT_LEN];
    long    Left, Right, Top, Bottom;
    HANDLE  hPrintDC;
    int     xPixInch, yPixInch, xPrintRes, yPrintRes;
    int     xPixCm, yPixCm;

    for (n = ID_LEFT; n <= ID_BOTTOM; n++)
    {
        GetDlgItemText(hWnd, n, szStr, PT_LEN);
        pStr = szStr;

        while (*pStr)
            if (isdigit(*pStr) || *pStr == szDec[0])
                pStr = AnsiNext(pStr);
            else
                return (-n);
    }

    if (((int)(hPrintDC = GetPrinterDC())) < 0)
        return TRUE;    /* can't do any range check, assume OK */

    xPrintRes = GetDeviceCaps(hPrintDC, HORZRES);
    yPrintRes = GetDeviceCaps(hPrintDC, VERTRES);
    if (fEnglish)
      {
        xPixInch  = GetDeviceCaps(hPrintDC, LOGPIXELSX);
        yPixInch  = GetDeviceCaps(hPrintDC, LOGPIXELSY);
      }
    else
      {
        xPixCm  = (int)(((DWORD)xPrintRes * 10)/GetDeviceCaps(hPrintDC, HORZSIZE));
        yPixCm  = (int)(((DWORD)yPrintRes * 10)/GetDeviceCaps(hPrintDC, VERTSIZE));
      }

    DeleteDC(hPrintDC);

    /* margin values have int/float values. Do range check */
    GetDlgItemText(hWnd, ID_LEFT, szStr, PT_LEN);
    Left     = fEnglish ? atopix(szStr, xPixInch) : CMToPixels(szStr, xPixCm);

    GetDlgItemText(hWnd, ID_RIGHT, szStr, PT_LEN);
    Right    = fEnglish ? atopix(szStr, xPixInch) : CMToPixels(szStr, xPixCm);

    GetDlgItemText(hWnd, ID_TOP, szStr, PT_LEN);
    Top      = fEnglish ? atopix(szStr, yPixInch) : CMToPixels(szStr, yPixCm);

    GetDlgItemText(hWnd, ID_BOTTOM, szStr, PT_LEN);
    Bottom   = fEnglish ? atopix(szStr, yPixInch) : CMToPixels(szStr, yPixCm);
    
    /* try to guess the invalid margin */

    if (Left >= xPrintRes)
        return -ID_LEFT;            /* Left margin is invalid */
    else if (Right >= xPrintRes)
        return -ID_RIGHT;           /* Right margin is invalid */
    else if (Top >= yPrintRes)
        return -ID_TOP;             /* Top margin is invalid */
    else if (Bottom >= yPrintRes)
        return -ID_BOTTOM;          /* Bottom margin is invalid */
    else if (Left >= (xPrintRes-Right))
        return FALSE;                   /* can't guess, return FALSE */
    else if (Top >= (yPrintRes-Bottom))
        return FALSE;                   /* can't guess, return FALSE */
    
    return TRUE;
}


NOEXPORT BOOL NEAR StrToNum(LPSTR lpNumStr, LONG FAR *lpNum)
{
   LPSTR s;
   char szNum[10];
   LONG  lNum = 0;
   BOOL  fSign;

   lstrcpy(szNum, lpNumStr);   
   /* assume we have an invalid number */
   *lpNum = -1;

   /* find the decimal point or EOS */
   for (s = szNum; *s && *s != szDec[0]; ++s)
      ;

   /* add two zeros on end of string */
   lstrcat(szNum, "00");

   /* move decimal point right two places */
   s[3] = '\0';
   if (*s == szDec[0])
      lstrcpy(s, s + 1);

   /* find beginning of number */
   for (s = szNum; *s == ' ' || *s == '\t'; ++s)
      ;

   /* save sign */
   if (*s == '-') {
       fSign = TRUE;
       ++s;
   } else
       fSign = FALSE;

   /* convert the number to a long */
   while (*s) {
      if (*s < '0' || *s > '9')
         return FALSE;

      lNum = lNum * 10 + *s++ - '0';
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

NOEXPORT BOOL NEAR NumToStr(LPSTR lpNumStr, LONG lNum, BOOL bDecimal)
{
   if (bDecimal)
      wsprintf(lpNumStr, "%d%c%02d", FLOOR(lNum), szDec[0], NumRemToShort(lNum));
   else
      wsprintf(lpNumStr, "%d", ROUND(lNum));

   return TRUE;
}

NOEXPORT BOOL NEAR SetDlgItemNum(
    HWND hDlg, 
    int nItemID, 
    LONG lNum, 
    BOOL bDecimal)
{
   char  num[20];

   NumToStr(num, lNum, bDecimal);
   SetDlgItemText(hDlg, nItemID, num);

   return TRUE;
}




/***************************************************************************
 * purpose:
 *    translate a header/footer strings
 *
 * supports the following:
 *
 *    &&    insert a & char
 *    &f      current file name or (untitled)
 *    &d    date in Day Month Year
 *    &t    time
 *    &p    page number
 *    &p+num  set first page number to num
 *
 * Alignment:
 *    &l, &c, &r for left, center, right
 *
 * params:
 *    IN/OUT  src     this is the string to translate
 *
 *
 * used by:
 *    Header Footer stuff
 *
 * uses:
 *    lots of c lib stuff
 *
 ***************************************************************************/
NOEXPORT short TranslateString(
    char *src)
{
    char         letters[15];
    char         chBuff[3][80], buf[80], buf2[40];
    char         *ptr, *dst=buf, *save_src=src;
    int          page;
    short        nAlign=1, foo, nx,
                 nIndex[3];
    struct tm    *newtime;
    time_t       long_time;

    nIndex[0]=0;
    nIndex[1]=0;
    nIndex[2]=0;

    /* Get the time we need in case we use &t. */
    time(&long_time);
    newtime=localtime(&long_time);

    LoadString(hInstanceNP, IDS_LETTERS, letters, 15);

    while (*src)   /* look at all of source */
    {
        while (*src && *src != '&')
        {
#ifdef DBCS
	    if (IsDBCSLeadByte(*src)) {
                chBuff[nAlign][nIndex[nAlign]]=*src++;
                nIndex[nAlign] += 1;
	    }
#endif
            chBuff[nAlign][nIndex[nAlign]]=*src++;
            nIndex[nAlign] += 1;
        }

        if (*src == '&')   /* is it the escape char? */
        {
            src++;

            if (*src == letters[0] || *src == letters[1])
            {                      /* &f file name (no path) */
                LoadString(hInstanceNP, IDS_NOTEPAD, buf2, 40);
                GetWindowText(hwndNP, buf, 80);
                for (foo=0; buf[foo] == buf2[foo]; foo++)
                    ptr = buf+foo;

                /* Copy to the currently aligned string. */
                lstrcpy((chBuff[nAlign]+nIndex[nAlign]), ptr);

                /* Update insertion position. */
                nIndex[nAlign] += lstrlen(ptr);
            }
            else if (*src == letters[2] || *src == letters[3])
            {                      /* &P or &P+num page */
                src++;
                page = 0;
                if (*src == '+')       /* &p+num case */
                {
                    src++;
                    while (isdigit(*src))
                    {
                        /* Convert to int on-the-fly*/
                        page = (10*page)+(unsigned char)(*src)-48;
                        src++;
                    }
                }

                itoa(iPageNum+page, buf, 10);
                lstrcpy((chBuff[nAlign]+nIndex[nAlign]), buf);
                nIndex[nAlign] += lstrlen(buf);
                src--;
            }
            else if (*src == letters[4] || *src == letters[5])
            {                      /* &t time */
#if 1
                GetDateTimeWrapper(buf, (LPSTR)NULL);
                lstrcpy((chBuff[nAlign]+nIndex[nAlign]), buf);
                nIndex[nAlign] += lstrlen(buf);
#else
                    ptr = asctime(newtime);
            
                    /* extract time */
                    strncpy(chBuff[nAlign]+nIndex[nAlign], ptr+11, 8);
                    nIndex[nAlign] += 8;
#endif
            }
            else if (*src == letters[6] || *src == letters[7])
            {                      /* &d date */
#if 1
                GetDateTimeWrapper((LPSTR)NULL, buf);
                lstrcpy((chBuff[nAlign]+nIndex[nAlign]), buf);
                nIndex[nAlign] += lstrlen(buf);
#else
                ptr = asctime(newtime);

                /* extract day month day */
                strncpy(chBuff[nAlign]+nIndex[nAlign], ptr, 11);
                nIndex[nAlign] += 11;

                /* extract year */
                strncpy(chBuff[nAlign]+nIndex[nAlign], ptr+20, 4);
                nIndex[nAlign] += 4;
#endif
            }
            else if (*src == '&')       /* quote a single & */
            {               
                chBuff[nAlign][nIndex[nAlign]]='&';
                nIndex[nAlign] += 1;
            }
            /* Set the alignment for whichever has last occured. */
            else if (*src == letters[8] || *src == letters[9])  /* &c center */
                nAlign=1;
            else if (*src == letters[10] || *src == letters[11])/* &r right */
                nAlign=2;
            else if (*src == letters[12] || *src == letters[13])/* &d date */
                nAlign=0;

            src++;
        }
    }
    /* Make sure all strings are null-terminated. */
    for (nAlign=0; nAlign<3; nAlign++)
        chBuff[nAlign][nIndex[nAlign]]=0;

    /* Initialize Header/Footer string */
    for (nx=0; nx<xCharPage; nx++)
        *(szHeadFoot+nx)=32;

    /* Copy Left aligned text. */
    for (nx=0; nx < nIndex[0]; nx++)
        *(szHeadFoot+nx)=chBuff[0][nx];

    /* Calculate where the centered text should go. */
    foo=(xCharPage-nIndex[1])/2;
    for (nx=0; nx<nIndex[1]; nx++)
        *(szHeadFoot+foo+nx)=(char)chBuff[1][nx];

    /* Calculate where the right aligned text should go. */
    foo=xCharPage-nIndex[2];
    for (nx=0; nx<nIndex[2]; nx++)
        *(szHeadFoot+foo+nx)=(char)chBuff[2][nx];

    return lstrlen(szHeadFoot);
}

/*
 * convert floating point strings (like 2.75 1.5 2) into number of pixels
 * given the number of pixels per inch
 */
NOEXPORT long atopix(
    char *ptr, 
    int pix_per_in)
{
    char *dot_ptr;
    char sz[20];
    int decimal;

    lstrcpy(sz, ptr);

    dot_ptr = strchr(sz, szDec[0]);

    if (dot_ptr)
    {
        *dot_ptr++ = 0;        /* terminate the inches */
        if (*(dot_ptr + 1) == 0)
        {
            *(dot_ptr + 1) = '0';   /* convert decimal part to hundredths */
        }
        *(dot_ptr + 2) = 0;
        decimal = ((int)(atol(dot_ptr) * pix_per_in)) / 100;    /* first part */
    }
    else
        decimal = 0;        /* there is not fraction part */

    return (atol(sz) * pix_per_in) + decimal;     /* second part */
}

/* ** GetPrinterDc()
        Get Dc for current device on current output port according to
        info in win.ini.
            returns
                DC > 0 if success
                error code <= 0 if failure

            error codes (to be extended):
	    	0  CreateDC failed (memory?)
                -1 error reading user profile
*/
int FAR GetPrinterDC(void)
{
    extern BOOL bPrinterSetupDone;  
    LPDEVMODE lpDevMode;
    LPDEVNAMES lpDevNames;

    if(!PD.hDevNames){ /* Retrieve default printer if none selected. */
    	PD.Flags = PD_RETURNDEFAULT|PD_PRINTSETUP;
	PrintDlg(&PD);
    }

    if (!PD.hDevNames)
    	return -1;

    lpDevNames  = (LPDEVNAMES)GlobalLock(PD.hDevNames);

    if (PD.hDevMode)
	lpDevMode = (LPDEVMODE)GlobalLock(PD.hDevMode);
    else
    	lpDevMode = NULL;
    
    /*  For pre 3.0 Drivers,hDevMode will be null  from Commdlg so lpDevMode 
     *	will be NULL after GlobalLock()
     */

    PD.hDC = CreateDC((LPSTR)lpDevNames+lpDevNames->wDriverOffset,
                           (LPSTR)lpDevNames+lpDevNames->wDeviceOffset,
			   (LPSTR)lpDevNames+lpDevNames->wOutputOffset,
			   lpDevMode);
    GlobalUnlock(PD.hDevNames);

    if (PD.hDevMode)
        GlobalUnlock(PD.hDevMode);

    return PD.hDC;
}
