/****************************Module*Header******************************\
*
* Module Name: vector.c
*
* Routines:
*
* void FAR	   DoneVector(DCTYPE *pDC, REGISTER PVECTORSTUFF p,
*			      INTEGER upDown)
* void NEAR	   DumpLine  (REGISTER DCTYPE *pDC, REGISTER PVECTORSTUFF p,
*			      INTEGER i, INTEGER y)
* PVECTORSTUFF FAR InitVector(REGISTER GDIINFO *pGDIInfo, INTEGER hatchIndex)
* void FAR	   VectorScan(REGISTER DCTYPE *pDC, REGISTER PVECTORSTUFF p,
*			      LPINT pScan, INTEGER Count)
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
*
\***********************************************************************/

#include    "gdimisc.h"
#include    "gdimacro.inc"
#include    "gditype.inc"
#include    "gdiinfo.inc"
#include    "gdiobj.inc"
#include    "gdixform.inc"
#include    "gdiout.inc"
#include    "gdipfont.inc"
#include    "gdilfont.inc"
#include    "gdipen.inc"
#include    "gdibrush.inc"
#include    "gdibitm.inc"
#include    "gdidc.inc"
#include    "gdipal.inc"
#include    "gdi.h"
#include    "gdimeta.inc"
#include    "gdisim.inc"

#define XMARKER  -1
#define YMARKER  -2
#define HATCHDENSITY    3
#define YtoX(i, y, dir, yOff, xFreq)     ((i*xFreq) + (y*dir) - yOff)

HANDLE FAR PASCAL farGDIFixedAlloc(short);

INTEGER   hatchDir[] = {0, 1, -1};


/**************************Public*Routine*******************************\
*
* PVECTORSTUFF FAR InitVector(REGISTER GDIINFO *pGDIInfo, INTEGER hatchIndex)
*
* (Short description of the procedure)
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

PVECTORSTUFF FAR InitVector(REGISTER GDIINFO *pGDIInfo, INTEGER hatchIndex)
{
    INTEGER size = 0;
    INTEGER xRes, yRes, i;
    REGISTER PVECTORSTUFF p = NULL;

    if (hatchIndex == HS_CROSS) {
        if ((p = InitVector(pGDIInfo, HS_VERTICAL)) &&
	    (!(p->pNextVector=(INTEGER *)InitVector(pGDIInfo,HS_HORIZONTAL))))
        {
            LocalFree((HANDLE)p);
            p = NULL;
        }
    }
    else if (hatchIndex == HS_DIAGCROSS)
    {
        if ((p = InitVector(pGDIInfo, HS_FDIAGONAL)) &&
	    (!(p->pNextVector=(INTEGER *)InitVector(pGDIInfo,HS_BDIAGONAL))))
        {
            LocalFree((HANDLE)p);
            p = NULL;
        }
    }
    else 
    {
        xRes = (pGDIInfo->dpHorzRes * HATCHDENSITY) / pGDIInfo->dpHorzSize;
        yRes = (pGDIInfo->dpVertRes * HATCHDENSITY) / pGDIInfo->dpVertSize;

        if (hatchIndex != HS_HORIZONTAL)
            size = (pGDIInfo->dpHorzRes / xRes) + ((hatchIndex > HS_VERTICAL)
			? (pGDIInfo->dpVertRes / yRes) : 0);
        if (p = (PVECTORSTUFF)farGDIFixedAlloc(
			sizeof(VECTORSTUFF) + (size*sizeof(WORD)))) {
            p->xRes = xRes;
            p->yRes = yRes;
            p->yOff = (hatchIndex == HS_FDIAGONAL) ? pGDIInfo->dpVertRes : 0;
            p->yCurrent = YMARKER ;
            p->hatch = hatchIndex;
            if (size) {
                p->lineCount = size -  1;
                p->direction = hatchDir[hatchIndex-1];
                for (i = 0; i < p->lineCount; ++i)
                    p->yStart[i] = XMARKER;
            }
        }
    }
    return(p);
}


/**************************Public*Routine*******************************\
*
* void FAR VectorScan(REGISTER DCTYPE *pDC, REGISTER PVECTORSTUFF p,
*		      LPINT pScan, INTEGER Count)
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Feb 24 17:09:03 1987  	-by-	Hock Lee    [hockl]
*	No longer need the upDown flag.
*  Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
*	Added this nifty comment block.
*
\***********************************************************************/

