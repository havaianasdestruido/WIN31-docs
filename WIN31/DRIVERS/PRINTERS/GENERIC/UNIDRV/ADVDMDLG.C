//------------------------------------------------------------------------------
//  File Name:	AdvDMDlg.c
//
//  This file contains 1 entry point:
//	GlAdvancedSetUpDialog() 	   exported to Mini Drivers @93
//
//  It displays the advanced device settings and allow the user to modify
//  them. These settings are driver-specific.
//
// Create:	10/18/90 ZhanW
//-----------------------------------------------------------------------------

#include "generic.h"

#ifdef UNIHELP
#define INC_DUPLEX	0x0001
#define INC_TEXTQUAL	0x0002
#define INC_COLOR	0x0004
#define INC_PAPERQUAL	0x0008
#define INC_TT		0x0010
#endif

extern FARPROC lpfnFilterProc;
extern FARPROC lpfnNextHook;
extern WORD wHelpMessage;

//----------------------*GlAdvancedSetUpDialog*----------------------------
// Action: display driver-specific settings and allow the user to modify
//	    them.
//
// History: ZhanW    WroteIt
//	    LinS     12/11/91
//		     use glpdh.  Check for LockResource failure.
//----------------------------------------------------------------------------
LONG FAR PASCAL GlAdvancedSetUpDialog(hWnd, hInstMiniDrv, lpdmIn, lpdmOut)
HWND	hWnd;
HANDLE	hInstMiniDrv;	// handle of the driver module
LPDM	lpdmIn; 	// initial device settings
LPDM	lpdmOut;	// final device settings
{
    HANDLE  hInstUnidrv;
    HANDLE  hResTabs;
    //static BOOL bDlgBusy = FALSE;   // flag to enforce that only one such
				    // dialog may exist at any time.
    char szMessageBuffer[MAX_STRING_LENGTH];
    int    nResult;
    LPMODELDATA lpModelData;

    if (!lpdmIn || !lpdmOut || lpdmIn->dm.dmSpecVersion < 0x300)
	return(-1);

    // check if a dialog already exists. If so, reports the error.
    hInstUnidrv = GetModuleHandle((LPSTR)rgchModuleName);
    if (gDlgBusy)
	{
	PrintMsg(hInstUnidrv, 0, IDS_MSG_DIALOGBUSY, hWnd, MB_ICONSTOP | MB_OK);
	return(-1);
	}
    else
	{
	gDlgBusy = TRUE;
	glpDevName = (LPSTR)lpdmIn->dm.dmDeviceName;
	}

    // load the mini driver resources.
    if (!(hResTabs = LoadData(hInstMiniDrv, 1, RC_TABLES)))
	return(-1);

    if (!IsValidUnidrvVersion(hInstUnidrv, hResTabs))
	return -1;

    // set up global variables to be used by the device mode dialog.
    Copy((LPSTR)&gDevMode, (LPSTR)lpdmIn, sizeof(EXTDEVMODE));
    gInstUnidrv = hInstUnidrv;
    gInstMiniDrv = hInstMiniDrv;

    if (!(glpdh = (LPDH)LockResource(hResTabs)))
	return	-1;

    lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA, (LPDM)&gDevMode);


    wHelpMessage = RegisterWindowMessage((LPSTR)"unidrv_help");
    lpfnFilterProc = GetProcAddress(hInstUnidrv, (LPSTR)(LONG)250);
    lpfnNextHook = SetWindowsHook(WH_MSGFILTER, lpfnFilterProc);

    nResult = DialogBox(gInstUnidrv,
			(LPSTR)(LONG)(gDevMode.dm.dmFields & DM_DUPLEX ?
				      DLG_ADV_SETUP_DUPLEX : DLG_ADV_SETUP),
			hWnd, (FARPROC) AdvancedSetUpDlgProc);

    UnhookWindowsHook(WH_MSGFILTER, lpfnFilterProc);

    if (nResult == IDOK)
	Copy((LPSTR)lpdmOut, (LPSTR)&gDevMode, sizeof(EXTDEVMODE));
    else
	Copy((LPSTR)lpdmOut, (LPSTR)lpdmIn, sizeof(EXTDEVMODE));

    gDlgBusy = FALSE;

    UnlockResource(hResTabs);
    FreeResource(hResTabs);
    glpdh = 0;		// cause gp fault if handle not locked down properly
    return(nResult);
}

