//---------------------------------------------------------------------------------
// File: SoftFont.c
//
// Segment: SOFTFONT
//
//  These functions deal with downloadable soft fonts (in HP/PCL style)
//  and external cartridges. The interface routines with the rest of UNIDRV
//  are:
//	BuildCartFontFM(lpdv, lpdh, lpdm, xdpi, ydpi, lpfm);
//	BuildSoftFontFM(lpdv, lpdm, lpAppName, xdpi, ydpi, lpfm);
//
// Created: 12/06/90	by Zhanbing Wu (ZhanW)
// Modified:
//	    01/31/91	zhanw	add support for external cartridge fonts.
//				change the way of managing soft fonts.
//
//-------------------------------------------------------------------------------

#include "generic.h"

#define     DESKJET_FONT

// The following structure definition is copied from the HP/PCL font
// installer. They must be in ssync with the font installer at any time.
//

typedef struct _pfmshortheader {
    WORD    dfVersion;
    DWORD   dfSize;
    char    dfCopyright[60];
    } PFMSHORTHEADER;

typedef struct
	{
	int   symbolSet;
	DWORD offset;
	WORD len;
	BYTE firstchar, lastchar;
	} TRANSTABLE;
typedef struct
	{
	WORD epSize;
	WORD epVersion;
	DWORD epMemUsage;
	DWORD epEscape;
	TRANSTABLE xtbl;
	} PCL_DRIVERINFO, FAR * PCL_LPDRIVERINFO;

// estimate max PFM size: sizeof(PFMHEADER) + 256 * 2 + sizeof(PFMEXTENSION)
//	      + sizeof(EXTTEXTMETRICS) + sizeof(DRIVERINFO)
//	      + length(font_face_name) + length(font select/unselect commands)
//
#define MAX_FONT_SIZE	768

// the following definitions should be consistent with "minidriv\hppcl.rc"
#define CTT_GENERIC7	    17
#define CTT_GENERIC8	    18
BOOL rgNoTrans[20] = {TRUE,
		      FALSE,	// Roman8
		      TRUE,
		      FALSE,	// Math8
		      FALSE,	// USAscii
		      TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,
		      TRUE, TRUE,
		      FALSE,	// Generic7
		      TRUE,	// Generic8 (eqiuv. to no translation)
		      FALSE,	// Ecma94
		      FALSE	// Z1a
		      };

//--------------------------*GetNumCartFonts*-----------------------------------
// Action: return the number of external cartridge fonts used.
//
//------------------------------------------------------------------------------

