/*
 * $Revision:   1.1  $
 *
 *     $Date:   13 Jul 1989 11:42:06  $
 *
 *   $Author:   robinm  $
 *
 *  $Logfile:   V:/deskjet/inc/vcs/hppcl.h_v  $
 *
 *      $Log:   V:/deskjet/inc/vcs/hppcl.h_v  $
 * 
 *    Rev 1.1   13 Jul 1989 11:42:06   robinm
 * 
 * 	Added Max_band_width and maxbanddepth definitions
 * 
 *    Rev 1.0   18 Feb 1989 15:22:12   steved
 * 
 * 	This is the A.01.01 release of the DeskJet driver.  This
 * 	will be the starting point for the DeskJet PLUS driver.
 */

/******************** escape sequences for all laserjets**********************/
#undef LASERJET


#define PQ_SIZE         (100)	 /* Initial size of text queue 100 entries */
#define PQ_INC		(20)	 /* Increase size of text queue by 20 entries */
#define INIT_BUF	(15360)  /* Set initial text page buffer to 15 K */
#define BUFF_INC	(1024)	 /* Increment text page buffer in 1K blocks */

#define TEXTBAND        1 /* collect text calls in the first band */

#define NAME_LEN        32

#define TENPT_PIXHEIGHT 42
#define STRIKEOUT_THICKNESS 3

#ifndef NO_PRINTER_STUFF

/* set landscape mode, move cursor to the right by 8"(5760 decipoints),
   set resolution, start graphics mode */

#define START_RESET	"\033E\033&k5W",7
#define RESET			"\033E",2

/* push and pop current cursor position */

#define PUSH_POSITION	"\033&f0S", 5
#define POP_POSITION	"\033&f1S", 5

/* set portrait/landscape, letter/a4  mode */
#define PORT_RESET      "\033&l0o2E"
#define LAND_RESET      "\033&l0o2E"

#define A4_PORT_RESET   "\033&l70p0o2E"
#define A4_LAND_RESET   "\033&l70p0o3E"

#define LG_PORT_RESET   "\033&l84p0o3E"
#define LG_LAND_RESET	"\033&l84p0o3E"

#define ENV_PORT_RESET   "\033&l22p0o2E"
#define ENV_LAND_RESET	 "\033&l22p0o2E"


#define FONT_DEFAULT	"\033(0U\033(s0p10h12v0s0b3T", 21

#define MAN_FEED		"\033&l3H",	5
#define UPPER_TRAY		"\033&l1H", 5

#define DEL_FONT		"\033*c2F", 5
#define DEL_DL_FONTS    "\033*c1F", 5
#define DEL_ALL_FONTS	"\033*c0F", 5

/* set resolution, start graphics mode */
#define HP_SET_75RES      "\033*t75R", 6
#define HP_SET_150RES     "\033*t150R", 7
#define HP_SET_300RES     "\033*t300R", 7

#define PORT_START_GRX2  "\033*r1A\033*b2M", 10 /*start raster graphics at current pos*/
#define PORT_START_GRX   "\033*r0A\033*b2M", 10	/*start raster graphics at left-most*/
#define LAND_START_GRX   "\033*r0A\033*b2M",  10 /*start raster graphics at current pos*/

#define HP_LINE_RESET "\033*b0W",  5
#define HP_FF         "\014",  1
#define HP_UNDERLINE_ON     "\033&dD", 4
#define HP_UNDERLINE_OFF    "\033&d@", 4

/* resets the printer back to character mode, end graphics mode */
#define HP_END_GRX  "\033*rB", 4

/*the following are turned into escape sequences by MakeEscape*/
#define HP_RESET '*', 'b', 'W'	 /* *b#W  transfer raster graphics*/
#define HP_HCP   '&', 'a', 'H'	 /* &a#H  horizontal cursor pos*/
#define HP_VCP   '&', 'a', 'V'	 /* &a#V  vertical cursor pos*/
#define DOT_HCP	 '*', 'p', 'X'   /*horz cursor pos in dots*/
#define DOT_VCP  '*', 'p', 'Y'   /*vertical cursor pos in dots*/
#define SET_FONT  '*', 'c', 'D'   /*specify font ID when downloading*/
#define DES_FONT  '(','0', 'X'   /*designate font with ID*/


