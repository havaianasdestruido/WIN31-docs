/*
 * SL Enhanced Advanced Power Management Options dialog box
 *  
 * (C) Copyright Intel Corporation	1991-1992
 *
 * Revision History
 *
 * Dec 5, 1991  		RM 	Original
 * Jan 14, 1992			RM	Updated
 * Feb 12, 1992			RM	Made the SL LOGO Bitmap transparant
 * Feb 20, 1992			RM	Made Changes to the way the
 *					Autopoweroff timer value is
 *					interpreted
 *
 */

#include <windows.h>
#include <cpl.h>
#include "sldlg.h"
#include "sl.h"

LONG FAR PASCAL APMExtensions (HWND, unsigned int, LONG, LONG);
BOOL FAR PASCAL SL_DlgProc (HWND hDlg, WORD msg, WORD wParam, LONG lParam);
BOOL FAR PASCAL LibMain (HANDLE, WORD, WORD, LPSTR);
long FAR PASCAL ArrowBtnWndProc (HWND, WORD, WORD, LONG);
void InitComboBox(HWND );
void PaintLogo(HWND );
void PaintButton(HWND, short );
void ButtonFunction(HWND, WORD, LONG);
void ValidateDate (HWND, WORD, WORD FAR *, int);
void ValidateTime (HWND, int, WORD, WORD, char FAR *);
void NumericCheck (HWND);
void EnableAutoSuspendBox(HWND, BOOL);
void InitDateTimeBoxs (HWND);
WORD GetCurrentParameters(void );
void DisableDlgItems (HWND hDlg);
void ValidateAutoSusTimer (HWND hwnd);
void ConvertDateTimeToBinary(void );
WORD SetAlarmDate (struct CalEventDate *);

struct SLOptionsStruct ss;
struct CalEventDate PreviousDate;
struct CalEventTime PreviousTime;
HANDLE hThisInstance;
WORD   wCurrentPMMode;			// Current Power Mode of Windows Driver
WORD   wAutoSuspendTimer;		// Current value of Autosuspend timer
LPSTR  lpHelpFileName = "SL.HLP";	// Help file name


/*
 * APMExtensions
 *
 * Description
 *
 * 	This function is exported so that POWER.DRV can send the 
 *	messages described below.
 *
 * 	APM_EXT_ICON
 *		o Check whether SL enhanced options are supported
 *		o Return the SL PLUG icon to be displayed in the control panel
 *
 * 	APM_OPTIONS_ICON
 *		o Returns the SL LOGO icon to be displayed in the Options Group
 *		  box in the main power dialog
 *
 * 	APM_EXT_OPTIONS
 *		o Put up the SL Enhanced options dialog box
 *
 * 	To make POWER.DRV load your DLL, and thus add the APM Extensions
 * 	dialog box, add a keyname under the [POWER.DRV] section in
 * 	SYSTEM.INI file
 *
 * 	[POWER.DRV]
 * 	OptionsDLL=sl.DLL
 *
 * 	The 'power.drv' driver searches for the Options DLL in the Windows
 * 	system directory.
 * 
 * Returns
 *	APM_EXT_ICON message
 *		if SL ENHANCED OPTIONS SUPPORTED
 *			return TRUE
 *		else
 *			return FALSE
 */

LONG FAR PASCAL APMExtensions( hCPlWnd, Msg, lParam1, lParam2 )
HWND            hCPlWnd;
unsigned int    Msg;
LONG            lParam1, lParam2;
{
    static FARPROC  	lpDialogFunc;
    char		szString [MSGLENGTH];
    LPNEWCPLINFO 	lpNewCPlInfo;
    WNDCLASS		wndclass;
    HICON 		hIcon;

    switch (Msg)
    {
        case APM_EXT_ICON:
	    /*
	     * Check SL Enhanced APM options are supported
	     */

	    if (IsAPMOptsSupported() != TRUE)
		return ((LONG)FALSE);

	    GetSLPortAddress();

	    /*
	     * Returns the options icon - SL LOGO icon to be displayed
	     * in the Power Dialog box
	     */
	    hIcon = LoadIcon (hThisInstance, MAKEINTRESOURCE(SLPLUGICON));
	    if (hIcon != NULL) {
	    	lpNewCPlInfo = (LPNEWCPLINFO) lParam2;
	    	lpNewCPlInfo->hIcon = hIcon;
		lpNewCPlInfo->dwSize = sizeof (NEWCPLINFO);
		return ((LONG) TRUE);
	    }
            break;
	case APM_EXT_OPTIONS:
	    if (GetCurrentParameters () != TRUE) {
		LoadString (hThisInstance, IDS_INITERROR, szString, MSGLENGTH);
		MessageBox (NULL, (LPSTR) szString, NULL, MB_ICONINFORMATION);
		break;
	    }

	    /* Register class for the arrow button	*/
	    wndclass.style		= CS_HREDRAW | CS_VREDRAW;
	    wndclass.lpfnWndProc 	= ArrowBtnWndProc;
	    wndclass.cbClsExtra		= 0;
	    wndclass.cbWndExtra		= 0;
	    wndclass.hInstance		= hThisInstance;
	    wndclass.hIcon		= NULL;
	    wndclass.hCursor		= LoadCursor (NULL, IDC_ARROW);
	    wndclass.hbrBackground	= COLOR_WINDOW+1;
	    wndclass.lpszMenuName	= NULL;
	    wndclass.lpszClassName	= "ArrowButton";

	    RegisterClass ((LPWNDCLASS) &wndclass);

	    wCurrentPMMode = (WORD) lParam1;
	    lpDialogFunc = MakeProcInstance (SL_DlgProc, hThisInstance);
	    DialogBox (hThisInstance,
			(LPSTR) SLDLGNAME,
			hCPlWnd,
			lpDialogFunc);
	    FreeProcInstance (lpDialogFunc);
	    UnregisterClass ((LPSTR) "ArrowButton", hThisInstance);
            break;
	case APM_OPTIONS_ICON:
	    hIcon = LoadIcon (hThisInstance, MAKEINTRESOURCE (SLLOGOICON));
	    if (hIcon != NULL) {
	    	lpNewCPlInfo = (LPNEWCPLINFO) lParam2;
	    	lpNewCPlInfo->hIcon = hIcon;

		return ((LONG) TRUE);
	    }
	    break;
        default:
            break;
    }

    return (FALSE);
}

/*
 * SL_DlgProc
 *
 * Description
 *	o The dialog procedure of the SL enhanced dialog box
 *	o The three dials are implemented as user defined dialog item
 * 
 * Returns:
 *	TRUE - Message is successfully processed
 *	FALSE - Message is not processed
 *
 */

