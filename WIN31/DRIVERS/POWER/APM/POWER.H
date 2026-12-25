/*
 * POWER.H
 *
 * (C) Copyright Intel Corporation. 1991-92
 *
 * This header file contains the definition of all 
 * constants and function prototypes
 *
 */

/*
 * Messages sent to the Options DLL
 */
#define	APM_EXT_OPTIONS		5	// Extensions message to display options
					// dialog
#define	APM_EXT_ICON		8	// Extensions message to obtain Control
					// Panel Icon
#define	APM_OPTIONS_ICON	100	// Extensions message to obtain options
					// button icon

/*
 * Defines used to set/reset/test 'cAPMIDFlags'
 */
#define	DRIVEROPENFLAG		0x1	// Set if Driver open
#define	OKTOSUSPEND		0x2	// Used for suspend processing
#define	POWEREXEPRESENT		0x4	// Set if DOS APM Driver power.exe
					// is installed
#define	FIRSTTIMEENABLE		0x8	// Set to indicate that the first
					// DRV_ENABLE message is not yet
					// received
#define	STANDARDMODE		0x10	// Standard mode or Enhanced
					//       1 - Standard mode
					//       0 - Enhanced mode
#define	DRIVERLOADED		0x20	// Flag to  indicate whether the driver
					// is loaded successfully. This flag
					// used to inform the control panel
					// whether or not to load the power
					// applet
#define	POWERPROCADDRSREAD	0x40	// Set once the address of 
					// 'PowerEventProc' of all the device
					// drivers are read
#define	APMDISABLED		0x80	// Set if APM is disabled
#define	USEREALMODE		0x100	// Set if APM BIOS int 15 interface
					// should be used in Windows Standard
					// mode instead of 16-bit protected mode
					// interface
#define	NOTIFYDOS		0x200	// Set if all PM events should be
					// notified to DOS applications
#define	DESCRIPTORSBUILT	0x400	// Set if descriptors to the 16-Bit APM
					// BIOS code and data segments built


#define	NUMSYSTEMDRIVERS	7	// Number of system drivers

/*
 * The frequency at which the polling function is called
 */
#define	POLLINGFREQUENCY	1000	// 1000 millisecs

#define	DOSPMENABLED		0x2	// DOS firmware PM (APM) enabled

/*
 * PM Event codes returned by Get PM Event call
 */

#define	STANDBYREQUEST		1
#define	SUSPENDREQUEST		2
#define	STANDARDRESUME		3	
#define	CRITICALRESUME		4
#define	BATTERYLOW		5

#define NOPMEVENTS		0x80

/*
 * System State IDs for APM BIOS Set Power State call
 */
#define	STANDBY			1	// System Stand-by
#define	SUSPEND			2	// System Suspend

/*
 * Number of bytes of DOS memory required to execute the
 * DOS Power Management API GetStats
 * Note
 * This should be removed once windows recognizes GetStats
 * DOS Power Management API
 */
#define	STATBUFFSIZE		2	

/*
 * When Windows is executing in standard mode, the APM driver
 * should provide a stack large enough for modest use by the
 * APM BIOS. In enhanced mode since the APM BIOS functions
 * are called thru the Power VxD the installable driver
 * need not worry about it. Also Windows porvides the VxD with
 * fairly large stack.
 */
#define	STACKSIZE		1024

/*
 * Power states of the APM driver
 * These values are used to set the key word 'PowerStatus'
 * in the 'Power.Drv' section of the 'System.Ini' file
 */
#define	ADVANCEDPOWERMODE	0x0	// Advanced state
#define	STANDARDPOWERMODE	0x1	// Standard mode
#define	OFFPOWERMODE		0x2	// Off mode

#define	MAXPOWERSTATE		OFFPOWERMODE

/*
 * Keywords and the section name in SYSTEM.INI used by the driver
 */
#define	DRIVERNAME		"Power.Drv"
#define	KEYPOWERSTATE		"PowerStatus"
#define	KEYUSEREALMODE		"UseRealMode"

#define	SYSTEMINI		"SYSTEM.INI"

#define	USE16BITINTERFACE	0

#define	NUMBATTSTATUSSTRINGS	3	// Number of battery status
					// strings in the power dialog

#define	DIALOGWITHGUAGE		"POWERDLG1"	// Dialog with fuel guage
#define	DIALOGWITHOUTGUAGE	"POWERDLG2"	// Dialog without fuel guage

/*
 * String IDs of the battery low messages in the string table 
 */
#define	SIZEOFBATTERYLOWMSG	101
#define	SIZEOFWARNINGSTRING	16
#define	SIZEOFTITLESTRING	16
#define	SIZEOFBATTLOWICONTITLE	16


