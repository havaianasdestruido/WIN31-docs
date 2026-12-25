;/* gdisim.inc - used by gdi simulation code

ARCPOINTS	struc
  XX1		dw	?
  YY1		dw	?
  XX2		dw	?
  YY2		dw	?
  XX3		dw	?
  YY3		dw	?
  XX4		dw	?
  YY4		dw	?
ARCPOINTS	ends

ARCINFO 	struc
  Count 	dw	0
  XX		dw	2 DUP(0)
  YY		dw	2 DUP(0)
  XaxisSqed	dw	2 DUP(0)
  YaxisSqed	dw	2 DUP(0)
  Xsum		dw	4 DUP(0)
  Ysum		dw	4 DUP(0)
  Sum		dw	4 DUP(0)
  StartX	dw	0
  StartY	dw	0
  EndX		dw	0
  EndY		dw	0
  StartFlag	db	0
  CurQuad	db	0
  StartQuad	db	0
  EndQuad	db	0
  Xcenter	dw	0
  Ycenter	dw	0
  Xaxis 	dw	0
  Yaxis 	dw	0
  Xstart	dw	0
  Ystart	dw	0
  Xend		dw	0
  Yend		dw	0
  XOffset	dw	0
  YOffset	dw	0
  XTrueCentre	dw	0
  YTrueCentre	dw	0
ARCINFO 	ends

CAPSIZE equ 32

CAP_AND_LINE struc
    cal_cap	dw CAPSIZE dup (?)
    cal_line	db  ?
CAP_AND_LINE ends

;POLY struc			;in gditype.inc
;	polySize	dw 0
;	polyPoints	dw 0
;POLY ends

UPWALL		equ	1
DOWNWALL	equ	2

WALL struc
    pixCur	dw	?		; the current x pixel				
    pixRem	dw	?
    pixSlope	dw	?		; says if the current segment is z or y major	
    pixError	dw	?
    pixErrReset	dw	?
    pixXInc	dw	?		; the segment is moving left (-1) or right (1) 
    iPtFirst	dw	? 		; the first segment in the wall		
    dPtMac	dw	?		; the count of segments in the wall		
    iPtCur	dw	?		; the segment we are currently dealing with	
    iScanMin	dw	? 		; the y min of the wall			
    iScanMax	dw	? 		; the y max of the wall			
    iScanMac	dw	? 		; the bottom of the current scan		
    dir		dw	?		; the direction of the wall (up or down)	
    iArea	dw	?		; the area that this wall comes from		
    UW_Flags	dw	?
WALL ends

XNUM struc
X_X	dw	?
X_Flags	dw	?
X_Num	dw	?
XNUM ends

ARC_ARC 	equ	0000000000000001b
ARC_CHORD	equ	0000000000000010b
ARC_PIE 	equ	0000000000000100b
ARC_ELLIPSE	equ	0000000000001000b
ARC_ROUNDRECT	equ	0000000000010000b
ARC_OFFSET	equ	0000000000100000b
ARC_SINGLE	equ	0000000001000000b
ARC_REGION	equ	0000000010000000b
ARC_LINEONLY    equ	0000000100000000b

CLIPFLAG	equ	00000001b
NOCLIPFLAG	equ	00000010b
PENFLAG		equ	00000100b
BRUSHFLAG	equ	00001000b
REALPEN		equ	00010000b
REALBRUSH	equ	00100000b
VECTORHATCH	equ	01000000b
CREATERGN	equ	0100h
POLYBORDER	equ	0200h
VECTORSOLID	equ	0400h	; solid vector brush
VECTORPEN	equ	0800h	; vector pen

	if	0
*/


#define     ARC_ARC	    0x01
#define     ARC_CHORD	    0x02
#define     ARC_PIE	    0x04
#define     ARC_ELLIPSE     0x08
#define     ARC_ROUNDRECT   0x10
#define     ARC_OFFSET	    0x20
#define     ARC_SINGLE	    0x40
#define     ARC_REGION	    0x80
#define     ARC_LINEONLY    0x100

#define     MINNUM	    ((INTEGER)MININT + 1)
#define     MAXNUM	    (INTEGER)MAXINT

