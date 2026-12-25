//-----------------------------------------------------------------------------
// File Name: DMdlg.c
//
// This file contains functions related to device mode dialog box,
// user-defined paper size dialog box and user-defined margins dialog
// box.
//
// It references following global variables set in "devmode.c":
//	HANDLE	gInstUnidrv;
//	HANDLE	gInstMiniDrv;
//	HANDLE	ghResTabs;
//	EXTDEVMODE  gDevMode;
//
//  Call-back functions defined in this segment are:
//	DevModeDlgProc(HWND, unsigned, WORD, LONG);	exported @201
//	PageSizeDlgProc(HWND, unsigned, WORD, LONG);	exported @202
//	AboutDlgProc(HWND, unsugned, WORD, LONG);	exported @203
//	UserMarginDlgProc(HWND, unsigned, WORD, LONG);	exported @204
//
// In addition, this segment makes references to:
//	CheckRadioButton(HWND, int, int, int);
//	DialogBox(HANDLE, LPSTR, HWND, FARPROC);
//	EndDialog(HWND, WORD);
//	FreeResource(HANDLE);
//	GetDlgItemInt(HWND, int, LPBOOL, BOOL);
//	LoadResource(HANDLE, HANDLE);
//	LockResource(HANDLE);
//	LoadString(HANDLE, unsigned, LPSTR, int);
//	SendDlgItemMessage(HWND, int, unsigned, WORD, long);
//	SendMessage(HWND, WORD, WORD, LONG);
//	UnlockResource(HANDLE);
//
// Create:	05/15/90    (seperated from old "devmode.c")
// Modify:
//	    09/06/90 upgrade to the new spec.
//----------------------------------------------------------------------------

#include "generic.h"
#include "version.h"

#ifdef UNIHELP
#define INC_CARTRIDGE	0x0001
#define INC_FONT	0x0002
#define INC_MEMORY	0x0004
#define INC_COPIES	0x0008
#endif

#define MAX_EXT_CARTS	100	    // maximum # of external cartridges allowed

extern char	  gszPortName[MAX_STRING_LENGTH];
extern WORD wHelpMessage;

//--------------------------------------------------------------------------
// Function: GetHelpFileName(HANDLE, LPSTR, int)
//
// Action:
//	    extract the given driver's help file.
//-------------------------------------------------------------------------
VOID FAR PASCAL GetHelpFileName(hInstMiniDrv, lpDest, nBufMax)
HANDLE hInstMiniDrv;	// handle to the mini driver
LPSTR  lpDest;		// place to hold the help file name
int nBufMax;
{
    if (GetModuleFileName(hInstMiniDrv, lpDest, nBufMax))
	{
	// replace the extension .DRV by .HLP
	while (*lpDest)
	    lpDest++;
	lpDest = lpDest - 3;
	Copy(lpDest, "HLP", 3);
	}
}

//--------------------------------------------------------------------------
// Function: SetOrientation(HWND, short)
//
// Action:
//	    This function displays the orientation radio buttons and
//	    the icon as specified.
//
// Input:
//	    a handle to the dialog box and the id of the radio button
//	    to be checked.
//	    Also, reference "gInstUnidrv".
//
// Output:
//	    the display of orientation is changed to whatever specified.
//
// Assumptions:
//	    The control id's for "Portrait" and "Landscape" are contiguous.
//--------------------------------------------------------------------------

VOID NEAR PASCAL SetOrientation(hDlg, sID)
HWND hDlg;	// handle to the dialog box which contains orien. control
short sID;	 // id # of the radio button to be selected.
{
    HICON hIcon;

    CheckRadioButton(hDlg, IDD_PORTRAIT, IDD_LANDSCAPE, sID);
    // display the corresponding icon.
    hIcon = LoadIcon(gInstUnidrv,
		     sID == IDD_PORTRAIT ? (LPSTR)ICO_PORTRAIT : (LPSTR)ICO_LANDSCAPE);
    if (IsVer31())
	SendDlgItemMessage(hDlg, IDD_ORIENT_ICON, STM_SETICON, (WORD)hIcon, 0L);
    else
	SetDlgItemText(hDlg, IDD_ORIENT_ICON, MAKEINTRESOURCE(hIcon));
}

//--------------------------------------------------------------------------
// Function: LoadResourceStr(short, short, short, LPSTR, int)
//
// Action:
//	    Load a resource string either from Unidrv or from the mini driver
//	    depending the value of the given ID.
//
// Input:
//	    "sIDSoffset" + "sID": string resource id if using "Unidrv".
//	    "sLim": boundary of "Unidrv" and the mini driver.
//	    "szBuffer": a string template. Storage already allocated.
//	    "nBufMax": the template's maximum length.
//	    Also, reference "gInstUnidrv" and "gInstMiniDrv".
//
// Output:
//	    "szBuffer" is filled with either the resource string or
//	    an error message if the id is not valid.
//---------------------------------------------------------------------------

VOID NEAR PASCAL LoadResourceStr(sIDSoffset, sID, sLim, szBuffer, nBufMax)
short sIDSoffset, sID, sLim;
LPSTR szBuffer;
int nBufMax;
{
    int nDefined;
    char szTmpBuf[MAX_STRING_LENGTH];

    nDefined = sID < sLim ?
		LoadString(gInstUnidrv, sIDSoffset + sID, szBuffer, nBufMax):
		LoadString(gInstMiniDrv, sID, (LPSTR)szBuffer, nBufMax);
    if (!nDefined)
	{
	LoadString(gInstUnidrv, IDS_MSG_UNDEFINEDID, szTmpBuf, sizeof(szTmpBuf));
	WriteMsgStr((LPSTR)szBuffer, (LPSTR)szTmpBuf, sID);
	}
}

//---------------------------------------------------------------------------
// Function: WriteResolutionStr(LPSTR, LPSTR, short, short, WORD)
//
// Action:
//	    format a resolution string using the given parameters.
//
// Input:
//	    - "lpDest": a string template to hold the result. Its storage
//			has been already allocated.
//	    - "lpFormat": a string containing at most two "%d" substrings.
//			Could be empty.
//	    - "sXSize" & "sYSize": filling values. May not be used at all.
//	    - short dbrush: dither brush type id.
//
// Output:
//	    "lpDest" is filled.
//
// Assumption:
//	    "lpFormat" is in the right format. Ex. it can't contain 3 "%d"
//	    substrings.
//---------------------------------------------------------------------------
VOID NEAR PASCAL WriteResolutionStr(lpDest, lpFormat, sXSize, sYSize, fBrush)
LPSTR lpDest, lpFormat;
short sXSize, sYSize;
WORD fBrush;
{
    LPSTR lpStrHead;

    // save the string head
    lpStrHead = lpDest;

    // scan for the first possible parameter.
    while ((*lpDest = *lpFormat++) && *lpDest != '%')
	lpDest++;
    // replace "%d", if any, by sXsize.
    if (*lpDest == '%')
	{
	lpFormat++;
	itoa(lpDest, sXSize);
	// look for the new end in 'lpDest'.
	while (*lpDest != '\0')
	    lpDest++;
	// scan for the second possible parameter in the format.
	while ((*lpDest = *lpFormat++) && *lpDest != '%')
	    lpDest++;
	// replace "%d", if any, by sYsize.
	if (*lpDest == '%')
	    {
	    lpFormat++;
	    itoa(lpDest, sYSize);
	    // look for the new end in 'lpDest'.
	    while (*lpDest != '\0')
		lpDest++;
	    // copy over the rest of the format string.
	    while (*lpDest++ = *lpFormat++);
	    }
	}
}

//--------------------------------------------------------------------------
// Function: SetUpComboBox(HWND, short, LPDH, LPDM)
//
// Action:
//	    This function displays the required combo box based on the given
//	    resource.
//
// Input:
//	    "hDlg": the handle to the dialog box;
//	    "sHEindex": HE_... index of the resource.
//	    "lpdh": long pointer to the mini driver's.
//	    "lpdm": long pointer to the current EXTDEVMODE.
//
// Output:
//	    The combo box is displayed.
//--------------------------------------------------------------------------

