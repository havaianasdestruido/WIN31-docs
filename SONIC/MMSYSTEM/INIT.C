/*
    init.c

    Level 1 kitchen sink DLL initialisation

    Copyright (c) Microsoft Corporation 1990. All rights reserved

*/

#include <windows.h>
#include <mmsysver.h>
#include "mmsystem.h"
#include "mmddk.h"
#include "mmsysi.h"
#include "drvr.h"

/****************************************************************************

    internal prototypes

****************************************************************************/

static BOOL   NEAR PASCAL WaveInit(void);
static BOOL   NEAR PASCAL MidiInit(void);
static BOOL   NEAR PASCAL AuxInit(void);
       BOOL   FAR  PASCAL StackInit(void);
static BOOL   NEAR PASCAL StackTerminate(void);
static HDRVR  NEAR PASCAL mmDrvOpen(LPSTR szAlias);

/****************************************************************************

    global data 

****************************************************************************/

HINSTANCE ghInst;                     // our module handle
MIDIDRV midioutdrv[MAXMIDIDRIVERS+1]; // midi output device driver list
MIDIDRV midiindrv[MAXMIDIDRIVERS+1];  // midi input device driver list
WAVEDRV waveoutdrv[MAXWAVEDRIVERS+1]; // wave output device driver list
WAVEDRV waveindrv[MAXWAVEDRIVERS+1];  // wave input device driver list
AUXDRV  auxdrv[MAXAUXDRIVERS+1];      // aux device driver list
UINT    wTotalMidiOutDevs;            // total midi output devices
UINT    wTotalMidiInDevs;             // total midi input devices
UINT    wTotalWaveOutDevs;            // total wave output devices
UINT    wTotalWaveInDevs;             // total wave input devices
UINT    wTotalAuxDevs;                // total auxiliary output devices
#ifdef DEBUG_RETAIL
BYTE    fIdReverse;                   // reverse wave/midi id's
#endif

PHNDL	pHandleList;

#ifdef	DEBUG_RETAIL
extern  int         DebugmciSendCommand;    // in MCI.C
#endif

#ifdef DEBUG
extern  WORD        fDebug;
#endif

/****************************************************************************

    strings

****************************************************************************/

static  SZCODE  szWodMessage[]          = "wodMessage";
static  SZCODE  szWidMessage[]          = "widMessage";

static  SZCODE  szModMessage[]          = "modMessage";
static  SZCODE  szMidMessage[]          = "midMessage";

static  SZCODE  szAuxMessage[]          = "auxMessage";

static	SZCODE	szWave[]		= "wave";
static	SZCODE	szMidi[]		= "midi";
static	SZCODE	szAux[]			= "aux";

static  SZCODE  szMidiMapper[]          = "midimapper";
static  SZCODE  szWaveMapper[]          = "wavemapper";
static  SZCODE  szAuxMapper[]           = "auxmapper";

        SZCODE  szNull[]                = "";
        SZCODE  szSystemIni[]           = "system.ini";
        SZCODE  szDrivers[]             = "Drivers";
        SZCODE  szBoot[]                = "boot";
        SZCODE  szTimerDrv[]            = "timer";
        SZCODE  szDriverProc[]          = "DriverProc";
        SZCODE  szJoystick[]            = "joystick";
        SZCODE  szJoystickDrv[]         = "joystick.drv";

#ifdef DEBUG_RETAIL
        SZCODE  szLibMain[]             = "MMSYSTEM: Win%dp %ls Version %d.%02d MMSystem Version %d.%02d.%03d\r\n";
        SZCODE  szWinDebug[]            = "(Debug)";
        SZCODE  szWinRetail[]           = "(Retail)";
#endif

        SZCODE  szMMSystem[]            = "mmsystem";
        SZCODE  szStackFrames[]         = "StackFrames";
        SZCODE  szStackSize[]           = "StackSize";

