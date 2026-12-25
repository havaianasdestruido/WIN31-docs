/* AkiraK's Windows misc. defenitions */

/* GDI only special */

/* on GDI, these routines was called from kind of TextOut supports routines */

#ifdef DBCS_VERT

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
#include    "gdirgn.inc"
#include    "gdixform.inc"
#include    "gdisim.inc"
#include    "gdifeng.inc"

#include    "gdiio.inc"
#include    "gdiesc.inc"
#include    "gdimeta.inc"
#include    "gdimetas.inc"
#include    "gdipal.inc"
#include    "gdi.h"

#include    "d_misc.h"


DWORD FAR PASCAL GetBasicExtent(HDC, BYTE FAR *, INTEGER,INTEGER, LPSHORT);


/* get X-coord. direction in now MapMode */
int XCoordDirection( HANDLE hDC )
{
    if( ((int)PartOfX(GetViewportExt(hDC)) < 0 )
       ^((int)PartOfX(GetWindowExt(hDC)) < 0 )){
	return( -1 );	/* downward */
    } else {
        return( 1 );	/* upward */
    }
}


/* get Y-coord. direction in now MapMode */
int YCoordDirection( HANDLE hDC )
{
    if( ((int)PartOfY(GetViewportExt(hDC)) < 0 )
       ^((int)PartOfY(GetWindowExt(hDC)) < 0 )){
	return( -1 );	/* downward */
    } else {
        return( 1 );	/* upward */
    }
}


PACKEDPOINT ConvertPointLogicalToPhysical( HANDLE hDC, PACKEDPOINT LogicalXY )
{
	POINT TempPoint;

	TempPoint.xcoord = PartOfX( LogicalXY );
	TempPoint.ycoord = PartOfY( LogicalXY );
	LPtoDP( hDC, (LPPOINT)&TempPoint, 1);

	return( MAKELONG_HI_LO( TempPoint.ycoord, TempPoint.xcoord ) );
}



PACKEDPOINT ConvertSizeLogicalToPhysical( HANDLE hDC, PACKEDPOINT LogicalXY )
{
	REGISTER  DCTYPE          * pDC;
	short	TransPts[4];

/* Get the information we need out of the DC. */
	pDC = (DCTYPE * )LMHtoP(hDC);

	if (pDC->MapMode == MM_text) return( LogicalXY );

	TransPts[0] =
	TransPts[1] = 0;

	TransPts[2] = PartOfX( LogicalXY );
	TransPts[3] = PartOfY( LogicalXY );

        LPtoDP(hDC, (LPPOINT)TransPts, 2);

	/* now we need to get the actual extent.  but we have to worry
	** about overflow.  DPtoLP will pin the values to 0x7fff, but
	** we might overflow again doing the subtraction to get the extent.
	** so we look for that.  if the extent turns out to be negative,
	** that means we have overflowed OR that the coordinate system
	** is flipped.  so pin the value to 0x7fff if overflow, ABSOLUTE
	** it if flipped coordinates.
	*/

        if ((TransPts[3] = TransPts[3] - TransPts[1]) < 0)
	{
	    if ( ((pDC->WndExtY < 0) ? 0 : 1)
	    		^ ((pDC->VprtExtY) < 0 ? 0 : 1))
	        TransPts[3] = (-TransPts[3]);
	    else 
	    	TransPts[3] = MAXINT;
	}
        if ((TransPts[2] = TransPts[2] - TransPts[0]) < 0)
	{
	    if ( ((pDC->WndExtX < 0) ? 0 : 1)
	    		^ ((pDC->VprtExtX) < 0 ? 0 : 1))
	        TransPts[2] = (-TransPts[2]);
	    else 
	    	TransPts[2] = MAXINT;
	}

	return(MAKELONG_HI_LO(TransPts[3], TransPts[2]));
}


