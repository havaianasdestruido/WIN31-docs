#include "generic.h"
#include "half.h"
#include "unihelp.h"

#define dummy	0

// initialize local heap only once
short	bLocalInit = 0;

// Global data.  This is the basic GDIINFO for all the printers.

// The basic GdiInfo structure for all Type I printer.	The dummy fields will
// be filled in at run time in enable.c

GDIINFO gBaseInfo =
        {
	0x30a,				    // 3.10 version
	DT_RASPRINTER,			    // Device classification
	dummy,dummy,			    // Size in millimeter
	dummy,dummy,			    // Size in pixels
	1,				    // bits per pixel
	1,				    // number of planes
	17,				    // number of brushes
	8,				    // number of pens
	0,				    // future use
	4,				    // number of fonts
	2,				    // number of colors
	0,				    // device size
	CC_NONE,			    // curve capabilities
	LC_NONE,			    // line capabilities
	PC_NONE,			    // polygonal capabilities
	TC_OP_CHARACTER,		    // text capabilities
	CP_NONE,			    // clipping capabilties
	RC_BITBLT | RC_BANDING		    // raster caps
	| RC_GDI20_OUTPUT
	| RC_DI_BITMAP
	| RC_DIBTODEV
	| RC_STRETCHDIB
	,
	dummy,dummy,dummy,dummy,	    // aspect x, y, xy, style
	254,  254,  dummy,dummy,	    // Metric Low
	2540, 2540, dummy,dummy,	    // Metric High
	100,  100,  dummy,dummy,	    // English Low
	1000, 1000, dummy,dummy,	    // English High
	1440, 1440, dummy,dummy,	    // Twips
	dummy,dummy,			    // Logical pixels x, y
	DC_SPDevice,			    // one copy per instance of DC.
	0,0,0,0,0			    // 5 reserved fields for future use.
	};

char   grgHexDigits[16] = {'0', '1', '2', '3', '4', '5', '6', '7',
			   '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'};

char rgchModuleName[]	= "UNIDRV";
char rgchColorLib[]	= "DMCOLOR.DLL";
char	rgchMonoLib[]	= "DMMONO.DLL";
char rgchDisplay[]	= "DISPLAY";
char rgchGdi[]		= "GDI";
char rgchUnihelpFileName[] = "unidrv.hlp";
char szForceTextBand[] = "ForceTextBand";   // win.ini switch. 1 = yes. Def: 0
char szMinMemory[] = "MinMemory";   // win.ini switch, sepcifying the minimum
     // amount of printer memory that must be available at the beginning
     // of a page before triggering printer reset and memory reclamation.
char szResetPrinter[] = "ResetPrinter"; // 2: never reset unless out of mem
					// 1: reset every page;
					// 0: default resetting behavior

#if 0
char rgchEngEnum[]	= "EngineEnumerateFont";
char rgchEngDel[]	= "EngineDeleteFont";
char rgchEngRealize[]	= "EngineRealizeFont";
char rgchEngGetChar[]	= "EngineGetCharWidth";
char rgchEngSetFont[]	= "EngineSetFontContext";
char rgchEngGetGphyh[]	= "EngineGetGlyphBmp";
#endif

// This is global because there can be only one set of tt routines.
// If the selection is per device then we would put this in lpdv
LPENGINEENUMERATEFONT	lpEngEnumerateFont;
LPENGINEDELETEFONT	lpEngDeleteFont;
LPENGINEREALIZEFONT	lpEngRealizeFont;
LPENGINEGETCHARWIDTH	lpEngGetCharWidth;
LPENGINESETFONTCONTEXT	lpEngSetFontContext;
LPENGINEGETGLYPHBMP	lpEngGetGlyphBmp;
LPENGINEEXTTEXTOUT	lpEngExtTextOut;

