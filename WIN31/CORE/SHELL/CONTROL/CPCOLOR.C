/*

cpcolor.c
contained in Control Panel

This file holds all the code for the items concerning color.:

*/

#define OEMRESOURCE 1
#define WIN31 1
#include "control.h"

#define SSN_SETFOCUS 1
#define SSN_KILLFOCUS 2

#define UPARROW 1
#define DOWNARROW 0

#define NUMSCHEMES 2
#define MAX_SCHEMESIZE 190
#define COLORBOXES 64
#define NUM_X_BOXES 8
#define BOX_X_MARGIN 5
#define BOX_Y_MARGIN 5

extern DWORD rainbowRGB;

/* External Function prototypes */

extern void RGBtoHLS (DWORD);
extern void FAR SetRGBEdit (short);
extern void FAR SetHLSEdit (short);
extern void FAR ChangeColorSettings (DWORD);
extern LONG CALLBACK WantArrows (HWND,unsigned,WORD,LONG);
extern BOOL CALLBACK RainbowDlg (HWND,unsigned,WORD,LONG);

/* Function prototypes */

BOOL NEAR SetupScreenDiagram (HWND);
BOOL NEAR InitTuning (void);
BOOL NEAR InitColor (HWND);
void NEAR ColorPaint (HWND,HDC,LPRECT);
void NEAR StoreToWin (void);
void NEAR PaintElement (HDC,short);
void NEAR PASCAL UpdateScheme (void);

extern FARPROC lpprocStatic;

extern HWND hwndColor;
extern HWND hRainbowDlg;

extern WORD wFontHeight;

char szDisplay[] = "DISPLAY";

BYTE fChanged;
DWORD currentRGB;
short nElementIndex;
short nDriverColors;

DWORD lPrevColors[COLORDEFS];         /* system colors, RGB, on entry */
DWORD lCurColors[COLORDEFS];         /* current test colors */
DWORD rgbBoxColor[COLORBOXES];
DWORD rgbBoxColorDefault[COLORBOXES] = {
 0x8080FF, 0x80FFFF, 0x80FF80, 0x80FF00, 0xFFFF80, 0xFF8000, 0xC080FF, 0xFF80FF,
 0x0000FF, 0x00FFFF, 0x00FF80, 0x40FF00, 0xFFFF00, 0xC08000, 0xC08080, 0xFF00FF,
 0x404080, 0x4080FF, 0x00FF00, 0x808000, 0x804000, 0xFF8080, 0x400080, 0x8000FF,
 0x000080, 0x0080FF, 0x008000, 0x408000, 0xFF0000, 0xA00000, 0x800080, 0xFF0080,
 0x000040, 0x004080, 0x004000, 0x404000, 0x800000, 0x400000, 0x400040, 0x800040,
 0x000000, 0x008080, 0x408080, 0x808080, 0x808040, 0xC0C0C0, 0x400040, 0xFFFFFF,
 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF,
 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF
 };

RECT rColorBox[COLORBOXES];
short nCurBox, nCurDsp, nCurMix;
short nBoxHeight, nBoxWidth;

WORD ElementLBItems[COLORDEFS] = {
  BACKGROUND,
  MDIWINDOW,
  CLIENT,
  CLIENTTEXT,
  MENUBAR,
  MENUTEXT,
  MYCAPTION,
  CAPTION2,
  CAPTIONTEXT,
  CAPTION2TEXT,
  BORDER,
  BORDER2,
  WINDOWFRAME,
  SCROLLBARS,
  BUTTONFACE,
  BUTTONSHADOW,
  BUTTONTEXT,
  BUTTONHIGHLIGHT,
  GRAYTEXT,
  HIGHLIGHT,
  HIGHLIGHTTEXT,
} ;


int   Xlat[COLORDEFS] = {         /* translates from combobox itemdata to system */
                         COLOR_BACKGROUND,
                         COLOR_APPWORKSPACE,
                         COLOR_WINDOW,
                         COLOR_WINDOWTEXT,
                         COLOR_MENU,
                         COLOR_MENUTEXT,
                         COLOR_ACTIVECAPTION,
                         COLOR_INACTIVECAPTION,
                         COLOR_CAPTIONTEXT,
                         COLOR_ACTIVEBORDER,
                         COLOR_INACTIVEBORDER,
                         COLOR_WINDOWFRAME,
                         COLOR_SCROLLBAR,
                         COLOR_BTNFACE,
                         COLOR_BTNSHADOW,
                         COLOR_BTNTEXT,
                         COLOR_GRAYTEXT,
                         COLOR_HIGHLIGHT,
                         COLOR_HIGHLIGHTTEXT,
                         COLOR_INACTIVECAPTIONTEXT,
                         COLOR_BTNHIGHLIGHT
                        };

char  *pszWinStrings[COLORDEFS] = {
                         "Background",
                         "AppWorkspace",
                         "Window",
                         "WindowText",
                         "Menu",
                         "MenuText",
                         "ActiveTitle",
                         "InactiveTitle",
                         "TitleText",
                         "ActiveBorder",
                         "InactiveBorder",
                         "WindowFrame",
                         "Scrollbar",
                         "ButtonFace",
                         "ButtonShadow",
                         "ButtonText",
                         "GrayText",
                         "Hilight",
                         "HilightText",
                         "InactiveTitleText",
                         "ButtonHilight"
                        };

extern char szColors[];
extern char szSpace[];
char szColorSchemes[] = "color schemes";
char szCurrent[]      = "current";
char szCustomColors[] = "Custom Colors";
char szEqual[]        = "=";
char szOEMBIN[]       = "OEMBIN";	/* Resource from display driver */
char szColorA[]       = "ColorA";

char szSchemeName[MAX_SCHEMESIZE];

HWND hElementList;
HWND hSchemeList;
HWND hSamples;
HWND hSave;
HWND hBox1, hCustom1;

RECT Orig;

BOOL bTuning;

char szActive[40], szInactive[40], szMenu[40], szWindow[40],szGrayText[40],
     szHighlightText[40];

short cyCaption, cyBorder, cyIcon, cyMenu, cyVScroll, cyVThumb;
short cxVScroll, cxBorder, cxSize;

RECT rSamples, rSamplesCapture;
RECT rBorderLeft, rBorderTop, rBorderRight, rBorderBottom;
RECT rBorderLeftFrame, rBorderTopFrame, rBorderRightFrame, rBorderBottomFrame;
RECT rBorderOutline, rBorderInterior;
RECT rBorderOutline2, rBorderInterior2;
RECT rBorderLeft2, rBorderTop2, rBorderRight2, rBorderBottom2;
RECT rBorderTopFrame2, rBorderRightFrame2;
RECT rBorderLeftFrame2, rBorderBottomFrame2;
RECT rCaptionLeft, rCaptionText, rCaptionRight;
RECT rCaptionLeft2, rCaptionText2, rCaptionRight2;
RECT rMenuBar, rMenuFrame, rMenuBar2, rMenuFrame2, rMenuText;
RECT rUpArrow, rScroll, rDownArrow;
RECT rScrollFrame;
RECT rMDIWindow2;
RECT rMDIWindow, rClient, rClientFrame, rClientText;
RECT rButton;
RECT rPullDown,rPullInside,rGrayText,rHighlight;
HRGN hIconRgn = NULL;

POINT ptMenuText, ptTitleText, ptTitleText2;

extern HBITMAP hUpArrow, hDownArrow;
extern HDC hDCBits;

extern short CharHeight, CharWidth; /* in screen coordinates */
extern short CharExternalLeading, CharDescent;


BOOL RemoveMsgBox(hWnd, lpStr1, wString)
HWND hWnd;
LPSTR lpStr1;
WORD  wString;
{
  char lpS[132];
  char removemsg[132];
  BOOL bRet;

  LoadString(hInst, wString, removemsg, PATHMAX);
  wsprintf( lpS, removemsg, (LPSTR)lpStr1);
  bRet = MessageBox(hWnd, lpS, szCtlPanel, MB_YESNO | MB_ICONEXCLAMATION);
  return(bRet == IDYES);
}

/* hexatol converts an asciz string representing a hexidecimal number
   into an unsigned long.  This routine assumes that the string is NULL
   terminated immediately after the number.  Overflow is not checked,
   and naturally it will only return values of 0xFFFFFFFF or less.
NOTE:  The characters in the string other than 0-9 and A-F will be altered
*/


DWORD NEAR hexatol(unsigned char FAR *psz)
{
  DWORD dwRetval = 0;
  unsigned char addval;

  while (*psz)
    {
      addval = 0xF0;
      if (*psz >= '0')
        {
          if (*psz <= '9')
              addval = *psz - (unsigned char) '0';
          else if ((*psz &= 0xDF) >= 'A')     /* To uppercase */
            {
              if (*psz <= 'F')
                  addval = *psz - (unsigned char) 'A' + (unsigned char) 10;
            }
        }
      if (addval & 0xF0)   /* Non hex character encountered */
          break;

      dwRetval <<= 4;                        /* dwRetval *= 16 */
      dwRetval |= addval;
      psz++;
    }
  return(dwRetval);
}

void NEAR PASCAL HiLiteBox(HDC hDC, short nBox, short fStyle)
{
  RECT Rect;
  HBRUSH hBrush;

  CopyRect(&Rect, rColorBox + nBox);
  Rect.left--, Rect.top--, Rect.right++, Rect.bottom++;
  if (hBrush=CreateSolidBrush((fStyle & 1) ? 0L : GetSysColor(COLOR_WINDOW)))
    {
      FrameRect(hDC, &Rect, hBrush);
      DeleteObject(hBrush);
    }
  return;
}

void NEAR PASCAL ChangeBoxSelection(short nNewBox)
{
  HDC hDC;

  hDC = GetDC(hwndColor);
  HiLiteBox(hDC, nCurBox, 0);
  HiLiteBox(hDC, nNewBox, 1);
  ReleaseDC(hwndColor, hDC);
  currentRGB = rgbBoxColor[nNewBox];
  return;
}

void NEAR PASCAL ChangeBoxFocus(short nNewBox)
{
  HDC hDC;
  RECT Rect;
  short *nCur = (nNewBox < (COLOR_CUSTOM1 - COLOR_BOX1)) ? &nCurDsp : &nCurMix;

  hDC = GetDC(hwndColor);
  CopyRect(&Rect, rColorBox + *nCur);
  InflateRect(&Rect, 3, 3);
  DrawFocusRect(hDC, &Rect);
  CopyRect(&Rect, rColorBox + (*nCur = nNewBox));
  InflateRect(&Rect, 3, 3);
  DrawFocusRect(hDC, &Rect);
  ReleaseDC(hwndColor, hDC);
  return;
}

/* Update Box Shown */
void NEAR PASCAL ChangeColorBox(DWORD dwRGBcolor)
{
  short nBox;

  for (nBox = 0; nBox < COLORBOXES; nBox++)
    {
      if (rgbBoxColor[nBox] == dwRGBcolor)
          break;
    }
  if (nBox >= COLORBOXES)
    {
/* Color Not Found.  Now What Should We Do? */
    }
  else
    {
      ChangeBoxSelection(nBox);
      nCurBox = nBox; 
    }
  return;
}

void RetractComboBox()
{
  HWND hFocus = GetFocus();

  if ((hFocus == hElementList) || (hFocus == hSchemeList))
    {
      SendMessage(hFocus, CB_SHOWDROPDOWN, FALSE, 0L);
    }
  return;
}

BOOL NEAR PASCAL ColorSchemeMatch(HDC hDC, LPSTR pszScheme)
{
  short i;
  DWORD lColor;

  if (!(*pszScheme))
      return(FALSE);
#ifdef DBCS
  while (*pszScheme != '=')
      pszScheme = AnsiNext(pszScheme);
#else
  while (*++pszScheme != '=')
      ;
#endif
  *pszScheme++ = '\0';                  /* NULL terminate scheme name */
  for (i = 0; i < COLORDEFS; i++)
    {
      lColor = hexatol(pszScheme);
      switch (i)
        {
          case MENUBAR:
          case MENUTEXT:
          case CAPTIONTEXT:
          case CLIENT:
          case CLIENTTEXT:
          case WINDOWFRAME:
          case GRAYTEXT:
          case HIGHLIGHT:
          case HIGHLIGHTTEXT:
          case BUTTONFACE:
          case BUTTONTEXT:
          case CAPTION2TEXT:
            lColor = GetNearestColor(hDC, lColor);
            break;
        }
      if (lCurColors[i] != lColor)
          return(FALSE);
#ifdef DBCS
      while (*pszScheme && (*pszScheme != ','))
          pszScheme = AnsiNext(pszScheme);
      pszScheme = AnsiNext(pszScheme);
#else
      while (*pszScheme && (*pszScheme++ != ','))
          ;
#endif
    }
  return(TRUE);
}

