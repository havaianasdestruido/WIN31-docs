//----------------------------------------------------------------------------//
// Filename:	Enumobj.c						      //
//									      //
// Segment:	REALIZE 						      //
//									      //
// GDI interface routines in this file are:				      //
//  GlEnumDFonts	  @6							//
//  GlEnumObj		  @7							//
//									      //
//----------------------------------------------------------------------------//

#include "generic.h"
#include "half.h"

short far PASCAL GlEnumObj(lpdv, style, lpCallbackFunc, lpClientData)
LPDV	lpdv;
short   style;
long    lpCallbackFunc;
long    lpClientData;
{
    LPBITMAP lpBmp;

    if (lpdv->iType)
	lpBmp = (LPBITMAP)&lpdv->bmHdr;
    else
	{
	lpBmp = (LPBITMAP)lpdv;
	lpdv = (LPDV) lpBmp->bmlpPDevice;
	}

    return (lpdv? lpdv->fnBrute.lpEnumObj: dmEnumObj)
		(
		lpBmp,
		style,
		lpCallbackFunc,
		lpClientData
		);
}

long far PASCAL GlColorInfo(lpdv, ColorIn, lpPhysBits)
LPDV	lpdv;
long    ColorIn;
LPLONG	lpPhysBits;
{
    LPBITMAP lpBmp;
    long     ret;

    if (lpdv->iType)
	lpBmp = (LPBITMAP)&lpdv->bmHdr;
    else
	{
	lpBmp = (LPBITMAP)lpdv;
	lpdv = (LPDV) lpBmp->bmlpPDevice;
	}

    ret = (lpdv? lpdv->fnBrute.lpColorInfo: dmColorInfo)
		(
		lpBmp,
		ColorIn,
		lpPhysBits
		);

    if (lpBmp->bmPlanes == 1)
	{
	// wants to know what logical color corresponds to this
	// physical color for preview
	if (lpPhysBits)
	    {
	    BYTE grey;

	    grey = INTENSITY(GetRValue(ColorIn),
			     GetGValue(ColorIn),
			     GetBValue(ColorIn));

	    ret = RGB(grey, grey, grey);
    //	    *lpPhysBits = (*lpPhysBits & 0xff000000) | ret;
	    }
	}

    return ret;
}

//----------------------------------------------------------------------------//
//  Enumerate fonts which are available on this device
//
//  History:
//	3/4/91	Enumerate TrueType fonts after Device Fonts, LinS
//----------------------------------------------------------------------------//

short FAR PASCAL GlEnumDFonts(lpdv, lpFaceName, lpCallback, lpClientData)
LPDV	lpdv;
LPSTR   lpFaceName;
FARPROC lpCallback;
long    lpClientData;
{
    ATOM	aFaceName, aLastFace;
    short	status = 1;
    LPFONTMAP	lpfm;
    LPSHORT	lpFace;

    // no text capabilities, no device fonts to enumerate
    if (!(lpdv->fText & ~TC_RA_ABLE) || !lpdv->hFontMap)
	    goto EnumTT;

    lpfm = (LPFONTMAP) GlobalLock(lpdv->hFontMap);
#if 0
    // 10/16/91 We do want to enumerate all the fonts, including TT fonts.

    // only enumerate the first font for draftmode
    if (lpdv->fMode & PF_DRAFT)
	{
	status = FontMapToLogFont(lpfm, lpCallback, lpClientData);
	GlobalUnlock(lpdv->hFontMap);
	return status;
	}
#endif
    // if facename is non-zero, enumerate fonts with matching facename
    if (lpFaceName && *lpFaceName)
	{
	// specified facename does not exist
	if (!(aFaceName = GlobalFindAtom(lpFaceName)))
	    goto EnumTT;

	// skip over TT font
	for (lpfm++; lpfm->aFaceName; lpfm++)
	    if (lpfm->aFaceName == aFaceName)
		if (!(status = FontMapToLogFont(lpfm, lpCallback, lpClientData)))
		    break;
	}
    else
	{
	// no facename given, enumerate one font from each face name group.
	if (lpdv->hFontFace || BuildFontFaceList(lpdv))
	    {
	    lpFace = (LPSHORT)GlobalLock(lpdv->hFontFace);

	    for ( ; *lpFace >= 0; lpFace++)
		if (!(status = FontMapToLogFont(lpfm + *lpFace, lpCallback, lpClientData)))
		    break;

	    GlobalUnlock(lpdv->hFontFace);
	    }
	}

    GlobalUnlock(lpdv->hFontMap);

EnumTT:

    // client still want more enumeration
    if (status && (lpdv->fMode & PF_DLTT))
	status = (*lpEngEnumerateFont)(lpFaceName, lpCallback, lpClientData);

    return status;
}

