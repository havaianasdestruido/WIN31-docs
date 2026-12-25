/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/*
 * mplayer.h
 */
#include "helpids.h"

#define _MAX_PATH      144      /* max. length of full pathname */
#define _MAX_FNAME   9      /* max. length of file name component */
#define _MAX_EXT     5      /* max. length of extension component */

#define	CODEBASE	_based(_segname("_CODE"))
#define SZCODE char CODEBASE

/* global array of all mci devices */

typedef struct {
    WORD    wDeviceType;        // flags, DTMCI_*
    PSTR    szDevice;           // name used to open device ie "WaveAudio"
    PSTR    szDeviceName;       // name to display to user  ie "Wave Audio"
    PSTR    szFileExt;          // file extensions used by device.
}   MCIDEVICE, *PMCIDEVICE;

#define MAX_MCI_DEVICES     50

extern WORD         gwCurDevice;       /* current device */
extern WORD         gwNumDevices;      /* number of available devices   */
extern MCIDEVICE    garMciDevices[];   /* array with info about a device */

/* global variables */

extern HANDLE       ghInst;            /* the application's instance handle   */
extern HFONT        ghfontMap;         /* font used for drawing the track map */
extern HWND         ghwndApp;          /* handle to the main dialog window    */
extern HWND         ghwndMap;          /* handle to the track map window      */
extern HWND         ghwndSB;           /* handle to the horizontal scroll bar */
extern HWND         ghwndStatic;       /* handle ot the static text window       */ 
extern HWND	    ghwndPlay;		/* handle to the 'Play' pushbutton        */
extern HWND	    ghwndPause;		/* handle to the 'Pause' pushbutton       */
extern HWND         ghwndStop;		/* handle to the 'Stop' pushbutton        */
extern HWND         ghwndEject;		/* handle ot the 'Eject' pushbutton       */
extern LPSTR        gszCmdLine;        /* null-terminated command line str.   */ 
extern WORD         gwDeviceID;        /* current MCI device ID (or NULL)     */
extern WORD         gwStatus;          /* status of current MCI device        */
extern WORD         gwNumTracks;       /* current # of tracks in the medium   */
extern WORD	    gwFirstTrack;      /* number of first track		      */
extern BOOL         gfValidMediaInfo;  /* are we displaying valid media info? */
extern BOOL         gfValidCaption;    /* are we displaying a valid caption?  */
extern BOOL         gfCanEject;        /* can the medium be ejected?          */
extern BOOL	    gfDisablePause;    /* is pause known to not work?	      */
extern BOOL	    gfUsesFrames;      /* Does it use frames, not milliseconds? */
extern DWORD        gdwLastSeekToPosition; /* Last requested seek position    */
extern DWORD        gdwMediaLength;    /* length of entire medium in msec.    */
extern DWORD	    gdwMediaStart;     /* start of medium in msec.	      */
extern DWORD NEAR * gadwTrackStart;    /* array of track start positions      */ 
extern SZCODE       aszIntl[];         /* string for international section */
extern char         gachAppName[];     /* string for holding the app. name  */
extern char         chDecimal;         /* Stores current decimal seperator */
extern char         chTime;            /* Stores the current Time seperator */
extern char	    aszNotReadyFormat[];
extern char	    aszReadyFormat[];
extern char         gachFileDevice[];  /* string holding the current file or device name */
extern char         gszHelpFileName[]; /* name of the help file        */

extern WORD         gwScrollPos;       /* the current position of the scrollbar  */
extern DWORD        gdwSeekPosition;   /* Position to seek to after skipping track. */
extern BOOL         gfScrollTrack;     /* is user dragging the scrollbar thumb?  */
extern BOOL         gfUsesFiles;       /* If this is an MCI compound device, does it use files? */
/* constants */

#define DEVNAME_MAXLEN	    40	       /* the maximum length of a device name */

/* <gwStatus> status codes ( valid if <gwDeviceID> is not NULL ) */

#define STATUS_STARTUP          0      /* state on program startup            */
#define STATUS_ERROR            1      /* unknown, invalid, or error state    */
#define STATUS_STOPPED          2      /* stopped (not playing, not paused)   */
#define STATUS_PAUSED           3      /* paused                              */ 
#define STATUS_PLAYING          4      /* playing                             */
#define STATUS_EJECTED          5      /* ejected (the device's door is open) */
#define STATUS_SEEKING          6      /* seeking                             */
#define STATUS_WILDCARD         7      /* Unknown value--allow all commands   */


