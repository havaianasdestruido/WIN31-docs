/*******************************Module*Header*********************************\
* Module Name: mcicda.c
*
* Media Control Architecture Redbook CD Audio Driver
*
* Created: 4/25/90
* Author:  DLL (DavidLe)
*
* History:
*   DavidLe - Based on MCI Pioneer Videodisc Driver
*   MikeRo 12/90 - 1/91
*
* Copyright (c) 1990 Microsoft Corporation
*
\****************************************************************************/

#include <windows.h>
#include <mmsystem.h>
#include <mmddk.h>
#include "mcicda.h"
#include "cda.h"

#define CHECK_MSF

#define RB_TRACK(RB)    (((unsigned char FAR *)&RB)[3])
#define RB_MINUTE(RB)   (((unsigned char FAR *)&RB)[2])
#define RB_SECOND(RB)   (((unsigned char FAR *)&RB)[1])
#define RB_FRAME(RB)    (((unsigned char FAR *)&RB)[0])

#define MCICDA_BAD_TIME 0xFFFFFFFF

HINSTANCE hInstance;

static int wTimerID;
static int nWaitingDrives;

static DriveDataType DriveData[MCIRBOOK_MAX_DRIVES];

// MBR This 

void FAR PASCAL _loadds TimerProc (
HWND hwnd,
UINT uMessage,
UINT uTimer,
DWORD dwParam)
{
    int i;
    WORD wStatus;

    for (i = 0; i < MCIRBOOK_MAX_DRIVES; ++i)
        if (DriveData[i].bActiveTimer)

	// MBR can other conditions beside successful completion of the
	// play cause the != DISC_PLAYING?
	if ((wStatus = CDA_drive_status (i)) != DISC_PLAYING)
        {

            if (--nWaitingDrives <= 0)
                KillTimer (NULL, uTimer);
            DriveData[i].dwPlayTo = MCICDA_BAD_TIME;
            DriveData[i].bActiveTimer = FALSE;

            switch (wStatus)
            {
                case DISC_PLAYING:
                case DISC_PAUSED:
                case DISC_READY:
                    wStatus = MCI_NOTIFY_SUCCESSFUL;
                    break;
                default:
                    wStatus = MCI_NOTIFY_FAILURE;
                    break;
            }
            mciDriverNotify (DriveData[i].hCallback,
                                DriveData[i].wDeviceID, wStatus);
        }
}

static WORD PASCAL NEAR notify (DID didDrive, WORD wDeviceID,
             BOOL wStartTimer, WORD wFlag, LPMCI_GENERIC_PARMS lpParms)
{
    if (DriveData[didDrive].bActiveTimer)
    {
        mciDriverNotify (DriveData[didDrive].hCallback, wDeviceID,
                         MCI_NOTIFY_SUPERSEDED);
        if (--nWaitingDrives <= 0)
            KillTimer (NULL, wTimerID);
        DriveData[didDrive].bActiveTimer = FALSE;
    }

    if (!wStartTimer)
        mciDriverNotify ((HWND)lpParms->dwCallback, wDeviceID,
                         wFlag);
    else
    {
        if (!DriveData[didDrive].bActiveTimer &&
                nWaitingDrives++ == 0)
        {

	    // MBR every 1/10 of a sec. Should this be a parameter?
            wTimerID = SetTimer (NULL, 1, 100, (TIMERPROC)TimerProc);
            if (wTimerID == 0)
                return MCICDAERR_NO_TIMERS;
        }
		    
        DriveData[didDrive].wDeviceID = wDeviceID;
        DriveData[didDrive].bActiveTimer = TRUE;
        DriveData[didDrive].hCallback = (HANDLE)lpParms->dwCallback;
    }
    return 0;
}

static void PASCAL NEAR abort_notify (DID didDrive)
{
    if (DriveData[didDrive].bActiveTimer)
    {
        mciDriverNotify (DriveData[didDrive].hCallback,
                         DriveData[didDrive].wDeviceID,
                         MCI_NOTIFY_ABORTED);
// Kill timer if appropriate
        if (--nWaitingDrives == 0)
            KillTimer (NULL, wTimerID);
        DriveData[didDrive].dwPlayTo = MCICDA_BAD_TIME;
        DriveData[didDrive].bActiveTimer = FALSE;
    }
}

/*
    Return TRUE if the drive is in a playable state
*/

