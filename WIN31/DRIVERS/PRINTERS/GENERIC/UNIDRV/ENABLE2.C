//----------------------------------------------------------------------------//
// Filename:	Enable2.c						      //
//									      //
// Segment:	ENABLE							      //
//									      //
// Enable() produces the GDIINFO structure and DEVICE structure.	      //
//									      //
// GDI interface routines in this segment are:				      //
//									      //
// Enable()	   Exported to Mini Drivers @5				      //
// Disable()	   Exported to Mini Drivers @4				      //
//									      //
// Shared subroutines defined in this segment are:			      //
//									      //
// LoadData()								      //
// GetTableInfo()							      //
//									      //
// Local subroutines defined in this segment are:			      //
//									      //
// FontInfoToTextMetric()
// swap()								      //
// hypoteneous()
// GetPaperFormat()							      //
//									      //
// In addition this segment makes references to:			      //
//									      //
// History:								      //
// 11/19/90:	Created, moved routines from Enable.c
//		Added DIB support	LinS.
//----------------------------------------------------------------------------//

#include "generic.h"


//---------------------------------------------------------------------------//
//  Function:	LoadData						     //
//									     //
//  Action:	LoadData will load one resource from the Mini Driver,	     //
//		according to resource type specified.			     //
//		Allocates memory needed to load in table		     //
//		return memory handle of the resource loaded -- see history   //
//									     //
//  History:	4/27/90  - Lin Shaw					     //
//		Does not allocate Memory any more, simply return the resource//
//		handle.  i.e. Resource is Read-only.			     //
//		Returns the resource handle				     //
//---------------------------------------------------------------------------//

HANDLE	FAR  PASCAL LoadData(hMd, ResIndex, ResType)
HANDLE	hMd;
short	ResIndex;
short	ResType;
{
    HANDLE  hResInfo;

    hResInfo = FindResource(hMd, MAKEINTRESOURCE(ResIndex),
				 MAKEINTRESOURCE(ResType));
    return LoadResource(hMd, hResInfo);
}

//----------------------------------------------------------------------------//
//  Function:	GetTableInfo						      //
//									      //
//  Action:	GetTableInfo returns a pointer to the structure requested.    //
//									      //
//  Parameters: 							      //
//	    LPDH  lpdh:  pointer to the beginning of the resource table.   //
//	    short sResType: resource type: [HE_MODELDATA .. HE_DOWNLOADINFO]  //
//	    LPDM  lpdm:     structure's index, either direct (i.e. itself) or //
//			    indirect (i.e. lpdm->dx.rgindex[sResType]).       //
//----------------------------------------------------------------------------//

LPSTR NEAR PASCAL GetTableInfo(lpdh, sResType, lpdm)
register    LPDH lpdh;
short	    sResType;
LPDM	    lpdm;
{
    register short index;
    register short sCount;

    //	if the high word of lpdm is null, then lpdm is the index itself.
    index = HIWORD(lpdm) ? lpdm->dx.rgindex[sResType]: LOWORD(lpdm);

    // check if the resource is available to this model. If not, return NULL.
    if ((sCount = lpdh->rghe[sResType].sCount) == 0 || index < 0 ||
	index >= sCount)
	return (LPSTR) NULL;

    return (LPSTR) lpdh
	    + lpdh->rghe[sResType].sOffset
	    + lpdh->rghe[sResType].sLength * index;
}

//-------------------------*FarGetTableInfo*-------------------------------
// Action: same as GetTableInfo(), except being called from other code
// segments.
//---------------------------------------------------------------------------

LPSTR FAR FarGetTableInfo(lpdh, sResType, lpdm)
LPDH	lpdh;
short	sResType;
LPDM	lpdm;
{
    return GetTableInfo(lpdh, sResType, lpdm);
}


//----------------------------------------------------------------------------//
// Function:	FontInfoToTextMetric					      //
//									      //
// Action:	Builds a TextMetric structure from FontInfo.		      //
//		Scales to device text units according to xdpi, ydpi		   //
//----------------------------------------------------------------------------//

