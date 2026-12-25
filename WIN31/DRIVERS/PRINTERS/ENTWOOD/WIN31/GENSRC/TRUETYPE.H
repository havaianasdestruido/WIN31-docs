/*
 *  truetype.h
 *
 *  prototypes, defines and typedefs for TrueType support
 */

// high byte of dfType defines

#define TYPE_TRUETYPE	    0x0100	// font is truetype
#define TYPE_HEADERDOWN     0x0200	// header has been downloaded
#define TYPE_HAVEWIDTHS     0x0400	// width table has been generated
#define TYPE_SETCONTEXT     0x0800	// remember to set font context

#define PF_TT           0x20

#define GMEM_MODIFY     0x0080

#define NCHARS	256

#define CWGLYPHFLAGS (NCHARS/(8*sizeof(WORD)))

#define MAKEFIXED(n) ((LONG)(n)<<16)
#define FROMFIXED(n) HWORD(n)

#define ROT_PORT (0)       // rotation for portrait
#define ROT_LAND (900)     // rotation for landscape

#define HWORD(y)    ((short)(((DWORD)(y)>>16)&0xFFFF))
#define LVHWORD(l) (((WORD FAR *)&l)[1])
#define LVLWORD(l) (((WORD FAR *)&l)[0])

typedef LONG FIXED;

typedef WORD FAR * LPINT;

typedef BYTE huge * LPDIBITS;

typedef struct _pointfx
  {
    FIXED x;
    FIXED y;
  } POINTFX;

typedef struct _sizel
  {
    DWORD x;
    DWORD y;
  } SIZEL;

typedef struct _bitmapmetrics
  {
    SIZEL sizlExtent;
    POINTFX pfxOrigin;
    POINTFX pfxCharInc;
  } BITMAPMETRICS, FAR * LPBITMAPMETRICS;

typedef struct _ttfontinfo
  {
    WORD idFont;
    WORD rgfGlyphDown[CWGLYPHFLAGS];
    WORD rgwWidths[256];
  } TTFONTINFO, FAR * LPTTFONTINFO;

#define ISCHARDOWN(lpttfi,ch) (((lpttfi)->rgfGlyphDown[(ch)/16]) & (1 << ((ch)%16)))
#define SETCHARDOWN(lpttfi,ch) (((lpttfi)->rgfGlyphDown[(ch)/16]) |= (1 << ((ch)%16)))
#define CLRCHARDOWN(lpttfi,ch) (((lpttfi)->rgfGlyphDown[(ch)/16]) &= ~(1 << ((ch)%16)))

typedef struct _pclheader
{
  WORD    wHeaderSize;
  BYTE    bDummy1;
  BYTE    bFontType;
  WORD    wDummy2;
  WORD    wBaseLine;
  WORD    wCellWidth;
  WORD    wCellHeight;
  BYTE	  bOrientation;
  BYTE    bSpacing;
  WORD    wSymbolSet;
  WORD    wHMI;
  WORD    wHeight;
  WORD    wHeightX;
  BYTE    bWidthType;
  BYTE    bStyle;
  BYTE    bStrokeWeight;
  BYTE    bTypeFace;
  BYTE    bDummy3;
  BYTE    bSerifStyle;
  WORD    wDummy4;
  BYTE    bUnderlineDistance;
  BYTE    bUnderlineHeight;
  WORD    wTextHeight;
  WORD    wTextWidth;
  WORD    wFirstChar;
  WORD    wLastChar;
  BYTE    bPitchExtended;
  BYTE    bHeightExtended;
  WORD    wDummy7;
  WORD    wDummy8;
  WORD    wDummy9;
  char    cName [16];
} PCLHEADER;

typedef struct _charheader
{
  BYTE    bFormat;
  BYTE	  bContinuation;
  BYTE    bDescriptorSize;
  BYTE    bClass;
  BYTE    bOrientation;
  BYTE    bDummy1;
  WORD    wLeftOffset;
  WORD    wTopOffset;
  WORD    wWidth;
  WORD    wHeight;
  WORD    wDeltaX;
} CHARHEADER;

/* hppcl is a 68000 based thing and it uses that foul backwards word garbage
 * so here's a macro to take a correctly formatted number and hash it into
 * nonsense (ie, swap bytes)
 */
#define WHACKWORD(x)  (((WORD)(x)<<8) | ((WORD)(x)>>8))

/*
 *  GDI Engine exports
 */

WORD FAR PASCAL EngineRealizeFont(LPLOGFONT, LPTEXTXFORM, LPFONTINFO);
WORD FAR PASCAL EngineDeleteFont(LPFONTINFO);
WORD FAR PASCAL EngineEnumerateFont(LPSTR, FARPROC, DWORD);
WORD FAR PASCAL EngineGetCharWidth(LPFONTINFO,WORD,WORD,LPINT);
WORD FAR PASCAL EngineSetFontContext(LPFONTINFO,WORD);
WORD FAR PASCAL EngineGetGlyphBmp(HANDLE,LPFONTINFO,WORD,WORD,LPSTR,DWORD,LPBITMAPMETRICS);

/* internal TrueType utility functions
 */

void FAR PASCAL SelectTTFont(LPDEVICE, LPFONTINFO);
void FAR PASCAL DownloadCharacter(LPDEVICE, LPFONTINFO, BYTE);

LPSTR       far PASCAL lstrncpy(LPSTR, LPSTR, WORD);
LPSTR       far PASCAL lmemset( LPSTR, BYTE, WORD );

