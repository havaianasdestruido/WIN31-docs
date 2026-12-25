/*****************************************************************************
    map.c


    midi mapper run-time

    Copyright (c) Microsoft Corporation 1990-1991. All rights reserved

*****************************************************************************/

#include <windows.h>
#include <string.h>
#include "mmsystem.h"
#include "mmddk.h"
#include "midimap.h"
#include "midi.h"
#include "extern.h"

#define	ISSTATUS(bData)		((bData) & 0x80)
#define	FILTERCHANNEL(bStatus)	((BYTE)((bStatus) & 0xf0))
#define	FILTERSTATUS(bStatus)	((BYTE)((bStatus) & 0x0f))

#define	STATUS_NOTEOFF		0x80
#define	STATUS_NOTEON		0x90
#define	STATUS_POLYPHONICKEY	0xa0
#define	STATUS_CONTROLCHANGE	0xb0
#define	STATUS_PROGRAMCHANGE	0xc0
#define	STATUS_CHANNELPRESSURE	0xd0
#define	STATUS_PITCHBEND	0xe0

#define	STATUS_SYS		0xf0
#define	STATUS_SYSEX		0xf0
#define	STATUS_QFRAME		0xf1
#define	STATUS_SONGPOINTER	0xf2
#define	STATUS_SONGSELECT	0xf3
#define	STATUS_F4		0xf4
#define	STATUS_F5		0xf5
#define	STATUS_TUNEREQUEST	0xf6
#define	STATUS_EOX		0xf7
#define	STATUS_TIMINGCLOCK	0xf8
#define	STATUS_F9		0xf9
#define	STATUS_START		0xfa
#define	STATUS_CONTINUE		0xfb
#define	STATUS_STOP		0xfc
#define	STATUS_FD		0xfd
#define	STATUS_ACTIVESENSING	0xfe
#define	STATUS_SYSTEMRESET	0xff

#define	CONTROL_VOLUME		0x07

#define	MIDIDATABUFFER		512

#define	STATE_MAPNAILED		0x0001
#define	STATE_DATANAILED	0x0002
#define	STATE_CODENAILED	0x0004

/*****************************************************************************

    local structures 

*****************************************************************************/

typedef	unsigned char huge *     HPBYTE;

#define	DEV_PREPARED	0x0001

typedef struct mididev_tag {
    WORD    wDeviceID;
    WORD    wChannel;
    WORD    fwFlags;
    HMIDIOUT   hMidi;
} MIDIDEV;
typedef MIDIDEV *PMIDIDEV;

/*****************************************************************************

    local data

*****************************************************************************/

static HGLOBAL        hCurMap;         // handle of current midi map
static WORD           wChannelMask;    // which channels are on
static WORD           wPatchMask;      // which channels have patch maps
static MIDIDEV        mapdevs[16];     // contains device info. for each midi device in the current map.
static MIDIDEV        chnldevs[16];    // map channels to midi devices.
static LPMIDIPATCHMAP lpPMap;          // current patch map
static LPMIDIKEYMAP   lpKMap;          // current key map
static BYTE           curpatch[16];    // what is the currently selected patch for each channel
static BYTE           status;          // virtual running status
static BYTE           bCurrentStatus;  // Current message type
static BYTE           fActiveChannel;  // Channel message to active channel
static BYTE           bCurrentLen;     // Current message length, if any

static DWORD          OpenCallback;    // Open Callback parameter
static DWORD          OpenInstance;    // Open Instance parameter
static DWORD          OpenFlags;       // Open Param2
static HMIDIOUT       hmidiMapper;     // Handle of current mapper device
static LPMIDIHDR      pmidihdrMapper;  // Buffer used for mapped devices
static WORD           wfStateFlags;    // State flags for device
extern BYTE FAR       bMidiLengths[];  // Lengths in lengths.c
extern BYTE FAR       bSysLengths[];   // Lengths in lengths.c

