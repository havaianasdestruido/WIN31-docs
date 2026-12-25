typedef struct
    {
    short   sOffset;     // offset from the beginning of this resource
                         // to obtain the tables
    short   sLength;     // length of each element in the table
    short   sCount;      // number of elements in the table.
    } oldHEADERENTRY;

#define oldHE_PRNDATA	0
#define oldHE_BANDDATA	1
#define oldHE_COMMAND	2
#define oldHE_METHOD	3
#define oldHE_PAPERSIZE	4
#define oldHE_PAPERHEIGHT	5
#define oldHE_PAPERSOURCE	6
#define oldHE_PAPERDEST	7
#define oldHE_TEXTQUAL	8
#define oldHE_VECTOR	9
#define oldHE_FONT 	10
#define oldHE_COLOR	11
#define oldMAXHE		12

typedef struct
    {
    short           sGenVersion;        // min generic library version needed
    short           sXMaster;           // Horizontal Master Units 
    short           sYMaster;           // Vertical Master Units
    oldHEADERENTRY     rghe[oldMAXHE];
    } oldDATAHDR;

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
    } oldPRNDATA;

#define oldFNF_BO_CURSOR_READY	(0x0010 << 5) // after printing raster row,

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
    } oldBANDDATA;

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
    } oldPAPERSIZE;

#define oldPS_NOAUTO           0x0002 // this size not available for DMBIN_AUTO

typedef struct
    {
    short   sPaperSourceID; // If sPaperSourceID <= 256 then it's predefined
                            // by genlib, otherwise, it is the string ID.
    short   sTopMargin;     // Top margin introduced by the feed method.
    short   sBottomMargin;  // Bottom margin introduced by the feed method.
    OCD     ocdSelect;	    // Command Descriptor to select this Paper source.
//  short   sParameter;     // Parameter to select this paper source.
    } oldPAPERSOURCE;


#define oldFNF_BO_CURSOR_READY	(0x0010 << 5) // after printing raster row,

typedef struct
    {
    short   sID;            // if sID <= 256 it is predefine else it is
                            // driver-defined and the number is the string ID.
    OCD     ocdSelect;	    // Pointer to Command descriptor to select
//  short   sParameter;     // Parameter to select this paper source/destination.
    } oldIDTOOCD;

#define oldCMD_BEGIN_DOC		 0
#define oldCMD_BEGIN_PAGE		 1
#define oldCMD_ENDDOC		 2
#define oldCMD_ENDPAGE		 3
#define oldCMD_ERR_RESET		 4

#define oldCMD_PORTRAIT		 5
#define oldCMD_LANDSCAPE		 6  /* landscape must be portrait + 1 */
#define oldCMD_COPY_NO		 7
#define oldCMD_UNI_DIR		 8
#define oldCMD_UNI_DIR_OFF                         9
#define oldCMD_DUPLEX_ON		 10
#define oldCMD_DUPLEX_OFF		 11
#define oldCMD_DUPLEX_VERT                         12
#define oldCMD_DUPLEX_HORZ                         13

#define oldCMD_ABS_X		 16
#define oldCMD_REL_XRIGHT		 17	// required function
#define oldCMD_REL_XLEFT		 18
#define oldCMD_ABS_Y		 20
#define oldCMD_REL_Y_DOWN		 21
#define oldCMD_REL_Y_UP		 22
#define oldCMD_XY_ABS		 23
#define oldCMD_CR			 24
#define oldCMD_LF			 25
#define oldCMD_SETLINESPACING	 26
#define oldCMD_FF			 27

#define oldCMD_UNDER_ON             32
#define oldCMD_UNDER_OFF            33
#define oldCMD_BOLD_ON              34
#define oldCMD_BOLD_OFF             35
#define oldCMD_ITALIC_ON            36
#define oldCMD_ITALIC_OFF           37
#define oldCMD_PITCH_RESET          38
#define oldCMD_SEL_FONT             39
#define oldCMD_PS_ON                40
#define oldCMD_PS_OFF               41
#define oldCMD_FONT_WIDE            42
#define oldCMD_FONT_HIGH            43
#define oldCMD_SOFT_NAME            44
#define oldCMD_SET_FNT_ID           45
#define oldCMD_CHAR_EXTRA           46
#define oldCMD_TEXT_COLOR           47

