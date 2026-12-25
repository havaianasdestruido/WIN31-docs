/******************************Module*Header*******************************\
* Module Name: fd_hfc.c
*
*	  Microsoft Confidential
*
*	  Copyright (c) Microsoft Corporation 1989, 1990
*
*         All Rights Reserved
*
* Copyright (c) 1990 Microsoft Corporation
*
*
*
*  !!!!!  More to come !!!!!!
*
*
*  Glyph List
*  -----------
*      All glyph indexes passed to the font driver are Unicode numbers.
*      Strings are also made of Unicode numbers. The only string that
*      is not a unicode string is the pszFileName string used in
*      fdLoadFont and fdUnloadFont.
*
*  ABC Widths
*  ----------
*
*      ABC spaceing defines the size of the character's image
*      and the left and right side bearings of the character..
*      The B space is the distance from the left most part of
*      the actual character image to the right most part of the
*      character image. The A space is the distance from x = 0
*      to the left edge of the B space and the C space is the
*      corresponding distance on the right side. Note that the
*      A, and C space will often be negative in the case of a
*      italic or script font. The increment of a character is
*      the sum of the 3 spaces. A + B + C = the width of the
*      character.
*
*
* Created: 20-Mar-1990 10:58:34
* Author: Jean-francois Peyroux [jeanp]
*
\**************************************************************************/

#include  <os2.h>
#include  "..\fd_lib\os_spe.h"

#include "pmifi.h"

#define  UNNAMED_UNION
#include "fixmath.h"
#include "FSCdefs.h"

#include "fscaler.h"
#include "sfnt.h"
#include "fnt.h"
#include "sc.h"
#include "fsglue.h"
#include "fd_royal.h"
#include "fd_hfc.h"
#include  "..\fd_lib\fd_file.h"

#ifndef WINDOWS
  SEL     sel = 0;
#endif

int nOutlineThreshold = 256;

// local function

PRIVATE int QueryLinearAdvanceWidth (PFC pfc, PFONT pfnt, unsigned gi, PBITMAPMETRICS pbmm);
PRIVATE int ComputeWidthTable (PFC pfc, PBYTE pBuffer, unsigned cb, PGLYPH pagi, GLYPH giStart);
PRIVATE LONG FAR ComputeKernPairs (PFC pfc, PBYTE pBuffer, unsigned cb, PGLYPH pagi, GLYPH giStart);
PRIVATE int  FAR InitGi2Code (PFONT pfnt, GLYPH *pGi2Code, fsg_SplineKey *key);
unsigned FAR FillPolygon2 (PFC pfc, PBYTE pBuffer, unsigned cb);


