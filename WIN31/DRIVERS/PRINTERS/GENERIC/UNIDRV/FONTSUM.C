//---------------------------------------------------------------------------
// File: FontSum.c
// Segment: ENABLE
//
//  This file contains routines for managing the font summary file. The
//  interface routines are:
//	MakeFontSumName(HANDLE, LPDM, LPSTR, short);
//	CheckValidFontSum(LPSTR, LPDM, LPSHORT, LPSHORT);
//	FontSumToFontMap(int, LPFONTMAP, LPDV, BOOL);
//	SaveFontSum(LPSTR, LPDM, LPFONTMAP, LPDV);
//	DeleteFontSum(LPSTR);
//
// Created: 02/04/91	by  ZhanW (Zhanbing Wu)
//
//------------------------------------------------------------------------------

#include "generic.h"

#define MAX_NUM_FONTS	16
#define MAX_STRING_HEAP 512

//---------------------*GetShortModuleName*-------------------------------------
// Action: extract the short module name (<= 8 characters) of the given
//	   module and return the length of the name (not including the
//	   null terminator).
//
//------------------------------------------------------------------------------

short FAR PASCAL GetShortModuleName(hMd, lpBuf, sMax)
HANDLE	hMd;	// handle to the module
LPSTR	lpBuf;	// long pointer to the string buffer
short	sMax;	// max string length allowed.
{
    short   count = 0;
    LPSTR   lpTmp;
    LPSTR   lpLastSlash = lpBuf - 1;
    LPSTR   lpLastDot	= NULL;

    if (!(count = GetModuleFileName(hMd, lpBuf, sMax)))
	return 0;
    // take out the path name and the suffix.
    for (lpTmp = lpBuf; *lpTmp != 0; INCPTR(lpTmp))
	{
	if (*lpTmp == '\\' || *lpTmp == ':')	// take care "c:foo" cases.
	    lpLastSlash = lpTmp;
	else if (*lpTmp == '.')
	    lpLastDot = lpTmp;
	}
    // calculate how many bytes in the short module name
    if (lpLastDot > lpLastSlash)
	count = lpLastDot - lpLastSlash - 1;
    else
	count = lpTmp - lpLastSlash - 1;

    // move the name to the beginning of the buffer.
    if (lpLastSlash >= lpBuf)
	{
	INCPTR(lpLastSlash);
	Copy(lpBuf, lpLastSlash, count);
	}
    *(lpBuf + count) = '\0';

    return count;
}

//---------------------*MakeFontSumName*----------------------------------------
//  Action: compose the font summary file name and return it in the given
//	buffer.
//	NOTE: the font summary file is on per model per orientation basis.
//	It is formed by:   <Windows directory><driver-name>.<P/L><xx>
//	where, for the first letter in the extension: 'P' for portrait;
//	and 'L' for landscape. The last 2 letters in the extension are the
//	hexdecimal representation of the model id minus 1. As stated in GPC spec,
//	all model id's are less than or equal to 256.
//------------------------------------------------------------------------------

VOID FAR PASCAL MakeFontSumName(hMd, lpdm, lpFSName, sMax, bRotateFont)
HANDLE	hMd;
LPDM	lpdm;
LPSTR	lpFSName;   // buffer to hold the font summary file name.
short	sMax;	    // max length for the file name
BOOL	bRotateFont;// capable of rotating fonts?
{
    char    szModuleName[MAX_FILE_PATHNAME];
    short   path_count, name_count;
    short   sID = lpdm->dx.rgindex[HE_MODELDATA];

    // use the Windows directory path as the prefix to the font sum file
    path_count = GetWindowsDirectory(lpFSName, sMax);
    if (path_count == 0 || path_count > sMax - 21)    // 21 = 2 * 8 (DBCS) + 5
	{
	// can't make a font summary name
	return;
	}
    if (!(name_count = GetShortModuleName(hMd, (LPSTR)szModuleName, sizeof(szModuleName))))
	{
	lpFSName[0] = '\0';
	return;
	}
    // compose the font summary file name
    lpFSName += path_count;
    if (*(lpFSName - 1) != '\\')
	*lpFSName++ = '\\';

    // copy the driver's module name (max: 8 chars)
    Copy(lpFSName, (LPSTR)szModuleName, name_count);
    lpFSName += name_count;

    // append the font summary file extension
    *lpFSName++ = '.';
    // append the orientation character. 'X' stands for either orientation.
    *lpFSName++ = bRotateFont ? 'X' :
		    (lpdm->dm.dmOrientation == DMORIENT_PORTRAIT ? 'P' : 'L');

    // append the model id string. Use hexedecimal #. Range: 00..FF
    *lpFSName++ = grgHexDigits[(sID & 0x00F0) >> 4];
    *lpFSName++ = grgHexDigits[(sID & 0x000F)];
    *lpFSName = '\0';

}

