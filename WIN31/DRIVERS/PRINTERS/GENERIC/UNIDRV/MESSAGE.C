//-----------------------------------------------------------------------------
// File Name: message.c
//
//	This file contains a group of routines for displaying error or
//  warning messages, and debugging messages.
//
// Created: 05/21/91	ZhanW
//-----------------------------------------------------------------------------

#include "generic.h"

//------------------------*WriteMsgStr*------------------------------------
// Function: WriteMsgStr(LPSTR, LPSTR, int)
//
// Action:
//	    Replace the only '%' in the format string ("lpFormat") by the
//	    given integer and save the result in the given template ("lpDest").
//
//---------------------------------------------------------------------------

VOID FAR PASCAL WriteMsgStr(lpDest, lpFormat, nParam)
LPSTR lpDest, lpFormat;
int   nParam;
{
    // scan for the parameter.
    while ((*lpDest = *lpFormat++) && *lpDest != '%')
	lpDest++;
    // replace '%', if any, by the given parameter.
    if (*lpDest == '%')
	{
	lpDest += itoa(lpDest, nParam);
	// copy the rest of the format string.
	while (*lpDest++ = *lpFormat++);
	}
}

//---------------------------*PrintMsg*----------------------------------------
// Action: display the given message (via id) in the message box.
//
//-----------------------------------------------------------------------------

int FAR PASCAL PrintMsg(hLibInst, aDevice, wID, hWnd, wType)
HANDLE	hLibInst;
ATOM	aDevice;    // atomized printer model name
WORD	wID;
HWND	hWnd;	    // parent window of the message box
WORD	wType;	    // flags for the buttons shown in the message box
{
    char    caption[CCHDEVICENAME];
    char    textbuf[MAX_STRING_LENGTH];

    if (aDevice)
	GlobalGetAtomName(aDevice, (LPSTR)caption, sizeof(caption));

    LoadString(hLibInst, wID, (LPSTR)textbuf, MAX_STRING_LENGTH);
    return MessageBox(hWnd, (LPSTR)textbuf, aDevice? (LPSTR)caption: glpDevName, wType);
}

// return TRUE is running under 3.1

#define VER31NO        0
#define VER31YES       1
#define VER31DONTKNOW  2

int far pascal IsVer31()
{
    static f31 = VER31DONTKNOW;

    if (f31 == VER31DONTKNOW)
	{
	WORD	wVers;

	wVers = LOWORD(GetVersion());
	if (LOBYTE(wVers) > 0x03 || (LOBYTE(wVers) == 0x03 && HIBYTE(wVers) >= 0x0a))
	    f31 = VER31YES;
	else
	    f31 = VER31NO;
	}

    return f31;
}

#if 0
1/17/92 LinS: Not used at the moment
//---------------------------*PrintMsgParam*-----------------------------------
// Action: display the given message (via id) in the message box,
//	   taking one integer parameter.
//-----------------------------------------------------------------------------

int FAR PASCAL PrintMsgParam(hLibInst, aDevice, wID, nParam, hWnd, wType)
HANDLE	hLibInst;
ATOM	aDevice;
WORD	wID;
int	nParam;
HWND	hWnd;	// parent window of the message box
WORD	wType;	// flags for the buttons shown in the message box
{
    char    caption[CCHDEVICENAME];
    char    textbuf[MAX_STRING_LENGTH];
    char    msgbuf[MAX_STRING_LENGTH];

    if (aDevice)
	GlobalGetAtomName(aDevice, (LPSTR)caption, sizeof(caption));

    LoadString(hLibInst, wID, (LPSTR)textbuf, MAX_STRING_LENGTH);
    WriteMsgStr((LPSTR)msgbuf, (LPSTR)textbuf, nParam);
    return MessageBox(hWnd, (LPSTR)msgbuf, aDevice ? (LPSTR)caption: glpDevName, wType);
}
#endif

#ifdef DEBUG

