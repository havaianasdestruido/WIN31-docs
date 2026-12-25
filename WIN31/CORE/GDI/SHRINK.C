/****************************Module*Header******************************\
* Module Name: shrink.c
*
* Shrinks or stretches blts.
*
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* A general description of how the module is used goes here.
*
* Additional information such as restrictions, limitations, or special
* algorithms used if they are externally visible or effect proper use
* of the module.
\***********************************************************************/

#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gdixform.inc"
#include    "gditype.inc"
#include    "gdiinfo.inc"
#include    "gdiobj.inc"
#include    "gdipfont.inc"
#include    "gdilfont.inc"
#include    "gdipen.inc"
#include    "gdibrush.inc"
#include    "gdibitm.inc"
#include    "gdidc.inc"
#include    "gdirgn.inc"
#include    "gdimeta.inc"
#include    "gdipal.inc"
#include    "gdi.h"

#define     ropSDo  0x00ee0086  /* fixed raster ops for strectching */
#define     ropS    0x00CC0020  /* modes set by application */
#define     ropSDa  0x008800c6

#define     BKBLACK 0
#define     BKWHITE 0xffff

INTEGER FAR StretchDDA();

typedef struct {
    LPRECT  dstRect;    /* rectangle of destination bitmap */
    LPRECT  outRect;    /* a rectangle overlapping with clip region */
/*!!!!!!!!!  the above two are kludges.  in a big way.  they were put in
  !!!!!!!!!  to allow easy conversion to the new RgnWalk format.
  !!!!!!!!!*/
    INTEGER xOrg;   /* for bltrows2.  actual left origin of destination */
    INTEGER xExt;   /* width of dest. always positive. used in row blts */
    INTEGER yExt;   /* height of src. positive. used in column blts */

    INTEGER SrcX;   /* left x of source bitmap, be it actual or shadow */
    INTEGER SrcY;   /* top y of source bitmap, be it actual or shadow */

    INTEGER dx;     /* destination origin - x coordinate */
    INTEGER dy;     /* destination origin - y coordinate */
    INTEGER dxe;    /* destination extent of blt in x */
    INTEGER dye;    /* destination extent of blt in y */
    INTEGER sx;     /* source origin - x coordinate */
    INTEGER sy;     /* source origin - y coordinate */
    INTEGER sxe;    /* source extent of blt in x */
    INTEGER sye;    /* source extent of blt in y */

    INTEGER sStart; /* for StretchDDA.  mark the start and stop of the */
    INTEGER dStart; /* source and destination. "flipped" endpoints ok */
    INTEGER sStop;  /* allow for mapping of rows and columns btwn the bms */
    INTEGER dStop;  /* to allow for non-integer stretching/shrinking */

    INTEGER bShrinkColor;/* for Shrinking and COLORONCOLOR case */
    INTEGER sPrev;	 /* previous src column/row in dda */
    INTEGER dPrev;	 /* previous dst column/row in dda */
    INTEGER sLast;	 /* last src column/row in dda */

    DCTYPE  * pDDC; /* pointer to destination DC */
    DCTYPE  * pSDC; /* pointer to source DC */
    DWORD   rop;    /* raster operation to be used */
    LDEVICEBLOCK * pLDevice;        /* device info */
    DRAWMODE    FAR * lpDrawMode;   /* drawing mode */
    IPBITMAP    FAR * lpbmManyLine; /* width = DyExt */
    IPBITMAP    FAR * lpSDevice;	/* source bitmap for cur operation */
/* (the shadow for integer multiple) */
    IPBITMAP    FAR * lpDDevice;	/* dest bitmap for cur operation */
} CLIENTDATA;
typedef CLIENTDATA FAR *LPCLIENTDATA;

INTEGER FAR BltColumns();
INTEGER FAR BltRows();
VOID NEAR SourceStretch(LPCLIENTDATA, FARPROC, INTEGER, INTEGER);
NEAR PASCAL MonoStretchBlt(short,short,short,short,short,short,short,short,IPBITMAP FAR *,IPBITMAP FAR *,WORD, BYTE FAR *);
INTEGER FAR   BltOut(RGNSTATE FAR *, LPCLIENTDATA, DCTYPE *);
INTEGER FAR   BltRows2(INTEGER, INTEGER, LPCLIENTDATA);
IPBITMAP FAR *FAR LockBitmap(HBITMAP);
BOOL NEAR   IntersectRect(LPRECT, LPRECT);

