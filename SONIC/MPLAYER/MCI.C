/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/*
 * mci.c
 *
 * This file contains the routines which the player uses to interact with the
 * Media Control Interface (MCI).
 *
 */


/* include files */

#include <windows.h>
#include <mmsystem.h>
#include "mplayer.h"

static LPSTR FileName(LPSTR szPath);
static BOOL NEAR PASCAL CheckErrorMCI(DWORD dwRet);

//
// we will either send every command with a MCI_NOTIFY, or we will
// not.
//

//#define F_NOTIFY  MCI_NOTIFY
  #define F_NOTIFY  0

/*
 * global variables
 *
 * <gwDeviceID> is the MCI device ID of the currently-open device, or NULL
 * if no device is open.  <gdwMediaLength> is the length of the entire medium
 * in milliseconds.  If <gwDeviceID> is not NULL, then:
 *   -- <gwNumTracks> is the number of tracks on the medium, or 0 if the
 *	medium doesn't support tracks
 *   -- <gwFirstTrack> is the number of the first track, currently constrained
 *	to be 0 or 1.
 *   -- <gadwTrackStart> is an array; the i-th element specifies the position
 *      of track i (starting from track 0), in milliseconds from the beginning
 *      of the medium
 *   -- <gfCanEject> is TRUE if the medium can be ejected
 *
 */

WORD            gwDeviceID;            /* MCI device ID of the current device */
DWORD           gdwMediaLength;        /* length in msec of the entire medium */
DWORD           gdwMediaStart;         /* start time in msec of medium        */
WORD            gwNumTracks;           /* # of tracks in the medium           */ 
WORD		gwFirstTrack;	       /* # of first track		      */
DWORD NEAR *    gadwTrackStart;        /* array of track start positions      */
BOOL            gfCanEject;            /* can the medium be ejected?          */
BOOL            gfUsesFrames;          /* Does it use frames, not milliseconds? */
DWORD           gdwLastSeekToPosition; /* Last requested seek position        */

static SZCODE   aszMPlayerAlias[]  = "zyzsmag";
static SZCODE   aszStatusCommand[] = "status zyzsmag mode";

/*
 * fOK = OpenMCI(szFile, szDevice)
 *
 * Open the file/device combination of <szFile> and <szDevice>.
 * <szFile> may be "" if a "pure device" (e.g. "CDAudio") is to be opened.
 * <szDevice> may be "" if a file is to be opened with an implicit type.
 * However, <szFile> and <szDevice> may not both be "".
 *
 * On success, return TRUE.  On failure, display an error message and
 * return FALSE.
 *
 */

BOOL FAR PASCAL OpenMCI(szFile, szDevice)

LPSTR   szFile;             /* name of the media file to be loaded (or "")    */
LPSTR   szDevice;           /* name of the device to be opened (or "")        */

