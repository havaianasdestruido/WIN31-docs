//
// WAVES.C
//
//  Authors:
//      David Norris
//      Todd Laney
//
//  This code allows waveforms to be played over the PC speaker using an
//  error propagation algorithm commonly used in video imaging.
//
//

#include <windows.h>
#include <mmsystem.h>
#include "speaker.h"
#include "riff.h"

#define TEST_BUF_RATE   (11025)
#define TEST_BUF_SIZE   (11025)
#define TEST_BUF_TIME   (WORD)((DWORD)TEST_BUF_SIZE*1000/TEST_BUF_RATE)

#define HYSTERESIS          127             // error propagation hysteresis
#define delay               _asm jmp short $+2 \
                            _asm jmp short $+2 \
                            _asm jmp short $+2

#define IsEnhancedMode()    ((GetWinFlags() & WF_ENHANCED) != 0)

//
// STRINGS
//

SZCODE szSystemIni[]  = "system.ini";
SZCODE szSpeakerDrv[] = "speaker.drv";
SZCODE szNumFormat[]  = "%d";
SZCODE szCpuSpeed[]   = "CPU Speed";
SZCODE szVolume[]     = "Volume";
SZCODE szVersion[]    = "Version";
SZCODE szEnhanced[]   = "Enhanced";
SZCODE szMaxseconds[] = "Max seconds";
SZCODE szLeaveInterruptsEnabled[] = "Leave interrupts enabled";

#ifdef DEBUG
    void FAR cdecl dprintf(LPSTR szFormat, ...)
    {
        char ach[128];

        wvsprintf (ach,szFormat,(LPSTR)(&szFormat+1));
        OutputDebugStr(ach);
    }

    #define DPRINTF(x)  dprintf x
    #define INT3()      _asm int 3
#else
    #define DPRINTF(x)
    #define INT3()
#endif

//
//  segmentation
//
//  all functions will be in the INIT segemnt except the following.
//
static void  FAR  PASCAL play_wave(LPBYTE lpWave, DWORD dwSize, unsigned speed);
DWORD FAR  PASCAL PlayWave(unsigned char huge *lpWave, DWORD dwSize, unsigned uFreq);
void  NEAR PASCAL FixClock(void);
WORD  NEAR PASCAL uMulDiv(WORD,WORD,WORD);

#pragma alloc_text(_TEXT, play_wave)
#pragma alloc_text(_TEXT, FixClock)
#pragma alloc_text(_TEXT, PlayWave)
#pragma alloc_text(_TEXT, uMulDiv)

//
// SYSTEM.INI variables
//

int multiplier = DEFAULT_MULTIPLIER;        // adjusts playback volume
unsigned base_cpu_speed;                    // # cycles spent in error propagation
int fWininiDirty = FALSE;                   // TRUE if win.ini variables are dirty
unsigned max_seconds = DEFAULT_MAX_SECONDS; // maximum # seconds to play
int leave_interrupts_enabled = FALSE;

HANDLE ghInstance = NULL;

BYTE sine[] = {0x80, 0xb0, 0xda, 0xf6, 0xff, 0xf6, 0xda, 0xb0,
               0x80, 0x50, 0x26, 0x0a, 0x00, 0x0a, 0x26, 0x50};

//
// the volume table is a simple table of volume adjustments based on the
// multiplier.  We do all of these calculations beforehand so we can
// just xlatb to them in the waveform playback routine.
//

int volume_table[256+1];

void FAR PASCAL
init_volume_table(int multiplier)
{
    int i,v;

    for (i = 0; i <= 256; i++) {
        v = MulDiv(i-0x80,multiplier,100);
        volume_table[i] = min(max(v,-127),+127);
    }
}

//
// MulDiv(a,b,c)  - unsigned version of MulDiv
//
// returns (WORD)(((DWORD)a * (DWORD)b) / (DWORD)c)
//
//
WORD NEAR PASCAL uMulDiv(WORD a,WORD b,WORD c)
{
    _asm {
        mov     ax,a
        mov     bx,b
        mov     cx,c

        mul     bx      ; DX:AX = (a * b)
        div     cx      ; AX = (a * b) / c
    }
}

