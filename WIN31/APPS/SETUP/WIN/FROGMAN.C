/***************************************************************************

MODULE: Frogman.c


   Copyright (C) Microsoft, 1991

HISTORY:

   Modified by:      Date:       Comment:


***************************************************************************/
#include "winenv.h"
#include "sulib.h"
#include "ws.h"
#include "frogman.h"
#include <dde.h>

#ifdef DEBUG
extern BOOL fDebug;
#endif

char szCreateCmd[] = "[creategroup(%s)]";

typedef DDEDATA FAR *LPDDEDATA;

HWND  hwndDDE           = NULL;
HWND  hwndPM            = NULL;     // global handle of progman window
char  szProgman[]       = "PROGMAN";
BOOL  fInitiate         = FALSE;
BOOL  fAck              = FALSE;
BOOL  bDDETerminateAck  = FALSE;

BOOL PRIVATE ddeInitiate(LPSTR, LPSTR);
BOOL PRIVATE ddeExec(HWND, LPSTR);
BOOL PRIVATE ddeWait(HWND);
BOOL PRIVATE ddeSendInitiate(ATOM, ATOM);

long EXPORT ddeWndProc(HWND hwnd, unsigned uiMessage, WORD wParam, long lParam);

/*----------------------------------------------------------------------------*\
|   ddeInit (hInst, hPrev)                         |
|                                                                              |
|   Description:                                                               |
|       This is called when the application is first loaded into               |
|       memory.  It performs all initialization that doesn't need to be done   |
|       once per instance.                                                     |
|                                                                              |
|   Arguments:                                                                 |
|   hPrev   instance handle of previous instance                |
|   hInst   instance handle of current instance                |
|                                                                              |
|   Returns:                                                                   |
|       TRUE if successful, FALSE if not                                       |
|                                                                              |
\*----------------------------------------------------------------------------*/
BOOL PUBLIC ddeInit(HANDLE hInst, HANDLE hPrev)
{
    WNDCLASS rClass;
    if (!hPrev) {
       rClass.hCursor        = NULL;
       rClass.hIcon        = NULL;
       rClass.lpszMenuName   = NULL;
       rClass.lpszClassName  = "ddeClass";
       rClass.hbrBackground  = NULL;
       rClass.hInstance      = hInst;
       rClass.style        = 0;
       rClass.lpfnWndProc    = ddeWndProc;
       rClass.cbClsExtra     = 0;
       rClass.cbWndExtra     = 0;

       RegisterClass(&rClass);
    }
    /*
     * Create a window to handle our DDE mesage trafic
     */
    hwndDDE = CreateWindow("ddeClass", NULL, 0L, 0, 0, 0, 0,
            (HWND)NULL,         /* no parent */
            (HMENU)NULL,       /* use class menu */
            (HANDLE)hInst,     /* handle to window instance */
            (LPSTR)NULL         /* no params to pass on */
           );
    return (BOOL)hwndDDE;
}

/* void PUBLIC ddeFinished(void);
 *
 * Function frees all global memory objects associated with progman dde.
 *
 * ENTRY: None.
 *
 * EXIT: None.
 *
 */
void PUBLIC ddeFinished(void)
{
   if ( hwndDDE )
      DestroyWindow(hwndDDE);
}

