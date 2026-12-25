//------------------------------------------------------------------------------
// File:    FontMap.c
// Segment: ENABLE
//
//  This file contains routines for building the font map. Interface calls:
//	BuildFontMapTable(lpdv, hMd, lpdh, lpdm, xdpi, ydpi, bOutput);
//
// Created: 02/04/91 by ZhanW
//
//-----------------------------------------------------------------------------

#include "generic.h"
#include "djfont.h"

#define SELECTIVE_FONT_SUM
#define DESKJET_FONT

//----------------------------------------------------------------------------//
// Function:	BuildFontMapTable					      //
//									      //
// Action:	Build a table of fonts available on this model. 	      //
//		This table will accelerate font enumeration and realization.  //
//		Allocate the global memory needed  to store  the table.       //
//									      //
//  Parameters: lpdv							      //
//		hMd		Module handle of the Mini Driver.	      //
//		lpdh		data header
//		lpdm		current device mode
//		xdpi, ydpi	text resolution  units			      //
//		bOutput 	flag if this font table is used for output or //
//				just info context in which case do  not build //
//				select/unselect OCD's if bOutput is false.    //
//									      //
// Return:	Memory handle to global memory containing the table, or       //
//		NULL if the table is not built.
//
// Modified:
//	04/16/91 ZhanW	add allocating memory for the list of downloaded
//		    soft font id's. The list should be long enough for both
//		    portrait and landscape soft fonts.
//	05/16/91 LinS	Use lpdv->chSpool to for temp buffer to merge files.
//		    It should not contain any data before entering BuildFontMap.
//----------------------------------------------------------------------------//

#define MAX_RES_FONTS	(CCHSPOOL/sizeof(short))  // max # of mini driver's internal fonts

