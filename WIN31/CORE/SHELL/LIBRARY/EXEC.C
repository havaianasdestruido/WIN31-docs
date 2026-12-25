/*
 *  exec.c -
 *
 *  Implements the ShellExecute() function
 */
#include <windows.h>
#include <dde.h>
#include "shell.h"
#include "shelldlg.h"

#define CBPATHMAX   256
#define CBFILENAME  256
#define CBCOMMAND   256

char szOpen[] = "open";

char szSection[] = "windows";
char szPrograms[] = "programs";
char szExtensions[] = "extensions";
char szSlashCommand[] = "\\command";
char szSlashDDEExec[] = "\\ddeexec";

char szConv[] = "ddeconv";

// in exec2.c
WORD FAR PASCAL FindAssociatedExe(HWND hwnd, LPSTR lpCommand, LPSTR lpName);

#ifdef ROM
extern WORD FAR PASCAL IsROMModule(LPSTR,BOOL);
#endif

/* _RoundRobinWindows:
 * A silly little enumproc to find any window (EnumWindows) which has a
 * matching EXE file path.  The desired match EXE pathname is pointed to
 * by the lParam.  The found window's handle is stored in the
 * first word of this buffer.
 */
BOOL CALLBACK _RoundRobinWindows(HWND hWnd, LPSTR lpszParam)
{
    char szT[CBFILENAME];
    HANDLE hInstance;

    /* Filter out invisible and disabled windows
     */
    if (!IsWindowEnabled(hWnd) || !IsWindowVisible(hWnd))
	return 1;

    hInstance = GetWindowWord(hWnd, GWW_HINSTANCE);
    GetModuleFileName(hInstance, szT, sizeof (szT)-1);

#ifdef DEBUG
    OutputDebugString(szT);
    OutputDebugString("\n\r");
#endif

    if (lstrcmpi(szT, lpszParam) == 0)
    {
	*(LPHANDLE)lpszParam = hWnd;
	return 0;
    }

    return 1;
}

/* Find a "main" window that is the ancestor of a given window
 */
HWND NEAR PASCAL GetAncestorWindow(HWND hwnd)
{
  HWND hwndT;

  /* First go up the parent chain to find the popup window.  Then go
   * up the owner chain to find the main window
   */
  while (hwndT = GetParent(hwnd))
      hwnd = hwndT;

  while (hwndT = GetWindow(hwnd, GW_OWNER))
      hwnd = hwndT;

  return(hwnd);
}


/* FindPopupFromExe:
 * A helper for RealShellExecute which finds the top-level window of a
 * program which came from a particular EXE file.  Returns NULL if none
 * was found.
 * Assumes: finding ultimate parent/owner of any window which matches EXEs
 * is the top-level window desired.  If we had an EnumTopLevelWindows...
 */
HWND near pascal FindPopupFromExe(LPSTR lpExe)
{
    HWND hwnd;
    BOOL b;

#ifdef CALLTRACK
    OutputDebugString("sdll.fpfe: Given EXE ");
    OutputDebugString(lpExe);
    OutputDebugString("\n\r");
#endif

    b = EnumWindows(_RoundRobinWindows, (LONG)(LPSTR)lpExe);
    if (b)
	return NULL;

    hwnd = *(LPHANDLE)(LPSTR)lpExe;

#ifdef DEBUG
    if (hwnd != NULL)
	OutputDebugString("--match!\n\r");
#endif

    if (hwnd == NULL)
	return NULL;

    // Climbing up parents/owners not strictly necessary for two reasons:
    // * EnumWindows is usually going to find the "main" window first for
    //   each app anyway,
    // * Our usage here passes it on to ActivateHandler, which climbs for
    //   us.

    return(GetAncestorWindow(hwnd));
}                   


/* reads the list of program strings from win.ini
 */
LPSTR near pascal GetPrograms(LPCATCHBUF lpcatch)
{
    static LPSTR lpPrograms = NULL;
    LPSTR lpT,lpS;

    if (lpPrograms)
	return lpPrograms;

    lpPrograms = GAlloc(128,lpcatch);
    GetProfileString(szSection,szPrograms,"exe com bat pif",lpPrograms,127);

    for (lpS = lpT = lpPrograms; *lpT; lpT++)
      {
	if (*lpT == ' ')
	  {
	    while (*lpT == ' ')
		lpT++;
	    lpT--;
	    *lpS++ = 0;
	  }
	else
	  {
	    *lpS++ = *lpT;
	    if (IsDBCSLeadByte(*lpT))
		*lpS++ = *(++lpT);
	  }
      }
    *lpS++ = 0;
    *lpS++ = 0;
    return lpPrograms;
}

