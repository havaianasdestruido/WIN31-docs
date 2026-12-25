/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/*
 * init.c
 *
 * This file houses the discardable code used at initialization time.
 * Among other things, this code reads .INI information and looks for
 * MCI devices.
 *
 */

/* include files */

#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>
#include "mplayer.h"
#include "sbutton.h"
#include "sscroll.h"

int FAR _cdecl atoi(const char FAR *);

/*
 * Static variables
 *
 */

HANDLE  ghInstPrev;

char    gachAppName[40];            /* string holding the name of the app.    */
char	aszNotReadyFormat[32];
char    aszReadyFormat[32];

char    gszMPlayerIni[40];          /* name of private .INI file              */
char    gszHelpFileName[_MAX_PATH]; /* name of the help file                  */

PSTR    gpchFilter;                 /* GetOpenFileName() filter */

////////////////////////////////////////////
// these strings *must* be in DGROUP!
static char     aszNULL[]       = "";
static char     aszAllFiles[]   = "*.*";
////////////////////////////////////////////

// strings for registration database
static	SZCODE aszKeyApp[] = "mplayer";
static	SZCODE aszShellOpenCommand[] = "\\shell\\open\\command";
static	SZCODE aszAppLaunch[] = ".exe %1";
static	SZCODE aszKeyMid[] = ".rmi";
static  SZCODE aszKeyRMI[] = ".mid";

static  SZCODE aszFormatExts[]   = "%ls;*.%ls";
static  SZCODE aszFormatExt[]    = "*.%ls";
static  SZCODE aszFormatFilter[] = "%ls (%ls)";
static  SZCODE aszPositionFormat[]= "%d,%d";
static  SZCODE aszScaleFormat[]  = "%d";

static  SZCODE aszDeviceSection[]   = "Devices";
static  SZCODE aszSysIniTime[]      = "SysIni";
static  SZCODE aszDisplayPosition[] = "DisplayPosition";
static  SZCODE aszOptionsSection[]  = "Options";
static  SZCODE aszScale[]           = "Scale";
static  SZCODE aszDecimal[]         = "sDecimal";
static  SZCODE aszTime[]            = "sTime";
static  SZCODE aszWinIni[]          = "win.ini";
        SZCODE aszIntl[]            = "intl";
        char   chDecimal            = '.';
        char   chTime               = ':';

static SZCODE   gszWinIniSection[]    = "MCI Extensions"; /* section name in WIN.INI*/
static SZCODE   gszSystemIniSection[] = "MCI";	/* section name in SYSTEM.INI    */
static SZCODE   aszBlank[] = " ";
static SZCODE	aszSystemIni[] = "SYSTEM.INI";
static SZCODE   aszCompoundFormat[] = "&%ls...";
static SZCODE   aszSimpleFormat[] = "&%ls";
static SZCODE	aszDecimalFormat[] = "%d";
static SZCODE	aszTrackClass[] = "MPlayerTrackMap";

extern HMENU    ghMenu;                      /* handle to main menu           */
extern HMENU    ghDeviceMenu;                /* handle to the Device menu     */                 
extern WORD     gwCurScale;                  /* current scale style           */
extern HANDLE   hAccel;

/* private function prototypes */

static void  NEAR PASCAL QueryDevices(void);
static void  NEAR PASCAL BuildDeviceMenu(void);
static void  NEAR PASCAL ReadDefaults(void);
static DWORD NEAR PASCAL GetFileDateTime(LPSTR szFilename);
static void  NEAR PASCAL BuildFilter(void);


