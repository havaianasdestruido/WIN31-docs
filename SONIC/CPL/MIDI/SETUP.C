
/*
 * SETUP.C
 *
 * Copyright (C) 1990 Microsoft Corporation.
 *
 * Edit setups dialog box and support functions.
 */
 
#include "preclude.h"
#include <windows.h>
#include <string.h>
#include <mmsystem.h>
#include "midimap.h"
#include "midi.h"
#include "cphelp.h"
#include "extern.h"

BOOL FAR PASCAL _loadds	FSetupEnumPortsFunc(LPSTR, LPSTR, DWORD);

#define	PAL_SHOW		0	// show active line
#define	PAL_HIDE		1	// hide active line

#define	PSF_REDRAW		0x0001	// redraw where line used to be
#define	PSF_SHOWIFHIDDEN	0x0002	// show line if hidden

#define	BTN3S_UNCHECK		0	// uncheck a 3-state button
#define	BTN3S_CHECK		1	// check a 3-state button
#define	BTN3S_GRAY		2	// gray a 3-state button

#define	DEF_SETUP_ROWS		16	// number of default setup rows

static HGLOBAL	hSetup;			// Setup handle
static HWND	hPortList,		// invalid port list box ctrl handle
		hPortCombo,		// port combo-box ctrl handle
		hPatchCombo;		// patch combo-box ctrl handle
static int	nPorts,			// number of ports available
		nPatches,		// number of user-defined patchmaps
		iOldPos,		// old position of active edit line
		xArrowOffset;		// arrow control positional offset
static	SZCODE aszNull[] = "";
static	SZCODE aszSetupNumFormat[] = "%3d";

static	BOOL NEAR PASCAL FHasInvalidPort(
	void)
{
	SETUP FAR* lpSetup;
	WORD	wNumDevs;
	int	i;
	
	wNumDevs = midiOutGetNumDevs();
	lpSetup = (SETUP FAR*)GlobalLock(hSetup);
	for (i = 0; i < 16; i++)
		if ((lpSetup->channels[i].wDeviceID != MIDI_MAPPER) &&
			(lpSetup->channels[i].wDeviceID >= wNumDevs))
			break;
	GlobalUnlock(hSetup);
	return (i < 16);
} /* FHasInvalidPort */

static	int PASCAL ISetupSave(
	HWND	hdlg,
	BOOL	bQuery)
{
	SETUP FAR* lpSetup;
	MMAPERR	mmaperr;
	int	iRet;

	if (bQuery)
		if ((iRet = QuerySave()) != IDYES)
			return iRet;
	if (FHasInvalidPort())
		if (!InvalidPortMsgBox(hdlg))
			return IDCANCEL;
	lpSetup = (SETUP FAR*)GlobalLock(hSetup);
	mmaperr = mapWrite(MMAP_SETUP, lpSetup);
	GlobalUnlock(hSetup);
	if (mmaperr != MMAPERR_SUCCESS) {
		VShowError(hdlg, mmaperr);
		return IDCANCEL;
	}
	Modify(FALSE);
	if (fNew) 
		fNew = FALSE;
	return iRet;
} /* ISetupSave */

/*
 * VSetupEditMsg
 *
 * This function deals with EN_UPDATE and EN_ACTIVATE messages sent
 * to the channel number edit control through the WM_COMMAND message.
 */

static	void PASCAL VSetupEditMsg(
	HWND	hdlg,
	LONG	lParam)
{
	SETUP FAR*	lpSetup;
	int	i;
	LPWORD	lpwChan;
	WORD	wChan;
	BOOL	bTranslate;

	switch (HIWORD(lParam)) {
	case EN_UPDATE:
		lpSetup = (SETUP FAR*)GlobalLock(hSetup);
		lpwChan = &lpSetup->channels[iVertPos + iCurPos].wChannel;
		i = GetDlgItemInt(hdlg, ID_SETUPEDIT, &bTranslate, FALSE);
		if (i > 0 && i <= 16) {
			if (*lpwChan != (BYTE)(i - 1)) {
				*lpwChan = (BYTE)(i - 1);
				Modify(TRUE);
			}
		} else {
			char	aszMessage[256];
			char	aszTitle[32];

			// may want to experiment with EM_UNDO here.
			LoadString(hLibInst, IDS_INVALIDDESTINATION, aszMessage, sizeof(aszMessage));
			LoadString(hLibInst, IDS_USERERROR, aszTitle, sizeof(aszTitle));
			MessageBox(hdlg, aszMessage, aszTitle, MB_ICONEXCLAMATION | MB_OK);
			SetDlgItemInt(hdlg, ID_SETUPEDIT,
				*lpwChan + 1, FALSE);
		}
		GlobalUnlock(hSetup);
		break;
	case EN_ACTIVATE:
		lpSetup = (SETUP FAR*)GlobalLock(hSetup);
		wChan = lpSetup->channels[iVertPos + iCurPos].wChannel;
		GlobalUnlock(hSetup);
		SetDlgItemInt(hdlg, ID_SETUPEDIT, wChan + 1, FALSE);
		break;
	}
} /* VSetupEditMsg */

/*
 * VSetupActiveChan
 *
 * This function controls the checked/unchecked/grayed state of the 'Active'
 * button for a specific channel.  If the function is being grayed, it will
 * be disabled as well.
 */