static WORD PASCAL NEAR disc_ready (DID didDrive)
{
    if (CDA_traystate(didDrive) != TRAY_CLOSED)
        return FALSE;

    if (!DriveData[didDrive].bDiscPlayed ||
        CDA_disc_changed (didDrive) == NEW_DISC)

        CDA_num_tracks(didDrive); // MBR calls cda!readDiskInfo as side-effect


    if (!CDA_disc_ready(didDrive))
    {
        CDA_eject(didDrive); // MBR so the drive gets to a known state
        return FALSE;
    }
    return TRUE;
}

static redbook PASCAL NEAR flip3 (redbook rbIn)
{
    redbook rbOut;
    LPSTR lpOut = (LPSTR)&rbOut,
          lpIn = (LPSTR)&rbIn;

    lpOut[0] = lpIn[2];
    lpOut[1] = lpIn[1];
    lpOut[2] = lpIn[0];
    lpOut[3] = 0;

    return rbOut;
}

static redbook PASCAL NEAR flip4 (redbook rbIn)
{
    redbook rbOut;
    LPSTR lpOut = (LPSTR)&rbOut,
          lpIn = (LPSTR)&rbIn;

    lpOut[0] = lpIn[3];
    lpOut[1] = lpIn[2];
    lpOut[2] = lpIn[1];
    lpOut[3] = lpIn[0];

    return rbOut;
}

// MBR Return the absolute redbook time of track sTrack, rbTime into track

static redbook PASCAL NEAR track_time (DID didDrive, short sTrack, redbook rbTime)
{
    redbook rbTemp;

    rbTemp = CDA_track_start (didDrive, sTrack);
    if (rbTemp == INVALID_TRACK)
        return rbTemp;
    return redadd (rbTime, rbTemp);
}

static redbook PASCAL NEAR miltored(DWORD dwMill)
{
    char cReturn[4];
    WORD r1, r2;

    cReturn[3] = 0;

    r1 = (WORD)(dwMill % 60000);

    cReturn[2] = (char) ((dwMill - r1) / 60000);

    r2 = r1 % 1000;

    cReturn[1] = (char) ((r1 - r2) / 1000);

    cReturn[0] = (char) (((DWORD)r2 * 75) / 1000);

    return (redbook)*(DWORD FAR *)cReturn;
}

static DWORD PASCAL NEAR redtomil(redbook rbRed)
{
    LPSTR lpInput = (LPSTR)&rbRed;

// Adding an extra one ms to prevent rounding errors at start
    return (DWORD)lpInput[2] * 60000 + 
           (DWORD)lpInput[1] * 1000 +
           ((DWORD)lpInput[0] * 1000) / 75 +
           1;
}


static DWORD PASCAL NEAR open (WORD wDeviceID, DID didDrive, DWORD dwParam1, LPMCI_OPEN_PARMS lpOpen)
{
    if (dwParam1 & MCI_OPEN_ELEMENT)
        return MCIERR_NO_ELEMENT_ALLOWED;

    if (disc_ready(didDrive) && CDA_drive_status (didDrive) == DISC_PLAYING)
        DriveData[didDrive].bDiscPlayed = TRUE;
    else
        DriveData[didDrive].bDiscPlayed = FALSE;
    DriveData[didDrive].wTimeFormat = MCI_FORMAT_MSF;
    DriveData[didDrive].bActiveTimer = FALSE;
    DriveData[didDrive].dwPlayTo = MCICDA_BAD_TIME;

    DriveData[didDrive].bShareable = (dwParam1 & MCI_OPEN_SHAREABLE) != 0;
    DriveData[didDrive].nUseCount = 1;

    return 0;
}

#define MSF_BITS	((redbook) 0x00FFFFFF)

//
// Take a DWORD time value and convert from current time format into
// redbook.  Return MCICDA_BAD_TIME if out of range
//
static redbook PASCAL NEAR convert_time (DID didDrive, DWORD dwTimeIn)
{
    redbook rbTime;
    short nTrack;

    switch (DriveData[didDrive].wTimeFormat)
    {
        case MCI_FORMAT_MILLISECONDS:
            rbTime = miltored (dwTimeIn);
	    return rbTime;
        case MCI_FORMAT_MSF:
            rbTime = flip3 (dwTimeIn);
            break;
        case MCI_FORMAT_TMSF:
            nTrack = (short)(dwTimeIn & 0xFF);
            if (nTrack > CDA_num_tracks( didDrive))
                return MCICDA_BAD_TIME;
            rbTime = track_time (didDrive, nTrack, flip3 (dwTimeIn >> 8));
            if (rbTime == INVALID_TRACK)
                return MCICDA_BAD_TIME;
            break;
    }

#ifdef CHECK_MSF
    if ((RB_FRAME(rbTime)>74) || (RB_MINUTE(rbTime)>99) ||
	(RB_SECOND(rbTime)>59))
	return MCICDA_BAD_TIME;
#endif

    return rbTime;
}

