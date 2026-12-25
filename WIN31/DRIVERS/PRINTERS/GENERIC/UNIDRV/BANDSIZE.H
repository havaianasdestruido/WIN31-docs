// some constants to find the optimal band size for this device


extern WORD __AHINCR;

#define AhIncr		((WORD)(&__AHINCR))

extern WORD __WinFlags;

#define WinFlags	((WORD)(&__WinFlags))
#define ProtectMode	(WinFlags & 1)
#define RealMode	(!ProtectMode)
#define StandardMode	(ProtectMode && (GetWinFlags() & WF_STANDARD))
