
/************************************************************************/

/*
**	Copyright (C) Microsoft Corporation 1985-1991. All rights reserved.
**
**	Title: config.c - Multimedia Systems Media Control Interface 
**	waveform audio driver for RIFF wave files.
**
**	Version:	1.00
**
**	Date:		18-Apr-1990
**
**	Author:		ROBWI
*/

/************************************************************************/

#include <windows.h>
#include <mmsystem.h>
#include <mmddk.h>
#include "mciwave.h"
#include "config.h"

/************************************************************************/

#define	MAXINIDRIVER	132

PRIVATE	SZCODE aszNULL[] = "";
PRIVATE	SZCODE aszSystemIni[] = "system.ini";
PRIVATE	SZCODE aszWordFormat[] = "%u";
PRIVATE	SZCODE aszTailWordFormat[] = " %u";

/************************************************************************/
/*
@doc	INTERNAL MCIWAVE

@func	SSZ | GetTail |
	This function returns a pointer into the given string at the
	first non-blank character after the current word.  If it fails to find
	a second word, a pointer to the terminating NULL character is returned.

@parm	SSZ | ssz |
	Points to the string whose tail is to be returned.

@rdesc	Returns a pointer into the string passed.
*/

PRIVATE	SSZ PASCAL NEAR GetTail(
	SSZ	ssz)
{
	while (*ssz && *ssz != ' ') 
		ssz++;
	while (*ssz == ' ')
		ssz++ ;
	return ssz;
}

/************************************************************************/
/*
@doc	INTERNAL MCIWAVE

@func	WORD | GetCmdParm |
	This function retrieves the current audio buffers parameter using
	the INI strings contained in the configuration block.  The audio
	buffers parameter is a number included in the INI entry for this
	driver as a parameter.

@parm	<t>LPDRVCONFIGINFO<d> | lpdci |
	Points to the driver configuration information passed to the
	dialog creation function.

@rdesc	Returns the current audio buffers.
*/

PRIVATE	WORD PASCAL NEAR GetCmdParm(
	LPDRVCONFIGINFO	lpdci)
{
	char	aszDriver[MAXINIDRIVER];

	if (GetPrivateProfileString(lpdci->lpszDCISectionName, lpdci->lpszDCIAliasName, aszNULL,  aszDriver, sizeof(aszDriver), aszSystemIni))
		aszDriver[sizeof(aszDriver) - 1] = '\0';
	else
		*aszDriver = '\0';
	return GetAudioSeconds(GetTail((SSZ)aszDriver));
}

/************************************************************************/
/*
@doc	INTERNAL MCIWAVE

@func	WORD | PutCmdParm |
	This function saves the current audio buffers parameter using
	the INI strings contained in the configuration block.

@parm	<t>LPDRVCONFIGINFO<d> | lpdci |
	Points to the driver configuration information passed to the
	dialog creation function.

@parm	WORD | wSeconds |
	Contains the audio buffer seconds parameter to save.

@rdesc	Nothing.
*/

PRIVATE	VOID PASCAL NEAR PutCmdParm(
	LPDRVCONFIGINFO	lpdci,
	WORD	wSeconds)
{
	char	aszDriver[MAXINIDRIVER];
	SSZ	sszDriverTail;

	if (GetPrivateProfileString(lpdci->lpszDCISectionName, lpdci->lpszDCIAliasName, aszNULL,  aszDriver, sizeof(aszDriver) - 6, aszSystemIni)) {
		aszDriver[sizeof(aszDriver) - 1] = '\0';
		sszDriverTail = GetTail((SSZ)aszDriver);
		wsprintf(sszDriverTail, *sszDriverTail ? aszWordFormat : aszTailWordFormat, wSeconds);
		WritePrivateProfileString(lpdci->lpszDCISectionName, lpdci->lpszDCIAliasName, aszDriver, aszSystemIni);
	}
}

