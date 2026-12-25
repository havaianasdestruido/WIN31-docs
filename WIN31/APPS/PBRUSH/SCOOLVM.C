/****************************Module*Header******************************\
* Module Name: scoolvm.c                                                *
*                                                                       *
*                                                                       *
*                                                                       *
* Created: 1989                                                         *
*                                                                       *
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
*                                                                       *
* A general description of how the module is used goes here.            *
*                                                                       *
* Additional information such as restrictions, limitations, or special  *
* algorithms used if they are externally visible or effect proper use   *
* of the module.                                                        *
\***********************************************************************/

/*----------------------------------------------*/
/*                  INCLUDE FILES               */
/*----------------------------------------------*/
#include   <windows.h>
#include   "vbm.h"

/*----------------------------------------------*/
/*                  GLOBAL DEFINES              */
/*----------------------------------------------*/

#define STATIC static

#define     PRIVATE STATIC NEAR PASCAL
#define        PUBLIC  FAR PASCAL

#define    REGISTER    register

/* Uncomment next line to force Multiple Bands */
// #define FORCEBANDS 1

/* Uncomment next line to force FailSafe reads/writes */
// #define FORCEFAILSAFE 1

/* GlobalAlloc flags for bands */
#define    VHND        (GMEM_DISCARDABLE | GMEM_MOVEABLE | GMEM_NOTIFY)

/* status flags for fStatus field of BHND structure */
#define    MEMDIRTY    1     /* band has been written to */
#define    CACHEDIRTY  2     /* cache has been written to */
#define    BACKGROUND  4     /* band contains background color */
#define    BEENDISC    8     /* band has been discarded but not freed */

#define    MAXBANDSIZE     32768L          /* maximum band size in bytes */

#define    NRESIDENTBANDS  10              /* minimum # bands we want to 
                                           ** keep in memory at once.  This
                                           ** is not currently enforced in
                                           ** any way.  It is used in the
                                           ** band size calculation.
                                           */

#define    OVERCOMMIT  4                   /* overcommit factor.  Any bitmap
                                           ** that is bigger than free memory
                                           ** times overcommit size is 
                                           ** rejected.
                                           */

#define    MAXPATHLEN  (64 + 13)           /* maximum length of path plus
                                           ** filename (and NULL terminator)
                                           */

#define    DDBALIGN    2                   /* # bytes device-dependent 
                                           ** bitmaps aligned on
                                           */

/* Macros to translate between the cache DC and the virtual handle.
** Note: This code assumes that all moveable Windows handles are EVEN and 
** uses ODD handles to represent virtual bitmaps.
*/
#define    HDCtoVBM(x) ((x) - 1)
#define    VBMtoHDC(x) ((x) + 1)
#define    IsVBM(x)    ((x) & 1)

/* convert bits to bytes, aligning to an al-byte boundary */
#define    BiToByAl(bi,al) (((bi)+(al)*8-1)/((al)*8)*(al))

/* return x, s.t.  min <= x <= max */
#define    minmax(x,minv,maxv) (min(max(x, minv), maxv))

/*----------------------------------------------*/
/*                TYPE DEFINITIONS              */
/*----------------------------------------------*/

/* structure for a band handle */
typedef struct tagBHND {
   short   fStatus;        /* status of band (dirty/clean) */
   HANDLE  hBand;          /* Global memory handle to bit buffer */
} BHND;
typedef BHND NEAR *PBHND;
typedef BHND FAR *LPBHND;

/* structure for a Virtual bitmap descriptor (VBMD) */
typedef struct tagVBMD {
   HANDLE  hVBM;           /* virtual bitmap handle */
   HANDLE  hCacheBM;       /* handle to bitmap cache */
   PBHND   pMemTable;      /* handle to bit buffer memory table */

   short   nBands;         /* # bands virtual bitmap is broken into */
   short   nBandHeight;    /* # scanlines in a band */
   short   nCurrentBand;   /* index of band currently in bitmap cache */
   DWORD   dwBandSize;     /* size in bytes of a bit buffer */
   DWORD   dwBkgdColor;    /* RGB color to use for background color;
                           ** -1L means don't initialize to anything.
                           */

   OFSTRUCT ofSwapFile;    /* swap file open struct */

   BOOL    bMono;          /* is this a monochrome bitmap? */

   int     Width;          /* dimensions of bitmap */
   int     Height;
   BYTE    Bpp;
   BYTE    Planes;

} VBMD;
typedef VBMD NEAR *PVBMD;
typedef VBMD FAR *LPVBMD;

/* structure for contents of bit buffer */
typedef struct tagBITS {
   PVBMD   pOwner;         /* pointer to associated VBMD */
   PBHND   pMemTable;      /* pointer to associated band table entry */
   char    lpBits[1];      /* placeholder for bit buffer */
} BITS;
typedef BITS NEAR *PBITS;
typedef BITS FAR *LPBITS;

typedef struct tagCLIPSTRUCT {
   HDC     hDC;
   PVBMD   pDesc;

   int     left;
   int     top;
   int     width;
   int     height;
   int     nScansLeft;

   DWORD   dwOldOrigin;

   BOOL    bActive;
   } CLIPSTRUCT;
typedef CLIPSTRUCT NEAR *PCLIPSTRUCT;
typedef CLIPSTRUCT FAR *LPCLIPSTRUCT;

/*----------------------------------------------*/
/*                  GLOBAL VARIABLES            */
/*----------------------------------------------*/

STATIC short   nVBMs       = 0;        /* # of virtual bitmaps */

STATIC HANDLE  hScanBuffer = NULL;     /* handle to "fail safe" bit buffer */
STATIC HBITMAP hScanBM     = NULL;     /* handle to "fail safe" bitmap */