//------------------------*FontMapToLogFont*--------------------------------
// Action: build LOGFONT based on the given FONTMAP and invoke the given
//	call-back function. Return the status of the call-back.
//	This is a help routine for GlEnumDFonts().
//--------------------------------------------------------------------------

short NEAR PASCAL FontMapToLogFont(lpfm, lpCallback, lpClientData)
LPFONTMAP   lpfm;
FARPROC     lpCallback;
LONG	    lpClientData;
{
    LOGFONT	LogFont;
    TEXTMETRIC	tm;

    // get logical font representation
    TmToStruct(&lpfm->tm, (LPSTR) &LogFont, TR_LOGFONT);

    // fill in font face name string
    GlobalGetAtomName(lpfm->aFaceName, LogFont.lfFaceName, LF_FACESIZE);

    // AmiPro modifies the TextMetric given by the driver!!!
    Copy((LPSTR)&tm, (LPSTR)&lpfm->tm, sizeof(TEXTMETRIC));
    return (*lpCallback) ((LPSTR)&LogFont, (LPSTR)&tm,
			   DEVICE_FONTTYPE|RASTER_FONTTYPE,lpClientData);
}


//----------------------*BuildFontFaceList*-------------------------------------
//  Action: build a list of indices each pointing to a FONTMAP entry
//	containing a unique font face name.
//	Return TRUE if sucessful. Otherwise, return FALSE.
//
//------------------------------------------------------------------------------

BOOL NEAR PASCAL BuildFontFaceList(lpdv)
LPDV	lpdv;
{
    LPSHORT	lpFace, lptmp;
    LPFONTMAP	lpfm;
    short	i, count;
    ATOM	aLastFace = NULL;
    ATOM	aFaceName;

    if (!(lpdv->hFontFace = GlobalAlloc(GMEM_MOVEABLE,
					(LONG)(lpdv->nFonts + 1) * 2)))
	return FALSE;

    lpFace = (LPSHORT)GlobalLock(lpdv->hFontFace);
    // initialize the list (ended by -1).
    SetWordValue(lpFace, 0xFFFF, lpdv->nFonts + 1);

    lpfm = (LPFONTMAP)GlobalLock(lpdv->hFontMap);
    // skip the True-Type font entry (index 0).
    for (i = 1, count = 0; aFaceName = lpfm[i].aFaceName; i++)
	{
	if (aFaceName == aLastFace)
	    continue;
	// check to make sure it has not been collected.
	for (lptmp = lpFace; *lptmp >= 0; lptmp++)
	    if (aFaceName == (lpfm + *lptmp)->aFaceName)
		break;
	if (*lptmp < 0)
	    {
	    count++;
	    *lptmp = i;
	    }
	aLastFace = aFaceName;
	}
    GlobalUnlock(lpdv->hFontMap);
    GlobalUnlock(lpdv->hFontFace);
    if (count < lpdv->nFonts)
	GlobalReAlloc(lpdv->hFontFace, (LONG)(count + 1) * 2, GMEM_MOVEABLE);
    return TRUE;
}
