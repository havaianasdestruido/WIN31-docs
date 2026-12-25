/*  DRIVERS.H
**
**  Copyright (C) Microsoft, 1990, All Rights Reserved.
**
**
**  Multimedia Control Panel Drivers Applet.
**
**  Display a list of all installed drivers, allow user to configure
**  existing or install new ones.
**
*/
#include "dlgs.h"
#include "commdlg.h"


#ifdef DEBUG
#define DOUT(x) (OutputDebugStr("DRIVERS.CPL: "), OutputDebugStr(x), OutputDebugStr("\r\n"))
#define DOUTX(x) (OutputDebugStr(x))
#else
#define DOUT(x)     0
#define DOUTX(x)    0
#endif

#define MAXTYPES        10  
#define SECTION         512
#define MAXPATH		128
#define DLG_BROWSE      38
#define MAXSTR          256
#define UNLIST_LINE	1
#define NO_UNLIST_LINE	0
#define WEC_RESTART	0x42
#define DESC_INF	2
#define DESC_EXE	1
#define DESC_NOFILE	0

typedef struct idriver
{
    HANDLE  hDriver;
    char    szSection[MAXSTR];
    char    szAlias[MAXSTR];
    char    szFile[MAXPATH];
    char    szDesc[MAXSTR];
    struct  idriver *related;
    BOOL    bRelated;
    char    szRelated[MAXSTR];
    char    szRemove[MAXSTR];    
    int     fQueryable;     // 0 -> can't, 1 -> can, -1 -> need to check
    BOOL    bInstall;       // 0 -> no,    1 -> yes
} IDRIVER;

typedef IDRIVER  * PIDRIVER;
char itoastr[10];

extern HANDLE         myInstance;
extern char           szNULL[];                              
extern char           szType[];
extern char           szDrivers[];                                     
extern char           szBoot[];
extern char           szDriversHlp[];
extern char	      szInstallError[];
extern char	      szNoMemory[];    
extern char           szAppName[];                           
extern char           szUnlisted[];
extern char           szFullPath[];
extern char           szOemInf[];
extern char	      szDirOfSrc[];
extern char           szUserDrivers[];
extern char           szSetupInf[];
extern char           szControlIni[];
extern char           szDriversDesc[];
extern char           szSysIni[];
extern char           szMCI[];
extern char           szWAVE[];
extern char           szMIDI[];
extern char           szRestartDrv[];
extern char           szRelated[];
extern char           szMDrivers[];
extern char           szNULL[];
extern char           szBackslash[];
extern char           szOutOfRemoveSpace[];
extern char           szKnown[];
extern char           szRelatedDesc[];
extern char           szDrv[];
extern char           szSystem[];
extern int            iRestartMessage;
extern WORD           wHelpMessage;
extern DWORD          dwContext;
extern BOOL           bCopyVxD;
extern BOOL           bVxd;
extern BOOL	      bInstallBootLine;
extern BOOL           bFindOEM;
extern BOOL           bRestart;
extern BOOL           bCopyingRelated;			
extern BOOL	      bRelated;
extern HWND	      hlistbox;	

extern void	FAR PASCAL OpenDriverError     (HWND, LPSTR, LPSTR);	   
extern void     NEAR PASCAL RemoveSpaces        (LPSTR, LPSTR);
extern BOOL     FAR  PASCAL _loadds RestartDlg	(HWND, unsigned, WORD, LONG);
extern int      FAR  PASCAL _loadds AddDriversDlg (HWND, unsigned, WORD, LONG);
extern BOOL     FAR  PASCAL _loadds AddUnlistedDlg (HWND, unsigned, WORD, LONG);
extern BOOL	FAR  PASCAL mmAddNewDriver      (LPSTR, LPSTR, PIDRIVER);
extern BOOL     NEAR PASCAL PostRemove		(HWND, PIDRIVER, BOOL, int);
extern BOOL     NEAR PASCAL IsOnlyInstance      (HWND, PIDRIVER);
extern BOOL	NEAR PASCAL CopyToSysDir        (void);             
extern BOOL     NEAR PASCAL InstallDrivers      (HWND, HWND, PSTR);
extern void     NEAR PASCAL InitDrvConfigInfo	(LPDRVCONFIGINFO, PIDRIVER);
extern int      NEAR PASCAL AddIDriver          (HWND, PIDRIVER);
extern BOOL     NEAR PASCAL IsConfigurable      (PIDRIVER, HWND);
extern void     NEAR PASCAL BrowseDlg           (HWND, int);
extern BOOL     FAR  PASCAL wsInfParseInit      (void);
extern void	NEAR PASCAL wsStartWait         (void);   
extern void	NEAR PASCAL wsEndWait           (void);                      
extern int	NEAR PASCAL LoadDesc            (PIDRIVER, PSTR, PSTR);       
extern void	FAR  PASCAL InitFileCopy        (void);               
extern void	FAR  PASCAL TermFileCopy        (void);       
extern WORD	FAR  PASCAL wsCopySingleStatus  (int, int, LPSTR);
extern int	FAR  PASCAL strncmpi		(LPSTR, LPSTR, int);
extern int	FAR  PASCAL strncmpi            (LPSTR, LPSTR, int);


