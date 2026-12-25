//----------------------------------------------------------------------------//
// Filename:	TOS.c							      //
//									      //
// Segment:	TextOut 						      //
//									      //
//	Contains priority and heap manipulation routines used to support      //
//	serialized textout on dotmatrix printers.
//									      //
// GDI interface routines in this segment are:				      //
//	None								      //
//									      //
// Shared subroutines defined in this segment are:			      //
//	InsertTOS()							      //
//	chLineOut()							      //
//									      //
// Local subroutines defined in this segment are:			      //
//									      //
// History:								      //
//	4/15/90 Created - Lin Shaw [LinS]				      //
//	5/17/90: Made it a separate code segment by itself		      //
//		 because it will not be needed for page printers - LinS       //
//									      //
//  Copyright (c) 1990 Microsoft Corporation				      //
//----------------------------------------------------------------------------//

#include "generic.h"


//----------------------------------------------------------------------------//
// Function:	InsertTos()						      //
//									      //
// Actions:	Inserts a Text Out Script structure into the priority queue   //
//		A TOS contains information needed to play back a textout      //
//		command. The y location of textout command is used as the tag //
//		for the priority queue kept by GDI.			      //
//		The memory needed is allocated on a heap kept by Unidrv itself//
//		The offset into the heap is stored with the tag in the prority//
//		queue.							      //
//		InsetTos() is needed for serial printers (v.s. page printers  //
// History:								      //
// Created:	4/01/90 -by- Lin Shaw [LinS]				      //
//----------------------------------------------------------------------------//

short NEAR PASCAL InsertTOS(lpdv, x, y, lpStr, count, lpCharWidth, lpWidthRel,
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
    short   tag;
    LPTOSCRIPT lpTos;
    LPHEAP  lpHeap;
    WORD    fStyle;
    LPSHORT lpWidthTmp;
    short   size;
    short   i;
    LPSTR   lprgb;
    short   sTextColor; 	// DC_TC_... index, range [0..7].
    short   fCaps;

    lpHeap = &lpdv->hpTextOut;
    fCaps = GetFntInfo(lpFont, FNT_FCAPS);

#if 0	// 6/26/91 LinS
    // underline and strike-out are special cases because we may have GDI
    // simulate it. See comments in RealizeFont().
    fStyle = (lpTextXForm->ftUnderline > lpFont->dfUnderline &&
	      !(lpTextXForm->ftAccelerator & TC_UA_ABLE) ? TO_UNDERLINE: 0)
	     | (lpTextXForm->ftStrikeOut > lpFont->dfStrikeOut &&
		!(lpTextXForm->ftAccelerator & TC_SO_ABLE) ? TO_STRIKEOUT : 0)
	     | (lpTextXForm->ftItalic > lpFont->dfItalic) ? TO_ITALIC: 0)
	     | (lpFont->dfPixWidth ? 0: TO_PROPORTIONAL)
	     | (IsJustified(lpWidthRel, count) ? TO_JUSTIFIED: 0)
	     | ((fCaps & DF_XM_CR) ? TO_XM_CR: 0);
    }

    if (lpTextXForm->ftWeight > lpFont->dfWeight &&
	(lpdv->fText & TC_EA_DOUBLE) && !(fTextCaps & DF_NO_BOLD)))
	    fStyle |= TO_BOLD;

#else
    fStyle = (WORD) lpFont->dfBitsOffset;

    fStyle |= (IsJustified(lpWidthRel, count) ? TO_JUSTIFIED: 0)
	     | ((fCaps & DF_XM_CR) ? TO_XM_CR: 0);

