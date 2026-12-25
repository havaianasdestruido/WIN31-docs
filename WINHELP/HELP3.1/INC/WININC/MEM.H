/*****************************************************************************
*                                                                            *
*  MEM.H                                                                     *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent:  Exports memory management functionality.  With DEBUG      *
*                  turned on, the routines map to internal functions which   *
*                  do checking on the handles and pointers (see MEM.C).      *
*                  Without DEBUG, most functions map directly to Window's    *
*                  memory manager calls.                                     *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:                                                            *
*                                                                            *
******************************************************************************
*
*  Revision History:
* 01-Nov-1990 LeoN      Added GhDupGh
* 02-Feb-1991 RussPJ    Added LhFromP
* 04-Feb-1991 Maha      changed ints to INT
* 05-Feb-1991 LeoN      Added debug layer for PAllocFixed & family
* 14-May-1991 Dann      GhCheck() prototype, GhAlloc() with lineno and filename
* 17-May-1991 LeoN      Add fSystemObject flag to GhDupGh
*
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/
                                        /* Prototype for actual Window's    */
                                        /*  calls.                          */
#if 0
HANDLE FAR      PASCAL GlobalAlloc   ( WORD, DWORD );
HANDLE FAR      PASCAL GlobalFree    ( HANDLE );
LPSTR  FAR      PASCAL GlobalLock    ( HANDLE );
HANDLE FAR      PASCAL GlobalReAlloc ( HANDLE, DWORD, WORD );
BOOL   FAR      PASCAL GlobalUnlock  ( HANDLE );
DWORD  FAR      PASCAL GlobalSize    ( HANDLE );
WORD   FAR      PASCAL GlobalFlags   ( HANDLE );

HANDLE FAR      PASCAL LocalAlloc    ( WORD, WORD );
HANDLE FAR      PASCAL LocalFree     ( HANDLE );
char NEAR * FAR PASCAL LocalLock     ( HANDLE );
HANDLE FAR      PASCAL LocalReAlloc  ( HANDLE, WORD, WORD );
BOOL   FAR      PASCAL LocalUnlock   ( HANDLE );
#endif

VOID FAR * FAR PASCAL QvCopy(VOID FAR *, VOID FAR *, LONG);

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

/* Interface to global memory manager */
#ifndef GMEM_MOVEABLE                 /* Windows not already included     */
  #define GMEM_MOVEABLE       0x0002
  #define GMEM_DISCARDABLE    0x0F00
  #define GMEM_ZEROINIT       0x0040
#endif
#ifndef LMEM_MOVEABLE
	#define LMEM_MOVEABLE 			0x0002
	#define LMEM_DISCARDABLE		0x0F00
	#define LMEM_ZEROINIT 			0x0040
#endif
#define MEM_PURGEABLE   GMEM_DISCARDABLE



/*
  USAGE NOTES:

  wFlags:  The only memory type flag currently provided is MEM_PURGEABLE.  
    (Use 0 for wFlags if block is not to be purgeable.)
  
  Remember:
    To change the size of a block, RESIZE.
    To reallocate a block that's been purged, REALLOC.
*/


#if 0
INT FAR PASCAL GetKeyState(INT);
#endif

#ifdef DEBUG
#define GhAlloc(wFlags, lcb)  _GhAlloc(wFlags, lcb, __LINE__, __FILE__)
GH   FAR PASCAL _GhAlloc       (WORD, LONG, WORD, SZ);
#else
#define GhAlloc(wFlags, lcb) \
 (GH)GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT  | (wFlags), (ULONG)(lcb))
#endif

#ifdef DEBUG
VOID FAR PASCAL GhCheck(VOID);
#endif

GH FAR PASCAL GhForceAlloc(WORD, LONG);

#ifdef DEBUG
 GH FAR PASCAL GhResize(GH, WORD, LONG);
#else
  #define GhResize(gh, wFlags, lcb) (GH)(GlobalReAlloc((gh), (lcb), \
      GMEM_ZEROINIT | GMEM_MOVEABLE | (wFlags)))
