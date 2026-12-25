//
// This is the DBCS version of TEXTOUT.C.
//

/****************************Module*Header******************************\
*
* Module Name: textout.c
*
* Routines:
*
* BOOL	API	     IExtTextOut (HDC hDC, INTEGER xPos, INTEGER yPos,
*			         WORD wOptions, LPRECT lpRect, LPSTR lpString,
*			         INTEGER nCount, LPSHORT lpDx)
* BOOL	FAR PASCAL   TextOut	 (HDC hDC, INTEGER xPos, INTEGER yPos,
*			         LPSTR lpString, INTEGER nCount)
* DWORD	FAR	     TextOutput	 (HDC hDC, REGISTER DCTYPE *pDC, LPRECT lpRect,
*				 LPCLIENTTEXTDATA lpClientData)
* void	FAR PASCAL   TextWalk	 (HDC hDC, REGISTER DCTYPE  *pDC,
*				 PRGNSTATE pState,
*				 LPCLIENTTEXTDATA lpClientData)
*
* Created: 1983
* Author: Paul Klingler
*
* Copyright (c) 1983, 1984, 1985, 1986, 1987  Microsoft Corporation
*
* A general description of how the module is used goes here.
*
* Additional information such as restrictions, limitations, or special
* algorithms used if they are externally visible or effect proper use
* of the module.
*
* History:
*  August 10, 1991	-by-	Murray Sargent III	[v-murrs]
*	Redirected region references to separate segment using based ptr's
*
\***********************************************************************/

/* GDI application level text routine.
   Here we grovel through the various things hanging off of the DC
   and patch up anything which isn't in place. */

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
#include    "gdihooks.h"

#include    "vecttext.h"
#include    "gdiout.inc"
#include    "fscdefs.h" 		/* function definitions specific to */
#include    "sc.h"			/* GDI's internal scan converter    */

#ifdef DBCS_VERT
#include    "d_misc.h"
#include    "fontdefs.h"

#define ANGLE_0		0
#define ANGLE_90	1
#define ANGLE_180	2
#define ANGLE_270	3
#define ANGLE_VERT	0x01	// mask pattern
#endif

typedef struct {
    INTEGER	    bCount;
    INTEGER	    limit;
    LOGBRUSH  FAR * lpStackBrush;
} CLIENTBRUSHDATA;

typedef CLIENTBRUSHDATA      *PCLIENTBRUSHDATA;
typedef CLIENTBRUSHDATA  FAR *LPCLIENTBRUSHDATA;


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
#ifdef DBCS_VERT
    INTEGER nAngle;
#endif
} CLIENTTEXTDATA;

typedef CLIENTTEXTDATA	*PCLIENTTEXTDATA;
typedef CLIENTTEXTDATA	FAR *LPCLIENTTEXTDATA;

LPSTR NEAR PASCAL  AllocFrame(WORD);
INTEGER FAR PASCAL CheckMetaFile (INTEGER);
DWORD NEAR PASCAL  EngineExtTextOutI(HDC, Byte FAR *,DCTYPE *,int,int,LPRECT,
			LPSTR,int,DRAWMODE FAR *,LPSTR,LPSHORT,LPRECT,WORD);
DWORD FAR PASCAL   EngineGetBasicExtentFar(DCTYPE *, LPSTR, LPSHORT, int);
DWORD FAR PASCAL   ExtGetTextExtent(HDC,LPSTR,WORD,LPSHORT,LPSHORT);
void NEAR PASCAL   FreeFrame(WORD);
INTEGER FAR PASCAL ClipTest(REGISTER DCTYPE *pDC, INTEGER x1, INTEGER y1,
						  INTEGER x2, INTEGER y2);
INTEGER FAR PASCAL GetPFont(HDC, HANDLE);
BOOL API	   IExtTextOut(HDC hDC, INTEGER xPos, INTEGER yPos,
		       WORD wOptions, LPRECT lpRect, LPSTR lpString,
		       INTEGER nCount, LPSHORT lpDx);
PHYSFONTTYPE FAR * NEAR PASCAL LockBits(PHYSFONTTYPE FAR *, LPSTR, INTEGER);
BOOL FAR PASCAL    LVBUnion(DCTYPE *,short,short,short,short);
DWORD NEAR PASCAL  RotateExtTextOutI(HDC, Byte FAR *,DCTYPE *,int,int,LPRECT,
			LPSTR,int,DRAWMODE FAR *,LPSTR,LPSHORT,LPRECT,WORD);
BOOL FAR PASCAL	   RgnWalk(PRGNSTATE pState);
short FAR PASCAL   SetTextAlign(HDC, short);
BOOL FAR PASCAL    SimExtTextOut(HDC,INTEGER,INTEGER,WORD,LPRECT,
			LPSTR, INTEGER, LPSHORT);
DWORD FAR PASCAL   TextOutput(HDC, DCTYPE *, LPRECT, LPCLIENTTEXTDATA);
INTEGER FAR PASCAL TextSimulations(HDC, INTEGER, LPCLIENTTEXTDATA,
			INTEGER, INTEGER, INTEGER);
VOID FAR PASCAL    TextWalk(HDC, DCTYPE *, RGNSTATE FAR *, LPCLIENTTEXTDATA);
void NEAR PASCAL   UnlockBits(PHYSFONTTYPE FAR *);
DWORD FAR PASCAL   VectTextOutput(HDC hDC, INTEGER xPos, INTEGER yPos,
			LPSTR lpString, INTEGER Count, LPINT lpDX, BOOL bDraw);