HANDLE FAR PASCAL BuildFontMapTable(lpdv, hMd, lpdh, lpdm, xdpi, ydpi, bOutput)
LPDV	    lpdv;
HANDLE	    hMd;
LPDH	    lpdh;
LPDM	    lpdm;
short	    xdpi, ydpi;     // current text resolution
BOOL	    bOutput;
{
    short	nFonts = 0; // estimated total number of fonts
    short	nResFonts;  // # of internal fonts (part of driver's resource)
    short	nCartFonts; // # of external cartridge fonts
    short	nSoftFonts; // # of soft fonts (both perm and temp)
    short	sMaxSoftFonts;	// total # of soft fonts installed (P & L)
    LPSHORT	lpResFontIds;
    char	szAppName[MAX_STRING_LENGTH];
    char	szFSName[MAX_FILE_PATHNAME];
    char	szBuffer[MAX_STRING_LENGTH];
    HANDLE	hMem = NULL;
    LPFONTMAP	lpfm, lpfmBegin;
    short	sCmdHeapSize;
    int 	hFS;		// handle to the font summary file
    BOOL	result = FALSE;
    BOOL	bUseFontSum = TRUE;    // use font summary optimization?
#ifdef SELECTIVE_FONT_SUM
    LPMODELDATA lpModelData;

    // use font summary only for PCL printers which supports either
    // downloading soft fonts or cartridges.
    lpModelData = (LPMODELDATA) GetTableInfo(lpdh, HE_MODELDATA, lpdm);
    bUseFontSum = ((lpdh->fTechnology & GPC_TECH_PCL4) &&
		      (lpdm->dx.rgindex[HE_DOWNLOADINFO] >= 0 ||
		       lpModelData->sCartSlots > 0));
#endif

    // If the device can do nothing else except (maybe) raster graphics,
    // do not build the font map table.
    if (!(lpdv->fText & ~TC_RA_ABLE))
	return NULL;

    // get info on total # of soft fonts installed.
    GetShortModuleName(lpdv->hMd, szAppName, sizeof(szAppName));
#ifdef LEGACY_BUG
    // hardcode PCL driver name in order to satisfy both apps using
    // [HPPCL,<port>] section (such as some font packages) and
    // apps containing buggy special code for HPPCL printers
    // (such as Legacy).	07/17/91
    if ((lpdh->fTechnology & GPC_TECH_PCL4) &&
	!(lpModelData->fGeneral & MD_SERIAL))
	lstrcpy(szAppName, "HPPCL");
#endif
    GlobalGetAtomName(lpdv->aPort, (LPSTR)szBuffer, sizeof(szBuffer));
    MakeAppName(szAppName, szBuffer, sizeof(szAppName));
    sMaxSoftFonts = GetProfileInt(szAppName, "SoftFonts", 0);
    if (lpdm->dx.rgindex[HE_DOWNLOADINFO] < 0)
	// doesn't support soft fonts
	sMaxSoftFonts = 0;

    if (!bUseFontSum)
	goto build_fontmap;

    MakeFontSumName(hMd, lpdm, szFSName, sizeof(szFSName),
		    lpdv->fMDGeneral & MD_ROTATE_FONT_ABLE);

    if ((hFS = CheckValidFontSum(szFSName, lpdm, xdpi, ydpi, lpdh->wVersion,
				 lpdv->aPort, &nFonts, &sCmdHeapSize)) >= 0)
	{
	// there is a valid font summary file. Read it in and return.
	if (bOutput && !HeapInit(&lpdv->hpCmd, sCmdHeapSize))
	    {
	    _lclose(hFS);
	    return NULL;
	    }

	if (!(hMem = GlobalAlloc(GHND, (LONG)((LONG)(nFonts + 2) * sizeof(FONTMAP)))))
	    {
	    if (bOutput)
		HeapDestroy(&lpdv->hpCmd);
	    _lclose(hFS);
	    return NULL;
	    }

	lpfm = (LPFONTMAP) GlobalLock(hMem);
	// reserve the 1st entry for TT font
	result = FontSumToFontMap(hFS, ++lpfm, lpdv, bOutput);
	GlobalUnlock(hMem);
	_lclose(hFS);

	if (result)
	    return hMem;
	else
	    {
	    DBMSG("UniDrv:BuildFontMapTable: FontSumToFontMap failed!\n");
	    if (bOutput)
		HeapDestroy(&lpdv->hpCmd);
	    GlobalFree(hMem);
	    return NULL;
	    }
	}

    // If there is no valid font summary, build one.

build_fontmap:

    // allocate heap memory for font selection escapes.
    if (bUseFontSum || bOutput)
	if (!HeapInit(&lpdv->hpCmd, CCHLOCALHEAP))
	    return NULL;

    lpResFontIds = (LPSHORT) lpdv->chSpool;

    // gather all internal fonts' rc id into one list. Remove repeats.
    nResFonts = GetResFontIDs(lpdv, lpdh, lpdm, lpResFontIds);

    // estimate total # of fonts available: internal fonts, soft fonts, and
    // external cartridge fonts.
    nFonts = nResFonts + sMaxSoftFonts +
	     //MAX_FONTS_PER_CART * max(0, lpdm->dx.dmNumCarts);
	     GetNumCartFonts(lpdh, lpdm, (LPSTR)szAppName);

#ifdef DESKJET_FONT
    if (lpdv->sLookAhead > 0)	// DeskJet printers
	nFonts *= MAX_PERMS;
#endif

    // allocate memory to hold font map table based on the esitmation.
    // plus 1 for TT font and 1 for null-terminated table
    if (!(hMem = GlobalAlloc(GHND, (LONG)((LONG)(nFonts + 2) * sizeof(FONTMAP)))))
	{
	DBMSG("UniDrv:BuildFontMapTable(): not enough memory!\n");
	if (bUseFontSum || bOutput)
	    HeapDestroy(&lpdv->hpCmd);
	return NULL;
	}

    // NEXT, build font mapping table which will be used in enumerating fonts
    // and finding the best matched font for the given logical font.
    // The listing order is: internal fonts, external cartridge fonts,
    // and then soft fonts (permenent and temporary soft fonts are mixed).

    lpfm = (LPFONTMAP) GlobalLock(hMem);

    // the 1st entry is reserved for True-Type fonts. No TT facename yet
    lpfm->iFontType  = TT_FONT;
    lpfm->aFaceName = 0;
    lpfmBegin = ++lpfm;

    // map all internal fonts (both ROM fonts and cartridge fonts).
    nResFonts = BuildResFontFM(lpdv, hMd, nResFonts, lpResFontIds,
			       xdpi, ydpi, lpfm);
    lpfm += nResFonts;

    // map all external cartridge fonts, assuming there is enough space in
    // FONTMAP array.
    nCartFonts = BuildCartFontFM(lpdv, lpdh, lpdm, szAppName, xdpi, ydpi, lpfm);
    lpfm += nCartFonts;

    if (sMaxSoftFonts > 0)
	{
	nSoftFonts = BuildSoftFontFM(lpdv, lpdm, szAppName, xdpi, ydpi, lpfm);
	lpfm += nSoftFonts;
	}

    // end the list of font map by a NULL face name.
    lpfm->aFaceName = 0;

    // unlock memory before re-alloc
    GlobalUnlock(hMem);

    // shrink the FONTMAP table if necessary.
    if (lpfm - lpfmBegin < nFonts)
	GlobalReAlloc(hMem, (DWORD) (lpfm - lpfmBegin + 2) * sizeof(FONTMAP),
		      GMEM_MOVEABLE);
    nFonts = lpfm - lpfmBegin;
    lpdv->nFonts = nFonts;

    if (bUseFontSum &&
	!SaveFontSum(szFSName, lpdm, lpfmBegin, lpdv, xdpi, ydpi,
		     lpdh->wVersion, lpdv->aPort))
	{
	DBMSG("UniDrv:BuildFontMapTable: SaveFontSum failed.\n");
	DeleteFontSum(szFSName);
	}

    if (bUseFontSum && !bOutput)
	HeapDestroy(&lpdv->hpCmd);

    return hMem;
}

