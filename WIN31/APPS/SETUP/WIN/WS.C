/***************************************************************************
   
   ws.c  - Windows Setup


   History:

    03/09/89 toddla     Created


***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "wash.h"
#include "sbutton.h"
#include "frogman.h"

extern BOOL bBuildGroups;
LONG PRIVATE wsCommand (HWND, unsigned, WORD, LONG);
void PRIVATE CloseSetup(HWND, DWORD);

extern BOOL PUBLIC AppInit(HANDLE, HANDLE, LPCSTR, int, DWORD*);

#define WEC_RESTART 0x42

#ifdef DEBUG
BOOL  PRIVATE TileBitmap(HDC hdc, HBITMAP hbm, int xO, int yO);

BOOL fDebug = FALSE;
BOOL fOnlyMungeBootFiles = FALSE;
#endif

extern   BOOL gbConfigSysUpdated;
extern   BOOL gbAutoBatUpdated;

DWORD    rgbWashT  = RGB(0,0,255);
DWORD    rgbWashB  = RGB(0,0,0);
WORD     wBackDrop = MENU_WASH;
HPALETTE hpalWash  = NULL;
char     gpszLoadBuf[MAX_RES];    // Used only in wsLoadsz() function for NULL case.

/***************************************************************************

WinMain
-------

DESCRIPTION:

    The main procedure for the App.  After initializing, it just goes
    into a message-processing loop until it gets a WM_QUIT message
    (meaning the app was closed).

Arguments:
    hInstance       instance handle of this instance of the app
    hPrevInstance   instance handle of previous instance, NULL if first
    lpszCmdLine     ->null-terminated command line
    cmdShow         specifies how the window is initially displayed

Returns:
    The exit code as specified in the WM_QUIT message.



HISTORY:

   Modified by:      Date:       Comment:

   Todd Laney                    Created
   PAK               12/28/90    Added User Verification / Copy Disincentive

***************************************************************************/
int PASCAL WinMain(HANDLE hInstance, HANDLE hPrevInstance,
                   LPCSTR szCmdLine, int sw)
{
   MSG      msg;
   FARPROC  fp;
   char     szUserName[MAX_NAME_LENGTH] = "";
   char     szOrgName[MAX_NAME_LENGTH] = "";
   unsigned uRetVal;
   unsigned uMungeDll = 0;
   DWORD    dwAutoInstallFlag = 0x00000000;
   WORD     wResult;
#ifdef JANUS
   char     szCurrentDir[MAXPATHLEN];
#endif


   if (!AppInit(hInstance, hPrevInstance, szCmdLine, sw, &dwAutoInstallFlag))
      goto DONE;

   if (fFirstTime)
      {
#ifdef DEBUG
      if (! fOnlyMungeBootFiles)
      {
#endif
      if (!bIsNetSetup)
         { // perform User verification before doing anything else
         EnableHelp(FALSE);
         EnableExit(FALSE);
         uRetVal = UserVerification(szUserName, szOrgName, dwAutoInstallFlag);
         if (uRetVal == INI_FAILURE_EXIT ||
             uRetVal == CONSCIENTIOUS_EXIT ||
             uRetVal == NORMAL_EXIT
            )
            {
            return AppQuit();
            }
         else if (uRetVal == IS_ORIGINAL_INI || uRetVal == PREV_USE_INI_FILE)
            uMungeDll = ADD_USER_NAME | ADD_ORG_NAME;

         else if (uRetVal == NOT_FLOPPY_INSTALL)
            uMungeDll = ADD_USER_NAME;

         else // setup.ini is corrupted or missing
              // or this is a batch install not from a floppy drive
            uMungeDll = 0;
         EnableHelp(TRUE);
         EnableExit(TRUE);
         }

#ifdef DEBUG
      }
#endif

      if (wsInstallWindows(uMungeDll, szUserName, szOrgName,
                           dwAutoInstallFlag))
         {
         EnableExit(FALSE);

         /*
          * We run tutorial here in following conditions:
          * - It is not upgrade but fresh install
          * - Install mode is not auto or auto with tutorial request
          * - Vertical resolution of the screen is larger than 400
          * - User OKed running tutorial
          */

         if ( !gbWin3to31 &&
            ( GetSystemMetrics(SM_CYSCREEN) >= 400 ) &&
            ( gInstallMode != AUTO ||
             ( gInstallMode == AUTO && (dwAutoInstallFlag & AIF_EXEC_TUTORIAL)) ) )

              /* Ask if user wants to run tutorial
               */
            if ( fDialog(DLG_TUTOR, hwndWS, wsRunTutorialDlg) == ID_OK )
            {
               wResult = wsExecWorker("data.tutor", 0);
               UpdateWindow(hwndWS);
            }


#ifdef DEBUG
         if (fDontCopy)
            return(TRUE);
#endif

#ifdef JANUS
			DosCwd(szCurrentDir);	/* Save current dir. */

			DosChDir(szDiskPath);
			wResult = wsExecWorker("dosdata.doswsetup", 0);
	      DosChDir(szCurrentDir);	/* Restore previous dir. */

			UpdateWindow(hwndWS);		//BUGBUG: Required?
#endif

         CloseSetup(hwndWS, dwAutoInstallFlag);
         }
      }
   else
      {
      if (*gszExeFile)
         wsInstallApps(hwndWS, gszExeFile, 0);
      else if (bBuildGroups)
         wsProgman(wsLoadSz(IDS_PROGMAN_GROUP,NULL,0),FALSE,REPLACE_ALL);
      else
         {
         fp = MakeProcInstance((FARPROC)wsMaintainDlg, hInstance);
         if (!fp)
            goto DONE;

         hwndDlg = CreateDialogParam(hInstance, MAKEINTRESOURCE(DLG_MAINTAIN),
            NULL, fp, sw);

         if (!hwndDlg)
            goto DONE;

         /* Set global handle of setup main windows               */
         hwndWS = hwndDlg;

         ShowWindow(hwndDlg, sw);

         while (GetMessage(&msg, NULL, 0, 0))
            {
            if ( msg.message == WM_KEYDOWN && msg.wParam == VK_F1 )
               PostMessage(hwndDlg, WM_COMMAND, MENU_HELPINDEX, 0L);
            else
               {
               if (!(IsDialogMessage(hwndDlg, &msg)))
                  {
                  TranslateMessage(&msg);
                  DispatchMessage(&msg);
                  }
               }
            }

         FreeProcInstance(fp);
         }
      }
DONE:

   return AppQuit();
}