BOOL FAR PASCAL AppInit(HANDLE hInst, HANDLE hPrev, LPSTR szCmdLine)
{
    WNDCLASS    cls;    /* window class structure used for initialization     */
    HICON	hIcon;	/* handle to icon for window class */
    FARPROC     fpfn;   /* far pointer used for creating the main dialog box  */

    /* Save the instance handle in a global variable for later use. */

    ghInst     = hInst;
    ghInstPrev = hPrev;

    /* Retrieve the name of the application and store it in <gachAppName>. */

    if (!LoadString(ghInst, IDS_APPNAME, gachAppName, sizeof(gachAppName)))
        return Error(ghwndApp, IDS_OUTOFMEMORY);

    LoadString(ghInst, IDS_NOTREADYFORMAT, aszNotReadyFormat, sizeof(aszNotReadyFormat));
    LoadString(ghInst, IDS_READYFORMAT, aszReadyFormat, sizeof(aszReadyFormat));

    /* Get the debug level from the WIN.INI [MMDebug] section. */

#ifdef DEBUG
      __iDebugLevel = GetProfileInt("MMDebug", "MPlayer", 0);
      DPF("debug level %d\n", __iDebugLevel);
#endif

    /*
     * Create an instance of the main dialog's message processing routine.
     */

    fpfn = MakeProcInstance((FARPROC) MPlayerDlgProc, ghInst);

    /*
     * Initialize and register the "Sbutton" (shadow button) class. The
     * graphical pushbuttons for 'Play', etc. are members of this class.
     *
     */

    if (!ControlInit (hPrev, hInst)) {
        Error(NULL, IDS_OUTOFMEMORY);
	return FALSE;
    }
    
    if (!ScrollInit(hPrev, hInst)) {
        Error(NULL, IDS_OUTOFMEMORY);
	return FALSE;
    }

    if (!(hAccel = LoadAccelerators(hInst, MAKEINTRESOURCE(MPLAYERACCEL)))) {
	Error(NULL, IDS_OUTOFMEMORY);
	return FALSE;
    }
    
    /*
     * Initialize and register the "MPlayerTrackMap" class. The region above
     * the scrollbar where the track numbers are displayed is a window of this
     * class.
     *
     */
    
    if (!hPrev) {
        long cb;
        char ach[80];

	cls.lpszClassName   = aszTrackClass;
	cls.lpfnWndProc     = fnMPlayerTrackMap;
	cls.style           = CS_HREDRAW | CS_VREDRAW;
	cls.hCursor         = LoadCursor(NULL,IDC_ARROW);
	cls.hIcon           = NULL;
	cls.lpszMenuName    = NULL;
	cls.hbrBackground   = (HBRUSH) (COLOR_WINDOW + 1);
	cls.hInstance       = ghInst;
	cls.cbClsExtra      = 0;
	cls.cbWndExtra      = 0;

	RegisterClass(&cls);

	
        /* Make the dialog box's icon identical to the MPlayer icon */

	hIcon = LoadIcon(ghInst, MAKEINTRESOURCE(APPICON));
//	WinAssert(hIcon != NULL);

	/*
	 * Initialize and register the "MPlayer" class. 
	 *
	 */
	LoadString(ghInst, IDS_MEDIAPLAYERCLASS, ach, sizeof(ach));
	cls.lpszClassName   = ach;
	cls.lpfnWndProc     = DefDlgProc;
	cls.style           = CS_HREDRAW | CS_VREDRAW;
	cls.hCursor         = LoadCursor(NULL,IDC_ARROW);
	cls.hIcon           = hIcon;
	cls.lpszMenuName    = NULL;
	cls.hbrBackground   = (HBRUSH) (COLOR_WINDOW + 1);
	cls.hInstance       = ghInst;
	cls.cbClsExtra      = 0;
	cls.cbWndExtra      = DLGWINDOWEXTRA;

	RegisterClass(&cls);

        cb = sizeof(ach);
        if (RegQueryValue(HKEY_CLASSES_ROOT, aszKeyApp, ach, &cb) !=
            ERROR_SUCCESS) {
	
            LoadString(ghInst, IDS_CLASSROOT, ach, sizeof(ach));
	    if (RegSetValue(HKEY_CLASSES_ROOT, aszKeyApp, REG_SZ, ach, 0L) 
                ==  ERROR_SUCCESS) {
                char aszAppFile[32];
	        WORD w;

	        lstrcpy(ach, aszKeyApp);
	        w = lstrlen(ach);
                lstrcpy(ach + w, aszShellOpenCommand);
                lstrcpy(aszAppFile, aszKeyApp);
                lstrcat(aszAppFile, aszAppLaunch);
                RegSetValue(HKEY_CLASSES_ROOT, ach, REG_SZ, aszAppFile, 0L);
            }
 
            if (RegQueryValue(HKEY_CLASSES_ROOT, aszKeyMid, ach, &cb) != 
                ERROR_SUCCESS) {
	        RegSetValue(HKEY_CLASSES_ROOT, aszKeyMid, REG_SZ, aszKeyApp, 0L);
	        RegSetValue(HKEY_CLASSES_ROOT, aszKeyRMI, REG_SZ, aszKeyApp, 0L);
            }
        }
	
    }

    /* Create a font for use in the track map. */

    if (ghfontMap == NULL) {
#if 0
        hdc = GetDC(NULL);
	ghfontMap = CreateFont(-6 * GetDeviceCaps(hdc, LOGPIXELSY) / 72, 
	    0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            PROOF_QUALITY,  FF_DONTCARE, aszSmallFonts);
        ReleaseDC(NULL, hdc);
#else
        LOGFONT lf;
        SystemParametersInfo(SPI_GETICONTITLELOGFONT, sizeof(lf), (LPVOID)&lf, 0);
        ghfontMap = CreateFontIndirect(&lf);
#endif
    }

    /*
     * Retain a pointer to the command line parameter string so that the player
     * can automatically open a file or device if one was specified on the
     * command line.
     *
     */

    gszCmdLine = szCmdLine;

    return TRUE;
}

