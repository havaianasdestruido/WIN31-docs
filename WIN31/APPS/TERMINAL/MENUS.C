/*===========================================================================*/
/*          Copyright (c) 1987 - 1988, Future Soft Engineering, Inc.         */
/*                              Houston, Texas                               */
/*===========================================================================*/

#define  NOGDICAPMASKS     TRUE
#define  NOVIRTUALKEYCODES TRUE
#define  NOICONS	         TRUE
#define  NOKEYSTATES       TRUE
#define  NOSYSCOMMANDS     TRUE
#define  NOATOM	         TRUE
#define  NODRAWTEXT	      TRUE
#define  NOMINMAX	         TRUE
#define  NOOPENFILE	      TRUE
#define  NOSCROLL	         TRUE
#define  NOTEXTMETRIC      TRUE
#define  NOPROFILER	      TRUE
#define  NODEFERWINDOWPOS  TRUE
#define  NOPEN             TRUE
#define  NO_TASK_DEFINES   TRUE
#define  NOLSTRING         TRUE
#define  WIN31

#include <windows.h>
#include <shellapi.h>
#include "dcrc.h"
#include "dynacomm.h"
#include "task.h"
#include "printfil.h"
#include <commdlg.h>
#include <cderr.h>

extern int FAR PASCAL ShellAbout(HWND hWnd, LPSTR szApp, LPSTR szOtherStuff, HICON hIcon);

/*---------------------------------------------------------------------------*/
/* enableMenuList() -                                                  [mbb] */
/*---------------------------------------------------------------------------*/

VOID enableMenuList(hAppMenu, bEnable, miFirst, ...)
HMENU    hAppMenu;
BOOL     bEnable;
WORD     miFirst;
{
   int      ndx;
   WORD     *miList;
   HMENU    hSubMenu;

   for(miList = &miFirst; *miList != NULL; miList++)
   {
      if(*miList & 0x8000)
      {
         *miList &= 0x000F;
         if(childZoomStatus(0x0001, NULL))
            *miList += 1;
         hSubMenu = GetSubMenu(hAppMenu, *miList);
         for(ndx = GetMenuItemCount(hSubMenu)-1; ndx >= 0; ndx -= 1)
            EnableMenuItem(hSubMenu, ndx, (bEnable ? MF_ENABLED : MF_GRAYED) | MF_BYPOSITION);
      }
      else
         EnableMenuItem(hAppMenu, *miList, bEnable ? MF_ENABLED : MF_GRAYED);
   }
}



/*---------------------------------------------------------------------------*/
/* initMenuPopup() -                                                   [mbb] */
/*---------------------------------------------------------------------------*/

