/*
	mmsound.c

	Level 1 sound device driver 

	Copyright (c) Microsoft Corporation 1990. All rights reserved

*/

#include <windows.h>
#include <mmsystem.h>
#include "mmsound.h"

extern	void NEAR PASCAL SpeakerBeep(void);   // in UTIL.ASM
        BOOL NEAR PASCAL LinkToMM(void);

/**************************************************************************

	local data

***************************************************************************/

static	SNDPLAYSOUND  lpfnSndPlaySound;
TIMESETEVENT  lpfntimeSetEvent;
TIMEKILLEVENT lpfntimeKillEvent;

BYTE fLinked;
BYTE fTimer;

static	PSTR aszSystemSounds[] = {
	"SystemDefault",	// MB_OK               0x0000
	"SystemHand",		// MB_ICONHAND         0x0010
	"SystemQuestion",	// MB_ICONQUESTION     0x0020
	"SystemExclamation",	// MB_ICONEXCLAMATION  0x0030
	"SystemAsterisk",	// MB_ICONASTERISK     0x0040
};

static  char aszMMSystemDll[] = "MMSYSTEM";

#define ORD_SNDPLAYSOUND        MAKEINTATOM(2)
#define ORD_TIMESETEVENT        MAKEINTATOM(602)
#define ORD_TIMEKILLEVENT       MAKEINTATOM(603)

/****************************************************************************
@doc INTERNAL

@api void | DoBeep | This function makes the machine go beep.

@param WORD | wType | type of sound to play, if wType is (-1)
do beep is being called at interupt time, otherwise wType is
a MessageBox flag

@rdesc There is no return value.

@comm All the sounds invoked by calls to MessageBeep() are
ASYNC.  This is the only way to have a sound start playing 
while the app puts up a message box.
****************************************************************************/

void	FAR PASCAL _loadds DoBeep(
	WORD	wType)
{
	// check for interupt time, and just use the PC-Speaker
        if (wType != -1 && (fLinked || LinkToMM()) ) {
            wType = (wType & MB_ICONMASK) >> MB_MASKSHIFT;
            if (wType >= sizeof(aszSystemSounds)/sizeof(aszSystemSounds[0]))
	        wType = 0;
	    if ((*lpfnSndPlaySound)((LPSTR)aszSystemSounds[wType], SND_ASYNC))
	        return;
	}
        SpeakerBeep();
}

BOOL    NEAR PASCAL LinkToMM(void)
{
    HMODULE hmMMSystem;

    if (hmMMSystem = GetModuleHandle(aszMMSystemDll)) {
        lpfnSndPlaySound  = (SNDPLAYSOUND)GetProcAddress(hmMMSystem,  ORD_SNDPLAYSOUND);
        lpfntimeSetEvent  = (TIMESETEVENT)GetProcAddress(hmMMSystem,  ORD_TIMESETEVENT);
        lpfntimeKillEvent = (TIMEKILLEVENT)GetProcAddress(hmMMSystem, ORD_TIMEKILLEVENT);

        /* call timekillEvent which is spec'd to return 
         * MMSYSERR_NODRIVER if the timer driver is not installed.
         */
        
        if (!fTimer && ((*lpfntimeKillEvent)(0) != MMSYSERR_NODRIVER))
            fTimer = 1; 
        
        fLinked = 1;
    }
    return fLinked;
}