//-------------------------*GetResFontIDs*---------------------------------
// Action:
//     Collect a list of resource id's for the available internal fonts
//     (assuming there are no more than MAX_RES_FONTS = 256 of them).
//     Eliminate repeats and merge them into an ordered list which is
//     returned in the given buffer.
//     This function returns the total # of internal fonts.
//
// History:
//	ZhanW:	Created
//	LinS:	5/16/91 - Remove rgDest - Stack overflow.
//------------------------------------------------------------------------------

short NEAR PASCAL GetResFontIDs(lpdv, lpdh, lpdm, lpDestBuf)
LPDV	lpdv;
LPDH	lpdh;
LPDM	lpdm;
LPSHORT   lpDestBuf;	  // can hold MAX_RES_FONTS # of integers
{
    short	i, j;
    LPMODELDATA lpModelData;
    LPSTR	lpHeap;
    LPFONTCART	lpFontCart;
    short	iOrient, iOrientOffset;
    short	rgSrcBuf[MAX_RES_FONTS];
//  short	rgDestBuf[MAX_RES_FONTS];
    LPSHORT	lpBase, lpResult;
    BOOL	bFlipFlop = FALSE;
    short	nFonts = 0;	// number of internal fonts

    lpModelData = (LPMODELDATA) GetTableInfo(lpdh, HE_MODELDATA, lpdm);
    lpHeap = (LPSTR)lpdh + lpdh->loHeap;
    iOrient = (lpdv->fMode & PF_LANDSCAPE) ? 1: 0;
    // if a printer can rotate fonts, then it can rotate both portrait fonts
    // and landscape fonts.
    iOrientOffset = (lpdv->fMDGeneral & MD_ROTATE_FONT_ABLE) ? 1 : 0;

    rgSrcBuf[0] = 0;
    lpBase = (LPSHORT)rgSrcBuf;
//  lpDest = (LPSHORT)rgDestBuf;

    // look at resident (ROM) fonts first.
    for (j = 0; j <= iOrientOffset; j++)
	{
	nFonts = MergeFonts(
		    bFlipFlop ? lpDestBuf : lpBase ,
		    (LPSHORT) ((LPSTR)lpdh + lpdh->loHeap +
			lpModelData->rgoi[MD_OI_PORT_FONTS + (iOrient + j) % 2]),
		    bFlipFlop ? lpBase : lpDestBuf);
	bFlipFlop = !bFlipFlop;
	}

    // then, look at internal cartridge fonts.
    for (i = 0; i < lpdm->dx.dmNumCarts; i++)
	{
	lpFontCart = (LPFONTCART) GetTableInfo(lpdh, HE_FONTCART,
				      (LPDM)(LONG)lpdm->dx.rgFontCarts[i]);
	if (!lpFontCart)
	    continue;

	if (nFonts >= MAX_RES_FONTS - 20)
	    {
	    DBMSG("UNIDRV:GlEnable(): # of internal fonts is almost 256! Throw away.\n");
	    break;
	    }

	for (j = 0; j <= iOrientOffset; j++)
	    {
	    nFonts = MergeFonts(
			bFlipFlop ? lpDestBuf : lpBase ,
			(LPSHORT) (lpHeap + lpFontCart->orgwPFM[FC_ORGW_PORT
						+ (iOrient + j) % 2]),
			bFlipFlop ? lpBase : lpDestBuf);
	    bFlipFlop = !bFlipFlop;
	    }
	}

    // copy the result into the given buffer
    if (!bFlipFlop)
	CopyWord(lpDestBuf, lpBase, nFonts);

//  lpResult = bFlipFlop ? lpDestBuf: lpBase;
//  for (i = 0; i < nFonts; i++)
//	lpDestBuf[i] = lpResult[i];

    // make it null-terminated.
    lpDestBuf[nFonts] = 0;

    // make sure the default font is the first in the list
    {
    short   sDefaultFontID = lpModelData->sDefaultFontID;

    for (i = 0; i < nFonts && sDefaultFontID != lpDestBuf[i]; i++)
	;
    if (i < nFonts && i > 0)
	swap((LPSHORT) &lpDestBuf[0], (LPSHORT) &lpDestBuf[i]);
    }

    return nFonts;
}

