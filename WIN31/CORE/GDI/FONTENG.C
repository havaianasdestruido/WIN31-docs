/****************************Module*Header******************************\
*
* Module Name: fonteng.c
*
* Routines:
*
* BOOL	API IGetKerningPairs(HDC hDC, INTEGER nkp, KERNPAIR lpKp);
*
* Created: 1991
* Author: Lin Shaw
*
* Copyright (c) 1991  Microsoft Corporation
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

typedef struct {
   WORD iFirst;
   WORD iSecond;
   int	KernAmount;
} KERNPAIR, FAR * LPKERNPAIR;

typedef struct {
    union
	{
	BYTE each[2];
	WORD both;
	} kpPair;
   int	KernAmount;
} ESCKERNPAIR, FAR * LPESCKERNPAIR;

extern long hFontContext;

typedef unsigned short	USHORT;
typedef unsigned long	ULONG;
typedef USHORT	    GLYPH; /* gi */
typedef GLYPH FAR * PGLYPH; /* pgi */
typedef LONG	    HFC;
typedef BYTE  FAR * PBYTE;

short   API         IGetKerningPairs(HDC hDC, INTEGER nNumPairs, LPKERNPAIR lpKpEntries);
short NEAR PASCAL   GetKerningPairsGut(HDC hDC, INTEGER nNumPairs, LPKERNPAIR lpKpEntries);
short NEAR PASCAL   GetKerningPairsEsc(HDC hDC, LPESCKERNPAIR lpKpEsc);
short NEAR PASCAL   GetETM(HDC, short, LPEXTTEXTMETRIC);
short FAR PASCAL    farSPtoLP(HDC, LPPOINT, short);
DWORD   WINAPI GetOutlineTextMetrics(HDC, UINT, LPOUTLINETEXTMETRIC);

short FAR ServiceAldusEsc(HDC hDC, short function, short far *lpIn, LPSTR lpOut)
{
    switch (function)
    {
    case GETPAIRKERNTABLE:
	return GetKerningPairsEsc(hDC, (LPESCKERNPAIR)lpOut);

    case GETEXTENDEDTEXTMETRICS:
	return GetETM(hDC, *lpIn, (LPEXTTEXTMETRIC)lpOut);

    default:
	return 0;
    }
}

/**********************************Public*Routine*****************************\
|
| Function: retrieves the character kerning pairs for the currently selected
|	    font for the given DC.
| 
| .parameters
| <hDC>
|     Identifies the device context.
| 
| <nNumPairs>
|     Specifies the number pairs that will fit in the <lpKernPairEntries> 
|     array.  If the font has more than nNumPairs kerning pairs the first
|     nNumPairs will be copied.
| 
| <lpKernPairEntries>
|     Points to an array of %KERNPAIR% structures to
|     receive the kerning pairs. The array must contain at least as many
|     data structures as specified by the <nNumPairs> parameter.  If this
|     parameter is NULL, the function will return the total number of kerning
|     pairs for the font.
| 
| Return: the number of kerning pairs returned.  It is zero if
|	the currently selected font is not a TT font or there are no kerning
|	pairs for this font.
|	In Windows the number of kerning pairs actually written to lpKernPairEntries
|	may be less then the number of kerning pairs returned when
|	lpKernPairEntries is 0.  This is because some of the kern pair data
|	may not map to Ansi Char Set and will be removed when filling out
|	lpKerningPairEntries.
|
| typedef struct tagKERNPAIR {
|    WORD bFirst;
|    WORD bSecond;
|    WORD usKernAmount;
| } KERNPAIR;
| 
| The %KERNPAIR% structure defines a kerning pair. 
| 
| %kpFirst%
|     Specifies the character code for the first character in the kerning 
|     pair.
| 
| %kpSecond%
|     Specifies the character code for the second character in the kerning 
|     pair.
| 
| %kpKernAmount%
|     Specifies the amount that this pair will be kerned if they 
|     appear side by side in the same font and size.  This value is 
|     typically negative since pair-kerning usually results in 
|     two characters being set more tightly than normal.  The value
|     16 bit value in the current mapping mode.
|
\*****************************************************************************/