/*----------------------------------------------------------------------------*\
|   ddeWndProc( hWnd, uiMessage, wParam, lParam )                |
|                                                                              |
|   Description:                                                               |
|                                                                              |
|   Arguments:                                                                 |
|       hWnd            window handle for the parent window                    |
|       uiMessage       message number                                         |
|       wParam          message-dependent                                      |
|       lParam          message-dependent                                      |
|                                                                              |
|   Returns:                                                                   |
|       0 if processed, nonzero if ignored                                     |
|                                                                              |
\*----------------------------------------------------------------------------*/
long EXPORT ddeWndProc(HWND hwnd, unsigned uiMessage, WORD wParam, long lParam )
{
   HANDLE      hData;
   LPDDEDATA   lpData;
   BOOL        bRelease;
   ATOM        atomItem;

   switch (uiMessage)
      {
      case WM_DDE_TERMINATE:
         /* Progman will be doing a SendMessage to acknowledge
            WM_DDE_TERMINATE, therefore a PeekMessage loop will not trap
            this message as it is sent directly to this procedure.  We need
            to set a global variable here that we will test in the ddeWait
            procedure.
            */
         bDDETerminateAck = TRUE;
         return 0L;

      case WM_DDE_ACK:
         if (fInitiate)
            {
            hwndPM = wParam;
            GlobalDeleteAtom(LOWORD(lParam));
            }
         else
            fAck = (LOWORD(lParam) & 0x8000);
      
         GlobalDeleteAtom(HIWORD(lParam));
         return 0L;

      case WM_DDE_DATA:
         {
         char  szApps[15];
         char  FAR *pszTemp;
         char  FAR *pszGrpName;
         char  c;
         int   i, j, iNumCharsInName;

         hData = LOWORD(lParam);
         atomItem = HIWORD(lParam);

         if (!(lpData = (LPDDEDATA)GlobalLock(hData)))
            {
            PostMessage(hwndPM, WM_DDE_ACK, hwndDDE,
                        MAKELONG(0,atomItem));
            return 0L;
            }

         if (lpData->cfFormat != CF_TEXT)
            {
            PostMessage(hwndPM, WM_DDE_ACK, hwndDDE,
                        MAKELONG(0,atomItem));
            }
         else
            { // Copy DATA
            pszTemp = lpData->Value;

            gwNumGroups = 0;
            while (c = *pszTemp++)
               {
               if (c == '\x0d')
                  gwNumGroups++;
               }

            gppszGroupNames = (char**)LocalAlloc(LPTR,
                                             gwNumGroups * sizeof(char *));
            if (!gppszGroupNames)
               gbDDEAllocFailed = TRUE;
            else
               {
               pszTemp = lpData->Value;
               for ( i = 0; i < (int)gwNumGroups; i++, pszTemp++)
                  {
                  iNumCharsInName = 0;
                  pszGrpName = pszTemp;

                  while (*pszTemp++ != '\x0d')
                  iNumCharsInName++;

                  wsLoadSz(IDS_APPLICATIONS, szApps, sizeof(szApps));

                  for (j = 0; j < iNumCharsInName; j++)
                     {
                     if (pszGrpName[j] != szApps[j])
                        break;
                     }

                  if (j == iNumCharsInName && pszGrpName[j] == '\x0d')
                     {
                     gwNumGroups--;
                     i--;
                     continue;
                     }

                  gppszGroupNames[i] = (char *)LocalAlloc(LPTR,
                                       (iNumCharsInName * sizeof(char)) + 1);
                  if (!gppszGroupNames[i])
                     {
                     gbDDEAllocFailed = TRUE;
                     break;
                     }

                  for (j = 0; j < iNumCharsInName; j++)
                     gppszGroupNames[i][j] = pszGrpName[j];
                  gppszGroupNames[i][iNumCharsInName] = '\0';
                  }
               }

            if (lpData->fAckReq)
               PostMessage(hwndPM, WM_DDE_ACK, hwndDDE,
                           MAKELONG(0x8000,atomItem));
            }

         bRelease = lpData->fRelease;
         GlobalUnlock(hData);
         if (bRelease)
            GlobalFree(hData);

         return 0L;
         }
      }
   return DefWindowProc(hwnd,uiMessage,wParam,lParam);
}

BOOL PRIVATE ddeSendInitiate(ATOM aApp, ATOM aTopic)
{
    fInitiate = TRUE;
    SendMessage((HWND)-1, WM_DDE_INITIATE, hwndDDE, MAKELONG(aApp, aTopic));
    fInitiate = FALSE;
    return (hwndPM);
}

BOOL PRIVATE ddeInitiate(LPSTR szApp, LPSTR szTopic)
{
   ATOM   aApp;
   ATOM   aTopic;
   BOOL   bRetVal = TRUE;

   aApp    = GlobalAddAtom(szApp);
   aTopic  = GlobalAddAtom(szTopic);

   /* Try to start a DDE conversation with Progman. */
   if (!ddeSendInitiate(aApp, aTopic))
   {
      /* Perhaps progman is not running, try to exec him. */
      DPRINTF(("DDE: Execing %ls\n", szApp))
      DPRINTF(("DDE: Free memory before Progman exec = %lu\n",GetFreeSpace(GMEM_NOT_BANKED)))

      if (WinExec(szApp, SW_SHOWNORMAL))
      {
         bRetVal = ddeSendInitiate(aApp, aTopic);
         DPRINTF(("DDE: Free memory after Progman exec = %lu\n",GetFreeSpace(GMEM_NOT_BANKED)));
      }

   }

   GlobalDeleteAtom(aApp);
   GlobalDeleteAtom(aTopic);
   return bRetVal;
}