/************************** Public Routine *****************************\
* LONG FDENTRY FdEnable ()
*
*   Init time initialisation.
*
*   Returns:
*       Ok
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

LONG FDENTRY FdEnable ()
{
#ifdef WINDOWS
  {
    extern void Thunk16Init (void);

    Thunk16Init();
  }
#endif

  InitHeap ();
  return(OK);
}


/************************** Public Routine *****************************\
* HFC FDENTRY FdOpenFontContext (HFF hff, ULONG ulFont)
*
*   Requests that a Font Context be opened.  The required font is
*   indicated by ulFont.  This is a zero-origin index into the array
*   of fonts as returned by FdQueryFaces.
*
*   This call makes the context automatically available to all tasks
*
*   Returns:
*       HFC hfc or Fails
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

HFC FDENTRY FdOpenFontContext (HFF hff, ULONG ulFont)
{
  PFC             pfc;
  PFONT           pfnt = MAKE_PFONT (hff);

    // find a free hfc
  if (pfc = fs_malloc (sizeof (FC) + fsg_KeySize () + fsg_InterPreterDataSize() + fsg_ScanDataSize ()))
  {
      // Init the Font context
    memset (pfc, '\0', sizeof (*pfc));

     // Init the memory pointers.
    pfc->fgi.memoryBases [0] = (char *) pfc + sizeof (FC);
    pfc->fgi.memoryBases [1] = pfc->fgi.memoryBases [0] + fsg_KeySize ();
    pfc->fgi.memoryBases [2] = pfc->fgi.memoryBases [1] + fsg_InterPreterDataSize();

      // fill in one and return the idx
    pfc->pfnt = pfnt;

      // setup the new Sfnt
    pfc->fgi.platformID = SWAPW (pfnt->PlatformID);
    pfc->fgi.specificID = SWAPW (pfnt->SpecificID);
    pfc->fgi.clientID = CLIENTID (pfnt);

    if (!fs_NewSfnt (&pfc->fgi, &pfc->fgo))
    {
        // alloc the memory segment
      if ((pfc->fgi.memoryBases [3] = fs_malloc ((unsigned) pfc->fgo.memorySizes [3] + (unsigned) pfc->fgo.memorySizes [4])) != NULL)
      {
        pfc->fgi.memoryBases [4] = pfc->fgi.memoryBases [3] + (unsigned) pfc->fgo.memorySizes [3];
        return (HFC) pfc;
      }
    }
    fs_free (pfc);
  }

  return (HFC) ERROR;
}


/************************** Public Routine *****************************\
* LONG FDENTRY FdSetFontContext (HFC hfc, PCONTEXTINFO pci)
*
*   Sets or resets the transforms (etc) for a font.
*
*   This call should be used when transforms have changed since the
*   last time that characters from this font were drawn.
*
*   Returns:
*       OK or fail
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

LONG FDENTRY FdSetFontContext (HFC hfc, PCONTEXTINFO pci)
{
  PFC	    pfc = MAKE_PFC (hfc);
  PFONT     pfnt = pfc->pfnt;
  static transMatrix  transformMatrix = { 0, 0, 0, 0, 0, 0, 0, 0, 1 };
  int       Ret;

  CHECK_HFC (hfc);

    // Invalidate the current glyph
  pfc->giLast = -1;

#if 0
    // Initialized everything with the CVT and the Storage area.
  memset (pfc->fgi.memoryBases [3], 0x55, (unsigned) pfc->fgo.memorySizes [3] + (unsigned) pfc->fgo.memorySizes [4]);
#endif

    // Start with the easy
  pfc->fgi.pixelDiameter = pci->pfxSpot.x + pci->pfxSpot.y;
  pfc->fgi.pointSize = 12;

  transformMatrix.transform [0][0] = pci->matXform.eM11;
  transformMatrix.transform [1][0] = pci->matXform.eM21;
  transformMatrix.transform [0][1] = pci->matXform.eM12;
  transformMatrix.transform [1][1] = pci->matXform.eM22;

    //Set up the EM size
  pfc->Mx00 = HIWORD (transformMatrix.transform [0][0]);
  pfc->Mx11 = HIWORD (transformMatrix.transform [1][1]);
  pfc->fStatus = (unsigned)((transformMatrix.transform [0][1] || transformMatrix.transform [1][0] || LOWORD (transformMatrix.transform [0][0])) ? FD_MORE_THAN_STRETCH : NULL);

   // Setup the transform matrix
  {
#define BITCOUNT(a,count) {register unsigned x = a; count = 0; while (x) (x >>= 1, count++); };
#define ABS(a)            (((signed) a) >= 0 ? (a) : (-a))

    FIXED     *pfx;
    int       xMax, yMax;

      // compute the widest point in the font.
    xMax = MulDiv26Dot6 (pfc->Mx00, pfnt->xFontBoundMax , pfnt->sEmSquareSize);
    yMax = MulDiv26Dot6 (pfc->Mx11, pfnt->yFontBoundMax , pfnt->sEmSquareSize);

      // non identity transform ?
    if (pfc->fStatus & FD_MORE_THAN_STRETCH)
    {
      xMax += MulDiv26Dot6 (HIWORD (transformMatrix.transform [0][1]), pfnt->yFontBoundMax, pfnt->sEmSquareSize);
      yMax += MulDiv26Dot6 (HIWORD (transformMatrix.transform [1][0]), pfnt->xFontBoundMax, pfnt->sEmSquareSize);
    }

      // Absolute value of xMax
    if (xMax < 0)
      xMax = -xMax;

      // Absolute value of yMax
    if (yMax < 0)
      yMax = -yMax;

      // xMax = Biggest of xMax and yMax
    if (yMax > xMax)
      xMax = yMax;

      // Bad case the glyphs may overflow, shift the transform
    if (xMax > nOutlineThreshold)
    {
      unsigned  t, t2;

      BITCOUNT (nOutlineThreshold, t2);
      BITCOUNT (xMax, t);
      pfc->Shifts = t - t2 + 1;

      for (pfx = &transformMatrix.transform [0][0]; pfx <= &transformMatrix.transform[2][2]; pfx++)
        *pfx >>= pfc->Shifts;
      Ret = 1;
    }
    else
    {
      pfc->Shifts = 0;
      Ret = 0;
    }

  }

  pfc->fgi.transformMatrix = &transformMatrix;

  pfc->fgi.tracePreProgramFunc = (voidFunc) pfc->traceFunc;

  if (!fs_NewTransformation (&pfc->fgi, &pfc->fgo))
  {
      // No width Table for Now
    pfc->ulHdmxPosTable = 0;

      // Find out if a width Table is available
    if (pfnt->ulHdmxPos && !(pfc->fStatus & FD_MORE_THAN_STRETCH) && pfc->Mx11 == pfc->Mx00)
    {
      unsigned    i;
      HDMXHEADER  FAR *pHdmx;
      HDMXTABLE   FAR *pHdmxTable;

      if (pHdmx = (HDMXHEADER  FAR *) SfntReadFragment (pfc->fgi.clientID, pfnt->ulHdmxPos, pfnt->uHdmxSize))
      {
        if (pHdmx->Version == 0)
        {
          pHdmxTable = pHdmx->HdmxTable;

            // Init the the glyph count
          pfc->cHdmxRecord = (unsigned) SWAPL (pHdmx->cbSizeRecord);

           // look through the table if the size is available
          for (i = 0; i < (unsigned) SWAPW (pHdmx->cbRecord); i++, pHdmxTable = (HDMXTABLE FAR *)((char FAR *) pHdmxTable + pfc->cHdmxRecord))
            if (pfc->Mx11 == (int) pHdmxTable->ucEmY)
            {
              pfc->ulHdmxPosTable = pfnt->ulHdmxPos + (i * pfc->cHdmxRecord + sizeof (HDMXHEADER));
              break;
            }
        }
        ReleaseSFNT (pHdmx);
      }
    }
  }
  else
    Ret = ERROR;

  return (LONG) Ret;
}


/************************** Public Routine *****************************\
* LONG FDENTRY FdCloseFontContext (HFC hfc)
*
*   Closes, i.e. deletes, the Font Context.
*
*   Returns:
*       success or failure
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

LONG FDENTRY FdCloseFontContext (HFC hfc)
{
  PFC	  pfc = MAKE_PFC (hfc);

  CHECK_HFC (hfc);

  if (!pfc)
    return ERROR;

    // close this instance of the Font Scaller (optional call)
//fs_CloseFonts (&pfc->fgi, &pfc->fgo);

    // Deallocate the resources consumed
  fs_free (pfc->fgi.memoryBases [3]);

    // Deallocate at the same time memoryBases [0..2]
  fs_free (pfc);
  return OK;
}


/************************** Public Routine *****************************\
* LONG FDENTRY FdQueryFaceAttr (hfc, iQuery, pBuffer, cb, pagi, giStart)
*
*   Requests that data to be written to given buffer, depending on
*   value of iQuery. Font driver must provide as many items as
*   buffer may contains. If pBuffer is NULL only number of items
*   to be copies is returned.
*
*   The quantities returned here do not depend on the setting of
*   the font context.  In particular they do not depend on the
*   current font transform.  All widths are returned in Notional
*   Coordinates.
*
*   Flags:
*
*   FD_QUERY_GLYPHS
*       If set, the pagi parameter is a array of glyph indices otherwise,
*       it is a array of character codes in the Unicode character set.
*
*   FD_QUERY_ABC_WIDTHS
*
*        Writes a range of character abc widths to the buffer. Each
*        abc width is returned as a triplet of 16 bit integer. If pagi
*        is NULL, the first width corresponds to the first glyph index
*        indicated by giStart, and enough following sequential
*        widths are returned to fill the given buffer.
*
*        If the provided pagi is not NULL, then it points to a list of
*        glyph index that should be used to to fill the
*        table.  The giStart field is not used.
*
*        If the glyph index does not exist in the font, a value of
*        (USHORT) 8000 is return in the B space.
*
*   FD_QUERY_WIDTHTABLE:
*        Write a character increment table as an array of 16 bit integers
*        values with respect to the current transform in the font context.
*        The parameters are used in the same way as for FD_QUERY_ABC_WIDTHS.
*
*        To have compatible results between this call is the character
*        increment filled in by FdQueryCharAttr, FdQueryCharAttr should
*        be called with the FD_QUERY_LINEAR_THRESHOLD bit set.
*
*   Returns:
*        DX:AX = Number of items filled.
*        DX:AX = -1  Error
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

LONG FDENTRY FdQueryFaceAttr (hfc, iQuery, pBuffer, cb, pagi, giStart)
HFC      hfc;
ULONG    iQuery;
PBYTE    pBuffer;
ULONG    cb;
PGLYPH   pagi;
GLYPH    giStart;
{
  PFC	    pfc = MAKE_PFC (hfc);
  PFONT     pfnt = pfc->pfnt;
  unsigned  cgi = 0;

    // Get the currently selected font
  CHECK_HFC (hfc);

    // Invalidate the current glyph
  pfc->giLast = -1;

  switch ((short) iQuery)
  {
#ifndef WINDOWS
    case FD_QUERY_ABC_WIDTHS:
      {
        GLYPH     gi;
          // compute the number of widths to provide
        cgi =  (unsigned) cb / sizeof (ABC_TRIPLETS);

        for (gi = 0; gi < cgi; gi++)
        {
          if (pagi == NULL)
            pfc->fgi.characterCode = UNICODE (pfnt->fCvMac, gi + giStart);
          else
            pfc->fgi.characterCode = UNICODE (pfnt->fCvMac, pagi [gi]);

          pfc->fgo.metricInfo.leftSideBearing.x = 0;
          pfc->fgo.metricInfo.advanceWidth.x = 0x80000000;

          if (fs_NewGlyph (&pfc->fgi, &pfc->fgo) == 0)
            if (fs_GetAdvanceWidth (&pfc->fgi, &pfc->fgo))
              return ERROR;

          *((PSHORT) pBuffer)++ = (SHORT) pfc->fgo.metricInfo.leftSideBearing.x;
          *((PSHORT) pBuffer)++ = (SHORT) (pfc->fgo.metricInfo.advanceWidth.x - pfc->fgo.metricInfo.devLeftSideBearing.x);
          *((PSHORT) pBuffer)++ = 0;
        }
      }

      break;
#endif
    case FD_QUERY_KERNPAIRS:
        // Fill in some kerning pairs
      cgi =  (unsigned) cb / sizeof (SHORT);
      return ComputeKernPairs (pfc, pBuffer, (unsigned) cb, pagi, giStart);
      break;

    case FD_QUERY_WIDTHTABLE:
        // compute the number of widths to provide
      cgi =  (unsigned) cb / sizeof (SHORT);
      if (!ComputeWidthTable (pfc, pBuffer, (unsigned) cb, pagi, giStart))
        cgi = ERROR;
      break;
  }
  return (LONG)(ULONG) cgi;
}

/************************** Public Routine *****************************\
* LONG FDENTRY FdQueryCharAttr (HFC hfc, PCHARATTR pcat, PBITMAPMETRICS pbmm)
*
*   Requests data to be written to the given buffer,
*   depending on the value of iQuery. If iQuery is NULL, only the character
*   increment is returned.
*
*   FD_QUERY_GLYPH_INDICES
*       If set, the gi parameter is a glyph indice otherwise, it is a character
*       code in the Unicode character set.
*
*   FD_QUERY_BITMAPMETRICS
*
*        Writes the BitmapMetrics data to the buffer. The engine
*        may request both the BitMap Metrics and the actual bitmap
*        in the same call. The BitmapMetrics structure contains
*        information about the bitmap returned from
*        FD_QUERY_CHARIMAGE, and is defined as follows:
*
*        typedef struct _BITMAPMETRICS
*        {
*             SIZEL     sizlExtent;
*             POINTFX   pfxOrigin;   // Return character origin.
*             POINTFX   pfxCharInc;  // Return the device advance width
*        } BITMAPMETRICS;
*
*        The various fields are:
*
*        SIZEL sizlExtent
*
*        This gives the X and Y extent of the bitmap that will be
*        returned from FD_QUERY_CHARIMAGE.
*
*        POINTFX  pfxOrigin
*
*        The position of the top, left corner of the bitmap relative
*        to the character origin.
*        Note that the origin is fractional.
*
*        POINTFX    pfxCharInc
*
*        Return the character increment for a character. The character incremen
*        may be different that the scaled ABC width.
*
*   FD_QUERY_LINEAR_THRESHOLD
*        Set up the caracter increment part of the bitmap metrics always as an
*        integer value.
*
*   FD_QUERY_CHARIMAGE
*        Given the description of the device, cell size,
*        transforms selected into the hfc, the Font Driver is
*        asked to draw a single character image into the given
*        bitmap buffer.
*
*        The format of the image is a standard top to bottom
*        monochrome bitmap. If necessary, a scan line should be
*        padded at the end so that each scan line ends on a 32-bit
*        boundary.
*
*        If cb is zero, this function only returns the size of the
*        image that would have been returned.
*
*        If the provided buffer is not large enough, the font driver
*        should return an a partial bitmap
*
*  Returns:
*       # Number of bytes in buffer
*       0 Codepoint not in font
*      -1 Error
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

LONG FDENTRY FdQueryCharAttr (HFC hfc, PCHARATTR pcat, PBITMAPMETRICS pbmm)
{
  PFONT     pfnt;
  PFC	    pfc;
  USHORT    cCharSize = 0;
  BOOL      fLinearWidth = FALSE;
  unsigned  iQuery = (unsigned) pcat->iQuery;
  unsigned  Shifts;

    // Get the currently selected font
  CHECK_HFC (hfc);
  pfc = MAKE_PFC (hfc);
  pfnt = pfc->pfnt;
  Shifts = pfc->Shifts;

  if (pfc->giLast != pcat->gi)
  {
#ifndef WINDOWS
    if (iQuery & FD_QUERY_GLYPH_INDICES)
    {
      pfc->fgi.characterCode = NONVALID;
      pfc->fgi.glyphIndex = pcat->gi;
    }
    else
#endif
      pfc->fgi.characterCode = UNICODE (pfnt->fCvMac, pcat->gi);

    if (fs_NewGlyph (&pfc->fgi, &pfc->fgo))
      return ERROR;

    pfc->giLast = pcat->gi;
    pfc->fStatus &= ~(FD_STATUS_SCAN | FD_STATUS_BITMAPSIZE | FD_STATUS_GRID_FIT);
  }

    // Get the advance width
  if ((iQuery & FD_QUERY_LINEAR_THRESHOLD) && pfc->ulHdmxPosTable == 0 && pfnt->ulAdvanceWidthPos)
    fLinearWidth = QueryLinearAdvanceWidth (pfc, pfnt, pfc->fgo.glyphIndex, pbmm);

  if ((pfc->fStatus & FD_STATUS_GRID_FIT) == 0)
  {
      // Set up the call back functions
    pfc->fgi.traceGridFitFunc = (voidFunc) pfc->traceFunc;

    if (fs__Contour (&pfc->fgi, &pfc->fgo, !((iQuery & FD_QUERY_NOHINT))))
      return ERROR;

    pfc->fStatus |= FD_STATUS_GRID_FIT;
  }

  if (iQuery & (FD_QUERY_BITMAPMETRICS | FD_QUERY_CHARIMAGE))
    if ((pfc->fStatus & FD_STATUS_BITMAPSIZE) == 0)
    {
      if (fs_FindBitMapSize (&pfc->fgi, &pfc->fgo))
        return ERROR;

      pfc->fStatus |= FD_STATUS_BITMAPSIZE;
    }

  if ((iQuery & FD_QUERY_CHARIMAGE))
  {
    unsigned long ulScanSize = (unsigned long) pfc->fgo.memorySizes [5] + (unsigned) pfc->fgo.memorySizes [6] + (unsigned) pfc->fgo.memorySizes [7];

      // Make sure that the mem allocated is less than 64 Kb
    if (ulScanSize >= 0x10000)
      return ERROR;

      // alloc the memory segment
    pfc->fgi.memoryBases [5] = fs_malloc ((unsigned) ulScanSize);
    pfc->fgi.memoryBases [6] = pfc->fgi.memoryBases [5] + (unsigned) pfc->fgo.memorySizes [5];
    pfc->fgi.memoryBases [7] = pfc->fgi.memoryBases [6] + (unsigned) pfc->fgo.memorySizes [6];

    if (!pfc->fgi.memoryBases [5] || fs_ContourScan (&pfc->fgi, &pfc->fgo))
    {
      if (pfc->fgi.memoryBases [5])
        fs_free (pfc->fgi.memoryBases [5]);
      return ERROR;
    }

      // compute the buffer length
    cCharSize = pfc->fgo.bitMapInfo.rowBytes * (pfc->fgo.bitMapInfo.bounds.yMax - pfc->fgo.bitMapInfo.bounds.yMin);

      // copy the bits of the bitmap
    if (pcat->pBuffer)
      memcpy ((PCH) pcat->pBuffer, (PCH) pfc->fgo.bitMapInfo.baseAddr, (unsigned) min (pcat->cbLen, cCharSize));

      // fs_free the space for the scaler bitmaps
    fs_free (pfc->fgi.memoryBases [5]);
    pfc->fStatus &= ~(FD_STATUS_BITMAPSIZE);
  }

  if (iQuery & FD_QUERY_BITMAPMETRICS)
  {
    long  xMin, xMax, yMin, yMax;

    pbmm->sizlExtent.cx = pfc->fgo.bitMapInfo.bounds.xMax - pfc->fgo.bitMapInfo.bounds.xMin;
    pbmm->sizlExtent.cy = pfc->fgo.bitMapInfo.bounds.yMax - pfc->fgo.bitMapInfo.bounds.yMin;

    if (Shifts)
    {

        // compute the glyph bounding box with the full acuracy
      xMax = (((long) pfc->fgo.bitMapInfo.bounds_26dot6.xMax << Shifts) + HALFM) >> PIXSHIFT;
      xMin = (((long) pfc->fgo.bitMapInfo.bounds_26dot6.xMin << Shifts) + HALFM) >> PIXSHIFT;
      yMax = (((long) pfc->fgo.bitMapInfo.bounds_26dot6.yMax << Shifts) + HALFM) >> PIXSHIFT;
      yMin = (((long) pfc->fgo.bitMapInfo.bounds_26dot6.yMin << Shifts) + HALFM) >> PIXSHIFT;

      pbmm->sizlExtent.cx = xMax - xMin;
      pbmm->sizlExtent.cy = yMax - yMin;
    }

    * (vectorType FAR *) &pbmm->pfxOrigin = pfc->fgo.metricInfo.devLeftSideBearing;

    if (Shifts)
    {
        // compute the glyph bounding box with the full acuracy
      pbmm->pfxOrigin.x = (pbmm->pfxOrigin.x << Shifts) + ((long) ((int) xMin - ((int) pfc->fgo.bitMapInfo.bounds.xMin << Shifts)) << 16);
      pbmm->pfxOrigin.y = (pbmm->pfxOrigin.y << Shifts) + ((long) ((int) yMax - ((int) pfc->fgo.bitMapInfo.bounds.yMax << Shifts)) << 16);
    }
   }

    // This 2 are always available
  if (!fLinearWidth)
  {
    * (vectorType FAR *) &pbmm->pfxCharInc = pfc->fgo.metricInfo.devAdvanceWidth;

    if (Shifts)
    {
      pbmm->pfxCharInc.x <<= Shifts;
      pbmm->pfxCharInc.y <<= Shifts;
    }

      // Do rounding in the same way as the hdmx table get filled
    if ((iQuery & FD_QUERY_LINEAR_THRESHOLD))
    {
      pbmm->pfxCharInc.x = (pbmm->pfxCharInc.x + 0x8000) & 0xffff0000;
      pbmm->pfxCharInc.y = (pbmm->pfxCharInc.y + 0x8000) & 0xffff0000;
    }
  }

  if (iQuery & FD_QUERY_OUTLINE)
    cCharSize = FillPolygon (pfc, pcat->pBuffer, (unsigned) pcat->cbLen);

  if (iQuery & 0x20)
    cCharSize = FillPolygon2 (pfc, pcat->pBuffer, (unsigned) pcat->cbLen);

  return cCharSize;
}

/************************** Public Routine *****************************\
* int ComputeWidthTable (pfc, pBuffer, cb, pagi, giStart)
*
*   Returns:
*       None
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

PRIVATE int ComputeWidthTable (pfc, pBuffer, cb, pagi, giStart)
PFC      pfc;
PBYTE    pBuffer;
unsigned cb;
PGLYPH   pagi;
GLYPH    giStart;
{
  PFONT     pfnt;
  GLYPH     gi;
  BITMAPMETRICS bmm;
  HDMXTABLE   FAR *pHdmxTable;
  int       Ret = TRUE;

    // Get the currently selected font
  pfnt = pfc->pfnt;
  pfc->fgi.traceGridFitFunc = (voidFunc) pfc->traceFunc;

    // Easy case if the width Table is already available
  if (pfc->ulHdmxPosTable && (pHdmxTable = (HDMXTABLE FAR *) SfntReadFragment (pfc->fgi.clientID, pfc->ulHdmxPosTable, pfc->cHdmxRecord)))
  {
    for (cb /= sizeof (USHORT); cb; cb--)
    {
      if (pagi == NULL)
      {
        pfc->fgi.characterCode = UNICODE (pfnt->fCvMac, giStart);
        giStart++;
      }
      else
      {
        pfc->fgi.characterCode = UNICODE (pfnt->fCvMac, *pagi);
        pagi++;
      }

      if (fs_NewGlyph (&pfc->fgi, &pfc->fgo))
      {
        Ret = FALSE;
        break;
      }
      *((PSHORT) pBuffer)++ = pHdmxTable->aucInc [pfc->fgo.glyphIndex];
    }
    ReleaseSFNT (pHdmxTable);
    return Ret;
  }

  for (gi = giStart ; gi < giStart + (USHORT) (cb / sizeof (USHORT)); gi++)
  {
    if (pagi == NULL)
      pfc->fgi.characterCode = UNICODE (pfnt->fCvMac, gi);
    else
    {
      pfc->fgi.characterCode = UNICODE (pfnt->fCvMac, *pagi);
      pagi++;
    }

    if (fs_NewGlyph (&pfc->fgi, &pfc->fgo))
      return FALSE;

      // Get the advance width
    if (pfnt->ulAdvanceWidthPos == 0 || !QueryLinearAdvanceWidth (pfc, pfnt, pfc->fgo.glyphIndex, &bmm))
    {
        // Painfull stuff, gridfit
      if (fs__Contour (&pfc->fgi, &pfc->fgo, true))
        return FALSE;

      *((PSHORT) pBuffer)++ = (SHORT)(((pfc->fgo.metricInfo.devAdvanceWidth.x << pfc->Shifts) + 0x8000) >> 16);
    }
    else
      *((PSHORT) pBuffer)++ = (SHORT)(bmm.pfxCharInc.x >> 16);
  }
  return TRUE;
}

/* a, b, c  always > 0) */