VOID initMenuPopup(menuIndex)
WORD  menuIndex;
{
   HMENU    hAppMenu;
   WORD     systemIndex;

   if(childZoomStatus(0x0001, NULL))
      menuIndex -= 1;

   hAppMenu = hMenu;
   systemIndex = menuIndex;
      switch(menuIndex)
      {
      case FILEMENU:
         enableMenuList(hAppMenu, countChildWindows(FALSE), FMCLOSE, FMSAVE, FMSAVEAS, NULL);
         enableMenuList(hAppMenu, TRUE, FMPRINT, FMPRINTSETUP, NULL);
         enableMenuList(hAppMenu, (hPrintFile==NULL), FMPRINTSETUP, FMPRINTSETUP, NULL); /* jtf 3.20 check to see if chanel open */
         break;

      case EDITMENU:
         if(GetTopWindow(hItWnd) == hTermWnd)
         {
            enableMenuList(hAppMenu, TRUE, EMSELECTALL, EMCLEAR, NULL);
            enableMenuList(hAppMenu, (hTE.selStart != hTE.selEnd), EMCOPY, EMCOPYTHENPASTE, EMCOPYSPECIAL, NULL);

            enableMenuList(hAppMenu, IsClipboardFormatAvailable(CF_TEXT), EMPASTE, NULL);

            if (scrapSeq || ((xferFlag != XFRNONE) && (xferFlag != XFRRCV)) ) /* jtf 3.17 disable send if in transfer */
               {
               enableMenuList(hAppMenu, FALSE, EMCOPYTHENPASTE, NULL);
               enableMenuList(hAppMenu, FALSE, EMPASTE, NULL);
               enableMenuList(hAppMenu, FALSE, EMSELECTALL, NULL);
               enableMenuList(hAppMenu, FALSE, EMCOPY, NULL);
               }

            enableMenuList(hAppMenu, (curTopLine >= savTopLine), EMSAVESCREEN, NULL);
         }
         else
            enableMenuList(hAppMenu, FALSE, 0x8000 | systemIndex, NULL);
         break;

      case SETTINGSMENU:
         enableMenuList(hAppMenu, activTerm, SMPHONE, SMEMULATE, SMTERMINAL, SMFUNCTIONKEYS, SMMODEM, NULL);
         enableMenuList(hAppMenu, activTerm && (xferFlag == XFRNONE), SMTEXTXFERS, SMBINXFERS, SMCOMMUNICATIONS, NULL);
         break;

      case PHONEMENU:                        /* mbbx 2.00: network... */
         if((trmParams.comDevRef > ITMNOCOM) && (xferFlag == XFRNONE))  /* mbbx 1.10: carrier... */
         {
            enableMenuList(hAppMenu, TRUE, 0x8000 | systemIndex, NULL);
            enableMenuList(hAppMenu, !mdmOnLine, PMDIAL, NULL);
         }
         else
            enableMenuList(hAppMenu, FALSE, 0x8000 | systemIndex, NULL);
         break;

      case TRANSFERMENU:
                                             /* mbbx 1.10: answerMode... */
         enableMenuList(hAppMenu, (trmParams.comDevRef > ITMNOCOM) && (xferFlag == XFRNONE),    /* mbbx 2.00: network... */
                        TMSENDTEXTFILE, TMRCVTEXTFILE, NULL);
         enableMenuList(hAppMenu, (trmParams.comDevRef > ITMNOCOM) && (xferFlag == XFRNONE) && !answerMode, 
                        TMSENDBINFILE, TMRCVBINFILE, NULL);
         enableMenuList(hAppMenu, activTerm && (xferFlag == XFRNONE), TMVIEWTEXTFILE, NULL);
         enableMenuList(hAppMenu, (xferFlag > XFRNONE) && (xferFlag < XFRBSND) && !xferPaused, TMPAUSE, NULL);
         enableMenuList(hAppMenu, (xferFlag > XFRNONE) && (xferFlag < XFRBSND) && xferPaused, TMRESUME, NULL);
         enableMenuList(hAppMenu, (xferFlag > XFRNONE), TMSTOP, NULL);

         if (scrapSeq) /* jtf gold 045 */
         enableMenuList(hAppMenu, FALSE, TMSENDTEXTFILE, TMVIEWTEXTFILE, NULL); /* jtf 3.27 */


         break;

      case HELPMENU:                         /* mbbx 2.00: CUA... */
         break;
      }
}


/*---------------------------------------------------------------------------*/
/* doEditMenu() - Edit memu commands happen here !                     [scf] */
/*---------------------------------------------------------------------------*/