BOOL FAR PASCAL SL_DlgProc (HWND hDlg, WORD msg, WORD wParam, LONG lParam)
{
	PAINTSTRUCT	ps;
	LONG 		lAutoPoweroffTimer;
	WORD		wCheck;
	WORD		sRetValue;
	char		szString [MSGLENGTH];
	HWND		hWnd;
	static	WORD 	wHelp;

	switch (msg) {
		case WM_INITDIALOG:
			/* Register to receive F1 help messages		*/
	    		wHelp = RegisterWindowMessage ((LPSTR) "ShellHelp");

			/* Initialize the CPU speed		*/
			InitComboBox(hDlg);

			/* Check one of the Radio buttons	*/
			CheckRadioButton (hDlg,
					IDD_SUSPENDIMM,
					IDD_SUSPENDDELAY,
					((ss.cStandbySuspendFlags &
					MANUALSUSPENDWHENIDLE) ?
					IDD_SUSPENDDELAY :
					IDD_SUSPENDIMM));

			/* Initialize the Auto Suspend Group box	*/
			// Convert timer to minute
			lAutoPoweroffTimer = ss.lStandbyTimer / 60;
			if ((ss.lStandbyTimer % 60) != 0)
				lAutoPoweroffTimer++;
				
			if (lAutoPoweroffTimer > MAXTIMERVALUE )
				lAutoPoweroffTimer = MAXTIMERVALUE;

			// Save global standby timer
			wAutoSuspendTimer = lAutoPoweroffTimer;
			if (ss.cStandbySuspendFlags & AUTOSUSPENDENABLE) {

				if (lAutoPoweroffTimer < MINTIMERVALUE)
					lAutoPoweroffTimer = MINTIMERVALUE;

				CheckDlgButton (hDlg, IDD_AUTOSUSPEND, TRUE);

				if (ss.cStandbySuspendFlags & STANDBYWHENIDLE)
					CheckDlgButton (hDlg,
							IDD_AUTOSUSDELAY,
							TRUE);
			} else {
				/*
				 * Disable and grayout the 'Delayed until Idle'
				 * check box
				 */
				EnableAutoSuspendBox (hDlg, FALSE);
			}

			if (lAutoPoweroffTimer != 0) {
				SetDlgItemInt (hDlg,
				       IDD_AUTOSUSTIMER,
				       (WORD) lAutoPoweroffTimer,
				       FALSE);
			}

			/* Initialize the resume group box	*/
			if (ss.cResumeFlags & MODEMRESUMEENABLE)
				CheckDlgButton (hDlg, IDD_MODEMRING, TRUE);
		
			if (ss.cResumeFlags & CALENDAREVENTRSMENABLE) {
				CheckDlgButton (hDlg, IDD_ONDATETIME, TRUE);
				InitDateTimeBoxs (hDlg);
			} else {
				EnableDateTimeBoxs (hDlg, FALSE);
			}

			/*
			 * If the APM driver is not running in advanced mode
			 * then gray out appropriate dialog items
			 */
			if (wCurrentPMMode != ADVANCEDPOWERMODE)
				DisableDlgItems (hDlg);

			return (TRUE);
		case WM_COMMAND:
			switch (wParam) {
				case IDOK:
					sRetValue = SaveCurrentParameters(hDlg);
					if (sRetValue != TRUE) {
					        LoadString (hThisInstance,
								sRetValue,
			    					szString,
								MSGLENGTH);
						MessageBox (hDlg,
							(LPSTR) szString,
							NULL,
							MB_ICONINFORMATION);
					} else {
						EndDialog (hDlg, TRUE);
					}
					return (TRUE);
				case IDCANCEL:
					EndDialog (hDlg, TRUE);
					return (TRUE);
				case IDHELP:
					WinHelp (hDlg, lpHelpFileName,
						HELP_CONTEXT, 1L); 
					return (TRUE);
				case IDD_AUTOSUSPEND:
					if (HIWORD (lParam) == BN_CLICKED) {
						wCheck =
						IsDlgButtonChecked (hDlg,
								    wParam);
						EnableAutoSuspendBox (hDlg,
								      wCheck);
						if (wCheck == TRUE) {

						GetStandbyTimer (
							&ss.lStandbyTimer);
						if (ss.lStandbyTimer == 0)
							GetAutoPowerOffTimer (
							    &ss.lStandbyTimer);

						/* Convert timer to minutes*/
						lAutoPoweroffTimer =
							    ss.lStandbyTimer/60;
						if ((ss.lStandbyTimer % 60)
								!=0) {
							lAutoPoweroffTimer++;
						} 

						if (lAutoPoweroffTimer > MAXTIMERVALUE)
							lAutoPoweroffTimer =
								 MAXTIMERVALUE;
						if (lAutoPoweroffTimer < MINTIMERVALUE)
							lAutoPoweroffTimer 
								= MINTIMERVALUE;

						wAutoSuspendTimer =
							lAutoPoweroffTimer;

						SetDlgItemInt (hDlg,
							IDD_AUTOSUSTIMER,
							(WORD)lAutoPoweroffTimer
							,FALSE);
						} else {
						GetStandbyTimer (
							&ss.lStandbyTimer);
						if (ss.lStandbyTimer != 0) {

							ss.lStandbyTimer /= 60;
						        if (ss.lStandbyTimer <
								 MINTIMERVALUE)
							    ss.lStandbyTimer
								= MINTIMERVALUE;

						        SetDlgItemInt (hDlg,
							IDD_AUTOSUSTIMER,
							(WORD)ss.lStandbyTimer
							,FALSE);
						} else {
							hWnd = GetDlgItem (hDlg,
							      IDD_AUTOSUSTIMER);
							SetWindowText (
								hWnd,
								(LPSTR) "");
						}
						}
					}
					break;
				case IDD_AUTOSUSTIMER:
					switch ( HIWORD (lParam)) {
						case EN_UPDATE:
							NumericCheck (
							LOWORD (lParam));
							break;
						case EN_KILLFOCUS:
							ValidateAutoSusTimer (
								hDlg);
							break;	
						default:
							break;
					}
					return (TRUE);
				case IDD_ONDATETIME:
					if (HIWORD (lParam) == BN_CLICKED) {
						wCheck =
						IsDlgButtonChecked (hDlg,
								    wParam);
						EnableDateTimeBoxs (hDlg,
								    wCheck);
						if (wCheck == TRUE) {
							if (GetAlarmDate (
							&ss.EventDate) != TRUE){
							GetCurDate ((void far *)
							      &(ss.EventDate));
							if (ss.EventDate.sYear
								> 2000)
							   ss.EventDate.sYear
								-= 2000;
							else
							   ss.EventDate.sYear
								-= 1900;
							GetCurTime ((void far *)
							       &(ss.EventTime));
							} else {
							    GetAlarmTime (
								&ss.EventTime);
							    ConvertDateTimeToBinary();
							}
							InitDateTimeBoxs (hDlg);
						}
					}
					break;
				case IDD_DAY:
					switch (HIWORD(lParam)) {
						case EN_UPDATE:
							NumericCheck (
							LOWORD (lParam));
							return (TRUE);
						case EN_KILLFOCUS:
							ValidateDate (
							hDlg,
							DAY,
							(WORD FAR *)
							&ss.EventDate.sDay,
							IDD_DAY);
							break;
						default:
							break;
					}
					break;
				case IDD_MONTH:
					switch (HIWORD(lParam)) {
						case EN_UPDATE:
							NumericCheck (
							LOWORD (lParam));
							return (TRUE);
						case EN_KILLFOCUS:
							ValidateDate (
							hDlg,
							MONTH,
							(WORD FAR *)
							&ss.EventDate.sMonth,
							IDD_MONTH);
							break;
						default:
							break;
					}
					break;
				case IDD_YEAR:
					switch (HIWORD(lParam)) {
						case EN_UPDATE:
							NumericCheck (
							LOWORD (lParam));
							return (TRUE);
						case EN_KILLFOCUS:
							ValidateDate (
							hDlg,
							YEAR,
							(WORD FAR *)
							&ss.EventDate.sYear,
							IDD_YEAR);
							break;
						default:
							break;
					}
					break;
				case IDD_HOUR:
					switch (HIWORD(lParam)) {
						case EN_UPDATE:
							NumericCheck (
							LOWORD (lParam));
							return (TRUE);
						case EN_KILLFOCUS:
							ValidateTime (
							hDlg,
							IDD_HOUR,
							MINHOURS,
							MAXHOURS,
							(char FAR *)
							&ss.EventTime.sHours);
							break;
						default:
							break;
					}
					break;
				case IDD_MINUTE:
					switch (HIWORD(lParam)) {
						case EN_UPDATE:
							NumericCheck (
							LOWORD (lParam));
							return (TRUE);
						case EN_KILLFOCUS:
							ValidateTime (
							hDlg,
							IDD_MINUTE,
							MINMINUTES,
							MAXMINUTES,
							(char FAR *)
							&ss.EventTime.sMinutes);
						default:
							break;
					}
					break;
				case IDD_SECOND:
					switch (HIWORD(lParam)) {
						case EN_UPDATE:
							NumericCheck (
							LOWORD (lParam));
							return (TRUE);
						case EN_KILLFOCUS:
							ValidateTime (
							hDlg,
							IDD_SECOND,
							MINSECONDS,
							MAXSECONDS,
							(char FAR *)
							&ss.EventTime.sSeconds);
						default:
							break;
					}
					break;
				case IDD_APOTBTN:
					switch (HIWORD(lParam)) {
						case BN_PAINT:
							PaintButton (
								(WORD) lParam,
								 PAINT);
							return (TRUE);
						case BN_CLICKEDUP:
						case BN_CLICKEDDN:
							ButtonFunction (hDlg,
							     STANDBYTIMERDIAL,
							     lParam);
							return (TRUE);
						default:
							break;
					}
				case IDD_DATEBTN:
					switch (HIWORD(lParam)) {
						case BN_PAINT:
							PaintButton (
								(WORD) lParam,
								 PAINT);
							return (TRUE);
						case BN_CLICKEDUP:
						case BN_CLICKEDDN:
							ButtonFunction (hDlg,
							      DATEDIAL,
							      lParam);
							return (TRUE);
						default:
							break;
					}
					break;
				case IDD_TIMEBTN:
					switch (HIWORD(lParam)) {
						case BN_PAINT:
							PaintButton (
								(WORD) lParam,
								PAINT);
							return (TRUE);
						case BN_CLICKEDUP:
						case BN_CLICKEDDN:
							ButtonFunction (hDlg,
							      TIMEDIAL,
							      lParam);
							return (TRUE);
						default:
							break;
					}
					break;
				default:
					break;
			}
			break;
		case WM_PAINT:
			BeginPaint (hDlg, &ps);
			EndPaint   (hDlg, &ps);
			PaintLogo(hDlg);
			break;
		default:
	    		if (msg == wHelp)	// F1 help message
				WinHelp (hDlg, lpHelpFileName, HELP_CONTEXT,1L);
			break;
	}

	return (FALSE);
}