static DWORD PASCAL NEAR seek (DID didDrive, DWORD dwParam1, LPMCI_SEEK_PARMS lpSeek)
{
    redbook	rbTime = 0;
    LPSTR	lpTime = (LPSTR) &rbTime;
    redbook	rbStart;
    redbook	rbEnd;

    abort_notify (didDrive);

    if ( !disc_ready (didDrive))
        return MCIERR_HARDWARE;

    if ((rbStart = CDA_track_start( didDrive, 1)) == INVALID_TRACK)
        return MCIERR_HARDWARE;

    rbStart &= MSF_BITS;

    if ((rbEnd = CDA_disc_end( didDrive)) == INVALID_TRACK)
        return MCIERR_HARDWARE;

    rbEnd &= MSF_BITS;

    if (dwParam1 & MCI_TO)
    {
        if (dwParam1 & MCI_SEEK_TO_START)
            return MCIERR_FLAGS_NOT_COMPATIBLE;
        if ((rbTime = convert_time (didDrive, lpSeek->dwTo)) == MCICDA_BAD_TIME)
            return MCIERR_OUTOFRANGE;
        // if seek pos is before valid audio return an error
        if ( rbTime < rbStart)
            return MCIERR_OUTOFRANGE;

        // similarly, if seek pos is past end of disk return an error
        else if (rbTime > rbEnd)
            return MCIERR_OUTOFRANGE;
    } else if (dwParam1 & MCI_SEEK_TO_START)
        rbTime = rbStart;
    else if (dwParam1 & MCI_SEEK_TO_END)
        rbTime = rbEnd;
    else
        return MCIERR_MISSING_PARAMETER;

    // send seek command to driver
    if (CDA_seek_audio (didDrive, rbTime) != COMMAND_SUCCESSFUL)
        return MCIERR_HARDWARE;
    if (CDA_pause_audio (didDrive) != COMMAND_SUCCESSFUL)
        return MCIERR_HARDWARE;

    DriveData[didDrive].bDiscPlayed = TRUE;

    return 0;
}

// If the wait flag is set then wait until the device is no longer playing
// Return TRUE if BREAK was pressed
static BOOL PASCAL NEAR wait (DWORD dwParam1, DID didDrive, WORD wDeviceID)
{
    if (dwParam1 & MCI_WAIT)
	// mbr - what if an error breaks this loop?
	while (CDA_drive_status (didDrive) == DISC_PLAYING)
            if (mciDriverYield (wDeviceID) != 0)
                return TRUE;
    return FALSE;
}

