//--------------------------------------------------------------------
//  newdib2.c  - C functions supporting newdib.c
// 
//  helper functions in this module are initialization functions
//  since the loss in efficiency in writing them in C is minimal.
//
//  functions which are executed repeatedly are in newdib3.asm
//
//  WHEN  TO  USE  WHAT  COLOR  MAP  FUNCTION:
//
//  Dib Format      Dest Format     Dithering Used      function
// - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
//  1, 4, 8         1 Plane          Yes or No      Build256ColorMap
//                                                      colors = 3
//
//  24              1 Plane          Yes or No      MakeRGBtables
//                                                      colors = 3
//
//  1, 4, 8         3 Plane             No          Build8ColorMap
//
//  1, 4, 8         3 Plane             Yes         Build256ColorMap
//                                                      colors = 0, 1, 2
//
//  24              3 Plane             No          MakeBWTable
//
//  24              3 Plane             Yes         MakeRGBtables
//                                                      colors = 0, 1, 2
//--------------------------------------------------------------------

#include  "generic.h"
#include  "dib.h"

typedef RGBQUAD FAR *LPRGBQUAD;


//-------------------* Build8ColorMap *-----------------------------
//
// this color translation table is used for DIBS with 1, 4 and 8
// bits per pixel.  (if No dithering is to be performed)
// The format of the color map is
// an array of 2 ** bpp bytes.  only the lower three bits of each
// byte are meaningful.   
// The bits in ColorMap are to be interpreted as follows:  
//      0x04  means turn on red
//      0x02  means turn on green
//      0x01  means turn on blue
// The DIB pixel value is used to index this color table directly.
// 
// This color table is initialized from the Color Table which 
// follows the DIB header.
// 
//--------------------------------------------------------------------

void  NEAR  PASCAL  Build8ColorMap(lpBitmapHdr, lpColorMap, gamma)
LPBITMAPINFOHEADER lpBitmapHdr;
BYTE FAR *lpColorMap;
short  gamma;
{

    int table_size;
    LPRGBQUAD lppal;
    BYTE  intense;

    if (lpBitmapHdr->biBitCount == 24)
        return;

    table_size = (1 << lpBitmapHdr->biBitCount);

    if(lpBitmapHdr->biClrUsed && lpBitmapHdr->biClrUsed < table_size)
        table_size = lpBitmapHdr->biClrUsed ;

    lppal = (LPRGBQUAD)((LPSTR)lpBitmapHdr + lpBitmapHdr->biSize);

    while (table_size--) 
    {
        intense = gammaCorrection(lppal->rgbRed, gamma);
        *lpColorMap = intense >> 5 & 0x04;
        intense = gammaCorrection(lppal->rgbGreen, gamma);
        *lpColorMap |= intense >> 6 & 0x02;
        intense = gammaCorrection(lppal->rgbBlue, gamma);
        *lpColorMap |= intense >> 7;
        lpColorMap++;
        lppal++;
    }
}


//--------------------* Build256ColorMap *-------------------------------
//
//  creates an array of bytes which represents the intensity corresponding
//  to a DIB palette value (which is used as the index to this array).
//  This ColorMap is used for DIB formats of 1, 4 or 8 bpp
//  imaging to a one Plane Destination  or to a 3 plane Destination
//  if Halftoning is used.
//
//  each byte in the ColorMap does represent an intensity value 
//  ranging from 0 to 255.
//  The 'colors' parameter determines whether ColorMap produced will
//  be the weighted average of all three colors or
//  just one particular color.  A color table representing just one
//  color is used when performing Halftoning to a 3 plane destination.
//  Each pass of color halftoning is identical to that performed 
//  on a one Plane dest. except for the ColorMap used.  A 'colors'
//  value of 0-2 causes the colorMap to represent the intensity of
//  just one of the three Primary colors - Red, Green or Blue.
//  A 'colors' value of 3 results in the weighted average of all
//  three colors to be placed in the ColorMap.
//
//  The ColorMap is used directly as a translation table, directly 
//  converting  The DIB value to an 8 bit intensity.
//------------------------------------------------------------------------