PRIVATE int QueryLinearAdvanceWidth (PFC pfc, PFONT pfnt, unsigned gi, PBITMAPMETRICS pbmm)
{
  unsigned char FAR *pch;
  unsigned          Height;

  if ((pfc->fStatus & FD_MORE_THAN_STRETCH) == 0)
  {
    if (pfnt->ulAdvanceWidthPos != (ULONG) -1)
    {
      if (pch = (unsigned char FAR *) SfntReadFragment (pfc->fgi.clientID, pfnt->ulAdvanceWidthPos + gi, 1))
      {
        Height = (unsigned) *pch;
        ReleaseSFNT (pch);
      }

      if (pch == NULL || (int) Height > pfc->Mx11)
        return FALSE;
    }

    if (fs_GetAdvanceWidth (&pfc->fgi, &pfc->fgo) == 0)
    {
      pbmm->pfxCharInc.y = 0;
#ifndef M_I86LM /* Hack, if large model means special test case don't need that line */
      pbmm->pfxCharInc.x = (FIXED) MulDivShorts ((short) pfc->fgo.metricInfo.advanceWidth.x, pfc->Mx00, pfnt->sEmSquareSize) << 16;
#endif
      return TRUE;
    }
  }

  return FALSE;
}

short   SystemPSP = 0;
char    *szFontFile = NULL;
PFILE   fpFont = -1;

