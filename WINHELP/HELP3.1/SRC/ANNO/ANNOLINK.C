#define H_FS
#define H_MEM
#define H_ADDRESS
#define H_RC
#include <help.h>
#include "annopriv.h"


SZ PASCAL SzFromQMLA(QMLA qmla, SZ sz)
  {
  /* "FCID.OBJRG" */
  /* REVIEW: The second argument is an INT in Help 3.0 and Help 3.5 */

  CbSprintf(sz, "%ld!%d", VAFromQMLA(qmla).dword, OBJRGFromQMLA(qmla));
  return sz;
  }


HAPS PASCAL HapsInitHf( HF hf )

  {
  HAPS    haps;
  QAPS    qaps;

  haps = (HAPS) GhAlloc( 0, LSizeOf(APS));
  if( haps == hNil )
    return hNil;

  qaps = (QAPS) QLockGh( haps );
  if( qaps == NULL )
    {
    goto error_return;
    }

  qaps->wNumRecs = 0;
  UnlockGh( haps );

  if( !FFlushHfHaps( hf, haps ))
    {
    goto error_return;
    }

  return haps;

error_return:
  FreeGh( haps );
  return hNil;

  }

void PASCAL DestroyHaps( HAPS haps )

  {
  if( haps != hNil )
    FreeGh( haps );
  }

HAPS PASCAL HapsReadHf( HF hf )

  {

  HAPS  haps;
  HAPS  hapsNew;
  QAPS  qaps;
  LONG  lcaps;

  haps = GhAlloc( 0, LSizeOf(APS));
  if( haps == hNil )
    return hNil;

  qaps = (QAPS) QLockGh( haps );
  if( qaps == NULL )
    {
    FreeGh( haps );
    return hNil;
    }

  LSeekHf( hf, 0L, wFSSeekSet );

  /* read all the header information */
  if( LcbReadHf( hf, qaps, LSizeOf(qaps->wNumRecs)) != LSizeOf(qaps->wNumRecs))
    {
    goto error_return;
    }
  lcaps = LSizeOf(qaps->wNumRecs) + (LONG) qaps->wNumRecs * LSizeOf( LINK );

  UnlockGh( haps );

  if( lcaps > 0L )
    {
    if( (hapsNew = GhResize( haps, 0, lcaps )) == hNil )
      {
      goto error_freehaps;
      }

    qaps = (QAPS) QLockGh( haps = hapsNew );

    lcaps -= LSizeOf( qaps->wNumRecs );

    if( LcbReadHf( hf, (QV)&(qaps->link[0]), lcaps) != lcaps)
      {
      goto error_return;
      }
    }

  UnlockGh( haps );
  return haps;

error_return:
  UnlockGh( haps );
error_freehaps:
  FreeGh( haps );
  return hNil;

  }


BOOL PASCAL FFlushHfHaps( HF hf, HAPS haps )

  {
  QAPS    qaps;
  LONG    lcaps;

  qaps = (QAPS) QLockGh( haps );
  if( qaps == NULL )
    return fFalse;

  lcaps = LSizeOf( qaps->wNumRecs) + qaps->wNumRecs * LSizeOf( LINK );

  if( lcaps > 0L )
    {
    LSeekHf( hf, 0L, wFSSeekSet );
    if( LcbWriteHf( hf, qaps, lcaps) != lcaps )
      goto error_return;
    }

  UnlockGh( haps );
  return fTrue;

error_return:
  UnlockGh( haps );
  return fFalse;
  }

BOOL PASCAL FInsertLinkHaps( HAPS haps, QMLA qmla, HAPS FAR *qhapsNew )
  {

  QAPS   qaps;
  INT    iIndex;
  LONG   lcaps;

  *qhapsNew = haps;

  /* This lookup will return False for empty lists */
  if( FLookupHaps( haps, qmla, qNil, qNil, &iIndex ))
    {
    return fFalse;
    }
  /* Assume that iIndex == -1 to insert before first item */

  qaps = (QAPS) QLockGh( haps );
  if( qaps == NULL )
    return fFalse;

  if( qaps->wNumRecs >= wMaxNumAnnotations )
    {
    UnlockGh( haps );
    return fFalse;
    }

  lcaps = LSizeOf(qaps->wNumRecs) + (qaps->wNumRecs + 1) * LSizeOf(LINK);
  UnlockGh( haps );

  if( (*qhapsNew = GhResize( haps, 0, (ULONG) lcaps )) == hNil )
    {
    /* Assumes that the old stuff was left intact */
    *qhapsNew = haps;
    return fFalse;
    }

  qaps = (QAPS) QLockGh( haps = *qhapsNew );

  lcaps = (qaps->wNumRecs - 1 - iIndex) * LSizeOf(LINK);
  if( lcaps > 0L )
    {
    QvCopy( qaps->link + iIndex + 2, qaps->link + iIndex + 1, lcaps );
    }

  qaps->link[ iIndex + 1 ].mla = *qmla; /* iIndex == -1 for item before first */
  qaps->link[ iIndex + 1 ].lReserved = (LONG) 0;
  qaps->wNumRecs++;
  UnlockGh( haps );

  return fTrue;
  }

