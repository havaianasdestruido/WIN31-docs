/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*                                                       *
*   file:   PrintDlg.c                                  *
*   system: PC Paintbrush for MS-Windows                *
*   descr:  print dialog proc                           *
*   date:   03/24/87 @ 10:15                            *
*                                                       *
********************************************************/

#ifdef DEBUG
#define SAVEHEADFOOT
#endif

#include "onlypbr.h"
#undef NOWINMESSAGES
#undef NOCTLMGR
#undef NOKERNEL
#undef NOLSTRING
#undef NOMB
#undef NOMEMMGR
#undef NOMENUS
#undef NOMINMAX

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"
#include "fixedpt.h"
#include "dlgs.h"

extern BOOL FirstPrint;
extern HANDLE hInst;
extern HWND pbrushWnd[], dlgWnd;
extern int (*DrawProc)();
extern int imageWid, imageHgt;
extern LPSTR DrawCursor;
extern RECT imageRect;
extern char winIniAppName[];
extern char pgmTitle[];
extern int iMeasure;        /* 0 => metric, 1=> English system of measurement */

int hSizePrt = 2032, vSizePrt = 2540;    /* HORZSIZE, VERTSIZE */
int hResPrt = 2400, vResPrt = 3000;      /* HORZRES, VERTRES */
int xPelsPrt = 300, yPelsPrt = 300;    /* LOGPIXELSX, LOGPIXELSY */
NUM nmLeft = ToN(0.5), nmTop = ToN(0.5);
NUM nmRight = ToN(0.5), nmBottom = ToN(0.5);
static int wquality = IDPROOF;   /* set for getprintparms */
static int wamount, wcopies;
BOOL fStretch = TRUE;     /* do we stretch bitmap to printer? */

char szHeader[80] = "", szFooter[80] = "";

static BOOL PRIVATE ValidateMargins(NUM nmLeft, NUM nmTop,
      NUM nmRight, NUM nmBottom)
{
   NUM nmWidth, nmHeight;

   if(NLTI(nmLeft, 0) ||
         NLTI(nmTop, 0) ||
         NLTI(nmRight, 0) ||
         NLTI(nmBottom, 0)) {
      PbrushOkError(IDSInvalidNumb, MB_ICONHAND);
      return FALSE;
   }

   if (iMeasure == 0)   /* if Metric, width in mm  */
   {
       nmWidth =  hSizePrt*10; /* convert to CMs, multiplied by 100 */
       nmHeight = vSizePrt*10;
   }
   else
   {
       nmWidth = NDivI(ToN(hResPrt), xPelsPrt);
       nmHeight = NDivI(ToN(vResPrt), yPelsPrt);
   }

   if(NLEN(nmWidth, NAddN(nmLeft, nmRight)) ||
         NLEN(nmHeight, NAddN(nmTop, nmBottom))) {
      PbrushOkError(IDSInvalidMargins, MB_ICONHAND);
      return FALSE;
   }

   return TRUE;
}

void PUBLIC ComputePrintRect(NPRECT npImageRect, NPRECT npPrintRect,
      NPRECT npHeaderRect, NPRECT npFooterRect)
{

   /* start by computing size of printed page in pixels */
   npPrintRect->left = npPrintRect->top = 0;
   npPrintRect->right = hResPrt;
   npPrintRect->bottom = vResPrt;

   /* adjust fields to account for margins */
   npPrintRect->left   += FLOOR(NMulI(nmLeft  , xPelsPrt));
   npPrintRect->top    += FLOOR(NMulI(nmTop   , yPelsPrt));
   npPrintRect->right  -= FLOOR(NMulI(nmRight , xPelsPrt));
   npPrintRect->bottom -= FLOOR(NMulI(nmBottom, yPelsPrt));

   /* compute header and footer rects */
   *npHeaderRect = *npFooterRect = *npPrintRect;
   npHeaderRect->bottom = npHeaderRect->top;
   npHeaderRect->top = 0;
   npFooterRect->top = npFooterRect->bottom;
   npFooterRect->bottom = vResPrt;
}

extern int nSizeNum, nSizeDen;
int copies, quality;

#define BUFSIZE 255

