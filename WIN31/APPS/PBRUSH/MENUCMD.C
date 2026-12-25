/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*                                                       *
*   file:   MenuCmd.c                                   *
*   system: PC Paintbrush for MS-Windows                *
*   descr:  processes menu commands                     *
*   date:   04/01/87 @ 18:15                            *
********************************************************/
 
#include <windows.h>
#include "pbrush.h"
#include <cderr.h>

#ifdef SPECIAL
#include "palwnd.h"

extern WORD wGridLines;
extern HWND hWndPal;
#endif

#include "pbserver.h"           /* OLE header file */
extern int FAR PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon);

extern HANDLE hInst;
extern HWND pbrushWnd[], mouseWnd, colorWnd, hDlgModeless;
extern FARPROC lpNullWP;
extern RECT pbrushRct[];
extern int paintWid, paintHgt, zoomAmount;
extern WORD wFileType;
extern PROC dpArray[];
extern DWORD *rgbColor;
extern DWORD colorColor[], bwColor[];
extern char fileName[], clipName[], tempName[];
extern char *wildCard, *namePtr, *pathPtr, noFile[];
extern int defaultWid, defaultHgt;
extern BOOL imageFlag;
extern char filePath[], clipPath[], colorPath[];
extern int DlgCaptionNo;
extern HPALETTE hPalette;
extern int nNewImageWidth, nNewImageHeight, nNewImagePlanes, nNewImagePixels;
extern int fileMode;
extern int imageWid, imageHgt, imageByteWid, imagePlanes, imagePixels;
extern HWND zoomOutWnd;
extern int theTool;
extern LOGFONT theFont;
extern BOOL inMagnify, clearFlag, mouseFlag, outline, shadow, bZoomedOut;
extern int (*DrawProc)();
extern int cursTool;
extern LPSTR DrawCursor;
extern FARPROC lpColorDlg;
extern FARPROC lpMouseDlg;
extern HVBM hImageVBM;
extern PRINTDLG PD;
extern BOOL bFileLoaded;


HDC printDC = NULL;
static HWND fullWnd;
BOOL IsCanceled;
char    szTemplate[WARNMSGMAX*3];
char    szMessage[WARNMSGMAX*4];

void PUBLIC Help(HWND hWnd, WORD wCommand, LONG lParam)
{
   char szHelpPath[100], *pPath;
   BOOL result;

   SendMessage(pbrushWnd[PAINTid], WM_TERMINATE, 0, 0L);

   pPath = szHelpPath
         + GetModuleFileName(hInst, szHelpPath, sizeof(szHelpPath));
#ifdef DBCS
   while (*pPath != '.')					/* DBCS */
       pPath = AnsiPrev(szHelpPath,pPath);	/* DBCS */
#else
   while (*pPath-- != '.')
      ;
   ++pPath;
#endif
   *++pPath = 'H';
   *++pPath = 'L';
   *++pPath = 'P';
   *++pPath = '\0';
      
   result = WinHelp(hWnd, szHelpPath, wCommand, lParam);
   if(!result)
   	SimpleMessage(IDSNotEnufMem, NULL, MB_OK|MB_ICONHAND|MB_SYSTEMMODAL);

}

/* they all do this pretty much to clean up the screen */
void PUBLIC Terminatewnd(
    void)
{
   SendMessage(pbrushWnd[PAINTid], WM_MOUSEMOVE, 0, -1L);
   SendMessage(pbrushWnd[PAINTid], WM_TERMINATE, 0, 0L);
}

/* dummy window function.  Used to shield input if virtual allocations fail.
*/
BOOL FAR PASCAL NullWP(HWND hWnd, WORD message, WORD wParam, DWORD lParam)
{
   switch(message) {
   case WM_SHOWWINDOW:
      break;

   default:
      return((BOOL)DefWindowProc(hWnd,message,wParam,lParam));
   }

   return(FALSE);
}

static WORD EnPaMeIt1[] = {FILEsave, FILEsaveas, FILEpage,
      FILEprinter, MISCbrush, MISCeditColor, MISCgetColor, MISCsaveColor, -1};
static WORD EnPaMeIt2[] = {1, 2, 3, -1};
static WORD MiZoInEn1[] = {EDITcopypict, EDITcutpict,
      EDITcopyTo, EDITpasteFrom, MISCzoomIn, FILEshow, WINDOWtool,
      WINDOWpalette, MISCmousePos, -1};
static WORD MiZoInEn2[] = {0, 3, 4, 5, -1};
static WORD MiZoOtEn1[] = {ZOOMundo, EDITcopypict, EDITcutpict,
      EDITcopyTo, MISCzoomOut, -1};
static WORD MiEdCoEn[] = {0, 1, 2, 3, 4, 5, -1};

void PUBLIC EnablePaintMenuItems(HMENU hMenu, BOOL bEnable)
{
   EnableMenuItems(hMenu, EnPaMeIt1,
         MF_BYCOMMAND | (bEnable ? MF_ENABLED : MF_GRAYED));
   EnableMenuItems(hMenu, EnPaMeIt2,
         MF_BYPOSITION | (bEnable ? MF_ENABLED : MF_GRAYED));
}

static void PRIVATE EnablePaintWindow(BOOL bEnable)
{
   REGISTER HWND hWnd = pbrushWnd[PARENTid];

   if(bEnable) {
      EnablePaintMenuItems(GetMenu(hWnd), bEnable);
      DrawMenuBar(hWnd);
   } else {
      PostMessage(hWnd, WM_CLOSE, 0, 0L);
   }
}

