/*
        File:           sc.c

        Contains:       xxx put contents here xxx

        Written by:     xxx put writers here xxx

        Copyright:      c 1990 by Apple Computer, Inc., all rights reserved.

        Change History (most recent first):

	<15>    06/27/91        AC     Put back the banding code
	<14>    05/13/91        AC     Rewrote sc_mark and sc_markRows
	<13>    12/20/90        RB     Add ZERO macro to include 0 degrees in definition of interior
*/

/*
 * File: sc.c
 *
 * This module scanconverts a shape defined by quadratic B-splines
 *
 * The BASS project scan converter sub ERS describes the workings of this module.
 *
 *
 *  c Apple Computer Inc. 1987, 1988, 1989, 1990.
 *
 * History:
 * Work on this module began in the fall of 1987.
 * Written June 14, 1988 by Sampo Kaasila.
 *
 * Released for alpha on January 31, 1989.
 * 
 * Added experimental non breaking scan-conversion feature, Jan 9, 1990. ---Sampo
 * 
 */

/* sc_ScanChar */
#define BAD_START_POINT_ERR	    0x1301	// these values were taken from
#define SCAN_ERR		    0x1302	// FSError.h
#define NO_ERR			    0x0000

#define multlong(a,b) SHORTMUL(a,b) /* ((a)*(b)) */

// #include    "Fixmath.h"
#include    "FSCdefs.h" 	    // contains basic type definitions
// #include    "sfnt.h"
// #include    "fnt.h"
#include    "sc.h"		    // contains defs specific to this module
// #include    "FSError.h"
#include    "gdimisc.h"

#ifndef PRIVATE
#define PRIVATE 
#endif 


#ifdef SEGMENT_LINK
#pragma segment SC_C
#endif

#if 0
#ifdef  INTEL

static uint32 aulInvPixMask [32] =
{
  0x00000080, 0x00000040, 0x00000020, 0x00000010,
  0x00000008, 0x00000004, 0x00000002, 0x00000001,
  0x00008000, 0x00004000, 0x00002000, 0x00001000,
  0x00000800, 0x00000400, 0x00000200, 0x00000100,
  0x00800000, 0x00400000, 0x00200000, 0x00100000,
  0x00080000, 0x00040000, 0x00020000, 0x00010000,
  0x80000000, 0x40000000, 0x20000000, 0x10000000,
  0x08000000, 0x04000000, 0x02000000, 0x01000000
};

#define MASK_INVPIX(mask,val)   mask = aulInvPixMask [val]

#else

#define MASK_INVPIX(mask,val)   mask >>= (val)

#endif
#endif

/* prototype of external functions  */
int16 near DrawGlyph(sc_BitMapData *, int16 *, int16, int16,
		     GLYPHMETRICS far *, sc_GlobalData *, int16 far *);

int FAR DrawOutline(int16 *, int, int, GLYPHMETRICS far *,
		    int16 far *, int16 far *);

/* Private prototypes */
PRIVATE void near sc_FindExtrema (sc_CharDataType *, sc_BitMapData *);
PRIVATE void sc_mark (F26Dot6 *pntbx, F26Dot6 *pntby, F26Dot6 *pntx, F26Dot6 *pnty, F26Dot6 *pnte) ;
PRIVATE void sortRows (sc_BitMapData *bbox, FHPINT16 lowRowP, FHPINT16 highRowP);
PRIVATE int sc_DrawParabola (F26Dot6, F26Dot6, F26Dot6, F26Dot6, F26Dot6,
			     F26Dot6, LPP26DOT6, LPP26DOT6,
			     unsigned far *, int16);
PRIVATE FHPINT16 near sc_lineInit (HPINT16, FHPINT16, int16, int16, int16);

PRIVATE void DDA_1_XY (void) ;
PRIVATE void DDA_2_XY (void) ;
PRIVATE void DDA_3_XY (void) ;
PRIVATE void DDA_4_XY (void) ;
PRIVATE void DDA_1_Y (void) ;
PRIVATE void DDA_2_Y (void) ;
PRIVATE void DDA_3_Y (void) ;
PRIVATE void DDA_4_Y (void) ;
PRIVATE int sc_ScanChar (sc_CharDataType *, sc_GlobalData *, sc_BitMapData *,
			 int16, int16);

/*
//----------------------------------------------------------------------------
// define static data that will be needed by the DDAs. This is made static 
// so that parameters will not have to be passed around.    
//-----------------------------------------------------------------------------
 */

int32 r = 0, incX = 0, incY = 0;
int16 jx = 0, jy = 0, endx = 0, endy = 0, wideY = 0;
FHPINT16 lowRowP = 0, highRowP = 0 ;
FHPINT16 yBase=0, py=0;

#ifndef IN_ASM

/* 
// CAUTION. The value of DO_STUBS is chosen to be 5 because the DDA routines
// that are used when stub crossings are needed start after 5 addresses in
// the DDA jump table. PLEAE BE VERY CAREFUL WHEN CHANIGING THIS VALUE.
 */
#define DO_STUBS    5           
#else /* code is in assembly */

/* 
// premultiply DOS_STUB by 2 for efficient word access of the DDA table in 
// assembly. PLEASE BE VERY CAREFUL IN CHANGING THIS VALUE.
 */

#define DO_STUBS    5 * 2
#endif


/*--------------------------------------------------------------------------*/
/* This funtion is called to render an outline defined in the rasterizer's  */
/* native format.							    */
/*--------------------------------------------------------------------------*/