/* black rule or pattern */
#define BLACK_PATTERN	"\033*c0P", 5


/*********** escape sequences for all laserjet+ and 500**********************/

/******************** constants for all laserjets*****************************/
/*memory limits*/
/*page sizes*/
#define HSIZE        8         /* 7.893 inches across the page*/
#define VSIZE       10         /* 10.24 (9.6) inches down the page */
#define MM_HSIZE	200			/*pagewidth in mm = HSIZE * 25.4 */
#define MM_VSIZE    260         /*pagelength in mm = VSIZE * 25.4 */


/* we tell GDI to always do stuff at 300 dpi , we scale to printer resolution 
by giving GDI a scaling factor*/

#define GDI_DPI 	300
#define HDPI        GDI_DPI
#define VDPI        GDI_DPI

#define XYASPECT	424   /*Distance moving X and Y*/
#define XASPECT		HDPI   /*Distance moving Y only*/
#define YASPECT		VDPI   /*Distance moving X only*/
#define MAXSTYLELEN (XYASPECT * 2)

#define MAX_BAND_WIDTH	3510	    /* also defined in device.i */
#define MAX_BANDDEPTH	64

/*	Default scan lines per band at all dpi, GDI << scalefactor.
 */
#define BAND_LINE 64

/*	All the values below are given for 300dpi, they must be
 *	divided by scalefactor (>>2). Horizontal band values must
 *	be a multiple of 16, for word alignment of bitmaps.
 */
/*LETTER sizes*/
#define BAND_ACROSS         (38*16*4)
#define MAXBAND             (12*4)
#define PG_DOWN             (BAND_LINE * MAXBAND)
#define PG_ACROSS           BAND_ACROSS
#define LTR_PAPER_ACROSS	2550
#define LTR_PAPER_DOWN		3300
#define LTR_XOFFSET		75
#define LTR_YOFFSET		100

/*DINA4 sizes*/
#define A4_BAND_ACROSS      (37*16*4)
#define A4_MAXBAND          (13*4)
#define A4_PG_DOWN          (BAND_LINE * A4_MAXBAND)
#define A4_PG_ACROSS        A4_BAND_ACROSS
#define A4_PAPER_ACROSS		2480
#define A4_PAPER_DOWN		3508
/* #define A4_XOFFSET			((A4_PAPER_ACROSS - A4_PG_ACROSS) / 2)
 */
#define A4_XOFFSET			75
#define A4_YOFFSET			((A4_PAPER_DOWN - A4_PG_DOWN) / 2)


/*LEGAL sizes*/
#define LG_MAXBAND			(15*4)
#define LG_PG_DOWN			(BAND_LINE * LG_MAXBAND)
#define LG_PAPER_DOWN		4200
#define LG_XOFFSET		75
#define LG_YOFFSET		143

/*ENVELOPE sizes*/
#define ENV_BAND_ACROSS		2432
#define ENV_MAXBAND		16
#define ENV_PG_DOWN		1024
#define ENV_PG_ACROSS		ENV_BAND_ACROSS
#define ENV_ACROSS		2850
#define ENV_DOWN		1123
#define ENV_XOFFSET		75
#define ENV_YOFFSET		100

#define OVERHANG    0


/*	300 dots per inch in graphics mode, but 720 dpi precision
 *	in text mode:
 *
 *    720 / 300 == 12 / 5
 */
#define trans(n)    ((n) * 12 / 5)

/********************** device-independent info ***********************/

#define DEV_MEMORY  0
#define BYTESIZE 8
#define NPINS   1           /* HP LaserJet fires one pin at a time */

#define SPOOL_SIZE (2048)       /* 2k buffer */

/* draft mode flags and graphics accelerator */

#define DRAFTFLAG   0x01
#define BREAKFLAG   0x02
#define GRXFLAG     0x04    /* flag to see if anything is drawn to the buffer */
#define SKIPFLAG    0x08    /* if we skipped a band without graphics */