BOOL IsRotScalableFont(REGISTER DCTYPE *);
#ifdef DBCS_VERT       /* KenjiK(MSKK) : '90-09-06 */
BOOL FAR PASCAL TextRotation(LOCALHANDLE,LPCLIENTTEXTDATA);
BOOL FAR PASCAL FreeTempTextRotBitmaps( void );
#endif

// DWORD NEAR PASCAL EngineGetStrExt(PHYSFONTTYPE FAR *, LPSTR, LPSHORT,
//				     DRAWMODE FAR *, int); //in FONTENG4.ASM
// BOOL NEAR PASCAL GetEFontKerningPairs(DCTYPE *, LPSTR, INTEGER, LPSHORT);

WORD NEAR PASCAL DrawGlyph(sc_BitMapData *pBmpData, DCTYPE *pDC,
			   int nX, int nY, GLYPHMETRICS far *lpMetrics,
                           int *pTemp, LPRECT lpClip);
extern DWORD GDIWinFlags;
extern GDIINFO * TargetPDevice;
//extern HDC  hCurrentDC;		  // defined in FONTENG2.ASM
extern WORD wRasterizerEnabled; 	// defined in FONTENG2.ASM
#define NO_DC	0x100			// must have same value as in gdifeng.inc

#ifdef DBCS_VERT
BOOL   bTextOutputStatus;
#endif

/********************************Public Routine*******************************
*
* BOOL API IExtTextOut(HDC hDC, INTEGER xPos, INTEGER yPos,
*		     WORD wOptions, LPRECT lpRect, LPSTR lpString,
*		     INTEGER nCount, LPSHORT lpDx)
*
* SDK function to write the character string lpString within a rect on
* the display for hDC using the currently selected font.  The rect region
* can be opaque (filled with the current background color) and it can be
* a clipping region.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  July 29, 1991   -by-   Murray Sargent III [v-murrs]
*	Redirected region data references to a separate data segment,
*	and added this nifty comment block.
*****************************************************************************/