static DWORD PASCAL NEAR play (WORD wDeviceID, DID didDrive, DWORD dwParam1, LPMCI_PLAY_PARMS lpPlay,
            BOOL FAR *bBreak)
{
    redbook rbFrom, rbLen, rbTo;
    redbook	dLen, dStart, dEnd;
    BOOL bAbort = FALSE;

    if (!disc_ready (didDrive))	// MBR could return more specific error
        return MCIERR_HARDWARE;

    // do we have both from and to parameters?
    // If so then do a "seek" instead
    if ((dwParam1 & (MCI_FROM | MCI_TO)) == (MCI_FROM | MCI_TO))
	if (lpPlay->dwTo == lpPlay->dwFrom)
        // Convert a 'play x to x' into 'seek to x'
        {
	    MCI_SEEK_PARMS Seek;

	    Seek.dwTo = lpPlay->dwFrom;
	    Seek.dwCallback = lpPlay->dwCallback;
	    return seek(didDrive, dwParam1, (LPMCI_SEEK_PARMS)&Seek);
        }

    // mask is to ignore track number in the upper byte
    // which appears at some times
    dStart = CDA_track_start( didDrive, 1) & MSF_BITS;
    dEnd = CDA_disc_end( didDrive) & MSF_BITS;

    if (dwParam1 & MCI_TO)
    {
        if ((rbTo = convert_time (didDrive, lpPlay->dwTo))
            == MCICDA_BAD_TIME)
	    return MCIERR_OUTOFRANGE;
    } else
        rbTo = dEnd;

    if (dwParam1 & MCI_FROM)
    {
        if ((rbFrom = convert_time (didDrive, lpPlay->dwFrom))
            == MCICDA_BAD_TIME)
	    return MCIERR_OUTOFRANGE;
    } else // no FROM
    {
// If the disk has never played the current position is indeterminate so
// we must start from the beginning
	if (!DriveData[didDrive].bDiscPlayed)
        {
	    // Initial position is at the beginning of track 1
            rbFrom = track_time (didDrive, (short)1, (redbook)0);
            if (rbFrom == INVALID_TRACK)
                return MCIERR_HARDWARE;
        } else if ((!(dwParam1 & MCI_TO) ||
                    rbTo == DriveData[didDrive].dwPlayTo) &&
                    CDA_drive_status (didDrive) == DISC_PLAYING)
	    // Disc is playing and no (or redundent) "to" position was
            // specified so do nothng
            goto exit_fn;
        else
        {
           CDA_time_info (didDrive, NULL, &rbFrom);
	    // Current position in track 0 means play starting from track 1
            if (((LPSTR)&rbFrom)[3] == 0)
            {
                rbFrom = track_time (didDrive, (short)1, (redbook)0);
                if (rbFrom == INVALID_TRACK)
                    return MCIERR_HARDWARE;
            }
            rbFrom &= MSF_BITS;
// Some drives (SONY) will return an illegal position
            if (rbFrom < dStart)
                rbFrom = dStart;
        }
    }

    rbFrom &= MSF_BITS;

    // max len is from "from" to end of disk
    dLen = redadd(reddiff( dEnd, rbFrom), 1) & MSF_BITS;

    if (dwParam1 & MCI_TO)
    {
        if (rbFrom > rbTo || rbTo > dEnd)
            return MCIERR_OUTOFRANGE;

        rbLen = redadd(reddiff (rbTo, rbFrom), 1);
    } else
        rbLen = dLen;
    
    // if From is before audio start return an error
    if ( rbFrom < dStart)
        return MCIERR_OUTOFRANGE;

    // if From past end of disk, error
    if ( rbFrom > dEnd)
	return MCIERR_OUTOFRANGE;

    rbLen &= MSF_BITS;

    // if len plays past end of disk, then play until the end
    if ( rbLen > dLen)
	    rbLen = dLen;
		   
    // send play command to driver
    if (CDA_play_audio(didDrive, rbFrom, rbLen)
        != COMMAND_SUCCESSFUL)
        return MCIERR_HARDWARE;  // values should be vaild so err is hard

    DriveData[didDrive].bDiscPlayed = TRUE;

exit_fn:;
// Abort if either from or (a new) to position is specified
    if (dwParam1 & MCI_FROM || rbTo != DriveData[didDrive].dwPlayTo)
        abort_notify (didDrive);

    *bBreak = wait(dwParam1, didDrive, wDeviceID);

    DriveData[didDrive].dwPlayTo = rbTo;

    return 0;
}

static DWORD PASCAL NEAR getdevcaps (DID didDrive, DWORD dwParam1, LPMCI_GETDEVCAPS_PARMS lpCaps)
{
    DWORD dwReturn = 0;

    if (!(dwParam1 & MCI_GETDEVCAPS_ITEM))
        return MCIERR_MISSING_PARAMETER;

    switch (lpCaps->dwItem)
    {
        case MCI_GETDEVCAPS_CAN_RECORD:
        case MCI_GETDEVCAPS_CAN_SAVE:
        case MCI_GETDEVCAPS_HAS_VIDEO:
        case MCI_GETDEVCAPS_USES_FILES:
        case MCI_GETDEVCAPS_COMPOUND_DEVICE:
            lpCaps->dwReturn = MAKEMCIRESOURCE(FALSE, MCI_FALSE);
            dwReturn = MCI_RESOURCE_RETURNED;
            break;
        case MCI_GETDEVCAPS_HAS_AUDIO:
        case MCI_GETDEVCAPS_CAN_EJECT: // mbr - bogus...
        case MCI_GETDEVCAPS_CAN_PLAY:
            lpCaps->dwReturn = MAKEMCIRESOURCE(TRUE, MCI_TRUE);
            dwReturn = MCI_RESOURCE_RETURNED;
            break;
        case MCI_GETDEVCAPS_DEVICE_TYPE:
            lpCaps->dwReturn = MAKEMCIRESOURCE(MCI_DEVTYPE_CD_AUDIO, MCI_DEVTYPE_CD_AUDIO);
            dwReturn = MCI_RESOURCE_RETURNED;
            break;
        default:
            dwReturn = MCIERR_UNSUPPORTED_FUNCTION;
            break;
    }

    return dwReturn;
}