#ifdef DEBUG_RETAIL
        SZCODE  szDebugOutput[]         = "DebugOutput";
        SZCODE  szMci[]                 = "mci";
#endif
#ifdef DEBUG
        SZCODE  szDebug[]               = "Debug";
#endif

#ifdef	DEBUG_RETAIL
/*****************************************************************************  
 *
 * DebugInit()  - called from init.c!LibMain() to handle any DLL load time
 *                initialization in the DEBUG version
 *
 ****************************************************************************/

static	void NEAR PASCAL DebugInit(
	void)
{
        fDebugOutput = GetPrivateProfileInt(szMMSystem,szDebugOutput,0,szSystemIni);
        DebugmciSendCommand = GetPrivateProfileInt(szMMSystem,szMci,0,szSystemIni);

#ifdef DEBUG
        fDebug = GetPrivateProfileInt(szMMSystem,szDebug,fDebugOutput,szSystemIni);

	if (fDebug && !fDebugOutput)
		fDebug = FALSE;
#endif
}
#endif	// ifdef DEBUG_RETAIL

/****************************************************************************

    Library initialization code

    libentry took care of calling LibMain() and other things....

****************************************************************************/

int NEAR PASCAL LibMain (HINSTANCE hInstance, UINT cbHeap, LPSTR lpCmdLine)
{
#ifdef DEBUG_RETAIL
    WORD    w;
#endif

    ghInst = hInstance;

#ifdef DEBUG_RETAIL
    DebugInit();
    w = (WORD)GetVersion();
#endif

    DPRINTF((szLibMain,
        WinFlags & WF_WIN386 ? 386 : 286,
        (LPSTR)(GetSystemMetrics(SM_DEBUG) ? szWinDebug : szWinRetail),
        LOBYTE(w), HIBYTE(w),
        HIBYTE(mmsystemGetVersion()), LOBYTE(mmsystemGetVersion()), MMSYSRELEASE
        ));

#ifdef DEBUG
    DPRINTF(("MMSYSTEM: NumTasks: %d\r\n", GetNumTasks()));
    //
    // 3.0 - MMSYSTEM must be loaded by MMSOUND (ie at boot time)
    // check for this and fail to load otherwise.
    //
    // the real reason we need loaded at boot time is so we can get
    // in the enable/disable chain.
    //
    if (GetNumTasks() > 1)
    {
        DOUT("MMSYSTEM: ***!!! Not correctly installed !!!***\r\n");
////////return FALSE;   -Dont fail loading, just don't Enable()
    }
#endif

#ifdef DEBUG_RETAIL
    //
    // fIdReverse being TRUE causes mmsystem to reverse all wave/midi
    // logical device id's.
    //
    // this prevents apps/drivers assuming a driver load order.
    //
    // see wave.c!MapWaveId() and midi.c!MapId()
    //

    fIdReverse = LOBYTE(LOWORD(GetCurrentTime())) & (BYTE)0x01;

    if (fIdReverse)
        ROUT("MMSYSTEM: wave/midi driver id's will be inverted");
#endif

    //
    // do a LoadLibrary() on ourself
    //
    LoadLibrary(szMMSystem);

    return TRUE;                                       /* exit ok */
}

/****************************************************************************

    DrvFree - Handler for a DRV_FREE driver message

****************************************************************************/

void FAR PASCAL DrvFree(void)
{
    MCITerminate();     // mci.c    free heap
    WndTerminate();     // mmwnd.c  destroy window, unregister class
    StackTerminate();   // init.c   free stacks
}

/****************************************************************************

    DrvLoad - handler for a DRV_LOAD driver message

****************************************************************************/