{
    MCI_OPEN_PARMS      mciOpen;    /* Structure used to pass parameters
                                        along with an MCI_OPEN command        */
    MCI_SET_PARMS	mciSet;	    /* Structure for MCI_SET command */
    DWORD               dwFlags;    /* command flags passed as part of the
                                        various MCI commands                  */
    DWORD               dw;         /* variable holding the return value of
                                        the various MCI commands              */
    MCI_GETDEVCAPS_PARMS    mciGDC;
    HCURSOR		    hcurPrev = NULL;/* handle to the pre-hourglass cursor     */
   

    /*
     * This application is designed to handle only one device at a time,
     * so before opening a new device we should close the device that is
     * currently open (if there is one).
     *
     */

    CloseMCI(TRUE);  

    /*
     * Show the hourglass cursor -- who knows how long this stuff
     * will take
     */

    hcurPrev = SetCursor(LoadCursor(NULL, IDC_WAIT));

    DPF("MCIOpen: Device = '%s', File = '%s'\n",szDevice, szFile);

    mciOpen.lpstrAlias = aszMPlayerAlias;
    dwFlags = MCI_OPEN_ALIAS;

    if (szFile == NULL || szFile[0] == 0) {

        /* Open a fileless (simple) device (e.g. "CDAudio") */

        mciOpen.lpstrDeviceType = szDevice;
        dwFlags |= MCI_OPEN_TYPE;
    } else if (szDevice == NULL || szDevice[0] == 0) {
        /*
         * Open a file; the correct device is determined implicitly by the
         * filename extension.
         *
         */

        mciOpen.lpstrElementName = szFile;
        mciOpen.lpstrDeviceType = NULL;
        dwFlags |= MCI_OPEN_ELEMENT;
    } else {

        /* Open a file with an explicitly specified device */

        mciOpen.lpstrDeviceType = szDevice;
        mciOpen.lpstrElementName = szFile;
        dwFlags |= MCI_OPEN_ELEMENT | MCI_OPEN_TYPE;
    }
    
    /*
     * Now that we have filled the parameter structure appropriately and
     * supplied the correct flags, send the actual MCI_OPEN message.
     *
     */

    dw = mciSendCommand(NULL, MCI_OPEN, dwFlags, (DWORD) (LPSTR) &mciOpen);

    DPF("MCI_OPEN returned %lu, wDeviceID=%u\n", dw, mciOpen.wDeviceID);

    if (hcurPrev)
	SetCursor(hcurPrev);

    /*
     * Remember to update the media information and the caption when
     * UpdateDisplay() is next called.
     *
     */

    gfValidMediaInfo = FALSE;
    gfValidCaption = FALSE;

    /* If the open was unsuccessful, display an error message and return */

    if (dw == MCIERR_DEVICE_OPEN ||       /* nonshareable device already open */
        dw == MCIERR_MUST_USE_SHAREABLE) {
	Error(ghwndApp, IDS_DEVICEINUSE);
        return FALSE;
    }

    if (dw != 0) {                     /* some other error */
        CheckErrorMCI(dw);       //Error(ghwndApp, IDS_CANTOPENFILEDEV);
        return FALSE;
    }
    
    /* The open was successful, so retain the MCI device ID for later use */
 
    gwDeviceID = mciOpen.wDeviceID;

    //
    //  now query the device and see what it can do
    //
    mciGDC.dwItem = MCI_GETDEVCAPS_CAN_PLAY;
    dw = mciSendCommand(mciOpen.wDeviceID, MCI_GETDEVCAPS,
        MCI_GETDEVCAPS_ITEM, (DWORD) (LPSTR) &mciGDC);
    
    if (dw != 0) {
        /* Should this be a different error? */
        CheckErrorMCI(dw);
	CloseMCI(TRUE);
	return FALSE;
    }

    if (!((BOOL) mciGDC.dwReturn)) {
	Error(ghwndApp, IDS_DEVICECANNOTPLAY);
	CloseMCI(TRUE);
	return FALSE;	
    }
    
    /* Experimental: don't close the device until we're sure... */
    // CloseMCI(TRUE);
    
    /* Store the displayable file/device name in <gachFileDevice> */

    if (szFile == NULL || szFile[0] == 0) {
        /* It's a device -- display the device name */
        lstrcpy(gachFileDevice, garMciDevices[gwCurDevice].szDeviceName);
    } else {
        /* It's a file -- display the filename without the path */
        lstrcpy(gachFileDevice, FileName(szFile));
    }

    /* For now, assume that the pause command works. */
    gfDisablePause = FALSE;
    
    /* Set all time measurement to be in milliseconds, for convenience */

    mciSet.dwTimeFormat = MCI_FORMAT_MILLISECONDS;
    
    dw = mciSendCommand(gwDeviceID, MCI_SET, MCI_SET_TIME_FORMAT,
        (DWORD) (LPSTR) &mciSet);

    DPF("MCI_SET TIME FORMAT (MCI_MILLISECONDS) returned %lu\n", dw);

    if (dw != 0) {
	
	/* Couldn't get milliseconds, try "frames"... */

	mciSet.dwTimeFormat = MCI_FORMAT_FRAMES;

	dw = mciSendCommand(gwDeviceID, MCI_SET, MCI_SET_TIME_FORMAT,
	    (DWORD) (LPSTR) &mciSet);

        DPF("MCI_SET TIME FORMAT (MCI_FRAMES) returned %lu\n", dw);

	if (dw != 0) {
            Error(ghwndApp, IDS_NOGOODTIMEFORMATS);
	    CloseMCI(TRUE);
	    return FALSE;
	}
    }
    
    gfUsesFrames = (mciSet.dwTimeFormat == MCI_FORMAT_FRAMES);
    
    /* Turn on the update-display timer so the display is updated regularly */

    EnableTimer(TRUE);

    return TRUE;
}


/*
 * UpdateMCI()
 *
 * Update <gfCanEject>, <gdwMediaLength>, <gwNumTracks>, and <gadwTrackStart>
 * to agree with what MCI knows them to be.
 *
 */

void FAR PASCAL UpdateMCI(void)