short FAR PASCAL GetNumCartFonts(lpdh, lpdm, lpAppName)
LPDH	    lpdh;
LPDM	    lpdm;
LPSTR	    lpAppName;
{
    short	i;
    short	count = 0;		    // # of external cartridge fonts
    short	idMaxResCart;		    // max internal cartridge id
    char	szKeyName[MAX_STRING_LENGTH];
    char	szPCMFileName[MAX_FILE_PATHNAME];
    int 	hPCMFile;		    // handle to the PCM file
    PCMHEADER	pcmHeader;
    PFMSHORTHEADER  pfmShortHeader;
    DWORD	dwPFMOffset;

    // internal cartridge id is an index to FONTCART array in the mini
    // driver. It is assured that there is no overlap between id's of
    // internal and external cartridges (starting at 100).
    //
    idMaxResCart = lpdh->rghe[HE_FONTCART].sCount - 1;
    for (i = 0; i < lpdm->dx.dmNumCarts; i++)
	{
	if (lpdm->dx.rgFontCarts[i] <= idMaxResCart)
	    // this is an internal cartridge which has been handled.
	    continue;

    // DBCS Alert!!! Do these win.ini entry names change during localization?
    //	If so, this piece of code need to be modified.

	// compose the key name "Cartridge<n>" and read in the PCM file name
	lstrcpy(szKeyName, "Cartridge");
	itoa((LPSTR)&szKeyName[9], lpdm->dx.rgFontCarts[i]);
	GetProfileString(lpAppName, szKeyName, "", szPCMFileName,
			 sizeof(szPCMFileName));

	// try to open the PCM file. If fails, skip this cartridge.
	if ((hPCMFile = _lopen(szPCMFileName, OF_READ | OF_SHARE_DENY_WRITE)) <0)
	    {
	    DBMSG("UniDrv:GetNumCartFonts(): _lopen failed!\n");
	    continue;
	    }

	// verify this is a valid PCM file. If not, skip this cartridge
	if (_lread(hPCMFile, (LPSTR)&pcmHeader, sizeof(PCMHEADER)) != sizeof(PCMHEADER)
	    || pcmHeader.pcmMagic != PCM_MAGIC || pcmHeader.pcmVersion != PCM_VERSION)
	    {
	    DBMSG("UniDrv:GetNumCartFonts(): invalid PCM file.\n");
	    _lclose(hPCMFile);
	    continue;
	    }

	// go to the first PFM.
	dwPFMOffset = pcmHeader.pcmPFMList;
	for ( ; dwPFMOffset < pcmHeader.pcmSize; count++)
	    {
	    DWORD   pclSize;		    // size of complete PCL's PFM
	    short   nSize;		    // size of GPC font info

	    // postion the file pointer at the beginning of the PFM.
	    if (_llseek(hPCMFile, dwPFMOffset, 0) < 0)
		break;

	    // read PFMSHORTHEADER which contains the size of this PFM
	    if (_lread(hPCMFile, (LPSTR)&pfmShortHeader, sizeof(PFMSHORTHEADER))
						   != sizeof(PFMSHORTHEADER))
		break;

	    dwPFMOffset += pfmShortHeader.dfSize;
	    }

	_lclose(hPCMFile);
	}

    return count;
}


//--------------------------*BuildCartFontFM*-------------------------------------
//  Action: build font map table for external cartridge fonts and return
//	the actual # of FONTMAP entries used.
//
//-----------------------------------------------------------------------------