BOOL FAR PASCAL DrvLoad(void)
{
    if (TimeInit()  &&  // time.c       init timer services
        WaveInit()  &&  // init.c       init/load wave drivers
        MidiInit())     // init.c       init/load midi drivers
    {
        //
        //  if we have any devices we need stacks
        //
        if (wTotalMidiOutDevs+
            wTotalMidiInDevs+
            wTotalWaveOutDevs+
            wTotalWaveInDevs>0)
        {
            StackInit();
        }

        if (AuxInit()   &&  // init.c       init/load aux drivers
            JoyInit()   &&  // joy.c        init joysick driver
            WndInit()   &&  // mmwnd.c      register/create notify window
            MCIInit())      // mci.c        init mci core
        {
            return TRUE;
        }
    }

    //
    // something failed, backout the changes
    //
    DrvFree();
    return FALSE;
}

#define GMEM_STACK_FLAGS        (GMEM_FIXED | GMEM_SHARE)
#define DEF_STACK_SIZE          0x600           // 1.5k
#define DEF_STACK_FRAMES        3
#define MIN_STACK_SIZE          64
#define MIN_STACK_FRAMES        1

BOOL FAR PASCAL StackInit( void )
{
    DWORD   dwStackBytes;
    WORD    wStackFrames;

    if (WinFlags & WF_ENHANCED)
        return TRUE;

    /* read stackframes and stacksize from system.ini */
    gwStackSize = GetPrivateProfileInt( szMMSystem, szStackSize,
            DEF_STACK_SIZE, szSystemIni );

    /* make sure value isn't something stupid */
    if ( gwStackSize < MIN_STACK_SIZE )
        gwStackSize = MIN_STACK_SIZE;

    wStackFrames = GetPrivateProfileInt( szMMSystem, szStackFrames,-1,
            szSystemIni );

    //
    //  we only need stacks in 286p mode, not in 386p mode.
    //
    //  if no stacks are specifed in SYSTEM.INI then go with none!
    //
    if (wStackFrames == -1) {
        wStackFrames = 0;

        if (hTimeDrv)
            wStackFrames++;

        if (wTotalMidiOutDevs + wTotalMidiInDevs > 0)
            wStackFrames++;

        if (wTotalWaveOutDevs + wTotalWaveInDevs > 0)
            wStackFrames++;

#pragma message("****we need a way to determine if a driver needs stacks?")
#pragma message("****....how about a new driver message, devcap?")

    }

    if (wStackFrames == gwStackFrames)
        return TRUE;

    StackTerminate();

    gwStackFrames = wStackFrames;

    /* make sure value isn't something stupid */
    if ( gwStackFrames < MIN_STACK_FRAMES )
        gwStackFrames = MIN_STACK_FRAMES;

    /* round to nearest number of WORDs */
    gwStackSize = (gwStackSize + 1) & ~1;

    dwStackBytes = (DWORD)gwStackSize * (DWORD)gwStackFrames;

    /* try to alloc memory */
    if ( dwStackBytes >= 0x10000 || 
        !(gwStackSelector = GlobalAlloc(GMEM_STACK_FLAGS, dwStackBytes)) )
    {
        gwStackFrames = DEF_STACK_FRAMES;
        gwStackSize = DEF_STACK_SIZE;

        /* do as little at runtime as possible.. */
        dwStackBytes = (DWORD)(DEF_STACK_FRAMES * DEF_STACK_SIZE);

        /* try allocating defaults--if this fails, we are HOSED! */
        gwStackSelector = GlobalAlloc( GMEM_STACK_FLAGS, dwStackBytes );
    }

    /* set to first available stack */
    gwStackUse = (WORD)dwStackBytes;

#ifdef DEBUG
    {
    static SZCODE szFormat[] = "MMSTACKS: Stacks[%04X:%04X] = %d, %d\r\n";

    DPRINTF((szFormat,
        gwStackSelector,
        gwStackUse,
        gwStackFrames,
        gwStackSize ));
    }
#endif

    /* did we get memory for stacks?? */
    if ( !gwStackSelector )
    {
        /* no stacks available... as if we have a chance of survival! */
        gwStackUse = 0;
#ifdef DEBUG
        DOUT("MMSTACKS: VERY VERY VERY BAD!!! NO STACKS!!!\r\n");
        DebugBreak();
#endif
        return ( FALSE );
    }

    /* looks good... */
    return ( TRUE );
} /* StackInit() */


