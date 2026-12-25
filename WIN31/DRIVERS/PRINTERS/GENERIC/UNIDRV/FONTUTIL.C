//----------------------------------------------------------------------------//
// Filename:	FontUtil.c						      //
//									      //
// Module Name: TEXTOUT 						      //
//	TrueType related functions					      //
//									      //
// GDI interface routines in this segment are:				      //
//	None								      //
//									      //
// Shared subroutines defined in this segment are:			      //
//									      //
// Local subroutines defined in this segment are:			      //
//									      //
//  Author: Lin Shaw [LinS]						      //
//	10/30/90 Created - Lin Shaw [LinS]					//
//									      //
//  Copyright (c) 1990 Microsoft Corporation				      //
//----------------------------------------------------------------------------//


#include "generic.h"

#define WS_STRLIST (WS_POPUP | LBS_NOREDRAW | LBS_SORT)

/* hppcl is a 68000 based thing and it uses that foul backwards word garbage
 * so here's a macro to take a correctly formatted number and hash it into
 * nonsense (ie, swap bytes)
 */

#define WHACKWORD(x)  (((WORD)(x)<<8) | ((WORD)(x)>>8))

short NEAR PASCAL ActualDownLoaded(LPDLCTL);

//--------------------------*udSelectFont*--------------------------------------//
// Function:	udSelectFont							//
//									      //
// Actions:	Selects a lpFont - Works both for TT font and Resdent font    //
//		Return True if the font selection is valid.
//		TrueType fonts always return True even when Over font limit
//		so that DownLoadChars will be called later to track memory
//		needed for the page
//
// History:								      //
// Created:	10/30/90   -by- Lin Shaw [LinS] 			      //
// Modified:	11/19/90   by Zhanbing Wu [ZhanW]
//		    add the case lpFont == NULL: to handle downloaded soft
//		    fonts called within TOSOut() routine.
//----------------------------------------------------------------------------//


BOOL NEAR PASCAL udSelectFont(lpdv, lpFont)
LPDV	    lpdv;
LPFONTINFO  lpFont;
{
    short	sNewFont;
    LPFONTMAP	lpfm;

    // Case 1: True-Type fonts. Only SendText() could have TT fonts, in
    // which case 'lpFont' is not NULL.
    if (lpFont && (lpFont->dfType & TYPE_TRUETYPE))
	{
	LPSFDL	  lpsfdl;
	PCLHEADER ph;
	LPTTFONTINFO lpttfi;

	if (!(lpsfdl = TTLockFont(lpdv, lpFont)))
	    return FALSE;

	lpttfi = lpsfdl->lpTTFi;
	lpsfdl->iPage = lpdv->ctl.iPage;

	// not already selected
	if (lpdv->ctl.sFont != lpsfdl->id)
	    {
	    // never been downloaded before
	    if (!lpsfdl->id)
		{
		// assign download id;
		lpdv->dlctl.sNumAlreadyDown++;
		lpsfdl->id = ++lpdv->dlctl.idTTGen;
		WriteChannel(lpdv, CMD_SET_FONT_ID, lpsfdl->id);

		// we know this is even
		SetWordValue((LPSHORT)lpttfi->rgfGlyphDown, 0, sizeof(lpttfi->rgfGlyphDown) >> 1);
		SetByteValue((LPSTR)&ph, 0, sizeof(ph));

		// initialize the font header
		ph.wHeaderSize = WHACKWORD(64);     // 64 byte structure
		ph.bFontType = 2;		    // any char
		ph.wBaseLine = WHACKWORD(lpFont->dfAscent);

		// The older models are really picky about cell boundary
		if (lpdv->dlctl.sMaxDownFonts > 0x8000)     // No limit
		    {
		    ph.wCellWidth = WHACKWORD(lpFont->dfMaxWidth);
		    ph.wCellHeight = WHACKWORD(lpFont->dfPixHeight);
		    }
		else
		    {
		    ph.wCellWidth = WHACKWORD(lpFont->dfMaxWidth+1);
		    ph.wCellHeight = WHACKWORD(lpFont->dfPixHeight+1);
		    }

		ph.bOrientation = (lpdv->fMDGeneral & MD_ROTATE_FONT_ABLE ||
				    !(lpdv->fMode & PF_LANDSCAPE)) ? 0 : 1;
		// LinS 7/12/91 - 0 for fixed pitch fonts
		//ph.bSpacing = lpFont->dfPixWidth ? 0: 1;
		// 9/24/91 - remove the fix-pitch optimization because
		// for an italic Courier New font, some char's (e.x. 'T')
		// (cell width + left offset) > char width in the font
		// header, causing missing chars on older models (such as
		// Series II, IIP, etc.)
		ph.bSpacing = 1;
		ph.wSymbolSet = WHACKWORD(309);     // 9U symbol set, LinS 7/17/91
	     // LinS 12/19/91 Bug 10168, use the breakchar as the default HMI
	     // ph.wHMI = WHACKWORD(lpttfi->rgwWidths[lpFont->dfDefaultChar] * 4);
		ph.wHMI = WHACKWORD(lpttfi->rgwWidths[lpFont->dfBreakChar] * 4);
		ph.wHeight = WHACKWORD(lpFont->dfPoints * 4);
		ph.wHeightX = WHACKWORD(lpFont->dfPoints * 3);
		// LinS 7/12/91 - HP assigned us this OEM type face
		ph.bTypeFace = 254;
		Copy(ph.cName,(LPSTR)lpFont + lpFont->dfFace,16);

		// send the header down under the font's ID
		// move out, select this font for character download
		WriteChannel(lpdv, CMD_SEND_FONT_DCPT, lpdv->dlctl.cbBitmapFontDsc);

		// download header
		WriteSpoolBuf(lpdv, (LPSTR)&ph, sizeof(ph));

		// there is 2KB memory overhead for each font downloaded
		// (based on HP laser printers).
		lpdv->dlctl.dwFontMem += 2048;

		// First time to sent header down or resending glyphs
		SetWordValue(lpttfi->rgfGlyphDown, 0, CWGLYPHFLAGS);
		}

	    // select the font
	    WriteChannel(lpdv, CMD_SELECT_FONT_ID, lpsfdl->id);

	    lpdv->ctl.sFont = lpsfdl->id;
	    }

	RegisterFontUse(lpdv, lpsfdl->id);

	TTUnlockFont(lpsfdl);

	return TRUE;
	}

    // Case 2: soft fonts or printer fonts. Download the soft font, if needed
    sNewFont = lpFont ? GetFntInfo(lpFont, FNT_FONTID) : lpdv->iBestFont;

    RegisterFontUse(lpdv, sNewFont);

    if (lpdv->ctl.sFont == sNewFont)
	// the font has been selected and there is no need to re-select it.
	return !(lpdv->fErrMode & ERR_OVER_FONT_USE);

    // remember the last font selected for optimization purpose.
    lpdv->ctl.sFont = sNewFont;

    // download the font if needed.
    lpfm = (LPFONTMAP) GlobalLock(lpdv->hFontMap) + sNewFont;

    // check if this is a DeksJet duplicated font. If so, get to its base font.
    if (lpfm->rcID < 0)
	lpfm += lpfm->rcID;

    if ((lpfm->iFontType == SOFT_FONT) && !DownloadSoftFont(lpdv, lpfm))
	return FALSE;

    // send the command to select the font.
    if (!SelectTOSFont(lpdv, sNewFont, 1))
	{
	// this won't happen for DeskJet permutated fonts.

	// there is no selection cmd. Must use the download id to select.
	if (lpfm->iFontType == SOFT_FONT)
	    WriteChannel(lpdv, CMD_SELECT_FONT_ID, lpfm->u.SoftFont.idDown);
	}
    GlobalUnlock(lpdv->hFontMap);
    return TRUE;
}

