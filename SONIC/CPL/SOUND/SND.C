
/*
** SND.C
**
** Sound applet for the Control Panel.
**
*/
 
#include <windows.h>
#include <mmsystem.h>
#include <cpl.h>
#include <cphelp.h>
#include "snd.h"

/*---------------------------------------------------------------------------*/

// stuff in DOS.ASM
extern	int NEAR PASCAL DosCwd(LPSTR lszDir);
extern	int NEAR PASCAL DosChDir(LPSTR lszDir);

/*---------------------------------------------------------------------------*/

#define	STRSIZ	128	// maximum size of a string or filename
#define	MAXINI	4096	// max size of all ini keys in [sounds] section
#define	SLASH(c)	((c) == '/' || (c) == '\\')

/*
 *  DLGOPEN private definitions
 */
#define	ATTRFILELIST	0x0000	// include files only
#define	ATTRDIRLIST	0xC010	// directories and drives ONLY

/*---------------------------------------------------------------------------*/

static	SZCODE aszNull[] = "";
static	SZCODE aszDirSeparator[] = "\\";
static	SZCODE aszSounds[] = "sounds";
static	SZCODE aszNewSoundFormat[] = "%s=%s,%s";
static	SZCODE aszCurrentDir[] = ".";
static	SZCODE aszFileFilter[] = "*.wav";
static	char aszAllFiles[] = "*.*";	// this is written on by DlgDirList()
static	BOOL fSndPlaySound;
static	BOOL fIniChanged;

/*---------------------------------------------------------------------------*/
static	VOID PASCAL NEAR CPHelp(
	HWND	hwnd,
	DWORD	dContext)
{
	WinHelp(hwnd, aszSoundHlp, HELP_CONTEXT, dContext);
}

/*---------------------------------------------------------------------------*/
static	LPSTR PASCAL NEAR FindDescription(
	LPSTR	lszEntry)
{
	for (; *lszEntry && *lszEntry != ' ' && *lszEntry != '\t' && *lszEntry != ','; lszEntry++)
		;
	if (*lszEntry) {
		BOOL	fComma;

		fComma = (*lszEntry == ',');
		*lszEntry = (char)0;
		for (lszEntry++; *lszEntry == ' ' || *lszEntry == '\t'; lszEntry++)
			;
		if (!fComma && (*lszEntry == ',')) {
			for (lszEntry++; *lszEntry == ' ' || *lszEntry == '\t'; lszEntry++)
				;
		}
	}
	return lszEntry;
}

/*---------------------------------------------------------------------------*/
static	VOID PASCAL NEAR GetSoundEntry(
	HWND	hwnd,
	int	iListEntry,
	LPSTR	lszEvent,
	LPSTR	lszFile,
	LPSTR	lszDescription)
{
	hwnd = GetDlgItem(hwnd, LB_NAMES);
	if (iListEntry == -1)
		iListEntry = (int)(LONG)SendMessage(hwnd, LB_GETCURSEL, (WPARAM)0, (LPARAM)0);
	if (iListEntry == LB_ERR) {
		if (lszEvent)
			*lszEvent = (char)0;
		if (lszFile)
			*lszFile = (char)0;
		if (lszDescription)
			*lszDescription = (char)0;
	} else {
		char	aszBuffer[2*STRSIZ];
		LPSTR	lszCur;
		LPSTR	lszStart;

		lstrcpy(aszBuffer, (PSTR)(UINT)(DWORD)SendMessage(hwnd, LB_GETITEMDATA, (WPARAM)iListEntry, (LPARAM)0));
		for (lszCur = aszBuffer; *lszCur != '='; lszCur++)
			;
		*lszCur = (char)0;
		if (lszEvent)
			lstrcpy(lszEvent, aszBuffer);
		lszStart = ++lszCur;
		lszCur = FindDescription(lszCur);
		if (lszFile) {
			if (!lstrcmpi(lszStart, aszNoSound))
				*lszFile = (char)0;
			else
				lstrcpy(lszFile, lszStart);
		}
		if (lszDescription) {
			if (!*lszCur)
				lszCur = aszBuffer;
			lstrcpy(lszDescription, lszCur);
		}
	}
}