//--------------------------*MakeAppName*---------------------------------------
// Action:  compose the <printer,port> name for reading the profile data
//	Return the length of the actual application name. Return -1 if fails.
//
//------------------------------------------------------------------------------

short FAR PASCAL MakeAppName(lpAppName, lpPortName, max)
LPSTR	lpPortName, lpAppName;
short	max;	   // max length for 'lpAppName'.
{
    short   length, count;
    LPSTR   lpTmp;
    LPSTR   lpLastColon = NULL;

    length = lstrlen(lpAppName);

    if (!lpPortName)
	return length;

    if (length == 0 || length > max - lstrlen(lpPortName))
	return -1;

    // insert the comma
    lpAppName[length++] = ',';

    // append the port name but do not want the last ':', if any.
    for (lpTmp = lpPortName ; *lpTmp; INCPTR(lpTmp))
	if (*lpTmp == ':')
	    lpLastColon = lpTmp;
    if (lpLastColon && lpLastColon == lpTmp - 1)
	count = lpLastColon - lpPortName;
    else
	count = lpTmp - lpPortName;

    Copy((LPSTR)&lpAppName[length], lpPortName, count);
    length += count;

    // make it null-terminated.
    lpAppName[length] = '\0';

    return length;
}

//----------------------------*BuildResFontFM*---------------------------------
//  Action: build font map table for internal fonts and return the actual
//	# of FONTMAP entries used.
//
//-----------------------------------------------------------------------------

short NEAR PASCAL BuildResFontFM(lpdv, hMd, nResFonts, lpResFontIDs,
				 xdpi, ydpi, lpfm)
