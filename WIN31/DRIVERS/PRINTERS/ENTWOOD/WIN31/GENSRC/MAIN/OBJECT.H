/* contains structures for physical pens and brushes
   also contains defines for
   cbitblt
   coutput
   cpixel
   cscanlr
   ccolorinfo
   crealize
*/


/* four bit raster ops */
#define R2_BLACK        1
#define R2_NOTMERGEPEN  2
#define R2_MASKNOTPEN   3
#define R2_NOTCOPYPEN   4
#define R2_MASKPENNOT   5
#define R2_NOT          6
#define R2_XORPEN       7
#define R2_NOTMASKPEN   8
#define R2_MASKPEN      9
#define R2_NOTXORPEN   10
#define R2_NOP         11
#define R2_MERGENOTPEN 12
#define R2_COPYPEN     13
#define R2_MERGEPENNOT 14
#define R2_MERGEPEN    15
#define R2_WHITE       16


#define BLACK   0x000000
#define RED     0x0000ff
#define GREEN   0x00ff00
#define BLUE    0xff0000
#define CYAN    0xffff00
#define MAGENTA 0xff00ff
#define YELLOW  0x00ffff
#define WHITE   0xffffff

/* flags for stretchmode */
#define ODD        1
#define LARGE_DOTS 2
#define STRETCH_X  4
#define STRETCH_Y  8
#define DO_NOT_STRETCH_SOLID 0x10

#define BRUSH_Y_MASK 0x0f

typedef TEXTXFORM  far * LPTEXTXFORM;
typedef LOGFONT    far * LPLOGFONT;
typedef FONTINFO   far * LPFONTINFO;
typedef DRAWMODE   far * LPDRAWMODE;
typedef TEXTMETRIC far * LPTEXTMETRIC;
typedef LOGBRUSH   far * LPLOGBRUSH;
typedef LOGPEN     far * LPLOGPEN;
typedef BITMAP     far * LPBITMAP;

typedef char  BRUSH[8];
typedef BRUSH      far * LPBRUSH;

typedef struct
{
	short MonoBrush[16];
	char  style;
	char  hatch;
	long  color;
	short ColorBrush[3][16];
} PBRUSH, far *LPPBRUSH;

typedef struct
{
	WORD   style;
	PTTYPE width;
	long   color;
} PPEN, far *LPPPEN;

typedef struct
{
	short StretchMode;
	LPBRUSH DitherBrush;
	LPBRUSH HatchBrush;
} EXTRA, far *LPEXTRA;
