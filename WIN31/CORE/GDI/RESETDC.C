/****************************Module*Header******************************\
* Filename:    ResetDC.c
*
* Segment:     ESC
*
* Routines:
*      WORD API GetBoundsRect(HDC hDC, LPRECT lprc, WORD flags)
*      DWORD API GetDCHook(HDC hDC, FARPROC FAR *lplpproc)
*      HDC API IResetDC(HDC hDC, LPSTR lpInitData)
*      WORD API SetBoundsRect(HDC hDC, LPRECT lprc, WORD flags)
*      BOOL API SetDCHook(HDC hDC, FARPROC lpNewProc, DWORD lParam)
*      WORD API SetHookFlags(HDC hDC, WORD flags)
*
* IResetDC will check (pDC->DCFlags2 & NORESET).  If this bit is set return
*	       error otherwise proceed to allow the application to change
*	       the device mode settings.
* API:
*
* Local subroutines defined in this segment are:
*
* History:
* July 28, 1991 Murray Sargent III - moved region references to region seg
* 9/21/90:     Created - Lin Shaw [LinS]
\***********************************************************************/

#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gditype.inc"
#include    "gdilfont.inc"
#include    "gdipfont.inc"
#include    "gdiinfo.inc"
#include    "gdidc.inc"
#include    "gdixform.inc"
#include    "gdiobj.inc"
#include    "gdistock.inc"
#include    "gdimeta.inc"
#include    "gdiesc.inc"
#include    "gdirgn.inc"
#include    "gdihooks.h"
#include    "gdipal.inc"
#include    "gdibitm.inc"
#include    "gdibrush.inc"
#include    "gdipen.inc"
#include    "gdi.h"

extern STOCKLOBJECTS StockObj;

#define MAX_DEVICE_LEN	80


// only valid for Real DC

HDC API IResetDC(HDC hDC, LPSTR lpInitData)
{
    HDC 	    hDCNew;
    DCTYPE *	    pDC;
    DCTYPE *	    pDCNew;
    DCTYPE	    DCTmp;
    char	    rgchLogDevice[MAX_DEVICE_LEN];
    char	    rgchPhysDevice[MAX_DEVICE_LEN];
    char	    rgchDosFileName[MAX_DEVICE_LEN];
    short	    func;
    BYTE	    bhLockCount;
#ifdef DEBUG
    LOCALHANDLE     hTemp;
#endif

    if(!Valid(hDC, OBJ_DC, OBJ_METAFILE))
        return (NULL);

    if (ISREALMETAFILE(hDC))
	return CheckMetaFile(METARESETDC);

    pDC = (DCTYPE * )LMHtoP(hDC);

    // only allow for 3.1 raster printer drivers.
    if (pDC->DCFlags2 & NORESETDC ||
	// only works for 3.1 or above device drivers
//	Will check resetdc escape support
//	pDC->pPDeviceBlock->PhysGDIINFO.dpVersion < 0x310 ||
	// will fail if there is outstanding compatible memory dc
	pDC->pPDeviceBlock->PDevMemRefCnt ||
	// does not work for the screen
	pDC->pPDeviceBlock->PhysGDIINFO.dpTechnology == DT_RASDISPLAY)
	return NULL;

    // Check that the driver supports RESETDEVICE
    func = RESETDEVICE;
    if (!(*(pDC->pLDevice->OEMControl))(pDC->lpPDevice, QUERYESCSUPPORT,
		(LPSTR)&func,
		(LPSTR)NULL))
	return NULL;

    GDIGetAtomName(pDC->DCLogAtom, rgchLogDevice, MAX_DEVICE_LEN);
    GDIGetAtomName(pDC->DCPhysAtom, rgchPhysDevice, MAX_DEVICE_LEN);
    GDIGetAtomName(pDC->DCFileAtom, rgchDosFileName, MAX_DEVICE_LEN);

    hDCNew = CreateDC((LPSTR)rgchLogDevice, (LPSTR)rgchPhysDevice,
			(LPSTR)rgchDosFileName, lpInitData);

    if (!hDCNew)
	return 0;

    pDCNew = (DCTYPE *) LMHtoP(hDCNew);

    // new DC has been created
    if (
	((*(pDC->pLDevice->OEMControl))(pDCNew->lpPDevice, RESETDEVICE,
		(LPSTR)pDC->lpPDevice,
		(LPSTR)NULL))
       )
	{
	// swap the two DC's, optimize later
	Copy((LPSTR)&DCTmp, (LPSTR)pDCNew, sizeof(DCTYPE));
	Copy((LPSTR)pDCNew, (LPSTR)pDC, sizeof(DCTYPE));
	Copy((LPSTR)pDC, (LPSTR)&DCTmp, sizeof(DCTYPE));

    	// make sure to swap the lock counts in the handles too. This will
    	// ensure that the handle lock count matches the lock count in the
    	// dc.

    	bhLockCount = LLockCount(hDC);
    	LLockCount(hDC) = LLockCount(hDCNew);
    	LLockCount(hDCNew) = bhLockCount;

#ifdef DEBUG
        // make sure to swap the hNextDC fields back otherwise our DC chain
        // is toast!
        hTemp = pDC->hNextDC;
        pDC->hNextDC = pDCNew->hNextDC;
        pDCNew->hNextDC = hTemp;
#endif
	}
    else
       {
        // the driver failed the RESETDC escape call. Return with 0
    	DeleteDC(hDCNew);
	return 0;
       }

    DeleteDC(hDCNew);
    return hDC;
}


