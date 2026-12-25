/****************************************************************************
 *
 *   midiout.c
 *
 *   Copyright (c) 1991 Microsoft Corporation.  All Rights Reserved.
 *
 ***************************************************************************/

#include <windows.h>
#include <mmsystem.h>
#include "mpu401.h"

/****************************************************************************
 * @doc INTERNAL
 *
 * @api void | modGetDevCaps | Get the capabilities of the port.
 *
 * @parm LPBYTE | lpCaps | Far pointer to a MIDIOUTCAPS structure.
 *
 * @parm WORD | wSize | Size of the MIDIOUTCAPS structure.
 *
 * @rdesc There is no return value.
 ***************************************************************************/
void FAR PASCAL modGetDevCaps(LPBYTE lpCaps, WORD wSize)
{
    MIDIOUTCAPS mc;
    LPBYTE      mp;
    WORD        w;

    mc.wMid = MM_MICROSOFT;
    mc.wPid = MM_MPU401_MIDIOUT;
    mc.vDriverVersion = DRIVER_VERSION;
    mc.wTechnology = MOD_MIDIPORT;
    mc.wVoices = 0;                     // not used for ports
    mc.wNotes = 0;                      // not used for ports
    mc.wChannelMask = 0xFFFF;           // all channels
    mc.dwSupport = 0L;
    LoadString(ghModule, IDS_MPU401MIDIOUT, mc.szPname, MAXPNAMELEN);

    w = min(wSize, sizeof(MIDIOUTCAPS));
    mp = (LPBYTE)&mc;
    while (w--) *lpCaps++ = *mp++;
}
