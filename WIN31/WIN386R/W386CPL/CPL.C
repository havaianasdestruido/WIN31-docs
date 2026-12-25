/*
**  CPL.C
**
**  DLL version of the 3.1 control panel Win386 dialog
**
**  History:
**  Thu July 11 1991 by GeorgeP
**	Mutated to only use the Win386 dialog
**
**  Wed June 26 1991 by ChrisG
**	Mutated to work directly with the 3.1 control panel
**
**  Wed Apr 18 1990 -by- MichaelE
**      Created.
**
**  Wed Mar 20 1991 -by- BruceMo/MichaelE
**      Tweaked the hack for WinExec'ing CONTROL.EXE to specifically
**      disable any user input to it.  Also changed the way we wait
**      for CONTROL.EXE's dialog to go up and then back down.
**
*/

#define WIN31

#include "cpwin386.h"
#include "cpw386.h"
#include "cpl.h"
#include "cparrow.h"

/* Global Data
 *
 * WARNING WARNING DANGER DANGER!!!!!!! DO NOT DEFINE DATA IN HERE!!!!!
 *					       ======
 *	This is compiled -AL. The C compiler has VERY strange ideas
 *	about where DATA goes in a large model program! Define all data
 *	in the DATA segment in SP.ASM!
 */
extern	HANDLE	near hInst;
extern	unsigned char near szWin386Hlp[];
extern	DWORD	near dwContext;
extern	WORD	near wHelpMessage;	     /* stuff for help */
extern	PSTR	near pszWin386;
extern	PSTR	near pszNoMem;

typedef struct {
	int idIcon;
	int idName;
	int idInfo;
	BOOL bEnabled;
	DWORD dwContext;
	PSTR pszHelp;
} APPLET_INFO;

#define NUM_APPLETS 1

extern APPLET_INFO near applets[NUM_APPLETS];


BOOL FAR PASCAL LibMain(HANDLE hInstance, WORD wHeapSize, LPSTR lpszCmdLine)
{
    hInst = hInstance;	   /*  Remember our instance handle */
    applets[0].idIcon = WIN386ICON;
    applets[0].idName = WIN386;
    applets[0].idInfo = INFO;
    applets[0].bEnabled = TRUE;
    applets[0].dwContext = IDH_CHILD_WIN386;
    applets[0].pszHelp = szWin386Hlp;
    return TRUE;
}

extern BOOL FAR PASCAL Win386Dlg (HWND, unsigned, WORD, LONG);

void FAR PASCAL RunApplet(HWND hwnd, int cmd);


BOOL NEAR PASCAL InitWin386()
{
  BOOL bRet = FALSE;
  char szTemp[258];

  if (!(GetWinFlags() & WF_ENHANCED))
      goto Error1;

  wHelpMessage = RegisterWindowMessage("ShellHelp");

  if (!LoadString(hInst, INITS, szTemp, sizeof(szTemp)))
      goto Error1;
  if (!(pszWin386=(PSTR)LocalAlloc(LMEM_FIXED, lstrlen(szTemp)+1)))
      goto Error1;
  lstrcpy(pszWin386, szTemp);

  if (!LoadString(hInst, IDS_NOMEM, szTemp, sizeof(szTemp)))
      goto Error2;
  if (!(pszNoMem=(PSTR)LocalAlloc(LMEM_FIXED, lstrlen(szTemp)+1)))
      goto Error2;
  lstrcpy(pszNoMem, szTemp);

  if (!RegisterArrowClass(hInst))
      goto Error3;

  bRet = TRUE;
  goto Error1;

Error3:
  LocalFree((HANDLE)pszNoMem);
Error2:
  LocalFree((HANDLE)pszWin386);
Error1:
  return(bRet);
}


void NEAR PASCAL TermWin386()
{
  LocalFree((HANDLE)pszNoMem);
  LocalFree((HANDLE)pszWin386);
  return;
}


LONG FAR PASCAL _loadds CplApplet(HWND hWnd, WORD Msg, LONG lParam1, LONG lParam2)
{
    static iInitCount = 0;

    int i;
    LPNEWCPLINFO lpCPlInfo;
    LPCPLINFO lpOldCPlInfo;

    switch (Msg)
    {
        case CPL_INIT:

	    if (!iInitCount) {

		if (!InitWin386())
			return FALSE;

	    }

	    iInitCount++;
            return TRUE;

        case CPL_GETCOUNT:
            return 1;

        case CPL_INQUIRE:
	    i = 0;

	    lpOldCPlInfo = (LPCPLINFO)lParam2;
	    lpOldCPlInfo->idIcon = applets[i].idIcon;
	    lpOldCPlInfo->idName = applets[i].idName;
	    lpOldCPlInfo->idInfo = applets[i].idInfo;
            lpOldCPlInfo->lData = (LONG)i;
	    return TRUE;

        case CPL_NEWINQUIRE:
	    
            lpCPlInfo = (LPNEWCPLINFO)lParam2;

	    i = 0;

	    lpCPlInfo->hIcon = LoadIcon(hInst, MAKEINTRESOURCE(applets[i].idIcon));
	    if(!LoadString(hInst, applets[i].idName, lpCPlInfo->szName, sizeof(lpCPlInfo->szName)))
		lpCPlInfo->szName[0] = 0;
	    if(!LoadString(hInst, applets[i].idInfo, lpCPlInfo->szInfo, sizeof(lpCPlInfo->szInfo)))
		lpCPlInfo->szInfo[0] = 0;

            lpCPlInfo->dwSize = sizeof(NEWCPLINFO);
            lpCPlInfo->lData = (LONG)i;
            lpCPlInfo->dwHelpContext = applets[i].dwContext;
            lstrcpy(lpCPlInfo->szHelpFile, applets[i].pszHelp);

	    return TRUE;

        case CPL_DBLCLK:
            RunApplet(hWnd, (int)lParam2);
            break;

        case CPL_EXIT:
	    iInitCount--;
	    if (!iInitCount)
	        TermWin386();
            break;

        default:
            break;
    }
    return 0L;
}


void FAR PASCAL RunApplet(HWND hwnd, int cmd)
{
  FARPROC lpproc;

  dwContext = applets[cmd].dwContext;
  if (lpproc = MakeProcInstance((FARPROC) Win386Dlg, hInst))
    {
      DialogBox(hInst, MAKEINTRESOURCE(DLG_WIN386), hwnd, lpproc);
      FreeProcInstance(lpproc);
    }
}


void FAR PASCAL CPHelp(HWND hwnd)
{
  WinHelp(hwnd, szWin386Hlp, HELP_CONTEXT, dwContext);
}
