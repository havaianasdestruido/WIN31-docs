/******************************************************************************

   Copyright (C) Microsoft Corporation 1985-1991. All rights reserved.

   Title:   TIME.C : MMSYSTEM TIMER API

   Version: 1.00

*****************************************************************************/

//
//  ***DANGER WARNING****
//
//  none of these functions in this file need the default data segment
//  so we undefine BUILDDLL, if you write code in this file that needs
//  DS == DGROUP be warned!
//
//  NOTE: most of this code is interupt time enterable, so we don't want
//  it touching DGROUP anyway!
//
#undef BUILDDLL

#include <windows.h>
#include "mmsystem.h"
#include "mmddk.h"
#include "mmsysi.h"
#include "drvr.h"

//
//  Define moveable code for timer interface.
//
#pragma alloc_text( RARE, timeGetDevCaps )

//
//  Define the init code for this file.
//
#pragma alloc_text( INIT, TimeInit )

extern DWORD FAR PASCAL timeMessage(UINT msg, LPARAM dw1, LPARAM dw2);  // in timea.asm
extern void NEAR PASCAL timeStackInit(void);        // in TIMEA.ASM

LRESULT FAR PASCAL DefTimerProc(DWORD dwID, HDRVR hdrv, UINT msg, LPARAM lParam1, LPARAM lParam2);

/****************************************************************************

    strings

****************************************************************************/

extern char far szTimerDrv[];           // in INIT.C
extern char far szDriverProc[];         // in INIT.C

/****************************************************************************

    @doc INTERNAL

    @api BOOL | TimeInit | This function initialises the timer services.

    @rdesc The return value is TRUE if the services are initialised, FALSE
        if an error occurs.

    @comm it is not a FATAL error if a timer driver is not installed, this
          routine will allways return TRUE

****************************************************************************/

BOOL NEAR PASCAL TimeInit(void)
{
    if (hTimeDrv)
        return TRUE;

    // get the timer driver entry point. Since we call this driver
    // at interrupt time we won't use SendDriverMessage.
    //
    // if no dirver is installed point the entry point to our own
    // function that will fail correctly.
    //
    if (hTimeDrv = OpenDriver(szTimerDrv, NULL, 0L))
    {
        lpTimeMsgProc = GetProcAddress(GetDriverModuleHandle(hTimeDrv), szDriverProc);

	if (lpTimeMsgProc == NULL)
	{
            CloseDriver(hTimeDrv, 0, 0);
            lpTimeMsgProc = (FARPROC)DefTimerProc;
            hTimeDrv = NULL;
	}
    }

    return TRUE;
}

/****************************************************************************

    @doc EXTERNAL

    @api UINT | timeGetSystemTime | This function retrieves the system time
    in milliseconds.  The system time is the time elapsed since
    Windows was started.

    @parm LPMMTIME | lpTime | Specifies a far pointer to an <t MMTIME> data
    structure.
    
    @parm UINT | wSize | Specifies the size of the <t MMTIME> structure.

    @rdesc Returns zero.
    The system time is returned in the <e MMTIME.ms> field of the <t MMTIME>
    structure.

    @comm The time is always returned in milliseconds.
        
    @xref timeGetTime
****************************************************************************/

UINT WINAPI timeGetSystemTime(LPMMTIME lpTime, UINT wSize)
{
    //
    // !!!WARNING DS is not setup right!!! see above
    //
    if (wSize < sizeof(MMTIME))
        return TIMERR_STRUCT;

    lpTime->u.ms  = timeGetTime();
    lpTime->wType = TIME_MS;

    return TIMERR_NOERROR;
}