/* device mode */

#define PRINTER     0x01
#define ORIENT      0x02
#define FEED        0x04
#define SIZE        0x08
#endif

typedef struct {
        char esc;
        char start1;
        char start2;
        char num[10];
} ESCtype, FAR *lpESC;

typedef HANDLE far * LPHANDLE;


#ifdef LASERJET

#define B5_PORT_RESET   "\033&l60p0o2E"
#define B5_LAND_RESET	"\033&l60p1o1E"

#define EXEC_PORT_RESET	"\033&l1a0o3E"
#define EXEC_LAND_RESET	"\033&l1a1o2E"

#define A3_PORT_RESET	"\033&l27a0o3E"
#define A3_LAND_RESET	"\033&l27a1o2E"

#define LDGR_PORT_RESET	"\033&l6a0o3E"
#define LDGR_LAND_RESET	"\033&l6a1o2E"


/*B5 sizes*/
#define B5_BAND_ACROSS      (32*16*4)
#define B5_MAXBAND		    (11*4)
#define B5_PG_DOWN			(BAND_LINE * B5_MAXBAND)
#define B5_PG_ACROSS		B5_BAND_ACROSS
#define B5_PAPER_ACROSS		2148
#define B5_PAPER_DOWN		3036
#define B5_XOFFSET			((B5_PAPER_ACROSS - B5_PG_ACROSS) / 2)
#define B5_YOFFSET			((B5_PAPER_DOWN - B5_PG_DOWN) / 2)

/*EXEC sizes*/
#define EXEC_BAND_ACROSS    (32*16*4)
#define EXEC_MAXBAND        (11*4)
#define EXEC_PG_DOWN        (BAND_LINE * EXEC_MAXBAND)
#define EXEC_PG_ACROSS      EXEC_BAND_ACROSS
#define EXEC_PAPER_ACROSS	2175
#define EXEC_PAPER_DOWN		3150
#define EXEC_XOFFSET		((EXEC_PAPER_ACROSS - EXEC_PG_ACROSS) / 2)
#define EXEC_YOFFSET		((EXEC_PAPER_DOWN - EXEC_PG_DOWN) / 2)

/*A3 sizes*/
#define A3_BAND_ACROSS    	(54*16*4)
#define A3_MAXBAND        	(19*4)
#define A3_PG_DOWN        	(BAND_LINE * A3_MAXBAND)
#define A3_PG_ACROSS      	A3_BAND_ACROSS
#define A3_PAPER_ACROSS		3480
#define A3_PAPER_DOWN		4950
#define A3_XOFFSET			((A3_PAPER_ACROSS - A3_PG_ACROSS) / 2)
#define A3_YOFFSET			((A3_PAPER_DOWN - A3_PG_DOWN) / 2)

/*LDGR sizes*/
#define LDGR_BAND_ACROSS    (51*16*4)
#define LDGR_MAXBAND        (19*4)
#define LDGR_PG_DOWN        (BAND_LINE * LDGR_MAXBAND)
#define LDGR_PG_ACROSS      LDGR_BAND_ACROSS
#define LDGR_PAPER_ACROSS	3300
#define LDGR_PAPER_DOWN		5100
#define LDGR_XOFFSET		((LDGR_PAPER_ACROSS - LDGR_PG_ACROSS) / 2)
#define LDGR_YOFFSET		((LDGR_PAPER_DOWN - LDGR_PG_DOWN) / 2)

#define LOWER_TRAY		"\033&l4H", 5
#define PAPER_DECK		"\033&l5H", 5

#define HP_COPIES '&', 'l', 'X'  /*set number of copies*/
#define DOT_HRPS '*', 'c', 'A'	/* horz rule/pattern size in dots */
#define DOT_VRPS '*', 'c', 'B'	/* vert rule/pattern size in dots */
#define PAT_ID	  '*', 'c',	'G'	/* set rule/pattern id */
#define PAT_PRINT '*', 'c',	'P' /* print rule/pattern */
#define HP_DUPLEX '&', 'l', 'S'	/* simplex/duplex printing */

#endif