BOOL API IExtTextOut(HDC hDC, INTEGER xPos, INTEGER yPos,
		     WORD wOptions, LPRECT lpRect, LPSTR lpString,
		     INTEGER nCount, LPSHORT lpDx)
{
    REGISTER	DCTYPE	*pDC;
    REGISTER	BPRGN	pRaoClip;
    INTEGER		Simulations, i;
    CLIENTTEXTDATA	clientData;
    RGNSTATE		rgnState;
    TEXTMETRIC		Metrics;
    INTEGER		xAdj=0;
    INTEGER		yAdj=0;
    PHYSFONTTYPE FAR * 	lpFont;
			// keep track of doing temporary storage allocation
    BOOL		bTempFrameAlloc = FALSE;
    FONTTRANSTYPE	* pPFontTrans;
    BOOL		status = FALSE;
    WORD		oldAlign;
    WORD		temp;

    INTEGER FontHeight;
    INTEGER FontAscent;
    INTEGER FontIntLead;
    WORD    nPSX, nPSY;
    HANDLE  hdx = 0, hEFont = 0;
    short   nEsc=0;
#ifdef DBCS_VERT       // KenjiK : '90-09-06 for Vertical writing
    LOGFONTTYPE FAR *	lpLogFont;
    LPSTR		lpSrc;
    PHYSFONTTYPE FAR *	lpPFont;
    INTEGER		bVertical = 0;
    static CLIENTTEXTDATA clientDatasave;
#endif

    if (!Valid(hDC, OBJ_DC, OBJ_METAFILE)) return (FALSE);
    VNotify(hDC);

#if 0
    if (status = !nCount) goto EXIT;
#endif

    if (ISMETAFILE(hDC)) status = CheckMetaFile(METAEXTTEXTOUT);
    else {
	pDC = (DCTYPE * )LMHtoP(hDC);

#ifdef DBCS_VERT       // KenjiK : '90-08-27 for Vertical writing
	pPFontTrans = (FONTTRANSTYPE *)pDC->pPFontTrans;
#endif

#if 0				// We don't have automatic kerning yet.
	if(pDC->DCFlags2 & deFont) {
	    if((pDC->MapMode == MM_text) && !(lpDx)) {
		hdx = GlobalAlloc(GMEM_MOVEABLE, (DWORD)(nCount<<1));
		lpDx = (LPSHORT)GlobalLock(hdx);
		if(!GetEFontKerningPairs(pDC, lpString, nCount, lpDx)) {
		    GlobalUnlock(hdx);
		    GlobalFree(hdx);
		    lpDx=(LPSHORT)NULL;
		    hdx=(HANDLE)NULL;
		}
	    }
	}
#endif
	if ((pDC->DCFlags & FontDirty) && !GetPFont(hDC, NULL)) goto EXIT;

#ifdef DBCS_VERT       // KenjiK(MSKK) : '90-09-06
	/* Get logical font. */
	lpLogFont = ((LOGFONTTYPE FAR * )&(((ILFONTBLK * )LMHtoP(pDC->hLFont))
							->ilFontOverhead));

	/* if requested TATEGAKI requirement with GDI-Font,
	    we must simulate as if it is. */
	if ((*(lpLogFont->lfFaceName) == '@')		/* Vertical writing */
#ifdef JAPAN
	&& (lpLogFont->lfCharSet == SHIFTJIS_CHARSET)		/* SHIFTJIS */
#endif
	&& (!(pDC->DCFlags2 & (dfFont|deFont|SimVectFont))))	/* GDI Font */
	{
	    lpPFont = (PHYSFONTTYPE FAR * )pDC->lpPFont;
	    lpSrc   = ((BYTE FAR * )lpPFont) + lpPFont->dfFace;
	    if (!(pDC->DCFlags2 & dfFont))
		lpSrc -= sizeof(Font_Header_Type);

	/* See if logical font is a disk based vertical font.
	   Or if the physical font itself is a vertical font.
	*/
	    if (lpSrc[0] != '@')
	    {
	    /*	Modify Physical font Facename to reflect that it is
		a vertical font.
	    */
		for (i=0; lpSrc[i]; i++);
		for ( ; i >= 0; i--)
		    lpSrc[i+1] = lpSrc[i];
		lpSrc[0] = '@';
	    }
	    bVertical = 1;
	}

	clientData.nAngle = (pPFontTrans->ftEscapement / 900) % 4;
#endif	// DBCS_VERT

	TargetPDevice = (GDIINFO *)pDC->pPDeviceBlock;
	lpFont = (PHYSFONTTYPE FAR *) pDC->lpPFont;
	FontHeight = lpFont->dfPixHeight;
	FontAscent = lpFont->dfAscent;
	FontIntLead = lpFont->dfInternalLeading;
	clientData.options = wOptions;

//   Transform the origin and the optional blanking rect to device coordinates

	clientData.x	   = xPos;
	clientData.y	   = yPos;
	if (clientData.lprtOpaque = lpRect) {
	    clientData.rtOpaque = *lpRect;
	    clientData.lprtOpaque = &clientData.rtOpaque;
	}
	LPtoSP(hDC, (LPPOINT)&clientData.x, (lpRect) ? 3 : 1);

	if (lpRect) {	// make sure rectangle is properly ordered
	    if (clientData.rtOpaque.left > clientData.rtOpaque.right) {
		temp = clientData.rtOpaque.left;
		clientData.rtOpaque.left = clientData.rtOpaque.right;
		clientData.rtOpaque.right = temp;
	    }
	    if (clientData.rtOpaque.top > clientData.rtOpaque.bottom) {
		temp = clientData.rtOpaque.top;
		clientData.rtOpaque.top = clientData.rtOpaque.bottom;
		clientData.rtOpaque.bottom = temp;
	    }
	}

/* Now we have to take care of the delta vector if there is one
   If we need to transform then we need temporary space. Because
   lpDx points to a vector of character width we only have to
   this if we're not in text mode.
 
   A note on converting the delta vectors.  If the vectors are converted
   individually there will be an accumulated error that could potetially
   be very bad:
		sum(converted(values)) != converted(sum(values))

   SO, we need to compensate for this effect.  what happens is that we
   actually convert partial sums instead of just the vectors.  after
   this conversion, we un-sum the partial sum to arrive at converted 
   vectors that have "absorbed" the error.
*/

	clientData.lpdx = lpDx;
	if (lpDx && nCount && ((pDC->MapMode != MM_text)
				    || pDC->PostScaleX || pDC->PostScaleY)) {
	    if (clientData.lpdx=(LPSHORT)AllocFrame((nCount+1)*sizeof(POINT)))
	    {
		nPSX = pDC->PostScaleX;
		nPSY = pDC->PostScaleY;
		pDC->PostScaleX = 0; pDC->PostScaleY = 0;
		bTempFrameAlloc = TRUE;	    // remember we alloced this space
		((LPPOINT)clientData.lpdx)[0].xcoord =
		((LPPOINT)clientData.lpdx)[0].ycoord = 0;

		for(i = 1; i <= nCount; ++i) {	     // make the partial sums
		    ((LPPOINT)clientData.lpdx)[i].xcoord = lpDx[i-1] + 
		    		((LPPOINT)clientData.lpdx)[i-1].xcoord;
		    ((LPPOINT)clientData.lpdx)[i].ycoord = 0;
		}
		LPtoSP(hDC, (LPPOINT)clientData.lpdx, nCount+1);
		for (i = 1; i <= nCount; ++i)       // Compact array down to X
		    ((LPSHORT)clientData.lpdx)[i] = 	       // offsets only
			ABS(((LPPOINT)clientData.lpdx)[i].xcoord  - 
				((LPPOINT)clientData.lpdx)[0].xcoord);
		for (i = nCount; i > 1; --i)       // undo the partial summing
		    ((LPSHORT)clientData.lpdx)[i] -= 
				((LPSHORT)clientData.lpdx)[i-1];

		/* after this transformation, we need to be pointing to the
		   the beginning of the actual Dx info (NOT the tranformation
		   offset). */
		((LPSHORT)clientData.lpdx)++;
		pDC->PostScaleX = nPSX;
		pDC->PostScaleY = nPSY;
	    }
	    else goto EXIT;
	}

	/* Only dick around if something is bizzare
	   this outer condition is not really necessary.

	** note that all coordinates are now in device coordinates.
	** most of the alignment calculations, though, are in logical,
	** so we need to swap back and forth appropriately within the
	** alignment stuff.
	*/

	if (pDC->dcTextAlign) {
#ifdef DBCS_VERT
	    INTEGER xAdj0, yAdj0;
#endif
	    nEsc=((FONTTRANSTYPE *)(pDC->pPFontTrans))->ftEscapement;
	    if ((pDC->dcTextAlign) & TA_UPDATECP) {
		xPos = pDC->LCurPosX;
		yPos = pDC->LCurPosY;
	    }

	    if ((pDC->dcTextAlign) & TA_BASEORBOTALIGNED) {
		GetTextMetrics(hDC, (TEXTMETRIC FAR * ) & Metrics);
		if (pDC->dcTextAlign & TA_BASEALIGNED)
		    yAdj = Metrics.tmAscent;
		else yAdj = Metrics.tmHeight;
#ifdef DBCS_VERT
		// nothing
#else
		if ((pDC->WndExtY ^ pDC->VprtExtY) < 0 ) yAdj = -yAdj;
#endif
	    }
	    if (pDC->dcTextAlign & TA_RIGHTORCENTERALIGNED) {
#ifdef DBCS_VERT
		UNIONPOINT extent;

		extent.packed = ExtGetTextExtent(hDC, lpString, nCount, lpDx,
		    clientData.lpdx);

		xAdj = (clientData.nAngle & ANGLE_VERT) ? extent.point.y
							: extent.point.x;

		if ((pDC->dcTextAlign) & TA_CENTERALIGNED) {
		    xAdj /= 2;
		}
	    }

	    switch (clientData.nAngle){
	    case ANGLE_0:
		xAdj0 = xAdj;
		yAdj0 = yAdj;
		break;
	    case ANGLE_90:
		xAdj0 = yAdj;
		yAdj0 = -xAdj;
		break;
	    case ANGLE_180:
		xAdj0 = -xAdj;
		yAdj0 = -yAdj;
		break;
	    case ANGLE_270:
		xAdj0 = -yAdj;
		yAdj0 = xAdj;
		break;
	    }

	    if ((pDC->WndExtY ^ pDC->VprtExtY) < 0)
		yAdj0 = -yAdj0;
	    if ((pDC->WndExtX ^ pDC->VprtExtX) < 0)
		xAdj0 = -xAdj0;

	    xPos -= xAdj0;
	    yPos -= yAdj0;
#else	// DBCS_VERT
		// Get extend with dx array.  Convert back to logical
		xAdj = LWORD(ExtGetTextExtent(hDC, lpString, nCount, lpDx,
						clientData.lpdx));
		if (pDC->dcTextAlign & TA_CENTERALIGNED) xAdj = xAdj / 2;
		if ((pDC->WndExtX ^ pDC->VprtExtX) < 0 ) xAdj = -xAdj;
	    }
#endif	// DBCS_VERT
	    if((xAdj) || (yAdj)) {
		if((IsRotScalableFont(pDC) || pDC->DCFlags2 & SimVectFont) &&
		    (nEsc)) {
		    xPos = xPos - RCos(xAdj, nEsc) - RSin(MulDiv(yAdj,
			((PHYSFONTTYPE FAR *)(pDC->lpPFont))->dfHorizRes,
			((PHYSFONTTYPE FAR *)(pDC->lpPFont))->dfVertRes), nEsc);
		    yPos = yPos - RCos(yAdj, nEsc) + RSin(MulDiv(xAdj,
			((PHYSFONTTYPE FAR *)(pDC->lpPFont))->dfVertRes,
			((PHYSFONTTYPE FAR *)(pDC->lpPFont))->dfHorizRes), nEsc);
		}
		else {
		    xPos -= xAdj;
		    yPos -= yAdj;
		}
		// xPos or yPos has changed.  Convert to SP
		clientData.x = xPos;
		clientData.y = yPos;
		LPtoSP(hDC, (LPPOINT)&clientData.x, 1);
	    }
	}

	/* if we've got an opaquing rectangle or a delta vector */
	/* then we have to have to simulate the 2.0 stuff	*/
	/*       OR when we are doing vector fonts		*/
	/*							*/
	/* NOTE: coordinates used here all all in LP, not SP.	*/

	if ((lpDx || lpRect) && 
	 (!( ((GDIINFO * )pDC->pPDeviceBlock)->dpRaster & RC_GDI20_OUTPUT)
	  || (pDC->DCFlags2 & SimVectFont)))
	{
	    oldAlign = SetTextAlign(hDC, 0);
	    status = SimExtTextOut(hDC, xPos, yPos, wOptions,
				      lpRect, lpString, nCount, lpDx);
	    SetTextAlign(hDC, oldAlign);
	    goto EXIT;
	}

	/* 8/9/89
	** now that all ExtTextOut simulations are done for vector
	** fonts within SimExtTextOut, we know that if we get to this
	** point, we do NOT have a rectangle or a Dx array.
	** So we pass things down directly to vector font's textout.
	*/

	/* Do simulated vector fonts if we need to. */
	if (pDC->DCFlags2 & SimVectFont) {
	    status = (BOOL)VectTextOutput(hDC, xPos, yPos, lpString, 
	    				nCount, (LPINT) NULL, TRUE);
	    goto EXIT;
	}

	// Get the information we need out of the DC
	Simulations = (((FONTTRANSTYPE *)pDC->pPFontTrans)->ftAccelerator) ;

	// When the driver does not do rotation, GDI does rotated output 
	// via BitBlt. In this case it must do simulation for Underline 
	// and Strikeout etc., even if the driver says it can do them.
	// For non rotated cases or when the driver can do rotation, we 
	// will mask off those accelarator bits which the driver will take
	// care of.
	//
	// -amitc- 11/07/91.

#ifdef DBCS_WIFE       // 'Don't masking process' Dec.27,1990 AkiraK
	lpFont = (PHYSFONTTYPE FAR * ) pDC->lpPFont;
	if(!(lpFont->dfType & PF_EXTERNAL_FONT) &&
	    (((((FONTTRANSTYPE *)pDC->pPFontTrans)->ftEscapement) == 0 && 
	     (((FONTTRANSTYPE *)pDC->pPFontTrans)->ftOrientation) == 0) ||
	     ((((GDIINFO *)pDC->pPDeviceBlock)->dpText) & TC_CR_ANY)))
#else
	if (((((FONTTRANSTYPE *)pDC->pPFontTrans)->ftEscapement) == 0 && 
	    (((FONTTRANSTYPE *)pDC->pPFontTrans)->ftOrientation) == 0) ||
	    ((((GDIINFO *)pDC->pPDeviceBlock)->dpText) & TC_CR_ANY))
#endif
	{
	   Simulations &= ~(((GDIINFO *)pDC->pPDeviceBlock)->dpText);
	}
	
	// maintain output drawing bounds rectangles

	if (pDC->globalDCFlags & (LVBEnable|BoundsEnable)) {
	    if (lpRect) {
		if (wOptions & (ETO_OPAQUE|ETO_CLIPPED))
		    LVBUnion(pDC, clientData.rtOpaque.left,
				clientData.rtOpaque.top,
				clientData.rtOpaque.right,	
				clientData.rtOpaque.bottom);
		if (!(wOptions & ETO_CLIPPED)) goto LVBText;
	    }
	    else {
LVBText:	LVBUnion(pDC, (lpDx) ? 0 : clientData.x,
			clientData.y, 0, clientData.y + FontHeight);
	    }
	}
	clientData.lpString = lpString;
	clientData.Count = nCount;

#ifdef DBCS_VERT       // KenjiK : '90-09-06 for Vertical writing
	if((clientData.nAngle != 0 )
	&& ((((GDIINFO *)pDC->pPDeviceBlock)->dpText & TC_CR_ANY) == 0)
#ifdef DBCS_WIFE
	&& ( ( lpFont->dfType & PF_EXTERNAL_FONT ) == 0 ) 
#endif
	&& ((((PHYSFONTTYPE FAR *)pDC->lpPFont)->dfType&3) != PF_VECTOR_TYPE))
	{
		clientData.x	   = xPos;
		clientData.y	   = yPos;
		LPtoDP(hDC, (LPPOINT)&clientData.x, 1);
		status = TextRotation(hDC,(LPCLIENTTEXTDATA)&clientData);
		goto JustifyDDA;
	}

	// this line was moved here
	// because the save data must keep any time. AkiraK
	clientDatasave = clientData;
#endif	// DBCS_VERT

	if ((!(Simulations & (TC_EA_DOUBLE | TC_IA_ABLE | TC_UA_ABLE | TC_SO_ABLE))) ||
		((pDC->DCFlags2) & DRAFTFLAG)) {
	    pRaoClip = LMHtoBP(pDC->hRaoClip);
	    pPFontTrans = (FONTTRANSTYPE *)pDC->pPFontTrans;

	    // Check if the region is not a simple rectangle

	    if (pRaoClip->rgnSize != sizeof(RGN)) {
		if (pPFontTrans->ftEscapement  == 0 &&
		    pPFontTrans->ftOrientation == 0) {
		    if (!lpRect) {			// simple text extent
		        rgnState.rgsInterRect.left = clientData.x;
		        rgnState.rgsInterRect.top  = clientData.y;
		        rgnState.rgsInterRect.right = pRaoClip->rgnBBox.right;
		        rgnState.rgsInterRect.bottom = clientData.y + 
							FontHeight;
		    }
		    else if (wOptions & ETO_CLIPPED)
		    	/* clipped text output.  easy bounding box */
		        rgnState.rgsInterRect = clientData.rtOpaque;
		    else {		// need to look at lpRect for bounds
		        rgnState.rgsInterRect.left = MIN(clientData.x, 
						clientData.rtOpaque.left);
		        rgnState.rgsInterRect.top  = MIN(clientData.y, 
						clientData.rtOpaque.top);
		        rgnState.rgsInterRect.right = pRaoClip->rgnBBox.right;
		        rgnState.rgsInterRect.bottom
					= MAX(clientData.rtOpaque.bottom,
		    			      clientData.y + FontHeight);
		    }
		}
		else				// possible rotation
		    rgnState.rgsInterRect = pRaoClip->rgnBBox;

		rgnState.rgsFlags = DOINTERSECTION;
		TextWalk(hDC, pDC, (RGNSTATE FAR *)&rgnState, (LPCLIENTTEXTDATA)&clientData);
	    }
	    else TextOutput(hDC, (DCTYPE *)pDC, (BPRECT) &pRaoClip->rgnBBox,
				(LPCLIENTTEXTDATA)&clientData);
	}
	else		       // We need to simulate
#ifdef DBCS_VERT
	    bTextOutputStatus = TextSimulations(hDC, Simulations,
				(LPCLIENTTEXTDATA) & clientData,
				FontHeight, FontAscent, FontIntLead);
#else
	    TextSimulations(hDC, Simulations, (LPCLIENTTEXTDATA) & clientData,
    				FontHeight, FontAscent, FontIntLead);
#endif

#ifdef DBCS_VERT       // KenjiK(MSKK) : '90-09-06
	/* delete unnecessary bitmaps(for ROTATION) */
	FreeTempTextRotBitmaps();

	/* If string output fails,we must simulate it !! */
	if(!bTextOutputStatus)
	{
	    clientData = clientDatasave;
	    clientData.x = xPos;
	    clientData.y = yPos;

	    if (clientData.lprtOpaque = lpRect) {
		clientData.rtOpaque = *lpRect;
		clientData.lprtOpaque = &clientData.rtOpaque;
	    }

	    LPtoDP(hDC, (LPPOINT)&clientData.x, (lpRect) ? 3 : 1);

	    /* make sure rectangle is properly ordered */
	    if (lpRect) {
		if (clientData.rtOpaque.left 
				    > clientData.rtOpaque.right) {
		    temp = clientData.rtOpaque.left;
		    clientData.rtOpaque.left 
				    = clientData.rtOpaque.right;
		    clientData.rtOpaque.right = temp;
		}
		if (clientData.rtOpaque.top 
				    > clientData.rtOpaque.bottom) {
		    temp = clientData.rtOpaque.top;
		    clientData.rtOpaque.top 
				    = clientData.rtOpaque.bottom;
		    clientData.rtOpaque.bottom = temp;
		}
	    }

	    status = TextRotation(hDC, (LPCLIENTTEXTDATA)&clientData );
	}
JustifyDDA:
#endif	// DBCS_VERT

	// Run the justification DDA if we need to
	if (pDC->phDrwMode.TBreakExtra && nCount) {
	    clientData.Count = -nCount;
	    clientData.options = 0;
	    TextOutput (hDC, (DCTYPE *)pDC, (LPRECT)0,
			(LPCLIENTTEXTDATA)&clientData);
	}

EXIT:
#ifdef DBCS_VERT       // KenjiK(MSKK) : '90-09-06
	if(bVertical) {
	    // Remove '@'
	    for (i=0; lpSrc[i]=lpSrc[i+1] ; i++)
		;
	}
#endif
	if ((pDC->dcTextAlign) & TA_UPDATECP) {

	    if (!xAdj) { // Get extend with dx array.  Convert back to logical
#ifdef DBCS_VERT
		/* calculate extent size */
		UNIONPOINT extent;

		extent.packed = LWORD(ExtGetTextExtent(hDC, lpString, nCount,
							lpDx, clientData.lpdx));
		switch( clientData.nAngle ){
		case 0 :
		case 1800 :
		default :
		    xAdj = extent.point.x;
		    break;
		case 900 :
		case 2700 :
		    xAdj = extent.point.y;
		    break;
		}
#else
		xAdj = LWORD(ExtGetTextExtent(hDC, lpString, nCount, lpDx,
							clientData.lpdx));
#endif	// DBCS_VERT
	    }
	    if (pDC->dcTextAlign & TA_CENTERALIGNED) xAdj = 0;
	    else if (pDC->dcTextAlign & TA_RIGHTORCENTERALIGNED) xAdj = -xAdj;
	    if((IsRotScalableFont(pDC) || pDC->DCFlags2 & SimVectFont) &&
		(nEsc)) {
		    pDC->LCurPosX += RCos(xAdj, nEsc);
		    pDC->LCurPosY -= RSin(MulDiv(xAdj,
			((PHYSFONTTYPE FAR *)(pDC->lpPFont))->dfVertRes,
			((PHYSFONTTYPE FAR *)(pDC->lpPFont))->dfHorizRes), nEsc);
	    }
	    else {
#ifdef DBCS_VERT
		switch( clientData.nAngle ){
		case 0 :
		default :
		    if ((pDC->WndExtX ^ pDC->VprtExtX) < 0 ) {
			    xAdj = -xAdj;
		    }
		    pDC->LCurPosX += xAdj;
		    break;
		case 900 :
		    if ((pDC->WndExtY ^ pDC->VprtExtY) < 0 ) {
			    xAdj = -xAdj;
		    }
		    pDC->LCurPosY -= xAdj;
		    break;
		case 1800 :
		    if ((pDC->WndExtX ^ pDC->VprtExtX) < 0 ) {
			    xAdj = -xAdj;
		    }
		    pDC->LCurPosX -= xAdj;
		    break;
		case 2700 :
		    if ((pDC->WndExtY ^ pDC->VprtExtY) < 0 ) {
			    xAdj = -xAdj;
		    }
		    pDC->LCurPosY += xAdj;
		    break;
		}
#else
		pDC->LCurPosX += xAdj;
#endif	// DBCS_VERT
	    }
	}

	// If we allocated temp space for transforming DX array, free it
	if (bTempFrameAlloc)
	    FreeFrame((nCount+1)* sizeof(POINT));
#ifdef DBCS_VERT
	/* nothing */
#else
	status = TRUE;
#endif
    }
