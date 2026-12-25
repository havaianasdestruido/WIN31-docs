#include "generic.h"

short far PASCAL GlDisable(lpdv)
LPDV lpdv;
{
    LPFONTMAP lpFontMap;

    if (!(lpdv->fMode & PF_INFOCONTEXT))
	{
	//GlobalUnlock(lpdv->hBitmap);
	//GlobalFree(lpdv->hBitmap);

	//GlobalFree(lpdv->hSpool );

	//GlobalFree(lpdv->hBuf);

	//if (lpdv->hBlackBuf)
	//    GlobalFree(lpdv->hBlackBuf);

	GlobalDeleteAtom(lpdv->aPort);

	// FreeResource(lpdv->hResHeap);
	// This should be an unconditional release.

	FreePQ(lpdv);

	// disable color brute
    //	if (lpdv->bmHdr.bmPlanes == 3)
    //	    (lpdv->rgfpBrute[OEM_DISABLE])((LONG)NULL);
	}
	if (lpdv->fnBrute.lpDisable)
	    (lpdv->fnBrute.lpDisable)((LPBITMAP)NULL);

    if (lpdv->hFontMap)
	{
	// free all the atoms and the font map table
	lpFontMap = (LPFONTMAP) GlobalLock(lpdv->hFontMap);

	if (lpFontMap->sFontSize)
	    GlobalFree(lpdv->dlctl.hTTFontInfo);

	// skip over TT font entry
	lpFontMap++;

	for (; lpFontMap->aFaceName; lpFontMap++)
	    {
	    switch (lpFontMap->iFontType)
	    {
	    case CART_FONT:
		GlobalDeleteAtom(lpFontMap->u.CartFont.aPCMFileName);
		break;
	    case SOFT_FONT:
		// check for duplicated font (DeskJet family).
		if (lpFontMap->rcID < 0)
		    break;

		GlobalDeleteAtom(lpFontMap->u.SoftFont.aPFMFileName);
		if (lpFontMap->u.SoftFont.aDLFileName)
		    GlobalDeleteAtom(lpFontMap->u.SoftFont.aDLFileName);
		break;
	    }
	    GlobalDeleteAtom(lpFontMap->aFaceName);
	    }

	GlobalUnlock(lpdv->hFontMap);

	GlobalFree(lpdv->hFontMap);
	}

//  if (lpdv->dlctl.hTTFonts)
//	DeleteStringList(lpdv->dlctl.hTTFonts);

    if (lpdv->hpCmd.hHeap)
	GlobalFree(lpdv->hpCmd.hHeap);

    if (lpdv->hCurrentCTT && lpdv->hCurrentCTT != lpdv->hDefaultCTT)
	FreeResource(lpdv->hCurrentCTT);
    if (lpdv->hDefaultCTT)
	FreeResource(lpdv->hDefaultCTT);

    // release resources. (Zhanbing 5/29/90)
    if (lpdv->hResTabs)
	{
	// in the middle of a print job
	if (lpdv->ctl.hJob)
	    UnlockResource(lpdv->hResTabs);
	FreeResource(lpdv->hResTabs);
	}
    //if (lpdv->hResHeap)
    //	  FreeResource(lpdv->hResHeap);

    if (lpdv->hFontFace)
	GlobalFree(lpdv->hFontFace);

    if (lpdv->dlctl.hDownFontList)
	{
	if (lpdv->dlctl.sNumDownFonts > 0)
	    DL_EraseDLFontList((LPDLCTL)&lpdv->dlctl);
	GlobalUnlock(lpdv->dlctl.hDownFontList);
	GlobalFree(lpdv->dlctl.hDownFontList);
	}

    if (lpdv->fc.hEntry)
	{
	GlobalUnlock(lpdv->fc.hEntry);
	GlobalFree(lpdv->fc.hEntry);
	}
    return 1;
}


//----------------------------------------------------------------------------//
// Function:	FreePQ							      //
//									      //
// Action:	Frees the priority queue in GDI and the character heap	      //
//		allocated by InitPQ					      //
//----------------------------------------------------------------------------//

short NEAR PASCAL FreePQ(lpdv)
LPDV lpdv;
{
    if (lpdv->hpTextOut.hHeap)
	{
	GlobalFree(lpdv->hpTextOut.hHeap);
	if (lpdv->hYPQ)
	    {
	    DeletePQ(lpdv->hYPQ);
	    DeletePQ(lpdv->hXPQ);
	    }
	}
}
