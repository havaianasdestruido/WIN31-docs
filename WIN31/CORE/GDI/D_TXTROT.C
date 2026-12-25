#ifdef DBCS_VERT

/*********************************************************************
* Module Name: textrot.c
*
* Created: 1989
*
* Author: Akirak 
*
* History:
*
*   09-01-90  update for Windows 3.0 by KenjiK
*   09-0?-90  re-written by AkiraK
*   11-13-91  imported from Kanji Win3.0A by TakeshiH
*
* Copyright (c) 1989  Microsoft Corporation
*
*   This module is created by MSKK for Far East vertical writing
*   support, and is not needed by English Windows.  This whole
*   file is under #ifdef DBCS_VERT so as to allow its inclusion
*   in the makefile.
*
*********************************************************************/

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

#include    "vecttext.h"

#include    "d_misc.h"
#include    "d_win211.inc"


typedef struct {
    INTEGER x;			/* order of these fields is		*/
    INTEGER y;			/* important				*/
    RECT    rtOpaque;
    LPRECT  lprtOpaque;
    WORD    options;
    INTEGER Count;
    RECT    outRect;
    LPSTR   lpString;
    LPSHORT lpdx;
    INTEGER nAngle;
} CLIENTTEXTDATA;

/* The begining of a font file. */
typedef     struct  {
    short	Version;
    DWORD	Size;
    char	Copyright[60];
} Font_Header_Type;

typedef CLIENTTEXTDATA	*PCLIENTTEXTDATA;
typedef CLIENTTEXTDATA	FAR *LPCLIENTTEXTDATA;
typedef CLIENTTEXTDATA	NEAR *NPCLIENTTEXTDATA;

DWORD FAR PASCAL GetBasicExtent(HDC, BYTE FAR *, INTEGER,INTEGER, LPSHORT);

BOOL FAR PASCAL dmInvBlt( HBITMAP, short, short, HBITMAP );
BOOL FAR PASCAL dmRotBlt( HBITMAP, short, short, HBITMAP );

DWORD	FAR PASCAL GetNearestColor(HDC, DWORD);

DWORD FAR PASCAL   TextOutput(HDC, DCTYPE *, LPRECT, LPCLIENTTEXTDATA);
BOOL FAR PASCAL TextSimulations(HDC, INTEGER, LPCLIENTTEXTDATA, INTEGER, INTEGER, INTEGER);

#define PATCOPY     (DWORD)0x00F00021  /* dest = pattern		     */

/*********************************************************************
*        JAPAN owned definitions
*    These gloval variables keep temporary DC and Bitmaps,
*    not for Create and Relase many times. (for save time)
*********************************************************************/

#define HWND LOCALHANDLE

static HWND hRotDC=0, hRotBitmap=0, sRotBitmap=0;
static WORD xRotLen=0, yRotLen=0;

static HWND hInvDC=0, hInvBitmap=0, sInvBitmap=0;
static WORD xInvLen=0, yInvLen=0;

HWND hTmpDC=0;	/* common temp-DC for GETTEXTE,GETTEXTM and TEXTROT */
static HWND hTmpBitmap=0, sTmpBitmap=0;
static WORD xTmpLen=0, yTmpLen=0;



/***************************
* ColorTextBitBlt : BitBlt monocrom temp bitmap to color bitmap
* This function is local support function for RotBlt
 ***************************/
