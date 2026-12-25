/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/* wave.c
 *
 * Waveform input and output.
 */

#include "nocrap.h"
#include <windows.h>
#include <mmsystem.h>
#include "SoundRec.h"
#include "dialog.h"
#include "gmem.h"
#include "server.h"

/* globals that maintain the state of the current waveform */
WORD            gcbWaveFormat;          // size of WAVEFORMAT
WAVEFORMAT *    gpWaveFormat;           // format of WAVE file
HPSTR		gpWaveSamples = NULL;	// pointer to waveoform samples
LONG		glWaveSamples = 0;	// number of samples total in buffer
LONG		glWaveSamplesValid = 0;	// number of samples that are valid
LONG		glWavePosition = 0;	// current wave position
LONG		glStartPlayRecPos;	// position when play or record started
HWAVEOUT	ghWaveOut = NULL;	// wave-out device (if playing)
HWAVEIN		ghWaveIn = NULL;	// wave-out device (if recording)
LPWAVEHDR	gpWaveHdr = NULL;	// status of wave-out or wave-in
BOOL		fStopping = FALSE;	// StopWave() was called?
DWORD           grgbStatusColor;        // color of status text

/* wfBytesToSamples(pwf, lBytes)
 *
 * convert a byte offset into a sample offset.
 *
 * lSamples = (lBytes/nAveBytesPerSec) * nSamplesPerSec
 *
 */
LONG PASCAL wfBytesToSamples(WAVEFORMAT* pwf, LONG lBytes)
{
    return muldiv32(lBytes,pwf->nSamplesPerSec,pwf->nAvgBytesPerSec);
}

/* wfSamplesToBytes(pwf, lSample)
 *
 * convert a sample offset into a byte offset, with correct alignment
 * to nBlockAlign.
 *
 * lBytes = (lSamples/nSamplesPerSec) * nBytesPerSec
 *
 */
LONG PASCAL wfSamplesToBytes(WAVEFORMAT* pwf, LONG lSamples)
{
    LONG lBytes;

    lBytes = muldiv32(lSamples,pwf->nAvgBytesPerSec,pwf->nSamplesPerSec);

    // now align the byte offset to nBlockAlign
#ifdef ROUND_UP
    lBytes = ((lBytes + pwf->nBlockAlign-1) / pwf->nBlockAlign) * pwf->nBlockAlign;
#else
    lBytes = (lBytes / pwf->nBlockAlign) * pwf->nBlockAlign;
#endif

    return lBytes;
}

/* wfSamplesToTime(pwf, lSample)
 *
 * convert a sample offset into a time offset in miliseconds.
 *
 * lTime = (lSamples/nSamplesPerSec) * 1000
 *
 */
LONG PASCAL wfSamplesToTime(WAVEFORMAT* pwf, LONG lSamples)
{
    return muldiv32(lSamples,1000,pwf->nSamplesPerSec);
}

/* wfTimeToSamples(pwf, lTime)
 *
 * convert a time index into a sample offset.
 *
 * lSamples = (lTime/1000) * nSamplesPerSec
 *
 */
LONG PASCAL wfTimeToSamples(WAVEFORMAT* pwf, LONG lTime)
{
    return muldiv32(lTime,pwf->nSamplesPerSec,1000);
}

//
// function to determine if a WAVEFORMAT is a valid PCM format we support for
// editing and such.
//
// we only handle the following formats...
//
//  Mono 8bit
//  Mono 16bit
//  Stereo 8bit
//  Stereo 16bit
//
BOOL PASCAL IsWaveFormatPCM(WAVEFORMAT* pwf)
{
    if (pwf->wFormatTag != WAVE_FORMAT_PCM)
        return FALSE;

    if (pwf->nChannels < 1 || pwf->nChannels > 2)
        return FALSE;

    if (((PPCMWAVEFORMAT)pwf)->wBitsPerSample != 8 &&
        ((PPCMWAVEFORMAT)pwf)->wBitsPerSample != 16)
        return FALSE;

    return TRUE;
}

