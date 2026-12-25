//----------------------------------------------------------------------------//
// Filename:	Control.c						      //
//									      //
// Segment:	ESCAPE							      //
//									      //
// GDI interface routines in this file are:				      //
//  Control		@3						      //
//									      //
// References:								      //
//  ExtDeviceMode(): DevMode segment.					      //
//  Dump()	   : Escape segment.						//
//									      //
//----------------------------------------------------------------------------//

#include "generic.h"

#define BLACKNESS	    (DWORD)0x00000042 /* dest = BLACK		*/

//#define PROFILE
//#define TIMING
#define RESETPAGE
#define PF_RESETPAGE	    0x00080000	// reset fonts every page

//----------------------------------------------------------------------------//
// Function:Control(lpdv, function, lpInData, lpOutData)		  //
//									      //
// Action:  This routine allows the applications to perform a device-	      //
//	    dependent operations according to the value in 'function'.        //
//									      //
// History:
//  5/31/90: Use form feed if PSRC_EJECTFF is set
//  3/05/91: Handle draftmode in GetBandFormat
//----------------------------------------------------------------------------//

short FAR PASCAL GlControl(lpdv, function, lpInData, lpOutData)
LPDV	lpdv;
short	function;
LPSTR	lpInData;
LPSTR	lpOutData;
{
    register LPCTL lpctl;
    short   maxBand;
#ifdef TIMING
    static DWORD dwTimeStart;  // the moment of starting this print job
#endif

    lpctl = &lpdv->ctl;

    switch (function)
    {
    // Finished writing to a
    // a page.	For Banding devices, simply returns the status of
    // the document since all action has been performed during the last band
    // in the NEXTBAND call:
    case NEWFRAME:
	return lpctl->status;

    case NEXTBAND:
	return ControlNextBand(lpdv, (LPPOINT)lpInData, (LPRECT)lpOutData);

    case DRAFTMODE:
    // lpInData points to a short to turn draft mode on or off.
	if (*lpInData && lpdv->nFonts > 0)
	    // turn on draftmode only if there is any device font.
	    lpdv->fMode |= PF_DRAFT;
	else
	    lpdv->fMode &= ~PF_DRAFT;
	break;

    // Returns non-zero for escapes which are implemented and zero otherwise.
    case QUERYESCSUPPORT:
	switch (* (LPSHORT)lpInData)
	{
	case NEWFRAME:
	case ABORTDOC:
	case NEXTBAND:
	case QUERYESCSUPPORT:
	case STARTDOC:
	case ENDDOC:
	case DRAFTMODE:
	case GETPHYSPAGESIZE:
	case GETPRINTINGOFFSET:
	case GETSCALINGFACTOR:
	case PASSTHROUGH:
	case BANDINFO:
	case GETSETPRINTORIENT:
//	case GETSETPAPERMETRICS:
//	case GETEXTENTTABLE:
	case GETEXTENDEDTEXTMETRICS:
	case GETPAIRKERNTABLE:
	case GETTRACKKERNTABLE:
	case ENUMPAPERMETRICS:
	case RESETDEVICE:
	case GETSETPAPERBINS:
	case ENUMPAPERBINS:
	    return TRUE;

	case SETDIBSCALING:
	    lpdv->ctl.bOldPaintBrush = TRUE;
	    return FALSE;

	case SETCOPYCOUNT:
	    // able to make more than one copy
	    return (lpdv->sMaxCopies > 1);

	case ENABLEDUPLEX:
	    if (lpdv->fMDGeneral & MD_DUPLEX)
		return TRUE;
	    else
		return FALSE;

	case DRAWPATTERNRECT:
	    if (lpdv->fMode & PF_RECT_FILL)
		{
		if (lpdv->fRectFillGeneral & RF_WHITE_ABLE)
		    return 2;
		return 1;
		}
	    // fall through, return 0, doesn't support area fill

	default:
	    return FALSE;
	}

    // This escape gives the driver the hDC of the window where control
    // should go back to after aborting a print job.  The driver simply
    // saves it in lpdv, and use it when calling OpenJob().
    case SETABORTPROC:
	lpdv->hDC = *(HANDLE far *)lpInData;
	break;

    // Start a new document. A document can contain multiple papges.
    // This escape together with ENDDOC ensures that multiple pages in a
    // document will come out consecutively on the printer even when the
    // printer is shared by multiple users.
    case STARTDOC:
	// allow only one print job, no print job yet
	if (!lpctl->hJob)
	    {
	    char rgchDevName[CCHDEVICENAME];

	    // take output port name from lpOutData ...
	    if (lpOutData)
		lpOutData = ((LPDOCINFO)lpOutData)->lpszOutput;
	    if (!lpOutData)
		{
		if (!GlobalGetAtomName(lpdv->aPort, (LPSTR)rgchDevName,
		    CCHDEVICENAME))
		    return -1;
		lpOutData = rgchDevName;
		}

	    if (!(lpdv->lpdh = (LPDH) LockResource(lpdv->hResTabs)))
		return -1;

	    // if there is not enough memory, return an error flag.
	    if (!GetBandFormat(lpdv))
		{
		UnlockResource(lpdv->hResTabs);
		lpdv->lpdh = 0;
		return -1;
		}

#ifdef TIMING	// write to FILE "NUL"
	    dwTimeStart = GetCurrentTime();
	    lpctl->hJob =
		OpenJob((LPSTR)"c:\\nul", (LPSTR)lpInData, lpdv->hDC);
#else
	    lpctl->hJob =
		OpenJob(lpOutData, (LPSTR)lpInData, lpdv->hDC);
#endif

	    // OpenJob is successfull
	    // nagative value ==> error. hJob is unsigned
	    if (lpctl->hJob & 0x8000)
		{
		// error from OpenJob
		FreeBandBuffers(lpdv);
		UnlockResource(lpdv->hResTabs);
		lpdv->lpdh = 0;
		lpctl->status = lpctl->hJob;
		lpctl->hJob = 0;
		}
	    else
		{
		lpctl->iPage = 0;
		//GetBandFormat(lpdv);
#ifdef PROFILE
		ProfSetup(512, 0);
		ProfSampRate(4, 1);
		ProfStart();
#endif

		StartSpoolPage(lpctl->hJob);

		lpctl->status = 1;
		}
	    }
	else
	    lpctl->status = -1;

	return lpctl->status;

    case RESETDEVICE:
	// first, make sure "lpInData" is our PDEVICE. Apps such as
	// Bidstream's Facelift gives us a bogus "lpInData" which
	// causes WinWord 2.0 not printing at all (with Win31print=1).
	if (((LPDV)lpInData)->iType != BM_DEVICE ||
	    lpdv->aDeviceName != ((LPDV)lpInData)->aDeviceName)
	    return FALSE;

	if (lpdv->ctl.hJob = ((LPDV)lpInData)->ctl.hJob)
	    {
	    // Free first so there is memory to do GetBandFormat for the
	    // new lpdv
	    if (!(lpdv->lpdh = (LPDH) LockResource(lpdv->hResTabs)))
		return FALSE;

	    FreeBandBuffers((LPDV)lpInData);
	    if (!(GetBandFormat(lpdv)))
		return FALSE;

	    lpdv->fMode |= PF_RESETDC;
	    lpdv->ctl.iPage = ((LPDV)lpInData)->ctl.iPage;
	    lpdv->ctl.status = 1;
	    UnlockResource(((LPDV)lpInData)->hResTabs);
	    ((LPDV)lpInData)->lpdh = NULL;
	    lpdv->hDC = ((LPDV)lpInData)->hDC;
	    }

	// copy over TrueType context
	lpdv->dlctl.idTTGen = ((LPDV)lpInData)->dlctl.idTTGen;
	// copy over soft font downloading context as well.
	lpdv->dlctl.hDownFontList = ((LPDV)lpInData)->dlctl.hDownFontList;
	lpdv->dlctl.lpDownFontList = ((LPDV)lpInData)->dlctl.lpDownFontList;
	lpdv->dlctl.sNumDownFonts = ((LPDV)lpInData)->dlctl.sNumDownFonts;
	// Zero out the handle so it won't get freed
	((LPDV)lpInData)->dlctl.hDownFontList = 0;
	break;

    // This escape ends a document.  The driver, upon receiving this
    // escape closes a job and the spooler sends it to the printer.
    // For Type I printers it simply calls CloseJob().	For other printers
    // this is where downloadable fonts may be reset.
    case ENDDOC:
    // Abort the current print job since the last ENDDOC.
    case ABORTDOC:
	{
	if (function == ABORTDOC)
	    {
	    if (lpctl->hJob)
		{
		DeleteJob(lpctl->hJob, 0);
		HeapFree(&lpdv->hpTextOut);
		lpctl->sBand = 0;
		if (lpdv->fMode & PF_ANYTEXT_BAND)
		    {
		    while (ExtractPQ(lpdv->hYPQ) != PQERROR)
			;
		    while (ExtractPQ(lpdv->hXPQ) != PQERROR)
			;
		    }
		}
	    }
	else
	    {
	    if (!lpctl->hJob)
		break;

	    // ENDDOC case:

	    // 1/31/90 LinS
	    // StartSpoolPage(lpctl->hJob);

	    WriteChannel(lpdv, CMD_PC_ENDDOC);

	    FlushSpoolBuf(lpdv);
	    EndSpoolPage(lpctl->hJob);
	    CloseJob(lpctl->hJob);

	    // RESET will clear all temporary soft fonts on the printer.
	    DL_EraseDLFontList((LPDLCTL)&lpdv->dlctl);

	    ReportPageErrs(lpdv);

	    // do not delete truetype records.	TrueType fonts are tracked
	    // on a per job basis.

#ifdef PROFILE
	    ProfStop();
	    ProfFinish();
#endif
	    }

	UnlockResource(lpdv->hResTabs);
	lpdv->lpdh = NULL;

	// no outstanding job
	lpctl->hJob = 0;

	FreeBandBuffers(lpdv);

#ifdef TIMING
	if (function == ABORTDOC)
	    WriteProfileString("unidrv", "Time", "Aborted!");
	else
	{
	char	szBuffer[128];
	DWORD	dwTimeEnd;
	DWORD	dwTimeElapsed;	// assume less than 65,536 * 0.1 seconds

	dwTimeEnd = GetCurrentTime();
	dwTimeElapsed = dwTimeEnd > dwTimeStart ? dwTimeEnd - dwTimeStart :
			    (0xFFFFFFFF - dwTimeStart) + dwTimeEnd;
	itoa(szBuffer, HIWORD(dwTimeElapsed) * 655 + LOWORD(dwTimeElapsed) /100);
	WriteProfileString("unidrv", "Time", szBuffer);

	// write out more information
	itoa(szBuffer, lpdv->bf.sMaxBand -
				  (lpdv->fMode & PF_SEPARATE_TEXT ? 1 : 0));
	WriteProfileString("unidrv", "Bands", szBuffer);
	itoa(szBuffer, lpdv->bmHdr.bmHeight);
	WriteProfileString("unidrv", "NumScansPerBand", szBuffer);
	itoa(szBuffer, lpdv->bmHdr.bmScanSegment);
	WriteProfileString("unidrv", "NumScansPerSeg", szBuffer);
	itoa(szBuffer, lpdv->bmHdr.bmFillBytes);
	WriteProfileString("unidrv", "NumFillBytesPerSeg", szBuffer);

	}
#endif
	break;
	}

    // The driver is asked to return the physical page size in device units
    // (i.e. in text resolution units) and copies it to *lpOutData.
    case GETPHYSPAGESIZE:
	((LPPOINT)lpOutData)->x = lpdv->pfPaper.ptPhys.x;
	((LPPOINT)lpOutData)->y = lpdv->pfPaper.ptPhys.y;
	break;

    // return the left and top margins in text resolution units.
    case GETPRINTINGOFFSET:
	((LPPOINT)lpOutData)->x = lpdv->pfPaper.ptMargin.x;
	((LPPOINT)lpOutData)->y = lpdv->pfPaper.ptMargin.y;
	break;

    // This escape retrieves the scaling factors for the x and y axes of a
    // printing device.
    case GETSCALINGFACTOR:
	((LPPOINT)lpOutData)->x = lpdv->Resolution.ptScaleFac.x;
	((LPPOINT)lpOutData)->y = lpdv->Resolution.ptScaleFac.y;
	break;

    case SETCOPYCOUNT:
	if (*((LPINT)lpInData) <= 0)
	    return 0;
	// remember the requested copy count.
	lpdv->sCopies = *((LPINT)lpInData);
	// make sure it doesn't exceed the limit.
	if (lpdv->sCopies > lpdv->sMaxCopies)
	    lpdv->sCopies = lpdv->sMaxCopies;
	*((LPINT)lpOutData) = lpdv->sCopies;
	return 1;

    case PASSTHROUGH:
    // Allows the application to send data directly to the printer bypassing
    // the standard printer-driver code. The first two bytes pointed to by
    // lpInData
    // contains the size of the data to be passed through followed by the
    // data itself:
	return WriteSpoolBuf(lpdv, (LPSTR)lpInData + 2, *(LPINT)lpInData);

    // This escape allows communication between the application and the
    // device.	The application tells the driver whether there is any graphics
    // or text in the page, and the bounding rectangle for all the graphics.
    // The driver tells the application whether it is to process text or
    // graphics in the next band.
    // Since text can be both RASTER fonts and hardware fonts, this escape
    // cannot be used to optimize type I printer. Both fGraphicsFlag and
    // fTextFlag are set for all the bands.
    case BANDINFO:
	// for most printers this is the case ...
	// since there is raster font capability, must enumerate everything
	if (lpOutData)
	    {
	    ((LPBI)lpOutData)->fText =
	    ((LPBI)lpOutData)->fGraphics = TRUE;
	    }

	// if no raster font capability,
	if (!(lpdv->fText & TC_RA_ABLE))
	    {
	    if (lpInData)
		if (lpctl->sBand == FULL_PAGE_BAND + 1)
		    if (((LPBI)lpInData)->fGraphics)
			{
			lpdv->fMode |= PF_ANYGRX_PAGE;
			// save graphics bounding rectangle
			lpdv->rcGraphics = ((LPBI)lpInData)->rcGraphics;
			}

	    if(lpOutData)
		{
		if (!(lpdv->fMode & PF_ENUM_GRAPHICS))
		    // process raster fonts
		    ((LPBI)lpOutData)->fGraphics = FALSE;

		// 4/28/90 If TT in Bmp, must also enum text
		// Always set TextFlag even for graphics band bug 3366
		//  if (!(lpdv->fMode & (PF_ENUM_TEXT | PF_BMPTT)))
		//  ((LPBI)lpOutData)->fText = FALSE;
		}
	    }
	break;

    case ENABLEDUPLEX:
	{
	short	sDuplex = * (LPSHORT) lpInData;

	if (lpdv->fMDGeneral & MD_DUPLEX)
	    if (sDuplex >= DMDUP_SIMPLEX && sDuplex <= DMDUP_HORIZONTAL)
		{
		lpdv->sDuplex = sDuplex;
		return TRUE;
		}

	return FALSE;
	}

    case ENUMPAPERMETRICS:
    // This escape performs one of two jobs according to the mode.
    // If lpInData points to zero then the driver returns number of paper
    // types supported. If lpInData points to one then the driver fills the array
    // of rectangle pointed to by lpOutData with the following information for
    // each paper type.
    // left = cxMargin
    // top  = cyMargin
    // right = cxPage + cxMargin
    // bottom = cyPage + cyMargin
    // The Generic Driver will parse PrinterData section of the Mini-Driver to
    // obtain a list of supported paper types and enumerate its paper metrics.
    // And looks up the TabPaperSizes to get cxPage and cyPage.
	{
	LPSTR lpHeap;
	LPDH lpdh;
	LPPAPERSIZE lpSize;
	LPMODELDATA lpModelData;
	POINT ptScale;
	short i, sCount;
	LPINT lpIndex;

	if (!(lpdh = (LPDH)LockResource(lpdv->hResTabs)))
	    return -1;

	lpModelData = (LPMODELDATA)FarGetTableInfo(lpdh, HE_MODELDATA,
						(LPDM)(LONG)lpdv->iModel);

	if (lpModelData->rgoi[MD_OI_PAPERSIZE] == -1)
	    {
	    DBMSG("UNIDRV:ENUMPAPERMETRICS: rgoi[MD_OI_PAPERSIZE] is -1!\n");
	    UnlockResource(lpdv->hResTabs);
	    return -1;
	    }
	lpIndex = (LPINT) ((LPSTR)lpdh + lpdh->loHeap
				       + lpModelData->rgoi[MD_OI_PAPERSIZE]);
	// count # of paper sizes available
	for (sCount = 0; lpIndex[sCount] != 0; sCount++)
	    ;
	if (*((LPINT)lpInData) != 0)
	    {
	    ptScale.x = lpdv->Resolution.ptTextScale.x;
	    ptScale.y = lpdv->Resolution.ptTextScale.y;
	    for ( ; *lpIndex != 0; lpIndex++)
		{
		lpSize = (LPPAPERSIZE)FarGetTableInfo(lpdh, HE_PAPERSIZE,
				      (LPDM)(LONG)((*lpIndex) - 1));
		GetPaperMetrics(lpdh, lpSize,
				(LPPOINT)&ptScale, lpOutData);
		lpOutData = lpOutData + sizeof(RECT);
		}
	    }
	UnlockResource(lpdv->hResTabs);
	return(sCount);
	}

    case GETSETPAPERBINS:
	{
	LPDH lpdh;
	LPMODELDATA lpModelData;
	short i, sCount;
	LPINT lpIndex;
	LPPAPERSOURCE lpSrc;
	LPBININFO   lpIn, lpOut;
	BOOL	    bImmediate;     // new src takes effect immediately?

	if (!(lpdh = (LPDH)LockResource(lpdv->hResTabs)))
	    return -1;

	lpModelData = (LPMODELDATA)FarGetTableInfo(lpdh, HE_MODELDATA,
						   (LPDM)(LONG)lpdv->iModel);
	lpIndex = (LPSHORT) ((LPSTR)lpdh + lpdh->loHeap +
			     lpModelData->rgoi[MD_OI_PAPERSOURCE]);

	if (lpIn = (LPBININFO)lpInData)
	    {
	    if (lpOut = (LPBININFO)lpOutData)
		// copy the id of the previous bin to "lpOut".
		lpOut->sPaperSrcID = lpdv->pfPaper.sPaperSrcID;

	    // set the current bin be that in "lpIn".
	    if (bImmediate = ((WORD)lpIn->sPaperSrcID & 0x8000))
		lpIn->sPaperSrcID = (WORD)lpIn->sPaperSrcID & 0x7FFF;
#if 0
	    // figure out the escape for selecting this paper bin.
	    for (i = 0; lpIndex[i] != 0; i++)
		{
		lpSrc = (LPPAPERSOURCE)FarGetTableInfo(lpdh, HE_PAPERSOURCE,
						 (LPDM)(LONG)(lpIndex[i] - 1));
		if (lpSrc->sPaperSourceID != lpIn->sPaperSrcID)
		    continue;
		else
		    break;
		}
#else
	    // lpIn->sPaperSrcID is the index to the list of supported
	    // paper bins. Make sure it does not go out of the range.
	    for (i = 0; lpIndex[i] != 0; i++)
		;
	    if (lpIn->sPaperSrcID < i)
		{
		i = lpIn->sPaperSrcID;
		lpSrc = (LPPAPERSOURCE)FarGetTableInfo(lpdh, HE_PAPERSOURCE,
						 (LPDM)(LONG)(lpIndex[i] - 1));
		}
#endif
	    if (lpIndex[i] == 0)
		// invalid paper source id
		goto fail_exit;
	    else
		{
		// always change immediately because we don't want to
		// bother saving another copy of this information and
		// restore later at ENDDOC or BEGINDOC.
		//if (bImmediate)
		    {
		    lpdv->pfPaper.sPaperSrcID = lpIn->sPaperSrcID;
		    lpdv->fPaperSrc = lpSrc->fGeneral;
		    lpdv->rgocdCmd[CMD_PAPERSOURCE] = lpSrc->ocdSelect;
		    if (lpdv->lpdh)
			WriteChannel(lpdv, CMD_PAPERSOURCE);
		    else
			{
			lpdv->lpdh = lpdh;
			WriteChannel(lpdv, CMD_PAPERSOURCE);
			lpdv->lpdh = NULL;
			}
		    }
		}
	    }
	else
	    {
	    // retrieve the # of bins supported and the id of the currently
	    // selected bin.

	    if (!(lpOut = (LPBININFO)lpOutData))
		goto fail_exit;
	    // count the # of items in the list. This is max # of bins supported.
	    for (sCount = 0; lpIndex[sCount] != 0; sCount++)
		;

	    lpOut->sPaperSrcID = lpdv->pfPaper.sPaperSrcID;
	    lpOut->sBins       = sCount;
	    }
	UnlockResource(lpdv->hResTabs);
	break;

fail_exit:
	UnlockResource(lpdv->hResTabs);
	return FALSE;
	}

    case ENUMPAPERBINS:
    // This escape returns the first N paper bins supported in "lpOutData"
    // where "N" is the value pointed to by "lpInData", which should not
    // exceed the max # of paper bins supported.
	{
	LPDH		lpdh;
	LPMODELDATA	lpModelData;
	LPPAPERSOURCE	lpSrc;
	LPINT		lpIndex;
	LPSHORT 	lpBinIDs;
	LPSTR		lpBinNames;
	short	i, sMax;

	if (!lpInData || !lpOutData)
	    return FALSE;

	sMax = *((LPSHORT)lpInData);
	lpBinIDs = (LPSHORT)lpOutData;
	lpBinNames = (LPSTR)lpOutData + sMax * sizeof(short);

	// get the driver resource first.
	if (!(lpdh = (LPDH)LockResource(lpdv->hResTabs)))
	    return -1;

	lpModelData = (LPMODELDATA)FarGetTableInfo(lpdh, HE_MODELDATA,
						   (LPDM)(LONG)lpdv->iModel);

	lpIndex = (LPSHORT) ((LPSTR)lpdh + lpdh->loHeap +
			     lpModelData->rgoi[MD_OI_PAPERSOURCE]);

	GetBinNames(lpdv->hUnidrv, lpdv->hMd, sMax, lpdh, lpIndex, lpBinNames);

	lpSrc = (LPPAPERSOURCE)FarGetTableInfo(lpdh, HE_PAPERSOURCE,
					       (LPDM)(LONG)0);

	// copy the list of bin id's and bin names (24 in length).
	for (i = 0; i < sMax && lpIndex[i] > 0; i++)
	    {
#if 0
	    lpSrc = (LPPAPERSOURCE)FarGetTableInfo(lpdh, HE_PAPERSOURCE,
						   (LPDM)(LONG)(lpIndex[i] - 1));
	    *lpBinIDs++ = lpSrc->sPaperSourceID;
#else
	    *lpBinIDs++ = i;

	    if (lpSrc[lpIndex[i] - 1].sPaperSourceID == DMBIN_ENVMANUAL)
		LoadString(lpdv->hUnidrv, IDS_BIN_ENVMANUAL2,
			    &lpBinNames[i * CCHBINNAME], CCHBINNAME);
#endif
	    }

	UnlockResource(lpdv->hResTabs);
	}
	break;

    case DRAWPATTERNRECT:
	// only do draw pattern rect during text band
	if ((lpdv->fMode & PF_ENUM_TEXT))
	    return DrawPatternRect(lpdv, (LPDRAWPATRECT)lpInData);
	break;	// case DRAWPATTERNRECT

    case GETEXTENDEDTEXTMETRICS:
    case GETPAIRKERNTABLE:
    case GETTRACKKERNTABLE:
	return GetExtendedStuff(lpdv, function, (LPEXTTEXTDATA)lpInData, lpOutData);

    case GETSETPRINTORIENT:
	if (lpInData)
	    {
	    char rgchDevName[CCHDEVICENAME];
	    char rgchPort[CCHDEVICENAME];
	    DEVMODE	 dm;

	    if (!GlobalGetAtomName(lpdv->aPort, (LPSTR)rgchPort,
		CCHDEVICENAME))
		return -1;

	    if (!GlobalGetAtomName(lpdv->aDeviceName, (LPSTR)rgchDevName,
		CCHDEVICENAME))
		return -1;

	    dm.dmSpecVersion = 0x30a;
	    dm.dmSize = sizeof(DEVMODE);
	    dm.dmDriverExtra = 0;
	    dm.dmFields = DM_ORIENTATION;
	    dm.dmOrientation = (*(LPSHORT)lpInData);

	    GlExtDeviceMode(NULL, lpdv->hMd, NULL, (LPSTR)rgchDevName,
		(LPSTR)rgchPort, (LPDM)&dm, NULL, DM_MODIFY | DM_UPDATE);
	    }

	return (lpdv->fMode & PF_LANDSCAPE ? DMORIENT_LANDSCAPE: DMORIENT_PORTRAIT);

    default:
	return FALSE;
    }
    return TRUE;
}

