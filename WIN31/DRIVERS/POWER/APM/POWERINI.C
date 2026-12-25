

/*
 * POWERINI.C
 *
 * (C) Copyright Intel Corporation. 1991-92
 *
 * Routines related to the initialization of the driver
 * 
 */

#include	<windows.h>
#include	"power.h"

extern  WORD	cIDFlags;
extern  WORD	hTimerID;
extern  HANDLE	APMDrvHandle;
extern  WORD	sCurrentPMMode;		// Current Power Management Mode
extern  WORD	sPreviousPMMode;	// Previous Power Management Mode
extern  WORD	sDOSAPMState;

extern  char *SystemDrivers[];
extern  WORD (FAR PASCAL *PowerEventProc[]) ();
extern  WORD NumPMAwareDrvs;
extern  char *powerproc;
extern  HANDLE hMemHandle;		// handle to Memory which would
					// be used as stack
extern  WORD   wStackTop;		// Offset of stack top
					// i.e., initial sp of new stack
extern	DWORD	SegmentSelector;	// The value returned buy GlobalDosAlloc

/*
 * InstallationCheck
 *
 * Description
 *
 *	o Check for the existance of the APM BIOS
 *
 *	o Save the original power management state of the machine
 *	  i.e., Power Management Disabled or Power Management Enabled
 *
 *	o In standard mode
 *
 *		- Set USEREALMODE bit in 'cIDFlags' if APM BIOS does not
 *		  support 16 Bit protected mode interface
 *
 *	o In Enhanced Mode
 *
 *		- Check whether the APM VxD VPOWERD is loaded and correctly
 *		  initialized
 *
 * Returns:
 *	TRUE  - Installation check successful
 *	FALSE - Installation check failed
 */

WORD
InstallationCheck ()
{
	WORD 	flags;
	WORD	RetVal;

	RetVal = IsAPMSupported ((WORD FAR *)&flags);
	if (RetVal != TRUE)		// Q: APM BIOS present ?
		return (FALSE);		//    N: Abort driver load

	/*
	 * Save the original power management state
	 * The APM Installation check call returns flags in
	 * 'cx' register. If the fourth bit of this register
	 * specifies whether PM is enabled or disabled
	 */
	if (((flags & 0x8) >> 4) == 1)
		cIDFlags |= APMDISABLED;

	/*
	 * If 16 bit protected mode APM BIOS interface is not supported
	 * in the APM BIOS use the real mode APM BIOS interface when
	 * Windows is running in STANDARD mode
	 */

	if (cIDFlags & STANDARDMODE) {	// Q: Windows in standard mode ?
		if ((flags & 0x1) != 0x1) // Q: 16 Bit PM Interface supported ?
			cIDFlags |= USEREALMODE;	// N: Use real mode
	} else {

		/*
		 * Check whether the APM VxD VPOWERD is loaded
		 */
		if ((RetVal = GetVPOWERDAPIDespatcher()) != TRUE)
							// Q: VPOWERD loaded ?
			return (FALSE);			// N: Abort driver load
		
		if ((RetVal = IsVPOWERDCorrectlyInit()) != TRUE)
			return (FALSE);
	}

	return (TRUE);
}

/*
 * GetDOSPowerState
 *
 * Description:
 *
 *	- Check whether the DOS APM Driver 'power.exe' is installed
 *
 *	- In Standard mode
 *
 *		o Save the current power status of the DOS Power Driver
 *		  and disable the DOS APM Driver
 *
 *	- In Enhanced mode
 *		o Get the power status of the DOS Power Driver, before it
 *		  was disabled, from VPOWERD
 *
 * Returns:
 *	None
 *
 */

