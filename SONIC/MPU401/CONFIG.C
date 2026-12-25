/****************************************************************************
 *
 *   config.c
 *
 *   Copyright (c) 1991 Microsoft Corporation.  All Rights Reserved.
 *
 ***************************************************************************/

#include <windows.h>
#include <mmsystem.h>
#include "mpu401.h"

/*****************************************************************************

    strings

 ****************************************************************************/ 

// put into this NON-FIXED code segment--keep crud out of FIXED DS!!!
static char _based(_segname("_CODE")) gszHexFormat[] = "%X";
static char _based(_segname("_CODE")) gszIntFormat[] = "%d";


/*****************************************************************************

    internal function prototypes

 ****************************************************************************/ 

static int NEAR PASCAL PortToId(WORD wPort)
{
    switch(wPort)
    {
        case 0x300:  return IDC_300;
        case 0x320:  return IDC_320;
        case 0x330:  return IDC_330;
        case 0x332:  return IDC_332;
        case 0x334:  return IDC_334;
        case 0x336:  return IDC_336;
        default:     return -1;
    }                              
}

static WORD NEAR PASCAL IdToPort(int id)
{
    switch(id)
    {
        case IDC_300:  return 0x300;
        case IDC_320:  return 0x320;
        case IDC_330:  return 0x330;
        case IDC_332:  return 0x332;
        case IDC_334:  return 0x334;
        case IDC_336:  return 0x336;
        default:       return (WORD)-1;
    }
}

static int NEAR PASCAL IntToId(BYTE bInt)
{
    switch(bInt)
    {
        case 2:  return IDC_9;
        case 3:  return IDC_3;
        case 4:  return IDC_4;
        case 5:  return IDC_5;
        case 6:  return IDC_6;
        case 7:  return IDC_7;
        case 9:  return IDC_9;
        default: return -1;
    }
}

static BYTE NEAR PASCAL IdToInt(int id)
{
    switch(id)
    {
        case IDC_3:  return 3;
        case IDC_4:  return 4;
        case IDC_5:  return 5;
        case IDC_6:  return 6;
        case IDC_7:  return 7;
        case IDC_9:  return 9;
        default:     return (BYTE)-1;
    }
}


static void NEAR PASCAL ConfigErrorMsgBox( HWND hDlg, WORD wStringId )
{
    char    szPname[MAXPNAMELEN];
    char    szErrorBuffer[MAX_ERR_STRING]; // buffer for error messages

    LoadString(ghModule, IDS_MPU401PRODUCT, szPname, MAXPNAMELEN);
    LoadString(ghModule, wStringId, szErrorBuffer, sizeof(szErrorBuffer));
    MessageBox(hDlg, szErrorBuffer, szPname, MB_OK|MB_ICONEXCLAMATION);
}


void FAR PASCAL ConfigRemove( void )
{
    WritePrivateProfileString(gszDriverName, NULL, NULL, gszIniFile);
}


/****************************************************************************
 * @doc INTERNAL
 *
 * @api int | Config | This puts up the configuration dialog box.
 *
 * @parm HWND | hWnd | Our Window handle.
 *
 * @parm HANDLE | hModule | Our module handle.
 *
 * @rdesc Returns whatever was returned from the dialog box procedure.
 ***************************************************************************/

int FAR PASCAL Config(HWND hWnd, HANDLE hModule)
{
    return DialogBox(hModule, MAKEINTATOM(DLG_CONFIG), hWnd, (FARPROC)ConfigDlgProc);
}

/****************************************************************************
 * @doc INTERNAL
 *
 * @api void | GetPortAndInt | Determines which port and interrupt settings
 *     the user has chosen in the configuration dialog box.
 *
 * @parm HWND | hDlg | Handle to the configuration dialog box.
 *
 * @rdesc HIWORD = new int, LOWORD = new int
 ***************************************************************************/