voidPtr FdLoadPage (PFONT pfnt, unsigned Start)
{
  PSZ   pch;
  short uPSP;

#ifdef ROM
  // should never happen...
  if (!pfnt->cPages)
    return NULL;
#endif

    // Allocate first the data segment
  if ((pfnt->paSel [Start] = (pfnt->paSel [Start] == NULL ? FdAllocSeg (PAGE_SIZE) : FdReAllocSeg (pfnt->paSel [Start], PAGE_SIZE))) == NULL)
    return NULL;

    // Then lock it
  if ((pch = FdLockSeg (pfnt->paSel [Start])) == NULL)
    return NULL;

    // Now set the PSP to the system one.
  uPSP = GetPSP ();
  SetPSP (SystemPSP);

    // Cache the file name
  if (fpFont == -1 || strcmp (szFontFile, pfnt->achFileName) != 0)
  {
    unsigned  uFileLen = strlen (pfnt->achFileName) + 1;

      //Close the file
    if (fpFont != -1)
    {
      close (fpFont);
      fpFont = -1;
    }

      // delete the memory allocated for the filename
    if (szFontFile)
      fs_free (szFontFile);

      // allocate some memory for the filename
    if (szFontFile = fs_malloc (uFileLen))
      memcpy (szFontFile, pfnt->achFileName, uFileLen);
    else
      goto exit_lp;

    if ((fpFont = open (pfnt->achFileName, 0x80 | O_RDONLY | OF_SHARE_DENY_WRITE)) == -1)
    {
      fs_free (szFontFile);
exit_lp:
      SetPSP (uPSP);
      FdUnlockSeg (pfnt->paSel [Start]);
      return NULL;
    }
  }

  lseek (fpFont, PAGE_SIZE * (long) Start, SEEK_SET);
  read (fpFont, pch, PAGE_SIZE);
  SetPSP (uPSP);
  return pch;
}

