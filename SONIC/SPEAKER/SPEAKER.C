/****************************************************************************
 *
 *   speaker - wave driver for PC SPEAKER
 *
 *   MultiMedia wave driver for DavidN's WAVES.DLL
 *
 *   Copyright (c) 1991 Microsoft Corporation.  All Rights Reserved.
 *
 ***************************************************************************/

#include <windows.h>
#include "mmsystem.h"
#include "mmddk.h"
#include "speaker.h"

// per allocation structure for wave device
typedef struct {
    DWORD               dwCallback;     // client's callback
    DWORD               dwInstance;     // client's instance data
    HANDLE              hWave;          // handle for stream
    DWORD               dwFlags;        // allocation flags
    DWORD               dwPosition;     // current position
    PCMWAVEFORMAT       wf;             // wave format
} WAV, NEAR * PWAV;

WORD wVolume;             // volume from 0 to 0xffff
FARPROC fnCheckCursor;    // DISPLAY.CheckCursor

/*****************************************************************************

    internal function prototypes

 ****************************************************************************/ 

void  NEAR PASCAL waveCallback(PWAV pwav, WORD msg, DWORD dw1);
WORD  FAR  PASCAL wodGetDevCaps(LPWAVEOUTCAPS pwc, WORD wSize);
DWORD NEAR PASCAL waveGetPos(PWAV pwav, LPMMTIME lpmmt, WORD wSize);

#pragma alloc_text(_INIT, wodGetDevCaps)
void  FAR PASCAL MemCopy(LPVOID lpDst, LPVOID lpSrc, WORD cnt);

/****************************************************************************
 * @doc INTERNAL
 *
 * @api void | waveCallback | This calls DriverCallback for a WAVEHDR.
 *
 * @parm PWAVEALLOC | pWave | Pointer to wave device.
 *
 * @parm WORD | msg | The message.
 *
 * @parm DWORD | dw1 | message DWORD (dw2 is always set to 0).
 *
 * @rdesc There is no return value.
 ***************************************************************************/
void NEAR PASCAL waveCallback(PWAV pwav, WORD msg, DWORD dw1)
{
    // invoke the callback function, if it exists.  dwFlags contains
    // wave driver specific flags in the LOWORD and generic driver
    // flags in the HIWORD

    if (pwav->dwCallback)
        DriverCallback(pwav->dwCallback,  // user's callback DWORD
            HIWORD(pwav->dwFlags)|DCB_NOSWITCH, // callback flags
            pwav->hWave,                        // handle to the wave device
            msg,                                // the message
            pwav->dwInstance,                   // user's instance data
            dw1,                                // first DWORD
            0L);                                // second DWORD
}

/****************************************************************************
 * @doc INTERNAL
 *
 * @api void | wodGetDevCaps | Get the device capabilities.
 *
 * @parm LPBYTE | lpCaps | Far pointer to a WAVEOUTCAPS structure to
 *      receive the information.
 *
 * @parm WORD | wSize | Size of the WAVEOUTCAPS structure.
 *
 * @rdesc There is no return value.
 ***************************************************************************/
WORD FAR PASCAL wodGetDevCaps(LPWAVEOUTCAPS pwc, WORD wSize)
{
    WAVEOUTCAPS wc;

    wc.wMid = MM_MICROSOFT;
    wc.wPid = 1;
    wc.vDriverVersion = 0x0101;
    wc.dwFormats =
        WAVE_FORMAT_1M08 |
        WAVE_FORMAT_2M08 |
        WAVE_FORMAT_4M08 ;
    wc.wChannels = 1;
    wc.dwSupport = WAVECAPS_VOLUME | WAVECAPS_SYNC;

    LoadString(ghInstance, IDS_PRODUCTNAME, wc.szPname, sizeof(wc.szPname));
    MemCopy(pwc, &wc, min(wSize, sizeof(wc)));
    return MMSYSERR_NOERROR;
}

/****************************************************************************
 * @doc INTERNAL
 *
 * @api DWORD | waveGetPos | Get the stream position in samples.
 *
 * @parm DWORD | dwUser | The DWORD passed to the driver from the open call.
 *
 * @parm LPBYTE | lpInfo | Far pointer to an MMTIME structure.
 *
 * @parm WORD | wSize | Size of the MMTIME structure.
 *
 * @rdesc The return value is zero if successful.
 ***************************************************************************/