{
    MCI_STATUS_PARMS        mciStatus;     /* Structure used to pass parameters
                                             along with an MCI_STATUS command */ 
    MCI_GETDEVCAPS_PARMS    mciGetDevCaps; /* Structure used to pass parameters
                                             along with an MCI_GETDEVCAPS cmd */
    DWORD                   dw;            /* variable holding the return value
                                             of the various MCI commands      */
    HCURSOR		    hcurPrev = NULL;/* handle to the pre-hourglass cursor     */
    MCI_SET_PARMS	mciSet;		    /* Structure for MCI_SET command */

    
    /* If no device is currently open, then there's nothing to update */

    if (gwDeviceID == NULL) {
	InvalidateRect(ghwndMap, NULL, TRUE);
        return;
    }

    /*
     * Show the hourglass cursor -- who knows how long this stuff
     * will take
     */

    hcurPrev = SetCursor(LoadCursor(NULL, IDC_WAIT));

    /*
     * This function may fail (due to I/O error etc.), but we might as
     * well say that the media information is valid now, because otherwise
     * we'll just get into an endless loop.
     *
     */

    gfValidMediaInfo = TRUE;

    /* Find out if the media can be ejected */

    mciGetDevCaps.dwItem = MCI_GETDEVCAPS_CAN_EJECT;
    dw = mciSendCommand(gwDeviceID, MCI_GETDEVCAPS, MCI_GETDEVCAPS_ITEM,
        (DWORD) (LPSTR) &mciGetDevCaps);

#ifdef DEBUG
    DPF("MCI_GETDEVCAPS (MCI_GETDEVCAPS_CAN_EJECT) returned %lu,"
        " can eject: %ld\n", dw, mciGetDevCaps.dwReturn);
#endif

    gfCanEject = ((dw == 0L) && (mciGetDevCaps.dwReturn != 0));

    gdwMediaStart = 0L;
    gdwMediaLength = 0L;
    gwNumTracks = 0;

    /* If things aren't valid anyway, give up. */
    if (gwStatus == STATUS_EJECTED || gwStatus == STATUS_ERROR)
	goto exit;
    
    /* Set the time format back to what we're using */
    mciSet.dwTimeFormat = gfUsesFrames ? MCI_FORMAT_FRAMES
					    : MCI_FORMAT_MILLISECONDS;
    
    dw = mciSendCommand(gwDeviceID, MCI_SET, MCI_SET_TIME_FORMAT,
        (DWORD) (LPSTR) &mciSet);

    DPF("MCI_SET TIME FORMAT (to old value) returned %lu\n", dw);
    
    /* If this didn't work, punt. */
    if (dw != 0)
	goto exit;

    /* Find out the total length of the medium (in msec) */

    mciStatus.dwItem = MCI_STATUS_LENGTH;
    dw = mciSendCommand(gwDeviceID, MCI_STATUS,	MCI_STATUS_ITEM,
        (DWORD) (LPSTR) &mciStatus);

    DPF("MCI_STATUS (MCI_STATUS_LENGTH) returned %lu, media length %ld\n", dw, mciStatus.dwReturn);

    /*
     * If the MCI command returned a nonzero value, then an error has
     * occurred, so alert the user, close the offending device, and return.
     *
     */

    if (dw != 0L) {
        goto exit;
    }

    /* Everything is OK, so retain the media length for later use */

    gdwMediaLength = mciStatus.dwReturn;

    /* Find out how many tracks are present in the medium */

    mciStatus.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
    dw = mciSendCommand(gwDeviceID, MCI_STATUS,	MCI_STATUS_ITEM,
        (DWORD) (LPSTR) &mciStatus);

#ifdef DEBUG    
    DPF("MCI_STATUS (MCI_STATUS_NUMBER_OF_TRACKS) returned %lu,"
        " %d tracks\n", dw, mciStatus.dwReturn);
#endif

    /*
     * If the command retuned a value of zero, then the medium contains tracks,
     * so use the number of tracks returned in the parameter structure.
     * Otherwise, the medium does not contain tracks, so use a value of 0.
     *
     */

    if (dw == 0L)
        gwNumTracks = (WORD) mciStatus.dwReturn;

    /* If the medium contains tracks, then update the track map */

    mciStatus.dwItem = MCI_STATUS_POSITION;
    dw = mciSendCommand(gwDeviceID, MCI_STATUS,
	MCI_STATUS_START | MCI_STATUS_ITEM, (DWORD) (LPSTR) &mciStatus);

#ifdef DEBUG
    DPF2("MCI_STATUS (MCI_STATUS_START) returned %lu, start %ld\n",
          dw, mciStatus.dwReturn);
#endif

    gdwMediaStart = mciStatus.dwReturn;

    if (dw != 0) {
	/* Error: forget about track display */
	gwNumTracks = 0;
    }

    if (gwNumTracks > 0) {

        WORD    wTrack;

        /* Free the track map if it already exists */

        if (gadwTrackStart != NULL)
            LocalFree((HANDLE) gadwTrackStart);

        /* Allocate memory for the track map */

        gadwTrackStart = (DWORD NEAR *)	LocalAlloc(LMEM_FIXED,
                                            sizeof(DWORD) * gwNumTracks);
        if (gadwTrackStart == NULL) {

            /* LocalAlloc() failed - alert the user, close the device, return */       

            Error(ghwndApp, IDS_OUTOFMEMORY);
	    gwNumTracks = 0;
	    goto exit;
        }

	/* See if there is a track zero */
	mciStatus.dwItem = MCI_STATUS_POSITION;
	mciStatus.dwTrack = (DWORD) 0;
	dw = mciSendCommand(gwDeviceID, MCI_STATUS,
	    MCI_TRACK | MCI_STATUS_ITEM, (DWORD) (LPSTR) &mciStatus);

#ifdef DEBUG
      DPF2("MCI_STATUS (MCI_STATUS_START for track %lu)"
          " returned %lu, start %ld\n", mciStatus.dwTrack, dw,
          mciStatus.dwReturn);
#endif

	if (dw == 0)
	    gwFirstTrack = 0;
	else 
	    gwFirstTrack = 1;

        /* Get the track map from MCI */

        for (wTrack = 0; wTrack < gwNumTracks; wTrack++) {
	    
	    mciStatus.dwItem = MCI_STATUS_POSITION;
            mciStatus.dwTrack = (DWORD) wTrack + gwFirstTrack;
            dw = mciSendCommand(gwDeviceID, MCI_STATUS,
                MCI_TRACK | MCI_STATUS_ITEM, (DWORD) (LPSTR) &mciStatus);

#ifdef DEBUG	    
            DPF2("MCI_STATUS (MCI_STATUS_START for track %lu)"
                " returned %lu, start %ld\n", mciStatus.dwTrack, dw,
                mciStatus.dwReturn);
#endif

            if (dw != 0) {
#if 1
		/* Error: forget about track display */
		gwNumTracks = 0;
		goto exit;
#else
                /* An error occurred - do the usual stuff */

                Error(ghwndApp, IDS_CANTACCESSFILEDEV);
		goto exit;
#endif
            }
            
            /* Add the start of this track to the track list */

            gadwTrackStart[wTrack] = mciStatus.dwReturn;
	    
        }
    }
    
    /*
     * Invalidate the track map window so it will be redrawn with the
     * correct positions, etc.
     *
     */

exit:
#ifdef DEBUG
    DPF("Finished updating status: # tracks = %u, length = %lu\n",
                      gwNumTracks, gdwMediaLength);
#endif

    InvalidateRect(ghwndMap, NULL, TRUE);
    
    if (hcurPrev)
	SetCursor(hcurPrev);

}