static BOOL NEAR PASCAL StackTerminate( void )
{
    if ( gwStackSelector )
    {
        DOUT("MMSTACKS: Freeing stacks\r\n");

        gwStackSelector = GlobalFree( gwStackSelector );

        if ( gwStackSelector )
            DOUT("MMSTACKS: GlobalFree failed!\r\n");
    }

    /* return the outcome... non-zero is bad */
    return ( (BOOL)gwStackSelector );
} /* StackTerminate() */

/*****************************************************************************  
 * @doc EXTERNAL MMSYSTEM
 *
 * @api WORD | mmsystemGetVersion | This function returns the current
 * version number of the Multimedia extensions system software.
 *
 * @rdesc The return value specifies the major and minor version numbers of
 * the Multimedia extensions.  The high-order byte specifies the major
 * version number.  The low-order byte specifies the minor version number.
 *
 ****************************************************************************/
WORD WINAPI mmsystemGetVersion(void)
{
    return(MMSYSTEM_VERSION);
}        

#define MAXDRIVERORDINAL 9

/*****************************************************************************  
 * @doc INTERNAL  WAVE
 *
 * @api BOOL | WaveInit | This function initialises the wave services.
 *
 * @rdesc Returns TRUE if the services of all loaded wave drivers are
 *      correctly initialised, FALSE if an error occurs.
 *
 * @comm the wave devices are loaded in the following order
 *
 *      wave
 *      wave1
 *      wave2
 *      wave3
 *
 ****************************************************************************/
static BOOL NEAR PASCAL WaveInit(void)
{
    char szKey[sizeof(szWave) + 1];
    int i;
    HDRVR h;

    // Find the real WAVE drivers

    lstrcpy(szKey, szWave);
    szKey[sizeof(szKey) - 1] = (char)0;
    for (i=0; i<=MAXDRIVERORDINAL; i++)
    {
        if (h = mmDrvOpen(szKey))
        {
            mmDrvInstall(h, NULL, MMDRVI_WAVEOUT|MMDRVI_HDRV);

            h = mmDrvOpen(szKey);
            mmDrvInstall(h, NULL, MMDRVI_WAVEIN |MMDRVI_HDRV);
        }

        szKey[sizeof(szWave) - 1] = (char)('1' + i);  // advance driver ordinal
    }

    /* The wave mapper.
     *   
     * MMSYSTEM allows the user to install a special wave driver which is
     * not visible to the application as a physical device (it is not
     * included in the number returned from getnumdevs).
     *
     * An application opens the wave mapper when it does not care which
     * physical device is used to input or output waveform data. Thus
     * it is the wave mapper's task to select a physical device that can
     * render the application-specified waveform format or to convert the
     * data into a format that is renderable by an available physical
     * device.
     */
    
    if (wTotalWaveInDevs + wTotalWaveOutDevs > 0)
    {
        if (h = mmDrvOpen(szWaveMapper))
        {
            mmDrvInstall(h, NULL, MMDRVI_MAPPER|MMDRVI_WAVEOUT|MMDRVI_HDRV);

            h = mmDrvOpen(szWaveMapper);
            mmDrvInstall(h, NULL, MMDRVI_MAPPER|MMDRVI_WAVEIN |MMDRVI_HDRV);
        }
    }

    return TRUE;
}

