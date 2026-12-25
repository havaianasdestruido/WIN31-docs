/*
 * $Revision:   1.7  $
 *
 *     $Date:   18 Jan 1990 12:27:02  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/device.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/device.h_v  $
 * 
 *    Rev 1.7   18 Jan 1990 12:27:02   steved
 * 
 * 	Added new flag to indicate that no algorithmic capabilites are available
 * 	in a font, NO_ALG_CAPS.
 * 
 *    Rev 1.6   13 Sep 1989 15:42:06   steved
 * 
 * 	Some fields were added to DEVICE, but not to DEVICEHDR.  Added 
 * 	epNumBands and epLastBandSz to DEVICEHDR.
 * 
 *    Rev 1.5   12 Sep 1989 17:06:06   steved
 * 
 * 	Added the following fields to the DEVICEHDR and DEVICE structures:
 * 
 * 		epYerr
 * 		epPgSoftNum
 * 		epMaxPgSoft
 * 		epFreeMem
 * 		epAvailMem
 * 
 * 	These fields are referenced in the newly added file memoman.c.
 * 
 * 	NOTE:  All of the fields above except epYerr are in control.c and/or
 * 	       reset.c, but are currently compiled out via LASERJET flag.
 * 
 *    Rev 1.4   16 Aug 1989 16:15:32   steved
 * 
 * 	Corrected comment for description of prtIndex fields in DEVICE
 * 	and DEVICEHDR structures.
 * 
 *    Rev 1.3   12 Aug 1989  9:48:26   steved
 * 
 * 	Changed second parameter of PtInRect prototype from LPPOINT to
 * 	POINT.
 * 
 *    Rev 1.2   13 Jul 1989 11:45:52   robinm
 * 
 * 	Added fields to PAPERFORMAT structure from HPPCL driver
 * 
 *    Rev 1.1   13 Jun 1989 10:05:54   steved
 * 
 * 	Added LOCAL_Q_SIZE define.  Updated DEVICEHDR and DEVICE
 * 	structures to include a field for the printer index
 * 	(prtIndex).  A 0 indicates DeskJet and a 1 indicates
 * 	DeskJet PLUS.
 * 
 *    Rev 1.0   18 Feb 1989 14:59:48   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

/* hplaserjet's own device.h */
#undef LASERJET
#define BLOCK_SIZE      512
#define LINE_LEN         80
#define ESC_LEN          30
#define LOCAL_Q_SIZE    150

#define DEV_PORT    0x8888
#define DEV_LAND    0x8889

#define DRAFTFLAG   0x01
#define BREAKFLAG   0x02
#define GRXFLAG     0x04    /* flag to see if any graphics output to the buffer */
#define LOWRES      0x08
#define TEXTFLAG    0x10    /* text output to the buffer */
#define INFO        0x20
#define ANYGRX      0x40    /* any graphics in the entire page */


typedef TEXTXFORM far * LPTEXTXFORM;
typedef LOGFONT   far * LPLOGFONT;
typedef FONTINFO  far * LPFONTINFO;
typedef DRAWMODE  far * LPDRAWMODE;
typedef TEXTMETRIC far * LPTEXTMETRIC;

/*      Font weights lightest to darkest.                               */
#define FW_DONTCARE             0
#define FW_THIN                 100
#define FW_EXTRALIGHT           200
#define FW_LIGHT                300
#define FW_NORMAL               400
#define FW_MEDIUM               500
#define FW_SEMIBOLD             600
#define FW_BOLD                 700
#define FW_EXTRABOLD            800
#define FW_HEAVY                900

#define HEIGHT_WIDTH  		10
#define HEIGHT_HWIDTH  		20
#define HEIGHT_DHWIDTH  	30
#define HHEIGHT_WIDTH  		40
#define HHEIGHT_HWIDTH  	50
#define HHEIGHT_DHWIDTH  	60
#define NO_ALG_CAPS       100

#define FW_ULTRALIGHT           FW_EXTRALIGHT
#define FW_REGULAR              FW_NORMAL
#define FW_DEMIBOLD             FW_SEMIBOLD
#define FW_ULTRABOLD            FW_EXTRABOLD
#define FW_BLACK                FW_HEAVY

#define TRANS_MIN   (0x80)

BOOL FAR PASCAL TextOut(HANDLE, short, short, LPSTR, short);

