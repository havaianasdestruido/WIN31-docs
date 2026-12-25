//-----------------------------------------------------------------------------
// Filename:    Minidriv.h
//
// This file contains definitions for tables contained in the resource file
// of the Mini Drivers.
// It should be shared by both the tool and the generic library.
//
// Updated:  2/20/90 ericbi
//                      Updated structs, Commands & Methods to current spec
// Created:  2/6 /90 lins
//-----------------------------------------------------------------------------


//-----------------------------------------------------------------------------
// HEADERENTRY, in the beginning of the Mini Driver, describes where the rest of
// the tables are, size, etc.
//-----------------------------------------------------------------------------

typedef struct
    {
    short   sOffset;     // offset from the beginning of this resource
                         // to obtain the tables
    short   sLength;     // length of each element in the table
    short   sCount;      // number of elements in the table.
    } HEADERENTRY;

//-----------------------------------------------------------------------------
// index into array of header entry in DATAHDR
//-----------------------------------------------------------------------------

#define HE_PRNDATA	0
#define HE_BANDDATA	1
#define HE_COMMAND	2
#define HE_METHOD	3
#define HE_PAPERSIZE	4
#define HE_PAPERHEIGHT	5
#define HE_PAPERSOURCE	6
#define HE_PAPERDEST	7
#define HE_TEXTQUAL	8
#define HE_VECTOR	9
#define HE_FONT 	10
#define HE_COLOR	11
#define MAXHE		12

typedef struct
    {
    short           sGenVersion;        // min generic library version needed
    short           sXMaster;           // Horizontal Master Units 
    short           sYMaster;           // Vertical Master Units
    HEADERENTRY     rghe[MAXHE];
    } DATAHDR, *PDH, far *LPDH;

//-----------------------------------------------------------------------------
// OCD are offsets into the heap to obtain a CD structure
//-----------------------------------------------------------------------------

typedef WORD OCD;
typedef DWORD LOCD;	    // double word offset to a CD
typedef WORD OOCD;	    // offset to table of OCD's.

//-----------------------------------------------------------------------------
// PRNDATA contains model dependent information.  There is one prndata for each
// model that is supported by the Mini Driver.
//-----------------------------------------------------------------------------

typedef struct            // size is 96 bytes
    {
    WORD    fGeneral;     // General printer capabilities
    WORD    fCurves;      // Curve Capabilities
    WORD    fLines;       // Line Capabilities
    WORD    fPolygonals;  // Polygonal Capabilities
    WORD    fText;        // Text Capabilities
    WORD    fClip;        // Clipping Capabilities
    WORD    fRaster;      // Raster Capabilities
    WORD    fLText;	  // Text Capabilities in landscape mode
    short   sXPrintOrig;  // Printable X origin relative to cursor origin.
    short   sYPrintOrig;  // Printable Y origin relative to cursor origin.
    short   sXLPrintOrig; // Printable X origin relative to cursor origin
                          // in landscape.
    short   sYLPrintOrig; // Printable Y origin relative to cursor origin
                          // in landscape.
    union
        {
        short   sPaperPathWidth;   // width of paper path for page printers
        short   sTopMargin;
	 short   sLeftMargin;	    // minimum left margin.
        } u1;
    union
        {
        short   sPaperPathLength;  // length of paper path for page printers
        short   sBottomMargin;
        short   sRightMargin;	    // minimum right margin
        } u2;
    short   sMaxWidth;      // Maximum printable width in master units
    short   sMaxLength;     // Maximum printable length in master units
    short   sMinWidth;      // Minimum printable width in master units
    short   sMinLength;     // Minimum printable length in master units
    short   sDefaultHeight; // Default height to use in RealizeFont
    short   sDefaultWidth;  // Width of the default font.  Used to move the cursor.
    short   iTransTab;      // Default translation table for all fonts
    short   iDefaultRes;    // Default resolution for this model.
    short   oiResFonts;     // --> list of Resident Fonts for this model
    short   oiResolution;   // --> list of resolutions supported by this model
    short   iCmdTab;        // Specifies which command tables to use
    short   iMethod;        // Specifies which method table to use
    short   oiPaperSize;    // --> list of Papersizes supported by this model
    short   oiPaperSource;  // --> list of Papersources supported by this model
    short   oiPaperDest;    // --> list of PaperDestinations supported by this model
    short   oiTextQuality;  // --> list of TextQualities supported by this model
    short   sColorInfo;     // Describes which ColorInfo to use for this model
			    // -1 if no color, 0 for 1st, etc.
    short   iIDS;           // String ID to describe this model name.
    long    lSoftFont;      // Reserved for soft fonts.
    long    lCart;          // Reserved for font cartridges.
    long    lReserve1;      // reserved
    long    lReserve2;      // reserved
    long    lReserve3;      // reserved
    long    lReserve4;      // reserved
    long    lReserve5;      // reserved
    long    lReserve6;      // reserved
    } PRNDATA, *PPRNDATA, FAR * LPPRNDATA;