//
// read the RTC (real time clock) and re-set DOS current time.
// wave playback screws up the system clock.
//
void NEAR PASCAL
FixClock()
{ _asm {
    mov     ah,02h          ; get the RTC time
    int     1Ah

    ;   the real time clock is returned as follows. all times in *BCD*
    ;
    ;   CH - hours   in BCD!
    ;   CL - minutes in BCD!
    ;   DH - seconds in BCD!

    mov     al,dh
    call    bcdtobin
    mov     dh,al

    mov     al,cl
    call    bcdtobin
    mov     cl,al

    mov     al,ch
    call    bcdtobin
    mov     ch,al

    xor     dl,dl

    mov     ah,2Dh          // DOS set time function
    int     21h
    jmp     exit

bcdtobin:
    mov     ah,al
    and     ax,0F00Fh
    shr     ah,1
    add     al,ah
    shr     ah,1
    shr     ah,1
    add     al,ah
    xor     ah,ah
    ret

exit:
}}

// PLAY_WAVE
// wave = segment of waveform to play
// speed = cpu-dependent spin count
//
// in this routine,
//
// al = [speaker_data]
// ah = free
// bx = wavetable value, pointer to volume xlat table, speaker on downcount
// cx = running spin count
// dx = free
// bp = stack frame
// ds = DGROUP
// es = wavetable segment
// si = wavetable pointer
// di = error

extern WORD PASCAL __AHINCR;

static void FAR PASCAL
play_wave(LPBYTE lpWave, DWORD dwSize, unsigned speed)
{
    dwSize--;

    if (speed < 1 || speed > MAXSPEED*4) {
        INT3();
        return;
    }

_asm
{
; get parameters

    les     si,lpWave           ; es:si -> waveform to play

; save PPI port contents, turn speaker off and setup data

    in      al,61H              ; get contents of port
    and     al,0fch             ; turn speaker off
    out     61h,al

; initialize error propagation

    xor     di,di
    xor     dx,dx

; now play the waveform

playloop:
    mov     bl,byte ptr es:[si] ; get a waveform byte
    inc     si                  ; bump wave pointer offset

not_done:
    xor     bh,bh
    shl     bx,1
    mov     bx,volume_table[bx] ; bx = waveform byte * volume

error_propagate:
    mov     cx,speed

; here's where we do the error propagation

error_propagate_loop:
    add     di,bx               ; error propagation + wave byte
    jge     speaker_on

speaker_off:
    and     al,0fch             ; if we've reached hysteresis, turn speaker off
    sub     di,-127             ; new error = adjusted value - speaker value
    out     61h,al              ; turn on or off speaker
    loop    error_propagate_loop
    jmp     short error_propagate_done

speaker_on:
    or      al,02h
    sub     di,127              ; new error = adjusted value - speaker value
    out     61h,al              ; turn on or off speaker
    loop    error_propagate_loop

; are we done?

error_propagate_done:
    sub     word ptr dwSize[0], 1
    sbb     word ptr dwSize[2], 0
    jc      done

; bump the segment if required

    or      si,si
    jnz     playloop
    mov     si,es
    add     si,offset __AHINCR
    mov     es,si
    xor     si,si

    jmp     short playloop    ; fetch next waveform byte and continue

; turn speaker back off, reprogram speaker timer to normal

done:
    in      al,61H      ; get contents of port
    and     al,0fch     ; turn off speaker bits
    out     61h,al      ; turn speaker off
}
}


//
// if the system.ini file doesn't have a cpu speed value to use, we have
// to come up with one on our own.  This routine tries to compute the
// cpu speed value by creating a waveform, playing it, and seeing how
// much time elapsed.  it's only run once.
//