//-----------------------------------------------------------------------
// Function: GetPaperMetrics(LPDH, LPPAPERSIZE, LPPOINT, LPSTR)
//
// Action:
//	    extract the current paper size's metrics (coordinates of
//  the printable region) in the device units.
//-----------------------------------------------------------------------
VOID NEAR PASCAL GetPaperMetrics(lpdh, lpSize, lpScale, lpOutput)
LPDH	lpdh;
LPPAPERSIZE lpSize;
LPPOINT lpScale;
LPSTR lpOutput;
{
    RECT rcMetrics;

    // do NOT enumerate user-defined paper size.
    if (lpSize->sPaperSizeID == DMPAPER_USER)
	{
	rcMetrics.left =
	rcMetrics.top =
	rcMetrics.right =
	rcMetrics.bottom = 0;
	}
    else
	{
	// set the paper metrics in device units (in PORTRAIT orientation).
	rcMetrics.left = lpSize->rcMargins.left / lpScale->x;
	rcMetrics.top = lpSize->rcMargins.top / lpScale->y;
	rcMetrics.right = (lpSize->ptSize.x - lpSize->rcMargins.right) / lpScale->x;
	rcMetrics.bottom = (lpSize->ptSize.y - lpSize->rcMargins.bottom) / lpScale->y;
	}
    Copy(lpOutput, (LPSTR)&rcMetrics, sizeof(RECT));
}