void FAR PASCAL InitMPlayerDialog(HWND hwnd, int nCmdShow)
{
    HCURSOR     hcurPrev;           /* the pre-hourglass cursor   */
    ghwndApp = hwnd;

    /* Set up the menu system for this dialog */
    ghMenu = GetMenu(hwnd);
    ghDeviceMenu = GetSubMenu(ghMenu, 1);

    //
    // read needed things from the [Intl] section of WIN.INI
    //
    GetIntlSpecs();

    /* Process dragged and dropped file */
    DragAcceptFiles(hwnd, TRUE);

    /* Get the name of the Help and ini file */

    LoadString(ghInst, IDS_INIFILE, gszMPlayerIni,  sizeof(gszMPlayerIni));
    LoadString(ghInst, IDS_HELPFILE,gszHelpFileName,sizeof(gszHelpFileName));

    ReadDefaults();

    /* Set the checkmark in the Scale menu to the default scale */

    CheckMenuItem(ghMenu, gwCurScale, MF_BYCOMMAND | MF_CHECKED);

    /* Get and retain window handles to the dialog controls */

    ghwndMap = GetDlgItem(hwnd, ID_MAP);
    ghwndSB = GetDlgItem(hwnd, ID_SB);
    ghwndStatic = GetDlgItem(hwnd, ID_STATIC);
    ghwndPlay = GetDlgItem(hwnd, ID_PLAY);
    ghwndPause = GetDlgItem(hwnd, ID_PAUSE);
    ghwndStop = GetDlgItem(hwnd, ID_STOP);
    ghwndEject = GetDlgItem(hwnd, ID_EJECT);

    /*
     * Set the scrollbar range to some arbitrary value large enough
     * to give good precision.
     *
     */

    SetScrollRange(ghwndSB, 0, SCROLL_RANGE, FALSE);
    SetScrollPos(ghwndSB, 0, TRUE);

    /* Enable / disable the buttons, and display everything */

    ShowWindow(hwnd,nCmdShow);
    UpdateDisplay();
    UpdateWindow(hwnd);

    /* Show the 'Wait' cursor in case this takes a long time */

    hcurPrev = SetCursor(LoadCursor(NULL, IDC_WAIT));

    /*
     * Read the SYSTEM.INI and MPLAYER.INI files to see what devices
     * are available. 
     */
    QueryDevices();
    BuildDeviceMenu();
    BuildFilter();

    /* Restore the original cursor */

    SetCursor(hcurPrev);

    //
    //  if no MCI devices are installed, then get out
    //
    if (gwNumDevices == 0) {
        Error(hwnd, IDS_NOMCIDEVICES);
        PostMessage(hwnd, WM_CLOSE, 0, 0);
        return;
    }

    if (gszCmdLine[0] != 0)
        OpenMciDevice(gszCmdLine, 0);

    /* The "Play" button should have the focus initially */

    SetDlgFocus(gwDeviceID != NULL ? ghwndPlay : ghwndSB);
}