void PASCAL WaveFormatToString(WAVEFORMAT *pwf, LPSTR sz)
{
    char achFormat[80];

    //
    //  this is what we expect the resource strings to be...
    //
    // IDS_MONOFMT      "Mono %d%c%03dkHz, %d-bit"
    // IDS_STEREOFMT    "Stereo %d%c%03dkHz, %d-bit"
    //
    LoadString(ghInst,pwf->nChannels == 1 ? IDS_MONOFMT : IDS_STEREOFMT,
        achFormat, sizeof(achFormat));

    wsprintf(sz, achFormat,
        (WORD)  (pwf->nSamplesPerSec / 1000), chDecimal,
        (WORD)  (pwf->nSamplesPerSec % 1000),
        (WORD)  (pwf->nAvgBytesPerSec * 8 / pwf->nSamplesPerSec / pwf->nChannels));
}

/* fOK = AllocWaveBuffer(lSamples, fErrorBox)
 *
 * If <gpWaveSamples> is NULL, allocate a buffer <lSamples> in size and
 * point <gpWaveSamples> to it.
 *
 * If <gpWaveSamples> already exists, then just reallocate it to be
 * <lSamples> in size.
 *
 * On success, return TRUE.  On failure, display an error message
 * and return FALSE.
 */
BOOL FAR PASCAL
AllocWaveBuffer(
LONG	lSamples,	// samples to allocate
BOOL	fErrorBox)	// TRUE if you want a error displayed
{
	long		lAllocSamples;	// may be bigger than lSamples
	long		lBytes;		// bytes to allocate
	
        lAllocSamples = lSamples;

        lBytes = wfSamplesToBytes(gpWaveFormat, lSamples);

	/* Add extra space to compensate for code generation bug which
	    causes reference past end */
	/* don't allocate anything to be zero bytes long */
	lBytes += 4;
	
        if (gpWaveSamples == NULL || glWaveSamplesValid == 0L)
        {
                if (gpWaveSamples != NULL)
                        GFreePtr(gpWaveSamples);

                /* allocate <lBytes> of memory */
                gpWaveSamples = GAllocPtrF(GMEM_MOVEABLE|GMEM_SHARE, lBytes);

		if (gpWaveSamples == NULL)
		{
			glWaveSamples = glWaveSamplesValid = 0L;
			glWavePosition = 0L;
			goto ERROR_OUTOFMEM;
		}

		glWaveSamples = lAllocSamples;
	}
	else
	{
                HPSTR   pch;

                pch = GReAllocPtr(gpWaveSamples, lBytes);

		if (pch == NULL)
                        goto ERROR_OUTOFMEM;

		gpWaveSamples = pch;
		glWaveSamples = lAllocSamples;
	}

	/* make sure <glWaveSamplesValid> and <glWavePosition> don't point
	 * to places they shouldn't
	 */
	if (glWaveSamplesValid > glWaveSamples)
		glWaveSamplesValid = glWaveSamples;
	if (glWavePosition > glWaveSamplesValid)
		glWavePosition = glWaveSamplesValid;

	return TRUE;

ERROR_OUTOFMEM:
	if (fErrorBox) {
		ErrorResBox(ghwndApp, ghInst, MB_ICONEXCLAMATION | MB_OK, 
			IDS_APPTITLE, IDS_OUTOFMEM);
	}
	return FALSE;
}


/* CreateDefaultWaveFormat(lpWaveFormat)
 *
 * Fill in <*lpWaveFormat> with the "best" format that can be used
 * for recording.  If recording does not seem to be available, return 
 * FALSE and set to a default "least common denominator"
 * wave audio format.
 *
 */

WORD wFormats[] =
{
        FMT_16BIT | FMT_22k | FMT_MONO,  /* Best: 16-bit 22KHz */
        FMT_16BIT | FMT_11k | FMT_MONO,  /* Best: 16-bit 11KHz */
        FMT_8BIT  | FMT_22k | FMT_MONO,  /* Next: 8-bit 22KHz  */
        FMT_8BIT  | FMT_11k | FMT_MONO   /* Last: 8-bit 11KHz  */
};
#define NUM_FORMATS (sizeof(wFormats)/sizeof(wFormats[0]))

