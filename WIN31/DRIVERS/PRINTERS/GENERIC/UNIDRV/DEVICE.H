//------------------------------------------------------------------------------
// Filename:	device.h
//
// This file contains information to keep track of device context associated
// with each print job.
//
// History:
//  5/24/90 -	Added PF_XM_CR
//------------------------------------------------------------------------------

#include "cmdid.h"

#define CCHNAME 	32	    // length of port names.
#define CCHMAXCMDLEN	128	    // maximum comamnd length
#define CCHMAXBUF	128	    // size of local buffer
#define CCHSPOOL	512	    // size of spool buffer
#define CCHLOCALHEAP	2048	    // size of local heap for local memory
#define CCHPQHEAP	6144	    // size of heap for TOS priority queue
#define CCHHEAPGROW	512	    // increment amt for the local heap
#define CMAXPOINT	128	    // number of temp points for output.c
#define CPQENTRY	16	    // number of priority queue entries
#define CFONTENTRY	16	    // number of fonts to log
#define MAXBANDSIZE	0x8000
#define MINBANDSIZE	0x4000
#define XBUF		5	    // need memory 5 times string length to
				    // process a string in ExtTextOut

// dib signature
#define DIBSIGNATURE	0x4944
//#define BM_DEVICE	  0x1	      // our physical device
#define BM_DEVICE	0x8080

typedef short	    FAR *LPSHORT;

#define IsWhite(rgb)	    ((rgb & 0xffffff) == 0xffffff)
#define NotWhite(rgb)	    ((rgb & 0xffffff) != 0xffffff)

//------------------------------------------------------------------------------
// Declarations for OEM Brute Routines and TrueType functions
//------------------------------------------------------------------------------
#if 0
typedef FONTINFO    FAR *LPFONTINFO;
typedef DRAWMODE    FAR *LPDRAWMODE;
typedef TEXTXFORM   FAR *LPTEXTXFORM;
typedef TEXTMETRIC  FAR *LPTEXTMETRIC;
typedef LOGFONT     FAR *LPLOGFONT;
typedef LOGBRUSH    FAR *LPLOGBRUSH;
typedef BITMAP	    FAR *LPBITMAP;
typedef FARPROC     FAR *LPFARPROC;
typedef GDIINFO     FAR *LPGDIINFO;
typedef SCALABLEFONTINFO FAR * LPSCALABLEFONTINFO;
#endif

typedef short	(FAR PASCAL *LPFNGETRASTERIZERCAPS)(LPRASTERIZER_STATUS, int);
typedef short	(FAR PASCAL *LPDMBitBlt)(LPBITMAP, short, short, LPBITMAP, short, short,
			    short, short, long, long, LPDRAWMODE);
typedef short	(FAR PASCAL *LPDMPixel)(LPBITMAP, short, short, long, long);
typedef short	(FAR PASCAL *LPDMOutput)(LPBITMAP, short, short, LPPOINT, long, long,
			    LPDRAWMODE, LPRECT);
typedef long	(FAR PASCAL *LPDMStrBlt)(LPBITMAP, short, short, LPRECT, LPSTR, short,
			    LPFONTINFO, LPDRAWMODE, LPTEXTXFORM);
typedef short	(FAR PASCAL *LPDMScanLR)(LPBITMAP, short, short, long, short);
typedef short	(FAR PASCAL *LPDMEnumObj)(LPBITMAP, short, long, long);
typedef long	(FAR PASCAL *LPDMColorInfo)(LPBITMAP, long, long);
typedef short	(FAR PASCAL *LPDMRealizeObject)(LPBITMAP, short, LPSTR, LPSTR, LPTEXTXFORM);
typedef short	(FAR PASCAL *LPDMEnumDFonts)(LPBITMAP, LPSTR, FARPROC, long);
typedef short	(FAR PASCAL *LPDMEnable)(LPGDIINFO, short, LPSTR, LPSTR, LPDM);
typedef short	(FAR PASCAL *LPDMDisable)(LPBITMAP);
typedef long	(FAR PASCAL *LPDMExtTextOut)(LPBITMAP, short, short, LPRECT, LPSTR, short,
			    LPFONTINFO, LPDRAWMODE, LPTEXTXFORM, LPSHORT,
			    LPRECT, WORD);