//--------------------------*udUnSelectFont*------------------------------------//
// Function:	udUnSelectFont							//
//									      //
// Actions:	Unslects a lpFont - Works both for TT font and Resdent font   //
//									      //
// History:								      //
// Created:	10/30/90   -by- Lin Shaw [LinS] 			      //
// Modified:	11/19/90   by Zhanbing Wu [ZhanW]
//		    add the case lpFont == NULL: when called from TOSOut().
//		    If called from SendText(), 'lpFont' is not NULL.
//----------------------------------------------------------------------------//

void NEAR PASCAL udUnSelectFont(lpdv, lpFont)
LPDV	    lpdv;
LPFONTINFO  lpFont;
{
    BOOL    bInvalid;

    // nothing to do if TT fonts. Only SendText() can have True-type fonts.

    if (lpFont && (lpFont->dfType & TYPE_TRUETYPE))
	return;

    // for soft fonts, 'oUnselect' is always NOOCD, i.e. bInvalid = FALSE
    bInvalid = lpFont ?
		SelectTOSFont(lpdv, GetFntInfo(lpFont, FNT_FONTID), 0) :
		SelectTOSFont(lpdv, lpdv->iBestFont, 0);
    if (bInvalid)
	lpdv->ctl.sFont = -1;
}


BOOL NEAR PASCAL IsCharDown(lpttfi, cp)
LPTTFONTINFO lpttfi;
WORD	     cp;
{
    return lpttfi->rgfGlyphDown[cp/16] & (1 << (cp)%16);

}

BOOL NEAR PASCAL SetCharDown(lpttfi, cp)
LPTTFONTINFO lpttfi;
WORD	     cp;
{
    return lpttfi->rgfGlyphDown[cp/16] |= (1 << (cp)%16);
}

//--------------------------*DownLoadChar*------------------------------------//
// Function:	DownLoadChar						      //
//									      //
// Actions:	Incremental download of characters			      //
//
// History:								      //
// Created:	10/30/90   -by- Lin Shaw [LinS] 			      //
//----------------------------------------------------------------------------//

