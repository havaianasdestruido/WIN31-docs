/*
 *  POWERCPL.C
 *
 * (C) Copyright Intel Corporation. 1991-92
 *
 * Routines related to the power applet displayed by the control panel
 *
 * History:
 *
 * Created		Dec 5,  1991
 * Updated		Jan 14, 1992
 *
 */

#include <windows.h>
#include <cpl.h>
#include "pwrdlg.h"
#include "power.h"

extern int 	sCurrentPMMode;
extern int 	sPreviousPMMode;
extern char	cIDFlags;
extern HANDLE	hThisInstance;
extern HANDLE	hTimerID;
extern BOOL	BatteryFlag;
extern LPSTR	szPowerHelpFile;
extern struct BatteryInfoStruct BatteryInfo;

LONG FAR PASCAL CPlApplet (HWND, unsigned int, LONG, LONG);
BOOL FAR PASCAL LibMain (HANDLE, WORD, WORD, LPSTR);
unsigned short GetPowerStatus(void );

BOOL	OptionsDLL;
FARPROC FarAPMExtensionsProc;

/*
 * This function receives all the CPlApplet messages and processess them
 *
 * The following messages are processed:
 *
 * CPL_INIT message
 *	o Check whether the Power Management installable driver is already
 *	  loaded and initialized. If the APM installable driver is not
 *	  already loaded then fail the power applet init
 *
 * CPL_GETCOUNT message
 *	o Return 1 (the number of applets this DLL contains)
 *
 * CPL_NEWINQUIRE message
 *	o Check whether power extensions DLL is present by reading the
 *	  keyword 'OptionsDLL' in the POWER.DRV section of 'SYSTEM.INI'
 *	  file
 *	o If OptionsDLL is present then
 *		- Load the DLL
 *		- Get the entry point 'APMExtensions' in the OptionsDLL
 *		- Send 'APM_EXT_ICON' message to the Extensions DLL. The
 *		  DLL would return an icon to be displayed in the control
 *		  panel
 *		- Copy the icon
 * CPL_INQUIRE
 *	o This message is sent only if CPL_NEWINQUIRE message is not
 *	  processed or if 'FALSE' is returned after processing it.
 *	o Provide the Standard Power icon to be displayed in the control
 *	  panel
 *
 * CPL_DBLCLK
 *	o This message is sent when the power applet is double clicked
 *	o Puts up the main power dialog box
 *
 * CPL_EXIT
 *	o Sent just before calling 'Free Library' on the applet DLL
 *	o If applet DLL has been loaded then free that DLL
 *
 */