LPDV	    lpdv;
HANDLE	    hMd;	    // handle to the mini driver
short	    nResFonts;	    // total # of internal fonts available
LPSHORT     lpResFontIDs;   // list of rc id's of internal fonts available
short	    xdpi, ydpi;     // text resolution units
LPFONTMAP   lpfm;	    // pointer to allocated FONTMAP array
{
    short	idFont; 	    // index into font resource
    LPFONTINFO	lpFont; 	    // font info from resource
    HANDLE	hResInfo, hResData;
    int 	nSize;
    char	szBuffer[MAX_STRING_LENGTH];
    short	count = 0;	    // count of actual FONTMAP entries built
    short	i, num;

    // loop to build the font map for internal ROM/cartridge fonts:
    //	- 'lpfm' is the pointer to next available slot in the FONTMAP table;
    //	- 'idFont' is the actual resource id of a font;
    for (i = 0; i < nResFonts; i++)
	{
	idFont = lpResFontIDs[i];
	lpfm->iFontType = RES_FONT;

	hResInfo = FindResource(hMd, MAKEINTRESOURCE(idFont),
				     MAKEINTRESOURCE(RC_FONT));
	lpfm->sFontSize = SizeofResource(hMd, hResInfo);
	if (!(hResData = LoadResource(hMd, hResInfo)))
	    {
	    DBMSG_P("UNIDRV:GlEnable(): cannot load RC_FONT id = %.\n", idFont);
	    continue;
	    }

	if (!(lpFont = (LPFONTINFO) LockResource(hResData)))
	    {
	    FreeResource(hResData);
	    continue;
	    }

	// remember the resource id number to get this font
	lpfm->rcID = idFont;

	FontInfoToFontMap(lpdv, lpFont, lpfm, xdpi, ydpi);

	// grab the mini driver private data in DRIVERINFO (for DeskJet)
	{
	LPPFMEXTENSION	lppfme;
	LPDRIVERINFO	lpdi;

	lppfme = (LPPFMEXTENSION)((LPSTR)lpFont + sizeof(PFMHEADER) +
		 (lpFont->dfPixWidth?  0 :
		  (lpFont->dfLastChar - lpFont->dfFirstChar + 2) * sizeof(short)));
	lpdi = (LPDRIVERINFO) ((LPSTR) lpFont + lppfme->dfDriverInfo);
	*((LPWORD)&lpfm->u) = lpdi->wPrivateData;
	}

	GlobalUnlock(hResData);
	FreeResource(hResData);

#ifdef DESKJET_FONT
	if (lpdv->sLookAhead > 0)   // DeskJet printer
	    num = DJ_PermutateResFont(lpdv, lpfm);
	else
#endif
	    num = 1 ;

	// increment the pointer and the count
	lpfm  += num;
	count += num;
	}

    return count;
}

#if 0
//------------------------------ * CountFonts *------------------------------
// Action: return # of fonts in the list.
//
//---------------------------------------------------------------------------
short NEAR PASCAL CountFonts(lpFontIndex)
LPSHORT lpFontIndex;
{
    short i;

    //	 Available fonts are: contiguous font id's
    //	 from lpFontIndex[0] to lpFontIndex[1], and
    //	 individual id's listed as lpFontIndex[2], ...
    //	 until *lpFontIndex == 0
    //
    for (i = 0; lpFontIndex[i] != 0; i++)
	;
    if (i < 2)
	return 0;
    else
	return (i + lpFontIndex[1] - lpFontIndex[0] - 1);
}
#endif

//----------------------- *MergeFonts* -----------------------------------//
// Action: merge two font id lists into one.
//
// Input:
//	LPSHORT lpBase: an ordered list of font id's to be merged.
//	LPSHORT lpSrc:	an ordered list of font id's, but the first two id's
//			represent a range of contiguous font id's
//	LPSHORT lpDets: a buffer large enough for the result, which is a
//			a list of font id's just like the base list.
//
// Return:
//	the actual # of font id's in the result list.
//----------------------------------------------------------------------------

