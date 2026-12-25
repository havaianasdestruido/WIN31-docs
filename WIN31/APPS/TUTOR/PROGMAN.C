/****************************************************************************

    MODULE:	progman.c

    COMMENTS:	Contains various functions for handling the Program Manager
		emulation

****************************************************************************/

#define OEMRESOURCE

#define NOCLIPBOARD
#define NOCOMM
#define NOKANJI
#define NOKEYSTATES
#define NOOPENFILE
#define NOPROFILER
#define NOSOUND

// #define STRICT
#define WIN31

#include <windows.h>	// required for all Windows applications
#include "header.h"	// specific to this program

#define SC_MENU_COMMAND 0xF095	// activates the menu bar

/***************************************************************************

    FUNCTION:	ProgmanCommandMsg

    PURPOSE:	Process WM_COMMAND messages sent to Program Manager window

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	08-Jun-1991 [ralphw]

***************************************************************************/

void _pascal ProgmanCommandMsg(HWND hwnd, WORD wParam, LONG lParam)
{
    switch(wParam) {
	case IDPGM_NEW:
	    DoDialogBox(IDDPRG_CHOOSERDLG, hwnd, (FARPROC) FakeDlgProc);
	    break;

	case IDPGM_MOVE:
	    DoDialogBox(IDDPRG_MOVECOPYDLG, hwnd, (FARPROC) FakeDlgProc);
	    break;

	case IDPGM_COPY:
	    DoDialogBox(IDDPRG_MOVECOPYDLG, hwnd, (FARPROC) FakeDlgProc);
	    break;

	case IDPGM_PROPS:
	    DoDialogBox(IDDPRG_ITEMDLG, hwnd, (FARPROC) FakeDlgProc);
	    break;

	case IDPGM_RUN:
	    DoDialogBox(IDDPRG_RUNDLG, hwnd, (FARPROC) FakeDlgProc);
	    break;

	case IDPGM_HOTKEY:
	    DoDialogBox(IDDPRG_HOTKEY, hwnd, (FARPROC) FakeDlgProc);
	    break;

	case IDPGM_EXIT:
	    DoDialogBox(IDDPRG_EXITDLG, hwnd, (FARPROC) FakeDlgProc);
	    break;


    }
}