/*
 * pKeyBuf = LoadProfileKeys(lszProfile, lszSection)
 *
 * Load the keywords from the <szSection> section of the Windows profile
 * file named <szProfile>.  Allocate buffer space and return a pointer to it.
 * On failure, return NULL.
 *
 * Note that this stuff is never freed.  Why waste the code -- everything
 * is LocalAlloc'd, and it will be freed when this DLL is unloaded.
 * (And we don't want to free it until then anyway.)
 *
 */

NPSTR NEAR PASCAL LoadProfileKeys(

LPSTR   lszProfile,                 /* the name of the profile file to access */
LPSTR   lszSection)                 /* the section name to look under         */

{
    NPSTR   pKeyBuf;                /* pointer to the section's key list      */
    WORD    wSize;                  /* the size of <pKeyBuf>                  */

    DPF("LoadProfileKeys('%s', '%s')\n", (LPSTR) lszProfile, (LPSTR)lszSection);

    /*
     * Load all keynames present in the <lszSection> section of the profile
     * file named <lszProfile>.
     *
     */

    wSize = 128;                    /* make a wild initial guess */
    pKeyBuf = NULL;                 /* the key list is initially empty */

    do {
        /* (Re)alloc the space to load the keynames into */

        if (pKeyBuf == NULL)
            pKeyBuf = (NPSTR)LocalAlloc(LPTR, wSize);
        else {
            wSize += 128;
            pKeyBuf = (NPSTR)LocalReAlloc( (HANDLE)pKeyBuf, wSize,
                LMEM_MOVEABLE | LMEM_ZEROINIT);
        }

        if (pKeyBuf == NULL)        /* the (re)alloc failed */
            return NULL;

        /*
         * THIS IS A WINDOWS STUPID BUG!!!  It returns size minus two!!
         *
         */

    } while (GetPrivateProfileString(lszSection, NULL, aszNULL, pKeyBuf, wSize,
        lszProfile) >= (int)(wSize - 2));
	
    return pKeyBuf;
}

static PSTR NEAR PASCAL AllocStr(PSTR pch)
{
    PSTR pchT;

    if (pchT = (PSTR)LocalAlloc(LPTR, lstrlen(pch)+1))
        lstrcpy(pchT,pch);

    return pchT;
}

/*
 * QueryDevices(void)
 *
 * Find out what devices are available to the player. and initialize the
 * garMciDevices[] array.
 *
 */

#pragma optimize("", off)

