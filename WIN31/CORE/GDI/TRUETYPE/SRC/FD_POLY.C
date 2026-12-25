#include  <os2.h>
#include  "..\fd_lib\os_spe.h"

#include "..\h\pmifi.h"

#ifdef   DEBUG
#undef   DEBUG
#endif
#define  UNNAMED_UNION

#include "FixMath.h"
#include "FSCdefs.h"
#include "fnt.h"
#include "sc.h"
#include "fscaler.h"
#include "fsglue.h"
#include "fixmath.h"
#include "fd_royal.h"
#include "fd_hfc.h"

static unsigned  Shifts;
static _segment  sBuf;
static int       xLsb2Org;
static int       yLsb2Org;

typedef ULONG OUTLINE2TYPE;
#define LONG_ALIGN(n) ((n + 3) & ~3)


void Scale_o (POINTFX _based (sBuf) *ppte, F26Dot6 ox, F26Dot6 oy)
{
#if defined (IN_ASM) && !defined (M_I386)
  _asm  {
        sub     ax, xLsb2Org              // (ox - xLsb2Org)
        sub     dx, yLsb2Org              // (oy - yLsb2Org)

        push    dx

        mov     es, sBuf
        mov     cx, Shifts
        mov     ch, 16
        sub     ch, cl                    //CH = 16 - the shift count

        mov     dx, ax
        shl     ax, cl
        xchg    cl, ch
        sar     dx, cl
        xchg    cl, ch
        mov     word ptr es:[bx+0], ax    //ppte->x
        mov     word ptr es:[bx+2], dx    //ppte->x

        pop     ax

        mov     dx, ax
        shl     ax, cl
        mov     cl, ch
        sar     dx, cl
        mov     word ptr es:[bx+4], ax    //ppte->y
        mov     word ptr es:[bx+6], dx    //ppte->y
  }

#else
  ppte->x = (Fixed) (ox - xLsb2Org) << Shifts;
  ppte->y = (Fixed) (oy - yLsb2Org) << Shifts;
#endif
}

void Scale_ (POINTFX _based (sBuf) *ppte, F26Dot6 x, F26Dot6 y)
{
#if defined (IN_ASM) && !defined (M_I386)
  _asm  {
        sub     ax, xLsb2Org              // (ox - xLsb2Org)
        sub     dx, yLsb2Org              // (oy - yLsb2Org)

        mov     es, sBuf

        mov     cx, ax
        shl     ax, 10
        sar     cx, 6
        mov     word ptr es:[bx+0], ax    //ppte->x
        mov     word ptr es:[bx+2], cx    //ppte->x

        mov     ax, dx
        shl     ax, 10
        sar     dx, 6
        mov     word ptr es:[bx+4], ax    //ppte->y
        mov     word ptr es:[bx+6], dx    //ppte->y
  }
#else
  ppte->x = (Fixed) (x - xLsb2Org) << 10;
  ppte->y = (Fixed) (y - yLsb2Org) << 10;
#endif
}

void Scale_None (POINTFX _based (sBuf) *ppte, F26Dot6 x, F26Dot6 y)
{
  return;
}