static void FAR PASCAL ColorTextBitBlt(
	HWND	hDstDC,			/* hSrcDC's MapMode must be MM_TEXT (PHYSICAL==LOGICAL)*/
	short	xDstPos, short yDstPos,	/* POINT in DstBitmap of hDstDC */
	short	xDstLen, short yDstLen,	/* SIZE to output */
	HWND    hSrcDC,			/* hSrcDC's MapMode must be MM_TEXT (PHYSICAL==LOGICAL)*/
	short	xSrcPos, short ySrcPos	/* POINT in SrcBitmap of hSrcDC */
)
{
	DWORD OldTxColor, OldBkColor;
	if (GetBkMode(hDstDC)==TRANSPARENT) {
		/* when TRANSPARENT */
		OldTxColor=SetTextColor(hDstDC, 0x000000L);
		OldBkColor=SetBkColor  (hDstDC, 0xFFFFFFL);
		BitBlt(hDstDC, xDstPos, yDstPos, xDstLen, yDstLen, hSrcDC, xSrcPos, ySrcPos, 0x008800C6L ); /* DSa:SRCAND */
		SetTextColor(hDstDC, OldTxColor);
		SetBkColor  (hDstDC, 0x000000L);
		BitBlt(hDstDC, xDstPos, yDstPos, xDstLen, yDstLen, hSrcDC, xSrcPos, ySrcPos, 0x00EE0086L);	/* DSo:SRCCOPY */
		SetBkColor  (hDstDC, OldBkColor);
	} else /* when OPAQUE */ {
		BitBlt(hDstDC, xDstPos, yDstPos, xDstLen, yDstLen, hSrcDC, xSrcPos, ySrcPos, 0x00CC0020L);
	}
}


/***************************
* MonoTextBitBlt : BitBlt monocrom temp bitmap to monocrom bitmap
* This function is local support function for RotBlt
 ***************************/
static void FAR PASCAL MonoTextBitBlt(
	HWND	hDstDC,			/* hSrcDC's MapMode must be MM_TEXT (PHYSICAL==LOGICAL)*/
	short	xDstPos, short yDstPos,	/* POINT in DstBitmap of hDstDC */
	short	xDstLen, short yDstLen,	/* SIZE to output */
	HWND    hSrcDC,			/* hSrcDC's MapMode must be MM_TEXT (PHYSICAL==LOGICAL)*/
	short	xSrcPos, short ySrcPos	/* POINT in SrcBitmap of hSrcDC */
)
{
	DWORD BkColor, TextColor;

	TextColor = GetNearestColor(hDstDC, GetTextColor(hDstDC) );
	BkColor = GetNearestColor(hDstDC, GetBkColor(hDstDC) );
	if (GetBkMode(hDstDC)==TRANSPARENT) {
		if( TextColor == 0L ){
			/* DSa : SRCAND */
			BitBlt(hDstDC, xDstPos, yDstPos, xDstLen, yDstLen, hSrcDC, xSrcPos, ySrcPos, 0x008800C6L );
		} else {
			/* DSno : MERGEPAINT */
			BitBlt(hDstDC, xDstPos, yDstPos, xDstLen, yDstLen, hSrcDC, xSrcPos, ySrcPos, 0x00BB0226L);
		}
	} else {
		if( BkColor == 0L && TextColor == 0L ){
			/* 0 : BLACKNESS */
			BitBlt(hDstDC, xDstPos, yDstPos, xDstLen, yDstLen, NULL, 0, 0, 0x00000042L);
		} else if( BkColor != 0L && TextColor != 0L ){
			/* 1 : WHITENESS */
			BitBlt(hDstDC, xDstPos, yDstPos, xDstLen, yDstLen, NULL, 0, 0, 0x00FF0062L);
		} else if( BkColor == 0L && TextColor != 0L ){
			/* Sn : NOTSRCCOPY */
			BitBlt(hDstDC, xDstPos, yDstPos, xDstLen, yDstLen, hSrcDC, xSrcPos, ySrcPos, 0x00330008L);
		} else {
			/* S : SRCCOPY */
			BitBlt(hDstDC, xDstPos, yDstPos, xDstLen, yDstLen, hSrcDC, xSrcPos, ySrcPos, 0x00CC0020L);
		}
	}
}


