// HISTORY:
// 5/31/90:	PENALTY_PNF is broken into PENALTY_PITCH PENALTY_FAMILY
// 10/26/90:	Added TrueType stuff

typedef BYTE huge * LPDIBITS;

#define TT_ID_START	16384

#define abs(a)  ((a) > 0? (a): (-(a)))

//----------------------------------------------------------------------------//
// penalty values for font mapper
//----------------------------------------------------------------------------//

#define PENALTY_CHARSET 	0x80000000  // bit 31
#define PENALTY_PITCH		0x40000000  // bit 30
#define PENALTY_FAMILY		0x20000000  // bit 29
#define PENALTY_FACENAME	0x10000000  // bit 28
#define PENALTY_HEIGHT_TOO_TALL 0x08000000  // bit 27
#define PENALTY_HEIGHT_FACTOR	19	    // bit 10 - 26
#define PENALTY_WIDTH_FACTOR	11	    // bit 11 - 18
#define PENALTY_ITALIC		0x00000400  // bit 10
#define PENALTY_BOLDNESS	0x00000200  // bit  0


//----------------------------------------------------------------------------//
// tmToStruct types
//----------------------------------------------------------------------------//

#define TR_TEXTXFORM	    1	    // translate from tm to textxform structure
#define TR_LOGFONT	    2	    // translate from tm to logfont structure

//----------------------------------------------------------------------------//
//  Textout helper structures
//----------------------------------------------------------------------------//

typedef struct
    {
    short   fStyle;
    short   x;			// left side of the string (in master units)
    short   y;			// top of the string (in text res. units)
    short   xExt;		// x-extent of the string (in master units)
    short   yExt;		// y-extent of the string (in text units)
    short   sTextColor; 	// DC_TC_... index, range in [0..7].
    short   BreakLen;		// length of the break character
    short   iFont;		// font's index into PDEVICE's FONTMAP table
    short   sCTTid;		// resource id of the font's CTT.
    short   count;		// # of charaters in the string
    char    chStr[1];
    } TOSCRIPT, FAR * LPTOSCRIPT;

// fStyle bits:

#define TO_BOLD 	0x0001
#define TO_UNDERLINE	0x0002
#define TO_ITALIC	0x0004
#define TO_TT_UL	0x0008
//#define TO_PROPORTIONAL 0x0008      // if set TOSCRIPT is followed by
				    // count number of shorts representing
				    // the width of each character
#define TO_JUSTIFIED	0x0010	    // if set TOSCRIPT is followed by
				    // Count number of shorts representing
				    // the extra (or negative) width to add
				    // after each character
#define TO_JUSTANDUNDEL
#define TO_XM_CR	0x0020	    // Send CR first in XMoveTo
#define TO_BLACK	0x0040	    // Black text
#define TO_COLOR	0x0080	    // color text

#define TO_BKSP_OK	0x0100	    // OK to use backspace to overlay chars
#define TO_STRIKEOUT	0x0200	    // use printer's strike-out command
#define TO_TT_SO	0x0400	    // use truetype strike-out

// index for GetDriverInfo()

#define FNT_FONTID	1
#define FNT_YMOVED	2
#define FNT_YADJUST	3
#define FNT_FCAPS	4
#define FNT_TRANSTAB	5
#define FNT_SHIFT	6

//-----------------------------------------------------------------------------
//  prototypes, defines and typedefs for TrueType support
//-----------------------------------------------------------------------------


#define ISCHARDOWN(lpttfi,ch) (((lpttfi)->rgfGlyphDown[(ch)/16]) & (1 << ((ch)%16)))
#define SETCHARDOWN(lpttfi,ch) (((lpttfi)->rgfGlyphDown[(ch)/16]) |= (1 << ((ch)%16)))
#define CLRCHARDOWN(lpttfi,ch) (((lpttfi)->rgfGlyphDown[(ch)/16]) &= ~(1 << ((ch)%16)))

typedef struct _sizel
  {
    DWORD x;
    DWORD y;
  } SIZEL;

