/***************************************************************************

   WSUTYPES.H

   This file contains typedefs used by various modules in the Windows 
   portion of setup for windows.

   Paul Kennedy
   Copyright (C) Microsoft, 1989
   November 2,

   Modification History:

   11/2/90: Created

   9/4/91: MC added WPD data structures so that we can suck a printer
              description string from WPD files for upgrade purposes.

***************************************************************************/

#ifdef WINBALL
#include "wbnsinf.h"
#endif

// record for holding profile string writes

typedef struct tag_LPLOG_ENTRY {
	struct tag_LPLOG_ENTRY  FAR *lpNext;
	                        char szSection[30];
	                        char szKey[50];
                        	char szValue[80];
                        	char szIniFile[15];
} LOG_ENTRY, FAR *LPLOG_ENTRY;

// Only used within the CUSTOMINFO struct.

typedef struct {
   HWND hDlg;
   WORD wBox;
} PARTIAL_OPTION;

// Used for partial install dialog and add/remove dialog.

typedef struct {
   PARTIAL_OPTION Readme;
   PARTIAL_OPTION Accessories;
   PARTIAL_OPTION Games;
   PARTIAL_OPTION Savers;
   PARTIAL_OPTION Wallpaper;
   long           lDiskSpaceDelta;
} CUSTOMINFO,NEAR *NPCUSTOMINFO;

// Use these guys to suck a printer description string out of a PSCRIPT WPD file
// so that we can update the stupid thing.

#define DMBIN_LAST        15
#define DMBIN_FIRST       0

#define NUMFEEDS (DMBIN_LAST - DMBIN_FIRST + 2)
//      have to keep size of array compatible with previous
//      wpd  files.
#define NUMDEVICERES 4

typedef struct {
	int iPaperType;
	RECT rcImage;
} PAPER_REC;

typedef struct { 
	long	cap_loc;
	int	cap_len;
	long	dir_loc;
	int	dir_len;
	long	pss_loc;
	int	pss_len;
} PS_RES_HEADER;

typedef struct {
	int	version;		        // version number
	char	Name[32];		     // the printer name
	int	defFeed;		        // default feeder (DMBIN_*)
	BOOL	feed[NUMFEEDS];
	int	defRes;
	int	defJobTimeout;
	BOOL	fEOF;
	BOOL	fColor;
	int	ScreenFreq;	                 // in 10ths of an inch
	int	ScreenAngle;	              // in 10ths of a degree
   int   iMaxVM;                      // amount of printer VM in K
	int	iDeviceRes[NUMDEVICERES];    // device resolutions
	int	iCapsBits;	                 // various capabilities bits
	int	iNumPapers;	                 // # of paper sizes supported
	PAPER_REC Paper[1];	              // variable size array of papers supported
} PRINTER, FAR *LPPRINTER, *PPRINTER;