//-----------------------------------------------------------------------
// Function: IsMemLow(lpdv)
//
// Action:
//	    Return TRUE is printer VM is getting low.
//	    Always return FALSE for dotmatrix printer
//-----------------------------------------------------------------------

BOOL NEAR PASCAL IsMemLow(lpdv)
LPDV	lpdv;
{
    LPDLCTL lpdlctl = &lpdv->dlctl;

    // No memory tracking for serial printers
    if (lpdv->fMDGeneral & MD_SERIAL)
	return FALSE;

#if 0
    if (!lpdlctl->dwPhysMem)
	// no memory limit.
	//return TRUE;
	return FALSE;
#endif

    if (lpdv->fErrMode & (ERR_OUT_OF_MEM | ERR_OVER_FONT_USE))
	return TRUE;

    if ((lpdv->lpdh)->fTechnology & GPC_TECH_PCL4)
	//if ((lpdlctl->dwPhysMem * lpdlctl->sMemRatio) /100 < lpdlctl->dwFontMem)
	if (lpdlctl->dwPhysMem - lpdlctl->dwFontMem < lpdlctl->dwMinMem)
	    return TRUE;

    if (lpdv->dlctl.sNumAlreadyDown >= lpdv->dlctl.sMaxDownFonts)
	return TRUE;

    return FALSE;
}