STATIC PVBMD   pVDescTable = NULL;     /* pointer to VBM descriptor table */

STATIC VBMD    vBM;

/*----------------------------------------------*/
/*           PRIVATE FUNCTION PROTOTYPES        */
/*----------------------------------------------*/
DWORD PRIVATE TotalMemoryAvailable(void);
BOOL  PRIVATE InitBandTable(PVBMD pDesc);
BOOL  PRIVATE InitBitmapCache(PVBMD pDesc, int Width, int Height, 
                              BYTE Planes, BYTE Bpp);
BOOL  PRIVATE ComputeBandDimensions(PVBMD pDesc, int Width, int Height, 
                                    BYTE Planes, BYTE Bpp);
void  PRIVATE DeleteBitmapCache(PVBMD pDesc);
void  PRIVATE DeleteBandTable(PVBMD pDesc);
BOOL  PRIVATE InitSwapFile(REGISTER PVBMD pDesc);
void  PRIVATE DeleteSwapFile(REGISTER PVBMD pDesc);
int   PRIVATE GetSwapFileHandle(PVBMD pDesc);
int   PRIVATE FindDescriptor(HANDLE hVBM);
BOOL  PRIVATE PutBandInCache(PVBMD pDesc, short nBand);
BOOL  PRIVATE SaveCacheBand(PVBMD pDesc);
BOOL  PRIVATE FailSafeRead(PVBMD pDesc, int fh, short nBand);
BOOL  PRIVATE FailSafeWrite(REGISTER PVBMD pDesc);
void  PRIVATE InitClip(LPCLIPSTRUCT lpClip, HANDLE hBitmap, int left, int top,
                       int width, int height);
int   PRIVATE AdvanceClip(LPCLIPSTRUCT lpClip, int nScans, BOOL bDirty);

extern NEAR PASCAL _lunlink(LPSTR lpFilename);

/*----------------------------------------------*/
/*                     DEBUG ROUTINES           */
/*----------------------------------------------*/
#ifdef DEBUG
STATIC int _errnum = 0;

STATIC void NEAR PrintError(LPSTR func)
{
   char msg[80];

   wsprintf(msg, "%s: failed on error%d:\r\n", func, _errnum);
   OutputDebugString(msg);

   _errnum = 0;
}

#define    INCERRNUM   ++_errnum

#else

#define    PrintError(func)
#define    INCERRNUM

#endif

/*----------------------------------------------*/
/*                    PUBLIC ROUTINES           */
/*----------------------------------------------*/

/* Create a virtual bitmap with the specified dimensions.  The lpBits field
** is ignored and exists to maintain parameter compatibility with the
** analogous GDI call.  The bitmap is initialized to random contents.
**
** Return value: handle to the virtual bitmap if successful.  NULL if the
** bitmap could not be allocated.
*/
DWORD PUBLIC VCreateBitmap(int nWidth, int nHeight, BYTE nPlanes, 
                           BYTE nBitCount, DWORD dwBkgd)
{
   REGISTER PVBMD pDesc;
   WORD  errcode;

   /* assume any error is memory related (almost everything is) */
   errcode = VBM_NOMEMSPACE;

   /* save background color */
   vBM.dwBkgdColor = dwBkgd;

   /* determine band dimensions */
   if (!ComputeBandDimensions(&vBM, nWidth, nHeight, nPlanes, nBitCount))
       goto error1;

   /* allocate bitmap cache */
   if (!InitBitmapCache(&vBM, nWidth, nHeight, nPlanes, nBitCount))
       goto error1;

   /* if we have more than one band allocate band table */
   if (vBM.nBands > 1) {
       if (!InitBandTable(&vBM))
           goto error2;

       if (!InitSwapFile(&vBM)) {
           errcode = VBM_NODISKSPACE;
           goto error3;
       }
   }

   /* grow the descriptor table by 8 if it is full */
   if (!(nVBMs & 7)) {
       if (nVBMs)
           pDesc = (PVBMD) LocalReAlloc((HANDLE) pVDescTable,
                                              (nVBMs + 8) * sizeof(VBMD),
                                              LPTR);
       else
           pDesc = (PVBMD) LocalAlloc(LPTR, 8 * sizeof(VBMD));

       if (pDesc)
           pVDescTable = pDesc;
       else
           goto error4;
   }

   /* insert new bitmap into descriptor table s.t. table is sorted in
   ** ascending handles.
   */
   pVDescTable[nVBMs++] = vBM;

   if (nVBMs > 1) {
       /* use one iteration of insertion sort ... */

       if (vBM.hVBM < pVDescTable->hVBM) {
           /* we know vBM belongs in first entry so shift array right 
           ** and insert vBM in first slot 
           */
           for (pDesc = pVDescTable + nVBMs - 1; pDesc > pVDescTable; --pDesc)
               *pDesc = pDesc[-1];
       } else {
           /* we know vBM belongs after first element so we know search
           ** will terminate before we hit the first element.  This allows
           ** us to remove the pDesc > pVDescTable condition in the search
           ** loop.
           */
           for (pDesc = pVDescTable + nVBMs - 1; pDesc[-1].hVBM > vBM.hVBM;
                --pDesc)
               *pDesc = pDesc[-1];
       }
       *pDesc = vBM;

   } else
       pDesc = pVDescTable;

   return MAKELONG(vBM.hVBM, 0);

error4:
   INCERRNUM;

   DeleteSwapFile(&vBM);

error3:
   INCERRNUM;

   DeleteBandTable(&vBM);

error2:
   INCERRNUM;

   DeleteBitmapCache(&vBM);

error1:
   INCERRNUM;

   return MAKELONG(NULL, errcode);
}