#define	MIDILENGTH(bStatus)	(bMidiLengths[((bStatus) & 0x70) >> 4])
#define	SYSLENGTH(bStatus)	(bSysLengths[(bStatus) & 0x07])

#define lpCurMap ((LPMIDIMAP)MAKELONG(0,hCurMap))  // pointer to current midi map

WORD mapLockCount;

WORD FAR PASCAL modGetDevCaps(LPMIDIOUTCAPS lpCaps, WORD wSize);
WORD FAR PASCAL modCachePatches(WORD msg, WORD wBank, LPPATCHARRAY lpPatchArray, WORD wFlags);
static WORD FAR PASCAL midiReadCurrentSetup(LPMIDIOPENDESC lpOpen, DWORD dwParam2);

LRESULT FAR PASCAL DriverProc(DWORD, HDRVR, UINT, LPARAM, LPARAM);
#pragma alloc_text(_FIX, DriverProc)

static void NEAR PASCAL modShortData(LPBYTE pbData);
static void NEAR PASCAL modLongData(HPBYTE pbData, DWORD dDataLength);
static void NEAR PASCAL modTranslateEvent(LPBYTE pbData, BYTE bStart, BYTE bLength);
#pragma alloc_text(_FIX, modShortData,modLongData,modTranslateEvent)

DWORD FAR PASCAL _loadds modMessage(WORD id, WORD msg, DWORD dwUser, DWORD dwParam1, DWORD dwParam2);
static void PASCAL FAR CallbackNotification(UINT message, DWORD dwParam);
static void NEAR PASCAL modSendLongData(WORD wMessageLength, BOOL fBroadcast);
static	BOOL NEAR PASCAL modHeaderDone(void);
#pragma alloc_text(_FIX, modMessage,CallbackNotification,modSendLongData,modHeaderDone)

static WORD PASCAL NEAR TranslateError(MMAPERR mmaperr)
{
	switch (mmaperr) {
	case MMAPERR_INVALIDPORT:
            return MIDIERR_NODEVICE;
	case MMAPERR_MEMORY:
		return MMSYSERR_NOMEM;
	case MMAPERR_INVALIDSETUP:
		return MIDIERR_INVALIDSETUP;
	}
	return MIDIERR_NOMAP;
}

static	BOOL NEAR PASCAL GlobalNail(
	HGLOBAL	hSegment,
	WORD	wFlag)
{
	if (GlobalWire(hSegment)) {
		if (GlobalPageLock(hSegment)) {
			wfStateFlags |= wFlag;
			return TRUE;
		}
		GlobalUnWire(hSegment);
	}
	return FALSE;
}

static	void NEAR PASCAL GlobalUnNail(
	HGLOBAL	hSegment,
	WORD	wFlag)
{
	if (wfStateFlags & wFlag) {
		GlobalPageUnlock(hSegment);
		GlobalUnWire(hSegment);
		wfStateFlags &= ~wFlag;
	}
}

static	void PASCAL NEAR ReleaseResources(
	void)
{
	UINT	uDevice;

	GlobalUnNail((HGLOBAL)HIWORD((DWORD)(LPVOID)&hCurMap), STATE_DATANAILED);
	GlobalUnNail(hCurMap, STATE_MAPNAILED);
	GlobalUnNail((HGLOBAL)HIWORD(DriverProc), STATE_CODENAILED);
	for (uDevice = 0; (uDevice < 16) && (mapdevs[uDevice].wDeviceID != -1); uDevice++) {
		if (mapdevs[uDevice].hMidi) {
			midiOutReset(mapdevs[uDevice].hMidi);
			if (mapdevs[uDevice].fwFlags & DEV_PREPARED) {
				midiOutUnprepareHeader(mapdevs[uDevice].hMidi, pmidihdrMapper, sizeof(MIDIHDR));
				mapdevs[uDevice].fwFlags &= ~DEV_PREPARED;
			}
			midiOutClose(mapdevs[uDevice].hMidi);
			mapdevs[uDevice].hMidi = NULL;
			mapdevs[uDevice].wDeviceID = -1;
		}
	}
	if (hCurMap) {
		GlobalFree(hCurMap);
		hCurMap = NULL;
	}
	if (pmidihdrMapper) {
		GlobalFreePtr(pmidihdrMapper);
		pmidihdrMapper = NULL;
	}
}

