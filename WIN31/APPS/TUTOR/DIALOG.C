/****************************************************************************

    MODULE:	dialog.c

    COMMENTS:	This module contains all the dialog procedures

****************************************************************************/

/* Begin AddDef created defines -- do not modify this section */

#define NOATOM
#define NOCLIPBOARD
#define NOCOMM
#define NODEFERWINDOWPOS
#define NODRAWTEXT
#define NOGDICAPMASKS
#define NOHELP
#define NOICONS
#define NOKANJI
#define NOKEYSTATES
#define NOMB
#define NOMEMMGR
#define NOMETAFILE
#define NOMINMAX
#define NOOPENFILE
#define NOPROFILER
#define NORASTEROPS
#define NORESOURCE
#define NOSOUND
#define NOSYSCOMMANDS
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOWH
#define NOWINOFFSETS

/* End AddDef created defines */

#define STRICT

#include <windows.h>
#include "idmacro.h"

#include "header.h"
#include "dialogs.h"
#include "menu.h"
#include "help.h"
#include "defines.h"
#include "text.h"

/* lint -e755 */

/***************************************************************************

    FUNCTION:	DoDialogBox

    PURPOSE:	Create a dialog box and return its results

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	08-Jun-1991 [ralphw]

***************************************************************************/

UINT _pascal DoDialogBox(UINT id, HWND hwndParent, const DLGPROC lpfnDlgProc)
{
    UINT    uReturnValue;
    DLGPROC lpfn;

    lpfn = (DLGPROC) MakeProcInstance((FARPROC) lpfnDlgProc, hinstApp);
    uReturnValue = DialogBox(hinstApp, MAKEINTRESOURCE(id), hwndParent, lpfn);
    FreeProcInstance((FARPROC) lpfn);
    return(uReturnValue);
}

/***************************************************************************

    FUNCTION:	ChooseLesson

    PURPOSE:	Let's user select lesson to run

    RETURNS:

    COMMENTS:
	Only used in the non-release version where we need to test out
	various lessons

    MODIFICATION DATES:
	01-Jul-1991 [ralphw]

***************************************************************************/