VOID FAR PASCAL SetUpComboBox(hDlg, sHEindex, lpdh, lpdm)
HWND hDlg;	    // handle to the dialog box containing the control.
short sHEindex;      // id # of the combo box control
LPDH lpdh;	    // long pointer to the device header table
LPDM lpdm;
{
    HWND hCtrl; // handle to a control in the dialog box.
    LPMODELDATA lpModelData;
    LPINT lpIndex;
    char szBuffer[SHORT_STRING_LENGTH];
    char szResolution[SHORT_STRING_LENGTH];
    LPSTR lp;	// long pointer to a resource structure
    short i;
    short oi, curIndex;
    short sIDSoffset, sLimit;

    hCtrl = GetDlgItem(hDlg, ID_CONTROL + sHEindex);

    // reset combo box before display (06/27/90)
    SendMessage(hCtrl, CB_RESETCONTENT, 0, 0L);

    lpModelData = (LPMODELDATA)FarGetTableInfo(lpdh, HE_MODELDATA, lpdm);
    // we know this is MD_OI_... type index
    oi = lpModelData->rgoi[gConstMap[sHEindex].nIndex];
    sIDSoffset = (int)gConstMap[sHEindex].sIDSoffset;
    sLimit = (int)gConstMap[sHEindex].nUserLimit;

    // get the pointer into the heap.
    lpIndex = (LPINT) ((LPSTR)lpdh + lpdh->loHeap + oi);
    for (i = 0; lpIndex[i] != 0; i++)
	{
	if (lpIndex[i] - 1 == lpdm->dx.rgindex[sHEindex])
	    curIndex = i;
	if (lp = FarGetTableInfo(lpdh, sHEindex, (LPDM)(LONG)(lpIndex[i] - 1)))
	    if (sHEindex == HE_RESOLUTION)
		{
		LoadResourceStr(sIDSoffset, ((LPRESOLUTION)lp)->sIDS, sLimit,
				(LPSTR)szBuffer, sizeof(szBuffer));
		WriteResolutionStr((LPSTR)szResolution, (LPSTR)szBuffer,
			       (lpdh->ptMaster.x / ((LPRESOLUTION)lp)->ptTextScale.x)
				   >> ((LPRESOLUTION)lp)->ptScaleFac.x,
			       (lpdh->ptMaster.y / ((LPRESOLUTION)lp)->ptTextScale.y)
				   >> ((LPRESOLUTION)lp)->ptScaleFac.y,
			       ((LPRESOLUTION)lp)->iDitherBrush
			      );
		SendMessage(hCtrl, CB_INSERTSTRING, i, (LONG)(LPSTR)szResolution);
		}
	    else
		{
		// ASSUME: 'sID' is the second field in the structure of
		//  PaperSize, PaperSource, PaperDest, TextQuality.
		//
		LoadResourceStr(sIDSoffset, *((LPINT)lp + 1), sLimit,
				(LPSTR)szBuffer, sizeof(szBuffer));
		SendMessage(hCtrl, CB_INSERTSTRING, i, (LONG)(LPSTR)szBuffer);
		}
	}
    SendMessage(hCtrl, CB_SETCURSEL, curIndex, 0L);
}

//--------------------------------------------------------------------------
// Function: SetUpNullComboBox(HWND, short)
//
// Action:
//	    This function sets up given combo box with one entry:
//	    "Non-Applicable".
//
// Input:
//	    "hDlg": the handle to the dialog box;
//
// Output:
//	    The combo box is displayed with only one entry: "Non-Applicable".
//--------------------------------------------------------------------------

VOID FAR PASCAL SetUpNullComboBox(hDlg, sHEindex)
HWND hDlg;	    // handle to the dialog box containing the control.
short sHEindex;
{
    char szBuffer[SHORT_STRING_LENGTH];

    // By definition, ID_CONTROL + sHEindex is the combo box control id.

    // reset combo box before display.
    SendDlgItemMessage(hDlg, ID_CONTROL + sHEindex, CB_RESETCONTENT, 0, 0L);

    LoadString(gInstUnidrv, IDS_MSG_NONAPPL, (LPSTR)szBuffer, sizeof(szBuffer));
    SendDlgItemMessage(hDlg, ID_CONTROL + sHEindex, CB_INSERTSTRING, 0,
		       (LONG)(LPSTR)szBuffer);
    SendDlgItemMessage(hDlg, ID_CONTROL + sHEindex, CB_SETCURSEL, 0, 0L);
}

//--------------------------------------------------------------------------
//  Function: GetMemDisplayStr(LPMEMMAP, int, LPSTR)
//
//  Action: retrieve the corresponding memory display string. Return TRUE
//	    if the operation is successful.
//
//--------------------------------------------------------------------------

BOOL NEAR PASCAL GetMemDisplayStr(lpMemMap, nValue, lpOutStr)
LPMEMMAP    lpMemMap;
int	nValue;
LPSTR	lpOutStr;   // buffer to hold the display string.
{
    short   i;

    for (i = 0; lpMemMap[i].sMemKB != 0; i++)
	if (lpMemMap[i].sMemKB == nValue)
	    {
	    lstrcpy(lpOutStr, (LPSTR)lpMemMap[i].szMemStr);
	    return TRUE;
	    }
    return FALSE;
}

//--------------------------------------------------------------------------
// Function: SetUpMemoryComboBox(HWND, LPDH, LPDM)
//
// Action: display the memory configuration combo box. Return TRUE
//  if the combo box is displayed. Otherwise, return FALSE.
//--------------------------------------------------------------------------

BOOL NEAR PASCAL SetUpMemoryComboBox(hDlg, lpdm, lpMemConfig)
HWND	 hDlg;		// handle to the dialog box containing the control.
LPDM	 lpdm;
LPINT	 lpMemConfig;	// null-terminated list of memory config value pairs.
			// By GPC spec, the first int is the display value.
{
    char    szBuffer[SHORT_STRING_LENGTH];
    short   i, curIndex;
    HANDLE  hResMap;
    LPMEMMAP  lpMemMap;

    if (*lpMemConfig == 0)
	{
	DestroyWindow(GetDlgItem(hDlg, IDD_MEMORY_LABEL));
	DestroyWindow(GetDlgItem(hDlg, IDD_MEMORY));
	return FALSE;
	}

    // load the memory mapping array from the resource.
    hResMap = LoadResource(gInstUnidrv,
		  FindResource(gInstUnidrv, MAKEINTRESOURCE(1), RT_RCDATA));
    if (!(lpMemMap = (LPMEMMAP) LockResource(hResMap)))
	{
	UnlockResource(hResMap);
	return FALSE;
	}

    // reset combo box before display.
    SendDlgItemMessage(hDlg, IDD_MEMORY, CB_RESETCONTENT, 0, 0L);

    // display the possible memory configurations
    for (i = 0, curIndex = 0; *lpMemConfig != 0; i++, lpMemConfig += 2)
	{
	if (!GetMemDisplayStr(lpMemMap, *lpMemConfig, szBuffer))
	    LoadString(gInstUnidrv, IDS_MSG_ILLEGALMEM, (LPSTR)szBuffer,
		       sizeof(szBuffer));
	SendDlgItemMessage(hDlg, IDD_MEMORY, CB_INSERTSTRING, i,
			   (LONG)(LPSTR)szBuffer);
	if (*(lpMemConfig + 1) == lpdm->dx.dmMemory)
	    curIndex = i;
	}

    SendDlgItemMessage(hDlg, IDD_MEMORY, CB_SETCURSEL, curIndex, 0L);

    UnlockResource(hResMap);

    return TRUE;
}

#ifdef PRINTER_MODELS
//--------------------------------------------------------------------------
// Function: UpdateDevModeDialog(int, HWND)
//
// Action:
//	    Update the display of the device mode dialog box based on the
//	    given model id.
//--------------------------------------------------------------------------
void NEAR PASCAL UpdateDevModeDialog(sModel, hDlg)
int sModel;
HWND hDlg;
{
    char szModelName[MAX_STRING_LENGTH];

    // check if the model has really changed.
    if (sModel - 1 == gDevMode.dx.rgindex[HE_MODELDATA])
	return;
    //gDevMode.dx.rgindex[HE_MODELDATA] = sModel - 1;
    // construct the new model name
    LoadString(gInstMiniDrv, sModel, (LPSTR)szModelName, sizeof(szModelName));
    GetDeviceMode((LPDM)&gDevMode, NULL, (LPSTR)szModelName,
		  glpProfile, ghResTabs, sModel);
    SendMessage(hDlg, WM_INITDIALOG, 0, 0L);
}
#endif

//---------------------------------------------------------------------------
// Function: DevModeDlgProc(HWND, unsigned, WORD, LONG)
//
// Action:
//	    This function handles the dialog box for configuring the
//	    current printer (paper size, orientation, etc.)
//
// References:
//	    "gDevMode", "gInstUnidrv", "gInstMiniDrv" and "ghResTabs".
//
// Side Effect:
//	    Modify "gDevMode" to reflect the user's input.
//-------------------------------------------------------------------------------