typedef short	(FAR PASCAL *LPDMGetCharWidth)(LPBITMAP, LPSHORT, BYTE, BYTE, LPFONTINFO,
			    LPDRAWMODE, LPTEXTXFORM);
// this definition for StretchBlt is wrong...
typedef int (FAR PASCAL *LPDMStretchBlt)(LPBITMAP, WORD, WORD, WORD, WORD, WORD,
		WORD, WORD, WORD, WORD, LPSTR, LPBITMAPINFOHEADER,
		LPSTR, DWORD, LPSTR, LPDRAWMODE, LPRECT);

typedef short	(FAR PASCAL *LPDMDIBBits)(LPBITMAP, short, short, short, LPSTR,
			    LPBITMAPINFOHEADER, LPDRAWMODE, LPSTR);
typedef short	(FAR PASCAL *LPDMCreateDIBitmap)();
typedef int (FAR PASCAL *LPDMStretchDIB)(LPBITMAP, WORD, WORD, WORD, WORD, WORD,
		WORD, WORD, WORD, WORD, LPSTR, LPBITMAPINFOHEADER,
		LPSTR, DWORD, LPSTR, LPDRAWMODE, LPRECT);
typedef short	(FAR PASCAL *LPDMSetDIBToDev)(LPBITMAP, short, short, short, short, LPRECT,
			    LPDRAWMODE, LPSTR, LPBITMAPINFOHEADER, LPSTR);
typedef short	(FAR PASCAL *LPDMGetDIBCaps)(short);

typedef struct
    {
    LPDMBitBlt		lpBitBlt;
    LPDMColorInfo	lpColorInfo;
    FARPROC		lpControl;	    // dummy, place holder
    LPDMDisable 	lpDisable;
    LPDMEnable		lpEnable;
    LPDMEnumDFonts	lpEnumDFonts;
    LPDMEnumObj 	lpEnumObj;
    LPDMOutput		lpOutput;
    LPDMPixel		lpPixel;
    LPDMRealizeObject	lpRealizeObject;
    LPDMStrBlt		lpStrBlt;
    LPDMScanLR		lpScanLR;
    LPDMExtTextOut	lpExtTextOut;
    LPDMGetCharWidth	lpGetCharWidth;
    LPDMStretchBlt	lpStretchBlt;
    LPDMDIBBits 	lpDIBBits;
    LPDMStretchDIB	lpStretchDIB;
    LPDMSetDIBToDev	lpSetDIBToDev;
    }	FNBRUTE, FAR * LPFNBRUTE;


/*---------------- must be inserted into the LPDV cause you can't have
        forward reference to LPDV

typedef  short (FAR PASCAL *LPFNOEMGrxFilter)(LPDV, LPSTR, WORD);
typedef  short (FAR PASCAL *LPFNOEMBlockOut)(LPDV, short, short, LPSTR, short,
                short);
typedef  short (FAR PASCAL *LPFNOEMDump)(LPDV, LPPOINT, WORD);

typedef struct
{
    LPFNOEMGrxFilter		fnOEMGrxFilter;
    LPFNOEMBlockOut     	fnOEMBlockOut;
    LPFNOEMDump         	fnOEMDump;
}FNCALLBACK, FAR * LPFNCALLBACK;
------------------*/

//------------------------------------------------------------------------------
// Ordinal numbers for OEM and TRUETYPE ROUTINES
//------------------------------------------------------------------------------

#define ORDINAL_BITBLT		    1
#define ORDINAL_COLORINFO	    2
#define ORDINAL_CONTROL 	    3
#define ORDINAL_DISABLE 	    4
#define ORDINAL_ENABLE		    5
#define ORDINAL_ENUMDFONTS	    6
#define ORDINAL_ENUMOBJ 	    7
#define ORDINAL_OUTPUT		    8
#define ORDINAL_PIXEL		    9
#define ORDINAL_REALIZEOBJECT	    10
#define ORDINAL_STRBLT		    11
#define ORDINAL_SCANLR		    12
#define MAX_BRUTE		    12

//------------------------------------------------------------------------------
// PAPERFORMAT	contains size information in test units for the selected paper.
// 5/30/90 removed band information for PAPERFORMAT.
//------------------------------------------------------------------------------