/*---------------------------------------------------------------------------*/
static	BOOL PASCAL NEAR QualifyFileName(
	LPSTR	lszFile)
{
	OFSTRUCT	of;
	UINT	uiErrMode;
	BOOL	fReturn;

	uiErrMode = SetErrorMode(SEM_FAILCRITICALERRORS);
	if (OpenFile(lszFile, &of, OF_EXIST | OF_SHARE_DENY_NONE | OF_READ) != HFILE_ERROR) {
		OemToAnsi(of.szPathName, lszFile);
		fReturn = TRUE;
	} else
		fReturn = FALSE;
	SetErrorMode(uiErrMode);
	return fReturn;
}

/*---------------------------------------------------------------------------*/
static	LPSTR PASCAL NEAR FileName(
	LPCSTR	lszPath)
{
	LPCSTR	lszCur;

	for (lszCur = lszPath + lstrlen(lszPath); lszCur >= lszPath && !SLASH(*lszCur) && *lszCur != ':'; lszCur--)
		;
	return (LPSTR)(lszCur + 1);
}

/*---------------------------------------------------------------------------*/
static	VOID PASCAL NEAR StripPathName(
	LPSTR	lszPath)
{
	LPSTR	lszCur;

	lszCur = FileName(lszPath);
	if (lszCur > lszPath + 1 && SLASH(lszCur[-1]) && lszCur[-2] != ':')
		lszCur--;
	*lszCur = (char)0;
}

/*---------------------------------------------------------------------------*/
//  show the filename associated with a sound
static	BOOL PASCAL NEAR FillDirBox(
	HWND	hwnd,
	LPSTR	lszDir)
{
	char	aszCWD[STRSIZ];
	char	aszNewCWD[STRSIZ];
	int	iDirLen;

	// remove the stupid trailing '/'
	iDirLen = lstrlen(lszDir) - 1;
	if (SLASH(lszDir[iDirLen]) && lszDir[iDirLen - 1] != ':')
		lszDir[iDirLen] = (char)0;
	DosCwd(aszCWD);
	if (DosChDir(lszDir) || DosCwd(aszNewCWD)) {
		DosChDir(aszCWD);
		return FALSE;
	} else {
		HWND	hwndFiles;

		hwndFiles = GetDlgItem(hwnd, LB_FILES);
		if (!(int)(LONG)SendMessage(hwndFiles, LB_GETCOUNT, (WPARAM)0, (LPARAM)0) || lstrcmpi(aszNewCWD, aszCWD)) {
			/* Fill directory listbox from current directory */
			SetWindowRedraw(hwndFiles, FALSE);
			DlgDirList(hwnd, aszAllFiles, LB_FILES, ID_DIR, ATTRDIRLIST);
			SendMessage(hwndFiles, LB_DIR, (WPARAM)ATTRFILELIST, (LPARAM)(LPCSTR)aszFileFilter);
			SetWindowRedraw(hwndFiles, TRUE);
			SendMessage(hwndFiles, LB_ADDSTRING, (WPARAM)0, (LPARAM)(LPCSTR)aszNoSound);
		}
		return TRUE;
	}
}

/*---------------------------------------------------------------------------*/
// Enable or Disable the test button, file and sound displays
static	VOID PASCAL NEAR EnablePlay(
	HWND	hwnd)
{
	char	aszFile[STRSIZ];
	int	iSelection;
	BOOL	fDirectory;
	HWND	hwndFiles;

	hwndFiles = GetDlgItem(hwnd, LB_FILES);
	iSelection = (int)(LONG)SendMessage(hwndFiles, LB_GETCURSEL, (WPARAM)0, (LPARAM)0);
	GetSoundEntry(hwnd, -1, NULL, aszFile, NULL);
	if (!(fDirectory = DlgDirSelect(hwnd, aszFile, LB_FILES))) {
		UINT	uLength;

		uLength = lstrlen(aszFile) - 1;
		if (aszFile[uLength] == '.')
			aszFile[uLength] = (char)0;
	}
	EnableWindow(GetDlgItem(hwnd, ID_PLAY), fSndPlaySound && !fDirectory && (iSelection != LB_ERR) && *aszFile && lstrcmp(aszFile, aszNoSound));
	// enable disable the listboxes
	EnableWindow(GetDlgItem(hwnd, LB_NAMES), fSndPlaySound);
	EnableWindow(hwndFiles, fSndPlaySound);
	EnableWindow(GetDlgItem(hwnd, LB_NAMESSTATIC), fSndPlaySound);
	EnableWindow(GetDlgItem(hwnd, LB_FILESSTATIC), fSndPlaySound);
}

