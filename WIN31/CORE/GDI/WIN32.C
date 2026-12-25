/*--------------------------------------------------------------------------
* New APIs added for WIN32/NT WINDOWS. These API have a corresponding WIN16
* API and actually call off to them. Care has been taken to keep the new 
* APIs in the same segment as the corresponding WIN16 API.
*
* History:
*	  
*   11/13/91 -amitc- Added this file to the project.
*-------------------------------------------------------------------------*/

#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gditype.inc"
#include    "gdilfont.inc"
#include    "gdipfont.inc"
#include    "gdiinfo.inc"
#include    "gdidc.inc"
#include    "gdixform.inc"
#include    "gdiobj.inc"
#include    "gdistock.inc"
#include    "gdimeta.inc"
#include    "gdiesc.inc"
#include    "gdirgn.inc"
#include    "gdihooks.h"
#include    "gdipal.inc"
#include    "gdibitm.inc"
#include    "gdibrush.inc"
#include    "gdipen.inc"
#include    "gdi.h"

// we must declare the following functions in DEBUG mode for the pragmas
// later in the function to work. In RETAIL, this would done via GDI.H

#ifdef  DEBUG
BOOL 	API IMoveToEx(HDC,int,int,LPPOINT);
BOOL 	API ISetViewportExtEx(HDC,int,int,LPSIZE);
BOOL 	API ISetWindowExtEx(HDC,int,int,LPSIZE);
BOOL 	API IScaleViewportExtEx(HDC,int,int,int,int,LPSIZE);
BOOL 	API IScaleWindowExtEx(HDC,int,int,int,int,LPSIZE);
BOOL 	API IGetAspectRatioFilterEx(HDC,LPSIZE);
#endif


// some of the functions here will be validated in DEBUG only. These functions
// will not have an 'I' variant in NON DEBUG mode.

#ifndef	DEBUG
#define IGetWindowExtEx		GetWindowExtEx
#define IGetViewportExtEx	GetViewportExtEx
#define IGetBrushOrgEx		GetBrushOrgEx
#define IGetCurrentPositionEx	GetCurrentPositionEx
#define IGetWindowOrgEx		GetWindowOrgEx
#define IGetViewportOrgEx	GetViewportOrgEx
#endif

BOOL API IGetBitmapDimensionEx(HBITMAP hBitmap, LPSIZE lpDimension)
{
    *((DWORD FAR*)lpDimension) = GetBitmapDimension(hBitmap);
    return TRUE;
}

BOOL API IGetBrushOrgEx(HDC hDC, LPPOINT lpPoint)
{
    *((DWORD FAR*)lpPoint) = GetBrushOrg(hDC);
    return TRUE;
}

BOOL API IGetCurrentPositionEx(HDC hDC, LPPOINT lpPoint)
{
    *((DWORD FAR*)lpPoint) = GetCurrentPosition(hDC);
    return TRUE;
}

BOOL API IGetTextExtentPoint(
    HDC hDC,
    LPSTR lpString,
    int nCount,
    LPSIZE lpSize
)
{
    *((DWORD FAR*)lpSize) = GetTextExtent(hDC, lpString, nCount);
    return TRUE;
}

BOOL API IGetViewportExtEx(HDC hDC, LPSIZE lpSize)
{
    *((DWORD FAR*)lpSize) = GetViewportExt(hDC);
    return TRUE;
}

BOOL API IGetViewportOrgEx(HDC hDC, LPPOINT lpPoint)
{
    *((DWORD FAR*)lpPoint) = GetViewportOrg(hDC);
    return TRUE;
}

BOOL API IGetWindowExtEx(HDC hDC, LPSIZE lpSize)
{
    *((DWORD FAR*)lpSize) = GetWindowExt(hDC);
    return TRUE;
}

BOOL API IGetWindowOrgEx(HDC hDC, LPPOINT lpPoint)
{
    *((DWORD FAR*)lpPoint) = GetWindowOrg(hDC);
    return TRUE;
} 

BOOL API IOffsetViewportOrgEx(
    HDC hDC,
    int X,
    int Y,
    LPPOINT lpPoint
)
{
    DWORD dwViewportOrgPrev;

    dwViewportOrgPrev = OffsetViewportOrg(hDC, X, Y);

    if (SELECTOROF(lpPoint) != NULL)
        *((DWORD FAR*)lpPoint) = dwViewportOrgPrev;

    return TRUE;
}

