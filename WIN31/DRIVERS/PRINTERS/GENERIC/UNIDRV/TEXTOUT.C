//----------------------------------------------------------------------------//
// Filename:	Textout.c						      //
//									      //
// Module Name: TEXTOUT 						      //
//	Hardware and software text manipulation routines		      //
//	This file contains top level routines.	See TOS.c for Serial printer  //
//	and fontutil.c for low level support routines.			      //
//									      //
// GDI interface routines in this segment are:				      //
//	StrBlt()	For backward support				      //
//	ExtTextOut()							      //
//	GetCharWidth()	Moved to charwdth.c 10/29/90 LinS.		      //
//									      //
// Shared subroutines defined in this segment are:			      //
//	All subroutines are moved to fontutil.c  10/30/90 LinS
//	CopyFont()	Called by BuildFontMapTable from Enable.c	      //
//	GetFntInfo()							   //
//	SetFntInfo()							   //
//	udSelectFont()	  Called by chLineOut in PQ.c				//
//	FilterChar()	Possible call back function			      //
//									      //
// Local subroutines defined in this segment are:			      //
//	chPosition	Called ExtTextOut				      //
//	bmTextOut()	Possible call back function			      //
//									      //
//  Author: Lin Shaw [LinS]						      //
//	4/1/90 Created - Lin Shaw [LinS]				      //
//									      //
//  Copyright (c) 1990 Microsoft Corporation				      //
//----------------------------------------------------------------------------//

#include "generic.h"

#define WHITENESS	    (DWORD)0x00FF0062 /* dest = WHITE			 */

//#define ETO_OPAQUE	      0x0002
//#define ETO_CLIPPED	      0x0004

//----------------------------------------------------------------------------//
// Function:	GLSTRBLT()						      //
//									      //
// Actions:	This is a GDI interface call to output a character string or  //
//		to retrieve length of a string.  It has been replaced by      //
//		GlExtTextOut call.  It is provided here for backwords	      //
//		compatibility.						      //
// History:								      //
// Created:	4 - 1 - 90 -by- Lin Shaw [LinS] 			      //
//		5/23/90 If count == 0, do nothing, return		      //
//----------------------------------------------------------------------------//

long far PASCAL GlStrBlt(lpdv, x, y, lpCR, lpStr, count, lpFont, lpDrawMode, lpXForm)
LPDV	lpdv;
short	x;
short	y;
LPRECT	lpCR;
LPSTR	lpStr;
short	count;
LPFONTINFO lpFont;
LPDRAWMODE lpDrawMode;	// includes background mode and bkColor
LPTEXTXFORM lpXForm;
{
    LPSHORT lpWidth;

#if 0
    if (count == -1)
	// raster font //
	if (lpFont->dfPitchAndFamily & 0x1)
	    {
	    lpWidth = (LPSHORT) ((LPBMF)lpFont)->bmfe.dfCharOffset;
	    return lpWidth[(*lpStr - lpFont->dfFirstChar) * 3];
	    }
	else
	    return lpFont->dfAvgWidth;

#endif
    if (count == 0)
	return 0;

    return GlExtTextOut(lpdv, x, y, lpCR, lpStr, count, lpFont, lpDrawMode,
		lpXForm, NULL, NULL, 0);
}

//----------------------------------------------------------------------------//
// Function:	GlExtTextOut()						      //
//									      //
// Actions:	This is a GDI interface call to output a character string or  //
//		to obtain string width information with or without text       //
//		justifiction.						      //
//									      //
// Parameters:	lpdv	    LPDV:	Pointer to physical device.	      //
//		x	    short:	x location to place the string	      //
//		y	    short:	y location to place the string	      //
//		lpCR	    LPRECT:	Clipping rectangle, only characters   //
//					within this rectangle is printed      //
//		lpStr	    LPSTR:	string itself			      //
//		count	    short:	Number of characters pointed to by    //
//					lpStr				      //
//		lpFont	    LPFONTINFO: Physical font info		      //
//		lpDrawMode  LPDRAWMODE: Provides text justification and       //
//					text color info 		      //
//		lpXForm LPTEXTXFORM:	Text tranformation, bold, italic,     //
//					underline			      //
//		lpWidths    LPSHORT	vector of shorts to replace hardware  //
//					width				      //
//		lprcOpaq    LPRECT	Rectangle coordinate to opaque out    //
//		options     WORD	determines how lpCR and lprcOpaq      //
//					should be combined		      //
//									      //
// NOTE: all the measurements (x, y, lpCR, lpWidths) are given in the
//	resolution units of the current band. There are 3 possibilities:
//	case 1. text-only band: the scaling factor reported to GDI is 0
//		and therefore everything is in text units. Bitmap fonts
//		are bypassed in this band.
//	case 2. graphics-only band: the scale factor is not zero and
//		everything is in graphics units. Bitmap fonts are processed
//		but device fonts are bypassed.
//	case 3. mixed text/graphics band: this implies that the scale factor
//		is zero and therefore the text units are the same as the
//		graphics units.
//----------------------------------------------------------------------------//

