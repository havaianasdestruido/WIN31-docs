//------------------------------------------------------------------------------
//  File Name:	Devmode.c
//
//  This file contains 3 entry points:
//	GlDeviceMode()		  exported to Mini Drivers @13
//	GlExtDeviceMode()	  exported to Mini Drivers @90
//	GlDeviceCapabilities()	  exported to Mini Drivers @91
//
//  It reads the tables from the MiniDriver to decide what to display in
//  the device mode dialog box.  It also reads from win.ini or the specified
//  profile to determine the current device mode selection.  The entry points
//  in this driver are called directly by the application.  These are the
//  only calls which do not reference the physical device context.
//
// In addition, this segment makes references to:
//	Copy(LPSTR, LPSTR, WORD);
//	DialogBox(HANDLE, LPSTR, HWND, FARPROC);
//	FreeResource(HANDLE);
//	GetEnvironment(LPSTR, LPSTR, WORD);
//	GetModuleHandle(LPSTR);
//	GetProfileInt(LPSTR, LPSTR, int);
//	GetPrivateProfileInt(LPSTR, LPSTR, int, LPSTR);
//	LoadResource(HANDLE, HANDLE);
//	LockResource(HANDLE);
//	LoadString(HANDLE, unsigned, LPSTR, int);
//	SetEnvironment(LPSTR, LPSTR, WORD);
//	UnlockResource(HANDLE);
//	WriteProfileString(LPSTR, LPSTR, LPSTR);
//	WritePrivateProfileString(LPSTR, LPSTR, LPSTR, LPSTR);
//
//
//  Create:	02/08/90
//  Finish:	03/15/90
//  Modify:	05/15/90 (move out dialog-related code)
//		09/05/90 upgrade to the new spec.
//------------------------------------------------------------------------------

#include "generic.h"
#include "country.h"

// This should be changed every time there is a change in driver extra size
#define UNIDRVVERSION	0x30b

BOOL NEAR PASCAL IsUSA(VOID);

#define MAX_MEMORY	    32767   // max on-printer memory is 32M.
#define MAX_COUNTRY_NAME    80

#if 0
//merged into gProfileEntries[]
char szDefaultDest[] =	    "Default Destination";
char szTextQuality[] =	    "Text Quality";
#endif
char szSizeUnit[] =	    "Size Unit";
char szBrush[] =	    "Brush";
char szIntensity[] =	    "Intensity";
char szBand[] = 	    "Band";
char szMemory[] =	    "Memory";
char szMemReserve[]=	    "MemReserve";
char szNumCarts[] =	    "Number of Cartridges";
char szCartridge[] =	    "Cartridge ";

#ifdef PRINTER_MODELS
char szPrinter[] =	    "Printer";
#endif

//
// macro definitions:
//
// 1. Calculate default structure indices:
//	return the first in the list of indicies. Return -1 if the
//	no such struct is provided.
#define GetDefaultIndex(lpHeap, oi) ((oi) == -1 ? 0 : *((LPINT)((lpHeap) + (oi))) - 1)

#ifdef PRINTER_MODELS
LPSTR glpProfile;
#endif

// hack for using PCL's soft font installer
char gszPortName[MAX_STRING_LENGTH];

extern FARPROC lpfnFilterProc;
extern FARPROC lpfnNextHook;
extern WORD    wHelpMessage;

//------------------------------------------------------------------------------
//  GlDeviceMode() -
//
//  Simulates 2.X device mode by calling ExtDeviceMode().
//
//------------------------------------------------------------------------------

short FAR PASCAL GlDeviceMode(hWnd, hInst, lpDevName, lpPort)
HANDLE hWnd;
HANDLE hInst;	    // Instance handle of the mini driver
LPSTR lpDevName;
LPSTR lpPort;
{
    return (GlExtDeviceMode(hWnd, hInst, NULL, lpDevName, lpPort, NULL, NULL,
			   DM_PROMPT | DM_UPDATE) == IDOK);
}

//----------------------------------------------------------------------------
// Function: GlExtDeviceMode(HWND, HANDLE, LPDM, LPSTR, LPSTR, LPDM, LPSTR, WORD)
//
// Action:
//	    This function first retrieves the current device mode from either
//	    the given port or the given profile (default: WIN.INI).
//	    Then, it may modify the device mode if so requested
//	    (DM_MODIFY). It may also display a dialog box to for
//	    configuring the printer if so requested (DM_PROMPT).
//	    Finally, if the DM_UPDATE bit of 'wMode' is on, it saves
//	    the changes by writing them into both the port and
//	    the given profile and broadcasts this change to the related
//	    windows. It can also write into the given template if so
//	    requested (DM_COPY).
//
// Return Value:
//	    This functions returns -1 if it fails in any way. Examples:
//	    (1) the given model is not supported by the specified driver;
//	    (2) it is asked to display a device mode dialog box when
//		there is alreay one in the system at this time;
//	    (3) it cannot load the mini driver resources successfully.
//
//	    If wMode == 0, it returns the size
//	    of EXTDEVMODE structure. If the dialog box is actually
//	    displayed, it returns either IDOK or IDCANCEL depending
//	    on what the user chooses. If there is no dialog box and
//	    the function is successful, return IDOK.
//
// Side Effect:
//	  * "gInstUnidrv", "gInstMiniDrv", "ghResTabs" and "gDevMode" are
//	    set up if the configuration dialog box is requested.
//	  * the environment associated with the given port might be
//	    modified, if it is not for the calling device.
//	  * The given private profile or "WIN.INI" might be changed if
//	    there is a DM_UPDATE request.
//----------------------------------------------------------------------------

short FAR PASCAL GlExtDeviceMode(hWnd, hInstMiniDrv, lpdmOut, lpDevName, lpPort,
				 lpdmIn, lpProfile, wMode)
