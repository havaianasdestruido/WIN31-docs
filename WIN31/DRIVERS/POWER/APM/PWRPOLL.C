/*
 * PWRPOLL.C
 *
 * (C) Copyright Intel Corporation. 1991-92
 *
 * The file has functions related to PM Event processing
 *
 */

#include	<windows.h>
#include	"power.h"

extern  WORD	cIDFlags;
extern  struct BatteryInfoStruct BatteryInfo;

extern  HANDLE	APMDrvHandle;
extern  WORD (FAR PASCAL *PowerEventProc[]) ();
extern  WORD NumPMAwareDrvs;
extern	HANDLE hThisInstance;		// Instance Handle

#ifdef DEBUG
extern char	debugbuff[101];
#endif

/*
 *
 * ProcessPMEvent
 *
 * The BIOS polling function calls this function whenever there is
 * a pending PM event
 *
 * System Stand-by Request Event
 *
 *	o Notify Global DOS TSRs of a stand-by request
 *
 * 	o Put the system in global stand-by mode by calling the APM
 *	  BIOS function 'System Stand-by'
 *
 * Suspend System Request
 *
 *	The APM driver notifies DOS apps, Windows apps, System drivers,
 *	all the installable drivers. It also calls into the counterpart
 *	VxD (VPOWERD) in enhanced mode. VPOWERD would in turn notifies
 *	all the other VxDs. If all these modules comply with the request
 *	then the APM driver instructs the APM BIOS to suspend the system.
 *
 *	o Notify Applications
 *		o Enumerate all the currently loaded apps by calling
 *		  'EnumWindows' function
 *
 *		o Inform all the apps about the suspend request event
 *
 *		o The apps would return either PWR_OK or FAIL
 *
 *		o Continue the nofying process even if any app fails the
 *		  suspend request
 *
 *	o Notify All the Drivers
 *		o The following system drivers should be notified of the
 *		  PM event if they are PM-aware and loaded: SYSTEM, DISPLAY,
 *		  KEYBOARD, MOUSE, COMM, SOUND, NETWORK.
 *
 *		o Call the PowerEventProc function in each of the PM-aware
 *		  system drivers
 *
 *		o The PowerEventProc procedures would return either PWR_OK or
 *		  PWR_FAIL
 *
 *		o Continue the notification process even if any driver fails
 *		  the request
 *
 *	o Notify all the installable drivers
 *		o Enumerate all the installable drivers using 'GetNextDriver'
 *		  function
 *
 *		o Send the PM event notification to the installable driver
 *
 *		o Continue the notification process even if any instllable
 *		  driver fails the suspend request
 *
 *	o Call into the Power Management VxD (VAPMD)		
 *
 *		o Call into VPOWERD using the VPOWERD API
 *		  VPOWERD_Notify_PM_Events. VPOWERD would in turn
 *		  notify all the other VxDs and return PWR_OK or
 *		  PWR_FAIL
 *
 *	If none of the modules fail the suspend request then call PM BIOS
 *	function 'Suspend System'.
 *
 * Standard Resume:
 *	
 *	o Correct the time warp by getting the time and date from RTC and
 *	  setting the DOS time and date
 *
 *	o Notify DOS, Windows apps, system drivers, installable drivers and
 *	  VxD's of the resume event
 *
 * Critical Resume
 *
 *	o The application cannot be informed of the critical resume
 *	  immediately after the event occurs. The critical suspend
 *	  event might occur when the system is busy. When the system
 *	  resumes from the critial suspend control will go back to
 *	  the application that was active at the time of critical
 *	  suspend.  Since the driver does not get control immediately
 *	  after the critical resume, it notifies this event to other
 *	  modules only when it polls the PM BIOS the next time.
 *
 *	o Correct the time warp
 *
 *	o Notify all the apps, system drivers, installable drivers and
 *	  VxD's of the critical resume event
 *
 * Battery Low Notification
 *
 *	o If DOS Power driver is installed notify the battery low event
 *	  to DOS apps
 *
 *	o Put up a Message box informing the user that the battery is low
 *	  Show a flashing icon to indicate the battery low condition
 *
 */

