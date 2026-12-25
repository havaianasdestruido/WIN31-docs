/*****************************************************************/ 
/**                  Microsoft Windows							**/ 
/**            Copyright(c) Microsoft Corp., 1991-1992          **/
/*****************************************************************/ 
/*
 *		NB: Written with TabStops = 4
 *
 *      PROGRAM NAME:           WBNCD.C -- NCD Test Call Prototype
 *
 *      AUTHOR:                 Avi Belinsky
 *                              Microsoft Corp.
 *								(avib@microsoft.com)
 *
 *      SHORT DESCRIPTION:      Prototype of NCD Test Call.
 */
/* **************************************************************** */
/*                                                                  */
/*                          HISTORY                                 */
/*                                                                  */
/*      02/04/1992      AviB  	Created 							*/
/*																	*/
/* **************************************************************** */

#include <windows.h>

#include "sulib.h"
#include "string.h"

#include "wbncd.h"
#include "ncd.h"

/* Globals for this module */
static	HWND	hWndWS;			// Make the hWnd available to the call-back

/* BUGBUG: Doc It */

WORD FAR PASCAL	fnWBNCDCallBack(NCD_info0 FAR * lpInfo, LONG lJunk)
{
	BYTE	chOutPut[80];

	wsprintf(chOutPut, "Discovered Card of Type %d.", lpInfo->wCardType);
	MessageBox(hWndWS, chOutPut, "WinBall NCD", (MB_APPLMODAL | MB_OK));

	return (1);	// Keep the Enumeration going
}

/* BUGBUG: Doc It */

VOID FAR CDECL fnWBNCD(HWND	hwndWS, HANDLE hinstWS)
{
	BYTE	chLogFileName[MAXPATHLEN];
	FARPROC	lpfnWBNCDCallBack;

	hWndWS = hwndWS;

	/* Create the proper log file name */
	if (!(GetWindowsDirectory(chLogFileName,MAXPATHLEN)))
		return;

	strcat(chLogFileName,"\\NCDINFO.INI");

	/* Get a proc instance of the call back procedure */
	if (!(lpfnWBNCDCallBack = MakeProcInstance(fnWBNCDCallBack, hinstWS)))
		return;

	/* Call NCD */
	NCDEnumCards(lpfnWBNCDCallBack, 0, 
				 (NCD_METHOD_WINBALL | NCD_METHOD_EISA | NCD_METHOD_MCA),
				 NCD_DANGER_ULTRASAFE, NCD_CARD_NONE, NCD_HINT_NONE,
				 0, 0, chLogFileName, NULL, NULL, chLogFileName);
}
