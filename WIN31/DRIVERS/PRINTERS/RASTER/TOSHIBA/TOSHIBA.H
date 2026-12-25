#define DEV_MEMORY  0

#define ITALIC	     0x01
#define BOLD	     0x02
#define PROPORTIONAL 0x04
#define BIDIRABLE    0x08	/* can do birectional printing */
#define Y120ABLE     0x10
#define INTERLACE    0x20

#define P351		0
#define P1351		1
#define TOSHIBADEVICECNT 2

/* flags used by xmoveto() */
#define MICROJUST	0x01	    /* use microspace justification */
#define RELATIVE	0x02	    /* move relative to current position */

/******************** device dependent escape sequences **********************/

#define HYPOTENUSE     144	/* find out */
#define YMAJOR	       100	/* the direction with finer resolution has less */
#define XMAJOR	       100	/* distance to travel */
#define MAXSTYLEERR     HYPOTENUSE*2

/* set line spacing to 1/9 inch i.e 8 dots */
#define EP_ENABLE   "\033\032I\033*2", 6

/* resets the printer back to character mode */
#define EP_NORMAL  "\033\032I\033*2", 6

/* start graphics */
#define GRAPH	    "\033;", 2

/* uni-directional printing */
#define UNIDIRECTION  "\033>", 2
#define BIDIRECTION   "\033<", 2

/* sends form feed */
#define EP_FF      "\014", 1

/* line feed */
#define EP_LF      "\012", 1

/* carriage return */
#define EP_CR       "\015", 1
#define EP_NL       "\012\015", 2

/* escape code for x microspace justification */
#define EP_BLANK    " ", 1
#define SPACE       ' '

#define LETTER              20
#define DINA4               21
#define FANFOLD             22
#define STANDARDPF          LETTER  /* standard paper format */

#define RIBBON_OFFSET	     22     /* printer head is 1/8" from the edge of the ribbon */

#if DEVMODE_WIDEPAPER		
#define MAXPAPERFORMAT      6
#define NSMALLPAPERFORMATS  3
#else
#define MAXPAPERFORMAT      3       /* support 3 paper formats for now */
#endif

/* standard page sizes and offsets for letter sized paper */
#define HPAGESIZE          1530
#define VPAGESIZE	   1980
#define HOFFSET              45
#define VOFFSET 	     54

/* DIN A4 paper */
#define DINA4_HPAGESIZE    1488     /* 210 mm */
#define DINA4_VPAGESIZE    2106     /* 297 mm */
#define DINA4_HOFFSET        24     /* center the printable area horizontally */
#define DINA4_VOFFSET	    117     /* center the printable area down */

/* Fandfold paper */
#define FANF_HPAGESIZE     1485     /* 8 1/4" */
#define FANF_VPAGESIZE	   2160     /* 12" */
#define FANF_HOFFSET         22     /* center the printable area horizontally */
#define FANF_VOFFSET	    144     /* center the printable area vertically   */

/* wide paper */
#define WIDE_HPAGESIZE     2610
#define WIDE_HOFFSET	   ((WIDE_HPAGESIZE - WIDE_PG_ACROSS) / 2)

#define HDPI                180     /* 180 dots per inch across the page */
#define VDPI		    180     /* 60 DPI down the page */
#define HSIZE                 8     /* 8 inches across the page*/
#define VSIZE		     10     /* 10.4 inches down the page */

#define NPINS	 24	/* toshiba 24 pin */
#define MAXBAND  26	/* number of bands */
			/* 1/2/90 lins increased from 13, so that band size
			   does not blow up during wide-carriage */
			/* should really use dynamic banding, but it is too
			   late to play with these numbers now */

/* PG_ACROSS must be a multiple of 16
   PG_ACROSS is the resolution of one scan line */
#define PG_ACROSS   	 1440        /* 180 * 8 */
#define WIDE_PG_ACROSS   2368        /* 180 * 13.2 (rounded to 16 pels) */

/*
 * PG_DOWN must be a multiple of (t * 16), where t is the product of factor 2 of
 * MAXBAND.  This is to ensure word alignment of bitmaps.
 * It must also be divisible by (MAXBAND * NPINS).
 * Size of bitmap required for a band = (PG_ACROSS/8 * PG_DOWN/MAXBAND) BYTES
 * PG_DOWN is the number of scan lines per page 
 */
#define PG_DOWN    1872

/* stuff for draft mode */

#define PICA_WIDTH   18
#define ELITE_WIDTH  15
#define COMP_MODE_WIDTH 11 	/* 10.8 to be exact - for draftmode only */

/* if it is a varaible pitch font, we will try to be smart and use
   a fixed pitch font with a width that is 2 pixels less just to be save */

#define VAR_PITCH_KLUDGE 3

#define CHARWIDTH   18	    /* 18 dots per hardware font character */


/******************* end of device dependent information ********************/

#define BAND_SIZE(page_width) ((PG_DOWN / MAXBAND) * (page_width  / 8))   
						/* in bytes */

#define BUF_SIZE(page_width)   (page_width / 8 * NPINS) /* in bytes */
#define SPOOL_SIZE(page_width) (BAND_SIZE(page_width) / 2)

#define BAND_HEIGHT  (PG_DOWN / MAXBAND) /* number of y-pixels in one band */
#define BAND_LINE   (BAND_HEIGHT / NPINS)/* number of printing scan lines that can fit in a band */

#define Y_INIT_ENT   (10)   /* 10 entries, i.e 10 textout calls per band */
#define X_INIT_ENT   (4)
#define INIT_BUF    (512)   /* buffer space for textout calls */
#define MARG_BUF    (512)   /* increase by buffer space */
