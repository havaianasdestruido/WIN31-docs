/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*							*
*	file:	AbortDlg.c				*
*	system: PC Paintbrush for MS-Windows		*
*	descr:	abort print dialog proc 		*
*	date:	03/17/87 @ 10:15			*
*							*
********************************************************/

#include "onlypbr.h"
#undef NOWINMESSAGES
#undef NOSYSCOMMANDS
#undef NOMENUS

#include <windows.h>
#include "pbrush.h"

extern BOOL bUserAbort;
extern HWND hDlgPrint;
extern HWND pbrushWnd[];
extern char pgmTitle[];

BOOL FAR PASCAL AbortDlg(HWND hDlg, WORD message, WORD wParam, DWORD lParam)
{
   switch(message) {
   case WM_COMMAND:
      EnableWindow(pbrushWnd[PARENTid], TRUE);
      DestroyWindow(hDlg);
      bUserAbort = TRUE;
      hDlgPrint = NULL;
      break;

   case WM_INITDIALOG:
      CenterWindow(hDlg);
      SetWindowText(hDlg, (LPSTR)pgmTitle);
      EnableMenuItem(GetSystemMenu(hDlg, FALSE), SC_CLOSE, MF_GRAYED);
      break;

   default:
      return(FALSE);
   }

   return(TRUE);
}