//-------------------------*DBMSG*----------------------------------------
//  Action: output the debugging message on the COM1 terminal, if running
//	the debugging version of Windows.
//
//------------------------------------------------------------------------------

VOID FAR PASCAL _DBMSG(lpStr)
LPSTR	lpStr;
{
    OutputDebugString(lpStr);
}

//-------------------------*DBMSG_P*----------------------------------------
//  Action: output the debugging message on the COM1 terminal, if running
//	the debugging version of Windows. This routine takes one integer
//	parameter which replaces the only '%' in the given string.
//
//------------------------------------------------------------------------------

VOID FAR PASCAL _DBMSG_P(lpStr, nParam)
LPSTR	lpStr;
int	nParam;
{
    char    msgbuf[MAX_STRING_LENGTH];

    WriteMsgStr((LPSTR)msgbuf, lpStr, nParam);
    OutputDebugString((LPSTR)msgbuf);
}
#endif

#if 0
//---------------------------*WarningMsg*-----------------------------------
// Action: display the given warning message (via id) in the message box,
//	   taking no parameter.
//-----------------------------------------------------------------------------

int FAR PASCAL WarningMsg(hLibInst, wID, wType)
HANDLE hLibInst;
WORD	wID;
WORD	wType;	// flags for the buttons shown in the message box
{
    char    capbuf[10];
    char    textbuf[MAX_STRING_LENGTH];

    LoadString(hLibInst, IDS_MSG_WARNINGCAPTION, (LPSTR)capbuf, sizeof(capbuf));
    LoadString(hLibInst, wID, (LPSTR)textbuf, MAX_STRING_LENGTH);
    return MessageBox(NULL, (LPSTR)textbuf, (LPSTR)capbuf, wType);
}

//---------------------------*WarningMsgParam*-----------------------------------
// Action: display the given warning message (via id) in the message box,
//	   taking one integer parameter.
//-----------------------------------------------------------------------------

int FAR PASCAL WarningMsgParam(hLibInst, wID, nParam, wType)
HANDLE hLibInst;
WORD	wID;
int	nParam;
WORD	wType;	// flags for the buttons shown in the message box
{
    char    capbuf[10];
    char    textbuf[MAX_STRING_LENGTH];
    char    msgbuf[MAX_STRING_LENGTH];

    LoadString(hLibInst, IDS_MSG_WARNINGCAPTION, (LPSTR)capbuf, sizeof(capbuf));
    LoadString(hLibInst, wID, (LPSTR)textbuf, MAX_STRING_LENGTH);
    WriteMsgStr((LPSTR)msgbuf, (LPSTR)textbuf, nParam);
    return MessageBox(NULL, (LPSTR)msgbuf, (LPSTR)capbuf, wType);
}

//---------------------------------------------------------------------------
// Function: WriteMessageStr(LPSTR, LPSTR, LPSTR)
//
// Action:
//	    Replace the only '%' in the format string ("lpFormat") by the
//	    given string ("lpParam") and save the result in the given
//	    template ("lpDest").
//
// Input:
//	    - "lpFormat": a string containing at most one '%'. Could be
//			    empty, but not NULL.
//	    - "lpParam": a string. Could be empty.
//	    - "lpDest": a pointer to a string template. Storage already
//			allocated.
//
// Output:
//	    - "*lpDest" is filled in to be a well-formated string.
//---------------------------------------------------------------------------
VOID FAR PASCAL WriteMessageStr(lpDest, lpFormat, lpParam)
LPSTR lpDest, lpFormat, lpParam;
{
    // scan for the parameter.
    while ((*lpDest = *lpFormat++) && *lpDest != '%')
	lpDest++;
    // replace '%', if any, by the given parameter.
    if (*lpDest == '%')
	{
	// copy over the parameter string.
	while ((*lpDest = *lpParam++) != '\0')
	    lpDest++;
	// copy the rest of the format string.
	while (*lpDest++ = *lpFormat++);
	}
}
#endif
