//----------------------------------------------------------------------------//
// Filename:	Realize.c						      //
//									      //
// Segment:	REALIZE 						      //
//									      //
// GDI interface routines in this file are:				      //
//  GlRealizeObject	  @10							//
//									      //
// Local Routines:							      //
// RealizeFont								      //
//									      //
//----------------------------------------------------------------------------//

#include "generic.h"
#include "half.h"
#include "dib.h"

//----------------------------------------------------------------------------//
//  GlRealizeObject
//  Action: GDI interface routine.  Realized a brush, pen or a font
//----------------------------------------------------------------------------//

short far PASCAL GlRealizeObject(lpdv, Style, lpInObj, lpOutObj, lpTextXForm)
LPDV	    lpdv;
short	    Style;
LPSTR	    lpInObj;
LPSTR	    lpOutObj;
LPTEXTXFORM lpTextXForm;
{
    LPBITMAP	lpBmp;

    switch (Style)
    {
    case OBJ_FONT:
	/* no text capability */
	if (lpdv->iType != BM_DEVICE || !lpdv->hFontMap)
	    return 0;

	return RealizeFont(lpdv, (LPLOGFONT)lpInObj, (LPFONTINFO)lpOutObj, lpTextXForm);

    case (- OBJ_FONT):
	// should really get it from lpOutObj, but there is a bug in GDI...
	return udDeleteFont(lpdv, lpOutObj? (LPFONTINFO) lpOutObj: (LPFONTINFO)lpInObj);

    default:
	if (lpdv->iType == BM_DEVICE)
	    lpBmp = (LPBITMAP)((LPSTR)lpdv + lpdv->oBruteHdr);
	else
	    {
	    lpBmp = (LPBITMAP)lpdv;

	    lpdv = FixDeviceBlock(lpdv);
	    }

	if (Style == OBJ_BRUSH)
	    return RealizeBrush(lpdv, lpBmp, (LPLOGBRUSH)lpInObj, lpOutObj);

	if (Style == OBJ_PEN)
	    return RealizePen(lpdv, lpBmp, (LPLOGPEN)lpInObj, lpOutObj);

	return (lpdv? lpdv->fnBrute.lpRealizeObject: dmRealizeObject)
		(
		lpBmp,
		Style,
		lpInObj,
		lpOutObj,
		lpTextXForm
		);
    }
}


//----------------------------------------------------------------------------//
//  RealizeBrush
//
//  Action: Returns a Physical brush that best matches the LOGBRUSH passed in
//	    from the application.  If asked to realize a solid color brush and
//	    device is Monochrome, halftoning will be performed.
//	    Gamma correction.
//
//  History:
//   7/05/90 :	Created.  Lin Shaw
//		HalfTone code is adopted from PCL driver written by CraigC and
//		ChrisG
//----------------------------------------------------------------------------//