BOOL API IOffsetWindowOrgEx(
    HDC hDC,
    int X,
    int Y,
    LPPOINT lpPoint
)
{
    DWORD dwWindowOrgPrev;

    dwWindowOrgPrev = OffsetWindowOrg(hDC, X, Y);

    if (SELECTOROF(lpPoint) != NULL)
        *((DWORD FAR*)lpPoint) = dwWindowOrgPrev;

    return TRUE;
}


BOOL API ISetBitmapDimensionEx(
    HBITMAP hBitmap,
    int X,
    int Y,
    LPSIZE lpSize
)
{
    DWORD dwBitmapDimensionPrev;

    dwBitmapDimensionPrev = SetBitmapDimension(hBitmap, X, Y);

    if (SELECTOROF(lpSize) != NULL)
        *((DWORD FAR*)lpSize) = dwBitmapDimensionPrev;

    return TRUE;
}

BOOL API ISetViewportOrgEx(
    HDC hDC,
    int X,
    int Y,
    LPPOINT lpPoint
)
{
    DWORD dwViewportOrgPrev;

    dwViewportOrgPrev = SetViewportOrg(hDC, X, Y);

    if (SELECTOROF(lpPoint) != NULL)
        *((DWORD FAR*)lpPoint) = dwViewportOrgPrev;

    return TRUE;
}

BOOL API ISetWindowOrgEx(
    HDC hDC,
    int X,
    int Y,
    LPPOINT lpPoint
)
{
    DWORD dwWindowOrgPrev;

    dwWindowOrgPrev = SetWindowOrg(hDC, X, Y);

    if (SELECTOROF(lpPoint) != NULL)
        *((DWORD FAR*)lpPoint) = dwWindowOrgPrev;

    return TRUE;
}

#pragma alloc_text(_OUTMAN, IMoveToEx)
BOOL API IMoveToEx(
    HDC hDC,
    int X,
    int Y,
    LPPOINT lpPoint
)
{
    DWORD dwPointPrev;

    dwPointPrev = MoveTo(hDC, X, Y );

    if (SELECTOROF(lpPoint) != NULL)
        *((DWORD FAR*)lpPoint) = dwPointPrev;

    return TRUE;
}

#pragma alloc_text(_DCSTUFF, ISetViewportExtEx)
BOOL API ISetViewportExtEx(HDC hDC, int X, int Y, LPSIZE lpSize)
{
    DWORD dwViewportExtPrev;

    dwViewportExtPrev = SetViewportExt(hDC, X, Y);
    if (dwViewportExtPrev == 0)
        return FALSE;

    if (SELECTOROF(lpSize) != NULL)
        *((DWORD FAR*)lpSize) = dwViewportExtPrev;

    return TRUE;
}

#pragma alloc_text(_DCSTUFF, ISetWindowExtEx)
BOOL API ISetWindowExtEx(
    HDC hDC,
    int X,
    int Y,
    LPSIZE lpSize
)
{
    DWORD dwWindowExtPrev;

    dwWindowExtPrev = SetWindowExt(hDC, X, Y);

    if (SELECTOROF(lpSize) != NULL)
        *((DWORD FAR*)lpSize) = dwWindowExtPrev;

    return TRUE;
}

#pragma alloc_text(_DCSTUFF, IScaleViewportExtEx)
BOOL API IScaleViewportExtEx(
    HDC hDC,
    int Xnum,
    int Xdenom,
    int Ynum,
    int Ydenom,
    LPSIZE lpSize
)
{
    DWORD dwViewportExtPrev;

    dwViewportExtPrev = ScaleViewportExt(hDC, Xnum, Xdenom, Ynum, Ydenom);

    if (SELECTOROF(lpSize) != NULL)
        *((DWORD FAR*)lpSize) = dwViewportExtPrev;

    return TRUE;
}

#pragma alloc_text(_DCSTUFF, IScaleWindowExtEx)
BOOL API IScaleWindowExtEx(
    HDC hDC,
    int Xnum,
    int Xdenom,
    int Ynum,
    int Ydenom,
    LPSIZE lpSize
)
{
    DWORD dwWindowExtPrev;

    dwWindowExtPrev = ScaleWindowExt(hDC, Xnum, Xdenom, Ynum, Ydenom);

    if (SELECTOROF(lpSize) != NULL)
        *((DWORD FAR*)lpSize) = dwWindowExtPrev;

    return TRUE;
}

#pragma alloc_text(_FONTLOAD, IGetAspectRatioFilterEx)
BOOL API IGetAspectRatioFilterEx(HDC hDC, LPSIZE lpAspectRatio)
{
    *((DWORD FAR*)lpAspectRatio) = GetAspectRatioFilter(hDC);
    return TRUE;
}


