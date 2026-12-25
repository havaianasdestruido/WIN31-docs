/*****************************************************************************

    mmsound.h

    include after windows.h

 ****************************************************************************/

typedef BOOL (FAR PASCAL *SNDPLAYSOUND) (LPCSTR szSound, WORD wFlags);
typedef WORD (FAR PASCAL *TIMESETEVENT) (WORD wDelay, WORD wResolution,
    LPTIMECALLBACK lpFunction, DWORD dwUser, WORD wFlags);
typedef WORD (FAR PASCAL *TIMEKILLEVENT) (WORD wId);

#define MB_ICONMASK	    0x00F0
#define	MB_MASKSHIFT        4