static	void NEAR PASCAL VSetupActiveChan(
	int	iPos,
	LPDWORD	lpdwFlags,
	WORD	wCheck)
{
	HWND	hCheck;
	BOOL	fEnable;

	if (lpdwFlags)
		if (wCheck == BTN3S_CHECK)
			*lpdwFlags |= MMAP_ACTIVE;
		else
			*lpdwFlags &= ~MMAP_ACTIVE;
	hCheck = GetDlgItem(hWnd, ID_SETUPCHECK + iPos);
	if ((WORD)(DWORD)SendMessage(hCheck, BM_GETCHECK, (WPARAM)0, (LPARAM)0) != wCheck)
		SendMessage(hCheck, BM_SETCHECK, (WPARAM)wCheck, (LPARAM)0);
	fEnable = (wCheck != BTN3S_GRAY);
	if (fEnable != IsWindowEnabled(hCheck))
		EnableWindow(hCheck, fEnable);
} /* VSetupActiveChan */

/*
 * VSetupComboMsg
 *
 * This function deals with the CBN_ACTIVATE and CBN_SELCHANGE messages sent
 * to the port or patch combo boxes through the WM_COMMAND message.
 */

static	void NEAR PASCAL VSetupComboMsg(
	HWND	hdlg,
	WORD	wParam,
	LONG	lParam)
{
	HWND	hCombo = GetDlgItem(hdlg, wParam);
	SETUP FAR* lpSetup;
	CHANNEL FAR* lpChannel;
	WORD	wMsg = HIWORD(lParam);
	WORD	wIdx;
	char	szBuf[MAXPNAMELEN];

	if (wMsg != CBN_ACTIVATE && wMsg != CBN_SELCHANGE)
		return;
	lpSetup = (SETUP FAR*)GlobalLock(hSetup);
	lpChannel = &lpSetup->channels[iVertPos + iCurPos];
	switch (wMsg) {
	case CBN_ACTIVATE:
		wIdx = MMAP_ID_NOPORT;
		// if its a port combo box message
		if (wParam == ID_SETUPPORTCOMBO)
			if (lpChannel->wDeviceID != MMAP_ID_NOPORT)
				wIdx = lpChannel->wDeviceID;
			else
				wIdx = nPorts;
		// otherwise its a patch combo box message
		else if (lpChannel->dFlags & MMAP_PATCHMAP)
			wIdx = ComboLookup(hCombo, lpChannel->aszPatchName);
		else
			wIdx = nPatches;
		SendMessage(hCombo, CB_SETCURSEL, (WPARAM)wIdx, (LPARAM)0);
		break;
	case CBN_SELCHANGE:
		GetWindowText(hCombo, szBuf, MAXPNAMELEN);
		// if we're dealing with a port combo message
		if (wParam == ID_SETUPPORTCOMBO) {
			// get the index of the newly selected port
			wIdx = (WORD)(DWORD)SendMessage(hCombo,
				CB_GETCURSEL, (WPARAM)NULL, (LPARAM)0);
			// if it's the same as old index, we don't care
			if (wIdx == lpChannel->wDeviceID)
				break;
			// if it's the last port index, it's the[none] entry
			if (wIdx == (WORD)nPorts) {
				// set id to bogus port value
				lpChannel->wDeviceID = MMAP_ID_NOPORT;
				// deactivate the channel
				VSetupActiveChan(iCurPos, &lpChannel->dFlags,
					BTN3S_GRAY);
			} else {
				// ok so it's not the[none] entry
				// if it used to be[none], activate channel
				if (lpChannel->wDeviceID == MMAP_ID_NOPORT)
					VSetupActiveChan(iCurPos,
						&lpChannel->dFlags,
						BTN3S_CHECK);
				// set the id to the new index
				lpChannel->wDeviceID = wIdx;
			}
			Modify(TRUE);
		} else {
			if (!lstrcmpi(szBuf, lpChannel->aszPatchName))
				break;
			lstrcpy(lpChannel->aszPatchName, szBuf);
			if (!lstrcmpi(szBuf, szNone))
				lpChannel->dFlags &= ~MMAP_PATCHMAP;
			else
				lpChannel->dFlags |= MMAP_PATCHMAP;
			Modify(TRUE);
		}
		break;
	}
	GlobalUnlock(hSetup);
} /* VSetupComboMsg */

static	void NEAR PASCAL VSetupActiveLine(
	WORD	wCase,
	WORD	wFlags)
{
	static const WORD wDefFlags = SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER;

	switch (wCase) {
	case PAL_SHOW:
		if (!fHidden)
			return;
		wFlags |= SWP_SHOWWINDOW;
		fHidden = FALSE;
		break;
	case PAL_HIDE:
		if (fHidden)
			return;
		wFlags |= SWP_HIDEWINDOW;
		fHidden = TRUE;
		break;
	}
	wFlags |= wDefFlags;
	SetWindowPos(hEdit, NULL, NULL, NULL, NULL, NULL, wFlags);
	SetWindowPos(hArrow, NULL, NULL, NULL, NULL, NULL, wFlags);
	SetWindowPos(hPortCombo, NULL, NULL, NULL, NULL, NULL, wFlags);
	SetWindowPos(hPatchCombo, NULL, NULL, NULL, NULL, NULL, wFlags);
	if (wCase == PAL_SHOW)
		SetFocus(hEdit);
} /* VSetupActiveLine */