typedef struct
    {
    POINT   ptPhys;	    // physical paper size (in text resolution units)
    POINT   ptRes;	    // printable area (in text resolution units)
			    // NOTE: any position within the printable area
			    // should be addressable AND upon which the printer
			    // should be able to place a dot.
    POINT   ptMargin;	    // top & left unprintable margin (in text units)
    POINT   ptPrintOrig;    // offset of the printable origin relative to
			    // cursor position (0,0) (in master units).
			    // NOTE: all coordinates from/to GDI
			    // are relative to the printable origin.
    short   sPaperSrcID;    // current paper bin
    } PAPERFORMAT, FAR * LPPF;


//------------------------------------------------------------------------------
// BANDINFO  contains band size information in device units for the selected paper.
// 5/30/90 created.
//------------------------------------------------------------------------------

typedef struct
    {
    short   sBandWidth;     // width of the band (in pixels)
    short   sBandHeight;    // number of scanlines (per color) in each band
    WORD    wBlockLen;	    // number of bytes in one sub-band
    short   sMaxBand;	    // total number of bands
    BOOL    bForceTextBand; // enforce a separate text band?
    }	BANDFORMAT, FAR * LPBF;

#define TT_FONT     0	    // true-type font
#define RES_FONT    1	    // internal font (part of mini driver resource)
#define CART_FONT   2	    // HP/PCL format external cartridge font
#define SOFT_FONT   3	    // HP/PCL format soft font

//
// FONTMAP struct: increment FONT_SUM_VERSION in "fonts.h" whenever modifying
// this structure.
typedef struct
    {
    int 	iFontType;	// type of this font (1, 2, or 3)
    short	rcID;		// resource ID of an internal font
    union
	{
	struct
	    {
	    ATOM    aPCMFileName;   // atomized cartridge file name
	    DWORD   dwPFMOffset;    // offset (from head) to the font's PFM
	    } CartFont;
	struct
	    {
	    ATOM    aPFMFileName;   // atomized font's PFM file name
	    ATOM    aDLFileName;    // atomized download file name of the font
	    WORD    idDown;	    // soft font download id #
	    WORD    wMem16;	    // required printer memory (in 16 bytes).
	    } SoftFont;
	} u;
    OCD 	oSelect;	// OCD to select/unselect this font
    OCD 	oUnSelect;
    ATOM	aFaceName;	// atomized font face name.
    short	sFontSize;	// size of font information structure
    TEXTMETRIC	tm;
    BYTE	bAddBold;	// must use a byte to make FONTMAP word-
				// aligned --- TEXTMETRIC length is ODD !!!
	// 'bAddBold' is used only by DeskJet algorithmic enboldening of
	// fonts. It stores how much to add to the width of each char in
	// the font, one of {0, 1, 2, 3}. It's initialized to zero.
    } FONTMAP, FAR * LPFONTMAP;


//------------------------------------------------------------------------------
// OUTPUTCTL is included in PDEVICE for controlling the state of the output
// device during banding
//------------------------------------------------------------------------------

typedef struct
    {
    HANDLE	hJob;		// spooling job handle
    short	status; 	// spooling job status
//  short	iJob;		// the nth job for this lpdv
    short	sBand;		// band count (current band #, start at 1)
				// if sBand = 0, return the coordinates of
				// the first band in the new page.
    short	iPage;		// page count (current page #, starting at 1)
    short	sBytesPerNPins; // number of bytes per row of rendering bitmap;
    short	sBytesPerPinPass;// number of bytes per row of printhead.

    POINT	ptOffset;	// offset of the current graphics band relative
				// to the printable origin (in graphics units).
    POINT	ptCursor;	// current cursor position (i.e. printer's CAP)
				// (in master units)

    BOOL    bOldPaintBrush,  //  this flag gets set if query dev capab
                            //  is called with SETDIBSCALING as the capab.
            graphicsMode,     //  the printer is in graphics mode.
            exitBeforeXmov,  //  set this flag in ldump if X or Y moves are
            exitBeforeYmov;  //  disabled in raster graphics mode


    short	sXerr;		// round off err for X
    short	sECtl;		// last command number sent
    short	sFont;		// last font selected
    short	sExtraBreakSize;// width of current space in master units
    short	sExtraCharSize; // extra pixel in master units
    short	sWeight;	// last weight chosen
    short	sText;		// last font selected
    short	sColor; 	// last color chosen
    short	sLineSpacing;	// last line spacing chosen

    BOOL	bTTBitmapForced;    // flag if all TT fonts are turned to
				    // bitmaps on this page.
    } OUTPUTCTL, FAR * LPCTL;