/* IDs of icons and dialog boxes */

#define APPICON                 10     /* ID of the application's icon        */
#define MPLAYERBOX              11     /* ID of the main "MPlayer" dialog box */
#define	MPLAYERACCEL		1

/* IDs of the MPLAYERBOX (main dialog box) controls */

#define ID_MAP                  20     /* ID of thetrack map                  */  
#define ID_SB                   21     /* ID of the horizontal scrollbar      */
#define ID_STATIC               22     /* ID of the static text control       */ 
#define ID_PLAY                 23     /* ID of the 'Play' pushbutton         */
#define ID_PAUSE                24     /* ID of the 'Pause' pushbutton        */
#define ID_STOP                 25     /* ID of the 'Stop' pushbutton         */
#define ID_EJECT                28     /* ID of the 'Eject' pushbutton        */


/* IDs of the string resources */

#define IDS_APPNAME             100    /* ID of the application name string   */
#define IDS_OPENTITLE           102    /* ID of the "Open Media File" str.    */
#define IDS_OUTOFMEMORY         103    /* ID of the "Out of memory" string    */
#define IDS_CANTOPENFILEDEV     104    /* ID of the "Cannot open file" string */
#define IDS_DEVICEINUSE         105    /* ID of the "Device is in use" string */
#define IDS_CANTACCESSFILEDEV   107    /* ID of the "Cannot access..." str.   */
#define IDS_DEVICECANNOTPLAY    108    /* ID of the "Cannot play..." str.     */
#define IDS_DEVICEERROR		117    /* ID of the "Device error" str.	      */
#define IDS_SCALE               109    /* ID of the "Scale" string            */
#define	IDS_NOTREADYFORMAT	132
#define	IDS_READYFORMAT		133
#define	IDS_ALLFILES		134
#define IDS_ANYDEVICE           135
#define IDS_CLASSROOT           136

#define IDS_NOGOODTIMEFORMATS   137
#define IDS_NOTIFYFAILURE       138

#define IDS_INIFILE             140    /* ID of the private INI file name     */
#define IDS_HELPFILE            141    /* ID of help file name     */
#define IDS_MEDIAPLAYERCLASS    142    /* ID of the media player class name */

#define IDS_NOMCIDEVICES        143    /* no MCI devices are installed.  */


/* track map scale values */

#define SCALE_HOURS             151    /* draw the scale in hours          */
#define SCALE_MINUTES           152    /* draw the scale in minutes        */
#define SCALE_SECONDS           153    /* draw the scale in seconds        */
#define SCALE_MSEC              154    /* draw it in milli vanilliseconds  */
#define SCALE_FRAMES		155    /* draw scale in 'frames'	   */
#define SCALE_TRACKS		156
#define SCALE_NOTRACKS		157  

/* macros for displaying error messages ( using WINCOM features ) */

#define MB_ERROR    (MB_ICONEXCLAMATION | MB_OK)
#define Error(hwnd, idsFmt)                                               \
    ( ErrorResBox(hwnd, ghInst, MB_ERROR, IDS_APPNAME, (idsFmt)), FALSE )
#define Error1(hwnd, idsFmt, arg1)                                        \
    ( ErrorResBox(hwnd, ghInst, MB_ERROR, IDS_APPNAME, (idsFmt), (arg1)), \
        FALSE )
#define Error2(hwnd, idsFmt, arg1, arg2)                                  \
    ( ErrorResBox(hwnd, ghInst, MB_ERROR, IDS_APPNAME,  (idsFmt), (arg1), \
        (arg2)), FALSE )


/* prototypes from "errorbox.c" */
short FAR cdecl ErrorResBox(HWND hwnd, HANDLE hInst, WORD flags,
	WORD idAppName, WORD idErrorStr, ...);

/* function prototypes from "mplayer.c" */

void FAR PASCAL UpdateDisplay(void);
void FAR PASCAL EnableTimer(BOOL fEnable);
BOOL FAR PASCAL MPlayerDlgProc(HWND hwnd, WORD wMsg, WORD wParam, LONG lParam);

/* function prototypes from "init.c" */
BOOL FAR PASCAL AppInit(HANDLE hInst, HANDLE hPrev, LPSTR szCmdLine);
void FAR PASCAL InitMPlayerDialog(HWND hwnd, int nCmdShow);
BOOL FAR PASCAL GetIntlSpecs(void);