int FAR DrawOutline(int16 *pDC, int nX, int nY,
		    GLYPHMETRICS far *lpGm, int16 far *lpRealGlyphData,
		    int16 far *lpClip)
{
static sc_BitMapData bmpdata;		// need to put this stuff into our DS
static sc_CharDataType GlyphData;	// automatic data
HANDLE hGData, hYLines, hYBase;
sc_GlobalData *pGData;
int retval=SCAN_ERR;
ArrayIndex i=2, j, k;
FHPINT16 wRealYBase;

  if(!(lpGm->gmBlackBoxX) || !(lpGm->gmBlackBoxY))
    return NO_ERR;			// trivial validity check

  if((nX + lpGm->gmGlyphOriginX > lpClip[2]) ||
     ((int16)(nX + lpGm->gmGlyphOriginX + lpGm->gmBlackBoxX) < lpClip[0]))
    return NO_ERR;			// trivial rejection in X

/* first fill in GlyphData structure	*/

  GlyphData.nc=lpRealGlyphData[0];	// first word is number of contours
  i=i+((GlyphData.nc+1) & ~1);
  GlyphData.sp=(int16 far *)&lpRealGlyphData[2];
  GlyphData.ep=(int16 far *)&lpRealGlyphData[i];
  i=i+((GlyphData.nc+1) & ~1);
  GlyphData.onCurve=(int8 far *)&lpRealGlyphData[i];
  i <<= 1;				// make it an int8 (byte) index
  j = ((GlyphData.ep[GlyphData.nc-1]+4)& ~3);
  k = GlyphData.ep[GlyphData.nc-1]+1;	// get total number of data points
  GlyphData.x=(F26Dot6 far *)&((int8 far *)lpRealGlyphData)[i+j*sizeof(int8)];
  GlyphData.y=(F26Dot6 far *)&((int8 far *)lpRealGlyphData)[i+j*sizeof(int8)+k*sizeof(F26Dot6)];

/* now proceed by initializing the bitmap data structure    */

  sc_FindExtrema(&GlyphData, &bmpdata); // init bmpdata

/* do trivial rejection if zero black box */
  if (!bmpdata.high || !(bmpdata.bounds.xMax - bmpdata.bounds.xMin))
    goto Exit_1 ;

/* get memory for yLines & yBase in bmpdata */

  if(!(hYLines=GlobalAlloc(GMEM_MOVEABLE | GMEM_SHAREALL,
	(int32)bmpdata.high*(int32)((bmpdata.nYchanges+2)*sizeof(int16)))))
    goto Exit_1;
  if(!(hYBase=GlobalAlloc(GMEM_MOVEABLE | GMEM_SHAREALL,
	(int32)bmpdata.high*(int32)sizeof(int16 huge *))))
    goto Exit_2;
  if(!(hGData=LocalAlloc(LMEM_MOVEABLE, sizeof(sc_GlobalData))))
    goto Exit_3;
  LLock(hGData);
  bmpdata.yLines=(HPINT16)GlobalLock(hYLines);
  wRealYBase=bmpdata.yBase=(FHPINT16)GlobalLock(hYBase);
  pGData=(sc_GlobalData *)LMHtoP(hGData);

/* first we convert the outline into a list of on and off transitions.	*/
/* Then proceed by drawing the scanlines onto the destination surface.	*/

  if((retval=sc_ScanChar(&GlyphData, pGData, &bmpdata, bmpdata.bounds.yMin,
			 bmpdata.bounds.yMax))==NO_ERR) {
    bmpdata.yBase = wRealYBase;
    DrawGlyph(&bmpdata, pDC, nX, nY, lpGm, pGData, lpClip);
  }
  LUnlock(hGData);
  GlobalUnlock(hYLines);
  GlobalUnlock(hYBase);
  LocalFree(hGData);
Exit_3:
  GlobalFree(hYLines);
Exit_2:
  GlobalFree(hYBase);
Exit_1:
  return(retval);
}

/*-------------------------------------------------------------------------- */
/*
 * Returns the bitmap
 * This is the top level call to the scan converter.
 *
 * Assumes that (*handle)->bbox.xmin,...xmax,...ymin,...ymax
 * are already set by sc_FindExtrema ()
 *
 * PARAMETERS:
 *
 *
 * glyphPtr is a pointer to sc_CharDataType
 * scPtr is a pointer to sc_GlobalData.
 * lowBand   is lowest scan line to be included in the band.
 * highBand  is one greater than the highest scan line to be included in the band. <7>
 * scanKind contains flags that specify whether to do dropout control and what kind
 *      0 -> no dropout control
 *      bits 0-15 not equal 0 -> do dropout control
 *      if bit 16 is also on, do not do dropout control on 'stubs' 
*/