// Unidrv constant map:
// typedef struct {
//     int nCrossIndex;        // index to gDMFields & gProfileEntries arrays
//     int nMDtype;	       // 1: belong to rgoi[];	0: belong to rgi[]
//     int nIndex;	       // MD_OI_... or MD_I_... index depend on nMDtype
//     int nUserLimit;	       // limit above which user-defined id's apply.
//     short   sIDSoffset;     // offset of IDS_... id's for pre-defined strings
//     } DLGDATA;
//
DLGDATA gConstMap[MAXHE] = {
    //	HE_MODELDATA,
    {NOT_USED,	NOT_USED,   NOT_USED,	NOT_USED,   NOT_USED},

    //	HE_RESOLUTION,
    {PRINTQUALITY, 1,  MD_OI_RESOLUTION,   NOT_USED,   NOT_USED},

    //	HE_PAPERSIZE,
    {PAPERSIZE, 1,  MD_OI_PAPERSIZE,	DMPAPER_USER + 1, IDS_PAPERSIZE_OFFSET},

    //	HE_PAPERQUALITY,
    {PAPERQUALITY, 1, MD_OI_PAPERQUALITY, DMPAPERQUAL_USER + 1, IDS_PAPERQUAL_OFFSET},

    //	HE_PAPERSOURCE,
    {DEFAULTSOURCE, 1,	MD_OI_PAPERSOURCE,  DMBIN_USER, IDS_PAPERSOURCE_OFFSET},

    //	HE_PAPERDEST,
    {PAPERDEST, 1, MD_OI_PAPERDEST,    DMDEST_USER, IDS_PAPERDEST_OFFSET},

    //	HE_TEXTQUAL,
    {TEXTQUALITY, 1,  MD_OI_TEXTQUAL, DMTEXT_USER, IDS_TEXTQUALITY_OFFSET},

    //	HE_COMPRESSION,
    {NOT_USED,	NOT_USED,   NOT_USED, NOT_USED, NOT_USED},

    //	HE_FONTCART,
    {NOT_USED,	NOT_USED,   NOT_USED, NOT_USED, NOT_USED},

    //	HE_PAGECONTROL,
    {NOT_USED,	0,  MD_I_PAGECONTROL,	NOT_USED,   NOT_USED},

    //	HE_CURSORMOVE,
    {NOT_USED,	0,  MD_I_CURSORMOVE,	NOT_USED,   NOT_USED},

    //	HE_FONTSIM,
    {NOT_USED,	0,  MD_I_FONTSIM,	NOT_USED,   NOT_USED},

    //	HE_COLOR,
    {COLOR,	    1,	MD_OI_COLOR,	    NOT_USED,	NOT_USED},

    //	HE_RECTFILL,
    {NOT_USED,	0,  MD_I_RECTFILL,	NOT_USED, NOT_USED},

    //	HE_DOWNLOADINFO,
    {NOT_USED,	0,  MD_I_DOWNLOADINFO,	NOT_USED, NOT_USED},

    //	HE_RESERVED1,
    {NOT_USED,	NOT_USED,   NOT_USED,	NOT_USED, NOT_USED}
    };

// 'gDMFields' and 'gProfileEntries' are defined based on the order of fields
// in DEVMODE.
//
DWORD gDMFields[MAX_DM_ENTRIES] = {
    DM_ORIENTATION,	    // 0
    DM_PAPERSIZE,	    // 1
    DM_PAPERLENGTH,	    // 2
    DM_PAPERWIDTH,	    // 3
    DM_SCALE,		    // 4
    DM_COPIES,		    // 5
    DM_DEFAULTSOURCE,	    // 6
    DM_PRINTQUALITY,	    // 7
    DM_COLOR,		    // 8
    DM_DUPLEX,		    // 9
    DM_YRESOLUTION,	    // 10
    DM_TTOPTION,	    // 11
    };

char gProfileEntries[MAX_DM_ENTRIES + 3][25] = {
    "Orientation",		// DM_ORIENTATION
    "Paper Size",		// DM_PAPERSIZE
    "Paper Length",		// DM_PAPERLENGTH,
    "Paper Width",		// DM_PAPERWIDTH,
    "Scale",			// DM_SCALE,
    "Copies",			// DM_COPIES,
    "Default Source",		// DM_DEFAULTSOURCE
    "Print Quality",		// DM_PRINTQUALITY,
    "Color",			// DM_COLOR,
    "Duplex",			// DM_DUPLEX,
    "Y Resolution",		// DM_YRESOLUTION,
    "TrueType Option",		// DM_TTOPTION,
    "Default Destination",
    "Text Quality",
    "Paper Quality"
    };

//  Halftone bitmap

BITMAP gbmPattern =
    {
    0,				// bmType
    BRUSH_XSIZE,		// bmWidth
    BRUSH_YSIZE,		// bmHeight
    2,				// bmWidthBytes
    1,				// bmPlanes
    1,				// bmBitsPixel
    0,				// bmBits
    16				// bmWidthPlanes
    };

BYTE bit_mask[] = {0, 0x80, 0xc0, 0xe0, 0xf0, 0xf8, 0xfc, 0xfe};

//  Halftone pattern

