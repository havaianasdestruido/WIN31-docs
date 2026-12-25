
#include <windows.h>
#include <mmsystem.h>
#include <cpl.h>
#include <cphelp.h>
#include "snd.h"

/*---------------------------------------------------------------------------*/

#define NUM_APPLETS 1

/*---------------------------------------------------------------------------*/

typedef	struct tagAppletInfo {
	int	idIcon;
	int	idName;
	int	idInfo;
	BOOL	bEnabled;
	DWORD	dwContext;
	PSTR	szHelp;
}	APPLET_INFO;

/*---------------------------------------------------------------------------*/

char	aszSoundHlp[24];
char	aszErrorPlayTitle[32];
char	aszErrorPlayMessage[234];
char	aszWarningTitle[64];
char	aszWarningMessage[168];
char	aszNoSound[16];
char	aszAppName[30];
DWORD	dwContext;
HINSTANCE	hInstance;
UINT	uHelpMessage;

/*---------------------------------------------------------------------------*/

static	SZCODE aszHelpMessage[] = "ShellHelp";
static	APPLET_INFO applets[NUM_APPLETS];
static	BOOL fAppletEntered;		// Only allow one applet

/*---------------------------------------------------------------------------*/

BOOL	NEAR PASCAL LibMain(
	HINSTANCE	hLibrary,
	UINT	uHeapSize,
	LPCSTR	lszCmdLine)
{
	hInstance = hLibrary;
	applets[0].idIcon = ID_ICON;
	applets[0].idName = IDS_NAME;
	applets[0].idInfo = IDS_INFO;
	applets[0].bEnabled = TRUE;
	applets[0].dwContext = IDH_CHILD_SND;
	applets[0].szHelp = aszSoundHlp;
	LoadString(hInstance, IDS_UNABLETITLE, aszErrorPlayTitle, sizeof(aszErrorPlayTitle));
	LoadString(hInstance, IDS_UNABLEMESSAGE, aszErrorPlayMessage, sizeof(aszErrorPlayMessage));
	LoadString(hInstance, IDS_WARNINGTITLE, aszWarningTitle, sizeof(aszWarningTitle));
	LoadString(hInstance, IDS_WARNINGMESSAGE, aszWarningMessage, sizeof(aszWarningMessage));
	LoadString(hInstance, IDS_NONE, aszNoSound, sizeof(aszNoSound));
	LoadString(hInstance, IDS_APPNAME, aszAppName, sizeof(aszAppName));
	LoadString(hInstance, IDS_HELPFILE, aszSoundHlp, sizeof(aszSoundHlp));
	return TRUE;
}

/*---------------------------------------------------------------------------*/

static	void NEAR PASCAL RunApplet(
	HWND	hwnd,
	WORD	cmd)
{
	if (!fAppletEntered) {
		fAppletEntered = TRUE;
		dwContext = applets[cmd].dwContext;
		DialogBox(hInstance, MAKEINTRESOURCE(DLG_SOUND), hwnd, SoundDlg);
		fAppletEntered = FALSE;
	}
}

/*---------------------------------------------------------------------------*/

LRESULT	FAR PASCAL _loadds CPlApplet(
	HWND	hwnd,
	UINT	uMessage,
	LPARAM	lParam1,
	LPARAM	lParam2)
{
	LPNEWCPLINFO	lpCPlInfo;
	int	iApplet;

	switch (uMessage) {
	case CPL_INIT:
		uHelpMessage = RegisterWindowMessage(aszHelpMessage);
		return (LRESULT)TRUE;
	case CPL_GETCOUNT:
		// second message to CPlApplet(), sent once only
		return (LRESULT)NUM_APPLETS;
	case CPL_NEWINQUIRE:
		/* third message to CPlApplet().  It is sent as many times
		   as the number of applets returned by CPL_GETCOUNT message
		*/
		/* Your DLL must contain an icon and two string resources.
		   idIcon is the icon resource ID, idName and idInfo are 
		   string resource ID's for a short name, and description.
		*/
		lpCPlInfo = (LPNEWCPLINFO)lParam2;
		iApplet = (int)(LONG)lParam1;
		lpCPlInfo->hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(applets[iApplet].idIcon));
		if (!LoadString(hInstance, applets[iApplet].idName, lpCPlInfo->szName, sizeof(lpCPlInfo->szName)))
			lpCPlInfo->szName[0] = 0;
		if(!LoadString(hInstance, applets[iApplet].idInfo, lpCPlInfo->szInfo, sizeof(lpCPlInfo->szInfo)))
			lpCPlInfo->szInfo[0] = 0;
		lpCPlInfo->lData = (LONG)iApplet;
		lpCPlInfo->dwSize = sizeof(NEWCPLINFO);
		lpCPlInfo->dwHelpContext = applets[iApplet].dwContext;
		lstrcpy(lpCPlInfo->szHelpFile, applets[iApplet].szHelp);
		return (LRESULT)TRUE;
	case CPL_DBLCLK:
		RunApplet(hwnd, (WORD)(LONG)lParam2);
		break;
	case CPL_SELECT:
		/* One of your applets has been selected.
		   lParam1 is an index from 0 to (NUM_APPLETS-1)
		   lParam2 is the lData value associated with the applet
		*/
		break;
	case CPL_STOP:
		/* Sent once for each applet prior to the CPL_EXIT msg.
		   lParam1 is an index from 0 to (NUM_APPLETS-1)
		   lParam2 is the lData value associated with the applet
		*/
		break;
	case CPL_EXIT:
		/* Last message, sent once only, before CONTROL.EXE calls
		   FreeLibrary() on your DLL.
		*/
		break;
	}
	return (LRESULT)0;

}
