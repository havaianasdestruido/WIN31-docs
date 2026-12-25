/*----------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1991. All Rights Reserved.   ;
;----------------------------------------------------------------------*/

/*----------------------------------------------------------------------;
;									;
;	Constants / Structures / string constants used in winoldap	;
;									;
;----------------------------------------------------------------------*/

/*----------------------------------------------------------------------;
; define hardcoded constants:						;
;-----------------------------------------------------------------------*/

#define fRelease	8192
#define fAckReq		32768
#define DATATHRESHOLD	32
#define WM_WOA_START 	WM_USER+1 	  /* message which loads woa */
#define WM_WOA_END   	WM_USER+2	  /* message which closes woa */
#define WM_WOA_RESTART 	WM_USER+3	  /* restart from iconic state */
#define WM_WOA_ERROR	WM_USER+4   	  /* force terminate with error */
#define MAXICONNAMELENGTH 16		  /* max. length of icon name */
#define BASICICONNAMELENGTH 4	 /* basic part of icon name has 4 chars */
#define ICONTICKMARK	 183	/* char to distinguish diff instances */
#define MAXAPPS	 100		/* number of loadable old apps */
#define SC_PASTE 1          	/* identifier for paste menu item */
#define BACKSLASH '\\'		
#define	MAX_DDESERV 16		/* maximum number of DDE servers */
#define	ASYNCSWITCHOK	1	/* should be same as in woapif.inc */

/* The structures used in Winoldap */

/* This will enable us to locate or generate paste file name 
   which will be used for pasting */

struct 	WOAglobals 
{
  struct 
  {
    	char 	szIconBasicName[4] ;  	/* basic name of an icon */
 	int	nIconNameLength; 	/* actual name length */
	int  	nIconTickCount ; 	/* associated tick counts */
  } LoadedIcons [MAXAPPS] ;

  int nNumApps	;	/* number of apps loaded till now */

}   woaInstanceData ;

/* Following three structs are used to communicate with shell DDE */

struct	hDataICON {
	WORD hDFlags;
	WORD hDcf;
	WORD hDnWidth;
	WORD hDnHeight;
	BYTE hDnPlanes;
	BYTE hDnBitsPixel;
	DWORD hDlpANDBits;
	DWORD hDlpXORBits;
};

struct hDataTitle {
	WORD hDFlags;
	WORD hDcf;
	BYTE hDTtlTxt;
};

struct hDataWkDir {
	WORD hDFlags;
	WORD hDcf;
	BYTE hDWkDir;
}; 

/*-------------------------------------------------------------------*/
	
/* The strings used in winoldap */

/* All atoms have to be in uppercase */

char DDESrvNm[] = "SHELL" ;		/* DDE Server name */
char DDETopic[] = "APPPROPERTIES" ;	/* The get properties topic */
char DDEIcItem[]= "GETICON" ;		/* The get icon item name */
char DDETtItem[] = "GETDESCRIPTION" ;	/* The get title item name	*/
char DDEWdItem[] = "GETWORKINGDIR" ;	/* The get working dir item name */

char WoaClass[] = "WOA";		/* winoldap class */ 
char szKeyboard [] = "KEYBOARD" ;	/* name for keyboard module */
char szOEMKeyScan [] = "OEMKeyScan" ;	/* name of the function of interest */
char boot[]= "boot";			/* system.ini section */
char szgrabber[]= "286grabber";		/* system.ini entry (left side) */
char DefGrabber[]= "winoldap.grb";	/* system.ini entry (right side) */
char *tempstr = "\.tmp";		/* temp file suffix used by winoldap*/
char *WoaPrefix = "~WOA";		/* temp file prefix used by winoldap*/
char *PrSFSuffix = "fffe\.tmp";		/* suffix of print screen file */
char *PaSFSuffix = "ffff\.tmp";		/* suffix of paste screen file */
LPSTR shell="command.com";		/* shell of dos */
LPSTR sysini="system.ini";		/* system initialization file */
LPSTR nonWindowsApp = "NonWindowsApp";	/* system.ini section */
LPSTR commenvsize = "CommandEnvSize";	/*for adding /e:size to command.com*/
char ORStr[] = "or";			/* seperator */
char netasyncSwitch[]="NetAsynchSwitching";	/* if switching is allowed */
char szStandard[]="standard";		/*standard section */
char szNetheap[]="netheapsize";		/* netheapsize entry */