short FAR PASCAL BuildCartFontFM(lpdv, lpdh, lpdm, lpAppName, xdpi, ydpi, lpfm)
LPDV	    lpdv;
LPDH	    lpdh;
LPDM	    lpdm;
LPSTR	    lpAppName;
short	    xdpi, ydpi;
LPFONTMAP   lpfm;
{
    short	i;
    short	count = 0;		    // # of external cartridge fonts
    short	idMaxResCart;		    // max internal cartridge id
    char	szKeyName[MAX_STRING_LENGTH];
    char	szPCMFileName[MAX_FILE_PATHNAME];
    ATOM	aPCMFileName;
    int 	hPCMFile;		    // handle to the PCM file
    PCMHEADER	pcmHeader;
    DWORD	dwPFMOffset;

    // internal cartridge id is an index to FONTCART array in the mini
    // driver. It is assured that there is no overlap between id's of
    // internal and external cartridges (starting at 100).
    //
    idMaxResCart = lpdh->rghe[HE_FONTCART].sCount - 1;
    for (i = 0; i < lpdm->dx.dmNumCarts; i++)
	{
	if (lpdm->dx.rgFontCarts[i] <= idMaxResCart)
	    // this is an internal cartridge which has been handled.
	    continue;

    // DBCS Alert!!! Do these win.ini entry names change during localization?
    //	If so, this piece of code need to be modified.

	// compose the key name "Cartridge<n>" and read in the PCM file name
	lstrcpy(szKeyName, "Cartridge");
	itoa((LPSTR)&szKeyName[9], lpdm->dx.rgFontCarts[i]);
	GetProfileString(lpAppName, szKeyName, "", szPCMFileName,
			 sizeof(szPCMFileName));

	if (szPCMFileName[0] == '\0' ||
	    (aPCMFileName = GlobalAddAtom(szPCMFileName)) == NULL)
	    {
	    DBMSG("UniDrv:BuildCartFontFM(): GlobalAddAtom failed.\n");
	    continue;
	    }

	// try to open the PCM file. If fails, skip this cartridge.
	if ((hPCMFile = _lopen(szPCMFileName, OF_READ | OF_SHARE_DENY_WRITE)) <0)
	    {
	    DBMSG("UniDrv:BuildCartFontFM(): _lopen failed!\n");
	    continue;
	    }

	// verify this is a valid PCM file. If not, skip this cartridge
	if (_lread(hPCMFile, (LPSTR)&pcmHeader, sizeof(PCMHEADER)) != sizeof(PCMHEADER)
	    || pcmHeader.pcmMagic != PCM_MAGIC || pcmHeader.pcmVersion != PCM_VERSION)
	    {
	    DBMSG("UniDrv:BuildCartFontFM(): invalid PCM file.\n");
	    _lclose(hPCMFile);
	    continue;
	    }

	// go to the first PFM.
	dwPFMOffset = pcmHeader.pcmPFMList;
	while (dwPFMOffset < pcmHeader.pcmSize)
	    {
	    DWORD   pclSize;		    // size of complete PCL's PFM
	    short   nSize;		    // size of GPC font info

	    // postion the file pointer at the beginning of PFM.
	    if (_llseek(hPCMFile, dwPFMOffset, 0) < 0)
		break;

	    lpfm->iFontType = CART_FONT;
	    nSize = ConvertToGPCFontMetrics(hPCMFile, lpdv, lpdm->dm.dmOrientation,
			xdpi, ydpi, lpfm, (LPSTR)&pclSize, STYLE_FONTMAP);
	    if (nSize > 0)
		{
		//lpfm->iFontType = CART_FONT;
		lpfm->sFontSize = nSize;
		lpfm->u.CartFont.aPCMFileName = aPCMFileName;
		lpfm->u.CartFont.dwPFMOffset = dwPFMOffset;

		lpfm++;
		count++;
		}
	    else
		if (!nSize)
		    break;

	    // Continue for the case where orientation does not match

	    dwPFMOffset += pclSize;
	    }

	_lclose(hPCMFile);
	}

    return count;
}

//--------------------------*BuildSoftFontFM*-------------------------------------
//  Action: build font map table for soft fonts and return the actual # of
//	fonts.
//
//  Assumption:
//	UNIDRV interacts with the existing HP/PCL soft font installer which
//	writes all related information into "win.ini" under the application
//	name "<printer name>,<port name>". The key names are:
//	    "SoftFonts":    total # of soft fonts and external cartridges
//	    "SoftFont<n>":  n = 1, 2, ... (may not be contiguous for listed
//			    fonts).
//			  - for temporary DL fonts, both .PFM and .SFP file
//			    names are listed here.
//			  - for permanent fonts, only .PFM file is listed.
//
// Side Effects:
//	lpdv->dlctl.dwMem is updated to reflect the amount of memory taken
//	by permanent soft fonts.
//--------------------------------------------------------------------------