static	void NEAR PASCAL VSetupSetFocus(
	HWND	hdlg,
	WORD	wFlags,
	int	xPos)
{
	HWND	hOldCheck;
	HWND	hNewCheck;
	RECT	rc;
	DWORD	dwFlags;
	int	yPos = rcBox.top + iCurPos * yChar;

	// change tabstop flag on new checkbox
	hNewCheck = GetDlgItem(hdlg, ID_SETUPCHECK + iCurPos);
	dwFlags = (DWORD)GetWindowLong(hNewCheck, GWL_STYLE);
	dwFlags |= WS_TABSTOP;
	SetWindowLong(hNewCheck, GWL_STYLE, (LPARAM)dwFlags);
	// set mnemonic on new window
	SetWindowText(hNewCheck, aszSourceMnumonic);
	// take the tabstop away from the old checkbox if it exists
	if (iOldPos > -1) {
		hOldCheck = GetDlgItem(hdlg, ID_SETUPCHECK + iOldPos);
		dwFlags = (DWORD)GetWindowLong(hOldCheck, GWL_STYLE);
		dwFlags &= ~(DWORD)WS_TABSTOP;
		SetWindowLong(hOldCheck, GWL_STYLE, (LPARAM)dwFlags);
		// take away mnemonic from old window
		SetWindowText(hOldCheck, aszNull);
	}	
	iOldPos = iCurPos;
	GetWindowRect(hEdit, &rc);
	SetWindowPos(hEdit, NULL, rgxPos[1], yPos, NULL, NULL,
		SWP_NOZORDER | SWP_NOSIZE);
	VSetupEditMsg(hdlg, MAKELONG(0, EN_ACTIVATE));
//	UpdateWindow(hEdit);
	SetWindowPos(hArrow, NULL, rgxPos[1] + xArrowOffset, yPos, NULL,
		NULL, SWP_NOZORDER | SWP_NOSIZE);
	SetWindowPos(hPortCombo, NULL, rgxPos[2], yPos, NULL, NULL,
		SWP_NOZORDER | SWP_NOSIZE);
	VSetupComboMsg(hdlg, ID_SETUPPORTCOMBO, MAKELONG(0, CBN_ACTIVATE));
	SetWindowPos(hPatchCombo, NULL, rgxPos[3], yPos, NULL, NULL,
		SWP_NOZORDER | SWP_NOSIZE);
	VSetupComboMsg(hdlg, ID_SETUPPATCHCOMBO, MAKELONG(0, CBN_ACTIVATE));
	if ((fHidden) && (wFlags & PSF_SHOWIFHIDDEN)) {
		VSetupActiveLine(PAL_SHOW, NULL);
		UpdateWindow(hArrow);
		UpdateWindow(hPortCombo);
		UpdateWindow(hPatchCombo);
	}
//	ValidateRect(hdlg, NULL);
	if (wFlags & PSF_REDRAW && rc.right) {
		ScreenToClient(hdlg, (LPPOINT)&rc);
		ScreenToClient(hdlg, (LPPOINT)&rc + 1);
		rc.right = rcBox.right + 1;
		InvalidateRect(hdlg, &rc, FALSE);
		UpdateWindow(hdlg);
	}
	if (!xPos)
		return;
	if (xPos < rgxPos[2]) {
		SetFocus(hEdit);
		SendMessage(hEdit, EM_SETSEL, (WPARAM)NULL, MAKELPARAM(0, 32767));
	} else if (xPos < rgxPos[3])
		SetFocus(hPortCombo);
	else if (xPos < rgxPos[4])
		SetFocus(hPatchCombo);
} /* VSetupSetFocus */

/*
 * VSetupSize
 */