static	WORD PASCAL FAR CloseMidiDevice(
	void)
{
	ReleaseResources();
	CallbackNotification(MOM_CLOSE, 0);
	return 0;
}

static	void PASCAL FAR CallbackNotification(
	UINT	message,
	DWORD	dwParam)
{
	if (OpenCallback)
		DriverCallback(OpenCallback, HIWORD(OpenFlags) | DCB_NOSWITCH, (HANDLE)hmidiMapper, message, OpenInstance, dwParam, 0);
}

/***************************************************************************
 * @doc INTERNAL
 *
 * @api LRESULT | DriverProc | The entry point for an installable driver.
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
 * @parm HDRVR  | hDriver | This is the handle returned to the
 *     application by the driver interface.
 *          
 * @parm UINT | wMessage | The requested action to be performed. Message
 *     values below <m DRV_RESERVED> are used for globally defined messages.
 *     Message values from <m DRV_RESERVED> to <m DRV_USER> are used for
 *     defined driver protocols. Messages above <m DRV_USER> are used
 *     for driver specific messages.
 *
 * @parm LPARAM | lParam1 | Data for this message.  Defined separately for
 *     each message
 *
 * @parm LPARAM | lParam2 | Data for this message.  Defined separately for
 *     each message
 *
 * @rdesc Defined separately for each message. 
 ***************************************************************************/

LRESULT FAR PASCAL DriverProc(DWORD dwDriverID, HDRVR hDriver, UINT wMessage, LPARAM lParam1, LPARAM lParam2)
{
    //
    //  NOTE DS is not valid here.
    //
    switch (wMessage) {
        
        case DRV_LOAD:
        case DRV_FREE:
        case DRV_OPEN:
        case DRV_CLOSE:
            return (LRESULT)TRUE;
        case DRV_INSTALL:
        case DRV_REMOVE:
            return (LRESULT)DRVCNF_RESTART;

        default:
            return DefDriverProc(dwDriverID, hDriver, wMessage,lParam1,lParam2);
        }                  
}

DWORD FAR PASCAL _loadds modMessage(WORD id, WORD msg, DWORD dwUser, DWORD dwParam1, DWORD dwParam2)
{
int         i;
DWORD       dResult;

    // this driver only supports one device
    if (id != 0)
        return MMSYSERR_BADDEVICEID;

    switch (msg) {

        case MODM_GETNUMDEVS:
            return 1;

        case MODM_GETDEVCAPS:
            return modGetDevCaps((LPMIDIOUTCAPS)dwParam1, LOWORD(dwParam2));

        case MODM_OPEN:
            if( hCurMap || mapLockCount )
                return MMSYSERR_ALLOCATED;
            else
                return midiReadCurrentSetup((LPMIDIOPENDESC)dwParam1, dwParam2);

        case MODM_CLOSE:
            return CloseMidiDevice();

        case MODM_CACHEPATCHES:
        case MODM_CACHEDRUMPATCHES:
            return modCachePatches(msg, HIWORD(dwParam2), (LPPATCHARRAY)dwParam1, LOWORD(dwParam2));

///////////////////////////////////////////////////////////////////////////
//
//  INTERRUPT TIME CODE
//
//  MODM_LONGDATA, MODM_DATA, and MODM_RESET are callable at interupt time!
//
///////////////////////////////////////////////////////////////////////////

        case MODM_DATA:
            modShortData((LPBYTE)&dwParam1);
            return 0;

        case MODM_LONGDATA:
            modLongData((HPBYTE)((LPMIDIHDR)dwParam1)->lpData, ((LPMIDIHDR)dwParam1)->dwBufferLength);
            ((LPMIDIHDR)dwParam1)->dwFlags |= MHDR_DONE;
            CallbackNotification(MOM_DONE, dwParam1);
            return 0;

///////////////////////////////////////////////////////////////////////////

        case MODM_PREPARE:
        case MODM_UNPREPARE:
            return MMSYSERR_NOTSUPPORTED;

        //case MODM_RESET:
        //case MODM_GETVOLUME:
        //case MODM_SETVOLUME:

        default:
            //
            //  !!!this is fucked if a map goes to multiple physical devices
            //  we return the *last* dResult, this is
            //  totally random for some messages (like MODM_GETVOLUME).

            // pass the message on un-translated to all mapped physical
            // devices.
            //
            for (dResult = 0, i = 0; i < 16 && mapdevs[i].hMidi; i++)
                dResult = midiOutMessage(mapdevs[i].hMidi, msg, dwParam1, dwParam2);

            return dResult;
    }
}