void FAR PASCAL FontInfoToTextMetric(lpTm, lpFont, xdpi, ydpi)
register LPTEXTMETRIC	lpTm;
register LPFONTINFO	lpFont;
short			xdpi, ydpi;
{
    lpTm->tmHeight	    = MulDiv(lpFont->dfPixHeight, ydpi, lpFont->dfVertRes);
    lpTm->tmAscent	    = MulDiv(lpFont->dfAscent, ydpi, lpFont->dfVertRes);
    lpTm->tmDescent	    = lpTm->tmHeight - lpTm->tmAscent;
    lpTm->tmExternalLeading = MulDiv(lpFont->dfExternalLeading, ydpi, lpFont->dfVertRes);
    lpTm->tmInternalLeading = MulDiv(lpFont->dfInternalLeading, ydpi, lpFont->dfVertRes);
    lpTm->tmAveCharWidth    = MulDiv(lpFont->dfAvgWidth, xdpi, lpFont->dfHorizRes);
    lpTm->tmMaxCharWidth    = MulDiv(lpFont->dfMaxWidth, xdpi, lpFont->dfHorizRes);
    lpTm->tmWeight	    = lpFont->dfWeight;
    lpTm->tmItalic	    = (lpFont->dfItalic ? 1: 0);
    lpTm->tmUnderlined	    = (lpFont->dfUnderline ? 1: 0);
    lpTm->tmStruckOut	    = (lpFont->dfStrikeOut ? 1: 0);
    lpTm->tmFirstChar	    = lpFont->dfFirstChar;
    lpTm->tmLastChar	    = lpFont->dfLastChar;
    lpTm->tmDefaultChar     = lpFont->dfDefaultChar;
    lpTm->tmBreakChar	    = lpFont->dfBreakChar;
    lpTm->tmPitchAndFamily  = lpFont->dfPitchAndFamily;
    lpTm->tmCharSet	    = lpFont->dfCharSet;
    lpTm->tmOverhang	    = 0;
    lpTm->tmDigitizedAspectX= xdpi;
    lpTm->tmDigitizedAspectY= ydpi;
}


//----------------------------------------------------------------------------//
// Fucntion:	Swap							      //
//									      //
// Action:	Swaps the contents pointed to by lp1 and lp2 (shorts)	      //
//----------------------------------------------------------------------------//

VOID NEAR PASCAL swap(lp1, lp2)
LPSHORT   lp1;
LPSHORT   lp2;
{
    register short tmp;

    tmp = *lp1;
    *lp1 = *lp2;
    *lp2 = tmp;
}


//----------------------------------------------------------------------------//
// Function:Hypoteneous 						      //
//									      //
// Action:  finds the hypoteneous of a right triangle with legs equal to x    //
//	    and y.  Assumes x, y, hypo are integers.			      //
//	    use sq(x) + sq(y) = sq(hypo);				      //
//	    start with MAX(x, y),					      //
//	    use sq(x + 1) = sq(x) + 2x + 1 to incrementally get to the	      //
//	    target hypotenouse. 					      //
//									      //
// Return:  returns the hypotenous of the right triangle with x, y as the legs//.
//----------------------------------------------------------------------------//-

short NEAR PASCAL hypoteneous(x, y)
short x, y;
{
	register short hypo;
	long delta, target;

	hypo = max(x, y);
	target = min(x, y);
	target = target * target;

	for (delta = 0; delta < target; hypo++)
	    delta += hypo << 1 + 1;

	return hypo;
}


//------------------------------- *SupportTIFF*------------------------------
// Action: return TRUE if the printer supports TIFF compression.
//
//---------------------------------------------------------------------------

BOOL NEAR PASCAL SupportTIFF(lpdv, lpdh, lpdm)
LPDV lpdv;
LPDH lpdh;
LPDM lpdm;
{
    LPMODELDATA lpModelData;
    LPCOMPRESSMODE  lpCompressMode;
    short	oi;
    LPINT	lpIndex;

#if 0
    // does not support TIFF if there isn't sufficient memory for
    // one whole page of graphics data. Note: 1KB = 2^10 bytes = 2^13 bits
    if (lpdm->dx.dmMemory > 0 &&  lpdm->dx.dmMemory <
	     (lpdv->pfPaper.ptRes.  * lpdv->pfPaper.ptRes.y *
	      lpdv->bmHdr.bmBitsPixel * lpdv->bmHdr.bmPlanes) >> 13)
	return FALSE;
#endif

    // This is gross! Disable TIFF compression in 300dpi if the amount
    // of memory available is no more than 512KB and this is a page
    // printer (which buffers a whole page and then print).
    // This is really aimed at disabling TIFF on LaserJet IIP when only
    // 512KB memory are available.
    if ((lpdh->ptMaster.x / lpdv->Resolution.ptTextScale.x == 300) &&
	lpdm->dx.dmMemory <= 512 && !(lpdv->fMDGeneral & MD_SERIAL))
	return FALSE;

    lpModelData = (LPMODELDATA) GetTableInfo(lpdh, HE_MODELDATA, lpdm);
    oi = lpModelData->rgoi[MD_OI_COMPRESSION];

    lpIndex = (LPINT) ((LPSTR)lpdh + lpdh->loHeap + oi);
    for ( ; *lpIndex != 0; lpIndex++)
	{
	lpCompressMode = (LPCOMPRESSMODE) GetTableInfo(lpdh,
			 HE_COMPRESSION, (LPDM)(LONG)((*lpIndex)-1));
	if (lpCompressMode->iMode == CMP_ID_TIFF40)
	    {
	    lpdm->dx.rgindex[HE_COMPRESSION] = *lpIndex - 1;
	    return (TRUE);
	    }
	}
    return (FALSE);
}
//-----------------------------------------------------------------------------
//  The value of fInit determines whether there is TT on the system
//-----------------------------------------------------------------------------

