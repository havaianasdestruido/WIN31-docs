//-----------------------------------------------------------------------------
// Filename:	Resource.h
//
// This file contains definitions for device mode setting.  This information
// is used to translate information from Minidriver resource file to Device
// structure.  This file is used by DEVMODE and INIT segments.
//
// Created:  2/12/90
//-----------------------------------------------------------------------------

// define or un-define BAND_SELECTION here must be consistent with unidrv.rc
//#define BAND_SELECTION

#define CCHBINNAME	    24	    // refer DDK under escape ENUMPAPERBINS
#define CCHDEVNAME	    64	    // max length of a device name.
#define CDEPENDENTFILES     2	    // # of dependent files.
#define CCHPAPERNAME	    64	    // max length of paper size names


//-----------------------------------------------------------------------------
// The standard Windows 3.0 devicemode data structure, as defined in drivinit.h
//-----------------------------------------------------------------------------

//  typedef struct devicemode
//  {
//	char	dmDeviceName[CCHDEVICENAME];
//	WORD	dmSpecVersion;
//	WORD	dmDriverVersion;
//	WORD	dmSize;
//	WORD	dmDriverExtra;
//	DWORD	dmFields;
//	short	dmOrientation;
//	short	dmPaperSize;
//	short	dmPaperLength;
//	short	dmPaperWidth;
//	short	dmScale;
//	short	dmCopies;
//	short	dmDefaultSource;
//	short	dmPrintQuality;
//	short	dmColor;
//	short	dmDuplex;
//  } DEVMODE;
//
// The DEVMODE fields are described in Section 7 of windows SDk.  The fields
// which the Generic Driver contains are described below.
//
// Fields	    Description
//
// dmDeviceName     Specifies the name of the device the driver supports; for example, "Epson FX-850."	This string is unique among device drivers.
//
// dmSpecVersion    Specifies the version number of the initialization data specification upon which the structure is based.  The version number follows the Windows  version number and is currently 0x300.
//
// dmDriverVersion  Specifies the driver version number:
//		    0x201  - Windows 2.0 driver, Type I printer.
//		    0x202  - Windows 2.0 driver, Type II printer.
//		    0x203  - Windows 2.0 driver, Type III printer.
//		    0x204  - Windows 2.0 driver, Type IV printer.
//
//		    0x301  - Windows 3.0 driver, Type I printer.
//		    0x302  - Windows 3.0 driver, Type II printer.
//		    0x303  - Windows 3.0 driver, Type III printer.
//		    0x304  - Windows 3.0 driver, Type IV printer.
//
// dmSize	    Specifies the size in bytes of the DEVMODE structure without
//		    the dmDriverData field. i.e. sizeof(DEVMODE).
//
// dmDriverExtra    sizeof(DRIVEREXTRA).
//
// dmFields	    This fields varies depending on the printer technology.
//		    Typical Type I printers will have:
//		    dmOrientation  | dmPaperSize | dmPaperLength | dmPaperWidth
//		    | dmDefaultSource | dmPrintQuality [ | dmColor]
//
// dmOrientation    either DMORIENT_PORTRAIT or DMORIENT_LANDSCAPE
//
// dmPaperSize	    is one of the pre-defined PaperSizes or 0.	If the field is
//		    0 then dmPaperLength and dmPaperWidth are used.
//
// dmPaperLength    In tens of a millimeter, overrides the length of the paper
//		    specified in dmPaperSize.
//
// dmPaperWidth     In tens of a millimeter, overrides the width of the paper
//		    specified in dmPaperWidth.
//
// dmScale	    not used  by Type I printers.
//
// dmCopies	    not used by Type I printers.
//
// dmDefaultSource  one of the predefined PaperBin values.
//
// dmPrintQuality   Specifies the printer resolution.  It is also the index into
//		    BandData.
//
// dmColor	    if dmColor bit is set in dmFields:
//		    {DMCOLOR_COLR(1), DMMONOCHROME(2)}
//
// dmDuplex	    not used by Type I printers.
//-----------------------------------------------------------------------------

#define MAXCART 4
#define MAX_DM_ENTRIES	    12

// new device mode fields (saved in DRIVEREXTRA):
#define DMEXTRA_DEFAULTDEST	0x0001
#define DMEXTRA_TEXTQUALITY	0x0002
#define DMEXTRA_PAPERQUALITY	0x0004
#define DMEXTRA_USERSIZE	0x0008
#define DMEXTRA_BRUSH		0x0010
#define DMEXTRA_INTENSITY	0x0020
#define DMEXTRA_BAND		0x0040
#define DMEXTRA_MEMORY		0x0080
#define DMEXTRA_CARTRIDGE	0x0100

// paper destination id
// for now, there is no pre-defined paper destination.
#define DMDEST_USER	    256 // lower bound for user-defined dest id

// text quality id

// paper quality id
#define DMPAPERQUAL_USER    256 // lower bound for user-defined dest id

// dithering brush id's
//    --- defined in ..\inc\minidriv.h under RESOLUTION structure.

// define INTENSITY correction value's range
#define MIN_INTENSITY		0
#define MAX_INTENSITY		200
#define DEF_INTENSITY		100	// default intensity

// banding option (dmBand) id
#define DMBAND_SMALL	    1
#define DMBAND_MAX	    2


//-----------------------------------------------------------------------------
// DRIVEREXTRA is the extended device mode structure needed by type I printers.
// Driver specific information.  When will use this area to store indices into
// resource tables.
//-----------------------------------------------------------------------------

typedef struct
    {
    WORD    dmFieldsExtra;
    short   dmDefaultDest;
    short   dmTextQuality;
    short   dmPaperQuality;
    short   dmSizeUnit;

    // following fields always contain meaningful values.
    short   dmBrush;	    // type of dithering brush
    short   dmIntensity;    // positive integer in the range [0, 200]
    short   dmBand;	    // banding flag: small or as large as possible?
    short   dmMemory;	    // current printer memory configuration.
    short   dmMemRes;	    // the amount of physical memory (in KB) that
			    // have been reserved for macros and permanent
			    // soft fonts installed via tools other than
			    // the HP Font Installer.
    short   dmDIB;	    // use DIB as internal bitmap format (not used)
    short   dmNumCarts;     // # of cartridges selected.
    short   rgFontCarts[MAXCART];
    short   rgindex[MAXHE];
    } DRIVEREXTRA;

//-----------------------------------------------------------------------------
// The Extended Device Mode structure EXTDEVMODE is the standard DEVMODE
// appended by DRIVEREXTRA.
//-----------------------------------------------------------------------------

typedef struct
    {
    DEVMODE dm;
    DRIVEREXTRA dx;
    } EXTDEVMODE, FAR * LPDM;

//--------------------------------------------------------------------------
// ORIENT contains paper orientation info and other reserved fields.
// (see Windows 3.0 DDK under the escape code GETSETPRINTORIENT).
//--------------------------------------------------------------------------

typedef struct
    {
    short Orientation;
    short Reserved;
    short Reserved1;
    short Reserved2;
    short Reserved3;
    } ORIENT, FAR * LPORIENT;

typedef struct
    {
    short   sPaperSrcID;
    short   sBins;	    // total # of bins supported
    char    Reserved[8];
    } BININFO, FAR * LPBININFO;