unsigned FAR FillPolygon (PFC pfc, PBYTE pBuffer, unsigned cb)
{
  int             fGetLength = (pBuffer == NULL);
  unsigned        nc = (unsigned) pfc->fgo.numberOfContours;
  int8            *onCurve = pfc->fgo.onCurve;
  F26Dot6         *ep = pfc->fgo.endPtr;
  F26Dot6         *x = pfc->fgo.xPtr;
  F26Dot6         *y = pfc->fgo.yPtr;
  BYTE            _based (sBuf) *pBuf = (BYTE _based (sBuf)) pBuffer;
  BYTE            _based (sBuf) *pStart = pBuf;
  BYTE            _based (sBuf) *pEnd = pStart + (fGetLength ? -1 : cb);
  POLYGONHEADER   _based (sBuf) *pPoly;
  FDPOLYCURVE     _based (sBuf) *pCurve;
  POINTFX         _based (sBuf) *ppteStart;
  POINTFX         _based (sBuf) *pptfx;
  unsigned        iulContours;
  unsigned        culPts;
  unsigned        iulPts = 0; // follows the points on the contour
  unsigned char   ucMask;
  void            (*Scale)(POINTFX _based (sBuf) *ppte, F26Dot6 x, F26Dot6 y);

  if (!fGetLength && pfc->Shifts)
  {
    Shifts = 10 + pfc->Shifts;
    Scale = Scale_o;
  }
  else
    if (!fGetLength)
      Scale = Scale_;
    else
      Scale = Scale_None;

  sBuf = (_segment) pBuffer;

    // Compute the delta between the referencial origin and dev left bearing
  culPts = ep [nc - 1];
  xLsb2Org = x [culPts + 1 + LEFTSIDEBEARING];
  yLsb2Org = y [culPts + 1 + LEFTSIDEBEARING];

  for (iulContours = 0; iulContours < nc; iulContours++)
  {
      // skip contour made of one point
    if (iulPts == (unsigned) (culPts = ep [iulContours]))
      continue;

    if (!fGetLength)
    {
      pPoly = (POLYGONHEADER _based (sBuf) *) pBuf;
      pPoly->iType = FD_POLYGON_TYPE;
      ppteStart = &pPoly->pteStart;
    }

    pBuf += sizeof (POLYGONHEADER);

      // The first point on the curve
    if (onCurve[iulPts] & 1)
    {
        //Easy case
      (*Scale) (ppteStart, *x++, *y++);  // 26.6 -> 16.16
      ++iulPts;
    }
    else
        // Is last contour point on the curve
      if (onCurve[culPts] & 1)
      {
          //Make the last point the first point and decrement the last point
        (*Scale) (ppteStart, x [culPts - iulPts], y [culPts - iulPts]);  // 26.6 -> 16.16
      }
      else
          //First and last point are off the countour, fake a mid point
        (*Scale) (ppteStart, (x [culPts - iulPts] + *x) >> 1, (y [culPts - iulPts] + *y) >> 1);

    while (iulPts <= culPts)
    {
      pCurve = (FDPOLYCURVE _based (sBuf) *) pBuf;
      pptfx = &pCurve->pte;
      ucMask = (int8) (1 & (~onCurve[iulPts]));
      if (!fGetLength)
        pCurve->iType = ucMask == 0 ? FD_PRIM_LINE : FD_PRIM_QSPLINE;

        // Set up the POLYCURVE
      while (iulPts <= culPts && ((onCurve[iulPts] & 1) ^ ucMask))
      {
          // Check overflow
        if (pEnd < (BYTE _based (sBuf) *)(pptfx + 1))
          return ERROR;

        (*Scale) (pptfx++, *x++, *y++);  // 26.6 -> 16.16
        iulPts++;
      }
        //
      if (ucMask == 1)
      {
          // Check overflow
        if (pEnd < (BYTE _based (sBuf) *)(pptfx + 1))
          return ERROR;

          // Set up the end point
        if (iulPts <= culPts)
        {
          (*Scale) (pptfx, *x++, *y++);  // 26.6 -> 16.16
          iulPts++;
        }
        else
          if (!fGetLength)
             *pptfx = *ppteStart;
        pptfx++;
      }
      if (!fGetLength)
        pCurve->cptfx = pptfx - pCurve->pte;
      pBuf = (BYTE _based (sBuf)) pptfx;
    }

    if (!fGetLength)
      pPoly->cb = pBuf - (BYTE _based (sBuf)) pPoly;
  }

  return (pBuf - pStart);
}

#ifdef WINDOWS
#pragma alloc_text (_TEXT_T2, FillPolygon2)
#else
#pragma alloc_text (_TEXT, FillPolygon2)
#endif

unsigned FAR FillPolygon2 (PFC pfc, PBYTE pBuffer, unsigned cb)
{
  unsigned        i;
  unsigned        Length;
  unsigned        cuPts;
  unsigned        uSpEpSize, uOnCurveSize;
  unsigned        nc = (unsigned) pfc->fgo.numberOfContours;
  F26Dot6         *x = pfc->fgo.xPtr;
  F26Dot6         *y = pfc->fgo.yPtr;
  int             xLsb2Org;
  int             yLsb2Org;

  cuPts = pfc->fgo.endPtr [nc - 1] + 1;
  uSpEpSize = LONG_ALIGN (nc * sizeof (int16));
  uOnCurveSize = LONG_ALIGN (cuPts * sizeof (int8));
  Length =   sizeof (OUTLINE2TYPE)      // Structure itself
           + 2 * uSpEpSize              // Start and end points
           + 1 * uOnCurveSize           // on curve
           + 2 * cuPts * sizeof (LONG); // X and Y array in 26dot6

    // Just return the length
  if (pBuffer == NULL)
    return cb > Length ? Length : cb;

    // If buffer too small, don't return anything but don't return an error either
  if (cb < Length)
    return 0;

   // First fill in number of contours
  * ((ULONG FAR *) pBuffer)++ = nc;

    // start point
  memcpy (pBuffer, pfc->fgo.startPtr, nc * sizeof (int16));
  pBuffer += uSpEpSize;


    // end point
  memcpy (pBuffer, pfc->fgo.endPtr, nc * sizeof (int16));
  pBuffer += uSpEpSize;

    // on curve
  memcpy (pBuffer, pfc->fgo.onCurve, cuPts);
  pBuffer += LONG_ALIGN (cuPts);

  xLsb2Org = x [cuPts + LEFTSIDEBEARING];
  yLsb2Org = y [cuPts + LEFTSIDEBEARING];

    // x points
  for (i = 0; i < cuPts; i++)
    * ((LONG FAR *) pBuffer)++ = (LONG) (*x++ - xLsb2Org) << pfc->Shifts;

    // y points
  for (i = 0; i < cuPts; i++)
    * ((LONG FAR *) pBuffer)++ = (LONG) (*y++ - yLsb2Org) << pfc->Shifts;

  return Length;
}