static
void PASCAL VSetupSize(
	HWND	hdlg,
	BOOL	fMaximize)
{
	RECT	rcOK;
	RECT	rc3S;
	RECT	rcWnd;
	LONG	lDBU;
	WORD	xBU;
	WORD	yBU;
	int	xButton;
	int	xCenter;
	int	yTopMar;
	int	yBotMar;
	int	yLeftOver;
	int	yMiniBotMar;
	int	i;
	
	lDBU = GetDialogBaseUnits();
	xBU = LOWORD(lDBU);
	yBU = HIWORD(lDBU);
	// get the rectangle of the OK button
	GetClientRect(GetDlgItem(hdlg, IDOK), &rcOK);
	// get x-extent of button
	xButton = rcOK.right - rcOK.left;
	// top margin is 2 characters
	yTopMar = (16 * yBU) / 8 - 6; // cookie land
	// bottom margin is 2 * minimum bottom margin dialog units +
	// height of button in pixels
	yBotMar = (VERTMARGIN * 2 *yBU) / 8 + rcOK.bottom - rcOK.top;
	if (fMaximize) {
		// get the rectangle of a 3-state button
		GetClientRect(GetDlgItem(hdlg, ID_SETUPCHECK), &rc3S);
		SetWindowPos(hdlg, NULL, NULL, NULL,
			rcBox.right - rcBox.left +
			(rc3S.right - rc3S.left) + 
			(HORZMARGIN * 3 * xBU) / 4 +
			(GetSystemMetrics(SM_CXDLGFRAME) + 1) * 2,
			(DEF_SETUP_ROWS * 10 * yBU) / 8 +
			yTopMar + yBotMar +
			GetSystemMetrics(SM_CYCAPTION) +
			(GetSystemMetrics(SM_CYDLGFRAME) + 1) * 2,
			SWP_NOZORDER | SWP_NOMOVE);
	}
	// get the x and y extents of the client rectangle
	GetClientRect(hdlg, &rcWnd);
	xClient = rcWnd.right - rcWnd.left;
	yClient = rcWnd.bottom - rcWnd.top;
	// yChar is the height of one row in pixels - 1
	yChar = (10 * yBU) / 8 - 1;
	// xChar is the average width of a character
	xChar = xBU;
	// yBox is the room we actually have to display setup rows
	yBox = yClient - yTopMar - yBotMar;
	// nLines is the number of setup rows we can display
	nLines = min(16, yBox / yChar);
	// yLeftOver is how many pixels are left over
	yLeftOver = yBox - nLines * yChar;
	// add half the leftovers to the top margin
	yTopMar += yLeftOver / 2;
	// calculate scroll bar maximum and position
	iVertMax = max(0, 16 - nLines);
	iVertPos = min(iVertMax, iVertPos);
	// rcBox is the box of rows and columns inside the client area
	SetRect(&rcBox,
		rcBox.left,
		yTopMar,
		rcBox.right,
		yTopMar + nLines * yChar);
	// xCenter is used to center the OK and CANCEL buttons horizontally
	xCenter = (rcBox.right - rcBox.left - xButton * 3) / 4;
	// yMiniBotMar is the spacing above and below the button
	yMiniBotMar = (VERTMARGIN * yBU) / 8 + yLeftOver / 4;
	SetWindowPos(GetDlgItem(hdlg, IDOK), NULL, rcBox.left + xCenter,
		rcBox.bottom + yMiniBotMar, NULL, NULL,
		SWP_NOSIZE | SWP_NOZORDER);
	SetWindowPos(GetDlgItem(hdlg, IDCANCEL), NULL,
		rcBox.left + xButton + xCenter * 2,
		rcBox.bottom + yMiniBotMar, NULL, NULL,
		SWP_NOSIZE | SWP_NOZORDER);
	SetWindowPos(GetDlgItem(hdlg, IDH_DLG_MIDI_SETUPEDIT), NULL,
		rcBox.left + xButton * 2 + xCenter * 3,
		rcBox.bottom + yMiniBotMar, NULL, NULL,
		SWP_NOSIZE | SWP_NOZORDER);
	// this loop could be optimized
	// then again, so could the u.s. judicial system
	for (i = 0; i < 16; i++, yTopMar += yChar) {
		HWND	hCheck;

		hCheck = GetDlgItem(hdlg, ID_SETUPCHECK + i);
		if (i < nLines) {
			SetWindowPos(hCheck, NULL,
				rcBox.right + (HORZMARGIN * xBU) / 4,
				yTopMar + 3, NULL, NULL,
				SWP_NOSIZE | SWP_NOZORDER);
			ShowWindow(hCheck, SW_SHOWNORMAL);
		} else
			ShowWindow(hCheck, SW_HIDE);
	}
	if (iCurPos >= 0 && iCurPos < nLines)
		VSetupSetFocus(hdlg, PSF_SHOWIFHIDDEN, 1);
	else
		VSetupActiveLine(PAL_HIDE, SWP_NOREDRAW);
} /* VSetupSize */

static	MMAPERR PASCAL MmaperrInitNew(void)
{
	SETUP FAR*	lpSetup;
	int	i;

	if ((hSetup = GlobalAlloc(GHND, (DWORD)sizeof(SETUP))) == NULL)
		return MMAPERR_MEMORY;
	lpSetup = (SETUP FAR*)GlobalLock(hSetup);
	lstrcpy(lpSetup->aszSetupName, szCurrent);
	lstrcpy(lpSetup->aszSetupDescription, szCurDesc);
	for (i = 0; i < 16; i++) {
		lpSetup->channels[i].wChannel = i;
		lpSetup->channels[i].wDeviceID = MMAP_ID_NOPORT;
		lstrcpy(lpSetup->channels[i].aszPatchName, szNone);
	}
	GlobalUnlock(hSetup);
	return MMAPERR_SUCCESS;
} /* MmaperrInitNew */

/*
 * VSetupEnumPorts
 *
 * Enumerate available port names and throw them in a combo box.
 */

static	void PASCAL VSetupEnumPorts(
	void)
{
	MIDIOUTCAPS moCaps;
	int	i;

	nPorts = midiOutGetNumDevs();
	for (i = 0; i < nPorts; i++) {
		midiOutGetDevCaps(i, &moCaps, sizeof(MIDIOUTCAPS));
		SendMessage(hPortCombo, CB_ADDSTRING, (WPARAM)NULL,
			(LPARAM)(LPSTR)moCaps.szPname);
	}
} /* VSetupEnumPorts */