//-------------------------*CheckValidFontSum*----------------------------------
// Action: check if the given font summary file is valid. If valid, return
//  the file handle (the file has been opened) and fill in the # of fonts
//  and the size of the command heap. If not valid, return -1.
//
//------------------------------------------------------------------------------

int NEAR PASCAL CheckValidFontSum(lpFSName, lpdm, xdpi, ydpi, wDrvVers,
				  aPort, lpNumFonts, lpCmdHeapSize)
LPSTR	lpFSName;
LPDM	lpdm;
short	xdpi, ydpi;	// current text resolution
WORD	wDrvVers;	// mini driver version #
ATOM	aPort;		// atomized port name.
LPSHORT lpNumFonts;	// buffer to hold the total # of fonts available
LPSHORT lpCmdHeapSize;	// buffer to hold the command heap size required.
{
    int 	hFile;
    FONTSUMHDR	fontSumHdr;
    short	i;
    char	szPortName[MAX_STRING_LENGTH];

    if (lpFSName[0] == '\0'||
	(hFile = _lopen(lpFSName, OF_READ | OF_SHARE_DENY_WRITE)) < 0)
	return -1;

    // check if this font summary is valid.
    // read the font summary header
    if (_lread(hFile, (LPSTR)&fontSumHdr, sizeof(FONTSUMHDR)) < sizeof(FONTSUMHDR))
	goto error_exit;

    // check the file format and mini driver version stamp first
    if (fontSumHdr.wVersion != FONT_SUM_VERSION ||
	fontSumHdr.wHdrSize != sizeof(FONTSUMHDR) ||
	fontSumHdr.wDrvVers != wDrvVers)
	goto error_exit;

    if (fontSumHdr.xdpi != xdpi || fontSumHdr.ydpi != ydpi)
	goto error_exit;

    // check if the port names match. Soft fonts are associated with a port.
    // Changing ports will lose soft fonts if not copying them explicitly.
    if (fontSumHdr.sPortLen >= sizeof(szPortName))
	goto error_exit;
    if (_lread(hFile, (LPSTR)szPortName, fontSumHdr.sPortLen) < fontSumHdr.sPortLen)
	goto error_exit;
    if (GlobalFindAtom(szPortName) != aPort)
	goto error_exit;

    if (fontSumHdr.sModelID != lpdm->dx.rgindex[HE_MODELDATA] ||
	(fontSumHdr.orient && fontSumHdr.orient != lpdm->dm.dmOrientation) ||
	fontSumHdr.sNumCarts != lpdm->dx.dmNumCarts)
	goto error_exit;

    for (i = 0; i < lpdm->dx.dmNumCarts; i++)
	if (fontSumHdr.rgFontCarts[i] != lpdm->dx.rgFontCarts[i])
	    goto error_exit;

    // this is a valid font summary
    *lpNumFonts = fontSumHdr.wNumFonts;
    *lpCmdHeapSize = fontSumHdr.wCmdHeapSize;
    return hFile;

error_exit:
    _lclose(hFile);
    return -1;
}

//-------------------------*FontSumToFontMap*-----------------------------------
// Action: map the font summary information into FONTMAP information and
//	   atomize all the strings. The memory for the FONTMAP array and
//	   the command heap (if any) have been allocated.
//	   NOTE: this routine is called only after the font summary file
//	   has been successfully opened. At this time, the file pointer is
//	   at the first FONTMAP structure.
//------------------------------------------------------------------------------