short NEAR PASCAL RealizeBrush(lpdv, lpBmp, lplBrush, lpBrush)
LPDV	    lpdv;
LPBITMAP    lpBmp;
register LPLOGBRUSH  lplBrush;
LPSTR	    lpBrush;
{
    LOGBRUSH	lbBrush;
    BYTE	rgchBits[48];
    long	rgb;
    short	ret;

    rgb = lplBrush->lbColor;

    if (lpBrush)
	((LPPBRUSH)lpBrush)->fMode = 0;

    // Solid color has been requested, make gamma correction
    if (lplBrush->lbStyle == BS_SOLID && NotWhite(rgb) &&
	rgb != 0 && !lpBmp->bmType)
	{
	short gamma;
	short iBrush;
	LPBYTE lprgb;
	short  i;

	if (!lpdv)
	    {
	    gamma = 0;
	    iBrush = RES_DB_FINE;
	    }
	else
	    {
	    //gamma = lpdv->Resolution.sGamma;
	    gamma = lpdv->Resolution.sSpotDiameter;
	    iBrush = lpdv->Resolution.iDitherBrush;
	    }

	lbBrush = *lplBrush;

	// use dither brush from color library
	if (iBrush == RES_DB_NONE)
	    {
	    lprgb = (LPBYTE) &rgb;

	    if (lpBmp->bmPlanes == 1)
		{
		BYTE	grey;

		grey = INTENSITY(GetRValue(rgb),
				 GetGValue(rgb),
				 GetBValue(rgb));

		// get nearest color - either black or white

		if (gamma)
		    grey = farGammaCorrection(grey, gamma);

		if (grey > 0x80)
		    grey = 0xff;
		else
		    grey = 0x00;

		for (i = 0; i < 3; i++)
		    lprgb[i] = grey;
		}
	    else
		for (i = 0; i < 3; i++)
		    {
		    if (gamma)
			lprgb[i] = farGammaCorrection(lprgb[i], gamma);

		    if (lprgb[i] > 0x80)
			lprgb[i] = 0xff;
		    else
			lprgb[i] = 0;
		    }

	    lbBrush.lbColor = rgb;
	    }
	// destination is one plane
	// check brush preference, fake our halftoned brush as a pattern brush
	else
	    // realizing a brush
	    if (lpBrush)
		{
		BYTE  grey;

		// use halftone brush
		lbBrush.lbStyle = BS_PATTERN;
		lbBrush.lbColor = (LONG)(LPSTR)&gbmPattern;
		gbmPattern.bmBits = (LPSTR)rgchBits;

		lprgb = (LPBYTE) &rgb;
		if ((gbmPattern.bmPlanes = lpBmp->bmPlanes) == 1)
		    {
		    grey = INTENSITY(GetRValue(rgb),
				     GetGValue(rgb),
				     GetBValue(rgb));

		    lprgb[0] = farGammaCorrection(grey, gamma);
		    }
		else
		    {
		    for (i = 0; i < 3; i++)
			{
			lprgb[i] = farGammaCorrection(lprgb[i], gamma);
			}
		    }
		BuildHalftoneBrush(lprgb, &gbmPattern, iBrush);
		}
	lplBrush = &lbBrush;

	if (lpBrush && lpBmp->bmPlanes == 1)
	    {
	    ((LPPBRUSH)lpBrush)->fMode = DITHERBRUSH;
	    if (lpdv && !(lpdv->fMode & PF_MONODITHER))
		{
		dmColorInfo(lpBmp, 0xffffff, (LPLONG)&lpdv->dwPhysWhite);
		dmColorInfo(lpBmp, 0x0, (LPLONG)&lpdv->dwPhysBlack);
		lpdv->fMode |= PF_MONODITHER;
		}
	    }
	}

    ret = (lpdv? lpdv->fnBrute.lpRealizeObject: dmRealizeObject)
		(
		lpBmp,
		OBJ_BRUSH,
		(LPSTR)lplBrush,
		lpBrush? lpBrush + sizeof(PBRUSH) : NULL,
		(LPTEXTXFORM)NULL
		);

    if (!lpBrush)
	ret += sizeof(PBRUSH);

    return ret;
}

//----------------------------------------------------------------------------//
//  RealizeFont
//
//  Action: returns a FONTINFO that best matches the LOGFONT passed in from
//	    the application.
//
//  History:
//   4/01/90 :	Created.  Lin Shaw
//   4/30/90 :	Added translation table.  Lin Shaw
//   5/31/90 :	Initialize bestFont to 0, changed back, it is NOT necessary to
//		initialize bestFont.
//  10/25/90 :	Add TrueType support LinS
//		Grow FontMap for TrueType
//   3/05/90:	If draftmode, always return default font at index == 1. LinS
//----------------------------------------------------------------------------//

