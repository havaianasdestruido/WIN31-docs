/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*                                                       *
*   file:   INITGLOB.c                                  *
*   system: PC Paintbrush for MS-Windows                *
*   descr:  windows main global init routine            *
*   date:   04/07/87 @ 15:30                            *
*                                                       *
********************************************************/
#define WIN31
#include "onlypbr.h"
#undef NOWINMESSAGES
#undef NOKERNEL
#undef NOLSTRING
#undef NOWINSTYLES
#undef NOSYSMETRICS
#undef NOMB
#undef NOSHOWWINDOW
#undef NOMEMMGR
#undef NOMENUS			/* Undefined for OLE -- mikel */
#undef NOATOM

#include <string.h>
#include <windows.h>
#include "pbrush.h"
#include "pbserver.h"		
#include "shellapi.h"

#ifdef PENWIN
#include <penwin.h>
#endif

#if defined(DBCS_IME) && defined(KOREA)
#include <ime.h>
#endif

extern BOOL drawing, moving;
extern BOOL inMagnify, bZoomedOut;
extern WORD wFileType;
extern HPALETTE hPalette;
extern int theTool, theSize, theForeg, theBackg, theBrush;
extern int cursTool;
extern POINT aspect;
extern struct csstat CursorStat;
extern DWORD colorColor[], bwColor[];
extern DWORD defltColor[], defltBW[];
extern HWND pbrushWnd[MAXwnds];
extern char pgmTitle[], *pbrushWndClass[];
extern HANDLE hInst;
extern char NotEnoughMem[];
extern FARPROC lpMouseDlg;
extern FARPROC lpColorDlg;
extern FARPROC lpNullWP;
extern int FontHeight;
extern LOGFONT theFont;
extern RECT pbrushRct[];
extern char *cuArray[];
extern BOOL bIsPrinterDefault;
extern int horzDotsMM, vertDotsMM;
extern DWORD *rgbColor;
extern PROC dpArray[];
extern int nNewImageWidth, nNewImageHeight, nNewImagePlanes, nNewImagePixels;
extern char *namePtr, *pathPtr, noFile[];
extern char fileName[], tempName[];
extern char filePath[], tempPath[];
extern char winIniAppName[], winIniHelpName[];
extern char winIniOmitPictureFormat[];
extern char winIniHeightName[], winIniWidthName[], winIniClrName[];
extern int (*DrawProc)();
extern int nSizeNum,nSizeDen;
extern RECT imageRect;
extern char deviceStr[];
extern int imageWid, imageHgt;
extern char szHeader[], szFooter[];
extern BOOL bFileLoaded;
extern int fOmitPictureFormat;

/* pen windows */
VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL) = NULL;
#ifdef PENWIN
int (FAR PASCAL *lpfnProcessWriting)(HWND, LPRC) = NULL;
BOOL (FAR PASCAL *lpfnCorrectWriting)(HWND, LPSTR, int, LPRC, DWORD, DWORD) = NULL;
BOOL (FAR PASCAL *lpfnTPtoDP)(LPPOINT, int) = NULL; 
BOOL (FAR PASCAL *lpfnIsPenEvent)( WORD, LONG) = NULL;

#endif

PRINTDLG PD;
/* OLE additions -- mikel */
BOOL fInvisible = FALSE;                /* Are we /embedding, the first time? */
char szEmbedding[] = "-Embedding";
char szEmbedding2[] = "/Embedding";
BOOL Contains(LPSTR lpCmdLine, LPSTR szEmbedding);

/* Function to determine if the command line passed to PBRUSH contains the
   print file command, i.e. "pbrush /p <filename>".
 */
BOOL NEAR PASCAL IsCommandPrint(LPSTR lpszCmdLine)
{
	LPSTR tmpCmd = lpszCmdLine;

	while(*tmpCmd != '/' && *tmpCmd != '\0')
		tmpCmd++;
	if(!*tmpCmd)
		return FALSE;
	else {
		if(tmpCmd[1] == 'p' || tmpCmd[1] == 'P'){
			/* get rid of /p  */
			for(;tmpCmd[2];tmpCmd++)
				tmpCmd[0] = tmpCmd[2];
			*tmpCmd = 0;
			return TRUE;
		} else
			return FALSE;
	}
}

#define SBYTE(l,b) ((int)((l>>(b*8))&0xffL))

static int cntr;