LONG FAR PASCAL CPlApplet( hCPlWnd, Msg, lParam1, lParam2 )
HWND            hCPlWnd;
unsigned int    Msg;
LONG            lParam1, lParam2;
{
    char		OptionsDLLName[51];
    LPCPLINFO   	lpCPlInfo;
    LPNEWCPLINFO	lpNewCPlInfo;
    LPSTR		lpTemplateName;
    WORD		RetVal;
    HICON		hIcon;
    static HANDLE	hLib;
    static FARPROC  	lpDialogFunc;
    static int		nResult;
    static WORD 	wHelp;
    static HICON	hCPlIcon;

    switch( Msg )
    {
        case CPL_INIT:
	    /*
	     * Make sure that the Driver is already loaded and Intialized
	     */
 	    if ((cIDFlags & DRIVERLOADED) != DRIVERLOADED)
		return ((LONG)FALSE);

	    wHelp = RegisterWindowMessage ("ShellHelp"); // Receive 'wHelp'
							 // message on pressing
							 // F1 key
	    return ((LONG) TRUE);
        case CPL_GETCOUNT:
            return (NUM_APPLETS);		// Return One applet
            break;

	case CPL_NEWINQUIRE:
	    lpNewCPlInfo = (LPNEWCPLINFO) lParam2;

	    /*
	     * Get the ICON for the control panel from the options
	     * DLL if Options DLL exists
	     */

	    OptionsDLL = FALSE;
	    RetVal = GetPrivateProfileString ((LPSTR) "POWER.DRV",
	    		     			(LPSTR) "OptionsDLL",
			     			NULL,
			     			(LPSTR) OptionsDLLName,
			     			50,
			     			"SYSTEM.INI");
     	    
     	    if (RetVal > 0) {
		hLib = LoadLibrary ((LPSTR) OptionsDLLName);
		/*
		 * if the Options DLL cannot be loaded then
		 * Use the ICON present in the main dialog
		 */
		if (hLib >= 32) {
			/*
			 * Get the Control Panel Power Icon from the Options
			 * DLL
			 */
			if ((FarAPMExtensionsProc = GetProcAddress (hLib,
					 "APMExtensions")) == NULL) {
				FreeLibrary (hLib);
			} else {
				OptionsDLL = (*FarAPMExtensionsProc)(hCPlWnd,
					      APM_EXT_ICON,
					      lParam1,
					      lParam2);
				if (OptionsDLL == FALSE)
					FreeLibrary (hLib);
				else
					hCPlIcon = CopyIcon (hThisInstance,
							lpNewCPlInfo->hIcon);
			}
		}
	    }

	    LoadString (hThisInstance, IDS_APPNAME,
		    lpNewCPlInfo->szName, 31);
	    LoadString (hThisInstance, IDS_SHORTMESSAGE,
		    lpNewCPlInfo->szInfo, 61);
	    lstrcpy(lpNewCPlInfo->szHelpFile, szPowerHelpFile);
    	    lpNewCPlInfo->dwHelpContext = 1L;		// Help Context code
	    if (OptionsDLL != TRUE) {
	    	hIcon = LoadIcon (hThisInstance, MAKEINTRESOURCE(PMICON));
		if (hIcon == NULL)
			break;
	    	lpNewCPlInfo->hIcon = hIcon;
		lpNewCPlInfo->dwSize = sizeof (NEWCPLINFO);
	    }
	    return ((LONG) TRUE);
	    
        case CPL_DBLCLK:
	    sPreviousPMMode = GetPrivateProfileInt ((LPSTR) "Power.Drv",
						    (LPSTR) "PowerStatus",
						    0,
						    (LPSTR) "SYSTEM.INI");

	    if (sPreviousPMMode > MAXPOWERSTATE)
		sPreviousPMMode = ADVANCEDPOWERMODE;
	

	    sCurrentPMMode = sPreviousPMMode;
	    /*
	     * Get the Power Status
	     * if ( Get Power Status function fails )
	     *		Display Dialog Box Without fuel guage
	     *		BatteryFlag = FALSE
	     * else
	     *		Display Dialog Box with fuel guage
	     *		BatteryFlag = TRUE
	     */

	    lpTemplateName = DIALOGWITHOUTGUAGE;
	    BatteryFlag = FALSE;
	    if (GetPowerStatus() == TRUE) {
		BatteryFlag = TRUE;
	    	lpTemplateName = DIALOGWITHGUAGE;
	    }

	    lpDialogFunc = MakeProcInstance (Power_DlgProc, hThisInstance);
	    nResult = DialogBox (hThisInstance,
				lpTemplateName,
				hCPlWnd,
				lpDialogFunc);
	    FreeProcInstance (lpDialogFunc);
            break;

        case CPL_EXIT:
	    if (OptionsDLL == TRUE) {
	    	FreeLibrary(hLib);
		DestroyIcon (hCPlIcon);
	    }
            break;

        default:
	    if (Msg == wHelp)		// F1 help message
		WinHelp (hCPlWnd, szPowerHelpFile, HELP_CONTEXT, 1L); 
            break;
    }

    return( 0L );
}


/*
 * Power_DlgProc
 *
 * Description
 *	Power dialog box  procedure
 *
 */