BOOL NEAR PASCAL FontSumToFontMap(hFile, lpfm, lpdv, bOutput)
int	    hFile;	  // handle to the font summary file (already opened)
LPFONTMAP   lpfm;	// pointer to the FONTMAP array memory
LPDV	    lpdv;
BOOL	    bOutput;	// flag if this is built for output or not.
{
    FONTSUMHDR	fontSumHdr;
    short	i;
    HANDLE	hMem = NULL;
    char	strHeap[MAX_STRING_HEAP];
    WORD	wStrHeapSize = MAX_STRING_HEAP;
    LPSTR	lpStrHeap;
    BOOL	result = FALSE;

    _llseek(hFile, 0L, 0);
    _lread(hFile, (LPSTR)&fontSumHdr, sizeof(FONTSUMHDR));

    // skip over the port name
    _llseek(hFile, fontSumHdr.sPortLen, 1);

    if ((wStrHeapSize = fontSumHdr.wStrHeapSize) > MAX_STRING_HEAP)
	{
	if (!(hMem = GlobalAlloc(GHND, wStrHeapSize)))
	    return FALSE;
	lpStrHeap = GlobalLock(hMem);
	}
    else
	lpStrHeap = (LPSTR)strHeap;

    if (_lread(hFile, lpStrHeap, wStrHeapSize) != wStrHeapSize)
	goto clean_up;

    // read all FONTMAP entries which follow the string table.
    if (_lread(hFile, (LPSTR)lpfm, sizeof(FONTMAP) * fontSumHdr.wNumFonts) !=
				   sizeof(FONTMAP) * fontSumHdr.wNumFonts)
	goto clean_up;

    lpdv->nFonts = fontSumHdr.wNumFonts;
    if (lpdv->dlctl.dwPhysMem < fontSumHdr.dwFontMem)
	{
	lpdv->dlctl.dwPhysMem = 0;
	DBMSG("UNIDRV: Not enough printer memory for permanent soft fonts!\n");
	}
    else
	lpdv->dlctl.dwPhysMem -= fontSumHdr.dwFontMem;
    lpdv->dlctl.sNumDownFonts = fontSumHdr.wNumPermFonts;

    // read the command heap for output
    if (bOutput)
	{
	// the command heap follows the FONTMAP array.
#if 0
	if (_llseek(hFile, fontSumHdr.dwCmdOffset, 0) < 0)
	    goto clean_up;
#endif
	if (_lread(hFile, (LPSTR)GlobalLock(lpdv->hpCmd.hHeap),
		   fontSumHdr.wCmdHeapSize) < fontSumHdr.wCmdHeapSize)
	    goto clean_up;
	GlobalUnlock(lpdv->hpCmd.hHeap);
	lpdv->hpCmd.oHeap = fontSumHdr.wCmdHeapSize;
	 }

    // go through each FONTMAP struct to atomize all the strings used.
    // Strings immediately follow the font summary header.
    for (i = 0; i < fontSumHdr.wNumFonts; i++, lpfm++)
	{
	switch (lpfm->iFontType)
	{
	case RES_FONT:
	    break;
	case CART_FONT:
	    // read the cartridge PCM file name
	    FontSumStrToAtom(lpStrHeap, (LPSTR) &(lpfm->u.CartFont.aPCMFileName));
	    break;
	case SOFT_FONT:
	    // read the PFM file name and the download file name
	    FontSumStrToAtom(lpStrHeap, (LPSTR) &(lpfm->u.SoftFont.aPFMFileName));
	    FontSumStrToAtom(lpStrHeap, (LPSTR) &(lpfm->u.SoftFont.aDLFileName));
	    break;
	}
	// read the font face name
	FontSumStrToAtom(lpStrHeap, (LPSTR) &(lpfm->aFaceName));

	// if there is a NULL atom, we can't do anything about it!
	}
	result = TRUE;

clean_up:
    if (hMem)
	{
	GlobalUnlock(hMem);
	GlobalFree(hMem);
	}
    return result;
}

//-------------------------*SaveFontSum*----------------------------------------
// Action: save the FONTMAP information to the font summary file.
//	    For repeated strings, save out only one copy. Use an internal
//	    table to keep track of it.
//------------------------------------------------------------------------------

BOOL NEAR PASCAL SaveFontSum(lpFSName, lpdm, lpfm, lpdv, xdpi, ydpi,
			     wDrvVers, aPort)