void NEAR PASCAL DownloadChars(lpdv, lpStr, count, lpFont)
LPDV	    lpdv;
LPSTR	    lpStr;
short	    count;
LPFONTINFO  lpFont;
{
    DWORD dwSize, dwMemSize;
    short width;
    BITMAPMETRICS bmm;
    CHARHEADER ch;
    short widthTT;
    register int i,j;
    LPDIBITS lpDst, lpSrc, lpBitmap;
    LPTTFONTINFO lpttfi;
    WORD cp;
    BOOL    fContext = 0;
    BYTE    mask;
    LPSFDL    lpsfdl;
    DWORD   dwRealMemSize = 0;

    if (!(lpsfdl = TTLockFont(lpdv, lpFont)))
	return;

    lpttfi = lpsfdl->lpTTFi;

    // compute width in bytes (rounded to next dword)

    width = 4 * ((lpFont->dfMaxWidth + 31) / 32);

    dwMemSize = (DWORD)width * lpFont->dfPixHeight;

    if (!(lpBitmap = GetMem(lpdv, dwMemSize)))
	goto exit_2;

    // we know we have enough mem

    ch.bFormat = 4;	    // LJ II Tech Ref 10-16
    ch.bDescriptorSize = 14;
    ch.bClass = 1;

    ch.bOrientation = (lpdv->fMDGeneral & MD_ROTATE_FONT_ABLE ||
			!(lpdv->fMode & PF_LANDSCAPE)) ? 0 : 1;
    ch.bDummy1 = 0;

    // NULL out the high byte
    cp = 0;

    for (; count; --count)
	{
	(BYTE)cp = *(BYTE FAR *)lpStr++;

	if (IsCharDown(lpttfi, cp))
	    continue;

	lpEngSetFontContext(lpFont,
		(ch.bOrientation? (WORD)900 : (WORD)0));

	if (!fContext)
	    {
	    // set Font Context once per string
	    WriteChannel(lpdv, CMD_SET_FONT_ID, lpsfdl->id);
	    fContext = TRUE;
	    }

	dwRealMemSize = lpEngGetGlyphBmp(lpdv->hDC, lpFont, cp, FD_QUERY_CHARIMAGE, lpBitmap, dwMemSize, &bmm);

	if (dwRealMemSize == -1)
	    {
	    // try the default font
	    dwRealMemSize = lpEngGetGlyphBmp(lpdv->hDC, lpFont, 0, FD_QUERY_CHARIMAGE, lpBitmap, dwMemSize, &bmm);
	    cp = 0;
	    }

	// was the buffer too small?  Play it safe, assume last scan line is
	// not included dwRealMemSize, just take the extent, do not bother to shift
	// to get the byte count
	if (dwRealMemSize + LOWORD(bmm.sizlExtent.x) >= dwMemSize)
	    {
	    // do real calculation
	    dwRealMemSize = (DWORD)(((LOWORD(bmm.sizlExtent.x) + 31) / 32) * 4)
			* LOWORD(bmm.sizlExtent.y);	// # of scanlines

	    if (dwRealMemSize > dwMemSize)
		{
		BITMAPMETRICS bmm2;

		DBMSG("Bad TrueType font metrics! Try EngGetGlyphBmp again.");
		FreeMem(lpdv);
		if (!(lpBitmap = GetMem(lpdv, dwRealMemSize)))
		    {
		    lpBitmap = GetMem(lpdv, dwMemSize);
		    continue;
		    }

		dwMemSize = dwRealMemSize;

		lpEngGetGlyphBmp(lpdv->hDC, lpFont, cp, FD_QUERY_CHARIMAGE,
			lpBitmap, dwMemSize, &bmm2);

		if (bmm2.sizlExtent.x != bmm2.sizlExtent.x ||
		    bmm2.sizlExtent.y != bmm2.sizlExtent.y)
			MessageBox(0, "Unidrv", "EngineGetGlyphBmp: Different BitmapMetrics",
				    MB_OK);

		}
	    }
	if (!cp)
	    // restore cp, in case this was a call to get the default char
	    (BYTE)cp = *(BYTE FAR *)(lpStr-1);

	ch.bContinuation = 0;
	ch.wLeftOffset = WHACKWORD(bmm.pfxOrigin.x.value);
	ch.wTopOffset = WHACKWORD(bmm.pfxOrigin.y.value);
	ch.wWidth = WHACKWORD(LOWORD(bmm.sizlExtent.x));
	ch.wHeight = WHACKWORD(LOWORD(bmm.sizlExtent.y));

	/* use the width in the width table.  This is because if the width in
	 * the width table is off (due to linear scaling vs. hinted rasterizing),
	 * we want to increment by the width in order to justify correctly.
	 * otherwise, it will be off.  If the widths are correct it'll be the
	 * same anyway.  Even if we end up using the default char, we want to
	 * advance by what we reported to the app
	 */
	ch.wDeltaX = WHACKWORD(4 * lpttfi->rgwWidths[cp - lpFont->dfFirstChar]);


	/* There is a slight difference between the HP download format of a
	 * bitmap and the TrueType bitmap: HP scanlines are byte-aligned and
	 * TrueType scanlines are dword-aligned.  Thus there are 0-3 extra
	 * bytes at the end of each scanline.
	 * Also, there are a couple of size-related problems.  The HP printer
	 * cannot accept more than 32K in a single download, and at 64k
	 * the bitmap will cross a segment boundary, possibly (probably) in
	 * the middle of a scanline.  <<sigh>>
	 */

	width = (LOWORD(bmm.sizlExtent.x) + 7) >> 3;
	widthTT = ((LOWORD(bmm.sizlExtent.x) + 31) / 32) * 4;

	if (width != widthTT)
	    {
	    lpDst = lpSrc = lpBitmap;

	    if (dwRealMemSize > 0x10000)
		// must check segment boundary
		for (j = 0; j < LOWORD(bmm.sizlExtent.y); j++)
		    {
		    if ((LONG)LOWORD(lpDst) + width > 0x10000
			|| (LONG)LOWORD(lpSrc) + width > 0x10000)
			{
			WORD k;

			for (k = 0; k < width; k++)
			    *lpDst++ = *lpSrc++;

			lpSrc += (widthTT - width);
			}
		    else
			{
			Copy(lpDst, lpSrc, width);
			lpDst += width;
			lpSrc += widthTT;
			}
		    }
	    else
		// fast code for smaller gliphs
		for (j = 0; j < LOWORD(bmm.sizlExtent.y); j++)
		    {
		    Copy(lpDst, lpSrc, width);
		    lpDst += width;
		    lpSrc += widthTT;
		    }
	    }

	// not multiple of 8, need to mask out unused last byte
	if (mask = bit_mask[LOWORD(bmm.sizlExtent.x) & 0x7])
	    {
	    lpSrc = lpBitmap + width - 1;
	    for (i = 0; i < LOWORD(bmm.sizlExtent.y); i++)
		{
		(*lpSrc) &= mask;
		lpSrc += width;
		}
	    }

	dwSize = (DWORD)(LOWORD(bmm.sizlExtent.y)) * width;

	lpsfdl->dwMem += dwSize;

	// add to amount downloaded ...
	lpdv->dlctl.dwFontMem += dwSize;

	if (lpdv->fErrMode & (ERR_OUT_OF_MEM | ERR_OVER_FONT_USE))
	    goto exit_1;

	if ((lpdv->dlctl.dwFontMem +
		(lpdv->fMDGeneral & MD_FONT_MEMCFG ? 0 : lpdv->dlctl.dwGrxMem))
	    > lpdv->dlctl.dwPhysMem)
	    {
	    lpdv->fErrMode |= ERR_OUT_OF_MEM;
	    goto exit_1;
	    }

	widthTT = lpdv->dlctl.cbBitmapCharDsc;
	WriteChannel(lpdv, CMD_SET_CHAR_CODE, cp);

	// special case for space character when TT rasterizer does not
	// give any bitmap
	if (!dwSize)
	    {
	    ch.wWidth = WHACKWORD(1);
	    ch.wHeight = WHACKWORD(1);
	    dwSize = 1;
	    *lpBitmap = 0;
	    }

	for (lpDst = lpBitmap; dwSize; lpDst += width)
	    {
	    /* must be a divisor of 64K less than 32k, so...
	     */
	    if (dwSize > 0x4000)
		width = 0x4000;
	    else
		width = dwSize;

	    dwSize -= width;

	    WriteChannel(lpdv, CMD_SEND_CHAR_DCPT, width+widthTT);

	    WriteSpoolBuf(lpdv, (LPSTR)&ch, widthTT);

	    WriteSpoolBuf(lpdv, lpDst, width);

	    ch.bContinuation = 1;
	    widthTT = 2;
	    }

	SetCharDown(lpttfi, cp);
	}

exit_1:

    FreeMem(lpdv);

exit_2:

    TTUnlockFont(lpsfdl);
}