//---------------------------*SetDuplexPrinting*----------------------------
// Action: display current duplex printing option.
//
//--------------------------------------------------------------------------

VOID NEAR PASCAL SetDuplexPrinting(hDlg, sID, sOrient)
HWND	hDlg;	    // handle to the dialog box which contains duplex control
short	sID;	    // id # of the radio button to be selected.
short	sOrient;    // current paper orientation.
{
    HICON hIcon;

    CheckRadioButton(hDlg, IDD_SIMPLEX, IDD_HORIZ_DUPLEX, sID);
    // display the corresponding icon.
    hIcon = LoadIcon(gInstUnidrv,
	(sID == IDD_SIMPLEX ?
	    (sOrient == DMORIENT_PORTRAIT ? (LPSTR)ICO_NONEPORT : (LPSTR)ICO_NONELAND) :
	(sID == IDD_VERT_DUPLEX ?
	    (sOrient == DMORIENT_PORTRAIT ? (LPSTR)ICO_VERTPORT : (LPSTR)ICO_VERTLAND) :
	// sID == IDD_HORIZ_DUPLEX
	    (sOrient == DMORIENT_PORTRAIT ? (LPSTR)ICO_HORPORT : (LPSTR)ICO_HORLAND))));

    if (IsVer31())
	SendDlgItemMessage(hDlg, IDD_DUPLEX_ICON, STM_SETICON, (WORD)hIcon, 0L);
    else
	SetDlgItemText(hDlg, IDD_DUPLEX_ICON, MAKEINTRESOURCE(hIcon));
}

//--------------------*AdvancedSetUpDlgProc*-----------------------------------
// Action: display driver-specific settings and allow the user to modify
//	   them.
//
// Input:  This function may be called within AdvancedSetUpDialog or
//	    from Unidrv's DevModeDlgProc (IDD_OPTIONS case). In either case,
//	    global variables "gInstUnidrv", "gInstMiniDrv", "gResTabs"
//	    and "gDevMode" have been set up properly.
//
// Output:  final device settings in "gDevMode".
//
// Return:  IDOK or IDCANCEL depending on the user's choice.
//
//-----------------------------------------------------------------------------