/*
 * CloseMCI(fUpdateDisplay)
 *
 * Close the currently-open MCI device (if any).  If <fUpdateDisplay>
 * is TRUE, then update the display as well.
 *
 * Closing the device merely relinquishes control of it so that the device
 * may be used by someone else. The device does not necessarily stop playing
 * or return to the start of the medium when this message is received - the
 * behaviour is device-dependent.
 *
 */

void FAR PASCAL CloseMCI(fUpdateDisplay)

BOOL    fUpdateDisplay;             /* should the display be updated ?        */

{
    MCI_GENERIC_PARMS   mciGeneric; /* General-purpose structure used to pass
                                        parameters along with various MCI
                                        commands                              */
    DWORD               dw;         /* variable holding the return value of
                                        the various MCI commands              */

    /* If no device is currently open, then there's nothing to close */
    
    if (gwDeviceID == NULL)
        return;

    /*
     * Disable the display-update timer, as there's no longer any reason to
     * periodically update the display.
     *
     */

    EnableTimer(FALSE);

    /* Send the MCI CLOSE message, and set the current device to NULL */ 

    dw = mciSendCommand(gwDeviceID, MCI_CLOSE, 0L, (DWORD) (LPSTR) &mciGeneric);
    gwDeviceID = NULL;

    DPF("MCI_CLOSE returned %lu\n", dw);

    /* Free up the resources used by the track map */

    if (gadwTrackStart != NULL)
        LocalFree((HANDLE) gadwTrackStart), gadwTrackStart = NULL;

    /*
     * If the display update flag was set, then update the display, taking
     * into account that the media information and caption are now inaccurate.
     *
     */

    if (fUpdateDisplay) {

        gfValidCaption = FALSE;
        gfValidMediaInfo = FALSE;
        UpdateDisplay();
    }
}

/* Helper function to check return code from MCI functions. */
static BOOL NEAR PASCAL CheckErrorMCI(DWORD dwRet) 
{
    char	ach[200];
    if (dwRet != 0 && dwRet != MCIERR_NONAPPLICABLE_FUNCTION) {
	mciGetErrorString(dwRet, ach, sizeof(ach));
        Error1(ghwndApp, IDS_DEVICEERROR, (LPSTR) ach);
//      CloseMCI(TRUE);	
	return FALSE;
    }
    return TRUE;
}



/*
 * PlayMCI()
 *
 * Start the current device playing.  If the device is in a paused state,
 * un-pause it.
 *
 */

BOOL FAR PASCAL PlayMCI(void)

{
    MCI_PLAY_PARMS      mciPlay;    /* structure used to pass parameters along
                                        with the MCI_PLAY command             */
    DWORD               dw;         /* variable holding the return value of
                                        the various MCI commands              */

    /* If no device is currently open, then there's nothing to play */
    
    if (gwDeviceID == NULL)
        return TRUE;

    /*
     * Send the MCI_PLAY message. This will start the device playing from
     * wherever the current position is within the medium. This message will
     * un-pause the player if it is currently in the paused state.
     *
     */
 
    mciPlay.dwCallback = (DWORD)(WORD) ghwndApp;
    
    dw = mciSendCommand(gwDeviceID, MCI_PLAY, F_NOTIFY,
				    (DWORD) (LPSTR) &mciPlay);

    DPF("MCI_PLAY returned %lu\n", dw);
    
    return CheckErrorMCI(dw);
}


/*
 * PauseMCI()
 *
 * Pause the current MCI device.
 *
 */

BOOL FAR PASCAL PauseMCI(void)