#endif

    // color text
    // initialized to all zero bits.
    sTextColor = DC_TC_BLACK;
    lprgb = (LPSTR) &lpDrawMode->TextColor;
    if (lprgb[0])
	sTextColor |= DC_TC_RED;
    if (lprgb[1])
	sTextColor |= DC_TC_GREEN;
    if (lprgb[2])
	sTextColor |= DC_TC_BLUE;

    size = count;

    if (fStyle & TO_JUSTIFIED)
	size += count * sizeof(short) * 2;

    size = (size + sizeof(TOSCRIPT)) & 0xfffe;

    if ((tag = HeapAlloc((LPHEAP)&lpdv->hpTextOut, size)) == -1)
	return 0;

    lpTos = (TOSCRIPT far *) (GlobalLock(lpHeap->hHeap) + tag);

    lpTos->sTextColor = sTextColor;

    lpTos->fStyle = fStyle;
    lpTos->x = x;
    lpTos->y = y;
    lpTos->xExt = xExt;

    if (!(lpTos->BreakLen = lpFont->dfWidthBytes))
	// variable pitch font
	lpTos->BreakLen = * ((LPSHORT) ((LPSTR)lpFont + sizeof(PFMHEADER)) +
			    0x20 - lpFont->dfFirstChar);

    lpTos->yExt = GetFntInfo(lpFont, FNT_YMOVED);
    lpTos->iFont = GetFntInfo(lpFont, FNT_FONTID);
    lpTos->sCTTid = GetFntInfo(lpFont, FNT_TRANSTAB);
    lpTos->count = count;

    // 11/09/90 Zhanbing Wu (ZhanW)
    //	add for supporting one-to-many mapping of character translation.
    if (fCaps & DF_BKSP_OK)
	lpTos->fStyle |= TO_BKSP_OK;

    Copy(lpTos->chStr, lpStr, count);

    lpWidthTmp = (LPSHORT)(lpTos->chStr + ((1 + count) & 0xfffe));
    if (fStyle & TO_JUSTIFIED)
	{
	CopyWord(lpWidthTmp, lpCharWidth, count);
	lpWidthTmp += count;
	CopyWord(lpWidthTmp, lpWidthRel, count);
	lpWidthTmp += count;
	}

    if (InsertPQ(lpdv->hYPQ, tag, y) == PQERROR)
	{
	HANDLE	hResize;

	if ((hResize = SizePQ(lpdv->hYPQ, CPQENTRY)) != NULL)
	    {
	    lpdv->hYPQ = hResize;
	    if (InsertPQ(lpdv->hYPQ, tag, y) != PQERROR)
		goto success;
	    }

	// return the allocated space back to heap
	lpHeap->oHeap = tag;
	size = FALSE;
	DBMSG("UNIDRV: SizePQ failed.\n");
	}

success:
    if (size)
	lpdv->fMode |= PF_ANYTEXT_BAND;

    GlobalUnlock(lpHeap->hHeap);

    return size;
}


BOOL  FAR PASCAL HeapInit(lpHeap, cbSize)
register LPHEAP lpHeap;
short	cbSize;
{
    if (!(lpHeap->hHeap = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT,
		(LONG)cbSize)))
	return 0;

    //lpHeap->size = CCHPQHEAP;
    lpHeap->size = cbSize;
    lpHeap->oHeap = 0;
    return TRUE;
}


LPSTR NEAR PASCAL HeapLock(lpHeap, tag)
register LPHEAP lpHeap;
short		tag;
{
    return GlobalLock(lpHeap->hHeap) + tag;
}


VOID  NEAR PASCAL HeapUnlock(lpHeap)
register LPHEAP lpHeap;
{
    GlobalUnlock(lpHeap->hHeap);
}

// allocates n bytes out of the heap
// make it a FAR call since it's referenced from SOFTFONT segment.
short FAR PASCAL HeapAlloc(lpHeap, n)
register LPHEAP lpHeap;
short n;
{
    short   tag, tmpSize;
    HANDLE  hMem;

    tag = lpHeap->oHeap;

    lpHeap->oHeap += n;

    // need to grow heap
    if (lpHeap->oHeap >= lpHeap->size)
	{
	// grow heap in increments of CCHHEAPGROW
	for (tmpSize = lpHeap->size; tmpSize < lpHeap->oHeap; tmpSize += CCHHEAPGROW)
	    ;

	if (hMem = GlobalReAlloc(lpHeap->hHeap, (LONG)tmpSize, GMEM_MOVEABLE))
	    {
	    lpHeap->hHeap = hMem;
	    lpHeap->size = tmpSize;
	    }
	else
	    // unsuccessful realloc
	    {
	    DBMSG("UNIDRV:AllocHeap(): GlobalReAlloc failed.\n");
	    lpHeap->oHeap = tag;
	    tag = -1;
	    }
	}
    return tag;
}


VOID FAR PASCAL HeapFree(lpHeap)
LPHEAP	  lpHeap;
{
    lpHeap->oHeap = 0;
}

