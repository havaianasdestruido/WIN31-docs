/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
/*
 * mplayer.c
 *
 * This file contains the code that implements the "MPlayer" (main) dialog box.
 *
 */

/* include files */

#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>
#include "mplayer.h"
#include "sbutton.h"

/* globals */

HMENU   ghMenu;                     /* handle to the dialog's main menu       */
HMENU   ghDeviceMenu;               /* handle to the Device popup menu        */ 
HWND    ghwndApp;                   /* handle to the MPlayer (main) dialog box*/
HWND    ghwndMap;                   /* handle to the track map window         */
HWND    ghwndStatic;                /* handle ot the static text window       */ 
HWND    ghwndSB;                    /* handle to the scrollbar window         */
HWND    ghwndPlay;                  /* handle to the 'Play' pushbutton        */
HWND    ghwndPause;                 /* handle to the 'Pause' pushbutton       */
HWND    ghwndStop;                  /* handle to the 'Stop' pushbutton        */
HWND    ghwndEject;                 /* handle ot the 'Eject' pushbutton       */
WORD    gwStatus = STATUS_STARTUP;  /* device status (if <gwDeviceID> != NULL)*/
WORD    gwCurScale;                 /* menu ID of the current style           */ 
WORD    gwScrollPos;                /* the current position of the scrollbar  */
DWORD	gdwSeekPosition;	    /* Place to seek to next */
BOOL    gfValidMediaInfo;           /* are we displaying valid media info?    */
BOOL    gfValidCaption;             /* are we displaying a valid caption?     */
BOOL    gfScrollTrack;              /* is user dragging the scrollbar thumb?  */
BOOL	gfUsesFiles;		    /* Does current device use files?	      */
BOOL	gfDisablePause;		    /* Is pause known to not work?	      */
DWORD   dwLastPageUpTime;           /* time of last page-left operation       */

BOOL    gfAppActive = TRUE;         /* Are we the active application?         */

WORD        gwCurDevice  = 0;                   /* current device */
WORD        gwNumDevices = 0;                   /* number of available media devices      */
MCIDEVICE   garMciDevices[MAX_MCI_DEVICES];     /* array with info about a device */

static SZCODE	aszNULL[] = "";

/* Process file drop/drag options. */
static void PASCAL NEAR doDrop(HWND hwnd, WORD wParam)
{
	if(DragQueryFile((HANDLE)wParam,0xFFFF,NULL,0)){ /* # of files dropped */
		char  szPath[_MAX_PATH];

		/* If user draged/dropped a file regardless of keys pressed
		 * at the time, open the first selected file from file
		 * manager.
		 */
		DragQueryFile((HANDLE)wParam,0,szPath,sizeof(szPath));
                SetActiveWindow(hwnd);

                if (OpenMciDevice(szPath, 0))
                    PostMessage(hwnd, WM_COMMAND, (WPARAM)ID_PLAY, 0);
	}
        DragFinish((HANDLE)wParam);     /* Delete structure alocated for WM_DROPFILES*/
}

/*
 * UpdateDisplay()
 *
 * Update the scrollbar, buttons, etc.  If the media information (media
 * length, no. tracks, etc.) is not currently valid, then update it first.
 *
 * The following table shows how the current status (value of <gwStatus>)
 * affects which windows are enabled:
 *
 *			Play	Pause	Stop	Eject
 *    STATUS_STOPPED	ENABLE			ENABLE
 *    STATUS_PAUSED	ENABLE	ENABLE	ENABLE	ENABLE
 *    STATUS_PLAYING		ENABLE	ENABLE	ENABLE
 *    STATUS_EJECTED				ENABLE
 *
 *    STATUS_NOTREADY	ALL DISABLED
 *    STATUS_WILDCARD	ALL ENABLED
 *    STATUS_SEEKING	ALL ENABLED
 *
 * The eject button is always enabled if the medium can be ejected and
 * disabled otherwise.
 *
 * In pause mode, either Play or Pause will cause an un-pause.
 *
 * In eject mode, either Play or Eject will cause the media door to close,
 * but Play will also begin play.  In any mode, Eject always does an
 * implicit Stop first.
 *
 * If <gwDeviceID> is NULL, then there is no current device and all four
 * of these buttons are disabled.
 *
 */
