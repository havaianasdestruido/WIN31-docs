/****************************Module*Header******************************\
* Module Name: sort.c
*   Adopted from Windows GDI.  (Zhanbing Wu)
*
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
* Copyright (c) 1988-1992  Microsoft Corporation
*
* This module defines a generic data structure called "Priority Queue".
* The interface functions include:
*   HANDLE FAR PASCAL CreatePQ(int entry);
*   short  FAR PASCAL MinPQ(HANDLE hPQ);
*   short  FAR PASCAL ExtractPQ(HANDLE hPQ);
*   HANDLE FAR PASCAL SizePQ(HANDLE hPQ, short entry);
*   void   FAR PASCAL DeletePQ(HANDLE hPQ);
*   short  FAR PASCAL InsertPQ(HANDLE hPQ, short tag, short key);
*
* Assumptions:
* 1. The PQ array never exceeds 64KB segment size. Therefore, the routines
*    in this module are not concerned with crossing segment boundaries.
* 2. Also, GlobalRealloc() may return a different memory handle than the
*    original one after shrinking or expanding.
* 3. "-1" is reserved as an error flag (PQERROR). This implies that the
*    data stored in the PQ cannot be "-1" or 0xFFFF --- as seen in
*    in MinPQ() and ExtractPQ().
*
* History:
*   4/11/91  adopted this module from Windows GDI. (ZhanW)
*   4/11/91  fixed a bug in InsertPQ. (ZhanW)
*   11/14/91 added comments for the module and each function. (ZhanW)
\***********************************************************************/

//#include "gdimisc.h"
//#include "gdimacro.inc"
#include "generic.h"
#include "sort.h"


/**************************Public*Routine*******************************\
* HANDLE FAR PASCAL CreatePQ(entry)
* short   entry;
*
*	Create a PQ with "entry" number of elements and returns the memory
*	handle to the PQ.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

HANDLE FAR PASCAL CreatePQ(entry)
short   entry;
{
    HANDLE hPQ;
    PQ FAR * lpPQ;
    register short size;

    size = entry * sizeof(ENTRY) + sizeof(PQ);

    //if (!(hPQ = farGDIGlobalAlloc((long) size)))
    if (!(hPQ = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, (long) size)))
	return(PQERROR);

    //lpPQ = (PQ FAR * )GDIGLOBALLOCK(hPQ);
    lpPQ = (PQ FAR * )GlobalLock(hPQ);
    lpPQ->maxentry = entry;
    lpPQ->size     = size;
    lpPQ->index    = ROOT;
    lpPQ->start    = 
        lpPQ->lastkey  = 0;
    //GDIGLOBALUNLOCK(hPQ);
    GlobalUnlock(hPQ);

    return(hPQ);
}


/**************************Public*Routine*******************************\
* short   FAR PASCAL MinPQ(hPQ)
* HANDLE hPQ;
*
*	Return the data which is associated with the minimum key, without
*	altering the PQ in any way.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

short   FAR PASCAL MinPQ(hPQ)
HANDLE hPQ;
{
    return(GetMin(hPQ, TRUE));
}


/**************************Public*Routine*******************************\
* short   FAR PASCAL ExtractPQ(hPQ)
* HANDLE hPQ;
*
*	Return the data which is associated with the minimum key and
*	physically remove its entry from the PQ.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

short   FAR PASCAL ExtractPQ(hPQ)
HANDLE hPQ;
{
    return(GetMin(hPQ, FALSE));
}


/**************************Public*Routine*******************************\
* short   NEAR PASCAL  GetMin(hPQ, inquire)
* HANDLE hPQ;
* short   inquire;
*
*	Return the data which is associated with the minimum key and
*	if "inquire" is 0, remove this entry from the PQ. Otherwise,
*	do not alter the PQ.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

short   NEAR PASCAL  GetMin(hPQ, inquire)
HANDLE hPQ;
short	inquire;	// if 0, remove the min entry. Otherwise, don't.
{
    PQ FAR * pq;
    short   c, p, max, min;
    ENTRY temp;
    register ENTRY FAR * entry;

    //if (!(pq = (PQ FAR * ) GDIGLOBALLOCK(hPQ)))
    if (!(pq = (PQ FAR * ) GlobalLock(hPQ)))
	return(PQERROR);

    // check for the empty queue condition.
    if (pq->index - 1 < ROOT)
    {
	min = PQERROR;
        goto Exit;
    }

    entry = (ENTRY FAR * ) ((LPSTR)pq + START) + pq->start;

    min = entry[ROOT].tag;

    if (inquire)
        goto Exit;

    // go ahead to remove the first entry from the queue.
    if (--pq->index == ROOT)
    {
	// the queue has just become empty. Reset the header info.
        pq->start   = 
            pq->lastkey = 0;
    }
    else if (pq->lastkey != VERYLARGE)
	// the queue entries are in the completely sorted order.
	// Note that pq->index has decreased by 1. So (pq->start + pq->index)
	// remains constant, pointint to the next empty entry.
        pq->start++;
    else
    {
	// pq->index has decreased by 1. It's now pointing to the last entry.
	// Copy the last entry to the root and siff it down the heap.
        max = pq->index;
        entry[p = ROOT] = entry[max];

/* push down */
        for (; ; )
        {
            c = p << 1;

            if (c >= max)
                break;
            if (c + 1 < max && entry[c + 1].key < entry[c].key)
                c++;
            if (entry[c].key < entry[p].key)
            {
                temp = entry[c];
                entry[c] = entry[p];
                entry[p] = temp;
            }
            p = c;
        }
    }