/*
 * MmaperrEnumPatches
 *
 * This function calls mapEnumerate to enumerate all the user-defined
 * patchmaps into a combo box.
 */
static	MMAPERR NEAR PASCAL MmaperrEnumPatches(void)
{
	MMAPERR	mmaperr;

	if ((mmaperr = mapEnumerate(MMAP_PATCH, EnumFunc,
		MAKELONG(hPatchCombo, 0))) != MMAPERR_SUCCESS)
		return mmaperr;
	nPatches = (int)(LONG)SendMessage(hPatchCombo, CB_GETCOUNT, (WPARAM)NULL, (LPARAM)0);
	SendMessage(hPatchCombo, CB_ADDSTRING, (WPARAM)NULL, (LPARAM)(LPSTR)szNone);
	return MMAPERR_SUCCESS;
} /* MmaperrEnumPatches */

static	BOOL NEAR PASCAL FInitSetup(
	HWND	hdlg)
{
	SETUP FAR* lpSetup;
	LONG	lDBU;
	WORD	xBU;
	WORD	yBU;
	WORD	xWidth;	// width of current column
	WORD	xEdit;	// width of edit controls
	WORD	yEdit;	// height of edit/arrow controls
	WORD	xCombo;	// width of combo boxes
	WORD	yCombo;	// height of combo boxes
	WORD	wCheck;
        char	szCaption[80];
        char	szCaptionFormat[80];
	MMAPERR	mmaperr;
	int	i;

	if (!fNew) {
		if ((hSetup = GlobalAlloc(GHND, sizeof(SETUP))) == NULL) {
			mmaperr = MMAPERR_MEMORY;
exit00:			VShowError(hdlg, mmaperr);
			return FALSE;
		}
	} else if ((mmaperr = MmaperrInitNew()) != MMAPERR_SUCCESS)
		goto exit00;
	fHidden = FALSE;
	iVertPos = 0;
	iCurPos = 0;
	nLines = 0; // necessary?
	nPatches = 0;
	nPorts = 0;
	hPortList = GetDlgItem(hdlg, ID_SETUPPORTLIST);
	hEdit = GetDlgItem(hdlg, ID_SETUPEDIT);
	hArrow = GetDlgItem(hdlg, ID_SETUPARROW);
	hPortCombo = GetDlgItem(hdlg, ID_SETUPPORTCOMBO);
	hPatchCombo = GetDlgItem(hdlg, ID_SETUPPATCHCOMBO);
	if (fReadOnly)
	{
		EnableWindow(GetDlgItem(hdlg,IDOK),FALSE);
		SendMessage(hdlg, DM_SETDEFID, (WPARAM)IDCANCEL, (LPARAM)0);
	}
	lDBU = GetDialogBaseUnits();
	xBU = LOWORD(lDBU);
	yBU = HIWORD(lDBU);
	xEdit = (40 * xBU) / 4;		// 10 chars wide
	yEdit = (10 * yBU) / 8;		// 10 is a magic cookie
	xCombo = (64 * xBU) / 4;	// 16 characters long
	yCombo = (46 * yBU) / 8;	// 46 is a magic cookie
	rcBox.left = (HORZMARGIN * xBU) / 4;
	rcBox.right = rcBox.left;
	rgxPos[0] = rcBox.right;
	rcBox.right += xEdit;
	rgxPos[1] = rcBox.right;
	xWidth = xEdit;
	SetWindowPos(hEdit, NULL, NULL, NULL, xWidth, yEdit,
		SWP_NOZORDER | SWP_NOMOVE);
	// set global arrow control offset to proper position
	rcBox.right += xArrowOffset = xWidth - 1;
	// width of dst channel arrow control
	xWidth = (10 * xBU) / 4;
	SetWindowPos(hArrow, NULL, NULL, NULL, xWidth, yEdit,
		SWP_NOZORDER | SWP_NOMOVE);
	rcBox.right += xWidth - 1;
	rgxPos[2] = rcBox.right;
	xWidth = (80 * xBU) / 4;	// 20 characters long
	SetWindowPos(hPortCombo, NULL, NULL, NULL, xWidth,
		yCombo, SWP_NOZORDER | SWP_NOMOVE);
	rcBox.right += xWidth - 1;
	rgxPos[3] = rcBox.right;
	xWidth = xCombo;
	SetWindowPos(hPatchCombo, NULL, NULL, NULL, xWidth,
		yCombo, SWP_NOZORDER | SWP_NOMOVE);
	rcBox.right += xWidth - 1;
	rgxPos[4] = rcBox.right;
	if (!nPorts)
		VSetupEnumPorts();
	lpSetup = (SETUP FAR*)GlobalLock(hSetup);
	if (!nPatches)
		if ((mmaperr = MmaperrEnumPatches()) != MMAPERR_SUCCESS) {
exit01:			GlobalUnlock(hSetup);
			GlobalFree(hSetup);
			goto exit00;
		}
	if (!fNew) {
		mmaperr = mapReadSetup(szCurrent, lpSetup);
		if (mmaperr == MMAPERR_INVALIDPORT) {
			if (!InvalidPortMsgBox(hdlg)) {
				GlobalUnlock(hSetup);
				GlobalFree(hSetup);
				return FALSE;
			}
			mmaperr = mapEnumerate(MMAP_PORTS,
				FSetupEnumPortsFunc,
				(DWORD)(LPSTR)szCurrent);
		}
		if (mmaperr != MMAPERR_SUCCESS)
			goto exit01;
		if (lstrcmp(lpSetup->aszSetupDescription, szCurDesc)) {
			lstrcpy(lpSetup->aszSetupDescription, szCurDesc);
			fNew = TRUE;
		}
	}
	SendMessage(hPortCombo, CB_ADDSTRING, (WPARAM)NULL, (LPARAM)(LPSTR)szNone);
	for (i = 0; i < 16; i++) {
		// check a 3-state button if the channel is active, or gray
		// it if the channel is not mapped to a port
		if (lpSetup->channels[i].wDeviceID == MMAP_ID_NOPORT)
			wCheck = BTN3S_GRAY;
		else if (lpSetup->channels[i].dFlags & MMAP_ACTIVE)
			wCheck = BTN3S_CHECK;
		else
			continue;
		VSetupActiveChan(i, 0L, wCheck);
	}
	GlobalUnlock(hSetup);
	
	LoadString(hLibInst, IDS_SETUPS ,szCaptionFormat, sizeof(szCaptionFormat));
	wsprintf(szCaption, szCaptionFormat, (LPSTR)szCurrent);
	SetWindowText(hWnd, szCaption);

	SendMessage(GetDlgItem(hdlg, ID_SETUPDESTMNEM),
		WM_SETFONT, (WPARAM)hFont, (LPARAM)0);
	SendMessage(GetDlgItem(hdlg, ID_SETUPPORTMNEM),
		WM_SETFONT, (WPARAM)hFont, (LPARAM)0);
	SendMessage(GetDlgItem(hdlg, ID_SETUPPATCHMNEM),
		WM_SETFONT, (WPARAM)hFont, (LPARAM)0);
	VSetupSize(hdlg, TRUE);
	SetWindowPos(GetDlgItem(hdlg, ID_SETUPDESTMNEM), NULL,
		rgxPos[1], yChar, NULL, NULL, SWP_NOSIZE | SWP_NOZORDER);
	SetWindowPos(GetDlgItem(hdlg, ID_SETUPPORTMNEM), NULL,
		rgxPos[2], yChar, NULL, NULL, SWP_NOSIZE | SWP_NOZORDER);
	SetWindowPos(GetDlgItem(hdlg, ID_SETUPPATCHMNEM), NULL,
		rgxPos[3], yChar, NULL, NULL, SWP_NOSIZE | SWP_NOZORDER);
	Modify(fNew);
	return TRUE;
} /* FInitSetup */