BOOL PASCAL FDeleteLinkHaps( HAPS haps, QMLA qmla, HAPS FAR *qhapsNew )
  {

  QAPS    qaps;
  INT     iIndex;
  LONG    lcaps;
  HAPS    hapsTemp;

  /*  This lookup will return False for empty lists */
  if( !FLookupHaps( haps, qmla, qNil, qNil, &iIndex ))
    {
    *qhapsNew = haps;
    return fFalse;
    }

  qaps = (QAPS) QLockGh( haps );
  if( qaps == NULL )
    return fFalse;

  qaps->wNumRecs--;
  lcaps = (qaps->wNumRecs - iIndex) * LSizeOf(LINK);

  if( lcaps > 0L )
    {
    QvCopy( qaps->link + iIndex, qaps->link + iIndex + 1, lcaps);
    }

  lcaps = LSizeOf(qaps->wNumRecs) + qaps->wNumRecs * LSizeOf(LINK);

  UnlockGh( haps );

  if( (hapsTemp = GhResize( haps, 0, (ULONG) lcaps )) != hNil )
    {
    *qhapsNew = hapsTemp;
    return fTrue;
    }
  else
    {
    *qhapsNew = haps;
    return fFalse;
    }
  }

BOOL PASCAL FLookupHaps(haps, qmla, qmlaPrev, qmlaNext, qi)
  HAPS  haps;
  QMLA  qmla;
  QMLA  qmlaPrev;
  QMLA  qmlaNext;
  QI    qi;
  {

  QAPS      qaps;
  WORD      wLow;
  WORD      wHigh;
  WORD      wMid;
  MLA       mlaMid;
  MLA       mlaCurr;

/* check that qiIndex gives correct insertion point */

  qaps = (QAPS) QLockGh( haps );  /* we check for NULL below */

  /*
   * Case #1: Empty list (or bogus haps)
   */

  if ( (qaps == NULL) || (qaps->wNumRecs == 0))
    {
    if( qmlaPrev != qNil )
      SetNilQMLA(qmlaPrev);
    if( qmlaNext != qNil )
      SetNilQMLA(qmlaNext);
    if( qi != qNil)
      *qi = -1;
    if( qaps != NULL )
      UnlockGh( haps );
    return fFalse;
    }

  wLow = 0;
  wHigh = qaps->wNumRecs - 1;

  /*
   * Case #2: Offset is at or after last link
   */

  mlaCurr = qaps->link[ wHigh ].mla;
  if( LCmpQMLA(qmla, &mlaCurr) >= (LONG) 0 )
    {
    if( qmlaPrev != qNil )
      *qmlaPrev = mlaCurr;
    if( qmlaNext != qNil )
      SetNilQMLA(qmlaNext);
    if( qi != qNil )
      *qi = (INT)wHigh;

    UnlockGh( haps );
    return (LCmpQMLA(qmla, &mlaCurr) == (LONG) 0);
    }

  mlaCurr = qaps->link[ wLow ].mla;

  /*
   * Case 3a: Offset is before first link
   */

  if (LCmpQMLA(qmla, &mlaCurr) < (LONG) 0)
    {
    if(qmlaPrev != qNil)
      SetNilQMLA(qmlaPrev);
    if(qmlaNext != qNil)
      *qmlaNext = mlaCurr;
    if(qi != qNil)
      *qi = -1;
    UnlockGh( haps );
    return fFalse;
    }

  /*
   * Case 3b: Offset is at first link. First is not last (see #2)
   */

  if ( LCmpQMLA( qmla, &mlaCurr ) == (LONG) 0)
    {
    if( qmlaPrev != qNil )
      *qmlaPrev = qaps->link[ wLow ].mla;
    if( qmlaNext != qNil )
      *qmlaNext = qaps->link[ wLow + 1 ].mla;
    if( qi != qNil )
      *qi = (INT) wLow;
    UnlockGh( haps );
    return fTrue;
    }

  /*
   * Case 4:  Somewhere in list
   */

  while(1)
    {

    wMid = (wLow + wHigh) / 2;
    mlaMid = qaps->link[ wMid ].mla;
    if (wHigh - wLow == 1)
      break;

    if ( LCmpQMLA(qmla, &mlaMid) >= (LONG) 0)
      wLow = wMid;
    else
      wHigh = wMid;
    }
  if( qmlaPrev != qNil )
    *qmlaPrev = mlaMid;
  if( qmlaNext != qNil )
    *qmlaNext = qaps->link[ wHigh ].mla;
  if( qi != qNil )
    *qi = (INT) wLow;

  UnlockGh( haps );
  return (LCmpQMLA(qmla, &mlaMid) == (LONG) 0);
  }

/*
 * Read/write routines for text files
 *
 * Note:  Current annotation size limit is MAXWORD bytes.
 */

BOOL PASCAL FReadTextHf( HF hf, QV qv, WORD wMax, WORD FAR *qwActual)
  {

  WORD    wcb;

  wcb = MIN(wMax,(WORD) LcbSizeHf( hf ));    /* Note the size restriction */
  *qwActual = wcb;

  LSeekHf( hf, 0L, wFSSeekSet );
  return( LcbReadHf( hf, qv, (LONG) wcb)  == (LONG) wcb );

  }

BOOL PASCAL FWriteTextHf( HF hf, QV qv, WORD wLen)
  {

  LSeekHf( hf, 0L, wFSSeekSet );
  return( LcbWriteHf( hf, qv, (LONG) wLen) == (LONG) wLen );

  }