/* this is necessary whenever the paint window size changes */
/* such as loading a small picture */
static void PRIVATE ResetPaintWindow()
{
   int x, y;

   /* in case it's smaller or something like that */

   EnablePaintWindow(TRUE);

   CalcWnds(NOCHANGEWINDOW, NOCHANGEWINDOW, NOCHANGEWINDOW, NOCHANGEWINDOW);
   x = pbrushRct[PAINTid].right - pbrushRct[PAINTid].left;
   y = pbrushRct[PAINTid].bottom - pbrushRct[PAINTid].top;
   MoveWindow(pbrushWnd[PAINTid],
         pbrushRct[PAINTid].left, pbrushRct[PAINTid].top,
         x, y, TRUE);
   SendMessage(pbrushWnd[PAINTid], WM_SIZE, 0, MAKELONG(paintWid, paintHgt));
   SetScrollPos(pbrushWnd[PAINTid], SB_HORZ, imageView.left, TRUE);
   SetScrollPos(pbrushWnd[PAINTid], SB_VERT, imageView.top, TRUE);
   InvalidateRect(pbrushWnd[PAINTid], NULL, TRUE);
   UpdateWindow(pbrushWnd[PAINTid]);
}

static WORD PRIVATE RealFileType(char *Filename)
{
   OFSTRUCT of;
   int fh;
   char buf[4];

   if((fh = OpenFile(Filename, &of, OF_READ | OF_SHARE_DENY_WRITE)) == -1) {
      SimpleMessage(IDSNotExist, Filename, MB_OK | MB_ICONEXCLAMATION);
      return -1;
   }

   _lread(fh, buf, 4);
   _lclose(fh);

   if(*buf == 'B' && buf[1] == 'M')
      return BITMAPFILE;
   else if (buf[0] == 10)
      return PCXFILE;
   else if ((*((WORD *) buf) == 0x694c && *((WORD *) (buf+2)) == 0x536e) ||
            (*((WORD *) buf) == 0x6144 && *((WORD *) (buf+2)) == 0x4d6e))
      return MSPFILE;
   else if (buf[0] == 2)
      SimpleMessage(IDS3PlaneFile, Filename, MB_OK | MB_ICONEXCLAMATION);
   else
      SimpleMessage(IDSBadHeader, Filename, MB_OK | MB_ICONEXCLAMATION);

   return -1;
}

static void PRIVATE GetWildcard(LPSTR lpFilename, LPSTR lpWildcard)
{
   LPSTR lpStr;

   /* start with a star ... */
   *lpWildcard++ = '*';

   /* scan backwards until . or beginning of string */
   for(lpStr = lpFilename + lstrlen(lpFilename);
         lpStr > lpFilename && *lpStr != '.';
         lpStr = AnsiPrev(lpFilename, lpStr))
      ;

   /* if there is no extension use wFiletype to determine extension */
   if(*lpStr != '.')
      lstrcpy(lpWildcard, (wFileType == PCXFILE) ? ".PCX" : ".BMP");
   else
      lstrcpy(lpWildcard, lpStr);
}

static int PRIVATE MCDoDialog(int id, HWND hwnd, FARPROC theProc)
{
   REGISTER int result;

   Terminatewnd();
   UpdatImg();
   if((result = DoDialog(id, hwnd, theProc)) == -1)
      SimpleMessage(IDSNotEnufMem, NULL, MB_OK  | MB_ICONHAND);
   return(result);
}

static BOOL PRIVATE MCDoFileDialog(int id, HWND hwnd) 
{
    Terminatewnd();
    UpdatImg();
    return DoFileDialog(id, hwnd);
}

void PUBLIC NewImage(int result)
/* Changed from:
static void PRIVATE NewImage(int result)
so that we can call this from pbserver.c
*/
{
   char str[2];
   LPSTR lpFilePathName;
   char sz[FILENAMElen + PATHlen];


   /* For a more comprehensive file load message. */
   lstrcpy(sz, filePath);
   if (*sz)
         lstrcat(sz, "\\");
   lstrcat(sz, fileName);
   lpFilePathName = (LPSTR)sz;

   if(result || (imagePlanes == 1 && imagePixels == 1)) {
      dpArray[COLORERASERtool] = EraserDP;
      rgbColor = bwColor;
   } else {
      dpArray[COLORERASERtool] = ColEraDP;
      rgbColor = colorColor;
   }

   InvalidateRect(pbrushWnd[COLORid], NULL, FALSE);

   if(!result) {
      bFileLoaded = TRUE;	/* For command line print to determine if
				 * a file has been successfully loaded.
				 */ 
      SetTitle(fileName[0] ? fileName : noFile);
      ResetPaintWindow(); /* see below */
   } else {
      /* If it failed, create a monochrome by default */
      if(!AllocImg(defaultWid, defaultHgt, 1, 1, TRUE)) {
         ResetPaintWindow();
         if(result == IDSNotDiskAvail) {
	    /* Raid #2275 */
	    char pszString[144];

	    GetTempFileName(0, "", 0, pszString);
	    pszString[1] = 0;
	    OemToAnsi(pszString, str);
            SimpleMessage(result, str, MB_OK | MB_ICONEXCLAMATION);
         } else
            SimpleMessage(result, lpFilePathName, MB_OK | MB_ICONEXCLAMATION);
      } else {
         SimpleMessage(IDSNotEnufMem, lpFilePathName, MB_OK | MB_ICONHAND);
         EnablePaintWindow(FALSE);
         return;
      }

      wFileType = BITMAPFILE;
      fileName[0] = '\0';
      SetTitle(noFile);
   }

   InitShapeLibrary();
   imageFlag = FALSE;  /* does not need saving anymore */

   PostMessage(pbrushWnd[TOOLid], WM_SELECTTOOL, 0, 0L);

#ifdef SPECIAL
   if(IsWindow(hWndPal))
      PostMessage(hWndPal, PAL_SETPAL, hPalette, 0L);
#endif
}

char tempPath[PATHlen];