short FAR PASCAL EnumPens(LOGPEN FAR *lpLogPen, COLORREF FAR *lpData)
{
   if(lpLogPen->lopnStyle == PS_SOLID
         && !(lpLogPen->lopnColor&0xff000000L)) {
      if(cntr < MAXcolors)
         lpData[cntr++] = lpLogPen->lopnColor;
      else
         return(FALSE);
   }

   return(TRUE);
}

static void NEAR PASCAL FindBestColors(HDC hDC, HANDLE hInstApp)
{
   long nPens;
   FARPROC lpfnEnumPens;
   int i, j, indexi, indexj, nDiff, maxDiff;
   COLORREF dCol, rCol;
   COLORREF FAR *devColors;
   BOOL FAR *devUsed, reqUsed[MAXcolors];
   HANDLE hDevColors, hDevUsed;

   nPens = GetDeviceCaps(hDC, NUMPENS);
    if (nPens == -1)    /* too many? use the default color table */
        return;   
   hDevColors = GlobalAlloc(GMEM_MOVEABLE, nPens*sizeof(COLORREF));
   hDevUsed = GlobalAlloc(GMEM_MOVEABLE, nPens*sizeof(BOOL));
   devColors = (COLORREF FAR *)GlobalLock(hDevColors);
   devUsed = (BOOL FAR *)GlobalLock(hDevUsed);

   cntr = 0;

   lpfnEnumPens = MakeProcInstance((FARPROC)EnumPens, hInstApp);
   EnumObjects(hDC, OBJ_PEN, lpfnEnumPens, (LPSTR)devColors);
   FreeProcInstance(lpfnEnumPens);

   for(i=0; i<MAXcolors; ++i)
      reqUsed[i] = FALSE;
   for(i=0; i<(int)nPens; ++i)
      devUsed[i] = FALSE;

   for(i=0; i<MAXcolors; ++i) {
      maxDiff = 255 + 255 + 255 + 1;

/* find the color in our requested table that matches the closest */
      for(j=0; j<cntr; ++j) {
         if(devUsed[j])
            continue;

         dCol = devColors[j];
         rCol = defltColor[i];
         nDiff = abs(SBYTE(dCol, 0) - SBYTE(rCol, 0))
               + abs(SBYTE(dCol, 1) - SBYTE(rCol, 1))
               + abs(SBYTE(dCol, 2) - SBYTE(rCol, 2));
         if(maxDiff > nDiff) {
            maxDiff = nDiff;
            indexi = i;
            indexj = j;
         }
      }

      if(maxDiff < 64) {
         defltColor[indexi] = devColors[indexj];
         devUsed[indexj] = TRUE;
         reqUsed[indexi] = TRUE;
      }
   }

   while(1) {
      maxDiff = 255 + 255 + 255 + 1;

      for(j=0; j<cntr; ++j) {
         if(devUsed[j])
            continue;

/* find the color in our requested table that matches the closest */
         for(i=0; i<MAXcolors; ++i) {
            if(reqUsed[i])
               continue;

            dCol = devColors[j];
            rCol = defltColor[i];
            nDiff = abs(SBYTE(dCol, 0) - SBYTE(rCol, 0))
                  + abs(SBYTE(dCol, 1) - SBYTE(rCol, 1))
                  + abs(SBYTE(dCol, 2) - SBYTE(rCol, 2));
            if(maxDiff > nDiff) {
               maxDiff = nDiff;
               indexi = i;
               indexj = j;
            }
         }
      }

      if(maxDiff >= 255 + 255 + 255 + 1)
         break;

      defltColor[indexi] = devColors[indexj];
      devUsed[indexj] = TRUE;
      reqUsed[indexi] = TRUE;
   }

   GlobalUnlock(hDevColors);
   GlobalUnlock(hDevUsed);
   GlobalFree(hDevColors);
   GlobalFree(hDevUsed);
}