/*****************************************************************************
 * @doc EXTERNAL  MIDI
 * 
 * @api WORD | modGetDevCaps | This function returns the mappers device caps
 * 
 * @parm LPMIDIOUTCAPS | lpCaps | Specifies a far pointer to a <t MIDIOUTCAPS>
 *   structure.  This structure is filled with information about the
 *   capabilities of the device.
 * 
 * @parm WORD | wSize | Specifies the size of the <t MIDIOUTCAPS> structure.
 * 
 * @rdesc Returns zero if the function was successful.  Otherwise, it returns 
 *   an error number.  Possible error returns are:
 *   @flag MMSYSERR_BADDEVICEID | Specified device ID is out of range.
 *   @flag MMSYSERR_NODRIVER | The driver was not installed.
 *
 ****************************************************************************/
WORD FAR PASCAL modGetDevCaps(LPMIDIOUTCAPS lpCaps, WORD wSize)
{
MIDIOUTCAPS mc;
int i;

    if (wSize != 0) {

        i=LoadString(hLibInst,IDS_MIDIMAPPER,mc.szPname,sizeof(lpCaps->szPname));
        mc.wMid = MM_MICROSOFT;
        mc.wPid = MM_MIDI_MAPPER;
        mc.vDriverVersion = 0x0100;
        mc.wTechnology = MOD_MAPPER;
        mc.wVoices = 0;
        mc.wNotes = 0;
        mc.wChannelMask = wChannelMask;  // 0 if mapper not opened yet
        mc.dwSupport = MIDICAPS_CACHE;
        
        _fmemcpy((LPSTR)lpCaps, (LPSTR)&mc, min(wSize, sizeof(mc)));
    }

return 0;
}

static void PASCAL NEAR TranslatePatchArray(
        LPPATCHARRAY    lpSource,
        LPPATCHARRAY    lpDest,
        BOOL    fToMaps)
{
        int     i;

        _fmemset(lpDest, 0, sizeof(PATCHARRAY));
        for (i = 0; i < 16; i++) {
                WORD    curmask;
                int     j;

                curmask = 0x0001 << i;
                if (wPatchMask & curmask) {
                        lpPMap = (LPMIDIPATCHMAP)((LPSTR)lpCurMap + lpCurMap->chMap[i].oPMap);
                        if (fToMaps)
                                for (j = 0; j < MIDIPATCHSIZE; j++)
                                        lpDest[LOBYTE(lpPMap->wPMap[j])] |= (lpSource[j] & curmask) ? curmask : 0;
                        else
                                for (j = 0; j < MIDIPATCHSIZE; j++)
                                        lpDest[j] |= (lpSource[LOBYTE(lpPMap->wPMap[j])] & curmask) ? curmask : 0;
                } else
                        for (j = 0; j < MIDIPATCHSIZE; j++)
                                lpDest[j] |= (lpSource[j] & curmask) ? curmask : 0;
        }
}