VOID FAR PASCAL HeapDestroy(lpHeap)
register LPHEAP lpHeap;
{
    GlobalFree(lpHeap->hHeap);
    lpHeap->hHeap = NULL;
    lpHeap->size = 0;
}


// special memory allocator

LPSTR NEAR PASCAL GetMem(lpdv, cbSize)
LPDV	lpdv;
DWORD	cbSize;
{

    if (!lpdv->cbText)
	{
	if (lpdv->hText = GlobalAlloc(GMEM_MOVEABLE, cbSize))
	    lpdv->cbText = cbSize;
	}
    else
	{
	if (lpdv->cbText < cbSize)
	    {
	    HANDLE hMem;

	    if (!(hMem = GlobalReAlloc(lpdv->hText, cbSize, GMEM_MOVEABLE)))
		return NULL;

	    lpdv->hText = hMem;
	    lpdv->cbText = cbSize;
	    }
	}

    return GlobalLock(lpdv->hText);
}


VOID  NEAR PASCAL FreeMem(lpdv)
LPDV	lpdv;
{
    // when it is unlocked, it is marked for discard
    GlobalUnlock(lpdv->hText);
}

// if the whole array contains zeros there is no justification

short NEAR PASCAL IsJustified(lpWidthRel, count)
LPSHORT lpWidthRel;
short count;
{
    for (; count; --count)
	if (*lpWidthRel++)
	    return TRUE;

    return FALSE;
}


//----------------------------------------------------------------------------//
// Function:	chLineOut()						      //
//									      //
// Actions:	Outputs all the TOS with tag <= y.  Return zero if there is   //
//		nothing left in the priority queue.			      //
//		For every TOS with the same y value, a prirority queue based  //
//		on the x value is created to serialize text output in x       //
//		direction.						      //
//									      //
// Side Effect: If there is nothing left in the priority queue, the local heap//
//		is freed.						      //
//									      //
// History:								      //
// Created:	4/01/90 -by- Lin Shaw [LinS]				      //
//----------------------------------------------------------------------------//


BOOL FAR PASCAL chLineOut(lpdv, y)
LPDV	lpdv;
short	y;
{
    short   tag, lasty;
    short   fRemain = TRUE;
    TOSCRIPT far * lpTos;
    LPSTR   base;
    HANDLE  yPQ;
    short   yMoved;

    yPQ = lpdv->hYPQ;
    base = GlobalLock(lpdv->hpTextOut.hHeap);

    for (;;)
	{

	// look at the next entry without removing it
	if ((tag = MinPQ(yPQ)) == PQERROR)
		// none left
	    {
	    HeapFree(&lpdv->hpTextOut);
	    fRemain = FALSE;
	    break;
	    }

	lpTos = (TOSCRIPT far *) (base + tag);

	lasty = lpTos->y;

	if (lpTos->y >= y)
	    goto Exit;

	for (;;)
	    {
	    if ((tag = MinPQ(yPQ)) == PQERROR)
		    // none left
		    break;

	    lpTos = (TOSCRIPT far *) (base + tag);
	    // NOTE: within TOS structure, all x-related fields are in
	    //	the master units, and all y-related fields are in the
	    //	text resolution units.

	    // greater than the current y
	    if (lpTos->y != lasty)
		break;

	    // insert this entry into X priority queue
	    while (InsertPQ(lpdv->hXPQ, tag, lpTos->x) == PQERROR)
		if (SizePQ(lpdv->hXPQ, CPQENTRY) == PQERROR)
		    break;

	    // remove this entry for y priority queue
	    if (tag != ExtractPQ(yPQ))
		{
		DBMSG("UNIDRV:chLineOut(): Tag does not equal ExtractPQ(yPQ)\n");
		goto Exit;
		}

	    }

	YMoveto(lpdv, lasty, FALSE);
	yMoved = 0;

	// print all strings with the same Y
	while ((tag = ExtractPQ(lpdv->hXPQ)) != PQERROR)
	    {
	    register short i;

	    lpTos = (TOSCRIPT far *) (base + tag);

	    if (lpTos->yExt > yMoved)
		yMoved = lpTos->yExt;

#if 0
	    if (lpTos->fStyle & TO_BLACK)
		// 0 is alway black
		StrOut(lpdv, lpTos, 0);
	    else
		// not black, process colors
		for (i = lpdv->bmHdr.bmPlanes - 1; i >= 0; --i)
		    if (lpTos->fStyle & (TO_COLOR << i))
			StrOut(lpdv, lpTos, i + 1);
#else
	    StrOut(lpdv, lpTos, lpTos->sTextColor);
#endif
	    }
	if (yMoved)
	    YMoveto(lpdv, lpTos->yExt, YM_UPDATE | YM_RELATIVE);
	}

Exit:
    GlobalUnlock(lpdv->hpTextOut.hHeap);

    // check if need to look ahead (e.x. DeskJet)
    if (fRemain && (lasty < y + lpdv->sLookAhead))
	fRemain = OutputLookAhead(lpdv, y);

    return fRemain;
}