/**************************Public*Routine*******************************\
* IPBITMAP    FAR *NEAR ShrinkLockBitmap(hDC, hBitmap)
* HDC hDC;
* HBITMAP hBitmap;
*
* Locks the given bitmap and sets its PDevice pointer.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

IPBITMAP    FAR *NEAR ShrinkLockBitmap(hDC, hBitmap)
HDC hDC;
HBITMAP hBitmap;
{
    REGISTER    DCTYPE  * pDC;
    IPBITMAP    FAR * lpbm = NULL;

    if (lpbm = (IPBITMAP FAR * )LockBitmap(hBitmap))
    {
	pDC = (DCTYPE * )LMHtoP(hDC);
	if (pDC->DCFlags & DCisMem)
	    lpbm->bmlpPDevice = ((IPBITMAP FAR * )pDC->lpPDevice)->bmlpPDevice;
	else
	    lpbm->bmlpPDevice = pDC->lpPDevice;
    }
    return(lpbm);
}


/**************************Public*Routine*******************************\
* BOOL FAR PASCAL StretchBitBlt(hDDC, dRect, hSDC, sRect, rop)
* HDC hDDC, hSDC;
* RECT    dRect, sRect;
* DWORD   rop;
*
* Performs stretch/shrink on the given bitmap.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*
*  Wed Feb 15 11:54:40 1989   -by-  Amit Chatterjee [amitc]
* MonoStretchBlt now special cases both stretch and shrink to monochrome
* maps. (though only non mirrored cases). The parameter set to this routine
* has been enhanced to include the stretchblt mode and a long pointer to a
* free buffer which can hold one source bitmap scan line.
*
*  Wed Feb 11 08:58:23 1987  	-by-	Hock Lee	[hockl]
* Added fast StretchBlt for non shrinking monochrome bitmap
*
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

/*
**  given: source and destination DCs and rectangles defining the
**      source and destination region.  everything is already in
**      screen coordinates.  both DCs are for real.  operation
**      to be performed is definitely a stretch/shrink.
**
**  overview for the general case:
**      after initial setup, stretch in X direction.  this involves
**      mapping each column in the source bitmap to one or more 
**      columns in the destination bitmap.  the mapping in done 
**      using StretchDDA, which basically performs a Bresenham scan
**      using the extent definitions in X of the source and destination
**      bitmaps as endpoints.  with this mapping, column BLTs are
**      performed to do the stretching (if shrinking is the case, 
**      more than one column from the source gets mapped over to a
**      single column in the destination, the drawing mode determining
**      which one gets to stay).  resulting from this is a bitmap
**      DxExt by SyExt.
**      now the same procedure is done, except in Y this time.  rows
**      from the above bitmap are mapped to rows in the destination,
**      resulting in another bitmap DxExt by DyExt. 
**      this is then mapped onto the actual destination DC with the
**      given raster op.
**  
**      the code also does 'mirroring' in either X or Y.  this is
**      done by maintaining the direction of the stretching during
**      the operation (negative meaning go right to left during
**      column stretching, etc.)
**
**      various shortcuts are used to eliminate the need for creating
**      so many so-called "shadow" bitmaps.  there is also a special
**      case for stretching on monochrome displays,
**      since this is easier to do than the above.
*/

