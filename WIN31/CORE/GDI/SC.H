/* SC.H
   Header file for scan.c
   Adapted to work inside GDI by Günter Zieber [GunterZ] --- 11/08/91
   This file contains all the definitions that are necessary to build
   this scan converter.

*/

typedef struct {
    uint16  gmBlackBoxX;
    uint16  gmBlackBoxY;
    int16   gmGlyphOriginX;
    int16   gmGlyphOriginY;
    int16   gmCellIncX;
    int16   gmCellIncY;
} GLYPHMETRICS;

#ifndef HANDLE
typedef unsigned int	HANDLE;
typedef unsigned int	handle;
typedef unsigned int	WORD;
#endif

/* RULE OF THUMB: xPoint and yPoints will run out of space when
 *                MAXVECTORS = 176 + ppem/4 ( ppem = pixels per EM )  */
#define MAXVECTORS 257  /* must be at least 257  = (2 ^ MAXMAXGY) + 1  */

/* DO NOT change these constants without understanding implications:
   overflow, out of range, out of memory, quality considerations, etc... */
   
#define PIXELSIZE 64 /* number of units per pixel. It has to be a power of two */
#define PIXSHIFT   6 /* should be 2log of PIXELSIZE */
#define ERRDIV     16 /* maximum error is  (pixel/ERRDIV) */
#define ERRSHIFT 4  /* = 2log(ERRDIV), define only if ERRDIV is a power of 2 */
#define ONE 0x40                        /* constants for 26.6 arithmetic */
#define HALF 0x20
#define HALFM 0x1F                      /* one-half - one-sixtyfourth */
#define FRACPART 0x3F
#define INTPART -64
#define STUBCONTROL 0x10000
#define NODOCONTROL 0x20000

#define ONCURVE     0x01

/* The maximum number of vectors a spline segment is broken down into
 * is 2 ^ MAXGY 
 * MAXGY can at most be:
 * (31 - (input range to sc_DrawParabola 15 + PIXSHIFT = 21)) / 2
 */
#define MAXGY 5
#define MAXMAXGY 8 /* related to MAXVECTORS */

typedef int16 huge *HPINT16;
typedef HPINT16 far *FHPINT16;

typedef struct {
	HPINT16 	yLines;
	FHPINT16	yBase;
        BBOX            bounds;
	uint16		nYchanges;
        uint16          high, wide;
} sc_BitMapData;

/* rwb 4/2/90  New definition of sc_BitMapData.

bitMap is high bits tall, and wide bits wide, but wide is rounded up to
a long.  The actual bitmap width is xMax - xMin. xMin and yMin represent the
rounded integer value of the minimum 26.6 coordinate, but j.5 is rounded down
to j rather than up to j+1.  xMax and yMax represent the rounded up integer
value of the maximum 26.6 coordinat, and j.5 does round up to j+1.  The actual
pixel center scan lines that are represented in the bitmap are xMin ... xMax-1
and yMin...to ...yMax-1.

nYchanges is the total number of times that all of the contours in a glyph changed
y direction.  It is always an even number, and represents the maximum number
of times that a row scan line can intersect the glyph.  Similarly, nXchanges
is the total number of x direction changes.

yLines is an array of arrays.  Each array corresoponds to one row scan line.  Each
array is nYchanges+2 entries long. The 0th entry contains the number of times that row 
intersects the glyph contours in an On Transition and then the pixel columns where
the intersections occur.  These intersections are sorted from left to right.  The last
entry contains the number of OFF transition intersections, and the immediately
preceding entries contain the pixel column numbers where the intersections occur.
These are also sorted from left to right.  yBase is an array of
pointers; each pointer pointing to one of the arrays in yLines.
*/

typedef struct {
    F26Dot6 xPoints[ MAXVECTORS ];   /* vectors */
    F26Dot6 yPoints[ MAXVECTORS ];
} sc_GlobalData;

typedef struct {
    int16	nc;		    // number of contours
    int16 far	*sp;		    // array has nc many entries
    int16 far	*ep;		    // array has nc many entries
    int8  far	*onCurve;	    // array has ep[nc-1] many entries
    F26Dot6 far *x;		    // array has ep[nc-1] many entries
    F26Dot6 far *y;		    // array has ep[nc-1] many entries
} sc_CharDataType;