{
    MCI_GENERIC_PARMS   mciGeneric; /* General-purpose structure used to pass
                                        parameters along with various MCI
                                        commands                              */
    DWORD               dw;         /* variable holding the return value of
                                        the various MCI commands              */

    /* If no device is currently open, then there's nothing to pause */

    if (gwDeviceID == NULL)
        return TRUE;

    /* Send the MCI_PAUSE message */

    mciGeneric.dwCallback = (DWORD)(WORD) ghwndApp;
    
    dw = mciSendCommand(gwDeviceID, MCI_PAUSE, F_NOTIFY,
					(DWORD) (LPSTR) &mciGeneric);

    DPF("MCI_PAUSE returned %lu\n", dw);
    
    if (dw == MCIERR_UNSUPPORTED_FUNCTION) {
	/* Pause isn't supported.  Don't allow it any more. */
	gfDisablePause = TRUE;
    }
    
    return CheckErrorMCI(dw);
}

#if 0 // dead code
/*
 * SetAudioMCI()
 *
 * Set audio for the current MCI device on/off.
 *
 */

BOOL FAR PASCAL SetAudioMCI(BOOL fAudioOn)

{
    MCI_SET_PARMS   mciSet; 
    DWORD               dw; 

    /* If no device is currently open, then there's nothing to do. */

    if (gwDeviceID == NULL)
        return TRUE;

    /* Send the MCI_SET message */
    mciSet.dwAudio = MCI_SET_AUDIO_ALL;

    dw = mciSendCommand(gwDeviceID, MCI_SET, 
		MCI_SET_AUDIO | (fAudioOn ? MCI_SET_ON : MCI_SET_OFF), 
		(DWORD) (LPSTR) &mciSet);

    DPF("MCI_SET returned %lu\n", dw);
    
    return CheckErrorMCI(dw);
}
#endif

/*
 * StopMCI()
 *
 * Stop the current MCI device.
 *
 */

BOOL FAR PASCAL StopMCI(void)

{
    MCI_GENERIC_PARMS   mciGeneric; /* General-purpose structure used to pass
                                        parameters along with various MCI
                                        commands                              */
    DWORD               dw;         /* variable holding the return value of
                                        the various MCI commands              */

    /* If no device is currently open, then there's nothing to stop */
    
    if (gwDeviceID == NULL)
        return TRUE;

    /* Send the MCI_STOP message */

    mciGeneric.dwCallback = (DWORD)(WORD) ghwndApp;
    
    dw = mciSendCommand(gwDeviceID, MCI_STOP, F_NOTIFY,
				    (DWORD) (LPSTR) &mciGeneric);

    DPF("MCI_STOP returned %lu\n", dw);
    
    return CheckErrorMCI(dw);
}


/*
 * EjectMCI(fOpen)
 *
 * Open the device door if <fOpen> is TRUE, otherwise close it.
 *
 * To do: When un-ejected, update track map, media length, etc.
 *
 */

BOOL FAR PASCAL EjectMCI(fOpen)

BOOL    fOpen;                      /* Should the device door be opened       */ 

{
    MCI_GENERIC_PARMS   mciGeneric; /* General-purpose structure used to pass
                                        parameters along with various MCI
                                        commands                              */
    DWORD               dw;         /* variable holding the return value of
                                        the various MCI commands              */

    /* If no device is currently open, then there's nothing to eject */
    
    if (gwDeviceID == NULL)
        return TRUE;

    /*
     * Send a message opening or closing the door depending on the state of
     * <fOpen>.
     *
     */

    mciGeneric.dwCallback = (DWORD)(WORD) ghwndApp;
    
    dw = mciSendCommand(gwDeviceID, MCI_SET, 
        (fOpen ? MCI_SET_DOOR_OPEN : MCI_SET_DOOR_CLOSED) | F_NOTIFY,
        (DWORD) (LPSTR) &mciGeneric);

#ifdef DEBUG    
    DPF("MCI_SET (MCI_SET_DOOR_%s) returned %lu\n",
        CPF (LPSTR) (fOpen ? "OPEN" : "CLOSED"), dw);
#endif

    return CheckErrorMCI(dw);
}


/*
 * SeekMCI(dwPosition)
 *
 * Seek to position <dwPosition> (measured in milliseconds from 0L to
 * <gdwMediaLength> inclusive).
 *
 */

static BOOL sfSeeking = FALSE;

BOOL FAR PASCAL SeekMCI(dwPosition)

DWORD   dwPosition;                 /* position (in msec) to seek to          */