/***************************************************************************

ddeWait
-------

DESCRIPTION:

   This procedure will wait for a DDE response from progman.  The response
   will either be in the form of an acknowledge (WW_DDE_ACK) if we requested
   an AddItem, CreateGroup, MinimizeGroup, .... or in the form of data
   (WM_DDE_DATA) if we requested a list of Progman Groups.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               9/13/91     Created

***************************************************************************/
BOOL PRIVATE ddeWait(HWND hwnd)
{
   MSG   Msg;
   DWORD dwTimeOut;

   DPRINTF(("DDE: Waiting for DDE message... "));

   /* Set timeout for 60 seconds from now. This assumes that it will take less
      than 1 minute for Progman to respond. */
   dwTimeOut = GetTickCount() + 60000L;

   while (TRUE)
   {
      /* Are there DDE messages? */
      while (PeekMessage(&Msg, NULL, WM_DDE_FIRST, WM_DDE_LAST, PM_REMOVE))
      {
         DispatchMessage (&Msg);

         /* Is it from Progman */
         if (Msg.wParam == hwnd)
         {
            switch (Msg.message)
            {
               case WM_DDE_ACK:
                  #ifdef DEBUG
                  if ( fAck )
                  {
                     DPRINTF(("Got ACK!\n"));
                  }
                  else
                  {
                     DPRINTF(("Got NACK!\n"));
                  }
                  #endif

                  /* We have already dispatched the message to the DDE
                     window proc, fAck will be set according to the
                     acknowledge value returned from Progman. */
                  return fAck;

               case WM_DDE_DATA:
                  DPRINTF(("Got DATA!\n"));
                  /* We have dispatched the message, which will have
                     processed the requested DATA from Progman (List
                     of Groups), so the wait is over, we can return. */
                  return TRUE;
            }
         }
      }
      
      /* Progman does a SendMessage on WM_DDE_TERMINATE, which means the
         message will not be placed in our message queue, which means that
         a PeekMessage will not be able to retrieve it.  This global is set
         in the window Proc when the WM_DDE_MESSAGE is sent.
         */
      if (bDDETerminateAck)
      {
         DPRINTF(("Got TERMINATE!\n"));
         return TRUE;
      }

      /* This timeout is implemented in the unlikely event that Progman
         does not respond, or that some other app eats the response.
         If we do not get a response we will assume that the intended
         response was positive. Since we disable Progman while we are
         engaged in a DDE conversation, the time out should never occur.
         */
      if (dwTimeOut < GetTickCount())
         break;
   }
   DPRINTF(("Message got lost!!!\n"));
   return TRUE;
}


BOOL PRIVATE ddeExec(HWND hwnd, LPSTR szCmd)
{
   HANDLE hCmd;
   LPSTR  lpCmd;
   BOOL   bResult = FALSE;

   DPRINTF(("DDE: Exec %ls\n", szCmd))

   if (hCmd = GlobalAlloc(GMEM_MOVEABLE|GMEM_SHARE, (LONG)lstrlen(szCmd)+1))
   {
      lpCmd = GlobalLock(hCmd);

      lstrcpy(lpCmd,szCmd);
      GlobalUnlock(hCmd);
      DPRINTF(("DDE: Free memory at PostMessage = %lu\n",GetFreeSpace(GMEM_NOT_BANKED)))
      PostMessage(hwnd, WM_DDE_EXECUTE, hwndDDE, MAKELONG(NULL,hCmd));
      bResult = ddeWait(hwnd);

      GlobalFree(hCmd);
   }
   return bResult;
}



/***************************************************************************

fmGetProgmanGroupNames
----------------------

DESCRIPTION:

   This procedure will retrieve a list of Progman groups from Progman using
   Progman DDE.


HISTORY:

   Modified by:      Date:       Comment:

   PAK               3/5/91      Created

***************************************************************************/
BOOL PUBLIC fmGetProgmanGroupNames(void)
{
   ATOM  atomItem;
   BOOL  bRetVal;

   if (!hwndPM)
      {
      if (!ddeInitiate(szProgman, szProgman))
         return FALSE;
      }

   ShowWindow(hwndPM, SW_RESTORE);

   // don't let user do anything to progman (like delete a group)
   EnableWindow(hwndPM, FALSE);

   atomItem = GlobalAddAtom("GROUPS");

   if (!PostMessage(hwndPM, WM_DDE_REQUEST, hwndDDE,
                              MAKELONG(CF_TEXT,atomItem)))
      {
      GlobalDeleteAtom(atomItem);
      return FALSE;
      }
   else
      bRetVal = ddeWait(hwndPM);

   if (gbDDEAllocFailed)
      bRetVal = FALSE;

   return bRetVal;
}

