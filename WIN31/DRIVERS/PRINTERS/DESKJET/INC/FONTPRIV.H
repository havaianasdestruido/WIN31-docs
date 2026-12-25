/*
 * $Revision:   1.3  $
 *
 *     $Date:   15 Sep 1989 12:57:54  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/fontpriv.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/fontpriv.h_v  $
 * 
 *    Rev 1.3   15 Sep 1989 12:57:54   steved
 * 
 * 	Removed "#undef DIALOG_MESSAGES".
 * 
 *    Rev 1.2   12 Aug 1989  9:43:20   steved
 * 
 * 	Modified structures for compatability with font installer and
 * 	PCM files.
 * 
 *    Rev 1.1   07 Jul 1989  7:45:50   robinm
 * 
 * 	Changed DEVMODE to DJDEVMODE
 * 
 *    Rev 1.0   18 Feb 1989 15:12:48   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

/*	PRIVATE header file to be shared between the font manager and the
 *	font builder (fontman.c and fontbld.c)
 *
 *	THIS FILE MUST BE PRECEDED BY RESOURCE.H
 */


#define LOCAL static

#undef MEMORY_MANAGER

#define APPNM_LEN         64
#define FNTBL_LEN       2048
#define FNTBL_MAXLEN   20480
#define FNTBL_MAXNM      750
#define FSUM_FNMLEN       72
#define FSUM_NMLEN        16
#define KEYNM_LEN       6144
#define LOTSOF_FONTS      50
#define MAX_BUFSIZE     5120
#define MAX_FONTS        250
#define MAX_FONTIDS     (MAX_FONTS*2+10)
#define MAXFILE_MAXMEM  1500
#define MAXFILE_MEM      100
#define MEM_BLOCK       2048
#define PERIODIC_LOOP     32
#define PORT_LEN         128
#define VERSION_LEN       16
#define WBUF_LEN         256
#define WRKBUF_LEN        64

#define FONTMAN_GENFAIL     -1
#define FM_RESOURCE_FAIL    -2
#define FM_STRINGALLOC_FAIL -3
#define FM_MEMALLOC_FAIL    -4
#define FM_MEMLOCK_FAIL     -5
#define FM_SOFTLOAD_FAIL    -6
#define FM_SOFTLOAD_DUPID   -7


typedef struct {
	WORD dfVersion;
	DWORD dfSize;
	char dfCopyright[60];
	} PFMSHORTHEADER;

typedef enum {
	fnt_fontname,
	fnt_escape,
	fnt_pfmpath,
	fnt_dlpath,
	fnt_pfmname,
	fnt_dlname
	} FNTNameList;

typedef struct {
	SYMBOLSET symbolSet;               /* symbol set (USASCII, Roman8) */
	short     tblSize;                 /* number of bytes in use by table */
	short     availMem;                /* available memory in name table */
	long      memUsage;                /* memory used by downloaded font */
	short     offset;                  /* offset to font in resource file */
	short     fontID;                  /* ID of soft font -1 if not soft */
	short     indName;                 /* ind to name of current font */
	short     indEscape;               /* ind to escape for current font */
	short     indPFMPath;              /* ind to pathname of current font */
	short     indDLPath;               /* ind of DL pathname of curr font */
	short     indPFMName;              /* ind to filename of current font */
	short     indDLName;               /* ind of DL filename of curr font */
	long      lPCMOffset;              /* offset into PCM file (craigc) */
	short     numExistingIDs;          /* # of existing font ID's */
	short     existingID[MAX_FONTIDS]; /* existing font ID's */
	short     numExistingNames;        /* number of names in table */
	short     indExistingName[FNTBL_MAXNM];/* ind to existing names in table */
	char      softFontBuf[WBUF_LEN];   /* soft font buffer */
	char      workBuf[WBUF_LEN];       /* work buffer */
	HANDLE    hNMTBL;                  /* handle to name table */
	} FONTNAMETABLE;

typedef struct {
	short  status;                     /* non-zero if failure */
	short  numFontsLoaded;             /* number of fonts loaded */
	short  currentCart;                /* current cartridge font */
	short  numCartridges;              /* number of cartridges remaining */
	short  nextRFont;                  /* next ROM font */
	short  lastRFont;                  /* last ROM font */
	short  nextCFont[DEVMODE_MAXCART]; /* next cartridge font */
	short  lastCFont[DEVMODE_MAXCART]; /* last cartridge font */
	HANDLE hWinSF;                     /* handle to keynames list */
	DWORD  freemem;                    /* free memory in fontSummary */
	WORD   softfonts;                  /* number of key words in win.ini */
	char   appName[APPNM_LEN];         /* application name for win.ini */
	LPSTR  lpKeyName;                  /* lp to keyNames */
	char   keyNames[KEYNM_LEN];        /* list of soft fonts from win.ini */
	} LOADFONTSTATE;

typedef FONTNAMETABLE far * LPFNT;
typedef LOADFONTSTATE far * LPLFS;


extern HANDLE FAR PASCAL buildFontSummary(LPDJDEVMODE, HANDLE, LPSTR, HANDLE);
extern WORD FAR PASCAL countKeyWords(LPSTR);

extern HANDLE gHFontSummary;
extern HANDLE gHLS;
extern WORD gKeyCount;