static DWORD PASCAL NEAR status (DID didDrive, DWORD dwParam1, LPMCI_STATUS_PARMS lpStatus)
{
    DWORD dwReturn = 0;

    if (!(dwParam1 & MCI_STATUS_ITEM))
        return MCIERR_MISSING_PARAMETER;

    switch (lpStatus->dwItem)
    {
        int n;

        case MCI_STATUS_MEDIA_PRESENT:
            if (CDA_traystate(didDrive) != TRAY_OPEN &&
                CDA_disc_ready(didDrive))
                lpStatus->dwReturn = MAKEMCIRESOURCE(TRUE, MCI_TRUE);
            else
                lpStatus->dwReturn = MAKEMCIRESOURCE(FALSE, MCI_FALSE);
            dwReturn = MCI_RESOURCE_RETURNED;
            break;
        case MCI_STATUS_READY:
            switch (CDA_drive_status (didDrive))
            {
                case DISC_PLAYING:
                case DISC_PAUSED:
                case DISC_READY:
                    lpStatus->dwReturn = MAKEMCIRESOURCE(TRUE, MCI_TRUE);
                    break;
                default:
                    lpStatus->dwReturn = MAKEMCIRESOURCE(FALSE, MCI_FALSE);
                    break;
            }
            dwReturn = MCI_RESOURCE_RETURNED;
            break;
        case MCI_STATUS_MODE:
        {
            switch (CDA_drive_status (didDrive))
            {
                case DISC_PLAYING:
                    n = MCI_MODE_PLAY;
                    break;
                case DISC_PAUSED:
                    n = MCI_MODE_PAUSE;
                    break;
                case DISC_READY:
                    n = MCI_MODE_STOP;
                    break;
                default:
                    if (CDA_traystate (didDrive) == TRAY_OPEN)
                        n = MCI_MODE_OPEN;
                    else
                        n = MCI_MODE_NOT_READY;
                    break;
            }
            lpStatus->dwReturn = MAKEMCIRESOURCE(n, n);
            dwReturn = MCI_RESOURCE_RETURNED;
            break;
        }
        case MCI_STATUS_TIME_FORMAT:
            n = DriveData[didDrive].wTimeFormat;
	    lpStatus->dwReturn = MAKEMCIRESOURCE(n,
                                                 n + MCI_FORMAT_RETURN_BASE);
            dwReturn = MCI_RESOURCE_RETURNED;
            break;
        case MCI_STATUS_POSITION:
        {
            redbook tracktime, disctime;

            if (dwParam1 & MCI_TRACK)
            {
                short n;

                if (dwParam1 & MCI_STATUS_START)
                    return MCIERR_FLAGS_NOT_COMPATIBLE;

                if (!disc_ready(didDrive))
                    return MCIERR_HARDWARE;
                if ((n = CDA_num_tracks (didDrive)) == 0)
                    return MCIERR_HARDWARE;
                if (!lpStatus->dwTrack || lpStatus->dwTrack > (DWORD)n)
                    return MCIERR_OUTOFRANGE;
                lpStatus->dwReturn =
                    CDA_track_start (didDrive, (short)lpStatus->dwTrack);
                switch (DriveData[didDrive].wTimeFormat)
                {
                    case MCI_FORMAT_MILLISECONDS:
                        lpStatus->dwReturn = redtomil (lpStatus->dwReturn);
                        dwReturn = 0;
                        break;
                    case MCI_FORMAT_TMSF:
                        lpStatus->dwReturn = lpStatus->dwTrack;
                        dwReturn = MCI_COLONIZED4_RETURN;
                        break;
                    case MCI_FORMAT_MSF:
                        lpStatus->dwReturn = flip3 (lpStatus->dwReturn);
                        dwReturn = MCI_COLONIZED3_RETURN;
                        break;
                }
            } else if (dwParam1 & MCI_STATUS_START)
            {
                if (!disc_ready(didDrive))
                    return MCIERR_HARDWARE;
                if ((n = CDA_num_tracks (didDrive)) == 0)
                    return MCIERR_HARDWARE;
                lpStatus->dwReturn =
                    CDA_track_start (didDrive, 1);
                switch (DriveData[didDrive].wTimeFormat)
                {
                    case MCI_FORMAT_MILLISECONDS:
                        lpStatus->dwReturn = redtomil (lpStatus->dwReturn);
                        dwReturn = 0;
                        break;
                    case MCI_FORMAT_TMSF:
                        lpStatus->dwReturn = 1;
                        dwReturn = MCI_COLONIZED4_RETURN;
                        break;
                    case MCI_FORMAT_MSF:
                        lpStatus->dwReturn = flip3 (lpStatus->dwReturn);
                        dwReturn = MCI_COLONIZED3_RETURN;
                        break;
                }
            } else
            {
                if (!DriveData[didDrive].bDiscPlayed)
                {
                    tracktime = 0;
                    RB_TRACK (tracktime) = 1;
                    if (!disc_ready(didDrive))
                        return MCIERR_HARDWARE;
                    disctime = CDA_track_start( didDrive, 1);
                } else if (CDA_time_info(didDrive, &tracktime, &disctime) !=
                           COMMAND_SUCCESSFUL)
                    return MCIERR_HARDWARE;
                    
                if (RB_TRACK(tracktime) == 0)
                {
                    tracktime = (redbook)0;
                    disctime = (redbook)0;
                }
                switch (DriveData[didDrive].wTimeFormat)
                {
                    case MCI_FORMAT_MILLISECONDS:
                        lpStatus->dwReturn = redtomil (disctime);
                        dwReturn = 0;
                        break;
                    case MCI_FORMAT_MSF:
                        lpStatus->dwReturn = flip3(disctime);
                        dwReturn = MCI_COLONIZED3_RETURN;
                        break;
                    case MCI_FORMAT_TMSF:
                        lpStatus->dwReturn = flip4 (tracktime);
                        dwReturn = MCI_COLONIZED4_RETURN;
                        break;
                }
            }
            break;
        }
        case MCI_STATUS_LENGTH:
            if (!disc_ready(didDrive))
                return MCIERR_HARDWARE;

            if (dwParam1 & MCI_TRACK)
            {
                lpStatus->dwReturn =
                    CDA_track_length (didDrive, (short)lpStatus->dwTrack);
	        if (lpStatus->dwReturn == INVALID_TRACK)
		    return MCIERR_OUTOFRANGE;
                switch (DriveData[didDrive].wTimeFormat)
                {
                    case MCI_FORMAT_MILLISECONDS:
                        lpStatus->dwReturn = redtomil (lpStatus->dwReturn);
                        dwReturn = 0;
                        break;
                    case MCI_FORMAT_MSF:
                    case MCI_FORMAT_TMSF:
                        lpStatus->dwReturn = flip3(lpStatus->dwReturn);
                        dwReturn = MCI_COLONIZED3_RETURN;
                        break;
                }
            } else
            {
// Subtract one to match SEEK_TO_END
                lpStatus->dwReturn = CDA_disc_length (didDrive);
                switch (DriveData[didDrive].wTimeFormat)
                {
                    case MCI_FORMAT_MILLISECONDS:
                        lpStatus->dwReturn = redtomil (lpStatus->dwReturn);
                        dwReturn = 0;
                        break;
                    case MCI_FORMAT_MSF:
                    case MCI_FORMAT_TMSF:
                        lpStatus->dwReturn = flip3(lpStatus->dwReturn);
                        dwReturn = MCI_COLONIZED3_RETURN;
                        break;
                }
            }
            break;
        case MCI_STATUS_NUMBER_OF_TRACKS:
            if (!disc_ready(didDrive))
                return MCIERR_HARDWARE;

            lpStatus->dwReturn = (DWORD)CDA_num_tracks (didDrive);
            dwReturn = 0;
            break;
        case MCI_STATUS_CURRENT_TRACK:
        {
            redbook tracktime;

            if (!DriveData[didDrive].bDiscPlayed)
                lpStatus->dwReturn = 1;
            else
            {
                if (CDA_time_info(didDrive, &tracktime, NULL) !=
                    COMMAND_SUCCESSFUL)
                    return MCIERR_HARDWARE;

                lpStatus->dwReturn = RB_TRACK (tracktime);
            }
            break;
        }
        default:
            dwReturn = MCIERR_UNSUPPORTED_FUNCTION;
            break;
    }

    return dwReturn;
}