/*****************************************************************
*   RotBlt : Put a Bitmap on bitmap with rotation by 0,90,180,270 degree
*    (This function use dmRotBlt, dmInvBlt. 
*      These are dot matrics printer support functions.)
*  This function assume MapMode, both of Src and Dst are MM_TEXT.
*  This function select ROP code myself by GetBkMode.
 *****************************************************************/
BOOL FAR PASCAL RotBlt(hDstDC, xDstPos, yDstPos, xDstLen, yDstLen,
                             hSrcDC, xSrcPos, ySrcPos, xSrcLen, ySrcLen, nAngle)
HWND	hDstDC;			/* hSrcDC's MapMode must be MM_TEXT (PHYSICAL==LOGICAL)*/
HWND    hSrcDC;			/* hSrcDC's MapMode must be MM_TEXT (PHYSICAL==LOGICAL)*/
WORD	xDstPos  , yDstPos;	/* POINT in DstBitmap of hDstDC */
WORD	xDstLen  , yDstLen;	/* SIZE to output */
WORD	xSrcPos  , ySrcPos;	/* POINT in SrcBitmap of hSrcDC */
WORD	xSrcLen  , ySrcLen;	/* SIZE to output */
WORD	nAngle;			/* rotation angle: 0, 900, 1800, 2700 only */
{
	DCTYPE *pDstDC;
	BOOL DstIsColor;
	BOOL bResult;

	pDstDC = (DCTYPE * )LMHtoP(hDstDC);

	/* ---- invblt if angle 90-179 or 180-269 --------------------- */
	if (nAngle==900 || nAngle==1800) {
		if( hInvDC == NULL ) {
			hInvDC=CreateCompatibleDC( NULL );
			if( hInvDC == NULL ) return( FALSE );
		}
		if( (xInvLen<xSrcLen || yInvLen<ySrcLen) && hInvBitmap ) {
			SelectObject( hInvDC, sInvBitmap );
			DeleteObject( hInvBitmap );
			hInvBitmap = NULL;	/* show not created */
		}
		if( hInvBitmap == NULL ) {
			hInvBitmap=CreateBitmap(xSrcLen, ySrcLen, 1, 1, (LPSTR)NULL);
			if( hInvBitmap == NULL ) return( FALSE );
			sInvBitmap=SelectObject(hInvDC, hInvBitmap);
			xInvLen = xSrcLen;
			yInvLen = ySrcLen;
		}

		/* ---- actual inversion of bits -------------------------- */
		bResult = dmInvBlt(hInvDC , xSrcLen, ySrcLen, hSrcDC);
		if( bResult == FALSE ) return( FALSE );

		hSrcDC = hInvDC;
	}

	/* ---- rotblt if angle 90-179 or 270-359 --------------------- */
	if (nAngle==900 || nAngle==2700) {
		if (!hRotDC) hRotDC=CreateCompatibleDC( NULL );
		if( hRotDC == NULL ) return( FALSE );
		if ((xRotLen<ySrcLen || yRotLen<xSrcLen) && hRotBitmap) {
			SelectObject(hRotDC, sRotBitmap);
			DeleteObject(hRotBitmap);
			hRotBitmap = NULL;
		}
		if (!hRotBitmap) {
			hRotBitmap = CreateBitmap(ySrcLen, xSrcLen, 1, 1, (LPSTR)NULL);
			if( hRotBitmap == NULL ) return( FALSE );
			sRotBitmap = SelectObject(hRotDC, hRotBitmap);
			xRotLen=ySrcLen; yRotLen=xSrcLen;
		}

		/* ---- actual rotation of bits --------------------------- */
		bResult = dmRotBlt(hRotDC , xSrcLen, ySrcLen, hSrcDC);
		if( bResult == FALSE ) return( FALSE );

		hSrcDC=hRotDC;
	}

	/* ---- have to get all objects ------------------------------- */
	/* ---- this is not the right way to
		obtain objects for this function ------------------ */

	DstIsColor = ((pDstDC->dcPlanes != 1) || (pDstDC->dcBitsPixel != 1));
	if( DstIsColor ){
		/* when distination bitmap is color */
		ColorTextBitBlt( hDstDC, xDstPos, yDstPos, xDstLen, yDstLen, hSrcDC, xSrcPos, ySrcPos );
	} else {
		/* when distination bitmap is mono */
		MonoTextBitBlt( hDstDC, xDstPos, yDstPos, xDstLen, yDstLen, hSrcDC, xSrcPos, ySrcPos );
	}

	return( TRUE );
}