//-----------------------------------------------------------------------------
// PrnData.fGeneral flag values
//-----------------------------------------------------------------------------

#define     PF_SERIAL	      0x0001	// must output text serially such
					// as dotmatrix printers
#define     PF_NO_HIGH_CHARS  0x0002
#define     PF_COPIES	      0x0008	// supports multiple copies
#define     PF_DUPLEX	      0x0010	// supports duplexing
#define     PF_NO_ADJACENT    0x0020	// old model, cannot print adjacent
					// pins
#define     PF_MARGINS	      0x0040	// allow users to specify min margins
#define     PF_ALIGN_BASELINE 0x0080	// text output are algned on the
					// baseline, not top of char

//-----------------------------------------------------------------------------
// BandData contains information needed to compose bitmap images on the printer.
// There is one BandData structure defined for each supported printer resolution.
// BandData array should be arranged from the highest resolution to the lowest
// resolution. It is also the order that will be displayed in the dialog box.
// This strucuture becomes part of the device context.
//-----------------------------------------------------------------------------

typedef struct             // size is 48 bytes
    {
    short   sXTextScale;   // relationship between master units and text
    short   sYTextScale;   // units.
    short   sXScaleFac;    // relationship between graphics and text
    short   sYScaleFac;    // scale factors. expressed in powers of 2.
    short   sNPins;        // Minimum height of the image to be rendered
                           // together.
    short   sPinsPerPass;  // Physical number of pins fired in one pass.
    WORD    fDump;         // Dump method flags. see the FN_DUMP section
    WORD    fBlockOut;     // Block out method flags, see FN_BLOCKOUT section.
    short   sTextYOffset;  // offset from top of graphics output that of text
                           // output
    WORD    fCursor;       // Cursor Positioning Flags
    short   sDitherBrush;  // brush type describing rastering process used
    short   sHatchBrush;   // number of optional hatch brush
    short   sGamma;        // Gamma correction factor to control overlapping
                           // pixels.
    OCD     ocdSendData;   // offset to the Command Descriptor to send bitmap
                           // graphics data
    OCD     ocdSelect;     // offset to the Command Descriptor to select this
                           // resolution
    short   sIDS;          // String ID to a formatted string for displaying
                           // this resolution;
    WORD    fCompress;     // Flags describing if compression (strip null data only)
                           // should occur
    short   sMinBlankSkip; // Min. # of bytes of null data that must occur before
                           // compression (strip null data only) will occur
    long    lReserve1;     // reserved
    long    lReserve2;     // reserved
    long    lReserve3;     // reserved
    } BANDDATA, *PBANDDATA, FAR * LPBANDDATA;

//-----------------------------------------------------------------------------
// BandData.fDump values
//-----------------------------------------------------------------------------

#define FNF_DM_RT		(0x0001 << 5)	// need to rotate in landscape
#define FNF_DM_GDI		(0x0002 << 5)	// GDI bitmap format
#define FNF_DM_BOUNDING_RECT	(0x0004 << 5)	// Optimize by bounding rect
#define FNF_DM_COLOR		(0x0008 << 5)	// Color support is available
						// for this resolution

//-----------------------------------------------------------------------------
// BandData.fBlockOut values
//-----------------------------------------------------------------------------

#define FNF_BO_4		(0x0001 << 5) // each pixel is expressed in 4 bytes
#define FNF_BO_UNIDIR		(0x0002 << 5) // send unidir
#define FNF_BO_NO_ADJACENT	(0x0004 << 5) // no adjacent pins can be fired
#define FNF_BO_GDI		(0x0008 << 5) // GDI format: 8 horizontal
					      // pixels in one byte
#define FNF_BO_CURSOR_READY	(0x0010 << 5) // after printing raster row,
					      // cursor is ready for next row

//-----------------------------------------------------------------------------
// BandData.fCursor values
//-----------------------------------------------------------------------------

