/*****************************************************************************
*                                                                            *
*  MEM.C                                                                     *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1989.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Program Description: Creates all the debugging versions of the memory     *
*                       layer.   Each block of memory is set to '!' and      *
*                       the last four bytes are set to a magic value.  This  *
*                       magic value is checked for many operations.          *
*   DOS version: i.e. no locking, not relocatable, etc.
*                                                                            *
******************************************************************************
*                                                                            *
*  Revision History: Created 5/11/89 by Robert Bunney                        *
*    01/21/90  Robertbu Change alloc so that GMEM_ZEROINIT initialize memory *
*              to zero.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Known Bugs: None                                                          *
*                                                                            *
*                                                                            *
*                                                                            *
*****************************************************************************/

#define H_MEM
#define H_ASSERT

#include <help.h>

/**************************
* ONLY FOR QVCOPY HACK!!
****************************/
#include <dos.h>

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

#define MEM_MAGIC (LONG)0x12345678
#define lcbMaxFarAlloc   0xFFF0

#ifdef DEBUG
#define LcbPadMem( lcb )   ( lcb + sizeof( MHB ) + sizeof( LONG ))
#else
#define LcbPadMem( lcb )   ( lcb + sizeof( MHB ) )
#endif

/* This macro returns fTrue if the lcb requested should be or was
 * allocated with halloc().
 */
#define FHugeLcb( lcb )    (LcbPadMem( lcb ) > lcbMaxFarAlloc)


/* !!! WARNING !!! WARNING !!! WARNING !!!
 *
 *   No structure may ever cross a segment boundary.  This
 * becomes difficult because of the addition of this header structure.
 * Thus, this header has been made a fixed 8 bytes in both debug and
 * non-debug, with the understanding that all structures in arrays
 * that can cross the segment boundary must be 1, 2, 4, or 8 bytes
 * long.
 */
typedef struct
  {
  ULONG lcb;             /* Length of DATA only */
  LONG lMagic;
  } MHB, FAR * QMHB ;    /* Memory header block */


#ifndef C6
void far * far cdecl
_frealloc( qv, ucb )
void far * qv;
unsigned int ucb;
{
  void far *qvT = _fmalloc( ucb );

  if ( qvT == qNil )
    return qNil;

  QvCopy( qvT, qv, (LONG)ucb );
  _ffree( qv );

  return qvT;
}
#endif /* !C6 */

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

GH FAR PASCAL GhForceAlloc( wFlags, lcb )
WORD wFlags;
LONG lcb;
{
  GH gh = GhAlloc( wFlags, lcb );
  if (gh == hNil)
    OOM();
  return gh;
}


 /***************
 **
 ** GH  GhAlloc(WORD wFlags, ULONG lcb)
 **
 ** purpose
 **   Create a handle to relocatable block
 **
 ** arguments
 **   wFlags  Memory allocation flags |'ed together
 **   lcb     Number of bytes to allocate
 **
 ** return value
 **   Handle to allocated block of memory, or NULL otherwise
 **
 ***************/

GH FAR PASCAL GhAlloc(wFlags, lcb)
WORD wFlags;
LONG lcb;
  {
  GH    gh;
  QMHB  qmhb;
  ULONG lcbAlloc;

  Unreferenced( wFlags );

  lcbAlloc = LcbPadMem( lcb );

  if (FHugeLcb( lcb ))
    /* Make sure huge allocations are aligned on 8 byte boundaries */
    qmhb = halloc( (lcbAlloc + 7) >> 3, 8 );
  else
    qmhb = _fmalloc( (WORD) lcbAlloc );

  if ( qmhb == qNil )
    return hNil;
  gh = (GH)(qmhb + 1);

  qmhb->lcb = lcb;

#ifdef DEBUG
  qmhb->lMagic = MEM_MAGIC;
  *(LONG FAR *)((RB)qmhb + lcb + sizeof( MHB ) ) = MEM_MAGIC;
#endif

  {
  register RB rbT = (RB) gh;
  register ULONG lcbT = lcb;
#ifdef DEBUG
  char ch;

  if (wFlags & GMEM_ZEROINIT)
    ch = (char)0;
  else
    ch = '!';

  while ( lcbT-- )
    *rbT++ = ch;
  AssertF( FCheckGh( gh ) ); /* testing myself */
#else
  if (wFlags & GMEM_ZEROINIT)
    {
    while ( lcbT-- )
      *rbT++ = (char)0;
    }
#endif /* DEBUG */
  }

  return gh;
  }



/***************
 **
 ** GH  GhResize( GH gh, WORD wFlags, ULONG lcb )
 **
 ** purpose
 **   Resize an existing global block of memory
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

GH FAR PASCAL GhResize(gh, wFlags, lcb)
GH gh;
WORD wFlags;
ULONG lcb;
{
  QMHB  qmhb  = ((QMHB)gh) - 1;
  GH    ghT;

  AssertF( FCheckGh( gh ) );

  /* Check to see if we can use _frealloc() */
  if (!FHugeLcb( qmhb->lcb ) && !FHugeLcb( lcb ))
    {
    qmhb = _frealloc( qmhb, (WORD) LcbPadMem( lcb ) );
    if (qmhb != qNil)
      {
#ifdef DEBUG
      *(LONG FAR *)((RB)qmhb + qmhb->lcb + sizeof( MHB ) ) = 0L;
      *(LONG FAR *)((RB)qmhb + lcb + sizeof( MHB ) ) = MEM_MAGIC;
#endif /* DEBUG */
      qmhb->lcb = lcb;
      return (GH) (qmhb + 1);
      }
    else
      return hNil;
    }

  /* allocate new block */
  if ( ( ghT = GhAlloc( wFlags, lcb ) ) == hNil )
    return hNil;

  /* copy data to new block */
