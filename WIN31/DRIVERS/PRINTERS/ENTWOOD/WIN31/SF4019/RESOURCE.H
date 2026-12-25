/**[f******************************************************************
 * resource.h - 
 *
 * Copyright (C) 1988 Aldus Corporation.  All rights reserved.
 * Company confidential.
 *
 **f]*****************************************************************/


/*	Compiler switches.
 */
#define SOFTFONTS_ENABLED
#define DIALOG_MESSAGES


/* Logical font constants */
#define DEFAULT_PITCH         0
#define FIXED_PITCH           1
#define VARIABLE_PITCH        2

/* GDI font families. */
#define FF_DONTCARE     (0<<4)  /* Don't care or don't know. */
#define FF_ROMAN        (1<<4)  /* Variable stroke width, serifed. */
                                /* Times Roman, Century Schoolbook, etc. */
#define FF_SWISS        (2<<4)  /* Variable stroke width, sans-serifed. */
                                /* Helvetica, Swiss, etc. */
#define FF_MODERN       (3<<4)  /* Constant stroke width, serifed or sans-serifed. */
                                /* Pica, Elite, Courier, etc. */
#define FF_SCRIPT       (4<<4)  /* Cursive, etc. */
#define FF_DECORATIVE   (5<<4)  /* Old English, etc. */

/******************************************************************/
/* our stuff............*/
#define MODULENAME	"hppcl"

/*	Resource file families
 */
#ifdef SOFTFONTS_ENABLED
/* this definition is duplicated in sfdownld.c */
#define EXECUTABLE 253
#endif

#define XFACES     254
#define TRANSTBL   255
#define PAPERFMT   256
#define MYFONT     257

/*	Resource constants
 */
#define XTBL_USASCII	1
#define XTBL_ROMAN8		2
#define XTBL_GENERIC7	3
#define XTBL_GENERIC8	4
#define XTBL_ECMA94		5

#define PAPER1			1

#define FACES1			1

#ifdef SOFTFONTS_ENABLED
/* this definition is duplicated in sfdownld.c */
#define YNPROMPT		1
#endif


/*printer capability flags*/
#define HPJET			0x0001	/*printer has capabilities of a laserjet*/
#define HPPLUS			0x0002	/*printer has capabilities of a laserjet plus*/
#define HP500			0x0004	/*printer has capabilities of a laserjet 500*/
#define LOTRAY			0x0008	/*lower tray is handled*/
#define NOSOFT			0x0010	/*printer doesn't support d.l. fonts*/
#define NOMAN			0x0020	/*manual feed is not supported*/
#define NOBITSTRIP	0x0040	/*print cannot support internal bit stripping*/
#define MANENVFEED	0x0080	/*printer supports manual envelope feed*/
#define HPEMUL			0x0100	/*printer emulates an hplaserjet*/
#define NEWENVFEED	0x0200	/*printer supports new (LJ IID) envelope feed*/
#define HPIIDDUPLEX	0x0400	/*printer can print LJ IID duplex*/
#define FREEBIT		0x0800	/*undefined*/
#define PRINTDUPLEX	0x1000	/*printer can print duplex*/
#define AUTOSELECT	0x2000	/*printer selects bin based on paper size*/
#define BOTHORIENT	0x4000	/*printer does autorotation of fonts*/
#define HPSERIESII	0x8000	/*printer has capabilities of a series II*/

#define ANYENVFEED	(MANENVFEED | NEWENVFEED)
#define ANYDUPLEX		(PRINTDUPLEX | HPIIDDUPLEX)


/* bits for the options dialog
 *
 *	IF YOU ADD A CAP BIT HERE, ALSO PUT IT IN DEVICE.I
 */
#define OPTIONS_DPTEKCARD	0x0001	/* enable DP-TEK LaserPort */
#define OPTIONS_RESETJOB	0x0002	/* reset printer between jobs */
#define OPTIONS_FORCESOFT	0x0004	/* always do soft fonts */
#define OPTIONS_VERTCLIP	0x0008	/* allow vertical clip */