#define FNF_CUR_X_POS_ADV       0x0001       // X position is advanced to end
                                             // of graphic data after rendering data
#define FNF_CUR_X_POS_ORG       0x0002       // X Position is at X start point
                                             // of graphic data after rendering data
#define FNF_CUR_X_POS_AT_0      0x0004       // X position at leftmost place
                                             // on page after rendering data
#define FNF_CUR_PAD_X_BLANKS    0x0008       // Graphic starts at left margin,
                                             // must pad left blank to position
#define FNF_CUR_Y_POS_AUTO      0x0010       // Y position automatically moves
                                             // to next Y row

//-----------------------------------------------------------------------------
// BandData.fCompress values
//-----------------------------------------------------------------------------

#define FNF_CMP_LEADING_BLNKS   0x0001       // Strip leading blanks if sMinBlankSkip
                                             // or more bytes of null data occur
#define FNF_CMP_TRAILING_BLNKS  0x0002       // Strip trailing blanks if sMinBlankSkip
                                             // or more bytes of null data occur
#define FNF_CMP_ENCLOSED_BLNKS  0x0004       // Strip enclosed blanks if sMinBlankSkip
                                             // or more bytes of null data occur

//-----------------------------------------------------------------------------
//  CD - Command Descriptor is used in many of the following structures to 
//  reference a particular set of printer command/escape codes
//  used to select paper sizes, graphics resolutions, character attributes, 
//  etc. It consists of a type and length byte followed by a variable length
//  string (of length = wLength), and if wType=1, is followed by a EXTCD struct.
//
//  A OCD *MUST* contain a valid reference to the data heap in all structures
//  except for CommandData, where certain commands may not be applicable for 
//  certain printers.  
//-----------------------------------------------------------------------------

typedef struct
    {
    WORD    wType;          // type of command
    WORD    wLength;        // length of the command
    char    rgchCmd[2];     // Actual Command String, variable length
    } CD, *PCD, FAR * LPCD;

// for cd.wtype field

#define CMD_WTYPE_EXTENDED  0x0001
#define CMD_WTYPE_SETMODE   0x0002
#define CMD_MARKER	    '%'

//-----------------------------------------------------------------------------
//  EXTCD - Extended portion of the  Command Descriptor.  This structure
//  follows rgchCmd[] if cd.wType is 1.
//-----------------------------------------------------------------------------

typedef struct
    {
    short   fMode;        // Modes, special command formats.
    short   sUnit;        // Units relative to master units (divide by)
    short   sUnitMult;    // Units to multiply master units by, 1 usually
    short   sUnitAdd;     // Units to add to parameter value, usually 0
    short   sMax;         // Maximum parameter allowed in command units.
    short   sMin;         // Minimum parameter allowed in command units.
    } EXTCD, *PEXTCD, FAR * LPEXTCD;

//-----------------------------------------------------------------------------
//  Command Index Values.  These are the indicies into command table.
//  Notice that there are some
//  gaps in the array for various commands, these are reserved for future use.
//-----------------------------------------------------------------------------

#define CMD_OFFSET_GENERAL                      CMD_BEGIN_DOC
#define CMD_BEGIN_DOC		 0
#define CMD_BEGIN_PAGE		 1
#define CMD_ENDDOC		 2
#define CMD_ENDPAGE		 3
#define CMD_ERR_RESET		 4

#define CMD_PORTRAIT		 5
#define CMD_LANDSCAPE		 6  /* landscape must be portrait + 1 */
#define CMD_COPY_NO		 7
#define CMD_UNI_DIR		 8
#define CMD_UNI_DIR_OFF                         9
#define CMD_DUPLEX_ON		 10
#define CMD_DUPLEX_OFF		 11
#define CMD_DUPLEX_VERT                         12
#define CMD_DUPLEX_HORZ                         13
#define CMD_OFFSET_GENERAL_END	 CMD_DUPLEX_HORZ

#define CMD_OFFSET_MOVEMENT	 CMD_ABS_X
#define CMD_ABS_X		 16
#define CMD_REL_XRIGHT		 17	// required function
#define CMD_REL_XLEFT		 18
#define CMD_ABS_Y		 20
#define CMD_REL_Y_DOWN		 21
#define CMD_REL_Y_UP		 22
#define CMD_XY_ABS		 23
#define CMD_CR			 24
#define CMD_LF			 25
#define CMD_SETLINESPACING	 26
#define CMD_FF			 27
#define CMD_OFFSET_MOVEMENT_END  CMD_SETLINESPACING