BOOL FAR PASCAL StretchBitBlt(hDDC, dRect, hSDC, sRect, rop)
HDC hDDC, hSDC;
RECT    dRect, sRect;
DWORD   rop;
{
    RGNSTATE    State;      /* used by RgnWalk to keep track of itself */
    CLIENTDATA  clientData;
    INTEGER xsize, ysize;
    INTEGER mode;
    BOOL    sts;
    INTEGER tmp;
    INTEGER SrcIsColor;
    INTEGER DstIsColor;
    INTEGER DstIsDev, SrcIsDev;
    INTEGER bNoShadow;  /* flag indicating if a shadow in use */
    DCTYPE   * pDDC;        /* the destination DC */

    sts = 0;

    pDDC = (DCTYPE * )LMHtoP(hDDC);
    clientData.pSDC = (DCTYPE * )LMHtoP(hSDC);

    DstIsDev = (pDDC->DCFlags & DCisMem) ? FALSE : TRUE;
    SrcIsDev = (clientData.pSDC->DCFlags & DCisMem) ? FALSE : TRUE;

    SrcIsColor = ((clientData.pSDC->dcPlanes != 1) || (clientData.pSDC->dcBitsPixel != 1));
    DstIsColor = ((pDDC->dcPlanes != 1) || (pDDC->dcBitsPixel != 1));

    if (DstIsDev && SrcIsDev)
    {
	if (pDDC->hPDevice != clientData.pSDC->hPDevice)
	    return(0);
    }

/* initial setup and copying of data */
    clientData.dx  = dRect.left;
    clientData.dy  = dRect.top;
    clientData.dxe = dRect.right  - dRect.left;
    clientData.dye = dRect.bottom - dRect.top;

    clientData.sx =  sRect.left;
    clientData.sy =  sRect.top;
    clientData.sxe = sRect.right  - sRect.left;
    clientData.sye = sRect.bottom - sRect.top;

    State.rgsPRgn = (RGN * )pDDC->pRaoClip; /* same for all walks */
    State.rgsDoIntersection = 1;    /* InterRect != bounding box */
    State.rgsInterRect = dRect;

    mode = pDDC->StretchBltMode;

/*------------------------------------------------------------------
**  welcome to the special monochrome stretching case.
**
**  after some setup 'MonoStretchBlt' does the real work, doing
**  everything directly into temporary bitmap
*-------------------------------------------------------------------*/
    if ( (clientData.sxe > 0)	  	/* no mirror */
	 && (clientData.sye > 0)
	 && (!SrcIsColor || !DstIsColor)	/* monochrome source or dst */

	 		/* if the source is a bitmap, it cannot be huge */
    	 && (SrcIsDev || 
	 	(!(((ILBITMAP *)LMHtoP(clientData.pSDC->hBitMap))->bmFlags 
							       & BITMAP_64K)))
			/* destination must be < 64K */
	 && ((((clientData.dxe + 15) / 8) * (DWORD)clientData.dye) < 0x00010000))
    {
	HBITMAP     hbmManyLine;    /* handle to temporary dest bitmap */
	INTEGER	    nLines;	    /* number of scanlines in temp dst bitmap */
	INTEGER	    i;
	INTEGER	    interval;
	INTEGER	    lastytop;
	INTEGER	    lastybottom;
	HANDLE		 hWorkSpace ;
	BYTE FAR *   lpWorkSpace ;

	bNoShadow = (!SrcIsDev)		/* memory bitmap */
		    && (!SrcIsColor)	/* monochrome source */
					/* different handle */
		    && ((clientData.pSDC->hBitMap != pDDC->hBitMap)
					    /* or no overlap */
			|| (sRect.left >= dRect.right
			    || sRect.right < dRect.left
			    || sRect.top > dRect.bottom
			    || sRect.bottom <= dRect.top)
			);

	/* Allocate extra buffer to prevent overwrite since our source 
	 * shadow (if any) is in the temporary destination bitmap
	 */
	for (nLines = clientData.dye + (bNoShadow ? 0 : 1);
	     !(hbmManyLine = CreateCompatibleBitmap(SrcIsColor ? hDDC : hSDC,
							clientData.dxe,
							nLines));
	    )
	    if (bNoShadow)
	    {
		if ((nLines /= 2) <= 0)
		    break;
	    }
	    else
	    {
		if (nLines <= clientData.sye + 1)
		    break;
		else
		    nLines = MAX(nLines / 2, clientData.sye + 1);
	    }

	if (!hbmManyLine)		/* allocation fails */
	    goto OUTX1;

	clientData.lpbmManyLine = ShrinkLockBitmap(hSDC, hbmManyLine); /* hDDC? */


	if (!bNoShadow)
	{   /* fill in the shadow to look like a shadow */
	    clientData.lpSDevice = clientData.lpbmManyLine;

	    /* use bottom of temporary dest buffer as shadow */
	    (*(clientData.pSDC->pLDevice->OEMBitblt))(
		clientData.lpSDevice,
		0,
		nLines - clientData.sye,
		clientData.pSDC->lpPDevice,
		clientData.sx,
		clientData.sy,
		clientData.sxe,
		clientData.sye,
		0x00CC0020,		/* copy source */
		(LONG)0,
		SrcIsColor ?
		    (DRAWMODE FAR * ) & (clientData.pSDC->phDrwMode) :
		    (DRAWMODE FAR * ) & (pDDC->phDrwMode));

	    clientData.sx = 0;		/* set new source to shadow source */
	    clientData.sy = nLines - clientData.sye;
	}
	else
	    clientData.lpSDevice = (IPBITMAP FAR * )clientData.pSDC->lpPDevice;


	/* allocate a buffer to hold one scan of the source bitmap */
	if (!(hWorkSpace = GlobalAlloc (GMEM_FIXED,(DWORD) 
	    (clientData.lpSDevice->ilBitmapOverhead.bmWidthBytes)))) 
	   goto OUTX1 ; /* allocation failed */

	/*lock the buffer and setup a long pointer to it */
	if ((lpWorkSpace = GlobalLock (hWorkSpace)) == NULL)
	   goto OUTX1 ; /* this call should not fail */



	clientData.rop = rop;

	State.rgsDirection = WALKDOWN | WALKRIGHT;


	for (i = 0; i < clientData.dye; i += interval)
	{
	    /* calculate size of dest buffer to use */
	    if (bNoShadow || (nLines == clientData.dye + 1))
		/* use all of dest buffer */
		interval = nLines;
	    else
		/* get as large a dest buffer portion as possible */
			    /* assigned buffer area */
		interval = nLines - clientData.sye
			    /* src buffer no longer needed */
			   + i * clientData.sye / clientData.dye;

	    State.rgsScan = 0;
	    State.rgsInterRect.top = clientData.dy + i;
	    State.rgsInterRect.bottom = State.rgsInterRect.top + interval;
	    if (State.rgsInterRect.bottom > clientData.dy + clientData.dye)
		State.rgsInterRect.bottom = clientData.dy + clientData.dye;

	    lastytop =
	    lastybottom = 0;

	 
	    while (RgnWalk((RGNSTATE FAR * ) &State))
	    {
		/* if we have already done it, skip */
		if (lastytop != State.rgsRetRect.top
		    || lastybottom != State.rgsRetRect.bottom)
		{
		    lastytop = State.rgsRetRect.top;
		    lastybottom = State.rgsRetRect.bottom;

		    /* do all scanlines from lastytop to lastybottom */
		    /* the blting always starts from the first scanlines in
		       our dst buffer */
		    MonoStretchBlt(
			clientData.sx,		/* src x start */
			clientData.sy,		/* src y start */
			clientData.sxe,		/* src x extent */
			clientData.sye,		/* src y extent */
			clientData.dxe,		/* dst x extent */
			clientData.dye,		/* dst y extent */
			lastytop - clientData.dy,  /* number of y dda to run
						    * before first dst scanline
						    */
			lastybottom - clientData.dy - 1, /* last dst scanline */
			clientData.lpSDevice,	/* src bitmap */
			clientData.lpbmManyLine,	/* dst bitmap */
			mode,								/*stretchblt mode*/
			lpWorkSpace						/*buffer to hold 1 source scan line */
			);

		
		}

		(*(pDDC->pLDevice->OEMBitblt))(
		    pDDC->lpPDevice,
		    State.rgsRetRect.left,
		    State.rgsRetRect.top,
		    clientData.lpbmManyLine,
		    State.rgsRetRect.left - clientData.dx,
		    0,				/* always starts from top */
		    State.rgsRetRect.right  - State.rgsRetRect.left,
		    State.rgsRetRect.bottom  - State.rgsRetRect.top,
		    clientData.rop,
		    (IPBRUSHBLK FAR * )pDDC->pPBrush,
		    (DRAWMODE FAR * ) &pDDC->phDrwMode);
	    }

	}

	if (pDDC->globalDCFlags & (LVBEnable|BoundsEnable))
	    LVBUnion(pDDC, dRect.left, dRect.top, dRect.right, dRect.bottom);

	sts = TRUE;

	UnlockBitmap(hbmManyLine);
	DeleteObject(hbmManyLine);

	/* free the allocated work space */
	if (hWorkSpace)
	   {
		GlobalUnlock (hWorkSpace) ;
		GlobalFree (hWorkSpace) ;
	   }

OUTX1:
	;
    }

else

/*********************************************************************/
/*-------------------------------------------------------------------
**  this is the fun part.  it performs a shrink/stretch for the general
**  case of the problem.  nothing neat and clean.  currently this 
**  involves nothing less than brute force (see header).  
**  if you have a better way, please notify someone.
*-------------------------------------------------------------------*/
{
    IPBITMAP    FAR * lpMBitmap;
    HBITMAP     hMBitmap;
    ILBITMAP    * pMBitmap;

/* make sure upper left of destination is in fact in the upper left */
/* also offset rgsInterRect if it is in reverse direction */
    if (clientData.dxe < 0)
    {
	State.rgsInterRect.left = dRect.right + 1;
	State.rgsInterRect.right = dRect.left + 1;
    }
    if (clientData.dye < 0) 
    {
	State.rgsInterRect.top = dRect.bottom + 1;
	State.rgsInterRect.bottom = dRect.top + 1;
    }

/* acual POSITIVE size of intermediate shadow bitmap */
/* size is dxe * sye */
    xsize = ABS(clientData.dxe);
    ysize = ABS(clientData.sye);

    if (DstIsDev)
	clientData.pLDevice = (LDEVICEBLOCK * )pDDC->pLDevice;
    else
	clientData.pLDevice = (LDEVICEBLOCK * )clientData.pSDC->pLDevice;

/* current x stretchblt source is hSDC */
    clientData.lpSDevice = (IPBITMAP FAR * )clientData.pSDC->lpPDevice;

    mode = pDDC->StretchBltMode;

/*-------------------------------------------------------------------
**  we can do a little special casing here.  if the source and destination
**  are the same size in x, there is no need to setup a shadow or 
**  do any operation in x.  the source can be used as is.  
**  However, the algorithm still requires a shadow if sxe == dxe,
**  both DCs use the same device or the same bitmap (ie same DC),
**  and source and dst overlap and ABS(dye) >= ABS(sye).
**
**  the bNoShadow flag remembers whether or not this is the case.
*---------------------------------------------------------------------*/
    if ((clientData.dxe == clientData.sxe) &&	/* same x extent */
	(
	  (!(DstIsDev && SrcIsDev) && (hDDC != hSDC))
	  || (ABS(clientData.dye) < ysize)	    /* or need shadow for y */
						    /* or no overlap */
	  || ((clientData.sxe > 0)?
		(sRect.left >= State.rgsInterRect.right) ||
		    (sRect.right <= State.rgsInterRect.left):
		(sRect.right + 1 >= State.rgsInterRect.right) ||
		    (sRect.left + 1 <= State.rgsInterRect.left))
	  || ((clientData.sye > 0)?
		(sRect.top >= State.rgsInterRect.bottom) ||
		    (sRect.bottom <= State.rgsInterRect.top):
		(sRect.bottom + 1 >= State.rgsInterRect.bottom) ||
		    (sRect.top + 1 <= State.rgsInterRect.top))))
    {
	bNoShadow = TRUE;
	/* in order to "emulate" a shadow, set up the
	** initial source as the DDevice of a fictitious
	** stretching in X that was not needed.
	*/
	clientData.lpDDevice = clientData.lpSDevice;
    }
    else 
    {   /* perform actual stretch in x */
	bNoShadow = FALSE;
	if (!(hMBitmap = CreateCompatibleBitmap(hSDC, xsize, ysize)))
	    goto OUT1;

	if ((((ILBITMAP * )LMHtoP(hMBitmap))->bmFlags & BITMAP_64K)
	     && (!((GDIINFO * )clientData.pSDC->hPDeviceBlock)->dpRaster & RC_BITMAP64))
	    goto OUT2;

	clientData.lpDDevice = ShrinkLockBitmap(hSDC, hMBitmap);

/* 
**  the code below sets up for the column stretch.  what we end up
**  having is the source bitmap as the source, starting at the upper
**  left corner.  the target bitmap has the same height, but the
**  width is that of the final destination.  its origin is at (0,0).
**  possible mirroring is allowed by possibly scanning from right to
**  left into the target bitmap.  'BltColumns' does the actual blt.
*/
	clientData.yExt = ysize;
	if (clientData.sye > 0)
	    clientData.SrcY = sRect.top;
	else
	    clientData.SrcY = sRect.bottom + 1;

	clientData.sStart = sRect.left;
	clientData.sStop  = sRect.right;

	if (clientData.dxe < 0)
	{
	    clientData.dStart = xsize - 1;
	    clientData.dStop  = -1;
	}
	else
	{
	    clientData.dStart = 0;
	    clientData.dStop  = xsize;
	}

/* Setup for shrinking and COLORONCOLOR case
 * make dPrev and sPrev the first columns
 * sLast the last source column
 */
	clientData.dPrev = clientData.dStart;
	clientData.sPrev = clientData.sStart;
	clientData.sLast = clientData.sStop + ((clientData.sxe > 0) ? -1 : 1);

	/* stretch/shrink source using current stretch mode */
	SourceStretch((LPCLIENTDATA) &clientData, (FARPROC)BltColumns, 
		      mode, (xsize < ABS(clientData.sxe)));
    }

/*--------------------------------------------------------- 
**  ok, at this point we have a bitmap that has been stretched/shrunk 
**  in the X direction.  its y value is the source's y value.
**
**  the next step is  stretching/shrinking in the y direction.
*---------------------------------------------------------*/

    clientData.xExt = xsize;        /* for row blting */

/* source is the destination of the x stretch shadow */
    clientData.lpSDevice = clientData.lpDDevice;

    if (bNoShadow) 
    {   /* directly from initial source bmap */
	/* if we are not working from a shadow, the origin is not
	** at (0,0) and must be adjusted properly 
	*/
	if (clientData.sxe > 0)
	    clientData.SrcX = sRect.left;
	else
	    clientData.SrcX = sRect.right + 1;

	clientData.sStart = sRect.top;
	clientData.sStop  = sRect.bottom;
    }
    else 
    {   /* source is x-stretched shadow */
	clientData.SrcX = 0;

	if (clientData.sye < 0)
	{
	    clientData.sStart  = ysize - 1;
	    clientData.sStop   = -1;
	}
	else
	{
	    clientData.sStart  = 0;
	    clientData.sStop   = ysize;
	}
    }

    if (SrcIsColor && !DstIsColor)
	clientData.lpDrawMode = (DRAWMODE FAR * ) & clientData.pSDC->phDrwMode;
    else
	clientData.lpDrawMode = (DRAWMODE FAR * ) & pDDC->phDrwMode;

/*
**  the operation in Y is a shrinking.  this means that we need to set
**  up another shadow bitmap to shrink into.  and only when this one is
**  ready can we actually BLT into the destination.
*/
    if (ABS(clientData.dye) < ysize)
    {
	HBITMAP hSMBitmap;
	ILBITMAP     * pSMBitmap;

	if (!(hSMBitmap = CreateCompatibleBitmap(hSDC, xsize, ABS(clientData.dye)))) 
	    goto OUT4;

	if ((((ILBITMAP * )LMHtoP(hSMBitmap))->bmFlags & BITMAP_64K)
	     && (!((GDIINFO * )clientData.pSDC->hPDeviceBlock)->dpRaster & RC_BITMAP64))
	{
	    DeleteObject(hSMBitmap);
	    goto OUT4;
	}

        clientData.lpDDevice = ShrinkLockBitmap(hSDC, hSMBitmap);

	if (clientData.dye >= 0)
	{
	    clientData.dStart  = 0;
	    clientData.dStop   = clientData.dye;
	}
	else
	{
	    clientData.dStart  = (-clientData.dye) - 1;
	    clientData.dStop   = -1;
	}

/* Setup for shrinking and COLORONCOLOR case
 * make dPrev and sPrev the first rows
 * sLast the last source row
 */
	clientData.dPrev = clientData.dStart;
	clientData.sPrev = clientData.sStart;
	clientData.sLast = clientData.sStop + ((clientData.sye > 0) ? -1 : 1);

/* shrink source using current stretch mode */
	SourceStretch((LPCLIENTDATA) &clientData, (FARPROC)BltRows, mode, 1);

/* call bitblts rgn routine */
	clientData.rop = rop;
	clientData.lpSDevice = clientData.lpDDevice;

/* with the shadow all set up, we are finally ready to BLT the properly
** sized bitmap into the destination with the specified raster op 
*/
	State.rgsDirection = WALKDOWN | WALKRIGHT;
	State.rgsScan = 0;
	while (RgnWalk((RGNSTATE FAR * ) & State))
	    BltOut((RGNSTATE FAR * ) & State, (LPCLIENTDATA) & clientData, pDDC);

	UnlockBitmap(hSMBitmap);
	DeleteObject(hSMBitmap);
    }

/*---------------------------------------------------------------
**  we are growing (or staying the same size) in y, so we can do this
**  directly to the destination without a shadow.
*----------------------------------------------------------------*/
    else
    {
	clientData.rop  = rop;

/*
**  if there is no stretch in y, the X-stretched bitmap is the final
**  goal, and we can now BLT it into the destination bitmap with the
**  given raster op.
*/
	if (clientData.dye == clientData.sye) 
	{  /* no actual growth */
	    State.rgsDirection = WALKDOWN | WALKRIGHT;
	    State.rgsScan = 0;
	   /* x bitmap must be a shadow, else it will be a simple bitblt! */
	    while (RgnWalk((RGNSTATE FAR * ) & State))
		BltOut((RGNSTATE FAR * ) & State, (LPCLIENTDATA) & clientData, pDDC);
	}
/*
**  if stretching is needed in Y, we can perform this directly into the
**  destination bitmap without the use of another shadow.  so let's do it.
*/
	else 
	{
	    clientData.dStart = dRect.top;
	    clientData.dStop  = dRect.bottom;
	    clientData.xOrg = (clientData.dxe >= 0)? dRect.left: dRect.right + 1;

	    clientData.lpDDevice = (IPBITMAP FAR * )pDDC->lpPDevice;

	    State.rgsDirection = WALKDOWN | WALKRIGHT;
	    State.rgsScan = 0;
	    clientData.dstRect = (LPRECT) & State.rgsInterRect;
	    clientData.outRect = (LPRECT) & State.rgsRetRect;
	    clientData.pDDC = pDDC;
	    while (RgnWalk((RGNSTATE FAR * ) & State)) 
	    {
		StretchDDA(clientData.sStart, clientData.dStart, 
		    clientData.sStop, clientData.dStop, 
		    BltRows2, (LPCLIENTDATA) & clientData);
	    }
	}
    }       /* end of growing */

/*
**  now we've done all of the BLTing and all that's left is recording
**  the BLT with the LVB manager and discarding the shadows.
*/
    if (pDDC->globalDCFlags & (LVBEnable|BoundsEnable))
        LVBUnion(pDDC, State.rgsInterRect.left,
		State.rgsInterRect.top,
		State.rgsInterRect.right,
		State.rgsInterRect.bottom);

    sts = TRUE;
OUT4:
    if (!bNoShadow)
	UnlockBitmap(hMBitmap);
OUT2:
    ;
    if (!bNoShadow)
	DeleteObject(hMBitmap);
OUT1:
    ;
}

return(sts);
}