static	void PASCAL VSetupButtonDown(
	HWND	hdlg,
	LONG	lParam)
{
	int	x = LOWORD(lParam);
	int	y = HIWORD(lParam);
	int	iPos;
	WORD	wFlags;

	if (x < rcBox.left || x > rcBox.right)
		return;
	if (y < rcBox.top || y > rcBox.bottom)
		return;
	if ((iPos = min(nLines - 1, (y - rcBox.top) / yChar)) == iCurPos)
		return;
	if (iCurPos >= 0 && iCurPos < nLines) {
		wFlags = PSF_REDRAW;
		SendMessage(hPortCombo, CB_SHOWDROPDOWN, (WPARAM)FALSE, (LPARAM)0);
		SendMessage(hPatchCombo, CB_SHOWDROPDOWN, (WPARAM)FALSE, (LPARAM)0);
		UpdateWindow(hdlg);
	} else
		wFlags = PSF_SHOWIFHIDDEN;
	iCurPos = iPos;
	VSetupSetFocus(hdlg, wFlags, x);
} /* VSetupButtonDown */

static	void PASCAL VSetupPaint(
	HWND	hdlg)
{
	HPEN		hPen;
	SETUP FAR*	lpSetup;
	CHANNEL FAR*	lpChannel;
	PAINTSTRUCT	ps;
	RECT	rcText;
	WORD	wDev;
	int	i;
	int	iVert;
	int	nBegin;
	int	nEnd;
	int	iLeft;
	int	iTop;
	int	iBottom;
	char	szBuf[MAXPNAMELEN];
	
	BeginPaint(hdlg, &ps);
	if (!ps.rcPaint.bottom) {
exit00:		EndPaint(hdlg, &ps);
		return;
	}
	hPen = SelectObject(ps.hdc, GetStockObject(BLACK_PEN));
	hFont = SelectObject(ps.hdc, hFont);
	SetTextColor(ps.hdc, GetSysColor(COLOR_WINDOWTEXT));
	SetBkMode(ps.hdc, TRANSPARENT);
	if (ps.rcPaint.top < rcBox.top) {
		iVert = yChar;
		TextOut(ps.hdc, 11, iVert, aszSourceChannel, lstrlen(aszSourceChannel));
		SetRect(&rcText, rcBox.right + 2, yChar, 0, 0);
		DrawText(ps.hdc, aszActive, -1, &rcText,
			DT_LEFT | DT_NOCLIP);
	}
	// calculate top and bottom y coordinates of invalid area
	iTop = max(ps.rcPaint.top, rcBox.top);
	// if top is below the box, forget about painting
	if (iTop > rcBox.bottom) {
exit01:		hFont = SelectObject(ps.hdc, hFont);
		hPen = SelectObject(ps.hdc, hPen);
		goto exit00;
	}
	iBottom = min(ps.rcPaint.bottom, rcBox.bottom);
 	// calculate left x coordinate of invalid area
	iLeft = max(ps.rcPaint.left, rcBox.left);
	// calculate beginning and ending data row to be repainted
	nBegin = max(0, (iTop - rcBox.top) / yChar);
	nEnd = min(nLines, (iBottom - rcBox.top) / yChar);
	// draw vertical lines of the box
	for (i = 0; i < 5; i++) {
		MoveTo(ps.hdc, rgxPos[i], iTop);
		LineTo(ps.hdc, rgxPos[i], iBottom + 1);
	}
	// vertical position of first line we have to draw
	iVert = rcBox.top + nBegin * yChar;
	// lock the map
	lpSetup = (SETUP FAR*)GlobalLock(hSetup);
	// set up an optimization pointer
	lpChannel = &lpSetup->channels[iVertPos + nBegin];
	for (i = nBegin; i <= nEnd; i++, iVert += yChar, lpChannel++) {
		MoveTo(ps.hdc, iLeft, iVert);
		LineTo(ps.hdc, rcBox.right, iVert);
		if (i == nLines)
			break;
		if (iLeft < rgxPos[1]) {
			wsprintf(szBuf, aszSetupNumFormat, iVertPos + i + 1);
			TextOut(ps.hdc, rgxPos[0] + xChar, iVert + 2,
				szBuf, 3);
		}
		if (iLeft < rgxPos[2]) {
			wsprintf(szBuf, aszSetupNumFormat, lpChannel->wChannel + 1);
			TextOut(ps.hdc, rgxPos[1] + 2 * xChar, iVert + 2,
				szBuf, 3);
		}
		if (i == iCurPos)
			continue;
		if (iLeft < rgxPos[3]) {
			*szBuf = 0;
			wDev = lpChannel->wDeviceID;
			if (wDev == MMAP_ID_NOPORT)
				wDev = nPorts;
			if (wDev <= (WORD)nPorts) {
                                RECT sTextRect;
                                TEXTMETRIC sTM;
                                
				SendMessage(hPortCombo, CB_GETLBTEXT,
					(WPARAM)wDev, (LPARAM)(LPSTR)szBuf);

                                GetTextMetrics(ps.hdc,(LPTEXTMETRIC)&sTM);
                                SetRect((LPRECT)&sTextRect,rgxPos[2]+2,iVert+2,rgxPos[3]-2,iVert+2+sTM.tmHeight);
                                DrawText(ps.hdc, szBuf, -1,(LPRECT)&sTextRect ,DT_NOPREFIX|DT_LEFT|DT_SINGLELINE);
			}
		}
		if (iLeft < rgxPos[4]) {
			TextOut(ps.hdc, rgxPos[3] + 2, iVert + 2, lpChannel->aszPatchName,
				lstrlen(lpChannel->aszPatchName));
		}
	}
	GlobalUnlock(hSetup);
	goto exit01;
} /* VSetupPaint */