#define IDOK                1
#define IDCANCEL            2
#define ID_IGNORE           3
#define ID_CURRENT          4
#define ID_RETRY            5
#define ID_NEW              6

#define ID_DISK             101
#define ID_ADD              102
#define ID_CONFIGURE        103
#define ID_REMOVE           104
#define ID_EDIT             105
#define ID_TEXT             106

#define ID_FILE             201
#define ID_DIR              202
#define ID_FILE_LIST        203
#define ID_DIR_LIST         204
#define ID_TYPE             205

#define LB_AVAILABLE        301
#define ID_DRV		    302
#define ID_LIST		    303
#define ID_DRVSTRING        304
#define LB_INSTALLED        305
#define LB_UNLISTED         306

#define DLG_INSTALLED       1001
#define DLG_UPDATE	    1002
#define DLG_KNOWN           1003
#define DLG_RESTART         1004
#define DLG_EXISTS	    1005
#define DLG_INSERTDISK      1006

#define DLG_COPYERR	    1007

#define ASO_GLOBAL	    0x0001
#define ASO_FIXED	    0x0002
#define ASO_EXACT	    0x0004
#define ASO_COMPACT	    0x0008

#define IDS_NAME			2001
#define IDS_INFO			2002
#define IDS_NOINF			2003
#define IDS_DEFDRIVE			2004
#define IDS_OUTOFDISK			2005
#define IDS_DISKS			2006
#define IDS_INSTALLDRIVERS		2007
#define IDS_DRIVERDESC			2008		
#define IDS_OUT_OF_REMOVE_SPACE		2009
#define IDS_AVAILABLE_DRIVERS_DEFAULT	2010
#define IDS_INSTALLING_DRIVERS		2012
#define IDS_NO_DESCRIPTION		2013
#define IDS_ERRORBOX			2014
#define IDS_RESTARTTEXT			2015
#define IDS_CONFIGURE_DRIVER		2016
#define IDS_TOO_MANY_DRIVERS		2017
#define IDS_CANNOT_FIND		        2018
#define IDS_APPNAME			2019
#define IDS_DRIVERS			2020
#define IDS_SETUPINF			2021
#define IDS_CONTROLINI			2022
#define IDS_SYSINI			2023
#define IDS_MCI				2024
#define IDS_CONTROL_INI			2025
#define IDS_CONTROL_HLP			2026
#define IDS_WIN				2027
#define IDS_DOS				2028
#define IDS_BROWSE			2029
#define IDS_UPDATED			2031
#define IDS_CLOSE			2032
#define IDS_REMOVEORNOT			2033
#define IDS_UNLISTED			2034
#define IDS_KNOWN			2035
#define IDS_REMOVE			2036
#define IDS_REMOVEORNOTSTRICT		2037
#define IDS_USERINSTALLDRIVERS		2038
#define IDS_OEMSETUP		        2044
#define IDS_SYSTEM                      2045
#define IDS_FILE_ERROR			2046
#define IDS_MIDI			2047
#define IDS_WAVE			2048
#define IDS_UNABLE_TOINSTALL	        2049
#define IDS_BOOT			2050
#define IDS_RESTART_ADD 		2051
#define IDS_RESTART_REM			2052
#define IDS_FILEINUSEADD		2053
#define IDS_OEMDISKS			2054
#define IDS_FILEINUSEREM		2055
#define IDS_LASTQUERY                   2056
#define IDS_RELATEDDESC                 2057
#define IDS_DRIVER_EXISTS		2058

#define ID_STATUS0			4000
#define ID_STATUS1			(ID_STATUS0 + 1)
#define ID_STATUS2			(ID_STATUS0 + 2)
#define ID_STATUS3			(ID_STATUS0 + 3)
#define ID_STATUS4			(ID_STATUS0 + 4)
#define IDS_ERROR			5000

#define DRIVERS_ICON			6000
