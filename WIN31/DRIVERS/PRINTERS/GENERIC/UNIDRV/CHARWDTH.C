//----------------------------------------------------------------------------//
// Filename:	CharWdth.c						      //
//									      //
// Segment Name: REALIZE						      //
//	Hardware and software text manipulation routines		      //
//									      //
// GDI interface routines in this segment are:				      //
//	GetCharWidth()							      //
//									      //
//  Author: Lin Shaw [LinS]						      //
//	10/29/90 Created - Lin Shaw [LinS]				      //
//									      //
//  Copyright (c) 1990 Microsoft Corporation				      //
//----------------------------------------------------------------------------//

#include "generic.h"

//----------------------------------------------------------------------------//
// Function:	GlGetCharWidth()					      //
//									      //
// Actions:	This is a GDI interface call to get character width	      //
//									      //
// History:								      //
//		4/1/90	Created LinS					      //
//		10/29/90 Add truetype support				      //
//----------------------------------------------------------------------------//

short far PASCAL GlGetCharWidth(lpdv, lpBuf, chFirst, chLast, lpFont, lpDrawMode,
			lpXForm)
LPDV	    lpdv;
LPSHORT     lpBuf;
BYTE	    chFirst;
BYTE	    chLast;
LPFONTINFO  lpFont;
LPDRAWMODE  lpDrawMode;
LPTEXTXFORM lpXForm;
{
    LPSHORT lpWidth;

    // no destination buffer //
    if (!lpBuf || chFirst > chLast)
	return FALSE;

    // take care of TT fonts
    if (lpFont->dfType & TYPE_TRUETYPE)
	{
	LPSFDL	lpsfdl;
	LPTTFONTINFO	lpttfi;

	if (!(lpsfdl = TTLockFont(lpdv, lpFont)))
	    return FALSE;

	lpttfi = lpsfdl->lpTTFi;

	if (!(lpttfi->fType & TT_HAVEWIDTHS))
	    {
	    if	(
		!(*lpEngGetCharWidth)
			(
			lpFont, (WORD)lpFont->dfFirstChar, (WORD)lpFont->dfLastChar,
			lpttfi->rgwWidths
			)
		)
		return 0;
	    lpttfi->fType |= TT_HAVEWIDTHS;
	    }

	// initialize the whole thing to default char width
	if (chFirst < lpFont->dfFirstChar || chLast > lpFont->dfLastChar)
	    SetWordValue(lpBuf,
			lpttfi->rgwWidths[lpFont->dfDefaultChar],
			chLast - chFirst + 1);

	if (chFirst < lpFont->dfFirstChar)
	    {
	    lpBuf += lpFont->dfFirstChar - chFirst;
	    chFirst = lpFont->dfFirstChar;
	    }

	if (chLast > lpFont->dfLastChar)
	    chLast = lpFont->dfLastChar;

	if (chLast >= chFirst)
	    Copy((LPSTR)lpBuf, (LPSTR) &lpttfi->rgwWidths[chFirst - lpFont->dfFirstChar],
		sizeof(short) * (chLast - chFirst + 1));

	TTUnlockFont(lpsfdl);

	return TRUE;
	}

    // variable pitch font
    if (lpFont->dfPitchAndFamily & 0x1)
	// our own font, use width table
	if (lpFont->dfDevice)
	    {
	    BYTE dfFirst, dfLast, c;
	    short   xScale;

	    dfFirst = lpFont->dfFirstChar;
	    dfLast  = lpFont->dfLastChar;
	    xScale  = lpdv->Resolution.ptTextScale.x;

	    // hardware font //
	    lpWidth = (LPSHORT) ((LPSTR)lpFont + sizeof(PFMHEADER));

	    do
		{
		c = chFirst;

		if (c < dfFirst || c > dfLast)
		    c = lpFont->dfDefaultChar;
		else
		    c -= dfFirst;

		// our PFM widths are kept in Master Units
		*lpBuf++ = MulDiv(lpWidth[c], 1, xScale);
		} while (chFirst++ < chLast);
	    }
	else	// PS GDI fonts
	    {
	    LPDMStrBlt fpStrBlt;
	    LPBITMAP lpBmp;

	    // our Physical Device
	    if (lpdv->iType == BM_DEVICE)
		lpBmp = (LPBITMAP)((LPSTR)lpdv + lpdv->oBruteHdr);
	    else
		{
		lpBmp = (LPBITMAP)lpdv;

		lpdv = FixDeviceBlock(lpdv);
		}

	    // ********************
	    // take advantage of Windows 3.1 dmGetCharWidth()???
	    //	check dmStrBlt() and see what it does.
	    //	Also, try to understand the code of GlGetCharWidth()
	    //	    and GlExtTextOut() as well.
	    // ******************

	    fpStrBlt = lpdv? lpdv->fnBrute.lpStrBlt: dmStrBlt;

	    do
		{
		*lpBuf++ = (fpStrBlt)
			     (
			     lpBmp,
			     0,
			     0,
			     (LONG)0,
			     (LPSTR)&chFirst,
			     -1,
			     lpFont,
			     lpDrawMode,
			     lpXForm);
		} while (chFirst++ < chLast);
	}
    else
	// fixed pitch use dfAvgWidth
	SetWordValue(lpBuf, lpFont->dfAvgWidth, chLast - chFirst + 1);

    return TRUE;
}
