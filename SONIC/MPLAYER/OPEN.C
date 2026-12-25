/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/*
 * open.c
 *
 * This file houses the code that controls the 'Open Device or File' dialog.
 *
 */


/* include files */

#include <windows.h>
#include <commdlg.h>
#include <mmsystem.h>
#include "mplayer.h"

/*
 * Static variables
 *
 * WARNING: <gachFile> and <gachDevice> are only for use in this file!
 * They will become invalid at random times (e.g. an unsuccessful open).
 * <gachFileDevice> is the name of the currently-open file/device
 * (if <gwDeviceID> is not NULL).
 *
 */

extern HMENU    ghMenu;                      /* handle to main menu           */
extern HMENU    ghDeviceMenu;                /* handle to the Device menu     */                 
extern WORD     gwNumDevices;                /* number of available devices   */
extern WORD     gwCurDevice;
extern PSTR     gpchFilter;

static SZCODE   aszNULL[] = "";
static SZCODE   aszDialog[] = "MciOpenDialog";

WORD FAR PASCAL _export MCIOpenDlgHook(HWND hwnd, unsigned msg, WORD wParam, LONG lParam);

WORD NEAR PASCAL IsMCIDevice(LPSTR szDevice);

/*
 * fOK = DoOpen()
 *
 * Invoke the standard "File Open" dialog
 *
 * Return TRUE if and only if a new file is successfully opened.
 *
 */

BOOL FAR PASCAL DoOpen(void)
{
    OPENFILENAME    ofn;
    char            achFile[_MAX_PATH + 1];     /* file or device name buffer    */
    char            achTitle[80];   /* string holding the title bar name      */
    BOOL	    f;

    if (!LoadString(ghInst, IDS_OPENTITLE, achTitle, sizeof(achTitle)))
        return Error(ghwndApp, IDS_OUTOFMEMORY);

    *achFile = (char)0;
    /* Display the dialog box */

    ofn.lStructSize = sizeof(OPENFILENAME);
    ofn.hwndOwner = ghwndApp;
    ofn.hInstance = ghInst;
    ofn.lpstrFilter = gpchFilter;   // in init.c

    ofn.lpstrCustomFilter = NULL;
    ofn.nMaxCustFilter = 0;

    if (gwCurDevice == 0)
        ofn.nFilterIndex = gwNumDevices+1;      // select "All Files"
    else
        ofn.nFilterIndex = gwCurDevice;

    ofn.lpstrFile = achFile;
    ofn.nMaxFile = sizeof(achFile);
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.lpstrTitle = achTitle;
    ofn.Flags = OFN_ENABLEHOOK |
                OFN_ENABLETEMPLATE |
                OFN_HIDEREADONLY |
                OFN_FILEMUSTEXIST |
                OFN_PATHMUSTEXIST;
    ofn.nFileOffset = 0;
    ofn.nFileExtension = 0;
    ofn.lpstrDefExt = NULL;
    ofn.lCustData = 0;
    ofn.lpfnHook = MakeProcInstance((FARPROC)MCIOpenDlgHook, ghInst);
    ofn.lpTemplateName = aszDialog;

    f = GetOpenFileName(&ofn);

    FreeProcInstance((FARPROC)ofn.lpfnHook);

    if (f) {
        //
        // get the device selected in the dialog...
        //
        if (ofn.nFilterIndex == gwNumDevices+1)
            gwCurDevice = 0;    // all files
        else
            gwCurDevice = (WORD)ofn.nFilterIndex;

        OpenMciDevice(achFile, gwCurDevice);
    }

    return f;
}

BOOL FAR PASCAL OpenMciDevice(LPSTR szFile, WORD wDevice)
{
    HCURSOR         hcurPrev;       /* handle to the pre-hourglass cursor     */
    BOOL            f;

    if (wDevice == 0 && (wDevice = IsMCIDevice(szFile)))
        return DoChooseDevice(wDevice);

    gwCurDevice = wDevice;

    hcurPrev = SetCursor(LoadCursor(NULL, IDC_WAIT));

    /* Avoid the appearance of a half-painted window - update it now */
    UpdateWindow(ghwndApp);

    //
    // open the device/file
    //
    if (garMciDevices[gwCurDevice].wDeviceType & DTMCI_FILEDEV)
        f = OpenMCI(szFile, garMciDevices[gwCurDevice].szDevice);
    else
        f = OpenMCI(aszNULL, garMciDevices[gwCurDevice].szDevice);

    UpdateDisplay();
    CheckDeviceMenu();
    SetCursor(hcurPrev);

    return f;
}