void NEAR  PASCAL  Build256ColorMap(
LPBITMAPINFOHEADER lpBitmapHdr, 
BYTE FAR *lpColorMap,
short  gamma,
BYTE  colors)
{
    WORD  table_size;
    LPRGBQUAD lppal;
    BYTE  intense, red, green, blue;

    if (lpBitmapHdr->biBitCount == 24)
        return;

    table_size = (1 << lpBitmapHdr->biBitCount);

    if(lpBitmapHdr->biClrUsed && lpBitmapHdr->biClrUsed < table_size)
        table_size = lpBitmapHdr->biClrUsed ;

    lppal = (LPRGBQUAD)((LPSTR)lpBitmapHdr + lpBitmapHdr->biSize);

    switch (colors)
    {
      case  3:  //  weighted average of 3 colors
        while (table_size--) 
        {
            red = gammaCorrection(lppal->rgbRed, gamma);
            green = gammaCorrection(lppal->rgbGreen, gamma);
            blue = gammaCorrection(lppal->rgbBlue, gamma);
            *lpColorMap++ = INTENSITY(red, green, blue);
            lppal++;
        }
        break;
      case  0:  //  table only contains red contributions
        while (table_size--) 
        {
            *lpColorMap++ = gammaCorrection(lppal->rgbRed, gamma);
            lppal++;
        }
        break;
      case  1:  //  table only contains Green contributions
        while (table_size--) 
        {
            *lpColorMap++ = gammaCorrection(lppal->rgbGreen, gamma);
            lppal++;
        }
        break;
      case  2:  //  table only contains Blue contributions
        while (table_size--) 
        {
            *lpColorMap++ = gammaCorrection(lppal->rgbBlue, gamma);
            lppal++;
        }
        break;
    }
}


//------------------* MakeBWTable *------------------------------------
//
//  creates 1 bit corrected intensity table in lpColorMap
//  used only if (biBitCount == 24  &&  nPlanes = 3)  no dithering
//  this is used to generate the 3 bit bytes
//  (described in the Header for Build8ColorMap)  
//  on the fly as each pixel is read from the DIB. 
//
//---------------------------------------------------------------------

void  NEAR  PASCAL  MakeBWTable(lpColorMap, gamma)
LPBYTE  lpColorMap;
short   gamma;
{
    WORD  i;

    for( i = 0 ; i < 256 ; i++)
        *lpColorMap++ = gammaCorrection((BYTE)i, gamma) >> 7;
        //  !!! works only if right shift does not extend sign bit. (SHR)
}


//-------------------* MakeRGBtables *-------------------------------
//
//  This function produces a set of three 256 element byte arrays.
//  To be used by 24 bits/pixel format DIBS when halftoning
//  is to be performed.
//  3 intensity tables are produced, one each for Red, Green and Blue.  
//  namely RedMap[256], GreenMap[256], BlueMap[256].
//
//  Usage:  One plane destinations:  The objective to to generate a
//  one byte monochrome intensity value given three bytes which
//  specify the intensity of each color: Red, Green, Blue.
//  The corrected intensity
//  for any rgb triple (red, green, blue) is obtained by adding
//  one value from each of the three arrays as shown:
//  Intensity = RedMap[red] + GreenMap[green] + BlueMap[blue].
//
//  The 3 arrays are initialized for this usage if the 'colors'
//  parameter is set to 3.
//
//  Three plane destinations with Halftoning:  The source DIB is
//  read 3 times, each pass extracting intensity information for
//  one color.  The output of each pass is written to the corresponding 
//  Destination Plane.  Each pass is identical to a pass performing
//  halftoning on a 1 Plane destination except for the different
//  Color Mapping Tables used.   If the 'colors' parameter is
//  set to 0-2, the 3 Color Tables produced by MakeBWTable are
//  made to isolate the Red, Green and Blue colors in the bitmap
//  respectively.  Consequently the halftone image written to the destination
//  Plane  represents the intensity of just that Primary color.
//-----------------------------------------------------------------------


void  NEAR  PASCAL  MakeRGBtables(lpColorMap, gamma, colors)
LPBYTE  lpColorMap;
short   gamma;
BYTE    colors;
{
    // creates three 8 bit corrected intensity tables in lpColorMap
    //  one each for Red, Green and Blue.  The corrected intensity
    //  for any rgb triple (red, green, blue) is given by:
    // Intensity = RedMap[red] + GreenMap[green] + BlueMap[blue].

    WORD  i;
    LPBYTE  RedMap, GreenMap, BlueMap, lpTemp;

    RedMap = lpColorMap;
    GreenMap = lpColorMap + 256;
    BlueMap = GreenMap + 256;

    if(colors == 3)
    {

        for(i = 0 ; i < 256 ; i++)
        {
            BYTE gamma_color;
            
            gamma_color = gammaCorrection((BYTE)i, gamma);

            *RedMap++   = INTENSITY(gamma_color, 0, 0);
            *GreenMap++ = INTENSITY(0, gamma_color, 0);
            *BlueMap++  = INTENSITY(0, 0, gamma_color);
        }
        return;
    }
    /* The other color modes fill only one component.  Use RedMap to
     * point to the non-zero component and GreenMap,BlueMap to point
     * to the zero components.
     */
    if(colors == 1)
    {
        lpTemp = RedMap;
        RedMap = GreenMap;
        GreenMap = lpTemp;
    }
    else if(colors == 2)
    {
        lpTemp = RedMap;
        RedMap = BlueMap;
        BlueMap = lpTemp;
    }

    for(i = 0 ; i < 256 ; i++)
    {
        *RedMap++ = gammaCorrection((BYTE)i, gamma);
        *GreenMap++ = *BlueMap++ = 0;
    }
}