#endif

GH FAR PASCAL GhForceResize(GH, WORD, LONG);

#ifdef DEBUG
  VOID FAR PASCAL FreeGh(GH);
#else
  #define FreeGh(gh) (void)(GlobalFree(gh))
#endif

#ifdef DEBUG
  QV FAR PASCAL QLockGh(GH);
#else
  #define QLockGh(gh) ((QV)GlobalLock(gh))
#endif

#ifdef DEBUG
  VOID FAR PASCAL UnlockGh(GH);
#else
  #define UnlockGh(gh)  (void)GlobalUnlock(gh)
#endif

#ifdef DEBUG
  GH FAR PASCAL GhRealloc(GH, WORD, LONG);
#else
  #define GhRealloc(gh, wFlags, lcb) ((GH)GlobalReAlloc((gh), (lcb), \
      GMEM_MOVEABLE | (wFlags)))
#endif

#ifdef DEBUG
  BOOL FAR PASCAL FCheckGh( GH );
#else
  #define FCheckGh( gh ) fTrue
#endif

GH PASCAL FAR GhDupGh (GH, BOOL);

/* Local versions are the same as the global versions, only different. */

#ifdef DEBUG
LH FAR PASCAL LhAlloc( WORD, WORD );
#else
#define LhAlloc(wFlags, cb)  (LH)LocalAlloc(LMEM_MOVEABLE | (wFlags), (WORD)(cb))
#endif

#ifdef DEBUG
LH FAR PASCAL LhResize( LH, WORD, WORD );
#else
#define LhResize(lh, wFlags, cb) (LH)(LocalReAlloc((lh), (WORD)(cb), \
	 LMEM_MOVEABLE | (wFlags)))
#endif

#ifdef DEBUG
VOID FAR PASCAL FreeLh( LH );
#else
#define FreeLh(lh) (LH)(LocalFree(lh))
#endif

#ifdef DEBUG
PV FAR PASCAL PLockLh( LH );
#else
#define PLockLh(lh) ((PV)LocalLock(lh))
#endif

#ifdef DEBUG
LH FAR PASCAL LhFromP( PV pv );
#else
#define LhFromP( pv ) LocalHandle( (WORD)(pv) )
#endif

#ifdef DEBUG
VOID FAR PASCAL UnlockLh( LH );
#else
#define UnlockLh(lh)  (BOOL)LocalUnlock(lh)
#endif

#ifdef DEBUG
PV FAR PASCAL PAllocFixed (WORD);
PV FAR PASCAL PResizeFixed (PV, WORD);
VOID FAR PASCAL PFreeFixed (PV);
#else
#define PAllocFixed( c ) ((PV)LocalAlloc(LMEM_FIXED | LMEM_ZEROINIT, c))
#define PResizeFixed( pv, c )\
        ((PV)LocalReAlloc((LOCALHANDLE)pv, c, LMEM_MOVEABLE | LMEM_ZEROINIT))
#define PFreeFixed( pv ) LocalFree((LOCALHANDLE) pv)
#endif

#ifdef DEBUG
LH FAR PASCAL LhRealloc(LH, WORD, WORD);
#else
#define LhRealloc(lh, wFlags, lcb) (LH)(LocalReAlloc((lh), (WORD)(cb), \
		LMEM_MOVEABLE | (wFlags))
#endif

#define HdeAlloc      GhAlloc
#define QdeLockHde    QLockGh
#define UnlockHde     UnlockGh
#define FreeHde       FreeGh

/* Huge pointer stuff */
typedef VOID HUGE * RV;
typedef BYTE HUGE * RB;
typedef WORD HUGE * RW;
typedef LONG HUGE * RL;

#define rNil    ((RV) 0L)

#define GhAllocHuge( w, lcb )   GhAlloc( w, lcb )
#define RLockGh( gh )           QLockGh( gh )
#define UnlockHugeGh( gh )      UnlockGh( gh )
#define FreeHugeGh( gh )        FreeGh( gh )

/* EOF */