unsigned NEAR PASCAL
get_cpu_speed()
{
    HANDLE hWave;
    unsigned char huge *hp;
    unsigned int mask8259;
    int test_speed = 10;
    int cumulative_speed = 0;
    DWORD clock;
    int i;
    HCURSOR hOldCursor;

    hOldCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));

    // create a null waveform

    hWave = GlobalAlloc(GMEM_MOVEABLE, TEST_BUF_SIZE);

    //
    // build a sample wave to use for timing play_wave(), a simple
    // sine wave is created.
    //
    hp = (unsigned char huge *) GlobalLock(hWave);
    for (i = 0; i < TEST_BUF_SIZE; i++)
        hp[i] = sine[i % 16] / 2;

    //  ***DANGER WARNING HELP***
    //
    //      SmartDrv (aka Bambi) will flush any dirty data in it's cache
    //      to the disk on a timer interupt (ie IRQ0) if it attempts to
    //      do this while we have all other IRQ's masked (ie the hard disk
    //      IRQ...) Bambi we will hang in the timer interupt waiting for
    //      the disk IO to complete.  So before doing anything make sure
    //      the disk cache is clean.
    //
    _asm {
        mov     ax,4A10h        ; tell Bambi to flush the cache
        mov     bx,0001h
        int     2fh

        mov     ah,0Dh          ; tell other people to commit...
        int     21h
    }

    //
    //  we want to time play_wave()  we need to be fairly accurate
    //  so we will disable all interupts while timing it, but wait we
    //  need IRQ0 so the timer will keep time.
    //
    //  mask ALL interupts except IRQ 0 (the timer) while attempting to
    //  time play_wave
    //
    //  we leave IRQ0 active so the system time is correct.
    //

    if (!leave_interrupts_enabled) {
        _asm {
            cli

            in      al,021h
            delay
            mov     ah,al
            in      al,0a1h
            delay
            mov     [mask8259],ax

            mov     al,0feh
            out     021h,al
            delay

            mov     al,0ffh
            out     0a1h,al
            delay

            sti
        }
    }

    // play the wave and see how much time elapses

    for (i = 0; i < 2; i++) {
        DPRINTF(("get_cpu_speed() test_speed = %d", test_speed));
        clock = timeGetTime();
        play_wave(hp, TEST_BUF_SIZE, test_speed);
        clock = timeGetTime() - clock;
        DPRINTF((", time = %ldms", clock));
        test_speed = MulDiv(test_speed,TEST_BUF_TIME,(int)clock);
        DPRINTF((", new_speed = %d\r\n", test_speed));

        if (test_speed < MINSPEED || test_speed > MAXSPEED) {
            DPRINTF(("get_cpu_speed death %d\r\n", test_speed));
            INT3();
        }

        test_speed = min(MAXSPEED, max(MINSPEED, test_speed));
    }

    for (i = 0; i < 2; i++) {
        DPRINTF(("get_cpu_speed() test_speed = %d", test_speed));
        clock = timeGetTime();
        play_wave(hp, TEST_BUF_SIZE, test_speed);
        clock = timeGetTime() - clock;
        DPRINTF((", time = %ldms", clock));
        test_speed = MulDiv(test_speed,TEST_BUF_TIME,(int)clock);
        DPRINTF((", new_speed = %d\r\n", test_speed));

        if (test_speed < MINSPEED || test_speed > MAXSPEED) {
            DPRINTF(("get_cpu_speed death %d\r\n", test_speed));
            INT3();
        }

        test_speed = min(MAXSPEED, max(MINSPEED, test_speed));
        cumulative_speed += test_speed;
    }

    //
    // restore interrupt mask(s)
    //
    if (!leave_interrupts_enabled) {
        _asm {
            cli
            mov     ax,[mask8259]
            out     0a1h,al
            delay
            mov     al,ah
            out     021h,al
            delay
            sti
        }
    }

    GlobalUnlock(hWave);
    GlobalFree(hWave);

    SetCursor(hOldCursor);

    cumulative_speed /= 2;
    cumulative_speed = min(MAXSPEED, max(MINSPEED, cumulative_speed));

    return (cumulative_speed);
}

//
// flush variables to system.ini file
//

void NEAR PASCAL
write_system_ini(void)
{
    char s[10];

    wsprintf(s, szNumFormat, base_cpu_speed);
    WritePrivateProfileString(szSpeakerDrv, szCpuSpeed, s, szSystemIni);

    wsprintf(s, szNumFormat, multiplier);
    WritePrivateProfileString(szSpeakerDrv, szVolume, s, szSystemIni);

    wsprintf(s, szNumFormat, VERSION);
    WritePrivateProfileString(szSpeakerDrv, szVersion, s, szSystemIni);

    wsprintf(s, szNumFormat, IsEnhancedMode());
    WritePrivateProfileString(szSpeakerDrv, szEnhanced, s, szSystemIni);

    wsprintf(s, szNumFormat, max_seconds);
    WritePrivateProfileString(szSpeakerDrv, szMaxseconds, s, szSystemIni);

    wsprintf(s, szNumFormat, leave_interrupts_enabled);
    WritePrivateProfileString(szSpeakerDrv, szLeaveInterruptsEnabled, s, szSystemIni);

    fWininiDirty = FALSE;
}