LPSTR	    lpFSName;
LPDM	    lpdm;
LPFONTMAP   lpfm;	    // pointer to the FONTMAP array
LPDV	    lpdv;
short	    xdpi, ydpi;     // fonts' digitalized resolution
WORD	    wDrvVers;	    // mini driver version stamp.
ATOM	    aPort;	    // atomized port name
{
    int 	hFile;
    FONTSUMHDR	fontSumHdr;
    DWORD	dwSize = 0;	// size of the font summary file
    WORD	wSizeOfFM;	// size of whole fontmap array
    WORD	wStrHeapSize = 0;
    short	i;
    BOOL	result = FALSE;
    HANDLE	hMemFM = NULL;
    LPFONTMAP	lpfmCopy;
    HANDLE	hMemTable = NULL;
    AOPAIR	aotable[MAX_NUM_FONTS * 3]; // at most 3 atoms per FONTMAP
    LPAOPAIR	lpaotable;
    WORD	tmp;
    char	szPortName[MAX_STRING_LENGTH];

    // font summary file is hidden from the end user.
    if (lpFSName[0] == '\0'|| (hFile = _lcreat(lpFSName, 0)) < 0)
	return FALSE;

    // save  the whole FONTMAP array and the command heap.
    fontSumHdr.wVersion  = FONT_SUM_VERSION;
    fontSumHdr.wHdrSize  = sizeof(FONTSUMHDR);
    fontSumHdr.wDrvVers  = wDrvVers;
    fontSumHdr.sModelID  = lpdm->dx.rgindex[HE_MODELDATA];
    fontSumHdr.orient	 = (lpdv->fMDGeneral & MD_ROTATE_FONT_ABLE) ?
					      0 : lpdm->dm.dmOrientation;
    fontSumHdr.xdpi	 = xdpi;
    fontSumHdr.ydpi	 = ydpi;

    // the port name length should include the null terminator.
    fontSumHdr.sPortLen  = 1 + GlobalGetAtomName(aPort, szPortName, sizeof(szPortName));

    fontSumHdr.sNumCarts = lpdm->dx.dmNumCarts;
    for (i = 0; i < lpdm->dx.dmNumCarts; i++)
	fontSumHdr.rgFontCarts[i] = lpdm->dx.rgFontCarts[i];

    fontSumHdr.wNumFonts = lpdv->nFonts;
    fontSumHdr.dwFontMem = ((DWORD)lpdm->dx.dmMemory << 10) - lpdv->dlctl.dwPhysMem;
    fontSumHdr.wNumPermFonts = lpdv->dlctl.sNumDownFonts;

    // leave space for the font summary header
    if (_llseek(hFile, sizeof(FONTSUMHDR), 0) < 0)
	goto clean_up;

    // write out the port name
    if (_lwrite(hFile, szPortName, fontSumHdr.sPortLen) != fontSumHdr.sPortLen)
	goto clean_up;

    // write out all the name strings in each FONTMAP structure and
    // replace all ATOM's by the corresponding file offset (< 65536 bytes).
    if (fontSumHdr.wNumFonts > MAX_NUM_FONTS)
	{
	if (!(hMemTable = GlobalAlloc(GHND, fontSumHdr.wNumFonts * 3 *
				      sizeof(AOPAIR))))
	    goto clean_up;
	lpaotable = (LPAOPAIR) GlobalLock(hMemTable);
	}
    else
	lpaotable = (LPAOPAIR)aotable;
    // make sure it's empty.
    lpaotable->aName = NULL;

    // make a copy of FONTMAP array since we want to replace all atoms by
    // the corresponding file offset but we cannot modify the pass-in lpfm
    wSizeOfFM = sizeof(FONTMAP) * fontSumHdr.wNumFonts;
    if (!(hMemFM = GlobalAlloc(GHND, wSizeOfFM + sizeof(FONTMAP))))
	goto clean_up;
    lpfmCopy = (LPFONTMAP)GlobalLock(hMemFM);
    Copy((LPSTR)lpfmCopy, (LPSTR)lpfm, wSizeOfFM + sizeof(FONTMAP));

    for (i = 0; lpfmCopy[i].aFaceName != NULL; i++)
	{
	switch (lpfmCopy[i].iFontType)
	{
	case RES_FONT:
	    break;
	case CART_FONT:
	    // write the cartridge PCM file name
	    wStrHeapSize += FontSumAtomToStr(hFile, wStrHeapSize,
				(LPSTR)&(lpfmCopy[i].u.CartFont.aPCMFileName),
				lpaotable);
	    break;

	case SOFT_FONT:
	    // write the PFM file name and the download file name
	    wStrHeapSize += FontSumAtomToStr(hFile, wStrHeapSize,
				(LPSTR) &(lpfmCopy[i].u.SoftFont.aPFMFileName),
				lpaotable);
	    wStrHeapSize += FontSumAtomToStr(hFile, wStrHeapSize,
				(LPSTR)&(lpfmCopy[i].u.SoftFont.aDLFileName),
				lpaotable);
	    break;
	}
	// read the font face name
	wStrHeapSize += FontSumAtomToStr(hFile, wStrHeapSize,
				(LPSTR)&(lpfmCopy[i].aFaceName), lpaotable);
	}

    // write out the font map array
    fontSumHdr.wStrHeapSize = wStrHeapSize;
    dwSize = sizeof(FONTSUMHDR) + wStrHeapSize;
    fontSumHdr.dwFontMapOffset = dwSize;
    if (_lwrite(hFile, (LPSTR)lpfmCopy, wSizeOfFM) != wSizeOfFM)
	goto clean_up;
    dwSize += wSizeOfFM;

    // write out the command heap
    fontSumHdr.dwCmdOffset = dwSize;
    fontSumHdr.wCmdHeapSize = (WORD)lpdv->hpCmd.oHeap;
    result = (_lwrite(hFile, GlobalLock(lpdv->hpCmd.hHeap),
		      fontSumHdr.wCmdHeapSize) == fontSumHdr.wCmdHeapSize);
    GlobalUnlock(lpdv->hpCmd.hHeap);
    dwSize += fontSumHdr.wCmdHeapSize;

    if (result)
	{
	fontSumHdr.dwSize = dwSize;
	// write the font summary header
	if (_llseek(hFile, 0L, 0) < 0)
	    goto clean_up;
	result = (_lwrite(hFile, (LPSTR)&fontSumHdr, sizeof(FONTSUMHDR))
						  == sizeof(FONTSUMHDR));
	}
clean_up:
    if (hMemTable)
	{
	GlobalUnlock(hMemTable);
	GlobalFree(hMemTable);
	}
    if (hMemFM)
	{
	GlobalUnlock(hMemFM);
	GlobalFree(hMemFM);
	}
    _lclose(hFile);
    return result;
}

