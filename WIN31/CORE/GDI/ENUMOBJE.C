/****************************Module*Header******************************\
* Module Name: enumobje.c
*
* GDI application level text routine to enumerate Objects.
*
* Created: 1985
* Author: Ed Mills
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* GDI application level text routine to enumerate Objects.
\***********************************************************************/

#include  "gdimisc.h"

#include  "gdimacro.inc"
#include  "gdixform.inc"
#include  "gditype.inc"
#include  "gdiinfo.inc"
#include  "gdiobj.inc"
#include  "gdilfont.inc"
#include  "gdipfont.inc"
#include  "gdipen.inc"
#include  "gdibrush.inc"
#include  "gdibitm.inc"
#include  "gdidc.inc"
#include  "gdipal.inc"
#include  "gdi.h"


INTEGER CALLBACK EnumObjCallBack();


typedef struct {
    BYTE        FAR *ClientData;
    FARPROC     CallbackFunc;
    INTEGER     Style;
    LOCALHANDLE     hDC;
} DeviceDataType;


INTEGER FAR YTrans(HDC, INTEGER);

/**************************Public*Routine*******************************\
* BOOL  FAR PASCAL    EnumObjects(hDC, Style, CallbackFunc, ClientData)
* LOCALHANDLE     hDC;
* INTEGER         Style;
* FARPROC         CallbackFunc;
* BYTE            FAR *ClientData;
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*        1985 12:00:00  -by-    Ed Mills
* Creation
\***********************************************************************/

BOOL API IEnumObjects(hDC, Style, CallbackFunc, ClientData)
LOCALHANDLE     hDC;
INTEGER         Style;
FARPROC         CallbackFunc;
BYTE            FAR *ClientData;
{
    REGISTER        DCTYPE  * pDC;
    BOOL        status = FALSE;
    DeviceDataType  DeviceData;




    if (Valid(hDC, OBJ_DC, OBJ_METADC))
    {

/* Set up what we need for our own callback function. */
        DeviceData.ClientData    = ClientData;
        DeviceData.CallbackFunc = CallbackFunc;
        DeviceData.Style     = Style;
        DeviceData.hDC       = hDC;

        pDC = (DCTYPE * )LMHtoP(hDC);

/* Enumerate the device objects */
        farLockDataSegment();
        status = ((*(pDC->pLDevice->OEMEnumObj))(pDC->lpPDevice,
            Style,
            (FARPROC)EnumObjCallBack,
            (BYTE FAR * ) & DeviceData));
        farUnlockDataSegment();
    }
    return(status);
}


/**************************Public*Routine*******************************\
* INTEGER CALLBACK EnumObjCallBack(lpLObject, DeviceData)
* LPSTR           FAR *lpLObject;
* DeviceDataType      FAR *DeviceData;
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

INTEGER CALLBACK EnumObjCallBack(lpLObject, DeviceData)
LPSTR           FAR *lpLObject;
DeviceDataType      FAR *DeviceData;
{
/* This routine must not access DS without EnumObjects using MakeProcInstance. */

/* Here we perform any needed alterations on the object. */

    if (DeviceData->Style == OBJ_PEN) 
    {
        ((LOGPEN FAR * )lpLObject)->lopnWidth.xcoord = XTrans(DeviceData->hDC, ((LOGPEN FAR * )lpLObject)->lopnWidth.xcoord);
        ((LOGPEN FAR * )lpLObject)->lopnWidth.ycoord = YTrans(DeviceData->hDC, ((LOGPEN FAR * )lpLObject)->lopnWidth.ycoord);
    }

    return((*(DeviceData->CallbackFunc))(lpLObject, DeviceData->ClientData));
}
