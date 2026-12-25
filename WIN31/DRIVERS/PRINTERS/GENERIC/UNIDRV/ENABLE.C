//----------------------------------------------------------------------------//
// Filename:	Enable.c						      //
//									      //
// Segment:	INIT							      //
//									      //
// Enable() produces the GDIINFO structure and DEVICE structure.	      //
//									      //
// GDI interface routines in this segment are:				      //
//									      //
// Enable()	   Exported to Mini Drivers @5				      //
// Disable()	   Exported to Mini Drivers @4				      //
//									      //
// Shared subroutines defined in this segment are:			      //
//									      //
// LoadData()								      //
// GetTableInfo()							      //
//									      //
// Local subroutines defined in this segment are:			      //
//									      //
// BuildFontMapTable()							      //
// FillBrute()
// FillDispatchTab()							      //
// SetGdiInfo() 							      //
// InitPQ()								      //
// InitOutputCtl()							      //
//									      //
// In addition this segment makes references to:			      //
//									      //
// ExtDeviceMode() from Devmode segment.				      //
//									      //
// History:								      //
// 2/12/90:	Created 						      //
// 4/30/90:	Changes from Local Atom to use global atom table	      //
// 5/04/90:	Calls either the color brute or display brute		      //
// 5/25/90:	Moved GetPaperFormat to bandsize.c			      //
// 5/31/90:	Fixed Default Width and Height				      //
// 8/29/90	zhanw adds comments.
// 10/10/90:	LinS - Support for ResetDC bit moved to control.c
// 11/19/90:	moved some routines to enable2.c
//		Added DIB support	LinS.
//----------------------------------------------------------------------------//

#include "generic.h"


//----------------------------------------------------------------------------//
// Function:	ENABLE()						      //
//									      //
// Actions:	This is a GDI interface call to initialize the device driver. //
//		The routine is called twice when the device driver is loaded  //
//		by GDI. Once to fetch the GDIINFO block (which contains the   //
//		size of the physical device block needed) and again to	      //
//		initialize the physical device block for the device.	      //
//		Parse the tables in the resource of the Mini Driver	      //
//		to obtain resolution, printable area, margin, fonts, command  //
//		tables and build the GDIINFO and DEVICE structures.  The      //
//		DEVICE structure contains all the information the Generic     //
//		Library needs. There will be no reference to the Mini Driver  //
//		after the initialization routine.			      //
//		This routine returns FALSE if fail, and TRUE otherwise.       //
//									      //
// Parameters:	LPDV   lpdv:  Pointer to physical device.		      //
//		short  style: has the following values defined. 	     //
//			INQUIREINFO  == 1      Inquire Device GDI Info.       //
//			ENABLEDEVICE == 0      Initialize device block.       //
//			INFOCONTEXT  == 0x8000 Information context, no output //
//					       will be performed.	      //
//		LPSTR lpModel: pointer to the model name.		      //
//		LPSTR lpPort:  pointer to the output port or output file.     //
//		LPDM  lpdmIn:  Pointer to device mode block containing device //
//			       setting. 				      //
//		HANDLE hMD  :  Module handle of the Mini-Driver.	     //
//
// History:
//	    11/12/90:  LinS
//		Add DIB brute.
//		There are 3 brutes:  B/W, color, DIB driver.
//		    The function pointers are saved in LPDV.
//		TrueType functions are called via global function pointers.
//----------------------------------------------------------------------------//