/* determines if an extension is a program
 */

BOOL near pascal IsProgram(LPSTR lpExt, LPCATCHBUF lpcatch)
{
    LPSTR lpPrograms = GetPrograms(lpcatch);
    return IsStringInList(lpExt,lpPrograms);
}


/* finds a file along the path
 */

void NEAR PASCAL SearchForFile(
    LPSTR lpFile,
    LPSTR lpAt,
    LPSTR lpExt,
    BOOL fOpen,
    LPCATCHBUF lpcatch)
{
    OFSTRUCT FAR * lpof;
    LPSTR lpT;
    LPSTR lpD;
    int err;
    CATCHBUF catch;
    LPSTR lpExts;
    LPSTR szFile;

    szFile = GAlloc(sizeof(OFSTRUCT) + 150,catch);
    lpof = (OFSTRUCT FAR *)(szFile + 150);

    if (err = Catch(catch))
      {
	GFree(szFile);
	Throw(lpcatch,err);
      }

    if (lpT=StrRChr(lpFile, NULL, '\\'))
	++lpT;
    else if (lpT=StrRChr(lpFile, NULL, ':'))
	++lpT;
    else
	lpT = lpFile;

    if (lpT=StrRChr(lpT, NULL, '.'))
	StrCpyN(lpExt, lpT+1, 3);
    else
	*lpExt = '\0';

    AnsiUpper(lpExt);

    // If there's no extension then just use programs list don't
    // try searching for the app sans extension. This fixes the bogus
    // file.run stuff.
    if (!*lpExt)
      {
#ifdef CALLTRACK
	OutputDebugString("sdll.rse: No extension.\n\r");
#endif
	goto UseDefExts; 
      }
#ifdef CALLTRACK
    else
      {
	OutputDebugString("sdll.rse: Extension ");
	OutputDebugString(lpExt);
	OutputDebugString("\n\r");
      }
#endif

#ifdef ROM
    // hack for ROM Windows...
    if (IsROMModule(lpFile,FALSE))
      {
	lstrcpy(lpAt, lpFile);
	GFree(szFile);
	return;
      }
#endif
    // try with share flags first?

    if (OpenSharedFile(lpFile,lpof,OF_EXIST)!=-1 || lpof->nErrCode==0x20)
      {
	OemToAnsi(lpof->szPathName, lpAt);
	GFree(szFile);
	return;
      }
    else if (*lpExt || lpof->nErrCode != SE_ERR_FNF) {
	Throw(lpcatch, lpof->nErrCode);     // this is bogus, it is all we have
    }

UseDefExts:
    lstrcpy(szFile,lpFile);
    lpFile = szFile;

    lstrcat(lpFile,".");
    lpD = lpFile + lstrlen(lpFile);

    lpExts = GetPrograms(catch);
    while (*lpExts)
      {
	lstrcpy(lpD,lpExts);
	lstrcpy(lpExt,lpExts);
	AnsiUpper(lpExt);

#ifdef ROM
	// hack for ROM Windows...
	if (IsROMModule(lpFile,FALSE))
	  {
	    lstrcpy(lpAt, szFile);
	    GFree(szFile);
	    return;
	  }
#endif

	if (OpenSharedFile(lpFile,lpof,OF_EXIST)!=-1 || lpof->nErrCode==0x20)
	  {
	    OemToAnsi(lpof->szPathName, lpAt);
	    GFree(szFile);
	    return;
	  }

	lpExts += lstrlen(lpExts)+1;
      }

    Throw(catch, fOpen ? SE_ERR_FNF : SE_ERR_ASSOCINCOMPLETE);
}

// in:
//      lpFile  exe name (used for %1 in replacement string)
//      lpFrom  parameter string "excel.exe %1 %2 /n %3"
// out:
//      lpTo    output string with all parameters replaced
//      
// replace parameter placeholders (%1 %2 ... %n) with parameters