VOID NEAR PASCAL SetStyle(lpdv, fStyle, bSelect)
LPDV	lpdv;
short	fStyle;
short	bSelect;
{
    register bOff;

    // ensure that bOff is 1
    if (bOff = !bSelect)
	bOff = 1;

    if (fStyle & TO_UNDERLINE)
	WriteChannel(lpdv, CMD_FS_UNDERLINE_ON + bOff);

    if (fStyle & TO_STRIKEOUT)
	WriteChannel(lpdv, CMD_FS_STRIKETHRU_ON + bOff);

    if (fStyle & TO_BOLD)
	WriteChannel(lpdv, CMD_FS_BOLD_ON + bOff);

    if (fStyle & TO_ITALIC)
	WriteChannel(lpdv, CMD_FS_ITALIC_ON + bOff);
}

// out put one TOSCRIPT

VOID  NEAR PASCAL StrOut(lpdv, lpTos, color)
LPDV	    lpdv;
LPTOSCRIPT  lpTos;
short	    color;
{
    // process justfied and underline in two passes
    if ((lpTos->fStyle & TO_JUSTIFIED) && (lpTos->fStyle & TO_UNDERLINE))
	{
	// do not do underline, just print the characters
	lpTos->fStyle &= ~TO_UNDERLINE;
	TOSOut(lpdv, lpTos, color);
	lpTos->fStyle |= TO_UNDERLINE;
	}

    // print normally
    TOSOut(lpdv, lpTos, color);
}


