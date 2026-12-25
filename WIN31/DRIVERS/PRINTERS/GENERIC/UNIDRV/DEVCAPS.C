//------------------------------------------------------------------------------
//  File Name:	DevCaps.c
//
//  This file contains 2 entry points:
//	GlDeviceCapabilities()	  exported to Mini Drivers @91
//	GlQueryDeviceNames()	  exported to mini drivers @???
//
//  It reads the tables from the MiniDriver to get the information about
//  the device.  The current device mode is retrieved from the corresponding
//  port, if approriate, or from "win.ini".  This function is called
//  directly by the application.
//
// In addition, this segment makes references to:
//	Copy(LPSTR, LPSTR, WORD);
//	FreeResource(HANDLE);
//	GetDeviceMode(LPDM, LPSTR, LPSTR, LPSTR, HANDLE, HANDLE);
//	GetModuleHandle(LPSTR);
//	GetResHandle(LPSTR, HANDLE, HANDLE);
//	LoadResource(HANDLE, HANDLE);
//	LockResource(HANDLE);
//	LoadString(HANDLE, unsigned, LPSTR, int);
//	UnlockResource(HANDLE);
//
//  Create:	05/21/90
// Modify:
//	    09/06/90 upgrade to the new spec.
//	    10/11/90 add GlQueryDeviceNames().
//		     add DC_RESOLUTIONS and DC_FIELDDEPENDENCIES capabilities.
//------------------------------------------------------------------------------

#include "generic.h"

char szUnidrv[] =	    "unidrv.dll";
char szDMColor[] =	    "dmcolor.dll";

VOID NEAR PASCAL GetPaperDimensions(LPDH, LPDM, LPPAPERSIZE, LPSTR);

//------------------------------------------------------------------------
// Function: GlDeviceCapabilities(LPSTR, LPSTR, WORD, LPSTR, LPDM, HANDLE)
//
// Action:  This function examines the requested device capability
//	    and retrieves the data into "lpOutput".
//	    If "lpOutput" is NULL, this function returns the number of
//	    entries (whose meaning depends on "wIndex") in the data.
//	    The current device mode is provided through "lpdm".
//	    If "lpdm" is NULL, this function retrieves
//	    the information from the current default initialization
//	    for the specified device based on the given port or "win.ini".
//	    The meaning of the return value depends on the given DC index.
//	    However, this function returns -1 if the DC index is invalid
//	    or something else is wrong.
//-------------------------------------------------------------------------
DWORD FAR PASCAL GlDeviceCapabilities(lpDevName, lpPort, wIndex, lpOutput,
				      lpdm, hInstMiniDrv)