BOOL FAR PASCAL PrintFileDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam)
{
   static int amount;
   RECT printRect;
   RECT headerRect, footerRect;
   char szMsg[BUFSIZE], buf[BUFSIZE];
   HDC hDC;
   POINT sFactor;
   long xLogPrint, yLogPrint, xLogImage, yLogImage;
   int nSizeMin, nSizeMax;

   BOOL success;
   HCURSOR oldcsr;
   extern HDC printDC;

   switch(message) {
   case WM_COMMAND:
      switch(wParam) {
      case IDOK:
         oldcsr = SetCursor(LoadCursor(NULL, IDC_WAIT));
         copies = GetDlgItemInt(hDlg, IDCOPIES, &success, FALSE);
         if((!success) || (copies < 0)) {
            PbrushOkError(IDSInvalidCopy, MB_ICONHAND);
            break;
         }
         fStretch = !IsDlgButtonChecked(hDlg, IDUSEPRINTER);

         nSizeNum = GetDlgItemInt(hDlg, 209, &success, FALSE);

         if(!printDC ||
               Escape(printDC, GETSCALINGFACTOR, NULL, NULL, (LPSTR)&sFactor) <= 0)
            sFactor.x = sFactor.y = 0;
         sFactor.x = 1 << sFactor.x;
         sFactor.y = 1 << sFactor.y;

         hDC = GetDC(NULL);
         if(fStretch) {
            xLogPrint = (long)xPelsPrt;
            yLogPrint = (long)yPelsPrt;
            xLogImage = (long)nSizeDen * GetDeviceCaps(hDC, LOGPIXELSX);
            yLogImage = (long)nSizeDen * GetDeviceCaps(hDC, LOGPIXELSY);
         } else {
            xLogPrint = sFactor.x;
            yLogPrint = sFactor.y;
            xLogImage = nSizeDen;
            yLogImage = nSizeDen;
         }
         ReleaseDC(NULL, hDC);

/* Actually, I want to round up in the next line, but +1 will do */
         nSizeMin = (int)max(max(hResPrt*xLogImage/(xLogPrint*0x7fffL) + 1,
               vResPrt*yLogImage/(yLogPrint*0x7fffL) + 1), 1);
         nSizeMax = (int)min(min(0x7fffL*xLogImage/(imageWid*xLogPrint),
               0x7fffL*yLogImage/(imageHgt*yLogPrint)), 10000);

         if(!success || nSizeNum<nSizeMin || nSizeNum>nSizeMax) {
            nSizeNum = 100;
            LoadString(hInst, IDSInvalidScale, buf, BUFSIZE);
            wsprintf(szMsg, buf, nSizeMin, nSizeMax);
            MessageBox(hDlg, szMsg, pgmTitle, MB_OK | MB_ICONHAND);
            break;
         }
         nSizeDen = 100;

         wcopies = copies;
         wquality = quality;
         wamount = amount;

	 /* The result of the dialog will indicate if IDPARTIAL was selected
	  * or not
	  */
         EndDialog(hDlg, amount);
         if(amount == IDPARTIAL) {
            DrawProc = PrintDP;
            DrawCursor = IDC_ARROW;
            SendMessage(pbrushWnd[PARENTid], WM_COMMAND, MISCzoomOut, 0L);
         } else {
/**         DrawProc = NULL;  **/ /* signal that IDPARTIAL wasn't selected */
            imageRect.left = imageRect.top = 0;
            imageRect.right = imageWid;
            imageRect.bottom = imageHgt;
            PrintImg(&imageRect, quality == IDDRAFT, copies);
         }
         SetCursor(oldcsr);
         break;

               /* fall through */
/*
      case IDPRINT:
         oldcsr = SetCursor(LoadCursor(NULL, IDC_WAIT));
         ComputePrintRect(&imageRect, &printRect, &headerRect, &footerRect);
         PrintImg(&imageRect, &printRect, &headerRect, &footerRect, 
               quality == IDDRAFT, copies);
         SetCursor(oldcsr);
         break;
*/

      case IDCANCEL:
/* Must not reset the DrawProc value to NULL */
/**      DrawProc = NULL;  **/  /* signal that IDPARTIAL wasn't selected */
         EndDialog(hDlg, 0); /* 0 => The dialog was cancelled */
         break;

      case IDDRAFT:
      case IDPROOF:
         CheckRadioButton(hDlg, IDDRAFT, IDPROOF, quality = wParam);
         break;

      case IDWHOLE:
      case IDPARTIAL:
         CheckRadioButton(hDlg, IDWHOLE, IDPARTIAL, amount = wParam);
         break;
      }
      break;

   case WM_INITDIALOG:
      CenterWindow(hDlg);
      oldcsr = SetCursor(LoadCursor(NULL, IDC_WAIT));
      GetPrintParms(printDC);
      if(FirstPrint) {
         wcopies = 1;
         wamount = IDWHOLE;
         wquality = IDPROOF;
      }
 
      copies = wcopies;
      amount = wamount;
      quality = wquality;

      SetDlgItemInt(hDlg, IDCOPIES, copies, FALSE);
      SetDlgItemInt(hDlg, 209, nSizeNum, FALSE);
#ifdef NEXTVERSION
      {
         HDC hPrtDC;
         long lHolder;

         lHolder = DRAFTMODE;
         if((hPrtDC = GetPrtDC())) {
            if(Escape(hPrtDC, QUERYESCSUPPORT, 2, (LPSTR) &lHolder, NULL))
               CheckRadioButton(hDlg, IDDRAFT, IDPROOF, quality);
            else {
               EnableWindow(GetDlgItem(hDlg, IDDRAFT), FALSE);
               CheckRadioButton(hDlg, IDDRAFT, IDPROOF, IDPROOF);
            }
            DeleteDC(hPrtDC);
         } else
            CheckRadioButton(hDlg, IDDRAFT, IDPROOF, quality);
      }
#else
      CheckRadioButton(hDlg, IDDRAFT, IDPROOF, quality);
#endif
      CheckRadioButton(hDlg, IDWHOLE, IDPARTIAL, amount);
      /* Don't allow partial print if command line printing
       */
      if (!IsWindowVisible(pbrushWnd[PARENTid]))
	  EnableWindow(GetDlgItem(hDlg, IDPARTIAL), FALSE);

      CheckDlgButton(hDlg, IDUSEPRINTER, !fStretch);
      SetCursor(oldcsr);
      break;

   default:
      return FALSE;
   }

   return TRUE;
}