short	FAR PASCAL GlEnable(lpdv, style, lpModel, lpPort, lpdmIn, lpcd)
LPDV		lpdv;
short		style;
LPSTR		lpModel;
LPSTR		lpPort;
LPDM		lpdmIn;
LPCUSTOMDATA	lpcd;	    // long pointer to Minidriver custom data
{

//    FARPROC	      fpDispatch[MAXFUNCTION];
    PAPERFORMAT     pf;
    EXTDEVMODE	    dm;
    HANDLE	    hResheTabs;
    LPDH	    lpdh;
    LPMODELDATA     lpModelData;
    LPRESOLUTION    lpRes;
    LPDOWNLOADINFO  lpDLI;
    LPPAGECONTROL   lpPC;
    short	    xdpi, ydpi, fText;
    short	    status = 0;
    short	    nPlane, nPixel, fTTBitmap;
    FNBRUTE	    fnBrute;
    HANDLE	    hMd;

    char    szAppName[MAX_STRING_LENGTH];

    if (!lpcd)
	{
	DBMSG("UNIDRV:GlEnable() Check module name in modname.c and def file.\n");
	return 0;
	}

    hMd = lpcd->hMd;

    // use ExtDeviceMode to validate input device mode 'lpdmIn'.
    // If 'lpdmIn' is NULL or not valid, create a new one from "win.ini".
    // If failed again, return FALSE.
    //
    if (GlExtDeviceMode(NULL, hMd, (LPDM) &dm, lpModel, lpPort, lpdmIn, NULL,
		    DM_COPY | DM_MODIFY) == -1)
	return FALSE;

    // load all the tables in and lock it down
    if (!(hResheTabs = LoadData(hMd, 1, RC_TABLES)))
	return FALSE;

    if (!(lpdh = (LPDH) LockResource(hResheTabs)))
	{
	FreeResource(hResheTabs);
	return FALSE;
	}

    lpModelData = (LPMODELDATA)GetTableInfo(lpdh, HE_MODELDATA, &dm);
    lpRes = (LPRESOLUTION)GetTableInfo(lpdh, HE_RESOLUTION, &dm);

    // For Freelance, force TrueType in bitmap in 300 dpi 1/29/92
    if (IsVer31() && (GetAppCompatFlags(0) & GACF_FORCETTGRAPHICS))
	// Also suppress downloading for 150/75 dpi.
	lpDLI = 0;
    else
	lpDLI = (LPDOWNLOADINFO) GetTableInfo(lpdh, HE_DOWNLOADINFO, &dm);

    // If the current resolution supports color AND the user selects color,
    // use color. Otherwise, B/W.

    lstrcpy(szAppName, lpModel);
    MakeAppName(szAppName, lpPort, sizeof(szAppName));

    // Determine which internal color format to due ...

    // GetBruteFormat will return with the correct number of planes or
    // pixels according to available brute routines and user's settings
    // returns which DevColor structure to use

    if ((lpRes->fDump & RES_DM_COLOR) && dm.dm.dmColor == DMCOLOR_COLOR)
	dm.dx.rgindex[HE_COLOR] = GetBruteFormat(lpdh, lpModelData, &nPlane, &nPixel);
    else
	{
	nPlane = 1;
	nPixel = 1;
	}

    // fill the OEM Brute routines

    if (nPlane == 1 && GetProfileInt(szAppName, "UseDMColor", 0))
	// force to use B/W brute routines in DMCOLOR.DLL.
	FillBrute(&fnBrute, 3, nPixel);
    else
	nPlane = FillBrute(&fnBrute, nPlane, nPixel);

    if (nPlane == 1)
	dm.dx.rgindex[HE_COLOR] = NOT_USED;

    // obtain the resolution for text.
    xdpi = lpdh->ptMaster.x / lpRes->ptTextScale.x;
    ydpi = lpdh->ptMaster.y / lpRes->ptTextScale.y;
    if (dm.dm.dmOrientation == DMORIENT_LANDSCAPE)
	swap(&xdpi, &ydpi);

    GetPaperFormat(&pf, &dm, lpdh);
    if (pf.ptPhys.x <= 0 || pf.ptPhys.y <= 0 || pf.ptRes.x <= 0 || pf.ptRes.y <= 0)
	return FALSE;

#if 0
    pf.sPaperSrcID = dm.dm.dmDefaultSource;
#else
    // assume GETSETPAPERBINS and ENUMPAPERBINS use index to the the
    // paper bin list instead of pre-defined bin id's.
    // This is needed for backward compatibility with SDL HPPCL driver
    // so we won't break AmiPro, etc.
    {
    LPSHORT lpIndex;
    short   i;

    lpIndex = (LPSHORT)((LPSTR)lpdh + lpdh->loHeap +
			lpModelData->rgoi[MD_OI_PAPERSOURCE]);
    pf.sPaperSrcID = 0;
    for (i = 0; lpIndex[i] != 0; i++)
	if ((lpIndex[i] - 1) == dm.dx.rgindex[HE_PAPERSOURCE])
	    {
	    pf.sPaperSrcID = i;
	    break;
	    }
    }
#endif

    // get text capabilitiy bit-field
    fText = (dm.dm.dmOrientation == DMORIENT_PORTRAIT) ?
		lpModelData->fText :
		lpModelData->fLText;

    fTTBitmap = FALSE;

    if (!(fText & TC_RA_ABLE))
	if ((!lpDLI
	    || lpDLI->cbBitmapFontDsc != sizeof(PCLHEADER)
	    || lpModelData->fGeneral & MD_SERIAL
	    || dm.dm.dmTTOption == DMTT_BITMAP)
	   // GDI has too many problems if printing TT fonts as graphics
	   // when the scale factor is not zero. Give up! (10/25/91)
	   && lpRes->ptScaleFac.x == 0 && lpRes->ptScaleFac.y == 0)
	    fTTBitmap = TRUE;

    // Does GDI want a GDIINFO structure or our PDEVICE?
    if (style & InquireInfo)
	{
	GDIINFO giBrute;

	// get caps of the brute
	(fnBrute.lpEnable)((LPGDIINFO)&giBrute, InquireInfo,
			      (LONG)NULL, (LONG)NULL, (LPDM)NULL);

	// construct a GDIINFO structure ...
	// --- 'gBaseInfo' contains the default settings. see 'data.c'.
	Copy((LPSTR)lpdv, (LPSTR)&gBaseInfo, sizeof(GDIINFO));

     // ((LPGDIINFO)lpdv)->dpNumColors = giBrute.dpNumColors;

	// --- get cap's of this dc from cap's of the printer and 'giBrute':
	// * curves, lines and polygonals: from 'giBrute'.
	((LPGDIINFO)lpdv)->dpCurves = giBrute.dpCurves;
	((LPGDIINFO)lpdv)->dpLines  = giBrute.dpLines;
	((LPGDIINFO)lpdv)->dpPolygonals = giBrute.dpPolygonals;
	((LPGDIINFO)lpdv)->dpClip = giBrute.dpClip;

	// * text: (1) if the printer can do raster text ONLY, use 'giBrute'.
	//	   (2) if the printer can NOT do raster text, use printer's.
	//	   (3) Otherwise, take the common of 'giBrute' and printer's.

	// only raster text capability, don't disable it even for draftmode
	// or else CreateDC will fail.

	if (fText == TC_RA_ABLE)
	    // text cap is identical to the display/color library
	    fText = giBrute.dpText;
	else
	    {
	    if (fTTBitmap)
		((LPGDIINFO)lpdv)->dpCaps1 = TC_TT_ABLE;

	    if (fText & TC_RA_ABLE || fTTBitmap)
		fText &= giBrute.dpText;
	    else
		fText &= ~(TC_UA_ABLE | TC_SO_ABLE | TC_IA_ABLE);

	    // draftmode - disable all bitmap text if there is any device
	    // font at all. Otherwise, draftmode is not in effect.
	    if (dm.dm.dmPrintQuality == DMRES_DRAFT && (fText & TC_OP_CHARACTER))
		fText &= ~TC_RA_ABLE;
	    }

	((LPGDIINFO)lpdv)->dpText = fText & 0x7fff;

	// * if the brute can do big font, pick up this cap
	((LPGDIINFO)lpdv)->dpRaster |= giBrute.dpRaster & (RC_BIGFONT | RC_BITMAP64);

	if (lpRes->ptScaleFac.x != 0 || lpRes->ptScaleFac.y != 0)
	    ((LPGDIINFO)lpdv)->dpRaster |= RC_SCALING;

	// --- set GDIINFO fields which are dependent on the resolution
	// 11/02/90 zhanw   All the values are in text resolution units.
	//
	SetGdiInfo((LPGDIINFO)lpdv, pf.ptRes.x, pf.ptRes.y, xdpi, ydpi);

	((LPGDIINFO)lpdv)->dpDEVICEsize = sizeof(DEVICE);

	// need cchspool even just for info context, for ExtTextOut with
	// negative count  6/4/90
	// ((LPGDIINFO)lpdv)->dpDEVICEsize = style & InfoContext ?
	//				sizeof(DEVICE) - CCHSPOOL:
	//				sizeof(DEVICE);

	((LPGDIINFO)lpdv)->dpBitsPixel = nPixel;
	((LPGDIINFO)lpdv)->dpPlanes = nPlane;
	((LPGDIINFO)lpdv)->dpNumBrushes += 32 * nPlane;

	((LPGDIINFO)lpdv)->dpNumColors = 1 << (nPixel + nPlane - 1);

	// return the size of the GDIINFO structure we created which GDI
	// uses to make error/version checking
	status = sizeof(GDIINFO);
	goto enable_exit;
	}

    // If not asking for GDIINFO, then fill PDEVICE.

    // zero out all the fields
    SetWordValue((LPSHORT)lpdv, 0x0,
	    //	No need to zero out the spool buffer ....
	    //	(style & InfoContext ? sizeof(DEVICE) - CCHSPOOL: sizeof(DEVICE)) / 2
		(sizeof(DEVICE) - CCHSPOOL) / 2
		);

    lpdv->iType     =  BM_DEVICE;

    if (dm.dm.dmOrientation == DMORIENT_LANDSCAPE)
	lpdv->fMode |= PF_LANDSCAPE;

    lpdv->sCopies = dm.dm.dmCopies;
    lpdv->sDuplex = dm.dm.dmDuplex;

    lpdv->pfPaper   = pf;

    // link to OEM callback function WriteSpoolBuf  or use our own
    lpdv->fnCallback.fnOEMGrxFilter =
	lpRes->fBlockOut & RES_BO_OEMGRXFILTER ?
	    GetProcAddress(hMd, (LPSTR)(DWORD)300) :  WriteSpoolBuf;

    // (09/06/91) link to OEM Dump() call-back. It could be NULL,
    // which means no call-back on Dump().
    lpdv->fnCallback.fnOEMDump = lpcd->fnOEMDump;

    lpdv->oBruteHdr = (LPSTR) &lpdv->bmHdr - (LPSTR)lpdv;

#if 0
    SetRect(&lpdv->rcClipRgn, 0, 0,
	    pf.ptRes.x << lpRes->ptScaleFac.x,
	    pf.ptRes.y << lpRes->ptScaleFac.y);
#else
    // 'ptRes' is changed to be in text resolution units.
    SetRect(&lpdv->rcClipRgn, 0, 0, pf.ptRes.x, pf.ptRes.y);
#endif

    lpdv->fMDGeneral  = lpModelData->fGeneral;
    // 11/27/90 Set the Rotate able bit in Portrait mode
    if (!(lpdv->fMode & PF_LANDSCAPE))
	lpdv->fMDGeneral |= MD_LANDSCAPE_GRX_ABLE;

    lpdv->fText     = fText;
    //lpdv->iTransTab = lpModelData->sDefaultCTT;
#if 0
    // moved after BuildFontMapTable
    lpdv->ptDefaultFont.y = lpModelData->ptDefaultFont.y / lpRes->ptTextScale.y;
    lpdv->ptDefaultFont.x = lpModelData->ptDefaultFont.x / lpRes->ptTextScale.x;
#endif

    lpdv->hUnidrv   = GetModuleHandle(rgchModuleName);
    lpdv->hMd	    = hMd;
    // 'hDC' is initialized at the escape 'SETABORTPROC'.
    // retain the model id (might be used for enumerating resources).
    lpdv->iModel = dm.dx.rgindex[HE_MODELDATA];
    lpdv->sLookAhead = lpModelData->sLookAhead / lpRes->ptTextScale.y;

    lpdv->Resolution = *lpRes;
    // scale 'sTextYOffset' which is used to align graphics and text.
    lpdv->Resolution.sTextYOffset /= lpRes->ptTextScale.y;
    // get the currently selected spot diameter value and brush type
    // adjust spot diameter to be [0, 64]
    lpdv->Resolution.sSpotDiameter =
	    AdjustSpotDi(lpdv->Resolution.sSpotDiameter, dm.dx.dmIntensity, dm.dx.dmBrush);

    lpdv->Resolution.iDitherBrush = dm.dx.dmBrush;

    if (lpdv->fMDGeneral & MD_NO_ADJACENT)
	lpdv->Resolution.fBlockOut |= RES_BO_NO_ADJACENT;

    // retain the port and device name for some escape requests, etc.
    lpdv->aPort       = GlobalAddAtom(lpPort);
    lpdv->aDeviceName = GlobalAddAtom(lpModel);

    // able to download fonts
    // 10/26/90 initialize 3.1 functions dynamically

    // used in TextOut and download font, do not allocate space yet
    lpdv->cbText = 0;

    // check for DLTT support must preceed BuildFontMapTable
    // the printer can download fonts and TrueType exits

    if (lpdh->fTechnology & GPC_TECH_PCL4)
	{
	lpdv->fMode |= PF_PCL4;
	if (GetProfileInt(szAppName, szForceTextBand, 0))
	    lpdv->bf.bForceTextBand = 1;
	}

    // printer VM, converted to bytes
    // truncate if no more than 1KB --- cannot hold any font anyway.
    // Actually, 1KB is an artifact of UniTool mem config list structure.
    // It's meant to be zero memory.
    if (dm.dx.dmMemory <= 1)
	dm.dx.dmMemory = 0;
    if (dm.dx.dmMemory <= dm.dx.dmMemRes)
	lpdv->dlctl.dwPhysMem = 0;
    else
	lpdv->dlctl.dwPhysMem = (DWORD)(dm.dx.dmMemory - dm.dx.dmMemRes) << 10;

    // set minimum free memory requirement at page beginning. If
    // the currently available memory is lower than this number,
    // the driver resets the printer and reclaims the memory used by
    // temporary soft fonts. This happens only at the page beginning.
    // Default: min(256KB, 50% of available physical memory).
#if 0
    lpdv->dlctl.dwMinMem = GetProfileInt(szAppName, szMinMemory, 256) << 10;
    if (lpdv->dlctl.dwMinMem > lpdv->dlctl.dwPhysMem / 2)
	lpdv->dlctl.dwMinMem = lpdv->dlctl.dwPhysMem / 2;
#else
    {
    short   tmp;

    tmp = GetProfileInt(szAppName, szResetPrinter, 0);
    if (tmp == 2)
	// do not reset the printer unless it's already out of memory
	// on the previous page.
	lpdv->dlctl.dwMinMem = 0;
    else if (tmp == 1)
	// reset the printer at the beginning of every page.
	lpdv->dlctl.dwMinMem = lpdv->dlctl.dwPhysMem;
    else
	// default.
	lpdv->dlctl.dwMinMem = lpdv->dlctl.dwPhysMem < 0x40000 ?
				   lpdv->dlctl.dwPhysMem / 2 : 0x40000;
    }
#endif

    // get font metrics for all the fonts available on this model
    // and scale them to current resolution.
    // Currently selected cartridges are indexed by dx.rgFontCarts[] with
    // # of valid entries equal to dx.dmNumCarts.
    // Set up "sDefCTTid" which is needed when processing external PCL
    // fonts in ConvertToGPCFontMetrics().
    lpdv->sDefCTTid = lpModelData->sDefaultCTT;
    lpdv->hFontMap = BuildFontMapTable(lpdv, hMd, lpdh, (LPDM)&dm,
			xdpi, ydpi, !(style & InfoContext) );

    // get the default font width and height
    if (lpdv->hFontMap && lpdv->nFonts > 0)
	{
	LPFONTMAP lpfm;

	// skip over the True-Type entry
	lpfm = (LPFONTMAP) GlobalLock(lpdv->hFontMap) + 1;
	lpdv->ptDefaultFont.y = lpfm->tm.tmHeight;
	lpdv->ptDefaultFont.x = lpfm->tm.tmAveCharWidth;
	GlobalUnlock(lpdv->hFontMap);

	// allow draft mode if there is some device font
	if (dm.dm.dmPrintQuality == DMRES_DRAFT)
	    lpdv->fMode |= PF_DRAFT;
	}
    else    // no device font in this orientation
	{
	// we still have to set the default font width and height, because
	// for printers with no X-move commands and no landscape device
	// font, we have to use spaces to simulate X moves and use the
	// default font width to keep track of how many spaces to use.

	// assume it's 10 cpi fix-pitch font for now
	lpdv->ptDefaultFont.x = lpdh->ptMaster.x / (lpRes->ptTextScale.x * 10);
	// 6 lines per inch
	lpdv->ptDefaultFont.y = lpdh->ptMaster.y / (lpRes->ptTextScale.y * 6);

	// if this is landscape mode, maybe we can do better...
	if (lpdv->fMode & PF_LANDSCAPE)
	    {
	    HANDLE	hResInfo, hResData;
	    LPFONTINFO	lpFont;

	    hResInfo = FindResource(hMd,
			   MAKEINTRESOURCE(lpModelData->sDefaultFontID),
			   MAKEINTRESOURCE(RC_FONT));
	    if (hResData = LoadResource(hMd, hResInfo))
		{
		if ((lpFont = (LPFONTINFO) LockResource(hResData)))
		    {
		    // xdpi and ydpi have been switched for landscape mode.
		    lpdv->ptDefaultFont.y = MulDiv(lpFont->dfPixHeight, xdpi,
						   lpFont->dfVertRes);
		    lpdv->ptDefaultFont.x = MulDiv(lpFont->dfAvgWidth, ydpi,
						   lpFont->dfHorizRes);

		    UnlockResource(hResData);
		    }

		FreeResource(hResData);
		}
	    }
	}

    // copy brute pointers
    Copy((LPSTR) &lpdv->fnBrute, (LPSTR)&fnBrute, sizeof(fnBrute));

    // always initialize the resource handle. (Zhanbing 5/29/90)
    lpdv->hResTabs = hResheTabs;
    // lock the resource at the beginning of each page and unlock it
    // at the end of each page. If there were no ResetDC(), we would have
    // done it at the begin and end of a document.

    // always assign nPlane, LinS 7/20/90

    // 7/5/90	Need to know color or monochrome
    lpdv->bmHdr.bmPlanes = nPlane;
    lpdv->bmHdr.bmBitsPixel = 1;

    lpdv->dibInfo.biBitCount = nPixel;
    lpdv->dibInfo.biPlanes = 1;

    // set DIB header
    lpdv->dibInfo.biXPelsPerMeter = MulDiv(xdpi, 10000, 254);
    lpdv->dibInfo.biYPelsPerMeter = MulDiv(ydpi, 10000, 254);

    // set PF_RECT_FILL bit for INFOCONTEXT case as well. (ZhanW 06/14/91)
    if (GetTableInfo(lpdh, HE_RECTFILL,(LPDM)&dm))
	lpdv->fMode |= PF_RECT_FILL;

    if (lpPC = (LPPAGECONTROL) GetTableInfo(lpdh, HE_PAGECONTROL,(LPDM)&dm))
	lpdv->sMaxCopies = lpPC->sMaxCopyCount;
    else
	lpdv->sMaxCopies = 1;

    // if style is 0, initialize support module and graphics peripheral for
    // use by GDI routines (do necessary heap allocations)
    if (style & InfoContext)
	{
	lpdv->fMode |= PF_INFOCONTEXT;
	lpdv->dlctl.sMaxDownFonts = 0xffff;
	}
    else
	{
	// has hardware font, need priority queue support
	if (lpdv->hFontMap && lpdv->fMDGeneral & MD_SERIAL)
	    if (!(InitPQ(lpdv)))
		goto enable_exit;

	if ((lpdv->fc.sPrinterMax = (WORD)lpModelData->sMaxFontsPage) < 0x8000)
	    {
	    if (lpdv->fc.hEntry = GlobalAlloc(GHND, CFONTENTRY * sizeof(short)))
		{
		lpdv->fc.sEntry = CFONTENTRY;
		lpdv->fc.lpEntry = (LPSHORT)GlobalLock(lpdv->fc.hEntry);
		}
	    else
		// no tracking will be done due to low memory
		lpdv->fErrMode |= ERR_NO_TRACKING;

	    lpdv->ctl.bTTBitmapForced = FALSE;
	    }

	BuildCommandTable(lpdv, lpdh, &dm);

	if (lpdv->rgocdCmd[CMD_CM_XM_ABS] == NOOCD &&
	    lpdv->rgocdCmd[CMD_CM_XM_REL] == NOOCD)
	    lpdv->fMode |= PF_NO_X_MOVE_CMD;

	if (lpdv->rgocdCmd[CMD_CM_YM_ABS] == NOOCD &&
	    lpdv->rgocdCmd[CMD_CM_YM_REL] == NOOCD)
	    lpdv->fMode |= PF_NO_Y_MOVE_CMD;

	// set up the default character translation table.
	lpdv->hDefaultCTT = LoadCTT(lpdv, lpModelData->sDefaultCTT);
	lpdv->sDefCTTid   = lpModelData->sDefaultCTT;
	lpdv->hCurrentCTT = NULL;
	lpdv->sCTTid = 0;

	//
	// what does it do???	(zhanw 8/30/90)
	//
	// enable color brute, without the inqure info bit set
	if (nPlane == 3)
	    (fnBrute.lpEnable)((LPGDIINFO)NULL, (short)NULL, (LONG)NULL,
					  (LONG)NULL, (LPDM)NULL);

	if (dm.dx.dmBand == DMBAND_SMALL)
	    lpdv->fMode |= PF_MULTIPLEBANDS;
	}

    // allocate memory for the list of (temporary) soft font id's
    if (lpModelData->rgi[MD_I_DOWNLOADINFO] != NOT_USED)
	{
//	lpdv->dlctl.sNumDownFonts = 0;
	lpdv->dlctl.sMaxDLSlots = DOWN_FONT_UNIT;
	if (lpdv->dlctl.hDownFontList = GlobalAlloc(GHND,
				 DOWN_FONT_UNIT * sizeof(SFDL)))
	    lpdv->dlctl.lpDownFontList = GlobalLock(lpdv->dlctl.hDownFontList);
	else
	    goto enable_exit;
	}

    if (!(lpdv->fText & TC_RA_ABLE) && !fTTBitmap && lpDLI &&
	lpDLI->cbBitmapFontDsc == sizeof(PCLHEADER) &&
	!(lpModelData->fGeneral & MD_SERIAL) && InitTTFunc())
	{
	lpdv->fMode |= PF_DLTT;
	// 11/21/90 (ZhanW) must ensure 'idTTGen' is initialized to be
	// greater than the total # of entries in 'hFontMap' table.
	lpdv->dlctl.idTTGen = TT_ID_START;  // I don't know why this number, will find out.

	// oops, exceeded the number of download fonts
	if (lpdv->dlctl.sMaxDownFonts == 0)
	    lpdv->fMode |= PF_BMPTT;
	}

    InitOutputCtl(lpdv, (LPDM)&dm);

#if 0
    if (GetProfileInt(lpModel, "PAGERESET", 0))
	lpdv->fMode |= PF_RESETPAGE;
#endif

    status = 1;

enable_exit:

    UnlockResource(hResheTabs);
    return status;
}