// keep track of fonts used on a page

typedef struct
    {
    WORD	iUsed;		    // # of fonts used on the current page
    WORD	sPrinterMax;	    // max # of fonts allowed per page
    short	sEntry; 	    // Number of entries we have allocated.
    HANDLE	hEntry; 	    // list of font id's used on current page
    LPSHORT	lpEntry;	    // GlobalLock(hFontsUsed);
    } FONTCOUNT, FAR * LPFONTCOUNT;

typedef struct
    {
    DWORD	dwPhysMem;	    // total amount of memory (in bytes)
				    // available on the printer (excluding
				    // that taken by permanent soft fonts).
    DWORD	dwFontMem;	    // memory used by soft fonts so far (bytes)
    DWORD	dwGrxMem;	    // memory used by graphics data (bytes)
				    // on this page (applicable only on page
				    // printers).
    // (dwFontMem + dwGrxMem) is the total amount of printer memory used.
#if  0
    short	sMemRatio;	    // percentage of memory use before reclaim
#else
    DWORD	dwMinMem;	    // threshold (bytes) for resetting printer
#endif
    HANDLE	hTTFontInfo;	    // FontInfo cache
    TEXTXFORM	txTTFont;	    // cache TextxForm of the tt font
    BYTE	bFillByte;	    // TEXTXFORM is NOT word-aligned!
    LPFONTINFO	lpTTFontInfo;	    // GlobalLock(lpdv->hTTFontInfo)
    short	idTTGen;	    // id generator
//  HANDLE	hTTFonts;	    // handle to get ttfontinfo from font face.
    short	cbBitmapFontDsc;    // download info
    short	cbBitmapCharDsc;    // download info
    // following fields are used for conventional soft fonts
    WORD	sMaxDownFonts;	    // max # of download fonts allowed per job
    short	sNumDownFonts;	    // # of slots used in hDownFontList
    short	sNumAlreadyDown;    // # of currently downloaded soft fonts
    HANDLE	hDownFontList;	    // list of DL id's of downloaded soft fonts
    LPSTR	lpDownFontList;     // lock down 'hDownFontList'.
    short	sMaxDLSlots;	    // max length of 'hDownFontList'
    }  DLCTL, FAR * LPDLCTL;		       // download control

// always do a full page page first to see what is in the page

#define FULL_PAGE_BAND	0


//------------------------------------------------------------------------------
// PQCTL is included in PDEVICE for controlling the state of the priority
// queue to implement textout
//------------------------------------------------------------------------------

typedef struct
    {
    HANDLE  hHeap;	      // memory handle to heap used by priority queue
    short   size;
    short   oHeap;
    } HEAP, FAR * LPHEAP;

typedef struct
    {
    short   iPage;
    WORD    fErrMode;
    }	PAGEERR, FAR * LPPAGEERR;

//------------------------------------------------------------------------------
// DEVICE DATA STRUCTURE - Device context structure for printer drivers.
//------------------------------------------------------------------------------