PRIVATE int sc_ScanChar (sc_CharDataType *glyphPtr, sc_GlobalData *scPtr,
	   sc_BitMapData *bbox, int16 lowBand, int16 highBand)
{
  F26Dot6 far *x = glyphPtr->x;
  F26Dot6 far *y = glyphPtr->y;
  register ArrayIndex i, endPt, nextPt;
  uint8 far *onCurve = glyphPtr->onCurve;
  ArrayIndex startPt, j;
  LoopCount ctr;
  sc_GlobalData *p;
  F26Dot6 *xp, *yp, *x0p, *y0p;
  register F26Dot6 xx, yy, xx0, yy0;
  int   quit;
  unsigned vecCount;

  bbox->yBase = sc_lineInit (bbox->yLines, bbox->yBase, bbox->high,
			     bbox->nYchanges, bbox->bounds.yMin);

/*------------------------------------------------------------------------*/
/* at this time set up yBase, xBase, marktype, wideX and wideY in static  */
/* varialbles. This will save us from passing these parameters to sc_mark */
/*------------------------------------------------------------------------*/

  yBase = bbox->yBase ;

#ifdef IN_ASM
  wideX = (bbox->nXchanges + 1) << 1;	/* premultiply by two for word access */
  wideY = (bbox->nYchanges + 1) << 1;	/* premultiply by two for word access */
#else
  wideY = bbox->nYchanges + 1   ;
#endif
/*------------------------------------------------------------------------*/

  lowRowP = bbox->yBase + lowBand;
  highRowP = bbox->yBase + highBand - 1;

  if (glyphPtr->nc == 0)
    return NO_ERR;
  p = scPtr;
  for (ctr = 0; ctr < glyphPtr->nc; ctr++)
  {
    x0p = xp = p->xPoints;
    y0p = yp = p->yPoints;
    startPt = i = glyphPtr->sp[ctr];
    endPt = glyphPtr->ep[ctr];

    if (startPt == endPt) 
      continue;
    quit = 0;
    vecCount = 1;
    if (onCurve[i] & ONCURVE) 
    {
      *xp++ = xx = x[i];
      *yp++ = yy = y[i++];
    } 
    else 
    {
      if (onCurve[endPt] & ONCURVE) 
      {
	startPt = endPt--;
	*xp++ = xx = x[startPt];
	*yp++ = yy = y[startPt];
      } 
      else 
      {
        *xp++ = xx = (F26Dot6) (((long) x[i] + x[endPt] + 1) >> 1);
        *yp++ = yy = (F26Dot6) (((long) y[i] + y[endPt] + 1) >> 1);
	goto Offcurve;
      }
    }
    while (true) 
    {
      while (onCurve[i] & ONCURVE)
      {
	if (++vecCount > MAXVECTORS)
	{ /*Ran out of local memory. Consume data and continue. */
	  sc_mark (x0p, y0p, x0p+1, y0p+1, yp-1) ;

	  x0p = p->xPoints + 2;     /* save data in points 0 and 1 for final */
	  y0p = p->yPoints + 2;
	  *x0p++ = * (xp - 2);	    /* save last vector to be future previous vector */
	  *x0p++ = * (xp - 1);
	  *y0p++ = * (yp - 2);
	  *y0p++ = * (yp - 1);
	  xp = x0p;		    /* start next processing with last vector */
	  x0p = p->xPoints + 2;
	  yp = y0p;
	  y0p = p->yPoints + 2;
	  vecCount = 5;
	}
	*xp++ = xx = x[i];
	*yp++ = yy = y[i];
	if (quit)
	{
	  goto sc_exit;
	}
	else
	{
	  i = i == endPt ? quit = 1, startPt : i + 1;
	}
      }

      do 
      {
Offcurve:               
	xx0 = xx;
	yy0 = yy;
				    /* nextPt = (j = i) + 1; */
	j = i;
	nextPt = i == endPt ? quit = 1, startPt : i + 1;
	if (onCurve[nextPt] & ONCURVE)
	{
	  xx = x[nextPt];
	  yy = y[nextPt];
	  i = nextPt;
	}
	else
	{
	  xx = (F26Dot6) (((long) x[i] + x[nextPt] + 1) >> 1);
	  yy = (F26Dot6) (((long) y[i] + y[nextPt] + 1) >> 1);
	}
	if (sc_DrawParabola (xx0, yy0, x[j], y[j], xx, yy,
			     (LPP26DOT6)&xp, (LPP26DOT6)&yp,
			     (unsigned far *)&vecCount, -1))
	{ /* not enough room to create parabola vectors  */
	  sc_mark (x0p, y0p, x0p+1, y0p+1, yp-1) ;

	  x0p = p->xPoints + 2;
	  y0p = p->yPoints + 2;
	  *x0p++ = * (xp - 2);
	  *x0p++ = * (xp - 1);
	  *y0p++ = * (yp - 2);
	  *y0p++ = * (yp - 1);
	  xp = x0p;
	  x0p = p->xPoints + 2;
	  yp = y0p;
	  y0p = p->yPoints + 2;
	  vecCount = 5;

/* recaptured some memory, try again, if still wont work, MAXVEC is too small */

	  if (sc_DrawParabola (xx0, yy0, x[j], y[j], xx, yy,
			       (LPP26DOT6)&xp, (LPP26DOT6)&yp,
			       (unsigned far *)&vecCount, -1))
	    return SCAN_ERR;
	}
	if (quit)
	{
	  goto sc_exit;
	}
	else
	{
	  i = i == endPt ? quit = 1, startPt : i + 1;
	}
      } while (! (onCurve[i] & ONCURVE));

    }	/* End of while(true) loop */
sc_exit:

    sc_mark (x0p, y0p, x0p+1, y0p+1, yp-1) ;
    sc_mark (xp-2, yp-2, p->xPoints, p->yPoints, p->yPoints+1) ;

  }	/* End of big for(,,) loop */

  sortRows (bbox, lowRowP, highRowP);

/* Take care of problem of very small thin glyphs - always fill at least one
   pixel. Should this only be turned on if dropout control ??
*/
  if (highRowP < lowRowP)
  {
    HPINT16 p = *lowRowP;
    HPINT16 s = p + bbox->nYchanges + 1;
    ++ * p; 
    * (p + *p) = bbox->bounds.xMin;
    ++ * s; 
    * (s - *s) = bbox->bounds.xMax == bbox->bounds.xMin ? bbox->bounds.xMin + 1 : bbox->bounds.xMax;
    highBand = lowBand + 1;
  }
  else if (bbox->bounds.xMin == bbox->bounds.xMax)
  {
    HPINT16 p;
    int16 inc = bbox->nYchanges;
    for (p = *lowRowP; p <= *highRowP; p += inc + 1)
    {
      *p = 1;
      * (p + inc) = bbox->bounds.xMin + 1;
      * (++p) = bbox->bounds.xMin;
      * (p + inc) = 1;
    }
  }
  return NO_ERR;
}