short NEAR PASCAL MergeFonts(lpBase, lpSrc, lpDest)
LPSHORT lpBase;     // source 1
LPSHORT lpSrc;	    // source 2
LPSHORT lpDest;     // result buffer
{
    short i;   // trace lpBase list.
    short j;   // trace lpSrc list;
    short k; // trace destination buffer
    short sID;

    k = 0;
    for (i = 0; lpBase[i] != 0 && lpBase[i] < lpSrc[0]; )
	lpDest[k++] = lpBase[i++];

    // expand the range represented by lpSrc[0]..lpSrc[1]
    if (lpSrc[0] > 0)
	{
	for (sID = lpSrc[0]; sID <= lpSrc[1]; sID++)
	    lpDest[k++] = sID;
	j = 2;

	// skip repeated ones.
	while (lpBase[i] != 0 && lpBase[i] <= lpSrc[1])
	    i++;
	}
    else
	// lpSrc[] list is empty.
	j = 0;

    // merge the rest of the lists
    while (lpBase[i] != 0 && lpSrc[j] != 0)
	if (lpBase[i] < lpSrc[j])
	    lpDest[k++] = lpBase[i++];
	else if (lpBase[i] > lpSrc[j])
	    lpDest[k++] = lpSrc[j++];
	else
	    {
	    // lpBase[i] == lpSrc[j] case
	    lpDest[k++] = lpBase[i++];
	    j++;
	    }
    if (lpBase[i] == 0)
	while (lpSrc[j] != 0)
	    lpDest[k++] = lpSrc[j++];

    if (lpSrc[j] == 0)
	while (lpBase[i] != 0)
	    lpDest[k++] = lpBase[i++];

    // terminate the result list by zero.
    lpDest[k] = 0;
    return k;
}

//-------------------------------*FontInfoToFontMap*----------------------------
// Action: set up FONTMAP based on the given font information.
//
//------------------------------------------------------------------------------

VOID FAR PASCAL FontInfoToFontMap(lpdv, lpFont, lpfm, xdpi, ydpi)
LPDV	    lpdv;
LPFONTINFO  lpFont;
LPFONTMAP   lpfm;
short	    xdpi, ydpi;
{
    lpfm->aFaceName = GlobalAddAtom((LPSTR)lpFont + lpFont->dfFace);
    if (!lpfm->aFaceName)
	{
	DBMSG("UniDrv:FontInfoToFontMap(): GlobalAddAtom failed.\n");
	}

    FontInfoToTextMetric(&lpfm->tm, lpFont, xdpi, ydpi);

    if (lpdv->hpCmd.hHeap)
	{
	// copies the selection and unselection strings to lpdv->hpCmd
	lpfm->oSelect = CopyFont(lpdv, lpFont, 1);
	lpfm->oUnSelect = CopyFont(lpdv, lpFont, 0);
	}
}

//-------------------------------*FontMapToFontInfo*----------------------------------
// Action: fill in FONTINFO structure for the given font.
//	   Return TRUE if successful. Otherwise, return FALSE.
//
// Parameters:
//	lpdv	LPDV	    pointer to the physical device descriptor.
//	lpfm	LPFONTMAP   pointer to the FONTMAP entry of the font.
//	lpFont	LPFONTINFO  output buffer given by GDI.
//
//-----------------------------------------------------------------------------