void PUBLIC MenuCmd(HWND hWnd, int item)
{
   int i, result = 0;
   int wftOld, wftTemp;
   HMENU hMenu;
   HCURSOR oldcsr;
   RECT rWind;
   HPALETTE hOldPalette;
   static BOOL inZoom = FALSE;
   LPSTR lpFilePathName;
   char sz[FILENAMElen + PATHlen];

   hMenu = GetMenu(hWnd);
   SendMessage(pbrushWnd[PAINTid], WM_HIDECURSOR, 0, 0L);
   SetCursorOn();   /* not any more */
   oldcsr = SetCursor(LoadCursor(NULL, IDC_WAIT));

   switch(item) {
   case FILEload:      /* just supply a name */

      /* Register the document */
      lstrcpy(sz, filePath);
      if (*sz)
           lstrcat(sz, "\\");
      lstrcat(sz, fileName);
      lpFilePathName = (LPSTR)sz;

      if (fOLE && !fInvisible) {
          
          if (!vfIsLink)
              UnfixMenus();

          /* OLE modification:  We succeeded so open a new document */
          vpdoc = InitDoc(vpsrvr, NULL, lpFilePathName);
      }

      fLoading = TRUE;
      Terminatewnd();
      if(filePath[0])
         changeDiskDir(filePath);

      hOldPalette = hPalette;
      hPalette = NULL;  /* no more palette */

      DlgCaptionNo = -1;
      switch(RealFileType(fileName)) {
      case BITMAPFILE:
       	 result = LoadBitmapFile(hWnd, lpFilePathName, NULL);
         break;

      case PCXFILE:
       	 if(!(result = LoadImg(hWnd, lpFilePathName)))
               wFileType = PCXFILE;
       	 break;

      case MSPFILE:
       	 if(SimpleMessage(IDSXlat, lpFilePathName, MB_OKCANCEL | MB_ICONEXCLAMATION) 
                   == IDCANCEL)
       	    goto Error1;
         if(!(result = LoadMSPImg(hWnd)))
       	    wFileType = BITMAPFILE;
         break;

      default:
       	 goto Error1;
         break;
      }

      if (hOldPalette)
          DeleteObject(hOldPalette);

      NewImage(result);
      fLoading = FALSE;
      break;

Error1:
      hPalette = hOldPalette;
      fLoading = FALSE;
         lstrcpy(fileName, tempName);
         lstrcpy(filePath, tempPath);

         /* Rename the document back */
         if (fOLE && !fInvisible) {
             char sz[FILENAMElen + PATHlen];

             if (!vfIsLink)
                 UnfixMenus();

             /* OLE modification:  We succeeded so open a new document */
             if (vpdoc)
                 DeleteDoc(vpdoc);
             lstrcpy(sz, tempPath);
             if (*sz)
                   lstrcat(sz, "\\");
             lstrcat(sz, tempName);
             vpdoc = InitDoc(vpsrvr, NULL, sz);
         }
      if (fInvisible)
          PostMessage(pbrushWnd[PARENTid], WM_SYSCOMMAND, SC_CLOSE, 0L);
      break;

   case FILEnew:
   case FILEopen:
      if (!SaveAsNeeded())
          break;

      if(item == FILEnew) {
         GetWildcard(fileName, wildCard);
         namePtr = fileName;
         pathPtr = filePath;

         Terminatewnd();
         UpdatImg();
         if(filePath[0])
            changeDiskDir(filePath);

         fileName[0] = '\0';
         if(hPalette)
            DeleteObject(hPalette);
         hPalette = NULL;     /* Palette goes bye bye */

	 if (fOLE && !fInvisible) {
             if (!vfIsLink) {
                UnfixMenus();
		SetTitle(noFile);
	     }

             /* OLE modification:  We succeeded:  Register a (NULL) document */
             if (vpdoc)
                 DeleteDoc(vpdoc);
             vpdoc = InitDoc(vpsrvr, NULL, fileName);
         }

	 fLoading = TRUE;
         result = AllocImg(nNewImageWidth, nNewImageHeight,
                           nNewImagePlanes, nNewImagePixels, TRUE);
         wFileType = GetImageFileType(imagePixels * imagePlanes);
	 fLoading = FALSE;

         NewImage(result);

      } else {
         fileMode = LOADfile;
         DlgCaptionNo = FILELOAD;
         lstrcpy(tempName, fileName);
         lstrcpy(tempPath, filePath);

         wftOld = wFileType;
         result = DoFileDialog(LOADBOX, hWnd);
         wftTemp = wFileType;

         if(!pbrushWnd[PARENTid] || !result) {
            lstrcpy(fileName, tempName);
            lstrcpy(filePath, tempPath);
            break;
         }
         else
         {
            lstrcpy(fileName, namePtr);
            lstrcpy(filePath, pathPtr);
         }
            
         if (fOLE && !fInvisible) {
            if (vpdoc) {
               wFileType = wftOld;
               DeleteDoc(vpdoc);
               wFileType = wftTemp;
            }
         }

         GetWildcard(fileName, wildCard);
         namePtr = fileName;
         pathPtr = filePath;

         Terminatewnd();
         UpdatImg();
         if(filePath[0])
            changeDiskDir(filePath);

         SendMessage(hWnd, WM_COMMAND, FILEload, 0L);
      }
      break;
   case FILEsave:
      if (!vfIsLink)                /* It's really update! */
          break;

      {
          int SaveIds[] = { IDS_PCXFILTER, IDS_MONOBMPFILTER, IDS_16COLORFILTER,
                            IDS_256COLORFILTER, IDS_24BITFILTER, 0 };
          int twFileType;
          HDC hDC;

          if (hDC = GetWindowDC(pbrushWnd[PAINTid])) {
              twFileType = GetImageFileType(GetDeviceCaps(hDC, BITSPIXEL) * GetDeviceCaps(hDC, PLANES));
              ReleaseDC(pbrushWnd[PAINTid], hDC);
          } else
              twFileType = 1;

          if (twFileType < wFileType
           && BITMAPFILE <= twFileType
           && twFileType <= BITMAPFILE24) {
              char    szOldRes[FILTERMAX];
              char    szNewRes[FILTERMAX];

              LoadString(hInst, SaveIds[twFileType], szOldRes, FILTERMAX);
              LoadString(hInst, SaveIds[wFileType], szNewRes, FILTERMAX);
              LoadString(hInst, W_SAVING_LOWER_RESOLUTION1, szTemplate, WARNMSGMAX);
              LoadString(hInst, W_SAVING_LOWER_RESOLUTION2, szTemplate + lstrlen(szTemplate), WARNMSGMAX);
              LoadString(hInst, W_SAVING_LOWER_RESOLUTION3, szTemplate + lstrlen(szTemplate), WARNMSGMAX);
              wsprintf(szMessage, szTemplate, (LPSTR)szNewRes, (LPSTR)szOldRes);
              switch (MessageBox(GetActiveWindow(), szMessage, pgmTitle, MB_OKCANCEL | MB_ICONHAND)) 
              {
                  case IDCANCEL:
                      SetCursor(oldcsr);
                      return;
                  case IDOK:
                      /* Default to saving the lower resolution */
                      wFileType = twFileType;
                      break;
              }
           }
        }
      changeDiskDir(filePath);

      /* Fall through */
   case FILEsaveas:
      if (!vfIsLink)
          if (!SaveAsNeeded())
            break;

      IsCanceled = FALSE;

      Terminatewnd();
      UpdatImg();

GetFileName:
      if (!(*fileName))
          item = FILEsaveas;

      if(item == FILEsaveas) {
         GetWildcard(namePtr, wildCard);
         lstrcpy(tempName, fileName);
         namePtr = tempName;
         pathPtr = filePath;
         fileMode = SAVEfile;
         DlgCaptionNo = FILESAVE;

         result = DoFileDialog(SAVEBOX, hWnd);
         /* if a client closes us in the midst of the SaveAs dlg, abort */
         if(!pbrushWnd[PARENTid] || !result) {
            IsCanceled = TRUE;
            break;
         }

         lstrcpy(fileName, tempName);
         SetTitle(fileName);
      }

      if(wFileType == BITMAPFILE ||
            wFileType == BITMAPFILE4 ||
            wFileType == BITMAPFILE8 ||
            wFileType == BITMAPFILE24 ||
            wFileType == MSPFILE)
         IsCanceled = !SaveBitmapFile(hWnd, 0, 0, imageWid, imageHgt, NULL);
      else
         IsCanceled = !SaveImg(hWnd, 0, 0, imageWid, imageHgt,
               imageByteWid, NULL);

      if (fOLE && !IsCanceled) {              /* OLE modification */
          if (item == FILEsaveas) {
              char sz[FILENAMElen + PATHlen];

              lstrcpy(sz, filePath);
              if (*sz)
                  lstrcat(sz, "\\");
              lstrcat(sz, fileName);

              if (vfIsLink)
                  ChangeDocName(&vpdoc, sz);
              else {
                  if (vpdoc)
                      DeleteDoc(vpdoc);
                  vpdoc = InitDoc(vpsrvr, NULL, sz);
                  UnfixMenus();
              }
          }
          if (vpdoc)
              OleSavedServerDoc(vpdoc->lhdoc);
      }
      break;

/* OLE modification -- mikel */
   case FILEupdate:
      if (vpdoc)
      {
          int Result;

          if (theTool == PICKtool && TerminateKill)
              SendMessage(pbrushWnd[PAINTid], WM_TERMINATE, 0, 0);

          if (OleSavedServerDoc(vpdoc->lhdoc) == OLE_OK)
          {
              imageFlag = FALSE;
              break;
          }
          /* If OleSavedServerDoc() fails, it is probably Excel/PowerPnt which 
           * do not update on OLE_SAVED. Hence imageFlag is not cleared.
           * Allow the user to explicitly update and exit, or continue with the
           * editing. */
          Result = DoDialog(DLG_OBJECTUPDATE, pbrushWnd[PARENTid], ObjectUpdateDlgProc);
          if (Result == FALSE)  /* update the object and exit */
          {
              iExitWithSaving = IDYES;
              DeleteDoc(vpdoc);
              DeleteServer(vpsrvr);
          }
      }
      break;
/* end of OLE modification */

   case FILEprinter:
   // Commmon printer setup dialog added 02/28/91
#ifdef BLOCKONMSG
    EnterMsgMode();
#endif
	PD.Flags = PD_PRINTSETUP;
	if(PrintDlg((LPPRINTDLG)&PD))
	  bIsPrinterDefault = FALSE;
	if(CommDlgExtendedError()){ /* If error re-initialize PD. */
		FreePrintHandles();
		PD.lStructSize 	= sizeof(PRINTDLG);
		PD.hwndOwner 	= hWnd;
		PD.nCopies	= 1;
	}

      break;

   case FILEpage:
      MCDoDialog(PAGESETUP, hWnd, PageSetDlg);
      break;

   case FILEprint:
   {
        BOOL fGraphicsPrinter = FALSE;
	int  iResult = 0;

        if (printDC = GetPrtDC())
        {
            fGraphicsPrinter = (GetDeviceCaps(printDC, RASTERCAPS) & RC_BITBLT);
            if (!fGraphicsPrinter)
            {
                DeleteDC(printDC);
                printDC = NULL;
                SimpleMessage(IDSCANTPRINTGRAPHICS, NULL, MB_OK | MB_ICONEXCLAMATION);
            }
            else
            {
                iResult = MCDoDialog(PRINTBOX, hWnd, PrintFileDlg);
		/* If the dialog is cancelled, then delete the DC.
		 */
                if (iResult == 0)
                  {
                    DeleteDC(printDC);
                    printDC = NULL;
                  }
            }
        }
    }
        break;                          

   case FILEshow:
      Terminatewnd();
      UpdatImg();
      fullWnd = CreateWindow("pbFull", NULL, WS_POPUP,
                  0, 0,
                  GetSystemMetrics(SM_CXSCREEN),
                  GetSystemMetrics(SM_CYSCREEN),
                  pbrushWnd[PARENTid], NULL, hInst, NULL);
      if(!fullWnd)
         break;

      ShowWindow(fullWnd, SHOW_OPENWINDOW);
      UpdateWindow(fullWnd);
      SetFocus(fullWnd);
      break;

   case FILEclear:
      MCDoDialog(CLEARBOX, hWnd, ClearDlg);
      break;

   case FILEexit:
      PostMessage(pbrushWnd[PARENTid], WM_SYSCOMMAND, SC_CLOSE, 0L);
      break;

   case EDITundo:
      if(bZoomedOut) {
         SendMessage(zoomOutWnd, WM_COMMAND, EDITundo, 0l);
      } else if(inMagnify) {
         SendMessage(pbrushWnd[PAINTid], WM_ZOOMUNDO, 0, 0L);
         Terminatewnd();
/* set this if we closed the box during zoomin mode  */
         if(!mouseFlag)
            CheckMenuItem(hMenu, MISCmousePos, MF_UNCHECKED);
      } else {
         Terminatewnd();
         UndoImg();
      }
      break;

   case EDITpaste:
        if (!OpenClipboard(hWnd))
            break;
        if (GetClipboardData(CF_BITMAP) || 
            GetClipboardData(CF_METAFILEPICT))  /* bitmap/metafile on clipbrd */
        {
            Terminatewnd();
            if (theTool != SCISSORStool)
                SendMessage(pbrushWnd[TOOLid], WM_SELECTTOOL, PICKtool, 0L);
            imageFlag = TRUE;
        } 
        else if (GetClipboardData(CF_TEXT))  /* only text available on the clipbrd */
        {
            if (theTool != TEXTtool)
                SendMessage(pbrushWnd[TOOLid], WM_SELECTTOOL, TEXTtool, 0L);
        }
        else
        {
            CloseClipboard();
            break;
        }
        CloseClipboard();
        SendMessage(bZoomedOut ? zoomOutWnd : pbrushWnd[PAINTid],
            WM_PASTE, 0, 0L);
        break;

   case EDITcutpict:
      SendMessage(bZoomedOut ? zoomOutWnd : pbrushWnd[PAINTid],
            WM_CUT, 0, 0L);
      break;
   case EDITcopypict:
      SendMessage(bZoomedOut ? zoomOutWnd : pbrushWnd[PAINTid],
            WM_COPY, 0, 0L);
      break;

   case EDITcopyTo:
      GetWildcard(namePtr, wildCard);
      clipName[0] = '\0';
      namePtr = clipName;
      pathPtr = clipPath;
      fileMode = SAVEfile;
      DlgCaptionNo = COPYTO;
      if(clipPath[0])
         changeDiskDir(clipPath);

      i = wFileType;

      SendMessage(bZoomedOut ? zoomOutWnd : pbrushWnd[PAINTid],
            WM_COPYTO, 0, 0L);

      wFileType = i;
      namePtr = fileName;
      pathPtr = filePath;
      break;

   case EDITpasteFrom:
      GetWildcard(namePtr, wildCard);
      namePtr = clipName;
      pathPtr = clipPath;
      fileMode = LOADfile;
      DlgCaptionNo = PASTEFROM;
      if(clipPath[0])
         changeDiskDir(clipPath);

      i = wFileType;
      if(wFileType == MSPFILE)
         wFileType = BITMAPFILE;

      SendMessage(pbrushWnd[TOOLid], WM_SELECTTOOL, PICKtool, 0L);

      if (!(result = MCDoFileDialog(LOADBOX, hWnd)))
         goto EPFErr;

      switch(RealFileType(namePtr)) {
      case BITMAPFILE:
         result = LoadBitmapFile(hWnd, namePtr, NULL);
         break;

      case PCXFILE:
         result = LoadImg(hWnd, namePtr);
         break;

      case MSPFILE:
         result = IDSNoMSPPaste;
         break;

      default: /* invalid format (user already notified) */
         goto EPFErr;
         break;
      }

      if(result)
         SimpleMessage(result, namePtr, MB_OK | MB_ICONEXCLAMATION);
      else {
         UpdateWindow(hWnd);
         SendMessage(bZoomedOut ? zoomOutWnd : pbrushWnd[PAINTid],
               WM_PASTEFROM, 0, 0L);
         imageFlag = TRUE;
      }

EPFErr:
      wFileType = i;
      break;

   case STYLEplain:
      CheckMenuItem(hMenu, STYLEplain, MF_CHECKED);
      for (i = STYLEbold; i <= STYLEshadow; ++i)
         CheckMenuItem(hMenu, i, MF_UNCHECKED);
      theFont.lfWeight = FW_MEDIUM;
      theFont.lfItalic = theFont.lfUnderline = FALSE;
      outline = shadow = FALSE;
      SendMessage(pbrushWnd[PAINTid], WM_CHANGEFONT, 0, 0L);
      break;

   case STYLEbold:
      if(theFont.lfWeight != FW_BOLD) {
         theFont.lfWeight = FW_BOLD;
         CheckMenuItem(hMenu, STYLEbold, MF_CHECKED);
      } else {
         theFont.lfWeight = FW_MEDIUM;
         CheckMenuItem(hMenu, STYLEbold, MF_UNCHECKED);
      }
      goto AllStyles;

   case STYLEitalic:
      if(!theFont.lfItalic) {
         theFont.lfItalic = TRUE;
         CheckMenuItem(hMenu, STYLEitalic, MF_CHECKED);
      } else {
         theFont.lfItalic = FALSE;
         CheckMenuItem(hMenu, STYLEitalic, MF_UNCHECKED);
      }
      goto AllStyles;

   case STYLEunderline:
      if(!theFont.lfUnderline) {
         theFont.lfUnderline = TRUE;
         CheckMenuItem(hMenu, STYLEunderline, MF_CHECKED);
      } else {
         theFont.lfUnderline = FALSE;
         CheckMenuItem(hMenu, STYLEunderline, MF_UNCHECKED);
      }
      goto AllStyles;

   case STYLEoutline:
      if(!outline) {
         outline = TRUE;
         shadow = FALSE;
         CheckMenuItem(hMenu, STYLEoutline, MF_CHECKED);
         CheckMenuItem(hMenu, STYLEshadow, MF_UNCHECKED);
      } else {
         outline = FALSE;
         CheckMenuItem(hMenu, STYLEoutline, MF_UNCHECKED);
      }
      goto AllStyles;

   case STYLEshadow:
      if(!shadow) {
         shadow = TRUE;
         outline = FALSE;
         CheckMenuItem(hMenu, STYLEshadow, MF_CHECKED);
         CheckMenuItem(hMenu, STYLEoutline, MF_UNCHECKED);
      } else {
         shadow = FALSE;
         CheckMenuItem(hMenu, STYLEshadow, MF_UNCHECKED);
      }
      goto AllStyles;

AllStyles:
      if(theFont.lfWeight==FW_MEDIUM
            && !theFont.lfItalic
            && !theFont.lfUnderline
            && !outline && !shadow)
         CheckMenuItem(hMenu, STYLEplain, MF_CHECKED);
      else
         CheckMenuItem(hMenu, STYLEplain, MF_UNCHECKED);

      SendMessage(pbrushWnd[PAINTid], WM_CHANGEFONT, 0, 0L);
      break;

   case FONTS:
   {
      LOGFONT LogFont;
      HDC hDC;
      CHOOSEFONT cfStruct;
      int Result;

      TerminateKill = FALSE;
      hDC = GetDC(hWnd);
      LogFont = theFont;
      cfStruct.lStructSize = sizeof(CHOOSEFONT);
      cfStruct.hwndOwner = hWnd;
      cfStruct.hDC = hDC;
      cfStruct.lpLogFont = &LogFont;
      cfStruct.Flags = CF_SCREENFONTS | CF_EFFECTS | 
                       CF_INITTOLOGFONTSTRUCT | CF_ENABLETEMPLATE;  
      cfStruct.rgbColors = rgbColor[theForeg];
      cfStruct.lCustData = 0L;
      cfStruct.lpfnHook = (FARPROC)NULL;
      cfStruct.lpTemplateName = (LPSTR)MAKEINTRESOURCE(DLG_FONT);
      cfStruct.hInstance = hInst;
      cfStruct.lpszStyle = NULL;
      cfStruct.nFontType = SCREEN_FONTTYPE;
      cfStruct.nSizeMin = 0;
      cfStruct.nSizeMax = 0;
#ifdef BLOCKONMSG
      EnterMsgMode();
#endif
      Result = ChooseFont(&cfStruct);
      ReleaseDC(hWnd, hDC);
      TerminateKill = TRUE;
      if (Result)
      {
         theFont = LogFont;
         for (i = STYLEplain; i <= STYLEshadow; ++i)
             CheckMenuItem(hMenu, i, MF_UNCHECKED);

         if (theFont.lfWeight == FW_BOLD) 
             CheckMenuItem(hMenu, STYLEbold, MF_CHECKED);
         if (theFont.lfItalic)
             CheckMenuItem(hMenu, STYLEitalic, MF_CHECKED);
         if (theFont.lfUnderline)
             CheckMenuItem(hMenu, STYLEunderline, MF_CHECKED);
         if (theFont.lfWeight==FW_MEDIUM
             && !theFont.lfItalic
             && !theFont.lfUnderline
             && !outline && !shadow)
             CheckMenuItem(hMenu, STYLEplain, MF_CHECKED);

         SendMessage(pbrushWnd[PAINTid], WM_CHANGEFONT, 0, 0);
      }
   }
      break;

   case PICKflipH:
   case PICKflipV:
   case PICKinverse:
   case PICKsg:
   case PICKtilt:
      SendMessage(pbrushWnd[PAINTid], WM_PICKFLIPH + item - PICKflipH, 0, 0L);
      break;

   case PICKclear:
      CheckMenuItem(hMenu, PICKclear,
            ((clearFlag ^= TRUE) ? MF_CHECKED : MF_UNCHECKED));
      break;

   case MISCzoomIn:
      if(bZoomedOut) {
         PostMessage(zoomOutWnd, WM_KEYDOWN, VK_ESCAPE, 0l);
      } else {
         zoomAmount = 8;
         CalcView();
         Terminatewnd();
         UpdatImg();
         inZoom = TRUE;

         EnableMenuItem(hMenu, ZOOMundo, MF_ENABLED | MF_BYCOMMAND);
         EnableMenuItems(hMenu, MiZoInEn1, MF_GRAYED | MF_BYCOMMAND);

         EnableMenuItems(hMenu, MiZoInEn2, MF_GRAYED | MF_BYPOSITION);
         DrawMenuBar(pbrushWnd[PARENTid]);

         if(theTool != ROLLERtool)
            SendMessage(pbrushWnd[TOOLid], WM_SELECTTOOL, BRUSHtool, 0L);
         EnableWindow(pbrushWnd[TOOLid], FALSE);

         DrawProc = ZoomInDP;
         cursTool = ZOOMINtool;
         DrawCursor = NULL;
         PbSetCursor(DrawCursor = NULL);
      }
      break;

   case MISCzoomOut:
      if(inMagnify || inZoom) {
         SendMessage(hWnd, WM_COMMAND, ZOOMaccept, 0L);
         break;
      }
      Terminatewnd();
      UpdatImg();

      zoomOutWnd = CreateWindow("pbZoomOut", NULL,
                  WS_CHILD | WS_BORDER | WS_OVERLAPPED,
                  pbrushRct[PAINTid].left, pbrushRct[PAINTid].top,
                  pbrushRct[PAINTid].right - pbrushRct[PAINTid].left,
                  pbrushRct[PAINTid].bottom - pbrushRct[PAINTid].top,
                  pbrushWnd[PARENTid], NULL, hInst, NULL);
      if(!zoomOutWnd)
         break;

      ShowWindow(pbrushWnd[PAINTid], SW_HIDE);
      ShowWindow(zoomOutWnd, SW_SHOWNA);
      UpdateWindow(zoomOutWnd);
      SetFocus(zoomOutWnd);

      bZoomedOut = TRUE;

      EnableMenuItem(hMenu, ZOOMundo, MF_ENABLED | MF_BYCOMMAND);
      EnableMenuItems(hMenu, MiZoOtEn1, MF_GRAYED | MF_BYCOMMAND);

      EnableMenuItems(hMenu, MiZoInEn2, MF_GRAYED | MF_BYPOSITION);
      DrawMenuBar(pbrushWnd[PARENTid]);
      break;

   case ZOOMaccept:
      if(inMagnify || inZoom)
         SendMessage(pbrushWnd[PAINTid], WM_ZOOMACCEPT, 0, 0L);
      else if(bZoomedOut) {
                /* accept the paste*/
         SendMessage(zoomOutWnd, WM_COMMAND, ZOOMaccept, 0l);
                /* clean up any DC's or other junk */
         SendMessage(zoomOutWnd, WM_COMMAND, EDITundo, 0l);
      }
      Terminatewnd();
      inMagnify = inZoom = FALSE;
/* set this if we closed the box during zoomin mode  */
      if(!mouseFlag)
         CheckMenuItem(hMenu, MISCmousePos, MF_UNCHECKED);
      break;

   case MISCbrush:
      MCDoDialog(BRUSHBOX, hWnd, BrushDlg);
      break;

   case MISCOmitPictureFormat:
   {
      char szBuf[4];

      fOmitPictureFormat = !fOmitPictureFormat;
      wsprintf(szBuf, "%d", fOmitPictureFormat);
      WriteProfileString(winIniAppName, winIniOmitPictureFormat, szBuf);
   }
      break;          

   case MISCeditColor:
      Terminatewnd();
      UpdatImg();
      if(hDlgModeless = colorWnd =
            CreateDialog(hInst, MAKEINTRESOURCE(COLORBOX),
            pbrushWnd[PARENTid], lpColorDlg)) {
         EnableWindow(pbrushWnd[PAINTid], FALSE);
         EnableWindow(pbrushWnd[TOOLid], FALSE);
         EnableWindow(pbrushWnd[SIZEid], FALSE);

         EnableMenuItems(hMenu, MiEdCoEn, MF_GRAYED | MF_BYPOSITION);
         DrawMenuBar(pbrushWnd[PARENTid]);
      } else {
         SimpleMessage(IDSNotEnufMem, NULL, MB_OK  | MB_ICONHAND);
      }
      break;

   case MISCgetColor:
      lstrcpy(wildCard, "*.PAL");
      namePtr = tempName;
      pathPtr = colorPath;
      fileMode = LOADfile;
      DlgCaptionNo = COLORLOAD;

      if (!(result = MCDoFileDialog(CLRLDBOX, hWnd)))
         break;

      LoadColr(hWnd, tempName);
      break;

   case MISCsaveColor:
      lstrcpy(wildCard, "*.PAL");
      tempName[0] = '\0';
      namePtr = tempName;
      pathPtr = colorPath;
      fileMode = SAVEfile;
      DlgCaptionNo = COLORSAVE;

      if (!(result = MCDoFileDialog(CLRSVBOX, hWnd)))
         break;

      SaveColr(hWnd, tempName);
      break;

   case MISCmousePos:
      if(mouseFlag) {
         if(DestroyWindow(mouseWnd)) {
            CheckMenuItem(hMenu, MISCmousePos, MF_UNCHECKED);
            mouseFlag = FALSE;
         }
      } else {
         if(mouseWnd = CreateDialog(hInst, MAKEINTRESOURCE(MOUSEBOX),
               pbrushWnd[PARENTid], lpMouseDlg)) {
            mouseFlag = TRUE;
            CheckMenuItem(hMenu, MISCmousePos, MF_CHECKED);
            SetActiveWindow(pbrushWnd[PARENTid]);
         } else {
            SimpleMessage(IDSNotEnufMem, NULL, MB_OK  | MB_ICONHAND);
         }
      }
      break;

   case WINDOWtool:
      /* Must update the image before showing the new window
       */
      Terminatewnd();
      UpdatImg();

      if(GetMenuState(hMenu, WINDOWtool, MF_BYCOMMAND) & MF_CHECKED) {
         CheckMenuItem(hMenu, WINDOWtool, MF_BYCOMMAND | MF_UNCHECKED);
         ShowWindow(pbrushWnd[SIZEid], SW_HIDE);
         ShowWindow(pbrushWnd[TOOLid], SW_HIDE);
      } else {
         CheckMenuItem(hMenu, WINDOWtool, MF_BYCOMMAND | MF_CHECKED);
         ShowWindow(pbrushWnd[TOOLid], SW_SHOWNA);
         ShowWindow(pbrushWnd[SIZEid], SW_SHOWNA);
      }
      goto AllWindows;

   case WINDOWpalette:
      /* Must update the image before showing the new window
       */
      Terminatewnd();
      UpdatImg();

      if(GetMenuState(hMenu, WINDOWpalette, MF_BYCOMMAND) & MF_CHECKED) {
         CheckMenuItem(hMenu, WINDOWpalette, MF_BYCOMMAND | MF_UNCHECKED);
         ShowWindow(pbrushWnd[COLORid], SW_HIDE);
      } else {
         CheckMenuItem(hMenu, WINDOWpalette, MF_BYCOMMAND | MF_CHECKED);
         ShowWindow(pbrushWnd[COLORid], SW_SHOWNA);
      }
      goto AllWindows;

AllWindows:
      CalcWnds(NOCHANGEWINDOW, NOCHANGEWINDOW, NOCHANGEWINDOW, NOCHANGEWINDOW);
/* the SIZE message puts the windows in the right spot */
      GetClientRect(pbrushWnd[PARENTid], &rWind);
      SendMessage(pbrushWnd[PARENTid], WM_SIZE,
            SIZENORMAL, MAKELONG(rWind.right, rWind.bottom));
      InvalidateRect(pbrushWnd[PAINTid], NULL, FALSE);
      BringWindowToTop(pbrushWnd[PAINTid]);
      break;

   case MENU_INDEX:
      Help(hWnd, HELP_INDEX, 0L);
      break;
 
   case MENU_SEARCH:
      Help(hWnd, HELP_PARTIALKEY, (DWORD)(LPSTR)"");
      break;

   case MENU_USINGHELP:
      Help(hWnd, HELP_HELPONHELP, 0L);
      break;

   case MENUabout:
      if(ShellAbout(hWnd, pgmTitle, "", LoadIcon(hInst, (LPSTR)pgmName)) == -1)
	SimpleMessage(IDSNotEnufMem, NULL, MB_OK|MB_ICONHAND|MB_SYSTEMMODAL);
      	
      break;
 
#ifdef SPECIAL
   case DEBUG_GRIDLINES:
      if (wGridLines == MF_CHECKED)
         wGridLines = MF_UNCHECKED;
      else
         wGridLines = MF_CHECKED;
      CheckMenuItem(hMenu, item, wGridLines);
      break;

    case DEBUG_IMAGEPALETTE:
        if (IsWindow(hWndPal) && IsWindowVisible(hWndPal)) {
            ShowWindow(hWndPal, FALSE);
        } else if (IsWindow(hWndPal)) {
            ShowWindow(hWndPal, TRUE);
        } else {
            hWndPal = CreatePalWnd(pbrushWnd[PARENTid], hPalette);
        }
        break;

    case DEBUG_EYEDROPPER:
        PickupColor();
        break;

#endif

#ifdef DEBUG

   case DEBUG_GLOBALCOMPACT:
      GlobalCompact(-1L);
      break;

#endif

   default:
      break;
   }

   SetCursor(oldcsr);
}