int         FAR PASCAL SetRect(LPRECT, int, int, int, int);
int         FAR PASCAL SetRectEmpty(LPRECT);
int         FAR PASCAL CopyRect(LPRECT, LPRECT);
int         FAR PASCAL InflateRect(LPRECT, int, int);
int         FAR PASCAL IntersectRect(LPRECT, LPRECT, LPRECT);
int         FAR PASCAL UnionRect(LPRECT, LPRECT, LPRECT);
int         FAR PASCAL OffsetRect(LPRECT, int, int);
BOOL        FAR PASCAL IsRectEmpty(LPRECT);
BOOL        FAR PASCAL PtInRect(LPRECT, POINT);



/* heap structure :

    base                                                    base + start
    |                                                            |
   \|/                                                          \|/
    string chars (ELEMENT)--->                              index ---->
*/

typedef struct
{
    short y,
          x,
          size,
          count,
	  ctl;
}   ELEHDR;

typedef struct
{
    short y,
          x,
          size,
          count,
	  ctl;
    char  pstr[2];     /* offset to base of string object */
}   ELEMENT;



typedef struct
	{
	FONTINFO fontInfo;
	short indFontSummary;		/* ind of selected font */
	SYMBOLSET symbolSet;		/* symbol set: USASCII or Roman 8 */
	} PRDFONTINFO, far * LPPRDFONTINFO;

typedef struct {
    char InitStyleError;
    char Hypoteneuse;
    char XMajorDistance;
    char YMajorDistance;
	} ASPECT;

typedef enum {
	fromdrawmode,
	justifywordbreaks,
	justifyletters
	} JUSTBREAKTYPE;

typedef struct {
	short extra;
	short rem;
	short err;
	WORD count;
	WORD ccount;
	} JUSTBREAKREC;

typedef JUSTBREAKTYPE FAR *LPJUSTBREAKTYPE;
typedef JUSTBREAKREC FAR *LPJUSTBREAKREC;

typedef struct {
short          epType  ;     /* DEV_LAND or DEV_PORT */
BITMAP         epBmpHdr;     /* bitmap structure */
PAPERFORMAT    epPF;
short          ephDC;        /* apps's callback abort proc */
short          epMode;       /* draft mode */
short          epNband;      /* nth band */
short          epXOffset;
short          epYOffset;
short          epJob;        /* job number */
short          epDoc;        /* current status of the document */
unsigned       epPtr;        /* spool buffer pointer */
short          epXerr;       /* running round off err */
short          epYerr;       /* running round off err */
short          ephMd;        /* module handle */
short          epECtl;       /* last escape control selected */
short          epCurx;
short          epCury;
HANDLE         epYPQ;
HANDLE         epHeap;
unsigned short epHPsize;
unsigned short epHPptr;
short          epNumBands;   /* number of print bands on page */
short          epLastBandSz; /* size of last band (does not have to be 64) */
short          epScaleFac;   /* 0=300 dpi ptr res, 1= 150, 2 = 75 */
short          epCopies;     /* number of copies */
short          epTray;       /* chosen tray*/
short          epPaper;      /* chosen paper size: 20=LETTER, 21=DINA4, */
                             /* 22=LEGAL, 23=B5, 24=EXEC, 25=A3, 26=LEDGER */
BYTE           epFontSub;    /* set if wrning message has already been */
                             /* given for substituted fonts on the page */
short          epPgSoftNum;  /* number of soft fonts used on current page */
short          epTotSoftNum; /* # soft fonts downloaded, incl. permanents */
short          epMaxPgSoft;  /* maximum soft fonts per page */
short          epMaxSoft;    /* maximum soft fonts */ 
BYTE           epGDItext;    /* set if GDI simulates text attributes */
BYTE           epOpaqText;   /* set if we got an opaque rectangle */
RECT           epGrxRect;    /* enclosing rect for page graphics */
short          epCaps;       /* printer capabilites */
short          epOptions;    /* options bits from options dialog */
long           epAvailMem;   /* initial available memory at reset time */
long           epFreeMem;
short          epTxWhite;		/* white text intensity */
HANDLE         epHFntSum;    /* handle fontSummary struct */
LPSTR          epLPFntSum;   /* locked pointer fontSummary struct */
JUSTBREAKTYPE  epJust;       /* kind of justification */
JUSTBREAKREC   epJustWB;     /* justification rec for word breaks */
JUSTBREAKREC   epJustLTR;    /* justification rec for letters */
HANDLE         epHWidths;    /* widths for ExtTextOut() */
char           epBug[4];     /* for bug protection */
char           epDevice[NAME_LEN];
char           epPort[NAME_LEN];
short          current_ctl;
short          graphics;
short          text_baseline;   
short          empty_raster_row;
short          prtIndex; /* index from DEVNAME base in string table*/
short          index;
short          max_point_size;				    
short          look_ahead;
short          start_queue;
unsigned short local_queue[LOCAL_Q_SIZE];
} DEVICEHDR;