VOID  NEAR PASCAL TOSOut(lpdv, lpTos, color)
LPDV	    lpdv;
LPTOSCRIPT  lpTos;
short	    color;
{
    LPSTR   lpStr;
    LPSHORT lpWidthRel, lpCharWidth;

    SelectTextColor(lpdv, color);

    XMoveto(lpdv, lpTos->x, XM_FINE);

    // set or clear PF_BKSP_OK flag. This should be done in conhunction with
    // selecting a font. MUST set right before printing characters.
    if (lpTos->fStyle & TO_BKSP_OK)
	lpdv->fMode |= PF_BKSP_OK;
    else
	lpdv->fMode &= ~PF_BKSP_OK;

    // 5/19/90 Moved font selection after X Moveto - LinS
    // retest other printers
    // SelectTOSFont(lpdv, lpTos->iFont, 1);
    // 11/19/90 (ZhanW) change to handle downloading soft fonts.
    lpdv->iBestFont = lpTos->iFont;

    if (!udSelectFont(lpdv, (LPFONTINFO)NULL))
	return;

    SetStyle(lpdv, lpTos->fStyle, 1);

    SelectCTT(lpdv, lpTos->sCTTid);
    //lpdv->hCurrentCTT = lpTos->sCTTid;

    // 11/05/90
    //Translate(lpdv, lpTos->chStr, lpTos->count);

    if (lpTos->fStyle & TO_JUSTIFIED)
	{
	short	x;
	short	i;
	short	count;

	x = lpTos->x;

	// special case for both justification and underline, this is
	// the second pass.  Only print underline using spaces
	if (lpTos->fStyle & TO_UNDERLINE)
	    {
	    short   xEnd;
	    char    ch = 0x20;

	    xEnd = x + lpTos->xExt;

	    for (;  xEnd > x + lpTos->BreakLen; x += lpTos->BreakLen)
		WriteSpoolBuf(lpdv, &ch, 1);

	    XMoveto(lpdv, x, XM_UPDATE);

	    // unselect underline before XMovement
	    WriteChannel(lpdv, CMD_FS_UNDERLINE_OFF);

	    if (lpdv->fMode & PF_NO_X_MOVE_CMD)
		{
		// unselect the font to make sure the current pitch is 10cpi
		lpdv->iBestFont = lpTos->iFont;
		udUnSelectFont(lpdv, (LPFONTINFO)NULL);

		XMoveto(lpdv, xEnd - lpTos->BreakLen, XM_FINE);

		// restore the font again.
		lpdv->iBestFont = lpTos->iFont;
		udSelectFont(lpdv, (LPFONTINFO)NULL);
		}
	    else
		XMoveto(lpdv, xEnd - lpTos->BreakLen, XM_FINE);

	    // select underline again after XMovement
	    WriteChannel(lpdv, CMD_FS_UNDERLINE_ON);

	    // last space
	    WriteSpoolBuf(lpdv, &ch, 1);

	    XMoveto(lpdv, xEnd, XM_UPDATE);
	    }
	else
	    {
	    count = lpTos->count;

	    lpStr = lpTos->chStr;

	    lpCharWidth = (LPSHORT)(lpTos->chStr + ((1 + count) & 0xfffe));

	    lpWidthRel = lpCharWidth + count;

	    for (i = 0; i < count; i++, lpStr++)
		{
		// WriteSpoolBuf(lpdv, lpStr, 1);
		OutputChar(lpdv, lpStr, 1);
#if 0	// BUG: overwrite the round-off error  (ZhanW 01/16/91)
		x += lpCharWidth[i];
		XMoveto(lpdv, x, XM_UPDATE);
#else
		XMoveto(lpdv, lpCharWidth[i], XM_RELATIVE | XM_UPDATE);
		x += lpCharWidth[i];
#endif
		if (lpWidthRel[i])
		    {
		    char    ch = 0x20;
		    short   delx;

		    x += lpWidthRel[i];
		    delx = JustifyX(lpdv, x);

		    for (;  delx > lpTos->BreakLen; delx -= lpTos->BreakLen)
			{
			WriteSpoolBuf(lpdv, &ch, 1);
			XMoveto(lpdv, lpTos->BreakLen, XM_RELATIVE | XM_UPDATE);
			}
		    }
		}

#if 0	// BUG: overwrite the round-off error accumulated while printing
	// the string. The cursor has been updated after printing the last
	// character. There is no need for another update.
	    XMoveto(lpdv, lpTos->x + lpTos->xExt, XM_UPDATE);
#endif
	    }
	}
    else
	{
	//WriteSpoolBuf(lpdv, lpTos->chStr, lpTos->count);
	OutputChar(lpdv, lpTos->chStr, lpTos->count);
	XMoveto(lpdv, lpTos->xExt, XM_UPDATE | XM_RELATIVE);
	}
#if 0
    if (lpTos->yExt)
	{
	YMoveto(lpdv, lpTos->yExt, YM_UPDATE);
	YMoveto(lpdv, lpTos->y, FALSE);
	}
#endif
    SetStyle(lpdv, lpTos->fStyle, 0);

    //SelectTOSFont(lpdv, lpTos->iFont, 0);
    // 11/19/90 (ZhanW) changed to handle downloading soft fonts.
    lpdv->iBestFont = lpTos->iFont;
    udUnSelectFont(lpdv, (LPFONTINFO)NULL);

    if (lpTos->fStyle & TO_XM_CR)
	// reset position after printing this font, hardware cannot keep
	// track of cursor position.
	XMoveto(lpdv, 0, XM_PHYSICAL);
}

//-------------------------------*SelectTOSFont*-------------------------------
// Action:  select or de-select the font based on the font id.
//	    It returns TRUE if a valid command is actually sent.
//	    Otherwise, return FALSE.
//-----------------------------------------------------------------------------

