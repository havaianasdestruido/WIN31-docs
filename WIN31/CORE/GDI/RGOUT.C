/****************************Module*Header******************************\
*
* Module Name: rgout.c
*
* SDK routines FillRgn, PaintRgn, and FrameRgn
*
* Routines:
*
* BOOL API FillRgn  (HDC hDC, HRGN hRgn, HBRUSH hBrush)
* BOOL API PaintRgn (HDC hDC, HRGN hRgn)
* BOOL API FrameRgn (HDC hDC, HRGN hRgn, HBRUSH hBrush,
*		     short nWidth, short nHeight)
*
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* A general description of how the module is used goes here.
*
* Additional information such as restrictions, limitations, or special
* algorithms used if they are externally visible or effect proper use
* of the module.
\***********************************************************************/

#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gditype.inc"
#include    "gdiinfo.inc"
#include    "gdiobj.inc"
#include    "gdixform.inc"
#include    "gdipfont.inc"
#include    "gdilfont.inc"
#include    "gdipen.inc"
#include    "gdibrush.inc"
#include    "gdibitm.inc"
#include    "gdidc.inc"
#include    "gdirgn.inc"
#include    "gdipal.inc"
#include    "gdi.h"
#include    "gdimeta.inc"
#include    "gdihooks.h"

#define     DSTINVERT   0x00550009

INTEGER FAR PASCAL MergeScan(INTEGER FAR *,BPINT,INTEGER FAR *,
			     INTEGER,INTEGER,INTEGER);


/**************************Public*Routine*******************************\
*
* BOOL API FillRgn (HDC hDC, HRGN hRgn, HBRUSH hBrush)
*
* SDK function to fill the region hRgn with the brush hBrush.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Dec 30, 1986   -by-	 Charles Whitmer [chuckwh]
*	Added this nifty comment block.
\***********************************************************************/

BOOL API IFillRgn (HDC hDC, HRGN hRgn, HBRUSH hBrush)
{
    short   sts = FALSE;
    HBRUSH  hOldBrush;

    if (Valid(hDC,    OBJ_DC,    OBJ_METAFILE) &&
	Valid(hRgn,   OBJ_RGN,   OBJ_RGN)      &&
	Valid(hBrush, OBJ_BRUSH, OBJ_BRUSH)) {

	if (ISMETAFILE(hDC)) return CheckMetaFile(METAFILLREGION);
	hOldBrush = SelectObject(hDC, hBrush);
	sts = BltRegion(hDC, hRgn);
	SelectObject(hDC, hOldBrush);
    }
    return sts;
}


/**************************Public*Routine*******************************\
*
* BOOL API PaintRgn(HDC hDC, HRGN hRgn)
*
* SDK function to fill the region hRgn with the brush for the DC hDC.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
*
\***********************************************************************/

BOOL API IPaintRgn(HDC hDC, HRGN hRgn)
{
    short   sts = FALSE;

    if (Valid(hDC, OBJ_DC, OBJ_METAFILE) && Valid(hRgn, OBJ_RGN, OBJ_RGN)) {
	if (ISMETAFILE(hDC))
	    return CheckMetaFile(METAPAINTREGION);
	sts = BltRegion(hDC, hRgn);
    }
    return sts;
}


/**************************Public*Routine*******************************\
*
* BOOL API FrameRgn(HDC hDC, HRGN hRgn, HBRUSH hBrush,
*			     INTEGER nWidth, INTEGER nHeight)
*
* SDK function to draw a border around the region hRgn using the brush
* hBrush.  nWidth is the vertical border width and nHeight is the
* horizontal border height.
*
* It first tries to create and join four rectangular regions corre-
* sponding to the four borders.  If successful, it calls FillRgn to
* display the border.
*
* Effects: ?
*
* Warnings: Since the scan node is a "pseudostruct" in that the C
*	compiler cannot in general know a node's length, we uniformly
*	use based ptr's to integers when referring to the nodes.  This
*	loses the mnemonic value of scnPntTop, etc., but leads to
*	simpler code in that a myriad casts are no longer needed.
*
* History:
*  Jul 28, 1991 by Murray Sargent III - conversion to based ptr for
*	region data
*  Dec 30, 1986 by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
*
\***********************************************************************/