DWORD API GetDCHook(HDC hDC, FARPROC FAR *lplpproc)
{
    DCTYPE *        pDC;

    ValidDebug(hDC, OBJ_DC, OBJ_METAFILE);

    pDC = (DCTYPE * )LMHtoP(hDC);
    if (lplpproc)
	*lplpproc = pDC->lpNotifyProc;
    return pDC->HookData;
}


BOOL API SetDCHook(HDC hDC, FARPROC lpNewProc, DWORD lParam)
{
    DCTYPE *        pDC;

    ValidDebug(hDC, OBJ_DC, OBJ_METAFILE);

    pDC = (DCTYPE * )LMHtoP(hDC);

    pDC->lpNotifyProc = lpNewProc;
    if (lpNewProc == NULL)
        pDC->DCFlags &= ~BadVisRgn;
    pDC->HookData = lParam;

    return TRUE;
}

/* Mark functions called at fault time as fixed */
#pragma alloc_text(_TEXT, SetHookFlags)

WORD API SetHookFlags(HDC hDC, WORD flags)
{
    WORD retval;
    DCTYPE *pDC;

    ValidDebug(hDC, OBJ_DC, OBJ_METAFILE);
    pDC = (DCTYPE * )LMHtoP(hDC);
    retval = pDC->DCFlags & BadVisRgn ? DCHF_INVALIDATEVISRGN : DCHF_VALIDATEVISRGN;
    if (flags & DCHF_INVALIDATEVISRGN)
	pDC->DCFlags |= BadVisRgn;
    else
	pDC->DCFlags &= ~BadVisRgn;
    return retval;
}

/* Mark functions called at fault time as fixed */
#pragma alloc_text(_TEXT, GetBoundsRect)

WORD API GetBoundsRect(HDC hDC, LPRECT lprc, WORD flags)
{
    DCTYPE *pDC;
    BPRGN pRgn;
    
    ValidDebug(hDC, OBJ_DC, OBJ_METAFILE);
    pDC = (DCTYPE *)LMHtoP(hDC);

    if (flags & DCB_WINDOWMGR)
	{
	if (!(pDC->globalDCFlags & DCDirty))
	    return DCB_RESET;
	*lprc = pDC->LVBRect;
	}
    else
	{
	if (!(pDC->globalDCFlags & DCBoundsDirty))
	    return DCB_RESET;
	VNotify(hDC);
	pRgn = (BPRGN)LMHtoP(pDC->hVisRgn);
	lprc->left   = MAX(pDC->BoundsRect.left, pRgn->rgnBBox.left)
			- pDC->DCOrgX;
	lprc->right  = MIN(pDC->BoundsRect.right, pRgn->rgnBBox.right)
			- pDC->DCOrgX;
	lprc->top = MAX(pDC->BoundsRect.top, pRgn->rgnBBox.top)
			- pDC->DCOrgY;
	lprc->bottom = MIN(pDC->BoundsRect.bottom, pRgn->rgnBBox.bottom)
			- pDC->DCOrgY;
	DPtoLP(hDC, (LPPOINT)lprc, 2);
	}
    if (flags & DCB_RESET)
	SetBoundsRect(hDC, NULL, flags&(DCB_RESET|DCB_WINDOWMGR));

    return DCB_SET;
}


