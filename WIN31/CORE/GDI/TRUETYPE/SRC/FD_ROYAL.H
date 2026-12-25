#define   PRIVATE       //???static

#define   ERROR -1
#define   OK     0

#define   PAGE_SIZE     (4*1024)

typedef struct _FONT	 *PFONT;
typedef struct _FC	 *PFC;
typedef (* TRACE_FUNC)(void *gs);

typedef struct _FONT /* fnt */
{
#ifndef WINDOWS
  unsigned	  uAccess;
  PFONT 	  pfntNext;
  PFC             pfcStart;
#endif
  SEL             *paSel;
  unsigned        cSizeTables;
  unsigned        cPages;
  ULONG           ulFileSize;
  ULONG           ulAdvanceWidthPos; // -1 == Do linear scaling
  ULONG           ulHdmxPos;
  unsigned        uHdmxSize;
  ULONG           ulVdmxPos;
  unsigned        uVdmxSize;
  int             fCvMac;
  unsigned        PlatformID;
  unsigned        SpecificID;
  unsigned        uLangageID;
  unsigned        sEmSquareSize;
  FUnit           xFontBoundMax;
  FUnit           yFontBoundMax;
  char            achFileName[0];
} FONT;

typedef struct
{
  unsigned char     ucEmY;
  unsigned char     ucEmX;
  unsigned char     aucInc [1];
} HDMXTABLE;

typedef struct
{
  unsigned short    Version;
  unsigned short    cbRecord;
  unsigned long     cbSizeRecord;
  HDMXTABLE         HdmxTable [0];
} HDMXHEADER;

typedef struct {
  unsigned short  Version;
  unsigned short  cGlyphs;
  unsigned char   PelsHeight[0];
} LTSHHEADER;

#define   CHECK_HFC(hfc)    //if (hfc == (HFC) -1L) return ERROR

/* following line does not make sense for Windows */
//#define   CHECK_HFC(hfc)    if (hfc == (HFC) -1L || !(MAKE_PFC (hfc))->uValid) return ERROR

  //
#if    (defined(M_I386) || defined(M_I86CM) || defined(M_I86LM))

#define   MAKE_PFONT(a)   (PFONT) (a)
#define   MAKE_PFC(a)     (PFC) (a)
#define   CLIENTID(a)     (ULONG) (a)
#define   MEM_A(a)        (void *) (a)

#else

#define   MAKE_PFONT(a)   ((PFONT)(USHORT)(ULONG)(a))
#define   MAKE_PFC(a)     ((PFC)(USHORT)(ULONG)(a))
#define   CLIENTID(a)     (ULONG)(USHORT)(a)
#define   MEM_A(a)        (void *)(USHORT) (ULONG)(a)

#endif

extern GLYPH far Unicode2Mac (int ch);
extern int far Mac2Lang (int i);

#define  UNICODE(fCvMac,ch) (!fCvMac ? (GLYPH) (ch) : Unicode2Mac (ch))
#define  CV_LANG(Id)  (pfnt->PlatformID == 0x300 ? (Id) : Mac2Lang (Id))


extern    unsigned        uHugeInc;


  // state of the font scaler
#define   FD_STATUS_SCAN       1
#define   FD_STATUS_BITMAPSIZE 2
#define   FD_STATUS_GRID_FIT   4
#define   FD_MORE_THAN_STRETCH 0x8000

  // Hidden flags
#define   FD_QUERY_NOHINT   0x8000

// fd_poly.c

unsigned FAR FillPolygon (PFC pfc, PBYTE pBuffer, unsigned cb);
unsigned FAR FillPolygon2 (PFC pfc, PBYTE pBuffer, unsigned cb);

// fd_fnt.c

voidPtr SfntReadFragment (long pSfnt, long offset, long length);
void ReleaseSFNT (voidPtr p);

#ifdef M_I386
  #define SfntReadFragmentFar   SfntReadFragment
#else
  char FAR * FAR SfntReadFragmentFar (long ulClientID, long offset, long length);
#endif



#ifndef min
#define min(a,b)    (((a) < (b)) ? (a) : (b))
#endif

#define RET_ERROR(lErrRet,PmErr,TYPE)	/* FdSetError (PmErr); */ return (TYPE) lErrRet


#define   LOWORD(l)           ((unsigned short)(l))
#define   HIWORD(l)           ((unsigned short)(((unsigned long)(l) >> 16) & 0xFFFF))

#ifdef	  M_I386

#define   MAKE_PTR(p,offset)  ((char *) p + offset)
#define   FSWAPL              SWAPL
#define   MAX_UINT            0xffffffff

