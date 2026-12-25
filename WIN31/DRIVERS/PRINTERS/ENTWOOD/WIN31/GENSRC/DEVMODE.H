/* Modification History(started 10-24-90 GP): "devmode.h"
	date		by	reason
	10-26-90	GP	add WIN30EXTDEV conditional compiles
	10-24-90	GP	chg DEVMODE to GENDEVMODE (all incarnations)
					insert 'standard' DEVMODE at beginning of GENDEVMODE
	*************************************************************
*/
#ifdef	WIN30EXTDEV	/* 10-26-90 GP */

#include	"drivinit.h"	/* 10-24-90 GP */
typedef struct
{
	/* all short variables are 0 based indexes into tables */
	/* the arrays are arrays of flags */

	DEVMODE	dm;			/* standard DEVMODE structure (Win 3.0 only) */
	char  DeviceName[NAME_LEN];
	short orient;       /* orientation - portrait or landscape */
	short res;          /* graphics resolution */
	short mode;         /* text quality, letter memo draft */
	short feed;         /* paper feeder */
	short height;       /* paper height */
	short width;        /* paper width */
	short stack;        /* paper stacker */
	short rasterfonts;  /* allow raster fonts */
	short ncopies;      /* number of copies to print */
	short dload;        /* font download mode */
	short printer;      /* printer model */
	short graphics;     /* use printer's graphics commands */
	short option;       /* spare option */
	char  family[MAX_FAMILY]; /* font families */
	char  dlfont[MAX_FONT_NUM];/* download font flags */
}   GENDEVMODE, far *LPGENDEVMODE;

#else	/* old format (10-26-90 GP) */
typedef struct
{
	/* all short variables are 0 based indexes into tables */
	/* the arrays are arrays of flags */
	char  DeviceName[NAME_LEN];
	short orient;       /* orientation - portrait or landscape */
	short res;          /* graphics resolution */
	short mode;         /* text quality, letter memo draft */
	short feed;         /* paper feeder */
	short height;       /* paper height */
	short width;        /* paper width */
	short stack;        /* paper stacker */
	short rasterfonts;  /* allow raster fonts */
	short ncopies;      /* number of copies to print */
	short dload;        /* font download mode */
	short printer;      /* printer model */
	short graphics;     /* use printer's graphics commands */
	short option;       /* spare option */
	char  family[MAX_FAMILY]; /* font families */
	char  dlfont[MAX_FONT_NUM];/* download font flags */
}   DEVMODE, far *LPDEVMODE;
#endif