/*
 * The values returned by the Get Power Status call
 * are stored in this structure
 */

struct BatteryInfoStruct {
	unsigned char	ACLineStatus;	// 0 - Off-line
					// 1 - On-Line
					// 255 - Unknown
	unsigned char	BatteryStatus;	// 0 -High
					// 1 - Low
					// 2 - Critical
					// 3 - Charging
					// 255 - Unknown
	unsigned char	BatteryLife;	// 0 : 100 - % of full charge
					// 255 - Unknown
};

#define	OFFLINE		0
#define	ONLINE		1
#define	CHARGING	3

/*
 * The values returned by the APM Get Power Status call
 */
#define	NONE		0		// No Battery Information
#define	PRESENT		1		// Battery Info available

#define	BATT_HIGH	0
#define	BATT_LOW	1
#define	BATT_CRITICAL	2
#define	BATT_CHARGING	3
#define	BATT_UNKNOWN	255

#define	FULL_PERCENT		90
#define	LOW_PERCENT		33
#define	CRITICAL_PERCENT	10

#define	UPDATEBATTERYEVENT	10
#define	BATT_INFO_UPDATE_FREQ	1000*60		// Update battery info
						// every minute
/*
 * StringIDs in the String Table
 */

#define	IDS_APPNAME		101
#define	IDS_SHORTMESSAGE	102
#define	IDS_ADVANCED		103
#define	IDS_STANDARD		104
#define	IDS_OFF			105
#define	IDS_PCONBATTERY		106
#define	IDS_PCONAC		107
#define	IDS_UNKNOWN		108
#define	IDS_PCCHARGING		109
#define	IDS_BATTERYLOWMSG	110
#define	IDS_BATTLOWICONTITLE	111


/*
 * ICON IDs
 */

#define	PMICON		100
#define	BATTERYICON	200
#define	PLUGICON	300

#define	NUM_APPLETS	1		// Number of CPL applets

#define	BATTERY		1		// Display battery icon
#define	PLUG		2		// Display plug icon
#define	ID_TIMER	1

#define	PAINT		1
#define	UPDATE		2

#define	MAXLENGTH	40		// Maximum length of string
#define	UNKNOWN		255		// Battery Status Unknown

extern HANDLE FAR PASCAL WNetGetCaps ();
extern int  FAR PASCAL  Power_DlgProc( HWND, unsigned int, WORD, LONG );

extern LONG FAR PASCAL DriverProc (DWORD ,HANDLE ,WORD ,LONG ,LONG );
extern WORD InstallationCheck (void );
extern void GetDOSPowerState (void );
extern WORD FAR InitAPMDriver (void );
extern WORD FAR EstablishAPMConnection (void );
extern void GetPowerEventProcAddrs (void );
extern WORD ReadSystemIniFile (void );
extern VOID FAR PASCAL WEP (int );
extern WORD FAR PASCAL PMBIOSPoller(HWND ,WORD ,int ,DWORD );
extern WORD far NotifyDOSApps (WORD );
extern BOOL FAR PASCAL NotifyApps (HWND hWnd, DWORD lParam);
extern void NotifyDrivers (WORD );
extern void NotifyInstallableDrivers (WORD );
extern void far NotifyResumeEvent (WORD ,WORD);
extern long FAR PASCAL BatteryLowWndProc (HWND ,WORD , WORD ,LONG );
extern void RegisterBatteryLowWndClass(void );
extern void InitComboBox(HWND );
extern void DisplayBatteryStatus(HWND , BOOL);
extern void ShowBatteryOrPlug(HWND, WORD);
extern BOOL AnalyzeBatteryInfo (void );
extern void ShowOptionsBox (HWND , HICON);
extern void PaintFuelGuage(HWND, BOOL);
extern void far ProcessPMEvents (HWND, WORD);
extern WORD far SetPowerState (WORD );
extern WORD ResetSystemTime (void );
extern WORD NotifyVPOWERD (WORD );
extern void far ShowFlashingIcon (void );
extern WORD FAR DrvLoadTimeInit(void );
extern WORD FAR DisconnectAPM (void );
extern WORD FAR DisableDOSPowerExe (void );
extern WORD FAR EnableDOSPowerExe (WORD );
extern WORD FAR EnablePM (void );
extern WORD FAR DisablePM (void );
extern WORD FAR HookInt2fh (void );
extern WORD FAR Restore2fhVector (void );
extern WORD FAR AdvancedMode (void );
extern WORD FAR StandardOrOffMode (void );
extern WORD FAR Restore28hVector (void );
extern WORD FAR GetPMEvent (void );