short NEAR PASCAL SchemeSelection(LPSTR pszScheme)
{
  short i,j;

#ifdef DBCS
  while (*pszScheme && *pszScheme != '=' )
      pszScheme=AnsiNext(pszScheme);
  pszScheme=AnsiNext(pszScheme);
  for (i = 0; *pszScheme && i < COLORDEFS; i++)
    {
      lCurColors[i] = hexatol(pszScheme);
      while (*pszScheme && (*pszScheme != ','))
          pszScheme=AnsiNext(pszScheme);
      pszScheme=AnsiNext(pszScheme);
    }

  /* The following added by C. Stevens, Sept 90.  This code checks to
     see if the schemes were created before version 3.1 */

  if (i != COLORDEFS) {
     for (j = i; j < COLORDEFS; j++) 
        lCurColors[i] = GetSysColor (Xlat[i]);
     UpdateScheme();
  }

#else
  while (*pszScheme && (*pszScheme++ != '='))
      ;
  for (i = 0; *pszScheme && i < COLORDEFS; i++)
    {
      lCurColors[i] = hexatol(pszScheme);
      while (*pszScheme && (*pszScheme++ != ','))
          ;
    }

  /* The following added by C. Stevens, Sept 90.  This code checks to
     see if the schemes were created before version 3.1 */

  if (i != COLORDEFS) {
     for (j = i; j < COLORDEFS; j++) 
        lCurColors[i] = GetSysColor (Xlat[i]);
     UpdateScheme();
  }

#endif
  if (bTuning)
    {
      currentRGB = lCurColors[nElementIndex];
      ChangeColorBox(currentRGB);
    }
  
  InvalidateRect(hwndColor,&rSamples,FALSE);

  return(1);
}

/* The following function updates a colour scheme to include all the 
   user configurable colour settings.  This is used to convert a colour
   scheme from the 3.0 format to the 3.1 format.  C. Stevens, Sept 90 */

void NEAR PASCAL UpdateScheme()
{
   LPSTR pszScan;
   char szNew[MAX_SCHEMESIZE];
   int temp;
   short id;

   /* Get scheme name */

   if (temp = (short) SendMessage (hSchemeList,CB_GETCURSEL,0,0L)) {
      SendMessage (hSchemeList,CB_GETLBTEXT,temp,(LONG)(LPSTR) szSchemeName);

   pszScan = szSchemeName;

#ifdef DBCS
      while (*(pszScan = AnsiNext (pszScan)) != '=')
			;
#else
      while (*++pszScan != '=')
         ;
#endif
   }

   *pszScan = '\0';
                  
   /* Add the '=' to be certain we get the right one */

   lstrcpy( szNew,  szSchemeName);
   lstrcat( szNew,  szEqual);

   /* Get string id in list box and delete it */

   if ((id = (short) SendMessage (hSchemeList,CB_FINDSTRING,
                                  -1, (LONG)(LPSTR) szNew)) != CB_ERR)
      SendMessage (hSchemeList, CB_DELETESTRING, id, 0L);
                    
   /* Generate new scheme string for 3.1 format */

   for (temp = 0, pszScan = szNew;temp < COLORDEFS; temp++) {
      wsprintf ( pszScan, "%lX,",lCurColors[temp]);
      pszScan += lstrlen ( pszScan);
   }
             
   /* chop last comma */
            
   szNew[lstrlen ( szNew) - 1] = '\0';

   /* Write to CONTROL.INI */

   WritePrivateProfileString ( szColorSchemes,
                               szSchemeName,
                               szNew, pszCtlIni);

   /* Store string in list box */

   lstrcat( szSchemeName, szEqual);
   lstrcat( szSchemeName, szNew);
   temp = (short) SendMessage(hSchemeList,(id == CB_ERR) ? CB_ADDSTRING : 
                              CB_INSERTSTRING,id,(LONG)(LPSTR) szSchemeName);
   SendMessage (hSchemeList,CB_SETCURSEL,temp,0L);
}

BOOL CALLBACK SaveScheme(HWND hDlg, unsigned message, WORD wParam, LONG lParam)
{
  char szRHS[MAX_SCHEMESIZE], szTemp[MAX_SCHEMESIZE];
  short i;

  switch (message)
    {
      case WM_INITDIALOG:
        HourGlass(TRUE);
#if UNIQUENAME
        *szRHS = 'A';    /* set it to anything non-zero */
        i = 1;
        while (*szRHS)
          {
            wsprintf(szSchemeName, "Scheme %d", i++);

            GetPrivateProfileString(szColorSchemes, szSchemeName,
                                       MYNUL, szRHS, (short) MAX_SCHEMESIZE,
                                        pszCtlIni);
          }
#endif
        SetDlgItemText(hDlg, COLOR_SAVE,  szSchemeName);
        SendDlgItemMessage(hDlg, COLOR_SAVE, EM_SETSEL, 0, 0x7FFF0000);
        SendDlgItemMessage(hDlg, COLOR_SAVE, EM_LIMITTEXT, 32, 0L);
        EnableWindow(GetDlgItem(hDlg, IDOK), szSchemeName[0] != '\0');
        HourGlass(FALSE);
        return(TRUE);
        break;

      case WM_COMMAND:
        switch(wParam)
          {
            case COLOR_SAVE:
              if (HIWORD(lParam) == EN_CHANGE)
                {
                  EnableWindow(GetDlgItem(hDlg, IDOK), 
                            GetDlgItemText(hDlg, COLOR_SAVE,  szRHS, 2));
                }
              break;

	    case IDD_HELP:
	      goto DoHelp;

            case IDOK:
              GetDlgItemText(hDlg, COLOR_SAVE,  szRHS, MAX_SCHEMESIZE);
              StripBlanks(szRHS);
              if (*strscan(szRHS, "="))
                {
                  i = SCHEMEERR + 2;
                }
              else if ((*strscan(szRHS, "[")) || (*strscan(szRHS, "]")))
                {
                  i = SCHEMEERR + 3;
                }
              else if (!(*szRHS))
                {
                  i = SCHEMEERR + 4;
                }
              else
                {
                  LoadString(hInst, COLOR+COLORSCHEMES, szTemp, 
                             MAX_SCHEMESIZE);
                  if (!lstrcmpi(szRHS, szTemp))
                    i = SCHEMEERR + 1;
                  else
                    i = 0;
                }
              if (i)
                {
                  if (!LoadString(hInst, COLOR + i, szRHS, MAX_SCHEMESIZE))
                      ErrMemDlg(hDlg);
                  else
                    {
                      MessageBox(hDlg, szRHS, szCtlPanel, MB_OK | MB_ICONINFORMATION);
                    }
                  break;
                }
              lstrcpy( szSchemeName,  szRHS);

	      // fall through...

            case IDCANCEL:
              EndDialog(hDlg, wParam);
              return(TRUE);
          }
	default:
       	  if (message == wHelpMessage) {
DoHelp:
	     CPHelp(hDlg);

	     return TRUE;
	  } else
	     return FALSE;

    }
  return (FALSE);                           /* Didn't process a message    */
}

int FAR PASCAL ColorStringFunc(LPSTR pszScheme)
{
  LPSTR psz = pszScheme;

#ifdef DBCS
  while (*psz != '=' && *psz)
      psz=AnsiNext(psz);
#else
  while ((*psz != '=') && *psz)
      psz++;
#endif
  *psz = '\0';
  return(psz - pszScheme);
}

BOOL NEAR PASCAL BoxDrawItem(LPDIS lpDIS)
{
  RECT Rect;
  HBRUSH hBrush, hOldBrush;

  GetClientRect(lpDIS->hwndItem, &Rect);
  if (hBrush=CreateSolidBrush(rgbBoxColor[lpDIS->CtlID - COLOR_BOX1]))
    {
      hOldBrush = SelectObject(lpDIS->hDC, hBrush);
      Rectangle(lpDIS->hDC, Rect.left, Rect.top, Rect.right, Rect.bottom);
      if (hOldBrush)
	  SelectObject(lpDIS->hDC, hOldBrush);
      DeleteObject(hBrush);
    }
  return(TRUE);
}