#if 0
    if (hdx) {
	GlobalUnlock(hdx);
	GlobalFree(hdx);
    }
#endif
    return status;
}

BOOL IsRotScalableFont(REGISTER DCTYPE *pDC)
{					// Checks if current font is rotated
    if(((pDC->DCFlags2 & dfFont) &&	// scalable font
	((((PHYSFONTTYPE FAR *)(pDC->lpPFont))->dfType & 3)==3) &&
	(((EREALIZEDFONT FAR *)(pDC->lpPFont))->erFlags & 0x10) ) ||
	(pDC->DCFlags2 & deFont))
	return(TRUE);
    return(FALSE);
}


/**************************Public*Routine*******************************\
*
* BOOL FAR PASCAL TextOut (HDC hDC, INTEGER xPos, INTEGER yPos,
*			   LPSTR lpString, INTEGER nCount)
*
* SDK function to write the character string lpString of length nCount on
* the specified display using the selected font at the starting position
* (xPos, yPos)
*
* Returns: TRUE if string was drawn; else FALSE
*
* Effects: ?
*
* Warnings: ?
*
* History:
*     10-Oct-1986 12:00:00  -by-    Rao Remala	[raor]
* Edited
*     21-Sep-1986 12:00:00  -by-    Ron Gery	[rong]
* Edited
*     11-Feb-1986 12:00:00  -by-    Marlin Eller
* Edited
*     04-Jan-1985 12:00:00  -by-    Scott McGregor
* Edited
*	 1984 12:00:00	-by-	Ed Mills
* Edited
*	 1983 12:00:00	-by-	Paul Klingler	[paulk]
* Creation
*
\***********************************************************************/