BOOL CALLBACK ChooseLesson(HWND hdlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{

#ifdef PRIVATE
    switch (uMsg) {
	case WM_INITDIALOG:
	    return (TRUE);

	case WM_COMMAND:
	    switch((UINT) wParam) {
		case ID_MOUSE_END:
		    EndDialog(hdlg, CHG_MOUSE_END);
		    break;

		case ID_RESTART:
		    EndDialog(hdlg, CHG_RESTART);
		    break;

		case IDD_MOUSE_LESSONS:
		    EndDialog(hdlg, CHG_MENU_MOUSE_INTRO);
		    break;

		case ID_POINTING:
		    EndDialog(hdlg, CHG_MENU_POINTER_INTRO);
		    break;

		case ID_SINGLE_CLICK:
		    EndDialog(hdlg, CHG_MENU_CLICK_INTRO);
		    break;

		case ID_DBL_CLICK:
		    EndDialog(hdlg, CHG_MENU_DBL_INTRO);
		    break;

		case ID_DRAG:
		    EndDialog(hdlg, CHG_MENU_DRAG_CHILD);
		    break;

		case ID_DBL_PRACTICE:
		    EndDialog(hdlg, CHG_MENU_DBL_PRACTICE);
		    break;

		case ID_INTRO_WINDOW:
		    EndDialog(hdlg, CHG_MENU_WINDOW_INTRO);
		    break;

		case ID_OPEN_GROUP:
		    EndDialog(hdlg, CHG_MENU_GROUP_INTRO);
		    break;

		case ID_OPEN_APP:
		    EndDialog(hdlg, CHG_MENU_APP_OPEN_INTRO);
		    break;

		case ID_MAX:
		    EndDialog(hdlg, CHG_MENU_MAX_INTRO);
		    break;

		case ID_RESTORE_MAX:
		    EndDialog(hdlg, CHG_MENU_RESTORE_MAX_INTRO);
		    break;

		case ID_MINIMIZE:
		    EndDialog(hdlg, CHG_MENU_MIN_INTRO);
		    break;

		case ID_RESTORE_MIN:
		    EndDialog(hdlg, CHG_MENU_RESTORE_MIN_INTRO);
		    break;

		case ID_MOVE:
		    EndDialog(hdlg, CHG_MENU_MOVING_INTRO);
		    break;

		case ID_SIZE:
		    EndDialog(hdlg, CHG_MENU_SIZING_INTRO);
		    break;

		case ID_MENU:
		    EndDialog(hdlg, CHG_MENU_MENU_INTRO);
		    break;

		case ID_DIALOG:
		    EndDialog(hdlg, CHG_MENU_DIALOG_INTRO);
		    break;

		case ID_BUSYBOX:
		    EndDialog(hdlg, CHG_MENU_DLG_CONTROLS_INTRO);
		    break;

		case ID_FOCUS:
		    EndDialog(hdlg, CHG_MENU_FOCUS_INTRO);
		    break;

		case ID_CLOSING:
		    EndDialog(hdlg, CHG_MENU_CLOSING_INTRO);
		    break;

		case IDD_EXIT_TUTORIAL:
		    DestroyWindow(hwndMaster);
		    EndDialog(hdlg, CHG_MENU_EXIT_TUTORIAL);
		    break;

		case ID_END:
		    EndDialog(hdlg, CHG_MENU_TUTORIAL_ENDING);
		    break;

		case IDCANCEL:
		default:
		    EndDialog(hdlg, CHG_MENU_NOCHANGE);
		    break;
	    }
	    break;
    }
#endif
    return (FALSE);
}



/***************************************************************************

    FUNCTION:	FakeFileOpen

    PURPOSE:	Looks like a normal File Open dialog box, only we control
		what filenames are displayed

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	14-Sep-1991 [ralphw]

***************************************************************************/

int CALLBACK FakeFileOpen(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    SZ szBuf[100];
    PSTR psz;
    RECT rc;

    switch (uMsg) {
	case WM_MENUSELECT:
	case WM_SYSCOMMAND:
	case WM_LBUTTONUP:
	    doHint(0);
	    return 0;

	case WM_INITDIALOG:
	    (void) idListBox_AddString(IDLB_FILES,
		GetStringResource(IDS_FILENAME3));
	    (void) idListBox_AddString(IDLB_FILES,
		GetStringResource(IDS_FILENAME2));
	    (void) idListBox_AddString(IDLB_FILES,
		GetStringResource(IDS_FILENAME1));
	    fsCurDialog = CUR_DIALOG_OPEN;
	    hwndCurDlg = hwndDlg;
	    GetWindowRect(hwndDlg, &rc);
	    if (rc.right > offXDesktop + nClientWidth) {
		MoveWindow(hwndDlg, offXDesktop + 190, offYDesktop + 10,
		    offXDesktop + (nClientWidth - 190), offYDesktop + 307,
		    FALSE);
	    }
	    return (TRUE);

	case WM_COMMAND:
	    if (fDrawCue) {
		RemoveCueMsg();
	    }

	    switch (wParam) {
		case IDOK:
		    if (!fShowingToMe) {
			if (idEdit_GetTextLength(ID_FILE_NAME) < 1) {
			    doHint(IDH_OKAY_NO_SEL_HINT);
			    break;
			}
			strcpy(szBuf, GetStringResource(IDS_WRITE_TITLE));
			strcat(szBuf, GetStringResource(IDS_COLON_SEPARATOR));
			psz = szBuf + strlen(szBuf);
			(void) idEdit_GetText(ID_FILE_NAME, psz, sizeof(szBuf));
			strupr(psz);
			SetWindowText(hwndWrite, szBuf);

			// Find out which ice cream file it is

			for (iIceCreamFile = 0; iIceCreamFile < 3;
				iIceCreamFile++) {
			    if (stricmp(psz, GetStringResource(IDS_FILENAME1 +
				    iIceCreamFile)) == 0)
				break;
			}

			// If the user typed their own, use chocolate

			if (iIceCreamFile > 2) {
			    iIceCreamFile = 0;

			    // Force the title to chocolate

			    strcpy(szBuf, GetStringResource(IDS_WRITE_TITLE));
			    strcat(szBuf, GetStringResource(IDS_COLON_SEPARATOR));
			    psz = szBuf + strlen(szBuf);
			    strcpy(psz, GetStringResource(IDS_FILENAME1));
			    strupr(psz);
			    SetWindowText(hwndWrite, szBuf);
			}
			fsCurDialog = 0;
			NextScreen();
		    }
		    break;

		case IDCANCEL:
		    SetFocus(hwndClient);
		    ProcessInputCharacter(hwndDlg, VK_ESCAPE);
		    return FALSE;

		case ID_DIRECTORIES:
		case ID_DRIVES:
		case ID_CANCEL_BTN:
		    fDrawCue = TRUE;
		    GetDlgItemText(hwndDlgOpen, ID_FILE_NAME, szBuf, sizeof(szBuf));

		    // Has the user chosen a filename yet?

		    if (szBuf[0] == '\0')
			DrawClickCue(hdcDesktop, NULL, IDH_CANCEL_NO_SEL_HINT);
		    else
			DrawClickCue(hdcDesktop, NULL, IDH_CANCEL_FILE_SEL_HINT);

		    return FALSE;
	    }

	    if (HIWORD(lParam) == LBN_SELCHANGE) {
		(void) idListBox_GetText(IDLB_FILES,
		    idListBox_GetCurSel(IDLB_FILES), szBuf);
		idEdit_SetText(ID_FILE_NAME, szBuf);
	    }
	    return FALSE;

	default:
	    return FALSE;
    }
    return FALSE;
}

/***************************************************************************

    FUNCTION:	MenuDlgProc

    PURPOSE:	The 'real' change lesson command, activated from the Menu
		button.

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	24-Oct-1991 [ralphw]

***************************************************************************/

BOOL CALLBACK MenuDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    int i;

    switch (uMsg) {
	case WM_INITDIALOG:

	    hfontBold = CreateLogFont(hdcClient, txtHelv, 10, TRUE, FALSE);

	    // Set the font for all text controls to 10-pt Sans Serif

	    for (i = IDMTXT_START; i <= IDMTXT_BEGIN_MOUSE; i++)
		SendDlgItemMessage(hwndDlg, i, WM_SETFONT,
		    (WPARAM) hfontHelv10Normal, FALSE);

	    hfontTmsRmn22 = CreateLogFont(hdcClient, txtTmsRmn, 22,
		TRUE, FALSE);

	    SendDlgItemMessage(hwndDlg, IDM_CONTENTS, WM_SETFONT,
		(WPARAM) hfontTmsRmn22, FALSE);
	    SendDlgItemMessage(hwndDlg, IDMTXT_WINDOW, WM_SETFONT,
		(WPARAM) hfontBold, FALSE);
	    SendDlgItemMessage(hwndDlg, IDMTXT_MOUSE_LESSONS, WM_SETFONT,
		(WPARAM) hfontBold, FALSE);

	    fsCurDialog = CUR_DIALOG_CONTENTS;
	    hwndCurDlg = hwndDlg;

	    return (TRUE);

	case WM_COMMAND:
	    if (fDrawCue)
		RemoveCueMsg();

	    switch((UINT) wParam) {
		case IDCANCEL:
		    EndDialog(hwndDlg, CHG_MENU_NOCHANGE);
		    break;

		case ID_RESTART:
		    EndDialog(hwndDlg, CHG_RESTART);
		    break;

		case ID_START:
		    EndDialog(hwndDlg, CHG_MENU_GROUP_INTRO);
		    break;

		case ID_MOVE:
		    EndDialog(hwndDlg, CHG_MENU_MAX_INTRO);
		    break;

		case ID_MENUS:
		    EndDialog(hwndDlg, CHG_MENU_MENU_INTRO);
		    break;

		case ID_DIALOG_BOXES:
		    EndDialog(hwndDlg, CHG_MENU_DLG_CONTROLS_INTRO);
		    break;

		case ID_SWITCH:
		    EndDialog(hwndDlg, CHG_MENU_FOCUS_INTRO);
		    break;

		case ID_CLOSE:
		    EndDialog(hwndDlg, CHG_MENU_CLOSING_INTRO);
		    break;

		case ID_EXIT:
		    EndDialog(hwndDlg, CHG_MENU_EXIT_TUTORIAL);
		    break;

		case ID_INSTRUCTIONS:
		    EndDialog(hwndDlg, CHG_MENU_INSTRUCTIONS);
		    break;

		case IDD_MOUSE_LESSONS:
		    EndDialog(hwndDlg, CHG_MENU_MOUSE_INTRO);
		    break;
	    }
	    break;

	case WM_LBUTTONUP:
	    if (nCueClickStr == IDS_MENU_ERROR && fDrawCue)
		break;

	    SetRect(&rcClickObject, 640 / 2 + 100, 480 / 2, 0, 0);
	    DrawClickCue(hdcDesktop, NULL, IDS_MENU_ERROR);
	    fDrawCue = TRUE;
	    break;
    }
    return FALSE;
}