void far ProcessPMEvents (hWnd, wPMEvent)
HWND hWnd;
WORD wPMEvent;
{
	WORD	retval;
	HCURSOR hSaveCursor;
	HCURSOR hHourGlass;
	char 	szBatteryLowMsg [SIZEOFBATTERYLOWMSG];	
	char 	szWarningString [SIZEOFWARNINGSTRING];	
	char 	szBattLowWndTitle [SIZEOFTITLESTRING];


	switch (wPMEvent) {
		case STANDBYREQUEST:
			if (cIDFlags & NOTIFYDOS) {
				if (NotifyDOSApps (STANDBYREQUEST) != TRUE)
					break;
			}

			SetPowerState (STANDBY);// Put the system to stand-by
			ResetSystemTime ();	// Fix time warp
			break;

		case SUSPENDREQUEST:
			/*
			 * Change the cursor to hour glass cursor...
			 */
			hHourGlass = LoadCursor (NULL, IDC_WAIT);
			SetCapture (hWnd);
			hSaveCursor = SetCursor (hHourGlass);

			cIDFlags |= OKTOSUSPEND;

			/*
			 * Notify DOS applications
			 */

			if (cIDFlags & NOTIFYDOS) {
				if (NotifyDOSApps (SUSPENDREQUEST) != TRUE)
					cIDFlags &= (~OKTOSUSPEND);
			}

			/*
			 * Enumerate and notify all the Applications
			 */
			EnumWindows (NotifyApps, (LONG) PWR_SUSPENDREQUEST);

			/*
			 * Notify all the system drivers 
			 */
			NotifyDrivers (PWR_SUSPENDREQUEST);

			/*
			 * Notify all the installable drivers
			 */
			NotifyInstallableDrivers (PWR_SUSPENDREQUEST);

			/*
			 * Call Into the counter part VxD
			 * only when Windows is running in
			 * enchanced mode
			 *
			 */
			if ((cIDFlags & STANDARDMODE) != STANDARDMODE) {
				retval = NotifyVPOWERD (PWR_SUSPENDREQUEST);
				if (retval == PWR_FAIL)
					cIDFlags &= (~OKTOSUSPEND);
			}

			SetCursor (hSaveCursor);
			ReleaseCapture();

			/* Put the system into suspend		*/
			if (cIDFlags & OKTOSUSPEND)
				SetPowerState(SUSPEND);

			// If PM Event is STANDARD resume then fall thru
			if (GetPMEvent() != STANDARDRESUME)
				break;		

		case STANDARDRESUME:
			/*
			 * Change the cursor to hour glass cursor...
			 */
			hHourGlass = LoadCursor (NULL, IDC_WAIT);
			SetCapture (hWnd);
			hSaveCursor = SetCursor (hHourGlass);

			ResetSystemTime ();
			cIDFlags &= (~OKTOSUSPEND);
			
			/*
			 * Notify DOS, Windows apps, all installable
			 * drivers, all system drivers and all the
			 * VxDs of the resume event.
			 */
			NotifyResumeEvent (PWR_SUSPENDRESUME, STANDARDRESUME);

			SetCursor (hSaveCursor);
			ReleaseCapture();
			break;

		case CRITICALRESUME:
			/*
			 * Change the cursor to hour glass cursor...
			 */
			hHourGlass = LoadCursor (NULL, IDC_WAIT);
			SetCapture (hWnd);
			hSaveCursor = SetCursor (hHourGlass);

			ResetSystemTime ();
			/*
		 	 * Notify DOS, Windows apps, all installable
		 	 * drivers, all system drivers and all the
		 	 * VxDs of the critical resume event.
		 	 */
			NotifyResumeEvent (PWR_CRITICALRESUME, CRITICALRESUME);

			SetCursor (hSaveCursor);
			ReleaseCapture();
			break;

		case BATTERYLOW:
			/*
	 		 * Read the battery low message from the string
	 		 * table
	 		 */
			LoadString (hThisInstance, IDS_BATTERYLOWMSG,
			 	(LPSTR)	szBatteryLowMsg, SIZEOFBATTERYLOWMSG);
			LoadString (hThisInstance, IDS_BATTLOWICONTITLE,
	    			(LPSTR)	szBattLowWndTitle, SIZEOFTITLESTRING);

			/*
			 * Notify the DOS Power driver
			 */
			if (cIDFlags & NOTIFYDOS)
				NotifyDOSApps(BATTERYLOW);

			/*
			 * Put up a dialog box informing a battery low
			 */
			MessageBox (NULL,
				    (LPSTR) szBatteryLowMsg,
				    (LPSTR) szBattLowWndTitle,
				    MB_OK|MB_ICONEXCLAMATION|MB_SYSTEMMODAL);
			/*
			 * Show a flashing power icon to indicate battery
			 * is critical
			 */
			ShowFlashingIcon ();
			break;
		default:
			break;
	}
}