BOOL  FAR PASCAL  Power_DlgProc (HWND hDlg, WORD msg, WORD wParm, LONG lParm)
{
	static WORD	wHelp;
	static HICON	hOptionsIcon;
    	char		buffer[10];
	NEWCPLINFO	NewCPlInfo;
	PAINTSTRUCT	ps;
	BOOL		bDimFlag;
	BOOL		bOptionsIcon;
	static BOOL	TimerFlag;

	switch (msg) {
		case WM_INITDIALOG:
			/* Receive F1 help message		*/
	    		wHelp = RegisterWindowMessage ("ShellHelp");

			/*
			 * Allocate a timer resource so that the battery
		   	 * information can be update periodically.
	        	 */
			TimerFlag = FALSE;
			if (BatteryFlag == TRUE) {
				/*
				 * If there are no timer resources then
				 * battery information would not be updated
				 * periodically
				 */
				if (SetTimer(hDlg,
				    	UPDATEBATTERYEVENT, 
				    	BATT_INFO_UPDATE_FREQ,
				    	NULL) != 0)
					TimerFlag = TRUE;
			}
			if (OptionsDLL == TRUE) {
				/*
				 * Get the APM Extensions Icon to be displayed
				 * in the Options Group Box
				 */
				bOptionsIcon = TRUE;
				if ((*FarAPMExtensionsProc)(hDlg,
				      			APM_OPTIONS_ICON,
				      			0L,
				      			(LPNEWCPLINFO)
							&NewCPlInfo) == FALSE){
					bOptionsIcon = FALSE;
				} else {
					/* Copy the Icon from the Options DLL*/
					hOptionsIcon = CopyIcon (hThisInstance,
							 NewCPlInfo.hIcon);
				}
			}
			InitComboBox (hDlg);
			return (TRUE);

		case WM_COMMAND:
			switch (wParm) {
				case IDD_COMBO:
					if (HIWORD(lParm) == CBN_SELCHANGE){
						sCurrentPMMode = SendMessage (
								LOWORD (lParm),
								CB_GETCURSEL,
								0, (LONG) 0);
					}
					break;
				case IDOK:
					if (TimerFlag == TRUE) {
						KillTimer (hDlg,
							   UPDATEBATTERYEVENT);
					}
					if (bOptionsIcon == TRUE)
						DestroyIcon (hOptionsIcon);
					EndDialog (hDlg, TRUE);
	    				if (sPreviousPMMode != sCurrentPMMode) {
	    					if (sCurrentPMMode ==
							 ADVANCEDPOWERMODE) {
							AdvancedMode();
	    					} else {
							StandardOrOffMode();
	    					}
						wsprintf((LPSTR) buffer, "%d",
								sCurrentPMMode);
						/*
						 * Save the Current Power
						 * Status in System.Ini
						 */
						WritePrivateProfileString (
							(LPSTR) "Power.Drv",
							(LPSTR) "PowerStatus",
							(LPSTR) buffer,
							(LPSTR) "SYSTEM.INI");
	    				}
					return (TRUE);
				case IDCANCEL:
					if (TimerFlag == TRUE) {
						KillTimer (hDlg,
							UPDATEBATTERYEVENT);
					}
					if (bOptionsIcon == TRUE)
						DestroyIcon (hOptionsIcon);
					EndDialog (hDlg, FALSE);
					return (TRUE);
				case IDHELP:
					WinHelp(hDlg, szPowerHelpFile,
							 HELP_CONTEXT, 1L); 
					return (TRUE);
				case IDD_OPTIONSBTN:
					/*
					 * Display and process the Options
					 * Dialog Box.
					 * Pass the current PM mode as a
					 * parameter to the Options DLL.
					 * This parameter would have one of
					 * the following values:
					 * 0 - ADVANCED POWER MODE
					 * 1 - STANDARD POWER MODE
					 * 2 - OFF POWER MODE
					 */
					(*FarAPMExtensionsProc)(hDlg,
					      		APM_EXT_OPTIONS,
					      		(LONG) sCurrentPMMode,
					      		0L);
					return (TRUE);
				default:
					break;
			}
			break;
		case WM_PAINT:
			BeginPaint (hDlg, &ps);
			EndPaint (hDlg, &ps);
			if (OptionsDLL == TRUE)
				ShowOptionsBox(hDlg, hOptionsIcon);
			if (BatteryFlag == TRUE) {
				ShowBatteryOrPlug (hDlg, PAINT);
				bDimFlag = AnalyzeBatteryInfo();
				PaintFuelGuage(hDlg, bDimFlag);
				DisplayBatteryStatus(hDlg, bDimFlag);
			}
			break;
		case WM_TIMER:
			// Get power status and then update the fuel guage
			if (GetPowerStatus() == UNKNOWN)
				BatteryFlag = FALSE;
			if (BatteryFlag == TRUE) {
				ShowBatteryOrPlug (hDlg, UPDATE);
				bDimFlag = AnalyzeBatteryInfo ();
				PaintFuelGuage(hDlg, bDimFlag);
				DisplayBatteryStatus(hDlg, bDimFlag);
			}
			break;
		default:
	    		if (msg == wHelp)
				WinHelp(hDlg, szPowerHelpFile, HELP_CONTEXT,1L); 
			break;
	}

	return (FALSE);
}