/***************************************************************************

    FUNCTION:	InstructionDlgProc

    PURPOSE:	Process instruction dialog box

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	24-Nov-1991 [ralphw]

***************************************************************************/

BOOL CALLBACK InstructionDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    int   i;

    switch (uMsg) {
	case WM_INITDIALOG:

	    GetBmpFromTopic(IDH_BMP_ESC_KEY, &bpdEscKey);

	    hfontBold = CreateLogFont(hdcClient, txtHelv, 10, TRUE, FALSE);
	    hfontTmsRmn22 = CreateLogFont(hdcClient, txtTmsRmn, 22,
		TRUE, FALSE);

	    // Set the font for all text controls to 10-pt Sans Serif

	    for (i = IDTXT_CLICK1; i <= IDTXT_EXIT; i++)
		SendDlgItemMessage(hwndDlg, i, WM_SETFONT,
		    (WPARAM) hfontHelv10Normal, FALSE);
	    SendDlgItemMessage(hwndDlg, IDTXT_INSTRUCTIONS, WM_SETFONT,
		(WPARAM) hfontTmsRmn22, FALSE);
	    SendDlgItemMessage(hwndDlg, IDTXT_TITLE_TEXT_BOX, WM_SETFONT,
		(WPARAM) hfontBold, FALSE);
	    SendDlgItemMessage(hwndDlg, IDTXT_TITLE_NAV_BAR, WM_SETFONT,
		(WPARAM) hfontBold, FALSE);
	    SendDlgItemMessage(hwndDlg, IDTXT_RETURN, WM_SETFONT,
		(WPARAM) hfontBold, FALSE);

	    fsCurDialog = CUR_DIALOG_INSTRUCTIONS;
	    hwndCurDlg = hwndDlg;

	    return (TRUE);

	case WM_COMMAND:
	    switch((UINT) wParam) {
		case IDOK:
		case IDCANCEL:
		    if (fDrawCue)
			RemoveCueMsg();
		    REMOVEOBJECT(&hfontBold);
		    REMOVEOBJECT(&hfontTmsRmn22);
		    REMOVEOBJECT(&bpdEscKey.hbmp);
		    EndDialog(hwndDlg, TRUE);
		    break;

		default:
		    doHint(IDS_INSTRUCTION_ERROR);
		    break;
	    }
	    break;

	case WM_LBUTTONUP:
	    doHint(IDS_INSTRUCTION_TXT_ERROR);
	    break;
    }
    return FALSE;
}