/**************************Public*Routine*******************************\
* VOID NEAR SourceStretch(lpClientData, lpFunc, StretchMode, bShrinking)
* REGISTER LPCLIENTDATA	lpClientData;
* FARPROC		lpFunc;
* INTEGER		StretchMode;
* INTEGER		bShrinking;
*
* Stretch/Shrink a source bitmap using current stretch mode.
* For stretch mode WHITEONBLACK and BLACKONWHITE, initialize
* dst bitmap only if we are shrinking.
* When shrinking in COLORONCOLOR mode, set the flag bShrinkColor so
* that the client DDA function will be able to skip redundant lines/bits.
*
* Effects:
*
* Warnings:
*
* History:
*  Fri Feb 13 14:31:40 1987  	-by-	Hock Lee	[hockl]
* Wrote it.
\***********************************************************************/

VOID NEAR SourceStretch(lpClientData, lpFunc, StretchMode, bShrinking)
REGISTER LPCLIENTDATA	lpClientData;
FARPROC		lpFunc;
INTEGER		StretchMode;
INTEGER		bShrinking;
{
    /*
     * setup rop depending on stretch mode chosen by application 
     * this temporary rop is used to make the shadow source bitmap for final blt
     */
    lpClientData->bShrinkColor = 0;
    lpClientData->rop  = ropS;

    if (bShrinking)
    {
	if (StretchMode == WHITEONBLACK)
	{
	    lpClientData->rop  = ropSDo;
	    InitBitmap(lpClientData->lpDDevice, BKBLACK);
	}
	else if (StretchMode == BLACKONWHITE)
	{
	    lpClientData->rop  = ropSDa;
	    InitBitmap(lpClientData->lpDDevice, BKWHITE);
	}
	else /* if (StretchMode == COLORONCOLOR) */
	{
	    lpClientData->bShrinkColor = 1;	/* Shrinking and COLORONCOLOR */
	}
    }

    /* make the shadow */
    StretchDDA(lpClientData->sStart, lpClientData->dStart, 
	       lpClientData->sStop, lpClientData->dStop, 
	       lpFunc, (LPCLIENTDATA) lpClientData);
}


