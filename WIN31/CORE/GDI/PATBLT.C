/****************************Module*Header******************************\
* Module Name: patblt.c
*
* GDI application level BitBlt and PatBlt routines.
*
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* GDI application level BitBlt and PatBlt routines.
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
#include    "gdi.h"
#include    "gdimeta.inc"

typedef struct {
    RECT        srcRect;
    BOOL        bSDC;
    LONG        rasterOp;
    LDEVICEBLOCK    * pLDevice;
    DRAWMODE        FAR * lpDrawMode;
    PDEVICEBLOCK    FAR * lpDDevice;
    PDEVICEBLOCK    FAR * lpSDevice;
} CLIENTTEXTDATA;
typedef CLIENTTEXTDATA  *PCLIENTTEXTDATA;
typedef CLIENTTEXTDATA  FAR *LPCLIENTTEXTDATA;

INTEGER FAR CheckMetaFile(INTEGER);
INTEGER FAR   StretchBitBlt(HDC, RECT, HDC, RECT, DWORD);

/**************************Public*Routine*******************************\
* void NEAR BltOutput(lpState, lpClientData, pDDC)
* RGNSTATE FAR *      lpState;
* LPCLIENTTEXTDATA    lpClientData;
* REGISTER    DCTYPE  *pDDC;
*
**  output to the destination DC the region defined by the given
**  rectangle.  the rectangle is known to be inside the destination's
**  clip region.
**  if there is a source DC, get its origin in x and y, else just
**  ignore the source altogether.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/
void NEAR BltOutput(lpState, lpClientData, pDDC)
RGNSTATE FAR *      lpState;
LPCLIENTTEXTDATA    lpClientData;
REGISTER    DCTYPE  *pDDC;
{
    INTEGER   sx, sy;

    if (lpClientData->bSDC)
    {
        sx = lpClientData->srcRect.left
             + lpState->rgsRetRect.left
            -lpState->rgsInterRect.left;

        sy = lpClientData->srcRect.top
             + lpState->rgsRetRect.top
            -lpState->rgsInterRect.top;
    }

    (*(lpClientData->pLDevice->OEMBitblt))(
        lpClientData->lpDDevice,
        lpState->rgsRetRect.left,
        lpState->rgsRetRect.top,
        lpClientData->lpSDevice,
        sx,
        sy,
        lpState->rgsRetRect.right    - lpState->rgsRetRect.left,
        lpState->rgsRetRect.bottom - lpState->rgsRetRect.top,
        lpClientData->rasterOp,
        (IPBRUSHBLK FAR * )pDDC->pPBrush,
        lpClientData->lpDrawMode);
}

/**************************Public*Routine*******************************\
* BOOL FAR PASCAL SimpleBitBlt(hDDC, dx, dy, dxExt, dyExt, hSDC, sx, sy, rop)
* HDC hDDC, hSDC;
* INTEGER   dx, dy, dxExt, dyExt, sx, sy;
* DWORD   rop;
*
**  given: information defining 2 rectangles already in screen coords
**         the source and destination DCs (DDC != NULL)
**         the rop to use
**  note:  all of the source info may be NULL if there is no source
**         in the blt
**
**  routine performs a "simple blt".  more percisely, a blt between
**  two equally-sized rectangles: no stretching or shrinking involved.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/
BOOL FAR PASCAL SimpleBitBlt(hDDC, dx, dy, dxExt, dyExt, hSDC, sx, sy, rop)
HDC hDDC, hSDC;
INTEGER   dx, dy, dxExt, dyExt, sx, sy;
DWORD   rop;
{
    REGISTER    DCTYPE   * pDDC;
    DCTYPE       * pSDC;
    INTEGER     DstIsDev, SrcIsDev;
    INTEGER     DstIsColor, SrcIsColor;
    INTEGER     tmp;
    CLIENTTEXTDATA  clientData;
    RGNSTATE        rgnState;
    BOOL	sts = FALSE;

    SrcIsDev = SrcIsColor = DstIsColor = 0;
    pSDC = (DCTYPE * )NULL;

    rgnState.rgsDirection = WALKDOWN | WALKRIGHT;

    clientData.lpSDevice = (PDEVICEBLOCK FAR * )NULL;

    pDDC = (DCTYPE * )LMHtoP(hDDC);

    DstIsDev = (!(pDDC->DCFlags & DCisMem)) ? 1 : 0;
    clientData.lpDrawMode = (DRAWMODE FAR * ) & pDDC->phDrwMode;

    rgnState.rgsInterRect.left   = dx;
    rgnState.rgsInterRect.top    = dy;
    rgnState.rgsInterRect.right  = dx + dxExt;
    rgnState.rgsInterRect.bottom = dy + dyExt;

/* make sure destination rect has upper left vertex in upper left */
    if (dxExt < 0)
    {
        tmp = rgnState.rgsInterRect.left;
        rgnState.rgsInterRect.left = rgnState.rgsInterRect.right;
        rgnState.rgsInterRect.right = tmp;
    }
    if (dyExt < 0)
    {
        tmp = rgnState.rgsInterRect.top;
        rgnState.rgsInterRect.top = rgnState.rgsInterRect.bottom;
        rgnState.rgsInterRect.bottom = tmp;
    }

    if (clientData.bSDC = hSDC)
    {
        pSDC = (DCTYPE * )LMHtoP(hSDC);
        clientData.srcRect.left   = sx;
        clientData.srcRect.top    = sy;

        clientData.srcRect.right  = sx + dxExt;
        clientData.srcRect.bottom = sy + dyExt;

/* make sure source rectangle is defined properly */
        if (dxExt < 0)
        {
            tmp = clientData.srcRect.left;
            clientData.srcRect.left = clientData.srcRect.right;
            clientData.srcRect.right = tmp;
        }
        if (dyExt < 0)
        {
            tmp = clientData.srcRect.top;
            clientData.srcRect.top = clientData.srcRect.bottom;
            clientData.srcRect.bottom = tmp;
        }

        if (clientData.srcRect.left < rgnState.rgsInterRect.left)
            rgnState.rgsDirection &= ~WALKRIGHT;

        if (clientData.srcRect.top < rgnState.rgsInterRect.top)
            rgnState.rgsDirection &= ~WALKDOWN;

        clientData.lpSDevice = (PDEVICEBLOCK FAR * )pSDC->lpPDevice;
        SrcIsColor = ((pSDC->dcPlanes != 1) || (pSDC->dcBitsPixel != 1));
        DstIsColor = ((pDDC->dcPlanes != 1) || (pDDC->dcBitsPixel != 1));
        if (SrcIsColor && !DstIsColor)
            clientData.lpDrawMode = (DRAWMODE FAR * ) & pSDC->phDrwMode;

/*
        If they're both devices, then they must be the same one.
    */

        SrcIsDev = (!(pSDC->DCFlags & DCisMem)) ? 1 : 0;

        if (DstIsDev && SrcIsDev)
        {
            if (pDDC->hLDevice != pSDC->hLDevice)
            {
                goto Goodbye;
            }
        }
    }

    clientData.lpDDevice = (PDEVICEBLOCK FAR * )pDDC->lpPDevice;