BOOL FAR PASCAL FontMapToFontInfo(lpdv, lpfm, lpFont)
LPDV	    lpdv;
LPFONTMAP   lpfm;
LPFONTINFO  lpFont;
{
    short	nSize;	    // font information size
    LPFONTMAP	lpfmOld = lpfm;
    short	retval = TRUE;

    switch (lpfm->iFontType)
    {
    case RES_FONT:
	{
	// printer fonts
	HANDLE	hResInfo;
	HANDLE	hResData;
	LPSTR	lpResFont;

#ifdef DESKJET_FONT
	// if this is a duplication font, get to the base font's FONTMAP
	if (lpfmOld->rcID < 0)
	    lpfm += lpfmOld->rcID;
#endif
	hResInfo = FindResource(lpdv->hMd, MAKEINTRESOURCE(lpfm->rcID),
					   MAKEINTRESOURCE(RC_FONT));
	// cannot load in font resource
	if (!(hResData = LoadResource(lpdv->hMd, hResInfo)))
	    return FALSE;

	nSize = SizeofResource(lpdv->hMd, hResInfo);
	//Copy((LPSTR)lpFont, (LPSTR)LockResource(hResData), lpfm->sFontSize);
	if (lpResFont = (LPSTR)LockResource(hResData))
	    {
	    Copy((LPSTR)lpFont, lpResFont, nSize);
	    UnlockResource(hResData);
	    }
	else
	    retval = FALSE;

	FreeResource(hResData);

#ifdef DESKJET_FONT
	if (lpfmOld->rcID < 0)
	    DJ_AdjustFontInfo(lpFont, lpfmOld);
#endif
	}
	break;

    case CART_FONT:
	{
	char	szPCMFileName[MAX_FILE_PATHNAME];
	int	hPCMFile;
	short	nSize;

	if (!lpfm->u.CartFont.aPCMFileName ||
	    !GlobalGetAtomName(lpfm->u.CartFont.aPCMFileName, szPCMFileName,
			       sizeof(szPCMFileName)))
	    return FALSE;

	if ((hPCMFile = _lopen(szPCMFileName, OF_READ | OF_SHARE_DENY_WRITE)) < 0)
	    return FALSE;

	// move the file pointer to the beginning of the PFM structure
	if (_llseek(hPCMFile, lpfm->u.CartFont.dwPFMOffset, 0) < 0)
	    {
	    _lclose(hPCMFile);
	    return FALSE;
	    }

	nSize = ConvertToGPCFontMetrics(hPCMFile, lpdv,
		lpdv->fMode & PF_LANDSCAPE ? DMORIENT_LANDSCAPE : DMORIENT_PORTRAIT,
		NULL, NULL, NULL, (LPSTR)lpFont, STYLE_FONTINFO);

	_lclose(hPCMFile);
	return (nSize == lpfm->sFontSize);
	}

    case SOFT_FONT:
	{
	char	szPFMFileName[MAX_FILE_PATHNAME];
	int	hPFMFile;

#ifdef DESKJET_FONT
	// if this is a duplication font, get to the base font's FONTMAP
	if (lpfmOld->rcID < 0)
	    lpfm += lpfmOld->rcID;
#endif

	if (!lpfm->u.SoftFont.aPFMFileName ||
	    !GlobalGetAtomName(lpfm->u.SoftFont.aPFMFileName, szPFMFileName,
			     sizeof(szPFMFileName)))
	    return FALSE;

	if ((hPFMFile = _lopen(szPFMFileName, OF_READ | OF_SHARE_DENY_WRITE)) < 0)
	    return FALSE;

	nSize = ConvertToGPCFontMetrics(hPFMFile, lpdv,
		lpdv->fMode & PF_LANDSCAPE ? DMORIENT_LANDSCAPE : DMORIENT_PORTRAIT,
		NULL, NULL, NULL, (LPSTR)lpFont, STYLE_FONTINFO);

	// set bit flag (used by serial printers which download all soft
	// fonts at the beginning of a page. Ex. deskJet).
	lpFont->dfType |= TYPE_SOFTFONT;
	_lclose(hPFMFile);

#ifdef DESKJET_FONT
	if (lpfmOld->rcID < 0)
	    DJ_AdjustFontInfo(lpFont, lpfmOld);
#endif

	break;
	}
    }
    if (nSize < lpfm->sFontSize)
	{
	// this is a DeskJet font: the face name has been patched with pitch.
	char	szFaceName[MAX_STRING_LENGTH];
	short	length;

	if (!(length = GlobalGetAtomName(lpfmOld->aFaceName, szFaceName,
					 sizeof(szFaceName))))
	    return FALSE;
	if (length >= lpfmOld->sFontSize - nSize)
	    return FALSE;
	lpFont->dfFace = nSize;
	Copy((LPSTR)lpFont + lpFont->dfFace, szFaceName, length + 1);
	}
    return retval;
}

