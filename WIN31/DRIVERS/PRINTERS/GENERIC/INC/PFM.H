//-----------------------------------------------------------------------------
// pfm.h -
//-----------------------------------------------------------------------------

//	DRIVERINFO version number (i.e., current version of the structure).

#define DRIVERINFO_VERSION	0x0100

//-----------------------------------------------------------------------------
// DRIVERINFO contains extra font information needed by genlib to output text
//-----------------------------------------------------------------------------

typedef struct
    {
    short   sSize;	    // size of this structure
    short   sVersion;	    // version number
    WORD    fCaps;	    // Capabilties Flags
    short   sFontID;	    // unique font id defined by unidrv
    short   sYAdjust;	    // adjust y position before output character
			    // used by double height characters
    short   sYMoved;	    // cursor has moved after printing this font
    short   sTransTab;	    // ID value for CTT
    short   sUnderLinePos;
    short   sDoubleUnderlinePos;
    short   sStrikeThruPos;
    LOCD    locdSelect;            // long offset to command descriptor
    LOCD    locdUnSelect;          // long offset to command descriptor to
                                   // unselect.  NOOCD is none
    WORD    wPrivateData;
    short   sShift;	    // # of pixels shifted from the center of the
			    // char center-line. Used for Z1 cartidge.
			    // Use a negative value representing left shift.
    }	DRIVERINFO, * PDRIVERINFO, far * LPDRIVERINFO;

// flags defined for DRIVERINFO.fCaps

#define DF_NOITALIC	0x0001	// Cannot italicize via FONTSIMULATION
#define DF_NOUNDER	0x0002	// Cannot underline via FONTSIMULATION
#define DF_XM_CR	0x0004	// send CR after using this font
#define DF_NO_BOLD	0x0008	// Cannot bold via FONTSIMULATION
#define DF_NO_DOUBLE_UNDERLINE	0x0010	// Cannot double underline via FONTSIMULATION
#define DF_NO_STRIKETHRU	0x0020	// Cannot strikethru via FONTSIMULATION
#define DF_BKSP_OK	0x0040	// Can use backspace char, see spec foe details

 typedef struct  {
    short	dfType;
    short	dfPoints;
    short	dfVertRes;
    short	dfHorizRes;
    short	dfAscent;
    short	dfInternalLeading;
    short	dfExternalLeading;
    BYTE	dfItalic;
    BYTE	dfUnderline;
    BYTE	dfStrikeOut;
    short	dfWeight;
    BYTE	dfCharSet;
    short	dfPixWidth;
    short	dfPixHeight;
    BYTE	dfPitchAndFamily;
    short	dfAvgWidth;
    short	dfMaxWidth;
    BYTE	dfFirstChar;
    BYTE	dfLastChar;
    BYTE	dfDefaultChar;
    BYTE	dfBreakChar;
    short	dfWidthBytes;
    DWORD	dfDevice;
    DWORD	dfFace;
    DWORD	dfBitsPointer;
    DWORD	dfBitsOffset;
    BYTE	dfReservedByte;
 } PFMHEADER, * PPFMHEADER, far * LPPFMHEADER;

typedef struct
    {
    WORD    dfSizeFields;
    DWORD   dfExtMetricsOffset;
    DWORD   dfExtentTable;
    DWORD   dfOriginTable;
    DWORD   dfPairKernTable;
    DWORD   dfTrackKernTable;
    DWORD   dfDriverInfo;
    DWORD   dfReserved;
    } PFMEXTENSION, * PPFMEXTENSION, far * LPPFMEXTENSION;

// PFM structure used by all hardware fonts

typedef struct
    {
    PFMHEADER    pfm;
    PFMEXTENSION pfme;
    } PFM, * PPFM, far * LPPFM;

// bitmap font extension

typedef struct
    {
    DWORD   flags;		// Bit Blags
    WORD    Aspace;		// Global A space, if any
    WORD    Bspace;		// Global B space, if any
    WORD    Cspace;		// Global C space, if any
    DWORD   oColor;		// offset to color table, if any
    DWORD   reserve;		//
    DWORD   reserve1;
    WORD    reserve2;
    WORD    dfCharOffset[1];	// Area for storing the character offsets
    } BMFEXTENSION;

// bitmap font structure used by 3.0 bitmap fonts

typedef struct
    {
    PFMHEADER	    pfm;
    BMFEXTENSION    bmfe;
    } BMF, FAR * LPBMF;

typedef struct
	{
	short	emSize;
	short	emPointSize;
	short	emOrientation;
	short	emMasterHeight;
	short	emMinScale;
	short	emMaxScale;
	short	emMasterUnits;
	short	emCapHeight;
	short	emXHeight;
	short	emLowerCaseAscent;
	short	emLowerCaseDescent;
	short	emSlant;
	short	emSuperScript;
	short	emSubScript;
	short	emSuperScriptSize;
	short	emSubScriptSize;
	short	emUnderlineOffset;
	short	emUnderlineWidth;
	short	emDoubleUpperUnderlineOffset;
	short	emDoubleLowerUnderlineOffset;
	short	emDoubleUpperUnderlineWidth;
	short	emDoubleLowerUnderlineWidth;
	short	emStrikeOutOffset;
	short	emStrikeOutWidth;
	WORD	emKernPairs;
	WORD	emKernTracks;
	} EXTTEXTMETRIC, * PEXTTEXTMETRIC, far * LPEXTTEXTMETRIC;

typedef struct
	{
	union {
		BYTE each[2];
		WORD both;
	} kpPair;
	short kpKernAmount;
	} KERNPAIR, * PKERNPAIR, far * LPKERNPAIR;

typedef struct
	{
	short ktDegree;
	short ktMinSize;
	short ktMinAmount;
	short ktMaxSize;
	short ktMaxAmount;
	} KERNTRACK, * PKERNTRACK, far * LPKERNTRACK;


//--------------------------------------------------
// PCM stuff from old pfm.h in hppcl driver
//--------------------------------------------------
#define PCM_MAGIC	0xCAC
#define PCM_VERSION 0x310

#define PCE_MAGIC   0xB0B

typedef struct _pcmheader {
	WORD  pcmMagic;
	WORD  pcmVersion;
	DWORD pcmSize;
	DWORD pcmTitle;
	DWORD pcmPFMList;
	} PCMHEADER, FAR * LPPCMHEADER;

//---------------------------------------------------------
// TRANSTAB is used to do ANSI to OEM code page
// character translation tables.
//---------------------------------------------------------

typedef struct
    {
    WORD    wType;		    // tells what type of translation table
    BYTE    chFirstChar;
    BYTE    chLastChar;
    union
	{
	short	psCode[1];
	BYTE	bCode[1];
	BYTE	bPairs[1][2];
	} uCode;
    } TRANSTAB, FAR * LPTRANSTAB;

// Defined indices for wType

#define CTT_WTYPE_COMPOSE   0	// uCode is an array of 16-bit offsets from the
                              // beginning of the file pointing to the strings to
                              // use for translation.  The length of the translated
                              // string is the difference between the next offset
                              // and the current offset.

#define CTT_WTYPE_DIRECT    1	// uCode is a byte array of one-to-one translation
                              // table from bFirstChar to bLastChar

#define CTT_WTYPE_PAIRED    2	// uCode contains an array of paired unsigned
                              // bytes.  If only one character is needed to do
                              // the translation then the second byte is zero,
                              // otherewise the second byte is struct over the
                              // first byte.