HWND  hWnd;		// parent for DM_PROMPT dialog box
HANDLE	hInstMiniDrv;	// Instance handle of the mini driver
LPDM	lpdmOut;	// output DEVMODE for DM_COPY
LPSTR	lpDevName;	// device name
LPSTR	lpPort; 	// port name
LPDM	lpdmIn; 	// input DEVMODE for DM_MODIFY
LPSTR	lpProfile;	// alternate .INI file
WORD	wMode;		// operation(s) to carry out
{
    int nResult;	// return value from the dialog function
    EXTDEVMODE dmTemp;	// temporary storage for the original device mode
    LPDM lpdmFinal;	// long pointer to the final device mode structure
    HANDLE hResTabs;	// handle to the mini driver header tables.
    HANDLE hInstUnidrv; // handle to the generic library instance.
#ifdef PRINTER_MODELS
    char szBuffer[MAX_STRING_LENGTH];
#endif
    char szDefault[MAX_STRING_LENGTH];
    short sModel;	// id of the given model
    EXTDEVMODE dmOld;	// the device mode returned from GetDeviceMode().
			// Used for comparision when updating the profile.
    int i;

    if (wMode == 0)
	return (sizeof(EXTDEVMODE));

    // obtain Unidrv's handle
    hInstUnidrv = GetModuleHandle((LPSTR)rgchModuleName);

    nResult = -1;

    // check if there is a dialog box already --- at most one at any time.
    if ((wMode & DM_PROMPT) && gDlgBusy)
	{
	PrintMsg(hInstUnidrv, 0, IDS_MSG_DIALOGBUSY, hWnd, MB_ICONSTOP | MB_OK);
	return(-1);
	};

    // load the mini driver tables and return -1 if unsuccessful.
    //
    if (!(hResTabs = LoadData(hInstMiniDrv, 1, RC_TABLES)))
	return(-1);

    glpDevName = lpDevName;

    if (!IsValidUnidrvVersion(hInstUnidrv, hResTabs))
	return -1;

    // get the device mode from the port or the given profile.
    //
#ifdef PRINTER_MODELS
    sModel = GetModelNameID(lpDevName, hInstMiniDrv, hInstUnidrv, lpProfile,
			    (LPSTR)szBuffer);
#else
    sModel = GetModelNameID(lpDevName, hInstMiniDrv, hInstUnidrv, lpProfile);
#endif

    if (sModel < 1)
	{
	// 9/19/91 (ZhanW)
	// first, try the Windows default printer. If it's in the current
	// driver, use it as the default model. Reasoning: for most users
	// there is only one printer installed, which automatically becomes
	// the default. If a bad app somehow messes up the printer name
	// (such as PerformPro), unidrv can still pick up the right
	// printer. This is better than defaulting to the first model
	// in the driver because that printer may not even be installed.
	// If there are multiple printers installed and the default is
	// not in the driver, the user can get around a bad app by setting
	// the proper default printer.
	GetProfileString("windows", "device", "", szDefault, sizeof(szDefault));
	for (i = 0; szDefault[i] && szDefault[i] != ','; i++)
	    ;
	if (szDefault[i] == ',')
	    {
	    szDefault[i] = '\0';
	    sModel = GetModelNameID((LPSTR)szDefault, hInstMiniDrv,
				    hInstUnidrv, lpProfile);
	    }
	if (sModel < 1)
	    {
	    // use the default model: the first model, if there is any.
	    if(!LoadString(hInstMiniDrv, 1, (LPSTR)szDefault, sizeof(szDefault)))
		goto Exit;
	    sModel = 1;
	    }
	}
    else
	lstrcpy((LPSTR)szDefault, lpDevName);

    if (!GetDeviceMode((LPDM)&dmTemp, lpPort, szDefault, lpProfile, hResTabs, sModel))
	goto Exit;

    Copy((LPSTR)&dmOld, (LPSTR)&dmTemp, sizeof(EXTDEVMODE));

    if ((wMode & DM_MODIFY) && lpdmIn)
	ModifyDeviceMode((LPDM)&dmTemp, lpdmIn, hResTabs);

    // set up "nResult" and "lpdmFinal" for the case of no user prompt.
    //
    nResult = IDOK;
    lpdmFinal = &dmTemp;

    if (wMode & DM_PROMPT)
	{
	// display the dialog box --- at most one dialog box at any time.
	//
	if (!(glpdh = (LPDH)LockResource(hResTabs)))
	    goto Exit;

	gDlgBusy = TRUE;

	// set the global variables for passing information.
	//
	Copy((LPSTR)&gDevMode, (LPSTR)&dmTemp, sizeof(EXTDEVMODE));
	gInstUnidrv = hInstUnidrv;
	gInstMiniDrv = hInstMiniDrv;

	// hack for using PCL's soft font installer.
	lstrcpy((LPSTR)gszPortName, lpPort);

#ifdef PRINTER_MODELS
	glpProfile = lpProfile;
	//
	// code to handle installation via "Unlisted printers". 6/27/90.
	//
	if (!lstrcmp(lpDevName, (LPSTR)szBuffer))
	    // already got a specific model name. Won't prompt for models.
	    glpDevName = NULL;
	else
#endif

	wHelpMessage = RegisterWindowMessage((LPSTR)"unidrv_help");
	lpfnFilterProc = GetProcAddress(hInstUnidrv, (LPSTR)(LONG)250);
	lpfnNextHook = SetWindowsHook(WH_MSGFILTER, lpfnFilterProc);

	// initiate the dialog box for configuring the device driver.
	//
	nResult = DialogBox(gInstUnidrv, (LPSTR) DLG_STANDARD_SETUP,
	    hWnd, (FARPROC)DevModeDlgProc);

	UnhookWindowsHook(WH_MSGFILTER, lpfnFilterProc);

	// restore the flag.
	//
	gDlgBusy = FALSE;
	UnlockResource(hResTabs);
	glpdh = 0;

	// check whether to accept the changes or not.
	//
	if (nResult == IDOK)
	    lpdmFinal = &gDevMode;
	};

    if (wMode & DM_UPDATE)
	{
	char szAppName[MAX_STRING_LENGTH];

	UpdateProfile(lpProfile, (LPDM)lpdmFinal, (LPDM)&dmOld, lpPort);
	//SetEnvironment(lpPort, (LPSTR)lpdmFinal, sizeof(EXTDEVMODE));
	// key the device mode on <printer, port>, 07/22/91
	lstrcpy(szAppName, (LPSTR)szDefault);
	MakeAppName(szAppName, lpPort, sizeof(szAppName));
	SetEnvironment((LPSTR)szAppName, (LPSTR)lpdmFinal, sizeof(EXTDEVMODE));

	SendMessage((HWND)-1, WM_DEVMODECHANGE, 0, (LONG)(LPSTR)lpDevName);
	};

    if ((wMode & DM_COPY) && lpdmOut)
	Copy((LPSTR)lpdmOut, (LPSTR)lpdmFinal, sizeof(EXTDEVMODE));

    // release the mini driver resources.
    //
Exit:
    FreeResource(hResTabs);
    return (nResult);
}

//--------------------------------------------------------------------------
// Function: GetModelNameID(LPSTR, HANDLE, HANDLE, LPSTR, LPSTR, LPINT)
//
// Action:
//	    return the model name and id (via the given templates). If the
//	    given model name ("lpDevName") is not found in the mini driver,
//	    return 0. Otherwise, return the model id (> 0).
//
// Input:
//	    - "lpDevName": a non-empty string.
//	    - "hInstMiniDrv": a handle to the mini driver instance whose
//			    string resource table is set up in such a way
//			    that ID's 1..256 are reserved for model names
//			    supported by this driver. If this driver supports
//			    M models, then it uses ID's 1..M only leaving
//			    (M+1)..256 unused.
//	    - "hInstUnidrv": handle to the generic library. For error report.
//	    ...
//
// Modifications:
//	??/??/??    add support of choosing printer models.
//	10/11/90    remove support of choosing printer models.
//	01/14/91    provide a default model in case the given model is not
//		    found.
//---------------------------------------------------------------------------
#ifdef PRINTER_MODELS
short NEAR PASCAL GetModelNameID(lpDevName, hInstMiniDrv, hInstUnidrv,
			       lpProfile, lpModelName)
LPSTR lpDevName;
HANDLE hInstMiniDrv, hInstUnidrv;
LPSTR lpProfile, lpModelName;

#else

short NEAR PASCAL GetModelNameID(lpDevName, hInstMiniDrv, hInstUnidrv, lpProfile)
LPSTR lpDevName;
HANDLE hInstMiniDrv, hInstUnidrv;
LPSTR lpProfile;
#endif
{
    char szModelName[32];
    short i;
    char szBuffer[256];
    LPSTR lpStr, lpTmp, lpDel;

    if (GetProfileString("PrinterAliases", lpDevName, "", szModelName,
			  sizeof(szModelName)))
	lpDevName = (LPSTR)szModelName;

    // integers 1 to 256 are reserved in every mini driver for the name id's
    // of the models supported by that mini driver.
    //
    for (i = 1; i <= 256; i++)
	{
	// if "LoadString()" fails, then there is no more ID's for models.
	//
	if(!LoadString(hInstMiniDrv, i, (LPSTR)szBuffer, sizeof(szBuffer)))
	    break;

	// check if the given model name matches the string just loaded.
	// (10/20/91 ZhanW) '%' deliminates multiple model names.
	lpStr = (LPSTR)szBuffer;
	lpTmp = lpStr;
	while (lpTmp)
	    {
	    // find the next model name
	    for ( ; *lpTmp && *lpTmp != '%'; INCPTR(lpTmp))
		;
	    if (*lpTmp == '%')
		{
		lpDel = lpTmp;
		INCPTR(lpTmp);
		*lpDel = 0;
		}
	    else
		lpTmp = NULL;

	    if (!lstrcmp(lpDevName, lpStr))
		{
#ifdef PRINTER_MODELS
		lstrcpy(lpModelName, lpDevName);
#endif
		return i;
		}
	    else
		lpStr = lpTmp;
	    }
	}
#ifdef PRINTER_MODELS
    // This piece of code is needed in order to install new printers via
    // "Unlisted Printer" option in Windows 3.0 Control Panel (06/26/90).
    //
    i = lpProfile ? GetPrivateProfileInt(lpDevName, (LPSTR)szPrinter, 1, lpProfile)
		  : GetProfileInt(lpDevName, (LPSTR)szPrinter, 1);
    if (!LoadString(hInstMiniDrv, i, (LPSTR)lpModelName, MAX_STRING_LENGTH))
	i = 1;
    LoadString(hInstMiniDrv, i, lpModelName, sizeof(szBuffer));
    return i;
#else
    return 0;
#endif
}