BOOL NEAR PASCAL
CreateDefaultWaveFormat(PCMWAVEFORMAT* pwf)
{
	int	i;
	
	for (i = 0; i < NUM_FORMATS; i++) {
                if (CreateWaveFormat(pwf, wFormats[i]))
			return TRUE;
	}
	
	/* Couldn't find anything: leave worst format and return. */
	return FALSE;	
}

BOOL PASCAL
CreateWaveFormat(PCMWAVEFORMAT* pwf, WORD fmt)
{
        if (fmt == FMT_DEFAULT)
            return CreateDefaultWaveFormat(pwf);

        pwf->wf.wFormatTag      = WAVE_FORMAT_PCM;
        pwf->wf.nSamplesPerSec  = (fmt & FMT_RATE) * 11025;
        pwf->wf.nChannels       = (fmt & FMT_STEREO) ? 2 : 1;
        pwf->wBitsPerSample     = (fmt & FMT_16BIT) ? 16 : 8;
        pwf->wf.nBlockAlign     = pwf->wf.nChannels * ((pwf->wBitsPerSample + 7) / 8);
        pwf->wf.nAvgBytesPerSec = pwf->wf.nSamplesPerSec * pwf->wf.nBlockAlign;

        return waveInOpen(NULL, WAVE_MAPPER, (LPWAVEFORMAT)pwf, NULL, 0L,
                WAVE_FORMAT_QUERY|WAVE_ALLOWSYNC) == 0;
}

/* fOK = NewWave()
 *
 * Destroy the current waveform, and create a new empty one.
 *
 * On success, return TRUE.  On failure, display an error message
 * and return FALSE.
 */
BOOL FAR PASCAL
NewWave(WORD fmt)
{
	BOOL		fOK = TRUE;		// does this function succeed?

	/* destroy the current document */
        DestroyWave();

        // alocate gpWaveFormat
        gcbWaveFormat = sizeof(PCMWAVEFORMAT);
        gpWaveFormat = (WAVEFORMAT*)LocalAlloc(LPTR, gcbWaveFormat);

        if (!gpWaveFormat)
		goto RETURN_ERROR;

	/* set up the default waveform format structure */
        CreateWaveFormat((PCMWAVEFORMAT*)gpWaveFormat, fmt);

	/* allocate an empty wave buffer */
	if (!AllocWaveBuffer(0L, TRUE))
		goto RETURN_ERROR;

	/* allocate the WAVEHDR structure */
        if (gpWaveHdr == NULL)
            if ((gpWaveHdr = GAllocPtrF(GMEM_MOVEABLE|GMEM_SHARE, sizeof(WAVEHDR))) == NULL)
		goto ERROR_OUTOFMEM;

	goto RETURN_SUCCESS;

ERROR_OUTOFMEM:
	ErrorResBox(ghwndApp, ghInst, MB_ICONEXCLAMATION | MB_OK, 
		IDS_APPTITLE, IDS_OUTOFMEM);
	goto RETURN_ERROR;

RETURN_ERROR:

	fOK = FALSE;

RETURN_SUCCESS:

	return fOK;
}


/* fOK = DestroyWave()
 *
 * Destroy the current wave.  Do not access <gpWaveSamples> after this.
 *
 * On success, return TRUE.  On failure, display an error message
 * and return FALSE.
 */
BOOL FAR PASCAL
DestroyWave(void)
{
	if ((ghWaveIn != NULL) || (ghWaveOut != NULL))
		StopWave();
	if (gpWaveSamples != NULL)
                GFreePtr(gpWaveSamples);
        if (gpWaveFormat != NULL)
                LocalFree((HANDLE)gpWaveFormat);

//      never delete this, just keep it around
//
//      if (gpWaveHdr != NULL)
//              GFreePtr(gpWaveHdr);
//      gpWaveHdr = NULL;

	glWaveSamples = 0L;
	glWaveSamplesValid = 0L;
        glWavePosition = 0L;
        gcbWaveFormat = 0;

        gpWaveFormat = NULL;
        gpWaveSamples = NULL;

	return TRUE;
}


/* fOK = PlayWave()
 *
 * Start playing from the current position.
 *
 * On success, return TRUE.  On failure, display an error message
 * and return FALSE.
 */