BOOL FAR PASCAL DevModeDlgProc(hDlg, dMsg, wParam, lParam)
HWND hDlg;	// handle to the dialog box
unsigned dMsg;	// message sent to the dialog box
WORD wParam;
LONG lParam;
{
    static  int iHelpIndex;
    static char rgchHelpFileName[MAX_FILE_PATHNAME];
    LPSTR lpHeap;   // long pointer to the driver's heap.
    LPDH lpdh;	    // long pointer to the driver's tables.
    LPMODELDATA lpModelData;
    LPRESOLUTION lpRes;
    LPPAPERSIZE lpPaperSize;
    LPPAPERSOURCE   lpPaperSource;
    LPSTR lp;	    // long pointer to a resource structure
    WORD i, j;
    short   sHEindex, oi;
    short   sDMindex;
    char    szBuffer[SHORT_STRING_LENGTH];
    int     nResult;
    HWND    hCtrl;
    LPFONTCART	lpFontCart;
    short   rgTempCartSels[MAXCART + 1];  // indices to cartridge display list
    LPINT   lpIndex;
    short   sNewSelCount;
    short   sIndex;		     // index to cartridge display list,i.e.
				     // (index to MD_OI_FONTCART list + 1).
    short   sNumCarts;		     // # of font cartridges selected.
    static  short   rgCartSels[MAXCART];    // indices to cartridge display list
    static  short   sIntCarts = 0;	    // total # of internal cartridges
    static  short   sExtCarts = 0;	    // total # of external cartridges
    static  short   rgExtCartID[MAX_EXT_CARTS]; // array of external cart id's
    static  int (FAR * PASCAL lpFontInstProc)(HWND,LPSTR,LPSTR,BOOL);
    WORD    wConfigFlag = 0;

    switch (dMsg)
	{
    case WM_INITDIALOG:

	lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA, (LPDM)&gDevMode);

	// load the help file name.
	if (glpdh->fGeneral & GPC_GEN_PRIVATE_HELP)
	    GetHelpFileName(gInstMiniDrv, (LPSTR)rgchHelpFileName, sizeof(rgchHelpFileName));
	else
	    lstrcpy((LPSTR)rgchHelpFileName, (LPSTR)rgchUnihelpFileName);


#ifdef PRINTER_MODELS
	// select printers within the device mode dialog.
	if (glpDevName)
	    {
	    WriteMessageStr((LPSTR)szBuffer, (LPSTR)"% --- ",
			    glpDevName);
	    lstrcat((LPSTR)szBuffer, (LPSTR)gDevMode.dm.dmDeviceName);
	    SetWindowText(hDlg, (LPSTR)szBuffer);
	    }
	else
#endif
	// set up the caption based on "gDevMode.dm.dmDeviceName".
	SetWindowText(hDlg, (LPSTR)gDevMode.dm.dmDeviceName);

	// check the appropriate orientation button.
	SetOrientation(hDlg, gDevMode.dm.dmOrientation + ID_ORIENTATION);

	// set up the combo boxes.
	// The items in the standard dlg are fixed.
	if (gDevMode.dm.dmFields & DM_PRINTQUALITY)
	    SetUpComboBox(hDlg, HE_RESOLUTION, glpdh, (LPDM)&gDevMode);
	else
	    SetUpNullComboBox(hDlg, HE_RESOLUTION);

	if (gDevMode.dm.dmFields & DM_PAPERSIZE)
	    SetUpComboBox(hDlg, HE_PAPERSIZE, glpdh, (LPDM)&gDevMode);
	else
	    SetUpNullComboBox(hDlg, HE_PAPERSIZE);

	if (gDevMode.dm.dmFields & DM_DEFAULTSOURCE)
	    SetUpComboBox(hDlg, HE_PAPERSOURCE, glpdh, (LPDM)&gDevMode);
	else
	    SetUpNullComboBox(hDlg, HE_PAPERSOURCE);

	if (SetUpMemoryComboBox(hDlg, (LPDM)&gDevMode, (LPINT)((LPSTR)glpdh +
		       glpdh->loHeap + lpModelData->rgoi[MD_OI_MEMCONFIG])))
	    {
	    // init "Reserved Memory" edit box
// LinS     SetDlgItemInt(hDlg, IDD_MEMRES, gDevMode.dx.dmMemRes, TRUE);

#ifdef UNIHELP
	    wConfigFlag |= INC_MEMORY;
#endif
	    }
	else
	    {
// LinS     DestroyWindow(GetDlgItem(hDlg, IDD_MEMRES));
// LinS     DestroyWindow(GetDlgItem(hDlg, IDD_MEMRES_LABEL));
	    }

#ifdef BAND_SELECTION
	SendDlgItemMessage(hDlg, IDD_BAND, BM_SETCHECK,
			(WORD)(gDevMode.dx.dmBand == DMBAND_SMALL? 1:0), 0L);
#endif

#ifdef PRINTER_MODELS
	// check if to display "Model..." button or not.
	if (!glpDevName)
	    DestroyWindow(GetDlgItem(hDlg, IDD_PRINTER));
#endif

	// delete "Copies" edit box if necessary.
	if (lpModelData->fGeneral & MD_COPIES)
	    {
	    // display the current # of copies
	    SetDlgItemInt(hDlg, IDD_COPIES, gDevMode.dm.dmCopies, TRUE);
#ifdef UNIHELP
	    wConfigFlag |= INC_COPIES;
#endif
	    }
	else
	    {
	    DestroyWindow(GetDlgItem(hDlg, IDD_COPIES));
	    DestroyWindow(GetDlgItem(hDlg, IDD_COPIES_LABEL));
	    }

	// display font cartridges, if any.
	//
	if (lpModelData->sCartSlots > 0)
	    {
#ifdef UNIHELP
	    wConfigFlag |= INC_CARTRIDGE;
#endif
	    // display maximum # of cartridges allowed.
	    SetDlgItemInt(hDlg, IDD_CART_MAX, lpModelData->sCartSlots, TRUE);

	    hCtrl = GetDlgItem(hDlg, IDD_CARTRIDGE);
	    SendMessage(hCtrl, LB_RESETCONTENT, 0, 0L);

	    // reset current selection indices.
	    sIndex = 0;
	    for (i = 0; i < MAXCART; i++)
		rgCartSels[i] = 0;

	    // there is always a "none" option listed first.
	    LoadString(gInstUnidrv, IDS_CART_NONE, szBuffer, sizeof(szBuffer));
	    SendMessage(hCtrl, LB_INSERTSTRING, sIndex++, (LONG)(LPSTR)szBuffer);

	    sNumCarts = gDevMode.dx.dmNumCarts;

	    // display all the internal cartridges.
	    lpIndex = (LPINT) ((LPSTR)glpdh + glpdh->loHeap +
			       lpModelData->rgoi[MD_OI_FONTCART]);
	    for (i = 0; lpIndex[i] != 0; i++)
		{
		lpFontCart = (LPFONTCART) FarGetTableInfo(glpdh, HE_FONTCART,
					      (LPDM)(LONG)(lpIndex[i] - 1));
		LoadString(gInstMiniDrv, lpFontCart->sCartNameID,
					 (LPSTR)szBuffer, sizeof(szBuffer));
		SendMessage(hCtrl, LB_INSERTSTRING, sIndex++, (LONG)(LPSTR)szBuffer);

		// check if this item is currently selected. If so, add its
		// index to 'rgCartSels[]'.
		for (j = 0; j < sNumCarts; j++)
		    if (gDevMode.dx.rgFontCarts[j] == (lpIndex[i] - 1))
			rgCartSels[j] = sIndex - 1;
		}
	    // remember the # of internal cartridges.
	    sIntCarts = sIndex - 1;

	    // display all installed external cartridges.
	    sExtCarts = ShowExternalCarts(hCtrl, (LPDM)&gDevMode, sIntCarts, 0,
			    (LPSHORT)rgExtCartID, (LPSHORT)rgCartSels);
	    HighlightCartSels(hCtrl, sNumCarts, (LPSHORT)rgCartSels);
	    }
	else
	    // no cartridge display. Hide that portion of the dialog.
	    {
	    RECT    rcCart, rcOrig;

	    GetWindowRect(GetDlgItem(hDlg, IDD_CARTBOX), &rcCart);
	    GetWindowRect(hDlg, &rcOrig);
	    MoveWindow(hDlg, rcOrig.left, rcOrig.top,
			rcOrig.right - rcOrig.left,	// x dimension
			rcCart.top - rcOrig.top,	// y dimension
			FALSE); 			// no redraw needed.
	    // disable input messages to the cartridge display
	    EnableWindow(GetDlgItem(hDlg, IDD_CARTBOX), FALSE);
	    EnableWindow(GetDlgItem(hDlg, IDD_CARTRIDGE), FALSE);
	    EnableWindow(GetDlgItem(hDlg, IDD_CART_MAX), FALSE);
	    }

	// each mini driver designates its own font installer. 03/15/91
	// Also, unidrv needs to examine the particular model in question:
	// delete "Fonts..." button if this model does not support downloading
	// soft fonts nor does it have cartridge slots.
	// Since unidrv does NOT support external fonts other than those of
	// HP/PCL, "Fonts..." button is also deleted when the model is not
	// HP/PCL compatible.
	if (!(lpFontInstProc = GetProcAddress(gInstMiniDrv, "InstallExtFonts"))
	    || !(glpdh->fTechnology & GPC_TECH_PCL4)
	    || (gDevMode.dx.rgindex[HE_DOWNLOADINFO] == -1 &&
		lpModelData->sCartSlots <= 0) )
	    DestroyWindow(GetDlgItem(hDlg, IDD_FONT));

#ifdef UNIHELP
	if (lpFontInstProc)
	    wConfigFlag |= INC_FONT;

	iHelpIndex = gDevModeHelpIndexMap[wConfigFlag];
#endif

#ifdef DIB_BRUTE
	SendDlgItemMessage(hDlg, IDD_DIB, BM_SETCHECK,
				 (WORD)gDevMode.dx.dmDIB, 0L);
#endif
	return (TRUE);

    case WM_COMMAND:
	switch (wParam)
	    {
	case IDD_PORTRAIT:
	case IDD_LANDSCAPE:
	    gDevMode.dm.dmOrientation = wParam - ID_ORIENTATION;
	    SetOrientation(hDlg, wParam);
	    return(TRUE);
	case IDD_HELP:
#ifdef UNIHELP
	    WinHelp(hDlg, (LPSTR)rgchHelpFileName, HELP_CONTEXT, iHelpIndex);
#else
	    WinHelp(hDlg, (LPSTR)rgchHelpFileName, HELP_INDEX, 0L);
#endif
	    return(TRUE);

	case IDD_ABOUT:
	    DialogBox(gInstUnidrv, "About", hDlg, (FARPROC)AboutDlgProc);
	    return(TRUE);

	case IDD_FONT:
	    {
	    int     fsVers;

	    fsVers = (*lpFontInstProc)(hDlg, (LPSTR)gDevMode.dm.dmDeviceName,
				    (LPSTR)gszPortName,
				    gDevMode.dx.rgindex[HE_DOWNLOADINFO] != -1);
	    if (fsVers > 0)
		{
		// fonts have changed
		char szFSName[MAX_STRING_LENGTH];
		LPMODELDATA lpModelData;

		lpModelData = (LPMODELDATA) FarGetTableInfo(
					    glpdh,
					    HE_MODELDATA, (LPDM)&gDevMode);
		MakeFontSumName(gInstMiniDrv, (LPDM)&gDevMode, szFSName,
				sizeof(szFSName),
				lpModelData->fGeneral & MD_ROTATE_FONT_ABLE);
		DeleteFontSum(szFSName);
		}
	    }
	    // update the cartridge list so the user can select newly
	    // installed external cartridges.
	    sExtCarts = ShowExternalCarts(GetDlgItem(hDlg, IDD_CARTRIDGE),
			    (LPDM)&gDevMode, sIntCarts, sExtCarts,
			    (LPSHORT)rgExtCartID, (LPSHORT)rgCartSels);
	    HighlightCartSels(GetDlgItem(hDlg, IDD_CARTRIDGE),
			      gDevMode.dx.dmNumCarts, (LPSHORT)rgCartSels);
	    break;

	case IDD_CARTRIDGE:
	    if (HIWORD(lParam) != LBN_SELCHANGE)
		return(FALSE);

	    sNumCarts = gDevMode.dx.dmNumCarts;
	    hCtrl = GetDlgItem(hDlg, IDD_CARTRIDGE);
	    sNewSelCount = (short) SendMessage(hCtrl, LB_GETSELCOUNT, 0, 0L);
	    SendMessage(hCtrl, LB_GETSELITEMS, MAXCART + 1, (LONG)(LPSTR)rgTempCartSels);

	    // check that the selections have really changed.
	    if ((sNumCarts == 0 && sNewSelCount == 1 && rgTempCartSels[0] == 0)
		|| (sNumCarts > 0 && sNewSelCount == sNumCarts))
		return TRUE;

	    // record the change of selections.
	    //
	    lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA, (LPDM)&gDevMode);

	    if ((sNewSelCount < sNumCarts - 1 || sNewSelCount > sNumCarts + 1)
		&& sNumCarts > 0)
		DBMSG("UNIDRV: Unexpected --- more than one selection change.\n");

	    if (sNewSelCount > sNumCarts)
		{
		// the user has added a selection.

		if (sNumCarts == 0)
		    {
		    // un-select "none".
		    SendMessage(hCtrl, LB_SETSEL, FALSE, 0L);
		    SendMessage(hCtrl, LB_GETSELITEMS, MAXCART + 1,
				       (LONG)(LPSTR)rgTempCartSels);
		    sNewSelCount--;
		    }

		// search for the newly selected item and insert its index
		// to rgCartSels[] list.
		for (i = 0; i < sNewSelCount; i++)
		    {
		    for (j = 0; j < sNumCarts; j++)
			if (rgCartSels[j] == rgTempCartSels[i])
			    break;
		    if (j == sNumCarts)
			{
			// rgTempCartSels[i] is the new selection. Add it to
			// rgCartSels[] list (at the tail).
			if (rgTempCartSels[i] == 0)
			    {
			    // The new selection is "none". Delete all
			    // existing selections and highlight "none".
			    SendMessage(hCtrl, LB_SETSEL, (WORD)FALSE, (LONG)-1);
			    SendMessage(hCtrl, LB_SETSEL, (WORD)TRUE, 0L);
			    sNumCarts = 0;
			    break;
			    }

			if (sNumCarts == lpModelData->sCartSlots)
			    {
			    // overflow. un-select the L.R.S. item.
			    SendMessage(hCtrl, LB_SETSEL, (WORD) FALSE,
					(LONG) rgCartSels[0]);
			    ShiftForwardByOne((LPSHORT)rgCartSels, sNumCarts);
			    }
			else
			    sNumCarts++;

			rgCartSels[sNumCarts - 1] = rgTempCartSels[i];

			// end the for (i = 0; ...) loop.
			break;
			}
		    }

		}
	    else
		// the user has erased a selection.
		if (sNewSelCount == 0)
		    {
		    // highlight "none" since there is no selection.
		    SendMessage(hCtrl, LB_SETSEL, FALSE, -1);
		    SendMessage(hCtrl, LB_SETSEL, TRUE, 0L);
		    sNumCarts = 0;
		    }
		else
		    {
		    // search for the erased selection.
		    for (j = 0; j < sNumCarts; j++)
			{
			for (i = 0; i < sNewSelCount; i++)
			    if (rgCartSels[j] == rgTempCartSels[i])
				break;
			if (i == sNewSelCount)
			    {
			    // rgCartSels[j] is the deleted selection.
			    // Delete it from rgCartSels[] list.
			    //
			    ShiftForwardByOne((LPSHORT)&rgCartSels[j],
					      sNumCarts - j);
			    sNumCarts--;

			    // end the for (j = 0; ...) loop.
			    break;
			    }
			}
		    }
	    // update the cartridge information in gDevMode.
	    gDevMode.dx.dmNumCarts = sNumCarts;

	    // map cartridge listbox index into FONTCART struct index
	    // (internal cartridges) or cartridge id (external cartridges).
	    lpIndex = (LPINT) ((LPSTR)glpdh + glpdh->loHeap + lpModelData->rgoi[MD_OI_FONTCART]);
	    for (i = 0; i < sNumCarts; i++)
		if (rgCartSels[i] <= sIntCarts)
		    gDevMode.dx.rgFontCarts[i] = lpIndex[rgCartSels[i] - 1] - 1;
		else	// external cartridges
		    gDevMode.dx.rgFontCarts[i] = rgExtCartID[rgCartSels[i]
							     - (sIntCarts + 1)];
	    return(TRUE);

	case IDD_OPTIONS:
	    {
	    EXTDEVMODE	dmOrig;

	    // It is assured in GlExtDeviceMode that there no other
	    // instances of "AdvancedSetUpDlg" existing at this time.

	    lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA, (LPDM)&gDevMode);

	    // save a copy of the current device mode
	    Copy((LPSTR)&dmOrig, (LPSTR)&gDevMode, sizeof(EXTDEVMODE));

	    nResult = DialogBox(gInstUnidrv,
				(LPSTR)(LONG)(gDevMode.dm.dmFields & DM_DUPLEX ?
				     DLG_ADV_SETUP_DUPLEX : DLG_ADV_SETUP),
				hDlg, (FARPROC) AdvancedSetUpDlgProc);

	    if (nResult == IDCANCEL)
		Copy((LPSTR)&gDevMode, (LPSTR)&dmOrig, sizeof(EXTDEVMODE));
	    }
	    return TRUE;