/**************************Public*Routine*******************************\
* INTEGER FAR BltColumns(sc, dc, lpClientData)
* INTEGER   sc, dc;
* REGISTER    LPCLIENTDATA    lpClientData;
*
* Blt source bitmap onto a shadow bitmap, a column at a time.
* Use to stretch/compress X.
*
* Effects: ?
*
* Warnings:
*    When shrinking in COLORONCOLOR mode, sPrev and dPrev must be
* initialized to sStart and dStart respectively and sLast set to 
* last src column.
*
* History:
*  Fri Feb 13 14:31:40 1987  	-by-	Hock Lee	[hockl]
* Skiped redundant calls to oem when shrinking in COLORONCOLOR mode.
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

INTEGER FAR BltColumns(sc, dc, lpClientData)
INTEGER   sc, dc;
REGISTER    LPCLIENTDATA    lpClientData;
{
    register INTEGER   temp;

    if (lpClientData->bShrinkColor)
    {	/* Special case for Shrinking and COLORONCOLOR */
	if (lpClientData->sLast == sc)	/* blt last dst column */
	{
	    if (lpClientData->dPrev != dc)	/* blt second last column too */
		BltColumns(lpClientData->sPrev, dc, lpClientData);
	}
	else if (lpClientData->dPrev != dc)	/* different dst column */
	{   /* blt previous column */
	    temp = lpClientData->dPrev;
	    lpClientData->dPrev = dc;
	    dc = temp;
	    temp = lpClientData->sPrev;
	    lpClientData->sPrev = sc;
	    sc = temp;
	}
	else				/* do not blt at this time */
	{
	    lpClientData->sPrev = sc;
	    return;
	}
    }

    (*(lpClientData->pLDevice->OEMBitblt))
	(lpClientData->lpDDevice,
	dc,
	0,          /* yOrg = 0 since top of shadow */
	lpClientData->lpSDevice,
	sc,
	lpClientData->SrcY,
	1,          /* dxe = 1 since doing a column blt */
	lpClientData->yExt,
	lpClientData->rop,
	(LONG)0,
	(DRAWMODE FAR * ) & lpClientData->pSDC->phDrwMode);
}