void
GetDOSPowerState ()
{
	if (cIDFlags & STANDARDMODE) {
		if (DOSPowerExePresent() == TRUE) {// Q: 'power.exe' installed ?
			cIDFlags |= POWEREXEPRESENT;	//     Y: Set flag

			/*
			 * Disable DOS APM Driver 'power.exe'
			 */
			 sDOSAPMState = DisableDOSPowerExe();
			 if (sDOSAPMState & DOSPMENABLED)
				cIDFlags |= NOTIFYDOS;
		}
	} else {
		/*
		 * Call VPOWERD to check whether the DOS Power Driver 
		 * is installed
		 * In enhanced mode the DOS Power.Exe would be disabled
		 * by the VPOWERD and all calls to the DOS Power would
		 * be failed by the it. Before exiting Windows the
		 * VPOWER would restrore the DOS Power.Exe to its earlier
		 * state.
		 */
		cIDFlags |= NOTIFYDOS;
		if (VxDDOSPowerPresent() == TRUE)
			cIDFlags |= POWEREXEPRESENT;
	}
}


/*
 *
 * InitAPMDriver
 *
 * Description:
 *
 *	- In Standard Mode
 *
 *		o Establish 16-bit protected mode connection or real
 *		  mode connection, depending on the value of the system.ini
 *		  switch 'UseRealMode', with APM BIOS
 *
 *		o Hook interrupt 28h to listen to idle broadcasts
 *
 *	- In Enhanced Mode
 *
 *		o Establish 32-bit protected mode connection with APM
 *		  BIOS. This connection is establish by thru the VxD
 *		  'VPOWERD'. The installable driver calls the VPOWERD,
 *		  in enhanced mode, to issue 32-bit protected mode
 *		  calls to the APM BIOS thru an API interface.
 *		  If the FIRSTTIMEENABLE bit in the 'cIDflag' is set then
 *		  this connection is not estastablised since it is already
 *		  done in VPOWERD
 *
 *	- Call 'SetTimer' function to enable polling for PM events
 *
 * Returns:
 *	TRUE  - Initialization successful
 *	FALSE - Either the interface connection failed or SetTimer call
 *		failed
 *
 */

WORD FAR
InitAPMDriver()
{
	LONG  	dwWinFlags;

	if (EstablishAPMConnection() == FALSE)
		return (FALSE);

	/*
	 * Hook interrupt 28h to listen to idle broadcasts
	 */
	if (cIDFlags & STANDARDMODE)
		 HookInt28h();

	if ((cIDFlags & POWEREXEPRESENT) || (cIDFlags & APMDISABLED))
		EnablePM();

	/*
	 * Setup a polling function so that the PM driver can poll
	 * the APM BIOS for PM Events approximately every second
	 */

	hTimerID = SetTimer (NULL, 0, POLLINGFREQUENCY, PMBIOSPoller);
	if (hTimerID == 0)
		return (FALSE);		// Return failure
		
	return (TRUE);
}

/*
 * EstablishAPMConnection
 *
 * Description
 *
 *	o In standard mode
 *		- If 'UseRealMode' switch is set to 1 then
 *			establish real mode connection with APM BIOS
 *		  else
 *			establish 16-bit protected mode connection with
 *			APM BIOS
 *
 *	o Enhanced Mode
 *		- Donot call connect if this function is called at
 *		  DRV_LOAD time since the VPOWERD has already established
 *		  connection with the APM BIOS
 *
 * Returns
 *	TRUE	- Connection successful
 *	FALSE	- Connection failed
 *
 */

WORD FAR
EstablishAPMConnection()
{
	if (cIDFlags & STANDARDMODE) {
		/*
		 * Establish co-operative interface with the APM
		 * BIOS. If the key 'UseRealMode' is set to '1' in
		 * the 'Power.Drv' section of the 'system.ini' file
		 * then use real mode 'int 15h' connection otherwise
		 * use the 16-bit protected mode connection
		 */
		if (cIDFlags & USEREALMODE) {
			if (EstablishInt15hConnection() != TRUE) // Connected?
				return (FALSE);		// N: Abort Driver Load
		} else {
			if (Establish16BitConnection() != TRUE)	// Connected ?
				return (FALSE);		// N: Abort Driver Load
		}
	} else {
		/*
		 * Establish co-operative interface with the APM BIOS
		 * by issueing a 32-bit connect call. The connect call is
		 * issued thru the APM VxD 'VPOWERD'.
		 */
		
		if ((cIDFlags & FIRSTTIMEENABLE) != FIRSTTIMEENABLE) {
			if (Establish32BitConnection() != TRUE)	// Q: Connected?
				return (FALSE);		// N: Abort driver load
		}
	}

	return (TRUE);
}

