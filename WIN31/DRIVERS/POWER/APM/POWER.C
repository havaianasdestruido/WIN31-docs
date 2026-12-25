
/*
 * POWER.C
 *
 * Advanced Power Management Driver for Windows 3.1
 * 
 * (C) Copyright Intel Corporation. 1991-92
 *
 * Revision History
 *
 * 05-Dec-91		Created
 * 14-Jan-92		Updated
 * 12-Feb-92		Fixed the UI problems with battery low icon
 *			Organized the code for better memory management
 *			The 16 bit selector's, for the 16-bit APM BIOS
 *			code segment, base address was incorrectly
 *			initialized to point to the 16-bit APM BIOS
 *			entry point (segment + offset). This has been
 *			correctly set using the real segment base address
 *			returned by the 16-Bit connect call.
 * 16-Feb-92		Power.Drv was using INT 2fh with AX = 530Ah to
 *			broadcast PM events to DOS TSR it should instead
 *			use INT 2fh function 530bh.
 *			PM Event codes used to broadcast PM Events to
 *			DOS Apps were incorrect.
 *				
 * 
 */

#include	<windows.h>
#include	"power.h"
#include	"pwrvar.h"

/*
 * DriverProc
 *
 * This is the entry point through which the driver receives all
 * the messages.
 *
 * DRV_LOAD
 *	o Initialize cIDFlags to zero
 *
 *	o Get the mode (STANDARD/ADVANCED) in which Windows is running
 *
 *	o Check for the existance of APM BIOS
 *
 *	o In enhanced mode
 *		- Check whether VPOWERD is loaded
 *		- Check whether VPOWERD is correctly initialized
 *
 *	o In standard mode
 *		- Allocate memory for use as a stack for PM BIOS
 *		- Allocate DOS memory for the DOS Power API 'GetStats'
 *		  This will not needed once Windows recognizes this API
 *
 *	o Get DOS Power State and disable DOS Power driver
 *
 *	o Read the value of the key word 'PowerStatus and 'UseRealMode'
 *	  from 'system.ini' file
 *
 *	o If DOS Power driver is installed hook int 2fh vector
 *
 *	o In Standard mode
 *		- Establish co-operative interface with the PM BIOS
 *		- Hook Int 28h to listen to idle calls
 *
 *	o Call 'SetTimer' function to enable polling for PM events
 *
 *	o Set a flag Indicating that the loading was successful
 *
 * DRV_ENABLE
 *
 *	o Current Power Mode is ADVANCED and DOS Power is installed
 *		- Get the Resume Count from DOS Power driver
 *		- If Resume Count > 0 notify Windows modules of a
 *		  Critical resume event
 *		- Disable DOS Driver
 *		- Hook Int 2fh vector
 *
 *	o If Current Power Mode is ADVANCED establish appropriate interface
 *	  connection the APM BIOS and Enable Power Management
 *
 *	o If Current Power Mode is STANDARD
 *		- If DOS Power Driver is installed disconnect it and
 *		  Hook Int 2fh
 *		- Establish appropriate interface connection and enable APM
 *		  and then disconnect APM
 *
 *	* If Current Power Mode is OFF
 *		- If DOS Power Driver is installed disconnect it and
 *		  Hook Int 2fh
 *		- Otherwise establish appropriate interface connection and
 *		  disable APM and disconnect APM
 *
 * DRV_DISABLE
 *
 *	o If windows is running in ADVANCED power mode disconnect APM
 *
 *	o Enable DOS Power driver and restore int 2fh if the DOS driver
 *	  is installed
 *
 * DRV_OPEN
 *
 *	o When this message is received for the first time return
 *	 'dwDriverIdentifier' passed to DriverProc otherwise fail
 *	  the open call by returning FALSE
 *
 * DRV_FREE
 *
 *	o Kill Timer which was set to poll for PM BIOS events
 *
 *	o In Standard mode
 *		- Restore Int 28h vector
 *		- Free memory allocated to be used as a stack for PM BIOS
 *		- Free the DOS memory for DOS Power GetStats API
 *
 * Returns:
 *	DRV_LOAD message
 *		TRUE - Driver load successful
 *		FALSE - Driver load failed
 *	DRV_OPEN message
 *		dwDriverIdentifier - Driver opened successfully
 *		FALSE - Driver open failed
 *	All other messages:
 *		TRUE
 *
 */

