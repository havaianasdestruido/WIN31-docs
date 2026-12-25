/*
 * PWRVAR.H
 *
 * (C) Copyright Intel Corporation. 1991-92
 *
 * This file contains all the global data structures and
 * variables
 *
 */

/*
 * This flag stores the following information
 *
 * Bit 0	-  Set once the driver is opened. This is used to fail
 *		   further attempts to open the driver.
 * Bit 1	-  This bit used for suspend processing
 * Bit 2	-  Set if DOS APM driver 'power.exe' is installed
 * Bit 3	-  Set to indicate that the first DRV_ENABLE message is
 *		   not yet received
 * Bit 4	-  Set when int 28h is hooked
 * Bit 5	-  Set when Windows is running in standard mode
 * Bit 6	-  Set when the driver is successfully loaded. This flag
 *		   is used to prevent control.exe from loading the power
 *		   applet when the power.drv is not installed
 * Bit 7	-  Set to indicate that the address of 'PowerEventProc'
 *		   procedure of all power aware drivers are read
 * Bit 8	-
 * Bit 9	-  Set if APM BIOS int 15h interface should be used in
 *		   instead of 16 bit protected mode interface in Windows
 *		   Standard mode
 * Bit 10	-  Set if PM events should be notified to DOS application
 */

WORD	cIDFlags;

/*
 * Note!!!!
 *
 * The following variable should be removed once Windows recognizes
 * the DOS Power APIs
 */
DWORD	SegmentSelector;	// The value returned buy GlobalDosAlloc

WORD	hTimerID;
HANDLE	APMDrvHandle;
WORD	sCurrentPMMode;		// Current Power Management Mode
WORD	sPreviousPMMode;	// Previous Power Management Mode
WORD	sDOSAPMState;		// DOS Power State before it was disabled
				// by Windows (i.e., by power.drv or
				// vpowerd.386)

/*
 * Modules names of all the Windows System drivers
 */
char *SystemDrivers[NUMSYSTEMDRIVERS] = {
	"SYSTEM",
	"DISPLAY",
	"KEYBOARD",
	"MOUSE",
	"COMM",
	"SOUND",
	"NETWORK"
};

/*
 * Array to store 'PowerEventProc' procedure addresses of
 * PM aware system drivers
 */

WORD (FAR PASCAL *PowerEventProc[NUMSYSTEMDRIVERS]) ();

WORD NumPMAwareDrvs;			// Number of PM aware System Drivers

LPSTR szPowerHelpFile = "POWER.HLP";	// Help file name

struct BatteryInfoStruct BatteryInfo;

char *powerproc = "PowerEventProc";		// The name of the procedure
						// in Power Aware System Drivers
						// while would receive PM
						// event notification
HANDLE hMemHandle;				// handle to Memory which would
						// be used as stack
WORD   wStackTop;				// Offset of stack top
						// i.e., initial sp of new stack
HANDLE hThisInstance;				// Instance Handle

BOOL	BatteryFlag;				// Flag to indiacate that
						// Battery Info available
#ifdef DEBUG
char	debugbuff[101];
#endif