PACKEDPOINT ConvertSizePhysicalToLogical( HANDLE hDC, PACKEDPOINT PhysicalXY )
{
	REGISTER  DCTYPE          * pDC;
	short	TransPts[4];

/* Get the information we need out of the DC. */
	pDC = (DCTYPE * )LMHtoP(hDC);

	if (pDC->MapMode == MM_text) return( PhysicalXY );

	TransPts[0] =
	TransPts[1] = 0;

	TransPts[2] = PartOfX( PhysicalXY );
	TransPts[3] = PartOfY( PhysicalXY );

        DPtoLP(hDC, (LPPOINT)TransPts, 2);

	/* now we need to get the actual extent.  but we have to worry
	** about overflow.  DPtoLP will pin the values to 0x7fff, but
	** we might overflow again doing the subtraction to get the extent.
	** so we look for that.  if the extent turns out to be negative,
	** that means we have overflowed OR that the coordinate system
	** is flipped.  so pin the value to 0x7fff if overflow, ABSOLUTE
	** it if flipped coordinates.
	*/

        if ((TransPts[3] = TransPts[3] - TransPts[1]) < 0)
	{
	    if ( ((pDC->WndExtY < 0) ? 0 : 1)
	    		^ ((pDC->VprtExtY) < 0 ? 0 : 1))
	        TransPts[3] = (-TransPts[3]);
	    else 
	    	TransPts[3] = MAXINT;
	}
        if ((TransPts[2] = TransPts[2] - TransPts[0]) < 0)
	{
	    if ( ((pDC->WndExtX < 0) ? 0 : 1)
	    		^ ((pDC->VprtExtX) < 0 ? 0 : 1))
	        TransPts[2] = (-TransPts[2]);
	    else 
	    	TransPts[2] = MAXINT;
	}

	return(MAKELONG_HI_LO(TransPts[3], TransPts[2]));
}

PACKEDPOINT AbsoluteSizeOfXY( PACKEDPOINT xy )
{
	return( MAKELONG_HI_LO( ABS( (int)PartOfY(xy) ), ABS( (int)PartOfX(xy) ) ) );
}

PACKEDPOINT ExchangeXAndY( PACKEDPOINT xy )
{
	return( MAKELONG_HI_LO( PartOfX(xy), PartOfY(xy) ) );
}



/* extra */

static void lmemcpy( unsigned char far * dst, unsigned char far * src, unsigned short length )
{
	unsigned short i;
	for( i=0; i<length; i++ ){
		*dst++ = *src++;
	}
}



/**************************Public*Routine*******************************\
* DWORD FAR PASCAL GetSimExtent(
*	HDC		hDC,
*	LPSTR		lpString,
*	INTEGER		Count,
*	INTEGER		RunDDA,
*	LPSHORT		lpdx
* )
*
*  Calculate text extent by bitmap rotate simulation.
*  Return value is device unit.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*	27-Nov-1990 12:00:00  -by-  AkiraK
* Creation
\***********************************************************************/

extern	HANDLE hTmpDC;