void NEAR PASCAL ReplaceParameters(LPSTR lpFile, LPSTR lpFrom, LPSTR lpTo, LPSTR lpParms)
{
    int i;
    LPSTR lpT;

    for (; *lpFrom; lpFrom++)
      {
	if (*lpFrom == '%')
	  {
	    ++lpFrom;
	    if (*lpFrom == '0')         // %0, copy the file name
	      {
		lstrcpy(lpTo,lpFile);
		lpTo += lstrlen(lpTo);
		continue;
	      }
	    if (*lpFrom < '1' || *lpFrom > '9') // not a number, just copy
	      {
		*lpTo++ = *lpFrom;
		if (IsDBCSLeadByte(*lpFrom))
		    *lpTo++ = *(++lpFrom);
		continue;
	      }
	    if (*lpFrom == '1')
	      {
		lpT = lpFile;
	      }
	    else
	      {
		i = (*lpFrom - '2');
		lpT = lpParms;
		for (;;)
		  {
		    while (lpT && *lpT && *lpT == ' ')
			lpT++;
		    if (!lpT || !*lpT || !i)
			break;
		    i--;

		    if (!(lpT=StrChr(lpT, ' ')))
			continue;
		  }
	      }
	    while (lpT && *lpT && *lpT != ' ')
	      {
		if (IsDBCSLeadByte(*lpT))
		    *lpTo++ = *lpT++;
		*lpTo++ = *lpT++;
	      }
	  }
	else
	  {
	    // not a "%?" thing, just copy this to the destination

	    *lpTo++ = *lpFrom; 
	    if (IsDBCSLeadByte(*lpFrom))
		*lpTo++ = *(++lpFrom);
	  }
      }
    *lpTo = 0;
}


VOID NEAR PASCAL WaitForThisDDEMsg(HWND hMe, WORD wMsg)
{
  DWORD lEndTime;
  MSG msg;

  /* Wait 10 seconds at most
   */
  lEndTime = GetTickCount() + 10000;

  do
    {
      while (PeekMessage(&msg, NULL, WM_DDE_FIRST, WM_DDE_LAST, PM_REMOVE))
	{
	  DispatchMessage(&msg);

	  /* Return if the target window got this DDE message
	   */
	  if (msg.hwnd==hMe && msg.message==wMsg)
	      return;
	}
    } while (GetTickCount() < lEndTime) ;
}


LONG FAR PASCAL HereTharBeTygars(
    HWND hWnd,
    WORD wMsg,
    WORD wParam,
    LONG lParam)
{
  HWND hwndConv;

  switch (wMsg)
    {
      case WM_DDE_ACK:
	if (!(hwndConv=GetProp(hWnd, szConv)))
	  {
	    // this is the first ACK for our INITIATE message

	    return(SetProp(hWnd, szConv, wParam));
	  }
	else if (hwndConv == 1)
	  {
	    // this is the ACK for our EXECUTE message
	    // but we are in the destroy code, so don't destroy again

	    GlobalFree(HIWORD(lParam));
	  }
	else if (wParam == hwndConv)
	  {
	    // this is the ACK for our EXECUTE message

	    GlobalFree(HIWORD(lParam));

	    /* The TERMINATE message will be sent in the DESTROY code
	     */
	    DestroyWindow(hWnd);
	  }

	// This is the ACK for our INITIATE message for all servers
	// besides the first.  We return FALSE, so the conversation
	// should terminate.
	break;

      case WM_DDE_TERMINATE:
	if (GetProp(hWnd, szConv) == wParam)
	  {
	    // this TERMINATE was originated by another application
	    // (otherwise, hwndConv would be 1)
	    // they should have freed the memory for the exec message

	    PostMessage(wParam, WM_DDE_TERMINATE, hWnd, 0L);

	    RemoveProp(hWnd, szConv);
	    DestroyWindow(hWnd);
	  }

	// This is the TERMINATE response for our TERMINATE message
	// or a random terminate (which we don't really care about)
	break;

      case WM_DESTROY:
	if (hwndConv=GetProp(hWnd, szConv))
	  {
	    /* Make sure the window is not destroyed twice
	     */
	    SetProp(hWnd, szConv, 1);

	    /* Post the TERMINATE message and then
	     * Wait for the acknowledging TERMINATE message or a timeout
	     */
	    PostMessage(hwndConv, WM_DDE_TERMINATE, hWnd, 0L);
	    WaitForThisDDEMsg(hWnd, WM_DDE_TERMINATE);

	    RemoveProp(hWnd, szConv);
	  }
	/* Fall through */
      default:
	return DefWindowProc(hWnd,wMsg,wParam,lParam);
    }

  return 0L;
}