/*default caps = HP LaserJet*/
#define JETCAPS (NOSOFT | HPJET)
#define JETOPTS (OPTIONS_DPTEKCARD | OPTIONS_RESETJOB)
#define DEVMODE_MAXCART 8

typedef struct {
	char  DeviceName[NAME_LEN];
	short orient;			/* orientation - portrait or landscape */
	short prtIndex;		/* index from DEVNAME base in string table */
	short cartIndex[DEVMODE_MAXCART];/* index in string table for cart */
	short numCartridges;	/* number of cartridges selected */
	short cartind[DEVMODE_MAXCART];	/* index to cartridge font */
	short cartcount[DEVMODE_MAXCART];/* number of cartridge fonts */
	short romind;			/* index from ROM_ESC_BASE to rom fonts */
	short romcount;		/* number of rom fonts */
	short paper;			/* current paper selection */
	short tray;				/* 0=default tray, 1= manual, 2= lower */
	short copies;			/* number of copies requested */
	short prtResFac;		/* printer resolution */
	short prtCaps;			/* bit field of printer capabilites */
	short paperInd;		/* index into PaperList of supported papers */
	short availmem;		/* available mem in Kbytes */
	short maxPgSoft;		/* limit of soft fonts per page */
	short maxSoft;			/* maximum of soft fonts that can be downloaded */
	short duplex;			/* 0=no duplex, 1=duplex */
	short txwhite;			/* white text intensity */
	short options;			/* bit field for options dialog */
	short fsvers;			/* fontSummary version number */
	} DEVMODE;

typedef DEVMODE far *LPDEVMODE;

/*scalefactors for GDI to go from 300dpi to printer res*/
#define SF75 	2
#define SF150 	1
#define SF300  	0

/* dialog and device mode constants */

#define PRTBOX		10
#define MEMBOX		11
#define CARTBOX	12

#define PORTRAIT	15
#define LANDSCAPE	16

#define LETTER		20
#define DINA4		21
#define LEGAL		22
#define B5			23
#define EXEC		24
#define A3			25
#define LEDGER		26
#define LASTPAPER	26

#define DPI75 		30
#define DPI150		31
#define DPI300		32

#define DEFTRAY	33
#define LOWTRAY	34
#define MANFEED	35
#define ENVFEED	36
#define AUTOFEED	37

#define COPYBOX	40
#define NUMCARTS	41
#define NODUPLEX	42
#define VDUPLEX	43
#define HDUPLEX	44

#define IDSOFTFONT	50
#define IDOPTION		51

/* soft font dialog constants */

#define SF_FILELIST		100
#define SF_FONTLIST		101
#define SF_ADDBUTTON		102
#define SF_DELETEBUTTON	103
#define SF_OKBUTTON		104
#define SF_CANCELBUTTON	105
#define SF_PERMRADIO		106
#define SF_TEMPRADIO		107
#define SF_FILETOKEN		108
#define SF_FILENMEDIT	109

/* options dialog constants */

#define	OPTN_DLG_BASE	100
#define	OPTN_IDDPTEK	OPTN_DLG_BASE+OPTIONS_DPTEKCARD


#ifdef DIALOG_MESSAGES
/* Loading lots of fonts dialog constants */
#define LOTSFONT_PCNT	200
#define LOTSFONT_FONT	201
#endif


/*actual memory values*/

#define JETMEM		65     /*available mem on laserjet*/
#define PLUSMEM		395    /*available mem on a laserjet plus*/
#define OPT2M		1895   /*available mem on a 2M option*/
#define PlusMemStg	"512 KB"

/*default # fonts per page/job*/

#define MAXPGSOFT 16
#define MAXSOFT   32

#define MAX_COPIES	9999
#define MAX_MEM		9999

/*stuff for print dialog*/
#define MAX_PRINTERS 50
#define MAX_CARTRIDGES 50
#define MAX_PAPERLIST 5
#define STR_LEN 100

/*number of cartridges visible in the cartridge list box*/
#define NUMVISIBLE_CARTS 5