/* Retrieves the HDC of the bitmap cache associated with a virtual bitmap,
** allowing an application to select brushes, palettes, colors, etc. into
** a virtual bitmap.
*/
HDC PUBLIC GetVCacheDC(HVBM hVBM)
{
#ifdef DEBUG
   if (FindDescriptor(hVBM) < 0)
       return NULL;
#endif

   return VBMtoHDC(hVBM);
}

/* Creates a bit pattern on the specified virtual bitmap, analogous
** to PatBlt().  
*/
BOOL PUBLIC VPatBlt(HVBM hVBM, int X, int Y, int nWidth, int nHeight,
                    DWORD dwROP)
{
   int         nDescIndex, nScans;
   PVBMD       pDesc;
   HDC         hDC;
   DWORD       rgbBk, rgbFg;
   CLIPSTRUCT  Clip;

   if (!IsVBM(hVBM))
       return PatBlt(hVBM, X, Y, nWidth, nHeight, dwROP);

   nDescIndex = FindDescriptor(hVBM);
   if (nDescIndex < 0)
       return FALSE;

   pDesc = pVDescTable + nDescIndex;
   hDC = VBMtoHDC(hVBM);

   if (pDesc->bMono) {
       rgbBk = SetBkColor(hDC, RGB(255,255,255));
       rgbFg = SetTextColor(hDC, RGB(0,0,0));
   }

   if (pDesc->nBands == 1) 
       PatBlt(hDC, X, Y, nWidth, nHeight, dwROP);
   else {
       InitClip(&Clip, hVBM, X, Y, nWidth, nHeight);

       nScans = 0;
       while (nScans = AdvanceClip(&Clip, nScans, TRUE)) {
           PatBlt(hDC, Clip.left, Clip.top, Clip.width, nScans, dwROP);
       }
   }

   if (pDesc->bMono) {
       SetBkColor(hDC, rgbBk);
       SetTextColor(hDC, rgbFg);
   }

   return TRUE;
}

/* Moves a bitmap from the source device to the destination device,
** one or both of which may be a virtual bitmap.  The functionality
** is analogous to BitBlt().
*/
BOOL PUBLIC VBitBlt(HANDLE hDest, int X, int Y, int nWidth, int nHeight,
                    HANDLE hSrc, int XSrc, int YSrc, 
                    DWORD dwROP)
{
   int         nDescIndex;
   int         nScans, nScansD, nScansS; 
   PVBMD       pDescD, pDescS;
   HDC         hDCD, hDCS;
   DWORD       rgbBk, rgbFg;
   CLIPSTRUCT  ClipD, ClipS;
   BOOL        bMono, bBitBlt;

   if(X < 0) {
      nWidth += X;
      XSrc -= X;
      X = 0;
   }
   if(Y < 0) {
      nHeight += Y;
      YSrc -= Y;
      Y = 0;
   }
   if(XSrc < 0) {
      nWidth += XSrc;
      X -= XSrc;
      XSrc = 0;
   }
   if(YSrc < 0) {
      nHeight += YSrc;
      Y -= YSrc;
      YSrc = 0;
   }
   if(nWidth < 1 || nHeight < 1)
      return 0;

   bBitBlt = TRUE;
   if (IsVBM(hDest)) {
       nDescIndex = FindDescriptor(hDest);
       if (nDescIndex < 0)
           return FALSE;
       pDescD = pVDescTable + nDescIndex;
       hDCD = VBMtoHDC(hDest);
       bBitBlt = FALSE;
   } else {
       hDCD = hDest;
   }

   if (IsVBM(hSrc)) {
       nDescIndex = FindDescriptor(hSrc);
       if (nDescIndex < 0)
           return FALSE;
       pDescS = pVDescTable + nDescIndex;
       hDCS = VBMtoHDC(hSrc);
       bBitBlt = FALSE;
       bMono = pDescS->bMono;
   } else {    
       hDCS = hSrc;
       bMono = (GetDeviceCaps(hDCS, NUMCOLORS) == 2);
   }

   if (bMono) {
       rgbBk = SetBkColor(hDCS, RGB(255,255,255));
       rgbFg = SetTextColor(hDCS, RGB(0,0,0));
   }

   if (bBitBlt) 
       BitBlt(hDCD, X, Y, nWidth, nHeight, 
              hDCS, XSrc, YSrc,
              dwROP);
   else {
       InitClip(&ClipD, hDest, X, Y, nWidth, nHeight);
       InitClip(&ClipS, hSrc, XSrc, YSrc, nWidth, nHeight);

       nScans = 0;
       do {
           nScansD = AdvanceClip(&ClipD, nScans, TRUE);
           nScansS = AdvanceClip(&ClipS, nScans, FALSE);

           nScans = min(nScansS, nScansD);

           if (nScans)
               BitBlt(hDCD, ClipD.left, ClipD.top, ClipD.width, nScans, 
                      hDCS, ClipS.left, ClipS.top,
                      dwROP);
       } while (nScans);
   }

   if (bMono) {
       SetBkColor(hDCS, rgbBk);
       SetTextColor(hDCS, rgbFg);
   }

   return TRUE;
}