/*****************************************************************************
 * @doc INTERNAL  MIDI
 *
 * @api BOOL | MidiInit | This function initialises the midi services.
 *
 * @rdesc The return value is TRUE if the services are initialised, FALSE if
 *      an error occurs
 *
 * @comm the midi devices are loaded from SYSTEM.INI in the following order
 *
 *      midi
 *      midi1
 *      midi2
 *      midi3
 *
****************************************************************************/  
static BOOL NEAR PASCAL MidiInit(void)
{
    char  szKey[sizeof(szMidi) + 1];
    int   i;
    HDRVR h;
    
    // Find the real MIDI drivers

    lstrcpy(szKey, szMidi);
    szKey[sizeof(szKey) - 1] = (char)0;
    for (i=0; i<=MAXDRIVERORDINAL; i++)
    {
        if (h = mmDrvOpen(szKey))
        {
            mmDrvInstall(h, NULL, MMDRVI_MIDIOUT|MMDRVI_HDRV);

            h = mmDrvOpen(szKey);
            mmDrvInstall(h, NULL, MMDRVI_MIDIIN |MMDRVI_HDRV);
        }

        szKey[sizeof(szMidi) - 1] = (char)('1' + i);  // advance driver ordinal
    }

    /* The midi mapper.
     *   
     * MMSYSTEM allows the user to install a special midi driver which is
     * not visible to the application as a physical device (it is not
     * included in the number returned from getnumdevs).
     *
     * An application opens the midi mapper when it does not care which
     * physical device is used to input or output midi data. It
     * is the midi mapper's task to modify the midi data so that it is
     * suitable for playback on the connected synthesizer hardware.
     */

    if (wTotalMidiInDevs + wTotalMidiOutDevs > 0)
    {
        if (h = mmDrvOpen(szMidiMapper))
        {
            mmDrvInstall(h, NULL, MMDRVI_MAPPER|MMDRVI_MIDIOUT|MMDRVI_HDRV);

            h = mmDrvOpen(szMidiMapper);
            mmDrvInstall(h, NULL, MMDRVI_MAPPER|MMDRVI_MIDIIN |MMDRVI_HDRV);
        }
    }

    return TRUE;
}
 
/*****************************************************************************
 * @doc INTERNAL  AUX
 *
 * @api BOOL | AuxInit | This function initialises the auxiliary output
 *	services.
 *
 * @rdesc The return value is TRUE if the services are initialised, FALSE if
 *      an error occurs
 *
 * @comm SYSTEM.INI is searched for auxn.drv=.... where n can be from 1 to 4.
 *      Each driver is loaded and the number of devices it supports is read
 *      from it.
 *
 *      AUX devices are loaded from SYSTEM.INI in the following order
 *
 *      aux
 *      aux1
 *      aux2
 *      aux3
 *
 ****************************************************************************/  
static BOOL NEAR PASCAL AuxInit(void)
{
    char  szKey[sizeof(szAux) + 1];
    int   i;
    HDRVR h;

    // Find the real Aux drivers

    lstrcpy(szKey, szAux);
    szKey[sizeof(szKey) - 1] = (char)0;
    for (i=0; i<=MAXDRIVERORDINAL; i++)
    {
        if (h = mmDrvOpen(szKey))
        {
            mmDrvInstall(h, NULL, MMDRVI_AUX|MMDRVI_HDRV);
        }

        szKey[sizeof(szAux) - 1] = (char)('1' + i);   // advance driver ordinal
    }

    /* The aux mapper.
     *   
     * MMSYSTEM allows the user to install a special aux driver which is
     * not visible to the application as a physical device (it is not
     * included in the number returned from getnumdevs).
     *
     * I'm not sure why anyone would do this but I'll provide the
     * capability for symetry.
     *
     */
 
    if (wTotalAuxDevs > 0)
    {
        if (h = mmDrvOpen(szAuxMapper))
        {
            mmDrvInstall(h, NULL, MMDRVI_MAPPER|MMDRVI_AUX|MMDRVI_HDRV);
        }
    }

    return TRUE;
}

/*****************************************************************************
 *
 * @doc   INTERNAL  
 *
 * @api   BOOL | DrvTerminate | This function cleans up the installable
 *        driver interface.
 *
 ****************************************************************************/  

