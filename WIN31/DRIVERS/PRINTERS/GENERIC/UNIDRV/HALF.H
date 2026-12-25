#define BRUSH_XSIZE	8	// size of pattern brush
#define BRUSH_YSIZE	8

#define INTENSITY(r,g,b)	(BYTE)(((WORD)((r) << 2) + (r) + (WORD)((g) << 3) + (g) + (WORD)((b) << 1)) >> 4)
//#define RGB(r,g,b)		  ((DWORD)(((BYTE)(r)|((WORD)(g)<<8))|(((DWORD)(BYTE)(b))<<16)))
#define GetRValue(rgb)		((BYTE)(rgb))
#define GetGValue(rgb)		((BYTE)(((WORD)(rgb)) >> 8))
#define GetBValue(rgb)		((BYTE)((rgb)>>16))

// 8x8 53 lpi 45 deg dot from Urchley (classic 45 deg halftone)

#define DX_CLUSTER	8
#define DY_CLUSTER	8
#define SCREEN		dot_8x8_45

#define SCREENX(x)	(x & 0x07)

#define SCREENY(y)	(y & 0x07)

extern BYTE gCoarse8x8[DX_CLUSTER * DY_CLUSTER];
extern BYTE gFine8x8[64];
extern BYTE gLineArt8x8[32*8];