static WORD PASCAL NEAR close (WORD wDeviceID, DID didDrive)
{
    if (--DriveData[didDrive].nUseCount == 0)
        CDA_terminate_audio ();

// Abort any notify if the use count is 0 or if the notify is for the device
// being closed
    if (DriveData[didDrive].nUseCount == 0 ||
        wDeviceID == DriveData[didDrive].wDeviceID)

        abort_notify (didDrive);

    return 0;
}

static WORD PASCAL NEAR stop_pause (WORD wMessage, WORD wDeviceID, DID didDrive, DWORD dwParam1,
                 LPMCI_GENERIC_PARMS lpGeneric)
{
    if (!disc_ready (didDrive))
        return MCIERR_HARDWARE;

    abort_notify (didDrive);

    if ((wMessage == MCI_STOP ? CDA_stop_audio(didDrive) :
                                CDA_pause_audio(didDrive))
        != COMMAND_SUCCESSFUL)
            return MCIERR_HARDWARE;

    return 0;
}

// MBR cda.c!SendDriverReq masks off the actual error bits and just
// leaves the upper bit set - this is ok for now. There exists
// no seperate "command is known but not supported" error at
// the driver level, so if the driver returns "unrecognized
// command", we return "unsupported function".

#define	ERRQ(X) (((X)==0) ? MCIERR_UNSUPPORTED_FUNCTION : 0)