typedef struct _bitmapmetrics
  {
    SIZEL sizlExtent;
    POINTFX pfxOrigin;
    POINTFX pfxCharInc;
  } BITMAPMETRICS, FAR * LPBITMAPMETRICS;

typedef WORD FAR PASCAL EngineEnumerateFont(LPSTR, FARPROC, DWORD);
typedef WORD FAR PASCAL EngineDeleteFont(LPFONTINFO);
typedef WORD FAR PASCAL EngineRealizeFont(LPLOGFONT, LPTEXTXFORM, LPFONTINFO);
typedef WORD FAR PASCAL EngineGetCharWidth(LPFONTINFO,WORD,WORD,LPINT);
typedef WORD FAR PASCAL EngineSetFontContext(LPFONTINFO,WORD);
typedef DWORD FAR PASCAL EngineGetGlyphBmp(HDC, LPFONTINFO,WORD,WORD,LPSTR,
		    DWORD,LPBITMAPMETRICS);
typedef LONG FAR PASCAL EngineExtTextOut(HANDLE, LPBITMAP, short, short, LPRECT, LPSTR, short,
			    LPFONTINFO, LPDRAWMODE, LPTEXTXFORM, LPSHORT,
			    LPRECT, WORD);


typedef EngineEnumerateFont  FAR * LPENGINEENUMERATEFONT ;
typedef EngineDeleteFont     FAR * LPENGINEDELETEFONT	 ;
typedef EngineRealizeFont    FAR * LPENGINEREALIZEFONT	 ;
typedef EngineGetCharWidth   FAR * LPENGINEGETCHARWIDTH  ;
typedef EngineSetFontContext FAR * LPENGINESETFONTCONTEXT;
typedef EngineGetGlyphBmp    FAR * LPENGINEGETGLYPHBMP	 ;
typedef EngineExtTextOut     FAR * LPENGINEEXTTEXTOUT	 ;

// high byte of dfType defines

// cannot use 0x0100 or 0x0200 - reserved for display drivers
#define TYPE_DEVICE	    0x0400	// font is device realized
#define TYPE_TRUETYPE	    0x0800	// font is truetype


#define FD_QUERY_CHARIMAGE  1
#define FD_QUERY_OUTLINE    2

#define NCHARS	256

#define CWGLYPHFLAGS (NCHARS/(8*sizeof(WORD)))

// fType of TTFONTINFO
#define TT_HAVEWIDTHS	  0x0001      // width table has been generated

typedef struct _ttfontinfo
  {
    WORD fType;
    WORD rgwWidths[NCHARS];		    // the width must be first
    WORD rgfGlyphDown[CWGLYPHFLAGS];
  } TTFONTINFO, FAR * LPTTFONTINFO;


typedef struct _pclheader
{
  WORD    wHeaderSize;
  BYTE    bDummy1;
  BYTE    bFontType;
  WORD    wDummy2;
  WORD    wBaseLine;
  WORD    wCellWidth;
  WORD    wCellHeight;
  BYTE	  bOrientation;
  BYTE    bSpacing;
  WORD    wSymbolSet;
  WORD    wHMI;
  WORD    wHeight;
  WORD    wHeightX;
  BYTE    bWidthType;
  BYTE    bStyle;
  BYTE    bStrokeWeight;
  BYTE    bTypeFace;
  BYTE    bDummy3;
  BYTE    bSerifStyle;
  WORD    wDummy4;
  BYTE    bUnderlineDistance;
  BYTE    bUnderlineHeight;
  WORD    wTextHeight;
  WORD    wTextWidth;
  WORD    wFirstChar;
  WORD    wLastChar;
  BYTE    bPitchExtended;
  BYTE    bHeightExtended;
  WORD    wDummy7;
  WORD    wDummy8;
  WORD    wDummy9;
  char    cName [16];
} PCLHEADER;

typedef struct _charheader
{
  BYTE    bFormat;
  BYTE	  bContinuation;
  BYTE    bDescriptorSize;
  BYTE    bClass;
  BYTE    bOrientation;
  BYTE    bDummy1;
  WORD    wLeftOffset;
  WORD    wTopOffset;
  WORD    wWidth;
  WORD    wHeight;
  WORD    wDeltaX;
} CHARHEADER;