int PUBLIC GetImageFileType(int Pixels) {
    if (!Pixels)
        Pixels = imagePixels * imagePlanes;

    /* Sweet success, set the default file type */
    if (Pixels > 8)        return BITMAPFILE24;
    else if (Pixels > 4)   return BITMAPFILE8;
    else if (Pixels > 1)   return BITMAPFILE4;
    else                   return BITMAPFILE;
}

BOOL GetPrintParms(
    HDC hDC) 
    {
   HDC hPrintDC, dc;
   extern int hSizePrt;
   extern int vSizePrt;
   extern int hResPrt; 
   extern int vResPrt; 
   extern int xPelsPrt;
   extern int yPelsPrt;

   /* check for printer driver */
   if (!hDC)
      hPrintDC = GetPrtDC();
   else
      hPrintDC = hDC;

   dc = (hPrintDC ? hPrintDC : GetDisplayDC(pbrushWnd[PARENTid]));

   if(!dc)
      return(FALSE);

   hSizePrt = GetDeviceCaps(dc, HORZSIZE);
   vSizePrt = GetDeviceCaps(dc, VERTSIZE);
   hResPrt = GetDeviceCaps(dc, HORZRES);
   vResPrt = GetDeviceCaps(dc, VERTRES);
   xPelsPrt = GetDeviceCaps(dc, LOGPIXELSX);
   yPelsPrt = GetDeviceCaps(dc, LOGPIXELSY);

   if (!hDC && hPrintDC) {
      DeleteDC(hPrintDC);
      return TRUE;
   } else if (!hPrintDC) {
      ReleaseDC(pbrushWnd[PARENTid], dc);
      return FALSE;
   }
}