//----------------------------------------------------------------------------//
// Function:	SetFntInfo()						   //
//									      //
// Actions:	Sets data in DriverInfo section of a physical font structure  //
//		or, the SOFTFONTINFO of a downloaded soft font.
//									      //
// Parameter:	lpFont	LPFONTINFO					      //
//		cmd	short:	determines which field of DriverInfo is to be //
//				set.					      //
//
// History:
// 4/30/90:	Created.  Lin Shaw
//
//----------------------------------------------------------------------------//

short FAR  PASCAL SetFntInfo(lpFont, cmd, data)
LPFONTINFO  lpFont;
WORD	    cmd;
WORD	    data;
{
    LPPFMEXTENSION  lppfme;
    LPDRIVERINFO    lpdi;

    // 02/06/91 ZhanW
    // both internal and external fonts have the same font info structure

    lppfme = (LPPFMEXTENSION)((LPSTR)lpFont + sizeof(PFMHEADER) +
	    (lpFont->dfPixWidth?
	    0:
	    (lpFont->dfLastChar - lpFont->dfFirstChar + 2) * sizeof(short)));

    lpdi = (LPDRIVERINFO) ((LPSTR) lpFont + lppfme->dfDriverInfo);

    switch(cmd)
    {
    case FNT_TRANSTAB:
	lpdi->sTransTab = data;
	break;

    case FNT_FONTID:
	lpdi->sFontID = data;
	break;

    case FNT_YADJUST:
	lpdi->sYAdjust = data;
	break;

    case FNT_YMOVED:
	lpdi->sYMoved = data;
	break;
    }
    return TRUE;
}

//----------------------------------------------------------------------------//
// Function:	GetFntInfo()						      //
//									      //
// Actions:	Retrives data from DriverInfo section from a physical font    //
//		structure; or, if the font is a downloaded soft font,
//		retrieve the corresponding information in SOFTFONTINFO
//		structure.						      //
//									      //
// Parameter:	lpFont	LPFONTINFO					      //
//		cmd	short:	determines which field of DriverInfo is to be //
//				retrieved.				      //
//
// Histroy:
//----------------------------------------------------------------------------//

short FAR  PASCAL GetFntInfo(lpFont, cmd)
LPFONTINFO  lpFont;
WORD	    cmd;
{
    LPPFMEXTENSION  lppfme;
    LPDRIVERINFO    lpdi;

    if (lpFont->dfType & TYPE_TRUETYPE)
	return 0;

    // 02/06/91 ZhanW
    // both internal and external fonts have the same font info structure

    lppfme = (LPPFMEXTENSION)((LPSTR)lpFont + sizeof(PFMHEADER) +
	    (lpFont->dfPixWidth?
	    0:
	    (lpFont->dfLastChar - lpFont->dfFirstChar + 2) * sizeof(short)));

    lpdi = (LPDRIVERINFO) ((LPSTR) lpFont + lppfme->dfDriverInfo);

    switch(cmd)
    {
    case FNT_FONTID:
	return lpdi->sFontID;

    case FNT_YMOVED:
	return lpdi->sYMoved;

    case FNT_YADJUST:
	return lpdi->sYAdjust;

    case FNT_FCAPS:
	return lpdi->fCaps;

    case FNT_TRANSTAB:
	return lpdi->sTransTab;

    case FNT_SHIFT:
	return lpdi->sShift;
    }
}

//----------------------------------*FilterChar*-------------------------------//
// Function: FilterChar
//
// Action:  Filter out unprintable characters
//	    replace unprintable characters with default character
//----------------------------------------------------------------------------//

VOID FAR PASCAL FilterChar(lpStr, n, lpFont)
LPSTR	    lpStr;
short	    n;
LPFONTINFO  lpFont;
{
    register BYTE ch;
    register BYTE chDefault;

    chDefault = lpFont->dfFirstChar + lpFont->dfDefaultChar;

    for (; n; --n, lpStr++)
	{
	ch = *lpStr;

	if (ch < lpFont->dfFirstChar || ch > lpFont->dfLastChar)
	//  || ch > 0x7E && ch < 0xa0)
		*lpStr = chDefault;
	}
}


//--------------------------*OutputChar*--------------------------------------//
// Function:	OutputChar						     //
//									     //
// Action:	Output 'n' characters pointed to by lpStr.  Translation is   //
//		done just before the characters are sent to the printer      //
//
// History:	ZhanW	Wrote it
//		LinS	12/12/90 Fix bug in chFirst declared char incorrectly
//---------------------------------------------------------------------------//

