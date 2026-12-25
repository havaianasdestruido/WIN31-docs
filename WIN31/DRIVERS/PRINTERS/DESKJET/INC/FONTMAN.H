/*
 * $Revision:   1.4  $
 *
 *     $Date:   13 Jan 1990 18:06:22  $
 *
 *   $Author:   steved  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/fontman.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/fontman.h_v  $
 * 
 *    Rev 1.4   13 Jan 1990 18:06:22   steved
 * 
 * 	Added define for the length of the font escape strings used for font
 * 	selections.  This constant is used in dump.c and physical.c.  The define
 * 	is FONT_ESCAPE_LENGTH.
 * 
 *    Rev 1.3   12 Aug 1989  9:34:44   steved
 * 
 * 	Reformatted file.
 * 
 *    Rev 1.2   07 Jul 1989  7:44:58   robinm
 * 
 * 	Changed DEVMODE to DJDEVMODE
 * 
 *    Rev 1.1   02 Apr 1989 14:19:54   steved
 * 
 * 	Removed "ifdef debug" from FONTSUMMARYHDR structure.
 * 
 * 
 *    Rev 1.0   18 Feb 1989 15:08:58   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

typedef enum { fontname, fontescape, fontpfmfile, fontdlfile } stringType;

typedef struct {
	short     offset;        /* offset to font in resource file */
	SYMBOLSET symbolSet;     /* symbol set (USASCII, Roman8) */
	short     fontID;        /* ID of soft font (-1 if not soft) */
	short     indName;       /* Index to Font name */
	short     indEscape;     /* Index to escape invoking font */
	                         /* -1 if soft, downloadable font */
	short     indPFMPath;    /* Index to path name (soft font) */
	                         /* -1 if ROM/cartridge font */
	short     indDLPath;     /* Index to path name (download soft font) */
	                         /* -1 if permanent downloaded font */
	short     indPFMName;    /* Index to file name (soft font) */
	                         /* -1 if ROM/cartridge font */
	short     indDLName;     /* Index to file name (download soft font) */
	                         /* -1 if permanent downloaded font */
	long      lPCMOffset;    /* offset of PFM in PCM file */
	                         /* 0 if soft font PFM file (ie, no offset) */
	short     LRUcount;      /* Least Recently used count. Used to indicate */
	                         /* the means to compute the algorithmic fonts */
	long      memUsage;      /* Memory use of this fonts' bitmaps */
	BYTE      onPage;        /* TRUE if font on page */
	short     indPrevSoft;   /* Index to prev soft font in list */
	short     indNextSoft;   /* Index to next soft font in list */
	short int dfType;        /* Font Metrics that we need ... */
	short int dfPoints;
	short int dfVertRes;
	short int dfHorizRes;
	short int dfAscent;
	short int dfInternalLeading;
	short int dfExternalLeading;
	BYTE      dfItalic;
	BYTE      dfUnderline;
	BYTE      dfStrikeOut;
	short int dfWeight;
	BYTE      dfCharSet;
	short int dfPixWidth;
	short int dfPixHeight;
	BYTE      dfPitchAndFamily;
	short int dfAvgWidth;
	short int dfMaxWidth;
	BYTE      dfFirstChar;
	BYTE      dfLastChar;
	BYTE      dfDefaultChar;
	BYTE      dfBreakChar;
	HANDLE    hExtMetrics;   /* Handles to tables we may load ... */
	HANDLE    hWidthTable;
	HANDLE    hPairKernTable;
	HANDLE    hTrackKernTable;
	int       algfont;       /* Indicates algorithmic fonts to be generated */
	char      num_passes;    /* Number of passes required to print this font */
	} FONTSUMMARY;

typedef struct {
	short       numOpenDC;   /* # DC's using this struct */
	short       len;         /* Number of fontSummary items */
	short       firstSoft;   /* First soft font in list */
	BOOL        newFS;       /* TRUE if first time struct created */
	WORD        softfonts;   /* Number of key words listed in win.ini */
	DJDEVMODE   environ;     /* Environment used to create fontSum */
	short       fnmTblSize;  /* fontName table size (for dbg messages) */
	FONTSUMMARY f[1];        /* Array of fonts */
	} FONTSUMMARYHDR;

typedef FONTSUMMARY far *LPFONTSUMMARY;
typedef FONTSUMMARYHDR far *LPFONTSUMMARYHDR;

/*  Used in physical.c and dump.c to call LoadFontString
 */
#define FONT_ESCAPE_LENGTH   40

#ifdef FONTMAN_UTILS
/*	Constants used by LoadPFMStruct
 */
#define FNTLD_WIDTHS       1
#define FNTLD_EXTMETRICS   2
#define FNTLD_PAIRKERN     3
#define FNTLD_TRACKKERN    4

BOOL far PASCAL LoadFontString(LPDEVICE, LPSTR, short, stringType, short);
LPSTR far PASCAL LoadWidthTable(LPDEVICE, short, int far *);
void far PASCAL UnloadWidthTable(LPDEVICE, short);
#endif

#ifdef FONTMAN_ENABLE
HANDLE far PASCAL GetFontSummary(LPSTR, LPSTR, LPDJDEVMODE, HANDLE);
#endif

#ifdef FONTMAN_DISABLE
HANDLE far PASCAL FreeFontSummary(LPDEVICE);
#endif

#ifdef DEBUG
void FAR PASCAL DBGdumpFontSummary(LPFONTSUMMARYHDR, short);
#endif