BOOL FAR PASCAL DoChooseDevice(WORD wID)
{
    BOOL f;

    //
    // is this a valid device id?
    //
    if (wID < 1 || wID > gwNumDevices)
        return FALSE;

    //
    //	set gwCurDevice to wID
    //
    gwCurDevice = wID;

    //
    // if this device does files, bring up the open dialog else just open it!
    //
    if (garMciDevices[gwCurDevice].wDeviceType & DTMCI_FILEDEV)
        f = DoOpen();
    else
        f = OpenMciDevice(aszNULL, gwCurDevice);

    return f;
}

WORD FAR PASCAL _export MCIOpenDlgHook(HWND hwnd, unsigned msg, WORD wParam, LONG lParam)
{
    BOOL	f;
    WORD        w;

    switch (msg) {
        case WM_COMMAND:
            switch (wParam) {
                case cmb1:
                    if (HIWORD(lParam) == CBN_SELCHANGE)
                        goto init_dialog;
                    break;

                case IDOK:
                    //
                    // get the current device from the combo box, if it does not
                    // handle files allow the user to close the dialog anyway.
                    //
                    w = (WORD)SendDlgItemMessage(hwnd, cmb1, CB_GETCURSEL, 0, 0L) + 1;
                    f = (w > gwNumDevices) || (garMciDevices[w].wDeviceType & DTMCI_FILEDEV);

                    if (!f) {
                        PostMessage(hwnd, WM_COMMAND, IDABORT, TRUE);
                        return TRUE;
                    }
            }
            break;

        case WM_INITDIALOG:
init_dialog:
            //
            // get the current device from the combo box, if it does not
            // handle files disable the file controls
            //
            w = (WORD)SendDlgItemMessage(hwnd, cmb1, CB_GETCURSEL, 0, 0L) + 1;
            f = (w > gwNumDevices) || (garMciDevices[w].wDeviceType & DTMCI_FILEDEV);

            EnableWindow(GetDlgItem(hwnd, stc3), f);
            EnableWindow(GetDlgItem(hwnd, edt1), f);
            EnableWindow(GetDlgItem(hwnd, lst1), f);
            EnableWindow(GetDlgItem(hwnd, lst2), f);
            EnableWindow(GetDlgItem(hwnd, stc1), f);
            EnableWindow(GetDlgItem(hwnd, cmb2), f);
            break;
    }
    
    return FALSE;
}

//
//  find the device, the user just opened.  we normaly should know what
//  was opened, but in the auto-open case MCI will pick a device for us.
//
//  determines what device is associated with <gwDeviceID> and
//  set the <gwCurDevice> global, and check the device menu.
//
//  called by MCI.C!MCIOpen() whenever a new device is opened successfuly
//
void FAR PASCAL CheckDeviceMenu(void)
{
    MCI_SYSINFO_PARMS	mciSysInfo;
    DWORD               dw;
    WORD                w;
    char                achDevice[80];

    //
    // assume failure.
    //
    gwCurDevice = 0;
    achDevice[0] = 0;
    
    mciSysInfo.dwCallback = 0L;
    mciSysInfo.lpstrReturn = achDevice;
    mciSysInfo.dwRetSize = sizeof(achDevice);
    mciSysInfo.dwNumber = 0;
    mciSysInfo.wDeviceType = 0;
    mciSysInfo.wReserved0 = 0;
    
    dw = mciSendCommand(gwDeviceID, MCI_SYSINFO, 
	    MCI_SYSINFO_INSTALLNAME,
            (DWORD)(LPVOID)&mciSysInfo);

    for (w=1; w<=gwNumDevices; w++)
    {
        if (lstrcmpi(achDevice, garMciDevices[w].szDevice) == 0)
        {
            gwCurDevice = w;
            CheckMenuItem(ghMenu, IDM_DEVICE0+w, MF_BYCOMMAND | MF_CHECKED);
        }
        else
        {
            CheckMenuItem(ghMenu, IDM_DEVICE0+w, MF_BYCOMMAND | MF_UNCHECKED);
        }
    }

    if (gwCurDevice == 0)
    {
        DPF("CheckDeviceMenu: Unable to find device\n");
    }
}

//
//  find the device, given a MCI device name.
//
WORD NEAR PASCAL IsMCIDevice(LPSTR szDevice)
{
    WORD                w;

    for (w=1; w<=gwNumDevices; w++)
    {
        if (lstrcmpi(szDevice, garMciDevices[w].szDevice) == 0 ||
            lstrcmpi(szDevice, garMciDevices[w].szDeviceName) == 0)

            return w;
    }

    return 0;
}