VOID NEAR PASCAL OutputChar(lpdv, lpStr, n)
LPDV	lpdv;
LPSTR	lpStr;
short	n;
{
    short i;
    register LPTRANSTAB lpctt;
    HANDLE  hResCTT;

//  hResCTT = lpdv->hCurrentCTT == NULL ? lpdv->hDefaultCTT : lpdv->hCurrentCTT;

    hResCTT = lpdv->hCurrentCTT;

    // lock was successful
    if (hResCTT && (lpctt = (LPTRANSTAB)LockResource(hResCTT)))
	{
	register BYTE	 chFirst;
	BYTE	ch1, ch2;

	chFirst = lpctt->chFirstChar;
	switch(lpctt->wType)
	    {
	    case CTT_WTYPE_COMPOSE:
		for (i = 0; i < n; i++, lpStr++)
		    if ((BYTE)*lpStr >= chFirst && (BYTE)*lpStr <= lpctt->chLastChar)
			{
			LPSHORT   lpOffset;

			lpOffset = (LPSHORT)&(lpctt->uCode.psCode[(BYTE)*lpStr - chFirst]);
			WriteSpoolBuf(lpdv, (LPSTR)lpctt + *lpOffset,
				      *(lpOffset + 1) - *lpOffset);
			}
		    else
			// no translation
			WriteSpoolBuf(lpdv, lpStr, 1);
		break;

	    case CTT_WTYPE_DIRECT:  // one-to-one mapping
		for (i = 0; i < n; i++)
		    if ((BYTE)lpStr[i] >= chFirst && (BYTE)lpStr[i] <= lpctt->chLastChar)
			lpStr[i] = lpctt->uCode.bCode[(BYTE)(lpStr[i]) - chFirst];
		WriteSpoolBuf(lpdv, lpStr, n);
		break;

	    case CTT_WTYPE_PAIRED:  // one-to-two mappping
		for (i = 0; i < n; i++, lpStr++)
		    if ((BYTE)*lpStr >= lpctt->chFirstChar &&
			(BYTE)*lpStr <= lpctt->chLastChar)
			{
			// first, try to use cursor push/pop escapes to
			// overlay the 2 characters. If they are not
			// available, try the backspace. If it doesn't exist
			// either, ignore the second character.
			// CHANGED (04/24/91): to be able to use original
			// HPPCL's font width tables and CTT's directly,
			// we must print paired chars in the same way ---
			// the width of an extended char is that of the first
			// character.
			ch1 = lpctt->uCode.bPairs[(BYTE)*lpStr - chFirst][0];
			ch2 = lpctt->uCode.bPairs[(BYTE)*lpStr - chFirst][1];

			WriteSpoolBuf(lpdv, (LPSTR)&ch1, 1);
			if (ch2)
			    {
			    WriteChannel(lpdv, CMD_CM_PUSH_POS);
			    if (WriteChannel(lpdv, CMD_CM_BS) != NOOCD)
				WriteSpoolBuf(lpdv, (LPSTR)&ch2, 1);
			    // restore the cursor right to the first char.
			    WriteChannel(lpdv, CMD_CM_POP_POS);
			    }
			// NOTE: if a printer does not have the cursor
			// push/pop commands, then the width of an extended
			// char must be that of the *second* char.
			}
		    else
			// no translation
			WriteSpoolBuf(lpdv, lpStr, 1);
		break;

	    default:
		DBMSG("UNIDRV: Undefineded tranlation table format.\n");
		break;
	    }
	UnlockResource(hResCTT);
	}
    else
	// no translation table
	WriteSpoolBuf(lpdv, lpStr, n);
}

//--------------------------*LoadCTT*-------------------------------------------
// Action:  load the character translation table and return the handle to
//	    the resource. If the resource doesn't exist or other errors
//	    occur, return NULL.
//
// Parameters:
//	    lpdv    LPDV    physical device descriptor.
//	    sCTTid  short   resource id # of the CTT. If zero, return NULL.
//			    If negative, the CTT is in the mini driver.
//			    Otherwise, it's in the unidrv.
//
//  History:	ZhanW	    Created
//		12/5/90     LinS - Change of interface:
//			    Negative ==> Use Unidrv's CTT.
//			    Positive ==> Use Minidrv's CTT.
//		04/10/91    ZhanW
//			    return the handle from FindResource() instead
//			    if from LoadResource().
//------------------------------------------------------------------------------

HANDLE FAR PASCAL LoadCTT(lpdv, sCTTid)
LPDV	lpdv;
short	sCTTid;     // 0 means there is no translation.
{
#if 0
    // only try to load in a new ctt if it is not already the default one
    if (sCTTid != lpdv->sCTTid)
#endif
    if (sCTTid != 0 && lpdv)
	{
	if (sCTTid > 0)
	    // get the CTT from the mini driver's resources
	    return  LoadData(lpdv->hMd, sCTTid, RC_TRANSTAB);
	else if (sCTTid < 0)
	    // get the CTT from the unidrv's resources
	    return LoadData(lpdv->hUnidrv, -sCTTid, RC_TRANSTAB);
	}

    return NULL;
}


//----------------------*SelectCTT*----------------------------------------------
// Action: select the current character translation table (CTT).
//
// Side Effects:
//	Update 'lpdv->sCTTid' and 'lpdv->hCurrentCTT' to be the current CTT.
//	Free the old CTT resource as needed.
//------------------------------------------------------------------------------

VOID NEAR PASCAL SelectCTT(lpdv, sCTTid)
LPDV	lpdv;
short	sCTTid;     // 0 means using the default CTT specified in MODELDATA
{
    if (!sCTTid)  // use the default CTT
	sCTTid = lpdv->sDefCTTid;

    if (sCTTid != lpdv->sCTTid)
	{
	// first, free the old CTT resource.
	if (lpdv->hCurrentCTT && lpdv->hCurrentCTT != lpdv->hDefaultCTT)
	    FreeResource(lpdv->hCurrentCTT);
	if (sCTTid == lpdv->sDefCTTid)
	    lpdv->hCurrentCTT = lpdv->hDefaultCTT;
	else
	    lpdv->hCurrentCTT = LoadCTT(lpdv, sCTTid);

	lpdv->sCTTid = sCTTid;
	}
}

//-------------------------*DownloadSoftFont*-----------------------------------
// Action: download the given soft font.
//
//------------------------------------------------------------------------------