VOID doEditMenu(theItem)
int  theItem;
{
   LONG     scrapSize;
   HANDLE   hText;
   HANDLE   tmpScrapHandle;
   HDC      theDC,newDC;
   RECT     theClient;
   HANDLE   newHdl;

   if(GetTopWindow(hItWnd) == hTermWnd)
   {
      hText = hTE.hText;

      switch(theItem)
      {
      case EMSELECTALL:
         termSetSelect(0l, (long) (savTopLine + maxScreenLine + 1) * (maxChars + 2));
         activSelect = TRUE; /* jtf 3.30 */
         noSelect = FALSE;    /* rjs bugs 020 */
         break;

      case EMCOPY:
      case EMPASTE:
      case EMCOPYTABLE:
      case EMCOPYTHENPASTE:
         if((theItem == EMCOPY) || (theItem == EMCOPYTABLE) || (theItem == EMCOPYTHENPASTE))
         {
            copiedTable = FALSE;
            scrapSize = hTE.selEnd - hTE.selStart;
            if (scrapSize == 0)
                  break; /* jtf 3.20 do not copy blank selection */
                                             /* the + 3 for possible <cr>,<lf>, NULL */
            if((tEScrapHandle = GlobalAlloc (GMEM_MOVEABLE | GMEM_ZEROINIT, scrapSize + 3)) != NULL)
            {
               blockMove((LPBYTE) GlobalLock(hText) + hTE.selStart, 
                         (LPBYTE) GlobalLock(tEScrapHandle), scrapSize);
               GlobalUnlock(hText);
               GlobalUnlock(tEScrapHandle);

                  stripBlanks(GlobalLock(tEScrapHandle), &scrapSize);
                  GlobalUnlock(tEScrapHandle);

               if((tEScrapHandle = GlobalReAlloc(tEScrapHandle, scrapSize+1, GMEM_MOVEABLE | GMEM_ZEROINIT)) != NULL)
                  if(OpenClipboard(hTermWnd))
                  {
                     EmptyClipboard();
                     SetClipboardData(CF_TEXT, tEScrapHandle);
                     CloseClipboard();
                  }
            }
         }

         if((theItem == EMPASTE) || (theItem == EMCOPYTHENPASTE))
           if (IsClipboardFormatAvailable(CF_TEXT)) /* jtf 3.20 prevent protect violation */
            if(OpenClipboard(hTermWnd))
            {
               if((tmpScrapHandle = GetClipboardData(CF_TEXT)) != NULL)
               {
                  scrapSize = (LONG) lstrlen(GlobalLock(tmpScrapHandle));
                  GlobalUnlock(tmpScrapHandle);
                  if((tEScrapHandle = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, scrapSize+1)) != NULL)
                  {
                     blockMove(GlobalLock(tmpScrapHandle), GlobalLock(tEScrapHandle), scrapSize);
                     GlobalUnlock(tmpScrapHandle);
                     GlobalUnlock(tEScrapHandle);
                  }
               }
               CloseClipboard();
               useScrap = TRUE;
            }
         break;

      case EMCLEAR:
         cursorAdjust();
         clearBuffer();
         break;

      }
   }

}


/*---------------------------------------------------------------------------*/
/* doCommand() -                                                       [mbb] */
/*---------------------------------------------------------------------------*/