/*
 * InitComboBox
 *
 * Description
 *	This function initializes the Combo Box. It reads the strings
 *	to be displayed in the combo box from the string file and
 *	adds it to the combo box. The currently selected option is
 *	highlighted.
 *
 * Returns:
 *	None
 */

void
InitComboBox(hDlg)
HWND hDlg;
{
	char szBuffer[MAXLENGTH+1];
	HWND	hWndCombo;

	hWndCombo = GetDlgItem (hDlg, IDD_COMBO);

	LoadString (hThisInstance, IDS_ADVANCED, szBuffer, MAXLENGTH);
	SendMessage (hWndCombo, CB_ADDSTRING, 0, (LONG)(LPSTR) szBuffer);

	LoadString (hThisInstance, IDS_STANDARD, szBuffer, MAXLENGTH);
	SendMessage (hWndCombo, CB_ADDSTRING, 0, (LONG)(LPSTR) szBuffer);

	LoadString (hThisInstance, IDS_OFF, szBuffer, MAXLENGTH);
	SendMessage (hWndCombo, CB_ADDSTRING, 0, (LONG)(LPSTR) szBuffer);
	
	/* Depending on the Current Value decide on what to display	*/
	SendMessage (hWndCombo, CB_SETCURSEL, sPreviousPMMode,
							(LONG)(LPSTR) NULL);
}

/*
 * DisplayBatteryStatus
 *
 * Description
 *	This function displays the battery status strings in the
 *	either dimmed or highlighted
 *	It also displays the messages adjacent to the Battery or
 *	Plug icon
 *
 * Returns
 *	None
 *
 */


void
DisplayBatteryStatus(hDlg, bDimFlag)
HWND hDlg;
BOOL bDimFlag;
{
	static WORD BatteryStatusWndIds[NUMBATTSTATUSSTRINGS] = {
					IDD_FULL,
					IDD_LOW,
					IDD_CRITICAL
				};
	static LOGFONT	logfont;
	HFONT hFont;
	char szBuffer[MAXLENGTH+1];
	HWND hwnd;
	RECT rect;
	DWORD dwTextColor;
	HDC hdc;
	WORD i;
	WORD len;

	hwnd = GetDlgItem (hDlg, IDD_BATTLEVEL);
	if (bDimFlag == TRUE)
		EnableWindow (hwnd, FALSE);
	else
		EnableWindow (hwnd, TRUE);

	for (i = 0; i < NUMBATTSTATUSSTRINGS; i++)
	{
		hwnd = GetDlgItem (hDlg, BatteryStatusWndIds [i]);
		if (BatteryInfo.BatteryStatus != i || bDimFlag == TRUE)
			EnableWindow (hwnd, FALSE);
		else
			EnableWindow (hwnd, TRUE);
	}

	/* Define the 0.8 helvetiva font			*/
	logfont.lfWidth  = 0;
	logfont.lfCharSet = ANSI_CHARSET;
	logfont.lfOutPrecision = OUT_DEFAULT_PRECIS;
	logfont.lfClipPrecision = CLIP_DEFAULT_PRECIS;
	logfont.lfQuality = DEFAULT_QUALITY;
	logfont.lfHeight = 8;
	logfont.lfWeight = FW_BOLD;
	logfont.lfPitchAndFamily = FF_DONTCARE | DEFAULT_PITCH;
	lstrcpy (logfont.lfFaceName, (LPSTR) "Helv");
	
	/* Get the appropriate message from the string table	*/
	if (BatteryFlag != TRUE)
		LoadString (hThisInstance, IDS_UNKNOWN, szBuffer, MAXLENGTH);
	else if (BatteryInfo.BatteryStatus == CHARGING)
		LoadString (hThisInstance, IDS_PCCHARGING, szBuffer, MAXLENGTH);
	else if (BatteryInfo.ACLineStatus == ONLINE)
		LoadString (hThisInstance, IDS_PCONAC, szBuffer, MAXLENGTH);
	else if (BatteryInfo.BatteryStatus != UNKNOWN)
		LoadString (hThisInstance, IDS_PCONBATTERY,szBuffer, MAXLENGTH);
	else
		LoadString (hThisInstance, IDS_UNKNOWN, szBuffer, MAXLENGTH);

	/* Display the message					*/
	hwnd = GetDlgItem (hDlg, IDD_MESSAGE);
	InvalidateRect (hwnd, NULL, TRUE);
	UpdateWindow (hwnd);
	GetClientRect (hwnd, &rect);
	len = lstrlen ((LPSTR) szBuffer);
	hdc = GetDC(hwnd);
	hFont = SelectObject (hdc, CreateFontIndirect (&logfont));
	SetBkColor (hdc, GetSysColor (COLOR_WINDOW));
	SetTextColor (hdc, GetSysColor (COLOR_WINDOWTEXT));
	TextOut (hdc, rect.left, rect.top, szBuffer, len);
	DeleteObject (SelectObject (hdc, hFont));
	ReleaseDC (hwnd, hdc);
}