{
    DWORD               dw;         /* variable holding the return value of
                                        the various MCI commands              */
    static WORD		wStatus = -1;

    /*
     * If no device is currently open, then there's not much bloody point
     * in trying to seek to a new position, is there?
     *
     */
    
    if (gwDeviceID == NULL)
        return TRUE;
    
    /*
    ** If we're seeking, decide whether to play from or seek to based on
    ** the status at the last time we seeked.  Otherwise, use the current
    ** status.
    */
    
    if (!sfSeeking)
	wStatus = gwStatus;

    if (wStatus == STATUS_PLAYING) {

        MCI_PLAY_PARMS  mciPlay;        /* parameter structure for MCI_PLAY */

        /*
         * If the player in in 'Play' mode, then we want to jump to the new
         * position and keep playing. This can be done by sending an MCI_PLAY
         * message and specifying the position which we wish to play from.
         *
         */

        mciPlay.dwFrom = dwPosition;
	mciPlay.dwCallback = (DWORD)(WORD) ghwndApp;
    
        dw = mciSendCommand(gwDeviceID, MCI_PLAY, MCI_FROM | F_NOTIFY,
            (DWORD) (LPSTR) &mciPlay);

        DPF("MCI_PLAY (from %lu) returned %lu\n", mciPlay.dwFrom, dw);
    }
    else {

        MCI_SEEK_PARMS  mciSeek;        /* parameter structure for MCI_SEEK */

        /*
         * In any other state but 'Play', we want the player to go to the new
         * position and remain stopped. This is accomplished by sending an
         * MCI_SEEK message and specifying the position we want to seek to.
         *
         */

        mciSeek.dwTo = dwPosition;
	mciSeek.dwCallback = (DWORD)(WORD) ghwndApp;
    
        dw = mciSendCommand(gwDeviceID, MCI_SEEK, MCI_TO | F_NOTIFY,
            (DWORD) (LPSTR) &mciSeek);

        DPF("MCI_SEEK (to %lu) returned %lu\n", mciSeek.dwTo, dw);
    }

    /*
     * If no error occurred, save the position that is to be seeked to in
     * order to use that position in UpdateDisplay() if the device is in
     * seek mode.
     *
     */
    if (!dw)
        gdwLastSeekToPosition = dwPosition;

    /*
     * Because we've moved to a new position in the medium, the scrollbar
     * thumb is no longer positioned accurately. Call UpdateDisplay()
     * immediately to rectify this. (We could just wait for the next
     * automatic update, but this is friendlier).
     *
     */

    UpdateDisplay();

    return CheckErrorMCI(dw);
}

/*
 * SkipTrackMCI(iSkip)
 *
 * Skip to the beginning of track <iCur> + <iSkip>, where <iCur>
 * is the current track.
 *
 */

void FAR PASCAL SkipTrackMCI(iSkip)

int     iSkip;               /* track offset to skip to (usually -1, 0, or 1) */
{
    MCI_STATUS_PARMS        mciStatus;     /* Structure used to pass parameters
                                             along with an MCI_STATUS command */ 
    DWORD                   dw;            /* variable holding the return value
                                             of the various MCI commands      */
    int                     iTrack;        /* index of the track to skip to   */ 
    static int		iLastTrack = -1;

    /* If no device is currently open, then return */

    if (gwDeviceID == NULL)
        return;

    /* Determine the track # of the current track */

    if (gfScrollTrack && gdwSeekPosition != 0) {
	iTrack = iLastTrack + iSkip;
    } else {
	mciStatus.dwItem = MCI_STATUS_CURRENT_TRACK;
        dw = mciSendCommand(gwDeviceID, MCI_STATUS, MCI_STATUS_ITEM,
            (DWORD) (LPSTR) &mciStatus);

#ifdef DEBUG	
        DPF("MCI_STATUS (MCI_STATUS_CURRENT_TRACK) returned %lu,"
            " current track %ld\n", dw, mciStatus.dwReturn);
#endif

        if (dw != 0L) {

            /* Something went wrong, but it isn't catastrophic... */

            MessageBeep(0);
            return;
        }

        /* Compute the track # to which we wish to skip */

        iTrack = ((int) mciStatus.dwReturn) + iSkip;
    }
    
    /* Handle special case of seeking backward from middle of track 1 */
    if (iTrack == 0)
	iTrack = 1;
	
    /* Don't do anything if <iTrack> is out of range */

    if ((iTrack < 1) || (iTrack > (int)gwNumTracks))
	return;

    /* Everything seems to be OK, so skip to the requested track */
    
    gdwSeekPosition = gadwTrackStart[iTrack - 1];
    iLastTrack = iTrack;
	
    /* Hack: Update global scroll position */
    gwScrollPos = (WORD)muldiv32(gadwTrackStart[iTrack-1] - gdwMediaStart,
	(DWORD) SCROLL_RANGE, gdwMediaLength);
    SetScrollPos(ghwndSB, gwScrollPos, TRUE);

}


/*
 * wStatus = StatusMCI(pdwPosition)
 *
 * Query the status of the current device, and return STATUS_STOPPED,
 * STATUS_PAUSED, etc., indicating what MCI knows the current status
 * of the device to be. Return STATUS_ERROR if the status is
 * invalid or cannot be determined.
 *
 * If <pdwPosition> is not NULL, then <*pdwPosition> is filled in with
 * the current position of the device within the medium (in milliseconds,
 * from 0 to <gdwMediaLength> *inclusive*).  <*pdwPosition> is not
 * necessarily filled in if STATUS_ERROR is returned.
 *
 */

WORD FAR PASCAL StatusMCI(pdwPosition, lpsz, wLen)

DWORD FAR * pdwPosition;            /* return the current media position      */
LPSTR lpsz;
WORD	wLen;