#define TTNO	    0
#define TTYES	    1
#define TTDONTKNOW  2

short FAR PASCAL InitTTFunc()
{
    static short fInit = TTDONTKNOW;

    // there is no TRUETYPE on the system
    if (fInit == TTDONTKNOW)
	{
	if (IsVer31())
	    {
	    HANDLE hGDI;
	    RASTERIZER_STATUS rs;
	    LPFNGETRASTERIZERCAPS lpfnGetRasterizerCaps;

	    // shouldn't fail
	    hGDI = GetModuleHandle(rgchGDI);

	    lpfnGetRasterizerCaps = (LPFNGETRASTERIZERCAPS)GetProcAddress(hGDI, (LPSTR)(DWORD)313);
	    (*lpfnGetRasterizerCaps)(&rs, sizeof(rs));

	    // This causes painful rips in debug mode
	    // GetRasterizerCaps(&rs, sizeof(rs));

	    if (rs.wFlags & TT_AVAILABLE)
		{

		lpEngEnumerateFont = (LPENGINEENUMERATEFONT )GetProcAddress(hGDI, (LPSTR)(DWORD)300);
		lpEngDeleteFont    = (LPENGINEDELETEFONT    )GetProcAddress(hGDI, (LPSTR)(DWORD)301);
		lpEngRealizeFont   = (LPENGINEREALIZEFONT   )GetProcAddress(hGDI, (LPSTR)(DWORD)302);
		lpEngGetCharWidth  = (LPENGINEGETCHARWIDTH  )GetProcAddress(hGDI, (LPSTR)(DWORD)303);
		lpEngSetFontContext= (LPENGINESETFONTCONTEXT)GetProcAddress(hGDI, (LPSTR)(DWORD)304);
		lpEngGetGlyphBmp   = (LPENGINEGETGLYPHBMP   )GetProcAddress(hGDI, (LPSTR)(DWORD)305);
		lpEngExtTextOut    = (LPENGINEEXTTEXTOUT    )GetProcAddress(hGDI, (LPSTR)(DWORD)314);
		fInit = TTYES;
		}
	    }

	if (fInit != TTYES)
	    fInit = TTNO;
	}

    return fInit;
}

//----------------------------------------------------------------------------//
// Function:	GetPaperFormat						      //
//									      //
// Action:	Fill PAPERFORMAT structure with the physical page size,       //
//		printable page size, translate from master units to device    //
//		units.
//----------------------------------------------------------------------------//

