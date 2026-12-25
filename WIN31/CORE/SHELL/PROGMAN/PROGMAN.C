/****************************************************************************/
/*									    */
/*  PROGMAN.C - 							    */
/*									    */
/*	Windows Program Starter 					    */
/*									    */
/* lame comment								    */
/*									    */
/****************************************************************************/

#include "progman.h"

BOOL	bLoadIt 	    = FALSE;
BOOL	bMinOnRun	    = FALSE;
BOOL	bAutoArrange	    = FALSE;
BOOL	bAutoArranging	    = FALSE;
BOOL	bExitWindows	    = FALSE;
BOOL	bScrolling	    = FALSE;
BOOL	bSaveSettings	    = TRUE;
BOOL	bLoadEvil	    = FALSE;
BOOL	bMove		    = FALSE;
BOOL	bInDDE		    = FALSE;
BOOL	bIconTitleWrap	    = TRUE;
BOOL	fInExec 	    = FALSE;
BOOL	fNoRun		    = FALSE;
BOOL	fNoClose	    = FALSE;
BOOL	fNoSave 	    = FALSE;
BOOL    fNoFileMenu         = FALSE;
BOOL    fLowMemErrYet       = FALSE;
BOOL    fExiting            = FALSE;
BOOL    fErrorOnExtract     = FALSE;

char	szNULL[]	    = "";
char	szStarDotEXE[]	    = "\\*.EXE";
char	szDefPrograms[]     = "EXE COM BAT PIF";
char	szGroups[]	    = "Groups";
char	szOrder[]	    = "Order";
char	szProgman[]	    = "Progman";
char	szProgmanExe[]	    = "PROGMAN.EXE";
char	szWindows[]	    = "Windows";
char	szAutoArrange[]     = "AutoArrange";
char	szSaveSettings[]    = "SaveSettings";
char	szMinOnRun[]	    = "MinOnRun";
char	szSettings[]	    = "Settings";
char	szNoRun[]	    = "NoRun";
char	szNoClose[]	    = "NoClose";
char	szEditLevel[]	    = "EditLevel";
char	szRestrict[]	    = "Restrictions";
char	szNoFileMenu[]	    = "NoFileMenu";
char	szNoSave[]	    = "NoSaveSettings";
char	szProgmanHelp[]	    = "PROGMAN.HLP";
char    szRegisterPenApp[]  = "RegisterPenApp";
char    szSystemBoot[]      = "Boot";
char    szSystemDisplay[]   = "display.drv";
char	szINIFile[13];
char	szTitle[MAXTITLELEN+1];
char	szMessage[MAXMESSAGELEN+1];
char	szNameField[MAXITEMPATHLEN+1];
char	szPathField[MAXITEMPATHLEN+1];
char	szDirField[MAXITEMPATHLEN+1];
char	szIconPath[MAXITEMPATHLEN+1];
char	szOriginalDirectory[MAXITEMPATHLEN+1];
char	szWindowsDirectory[MAXITEMPATHLEN+1];
char	szSystemIni[MAXITEMPATHLEN+1];

char	szOOMExitMsg[64];
char	szOOMExitTitle[32];

HANDLE	hAccel;
HANDLE	hAppInstance;
HANDLE  hCommdlg            = NULL;

HICON	hDlgIcon	    = NULL;
HICON	hItemIcon	    = NULL;
HICON	hIconGlobal	    = NULL;
DWORD	dwIconGlobalSize    = NULL;

HFONT	hFontTitle	    = NULL;

HWND	hwndProgman = NULL;
HWND	hwndMDIClient;

WORD	wPendingInstance    = 0;
WORD	wPendingHotKey	    = 0;
WORD	wPendingWindow	    = 0;
WORD	wEditLevel	    = 0;
WORD    wLockError          = 0;
WORD    wOtherWindowCreatedMessage = 0;
WORD    wActivateShellWindowMessage = 0;

int	nGroups 	    = 0;
int	dyBorder;
int	iDlgIcon;
int	cxIconSpace;
int	cyIconSpace;
int	cxOffset;
int	cyOffset;
int	cxArrange;
int	cyArrange;
int	cxIcon;
int	cyIcon;

PGROUP	pGSave		    = NULL;
PGROUP	pFirstGroup	    = NULL;
PGROUP	pCurrentGroup	    = NULL;
PGROUP	*pLastGroup = &pFirstGroup;
PGROUP	pExecingGroup	    = NULL;

PITEM	pExecingItem	    = NULL;

PSTR	szPrograms;

RECT	rcDrag		    = { 0,0,0,0 };
HWND    hwndDrag            = 0;

WORD	wNewSelection;

WORD	wHelpMessage;		// stuff for help
WORD	wBrowseMessage;		// stuff for help
WORD	wMenuID = 0;
DWORD	dwMenuBits = 0L;
DWORD	dwContext = 0L;
FARPROC lpfpNextHook = NULL;


BOOL FAR PASCAL CheckHotKey(WORD wParam, LONG lParam);

