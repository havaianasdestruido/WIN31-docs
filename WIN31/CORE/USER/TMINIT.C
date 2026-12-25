/****************************************************************************/
/*									    */
/*  TMINIT.C -								    */
/*									    */
/*	Task Initialization Routines.					    */
/*									    */
/****************************************************************************/

#include "user.h"

#ifdef DBCS_WIFE
void FAR PASCAL LW_LoadWIFE();
#endif

#ifdef DBCS_IME
void FAR PASCAL LW_LoadFirstIME();
#endif

void FAR PASCAL LW_InitNetInfo(void);
void FAR PASCAL LoadDrivers(void);
void FAR PASCAL WNetRestoreConnection(HWND,LPSTR);
WORD FAR PASCAL IdleTimer(HWND hwnd, WORD msg, WORD id, DWORD lParam);

void FAR AutoLoadTSRApps(void);

/*--------------------------------------------------------------------------*/
/*									    */
/*  InitApp() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Changed this routine to set the signal proc only after the queue has
 * been successfully allocated.	 This is so that task rundown (which calls
 * the signal proc) doesn't croak on the DeleteQueue if it couldn't alloc
 * one.
 *
 * Changed the error path to lock the caller's data segment back down.
 */

BOOL CALLBACK InitApp(hInstance)

register HANDLE hInstance;

{
  LPQ		lpq;
  char static CODESEG szInitTsr[] = "TSRQuery";
  char static CODESEG szSetupWin[]= "SETUPWIN";

  static BOOL fFirstApp = TRUE;

  if (fFirstApp)
    {
      /* Set tasks's queue to the one used during initialization */
      SetTaskQueue(NULL, hwndDesktop->hq);
/*      SetTaskQueue(NULL, CreateQueue(defQueueSize));*/
      *(((HANDLE FAR *)&lpq) + 0) = 0;
      *(((HANDLE FAR *)&lpq) + 1) = hwndDesktop->hq;

      lpq->hTask = GetCurrentTask();

      /* Reinitialize the exe version, since it didn't get set up
       * when we created the queue in LoadWindows().
       */
      lpq->wVersion = GetExeVersion();
    }

  if (!fFirstApp && CreateQueue(defQueueSize) == NULL)
      return(FALSE);

  /* Set the signal proc and handlers AFTER the queue has been created. */
  SetTaskSignalProc(NULL, (FARPROC)SignalProc);

  /* For Ver 3.00 and above the load handlers are different */
  if (GetAppVer() >= VER)
    {
      SetResourceHandler(hInstance, RT_CURSOR, LoadDIBCursorHandler);
      SetResourceHandler(hInstance, RT_ICON,   LoadDIBIconHandler);
    }
  else
    {
      SetResourceHandler(hInstance, RT_CURSOR, LoadCursorIconHandler);
      SetResourceHandler(hInstance, RT_ICON,   LoadCursorIconHandler);
    }

  /* Set the divide by zero interrupt routine. 
   */
  SetDivZero();

  if (fFirstApp)
    {
      char  szWindows[20];
      BOOL  fSetup = FALSE;

      /* turn flag off first... net driver may try to load an app
       */
      fFirstApp = FALSE;
      SetSystemTimer(hwndSwitch, -3, 10000, IdleTimer);
      LoadDrivers();
      LW_InitNetInfo();

      LoadString(hInstanceWin, STR_WINDOWS, szWindows, sizeof(szWindows));
      fSetup = GetProfileInt(szWindows, szSetupWin, 0);

      if (!fSetup) 
        {
          /* Don't do if setup is going to be running */
          WNetRestoreConnection(NULL,(LPSTR)1L);

          UserDiagOutput(UDO_INIT, szInitTsr);
          AutoLoadTSRApps();
          UserDiagOutput(UDO_INITDONE, szInitTsr);
        }
      else
          /* Pass null to remove the entry from Win.ini */
          WriteProfileString(szWindows, szSetupWin, (LPCSTR)NULL);

      /*
      ** Restore to normal cursor from hourglass we initially had
      ** when loading windows. 
      */
      SetCursor(hCursNormal);

#ifdef DBCS_WIFE
      /* load Kanji font driver manager */
      LW_LoadWIFE();
#endif

#ifdef DBCS_IME
      /* load DBCS input method manager */
      LW_LoadFirstIME();
#endif
    }

  return(TRUE);
}