//----------------------------------------------------------------------------//
// Function:	FillBrute						      //
//									      //
// Action:	fills OEM brute routines.  If this is a monochrome printer    //
//		call the display driver, otherwise call the color library     //
//									      //
// Parameter:	11/15/90						      //
//		nPlane and nPixel determines whether dmcolor, or the dib      //
//		driver should be used.					      //
//									      //
// Return:	Boolean value indicating whether DIB brute will be used       //
//									      //
// History:	5/18/90 Lin Shaw [LinS] 				      //
//		Error checking for failure to load dmColor.dll		      //
//		default to Display Brute				      //
//		11/13/90 LinS
//		Declare function pointers, add DIB support
//		11/15/90 LinS
//		Changed parameters.
//----------------------------------------------------------------------------//

short NEAR PASCAL FillBrute(lpBrute, nPlane, nPixel)
LPFNBRUTE   lpBrute;
short	    nPlane;
short	    nPixel;
{
    HANDLE  hMod, hGDI;
    short   i;
    FARPROC FAR *lpfn;

    SetWordValue((LPSHORT)lpBrute, 0x0, sizeof(FNBRUTE) / 2);

    hGDI = GetModuleHandle(rgchGDI);

    // use the Color library for planar models

    if (nPlane == 3)
	{
	lpfn = (FARPROC FAR *) lpBrute;

	// load color library
	// error code is less than 32
	if ((hMod = LoadLibrary(rgchColorLib)) >= 32)
	    {
	    // color library is found
	    // get the appropriate brute function pointers
	    for (i = 0; i < MAX_BRUTE; i++)
		*lpfn++ = GetProcAddress(hMod, (LPSTR)(LONG)i + 1);

	    return nPlane;
	    }
	else
	    {
	    // should never happen
	    DBMSG("UNIDRV:GlEnable(): DMCOLOR.LIB is not found.\n");
	    nPlane = 1;
	    }
	// fall through to b/w printing
	}

    // anything else default to black and white display or DIB driver
    lpBrute->lpBitBlt = dmBitblt;
    lpBrute->lpColorInfo = dmColorInfo;

    // go directly to the display driver if no brute was provided
    lpBrute->lpDisable = (LPDMDisable)NULL;
    lpBrute->lpEnumDFonts = dmEnumDFonts;
    lpBrute->lpEnumObj = dmEnumObj;
    lpBrute->lpOutput = dmOutput;
    lpBrute->lpPixel = dmPixel;
    lpBrute->lpRealizeObject = dmRealizeObject;
    lpBrute->lpStrBlt = dmStrBlt;
    lpBrute->lpScanLR = dmScanLR;

    if (lpBrute->lpExtTextOut = (LPDMExtTextOut)GetProcAddress(hGDI, (LPSTR)(DWORD) 214))
	{
	// use dib driver
	lpBrute->lpGetCharWidth = (LPDMGetCharWidth)GetProcAddress(hGDI, (LPSTR)(DWORD) 215);
	lpBrute->lpStretchBlt = (LPDMStretchBlt)GetProcAddress(hGDI, (LPSTR)(DWORD) 216);
	lpBrute->lpDIBBits = (LPDMDIBBits)GetProcAddress(hGDI, (LPSTR)(DWORD) 217);
	lpBrute->lpStretchDIB = (LPDMStretchDIB)GetProcAddress(hGDI, (LPSTR)(DWORD) 218);
	lpBrute->lpSetDIBToDev = (LPDMSetDIBToDev)GetProcAddress(hGDI, (LPSTR)(DWORD) 219);
	lpBrute->lpEnable = (LPDMEnable)dmEnable;
	}
    else
	{
	lpBrute->lpEnable = (LPDMEnable)dmEnable;
	// no DIB driver, so nPixel must be 1
	if (nPixel != 1)
	    // should not happen
	    DBMSG("UNIDRV:GlEnable(): DIB driver is not supported.\n");
	}

    return nPlane;
}