/*
 * InitComboBox
 *
 * Description
 *	o Read the combo box strings from the string table and initialize
 *	  the combo box
 *
 *	o Also initialize the current value selected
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

	hWndCombo = GetDlgItem (hDlg, IDD_CPUSPEED);

	LoadString (hThisInstance, IDS_AUTO, szBuffer, MAXLENGTH);
	SendMessage (hWndCombo, CB_ADDSTRING, 0, (LONG)(LPSTR) szBuffer);

	LoadString (hThisInstance, IDS_12PERCENT, szBuffer, MAXLENGTH);
	SendMessage (hWndCombo, CB_ADDSTRING, 0, (LONG)(LPSTR) szBuffer);

	LoadString (hThisInstance, IDS_25PERCENT, szBuffer, MAXLENGTH);
	SendMessage (hWndCombo, CB_ADDSTRING, 0, (LONG)(LPSTR) szBuffer);

	LoadString (hThisInstance, IDS_50PERCENT, szBuffer, MAXLENGTH);
	SendMessage (hWndCombo, CB_ADDSTRING, 0, (LONG)(LPSTR) szBuffer);
	
	LoadString (hThisInstance, IDS_100PERCENT, szBuffer, MAXLENGTH);
	SendMessage (hWndCombo, CB_ADDSTRING, 0, (LONG)(LPSTR) szBuffer);

	/* Depending on the Current Value decide on what to display	*/
	SendMessage (hWndCombo, CB_SETCURSEL, ss.cCPUSpeed, (LONG) NULL);
}

/*
 * PaintLogo
 *
 * Description
 *	o Paint the SL LOGO
 *	  The logo is made transparent by doing following operation
 *	  (Destination & SL Monochrome Bitmap (mask)) ^ SL LOGO COLOR BIMAP
 *
 */

void
PaintLogo(hDlg)
HWND hDlg;
{
	HDC 	hdc;
	HDC 	hdcMem;
	HWND 	hwnd;
	RECT 	rect;
	HBITMAP hBitmap;
	HBITMAP	hBitmask;
	BITMAP	bm;
	POINT	ptSize, ptOrg;
	HANDLE  hObject;

	hwnd = GetDlgItem (hDlg, IDD_SLLOGO);
	InvalidateRect (hwnd, NULL, TRUE);
	UpdateWindow (hwnd);
	hBitmap = LoadBitmap (hThisInstance, (LPSTR) "SLBMP");
	hBitmask = LoadBitmap (hThisInstance, (LPSTR) "SLMASK");
	hdc = GetDC (hwnd);
	GetClientRect (hwnd, &rect);

	hdcMem = CreateCompatibleDC (hdc);
	hObject = SelectObject (hdcMem, hBitmask);
	SetMapMode (hdcMem, GetMapMode (hdc));

	GetObject (hBitmask, sizeof (BITMAP), (LPSTR) &bm);

	ptSize.x = bm.bmWidth;
	ptSize.y = bm.bmHeight;
	DPtoLP (hdc, &ptSize, 1);

	ptOrg.x = 0;
	ptOrg.y = 0;
	DPtoLP (hdcMem, &ptOrg, 1);

	BitBlt (hdc, rect.left, rect.top, ptSize.x, ptSize.y,
		hdcMem, ptOrg.x, ptOrg.x, SRCAND);

	DeleteObject (hObject);
	
	hObject = SelectObject (hdcMem, hBitmap);
	GetObject (hBitmap, sizeof (BITMAP), (LPSTR) &bm);

	ptSize.x = bm.bmWidth;
	ptSize.y = bm.bmHeight;
	DPtoLP (hdc, &ptSize, 1);

	ptOrg.x = 0;
	ptOrg.y = 0;
	DPtoLP (hdcMem, &ptOrg, 1);

	BitBlt (hdc, rect.left, rect.top, ptSize.x, ptSize.y,
		hdcMem, ptOrg.x, ptOrg.x, SRCINVERT);

	DeleteObject (hObject);
	DeleteDC (hdcMem);

	ReleaseDC (hwnd, hdc);
}