static void NEAR PASCAL QueryDevices(void)
{
    PSTR    pch;
    PSTR    pchDevices;
    PSTR    pchExtensions;
    PSTR    pchDevice;
    PSTR    pchExt;

    char    ach[128];

    WORD    wDeviceType;		/* Return value from DeviceTypeMCI() */
    BOOL    fForce;
    DWORD   dwTime;
    WORD    wTime;

    /* Load the SYSTEM.INI [MCI] section */

    pchDevices = LoadProfileKeys(aszSystemIni, gszSystemIniSection);
    pchExtensions = LoadProfileKeys(aszWinIni, gszWinIniSection);

    if (pchExtensions == NULL || pchDevices == NULL) {
        DPF("unable to load extensions section\n");
        return;
    }

    /*
     * if system.ini has been updated since the last time we queried the
     * drivers, then query them again and save the new query time. 
     */
    if (ghInstPrev == NULL) {
        dwTime = GetFileDateTime(aszSystemIni);
        wTime  = LOWORD(dwTime) + HIWORD(dwTime);

        //
        //  add in the current number of sound drivers in the system, this
        //  is yet another check as to whether the users system has changed.
        //
        //  bug #5596
        //
        wTime += waveOutGetNumDevs() +
                 waveInGetNumDevs() +
                 midiOutGetNumDevs() +
                 midiInGetNumDevs() +
                 auxGetNumDevs();

        if (fForce = (GetPrivateProfileInt(aszOptionsSection, aszSysIniTime, 0, gszMPlayerIni) != wTime)) {
            DPF("Forcing a re-query of mci devices");
            wsprintf(ach, aszDecimalFormat, wTime);
            WritePrivateProfileString(aszOptionsSection, aszSysIniTime, ach, gszMPlayerIni);
        }
    }
    else {
        fForce = FALSE;
    }

    /*
     * make device zero be the autoopen device.
     * it's device name will be "" and the files it supports will be "*.*"
     */
    LoadString(ghInst, IDS_ALLFILES, ach, sizeof(ach));

    garMciDevices[0].wDeviceType  = DTMCI_CANPLAY | DTMCI_FILEDEV;
    garMciDevices[0].szDevice     = aszNULL;
    garMciDevices[0].szDeviceName = AllocStr(ach);
    garMciDevices[0].szFileExt    = aszAllFiles;

    gwNumDevices = 0;
	
    /*
     *  Search through the list of device names found in SYSTEM.INI, looking for
     *  keywords; if profile was not found, then *gpSystemIniKeyBuf == 0
     *
     *  MPlayer will remember the device list in MPLAYER.INI, because loading
     *  every device every time is real slow.
     *
     *  MPlayer checks the modification date of SYSTEM.INI if this file
     *  has changed from the last time it quiered the devices it will
     *  re-query them anyway and ignore any cached info.
     *
     *  in SYSTEM.INI:
     *
     *      [MCI]
     *          device = driver.drv
     *
     *  in WIN.INI:
     *
     *      [MCI Extensions]
     *          xyz = device
     *
     *  in MPLAYER.INI:
     *
     *      [Devices]
     *          device = <device type>, <device name>
     *
     */
    for (pchDevice = pchDevices;
        *pchDevice;
	pchDevice += lstrlen(pchDevice)+1) {

	if (fForce || GetPrivateProfileString(aszDeviceSection, pchDevice, aszNULL, ach, sizeof(ach), gszMPlayerIni) < 1) {

            //
            // we have no info in MPLAYER.INI about this device, so load it and
            // ask it.
            //
	    wDeviceType = DeviceTypeMCI(pchDevice, ach, sizeof(ach));
            if (wDeviceType == DTMCI_IGNOREDEVICE)
		    continue;

	    gwNumDevices++;
            garMciDevices[gwNumDevices].wDeviceType  = wDeviceType;
	    garMciDevices[gwNumDevices].szDevice     = AllocStr(pchDevice);
            garMciDevices[gwNumDevices].szDeviceName = AllocStr(ach);
            garMciDevices[gwNumDevices].szFileExt    = NULL;

            //
            //  remember this info for next time.
            //
            wsprintf(ach, "%d, %ls",
                garMciDevices[gwNumDevices].wDeviceType,
                (LPSTR)garMciDevices[gwNumDevices].szDeviceName);

            WritePrivateProfileString(aszDeviceSection, pchDevice, ach, gszMPlayerIni);
        }
        else {
            //
            // we do have info in MPLAYER.INI about this device, so use it
            //
            //
            for (pch = ach; *pch && *pch != ','; pch++)
                ;

            while (*pch ==',' || *pch==' ')
                pch++;

            if (*pch == 0)
                pch = pchDevice;

            wDeviceType = atoi(ach);

	    gwNumDevices++;
            garMciDevices[gwNumDevices].wDeviceType  = wDeviceType;
	    garMciDevices[gwNumDevices].szDevice     = AllocStr(pchDevice);
            garMciDevices[gwNumDevices].szDeviceName = AllocStr(pch);
	    garMciDevices[gwNumDevices].szFileExt    = NULL;
        }

#ifdef DEBUG
        DPF("Device:'%ls' Name:'%ls' Type:%d\n",
            (LPSTR)garMciDevices[gwNumDevices].szDevice,
            (LPSTR)garMciDevices[gwNumDevices].szDeviceName,
                   garMciDevices[gwNumDevices].wDeviceType);
#endif

        //
        // if we don't like this device, don't store it
        //
        if (wDeviceType == 0 ||
            !(garMciDevices[gwNumDevices].wDeviceType & DTMCI_CANPLAY)) {

            LocalFree((HANDLE)garMciDevices[gwNumDevices].szDevice);
            LocalFree((HANDLE)garMciDevices[gwNumDevices].szDeviceName);

	    gwNumDevices--;
            continue;
        }

        //
        // now look in the [mci extensions] section in WIN.INI to find
        // out the files this device deals with.
	//
        for (pchExt = pchExtensions; *pchExt; pchExt += lstrlen(pchExt)+1) {
	    GetProfileString(gszWinIniSection, pchExt, aszNULL, ach, sizeof(ach));

	    if (lstrcmpi(ach, pchDevice) == 0) {
		if (pch = garMciDevices[gwNumDevices].szFileExt) {
                    wsprintf(ach, aszFormatExts, (LPSTR)pch, (LPSTR)pchExt);
		    LocalFree((HANDLE)pch);
		    garMciDevices[gwNumDevices].szFileExt = AllocStr(ach);
		}
		else {
                    wsprintf(ach, aszFormatExt, (LPSTR)pchExt);
		    garMciDevices[gwNumDevices].szFileExt = AllocStr(ach);
		}
	    }
	}

	//
	// !!!only do this if the device deals with files.
	//
        if (garMciDevices[gwNumDevices].szFileExt == NULL &&
           (garMciDevices[gwNumDevices].wDeviceType & DTMCI_FILEDEV))
            garMciDevices[gwNumDevices].szFileExt = aszAllFiles;
    }

    /* all done with the system.ini keys so free them */
    LocalFree((HANDLE)pchDevices);
    LocalFree((HANDLE)pchExtensions);
}