short API IGetKerningPairs(HDC hDC, INTEGER nNumPairs, LPKERNPAIR lpKpEntries)
{
    short i, n;

    n = GetKerningPairsGut(hDC, nNumPairs, lpKpEntries);

    if (lpKpEntries)
	{
	DCTYPE *pDC;

	pDC = (DCTYPE * )LMHtoP(hDC);

	for (i = 0; i < n; i++, lpKpEntries++)
	    lpKpEntries->KernAmount = MulDiv(lpKpEntries->KernAmount,
					    pDC->WndExtX,
					    pDC->VprtExtX);
	}

    return n;
}

short NEAR GetKerningPairsGut(HDC hDC, INTEGER nNumPairs, LPKERNPAIR lpKpEntries)
{
    DCTYPE * pDC;
    short   i, n, actual = 0;
    LPKERNPAIR	lpKpSrc;

    if (!Valid(hDC, OBJ_DC, OBJ_METAFILE))
        return NULL;

    pDC = (DCTYPE * )LMHtoP(hDC);

    if (
	(pDC->DCFlags2 & deFont) ||	// Engine Font
					// Device Realized Engine Font
	((pDC->DCFlags2 & dfFont) && (BYTE)(pDC->lpPFont->dfType) == PF_ENGINE_TYPE)
       )
	{
	SetFontContextFar(pDC->lpPFont, 0);

	n = FdQueryFaceAttr(hFontContext, FD_QUERY_KERNINGPAIRS, (LPSTR)lpKpEntries,
		nNumPairs * sizeof(KERNPAIR), NULL, NULL);

	n /= sizeof(KERNPAIR);

	if (!lpKpEntries)
	    return n;

#if 0
	return 10;

	lpKpSrc = lpKpEntries;

	for (i = 0; i < 10; i++)
	    {
	    lpKpSrc->iFirst = 0x41;
	    lpKpSrc->iSecond =	0x41 + i;
	    lpKpSrc->KernAmount = i % 5;
	    }
#endif

	lpKpSrc = lpKpEntries;

	for (i = 0; i < n; i++, lpKpSrc++)
	    {
	    unsigned char    Ansi[2];
	    WORD  KernAmount;

	    KernAmount = lpKpSrc->KernAmount;

	    lpKpSrc->KernAmount = 0;

	    // Unicode to Ansi translation;
	    UnicodeToAnsi((WORD FAR *)&lpKpSrc->iFirst, (LPSTR)Ansi);
	    lpKpEntries->iFirst = Ansi[0];
	    lpKpEntries->iSecond = Ansi[1];

	    // filter out none-ansi kern pairs
	    if (lpKpEntries->iFirst != 0x1f && lpKpEntries->iSecond != 0x1f)
		{
		lpKpEntries->KernAmount = KernAmount;
		lpKpEntries++;
		actual++;
		}
	    }
	}

    return actual;
}

short NEAR GetKerningPairsEsc(HDC hDC, LPESCKERNPAIR lpKpEsc)
{
    HANDLE	hMem;
    LPKERNPAIR	lpKp;
    register short  i, j;
    short	n;
    ESCKERNPAIR tmp;

    if (!(n = GetKerningPairsGut(hDC, 0, NULL)))
	return 0;

    if (!(hMem = GlobalAlloc(GMEM_MOVEABLE, n * sizeof(KERNPAIR))))
	return 0;

    lpKp = (LPKERNPAIR) GlobalLock(hMem);

    n = GetKerningPairsGut(hDC, n, lpKp);

    // hardcoded limit for the escape call.  See DDK.

    if (n > 512)
	n = 512;

    for (i = 0; i < n; i++, lpKp++)
	{
	lpKpEsc[i].kpPair.each[0] = (BYTE) lpKp->iFirst;
	lpKpEsc[i].kpPair.each[1] = (BYTE) lpKp->iSecond;
	lpKpEsc[i].KernAmount = lpKp->KernAmount;
	}

    for (i = 0; i < n - 1; i++, lpKp++)
	for (j = n - 1; j > i; --j)
	{
	if (lpKpEsc[j - 1].kpPair.both > lpKpEsc[j].kpPair.both)
	    {
	    tmp = lpKpEsc[j];
	    lpKpEsc[j] = lpKpEsc[j - 1];
	    lpKpEsc[j - 1] = tmp;
	    }
	}

    GlobalUnlock(hMem);
    GlobalFree(hMem);

    return n;
}