WORD FAR PASCAL modCachePatches(WORD msg, WORD wBank, LPPATCHARRAY lpPatchArray, WORD wFlags)
{
int         i;
PATCHARRAY  patchlist;
PATCHARRAY  retpatchlist;
WORD        wResult;
    
    TranslatePatchArray(lpPatchArray, patchlist, TRUE);

    // send to drivers
    _fmemset(retpatchlist, 0, sizeof(PATCHARRAY));

    for( i = 0; ((i < 16) && (mapdevs[i].wDeviceID != -1)); i++ ) {
        PATCHARRAY  curpatchlist;
        int     j;

        for (j = 0; j < MIDIPATCHSIZE; j++ )
            curpatchlist[j] = patchlist[j] & mapdevs[i].wChannel;

        if (msg == MODM_CACHEPATCHES)
            wResult = midiOutCachePatches(mapdevs[i].hMidi,
                wBank,curpatchlist,wFlags);
        else
            wResult = midiOutCacheDrumPatches(mapdevs[i].hMidi,
                wBank,curpatchlist,wFlags);

        // combine the returned info
        for (j = 0; j < MIDIPATCHSIZE; j++ )
            retpatchlist[j] |= (curpatchlist[j] & mapdevs[i].wChannel);
    }

    TranslatePatchArray(retpatchlist, lpPatchArray, FALSE);

    return wResult;
}



///////////////////////////////////////////////////////////////////////////
//
//  INTERRUPT TIME CODE
//
//  MODM_LONGDATA, and MODM_DATA are callable at interupt time!
//
///////////////////////////////////////////////////////////////////////////

static	BOOL NEAR PASCAL modHeaderDone(
	void)
{
	if (pmidihdrMapper->dwFlags & MHDR_DONE)
		return TRUE;
	else
		return FALSE;
}

static	void NEAR PASCAL modSendLongData(
	WORD	wMessageLength,
	BOOL	fBroadcast)
{
	pmidihdrMapper->dwBufferLength = wMessageLength;
	if (fBroadcast) {
		WORD	wDevice;

		for (wDevice = 0; (wDevice < 16) && (mapdevs[wDevice].wDeviceID != -1); wDevice++) {
			pmidihdrMapper->dwFlags &= ~MHDR_DONE;
			midiOutLongMsg(mapdevs[wDevice].hMidi, pmidihdrMapper, sizeof(MIDIHDR));
			while (!modHeaderDone())
				;
		}
	} else if (fActiveChannel) {
		pmidihdrMapper->dwFlags &= ~MHDR_DONE;
		midiOutLongMsg(chnldevs[FILTERSTATUS(status)].hMidi, pmidihdrMapper, sizeof(MIDIHDR));
		while (!modHeaderDone())
			;
	}
}

static void NEAR PASCAL modTranslateEvent(
	LPBYTE	pbData,
	BYTE	bStart,
	BYTE	bLength)
{
	static BYTE	fControlVol;

	if (wChannelMask & (1 << FILTERSTATUS(status))) {
		fActiveChannel = TRUE;
		bCurrentStatus = FILTERCHANNEL(status) + (BYTE)lpCurMap->chMap[FILTERSTATUS(status)].wChannel;
		if (!bStart) {
			*(pbData++) = bCurrentStatus;
			bStart++;
			bLength--;
			if (!bLength)
				return;
		}
		if (wPatchMask & (1 << FILTERSTATUS(status))) {
			lpPMap = (LPMIDIPATCHMAP)((LPSTR)lpCurMap + lpCurMap->chMap[FILTERSTATUS(status)].oPMap);
			switch (FILTERCHANNEL(status)) {
			case STATUS_NOTEOFF:
			case STATUS_NOTEON:
			case STATUS_POLYPHONICKEY:
				if ((bStart > 1) || !lpPMap->okMaps[curpatch[FILTERSTATUS(status)]])
					break;
				lpKMap = (LPMIDIKEYMAP)((LPSTR)lpPMap + lpPMap->okMaps[curpatch[FILTERSTATUS(status)]]);
				*pbData = lpKMap->bKMap[*pbData];
				break;
			case STATUS_CONTROLCHANGE:
				if (bStart == 1) {
					if (*pbData != CONTROL_VOLUME)
						break;
					pbData++;
					bStart++;
					bLength--;
					fControlVol = TRUE;
					if (!bLength)
						return;
				}
				*pbData = (BYTE)((DWORD)*pbData * (DWORD)HIBYTE(lpPMap->wPMap[curpatch[FILTERSTATUS(status)]]) / lpPMap->bVMax);
				fControlVol = FALSE;
				break;
			case STATUS_PROGRAMCHANGE:
				curpatch[FILTERSTATUS(status)] = *pbData;
				*pbData = (BYTE)lpPMap->wPMap[*pbData];
				break;
			}
		}
	} else
		fActiveChannel = FALSE;
}