//--------------------------------------------------------------------------
// Function: GetMinPaperSize(LPDH, LPMODELDATA, LPPOINT, short)
//
// Action:
//	    This function extracts the minimum physical width and length
//	allowed for user-defined paper sizes.
//	The values are expressed in the given units: 0.1 mm, 0.01 inch
//	or the printer's master unit.
//--------------------------------------------------------------------------
VOID FAR PASCAL GetMinPaperSize(lpdh, lpModel, lpMinSize, sUnitID)
LPDH		lpdh;
LPMODELDATA    lpModel;
LPPOINT 	lpMinSize;  // result template
short		sUnitID;
{
    switch (sUnitID)
    {
    case DMUNIT_MASTER:
	lpMinSize->x = lpModel->ptMin.x;
	lpMinSize->y = lpModel->ptMin.y;
	break;
    case DMUNIT_TENTHMM:
	lpMinSize->x = MasterToMetric(lpModel->ptMin.x, lpdh->ptMaster.x);
	lpMinSize->y = MasterToMetric(lpModel->ptMin.y, lpdh->ptMaster.y);
	break;
    case DMUNIT_HUNDREDTHINCH:
	lpMinSize->x = MasterToBritish(lpModel->ptMin.x, lpdh->ptMaster.x);
	lpMinSize->y = MasterToBritish(lpModel->ptMin.y, lpdh->ptMaster.y);
	break;
    default:
	DBMSG("UNIDRV:GetMinPaperSize(): illegal paper size unit ID.\n");
    }
}

//--------------------------------------------------------------------------
// Function: GetMaxPaperSize(LPDH, LPMODELDATA, LPPOINT, short)
//
// Action:
//	    This function extracts the maximum physical width and length
//	allowed for user-defined paper sizes.
//	The values are expressed in the given units: 0.1 mm, 0.01 inch
//	or the printer's master unit.
//--------------------------------------------------------------------------
VOID FAR PASCAL GetMaxPaperSize(lpdh, lpModel, lpMaxSize, sUnitID)
LPDH		lpdh;
LPMODELDATA    lpModel;
LPPOINT 	lpMaxSize;  // result template
short		sUnitID;
{
    // "lpModel->ptMax" contains maximum PRINTABLE width and length.
    // "lpModel->sLeftMargin" is the non-printable left margin. That is,
    // anywhere beyond "lpModel->ptMax.x + lpModel->sLeftMargin" is
    // non-printable.
    //
    lpMaxSize->x = lpModel->sMaxPhysWidth;
    lpMaxSize->y = (lpModel->ptMax.y == NOT_USED) ? 0x7FFF : lpModel->ptMax.y;

    // convert into proper units
    //
    switch (sUnitID)
    {
    case DMUNIT_MASTER:
	break;
    case DMUNIT_TENTHMM:
	lpMaxSize->x = MasterToMetric(lpMaxSize->x, lpdh->ptMaster.x);
	lpMaxSize->y = MasterToMetric(lpMaxSize->y, lpdh->ptMaster.y);
	break;
    case DMUNIT_HUNDREDTHINCH:
	lpMaxSize->x = MasterToBritish(lpMaxSize->x, lpdh->ptMaster.x);
	lpMaxSize->y = MasterToBritish(lpMaxSize->y, lpdh->ptMaster.y);
	break;
    default:
	DBMSG("UNIDRV:GetMaxPaperSize(): illegal paper size unit ID.\n");
    }
}

#if 0
// nobody calls this routine.

//----------------------------------------------------------------------------
// Function: GetCurrentPaperSize(LPDH, LPDM, LPPOINT)
//
// Action:
//	    Return the current paper size (X & Y) in master units.
//----------------------------------------------------------------------------
VOID NEAR PASCAL GetCurrentPaperSize(lpdh, lpdm, lpptSize)
LPDH lpdh;
LPDM lpdm;
LPPOINT lpptSize;
{
    LPPAPERSIZE lpPaperSize;

    lpPaperSize = (LPPAPERSIZE) FarGetTableInfo(lpdh, HE_PAPERSIZE, lpdm);
    if (lpPaperSize->sPaperSizeID == DMPAPER_USER)
	{
	lpptSize->x = MetricToMaster(lpdm->dm.dmPaperWidth, lpdh->ptMaster.x);
	lpptSize->y = MetricToMaster(lpdm->dm.dmPaperLength, lpdh->ptMaster.y);
	}
    else
	{
	lpptSize->x = lpPaperSize->ptSize.x;
	lpptSize->y = lpPaperSize->ptSize.y;
	}
}
#endif

//------------------------------------------------------------------------
// Function: GetOneProfileInRange(LPSTR, LPSTR, PSTR, short, short, short)
//
// Action:
//	    This function retrieves the value for the given entry under
//	    the given application name. If the result is in the legal
//	    range, return it. Otherwise, return the default value.
//
// Side Effects:
//	    none.
//-----------------------------------------------------------------------------

short NEAR PASCAL GetOneProfileInRange(lpProfile, lpAppName, szEntryName,
				       sDefID, sMin, sMax)
LPSTR lpProfile;    // long pointer to the private profile name
LPSTR lpAppName;    // long pointer to the application name
LPSTR szEntryName;   // long pointer to the entry name
short sDefID;	    // default value for the entry
short sMin, sMax;   // the range of legal values
{
    short sID;

    if (lpProfile)
	sID = GetPrivateProfileInt(lpAppName, szEntryName, sDefID, lpProfile);
    else
	sID = GetProfileInt(lpAppName, szEntryName, sDefID);

    // check if the value is in the legal range.
    return(sID < sMin || sID > sMax ? sDefID : sID);
}

//----------------------------------------------------------------------------
// Function: CheckLegalPrintQuality(LPDH, short, short, short)
//
// Action:
//	    return the index of the RESOLUTION structure which matches the
//  the pass-in id. Return -1 if illegal.
//
// Parameters:
//	LPDH	lpdh	mini driver data table
//	short	oi	offset from the heap beginning to the list of
//			available resolutions.
//	short	xRes	input resolution id. Maybe given by the app's.
//			DMRES_HIGH (-4), DMRES_MEDIUM (-3), DMRES_LOW (-2),
//			DMRES_DRAFT (-1), or a positive number indicating
//			the actual X resolution.
//	short	yRes
//
// History: LinS    8/16/91 Fool proof for no resolution data.
//---------------------------------------------------------------------------

short NEAR PASCAL CheckLegalPrintQuality(lpdh, oi, xRes, yRes)
LPDH	    lpdh;
short	    oi; 	// offset to the heap
short	    xRes, yRes;
{
    LPINT	    lpIndex;
    LPRESOLUTION    lpRes;
    short	    i;

    lpIndex = (LPINT)((LPSTR)lpdh + lpdh->loHeap + oi);
    // no resolution data.
    if (!lpIndex[0])
	return -1;
    if (xRes < 0)
	{
	if (xRes >= DMRES_HIGH && xRes <= DMRES_DRAFT)
	    // map to the corresponding RESOLUTION structure index
	    {
	    short   divHigh, divLow, tmp;
	    short   iHigh, iMedium, iLow;  // index to RESOLUTION struct.

	    lpRes = (LPRESOLUTION)FarGetTableInfo(lpdh, HE_RESOLUTION,
					      (LPDM)(LONG)(lpIndex[0] - 1));
	    divHigh = divLow  = lpRes->ptTextScale.x << lpRes->ptScaleFac.x ;
	    iHigh = iMedium = iLow = lpIndex[0] - 1;
	    for (i = 1; lpIndex[i] != 0; i++)
		{
		lpRes = (LPRESOLUTION)FarGetTableInfo(lpdh, HE_RESOLUTION,
					      (LPDM)(LONG)(lpIndex[i] - 1));
		tmp = lpRes->ptTextScale.x << lpRes->ptScaleFac.x ;
		if (tmp < divHigh)
		    {
		    iMedium = iHigh;
		    divHigh = tmp;
		    iHigh = lpIndex[i] - 1;
		    }
		if (tmp > divLow)
		    {
		    iMedium = iLow;
		    divLow = tmp;
		    iLow = lpIndex[i] - 1;
		    }
		}
	    switch (xRes)
	    {
	    case DMRES_HIGH:
		return iHigh;

	    case DMRES_MEDIUM:
		return iMedium;

	    case DMRES_LOW:
	    case DMRES_DRAFT:
		return iLow;
	    }
	    }
	else
	    // illegal negative value
	    return -1;
	}
    else    // xRes >= 0
	{
	for (i = 0; lpIndex[i] != 0; i++)
	    {
	    lpRes = (LPRESOLUTION)FarGetTableInfo(lpdh, HE_RESOLUTION,
						  (LPDM)(LONG)(lpIndex[i] - 1));
	    if (xRes == 0 || xRes == (lpdh->ptMaster.x / lpRes->ptTextScale.x)
			 >> lpRes->ptScaleFac.x)
		if (yRes <= 0 || yRes == (lpdh->ptMaster.y / lpRes->ptTextScale.y)
					  >> lpRes->ptScaleFac.y)
		return (lpIndex[i] - 1);
	    }
	return (-1);
	}
}