/* Sort the values stored in locations pBeg to pBeg+nVal in ascending order
*/
#define ISORT( pBeg, pVal )						  \
{									  \
  HPINT16 pj = pBeg;							  \
  register int16 nVal = *pVal - 2;					  \
  for (; nVal >= 0; --nVal)						  \
  {									  \
    register int16 v;							  \
    HPINT16 pk, pi;							  \
									  \
    pk = pj;								  \
    pi = ++pj;								  \
    v = *pj;								  \
    while (*pk > v && pk >= pBeg)					  \
      *pi-- = *pk--;							  \
    *pi = v;								  \
  }									  \
}


/* rwb 4/5/90 Sort OnTransition and OffTransitions in Ylines arrays */
PRIVATE void sortRows (sc_BitMapData *bbox, FHPINT16 lowRowP, FHPINT16 highRowP)
{
  register uint16 n = bbox->nYchanges + 1;                        /*<9>*/
  HPINT16 p, pend;

  if (highRowP < lowRowP) 
    return;
  p = *lowRowP;
  pend = *highRowP;
  do
  {
    ISORT (p + 1, p);
    p += n;                                                                                 /*<9>*/
    ISORT (p - *p, p);
    ++p;
  } while (p <= pend);
}

#ifndef IN_ASM

/* 4/4/90 Version that distinguishes between On transitions and Off transitions.
*/
/* 3/23/90 
*	A procedure to find and mark all of the scan lines (both row and
* column) that are crossed by a vector.  Many different cases must be
* considered according to the direction of the vector, whether it is
* vertical or slanted, etc.  In each case, the vector is first examined to
* see if it starts on a scan-line.  If so, special markings are made and the
* starting conditions are adjusted.  If the vector ends on a scan line, the
* ending conditions must be adjusted.  Then the body of the case is done.
*	Special adjustments must be made when a vector starts or ends on a scan
* line. Whenever one vector starts on a scan line, the previous vector must
* have ended on a scan line.  Generally, this should result in the line being
* marked as crossed only once (conceptually by the vector that starts on the
* line.  But, if the two lines form a vertex that includes the vertex in a
* colored region, the line should be marked twice.  If the vertex is also on
* a perpendicular scan line, the marked scan line should be marked once
* on each side of the perpendicular line.  If the vertex defines a point that
* is jutting into a colored region, then the line should not be marked at all.
* In order to make these vertex crossing decisions, the previous vector must
* be examined.
*/

/*	Because many vectors are short with respect to the grid for small
* resolutions, the procedure first looks for simple cases in which no lines
* are crossed.
*
* xb, x0, and x1 are x coordinates of previous point, current point and next
* point similaryly yb, y0 and y1
*	ybase points to an array of pointers, each of which points to an array
* containing information about the glyph contour crossings of a horizontal
* scan-line.  The first entry in these arrays is the number of ON-transition
* crossings, followed by the y coordinates of each of those crossings.	The
* last entry in each array is the number of OFF-transtion crossings, preceded
* by the Y coordinates for each of these crossings.
*       xBase contains the same information for the column scan lines.
*/

#define DROUND(a) ((a + HALFM) & INTPART)
#define RSH(a) (int16)(a>>PIXSHIFT)
#define LSH(a) ((int32)a<<PIXSHIFT)
#define LINE(a)   ( !((a & FRACPART) ^ HALF))
#define SET(p,val) {HPINT16 row = *p; ++*row; *(row+*row)=val;}
#define OFFY(val) {HPINT16 s = *py+wideY; ++*s; *(s-*s) = val;}
#define BETWEEN(a,b,c) (a < b && b < c )
#define EQUAL(a,b,c) (a == b && b == c) 
#define EPSILON 0x1

/*---------------------LINE ORIENTATION MACROS-------------------------------- */
#define TOP_TO_BOT  BETWEEN (y1,y0,yb)          
#define  BOT_TO_TOP BETWEEN (yb,y0,y1)
#define LFT_TO_RGHT BETWEEN (xb,x0,x1)
#define RGHT_TO_LFT BETWEEN (x1,x0,xb)
#define     INTERIOR        (SCMR_Flags & F_INTERIOR)
#define HORIZ           (SCMR_Flags & F_V_LINEAR)
#define  VERT           (SCMR_Flags & F_H_LINEAR)
#define QUAD_1OR2   (SCMR_Flags & (F_Q1 | F_Q2))
#define QUAD_3OR4   (SCMR_Flags & (F_Q3 | F_Q4))
#define QUAD_2OR3   (SCMR_Flags & (F_Q2 | F_Q3))
#define QUAD_1OR4   (SCMR_Flags & (F_Q1 | F_Q4))
#define  QUAD_1     (SCMR_Flags & F_Q1)
#define  QUAD_2     (SCMR_Flags & F_Q2)
#define  QUAD_3     (SCMR_Flags & F_Q3)
#define  QUAD_4     (SCMR_Flags & F_Q4)

/*----------------------------------------------------------------------------- */
/* define the DDA table. */
/*----------------------------------------------------------------------------- */

void (* DDAFunctionTable [])(void) = { DDA_1_Y, DDA_2_Y, DDA_3_Y, 
				       DDA_4_Y, DDA_4_Y};

