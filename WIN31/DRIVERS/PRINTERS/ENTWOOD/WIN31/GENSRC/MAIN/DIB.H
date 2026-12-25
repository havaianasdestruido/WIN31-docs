// defines and structures for device independent bitmaps

#if 0
typedef struct tagBITMAPINFOHEADER{
	DWORD      biSize;
	DWORD      biWidth;
	DWORD      biHeight;
	WORD       biPlanes;
	WORD       biBitCount;

	DWORD      biCompression;
	DWORD      biSizeImage;
	DWORD      biXPelsPerMeter;
	DWORD      biYPelsPerMeter;
	DWORD      biClrUsed;
	DWORD      biClrImportant;
} BITMAPINFOHEADER;

typedef BITMAPINFOHEADER FAR *LPBITMAPINFOHEADER;

typedef struct
{
BYTE rgbBlue;
BYTE rgbGreen;
BYTE rgbRed;
BYTE rgbReserved;
} RGBQUAD;

typedef struct
{
BYTE rgbtBlue;
BYTE rgbtGreen;
BYTE rgbtRed;
} RGBTRIPLE;
#endif

typedef RGBQUAD FAR *LPRGBQUAD;
typedef RGBTRIPLE FAR *LPRGBTRIPLE;
typedef LPSTR LPBR;


#define RGB_BLACK 0L
#define RGB_WHITE 0x00FFFFFF

#define INTENSITY(r,g,b)    (BYTE)(((WORD)((r) * 30) + (WORD)((g) * 59) + (WORD)((b) * 11))/100)
#define RGB(r,g,b)      ((DWORD)(((BYTE)(r)|((WORD)(g)<<8))|(((DWORD)(BYTE)(b))<<16)))
#define GetRValue(rgb)      ((BYTE)(rgb))
#define GetGValue(rgb)      ((BYTE)(((WORD)(rgb)) >> 8))
#define GetBValue(rgb)      ((BYTE)((rgb)>>16))

/*  Ternary raster operations */
#define SRCCOPY         (DWORD)0x00CC0020 /* dest = source           */
#define SRCPAINT        (DWORD)0x00EE0086 /* dest = source OR dest       */
#define SRCAND          (DWORD)0x008800C6 /* dest = source AND dest      */
#define SRCINVERT       (DWORD)0x00660046 /* dest = source XOR dest      */
#define SRCERASE        (DWORD)0x00440328 /* dest = source AND (NOT dest )   */
#define NOTSRCCOPY      (DWORD)0x00330008 /* dest = (NOT source)         */
#define NOTSRCERASE     (DWORD)0x001100A6 /* dest = (NOT src) AND (NOT dest) */
#define MERGECOPY       (DWORD)0x00C000CA /* dest = (source AND pattern)     */
#define MERGEPAINT      (DWORD)0x00BB0226 /* dest = (NOT source) OR dest     */
#define PATCOPY         (DWORD)0x00F00021 /* dest = pattern          */
#define PATPAINT        (DWORD)0x00FB0A09 /* dest = DPSnoo           */
#define PATINVERT       (DWORD)0x005A0049 /* dest = pattern XOR dest     */
#define DSTINVERT       (DWORD)0x00550009 /* dest = (NOT dest)       */
#define BLACKNESS       (DWORD)0x00000042 /* dest = BLACK            */
#define WHITENESS       (DWORD)0x00FF0062 /* dest = WHITE            */

extern int display_pbrush_size;

// 8x8 53 lpi 45 deg dot from Urchley (classic 45 deg halftone)

#define DX_CLUSTER 8
#define DY_CLUSTER 8
#define SCREEN dot_8x8_45
#define SCREENX(x)  (x & 0x07)
#define SCREENY(y)  (y & 0x07)