BYTE bit_index[] = {0x7F, 0xBF, 0xDF, 0xEF, 0xF7, 0xFB, 0xFD, 0xFE};


#if 1	// 64 levels

#define S(x)	(BYTE)((x-1) * 4)

BYTE gCoarse8x8[DX_CLUSTER * DY_CLUSTER] = {
	S(27),	S(23),	S(25),	S(31),	S(38),	S(42),	S(40),	S(34),
	S(9),	S(7),	S(5),	S(19),	S(56),	S(58),	S(60),	S(46),
	S(11),	S(1)+1, S(3),	S(21),	S(54),	S(64),	S(62),	S(44),
	S(17),	S(13),	S(15),	S(29),	S(48),	S(52),	S(50),	S(36),
	S(37),	S(41),	S(39),	S(33),	S(28),	S(24),	S(26),	S(32),
	S(55),	S(57),	S(59),	S(45),	S(10),	S(8),	S(6),	S(20),
	S(53),	S(63),	S(61),	S(43),	S(12),	S(2),	S(4),	S(22),
	S(47),	S(51),	S(49),	S(35),	S(18),	S(14),	S(16),	S(30)
};

#else
// 32 levels
#define S(x)	(BYTE)((x * 255) / 32)

BYTE gCoarse8x8[DX_CLUSTER * DY_CLUSTER] = {
	S(14),	S(12),	S(13),	S(16),	S(19),	S(21),	S(20),	S(17),
	S(5),	S(4),	S(3),	S(10),	S(28),	S(29),	S(30),	S(23),
	S(6),	S(1),	S(2),	S(11),	S(27),	S(32),	S(31),	S(22),
	S(9),	S(7),	S(8),	S(15),	S(24),	S(26),	S(25),	S(18),
	S(19),	S(21),	S(20),	S(17),  S(14),	S(12),	S(13),	S(16),	
	S(28),	S(29),	S(30),	S(23),  S(5),	S(4),	S(3),	S(10),	
	S(27),	S(32),	S(31),	S(22),  S(6),	S(1),	S(2),	S(11),	
	S(24),	S(26),	S(25),	S(18),  S(9),	S(7),	S(8),	S(15)
};

#endif

BYTE  gFine8x8[64] =
{
    0*4+64, 0*4+128, 8*4+64, 8*4+128, 2*4+64, 2*4+128, 10*4+64, 10*4+128,
    0*4+192, 0*4+1, 8*4+192, 8*4, 2*4+192, 2*4, 10*4+192, 10*4,
    12*4+64, 12*4+128, 4*4+64, 4*4+128, 14*4+64, 14*4+128, 6*4+64, 6*4+128,
    12*4+192, 12*4, 4*4+192, 4*4, 14*4+192, 14*4, 6*4+192, 6*4,
    3*4+64, 3*4+128, 11*4+64, 11*4+128, 1*4+64, 1*4+128, 9*4+64, 9*4+128,
    3*4+192, 3*4, 11*4+192, 11*4, 1*4+192, 1*4, 9*4+192, 9*4,
    15*4+64, 15*4+128, 7*4+64, 7*4+128, 13*4+64, 13*4+128, 5*4+64, 5*4+128,
    15*4+192, 15*4, 7*4+192, 7*4, 13*4+192, 13*4, 5*4+192, 5*4
};