{
    MCI_STATUS_PARMS    mciStatus;  /* Structure used to pass parameters along
                                        with an MCI_STATUS command            */ 
    DWORD               dw;         /* variable holding the return value of
                                        the various MCI commands              */
    WORD                wMode;      /* current mode of the device (playing,
                                        stopped, etc.) according to MCI       */
    WORD                wStatus;    /* device status returned by this routine */
    DWORD               dwPosition; /* current position within the medium     */
    static WORD		swModeLast = 0xffff;

    /* If no device is currently open, return STATUS_ERROR */

    if (gwDeviceID == NULL)
        return STATUS_ERROR;

    /* Determine what the current mode (status) of the device is */

    mciStatus.dwItem = MCI_STATUS_MODE;
    dw = mciSendCommand(gwDeviceID, MCI_STATUS, MCI_STATUS_ITEM,
        (DWORD) (LPSTR) &mciStatus);

#ifdef DEBUG    
   DPF3("MCI_STATUS (MCI_STATUS_MODE) returned %lu," " mode %lu\n", dw,
        mciStatus.dwReturn);
#endif

    /* If the command returned a nonzero value, the mode is unknown */

    if (dw != 0L)
        wMode = MCI_MODE_NOT_READY;
    else
        wMode = (WORD) mciStatus.dwReturn;

    /*
     * Convert the 'mode' as returned by MCI into a 'status' as returned by
     * this function.
     *
     */

    switch (wMode) {

        case MCI_MODE_NOT_READY:

            DPF2("--> MCI_MODE_NOT_READY  ");
            wStatus = STATUS_ERROR;             /* unknown or invalid state */

        break;

        case MCI_MODE_STOP:

            DPF2("--> MCI_MODE_STOP       ");
            wStatus = STATUS_STOPPED;           /* not playing, not paused */

        break;

        case MCI_MODE_PLAY:

            DPF2("--> MCI_MODE_PLAY       ");
            wStatus = STATUS_PLAYING;           /* playing */

        break;

        case MCI_MODE_RECORD:

            DPF2("--> MCI_MODE_RECORD     ");
            wStatus = STATUS_ERROR;             /* this app can't record */

        break;

        case MCI_MODE_PAUSE:

            DPF2("--> MCI_MODE_PAUSE      ");
            wStatus = STATUS_PAUSED;            /* paused */

        break;

        case MCI_MODE_OPEN:

            DPF2("--> MCI_MODE_OPEN       ");
            wStatus = STATUS_EJECTED;           /* the door is open */

        break;

        case MCI_MODE_SEEK:

            DPF2("--> MCI_MODE_SEEK       ");
            wStatus = STATUS_SEEKING;           /* seeking */

        break;

	default:

            DPF2("--> (other mode)         ");
            wStatus = STATUS_WILDCARD;         /* unknown state */
    
        break;

    }
    
    if (swModeLast != wMode) {
#if 1 // This is supposedly necessary.
        mciSendString(aszStatusCommand, lpsz, wLen, NULL);
#else
	mciGetErrorString(wMode, lpsz, wLen);
#endif
        DPF("mciGetErrorString returns '%s'\n", lpsz);
    
	swModeLast = wMode;
    }

    if (wStatus != STATUS_EJECTED && wStatus != STATUS_ERROR) {
	/* Determine the current position within the medium */

	mciStatus.dwItem = MCI_STATUS_POSITION;
	dw = mciSendCommand(gwDeviceID, MCI_STATUS,	MCI_STATUS_ITEM,
	    (DWORD) (LPSTR) &mciStatus);

        DPF2("position = %lu (%lu)\r", mciStatus.dwReturn, dw);

	/* If an error occurred, set the current position to zero */

	if (dw == 0)
	    dwPosition = mciStatus.dwReturn;
	else
	    dwPosition = 0L;
    } else
	dwPosition = 0L;

    /*
     * If the current position is past the end of the medium, set it to be
     * equal to the end of the medium.
     *
     */

    if (dwPosition > gdwMediaLength + gdwMediaStart) {
        DPF("Position beyond end of media: truncating value\n");
        dwPosition = gdwMediaLength + gdwMediaStart;
    }
    
    if (dwPosition < gdwMediaStart) {
        DPF2("Position before beginning of media: adjusting value\n");
	dwPosition = gdwMediaStart;
    }

    sfSeeking = (wMode == MCI_MODE_SEEK);

    /*
     * If we were passed a valid position pointer, then return the current
     * position.
     *
     */

    if (pdwPosition != NULL)
        *pdwPosition = dwPosition;

    /* Return the status of the device */

    return wStatus;
}


/*
 * wRet = DeviceTypeMCI(szDevice)
 *
 * This routine determines whether or not the device given in <szDevice> uses 
 * files and whether or not it can play anything at all. 
 * It does so by opening the device in question and then querying its
 * capabilities.  It returns either DTMCI_FILEDEV, DTMCI_SIMPLEDEV,
 * DTMCI_CANTPLAY, or DTMCI_ERROR.
 *
 */

WORD FAR PASCAL DeviceTypeMCI(szDevice, szDeviceName, nBuf)

