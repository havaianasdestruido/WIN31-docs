/*---------------------------------------------------------------------------
 |   WINVER.C - Windows Version program					      
 |                                                                             
 |   History:                                                                  
 |	03/08/89 Toddla     Created					      
 |                                                                             
 *--------------------------------------------------------------------------*/

#include <windows.h>
#include "winver.h"

BOOL FAR PASCAL AppDlgProc (HWND hwnd, unsigned uiMessage, WORD wParam, LONG lParam);

BOOL FAR PASCAL AppDlgProc (hwnd, uiMessage, wParam, lParam)
    HWND     hwnd;
    unsigned uiMessage;
    WORD     wParam;
    long     lParam;
{
    switch (uiMessage) {
	case WM_COMMAND:
	    EndDialog(hwnd,TRUE);
	    break;

	case WM_INITDIALOG:
	    SetDlgItemText(hwnd, ID_WINVER, (LPSTR)lParam);
	    return TRUE;
    }
    return FALSE;
}

/*----------------------------------------------------------------------------*\
|   WinMain( hInst, hPrev, lpszCmdLine, cmdShow )			       |
|                                                                              |
|   Description:                                                               |
|       The main procedure for the App.  After initializing, it just goes      |
|       into a message-processing loop until it gets a WM_QUIT message         |
|       (meaning the app was closed).                                          |
|                                                                              |
|   Arguments:                                                                 |
|	hInst		instance handle of this instance of the app	       |
|	hPrev		instance handle of previous instance, NULL if first    |
|       lpszCmdLine     ->null-terminated command line                         |
|       cmdShow         specifies how the window is initially displayed        |
|                                                                              |
|   Returns:                                                                   |
|       The exit code as specified in the WM_QUIT message.                     |
|                                                                              |
\*----------------------------------------------------------------------------*/
int PASCAL WinMain( hInst, hPrev, fpcCmdLine, iCmdShow )
    HANDLE  hInst, hPrev;
    LPSTR   fpcCmdLine;
    int     iCmdShow;
{
    static char szDebug[]	= "DEBUG ";
    static char szNull[]	= "";

    WORD    wVer;
    PSTR    pDescription;
    LONG    dwWF;
    char    cSubVersion='\0';
    short   nSubVersion;
    char    szVersion[MaxLenVersion];
    char    szVersionF[MaxLenFormat];
    char    szDescription[MaxLenDescription];

    if (hPrev) {
	return FALSE;
    }

    wVer = GetVersion();

    dwWF = GetWinFlags();
    

//  if (dwWF & WF_PMODE) {
    	if (dwWF & WF_WIN286) {
                LoadString(hInst,IDS_StdMode,szDescription,MaxLenDescription);
	} else {
                LoadString(hInst,IDS_EnhMode,szDescription,MaxLenDescription);
	}
/*  } else { Since we don't run Real mode any more, this is not used.
    	if (dwWF & WF_LARGEFRAME) {
                LoadString(hInst,IDS_LgEMSMode,szDescription,MaxLenDescription);
	} else if (dwWF & WF_SMALLFRAME) {
                LoadString(hInst,IDS_SmEMSMode,szDescription,MaxLenDescription);
	} else {
                LoadString(hInst,IDS_RealMode,szDescription,MaxLenDescription);
	}
    }
*/

    if (HIBYTE(wVer) == 1)
    {
        cSubVersion='a';
        nSubVersion=0;
    }
    else
        nSubVersion=HIBYTE(wVer);

    LoadString(hInst,IDS_VersionF,szVersionF,MaxLenFormat);
    wsprintf(szVersion, szVersionF, (LPSTR)szDescription,
	GetSystemMetrics(SM_DEBUG) ? (LPSTR)szDebug : (LPSTR)szNull,
	LOBYTE(wVer), nSubVersion, cSubVersion );

    DialogBoxParam(hInst, MAKEINTRESOURCE(ID_WINVER), NULL,
	  MakeProcInstance(AppDlgProc,hInst), (LONG)(LPSTR)szVersion);

    return TRUE;
}