//----------------------------------------------------------------------------
// Function: CheckLegalResValue(LPDH, LPMODELDATA, short, short)
//
// Actions:
//	    Check if the given ID value is legal. If so, return the
//	    corresponding index into the given resource array.
//	    Otherwise, return -1.
//
// Input:
//	    "sType": one of {HE_PAPERSIZE, HE_PAPERSOURCE, HE_PAPERDEST,
//			HE_TEXTQUAL}.
//
// Output:
//	    the given ID's index to the resource array of its type, or
//	    -1 if the id is invalid.
//-----------------------------------------------------------------------------
short NEAR PASCAL CheckLegalResValue(lpdh, lpModel, sHEindex, sID)
LPDH lpdh;	// long pointer to the resource tables
LPMODELDATA lpModel;
short sHEindex;
short sID;	// the id # to be checked
{
    LPSTR lpHeap;
    LPINT lpIndex;
    LPSTR lp;
    short oi;

    oi = lpModel->rgoi[gConstMap[sHEindex].nIndex];

    lpIndex = (LPINT) ((LPSTR)lpdh + lpdh->loHeap + oi);
    for ( ; *lpIndex != 0; lpIndex++)
	{
	lp = FarGetTableInfo(lpdh, sHEindex, (LPDM)(LONG)((*lpIndex) - 1));
	// assuming the 2nd word is always the ID.
	if (*((LPINT)lp + 1) == sID)
	    return((*lpIndex) - 1);
	}
    return (-1);
}

//------------------------------------------------------------------------
// Function: GetOneProfileInResList(LPSTR, LPSTR, LPDH, LPDM, LPMODELDATA, short)
//
// Action:
//	    This function retrieves the value for the given entry under
//	    the given application name. If the result is among the
//	    list of values for the given resource type, set it to be the
//	    current mode and compute the corresponding HE index as well
//	    (stored in the given LPDM structure).
//	    Otherwise, choose the default value and index instead.
//
// Side Effects:
//	    modify the given LPDM.
//-----------------------------------------------------------------------------

short NEAR PASCAL GetOneProfileInResList(lpProfile, lpAppName, lpdh, lpdm,
					 lpModel, sHEindex)
LPSTR lpProfile;    // long pointer to the private profile name
LPSTR lpAppName;    // long pointer to the application name
LPDH lpdh;	    // long pointer to the device header tables
LPDM lpdm;	    // long pointer to the extended device mode
LPMODELDATA lpModel;
short sHEindex;
{
    LPSTR lpDefault;
    short sDefID, sID, sResIndex;

    // extract the default ID --- assume it's the 2nd "short" in following
    // structures: PAPERSIZE, PAPERSOURCE, PAPERDEST, TEXTQUALITY
    //
    sDefID = *((LPINT)FarGetTableInfo(lpdh, sHEindex, lpdm) + 1);

    if (lpProfile)
	sID = (short)GetPrivateProfileInt(lpAppName,
		gProfileEntries[gConstMap[sHEindex].nCrossIndex], sDefID, lpProfile);
    else
	sID = (short)GetProfileInt(lpAppName,
		gProfileEntries[gConstMap[sHEindex].nCrossIndex], sDefID);

    // check if "sID" is legal for the given resource type of the device.
    // If not, use the default ID instead.
    sResIndex = CheckLegalResValue(lpdh, lpModel, sHEindex, sID);
    if (sResIndex < 0)
	// use the default.
	return(sDefID);
    else
	{
	lpdm->dx.rgindex[sHEindex] = sResIndex;
	return(sID);
	}
}

//----------------------------------------------------------------------
// Function: GetDeviceMode(LPDM, LPSTR, LPSTR, LPSTR, HANDLE, short)
//
// Action:
//	    This function retrieves the device initialization information
//	    (current device mode) for the given device driver either from
//	    the environment based on the given port name or from the given
//	    profile (default: WIN.INI).
//
// Side Effect:
//	    none.
//------------------------------------------------------------------------------

int FAR PASCAL GetDeviceMode(lpdm, lpPort, lpDevName, lpProfile, hResTabs,sModel)
LPDM	lpdm;	    // pointer to the extended device mode struct
LPSTR	lpPort;     // long pointer to the port name
LPSTR	lpDevName;  // long pointer to the device name
LPSTR	lpProfile;  // long pointer to the profile name
HANDLE	hResTabs;   // handle to the mini driver resource tables
short	sModel;     // model id (start at 1)
{
    LPSTR lpHeap;
    LPDH lpdh;
    LPMODELDATA   lpModel;
    LPRESOLUTION    lpRes;
    short i, sIndex;
    short   sTmp;
    char    szAppName[MAX_STRING_LENGTH];

    // compose the profile section name: [device, port]
    lstrcpy(szAppName, lpDevName);
    MakeAppName(szAppName, lpPort, sizeof(szAppName));

    // ket the device mode on <printer,port>.
    if (GetEnvironment((LPSTR)szAppName, (LPSTR)lpdm, sizeof(EXTDEVMODE)) == sizeof(EXTDEVMODE)
		&& lpdm->dm.dmSpecVersion == DM_SPECVERSION
		&& (lpdm->dm.dmDriverVersion == UNIDRVVERSION)
		&& lpdm->dm.dmSize == sizeof(DEVMODE)
		&& lpdm->dm.dmDriverExtra == sizeof(DRIVEREXTRA))
	 return TRUE;

    // create a device mode struct from the profile.
    if (!(lpdh = (LPDH)LockResource(hResTabs)))
	return FALSE;

    lpHeap = (LPSTR)lpdh + lpdh->loHeap;
    lpModel = (LPMODELDATA)FarGetTableInfo(lpdh, HE_MODELDATA,
					      (LPDM)(LONG)(sModel - 1));

    // initialize structure indicies.
    //
    lpdm->dx.rgindex[HE_MODELDATA] = sModel - 1;
    for (i = HE_MODELDATA + 1; i < MAXHE; i++)
	if (gConstMap[i].nMDtype < 0)
	    lpdm->dx.rgindex[i] = NOT_USED;
	else if (gConstMap[i].nMDtype == 1)
	    // the first in the list is the default.
	    lpdm->dx.rgindex[i] =
		*((LPINT)(lpHeap + lpModel->rgoi[gConstMap[i].nIndex])) - 1;
	else	// gConstMap[i].nMDtype == 0
	    lpdm->dx.rgindex[i] = lpModel->rgi[gConstMap[i].nIndex];

    // check if "Country" is not U.S.A., use A4 as the default paper size
    // by updating "lpdm->dx.rgindex[HE_PAPERSIZE]", if A4 is listed.
    if (lpdm->dx.rgindex[HE_PAPERSIZE] >= 0 && !IsUSA())
	{
	LPPAPERSIZE lpSize;

	lpSize = (LPPAPERSIZE)FarGetTableInfo(lpdh, HE_PAPERSIZE, lpdm);
	// attemp to force the default size to be A4.
	if (lpSize->sPaperSizeID != DMPAPER_A4 &&
	    (sTmp = CheckLegalResValue(lpdh, lpModel, HE_PAPERSIZE, DMPAPER_A4)) >= 0)
	    lpdm->dx.rgindex[HE_PAPERSIZE] = sTmp;
	}

    // set up .dmFields and standard DEVMODE fields.

    if (!(lpRes = (LPRESOLUTION) FarGetTableInfo(lpdh, HE_RESOLUTION, lpdm)))
	{
	UnlockResource(hResTabs);
	return 0;
	}

    lstrcpy((LPSTR)(lpdm->dm.dmDeviceName), lpDevName);
    lpdm->dm.dmSpecVersion = DM_SPECVERSION;
    lpdm->dm.dmDriverVersion = UNIDRVVERSION;
    lpdm->dm.dmSize = sizeof(DEVMODE);
    lpdm->dm.dmDriverExtra = sizeof(DRIVEREXTRA);

    lpdm->dm.dmFields = DM_ORIENTATION |
	((lpModel->fGeneral & MD_DUPLEX) ? DM_DUPLEX : 0L) |
	((lpModel->fGeneral & MD_COPIES) ? DM_COPIES : 0L);
    for (i = 1; i < MAXHE; i++)
	if (gConstMap[i].nCrossIndex >= 0 && gConstMap[i].nCrossIndex < MAX_DM_ENTRIES
	    && lpdm->dx.rgindex[i] >= 0)
	    lpdm->dm.dmFields = lpdm->dm.dmFields | gDMFields[gConstMap[i].nCrossIndex];
#if 0
    // don't know a better way to check...
    if (lpdm->dm.dmFields & DM_PAPERSIZE)
	lpdm->dm.dmFields = lpdm->dm.dmFields | (DM_PAPERWIDTH | DM_PAPERLENGTH);
#endif

    lpdm->dm.dmOrientation =
	GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
		(LPSTR) gProfileEntries[ORIENTATION],
		DMORIENT_PORTRAIT, DMORIENT_PORTRAIT, DMORIENT_LANDSCAPE);
    if (lpdm->dm.dmFields & DM_PAPERSIZE)
	{
	lpdm->dm.dmPaperSize = GetOneProfileInResList(lpProfile, (LPSTR)szAppName,
				       lpdh, lpdm, lpModel, HE_PAPERSIZE);
	}

    // don't support scaling yet. No DM_SCALE.