LPSTR   szDevice;           /* name of the device to be opened (or "")        */
LPSTR   szDeviceName;       /* place to put device full-name */
int     nBuf;               /* size of buffer */

{
    MCI_OPEN_PARMS          mciOpen;    /* Structure used to pass parameters
                                           along with an MCI_OPEN command     */
    MCI_GETDEVCAPS_PARMS    mciGDC;     /* Structure used to pass parameters
                                           along with an MCI_GETDEVCAPS cmnd  */
    MCI_GENERIC_PARMS       mciGeneric; /* structure used to pass parameters
                                           along with an MCI_CLOSE command    */
    MCI_INFO_PARMS          mciInfo;    /* Structure used to pass parameters
                                           along with an MCI_INFO cmnd  */
    DWORD                   dw;         /* variable holding the return value
                                           of the various MCI commands        */
    
    WORD                    wRet=0;

    if (szDeviceName && nBuf > 0)
        szDeviceName[0] = 0;
   
    /*
     * Open the device as a simple device. If the device is actually compound,
     * then the open should still succeed, but the only thing we'll be able to
     * go is query the device capabilities.
     *
     */

    mciOpen.lpstrDeviceType = (LPSTR)szDevice;

    DPF("mciOpen.lpstrDeviceType='%s'", (LPSTR) mciOpen.lpstrDeviceType);

    dw = mciSendCommand(NULL, MCI_OPEN, MCI_OPEN_TYPE,(DWORD)(LPSTR)&mciOpen);

    DPF("MCI_OPEN returned %lu, wDeviceID=%u\n", dw, mciOpen.wDeviceID);

    /* If the open was unsuccessful, return */

    switch (dw)
    {
	case MCIERR_MUST_USE_SHAREABLE:
	case MCIERR_DEVICE_OPEN:
	return (DTMCI_IGNOREDEVICE);
	
	case 0:
	break;
	
	default:
        DPF("Unable to open device (%ls)", (LPSTR)szDevice);
	return DTMCI_ERROR;
    }

    mciGDC.dwItem = MCI_GETDEVCAPS_CAN_PLAY;
    dw = mciSendCommand(mciOpen.wDeviceID, MCI_GETDEVCAPS,
        MCI_GETDEVCAPS_ITEM, (DWORD) (LPSTR) &mciGDC);
    
    if (dw == 0 && mciGDC.dwReturn != 0)
        wRet |= DTMCI_CANPLAY;

    /* We should check that the device supports a time format we've
     *	heard of....
     */
    
    mciGDC.dwItem = MCI_GETDEVCAPS_COMPOUND_DEVICE;
    dw = mciSendCommand(mciOpen.wDeviceID, MCI_GETDEVCAPS,
        MCI_GETDEVCAPS_ITEM, (DWORD) (LPSTR) &mciGDC);

    DPF("MCI_GETDEVCAPS_COMPOUND_DEVICE: %lu  (ret=%lu)\n", dw, mciGDC.dwReturn);

    if (dw == 0) {
        if (mciGDC.dwReturn != 0)
            wRet |= DTMCI_COMPOUNDDEV;
        else
            wRet |= DTMCI_SIMPLEDEV;
    }

    if (wRet & DTMCI_COMPOUNDDEV) {
	mciGDC.dwItem = MCI_GETDEVCAPS_USES_FILES;
	dw = mciSendCommand(mciOpen.wDeviceID, MCI_GETDEVCAPS,
	    MCI_GETDEVCAPS_ITEM, (DWORD) (LPSTR) &mciGDC);

        DPF("MCI_GETDEVCAPS_USES_FILES: %lu  (ret=%lu)\n", dw, mciGDC.dwReturn);

        if (dw == 0 && mciGDC.dwReturn != 0)
            wRet |= DTMCI_FILEDEV;
    }

    //
    //  get the "name" of the device if the caller wants it
    //
    if (szDeviceName && nBuf > 0) {

        mciInfo.dwCallback  = 0;
        mciInfo.lpstrReturn = (LPSTR)szDeviceName;
        mciInfo.dwRetSize   = nBuf;

        //
        // default the product name to the device name
        //
        lstrcpy(szDeviceName, szDevice);

        dw = mciSendCommand(mciOpen.wDeviceID, MCI_INFO,
            MCI_INFO_PRODUCT, (DWORD)(LPVOID)&mciInfo);

        if (dw != 0)
            lstrcpy(szDeviceName, szDevice);
    }

    /* Close the device, and exit */

    dw = mciSendCommand(mciOpen.wDeviceID, MCI_CLOSE, 0L,
        (DWORD) (LPSTR) &mciGeneric);

    DPF("MCI_CLOSE returned %lu\n", dw);

    return wRet;
}

#define SLASH(c)     ((c) == '/' || (c) == '\\')

/* change e.g. "C:\FOO\BAR.XYZ" to "BAR.XYZ" */

static LPSTR FileName(LPSTR szPath)
{
    LPSTR   sz;

    for (sz=szPath; *sz; sz++)
        ;
    for (; sz>=szPath && !SLASH(*sz) && *sz!=':'; sz--)
        ;
    return ++sz;
}