/***************************************************************************

    FUNCTION:	BmpCtrlProc

    PURPOSE:	Displays a bitmap for the control

    RETURNS:

    COMMENTS:

    MODIFICATION DATES:
	04-Dec-1991 [ralphw]

***************************************************************************/

LRESULT CALLBACK BmpCtrlProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    int 	id;
    BMPDATA	bpd;

    switch(uMsg) {
	case WM_LBUTTONUP:
	    if (fsCurDialog == CUR_DIALOG_INSTRUCTIONS)
		doHint(IDS_INSTRUCTION_ERROR);
	    else
		doHint(0);
	    return 0;

	case WM_PAINT:
	    id = GetDlgCtrlID(hwnd);
	    switch (id) {
		case ID_COMBO_BOX:
		    memcpy(&bpd, &bpdCombo, sizeof(BMPDATA));
		    break;

		case ID_DRIVES:
		    memcpy(&bpd, &bpdDrives, sizeof(BMPDATA));
		    break;

		case ID_DIRECTORIES:
		    memcpy(&bpd, &bpdDirs.hbmp, sizeof(BMPDATA));
		    break;

		case ID_BMP_KEY:
		    memcpy(&bpd, &bpdEscKey.hbmp, sizeof(BMPDATA));
		    break;

		default:
		    wassert("Unknown control id" == NULL);
		    BeginPaint(hwnd, &ps);
		    EndPaint(hwnd, &ps);
		    return 0;
	    }

	    BeginPaint(hwnd, &ps);
	    BlitToDC(ps.hdc, hdcMemory, bpd.hbmp, &bpd.rc);
	    EndPaint(hwnd, &ps);
	    return 0;
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}