VOID   FAR  PASCAL GetPaperFormat(lppf, lpdm, lpdh)
LPPF	lppf;	    // Paper format structure
LPDM	lpdm;
LPDH	lpdh;
{
    register short  xscale, yscale;
    LPPAPERSIZE     lpSize;
    LPRESOLUTION    lpRes;
    LPMODELDATA     lpModelData;
    RECT	    rcMargins;

    lpSize = (LPPAPERSIZE) GetTableInfo(lpdh, HE_PAPERSIZE, lpdm);
    lpRes = (LPRESOLUTION) GetTableInfo(lpdh, HE_RESOLUTION, lpdm);
    lpModelData = (LPMODELDATA) GetTableInfo(lpdh, HE_MODELDATA, lpdm);

    if (!lpSize)
	{
	DBMSG("Unidrv:GlEnable: bad mini-driver data (no PAPERSIZE)!");
	SetWordValue((LPWORD)lppf, 0x0, sizeof(PAPERFORMAT));
	return;
	}
    // get physical paper size
    //
    if (lpSize->sPaperSizeID == DMPAPER_USER)
	{
	lppf->ptPhys.x = MetricToMaster(lpdm->dm.dmPaperWidth, lpdh->ptMaster.x);
	lppf->ptPhys.y = MetricToMaster(lpdm->dm.dmPaperLength, lpdh->ptMaster.y);
	}
    else
	{
	lppf->ptPhys.x = lpSize->ptSize.x;
	lppf->ptPhys.y = lpSize->ptSize.y;
	}

    GetMinPaperMargins(lpdh, lpdm, (LPRECT)&rcMargins);
    lppf->ptRes.x = lppf->ptPhys.x - rcMargins.left - rcMargins.right;
    lppf->ptRes.y = lppf->ptPhys.y - rcMargins.top - rcMargins.bottom;

    // translate to TEXT resolution units.
    xscale = lpRes->ptTextScale.x;
    yscale = lpRes->ptTextScale.y;

    lppf->ptPhys.x /=  xscale;
    lppf->ptPhys.y /=  yscale;
    lppf->ptRes.x /= xscale;
    lppf->ptRes.y /= yscale;
    lppf->ptMargin.x = rcMargins.left / xscale;
    lppf->ptMargin.y = rcMargins.top / yscale;

    // check if need to exchange the X/Y dimensions of the paper.
    if (lpSize->fGeneral & PS_ROTATE)
	{
	swap((LPSHORT)&lppf->ptPhys.x, (LPSHORT)&lppf->ptPhys.y);
	swap((LPSHORT)&lppf->ptRes.x, (LPSHORT)&lppf->ptRes.y);
	}

    // check if need to rotate to suit the paper orientation.
    if (lpdm->dm.dmOrientation == DMORIENT_LANDSCAPE)
	{
	swap((LPSHORT)&lppf->ptPhys.x, (LPSHORT)&lppf->ptPhys.y);
	swap((LPSHORT)&lppf->ptRes.x, (LPSHORT)&lppf->ptRes.y);

	// rotate the margins too.
	if (lpModelData->fGeneral & MD_LANDSCAPE_RT90)
	    {
	    lppf->ptMargin.y = lppf->ptMargin.x;
	    lppf->ptMargin.x = rcMargins.bottom / yscale;
	    }
	else
	    {
	    lppf->ptMargin.x = lppf->ptMargin.y;
	    lppf->ptMargin.y = rcMargins.right / xscale;
	    }
	}

    // set the offset of the printable origin relative to cursor (0,0)
    // (in MASTER units)
    if (!(lpModelData->fGeneral & MD_USE_CURSOR_ORIG))
	{
	lppf->ptPrintOrig.x =
	lppf->ptPrintOrig.y = 0;
	return;
	}

#if 0
    if ((lpdm->dm.dmOrientation == DMORIENT_LANDSCAPE) &&
	(lpModelData->fGeneral & MD_LANDSCAPE_RT90))
	{
	// old HP LaserJet type landscape rotation
	lppf->ptPrintOrig.x = rcMargins.bottom - lpSize->ptLCursorOrig.x;
	lppf->ptPrintOrig.y = rcMargins.left - lpSize->ptLCursorOrig.y;
	}
    else    // either portrait or dot-matrix type landscape rotation
	{
	lppf->ptPrintOrig.x = rcMargins.left - lpSize->ptCursorOrig.x;
	lppf->ptPrintOrig.y = rcMargins.top - lpSize->ptCursorOrig.y;
	}
#else
    if (lpdm->dm.dmOrientation == DMORIENT_LANDSCAPE)
	{
	// 3 cases:
	//  (1) the coordinate system doesn't change but the graphics should
	//	be rotated 270 degrees (e.x. dot-matrix printers)
	//  (2) both the coordinate system and the graphics should be
	//	rotated 90 degrees counter-clockwise (e.x. LaserJet printers)
	//  (3) rotate 270 AND the printer can rotate landscape graphics itself.
	//
	if (lpModelData->fGeneral & (MD_LANDSCAPE_GRX_ABLE | MD_LANDSCAPE_RT90))
	    {
	    lppf->ptPrintOrig.x = lppf->ptMargin.x * xscale - lpSize->ptLCursorOrig.x;
	    lppf->ptPrintOrig.y = lppf->ptMargin.y * yscale - lpSize->ptLCursorOrig.y;
	    }
	else	// dot-matrix landscape case
	    {
	    lppf->ptPrintOrig.x = rcMargins.left - lpSize->ptLCursorOrig.x;
	    lppf->ptPrintOrig.y = rcMargins.top  - lpSize->ptLCursorOrig.y;
	    }
	}
    else
	{
	lppf->ptPrintOrig.x = lppf->ptMargin.x * xscale - lpSize->ptCursorOrig.x;
	lppf->ptPrintOrig.y = lppf->ptMargin.y * yscale - lpSize->ptCursorOrig.y;
	}
#endif
}