//-----------------------*EnoughMemForOnePage*----------------------------------
//  Action: return TRUE if the printer has enough memory for soft fonts used
//	on last page and the graphics data on last page.
//
//------------------------------------------------------------------------------

BOOL NEAR PASCAL EnoughMemForOnePage(lpdv)
LPDV	lpdv;
{
    DWORD   dwMemTotal = 0;
    LPSFDL  lpsfdl;
    short   sLastPage = lpdv->ctl.iPage;
    short   i;
    HANDLE  hList;

    // sum up memory needed by both soft fonts and TT fonts.
    lpsfdl = (LPSFDL)lpdv->dlctl.lpDownFontList;
    for (i = lpdv->dlctl.sNumDownFonts - 1; i >= 0; i--)
	if (lpsfdl[i].iPage == sLastPage)
	    dwMemTotal += lpsfdl[i].dwMem;
	else
	    // this is an LRU list (w.r.t. iPage) with the item at index 0.
	    break;

    // need to sum up memory needed by graphics
    dwMemTotal += (lpdv->fMDGeneral & MD_FONT_MEMCFG ? 0 : lpdv->dlctl.dwGrxMem);

    //return (dwMemTotal < (lpdv->dlctl.dwPhysMem * lpdv->dlctl.sMemRatio) / 100);
    //return (dwMemTotal < lpdv->dlctl.dwPhysMem - lpdv->dlctl.dwMinMem);
    return (dwMemTotal < lpdv->dlctl.dwPhysMem);
}

//-----------------------*EnoughMemForNonTT*----------------------------------
//  Action: return TRUE if the printer has enough memory for soft fonts and
//	graphics data on the last page.
//
//------------------------------------------------------------------------------

BOOL NEAR PASCAL EnoughMemForNonTT(lpdv)
LPDV	lpdv;
{
    DWORD   dwMemTotal = 0;
    LPSFDL  lpsfdl;
    short   sLastPage = lpdv->ctl.iPage;
    short   sTTlimit = lpdv->nFonts;
    short   i;
    HANDLE  hList;

    // sum up memory needed by regular soft fonts only.
    lpsfdl = (LPSFDL)lpdv->dlctl.lpDownFontList;
    for (i = lpdv->dlctl.sNumDownFonts - 1; i >= 0; i--)
	if (lpsfdl[i].iPage == sLastPage)
	    {
	    // bypass TT font entries.
	    if (!lpsfdl[i].hTTFi)
		dwMemTotal += lpsfdl[i].dwMem;
	    }
	else
	    break;

    // need to sum up memory needed by a full page of graphics
    dwMemTotal += (lpdv->fMDGeneral & MD_FONT_MEMCFG ? 0 :
		   (lpdv->pfPaper.ptRes.x * lpdv->pfPaper.ptRes.y) >> 3);

    //return (dwMemTotal < (lpdv->dlctl.dwPhysMem * lpdv->dlctl.sMemRatio) / 100);
    //return (dwMemTotal < lpdv->dlctl.dwPhysMem - lpdv->dlctl.dwMinMem);
    return (dwMemTotal < lpdv->dlctl.dwPhysMem);
}

//-----------------------------*GetNumDevFontsUsed*-----------------------------
// Action: return the # of device fonts and soft fonts used on the last page.
//
//-----------------------------------------------------------------------------

short NEAR PASCAL GetNumDevFontsUsed(lpdv)
LPDV	lpdv;
{
    LPINT   lpFontIDs;
    short   i;
    short   count = 0;
    short   sTTlimit = lpdv->nFonts;

    lpFontIDs = (LPINT)lpdv->fc.lpEntry;
    for (i = lpdv->fc.iUsed - 1; i >= 0; i--)
	if (lpFontIDs[i] <= sTTlimit)
	    count++;
    return count;
}
#if 0
//---------------------------*EnoughMemForFullPageGrx*-------------------------------------
// Action: return TRUE if there is enough memory left on the printer for
//  one full-page of graphics, in the current text resolution (i.e. scale
//  factors are both zero).
//
//------------------------------------------------------------------------------