LPSTR	lpDevName;	    // the device name.
LPSTR	lpPort; 	    // the device's associated port.
WORD	wIndex; 	    // index of the device capability to query.
LPSTR	lpOutput;	    // an array of bytes to store the output.
LPDM	lpdm;		    // current device mode.
HANDLE	hInstMiniDrv;	    // module handle of the mini driver
{
    HANDLE hInstUnidrv; // handle to the generic library instance.
    EXTDEVMODE dmTemp;	// temporary storage for the default device mode
    DWORD nRetValue;

    hInstUnidrv = GetModuleHandle((LPSTR)rgchModuleName);
    if (lpdm == NULL)
	if (GlExtDeviceMode((HWND)0, hInstMiniDrv, &dmTemp, lpDevName,
		lpPort, (LPDM)NULL, (LPSTR)NULL, DM_COPY) == -1)
	    return (-1);
	else
	    lpdm = &dmTemp;

    switch (wIndex)
    {
    case DC_FIELDS:
	nRetValue = (DWORD)lpdm->dm.dmFields;
	break;
    case DC_DUPLEX:
	// return 1 if the printer is capable of duplex printing.
	// Otherwise, return 0.
	nRetValue = (DWORD)(lpdm->dm.dmFields & DM_DUPLEX ? 0 : 1);
	break;
    case DC_SIZE:
	// return the size of DEVMODE structure.
	nRetValue = (DWORD)lpdm->dm.dmSize;
	break;
    case DC_EXTRA:
	// return the size of DRIVEREXTRA structure.
	nRetValue = (DWORD)lpdm->dm.dmDriverExtra;
	break;
    case DC_VERSION:
	nRetValue = (DWORD)lpdm->dm.dmSpecVersion;
	break;
    case DC_DRIVER:
	nRetValue = (DWORD)lpdm->dm.dmDriverVersion;
	break;
    default:
	{
	LPDH lpdh;
	HANDLE hResTabs; // handle to the mini driver resources.

	// get the driver resource first.
	if (!(hResTabs = LoadData(hInstMiniDrv, 1, RC_TABLES)))
	    return(-1);
	if (!(lpdh = (LPDH)LockResource(hResTabs)))
	    {
	    FreeResource(hResTabs);
	    return -1;
	    }

	switch(wIndex)
	{
	case DC_PAPERS:
	    // retrieve id's of all supported paper sizes.
	case DC_PAPERSIZE:
	    // retrieve dimensions of all supported paper sizes.
	case DC_BINS:
	    // retrieve id's of all available paper bins.
	case DC_BINNAMES:
	    // retrieve id's AND names of all available paper bins.
	case DC_PAPERNAMES:
	    // retrive names of all available paper sizes (in the same order
	    // as enumerating paper size id's.
	    {
	    LPMODELDATA lpModelData;
	    short i, sCount;
	    LPSTR lp;
	    LPINT lpIndex;
	    short oi, sHEindex;

	    lpModelData = (LPMODELDATA)FarGetTableInfo(lpdh, HE_MODELDATA, lpdm);

	    // get the offset to the heap.
	    if (wIndex == DC_PAPERS || wIndex == DC_PAPERSIZE || wIndex == DC_PAPERNAMES)
		{
		oi = lpModelData->rgoi[MD_OI_PAPERSIZE];
		sHEindex = HE_PAPERSIZE;
		}
	    else
		{
		oi = lpModelData->rgoi[MD_OI_PAPERSOURCE];
		sHEindex = HE_PAPERSOURCE;
		}

	    lpIndex = (LPSHORT) ((LPSTR)lpdh + lpdh->loHeap + oi);
	    // count the # of items in the list.
	    for (sCount = 0; lpIndex[sCount] != 0; sCount++)
		;

	    // if "lpOutput" is NULL, simply return the count of supported
	    // structures. Otherwise, retrieve the requested data.
	    //
	    if (lpOutput)
		switch (wIndex)
		{
		case DC_PAPERS:
		case DC_BINS:
		    for (i = 0; i < sCount; i++)
			{
			lp = FarGetTableInfo(lpdh, sHEindex, (LPDM)(LONG)(lpIndex[i] - 1));
			if (wIndex == DC_PAPERS)
			    *((LPSHORT)lpOutput) = ((LPPAPERSIZE)lp)->sPaperSizeID;
			else
			    *((LPSHORT)lpOutput) = ((LPPAPERSOURCE)lp)->sPaperSourceID;
			lpOutput += sizeof(short);
			}
		    break;
		case DC_PAPERSIZE:
		    // copy paper dimensions, both standard and non-standard.
		    for (i = 0; i < sCount; i++)
			{
			GetPaperDimensions(lpdh, lpdm,
			    (LPPAPERSIZE)FarGetTableInfo(lpdh, sHEindex,
						      (LPDM)(LONG)(lpIndex[i]-1)),
			    lpOutput);
			lpOutput += sizeof(POINT);
			}
		    break;
		case DC_BINNAMES:
		    GetBinNames(hInstUnidrv, hInstMiniDrv, sCount, lpdh, lpIndex, lpOutput);
		    break;

		case DC_PAPERNAMES:
		    for (i = 0; i < sCount; i++, lpOutput += CCHPAPERNAME)
			GetPaperNames(hInstUnidrv, hInstMiniDrv,
			    (LPPAPERSIZE)FarGetTableInfo(lpdh, sHEindex,
							(LPDM)(LONG)(lpIndex[i]-1)),
			    lpOutput);
		    break;
		}
	    nRetValue = (DWORD)sCount;
	    break;
	    }
	case DC_MINEXTENT:
	case DC_MAXEXTENT:
	    // return the minimum/maximum size allowed for user-defined paper
	    // sizes.
	    {
	    LPMODELDATA lpModelData;
	    POINT ptSize;

	    lpModelData = (LPMODELDATA)FarGetTableInfo(lpdh, HE_MODELDATA, lpdm);
	    if (wIndex == DC_MINEXTENT)
		GetMinPaperSize(lpdh, lpModelData, &ptSize, DMUNIT_TENTHMM);
	    else
		GetMaxPaperSize(lpdh, lpModelData, &ptSize, DMUNIT_TENTHMM);
	    nRetValue = (DWORD)((ptSize.y << 16) + ptSize.x);
	    break;
	    }
	case DC_ENUMRESOLUTIONS:
	    // return the list of resolutions supported by the device.
	    // Each resolution is represented by a pair of DWORD's for
	    // the X and Y values respectively.
	    // If lpOutput is null, simply return the # of resolution supported.
	    {
	    LPMODELDATA lpModelData;
	    short i, sCount;
	    LPRESOLUTION lpRes;
	    LPINT lpIndex;

	    lpModelData = (LPMODELDATA)FarGetTableInfo(lpdh, HE_MODELDATA, lpdm);
	    lpIndex = (LPSHORT) ((LPSTR)lpdh + lpdh->loHeap +
				 lpModelData->rgoi[MD_OI_RESOLUTION]);

	    // count the # of items in the list.
	    for (sCount = 0; lpIndex[sCount] != 0; sCount++)
		;

	    if (lpOutput)
		for (i = 0; i < sCount; i++)
		    {
		    lpRes = (LPRESOLUTION) FarGetTableInfo(lpdh, HE_RESOLUTION,
					       (LPDM)(LONG)(lpIndex[i] - 1));
		    *((LPDWORD)lpOutput) = (DWORD) ((lpdh->ptMaster.x /
			    lpRes->ptTextScale.x) >> lpRes->ptScaleFac.x);
		    lpOutput += sizeof(DWORD);
		    *((LPDWORD)lpOutput) = (DWORD) ((lpdh->ptMaster.y /
			    lpRes->ptTextScale.y) >> lpRes->ptScaleFac.y);
		    lpOutput += sizeof(DWORD);
		    }

	    nRetValue = (DWORD)sCount;
	    break;
	    }

	case DC_FILEDEPENDENCIES:
	    if (lpOutput)
		{
		lstrcpy(lpOutput, (LPSTR)szUnidrv);
		lpOutput += CCHDEVNAME;
		lstrcpy(lpOutput, (LPSTR)szDMColor);
		}
	    return CDEPENDENTFILES;

	case DC_TRUETYPE:
	    {
	    LPDOWNLOADINFO  lpDLI;
	    LPMODELDATA lpModel;

	    if (!(lpdm->dm.dmFields & DM_TTOPTION))
		{
		// TrueType fonts are not available
		nRetValue = (DWORD) 0;
		break;
		}
	    lpModel = (LPMODELDATA)FarGetTableInfo(lpdh, HE_MODELDATA, lpdm);
	    lpDLI = (LPDOWNLOADINFO)FarGetTableInfo(lpdh, HE_DOWNLOADINFO, lpdm);
	    if (lpDLI && lpDLI->cbBitmapFontDsc == sizeof(PCLHEADER) &&
		!(lpModel->fGeneral & MD_SERIAL) )
		nRetValue = (DWORD) (DCTT_BITMAP | DCTT_DOWNLOAD);
	    else
		nRetValue = (DWORD) DCTT_BITMAP;
	    break;
	    }
	case DC_ORIENTATION:
	    // return the position of landscape relative (couterclock-wise)
	    // to portrait. "0" means no landscape orientation available.
	    // "90" is what seen on PCL page printers, and "270" is for
	    // dot-matirx printers.
	    {
	    LPMODELDATA lpModel;

	    lpModel = (LPMODELDATA)FarGetTableInfo(lpdh, HE_MODELDATA, lpdm);
	    if (lpModel->fGeneral & MD_LANDSCAPE_RT90)
		nRetValue = (DWORD)90;
	    else
		nRetValue = (DWORD)270;
	    break;
	    }
	case DC_COPIES:
	    // return the maximum number of copies the device can print.
	    {
	    LPPAGECONTROL lpPageCtrl;

	    lpPageCtrl = (LPPAGECONTROL)FarGetTableInfo(lpdh, HE_PAGECONTROL, lpdm);
	    if (lpPageCtrl)
		nRetValue = (DWORD) lpPageCtrl->sMaxCopyCount;
	    else
		nRetValue = (DWORD) 1;
	    break;
	    }
	default:
	    return -1;
	}
	UnlockResource(hResTabs);
	FreeResource(hResTabs);
	}
    }
    return(nRetValue);
}