//----------------------------------------------------------------------------//
// Function:	CopyFont
//
// Action:	Copies selection or de-selection command string from lpFont
//		into lpdv's command heap structure
//----------------------------------------------------------------------------//

OCD NEAR PASCAL CopyFont(lpdv, lpFont, bSelect)
LPDV	    lpdv;
LPFONTINFO  lpFont;
short	    bSelect;
{
    LPPFMEXTENSION  lppfme;
    LPDRIVERINFO    lpdi;
    LOCD	    locd;
    LPCD	    lpcd;

    // obtain selection OCD
    lppfme = (LPPFMEXTENSION)((LPSTR)lpFont + sizeof(PFMHEADER) +
	    (lpFont->dfPixWidth?
	    0:
	    (lpFont->dfLastChar - lpFont->dfFirstChar + 2) * sizeof(short)));

    lpdi = (LPDRIVERINFO) ((LPSTR) lpFont + lppfme->dfDriverInfo);

    locd = bSelect? lpdi->locdSelect: lpdi->locdUnSelect;

    if (locd != NOOCD)
	{
	short size;

	lpcd = (LPCD)((LPSTR)lpFont + locd);
	// allocate storage area in the heap
	size = lpcd->wLength + sizeof(CD) - 2;
	locd = HeapAlloc((LPHEAP) &lpdv->hpCmd, size);
	Copy(GlobalLock(lpdv->hpCmd.hHeap) + locd, (LPSTR)lpcd, size);
	GlobalUnlock(lpdv->hpCmd.hHeap);
	}

    return locd;
}

#ifdef DESKJET_FONT
//------------------------*DJ_AdjustFontInfo*------------------------------------
// Action: scale the font information for the given duplicated font.
//
//------------------------------------------------------------------------------

VOID NEAR PASCAL DJ_AdjustFontInfo(lpFont, lpfm)
LPFONTINFO  lpFont;
LPFONTMAP   lpfm;
{
    LPDUPSTRUCT lpds;
    BYTE	bAddBold;

    lpds = (LPDUPSTRUCT)((LPSTR)lpfm + sizeof(lpfm->iFontType) + sizeof(lpfm->rcID));
    if (lpds->width == HALF_SIZE)
	lpFont->dfHorizRes *=2;
    else if (lpds->width == DOUBLE_SIZE)
	lpFont->dfHorizRes /= 2;

    if (lpds->height == HALF_SIZE)
	lpFont->dfVertRes *=2;
    else if (lpds->height == DOUBLE_SIZE)
	lpFont->dfVertRes /= 2;

    if (lpds->face == BOLD_FACE)
	lpFont->dfWeight = FW_BOLD;

    if (bAddBold = lpfm->bAddBold)
	{
	// convert from 300dpi units to current horiz resolution units
	bAddBold = MulDiv(bAddBold, lpFont->dfHorizRes, 300);
	lpFont->dfAvgWidth += bAddBold;
	lpFont->dfMaxWidth += bAddBold;
	if (lpFont->dfPixWidth)
	    // fix-pitch font
	    lpFont->dfPixWidth += bAddBold;
	else
	    {
	    // proportional font
	    LPSHORT lpWidth;
	    short   count = (lpFont->dfLastChar - lpFont->dfFirstChar + 1);

	    lpWidth = (LPSHORT)((LPSTR)lpFont + sizeof(PFMHEADER));
	    // do not add extra width for the space character
	    lpWidth[(char)' ' - lpFont->dfFirstChar] -= bAddBold;
	    for ( ; count > 0; count--, lpWidth++)
		*lpWidth += bAddBold;
	    }
	}
}

#endif	// DESKJET_FONT