/*----------------------------------------------------------------------------*\
|   wsYield()                                                                  |
|                                                                              |
|   Description:                                                               |
|       Handle any messages in our queue, return when the queue is empty.      |
|                                                                              |
|   Returns:                                                                   |
|       FALSE if a WM_QUIT message was encountered, TRUE otherwise             |
|
|
|  PAK               6/20/91     Added hwnd parameter to allow call to
|                                IsDialogMessage in order to process
|                                key messages such as 'Enter', 'Esc', et al.,
|                                when such processing is required.  E.g.,
|                                when the Progress Dialog has a Cancel
|                                Button.
|
\*----------------------------------------------------------------------------*/
BOOL PUBLIC wsYield(HWND hwnd)
{
   MSG     msg;

   while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
      if (fFirstTime) {
         if ( msg.message == WM_KEYDOWN && msg.wParam == VK_F3 )
            PostMessage(hwndWS,WM_COMMAND,ID_EXITSETUP,(LONG)hwnd);
      }
      if ( !hwnd || !IsDialogMessage(hwnd, &msg) ) {
         TranslateMessage(&msg);
         DispatchMessage(&msg);
      }
   }
   return TRUE;
}

void PRIVATE CloseSetup(HWND hwnd, DWORD dwAIFlag)
{
   /* should maybe check if reboot is neccessary before allowing reboot */
   if (dwAIFlag & AIF_REBOOT)
   {
      if (bIsNetSetup)
         /* Should maybe put Message Box here saying why we aren't
            rebooting.
            */
         ExitWindows(0L, 0);
      else
         ExitWindows(MAKELONG(EW_REBOOTSYSTEM, 0), 0);
   }
   else if (dwAIFlag & AIF_RESTART)
      ExitWindows((LONG)WEC_RESTART, 0);
   else if (dwAIFlag & AIF_EXIT_TO_DOS)
      ExitWindows(0L, 0);
   else
   {
      /* Did we make changes to CONFIG.SYS? */
      if ( gbConfigSysUpdated )
      {
         if ( bIsNetSetup )
            fDialog(DLG_EXITONLYNET, hwnd, wsExitDlg);
         else
            fDialog(DLG_EXITREBOOT, hwnd, wsExitDlg);
      }
      /* If not, did we want to make changes to CONFIG.SYS but were
         prevented somehow? */
      else if ( IsConfigDirty() )
      {
         fDialog(DLG_EXITONLY, hwnd, wsExitDlg);
      }
      /* If not, did we make changes to AUTOEXEC.BAT? */
      else if ( gbAutoBatUpdated )
      {
         if ( bIsNetSetup )
            fDialog(DLG_EXITRESTARTNET, hwnd, wsExitDlg);
         else
            fDialog(DLG_EXITREBOOTRESTART, hwnd, wsExitDlg);
      }
      /* If not, we either wanted to make changes to AUTOEXEC.BAT and didn't
         or there were no proposed changes to either boot file. */
      else
         fDialog(DLG_EXITRESTART, hwnd, wsExitDlg);
   }
}