long far PASCAL GlExtTextOut(lpdv, x, y, lpCR, lpStr, count, lpFont,
			lpDrawMode, lpXForm, lpWidths, lprcOpaq, options)
LPDV	    lpdv;
short	    x;
short	    y;
LPRECT	    lpCR;
LPSTR	    lpStr;
short	    count;
LPFONTINFO  lpFont;
LPDRAWMODE  lpDrawMode;
LPTEXTXFORM lpXForm;
LPSHORT     lpWidths;
LPRECT	    lprcOpaq;
WORD	    options;
{
    RECT    rcClip, rcOpaq;
    long    size;
    short   xExt;
    short   fUpdateDM;
    LPSHORT lpWidthOut, lpWidthRel;
    LPSTR   lpBuf;
    short   i;
    short   shiftv;
    BOOL    bTTBitmap = FALSE;
    HANDLE  hStr = 0;
    char    rgchTmp[CCHSPOOL];


    if (count > 0 && (lpFont->dfType & TYPE_TRUETYPE))
	{
	bTTBitmap = TTBitmap(lpdv, lpFont);
	if (bTTBitmap &&
	    // need to simulate strikeout and underline
	    (lpFont->dfBitsOffset & (TO_TT_UL | TO_TT_SO)))
	    SimulateUnderline(lpdv, x, y, lpCR, lpStr, count, lpFont,
			lpDrawMode, lpXForm, lpWidths, lprcOpaq, options);
	}

    // bitmap font or device realized truetype in bitmap
    if (!(lpFont->dfType & TYPE_DEVICE) || lpdv->iType != BM_DEVICE ||
	bTTBitmap)
	{
	if (count >= 0)
	    if (lpdv->iType == BM_DEVICE)
		if (lpdv->fMode & PF_ENUM_GRAPHICS)
		    {
		    // this is either a graphics-only band or a
		    // mixed band. In both cases, "lpCR" and "lprcOpaq"
		    // are in graphics units. So we can apply the band's
		    // offset (in graphics units) directly.
		    if (lpdv->ctl.ptOffset.x || lpdv->ctl.ptOffset.y)
			{
			lpCR = OffsetClipRect(lpCR, &rcClip, lpdv->ctl.ptOffset.x, lpdv->ctl.ptOffset.y);

			if (lpCR && IsRectEmpty(lpCR))
			    return 0;

			lprcOpaq =
			    OffsetClipRect(lprcOpaq, &rcOpaq, lpdv->ctl.ptOffset.x, lpdv->ctl.ptOffset.y);

			y -= lpdv->ctl.ptOffset.y;
			x -= lpdv->ctl.ptOffset.x;
			}
		    lpdv->fMode |= PF_ANYGRX_BAND;
		    }
		else
		    {
		    // bypass graphics output calls if this is a text-only band.
		    lpdv->fMode |= PF_ANYGRX_PAGE;

		    // text only band
		    return 0;
		    }

	// must be truetype in graphics
	if (lpdv->iType == BM_DEVICE && lpFont->dfType & TYPE_DEVICE)
	    {
	    return lpEngExtTextOut(lpdv->hDC, (LPBITMAP)((LPSTR)lpdv + lpdv->oBruteHdr),
		    x, y, lpCR, lpStr, count, lpFont,
		    lpDrawMode, lpXForm, lpWidths, lprcOpaq, options);
	    }
	else
	    return bmTextOut(lpdv, x, y, lpCR, lpStr, count, lpFont,
			lpDrawMode, lpXForm, lpWidths, lprcOpaq, options);
	}


    // set up clipping and opaque rectangles
    if (count >= 0)
	{
	register LPCTL lpctl = &lpdv->ctl;

	// determine the current physical band.
	// Keep "rcClip" in the resolution units of the current band,
	// be it text units or graphics units.
	if (lpctl->sBand == 1 && (lpdv->fMode & PF_SEPARATE_TEXT))
	    // set it to the whole-page text band (in text units).
	    SetRect(&rcClip, 0, 0, lpdv->pfPaper.ptRes.x, lpdv->pfPaper.ptRes.y);
	else
	    {
	    // set it to the current graphics band (graphics-only or mixed)
	    SetRect(&rcClip, lpctl->ptOffset.x, lpctl->ptOffset.y,
			lpctl->ptOffset.x + lpdv->bmHdr.bmWidth,
			lpctl->ptOffset.y + lpdv->bmHdr.bmHeight);
	    }

	// Clip out characters which are outside the band.  1/13/92
	if (y < rcClip.top)
	    return 0;

	if (lpCR)
	    // intersect the incoming clip rect with the current band.
	    IntersectRect((LPRECT)&rcClip, (LPRECT)&rcClip, lpCR);

	// 5/31/90 LinS re-did option flags
	if (lprcOpaq)
	    {
	    if (options & (ETO_OPAQUE | ETO_CLIPPED))
		IntersectRect(&rcOpaq, &rcClip, lprcOpaq);

	    if (options & ETO_CLIPPED)
		rcClip = rcOpaq;

	    // if there has been no graphics drawn, there is no need to
	    // white-out the region because it's initialized to whiteness.
	    // We will only opaque out the backgound if the color is white.
	    // Other colors can be done but it is too much work.  You have
	    // to realize a brush and use that brush to do a bitblt.
	    if ((options & ETO_OPAQUE) && (lpdv->fMode & PF_ANYGRX_BAND) &&
		IsWhite(lpDrawMode->bkColor))
		GlBitBlt(lpdv, rcOpaq.left, rcOpaq.top, 0, 0, 0,
		     rcOpaq.right - rcOpaq.left,
		     rcOpaq.bottom - rcOpaq.top,
		     WHITENESS, (long)NULL, lpDrawMode);
	    }

	}

    if (count == 0)
	return TRUE;

    // if using a soft font on a serial printer (e.x. DeskJet), download
    // the font at the beginning of the page (not the current band).
    //
    if (count > 0 && (lpFont->dfType & TYPE_SOFTFONT) &&
	(lpdv->fMDGeneral & MD_SERIAL))
	{
	LPFONTMAP   lpfm;

	lpfm = (LPFONTMAP) GlobalLock(lpdv->hFontMap) +
			       GetFntInfo(lpFont, FNT_FONTID);
	if (lpfm->iFontType == SOFT_FONT)
	    DownloadSoftFont(lpdv, lpfm);
	GlobalUnlock(lpdv->hFontMap);
	}

    // if count is less than zero, update DM
    if (fUpdateDM = count < 0)
	count = - count;
    else
	{
	// bypass text output calls if this is a graphics-only band.
	if (!(lpdv->fMode & PF_ENUM_TEXT))
	    return FALSE;

	// actual output of device fonts.
	// This may be in a text-only band or a mixed text/graphics band.
	// In both cases, all measurements are in text units. The
	// font metrics has been scaled to text units in RealizeFont.

	// clip vertically according to "rcClip", which has been
	// intersected with the current physical band.
	// 3/25/91 - allow internal leading to be outside of clipping rect
	// For characters sitting over the boundary of two bands, they
	// will be printed in the first band.
   //	if (y + lpFont->dfInternalLeading < rcClip.top || y >= rcClip.bottom)
   //	    return 0;

	// 1/13/92 LinS
	// Due to compatibility with 3.0, we need to print any character
	// which intersects with ClipRect, (not only characters which fall
	// entirely in the clip rect.  (Due to excel's stupidity).
	// See above, we already clipped out characters where y is outside
	// the band, for characters struddle over 2 bands for dm printers

	// The characters do not intersects with clip Rect at all
	if (y + lpFont->dfInternalLeading >= rcClip.bottom ||
	    y + lpFont->dfPixHeight < rcClip.top)
	    return 0;

	// Clip out characters that are partially outside of the
	// printable region.
	if (y + lpFont->dfPixHeight > lpdv->pfPaper.ptRes.y)
	    return 0;

	// 5/23/90 make y adjustments after clipping to the band
	// print head must be adjusted before printing this font

	// align on baseline
	if (lpdv->fMDGeneral & MD_ALIGN_BASELINE)
	    y += lpFont->dfAscent;

	// to line up with graphics
	y -= lpdv->Resolution.sTextYOffset;

	y += GetFntInfo(lpFont, FNT_YADJUST);
	}

    // need 5 times the string length
    if (count * XBUF > CCHSPOOL)
	{
	hStr = GlobalAlloc(GMEM_MOVEABLE, count * XBUF);
	lpBuf =  GlobalLock(hStr);
	}
    else
	lpBuf = rgchTmp;

    // copy input string into our own memory space
    Copy(lpBuf, lpStr, count);

    lpStr = lpBuf;

    // set up width and relative width array
    lpWidthOut = (LPSHORT)(lpBuf + count);
    lpWidthRel = lpWidthOut + count;

    // make sure all characters are printable
    FilterChar(lpStr, count, lpFont);

    // get positioning information from both lpDrawMode and lpCharWidthIn
    chPosition(lpdv, lpStr, count, lpFont, lpDrawMode, lpWidths,
			    lpWidthOut, lpWidthRel, fUpdateDM);

    // values pointed by 'lpWidthOut' and 'lpWidthRel' have been converted
    // into master units.

    // count < 0, just calculate how long the string will be
    if (fUpdateDM)
	{
	for (xExt = 0; count; --count)
	    xExt += *lpWidthOut++ + *lpWidthRel++;
	// 6/20/90
	xExt = MulDiv(xExt, 1, lpdv->Resolution.ptTextScale.x);
	size = MAKELONG(xExt, lpFont->dfPixHeight);
	}
    else
	// output the character based on positioning information
	{
	short xright;
	short xScale = lpdv->Resolution.ptTextScale.x;

#if 0
	// This call is totally unnecessary LinS 8/27/91
	// 1.  Scaling device:	Text only processed during text band.
	// 2.  Non-scaling device:  Text and graphics are identical
	GraphicsToText(&rcClip, lpdv);
#endif

	if (shiftv = GetFntInfo(lpFont, FNT_SHIFT))
	    {
	    // positive "shiftv" means the char is shifted to the
	    // right boundary of the frame.
	    if ((x -= shiftv) < 0)
		{
		if (x >= -shiftv)
		    {
		    shiftv += x;
		    x = 0;
		    }
		}

	    rcClip.left -= shiftv;
	    rcClip.right -= shiftv;
	    }

	// X must be in master units
	rcClip.left   *= xScale;
	rcClip.right  *= xScale;

	x *= xScale;

	// clip to the left
	while (x < rcClip.left && count)
	    {
	    x += *lpWidthOut++ + *lpWidthRel++;
	    --count;
	    lpStr++;
	    }

	xright = x;

	for (i = 0; i < count; i++)
	    {
	    xright += lpWidthOut[i] + lpWidthRel[i];
	    if (xright > rcClip.right)
		{
		xright -= lpWidthOut[i] + lpWidthRel[i];
		break;
		}
	    }

	size = xright - x;

	if (size)
	    {
	    // all x's in master units, and 'y' is in text resolution units.
	    (lpdv->fMDGeneral & MD_SERIAL ?
		    (LPInsertTOS)InsertTOS:
		    (LPInsertTOS)SendText)
		// all x's in master units
		      (
			lpdv, x, y, lpStr, i,
			lpWidthOut,
			lpWidthRel,
			(short) size,
			lpXForm,
			lpFont,
			lpDrawMode
		      );

	    size = MulDiv((short) size, 1, xScale);
	    }
	}

    if (hStr)
	{
	GlobalUnlock(hStr);
	GlobalFree(hStr);
	}

    return size;
}