//
// windows exit procedure.
//

BOOL FAR PASCAL _loadds
WEP(BOOL fSystemExit)
{
    if (fWininiDirty)
        write_system_ini();

    return TRUE;
}

//
// initialize; get win.ini variables
//

BOOL FAR PASCAL
wave_init()
{
    unsigned version;
    BOOL     fEnhanced;

    multiplier = GetPrivateProfileInt(szSpeakerDrv, szVolume, 0, szSystemIni);
    if (multiplier == 0) {
        multiplier = DEFAULT_MULTIPLIER;
        fWininiDirty = TRUE;
    }

    multiplier = min(MAXVOLUME, max(MINVOLUME, multiplier));

    init_volume_table(multiplier);

    max_seconds = GetPrivateProfileInt(szSpeakerDrv, szMaxseconds, 0, szSystemIni);
    if (max_seconds == 0) {
        max_seconds = DEFAULT_MAX_SECONDS;
        fWininiDirty = TRUE;
    }

    leave_interrupts_enabled = GetPrivateProfileInt(szSpeakerDrv, szLeaveInterruptsEnabled, 2, szSystemIni);
    if (leave_interrupts_enabled == 2) {
        leave_interrupts_enabled = FALSE;
        fWininiDirty = TRUE;
    }

    fEnhanced = GetPrivateProfileInt(szSpeakerDrv, szEnhanced, 0, szSystemIni);
    version = GetPrivateProfileInt(szSpeakerDrv, szVersion, 0, szSystemIni);

    if (version != VERSION || fEnhanced != IsEnhancedMode()) {

        // if version doesn't match, or we are run in another mode of
        // windows (ie win/2 or win/3) ignore all win.ini variables
        // and reset to defaults

        fWininiDirty = TRUE;
        base_cpu_speed = get_cpu_speed();

    } else {

        // version matches, these values should be there (but check
        // just in case they're not!)

        base_cpu_speed = GetPrivateProfileInt(szSpeakerDrv, szCpuSpeed, 0, szSystemIni);
        if (base_cpu_speed == 0) {
            base_cpu_speed = get_cpu_speed();
            fWininiDirty = TRUE;
        }

        base_cpu_speed = min(MAXSPEED, max(MINSPEED, base_cpu_speed));
    }

    if (fWininiDirty)
        write_system_ini();

    return TRUE;
}



/****************************************************************************
 * @doc INTERNAL
 *
 * @api int | LibMain | Library initialization code.
 *
 * @parm HANDLE | hInstance | Our instance handle.
 *
 * @parm WORD | wHeapSize | The heap size from the .def file.
 *
 * @parm LPSTR | lpCmdLine | The command line.
 *
 * @rdesc Returns 1 if the initialization was successful and 0 otherwise.
 ***************************************************************************/

//
// initialize; get win.ini variables
//

int NEAR PASCAL
LibMain (HANDLE hInstance, WORD cbHeapSize, LPSTR lpszCmdLine)
{
    ghInstance = hInstance;

    return 1;
}

/////////////////////////////
// WAVES.DLL API functions //
/////////////////////////////

//
// PlayWave
//
DWORD FAR PASCAL
PlayWave(unsigned char huge *lpWave, DWORD dwSize, unsigned uFreq)
{
    unsigned cpu_speed;
    DWORD start_clock;
    DWORD dwSubSize;

    if (lpWave == NULL || dwSize == 0 || uFreq == 0)
        return 0L;

    if (base_cpu_speed == 0)
        wave_init();

    dwSize = min(dwSize, (DWORD) max_seconds * uFreq);

    cpu_speed = uMulDiv(base_cpu_speed, TEST_BUF_RATE, uFreq);

    if (!leave_interrupts_enabled) {
        _asm cli
    }

    play_wave(lpWave, dwSize, cpu_speed);

    if (!leave_interrupts_enabled) {
        _asm sti
        FixClock();
    }

    return dwSize;
}