/*----------------------------------------------------------------------------- */
PRIVATE void sc_mark (pntbx, pntby, pntx, pnty, pnte)
F26Dot6 *pntx, *pnty, *pntbx, *pntby, *pnte ;
{
  int16 onrow, oncol, Shift;
  FHPINT16 pend;
  F26Dot6  x0, y0, x1, y1, xb, yb, rx0, ry0, rx1, ry1, dy, dx ; 
  int32 rhi, rlo;

/*-----------------SET UP A FLAG BYTE AND EQUATES FOR IT--------------------- */

register int SCMR_Flags ;

#define  F_Q1                               0x0001
#define  F_Q2                               0x0002
#define  F_Q3                               0x0004
#define  F_Q4                               0x0008
#define  F_INTERIOR                     0x0010  
#define  F_V_LINEAR                     0x0020
#define  F_H_LINEAR                     0x0040
#define  QUADRANT_BITS              (F_Q1 | F_Q2 | F_Q3 | F_Q4)
/*--------------------------------------------------------------------------- */



/* 
//---------------------------------------------------------------------------
// loop through all the points in the contour.
//---------------------------------------------------------------------------
 */

x0 = *pntbx ;       
y0 = *pntby ;
x1 = *pntx++ ;
y1 = *pnty++ ;

while (pnty <= pnte)
{
    xb = x0 ;
    yb = y0 ;
    x0 = x1 ;
    y0 = y1 ;
    x1 = *pntx++ ;
    y1 = *pnty++ ;

    /* 
    //-----------------------------------------------------------------------
    // get the next set of points.
    //-----------------------------------------------------------------------

    //-----------------------------------------------------------------------
    // scan convert this line.
    //-----------------------------------------------------------------------
     */

    SCMR_Flags = 0 ;
    dy = y1 - y0  ;
    dx = x1 - x0 ;
    if (!dy && !dx)
    {
        /* we have a point and will ignore this. However, for the next 
	   iteration we will not update (xb,yb) so that we don't get 
	   (xb,yb) = (x0,y0) and end up being with 2 instead of 3 
	   distinct points. */

	x0 = xb ;
	y0 = yb ;
        continue ;
    }
    
    rx0 = DROUND (x0);
    jx = RSH (rx0);
    ry0 = DROUND (y0);
    jy = RSH (ry0);
    rx1 = DROUND (x1);
    endx = RSH (rx1);
    ry1 = DROUND (y1);
    endy = RSH (ry1);
    py = yBase + jy;
    pend = yBase + endy ;
    onrow = false;
    oncol = false;
    
    /*------------------SET UP THE QUADRANT THAT THE LINE IS IN-------------- */
    
    if (dx > 0 && dy >=0) SCMR_Flags |= F_Q1;
    else
        if (dx <= 0 && dy > 0)  SCMR_Flags |= F_Q2;
        else    
            if (dx < 0 && dy <= 0) SCMR_Flags |= F_Q3;
            else SCMR_Flags |= F_Q4;

    /*----------------------------------------------------------------------- */
    
    /*-----------------------------------------------------------------------------
    ** for platforms where we do banding, we will set onrow and oncol only 
    ** if the starting point is in the band.
    **---------------------------------------------------------------------------*/
    {
        if LINE (y0) onrow = true ;
        if LINE (x0) oncol = true ;
    }

    /*------------------------------------------------------------------------------ */
    /* compute some other flags. */
    /*---------------------------------------------------------------------------- */
    
    if ((long)(x0-xb)*dy < (long)(y0-yb)*dx)
        SCMR_Flags |= F_INTERIOR ;
    if (EQUAL (yb, y0, y1))
        SCMR_Flags |= F_V_LINEAR ;
    if (EQUAL (xb, x0, x1))
        SCMR_Flags |= F_H_LINEAR ;
    
    
    /*------------------------------------------------------------------------ */
    /* Now handle the cases where the starting point falls on a row scan line  */
    /* and maybe also on a coloumn scan line. */
    /* */
    /* first consider the intersections with row scan lines only. After this we */
    /* will consider the intersections with coloumn scan lines. It is not      */
    /* worth while to set the coloumn intersections yet, because in any case we */
    /* will have to set the intersetions when a vertex does not lie on a row   */
    /* but does lie on a coloumn. */
    /*------------------------------------------------------------------------ */

    Shift = 0;
    if (onrow) 
    {
        if (oncol) Shift = 1 ;
    
        if ((INTERIOR || VERT) && (((yb > y0) && QUAD_1OR2) || ((yb < y0) && QUAD_3OR4)))
        {
            SET (py, jx)
            OFFY (jx+Shift)
        }
        else
            if ((INTERIOR && QUAD_1OR2) || BOT_TO_TOP || (HORIZ && (xb > x0) && QUAD_1))
                SET (py, jx)
            else
                if ((INTERIOR && QUAD_3OR4) || TOP_TO_BOT || (HORIZ && (x0 > xb) && QUAD_3))
                    OFFY (jx+Shift)
    }
    /*---------------------------------------------------------------------- */
    /* Now handle horizontal and vertical lines.                                                */
    /*                                                                                                  */
    /*-----------------------horizontal line---------------------------------*/
    
    if (endy == jy) 
	continue ;
    /*-----------------------vertical line------------------------------ */
    
    if (endx == jx)
    {
        if (QUAD_1OR2)
        {
            pend = yBase + endy ;

          if (onrow)
                ++py;
	  while (py < pend)		/* note oncol can't be true */
          {

		/*-------------------------------------------------------
                ** take care of banding when we support it
		**---------------------------------------------------------*/

		SET (py, jx)
                ++py;
          }
          continue ;
        }
        else
        {
	  if (QUAD_4 && oncol) ++jx ;
          if LINE (y1) 
                ++endy;
          pend = yBase + endy;

	  while (py > pend)
          {

                --py;
		OFFY (jx)
          }
          --py;
          continue ;
        }
    }
    /*------------------SET UP INITIAL CONDITIONS FOR THE DDA--------------- */
    
    if (QUAD_1OR2)
    {
        incY    = LSH (dy) ;      
    
        if (!onrow)
            rhi = multlong ((ry0 - y0 + HALF), dx) ;
        else
        {
            rhi = LSH (dx) ;
            ++jy;
            ++py;
        }
    
        if (QUAD_1)
        {
            incX    = LSH (dx) ;
            if (!oncol)
                rlo = multlong ((rx0 - x0 + HALF), dy) ;
            else
            {
                rlo = incY ;
                ++jx ;
            }
    
            r = rhi - rlo ;
        }
	else				/* 2nd quadrant */
        {
            incX    = -LSH (dx) ;
            if (!oncol)
                rlo = multlong ((rx0 - x0 - HALF), dy) ;
            else
                rlo = -incY ;
            if LINE (x1)
                ++endx ;
    
            r = rlo - rhi + EPSILON ;
        }
    }
    else				/* 3rd and 4th Quadrants */
    {
        incY = -LSH (dy) ;
    
        if (!onrow)
            rhi = multlong ((ry0 - y0 - HALF), dx) ;
        else
            rhi = -LSH (dx) ;
    
        if (QUAD_3)
        {
            incX = -LSH (dx) ;
            if (!oncol)
                rlo = multlong ((rx0 - x0 - HALF), dy) ;
            else
                rlo = incY ;
    
            if LINE (y1) ++endy ;
            if LINE (x1) ++endx ;
    
            r = rhi - rlo ;
        }
	else				/* 4th quadrant */
        {
            incX = LSH (dx) ;
            if (!oncol)
                rlo = multlong ((rx0 - x0 + HALF), dy) ;
            else
            {
                rlo = -incY ;
                jx++ ;
            }
    
            if LINE (y1) ++endy ;
            r = rlo - rhi + EPSILON ;
        }
    }
    /*------------------------------------------------------------------- */
    /* set up the address of the DDA function   and call it.                                */
    /*------------------------------------------------------------------- */
    
    (* DDAFunctionTable [(SCMR_Flags & QUADRANT_BITS) >> 1])() ;

/* 
//-----------------------------------------------------------------------
// go on to the next line.
//-----------------------------------------------------------------------
 */
}
}
/*-------------------END OF SC_MARK-------------------------------------------- */
    