BOOL NEAR PASCAL EnoughMemForFullPageGrx(lpdv)
LPDV	lpdv;
{
    if (lpdv->fErrMode & ERR_OUT_OF_MEM)
	return FALSE;

    if (lpdv->fMDGeneral & MD_FONT_MEMCFG)
	// graphics data doesn't occupy printer memory
	return TRUE;
#if 0
    if ((lpdv->dlctl.dwPhysMem * lpdv->dlctl.sMemRatio) / 100 <
	    lpdv->dlctl.dwFontMem +
	    (lpdv->pfPaper.ptRes.x * lpdv->pfPaper.ptRes.y) >> 3)
#else
    if (lpdv->dlctl.dwPhysMem < lpdv->dlctl.dwFontMem +
			(lpdv->pfPaper.ptRes.x * lpdv->pfPaper.ptRes.y) >> 3)
#endif
	return FALSE;

    return TRUE;
}
#endif

short NEAR PASCAL GetExtendedStuff(lpdv, function, lpext, lpOutData)
LPDV	lpdv;
short	function;
LPEXTTEXTDATA	 lpext;
LPSTR	lpOutData;
{
    LPFONTINFO	lpFont = lpext->lpFont;
    LPPFMEXTENSION  lppfme;	       // pointer to PFMEXTENSION struct

    if (lpFont->dfType & TYPE_TRUETYPE)
	return 0;

    lppfme = (LPPFMEXTENSION)((LPSTR)lpFont + sizeof(PFMHEADER) +
	      (lpFont->dfPixWidth ? 0 :
	       (lpFont->dfLastChar - lpFont->dfFirstChar + 2) * sizeof(short)));

    switch(function)
    {
    case GETEXTENDEDTEXTMETRICS:
	if (lppfme->dfExtMetricsOffset)
	    {
	    if (*(lpext->lpInData) < sizeof(EXTTEXTMETRIC))
		return 0;
	    Copy(lpOutData, (LPSTR)lpFont + lppfme->dfExtMetricsOffset,
		 sizeof(EXTTEXTMETRIC));
	    return sizeof(EXTTEXTMETRIC);
	    }
	break;

    case GETPAIRKERNTABLE:
	if (lppfme->dfPairKernTable)
	    {
	    WORD    nNumKernPairs;

	    nNumKernPairs = ((LPEXTTEXTMETRIC)((LPSTR)lpFont +
			     lppfme->dfExtMetricsOffset))->emKernPairs;
	    Copy(lpOutData, (LPSTR)lpFont + lppfme->dfPairKernTable,
		 sizeof(KERNPAIR) * nNumKernPairs);

	    return nNumKernPairs;
	    }
	break;

    case GETTRACKKERNTABLE:
	if (lppfme->dfTrackKernTable)
	    {
	    WORD    nNumKernTracks;

	    nNumKernTracks = ((LPEXTTEXTMETRIC)((LPSTR)lpFont +
			      lppfme->dfExtMetricsOffset))->emKernTracks;
	    Copy(lpOutData, (LPSTR)lpFont + lppfme->dfTrackKernTable,
		 sizeof(KERNTRACK) * nNumKernTracks);

	    return nNumKernTracks;
	    }
	break;
    }
    return 0;
}


#if 0

ENUMPAPERBINS	    (31)
SETDIBSCALING	    (32)
EPSPRINTING	    (33)
Not implemented.

GETSETPAPERMETRICS	(35)
This escape sets a new papermetric and returns the old paper metric
so that the application can restore the paper metric to the original
state after printing a page.
lpInData points to a rectangle defining NewPaperMetric.
lpOutData points to a rectangle to be filled with OrigPaperMetrics.
The paper metrics format is similar to that defined in ENUMPAPERMETRICS.
Generic Library will store NewPaperMetric in lpdv->rcClipRgn.
If NewPaperMetric falls outside of the printable area an error code (-1) is returned.
Otherwise success (1) is returned.

POSTSCRIPT_DATA     (37)
POSTSCRIPT_IGNORE   (38)
	    Not implemented

GETEXTENDEDTEXTMETRICS	(256)
This escape returns the ExtendedTextMetrics structure describing the
currently selected font.

GETEXTENTTABLE		(257)
This escape returns the width of individual characters from a group of
consecutive characters in the selected font's character set.  lpInData
points to two bytes specifying the first and last byte.

    SETCOLORTABLE   (4)
    GETCOLORTABLE   (5)
    FLUSHOUTPUT     (6)
    MFCOMMENT	(15)
    not implemented.  It is an escape that is never seen by the driver.
    GETPENWIDTH (16)
    not implemented.

    SELECTPAPERSOURCE	(18)
    not implemented. This escape has been superceded by GETSETPAPERBINS.

    case GETTECHNOLOGY		      20
This escape retrieves the general technology type for a printer.
It is not implemented for Type I printers.

SETLINECAP  (21)
SETLINEJOIN (22)
SETMITERLIMIT	(23)
Not implemented in Phase I.


GETVECTORPENSIZE    (26)
GETVECTORBRUSHSIZE  (27)
Not implemented for type I printers.  Will implement for Type III+ printers.

GETSETPAPERBINS     (29)
Not implemented for type I printers.  Will implement for Type II+ printers.

EXTTEXTOUT		    (512)
ENABLERELATIVEWIDTHS	    (768)
ENABLEPAIRKERNING	    (769)
SETKERNTRACK		    (770)
SETALLJUSTVALUES	    (771)
SETCHARSET		    (772)
STRETCHBLT		    (2048)
BEGIN_PATH		     (4096)
CLIP_TO_PATH		     (4097)
END_PATH		     (4098)
EXT_DEVICE_CAPS 	     (4099)
RESTORE_CTM		     (4100)
SAVE_CTM		     (4101)
SET_ARC_DIRECTION	     (4102)
SET_BACKGROUND_COLOR	     (4103)
SET_POLY_MODE		     (4104)
SET_SCREEN_ANGLE	     (4105)
SET_SPREAD		     (4106)
TRANSFORM_CTM		     (4107)
SET_CLIP_BOX		     (4108)
SET_BOUNDS		     (4109)
Not implemented.  Will review for Type III+ printers.

#endif

// define the default order to send printer initialization commands in case
// there is no PAGECONTROL structure for the model.
short gDefInitCmdOrder[6] = {
    PC_ORD_PAPER_SOURCE,
    PC_ORD_PAPER_DEST,
    PC_ORD_PAPER_SIZE,
    PC_ORD_RESOLUTION,
    PC_ORD_TEXTQUALITY,
    0};

//---------------------------*ControlNextBand*-------------------------------------
// Action: Handles NEXTBAND escape
//
// History: Created LinS
//------------------------------------------------------------------------------