WndInitGlob(HANDLE hInst, LPSTR lpCmdLine, int cmdShow)
{
   HDC parentDC;
   int wid, hgt;
   int i;
   WORD numcolors;
   char szIniColor[10];
   char ach[40];
   BOOL bColor;
   RECT rWind;
   BOOL CommandLinePrint;

   /* Let Commdlg retrieve default printer so we can modify printer
    * settings with hDevMode.
    */
    // Initialize the PRINTDLG structure
   PD.lStructSize	= sizeof(PRINTDLG);
   PD.hDevMode		= NULL;
   PD.hDevNames		= NULL;
   PD.hInstance		= hInst;
   PD.hwndOwner 	= NULL;
   PD.nCopies		= 1;


   /* Able to print a file from command line if of form "pbrush /p <file>" */
   CommandLinePrint = IsCommandPrint(lpCmdLine);
   if(CommandLinePrint)
      bFileLoaded = FALSE;  	/* Ensure a file is loaded before printing. */

   if (GetWinFlags() & WF_PMODE) {   /* Are we in real mode today? */

      /* OLE:  Initialize the Server, Document, Item Virtual Tables */
      /* NOTE:  This must be done before the main window is created */
      InitVTbls(hInst);

      /* OLE server initialization call */
      fOLE = InitServer(hInst);
   }

   /* Initialize the new dialogs */
   InitNewDialogs(hInst);

   LoadString(hInst, IDSNotEnufMem, NotEnoughMem, 127);
   LoadString(hInst, IDSuntitled, noFile, UNTITLEDlen);

            /* miscellaney */
   drawing = FALSE;
   moving = FALSE;
   inMagnify = FALSE;
   bZoomedOut = FALSE;
   wFileType = BITMAPFILE4;
   hPalette = NULL;

            /* initialize command variables */
   theTool = BRUSHtool;
   cursTool = BRUSHtool;
   DrawProc = BrushDP;
   theForeg = 1;
   theBackg = 0;
   theSize = 2;
   aspect.x = theSize + 1;
   aspect.y = theSize + 1;
   theBrush = RECTbrush;
   CursorStat.allowed = TRUE;
   CursorStat.noted = FALSE;

         /* create parent window */
   pbrushWnd[PARENTid] = CreateWindow((LPSTR)pbrushWndClass[PARENTid],
         (LPSTR)pgmTitle,
         WS_TILEDWINDOW,
         CW_USEDEFAULT, CW_USEDEFAULT,
         CW_USEDEFAULT, CW_USEDEFAULT,
         (HWND)NULL, (HMENU)NULL,
         hInst, (LPSTR)NULL);

   if(!pbrushWnd[PARENTid]) {
      FreeImg();
      PbrushOkError(IDSNotMemAvail, MB_OK | MB_ICONASTERISK);
      return(FALSE);
   }

   /* This would be a way low memory situation
    */
   if (!(lpMouseDlg = MakeProcInstance(MouseDlg,hInst))
	 || !(lpColorDlg = MakeProcInstance(ColorDlg,hInst))
	 || !(lpNullWP = MakeProcInstance(NullWP, hInst)))
      goto NoMemory;

   /* All processing of drag/drop files is done the under WM_DROPFILES*/
   DragAcceptFiles(pbrushWnd[PARENTid],TRUE); /* Proccess dragged and dropped files. */
   PD.hwndOwner		= pbrushWnd[PARENTid];

            /* these are needed over a wide span of time */
	if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),
        "RegisterPenApp"))
        (*lpfnRegisterPenApp)(1, TRUE);
#ifdef PENWIN
	{
	lpfnProcessWriting = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),"ProcessWriting");
	lpfnCorrectWriting = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),"CorrectWriting");
	lpfnTPtoDP = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),"TPtoDP");
	lpfnIsPenEvent = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS),"IsPenEvent");
	}
#endif


   /* initialize the logical font */
   GetObject(GetStockObject(SYSTEM_FONT), sizeof(LOGFONT), &theFont);
   FontHeight = theFont.lfHeight;

   /* calculate max size of paint window (zoomed) */
   wid = GetSystemMetrics(SM_CXFULLSCREEN);
   hgt = GetSystemMetrics(SM_CYFULLSCREEN) - GetSystemMetrics(SM_CYMENU);
   pbrushRct[PARENTid].right = wid;
   pbrushRct[PARENTid].bottom = hgt;

   for(i=0; i<MAXtools; ++i)
      cuArray[i] = (char *)NULL;
   cuArray[ROLLERtool] = "flood";