//----------------------------------------------------------------------------//
//  Function:	SetGdiInfo						      //
//									      //
//  Action:	Fills in the GDIINFO structure portion which is dependent on  //
//		the resolution						      //	      //
//----------------------------------------------------------------------------//

VOID NEAR PASCAL SetGdiInfo(lpGdiInfo, width, height, xdpiText, ydpiText)
LPGDIINFO   lpGdiInfo;
short	    width;		  // width in text resolution units
short	    height;		  // height in text resolution units
short	    xdpiText, ydpiText;   // text resolution units
{

    // translate from DPI to millimeters
    lpGdiInfo->dpHorzSize = MulDiv(width, 254, xdpiText * 10);
    lpGdiInfo->dpVertSize = MulDiv(height, 254, ydpiText * 10);

    // size in device pixels
    lpGdiInfo->dpHorzRes = width;
    lpGdiInfo->dpVertRes = height;

    // aspect ratio is the reverse of DPI
    lpGdiInfo->dpAspectX = ydpiText;
    lpGdiInfo->dpAspectY = xdpiText;
    lpGdiInfo->dpAspectXY = hypoteneous(xdpiText, ydpiText);
    lpGdiInfo->dpStyleLen = 2 * lpGdiInfo->dpAspectXY;

    lpGdiInfo->dpMLoVpt.x =
    lpGdiInfo->dpMHiVpt.x =
    lpGdiInfo->dpELoVpt.x =
    lpGdiInfo->dpEHiVpt.x =
    lpGdiInfo->dpTwpVpt.x = xdpiText;

    lpGdiInfo->dpMLoVpt.y =
    lpGdiInfo->dpMHiVpt.y =
    lpGdiInfo->dpELoVpt.y =
    lpGdiInfo->dpEHiVpt.y =
    lpGdiInfo->dpTwpVpt.y = -ydpiText;

    lpGdiInfo->dpLogPixelsX = xdpiText;
    lpGdiInfo->dpLogPixelsY = ydpiText;
}