//----------------* farGammaCorrection *----------------------
//
//  entry point for Far Calling Functions
//------------------------------------------------------------

BYTE  FAR   PASCAL  farGammaCorrection(intensity, sdc)
BYTE  intensity;
short  sdc;
{
    gammaCorrection(intensity, sdc);
}


//-----------------* gammaCorrection *-------------------------
//  implements non-linear intensity correction whereby
//  an 8 bit intensity value is mapped to a new 8 bit value.
//  The critical aspect being that 0 is mapped to 0 and
//  white (255) is mapped to white.
//
// The gamma correction function is an approximation of a non-linear function
//  similar to a square root curve.  
//  
//  Construction of curve:
//       Divide a 45 degree line into three equal pieces
//       Mark the point gamma * sqrt(2) along lines perpindicular to the
//           two intermediate points on the 45 degree line.  
//       Connect these two points with the origin and (255,255).
// 
//  To compute the gamma-corrected value the code must figure out which of
//  the three line segments the original value intersects and interpolate
//  along that line to get the gamma-corrected value.  This is determined
//  by comparing the value to (1/3-gamma) and (2/3-gamma).  
// 
//  The first and third line segments are straightforward interpolation 
//  formulas.  The middle line segment requires some derivation to
//  understand:
// 
//  The slope of the line is 45 degrees: m = 1
//  The line begins at (1/3-gamma,1/3+gamma)
//  The equation for a line is y-y1 = m(x-x1)
// 
//  y-(1/3+gamma) = 1(x-(1/3-gamma))
//  y = x - 1/3 + gamma + 1/3 + gamma
//  y = x + 2 gamma
// 
//
//---------------------------------------------------------------

BYTE  NEAR  PASCAL  gammaCorrection(intensity, sdc)
BYTE  intensity;
short  sdc;
{
    POINT  CornerA, CornerB;  //  3 dB corners
    char   gamma;
    BYTE   OneThird = 85, TwoThirds = 170, dX, dY;   // 256 / 3 = 85.
    //  assume gamma <= 64  and  gamma >= -64.

    gamma = (char)sdc;
    CornerA.x = OneThird - gamma;
    
    if(intensity < CornerA.x)
    {
        CornerA.y = OneThird + gamma;
        return(CornerA.y * intensity / CornerA.x);
    }
    CornerB.x = CornerA.x + OneThird;

    if(intensity < CornerB.x)
        return(gamma + gamma + intensity);
    CornerB.y = gamma + TwoThirds;
    dY = 255 - CornerB.y;
    dX = 255 - CornerB.x;

    return(CornerB.y + dY * (intensity - CornerB.x) / dX);
}


//--------------------* GetSrcScan *----------------------------------
//  this routine checks to see if the DIB scanline in lpScanLine
//  crosses a segment boundary, if it does, it copies
//  the scanline to lpScanBuf.   This limits the Max length of
//  each DIB scanline to < 64k.  A pointer to either the original
//  DIB scanline or its copy in lpScanBuf  is returned.
//  If the scanline does cross a segment, a call is made to
//  QueryAbort to yield control to other processes.
//---------------------------------------------------------------------

LPBYTE  NEAR  PASCAL  GetSrcScan(lpScanLine, lpScanBuf, nBytes, lpdv)
LPBYTE  lpScanLine, lpScanBuf;
WORD    nBytes;
LPDV    lpdv;
{    
    WORD  sOffset,
        overExtend;  // number of bytes in scanline 
                     //  extending into next segment
    
    sOffset = (WORD)lpScanLine;
    overExtend = sOffset + nBytes;
    if(overExtend - 1 < sOffset)    //  unsigned compare
    {
        nBytes -= overExtend;
        Copy(lpScanBuf, lpScanLine, nBytes);
        Copy(lpScanBuf + nBytes, (BYTE huge *)lpScanLine + nBytes,
                    overExtend);  

        // allow the user to do something while we
        // rasterize.  

	if (lpdv && lpdv->hDC  &&  !QueryAbort(lpdv->hDC, 0))
        {
             GlControl(lpdv, ABORTDOC, NULL, NULL);
             return((LPBYTE)NULL);
        }
        return(lpScanBuf);
    }
    return(lpScanLine);
}