//--------------------------------------------------------------------------
// Function: GetPaperDimensions(LPDH, LPDM, LPSTR, LPSTR)
//
// Action:
//	    Extract the paper dimensions in the given PAPERSIZE struct.
//--------------------------------------------------------------------------
VOID NEAR PASCAL GetPaperDimensions(lpdh, lpdm, lpSize, lpOutput)
LPDH	lpdh;
LPDM	lpdm;
LPPAPERSIZE lpSize;
LPSTR lpOutput;
{
    if (lpSize->sPaperSizeID == DMPAPER_USER)
	{
	((LPPOINT)lpOutput)->x = lpdm->dm.dmPaperWidth;
	((LPPOINT)lpOutput)->y = lpdm->dm.dmPaperLength;
	}
    else
	{
	// convert the master units into 0.1 mm.
	((LPPOINT)lpOutput)->x = MasterToMetric(lpSize->ptSize.x, lpdh->ptMaster.x);
	((LPPOINT)lpOutput)->y = MasterToMetric(lpSize->ptSize.y, lpdh->ptMaster.y);

	// exchange X and Y dimensions, if necessary.
	if (lpSize->fGeneral & PS_ROTATE)
	    {
	    short tmp = ((LPPOINT)lpOutput)->x;

	    ((LPPOINT)lpOutput)->x = ((LPPOINT)lpOutput)->y;
	    ((LPPOINT)lpOutput)->y = tmp;
	    }
	}
}