/*
 * GetCurrentParameters
 *
 * Descriptions
 *	o Get the initial values to be displayed in the SL
 *	  enhanced options box from the system BIOS
 *
 * Returns
 *	TRUE  - Successful
 *	FALSE - Failure
 */

WORD
GetCurrentParameters()
{
	ss.cCPUSpeed = GetCPUSpeed();
	switch (ss.cCPUSpeed) {
		case 0:
			ss.cCPUSpeed = AUTOSPEED;
			break;
		case 1:
			ss.cCPUSpeed = EFI;
			break;
		case 2:
			ss.cCPUSpeed = EFIBY2;
			break;
		case 4:
			ss.cCPUSpeed = EFIBY4;
			break;
		case 8:
			ss.cCPUSpeed = EFIBY8;
			break;
		default:
			break;
	}

	ss.cStandbySuspendFlags = GetModeFlags();
	ss.cResumeFlags = GetResumeStates();

	GetStandbyTimer (&ss.lStandbyTimer);
	if (ss.lStandbyTimer == 0 && 
		(ss.cStandbySuspendFlags & AUTOSUSPENDENABLE))
		GetAutoPowerOffTimer (&ss.lStandbyTimer);

	if (ss.cResumeFlags & CALENDAREVENTRSMENABLE) {
		if (GetAlarmDate(&ss.EventDate) != 1)
			return (FALSE);
		if (GetAlarmTime (&ss.EventTime) != 1)
			return (FALSE);

		/* Convert date and time to binary from BCD		*/
		ConvertDateTimeToBinary();

		/* Save the alarm date and time			*/ 
		PreviousDate.sDay     = ss.EventDate.sDay;
		PreviousDate.sMonth   = ss.EventDate.sMonth;
		PreviousDate.sYear    = ss.EventDate.sYear ;
		PreviousDate.sCentury = ss.EventDate.sCentury;

		PreviousTime.sHours   = ss.EventTime.sHours;
		PreviousTime.sMinutes = ss.EventTime.sMinutes;
		PreviousTime.sSeconds = ss.EventTime.sSeconds;
	}

	return (TRUE);
}

/*
 * SaveCurrentParameters
 *
 * Description
 *	o Get the current values from the dialog box
 *
 *	o Save the current values
 *
 * Returns
 *	1			- Successful
 *	IDS_INVALIDDATE 	- Calendar Event Date less than current date
 *	IDS_INVALIDTIME		- Calendar Event Time less that current time
 *	IDS_SAVEERROR		- Cannot save current parameters
 */

SaveCurrentParameters (hDlg)
HWND hDlg;
{
	WORD 	wMode;
	WORD	sTmp;
	WORD	i;
	LONG	lTmp;
	static	struct VerifyDate {
			WORD	DlgItemNum;
			WORD	*CurrentValue;
			WORD	flag;
		} VerDate[] = {
		{ IDD_MONTH,	&(ss.EventDate.sMonth),   MONTH  },
		{ IDD_DAY,	&(ss.EventDate.sDay),     DAY    },
		{ IDD_YEAR,	&(ss.EventDate.sYear),    YEAR   }
		};
	static	struct VerifyTime {
			WORD	DlgItemNum;
			char	*CurrentValue;
			WORD	MinValue;
			WORD	MaxValue;
		} VerTime[] = {
		{ IDD_HOUR,   &(ss.EventTime.sHours),   MINHOURS,   MAXHOURS},
		{ IDD_MINUTE, &(ss.EventTime.sMinutes), MINMINUTES, MAXMINUTES},
		{ IDD_SECOND, &(ss.EventTime.sSeconds), MINSECONDS, MAXSECONDS}
		};
	WORD	sReturnValue;

	/* Save the CPU mode				*/
	lTmp = SendDlgItemMessage (hDlg, IDD_CPUSPEED, CB_GETCURSEL, 0, 0L);

	if (lTmp != 0) {
		wMode = MANUAL;
		ss.cCPUSpeed = 1;
		ss.cCPUSpeed = (ss.cCPUSpeed << (4 - lTmp));
	} else {
		wMode = AUTOMATIC;
		ss.cCPUSpeed = 0;
	}

	SetCPUSpeed (wMode, (WORD)ss.cCPUSpeed);

	/* Save Suspend/Global Standby mode flags	*/
	ss.cStandbySuspendFlags = 0;

	if (SendDlgItemMessage (hDlg, IDD_AUTOSUSPEND, BM_GETCHECK, 0, 0L)
				== TRUE)
		ss.cStandbySuspendFlags |= AUTOSUSPENDENABLE;

	if (SendDlgItemMessage (hDlg, IDD_SUSPENDIMM, BM_GETCHECK, 0, 0L)
				!= TRUE)
		ss.cStandbySuspendFlags |= MANUALSUSPENDWHENIDLE;

	if (ss.cStandbySuspendFlags & AUTOSUSPENDENABLE) {
		if (SendDlgItemMessage (hDlg,
					IDD_AUTOSUSDELAY,
					BM_GETCHECK,
					0, 0L)
					== TRUE)
			ss.cStandbySuspendFlags |= STANDBYWHENIDLE;
	}

	SetModeFlags (ss.cStandbySuspendFlags);

	if (ss.cStandbySuspendFlags & AUTOSUSPENDENABLE) {
		ss.lStandbyTimer = GetDlgItemInt (hDlg,
						IDD_AUTOSUSTIMER,
						NULL,
						FALSE);
		// Validate Timer value
		if (wAutoSuspendTimer != ss.lStandbyTimer) {
			ValidateAutoSusTimer (hDlg);
			ss.lStandbyTimer = wAutoSuspendTimer;
		}
		
		sTmp = ss.lStandbyTimer;
	
		GetStandbyTimer (&ss.lStandbyTimer);
		if (ss.lStandbyTimer == 0) {
			ss.lStandbyTimer = sTmp * 60; 	// Convert to secs
			SetAutoPowerOffTimer ((LONG) ss.lStandbyTimer);
		} else {
			ss.lStandbyTimer = sTmp * 60; 	// Convert to secs
			SetStandbyTimer ((LONG) ss.lStandbyTimer);
		}
	}

	/* Save Resume flags					*/
	ss.cResumeFlags = 0;

	if (SendDlgItemMessage (hDlg, IDD_MODEMRING, BM_GETCHECK, 0, 0L)
				== TRUE)
		ss.cResumeFlags |= MODEMRESUMEENABLE;
	if (SendDlgItemMessage (hDlg, IDD_ONDATETIME, BM_GETCHECK, 0, 0L)
				== TRUE)
		ss.cResumeFlags |= CALENDAREVENTRSMENABLE;

	SetResumeStates (ss.cResumeFlags);

	/* Save the Alarm Date and Time				*/
	if (ss.cResumeFlags & CALENDAREVENTRSMENABLE) {
		for (i = 0; i < 3; i++) {
			sTmp = GetDlgItemInt (hDlg,
					   VerDate[i].DlgItemNum,
					   NULL,
					   FALSE);
			if (sTmp != *(VerDate[i].CurrentValue)) {
				ValidateDate (hDlg,
					      VerDate[i].flag,
					      VerDate[i].CurrentValue,
					      VerDate[i].DlgItemNum);
			}
		}

		/*
		 * Since we donot get the century input from the
		 * user we make the following assumptions
		 *	if (the year entered by the user > 90)
		 *	then
		 *		current century = 19
		 *	else
		 *		current century = 20
		 * 	Long Live APM!!!
		 */

		if (*(VerDate[2].CurrentValue) >= REFERENCE_YEAR)
			ss.EventDate.sCentury = NINETEENTH_CENTURY;
		else
			ss.EventDate.sCentury = TWENTIETH_CENTURY;

		for (i = 0; i < 3; i++) {
			sTmp = GetDlgItemInt (hDlg,
					   VerTime[i].DlgItemNum,
					   NULL,
					   FALSE);
			if (sTmp != *(VerTime[i].CurrentValue)) {
				ValidateTime (hDlg,
					      VerTime[i].DlgItemNum,
					      VerTime[i].MinValue,
					      VerTime[i].MaxValue,
					      (char FAR *)
					      VerTime[i].CurrentValue);
			}
		}

		/* Check whether resume time or date has been modified	*/
		if (PreviousDate.sDay     == ss.EventDate.sDay &&
		    PreviousDate.sMonth   == ss.EventDate.sMonth &&
		    PreviousDate.sYear    == ss.EventDate.sYear &&
		    PreviousTime.sHours   == ss.EventTime.sHours &&
		    PreviousTime.sMinutes == ss.EventTime.sMinutes &&
		    PreviousTime.sSeconds == ss.EventTime.sSeconds)
			return (TRUE);

		/*
		 * Check Whether the resume time and date is greater than
		 * the current time and date
		 */
		if ((sReturnValue = CheckAlarmDate()) != TRUE)
			return (sReturnValue);

		ss.EventTime.sHours   = ConvertBinaryToBCD (
						ss.EventTime.sHours);
		ss.EventTime.sMinutes = ConvertBinaryToBCD (
						ss.EventTime.sMinutes);
		ss.EventTime.sSeconds = ConvertBinaryToBCD (
						ss.EventTime.sSeconds);
		ss.EventDate.sDay     = ConvertBinaryToBCD (
						ss.EventDate.sDay);
		ss.EventDate.sMonth   = ConvertBinaryToBCD (
						ss.EventDate.sMonth);
		ss.EventDate.sYear    = ConvertBinaryToBCD (
						ss.EventDate.sYear);
		ss.EventDate.sCentury = ConvertBinaryToBCD (
						ss.EventDate.sCentury);

		if (SetAlarmDate (&ss.EventDate) != 1)
			return (IDS_SAVEERROR);
		if (SetAlarmTime (&ss.EventTime) != 1)
			return (IDS_SAVEERROR);
	}

	return (TRUE);
}