BOOL NEAR PASCAL ComboDrawItem(LPDIS lpDIS, int (FAR PASCAL *lpStrFunc)(LPSTR))
{
  char szEntry[MAX_SCHEMESIZE];
  short nLen;
  DWORD dwRGBBkGnd, dwRGBText;

  if ((!(lpDIS->itemAction & (ODA_SELECT | ODA_FOCUS | ODA_DRAWENTIRE))) || (lpDIS->itemID == -1))
      return FALSE;

  SendMessage(lpDIS->hwndItem, CB_GETLBTEXT, lpDIS->itemID, (LONG)(LPSTR)szEntry);
  nLen = (*lpStrFunc)((LPSTR)szEntry);

  if (lpDIS->itemAction & (ODA_DRAWENTIRE | ODA_SELECT))
    {
      if (lpDIS->itemState & ODS_SELECTED)
        {
          dwRGBBkGnd = SetBkColor(lpDIS->hDC, GetSysColor(COLOR_HIGHLIGHT));
          dwRGBText = SetTextColor(lpDIS->hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
        }

      ExtTextOut(lpDIS->hDC, lpDIS->rcItem.left, lpDIS->rcItem.top, 
  	    ETO_CLIPPED | ETO_OPAQUE, &lpDIS->rcItem, szEntry, nLen, 0L);

      if (lpDIS->itemState & ODS_SELECTED)
        {
          SetBkColor(lpDIS->hDC, dwRGBBkGnd);
          SetTextColor(lpDIS->hDC, dwRGBText);
        }

      if (lpDIS->itemState & ODS_FOCUS)
          lpDIS->itemAction |= ODA_FOCUS;
    }

  if (lpDIS->itemAction & ODA_FOCUS)
    {
      InflateRect(&lpDIS->rcItem, 1, 1);
      DrawFocusRect(lpDIS->hDC, &lpDIS->rcItem);
    }
  return TRUE;
}


BOOL NEAR PASCAL ColorKeyDown(short wParam, short FAR *id)
{
  short temp;

  temp = GetWindowWord(GetFocus(), GWW_ID);
  if (temp == COLOR_BOX1)
      temp = nCurDsp;
  else if (temp == COLOR_CUSTOM1)
      temp = nCurMix;
  else
      return(FALSE);

  switch (wParam)
    {
      case VK_UP:
        if (temp >= (COLOR_CUSTOM1 - COLOR_BOX1 + NUM_X_BOXES))
            temp -= NUM_X_BOXES;
        else if ((temp < COLOR_CUSTOM1 - COLOR_BOX1) &&
                                                    (temp >= NUM_X_BOXES))
            temp -= NUM_X_BOXES;
        break;

#if 1
      case VK_HOME:
        if (temp == nCurDsp)
            temp = 0;
        else
            temp = COLOR_CUSTOM1 - COLOR_BOX1;
        break;

      case VK_END:
        if (temp == nCurDsp)
            temp = nDriverColors - 1;
        else
            temp = COLORBOXES - 1;
        break;
#endif

      case VK_DOWN:
        if (temp < (COLOR_CUSTOM1 - COLOR_BOX1 - NUM_X_BOXES))
            temp += NUM_X_BOXES;
        else if ((temp >= (COLOR_CUSTOM1 - COLOR_BOX1))
               && (temp < (COLORBOXES - NUM_X_BOXES)))
            temp += NUM_X_BOXES;
        break;

      case VK_LEFT:
        if (temp % NUM_X_BOXES)
            temp--;
        break;

      case VK_RIGHT:
        if (!(++temp % NUM_X_BOXES))
            --temp;
        break;
    }
/* if we've received colors from the driver, make certain the arrow would
   not take us to an undefined color */
  if ((temp >= nDriverColors) && (temp < COLOR_CUSTOM1 - COLOR_BOX1))
      temp = nCurDsp;
  *id = temp;
  return((temp != nCurDsp) && (temp != nCurMix));
}

short NEAR PASCAL ElementFromPt(POINT pt)
{
  short nElement;
  static int dButtonToggle = 0;
  static int dHighlightToggle = 0;

  if (PtInRect( &rMDIWindow, pt)
           || PtInRect( &rMDIWindow2, pt))
    {
      if (PtInRect( &rClient, pt))
        {
          if (PtInRect( &rClientText, pt)) {
              nElement = CLIENTTEXT;

          /* This next code added by C. Stevens, Sept 90.  Check for
             hit in sample pushbutton, elements of pulldown menu. */

          } else if (PtInRect ( &rButton,pt)) {

              /* Toggle between Button Face, Button Shadow, Button
                 Text, and Button Highlight selection */

              nElement = BUTTONFACE + dButtonToggle;
              dButtonToggle++;

               /* Cluge added so we don't have to put BUTTONHIGHLIGHT next to
                  the other button elements.  This is so people with older
                  versions of 3.1 can be compatible */

               if (dButtonToggle == BUTTONTEXT - BUTTONFACE + 1)
                  dButtonToggle = BUTTONHIGHLIGHT - BUTTONFACE;
               else if (dButtonToggle == BUTTONHIGHLIGHT - BUTTONFACE + 1)
                  dButtonToggle = 0;
          } else {
              nElement =  CLIENT;
          } 
        }
      else if (PtInRect ( &rPullDown,pt)) {

         /* Determine if hit is in Gray Text or Highlighted Text area */

         if (PtInRect ( &rGrayText,pt)) {
            nElement = GRAYTEXT;
         } else {

            /* Toggle between Highlight and Highlighted Text selection */

            nElement = HIGHLIGHT + dHighlightToggle;
            dHighlightToggle = (dHighlightToggle + 1) % 2;
         }
      } else {
          nElement =  MDIWINDOW;
      }
    }
  else if (PtInRect( &rMenuBar, pt) ||
                 PtInRect( &rMenuBar2, pt))
    {
      if (PtInRect( &rMenuText, pt))
          nElement =  MENUTEXT;
      else
          nElement =  MENUBAR;
    }
  else if (PtInRect( &rCaptionText, pt))
    {
      nElement =  CAPTIONTEXT;
    }
  else if (PtInRect( &rCaptionText2, pt))
    {
      nElement = CAPTION2TEXT;
    }
  else if (PtInRect( &rCaptionLeft, pt) ||
                 PtInRect( &rCaptionRight, pt))
    {
      nElement =  MYCAPTION;
    }
  else if (PtInRect( &rCaptionLeft2, pt)
                || PtInRect( &rCaptionRight2, pt)
                || PtInRect( &rCaptionText2, pt))
    {
      nElement =  CAPTION2;
    }
  else if (PtInRect( &rUpArrow, pt) ||
                PtInRect( &rDownArrow, pt))
    {
      nElement =  nElementIndex;   /* No element change */
    }
  else if (PtInRect( &rScroll, pt))
    {
      nElement =  SCROLLBARS;
    }
  else if (PtInRect( &rBorderTop, pt) ||
               PtInRect( &rBorderLeft, pt) ||
               PtInRect( &rBorderRight, pt) ||
               PtInRect( &rBorderBottom, pt))
    {
      nElement =  BORDER;
    }
  else if (PtInRect( &rBorderTop2, pt) ||
               PtInRect( &rBorderLeft2, pt) ||
               PtInRect( &rBorderRight2, pt) ||
               PtInRect( &rBorderBottom2, pt))
    {
      nElement =  BORDER2;
    }
  else if (PtInRegion(hIconRgn, pt.x, pt.y))
    {
      nElement = BACKGROUND;
    }
  else
    {
      nElement = WINDOWFRAME;
    }
  return(nElement);
}

void NEAR PASCAL PaintBox(HDC hDC, short i)
{
  HBRUSH hBrush, hOldBrush;

  if ((i < COLOR_CUSTOM1 - COLOR_BOX1) && (i >= nDriverColors))
      return;

  if (hBrush=CreateSolidBrush(rgbBoxColor[i]))
    {
      hOldBrush = SelectObject(hDC, hBrush);
      Rectangle(hDC, rColorBox[i].left, rColorBox[i].top,
	    rColorBox[i].right, rColorBox[i].bottom);

      /* Dont forget to outline the rectangle if it is the currently selected
	 one */

      if (i == nCurBox)
	  HiLiteBox (hDC,nCurBox,1);

      if (hOldBrush)
	  SelectObject(hDC, hOldBrush);
      DeleteObject(hBrush);
    }

  return;
}


/* Color Dialog */

BOOL CALLBACK ColorDlg(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
  BOOL bTemp;
  int temp;
  char szTemp[81];
  char szNew[MAX_SCHEMESIZE];
  LPSTR pszScan;
  PAINTSTRUCT ps;
  HDC hDC;
  TEXTMETRIC TM;
  RECT Rect;
  short id;
  short nNewIndex;
  BOOL bUpdateExample = FALSE;
  HWND hPointWnd;

  switch (message)
    {
      case WM_INITDIALOG:
       /* change cursor to hourglass */
          HourGlass(TRUE);

          bTemp = InitColor(hDlg);
          bTuning = FALSE;

        /* change cursor back to arrow */
          HourGlass(FALSE);

          if (!bTemp)
            {
              return(FALSE);
              break;                     /* ERROR EXIT */
            }

          break;

      case WM_DESTROY:
	  break;

      case WM_MOVE:
          DeleteObject(hIconRgn);
	  hIconRgn = NULL;
          SetupScreenDiagram(hDlg);
          break;

      case CP_SETFOCUS:
        if (LOWORD(lParam) == hBox1)
            temp = nCurDsp;
        else if (LOWORD(lParam) == hCustom1)
            temp = nCurMix;
        else
            return(FALSE);
        hDC = GetDC(hwndColor);

        CopyRect(&Rect, rColorBox + temp);
        InflateRect(&Rect, 3, 3);
        DrawFocusRect(hDC, &Rect);

        HiLiteBox(hDC, temp, (nCurBox == temp) ? 3 : 2);
        ReleaseDC(hwndColor, hDC);
        break;

      case CP_KILLFOCUS:
        if (!hwndColor)  /* If we've already closed, don't bother */
            break;
        if (LOWORD(lParam) == hBox1)
            temp = nCurDsp;
        else if (LOWORD(lParam) == hCustom1)
            temp = nCurMix;
        else
            return(FALSE);
        hDC = GetDC(hwndColor);

        CopyRect(&Rect, rColorBox + temp);
        InflateRect(&Rect, 3, 3);
        DrawFocusRect(hDC, &Rect);

        HiLiteBox(hDC, temp, (nCurBox == temp) ? 1 : 0);
        ReleaseDC(hwndColor, hDC);
        break;

      case WM_RBUTTONDOWN:
        break;

/* Dialog Boxes don't receive MOUSEMOVE unless mouse is captured */

      case WM_MOUSEMOVE:
        if (!bMouseCapture)    /* if mouse isn't captured, break */
            break;

      case WM_LBUTTONDOWN:

      /* The double click case added by C. Stevens Sept 90 to allow
         button and menu items to toggle correctly */

      case WM_LBUTTONDBLCLK:
        if (PtInRect( &rSamples, MAKEPOINT(lParam)))
          {
            if (!bTuning)
              {
                return(FALSE);
              }
            nNewIndex = ElementFromPt(MAKEPOINT(lParam));
            if (nNewIndex != nElementIndex)
	      {
		nElementIndex = nNewIndex;

		for (nNewIndex=0; nNewIndex<COLORDEFS-1; ++nNewIndex)
		    if (ElementLBItems[nNewIndex] == (WORD)nElementIndex)
			break;

                SendMessage(hElementList, CB_SETCURSEL, nNewIndex, 0L);
              }
            if (message == WM_LBUTTONDOWN)
              {
                RetractComboBox();
              } 
            SetCapture(hDlg);
            ClipCursor( &rSamplesCapture);
            bMouseCapture = TRUE;
          }
        else
          {
            if (LOWORD(lParam) < (WORD) rColorBox[0].left)
                return(TRUE);

            hPointWnd = ChildWindowFromPoint(hDlg, MAKEPOINT(lParam));
            if (hPointWnd == hBox1)
              {
                Rect.top = rColorBox[0].top;
                Rect.left = rColorBox[0].left;
                Rect.right = rColorBox[COLOR_CUSTOM1 - COLOR_BOX1 - 1].right
                                                                 + BOX_X_MARGIN;
                Rect.bottom = rColorBox[COLOR_CUSTOM1 - COLOR_BOX1 - 1].bottom
                                                                 + BOX_Y_MARGIN;
                temp = (COLOR_CUSTOM1 - COLOR_BOX1) / NUM_X_BOXES;
                id = 0;
              }
            else if (hPointWnd == hCustom1)
              {
                Rect.top = rColorBox[COLOR_CUSTOM1 - COLOR_BOX1].top;
                Rect.left = rColorBox[COLOR_CUSTOM1 - COLOR_BOX1].left;
                Rect.right = rColorBox[COLORBOXES - 1].right + BOX_X_MARGIN;
                Rect.bottom = rColorBox[COLORBOXES - 1].bottom + BOX_Y_MARGIN;
                temp = (COLOR_CUSTOM16 - COLOR_CUSTOM1 + 1) / NUM_X_BOXES;
                id = COLOR_CUSTOM1 - COLOR_BOX1;
              }
            else
              {
                return(FALSE);
              }

            if (hPointWnd != GetFocus())
                SetFocus(hPointWnd);

/* We make this one extra check because the window is larger than the set of
 * available colors, so we just make sure the point is in the expected set.
 */
            if (!PtInRect( &Rect, MAKEPOINT(lParam)))
                return(TRUE);

            if (((LOWORD(lParam) - Rect.left) % nBoxWidth) >= (WORD)
                                                    (nBoxWidth - BOX_X_MARGIN))
                break;
            if (((HIWORD(lParam) - Rect.top) % nBoxHeight) >= (WORD)
                                                    (nBoxHeight - BOX_Y_MARGIN))
                break;

            id += ((HIWORD(lParam) - Rect.top) * temp / (Rect.bottom - Rect.top)) * NUM_X_BOXES;
            id += (LOWORD(lParam) - Rect.left) * NUM_X_BOXES /
                                                       (Rect.right - Rect.left);

            if ((id < nDriverColors) || (id >= COLOR_CUSTOM1 - COLOR_BOX1))
              {
                if (hRainbowDlg && (wParam & MK_CONTROL))
                  {
                    ChangeColorSettings(rainbowRGB = rgbBoxColor[id]);
                    SetHLSEdit(0);
                    SetRGBEdit(0);
                    bUpdateExample = FALSE;
                  }
                else if (wParam & MK_SHIFT)
                  {
                    ChangeBoxFocus(id);
                    bUpdateExample = TRUE;
                  }
                else
                  {
                    ChangeBoxSelection(id);
                    nCurBox = id; 
                    ChangeBoxFocus(id);
                    if (id >= COLOR_CUSTOM1 - COLOR_BOX1)
                        nCurMix = nCurBox;
                    else
                        nCurDsp = nCurBox;
                    currentRGB = rgbBoxColor[nCurBox];
                    bUpdateExample = TRUE;
                  }
                hDC = GetDC(hDlg);
                PaintBox(hDC, nCurDsp);
                PaintBox(hDC, nCurMix);
                ReleaseDC(hDlg, hDC);
              }
          }
        break;

      case WM_LBUTTONUP:
        if (bMouseCapture)
          {
            bMouseCapture = FALSE;
            SetCapture(NULL);
            ClipCursor( NULL);
            if (PtInRect( &rSamples, MAKEPOINT(lParam)))
              {
                ChangeColorBox(currentRGB = lCurColors[nElementIndex]);
              }
          }
        break;

      case WM_CHAR:
        if (wParam == VK_SPACE)
          {
            if (GetFocus() == hBox1)
                temp = nCurDsp;
            else if (GetFocus() == hCustom1)
                temp = nCurMix;
            else
              return(FALSE);
            if (hRainbowDlg && (GetKeyState(VK_CONTROL) & 0x80))
              {
                ChangeColorSettings(rainbowRGB = rgbBoxColor[temp]);
                bUpdateExample = FALSE;
              }
            else
              {
                ChangeBoxSelection(temp);
                nCurBox = temp; 
                bUpdateExample = TRUE;
              }
          }
        break;

      case WM_KEYDOWN:
        if (ColorKeyDown(wParam, &temp))
          {
            ChangeBoxFocus(temp);
          }
        break;

      case WM_SETFONT:
        hDC = GetDC(hDlg);
        wParam = SelectObject(hDC, wParam);
        GetTextMetrics(hDC, (LPTEXTMETRIC) &TM);
        SelectObject(hDC, wParam);
        ReleaseDC(hDlg, hDC);
        wFontHeight = (WORD) TM.tmHeight;
        break;

      case WM_MEASUREITEM:
        if (wFontHeight)
            ((LPMIS) lParam)->itemHeight = wFontHeight;
        break;

      case WM_DRAWITEM:
        if ((((LPDIS)lParam)->CtlID >= COLOR_BOX1) &&
            (((LPDIS)lParam)->CtlID - COLOR_BOX1 < COLORBOXES))
          {
            return(BoxDrawItem((LPDIS)lParam));
          }
        else
            return ComboDrawItem((LPDIS)lParam, ColorStringFunc);
        break;

      case WM_USER + 0x400:
        rgbBoxColor[nCurMix] = lParam;
        InvalidateRect(hDlg,  rColorBox + nCurMix, FALSE);
         
/* Increment the nCurBox VERTICALLY!  Foolish extra code for vertical
   instead of horizontal increment */
        if (nCurMix >= COLORBOXES - 1)
            nNewIndex = COLOR_CUSTOM1 - COLOR_BOX1;
        else if (nCurMix > (COLOR_CUSTOM8 - COLOR_BOX1))
            nNewIndex = nCurMix - 7;
        else
            nNewIndex = nCurMix + 8;
/*
        ChangeBoxFocus(nNewIndex);
*/
        nCurMix = nNewIndex;
        break;

      case WM_GETDLGCODE:
        return(DLGC_WANTALLKEYS | DLGC_WANTARROWS | DLGC_HASSETSEL);
        break;

      case WM_COMMAND:
          switch (wParam)
            {
	      case IDD_HELP:
	      	goto DoHelp;

              case PUSH_OK:
                HourGlass(TRUE);

                hDC = GetDC(hDlg);
                lCurColors[MENUBAR] = GetNearestColor(hDC, lCurColors[MENUBAR]);
                lCurColors[MENUTEXT] =GetNearestColor(hDC,lCurColors[MENUTEXT]);
                lCurColors[CAPTIONTEXT] = GetNearestColor(hDC,
                                                       lCurColors[CAPTIONTEXT]);
                lCurColors[CLIENT] = GetNearestColor(hDC, lCurColors[CLIENT]);
                lCurColors[CLIENTTEXT] = GetNearestColor(hDC,
                                                       lCurColors[CLIENTTEXT]);
                lCurColors[WINDOWFRAME] = GetNearestColor(hDC,
                                                       lCurColors[WINDOWFRAME]);
                lCurColors[GRAYTEXT] = GetNearestColor (hDC, 
                                                       lCurColors[GRAYTEXT]);
                lCurColors[HIGHLIGHT] = GetNearestColor (hDC,
                                                       lCurColors[HIGHLIGHT]);
                lCurColors[HIGHLIGHTTEXT] = GetNearestColor(hDC,
                                                   lCurColors[HIGHLIGHTTEXT]);
                lCurColors[BUTTONFACE] = GetNearestColor (hDC,
                                                      lCurColors[BUTTONFACE]);
                lCurColors[BUTTONTEXT] = GetNearestColor (hDC,
                                                      lCurColors[BUTTONTEXT]);
                lCurColors[CAPTION2TEXT] = GetNearestColor (hDC,
                                                    lCurColors[CAPTION2TEXT]);


                SetSysColors(COLORDEFS, (int far *)Xlat,(long far *)lCurColors);

          /* store changes to win.ini; broadcast changes to apps */
                StoreToWin();

          /* Note current Scheme, search through all schemes? */
                temp = (short) SendMessage(hSchemeList,CB_GETCURSEL, 0, 0L);
                if ((temp < 0) || (SendMessage(hSchemeList, CB_GETLBTEXT, temp,
                                                      (LONG)(LPSTR)szNew) < 0))
                    szNew[0] = '\0';

                bTemp = WritePrivateProfileString(szCurrent,
                            szColorSchemes,
                            ColorSchemeMatch(hDC, szNew) ? (LPSTR)szNew : MYNUL,
                             pszCtlIni);
                ReleaseDC(hDlg, hDC);

                if (fChanged & 0x01)
                  {
                    lstrcpy(szTemp, szColorA);
                    for (id = COLOR_CUSTOM1 - COLOR_BOX1; id < COLORBOXES; id++)
                      {
                        szTemp[5] = (char)('A' + id - COLOR_CUSTOM1+COLOR_BOX1);
                        wsprintf(szNew,"%lX",rgbBoxColor[id]);
                        bTemp = bTemp &&
                                WritePrivateProfileString(szCustomColors,
                                      szTemp, szNew,
                                       pszCtlIni);
                      }
                  }

          /* change cursor back to arrow */
                HourGlass(FALSE);

          /* fall through */

              case PUSH_CANCEL:
                if (bMouseCapture)
                  {
                    bMouseCapture = FALSE;
                    SetCapture(NULL);
                    ClipCursor( NULL);
                  }
                if (bTuning)
                  {
                    temp = GetFocus();
                    if ((temp == (int) hBox1) || (temp == (int) hCustom1))
                        SendMessage(temp, WM_KILLFOCUS, 0, 0L);
                  }
                DeleteObject(hIconRgn);
		hIconRgn = NULL;

                if (hRainbowDlg)
                    SendMessage(hRainbowDlg, WM_COMMAND, IDOK, 0L);
                wFontHeight = 0;            /* Clear out global variable */
	        
		if (GetParent(hDlg))
		    EnableWindow(GetParent(hDlg), TRUE);
	        hwndColor = NULL;
                DestroyWindow(hDlg);
                break;

              case COLOR_REMOVE:
                id = (short) SendMessage(hSchemeList, CB_GETCURSEL, 0, 0L);
                SendMessage(hSchemeList, CB_GETLBTEXT, id, (LONG)(LPSTR)szNew);
                pszScan = szNew;
#ifdef DBCS
                while (*(pszScan=AnsiNext(pszScan)) != '=')
                    ;
#else
                while (*++pszScan != '=')
                    ;
#endif
                *pszScan = '\0';
                if (!id)
                  {
                    char szFormat[81];

                    if (!LoadString(hInst, COLOR+COLORSCHEMES+1,
                                                          szFormat, 80))
                        ErrMemDlg(hDlg);
                    else
                      {
                        wsprintf(szTemp, szFormat, (LPSTR)szNew);
                        MessageBox(hDlg, szTemp, szCtlPanel,
                                                   MB_OK | MB_ICONINFORMATION);
                      }
                    break;
                  }
                else if (RemoveMsgBox(hwndColor, szNew, REMOVEMSG_COLOR))
                  {
                    GetPrivateProfileString(szCurrent,
                                szColorSchemes, MYNUL, szTemp,
                                 PATHMAX,  pszCtlIni);
                    if (!lstrcmpi(szNew, szTemp))
                        WritePrivateProfileString(szCurrent,
                            szColorSchemes, MYNUL,  pszCtlIni);
                    WritePrivateProfileString(szColorSchemes,
                                          szNew, NULL, pszCtlIni);

/* CB_DELETESTRING returns count of entries in Combo Box */
/* The test here should not be necessary.  Since id is returned by 
   CB_GETCURSEL, it should be valid since an item is always selected.
   For now, always select base entry if there's a problem.  */

                  if ((temp = (short)SendMessage(hSchemeList, CB_DELETESTRING,
                                                          id, 0L)) == CB_ERR)
                      id = 0;
                  else if (temp <= id)
                     --id;
                  SendMessage(hSchemeList, CB_SETCURSEL, id, 0L);
                  SendMessage(hSchemeList, CB_GETLBTEXT, id,
                                                       (LONG)(LPSTR)szNew);
                  SchemeSelection(szNew);
                  }
                break;

              case COLOR_SAVE:
                pszScan = szSchemeName;
                if ((temp=(short)SendMessage(hSchemeList,CB_GETCURSEL, 0, 0L))
		      >= 0)
                  {
                    SendMessage(hSchemeList, CB_GETLBTEXT, temp,
                                                    (LONG)(LPSTR)szSchemeName);
#ifdef DBCS
                    while (*(pszScan=AnsiNext(pszScan)) != '=')
			;
#else
                    while (*++pszScan != '=')
                        ;
#endif
                  }
                *pszScan = '\0';

		if (DoDialogBoxParam(DLG_COLORSAVE, hwndColor, SaveScheme,
		      IDH_DLG_COLORSAVE, 0L) == IDOK)
                  {
                    /* Add the '=' to be certain we get the right one */
                    lstrcpy(szNew, szSchemeName);
                    lstrcat(szNew, szEqual);
                    if ((id = (short) SendMessage(hSchemeList, CB_FINDSTRING,
                                      -1, (LONG)(LPSTR)szNew)) != CB_ERR)
                      {
                        SendMessage(hSchemeList, CB_DELETESTRING, id, 0L);
                      }
                    for (temp=0, pszScan=szNew; temp < COLORDEFS; temp++)
                      {
                        wsprintf(pszScan,"%lX,",lCurColors[temp]);
                        pszScan += lstrlen( pszScan);
                      }
                    /* chop last comma */
                    szNew[lstrlen( szNew) - 1] = '\0';
                    WritePrivateProfileString(szColorSchemes,
                                              szSchemeName,
                                              szNew,  pszCtlIni);
                    lstrcat(szSchemeName,  szEqual);
                    lstrcat(szSchemeName,  szNew);
                    temp = (short) SendMessage(hSchemeList,
                            (id == CB_ERR) ? CB_ADDSTRING : CB_INSERTSTRING,
                                                id, (LONG)(LPSTR) szSchemeName);
                    SendMessage(hSchemeList, CB_SETCURSEL, temp, 0L);
                    EnableWindow(GetDlgItem(hDlg, COLOR_REMOVE), TRUE);
                  }

                break;

              case COLOR_SCHEMES:
                if (HIWORD(lParam) == CBN_SELCHANGE)
                  {
                    temp = (short) SendMessage(hSchemeList,CB_GETCURSEL, 0, 0L);
                    if (temp >= 0)
                      {
                        SendMessage(hSchemeList, CB_GETLBTEXT, temp,
                                                       (LONG)(LPSTR)szNew);
                        SchemeSelection(szNew);

			/* We need to invalidate this Window so that it will
			 * get repainted when the combobox pops up again
			 * Actually, we only need to repaint it if its status
			 * changes, but that's too much work for me.
			 */
                        EnableWindow(hPointWnd=GetDlgItem(hDlg, COLOR_REMOVE),
			      temp);
			InvalidateRect(hPointWnd, NULL, TRUE);

                        ChangeColorBox(currentRGB = lCurColors[nElementIndex]);
                      }
                  }
                break;

              case COLOR_ELEMENT:
                if (HIWORD(lParam) == CBN_SELCHANGE)
                  {
                    nElementIndex = ElementLBItems[(short)SendMessage(
			  hElementList, CB_GETCURSEL, 0, 0L)];

                    ChangeColorBox(currentRGB = lCurColors[nElementIndex]);
                  }
                break;

              case COLOR_TUNE:
	        // fold out the right half of this dialog

                HourGlass(TRUE);
      
                bTuning = TRUE;
                EnableWindow(GetDlgItem(hDlg, COLOR_TUNE), FALSE);
                InitTuning();
#if 0
                  {
                    InvalidateRect(hwndColor, NULL, FALSE);
                  }
                else
                  {
                    GetWindowRect(hElementList, &Rect);
                    Rect.left -= 1;
                    Rect.right = Orig.right;
                    Rect.bottom = Orig.bottom;
                    ScreenToClient(hwndColor, (LPPOINT)&Rect.left);
                    Rect.top = Orig.top;
                    InvalidateRect(hwndColor, &Rect, FALSE);
                  }
                // UpdateWindow(hwndColor);
#endif

                HourGlass(FALSE);
                break;

              case COLOR_MIX:
                HourGlass(TRUE);
                EnableWindow(GetDlgItem(hDlg, COLOR_MIX), FALSE);
      
		hRainbowDlg = CreateDialog(hInst,
				  MAKEINTRESOURCE(DLG_RAINBOW),
				  hwndColor, RainbowDlg);

                HourGlass(FALSE);
                if ((!hRainbowDlg || (hRainbowDlg == -1)))
                  {
                    hRainbowDlg = 0;
                    ErrMemDlg(hDlg);
                    EnableWindow(GetDlgItem(hDlg, COLOR_MIX), TRUE);
                  }
                else
                  {
                    SetFocus(hRainbowDlg);
                  }
                break;

            }
          break;

      case WM_PAINT:
          BeginPaint(hDlg, &ps);
          ColorPaint(hDlg,  ps.hdc, &ps.rcPaint);
          EndPaint(hDlg, &ps);
          break;

#if 1
      case WM_ACTIVATE:
          if (wParam)
            {
#if 0
   If the window is being activated by a mouse click, make certain
   everything gets shown properly in the sample window.  See Bug 1134.
                                                  17 May 1990  ClarkC.
#endif
              if (wParam == 2)
                  UpdateWindow(hDlg);
              temp = hSave;
              hSave = 0;
              return(FALSE);
            }
          else
            hSave = temp = hDlg;

/* If either set of color boxes has the focus and the whole app is losing
 * or gaining the focus, erase or draw it.  Note that
 *      temp ^= hCustom1
 * is just a sneaky way of setting temp to 0 or non-zero for later use
 *           CRC  29 June 1989
 */
          if ((temp == (int) hBox1) || !(temp ^= (int) hCustom1))
            {
              CopyRect(&Rect,
                      rColorBox + (temp ? nCurDsp : nCurMix));
              InflateRect(&Rect, 3, 3);
              hDC = GetDC(hDlg);
              DrawFocusRect(hDC, &Rect);
              ReleaseDC(hDlg, hDC);
              ValidateRect(temp, NULL);
            }
/* Fall through */
#endif

      default:

       	  if (message == wHelpMessage) {
DoHelp:
	     CPHelp(hDlg);

	     return TRUE;
	  } else
      	     return FALSE;

          break;
    }

  if (bUpdateExample && bTuning)
    {
      lCurColors[nElementIndex] = currentRGB;
      hDC = GetDC(hDlg);
      PaintElement(hDC, nElementIndex);
      ReleaseDC(hDlg, hDC);
    }
  return TRUE;
}


BOOL NEAR SetupScreenDiagram (HWND hDlg)
{
  DWORD lenActive, lenInactive, lenClientText, lenMenuText;
  HDC hDC;
  short cyTop, cyTemp;
  short cySimCaption, cySimMenu;     /* Adapted for small dialog font  CRC */
  HRGN hTempRgn, hTempRgn2, hTempRgn3;
  BOOL bError;
  TEXTMETRIC tm;

  hDC = GetDC(hDlg);
  GetTextMetrics(hDC, &tm);
  cySimMenu = cySimCaption = tm.tmHeight + 2 * cyBorder;
  lenActive = GetTextExtent(hDC, szActive, lstrlen(szActive));
  lenInactive =
          GetTextExtent(hDC, szInactive, lstrlen(szInactive));
  lenMenuText = GetTextExtent(hDC, szMenu, lstrlen(szMenu));
  lenClientText =
      GetTextExtent(hDC, szWindow, lstrlen(szWindow));
  ReleaseDC(hDlg, hDC);

  hSamples = GetDlgItem(hDlg, COLOR_SAMPLES);
  GetWindowRect(hSamples, &rSamples);
  CopyRect(&rSamplesCapture, &rSamples);
  ScreenToClient(hDlg, (LPPOINT)&rSamples.left);
  ScreenToClient(hDlg, (LPPOINT)&rSamples.right);

/* Set up the edges */
  rBorderOutline2.left = rBorderLeftFrame2.left = rSamples.left + cxSize / 2;

  rBorderOutline2.top = rBorderTopFrame2.top = rSamples.top + cySimCaption / 2;

  rBorderRightFrame.right = rBorderOutline.right = rBorderBottom.right =
                                              rSamples.right - cxSize / 2;

/* From the top */
  rBorderTop2.top = rBorderRight2.top = rBorderLeft2.top =
                                            rBorderOutline2.top + 1;

  rBorderInterior2.top = rBorderTop2.bottom = rBorderTop2.top + 5 * cyBorder;

  rCaptionLeft2.top = rCaptionText2.top = rCaptionRight2.top =
      rBorderTopFrame2.bottom = rBorderInterior2.top + 1;

  rBorderLeftFrame2.top = rBorderRightFrame2.top = rCaptionLeft2.top + cySimCaption;

  rCaptionLeft2.bottom = rCaptionText2.bottom = rMenuFrame2.top =
      rCaptionRight2.bottom = rBorderTopFrame.top =
      rBorderOutline.top = rCaptionLeft2.top + cySimCaption;
  rMenuBar2.top = rMenuFrame2.top + cyBorder;

  rBorderTop.top = rBorderRight.top = rBorderLeft.top = rBorderOutline.top + 1;

  rMenuBar2.bottom = rMenuBar2.top + cySimMenu;
  rMDIWindow2.top = rMenuFrame2.bottom = rMenuBar2.bottom + cyBorder;

  rBorderTop.bottom = rBorderInterior.top = rBorderTop.top + 5 * cyBorder;

  rCaptionLeft.top = rCaptionText.top = rCaptionRight.top =
                         rBorderTopFrame.bottom = rBorderInterior.top + 1;

  rCaptionLeft.bottom = rCaptionText.bottom = rCaptionRight.bottom =
      rMenuFrame.top = rCaptionLeft.top + cySimCaption;
  rMenuText.top = rMenuBar.top = rMenuFrame.top + cyBorder;

  rBorderLeftFrame.top = rBorderRightFrame.top = rCaptionLeft.top + cySimCaption;

  rMenuText.bottom = rMenuBar.bottom =  rMenuBar.top + cySimMenu;
  rUpArrow.top = rMenuBar.bottom;
  rMenuFrame.bottom = rMDIWindow.top = rMenuBar.bottom + cyBorder;

  rScrollFrame.top = rMenuFrame.bottom - cyBorder;
  rUpArrow.bottom = rUpArrow.top + cyVScroll;
  rScroll.top = rUpArrow.bottom;

/* From the bottom */

  rBorderBottomFrame.bottom = rBorderOutline.bottom = 
                                           rSamples.bottom - (cyIcon >> 2) + 1;

  rBorderLeft.bottom = rBorderBottom.bottom = rBorderRight.bottom =
                                              rBorderOutline.bottom - 1;

  rScrollFrame.bottom = rDownArrow.bottom =
  rBorderBottom.top = rBorderInterior.bottom = 
                                        rBorderBottom.bottom - 5 * cyBorder;
  rMDIWindow.bottom = rBorderInterior.bottom - 1;
  rBorderBottomFrame.top = rBorderInterior.bottom - 1;

  rBorderOutline2.bottom = rBorderOutline.bottom - cySimCaption / 2;

  rBorderLeft2.bottom = rBorderRight2.bottom = rBorderBottom2.bottom =
                                                    rBorderOutline2.bottom - 1;

  rBorderBottom2.top = rBorderInterior2.bottom =
                                           rBorderBottom2.bottom - 5 * cyBorder;

  rMDIWindow2.bottom = rBorderInterior2.bottom - 1;

  rBorderLeftFrame2.bottom = rBorderRightFrame2.bottom =
                                              rMDIWindow2.bottom - cySimCaption;

  rBorderLeftFrame.bottom = rBorderRightFrame.bottom =
                                              rMDIWindow.bottom - cySimCaption;


  rDownArrow.top = rDownArrow.bottom - cyVScroll;
  rScroll.bottom = rDownArrow.top;

/* From the left */
  rBorderLeft2.left = rBorderBottom2.left = rBorderTop2.left =
                                                 rBorderOutline2.left + 1;

  rBorderLeft2.right = rBorderInterior2.left = rMenuFrame2.left =
                                            rBorderOutline2.left + 5 * cxBorder;

  rBorderLeftFrame2.right = rCaptionLeft2.left = rMenuBar2.left =
           rMDIWindow2.left = rBorderInterior2.left + 1;

  rBorderTopFrame2.left = rBorderBottomFrame2.left =
                                                  rBorderLeft2.right + cxSize;

  rMDIWindow2.right = rMenuBar2.right =
  rBorderOutline.left = rBorderLeftFrame.left = rBorderLeft2.right + cxSize / 4;

  rMenuFrame2.right = rBorderLeft.left = rBorderBottom.left = rBorderTop.left =
                                                 rBorderOutline.left + 1;

  rBorderLeft.right = rBorderInterior.left = rMenuFrame.left =
                                            rBorderOutline.left + 5 * cxBorder;

  rBorderLeftFrame.right = rCaptionLeft.left = rMenuBar.left =
           rMenuText.left = rMDIWindow.left =  rBorderInterior.left + 1;

  rMenuText.right = (short) (rMenuText.left + lenMenuText);

  rBorderTopFrame.left = rBorderBottomFrame.left = rBorderLeft.right + cxSize;

/* From the right */
  rBorderRight.right = rBorderTop.right = rBorderOutline.right - 1;

  rBorderRight.left = rBorderInterior.right = rMenuFrame.right =
      rScrollFrame.right = rBorderRight.right - 5 * cxBorder;
  rUpArrow.right = rDownArrow.right = rScrollFrame.right;
  rScroll.right = rScrollFrame.right - 1;

  rCaptionRight.right = rMenuBar.right =
      rBorderRightFrame.left = rBorderInterior.right - 1;

  rScrollFrame.left = rMDIWindow.right =
  rUpArrow.left = rDownArrow.left = rUpArrow.right - cxVScroll;
  rScroll.left = rScrollFrame.left + 1;


  rBorderRightFrame2.right = rBorderOutline2.right =
                                             rBorderOutline.right - cxSize / 2;

  rBorderTopFrame.right = rBorderBottomFrame.right = rScroll.right - cxSize;

  rBorderTop2.right = rBorderRight2.right = rBorderBottom2.right =
                                                 rBorderOutline2.right - 1;

  rBorderRight2.left = rBorderInterior2.right =
                                   rBorderRight2.right - 5 * cxBorder;

  rBorderTopFrame2.right = rBorderRight2.left - cxSize;

  rBorderRightFrame2.left = rCaptionRight2.right = rBorderInterior2.right - 1;

/* Now for the tricky part */

  rCaptionText.left = ((rCaptionLeft.left + rCaptionRight.right) >> 1)
                        - (LOWORD(lenActive) >> 1) - 2 * cxBorder;
  rCaptionText.right = rCaptionText.left + LOWORD(lenActive) + 4 * cxBorder;
  rCaptionLeft.right = rCaptionText.left /* - cxBorder */;
  rCaptionRight.left = rCaptionText.right /* + cxBorder */;

  rCaptionText2.left = ((rCaptionLeft2.left + rCaptionRight2.right) >> 1)
                        - (LOWORD(lenInactive) >> 1) - 2 * cxBorder;
  rCaptionText2.right = rCaptionText2.left + LOWORD(lenInactive) + 4 * cxBorder;
  rCaptionLeft2.right = rCaptionText2.left /* + cxBorder */;
  rCaptionRight2.left = rCaptionText2.right /* - cxBorder */;
/* active, inactive Textout Posns */
/* 09-Apr-1987. davidhab. Redid placement of caption text to use
 * same algorithm as User in winmenu1.c
 */
  cyTop = CharExternalLeading;
  cyTemp = (rCaptionText.bottom-rCaptionText.top) -
                                       (CharHeight+CharExternalLeading+1);
  if (cyTemp > 0)
      cyTop += (cyTemp >> 1);
  ptTitleText.x = rCaptionText.left + 2*cxBorder;
  ptTitleText.y = rCaptionText.top + cyTop;
  ptTitleText2.x = rCaptionText2.left + 2*cxBorder;
  ptTitleText2.y = rCaptionText2.top + cyTop;

  /* menu bar TextOut position */
  ptMenuText.x = rMenuBar.left + 4*cxBorder;
/* 09-Apr-1987. davidhab. Redid placement of menu text to use
 * same algorithm as User in winmenu1.c
 */
  cyTop = CharExternalLeading;
  cyTemp = (rMenuBar.bottom-rMenuBar.top) - (CharHeight+CharExternalLeading+1);
  if (cyTemp > 0)
      cyTop += (cyTemp >> 1);
  ptMenuText.y = rMenuBar.top + cyTop;

  CopyRect(&rClient, &rMDIWindow);


  rClient.left += (rMDIWindow.right - rMDIWindow.left) / 2; 
  InflateRect ( &rClient,-((rClient.right - rClient.left) >> 4),
               -((rClient.bottom - rClient.top) >> 4));

  /* Generate PullDown menu frame and individual menu elements */

  CopyRect ( &rPullDown, &rMDIWindow);
  rPullDown.left -= 1;
  rPullDown.top -= 1;
  rPullDown.right -= (rMDIWindow.right - rMDIWindow.left) / 2;
  rPullDown.right -= (rPullDown.right - rPullDown.left) >> 4;
  rPullDown.bottom = rPullDown.top + (CharHeight + CharExternalLeading + 1)
                     * 2;
  CopyRect ( &rPullInside, &rPullDown);
  rPullInside.top++;
  rPullInside.left++;
  rPullInside.bottom--;
  rPullInside.right--;
  
  CopyRect ( &rGrayText, &rPullDown);
  rGrayText.bottom -= CharHeight + CharExternalLeading + 1;
  rGrayText.left += 1;
  rGrayText.top += 1;
  
  CopyRect ( &rHighlight, &rPullDown);
  rHighlight.top += CharHeight + CharExternalLeading + 1;
  rHighlight.left += 1;
  rHighlight.right -= 1;
  rHighlight.bottom -= 1;

  
  CopyRect(&rClientFrame, &rClient);
  rClient.left++, rClient.top++;
  rClient.right--, rClient.bottom--;

  hDC = GetDC (hDlg);
  CopyRect ( &rClientText, &rClient);

  /* Determine text size so that we can create a rectangle for it */

  DrawText (hDC,szWindow,lstrlen (szWindow),
             &rClientText,DT_CALCRECT | DT_CENTER | DT_WORDBREAK);
  ReleaseDC (hDlg,hDC);

  /* Generate PushButton rectangle */

  CopyRect ( &rButton, &rClient);
  rButton.top += (rButton.bottom - rButton.top) / 2;
  InflateRect ( &rButton,-(rButton.right - rButton.left) >> 3,
               -(rButton.bottom - rButton.top) >> 3);


/* hIconRgn and hTempRgn3 can be created as anything.  CombineRgn demands
that it exist, and it will delete it and replace it with a new region. */

  hTempRgn = CreateRectRgnIndirect( &rBorderOutline);
  hTempRgn2 = CreateRectRgnIndirect( &rBorderOutline2);
  hTempRgn3 = CreateRectRgnIndirect( &rBorderOutline2);
  hIconRgn = CreateRectRgnIndirect( &rBorderOutline2);
  if (!hTempRgn || !hTempRgn2 || !hTempRgn3 || !hIconRgn)
    {
      if (hTempRgn)
        DeleteObject(hTempRgn);
      if (hTempRgn2)
        DeleteObject(hTempRgn2);
      if (hTempRgn3)
        DeleteObject(hTempRgn3);
      if (hIconRgn)
        DeleteObject(hIconRgn);
      return(FALSE);
    }
  bError = !CombineRgn(hTempRgn3, hTempRgn, hTempRgn2, RGN_OR);
  DeleteObject(hTempRgn);
  DeleteObject(hTempRgn2);
  if  (!(hTempRgn = CreateRectRgnIndirect( &rSamples)))
    {
      DeleteObject(hIconRgn);
      DeleteObject(hTempRgn3);
      return(FALSE);
    }
  bError |= !CombineRgn(hIconRgn, hTempRgn, hTempRgn3, RGN_DIFF);
  DeleteObject(hTempRgn);
  DeleteObject(hTempRgn3);
  if (bError)
    {
      DeleteObject(hIconRgn);
      return(FALSE);
    }
  return(TRUE);
}

/* fold out the right size of the color dialog
   Returns TRUE iff we make it
*/

BOOL NEAR InitTuning (void)
{
  RECT Rect;
  short i;
  char szTemp[8];
  char szRHS[MAX_SCHEMESIZE];
  HANDLE hInstDisplay, hRL, hCT;
  LPINT lpNumColors;
  DWORD FAR *lpDriverRGB;
  WORD (FAR PASCAL *lpfnGetDriverResourceId)(WORD, LPSTR);
  int   resId;

  EnableWindow(hElementList, TRUE);
  EnableWindow(GetDlgItem(hwndColor, COLOR_SAVE), TRUE);
  EnableWindow(GetDlgItem(hwndColor, COLOR_MIX), TRUE);

  EnableWindow(hBox1, TRUE);
  lpprocStatic = (FARPROC) GetWindowLong(hBox1, GWL_WNDPROC);
  SetWindowLong(hBox1, GWL_WNDPROC, (LONG) WantArrows);

  EnableWindow(hCustom1, TRUE);
  SetWindowLong(hCustom1, GWL_WNDPROC, (LONG) WantArrows);

  currentRGB = lCurColors[nElementIndex = 0];
  SendMessage(hElementList, CB_SETCURSEL, nElementIndex, 0L);

  GetWindowRect(hBox1, &Rect);
  ScreenToClient(hwndColor, (LPPOINT)&Rect.left);
  ScreenToClient(hwndColor, (LPPOINT)&Rect.right);
  Rect.left += (BOX_X_MARGIN + 1) / 2;
  Rect.top += (BOX_Y_MARGIN + 1) / 2;
  Rect.right -= (BOX_X_MARGIN + 1) / 2;
  Rect.bottom -= (BOX_Y_MARGIN + 1) / 2;
  nBoxWidth = (Rect.right - Rect.left) / NUM_X_BOXES;
  nBoxHeight = (Rect.bottom - Rect.top) /
                                  ((COLOR_CUSTOM1 - COLOR_BOX1) / NUM_X_BOXES);

  hCT = nDriverColors = 0;     /* Assume no colors from driver */
  hInstDisplay = GetModuleHandle(szDisplay);
  /* Does this driver have a proc for multires support? 
   */
  lpfnGetDriverResourceId = (FARPROC)GetProcAddress(hInstDisplay, MAKEINTATOM(450));
  resId = 2;
  if (lpfnGetDriverResourceId)
    {
      resId = (*lpfnGetDriverResourceId)(2, (LPSTR)szOEMBIN);
    }
  if (hRL = FindResource(hInstDisplay, MAKEINTRESOURCE(resId), szOEMBIN))
    {
      if (hCT = LoadResource(hInstDisplay, hRL))
        {
          if (lpNumColors = (LPINT)LockResource(hCT))
            {
              nDriverColors = *lpNumColors++;
              /* More colors than boxes? */
              if (nDriverColors > COLOR_CUSTOM1 - COLOR_BOX1)
                  nDriverColors = COLOR_CUSTOM1 - COLOR_BOX1;
              lpDriverRGB = (DWORD FAR *)lpNumColors;
            }
        }
    }
  
  for (i = 0; i < COLOR_CUSTOM1 - COLOR_BOX1; i++)
    {
      rColorBox[i].left = Rect.left + nBoxWidth * (i % NUM_X_BOXES);
      rColorBox[i].right = rColorBox[i].left + nBoxWidth - BOX_X_MARGIN;
      rColorBox[i].top = Rect.top + nBoxHeight * (i / NUM_X_BOXES);
      rColorBox[i].bottom = rColorBox[i].top + nBoxHeight - BOX_Y_MARGIN;

/* setup the colors.  If the driver still has colors to give, take it.  If
   not, if the driver actually gave colors, set the color to white.  Otherwise
   set to the default colors. */

      if (i < nDriverColors)
          rgbBoxColor[i] = *lpDriverRGB++;
      else
          rgbBoxColor[i] = nDriverColors ? 0xFFFFFF : rgbBoxColorDefault[i];
    }
/* If no driver colors, use default number */
  if (!nDriverColors)
      nDriverColors = COLOR_CUSTOM1 - COLOR_BOX1;
/* If we found the color table, unlock and release it */
  if (hCT)
    {
      if (lpNumColors)       /* Was it actually locked? */
          GlobalUnlock(hCT);
      FreeResource(hCT);
    }

  GetWindowRect(hCustom1, &Rect);
  ScreenToClient(hwndColor, (LPPOINT)&Rect.left);
  ScreenToClient(hwndColor, (LPPOINT)&Rect.right);
  Rect.left += (BOX_X_MARGIN + 1) / 2;
  Rect.top += (BOX_Y_MARGIN + 1) / 2;
  Rect.right -= (BOX_X_MARGIN + 1) / 2;
  Rect.bottom -= (BOX_Y_MARGIN + 1) / 2;

  lstrcpy(szTemp, szColorA);
  for (; i < COLORBOXES; i++)
    {
      rColorBox[i].left = Rect.left +
                 nBoxWidth * ((i - (COLOR_CUSTOM1 - COLOR_BOX1)) % NUM_X_BOXES);
      rColorBox[i].right = rColorBox[i].left + nBoxWidth - BOX_X_MARGIN;
      rColorBox[i].top = Rect.top +
                nBoxHeight * ((i - (COLOR_CUSTOM1 - COLOR_BOX1)) / NUM_X_BOXES);
      rColorBox[i].bottom = rColorBox[i].top + nBoxHeight - BOX_Y_MARGIN;
      szTemp[5] = (char)('A' + i - COLOR_CUSTOM1 + COLOR_BOX1);
      GetPrivateProfileString(szCustomColors, szTemp,
                    "FFFFFF",                /* default color: white */
                    szRHS, (short) MAX_SCHEMESIZE, pszCtlIni);
      rgbBoxColor[i] = hexatol(szRHS);
    }

  nCurBox = nCurDsp = 0;
  nCurMix = COLOR_CUSTOM1 - COLOR_BOX1;
  ChangeColorBox(currentRGB);
  if (nCurBox < nCurMix)
      nCurDsp = nCurBox;
  else
      nCurMix = nCurBox;

  SetFocus(hElementList);

  GetWindowRect(hwndColor, &Rect);
  SetWindowPos(hwndColor, NULL, 0, 0, Orig.right - Orig.left,
      Orig.bottom - Orig.top, SWP_NOMOVE|SWP_NOZORDER);

//  return ((Rect.left != Orig.left) || (Rect.top != Orig.top));
  return TRUE;
}

/* InitColor
   Returns TRUE iff everything's OK.
*/


BOOL NEAR InitColor(HWND hDlg)
{
  short i;
  char szTemp[MAX_SCHEMESIZE];
  BOOL bErrMem = FALSE;
  RECT Rect;
  HANDLE hInstDisplay, hRL, hCT;
  BYTE far *lpDefColors, far *lpItem;
  LPSTR pszScan;
  char szDefStr[MAX_SCHEMESIZE];
  WORD (FAR PASCAL *lpfnGetDriverResourceId)(WORD, LPSTR);
  int resId;

  hwndColor = hDlg;

  if (!hUpArrow)
    {
      /* NULL --> system */
      hUpArrow = LoadBitmap(NULL, MAKEINTRESOURCE(OBM_UPARROW));
      hDownArrow = LoadBitmap(NULL, MAKEINTRESOURCE(OBM_DNARROW));
    }

  hSchemeList = GetDlgItem(hDlg, COLOR_SCHEMES);
  hElementList = GetDlgItem(hDlg, COLOR_ELEMENT);

  EnableWindow(hElementList, FALSE);
  EnableWindow(GetDlgItem(hDlg, COLOR_SAVE), FALSE);
  EnableWindow(GetDlgItem(hDlg, COLOR_MIX), FALSE);

  EnableWindow(hBox1 = GetDlgItem(hwndColor, COLOR_BOX1), FALSE);
  EnableWindow(hCustom1 = GetDlgItem(hwndColor, COLOR_CUSTOM1), FALSE);

  GetWindowRect(hElementList, &Rect);
  GetWindowRect(hDlg, &Orig);
  MoveWindow(hDlg, Orig.left, Orig.top,
                   Rect.left - 1 - Orig.left,
                   Orig.bottom - Orig.top, TRUE);

/*
Load the string representing "Fine Tuning", but do not add it to
the Combo Box unless it should be there
  bErrMem = bErrMem || !LoadString(hInst, i + COLOR, szTemp, PATHMAX);

  if (bErrMem)
      return(FALSE);
*/

  if (FillFromControlIni(hSchemeList, szColorSchemes, CB_ADDSTRING) < 0)
    {
      char szTemp2[MAX_SCHEMESIZE];

      LoadString(hInst, COLOR+COLORSCHEMES, szTemp, PATHMAX);
      LoadString(hInst, COLOR+COLORSCHEMES+3, szTemp2, MAX_SCHEMESIZE);
      WritePrivateProfileString(szColorSchemes, szTemp,
                                            szTemp2, pszCtlIni);
      lstrcat(szTemp, szEqual);
      lstrcat(szTemp, szTemp2);
      SendMessage(hSchemeList, CB_ADDSTRING, 0, (LONG)(LPSTR) szTemp);
    }

  hInstDisplay = GetModuleHandle(szDisplay);
  /* Does this driver have a proc for multires support? 
   */
  lpfnGetDriverResourceId = (FARPROC)GetProcAddress(hInstDisplay, MAKEINTATOM(450));
  resId = 1;
  if (lpfnGetDriverResourceId)
    {
      resId = (*lpfnGetDriverResourceId)(1, (LPSTR)szOEMBIN);
    }
  if (hRL = FindResource(hInstDisplay, MAKEINTRESOURCE(resId), szOEMBIN))
    {
      if (hCT = LoadResource(hInstDisplay, hRL))
        {
          if (lpDefColors = (BYTE far *)LockResource(hCT))
            {
              lpDefColors += 18;
              LoadString(hInst, COLOR+COLORSCHEMES, szDefStr, MAX_SCHEMESIZE);
              lstrcat(szDefStr, szEqual);
              pszScan = szDefStr + lstrlen(szDefStr);
	      /* Don't look in the driver for InactiveTitleText
	       * or ButtonHilight; we'll just make them black and white resp.
	       */
              for (i = 0; i < COLORDEFS-2; i++)
                {
                   lpItem = lpDefColors + Xlat[i] * 4;
                   wsprintf(pszScan,"%lX,", *(DWORD FAR *)lpItem);
                   pszScan += lstrlen(pszScan);
                }
	      lstrcpy(pszScan, "0,ffffff");
              SendMessage(hSchemeList,CB_INSERTSTRING,0,(LONG)(LPSTR)szDefStr);
              UnlockResource (hCT);
            }
          FreeResource (hCT);
        }
    }
  
  GetPrivateProfileString(szCurrent, szColorSchemes, MYNUL,
                                            szTemp, MAX_SCHEMESIZE,
                                            pszCtlIni);

  if (szTemp[0])                             /* there's a RHS here */
    {
      i = lstrlen(szTemp);
      GetPrivateProfileString(szColorSchemes, szTemp, MYNUL,
                    (szTemp+i+1), MAX_SCHEMESIZE - i,
                    pszCtlIni);
      szTemp[i] = '=';
      if (SendMessage(hSchemeList, CB_SELECTSTRING, -1,
                                       (LONG)(LPSTR)szTemp) == CB_ERR)
          SendMessage(hSchemeList, CB_SETCURSEL, 0, 0L);
    }
/* Enable the Remove button only if a scheme is selected, and if the
   selected scheme is not the Microsoft Standard (index 0) */

  i = (short) SendMessage(hSchemeList, CB_GETCURSEL, 0, 0L);
  EnableWindow(GetDlgItem(hDlg, COLOR_REMOVE), ((i != CB_ERR) && i));

  /* Note the cluge added here.  I'm forcing BUTTONHIGHLIGHT to get added
     after the other button elements */

  for (i=0; i<COLORDEFS; i++)
    {
      nElementIndex = ElementLBItems[i];

      lCurColors[nElementIndex]
	    = lPrevColors[nElementIndex]
	    = GetSysColor(Xlat[nElementIndex]);

      /* init listbox entries */
      bErrMem = bErrMem || !LoadString(hInst, nElementIndex + COLOR,
	    szTemp, PATHMAX);
      bErrMem = bErrMem || (SendMessage(hElementList, CB_ADDSTRING, 0,
	    (LONG)(LPSTR) szTemp) == CBN_ERRSPACE);
    }

  /* The following was modofied by C. Stevens, Sept 90.  The indeces
     for ACTIVESTRING, INACTIVESTRING, etc. are used, and the additional
     components GRAYTEXTSTRING and HIGHLIGHTTEXTSTRING have been added. */

  bErrMem = bErrMem || !LoadString(hInst, COLOR+ACTIVESTRING, szActive, 40);
  bErrMem = bErrMem || !LoadString(hInst, COLOR+INACTIVESTRING,
                                   szInactive, 40);
  bErrMem = bErrMem || !LoadString(hInst, COLOR+MENUTEXTSTRING, szMenu, 40);
  bErrMem = bErrMem || !LoadString(hInst, COLOR+WINDOWTEXTSTRING, 
                                   szWindow, 40);
  bErrMem = bErrMem || !LoadString(hInst, COLOR+GRAYTEXTSTRING, 
                                   szGrayText, 40);
  bErrMem = bErrMem || !LoadString(hInst, COLOR+HIGHLIGHTTEXTSTRING, 
                                   szHighlightText, 40);
  currentRGB = lCurColors[nElementIndex = 0];

  cyBorder = GetSystemMetrics(SM_CYBORDER);
  cyCaption = GetSystemMetrics(SM_CYCAPTION);
  cyMenu = GetSystemMetrics(SM_CYMENU);
  cyIcon = GetSystemMetrics(SM_CYICON);
  cyVScroll = GetSystemMetrics(SM_CYVSCROLL);
  cyVThumb = GetSystemMetrics(SM_CYVTHUMB);

  cxVScroll = GetSystemMetrics(SM_CXVSCROLL);
  cxBorder = GetSystemMetrics(SM_CXBORDER);
  cxSize = GetSystemMetrics(SM_CXSIZE);

  fChanged = 0;

  if (!SetupScreenDiagram(hDlg))
      return(FALSE);

  ShowWindow(hDlg, SW_SHOW);
  // UpdateWindow(hDlg);
  return(TRUE);
}

void NEAR PASCAL PaintArrow(HDC hDC, BOOL bArrow)
{
  RECT *rArrow;
  HANDLE hObjSave;
  HANDLE hArrow;

  hArrow = bArrow ? hUpArrow : hDownArrow;
  rArrow = bArrow ? &rUpArrow : &rDownArrow;

  if (hObjSave = SelectObject(hDCBits, hArrow)) {
      BitBlt(hDC, rArrow->left, rArrow->top, cxVScroll, cyVScroll, hDCBits, 0, 0, SRCCOPY);
      SelectObject(hDCBits, hObjSave);
  }
}

/* PaintElement updates individual elements within the sample screen
NOTE: Updating the MDIWINDOW, WINDOWFRAME, or BORDER2 elements
      alters the Clipping Region to the entire dialog box.
*/

void NEAR PaintElement(hDC, nIndex)
HDC hDC;
short nIndex;
{
  HBRUSH hbrSwipe;
  RECT Rect,rButtonInside;
  HRGN hRgn;
  DWORD lTextSave, lBkColor;
  HANDLE hPenSave;
  short nOldBkMode;
  int i;

  switch (nIndex)
    {
      case BACKGROUND:
        if (hIconRgn)
	  {
            if (hbrSwipe=CreateSolidBrush(lCurColors[BACKGROUND]))
	      {
		FillRgn(hDC, hIconRgn, hbrSwipe);
		DeleteObject(hbrSwipe);
	      }
	  }
        break;

      case BORDER:
        if (hbrSwipe=CreateSolidBrush(lCurColors[BORDER]))
	  {
	    FillRect(hDC, &rBorderTop, hbrSwipe);
	    FillRect(hDC, &rBorderBottom, hbrSwipe);
	    FillRect(hDC, &rBorderLeft, hbrSwipe);
	    FillRect(hDC, &rBorderRight, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }

        if (hbrSwipe=CreateSolidBrush(GetNearestColor(hDC,
	      lCurColors[WINDOWFRAME])))
	  {
	    BorderRect(hDC, &rBorderOutline, hbrSwipe);
	    BorderRect(hDC, &rBorderInterior, hbrSwipe);
	    BorderRect(hDC, &rBorderLeftFrame, hbrSwipe);
	    BorderRect(hDC, &rBorderRightFrame, hbrSwipe);
	    BorderRect(hDC, &rBorderTopFrame, hbrSwipe);
	    BorderRect(hDC, &rBorderBottomFrame, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }
        break;

      case BORDER2:
        ExcludeClipRect(hDC, rBorderOutline.left, rBorderOutline.top,
                           rBorderOutline.right, rBorderOutline.bottom);

        if (hbrSwipe=CreateSolidBrush(lCurColors[BORDER2]))
	  {
	    FillRect(hDC, &rBorderTop2, hbrSwipe);
	    FillRect(hDC, &rBorderLeft2, hbrSwipe);
	    FillRect(hDC, &rBorderRight2, hbrSwipe);
	    FillRect(hDC, &rBorderBottom2, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }

        if (hbrSwipe=CreateSolidBrush(GetNearestColor(hDC,
	      lCurColors[WINDOWFRAME])))
	  {
	    BorderRect(hDC, &rBorderOutline2, hbrSwipe);
	    BorderRect(hDC, &rBorderInterior2, hbrSwipe);
	    BorderRect(hDC, &rBorderRightFrame2, hbrSwipe);
	    // BorderRect(hDC, &rBorderTopFrame2, hbrSwipe);
	    BorderRect(hDC, &rBorderLeftFrame2, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }

        /* reset the clip region */
        GetClientRect(hwndColor, &Rect);
        if (hRgn=CreateRectRgnIndirect(&Rect))
	  {
	    SelectClipRgn(hDC, hRgn);
	    DeleteObject(hRgn);
	  }
        break;

      case WINDOWFRAME:
        PaintArrow(hDC, UPARROW);
        PaintArrow(hDC, DOWNARROW);

/* The following has been removed.  As of Version 3.1, the user has control
   over inactive caption text. */

#if 0

/*
Inactive Caption Text is ALWAYS black.  No PM matching WINDOWFRAME
garbage here.    22 Nov 1989  Clark R. Cyr
*/
        lTextSave = SetTextColor(hDC, 0L);
        nOldBkMode = SetBkMode(hDC, TRANSPARENT);
        TextOut(hDC, ptTitleText2.x, ptTitleText2.y,
                  szInactive, lstrlen(szInactive) );
        SetBkMode(hDC, nOldBkMode);
        SetTextColor(hDC,lTextSave);
#endif

        if (hbrSwipe=CreateSolidBrush(GetNearestColor(hDC,
	      lCurColors[WINDOWFRAME])))
	  {
	    BorderRect(hDC, &rBorderOutline, hbrSwipe);
	    BorderRect(hDC, &rBorderInterior, hbrSwipe);
	    BorderRect(hDC, &rBorderLeftFrame, hbrSwipe);
	    BorderRect(hDC, &rBorderRightFrame, hbrSwipe);
	    BorderRect(hDC, &rBorderTopFrame, hbrSwipe);
	    BorderRect(hDC, &rBorderBottomFrame, hbrSwipe);
	    BorderRect(hDC, &rMenuFrame, hbrSwipe);
	    BorderRect(hDC, &rMenuFrame2, hbrSwipe);
	    BorderRect(hDC, &rClientFrame, hbrSwipe);
	    BorderRect(hDC, &rScrollFrame, hbrSwipe);
	    rScroll.left--, rScroll.right++;
	    BorderRect(hDC, &rScroll, hbrSwipe);
	    rScroll.left++, rScroll.right--;

	    /* This added by C. Stevens, Sept 90.  Draw outline of PullDown
	       menu */

	    BorderRect (hDC, &rPullDown,hbrSwipe);

	    ExcludeClipRect(hDC, rBorderOutline.left, rBorderOutline.top,
		  rBorderOutline.right, rBorderOutline.bottom);

	    /* Bug fix here by C. Stevens, Sept 90.  rBorderLeftFrame2 and
	       rBorderTopFrame2 were not being drawn */

	    BorderRect(hDC, &rBorderOutline2, hbrSwipe);
	    BorderRect(hDC, &rBorderInterior2, hbrSwipe);
	    BorderRect(hDC, &rBorderRightFrame2, hbrSwipe);
	    BorderRect(hDC, &rBorderLeftFrame2, hbrSwipe);
	    BorderRect(hDC, &rBorderTopFrame2, hbrSwipe);
	    // BorderRect(hDC, &rBorderBottomFrame2, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }
   
        /* reset the clip region */

        GetClientRect(hwndColor, &Rect);
        if (hRgn=CreateRectRgnIndirect(&Rect))
	  {
	    SelectClipRgn(hDC, hRgn);
	    DeleteObject(hRgn);
	  }
        break;


      case MYCAPTION:
        if (hbrSwipe=CreateSolidBrush(lCurColors[MYCAPTION]))
	  {
	    FillRect(hDC, &rCaptionLeft, hbrSwipe);
	    FillRect(hDC, &rCaptionText, hbrSwipe);
	    FillRect(hDC, &rCaptionRight, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }
#if 0
/* No longer done this way 2.1 -> 3.0*/
        hbrSwipe = CreateSolidBrush(GetNearestColor(hDC,lCurColors[MYCAPTION]));
        FillRect(hDC, &rCaptionText, hbrSwipe);
        DeleteObject(hbrSwipe);
#endif
        PaintElement(hDC, CAPTIONTEXT);
        break;

      case CAPTION2:
        if (hbrSwipe=CreateSolidBrush(lCurColors[CAPTION2]))
	  {
	    FillRect(hDC, &rCaptionLeft2, hbrSwipe);
	    FillRect(hDC, &rCaptionText2, hbrSwipe);
	    FillRect(hDC, &rCaptionRight2, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }
#if 0
/* No longer done this way 2.1 -> 3.0*/
        hbrSwipe = CreateSolidBrush(GetNearestColor(hDC, lCurColors[CAPTION2]));
        FillRect(hDC, &rCaptionText2, hbrSwipe);
        DeleteObject(hbrSwipe);
#endif

/* The following code was meant to draw the CAPTION2TEXT.  As of version 3.1,
   the user has control over this setting also.  Changed by C. Stevens, 
   Oct. 90 */

#if 0
        PaintElement(hDC, CAPTIONTEXT);
        PaintElement(hDC, WINDOWFRAME);
#else
        PaintElement (hDC,CAPTION2TEXT);
        break;
#endif

      case CAPTIONTEXT:
        lTextSave = SetTextColor(hDC, GetNearestColor(hDC, lCurColors[CAPTIONTEXT]));
        nOldBkMode = SetBkMode(hDC, TRANSPARENT);
        TextOut(hDC, ptTitleText.x, ptTitleText.y,
                  szActive, lstrlen(szActive) );
        PaintArrow(hDC, UPARROW);
        PaintArrow(hDC, DOWNARROW);
        SetBkMode(hDC, nOldBkMode);
        SetTextColor(hDC,lTextSave);
        break;

/* The following case added to Version 3.1 to give the user control over the
   inactive text color.  Added by C. Stevens, Oct. 90 */

      case CAPTION2TEXT:
        lTextSave = SetTextColor (hDC,GetNearestColor (hDC,
                                  lCurColors[CAPTION2TEXT]));
        nOldBkMode = SetBkMode(hDC, TRANSPARENT);
        TextOut(hDC, ptTitleText2.x, ptTitleText2.y,
                  szInactive, lstrlen(szInactive) );
        SetBkMode(hDC, nOldBkMode);
        SetTextColor(hDC,lTextSave);
        break;

      case MENUBAR:
        if (hbrSwipe=CreateSolidBrush(GetNearestColor(hDC,
	      lCurColors[MENUBAR])))
	  {
	    FillRect(hDC, &rMenuBar, hbrSwipe);
	    FillRect(hDC, &rMenuBar2, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }

        /* Additional menu bar elements added by C. Stevens, Sept 90 */

        PaintElement(hDC, MENUTEXT);
        PaintElement(hDC, GRAYTEXT);

        if (hbrSwipe=CreateSolidBrush(GetNearestColor(hDC,
	      lCurColors[WINDOWFRAME])))
	  {
	    BorderRect(hDC, &rMenuFrame2, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }
        break;

      case MENUTEXT:
        lTextSave = SetTextColor(hDC, GetNearestColor(hDC, lCurColors[MENUTEXT]));
        lBkColor = SetBkColor(hDC, GetNearestColor(hDC, lCurColors[MENUBAR]));
        nOldBkMode = SetBkMode(hDC, OPAQUE);
        TextOut(hDC, ptMenuText.x, ptMenuText.y,
               szMenu, lstrlen(szMenu) );
        SetBkMode(hDC, nOldBkMode);
        SetBkColor(hDC, lBkColor);
        SetTextColor(hDC,lTextSave);
        break;

      case MDIWINDOW:
        ExcludeClipRect(hDC, rClientFrame.left, rClientFrame.top,
                           rClientFrame.right, rClientFrame.bottom);
        ExcludeClipRect(hDC,rPullDown.left,rPullDown.top,
                        rPullDown.right,rPullDown.bottom);
        if (hbrSwipe=CreateSolidBrush(lCurColors[MDIWINDOW]))
	  {
	    FillRect(hDC, &rMDIWindow, hbrSwipe);
	    FillRect(hDC, &rMDIWindow2, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }

        /* reset the clip region */
        GetClientRect(hwndColor, &Rect);
        if (hRgn=CreateRectRgnIndirect(&Rect))
	  {
	    SelectClipRgn(hDC, hRgn);
	    DeleteObject(hRgn);
	  }
        break;

      case CLIENT:
        if (hbrSwipe=CreateSolidBrush(GetNearestColor(hDC, lCurColors[CLIENT])))
	  {
	    FillRect(hDC, &rClient, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }

        PaintElement(hDC, CLIENTTEXT);

        /* Sample PushButton added by C. Stevens, Sept 90 */

        PaintElement(hDC, BUTTONFACE);
        break;

      /* PullDown menu elements added by C. Stevens, Sept 90 */

      case HIGHLIGHT:
      case HIGHLIGHTTEXT:
      case GRAYTEXT:

         /* Draw menu outline and fill interior with menu bar colour */

         if (hbrSwipe=CreateSolidBrush (GetNearestColor (hDC,
	       lCurColors[WINDOWFRAME])))
	   {
	     BorderRect (hDC, &rPullDown,hbrSwipe);
	     DeleteObject (hbrSwipe);
	   }

         if (hbrSwipe=CreateSolidBrush (GetNearestColor (hDC,
	       lCurColors[MENUBAR])))
	   {
	     FillRect (hDC, &rPullInside,hbrSwipe);
	     DeleteObject (hbrSwipe);
	   }

         /* Draw disabled text */

         lBkColor = SetBkColor (hDC,GetNearestColor (hDC,
                                lCurColors[MENUBAR]));
         lTextSave = SetTextColor (hDC,GetNearestColor (hDC,
                                   lCurColors[GRAYTEXT]));
         DrawText(hDC, szGrayText,-1, &rGrayText, DT_LEFT | DT_SINGLELINE);

         /* Draw highlighted text */

         if (hbrSwipe=CreateSolidBrush (GetNearestColor (hDC,
	       lCurColors[HIGHLIGHT])))
	   {
	     FillRect (hDC, &rHighlight,hbrSwipe);
	     DeleteObject (hbrSwipe);
	   }
         SetBkColor (hDC,GetNearestColor (hDC,lCurColors[HIGHLIGHT]));
         SetTextColor (hDC,GetNearestColor (hDC,lCurColors[HIGHLIGHTTEXT]));
         DrawText (hDC,szHighlightText,-1, &rHighlight,
                   DT_LEFT | DT_SINGLELINE);

         /* Restore colour settings */

         SetBkColor (hDC,lBkColor);
         SetTextColor (hDC,lTextSave);
         break;

      case CLIENTTEXT:
        lBkColor = SetBkColor(hDC, GetNearestColor(hDC, lCurColors[CLIENT]));
        lTextSave = SetTextColor(hDC, GetNearestColor(hDC,
                                                      lCurColors[CLIENTTEXT]));
        nOldBkMode = SetBkMode(hDC, TRANSPARENT);

#if 0 /* Replaced by C. Stevens, Sept 90 */

        DrawText(hDC,szWindow,-1,&rClient,
               DT_CENTER | DT_SINGLELINE | DT_VCENTER );

#else

        DrawText (hDC,szWindow,-1, &rClient,
                  DT_CENTER | DT_WORDBREAK);
#endif

        SetBkMode(hDC, nOldBkMode);
/*
        PaintArrow(hDC, UPARROW);
        PaintArrow(hDC, DOWNARROW);
*/

        SetTextColor(hDC,lTextSave);
        SetBkColor(hDC, lBkColor);
        break;

      case SCROLLBARS:
        if (hbrSwipe=CreateSolidBrush(lCurColors[SCROLLBARS]))
	  {
	    FillRect(hDC, &rScroll, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }
        rScroll.left--, rScroll.right++;

        if (hbrSwipe=CreateSolidBrush(GetNearestColor(hDC,
	      lCurColors[WINDOWFRAME])))
	  {
	    BorderRect(hDC, &rScroll, hbrSwipe);
	    DeleteObject(hbrSwipe);
	  }
        rScroll.left++, rScroll.right--;
        break;

      /* Sample PushButton added by C. Stevens, Sept 90 */

      case BUTTONFACE:
      case BUTTONSHADOW:
      case BUTTONTEXT:
      case BUTTONHIGHLIGHT:
       {
	 char szOK[10];
	 WORD wLen;
	 HBRUSH hbrOld;
	 HPEN hpenOld;

         /* This code stolen from USER routine DrawPushButton() */

         CopyRect ( &rButtonInside, &rButton);
         InflateRect ( &rButtonInside,-cxBorder,-cyBorder);
         lTextSave = SetTextColor (hDC,GetNearestColor (hDC,
                                   lCurColors[BUTTONTEXT]));
         lBkColor = SetBkColor (hDC,GetNearestColor (hDC,
                                lCurColors[BUTTONFACE]));
         if (hbrSwipe=CreateSolidBrush(GetNearestColor(hDC,
	       lCurColors[CLIENT])))
	     hbrOld = SelectObject(hDC, hbrSwipe);
         if (hPenSave=CreatePen(PS_SOLID, 1, GetNearestColor(hDC,
	       lCurColors[WINDOWFRAME])))
	     hpenOld = SelectObject(hDC, hPenSave);

         /* Draw button border */

         Rectangle (hDC,rButton.left,rButton.top,rButton.right,
                    rButton.bottom);
 
         /* Clip corners of rectangle */

         PatBlt (hDC,rButton.left,rButton.top,cxBorder,cyBorder,
                 PATCOPY);
         PatBlt (hDC,rButton.right - cxBorder,rButton.top,cxBorder,
                 cyBorder,PATCOPY);
         PatBlt (hDC,rButton.left,rButton.bottom - cyBorder,cxBorder,
                 cyBorder,PATCOPY);
         PatBlt (hDC,rButton.right - cxBorder,rButton.bottom - cyBorder,
                 cxBorder,cyBorder,PATCOPY);

         /* Draw left and top shadows */

	 if (hbrSwipe)
	   {
	     if (hbrOld)
		 SelectObject(hDC, hbrOld);
	     DeleteObject(hbrSwipe);
	   }

         if (hbrSwipe=CreateSolidBrush(lCurColors[BUTTONHIGHLIGHT]))
	     hbrOld = SelectObject(hDC, hbrSwipe);
         PatBlt (hDC,rButtonInside.left,rButtonInside.top,2 * cxBorder,
                 rButtonInside.bottom - rButtonInside.top,PATCOPY);
         PatBlt (hDC,rButtonInside.left,rButtonInside.top,
                 rButtonInside.right - rButtonInside.left,2 * cyBorder,
                 PATCOPY);

         /* Draw bottom and right shadows */

	 if (hbrSwipe)
	   {
	     if (hbrOld)
		 SelectObject(hDC, hbrOld);
	     DeleteObject(hbrSwipe);
	   }

         if (hbrSwipe=CreateSolidBrush(lCurColors[BUTTONSHADOW]))
	     hbrOld = SelectObject(hDC, hbrSwipe);
         rButtonInside.bottom -= cyBorder;
         rButtonInside.right -= cxBorder;
   
         for (i = 0; i <= 2; i++) {
            PatBlt (hDC,rButtonInside.left,rButtonInside.bottom,
                    rButtonInside.right - rButtonInside.left + cxBorder,
                    cyBorder,PATCOPY);
            PatBlt (hDC,rButtonInside.right,rButtonInside.top,cxBorder,
                    rButtonInside.bottom - rButtonInside.top,PATCOPY);
            if (i == 0)
               InflateRect ( &rButtonInside,-cxBorder,-cyBorder);
         }
         
         /* Draw the button face */
 
	 if (hbrSwipe)
	   {
	     if (hbrOld)
		 SelectObject(hDC, hbrOld);
	     DeleteObject(hbrSwipe);
	   }

         if (hbrSwipe=CreateSolidBrush(GetNearestColor(hDC,
	       lCurColors[BUTTONFACE])))
	     hbrOld = SelectObject(hDC, hbrSwipe);
         rButtonInside.left += cxBorder;
         rButtonInside.top += cyBorder;
         PatBlt (hDC,rButtonInside.left,rButtonInside.top,
                 rButtonInside.right - rButtonInside.left,
                 rButtonInside.bottom - rButtonInside.top,PATCOPY);
 
         /* Draw the button text */

	 wLen = LoadString(hInst, COLOR+SCHEMEERR+5, szOK, sizeof(szOK));
         DrawText (hDC, szOK, wLen, &rButton,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE);

         /* Restore everything */

	 if (hbrSwipe)
	   {
	     if (hbrOld)
		 SelectObject(hDC, hbrOld);
	     DeleteObject(hbrSwipe);
	   }

	 if (hPenSave)
	   {
	     if (hpenOld)
		 SelectObject(hDC, hpenOld);
	     DeleteObject(hPenSave);
	   }

         SetTextColor (hDC,lTextSave);
         SetBkColor (hDC,lBkColor);
         break;
       }

      case ALLELEMENTS:
        PaintElement(hDC, BACKGROUND);
        PaintElement(hDC, BORDER);
        PaintElement(hDC, MYCAPTION);
        PaintElement(hDC, CAPTION2);
        PaintElement(hDC, MENUBAR);         /* Includes Menu Text */
        PaintElement(hDC, CLIENT);          /* Includes Client Text */
        PaintElement(hDC, SCROLLBARS);

/* Update these three last, since they alter the clipping region */
        PaintElement(hDC, MDIWINDOW);
        PaintElement(hDC, WINDOWFRAME);     /* Includes Caption Text */
        PaintElement(hDC, BORDER2);
        break;
    }
}

/* ColorPaint()
*/

void NEAR ColorPaint(hDlg, hDC, lpPaintRect)
HWND hDlg;
HDC hDC;
LPRECT lpPaintRect;
{
  RECT Rect;
  short i;

/* Paint the Current Screen Diagram Color Samples */
  if (IntersectRect(&Rect, lpPaintRect, &rSamples))
    {
      PaintElement(hDC, ALLELEMENTS);
    }
  if (bTuning)
    {
      for (i = 0; i < COLORBOXES; i++)
        {
          PaintBox(hDC, i);
        }
      if ((GetFocus() == hBox1) || (GetFocus() == hCustom1))
        {
          PaintBox(hDC, nCurDsp);
          PaintBox(hDC, nCurMix);
        }
    }
  return;
}

void NEAR StoreToWin(void)
{
   int   nIndex;
   char  szRGB[13];         /* build up string to write to win.ini */
   char  szColor[5];        /* single color translated */
   BOOL bWritten = TRUE;

   for (nIndex = 0; bWritten && (nIndex < COLORDEFS); nIndex++)
     {
       itoa(GetRValue(lCurColors[nIndex]), szColor);
       lstrcpy(szRGB, szColor);
       lstrcat(szRGB, szSpace);
       itoa(GetGValue(lCurColors[nIndex]), szColor);
       lstrcat(szRGB, szColor);
       lstrcat(szRGB, szSpace);
       itoa(GetBValue(lCurColors[nIndex]), szColor);
       lstrcat(szRGB, szColor);
       bWritten = bWritten && WriteProfileString(szColors,
                              pszWinStrings[nIndex], szRGB);
     }
   SendWinIniChange(WININICOLORS);
   if(!bWritten)
      MyMessageBox(hwndColor, UTILS+1, INITS+1, MB_OK|MB_ICONINFORMATION);
}