//----------w-----------------------------------------------------------------//
// Function:	chPosition
//
//		fills in lpCharWidthOut and lpWidthRel.
//		lpCharWidthOut is filled with the hardware width of each
//		character in lpStr.  lpWidthRel is filled with the relative
//		x movement required to do justification
//		if fUpdateDM is TRUE, also updates lpDrawMode->BreakErr.
//		(for old strblt compatibility)
// History:
// 4 - 1 - 90:	Created by Lin Shaw [LinS]
// 6/20/90:	All positions are in master units.
//----------------------------------------------------------------------------//

VOID NEAR PASCAL chPosition(lpdv, lpStr, count, lpFont, lpDrawMode, lpCharWidthIn,
			    lpCharWidthOut, lpWidthRel, fUpdateDM)
LPDV	    lpdv;
LPSTR	    lpStr;
short	    count;
LPFONTINFO  lpFont;
LPDRAWMODE  lpDrawMode;
LPSHORT     lpCharWidthIn, lpCharWidthOut, lpWidthRel;
short	    fUpdateDM;
{
    short i;
    short   xScale;
    short   relErr;
    LPSFDL	    lpsfdl;
    LPTTFONTINFO    lpttfi;

    if (lpFont->dfType & TYPE_TRUETYPE)
	{
	lpsfdl = TTLockFont(lpdv, lpFont);
	lpttfi = lpsfdl->lpTTFi;

	if (!(lpttfi->fType & TT_HAVEWIDTHS))
	    {
	    if	(
		!(*lpEngGetCharWidth)
			(
			lpFont, (WORD)lpFont->dfFirstChar,
			(WORD)lpFont->dfLastChar,
			lpttfi->rgwWidths
			)
		)
		{
		TTUnlockFont(lpsfdl);
		DBMSG("UNIDRV:chPosition(): EngineGetCharWidth failed.\n");
		return;
		}
	    lpttfi->fType |= TT_HAVEWIDTHS;
	    }
	}

    if (lpFont->dfPixWidth)
	SetWordValue(lpCharWidthOut, lpFont->dfWidthBytes, count);
    else
	// proportional width, fill lpCharWidthOut with the width of each character
	{
	LPSHORT lpWidths;

	// get offset to widthtable
	if (lpFont->dfType & TYPE_TRUETYPE)
	    lpWidths = lpttfi->rgwWidths;
	else
	    lpWidths = (LPSHORT)((LPSTR)lpFont + sizeof(PFMHEADER));
	lpWidths -= lpFont->dfFirstChar;

	for (i = 0; i < count; i++)
	    {
	    lpCharWidthOut[i] = lpWidths[(BYTE)lpStr[i]];
	    }
	}

    // justification specified by lpCharWidthIn

    if (lpCharWidthIn)
	{
	xScale = lpdv->Resolution.ptTextScale.x;

	for (relErr = i = 0; i < count; i++, lpWidthRel++)
	    {
	    // 6/20/90 Translate to master units first
	    *lpWidthRel = (*lpCharWidthIn++ * xScale) - *lpCharWidthOut++;

	    // 6/21/90 condensed mode
	    if (*lpWidthRel < 0)
		continue;

	    // tag running err to a space
	    if (lpStr[i] == 0x20 && relErr)
		{
		*lpWidthRel += relErr;
		relErr = 0;
		}

	    // if relative movement is less then xScale,
	    // make it 0 and delay correction

	    if (*lpWidthRel >= xScale || *lpWidthRel <= -xScale)
		{
		if (relErr)
		    {
		    // greater than xScale, got to make the correction now
		    *lpWidthRel += relErr;
		    relErr = 0;
		    }
		}
	    else
		{
		relErr += *lpWidthRel;
		*lpWidthRel = 0;
		}
	    }
	if (count && relErr)
	    lpWidthRel[-1] = relErr;
	}
    else
	// justify by lpDrawMode
	if ((lpDrawMode->TBreakExtra && lpDrawMode->BreakCount)
	    || lpDrawMode->CharExtra)
	    {
	    short breakErr;
	    short breakChar;

	    breakErr = lpDrawMode->BreakErr;
	    breakChar = lpFont->dfBreakChar + lpFont->dfFirstChar;
	    xScale = lpdv->Resolution.ptTextScale.x;

	    for (; count; --count, lpStr++, lpWidthRel++)
		{
		*lpWidthRel = lpDrawMode->CharExtra;

		if (*lpStr == breakChar && lpDrawMode->TBreakExtra)
		    {
		    *lpWidthRel += lpDrawMode->BreakExtra;
		    if ((breakErr -= lpDrawMode->BreakRem) <= 0)
			{
			(*lpWidthRel)++;
			breakErr += lpDrawMode->BreakCount;
			}
		    }

		// 6/20/90 translate to master units
		*lpWidthRel *= xScale;
		}

	    if (fUpdateDM)
		lpDrawMode->BreakErr = breakErr;

	    }
    else
	SetWordValue(lpWidthRel, 0x0, count);

    if (lpFont->dfType & TYPE_TRUETYPE)
	TTUnlockFont(lpsfdl);

    // 6/21/90 Performance on fractional relative movement is so
    // bad that fractions will be accumulated until there is a
    // space, hits a real non-fractional relative movement or
    // the last character.

}


