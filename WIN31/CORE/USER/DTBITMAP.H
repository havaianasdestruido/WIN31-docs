/***************************************************************************/
/*                                                                         */
/*  DTBITMAP.H								   */
/*                                                                         */
/*     Include File for Desktop Wallpapering.				   */
/*									   */
/***************************************************************************/

extern HBITMAP hbmWallpaper;	/* Bitmap that will be drawn on the desktop */
extern HANDLE  hpalWallpaper;   /* Pallette of the desktop bitmap */
extern WORD    wWallpaperStyle; /* Flags, how to draw said bitmap. */
extern POINT   ptDesktop;	/* Tileing, or center origin */

BOOL FAR PASCAL PaintDesktop(HDC hdc);

/* Valid flags for wWallpaperStyle. */
#define DTF_TILE      0x01	/* Tile the bitmap */
#define DTF_CENTER    0x00	/* Center the bitmap (default) */
#define DTF_NOPALETTE 0x04      /* Realize palette, otherwise match to default. */
#define DTF_NODISCARD 0x08	/* Make bitmap non discardable */
#define DTF_PMODE     0x10      /* Only display bitmap in PROT MODE */

#define BFT_ICON   0x4349   /* 'IC' */
#define BFT_BITMAP 0x4D42   /* 'BM' */
#define BFT_CURSOR 0x5450   /* 'PT' */

#define WIDTHBYTES(i)   ((i+31)/32*4)      // ULONG aligned !
#define MAXPAL          256                // max palette size, HACK
#define MAXSIZE         0x10000L           // max bitmap size in REAL mode

/* minimum bitmap size, in terms of screen size. */
/* ie: min. X size is 1/2 of total X device extent */
#define MINXSIZE    2
#define MINYSIZE    8
