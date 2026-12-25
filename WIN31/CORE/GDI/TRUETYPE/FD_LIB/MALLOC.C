/******************************Module*Header*******************************\
* Module Name: malloc.c
*
* Created: 05-Dec-1989 10:58:34
* Author: Jean-francois Peyroux [jeanp]
*
* Copyright (c) 1989 Microsoft Corporation
*
*
* Memory allocation routines.
*
* The memory allocation routines are around 512 bytes big of executable code.
* So instead of using generic system routines the font driver is using it's
* own memory scheme for best performance.
*
* A big block of memory is suballocated is small chunk. Each chunk is
* made of a header, followed by the allocated memory. The headers
* are linked together by a 2 double linked list. One double linked list
* (pPrevHeader, pNextHeader) which linked all the headers and a second
* double linked list (pPrevFree, pNextFree) which linked together all the
* free blocks. An allocated block has pPrevFree and pNextFree set to NULL.
*
* The header list contains 2 special block the first block and the last
* one. The last one is always a free block of 0 length with the pNext
* pointers pointing to itself. The first block may be free or allocated
* but the free list pointers are always set to itself for the pPrev and
* to the next free block for pNext. You know that you are at the beginning
* or at the end of a list if pPrev or pNext point to itself.
*
* If no memory is allocated, the header list contains 2 free block the first
* and the last one.
*
* Finding a free block requires to go through the free link list and find
* out if there is a free hole which fit. The smallest hole which fit is
* chosen. If no hole is found a new header is appended to the end of the
* list moving the last free block forward. If the smallest hole found is
* big compared to the size of the requested memory size, the hole is
* split into an allocated block and a free block. The allocated memory is
* always filled with zero
*
* Freeing a block of memory is more complex. If the block is next to
* an another free block, (previous or next), the block is first callapse
* to the free neighbore. This ensure that you never have two free blocks
* next to each other outside startup time. If the block is not next
* to a free block, a search throught the header list is made to find out
* the previous free block and the next one.
*
* No check is ever made to the validity of the parameters, calling
* fs_malloc or free with randon parameters usualy has disastrous result.
*
* Public routines:
*   fs_malloc
*   fs_free
*   InitHeap
*
\**************************************************************************/

#include  <os2.h>
#include  "os_spe.h"

/*
** Block Header structure
*/

typedef struct _NODE
{
  struct _NODE	 *pPrev;
  struct _NODE	 *pNext;
  struct _NODE	 *pPrevFree;
  struct _NODE	 *pNextFree;
} NODE;

#define MAKE_NODE(pnod,Prev,Next,PrevFree,NextFree) \
{ \
  pnod->pPrev = Prev; \
  pnod->pNext = Next; \
  pnod->pPrevFree = PrevFree; \
  pnod->pNextFree = NextFree; \
}

/*
** Global variables
*/

#define PAGE_SIZE   4096

static	unsigned cbAvailable = 0;     // memory available
static  unsigned cMemAvailable;       // memory available
static	NODE	*pnodStart = NULL;    // Start of the header list