static	void NEAR PASCAL modShortData(
	LPBYTE	pbData)
{
	BOOL	fBroadcast;
	BYTE	bStart;
	BYTE	bLength;

	if (*pbData >= STATUS_TIMINGCLOCK)
		fBroadcast = TRUE;
	else {
		bCurrentLen = 0;
		if (ISSTATUS(*pbData)) {
			bCurrentStatus = *pbData;
			if (bCurrentStatus >= STATUS_SYSEX) {
				status = 0;
				fBroadcast = TRUE;
			} else {
				status = bCurrentStatus;
				bLength = MIDILENGTH(bCurrentStatus);
				fBroadcast = FALSE;
				bStart = 0;
			}
		} else if (!status)
			return;
		else {
			fBroadcast = FALSE;
			bLength = (BYTE)(MIDILENGTH(status) - 1);
			bStart = 1;
		}
	}
	if (fBroadcast) {
		WORD	wDevice;

		for (wDevice = 0; (wDevice < 16) && (mapdevs[wDevice].wDeviceID != -1); wDevice++)
			midiOutShortMsg(mapdevs[wDevice].hMidi, *(LPDWORD)pbData);
	} else {
		modTranslateEvent(pbData, bStart, bLength);
		if (fActiveChannel)
			midiOutShortMsg(chnldevs[FILTERSTATUS(status)].hMidi, *(LPDWORD)pbData);
	}
}
    
static	void NEAR PASCAL modLongData(
	HPBYTE	pbData,
	DWORD	dDataLength)
{
	static BYTE	bStart;
	WORD	wMessageLength;
	LPBYTE	pbHdrData;

	pbHdrData = pmidihdrMapper->lpData;
	wMessageLength = 0;
	for (; dDataLength;) {
		if (ISSTATUS(*pbData)) {
			if (bCurrentStatus == STATUS_SYSEX) {
				bCurrentStatus = *pbData;
				if ((bCurrentStatus == STATUS_EOX) || (bCurrentStatus == STATUS_SYSEX) || (bCurrentStatus >= STATUS_TIMINGCLOCK)) {
					*(pbHdrData++) = bCurrentStatus;
					dDataLength--;
					if (bCurrentStatus >= STATUS_TIMINGCLOCK)
						bCurrentStatus = STATUS_SYSEX;
				} else
					wMessageLength--;
			} else {
				if (bCurrentLen) {
					if (status) {
						BYTE	bMessageLength;

						bMessageLength = (BYTE)(MIDILENGTH(status) - bCurrentLen - bStart);
						modTranslateEvent(pmidihdrMapper->lpData - bMessageLength, bStart, bMessageLength);
					}
					modSendLongData(wMessageLength, !status);
					pbHdrData = pmidihdrMapper->lpData;
					wMessageLength = 0;
				}
				*pbHdrData = *(pbData++);
				dDataLength--;
				if (*pbHdrData >= STATUS_TIMINGCLOCK) {
					modSendLongData(1, TRUE);
					continue;
				}
				bCurrentStatus = *(pbHdrData++);
				if (bCurrentStatus >= STATUS_SYSEX) {
					status = 0;
					bCurrentLen = (BYTE)(SYSLENGTH(bCurrentStatus) - 1);
				} else {
					status = bCurrentStatus;
					bCurrentLen = (BYTE)(MIDILENGTH(bCurrentStatus) - 1);
					bStart = 0;
				}
			}
		} else {
			*(pbHdrData++) = *(pbData++);
			dDataLength--;
			if (bCurrentLen)
				bCurrentLen--;
			else if (status) {
				bStart = 1;
				bCurrentLen = (BYTE)(MIDILENGTH(status) - 2);
			}
				
		}
		wMessageLength++;
		if (!bCurrentLen && ((bCurrentStatus != STATUS_SYSEX) || (wMessageLength == MIDIDATABUFFER))) {
			if (status) {
				BYTE	bMessageLength;

				bMessageLength = (BYTE)(MIDILENGTH(status) - bStart);
				modTranslateEvent(pmidihdrMapper->lpData - bMessageLength, bStart, bMessageLength);
			}
			modSendLongData(wMessageLength, !status);
			pbHdrData = pmidihdrMapper->lpData;
			wMessageLength = 0;
		}
	}
	if (wMessageLength) {
		if (status) {
			BYTE	bMessageLength;

			bMessageLength = (BYTE)(MIDILENGTH(status) - bCurrentLen - bStart);
			modTranslateEvent(pmidihdrMapper->lpData - bMessageLength, bStart, bMessageLength);
			bStart += bMessageLength;
		}
		modSendLongData(wMessageLength, !status);
	}
}