static	void PASCAL VSetupArrowScroll(
	HWND	hdlg,
	WORD	wParam)
{
	SETUP FAR* lpSetup;
	WORD	wChan;
		
	lpSetup = (SETUP FAR*)GlobalLock(hSetup);
	wChan = lpSetup->channels[iVertPos + iCurPos].wChannel;
	GlobalUnlock(hSetup);
	switch (wParam) {
	case SB_LINEDOWN:
		if (!wChan--)
			wChan = 15;
		break;
	case SB_LINEUP:
		if (++wChan > 15)
			wChan = 0;
		break;
	}
	SetDlgItemInt(hWnd, ID_SETUPEDIT, wChan + 1, FALSE);
} /* VSetupArrowScroll */

/*
 * VSetupCheckMsg
 */
static	void PASCAL VSetupCheckMsg(
	WORD	wParam,
	LONG	lParam)
{
	SETUP FAR*	lpSetup;
	CHANNEL FAR*	lpChannel;

	if (HIWORD(lParam) != BN_CLICKED)
		return;
	lpSetup = (SETUP FAR*)GlobalLock(hSetup);
	lpChannel = &lpSetup->channels[iVertPos + wParam - ID_SETUPCHECK];
	if (lpChannel->wDeviceID != MMAP_ID_NOPORT) {
		VSetupActiveChan(wParam - ID_SETUPCHECK, &lpChannel->dFlags,
			(lpChannel->dFlags & MMAP_ACTIVE) ? BTN3S_UNCHECK :
			BTN3S_CHECK);
		Modify(TRUE);
	}
	GlobalUnlock(hSetup);
} /* VSetupCheckMsg */

