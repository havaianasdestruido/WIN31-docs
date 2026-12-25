/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/*
 * APP.C
 *
 * This file contains the application's initialization code, along with
 * WinMain().
 *
 */


/* include files */

#include <windows.h>
#include "mplayer.h"
#include "sbutton.h"

/* global variables */

HANDLE  ghInst;                     /* handle to the application instance     */
HMENU   ghMenu;                     /* handle to the dialog's main menu       */
HFONT   ghfontMap;		    /* handle to the font used for drawing
                                        the track map                         */
LPSTR   gszCmdLine;		    /* string holding the command line parms  */
char    gachFileDevice[_MAX_PATH];  /* string holding the current file or
                                        device name                           */ 
HACCEL	hAccel;

SZCODE   gszRegisterPenApp[] = "RegisterPenApp"; /* Pen registration API name */ 

/* private function prototypes */

int PASCAL WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR szCmdLine, int iCmdShow);

static HHOOK	fpfnOldMsgFilter;
static HOOKPROC	fpfnMsgHook;

typedef void (FAR PASCAL *PENWINREGISTERPROC)(UINT, BOOL);

/*------------------------------------------------------+
| HelpMsgFilter - filter for F1 key in dialogs		|
|							|
+------------------------------------------------------*/
DWORD _export FAR PASCAL HelpMsgFilter(int nCode, UINT wParam, DWORD lParam)
{
  if (nCode >= 0){
	  LPMSG	msg = (LPMSG)lParam;
	  
	  if ((msg->message == WM_KEYDOWN) && (msg->wParam == VK_F1))
		  SendMessage(ghwndApp, WM_COMMAND, (WPARAM)IDM_INDEX, 0L);
  }
  return DefHookProc(nCode, wParam, lParam, &fpfnOldMsgFilter);
}

/*
 * WinMain(hInst, hPrev, szCmdLine, iCmdShow)
 * 
 * This is the main procedure for the application.  It performs initialization
 * and then enters a message-processing loop, where it remains until it
 * receives a WM_QUIT message (meaning the app was closed). This function
 * always returns TRUE..
 *
 */

int PASCAL WinMain(hInst, hPrev, szCmdLine, iCmdShow)

HINSTANCE  hInst;      /* handle to the current instance of the application      */
HINSTANCE  hPrev;      /* handle to the previous instance of the application     */
LPSTR   szCmdLine;  /* null-terminated string holding the command line params */
int     iCmdShow;   /* integer indicating how the window should be initially
                       displayed                                              */
{
    DLGPROC     fpfn;   /* far pointer used for creating the main dialog box  */
    MSG         rMsg;   /* variable used for holding a message */
    HWND        hDlg;   /* handle to the dialog box */

    /* call the Pen Windows extensions to allow them to subclass our
       edit controls if they so wish
    */

    PENWINREGISTERPROC	lpfnRegisterPenApp;

    lpfnRegisterPenApp = (PENWINREGISTERPROC)GetProcAddress((HINSTANCE)GetSystemMetrics(SM_PENWINDOWS),gszRegisterPenApp);

    if (lpfnRegisterPenApp)
	(*lpfnRegisterPenApp)(1, TRUE);

    if (!AppInit(hInst,hPrev,szCmdLine))
	return FALSE;
  
    /* setup the message filter to handle grabbing F1 for this task */
    fpfnMsgHook = (HOOKPROC)MakeProcInstance((FARPROC)HelpMsgFilter, ghInst);
    fpfnOldMsgFilter = SetWindowsHook(WH_MSGFILTER, fpfnMsgHook);

    fpfn = (DLGPROC)MakeProcInstance((FARPROC) MPlayerDlgProc, ghInst);

    /* Now create and display the dialog box */
#if 1
    hDlg = CreateDialogParam(ghInst,MAKEINTRESOURCE(MPLAYERBOX),NULL,fpfn,iCmdShow);
////ShowWindow(hDlg,iCmdShow);

    ghMenu = GetMenu(hDlg);

    /* Polling messages from event queue */

    while (GetMessage(&rMsg, NULL, 0, 0)) {

	/* Hack: post END_SCROLL messages with lParam == -1 */
	
        if ((rMsg.hwnd==hDlg) || (rMsg.hwnd && GetParent(rMsg.hwnd)==hDlg)) {
		
	    if (rMsg.message == WM_KEYDOWN || rMsg.message == WM_KEYUP) 
		switch(rMsg.wParam)
		{ 
		
			case VK_UP:
			case VK_LEFT:
			case VK_DOWN:
			case VK_RIGHT:
			case VK_NEXT:
			case VK_PRIOR:
			case VK_HOME:
			case VK_END:
			    rMsg.hwnd = ghwndSB;    
		
			default:
			    break;
		}
	}

        if (IsWindow(hDlg)) {
            if (TranslateAccelerator(hDlg, hAccel, &rMsg))
                continue;

            if (IsDialogMessage(hDlg,&rMsg))
                continue;
        }

	TranslateMessage(&rMsg);
	DispatchMessage(&rMsg);
    }
#else
    DialogBoxParam(ghInst,MAKEINTRESOURCE(MPLAYERBOX),NULL,fpfn,iCmdShow);
#endif
    ghwndApp = NULL;
    FreeProcInstance((FARPROC)fpfn);

    /* Delete the track map font that we created earlier. */

    if (ghfontMap != NULL) {
        DeleteObject(ghfontMap);
        ghfontMap = NULL;
    }
    
    /* if the message hook was installed, remove it and free */
    /* up our proc instance for it.			   */
    if (fpfnOldMsgFilter){
	UnhookWindowsHook(WH_MSGFILTER, fpfnMsgHook);
	FreeProcInstance((FARPROC)fpfnMsgHook);
    }
    
    ControlCleanup();
    /* End of program */
	
    if (lpfnRegisterPenApp)
        (*lpfnRegisterPenApp)(1, FALSE);

    return((int)rMsg.wParam);
}