#ifdef BAND_SELECTION
	case IDD_BAND:
	    if (SendDlgItemMessage(hDlg, IDD_BAND, BM_GETCHECK, 0, 0L))
		gDevMode.dx.dmBand = DMBAND_SMALL;
	    else
		gDevMode.dx.dmBand = DMBAND_MAX;
	    return(TRUE);
#endif

#ifdef DIB_BRUTE
	case IDD_DIB:
	    if (SendDlgItemMessage(hDlg, IDD_DIB, BM_GETCHECK, 0, 0L))
		gDevMode.dx.dmDIB = 1;
	    else
		gDevMode.dx.dmDIB = 0;
	    return(TRUE);
#endif

#ifdef PRINTER_MODELS
	case IDD_PRINTER:
	    i = DialogBox(gInstUnidrv, "PrinterSelect", (HWND)hDlg,
			  (FARPROC)PrntSelectDlgProc);
	    UpdateDevModeDialog(i, hDlg);
	    return(TRUE);
#endif

	case IDD_MEMORY:
	    {
	    LPINT   lpMemConfig;

	    if (HIWORD(lParam) != CBN_SELCHANGE)
		return(FALSE);
	    i = (WORD)SendDlgItemMessage(hDlg, IDD_MEMORY, CB_GETCURSEL, 0, 0L);
	    if (i == CB_ERR)
		i = 0;
	    lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA,
							     (LPDM)&gDevMode);
	    lpMemConfig = (LPINT)((LPSTR)glpdh + glpdh->loHeap +
				  lpModelData->rgoi[MD_OI_MEMCONFIG]);
	    // the second integer in the pair is the real memory value.
	    gDevMode.dx.dmMemory = *(lpMemConfig + i * 2 + 1);
	    return(TRUE);
	    }
	case IDD_PAPERSIZE:
	case IDD_PAPERSOURCE:
	case IDD_PRINTQUALITY:
	    if (HIWORD(lParam) != CBN_SELCHANGE)
		return(FALSE);
	    i = (WORD)SendDlgItemMessage(hDlg, wParam, CB_GETCURSEL, 0, 0L);
	    if (i == CB_ERR)
		i = 0;
	    // grab the resources
	    lpHeap = (LPSTR)glpdh + glpdh->loHeap;
	    lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA, (LPDM)&gDevMode);
	    sHEindex = wParam - ID_CONTROL;
	    oi = lpModelData->rgoi[gConstMap[sHEindex].nIndex];
	    //
	    // get the corresponding struct index of the item 'i'.
	    gDevMode.dx.rgindex[sHEindex] = *(((LPINT)(lpHeap + oi)) + i) - 1;
	    if (!(lp = FarGetTableInfo(glpdh, sHEindex, (LPDM)&gDevMode)))
		return(TRUE);

	    switch (sHEindex)
	    {
	    case HE_PAPERSIZE:
		{
		gDevMode.dm.dmPaperSize = ((LPPAPERSIZE)lp)->sPaperSizeID;
		//
		// Check if dmPaperSize == DMPAPER_USER. If so, display
		// another dialog box to prompt for the paper width and length.
		//
		if (gDevMode.dm.dmPaperSize == DMPAPER_USER)
		    {
		    gDevMode.dm.dmFields |= (DM_PAPERWIDTH | DM_PAPERLENGTH);
		    DialogBox(gInstUnidrv, (LPSTR)DLG_PAPERSIZE, hDlg,
			      (FARPROC)PaperSizeDlgProc);
		    }
		else
		    gDevMode.dm.dmFields &= ~(DM_PAPERWIDTH | DM_PAPERLENGTH);

		// check if the paper size and source are compatible.
		//
		if (lpPaperSource = (LPPAPERSOURCE)FarGetTableInfo(glpdh,
				     HE_PAPERSOURCE, (LPDM)&gDevMode))
		    {
		    if (!(((LPPAPERSIZE)lp)->fPaperType &
			  lpPaperSource->fPaperType))
			PrintMsg(gInstUnidrv, 0, IDS_MSG_BADPAPERSRC, hDlg,
				 MB_ICONEXCLAMATION | MB_OK);
		    }
		//
		// check if suggest LANDSCAPE or not.
		//
		if (((LPPAPERSIZE)lp)->fGeneral & PS_SUGGEST_LNDSCP)
		    {
		     gDevMode.dm.dmOrientation = DMORIENT_LANDSCAPE;
		     SetOrientation(hDlg, IDD_LANDSCAPE);
		    }
		break;
		}
	    case HE_PAPERSOURCE:
		{
		gDevMode.dm.dmDefaultSource = ((LPPAPERSOURCE)lp)->sPaperSourceID;
		//
		// check if this bin is compatible with the current paper size.
		//
		lpPaperSize = (LPPAPERSIZE)FarGetTableInfo(glpdh, HE_PAPERSIZE,
							(LPDM)&gDevMode);
		if (!(((LPPAPERSOURCE)lp)->fPaperType & lpPaperSize->fPaperType))
		    PrintMsg(gInstUnidrv, 0, IDS_MSG_BADPAPERSIZE, hDlg,
			     MB_ICONEXCLAMATION | MB_OK);
		break;
		}
	    case HE_RESOLUTION:
		// assign xdpi & ydpi of the chosen resolution.
		gDevMode.dm.dmPrintQuality =
		    (glpdh->ptMaster.x / ((LPRESOLUTION)lp)->ptTextScale.x)
			>> ((LPRESOLUTION)lp)->ptScaleFac.x;
		gDevMode.dm.dmYResolution =
		    (glpdh->ptMaster.y / ((LPRESOLUTION)lp)->ptTextScale.y)
			>> ((LPRESOLUTION)lp)->ptScaleFac.y;

		// still using the default
		gDevMode.dx.dmBrush = ((LPRESOLUTION)lp)->iDitherBrush;

#if 0
		// no need to check: color check-box has been moved to
		// another dialog. (10/21/90)
		//
		// check if need to enable/disable color check box.
		//
		if (gDevMode.dm.dmFields & DM_COLOR)
		    if (((LPRESOLUTION)lp)->fDump & RES_DM_COLOR)
			{
			EnableWindow(GetDlgItem(hDlg, IDD_COLOR), TRUE);
			SendDlgItemMessage(hDlg, IDD_COLOR, BM_SETCHECK,
				(WORD)(gDevMode.dm.dmColor == DMCOLOR_COLOR? 1:0), 0L);
			}
		    else
			{
			SendDlgItemMessage(hDlg, IDD_COLOR, BM_SETCHECK, (WORD)0, 0L);
			EnableWindow(GetDlgItem(hDlg, IDD_COLOR), FALSE);
			};
#endif
		break;
	    }
	    return(TRUE);

	case IDOK:
	    {
	    BOOL    bOK;
	    int     nTmp;

	    lpPaperSize = (LPPAPERSIZE)FarGetTableInfo(glpdh,
				       HE_PAPERSIZE, (LPDM)&gDevMode);
	    lpPaperSource = (LPPAPERSOURCE)FarGetTableInfo(glpdh,
				       HE_PAPERSOURCE, (LPDM)&gDevMode);
	    lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh,
				       HE_MODELDATA, (LPDM)&gDevMode);

	    // check if the paper size and source are compatible.
	    if (lpPaperSource)
		{
		if (!(lpPaperSize->fPaperType & lpPaperSource->fPaperType))
		    {
		    PrintMsg(gInstUnidrv, 0, IDS_MSG_MISMATCHSIZESRC, hDlg,
			     MB_ICONSTOP | MB_OK);
		    return(TRUE);
		    }
		}
	    if (gDevMode.dm.dmPaperSize == DMPAPER_USER &&
		!CheckPrintableRegion(hDlg, glpdh, (LPDM)&gDevMode))
		{
		return(TRUE);
		}
	    // check if suggest LANDSCAPE or not.
	    if ((lpPaperSize->fGeneral & PS_SUGGEST_LNDSCP) &&
		gDevMode.dm.dmOrientation == DMORIENT_PORTRAIT)
		{
		nTmp = PrintMsg(gInstUnidrv, 0, IDS_MSG_QUERYLANDSCAPE, hDlg,
				  MB_ICONEXCLAMATION | MB_YESNO);
		if (nTmp == IDYES)
		    {
		    gDevMode.dm.dmOrientation = DMORIENT_LANDSCAPE;
		    SetOrientation(hDlg, IDD_LANDSCAPE);
		    }
		}

	    // pick up the # of copies requested, if appropriate.
	    if (lpModelData->fGeneral & MD_COPIES)
		{
		LPPAGECONTROL lpPageControl;

		lpPageControl = (LPPAGECONTROL)FarGetTableInfo(glpdh,
				    HE_PAGECONTROL, (LPDM)&gDevMode);
		nTmp = GetDlgItemInt(hDlg, IDD_COPIES, &bOK, FALSE);
		if (bOK)
		    {
#if 0
		    // make sure 'nTmp' is in the right range.
		    if (nTmp > lpPageControl->sMaxCopyCount)
			nTmp = lpPageControl->sMaxCopyCount;
		    if (nTmp < 1)
			nTmp = 1;
#endif
		    gDevMode.dm.dmCopies = nTmp;
		    }
		}