/************************** Public Routine *****************************\
* void	InitHeap (void)
*
* Initialisation of the heap.
*
* The first and last Header block are created.
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

#ifdef M_I386

static PCHAR   StartHeap;

#define START_HEAP 0

#else

extern char     StartHeap [];

#define START_HEAP ((unsigned) (unsigned long) StartHeap)

#endif

int FAR InitHeap ()
{
  NODE            *pNode1;
  NODE            *pNode2;

    // Reserve some space for the rasterizer 32bit only
  DosAllocMem (&StartHeap, 256 * PAGE_SIZE, PAG_READ | PAG_WRITE);

    // Allocate 8 Kb at least, assumes StartHeap in the first page
  cMemAvailable = (START_HEAP / PAGE_SIZE + 1) * PAGE_SIZE;
  cbAvailable = cMemAvailable - START_HEAP;
  FdSetMem (StartHeap, cMemAvailable, cMemAvailable, PAG_DEFAULT | PAG_COMMIT);

  pNode1 = (NODE *) StartHeap;
  pNode2 = (NODE *) (StartHeap + sizeof (NODE));

  MAKE_NODE (pNode1, pNode1, pNode2, pNode1, pNode2);
  MAKE_NODE (pNode2, pNode1, pNode2, pNode1, pNode2);
  pnodStart = pNode1;
  cbAvailable  -= 2 * sizeof (NODE);
  return 1;
}


/************************** Public Routine *****************************\
* void * fs_malloc (unsigned Size)
*
* Allocation of a chunk of memory
*
* Go through the free list, to find out the smallest hole available.
* If no holes are available, add a block at end and move the last block
* forward. The last block is always a free block.
*
* If the smallest hole found is big compared to the size of the requested
* memory size, the hole is split into an allocated block and a free block
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/


void * FAR fs_malloc (unsigned Size)
{
  register NODE   *pNode;
  register NODE   *pInsert;
  unsigned	  cb = Size + sizeof (NODE);
  unsigned	  ChunkSize;
  unsigned	  SmallestFit = -1;

    // easy case
  if (Size == 0)
    return NULL;

    // Find the best fit
  for (pInsert = NULL, pNode = pnodStart->pNextFree; pNode->pNextFree != pNode; pNode = pNode->pNextFree)
  {
    ChunkSize = (char *) pNode->pNext - (char *) pNode;
    if (ChunkSize >= cb && ChunkSize < SmallestFit)
    {
      SmallestFit = ChunkSize;
      pInsert = pNode;
    }
  }

    // No holes found add a new block to the end of the list
  if (pInsert == NULL)
  {
      // no more space, increase the size of the Data segment
    if (cb > cbAvailable)
    {
      unsigned cMemNew = ((cb / PAGE_SIZE) + 1) * PAGE_SIZE;

        // Before increasing DS makes sure that there is no overflow.
      if (cMemNew == 0 || (long) cMemNew + cMemAvailable >= 0x10000 || FdSetMem (StartHeap, cMemAvailable + cMemNew, cMemNew, PAG_DEFAULT | PAG_COMMIT))
        return NULL;

      cMemAvailable += cMemNew;
      cbAvailable += cMemNew;
    }

      // Create a new block
    pInsert = pNode;	      // pInsert == old last free block
    (char *) pNode += cb;     // pNode	 == New last free block

      // Make up the last free block
    MAKE_NODE (pNode, pInsert, pNode, pInsert->pPrevFree, pNode);

      // set up the links
    pInsert->pNext = pNode;
    pInsert->pPrevFree->pNextFree = pNode;
    pInsert->pNextFree = NULL;
    pInsert->pPrevFree = NULL;
    cbAvailable -= cb;
  }

    // Hole found
  else
  {
      // Split the block if the block contains plenty additional room
    if (SmallestFit > cb + sizeof (NODE) + 100)
    {
       // pInsert == Allocated blocl, pNode == New free block
      pNode = (NODE *) ((char *) pInsert + cb);

       // Init the free block then set up the links
      MAKE_NODE (pNode, pInsert, pInsert->pNext, pInsert->pPrevFree, pInsert->pNextFree);
      pInsert->pNext->pPrev = pNode;
      pInsert->pNext = pNode;
      pInsert->pPrevFree->pNextFree = pNode;
      pInsert->pNextFree->pPrevFree = pNode;
    }
    else
    {
	// No split so just remove this block from the free list
      pInsert->pPrevFree->pNextFree = pInsert->pNextFree;
      pInsert->pNextFree->pPrevFree = pInsert->pPrevFree;
    }

      // Allocated block set everything Free list pointers to zero
    pInsert->pNextFree = NULL;
    pInsert->pPrevFree = NULL;
  }
    // zero out the memory
  ++pInsert;
  return ((char *) pInsert);
}


/************************** Public Routine *****************************\
* void fs_free (void *p)
*
* Release a block of memory.
*
* If the block is next to an another free block, (previous or next), the
* block is first callapse to the free neighbore. This ensure that you never
* have two free blocks next to each other. If the block is not next
* to a free block, a search throught the header list is made to find out
* the previous free block and the next one.
*
* History:
*  Fri Dec 08 11:28:35 1989    -by-    Jean-Francois Peyroux [jeanp]
* Wrote it.
\***********************************************************************/

void FAR fs_free (void *p)
{
  register NODE *pNode = (NODE *) p - 1;
  register NODE *pNext = pNode->pNext;
  BOOL		fFreeListSet = FALSE;


    // Collapse the memory blocks if the previous was free
  if (pNode->pPrev->pNextFree)
  {
    pNode = pNode->pPrev;
    pNode->pNext = pNext;
    pNext->pPrev = pNode;
    pNext = pNode->pNext;
    fFreeListSet = TRUE;
  }

    // Collapse the blocks if the next block is free, don't collapse the extremas
  if (pNext->pNextFree)
  {
    if (pNext->pNextFree != pNext || pNode != pnodStart)
    {
      if (pNode->pNextFree == NULL)
	pNode->pPrevFree = pNext->pPrevFree;
      pNode->pPrevFree->pNextFree = pNode;

	// look for the sentinel
      if (pNext->pNextFree == pNext)
      {
	cbAvailable += (char *) pNext - (char *) pNode;
	pNode->pNext = pNode;
	pNode->pNextFree = pNode;
      }
      else
      {
	pNext->pNext->pPrev = pNode;
	pNode->pNext = pNext->pNext;
	pNode->pNextFree = pNext->pNextFree;
	pNode->pNextFree->pPrevFree = pNode;
      }
    }
      // No mem available, recreate the 2 sentinels
    else
    {
      cbAvailable += (char *) pNext - (char *) pNode - sizeof (NODE);
      pNext = (NODE *) ((char *) pnodStart + sizeof (NODE));
      pNode->pNext = pNext;
      pNode->pNextFree = pNext;
      MAKE_NODE (pNext, pNode, pNext, pNode, pNext);
    }
    fFreeListSet = TRUE;

      // Recover some memory if possible
    if (cbAvailable > PAGE_SIZE + 0x200)
    {
      unsigned cMemDiscard = (cbAvailable / PAGE_SIZE) * PAGE_SIZE;

      if (!FdReleaseMem (StartHeap, cMemAvailable - cMemDiscard, cMemDiscard, PAG_DEFAULT | PAG_DECOMMIT))
      {
        cMemAvailable -= cMemDiscard;
        cbAvailable -= cMemDiscard;
      }
    }
  }

    // Go throught the allocation list to set up the free list links
  if (!fFreeListSet)
  {
    register  NODE  *pnodCur = pNode->pPrev;

    for (pnodCur = pNode->pPrev->pPrev; pnodCur->pPrevFree == NULL; pnodCur = pnodCur->pPrev)
      ;
    pnodCur->pNextFree = pNode;
    pNode->pPrevFree = pnodCur;

    for (pnodCur = pNode->pNext->pNext; pnodCur->pNextFree == NULL; pnodCur = pnodCur->pNext)
      ;
    pnodCur->pPrevFree = pNode;
    pNode->pNextFree = pnodCur;
  }
}