/*---------------------------------------------------------------------------*/
//  show the filename associated with a sound, optionally selecting it.
static	VOID PASCAL NEAR ShowSound(
	HWND	hwnd,
	int	i)
{
	char	aszFile[STRSIZ];

	if (i != -1)
		SendDlgItemMessage(hwnd, LB_NAMES, LB_SETCURSEL, (WPARAM)i, (LPARAM)0);
	GetSoundEntry(hwnd, i, NULL, aszFile, NULL);
	if (QualifyFileName(aszFile)) {
		StripPathName(aszFile);
		if (FillDirBox(hwnd, aszFile)) {
			GetSoundEntry(hwnd, i, NULL, aszFile, NULL);
			SendDlgItemMessage(hwnd, LB_FILES, LB_SELECTSTRING, (WPARAM)-1, (LPARAM)FileName(aszFile));
		} else
			SendDlgItemMessage(hwnd, LB_FILES, LB_SELECTSTRING, (WPARAM)-1, (LPARAM)(LPCSTR)aszNoSound);
	} else {
		FillDirBox(hwnd, aszCurrentDir);
		SendDlgItemMessage(hwnd, LB_FILES, LB_SELECTSTRING, (WPARAM)-1, (LPARAM)(LPCSTR)aszNoSound);
	}
	EnablePlay(hwnd);
}

/*---------------------------------------------------------------------------*/
// play the filename associated with a sound
static	VOID PASCAL NEAR PlaySound(
	HWND	hwnd,
	int	i)
{
//!!	GetSoundEntry(hwnd, i, NULL, aszFile, NULL);
	if (fSndPlaySound) {
		char	aszFile[STRSIZ];
		BOOL	fPlayed;
		HCURSOR	hcur;

		DlgDirSelect(hwnd, aszFile, LB_FILES);
		hcur = SetCursor(LoadCursor(NULL, IDC_WAIT));
		fPlayed = sndPlaySound(aszFile, SND_ASYNC | SND_NODEFAULT);
		SetCursor(hcur);
		// The sound did not play, tell the user.
		if (!fPlayed)
			MessageBox(hwnd, aszErrorPlayMessage, aszErrorPlayTitle, MB_OK);
	}
}

/*---------------------------------------------------------------------------*/
static	VOID PASCAL NEAR NewSound(
	HWND	hwnd,
	LPCSTR	lszEvent,
	LPCSTR	lszFile,
	LPCSTR	lszDescription)
{
	PSTR	szEntry;
	int	iSound;
	int	iNewSound;

	hwnd = GetDlgItem(hwnd, LB_NAMES);
	iSound = (int)(LONG)SendMessage(hwnd, LB_FINDSTRING, (WPARAM)-1, (LPARAM)lszDescription);
	if (iSound == LB_ERR)
		iNewSound = (int)(DWORD)SendMessage(hwnd, LB_ADDSTRING, (WPARAM)0, (LPARAM)lszDescription);
	else {
		LocalFree((HLOCAL)(UINT)(DWORD)SendMessage(hwnd, LB_GETITEMDATA, (WPARAM)iSound, (LPARAM)0));
		iNewSound = iSound;
	}
	szEntry = (PSTR)LocalAlloc(LMEM_FIXED, lstrlen(lszEvent) + lstrlen(lszFile) + lstrlen(lszDescription) + 3);
	wsprintf(szEntry, aszNewSoundFormat, lszEvent, lszFile, lszDescription);
	SendMessage(hwnd, LB_SETITEMDATA, (WPARAM)iNewSound, MAKELPARAM(szEntry, 0));
	if (iSound == LB_ERR)
		SendMessage(hwnd, LB_SETCURSEL, (WPARAM)iNewSound, (LPARAM)0);
}