/* font and printer initializers */
   bIsPrinterDefault = TRUE;

   if(parentDC = GetDisplayDC(pbrushWnd[PARENTid])) {
      /* calculate screen dimension ratios by getting twips mode extents */
      horzDotsMM = (int) ((GetDeviceCaps(parentDC, HORZRES) * 100L)
            / GetDeviceCaps(parentDC, HORZSIZE));
      vertDotsMM = (int) ((GetDeviceCaps(parentDC, VERTRES) * 100L)
            / GetDeviceCaps(parentDC, VERTSIZE));

      numcolors = GetDeviceCaps(parentDC, NUMCOLORS);
      FindBestColors(parentDC, hInst);

      ReleaseDC(pbrushWnd[PARENTid], parentDC);
   } else {
      horzDotsMM = 100;
      vertDotsMM = 100;

      numcolors = 2;

      PbrushOkError(IDSNoDC, MB_ICONHAND);
   }

   /* initialize color pattern vectors */
   for(i=0; i<MAXcolors; ++i) {
      colorColor[i] = defltColor[i];
      bwColor[i] = defltBW[i];
   }

   pbrushWnd[PAINTid] = (HWND)NULL;   /* turn off rewrite or a bit */
         /* calculate dimensions of, create and show child windows */
   CalcWnds(SHOWWINDOW, SHOWWINDOW, SHOWWINDOW, SHOWWINDOW);

/* OLE Modifications start -- mikel */
    if (fOLE && (fServer = (Contains(lpCmdLine, (LPSTR)szEmbedding)
                          || Contains(lpCmdLine, (LPSTR)szEmbedding2)))) {

        fInvisible = TRUE;
    }

    fileName[0] = '\0';
    filePath[0] = '\0';

    /* Don't initialize the document if embedding, BECAUSE...
       we will be called to create the document later. */

/* OLE modifications end -- mikel */

    while (*lpCmdLine == ' ')
	lpCmdLine++;

    /* Start file loading if one was specified on command line */
    SetupFileVars(lpCmdLine);

   for(i=1; i<MAXwnds; ++i) {
      pbrushWnd[i] = CreateWindow(pbrushWndClass[i],
            (LPSTR)NULL,
            WS_CHILD | ((TOOLid == i) ? 0L : WS_BORDER) |
            ((PAINTid == i) ? (WS_VSCROLL | WS_HSCROLL) : 0L),
            pbrushRct[i].left, pbrushRct[i].top,
            pbrushRct[i].right - pbrushRct[i].left,
            pbrushRct[i].bottom - pbrushRct[i].top,
            pbrushWnd[PARENTid], i, hInst, (LPSTR)NULL);
      if(pbrushWnd[i] == NULL) {
NoMemory:
         FreeImg();
	 PbrushOkError(IDSNotMemAvail, MB_OK | MB_ICONASTERISK);
	 goto DestroyParent;
      }
      ShowWindow(pbrushWnd[i], SHOW_OPENWINDOW);
   }

   GetProfileString(winIniAppName, winIniClrName, "COLOR", szIniColor, 9);

   bColor = (numcolors > 2) ? (!lstrcmpi("COLOR", szIniColor)) : FALSE;
   if(bColor)
      rgbColor = colorColor;
   else {
      dpArray[COLORERASERtool] = EraserDP;
      rgbColor = bwColor;
   }

   /* Copy metafile format during Edit.Cut/Copy ? */
   fOmitPictureFormat = GetProfileInt(winIniAppName, winIniOmitPictureFormat, FALSE);

   nNewImageWidth = GetProfileInt(winIniAppName, winIniWidthName, wid);
   nNewImageHeight = GetProfileInt(winIniAppName, winIniHeightName, hgt);
   nNewImagePlanes = (bColor ? 0 : 1);
   nNewImagePixels = (bColor ? 0 : 1);

            /* display program title */
   SetTitle(noFile);

         /* Set default extensions for .pcx and .bmp files */
   if (!GetProfileString("extensions", "bmp", "", ach, sizeof(ach)))
      WriteProfileString("extensions", "bmp", "pbrush.exe ^.bmp");
   if (!GetProfileString("extensions", "pcx", "", ach, sizeof(ach)))
      WriteProfileString("extensions", "pcx", "pbrush.exe ^.pcx");

   InitDecimal(NULL);

/* the SIZE message puts the windows in the right spot */
   GetClientRect(pbrushWnd[PARENTid], &rWind);
   SendMessage(pbrushWnd[PARENTid], WM_SIZE,
         SIZENORMAL, MAKELONG(rWind.right, rWind.bottom));
/* the WININICHANGE message initializes the font menu and the printers */
   PostMessage(pbrushWnd[PARENTid], WM_WININICHANGE, 0, 0L);


    /* the FILEnew message creates a new image */
    if (!(*fileName))
        SendMessage(pbrushWnd[PARENTid], WM_COMMAND, FILEnew, 0L);
    else
        SendMessage(pbrushWnd[PARENTid], WM_COMMAND, FILEload, 0L);