typedef struct pdev
    {
    short	iType;		    // type of device.
    short	oBruteHdr;	    // offset to get brute bitmap header
    HANDLE	hmd;		    // reserved for minidriver
    LPSTR	lpmd;		    // reserved for minidriver
    WORD	fMDGeneral;
				    // General printer capabilities from MODELDATA
    WORD	fPaperSrc;	    // Paper source flags from mini-driver
    DWORD	fMode;		    // Device context flags
    WORD	fErrMode;	    // error flags
    WORD	fText;		    // text capabilities
    WORD	fXMove; 	    // X move flags from CURSORMOVE
    WORD	fYMove; 	    // Y move flags from CURSORMOVE
    WORD	fRectFillGeneral;
				    // general flags from RECTFILL
    WORD	fColorFormat;	    // color flags DEVCOLOR:
				    // either fFormat from ColorPlane, or:
				    // ??? from ColorPixel (TBD).
    DWORD	dwPhysWhite;	    // Physical white color
    DWORD	dwPhysBlack;	    // Physical black color
    short	sMinXRight;	    // min master units to move left
    short	sMinXLeft;	    // min master units to move right
//  short	sMinXMoveUnits;     // min master units to activate X move cmd
    WORD	wDevPlanes;	    // # of planes in the device color model,
				    // assuming fMode.PF_COLOR_PLANE is set.
    WORD	wMinGray;	    // min gray level, if support area fill.
    WORD	wMaxGray;	    // max gray level, if support area fill.
    short	sCopies;	    // # of copies requested.
    short	sMaxCopies;	    // # of copies allowed.
    short	sDuplex;
    int 	nFonts; 	    // total # of fonts available
    WORD	orgwStartDocCmdOrder;
				    // a list of cmd id's specifying the order
    //short	  iTransTab;	      // Default translation table
    POINT	ptDefaultFont;	    // default font width & height.
    HANDLE	hFontMap;	    // memory handle to TEXTMETRIC font table
    HANDLE	hFontFace;	    // handle to list of unique font face names
    HANDLE	hResTabs;	    // resource handle to tables.
    LPDH	lpdh;		    // long pointer to the start of tables.
    HDC 	hDC;		    // handle to application DC
    HANDLE	hUnidrv;	    // module handle of the unidrv
    HANDLE	hMd;		    // module handle of the Mini Driver
    ATOM	aPort;		    // atomized port name
    ATOM	aDeviceName;	    // atomized device name

    PAPERFORMAT pfPaper;	    // paper format structure
    BANDFORMAT	bf;		    // band format
    BITMAP	bmHdr;		    // GDI bitmap header
    BITMAPINFOHEADER  dibInfo;	    // DIB info hearder
    OUTPUTCTL	ctl;		    // state of the printer
    FONTCOUNT	fc;		    // Count number of fonts used
    RECT	rcClipRgn;	    // only draw to this clipping rectangle
    RECT	rcGraphics;	    // graphics bounding rectangle
    RESOLUTION	Resolution;	    // resolution Data where 'sTextYOffset'
				    // has been scaled to the text units.

    FNBRUTE	fnBrute;	    // structure of brute functions



    struct     //  FNCALLBACK  points to callback functions 
    {
	short (FAR PASCAL *fnOEMDump)(struct pdev FAR *, LPPOINT, WORD);
	short (FAR PASCAL *fnOEMGrxFilter)(struct pdev FAR *, LPSTR, WORD);
        short (FAR PASCAL *fnOEMBlockOut)(struct pdev FAR *, short, short, 
                LPSTR, short, short);
    } fnCallback;


    // The following fields are used only for output.
    int 	iModel; 	    // index into the MODELDATA array.
    short	sLookAhead;	    // size of look-ahead region in text units
    WORD	oSpool; 	    // offset into the spool buffer
    OCD 	rgocdCmd[MAXCMD + MAXECMD];
				    // command table itself
    HEAP	hpTextOut;	    // TextOut descriptor storage
    HEAP	hpCmd;		    // Font slection command storage
    HANDLE	hText;		    // Temporary buffer for chPosition/download
				    // bitmap
    DWORD	cbText; 	    // size of Text buffer
    HANDLE	hYPQ;		    // handle to priority queue sorted by Y
    HANDLE	hXPQ;		    // handle to priority queue sorted by X
    HANDLE	hBitmap;	    // memory handle to banding bitmap
    HANDLE	hBuf;		    // memory handle to working buffer for dump()
    HANDLE	hTransBuf;	    // memory handle to working buffer for dump()
				    // for laser format landscape
    HANDLE	hBlackBuf;	    // memory handle to working black buffer for
				    // color dump
    HANDLE	hCompressBuf;	    // memory handle to working compression buffer
    short	sDefCTTid;	    // id of default CTT.
    HANDLE	hDefaultCTT;	    // handle to the default char transl. table
    short	sCTTid; 	    // resource id # of the current CTT.
    HANDLE	hCurrentCTT;	    // handle to the current CTT
    short	iBestFont;	    // index for best font
    DLCTL	dlctl;		    // download controls.
    char	chSpool[CCHSPOOL];
    } DEVICE, FAR * LPDV;

#define PD_MEMORY	0	    // iType - memory device