void near pascal ActivateHandler(HWND hwnd)
{
    HWND hwndT;

#ifdef DEBUG
    OutputDebugString("sdll.ah: Activating!\n\r");
#endif

    hwnd = GetAncestorWindow(hwnd);

    hwndT = GetLastActivePopup(hwnd);

    if (IsIconic(hwnd))
	ShowWindow(hwnd,SW_SHOWNORMAL);
    else
      {
	BringWindowToTop(hwnd);
	if (hwndT && hwnd != hwndT)
	    BringWindowToTop(hwndT);
      }
}

HANDLE FAR PASCAL DDEExecute(
    HWND hwndParent,
    ATOM aApplication,
    ATOM aTopic,
    LPSTR lpCommand,
    LPSTR lpFile,
    LPSTR lpParms,
    int   nShowCmd)
{
    char szCommand[CBCOMMAND];
    HANDLE hMem;
    HANDLE hRet;
    LPSTR lpT;
    HWND hwndDDE, hwndConv;
    BOOL fActivate;

    fActivate = (nShowCmd == SW_NORMAL) || (nShowCmd == SW_MAXIMIZE);

    /* get the actual command string
     */
    ReplaceParameters(lpFile,lpCommand,szCommand,lpParms);
    lpCommand = szCommand;

    /* create a hidden window for the conversation
     * lets be lazy and not create a class for it
     */
    hwndDDE = CreateWindow("static", "", WS_DISABLED, 0, 0, 0, 0,
	  GetAncestorWindow(hwndParent), NULL, hInstance, 0L);
    if (!hwndDDE)
	return SE_ERR_OOM;

    /* set the wndproc i really want
     */
    SetWindowLong(hwndDDE,GWL_WNDPROC,(LONG)(FARPROC)HereTharBeTygars);

    /* send the initiate message
     */
    SendMessage(-1,WM_DDE_INITIATE,hwndDDE,MAKELONG(aApplication,aTopic));

    /* no one responded
     */
    if (!(hwndConv=GetProp(hwndDDE, szConv)))
      {
	hRet = SE_ERR_FNF;      // so RealShellExec() will try to run this guy
	goto DDEExit1;
      }

    /* get dde memory for the command and copy the command line
     */
    hRet = SE_ERR_OOM;
    hMem = GlobalAlloc(GMEM_MOVEABLE|GMEM_DDESHARE,lstrlen(lpCommand)+1);
    if (!hMem)
	goto DDEExit1;

    lpT = GlobalLock(hMem);
    lstrcpy(lpT,lpCommand);
    GlobalUnlock(hMem);

    if (fActivate)
      {
	ActivateHandler(hwndConv);
      }

    /* send the execute message to the application
     */
    hRet = SE_ERR_DDEFAIL;
    if (!PostMessage(hwndConv,WM_DDE_EXECUTE,hwndDDE,MAKELONG(0,hMem)))
	goto DDEExit2;

    /* everything's going fine so far, so return to the application
     * with the instance handle of the guy, and hope he can execute our string
     */
    return(GetWindowWord(hwndConv,GWW_HINSTANCE));

DDEExit2:
    GlobalFree(hMem);

DDEExit1:
    /* The conversation will be terminated in the destroy code
     */
    DestroyWindow(hwndDDE);
    return hRet;
}



int NEAR PASCAL GetExtendedError(void)
{
/* GetExtendedError trashes CL, DX, SI, DI, BP, DS, and ES.
 * We don't care about CL, DX, or ES.
 * The xchg so that the C compiler will save si and di for us
 */
_asm	xchg	si,di
_asm	push	bp
_asm	push	ds

_asm	mov	ah, 59h
_asm	xor	bx, bx
_asm	int	0x21
_asm	mov	dx, bx

_asm	pop	ds
_asm	pop	bp
  if(0) return(0);
}


/* main bulk of execute handler
 */

