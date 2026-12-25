/****************************Module*Header******************************\
* Module Name: sort.c
*
*
*
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* A general description of how the module is used goes here.
*
* Additional information such as restrictions, limitations, or special
* algorithms used if they are externally visible or effect proper use
* of the module.
\***********************************************************************/

#include "gdimisc.h"
#include "gdimacro.inc"
#include "sort.h"


/**************************Public*Routine*******************************\
* HANDLE FAR PASCAL CreatePQ(entry)
* short   entry;
*
* (Short description of the procedure)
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
    REGISTER short size;

    size = entry * sizeof(ENTRY) + sizeof(PQ);

    if (!(hPQ = farGDIGlobalAlloc((long) size)))
	return(PQERROR);

    lpPQ = (PQ FAR * )GDIGLOBALLOCK(hPQ);
    lpPQ->maxentry = entry;
    lpPQ->size     = size;
    lpPQ->index    = ROOT;
    lpPQ->start    = 
        lpPQ->lastkey  = 0;
    GDIGLOBALUNLOCK(hPQ);

    return(hPQ);
}


/**************************Public*Routine*******************************\
* short   FAR PASCAL MinPQ(hPQ)
* HANDLE hPQ;
*
* (Short description of the procedure)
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
* (Short description of the procedure)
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
* (Short description of the procedure)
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
short   inquire;
{
    PQ FAR * pq;
    short   c, p, max, min;
    ENTRY temp;
    REGISTER ENTRY FAR * entry;

    if (!(pq = (PQ FAR * ) GDIGLOBALLOCK(hPQ)))
	return(PQERROR);

    if (pq->index - 1 < ROOT)
    {
	min = PQERROR;
        goto Exit;
    }

    entry = (ENTRY FAR * ) ((LPSTR)pq + START) + pq->start;

    min = entry[ROOT].tag;

    if (inquire)
        goto Exit;

    if (--pq->index == ROOT)
    {
        pq->start   = 
            pq->lastkey = 0;
    }
    else if (pq->lastkey != VERYLARGE)
        pq->start++;
    else
    {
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
    GDIGLOBALUNLOCK(hPQ);
    return(min);
}


/**************************Public*Routine*******************************\
* short   FAR PASCAL SizePQ(hPQ, entry)
* HANDLE hPQ;
* short   entry;
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

short   FAR PASCAL SizePQ(hPQ, entry)
HANDLE hPQ;
short   entry;
{
    PQ FAR * lpPq;
    REGISTER short newentry;

/* invalid handle or entry smaller than current entry */
    if (!(lpPq = (PQ FAR * ) GDIGLOBALLOCK(hPQ)))
	return(PQERROR);

    if (entry == 0)
    {
        GDIGLOBALUNLOCK(hPQ);
        return(lpPq->maxentry);
    }
    newentry = lpPq->maxentry + entry;

    if (newentry < lpPq->index)
	return(PQERROR);

    lpPq->size =  sizeof(PQ) + sizeof(ENTRY) * newentry;
    lpPq->maxentry = newentry;

    GDIGLOBALUNLOCK(hPQ);
    if (!GlobalReAlloc(hPQ, (long)lpPq->size, GMEM_MOVEABLE))
	return(PQERROR);

    return(newentry);
}


/**************************Public*Routine*******************************\
* void FAR PASCAL DeletePQ(hPQ)
* HANDLE hPQ;
*
* (Short description of the procedure)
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
* (Short description of the procedure)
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

    if (!(pq = (PQ FAR * ) GDIGLOBALLOCK(hPQ)))
	return(PQERROR);

    if (pq->index > pq->maxentry)
    {
        GDIGLOBALUNLOCK(hPQ);
	return(PQERROR);
    }

    c = pq->index++;

    if (pq->start + pq->index > pq->maxentry)
    {
        p = pq->start * sizeof(ENTRY);
        copy((LPSTR) pq + START, (LPSTR) pq + START + p,  p);
        pq->start = 0;
    }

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
    GDIGLOBALUNLOCK(hPQ);
    return(TRUE);
}