//    if (lpdm->dm.dmFields & DM_SCALE)
//	  lpdm->dm.dmScale =
//	      GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
//				   //(LPSTR)szScale,
//				   (LPSTR) gProfileEntries[SCALE],
//				   1, MIN_SCALE, MAX_SCALE);


    if (lpdm->dm.dmFields & DM_COPIES)
	{
	LPPAGECONTROL	lpPageCtrl;

	// get the max copy count from the PageControl structure.
	lpPageCtrl = (LPPAGECONTROL)FarGetTableInfo(lpdh, HE_PAGECONTROL, lpdm);
	lpdm->dm.dmCopies = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
		(LPSTR) gProfileEntries[COPIES], 1, 1, lpPageCtrl->sMaxCopyCount);
	}
    else
	lpdm->dm.dmCopies = 1;

    if (lpdm->dm.dmFields & DM_DEFAULTSOURCE)
	lpdm->dm.dmDefaultSource = GetOneProfileInResList(lpProfile, (LPSTR)szAppName,
				       lpdh, lpdm, lpModel, HE_PAPERSOURCE);

    if (lpdm->dm.dmFields & DM_PRINTQUALITY)
	{
	short		dmXRes, dmYRes;

#if 0
	dmXRes = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
			 (LPSTR) gProfileEntries[PRINTQUALITY],
			 lpdm->dm.dmPrintQuality, DMRES_HIGH, lpdh->ptMaster.x);
	if (dmYRes = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
			 (LPSTR) gProfileEntries[YRESOLUTION],
			 lpdm->dm.dmYResolution, 0, lpdh->ptMaster.y))
	    dmYRes = dmXRes;
#else
	dmXRes = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
			 (LPSTR) gProfileEntries[PRINTQUALITY],
			 0, DMRES_HIGH, lpdh->ptMaster.x);
	dmYRes = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
			 (LPSTR) gProfileEntries[YRESOLUTION],
			 0, 0, lpdh->ptMaster.y);
#endif
	if ((sIndex = CheckLegalPrintQuality(lpdh,
		    lpModel->rgoi[MD_OI_RESOLUTION], dmXRes, dmYRes)) >= 0)
	    {
	    lpdm->dx.rgindex[HE_RESOLUTION] = sIndex;
	    lpRes = (LPRESOLUTION) FarGetTableInfo(lpdh, HE_RESOLUTION, lpdm);
	    lpdm->dm.dmPrintQuality = dmXRes;
	    lpdm->dm.dmYResolution = dmYRes;
	    }
	else
	    {
	    // get the default print resolution xdpi (dmPrintQuality)
	    lpdm->dm.dmPrintQuality =
		    (lpdh->ptMaster.x / lpRes->ptTextScale.x) >> lpRes->ptScaleFac.x;
	    lpdm->dm.dmYResolution  =
		    (lpdh->ptMaster.y / lpRes->ptTextScale.y) >> lpRes->ptScaleFac.y;
	    }

	if (lpdm->dm.dmPrintQuality != lpdm->dm.dmYResolution)
	    lpdm->dm.dmFields |= DM_YRESOLUTION;
	}

    if (lpdm->dm.dmFields & DM_COLOR)
	lpdm->dm.dmColor = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
			       (LPSTR) gProfileEntries[COLOR],
			       DMCOLOR_COLOR, DMCOLOR_MONOCHROME, DMCOLOR_COLOR);
    else
	lpdm->dm.dmColor = DMCOLOR_MONOCHROME;

    if (lpdm->dm.dmFields & DM_DUPLEX)
	lpdm->dm.dmDuplex = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
				(LPSTR) gProfileEntries[DUPLEX],
				DMDUP_SIMPLEX, DMDUP_SIMPLEX, DMDUP_HORIZONTAL);
    else
	lpdm->dm.dmDuplex = DMDUP_SIMPLEX;

    if (InitTTFunc())
	{
	short	dmTT, dmTTDef;
	LPDOWNLOADINFO	lpDLI;

	// TrueType fonts are available.
	lpdm->dm.dmFields |= DM_TTOPTION;
	lpDLI = (LPDOWNLOADINFO)FarGetTableInfo(lpdh, HE_DOWNLOADINFO, lpdm);
	if (lpDLI && lpDLI->cbBitmapFontDsc == sizeof(PCLHEADER) &&
	    !(lpModel->fGeneral & MD_SERIAL) )
	    dmTTDef = DMTT_DOWNLOAD;
	else
	    dmTTDef = DMTT_BITMAP;
	if (lpProfile)
	    dmTT = GetPrivateProfileInt((LPSTR)szAppName,
					(LPSTR) gProfileEntries[TTOPTION],
					dmTTDef, lpProfile);
	else
	    dmTT = GetProfileInt((LPSTR)szAppName,
				 (LPSTR)gProfileEntries[TTOPTION], dmTTDef);
	// TT fonts in bitmap are always supported.
	if (dmTT == DMTT_BITMAP)
	    lpdm->dm.dmTTOption = dmTT;
	else
	    lpdm->dm.dmTTOption = dmTTDef;
	}

    // now, set up DRIVEREXTRA part.
    lpdm->dx.dmFieldsExtra = 0;

    // the default values for PaperDest, TextQual and PaperQual have been
    // set together with other HE_... indiceis.
    if (lpdm->dx.rgindex[HE_PAPERDEST] >= 0)
	{
	lpdm->dx.dmFieldsExtra |= DMEXTRA_DEFAULTDEST;
	lpdm->dx.dmDefaultDest = GetOneProfileInResList(lpProfile, (LPSTR)szAppName,
				     lpdh, lpdm, lpModel, HE_PAPERDEST);
	}
    if (lpdm->dx.rgindex[HE_TEXTQUAL] >= 0)
	{
	lpdm->dx.dmFieldsExtra |= DMEXTRA_TEXTQUALITY;
	lpdm->dx.dmTextQuality = GetOneProfileInResList(lpProfile, (LPSTR)szAppName,
				     lpdh, lpdm, lpModel, HE_TEXTQUAL);
	}
    if (lpdm->dx.rgindex[HE_PAPERQUALITY] >= 0)
	{
	lpdm->dx.dmFieldsExtra |= DMEXTRA_PAPERQUALITY;
	lpdm->dx.dmPaperQuality = GetOneProfileInResList(lpProfile, (LPSTR)szAppName,
				      lpdh, lpdm, lpModel, HE_PAPERQUALITY);
	}
    if ((lpdm->dm.dmFields & DM_PAPERSIZE) &&
	CheckLegalResValue(lpdh, lpModel, HE_PAPERSIZE, DMPAPER_USER) >= 0)
	{
	POINT ptMinSize, ptMaxSize;

	lpdm->dx.dmFieldsExtra |= DMEXTRA_USERSIZE;
	sTmp = IsUSA() ? DMUNIT_HUNDREDTHINCH : DMUNIT_TENTHMM;
	lpdm->dx.dmSizeUnit = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
			(LPSTR)szSizeUnit, sTmp, DMUNIT_FIRST, DMUNIT_LAST);

	// get the paper width/length from profile, which is in 0.1 mm units.
	GetMinPaperSize(lpdh, lpModel, (LPPOINT)&ptMinSize, DMUNIT_TENTHMM);
	GetMaxPaperSize(lpdh, lpModel, (LPPOINT)&ptMaxSize, DMUNIT_TENTHMM);
	lpdm->dm.dmPaperWidth =
	    GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
				 (LPSTR) gProfileEntries[PAPERWIDTH],
				 ptMinSize.x, ptMinSize.x, ptMaxSize.x);
	lpdm->dm.dmPaperLength =
	    GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
				 (LPSTR) gProfileEntries[PAPERLENGTH],
				 ptMinSize.y, ptMinSize.y, ptMaxSize.y);

	if (lpdm->dm.dmPaperSize == DMPAPER_USER)
	    lpdm->dm.dmFields = lpdm->dm.dmFields |
				    (DM_PAPERWIDTH | DM_PAPERLENGTH);
	}
    // get dithering brush selected
    lpdm->dx.dmFieldsExtra |= DMEXTRA_BRUSH;
    lpdm->dx.dmBrush = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
	    (LPSTR)szBrush, lpRes->iDitherBrush, RES_DB_NONE, RES_DB_LINEART);

    // get Intensity correction value
    lpdm->dx.dmFieldsExtra |= DMEXTRA_INTENSITY;
    lpdm->dx.dmIntensity = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
	    (LPSTR)szIntensity, DEF_INTENSITY, MIN_INTENSITY, MAX_INTENSITY);

    lpdm->dx.dmFieldsExtra |= DMEXTRA_BAND;
    lpdm->dx.dmBand = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
			  (LPSTR)szBand, DMBAND_MAX, DMBAND_SMALL, DMBAND_MAX);

    // get memory configuration data.
    lpdm->dx.dmFieldsExtra |= DMEXTRA_MEMORY;
    // By GPC spec, the second integer in the pair is the real memory size.
    if (*((LPINT)(lpHeap + lpModel->rgoi[MD_OI_MEMCONFIG])))
	sTmp = *((LPINT)(lpHeap + lpModel->rgoi[MD_OI_MEMCONFIG]) + 1);
    else
	sTmp = 0;
    lpdm->dx.dmMemory = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
			    (LPSTR)szMemory, sTmp, 0, MAX_MEMORY);

    lpdm->dx.dmMemRes = GetOneProfileInRange(lpProfile, (LPSTR)szAppName,
			    (LPSTR)szMemReserve, 0, - MAX_MEMORY, MAX_MEMORY);
    // default: no DIB.
    lpdm->dx.dmDIB = 0;

    // initialize font cartridge information.
    if (lpModel->sCartSlots <= 0)
	// do not support font cartridges.
	lpdm->dx.dmNumCarts = -1;
    else
	{
	char szCartName[SHORT_STRING_LENGTH];

	lpdm->dx.dmFieldsExtra |= DMEXTRA_CARTRIDGE;
	lpdm->dx.dmNumCarts =
	    GetOneProfileInRange(lpProfile, (LPSTR)szAppName, (LPSTR)szNumCarts,
			     0, 0, min(lpModel->sCartSlots, MAXCART));

	lstrcpy((LPSTR)szCartName, szCartridge);
	sTmp = lstrlen((LPSTR)szCartridge);
	for (i = 0; i < lpdm->dx.dmNumCarts; i++)
	    {
	    itoa((LPSTR)&szCartName[sTmp], i + 1);
	    // rgFontCarts[i] could be id's of external cartridges.
	    lpdm->dx.rgFontCarts[i] =
		GetOneProfileInRange(lpProfile, (LPSTR)szAppName, (LPSTR)szCartName,
				     0, 0, 0x7FFF);
	    }
	}

    // kept the device mode on <printer,port>
    SetEnvironment((LPSTR)szAppName, (LPSTR) lpdm, sizeof(EXTDEVMODE));
    UnlockResource(hResTabs);

    return TRUE;
}

