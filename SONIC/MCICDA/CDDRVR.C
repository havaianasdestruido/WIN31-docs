/*******************************Module*Header*********************************\
* Module Name: cddrvr.c
*
* Installalble driver stuff for the
*
* Media Control Architecture Redbook Audio Device Driver
*
* Created: 10/7/90
* Author:  DLL (DavidLe)
*
* History:
*
* Copyright (c) 1990 Microsoft Corporation
*
\******************************************************************************/

#include <windows.h>
#include <mmsystem.h>
#include <mmddk.h>
#include "mcicda.h"
#include "cdconfig.h"
#include "cda.h"

#define CONFIG_ID   10000L  // Use the hiword of dwDriverID to identify
                            // config. opens

/***************************************************************************
 *
 * @doc     INTERNAL
 *
 * @func    DWORD | DriverProc | The entry point for an installable driver.
 *                
 * @parm    DWORD | dwDriverId | For most messages, dwDriverId is the DWORD
 *          value that the driver returns in response to a DRV_OPEN message.
 *          Each time that the driver is opened, through the DrvOpen API,
 *          the driver receives a DRV_OPEN message and can return an
 *          arbitrary, non-zero, value. The installable driver interface
 *          saves this value and returns a unique driver handle to the 
 *          application. Whenever the application sends a message to the
 *          driver using the driver handle, the interface routes the message
 *          to this entry point and passes the corresponding dwDriverId.
 *
 *          This mechanism allows the driver to use the same or different
 *          identifiers for multiple opens but ensures that driver handles
 *          are unique at the application interface layer.
 *
 *          The following messages are not related to a particular open
 *          instance of the driver.
 *
 *              DRV_LOAD, DRV_FREE, DRV_ENABLE, DRV_DISABLE, DRV_OPEN
 *
 * @parm    HDRVR  | hDriver | This is the handle returned to the
 *          application by the driver interface.
 *
 * @parm    WORD | wMessage | The requested action to be performed. Message
 *          values below DRV_RESERVED are used for globally defined messages.
 *          Message values from DRV_RESERVED to DRV_USER are used for
 *          defined driver portocols. Messages above DRV_USER are used
 *          for driver specific messages.
 *
 * @parm    DWORD | dwParam1 | Data for this message.  Defined separately for
 *          each message
 *
 * @parm    DWORD | dwParam2 | Data for this message.  Defined separately for
 *          each message
 *
 * @rdesc Defined separately for each message. 
 *
 ***************************************************************************/