/*
 * ConvertDateTimeToBinary
 *
 * Function:
 *	This function converts the date and time from BCD to binary
 *
 * Returns:
 *	None
 */

void
ConvertDateTimeToBinary()
{
	ss.EventTime.sHours   = ConvertBCDToBinary (
					ss.EventTime.sHours);
	ss.EventTime.sMinutes = ConvertBCDToBinary (
					ss.EventTime.sMinutes);
	ss.EventTime.sSeconds = ConvertBCDToBinary (
					ss.EventTime.sSeconds);
	ss.EventDate.sDay     = ConvertBCDToBinary (
					ss.EventDate.sDay);
	ss.EventDate.sMonth   = ConvertBCDToBinary (
					ss.EventDate.sMonth);
	ss.EventDate.sYear    = ConvertBCDToBinary (
					ss.EventDate.sYear);
}

/*
 * CheckAlarmDate
 *
 * Description
 * 	This function checks the Alarm date is less than current
 * date.
 *
 * Returns:
 *	IDS_INVALIDDATE : if alarm date < current date
 *	IDS_INVALIDTIME : if alarm date == current date but
 *			     alarm time < current time
 *	TRUE		: Alarm date < current date
 */

CheckAlarmDate()
{
	struct	CalEventDate	CurDate;
	struct	CalEventTime	CurTime;
	LONG	CurrentTimeInSecs;
	LONG	AlarmTimeInSecs;
	WORD	wReturnValue;

	GetCurDate ((void far *) &CurDate);
	GetCurTime ((void far *) &CurTime);
	wReturnValue = TRUE;
	if (CurDate.sYear > ((ss.EventDate.sCentury * 100)+ss.EventDate.sYear))
		wReturnValue = IDS_INVALIDDATE;
	else if (CurDate.sYear == ((ss.EventDate.sCentury * 100)
						+ ss.EventDate.sYear)) {
		if (CurDate.sMonth > ss.EventDate.sMonth)
			wReturnValue = IDS_INVALIDDATE;
		else if (CurDate.sMonth == ss.EventDate.sMonth) {
			if (CurDate.sDay > ss.EventDate.sDay)
				wReturnValue = IDS_INVALIDDATE;
			else if (CurDate.sDay == ss.EventDate.sDay) {
				CurrentTimeInSecs = (CurTime.sHours * 60 * 60)
						    + (CurTime.sMinutes * 60) +
						    CurTime.sSeconds;
				AlarmTimeInSecs =
						(ss.EventTime.sHours * 60 * 60)+
						(ss.EventTime.sMinutes * 60) +
						ss.EventTime.sSeconds;
				if (CurrentTimeInSecs > AlarmTimeInSecs)
					wReturnValue = IDS_INVALIDTIME;
			}
		}
	}

	return (wReturnValue);
}

/*
 * PaintButton
 *
 * Description
 *	o Paint the Arrow button
 *
 * Returns
 *	None
 */