/************************************************************************/
/*
@doc	INTERNAL MCIWAVE

@func	BOOL | ConfigDlgProc |
	This function is the message handle for the driver configuration
	window.

@parm	HWND | hwndDlg |
	Window handle to the dialog.

@parm	WORD | wMsg |
	Current message being sent.

@flag	WM_INITDIALOG |
	During dialog initialization, the pointer to the configuration
	parameter block is saved to a static pointer.  Note that there should
	only be a single instance of this dialog box at any one time.  The
	current audio dialog buffer seconds is set from the INI file entry.

@flag	WM_HSCROLL |
	This responds to the scroll bar by changing the currently displayed
	value of audio seconds and updating the scroll bar thumb.  To look
	nice, the count and scroll bar are only updated if the value actually
	changes.  Note that the error return for GetDlgItemInt is not checked
	because it is initially set to an integer value, so it is always
	valid.

@flag	WM_CLOSE |
	If the close box is used, cancel the dialog, returning DRVCNF_CANCEL.

@flag	WM_COMMAND |
	If the message is being sent on behalf of the OK button, the current
	audio seconds value is saved, and the dialog is terminated, returning
	the DRVCNF_OK value to the driver entry.  Note that the error return for
	GetDlgItemInt is not checked because it is initially set to an integer
	value, so it is always valid.  If the message is being sent on behalf
	of the Cancel button, the dialog is terminated returning the
	DRVCNF_CANCEL value.

@parm	WPARAM | wParam |
	Message parameter.

@parm	LPARAM | lParam |
	Message parameter.

@rdesc	Depends on the message sent.
*/
 
PUBLIC	BOOL PASCAL EXPORT ConfigDlgProc(
	HWND	hwndDlg,
	WORD	wMsg,
	WPARAM	wParam,
	LPARAM	lParam)
{
	WORD	wSeconds;
	WORD	wNewSeconds;
	BOOL	fTranslated;
	HWND	hwndItem;
	static LPDRVCONFIGINFO	lpdci;

	switch (wMsg) {
	case WM_INITDIALOG:
		lpdci = (LPDRVCONFIGINFO)lParam;
		wSeconds = GetCmdParm(lpdci);
		hwndItem = GetDlgItem(hwndDlg, IDSCROLL);
		SetScrollRange(hwndItem, SB_CTL, MinAudioSeconds, MaxAudioSeconds, FALSE);
		SetScrollPos(hwndItem, SB_CTL, wSeconds, FALSE);
		SetDlgItemInt(hwndDlg, IDCOUNT, wSeconds, FALSE);
		break;
	case WM_HSCROLL:
		wSeconds = GetDlgItemInt(hwndDlg, IDCOUNT, &fTranslated, FALSE);
		hwndItem = (HWND)HIWORD(lParam);
		switch ((WORD)wParam) {
		case SB_PAGEDOWN:
		case SB_LINEDOWN:
			wNewSeconds = min(MaxAudioSeconds, wSeconds + 1);
			break;
		case SB_PAGEUP:
		case SB_LINEUP:
			wNewSeconds = max(MinAudioSeconds, wSeconds - 1);
			break;
		case SB_TOP:
			wNewSeconds = MinAudioSeconds;
			break;
		case SB_BOTTOM:
			wNewSeconds = MaxAudioSeconds;
			break;
		case SB_THUMBPOSITION:
		case SB_THUMBTRACK:
			wNewSeconds = LOWORD(lParam);
			break;
		default:
			return FALSE;
		}
		if (wNewSeconds != wSeconds) {
			SetScrollPos(hwndItem, SB_CTL, wNewSeconds, TRUE);
			SetDlgItemInt(hwndDlg, IDCOUNT, wNewSeconds, FALSE);
		}
		break;
	case WM_CLOSE:
		EndDialog(hwndDlg, DRVCNF_CANCEL);
		break;
	case WM_COMMAND:
		switch ((WORD)wParam) {
		case IDOK:
			PutCmdParm(lpdci, GetDlgItemInt(hwndDlg, IDCOUNT, &fTranslated, FALSE));
			EndDialog(hwndDlg, DRVCNF_OK);
			break;
		case IDCANCEL:
			EndDialog(hwndDlg, DRVCNF_CANCEL);
			break;
		}
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

/************************************************************************/
/*
@doc	INTERNAL MCIWAVE

@func	int | Config |
	This function creates the configuration dialog, and returns the
	value from dialog box call.

@parm	HWND | hwnd |
	Contains the handle of what is to be the parent of the dialog.

@parm	<t>LPDRVCONFIGINFO<d> | lpdci |
	Points to the driver configuration information passed to the
	configuration message.

@parm	HINSTANCE | hInstance |
	Contains a handle to the module in which the dialog is stored.

@rdesc	Returns the dialog box call function return.
*/

PUBLIC	int PASCAL FAR Config(
	HWND	hwnd,
	LPDRVCONFIGINFO	lpdci,
	HINSTANCE	hInstance)
{
	return DialogBoxParam(hInstance, MAKEINTRESOURCE(IDD_CONFIG), hwnd, ConfigDlgProc, (LPARAM)lpdci);
}

/************************************************************************/