BOOL FAR PASCAL AdvancedSetUpDlgProc(hDlg, dMsg, wParam, lParam)
HWND hDlg;
unsigned dMsg;
WORD wParam;
LONG lParam;
{
    static  int iHelpIndex;
    static char rgchHelpFileName[MAX_FILE_PATHNAME];
    LPSTR	lpHeap;    // long pointer to the driver's heap.
    LPMODELDATA lpModelData;
    LPRESOLUTION lpRes;
    LPDOWNLOADINFO  lpDLI;
    LPSTR	lp;
    short	sDMindex, sHEindex, oi;
    WORD	i, j;
    HWND	hCtrl;
    WORD	wConfigFlag = 0;
    RECT	rcOrig, rcAdd;

    switch (dMsg)
	{
    case WM_INITDIALOG:
	// load the help file name.
	if (glpdh->fGeneral & GPC_GEN_PRIVATE_HELP)
	    GetHelpFileName(gInstMiniDrv, (LPSTR)rgchHelpFileName, sizeof(rgchHelpFileName));
	else
	    lstrcpy((LPSTR)rgchHelpFileName, (LPSTR)rgchUnihelpFileName);

	// initialize every control in the dialog.
	lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA, (LPDM)&gDevMode);
	lpRes = (LPRESOLUTION)FarGetTableInfo(glpdh, HE_RESOLUTION, (LPDM)&gDevMode);

	// if color, only standard dithering is applicable.
	gDevMode.dx.dmBrush = DisplayDitherBrush(hDlg, lpRes);

	// display the corresponding scroll bar position.
	SetScrollRange(GetDlgItem(hDlg, IDD_INTENSITY), SB_CTL,
		       MIN_INTENSITY, MAX_INTENSITY, FALSE);
	SetScrollPos(GetDlgItem(hDlg, IDD_INTENSITY), SB_CTL,
		     gDevMode.dx.dmIntensity, TRUE);

	// if the DM_COLOR bit is off, destroy the color checkbox.
	// Otherwise, if the current resolution doesn't
	// support color printing, disable the color check box.
	// Otherwise, display the check box based on "gDevMode.dm.dmColor".
	//
	if (!(gDevMode.dm.dmFields & DM_COLOR))
	    DestroyWindow(GetDlgItem(hDlg, IDD_COLOR));
	else
	    {
	    if (lpRes->fDump & RES_DM_COLOR)
		SendDlgItemMessage(hDlg, IDD_COLOR, BM_SETCHECK,
			(WORD)(gDevMode.dm.dmColor == DMCOLOR_COLOR? 1:0), 0L);
	    else
		EnableWindow(GetDlgItem(hDlg, IDD_COLOR), FALSE);
#ifdef UNIHELP
	    wConfigFlag |= INC_COLOR;
#endif
	    }

	// Following dlg controls are optional. They are listed in order of
	// (increasing Y coordinate):
	//	Duplex groupbox (may not exist in the dlg);
	//	TT checkbox;
	//	text quality combobox;
	//	paper quality combobox;
	//
	// The rule is that the least likely used control is placed at the
	// bottom of the dialog. Then dynamically re-size the dialog box
	// for the best possible result. This will greatly eliminate the
	// number of dialog templates in the resource. NOTE: the order of
	// initializing optional controls is very critical --- it must
	// be the same order as the controls are listed in the dialog.

	GetWindowRect(hDlg, (LPRECT)&rcOrig);
	GetWindowRect(GetDlgItem(hDlg, IDD_TTBITMAP), (LPRECT)&rcAdd);

	if (gDevMode.dm.dmFields & DM_DUPLEX)
	    {
	    SetDuplexPrinting(hDlg, ID_DUPLEX + gDevMode.dm.dmDuplex,
			      gDevMode.dm.dmOrientation);
#ifdef UNIHELP
	    wConfigFlag |= INC_DUPLEX;
#endif
	    }

	// check if need to display TT checkbox, which is optional.
	lpDLI = (LPDOWNLOADINFO)FarGetTableInfo(glpdh, HE_DOWNLOADINFO,
						(LPDM)&gDevMode);
	if (lpDLI && lpDLI->cbBitmapFontDsc == sizeof(PCLHEADER)
	    && (gDevMode.dm.dmFields & DM_TTOPTION)
	    && !(lpModelData->fGeneral & MD_SERIAL) )
	    {
	    // disable TT checkbox if the scale factor is not zero ---
	    // GDI has too many problems if printing TT fonts as graphics
	    // when the scale factor is not zero. Give up! (10/25/91)
	    if (lpRes->ptScaleFac.x != 0 || lpRes->ptScaleFac.y != 0)
		{
		SendDlgItemMessage(hDlg, IDD_TTBITMAP, BM_SETCHECK, 0, 0L);
		EnableWindow(GetDlgItem(hDlg, IDD_TTBITMAP), FALSE);
		}
	    else
		SendDlgItemMessage(hDlg, IDD_TTBITMAP, BM_SETCHECK,
		    gDevMode.dm.dmTTOption == DMTT_BITMAP ? 1 : 0, 0L);
#ifdef UNIHELP
	    wConfigFlag |= INC_TT;
#endif
	    // TT checkbox should be included, but there may be no more
	    // dlg ctrl's after this one.
	    GetWindowRect(GetDlgItem(hDlg, IDD_TEXTQUALITY), &rcAdd);
	    }
	else
	    // cannot download TT fonts or TT fonts not available
	    DestroyWindow(GetDlgItem(hDlg, IDD_TTBITMAP));

	if (gDevMode.dx.dmFieldsExtra & DMEXTRA_TEXTQUALITY)
	    {
	    SetUpComboBox(hDlg, HE_TEXTQUAL, glpdh, (LPDM)&gDevMode);
#ifdef UNIHELP
	    wConfigFlag |= INC_TEXTQUAL;
#endif
	    // this ctrl and all the ctrl's above it should be included
	    // in the dialog window, but there may be no more ctrl's
	    // after this one.
	    GetWindowRect(GetDlgItem(hDlg, IDD_PAPERQUALITY), &rcAdd);
	    }
	else
	    {
	    DestroyWindow(GetDlgItem(hDlg, IDD_TEXTQUALITY_LABEL));
	    DestroyWindow(GetDlgItem(hDlg, IDD_TEXTQUALITY));
	    }

	if (gDevMode.dx.dmFieldsExtra & DMEXTRA_PAPERQUALITY)
	    {
	    SetUpComboBox(hDlg, HE_PAPERQUALITY, glpdh, (LPDM)&gDevMode);
#ifdef UNIHELP
	    wConfigFlag |= INC_PAPERQUAL;
#endif
	    // This is the last item (in y). Need the full dialog box.
	    rcAdd.top = rcOrig.bottom;
	    }
	else
	    {
	    DestroyWindow(GetDlgItem(hDlg, IDD_PAPERQUAL_LABEL));
	    DestroyWindow(GetDlgItem(hDlg, IDD_PAPERQUALITY));
	    }

	// display the possibly re-sized dialog box
	MoveWindow(hDlg, rcOrig.left, rcOrig.top,
		    rcOrig.right - rcOrig.left,     // unchanged x dimension
		    rcAdd.top - rcOrig.top,	    // reduced y dimension
		    FALSE);

#ifdef UNIHELP
	iHelpIndex = gMoreHelpIndexMap[wConfigFlag];
#endif
	return (TRUE);

    case WM_HSCROLL:
	// get the scroll bar control handle
	hCtrl = HIWORD(lParam);
	if (hCtrl != GetDlgItem(hDlg, IDD_INTENSITY))
	    // not the right scroll bar.
	    return FALSE;
	switch (wParam)
	{
	case SB_BOTTOM:
	    SetScrollPos(hCtrl, SB_CTL, MAX_INTENSITY, TRUE);
	    break;
	case SB_TOP:
	    SetScrollPos(hCtrl, SB_CTL, MIN_INTENSITY, TRUE);
	    break;
	case SB_ENDSCROLL:
	    return TRUE;
	case SB_LINEDOWN:
	    SetScrollPos(hCtrl, SB_CTL,
		     min(MAX_INTENSITY, gDevMode.dx.dmIntensity + INTENSITY_LINE),
		     TRUE);
	    break;
	case SB_LINEUP:
	    SetScrollPos(hCtrl, SB_CTL,
		     max(MIN_INTENSITY, gDevMode.dx.dmIntensity - INTENSITY_LINE),
		     TRUE);
	    break;
	case SB_PAGEDOWN:
	    SetScrollPos(hCtrl, SB_CTL,
		     min(MAX_INTENSITY, gDevMode.dx.dmIntensity + INTENSITY_PAGE),
		     TRUE);
	    break;
	case SB_PAGEUP:
	    SetScrollPos(hCtrl, SB_CTL,
		     max(MIN_INTENSITY, gDevMode.dx.dmIntensity - INTENSITY_PAGE),
		     TRUE);
	    break;
	case SB_THUMBPOSITION:
	    SetScrollPos(hCtrl, SB_CTL, LOWORD(lParam), TRUE);
	    break;
	case SB_THUMBTRACK:
	    return TRUE;
	default:
	    return FALSE;
	}
	gDevMode.dx.dmIntensity = GetScrollPos(hCtrl, SB_CTL);
	//SetDlgItemInt(hDlg, IDD_GAMMA, gDevMode.dx.dmIntensity, TRUE);
	return TRUE;

    case WM_COMMAND:
	switch (wParam)
	    {
	case IDD_SIMPLEX:
	case IDD_VERT_DUPLEX:
	case IDD_HORIZ_DUPLEX:
	    gDevMode.dm.dmDuplex = wParam - ID_DUPLEX;
	    SetDuplexPrinting(hDlg, wParam, gDevMode.dm.dmOrientation);
	    return(TRUE);

	case IDD_TTBITMAP:
	    if (SendDlgItemMessage(hDlg, IDD_TTBITMAP, BM_GETCHECK, 0, 0L) == 1)
		gDevMode.dm.dmTTOption = DMTT_BITMAP;
	    else
		gDevMode.dm.dmTTOption = DMTT_DOWNLOAD;
	    return TRUE;

	case IDD_COLOR:
	    lpRes = (LPRESOLUTION)FarGetTableInfo(glpdh, HE_RESOLUTION,
						  (LPDM)&gDevMode);
	    if (SendDlgItemMessage(hDlg, IDD_COLOR, BM_GETCHECK, 0, 0L))
		gDevMode.dm.dmColor = DMCOLOR_COLOR;
	    else
		gDevMode.dm.dmColor = DMCOLOR_MONOCHROME;
#if 0
	    CheckRadioButton(hDlg, IDD_DB_NONE, IDD_DB_LINEART,
			     gDevMode.dx.dmBrush + IDD_BRUSH_OFFSET);
#else
	    gDevMode.dx.dmBrush = DisplayDitherBrush(hDlg, lpRes);
#endif
	    return(TRUE);

	case IDD_ABOUT:
	    DialogBox(gInstUnidrv, "About", hDlg, (FARPROC)AboutDlgProc);
	    return(TRUE);

	case IDD_DB_NONE:
	case IDD_DB_COARSE:
	case IDD_DB_FINE:
	case IDD_DB_LINEART:
	    gDevMode.dx.dmBrush = wParam - IDD_BRUSH_OFFSET;
	    CheckRadioButton(hDlg, IDD_DB_NONE, IDD_DB_LINEART, wParam);
	    return TRUE;

	case IDD_TEXTQUALITY:
	case IDD_PAPERQUALITY:
	    if (HIWORD(lParam) != CBN_SELCHANGE)
		return(FALSE);
	    i = (WORD)SendDlgItemMessage(hDlg, wParam, CB_GETCURSEL, 0, 0L);
	    if (i == CB_ERR)
		i = 0;

	    lpHeap = (LPSTR)glpdh + glpdh->loHeap;
	    lpModelData = (LPMODELDATA)FarGetTableInfo(glpdh, HE_MODELDATA, (LPDM)&gDevMode);
	    sHEindex = wParam - ID_CONTROL;
	    oi = lpModelData->rgoi[gConstMap[sHEindex].nIndex];
	    //
	    // get the corresponding struct index of the item 'i'.
	    gDevMode.dx.rgindex[sHEindex] = *(((LPINT)(lpHeap + oi)) + i) - 1;
	    if (!(lp = FarGetTableInfo(glpdh, sHEindex, (LPDM)&gDevMode)))
		return(TRUE);

	    if (sHEindex == HE_TEXTQUAL)
		gDevMode.dx.dmTextQuality = ((LPTEXTQUALITY)lp)->sID;
	    else
		gDevMode.dx.dmPaperQuality = ((LPPAPERQUALITY)lp)->sPaperQualID;

	    return(TRUE);

	case IDOK:
	    {
	    int     nIntensity;
	    //int     sMemUse;
	    BOOL    bOK;

	    // read the Intensity value
	    nIntensity = GetScrollPos(GetDlgItem(hDlg, IDD_INTENSITY), SB_CTL);
	    if (nIntensity < MIN_INTENSITY)
		nIntensity = MIN_INTENSITY;
	    else if (nIntensity > MAX_INTENSITY)
		nIntensity = MAX_INTENSITY;
	    gDevMode.dx.dmIntensity = nIntensity;
#if 0
	    // read the memory use aggressiveness level
	    sMemUse = GetDlgItemInt(hDlg, IDD_MEMUSE, &bOK, FALSE);
	    if (bOK && sMemUse >= 0 && sMemUse <= 100)
		gDevMode.dx.dmMemUse = sMemUse;
#endif
	    }

	    // fall through CANCEL case to close the dialog box.

	case IDCANCEL:
	    EndDialog(hDlg, wParam);
	    return(TRUE);

	case IDD_HELP:
#ifdef UNIHELP
	    WinHelp(hDlg, (LPSTR)rgchHelpFileName, HELP_CONTEXT, iHelpIndex);
#else
	    WinHelp(hDlg, (LPSTR)rgchHelpFileName, HELP_INDEX, 0L);
#endif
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

//------------------------------*DisplayDitherBrush*--------------------------
// Action: display applicable dithering brush options.
//
// Modified: 03/08/91 ZhanW
//	All dithering options are available in all configurations. The
//	default brush is on per-resolution basis.
//	8/27/91 LinS
//	All dithering options are available except that lineart does not
//	apply to color
//-----------------------------------------------------------------------------

short NEAR PASCAL DisplayDitherBrush(hDlg, lpRes)
HWND		hDlg;
LPRESOLUTION	lpRes;
{
    WORD    iDitherBrush;
    BOOL    bColor;	// flag if color is used

    // list dithering options. Non-applicable options are disabled
    // and the current selection is from gDevMode.dx.dmBrush.
    // Make sure the chosen brush is applicable to the current
    // resolution.

    bColor = (lpRes->fDump & RES_DM_COLOR) && gDevMode.dm.dmColor == DMCOLOR_COLOR;

    iDitherBrush = gDevMode.dx.dmBrush;

    if (bColor && iDitherBrush == RES_DB_LINEART)
	iDitherBrush = RES_DB_FINE;

    EnableWindow(GetDlgItem(hDlg, IDD_DB_LINEART), !bColor);

    CheckRadioButton(hDlg, IDD_DB_NONE, IDD_DB_LINEART,
		     iDitherBrush + IDD_BRUSH_OFFSET);

    return iDitherBrush;
}

//------------------------*MessageFilter*------------------------------------
// Action: filter messages sent to the device mode dialog boxes so we
//  can catch the F1 key-down message and display the context-sensitive
//  help panel.
//
//---------------------------------------------------------------------------

int FAR PASCAL MessageFilter(nCode, wParam, lpMsg)
int   nCode;
WORD  wParam;
MSG FAR * lpMsg;
{
   if (nCode < 0)                         // MUST return DefHookProc()
      return DefHookProc(nCode, wParam, (DWORD)lpMsg, (FARPROC FAR *)&lpfnNextHook);

   if (nCode == MSGF_DIALOGBOX)
      {
      if ((lpMsg->message == WM_KEYDOWN) && (lpMsg->wParam == VK_F1))
         {
	 PostMessage(GetParent(lpMsg->hwnd), wHelpMessage, lpMsg->hwnd, 0L);
         return 1L;                       // Handled it
         }
      else
         return 0L;                       // Did not handle it
      }
   else                                   // I.e., MSGF_MENU
      return 0L;                       // Did not handle it
}