#if defined(DBCS_IME) && defined(KOREA)
    /* REVIEW: Correct this position for setting level 90.12.17 by sangl */
    {
    HANDLE  hKs;
    LPIMESTRUCT lpKs;

    hKs = GlobalAlloc (GMEM_MOVEABLE|GMEM_DDESHARE,(LONG)sizeof(IMESTRUCT));
    lpKs = (LPIMESTRUCT)GlobalLock(hKs);
    lpKs->fnc = IME_SETLEVEL;
    lpKs->wParam = 3;
    GlobalUnlock(hKs);
    SendIMEMessage (pbrushWnd[PARENTid], MAKELONG(hKs,0));
    GlobalFree(hKs);
    }
#endif

    if (*lpCmdLine && fOLE && fInvisible)
    {
        /* OLE modification:  If we succeeded open a new document */
        if (bFileLoaded) 
            vpdoc = InitDoc(vpsrvr, NULL, lpCmdLine);
        else
	    goto CloseParent;
    }

    if (CommandLinePrint && bFileLoaded)
    {
//    	HMENU hMenu;
//  may need to init the theFont structure.
//	    hMenu = GetMenu(pbrushWnd[PARENTid]);
//        BuildFontMenu(hMenu);
        SendMessage(pbrushWnd[PARENTid], WM_COMMAND, FILEprint, 0L);
CloseParent:
    	SendMessage(pbrushWnd[PARENTid], WM_CLOSE, 0, 0L);
	return(FALSE);
    } else
    {
        /* activate and display parent window */
        ShowWindow(pbrushWnd[PARENTid], cmdShow);
        UpdateWindow(pbrushWnd[PARENTid]);
        return TRUE;
    }

/* end of OLE modifications -- mikel */

DestroyParent:
   DestroyWindow(pbrushWnd[PARENTid]);
   return(FALSE);
}

void SetupFileVars(
    LPSTR szPath)
{
    LPSTR lpStr;
    char c;

    if (*szPath) 
    {
        /* add .BMP extension if one doesn't exist */
        MakeValidFilename(szPath, ".BMP");
        /* search backwards for path seperator of beginning of string */
        for (lpStr = szPath + lstrlen(szPath);
             lpStr > szPath && *lpStr != '\\';
             lpStr = AnsiPrev(szPath, lpStr)) 
             /* do nothing */ ;

        /* if we are sitting on path character move forward */
        if (*lpStr == '\\')
            lpStr = AnsiNext(lpStr);

        /* save the filename */
        namePtr = fileName;
        lstrcpy(namePtr, lpStr);
        /* save the path */
        pathPtr = filePath;
        lpStr = AnsiPrev(szPath, lpStr);
        c = *lpStr;
        *lpStr = '\0';
        lstrcpy(pathPtr, szPath);
        *lpStr = c;     /* restore command line, don't mess it up */
        /* if there was no path get the current path */
        if(!(*pathPtr))
            getcwd(pathPtr,PATHlen);
        /* load the file */
        *tempName = *tempPath = '\0';
    }
}

#if 0
/* This doesn't seem to be called anywhere
 */
void WndTermGlob()
{
   FreeProcInstance(lpMouseDlg);
   FreeProcInstance(lpColorDlg);
   FreeProcInstance(lpNullWP);
    if (lpfnRegisterPenApp)
        (*lpfnRegisterPenApp)(1, FALSE);
}
#endif

/* New function added for OLE -- mikel */
BOOL Contains(LPSTR lpString, LPSTR lpPattern) {
    LPSTR lpTmp;
    LPSTR lpTmp2;

    while (TRUE) {
        while (*lpString && *lpString != *lpPattern)
            lpString++;

        if (!(*lpString))
            return FALSE;

        lpTmp = lpPattern;
        lpTmp2 = lpString++;
        while (*lpTmp && *lpTmp2 && *lpTmp == *lpTmp2) {
            lpTmp++; lpTmp2++;
	}

        if (!(*lpTmp)) {
            /* Wipe out the "/embedding" string */
            lstrcpy(--lpString, lpTmp2);
            return TRUE;
        }

        if (!(*lpTmp2))
            return FALSE;
    }
}
/* end of OLE modification */