/*----------------------------------------------------------------------------*\
|   DeskWndProc( hWnd, uiMessage, wParam, lParam )                |
|                                                                              |
|   Description:                                                               |
|   The window proc for the app's desktop area                             |
|                                  |
|   Returns:                                                                   |
|       0 if processed, nonzero if ignored                                     |
|                                                                              |
\*----------------------------------------------------------------------------*/
long FAR PASCAL DeskWndProc(HWND hwnd, unsigned msg, WORD wParam, long lParam)
{
    PAINTSTRUCT ps;
    RECT   rc;
    HBITMAP   hbm,hbmT;
    BITMAP   bm;
    int    x,y;
    HDC         hdcBits;
    HANDLE   hOld;
    long        patGray[4];
    HBITMAP     hbmGray;
    static HBRUSH hbrGray;
    int i;

#ifdef DEBUG
    HMENU       hmenu;
    DWORD       rgb;
#endif

    static      HBITMAP hbmSetup = NULL;
#ifdef DEBUG
    static      HBITMAP hbmTile = NULL;
    static      HMENU   hmenuDesk = NULL;
#endif

    #define DX  (dyChar/4)
    #define DY  (dyChar/4)

    #define PSDPxax  0x00B8074AL
    #define DSPDxax  0x00E20746L
    #define PSDPxox  0x002E064AL
    #define DSPDxoxn 0x008B0666L
    #define DPSoa    0x00A803A9L
    #define DPa      0x00A000C9L

    switch (msg)
      {
//      case CP_PRINTERHELP:
//         DPRINTF(("control help # %d\n", wParam))
//         wsHelp(HLP_PRINT + wParam);
//         break;

      case WM_CREATE:
         hbmSetup = LoadBitmap(hInstWS,MAKEINTATOM(ID_LOGO));
         hpalWash = CreateWashPalette(rgbWashT,rgbWashB,128);

         /* initialize the brushes */

         for (i=0; i < 4; i++)
            patGray[i] = 0xAAAA5555L;   //  0x11114444L; // lighter gray

         hbmGray = CreateBitmap(8, 8, 1, 1, (LPSTR)patGray);
         hbrGray = CreatePatternBrush(hbmGray);
         DeleteObject(hbmGray);

         WinAssert(hbmSetup);

#if DEBUG
         hbmTile  = LoadBitmap(hInstWS,MAKEINTATOM(ID_TILE));
         WinAssert(hbmTile);

         hmenu = LoadMenu(hInstWS,MAKEINTATOM(ID_MENU));
         WinAssert(hmenu);
         hmenuDesk = GetSubMenu(hmenu, 0);
         WinAssert(hmenuDesk);
#endif
         return 0L;

      case WM_COMMAND:
         return wsCommand(hwnd, msg, wParam, lParam);

      case WM_CTLCOLOR:
         return (LONG)GetStockObject(BLACK_BRUSH);

#ifdef DEBUG
      case WM_INITMENU:
         CheckMenuItem(wParam,MENU_DEBUG,fDebug ? MF_CHECKED : MF_UNCHECKED);
         CheckMenuItem(wParam,MENU_FIRSTTIME,fFirstTime ?
                                          MF_CHECKED : MF_UNCHECKED);
         CheckMenuItem(wParam,MENU_DONTCOPY,  fDontCopy  ?
                                          MF_CHECKED : MF_UNCHECKED);
         CheckMenuItem(wParam,MENU_386, bIs386  ? MF_CHECKED : MF_UNCHECKED);
         CheckMenuItem(wParam,MENU_NET, bIsNetSetup  ?
                                          MF_CHECKED : MF_UNCHECKED);
         CheckMenuItem(wParam,MENU_WASH,  wBackDrop == MENU_WASH  ?
                                          MF_CHECKED : MF_UNCHECKED);
         CheckMenuItem(wParam,MENU_TILED, wBackDrop == MENU_TILED ?
                                          MF_CHECKED : MF_UNCHECKED);
         CheckMenuItem(wParam,MENU_SOLID, wBackDrop == MENU_SOLID ?
                                          MF_CHECKED : MF_UNCHECKED);
         break;
#endif

      case WM_CLOSE:
         return 0L;

      case WM_DESTROY:
         if (hbmSetup)
            DeleteObject(hbmSetup);
         if (hbrGray)
            DeleteObject(hbrGray);

         hbmSetup = NULL;

#if DEBUG
         if (hbmTile)
            DeleteObject(hbmTile);
         hbmTile = NULL;
#endif

         PostQuitMessage(0);
         return 0L;

      case WM_ERASEBKGND:
         return 0L;

#ifdef DEBUG
      case WM_LBUTTONDOWN:
         ClientToScreen(hwnd, (LPPOINT)&lParam);
         TrackPopupMenu(hmenuDesk, 0, LOWORD(lParam), HIWORD(lParam),
                                                         0, hwnd, NULL);
         break;
#endif

      case WM_MOUSEACTIVATE:
         return MA_NOACTIVATE;

      case WM_PAINT:
         ps.hdc = wParam;
         if (wParam == NULL)
            BeginPaint(hwnd,&ps);

         GetClientRect(hwnd,&rc);

#ifdef DEBUG
         switch (wBackDrop)
            {
            case MENU_TILED:
               TileBitmap(ps.hdc,hbmTile,-5,-5);
               break;

            case MENU_SOLID:
               rgb = SetBkColor(ps.hdc,rgbWashT);
               ExtTextOut(ps.hdc,0,0,ETO_OPAQUE,&rc,NULL,0,NULL);
               SetBkColor(ps.hdc,rgb);
               break;

            case MENU_WASH:
#endif
               hOld = NULL;

               if (hpalWash)
                  {
                  hOld = SelectPalette(ps.hdc, hpalWash, FALSE);
                  RealizePalette(ps.hdc);
                  }
               rgbWash (ps.hdc, &rc, 0, FX_TOP, rgbWashT, rgbWashB);

               if (hOld)
                  SelectPalette(ps.hdc, hOld, FALSE);

#ifdef DEBUG
               break;
            }
#endif

         if (hbm = hbmSetup) {

            GetObject(hbm,sizeof(bm),(LPSTR)&bm);

            hdcBits = CreateCompatibleDC(ps.hdc);
            hbmT = SelectObject(hdcBits,hbm);

            x = (rc.right  - bm.bmWidth) / 2;
            y = (rc.bottom - bm.bmHeight) / 2;

            x = DX * 2;
            y = DY * 2;

            SelectObject(ps.hdc,hbrGray);
            BitBlt(ps.hdc,x,y,bm.bmWidth,bm.bmHeight,hdcBits,0,0,DPSoa);

            x -= DX;
            y -= DY;
            BitBlt(ps.hdc,x,y,bm.bmWidth,bm.bmHeight,hdcBits,0,0,MERGEPAINT);

            SelectObject(hdcBits,hbmT);
            DeleteDC(hdcBits);
            }

         if (wParam == NULL)
            EndPaint(hwnd,&ps);

         return 0L;
      }
   return DefWindowProc(hwnd,msg,wParam,lParam);
}