short NEAR PASCAL RealizeFont(lpdv, lpLogFont, lpFont, lpTextXForm)
LPDV	    lpdv;
register LPLOGFONT   lpLogFont;
LPFONTINFO  lpFont;
LPTEXTXFORM lpTextXForm;
{
	short	    i;
	LPFONTMAP   lpfmBeg;
	WORD	    bestFont = -1;
	short	    tmp;
	WORD	    logPitch, logFamily, logItalic;
	ATOM	    aFaceName;
	short	    fTextCaps;
	unsigned long	    leastPenalty, penalty;
	register LPFONTMAP  lpfm;
	short	fStyle = 0;

	// no hardware text capability
	// no hardware fonts

	if (!lpdv->hFontMap)
	    return 0;

	lpfmBeg = lpfm = (LPFONTMAP) GlobalLock(lpdv->hFontMap);

	// inquiring fontinfo size
	if (!lpFont)
	    {

	    if (lpdv->Resolution.ptScaleFac.x || lpdv->Resolution.ptScaleFac.y)
		{
		// force to return default font when scale factor != 0 for
		// rotated font request
		if (lpLogFont->lfEscapement || lpLogFont->lfOrientation)
		    {
		    // remember the best font for the next RealizeFont call
		    bestFont = 1;
		    goto FoundBestFont;
		    }
		}

	    // Treat TT as device realized font
	    // found a TT font, so start mapping at index == 0 where TT
	    // fontmap is located
	    if (lpdv->fMode & PF_DLTT && BuildEngineFontMap(lpdv, lpfm, lpLogFont))
		i = 0;
	    else
		{
		i = 1;
		lpfm++;
		}

	    // we have a TrueType font and the app wants a TT font, just
	    // return it, skip mapping with device font
	    if ((lpLogFont->lfOutPrecision == OUT_TT_ONLY_PRECIS) && i == 0)
		{
		lpdv->iBestFont = 0;
		return lpfmBeg->sFontSize;
		}

	    // go throught FontTable and pick out the one with the
	    // lowest penality

	    // atomize target face name
	    // 0 ==> face name not specified
	    if (aFaceName = (short)lpLogFont->lfFaceName[0])
		if (!(aFaceName = GlobalFindAtom(lpLogFont->lfFaceName)))
		    aFaceName = -1;

	    leastPenalty = 0xffffffff;

	    // i is index into lpfm
	    // lpfm has a null terminated face name atom

	    logPitch = lpLogFont->lfPitchAndFamily & 0x03;
	    logFamily = lpLogFont->lfPitchAndFamily & 0xf0;
	    logItalic = lpLogFont->lfItalic ? 1: 0;

	    // i was initialized to 0 if TT exists, 1 if TT does not exists.
	    for (; lpfm->aFaceName; i++, lpfm++)
		{
		// initialize penalty value for this font candidate;
		penalty = 0;

		// i == 0 implies TT font.
		// break a tie in favor or TT or Device?
		if ((lpLogFont->lfOutPrecision == OUT_TT_PRECIS && i != 0) ||
		    (lpLogFont->lfOutPrecision != OUT_TT_PRECIS && i == 0))
			penalty += 1;

		if (aFaceName && aFaceName != lpfm->aFaceName)
		    penalty += PENALTY_FACENAME;

		if (lpLogFont->lfCharSet != lpfm->tm.tmCharSet)
		    penalty += PENALTY_CHARSET;

		// pitch and family
		if (logPitch)	// pitch has been specified
		    {
		    if (logPitch - 1 != lpfm->tm.tmPitchAndFamily & 0x01)
			penalty += PENALTY_PITCH;
		    }

		if (logFamily)
		    if (logFamily != lpfm->tm.tmPitchAndFamily & 0xf0)
			penalty += PENALTY_FAMILY;

		// height

		// a height has been specified?
		if (lpLogFont->lfHeight)
		    {
		    // negative font height - wants cell height.
		    if ((tmp = lpLogFont->lfHeight) < 0)
			tmp = - tmp + lpfm->tm.tmInternalLeading;
		    }
		else if (lpLogFont->lfWidth)
		    // impose no penalty on height
		    tmp = lpfm->tm.tmHeight;
		else
		    // map to default height in prndata, none is specified
		    tmp = lpdv->ptDefaultFont.y;

		if (tmp -= lpfm->tm.tmHeight)
		    {
		    if (tmp < 0)
			{
			tmp = -tmp;
			if (tmp > 1)
			    penalty += PENALTY_HEIGHT_TOO_TALL;
			}
		    // only 8 bits for height penalty
		    if (tmp > 0xff)
			tmp = 0xff;
		    penalty += (long)tmp << PENALTY_HEIGHT_FACTOR;
		    }

		// width, used default width 6/4/90
		if (!(tmp = lpLogFont->lfWidth))
		    {
		    if (lpLogFont->lfHeight)
			// impose no penalty on width
			tmp = lpfm->tm.tmAveCharWidth;
		    else
			tmp = lpdv->ptDefaultFont.x;
		    }

		if (tmp -= lpfm->tm.tmAveCharWidth)
		    {
		    tmp = abs(tmp);
		    if (tmp > 0xff)
			tmp = 0xff;
		    penalty += (long)tmp << PENALTY_WIDTH_FACTOR;
		    }

		// italic
		if (logItalic != lpfm->tm.tmItalic)
		    penalty += PENALTY_ITALIC;

		// weight
		if (!(tmp = lpLogFont->lfWeight))
		    tmp = 400;	    // default weight to use for mapping

		if (tmp != lpfm->tm.tmWeight)
			penalty += PENALTY_BOLDNESS;

		// is this font better than what we have so far ?
		if (penalty < leastPenalty)
		    {
		    leastPenalty = penalty;
		    bestFont = i;
		    }
		}

FoundBestFont:
	    GlobalUnlock(lpdv->hFontMap);

	    // best font does not exits, i.e. no truetype and no printer fonts.
	    if (bestFont == -1)
		return 0;

	    // remember the best font for the next RealizeFont call
	    lpdv->iBestFont = bestFont;

	    return lpfmBeg[bestFont].sFontSize;
	    }

	// second call, get best-font index from lpdv
	// make lpfm point to the best font

	bestFont = lpdv->iBestFont;
	lpfm = &lpfmBeg[bestFont];

	// want the actual physical font

	// Filling out TextXForm structure (ZhanW, 06/11/91):
	//  ftWeight, ftItalic, ftUnderline, ftStrikeOut: these fields
	//  reflect the final form of the text via: (1) the font itself
	//  (e.x. a bold font); or (2) simulation by the driver (determined
	//  by bits set in dpText & ftAccelerator); or (3) simulation by
	//  GDI (determined by bits set in ~dpText & ftAccelerator).
	// This TextXForm structure will be later passed to ExtTextOut().

	// TrueType font is the best-fit
	if (bestFont == 0)
	    {
	    // (*lpEngRealizeFont)(lpLogFont, lpTextXForm, lpFont);

	    Copy((LPSTR)lpFont, (LPSTR)lpdv->dlctl.lpTTFontInfo, lpfm->sFontSize);
	    Copy((LPSTR)lpTextXForm, (LPSTR)&lpdv->dlctl.txTTFont, sizeof(TEXTXFORM));

	    lpFont->dfType |= TYPE_TRUETYPE;
	    if (lpFont->dfPixWidth)
		lpFont->dfWidthBytes = lpFont->dfPixWidth *
			    lpdv->Resolution.ptTextScale.x;

	    if (lpTextXForm->ftUnderline = lpLogFont->lfUnderline)
		if (!lpFont->dfUnderline)
		    // need underline simulation
		    fStyle |= TO_TT_UL;

	    if (lpTextXForm->ftStrikeOut = lpLogFont->lfStrikeOut)
		if (!lpFont->dfStrikeOut)
		    fStyle |= TO_TT_SO;
	    }
	else
	    {
	    // either soft fonts or printer fonts. Set the font type flag here.
	    if (!FontMapToFontInfo(lpdv, lpfm, lpFont))
		{
		GlobalUnlock(lpdv->hFontMap);
		return 0;
		}

	    fTextCaps = GetFntInfo(lpFont, FNT_FCAPS);

	    // reserve TYPE_SOFTFONT bit set when enabled.
	    lpFont->dfType |= PF_BITS_IS_ADDRESS | PF_DEVICE_REALIZED;

	    // width table is found at the end of PFMHEADER;
     //     lins - nop, I am stealing this for fstyle
     //     lpFont->dfBitsOffset = sizeof(PFMHEADER);

	    ScaleFont(lpdv, lpFont, &lpfm->tm);

	    TmToStruct(&lpfm->tm, (LPSTR)lpTextXForm, TR_TEXTXFORM);
	    SetFntInfo(lpFont, FNT_FONTID, bestFont);

	    // Font simulation strategy
	    //	* never set TC_UA_ABLE in "dpText" of GDIINFO.
	    //	* "lpdv->fText" should be the true text caps of the driver.
	    //	* when realizing the font, set ftAccelerator.TC_UA_ABLE
	    //	  only if the simulation is needed and the driver can't
	    //	  do it, i.e. having GDI simulate underline.
	    //	* when printing text:
	    //	    if (lpTextXForm->ftUnderline && !lpFont->dfUnderline)
	    //		// some kind of simulation is needed
	    //		if (lpTextXForm->ftAccelerator & TC_UA_ABLE)
	    //		    ;	// GDI should have done it.
	    //		else
	    //		    the driver simulates underline.
	    //
	    // This is also the case for strike-out and italic.

	    if ((lpTextXForm->ftUnderline = lpLogFont->lfUnderline) &&
		!lpFont->dfUnderline)
		if (!(lpdv->fText & TC_UA_ABLE) || (fTextCaps & DF_NOUNDER))
		    // have GDI simulate underline
		    lpTextXForm->ftAccelerator |= TC_UA_ABLE;
		else
		    fStyle |= TO_UNDERLINE;

	    if ((lpTextXForm->ftStrikeOut = lpLogFont->lfStrikeOut) &&
		!lpFont->dfStrikeOut)
		if (!(lpdv->fText & TC_SO_ABLE) || (fTextCaps & DF_NO_STRIKETHRU))
		    // have GDI simulate strike-out
		    lpTextXForm->ftAccelerator |= TC_SO_ABLE;
		else
		    fStyle |= TO_STRIKEOUT;

	    if ((lpdv->fText & TC_IA_ABLE) && !(fTextCaps & DF_NOITALIC))
		{
		// can simulate in hardware
		if (lpTextXForm->ftItalic = lpLogFont->lfItalic)
		    fStyle |= TO_ITALIC;
		}
	    else
		// there is no way GDI can help us out on this one
		lpTextXForm->ftItalic = lpFont->dfItalic;

	    // we never want GDI to simulate enboldening of device fonts
	    // lie about what we can do
	    if (lpLogFont->lfWeight)
		{
		lpTextXForm->ftWeight = lpLogFont->lfWeight;
		if (lpTextXForm->ftWeight > lpFont->dfWeight &&
		   (lpdv->fText & TC_EA_DOUBLE) && !(fTextCaps & DF_NO_BOLD))
		       fStyle |= TO_BOLD;
		}
	    }

	 lpFont->dfBitsOffset = fStyle;

	// if a TT font was realized for font mapping
	if (lpfmBeg->aFaceName)
	    {
	    if (bestFont!= 0)
		(*lpEngDeleteFont)(lpdv->dlctl.lpTTFontInfo);

	    GlobalDeleteAtom(lpfmBeg->aFaceName);
	    lpfmBeg->aFaceName = 0;
	    GlobalUnlock(lpdv->dlctl.hTTFontInfo);
	//  GlobalFree(lpdv->dlctl.hTTFontInfo);
	    }

	GlobalUnlock(lpdv->hFontMap);

	lpFont->dfType |= TYPE_DEVICE;

        return 1;
}