short FAR PASCAL BuildSoftFontFM(lpdv, lpdm, lpAppName, xdpi, ydpi, lpfm)
LPDV	    lpdv;
LPDM	    lpdm;
LPSTR	    lpAppName;	    // composed string <printer,port>
short	    xdpi, ydpi;
LPFONTMAP   lpfm;
{
    HANDLE	hWinSF;
    int 	id;	      // soft font download id
    char	szBuffer[2 * MAX_FILE_PATHNAME];
    char	szDLFileName[MAX_FILE_PATHNAME];
    LPSTR	lpPFMFileName = NULL;
    LPSTR	lpDLFileName = NULL;
    int 	hPFMFile;
    int 	nSize;
    DWORD	pclSize;
    short	count = 0;
    short	i, j;

    // keep track of # of permanent soft fonts installed.
    lpdv->dlctl.sNumDownFonts = 0;

    if (!(hWinSF = InitWinSF(lpAppName)))
	return 0;

    while ((id = NextWinSF(hWinSF, szBuffer, sizeof(szBuffer))) > 0)
	{
	// get the font metrics file name and download file name
	lpPFMFileName = (LPSTR) szBuffer;

    // DBCS Alert!!! Do these win.ini entry names change during localization?
    //	If so, this piece of code need to be modified.

	// turn the possible comma into NULL.
	for (i = 0; szBuffer[i] != ',' && szBuffer[i] != 0; i++)
	    ;
	// check if there is any download file following
	if (szBuffer[i] != 0)
	    {
	    szBuffer[i] = '\0';
	    lpDLFileName = (LPSTR) &szBuffer[i+1];
	    }
	else
	    lpDLFileName = NULL;

	if ((hPFMFile = _lopen(lpPFMFileName, OF_READ | OF_SHARE_DENY_WRITE)) < 0)
	    {
	    DBMSG("UniDrv:BuildSoftFontFM(): _lopen failed.\n");
	    // skip this font
	    continue;
	    }

	lpfm->iFontType = SOFT_FONT;
	nSize = ConvertToGPCFontMetrics(hPFMFile, lpdv, lpdm->dm.dmOrientation,
		    xdpi, ydpi, lpfm, (LPSTR)&pclSize, STYLE_FONTMAP);

	if (nSize > 0)
	    {
	    //lpfm->iFontType = SOFT_FONT;
	    lpfm->sFontSize = nSize;
	    lpfm->u.SoftFont.idDown = id;
	    if (!(lpfm->u.SoftFont.aPFMFileName = GlobalAddAtom(lpPFMFileName)))
		{
		DBMSG("UniDrv:BuildSoftFontFM(): GlobalAddAtom failed.\n");
		continue;
		}
	    if (lpDLFileName)
		{
		// This is a temporary soft font.
		if (!(lpfm->u.SoftFont.aDLFileName = GlobalAddAtom(lpDLFileName)))
		    {
		    DBMSG("UniDrv:BuildSoftFontFM(): GlobalAddAtom failed.\n");
		    continue;
		    }
		}
	    else
		{
		DWORD	dwSize;

		// this is a permanent font.
		lpfm->u.SoftFont.aDLFileName = NULL;
		lpdv->dlctl.sNumDownFonts++;

		// figure out the size of the download file
		if (GetProfileString(lpAppName, lpPFMFileName, "",
				 (LPSTR)szDLFileName, sizeof(szDLFileName)))
		    {
		    dwSize = (DWORD)lpfm->u.SoftFont.wMem16 << 4;
		    if (lpdv->dlctl.dwPhysMem < dwSize)
			{
			lpdv->dlctl.dwPhysMem = 0;
			DBMSG("UNIDRV: not enough memory for permanent soft fonts!\n");
			}
		    else
			lpdv->dlctl.dwPhysMem -= dwSize;

		    lpDLFileName = (LPSTR)szDLFileName;
		    }
		}
#ifdef DESKJET_FONT
	    if (lpdv->sLookAhead > 0)	// DeskJet printer
		i = DJ_PermutateSoftFont(lpdv, lpfm, lpDLFileName);
	    else
#endif
		i = 1 ;

	    // increment the pointer and the count
	    lpfm  += i;
	    count += i;
	    }

	_lclose(hPFMFile);
	}

    EndWinSF(hWinSF);

    return count;
}

//-----------------------*ConvertToGPCFontMetrics*----------------------------
// Action:	build a GPC style font info or FONTMAP based on the given
//		HP/PCL-style PFM file.
//		This includes:
//		    - standard PFMHEADER (or FONTINFO);
//		    - the character width table for proportional font;
//		    - the PFMEXTENSION structure;
//		    - the GPC format DRIVERINFO structure.
//		    - other structures (e.x. EXTTEXTMETRIC), if any.
//		    - font face name (null-terminated);
//		    - font select/unselect command descriptors, if any.
//	       This function returns the size of the actual GPC font info.
//
//	    ASSUMPTION: The file pointer is positioned at the bebinning of
//			the HP/PCL font information.
//
// History:	1/23/92 LinS	Return -1 If there is no error but orientation
//		Does not match.
//----------------------------------------------------------------------------//