#define COLORPLANES 3
#define BLACKPLANE  1


// hRcHeap - resource heap area contains command descriptors from the heap in
// from the resource file of the mini driver
// pq.hPQHeap is a character heap used to spool text out strings

// flags for fMode
// --- lower word:
#define  PF_INFOCONTEXT     0x00000001 // this PDEVICE is only for INFO Context
#define  PF_DRAFT	    0x00000002 // this PDEVICE is only for draft mode output
#define  PF_ANYTEXT_BAND    0x00000004 // Any text in the current band
#define  PF_ANYGRX_BAND     0x00000008 // Any graphics in the current band

#define  PF_ANYGRX_PAGE     0x00000010 // Any graphics in the page (for optimization)
#define  PF_ENUM_GRAPHICS   0x00000020 // enumerate graphics in this band
#define  PF_ENUM_TEXT	    0x00000040 // enumerate text in this band
#define  PF_SEPARATE_TEXT   0x00000080 // require seperate text band (whole page)

#define  PF_LANDSCAPE	    0x00000100 // Landscape mode, default: portrait
#define  PF_DLTT	    0x00000200 // download truetype fonts
#define  PF_BMPTT	    0x00000400 // Put TrueType in bitmap as device fonts

#define  PF_MULTIPLEBANDS   0x00000800 // Force multiple bands.

#define  PF_BKSP_OK	    0x00001000 // OK to use backspace to overlay characters
#define  PF_RECT_FILL	    0x00002000 // can do rectangle area fill
#define  PF_SUPPORT_TIFF    0x00004000 // can do TIFF compression
#define  PF_DIB_BRUTE	    0x00008000 // Use DIB as internal format

// fMode --- high word:
#define PF_NO_X_MOVE_CMD    0x00010000	// printer has no X movement cmd
#define PF_NO_Y_MOVE_CMD    0x00020000	// printer has no Y movement cmd
#define PF_RESETDC	    0x00040000	// a reset lpdv
#define PF_RESETPAGE	    0x00080000	// reset fonts every page

#define PF_PCL4 	    0x00100000	// PCL 4 device .. more hacks for 3.0 comp
#define PF_MONODITHER	    0x00400000	// set if dwPhysBlack & dwPhysWhite are

//
// flags for fErrMode
//
#define ERR_OUT_OF_MEM	    0x0001	// out of printer memory
#define ERR_OVER_FONT_USE   0x0002	// exceed max # of fonts used on a page
#define ERR_NO_TRACKING     0x0004	// no tracking - low memory
#define ERR_OVER_JOB_LIMIT  0x0008	// exceed max # of font in a job

// Following 3 bits are exclusive
#define ERR_DUP 	    0x1000	// duplex failure
#define ERR_BMPTT	    0x2000	// 2nd attemp at replaying the page
#define ERR_RECOVERABLE     0x8000	// recoverable error

//
// flags for XMOVETO
//
#define XM_FINE 	0x01
#define XM_UPDATE	0x02	// update current x position only
#define XM_RELATIVE	0x04	// to be applied in conjunction with XM_UPDATE
				// relative update v.s. absolute
#define XM_GRAPHICS	0x08	// parameter x is in graphics unit, v.s. default
				// is in master units
#define XM_PHYSICAL	0x10	// the movement is given relative to the
				// physical 0 position.

// 5/24/90 - No longer used
// #define XM_CR	   0x04    // send a carraige return, but restore
				// the current x position back

// flags for YMOVETO

#define YM_UPDATE	0x02	// update current y position only
#define YM_RELATIVE	0x04	// to be applied in conjunction with YM_UPDATE
				// relative update y position
#define YM_GRAPHICS	0x08	// parameter y is in graphics units, v.s.
				// default is in text units.
#define YM_PHYSICAL	0x10	// the movement is relative to the
				// physical 0 position.

typedef struct
{
    short   param;
    short   max;
    short   rem;
}   DEVICECMD, FAR *LPDEVICECMD;

/*  For DRAWPATTERNRECT
 */
typedef struct {
    POINT ptPosition;
    POINT ptSize;
    WORD  wStyle;
    WORD  wPattern;
    } DRAWPATRECT;
typedef DRAWPATRECT FAR * LPDRAWPATRECT;