/*
 * GetPowerEventProcAddrs
 *
 * Description:
 *	o Store the addresses of the entry point 'PowerEventProc'
 *	  of the PM Aware Device Drivers. This would help to some
 *	  extent in speeding up the PM event notification process.
 *
 * Returns:
 *	None
 */

void
GetPowerEventProcAddrs()
{
	HANDLE 	handle;
	short	i;

	/*
	 * Get the address of the  'PowerEventProc' procedure for all
	 * the PM aware drivers
	 */

	NumPMAwareDrvs = 0;
	for (i = 0; i < NUMSYSTEMDRIVERS; i++) {
		handle = GetModuleHandle (SystemDrivers[i]);
		if (handle == NULL)
			continue;

		PowerEventProc [NumPMAwareDrvs] = 
				(FARPROC) GetProcAddress (handle,powerproc);
		if (PowerEventProc [NumPMAwareDrvs] == NULL)
			continue;

		NumPMAwareDrvs++;
	}
	
	/* Get the network driver handle		*/
	handle = WNetGetCaps(-1);
	if (handle != NULL) {
		PowerEventProc [NumPMAwareDrvs] = 
			(FARPROC) GetProcAddress (handle,powerproc);
		if (PowerEventProc [NumPMAwareDrvs] != NULL)
			NumPMAwareDrvs++;
	}

	/* Set flag to indicate that the address are read	*/
	cIDFlags |= POWERPROCADDRSREAD;
}

/*
 * ReadSystemIniFile
 *
 * Description:
 *	- This function reads the following entries in the 'system.ini'
 *
 *	  PowerState  - 0/1/2 (ADVANCED/STANDARD/OFF)
 *	  UseRealMode - 0/1  (Use 16-bit protected mode/Use Int 15h interface
 *			      in standard mode)
 *
 * Returns:
 *	 Current Power State
 */

WORD
ReadSystemIniFile()
{
	WORD	wUseAPMInt15;

	// Get the current PowerState
	sCurrentPMMode = GetPrivateProfileInt ( (LPSTR) DRIVERNAME,
					    (LPSTR) KEYPOWERSTATE,
					    ADVANCEDPOWERMODE,
					    (LPSTR) SYSTEMINI);

	if (sCurrentPMMode > MAXPOWERSTATE)
		sCurrentPMMode = ADVANCEDPOWERMODE;

	// Get the BIOS interface to be used in standard mode
	wUseAPMInt15 = GetPrivateProfileInt ( (LPSTR) DRIVERNAME,
					      (LPSTR) KEYUSEREALMODE,
					      USE16BITINTERFACE,
					      (LPSTR) SYSTEMINI);

	if (wUseAPMInt15 > 1)
		wUseAPMInt15 = USE16BITINTERFACE;

	if (wUseAPMInt15 == 1)
		cIDFlags |= USEREALMODE;

	return (sCurrentPMMode);
}


/*
 * DrvLoadTimeInit
 *
 * Description:
 *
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
 * Returns
 *	TRUE : Init Successful
 *	FALSE : Init failed. Abort driver load
 */