//--------------------------------------------------------------------------
// Function: GetMinPaperMargins(LPDH, LPDM, LPRECT)
//
// Action:
//	    Compute the minimum paper margins, i.e. the non-printable
//	    region. Do NOT handle user-defined paper margins through driver
//--------------------------------------------------------------------------
VOID NEAR PASCAL GetMinPaperMargins(lpdh, lpdm, lprcMargins)
LPDH	lpdh;
LPDM	lpdm;
LPRECT	lprcMargins;
{
    register LPPAPERSIZE lpPaperSize;
    LPMODELDATA lpModelData;
    LPPAPERSOURCE lpPaperSource;
    short sTopSrc = 0;		// top & bottom margin from paper source
    short sBottomSrc = 0;
    short sWidth;
    short sHorMargin, sLeftMargin;

    lpPaperSize = (LPPAPERSIZE) GetTableInfo(lpdh, HE_PAPERSIZE, lpdm);
    lpModelData = (LPMODELDATA) GetTableInfo(lpdh, HE_MODELDATA, lpdm);
    lpPaperSource = (LPPAPERSOURCE) GetTableInfo(lpdh, HE_PAPERSOURCE, lpdm);
    if (lpPaperSource)
	{
	sTopSrc    = lpPaperSource->sTopMargin;
	sBottomSrc = lpPaperSource->sBottomMargin;
	}

    // consider margins in both current PAPERSOURCE and current PAPERSIZE
    // and take the larger one.
    //

    //lprcMargins->top = max(0, max(lpPaperSize->rcMargins.top, sTopSrc));
    if ((lprcMargins->top = max(lpPaperSize->rcMargins.top, sTopSrc)) < 0)
	lprcMargins->top = 0;

    //lprcMargins->bottom = max(0, max(lpPaperSize->rcMargins.bottom, sBottomSrc));
    if ((lprcMargins->bottom = max(lpPaperSize->rcMargins.bottom, sBottomSrc)) < 0)
	lprcMargins->bottom = 0;

    sWidth = (lpPaperSize->sPaperSizeID == DMPAPER_USER) ?
		    MetricToMaster(lpdm->dm.dmPaperWidth, lpdh->ptMaster.x) :
		    lpPaperSize->ptSize.x;
    sHorMargin = max(sWidth - lpModelData->ptMax.x, 0);
    //
    // distribute the horizontal margin.
    //
    if (lpPaperSize->fGeneral & PS_CENTER)
	sLeftMargin = sHorMargin / 2;
    else
	sLeftMargin = 0;

    //lprcMargins->left = max(sLeftMargin,
    //			      max(lpModelData->sLeftMargin, lpPaperSize->rcMargins.left));
    if (
	(lprcMargins->left =
		max(lpModelData->sLeftMargin, lpPaperSize->rcMargins.left))
	< sLeftMargin
       )
	 lprcMargins->left = sLeftMargin;

    if ((lprcMargins->right = max(sHorMargin - lprcMargins->left,
				  lpPaperSize->rcMargins.right)) < 0)
	lprcMargins->right = 0;
}

#if 0
short FAR PASCAL dmEnable(lpGdiInfo, style, lpModel, lpPort, lpStuff)
GDIINFO FAR *lpGdiInfo;
short	style;
LPSTR	lpModel;
LPSTR	lpPort;
LPDM	lpStuff;
{
    LPDMEnable	lpEnable;

#if 1
    lpEnable  = (LPDMEnable)GetProcAddress(GetModuleHandle("DIB"), (LPSTR)(LONG)5);
    (lpEnable)(lpGdiInfo, style, lpModel, lpPort, lpStuff);
#else
    LPDMGetDIBCaps  lpGetCaps;

 // lpGetCaps = (LPDMGetDIBCaps)lpGetCaps(GetModuleHandle(rgchGDI), ????);
    // if this routine is called there must be DIB driver on the system
    // inquire info --> return the capabilities of the color library
    if (style & InquireInfo)
	{
	lpGdiInfo->dpCurves = (lpGetCaps)(CURVECAPS);
	lpGdiInfo->dpLines  = (lpGetCaps)(LINECAPS);
	lpGdiInfo->dpPolygonals = (lpGetCaps)(POLYGONALCAPS);
	lpGdiInfo->dpText   = (lpGetCaps)(TEXTCAPS);
	lpGdiInfo->dpClip   = (lpGetCaps)(CLIPCAPS);
	lpGdiInfo->dpRaster = (lpGetCaps)(RASTERCAPS);
	return sizeof(GDIINFO);
	}
#endif
}
#endif