// Offset within a page
#define PAGE(x)   ((unsigned) (x) & (PAGE_SIZE - 1))

voidPtr SfntReadFragment (long ulClientID, long offset, long length)
{
  PFONT     pfnt = MAKE_PFONT (ulClientID);
  PSZ       pch;
  unsigned  Start, Start2, End;

#ifdef ROM
  if (!pfnt->cPages)
    {
      char huge * lpT;
      char * pchAlloc, * pchT;

      lpT = (char huge *)MAKELONG(0,pfnt->paSel) + offset;

      Start = (USHORT)(offset / 65536L);
      End = (USHORT)((offset + length) / 65536L);

      if (Start == End)
	{
	  return lpT;
	}

      pchT = pchAlloc = fs_malloc((unsigned)length);
      if (!pchAlloc)
	  return NULL;

      while (length--)
	  *pchT++ = *lpT++;

      return pchAlloc;
    }
#endif

    // Get the first page and last page the memory block fits in.
  Start = Start2 = (USHORT) ((offset) / PAGE_SIZE);
  End            = (USHORT) ((offset + length) / PAGE_SIZE);

    // Fast case return the address in the segment
  if (Start == End)
  {
      // Load the segment if necessary
    if (pfnt->paSel [Start] == NULL || (pch = FdLockSeg (pfnt->paSel [Start])) == NULL)
      if ((pch = FdLoadPage (pfnt, Start)) == NULL)
        return NULL;
    return (pch + PAGE (offset));
  }
    // Slow Case
  else
  {
    char      *pchAlloc, *pchAlloc2;
    unsigned  off, len;   // Offset and length within a page

    if ((pchAlloc = pchAlloc2 = fs_malloc ((unsigned) length)) == NULL)
      return NULL;

    off = PAGE (offset);
    len = PAGE_SIZE - PAGE (offset);

    while (Start <= End)
    {
      if (pfnt->paSel [Start] == NULL || (pch = FdLockSeg (pfnt->paSel [Start])) == NULL)
        if ((pch = FdLoadPage (pfnt, Start)) == NULL)
        {
          // Need to Unlock all the previous pages and deallocate the memory
          while (Start2 < Start)
            FdUnlockSeg (pfnt->paSel [Start2++]);
          fs_free (pchAlloc2);
          return NULL;
        }

        // copy the bytes
      memcpy (pchAlloc, pch + off, len);

        // Unlock the seg
      FdUnlockSeg (pfnt->paSel [Start]);

        // Advance all the positions
      pchAlloc += len;
      length -= len;
      off = 0;
      len = (++Start != End) ? PAGE_SIZE : (unsigned) length;
    }
    return pchAlloc2;
  }
}