/*
 * ShowBatteryOrPlug
 *
 * Description
 *	This routine displays either a battery or plug icon depending
 *	the battery status.
 *	If battery status == Charging
 *		Display Plug
 *	else
 *		Display Battery
 *
 *	This routine is called when the WM_PAINT message is received.
 *	In this case the icon has to be painted.
 *	This routine is also called by the timer routine which updates
 *	the battery information. In this case the icon has to be painted
 *	only if it differnt from what is already displayed
 *
 * Returns
 *	None
 */

void
ShowBatteryOrPlug(hDlg, flag)
HWND hDlg;
WORD flag;		// flag = PAINT - Called after a WM_PAINT is received
			// flag = UPDATE - Called by update battery info routine
{
	HDC  		hdc;
	HWND 		hwnd;
	RECT 		rect;
	HICON		hIcon;
	static HICON	hNewIcon;
	static HICON	hOldIcon;

	if (flag == PAINT) {
		hNewIcon = 0;
		hOldIcon = 0;
	}

	if (BatteryInfo.ACLineStatus == ONLINE)
		hNewIcon = PLUG;
	else if (BatteryInfo.BatteryStatus != CHARGING)
		hNewIcon = BATTERY;
	else
		hNewIcon = PLUG;

	if (hNewIcon == hOldIcon)
		return;

	hwnd = GetDlgItem (hDlg, IDD_BATTORAC);
	if (hNewIcon == BATTERY)
		hIcon = LoadIcon (hThisInstance, (LPSTR)
						MAKEINTRESOURCE (BATTERYICON));
	else
		hIcon = LoadIcon (hThisInstance, (LPSTR)
						MAKEINTRESOURCE (PLUGICON));

	hOldIcon = hNewIcon;
	GetClientRect (hwnd, &rect);
	InvalidateRect (hwnd, NULL, TRUE);
	hdc = GetDC(hwnd);
	UpdateWindow (hwnd);
	DrawIcon (hdc, rect.left, rect.top, hIcon);
	ReleaseDC (hwnd, hdc);
}

/*
 * AnalyzeBatteryInfo
 *
 * Description
 *	This function analyzes the battery information and appropriately
 * 	initializes the BatteryLife and BatteryStatus values. It also
 *	decides whether the fuel guage along with the Battery Status
 *	string should be dimmed
 *
 * Returns
 *	TRUE - Fuel Guage and all Battery Status string to be dimmed
 *	FALSE - Fuel Guage should not be dimmed
 */