#pragma optimize("", on)

/*
 *  BuildDeviceMenu()
 *
 *  insert all device's into the device menu, we only want devices that
 *  support the MCI_PLAY command.
 *
 *  add "..." to the menu for devices that support files.
 *
 */
static void NEAR PASCAL BuildDeviceMenu()
{
    int i;
    char ach[128];
    char chMenu;

    if (gwNumDevices == 0)
        return;

    DeleteMenu(ghDeviceMenu, IDM_NONE, MF_BYCOMMAND);

    //
    //	start at device '1' because device 0 is the auto open device
    //
    for (chMenu='1',i=1; i<=(int)gwNumDevices; i++) {
        //
        //  we only care about devices that can play!
        //
        if (!(garMciDevices[i].wDeviceType & DTMCI_CANPLAY))
            continue;

        if (garMciDevices[i].wDeviceType & DTMCI_SIMPLEDEV)
            wsprintf(ach, aszSimpleFormat, (LPSTR)garMciDevices[i].szDeviceName);
        else if (garMciDevices[i].wDeviceType & DTMCI_FILEDEV)
            wsprintf(ach, aszCompoundFormat, (LPSTR)garMciDevices[i].szDeviceName);
        else
            continue;

        chMenu = (char)(chMenu=='9' ? 'A' : chMenu+1);

	AppendMenu(ghDeviceMenu, MF_STRING, IDM_DEVICE0+i, ach);
    }
}

/*
 *  BuildFilter()
 *
 *  build the filter to be used with GetOpenFileName()
 *
 *  the filter will look like this...
 *
 *      DEVICE1 (*.111)
 *      DEVICE2 (*.222)
 *
 *      DEVICEn (*.333)
 *
 *      All Files (*.*)
 *
 */