#if 0
	    // pick up the memory reserve value, if appropriate.
	    if (*(LPINT)((LPSTR)glpdh + glpdh->loHeap + lpModelData->rgoi[MD_OI_MEMCONFIG]))
		{
		nTmp = (int) GetDlgItemInt(hDlg, IDD_MEMRES, &bOK, TRUE);
		if (bOK)
		    gDevMode.dx.dmMemRes = nTmp;
		}
#endif
	    }
	    // fall through CANCEL case to close the dialog box.
	case IDCANCEL:
	    EndDialog(hDlg, wParam);
	    return(TRUE);

	default:
	    return (FALSE);
	}
    case WM_DESTROY:
	WinHelp(hDlg, (LPSTR)rgchHelpFileName, HELP_QUIT, 0L);
    default:
	if (dMsg == wHelpMessage)
	    {
#ifdef UNIHELP
	    WinHelp(hDlg, (LPSTR)rgchHelpFileName, HELP_CONTEXT, iHelpIndex);
#else
	    WinHelp(hDlg, (LPSTR)rgchHelpFileName, HELP_INDEX, 0L);
#endif
	    return(TRUE);
	    }
	else
	    return (FALSE);   /* didn't process the message */
    }
}

//--------------------------------------------------------------------------
// Function: GetOneUserPaperSize(HWND, int, short, short, unsigned)
//
// Action:
//	    This function extracts the required paper dimension (X or Y)
//	    value from the given dialog control and check if it is valid.
//	    It returns the dimension size (in the current unit) if it's
//	    valid. Otherwise it returns -1.
//
// Reference:
//	    gInstUnidrv.
//
//-------------------------------------------------------------------------------
short NEAR PASCAL GetOneUserPaperSize(hDlg, nDlgItemID, sMin, sMax,
				      nOutOfRangeMsgID)