/*****************************************************/
/* Free unnecessary bitmaps when simulation not need */
/* (called from textout.c's normaly textout)         */
/*****************************************************/
void FAR PASCAL FreeTempTextRotBitmaps( void )
{
	if( hTmpBitmap != NULL ) {

		SelectObject( hTmpDC, sTmpBitmap );
		DeleteObject( hTmpBitmap );
		hTmpBitmap = NULL;

		if( hRotBitmap != NULL ) {
			SelectObject( hRotDC, sRotBitmap );
			DeleteObject( hRotBitmap );
			hRotBitmap = NULL;
		}

		if( hInvBitmap != NULL ) {
			SelectObject( hInvDC, sInvBitmap );
			DeleteObject( hInvBitmap );
			hInvBitmap = NULL;
		}

	}
}

/**************************************/
/*   TEXT ROTATION OUT MAIN ROUTINE   */
/**************************************/

/**************************Public*Routine*******************************\
* BOOL FAR PASCAL TextRotation(hDC, nAngle, lpClientData)
* LOCALHANDLE     hDC;
* short           nAngle;
* LPCLIENTTEXTDATA    lpClientData;
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*     21-Jul-1989 12:00:00  -by-    Akira Kawamata ( AkiraK )
* Creation
\***********************************************************************/

