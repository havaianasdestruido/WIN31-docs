/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/* wavedisp.c
 *
 * Implements waveform display control ("td_wavedisplay").
 *
 * This is NOT a general-purpose control (see the globals below).
 *
 * The waveform is represented as a string of characters in a font that
 * consists of vertical lines that correspond to different amplitudes.
 *
 * WARNING: this control cheats: it stores information in globals, so you
 * couldn't put it in a DLL (or use two of them in the same app)
 * without changing it.
 */

#include "nocrap.h"
#include <windows.h>
#include <mmsystem.h>
#include "SoundRec.h"

#define abs(x)  ((x) < 0 ? -(x) : (x))


/* constants */
#define MAX_TRIGGER_SEARCH	200		// limit search for trigger pt.
#define MIN_TRIGGER_SAMPLE	(128 - 8)	// look for silent part
#define MAX_TRIGGER_SAMPLE	(128 + 8)	// look for silent part

#define MIN_TRIG16_SAMPLE	(-1024)		// look for silent part
#define MAX_TRIG16_SAMPLE	(1024)		// look for silent part


/* globals */
static NPSTR    gpbWaveDisplay;                 // text string in WaveLine font
static RECT     grcWaveDisplay;                 // wave display rectangle
static HBITMAP  ghbmWaveDisplay;                // mono bitmap.
static HDC      ghdcWaveDisplay;                // memory DC for bitmap.

/* UpdateWaveDisplayString()
 *
 * Copy samples from just before the current position in the sample buffer
 * to the wave display string.  The code tries to find a good "trigger point"
 * in the waveform so that the waveform will be aligned at the beginning of
 * a wave.
 *
 * the wave display string will contain numbers in the range 0-15
 *
 *	for 8  bit:   x' = abs(x-128)/8
 *	for 16 bit:   x' = abs(x)/2048
 *
 */
static void NEAR PASCAL
UpdateWaveDisplayString(void)
{
        BYTE *          pbSrc;          // pointer into <gpWaveSamples>
        int *           piSrc;          // 16-bit pointer into <gpWaveSamples>
        int             cbSrc;          // number of samples that can be copied
        BYTE *          pbDst;          // pointer into <gpbWaveDisplay>
        int             cbDst;          // size of <gpWaveDisplay>
        int             cbTrigger;      // limit the search for a "trigger"
	BYTE		b;
	int		i;
        int             cnt;

	BOOL		fStereoIn;
	BOOL		fEightIn;

        cbDst = grcWaveDisplay.right - grcWaveDisplay.left;
        pbDst = gpbWaveDisplay;

        fStereoIn = gpWaveFormat->nChannels != 1;
        fEightIn  = ((LPPCMWAVEFORMAT)gpWaveFormat)->wBitsPerSample == 8;

	/* search for a "trigger point" if we are recording or playing */
	if ((ghWaveOut != NULL) || (ghWaveIn != NULL))
                cbTrigger = MAX_TRIGGER_SEARCH;
	else
                cbTrigger = 0;

	if (gpWaveSamples == NULL)
	{
		/* no document at all is open */
                cbSrc = 0;
	}
	else
	{
		long	lStartOffsetSrc, lEndOffsetSrc;

		/* align the *right* side of wave display to the current
		 * position in the wave buffer, so that during recording
		 * we see only samples that have just been recorded
		 */
                lStartOffsetSrc = glWavePosition - (cbDst + cbTrigger);
		lEndOffsetSrc = glWavePosition;
		if (lStartOffsetSrc < 0)
			lEndOffsetSrc -= lStartOffsetSrc, lStartOffsetSrc = 0L;
		if (lEndOffsetSrc > glWaveSamplesValid)
			lEndOffsetSrc = glWaveSamplesValid;
		    
                cbSrc = (int)wfSamplesToBytes(gpWaveFormat, lEndOffsetSrc - lStartOffsetSrc);

                //
                // copy samples from buffer into local one
                //
                MemCopy(gpbWaveDisplay, gpWaveSamples + wfSamplesToBytes(gpWaveFormat, lStartOffsetSrc), cbSrc);

                pbSrc = (char *) gpbWaveDisplay;
                piSrc = (int *) gpbWaveDisplay;
        }

        if (cbTrigger > 0)
        {
                cbTrigger = min(cbSrc, cbTrigger);

                /* search for a silent part in waveform */
                if (fEightIn)
                {
                        while (cbTrigger > 0)
                        {
                                b = *pbSrc;
                                if ((b > MIN_TRIGGER_SAMPLE) && (b < MAX_TRIGGER_SAMPLE))
                                        break;
                                cbSrc--, pbSrc++, cbTrigger--;
                                if (fStereoIn)
                                        pbSrc++;
                        }
                }
                else
                {
                        while (cbTrigger > 0)
                        {
                                i = *piSrc;
                                if ((i > MIN_TRIG16_SAMPLE) && (i < MAX_TRIG16_SAMPLE))
                                        break;
                                cbSrc--, piSrc++, cbTrigger--;
                                if (fStereoIn)
                                        piSrc++;
                        }
                }

                /* search for a non-silent part in waveform (this is the "trigger") */
                if (fEightIn)
                {
                        while (cbTrigger > 0)
                        {
                                b = *pbSrc;
                                if ((b <= MIN_TRIGGER_SAMPLE) || (b >= MAX_TRIGGER_SAMPLE))
                                        break;
                                cbSrc--, pbSrc++, cbTrigger--;
                                if (fStereoIn)
                                        pbSrc++;
                        }
                }
                else
                {
                        while (cbTrigger > 0)
                        {
                                i = *piSrc;
                                if ((i <= MIN_TRIG16_SAMPLE) || (i >= MAX_TRIG16_SAMPLE))
                                        break;
                                cbSrc--, piSrc++, cbTrigger--;
                                if (fStereoIn)
                                        piSrc++;
                        }
                }
        }

        cnt = min(cbSrc, cbDst);
        cbDst -= cnt;

	/* map samples to string characters */
	if (fEightIn)
	{
                while (cnt-- > 0)
		{
			b = *pbSrc++;
                        *pbDst++ = (BYTE)(abs((int)b-128)/8);
			if (fStereoIn)
                                pbSrc++;
		}
	}
	else
	{
                while (cnt-- > 0)
		{
			i = *piSrc++;
                        *pbDst++ = (BYTE)(abs(i)/2048);
			if (fStereoIn)
				piSrc++;
		}
        }

	/* if necessary, pad the strings with whatever character represents
	 * the "silence level"
	 */
	while (cbDst-- > 0)
                *pbDst++ = 0;
}