short NEAR PASCAL ControlNextBand(lpdv, lpInData, lpOutData)
LPDV	lpdv;
LPPOINT lpInData;
LPRECT	lpOutData;
{
    register LPCTL lpctl;
    LPDH    lpdh;
    LPSHORT lpID;
    short   sXScaleFac, sYScaleFac;
    BOOL    bRotate90;		// TRUE if the landscape coordinate
				// system is that of portrait rotated
				// 90 degrees counter-clockwise.
    short   yEnd;		// Y movement to reach the end of page
    short   iBand, maxBand;

    lpctl = &lpdv->ctl;

    if (!lpctl->hJob)
	{
	SetRectEmpty(lpOutData);
	return FALSE;
	}

    maxBand = lpdv->bf.sMaxBand;
    sXScaleFac = lpdv->Resolution.ptScaleFac.x;
    sYScaleFac = lpdv->Resolution.ptScaleFac.y;

    // enumerate bands from maximum X end?
    bRotate90 = !(lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE) &&
		(lpdv->fMDGeneral & MD_LANDSCAPE_RT90);

    // Handle draft mode in GetBandFormat

RePlay_Page:
    // first band
    if (!(iBand = lpctl->sBand++))
	{
	lpctl->sLineSpacing = 0;
	// don't reset "oSpool": some apps (ex. AmiPro) may send stuff
	// (ex. setting paper bin) before the first NEXTBAND call of
	// each page. (10/08/91 ZhanW)
	//lpdv->oSpool = 0;

	// set 1st GRAPHICS band's offset relative to printable origin.
	if (bRotate90)
	    // enuerate bands from max X (i.e. the part printed first)
	    lpctl->ptOffset.x = (lpdv->pfPaper.ptRes.x >> sXScaleFac) -
				  lpdv->bmHdr.bmWidth;
	else
	    lpctl->ptOffset.x =  0;

	lpctl->ptOffset.y = 0;

	// set internal CAP. NOTE: at any time, the internal CAP should
	// be kept identical to the true printer's CAP.
	lpctl->ptCursor.x = lpctl->ptCursor.y = 0;

	//  clear boolean flags indicating we are in graphics mode
	//  and therefore must exit before making Cursor Movements.
	lpctl->exitBeforeXmov = lpctl->exitBeforeYmov = FALSE;

	// initialize the bitmap buffer to all-white.
	InitBitmap((LPBITMAP)((LPSTR)lpdv + lpdv->oBruteHdr));

	lpdv->dlctl.dwGrxMem  = 0;
	lpdv->fc.iUsed = 0;

	// first page, send escapes to begin the document
	if (!lpctl->iPage++ || lpdv->fMode & PF_RESETDC || IsMemLow(lpdv))
	    {
	    short    cmd;

	    // The resource tables is locked at STARTDOC/RESETDC, and
	    // unlocked at ENDDOC/ABORTDOC.
	    lpdh = lpdv->lpdh;
	    if (lpdv->orgwStartDocCmdOrder == NOT_USED)
		// There is no PAGECONTROL. Use the default order.
		lpID = (LPSHORT)gDefInitCmdOrder;
	    else
		lpID = (LPSHORT)((LPSTR)lpdh + lpdh->loHeap + lpdv->orgwStartDocCmdOrder);

	    for ( ; *lpID != 0; lpID++)
		{
		cmd = -1;
		switch (*lpID)
		{
		case PC_ORD_BEGINDOC:
		    // In case of a ResetDC, do not clear downloaded
		    // fonts since they belong to the same document
		    // and the softfonts are likely to be used again.
		    if (lpctl->iPage == 1 || IsMemLow(lpdv))
			{
			cmd = CMD_PC_BEGIN_DOC;

			// reset VM used to 0
	    //		lpdv->fErrMode &= ~ERR_OUT_OF_MEM;
			lpdv->fErrMode = 0;
			lpdv->dlctl.dwFontMem = 0;

			// invalidate all previously downloaded fonts,
			DL_EraseDLFontList((LPDLCTL)&lpdv->dlctl);

			// no currently selected font
			lpdv->ctl.sFont = -1;
			}
		    else
			lpdv->fMode &= ~PF_RESETDC;
		    break;

		case PC_ORD_ORIENTATION:
		    if (lpdv->fMode & PF_LANDSCAPE)
			cmd = CMD_PC_LANDSCAPE;
		    else
			cmd = CMD_PC_PORTRAIT;
		    break;

		case PC_ORD_MULT_COPIES:
		    if (lpdv->sCopies > 1)
			WriteChannel(lpdv, CMD_PC_MULT_COPIES, lpdv->sCopies);
		    break;

		case PC_ORD_DUPLEX:
		    if (lpdv->sDuplex != DMDUP_SIMPLEX)
			cmd = CMD_PC_DUPLEX_ON;
		    break;

		case PC_ORD_DUPLEX_TYPE:
		    if (lpdv->sDuplex == DMDUP_VERTICAL)
			cmd = CMD_PC_DUPLEX_VERT;
		    else if (lpdv->sDuplex == DMDUP_HORIZONTAL)
			cmd = CMD_PC_DUPLEX_HORZ;
		    break;

		case PC_ORD_TEXTQUALITY:
		    cmd = CMD_TEXTQUALITY;
		    break;

		case PC_ORD_PAPER_SOURCE:
		    cmd = CMD_PAPERSOURCE;
		    break;

		case PC_ORD_PAPER_SIZE:
		    cmd = CMD_PAPERSIZE;
		    break;

		case PC_ORD_PAPER_QUALITY:
		    cmd = CMD_PAPERQUALITY;
		    break;

		case PC_ORD_RESOLUTION:
		    cmd = CMD_RES_SELECTRES;
		    break;

		case PC_ORD_SETCOLORMODE:
		    // color mode
		    if (lpdv->bmHdr.bmPlanes != lpdv->bmHdr.bmBitsPixel)
			cmd = CMD_DC_GC_SETCOLORMODE;
		    break;

		case PC_ORD_BEGINPAGE:
		    // wait after the loop. This is temporary. Strictly
		    // speak; any id listed after PC_ORD_BEGINPAGE must
		    // be sent at the beginning of EACH page, such as
		    // reset orientation on some printers. This becomes
		    // mandatory when ResetDC is put in.
		    break;
		}
		if (cmd >= 0)
		    WriteChannel(lpdv, cmd);
		}
	    }  // end "if (!lpctl->iPage++) ..."

	if (lpdv->fPaperSrc & PSRC_MAN_PROMPT)
	    WriteDialogBuf(lpdv, IDS_MSG_PROMPT);

	WriteChannel(lpdv, CMD_PC_BEGIN_PAGE);
	}   // end "if (!iBand) ... "

	// cannot skip white band if there is no Y-move command.
	if ((lpdv->fMode & PF_ANYGRX_BAND) ||
	    (iBand > (lpdv->fMode & PF_SEPARATE_TEXT ? 1 : 0)
	     && (lpdv->fMode & PF_NO_Y_MOVE_CMD)) )
	    {
	    Dump(lpdv);
	    if (iBand != maxBand)
		InitBitmap((LPBITMAP)((LPSTR)lpdv + lpdv->oBruteHdr));
	    }

	// advance offsets if this is not the text-only band.
	if (iBand > (lpdv->fMode & PF_SEPARATE_TEXT ? 1 : 0 ))
	    // MD_LANDSCAPE_GRX_ABLE bit has been set in case of Portrait.
	    if (lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE)
		lpctl->ptOffset.y += lpdv->bmHdr.bmHeight;
	    else
		if (bRotate90)
		    // moving towards lower-X direction.
		    lpctl->ptOffset.x -= lpdv->bmHdr.bmWidth;
		else
		    lpctl->ptOffset.x += lpdv->bmHdr.bmWidth;

	// output text before the next offset
	if (lpdv->fMode & PF_ANYTEXT_BAND)
	    chLineOut(lpdv, lpdv->ctl.ptOffset.y << sYScaleFac);

	// check if we need to enumerate a separate text band.
	if (iBand == 0 && (lpdv->fMode & PF_SEPARATE_TEXT) )
	    {
	    lpdv->fMode &= ~PF_ANYGRX_PAGE;

	    lpInData->x = 0;
	    lpInData->y = 0;
	    SetRect(lpOutData,
		     0, 0,
		     lpdv->pfPaper.ptRes.x, lpdv->pfPaper.ptRes.y);

	    // clear or set appopraite flags.
	    lpdv->fMode &= ~(PF_ANYGRX_BAND | PF_ANYTEXT_BAND);
	    lpdv->fMode = (lpdv->fMode & ~PF_ENUM_GRAPHICS) | PF_ENUM_TEXT;

	    return lpctl->status;
	    }

	// 2nd band: check if there is any graphics on the page at all in
	//     case the first band is a text-only band.
	if (iBand == 1 && (lpdv->fMode & PF_SEPARATE_TEXT))
	    {
	    if (!(lpdv->fMode & PF_ANYGRX_PAGE))
		{
		// go to the next page directly.
		lpctl->sBand = maxBand;
		iBand = lpctl->sBand++;

		// clear the TOS queue.
		if (lpdv->fMDGeneral & MD_SERIAL)
		    chLineOut(lpdv, lpdv->pfPaper.ptRes.y);
		}
	    }

    if (iBand == maxBand)
	{
	// no more bands
	SetRectEmpty(lpOutData);

	lpctl->sBand = 0;

	// move to next page
	// restore to full band
	if (lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE)
	    {
	    lpdv->bmHdr.bmHeight = lpdv->bf.sBandHeight;
	    yEnd = lpdv->pfPaper.ptRes.y;
	    }
	else
	    {
	    lpdv->bmHdr.bmWidth = lpdv->bf.sBandWidth;
	    if (bRotate90)
		yEnd = 0;
	    else
		yEnd = lpdv->pfPaper.ptRes.x;
	    }

	// use Form Feed 6/1/90
	if (lpdv->fPaperSrc & PSRC_EJECTFF)
	    {
	    WriteChannel(lpdv, CMD_CM_FF);
	    // CAP is less then cursor origin
	    if (lpdv->ctl.ptCursor.y < 0)
		WriteChannel(lpdv, CMD_CM_FF);
	    }
	else
	    {
	    // 'yEnd' is in text resolution units.
	    if (lpdv->rgocdCmd[CMD_PC_LANDSCAPE] == NOOCD)
		// still in portrait coordinate system
		YMoveto(lpdv, yEnd, 0);
	    else
		XMoveto(lpdv, yEnd, 0);
	    }
	WriteChannel(lpdv, CMD_PC_ENDPAGE);

	FlushSpoolBuf(lpdv);

	if (lpdv->dlctl.sNumAlreadyDown > lpdv->dlctl.sMaxDownFonts)
	    lpdv->fErrMode |= ERR_OVER_JOB_LIMIT;

	if (lpdv->fErrMode)
	    {
	    BOOL    fDelete = FALSE;

	    // determine if this is a recoverable error
	    SetPageErrs(lpdv);

	    if (lpdv->fErrMode & ERR_RECOVERABLE)
		// Page deleted, no need to log error
		fDelete = DeleteSpoolPage(lpctl->hJob);

	    if (!fDelete)
		LogPageErrs(lpdv);

	    if (!fDelete)
		EndSpoolPage(lpctl->hJob);

	    StartSpoolPage(lpctl->hJob);

	    // force printer to be reset --> clear out memory and fonts
	    lpdv->fErrMode |= ERR_OUT_OF_MEM;

	    if (lpdv->fErrMode & ERR_RECOVERABLE)
		{
		lpdv->ctl.iPage--;
		goto RePlay_Page;
		}
	    }
	else
	    {
	    EndSpoolPage(lpctl->hJob);
	    StartSpoolPage(lpctl->hJob);
	    }

	if (lpdv->ctl.bTTBitmapForced)
	    {
	    // this is the replay of the last failed page.
	    lpdv->fMode &= ~PF_BMPTT;
	    lpdv->ctl.bTTBitmapForced = FALSE;
	    }
	}
    else	// iBand != maxBand
	{
	// This band may be the first graphics or mixed graphics/text band.
	// If there is a separate text band (band #0), it has been
	// handled by the other code.

	((LPPOINT)lpInData)->x = sXScaleFac;
	((LPPOINT)lpInData)->y = sYScaleFac;

	// set up partial band (the last band)
	if (iBand == maxBand - 1)
	    if (lpdv->fMDGeneral & MD_LANDSCAPE_GRX_ABLE)
		lpdv->bmHdr.bmHeight =
		    (lpdv->pfPaper.ptRes.y >> sYScaleFac)
					 - lpctl->ptOffset.y;
	    else
		{
		if (bRotate90)
		    {
		    if (lpctl->ptOffset.x < 0)	  // partial band
			{
			lpdv->bmHdr.bmWidth += lpctl->ptOffset.x;
			lpctl->ptOffset.x = 0;
			}
		    }
		else
		    lpdv->bmHdr.bmWidth =
			(lpdv->pfPaper.ptRes.x >> sXScaleFac)
					  - lpctl->ptOffset.x;
		}

	// set banding rectangle
	SetRect(lpOutData,
		lpctl->ptOffset.x << sXScaleFac,
		lpctl->ptOffset.y << sYScaleFac,
		(lpctl->ptOffset.x + lpdv->bmHdr.bmWidth) << sXScaleFac,
		(lpctl->ptOffset.y + lpdv->bmHdr.bmHeight) << sYScaleFac);

	//12/23/92 LinS, Intersect with printable region, the bitmap
	//dimension may have been fluffed up to accommodate dump

	if (lpOutData->bottom > lpdv->pfPaper.ptRes.y)
	    lpOutData->bottom = lpdv->pfPaper.ptRes.y;

	if (lpdv->fMode & PF_SEPARATE_TEXT)
	    // a text band has been enumerated seperately.
	    lpdv->fMode = (lpdv->fMode & ~PF_ENUM_TEXT) | PF_ENUM_GRAPHICS;
	else
	    // enumerate both text and graphics together
	    lpdv->fMode |= (PF_ENUM_GRAPHICS | PF_ENUM_TEXT);
	}

exit_nextband:
    //lpdv->fMode &= ~(PF_ANYGRX_BAND | PF_ANYTEXT_BAND);
    // Don't clear PF_ANYTEXT_BAND flag because some lookahead serial
    // printers (such as DeskJet) may need a separate text band
    // although the strings are printed in the corresponding graphics
    // bands. This flag will be cleared when the priority queue
    // becomes empty.
    lpdv->fMode &= ~PF_ANYGRX_BAND;

    FlushSpoolBuf(lpdv);

#ifdef RESETPAGE
    if (lpdv->fMode & PF_RESETPAGE)
	// Assume out of memory
	lpdv->fErrMode |= ERR_OUT_OF_MEM;
#endif

    return lpdv->ctl.status;
}