DWORD NEAR PASCAL waveGetPos(PWAV pwav, LPMMTIME lpmmt, WORD wSize)
{
    if (wSize < sizeof(MMTIME))
        return MMSYSERR_ERROR;

    switch (lpmmt->wType)
    {
        default:
            lpmmt->wType = TIME_SAMPLES;
            // fall through

        case TIME_SAMPLES:
            lpmmt->u.sample = pwav->dwPosition;
            break;

        case TIME_BYTES:
            lpmmt->u.cb = pwav->dwPosition;
            break;

    }

    return MMSYSERR_NOERROR;
}

BOOL NEAR PASCAL ValidWF(LPPCMWAVEFORMAT pwf)
{
    if (pwf->wf.wFormatTag != WAVE_FORMAT_PCM)
        return FALSE;

    if (pwf->wf.nChannels != 1)
        return FALSE;

    //
    // allow sample rates from 4k - 44.1k,
    //
    if (pwf->wf.nSamplesPerSec < 4000 || pwf->wf.nSamplesPerSec > 44100)
        return FALSE;

    if (pwf->wBitsPerSample != 8)
        return FALSE;

    return TRUE;
}


WORD NEAR PASCAL GetWindowsVersion(void)
{
    WORD w;

    w = LOWORD( GetVersion() );

    return (w << 8) | (w >> 8);
}


/****************************************************************************

    This function conforms to the standard Wave output driver message proc
    (wodMessage), which is documented in mmddk.d.

****************************************************************************/
DWORD FAR PASCAL _loadds wodMessage(WORD id, WORD msg, DWORD dwUser, DWORD dwParam1, DWORD dwParam2)
{
    PWAV            pwav;       // pointer to client information structure
    LPPCMWAVEFORMAT pwf;        // pointer to passed format
    LPWAVEHDR       pwh;
    WORD            v;
    HCURSOR         hcur;

    pwav = (PWAV)dwUser;        // get our PWAV

    switch (msg) {

        case WODM_GETNUMDEVS:
            if (fnCheckCursor == NULL)
                fnCheckCursor = GetProcAddress(GetModuleHandle("DISPLAY"), MAKEINTATOM(104));

            return 1L;

        case WODM_GETDEVCAPS:
            return wodGetDevCaps((LPWAVEOUTCAPS)dwParam1, (WORD)dwParam2);

        case WODM_OPEN:
            // dwParam1 contains a pointer to a WAVEOPENDESC
            // dwParam2 contains wave driver specific flags in the LOWORD
            // and generic driver flags in the HIWORD

            // make sure we can handle the format

            pwf = (LPPCMWAVEFORMAT)((LPWAVEOPENDESC)dwParam1)->lpFormat;

            if (!ValidWF(pwf))
            {
                return WAVERR_BADFORMAT;
            }

            // make sure they can handle a synchonous device
            if (GetWindowsVersion() >= 0x30A && !(dwParam2 & WAVE_ALLOWSYNC))
            {
                return WAVERR_SYNC;
            }

            // did they just want format information?
            if (dwParam2 & WAVE_FORMAT_QUERY)
            {
                return 0L;
            }

            // allocate my per-client structure
            pwav = (PWAV)LocalAlloc(LPTR, sizeof(WAV));

            if (pwav == NULL)
            {
                return MMSYSERR_NOMEM;
            }

            // and fill it with info
            pwav->dwCallback  = ((LPWAVEOPENDESC)dwParam1)->dwCallback;
            pwav->dwInstance  = ((LPWAVEOPENDESC)dwParam1)->dwInstance;
            pwav->hWave       = ((LPWAVEOPENDESC)dwParam1)->hWave;
            pwav->dwFlags     = dwParam2;
            pwav->dwPosition  = 0;
            pwav->wf          = *pwf;

            // give the client my driver dw
            *((LPDWORD)dwUser)=(DWORD)(WORD)pwav;

            //
            // send the caller a open msg
            //
            waveCallback(pwav, WOM_OPEN, 0L);

            return 0L;

        case WODM_CLOSE:
            //
            // send the caller a open msg
            //
            waveCallback(pwav, WOM_CLOSE, 0L);

            // free the allocated memory
            LocalFree((LOCALHANDLE)pwav);

            return 0L;

        case WODM_UNPREPARE:
        case WODM_PREPARE:
            return MMSYSERR_NOTSUPPORTED;

        case WODM_WRITE:
            pwh = (LPWAVEHDR)dwParam1;

            // !!! what about looping!!!???
            #pragma message("Looping does not work, correctly")
            #pragma message("Pause/Restart does not work, correctly")

            hcur = SetCursor(LoadCursor(NULL, IDC_WAIT));
//
// should make sure! display driver has drawn the hour glass
//
            if (fnCheckCursor)
                (*fnCheckCursor)();

            // call WAVES.DLL to play it.
            pwav->dwPosition += PlayWave(pwh->lpData, pwh->dwBufferLength, (unsigned)pwav->wf.wf.nSamplesPerSec);

            SetCursor(hcur);

            // all done! set done bit
            pwh->dwFlags |= WHDR_DONE;

            // invoke the callback function
            waveCallback(pwav, WOM_DONE, (DWORD)pwh);
            return 0L;

        case WODM_GETPOS:
            return waveGetPos(pwav, (LPMMTIME)dwParam1, (WORD)dwParam2);

        case WODM_PAUSE:
        case WODM_RESTART:
        case WODM_BREAKLOOP:
            return MMSYSERR_NOERROR;

        case WODM_RESET:
            pwav->dwPosition = 0;
            return MMSYSERR_NOERROR;

        case WODM_GETPITCH:
        case WODM_SETPITCH:
        case WODM_GETPLAYBACKRATE:
        case WODM_SETPLAYBACKRATE:
            return MMSYSERR_NOTSUPPORTED;

        //
        //  volume ranges from 0=0.00 to 0xFFFF = 10.0
        //
        case WODM_SETVOLUME:
        	wVolume = LOWORD(dwParam1);
            v = uMulDiv(wVolume,MAXVOLUME,0xFFFF);
            init_volume_table(multiplier = v);
            return MMSYSERR_NOERROR;

        case WODM_GETVOLUME:
//            v = uMulDiv(multiplier,0xFFFF,1000);
//            *(LPDWORD)dwParam1 = MAKELONG(v,v);
            *(LPDWORD)dwParam1 = MAKELONG(wVolume,wVolume);
            return MMSYSERR_NOERROR;

        default:
            return MMSYSERR_NOTSUPPORTED;
    }
}