BOOL
AnalyzeBatteryInfo ()
{
	BOOL bDimFlag;

	bDimFlag = FALSE;
	if (BatteryInfo.ACLineStatus == UNKNOWN)
		bDimFlag = TRUE;
	else if ((BatteryInfo.ACLineStatus == ONLINE) &&
			(BatteryInfo.BatteryStatus == UNKNOWN))
		bDimFlag = TRUE;
	else if ((BatteryInfo.BatteryStatus == UNKNOWN) &&
			(BatteryInfo.BatteryLife == UNKNOWN))
		bDimFlag = TRUE;
	else if (BatteryInfo.BatteryStatus == UNKNOWN) {
		if ((BatteryInfo.BatteryLife >= 66) &&
			(BatteryInfo.BatteryLife <= 100))
			BatteryInfo.BatteryStatus = BATT_HIGH;
		else if ((BatteryInfo.BatteryLife >= 10) &&
			(BatteryInfo.BatteryLife <= 32))
			BatteryInfo.BatteryStatus = BATT_LOW;
		else if ((BatteryInfo.BatteryLife >= 9) &&
			(BatteryInfo.BatteryLife <= 0))
			BatteryInfo.BatteryStatus = BATT_CRITICAL;
	} else if (BatteryInfo.BatteryLife == UNKNOWN) {
		switch (BatteryInfo.BatteryStatus) {
			case BATT_HIGH:
				BatteryInfo.BatteryLife = 100;
				break;
			case BATT_LOW:
				BatteryInfo.BatteryLife = 33;
				break;
			case BATT_CRITICAL:
				BatteryInfo.BatteryLife = 10;
			case BATT_CHARGING:
			default:
				bDimFlag = TRUE;
				break;
		}
	}

	return (bDimFlag);
}

/*
 * PaintFuelGuage
 *
 * Description
 *	This routine paints the fuel guage and fills it to the
 * appropriate value
 *
 * Returns:
 *	None 
 */