//-----------------------*DeleteFontSum*-----------------------------------------
// Action: delete the given font summary file by making its file size zero
//	(supposedly more efficient).
//
//------------------------------------------------------------------------------

VOID FAR PASCAL DeleteFontSum(lpFSName)
LPSTR	lpFSName;
{
    int hFS;	    // handle to the font summary file

    if (lpFSName[0] == '\0' || (hFS = _lcreat(lpFSName, 0)) < 0)
	return;
    // the file size has been truncated to zero
    _lclose(hFS);

}


//-----------------------------*FontSumStrToAtom*-------------------------------
// Action: read the null-terminated string in the given font summary file
//	   and atomize it. Return TRUE of successful.
//	This routine covers font face name, PCM file name, PFM file name
//	and soft font donwload file name appearing in FONTMAP structure.
//------------------------------------------------------------------------------

BOOL NEAR PASCAL FontSumStrToAtom(lpStrHeap, lpInOut)
LPSTR	lpStrHeap;	// pointer to the string heap
LPSTR	lpInOut;	// in: string offset in file;  out: atom handle.
{
    BOOL    result  = FALSE;
    short   strOffset;

    if (lpInOut && (strOffset = *((LPSHORT)lpInOut)) >= 0)
	result = (*((ATOM FAR *)lpInOut) = GlobalAddAtom(lpStrHeap + strOffset))
		 != NULL;
    else if (lpInOut)
	// maybe NULL download file name
	*((ATOM FAR *)lpInOut) = NULL;

    return result;
}

//-----------------------------*FontSumAtomToStr*-------------------------------
// Action: write out the atomized string in the given font summary file
//	   and return its length ONLY if it hasn't been written out.
//	   Meanwhile, replace the given atom handle by the corresponding
//	   string's offset relative to the beginning of the string table.
//	This routine covers font face name, PCM file name, PFM file name
//	and soft font donwload file name appearing in FONTMAP structure.
//
//  ASSUMPTION: the file pointer is at the right place for output.
//------------------------------------------------------------------------------

WORD NEAR PASCAL FontSumAtomToStr(hFile, wStrOffset, lpInOut, lpaotable)
int	hFile;
WORD	wStrOffset;	// offset relative to the beginning of string table
LPSTR	lpInOut;	// in: atom handle;  out: the string's file offset
LPAOPAIR    lpaotable;	// atom-offset pair table
{
    WORD    count = 0;
    ATOM    aName;

    if (lpInOut && (aName = * ((ATOM FAR *)lpInOut)))
	{
	short	i;

	for (i = 0; lpaotable[i].aName && lpaotable[i].aName != aName; i++)
	    ;
	if (!lpaotable[i].aName)
	    {
	    WORD    wLength;
	    char    szName[MAX_FILE_PATHNAME];

	    // write out the null-terminator too.
	    if ((wLength = GlobalGetAtomName(aName, szName, sizeof(szName))) &&
		(count = _lwrite(hFile, szName, wLength + 1)) == wLength + 1)
		{
		*((LPSHORT)lpInOut) = (short) wStrOffset;
		lpaotable[i].aName   = aName;
		lpaotable[i].offset = (short) wStrOffset;
		lpaotable[i+1].aName = NULL;
		}
	    else
		*((LPSHORT)lpInOut) = -1;
	    }
	else
	    *((LPSHORT)lpInOut) = lpaotable[i].offset;
	}
    else if (lpInOut)
	*((LPSHORT)lpInOut) = -1;

    return count;
}