BOOL API ITextOut(HDC hDC, INTEGER xPos, INTEGER yPos, LPSTR lpString,
		  INTEGER nCount)
{
    if (ISMETAFILE(hDC)) return CheckMetaFile(METATEXTOUT);

    return ExtTextOut(hDC, xPos, yPos, 0, (LPRECT)0, lpString, nCount,
		(LPSHORT)0);
}


/**************************Public*Routine*******************************\
*
* VOID FAR PASCAL TextWalk(HDC hDC, REGISTER DCTYPE  *pDC,
*			RGNSTATE FAR *lpState, LPCLIENTTEXTDATA lpClientData)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*     July 30, 1991    -by-    Murray Sargent III [v-murrs]
* Redirected region references to a based segment and added comments...
*     10-Oct-1986      -by-    Rao Remala	[raor]
* Edited
*     21-Sep-1986      -by-    Ron Gery	[rong]
* Edited
*     11-Feb-1986      -by-    Marlin Eller
* Edited
*     04-Jan-1985      -by-    Scott McGregor
* Edited
*	 1984          -by-	Ed Mills
* Edited
*	 1983 12:00:00	-by-	Paul Klingler	 [paulk]
* Creation
*
\***********************************************************************/

VOID FAR PASCAL TextWalk(HDC hDC, REGISTER DCTYPE *pDC,
			RGNSTATE FAR *lpState, LPCLIENTTEXTDATA lpClientData)
{
    BPRGN   pRaoClip;
    BOOL    bDoneTextwalk = FALSE;

    if ( ((GDIINFO *)pDC->pPDeviceBlock)->dpClip & CP_REGION) {
	pRaoClip = LMHtoBP(pDC->hRaoClip);	// output with region clipping
	TextOutput(hDC, (DCTYPE *)pDC, (BPRECT)pRaoClip, lpClientData);
    }
    else {
	if ( ((GDIINFO *)pDC->pPDeviceBlock)->dpTechnology == DT_PLOTTER) {
			// if there is no need for clipping, don't clip
	    if (bDoneTextwalk = (ClipTest(pDC, lpState->rgsInterRect.left,
	    				lpState->rgsInterRect.top,
	    				lpState->rgsInterRect.right,
	    				lpState->rgsInterRect.bottom))
				    & NOCLIPFLAG)
		TextOutput(hDC, (DCTYPE * )pDC, (LPRECT) NULL, lpClientData);
	}
	if (!bDoneTextwalk) {
	    lpState->rgsHRgn = pDC->hRaoClip;
	    lpState->rgsFlags += WALKDOWN + WALKRIGHT + STARTWALK;
	    while (RgnWalk((PRGNSTATE)((DWORD)lpState&0xffff)))
		TextOutput(hDC, (DCTYPE *)pDC, (LPRECT) &(lpState->rgsRetRect),
							lpClientData);
	}
    }
}