#define CMD_OFFSET_TEXT          CMD_UNDER_ON
#define CMD_UNDER_ON             32
#define CMD_UNDER_OFF            33
#define CMD_BOLD_ON              34
#define CMD_BOLD_OFF             35
#define CMD_ITALIC_ON            36
#define CMD_ITALIC_OFF           37
#define CMD_PITCH_RESET          38
#define CMD_SEL_FONT             39
#define CMD_PS_ON                40
#define CMD_PS_OFF               41
#define CMD_FONT_WIDE            42
#define CMD_FONT_HIGH            43
#define CMD_SOFT_NAME            44
#define CMD_SET_FNT_ID           45
#define CMD_CHAR_EXTRA           46
#define CMD_TEXT_COLOR           47
#define CMD_OFFSET_TEXT_END      CMD_TEXT_COLOR

#define CMD_OFFSET_GRAPHICS      CMD_START_GRAPH_MODE
#define CMD_ENTER_GRX            48
#define CMD_EXIT_GRX             49
#define CMD_DPR_SIZE             50
#define CMD_DPR_STYLE            51
#define CMD_DPR_PAT              52
#define CMD_GRX_COLOR            53
#define CMD_OFFSET_GRAPHICS_END  CMD_GRX_COLOR

//-------------------------------------------
// Note LAST_CMD_NUM is now 63, COMMAND table
// has 64 entries (0-> 63).  LAST_DEF_CMD is
// a ref to the last defined command.
//-------------------------------------------
#define LAST_CMD_NUM             63
#define LAST_DEF_CMD             CMD_OFFSET_GRAPHICS_END

//-----------------------------------------------------------------------------
// COMMAND is an array containing MAXCMD OCDs that reference various
// CDs in the data heap.  A OCD value of 0xFFFF indicates that no CD is present
// in the data heap for that particular command.
//-----------------------------------------------------------------------------

#define NOOCD	    -1		     // command does not exist

#define MAXCMD	    LAST_CMD_NUM + 1 // since CMD_* is zero based the
					    // the total number of CMD is
					    // the last one plus one
typedef OCD COMMAND;
typedef OCD FAR * LPCOMMAND;


//-----------------------------------------------------------------------------
//  FUNCTION:  Array of 16 bit values that describe who (the generic library
//  or mini driver), and how various functions are to be implemented.
//-----------------------------------------------------------------------------

typedef WORD FUNCTION;
typedef WORD * PFUNCTION;
typedef WORD FAR * LPFUNCTION;

//-----------------------------------------------------------------------------
// If the mini driver wants to export a routine to be called back by the
// generic library, it must set the highest bit in FUNCTION to 1 and use
// an ordinal number equal to FN_ORDINALOFFSET plus the FN number defined
// below
//-----------------------------------------------------------------------------

#define FN_MDCALLBACK	    0x8000  // callback to minidriver
#define FN_ORDINALOFFSET    256

//-----------------------------------------------------------------------------
//  FUNCTION Offset Values.  These are the indicies corresponding to
//  (which is descibed below) for each of the following functions.  
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// GDI Interface Routines
//-----------------------------------------------------------------------------

#define FN_BITBLT		0
#define FN_COLORINFO		1
#define FN_CONTROL		2
#define FN_DISABLE		3
#define FN_ENABLE		4
#define FN_ENUMDFONTS		5
#define FN_ENUMOBJ		6
#define FN_OUTPUT		7
#define FN_PIXEL		8
#define FN_REALIZEOBJECT	9
#define FN_STRBLT		10
#define FN_SCANLR		11
#define FN_DEVICEMODE		12
#define FN_EXTDEVICEMODE	13
#define FN_DEVICECAPABILITIES	14
#define FN_EXTTEXTOUT		15
#define FN_GETCHARWIDTH 	16

//-----------------------------------------------------------------------------
// Control Functions
//-----------------------------------------------------------------------------

#define FN_INITDOC		17
#define FN_INITPAGE		18
#define FN_ENDDOC		19
#define FN_ENDPAGE		20
#define FN_CHANNEL		21
#define FN_XMOVETO		22
#define FN_DELTAX		23
#define FN_YMOVETO		24
#define FN_XYMOVETO		25

// for FN_XMOVETO