//---------------------------*DrawPatternRect*-------------------------------------
// Handles DrawPatternRect escape
//
// History: Created
//	    LinS	Modified to clip to page
//------------------------------------------------------------------------------

short NEAR PASCAL DrawPatternRect(lpdv, lpPatRect)
LPDV	lpdv;
LPDRAWPATRECT	lpPatRect;
{
    WORD    wPattern, wStyle;
    RECT    rcClip, rcTmp;

    // NOTE: this escape is HP-specific!!!

    if ((wStyle = lpPatRect->wStyle) < 0 || wStyle > 2)
	// UNIDRV doesn't support HP-defined pattern fill because
	// it calls the display driver which produces different
	// patterns from the HP-defined patterns. So they cannot
	// be mixed together.
	//
	return FALSE;

    // check if this device supports area fill.
    if (!(lpdv->fMode & PF_RECT_FILL))
#if 0
	{
	// simulate it using BitBlt().
	GlBitBlt(lpdv,
		 lpPatRect->ptPosition.x >> lpdv->Resolution.ptScaleFac.x,
		 lpPatRect->ptPosition.y >> lpdv->Resolution.ptScaleFac.y,
		 NULL, 0, 0,
		 lpPatRect->ptSize.x >> lpdv->Resolution.ptScaleFac.x,
		 lpPatRect->ptSize.y >> lpdv->Resolution.ptScaleFac.y,
		 BLACKNESS, NULL, NULL);
	return TRUE;
	}
#else
     return FALSE;
#endif

    // clip to printable region
    SetRect(&rcTmp, 0, 0, lpdv->pfPaper.ptRes.x, lpdv->pfPaper.ptRes.y);
    SetRect(&rcClip, lpPatRect->ptPosition.x, lpPatRect->ptPosition.y,
	     lpPatRect->ptPosition.x + lpPatRect->ptSize.x,
	     lpPatRect->ptPosition.y + lpPatRect->ptSize.y);

    IntersectRect(&rcClip, &rcClip, &rcTmp);

    if (!IsRectEmpty(&rcClip))
	{
	//  Move to the start position, XMoveTo takes master units
	// Assume TextUnit is same as master unit at this point
	XMoveto(lpdv, rcClip.left, 0);
	YMoveto(lpdv, rcClip.top, 0);

	//  Set size of rule (rectangle area).
	// Assume TextUnit is same as master unit at this point
	WriteChannel(lpdv, CMD_RF_X_SIZE, rcClip.right - rcClip.left);
	WriteChannel(lpdv, CMD_RF_Y_SIZE, rcClip.bottom - rcClip.top);


	//
	// range-check the pattern based upon the kind of rule.
	//
	switch (wStyle = lpPatRect->wStyle)
	    {
	    case 0:
		// black fill, which is max gray fill.
		WriteChannel(lpdv, CMD_RF_GRAY_FILL, lpdv->wMaxGray);
		break;

	    case 1:
		// White (erase) fill
		if (lpdv->fRectFillGeneral & RF_WHITE_ABLE)
		    WriteChannel(lpdv, CMD_RF_WHITE_FILL);
		else if (lpdv->fRectFillGeneral & RF_MIN_IS_WHITE)
		    WriteChannel(lpdv, CMD_RF_GRAY_FILL, lpdv->wMinGray);
		else
		    return FALSE;
		break;

	    case 2:
		// Shaded gray fill. Check for the gray range.
		wPattern = min(lpdv->wMaxGray,
			       max(lpdv->wMinGray, lpPatRect->wPattern));
		WriteChannel(lpdv, CMD_RF_GRAY_FILL, wPattern);
		break;
	    }

	// update internal coordinates, if necessary.
	//
	if (lpdv->fRectFillGeneral & RF_CUR_X_END)
	    XMoveto(lpdv,
		    lpPatRect->ptSize.x >> lpdv->Resolution.ptScaleFac.x,
		    XM_GRAPHICS | XM_UPDATE | XM_RELATIVE);

	if (lpdv->fRectFillGeneral & RF_CUR_Y_END)
	    YMoveto(lpdv,
		    lpPatRect->ptSize.y >> lpdv->Resolution.ptScaleFac.y,
		    YM_GRAPHICS | YM_UPDATE | YM_RELATIVE);
	}

    return TRUE;
}