HWND	hDlg;	      // handle to the dialog box.
int	nDlgItemID;   // id of the edit-control interested.
short	sMin, sMax;   // the dimension limit in the current measure unit.
unsigned nOutOfRangeMsgID;
{
    BOOL bOK;
    unsigned nSize;

    nSize = GetDlgItemInt(hDlg, nDlgItemID, &bOK, FALSE);
    // check if the user input is legal
    if (bOK && nSize >= sMin && nSize <= sMax)
	return(nSize);
    else
	{
	char szCap[SHORT_STRING_LENGTH];
	char szText[MAX_STRING_LENGTH];

	LoadString(gInstUnidrv, IDS_MSG_USERSIZE, (LPSTR)szCap, sizeof(szCap));
	LoadString(gInstUnidrv, nOutOfRangeMsgID, (LPSTR)szText, sizeof(szText));
	MessageBox(hDlg, (LPSTR)szText, (LPSTR)szCap, MB_ICONSTOP | MB_OK);
	return(-1);
	}
}

//---------------------------------------------------------------------------
// Function: PaperSizeDlgProc(HWND, unsigned, WORD, LONG)
//
// Action:
//	    This function handles the dialog box for specifying
//	    user-defined paper size.
//
// Reference:
//	    ghResTabs, gDevMode.
//
// Side Effect:
//	    Modify "gDevMode" to reflect the user's input.
//-------------------------------------------------------------------------------

BOOL FAR PASCAL PaperSizeDlgProc(hDlg, dMsg, wParam, lParam)
HWND hDlg;	// handle to the dialog box
unsigned dMsg;	// message sent to the dialog box
WORD wParam;
LONG lParam;
{
    LPMODELDATA lpModelData;
    short sWidth, sLength; // user-defined paper size in current measure unit.
    POINT ptMinSize, ptMaxSize;
    static short sLastSizeUnit; // used to get around a Win3.0 bug (infinite
				// loop when displaying a message box in
				// response to clicking a radio button).

    switch (dMsg)
    {
    case WM_INITDIALOG:
	// set up the caption: gDevMode.dm.dmDeviceName
	//SetWindowText(hDlg, (LPSTR)gDevMode.dm.dmDeviceName);

	// check the proper unit radio button.
	CheckRadioButton(hDlg, IDD_TENTHMM, IDD_HUNDREDTHINCH,
			 gDevMode.dx.dmSizeUnit + IDD_UNIT_OFFSET);
	lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA, (LPDM)&gDevMode);

	// display the min/max paper sizes.
	GetMinPaperSize(glpdh, lpModelData, &ptMinSize, gDevMode.dx.dmSizeUnit);
	GetMaxPaperSize(glpdh, lpModelData, &ptMaxSize, gDevMode.dx.dmSizeUnit);

	SetDlgItemInt(hDlg, IDD_MAXWIDTH, ptMaxSize.x, TRUE);
	SetDlgItemInt(hDlg, IDD_MAXLENGTH, ptMaxSize.y, TRUE);
	SetDlgItemInt(hDlg, IDD_MINWIDTH, ptMinSize.x, TRUE);
	SetDlgItemInt(hDlg, IDD_MINLENGTH, ptMinSize.y, TRUE);

	// display the current user-defined paper size
	if (gDevMode.dx.dmSizeUnit == DMUNIT_TENTHMM)
	    {
	    SetDlgItemInt(hDlg, IDD_PAPERWIDTH, gDevMode.dm.dmPaperWidth, TRUE);
	    SetDlgItemInt(hDlg, IDD_PAPERLENGTH,gDevMode.dm.dmPaperLength, TRUE);
	    }
	else
	    {
	    // convert the size from 0.1 mm to 0.01 inch.
	    SetDlgItemInt(hDlg, IDD_PAPERWIDTH,
			  MetricToBritish(gDevMode.dm.dmPaperWidth), TRUE);
	    SetDlgItemInt(hDlg, IDD_PAPERLENGTH,
			  MetricToBritish(gDevMode.dm.dmPaperLength), TRUE);
	    }
	return (TRUE);

    case WM_COMMAND:
	switch (wParam)
	{
	case IDD_TENTHMM:
	case IDD_HUNDREDTHINCH:
	    // if the unit hasn't really changed since last time, do nothing.
	    if (wParam == IDD_UNIT_OFFSET + sLastSizeUnit)
		{
		// get out of the infinite loop and resume to normal.
		sLastSizeUnit = gDevMode.dx.dmSizeUnit;
		return(TRUE);
		}
	    // Otherwise, retain what the user has specified in the old unit.
	    lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA, (LPDM)&gDevMode);

	    GetMinPaperSize(glpdh, lpModelData, &ptMinSize, gDevMode.dx.dmSizeUnit);
	    GetMaxPaperSize(glpdh, lpModelData, &ptMaxSize, gDevMode.dx.dmSizeUnit);

	    sLastSizeUnit = wParam - IDD_UNIT_OFFSET;

	    if ((sWidth = GetOneUserPaperSize(hDlg, IDD_PAPERWIDTH,
				ptMinSize.x, ptMaxSize.x, IDS_MSG_WIDTHTOOBIG))
		  == -1 ||
		(sLength = GetOneUserPaperSize(hDlg, IDD_PAPERLENGTH,
				ptMinSize.y, ptMaxSize.y, IDS_MSG_LENGTHTOOBIG))
		  == -1)
		{
		return(TRUE);
		}
	    // re-display everything in the new measure unit.
	    gDevMode.dx.dmSizeUnit = wParam - IDD_UNIT_OFFSET;
	    CheckRadioButton(hDlg, IDD_TENTHMM, IDD_HUNDREDTHINCH, wParam);
	    GetMinPaperSize(glpdh, lpModelData, &ptMinSize, gDevMode.dx.dmSizeUnit);
	    GetMaxPaperSize(glpdh, lpModelData, &ptMaxSize, gDevMode.dx.dmSizeUnit);
	    SetDlgItemInt(hDlg, IDD_MAXWIDTH, ptMaxSize.x, TRUE);
	    SetDlgItemInt(hDlg, IDD_MAXLENGTH, ptMaxSize.y, TRUE);
	    SetDlgItemInt(hDlg, IDD_MINWIDTH, ptMinSize.x, TRUE);
	    SetDlgItemInt(hDlg, IDD_MINLENGTH, ptMinSize.y, TRUE);

	    // display the current user-defined paper size.
	    // NOTE: we know for sure that the unit has changed.
	    if (gDevMode.dx.dmSizeUnit == DMUNIT_TENTHMM)
		{
		// convert from 0.01 inch units to 0.1 mm units.
		SetDlgItemInt(hDlg, IDD_PAPERWIDTH, BritishToMetric(sWidth), TRUE);
		SetDlgItemInt(hDlg, IDD_PAPERLENGTH, BritishToMetric(sLength), TRUE);
		}
	    else
		{
		// convert the size from 0.1 mm to 0.01 inch.
		SetDlgItemInt(hDlg, IDD_PAPERWIDTH, MetricToBritish(sWidth), TRUE);
		SetDlgItemInt(hDlg, IDD_PAPERLENGTH, MetricToBritish(sLength), TRUE);
		}
	    return(TRUE);

	case IDOK:
	    // get the user-specified values and check if they are valid.
	    lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA, (LPDM)&gDevMode);

	    GetMinPaperSize(glpdh, lpModelData, &ptMinSize, gDevMode.dx.dmSizeUnit);
	    GetMaxPaperSize(glpdh, lpModelData, &ptMaxSize, gDevMode.dx.dmSizeUnit);
	    if ((sWidth = GetOneUserPaperSize(hDlg, IDD_PAPERWIDTH,
				ptMinSize.x, ptMaxSize.x, IDS_MSG_WIDTHTOOBIG))
		  == -1 ||
		(sLength = GetOneUserPaperSize(hDlg, IDD_PAPERLENGTH,
				ptMinSize.y, ptMaxSize.y, IDS_MSG_LENGTHTOOBIG))
		  == -1)
		{
		return(TRUE);
		}
	    // convert the width and length measure into 0.1mm unit,
	    // if necessary.
	    if (gDevMode.dx.dmSizeUnit != DMUNIT_TENTHMM)
		{
		gDevMode.dm.dmPaperWidth = BritishToMetric(sWidth);
		gDevMode.dm.dmPaperLength = BritishToMetric(sLength);
		}
	    else
		{
		gDevMode.dm.dmPaperWidth = sWidth;
		gDevMode.dm.dmPaperLength = sLength;
		}
	    if (!CheckPrintableRegion(hDlg, glpdh, (LPDM)&gDevMode))
		{
		return(TRUE);
		}
	    // everything is OK.
	    // fall through the IDCANCEL case.
	case IDCANCEL:
	    EndDialog(hDlg, wParam);
	    return(TRUE);

	default:
	    return (FALSE);
	}
    default:
	return (FALSE);   /* didn't process the message */
    }
}

