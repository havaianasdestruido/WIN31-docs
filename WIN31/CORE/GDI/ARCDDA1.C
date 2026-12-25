

/****************************Module*Header******************************\
*
* Module Name: arcdda1.c
*
* Routines:
*
* BOOL NEAR 	bInRange(i)
* int  NEAR 	FirstCloser (int x1, int y1, int x2, int y2)
* short NEAR 	SearchIt()
* BOOL NEAR 	GenerateFull (LPPOINT lpTable, short BufSize, short Xaxis,
*							    short Yaxis)
* void NEAR	SortBlock(short iStart, short iEnd, short iOffset)
* short NEAR	iSign(short i1, short i2)
* short NEAR	InternalArcDDA( x1, y1, x2, y2, x3, y3, x4, y4,
*				lpThing, lpData, BufSize, ArcFlags )
*
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* History:
*  July 28, 1991 by Murray Sargent III [v-murrs]
*	Added this nifty comment block and prototypes.
*
\***********************************************************************/


#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gditype.inc"
#include    "gdiinfo.inc"
#include    "gdiobj.inc"
#include    "gdipfont.inc"
#include    "gdilfont.inc"
#include    "gdipen.inc"
#include    "gdibrush.inc"
#include    "gdibitm.inc"
#include    "gdidc.inc"
#include    "gdixform.inc"

#define     ARC_ARC	    0x01
#define     ARC_CHORD	    0x02
#define     ARC_PIE	    0x04
#define     ARC_ELLIPSE     0x08
#define     ARC_ROUNDRECT   0x10
#define     ARC_OFFSET	    0x20
#define     ARC_SINGLE	    0x40
#define     ARC_REGION	    0x80
#define     ARC_LINEONLY    0x100

#define iNil  -1 	
#define lMulti(x1,y1,x2,y2) (((long)(x1)*(long)(y2))-((long)(x2)*(long)(y1)))
#define bIsLeft(x)	(x>0L)
#define AddInLim(x,y)	(((x)+(y))<vLimTable)?((x)+(y)):((x)+(y)-vLimTable) 
#define SubInLim(x,y)	(((x)-(y))>=0)?((x)-(y)):((x)-(y)+vLimTable) 

// static variables
short	vXCenter, vYCenter;
short   vXOffset, vYOffset;
LPPOINT lpTable ;	/* far pointer to the table */
short	vLimTable ;	/* current pointer to the table */
short vxKey, vyKey ;

/* exported from setupel.c */
short NEAR SetupEllipse( LPPOINT,LPPOINT,short,short );
void NEAR ArcMoveBlock( LPPOINT,LPPOINT,short );
void NEAR UpsideDown( LPPOINT,LPPOINT );
void NEAR UpsideDownCoord( LPPOINT,LPPOINT );

BOOL NEAR	bInRange(int i);
BOOL NEAR	GenerateFull (LPPOINT lpTable, short BufSize, short Xaxis,
							      short Yaxis);
void NEAR	SortBlock(short iStart, short iEnd, short iOffset);
BOOL NEAR	bInRange(int i)
{
	return bIsLeft(lMulti(vxKey, vyKey, lpTable[i].xcoord - vXCenter,
			vYCenter - lpTable[i].ycoord));
}

/***************************************************************************
 * int NEAR FirstCloser(int x1, int y1, int x2, int y2)
 *
 * find the closes point to the current key values (vxKey, vyKey)
 *
 * returns:
 *	TRUE	the first point (x1,y1) is closer than the second (x2,y2)
 *	FALSE	otherwise
 ***************************************************************************/

int NEAR FirstCloser(int x1, int y1, int x2, int y2)
{
	int dx1, dy1;
	int dx2, dy2;
	#define lmul(x, y)	((long)(x)*(long)(y))

	dx1 = vxKey - (x1 - vXCenter);
	dy1 = vyKey - (vYCenter - y1);

	dx2 = vxKey - (x2 - vXCenter);
	dy2 = vyKey - (vYCenter - y2);

	return (lmul(dx1,dx1) + lmul(dy1,dy1)) <= (lmul(dx2,dx2) + lmul(dy2,dy2));
}



/************************************************************************
 *
 * SearchIt()
 *
 * search the polygon point list (lpTable) for the nearest point defined
 * by vxKey vyKey.
 *
 * strange and exotic methods are used.
 *
 ***********************************************************************/