#define FNF_XM_PP		(0x0001 << 5)
#define FNF_XM_CR		(0x0002 << 5)
#define FNF_XM_FAVOR_ABS	(0x0004 << 5)	// favor absolute x command
#define FNF_XM_REL_RIGHT	(0x0008 << 5)	// has relative x to the right
#define FNF_XM_REL_LEFT 	(0x0010 << 5)	// has realtive x to the left

// for FN_YMOVETO

#define FNF_YM_PP		0x0020
#define FNF_YM_CR		0x0040
#define FNF_YM_LINESPACING	0x0080

//-----------------------------------------------------------------------------
//  Initialization routines
//-----------------------------------------------------------------------------

#define FN_BUILDFONTTABLE	26
#define FN_ISFONTAVAILABLE	27
#define FN_GETPAPERFORMAT	28

//-----------------------------------------------------------------------------
// Text Functions
//-----------------------------------------------------------------------------

#define FN_CHSTRBLT		29
#define FN_CHSETUP		30
#define FN_CHAROUT		31
#define FN_SETSTYLE		32
#define FN_SETCHAREXTRA 	33
#define FN_TEXTXYADJUST 	34
#define FN_SELECTFONT		35
#define FN_CHLINEOUT		36
#define FN_SCALE		37
#define FN_SCALEWIDTHS		38
#define FN_DOWNLOADFONT 	39

// FN_SETSTYLE

#define FNF_SS_FORMAT		0x0020

// FN_TEXTXYADJUST

#define FNF_TA_ASCENT		0x0020
#define FNF_TA_DESCENT		0x0040

//-----------------------------------------------------------------------------
// Graphics Functions
//-----------------------------------------------------------------------------

#define FN_SETCOLOR		40
#define FN_RESERVED		41
#define LAST_FN_NUM		FN_RESERVED

// for FN_SETCOLOR

#define FNF_SC_CR		0x0020	    // send CR first

#define MAXFUNCTION	LAST_FN_NUM

//-----------------------------------------------------------------------------
// PAPERSIZE contains physical paper sizes and unprintable margins
//-----------------------------------------------------------------------------

typedef struct
    {
    short   sPaperSizeID;   // If sPaperSizeID is < 256 then it's predefined.
                            // If it's = 256, allow user defined sizes.
                            // If it's >= 257, it's driver-defined & is the 
                            // string ID to name this driver-defined PAPERSIZE
    short   fGeneral;       // General flag to describe info about this size
    short   sXSize;         // X dimension in master units.
    short   sYSize;         // Y dimension in master units.
    OCD     ocdSelect;	    // Command Descriptor to select this Paper Size.
//  short   sParameter;     // Parameter to select this paper size.
    RECT    rcMargins;	    // Specifies the left, top, right, bottom margins
                            // in master units.
    } PAPERSIZE, * PPAPERSIZE, FAR * LPPAPERSIZE;

// Some flags for fMargin

#define PS_CENTER           0x0001 // center the printable area along the paper path
#define PS_NOAUTO           0x0002 // this size not available for DMBIN_AUTO
                                   // PAPERSOURCE


//-----------------------------------------------------------------------------
// PAPERSOURCEINFO contains information needed to select a feed methods and
// the margin that might be introduced by the feed method.
//-----------------------------------------------------------------------------

typedef struct
    {
    short   sPaperSourceID; // If sPaperSourceID <= 256 then it's predefined
                            // by genlib, otherwise, it is the string ID.
    short   sTopMargin;     // Top margin introduced by the feed method.
    short   sBottomMargin;  // Bottom margin introduced by the feed method.
    OCD     ocdSelect;	    // Command Descriptor to select this Paper source.
//  short   sParameter;     // Parameter to select this paper source.
    } PAPERSOURCE, * PPAPERSOURCE, FAR * LPPAPERSOURCE;


//-----------------------------------------------------------------------------
// IDTOOCD maps an id number to the command descriptor to select the feature
// corresponding to the ID.  This is used for both PaperDestData and for
// TextData.
//-----------------------------------------------------------------------------

typedef struct
    {
    short   sID;            // if sID <= 256 it is predefine else it is
                            // driver-defined and the number is the string ID.
    OCD     ocdSelect;	    // Pointer to Command descriptor to select
//  short   sParameter;     // Parameter to select this paper source/destination.
    } IDTOOCD, * PIDTOOCD, FAR * LPIDTOOCD;