BOOL FAR PASCAL
PlayWave(void)
{
	BOOL		fOK = TRUE;		// does this function succeed?
        WORD            w;

        /* we are currently playing....*/
        if (ghWaveOut != NULL)
                return TRUE;

        //
        //  refuse to play a zero length wave file.
        //
        if (glWaveSamplesValid == glWavePosition)
                goto RETURN_ERROR;

	/* stop playing or recording */
	StopWave();

	/* open the wave output device */
        if ((w = waveOutOpen(&ghWaveOut, WAVE_MAPPER, (LPWAVEFORMAT)gpWaveFormat,
                (DWORD) ghwndApp, 0L, CALLBACK_WINDOW|WAVE_ALLOWSYNC)) != 0)
	{
		ghWaveOut = NULL;

		/* cannot open the waveform output device -- if the problem
		 * is that <gWaveFormat> is not supported, tell the user that
		 */
		if (w == WAVERR_BADFORMAT)
		{
			ErrorResBox(ghwndApp, ghInst,
			    MB_ICONEXCLAMATION | MB_OK, IDS_APPTITLE,
			    IDS_BADOUTPUTFORMAT);
			goto RETURN_ERROR;
		}
		else
		{
			/* unknown error */
			goto ERROR_WAVEOUTOPEN;
		}
	}

	if (ghWaveOut == NULL)
		goto ERROR_WAVEOUTOPEN;

	/* start waveform output */
        glStartPlayRecPos = glWavePosition;

        gpWaveHdr->lpData = gpWaveSamples + wfSamplesToBytes(gpWaveFormat,glWavePosition);
        gpWaveHdr->dwBufferLength = wfSamplesToBytes(gpWaveFormat,(glWaveSamplesValid - glWavePosition));
	gpWaveHdr->dwFlags = 0L;
        gpWaveHdr->dwLoops = 0L;

	if (waveOutPrepareHeader(ghWaveOut, gpWaveHdr, sizeof(WAVEHDR)) != 0)
                goto ERROR_WAVEOUTPREPARE;

	if (waveOutWrite(ghWaveOut, gpWaveHdr, sizeof(WAVEHDR)) != 0)
		goto ERROR_WAVEOUTWRITE;

	/* update the display, including the status string */
	UpdateDisplay(TRUE);

	/* do display updates */
	SetTimer(ghwndApp, 1, TIMER_MSEC, NULL);

	/* if user stops, focus will go back to "Play" button */
	gidDefaultButton = ID_PLAYBTN;

	fStopping = FALSE;
	goto RETURN_SUCCESS;

ERROR_WAVEOUTWRITE:	
	waveOutUnprepareHeader(ghWaveOut, gpWaveHdr, sizeof(WAVEHDR));
	waveOutClose(ghWaveOut);
        ghWaveOut = NULL;
	
ERROR_WAVEOUTOPEN:
	ErrorResBox(ghwndApp, ghInst, MB_ICONEXCLAMATION | MB_OK, 
		IDS_APPTITLE, IDS_CANTOPENWAVEOUT);
	goto RETURN_ERROR;

ERROR_WAVEOUTPREPARE:
	waveOutClose(ghWaveOut);
        ghWaveOut = NULL;

	ErrorResBox(ghwndApp, ghInst, MB_ICONEXCLAMATION | MB_OK, 
		IDS_APPTITLE, IDS_OUTOFMEM);
        //goto RETURN_ERROR;
	
RETURN_ERROR:
	/* fix bug 4454 (WinWorks won't close) --EricLe */
	if (!IsWindowVisible(ghwndApp))
		PostMessage(ghwndApp, WM_CLOSE, 0, 0L);

	fOK = FALSE;

RETURN_SUCCESS:

	return fOK;
}


/* fOK = RecordWave()
 *
 * Start recording at the current position.
 *
 * On success, return TRUE.  On failure, display an error message
 * and return FALSE.
 */