//---------------------------------------------------------------------------
// Function: UserMarginDlgProc(HWND, unsigned, WORD, LONG)
//
// Action:
//	    This function handles the dialog box for specifying
//	    user-defined paper margins.
//
// Reference:
//	    ghResTabs, gDevMode.
//
// Side Effect:
//	    Modify "gDevMode" to reflect the user's input.
//
// Modify:
//	    09/05/90 eliminated. No longer allow user to specify margins
//		via device mode dialog box. Instead, do it through the appl.
//-------------------------------------------------------------------------------

BOOL FAR PASCAL UserMarginDlgProc(hDlg, dMsg, wParam, lParam)
HWND hDlg;	// handle to the dialog box
unsigned dMsg;	// message sent to the dialog box
WORD wParam;
LONG lParam;
{
    return(FALSE);
}

//---------------------------------------------------------------------------
// Function: AboutDlgProc(HWND, unsigned, WORD, LONG)
//
// Action:
//	    This function handles the dialog box for displaying
//	    "About" information.
//
// Side Effect:
//	    none.
//-------------------------------------------------------------------------------

BOOL FAR PASCAL AboutDlgProc(hDlg, dMsg, wParam, lParam)
HWND hDlg;	// handle to the dialog box
unsigned dMsg;	// message sent to the dialog box
WORD wParam;
LONG lParam;
{
    switch (dMsg)
	{
    case WM_INITDIALOG:
	{
	char	szVerNum[16];
	short	i;

	// display unidrv build number
	SetDlgItemText(hDlg, IDD_UNIVER, VERSION);

	// display current printer name
	SetDlgItemText(hDlg, IDD_MINIDRV, gDevMode.dm.dmDeviceName);

	// display current mini driver version number
	Copy(szVerNum, "V. ", 4);
	i = 3;
	i += itoa(&szVerNum[i], (int) HIBYTE(glpdh->wVersion));
	szVerNum[i++] = '.';
	i += itoa(&szVerNum[i], (int) LOBYTE(glpdh->wVersion));
	szVerNum[i] = '\0';

	SetDlgItemText(hDlg, IDD_MINIVER, szVerNum);
	return TRUE;
	}
    case WM_COMMAND:
	EndDialog(hDlg, IDOK);
	return(TRUE);
    default:
	return(FALSE);
	}
}

//---------------------------------------------------------------------------
// Function: PrntSelectDlgProc(HWND, unsigned, WORD, LONG)
//
// Action:
//	    This function handles the dialog box for selecting
//	    a printer from the list provided by the driver.
//
// Side Effect:
//	    Modify "win.ini" to add new printers.
//-------------------------------------------------------------------------------

BOOL FAR PASCAL PrntSelectDlgProc(hDlg, dMsg, wParam, lParam)
HWND hDlg;	// handle to the dialog box
unsigned dMsg;	// message sent to the dialog box
WORD wParam;
LONG lParam;
{
#ifdef PRINTER_MODELS
    short i;
    char szBuffer[MAX_STRING_LENGTH];
    HWND hCtrl;

    switch (dMsg)
    {
    case WM_INITDIALOG:

	hCtrl = GetDlgItem(hDlg, IDD_PRINTER);
	// integers 1 to 256 are reserved in every mini driver for the name id's
	// of the models supported by that mini driver.
	for (i=1; i<=256; i++)
	    {
	    // if "LoadString()" fails, then there is no more ID's for models.
	    if(!LoadString(gInstMiniDrv, i, (LPSTR)szBuffer, sizeof(szBuffer)))
		break;
	    SendMessage(hCtrl, LB_INSERTSTRING, i-1, (LONG)(LPSTR)szBuffer);
	    }
	SendMessage(hCtrl, LB_SETCURSEL, gDevMode.dx.rgindex[HE_MODELDATA], 0L);
	return (TRUE);
    case WM_COMMAND:
	switch (wParam)
	{
	case IDOK:
	    i = (WORD)SendDlgItemMessage(hDlg, IDD_PRINTER, LB_GETCURSEL,
					 0, 0L);
	    if (i == CB_ERR)
		i = 0;
	    UpdateOneProfile(i+1, (LPSTR)szPrinter, glpDevName, glpProfile);
	    EndDialog(hDlg, i+1);
	    return(TRUE);

	case IDCANCEL:
	    EndDialog(hDlg, gDevMode.dx.rgindex[HE_MODELDATA] + 1);
	    return(TRUE);
	default:
	    return (FALSE);
	}
    default:
	return (FALSE);   /* didn't process the message */
    }
#endif
    return (FALSE);
}

//---------------------------- *ShiftForwardByOne* --------------------------
// Action: shift the integers forward (to the lower-address)  by one slot.
//
//----------------------------------------------------------------------------

VOID NEAR PASCAL ShiftForwardByOne(lpInt, sMax)
LPSHORT lpInt;
short	sMax;
{
    short i;

    for (i = 1; i < sMax; i++)
	lpInt[i-1] = lpInt[i];
}

//------------------------------*HighlightCartSels*-----------------------------
// Action:  highlight cartridge list box (handle: 'hCtrl') items indexed by
//	    the integer array 'rgCartSels'.
//------------------------------------------------------------------------------

VOID NEAR PASCAL HighlightCartSels(hCtrl, sNumCarts, rgCartSels)
HWND	hCtrl;
short	sNumCarts;	// total # of selections
LPSHORT rgCartSels;	// array of selection indices.
{
    int     i, j;

    // First, clear out all the selections for precaution.
    // If there is no cartridge selected, highlight "none" which
    // is always the first item.
    SendMessage(hCtrl, LB_SETSEL, FALSE, (LONG) -1);
    if (sNumCarts == 0)
	{
	i = 0;
	SendMessage(hCtrl, LB_SETSEL, TRUE, 0L);
	}
    else
	{
	i = rgCartSels[0];
	for (j = 0; j < sNumCarts; j++)
	    {
	    SendMessage(hCtrl, LB_SETSEL, TRUE, (LONG)rgCartSels[j]);
	    if (i > rgCartSels[j])
		i = rgCartSels[j];
	    }
	}
    // show the first selection at the top of the list box.
    SendMessage(hCtrl, LB_SETTOPINDEX, (WORD)i, NULL);
}

//-------------------------*ShowExternalCarts*-----------------------------------
// Action: show all installed external cartridges by reading the win.ini
//	   profile information written out by the soft font installer.
//	   Note that a selected cartridge may have been deleted by the user
//	   (via the font installer). Also, if the user is very "messy", the
//	   existing font cartridges' id may have been changed. In that case,
//	   the cartridge become unselected automatically.
//	   This function returns the current # of external cartridges.
//	   In any case, we assume that no two cartridges can have the same
//	   id. Experiments with the HP/PCL font installer seem to prove this.
//
//-----------------------------------------------------------------------------