/*---------------------------------------------------------------------------- */
/* DDA for 1st quadrant with markings for y scan lines only */
/*---------------------------------------------------------------------------- */

void DDA_1_Y (void)

{
    do 
    {
        if (r > 0)
        {
            if (jx == endx) return ;
            jx += 1 ;
            r -= incY ;
         }
         else
         {
            if (jy == endy) return ;
	    SET (py, jx)
            jy++ ;
            py++ ;
            r += incX ;
         }          
    } while (true) ;            
}

/*-------------------------------------------------------------------------- */
/* DDA for 2nd quadrant with markings for y scan lines only */
/*-------------------------------------------------------------------------- */

void DDA_2_Y (void)

{
    do 
    {
        if (r > 0)
        {
            if (jx == endx) return ;
            jx -= 1 ;
            r -= incY ;
         }
         else
         {
            if (jy == endy) return ;
	    SET (py, jx)
            jy++ ;
            py++ ;
            r += incX ;
            
         }          
    } while (true) ;            
}
/*---------------------------------------------------------------------------- */
/* DDA for 3rd quadrant with markings for y scan lines only */
/*---------------------------------------------------------------------------- */

void DDA_3_Y (void)

{
    do 
    {
        if (r > 0)
        {
            if (jx == endx) return ;
            jx -= 1 ;
            r -= incY ;
         }
         else
         {
            if (jy == endy) return ;
            jy-- ;
            py-- ;
            OFFY (jx) 
            r += incX ;
         }          
    } while (true) ;            
}
/*---------------------------------------------------------------------------- */
/* DDA for 4th quadrant with markings for y scan lines only */
/*---------------------------------------------------------------------------- */

void DDA_4_Y (void)

{
    do 
    {
        if (r > 0)
        {
            if (jx == endx) return ;
            jx += 1 ;
            r -= incY ;
         }
         else
         {
            if (jy == endy) return ;
            jy-- ;
            py-- ;
            OFFY (jx) 
            r += incX ;
         }          
    } while (true) ;            
}
/*------------------------END  OF DDAS ----------------------------------------- */

#undef  DROUND
#undef  RSH
#undef  LSH
#undef  LINE
#undef  SET
#undef  OFFY
#undef  BETWEEN
#undef  INTERIOR
#undef  TOP_TO_BOT  
#undef  BOT_TO_TOP  
#undef  LFT_TO_RGHT
#undef  RGHT_TO_LFT

#endif



/* Initialize a two dimensional array that will contain the coordinates of 
line segments that are intersected by scan lines for a simple glyph.  Return
a biased pointer to the array containing the row pointers, so that they can
be accessed without subtracting a minimum value.
        Always reserve room for at least 1 scanline and 2 crossings 
*/
PRIVATE FHPINT16 near sc_lineInit (HPINT16 arrayBase, FHPINT16 rowBase,
				   int16 nScanlines,
				   int16 maxCrossings, int16 minScanline)
{
  FHPINT16 bias;
  register short    count = nScanlines;
  if (count) 
    --count;
  bias = rowBase - minScanline; 	// adjust ptr so that other routines
  maxCrossings += 1;			// put stuff with smallest Y in 1st
  for (; count >= 0; --count)		// row and stuff with largest Y in
  {					// last row of array of on-off
    *rowBase++ = arrayBase;		// transitions.
    *arrayBase = 0;
    arrayBase += maxCrossings;
    *arrayBase++ = 0;
  }
  return bias;
}