LRESULT FAR PASCAL _loadds DriverProc (DWORD dwDriverID, HDRVR hDriver, UINT message, LPARAM lParam1, LPARAM lParam2)
{
    DWORD dwRes;

    switch (message)
        {

        // Standard, globally used messages.

        case DRV_LOAD:

            /*
               Sent to the driver when it is loaded. Always the first
               message received by a driver.

               dwDriverID is 0L. 
               lParam1 is 0L.
               lParam2 is 0L.
                
               Return 0L to FAIL the load.
            */
// Fall through

        case DRV_FREE:

            /*
               Sent to the driver when it is about to be discarded. This
               will always be the last message received by a driver before
               it is freed. 

               dwDriverID is 0L. 
               lParam1 is 0L.
               lParam2 is 0L.
                
               Return value is IGNORED.
            */
// Fall through

            dwRes = 1L;
            break;

        case DRV_OPEN:

            if (!(DWORD)lParam2)
                {
                dwRes = CONFIG_ID;
                break;
                }

            else
                {
                LPMCI_OPEN_DRIVER_PARMS lpDrvOpen = 
                    (LPMCI_OPEN_DRIVER_PARMS)lParam2;
                long lSupportInfo;
                short numdrives;
                LPCSTR lpstrBuf;

                DID didDrive;

                /*
                Sent to the driver when it is opened. 

                dwDriverID is 0L.
               
                lParam1 is a far pointer to a zero-terminated string
                containing the name used to open the driver.
               
                lParam2 is passed through from the drvOpen call.
                
                Return 0L to FAIL the open.
                */

                lpDrvOpen->wType = MCI_DEVTYPE_CD_AUDIO;
                lpDrvOpen->wCustomCommandTable = -1;

                if ((numdrives = CDA_init_audio(NULL)) <= 0)
                    return 0;

                if (numdrives > 1)
                {
                    lpstrBuf = lpDrvOpen->lpstrParams;
                    while (*lpstrBuf == ' ')
                        ++lpstrBuf;
                    if (*lpstrBuf == '\0')
                        didDrive = 0;
                    else
                        didDrive = *lpstrBuf - '0';
                    if (didDrive >= MCIRBOOK_MAX_DRIVES)
                        return 0;
                } else
                    didDrive = 0;

                lSupportInfo = CDA_get_support_info(didDrive);
                if ((lSupportInfo & SUPPORTS_REDBOOKAUDIO) == 0)
                    return 0;
// Future domain driver will not fail previous checks if no data cable
                if ((lSupportInfo & DISC_IN_DRIVE) &&
	            CDA_time_info(didDrive, NULL, NULL) != COMMAND_SUCCESSFUL)
                    return 0;
                mciSetDriverData (lpDrvOpen->wDeviceID, (DWORD)didDrive);
                dwRes = lpDrvOpen->wDeviceID;
                break;
                }

        case DRV_CLOSE:
           
            /*
               Sent to the driver when it is closed. Drivers are unloaded
               when the close count reaches zero. 

               dwDriverID is the driver identifier returned from the
               corresponding DRV_OPEN.
               
               lParam1 is passed through from the drvOpen call.

               lParam2 is passed through from the drvOpen call.
                
               Return 0L to FAIL the close.
            */

        case DRV_ENABLE:
 
            /*
               Sent to the driver when the driver is loaded or reloaded
               and whenever windows is enabled. Drivers should only
               hook interrupts or expect ANY part of the driver to be in
               memory between enable and disable messages
 
               dwDriverID is 0L. 
               lParam1 is 0L.
               lParam2 is 0L.
                
               Return value is ignored.
 
            */

        case DRV_DISABLE:

            /*
               Sent to the driver before the driver is freed.
               and whenever windows is disabled
 
               dwDriverID is 0L. 
               lParam1 is 0L.
               lParam2 is 0L.
                
               Return value is ignored.
 
            */

       case DRV_QUERYCONFIGURE:

            /*
                Sent to the driver so that applications can
                determine whether the driver supports custom
                configuration. The driver should return a
                non-zero value to indicate that configuration
                is supported.
                
                dwDriverID is the value returned from the DRV_OPEN
                call that must have succeeded before this message
                was sent.
 
                lParam1 is passed from the app and is undefined.
                lParam2 is passed from the app and is undefined.

                return 0L to indicate configuration NOT supported.
                
            */

            dwRes = 1L;
            break;

       case DRV_CONFIGURE:

            /*
                Sent to the driver so that it can display a custom
                configuration dialog box.

                lParam1 is passed from the app. and should contain
                the parent window handle in the loword.
                lParam2 is passed from the app and is undefined.

                return value is undefined.

                Drivers should create their own section in
                system.ini. The section name should be the driver
                name.
                

            */
            
            if (lParam2 && lParam1 && (((LPDRVCONFIGINFO)lParam2)->dwDCISize == sizeof(DRVCONFIGINFO)))
                dwRes = CDAConfig((HWND)LOWORD (lParam1), (LPDRVCONFIGINFO)lParam2);
            else
                dwRes = DRVCNF_CANCEL;
            break;

        default:
            if (!HIWORD(dwDriverID) &&
                message >= DRV_MCI_FIRST && message <= DRV_MCI_LAST)
                dwRes = CD_MCI_Handler ((WORD)dwDriverID, message,
                                        lParam1, lParam2);
            else
                dwRes = DefDriverProc(dwDriverID, hDriver, message,
                                      lParam1, lParam2);
            break;
        }                  

    return (LRESULT)dwRes;
}