//----------------------------------------------------------------------------//
//  udDeleteFont
//
//  Action: Frees resources allocated to realize a font
//
//  History:
//   4/30/90 :	Created.  Lin Shaw
//----------------------------------------------------------------------------//

short NEAR PASCAL udDeleteFont(lpdv, lpFont)
LPDV	    lpdv;
LPFONTINFO  lpFont;
{
    // call EngineDeleteFont only if we are actually downloading TT font,
    // i.e. make sure lpEngDeleteFont is initialized.
    // (11/26/91) Also make sure "lpFont" is not NULL --- ATM may
    // call the driver with a NULL font info pointer! (bug #8457)
    if ((lpdv->fMode & PF_DLTT) && lpFont && (lpFont->dfType & TYPE_TRUETYPE))
	(*lpEngDeleteFont)(lpFont);

#if 0
    // changed (04/10/91): LoadResource() is not called until SelectCTT().
    else
	{
	HANDLE hCTT;

	// need to delete the translation table, if it is not the default one
	if ((hCTT = GetFntInfo(lpFont, FNT_TRANSTAB)) != lpdv->hDefaultCTT)
	    FreeResource(hCTT);
	}
#endif
    return TRUE;
}

//----------------------------------------------------------------------------//
//  RealizePen
//
//  Action: Returns a Physical Pen that best matches the LOGPEN passed in
//	    from the application.  Maps all solid colored pen to black if
//	    device is Monochrome.
//
//  History:
//   9/19/91 :	Created.  Lin Shaw
//----------------------------------------------------------------------------//