static void NEAR PASCAL DrvTerminate(void)
{
// don't know about system exit dll order - so do nothing.
}

/*****************************************************************************
 *
 * @doc   INTERNAL  
 *
 * @api   HDRVR | mmDrvOpen | This function load's an installable driver, but
 *                 first checks weather it exists in the [Drivers] section.
 *
 * @parm LPSTR | szAlias | driver alias to load
 *
 * @rdesc The return value is return value from OpenDriver or NULL if the alias
 *        was not found in the [Drivers] section.
 *
 ****************************************************************************/  

static HDRVR NEAR PASCAL mmDrvOpen(LPSTR szAlias)
{
    char buf[3];

    if (GetPrivateProfileString(szDrivers,szAlias,szNull,buf,sizeof(buf),szSystemIni))
        return OpenDriver(szAlias, NULL, 0L);
    else
        return NULL;
}

/*****************************************************************************  
 * @doc INTERNAL
 *
 * @api BOOL | mmDrvInstall | This function installs/removes a WAVE/MIDI driver
 *
 * @parm HANDLE | hDriver | Module handle or driver handle containing driver
 *
 * @parm DRIVERMSGPROC | drvMessage | driver message procedure, if NULL
 *      the standard name will be used (looked for with GetProcAddress)
 *
 * @parm UINT | wFlags | flags
 *
 *      @flag MMDRVI_TYPE      | driver type mask
 *      @flag MMDRVI_WAVEIN    | install driver as a wave input  driver
 *      @flag MMDRVI_WAVEOUT   | install driver as a wave ouput  driver
 *      @flag MMDRVI_MIDIIN    | install driver as a midi input  driver
 *      @flag MMDRVI_MIDIOUT   | install driver as a midi output driver
 *      @flag MMDRVI_AUX       | install driver as a aux driver
 *
 *      @flag MMDRVI_MAPPER    | install this driver as the mapper
 *      @flag MMDRVI_HDRV      | hDriver is a installable driver
 *      @flag MMDRVI_REMOVE    | remove the driver
 *
 *  @rdesc  returns NULL if unable to install driver
 *
 ****************************************************************************/