void
PaintButton(hwnd, flag )
HWND hwnd;
short flag;			// flag == PAINT or DRAW
{
	HDC 	hdc;
	HDC 	hdcMem;
	RECT 	rect;
	HBITMAP hBitmap;
	HANDLE  hObject;
	BITMAP	bm;
	POINT	ptSize, ptOrg;
	PAINTSTRUCT ps;


	hBitmap = LoadBitmap (hThisInstance, (LPSTR) ARROWBITMAP);

	if (flag == PAINT)
		hdc = BeginPaint (hwnd, &ps);
	else
		hdc = GetDC (hwnd);

	GetClientRect (hwnd, &rect);

	hdcMem = CreateCompatibleDC (hdc);
	hObject = SelectObject (hdcMem, hBitmap);
	SetMapMode (hdcMem, GetMapMode (hdc));

	GetObject (hBitmap, sizeof (BITMAP), (LPSTR) &bm);

	ptSize.x = bm.bmWidth;
	ptSize.y = bm.bmHeight;
	DPtoLP (hdc, &ptSize, 1);

	ptOrg.x = 0;
	ptOrg.y = 0;
	DPtoLP (hdcMem, &ptOrg, 1);
	
	BitBlt (hdc, rect.left, rect.top, ptSize.x, ptSize.y,
		hdcMem, ptOrg.x, ptOrg.x, SRCCOPY);
	
	DeleteObject (hObject);

	DeleteDC (hdcMem);
	
	if (flag == PAINT)
		EndPaint (hwnd, &ps);
	else
		ReleaseDC (hwnd, hdc);
}

/*
 * Power
 *
 * Description
 *	Function to find the '10 to the power of given number'
 *
 */

power (num)
short num;
{
	short retval;
	short i;

	retval = 1;

	for (i = 1; i <= num;  i++)
		retval *= 10;

	return (retval);
}

/*
 * ButtonFunction
 *
 * Description
 *	This function is called when ever the user click on the
 *	dials. It updates the contents of the corresponding dialog
 *	item if it has the input focus. The auto power off timer is
 *	an exception. The autopower off time value is updated even
 *	if the timer edit field doesnot have input focus.
 *
 * Returns
 *	None
 */

void
ButtonFunction(hDlg, wRelationCode, lParam)
HWND hDlg;
WORD wRelationCode;
LONG lParam;
{
	static struct DialInfo di[] =  {
	
	{ MINTIMERVALUE, MAXTIMERVALUE, STANDBYTIMERDIAL, IDD_AUTOSUSTIMER},
	{ MINDAY,	 MAXDAY,	DATEDIAL,	  IDD_DAY},
	{ MINMONTH,	 MAXMONTH,	DATEDIAL,	  IDD_MONTH},
	{ MINYEAR,	 MAXYEAR,	DATEDIAL,	  IDD_YEAR},
	{ MINHOURS,	 MAXHOURS,	TIMEDIAL,	  IDD_HOUR},
	{ MINMINUTES, 	 MAXMINUTES,	TIMEDIAL,	  IDD_MINUTE},
	{ MINSECONDS, 	 MAXSECONDS,	TIMEDIAL,	  IDD_SECOND},
	{ -1, -1, -1, -1 }

	};

	static struct DialData dd[] = {
		{ 0, 1 },
		{ 1, 3 },
		{ 4, 3 }
	};

	HWND hwnd;
	WORD tmpvalue;
	WORD i;
	BOOL bFoundFlag;
	
	bFoundFlag = FALSE;
	
	// Special handling for the Auto Suspend timer field
	if (di[wRelationCode].wRelationCode == STANDBYTIMERDIAL) {
		i = 0;
		hwnd = GetDlgItem (hDlg, di[i].wDlgItem);
		bFoundFlag = TRUE;
	} else {
		for (i = dd[wRelationCode].index; i < dd[wRelationCode].index +
				dd[wRelationCode].wFieldCount; i++) {
			hwnd = GetDlgItem (hDlg, di[i].wDlgItem);

			if (hwnd == (WORD) lParam) {
				bFoundFlag = TRUE;
				break;
			}
		}
	}


	if (bFoundFlag == TRUE) {
		tmpvalue = GetDlgItemInt (hDlg,
					  di[i].wDlgItem,
					  NULL,
					  FALSE);
		if ((WORD) (lParam >> 16) == BN_CLICKEDUP) {
			if (tmpvalue < di[i].wUpperLimit)
				tmpvalue++;
			else
				tmpvalue = di[i].wLowerLimit;	// Roll over
		} else {
			if (tmpvalue > di[i].wLowerLimit)
				tmpvalue--;
			else
				tmpvalue = di[i].wUpperLimit;	// Roll over
		}
		SetDlgItemInt (hDlg, di[i].wDlgItem,tmpvalue,FALSE);
	}
}

/*
 * ValidateDate
 *
 * Description
 *	This function validates the date that the user keys in
 *
 * Returns
 *	None
 */

void
ValidateDate (hDlg, flag, lpDate, wDlgItemNo)
HWND hDlg;
WORD flag;
WORD FAR *lpDate;
int  wDlgItemNo;
{
	WORD	wDay;
	WORD	wMonth;
	WORD	wYear;
	WORD	wDaysInFeb;
	BOOL	bDateFlag;
	static short wDaysInMonth[] = {
		0,		// Not used
		31,		// January
		28,		// February
		31,		// March
		30,		// April
		31,		// May
		30,		// June
		31,		// July
		31,		// August
		30,		// September
		31,		// October
		30,		// November
		31		// December
	};

	/* Get the day value		*/
	wDay = GetDlgItemInt (hDlg, IDD_DAY, NULL, FALSE);
	if (flag == DAY) {
		if (wDay < MINDAY) {
			SetDlgItemInt (hDlg,IDD_DAY, (WORD) *lpDate, FALSE);
			return;
		}
	}

	/* Get the month value		*/
	wMonth = GetDlgItemInt (hDlg, IDD_MONTH, NULL, FALSE);
	if (flag == MONTH) {
		if (wMonth < MINMONTH || wMonth > MAXMONTH) {
			SetDlgItemInt (hDlg,IDD_MONTH, (WORD) *lpDate, FALSE);
			return;
		}
	}

	/* Get the year value		*/
	wYear = GetDlgItemInt (hDlg, IDD_YEAR, NULL, FALSE);

	bDateFlag = TRUE;
	if (wMonth == 2) {			// Special process for feb
		if (wYear >= REFERENCE_YEAR)
			wYear += (NINETEENTH_CENTURY * 100);
		else
			wYear += (TWENTIETH_CENTURY * 100);

		wDaysInFeb = 28;
		if ((wYear % 4) == 0) {
			if ((wYear % 100) == 0) {
				if ((wYear % 400) == 0)
					wDaysInFeb = 29;
			} else
				wDaysInFeb = 29;
		}
		if (wDay > wDaysInFeb)
			bDateFlag = FALSE;
	} else {
		if (wDay > wDaysInMonth[wMonth])
			bDateFlag = FALSE;
	}

	if (bDateFlag == TRUE) {
		switch (flag) {
			case DAY:
				if (bDateFlag == TRUE)
					*lpDate = (char) wDay;
				break;
			case MONTH:
				if (bDateFlag == TRUE)
					*lpDate = (char) wMonth;
				break;
			case YEAR:
				if (wYear > (TWENTIETH_CENTURY * 100))
					wYear -= (TWENTIETH_CENTURY * 100);
				else if (wYear > (NINETEENTH_CENTURY * 100))
					wYear -= (NINETEENTH_CENTURY * 100);
				if (bDateFlag == TRUE)
					*lpDate = (char) wYear;
				break;
			default:
				break;
		}
	} else {
		if (bDateFlag == FALSE)
			SetDlgItemInt (hDlg, wDlgItemNo, (WORD) *lpDate, FALSE);
	}

	return;
}

