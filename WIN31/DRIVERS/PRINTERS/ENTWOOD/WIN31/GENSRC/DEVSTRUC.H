/*****************************************************************

	05/24/89 Cleaned up for generic driver. Hoolko
	06/15/89 Bauer variables added. Hoolko
	12/13/90 Clean up, change unused items to spares. Hoolko

*****************************************************************/

/*****************************************************************

	Device structure for driver

*****************************************************************/

#define NUM_FN          48
#define MAX_FONT_NUM   200
#define MAX_FAMILY      40
#define NUM_UNITS        9


typedef struct
{
		char    method;
		FARPROC address;
}       FNADDRESS;


typedef struct
{
		short     Type  ;       /* DEV means hardware device
								   | ROTATE   means rotated image */

		BITMAP    BmpHdr;       /* bitmap structure */

		/* control */
		short     hDC;          /* apps's callback abort proc */
		short     Job;          /* job number */
		unsigned  Ptr;          /* spool buffer pointer */
		short     Doc;          /* document flag */

		short     Mode;         /* draft, grx, text, banding, mode, ... */
		short     PrnFlags;     /* raster fonts?, heap?, rotation?, ... */

		/* banding */
		short     Nband;        /* nth band */
		short     MaxBand;      /* highest band */
		short     XOffset;      /* x offset of band */
		short     YOffset;      /* y offset of band */

		/* paper */
		short     PhysX;        /* size of paper x */
		short     PhysY;        /* size of paper y */
		short     PrintOffsetX; /* x printing fugde factor */
		short     PrintOffsetY; /* y printing fugde factor */
		short     DevOffsetX;   /* offset to edge of paper */
		short     DevOffsetY;   /* offset to edge of paper */
		short     VertSize;     /* vertical size of image area */
		short     WidthCode;    /* code for paper width */
		short     HeightCode;   /* code for paper height */
		short     FeedCode;     /* code for paper feed */

		/* printer state */
		short     Xcurwidth;    /* current char width */
		short     Curx;         /* current x position */
		short     Cury;         /* current y position */
		short     CurFont;      /* current device font */
		short     CurHeight;    /* current font height */
		short     Unidir;       /* current unidir state */
		short     ColorBand;    /* current color ribbon band */

		/* text */
		short     CharExtra;    /* extra space for each char */
		short     tXscale;      /* text scale factor from master units */
		short     tYscale;      /* text scale factor from master units */
		short     TextYoffset;  /* y offset */
		short     StringFlags;  /* flags to go with string */
		short     HPsize;       /* string heap size */
		short     HPptr;        /* string heap pointer */

		/* fonts */
		short     FontScale;    /* scale factor for font */
		short     CodePage;     /* code page of font */
		short     nHardFonts;   /* number of hard fonts */
		short     nSoftFonts;   /* number of soft fonts allowed */
		short     nCart;        /* number of cartridges allowed */
		short     FontResType;  /* type of font resource pfm, fnt */
		short     ExtraFonts;   /* extra fonts for this printer */
		short     SoftFontBase; /* base index for soft font handles */

		/* graphics */
		short     Xdpi;         /* actual x dots per inch */
		short     Ydpi;         /* actual y dots per inch */
		short     NPins;        /* number of pins */
		short     GraphFlags;   /* flags for graphics mode */
		short     XScale;       /* graphics scale factor from master units */
		short     YScale;       /* graphics scale factor from master units */

		/* brushes */
		short     StretchMode;  /* stretch mode for brushes */
		LPSTR     DitherBrush;  /* address of dither brush */
		LPSTR     HatchBrush;   /* address of hatched brush */
		short     Patterns;     /* number of fill patterns in use */

		/* items in the DEVMODE structure, devmode.h */
		char      DeviceName[NAME_LEN];
		short     orient;       /* orientation - portrait or landscape */
		short     color;        /* color or black & white */
		short     Res;          /* high med low resolution */
		short     Printmode;    /* letter memo draft */
		short     Option;       /* extra option */
		short     height;       /* paper height */
		short     width;        /* paper width */
		short     Stack;        /* paper stacker */
		short     rasterfonts;  /* allow raster fonts */
		short     spare12;      /*  */
		short     Dload;        /* fonts have been downloaded */
		short     graphics;     /* use printer's graphics commands */
		char      family[MAX_FAMILY]; /* font families */

		/* mini driver */
		short     MiniDrvUse;   /* used by mini driver only */
		long      lMiniDrvUse;  /* used by mini driver only */

		short     spare1;
		short     spare2;
		short     spare3;

		/* handles */
		HANDLE    PQ;           /* X priority queue */
		HANDLE    Heap;         /* string heap */
		HANDLE    hMd;          /* this module */
		HANDLE    hTrans;       /* translation table */
		HANDLE    hCmdTable;    /* command table */
		HANDLE    hCountry;     /* country tables */
		HANDLE    hFontTab;     /* font table */
		HANDLE    hMiniDrvUse;  /* for mini driver only */
		HANDLE    FontHandle[MAX_FONT_NUM + 1]; /* font metrics */

		short     Units[NUM_UNITS];
		char      Method[NUM_FN];
		char      Module[NUM_FN];

		/* commands */
		char      PlaceMarker;      /* place marker in commands */

		/* other */
		short     Page;       /* page number */
		short     Scale;      /* power of 2 scale factor  */
		short     TextCode;   /* text quality code */
		short     Copies;     /* number of copies */
		short     Nfonts;     /* number of font ID's used */
		short     Dfont_no;   /* DOWNLOAD font number */
		short     ECtl;       /* last escape control selected */
		long      spare10;
		long      spare9;
		short     spare8;
		short     spare7;
		short     spare6;
		short     spare5;
		short     spare4;
		unsigned  Tray;       /*  paper source */

		char      ModuleName[NAME_LEN];
		char      AppName[NAME_LEN];
		char      SoftName[30]; /* 1/9/89, Lin, Downfont paragraph name in Win.ini */

		/* used by control */
		char      Port[ NAME_LEN ]; /* output port name */

		/* band buffer */
		LPSTR     Bmp;              /* pointer to bitmap */

		/* temporary storage */
		char      Spool[ 1 ];       /* my spool buffer */

} DEVICE, far *LPDEVICE;

typedef DEVICE DEVICEHDR;