//-----------------------------------------------------------------------------
// COLORINFO is the physical color info which describes the device color
// capabilities and how to compose colors based on available device colors.
//-----------------------------------------------------------------------------

typedef struct
    {
    BYTE    bFormat;
    BYTE    bMaxDevColors;
    WORD    owSelect;	// offset to array of WORDs that serve as 
                               // parameters for CMD_GRX_COLOR 
				// # in array = bMaxDevColors
    WORD    oMapping;		// offset to mapping table (array of 16 ushorts)
				// format of array described below.
    } COLORINFO, * PCOLORINFO, FAR * LPCOLORINFO;

#define DEVCLR_FIRST      DEVCLR_STD_1BIT
#define DEVCLR_STD_1BIT   0
#define DEVCLR_STD_4BIT   1
#define DEVCLR_STD_24BIT  2
#define DEVCLR_SPE_CMYK   3
#define DEVCLR_LAST       DEVCLR_SPE_CMYK

//-----------------------------------------------------------------------------
//  bFormat:	DEVCLR_STD_1BIT:  monochrome
//		DEVCLR_STD_4BIT:  16 colors
//		DEVCLR_STD_24BIT: 24 bit colors
//		DEVCLR_SPE_CMYK:  special CMYK format for dotmatrix printers
//
//  bMaxDevColors:   Number of device colors.
//		1 Bit:	value is equal to 1.
//		4 Bit:	number of device base colors available.  ex: 4 for CMYK
//		24 Bit: Not supported, set to 0.
//
//  owSelect: offset to table of WORD's that will serve a parameters
//            used by CMD_GRX_COLOR to select each color.
//		The number of entries in this table is 'bMaxDevColors'.
//
//  oMapping:	offset to table of ushorts for color mapping:
//
//		The array has the following format:
//
//				   KCMY     <- device colors
//		0	000000000000000     Background (white)
//		1	000000000000110     Blue
//		2	000000000000011     Red
//		0	000000000000010     Magenta
//		0	000000000000101     Green
//		0	000000000000100     Cyan
//		0	000000000000001     Yellow
//		0	000000000001000     Foreground (black)
//		0	000000000000000     Dark grey
//		0	000000000000000     Dark Blue
//		0	000000000000000     Dark Red
//		0	000000000000000     Dark Magenta
//		0	000000000000000     Dark Green
//		0	000000000000000     Dark Cyan
//		0	000000000000000     Dark Yellow
//		0	000000000000000     Pale grey
//
//		each ushort represent one standard indexed color, and each bit
//		within USHORT represent one unique device base color for a
//		total of 16 device base colors.
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// resource types used in Minidriv.rc file
//-----------------------------------------------------------------------------

// these values have to be greater than 256

#define RC_TABLES      257
#define RC_RESFONT     258
#define RC_TRANSTAB    259
#define RC_HEAP        260

//
// new device mode fields (saved in DRIVEREXTRA):
//
#define DM_DEFAULTDEST	    0x0002000L
#define DM_TEXTQUALITY	    0x0004000L
#define DM_MARGINS	    0x0008000L
#define DM_USERSIZE	    0x0010000L
#define DM_LEFTMARGIN	    0x0020000L
#define DM_RIGHTMARGIN	    0x0040000L
#define DM_TOPMARGIN	    0x0080000L
#define DM_BOTTOMMARGIN     0x0100000L

#define MAX_DM_ENTRIES	    18

// for now, there is no pre-defined paper destination.
#define DMDEST_USER	    256 // lower bound for user-defined dest id

//
// pre-defined text quality
//
#define DMTEXT_FIRST               DMTEXT_LQ
#define DMTEXT_LQ	    1
#define DMTEXT_NLQ	    2
#define DMTEXT_MEMO	    3
#define DMTEXT_DRAFT	    4
#define DMTEXT_TEXT	    5
#define DMTEXT_LAST                DMTEXT_TEXT

#define DMTEXT_USER	    256 // lower bound for user-defined text quality id

#define DMUNIT_MASTER		0   // printer's master units, invisible
				    // to users.
// user's paper size measure unit: 0.1 mm, 0.01 inch.
#define DMUNIT_FIRST		DMUNIT_TENTHMM
#define DMUNIT_TENTHMM		1
#define DMUNIT_HUNDREDTHINCH	2
#define DMUNIT_LAST		DMUNIT_HUNDREDTHINCH

#define NOT_USED    -1		    // the value should not be used.