/* Moves a bitmap from the source device to the destination device, 
** stretching or shrinking as necessary.  One or both of the devices
** may be a virtual bitmap.  The functionality is analogous to
** StretchBlt().
*/
BOOL PUBLIC VStretchBlt(HANDLE hDest, int X, int Y, int nWidth, int nHeight,
                        HANDLE hSrc, int XSrc, int YSrc, 
                        int nSrcWidth, int nSrcHeight,
                        DWORD dwROP)
{
   int         nDescIndex;
   int         nScans, nScansD, nScansS; 
   int         nTotalD, nTotalS, temp;
   PVBMD       pDescD, pDescS;
   HDC         hDCD, hDCS;
   DWORD       rgbBk, rgbFg;
   CLIPSTRUCT  ClipD, ClipS;
   BOOL        bMono, bStretchBlt;

   /* shield out heights of 0 (that is, unless we LIKE Divide by 0's...) */
   if (nHeight < 1 || nSrcHeight < 1)
       return FALSE;

   bStretchBlt = TRUE;
   if (IsVBM(hDest)) {
       nDescIndex = FindDescriptor(hDest);
       if (nDescIndex < 0)
           return FALSE;
       pDescD = pVDescTable + nDescIndex;
       hDCD = VBMtoHDC(hDest);
       bStretchBlt = FALSE;
   } else {
       hDCD = hDest;
   }

   if (IsVBM(hSrc)) {
       nDescIndex = FindDescriptor(hSrc);
       if (nDescIndex < 0)
           return FALSE;
       pDescS = pVDescTable + nDescIndex;
       hDCS = VBMtoHDC(hSrc);
       bStretchBlt = FALSE;
       bMono = pDescS->bMono;
   } else {    
       hDCS = hSrc;
       bMono = (GetDeviceCaps(hDCS, NUMCOLORS) == 2);
   }

   if (bMono) {
       rgbBk = SetBkColor(hDCD, RGB(255,255,255));
       rgbFg = SetTextColor(hDCD, RGB(0,0,0));
   }

   if (bStretchBlt) 
       StretchBlt(hDCD, X, Y, nWidth, nHeight, 
                  hDCS, XSrc, YSrc, nSrcWidth, nSrcHeight,
                  dwROP);
   else {
       InitClip(&ClipD, hDest, X, Y, nWidth, nHeight);
       InitClip(&ClipS, hSrc, XSrc, YSrc, nSrcWidth, nSrcHeight);

       nScansD = nScansS = nTotalD = nTotalS = 0;
       do {
           nScansD = AdvanceClip(&ClipD, nScansD, TRUE);
           nScansS = AdvanceClip(&ClipS, nScansS, FALSE);

           nScans = LOWORD(((long) (nTotalD + nScansD) * nSrcHeight
                 + nHeight - 1) / nHeight) - nTotalS;

/* WARNING: This is going to need more work for extreme cases. */
           if (nScans < nScansS) {
               nScansS = nScans;
               nTotalS += nScansS;
           } else {
               nTotalS += nScansS;
               temp = LOWORD(((long) nTotalS * nHeight) / nSrcHeight) - nTotalD;
               if (nScansD > temp)
                   nScansD = temp;
           }
           nTotalD += nScansD;

           if (nScansS && nScansD)
               StretchBlt(hDCD, ClipD.left, ClipD.top, ClipD.width, nScansD, 
                          hDCS, ClipS.left, ClipS.top, ClipS.width, nScansS,
                          dwROP);
       } while (nScansS || nScansD);
   }

   if (bMono) {
       SetBkColor(hDCD, rgbBk);
       SetTextColor(hDCD, rgbFg);
   }

   return TRUE;
}

/* Removes a virtual bitmap and the associated bookeeping from memory */
BOOL PUBLIC VDeleteObject(HVBM hVBM)
{
   int nDescIndex;
   PVBMD pDesc;

   if (IsVBM(hVBM))
       nDescIndex = FindDescriptor(hVBM);
   else
       return DeleteObject(hVBM);

   /* make sure hVBM is a virtual bitmap */
   if (nDescIndex < 0)
       return FALSE;

   /* remove all the storage associated with the bitmap */
   pDesc = pVDescTable + nDescIndex;
   if (pDesc->nBands > 1) {
       DeleteSwapFile(pDesc);
       DeleteBandTable(pDesc);
   }
   DeleteBitmapCache(pDesc);

   /* if we are deleting the last virtual bitmap, remove global storage too */
   if (!--nVBMs) {
       GlobalFree(hScanBuffer);
       hScanBuffer = NULL;
       LocalFree((HANDLE) pVDescTable);
       pVDescTable = NULL;
       DeleteObject(hScanBM);
       hScanBM = NULL;
   } else {
       /* remove hVBM from descriptor list */
       while (nDescIndex++ < nVBMs) {
           *pDesc = pDesc[1];
           ++pDesc;
       }
   }

   return TRUE;
}

/*----------------------------------------------*/
/*                    PRIVATE ROUTINES          */
/*----------------------------------------------*/

DWORD PRIVATE TotalMemoryAvailable(void)
{
   DWORD dwWinFlags, cbFree, cbAboveLine;
   BOOL bEMS;

	dwWinFlags = GetWinFlags();

	/* Are we running on an EMS System? */
	bEMS = (BOOL) (dwWinFlags & (WF_LARGEFRAME | WF_SMALLFRAME));

	/* Get the number of free bytes below the line. */
	cbFree = GetFreeSpace(GMEM_NOT_BANKED);

	if (bEMS) {
	   /* Get the number of free bytes above the line. */
	   cbAboveLine = GetFreeSpace(0);
	   cbFree += cbAboveLine;
	}

#ifdef DEBUG
   {
       char s[40];

       wsprintf(s, "Total Memory = %ld\r\n", cbFree);
       OutputDebugString(s);
   }
#endif

   return cbFree;
}