static WORD PASCAL NEAR set (DID didDrive, DWORD dwParam1, LPMCI_SET_PARMS lpSet)
{
    WORD wErr = 0;
    
    dwParam1 &= ~(MCI_NOTIFY | MCI_WAIT);
    if (!dwParam1)
	return MCIERR_MISSING_PARAMETER;
	
    if (dwParam1 & MCI_SET_TIME_FORMAT)
    {
        WORD wFormat = (WORD)lpSet->dwTimeFormat;

        switch (wFormat)
        {
            case MCI_FORMAT_MILLISECONDS:
            case MCI_FORMAT_MSF:
            case MCI_FORMAT_TMSF:
                DriveData[didDrive].wTimeFormat = wFormat;
                break;
            default:
                wErr = MCIERR_BAD_TIME_FORMAT;
                break;
        }
    } 

    if (!wErr && (dwParam1 & MCI_SET_DOOR_OPEN))
    {
        abort_notify (didDrive);
        CDA_stop_audio (didDrive);
        wErr = ERRQ( CDA_eject (didDrive));
        DriveData[didDrive].bDiscPlayed = FALSE;
    } 

    if (!wErr && (dwParam1 & MCI_SET_AUDIO))
    {
        WORD wVolume;
        if (dwParam1 & MCI_SET_ON && dwParam1 & MCI_SET_OFF)
            return MCIERR_FLAGS_NOT_COMPATIBLE;

        if (dwParam1 & MCI_SET_ON)
            wVolume = 255;
        else if (dwParam1 & MCI_SET_OFF)
            wVolume = 0;
        else
            return MCIERR_MISSING_PARAMETER;

        switch (lpSet->dwAudio)
        {
            case MCI_SET_AUDIO_ALL:
                if (CDA_set_audio_volume (didDrive, 0, wVolume)
                        != COMMAND_SUCCESSFUL ||
                    CDA_set_audio_volume (didDrive, 1, wVolume)
                        != COMMAND_SUCCESSFUL)
                    wErr = MCIERR_HARDWARE;
                break;
            case MCI_SET_AUDIO_LEFT:
                if (CDA_set_audio_volume (didDrive, 0, wVolume)
                        != COMMAND_SUCCESSFUL)
                    wErr = MCIERR_HARDWARE;
                break;
            case MCI_SET_AUDIO_RIGHT:
                if (CDA_set_audio_volume (didDrive, 1, wVolume)
                        != COMMAND_SUCCESSFUL)
                    wErr = MCIERR_HARDWARE;
                break;
        }
    }

    if (!wErr && dwParam1 & MCI_SET_DOOR_CLOSED)
        wErr = ERRQ( CDA_closetray (didDrive));
    
    return wErr;
}

static DWORD PASCAL NEAR info (DID didDrive, DWORD dwParam1, LPMCI_INFO_PARMS lpInfo)
{
    register WORD wReturnBufferLength;

    wReturnBufferLength = LOWORD(lpInfo->dwRetSize);

    if (!lpInfo->lpstrReturn || !wReturnBufferLength)
        return MCIERR_PARAM_OVERFLOW;

    if (dwParam1 & MCI_INFO_PRODUCT)
    {
	*(lpInfo->lpstrReturn) = '\0';
	lpInfo->dwRetSize = (DWORD)LoadString(hInstance, IDS_PRODUCTNAME, lpInfo->lpstrReturn, wReturnBufferLength);
        return 0;
    } else
        return MCIERR_MISSING_PARAMETER;
}

/*
 * @doc INTERNAL MCIRBOOK
 *
 * @api DWORD | mciDriverEntry | Single entry point for MCI drivers
 *
 * @parm WORD | wDeviceID | The MCI device ID
 *
 * @parm UINT | message | The requested action to be performed.
 *
 * @parm LPARAM | lParam1 | Data for this message.  Defined seperately for
 * each message
 *
 * @parm LPARAM | lParam2 | Data for this message.  Defined seperately for
 * each message
 *
 * @rdesc Defined seperately for each message.
 *
 */