/*---------------------------------------------------------------------------*/
// change the file associated with a sound
static	VOID PASCAL NEAR ChangeSound(
	HWND	hwnd,
	int	iSound,
	LPSTR	lszFile)
{
	char	aszName[STRSIZ];
	char	aszDescription[STRSIZ];

	if (!QualifyFileName(lszFile))
		lszFile = aszNull;
	GetSoundEntry(hwnd, iSound, aszName, NULL, aszDescription);
	if (*aszName)
		NewSound(hwnd, aszName, lszFile, aszDescription);
}

/*---------------------------------------------------------------------------*/
// write out a new [sounds] section
static	VOID PASCAL NEAR WriteSounds(
	HWND	hwnd)
{
	int	iSound;
	int	iTotalSounds;

	hwnd = GetDlgItem(hwnd, LB_NAMES);
	iTotalSounds = (int)(LONG)SendMessage(hwnd, LB_GETCOUNT, (WPARAM)0, (LPARAM)0);
	// delete the whole section;
	WriteProfileString(aszSounds, NULL, NULL);
	for (iSound = 0; iSound < iTotalSounds; iSound++) {
		PSTR	szBuffer;
		PSTR	szCur;

		szBuffer = (PSTR)(UINT)(DWORD)SendMessage(hwnd, LB_GETITEMDATA, (WPARAM)iSound, (LPARAM)0);
		for (szCur = szBuffer; *szCur != '='; szCur++)
			;
		*szCur = (char)0;
		WriteProfileString(aszSounds, szBuffer, szCur + 1);
	}
	SendMessage(HWND_BROADCAST, WM_WININICHANGE, (WPARAM)0, (LPARAM)(LPCSTR)aszSounds);
}

/*---------------------------------------------------------------------------*/
static	VOID PASCAL NEAR ControlMessage(
	HWND	hwnd,
	WPARAM	wParam,
	LPARAM	lParam)
{
	switch ((UINT)wParam) {
	HWND	hwndFocus;

	case IDH_CHILD_SND:
		CPHelp(hwnd, dwContext);
		break;
	case IDOK:
		if ((hwndFocus = GetFocus()) && (GetDlgCtrlID(hwndFocus) == LB_FILES))
			PostMessage(hwnd, WM_COMMAND, (WPARAM)LB_FILES, MAKELPARAM(hwndFocus, LBN_DBLCLK));
		else {
			HCURSOR	hcur;
			BOOL	fBeep;

			if (fIniChanged) {
				UINT	uBoxReturn;

				uBoxReturn = MessageBox(hwnd, aszWarningMessage, aszWarningTitle, MB_ICONEXCLAMATION | MB_YESNOCANCEL);
				if (uBoxReturn == IDCANCEL)
					break;
				if (uBoxReturn == IDNO) {
					PostMessage(hwnd, WM_COMMAND, (WPARAM)IDCANCEL, MAKELPARAM(GetDlgItem(hwnd, IDCANCEL), BN_CLICKED));
					break;
				}
			}
			hcur = SetCursor(LoadCursor(NULL, IDC_WAIT));
			sndPlaySound(NULL, 0);   // tell MMSYSTEM to flush cached sounds
			WriteSounds(hwnd);
			SystemParametersInfo(SPI_GETBEEP, 0, &fBeep, 0);
			if (fBeep != (BOOL)IsDlgButtonChecked(hwnd, ID_BEEP))
				SystemParametersInfo(SPI_SETBEEP, !fBeep, NULL, SPIF_UPDATEINIFILE | SPIF_SENDWININICHANGE);
			SetCursor(hcur);
			EndDialog(hwnd, TRUE);
		}
		break;
	case IDCANCEL:
		sndPlaySound(NULL, 0); // Shut up and flush if the dialog exits
		EndDialog(hwnd, FALSE);
		break;
	case ID_PLAY:
		PlaySound(hwnd, -1);
		break;
	case ID_BEEP:
		break;
	case LB_NAMES:
		switch(HIWORD(lParam)) {
		case LBN_SELCHANGE:
			ShowSound(hwnd, -1);
			break;
		case LBN_DBLCLK:
			if (IsWindowEnabled(GetDlgItem(hwnd, ID_PLAY)))
				PostMessage(hwnd, WM_COMMAND, (WPARAM)ID_PLAY, (LPARAM)0);
			break;
		}
		break;
	case LB_FILES:
		switch(HIWORD(lParam)) {
		char	aszSelection[STRSIZ];

		case LBN_SELCHANGE:
			if (!DlgDirSelect(hwnd, aszSelection, LB_FILES))
				ChangeSound(hwnd, -1, aszSelection);
			EnablePlay(hwnd);
			break;
		case LBN_DBLCLK:
			if (DlgDirSelect(hwnd, aszSelection, LB_FILES))
				FillDirBox(hwnd, aszSelection);
			else if (IsWindowEnabled(GetDlgItem(hwnd, ID_PLAY)))
				PostMessage(hwnd, WM_COMMAND, (WPARAM)ID_PLAY, (LPARAM)0);
			break;
		}
		break;
	}
}

