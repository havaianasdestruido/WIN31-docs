/* Device independent defines and data structures */


#define NUM_METHODS     48
#define NAME_LEN        32
#define MAX_FONT_NUM   200
#define MAX_FAMILY      40
#define SPOOL_SIZE    4096
#define LINE_LEN        80

#define NFONTS_MAX 50
#define NFACES_MAX 20


#include "devstruc.h"


#define EXT_TEXT_OUT
#define DO_NOT_SCALE_TABLE

#define DEV         0x8888      /* device type bitmap */
#define ROTATE           1      /* image rotated 90 degrees */
#define DEV_PORT    0x8888
#define DEV_LAND    0x8889

/* Mode flags */
#define DRAFTFLAG       0x01
#define BREAKFLAG       0x02
#define GRXFLAG         0x04    /* flag to see if any graphics output to the buffer */
#define INFO_ONLY       0x08    /* instance opened for information only */
#define TEXTFLAG        0x10    /* text output to the buffer */
#define INFO            0x20
#define ANYGRX          0x40    /* any graphics in the entire page */
#define BANDTEXT        0x80    /* have to band text */
#define ODDPAGE        0x100    /* this is an odd numberd page */


#define FULL_PAGE_BAND     0    /* full page band for text */
#define TEXTBAND           0
#define INIT_BAND         -1
#define FIRST_BAND        -1

/* String flags */
#define BOLD_STRIKES  0x000f
#define COLORBITS     0x0070
#define REDBIT        0x0010
#define GREENBIT      0x0020
#define BLUEBIT       0x0040
#define ALWAYS_CR     0x0100
#define BUG1          0x0200
#define BUG2          0x0400


#define INIT_ENT    (50)     /* priority queue entries  */
#define INIT_BUF    (1024)   /* buffer space for textout calls */
#define MARG_BUF    (1024)   /* increase by buffer space */

#define BLACK   0x000000
#define RED     0x0000ff
#define GREEN   0x00ff00
#define BLUE    0xff0000
#define CYAN    0xffff00
#define MAGENTA 0xff00ff
#define YELLOW  0x00ffff
#define WHITE   0xffffff

/*      Font weights lightest to darkest.    */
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

#define FACENAME_WEIGHT     13
#define PITCH_WEIGHT        11
#define FAMILY_WEIGHT       10
#define LARGE_HEIGHT_WEIGHT    5
#define HEIGHT_WEIGHT          4
#define WIDTH_WEIGHT           1
#define ITALIC_WEIGHT          3
#define WEIGHT_WEIGHT          0

#define SCALEABLE_FONT  0x8000

#define STANDARDID      LTPORTID

#define COMMAND_ID      1

#define DTTRANS         1
#define PCTRANS         2
#define ANSITRANS       3

typedef TEXTXFORM  far * LPTEXTXFORM;
typedef LOGFONT    far * LPLOGFONT;
typedef FONTINFO   far * LPFONTINFO;
typedef DRAWMODE   far * LPDRAWMODE;
typedef TEXTMETRIC far * LPTEXTMETRIC;
typedef LOGBRUSH   far * LPLOGBRUSH;
typedef LOGPEN     far * LPLOGPEN;

typedef struct
{
	short y,
		  x,
		  size,     /* width of this string in XM */
		  count;    /* number of chars in the output string */
	short flags;
	BYTE  fnt;      /* font number */
}   ELEHDR;

typedef struct
{
	short y,
		  x,
		  size,
		  count;
	short flags;
	BYTE  fnt;      /* font number */
	char  pstr[2];     /* offset to base of string object */
}   ELEMENT;

typedef struct
{
	/* standard fontinfo header */
	short       dfType;
	short       dfPoints;
	short       dfVertRes;
	short       dfHorizRes;
	short       dfAscent;
	short       dfInternalLeading;
	short       dfExternalLeading;
	BYTE        dfItalic;
	BYTE        dfUnderline;
	BYTE        dfStrikeOut;
	short       dfWeight;
	BYTE        dfCharSet;
	short       dfPixWidth;
	short       dfPixHeight;
	BYTE        dfPitchAndFamily;
	short       dfAvgWidth;
	short       dfMaxWidth;
	BYTE        dfFirstChar;
	BYTE        dfLastChar;
	BYTE        dfDefaultChar;
	BYTE        dfBreakChar;
	short       dfWidthBytes;
	DWORD       dfDevice;
	DWORD       dfFace;
	DWORD       dfBitsPointer;
	DWORD       dfBitsOffset;

	/* below is extension to font info */

	short   WidthTable;         /* offset to beginning of width table */
	short   Select;             /* offset fo beginning of selection string */
	short   Font;               /* font index */
	short   CharSet;            /* symbol set or code page */
	short   reserve1;
	short   reserve2;
	short   reserve3;
} PRDFONTINFO, far * LPPRDFONTINFO;

typedef struct {
	/* standard fontinfo header */
	short       dfType;
	short       dfPoints;
	short       dfVertRes;
	short       dfHorizRes;
	short       dfAscent;
	short       dfInternalLeading;
	short       dfExternalLeading;
	BYTE        dfItalic;
	BYTE        dfUnderline;
	BYTE        dfStrikeOut;
	short       dfWeight;
	BYTE        dfCharSet;
	short       dfPixWidth;
	short       dfPixHeight;
	BYTE        dfPitchAndFamily;
	short       dfAvgWidth;
	short       dfMaxWidth;
	BYTE        dfFirstChar;
	BYTE        dfLastChar;
	BYTE        dfDefaultChar;
	BYTE        dfBreakChar;
	short       dfWidthBytes;
	DWORD       dfDevice;
	DWORD       dfFace;
	DWORD       dfBitsPointer;
	DWORD       dfBitsOffset;

	/* below is extension to font info */

	short   WidthTable;         /* offset to beginning of width table */
	short   Select;             /* offset fo beginning of selection string */
	short   Font;               /* font index */
	short   CharSet;            /* symbol set or code page */
	short   FontID;             /* global font ID # */
	short   FontType;           /* additional font characteristics */
	char    DloadFlag;          /* download status flag */
	short   ResName;            /* resource name parameter */
	short   ResType;            /* resource type parameter */
	short   FileNum;            /* file number */
	short   FileType;           /* none, pfm, pcm, etc. */
}   EXTFONTINFO, far *LPEXTFONTINFO;   /* extended font info */

typedef struct {
		short   Table_Offset;
		short   Trans_Offset;
		short   Name_Offset[16];
		char    Country_Table[1];
} DRV_COUNTRY;


#ifndef NO_SPECIAL
/* chance to undefine and redefine for special cases */
#include "special.h"
#endif