/*
 * Finds the extrema of a character.
 *
 * PARAMETERS:
 *
 * bbox is the output of this function and it contains the bounding box.

*/
/* revised for new scan converter 4/90 rwb */
PRIVATE void near sc_FindExtrema (sc_CharDataType *glyphPtr,
				  sc_BitMapData *bbox)
{
  F26Dot6 far *x;
  F26Dot6 far *y;									 /*<9>*/
  register F26Dot6 tx, ty, prevx, prevy;
  F26Dot6  xmin=0, xmax=0, ymin=0, ymax=0;
  ArrayIndex    point, endPoint, startPoint;
  LoopCount	ctr, iContours=glyphPtr->nc;
  uint16	nYchanges=0, nXchanges=0, nx;
  BOOL	posY, posX, firstTime = true;

  for (ctr = 0; ctr < iContours; ctr++)
  {
    endPoint = glyphPtr->ep[ctr];
    startPoint = glyphPtr->sp[ctr];
    x = (F26Dot6 far *) &(glyphPtr->x[startPoint]);						    /*<9>*/
    y = (F26Dot6 far *) &(glyphPtr->y[startPoint]);						    /*<9>*/
    if (startPoint == endPoint) 
      continue;     /* We need to do this for anchor points for composites */
    if (firstTime)
    {
      xmin = xmax = *x;                                                                       /* <9>*/
      ymin = ymax = *y;                                                                       /* <9>*/
      firstTime = false;
    }
    posY = (BOOL)(*y >= (ty = * (y + endPoint - startPoint)));	  /* <9>*/
    posX = (BOOL)(*x >= (tx = * (x + endPoint - startPoint)));	  /* <9>*/

    for (point = startPoint; point <= endPoint; ++point)
    {
      prevx = tx;
      prevy = ty;
      tx = *x++;                                                                                      /* <9>*/
      ty = *y++;                                                                                      /* <9>*/
      if (tx > prevx) 
      {
	if (!posX)
	{
	  ++nXchanges;
	  posX = true;
	}
      }
      else if (tx < prevx) 
      {
	if (posX)
	{
	  ++nXchanges;
	  posX = false;
	}
      }
      else if (ty == prevy)
      {                                                                                                       /*faster <9>*/
	LoopCount j = point - 2 - startPoint;
	F26Dot6 far *newx = x-3;
	F26Dot6 far *oldx = newx++;
	F26Dot6 far *newy = y-3;
	F26Dot6 far *oldy = newy++;
	uint8 far *newC = & (glyphPtr->onCurve[point-2]);
	uint8 far *oldC = newC++;
	*(newC + 1) |= ONCURVE;
	for (; j >= 0; --j)
	{
	  *newx-- = *oldx--;
	  *newy-- = *oldy--;
	  *newC-- = *oldC--;
	}
	++startPoint;
      }

      if (ty > prevy) 
      {
	if (!posY)
	{
	  ++nYchanges;
	  posY = true;
	}
      }
      else if (ty < prevy) 
      {
	if (posY)
	{
	  ++nYchanges;
	  posY = false;
	}
      }
      if (tx > xmax) 
	xmax = tx;
      else if (tx < xmin) 
	xmin = tx;
      if (ty > ymax) 
	ymax = ty;
      else if (ty < ymin) 
	ymin = ty;
    }	/* end of individual contour loop   */
    glyphPtr->sp[ctr] = startPoint < endPoint ? startPoint : endPoint;
    if (nXchanges & 1) 
      ++nXchanges;
    if (nYchanges & 1) 
      ++nYchanges;  /* make even */
  }	/* end of for(,,) loop that goes through all contours	*/

  xmax += HALF; 	/* do some rounding stuff   */
  xmax >>= PIXSHIFT;
  ymax += HALF;  
  ymax >>= PIXSHIFT;
  xmin += HALFM; 
  xmin >>= PIXSHIFT;
  ymin += HALFM; 
  ymin >>= PIXSHIFT;

  bbox->bounds.xMax = (int16)xmax; /* quickdraw bitmap boundaries  */
  bbox->bounds.xMin = (int16)xmin;
  bbox->bounds.yMax = (int16)ymax;
  bbox->bounds.yMin = (int16)ymin;

  bbox->high = (int16)ymax - (int16)ymin;
  nx = (int16)xmax - (int16)xmin;   /*	width is rounded up to be a long multiple*/
  bbox->wide = (nx + 31) & ~31;     /* also add 1 when already an exact long multiple*/

/* make the width atleast 32 pels wide so that we do not allocate zero
** memory for the bitmap
*/
  if (bbox->wide == 0)
      bbox->wide = 32;

  if (nXchanges == 0) 
    nXchanges = 2;
  if (nYchanges == 0) 
    nYchanges = 2;
  bbox->nYchanges = nYchanges;
}