HANDLE NEAR PASCAL RealShellExecute(
    HWND hwndParent,
    LPSTR lpOperation,
    LPSTR lpFile,
    LPSTR lpParameters,
    LPSTR lpDirectory,
    LPSTR lpResult,
    int   nShow)
{
    BOOL fOpen;
    LONG lError;
    HANDLE hInstance;
#ifndef NOSIPOP /* EDH 2 Oct 91 */
    HWND hSIPop;
#endif
    char szExt[4];
    LPSTR lpT;
    LPSTR lpOldDir = NULL;
    LPSTR lpCommand = NULL;
    LPSTR lpKey = NULL;
    LPSTR lpValue = NULL;
    LPSTR lpPathName = NULL;
    LPSTR lpDDECommand = NULL;
    ATOM aApplication = NULL;
    ATOM aTopic = NULL;
    CATCHBUF catch;
    LPSTR lpUpperFile = NULL;  // Uppercased version of the path to the file.
    LPSTR lpUpperDir  = NULL;  // Uppercased version of the directory.
    BOOL bFoundDBAssoc = FALSE;
    BOOL bAlreadyFound = FALSE;
    int nErr;

    if (hInstance = Catch(catch))
	goto Exit;

    // Make uppercase versions of the file and the directory so that
    // DOS won't barf on uppercasing oem characters.
    if (lpFile)
      {
	lpUpperFile = GAlloc(lstrlen(lpFile)+1, catch);
	lstrcpy(lpUpperFile, lpFile);
	AnsiUpper(lpUpperFile);
      }
    if (lpDirectory)
      {
	lpUpperDir = GAlloc(lstrlen(lpDirectory)+1, catch);
	lstrcpy(lpUpperDir, lpDirectory);
	AnsiUpper(lpUpperDir);
      }

    if (!lpOperation)
      {
	fOpen = TRUE;
	lpOperation = szOpen;
      }
    else
	fOpen = (lstrcmpi(szOpen,lpOperation) == 0);

    if (lpUpperDir)
      {
	while (*lpUpperDir == ' ')
	    lpUpperDir++;

	if (*lpUpperDir)
	  {
	    lpOldDir = GAlloc(CBPATHMAX,catch);
	    GetDirectory(0,lpOldDir);
	    AnsiToOem(lpUpperDir, lpUpperDir);
	    if (SetDirectory(lpUpperDir))
	      {
		// path not found
		hInstance = SE_ERR_PNF;
#ifdef DEBUG
OutputDebugString("sdll.rse: WD invalid.\n\r");
#endif
// REVIEW Surely we don't want to abandon the search if the WD is invalid ?
// lpFile might be a full path anyways.
//              goto Exit;
	      }
	  }
      }

    lpPathName = GAlloc(CBFILENAME,catch);
    lpKey = GAlloc(CBCOMMAND,catch);
    lpValue = GAlloc(CBCOMMAND,catch);
    lpCommand = GAlloc(CBCOMMAND,catch);

    SearchForFile(lpUpperFile, lpPathName, szExt, fOpen, catch);
#ifdef CALLTRACK
OutputDebugString("sdll.rse: File search found ");
OutputDebugString(lpPathName);
OutputDebugString("(");
OutputDebugString(szExt);
OutputDebugString(").\n\r");
#endif

    if (IsProgram(szExt,catch))
      {
	if (!fOpen)
	    Throw(catch,SE_ERR_NOASSOC);

	// if its in programs=, then run it
	//
#ifdef CALLTRACK
OutputDebugString("sdll.rse: it's a program\n\r");
#endif
	lstrcpy(lpCommand,lpPathName);
	lstrcat(lpCommand," ");
	lstrcat(lpCommand,lpParameters);
	goto FoundCommandLine;
      }
#ifdef CALLTRACK
   else
      OutputDebugString("sdll.rse: it's not a program\n\r");
#endif

    // look for class name under .ext

    *lpKey = '.';
    lstrcpy(lpKey+1, szExt);
    lError = CBCOMMAND;
    lError = RegQueryValue(HKEY_CLASSES_ROOT, lpKey, lpValue, &lError);
    if (lError == ERROR_BADKEY)
	goto CheckExtension;

    if (lError == ERROR_OUTOFMEMORY)
	Throw(catch,SE_ERR_OOM);
    else if (lError != ERROR_SUCCESS)
	Throw(catch,SE_ERR_ASSOCINCOMPLETE);

    bFoundDBAssoc = TRUE;

    if (lpValue[0])
	lstrcpy(lpKey, lpValue);

    lstrcat(lpKey,"\\shell\\");
    lstrcat(lpKey,lpOperation);

    if (lpValue[0] && !lpResult)
      {
	LPSTR lpS;

	lpT = lpKey + lstrlen(lpKey);

	lstrcat(lpKey, szSlashDDEExec);
	lpS = lpKey + lstrlen(lpKey);

	// first check for DDEEXEC

	lError = CBCOMMAND;
	lError = RegQueryValue(HKEY_CLASSES_ROOT, lpKey, lpValue, &lError);
	if (lError == ERROR_SUCCESS && lpValue[0])
	  {
	    LPSTR lpApp;

	    lpDDECommand = GAlloc(CBCOMMAND,catch);
	    lstrcpy(lpDDECommand,lpValue);

	    lError = CBFILENAME;
	    lstrcpy(lpS,"\\application");
	    *lpValue = 0;
	    RegQueryValue(HKEY_CLASSES_ROOT, lpKey, lpValue, &lError);

	    // if "application" key not found fake it from the
	    // command string

	    lpApp = lpValue;

	    if (!lpValue[0])
	      {
		LPSTR lp;

		lstrcpy(lpT, szSlashCommand);

		lError = CBCOMMAND;
		lError = RegQueryValue(HKEY_CLASSES_ROOT,lpKey,lpValue,&lError);
		if (lError == ERROR_BADKEY)
		    Throw(catch,SE_ERR_ASSOCINCOMPLETE);
		if (lError != ERROR_SUCCESS)
		    Throw(catch,SE_ERR_OOM);

		lstrcpy(lpT, szSlashDDEExec);

		/* In the first word, look for the last '\\', or last ':'
		 * if no '\\' and then copy up to the extension
		 */
		if (lp = StrChr(lpValue, ' '))
		    *lp = 0;

		if (lp = StrRChr(lpValue, NULL, '\\'))
		    lpApp = lp + 1;
		else if (lp = StrRChr(lpValue, NULL, ':'))
		    lpApp = lp + 1;

		if (lp = StrChr(lpApp, '.'))    // remove extension part
		    *lp = 0;
	      }

	    aApplication = GlobalAddAtom(lpApp);

	    *lpValue = 0;
	    lError = CBFILENAME;
	    lstrcpy(lpS,"\\topic");
	    RegQueryValue(HKEY_CLASSES_ROOT, lpKey, lpValue, &lError);
	    if (!lpValue[0])
	      {
		lstrcpy(lpValue,"System");      // default to this
	      }
	    aTopic = GlobalAddAtom(lpValue);

	    hInstance = DDEExecute(hwndParent,aApplication,aTopic,lpDDECommand,
				   lpPathName,lpParameters, nShow);

	    // if the error is file not found, that indicates that
	    // no one answered the initiate (ie, run the app) else
	    // either it worked or the guy died
	    //
	    if (hInstance != SE_ERR_FNF)
		goto Exit;

	    // if it wasn't found, determine the correct command
	    lError = CBCOMMAND;
	    lstrcpy(lpS, "\\ifexec");
	    *lpValue = 0;
	    lError = RegQueryValue(HKEY_CLASSES_ROOT, lpKey, lpValue, &lError);
	    if (lError == ERROR_SUCCESS)
	      {
		if (lpValue[0])
		    lstrcpy(lpDDECommand,lpValue);
		else
		  {
		    GFree(lpDDECommand);
		    lpDDECommand = NULL;
		  }
	      }
	    else if (lError != ERROR_BADKEY)
		Throw(catch,SE_ERR_OOM);
	  }

	*lpT = 0;
      }

    // find ClassName\command in reg db (the path to the exe)

    lstrcat(lpKey, szSlashCommand);

    lError = CBCOMMAND;
    lError = RegQueryValue(HKEY_CLASSES_ROOT, lpKey, lpValue, &lError);
    if (lError == ERROR_BADKEY)
	goto CheckExtension;
    if (lError != ERROR_SUCCESS)
	Throw(catch,SE_ERR_OOM);

    // do we have the necessary RegDB info to do an exec?

    if (!lpValue[0])
      {
	// No. so look in win.ini [extensions] section
	// for ext=file.exe ^.ext thing

	LPSTR lpD;

CheckExtension:
	if (!fOpen)
	  {
	    // if its not in the reg database, it can only be opened.
	    Throw(catch, bFoundDBAssoc ? SE_ERR_ASSOCINCOMPLETE : SE_ERR_NOASSOC);
	  }

	// check win.ini extensions section
	if (!GetProfileString(szExtensions,szExt,"",lpValue,256))
	  {
	    // not in extensions
	    Throw(catch, bFoundDBAssoc ? SE_ERR_ASSOCINCOMPLETE : SE_ERR_NOASSOC);
	  }
	for (lpD = lpCommand; *lpValue; lpValue++)
	  {
	    LPSTR lpE;

	    // when we find ^, insert the path without the extension
	    //
	    if (*lpValue == '^')
	      {
		for (lpT = lpPathName; *lpT; lpT=AnsiNext(lpT))
		  {
		    if (*lpT == '.')
			lpE = lpT;
		    else if (*lpT == '\\' || *lpT == ':')
			lpE = NULL;
		  }
		if (lpE)
		    *lpE = NULL;
		lstrcpy(lpD,lpPathName);
		lpD += lstrlen(lpD);
	      }
	    else
	      {
		*lpD++ = *lpValue;
		if (IsDBCSLeadByte(*lpValue))
		    *lpD++ = *(++lpValue);
	      }
	  }
	*lpD = 0;
      }
    else
      {
TryAgain:
	// parse arguments into command line
	ReplaceParameters(lpPathName,lpValue,lpCommand,lpParameters);
      }

FoundCommandLine:

    if (lpResult)
      {
	// the caller just wants the command, return it...
	lstrcpy(lpResult,lpCommand);
	hInstance = 1000;       // return value > 32 
      }
    else
      {
	HWND hwndGAW;
	// run!
#ifdef CALLTRACK
OutputDebugString("sdll.rse: Execing ");
OutputDebugString(lpCommand);
OutputDebugString("\n\r");
#endif
	hInstance = WinExec(lpCommand,nShow);
	nErr = GetExtendedError();

	// Some apps when run no-active steal the focus anyway so we
	// we steal it back.
	hwndGAW = GetActiveWindow();
	if (nShow == SW_SHOWMINNOACTIVE && hwndGAW != hwndParent && IsIconic(hwndGAW))
	    SetActiveWindow(hwndParent);
	
	/* Check if this is a sharing violation error; we assume that
	 * hInstance==5 is access denied, not dynamic link to a task
	 */
	if (hInstance==5 && nErr==0x20)
	    hInstance = SE_ERR_SHARE;

	if (bFoundDBAssoc && (hInstance == 2)) {
	    if (!bAlreadyFound) {
		bAlreadyFound = TRUE;
		if ((hInstance=FindAssociatedExe(hwndParent, lpValue,
		      szExt)) == -1)
		    goto TryAgain;
	    }
	}

	if (hInstance == 16) // already running single-instance app
	  {
	    if ((hSIPop = FindPopupFromExe(lpPathName)) != NULL)
	      {
		ActivateHandler(hSIPop);
		hInstance = GetWindowWord(hSIPop, GWW_HINSTANCE);
		// return the hInstance which is already running
	      }
	    // else we leave hInstance==16, should never happen
	  }

	if (hInstance >= 32 && lpDDECommand)
	  {
	    DDEExecute(hwndParent,aApplication,aTopic,lpDDECommand,
		       lpPathName,lpParameters,nShow);
	  }
      }

Exit:
    if (lpOldDir)
      {
	SetDirectory(lpOldDir);
	GFree(lpOldDir);
      }

    GFree(lpUpperFile);
    GFree(lpUpperDir);
    GFree(lpValue);
    GFree(lpKey);
    GFree(lpPathName);
    GFree(lpCommand);
    GFree(lpDDECommand);

    if (aTopic)
	GlobalDeleteAtom(aTopic);
    if (aApplication)
	GlobalDeleteAtom(aApplication);

    return hInstance;
}