BOOL PUBLIC fmActivate(PSTR szGroup)
{
   char buf[MAXSTR];

   WinAssert(hwndPM);
   wsprintf(buf, szCreateCmd, (LPSTR)szGroup);
   return ddeExec(hwndPM, buf);
}

BOOL PUBLIC fmMinimize(PSTR szGroup)
{
   char buf[MAXSTR];

   WinAssert(hwndPM);
   wsprintf(buf, "[showgroup(%s,2)]", (LPSTR)szGroup);
   return ddeExec(hwndPM, buf);
}

BOOL PUBLIC fmMaximize(PSTR szGroup)
{
   char buf[MAXSTR];

   WinAssert(hwndPM);
   wsprintf(buf, "[showgroup(%s,3)]", (LPSTR)szGroup);
   return ddeExec(hwndPM, buf);
}


BOOL PUBLIC fmRestore(PSTR szGroup)
{
   char buf[MAXSTR];

   WinAssert(hwndPM);
   wsprintf(buf, "[showgroup(%s,1)]", (LPSTR)szGroup);
   return ddeExec(hwndPM, buf);
}

/*
 *  fmOpen() - Open a existing FrogMan Group File. Or create a new one
 *
 *      szName  - Name of the group to create
 *      if this group already exists it is cleared if bDelete is TRUE.
 *
 *  RETURNS:    progman dde window handel
 *
 */
BOOL PUBLIC fmOpen(PSTR szName, BOOL fDelete)
{
   char buf[MAXSTR];

   if (!hwndPM)
   {
      if (!ddeInitiate(szProgman, szProgman))
         return FALSE;

      BringWindowToTop(hwndPM);
      ShowWindow(hwndPM, SW_RESTORE);

      /* Don't let user do anything in Progman. */
      EnableWindow(hwndPM, FALSE);
   }

   if (fDelete)
   {
      wsprintf(buf, "[deletegroup(%s)]", (LPSTR)szName);
      ddeExec(hwndPM, buf);
   }

   wsprintf(buf, szCreateCmd, (LPSTR)szName);
   ddeExec(hwndPM, buf);

   return TRUE;
}

/*
 *  fmClose() - Close a Group file opened with fmOpen()
 *              The header will be updated to reflect any canges made.
 *
 *      fh      - File handle to Group file
 *
 *  RETURNS:    TRUE if successful FALSE otherwise
 *
 */

BOOL PUBLIC fmClose()
{
   if (hwndPM)
   {
      PostMessage(hwndPM, WM_DDE_TERMINATE, hwndDDE, 0L);
      ddeWait(hwndPM);
      bDDETerminateAck = FALSE;
      EnableWindow(hwndPM, TRUE);
      ddeExec(hwndPM, "[exitprogman(1)]");   // close save state
      hwndPM = NULL;
   }
   return TRUE;
}

/*
 *  fmAddItem() - Append a new item to a Group file opened with fmOpen()
 *
 *      szName          - Name of item to add.
 *      szCmd           - Item's Command line
 *   szExe      - EXE file to grab icon from
 *           if NULL then get icon from szCmd
 *   iIcon      - icon # in szExe to get
 *
 *  RETURNS:    TRUE if successful FALSE otherwise
 *
 */
int PUBLIC fmAddItem(PSTR szName, PSTR szCmd, PSTR szExe, int iIcon)
{
   char buf[200];

   WinAssert(szName[0]);
   WinAssert(szCmd[0]);
   WinAssert((lstrlen(szCmd)+lstrlen(szName)+lstrlen(szExe)+16) < 200);
   wsprintf(buf, "[additem(%s,\"%s\",%s,%d)]", (LPSTR)szCmd,
               (LPSTR)szName, (LPSTR)szExe, iIcon);
   WinAssert(hwndPM);
   if ( ddeExec(hwndPM, buf) )
      return ADD_ITEM_SUCCESS;
   else
      return ADD_ITEM_FAIL;
}

/* BOOL PUBLIC fmRemoveItem(PSTR szName);
 *
 *
 *
 */
BOOL PUBLIC fmRemoveItem(szName)
PSTR szName;
{
    char buf[200];

    wsprintf(buf, "[DeleteItem(%s)]", (LPSTR)szName);
    WinAssert(hwndPM);
    return ddeExec(hwndPM, buf);
}