/* function prototypes from "open.c" */

BOOL FAR PASCAL DoOpen(void);
BOOL FAR PASCAL DoChooseDevice(WORD wID);
void FAR PASCAL CheckDeviceMenu(void);
BOOL FAR PASCAL OpenMciDevice(LPSTR szFile, WORD wDevice);

/* function prototype from "trackmap.c" */

LONG FAR PASCAL fnMPlayerTrackMap(HWND hwnd, WORD wMsg, WORD wParam,
    LONG lParam);

/* function prototypes from "mci.c" */

BOOL FAR PASCAL OpenMCI(LPSTR szFile, LPSTR szDevice);
void FAR PASCAL UpdateMCI(void);
void FAR PASCAL CloseMCI(BOOL fUpdateDisplay);
BOOL FAR PASCAL PlayMCI(void);
BOOL FAR PASCAL PauseMCI(void);
BOOL FAR PASCAL StopMCI(void);
BOOL FAR PASCAL EjectMCI(BOOL fOpen);
WORD FAR PASCAL StatusMCI(DWORD FAR *pdwPosition, LPSTR lpsz, WORD wLen);
BOOL FAR PASCAL SeekMCI(DWORD dwPosition);
void FAR PASCAL SkipTrackMCI(int iSkip);

#define DTMCI_ERROR		0x0000
#define DTMCI_SIMPLEDEV 	0x0001
#define DTMCI_FILEDEV		0x0002
#define DTMCI_COMPOUNDDEV       0x0004
#define DTMCI_CANPLAY           0x0010
#define DTMCI_CANEJECT          0x0020
#define	DTMCI_IGNOREDEVICE	0x0040
WORD FAR PASCAL DeviceTypeMCI(LPSTR szDevice, LPSTR szDeviceName, int nBuf);

/* function prototype from init.c */
void FAR PASCAL WriteOutPosition(void);

/* function prototype from "math.asm" */

DWORD FAR PASCAL muldiv32(DWORD, DWORD, DWORD);


/* constants */

#define SCROLL_RANGE        4096             /* range of the scrollbar        */
#define SCROLL_GRANULARITY  SCROLL_RANGE/128 /* granularity of the scrollbar  */
#define SCROLL_BIGGRAN	    SCROLL_RANGE/16  /* gran. for page up/down in time mode */
#define UPDATE_TIMER        1                /* # of the timer being used     */
#define UPDATE_MSEC         500              /* msec between display updates  */
#define UPDATE_INACTIVE_MSEC 2000	     /* msec betw. upds. when inactive*/
#define SKIPTRACKDELAY_MSEC 3000             /* max msec for double-page-left */


#include "sscroll.h"

#define SetScrollRange(hwnd,min,max,fRedraw)	SendMessage(hwnd,SBM_SETRANGE,(WPARAM)(fRedraw),(LPARAM)MAKELONG(min,max))
    
#define SetScrollPos(hwnd,pos,fRedraw)  SendMessage(hwnd,SBM_SETPOS,(WPARAM)(pos),(LPARAM)(fRedraw))

#define SetDlgFocus(hwnd)   SendMessage(ghwndApp, WM_NEXTDLGCTL, (WPARAM)(hwnd), 1L)

#ifdef DEBUG
        int __iDebugLevel;

        extern void cdecl dprintf(LPSTR, ...);

        #define DPF  if (__iDebugLevel >  0) dprintf
        #define DPF1 if (__iDebugLevel >= 1) dprintf
        #define DPF2 if (__iDebugLevel >= 2) dprintf
        #define DPF3 if (__iDebugLevel >= 3) dprintf
        #define DPF4 if (__iDebugLevel >= 4) dprintf
	#define CPF
#else
	#define DPF	; / ## /
	#define DPF1	; / ## /
	#define DPF2	; / ## /
	#define DPF3	; / ## /
	#define DPF4	; / ## /

	#define CPF	  / ## /
#endif

/*----Constants--------------------------------------------------------------*/
    /* Push buttons */
#define psh15       0x040e
#define pshHelp     psh15
    /* Checkboxes */
#define chx1        0x0410
    /* Static text */
#define stc1        0x0440
#define stc2        0x0441
#define stc3        0x0442
#define stc4        0x0443
    /* Listboxes */
#define lst1        0x0460
#define lst2        0x0461
    /* Combo boxes */
#define cmb1        0x0470
#define cmb2        0x0471
    /* Edit controls */
#define edt1        0x0480