WORD API SetBoundsRect(HDC hDC, LPRECT lprc, WORD flags)
{
    DCTYPE *pDC;
    RECT rcT, *prc;
    WORD retval;
    WORD dirtyFlag, enableFlag;
    
    ValidDebug(hDC, OBJ_DC, OBJ_METAFILE);
    pDC = (DCTYPE *)LMHtoP(hDC);

    /* figure out what to operate on */

    if (flags & DCB_WINDOWMGR)
	{
	prc = &pDC->LVBRect;
	dirtyFlag = DCDirty;
	enableFlag = LVBEnable;
	}
    else
	{
	prc = &pDC->BoundsRect;
	dirtyFlag = DCBoundsDirty;
	enableFlag = BoundsEnable;
	}

    /* get current state for our return value later */

    retval = flags & DCB_WINDOWMGR;
    if (pDC->globalDCFlags & dirtyFlag)
	retval |= DCB_SET;
    else
	retval |= DCB_RESET;
    if (pDC->globalDCFlags & enableFlag)
	retval |= DCB_ENABLE;
    else
	retval |= DCB_DISABLE;

    /* if we've been asked to reset the rectangle, make it empty and
       clear the dirty bit */

    if (flags & DCB_RESET)
	{
	prc->left = prc->top = MAXINT;
	prc->right = prc->bottom = MININT;
	pDC->globalDCFlags &= ~dirtyFlag;
	}

    /* if we're accumulating a rectangle, perform the ol' union operation */

    if ((flags & DCB_ACCUMULATE) && lprc != NULL)
	{
	rcT = *lprc;
	if (!(flags & DCB_WINDOWMGR))
	    {
	    VNotify(hDC);
            /* convert logical coords to device coords */
	    LPtoDP(hDC, (LPPOINT)&rcT, 2);
            /* convert device coords to screen coords */
            rcT.left   += pDC->DCOrgX;
            rcT.right  += pDC->DCOrgX;
            rcT.top    += pDC->DCOrgY;
	    rcT.bottom += pDC->DCOrgY;
	    }

        if (rcT.left < rcT.right && rcT.top < rcT.bottom)
            {
            prc->left   = MIN(rcT.left, prc->left);
            prc->top    = MIN(rcT.top, prc->top);
            prc->right  = MAX(rcT.right, prc->right);
            prc->bottom = MAX(rcT.bottom, prc->bottom);

	    pDC->globalDCFlags |= dirtyFlag;
            }
        }

    if (flags & DCB_ENABLE)
	pDC->globalDCFlags |= enableFlag;
    if (flags & DCB_DISABLE)
	pDC->globalDCFlags &= ~enableFlag;

    return retval;
}

#if 0
/* written in asm - must preserve all registers */
WORD API SendDCNotify(HDC hDC, WORD code, DWORD lParam)
{
    DCTYPE * pDC;

    if (hDC == NULL)
	return 0;
    pDC = (DCTYPE *)LMHtoP(hDC);
    return (*pDC->lpNotifyProc)(hDC, code, pDC->HookData, lParam);
}
#endif