BOOL FAR PASCAL TextRotation(
	LOCALHANDLE     hDC,
	LPCLIENTTEXTDATA    lpClientData
)
{
		INTEGER	Simulations;
		LPRECT lpRECT;
		REGISTER DCTYPE *pDC;
		DCTYPE *pTmpDC;
		FONTTRANSTYPE *pFT;

		UNIONPOINT xyPhysicalTextExtent;
		UNIONPOINT xyPhysicalTextExtentWithRot;
		UNIONPOINT PhysicalPosition;
		UNIONPOINT PhysicalSize;

		UNIONPOINT DefaultVO;	/* default Viewport Origin */
		UNIONPOINT DefaultVE;	/* default Viewport Extent */
		UNIONPOINT DefaultWO;	/* default Window Origin */
		UNIONPOINT DefaultWE;	/* default Window Origin */
		short DefaultMapMode;
		int ErrorFlag;
		static CLIENTTEXTDATA	TempClientDataBody;
		HANDLE hTmpLogFont, hOrgLogFont, hOldLogFont;
		MYLOGFONT TmpLogFont;
		short OldCount;
		HWND hOldRgn;
		RECT BackClearRect;

		int nResult;

		BOOL bClipCombined;

		BOOL bResult;

		INTEGER		bVertical = 0;
		LPSTR		lpSrc;
		PHYSFONTTYPE	FAR * lpPFont;
		LOGFONTTYPE	FAR * lpLogFont;
		INTEGER		i;

		/* assume it was failed */
		bResult = FALSE;

		/* assume clipping didn't combined */
		bClipCombined = FALSE;

		hOldRgn = NULL;

		pDC = (DCTYPE * )LMHtoP(hDC);
		pFT = (FONTTRANSTYPE *)((DCTYPE * )pDC)->pPFontTrans;

		lpRECT = lpClientData->lprtOpaque;

		/* Do the clipping rectangle */
		if( (lpRECT!=NULL) && (lpClientData->options & ETO_CLIPPED) ) {
			if( pDC->hClipRgn != NULL ) {

				hOldRgn = CreateRectRgn(0, 0, 1, 1);

				if( hOldRgn == NULL) goto ERROREXIT;

				bClipCombined = TRUE;

				nResult = CombineRgn(
					hOldRgn, 
					pDC->hClipRgn, 
					hOldRgn, 
					RGN_COPY
				);

				if( nResult == ERROR ) {
					goto RESET_ERROR_EXIT;
				}

				OffsetRgn(
					hOldRgn, 
					-(pDC->DCOrgX), 
					-(pDC->DCOrgY)
				);
			} else {
				hOldRgn = pDC->hClipRgn;
				bClipCombined = TRUE;
			}

			nResult = IntersectClipRect(
				hDC, 
				lpRECT->left, 
				lpRECT->top,
				lpRECT->right,
				lpRECT->bottom
			);

			if( nResult == ERROR) goto RESET_ERROR_EXIT;

		}

		/* get logical font object structure */
		hOrgLogFont = SelectObject( hDC, GetStockObject(SYSTEM_FONT) );
		GetObject( hOrgLogFont, sizeof(MYLOGFONT),(LPSTR)&TmpLogFont );
		SelectObject( hDC, hOrgLogFont );

		/* convert logical coordinate into device coordinate */
		switch( lpClientData->nAngle ) {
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


		/* Do the clear background rectangle */
		if( (lpClientData->options & ETO_OPAQUE) && (lpRECT!=NULL) ) {


			HANDLE hbr;     /* The brush handle */
			HANDLE hbrold;	/* old brush handle */

			hbr = CreateSolidBrush(
				GetNearestColor(hDC, GetBkColor(hDC) )
			);

			if( hbr == FALSE ) goto ERROREXITMAP;

			hbrold = SelectObject(hDC, hbr);
			if( hbrold == NULL ) {
				DeleteObject(hbr);		/* clean up */
				goto ERROREXITMAP;
			}

			/* Fill the blanking box with the background color */
			/* Added NULL for SrcDC since its using PATCOPY ROP. */
			BitBlt(
				hDC, 
				lpRECT->left, 
				lpRECT->top,
				lpRECT->right - lpRECT->left,
				lpRECT->bottom - lpRECT->top,
				(HDC)NULL, 
				0, 
				0, 
				PATCOPY
			);

			/* restore the old brush */
			SelectObject( hDC, hbrold );
			DeleteObject(hbr);/* say bye to temp brush we made */

		}

		/* if string length is ZERO, we need to only opaque fill */
		if( lpClientData->Count == 0 ) {
			bResult = TRUE;			/* success */
			goto ERROREXITMAP;	/* success return */
		}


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

		/* get text box size to create bitmap in device coordinate */
		if( lpClientData->lpdx == NULL ) {

			xyPhysicalTextExtent.packed = GetTextExtent(
				hTmpDC,
				lpClientData->lpString,
				lpClientData->Count
			);

		} else {
			xyPhysicalTextExtent.packed = GetBasicExtent(
				hTmpDC,
				lpClientData->lpString,
				lpClientData->Count,
				0,
				lpClientData->lpdx
			);
		}

		/* create horizontal output bitmap */

		/* if we already have temp bitmap, */
		if( hTmpBitmap != NULL ) {
			/* check the size of bitmap we already have. */
			if( 
				xTmpLen < xyPhysicalTextExtent.point.x
				|| yTmpLen < xyPhysicalTextExtent.point.y
			) {
				/* if the size is not enough */
				/* trush away the bitmap */
				SelectObject( hTmpDC, sTmpBitmap );
				DeleteObject( hTmpBitmap );
				/* show not created */
				hTmpBitmap = NULL;
			}
		}

		/* if not created, now create */
		if( hTmpBitmap == NULL ) {

			/* create mono-crome bitmap */
			hTmpBitmap = CreateBitmap(
				xyPhysicalTextExtent.point.x, 
				xyPhysicalTextExtent.point.y, 
				1, 
				1, 
				(LPSTR)NULL
			);

			/* error? exit */
			if( hTmpBitmap == NULL ) goto FONT_RELEASE_EXIT;

			/* select with temp device context */
			sTmpBitmap = SelectObject( hTmpDC, hTmpBitmap );

			/* keep created bitmap size */
			xTmpLen = xyPhysicalTextExtent.point.x;
			yTmpLen = xyPhysicalTextExtent.point.y;
		}

		/* duplicate cleant text data structure for writing temp */
		TempClientDataBody = *lpClientData;

		/* set output position */
		TempClientDataBody.x = 0;
		TempClientDataBody.y = 0;

		/* nAngle must be ZERO */
		TempClientDataBody.nAngle = 0;

		/* create backgroud rectangle structure */
		BackClearRect.left   = 0;
		BackClearRect.top    = 0;
		BackClearRect.right  = xyPhysicalTextExtent.point.x;
		BackClearRect.bottom = xyPhysicalTextExtent.point.y;

		/* set backgroud opaque rectangle */
		TempClientDataBody.lprtOpaque = &BackClearRect;
		TempClientDataBody.options = ETO_OPAQUE;

		/* set transparent mode in temo device context */
		SetBkMode(hTmpDC, TRANSPARENT);

#define npTextXform ((FONTTRANSTYPE * )pTmpDC->pPFontTrans)
#define npGdiInfo ((GDIINFO *)pTmpDC->pPDeviceBlock)
#define lpFont ((PHYSFONTTYPE FAR * )pTmpDC->lpPFont)

		/* check we should simulate of not */
#ifdef DBCS_WIFE       // 'Don't masking process' Dec.27,1990 AkiraK
		if( ( lpFont->dfType & PF_EXTERNAL_FONT ) != 0 ) {
		    Simulations = npTextXform->ftAccelerator;
		} else {
		    Simulations =
			((npTextXform->ftAccelerator) & ~(npGdiInfo->dpText));
		}
#else
		Simulations =
			((npTextXform->ftAccelerator) & ~(npGdiInfo->dpText));
#endif

#define SIMULATION_BITS (TC_EA_DOUBLE|TC_IA_ABLE|TC_UA_ABLE|TC_SO_ABLE)
#define ISNOTDRAFT(p) (((p->DCFlags2) & DRAFTFLAG) == 0)

	/* Get logical font. */
	lpLogFont = ((LOGFONTTYPE FAR * )
		    &(((ILFONTBLK * )LMHtoP(pTmpDC->hLFont))->ilFontOverhead));

	/* if requested TATEGAKI requirement with GDI-Font,
		we must simulate as if it is. */
	if ((*(lpLogFont->lfFaceName) == '@')		/* Vertical writing */
	&& (lpLogFont->lfCharSet == SHIFTJIS_CHARSET)		/* SHIFTJIS */
	&& (!(pTmpDC->DCFlags2 & (dfFont|deFont|SimVectFont))))	/* GDI Font */
	{
		lpPFont = (PHYSFONTTYPE FAR * )pTmpDC->lpPFont;
		lpSrc   = ((BYTE FAR * )lpPFont) + lpPFont->dfFace;
		if(!(pTmpDC->DCFlags2 & dfFont))
			lpSrc -= sizeof(Font_Header_Type);

	/* See if logical font is a disk based vertical font.
	   Or if the physical font itself is a vertical font.
	*/
		if (*lpSrc != '@')
		{
	    /*	Modify Physical font Facename to reflect that it is
		a vertical font.
	    */
			for(i=0;lpSrc[i];i++);
			for ( ; i>=0; i--)
				*(lpSrc+i+1)=*(lpSrc+i);

			*lpSrc='@';
		}
		bVertical = 1;
	}

		/* we need to call TextSimulations? */
		if( ((Simulations & SIMULATION_BITS) != 0)&&ISNOTDRAFT(pDC) ) {

			ErrorFlag = TextSimulations(
				hTmpDC, 
				Simulations, 
				(LPCLIENTTEXTDATA)&TempClientDataBody,
				lpFont->dfPixHeight,
				lpFont->dfAscent,
				lpFont->dfInternalLeading
			);
		} else {
			ErrorFlag = TextOutput(
				hTmpDC,
				(DCTYPE *)pTmpDC,
				(LPRECT) &((RGN *)pTmpDC->pRaoClip)->rgnBBox,
				(LPCLIENTTEXTDATA)&TempClientDataBody
			);
		}

		if( bVertical ) {
			for (i=0; ; i++) {
				if(!(lpSrc[i]=lpSrc[i+1])) break;
			}
		}

		/* restore character spacing parameters */
		CopyCharacterSpacingParameters( 
			pDC->phDrwMode,
			pTmpDC->phDrwMode
		);

		/* output failed? exit. */
		if( ErrorFlag == FALSE ) goto FONT_RELEASE_EXIT;

		/* calculate destination positon */
		/* the value was already rounded. */
		switch( lpClientData->nAngle ) {
		case 0 :

			xyPhysicalTextExtentWithRot.packed 
				= xyPhysicalTextExtent.packed;

			PhysicalPosition.point.x = lpClientData->x;
			PhysicalPosition.point.y = lpClientData->y;

			break;
		case 900 :

			xyPhysicalTextExtentWithRot.packed 
				= ExchangeXAndY( xyPhysicalTextExtent.packed );

			PhysicalPosition.point.x = lpClientData->x;
			PhysicalPosition.point.y = lpClientData->y
				- xyPhysicalTextExtent.point.x;
			break;
		case 1800 :

			xyPhysicalTextExtentWithRot.packed 
				= xyPhysicalTextExtent.packed;

			PhysicalPosition.point.x = lpClientData->x
				- xyPhysicalTextExtent.point.x;
			PhysicalPosition.point.y = lpClientData->y
				- xyPhysicalTextExtent.point.y;

			break;
		case 2700 :

			xyPhysicalTextExtentWithRot.packed 
				= ExchangeXAndY( xyPhysicalTextExtent.packed );

			PhysicalPosition.point.x = lpClientData->x
				- xyPhysicalTextExtent.point.y;
			PhysicalPosition.point.y = lpClientData->y;
			break;
		}

		/* not to over flow */
		if( (LONG)PhysicalPosition.point.x 
		  + (LONG)xyPhysicalTextExtentWithRot.point.x > 32767L ) {
			xyPhysicalTextExtentWithRot.point.x
				= 32767 - PhysicalPosition.point.x;
		}
		if( (LONG)PhysicalPosition.point.y
		  + (LONG)xyPhysicalTextExtentWithRot.point.y > 32767L ) {
			xyPhysicalTextExtentWithRot.point.y
				= 32767 - PhysicalPosition.point.y;
		}

		/* really transfer to target device context */
		bResult = RotBlt(
			hDC,
			PhysicalPosition.point.x, 
			PhysicalPosition.point.y,
			xyPhysicalTextExtentWithRot.point.x, 
			xyPhysicalTextExtentWithRot.point.y,
			hTmpDC,
			0, 
			0,
			xyPhysicalTextExtent.point.x,
			xyPhysicalTextExtent.point.y,
			lpClientData->nAngle
		);

		/* release created font */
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

		/* if output region was combined, */
RESET_ERROR_EXIT:
		if( bClipCombined == TRUE ) {
			/* select old region */
			nResult = SelectClipRgn( hDC, hOldRgn );
			if( nResult == ERROR ) bResult == FALSE;
		}

CLEANUP_ERROR_EXIT:
		/* delete temp region */
		if( hOldRgn != NULL ) {
			DeleteObject( hOldRgn );
		}

ERROREXIT:
		return( bResult );
}

#endif	// DBCS_VERT