short NEAR GetETM(HDC hDC, short cb, LPEXTTEXTMETRIC lpETM)
{
    DCTYPE * pDC;
    EXTTEXTMETRIC   etm;
    OUTLINETEXTMETRIC otm;
    short   ret = 0;

    if (!Valid(hDC, OBJ_DC, OBJ_METAFILE))
	goto exit;

    pDC = (DCTYPE * )LMHtoP(hDC);

    if (
	(pDC->DCFlags2 & deFont) ||	// Engine Font
					// Device Realized Engine Font
	((pDC->DCFlags2 & dfFont) && (BYTE)(pDC->lpPFont->dfType) == PF_ENGINE_TYPE)
       )
	{
	short erHeightEM;

	SetFontContextFar(pDC->lpPFont, 0);

	// Patch erHeightEm so that we get back all metrics in Notional
	// units

	erHeightEM = ((EREALIZEDFONT FAR *)pDC->lpPFont)->erHeightEM;

	((EREALIZEDFONT FAR *)pDC->lpPFont)->erHeightEM = ((EREALIZEDFONT FAR *)pDC->lpPFont)->erEM;

	if (GetOutlineTextMetrics(hDC, sizeof(otm), &otm))
	    {
	    etm.etmSize 	= sizeof(EXTTEXTMETRIC);
	    etm.etmPointSize	= pDC->lpPFont->dfPoints * 20; // nominal point size in twips
	    etm.etmOrientation	= 0	 ;		       // 1 = portrait, 2 = landscape,	0 = both
	    etm.etmMasterHeight = otm.otmEMSquare;	       // size for exact extent table values
	    etm.etmMinScale	= otm.otmusMinimumPPEM;        // minimum value valid for userSize
	    etm.etmMaxScale	= 0x4000;		       // maximum value valid for userSize
	    etm.etmMasterUnits	= otm.otmEMSquare;	       // # units per em of the masterSize
	    etm.etmCapHeight	= otm.otmAscent;	       // height of upper case chars in font
	    etm.etmXHeight	= otm.otmsXHeight;	       // height of lower case chars (of 'x')
	    etm.etmLowerCaseAscent  = otm.otmAscent;	       // distance above baseline of ascenders
	    etm.etmLowerCaseDescent = - otm.otmDescent; 	 // distance below baseline of descenders
	    etm.etmSlant	    = - otm.otmItalicAngle;	 // angle in degrees ccw from vertical
	    etm.etmSuperScript	    = otm.otmptSuperscriptOffset.ycoord;// Y offset for superscript chars (negative
	    etm.etmSubScript	    = otm.otmptSubscriptOffset.ycoord;	// Y offset for subscript chars (positive)
	    etm.etmSuperScriptSize  = otm.otmptSuperscriptSize.ycoord;	// recommended size of superscript chars
	    etm.etmSubScriptSize    = otm.otmptSubscriptSize.ycoord;  // recommended size of subscript chars
	    etm.etmUnderlineOffset  = otm.otmsUnderscorePosition;  //offset down from baseline of underline
	    etm.etmUnderlineWidth   = otm.otmsUnderscoreSize	;  // thickness of underline (in font units)
	    etm.etmDoubleUpperUnderlineOffset= otm.otmsUnderscorePosition >> 1;
	    etm.etmDoubleLowerUnderlineOffset= otm.otmsUnderscorePosition;
	    etm.etmDoubleUpperUnderlineWidth =
	    etm.etmDoubleLowerUnderlineWidth = otm.otmsUnderscoreSize >> 1;
	    etm.etmStrikeOutOffset    = otm.otmsStrikeoutPosition;  //* offset up from baseline of strikeout
	    etm.etmStrikeOutWidth     = otm.otmsStrikeoutSize;	    //* thickness of strikeout bar
	    etm.etmNKernPairs = GetKerningPairsGut(hDC, 0, NULL);
	    etm.etmNKernTracks	      = 0;    //* number of kerning tracks

	    if (cb > sizeof(EXTTEXTMETRIC))
		cb = sizeof(EXTTEXTMETRIC);

	    Copy((LPSTR)lpETM, (LPSTR)&etm, cb);

	    ret = cb;
	    }

	((EREALIZEDFONT FAR *)pDC->lpPFont)->erHeightEM = erHeightEM;
	}

exit:
    return ret;
}