short NEAR PASCAL ShowExternalCarts(hCtrl, lpdm, sIntCarts, sExtCarts,
				    rgExtCartID, rgCartSels)
HWND	hCtrl;			// handle to the cartridge list box
LPDM	lpdm;			// current device mode
short	sIntCarts, sExtCarts;	// original # of internal/external carts
LPSHORT rgExtCartID;		// array of external cart id's in the order
				// as they are currently displayed.
LPSHORT rgCartSels;		// array of listbox indices of currently
				// selected cartridges.
{
    short   sIndex;	    // next available listbox spot.
    short   i, count;
    HANDLE  hWinCart;
    char    szPCMFile[MAX_FILE_PATHNAME];
    char    szCartName[SHORT_STRING_LENGTH];
    int     hPCMFile;
    short    id;	    // cartridge id
    PCMHEADER	pcmHeader;
    short   sNumCarts = lpdm->dx.dmNumCarts;

    // erase all external cartridges from the listbox & reset rgExtCartID
    for (i = 0, sIndex = sIntCarts + 1; i < sExtCarts; i++)
	{
	SendMessage(hCtrl, LB_DELETESTRING, sIndex, NULL);
	rgExtCartID[i] = 0;
	}

    // read from profile and display all external cartridges.
    if (!(hWinCart = GetWinCartHandle()))
	return 0;

    for (count = 0, sIndex = sIntCarts + 1;
	 (id = NextWinCart(hWinCart, szPCMFile, sizeof(szPCMFile))) > 0; )
	{
	// open the PCM file and extract the cartridge name
	if ((hPCMFile = _lopen(szPCMFile, OF_READ | OF_SHARE_DENY_WRITE)) < 0)
	    continue;
	if (_lread(hPCMFile, (LPSTR)&pcmHeader, sizeof(PCMHEADER)) != sizeof(PCMHEADER))
	    continue;
	if (_llseek(hPCMFile, pcmHeader.pcmTitle, 0) < 0)
	    continue;

	// read the cartridge name, assuming its length is less than 256.
	_lread(hPCMFile, szCartName, sizeof(szCartName));
	if (lstrlen(szCartName) == 0)
	    continue;
	_lclose(hPCMFile);

	SendMessage(hCtrl, LB_INSERTSTRING, sIndex++, (LONG)(LPSTR)szCartName);
	rgExtCartID[count++] = id;

	// check if this cartridge is currently selected. If so, update its
	// index in 'rgCartSels[]'. Use a negative value indicating it has
	// been updated. Will be restored before exiting this routine.
	for (i = 0; i < sNumCarts; i++)
	    if (lpdm->dx.rgFontCarts[i] == id)
		rgCartSels[i] = - (sIndex - 1);
	}
    EndWinSF(hWinCart);

    // check if any selected cartridge has been deleted. Restore listbox
    // indices as well.
    for (i = 0; i < sNumCarts; i++)
	if (rgCartSels[i] < 0)
	    // external cartridge (its listbox index has been updated)
	    rgCartSels[i] = - rgCartSels[i];
	else if (rgCartSels[i] > sIntCarts)
	    {
	    // external cartridge (has been deleted by the user)

	    // Delete it from rgCartSels[] list and update devmode struct.
	    ShiftForwardByOne((LPSHORT)&(rgCartSels[i]), sNumCarts - i);
	    ShiftForwardByOne((LPSHORT)&(lpdm->dx.rgFontCarts[i]), sNumCarts - i);
	    (lpdm->dx.dmNumCarts)--;
	    }
	else
	    // internal cartridges. Nothing to be done here.
	    ;

    return count;
}

//---------------------------------------------------------------------------
// Function: PageErrDlgProc(HWND, unsigned, WORD, LONG)
//
// Action:
//	    This function presents page error summary
//
// Reference:
//
// History: LinS	7/01/91     Wrote it.
//
//-------------------------------------------------------------------------------

BOOL FAR PASCAL PageErrDlgProc(hDlg, dMsg, wParam, lParam)
HWND hDlg;	// handle to the dialog box
unsigned dMsg;	// message sent to the dialog box
WORD wParam;
LONG lParam;
{
    char    szBuf[CCHMAXBUF];
    char    szBuf2[CCHMAXBUF];
    LPDV    lpdv;
    short   sIndex;
    short   sMaxIndex;
    LPHEAP  lpHeap;
    LPPAGEERR	lpPageErr;
    HANDLE  hCtrl;

    lpdv = (LPDV) lParam;
    lpHeap = &lpdv->hpTextOut;

    switch (dMsg)
    {
    case WM_INITDIALOG:

	// set up the caption: gDevMode.dm.dmDeviceName
	if (!GlobalGetAtomName(lpdv->aDeviceName, (LPSTR)szBuf, sizeof(szBuf)))
	    return -1;
	SetWindowText(hDlg, (LPSTR)szBuf);

	lpPageErr = (LPPAGEERR) GlobalLock(lpHeap->hHeap);
	sMaxIndex = lpHeap->oHeap / sizeof(PAGEERR);
	hCtrl = GetDlgItem(hDlg, IDD_PAGEERR);
	for (sIndex = 0; sIndex < sMaxIndex; sIndex++)
	    {
	    LoadString(lpdv->hUnidrv, GetPageErrMsgId(lpPageErr->fErrMode), (LPSTR)szBuf, sizeof(szBuf));
	    WriteMsgStr(szBuf2, szBuf, lpPageErr->iPage);
	    SendMessage(hCtrl, LB_INSERTSTRING, sIndex, (LONG)(LPSTR)szBuf2);
	    lpPageErr++;
	    }
	GlobalUnlock(lpHeap->hHeap);
	return TRUE;

    case WM_COMMAND:
	if (wParam == IDOK)
	    {
	    EndDialog(hDlg, wParam);
	    return TRUE;
	    }
	// fall through, return false
    default:
	return FALSE;
    }
}

//---------------------------*GetErrMsgId*-------------------------------------
// Input:  lpdv->fErrMode can have the following bits set:
//	   ERR_RECOVERABLE     ==> by resetting the printer or by printing
//				   TT in bitmap this page can be printed.
//	   ERR_BMPTT	       ==> A second attempt was made to print this
//				   page by putting TT in bitmap, but still failed.
//	   ERR_OVER_FONT       ==> Too many fonts are used on this page.
//	   ERR_OVER_MEM        ==> Not enough printer memory
//
// Created: LinS	7/01/91
//----------------------------------------------------------------------------

short NEAR PASCAL GetPageErrMsgId(fMode)
WORD fMode;
{
    short id;

    if (fMode & (ERR_OVER_FONT_USE | ERR_OVER_JOB_LIMIT))
	id = IDS_MSG_WRN_OVER_FONT;
    else
	id = IDS_MSG_WRN_OUT_OF_MEM;

    if (!(fMode & ERR_RECOVERABLE))
	id += 2;

    if (fMode & ERR_DUP)
	id += 4;

    return id;
}

// this routine is added in order to reduce the stack frame size of
// ShowExternalCarts().
//
HANDLE	NEAR PASCAL GetWinCartHandle()
{
    char    szAppName[MAX_STRING_LENGTH];
    LPMODELDATA lpModelData;

    // compose the application name
    GetShortModuleName(gInstMiniDrv, szAppName, sizeof(szAppName));
#ifdef LEGACY_BUG
    // hardcode PCL driver name in order to satisfy both apps using
    // [HPPCL,<port>] section (such as some font packages) and
    // apps containing buggy special code for HPPCL printers
    // (such as Legacy).	07/17/91
    lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA, (LPDM)&gDevMode);
    if ((glpdh->fTechnology & GPC_TECH_PCL4) &&
	!(lpModelData->fGeneral & MD_SERIAL))
	lstrcpy(szAppName, "HPPCL");
#endif

    MakeAppName(szAppName, gszPortName, sizeof(szAppName));

    return InitWinSF(szAppName);
}

//---------------------*CheckPrintableRegion*----------------------------------
// Action: return TRUE if the current printable region is valid, i.e.
//	    greater than zero. Otherwise, display the error message and
//	    return FALSE.
//-----------------------------------------------------------------------------
BOOL NEAR PASCAL CheckPrintableRegion(hDlg, lpdh, lpdm)
HWND	hDlg;
LPDH	lpdh;
LPDM	lpdm;
{
    PAPERFORMAT pf;

    GetPaperFormat((LPPF)&pf, lpdm, lpdh);
    if (pf.ptRes.x <= 0 || pf.ptRes.y <= 0)
	{
	PrintMsg(gInstUnidrv, 0, IDS_MSG_NOPRINTABLE, hDlg, MB_ICONSTOP | MB_OK);
	return FALSE;
	}
    else
	return TRUE;
}