//
// SetMultiplier
//
void FAR PASCAL
SetMultiplier(unsigned uMultiplier)
{
    if (multiplier != uMultiplier) {
        init_volume_table(multiplier = uMultiplier);
        fWininiDirty = TRUE;
    }
}

//
// GetMultiplier
//

unsigned FAR PASCAL
GetMultiplier(void)
{
    return multiplier;
}

//
// SetCPUSpeed
//

void FAR PASCAL
SetCPUSpeed(unsigned uSpeed)
{
    if (base_cpu_speed != uSpeed) {
        base_cpu_speed = uSpeed;
        fWininiDirty = TRUE;
    }
}

//
// GetCPUSpeed
//

unsigned FAR PASCAL
GetCPUSpeed(void)
{
    return base_cpu_speed;
}

void FAR PASCAL
set_max_seconds(WORD wMaxSeconds)
{
    if (max_seconds != wMaxSeconds) {
        max_seconds = wMaxSeconds;
        fWininiDirty = TRUE;
    }
}

//
// PlayWaveFile
//

void FAR PASCAL
PlayWaveFile(HANDLE hRiffWave)
{
    LPRIFFWAVE lpRiffWave;

    if (!hRiffWave)
        return;

    lpRiffWave = (LPRIFFWAVE)GlobalLock(hRiffWave);

    if (lpRiffWave->wBitsPerSample == 8 && lpRiffWave->nChannels == 1)
        PlayWave(lpRiffWave->abData, lpRiffWave->dwSizeData, (unsigned)lpRiffWave->nSamplesPerSec);

    GlobalUnlock(hRiffWave);
}

//
// PlayWaveResource
//

void FAR PASCAL
PlayWaveResource(HANDLE hWaveResource)
{
    LPRIFFWAVE lpRiffWave;

    if (!hWaveResource)
        return;

    if (lpRiffWave = (LPRIFFWAVE)LockResource(hWaveResource)) {
        PlayWaveFile(HIWORD(lpRiffWave));
        UnlockResource(hWaveResource);
    }
}

//
// LoadWaveFile
//

HANDLE FAR PASCAL
LoadWaveFile(LPSTR lpFileName)
{
    int fhWave;
    unsigned char huge *hp;
    HANDLE hRiffWave;
    LPRIFFWAVE lpRiffWave;
    DWORD dwSize;
    WORD  wRead;
    RIFFWAVE riffwave;
    OFSTRUCT of;

    if (!lpFileName)
        return 0;

    // open the file

    if ((fhWave = OpenFile(lpFileName, &of, OF_READ | OF_SHARE_DENY_NONE)) == -1)
        return 0;

    // make sure its a RIFF file

    _lread(fhWave, (LPVOID)&riffwave, sizeof(riffwave));

    if (riffwave.dwRiff==RIFF_RIFF &&
        riffwave.dwWave==RIFF_WAVE &&
        riffwave.dwFmt ==RIFF_FMT  &&
        riffwave.dwData==RIFF_DATA &&
        riffwave.wFormatTag == 1 &&
        riffwave.nChannels == 1 &&
        riffwave.wBitsPerSample == 8 ) {

        dwSize = riffwave.dwSize;

        // allocate/initialize wave header

        hRiffWave = GlobalAlloc(GMEM_MOVEABLE, dwSize + 4*3 + 1);
        lpRiffWave = (LPRIFFWAVE)GlobalLock(hRiffWave);

        *lpRiffWave = riffwave;
        hp = lpRiffWave->abData;
        dwSize -= sizeof(riffwave);

        while (dwSize > 0) {
            wRead = min(dwSize, 0x7c00);
            _lread(fhWave,(LPVOID)hp,wRead);
            hp += wRead;
            dwSize -= wRead;
        }

        _lclose(fhWave);

        GlobalUnlock(hRiffWave);
        return hRiffWave;
    }

    _lclose(fhWave);
    return NULL;
}

//
// DiscardWaveFile
//

void FAR PASCAL
DiscardWaveFile(HANDLE hRiffWave)
{
    GlobalFree(hRiffWave);
}
