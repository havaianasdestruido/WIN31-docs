/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
typedef HANDLE HVBM;

/* error messages */
#define    VBM_NOMEMSPACE  1
#define    VBM_NODISKSPACE 2

DWORD FAR PASCAL VCreateBitmap(int nWidth, int nHeight, BYTE nPlanes, 
                               BYTE nBitCount, DWORD dwBkgd);

HDC FAR PASCAL GetVCacheDC(HVBM hVBM);

BOOL FAR PASCAL VPatBlt(HVBM hVBM, int X, int Y, int nWidth, int nHeight,
                        DWORD dwROP);

BOOL FAR PASCAL VBitBlt(HANDLE hDest, int X, int Y, int nWidth, int nHeight,
                        HANDLE hSrc, int XSrc, int YSrc, 
                        DWORD dwROP);

BOOL FAR PASCAL VStretchBlt(HANDLE hDest, int X, int Y, int nWidth, int nHeight,
                            HANDLE hSrc, int XSrc, int YSrc, 
                            int nSrcWidth, int nSrcHeight,
                            DWORD dwROP);

BOOL FAR PASCAL VDeleteObject(HVBM hVBM);