Exit:
    //GDIGLOBALUNLOCK(hPQ);
    GlobalUnlock(hPQ);
    return(min);
}


/**************************Public*Routine*******************************\
* HANDLE  FAR PASCAL SizePQ(hPQ, entry)
* HANDLE hPQ;
* short   entry;
*
*	Expand or shrink the PQ by "entry" number of slots (negative value
*	for shrinking) and return the new queue handle. If any error
*	occurs, return NULL.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

HANDLE	FAR PASCAL SizePQ(hPQ, entry)
HANDLE hPQ;
short   entry;
{
    PQ FAR * lpPq;
    register short newentry;

    if (entry == 0)
	return hPQ;

/* invalid handle or entry smaller than current entry */
    //if (!(lpPq = (PQ FAR * ) GDIGLOBALLOCK(hPQ)))
    if (!(lpPq = (PQ FAR * ) GlobalLock(hPQ)))
	return NULL;

    newentry = lpPq->maxentry + entry;

    // prevent losing queue entries by mistake in the case of shrinking.
    if (newentry < lpPq->index)
	return NULL;

    lpPq->size =  sizeof(PQ) + sizeof(ENTRY) * newentry;
    lpPq->maxentry = newentry;

    //GDIGLOBALUNLOCK(hPQ);
    GlobalUnlock(hPQ);
    return GlobalReAlloc(hPQ, (long)lpPq->size, GMEM_MOVEABLE);

}


/**************************Public*Routine*******************************\
* void FAR PASCAL DeletePQ(hPQ)
* HANDLE hPQ;
*
*	Free the memory used by the given priority queue.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

void FAR PASCAL DeletePQ(hPQ)
HANDLE hPQ;
{
    GlobalFree(hPQ);
}


/**************************Public*Routine*******************************\
* short   FAR PASCAL InsertPQ(hPQ, tag, key)
* HANDLE hPQ;
* short   tag, key;
*
*	Insert a new entry <tag, key> into the given priority queue.
*	If any error (such as overflow) occurs, return PQERROR (-1).
*	Otherwise, return TRUE.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*   Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
*
*   Wed Aug 5, 1987 6:10:00p by Mitchell B. London [MitchL]
* Corrected typo in an inline expansion of the "swap" code which caused
* peculiar results in dotmatrix-portrait printouts.
\***********************************************************************/

short   FAR PASCAL InsertPQ(hPQ, tag, key)
HANDLE hPQ;
short   tag, key;
{
    PQ FAR * pq;
    ENTRY FAR * entry;
    ENTRY temp;
    short   c, p;

    //if (!(pq = (PQ FAR * ) GDIGLOBALLOCK(hPQ)))
    if (!(pq = (PQ FAR * ) GlobalLock(hPQ)))
	return(PQERROR);

    // check for the overflow condition. Note that the PQ array is 1-based.
    if (pq->index > pq->maxentry)
    {
	//GDIGLOBALUNLOCK(hPQ);
	GlobalUnlock(hPQ);
	return(PQERROR);
    }

    c = pq->index++;

    if (pq->start + pq->index > pq->maxentry)
    {
    // there are space at the beginning. Move the array forward.
        p = pq->start * sizeof(ENTRY);
	//copy((LPSTR) pq + START, (LPSTR) pq + START + p,  p);
	//Copy((LPSTR) pq + START, (LPSTR) pq + START + p,  p);
	Copy((LPSTR) pq + sizeof(PQ), (LPSTR) pq + sizeof(PQ) + p,
				 (pq->maxentry - pq->start) * sizeof(ENTRY));
        pq->start = 0;
    }

    // get to the fake beginning of the queue such that it's 0-based and
    // we can use C's array indexing directly.
    entry = (ENTRY FAR * ) ((LPSTR)pq + START) + pq->start;

    entry[c].key = key;
    entry[c].tag = tag;

    if (pq->lastkey <= key)
        pq->lastkey = key;
    else
    {
        pq->lastkey = VERYLARGE;

        for (; ; )
        {
            if (c == ROOT)
                break;
            p = c >> 1;
            if (entry[p].key <= entry[c].key)
                break;

/* swap entry[c] & entry[p]  (corrected 8/5/87 - MitchL) */
	
	    temp = entry[c];		/* was formerly: temp = entry[p] */
            entry[c] = entry[p];
            entry[p] = temp;
            c = p;
        }
    }
    //GDIGLOBALUNLOCK(hPQ);
    GlobalUnlock(hPQ);
    return(TRUE);
}