BOOL NEAR PASCAL DownloadSoftFont(lpdv, lpfm)
LPDV	    lpdv;
LPFONTMAP   lpfm;
{
    char    szDLFileName[MAX_FILE_PATHNAME];
    LPDLCTL lpdlctl;
    int     hDLfile, length;
    LPSFDL  lpsfdl;
    DWORD   dwSize;
    BOOL    status = FALSE;
    LPSTR   lpBuf;

    // return immediately if this is a permanent soft font.
    if (!lpfm->u.SoftFont.aDLFileName)
	return TRUE;

    // check if this font has been downloaded.
    if (DL_IsFontDown(lpdv, lpfm->u.SoftFont.idDown))
	return TRUE;

    if (!GlobalGetAtomName(lpfm->u.SoftFont.aDLFileName, szDLFileName,
			   sizeof(szDLFileName)))
	return FALSE;

    if ((hDLfile = _lopen(szDLFileName, OF_READ | OF_SHARE_DENY_WRITE)) < 0)
	return FALSE;

    // figure out the size of this download file.
    dwSize = _llseek(hDLfile, 0, 2);
    if (((DWORD)lpfm->u.SoftFont.wMem16 << 4) < dwSize)
	dwSize = (DWORD)lpfm->u.SoftFont.wMem16 << 4;

    lpdlctl = &lpdv->dlctl;

    if (lpsfdl = DL_AddFont(lpdv))
	{
	lpdlctl->sNumAlreadyDown++;
	// remember we tried to download this font.
	lpsfdl->id    = lpfm->u.SoftFont.idDown;
	lpsfdl->dwMem = dwSize;
	lpsfdl->iPage = lpdv->ctl.iPage;
	lpsfdl->aTTFont  = NULL;
	lpsfdl->hTTFi  = NULL;
	lpsfdl->lpTTFi = NULL;
	}

    // increment the total printer memory used
    lpdlctl->dwFontMem += dwSize;

    // there is 2KB memory overhead for each font downloaded
    // (based on HP laser printers).
    // 1/31/92 - Expect this to be part of dwMemUsage.
    // lpdlctl->dwFontMem += 2048;

    if (lpdv->fErrMode & (ERR_OUT_OF_MEM | ERR_OVER_FONT_USE))
	goto exit;

    if ((lpdlctl->dwFontMem +
	     (lpdv->fMDGeneral & MD_FONT_MEMCFG ? 0 : lpdlctl->dwGrxMem))
	 > lpdlctl->dwPhysMem )
	{
	lpdv->fErrMode |= ERR_OUT_OF_MEM;
	goto exit;
	}

    // check if there is a limit on the # of soft fonts downloaded.
    // NOTE: the execution reaches this point only if ERR_OUT_OF_MEM
    // is not set. That is, 'sNumDownFonts' is the # of soft/TT fonts
    // actually downloaded PLUS 1.
#if 0
    if (lpdlctl->sNumAlreadyDown > lpdlctl->sMaxDownFonts)
	{
	// delete a font not used on this page, if possible.
	if (!DL_DeleteFont(lpdv))
	    goto exit;
	}
#endif

    // associate an ID with the soft font to be downloaded. It might be
    // used later for font management (selection, deletion, etc.)
    WriteChannel(lpdv, CMD_SET_FONT_ID, lpfm->u.SoftFont.idDown);

    // download the font.
//  SendFontData(lpdv, hDLfile);

    if (lpBuf = GetMem(lpdv, DL_BLOCK_SIZE))
	{
	_llseek(hDLfile, 0, 0);
	do  {
	    length = _lread(hDLfile, lpBuf, DL_BLOCK_SIZE);
	    if (length > 0)
		WriteSpoolBuf(lpdv, lpBuf, length);
	    } while (length == DL_BLOCK_SIZE);

	FreeMem(lpdv);

	status = TRUE;
	}

exit:
    _lclose(hDLfile);
    return status;
}

#if 0
// LinS 1/31/92 - Use GetMem.
//-----------------------------*SendFontData*---------------------------------
// Action: transmit the data in the font's downloading file to the spooler.
//	   This routine is created in order to reduce the stack frame of
//	   DownloadSoftFont().
//----------------------------------------------------------------------------

VOID NEAR PASCAL SendFontData(lpdv, hDLfile)
LPDV	lpdv;
int	hDLfile;
{
    int     length;
    handle  hBuf;
    LPSTR   lpBuf;

    _llseek(hDLfile, 0, 0);
    while ((length = _lread(hDLfile, szBuffer, DL_BLOCK_SIZE)) == DL_BLOCK_SIZE)
	WriteSpoolBuf(lpdv, szBuffer, DL_BLOCK_SIZE);

    // download the last block
    WriteSpoolBuf(lpdv, szBuffer, length);
}
#endif


// returns TrueType font info associated with one physical font.
// note that multiple lpFonts may be associated with one TrueType font
// info.  For example, two lpFonts with same font metrics except for
// underline attributes would point to the same TrueType Font Info.

LPSFDL FAR PASCAL TTLockFont(lpdv, lpFont)
LPDV	    lpdv;
LPFONTINFO  lpFont;
{
    LPSFDL	 lpsfdl;
    ATOM	 aTTFont;
    short	 n = 0;
    char	 rgchFace[64];

//  if (!(aTTFont = lpFont->dfBitsOffset))
	{
	// fix up face name to differentiate orientation, weight, italic
	if (!(lpdv->fMDGeneral & MD_ROTATE_FONT_ABLE))
	    rgchFace[n++] = lpdv->fMode & PF_LANDSCAPE? 'L': 'P'; // separator

	n += itoa(&rgchFace[n], lpFont->dfPixHeight);
	rgchFace[n++] = 'h';	    // separator
	n += itoa(&rgchFace[n], lpFont->dfAvgWidth);
	rgchFace[n++] = 'w';	    // separator
	n += itoa(&rgchFace[n], lpFont->dfWeight);
	if (lpFont->dfItalic)
	    rgchFace[n++] = 'i';
	lstrcpy(&rgchFace[n], (LPSTR)lpFont + lpFont->dfFace);
	if (!(aTTFont = GlobalFindAtom(rgchFace)))
	    aTTFont = -1;
	}

    // Has this truetype font been cached?
    if (!(lpsfdl = DL_GetSFDL(lpdv, aTTFont)))
	{
	if (lpsfdl = DL_AddFont(lpdv))
	    {
	    lpsfdl->id = 0;
	    lpsfdl->dwMem  = 0;
	    lpsfdl->iPage  = 0;
	    lpsfdl->aTTFont = GlobalAddAtom(rgchFace);
	    lpsfdl->hTTFi = GlobalAlloc(GMEM_MOVEABLE,	sizeof(TTFONTINFO));
	    lpsfdl->lpTTFi = (LPTTFONTINFO) GlobalLock(lpsfdl->hTTFi);
	    lpsfdl->lpTTFi->fType = 0;
	    }
	}

    return lpsfdl;
}