//----------------------------------------------------------------------------
// Function: GetBinNames(HANDLE, HANDLE, SHORT, LPDH, LPSHORT, LPSTR)
//
// Action:
//	    extract the paper bin name in the given PAPERSOURCE struct.
//
// History: ZhanW   Wrote it.
//	    LinS    8/13/91 Moved the for-loop into this routine.
//----------------------------------------------------------------------------
VOID FAR PASCAL GetBinNames(hInstUnidrv, hInstMiniDrv, sCount, lpdh, lpIndex,lpOutput)
HANDLE	hInstUnidrv, hInstMiniDrv;
short	sCount;
LPDH	lpdh;
LPSHORT lpIndex;
LPSTR lpOutput;
{
    register short i, id;
    LPPAPERSOURCE lpSource;

    for (i = 0; i < sCount && lpIndex[i]; i++, lpOutput += CCHBINNAME)
	{
	lpSource = (LPPAPERSOURCE)FarGetTableInfo(lpdh, HE_PAPERSOURCE,
					(LPDM)(LONG)(lpIndex[i]-1));
	id = lpSource->sPaperSourceID;

	if (id <= DMBIN_USER)
	    LoadString(hInstUnidrv,
		       IDS_PAPERSOURCE_OFFSET + id,
		       lpOutput, CCHBINNAME);
	else
	    LoadString(hInstMiniDrv, id, lpOutput, CCHBINNAME);
	}
}

//----------------------------------------------------------------------------
// Function: GetPaperNames(HANDLE, HANDLE, LPPAPERSIZE, LPSTR)
//
// Action:
//	    extract the paper name in the given PAPERSIZE structure.
//----------------------------------------------------------------------------
VOID NEAR PASCAL GetPaperNames(hInstUnidrv, hInstMiniDrv, lpSize, lpOutput)
HANDLE	hInstUnidrv, hInstMiniDrv;
LPPAPERSIZE lpSize;
LPSTR lpOutput;
{
    if (lpSize->sPaperSizeID <= DMPAPER_USER)
	LoadString(hInstUnidrv, IDS_PAPERSIZE_OFFSET + lpSize->sPaperSizeID,
		   lpOutput, CCHPAPERNAME);
    else
	LoadString(hInstMiniDrv, lpSize->sPaperSizeID,
		   lpOutput, CCHPAPERNAME);
}

//----------------------------------------------------------------------------
// Function: GlQueryDeviceNames(HANDLE, LPSTR)
//
// Action: Return the # of devices supported by this driver and/or
//	    fill out the given buffer with the supported device names.
//	    It returns -1 if fails.
//
//----------------------------------------------------------------------------

long FAR PASCAL GlQueryDeviceNames(hInstMiniDrv, lprgDeviceNames)
HANDLE hInstMiniDrv;
LPSTR lprgDeviceNames;
{
    short i;
    char szBuffer[CCHDEVNAME];
    short sCount;

    if (!hInstMiniDrv)
	return -1;

    // integers 1 to 256 are reserved in every mini driver for the id's
    // of the models supported by that mini driver. These id's must be
    // consecutive.
    //
    if (!lprgDeviceNames)
	// simply return the count
	for (i = 1; i <= 256; i++)
	    {
	    if(!LoadString(hInstMiniDrv, i, (LPSTR)szBuffer, sizeof(szBuffer)))
		break;
	    }
    else
	for (i = 1; i <= 256; i++)
	    {
	    sCount = LoadString(hInstMiniDrv, i, (LPSTR)szBuffer, sizeof(szBuffer));
	    if(!sCount)
		break;
	    Copy(lprgDeviceNames, (LPSTR)szBuffer, sCount + 1);
	    lprgDeviceNames += CCHDEVNAME;
	    }
    // return the # of devices supported.
    return (i - 1);
}