#else

#define   MAKEULONG(l, h)     ((ULONG)(((USHORT)(l)) | ((ULONG)((USHORT)(h))) << 16))
#define   FD_MAKEP(sel,off)      ((char FAR *)MAKEULONG(off, sel))

#define   MAKE_PTR(p,offset)  FD_MAKEP((unsigned)((ULONG) p >> 16) + (USHORT) (((ULONG) offset + (USHORT)(ULONG) p) >> 16) * uHugeInc, (USHORT) offset + (USHORT)(ULONG) p)
#define   SELECTOROF(p)       (((PUSHORT)&(p))[1])

signed long FAR FSWAPL (unsigned long a);

#define   MAX_UINT            0xffff

#endif


// Renamed functions for the flat segment

#define   FDENTRY FAR pascal

#ifdef M_I386

#define   FDENTRY2	      FDENTRY

#ifndef   NO_XLAT_FDENTRY
  #define FdEnable            FdEnable32
  #define FdLoadFontFile      FdLoadFontFile32
  #define FdUnloadFontFile    FdUnloadFontFile32
  #define FdQueryFaces        FdQueryFaces32
  #define FdQueryMetrics      FdQueryMetrics32
  #define FdOpenFontContext   FdOpenFontContext32
  #define FdSetFontContext    FdSetFontContext32
  #define FdCloseFontContext  FdCloseFontContext32
  #define FdQueryFaceAttr     FdQueryFaceAttr32
  #define FdQueryCharAttr     _FdQueryCharAttr32

  #define FdClaimFontFile     FdClaimFontFile32
  #define FdConvertFontFile   FdConvertFontFile32
#endif

#else

#define   FDENTRY2	      FAR FDENTRY _loadds

#ifndef   NO_XLAT_FDENTRY
  #define FdEnable            FdEnable16
  #define FdLoadFontFile      FdLoadFontFile16
  #define FdUnloadFontFile    FdUnloadFontFile16
  #define FdQueryFaces        FdQueryFaces16
  #define FdQueryMetrics      FdQueryMetrics16
  #define FdOpenFontContext   FdOpenFontContext16
  #define FdSetFontContext    FdSetFontContext16
  #define FdCloseFontContext  FdCloseFontContext16
  #define FdQueryFaceAttr     FdQueryFaceAttr16
  #define FdQueryCharAttr     FdQueryCharAttr16
  #define Em2FontHeight       Em2FontHeight16
#endif

#endif

// exported entry points

LONG FDENTRY  FdEnable ();
HFF  FDENTRY  FdLoadFontFile (PSZ pszFileName, ULONG ulLangageID);
LONG FDENTRY  FdUnloadFontFile (HFF hff);
LONG FDENTRY  FdQueryFaces (HFF hff, ULONG ulOffset, PBYTE pifim, ULONG cMetricLen, ULONG cFontCount, ULONG cStart);
LONG FDENTRY  FdQueryMetrics (HFF hff, ULONG ulTable, ULONG ulStart, PBYTE pb, ULONG cb);
HFC  FDENTRY  FdOpenFontContext(HFF hff, ULONG ulFont);
LONG FDENTRY  FdSetFontContext(HFC hfc, PCONTEXTINFO pci);
LONG FDENTRY  FdCloseFontContext(HFC hfc);
LONG FDENTRY  FdQueryFaceAttr (HFC hfc, ULONG iQuery, PBYTE pBuffer, ULONG cb, PGLYPH pagi, GLYPH giStart);
LONG FDENTRY  FdQueryCharAttr (HFC hfc, PCHARATTR pcat, PBITMAPMETRICS pbmm);
LONG FDENTRY  Em2FontHeight (HFF hff, short ResX, short ResY, int EM);

extern PSZ pszLFD;
PSZ FAR FdLoadFontData (PFONT pfnt);

LONG FDENTRY2 FdClaimFontFile (PSZ pszFileName);
LONG FDENTRY2 FdConvertFontFile (PSZ pszSrc, PSZ pszDestDir, PSZ pszName);


// Inline functions

#ifndef M_I386
char * _cdecl strcpy(char FAR *, const char FAR *);
int    _cdecl strcmp(const char FAR *, const char FAR *);
unsigned _cdecl strlen(const char FAR *);
char * _cdecl strcat(char FAR *, const char FAR *);
void * _cdecl memcpy(void FAR *, const void FAR *, unsigned);
void * _cdecl memset(void FAR *, int, unsigned);

#endif