/**************************Public*Routine*******************************\
*
* DWORD FAR TextOutput(HDC hDC, DCTYPE *pDC, LPRECT lpRect,
*				LPCLIENTTEXTDATA lpClientData)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*     10-Oct-1986 12:00:00  -by-    Rao Remala	[raor]
* Edited
*     21-Sep-1986 12:00:00  -by-    Ron Gery	[rong]
* Edited
*     11-Feb-1986 12:00:00  -by-    Marlin Eller
* Edited
*     04-Jan-1985 12:00:00  -by-    Scott McGregor
* Edited
*	 1984 12:00:00	-by-	Ed Mills
* Edited
*	 1983 12:00:00	-by-	Paul Klingler	 [paulk]
* Creation
\***********************************************************************/

DWORD FAR TextOutput(HDC hDC, REGISTER DCTYPE *pDC, LPRECT lpRect,
		     LPCLIENTTEXTDATA lpClientData)
{
    PHYSFONTTYPE FAR *lpFont;
#ifdef DBCS_VERT
    bTextOutputStatus = TRUE;
#endif

    if (pDC->DCFlags2 & deFont) {
	if (lpClientData->Count > 0)
	    return EngineExtTextOutI(hDC,pDC->lpPDevice,pDC,lpClientData->x,
		lpClientData->y,lpRect,
		lpClientData->lpString,lpClientData->Count,
		(DRAWMODE FAR *)(&pDC->phDrwMode),(LPSTR)pDC->pPFontTrans,
		lpClientData->lpdx,
		(LPRECT)lpClientData->lprtOpaque,lpClientData->options);

	if (lpClientData->Count)	// neg count--want basic extent
	    return EngineGetBasicExtentFar(pDC,
		lpClientData->lpString, lpClientData->lpdx,
		-(lpClientData->Count));

        lpFont = LockBits((PHYSFONTTYPE FAR *)pDC->lpPFont,
		lpClientData->lpString, lpClientData->Count);
    }
    else if((!(((GDIINFO * )pDC->pPDeviceBlock)->dpText & TC_CR_ANY)) &&
	(pDC->DCFlags2 & dfFont) &&	// check if rotated TT font
	((((PHYSFONTTYPE FAR *)(pDC->lpPFont))->dfType & 3)==3) &&
	(((PHYSFONTTYPE FAR *)(pDC->lpPFont))->dfMaps[0] & 0x10) &&
	(lpClientData->Count > 0))
	    return(RotateExtTextOutI(hDC,pDC->lpPDevice,pDC,lpClientData->x,
		lpClientData->y,lpRect,
		lpClientData->lpString,lpClientData->Count,
		(DRAWMODE FAR *)(&pDC->phDrwMode),(LPSTR)pDC->pPFontTrans,
		lpClientData->lpdx,
		(LPRECT)lpClientData->lprtOpaque,lpClientData->options));

    else lpFont = (PHYSFONTTYPE FAR *)pDC->lpPFont;

//  if ((pDC->DCFlags2 & dfFont) && (!(wRasterizerEnabled & NO_DC)))
//	hCurrentDC = hDC;
    if (((GDIINFO *)pDC->pPDeviceBlock)->dpRaster & RC_GDI20_OUTPUT)
#ifdef DBCS_VERT
	bTextOutputStatus = ((*(pDC->pLDevice->OEMExtTextOut))(pDC->lpPDevice,
	    lpClientData->x,
	    lpClientData->y,
	    lpRect,
	    lpClientData->lpString,
	    lpClientData->Count,
	    lpFont,
	    &pDC->phDrwMode,
	    pDC->pPFontTrans,
	    lpClientData->lpdx,
	    lpClientData->lprtOpaque,
	    lpClientData->options) != 0x80000000L);
#else	// DBCS_VERT
	(*(pDC->pLDevice->OEMExtTextOut))(pDC->lpPDevice,
	    lpClientData->x,
	    lpClientData->y,
	    lpRect,
	    lpClientData->lpString,
	    lpClientData->Count,
	    lpFont,
	    &pDC->phDrwMode,
	    pDC->pPFontTrans,
	    lpClientData->lpdx,
	    lpClientData->lprtOpaque,
	    lpClientData->options);
#endif	// DBCS_VERT
    else
	(*(pDC->pLDevice->OEMStrblt))(pDC->lpPDevice,
	    lpClientData->x,
	    lpClientData->y,
	    lpRect,
	    lpClientData->lpString,
	    lpClientData->Count,
	    lpFont,
	    &pDC->phDrwMode,
	    pDC->pPFontTrans);

    if ((pDC->DCFlags2 & deFont) && (lpClientData->Count == 0))
	UnlockBits((PHYSFONTTYPE FAR *)pDC->lpPFont);

//  hCurrentDC = 0;

    return 0L;	// No caller looks at return value as of August 16, 1991 !!!
}