/**************************Public*Routine*******************************\
* INTEGER FAR BltRows(sr, dr, lpClientData)
* INTEGER   sr, dr;
* REGISTER    LPCLIENTDATA    lpClientData;
*
* Performs a single row Blt into shadow bitmap.
* Use to shrink Y.
*
* Effects: ?
*
* Warnings:
*    When shrinking in COLORONCOLOR mode, sPrev and dPrev must be
* initialized to sStart and dStart respectively and sLast set to 
* last src row.
*
* History:
*  Fri Feb 13 14:31:40 1987  	-by-	Hock Lee	[hockl]
* Skiped redundant calls to oem when shrinking in COLORONCOLOR mode.
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

INTEGER FAR BltRows(sr, dr, lpClientData)
INTEGER   sr, dr;
REGISTER    LPCLIENTDATA    lpClientData;
{
    register INTEGER   temp;

    if (lpClientData->bShrinkColor)
    {	/* Special case for Shrinking and COLORONCOLOR */
	if (lpClientData->sLast == sr)	/* blt last dst row */
	{
	    if (lpClientData->dPrev != dr)	/* blt second last row too */
		BltRows(lpClientData->sPrev, dr, lpClientData);
	}
	else if (lpClientData->dPrev != dr)	/* different dst row */
	{   /* blt previous row */
	    temp = lpClientData->dPrev;
	    lpClientData->dPrev = dr;
	    dr = temp;
	    temp = lpClientData->sPrev;
	    lpClientData->sPrev = sr;
	    sr = temp;
	}
	else				/* do not blt at this time */
	{
	    lpClientData->sPrev = sr;
	    return;
	}
    }

    (*(lpClientData->pLDevice->OEMBitblt))
    (lpClientData->lpDDevice,
	0,
	dr,
	lpClientData->lpSDevice,
	lpClientData->SrcX,
	sr,
	lpClientData->xExt,
	1,          /* yExt = 1, since doing a row blt */
	lpClientData->rop,
	(LONG)0,
	(DRAWMODE FAR * ) & lpClientData->pSDC->phDrwMode);

}


