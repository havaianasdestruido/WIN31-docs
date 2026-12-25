/**********/
/* util.c */
/**********/

#define  _WINDOWS
#include <WINDOWS.H>
#include <SHELLAPI.H>

#include "main.h"
#include "res.h"
#include "pref.h"
#include "util.h"
#include "string.h"
#include "stdio.h"
#include "dos.h"

extern int dypBorder; 
extern int dxpBorder;
extern int dypCaption;
extern int dypMenu;

extern char szClass[cchNameMax];
extern char szWindowTitle[cchNameMax];
extern char szTime[cchNameMax];
extern char szDefaultName[cchNameMax];
extern char szHelpFileName[cchNameMax];

extern HANDLE hInst;
extern HWND   hwndMain;
extern HMENU  hMenu;

extern BOOL fEGA;
extern BOOL fAllowColor;
extern PREF Preferences;


/*
* 3.1 will use the standard Help.About dialog box from shell.dll...
void FAR PASCAL AboutWEP(HWND hwnd, HICON hicon, LPSTR lpTitle, LPSTR lpCredit);
*/

int rand(void);
void srand(int);


/****** R N D ******/

/* Return a random number between 0 and rndMax */

int Rnd(int rndMax)
{
	return (rand() % rndMax);
}



/****** R E P O R T  E R R ******/

/* Report and error and exit */

void ReportErr(int idErr)
{
	char szMsg[cchMsgMax];
	char szMsgTitle[cchMsgMax];

	if (idErr < ID_ERR_MAX)
		LoadString(hInst, idErr, szMsg, cchMsgMax);
	else
		{
		LoadString(hInst, ID_ERR_UNKNOWN, szMsgTitle, cchMsgMax);
		wsprintf(szMsg, szMsgTitle, idErr);
		}

	LoadString(hInst, ID_ERR_TITLE, szMsgTitle, cchMsgMax);

	MessageBox(NULL, szMsg, szMsgTitle, MB_OK | MB_ICONHAND);
}


/****** L O A D  S Z ******/

void LoadSz(int id, char * sz)
{
	if (LoadString(hInst, id, (LPSTR) sz, cchMsgMax) == 0)
		ReportErr(1001);
}



/****** I N I T  C O N S T ******/

void InitConst(void)
{
	srand(LOWORD(GetCurrentTime()));

	LoadSz(ID_GAMENAME, szClass);
	LoadSz(ID_GAMETITLE, szWindowTitle);
	LoadSz(ID_MSG_SEC,  szTime);
	LoadSz(ID_NAME_DEFAULT, szDefaultName);
        LoadSz(ID_HELPFILE, szHelpFileName);
	
	fEGA = GetSystemMetrics(SM_CYSCREEN) < 351;
	{
	HDC hDC = GetDC(GetDesktopWindow());
	fAllowColor = (GetDeviceCaps(hDC, NUMCOLORS) > 2);
	ReleaseDC(GetDesktopWindow(),hDC);
	}

	dypCaption = GetSystemMetrics(SM_CYCAPTION) + 1;
	dypMenu    = GetSystemMetrics(SM_CYMENU)    + 1;
	dypBorder  = GetSystemMetrics(SM_CYBORDER)  + 1;
	dxpBorder  = GetSystemMetrics(SM_CXBORDER)  + 1;
}



/* * * * * *  M E N U S  * * * * * */

/****** C H E C K  E M ******/

void CheckEm(int idm, BOOL fCheck)
{
	CheckMenuItem(hMenu, idm, fCheck ? MF_CHECKED : MF_UNCHECKED);
}

/****** S E T  M E N U  B A R ******/

void SetMenuBar(int fActive)
{
	Preferences.fMenu = fActive;
	FixMenus();
	SetMenu(hwndMain, FMenuOn() ? hMenu : NULL);
 	AdjustWindow(fResize);
}


/****** D O  A B O U T ******/

void DoAbout(void)
{
	char szVersion[cchMsgMax];
	char szCredit[cchMsgMax];

	LoadSz(ID_MSG_VERSION, szVersion);
	LoadSz(ID_MSG_CREDIT,  szCredit);

        ShellAbout(hwndMain, szVersion, szCredit, 
                   LoadIcon(hInst, MAKEINTRESOURCE(ID_ICON_MAIN)));

//	AboutWEP(hwndMain, LoadIcon(hInst, MAKEINTRESOURCE(ID_ICON_MAIN)),
//	  szVersion, szCredit);
}


/****** D O  H E L P ******/

void DoHelp(WORD wCommand, LONG lParam)
{
    switch(wCommand)
    {
        case HELP_INDEX:
        case HELP_PARTIALKEY:
        case HELP_QUIT:
    	    WinHelp(hwndMain, szHelpFileName, wCommand, lParam);
            break;
        case HELP_HELPONHELP:
            WinHelp(hwndMain, (LPSTR)NULL, wCommand, lParam);
            break;
    }
}



/****** G E T  D L G  I N T ******/

int GetDlgInt(HWND hDlg, int dlgID, int numLo, int numHi)
{
	int num;
	BOOL fFlag;

	num = GetDlgItemInt(hDlg, dlgID, &fFlag, fFalse);

	if (num < numLo)
		num = numLo;
	else if (num > numHi)
		num = numHi;

	return num;
}