void FAR PASCAL UpdateDisplay(void)

{
    DWORD   dwPosition;             /* the current position within the medium */
    WORD    wScrollPos;             /* the current scrollbar position         */
    WORD    wStatusMCI;             /* status of the device according to MCI  */
    static char    achStatus[40];

    /*
     * If the track information is not valid (e.g. a CD was just inserted),
     * then update it.
     *
     */

    if (!gfValidMediaInfo)
        UpdateMCI();                /* update the appropriate global variables*/
	
    /*
     * Determine the current position and status ( stopped, playing, etc. )
     * as MCI believes them to be.
     *
     */

    wStatusMCI = StatusMCI(&dwPosition, achStatus, sizeof(achStatus));
    if (wStatusMCI == STATUS_SEEKING)
        dwPosition = gdwLastSeekToPosition;

    if (wStatusMCI != gwStatus) {

        /*
         * The current device status has
         * changed from the way MPlayer last perceived it, so update the display
         * and make MPlayer agree with MCI again.
         *
         */

	if (((wStatusMCI == STATUS_STOPPED) || (wStatusMCI == STATUS_PAUSED)) && (dwPosition >= gdwMediaLength + gdwMediaStart) && (dwPosition > 0) && (!gfScrollTrack)) {
            DPF("Auto-Rewind to media start\n");
	    PostMessage(ghwndApp,WM_HSCROLL,(WPARAM)SB_THUMBPOSITION,0L);
	    PostMessage(ghwndApp,WM_HSCROLL,(WPARAM)SB_ENDSCROLL,0L);
	}

        /*        
         * Enable or disable the various controls according to the new status,
         * following the rules given in the header to this function.
         *
         */   
	
	EnableWindow(ghwndSB, TRUE); // Good to always have something enabled

        ShowWindow(ghwndStatic, gwDeviceID ? SW_SHOW : SW_HIDE);

        EnableWindow(ghwndPlay, (gwDeviceID != NULL) &&
            ((wStatusMCI == STATUS_STOPPED) || (wStatusMCI == STATUS_PAUSED) ||
            (wStatusMCI == STATUS_WILDCARD) || (wStatusMCI == STATUS_SEEKING)));

        EnableWindow(ghwndPause, (gwDeviceID != NULL) && (!gfDisablePause) &&
            ((wStatusMCI == STATUS_PAUSED) || (wStatusMCI == STATUS_PLAYING)
		|| (wStatusMCI == STATUS_WILDCARD) || (wStatusMCI == STATUS_SEEKING)));

        EnableWindow(ghwndStop, (gwDeviceID != NULL) &&
            ((wStatusMCI == STATUS_PAUSED) || (wStatusMCI == STATUS_PLAYING)
		|| (wStatusMCI == STATUS_WILDCARD) || (wStatusMCI == STATUS_SEEKING)));

        EnableWindow(ghwndEject, (gwDeviceID != NULL) && gfCanEject);

        EnableWindow(ghwndMap, (gwDeviceID != NULL));
	
	/* Only set focus if we're the active window */
	if (gfAppActive && GetActiveWindow() == ghwndApp) {
	    if (wStatusMCI == STATUS_ERROR) {
                SetDlgFocus(ghwndSB);
	    } else if (wStatusMCI == STATUS_PLAYING) {
                SetDlgFocus(ghwndPause);
	    } else {
                SetDlgFocus(ghwndPlay);
	    }
	}
	
	if ((wStatusMCI == STATUS_EJECTED) || (gwStatus == STATUS_EJECTED)
		|| (gwStatus == STATUS_ERROR)) {

            /* Either the medium was just ejected, or it was just
             * re-inserted -- in either case, the media information (length,
             * # of tracks, etc.) is currently invalid and needs to be updated.
             *
             */

            gfValidMediaInfo = FALSE;
        }

        /*
         * Set <gwStatus> to agree with what MCI tells us, and update the
         * display accordingly.
         *
         */

        gwStatus = wStatusMCI;
        gfValidCaption = FALSE;
    }

    /* If the caption is not valid, then update it */

    if (!gfValidCaption) {

        char    ach[_MAX_PATH];   /* string used for the window caption */

        if (gwDeviceID == NULL) {
            lstrcpy(ach, gachAppName);      /* just display the app name  */
	} else if (gwStatus == STATUS_ERROR) {
	    wsprintf(ach, aszNotReadyFormat,
                (LPSTR) gachAppName,        /* display the app name and   */
                (LPSTR) gachFileDevice);    /*  the current file / device */
	} else {
	    wsprintf(ach, aszReadyFormat,
                (LPSTR) gachAppName,        /* display the app name and   */
                (LPSTR) gachFileDevice,     /*  the current file / device */
		(LPSTR) achStatus);
	}

        SetWindowText(ghwndApp, ach);
        gfValidCaption = TRUE;
    }

    /* Update the scrollbar thumb position unless the user is dragging it */
    /* or the media is current seeking to a previously requested position. */

    if (!gfScrollTrack && gfValidMediaInfo && gwStatus != STATUS_ERROR && wStatusMCI != STATUS_SEEKING) {

        if (gwDeviceID != NULL) {

            if (gdwMediaLength == 0L)
                wScrollPos = 0;
            else
                wScrollPos = (WORD) muldiv32(dwPosition - gdwMediaStart,
                    (DWORD) SCROLL_RANGE, gdwMediaLength);
            
        }
        else
            wScrollPos = 0;
		
        /* Avoid scrollbar flicker -- only update it if it changed */

        if (wScrollPos != gwScrollPos) {

            SetScrollPos(ghwndSB, wScrollPos, TRUE);
            gwScrollPos = wScrollPos;
        }
    }

    /* Finish any required window painting immediately */

    UpdateWindow(ghwndApp);
}


