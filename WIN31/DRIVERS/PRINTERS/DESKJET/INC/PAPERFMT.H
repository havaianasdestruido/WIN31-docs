/**[f******************************************************************
 * paperfmt.h -
 *
 * Copyright (C) 1988,1989 Aldus Corporation.  All rights reserved.
 * Copyright (C) 1989 Microsoft Corporation.
 * Company confidential.
 *
 **f]*****************************************************************/

/*  The PAPERFORMATs are stored in a binary file that the driver
 *  accesses from the resources (HPPCL.RC).  It consists of a header
 *  that points to an array of lists and an array of paper formats.
 *  A list contains indexes to the paper types supported by one
 *  printer.  Each paper format contains the dimensions of the page
 *  and the selection string.
 *
 *  The printer strings in the resource file contain the index into
 *  the array of lists for each printer.
 */
#define PAPERID_LETTER	0x0001
#define PAPERID_LEGAL	0x0002
#define PAPERID_EXEC	0x0004
#define PAPERID_LEDGER	0x0008
#define PAPERID_A3		0x0010
#define PAPERID_A4		0x0020
#define PAPERID_B5		0x0040
#define PAPERID_ENV		0x0080

#define MAXPAPERFORMAT	4

/*  This struct is duplicated in device.i */
typedef struct {
    short xPhys;		/* physical paper width */
    short yPhys;		/* physical paper height */
    short xPrintingOffset;   /* printing offset in x direction */
    short yPrintingOffset;   /* printing offset in y direction */
    short BandWidth;         /* width of the band to use */
    short BandHeight;        /* width of the band to use */
    short xImage;		/* image area width */
    short yImage;		/* image area height */
    short MaxBand;
    BYTE select[16];		/* paper select string */
    } PAPERFORMAT;

typedef struct {
    short id;			/* paper type (letter, legal, etc) */
    short indPortPaperFormat;
    short indLandPaperFormat;
    } PAPERLISTITEM;

typedef struct {
    short len;			/* number of entries in the list */
    PAPERLISTITEM p[MAXPAPERFORMAT];
    } PAPERLIST;

typedef struct {
    short numLists;	    	/* number of paper list structs */
    short numFormats;		/* number of paper format structs */
    DWORD offsLists;		/* offset to array of lists */
    DWORD offsFormats;	    	/* offset to array of paper formats */
    } PAPERHEAD;


/*  ONLY MAKERES.C should define this symbol.
 */
#ifdef PAPER_DATA

/***************************************************************************\
 *	PAPERLIST
 *
 *  Each entry in this list contains the paper ids and offsets into
 *  the array of PAPERFORMATs for the corresponding portrait and
 *  landscape paper formats.
 *
 *  NOTE:  If you add an entry to the paper list, you must change the
 *  constant MAX_PAPERLIST in resource.h to reflect the number of
 *  entries.
\***************************************************************************/

PAPERLIST PaperList[1] = {

/*  DeskJet, DeskJet Plus
 */
		{ 4,
		PAPERID_LETTER,	0,  4,
		PAPERID_LEGAL,	1,  5,
		PAPERID_A4,		2,  6,
		PAPERID_ENV,	3,  7
		},
	};


 /*	PAPER SIZES
 *
 *	Constants defined in hppcl.h
 *
 *	XPhys,YPhys,XPrintingOffset,YPrintingOffset,
 *	Bandwidth,BandHeight,HorzRes,VertRes,
 *	MaxBand,Reset[16]
 *
 *	SUPER SUPER HACK:  fiddle with the offsets so testing will be satisfied
 *	with the print offsets -- this will definitely be cleaned up when
 *	"smart paper formats" are implemented -- this has got to happen -- this
 *	code is too far hacked up right now.
 */
PAPERFORMAT PaperFormat[MAXPAPERFORMAT*2] = {

	/* ********************************************************************\
	 * Portrait Paper Sizes
	/**********************************************************************/

	/*LETTER*/

	{ LTR_PAPER_ACROSS,  LTR_PAPER_DOWN,    LTR_XOFFSET,    LTR_YOFFSET,
	  BAND_ACROSS,       BAND_LINE,         PG_ACROSS,      PG_DOWN,
	  MAXBAND,           PORT_RESET },

	/*LEGAL*/

	{ LTR_PAPER_ACROSS,  LG_PAPER_DOWN,     LG_XOFFSET,     LG_YOFFSET,
	  BAND_ACROSS,       BAND_LINE,         PG_ACROSS,      LG_PG_DOWN,
	  LG_MAXBAND,        LG_PORT_RESET },

	/*DINA4*/

	{ A4_PAPER_ACROSS,   A4_PAPER_DOWN,     A4_XOFFSET,     A4_YOFFSET,
	  A4_BAND_ACROSS,    BAND_LINE,         A4_PG_ACROSS,   A4_PG_DOWN,
	  A4_MAXBAND,        A4_PORT_RESET },

	/*ENVELOPE*/

	{ ENV_ACROSS, 	     ENV_DOWN,          ENV_XOFFSET,    ENV_YOFFSET,
	  ENV_BAND_ACROSS,   BAND_LINE,         ENV_PG_ACROSS,  ENV_PG_DOWN,
	  ENV_MAXBAND,       ENV_PORT_RESET },

	/* ********************************************************************\
	 * Landscape Paper Sizes
	/**********************************************************************/

	/*LETTER*/

	{ LTR_PAPER_DOWN,    LTR_PAPER_ACROSS,  LTR_YOFFSET,    LTR_XOFFSET,
	  BAND_LINE,         BAND_ACROSS,       PG_DOWN,        PG_ACROSS,
	  MAXBAND,           LAND_RESET },

	/*LEGAL*/

	{ LG_PAPER_DOWN,     LTR_PAPER_ACROSS,  59,             50,
	  BAND_LINE,         BAND_ACROSS,       LG_PG_DOWN,     PG_ACROSS,
	  LG_MAXBAND,        LG_LAND_RESET },

	/*DINA4*/

	{ A4_PAPER_DOWN,     A4_PAPER_ACROSS,   62,             35,
	  BAND_LINE,         A4_BAND_ACROSS,    A4_PG_DOWN,     A4_PG_ACROSS,
	  A4_MAXBAND,        A4_LAND_RESET },

	/*ENVELOPE*/

	{ ENV_DOWN,          ENV_ACROSS,  ENV_YOFFSET,    ENV_XOFFSET,
	  BAND_LINE,         ENV_BAND_ACROSS,   ENV_PG_DOWN,    ENV_PG_ACROSS,
	  ENV_MAXBAND,       ENV_LAND_RESET },
	};

#endif /*PAPER_DATA*/