//----------------------------------------------------------------------------//
// Function:	InitPQ							      //
//									      //
// Action:	Initializes the priority queue used to serialize hardware     //
//		fonts							      //
//		Allocates character heap and calls GDI.CreatePQ 	      //
//----------------------------------------------------------------------------//

short NEAR PASCAL InitPQ(lpdv)
LPDV lpdv;
{
    if (!HeapInit((LPHEAP)&lpdv->hpTextOut, CCHPQHEAP))
	return FALSE;

    if (!(lpdv->hYPQ = CreatePQ(CPQENTRY)))
	{
	GlobalFree(lpdv->hpTextOut.hHeap);
	return FALSE;
	}

    if (!(lpdv->hXPQ = CreatePQ(CPQENTRY)))
	{
	DeletePQ(lpdv->hYPQ);
	GlobalFree(lpdv->hpTextOut.hHeap);
	return FALSE;
	}

    return TRUE;
}


//----------------------------------------------------------------------------//
// Function:	InitOutputCtl						      //
//									      //
// Action:	Initializes output control structure, which becomes part of   //
//		lpdv, physical device structure 			      //
//									      //
// History:	5/21/90 Scale to current resolution			      //
//----------------------------------------------------------------------------//

short NEAR PASCAL InitOutputCtl(lpdv, lpdm)
LPDV		lpdv;
LPDM		lpdm;
{
    if (lpdm->dx.rgindex[HE_COLOR] < 0)
	// the printer is B/W.
	// bypass sending any CMD_GRX_COLOR sequence for B/W models.
	lpdv->ctl.sColor = 0;
    else
	// force sending one CMD_GRX_COLOR sequence before any output.
	lpdv->ctl.sColor = -1;

    // initialize the id of last font used.
    lpdv->ctl.sFont = -1;
}