#ifndef M_I386
char FAR * far SfntReadFragmentFar (long ulClientID, long offset, long length)
{
  return SfntReadFragment (ulClientID, offset, length);
}
#endif

void ReleaseSFNT (voidPtr p)
{
#ifndef M_I386
    // Check if the memory gets allocated
  if ((_segment) p == _segname("_DATA"))
    fs_free (MEM_A (p));
  else
#endif
    FdUnlockSeg (SELECTOROF (p));
}


/************************** Private Routine ****************************\
* LONG ComputeKernPairs (pfc, pBuffer, cb, pagi, giStart)
*
*   Returns:
*       None
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

//#pragma alloc_text (_FD_MAC, ComputeKernPairs)

typedef struct {
  uint16          left;
  uint16          right;
  FUnit           value;
} sfnt_KernPairF0;

typedef struct {
  uint16          cPairs;
  uint16          searchRange;
  uint16          entrySelect;
  uint16          rangeShift;
  sfnt_KernPairF0 Pairs [0];
} sfnt_KernF0;

PRIVATE LONG FAR ComputeKernPairs (pfc, pBuffer, cb, pagi, giStart)
PFC      pfc;
PBYTE    pBuffer;
unsigned cb;
PGLYPH   pagi;
GLYPH    giStart;
{
  PFONT           pfnt;
  unsigned        cTables;
  unsigned        cKernTable;
  sfnt_KernInfo   *pKernTable;
  sfnt_KernSubTable *pSubTable;
  FD_KERNINGPAIRS FAR *pClientPairs = (FD_KERNINGPAIRS FAR *) pBuffer;
  LONG            Ret = ERROR;

    // Get the currently selected font
  pfnt = pfc->pfnt;

    // retreive the kerning table, test for Error or null table
  if ((cKernTable = (unsigned) FdQueryMetrics ((HFF) pfnt, tag_Kerning, 0, NULL, -1)) != (unsigned) ERROR)
  {
      // Allocate a buffer for the kerning table
    if ((pKernTable = fs_malloc (cKernTable)) != NULL)
    {
      if ((unsigned) FdQueryMetrics ((HFF) pfnt, tag_Kerning, 0, (PVOID) pKernTable, cKernTable) == cKernTable)
      {
          // Read version 0 only
        if (pKernTable->version == 0)
        {
          cTables = SWAPW (pKernTable->nTables);
          for (pSubTable = pKernTable->SubTable; cTables--; pSubTable = (sfnt_KernSubTable *) ((char *) pSubTable + SWAPW (pSubTable->length)))
            if (pSubTable->coverage == 0x100)
            {
              unsigned        cPairs = ((sfnt_KernF0 *) ((char *) pSubTable + sizeof (sfnt_KernSubTable)))->cPairs;
              sfnt_KernPairF0 *pPairs = (sfnt_KernPairF0 *) ((char *) pSubTable + sizeof (sfnt_KernSubTable) + sizeof (sfnt_KernF0));

              cPairs = SWAPW (cPairs);
                // Skip if just the length is required
              if (pBuffer != NULL)
              {
                GLYPH           *pGi2Code;
                fsg_SplineKey   *key = (fsg_SplineKey *)pfc->fgi.memoryBases[KEY_PTR_BASE];
                unsigned        i;

                  // whole table, adjust cPair depending on buffer size
                cb /= sizeof (FD_KERNINGPAIRS);
                if (cb < cPairs)
                 cPairs = cb;

                  // Prepare an array gi to charcode
                if ((pGi2Code = fs_malloc (key->maxProfile.numGlyphs * sizeof (GLYPH))) == NULL)
                  cPairs = 0;
                else
                {
                  if (!InitGi2Code (pfnt, pGi2Code, key))
                    cPairs = 0;

                    // Fill in the
                  for (i = cPairs; i; i--, pClientPairs++, pPairs++)
                  {
                    pClientPairs->giFirst  = pGi2Code [SWAPW (pPairs->left)];
                    pClientPairs->giSecond = pGi2Code [SWAPW (pPairs->right)];
                    pClientPairs->sKerningAmount = SWAPW (pPairs->value);
                    pClientPairs->sKerningAmount = MulDivShorts (pClientPairs->sKerningAmount, pfc->Mx00, pfnt->sEmSquareSize);
                  }
                  fs_free (pGi2Code);
                }
              }
              Ret = cPairs * sizeof (FD_KERNINGPAIRS);
              break;
            }
        }
      }
      fs_free (pKernTable);
    }
  }
  return Ret;
}

#include "privsfnt.h"

uint16 sfnt_ComputeIndex0 (uint8 FAR * mapping, uint16 charCode);
uint16 sfnt_ComputeIndex4 (uint8 FAR * mapping, uint16 charCode);
uint16 sfnt_ComputeIndex6 (uint8 FAR * mapping, uint16 charCode);

typedef struct {
  uint16  firstCode;
  uint16  entryCount;
  uint16  glyphIdArray [1];
} sfnt_mappingTable6;

typedef struct {
  uint16  segCountX2;
  uint16  searchRange;
  uint16  entrySelector;
  uint16  rangeShift;
  uint16  endCount [1];
} sfnt_mappingTable4;

PRIVATE int FAR InitGi2Code (PFONT pfnt, GLYPH *pGi2Code, fsg_SplineKey *key)
{
  uint8 FAR *mappingPtrOrg = (uint8 FAR *)sfnt_GetTablePtr (key, sfnt_charToIndexMap, false);
  uint8 FAR *mapping    = mappingPtrOrg + key->mappOffset;
  int       i;
  uint16    ch, chStart, chLast;

    // Sanity check
  if (mappingPtrOrg ==NULL)
    return 0;

  if (key->mappingF == sfnt_ComputeIndex0)
  {
    for (i = 0; i < 256; i++)
      pGi2Code [mapping [i]] = UNICODE (pfnt->fCvMac, i);
  }
  else
    if (key->mappingF == sfnt_ComputeIndex6)
    {
      sfnt_mappingTable6 FAR *Table6 = (sfnt_mappingTable6 FAR *) mapping;

      for (i = SWAPW (Table6->firstCode); i < SWAPW (Table6->entryCount); i++)
        pGi2Code [SWAPW (Table6->glyphIdArray [i])] = UNICODE (pfnt->fCvMac, i);
    }
    else
      if (key->mappingF == sfnt_ComputeIndex4)
      {
        sfnt_mappingTable4 FAR *Table4 = (sfnt_mappingTable4 FAR *) mapping;
        int                     segCountX2 = (int) SWAPW (Table4->segCountX2);
        uint16             FAR *pEndCode = (uint16 FAR *) &Table4->endCount;
        uint16             FAR *pStartCode = (uint16 FAR *) ((char FAR *) &Table4->endCount + 1 * segCountX2 + 2);
        uint16             FAR *pIdDelta = (uint16 FAR *)((char FAR *) &Table4->endCount + 2 * segCountX2 + 2);
        uint16             FAR *pRangeOffset = (uint16 FAR *)((char FAR *) &Table4->endCount + 3 * segCountX2 + 2);
        uint16             FAR *glyphArray = (uint16 FAR *)((char FAR *) &Table4->endCount + 4 * segCountX2 + 2);
        int                Delta, RangeOffset;
        uint16             gi;

        pGi2Code [0] = 0;
        for (i = 0, gi = 0; i < segCountX2 / 2 - 1; i++)
          for (ch = chStart = SWAPW (pStartCode [i]), chLast = SWAPW (pEndCode [i]), Delta = (int) SWAPW (pIdDelta [i]), RangeOffset = (int) SWAPW (pRangeOffset [i]); ch < chLast; ch++)
          {
            if (RangeOffset)
            {
              gi = * (uint16 FAR *)((char FAR *) &pRangeOffset [i] + RangeOffset +  (int) (ch - chStart) * 2);
              gi = SWAPW (gi);
              if (gi)
                gi += Delta;
              pGi2Code [gi] = UNICODE (pfnt->fCvMac, ch);
            }
            else
              pGi2Code [(int) ch + Delta] = UNICODE (pfnt->fCvMac, ch);
          }
      }

  RELEASESFNTFRAG(key, mappingPtrOrg);
  return 1;
}