short NEAR PASCAL RealizePen(lpdv, lpBmp, lplPen, lpPen)
LPDV	    lpdv;
LPBITMAP    lpBmp;
register LPLOGPEN  lplPen;
LPSTR	    lpPen;
{
    LOGPEN  lpen;

    if (lpPen && lpBmp->bmPlanes == 1
    //	&& (lplPen->lopnStyle == LS_SOLID || lplPen->lopnStyle == LS_INSIDEFRAME)
	&& NotWhite(lplPen->lopnColor))
	{
	lpen = *lplPen;
	lpen.lopnColor = 0;
	lplPen = &lpen;
	}

    return (lpdv? lpdv->fnBrute.lpRealizeObject: dmRealizeObject)
		(
		lpBmp,
		OBJ_PEN,
		(LPSTR)lplPen,
		lpPen,
		(LPTEXTXFORM)NULL
		);
}


//----------------------------------------------------------------------------//
//  TmToStruct
//
//  Action: builds a TextXForm or a Logical Font structure from a TextMetric  //
//	    structure							      //
//----------------------------------------------------------------------------//

VOID NEAR PASCAL TmToStruct(lptm, lpOut, type)
LPTEXTMETRIC	lptm;
LPSTR		lpOut;
short		type;
{
    if (type == TR_TEXTXFORM)
	{
	((LPTEXTXFORM)lpOut)->ftHeight	       = lptm->tmHeight;
	((LPTEXTXFORM)lpOut)->ftWidth	       = lptm->tmAveCharWidth;
	((LPTEXTXFORM)lpOut)->ftEscapement     = 0;
	((LPTEXTXFORM)lpOut)->ftOrientation    = 0;
	((LPTEXTXFORM)lpOut)->ftWeight	       = lptm->tmWeight;
	((LPTEXTXFORM)lpOut)->ftItalic	       = lptm->tmItalic;
	((LPTEXTXFORM)lpOut)->ftOutPrecision   = OUT_CHARACTER_PRECIS;
	((LPTEXTXFORM)lpOut)->ftClipPrecision  = CLIP_CHARACTER_PRECIS;
	((LPTEXTXFORM)lpOut)->ftAccelerator    = TC_OP_CHARACTER;
	((LPTEXTXFORM)lpOut)->ftOverhang       = 0;
	}
    else
	{
	((LPLOGFONT)lpOut)->lfHeight = lptm->tmHeight;
	((LPLOGFONT)lpOut)->lfWidth  = lptm->tmAveCharWidth;
	((LPLOGFONT)lpOut)->lfEscapement = 0;
	((LPLOGFONT)lpOut)->lfOrientation = 0;
	((LPLOGFONT)lpOut)->lfWeight = lptm->tmWeight;
	((LPLOGFONT)lpOut)->lfItalic = lptm->tmItalic;
	((LPLOGFONT)lpOut)->lfUnderline = 0;
	((LPLOGFONT)lpOut)->lfStrikeOut = 0;
	((LPLOGFONT)lpOut)->lfCharSet = lptm->tmCharSet;
	((LPLOGFONT)lpOut)->lfOutPrecision = OUT_CHARACTER_PRECIS;
	((LPLOGFONT)lpOut)->lfClipPrecision = CLIP_CHARACTER_PRECIS;
	((LPLOGFONT)lpOut)->lfQuality = DEFAULT_QUALITY;
	((LPLOGFONT)lpOut)->lfPitchAndFamily = lptm->tmPitchAndFamily + 1;
	}

}