#ifdef DEBUG

/*----------------------------------------------------------------------------*\
|   TileBitmap(hdc,hbm,x,y)                                                    |
|                                                                              |
|   Description:                                                               |
|       "tiles" bitmap all over the visible surface of hdc.  Tileing will      |
|       have a origin of (x,y)                                                 |
|                                  |
|   Returns:                                                                   |
|       TRUE if successfull, FALSE otherwise                                   |
|                                                                              |
\*----------------------------------------------------------------------------*/
BOOL PRIVATE TileBitmap(HDC hdc, HBITMAP hbm, int xO, int yO)
{
   RECT      rc;
   BITMAP    bm;
   HBITMAP   hbmT;
   int       x, y;
   HDC       hdcBits;

   GetClipBox(hdc, &rc);
   GetObject(hbm, sizeof(BITMAP), (LPSTR)&bm);

   hdcBits = CreateCompatibleDC(hdc);
   WinAssert(hdcBits);

   while (xO + bm.bmWidth < rc.left)
      xO += bm.bmWidth;

   while (yO + bm.bmHeight < rc.top)
      yO += bm.bmHeight;

   while (xO > rc.left)
      xO -= bm.bmWidth;

   while (yO > rc.top)
      yO -= bm.bmHeight;

   if (hbmT = SelectObject(hdcBits, hbm))
      {
      for (y = yO; y < rc.bottom; y += bm.bmHeight)
         for (x = xO; x < rc.right; x += bm.bmWidth)
            BitBlt(hdc,
                   x, y,
                   bm.bmWidth, bm.bmHeight,
                   hdcBits,
                   0, 0,
                   SRCCOPY );

      SelectObject(hdcBits, hbmT);
      }
   DeleteDC(hdcBits);
   return hbmT != NULL;
}
#endif