/*****************************************************************************
 * @doc INTERNAL  MIDI
 *
 * @api BOOL | mapLock | This function prevents anyone from opening the
 *   mapper.
 *
 * @rdesc Returns TRUE if successful and FALSE otherwise (i.e. the mapper is
 *   already open.
 *
 * @comm This is a private function for the control panel applet to call
 *   while a setup is being edited.  There is a lock count kept - you must
 *   call mapUnlock once for each call to mapLock.
 ****************************************************************************/  
BOOL FAR PASCAL mapLock(VOID)
{
    // if someone has the mapper open, return FALSE
    if( hCurMap )
        return FALSE;

    mapLockCount++;
    return TRUE;
}

/*****************************************************************************
 * @doc INTERNAL  MIDI
 *
 * @api VOID | mapUnlock | This function unlocks the mapper if it's locked.
 *
 * @rdesc There is no return value.
 *
 * @comm This is a private function for the control panel applet to call
 *   while a setup is being edited.  There is a lock count kept but
 *   underflow will not generate an error, and lock count will remain 0.
 ****************************************************************************/  
VOID FAR PASCAL mapUnlock(VOID)
{
    if( mapLockCount )
        mapLockCount--;
    return;
}

/*****************************************************************************
 * @doc INTERNAL  MIDI
 *
 * @api DWORD | midiReadCurrentSetup | This function reads in the current setup.
 *
 * @parm DWORD | dwParam1 | The first DWORD from the <f midiOutOpen> call. 
 *
 * @parm DWORD | dwParam2 | The second DWORD from the <f midiOutOpen> call. 
 *
 * @rdesc Returns zero if the function was successful.  Otherwise, it returns
 *   an error number.
 ****************************************************************************/  