#define oldCMD_ENTER_GRX            48
#define oldCMD_EXIT_GRX             49
#define oldCMD_DPR_SIZE             50
#define oldCMD_DPR_STYLE            51
#define oldCMD_DPR_PAT              52
#define oldCMD_GRX_COLOR            53


#define oldFN_BITBLT		0
#define oldFN_COLORINFO		1
#define oldFN_CONTROL		2
#define oldFN_DISABLE		3
#define oldFN_ENABLE		4
#define oldFN_ENUMDFONTS		5
#define oldFN_ENUMOBJ		6
#define oldFN_OUTPUT		7
#define oldFN_PIXEL		8
#define oldFN_REALIZEOBJECT	9
#define oldFN_STRBLT		10
#define oldFN_SCANLR		11
#define oldFN_DEVICEMODE		12
#define oldFN_EXTDEVICEMODE	13
#define oldFN_DEVICECAPABILITIES	14
#define oldFN_EXTTEXTOUT		15
#define oldFN_GETCHARWIDTH 	16

//-----------------------------------------------------------------------------
// Control Functions
//-----------------------------------------------------------------------------

#define oldFN_INITDOC		17
#define oldFN_INITPAGE		18
#define oldFN_ENDDOC		19
#define oldFN_ENDPAGE		20
#define oldFN_CHANNEL		21
#define oldFN_XMOVETO		22
#define oldFN_DELTAX		23
#define oldFN_YMOVETO		24
#define oldFN_XYMOVETO		25

#define oldFNF_DM_RT		(0x0001 << 5)	// need to rotate in landscape
// for FN_XMOVETO

#define oldFNF_XM_PP		(0x0001 << 5)
#define oldFNF_XM_CR		(0x0002 << 5)
#define oldFNF_XM_FAVOR_ABS	(0x0004 << 5)	// favor absolute x command
#define oldFNF_XM_REL_RIGHT	(0x0008 << 5)	// has relative x to the right
#define oldFNF_XM_REL_LEFT 	(0x0010 << 5)	// has realtive x to the left

// for FN_YMOVETO

#define oldFNF_YM_PP		0x0020
#define oldFNF_YM_CR		0x0040
#define oldFNF_YM_LINESPACING	0x0080

//-----------------------------------------------------------------------------
//  Initialization routines
//-----------------------------------------------------------------------------

#define oldFN_BUILDFONTTABLE	26
#define oldFN_ISFONTAVAILABLE	27
#define oldFN_GETPAPERFORMAT	28

//-----------------------------------------------------------------------------
// Text Functions
//-----------------------------------------------------------------------------

#define oldFN_CHSTRBLT		29
#define oldFN_CHSETUP		30
#define oldFN_CHAROUT		31
#define oldFN_SETSTYLE		32
#define oldFN_SETCHAREXTRA 	33
#define oldFN_TEXTXYADJUST 	34
#define oldFN_SELECTFONT		35
#define oldFN_CHLINEOUT		36
#define oldFN_SCALE		37
#define oldFN_SCALEWIDTHS		38
#define oldFN_DOWNLOADFONT 	39

// FN_SETSTYLE

#define oldFNF_SS_FORMAT		0x0020

// FN_TEXTXYADJUST

#define oldFNF_TA_ASCENT		0x0020
#define oldFNF_TA_DESCENT		0x0040

//-----------------------------------------------------------------------------
// Graphics Functions
//-----------------------------------------------------------------------------

#define oldFN_SETCOLOR		40
#define oldFN_RESERVED		41

typedef struct
    {
    BYTE    bFormat;
    BYTE    bMaxDevColors;
    WORD    owSelect;	// offset to array of WORDs that serve as 
                               // parameters for CMD_GRX_COLOR 
				// # in array = bMaxDevColors
    WORD    oMapping;		// offset to mapping table (array of 16 ushorts)
				// format of array described below.
    } oldCOLORINFO;