/****************************************************************************

    @doc EXTERNAL

    @api UINT | timeSetEvent | This function sets up a timed callback event.
    The event can be a one-time event or a periodic event.  Once activated,
    the event calls the specified callback function.

    @parm UINT | wDelay | Specifies the event period in milliseconds.
    If the delay is less than the minimum period supported by the timer,
    or greater than the maximum period supported by the timer, the
    function returns an error.

    @parm UINT | wResolution | Specifies the accuracy of the delay in
    milliseconds. The resolution of the timer event increases with
    smaller <p wResolution> values. To reduce system overhead, use
    the maximum <p wResolution> value appropriate for your application.

    @parm LPTIMECALLBACK | lpFunction | Specifies the procedure address of
    a callback function that is called once upon expiration of a one-shot 
    event or periodically upon expiration of periodic events.

    @parm DWORD | dwUser | Contains user-supplied callback data.

    @parm UINT | wFlags | Specifies the type of timer event, using one of
    the following flags:

    @flag TIME_ONESHOT | Event occurs once, after <p wPeriod> milliseconds.

    @flag TIME_PERIODIC | Event occurs every <p wPeriod> milliseconds.
     
    @rdesc Returns an ID code that identifies the timer event. Returns
    NULL if the timer event was not created. The ID code is also passed to
	the callback function.
 
    @comm Using this function to generate a high-frequency periodic-delay
    event (with a period less than 10 milliseconds) can consume a
	significant portion of the system CPU bandwidth.  Any call to 
    <f timeSetEvent> for a periodic-delay timer 
    must be paired with a call to <f timeKillEvent>.

    The callback function must reside in a DLL.  You don't have to use 
    <f MakeProcInstance> to get a procedure-instance address for the callback
    function.

    @cb void CALLBACK | TimeFunc | <f TimeFunc> is a placeholder for the 
    application-supplied function name.  The actual name must be exported by
    including it in the EXPORTS statement of the module-definition file for
    the DLL.

    @parm UINT | wID | The ID of the timer event.  This is the ID returned
       by <f timeSetEvent>.

    @parm UINT | wMsg | Not used.

    @parm DWORD | dwUser | User instance data supplied to the <p dwUser>
    parameter of <f timeSetEvent>.

    @parm DWORD | dw1 | Not used.

    @parm DWORD | dw2 | Not used.

    @comm Because the callback is accessed at interrupt time, it must
    reside in a DLL, and its code segment must be specified as FIXED
    in the module-definition file for the DLL.  Any data that the
    callback accesses must be in a FIXED data segment as well.  
    The callback may not make any system calls except for <f PostMessage>, 
    <f timeGetSystemTime>, <f timeGetTime>, <f timeSetEvent>, 
    <f timeKillEvent>, <f midiOutShortMsg>, 
    <f midiOutLongMsg>, and <f OutputDebugStr>.
 
    @xref timeKillEvent timeBeginPeriod timeEndPeriod

****************************************************************************/ 

UINT WINAPI timeSetEvent(UINT wDelay, UINT wResolution,
    LPTIMECALLBACK lpFunction, DWORD dwUser, UINT wFlags)
{
    //
    // !!!WARNING DS is not setup right!!! see above
    //
    TIMEREVENT timerEvent;

    V_TCALLBACK(lpFunction, MMSYSERR_INVALPARAM);

    //
    // the first time this is called init the stacks
    // !!!this assumes the first caller will not be at interupt time!!
    //
    if (!(WinFlags & WF_ENHANCED))
        timeStackInit();

    timerEvent.wDelay = wDelay;
    timerEvent.wResolution = wResolution;    
    timerEvent.lpFunction = lpFunction;
    timerEvent.dwUser = dwUser;	    
    timerEvent.wFlags = wFlags;

    return (UINT)timeMessage(TDD_SETTIMEREVENT,(LPARAM)(LPVOID)&timerEvent, (LPARAM)0);
}

/****************************************************************************

    @doc EXTERNAL

    @api UINT | timeGetDevCaps | This function queries the timer device to
    determine its capabilities.
    
    @parm LPTIMECAPS | lpTimeCaps | Specifies a far pointer to a 
        <t TIMECAPS> structure.  This structure is filled with information
        about the capabilities of the timer device.

    @parm UINT | wSize | Specifies the size of the <t TIMECAPS> structure.

    @rdesc Returns zero if successful. Returns TIMERR_NOCANDO if it fails
    to return the timer device capabilities.
 
****************************************************************************/ 

UINT WINAPI timeGetDevCaps(LPTIMECAPS lpTimeCaps, UINT wSize)
{
    //
    // !!!WARNING DS is not setup right!!! see above
    //
    return (UINT)timeMessage(TDD_GETDEVCAPS, (LPARAM)lpTimeCaps, (LPARAM)(DWORD)wSize);
}

/****************************************************************************

    @doc INTERNAL

    @api LRESULT | DefTimerProc |

    This is the timer driver entry point if no timer driver is installed in
    the system.

    @rdesc Returns appop error codes
 
****************************************************************************/ 

LRESULT FAR PASCAL DefTimerProc(DWORD dwID, HDRVR hdrv, UINT msg, LPARAM lParam1, LPARAM lParam2)
{
    //
    // !!!WARNING DS is not setup right!!! if you want/need DS use _loadds
    //
    switch (msg)
    {
	//
	// ask the windows SYSTEM driver for the time, it will be good
	// enough
	//
        case TDD_GETSYSTEMTIME:
	    return GetCurrentTime();

	//
	// timeSetEvent fails with zero not MMSYSERR_NODRIVER
	//
	case TDD_SETTIMEREVENT:
            return 0;

        case TDD_KILLTIMEREVENT:
        case TDD_GETDEVCAPS:
        case TDD_BEGINMINPERIOD:
        case TDD_ENDMINPERIOD:
            return MMSYSERR_NODRIVER;

        default:
            return MMSYSERR_NODRIVER;
    }
}