//----------------------------------------------------------------------------//
// Function:	ScaleFont
//		Scales the width and height in formation in lpFont according
//		to the digitized units in lpTm
// return:	lpFont is scaled according to current text units
//
// History:	6/20/90 Use MulDiv to round off (instead of truncate)
//			All metrics in FontInfo Header are in device units
//			WidthTable are converted to master units
//----------------------------------------------------------------------------//

VOID NEAR PASCAL ScaleFont(lpdv, lpFont, lpTm)
LPDV	    lpdv;
LPFONTINFO  lpFont;
LPTEXTMETRIC lpTm;
{
    short   i;
    LPSHORT lpWidth;
    short   MasterX;

    // steal dfWidthBytes field to keep font width in Master Unit
    lpFont->dfWidthBytes = lpFont->dfPixWidth;

    MasterX = lpTm->tmDigitizedAspectX * lpdv->Resolution.ptTextScale.x;

    // convert to master units
    if (MasterX != lpFont->dfHorizRes)
	{
	lpFont->dfWidthBytes = MulDiv(lpFont->dfWidthBytes, MasterX,
				      lpFont->dfHorizRes);
	// proportional
	if (lpFont->dfPitchAndFamily & 0x1)
	    {
	    lpWidth = (LPSHORT)((LPSTR) lpFont + sizeof(PFMHEADER));

	    for (i = lpFont->dfFirstChar; i <= lpFont->dfLastChar; i++)
		*lpWidth++ = MulDiv(*lpWidth, MasterX, lpFont->dfHorizRes);
	    }
	}
    if (lpTm->tmDigitizedAspectX != lpFont->dfHorizRes)
	{
	short xTmp;

	lpFont->dfPixWidth = MulDiv(lpFont->dfPixWidth, lpTm->tmDigitizedAspectX, lpFont->dfHorizRes);
	lpFont->dfAvgWidth = MulDiv(lpFont->dfAvgWidth, lpTm->tmDigitizedAspectX, lpFont->dfHorizRes);
	lpFont->dfMaxWidth = MulDiv(lpFont->dfMaxWidth, lpTm->tmDigitizedAspectX, lpFont->dfHorizRes);

	// scale the X shiftv field in driver info
	xTmp = GetFntInfo(lpFont, FNT_SHIFT);
	SetFntInfo(lpFont, FNT_SHIFT, MulDiv(xTmp, lpTm->tmDigitizedAspectX, lpFont->dfHorizRes));

	lpFont->dfHorizRes = lpTm->tmDigitizedAspectX;
	}

    if (lpTm->tmDigitizedAspectY != lpFont->dfVertRes)
	{
	short	 yTmp;

	lpFont->dfAscent	  = MulDiv(lpFont->dfAscent, lpTm->tmDigitizedAspectY, lpFont->dfVertRes);
	lpFont->dfInternalLeading = MulDiv(lpFont->dfInternalLeading, lpTm->tmDigitizedAspectY, lpFont->dfVertRes);
	lpFont->dfExternalLeading = MulDiv(lpFont->dfExternalLeading, lpTm->tmDigitizedAspectY, lpFont->dfVertRes);
	lpFont->dfPixHeight	  = MulDiv(lpFont->dfPixHeight, lpTm->tmDigitizedAspectY, lpFont->dfVertRes);

	// scale the yAdjust field in driver info
	yTmp = GetFntInfo(lpFont, FNT_YADJUST);
	SetFntInfo(lpFont, FNT_YADJUST, MulDiv(yTmp, lpTm->tmDigitizedAspectY, lpFont->dfVertRes));

	// scale the yMoved field in driver info
	yTmp = GetFntInfo(lpFont, FNT_YMOVED);
	SetFntInfo(lpFont, FNT_YMOVED, MulDiv(yTmp, lpTm->tmDigitizedAspectY, lpFont->dfVertRes));

	lpFont->dfVertRes = lpTm->tmDigitizedAspectY;
	}
}