VOID FAR PASCAL TTUnlockFont(lpsfdl)
LPSFDL lpsfdl;
{
    GlobalUnlock(lpsfdl->hTTFi);
}


//------------------------*TTBitmap*-------------------------------------------
// Action: Determine if this TrueType font should be put in Bitmap.
//	   When does TT font get put in bitmap?
//	   - lpdv->fMode & PF_BMPTT is set.
//	   - exceed number device fonts on page && scalefactor != 0.
// Note:   lpFont must be a TT font...
//
// Return: True - put TT in bitmap
//	   False - should download this TT font
//
// Histroy:
//	    LinS    7/3/91  Wrote it
//-----------------------------------------------------------------------------

BOOL NEAR PASCAL TTBitmap(lpdv, lpFont)
LPDV	lpdv;
LPFONTINFO lpFont;
{
    LPFONTCOUNT  lpfc;
    LPINT	 lpFontIDs;
    short	 i;
    short	 sFont;
    LPSFDL	 lpsfdl;

    // force truetype in bitmap

    if (lpdv->iType != BM_DEVICE || lpdv->fMode & PF_BMPTT)
	return TRUE;

    lpfc = &lpdv->fc;
    // never put truetype in bitmap if there is no firmware limit

    if (lpfc->sPrinterMax >= 0x8000 && lpdv->dlctl.sMaxDownFonts >= 0x8000)
	return FALSE;

    // get the DownLoadID of the TTFont

    lpsfdl = TTLockFont(lpdv, lpFont);
    sFont = lpsfdl->id;
    TTUnlockFont(lpsfdl);

    if (sFont == 0)
	// a new font
	{
	if (lpdv->dlctl.sNumAlreadyDown >= lpdv->dlctl.sMaxDownFonts)
	    {
	    // at job limit, can we put it in graphics band?
	    if (!lpdv->Resolution.ptScaleFac.x && !lpdv->Resolution.ptScaleFac.y)
		    // can this font be put in bitmap
		return TRUE;

	    return FALSE;
	    }

	// Not at job limit yet, fall through to test for page limit
	}

    // already at printer's page limit
    if (lpfc->iUsed >= lpfc->sPrinterMax)
	{
	// see if this font as been used in this page already
	if (sFont != 0)
	    {
	    lpFontIDs = (LPINT)lpfc->lpEntry;

	    // this font has been used on this page already, do not put in bitmap
	    for (i = lpfc->iUsed - 1; i >= 0; i--)
		if (lpFontIDs[i] == sFont)
		    return FALSE;
	    }

	if (!lpdv->Resolution.ptScaleFac.x && !lpdv->Resolution.ptScaleFac.y)
		// can this font be put in bitmap?
	    return TRUE;
	}

    return FALSE;
}


//------------------------*RegisterFontUse*------------------------------------
// Action: register the use of the given font. Return TRUE if this font
//	   has been used on this page or its usage does not cause exceeding
//	   the limit on the # of fonts allowed on a page. Otherwise,
//	   return FALSE.
//
// Side Effect:
//	Update lpdv->ctl.hFontsUsed list and increment lpdv->ctl.sNumFontsUsed.
//-----------------------------------------------------------------------------

VOID NEAR PASCAL RegisterFontUse(lpdv, sFont)
LPDV	lpdv;
short	sFont;	// font id. For non-TT fonts, this is the font's index in
		// FONTMAP array. For TT fonts, this is its id.
{
    LPFONTCOUNT  lpfc  = &lpdv->fc;
    LPINT   lpFontIDs;
    short   i;

    if (lpfc->sPrinterMax >= 0x8000)	// no limit
	return;

    // stop registering TrueType fonts if already over font limit
    if ((lpdv->fErrMode & ERR_OVER_FONT_USE) &&  sFont > lpdv->nFonts)
	return;

    lpFontIDs = (LPINT)lpfc->lpEntry;

    for (i = lpfc->iUsed - 1; i >= 0; i--)
	if (lpFontIDs[i] == sFont)
	    break;

    if (i < 0)
	{
	// a new font for this page.
	// check if there is still empty entry in the list.
	if (lpfc->iUsed >= lpfc->sEntry)
	    {
	    // grow the list
	    GlobalUnlock(lpfc->hEntry);
	    lpfc->sEntry += CFONTENTRY;
	    lpfc->hEntry = GlobalReAlloc(lpfc->hEntry, lpfc->sEntry * sizeof(short),
			  GMEM_MOVEABLE);
	    lpFontIDs = (LPINT) GlobalLock(lpfc->hEntry);
	    }

	lpFontIDs[lpfc->iUsed++] = sFont;

	if (lpfc->iUsed > lpfc->sPrinterMax)
	    lpdv->fErrMode |= ERR_OVER_FONT_USE;
	}

}

//----------------------------*DL_IsFontDown*-----------------------------------
// Action: Return TRUE if the given font is already downloaded. Meanwhile,
//	   adjust the list to make it in LRU order with the oldest at index 0.
//	   This function also returns TRUE if ERR_OVER_FONT_DL flag is set.
//------------------------------------------------------------------------------