//----------------------------------------------------------------------------//
//  process bitmap-only textout
//
// NOTE: Since we do not support bitmap fonts when the scale factor is not
//	zero, this function is called only when the graphics resolution units
//	are the same as the text resolution units.
//----------------------------------------------------------------------------//

long NEAR PASCAL bmTextOut(lpdv, x, y, lpCR, lpStr, count, lpFont,
			lpDrawMode, lpXform, lpWidths, lprcOpaq, options)
LPDV	    lpdv;
short	    x, y;
LPRECT	    lpCR;
LPSTR	    lpStr;
short	    count;
LPFONTINFO  lpFont;
LPDRAWMODE  lpDrawMode;
LPTEXTXFORM lpXform;
LPSHORT     lpWidths;
LPRECT	    lprcOpaq;
WORD	    options;
{
    short	    i;
    long	    size = 0;
    LPBITMAP	    lpBmp;
    LPDMStrBlt	    fpStrBlt;
    LPDMExtTextOut  fpExtTextOut;
    RECT	    rcOpaq;

    // our own device
    if (lpdv->iType == BM_DEVICE)
	lpBmp = (LPBITMAP)((LPSTR)lpdv + lpdv->oBruteHdr);
    else
	{
	lpBmp = (LPBITMAP)lpdv;
	lpdv = FixDeviceBlock(lpdv);
	}

    // take advantage of Windows 3.1
    if (lpdv && (lpdv->fnBrute.lpExtTextOut))
	return (lpdv->fnBrute.lpExtTextOut)(lpBmp, x, y, lpCR, lpStr, count, lpFont,
			lpDrawMode, lpXform, lpWidths, lprcOpaq, options);

    fpStrBlt = lpdv? lpdv->fnBrute.lpStrBlt: dmStrBlt;

    // simulate ExtTextOut using Strblt
    if (count >= 0 && lpdv && lprcOpaq)
	{
	if (options & (ETO_OPAQUE | ETO_CLIPPED))
	    IntersectRect(&rcOpaq, lpCR, lprcOpaq);

	if (options & ETO_CLIPPED)
	    lpCR = &rcOpaq;

	if ((options & ETO_OPAQUE) && (lpdv->fMode & PF_ANYGRX_BAND)
	    && IsWhite(lpDrawMode->bkColor))
	    (lpdv->fnBrute.lpBitBlt)
		 (lpBmp, rcOpaq.left, rcOpaq.top, 0, 0, 0,
		 rcOpaq.right - rcOpaq.left,
		 rcOpaq.bottom - rcOpaq.top,
		 WHITENESS, (long)NULL, lpDrawMode);
	}

    // array of width has been specified
    if (lpWidths)
	{
	// only wants the total width
	if (count < 0)
	    {
	    // 7/2/90 take the sum for both count > and < 0
	    // 7/6/90 take the sum differently for count > 0 due to clipping...
	    for (i = 0; i > count; --i)
		size += *lpWidths++;

	    // cast into a long - fixes underline going on top of characters
	    // 6/19/90
	    size |= (LONG)(lpFont->dfPixHeight) << 16;
	    }
	else
	    {
	    short charsize, desiredWidth;

	    // output each character, do not use the size returned by fpStrBlt
	    for (i = 0; i < count; i++, x += desiredWidth, lpStr++)
		{
		desiredWidth = *lpWidths++;

		charsize = (fpStrBlt)(lpBmp, x, y, lpCR, lpStr, 1, lpFont, lpDrawMode, lpXform);

		// not clipped out
		if (charsize)
		    size += desiredWidth;
		}
	    }
	}
    else
	// good old strblt
	size = (fpStrBlt)
	       (lpBmp, x, y, lpCR, lpStr, count, lpFont, lpDrawMode, lpXform);

    return size;
}