//------------------------------BuildHalfToneBrush----------------------------//
// Function:	Builds a halftone 8x8 pattern
//
// History:
// 17Feb89	chrisg	created
// 18May90	chrisg	addapting to PCL
// 11Jun90	chrisg	works reasonably well, doesn't scale down
//
// 5/7/90	LinS	Adopted to Unidrv
//			Adopt to 64 levels of grey
// 3/8/91	LinS	Allows for both coarse and fine dither pattern
// 26/8/91	LinS	Allows for color
//----------------------------------------------------------------------------//

void NEAR PASCAL BuildHalftoneBrush(lprgb, lpBmp, iDither)
LPBYTE	    lprgb;
LPBITMAP    lpBmp;
short	    iDither;
{
    register	LPBYTE	lpBits;
    short	x, y, iPlane;
    BYTE *  pHalf;
    BYTE    grey;

    lpBits = lpBmp->bmBits;
    grey = lprgb[0];

    switch (iDither)
    {
    case RES_DB_LINEART:
	pHalf = (LPSTR)gLineArt8x8 + (grey & 0xf8);
	for (y = 0; y < BRUSH_YSIZE; y++)
	    {
	    *lpBits++ = *pHalf++;
	    lpBits++;	    // word aligned
	    }
	return;

    case RES_DB_COARSE:
	pHalf = gCoarse8x8;
	break;

    default:
	pHalf = gFine8x8;
	break;
    }

    // Default to all white
    SetWordValue((LPWORD)lpBits, 0xffff,
		 (short)((lpBmp->bmWidthPlanes * lpBmp->bmPlanes) >> 1));

    for (y = 0; y < BRUSH_YSIZE; y++)
	{
	// x is also the bits offset, BRUSH_XSIZE must be 8
	for (x = 0; x < BRUSH_XSIZE; x++)
	    {
	    for (iPlane = 0; iPlane < lpBmp->bmPlanes; iPlane++)
		{
		if (lprgb[iPlane] < pHalf[x])
		    // clear the bit (black)
		    *(lpBits + iPlane * lpBmp->bmWidthPlanes) &= bit_index[x];
		}
	    }

	lpBits += lpBmp->bmWidthBytes;
	pHalf += DY_CLUSTER;
	}
}