short NEAR SearchIt(void)
{
	BOOL	bOld,bNew;
	register short i,j;
	short iNext;

	/* calculate minimum (2^n) >= vLimTable in j */

	for (j=1 ; j<vLimTable ; j<<=1 );
	/* j = max(j/8,1) */
	if (!(j>>=3))
	    j = 1;
	bOld = bInRange(i=0);
	while(1) 
	{
	    iNext = AddInLim(i,j);
	    bNew = bInRange(iNext);
	    if (!bOld && bNew)
		break;		/* found */
	    if (iNext<=i)
		return iNil;	/* not found */
	    /* check next */
	    bOld = bNew;
	    i = iNext ;
	}
	if ((j>>=1)==0)
	    return iNext;		/* no need */

	for ( ; j>0 ; j>>=1 )
	{
	    if (bInRange(i))
		i=SubInLim(i,j);
	    else
		i=AddInLim(i,j);
	}
	if (!bInRange(i))
	    i=AddInLim(i,1);
	return i;
}



/***************************************************************************
 *
 * BOOL NEAR GenerateFull (LPPOINT lpTable, short BufSize, short Xaxis,
 *							   short Yaxis)
 *
 * generate full ellipse using original polyline
 *
 * fills in lpTable and sets vLimTable
 *
 * returns:
 *	TRUE	we were successful
 *	FALSE	not enough room (vLimTable > BufSize)
 *
 ***************************************************************************/

BOOL NEAR GenerateFull (LPPOINT lpTable, short BufSize, short Xaxis,
							short Yaxis)
{
	register LPPOINT lpP;
	short	i ;
	short	iMagic,iHalf,iQuat,iQuatStop,iHalfStop ;

	if (Xaxis==0 || Yaxis==0)
	{ /* return RECTANGLE */
	    if (((Xaxis+vXOffset)==0) || ((Yaxis+vYOffset)==0) || (BufSize<4))
		return FALSE;
	    vLimTable=4;
	    lpTable[0].xcoord = lpTable[3].xcoord = vXCenter+vXOffset+Xaxis ;
	    lpTable[1].xcoord = lpTable[2].xcoord = vXCenter-Xaxis ;
	    lpTable[0].ycoord = lpTable[1].ycoord = vYCenter-Yaxis ;
	    lpTable[2].ycoord = lpTable[3].ycoord = vYCenter+vYOffset+Yaxis ;
	    return TRUE;	
	}

	if (Xaxis >= Yaxis)
	    iQuat = SetupEllipse(lpTable,lpTable+BufSize,Xaxis,Yaxis);
	else {
	    iQuat = SetupEllipse(lpTable,lpTable+BufSize,Yaxis,Xaxis);
	    UpsideDownCoord(lpTable,lpTable+iQuat);
	}

	/* Initialize iHalf & vLimTable & allocate memory */
	iQuatStop = iQuat - ((vXOffset==0)?1:0);
	iHalf     = iQuat + iQuatStop;
	iHalfStop = iHalf - ((vYOffset==0)?1:0);
	vLimTable = iHalfStop+iHalfStop;

	if (vLimTable>BufSize)
	    return FALSE;

	/* Make left half from generated one */
	iMagic = vXCenter+vXOffset;
	for (i=0,lpP=lpTable+iHalf-1 ; i<iQuatStop ; i++,lpP--)
	{
	    lpP->xcoord	  = vXCenter-lpTable[i].xcoord;
	    lpTable[i].xcoord+= iMagic;
	    lpP->ycoord =lpTable[i].ycoord = vYCenter-lpTable[i].ycoord;
	}
	if (iQuatStop<iQuat)
	{ 			/* Operation in case of vXOffset==0 */
	    lpTable[iQuatStop].xcoord += iMagic;
	    lpTable[iQuatStop].ycoord = vYCenter-lpTable[iQuatStop].ycoord;
	}

	/* Make lower half from upper half */
	iMagic = vYCenter+vYCenter+vYOffset;
	lpP = lpTable+vLimTable-1;
	for (i=iHalf-iHalfStop ; i<iHalfStop ; i++,lpP--)
	{
	    lpP->ycoord = iMagic-lpTable[i].ycoord;
	    lpP->xcoord = lpTable[i].xcoord;
	}

	return TRUE ;
}


/* Rotate block to make it correct order */

void NEAR SortBlock(short iStart, short iEnd, short iOffset)
{
	UpsideDown(lpTable+iStart,lpTable+iOffset);
	UpsideDown(lpTable+iOffset,lpTable+iEnd);
	UpsideDown(lpTable+iStart,lpTable+iEnd);
}


/* used to generate vectors from one point to another */

short NEAR FASTCALL iSign(short i1, short i2)
{
	if (i1==i2)
	    return 0;
	return (i1>i2) ? 1:-1 ;
}