/***************************************************************************
 *
 *
 * note:
 *   this uses a TASKMODAL dialog so no parent is needed.
 *
 * returns:
 *   TRUE   user wants to exit
 *   FALSE   doesn't want to exit
 *
 ***************************************************************************/

BOOL PUBLIC QueryExit(HWND hwnd)
{
   char buf[MAXSTR];
   BOOL res;
   HWND lHwnd;

   // user press exit (implies aborted setup)
   //
   // first time setup, user is told that windows is not
   // setup and given choice to continue

   EnableExit(FALSE);

   if ( hwnd )
      lHwnd = hwnd;
   else
      lHwnd = hwndWS;

   res = MessageBox(lHwnd, 
            wsLoadSz(fFirstTime ? IDS_EXITNOTSETUP : IDS_EXITASKEXIT, NULL, 0),
            wsLoadSz(IDS_EXITCAP, buf, sizeof(buf)), fFirstTime ?
            (MB_YESNO | MB_ICONEXCLAMATION | MB_DEFBUTTON2 | MB_SYSTEMMODAL) :
            (MB_YESNO | MB_DEFBUTTON2 | MB_SYSTEMMODAL)) == IDYES;

   EnableExit(TRUE);

   return res;
}


/*----------------------------------------------------------------------------*\
|   wsCommand()                                                                |
|                                                                              |
|   Description:                                                               |
|       Handles all WM_COMMAND messages to the main WinSetup Desktop window    |
|                                  |
|   Returns:                                                                   |
|       0 if processed, nonzero if ignored                                     |
|                                                                              |
\*----------------------------------------------------------------------------*/
LONG PRIVATE wsCommand(HWND hwnd, unsigned msg, WORD wParam, LONG lParam)
{
   switch(wParam)
      {
      case MENU_ABOUT:
         fDialog(DLG_ABOUT,hwnd,AppAbout);
         break;

#ifdef DEBUG
      case MENU_WASH:
      case MENU_TILED:
      case MENU_SOLID:
         wBackDrop = wParam;
         InvalidateRect(hwnd,NULL,TRUE);
         break;

      case MENU_386:
         bIs386 = !bIs386;
         break;

      case MENU_NET:
         bIsNetSetup = !bIsNetSetup;
         break;

      case MENU_FIRSTTIME:
         fFirstTime = !fFirstTime;
         break;

      case MENU_DONTCOPY:
         fDontCopy = !fDontCopy;
         break;

      case MENU_DEBUG:
         if (fDebug = !fDebug)
            {
            DPRINTF(("DEBUG is ON\n"))
            DPRINTF(("szSetupPath = %s\n",szSetupPath))
            DPRINTF(("szDiskPath  = %s\n",szDiskPath))
            }
         break;

      case MENU_EXIT:
         PostMessage(hwnd,WM_CLOSE,0,0L);
         break;
#endif

      case ID_EXITSETUP:
         if (!QueryExit(LOWORD(lParam)))
            return 0L;

         // exit now, don't wait for any processing (like copying
         // a bunch of files) to finish.

         // this also does not free any objects we have alloced like
         // bitmaps and such!  very bogus if run "setup -f"

         DestroyWindow(hwndWS);

         if ( fFirstTime )
            ExitWindows(0L,0);
         else
            DosExit(-1);
         break;

//      case ID_HELP:
//         wsHelpMeSpock(hwnd);
//         break;
    }
    return 0L;
}