HINSTANCE WINAPI ShellExecute(
    HWND hwnd,
    LPCSTR lpOperation,
    LPCSTR lpFile,
    LPCSTR lpParameters,
    LPCSTR lpDirectory,
    int    nShowCmd)
{
    if (!lpParameters)
	lpParameters = "";
    return RealShellExecute(hwnd,(LPSTR)lpOperation,(LPSTR)lpFile,(LPSTR)lpParameters,
			    (LPSTR)lpDirectory,NULL,nShowCmd);
}

HINSTANCE WINAPI FindExecutable(LPCSTR lpFile, LPCSTR lpDirectory, LPSTR lpResult)
{
    WORD h;

    *lpResult = NULL;
    h = RealShellExecute(NULL,NULL,(LPSTR)lpFile,"",(LPSTR)lpDirectory,lpResult,FALSE);

    if (h>32 || h==SE_ERR_SHARE) {
	if (*lpResult) {
	    if (lpResult = StrChr(lpResult, ' '))
		*lpResult = '\0';
	} else {
	    h = SE_ERR_FNF;
	}
    }

    return h;
}



BOOL       fShellHookInstalled = FALSE;
HOOKPROC   lpNextShellHookProc = NULL;
HWND NEAR  *pShellHookHwndList = NULL;
int        cShellHookHwnds = 0;
WORD       wWMOtherWindowCreated = 0;
WORD       wWMOtherWindowDestroyed = 0;
WORD       wWMActivateShellWindow=0;
HWND       hwndMainShell = NULL;