BOOL WINAPI mmDrvInstall(HANDLE hDriver, DRIVERMSGPROC drvMessage, UINT wFlags)
{
    int    i;
    DWORD  dw;
    PMMDRV pdrv;
    HINSTANCE hModule;
    int    max_drivers;
    UINT   msg_num_devs;
    UINT   *pTotalDevs;
    SZCODE *szMessage;

    if (hDriver && (wFlags & MMDRVI_HDRV))
    {
        hModule = GetDriverModuleHandle((HDRVR)hDriver);
    }
    else
    {
        hModule = (HINSTANCE)hDriver;
        hDriver = NULL;
    }

    switch (wFlags & MMDRVI_TYPE)
    {
        case MMDRVI_WAVEOUT:
            pdrv         = (PMMDRV)waveoutdrv;
            max_drivers  = MAXWAVEDRIVERS;
            msg_num_devs = WODM_GETNUMDEVS;
            pTotalDevs   = &wTotalWaveOutDevs;
            szMessage    = szWodMessage;
            break;

        case MMDRVI_WAVEIN:
            pdrv         = (PMMDRV)waveindrv;
            max_drivers  = MAXWAVEDRIVERS;
            msg_num_devs = WIDM_GETNUMDEVS;
            pTotalDevs   = &wTotalWaveInDevs;
            szMessage    = szWidMessage;
            break;

        case MMDRVI_MIDIOUT:
            pdrv         = (PMMDRV)midioutdrv;
            max_drivers  = MAXMIDIDRIVERS;
            msg_num_devs = MODM_GETNUMDEVS;
            pTotalDevs   = &wTotalMidiOutDevs;
            szMessage    = szModMessage;
            break;

        case MMDRVI_MIDIIN:
            pdrv         = (PMMDRV)midiindrv;
            max_drivers  = MAXMIDIDRIVERS;
            msg_num_devs = MIDM_GETNUMDEVS;
            pTotalDevs   = &wTotalMidiInDevs;
            szMessage    = szMidMessage;
            break;

        case MMDRVI_AUX:
            pdrv         = (PMMDRV)auxdrv;
            max_drivers  = MAXAUXDRIVERS;
            msg_num_devs = AUXDM_GETNUMDEVS;
            pTotalDevs   = &wTotalAuxDevs;
            szMessage    = szAuxMessage;
            break;

        default:
            goto error_exit;
    }

    if (drvMessage == NULL && hModule != NULL)
        drvMessage = (DRIVERMSGPROC)GetProcAddress(hModule, szMessage);

    if (drvMessage == NULL)
        goto error_exit;

    //
    // either install or remove the speicfed driver
    //
    if (wFlags & MMDRVI_REMOVE)
    {
        //
        // try to find the driver, search to max_drivers+1 so we find the
        // mapper too.
        //
        for (i=0; i<max_drivers+1 && pdrv[i].drvMessage != drvMessage; i++)
            ;

        //
        // we did not find it!
        //
        if (i==max_drivers+1)
            goto error_exit;            // not found

        //
        // we need to check if any outstanding handles are open on
        // this device, if there are we cant unload it!
        //
        if (pdrv[i].bUsage > 0)
            goto error_exit;           // in use

        //
        // dont decrement number of dev's for the mapper
        //
        if (i != max_drivers)
            *pTotalDevs -= pdrv[i].bNumDevs;

        //
        // unload the driver if we loaded it in the first place
        //
        if (pdrv[i].hDriver)
            CloseDriver(pdrv[i].hDriver, 0, 0);

        pdrv[i].drvMessage  = NULL;
        pdrv[i].hDriver     = NULL;
        pdrv[i].bNumDevs    = 0;
        pdrv[i].bUsage      = 0;

        return TRUE;
    }
    else
    {
        //
        // try to find the driver already installed
        //
        for (i=0; i<max_drivers+1 && pdrv[i].drvMessage != drvMessage; i++)
            ;

        if (i!=max_drivers+1)     // we found it, dont re-install it!
            goto error_exit;

        //
        // Find a slot the the device, if we are installing a 'MAPPER' place
        // it in the last slot.
        //
        if (wFlags & MMDRVI_MAPPER)
        {
            i = max_drivers;

            //
            // don't allow more than one mapper
            //
            if (pdrv[i].drvMessage)
                goto error_exit;
        }
        else
        {
            for (i=0; i<max_drivers && pdrv[i].drvMessage != NULL; i++)
                ;

            if (i==max_drivers)
                goto error_exit;
        }

        //
        // send the init message, if the driver returns a error, should we
        // unload them???
        //
        dw = drvMessage(0,DRVM_INIT,0L,0L,0L);
        
        //
        // call driver to get num-devices it supports
        //
        dw = drvMessage(0,msg_num_devs,0L,0L,0L);

        //
        //  the device returned a error, or has no devices
        //
//      if (HIWORD(dw) != 0 || LOWORD(dw) == 0)
        if (HIWORD(dw) != 0)
            goto error_exit;

        pdrv[i].hDriver     = hDriver;
        pdrv[i].bNumDevs    = (BYTE)LOWORD(dw);
        pdrv[i].bUsage      = 0;
        pdrv[i].drvMessage  = drvMessage;

        //
        // dont increment number of dev's for the mapper
        //
        if (i != max_drivers)
            *pTotalDevs += pdrv[i].bNumDevs;

        return (BOOL)(i+1);       // return a non-zero value
    }

error_exit:
    if (hDriver && !(wFlags & MMDRVI_REMOVE))
        CloseDriver(hDriver, 0, 0);

    return FALSE;
}