VOID doCommand(hWnd, wParam, lParam)
HWND  hWnd;
WORD  wParam;
LONG  lParam;
{
   BYTE     work[STR255];
   BOOL     result;
   LPSTR    lpEOS;
   int 	   rc;
   PRINTDLG PRN;

   offCursor();

   switch(wParam)
   {
   case FMNEW:
      doFileNew();
      break;

   case FMOPEN:
      doFileOpen();
      break;

   case FMCLOSE:
      doFileClose();
      break;

   case FMSAVE:
      doFileSave();
      break;

   case FMSAVEAS:
      doFileSaveAs();
      break;

   case FMPRINTSETUP:
      /* initialize PRINTDLG structure */
      PRN.lStructSize = sizeof(PRINTDLG);
      PRN.hDevMode    = hDevMode;
      PRN.hDevNames   = hDevNames;
      PRN.Flags       = PD_PRINTSETUP;
      PRN.hwndOwner   = hWnd;

      PrintDlg(&PRN);
      rc = CommDlgExtendedError();
      /* Probable cause is low memory. */
      if(rc == CDERR_DIALOGFAILURE || rc == CDERR_INITIALIZATION ||
   	   rc == CDERR_LOADSTRFAILURE || rc == CDERR_LOADRESFAILURE ||
   	   rc == PDERR_LOADDRVFAILURE  || rc == PDERR_GETDEVMODEFAIL)
      {
      	testBox(hWnd,-(MB_ICONHAND|MB_SYSTEMMODAL|MB_OK),STR_ERRCAPTION,NoMemStr);
      }
      else
      {
        hDevMode = PRN.hDevMode;
        hDevNames= PRN.hDevNames;
      }
      break;

   case FMPRINTER:
      PrintFileComm(!prtFlag);
      break;

   case FMTIMER:
      timerToggle(TRUE);
      break;

   case FMEXIT:
      PostMessage(hItWnd, WM_CLOSE, 0, 0L);
      break;

   case EMUNDO:
   case EMSELECTALL:
   case EMCUT:
   case EMCOPY:
   case EMPASTE:
   case EMCLEAR:
   case EMCOPYTHENPASTE:
      doEditMenu(wParam);
      break;

   case SMPHONE:
      doSettings(IDDBPHON, dbPhon);
      break;

   case SMEMULATE:
      doSettings(IDDBEMUL, dbEmul);
      break;

   case SMTERMINAL:
      doSettings(IDDBTERM, dbTerm);
      break;

   case SMFUNCTIONKEYS:
      doSettings(IDDBFKEY, dbFkey);
      break;

   case SMTEXTXFERS:
      doSettings(IDDBTXTX, dbTxtX);
      break;

   case SMBINXFERS:
      doSettings(IDDBBINX, dbBinX);
      break;

   case SMCOMMUNICATIONS:
      doSettings(IDDBCOMM, dbComm);
      break;

   case SMMODEM:                             /* mbbx 1.10: CUA... */
      doSettings(IDDBMODEM, dbModem);
      break;

   case PMDIAL:
      dialPhone();
      break;

   case PMHANGUP:
      hangUpPhone();
      break;

   case TMSENDTEXTFILE:
      *taskState.string = 0;                 /* mbbx 1.01... */
      sndTFile();
      break;

   case TMRCVTEXTFILE:
      *taskState.string = 0;                 /* mbbx 1.01... */
      rcvTFile();
      break;

   case TMVIEWTEXTFILE:
      *taskState.string = 0;                 /* mbbx 1.01... */
      typTFile();
      break;

   case TMSENDBINFILE:
      *taskState.string = 0;                 /* mbbx 1.01... */
      sndBFile();
      break;

   case TMRCVBINFILE:
      *taskState.string = 0;                 /* mbbx 1.01... */
      rcvBFile();
      break;

   case TMPAUSE:                             /* mbbx 2.00: xfer ctrls... */
      xferPauseResume(TRUE, FALSE);
      break;

   case TMRESUME:
      xferPauseResume(FALSE, TRUE);
      break;

   case TMSTOP:
      xferStopBreak(TRUE);
      break;

   case WMFKEYS:
      showHidedbmyControls(!fKeysShown, TRUE);  /* mbbx 2.00: bArrange... */
      break;

   case HMCOMMANDS:
   case HMPROCEDURES:
   case HMKEYBOARD:
      LoadString(hInst, STR_HELPFILE, (LPSTR) work, STR255-1);
      result = WinHelp(hTermWnd, (LPSTR) work, (WORD) HELP_CONTEXT, (DWORD) wParam);
      if(!result)
         testBox(hTermWnd,-(MB_ICONHAND|MB_SYSTEMMODAL|MB_OK),STR_ERRCAPTION,NoMemStr);
      break;

   case HMINDEX:                             /* mbbx 2.00: CUA... */
      LoadString(hInst, STR_HELPFILE, (LPSTR) work, STR255-1);
      result = WinHelp(hTermWnd,(LPSTR) work, (WORD) HELP_INDEX,0L);
      if(!result)
         testBox(hTermWnd,-(MB_ICONHAND|MB_SYSTEMMODAL|MB_OK),STR_ERRCAPTION,NoMemStr);
      break;

   case HMHELP:
      result = WinHelp(hTermWnd,(LPSTR) NULL,(WORD) HELP_HELPONHELP,0L);
	   if(!result)
         testBox(hTermWnd,-(MB_ICONHAND|MB_SYSTEMMODAL|MB_OK),STR_ERRCAPTION,NoMemStr);
      break;

   case HMSEARCH:
      if(!WinHelp(hTermWnd, (LPSTR) "TERMINAL.HLP", (WORD) HELP_PARTIALKEY, (LPSTR)""))
         testBox(hTermWnd,-(MB_ICONHAND|MB_SYSTEMMODAL|MB_OK),STR_ERRCAPTION,NoMemStr);
      break;

   case HMABOUT:
   {  
      char szExtraInfo[100];
      LoadString(hInst, STR_EXTRAINFO, szExtraInfo, 100);

      ShellAbout(hTermWnd, szAppName, szExtraInfo,
                 LoadIcon(hInst, MAKEINTRESOURCE(ICO_DYNACOMM)));
      break;
    }

   default:
      switch(wParam & 0xF000)
      {
      case 0xF000:
         SendMessage(GetTopWindow(hItWnd), WM_SYSCOMMAND, wParam, lParam);
         break;
      }
      break;
   }

   UpdateWindow(hItWnd);
   onCursor();
}