BOOL API IFrameRgn(HDC hDC, HRGN hRgn, HBRUSH hBrush,
			   INTEGER nWidth, INTEGER nHeight)
{
    INTEGER	Count;
    HRGN	hCurRgn1, hCurRgn2, hCurRgn3, hCurRgn4;
    LOCALHANDLE	hResult = NULL;
    INTEGER	MaxCount;
    INTEGER	Points[4];
    REGISTER	BPINT pRun;
    BPINT	pRun1, pRun2, pRunTemp;
    BPRGN	pRgn;
    INTEGER	Scans;
    BOOL	status;
    INTEGER	X1, Y1, X2, Y2;

    status = MaxCount = Points[0] = Points[1] = 0;
    if (Valid(hDC,    OBJ_DC,    OBJ_METAFILE) &&
	Valid(hRgn,   OBJ_RGN,   OBJ_RGN)      &&
	Valid(hBrush, OBJ_BRUSH, OBJ_BRUSH)    && !ISMETAFILE(hDC) )
    {
	VNotify(hDC);
	Points[2] = nWidth;
	Points[3] = nHeight;
	farLPtoSP(hDC, (LPPOINT)Points, 2);		// Convert to screen
	nWidth  = ABS(Points[2] - Points[0]);		// points
	nHeight = ABS(Points[3] - Points[1]);

	LLock(hRgn);
	pRgn = LMHtoBP(hRgn);				// Get Rgn ptr
	if ((Scans    = pRgn->rgnSCnt) &&		// Create border rgns
	    (hCurRgn1 = (HRGN)RGNew()) && (hCurRgn2 = (HRGN)RGNew()) &&
	    (hCurRgn3 = (HRGN)RGNew()) && (hCurRgn4 = (HRGN)RGNew())) {

	    // Draw vertical bars on each side of the scan rectangles by
	    // creating vertical-bar regions (CurRgn1, CurRgn3)

	    for (pRun2=pRun=(BPINT)&(pRgn->rgnScnList);	// 1st scan in rgn
	    		Scans--; pRun++) {		// Skip over PtCntToo
		if ((Count = *pRun++ >> 1) > MaxCount)	// Keep track of max
		    MaxCount = Count;
	        Y1 = *pRun++; Y2 = *pRun++;		// scnPntTop/Bottom
		while (Count--) {			// Process X pairs
	            X1 = *pRun++; X2 = *pRun++;		// left/right coord
	            if (!UnionRectRgn(hCurRgn1,X1,Y1,MIN(X1+nWidth,X2),Y2) ||
	                !UnionRectRgn(hCurRgn1,MAX(X2-nWidth,X1),Y1,X2,Y2))
			   goto FrameRgn10;
	        }
	    }
					    // Draw horizontal bars across top
	    for (Scans = pRgn->rgnSCnt; Scans--; ) {	// # scans in region
		pRun = pRun1 = pRun2;			// *pRun1=current scan
		pRun2 += *pRun1 + 4;			// *pRun2=next scan
		Count = *pRun++ >> 1;			// # pairs in scan
		Y1 = *pRun++; Y2 = *pRun++;		// scnPntTop/Bottom
		while (Count--) {			// Process X pairs
		    X1 = *pRun++; X2 = *pRun++;		// Left/Right
		    if (!UnionRectRgn(hCurRgn2, X1, Y1, X2, Y1 + nHeight))
			    goto FrameRgn10;
		}

			      // Handle cases where scan rectangles are joined
		while (Scans && *(pRun1+2) == *(pRun2+1)) {
		    if (!hResult) {     // Alloc scratch RAM for complex rgn's
			if (!(hResult = farGDILocalAlloc(
					    sizeof(INTEGER)*MaxCount*4 + 64)))
				goto FrameRgn10;
			 LLock(hResult);
			 pRunTemp = (BPINT)LMHtoBP(hResult);
		    }

		    // Create list *pRun by merging *(pRun1+3) with *(pRun2+3)

		    Count = MergeScan (pRun1+3, pRun2+3, pRunTemp, *pRun1, *pRun2,  // Merged list X's
				(RGN_XOR - 1) <<4 ) >> 1;	// Style

		    for (pRun = pRunTemp, Y2 = *(pRun1+2); Count--; )
		    {					// Process X pairs
	                X1 = *pRun++; X2 = *pRun++;	// left/right
			if (!UnionRectRgn(hCurRgn3, X1-nWidth, Y2-nHeight,
						    X2+nWidth, Y2+nHeight))
	                    goto FrameRgn10;
	            }
	            pRun1 = pRun2;			// current scan
	            pRun2 += *pRun1 + 4;		// following scan
		    Scans--;				// Don't-- in while()!
	        }

	        pRun = pRun1;	// Draw horizontal bar across bottom (CurRgn4)
		Count = *pRun++ >> 1;			// # pairs in scan
	        Y1 = *pRun++; Y2 = *pRun++;		// scnPntTop/Bottom
		while (Count--) {			// Process X pairs
	            X1 = *pRun++; X2 = *pRun++;		// left/right
	            if (!UnionRectRgn(hCurRgn4, X1, Y2-nHeight, X2, Y2))
	                goto FrameRgn10;
	        }
	    }
		       // (hDestRgn, hSrcRgn1, hSrcRgn2, nCombineMode)
	    if (CombineRgn(hCurRgn1, hCurRgn1, hCurRgn2, RGN_OR) &&
		CombineRgn(hCurRgn3, hCurRgn3, hCurRgn4, RGN_OR) &&
		CombineRgn(hCurRgn1, hCurRgn1, hCurRgn3, RGN_OR) &&
	        CombineRgn(hCurRgn1, hCurRgn1, hRgn,     RGN_AND))
		    status = FillRgn(hDC, hCurRgn1, hBrush);

FrameRgn10:
	    if (hResult) {
		LUnlock(hResult);
		LocalFree(hResult);
	    }
	    LocalFree(hCurRgn1); LocalFree(hCurRgn2);
	    LocalFree(hCurRgn3); LocalFree(hCurRgn4);
	    LUnlock(hRgn);
	}
    }
    return status;
}