BOOL FAR PASCAL
RecordWave(void)
{
	long		lSamples;
	long		lOneSec;
	WORD		w;
	HCURSOR		hcurSave;
	
	/* stop playing or recording */
        StopWave();
	
        glWavePosition = wfSamplesToSamples(gpWaveFormat, glWavePosition);
	
	/* open the wave input device */
        if ((w=waveInOpen(&ghWaveIn, WAVE_MAPPER, (LPWAVEFORMAT)gpWaveFormat,
                (DWORD) ghwndApp, 0L, CALLBACK_WINDOW|WAVE_ALLOWSYNC)) != 0)
	{
		ghWaveIn = NULL;

		/* cannot open the waveform input device -- if the problem
		 * is that <gWaveFormat> is not supported, advise the user to
		 * do File/New to record; if the problem is that recording is
		 * not supported even at 11KHz, tell the user
		 */
		if (w == WAVERR_BADFORMAT)
		{
                        PCMWAVEFORMAT   wf;

			/* is 11KHz mono recording supported? */
                        if (!CreateWaveFormat(&wf, FMT_11k|FMT_MONO|FMT_8BIT))
			{
				/* even 11KHz mono recording is not supported */
				ErrorResBox(ghwndApp, ghInst,
				    MB_ICONEXCLAMATION | MB_OK, IDS_APPTITLE,
				    IDS_INPUTNOTSUPPORT);
				goto RETURN_ERROR;
			}
			else
			{
				/* 11KHz mono is supported, but the format
				 * of the current file is not supported
				 */
				ErrorResBox(ghwndApp, ghInst,
				    MB_ICONEXCLAMATION | MB_OK, IDS_APPTITLE,
				    IDS_BADINPUTFORMAT);
				goto RETURN_ERROR;
			}
		}
		else
		{
			/* unknown error */
			goto ERROR_WAVEINOPEN;
		}
	}

	if (ghWaveIn == NULL)
		goto ERROR_WAVEINOPEN;
	
	/* ok we go the wave device now allocate some memory to record into. 
	 * try to get at most 60sec from the current position.
	 */
        lSamples = glWavePosition + wfTimeToSamples(gpWaveFormat, 60000l);
	lOneSec  = wfTimeToSamples(gpWaveFormat, 1000);
		
	hcurSave = SetCursor(LoadCursor(NULL, IDC_WAIT));
	
	for (;;) {
		DPF("RecordWave trying %ld samples %ld.%03ldsec\n", lSamples,  wfSamplesToTime(gpWaveFormat, lSamples)/1000, wfSamplesToTime(gpWaveFormat, lSamples) % 1000);
			
                if (lSamples < glWaveSamplesValid)
                        lSamples = glWaveSamplesValid;

                if (AllocWaveBuffer(lSamples, FALSE)) {
		        gpWaveHdr->lpData = gpWaveSamples + 
				wfSamplesToBytes(gpWaveFormat,glWavePosition);
			gpWaveHdr->dwBufferLength = 
				wfSamplesToBytes(gpWaveFormat,
				glWaveSamples - glWavePosition);
			gpWaveHdr->dwFlags = 0L;
			gpWaveHdr->dwLoops = 0L;

			if (waveInPrepareHeader(ghWaveIn, 
				gpWaveHdr, sizeof(WAVEHDR)) == 0)
				break;
		}
		
		//
                // we can't get the memory we want, so try 25% less.
                //

                if (lSamples <= glWaveSamplesValid ||
                    lSamples < glWavePosition + lOneSec) {
			SetCursor(hcurSave);
			goto ERROR_OUTOFMEM;
                }

                lSamples = glWavePosition + ((lSamples-glWavePosition)*75)/100;
	}
		
	SetCursor(hcurSave);
	
	/* start waveform input */
	glStartPlayRecPos = glWavePosition;

	if (waveInAddBuffer(ghWaveIn, gpWaveHdr, sizeof(WAVEHDR)) != 0)
                goto ERROR_WAVEINADDBUFFER;

        BeginWaveEdit();

	if (waveInStart(ghWaveIn) != 0)
		goto ERROR_WAVEINSTART;

	/* update the display, including the status string */
	UpdateDisplay(TRUE);

	/* do display updates */
	SetTimer(ghwndApp, 1, TIMER_MSEC, NULL);

        /* if user stops, focus will go back to "Record" button */
	gidDefaultButton = ID_RECORDBTN;

	fStopping = FALSE;
	goto RETURN_SUCCESS;

ERROR_WAVEINSTART:
	/* This is necessary to un-add the buffer */
	waveInReset(ghWaveIn);
	/* The wave device will get closed in WaveInData() */
	goto RETURN_ERROR_NOREALLOC;
	
ERROR_WAVEINADDBUFFER:	
	waveInUnprepareHeader(ghWaveIn, gpWaveHdr, sizeof(WAVEHDR));
	
ERROR_WAVEINOPEN:
	ErrorResBox(ghwndApp, ghInst, MB_ICONEXCLAMATION | MB_OK, 
		IDS_APPTITLE, IDS_CANTOPENWAVEIN);
	goto RETURN_ERROR;

ERROR_OUTOFMEM:
	ErrorResBox(ghwndApp, ghInst, MB_ICONEXCLAMATION | MB_OK, 
		IDS_APPTITLE, IDS_OUTOFMEM);
	// goto RETURN_ERROR;
	
RETURN_ERROR:
	if (ghWaveIn)
		waveInClose(ghWaveIn);
	ghWaveIn = NULL;
	
	if (glWaveSamples > glWaveSamplesValid)
	{
		/* reallocate the wave buffer to be small */
		AllocWaveBuffer(glWaveSamplesValid, TRUE);
	}

RETURN_ERROR_NOREALLOC:	
	return FALSE;

RETURN_SUCCESS:
	return TRUE;
}


