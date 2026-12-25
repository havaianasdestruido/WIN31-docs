/*
 * SL.H
 *
 * (C) Copyright Intel Corporation	1991-1992
 *
 * Contains the definitions of constants and structures used
 * in SL.C
 */

/* The messages the Options DLL would receive	*/

#define	APM_EXT_ICON		8	// Inquire control panel icon
#define	APM_EXT_OPTIONS		5	// Requests options dialog
#define	APM_OPTIONS_ICON	100	// Inquires option icon

#define	MAXLENGTH		20
#define	MSGLENGTH		50

#define	SLPLUGICON		100		// Icon name for SL power Icon
#define	SLLOGOICON		200     	// Icon name for SL logo Icon

#define	SLDLGNAME		"SLOPTIONS"	// Dialog Name

/*
 * Power states of the APM driver
 * These values are passed to the SL Options DLL as 'lParam1'
 */
#define	ADVANCEDPOWERMODE	0x0	// Advanced power mode
#define	STANDARDPOWERMODE	0x1	// Standard power mode
#define	OFFPOWERMODE		0x2	// Off power mode

#ifndef FALSE
#define	FALSE	0
#endif

#ifndef TRUE
#define	TRUE	1
#endif

#define	ID_TIMER	1
#define	UPDATE_FREQ	250

/* The values that CPU Speed can have	*/

#define	AUTOSPEED	0		// Automatic mode
#define	EFIBY8		1		// 12.5% of CPU speed
#define	EFIBY4		2		// 25% of CPU speed
#define	EFIBY2		3		// 50% of CPU speed
#define	EFI		4		// 100% of CPU speed

#define	MANUALSUSPENDWHENIDLE	0x1
#define	AUTOSUSPENDENABLE	0x2
#define	STANDBYWHENIDLE		0x4

#define	MODEMRESUMEENABLE	0x1
#define	CALENDAREVENTRSMENABLE	0x2

/*  String IDs 			*/
#define	IDS_AUTO		100
#define	IDS_100PERCENT		101
#define	IDS_50PERCENT		102
#define	IDS_25PERCENT		103
#define	IDS_12PERCENT		104
#define	IDS_INITERROR     	105
#define	IDS_SAVEERROR		106
#define	IDS_INVALIDDATE		107
#define	IDS_INVALIDTIME		108

#define	MINTIMERVALUE		1
#define	MAXTIMERVALUE		180
#define	MINDAY			1
#define	MAXDAY			31
#define	MINMONTH		1
#define	MAXMONTH		12
#define MINYEAR			0
#define	MAXYEAR			99
#define	MINHOURS		0
#define	MAXHOURS		23
#define	MINMINUTES		0
#define	MAXMINUTES		59
#define	MINSECONDS		0
#define	MAXSECONDS		59

#define	BTNUP			1
#define	BTNDN			2

#define	REFERENCE_YEAR		80		// MS DOS reference year 1980 
#define	NINETEENTH_CENTURY	19
#define	TWENTIETH_CENTURY	20

#define	NONE			0
#define	DAY			1
#define	MONTH			2
#define	YEAR			3

#define	NOFOCUS			0
#define	AUTOSUSPENDFOCUS	1
#define	DAYFOCUS		2
#define	MONTHFOCUS		3
#define	YEARFOCUS		4
#define	SECONDSFOCUS		5
#define	MINUTESFOCUS		6
#define	HOURFOCUS		7

#define	BN_CLICKEDUP		WM_USER+1
#define	BN_CLICKEDDN		WM_USER+2

#define	PAINT			1
#define	DRAW			2

#define	ARROWBITMAP		"ARROWBMP"

#define	STANDBYTIMERDIAL	0
#define	DATEDIAL		1
#define	TIMEDIAL		2

#define	AUTOMATIC		0
#define	MANUAL			1

#define	INVALIDDATE 		10
#define	INVALIDTIME		11
#define	CANNOTSAVE		12

#define		DEBUG_FILE(string)	fp=open("sl.dbg",O_TEXT|O_APPEND|O_WRONLY);\
	    				ptr=string;\
	    				write(fp,ptr,strlen(ptr));\
	    				close(fp);

/*
 * SL enhanced options structures
 */

struct CalEventTime {
	char	sHours;
	char	sMinutes;
	char	sSeconds;
};

struct CalEventDate {
	WORD	sDay;
	WORD	sMonth;
	WORD	sYear;
	WORD	sCentury;		// 19 or 20
};

struct SLOptionsStruct {
	char	cCPUSpeed;		// CPU Speed
	char	cStandbySuspendFlags;
	char	cResumeFlags;
	long	lStandbyTimer;		// Global Standby timer in secs
	struct CalEventTime EventTime;	// System resume time
	struct CalEventDate EventDate;	// System resume date
};

struct DialInfo {
	WORD	wLowerLimit;
	WORD	wUpperLimit;
	WORD	wRelationCode;
	WORD	wDlgItem;
} ;

struct DialData {
	WORD	index;
	WORD	wFieldCount;
};