/* When metric system is used, show margins in cms.
 * When English system is used show margins in inches.
 * The final value entered by the user is always stored in nmLeft, nmRight, nmTop, nmBottom
 * in Inches. 
 */
BOOL FAR PASCAL PageSetDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam)
{
   HCURSOR oldcsr;
   NUM tnmLeft, tnmTop, tnmRight, tnmBottom;
   NUM Num;

   switch(message) {
   case WM_COMMAND:
      switch(wParam) {
      case IDDEFAULT:
         Num = (iMeasure == 0)?  ToN(1.27): ToN(0.5);
         SetDlgItemNum(hDlg, IDLEFT  , Num, TRUE);
         SetDlgItemNum(hDlg, IDTOP   , Num, TRUE);
         SetDlgItemNum(hDlg, IDRIGHT , Num, TRUE);
         SetDlgItemNum(hDlg, IDBOTTOM, Num, TRUE);
         break;
 
      case IDOK:
         /* read header and footer */
         GetDlgItemText(hDlg, IDHEADER, szHeader, 79);
         GetDlgItemText(hDlg, IDFOOTER, szFooter, 79);

#ifdef SAVEHEADFOOT
         /* write out the profile strings */
         WriteProfileString(winIniAppName, "header", szHeader);
         WriteProfileString(winIniAppName, "footer", szFooter);
#endif

         /* get margins */
         if(!GetDlgItemNum(hDlg, IDLEFT  , &tnmLeft) ||
               !GetDlgItemNum(hDlg, IDTOP    , &tnmTop) ||
               !GetDlgItemNum(hDlg, IDRIGHT  , &tnmRight) ||
               !GetDlgItemNum(hDlg, IDBOTTOM , &tnmBottom)) {
            PbrushOkError(IDSInvalidNumb, MB_ICONHAND);
            break;
         }
         if(!ValidateMargins(tnmLeft, tnmTop, tnmRight, tnmBottom))
            break;
         if (iMeasure == 0) /* if Metric(i.e. in CMs), convert to inches */
         {
             tnmLeft = CMToInches(tnmLeft);
             tnmRight = CMToInches(tnmRight);
             tnmTop = CMToInches(tnmTop);
             tnmBottom = CMToInches(tnmBottom);
         }
         nmLeft = tnmLeft;
         nmTop = tnmTop;
         nmRight = tnmRight;
         nmBottom = tnmBottom;
         EndDialog(hDlg, TRUE);
         break;

      case IDCANCEL:
         EndDialog(hDlg, FALSE);
         break;
      }
      break;

   case WM_INITDIALOG:
      CenterWindow(hDlg);
      oldcsr = SetCursor(LoadCursor(NULL, IDC_WAIT));
      GetPrintParms(NULL);
      if(FirstPrint) {
         wcopies = 1;
         wamount = IDWHOLE;
         wquality = IDPROOF;
         SendMessage(hDlg, WM_COMMAND, IDDEFAULT, 0L);
         FirstPrint = FALSE;
      } else {
         SetDlgItemNum(hDlg, IDLEFT  , (iMeasure == 0)? InchesToCM(nmLeft): nmLeft, TRUE);
         SetDlgItemNum(hDlg, IDTOP   , (iMeasure == 0)? InchesToCM(nmTop): nmTop, TRUE);
         SetDlgItemNum(hDlg, IDRIGHT , (iMeasure == 0)? InchesToCM(nmRight): nmRight, TRUE);
         SetDlgItemNum(hDlg, IDBOTTOM, (iMeasure == 0)? InchesToCM(nmBottom): nmBottom, TRUE);
      }

      SetDlgItemText(hDlg, IDHEADER, (LPSTR) szHeader);
      SetDlgItemText(hDlg, IDFOOTER, (LPSTR) szFooter);
      SetCursor(oldcsr);
      break;
   default:
      return FALSE;
   }

   return TRUE;
}