typedef struct {
short          epType;       /* DEV_LAND or DEV_PORT */
BITMAP         epBmpHdr;     /* bitmap structure */
PAPERFORMAT    epPF;
short          ephDC;        /* apps's callback abort proc */
short          epMode;       /* draft mode */
short          epNband;      /* nth band */
short          epXOffset;
short          epYOffset;
short          epJob;        /* job number */
short          epDoc;        /* current status of the document */
unsigned       epPtr;        /* spool buffer pointer */
short          epXerr;
short          epYerr;       /* running round off err */
short          ephMd;        /* module handle */
short          epECtl;       /* last escape control selected */
short          epCurx;
short          epCury;
HANDLE         epYPQ;
HANDLE         epHeap;
unsigned short epHPsize;
unsigned short epHPptr;
short          epNumBands;   /* number of print bands on page */
short          epLastBandSz; /* size of last band (does not have to be 64) */
short          epScaleFac;   /* 0=300 dpi ptr res, 1= 150, 2 = 75 */
short          epCopies;     /* number of copies */
short          epTray;		
short          epPaper;      /* chosen paper size: 20=LETTER, 21=DINA4, */
                             /* 22=LEGAL, 23=B5, 24=EXEC, 25=A3, 26=LEDGER */
BYTE           epFontSub;    /* set if wrning message has already been */
                             /* given for substituted fonts on the page */
short          epPgSoftNum;  /* number of soft fonts used on current page */
short          epTotSoftNum; /* # soft fonts downloaded, incl. permanents */
short          epMaxPgSoft;  /* maximum soft fonts per page */
short          epMaxSoft;    /* maximum soft fonts */ 
BYTE           epGDItext;    /* set if GDI simulates text attributes */
BYTE           epOpaqText;   /* set if we got an opaque rectangle */
RECT           epGrxRect;    /* enclosing rect for page graphics */
short          epCaps;       /* printer capabilites */
short          epOptions;    /* options bits from options dialog */
long           epAvailMem;   /* initial available memory at reset time */
long           epFreeMem;
short          epTxWhite;		/* white text intensity */
HANDLE         epHFntSum;    /* handle fontSummary struct */
LPSTR          epLPFntSum;   /* locked pointer fontSummary struct */
JUSTBREAKTYPE  epJust;       /* kind of justification */
JUSTBREAKREC   epJustWB;     /* justification rec for word breaks */
JUSTBREAKREC   epJustLTR;    /* justification rec for letters */
HANDLE         epHWidths;    /* widths for ExtTextOut() */
char           epBug[4];     /* for bug protection */
char           epDevice[NAME_LEN];
char           epPort[NAME_LEN];
short          current_ctl;
short          graphics;
short          text_baseline;
short          empty_raster_row;
short          prtIndex; /* index from DEVNAME base in string table*/
short          index;
short          max_point_size;				    
short          look_ahead;
short          start_queue;
unsigned short local_queue[LOCAL_Q_SIZE];				
char           epSpool[SPOOL_SIZE];
char           epBuf[BAND_ACROSS];
LPSTR          compact_ptr;
LPSTR          buffer_ptr;
char           compactbuf[300];
char           epBmp[1]; /* size of bitmap will be determined at run time */
} DEVICE, far *LPDEVICE;


/*	We tag the DEVICE data structure with a field that only this
 *	driver knows about -- if this field is not what we expect then we
 *	got a bad pointer to lpDevice.
 */
#define BUG_PROTECTION "dcw"

far PASCAL  dmBitblt(LPDEVICE, short, short, BITMAP far *, short, short, short, short, long, long, long);
far PASCAL  dmColorInfo(LPDEVICE, long, long);
far PASCAL  dmEnumDFonts(LPDEVICE, long, long, long);
far PASCAL  dmEnumObj(LPDEVICE, short, long, long);
far PASCAL  dmOutput(LPDEVICE, short, short, LPPOINT, long, long, long, long );
far PASCAL  dmPixel(LPDEVICE, short, short, long,long);
far PASCAL  dmRealizeObject(LPDEVICE, short, LPSTR, LPSTR, LPSTR);
LONG far PASCAL  dmStrBlt(LPDEVICE, short, short, LPRECT, LPSTR, short, LPFONTINFO, LPDRAWMODE, LPTEXTXFORM);
far PASCAL  dmScanLR(LPDEVICE, short, short, long, short);
far PASCAL  dmTranspose(LPSTR, LPSTR, short);