//----------------------------------------------------------------------------//
// Function:	SendText()						     //
//									      //
// Actions:	Sends text to spool buffer for page printers		      //
//									      //
// History:								      //
// Created:	4/01/90 -by- Lin Shaw [LinS]				      //
//----------------------------------------------------------------------------//

short NEAR PASCAL SendText(lpdv, x, y, lpStr, count, lpCharWidth, lpWidthRel,
			    xExt, lpTextXForm, lpFont, lpDrawMode)
LPDV	    lpdv;
short	    x, y;
LPSTR	    lpStr;	// string to output
short	    count;	// number of characters in the string
LPSHORT     lpCharWidth;
LPSHORT     lpWidthRel; // relative width justification
short	    xExt;
LPTEXTXFORM lpTextXForm;
LPFONTINFO  lpFont;
LPDRAWMODE  lpDrawMode;
{
    short   i;
    short   sCTTid;
    WORD    fStyle = 0;

//  SelectTextColor(lpdv, color);

    // bypass white text
    if ((lpDrawMode->TextColor & (0x00FFFFFFL)) == 0x00FFFFFFL)
	return 1;

    YMoveto(lpdv, y, 0);

    XMoveto(lpdv, x, XM_FINE);

    // 5/19/90 Moved font selection after X Moveto - LinS
    // retest other printers

    if (GetFntInfo(lpFont, FNT_FCAPS) & DF_BKSP_OK)
	lpdv->fMode |= PF_BKSP_OK;
    else
	lpdv->fMode &= ~PF_BKSP_OK;

    if (!udSelectFont(lpdv, lpFont))
	return 1;

    if (lpFont->dfType & TYPE_TRUETYPE)
	{
	lpdv->hCurrentCTT = NULL;
	DownLoadChars(lpdv, lpStr, count, lpFont);
	}
    else
	//lpdv->hCurrentCTT = GetFntInfo(lpFont, FNT_TRANSTAB);
	SelectCTT(lpdv, GetFntInfo(lpFont, FNT_TRANSTAB));

    // Font simulation:
    // do not send italic or bold commands.  The font should be
    // already in italic or bold.

    fStyle = lpFont->dfBitsOffset;
    if (fStyle & (TO_TT_UL | TO_TT_SO))
	{
	DrawLines(lpdv, x, y, xExt, lpFont);
#if 0
	DRAWPATRECT PatRect;

	PatRect.wStyle = 0;
	PatRect.ptPosition.x = x;
	PatRect.ptSize.x = xExt;

	if (fStyle & TO_TT_UL)
	    {
	    PatRect.ptPosition.y = y - lpFont->dfAscent +
				   ((LPSCALABLEFONTINFO)lpFont)->erUnderlinePos;
	    PatRect.ptSize.y = ((LPSCALABLEFONTINFO)lpFont)->erUnderlineThick;
	    GlControl(lpdv, DRAWPATTERNRECT, (LPSTR)&PatRect, 0);
	    }

	if (fStyle & TO_TT_SO)
	    {
	    PatRect.ptPosition.y = y - lpFont->dfAscent +
				   ((LPSCALABLEFONTINFO)lpFont)->erStrikeoutPos;
	    PatRect.ptSize.y = ((LPSCALABLEFONTINFO)lpFont)->erStrikeoutThick;
	    GlControl(lpdv, DRAWPATTERNRECT, (LPSTR)&PatRect, 0);
	    }
#endif

	YMoveto(lpdv, y, 0);
	XMoveto(lpdv, x, XM_FINE);
	}
    else
	SetStyle(lpdv, fStyle, 1);

    if (IsJustified(lpWidthRel, count))
	{
	for (i = 0; i < count; i++, lpStr++)
	    {
	    //WriteSpoolBuf(lpdv, lpStr, 1);

	    // output on per-character base due to extra x-move following
	    // each character.
	    OutputChar(lpdv, lpStr, 1);

	    x += lpCharWidth[i];
	    XMoveto(lpdv, x, XM_UPDATE);
	    if (lpWidthRel[i])
		{
		x += lpWidthRel[i];
		JustifyX(lpdv, x);
		}
	    }
	XMoveto(lpdv, x, XM_UPDATE);
	}
    else
	{
	//WriteSpoolBuf(lpdv, lpStr, count);
	OutputChar(lpdv, lpStr, count);
	XMoveto(lpdv, xExt, XM_UPDATE | XM_RELATIVE);
	}

    SetStyle(lpdv, fStyle, 0);
}