//------------------------------------------------------------------------------
// Function:	BuildCommandTable()
//
// Action:  Construct the internal command table from various structures,
//	    such as PAGECONTROL, CURSORMOVE, FONTSIMULATION, DEVCOLOR, etc..
//	    Also, retain the order of sending BEGIN_DOC escape sequences
//	    and other relevant information as well.
//	    Check for TIFF compression support as well.
//
// Created: 09/07/90 ZhanW
//------------------------------------------------------------------------------

VOID NEAR PASCAL BuildCommandTable(lpdv, lpdh, lpdm)
LPDV	lpdv;
LPDH	lpdh;
LPDM	lpdm;
{
    LPSHORT	    rgocdCmd;
    LPRESOLUTION    lpRes;
    LPCOMPRESSMODE  lpCompressMode;
    LPPAGECONTROL   lpPageControl;
    LPCURSORMOVE    lpCursorMove;
    LPFONTSIMULATION	lpFontSim;
    LPDEVCOLOR	    lpDevColor;
    LPRECTFILL	    lpRectFill;
    LPPAPERSIZE     lpSize;
    LPPAPERSOURCE   lpSource;
    LPPAPERQUALITY  lpPaperQuality;
    LPTEXTQUALITY   lpTextQuality;
    LPDOWNLOADINFO  lpDLI;
    short	    i;

    rgocdCmd = lpdv->rgocdCmd;

    // initialize command table in PDEVICE by NOOCD
    for (i = 0; i < MAXCMD + MAXECMD; i++)
	rgocdCmd[i] = NOOCD;

    if (lpRes = (LPRESOLUTION) GetTableInfo(lpdh, HE_RESOLUTION, lpdm))
	Copy((LPSTR) &rgocdCmd[CMD_RES_FIRST], (LPSTR) lpRes->rgocd,
	     RES_OCD_MAX * sizeof(OCD));
    else
	DBMSG("Unidrv:GlEnable: no RESOLUTION structure!\n");

    // copy compression code if TIFF compression is supported.
    if (SupportTIFF(lpdv, lpdh, lpdm))
	{
	lpdv->fMode |= PF_SUPPORT_TIFF;
	// lpdm->rgindex[HE_COMPRESSION] has been set up in SupportTIFF
	lpCompressMode = (LPCOMPRESSMODE) GetTableInfo(lpdh,
					      HE_COMPRESSION, lpdm);
	Copy((LPSTR) &rgocdCmd[CMD_CMP_FIRST],
	     (LPSTR) lpCompressMode->rgocd, CMP_OCD_MAX * sizeof(OCD));
	}

    if (lpPageControl = (LPPAGECONTROL) GetTableInfo(lpdh, HE_PAGECONTROL,lpdm))
	{
	lpdv->orgwStartDocCmdOrder = lpPageControl->orgwOrder;
    //	Done before calling BuildCommandTable
    //	lpdv->sMaxCopies = lpPageControl->sMaxCopyCount;
	Copy((LPSTR) &rgocdCmd[CMD_PC_FIRST], (LPSTR) lpPageControl->rgocd,
	     PC_OCD_MAX * sizeof(OCD));
	}
    else
	{
	lpdv->orgwStartDocCmdOrder = NOT_USED;
    //	lpdv->sMaxCopies = 1;
	}

    if (lpCursorMove = (LPCURSORMOVE) GetTableInfo(lpdh, HE_CURSORMOVE,lpdm))
	{
	lpdv->fXMove = lpCursorMove->fXMove;
	lpdv->fYMove = lpCursorMove->fYMove;
	Copy((LPSTR) &rgocdCmd[CMD_CM_FIRST], (LPSTR) lpCursorMove->rgocd,
	     CM_OCD_MAX * sizeof(OCD));
	ComputeMinXMoveUnits(lpdv, lpdh);
	}

    if (lpFontSim = (LPFONTSIMULATION) GetTableInfo(lpdh, HE_FONTSIM, lpdm))
	Copy((LPSTR) &rgocdCmd[CMD_FS_FIRST], (LPSTR) lpFontSim->rgocd,
	     (CMD_FS_LAST - CMD_FS_FIRST + 1) * sizeof(OCD));

    if (lpDLI = (LPDOWNLOADINFO) GetTableInfo(lpdh, HE_DOWNLOADINFO, lpdm))
	{
	Copy((LPSTR) &rgocdCmd[CMD_DLI_FIRST], (LPSTR) lpDLI->rgocd,
	    DLI_OCD_MAX * sizeof(OCD));
	lpdv->dlctl.cbBitmapFontDsc = lpDLI->cbBitmapFontDsc;

	// the only kind of bitmap we can incrementally download
	if (lpdv->dlctl.cbBitmapFontDsc == sizeof(PCLHEADER))
	    lpdv->dlctl.cbBitmapCharDsc = lpDLI->cbBitmapCharDsc;

	// as of now, "lpdv->dlctl.sNumDownFonts" contains the total #
	// of permanent soft fonts installed. Take it out from the max
	// # of soft fonts that can be downloaded, if there is such a
	// limit. Then, reset the counter. Also reset at the beginning
	// of every page.
	lpdv->dlctl.sMaxDownFonts = (WORD)lpDLI->sMaxFontCount;
	if (lpdv->dlctl.sMaxDownFonts < lpdv->dlctl.sNumDownFonts)
	    // can no longer download any font.
	    lpdv->dlctl.sMaxDownFonts = 0;
	else
	    lpdv->dlctl.sMaxDownFonts -= lpdv->dlctl.sNumDownFonts;

	lpdv->dlctl.sNumDownFonts = 0;
	}

    if (lpDevColor = (LPDEVCOLOR) GetTableInfo(lpdh, HE_COLOR, lpdm))
	{
	// process text colors first, and then graphics colors.
	Copy((LPSTR) &rgocdCmd[CMD_DC_TC_FIRST],
	     (LPSTR)lpDevColor->rgocdText, DC_TC_MAX * sizeof(OCD));

	rgocdCmd[CMD_DC_GC_SETCOLORMODE] = lpDevColor->ocdSetColorMode;

	// Plane model
	if (lpDevColor->sPlanes > 1)
	    {
	    lpdv->fColorFormat = lpDevColor->fGeneral;
	    lpdv->wDevPlanes = lpDevColor->sPlanes;
//	    rgocdCmd[CMD_DC_GC_BASECMD] =
//		lpDevColor->ocdSetColorMode;
	    Copy((LPSTR) &rgocdCmd[CMD_DC_GC_FIRST],
		 (LPSTR)lpdh + lpdh->loHeap +
			       lpDevColor->orgocdPlanes,
		 lpDevColor->sPlanes * sizeof(OCD));
#if 0
	    if (!(lpDevColor->Raster.ColorPlane.fFormat & DC_CF_PLANE_OCDS))
		rgocdCmd[CMD_DC_GC_BASECMD] =
		    lpDevColor->Raster.ColorPlane.ocdPlaneColor;
	    Copy((LPSTR) &rgocdCmd[CMD_DC_GC_FIRST],
		 (LPSTR)lpdh + lpdh->loHeap +
			       lpDevColor->Raster.ColorPlane.orgwPlaneColors,
		 lpDevColor->Raster.ColorPlane.wPlane * sizeof(OCD));
#endif
	    }
	else
	    {
	    // pixel model. This implementation is incomplete! --- haven't
	    // saved 'wBitsPerPixel', 'wFormat', and 'wModel'.
	    }
	}
    if (lpRectFill = (LPRECTFILL) GetTableInfo(lpdh, HE_RECTFILL,lpdm))
	{
	//lpdv->fMode |= PF_RECT_FILL;
	lpdv->fRectFillGeneral = lpRectFill->fGeneral;
	lpdv->wMinGray = lpRectFill->wMinGray;
	lpdv->wMaxGray = lpRectFill->wMaxGray;
	Copy((LPSTR) &rgocdCmd[CMD_RF_FIRST], (LPSTR)lpRectFill->rgocd,
	     RF_OCD_MAX * sizeof(OCD));
	}

    if (lpSource = (LPPAPERSOURCE) GetTableInfo(lpdh, HE_PAPERSOURCE, lpdm))
	{
	rgocdCmd[CMD_PAPERSOURCE] = lpSource->ocdSelect;
	lpdv->fPaperSrc = lpSource->fGeneral;
	}
    else
	lpdv->fPaperSrc = 0;

    //	Paper size must come after paper source, since EJECTFF is applied
    //	to lpdv->fPaperSrc

    if (lpSize = (LPPAPERSIZE) GetTableInfo(lpdh, HE_PAPERSIZE, lpdm))
	{
	rgocdCmd[CMD_PAPERSIZE] = lpSize->ocdSelect;
	if (lpSize->fGeneral & PS_EJECTFF)
	    lpdv->fPaperSrc |= PSRC_EJECTFF;
	}

    if (lpPaperQuality = (LPPAPERQUALITY)GetTableInfo(lpdh, HE_PAPERQUALITY, lpdm))
	rgocdCmd[CMD_PAPERQUALITY] = lpPaperQuality->ocdSelect;

    if (lpTextQuality = (LPTEXTQUALITY) GetTableInfo(lpdh, HE_TEXTQUAL,lpdm))
	rgocdCmd[CMD_TEXTQUALITY] = lpTextQuality->ocdSelect;

 }