//-----------------------------------------------------------------------------
// Function: ModifyDeviceMode(LPDM, LPDM, HANDLE)
//
// Action:
//	    Synchronize the two given extended device modes. Verify
//	    that the specified values are valid for the given model.
//
// Side Effect:
//		The content pointed by "lpdm" is modified.
//----------------------------------------------------------------------------

VOID NEAR PASCAL ModifyDeviceMode(lpdm, lpdmIn, hResTabs)
LPDM   lpdm;	  // long pointer to the device mode to be modified.
LPDM   lpdmIn;	  // long pointer to the input device mode (partial).
HANDLE hResTabs;
{
    DWORD dwCommonFields;
    LPDH lpdh;		// long pointer to the device header table
    LPMODELDATA lpModel;
    short sIndex;

#if 0
    CorelDraw 2.01 makes a call w/o filling in this field ...
    // DEVMODE before version 3.0 does not have "dmFields".
    if (lpdmIn->dm.dmSpecVersion < 0x300)
	return;
#endif

    // extract the common fields and check for each potential field.
    // Note that the app doesn't understand DRIVEREXTRA part, but it
    // could get new values via calling AdvancedSetUpDialog().

    // do not modify
    if (!(lpdh = (LPDH)LockResource(hResTabs)))
	return;

    lpModel = (LPMODELDATA)FarGetTableInfo(lpdh, HE_MODELDATA, lpdm);

    // first, examine the standard DEVMODE part.

    dwCommonFields = lpdm->dm.dmFields & lpdmIn->dm.dmFields;

    if (dwCommonFields & DM_ORIENTATION)
	if (lpdmIn->dm.dmOrientation == DMORIENT_PORTRAIT ||
	    lpdmIn->dm.dmOrientation == DMORIENT_LANDSCAPE)
	    lpdm->dm.dmOrientation = lpdmIn->dm.dmOrientation;

    if (dwCommonFields & DM_PAPERSIZE)
	if ((sIndex = CheckLegalResValue(lpdh, lpModel, HE_PAPERSIZE,
					 lpdmIn->dm.dmPaperSize)) >= 0)
	    {
	    POINT ptMinSize, ptMaxSize;

	    lpdm->dm.dmPaperSize = lpdmIn->dm.dmPaperSize;
	    lpdm->dx.rgindex[HE_PAPERSIZE] = sIndex;

	    if (lpdmIn->dm.dmPaperSize == DMPAPER_USER &&
		(lpdmIn->dm.dmFields & DM_PAPERWIDTH) &&
		(lpdmIn->dm.dmFields & DM_PAPERLENGTH))
		{
		lpdm->dm.dmFields |= (DM_PAPERWIDTH | DM_PAPERLENGTH);
		GetMinPaperSize(lpdh, lpModel, &ptMinSize, DMUNIT_TENTHMM);
		GetMaxPaperSize(lpdh, lpModel, &ptMaxSize, DMUNIT_TENTHMM);
		if (lpdmIn->dm.dmPaperWidth < ptMinSize.x)
		    lpdm->dm.dmPaperWidth = ptMinSize.x;
		else if (lpdmIn->dm.dmPaperWidth > ptMaxSize.x)
		    lpdm->dm.dmPaperWidth = ptMaxSize.x;
		else
		    lpdm->dm.dmPaperWidth = lpdmIn->dm.dmPaperWidth;

		if (lpdmIn->dm.dmPaperLength < ptMinSize.y)
		    lpdm->dm.dmPaperLength = ptMinSize.y;
		else if (lpdmIn->dm.dmPaperLength > ptMaxSize.y)
		    lpdm->dm.dmPaperLength = ptMaxSize.y;
		else
		    lpdm->dm.dmPaperLength = lpdmIn->dm.dmPaperLength;
		}
	    }

//    if (dwCommonFields & DM_SCALE)
//	      ...

    if (dwCommonFields & DM_COPIES)
	{
	LPPAGECONTROL	lpPageCtrl;

	// get the max copy count from the PageControl structure.
	lpPageCtrl = (LPPAGECONTROL)FarGetTableInfo(lpdh, HE_PAGECONTROL, lpdm);
	if (lpdmIn->dm.dmCopies > 0 && lpdmIn->dm.dmCopies <= lpPageCtrl->sMaxCopyCount)
	    lpdm->dm.dmCopies = lpdmIn->dm.dmCopies;
	}

    if (dwCommonFields & DM_DEFAULTSOURCE)
	if ((sIndex = CheckLegalResValue(lpdh, lpModel, HE_PAPERSOURCE,
					 lpdmIn->dm.dmDefaultSource)) >= 0)
	    {
	    lpdm->dm.dmDefaultSource = lpdmIn->dm.dmDefaultSource;
	    lpdm->dx.rgindex[HE_PAPERSOURCE] = sIndex;
	    };

    if (dwCommonFields & DM_PRINTQUALITY)
	{
	// to accomodate old apps which don't set dm.dmYResolution, try again
	// without dmYResolution if the first time failed.
	// This makes unidrv backward-compatible.
	if (dwCommonFields & DM_YRESOLUTION)
	    sIndex = CheckLegalPrintQuality(lpdh, lpModel->rgoi[MD_OI_RESOLUTION],
			 lpdmIn->dm.dmPrintQuality, lpdmIn->dm.dmYResolution);
	else
	    sIndex = -1;

	if (sIndex < 0)
	    sIndex = CheckLegalPrintQuality(lpdh, lpModel->rgoi[MD_OI_RESOLUTION],
					    lpdmIn->dm.dmPrintQuality, 0);
	if (sIndex >= 0)
	    {
	    LPRESOLUTION    lpRes;

	    lpdm->dm.dmPrintQuality = lpdmIn->dm.dmPrintQuality;
	    lpdm->dx.rgindex[HE_RESOLUTION] = sIndex;
	    if (dwCommonFields & DM_YRESOLUTION)
		{
		lpRes = (LPRESOLUTION)FarGetTableInfo(lpdh, HE_RESOLUTION, lpdm);
		lpdm->dm.dmYResolution	= (lpdh->ptMaster.y / lpRes->ptTextScale.y)
					      >> lpRes->ptScaleFac.y;
		}
	    }
	}

    if (dwCommonFields & DM_COLOR)
	if (lpdmIn->dm.dmColor == DMCOLOR_MONOCHROME ||
	    lpdmIn->dm.dmColor == DMCOLOR_COLOR)
	    lpdm->dm.dmColor = lpdmIn->dm.dmColor;

    if (dwCommonFields & DM_DUPLEX)
	if (lpdmIn->dm.dmDuplex == DMDUP_SIMPLEX ||
	    lpdmIn->dm.dmDuplex == DMDUP_VERTICAL ||
	    lpdmIn->dm.dmDuplex == DMDUP_HORIZONTAL)
	    lpdm->dm.dmDuplex = lpdmIn->dm.dmDuplex;

    if (dwCommonFields & DM_TTOPTION)
	if (lpdmIn->dm.dmTTOption == DMTT_BITMAP)
	    lpdm->dm.dmTTOption = lpdmIn->dm.dmTTOption;
	else if (lpdmIn->dm.dmTTOption == DMTT_DOWNLOAD)
	    {
	    LPDOWNLOADINFO  lpDLI;

	    lpDLI = (LPDOWNLOADINFO)FarGetTableInfo(lpdh, HE_DOWNLOADINFO, lpdm);
	    if (lpDLI && lpDLI->cbBitmapFontDsc == sizeof(PCLHEADER) &&
		!(lpModel->fGeneral & MD_SERIAL) )
		lpdm->dm.dmTTOption = lpdmIn->dm.dmTTOption;
	    }

    // next, examine the driver-specific DRIVEREXTRA part

    if (lpdmIn->dm.dmDriverExtra == sizeof(DRIVEREXTRA) &&
	lpdmIn->dm.dmDriverVersion == UNIDRVVERSION)
	{
	WORD	wCommonFieldsExtra;

	wCommonFieldsExtra = lpdm->dx.dmFieldsExtra & lpdmIn->dx.dmFieldsExtra;

	if (wCommonFieldsExtra & DMEXTRA_DEFAULTDEST)
	    if ((sIndex = CheckLegalResValue(lpdh, lpModel, HE_PAPERDEST,
					     lpdmIn->dx.dmDefaultDest)) >= 0)
		{
		lpdm->dx.dmDefaultDest = lpdmIn->dx.dmDefaultDest;
		lpdm->dx.rgindex[HE_PAPERDEST] = sIndex;
		};

	if (wCommonFieldsExtra & DMEXTRA_TEXTQUALITY)
	    if ((sIndex = CheckLegalResValue(lpdh, lpModel, HE_TEXTQUAL,
					     lpdmIn->dx.dmTextQuality)) >= 0)
		{
		lpdm->dx.dmTextQuality = lpdmIn->dx.dmTextQuality;
		lpdm->dx.rgindex[HE_TEXTQUAL] = sIndex;
		}

	if (wCommonFieldsExtra & DMEXTRA_PAPERQUALITY)
	    if ((sIndex = CheckLegalResValue(lpdh, lpModel, HE_PAPERQUALITY,
					     lpdmIn->dx.dmPaperQuality)) >= 0)
		{
		lpdm->dx.dmPaperQuality = lpdmIn->dx.dmPaperQuality;
		lpdm->dx.rgindex[HE_PAPERQUALITY] = sIndex;
		};
#if 0
    // there is no way for an app to modify this field.
	if (wCommonFieldsExtra & DMEXTRA_USERSIZE)
	    if (lpdmIn->dx.dmSizeUnit >= DMUNIT_FIRST &&
		lpdmIn->dx.dmSizeUnit <= DMUNIT_LAST)
		lpdm->dx.dmSizeUnit = lpdmIn->dx.dmSizeUnit;
#endif
	if (wCommonFieldsExtra & DMEXTRA_BRUSH)
	    if (lpdmIn->dx.dmBrush >= RES_DB_NONE &&
		lpdmIn->dx.dmBrush <= RES_DB_LINEART)
		lpdm->dx.dmBrush = lpdmIn->dx.dmBrush;

	if (wCommonFieldsExtra & DMEXTRA_INTENSITY)
	    if (lpdmIn->dx.dmIntensity >= MIN_INTENSITY &&
		lpdmIn->dx.dmIntensity <= MAX_INTENSITY)
		lpdm->dx.dmIntensity = lpdmIn->dx.dmIntensity;

#ifdef BAND_SELECTION
	if (wCommonFieldsExtra & DMEXTRA_BAND)
	    if (lpdmIn->dx.dmBand == DMBAND_SMALL ||
		lpdmIn->dx.dmBand == DMBAND_MAX)
		lpdm->dx.dmBand = lpdmIn->dx.dmBand;
#endif

#if 0
	// there is no way for an app to modify dx.dmMemory and dx.dmMemRes.
	if (wCommonFieldsExtra & DMEXTRA_MEMORY)
	    {
	    if (lpdmIn->dx.dmMemory >= 0)
		lpdm->dx.dmMemory = lpdmIn->dx.dmMemory;
	    lpdm->dx.dmMemRes = lpdmIn->dx.dmMemRes;
	    }
#endif
	// there is no way for the app to change dx.dmDIB !

#if 0
	// there is no way for an app to modify this field.
	if (wCommonFieldsExtra & DMEXTRA_CARTRIDGE)
	    if (lpdmIn->dx.dmNumCarts <= lpModel->sCartSlots)
		{
		lpdm->dx.dmNumCarts = lpdmIn->dx.dmNumCarts;
		if (lpdmIn->dx.dmNumCarts > 0)
		    {
		    short   i;

		    for (i = 0; i < lpdmIn->dx.dmNumCarts; i++)
			lpdm->dx.rgFontCarts[i] = lpdmIn->dx.rgFontCarts[i];
		    }
		}
#endif
	// rgindex[] array has been set up when checking each fields.
	// Some entries remain intact, such as HE_PAGECONTROL, etc..
	}

    //SetEnvironment(lpdm->dm.dmDeviceName, (LPSTR) lpdm, sizeof(EXTDEVMODE));
    UnlockResource(hResTabs);
}