LONG FAR PASCAL DriverProc (DWORD dwDriverIdentifier, HANDLE hDriver,
				WORD message, LONG lParam1, LONG lParam2)
{
	LONG	lReturnValue;
	short	ResumeCount;

	lReturnValue = TRUE;
	switch (message) {
		case DRV_LOAD:
			if (DrvLoadTimeInit() == FALSE)
				return ((LONG) FALSE);

			break;
		case DRV_ENABLE:
			if (cIDFlags & FIRSTTIMEENABLE) {
				cIDFlags &= (~(FIRSTTIMEENABLE));
				break;
			}
			// This part of the code would never be executed
			// when Windows is running enhanced mode
			switch (sCurrentPMMode) {
				case ADVANCEDPOWERMODE:
					if (cIDFlags & POWEREXEPRESENT) {
						ResumeCount = GetResumeCount();
			 			sDOSAPMState =
							 DisableDOSPowerExe();
			 			if (sDOSAPMState &
								 DOSPMENABLED)
							cIDFlags |= NOTIFYDOS;
						else
							cIDFlags &=(~NOTIFYDOS);
						if (ResumeCount > 0) 
							NotifyResumeEvent (
							  PWR_CRITICALRESUME,
							  CRITICALRESUME);
						if (cIDFlags & STANDARDMODE)
							HookInt2fh();
					}
					EstablishAPMConnection();
					EnablePM();
					break;
				case STANDARDPOWERMODE:
					sPreviousPMMode = sCurrentPMMode;
					if (cIDFlags & POWEREXEPRESENT) {
			 			sDOSAPMState =
							 DisableDOSPowerExe();
						if (cIDFlags & STANDARDMODE)
							HookInt2fh();
					}
					StandardOrOffMode();
					break;
				case OFFPOWERMODE:
					sPreviousPMMode = sCurrentPMMode;
					if (cIDFlags & POWEREXEPRESENT) {
			 			sDOSAPMState =
							 DisableDOSPowerExe();
						if (cIDFlags & STANDARDMODE)
							HookInt2fh();
					} else 
						StandardOrOffMode();
					break;
				default:
					break;
			}
			break;
		case DRV_DISABLE:
			if (sCurrentPMMode == ADVANCEDPOWERMODE)
				DisconnectAPM();
			if ((cIDFlags & POWEREXEPRESENT) &&
			    (cIDFlags & STANDARDMODE)) {
				Restore2fhVector();
				EnableDOSPowerExe(sDOSAPMState);
			}
			break;
		case DRV_OPEN:
			if (cIDFlags & DRIVEROPENFLAG)	// Driver already opened
				lReturnValue = 0;
			else {
				cIDFlags |= DRIVEROPENFLAG;	
				APMDrvHandle = hDriver;	// Save Driver handle
							// Return driver handle
				lReturnValue = dwDriverIdentifier;
			}
			break;
		case DRV_FREE:
			KillTimer (NULL, hTimerID);
			if (cIDFlags & STANDARDMODE) {
				LocalFree (hMemHandle);
				if (sCurrentPMMode == ADVANCEDPOWERMODE)
					Restore28hVector();
				if (cIDFlags & POWEREXEPRESENT)
			      		GlobalDosFree ((WORD) SegmentSelector);
			}
			break;
		default:
			lReturnValue = DefDriverProc (dwDriverIdentifier,
						      hDriver,
						      message,
						      lParam1,
						      lParam2);
			break;
	}

	return (lReturnValue);
}

/*
 *
 * PMBIOSPoller
 *
 * This call back function is called by Windows approximately every
 * second. It calls the PM BIOS 'Get PM Event' function to check for
 * any pending events. Then it calls the 'ProcessPMEvent' function if
 * there are any pending PM Events. ProcessPMEvent function takes
 * appropriate action depending on the PM Event.
 *
 *
 * Returns:
 *	0 - Always zero
 */

WORD FAR PASCAL PMBIOSPoller(HWND hWnd, WORD wMsg, int nIDEvent, DWORD dwTime)
{
	WORD	wPMEvent;

	wPMEvent = GetPMEvent ();	

	if (wPMEvent != NOPMEVENTS)
		ProcessPMEvents(hWnd, wPMEvent);

	return (0);
}

int FAR PASCAL LibMain (HANDLE hInstance, WORD wDataSeg, WORD wHeapSize,
		     LPSTR  lpszCmdLine)
{
	LONG lReturnValue;

	/*
	if (wHeapSize > 0)
		UnlockData (0);
	*/

	hThisInstance = hInstance;

#ifdef DEBUG
	OutputDebugString ((LPSTR) "\n\rModule Name         PWR_xxx   lParam    Return\n\r");
	OutputDebugString ((LPSTR) "----------------------------------------------\n\r");
#endif
	return (1);
}


VOID FAR PASCAL WEP (int nParameter)
{
	return;
}