/*
    We get the device driver from whichever DC is a real device.
    If they both are, who cares. If neither is, then we must get
    it from whichever bitmap is non-monochrome. If neither
    is, again, who cares.
    */

/*
       For now we go through this long chain since SrcIsColor is
       not set if source is a device.
    */

    if (DstIsDev)
        clientData.pLDevice = (LDEVICEBLOCK * )pDDC->pLDevice;
    else if (SrcIsDev)
        clientData.pLDevice = (LDEVICEBLOCK * )pSDC->pLDevice;
    else if (SrcIsColor)
        clientData.pLDevice = (LDEVICEBLOCK * )pSDC->pLDevice;
    else
        clientData.pLDevice = (LDEVICEBLOCK * )pDDC->pLDevice;

    clientData.rasterOp = rop;

    if (pDDC->globalDCFlags & (LVBEnable|BoundsEnable))
        LVBUnion(pDDC, rgnState.rgsInterRect.left,
		rgnState.rgsInterRect.top,
		rgnState.rgsInterRect.right,
		rgnState.rgsInterRect.bottom);

    rgnState.rgsPRgn = (RGN * )pDDC->pRaoClip,
        rgnState.rgsScan = 0;
    rgnState.rgsDoIntersection = 1; /* InterRect is NOT bounding rect */

    while (RgnWalk((RGNSTATE FAR * ) & rgnState))
    {
        BltOutput((RGNSTATE FAR * ) & rgnState, 
		(LPCLIENTTEXTDATA) & clientData, (DCTYPE * )pDDC);
    }
    sts = TRUE;			/* we have succeeded */

Goodbye:
    return(sts);
}