BOOL NEAR PASCAL DL_IsFontDown(lpdv, idFont)
LPDV	lpdv;
short	idFont;
{
    short   i, j;
    LPDLCTL lpdlctl = (LPDLCTL)&lpdv->dlctl;
    LPSFDL  lpsfdl = (LPSFDL)lpdlctl->lpDownFontList;

    // if we have already exceeded the soft font downloading limit, then
    // there is no need to attempt to download or track of memory use
    // because this page is failed and there is no chance to replay it.
    // Return TRUE to force the printer to choose a best-match font. Maybe
    // this font has been already downloaded to the printer.
//  if (lpdv->fErrMode & (ERR_OVER_FONT_DL | ERR_FATAL_OVER_FONT_USE))
    if (lpdv->fErrMode & ERR_OVER_FONT_USE)
	return TRUE;

    //The LRU item is at the list head.
    for (i = lpdlctl->sNumDownFonts - 1; i >= 0; i--)
	if (lpsfdl[i].id == idFont)
	    break;
    if (i >= 0)
	{
	SFDL	tmp = lpsfdl[i];

	// already downloaded. Update the page #.
	tmp.iPage = lpdv->ctl.iPage;

	// update the list so that the LRU item is at the list head.
	for (j = i + 1; j < lpdlctl->sNumDownFonts; j++)
	    lpsfdl[j - 1] = lpsfdl[j];
	lpsfdl[j - 1] = tmp;

	return TRUE;
	}
    else
	return FALSE;

}

//--------------------------*DL_AddFont*---------------------------------------
// Action: add a new entry for the newly downloaded font. Note that when
//	downloading TT fonts, check for ERR_OVER_FONT_USE flag first. If
//	it is set, do not download the font and there is no need to cal
//	this function because even if we replay this page, we will print
//	all TT fonts as bitmaps.
//------------------------------------------------------------------------------

LPSFDL NEAR PASCAL DL_AddFont(lpdv)
LPDV	lpdv;
{
    LPDLCTL lpdlctl = &lpdv->dlctl;

    // check if we still have room in the list
    if (lpdlctl->sNumDownFonts >= lpdlctl->sMaxDLSlots)
	{
	// expand the list for tracking TT fonts
	lpdlctl->sMaxDLSlots += DOWN_FONT_UNIT;
	GlobalUnlock(lpdlctl->hDownFontList);
	lpdlctl->hDownFontList = GlobalReAlloc(lpdlctl->hDownFontList,
		      lpdlctl->sMaxDLSlots * sizeof(SFDL), GMEM_MOVEABLE);
	lpdlctl->lpDownFontList = GlobalLock(lpdlctl->hDownFontList);
	}

    // new item is added at the list tail --- the most recently downloaded.
    return &((LPSFDL)(lpdlctl->lpDownFontList))[lpdlctl->sNumDownFonts++];
}

//------------------------*DL_DeleteFont*---------------------------------------
// Action: return TRUE if we can successfully delete a font. This font
//	cannot be on the current page.
//
//------------------------------------------------------------------------------

BOOL NEAR PASCAL DL_DeleteFont(lpdv)
LPDV	lpdv;
{
    LPSFDL  lpsfdl = (LPSFDL)lpdv->dlctl.lpDownFontList;
    short   j;

    if (lpsfdl->iPage < lpdv->ctl.iPage)
	{
	if (lpsfdl->id)
	    {
	    WriteChannel(lpdv, CMD_SET_FONT_ID, lpsfdl->id);
	    WriteChannel(lpdv, CMD_DEL_FONT);
	    }

	if (lpsfdl->aTTFont)
	    GlobalDeleteAtom(lpsfdl->aTTFont);

	if (lpsfdl->hTTFi)
	    {
	    GlobalUnlock(lpsfdl->hTTFi);
	    GlobalFree(lpsfdl->hTTFi);
	    }

	// remove it from the list
	Copy((LPSTR)lpsfdl, (LPSTR)&lpsfdl[1], lpdv->dlctl.sNumDownFonts - 1);
	lpdv->dlctl.sNumDownFonts--;
	// do not reclaim the printer memory
	return TRUE;
	}
    else
	{
	// we cannot delete any font downloaded.
//	lpdv->fErrMode |= ERR_OVER_FONT_DL;
	lpdv->fErrMode |= ERR_OVER_FONT_USE;
	return FALSE;
	}
}

//----------------------------*DL_GetSFDL*--------------------------------------
// Action: Return the download font id corresponding to the given font atom.
//	   If there is no matching atom in the downloading list, return 0.
//
//------------------------------------------------------------------------------

LPSFDL NEAR PASCAL DL_GetSFDL(lpdv, aTTFont)
LPDV	lpdv;
ATOM	aTTFont;
{
    short   i;
    short   n;
    LPSFDL  lpsfdl = (LPSFDL)lpdv->dlctl.lpDownFontList;

    n = lpdv->dlctl.sNumDownFonts;

    for (i = n - 1; i >= 0; i--)
	if (lpsfdl[i].aTTFont == aTTFont)
	    break;

    if (i >= 0)
	{
	if (i != n - 1)
	    {
	    SFDL    tmp = lpsfdl[i];

	    Copy((LPSTR)&lpsfdl[i], (LPSTR)&lpsfdl[i+1], sizeof(SFDL) * (n - i - 1));
	    lpsfdl[n - 1] = tmp;
	    }
	return &lpsfdl[n - 1];
	}

    // didn't find the matching font atom.
    return 0;
}

//-------------------------------*DL_FreeFontData*------------------------------
// Action: Free the memory taken up by the font data in the list.
//
//------------------------------------------------------------------------------

VOID FAR PASCAL DL_EraseDLFontList(lpdlctl)
LPDLCTL lpdlctl;
{
    LPSFDL  lpsfdl;
    short   i;

    lpsfdl = (LPSFDL)lpdlctl->lpDownFontList;
    for (i = lpdlctl->sNumDownFonts - 1; i >= 0; i--)
	{
	if (lpsfdl->aTTFont)
	    GlobalDeleteAtom(lpsfdl->aTTFont);

	if (lpsfdl[i].hTTFi)
	    {
	    GlobalUnlock(lpsfdl[i].hTTFi);
	    GlobalFree(lpsfdl[i].hTTFi);
	    }
	}
    lpdlctl->sNumDownFonts = 0;
    lpdlctl->sNumAlreadyDown = 0;
}