VOID NEAR PASCAL SimulateUnderline(lpdv, x, y, lpCR, lpStr, count, lpFont,
			lpDrawMode, lpXForm, lpWidths, lprcOpaq, options)
LPDV	    lpdv;
short	    x;
short	    y;
LPRECT	    lpCR;
LPSTR	    lpStr;
short	    count;
LPFONTINFO  lpFont;
LPDRAWMODE  lpDrawMode;
LPTEXTXFORM lpXForm;
LPSHORT     lpWidths;
LPRECT	    lprcOpaq;
WORD	    options;
{
    RECT    rcClip;
    register LPCTL lpctl = &lpdv->ctl;
    short xright;
    LPSHORT lpWidthOut, lpWidthRel;
    LPSTR   lpBuf;
    short   i;
    HANDLE  hStr = 0;

    if (lpdv->iType != BM_DEVICE || !(lpdv->fMode & PF_ENUM_TEXT))
	return;

    // set up clipping and rectangles

    SetRect(&rcClip, 0, 0, lpdv->pfPaper.ptRes.x, lpdv->pfPaper.ptRes.y);

    // Clip out characters which are outside the band.	1/13/92
    if (y < rcClip.top)
	return ;

    if (lpCR)
	// intersect the incoming clip rect with the current band.
	IntersectRect((LPRECT)&rcClip, (LPRECT)&rcClip, lpCR);

    if (lprcOpaq && options & ETO_CLIPPED)
	IntersectRect(&rcClip, &rcClip, lprcOpaq);

    if (y + lpFont->dfInternalLeading >= rcClip.bottom ||
	y + lpFont->dfPixHeight < rcClip.top)
	return ;

    // Clip out characters that are partially outside of the
    // printable region.
    if (y + lpFont->dfPixHeight > lpdv->pfPaper.ptRes.y)
	return ;

    // 5/23/90 make y adjustments after clipping to the band
    // print head must be adjusted before printing this font

    // align on baseline
    if (lpdv->fMDGeneral & MD_ALIGN_BASELINE)
	y += lpFont->dfAscent;

    // need 5 times the string length
    hStr = GlobalAlloc(GMEM_MOVEABLE, count * XBUF);
    lpBuf =  GlobalLock(hStr);

    // copy input string into our own memory space
    Copy(lpBuf, lpStr, count);

    lpStr = lpBuf;

    // set up width and relative width array
    lpWidthOut = (LPSHORT)(lpBuf + count);
    lpWidthRel = lpWidthOut + count;

    // get positioning information from both lpDrawMode and lpCharWidthIn
    chPosition(lpdv, lpStr, count, lpFont, lpDrawMode, lpWidths,
			    lpWidthOut, lpWidthRel, FALSE);

    // values pointed by 'lpWidthOut' and 'lpWidthRel' have been converted
    // into master units.

    // output the character based on positioning information

    // clip to the left
    while (x < rcClip.left && count)
	{
	x += *lpWidthOut++ + *lpWidthRel++;
	--count;
	lpStr++;
	}

    xright = x;

    for (i = 0; i < count; i++)
	{
	xright += lpWidthOut[i] + lpWidthRel[i];
	if (xright > rcClip.right)
	    {
	    xright -= lpWidthOut[i] + lpWidthRel[i];
	    break;
	    }
	}

    DrawLines(lpdv, x, y, (short)xright - x, lpFont);

    GlobalUnlock(hStr);
    GlobalFree(hStr);
}