#define     CLIPFLAG	    0x0001
#define     NOCLIPFLAG	    0x0002
#define     PENFLAG	    0x0004
#define     BRUSHFLAG	    0x0008
#define     REALPEN	    0x0010
#define     REALBRUSH	    0x0020
#define     VECTORHATCH     0x0040
#define     CREATERGN	    0x0100
#define     POLYBORDER	    0x0200
#define     VECTORSOLID	    0x0400	/* solid vector brush */
#define     VECTORPEN	    0x0800	/* vector pen */

#define     UPWALL	    0x0001
#define     DOWNWALL	    0x0002

#define     GETLOCALHANDLE(p)	(*((INTEGER *)p-1))

// WALL is used by Polygon, Pie, and Arc functions 

typedef struct {
    INTEGER   pixCur;		// the current x pixel
    INTEGER   pixRem;
    INTEGER   pixSlope; 	// says if the current segment is z or y major
    INTEGER   pixError;
    INTEGER   pixErrReset;
    INTEGER   pixXInc;		// the segment is moving left (-1) or right (1)

    INTEGER   iPtFirst; 	// the first segment in the wall
    INTEGER   dPtMac;		// the count of segments in the wall
    INTEGER   iPtCur;		// the segment we are currently dealing with
    INTEGER   iScanMin; 	// the y min of the wall
    INTEGER   iScanMax; 	// the y max of the wall
    INTEGER   iScanMac; 	// the bottom of the current scan
    INTEGER   dir;		// the direction of the wall (up or down)
    INTEGER   iArea;		// the area that this wall comes from
} WALL;
typedef WALL	   *PWALL;
typedef WALL   FAR *LPWALL;


#if 0				    // in gditype.inc
typedef struct {
    INTEGER polySize;		    // number of points
    POINT   polyPoints[1];	    // point list
}POLY;
typedef POLY	   *PPOLY;
typedef POLY   FAR *LPPOLY;
#endif

typedef struct {
    INTEGER polyType;		    // type of points
    INTEGER polyCount;		    // number of points
    LPPOINT lpPoly;		    // point list
}NEWPOLY;
typedef NEWPOLY       *PNEWPOLY;
typedef NEWPOLY   FAR *LPNEWPOLY;

typedef struct {
    NEWPOLY	arPoly[1];	  // simple polygon
}AREA;
typedef AREA	   *PAREA;
typedef AREA   FAR *LPAREA;

typedef struct {
    INTEGER   X;		// an x value on the wall
    INTEGER   Flags;		// the direction of the wall
    INTEGER   Num;		// an index in to the polygon showing what
} XNUM; 			// segment this X came from
typedef XNUM	   *PXNUM;
typedef XNUM   FAR *LPXNUM;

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
} VECTORSTUFF, NEAR * PVECTORSTUFF;

typedef struct{
    RECT    dstRect;
    RECT    outRect;
    LPPOINT lpPolygon;
    INTEGER count;
    INTEGER pgType;
    BOOL    result;
}CLIENTPOLYDATA;
typedef CLIENTPOLYDATA	*PCLIENTPOLYDATA;
typedef CLIENTPOLYDATA	FAR *LPCLIENTPOLYDATA;

PVECTORSTUFF FAR InitVector(GDIINFO *, INTEGER);
void NEAR DumpLine(DCTYPE *, PVECTORSTUFF, INTEGER, INTEGER);
void FAR DoneVector(DCTYPE *, PVECTORSTUFF, INTEGER);
void FAR VectorScan(DCTYPE *, PVECTORSTUFF, INTEGER FAR *, INTEGER);

#define CAPSIZE 32

typedef struct{
    INTEGER	cal_cap[CAPSIZE];
    POINT	cal_line[1];
}CAP_AND_LINE;
typedef CAP_AND_LINE	*PCAP_AND_LINE;
typedef CAP_AND_LINE	FAR *LPCAP_AND_LINE;
/*
	endif

Simdata		struc		;    					    ;*/ typedef struct {		    /*
  simHHatchPen	dw	?	; also used for hRgn in Create...Rgn        ;*/ HPEN hHatchPen;			    /*
  simPVectorStuff	dw ?	;					    ;*/ PVECTORSTUFF	pVectorStuff;	    /*
Simdata		ends		;					    ;*/ } SIMDATA;			    /*

;*/