WORD FAR
DrvLoadTimeInit()
{
	LONG	dwWinFlags;

	cIDFlags = 0;	// Initialize the flags to zero

	dwWinFlags = GetWinFlags();
	if (dwWinFlags & WF_STANDARD) 	// Q: Standard mode ?
		cIDFlags |= STANDARDMODE;

	if (InstallationCheck() != TRUE)
		return (FALSE);

	GetDOSPowerState();

	if (cIDFlags & STANDARDMODE) {
		/*
	 	 * Allocate memory for local stack
	 	 */

		if ((hMemHandle = LocalAlloc (LMEM_FIXED,
					STACKSIZE)) == NULL) {
			return (FALSE);
		}
		wStackTop = hMemHandle + STACKSIZE - 1;
	
 		/*
	 	 * Note
	 	 * This is temporary. It will be removed once
		 * Windows 3.1 recognizes the new 'power.exe'
		 * DOS function 'Get Stats'.
	 	 *
  	 	 * Allocate DOS memory. This memory is used by
		 * the 'Get Stats' call. This call is used to
		 * determine whether there were any suspend/
		 * resume events when the DOS box was running
  	 	 * in Windows Standard Mode. This is required
  	 	 * since Windows is not yet aware of the DOS
		 * Power API 'Get Stats'.
  	 	 */

		if (cIDFlags & POWEREXEPRESENT) {
 			if ((SegmentSelector = GlobalDosAlloc (
				(DWORD) STATBUFFSIZE)) == NULL){
				LocalFree (hMemHandle);
				return (FALSE);
			}
		}
	}
	
	sCurrentPMMode = ReadSystemIniFile();

	/*
	 * Hook DOS APM Interrupt 2fh
	 */
	if ((cIDFlags & POWEREXEPRESENT) && (cIDFlags & STANDARDMODE))
		HookInt2fh();
		
	cIDFlags |= FIRSTTIMEENABLE;
	switch (sCurrentPMMode) {
		case ADVANCEDPOWERMODE:
			if (InitAPMDriver() == 1) {
				GetPowerEventProcAddrs();
			} else {
				if (cIDFlags & STANDARDMODE) {
					LocalFree (hMemHandle);
					if (cIDFlags & POWEREXEPRESENT)
					      GlobalDosFree ( (WORD)
					      SegmentSelector);
				}
				return (FALSE);
			}
			break;
		case STANDARDPOWERMODE:
			if (!(cIDFlags & STANDARDMODE))	{     // Enhanced Mode ?
				EnablePM();
				cIDFlags &= (~APMDISABLED);
				DisconnectAPM();
				break;
			}
			sPreviousPMMode = sCurrentPMMode;
			if (StandardOrOffMode() == FALSE)
				return (FALSE);
			break;
		case OFFPOWERMODE:
			if (!(cIDFlags & STANDARDMODE))	{     // Enhanced Mode ?
				DisablePM();
				cIDFlags &= APMDISABLED;
				DisconnectAPM();
				break;
			}
			else if ((cIDFlags & POWEREXEPRESENT) ||
			         (cIDFlags & APMDISABLED))
				break;
			sPreviousPMMode = sCurrentPMMode;
			if (StandardOrOffMode() == FALSE)
				return (FALSE);
			break;
		default:
			break;
	}

	cIDFlags |= DRIVERLOADED;

	return (TRUE);
}

/*
 * AdvancedMode
 *
 * Description:
 *	This function puts the System into Advanced Power Mangement Mode
 *
 * Returns:
 *	None
 */

WORD FAR
AdvancedMode()
{
	InitAPMDriver();
	if (!(cIDFlags & POWERPROCADDRSREAD))
		GetPowerEventProcAddrs();
}

/*
 * StandardOrOffMode
 *
 * Description
 *	This function puts the system to either Standard or Off Power
 *	Management Mode
 *
 * Returns
 *	Returns
 *		TRUE  : Successful
 *		FALSE : Failure
 */


WORD FAR
StandardOrOffMode()
{
	switch (sPreviousPMMode) {
		case ADVANCEDPOWERMODE:
			if (sCurrentPMMode == OFFPOWERMODE) {
				DisablePM();
				cIDFlags |= APMDISABLED;
			} else {
				cIDFlags &= (~(APMDISABLED));
			}
			DisconnectAPM();
			KillTimer (NULL, hTimerID);
			/* Stop issueing Idle calls 	*/
			if (cIDFlags & STANDARDMODE)
				Restore28hVector();
			break;
		case STANDARDPOWERMODE:
		case OFFPOWERMODE:
			if (EstablishAPMConnection() == 1) {
				if (sCurrentPMMode == OFFPOWERMODE) {
					DisablePM();
					cIDFlags |= APMDISABLED;
				} else {
					EnablePM();
					cIDFlags &= (~(APMDISABLED));
				}
				DisconnectAPM();
			} else {
				return (FALSE);
			}
			break;
		default:
			break;
	}

	return (TRUE);
}