void
PaintFuelGuage(hDlg, bDimFlag)
HWND hDlg;
BOOL bDimFlag;
{
	HWND 		hwnd;
	LOGBRUSH 	logbrush;	
	PAINTSTRUCT 	ps;
	RECT 		rect;
	HBRUSH		hBrush;
	HPEN 		hPen, hPen1, hPen2;
	HDC 		hdc;
	int 		percent;
	int 		fillpercent;
	int 		saveleft;
	int 		saveright;
	int 		FillX; 

	hwnd = GetDlgItem (hDlg, IDD_FUELGUAGE);
	InvalidateRect (hwnd, NULL, TRUE);
	UpdateWindow (hwnd);
	GetClientRect (hwnd, &rect);
	hdc = GetDC(hwnd);

	/*
	 * Paint the inside of the fuel guage
	 */
	if (bDimFlag == FALSE) {
		logbrush.lbStyle = BS_SOLID;
		logbrush.lbColor = GetSysColor (COLOR_ACTIVECAPTION);
		hBrush = CreateBrushIndirect (&logbrush);
		if (BatteryInfo.BatteryLife != UNKNOWN)
			percent = BatteryInfo.BatteryLife;
		else
			percent = 0;
		GetClientRect (hwnd, &rect);
		saveright = rect.right;
		saveleft  = rect.left;
		FillX = ((rect.right - rect.left)*percent)/100;
		rect.right = rect.left + FillX;
		FillRect (hdc, &rect, hBrush);
		DeleteObject (hBrush);

		rect.right = saveright;
		rect.left  = rect.left + FillX;
		logbrush.lbStyle = BS_SOLID;
		logbrush.lbColor = GetSysColor (COLOR_WINDOW);
		hBrush = CreateBrushIndirect (&logbrush);
		SelectObject (hdc, hBrush);
		FillRect (hdc, &rect, hBrush);
		DeleteObject (hBrush);
	
		rect.left = saveleft;
		fillpercent = percent;
	}
	
	if (bDimFlag == TRUE) {
		hPen1 = CreatePen (PS_SOLID, 2, GetSysColor (COLOR_GRAYTEXT));
		hPen2 = hPen1;
		fillpercent = 100;
	} else {
		hPen1 = CreatePen (PS_SOLID, 2, GetSysColor (COLOR_WINDOW));
		hPen2 = CreatePen (PS_SOLID, 2, RGB (0, 0, 0));
	}

	/*
	 * Draw the Markers inside the fuel guage
	 */

	/* 25% Marker					*/
	if (fillpercent > 25)
		SelectObject (hdc, hPen1);
	else 
		SelectObject (hdc, hPen2);
	percent = (rect.right - rect.left) / 4;
	MoveTo (hdc, rect.left + percent, rect.bottom - 1);
	LineTo (hdc, rect.left + percent, (rect.bottom - rect.top)/2);

	/* 50% Marker					*/
	if (fillpercent > 50)
		SelectObject (hdc, hPen1);
	else 
		SelectObject (hdc, hPen2);
	MoveTo (hdc, rect.left + 2*percent, rect.bottom - 1);
	LineTo (hdc, rect.left + 2*percent, ((rect.bottom - rect.top))/3);

	/* 75% Marker					*/
	if (fillpercent > 75)
		SelectObject (hdc, hPen1);
	else 
		SelectObject (hdc, hPen2);
	MoveTo (hdc, rect.left + 3*percent, rect.bottom - 1);
	LineTo (hdc, rect.left + 3*percent, (rect.bottom - rect.top)/2);

	/* Draw the frame				*/
	if (bDimFlag == TRUE) {
		logbrush.lbStyle = BS_SOLID;
		logbrush.lbColor = GetSysColor (COLOR_GRAYTEXT);
		logbrush.lbHatch = HS_HORIZONTAL;
	} else {
		logbrush.lbStyle = BS_SOLID;
		logbrush.lbColor = RGB (0, 0, 0);
	}
	hBrush = CreateBrushIndirect (&logbrush);
	FrameRect (hdc, &rect, hBrush);
	DeleteObject (hBrush);

	/* Draw the shadow of the fuel guage		*/
	SelectObject (hdc, hPen2);
	MoveTo (hdc, rect.left + 2, rect.bottom + 1);
	LineTo (hdc, rect.right, rect.bottom + 1);
	if (bDimFlag == TRUE) {
		hPen = CreatePen (PS_SOLID, 1, GetSysColor (COLOR_GRAYTEXT));
		SelectObject (hdc, hPen);
		MoveTo (hdc, rect.right, rect.top + 2);
		LineTo (hdc, rect.right, rect.bottom + 1);
		DeleteObject (hPen);
	} else {
		SelectObject (hdc, GetStockObject (BLACK_PEN));
		MoveTo (hdc, rect.right, rect.top + 2);
		LineTo (hdc, rect.right, rect.bottom + 1);
		DeleteObject (GetStockObject(BLACK_PEN));
	}
	DeleteObject (hPen1);
	DeleteObject (hPen2);
	ReleaseDC (hwnd, hdc);
}

/*
 * ShowOptionsBox
 *
 * Description
 *	This routine displays the optiots Group Box, Options Button
 * 	and the OEM icon. The three dialog items have the NOT WS_VISIBLE
 *	attribute set. These items are displayed only if the OptionsDLL
 *	is present.
 */

void
ShowOptionsBox (hDlg, hOptionsIcon)
HWND hDlg;
HICON hOptionsIcon;
{
	HWND hwnd;
	RECT rect;
	HDC  hdc;

	hwnd = GetDlgItem (hDlg, IDD_OPTIONSBOX);
	ShowWindow (hwnd, SW_SHOWNOACTIVATE);	// Show Options Group Box
	hwnd = GetDlgItem (hDlg, IDD_OPTIONSBTN);
	ShowWindow (hwnd, SW_SHOWNOACTIVATE);	// Show the Options Button

	hwnd = GetDlgItem (hDlg, IDD_OEMICON);
	ShowWindow (hwnd, SW_SHOWNOACTIVATE);	// Show OEM Icon window

	GetClientRect (hwnd, &rect);		// Get Client Rect of Icon win
	InvalidateRect (hwnd, NULL, TRUE);
	hdc = GetDC(hwnd);
	UpdateWindow (hwnd);
	DrawIcon (hdc, rect.left, rect.top, hOptionsIcon);	// Draw OEM icon
	ReleaseDC (hwnd, hdc);
}