BOOL SaveFileNameOK(
    char szPath[],
    char szFile[])
{
    OFSTRUCT of;
/* EDH 9 Oct 91
 * Check if ".\file" exists instead of "file". The Windows dir gets searched
 * if the dot isn't specified (if no dir is specified).
 */
    char szDotFile[FILENAMElen];

    if (*szPath)
        changeDiskDir(szPath);
    if (IsReadOnly(szFile)) {
       SimpleMessage(IDSReadOnly, szFile, MB_OK | MB_ICONEXCLAMATION);
       return FALSE;
    }
    return TRUE;
}


BOOL FAR PASCAL ObjectUpdateDlgProc(HWND hDlg, WORD message, WORD wParam, DWORD lParam)
{

   switch (message) {
       case WM_COMMAND:
           switch (wParam) {
               case IDCANCEL:
               case IDD_CONTINUEEDIT:
                   EndDialog(hDlg, TRUE);
                   break;

               case IDD_UPDATEEXIT:
                   EndDialog(hDlg, FALSE);
                   break;

               default:
                   break;
           }
           break;

       case WM_INITDIALOG:
       {
           char szMsg[200];
           char szStr[100];

           LoadString(hInst, IDS_OBJECTUPDATE, szStr, sizeof(szStr));
           wsprintf((LPSTR)szMsg, (LPSTR)szStr, (LPSTR)szClientName, (LPSTR)pgmTitle);
           SetDlgItemText(hDlg, IDD_TEXT, szMsg);
           return TRUE; /* default Push button gets the focus */
       }
           break;
       default:
           break;
   }

   return FALSE;
}

    