/**************************Public*Routine*******************************\
* INTEGER FAR BltRows2(sr, dr, lpClientData)
* INTEGER sr, dr;
* REGISTER    LPCLIENTDATA    lpClientData;
*
* BLT a row into the destination bitmap directly.
* Use to stretch Y.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

INTEGER FAR BltRows2(sr, dr, lpClientData)
INTEGER sr, dr;
REGISTER    LPCLIENTDATA    lpClientData;
{
    RECT    tRect;

    tRect.left   = lpClientData->xOrg;
    tRect.top    = dr;
    tRect.right  = tRect.left + lpClientData->xExt;
    tRect.bottom = tRect.top  + 1;

    if (IntersectRect((LPRECT) & tRect, (LPRECT)lpClientData->outRect))
    {
	(*(lpClientData->pLDevice->OEMBitblt))
	(lpClientData->lpDDevice,
	    tRect.left,
	    dr,
	    lpClientData->lpSDevice,
	    lpClientData->SrcX + tRect.left - lpClientData->dstRect->left,
	    sr,
	    tRect.right - tRect.left,
	    1,
	    lpClientData->rop,
	    (IPBRUSHBLK FAR * )lpClientData->pDDC->pPBrush,
	    lpClientData->lpDrawMode);
    }
}


/**************************Public*Routine*******************************\
* INTEGER FAR BltOut(lpState, lpClientData, pDDC)
* RGNSTATE FAR *lpState;
* LPCLIENTDATA    lpClientData;
* DCTYPE  *pDDC;
*
* This routine does a stright blt from a SHADOW bitmap to destination DC
* for the entire StretchBlt operation.  The source rect starts at (0,0).
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

INTEGER FAR BltOut(lpState, lpClientData, pDDC)
RGNSTATE FAR *lpState;
LPCLIENTDATA    lpClientData;
DCTYPE  *pDDC;
{
    (*(lpClientData->pLDevice->OEMBitblt))
    (pDDC->lpPDevice,
	lpState->rgsRetRect.left,
	lpState->rgsRetRect.top,
	lpClientData->lpSDevice,
	lpState->rgsRetRect.left - lpState->rgsInterRect.left,
	lpState->rgsRetRect.top  - lpState->rgsInterRect.top,
	lpState->rgsRetRect.right  - lpState->rgsRetRect.left,
	lpState->rgsRetRect.bottom - lpState->rgsRetRect.top,
	lpClientData->rop,
	(IPBRUSHBLK FAR * )pDDC->pPBrush,
	lpClientData->lpDrawMode);
}


/**************************Public*Routine*******************************\
* BOOL NEAR IntersectRect(lpDstRect, lpSrcRect)
* LPRECT  lpDstRect;
* LPRECT  lpSrcRect;
*
* Determines if the two rectangles intersect at all.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

BOOL NEAR IntersectRect(lpDstRect, lpSrcRect)
LPRECT  lpDstRect;
LPRECT  lpSrcRect;
{
    lpDstRect->top    = MAX(lpDstRect->top, lpSrcRect->top);
    lpDstRect->left   = MAX(lpDstRect->left, lpSrcRect->left);
    lpDstRect->bottom = MIN(lpDstRect->bottom, lpSrcRect->bottom);
    lpDstRect->right  = MIN(lpDstRect->right, lpSrcRect->right);

    if ((lpDstRect->right  <= lpDstRect->left) || (lpDstRect->bottom <= lpDstRect->top))
	return(lpDstRect->left = lpDstRect->top = lpDstRect->right = lpDstRect->bottom = 0);
    else
	return(TRUE);
}