/*----------------------------------------------------------------------------*\
|   wsLoadSz()                                                                 |
|                                                                              |
|   Description:                                                               |
|       Load a string from our resource file                                   |
|                                  |
|       ids     Id of string to load                                           |
|       pch     buffer to place string, if NULL string will be placed in a     |
|               global buf                                                     |
|                                  |
|   Returns:                                                                   |
|       near pointer to loaded string                                          |
|                                                                              |
\*----------------------------------------------------------------------------*/
PSTR PUBLIC wsLoadSz(int ids, PSTR pch, int iBufLen)
{
   if (pch == NULL)
      {
      pch = gpszLoadBuf;
      LoadString(hInstWS,ids,pch,MAX_RES);
      }
   else
      LoadString(hInstWS,ids,pch,iBufLen);

   return pch;
}

#ifdef DEBUG
/* FAR _Assert(char*,int);
 *
 * Called as a result of an assertion failure. Will print out an error
 * dialog containing the file and line number of where the assertion failure
 * occured.
 *
 * ENTRY: Only from an assertion failure.
 * EXIT : Fatal Error (exit to dos).
 *
 */
int FAR _Assert(PSTR szFile, int iLine)
{
   int     id;
   char    buf[128];

   fsprintf(buf,"%s : %d",szFile,iLine);
   id = MessageBox(NULL,buf,"WinAssert",MB_ABORTRETRYIGNORE|
                           MB_ICONEXCLAMATION|MB_DEFBUTTON3|MB_SYSTEMMODAL);
   switch (id)
      {
      case IDABORT:
         DosExit(-1);  /* Kill the application, right now! */
      case IDIGNORE:
         break;
      }
   return 0;
}
#endif


// put this in the _TEXT segment for the stupid C runtimes

LONG PUBLIC ldiv(LONG dw, LONG divisor)
{
   return (dw / divisor);
}