/* Fill in dwBandSize, nBands, nBandHeight fields. */
BOOL PRIVATE ComputeBandDimensions(REGISTER PVBMD pDesc, 
                                   int Width, int Height, 
                                   BYTE Planes, BYTE Bpp)
{
   DWORD dwImageSize, dwScanSize, dwBandSize, dwMemFree;
   short nBandHeight, nBands;


   /* compute size of scan line and image, resp., in bytes */
   dwScanSize = BiToByAl((WORD)Width * (WORD)Bpp, DDBALIGN) * (WORD)Planes;
   dwImageSize = dwScanSize * (WORD)Height;

   /* get amount of memory currently free */
   dwMemFree = TotalMemoryAvailable();

   /* if image is bigger than our overcommit size then bail */
   if (dwImageSize > dwMemFree * OVERCOMMIT)
       return FALSE;

   /* if image fits in less than one quarter of available memory, 
   ** use one band.
   */
#ifdef FORCEBANDS
   if (0) {
#else
   if (dwImageSize < (dwMemFree >> 2)) {
#endif
       dwBandSize = dwImageSize;
       nBandHeight = Height;
       nBands = 1;
   } else { 
       /* compute band size s.t. NRESIDENTBANDS fit in 1/2 of avail. mem. */
       dwBandSize = dwMemFree / (4 * NRESIDENTBANDS);
       dwBandSize = minmax(dwBandSize, dwScanSize, MAXBANDSIZE);
       nBandHeight = LOWORD(dwBandSize / dwScanSize);
       nBands = (Height + nBandHeight - 1) / nBandHeight;
   }

   pDesc->dwBandSize = dwBandSize;
   pDesc->nBandHeight = nBandHeight;
   pDesc->nBands = nBands;
   pDesc->bMono = (Planes == 1 && Bpp == 1);
   pDesc->Width = Width;
   pDesc->Height = Height;
   pDesc->Planes = Planes;
   pDesc->Bpp = Bpp;

   return TRUE;
}

/* Build bitmap cache.  Returns success. */
BOOL PRIVATE InitBitmapCache(REGISTER PVBMD pDesc, int Width, int Height, 
                             BYTE Planes, BYTE Bpp)
{
   HDC hDC;
   HBITMAP hBitmap, hBM;
   HBRUSH hBrush, hOldBrush;
   DWORD dwScanSize;
   HANDLE hScan;

   if (!(hDC = CreateCompatibleDC(NULL)))
       goto error1;

   if (!(hBitmap = CreateBitmap(Width, pDesc->nBandHeight, 
                                (BYTE) Planes, (BYTE) Bpp, NULL)))
       goto error2;

   if (!SelectObject(hDC, hBitmap))
       goto error3;

   /* make sure global bit buffer is big enough to hold one scanline */
   dwScanSize = BiToByAl((WORD)Width * (WORD)Bpp, DDBALIGN) * (WORD)Planes;
   if (hScanBuffer) {
       if (dwScanSize > GlobalSize(hScanBuffer)) {
           hScan = GlobalReAlloc(hScanBuffer, dwScanSize, GMEM_MOVEABLE);
           hBM = CreateBitmap(Width, 1, Planes, Bpp, NULL);
           if (hScan && hBM) 
               DeleteObject(hScanBM);
       } else {
           hScan = hScanBuffer;
           hBM = hScanBM;
       }
   } else {
       hScan = GlobalAlloc(GHND | GMEM_DDESHARE, dwScanSize);
       hBM = CreateBitmap(Width, 1, Planes, Bpp, NULL);
   }

   /* make sure we have a bit buffer */
   if (hScan && hBM) {
       hScanBuffer = hScan;
       hScanBM = hBM;
   } else 
       goto error4;

   pDesc->hVBM = HDCtoVBM(hDC);
   pDesc->hCacheBM = hBitmap;
   pDesc->nCurrentBand = 0;

   /* fill cache with background color (if initialization requested) */
   if (pDesc->dwBkgdColor >= 0) {
       hBrush = CreateSolidBrush(pDesc->dwBkgdColor);
       if (hBrush) {
           hOldBrush = SelectObject(hDC, hBrush);
           PatBlt(hDC, 0, 0, pDesc->Width, pDesc->nBandHeight, PATCOPY);
           if (hOldBrush)
               SelectObject(hDC, hOldBrush);
           DeleteObject(hBrush);
       }
   }

   return TRUE;

error4:
   INCERRNUM;

   if (hScan && !hScanBuffer)
       GlobalFree(hScan);

   if (hBM && hBM != hScanBM)
       DeleteObject(hBM);

error3:
   INCERRNUM;

   DeleteObject(hBitmap);

error2:
   INCERRNUM;

   DeleteDC(hDC);

error1:
   INCERRNUM;

   PrintError("InitBitmapCache");
   return FALSE;
}

/* Remove bitmap cache. */
void PRIVATE DeleteBitmapCache(PVBMD pDesc)
{
   DeleteDC(VBMtoHDC(pDesc->hVBM));
   DeleteObject(pDesc->hCacheBM);
}

/* Build bitmap band structures.  Assumes ComputeBandDimensions() has
** been called for pDesc.  Returns success.
*/
BOOL PRIVATE InitBandTable(REGISTER PVBMD pDesc)
{
   REGISTER PBHND pMemTable;
   short nBands;

   nBands = pDesc->nBands;

   if (!(pMemTable = (PBHND) LocalAlloc(LPTR, nBands * sizeof(BHND))))
       return FALSE;

   pDesc->pMemTable = pMemTable;

   /* Allocate the bands */
   while (nBands--) {
       /* All bands start out with background color, not present */
       pMemTable->fStatus = (pDesc->dwBkgdColor < 0) ? 0 : BACKGROUND;
       pMemTable->hBand   = NULL;
       ++pMemTable;
   }

   return TRUE;
}

/* Remove band table */
void PRIVATE DeleteBandTable(REGISTER PVBMD pDesc)
{
   REGISTER PBHND pMemTable;
   short nBands;

   pMemTable = pDesc->pMemTable;
   nBands = pDesc->nBands;

   while (nBands--) {
       if (pMemTable->hBand) 
           GlobalFree(pMemTable->hBand);
       ++pMemTable;
   }

   LocalFree((HANDLE) pDesc->pMemTable);
}

BOOL PRIVATE InitSwapFile(REGISTER PVBMD pDesc)
{
   int fh;
   char pszSwapFileName[MAXPATHLEN];
   BOOL bSuccess = TRUE;
   DWORD dwScanSize;

   GetTempFileName(GetTempDrive(0) - 'A' + 1, "cvm", 0, pszSwapFileName);
   fh = OpenFile(pszSwapFileName, &pDesc->ofSwapFile, 
                 OF_CREATE | OF_READWRITE
#ifdef DEBUG
                 | OF_SHARE_EXCLUSIVE
#endif
                );

   if (fh != -1) {
      if (_lwrite(fh, (LPSTR) &dwScanSize, sizeof(dwScanSize)) 
               != sizeof(dwScanSize)) {
         bSuccess = FALSE;
         goto bail;
      }

      dwScanSize = pDesc->dwBandSize * pDesc->nBands;

      if (_llseek(fh, dwScanSize, 0) != dwScanSize) {
         bSuccess = FALSE;
         goto bail;
      }

      if (_lwrite(fh, (LPSTR) &dwScanSize, sizeof(dwScanSize)) 
               != sizeof(dwScanSize)) {
         bSuccess = FALSE;
         goto bail;
      }
bail:
       _lclose(fh);
   } else
       bSuccess = FALSE;

   if (!bSuccess)
       _lunlink(pszSwapFileName);

   return bSuccess;
}


void PRIVATE DeleteSwapFile(REGISTER PVBMD pDesc)
{
   _lunlink(pDesc->ofSwapFile.szPathName);
}

int PRIVATE GetSwapFileHandle(REGISTER PVBMD pDesc)
{
   return OpenFile(NULL, &pDesc->ofSwapFile, OF_REOPEN | OF_READWRITE
#ifdef DEBUG
 | OF_SHARE_EXCLUSIVE
#endif
                  );
}

int PRIVATE FindDescriptor(HANDLE hVBM)
{
   REGISTER PVBMD pDesc;

   /* if handle is less than first descriptor we know it is invalid since
   ** table is sorted by ascending handles. 
   */
   if (pVDescTable->hVBM > hVBM || nVBMs < 1)
       return -1;

   for (pDesc = pVDescTable + nVBMs - 1; pDesc->hVBM > hVBM; --pDesc)
       ;

   return (pDesc->hVBM == hVBM) ? (pDesc - pVDescTable) : -1;
}


/* Global notify procedure for bands.  KERNEL calls this routine before
** discarding a band, giving us a chance to save the band to disk if it
** is dirty.  The band will be discarded if we return TRUE, retained in
** memory if we return FALSE.  
**
** Note: The only error that can occur in this routine is the disk open/write
**       fails.  In this case we instruct KERNEL NOT to discard the
**       band (no data is lost.)  In the future this routine may want
**       to keep track of how often disk writes fail and notify the user
**       if this number becomes too high.
*/
BOOL FAR PASCAL DiscardBand(HANDLE hMem)
{
   REGISTER PVBMD   pDesc;
   REGISTER PBHND   pMemFlags;

   LPBITS  lpBand;
   DWORD   dwOffset;
   int     fh;

   lpBand = (LPBITS) GlobalLock(hMem);

   pMemFlags = lpBand->pMemTable;
   if (pMemFlags->fStatus & MEMDIRTY) {
       pDesc = lpBand->pOwner;

       if ((fh = GetSwapFileHandle(pDesc)) == -1)
           goto error1;

       dwOffset = (pMemFlags - pDesc->pMemTable) * pDesc->dwBandSize;
       if (_llseek(fh, dwOffset, 0) != dwOffset) 
           goto error2;

       if (_lwrite(fh, (LPSTR) lpBand->lpBits, LOWORD(pDesc->dwBandSize)) 
               != LOWORD(pDesc->dwBandSize))
           goto error2;

       _lclose(fh);
   }

   pMemFlags->fStatus &= ~MEMDIRTY;
   pMemFlags->fStatus |= BEENDISC;

   GlobalUnlock(hMem);
   return TRUE;

error2:
   INCERRNUM;

   _lclose(fh);      

error1:
   INCERRNUM;

   GlobalUnlock(hMem);

   PrintError("DiscardBand");

   return FALSE;
}

BOOL PRIVATE PutBandInCache(REGISTER PVBMD pDesc, short nBand)
{
   REGISTER PBHND pMemTable;
   DWORD   dwBandSize, dwFilePos, dwOldOrigin;
   HANDLE  hMem;
   int     fh;
   LPBITS  lpBuffer;
   HBRUSH  hBrush, hOldBrush;
   HDC     hDC;

   if (pDesc->nCurrentBand == nBand)
       return TRUE;

   hDC = VBMtoHDC(pDesc->hVBM);
   dwOldOrigin = SetWindowOrg(hDC, 0, 0);

   if (!SaveCacheBand(pDesc))
       goto error1;

   pMemTable = pDesc->pMemTable + nBand;
   if (pMemTable->fStatus & BACKGROUND) {
       hBrush = CreateSolidBrush(pDesc->dwBkgdColor);
       if (hBrush) {
           hOldBrush = SelectObject(hDC, hBrush);
           PatBlt(hDC, 0, 0, pDesc->Width, pDesc->nBandHeight, PATCOPY);
           if (hOldBrush)
               SelectObject(hDC, hOldBrush);
           DeleteObject(hBrush);
       }
       goto success;
   }

   dwBandSize = pDesc->dwBandSize;

   if(pMemTable->fStatus & BEENDISC) {
      pMemTable->fStatus &= ~BEENDISC;
      GlobalFree(pMemTable->hBand);
      pMemTable->hBand = NULL;
   }

   hMem = pMemTable->hBand;
   if (!hMem) {
#ifndef FORCEFAILSAFE
       hMem = GlobalAlloc(VHND, sizeof(BITS) + dwBandSize - 1);
#endif

       if ((fh = GetSwapFileHandle(pDesc)) == -1)
           goto error2;

       dwFilePos = dwBandSize * nBand;
       if (_llseek(fh, dwFilePos, 0) != dwFilePos)
           goto error3;

       if (!hMem)
           return FailSafeRead(pDesc, fh, nBand);

       lpBuffer = (LPBITS) GlobalLock(hMem);
       lpBuffer->pOwner = pDesc;
       lpBuffer->pMemTable = pDesc->pMemTable + nBand;
       if (_lread(fh, (LPSTR) lpBuffer->lpBits, LOWORD(dwBandSize)) != 
               LOWORD(dwBandSize))
           goto error4;

       _lclose(fh);

       pDesc->pMemTable[nBand].hBand = hMem;
   } else
       lpBuffer = (LPBITS) GlobalLock(hMem);

   SetBitmapBits(pDesc->hCacheBM, dwBandSize, (LPSTR) lpBuffer->lpBits);
   GlobalUnlock(hMem);
   GlobalLRUNewest(hMem);

success:
   pDesc->nCurrentBand = nBand;
   SetWindowOrg(hDC, LOWORD(dwOldOrigin), HIWORD(dwOldOrigin));
   return TRUE;

error4:
   INCERRNUM;

   GlobalUnlock(hMem);

error3:
   INCERRNUM;

   _lclose(fh);

error2:
   INCERRNUM;

   if (hMem)
       GlobalFree(hMem);


   // !!! notify user something bad happened!
error1:
   INCERRNUM;

   SetWindowOrg(hDC, LOWORD(dwOldOrigin), HIWORD(dwOldOrigin));

   PrintError("PutBandInCache");

   return FALSE;
}

BOOL PRIVATE SaveCacheBand(REGISTER PVBMD pDesc)
{
   int     nBand = pDesc->nCurrentBand;
   REGISTER PBHND   pMemTable = pDesc->pMemTable + nBand;
   HANDLE  hMem;
   LPBITS  lpBuffer;

   if (!(pMemTable->fStatus & CACHEDIRTY))
       return TRUE;

   pMemTable->fStatus &= ~BACKGROUND;
   pMemTable->fStatus &= ~CACHEDIRTY;

   if(pMemTable->fStatus & BEENDISC) {
      pMemTable->fStatus &= ~BEENDISC;
      GlobalFree(pMemTable->hBand);
      pMemTable->hBand = NULL;
   }

   hMem = pMemTable->hBand;
   if (!hMem) {
#ifndef FORCEFAILSAFE
       hMem = GlobalAlloc(VHND, sizeof(BITS) + pDesc->dwBandSize - 1);
#endif
       if (!hMem)
           return FailSafeWrite(pDesc);
       pMemTable->hBand = hMem;

       lpBuffer = (LPBITS) GlobalLock(hMem);
       lpBuffer->pOwner = pDesc;
       lpBuffer->pMemTable = pMemTable;
   } else
       lpBuffer = (LPBITS) GlobalLock(hMem);

   GetBitmapBits(pDesc->hCacheBM, pDesc->dwBandSize, lpBuffer->lpBits);
   GlobalUnlock(hMem);

   pMemTable->fStatus |= MEMDIRTY;

   return TRUE;
}


BOOL PRIVATE FailSafeRead(REGISTER PVBMD pDesc, int fh, short nBand)
{
   int     y;
   HDC     hCacheDC = VBMtoHDC(pDesc->hVBM);
   HDC     hDC;
   LPSTR   lpBuffer;
   BOOL    bSuccess = TRUE;
   HBRUSH  hBrush, hOldBrush;
   DWORD   dwScanSize;

   if ((hBrush = CreateSolidBrush(GetBkColor(hCacheDC))))
       hOldBrush = SelectObject(hCacheDC, hBrush);

   if (!(hDC = CreateCompatibleDC(NULL)))
       goto error2;
   SelectObject(hDC, hScanBM);

   lpBuffer = GlobalLock(hScanBuffer);
   dwScanSize = BiToByAl((WORD)pDesc->Width * (WORD)pDesc->Bpp, DDBALIGN) * (WORD)pDesc->Planes;
   for (y = 0; y < pDesc->nBandHeight; ++y) {
       if (_lread(fh, (LPSTR) lpBuffer, LOWORD(dwScanSize)) != 
               LOWORD(dwScanSize)) {
           bSuccess = FALSE;
           break;
       }
       SetBitmapBits(hScanBM, dwScanSize, lpBuffer);
       BitBlt(hCacheDC, 0, y, pDesc->Width, 1, hDC, 0, 0, SRCCOPY);
   }

   GlobalUnlock(hScanBuffer);
   DeleteDC(hDC);
   _lclose(fh);

   if (hOldBrush)
       SelectObject(hCacheDC, hOldBrush);
   if (hBrush) 
       DeleteObject(hBrush);

   if (bSuccess)
       pDesc->nCurrentBand = nBand;

   return bSuccess;

error2:
   INCERRNUM;

   _lclose(fh);

   INCERRNUM;

   if (hOldBrush)
       SelectObject(hCacheDC, hOldBrush);
   if (hBrush) 
       DeleteObject(hBrush);

   PrintError("FailSafeRead");

   return FALSE;
}

BOOL PRIVATE FailSafeWrite(REGISTER PVBMD pDesc)
{
   int     y;
   int     fh;
   HDC     hCacheDC = VBMtoHDC(pDesc->hVBM);
   HDC     hDC;
   LPSTR   lpBuffer;
   BOOL    bSuccess = TRUE;
   HBRUSH  hBrush, hOldBrush;
   DWORD   dwDiskOffset, dwScanSize;

   if ((hBrush = CreateSolidBrush(GetBkColor(hCacheDC))))
       hOldBrush = SelectObject(hCacheDC, hBrush);

   if ((fh = GetSwapFileHandle(pDesc)) == -1) {
       PatBlt(hCacheDC, 0, 0, pDesc->Width, pDesc->nBandHeight, PATCOPY);
       goto error1;
   }

   dwDiskOffset = pDesc->dwBandSize * pDesc->nCurrentBand;
   if (_llseek(fh, dwDiskOffset, 0) != dwDiskOffset)
       goto error2;

   if (!(hDC = CreateCompatibleDC(NULL)))
       goto error2;
   SelectObject(hDC, hScanBM);

   lpBuffer = GlobalLock(hScanBuffer);
   dwScanSize = BiToByAl((WORD)pDesc->Width * (WORD)pDesc->Bpp, DDBALIGN) * (WORD)pDesc->Planes;
   for (y = 0; y < pDesc->nBandHeight; ++y) {
       BitBlt(hDC, 0, 0, pDesc->Width, 1, hCacheDC, 0, y, SRCCOPY);
       GetBitmapBits(hScanBM, dwScanSize, lpBuffer);
       if (_lwrite(fh, (LPSTR) lpBuffer, LOWORD(dwScanSize)) != 
               LOWORD(dwScanSize)) {
           bSuccess = FALSE;
           break;
       }
   }

   GlobalUnlock(hScanBuffer);
   DeleteDC(hDC);
   _lclose(fh);

   if (hOldBrush)
       SelectObject(hCacheDC, hOldBrush);
   if (hBrush) 
       DeleteObject(hBrush);

   return bSuccess;

error2:
   INCERRNUM;

   _lclose(fh);

error1:
   INCERRNUM;

   if (hOldBrush)
       SelectObject(hCacheDC, hOldBrush);
   if (hBrush) 
       DeleteObject(hBrush);

   PrintError("FailSafeWrite");

   return FALSE;
}

/* Note: This code assumes hBitmap contains a valid DC or a valid VBM handle!
*/
void PRIVATE InitClip(LPCLIPSTRUCT lpClip, HANDLE hBitmap, int left, int top,
                      int width, int height)
{
   int nDescIndex;

   if (IsVBM(hBitmap)) {
       nDescIndex = FindDescriptor(hBitmap);

       lpClip->pDesc = pVDescTable + nDescIndex;
       lpClip->hDC   = VBMtoHDC(hBitmap);

       if (lpClip->pDesc->nBands == 1)
           lpClip->pDesc = NULL;
   } else {
       lpClip->pDesc = NULL;
       lpClip->hDC   = hBitmap;
   }

   lpClip->left       = max(0, left);
   lpClip->top        = max(0, top);
   lpClip->width      = left + width - lpClip->left;
   lpClip->nScansLeft = lpClip->height = top + height - lpClip->top;

   /* lpClip->dwOldOrigin = GetWindowOrg(lpClip->hDC) fails for Metafiles */
   lpClip->dwOldOrigin = SetWindowOrg(lpClip->hDC, 0, 0);
   SetWindowOrg(lpClip->hDC,
		LOWORD(lpClip->dwOldOrigin), HIWORD(lpClip->dwOldOrigin));

   lpClip->bActive    = (height > 0);
}

int PRIVATE AdvanceClip(LPCLIPSTRUCT lpClip, int nScans, BOOL bDirty)
{
   REGISTER PVBMD pDesc;
   int nBandIndex, nStartScan;

/*
   Yield();
*/

   if (lpClip->nScansLeft <= nScans) {
       if (lpClip->bActive) {
           SetWindowOrg(lpClip->hDC, LOWORD(lpClip->dwOldOrigin),
                        HIWORD(lpClip->dwOldOrigin));
           lpClip->bActive = FALSE;
       }
       return 0;
   }
   
   lpClip->top        += nScans;
   lpClip->nScansLeft -= nScans;

   pDesc = lpClip->pDesc;
   if (pDesc) {
       nBandIndex = lpClip->top / pDesc->nBandHeight;
       nStartScan = lpClip->top % pDesc->nBandHeight;

       if (nBandIndex >= pDesc->nBands) {
           return 0;
       }
       if (bDirty)
          pDesc->pMemTable[nBandIndex].fStatus |= CACHEDIRTY;

       if (!PutBandInCache(pDesc, nBandIndex))
           return 0;

       SetWindowOrg(lpClip->hDC, 0, lpClip->top - nStartScan);
       nScans = min(pDesc->nBandHeight - nStartScan, lpClip->nScansLeft);
   } else 
       nScans = lpClip->nScansLeft;

   return nScans;
}