//--------------------------------------------------------------------------
// Function: UpdateOneProfile(short, PSTR, LPSTR, LPSTR)
//
// Action:
//	    This function updates the given entry under the given
//	    application. If the given profile name is null, look
//	    for the entry in WIN.INI instead.
//
// Side Effects:
//	    The specified profile or WIN.INI is modified.
//----------------------------------------------------------------------------

VOID FAR PASCAL UpdateOneProfile(sID, szEntryName, lpAppName, lpProfile)
short sID;	    // id (integer) value for the entry
LPSTR szEntryName;   // name of the entry
LPSTR lpAppName;    // long pointer to the application name
LPSTR lpProfile;    // long pointer to the profile name
{
    char szBuffer[MAX_STRING_LENGTH];

    itoa(szBuffer, sID);

    if (lpProfile == (LPSTR)NULL)
	// write to WIN.INI
	WriteProfileString(lpAppName, szEntryName, (LPSTR)szBuffer);
    else
	// write to the given profile
	WritePrivateProfileString(lpAppName, szEntryName, (LPSTR)szBuffer,
				  lpProfile);
}

//--------------------------------------------------------------------------
// Function: UpdateProfile(LPSTR, LPDM, LPDM, LPSTR)
//
// Action:
//	    Update the given profile for the given device based on
//	    the given device mode structure.
//
// Side Effects:
//	    The given profile is modified.
//----------------------------------------------------------------------------