short FAR PASCAL ConvertToGPCFontMetrics(hFile, lpdv, orient,
					 xdpi, ydpi, lpfm, lpOut, style)
int	    hFile;	    // handle to the file containing the PFM
LPDV	    lpdv;
short	    orient;	    // current printer orientation
short	    xdpi, ydpi;
LPFONTMAP   lpfm;	    // pointer to FONTMAP to be filled out.
LPSTR	    lpOut;	    // pointer to PCL PFM size processed.
WORD	    style;	    // either build a FONTMAP or a FONTINFO.
{
    short	    nSize = 0;		    // returned font info size
    PFMSHORTHEADER  pfmShortHeader;
    DWORD	    pfmSize;		    // size of PFM excluding header
    char	    pcl_fontInfo[MAX_FONT_SIZE];
    char	    fontInfo[MAX_FONT_SIZE];
    LPSTR	    lpPCLfi;		    // pointer to PCL font info.
    LPFONTINFO	    lpFont;		    // pointer to GPC font info.
    HANDLE	    hPCLfi = NULL;	    // handle to memory as needed
    HANDLE	    hfi = NULL;
    short	    nSizeInc;
    LPPFMEXTENSION  lppfme;		    // pointer to PFMEXTENSION struct
    LPDRIVERINFO    lpDrvInfo;
    LPSTR	    lpFaceName;
    DWORD	    dfFace;
    DWORD	    dfDrvInfo;
    DWORD	    dfExtOffset;	    // EXTTEXTMETRICS offset
    DWORD	    epEscape;
    LOCD	    locdSelect = NOOCD;
    DWORD	    dwMemUsage = 0;

    // read PFMSHORTHEADER which contains the size of this PFM
    if (_lread(hFile, (LPSTR)&pfmShortHeader, sizeof(PFMSHORTHEADER))
					   != sizeof(PFMSHORTHEADER))
	return 0;

    pfmSize = pfmShortHeader.dfSize - sizeof(PFMSHORTHEADER);
    if (pfmSize > MAX_FONT_SIZE)
	{
	// re-allocate memory for both version
	if (!(hPCLfi = GlobalAlloc(GHND, pfmSize)))
	    return 0;
	if (!(hfi = GlobalAlloc(GHND, pfmSize - sizeof(PCL_DRIVERINFO)
					      + sizeof(DRIVERINFO) + 1)))
	    {
	    GlobalFree(hPCLfi);
	    return 0;
	    }
	lpPCLfi = GlobalLock(hPCLfi);
	lpFont	= (LPFONTINFO) GlobalLock(hfi);
	}
    else
	{
	lpPCLfi = (LPSTR)pcl_fontInfo;
	lpFont	= (LPFONTINFO)fontInfo;
	}

    // read in the whole PFM structure. If fails, return 0.
    if (_lread(hFile, lpPCLfi, (WORD)pfmSize) != (int)pfmSize)
	goto clean_up;

    // read PFMHEADER structure (Note: PCL's .PFM does not have
    // the reserved byte at the end.)
    Copy((LPSTR)lpFont, lpPCLfi, sizeof(PFMHEADER) - 1);

    nSize += sizeof(PFMHEADER);

    // read the character width table if this font is proportional.
    if (lpFont->dfPitchAndFamily & 0x01)
	{
	// there is an extra WORD at the end of the width table.
	nSizeInc = (lpFont->dfLastChar - lpFont->dfFirstChar + 2) << 1 ;
	Copy((LPSTR)lpFont + nSize, lpPCLfi + sizeof(PFMHEADER) - 1, nSizeInc);
	nSize += nSizeInc;
	// bug 12595 - Bogus PCM files containing non-zeror width...
	lpFont->dfPixWidth = 0;
	}
    else
	nSizeInc = 0;

    // read PFMEXTENSION structure which follows.
    lppfme = (LPPFMEXTENSION) ((LPSTR)lpFont + nSize);
    Copy((LPSTR)lppfme, lpPCLfi + sizeof(PFMHEADER) - 1 + nSizeInc,
	 sizeof(PFMEXTENSION));
    nSize += sizeof(PFMEXTENSION);

    if (lppfme->dfSizeFields != sizeof(PFMEXTENSION))
	{
	DBMSG("UniDrv:ConvertToGPCFontMetrics(): invalid PFMEXTENSION\n");
	nSize = 0;
	goto clean_up;
	}

    // copy the font face name (null-terminated)
    if (!(dfFace = lpFont->dfFace))
	{
	DBMSG("UniDrv:ConvertToGPCFontMetrics(): NULL dfFace in PFM file.\n");
	nSize = 0;
	goto clean_up;
	}
    // adjust the offset to be relative to lpPCLfi beginning
    dfFace -= sizeof(PFMSHORTHEADER);
    nSizeInc = lstrlen(lpPCLfi + dfFace) + 1;
    Copy((LPSTR)lpFont + nSize, lpPCLfi + dfFace, nSizeInc);

    // 1/16/91 LinS
    // Look for "Symbol" and "Zapf Dingbats" in facename and force char set
    // be Symbol - For Bug 11633

    if (!lstrcmpi((LPSTR)lpFont + nSize, "Symbol") ||
	!lstrcmpi((LPSTR)lpFont + nSize, "Zapf Dingbats") ||
	!lstrcmpi((LPSTR)lpFont + nSize, "ZapfDingbats"))
	lpFont->dfCharSet = SYMBOL_CHARSET;

    // update the offset to the font face name (relative to lpFont)
    lpFont->dfFace = (DWORD)nSize;
    nSize += nSizeInc;

    if (dfExtOffset = lppfme->dfExtMetricsOffset)
	{
	LPEXTTEXTMETRIC lpexttm;		// pointer to EXTTEXTMETRIC

	// adjust the offset to be relative to lpPCLfi beginning
	dfExtOffset -= sizeof(PFMSHORTHEADER);

	// read EXTTEXTMETRIC and check the font's orientation
	lpexttm = (LPEXTTEXTMETRIC) ((LPSTR)lpFont + nSize);
	Copy((LPSTR)lpexttm, lpPCLfi + dfExtOffset, sizeof(EXTTEXTMETRIC));
	lppfme->dfExtMetricsOffset = (DWORD)nSize;
	nSize += sizeof(EXTTEXTMETRIC);

	// check if this font's orientation is OK for the current config.
	if (lpexttm->emOrientation != 0 && lpexttm->emOrientation != orient
	    && !(lpdv->fMDGeneral & MD_ROTATE_FONT_ABLE))
	    {
	    nSize = -1;
	    *((LPDWORD)lpOut) = pfmShortHeader.dfSize;
	    goto clean_up;
	    }
	// copy over the kerning pairs table, if any
	if (lppfme->dfPairKernTable)
	    {
	    Copy((LPSTR)lpFont + nSize,
		 lpPCLfi + lppfme->dfPairKernTable - sizeof(PFMSHORTHEADER),
		 sizeof(KERNPAIR) * lpexttm->emKernPairs);
	    lppfme->dfPairKernTable = (DWORD)nSize;
	    nSize += sizeof(KERNPAIR) * lpexttm->emKernPairs;
	    }
	if (lppfme->dfTrackKernTable)
	    {
	    Copy((LPSTR)lpFont + nSize,
		 lpPCLfi + lppfme->dfTrackKernTable - sizeof(PFMSHORTHEADER),
		 sizeof(KERNTRACK) * lpexttm->emKernTracks);
	    lppfme->dfTrackKernTable = (DWORD)nSize;
	    nSize += sizeof(KERNTRACK) * lpexttm->emKernTracks;
	    }
	}

    // map PCL DriverInfo to GPC DriverInfo structure
    // Actually, we only take out the symbol set and selection escape info.
    lpDrvInfo = (LPDRIVERINFO) ((LPSTR)lpFont + nSize);
    SetWordValue((LPSHORT)lpDrvInfo, 0x0, sizeof(DRIVERINFO) >> 1);
    nSize += sizeof(DRIVERINFO);

    if (dfDrvInfo = lppfme->dfDriverInfo)
	{
	PCL_LPDRIVERINFO    lpPCLdi;

	// adjust the offset to be relative to lpPCLfi beginning
	dfDrvInfo -= sizeof(PFMSHORTHEADER);
	lpPCLdi = (PCL_LPDRIVERINFO) (lpPCLfi + dfDrvInfo);
	epEscape = lpPCLdi->epEscape;

	// Assume PCL's SYMBOLSET id adding 1 is the CTT's resource id
	// in the mini driver (positive value).
	lpDrvInfo->sTransTab = lpPCLdi->xtbl.symbolSet + 1;
	dwMemUsage = lpPCLdi->epMemUsage;
	}
    else
	{
	epEscape = 0;
	// choose either GENERIC7 or GENERIC8 symbol set
	lpDrvInfo->sTransTab = lpFont->dfLastChar < 255 ? CTT_GENERIC7 : CTT_GENERIC8 ;
	}
    // speed up no translation table case. Make sure the default CTT
    // is also no-trans so that there is really no translation done.
    if (rgNoTrans[lpDrvInfo->sTransTab - 1] == TRUE && lpdv->sDefCTTid == 0)
	lpDrvInfo->sTransTab = 0;

    lppfme->dfDriverInfo = (LPSTR)lpDrvInfo - (LPSTR)lpFont;
    if (epEscape)
	{
	LPCD	lpcd;			// font selection escapes

	// adjust the offset to be relative to lpPCLfi beginning
	epEscape -= sizeof(PFMSHORTHEADER);

	locdSelect = (LOCD)nSize;
	lpcd = (LPCD) ((LPSTR)lpFont + nSize);
	lpcd->fType = 0;
	lpcd->sCount = 0;
	// read the escape string (null-terminated)
	lpcd->wLength = lstrlen(lpPCLfi + epEscape);
	Copy((LPSTR) lpcd->rgchCmd, lpPCLfi + epEscape, lpcd->wLength);
	nSize += (sizeof(CD) - 2 + lpcd->wLength);
	}
    lpDrvInfo->locdSelect = locdSelect;

    // make up the rest to the best of our knowledge. Default: 0
    lpDrvInfo->sSize = sizeof(DRIVERINFO);
    lpDrvInfo->sVersion = DRIVERINFO_VERSION;
    lpDrvInfo->fCaps = DF_NOITALIC | DF_NO_BOLD | DF_NO_STRIKETHRU | DF_BKSP_OK;
    lpDrvInfo->locdUnSelect = NOOCD;

    if (style == STYLE_FONTMAP)
	{
	// fill in the FONTMAP entry.
	FontInfoToFontMap(lpdv, lpFont, lpfm, xdpi, ydpi);
	*((LPDWORD)lpOut) = pfmShortHeader.dfSize;

	if (lpfm->iFontType == SOFT_FONT)
	    lpfm->u.SoftFont.wMem16 = (WORD) ((dwMemUsage + 16) >> 4);
	}
    else
	// style: FONTINFO
	Copy(lpOut, (LPSTR)lpFont, nSize);

clean_up:
    // free up global memory if we have allocated any. It should
    // rarely occur, given a good estimate of MAX_FONT_SIZE.
    if (hPCLfi)
	{
	GlobalUnlock(hPCLfi);
	GlobalFree(hPCLfi);
	}
    if (hfi)
	{
	GlobalUnlock(hfi);
	GlobalFree(hfi);
	}
    return nSize;
}