/*---------------------------------------------------------------------------*/
static	BOOL PASCAL NEAR InitDialog(
	HWND	hwnd)
{
	char	aszBuffer[STRSIZ];
	LPSTR	lszSection;
	HGLOBAL	hgSection;
	BOOL	fBeep;

	fIniChanged = FALSE;
	GetWindowsDirectory(aszBuffer, sizeof(aszBuffer));
	DosChDir(aszBuffer);
	// fill the list box with the [sounds] section of WIN.INI;
	if ((hgSection = GlobalAlloc(GMEM_MOVEABLE, (DWORD)MAXINI)) == NULL)
		return FALSE;
	lszSection = (LPVOID)GlobalLock(hgSection);
	if (GetProfileString(aszSounds, NULL, aszNull, lszSection, MAXINI))
		for (; *lszSection; lszSection += lstrlen(lszSection) + 1) {
			LPSTR	lszDescription;

			GetProfileString(aszSounds, lszSection, aszNull, aszBuffer, sizeof(aszBuffer));
			lszDescription = FindDescription(aszBuffer);
			NewSound(hwnd, lszSection, aszBuffer, *lszDescription ? lszDescription : lszSection);
		}
	GlobalUnlock(hgSection);
	GlobalFree(hgSection);
	//  Get the beep enabled flag from USER;
	SystemParametersInfo(SPI_GETBEEP, 0, &fBeep, 0);
	CheckDlgButton(hwnd, ID_BEEP, fBeep);
	// Determine if there is a wave device;
	fSndPlaySound = waveOutGetNumDevs();
	// select the first sound;
	if ((int)(LONG)SendDlgItemMessage(hwnd, LB_NAMES, LB_GETCOUNT, (WPARAM)0, (LPARAM)0))
		ShowSound(hwnd, 0);
	else
		ShowSound(hwnd, -1);
}

/*---------------------------------------------------------------------------*/
static	VOID PASCAL NEAR Destroy(
	HWND	hwnd)
{
	int	iEvents;

	hwnd = GetDlgItem(hwnd, LB_NAMES);
	iEvents = (int)(DWORD)SendMessage(hwnd, LB_GETCOUNT, (WPARAM)0, (LPARAM)0);
	for (; iEvents--;)
		LocalFree((HLOCAL)(UINT)(DWORD)SendMessage(hwnd, LB_GETITEMDATA, (WPARAM)iEvents, (LPARAM)0));
}

/*---------------------------------------------------------------------------*/
BOOL	PASCAL FAR _loadds SoundDlg(
	HWND	hwnd,
	UINT	uMessage,
	WPARAM	wParam,
	LPARAM	lParam)
{
	switch (uMessage) {
	case WM_WININICHANGE:
		// See if someone has modified the sounds section or can't tell;
		if (!lstrcmpi((LPCSTR)lParam, aszSounds) || !*((LPCSTR)lParam))
			fIniChanged = TRUE;
		break;
	case WM_COMMAND:
		ControlMessage(hwnd, wParam, lParam);
		return TRUE;
        case WM_INITDIALOG:
		return InitDialog(hwnd);
	case WM_DESTROY:
		Destroy(hwnd);
		break;
	default:
		if (uMessage == uHelpMessage) {
			CPHelp(hwnd, dwContext);
			return TRUE;
		}
		break;
	}
	return FALSE;
}

/*---------------------------------------------------------------------------*/