/* WaveOutDone(hWaveOut, pWaveHdr)
 *
 * Called when wave block with header <pWaveHdr> is finished playing.
 * This function causes playing to end.
 */
void FAR PASCAL
WaveOutDone(
HWAVEOUT	hWaveOut,			// wave out device
LPWAVEHDR	pWaveHdr)		// wave header
{
	if (!fStopping)
		UpdateDisplay(FALSE);

	waveOutUnprepareHeader(ghWaveOut, gpWaveHdr, sizeof(WAVEHDR));
        waveOutClose(ghWaveOut);
        ghWaveOut = NULL;

	if (!fStopping)
            glWavePosition = glStartPlayRecPos + wfBytesToSamples(gpWaveFormat, gpWaveHdr->dwBufferLength);

	KillTimer(ghwndApp, 1);
        UpdateDisplay(TRUE);

        /* If we were showing the window temporarily while playing,
            hide it now. */

	if (gfHideAfterPlaying) {
            DPF("Done playing, so hide window.\n");
            ShowWindow(ghwndApp, SW_HIDE);
        }

        if (!fStopping && !IsWindowVisible(ghwndApp))
            PostMessage(ghwndApp, WM_CLOSE, 0, 0L);
}


/* WaveInData(hWaveIn, pWaveHdr)
 *
 * Called when wave block with header <pWaveHdr> is finished being
 * recorded.  This function causes recording to end.
 */
void FAR PASCAL
WaveInData(
HWAVEIN		hWaveIn,		// wave in device
LPWAVEHDR	pWaveHdr)		// wave header
{
	if (!fStopping)
		UpdateDisplay(FALSE);

	waveInUnprepareHeader(ghWaveIn, gpWaveHdr, sizeof(WAVEHDR));
	waveInClose(ghWaveIn);
	ghWaveIn = NULL;

	glWavePosition = glStartPlayRecPos + wfBytesToSamples(gpWaveFormat, gpWaveHdr->dwBytesRecorded);

	KillTimer(ghwndApp, 1);
	UpdateDisplay(TRUE);	// update <glWaveSamplesValid>

	if (glWaveSamples > glWaveSamplesValid)
	{
		/* reallocate the wave buffer to be small */
		AllocWaveBuffer(glWaveSamplesValid, TRUE);
        }

        /* ask user to save file if they close it */
        EndWaveEdit();
}


/* StopWave()
 *
 * Request waveform recording or playback to stop.
 */
void FAR PASCAL
StopWave(void)
{
	MSG		msg;

	if (ghWaveOut != NULL)
		waveOutReset(ghWaveOut), fStopping = TRUE;
        else if (ghWaveIn != NULL)
		waveInReset(ghWaveIn), fStopping = TRUE;

	if ((ghWaveOut != NULL) || (ghWaveIn != NULL))
	{
		/* get messages from event queue and dispatch them,
		 * until the MM_WOM_DONE or MM_WIM_DATA message is
		 * processed
		 */
		while (GetMessage(&msg, NULL, 0, 0))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);

			if ((ghWaveOut == NULL) && (ghWaveIn == NULL))
				break;
		}
	}
}