void FAR VectorScan(REGISTER DCTYPE *pDC, REGISTER PVECTORSTUFF p,
		    LPINT pScan, INTEGER Count)
{
    INTEGER x, y, i, xMin, xMax, iScan;
    INTEGER FAR * pTemp;

    pTemp = pScan;
    iScan = Count;

    y = *pScan++;
    y = *pScan++;

    if (p->hatch == HS_HORIZONTAL)
    {
        if ((y % p->yRes) == 0)
            (*pDC->pLDevice->OEMOutput)(pDC->lpPDevice, OS_SCANLINES,
                                        Count, (LPPOINT)pTemp,
                                        pDC->pPPen, 0, &pDC->phDrwMode,
                                        NULL);
    }
    else
    {
        Count--;
        if (y != (p->yCurrent + 1))
        {
            for (i = 0; i < p->lineCount; ++i)
                DumpLine(pDC, p, i, p->yCurrent + 1);
        }

        p->yCurrent = y;
        xMin = *pScan++;
        xMax = *pScan++;
        Count--;
        for (i = 0; i < p->lineCount; ++i) {
            x = YtoX(i, y, p->direction, p->yOff, p->xRes);
CheckX:         if (x >= xMax)
                if (Count > 0) {
                    xMin = *pScan++;
                    xMax = *pScan++;
                    Count--;
                    goto CheckX;
                }
            if ((x >= xMin) && (x < xMax)) {
                if (p->yStart[i] == XMARKER)
                    p->yStart[i] = y;
            }
            else DumpLine(pDC, p, i, y);
        }
        if (p->pNextVector)
            VectorScan(pDC, (PVECTORSTUFF)p->pNextVector, pTemp, iScan);
    }
}


/**************************Public*Routine*******************************\
*
* void NEAR DumpLine(REGISTER DCTYPE *pDC, REGISTER PVECTORSTUFF p,
*		     INTEGER i, INTEGER y)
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

void NEAR DumpLine(REGISTER DCTYPE *pDC, REGISTER PVECTORSTUFF p,
		   INTEGER i, INTEGER y)
{
    POINT   pt[2];

    if (p->yStart[i] >= 0) {
        pt[0].xcoord = YtoX(i, p->yStart[i], p->direction, p->yOff, p->xRes);
        pt[0].ycoord = p->yStart[i];
        pt[1].xcoord = YtoX(i, y, p->direction, p->yOff, p->xRes);
        pt[1].ycoord = y;

        (*pDC->pLDevice->OEMOutput)(pDC->lpPDevice, OS_POLYLINE,
                                    2, pt, pDC->pPPen, 0,
                                    &pDC->phDrwMode, NULL);
        p->yStart[i] = XMARKER;
    }
}


/**************************Public*Routine*******************************\
*
* void FAR DoneVector(DCTYPE *pDC, REGISTER PVECTORSTUFF p, INTEGER upDown)
*
* (Short description of the procedure)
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

void FAR DoneVector(DCTYPE *pDC, REGISTER PVECTORSTUFF p, INTEGER upDown)
{
    REGISTER INTEGER i;

    for (i = 0; i < p->lineCount; i++)   		// for every line
        DumpLine(pDC, p, i, p->yCurrent + upDown);

    if (p->pNextVector)
        DoneVector(pDC, (PVECTORSTUFF)p->pNextVector, upDown);

    LocalFree((HANDLE)p);
}