/**************************Public*Routine*******************************\
* BOOL FAR PASCAL PatBlt(hDDC, dx, dy, dxe, dye, rop)
* HDC hDDC;
* INTEGER   dx, dy, dxe, dye;
* DWORD   rop;
*
**  convert the dimesions of the rectangle to screen coordinates and
**  then use SimpleBitBlt to do the blting (equal sized regions).
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/
BOOL FAR PASCAL PatBlt(hDDC, dx, dy, dxe, dye, rop)
HDC hDDC;
INTEGER   dx, dy, dxe, dye;
DWORD   rop;
{
    RECT dRect;
    BOOL flag = FALSE;

    GDIRequestSem();
    Valid(hDDC, OBJ_DC, OBJ_METAFILE);
    if (hDDC) 
    {
        if (ISMETAFILE(hDDC))
            flag = CheckMetaFile(METAPATBLT);
        else 
        {
	    VNotify(hDDC);
            dRect.left   = dx;
            dRect.top    = dy;
            dRect.right  = dx + dxe;
            dRect.bottom = dy + dye;
            LPtoSP(hDDC, (LPPOINT) & dRect, 2);

            flag = SimpleBitBlt(hDDC, dRect.left, dRect.top,
                dRect.right - dRect.left, dRect.bottom - dRect.top,
                NULL, NULL, NULL, rop);
        }
    }
    GDIClearSem();
    return(flag);
}

/**************************Public*Routine*******************************\
* BOOL NEAR PASCAL BltProcess(hDDC, dx, dy, dxe, dye, hSDC, sx, sy, sxe, sye, rop)
* HDC hDDC, hSDC;
* INTEGER   dx, dy, dxe, dye, sx, sy, sxe, sye;
* DWORD   rop;
*
**  perform initial processing of the source and destination regions.
**  used by BitBlt and StretchBlt.
**
**  specifically, convert all rectangles to screen coordinates and then
**  determine if the blting to be done is simple or if it involves
**  stretching.  if no source DC is given, we got a simple blt with
**  no source  (like a patblt).
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/
BOOL NEAR PASCAL BltProcess(hDDC, dx, dy, dxe, dye, hSDC, sx, sy, sxe, sye, rop)
HDC hDDC, hSDC;
INTEGER   dx, dy, dxe, dye, sx, sy, sxe, sye;
DWORD   rop;
{
    RECT    sRect, dRect;
    INTEGER d2xe, d2ye, s2xe, s2ye;

    VNotify(hDDC);

    dRect.left   = dx;
    dRect.top    = dy;
    dRect.right  = dx + dxe;
    dRect.bottom = dy + dye;
    LPtoSP(hDDC, (LPPOINT) & dRect, 2);

    d2xe = dRect.right   - dRect.left;
    d2ye = dRect.bottom - dRect.top;
/* easy optimize in 8086 */
    if ((d2xe  == 0) || (d2ye == 0))
        return(TRUE);

    if (hSDC) 
    {
	VNotify(hSDC);
        sRect.left = sx;
        sRect.top = sy;
        sRect.right  = sx + sxe;
        sRect.bottom = sy + sye;
        LPtoSP(hSDC, (LPPOINT) & sRect, 2);
        s2xe = sRect.right - sRect.left;
        s2ye = sRect.bottom - sRect.top;

        if ((s2ye == 0) || (s2xe  == 0))
            return(TRUE);
        else if ((d2xe == s2xe) && (d2ye == s2ye))
            return(SimpleBitBlt(hDDC, dRect.left, dRect.top, d2xe, d2ye,
                hSDC, sRect.left, sRect.top, rop));
        else
            return(StretchBitBlt(hDDC, dRect, hSDC, sRect, rop));
    }
    else    /* no source DC */
        return(SimpleBitBlt(hDDC, dRect.left, dRect.top, d2xe, d2ye,
            NULL, NULL, NULL, rop));
}

/**************************Public*Routine*******************************\
* BOOL FAR PASCAL BitBlt(hDDC, dx, dy, dxe, dye, hSDC, sx, sy, rop)
* HDC hDDC, hSDC;
* INTEGER   dx, dy, dxe, dye, sx, sy;
* DWORD   rop;
*
**  performs very top level tasks of a bitblt.  after some error
**  and metafile checking, BltProcess is used to convert to screen
**  coordinates and determine if simple or stretch blting.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/
BOOL FAR PASCAL BitBlt(hDDC, dx, dy, dxe, dye, hSDC, sx, sy, rop)
HDC hDDC, hSDC;
INTEGER   dx, dy, dxe, dye, sx, sy;
DWORD   rop;
{
    BOOL    sts = FALSE;

    GDIRequestSem();
    Valid(hDDC, OBJ_DC, OBJ_METAFILE);

    if (hDDC)
    {
        if (ISMETAFILE(hDDC))
            sts = CheckMetaFile(METABITBLT);
        else
            sts = BltProcess(hDDC, dx, dy, dxe, dye,
                hSDC, sx, sy, dxe, dye, rop);
    }
    GDIClearSem();
    return(sts);
}

/**************************Public*Routine*******************************\
* BOOL FAR PASCAL StretchBlt(hDDC, dx, dy, dxe, dye, hSDC, sx, sy, sxe, sye, rop)
* HDC hDDC, hSDC;
* INTEGER   dx, dy, dxe, dye, sx, sy, sxe, sye;
* DWORD   rop;
*
**  performs very top level tasks of a strectchblt.  after some error
**  and metafile checking, BltProcess is used to convert to screen
**  coordinates and determine if simple or stretch blting.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/
BOOL FAR PASCAL StretchBlt(hDDC, dx, dy, dxe, dye, hSDC, sx, sy, sxe, sye, rop)
HDC hDDC, hSDC;
INTEGER   dx, dy, dxe, dye, sx, sy, sxe, sye;
DWORD   rop;
{
    BOOL    sts = FALSE;

    GDIRequestSem();
    Valid(hDDC, OBJ_DC, OBJ_METAFILE);
    Valid(hSDC, OBJ_DC, OBJ_METAFILE);

    if (hDDC)
    {
        if (ISMETAFILE(hDDC))
            sts = CheckMetaFile(METASTRETCHBLT);
        else
            sts = BltProcess(hDDC, dx, dy, dxe, dye,
                hSDC, sx, sy, sxe, sye, rop);
    }
    GDIClearSem();
    return(sts);
}