/*
 *
 * NotifyApps
 *
 * Description
 *
 * This is a callback function. It is called by the EnumWindows function.
 * This function informs the application about the PM events and in case of
 * a suspend request event it gets a confirmation from the application. If the
 * application returns a PWR_FAIL, then it resets a bit the cIDFlags to indicate
 * that the suspend request failed.
 *
 * Returns:
 *	TRUE - Continue  enumeration
 *
 */

BOOL FAR PASCAL NotifyApps (HWND hWnd, DWORD lParam)
{
	DWORD dwReturnValue;

	dwReturnValue = SendMessage (hWnd, WM_POWER, (WORD) lParam, 0L);
	if (dwReturnValue == PWR_FAIL)
		cIDFlags &= (~OKTOSUSPEND);

#ifdef DEBUG
	wsprintf (debugbuff, "         %ld\n\r", dwReturnValue);
	OutputDebugString((LPSTR) debugbuff);
#endif

	return (TRUE);
}


/*
 *
 * NotifyDrivers
 *
 * This function notifies all the system drivers of a PM Event. If any
 * of the drivers return PWR_FAIL then it immediately returns to the
 * calling function with return code PWR_FAIL and it also resets the
 * bit 3 of cWinFlags.
 *
 */

void
NotifyDrivers (WORD message)
{
	LONG lReturnValue;
	HANDLE handle;
	short  i;

	for (i = 0; i < NumPMAwareDrvs; i++) {
	
		lReturnValue = (LONG) (*PowerEventProc[i])(message, 0L);

		if (lReturnValue == PWR_FAIL)
			cIDFlags &= ~(OKTOSUSPEND);

#ifdef DEBUG
		wsprintf (debugbuff, "         %ld\n\r", lReturnValue);
		OutputDebugString((LPSTR) debugbuff);
#endif
	}

	return ;
}


/*
 *
 * NotifyInstallableDrivers
 *
 * This function notifies an APM message to all the installable drivers
 *
 */

void
NotifyInstallableDrivers (WORD message)
{
	HANDLE handle;
	LONG lReturnValue;

	for (handle = GetNextDriver (NULL, GND_FIRSTINSTANCEONLY); handle != 0;
		handle = GetNextDriver (handle, GND_FIRSTINSTANCEONLY)) {
		if (handle == APMDrvHandle)
			continue;

		lReturnValue = SendDriverMessage (handle,
						DRV_POWER,
						(LONG) message,
						NULL);
		if (lReturnValue == PWR_FAIL)
			cIDFlags &= ~(OKTOSUSPEND);

#ifdef DEBUG
	wsprintf (debugbuff, "         %ld\n\r", lReturnValue);
	OutputDebugString((LPSTR) debugbuff);
#endif
	}
}

/*
 *
 * NotifyResumeEvent
 *
 *	
 * This function notifies all the apps, system drivers, installable
 * drivers and VxDs of the resume event. It also corrects the time warp.
 *
 */

void far
NotifyResumeEvent (WORD WinPMEvent, WORD DOSPMEvent)
{
	int retval;

	/*
	 * Notify DOS TSRs and drivers of the PM Events
	 */

	if (cIDFlags & NOTIFYDOS)
		NotifyDOSApps(DOSPMEvent);

	EnumWindows (NotifyApps, (LONG) WinPMEvent);	// Notify apps

	NotifyDrivers (WinPMEvent);		// Notify system drivers

	NotifyInstallableDrivers (WinPMEvent);	// Notify Installable drivers

	if ((cIDFlags & STANDARDMODE) != STANDARDMODE)
		NotifyVPOWERD (WinPMEvent);	// Notify VxDs
}