/* WaveDisplayWndProc()
 *
 * This is the window procedure for the "WaveDisplay" control.
 */
LONG FAR PASCAL _export
WaveDisplayWndProc(HWND hwnd, WORD wMsg, WORD wParam, LONG lParam)
{
	PAINTSTRUCT	ps;
	RECT		rc;
        int             i;
        int             n;
        int             dx;
        int             dy;

	switch (wMsg)
	{
	case WM_CREATE:
		/* make the window a bit bigger so that it lines up with
		 * the frames of the shadow-frames beside it
                 */

                /* allocate <gpbWaveDisplay> */
		GetClientRect(hwnd, &grcWaveDisplay);
                InflateRect(&grcWaveDisplay, -1, -1); // account for border

                gpbWaveDisplay = (NPSTR) LocalAlloc(LMEM_FIXED,
                        (grcWaveDisplay.right+MAX_TRIGGER_SEARCH) * 4);

                if (gpbWaveDisplay == NULL)
                        return -1;                   // out of memory

                ghdcWaveDisplay = CreateCompatibleDC(NULL);

                if (ghdcWaveDisplay == NULL)
                        return -1;                   // out of memory

                ghbmWaveDisplay = CreateBitmap(
                        grcWaveDisplay.right-grcWaveDisplay.left,
                        grcWaveDisplay.bottom-grcWaveDisplay.top,
                        1,1,NULL);

                if (ghbmWaveDisplay == NULL)
                        return -1;                   // out of memory

                SelectObject(ghdcWaveDisplay, ghbmWaveDisplay);
		break;

	case WM_DESTROY:
                /* free <gpbWaveDisplay> */
                if (gpbWaveDisplay != NULL)
                {
                        LocalFree((HANDLE) gpbWaveDisplay);
                        gpbWaveDisplay = NULL;
                }

                if (ghbmWaveDisplay != NULL)
                {
                        DeleteDC(ghdcWaveDisplay);
                        DeleteObject(ghbmWaveDisplay);
                        ghdcWaveDisplay = NULL;
                        ghbmWaveDisplay = NULL;
                }

		break;

	case WM_ERASEBKGND:
		/* draw the border and fill */
		GetClientRect(hwnd, &rc);
		DrawShadowFrame(wParam, &rc);
		return 0L;

	case WM_PAINT:
                BeginPaint(hwnd, &ps);

                if (!IsWaveFormatPCM(gpWaveFormat))
                {
                        FillRect(ps.hdc, &grcWaveDisplay, ghbrPanel);
                }
                else if (gpbWaveDisplay != NULL)
		{
                        /* update <gpbWaveDisplay> */
                        UpdateWaveDisplayString();

                        dx = grcWaveDisplay.right-grcWaveDisplay.left;
                        dy = grcWaveDisplay.bottom-grcWaveDisplay.top;

                        //
                        // update the bitmap.
                        //
                        PatBlt(ghdcWaveDisplay,0,0,dx,dy,BLACKNESS);
                        PatBlt(ghdcWaveDisplay,0,dy/2,dx,1,WHITENESS);

                        for (i=0; i<dx; i++)
                        {
			    n = gpbWaveDisplay[i];	// 0 - 15
                            if (n > 0)
                                PatBlt(ghdcWaveDisplay,
                                    i, dy/2-n,
                                    1, n*2+1, WHITENESS);
                        }

			/* draw the waveform */
                        SetTextColor(ps.hdc, RGB_BGWAVEDISP);
                        SetBkColor(ps.
                        hdc, RGB_FGWAVEDISP);

                        BitBlt(ps.hdc, grcWaveDisplay.left, grcWaveDisplay.top,
                            dx,dy, ghdcWaveDisplay, 0, 0, SRCCOPY);
		}

		EndPaint(hwnd, &ps);
		return 0L;
	}

	return DefWindowProc(hwnd, wMsg, wParam, lParam);
}