//-----------------------------------------------------------------------------
// additional bits for FONTINFO.dfType:
//-------------------------------------------------------------------------------
#define TYPE_SOFTFONT	0x1000

// download font block transfer unit
#define DL_BLOCK_SIZE	(CCHSPOOL * 2)


//-----------------------------------------------------------------------------
// FONTSUMHDR: header information for the font summary file.
//
//  Unidrv saves the whole FONTMAP array in the font summary file on
//  per mini driver, per model, per orientation basis. For example, HP
//  LaserJet is the first model (id = 1) in HPPCL mini driver. Then the
//  FS file for the portrait orientation is HPPCL.P01; and for landscape
//  is HPPCL.L00.   We assume that most users install only a couple of
//  printers.
//
//-----------------------------------------------------------------------------
typedef struct
    {
    // the following 2 WORD's are used to identify if a FS file format
    // is valid.
    WORD    wVersion;		// version # of the font summary format.
				// Remember to increment the version # when
				// FONTMAP or HEAP structure is changed.
    WORD    wHdrSize;		// size of this structure
    WORD    wDrvVers;		// mini driver version number.
    // the following information is used to identify if FS is valid for
    // a particular device mode setting.
    short   sModelID;		// id of printer with which this FS is assoc.
    short   orient;		// print orientation for this FS
    short   xdpi;		// font's digitalized resolution
    short   ydpi;
    short   sPortLen;		// length of the port name which is right
				// after FONTSUMHDR and before the string
				// string heap.
    short   sNumCarts;		// # of cartridges selected by the user
    short   rgFontCarts[MAXCART]; // the id for each selected cartridges.
				// for internal cartridges, this is the RC id;
				// for external cartridges, this is the
				// unique id assigned by the font installer.
    // NOTE: if there is any change to soft fonts or external cartridges,
    // the font installer will notify unidrv which in turn deletes the
    // corresponding font summary file.

    DWORD   dwSize;		// size of the font summary (FS) file
    WORD    wNumFonts;		// total # of fonts in this font summary
    DWORD   dwFontMem;		// # of bytes taken up by permanent soft fonts
    WORD    wNumPermFonts;	// # of permanent soft fonts.
    WORD    wStrHeapSize;	// sum of lengths of all strings saved out
    WORD    wCmdHeapSize;	// size of the command heap
    DWORD   dwFontMapOffset;	// offset to the first FONTMAP structure
				// (relative to FS file beginning).
    DWORD   dwCmdOffset;	// offset to the beginning of the command
				// heap (relative to FS file beginning).
    } FONTSUMHDR, FAR * LPFONTSUMHDR;


// 07/12/91 increment ver # due to expanding FONTMAP structure
#define FONT_SUM_VERSION    0x002

// difference ways of calling ConvertToGPCFontMetrics()
#define STYLE_FONTMAP	    1
#define STYLE_FONTINFO	    2

// the following structure is used only in SaveFontSum() for avoiding writing
// out repeated strings.
typedef struct {
    ATOM    aName;
    short   offset;
    } AOPAIR, FAR * LPAOPAIR;


#define DOWN_FONT_UNIT	  32

typedef struct {
    int     id; 	// soft font's download id
    DWORD   dwMem;	// printer memory used by this font so far
    int     iPage;	// page # on which this font is last used.
    ATOM    aTTFont;	// identification of a TT font by ATOM type.
    HANDLE  hTTFi;	// handle to TT font data
    LPTTFONTINFO   lpTTFi;     // long pointer to TT font data.
    } SFDL, FAR * LPSFDL;

typedef struct {
    short	nSize;
    LPWORD	lpInData;
    LPFONTINFO	lpFont;
    LPTEXTXFORM lpXForm;
    LPDRAWMODE	lpDrawMode;
    } EXTTEXTDATA, FAR * LPEXTTEXTDATA;