#if 0
/* [kensy] If this code is enabled make sure ilObjType properly handles
** the ObjPrivate bit properly.
*/
HDC API IResetDC(HDC hDC, LPSTR lpInitData)
{
    DCTYPE *	    pDC;
    GDIINFO	    gdiinfo;
    GLOBALHANDLE    hdv;
    LPSTR	    lpdv;
    char	    rgchPhysDevice[MAX_DEVICE_LEN];
    char	    rgchDosFileName[MAX_DEVICE_LEN];
    short	    maxPDevLen;
    HANDLE	    hPdevOld;
    PDEVICEBLOCK *  pPDeviceBlock;	// pointer to physical device block

    pDC = (DCTYPE * )LMHtoP(hDC);

    // only allow for 3.1 raster printer drivers.
    if (pDC->DCFlags & NORESETDC ||
	// only works for 3.1 or above device drivers
	pDC->pPDeviceBlock->PhysGDIINFO.dpVersion <= 0x300 ||
	// only works for raster printers
	pDC->pPDeviceBlock->PhysGDIINFO.dpTechnology != DT_RASPRINTER)
	return NULL;

    // restore to original state
    RestoreDC(hDC, 0);
    farUnlockDC(hDC);

    GDIGetAtomName(pDC->DCPhysAtom, rgchPhysDevice, MAX_DEVICE_LEN);
    GDIGetAtomName(pDC->DCFileAtom, rgchDosFileName, MAX_DEVICE_LEN);

    // call first time to get GDIINFO
    // can reuse the pPDeviceBlock since we know printer drivers
    // have one PDevice per DC.
    if ((*(pDC->pLDevice->OEMEnable))((LPGDIINFO)&gdiinfo, DC_INQUIRE,
		    (LPSTR) rgchPhysDevice,
		    (LPSTR) rgchDosFileName,
		    lpInitData) != sizeof(GDIINFO))
	return NULL;

    // call second time to get PDevice
    // must allocate new PDev.	In case second call to OEM enable
    // fails, we don't want to corrupt the old pDev

    if ((maxPDevLen = pDC->pPDeviceBlock->PhysGDIINFO.dpDEVICEsize) < gdiinfo.dpDEVICEsize)
	maxPDevLen = gdiinfo.dpDEVICEsize;

    hdv = GlobalAlloc(GMEM_MOVEABLE, maxPDevLen);
    lpdv = GlobalLock(hdv);
    Copy(lpdv, pDC->lpPDevice, pDC->pPDeviceBlock->PhysGDIINFO.dpDEVICEsize);

    if (!
	((*(pDC->pLDevice->OEMEnable))(lpdv, DC_ENABLEDEVICE | DC_RESETDEVICE,
		    (LPSTR) rgchPhysDevice,
		    (LPSTR) rgchDosFileName,
		    lpInitData))
       )
	{
	GlobalUnlock(hdv);
	GlobalFree(hdv);
	return NULL;
	}

    if (maxPDevLen != gdiinfo.dpDEVICEsize)
	{
	GlobalUnlock(hdv);
	hdv = GlobalRealloc(hdv, gdiinfo.dpDEVICEsize);
	GlobalLock(hdv);
	}

    // Reset DC states here

    // Set visible region to the entire printable area
    // Set clipping rectangle to the same

 // LocalUnlock(pDC->hVisRgn);
    LocalFree(pDC->hVisRgn);

    if (pDC->hRaoClip != pDC->hVisRgn)
	LocalFree(pDC->hRaoClip);

    pDC->hRaoClip =
    pDC->hVisRgn = CreateRectRgn(0, 0, gdiinfo.dpHorzRes, gdiinfo.dpVertRes);

 // pDC->hRaoClip = CreateRectRgn(0, 0, gdiinfo.dpHorzRes, gdiinfo.dpVertRes);

//  pDC->phDrwMode.Rop2 = Rop2Copy;

//  pDC->phDrwMode.bkMode = OPAQUE;
//  pDC->WndExtX =
//  pDC->WndExtY =
//  pDC->VprtExtX =
//  pDC->VprtExtY = 1;
//  pDC->MapMode = MM_text;
//  pDC->XFormFlags = XFormIs1;
//  pDC->RelAbsMode = ABSOLUTE;
//  pDC->PolyFillMode = ALTERNATE;
//  pDC->StretchBltMode = BLACKONWHITE;

    pDC->dcPlanes = gdiinfo.dpPlanes;
    pDC->dcBitsPixel = gdiinfo.dpBitsPixel;

    // following fields do not change
    // driver atoms and device
    // static bitmap
    // BackGroundColor
    // TextColor
    // palette - don't worry about this just yet
    // Brush
    // Pen
    // Font

    // need lpdv to get physical objects
    hPdevOld = pDC->hPDevice;

    pDC->hPDevice =
    pDC->pPDeviceBlock->hPDevData = hdv;

    pDC->lpPDevice = lpdv;

    farLockDC(hDC);


    pDC->SayWhatBro.ilObjType = OBJ_DC;

    // just for now so that DC id's are not the same as the old stuff
    // and we won't pick up the old objects

    pDC->SayWhatBro.ilObjCount++;

    UnRealizeObject(pDC->hLBrush);
    SelectObject(hDC, pDC->hLBrush);

    // hLPen field contains the default black pen
    GetPPen(hDC);

    // hLFont field is set up to be the default font
    // worry about cleaning up later

    GetPFont(hDC, 0);

    // everything is successful, go update the DCTYPE

    // delete old PDev, put the new one into the chain
    GlobalUnlock(hPdevOld);
    GlobalFree(hPdevOld);

    // replace the old hPDevData and PhysGDIINFO in the PDeviceBlock chain with
    // the new gdiinfo and the newly allocated pDev.

    // serch for the PDeviceBlock which points to hPdevOld
    // look for pDC->hPDeviceBlock
    // start with pDC->pLDevice->hPDevBlock

    pPDeviceBlock = (PDEVICEBLOCK *)LMHToP(pDC->hPDeviceBlock);

    // Put the new handle to ddb in the old PDeviceBlock
    pPDeviceBlock->hPDevData = hdv;

    // update GDIINFO associated with this instance of PDeviceBlock
    pPDeviceBlock->PhysGDIINFO = gdiinfo;

    // Now go and clean up fonts, brushes, pens ...

    SaveDC(hDC);
    pDC->SayWhatBro.ilObjType = OBJ_METADC;

    // go delete old physical objects

    return hDC;
}

#endif