LRESULT CALLBACK ShellHookProc(int code, WPARAM wParam, LPARAM lParam)
{
  int i;
  if (code == HSHELL_ACTIVATESHELLWINDOW && hwndMainShell)
      PostMessage(hwndMainShell, wWMActivateShellWindow, 0, 0L);

  if (code == HSHELL_WINDOWCREATED  || code == HSHELL_WINDOWDESTROYED && 
      cShellHookHwnds)
    {
      for (i = 0; i < cShellHookHwnds; i++)
	{
	  if (pShellHookHwndList[i])
	    {
	      if (IsWindow(pShellHookHwndList[i]))
		  PostMessage(pShellHookHwndList[i], 
			      (code == HSHELL_WINDOWCREATED ? wWMOtherWindowCreated : wWMOtherWindowDestroyed),
			      wParam, 0L);
	      else
		  pShellHookHwndList[i]=0;
	    }
	}
    }

  return DefHookProc(code, wParam, lParam, &lpNextShellHookProc);
}



BOOL FAR PASCAL RegisterShellHook(HWND hwnd, BOOL fInstall)
{
  HWND NEAR * listTemp;

  if (fInstall)
    {  
      if (!fShellHookInstalled)
	{
	  lpNextShellHookProc = SetWindowsHook(WH_SHELL, (HOOKPROC)ShellHookProc);
	  if (lpNextShellHookProc == (HOOKPROC)-1)
	      // Hook failed to install
	      return(FALSE);

	  fShellHookInstalled = TRUE;
	  wWMOtherWindowCreated   = RegisterWindowMessage("OTHERWINDOWCREATED");
	  wWMOtherWindowDestroyed = RegisterWindowMessage("OTHERWINDOWDESTROYED");
	  wWMActivateShellWindow  = RegisterWindowMessage("ACTIVATESHELLWINDOW");
	}

      cShellHookHwnds++;
      if (cShellHookHwnds == 1)
	  listTemp = (HWND NEAR *)LocalAlloc(LPTR, sizeof (HWND));
      else
	  listTemp = (HWND NEAR *)LocalReAlloc((HANDLE)pShellHookHwndList, 
					       sizeof(HWND) * cShellHookHwnds,
					       LMEM_MOVEABLE | LMEM_ZEROINIT);
      if (!listTemp)
	{
	  cShellHookHwnds--;
	  return(FALSE);
	}

      pShellHookHwndList = listTemp;

      for (listTemp = pShellHookHwndList; *listTemp != NULL; listTemp++)
	   // Find first NULL entry
	   ;

      *listTemp = hwnd;

      if (fInstall == 2)
	  hwndMainShell = hwnd;

      return(TRUE);
    }
  else
    {
      int i;

      if (hwndMainShell == hwnd)
	  hwndMainShell = NULL;

      /* Uninstall hwnd */
      if (!pShellHookHwndList)
	  return(TRUE);

      listTemp = NULL;
      for (i = 0; i<cShellHookHwnds; i++)
	{
	  if (pShellHookHwndList[i] == hwnd)
	      listTemp = &pShellHookHwndList[i];
	}

      if (!listTemp)
	  return(TRUE);

      *listTemp = NULL;

      for (i = cShellHookHwnds-1; i>=0; i--)
	{
	  if (pShellHookHwndList[i] == NULL)
	      cShellHookHwnds--;
	  else
	      break;
	}

      if (!cShellHookHwnds)
	{
	  UnhookWindowsHook(WH_SHELL, (HOOKPROC)ShellHookProc);
	  LocalFree((HANDLE)pShellHookHwndList);
	  pShellHookHwndList = NULL;
	  fShellHookInstalled=FALSE;
	}

      return(TRUE);
    }
}