VOID NEAR PASCAL UpdateProfile(lpProfile, lpdm, lpdmOld, lpPort)
LPSTR lpProfile;    // long pointer to the profile name
LPDM lpdm;	    // long pointer to the new device mode structure
LPDM lpdmOld;	     // long pointer to the old device mode structure
LPSTR	lpPort;
{
    int i;
    LPINT lpValue, lpOldValue;
    char szAppName[MAX_STRING_LENGTH];

    lstrcpy(szAppName, lpdm->dm.dmDeviceName);
    MakeAppName(szAppName, lpPort, sizeof(szAppName));

    // WARNING:
    // The following piece of code depends on the structure of DEVMODE,
    // i.e. the order of its fields must corresponding to that in
    // "gDMFields[]" and "gProfileEntries[]".
    //
    lpValue = (LPINT) &(lpdm->dm.dmOrientation);
    lpOldValue = (LPINT) &(lpdmOld->dm.dmOrientation);
    for (i = 0; i < MAX_DM_ENTRIES; i++, lpValue++, lpOldValue++)
	if ((lpdm->dm.dmFields & gDMFields[i]) && *lpValue != *lpOldValue)
	    UpdateOneProfile(*lpValue, (LPSTR)gProfileEntries[i],
			     (LPSTR)szAppName, lpProfile);

    // update values in DRIVEREXTRA part.

    if ((lpdm->dx.dmFieldsExtra & DMEXTRA_DEFAULTDEST) &&
	lpdm->dx.dmDefaultDest != lpdmOld->dx.dmDefaultDest)
	UpdateOneProfile(lpdm->dx.dmDefaultDest, (LPSTR)gProfileEntries[PAPERDEST],
			     (LPSTR)szAppName, lpProfile);

    if ((lpdm->dx.dmFieldsExtra & DMEXTRA_TEXTQUALITY) &&
	lpdm->dx.dmTextQuality != lpdmOld->dx.dmTextQuality)
	UpdateOneProfile(lpdm->dx.dmTextQuality, (LPSTR)gProfileEntries[TEXTQUALITY],
			     (LPSTR)szAppName, lpProfile);

    if ((lpdm->dx.dmFieldsExtra & DMEXTRA_PAPERQUALITY) &&
	lpdm->dx.dmPaperQuality != lpdmOld->dx.dmPaperQuality)
	UpdateOneProfile(lpdm->dx.dmPaperQuality, (LPSTR)gProfileEntries[PAPERQUALITY],
			     (LPSTR)szAppName, lpProfile);

    if ((lpdm->dx.dmFieldsExtra & DMEXTRA_USERSIZE) &&
	lpdm->dx.dmSizeUnit != lpdmOld->dx.dmSizeUnit)
	UpdateOneProfile(lpdm->dx.dmSizeUnit, (LPSTR)szSizeUnit,
			     (LPSTR)szAppName, lpProfile);

    if ((lpdm->dx.dmFieldsExtra & DMEXTRA_BRUSH) &&
	lpdm->dx.dmBrush != lpdmOld->dx.dmBrush)
	UpdateOneProfile(lpdm->dx.dmBrush, (LPSTR)szBrush, (LPSTR)szAppName,
			 lpProfile);

    if ((lpdm->dx.dmFieldsExtra & DMEXTRA_INTENSITY) &&
	lpdm->dx.dmIntensity != lpdmOld->dx.dmIntensity)
	UpdateOneProfile(lpdm->dx.dmIntensity, (LPSTR)szIntensity,
			 (LPSTR)szAppName, lpProfile);

#ifdef BAND_SELECTION
    if ((lpdm->dx.dmFieldsExtra & DMEXTRA_BAND) &&
	lpdm->dx.dmBand != lpdmOld->dx.dmBand)
	UpdateOneProfile(lpdm->dx.dmBand, (LPSTR)szBand, (LPSTR)szAppName, lpProfile);
#endif

    if (lpdm->dx.dmFieldsExtra & DMEXTRA_MEMORY)
	{
	if (lpdm->dx.dmMemory != lpdmOld->dx.dmMemory)
	    UpdateOneProfile(lpdm->dx.dmMemory, (LPSTR)szMemory,
			     (LPSTR)szAppName, lpProfile);
#if 0
	// "MemReserve" has turned into a WIN.INI switch. Apps can't change
	// it.
	if (lpdm->dx.dmMemRes != lpdmOld->dx.dmMemRes)
	    UpdateOneProfile(lpdm->dx.dmMemRes, (LPSTR)szMemReserve,
			     (LPSTR)szAppName, lpProfile);
#endif
	}
    // no update for dmDIB !

    if (lpdm->dx.dmFieldsExtra & DMEXTRA_CARTRIDGE)
	{
	if (lpdm->dx.dmNumCarts != lpdmOld->dx.dmNumCarts)
	    UpdateOneProfile(lpdm->dx.dmNumCarts, (LPSTR)szNumCarts,
			     (LPSTR)szAppName, lpProfile);
	if (lpdm->dx.dmNumCarts > 0)
	    {
	    short   len;
	    char    szCartName[SHORT_STRING_LENGTH];

	    lstrcpy((LPSTR)szCartName, szCartridge);
	    len = lstrlen((LPSTR)szCartridge);
	    for (i = 0; i < lpdm->dx.dmNumCarts; i++)
		if (lpdm->dx.rgFontCarts[i] != lpdmOld->dx.rgFontCarts[i])
		    {
		    itoa((LPSTR)&szCartName[len], i + 1);
		    UpdateOneProfile(lpdm->dx.rgFontCarts[i], (LPSTR)szCartName,
				     (LPSTR)szAppName, lpProfile);
		    }

	    }
	}
}

//------------------------------*isValidUnidrvVersion*------------------------
//  Version check mini-driver data.  This version of unidrv only supports
//  mini-driver verison 1 and 0.  Future mini-drivers will require updated
//  unidrv.
//  History:  LinS 1/24/92 Wrote it.
//----------------------------------------------------------------------------

BOOL FAR PASCAL IsValidUnidrvVersion(hUnidrv, hResTabs)
HANDLE hUnidrv;
HANDLE hResTabs;
{
    LPDH    lpdh;
    WORD    vUnidrv;
    short   retval;

    if (!(lpdh = (LPDH)LockResource(hResTabs)))
	return FALSE;

    vUnidrv = lpdh->wVersion & 0xff00;
    UnlockResource(hResTabs);

    if (vUnidrv !=  0x0100 && vUnidrv != 0x0000)
	{
	PrintMsg(hUnidrv, 0, IDS_MSG_VERSIONCHECK, 0, MB_OK);
	return FALSE;
	}

    return TRUE;
}


//------------------------------*isUSA*---------------------------------------
//  Read win.ini and return country code
//
//  Note that if a country was set up, it will have a valid nonzero country
//  code.
//
//  This version of the function returns TRUE for ANY Western-hemisphere
//  country  (USA, CANADA, any area with dial code beginning with 5:
//  5n, 5nn)
//----------------------------------------------------------------------------

BOOL NEAR PASCAL isUSA()
    {
    int iCountry;

    iCountry = GetProfileInt((LPSTR)"intl", (LPSTR)"icountry", USA_COUNTRYCODE);
    switch(iCountry)
	{
	case 0:				// string was there but 0
	case USA_COUNTRYCODE:		// DEFINED in COUNTRY.H
	case FRCAN_COUNTRYCODE:
		return TRUE;

	default:
		if (((iCountry >= 50) && (iCountry < 60)) ||
		    ((iCountry >= 500) && (iCountry < 600)))
		    return TRUE;
		else
		    return FALSE;
	}

    }	// isUSA()


#if 0
BOOL NEAR PASCAL IsCountryUSA()
{
    char szBuffer[MAX_COUNTRY_NAME];

    GetProfileString("intl", "sCountry", "United States", szBuffer, MAX_COUNTRY_NAME);
    return (!lstrcmp(szBuffer, "United States") ||
	    !lstrcmp(szBuffer, "U.S.A.") || !lstrcmp(szBuffer, "USA") ||
	    !lstrcmp(szBuffer, "United States of America") );
}
#endif