/*--------------------------------------------------------------------------*/
/*									    */
/*  WinMain() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

int NEAR PASCAL WinMain(HANDLE hInst, HANDLE hPrev, LPSTR lpszCmdLine, int nCmdShow)
{
  MSG	    msg;

  if (*lpszCmdLine)
      nCmdShow = SW_SHOWMINNOACTIVE;

  /* Initialize the window classes and other junk. */
  if (!AppInit(hInst, hPrev, lpszCmdLine, nCmdShow))
      return FALSE;

  /* Messaging Loop. */
  while (GetMessage(&msg, NULL, 0, 0)) {

      // only filter messages intended for progman.  if a driver creates
      // a window on our task, we will swipe all keys from that window
      // if we don't check msg.hwnd

      if (GetActiveWindow() == hwndProgman) {
      
          if ((msg.message == WM_SYSKEYDOWN || msg.message == WM_KEYDOWN) && 
	      CheckHotKey(msg.wParam, msg.lParam))
              continue;

          // we use VK_RETURN as an accelerator. when we are minimized
	  // the TranslateAccelerator() eats that message.  thus we
	  // need to trap RETURN if we are minimized to restore ourselves

          if (msg.message == WM_SYSKEYDOWN && msg.wParam == VK_RETURN && IsIconic(hwndProgman))
              ShowWindow(hwndProgman, SW_NORMAL);
	  else
	      goto Dispatch;
      } else {
Dispatch:
      	  if (!TranslateMDISysAccel(hwndMDIClient, &msg) &&
	      !TranslateAccelerator(hwndProgman, hAccel, &msg)) {
	  	TranslateMessage(&msg);
	  	DispatchMessage(&msg);
	  }
      }
  }
  return msg.wParam;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MyMessageBox() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL MyMessageBox(HWND hWnd, WORD idTitle, WORD idMessage, PSTR psz, WORD wStyle)
{
  char	    szTempField[MAXMESSAGELEN+1];
  int	    iMsgResult;

  if (bInDDE)
  	return 1;

  if (!LoadString(hAppInstance, idTitle, szTitle, sizeof(szTitle)))
      goto MessageBoxOOM;

  if (idMessage < 32)
    {
      if (!LoadString(hAppInstance, IDS_UNKNOWNMSG, szTempField, sizeof(szTempField)))
	  goto MessageBoxOOM;
      wsprintf(szMessage, szTempField, idMessage);
    }
  else
    {
      if (!LoadString(hAppInstance, idMessage, szTempField, sizeof(szTempField)))
	  goto MessageBoxOOM;

      if (psz)
	  wsprintf(szMessage, szTempField, (LPSTR)psz);
      else
	  lstrcpy(szMessage, szTempField);
    }

  if (hWnd)
      hWnd = GetLastActivePopup(hWnd);

#ifdef JAPAN
  iMsgResult = MessageBox(hWnd, (LPSTR)szMessage, (LPSTR)szTitle, wStyle | MB_SYSTEMMODAL);
#else
  iMsgResult = MessageBox(hWnd, szMessage, szTitle, wStyle );
#endif

  if (iMsgResult == -1)
    {
MessageBoxOOM:
      MessageBox(GetLastActivePopup(hwndProgman), szOOMExitMsg, szOOMExitTitle, MB_SYSTEMMODAL | MB_ICONHAND | MB_OK);
    }

  return iMsgResult;
}


int FAR PASCAL MessageFilter(int nCode, WORD wParam, LPMSG lpMsg)
{

  if (nCode < 0)
      goto DefHook;

  if (nCode == MSGF_MENU) {

      if (lpMsg->message == WM_KEYDOWN && lpMsg->wParam == VK_F1) {
          // Window of menu we want help for is in loword of lParam.

          PostMessage(hwndProgman, wHelpMessage, MSGF_MENU, MAKELONG((WORD)lpMsg->hwnd,0));
          return 1;
      }

  } else if (nCode == MSGF_DIALOGBOX) {

      if (lpMsg->message == WM_KEYDOWN && lpMsg->wParam == VK_F1) {
          // Dialog box we want help for is in loword of lParam 

          PostMessage(hwndProgman, wHelpMessage, MSGF_DIALOGBOX, MAKELONG(lpMsg->hwnd, 0));
          return 1;
      }

  } else

DefHook:
     return (int) DefHookProc(nCode, wParam, (LONG)lpMsg, &lpfpNextHook);

  return 0;
}





#ifdef DEBUG
/*--------------------------------------------------------------------------*/
/*									    */
/*  DebugF() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Writes a formatted message to the debug terminal. */

void FAR cdecl DebugF(LPSTR lpFmt,...)

{
  char sz[256];

  wvsprintf(sz, lpFmt, (LPSTR)(&lpFmt+1));
  OutputDebugString(sz);
}
#endif

#ifdef JAPAN
/*--------------------------------------------------------------------------*/
/*									    */
/*  _LoadString() -							    */
/*									    */
/*  Pre-processor for the LoadString function. Detects message		    */
/*  overflow and reports to user					    */
/*									    */
/*--------------------------------------------------------------------------*/
#undef LoadString
int FAR PASCAL LoadString(HANDLE, WORD, LPSTR, int);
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