/*
 * EnableTimer(fEnable)
 *
 * Enable the display-update timer if <fEnable> is TRUE.
 * Disable the timer if <fEnable> is FALSE.
 *
 */

void FAR PASCAL EnableTimer(fEnable)

BOOL    fEnable;                    /* enable / disable timer flag */

{
#ifdef DEBUG
    DPF("EnableTimer(%d)  %dms\n", fEnable,
                  gfAppActive ? UPDATE_MSEC : UPDATE_INACTIVE_MSEC);
#endif

    if (fEnable)
        SetTimer(ghwndApp, UPDATE_TIMER, 
	    gfAppActive ? UPDATE_MSEC : UPDATE_INACTIVE_MSEC, NULL);
    else
        KillTimer(ghwndApp, UPDATE_TIMER);
}

/*
 * MPlayerDlgProc(hwnd, wMsg, wParam, lParam)
 *
 * This is the message processing routine for the MPLAYERBOX (main) dialog.
 * The routine returns TRUE iff the message has been processed.
 *
 */

BOOL FAR PASCAL MPlayerDlgProc(hwnd, wMsg, wParam, lParam)

HWND    hwnd;                       /* handle to the main dialog box window   */
WORD    wMsg;                       /* message number to be processed         */
WPARAM  wParam;                     /* message-dependent parameter            */ 
LPARAM  lParam;                     /* message-dependent parameter            */