BYTE  gLineArt8x8[256] =  //  32 HalfTone arrays
//  each row contains 8 bytes which completely specify
//  the bit pattern for one grid of a particular brightness level.
//  there are 32 gray levels plus one pure white (not shown)
//  the 'n'th column is used if y % 8 == n.
{ 
    0x00,  0x00,  0x00,  0x00,  0x00,  0x00,  0x00,  0x00, //  black
    0x00,  0x02,  0x00,  0x00,  0x00,  0x20,  0x00,  0x00,
    0x00,  0x40,  0x00,  0x04,  0x00,  0x40,  0x00,  0x04,
    0x00,  0x8A,  0x00,  0x54,  0x00,  0x8A,  0x00,  0x54,
    0x00,  0x6D,  0x00,  0x55,  0x00,  0xD6,  0x00,  0xAA,
    0x00,  0x6D,  0x00,  0x77,  0x00,  0xD6,  0x00,  0xDD,
    0x00,  0x6D,  0x00,  0xDD,  0x00,  0x6B,  0x00,  0xDD,
    0x00,  0x77,  0x00,  0xDD,  0x00,  0x77,  0x00,  0xDD,
    0x33,  0x8C,  0x33,  0xC8,  0x33,  0x8C,  0x33,  0xC8,
    0x00,  0x6F,  0x00,  0xFF,  0x00,  0xF6,  0x00,  0xFF,
    0x00,  0xFF,  0x00,  0xFF,  0x00,  0xFF,  0x00,  0xFF,
    0x80,  0xFF,  0x00,  0xFF,  0x08,  0xFF,  0x00,  0xFF,
    0x88,  0xFF,  0x00,  0xFF,  0x22,  0xFF,  0x00,  0xFF,
    0x88,  0xFF,  0x10,  0xFF,  0x22,  0xFF,  0x01,  0xFF,
    0x55,  0x77,  0x55,  0xDD,  0x55,  0x77,  0x55,  0xDD,
    0x2A,  0xFF,  0xA2,  0xFF,  0x8A,  0xFF,  0xA8,  0xFF,
    0xCB,  0xF9,  0x2F,  0xE5,  0xBC,  0x9F,  0xF2,  0x5E,
    0x2A,  0xFF,  0xA2,  0xFF,  0x8A,  0xFF,  0xA8,  0xFF,
    0x2A,  0xFF,  0xAA,  0xFF,  0xA2,  0xFF,  0xAA,  0xFF,
    0xBB,  0x77,  0xDD,  0xEE,  0xBB,  0x77,  0xDD,  0xEE,
    0xAA,  0xFF,  0xAA,  0xFF,  0xAA,  0xFF,  0xAA,  0xFF,
    0xF3,  0x7E,  0xCB,  0xF9,  0x3F,  0xE7,  0x6C,  0x9F,
    0xF9,  0x3F,  0xE7,  0xFC,  0x9F,  0xF3,  0x7E,  0xCF,
    0xF9,  0x3F,  0xF7,  0xFC,  0x9F,  0xF3,  0x7F,  0xCF,
    0xEF,  0xFD,  0xAF,  0x77,  0xFE,  0xDF,  0xFA,  0x77,
    0xEF,  0xFD,  0xBF,  0xE7,  0xFE,  0xDF,  0xFB,  0x7E,
    0xEF,  0xFD,  0xBF,  0xF7,  0xFE,  0xDF,  0xFB,  0x7F,
    0xBF,  0xDF,  0xFB,  0xFD,  0xBF,  0xDF,  0xFB,  0xFD,
    0xF7,  0xFF,  0x7F,  0xEF,  0xFD,  0xFF,  0xDF,  0xFE,
    0xBF,  0xFF,  0xFB,  0xFF,  0xBF,  0xFF,  0xFB,  0xFF,
    0xFF,  0xEF,  0xDF,  0xFF,  0xFF,  0xFE,  0xFD,  0xFF,
    0xFF,  0xFF,  0xDF,  0xFF,  0xFF,  0xFF,  0xFD,  0xFF  // almost white
};


EXTDEVMODE gDevMode;
LPDH   glpdh;
HANDLE gInstUnidrv;
HANDLE gInstMiniDrv;
LPSTR glpDevName;

BOOL gDlgBusy = FALSE;

int gDevModeHelpIndexMap[16] =
    {
    IDH_DLG_DEVMODE,
    IDH_DLG_DEVMODE_CART,
    0,
    0,
    0,
    IDH_DLG_DEVMODE_MEMCART,
    0,
    IDH_DLG_DEVMODE_MEMCARTFONT,
    0, 0, 0, 0, 0, 0, 0,
    IDH_DLG_DEVMODE_COPIES
    };

int gMoreHelpIndexMap[18] =
    {
    IDH_DLG_MORE,		// 0
    IDH_DLG_MORE_DUP,		// 1
    IDH_DLG_MORE_TEXT,		// 2
    0,				// 3
    IDH_DLG_MORE_COLOR, 	// 4
    0,				// 5
    IDH_DLG_MORE_COLORTEXT,	// 6
    0,				// 7
    0,				// 8
    0,				// 9
    0,				// 10
    0,				// 11
    IDH_DLG_MORE_PAPER_COLOR,	// 12
    0,				// 13
    IDH_DLG_MORE_TEXTPAPER_COLOR, // 14
    0,				// 15
    IDH_DLG_MORE_TT,		// 16
    IDH_DLG_MORE_TT_DUP 	// 17
				// 18 all remaining slots are zeroes.
    };

FARPROC lpfnFilterProc = NULL;
FARPROC lpfnNextHook = NULL;
WORD	wHelpMessage = 0;