//---------------------------*LogPageErrs*-------------------------------------
// Action: log error in lpdv for later reporting.
//	   Use hXPQ to log errors
//
// Input : lpdv->fErrMode can have the following bits set:
//	   ERR_RECOVERABLE     ==> by resetting the printer or by printing
//				   TT in bitmap this page can be printed.
//	   ERR_BMPTT	       ==> A second attempt was made to print this
//				   page by putting TT in bitmap, but still failed.
//	   ERR_OVER_FONT       ==> Too many fonts are used on this page.
//	   ERR_OVER_MEM        ==> Not enough printer memory
//
// Created: LinS	6/19/91
//----------------------------------------------------------------------------
VOID PASCAL LogPageErrs(lpdv)
LPDV	lpdv;
{
    LPHEAP	lpHeap;
    LPPAGEERR	lpPageErr;
    short	offset;

    lpHeap = (LPHEAP)&lpdv->hpTextOut;

    if (!lpHeap->hHeap)
	if (!HeapInit(lpHeap, CCHPQHEAP))
	    return;

    offset = HeapAlloc(lpHeap, sizeof(PAGEERR));
    lpPageErr = (LPPAGEERR) (GlobalLock(lpHeap->hHeap) + offset);

    lpPageErr->iPage = lpdv->ctl.iPage;
    lpPageErr->fErrMode =  lpdv->fErrMode;
    GlobalUnlock(lpHeap->hHeap);
}

//---------------------------*ReportPageErrs*-------------------------------------
// Action: Report error during the print job.
//	   Use hXPQ to log errors
//
// Input : lpdv->fErrMode can have the following bits set:
//	   ERR_RECOVERABLE     ==> by resetting the printer or by printing
//				   TT in bitmap this page can be printed.
//	   ERR_BMPTT	       ==> A second attempt was made to print this
//				   page by putting TT in bitmap, but still failed.
//	   ERR_OVER_FONT       ==> Too many fonts are used on this page.
//	   ERR_OVER_MEM        ==> Not enough printer memory
//
// Created: LinS	6/19/91
//----------------------------------------------------------------------------
VOID NEAR PASCAL ReportPageErrs(lpdv)
LPDV	lpdv;
{
    char szBuf[128];
    char szBuf2[128];
    LPPAGEERR	lpPageErr;
    short   id;

    // no error to report
    if ((lpdv->fMDGeneral & MD_SERIAL) || !lpdv->hpTextOut.hHeap)
	return;
#if 1
    DialogBoxParam(lpdv->hUnidrv, (LPSTR)(LONG)DLG_PAGE_ERROR, 0, (FARPROC)PageErrDlgProc, (DWORD)lpdv);
#else

    lpPageErr = (LPPAGEERR) GlobalLock(lpdv->hpTextOut.hHeap);
    if (lpPageErr->fErrMode & ERR_OVER_FONT_USE)
	id = IDS_MSG_WRN_OVER_FONT;
    else
	id = IDS_MSG_WRN_OUT_OF_MEM;
    LoadString(lpdv->hUnidrv, id, (LPSTR)szBuf, sizeof(szBuf));
    WriteMsgStr(szBuf2, szBuf, lpPageErr->iPage);
    MessageBox(NULL, (LPSTR)szBuf2, (LPSTR)"unidrv", MB_OK);
#endif
}


//---------------------------*SetPageErrs*-------------------------------------
// Input:  lpdv->fErrMode can have the following bits set:
//
// Output: lpdv->fErrMode can have the following bits set:
//	   ERR_RECOVERABLE     ==> by resetting the printer or by printing
//				   TT in bitmap this page can be printed.
//	   ERR_BMPTT	       ==> A second attempt was made to print this
//				   page by putting TT in bitmap, but still failed.
//	   ERR_OVER_FONT       ==> Too many fonts are used on this page.
//	   ERR_OVER_MEM        ==> Not enough printer memory
//
// Created: LinS	6/19/91
//----------------------------------------------------------------------------

VOID PASCAL SetPageErrs(lpdv)
LPDV	lpdv;
{
    if (lpdv->ctl.bTTBitmapForced)
	{
	// this is the replay of the last failed page.
	lpdv->fErrMode = ERR_BMPTT;
	return;
	}

    // duplex on and on even page number
    if (lpdv->sDuplex != DMDUP_SIMPLEX && !(lpdv->ctl.iPage & 0x1))
	lpdv->fErrMode |= ERR_DUP;

    if (lpdv->fErrMode & ERR_OVER_FONT_USE)
	{
	// Try printing TT in bitmap, this will be attempted only at 300 dpi.
	// Also check that the number of device fonts (incl. soft fonts)
	// must not exceed the limit and the memory required by
	// downloading those soft fonts and printing existing
	// graphics data should not exceed the available memory.
	if  (
	    lpdv->Resolution.ptScaleFac.x == 0 &&
	    lpdv->Resolution.ptScaleFac.y == 0 &&
	    GetNumDevFontsUsed(lpdv) <= lpdv->fc.sPrinterMax &&
	    EnoughMemForNonTT(lpdv)
	    )
	    {
	    lpdv->ctl.bTTBitmapForced = TRUE;
	    lpdv->fMode |= PF_BMPTT;
	    lpdv->fErrMode |= ERR_RECOVERABLE;
	    }
	return;
	}

    if (lpdv->fErrMode & ERR_OVER_JOB_LIMIT)
	lpdv->fErrMode |= ERR_RECOVERABLE;

    if (lpdv->fErrMode & ERR_OUT_OF_MEM)
	if (EnoughMemForOnePage(lpdv))
	    lpdv->fErrMode |= ERR_RECOVERABLE;
}
