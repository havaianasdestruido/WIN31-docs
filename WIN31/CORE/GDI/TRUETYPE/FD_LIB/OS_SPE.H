#ifndef WINDOWS

#define FdReAllocSeg(hRes,cb)             NULL

#ifndef M_I386

/*
* OS/2 16 bit API
*/

#define _BASED(a)           _based (a)
#define SEG_GETTABLE        0x0002
#define MEM_ALIGN(x)        (((USHORT)x)+1)&~1

typedef SEL HRES;

APIRET  APIENTRY DosGetHugeShift(PUSHORT pusShiftCount);

APIRET  APIENTRY DosReallocSeg(USHORT cbNewSize, SEL sel);
APIRET  APIENTRY Dos16AllocHuge(USHORT cSegs, USHORT cbPartialSeg, PSEL psel, USHORT cMaxSegs, USHORT fsAlloc);
APIRET  APIENTRY DosLockSeg(SEL sel);
APIRET  APIENTRY DosUnlockSeg(SEL sel);

#define DosGetHugeInc(puInc)               DosGetHugeShift(puInc); *puInc = 1 << *puInc
#define DosAllocMem(ppb,cb,flag)

#define FdLockResource(hRes)               (char FAR *)((ULONG) hRes << 16)
#define FdUnlockResource(hRes)

#define FdSetMem(pb,cb,cbNew,flag)         DosReallocSeg((unsigned) cb, (_segment) &pb)
#define FdReleaseMem(pb,cb,cbDiscard,flag) DosReallocSeg((unsigned) cb, (_segment) &pb)
#define FdAllocSeg(cb)                     Dos16AllocSeg((unsigned) cb, &sel, SEG_GETTABLE) ? 0 : sel
#define FdFreeSeg(sel)                     DosFreeSeg (sel)
#define FdLockSeg(sel)                     (DosLockSeg (sel) ? NULL : (void FAR *) MAKEP((sel),0))
#define FdUnlockSeg(sel)                   DosUnlockSeg (sel)

#else

/*
* OS/2 32 bit API
*/

#define _BASED(a)
#define MEM_ALIGN(x)        (((ULONG)x)+1)&~3

typedef char FAR *HRES;

#define FdLockResource(hRes)    hRes
#define FdUnlockResource(hRes)

APIRET	APIENTRY	DosAllocMem(PPVOID ppb, ULONG cb, ULONG flag);
APIRET	APIENTRY	DosFreeMem(PVOID pb);
APIRET	APIENTRY	DosSetMem(PVOID pb, ULONG cb, ULONG flag);

#define DosGetHugeInc(pusShiftCount)
#define FdSetMem(pb,cb,cbNew,flag)           DosSetMem(pb+(cb-cbNew), cbNew, flag)
#define FdReleaseMem(pb,cb,cbDiscard,flag)   DosSetMem(pb+cb, cbDiscard, flag)
#define FdAllocSeg(cb)                       fs_malloc (cb)
#define FdFreeSeg(p)                         fs_free (p)
#define FdLockSeg(sel)
#define FdUnlockSeg(sel)

#endif

#else

/*
* Windows API
*/

#define _BASED(a)           _based (a)
#define MEM_ALIGN(x)        (((USHORT)(x))+1)&~1

#define MAKEINTRESOURCE(i)  (PSZ)((unsigned long )(i))
#define GMEM_MOVEABLE       0x0002
#define GMEM_DISCARDABLE    0x0100
#define GMEM_SHARE	    0x2000

typedef int (FAR PASCAL *FARPROC)();
typedef SHANDLE HRES;

SHANDLE far pascal LoadLibrary (PSZ);
SHANDLE far pascal FreeLibrary (SHANDLE);

SHANDLE FAR PASCAL FindResource (SHANDLE, PSZ, PSZ);
SHANDLE FAR PASCAL LoadResource (SHANDLE, SHANDLE);
BOOL    FAR PASCAL FreeResource (SHANDLE);

FARPROC FAR PASCAL GetProcAddress(SHANDLE, PSZ );
SHANDLE FAR PASCAL GetModuleHandle(PSZ);

PSZ     FAR PASCAL LockResource (SHANDLE);
#define UnlockResource( h ) GlobalUnlock( h )

BOOL    FAR PASCAL GlobalUnlock (SHANDLE);
SHANDLE FAR PASCAL GlobalAlloc (USHORT, ULONG);
SHANDLE FAR PASCAL GlobalReAlloc (SHANDLE, ULONG, USHORT);
PSZ     FAR PASCAL GlobalLock (SHANDLE);
SHANDLE FAR PASCAL GlobalFree (SHANDLE);
void    FAR PASCAL OutputDebugString (PSZ);

#define DosAllocMem(ppb,cb,flag)
#define DosGetHugeInc(puInc)                           *puInc = (short) (void FAR *)(GetProcAddress (GetModuleHandle ("Kernel"), MAKEINTRESOURCE (114)));
#define FdSetMem(pb,cb,cbNew,flag)                     !GlobalReAlloc ((_segment) &pb, cb, GMEM_MOVEABLE)
#define FdReleaseMem(pb,cb,cbDiscard,flag)             !GlobalReAlloc ((_segment) &pb, cb, GMEM_MOVEABLE)
#define FdAllocSeg(cb)                                 GlobalAlloc (GMEM_MOVEABLE | GMEM_DISCARDABLE | GMEM_SHARE, cb)
#define FdReAllocSeg(sel,cb)                           GlobalReAlloc (sel, cb, GMEM_MOVEABLE | GMEM_DISCARDABLE | GMEM_SHARE)
#define FdFreeSeg(sel)                                 GlobalFree (sel)
#define FdLockSeg(sel)                                 GlobalLock (sel)
#define FdUnlockSeg(sel)                               GlobalUnlock (sel)

#define FdLockResource(hRes)                           GlobalLock (hRes)
#define FdUnlockResource(hRes)                         GlobalUnlock (hRes)

#endif

// fs_malloc

void      * FAR fs_malloc(unsigned);
void      FAR fs_free(void *);
int       FAR InitHeap (void);