static DWORD NEAR PASCAL GetPortAndInt(HWND hDlg)
{
    WORD wNewPort   = -1;       // new port chosen by user in config box
    BYTE bNewInt    = -1;       // new interrupt chosen
    int  id;

    for (id = IDC_FIRSTPORT; id <= IDC_LASTPORT; id++)
        if (IsDlgButtonChecked(hDlg, id))
        {
            wNewPort = IdToPort(id);
            break;
        }

    for (id = IDC_FIRSTINT; id <= IDC_LASTINT; id++)
        if (IsDlgButtonChecked(hDlg, id))
        {
            bNewInt = IdToInt(id);
            break;
        }

    return MAKELONG(wNewPort, bNewInt);
}

/****************************************************************************
 * @doc INTERNAL
 *
 * @api int | ConfigDlgProc | Dialog proc for the configuration dialog box.
 *
 * @parm HWND | hDlg | Handle to the configuration dialog box.
 *
 * @parm WORD | msg | Message sent to the dialog box.
 *
 * @parm WORD | wParam | Message dependent parameter.
 *
 * @parm LONG | lParam | Message dependent parameter.
 *
 * @rdesc Returns DRVCNF_RESTART if the user has changed settings, which will
 *     cause the drivers applet which launched this to give the user a
 *     message about having to restart Windows for the changes to take
 *     effect.  If the user clicks on "Cancel" or if no settings have changed,
 *     DRVCNF_CANCEL is returned.
 ***************************************************************************/
int FAR PASCAL _loadds ConfigDlgProc(HWND hDlg, WORD msg, WORD wParam, LONG lParam)
{
    char    buf[20];        // buffer to write profile string into
    DWORD   dw;
    WORD    wNewPort;       // new port chosen by user in config box
    BYTE    bNewInt;        // new interrupt chosen
    int     id;

    switch (msg)
    {
        case WM_INITDIALOG:
            bNewInt = ConfigGetIRQ();
            wNewPort = ConfigGetPortBase();

            if ((id = PortToId(wNewPort)) != -1)
                CheckRadioButton(hDlg, IDC_FIRSTPORT, IDC_LASTPORT, id);

            if ((id = IntToId(bNewInt)) != -1)
                CheckRadioButton(hDlg, IDC_FIRSTINT, IDC_LASTINT, id);
            break;

        case WM_COMMAND:
            switch (wParam)
            {
                case IDOK:
                    dw = GetPortAndInt(hDlg);              
                    wNewPort = LOWORD(dw);
                    bNewInt  = (BYTE)HIWORD(dw);

                    if (InitVerifyConfiguration(wNewPort, bNewInt))
                    {
                        ConfigErrorMsgBox(hDlg, IDS_ERRBADCONFIG);
                        break;
                    }

                    // settings are valid, so write them out...
                    wsprintf(buf, gszHexFormat, wNewPort);
                    WritePrivateProfileString(gszDriverName, gszPortKey, buf, gszIniFile);
                    wsprintf(buf, gszIntFormat, bNewInt);
                    WritePrivateProfileString(gszDriverName, gszIntKey, buf, gszIniFile);

                    dw = InitGetConfiguration();
                    if ((wNewPort != LOWORD(dw)) || (bNewInt != (BYTE)HIWORD(dw)))
                        EndDialog(hDlg, DRVCNF_RESTART);
                    else
                        EndDialog(hDlg, DRVCNF_CANCEL);
                    break;

                case IDCANCEL:
                    EndDialog(hDlg, DRVCNF_CANCEL);
                    break;

                case IDC_300:
                case IDC_320:
                case IDC_330:
                case IDC_332:
                case IDC_334:
                case IDC_336:
                    CheckRadioButton(hDlg, IDC_FIRSTPORT, IDC_LASTPORT, wParam);
                    break;

                case IDC_3:
                case IDC_4:
                case IDC_5:
                case IDC_6:
                case IDC_7:
                case IDC_9:
                    CheckRadioButton(hDlg, IDC_FIRSTINT, IDC_LASTINT, wParam);
                    break;

                default:
                    break;
            }
            break;

        default:
            return FALSE;
    }

    return TRUE;
}