VOID NEAR PASCAL DrawLines(lpdv, x, y, xExt, lpFont)
LPDV lpdv;
short x, y, xExt;
LPFONTINFO  lpFont;
{
    DRAWPATRECT PatRect;

    PatRect.wStyle = 0;
    PatRect.ptPosition.x = x;
    PatRect.ptSize.x = xExt;

    if (lpFont->dfBitsOffset & TO_TT_UL)
	{
	PatRect.ptPosition.y = y - lpFont->dfAscent +
			       ((LPSCALABLEFONTINFO)lpFont)->erUnderlinePos;
	PatRect.ptSize.y = ((LPSCALABLEFONTINFO)lpFont)->erUnderlineThick;
	GlControl(lpdv, DRAWPATTERNRECT, (LPSTR)&PatRect, 0);
	}

    if (lpFont->dfBitsOffset & TO_TT_SO)
	{
	PatRect.ptPosition.y = y - lpFont->dfAscent +
			       ((LPSCALABLEFONTINFO)lpFont)->erStrikeoutPos;
	PatRect.ptSize.y = ((LPSCALABLEFONTINFO)lpFont)->erStrikeoutThick;
	GlControl(lpdv, DRAWPATTERNRECT, (LPSTR)&PatRect, 0);
	}
}

#if 0
NEAR PASCAL GraphicsToText(lpRect, lpdv)
LPRECT	lpRect;
LPDV	lpdv;
{
    if (lpdv->Resolution.ptScaleFac.x)
	{
	lpRect->left   <<= lpdv->Resolution.ptScaleFac.x;
	lpRect->right  <<= lpdv->Resolution.ptScaleFac.x;
	}
    if (lpdv->Resolution.ptScaleFac.y)
	{
	lpRect->left   <<= lpdv->Resolution.ptScaleFac.y;
	lpRect->right  <<= lpdv->Resolution.ptScaleFac.y;
	}
}
#endif