/*
 * ValidateAutoSusTimer
 *
 * Description
 * 	This function validates the auto suspend timer.
 * 	This can any value between MINTIMEVALUE and MAXTIMERVALUE
 *
 * Returns
 *	None
 */

void
ValidateAutoSusTimer (hDlg)
HWND hDlg;
{
	WORD	sMinutes;

	sMinutes = GetDlgItemInt (hDlg, IDD_AUTOSUSTIMER, NULL, FALSE);
	if (sMinutes < MINTIMERVALUE  || sMinutes > MAXTIMERVALUE)
		// Display previous value
		SetDlgItemInt (hDlg,IDD_AUTOSUSTIMER, wAutoSuspendTimer, FALSE);
	else 
		wAutoSuspendTimer = sMinutes;
}

/*
 * ValidateTime
 *
 * Description
 *	This function validates the time
 *
 * Returns
 *	None
 */

void
ValidateTime (hDlg, wDlgItemNum, wLowerLimit, wUpperLimit, lpTime)
HWND hDlg;
int wDlgItemNum;
WORD wLowerLimit;
WORD wUpperLimit;
char FAR *lpTime;
{
	short sTime;

	sTime = GetDlgItemInt (hDlg, wDlgItemNum, NULL, FALSE);
	if (sTime < wLowerLimit || sTime > wUpperLimit)
		SetDlgItemInt (hDlg, wDlgItemNum, (WORD) *lpTime, FALSE);
	else
		*lpTime = (char) sTime;
}

/*
 * NumericCheck
 *
 * Description
 *	This function checks whether the string in the givem window
 *	is numeric and if not it truncates the non numeric part of
 *	string and updates the window
 *
 * Returns
 *	None
 *
 */

void
NumericCheck (hWnd)
HWND hWnd;
{
	char szString[5];

	GetWindowText (hWnd, (LPSTR) szString, 4);
	if (IsNumeric ((LPSTR) szString) == FALSE)
		SetWindowText (hWnd, (LPSTR) szString);
}

IsNumeric (lpString)
LPSTR lpString;
{
	short i;

	for (i = 0; lpString[i] != '\0'; i++) {
		if (lpString[i] < '0' || lpString[i] > '9') {
			lpString [i] = '\0';
			return (FALSE);
		}
	}

	return (TRUE);
}

/*
 * ArrowBtnWndProc
 *
 * Description
 *	o This is Window Procedure for the dials (Arrow Buttons)
 *
 */

long FAR PASCAL ArrowBtnWndProc (HWND hwnd, WORD message,
				   WORD wParam, LONG lParam)
{
	RECT	rect;
	LONG	temp;
	static  BOOL	bCaptureFlag = FALSE;
	static	BOOL	bTimerFlag = FALSE;
	static	WORD	flag;
	WORD	direction;
	WORD	yCord;
	POINT	point;

	switch (message) {
		case WM_PAINT:
			PaintButton (hwnd, PAINT);
			return (0);
		case WM_KEYUP:
			if (wParam != VK_SPACE)
				break;
		case WM_MOUSEMOVE:
			if (bCaptureFlag) {
				GetClientRect (hwnd, &rect);
				point = MAKEPOINT (lParam);
				yCord = HIWORD (lParam);
				if (point.y >
					rect.top + (rect.bottom - rect.top) / 2)
					direction = BTNDN;
				else
					direction = BTNUP;
							
				if (flag != direction) {
					InvertWnd (hwnd, flag);
					InvertWnd (hwnd, direction);
					flag = direction;
				}
				if (point.x < rect.left 
					 || point.x > rect.right 
				  	 || point.y < rect.top
					 || point.y > rect.bottom) {
					bCaptureFlag = FALSE;
					ReleaseCapture();
					InvertWnd(hwnd, flag);
					if (bTimerFlag) {
						bTimerFlag = FALSE;
						KillTimer (hwnd, ID_TIMER);
					}
					return (0);
				}
			}
			break;
		case WM_TIMER:
			if (flag == BTNUP)
				temp = BN_CLICKEDUP;
			else
				temp = BN_CLICKEDDN;
			temp = (temp << 16);
			temp |= GetFocus();
			SendMessage (GetParent (hwnd), WM_COMMAND,
				GetWindowWord (hwnd, GWW_ID), 
				temp);
			return (0);
		case WM_LBUTTONUP:
			if (bCaptureFlag) {
				bCaptureFlag = FALSE;
				InvertWnd(hwnd, flag);
				ReleaseCapture();
				if (bTimerFlag) {
					bTimerFlag = FALSE;
					KillTimer (hwnd, ID_TIMER);
				}
			}
			return (0);
		case WM_LBUTTONDOWN:
			if (!bCaptureFlag) {
				bCaptureFlag = TRUE;
				SetCapture (hwnd);
				GetClientRect (hwnd, &rect);
				yCord = HIWORD (lParam);
				if (yCord >
					rect.top + (rect.bottom - rect.top) / 2)
					flag = BTNDN;
				else
					flag = BTNUP;
							
				InvertWnd(hwnd, flag);
				/* Highlite the button		*/
				if (!SetTimer (hwnd, ID_TIMER, UPDATE_FREQ,
						 NULL)) {
					bTimerFlag = FALSE;
				} else {
					bTimerFlag = TRUE;
				}
			}
			if (flag == BTNUP)
				temp = BN_CLICKEDUP;
			else
				temp = BN_CLICKEDDN;
			temp = (temp << 16);
			temp |= GetFocus();
			SendMessage (GetParent (hwnd), WM_COMMAND,
				GetWindowWord (hwnd, GWW_ID), 
				temp);
			return (0);
		default:
			break;
	}

	return (DefWindowProc (hwnd, message, wParam, lParam));
}

/*
 * InvertWnd
 *
 * Description
 *	This function is used when the user clicks the dials. It
 *	inverts the upper/lower portion of the dial guage depending
 *	on where the user clicks the mouse
 *
 * Returns:
 *	None
 */

InvertWnd(hwnd, flag )
HWND hwnd;
short flag;
{
	HDC 	hdc;
	HDC 	hdcMem;
	RECT 	rect;
	HBITMAP hBitmap;
	HANDLE  hObject;
	BITMAP	bm;
	POINT	ptSize, ptOrg;

	hBitmap = LoadBitmap (hThisInstance, (LPSTR) "ARROWBMP");

	hdc = GetDC (hwnd);

	GetClientRect (hwnd, &rect);

	hdcMem = CreateCompatibleDC (hdc);
	hObject = SelectObject (hdcMem, hBitmap);
	SetMapMode (hdcMem, GetMapMode (hdc));

	GetObject (hBitmap, sizeof (BITMAP), (LPSTR) &bm);

	ptSize.x = bm.bmWidth - 2;
	ptSize.y = bm.bmHeight / 2;
	DPtoLP (hdc, &ptSize, 1);

	rect.left++;
	rect.right--;
	if (flag == BTNUP) {
		rect.top++;
		ptOrg.y = 0;
	} else {
		rect.top += ((rect.bottom - rect.top)/2);
		ptOrg.y   = bm.bmHeight/2 - 1;	/* Donot erase the Border*/
	}

	ptOrg.x = 0;
	DPtoLP (hdcMem, &ptOrg, 1);
	
	BitBlt (hdc, rect.left, rect.top, ptSize.x, ptSize.y,
		hdcMem, ptOrg.x, ptOrg.x, DSTINVERT);
	
	DeleteObject (hObject);

	DeleteDC (hdcMem);
	
	ReleaseDC (hwnd, hdc);
}