/***************************************************************************
 *
 * InternalArcDDA()
 *
 * in:
 *	x1, y1	upper left
 *	x2, y2	lower right
 *	x3, y3	start of arc, pie
 *	x4, y4	end of arc, pie
 *	BufSize	size (in points) of lpThing
 *	lpData	??
 *
 * out:
 *	lpThing	filled with polygon points
 *
 * returns:
 *	number of points in lpThing
 *	0 on failure
 *
 * notes:
 *	chrisg	fixed bug #1555.  i changed the code that adjusts the
 *	insertion points.  previously the code adjusted the inclusive
 *	itteration "while (bInRange(...))" and not the exclusive
 *	"while (!bInRange(...))".  from the behavior of the bug this
 *	seemed to be backwards.  the simple test case that revealed
 *	this was Pie(0,0 5,5 2,0 0,2).
 *
 *	x3,x4 have been adjusted (--) so that we are supposed to include
 *	these points in drawing the elipse.  thus the extent of the
 *	object is (x3-x2+1).
 *
 ***************************************************************************/

short InternalArcDDA( x1, y1, x2, y2, x3, y3, x4, y4, lpThing, lpData, BufSize, ArcFlags )
short	x1,y1,x2,y2,x3,y3,x4,y4 ;
LPPOINT	lpThing;
LPPOINT	lpData;
short	BufSize;
WORD	ArcFlags ;
{
	short	dX,dY ;
	POINT pt;

#if 0		// turn this on to see params being passed

#ifdef DEBUG
	{
		char buf[100];
		extern void FAR PASCAL OutputDebugString(LPSTR);
		extern void (FAR cdecl *lpfnwsprintf)(LPSTR, LPSTR,...);

		lpfnwsprintf(buf, "1:%d,%d 2:%d,%d 3:%d,%d 4:%d,%d\r\n", x1,y1, x2,y2, x3,y3, x4,y4);
		OutputDebugString(buf);

	}
#endif

#endif

	// compute center point: NOTE WE ALWAYS ROUND DOWN!

	vXCenter = (x1+x2) >> 1;
	vXOffset = (x1+x2) & 1;
	vYCenter = (y1+y2) >> 1;
	vYOffset = (y1+y2) & 1;
	dX = vXCenter - ( (x1<x2) ? x1 : x2 );
	dY = vYCenter - ( (y1<y2) ? y1 : y2 );

	if (ArcFlags & ARC_ROUNDRECT)
	{
	    vXOffset += x3;
	    vYOffset += y3;
	}

	/* Initialize global values */
	vLimTable = 0;
	lpTable = lpThing;

	if (!GenerateFull(lpTable,BufSize,dX,dY))
	    return 0;

	if ( ArcFlags & (ARC_ARC | ARC_CHORD | ARC_PIE) )
	{
	    POINT	pOne;
	    short 	i;
	    BOOL	bSpecial = FALSE;
	    short	iStart,iEnd;
	    short	iXStart,iYStart;
	    short	iXEnd,iYEnd;

	    if (vXCenter==x1 || vYCenter==y1)
		    return 0;

	    // generate the starting point

	    // iStart will be the first point past the line
	    // defined by x3,y3 (counter clockwize from it)
	    // it will not be on that line!

	    vxKey =  (iXStart = x3-vXCenter);	// set globals for search
	    vyKey = -(iYStart = y3-vYCenter);
	    iStart = SearchIt();		// find start point

	    // generate the end point

	    // iEnd will be the first point passed the line defined
	    // by x4,y4 (counter clockwise from it)
	    // it will not be on that line

	    vxKey =  (iXEnd = x4-vXCenter);	// globals again
	    vyKey = -(iYEnd = y4-vYCenter);
	    iEnd   = SearchIt();		// find end point

	    if (iStart==iNil || iEnd==iNil)	// if not found? fail
		    return 0;

	    /* Insert two points between iStart and iEnd, if nessasary */

	    // i is either on the x3,y3 line or is clockwise from it.

	    i = SubInLim(iStart,1);		// get fist insertion point

	    if (iEnd==iStart || iEnd==i)
	    {
		/* Input:					*/
		/*	   ...[pos0][pos1]...			*/
		/* (case A)     i,E     S			*/
		/* (case B,C)   i     E,S			*/
		/* Output:        				*/
		/*         ...[pos0][pos1][pos0][pos1]... 	*/
		/* (case A,B)           E     i     S		*/
		/* (case C)       i     S           E		*/
	/*
	** say what?  well, what the author was trying to imply was
	** that we are dealing with 2 cases:
	**	A: the end is right before the start (almost whole pie)
	**	B,C: the start and the end are the same
	**
	** the results are as follows:
	**	A,B: we are drawing an almost whole pie, so we set up the
	**	     start just beyond the end thereby making the polygon
	**	     go around "all" of the full ellipse
	**	C: we are drawing a skinny wedge, so we set the start just
	**	     before the end to get only a small stretch of the
	**	     full ellipse.  this is finalized later on and is 
	**	     identified by the 'bSpecial' flag.
	*/
		short iT;

		/* make room for 2 point behind S */
		if ((vLimTable+=2)>BufSize)
		    return 0;
		for (iT=vLimTable-2-1 ; iT>=iStart ; iT-- )
		    lpTable[iT+2] = lpTable[iT];
		if (iEnd>iStart)	   // case of iEnd == i == vLimTable-1
		    iEnd += 2 ;
		if (i>iStart)
		    i += 2 ;
		/* duplicate points */	
		lpTable[iStart+2-1]=lpTable[i];

		if ((ArcFlags & ARC_LINEONLY) || (iEnd == iStart && 
			  bIsLeft(lMulti(iXStart,-iYStart,iXEnd,-iYEnd))) )
		{ 				// case C (Special Case)
		    iEnd += 2;
		    bSpecial = TRUE;
		}
		else
		{ 				// case A & B
		    iStart += 2;
		    i = iStart-1;
		}
	    }

	    /* Fix the skipped error by line for Start Edge */
	    vxKey   = iXStart, 	vyKey = -iYStart ;	// set globals

	    // get a vector from the insertion to the start point

	    pOne.xcoord = iSign(lpTable[iStart].xcoord,lpTable[i].xcoord);
	    pOne.ycoord = iSign(lpTable[iStart].ycoord,lpTable[i].ycoord);

	    // move the insertion point until we cross the line
	    // defined by x3,y3

	    while(!bInRange(i))
	    { 
		lpTable[i].xcoord += pOne.xcoord ;
		lpTable[i].ycoord += pOne.ycoord ; 
	    }

	    pt = lpTable[i];	// save point on other side

	    // if we crossed x3,y3 we step back over it (or back onto it)

	    lpTable[i].xcoord -= pOne.xcoord;
	    lpTable[i].ycoord -= pOne.ycoord; 

#if 0
	    // if iStart != i (insertion) make iStart the instertion point

	    if (lpTable[i].xcoord != lpTable[iStart].xcoord
		   || lpTable[i].ycoord != lpTable[iStart].ycoord)
		iStart = i;
#endif

	    // now adjust the insertion point so that it is closest
	    // to the x3,x3 line

	    if (FirstCloser(pt.xcoord, pt.ycoord,
	    		    lpTable[i].xcoord, lpTable[i].ycoord)) {
		lpTable[i] = pt;
	    }

	    // and this becomes the starting point

	    iStart = i;

	    /* Fix the skipped error by line for End Edge */
	    vxKey   = iXEnd,   	vyKey = -iYEnd ;	// set globals

	    // either i will be on the x4,y4 line or just over it

	    i = SubInLim(iEnd,1);	// get insertion point

	    // gen a vector from insertion to end point

	    pOne.xcoord = iSign(lpTable[iEnd].xcoord,lpTable[i].xcoord);
	    pOne.ycoord = iSign(lpTable[iEnd].ycoord,lpTable[i].ycoord);

	    // move the end point back until it crosses or lands on
	    // the line defined by x4,y4

	    while(bInRange(iEnd))
	    { 
		lpTable[iEnd].xcoord -= pOne.xcoord ;
		lpTable[iEnd].ycoord -= pOne.ycoord ; 
	    }

	    pt = lpTable[iEnd];	// this is on or behind the x4,y4 line

	    // now pull it back over the line (make bInRange(iEnd) true)

	    lpTable[iEnd].xcoord += pOne.xcoord ;
	    lpTable[iEnd].ycoord += pOne.ycoord ; 

	    if (FirstCloser(pt.xcoord, pt.ycoord,
	    		    lpTable[iEnd].xcoord, lpTable[iEnd].ycoord)) {
		lpTable[iEnd] = pt;
	    }


		/* Special check for the case of Start=End */
	    if (bSpecial)
	    { 
		lpTable[0] = lpTable[iStart];
		lpTable[1] = lpTable[iEnd];
		iEnd = 1;
		iStart = 0;
	    }

	    /* Build up one sequence from iStart to iEnd */
	    if (iStart>iEnd)
	    {
		/* make continuous block which start from 0 */
		SortBlock( 0, vLimTable, iStart );
		iEnd += vLimTable-iStart ;
	    }
	    else if (iStart)
	    {
		/* move block to 0 */
		ArcMoveBlock(lpTable+iStart,lpTable,iEnd-iStart+1);
		iEnd -= iStart;
	    }

	    if (ArcFlags & ARC_PIE)
	    {
		if (++iEnd==vLimTable && ++vLimTable>BufSize)
		    return 0;
		lpTable[iEnd].xcoord = vXCenter;
		lpTable[iEnd].ycoord = vYCenter;
	    }
	    return (iEnd+1);
	} /* end of PIE | ARC | CHORD */

	/* ARC_ELLIPSE | ARC_ROUNDRECT */
	return (vLimTable);
}