/* EnableButtonRedraw(fAllowRedraw)
 *
 * Allow/disallow the buttons to redraw, depending on <fAllowRedraw>.
 * This is designed to reduce button flicker.
 */
void NEAR PASCAL
EnableButtonRedraw(BOOL fAllowRedraw)
{
	SendMessage(ghwndPlay, WM_SETREDRAW, fAllowRedraw, 0);
	SendMessage(ghwndStop, WM_SETREDRAW, fAllowRedraw, 0);
	SendMessage(ghwndRecord, WM_SETREDRAW, fAllowRedraw, 0);

	if (fAllowRedraw)
	{
		InvalidateRect(ghwndPlay, NULL, FALSE);
		InvalidateRect(ghwndStop, NULL, FALSE);
		InvalidateRect(ghwndRecord, NULL, FALSE);
	}
}


/* UpdateDisplay(fStatusChanged)
 *
 * Update the current position and file length on the display.
 * If <fStatusChanged> is TRUE, also update the status line and button
 * enable/disable state.
 *
 * As a side effect, update <glWaveSamplesValid> if <glWavePosition>
 * is greater than <glWaveSamplesValid>.
 */
void FAR PASCAL
UpdateDisplay(
BOOL			fStatusChanged)		// update status line
{
	MMTIME		mmtime;
	WORD		wErr;
	int		id;
	char		ach[120];
	long		lTime;
        long            lLen;
	int		iPos;
        HWND            hwndFocus;
        BOOL            fCanPlay;
        BOOL            fCanRecord;

        hwndFocus = GetFocus();

	if (fStatusChanged)
        {
                EnableButtonRedraw(FALSE);

		/* update the buttons and the status line */
		if (ghWaveOut != NULL)
		{
			/* we are now playing */
			id = IDS_STATUSPLAYING;
			grgbStatusColor = RGB_PLAY;
			EnableWindow(ghwndPlay, FALSE);
			EnableWindow(ghwndStop, TRUE);
			EnableWindow(ghwndRecord, FALSE);
			if ((hwndFocus == ghwndPlay) ||
			    (hwndFocus == ghwndRecord))
				if (IsWindowVisible(ghwndApp))
                                        SetDlgFocus(ghwndStop);
		}
		else
		if (ghWaveIn != NULL)
		{
			/* we are now recording */
			id = IDS_STATUSRECORDING;
			grgbStatusColor = RGB_RECORD;
			EnableWindow(ghwndPlay, FALSE);
			EnableWindow(ghwndStop, TRUE);
			EnableWindow(ghwndRecord, FALSE);
			if ((hwndFocus == ghwndPlay) ||
			    (hwndFocus == ghwndRecord))
				if (IsWindowVisible(ghwndApp))
                                        SetDlgFocus(ghwndStop);
		}
		else
                {
                        fCanPlay = (0 == waveOutOpen(NULL, WAVE_MAPPER,
                                (LPWAVEFORMAT)gpWaveFormat, NULL, 0L,
                                WAVE_FORMAT_QUERY|WAVE_ALLOWSYNC));

                        fCanRecord = (0 == waveInOpen(NULL, WAVE_MAPPER, (LPWAVEFORMAT)
                                (LPWAVEFORMAT)gpWaveFormat, NULL, 0L,
                                WAVE_FORMAT_QUERY|WAVE_ALLOWSYNC));

			/* we are now stopped */
			id = IDS_STATUSSTOPPED;
			grgbStatusColor = RGB_STOP;
                        EnableWindow(ghwndPlay, fCanPlay && glWaveSamplesValid > 0);
			EnableWindow(ghwndStop, FALSE);
                        EnableWindow(ghwndRecord, fCanRecord);
                        if (hwndFocus && !IsWindowEnabled(hwndFocus) && GetActiveWindow() == ghwndApp && IsWindowVisible(ghwndApp))
			{
                                if (gidDefaultButton == ID_RECORDBTN && fCanRecord)
                                        SetDlgFocus(ghwndRecord);
                                else if (fCanPlay && glWaveSamplesValid > 0)
                                        SetDlgFocus(ghwndPlay);
                                else
                                        SetDlgFocus(ghwndScroll);
                        }
                }

                EnableButtonRedraw(TRUE);

#ifdef NEW_STUFF
#else
                {
                char achFmt[120];
		ach[0] = 0;		// in case LoadString() fails
		LoadString(ghInst, id, achFmt, sizeof(achFmt));

		/* IDS_STATUSRECORDING has %ld for max. recording seconds */
		lTime = wfSamplesToTime(gpWaveFormat, glWaveSamples);
		wsprintf(ach,achFmt,(int)(lTime/1000),chDecimal,(int)(lTime%1000)/10);
                SetDlgItemText(ghwndApp, ID_STATUSTXT, ach);
                }
#endif
	}

	if (ghWaveOut != NULL || ghWaveIn != NULL)
	{
		glWavePosition = 0L;
		mmtime.wType = TIME_SAMPLES;

		if (ghWaveOut != NULL)
		    wErr = waveOutGetPosition(ghWaveOut, &mmtime, sizeof(mmtime));
		else
		    wErr = waveInGetPosition(ghWaveIn, &mmtime, sizeof(mmtime));

		if (wErr == MMSYSERR_NOERROR)
		{
		    switch (mmtime.wType)
		    {
			case TIME_SAMPLES:
			    glWavePosition = glStartPlayRecPos + mmtime.u.sample;
			    break;

			case TIME_BYTES:
                            glWavePosition = glStartPlayRecPos + wfBytesToSamples(gpWaveFormat, mmtime.u.cb);
			    break;
		    }
		}
	}

	/* SEMI-HACK: Guard against bad values */
	if (glWavePosition < 0L) {
            DPF("Position before zero!\n");
	    glWavePosition = 0L;
	}
	
	if (glWavePosition > glWaveSamples) {
            DPF("Position past end!\n");
            glWavePosition = glWaveSamples;
        }

	/* side effect: update <glWaveSamplesValid> */
	if (glWaveSamplesValid < glWavePosition)
		glWaveSamplesValid = glWavePosition;

	/* display the current wave position */
	lTime = wfSamplesToTime(gpWaveFormat, glWavePosition);
        wsprintf(ach, aszPositionFormat, (int)(lTime/1000), chDecimal, (int)((lTime/10)%100));
	SetDlgItemText(ghwndApp, ID_CURPOSTXT, ach);

        /* display the current wave length */

#ifdef NEW_STUFF
        lLen = ghWaveIn ? glWaveSamples : glWaveSamplesValid;
#else
        lLen = glWaveSamplesValid;
#endif
        lTime = wfSamplesToTime(gpWaveFormat, lLen);

        wsprintf(ach, aszPositionFormat, (int)(lTime/1000), chDecimal, (int)((lTime/10)%100));
	SetDlgItemText(ghwndApp, ID_FILELENTXT, ach);

	/* update the wave display */
        InvalidateRect(ghwndWaveDisplay, NULL, fStatusChanged);
        UpdateWindow(ghwndWaveDisplay);

        /* update the scroll bar position */
        if (glWaveSamplesValid > 0)
            iPos = (int)muldiv32((DWORD) SCROLL_RANGE, glWavePosition, lLen);
        else
            iPos = 0;

        //
        // windows is soo stupid and will re-draw the scrollbar even
        // if the position does not change.
        //
        if (iPos != GetScrollPos(ghwndScroll, SB_CTL))
            SetScrollPos(ghwndScroll, SB_CTL, iPos, TRUE);

	EnableWindow(ghwndForward, glWavePosition < glWaveSamplesValid);
	EnableWindow(ghwndRewind,  glWavePosition > 0);

	if (hwndFocus == ghwndForward && glWavePosition >= glWaveSamplesValid)
            SetDlgFocus(ghwndRewind);

	if (hwndFocus == ghwndRewind && glWavePosition == 0)
            SetDlgFocus(ghwndForward);

#ifdef DEBUG
	if ( ((ghWaveIn != NULL) || (ghWaveOut != NULL)) &&
	     (gpWaveHdr->dwFlags & WHDR_DONE) )
//!!		DPF2("DONE BIT SET!\n");
		;
#endif
}