static WORD FAR PASCAL midiReadCurrentSetup(LPMIDIOPENDESC lpOpen, DWORD dwParam2)
{
int      i,j;
WORD     devid;
MMAPERR  mmaperr;
DWORD    dwSize;
WORD     wResult;
char     szCurSetup[MMAP_MAXNAME];

    // get current setup
    mmaperr = mapGetCurrentSetup(szCurSetup, MMAP_MAXNAME);
    if (mmaperr != MMAPERR_SUCCESS)
        return TranslateError(mmaperr);

    dwSize = mapGetSize(MMAP_SETUP, szCurSetup);
    if (dwSize < (DWORD)MMAPERR_MAXERROR)
        return TranslateError((WORD)dwSize);

    // allocate memory
    hCurMap = GlobalAlloc(GMEM_MOVEABLE|GMEM_SHARE, dwSize);
    if( !hCurMap )
        return MMSYSERR_NOMEM;

    hCurMap = (HGLOBAL)HIWORD(GlobalLock(hCurMap));

    mmaperr = mapRead (MMAP_SETUP, szCurSetup, lpCurMap);
    if( mmaperr != MMAPERR_SUCCESS ) {
        ReleaseResources();
        return TranslateError(mmaperr);
    }
    
    // initialize channel and patch masks
    wChannelMask = wPatchMask = 0;

    // initialize device list
    for (i = 0; i < 16; i++) {
        mapdevs[i].wDeviceID = -1;
        mapdevs[i].hMidi = NULL;
        mapdevs[i].fwFlags = 0;
    }

    // go through each source channel
    for( i = 0; i < 16; i++ ) {
        if( ((lpCurMap->chMap[i]).dwFlags) & MMAP_ACTIVE ) {

            // set channel mask
            wChannelMask |= (1 << i);

            // set patch mask
            if( ((lpCurMap->chMap[i]).dwFlags) & MMAP_PATCHMAP )
                wPatchMask |= (1 << i);

            // map device id
            devid = lpCurMap->chMap[i].wDeviceID;

            // save driver and device ids for channel messages
            chnldevs[i].wDeviceID = devid;

            // brain dead algorithm for device list
            // wChannel will have the channel mask for the device
            for( j = 0; j < 16; j++ ) {
                if( mapdevs[j].wDeviceID == devid ) {
                    mapdevs[j].wChannel |= 0x0001 << i;
                    break;     // from for loop
                }
                if( mapdevs[j].wDeviceID == -1 ) {
                    mapdevs[j].wDeviceID = devid;
                    mapdevs[j].wChannel = 0x0001 << i;  // first channel
                    break;
                }       
            }
        }
    }

    // create a long message buffer for translation of long messages.
    pmidihdrMapper = (LPMIDIHDR)GlobalAllocPtr(GMEM_MOVEABLE | GMEM_SHARE | GMEM_ZEROINIT, (LONG)(sizeof(MIDIHDR) + MIDIDATABUFFER));
    if (!pmidihdrMapper) {
        ReleaseResources();
        return MMSYSERR_NOMEM;
    }
    pmidihdrMapper->lpData = (LPSTR)(pmidihdrMapper + 1);
    pmidihdrMapper->dwBufferLength = MIDIDATABUFFER;

    // open all devices in new map
    for( i = 0; ((i < 16) && (mapdevs[i].wDeviceID != -1)); i++ ) {
        wResult = midiOutOpen(&mapdevs[i].hMidi,
                               mapdevs[i].wDeviceID,
                               0,
                               0,
                               dwParam2 & ~CALLBACK_TYPEMASK);

        if(wResult != 0 ){  // if any opens fail, return now
            ReleaseResources();
            return wResult;
        }

	if (wResult = midiOutPrepareHeader(mapdevs[i].hMidi, pmidihdrMapper, sizeof(MIDIHDR))) {
            ReleaseResources();
            return wResult;
        }
        mapdevs[i].fwFlags |= DEV_PREPARED;

        for( j = 0; j < 16; j++ ) {
            if( mapdevs[i].wDeviceID == chnldevs[j].wDeviceID )
               chnldevs[j].hMidi = mapdevs[i].hMidi;
        }
    }

    OpenCallback = lpOpen->dwCallback;
    OpenInstance = lpOpen->dwInstance;
    OpenFlags = dwParam2;
    hmidiMapper = (HMIDIOUT)lpOpen->hMidi;
    status = 0;
    bCurrentLen = 0;
    bCurrentStatus = 0;

    if (GlobalNail((HGLOBAL)HIWORD(DriverProc), STATE_CODENAILED) && GlobalNail(hCurMap, STATE_MAPNAILED) && GlobalNail((HGLOBAL)HIWORD((DWORD)(LPVOID)&hCurMap), STATE_DATANAILED)) {
        CallbackNotification(MOM_OPEN, 0);
        return MMSYSERR_NOERROR;
    }
    ReleaseResources();
    return MMSYSERR_NOMEM;
}