DWORD FAR PASCAL CD_MCI_Handler (WORD wDeviceID,
                                 UINT message, LPARAM lParam1,
                                 LPARAM lParam2)
{
    DID didDrive;
    LPMCI_GENERIC_PARMS lpGeneric = (LPMCI_GENERIC_PARMS)lParam2;
    BOOL bDelayed = FALSE;
    DWORD dwErr = 0, wNotifyErr;
    DWORD dwPlayTo = MCICDA_BAD_TIME;
    WORD wNotifyStatus = MCI_NOTIFY_SUCCESSFUL;


//    if (message != MCI_OPEN_DRIVER)
//    {
/* Find the channel number given the device ID */
        didDrive = (DID)mciGetDriverData (wDeviceID);
//    }

    switch (message)
    {
        case MCI_OPEN_DRIVER:
            if (DriveData[didDrive].nUseCount > 0)
            {
// This drive is already open as another MCI device
                if ((DWORD)lParam1 & MCI_OPEN_SHAREABLE &&
                    DriveData[didDrive].bShareable)
// Shareable was specified so just increment the use count
                    ++DriveData[didDrive].nUseCount;
                else
                    dwErr = MCIERR_MUST_USE_SHAREABLE;
            }
            else
                dwErr = open (wDeviceID, didDrive, (DWORD)lParam1, (LPMCI_OPEN_PARMS)lParam2);
/*	
	    if (!dwErr)
	    {
                if (CDA_set_audio_volume (didDrive, 0, 255)
                        != COMMAND_SUCCESSFUL ||
                    CDA_set_audio_volume (didDrive, 1, 255)
                        != COMMAND_SUCCESSFUL)
                    dwErr = MCIERR_HARDWARE;
            }
*/
            break;

        case MCI_CLOSE_DRIVER:
            dwErr = close (wDeviceID, didDrive);
            break;

        case MCI_PLAY:
        {
            BOOL bBreak = FALSE;
            dwErr = play (wDeviceID, didDrive, (DWORD)lParam1, (LPMCI_PLAY_PARMS)lParam2, &bBreak);

            if (dwErr == 0 && (DWORD)lParam1 & MCI_WAIT && (DWORD)lParam1 & MCI_NOTIFY)
            {
        	switch (CDA_drive_status (didDrive))
                {
                    case DISC_PLAYING:
                    case DISC_PAUSED:
                    case DISC_READY:
                        break;
                    default:
                        wNotifyStatus = MCI_NOTIFY_FAILURE;
                        break;
                }
            }

// If MCI_WAIT is not set or if the wait loop was broken out of then delay
            if (!((DWORD)lParam1 & MCI_WAIT) || bBreak)
                bDelayed = TRUE;
            break;
        }

        case MCI_SEEK:
            dwErr = seek (didDrive, (DWORD)lParam1, (LPMCI_SEEK_PARMS)lParam2);
            break;

        case MCI_STOP:
        case MCI_PAUSE: // fall through
// NOTE:  PAUSE is the same as stop for now because its too much code this
// late to fake PAUSE so that PAUSE-PAUSE does not go to stop and so
// PAUSE from STOP goes to PAUSE
            dwErr = stop_pause (MCI_STOP, wDeviceID, didDrive, (DWORD)lParam1,
                                (LPMCI_GENERIC_PARMS)lParam2);
            break;

        case MCI_GETDEVCAPS:
            dwErr = getdevcaps (didDrive, (DWORD)lParam1,
                                (LPMCI_GETDEVCAPS_PARMS)lParam2);
            break;

        case MCI_STATUS:
            dwErr = status (didDrive, (DWORD)lParam1, (LPMCI_STATUS_PARMS)lParam2);
            break;

        case MCI_SET:
            dwErr = set (didDrive, (DWORD)lParam1, (LPMCI_SET_PARMS)lParam2);
            break;

        case MCI_INFO:
            dwErr = info (didDrive, (DWORD)lParam1, (LPMCI_INFO_PARMS)lParam2);
            break;

        case MCI_RECORD:
        case MCI_LOAD:
        case MCI_SAVE:
        case MCI_RESUME:
            return MCIERR_UNSUPPORTED_FUNCTION;
            
        default:
            return MCIERR_UNRECOGNIZED_COMMAND;
    } /* switch */

    if ((DWORD)lParam1 & MCI_NOTIFY && LOWORD (dwErr) == 0)
        if ((wNotifyErr = 
                notify (didDrive, wDeviceID,  bDelayed, wNotifyStatus,
                        (LPMCI_GENERIC_PARMS)lParam2)) != 0)
            return wNotifyErr;

    return dwErr;
}
