/****************************Module*Header******************************\
* Module Name: rgout.c
*
*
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



#define     DSTINVERT   0x00550009

extern LONG Two2Three[];

BOOL FAR PASCAL InRegion(RGN *, LPPOINT);
BOOL FAR PASCAL BltRegion(HDC, LOCALHANDLE);

/**************************Public*Routine*******************************\
* BOOL FAR PASCAL InvertRgn(hDC, hRegion)
* HDC     hDC;
* LOCALHANDLE hRegion;
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

BOOL FAR PASCAL InvertRgn(hDC, hRegion)
HDC     hDC;
LOCALHANDLE hRegion;
{
    short   sts = FALSE;
    short   oldROP2;

    Valid(hDC, OBJ_DC, OBJ_METAFILE);
    Valid(hRegion, OBJ_RGN, OBJ_RGN);

    if (hDC && hRegion) 
    {
        if (ISMETAFILE(hDC))
            return (CheckMetaFile(METAINVERTREGION));
        oldROP2 = SetROP2(hDC, R2_NOT);

        sts = BltRegion(hDC, hRegion);

        SetROP2(hDC, oldROP2);
    }
    return(sts);
}



/**************************Public*Routine*******************************\
* BOOL FAR PASCAL BltRegion(hDC, hRegion)
* HDC             hDC;
* LOCALHANDLE     hRegion;
*
* this routine handles the blting of a region onto the given DC.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

/*
**              BltRegion
**
**      this routine handles the blting of a region onto the given DC.
**      coordinates involved are all device coords, and the region is
**      blted "in place".
**
**      this routine replaces and encompasses PaintRgn, FillRgn, and
**      InvertRgn. This routine always uses the current brush. The mix
**      is taken from the ROP2 in the draw mode
**
**      basic scheme:  get intersection of given region with the DC's
**      clip region, then set this intersection up as the DC's clip region
**      and SimpleBitBlt it onto itself.  why? well, we can only blt the
**      given region, hence we make it the clip region (BitBlt works on a
**      rectangular area), and since we want to do clipping as well, we need
**      to intersect the region with the DC's clip region to get the actual
**      region involved in the blt.
*/

BOOL FAR PASCAL BltRegion(hDC, hRegion)
HDC             hDC;
LOCALHANDLE     hRegion;
{
    DWORD           rop;
    PRGN            pRgn;
    INTEGER         InScans, i;
    INTEGER         X1, Y1, X2, Y2;
    INTEGER         Count;
    BOOL            status = FALSE;

    REGISTER        INTEGER * pRun;
    REGISTER        DCTYPE  * pDC;

    if (!hRegion) 
        return(TRUE);

    VNotify(hDC);
    GDIRequestSem();

    LLock(hRegion);

    pDC = (DCTYPE * )LMHtoP(hDC);
    pRgn = (PRGN)LMHtoP(hRegion);
/*
        Check if either the region in the DC or the region we are filling is empty
    */
    if ((((PRGN)pDC->pRaoClip)->rgnSCnt == 0)
         || ((InScans = pRgn->rgnSCnt) == 0))
        goto OUT1;

    pRun = (INTEGER * )pRgn->rgnScnList;

    rop = Two2Three[pDC->phDrwMode.Rop2-1];

    do
    {
        Count = *pRun++;
        Y1 = *pRun++;
        Y2 = *pRun++;
        for (i = 0; i < (Count / 2); i++)
        {
            X1 = *pRun++;
            X2 = *pRun++;
#if 0
            SimpleBitBlt(hDC, X1 + pDC->DCOrgX, Y1 + pDC->DCOrgY, X2 - X1, Y2 - Y1, NULL, NULL, NULL, rop);
#endif
            BitBlt(hDC, X1, Y1, X2 - X1, Y2 - Y1, NULL, NULL, NULL, rop);

        }
        *pRun++;            /* 091686... skip over PtCntToo */
    }
    while (--InScans);
    status = TRUE;

OUT1:
    LUnlock(hRegion);

    GDIClearSem();
    return(status);
}