BOOL	FAR PASCAL _loadds SetupBox(
	HWND	hdlg,
	WORD	wMessage,
	WPARAM	wParam,
	LPARAM	lParam)
{
	int	iRet;
	HWND	hwndCheckBox;

	switch (wMessage) {
	case WM_INITDIALOG:
		hWnd = hdlg;
		iOldPos = -1;
		SetFocus(GetDlgItem(hdlg, ID_SETUPEDIT));
		if (!FInitSetup(hdlg))
			EndDialog(hdlg, FALSE);
		SetFocus(hEdit);
		return FALSE;
	case WM_COMMAND:
		switch ((WORD)wParam) {
	        case  IDH_DLG_MIDI_SETUPEDIT:
		  goto DoHelp;		
		
		case IDOK:
		case IDCANCEL:
			if (HIWORD(lParam) != BN_CLICKED)
				break;
			if (!fReadOnly && (((WORD)wParam == IDOK) && fModified)) {
				iRet = ISetupSave(hdlg, TRUE);
				if (iRet == IDCANCEL)
					break;
				iRet = (iRet == IDYES);
			} else
				iRet = FALSE;
			GlobalFree(hSetup);
			EndDialog(hdlg, iRet);
			break;

		case ID_SETUPGHOSTEDITFIRST:

			/* assume the user back-tabbed before the first
			 * control on the current row, so jump to the
			 * previous row (if iCurPos > 0) or the last row
			 * (if iCurPos == 0)
			 */

			if (HIWORD(lParam) != EN_SETFOCUS)
				break;
			if (iCurPos < 0)
				/* do nothing */ ;
			else
			if (iCurPos > 0)
				iCurPos--;
			else
				iCurPos = nLines - 1;
			VSetupSetFocus(hdlg, PSF_REDRAW, 0);
			hwndCheckBox = GetDlgItem(hdlg, ID_SETUPCHECK + iOldPos);
			if (IsWindowEnabled(hwndCheckBox))
				SetFocus(hwndCheckBox);
			else
				SetFocus(hPatchCombo);
			break;

		case ID_SETUPGHOSTEDITLAST:

			/* assume the user forward-tabbed beyond the last
			 * control on the current row, so jump to the
			 * next row (if iCurPos < nLines - 1) or the first row
			 * (if iCurPos == nLines - 1)
			 */

			if (HIWORD(lParam) != EN_SETFOCUS)
				break;
			if (iCurPos < 0)
				/* do nothing */ ;
			else
			if (iCurPos < nLines - 1)
				iCurPos++;
			else
				iCurPos = 0;
			VSetupSetFocus(hdlg, PSF_REDRAW, 0);
			SetFocus(hEdit);
			SendMessage(hEdit, EM_SETSEL, (WPARAM)NULL, MAKELPARAM(0, 32767));
			break;

		case ID_SETUPEDIT:
			VSetupEditMsg(hdlg, (LONG)lParam);
			break;
		case ID_SETUPPORTCOMBO:
		case ID_SETUPPATCHCOMBO:
			VSetupComboMsg(hdlg, (WORD)wParam, (LONG)lParam);
			break;
		default:
			if (((WORD)wParam >= ID_SETUPCHECK) &&
				((WORD)wParam < ID_SETUPCHECK + 16))
				VSetupCheckMsg((WORD)wParam, (LONG)lParam);
			else
				return FALSE;
		}
		break;
	case WM_PAINT:
		VSetupPaint(hdlg);
		break;
	case WM_LBUTTONDOWN:	
		VSetupButtonDown(hdlg, (LONG)lParam);
		break;
	case WM_VSCROLL:
		if (HIWORD(lParam))
			VSetupArrowScroll(hdlg, (WORD)wParam);
		break;
	case WM_CHAR:
		if ((LONG)lParam == 14)
			if (iCurPos == 15)
				iCurPos = 0;
			else
				iCurPos++;
		else if ((LONG)lParam == 16)
			if (!iCurPos)
				iCurPos = 15;
			else
				iCurPos--;
		else
			return FALSE;
		VSetupSetFocus(hdlg, NULL, NULL);
		break;
	case WM_CLOSE:
		PostMessage(hdlg, WM_COMMAND, (WPARAM)IDOK, (LPARAM)0);
		break;

	default:
		if (wMessage == wHelpMessage) {
DoHelp:
			WinHelp(hWnd, szMidiHlp, HELP_CONTEXT, 
						IDH_DLG_MIDI_SETUPEDIT);
			return TRUE;
		}
		else
			return FALSE;
		break;
	}
	return TRUE;
} /* SetupBox */

/*
 * FSetupEnumPortsFunc
 *
 * This function receives port information for each channel in a setup,
 * determines if the port is not available in the current environment, and
 * if so adds it to a listbox of invalid port names.
 */

BOOL FAR PASCAL _loadds FSetupEnumPortsFunc(
	LPSTR	lpChannel,
	LPSTR	lpPort,
	DWORD	dwDeviceID)
{
	SETUP FAR* lpSetup;
	WORD	wIdx;

	if (dwDeviceID == (DWORD)MMAP_ID_NOPORT) {
		wIdx = ComboLookup(hPortCombo,(LPSTR)lpPort);
		if (wIdx == CB_ERR) {
			SendMessage(hPortCombo, CB_ADDSTRING, (WPARAM)NULL,
				(LPARAM)lpPort);
			wIdx = nPorts++;
		}
		lpSetup = (SETUP FAR*)GlobalLock(hSetup);
		lpSetup->channels[(WORD)(DWORD)lpChannel - 1].wDeviceID =
			wIdx;
		GlobalUnlock(hSetup);
	}
	return TRUE;
} /* FSetupEnumPortsFunc */