short	FAR PASCAL AdjustSpotDi(sd, adjust, brush)
short	sd;	// spot diameter as given in the minidriver
short	adjust; // adjustment [0, 200]
short	brush;
{
    // don't correct as much if we are using halftoned brush
    if (brush == RES_DB_COARSE)
	sd -= (sd - DEF_INTENSITY) >> 1;

    // limit incoming sd to MAX_}NTENSITY
    if (sd > MAX_INTENSITY)
	sd = MAX_INTENSITY;

    // get darker, make sd smaller
    if (adjust < DEF_INTENSITY)
	sd = MulDiv(sd, adjust, DEF_INTENSITY);
    else if (adjust > DEF_INTENSITY)
	sd += MulDiv(MAX_INTENSITY - sd, adjust - DEF_INTENSITY, DEF_INTENSITY);

    sd = MulDiv(sd - DEF_INTENSITY, MAX_SDC, DEF_INTENSITY);

    return sd;
}

// upon returning sd is [0, 64]
// replaced by gammaCorrection in newdib.c
#if 0

BYTE NEAR PASCAL Intensity(x, sdc)
BYTE	x;
short	sdc;	 // spot diameter correction
{
    short sd1, sd2;

    if (sdc != 0)
	{
	if (sdc > 0)
	    x += (0xff - x) * sdc / MAX_SDC;
	else
	    x +=  sdc / MAX_SDC;
	}

    return x;
}
#endif

// cache the physical fontinfo from EngineRealizeFont

NEAR PASCAL BuildEngineFontMap(lpdv, lpfm, lpLogFont)
LPDV	    lpdv;
LPFONTMAP   lpfm;
LPLOGFONT   lpLogFont;
{
    short   status = 0;
    register LPFONTINFO  lpFont;

    // cbSize has not been initialized yet
    if (!lpfm->sFontSize)
	{
	if (lpfm->sFontSize = (*lpEngRealizeFont)(lpLogFont, &lpdv->dlctl.txTTFont, (LPSTR)NULL))
	    {
	    lpdv->dlctl.hTTFontInfo = GlobalAlloc(GMEM_MOVEABLE, lpfm->sFontSize);
	    }
	else
	    return 0;
	}

    lpFont = lpdv->dlctl.lpTTFontInfo = (LPFONTINFO) GlobalLock(lpdv->dlctl.hTTFontInfo);

    SetByteValue((LPSTR) lpFont, 0x0, lpfm->sFontSize);

    if ((*lpEngRealizeFont)(lpLogFont, &lpdv->dlctl.txTTFont, lpFont))
	{
	FontInfoToTextMetric(&lpfm->tm, lpFont, lpFont->dfHorizRes,
				lpFont->dfVertRes);

	if (!(lpfm->aFaceName = GlobalAddAtom((LPSTR)lpFont + lpFont->dfFace)))
	    {
	    GlobalUnlock(lpdv->dlctl.hTTFontInfo);
	//  GlobalFree(lpdv->dlctl.hTTFontInfo);
	    DBMSG("UNIDRV:BuildEngineFontMap(): GlobalAddAtom failed.\n");
	    }
	else
	    status = 1;
	}

    return status;
}