/*************************************************
*  HACK until QvCopy works!
**************************************************/
    {
    RB rbDest, rbSrc;
    register ULONG lcbT;

    rbDest = (RB) ghT;
    rbSrc = (RB) gh;
    if (lcb > qmhb->lcb)
      lcb = qmhb->lcb;

    while (lcb > 0)
      {
      lcbT = MIN( lcb, 0xFFFF );
      lcbT = MIN( lcbT, (unsigned long)0x10000 - (ULONG) FP_OFF( rbSrc ) );
      lcbT = MIN( lcbT, (unsigned long)0x10000 - (ULONG) FP_OFF( rbDest ) );
      QvCopy( rbDest, rbSrc, lcbT );
      rbDest += lcbT;
      rbSrc += lcbT;
      lcb -= lcbT;
      }
    }
/****************************************************
*  Should just be:
  QvCopy( (RB) ghNew, (RB) gh, MIN( lcb, qmhb->lcb ) );
*******************************************************/

  /* free old block */

  FreeGh( gh );

  /* verify and return handle */

  AssertF( FCheckGh( ghT ) );

  return ghT;
}


/***************
 **
 ** GH  GhRealloc( GH gh, WORD wFlags, ULONG lcb)
 **
 ** purpose
 **   Realloc a PURGED global block.
 **
 ** arguments
 **   gh      Handle to global memory block to be reallocated
 **   wFlags  Memory allocation flags |'ed together
 **   lcb     Number of bytes to allocate
 **
 ** return value
 **   Possibly different handle to block o' memory
 **
 ** notes
 **   Don't confuse this with GhResize()!
 **   This clobbers the contents of the allocated block with '!' characters
 **
 ***************/

GH FAR PASCAL GhRealloc(gh, wFlags, lcb)
GH gh;
WORD wFlags;
LONG lcb;
{
  FreeGh( gh );
  return GhAlloc( wFlags, lcb );
}


/***************
 **
 ** void  FreeGh( GH gh )
 **
 ** purpose
 **   Free a global block of memory
 **
 ** arguments
 **   gh    Handle to global memory block to be freed
 **
 ***************/

VOID FAR PASCAL FreeGh(gh)
GH gh;
  {
  QMHB qmhb = ((QMHB) gh) - 1;
  
  AssertF(FCheckGh(gh));

#ifdef DEBUG 
  qmhb->lMagic = 0L;
  *(LONG FAR *)( ((RB)qmhb) + sizeof( MHB ) + qmhb->lcb ) = 0L;
#endif /* DEBUG */

  if (FHugeLcb( qmhb->lcb ))
    hfree( qmhb );
  else
    _ffree( qmhb );
  }



#ifdef DEBUG

/***************
 **
 ** QB  QLockGh( GH gh )
 **
 ** purpose
 **   Lock & 'dereference' a global handle
 **
 ** arguments
 **   gh    Global handle to be locked
 **
 ** return value
 **   Pointer to memory block if successful, NULL otherwise.
 **
 ** notes
 **   Locking a handle will fail if it is invalid, or if it is
 **   purgeable and the block was indeed purged.
 **
 ***************/

QV FAR PASCAL QLockGh(gh)
GH gh;
  {
  AssertF( FCheckGh( gh ) );

  return (QV)gh;
  }


/***************
 **
 ** void  UnlockGh( GH gh)
 **
 ** purpose
 **   Lock & 'dereference' a global handle
 **
 ** arguments
 **   gh    Global handle to be unlocked
 **
 ***************/

VOID FAR PASCAL UnlockGh(gh)
  GH gh;
  {
  AssertF( FCheckGh( gh ) );
  }

/***************
 **
 ** void  FCheckGh( GH gh)
 **
 ** purpose
 **   Verifies Magic Byte in global handle
 **
 ** arguments
 **   gh    Global handle to be checked
 **
 ***************/

BOOL FAR PASCAL FCheckGh(gh)
GH gh;
  {
  QMHB    qmhb = ((QMHB)gh) - 1;
  static int modHeapchk = 10;
  int rcHeap;


  /* Only check the heap every 10th call */
  if ( --modHeapchk == 0 )
    {
    AssertF( ( rcHeap = _heapchk() ) == _HEAPOK || rcHeap == _HEAPEMPTY );
    modHeapchk = 10;
    }
  
  if ( gh == hNil ) return fFalse;

  if ( qmhb->lMagic != MEM_MAGIC ||
       *((LONG FAR *)( (RB)gh + qmhb->lcb )) != MEM_MAGIC )
    return fFalse;

  return fTrue;
  }

#endif /* def DEBUG */

/***************
 **
 ** GH  GhForceResize( GH gh, WORD wFlags, ULONG lcb )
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

GH FAR PASCAL
GhForceResize( gh, wFlags, lcb )
GH    gh;
WORD  wFlags;
LONG  lcb;
{
  if ( ( gh = GhResize( gh, wFlags, lcb ) ) == hNil )
    OOM();

  return gh;
}
/* EOF */
