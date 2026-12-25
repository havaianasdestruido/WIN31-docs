/****************************Module*Header******************************\
* Module Name: winmain.c                                                *
*                                                                       *
*                                                                       *
*                                                                       *
* Created: 1989                                                         *
*                                                                       *
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
*                                                                       *
* A general description of how the module is used goes here.            *
*                                                                       *
* Additional information such as restrictions, limitations, or special  *
* algorithms used if they are externally visible or effect proper use   *
* of the module.                                                        *
\***********************************************************************/

#include <windows.h>
#define NOEXTERN
#include "pbrush.h"
#ifdef BLOCKONMSG
#include "pbserver.h"
#endif

extern HANDLE hInst, hDlgModeless;
extern char pgmName[], pgmTitle[];
extern HWND pbrushWnd[];

extern PRINTDLG PD;

//#define    BETA

static HANDLE haccelTbl;

static char TableHolder[100];

BOOL FAR PASCAL DiscardBand(HANDLE hMem);

void FAR PASCAL FreePrintHandles()
{
  if(PD.hDevMode)
    GlobalFree(PD.hDevMode);

  if(PD.hDevNames)
    GlobalFree(PD.hDevNames);

  PD.hDevMode = PD.hDevNames = NULL;
}

char *GetTableString(int stringid)
{
   LoadString(hInst, stringid, (LPSTR) TableHolder, 100);
   return TableHolder;
}

char far *GetFarString(int stringid)
{
   GetTableString(stringid);
   return (LPSTR) TableHolder;
}

#ifdef BETA
BOOL BetaChecks(int hPrevInstance)
{
   DWORD   dwWinFlags;
   int     fBetaMsgs;
   char    buf[10];

   if (hPrevInstance) {
       MessageBox(NULL, 
           "Multiple instances of Paintbrush are disabled (beta"
           " release only) for your protection.  This instance"
           " will be terminated.",
           "Beta Warning", MB_OK);
       return FALSE;
   }

   dwWinFlags = GetWinFlags();

   if (dwWinFlags & (WF_LARGEFRAME | WF_SMALLFRAME)) {
       MessageBox(NULL, 
           "Paintbrush is disabled under real mode EMS systems"
           " (beta release only) for your protection.  This"
           " instance will be terminated.",
           "Beta Warning", MB_OK);
       return FALSE;
   }

   /* get current message flags from win.ini */
   fBetaMsgs = GetProfileInt("Paintbrush", "flags", 3);

   if ((fBetaMsgs & 1) && !(dwWinFlags & WF_PMODE)) {
       MessageBox(NULL, 
           "Paintbrush does not deal with low memory situations"
           " well in this beta release.  To avoid losing work,"
           " run Paintbrush under 286 or 386 protect mode.  This"
           " is the only time that you will receive this warning.",
           "Beta Warning", MB_OK);
       fBetaMsgs &= ~1;
   }

   if (fBetaMsgs & 2) {
       MessageBox(NULL, 
           "There is a known bug in Paintbrush that can cause the"
           " contents of overlapping windows to be placed in your"
           " drawing.  For this reason it is not recommended to"
           " bring up other applications on top of the Paintbrush"
           " window.  This is only a problem for the beta release."
           " This is the only time that you will receive this"
           " warning.",
           "Beta Warning", MB_OK);
       fBetaMsgs &= ~2;
   }

   wsprintf(buf, "%d", fBetaMsgs);
   WriteProfileString("Paintbrush", "flags", buf);

   return TRUE;
}
#endif

int PASCAL WinMain(HANDLE hInstance, HANDLE hPrevInstance,
                   LPSTR lpCmdLine, int cmdShow)
{
   MSG msg;

#ifdef BLOCKONMSG
   PBSRVR FAR * lpOleServer;
   extern int fBlocked;
   extern HANDLE hServer;
#endif

#ifdef BETA
   if (!BetaChecks(hPrevInstance))
       return FALSE;
#endif

   hInst = hInstance;

   /* if this is the first instance then call initialization procedure */
   if (!hPrevInstance) {
       if (!WndInit(hInstance))
           return FALSE;
       haccelTbl = LoadAccelerators(hInstance, (LPSTR) pgmName);
   } else {
       /* else copy data from previous instance */
       GetInstanceData(hPrevInstance, (NPSTR) pgmName,    APPNAMElen);
       GetInstanceData(hPrevInstance, (NPSTR) pgmTitle,   TITLElen);
       GetInstanceData(hPrevInstance, (NPSTR) &haccelTbl, sizeof(HANDLE));
   }
   GlobalNotify(DiscardBand);

   if (!WndInitGlob(hInst, lpCmdLine, cmdShow))
       return FALSE;

   /* poll messages from event queue until WM_QUIT */
   while (GetMessage(&msg, NULL, 0, 0)) {
       if (!hDlgModeless || !IsDialogMessage(hDlgModeless, &msg)) {
           if (pbrushWnd[PARENTid] &&
               !TranslateAccelerator(pbrushWnd[PARENTid], haccelTbl,
                                       (LPMSG) &msg)) {
               TranslateMessage(&msg);
               DispatchMessage(&msg);
           }
       }
#ifdef BLOCKONMSG
       if (fBlocked && 
           hServer && (lpOleServer = (PBSRVR FAR *)GlobalLock(hServer)))
       {
            BOOL bMore = TRUE;

            while (bMore)
                OleUnblockServer(lpOleServer->lhsrvr, &bMore);
            GlobalUnlock(hServer);
            fBlocked = FALSE;
       }
#endif
   }
   FreePrintHandles();
   return msg.wParam;
}

#ifdef DBCS
#undef LoadString
int FAR PASCAL LoadString(HANDLE, WORD, LPSTR, int);
/*
   pre-process for LoadString functions. Detect message
   overflow and report to user
*/
int FAR PASCAL _LoadString(hInst, wID, lpStr, iMax)
HANDLE hInst;
WORD wID;
LPSTR lpStr;
int iMax;
{
    int i;
    char szBuf[80];
    LPSTR lpsz;
    HANDLE hM;

    i = LoadString(hInst, wID, lpStr, iMax);
    if (i < (iMax-1))
	return i;	// loaded succesfully.

    // try load again with more big room
    if ((hM = GlobalAlloc(GMEM_MOVEABLE,iMax+1)) == NULL)
	return i;
    lpsz = GlobalLock(hM);
    if (LoadString(hInst, wID, lpsz, iMax+1) != i) {
	// make sure DBCS character is not separeted
	lpsz = lpStr;
	while(*lpsz) {
	    if (IsDBCSLeadByte(*lpsz) && lpsz[1] == '\0') {
		*lpsz = '\0';
		break;
	    }
	    lpsz = AnsiNext(lpsz);
	}
	wsprintf(szBuf,"Possible message overflow. ID=%d Str='%10.10s'",
	    wID, (LPSTR)lpStr);
	MessageBox(NULL,szBuf,"LoadString",MB_OK|MB_SYSTEMMODAL);
    }
    GlobalUnlock(hM);
    GlobalFree(hM);
    return i;
}
#endif