//--------------------------*GetBruteFormat*------------------------------------
// Action: find out the color brute format and return the index to DEVCOLOR
//  structure to be used.
//
// Created:  LinS
// Modified: ZhanW 10/02/91
//		remove the DIB option. Search only DEVCOLOR structures
//		supported in this model.
//------------------------------------------------------------------------------
short NEAR PASCAL GetBruteFormat(lpdh, lpModelData, lpPlane, lpPixel)
LPDH	lpdh;
LPMODELDATA lpModelData;
LPSHORT lpPlane;
LPSHORT lpPixel;
{
#if 0
    short	i;
    LPDEVCOLOR	lpDevColor;
    BOOL	bDIB;

    // stupid way to find out if DIB driver is present
    bDIB = (GetProcAddress(GetModuleHandle(rgchGDI), (LPSTR)(DWORD) 217) != NULL);

    // modify to only look at color models supported by lpModel
    lpDevColor = (LPDEVCOLOR) ((LPSTR)lpdh + lpdh->rghe[HE_COLOR].sOffset);

    // try all color models
    for (i = 0; i < lpdh->rghe[HE_COLOR].sCount; i++)
	{
	// found a pixel model
	if ((*lpPixel = lpDevColor->sBitsPixel) > 1)
	    {
	    // dib driver is present
	    if (bDIB)
		break;
	    }

	*lpPixel = 1;
	*lpPlane = lpDevColor->sPlanes;

	// if separate black ink is available, one of those planes for black
	// ink
	if (lpDevColor->fGeneral & DC_EXTRACT_BLK)
	    --(*lpPlane);

	// wants to use plane color model
	if (*lpPlane == 3)
	    // found the color library
	    if (LoadLibrary(rgchColorLib) >= 32)
		break;

	*lpPlane = 1;
	}

    return i;
#else

    LPSHORT lpIndex;
    LPDEVCOLOR	lpDevColor;

    *lpPlane = 1;
    *lpPixel = 1;
    lpIndex = (LPSHORT)((LPSTR)lpdh + lpdh->loHeap +
			lpModelData->rgoi[MD_OI_COLOR]);
    // check if the printer supports color plane model.
    for ( ; *lpIndex; lpIndex++)
	{
	lpDevColor = (LPDEVCOLOR)GetTableInfo(lpdh, HE_COLOR,
					      (LPDM)(LONG)(*lpIndex - 1));
	if (lpDevColor->sBitsPixel > 1)
	    continue;

	*lpPlane = lpDevColor->sPlanes;

	// if separate black ink is available, one of those planes for black
	// ink
	if (lpDevColor->fGeneral & DC_EXTRACT_BLK)
	    --(*lpPlane);

	// wants to use plane color model. Check if the color library exists.
	if (*lpPlane == 3)
	    {
	    if (LoadLibrary(rgchColorLib) >= 32)
		break;	    // succeed!
	    else
		{
		// cannot load the color library. Use B/W brute format.
		*lpPlane = 1;
		return -1;
		}
	    }
	}
    return *lpIndex - 1;
#endif
}