DWORD FAR PASCAL GetSimExtent(
	HDC		hDC,
	LPSTR		lpString,	/* The string. */
	INTEGER		Count,	/* The number of characters in the string. */
	INTEGER		RunDDA,	/* dummy */
	LPSHORT		lpdx	/* ptr to delta vectors */
)
{
	REGISTER	DCTYPE	*pDC;
	DCTYPE	*pTmpDC;

	UNIONPOINT xyPhysicalTextExtent;
	UNIONPOINT PhysicalPosition;
	UNIONPOINT PhysicalSize;

	UNIONPOINT DefaultVO;	/* default Viewport Origin */
	UNIONPOINT DefaultVE;	/* default Viewport Extent */
	UNIONPOINT DefaultWO;	/* default Window Origin */
	UNIONPOINT DefaultWE;	/* default Window Origin */
	short DefaultMapMode;
	HANDLE hTmpLogFont, hOrgLogFont, hOldLogFont;
	short nAngle;
	MYLOGFONT TmpLogFont;

	/* get ptr of target device context  */
	pDC = (DCTYPE * )LMHtoP(hDC);

	/* assuming it was errored */
	xyPhysicalTextExtent.packed = 0x80000000L;

	/* get logical font object structure */
	hOrgLogFont = SelectObject( hDC, GetStockObject(SYSTEM_FONT) );
	GetObject( hOrgLogFont, sizeof(MYLOGFONT),(LPSTR)&TmpLogFont );
	SelectObject( hDC, hOrgLogFont );

	/* convert logical coordinate into device coordinate */
	switch(((((FONTTRANSTYPE *)pDC->pPFontTrans)->ftEscapement)/ 900) & 3){
	case 900 :
	case 2700 :
		PhysicalSize.packed = ConvertSizeLogicalToPhysical( 
			hDC, 
			MAKELONG_HI_LO( 
				TmpLogFont.lfWidth,
				TmpLogFont.lfHeight
			) 
		);

		TmpLogFont.lfWidth = PhysicalSize.point.y;
		TmpLogFont.lfHeight = PhysicalSize.point.x;

		break;
	default :
		PhysicalSize.packed = ConvertSizeLogicalToPhysical( 
			hDC, 
			MAKELONG_HI_LO( 
				TmpLogFont.lfHeight,
				TmpLogFont.lfWidth
			) 
		);

		TmpLogFont.lfWidth = PhysicalSize.point.x;
		TmpLogFont.lfHeight = PhysicalSize.point.y;

		break;
	}

	/* save view port setting */
	DefaultVO.packed = GetViewportOrg( hDC );
	DefaultVE.packed = GetViewportExt( hDC );
	DefaultWO.packed = GetWindowOrg( hDC );
	DefaultWE.packed = GetWindowExt( hDC );

#define MM_TEXT 1
	/* set mapping mode as MM_TEXT/non-scaling */
        DefaultMapMode = SetMapMode( hDC, MM_TEXT );

	/* set default scaling */
	SetViewportOrg( hDC, 0, 0 );
	SetViewportExt( hDC, 1, 1 );
	SetWindowOrg( hDC, 0, 0 );
	SetWindowExt( hDC, 1, 1 );

	/* create temporary device context */
	if( hTmpDC == NULL ) {
		hTmpDC = CreateCompatibleDC( NULL );
		if( hTmpDC == NULL ) goto ERROREXITMAP;
	}

	/* get near ptr to tmp DC for later use */
	pTmpDC = (DCTYPE * )LMHtoP(hTmpDC);

	/* force no-rotation */
	TmpLogFont.lfEscapement = 0;
	TmpLogFont.lfOrientation = 0;

	/* create font temorary */
	hTmpLogFont = CreateFontIndirect( (LOGFONT FAR *)&TmpLogFont );
	if( hTmpLogFont == NULL ) goto ERROREXITMAP;

	/* select created font */
	hOldLogFont = SelectObject( hTmpDC, hTmpLogFont );

	/* hTmpDC must have character spacing paramteters 
	/* same as hDC have. This macro copyes */
	/* Character Extra and Space Justification parameters. */
	CopyCharacterSpacingParameters( 
		pTmpDC->phDrwMode, 
		pDC->phDrwMode 
	);

	xyPhysicalTextExtent.packed = GetBasicExtent(
		hTmpDC,
		lpString,
		Count,
		0,
		lpdx
	);

	/* restore character spacing parameters */
	CopyCharacterSpacingParameters( 
		pDC->phDrwMode,
		pTmpDC->phDrwMode
	);

	/* calculate destination positon */
	/* the value was already rounded. */
	switch(((((FONTTRANSTYPE *)pDC->pPFontTrans)->ftEscapement)/ 900) & 3){
	case 900/900 :
	case 2700/900 :
		xyPhysicalTextExtent.packed 
			= ExchangeXAndY( xyPhysicalTextExtent.packed );
		break;
	}

FONT_RELEASE_EXIT:
	SelectObject( hTmpDC, hOldLogFont );

	/* delete created font */
	DeleteObject( hTmpLogFont );

ERROREXITMAP:
	/* restore map mode */
	SetMapMode( hDC, DefaultMapMode );

	/* restore view ports */
	SetViewportOrg( hDC, DefaultVO.point.x, DefaultVO.point.y );
	SetViewportExt( hDC, DefaultVE.point.x, DefaultVE.point.y );
	SetWindowOrg( hDC, DefaultWO.point.x, DefaultWO.point.y );
	SetWindowExt( hDC, DefaultWE.point.x, DefaultWE.point.y );

ERROREXIT:
	return( xyPhysicalTextExtent.packed );
}

#endif
