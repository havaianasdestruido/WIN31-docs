/* gdisim.h */
/* used by gdi simulation code */

#define     MINNUM	    ((short)MININT + 1)
#define     MAXNUM	    (short)MAXINT

#define     CLIPFLAG	    0x0001
#define     NOCLIPFLAG	    0x0002
#define     PENFLAG	    0x0004
#define     BRUSHFLAG	    0x0008
#define     REALPEN	    0x0010
#define     REALBRUSH	    0x0020
#define     VECTORHATCH     0x0040
#define     CREATERGN	    0x0100


#define     GETLOCALHANDLE(p)	(*((INTEGER *)p-1))

/* RGNINFO is used by the Create...Rgn functions */

typedef struct {
    HRGN	hRgn;
} RGNINFO;
typedef RGNINFO       *PRGNINFO;
typedef RGNINFO   FAR *LPRGNINFO;

/* WALL is used by Polygon, Pie, and Arc functions */

typedef struct {
    INTEGER   pixCur;	      /* the current x pixel			      */
    INTEGER   pixRem;
    INTEGER   pixSlope;
    INTEGER   pixError;
    INTEGER   pixErrReset;
    INTEGER   pixXInc;

    INTEGER   iPtFirst; 	/* the first segment in the wall		*/
    INTEGER   dPtMac;		/* the count of segments in the wall		*/
    INTEGER   iPtCur;		/* the segment we are currently dealing with	*/
    INTEGER   iScanMin; 	/* the y min of the wall			*/
    INTEGER   iScanMax; 	/* the y max of the wall			*/
    INTEGER   iScanMac; 	/* the bottom of the current scan		*/
    INTEGER   dir;		/* the direction of the wall (up or down)	*/
} WALL;
typedef WALL	   *PWALL;
typedef WALL   FAR *LPWALL;

typedef struct {
    INTEGER polySize;		/* number of points */
    RECT    polyBBox;		/* bounding box */
    POINT   polyPoints[1];	/* point list */
} POLY;
typedef POLY	   *PPOLY;
typedef POLY   FAR *LPPOLY;

typedef struct {
    INTEGER   X;		/* an x value on the wall		    */
    INTEGER   Flags;		/* the direction of the wall		    */
    INTEGER   Num;		/* an index in to the polygon showing what  */
} XNUM; 			/* segment this X came from		    */
typedef XNUM	   *PXNUM;
typedef XNUM   FAR *LPXNUM;

typedef struct {
    POINT   p1;
    POINT   p2;
    INTEGER Num;
    INTEGER flags;
} SEGMENT;
typedef SEGMENT       *PSEGMENT;
typedef SEGMENT   FAR *LPSEGMENT;


typedef struct {
    INTEGER iSegs;
    INTEGER iElements;
    SEGMENT seg[1];
} SEGMENTLIST;
typedef SEGMENTLIST	  *PSEGMENTLIST;
typedef SEGMENTLIST   FAR *LPSEGMENTLIST;

#define CONTINUED   0x0020
#define CLOSED	    0x0040

typedef struct {
    INTEGER   *pNextVector;
    INTEGER   yCurrent;
    INTEGER   lineCount;
    INTEGER   direction;
    INTEGER   xRes;
    INTEGER   yRes;
    INTEGER   yOff;
    INTEGER   hatch;
    INTEGER   yStart[1];
} VECTORSTUFF;
typedef VECTORSTUFF	  *PVECTORSTUFF;
typedef VECTORSTUFF   FAR *LPVECTORSTUFF;

typedef struct {
    HPEN	    hHatchPen;	/* this also used for the hRgn in Create...Rgn */
    PVECTORSTUFF    pVectorStuff;
} SIMDATA;


PVECTORSTUFF FAR InitVector(GDIINFO *, INTEGER);
NEAR DumpLine(DCTYPE *, PVECTORSTUFF, INTEGER, INTEGER);
FAR DoneVector(DCTYPE *, PVECTORSTUFF, INTEGER);
FAR VectorScan(DCTYPE *, PVECTORSTUFF, INTEGER FAR *, INTEGER, INTEGER);

/* triple precision stuff for ellipse, pie, & arc */

typedef struct{
    union {
	struct{
	    INTEGER   low;
	    INTEGER   mid;
	} a;
	LONG	l;
    } s;
    INTEGER   high;
}TRIPLE;
typedef TRIPLE	*PTRIPLE;
typedef TRIPLE	FAR *LPTRIPLE;

FAR    TripleAdd(LPTRIPLE, LPTRIPLE);
FAR    TripleSub(LPTRIPLE, LPTRIPLE);
FAR    TripleMul();
FAR    TripleExtend();
FAR    TripleLeftShift();
