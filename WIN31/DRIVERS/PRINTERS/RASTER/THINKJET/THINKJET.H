#define SCALE	    1
#define DEV_MEMORY  0

/******************** device dependent escape sequences **********************/

#define HYPOTENUSE     140	    /* sq root of x^2 + y^2 */
#define YMAJOR		96	    /* the direction with finer resolution has less */
#define XMAJOR          96          /* distance to travel */

#define MAXSTYLEERR     HYPOTENUSE*2


/* sends form feed */
#define EP_FF      "\014", 1

/* line feed */
#define EP_LF      "\012", 1
#define LF_CHAR     '\012'

/* carriage return */
#define EP_CR       "\015", 1
#define EP_NL       "\012\015", 2

/* escape code for x microspace justification */
#define EP_BLANK    " ", 1
#define EP_DOUBLE_BLANK    "  ", 2
#define SPACE       ' '
#define EP_ENABLE	    "\033@\015", 3
#define EP_NORMAL	    "\033@", 2
#define LETTER              20
#define DINA4               21
#define FANFOLD             22
#define STANDARDPF          LETTER  /* standard paper format */

#define MAXPAPERFORMAT      3       /* support 3 paper formats for now */

#define RIBBON_OFFSET       46      /* printer head is 1/8" from the edge of the ribbon */

#define CHARWIDTH	    (8 * SCALE)  /* default character width */

/* PG_ACROSS must be a multiple of 16
   PG_ACROSS is the resolution of one scan line */
#define PG_ACROSS   640

/* PG_DOWN must be a multiple of (8 * MAX_BAND), number of scan lines per page */
#define PG_DOWN     960

/* standard page sizes and offsets for letter sized paper */
#define HPAGESIZE    (816 * SCALE)	     /* 8 1/2" */
#define VPAGESIZE    1056           /* 11" */
#define HOFFSET      ((HPAGESIZE - PG_ACROSS) / 2)
#define VOFFSET      ((VPAGESIZE - PG_DOWN) / 2)

/* DIN A4 paper */
#define DINA4_HPAGESIZE    (816 * SCALE)   /* 210 mm */
#define DINA4_VPAGESIZE    1122     /* 297 mm */

#define DINA4_HOFFSET  ((DINA4_HPAGESIZE - PG_ACROSS) / 2) /* center the printable area horizontally */
#define DINA4_VOFFSET  ((DINA4_VPAGESIZE - PG_DOWN) / 2)  /* center the printable area down */

/* Fandfold paper */
#define FANF_HPAGESIZE	  (816 * SCALE)  /* 8 1/42" */
#define FANF_VPAGESIZE    1152      /* 12" */
#define FANF_VOFFSET   ((FANF_HPAGESIZE - PG_ACROSS) / 2) /* center the printable area vertically   */
#define FANF_HOFFSET   ((FANF_VPAGESIZE - PG_DOWN) / 2) /* center the printable area horizontally */

#define HDPI	      96	    /* 96 dots per inch across the page */
#define VDPI	      96	    /* 96 DPI down the page */
#if 0
#define HSIZE         7         /* 8 inches across the page*/
#define VSIZE         10            /* 10 inches down the page */
#endif

#define MAXBAND  10  /* number of bands */

#define XMS	'K'
#define FASTXMS 'K'
#define NPINS	8
#define MAXDELY     85      /* max number of dots a line feed covers */
#define PICA_WIDTH    (8 * SCALE)     /* no pica, just use elite */
#define ELITE_WIDTH   (8 * SCALE)
#define COMP_MODE_WIDTH 5
#define DOUBLE_COMP_MODE_WIDTH 9
/* if it is a varaible pitch font, we will try to be smart and use
   a fixed pitch font with a width that is 0 pixels less just to be save */
#define VAR_PITCH_KLUDGE 3

/******************* end of device dependent information ********************/

#define BAND_SIZE(page_width) ((PG_DOWN / MAXBAND) * (page_width  / 8))   
						/* in bytes */

#define BUF_SIZE(page_width)   (page_width)   /* in bytes */
#define SPOOL_SIZE(page_width) (BAND_SIZE(page_width) / 2)

#define BAND_HEIGHT  (PG_DOWN / MAXBAND) /* number of y-pixels in one band */
#define BAND_LINE   (BAND_HEIGHT / NPINS)/* number of printing scan lines that can fit in a band */

#define Y_INIT_ENT   (10)   /* 10 entries, i.e 10 textout calls per band */
#define X_INIT_ENT   (4)
#define INIT_BUF    (512)   /* buffer space for textout calls */
#define MARG_BUF    (512)   /* increase by buffer space */