/*
 * ConvertBCDToBinary
 *
 * Description
 *	Convert a BCD number to binary number
 *
 * Returns:
 *	Binary equivalent of BCD number
 */

ConvertBCDToBinary(BCDNumber)
{
	short sBinaryNumber;

	sBinaryNumber = ((BCDNumber >> 4)*10) + (BCDNumber & 0xf);

	return (sBinaryNumber);
}

/*
 * ConvertBinaryToBCD
 *
 * Description
 *	Convert a binary number to a BCD number
 *
 * Returns:
 *	BCD equivalent of binary number
 */

ConvertBinaryToBCD (BinaryNumber)
{
	short BCDNumber;

	BCDNumber = (((BinaryNumber / 10) << 4) | (BinaryNumber % 10));

	return (BCDNumber);
}

/*
 * EnableAutoSuspendBox
 *
 * Description
 *	This function enables/disables Autosuspend Timer, Delayed Supend
 *	check box and Minutes string window depending on the value of
 *	flag (TRUE/FALSE)
 *
 * Returns
 *	None
 */

void
EnableAutoSuspendBox(hDlg, flag)
HWND hDlg;
BOOL flag;
{
	HWND hwnd;

	hwnd = GetDlgItem (hDlg, IDD_AUTOSUSTIMER);
	EnableWindow (hwnd, flag);
	hwnd = GetDlgItem (hDlg, IDD_AUTOSUSDELAY);
	EnableWindow (hwnd, flag);
	hwnd = GetDlgItem (hDlg, IDD_MINUTESSTR);
	EnableWindow (hwnd, flag);
	hwnd = GetDlgItem (hDlg, IDD_APOTBTN);
	EnableWindow (hwnd, flag);
}

/*
 * EnableDateTimeBoxs
 *
 * Description
 *	Enable or Disable the Time and Date group boxes
 *
 * Returns
 *	None
 */

EnableDateTimeBoxs (hDlg, flag)
HWND hDlg;
BOOL flag;
{
	HWND hwnd;

	hwnd = GetDlgItem (hDlg, IDD_DATEBOX);
	EnableWindow (hwnd, flag);
	hwnd = GetDlgItem (hDlg, IDD_TIMEBOX);
	EnableWindow (hwnd, flag);
	hwnd = GetDlgItem (hDlg, IDD_MONTH);
	EnableWindow (hwnd, flag);
	hwnd = GetDlgItem (hDlg, IDD_DAY);
	EnableWindow (hwnd, flag);
	hwnd = GetDlgItem (hDlg, IDD_YEAR);
	EnableWindow (hwnd, flag);
	hwnd = GetDlgItem (hDlg, IDD_HOUR);
	EnableWindow (hwnd, flag);
	hwnd = GetDlgItem (hDlg, IDD_MINUTE);
	EnableWindow (hwnd, flag);
	hwnd = GetDlgItem (hDlg, IDD_SECOND);
	EnableWindow (hwnd, flag);
}

/*
 * InitDateTimeBoxs
 *
 * Description
 *	Initialize the date and time group boxes
 *
 * Returns:
 *	None
 */

void
InitDateTimeBoxs (hDlg)
HWND hDlg;
{
	HWND	hwnd;

	SetDlgItemInt (hDlg, IDD_MONTH,  ss.EventDate.sMonth,   FALSE);
	SetDlgItemInt (hDlg, IDD_DAY,    ss.EventDate.sDay,     FALSE);
	SetDlgItemInt (hDlg, IDD_YEAR,   ss.EventDate.sYear,    FALSE);
	SetDlgItemInt (hDlg, IDD_HOUR,   ss.EventTime.sHours,   FALSE);
	SetDlgItemInt (hDlg, IDD_MINUTE, ss.EventTime.sMinutes, FALSE);
	SetDlgItemInt (hDlg, IDD_SECOND, ss.EventTime.sSeconds, FALSE);
}

BOOL FAR PASCAL LibMain (HANDLE hInstance, WORD wDataSeg, WORD wHeapSize,
		     LPSTR  lpszCmdLine)
{
	LONG lReturnValue;

	if (wHeapSize > 0)
		UnlockData (0);

	hThisInstance = hInstance;

	return (1);
}

/*
 * DisableDlgItems
 *
 * Description
 *	This function disables the Dialog items depending on the
 *	current Power Mode
 *	if the current power mode is Standard
 *	then the following dialog items are disables
 *		- Manual suspend when idle
 *		- Auto suspend when idle
 *	if the current power mode is OFF
 *	then all the dialog items except
 *		 OK, Cancel, help and CPU Speed are disabled
 *
 * Returns:
 *	None
 */

void
DisableDlgItems (hDlg)
HWND hDlg;
{
	static	WORD PowerOffFields[] = {
			IDD_MANUALSUSPENDBOX,
			IDD_SUSPENDIMM,
			IDD_SUSPENDDELAY,
			IDD_AUTOSUSPENDBOX,
			IDD_AUTOSUSPEND,
			IDD_AUTOSUSTIMER,
			IDD_APOTBTN,
			IDD_MINUTESSTR,
			IDD_AUTOSUSDELAY,
			IDD_RSMBOX,
			IDD_MODEMRING,
			IDD_ONDATETIME,
			IDD_DATEBOX,
			IDD_MONTH,
			IDD_DAY,
			IDD_YEAR,
			IDD_DATEBTN,
			IDD_TIMEBOX,
			IDD_HOUR,
			IDD_MINUTE,
			IDD_SECOND,
			IDD_TIMEBTN,
			-1
		};
	HWND hwnd;
	WORD i;

	switch (wCurrentPMMode) {
		case OFFPOWERMODE:
			for ( i=0; PowerOffFields[i] != -1; i++) {
				hwnd = GetDlgItem (hDlg, PowerOffFields[i]);
				EnableWindow (hwnd, FALSE);
			}
			break;
		case STANDARDPOWERMODE:
			// Manual suspend when idle
			hwnd = GetDlgItem (hDlg, IDD_SUSPENDDELAY);
			EnableWindow (hwnd, FALSE);
			// Auto suspend when idle
			hwnd = GetDlgItem (hDlg, IDD_AUTOSUSDELAY);
			EnableWindow (hwnd, FALSE);
			break;
		default:
			break;
	}
}