/*
 * This function break up a parabola defined by three points (A,B,C) and breaks it
 * up into straight line vectors given a maximium error. The maximum error is
 * 1/resolution * 1/ERRDIV. ERRDIV is defined in sc.h.
 *
 *           
 *         B *-_
 *          /   `-_
 *         /       `-_
 *        /           `-_ 
 *       /               `-_
 *      /                   `* C
 *   A *
 *
 * PARAMETERS:
 *
 * Ax, Ay contains the x and y coordinates for point A. 
 * Bx, By contains the x and y coordinates for point B. 
 * Cx, Cy contains the x and y coordinates for point C.
 * hX, hY are handles to the areas where the straight line vectors are going to be put.
 * count is pointer to a count of how much data has been put into *hX, and *hY.
 *
 * F (t) = (1-t)^2 * A + 2 * t * (1-t) * B + t * t * C, t = 0... 1 =>
 * F (t) = t * t * (A - 2B + C) + t * (2B - 2A) + A  =>
 * F (t) = alfa * t * t + beta * t + A
 * Now say that s goes from 0...N, => t = s/N
 * set: G (s) = N * N * F (s/N)
 * G (s) = s * s * (A - 2B + C) + s * N * 2 * (B - A) + N * N * A
 * => G (0) = N * N * A
 * => G (1) = (A - 2B + C) + N * 2 * (B - A) + G (0)
 * => G (2) = 4 * (A - 2B + C) + N * 4 * (B - A) + G (0) =
 *           3 * (A - 2B + C) + 2 * N * (B - A) + G (1)
 *
 * D (G (0)) = G (1) - G (0) = (A - 2B + C) + 2 * N * (B - A)
 * D (G (1)) = G (2) - G (1) = 3 * (A - 2B + C) + 2 * N * (B - A)
 * DD (G)   = D (G (1)) - D (G (0)) = 2 * (A - 2B + C)
 * Also, error = DD (G) / 8 .
 * Also, a subdivided DD = old DD/4.
 */
#ifndef IN_ASM

PRIVATE int sc_DrawParabola (F26Dot6 Ax,
F26Dot6 Ay,
F26Dot6 Bx,
F26Dot6 By,
F26Dot6 Cx,
F26Dot6 Cy,
LPP26DOT6 hX,
LPP26DOT6 hY,
unsigned far *count,
int16 inGY)
{
  int      nsqs;
  register int32 GX, GY, DX, DY, DDX, DDY;


  register F26Dot6 *xp, *yp;
  register int32 tmp;
  int   i;

/* Start calculating the first and 2nd order differences */
  GX  = Bx; /* GX = Bx */
  DDX = (DX = (Ax - GX)) - GX + Cx; /* = alfa-x = half of ddx, DX = Ax - Bx */
  GY  = By; /* GY = By */
  DDY = (DY = (Ay - GY)) - GY + Cy; /* = alfa-y = half of ddx, DY = Ay - By */
/* The calculation is not finished but these intermediate results are useful */

  if (inGY < 0) 
  {
/* calculate amount of steps necessary = 1 << GY */
/* calculate the error, GX and GY used a temporaries */
    GX  = DDX < 0 ? -DDX : DDX;
    GY  = DDY < 0 ? -DDY : DDY;
/* approximate GX = sqrt (ddx * ddx + ddy * ddy) = Euclididan distance, DDX = ddx/2 here */
    GX += GX > GY ? GX + GY : GY + GY; /* GX = 2*distance = error = GX/8 */

/* error = GX/8, but since GY = 1 below, error = GX/8/4 = GX >> 5, => GX = error << 5 */
#ifdef ERRSHIFT
    for (GY = 1; GX > (PIXELSIZE << (5 - ERRSHIFT)); GX >>= 2)  
    {
#else
      for (GY = 1; GX > (PIXELSIZE << 5) / ERRDIV; GX >>= 2) 
      {
#endif
    GY++; /* GY used for temporary purposes */
      }
/* Now GY contains the amount of subdivisions necessary, number of vectors == (1 << GY)*/
      if (GY > MAXMAXGY) 
    GY = MAXMAXGY; /* Out of range => Set to maximum possible. */
      i = 1 << GY;
      if ((*count = *count + i)  > MAXVECTORS) 
      {
/* Overflow, not enough space => return */
    return (1);
      }
    } 
else {
  GY = (int32) inGY;
  i = 1 << GY;
}

if (GY > MAXGY) 
{
  F26Dot6 MIDX, MIDY;

  DDX = GY - 1; /* DDX used as a temporary */
/* Subdivide, this is nummerically stable. */

  MIDX = (F26Dot6) (((long) Ax + Bx + Bx + Cx + 2) >> 2);
  MIDY = (F26Dot6) (((long) Ay + By + By + Cy + 2) >> 2);
  DX   = (F26Dot6) (((long) Ax + Bx + 1) >> 1);
  DY   = (F26Dot6) (((long) Ay + By + 1) >> 1);
  sc_DrawParabola (Ax, Ay, DX, DY, MIDX, MIDY, hX, hY, count, (int16) DDX);
  DX   = (F26Dot6) (((long) Cx + Bx + 1) >> 1);
  DY   = (F26Dot6) (((long) Cy + By + 1) >> 1);
  sc_DrawParabola (MIDX, MIDY, DX, DY, Cx, Cy, hX, hY, count, (int16) DDX);
  return 0;
}

nsqs = (int)(GY + GY); /* GY = n shift, nsqs = n*n shift */

/* Finish calculations of 1st and 2nd order differences */
DX   = DDX - (DX << ++GY); /* alfa + beta * n */
DDX += DDX;
DY   = DDY - (DY <<   GY);
DDY += DDY;

xp = *hX;
yp = *hY;

GY = (long) Ay << nsqs; /*  Ay * (n*n) */
GX = (long) Ax << nsqs; /*  Ax * (n*n) */
/* GX and GY used for real now */

/* OK, now we have the 1st and 2nd order differences,
           so we go ahead and do the forward differencing loop. */
tmp = 1L << (nsqs-1);
do {
  GX += DX;  /* Add first order difference to x coordinate */
  *xp++ = (GX + tmp) >> nsqs;
  DX += DDX; /* Add 2nd order difference to first order difference. */
  GY += DY;  /* Do the same thing for y. */
  *yp++ = (GY + tmp) >> nsqs;
  DY += DDY;
} while (--i);
*hX = xp; /* Done, update pointers, so that caller will know how much data we put in. */
*hY = yp;
return 0;
  }

#endif		/* IN_ASM */