{
    DWORD       dwPosition;         /* player's current position in the medium*/
    WORD        wScrollPos;         /* current position of the scrollbar      */
    DWORD       dwCurTime;          /* last time of a page-left operation     */
    MSG		msg;
    
    extern WORD gwCurDevice;
    
    switch (wMsg) {

        case WM_INITDIALOG:
            InitMPlayerDialog(hwnd, (int)(LONG)lParam);
            return FALSE; /* Indicates focus has been set */

	case MM_MCINOTIFY:
	    if ((WORD)wParam == MCI_NOTIFY_FAILURE) {
		Error(ghwndApp, IDS_NOTIFYFAILURE);
	    }
	    break;

#ifdef GRAYUI
        case WM_CTLCOLOR:
            if (HIWORD(lParam) != CTLCOLOR_SCROLLBAR)
            {
                SetBkColor((HDC)wParam, rgbButtonFace);
                SetTextColor((HDC)wParam, rgbButtonText);
                return (BOOL)hbrButtonFace;
            }
            break;
#endif
        case WM_WININICHANGE:
            if (!lParam || !lstrcmpi((LPCSTR)lParam, (LPCSTR)aszIntl))
               if (GetIntlSpecs())
                  InvalidateRect(ghwndMap, NULL, TRUE);		 
            return 0L;	    

        case WM_COMMAND:

            switch ((WORD)wParam) {

               case ID_PLAY:

                    /* Start playing the medium */

                    switch(gwStatus) {

                        case STATUS_STOPPED:
                        case STATUS_PAUSED:
                        case STATUS_PLAYING:
			case STATUS_WILDCARD:
			case STATUS_SEEKING:
                            PlayMCI();
                        break;

                        case STATUS_EJECTED:
                        break;
                    }

                gwStatus = STATUS_STARTUP;    // force rewind if needed
                break;
		
                case ID_PAUSE:

                    /* Pause the medium, unless we are already paused */

                    switch(gwStatus) {

                        case STATUS_PAUSED:

                            PlayMCI();
                        break;

                        case STATUS_PLAYING:
			case STATUS_WILDCARD:
			case STATUS_SEEKING:

                            PauseMCI();
                        break;

                        case STATUS_STOPPED:
                        case STATUS_EJECTED:
                        break;
                    }

                break;
		
                case ID_STOP:


                    /* Stop the medium */

                    switch(gwStatus) {

                        case STATUS_PAUSED:
                        case STATUS_PLAYING:
                        case STATUS_STOPPED:
			case STATUS_WILDCARD:
			case STATUS_SEEKING:

                            StopMCI();
                        break;

                        case STATUS_EJECTED:
                        break;

                    }

                break;

                case ID_EJECT:

                    /*
                     * Eject the medium if it currently isn't ejected. If it
                     * is currently ejected, then load the new medium into
                     * the device.
                     *
                     */

                    switch(gwStatus) {

                        case STATUS_PLAYING:
                        case STATUS_PAUSED:

                            StopMCI();
                            EjectMCI(TRUE);

                        break;

                        case STATUS_STOPPED:
			case STATUS_WILDCARD:
			case STATUS_SEEKING:
			case STATUS_ERROR:
			    
                            EjectMCI(TRUE);

                        break;

                        case STATUS_EJECTED:

                            EjectMCI(FALSE);

                        break;
                    }
                    break;
		
                case IDM_OPEN:

                    /* Invoke the "Open Media File" dialog box */

                    DoOpen();
                    break;
		
                case IDM_EXIT:

                    /*
                     * The 'Exit' option was selected or the user closed the
                     * app via the System menu, so clean up.
                     *
                     */
                    //EndDialog(hwnd, TRUE);
		    PostMessage(ghwndApp,WM_CLOSE,0,0L);
		    return TRUE;
		    break;

                
                case IDM_TRACKS:
                case IDM_TIME:

                    if ( (WORD)wParam != gwCurScale ) {

                        CheckMenuItem(ghMenu, gwCurScale,
                            MF_BYCOMMAND | MF_UNCHECKED);
                        CheckMenuItem(ghMenu, (WORD)wParam,
                            MF_BYCOMMAND | MF_CHECKED);

                        /*
                         * Invalidate the track map window so it will be
                         * redrawn with the correct positions, etc.
                         *
                         */

                        gwCurScale = (WORD)wParam;
                        InvalidateRect(ghwndMap, NULL, TRUE);
                    }

                break;

                case IDM_INDEX:

                    WinHelp(hwnd, gszHelpFileName, HELP_INDEX, 0L);

                break;

                case IDM_SEARCH:

                    WinHelp(hwnd, gszHelpFileName, HELP_PARTIALKEY, 
			    (DWORD)(LPSTR)aszNULL);

                break;
        
                case IDM_USING:

                    WinHelp(hwnd, gszHelpFileName, HELP_HELPONHELP, 0L);

                break;

		case IDM_ABOUT:
		    ShellAbout(hwnd, gachAppName, aszNULL, 
			    LoadIcon(ghInst, MAKEINTRESOURCE(APPICON)));
                break;

                default:

                    /*
                     * Determine if the user selected one of the entries in
                     * the Device menu.
                     *
                     */

                    if (((WORD)wParam > (WORD)IDM_DEVICE0) && ((WORD)wParam <= (WORD)IDM_DEVICE0 + gwNumDevices) ) {
                        DoChooseDevice((WORD)wParam-IDM_DEVICE0);
                    }

            }

            UpdateDisplay();

        break;

        case WM_CLOSE:
	    WriteOutPosition();
	    DestroyWindow(ghwndApp);
	    return TRUE;
        
        case WM_ENDSESSION:
	    if ((WORD)wParam) {
		    WriteOutPosition();
		    CloseMCI(FALSE);
	    }
	    break;

        case WM_DESTROY:
            WinHelp(hwnd, gszHelpFileName, HELP_QUIT, 0L);

            /*
             * Relinquish control of whatever MCI device we were using (if any). If
             * this device is not shareable, then performing this action allows
             * someone else to gain access to the device.
             *
             */

            CloseMCI(FALSE);

            PostQuitMessage(0);
            return TRUE;

        case WM_TIMER:
       
            UpdateDisplay();
	    PeekMessage(&msg, hwnd, WM_TIMER, WM_TIMER, PM_REMOVE);
            break;

        case WM_HSCROLL:
	    /* If the media has no size, we can't seek. */
	    if (gdwMediaLength == 0L)
		break;
	    
            switch ((WORD)wParam) {

                case SB_LINEUP:                 /* left scroll arrow  */
                case SB_LINEDOWN:               /* right scroll arrow */

                    DPF2("SB_LINEUP/DOWN\n");
		    gfScrollTrack = TRUE;
                    /*
                     * Set the new position within the medium to be 
                     * slightly before/after the current position if the
                     * left/right scroll arrow was clicked on.
                     *
                     */

                    if ((WORD)wParam == SB_LINEUP)
                        wScrollPos = gwScrollPos - SCROLL_GRANULARITY;
                    else
                        wScrollPos = gwScrollPos + SCROLL_GRANULARITY;
		    goto seektonewposition;

                break;

                case SB_PAGEUP:                 /* page-left */

                    DPF2("SB_PAGEUP\n");
		    gfScrollTrack = TRUE;
		    
                    /*
                     * If the user just did a page-left a short time ago,
                     * then seek to the start of the previous track.
                     * Otherwise, seek to the start of this track.
                     *
		     */
		    
		    if (gwCurScale == IDM_TIME) {
			wScrollPos = gwScrollPos - SCROLL_BIGGRAN;
		seektonewposition:
			SetScrollPos(ghwndSB, wScrollPos, TRUE);
			gwScrollPos = GetScrollPos(ghwndSB, SB_CTL);

		    } else {

			dwCurTime = GetCurrentTime();

			if (dwCurTime - dwLastPageUpTime < SKIPTRACKDELAY_MSEC)
			    SkipTrackMCI(-1);
			else
			    SkipTrackMCI(0);

			dwLastPageUpTime = dwCurTime;
		    }

                break;

                case SB_PAGEDOWN:               /* page-right */

                    DPF2("SB_PAGEDOWN\n");
		    gfScrollTrack = TRUE;
		    
		    if (gwCurScale == IDM_TIME) {
			wScrollPos = gwScrollPos + SCROLL_BIGGRAN;
			goto seektonewposition;
		    } else {
			/* Seek to the start of the next track */

			SkipTrackMCI(1);
		    }

                break;

                case SB_THUMBTRACK:             /* track thumb movement */

                    DPF2("SB_THUMBTRACK: %u\n", LOWORD(lParam));
                    gfScrollTrack = TRUE;

                break;
		
		case SB_TOP:
		    lParam = 0L;
		    goto fakethumbposition;
		    
		case SB_BOTTOM:
		    (LONG)lParam = SCROLL_RANGE;
		    goto fakethumbposition;

                case SB_THUMBPOSITION:          /* thumb has been positioned */
fakethumbposition:
                    DPF2("SB_THUMBPOSITION: %u\n", LOWORD(lParam));
		    gfScrollTrack = TRUE;
		    
                    gwScrollPos = LOWORD(lParam);
                    SetScrollPos(ghwndSB, gwScrollPos, TRUE);
                break;

                case SB_ENDSCROLL:              /* user let go of scroll thumb*/
		    gfScrollTrack = FALSE;
                    DPF2("SB_ENDSCROLL\n");

		    /* New as of 2/7/91: Only seek on ENDSCROLL */
		    
		    /*
                     * Calculate the new position in the medium
                     * corresponding to the scrollbar position, and seek
                     * to this new position.
                     *
                     */

		    if (gdwSeekPosition) {
			dwPosition = gdwSeekPosition;
			gdwSeekPosition = 0;
		    } else
			dwPosition = muldiv32((DWORD) gwScrollPos,
			    gdwMediaLength, (DWORD) SCROLL_RANGE) + gdwMediaStart;
			
                    SeekMCI(dwPosition);

                break;
            }

        break;

        case WM_SYSCOMMAND:

            switch ((WORD)wParam) {

                case SC_MINIMIZE:

                    DPF("minimized -- turn off timer\n");

                    EnableTimer(FALSE);

                break;

                case SC_MAXIMIZE:
                case SC_RESTORE:

		    if (gwDeviceID != NULL) {
                        DPF("un-minimized -- turn timer back on\n");
			EnableTimer(TRUE);
		    }

                break;

            }
	    
        break;
	
	case WM_ACTIVATE:
	    /* Only set focus if we're becoming the active window */
	    if ((WORD)wParam) {
		if (gwStatus == STATUS_ERROR) {
                    SetDlgFocus(ghwndSB);
		} else if (gwStatus == STATUS_PLAYING) {
                    SetDlgFocus(ghwndPause);
		} else {
                    SetDlgFocus(ghwndPlay);
		}
            }

            // fall through
	
	case WM_ACTIVATEAPP:
	
	    gfAppActive = ((WORD)wParam != 0);
	    if (gwDeviceID != NULL) {
		EnableTimer(TRUE);
	    }
            break;

        case WM_SYSCOLORCHANGE:

            ControlCleanup();
            ControlInit(ghInst,ghInst);
            break;
	   
	case WM_DROPFILES: /*case added 10/07/91 for file drag /drop support*/
            doDrop(hwnd, (WORD)wParam);
	    break;
    }

    return FALSE;
}

#ifdef DEBUG

void FAR cdecl dprintf(LPSTR szFormat, ...)
{
    char ach[128];
    int  s,d;

////extern FAR PASCAL OutputDebugStr(LPSTR);

    s = wvsprintf (ach,szFormat,(LPSTR)(&szFormat+1));
#if 0
    lstrcat(ach,"\n");
    s++;
#endif
    for (d=sizeof(ach)-1; s>=0; s--)
    {
        if ((ach[d--] = ach[s]) == '\n')
            ach[d--] = '\r';
    }

    OutputDebugStr("MPLAYER: ");
    OutputDebugStr(ach+d+1);
}

#endif