static void NEAR PASCAL BuildFilter()
{
    WORD w;
    PSTR pch;

    pch = gpchFilter = (PSTR)LocalAlloc(LPTR, 8192); //!!!

    if (gpchFilter == NULL)
        return; //!!!

    for (w=1; w<=gwNumDevices; w++)
    {
	if (garMciDevices[w].wDeviceType & DTMCI_FILEDEV)
        {
            wsprintf(pch, aszFormatFilter,
                (LPSTR)garMciDevices[w].szDeviceName,
                (LPSTR)garMciDevices[w].szFileExt);
            pch += lstrlen(pch)+1;
	    lstrcpy(pch, garMciDevices[w].szFileExt);
            pch += lstrlen(pch)+1;
        }
        else
        {
	    lstrcpy(pch, garMciDevices[w].szDeviceName);
            pch += lstrlen(pch)+1;
            lstrcpy(pch, aszBlank);
            pch += lstrlen(pch)+1;
        }
    }

    //
    //	now add "All Files" (device 0) last
    //
    wsprintf(pch, aszFormatFilter, (LPSTR)garMciDevices[0].szDeviceName, (LPSTR)garMciDevices[0].szFileExt);
    pch += lstrlen(pch)+1;
    lstrcpy(pch, garMciDevices[0].szFileExt);
    pch += lstrlen(pch)+1;

    //
    // all done!
    //
    *pch++ = 0;

    //
    // realloc the sucker down to size
    //
    gpchFilter = (PSTR)LocalReAlloc((HANDLE)gpchFilter, (WORD)(pch-gpchFilter), LMEM_MOVEABLE);
    LocalCompact(-1);
}

/*
 * ReadDefaults(void)
 *
 * Read the user defaults from the MPLAYER.INI file.
 *
 */
static void NEAR PASCAL ReadDefaults()
{
    char	sz[20];
    char	*pch;
    int         x,y;

    if (ghInstPrev) {
        GetInstanceData(ghInstPrev, (VOID*)&gwCurScale, sizeof(gwCurScale));
        return;         // dont position windows for second instance
    }
    
    /* Get the scale style to be used */

    gwCurScale = GetPrivateProfileInt(aszOptionsSection, aszScale, 1, gszMPlayerIni) ? IDM_TRACKS : IDM_TIME;

    GetPrivateProfileString(aszOptionsSection, aszDisplayPosition, aszNULL,
            sz, sizeof(sz), gszMPlayerIni);
	
    x = atoi(sz);
    
    pch = sz;
    while (*pch && *pch++ != ',')
        ;
    
    if (*pch) {
        y = atoi(pch);
	if (x >= 0 && y >= 0 && x < GetSystemMetrics(SM_CXSCREEN)
		&& y < GetSystemMetrics(SM_CYSCREEN)) {
	    SetWindowPos(ghwndApp, NULL, x, y, 0, 0, 
		    SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER);
	}
    }
}

void FAR PASCAL WriteOutPosition(void)
{
    char                sz[20];
    WINDOWPLACEMENT     wp;

    //
    // only the first instance will save settings.
    //
    if (ghInstPrev)
        return;

    wsprintf(sz, aszScaleFormat, gwCurScale==IDM_TRACKS);
    WritePrivateProfileString(aszOptionsSection, aszScale, sz, gszMPlayerIni);
    
    wp.length = sizeof(WINDOWPLACEMENT);
    GetWindowPlacement(ghwndApp, &wp);
    
    wsprintf(sz, aszPositionFormat, wp.rcNormalPosition.left, wp.rcNormalPosition.top);
    WritePrivateProfileString(aszOptionsSection, aszDisplayPosition, sz, gszMPlayerIni);
}

DWORD NEAR PASCAL GetFileDateTime(LPSTR szFilename)
{
    HFILE       fh;
    OFSTRUCT    of;
    DWORD       dwTime;

    fh = OpenFile(szFilename, &of, OF_READ | OF_SHARE_DENY_NONE);

    if (fh == HFILE_ERROR)
        return 0L;
    
    _asm {
        mov     ax, 5700h           ; get file date/time
        mov     bx, fh
        int     21h

        mov     WORD PTR dwTime[0], cx
        mov     WORD PTR dwTime[2], dx
    }        

    _lclose(fh);
    return dwTime;
}

BOOL FAR PASCAL GetIntlSpecs()
{
    char szTmp[2];

    szTmp[0] = chDecimal;
    szTmp[1] = 0;
    GetProfileString(aszIntl, aszDecimal, szTmp, szTmp, sizeof(szTmp));
    chDecimal = szTmp[0];

    szTmp[0] = chTime;
    szTmp[1] = 0;
    GetProfileString(aszIntl, aszTime, szTmp, szTmp, sizeof(szTmp));
    chTime = szTmp[0];

    return TRUE;
}


		 