//------------------------*ComputeMinXMoveUnits*----------------------------
//  Action: calculate the equivlent master units for 1 device units for each
//	    of the available X move commands and save the maximum of these
//	    values in "lpdv->sXMoveUnits". When printing, if the amount of
//	    X move asked for is less than "lpdv->sXMoveUnits", unidrv will
//	    not send out any command but remember the remainder and
//	    compensate later.
//---------------------------------------------------------------------------

VOID NEAR PASCAL ComputeMinXMoveUnits(lpdv, lpdh)
LPDV	lpdv;
LPDH	lpdh;
{
    LPCD    lpcd;
    LPEXTCD lpextcd;
    OCD     ocd;
    short   sTemp, cmd;
    short   div, mul;

    for (cmd = CMD_CM_XM_REL; cmd <= CMD_CM_XM_RELLEFT; cmd++)
	{
	if ((ocd = lpdv->rgocdCmd[cmd]) == NOOCD)
	    sTemp = NOOCD;
	else
	    {
	    lpcd = (LPCD)((LPSTR)lpdh + lpdh->loHeap + ocd);
	    lpextcd = (LPEXTCD)(lpcd->rgchCmd + lpcd->wLength);
	    div = lpextcd->sUnit > 1 ? lpextcd->sUnit : 1;
	    mul = lpextcd->sUnitMult > 1 ? lpextcd->sUnitMult : 1;
	    // compute the equivlent master units for 1 device unit.
	    sTemp = div / mul;
	    }
	if (sTemp == 0)
	    sTemp = 1;
	if (cmd == CMD_CM_XM_REL)
	    lpdv->sMinXRight = sTemp;
	else
	    lpdv->sMinXLeft = sTemp;
	}
#if 0
    // loop through 3 possible X move commands
    for (cmd = CMD_CM_XM_ABS; cmd <= CMD_CM_XM_RELLEFT; cmd++)
	{
	if ((ocd = lpdv->rgocdCmd[cmd]) == NOOCD)
	    continue;
	lpcd = (LPCD)((LPSTR)lpdh + lpdh->loHeap + ocd);
	lpextcd = (LPEXTCD)(lpcd->rgchCmd + lpcd->wLength);
	div = lpextcd->sUnit > 1 ? lpextcd->sUnit : 1;
	mul = lpextcd->sUnitMult > 1 ? lpextcd->sUnitMult : 1;
	// compute the equivlent master units for 1 device unit.
	sTemp = ((1 - lpextcd->sUnitAdd) * div) / mul;
	if (sTemp > sMinXMoveUnits)
	    sMinXMoveUnits = sTemp;
	}
    lpdv->sMinXMoveUnits = sMinXMoveUnits;
#endif
}

short FAR PASCAL dmEnable(lpgi, style, lpModel, lpPort, lpStuff)
LPGDIINFO lpgi;
short	style;
LPSTR	lpModel;
LPSTR	lpPort;
LPDM	lpStuff;
{
    HDC hDC;

    if (hDC =  GetDC(0))
	{
	lpgi->dpCurves = GetDeviceCaps(hDC, CURVECAPS);
	lpgi->dpLines  =  GetDeviceCaps(hDC, LINECAPS);
	lpgi->dpPolygonals = GetDeviceCaps(hDC, POLYGONALCAPS);
	lpgi->dpText   = GetDeviceCaps(hDC, TEXTCAPS);
	lpgi->dpClip   = GetDeviceCaps(hDC, CLIPCAPS);
	lpgi->dpRaster = GetDeviceCaps(hDC, RASTERCAPS);
	ReleaseDC(0, hDC);
	}
    else
	{
	lpgi->dpCurves = CC_NONE;
	lpgi->dpLines  = LC_POLYLINE;
	lpgi->dpPolygonals = PC_SCANLINE;
	lpgi->dpText   = TC_RA_ABLE | TC_OP_STROKE | TC_CP_STROKE;
	lpgi->dpClip   = CP_NONE;

	if (IsVer31())
	    lpgi->dpRaster = RC_BIGFONT;
	else
	    lpgi->dpRaster = 0;

	lpgi->dpRaster |= RC_BITBLT | RC_BITMAP64;
	}
}
