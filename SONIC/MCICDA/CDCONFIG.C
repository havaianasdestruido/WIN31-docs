#include <windows.h>
#include <mmsystem.h>
#include <mmddk.h>
#include "mcicda.h"
#include "cdconfig.h"
#include "cda.h"

#define MAXINILENGTH 128

#define SZCODE char _based(_segname("_CODE"))

static SZCODE szIniFile[] = "system.ini";
static SZCODE szNull[] = "";
static WORD numdrives;

static LPSTR PASCAL NEAR GetTail(LPSTR  pch)
{
    while (*pch && *pch != ' ') 
        pch++;

    while (*pch == ' ')
        pch++ ;

    return (pch);
}

static WORD PASCAL NEAR GetCmdParam (LPDRVCONFIGINFO lpdci)
{
    char sz[MAXINILENGTH];
    LPSTR lpsz;

    if ((lpdci->dwDCISize == sizeof(DRVCONFIGINFO)) && GetPrivateProfileString(
        lpdci->lpszDCISectionName,
        lpdci->lpszDCIAliasName,
        szNull,  sz, MAXINILENGTH, szIniFile))
    {

        lpsz = GetTail (sz);
        if (*lpsz == '\0' || *lpsz < '0' || *lpsz > '9')
            return 0;
        else
            return *lpsz - '0';
    } else
        return 0;
}

static void PASCAL NEAR PutCmdParam(LPDRVCONFIGINFO lpdci, WORD nDrive)
{
    char sz[MAXINILENGTH];
    LPSTR lpch;
    
    if ((lpdci->dwDCISize == sizeof(DRVCONFIGINFO)) && GetPrivateProfileString(
        lpdci->lpszDCISectionName,
        lpdci->lpszDCIAliasName,
        szNull,  sz, MAXINILENGTH-5, szIniFile))
        {
        sz[MAXINILENGTH-1] = 0;
        lpch = GetTail(sz);

        if (lpch > (LPSTR)sz && *(lpch - 1) != ' ')
            *lpch++ = ' ';

        *lpch++ = (char)(nDrive + '0');
        *lpch = '\0';
        WritePrivateProfileString(
            lpdci->lpszDCISectionName,
            lpdci->lpszDCIAliasName,
            sz, szIniFile);
        }
}

BOOL FAR PASCAL _loadds ConfigDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    WORD i;
    HWND hListbox;
    static LPDRVCONFIGINFO lpdci;


    switch (msg) {
    case WM_INITDIALOG:
    {
        char aszFormat[32];

        hListbox = GetDlgItem (hDlg, C_DRIVE_LIST);
	LoadString(hInstance, IDS_DRIVE, aszFormat, sizeof(aszFormat));

        lpdci = (LPDRVCONFIGINFO)lParam;
        for (i = 0; i < numdrives; ++i)
        {
            char item_name[32];

            wsprintf(item_name, aszFormat, i);
            SendMessage (hListbox, LB_ADDSTRING, 0, (LPARAM)(LPSTR)item_name);
        }
        i = GetCmdParam(lpdci);
        SendMessage (hListbox, LB_SETCURSEL, (WPARAM)i, 0);
        break;
    }

    case WM_COMMAND:
        switch ((WORD)wParam)
            {
            case IDOK:

                hListbox = GetDlgItem (hDlg, C_DRIVE_LIST);

                i = (WORD)(DWORD)SendMessage (hListbox, LB_GETCURSEL, 0, 0L);
                if (i != LB_ERR)
                    PutCmdParam(lpdci, i);
                EndDialog(hDlg, DRVCNF_OK);
                break;

            case IDCANCEL:
                EndDialog(hDlg, DRVCNF_CANCEL);
                break;

            default:
                break;
            }
        break;

    default:
        return FALSE;
        break;
    }

    return TRUE;
}

static void PASCAL NEAR DisplayMessage(
	HWND	hwndParent,
	WORD	wMessageID)
{
	char	aszCaption[128];
	char	aszMessage[128];

	LoadString(hInstance, wMessageID, aszMessage, sizeof(aszMessage));
	LoadString(hInstance, IDS_CONFIGCAPTION, aszCaption, sizeof(aszCaption));
	MessageBox(hwndParent, aszMessage, aszCaption, MB_ICONINFORMATION | MB_OK);
}

int PASCAL FAR CDAConfig (HWND hwndParent, LPDRVCONFIGINFO lpInfo)
{
    int iResult;

    iResult = DRVCNF_CANCEL;

    numdrives = CDA_init_audio(NULL);

    if (!numdrives || numdrives == -1)
        DisplayMessage(hwndParent, IDS_NODRIVES);
    else if (numdrives == 1)
        DisplayMessage(hwndParent, IDS_ONEDRIVE);
    else
        iResult = DialogBoxParam(hInstance, MAKEINTRESOURCE(IDD_CONFIG), hwndParent, ConfigDlgProc, (LPARAM)lpInfo);
    CDA_terminate_audio ();

    return iResult;
}