BOOL FAR PASCAL SelectTOSFont(lpdv, iFont, bSelect)
LPDV	    lpdv;
short	    iFont;	// index into lpdv's FONTMAP table.
short	    bSelect;
{
    LPFONTMAP	lpfm;
    OCD 	ocd;
    LPCD	lpcd;

    lpfm = (LPFONTMAP) GlobalLock(lpdv->hFontMap) + iFont;

    ocd  = bSelect? lpfm->oSelect: lpfm->oUnSelect;

    if (ocd != NOOCD)
	{
	lpcd = (LPCD) HeapLock((LPHEAP)&lpdv->hpCmd, ocd);
	WriteSpoolBuf(lpdv, lpcd->rgchCmd, lpcd->wLength);
	HeapUnlock((LPHEAP)&lpdv->hpCmd);
	}

    GlobalUnlock(lpdv->hFontMap);	// added 10/25/90 lins

    return (ocd == NOOCD ? FALSE : TRUE);
}

//------------------------*OutputLookAhead*-------------------------------
//  Action: examine the look-region and output strings as needed. This
//	    routine is tied to the HP DeskJet series printer look-ahead
//	    algorithm. Refer to the DeskJet technical reference manual
//	    for the explanation of "lookahead region", "text output box",
//	    and the algorithm.
//
//  Assumption: when this routine is called, all strings remaining in
//	    lpdv->hYPQ	satisfy that lpTos->y >= y.
//------------------------------------------------------------------------------

BOOL NEAR PASCAL OutputLookAhead(lpdv, y)
LPDV	lpdv;
short	y;	// the position of next row of graphics, in text units.
{
    LPFONTMAP	    lpfm;
    LPTEXTMETRIC    lptm;
    TOSCRIPT far *  lpTos;
    HANDLE  yPQ, yPQTemp;
    LPSTR   base;
    short   tag;
    short   sTextOutBox = 0;
    short   sLookAhead = lpdv->sLookAhead;

    yPQ = lpdv->hYPQ;
    base = GlobalLock(lpdv->hpTextOut.hHeap);
    lpfm = (LPFONTMAP) GlobalLock(lpdv->hFontMap);

    // initialize the queue for strings falling into the lookahead region
    if (!(yPQTemp = CreatePQ(CPQENTRY)))
	{
	DBMSG("UNIDRV:OutputLookAhead(): CreatePQ failed.\n");
	goto Exit;
	}

    // compute the size of text output box, which is the point
    // size of the largest font whose BASELINE falls into the look-ahead
    // region. ASSUME: all fonts align on baseline.

    //while ((tag = ExtractPQ(yPQ)) != PQERROR)
    while ((tag = MinPQ(yPQ)) != PQERROR)
	{
	BOOL	fInsertFailed;

	// extract all fonts falling into the lookahead region into a
	// separate priority queue.
	lpTos = (TOSCRIPT far *) (base + tag);

	// have exceeded the lookahead region? If so, end the search and
	// put the string back to its original queue.
	if (lpTos->y >= y + sLookAhead)
	    {
	    //InsertPQ(yPQ, tag, lpTos->y);
	    break;
	    }

	// take it out of the master queue and put it into the local output
	// queue.
	while (fInsertFailed = (InsertPQ(yPQTemp, tag, lpTos->y) == PQERROR))
	    if (SizePQ(yPQTemp, CPQENTRY) == PQERROR)
		break;
	if (fInsertFailed)
	    {
	    // put the string back and end the search
	    //InsertPQ(yPQ, tag, lpTos->y);
	    break;
	    }
	ExtractPQ(yPQ);

	lptm = & (((LPFONTMAP)(lpfm + lpTos->iFont))->tm);
	if (sTextOutBox < lptm->tmHeight)
	    sTextOutBox = lptm->tmHeight;
	}

    // output all the strings falling into the text output box
    if (sTextOutBox)
	{
	// prevent further lookahead for this graphics row and switch the queue
	lpdv->sLookAhead = 0;
	lpdv->hYPQ = yPQTemp;

	// insert remaining strings back to the original PQ after printing.
	if (chLineOut(lpdv, y + sTextOutBox))
	    while ((tag = ExtractPQ(yPQTemp)) != PQERROR)
		{
		lpTos = (TOSCRIPT far *) (base + tag);
		InsertPQ(yPQ, tag, lpTos->y);
		}

	lpdv->hYPQ = yPQ;
	lpdv->sLookAhead = sLookAhead;
	}

    DeletePQ(yPQTemp);

Exit:
    GlobalUnlock(lpdv->hpTextOut.hHeap);
    GlobalUnlock(lpdv->hFontMap);

    return (MinPQ(lpdv->hYPQ) != PQERROR);
}