#pragma alloc_text (_GDI_SC_T2, DrawGlyph)

WORD NEAR PASCAL DrawGlyph(sc_BitMapData *pBmpData, DCTYPE *pDC,
			   int nX, int nY, GLYPHMETRICS far *lpMetrics,
			   int *pTemp, LPRECT lpClip)
{
  int nAscent, nYChanges;
  int iLoop, nStop=pBmpData->high, i, j, k, nOn, nOff;
  FHPINT16 nBase=pBmpData->yBase;
  HPINT16  nCurrent, xOn, xOff;

  nAscent = ((PHYSFONTTYPE FAR *)(pDC->lpPFont))->dfAscent + nY -
	    lpMetrics->gmGlyphOriginY + lpMetrics->gmBlackBoxY - 1;
  if((nAscent < lpClip->top) || (nAscent - nStop > lpClip->bottom))
    return(0);				// trivial rejection in Y
  nYChanges = pBmpData->nYchanges;
  for(iLoop=0; iLoop<nStop; iLoop++) {
    k=2;
    nCurrent = nBase[iLoop];
    pTemp[0] = i = nCurrent[0]; 	// get # of transition pairs
    if((i) && (i<nYChanges)) {		// simple sanity check
      pTemp[1] = nAscent-iLoop; 	// set current Y coordinate
      if((pTemp[1] >= lpClip->top) && (pTemp[1] < lpClip->bottom)) {
	xOn	 = nCurrent + 1;	// ptr to ON transitions
	xOff	 = nCurrent + (nYChanges+1-i);
	for(j=0; j<i; j++) {
	  nOn  = xOn[j] + nX;
	  nOff = xOff[j] + nX;
	  if((nOn >= lpClip->right) || (nOff <= lpClip->left))
	    continue;			// go to bottom of this loop
	  if(nOn >= lpClip->left)	// already verifed (nOn < lpClip->right)
	    pTemp[k++] = nOn;		// valid starting point
	  else				// nOn < left && nOff >= left
	    pTemp[k++] = lpClip->left;

	  if(nOff <= lpClip->right)	// already verified nOff > left
	    pTemp[k++] = nOff;		// valid end point
	  else				// end point is out of bounds
	    pTemp[k++] = lpClip->right;
	}
	if(k > 2)		       // only output something if !zero points
	  (*pDC->pLDevice->OEMOutput)(pDC->lpPDevice, OS_SCANLINES, k>>1,
				      (LPPOINT)pTemp, pDC->pPPen, pDC->pPBrush,
				      &pDC->phDrwMode, NULL);
      }
    }
  }
  return(0);
}