/***************************************************************************
 * @doc INTERNAL
 *
 * @api DWORD | DriverProc | The entry point for an installable driver.
 *                
 * @parm DWORD | dwDriverId | For most messages, <p dwDriverId> is the DWORD
 *     value that the driver returns in response to a <m DRV_OPEN> message.
 *     Each time that the driver is opened, through the <f DrvOpen> API,
 *     the driver receives a <m DRV_OPEN> message and can return an
 *     arbitrary, non-zero value. The installable driver interface
 *     saves this value and returns a unique driver handle to the 
 *     application. Whenever the application sends a message to the
 *     driver using the driver handle, the interface routes the message
 *     to this entry point and passes the corresponding <p dwDriverId>.
 *     This mechanism allows the driver to use the same or different
 *     identifiers for multiple opens but ensures that driver handles
 *     are unique at the application interface layer.
 *
 *     The following messages are not related to a particular open
 *     instance of the driver. For these messages, the dwDriverId
 *     will always be zero.
 *
 *         DRV_LOAD, DRV_FREE, DRV_ENABLE, DRV_DISABLE, DRV_OPEN
 *
 * @parm HANDLE  | hDriver | This is the handle returned to the
 *     application by the driver interface.
 *          
 * @parm WORD | wMessage | The requested action to be performed. Message
 *     values below <m DRV_RESERVED> are used for globally defined messages.
 *     Message values from <m DRV_RESERVED> to <m DRV_USER> are used for
 *     defined driver protocols. Messages above <m DRV_USER> are used
 *     for driver specific messages.
 *
 * @parm DWORD | dwParam1 | Data for this message.  Defined separately for
 *     each message
 *
 * @parm DWORD | dwParam2 | Data for this message.  Defined separately for
 *     each message
 *
 * @rdesc Defined separately for each message. 
 ***************************************************************************/
DWORD FAR PASCAL _loadds DriverProc(DWORD dwID, HANDLE h, WORD msg, DWORD dw1, DWORD dw2)
{
    extern DWORD FAR PASCAL mmDefDriverProc(DWORD, HANDLE, WORD, DWORD, DWORD);

    switch (msg)
    {
        case DRV_LOAD:
        case DRV_FREE:
        case DRV_OPEN:
        case DRV_CLOSE:
        case DRV_ENABLE:
        case DRV_DISABLE:
            return 1L;

        case DRV_INSTALL:
            return DRVCNF_RESTART;

        case DRV_QUERYCONFIGURE:
            return 1L;

        case DRV_CONFIGURE:
            DialogBox(ghInstance, MAKEINTATOM(WAVEADJ), LOWORD(dw1), (FARPROC)WaveAdjWndProc);
            wVolume = uMulDiv(multiplier,0xFFFF,MAXVOLUME);
            return 1L;
    }

    return mmDefDriverProc(dwID, h, msg, dw1, dw2);
}
