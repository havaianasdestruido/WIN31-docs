/*****************************************************************************
*                                                                            *
*  MEM.H                                                                     *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  OS/2 version of memory management layer                                   *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:                                                            *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:                                                  *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:
*
*  07/16/90  RobertBu  Mapped the local memory functions to the global ones
*
*****************************************************************************/

VOID FAR * FAR CDECL QvCopy(VOID FAR *, VOID FAR *, LONG);

/* TYPEDEFS */

/* typedef HANDLE GH; */    /* 'Global Handle'; defined in misc.h */
/* typedef HANDLE LH; */    /* 'Local Handle'; defined in misc.h */



/* CONSTANTS */

/* Interface to global memory manager */
#ifndef GMEM_MOVEABLE                   /* Windows not already included     */
  #define GMEM_MOVEABLE       0x0002
  #define GMEM_DISCARDABLE    0x0F00
  #define GMEM_ZEROINIT       0x0040
#endif


#define MEM_PURGEABLE   GMEM_DISCARDABLE



#include <malloc.h>

#ifndef C6
void far * far cdecl _frealloc( void far *, unsigned int );
#endif


  GH    FAR PASCAL  GhAlloc( WORD, LONG );
  void  FAR PASCAL  FreeGh( GH );
  GH    FAR PASCAL  GhRealloc( GH, WORD, LONG );
  GH	FAR PASCAL  GhResize( GH, WORD, ULONG );
  #define GhFromQv(qv)                ((GH)qv)

#ifdef DEBUG

  QV    FAR PASCAL  QLockGh( GH );
  void  FAR PASCAL  UnlockGh( GH );
  BOOL  FAR PASCAL  FCheckGh( GH );

#else

  #define QLockGh(gh)                 ((QV)(gh))
  #define UnlockGh(gh)
  #define FCheckGh( gh )              fTrue /* so expressions don't break */

#endif

 /***************
 **
 ** GH  GhForceAlloc(WORD wFlags, LONG lcb)
 **
 ** purpose
 **   Create a handle to relocatable block.  Does a fatal exit if 
 **     allocation fails.
 **
 ** arguments
 **   wFlags  Memory allocation flags |'ed together
 **   lcb     Number of bytes to allocate
 **
 ** return value
 **   Handle to allocated block of memory.
 **
 ***************/

GH FAR PASCAL GhForceAlloc( WORD, LONG );

/***************
 **
 ** GH  GhForceResize( GH gh, WORD wFlags, LONG lcb )
 **
 ** purpose
 **   Resize an existing global block of memory
 **   Identical to GhResize, but dies in the event of an error
 **
 ** arguments
 **   gh      Handle to global memory block to be resized
 **   wFlags  Memory allocation flags |'ed together
 **   lcb     Number of bytes to allocate
 **
 ** return value
 **   Possibly different handle to resized block
 **
 ***************/

GH FAR PASCAL GhForceResize( GH gh, WORD wFlags, LONG lcb );

/* Local versions are the same as the global versions, only different. */
/*  Currently they are not fully ported, but we map them to the global */
/*  version so that we can build some of our tools that use them.      */

                                        /* These flags are not used under   */
                                        /*   OS/2                           */
#define LMEM_MOVEABLE       0x0000
#define LMEM_DISCARDABLE    0x0000
#define LMEM_ZEROINIT       0x0000


#define LhAlloc(wFlags, lcb)       ((LH)GhAlloc( wFlags, lcb ))

#define LhResize(lh, wFlags, lcb)  ((LH)GhResize( (GH)lh, wFlags, lcb ))

#define FreeLh(lh)                 FreeGh((GH)lh)

#define PLockLh(lh)                ((PV)(lh))

#define UnlockLh(lh)

#define LhRealloc(lh, wFlags, lcb) ((LH)GhRealloc( (GH)lh, wFlags, lcb))

/* Huge pointer stuff. */
typedef VOID HUGE * RV;
typedef BYTE HUGE * RB;
typedef WORD HUGE * RW;
typedef LONG HUGE * RL;

#define rNil    ((RV) 0L)

/* EOF */
