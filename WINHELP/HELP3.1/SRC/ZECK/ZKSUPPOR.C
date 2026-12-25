/*****************************************************************************
*                                                                            *
*  ZKSUPPOR.C                                                                *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  This module contains functions that support the compressor and            *
*  decompressor routines.                                                    *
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
*                                                                            *
*  Released by Development:                                                  *
*                                                                         *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created 08/22/90 by t-SteveF
*
*****************************************************************************/

#include <help.h>
#include "zeck.h"
_subsystem( );

/*****************************************************************************
*                                                                            *
*                               Defines                                      *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                                Macros                                      *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                            Static Variables                                *
*                                                                            *
*****************************************************************************/

static  QB     qbReadCur;  
static  QB     qbReadMax;
static  HF     hfTopic;
static  QB     qbWrite;
static  QB     qbWriteCur;
static  QB     qbWriteMax;
static  QB     qbPutCur;

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

/***************************************************************************
 *
 -  Name:        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

UINT CUnitFromFMask(fMask)
BYTE  fMask;
  {
  UINT cUnit;

  for (cUnit=0; (fMask>>=1)!=0; cUnit++);  // cbUnit is log2(fMask)
  return(cUnit);
  }


/***************************************************************************
 *
 -  Name:        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

TFA TFAFromAddrInfo(lcbDiskBlock, dbOffsetToFlagByte, fMaskCur)
LONG  lcbDiskBlock;
UINT  dbOffsetToFlagByte;
BYTE  fMaskCur;
  {
  TFA   tfa;
  UINT  cUnit;

  cUnit = CUnitFromFMask(fMaskCur);

  tfa = ((LONG) lcbDiskBlock<<21) + ((LONG) dbOffsetToFlagByte<<3)
                                  + ((LONG) cUnit);
  return(tfa);
  }


/***************************************************************************
 *
 -  FNearEndOfBlock        
 -
 *  Purpose:
 *    Determine whether the TopicBlock buffer is almost full.  Almost
 *  means within 2 bytes of the end.
 *
 *  Arguments:
 *    UINT cb - offset past the current offset into the write buffer
 *
 *  Returns:
 *    BOOL
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *    This is used to make sure that if there is only one byte left that
 *  the block is ended in fear of getting a two byte unit next.
 *
 ***************************************************************************/

BOOL FNearEndOfBlock(cb)
UINT  cb;
  {
  QB qb;

  qb = qbWriteCur + cb;
  /* essentially if zero or one byte left in buffer */
  if (qb < qbWriteMax - 1)
    return(fFalse);

  return(fTrue);
  }


/***************************************************************************
 *
 -  FAtEndOfBlock        
 -
 *  Purpose:
 *    Determine whether the TopicBlock buffer is full
 *
 *  Returns:
 *    BOOL
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

BOOL FAtEndOfBlock()
  {
  if (qbWriteCur == qbWriteMax)
    return(fTrue);

  return(fFalse);
  }


/***************************************************************************
 *
 -  Name:        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

void SetReadBuf(qb, cb)
QB qb;
UINT cb;
  {
  qbReadCur = qb;
  qbReadMax = qb + cb;
  }


/***************************************************************************
 *
 -  Name:        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

BOOL FReadByte(pb)
PB  pb;
  {
  if (qbReadCur == qbReadMax) 
    return(fFalse);

  fNoCompressFlags <<= 1;
  if (FNoCompress())
    fNoCompressFlags |= 1;

  *pb = *qbReadCur++;
  return(fTrue);
  }


/***************************************************************************
 *
 -  Name:        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

void SetWriteBuf(hf, qb, cb)
HF hf;
QB qb;
UINT cb;
  {
  hfTopic = hf;
  qbWrite = qb;
  qbWriteCur = qb;
  qbWriteMax = qb + cb;
  }


/***************************************************************************
 *
 -  Name:        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *    Whether of not a block was written
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

BOOL FWriteByte(b)
BYTE  b;
  {
  UINT cb;

  *qbWriteCur++ = b;
  if (qbWriteCur == qbWriteMax)
    {
    cb = qbWriteMax - qbWrite;
    if ( LcbWriteHf( hfTopic, qbWrite, cb ) != (LONG) cb )
      VCheckFSError();
    qbWriteCur = qbWrite;
    return(fTrue);
    }
  return(fFalse);
  }


/***************************************************************************
 *
 -  Name:        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

UINT CWriteByteStraight(b, cUnit)
BYTE  b;
UINT  cUnit;
  {
  if (FAtEndOfBlock())
    AdvanceToNextBlock();   /* this doesn't exist */

  if (cUnit++ >= cUnitMax)
    {
    cUnit = 0;
    FWriteByte(0xff);  /* set next flag byte to all no match */
    if (FAtEndOfBlock())
      {
      AdvanceToNextBlock();     /* this doesn't exist */
      FWriteByte(0xff);  /* set first flag byte to all no match */
      }
    }

  FWriteByte(b);

  return(cUnit);
  }


/***************************************************************************
 *
 -  Name:        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

void SetPutBuf(qb)
QB qb;
  {
  qbPutCur = qb;
  }


/***************************************************************************
 *
 -  Name:        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

void PutByte(b)
BYTE b;
  {
  *qbPutCur++ = b;
  }


/***************************************************************************
 *
 -  FAllocateGlobals        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *    qndRoots and qndNodes are only needed when compressing, so they 
 *  are only allocated if fCompressing is fTrue.
 *
 ***************************************************************************/

BOOL  FAllocateGlobals(fCompressing)
BOOL fCompressing;
  {
  if (fCompressing)
    {
    qndNodes = qNil; 
    if ((ghNodes = GhAlloc((cbBufMax + 1) * sizeof(ND))) != hNil)
      qndNodes = (QND)(QLockGh(ghNodes));

    qndRoots = qNil; 
    if ((ghRoots = GhAlloc(256 * sizeof(ND))) != hNil)
      qndRoots = (QND)(QLockGh(ghRoots));

    if (qndNodes == qNil || qndRoots == qNil)
      {
      FreeGlobals();
      return(fFalse);
      }
    }

  qbRingBuf = qNil; 
  if ((ghRingBuf = GhAlloc((cbBufMax+cbStrMax-1) * sizeof(BYTE))) != hNil)
    qbRingBuf = (QB)(QLockGh(ghRingBuf));
  if (qbRingBuf == qNil)
    {
    FreeGlobals();
    return(fFalse);
    }

  return(fTrue);
}


/***************************************************************************
 *
 -  FreeGlobals        
 -
 *  Purpose:
 *
 *  Arguments:
 *
 *  Returns:
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

void FreeGlobals()
{
  if (qndNodes != qNil)
    {
    UnlockGh(ghNodes);
    qndNodes = qNil;
    }
  if (qndRoots != qNil)
    {
    UnlockGh(ghRoots);
    qndRoots = qNil;
    }
  if (qbRingBuf != qNil)
    {
    UnlockGh(ghRingBuf);
    qbRingBuf = qNil;
    }

  if (ghNodes != hNil)
    FreeGh(ghNodes);
  if (ghRoots != hNil)
    FreeGh(ghRoots);
  if (ghRingBuf != hNil)
    FreeGh(ghRingBuf);
  ghNodes = hNil;
  ghRoots = hNil;
  ghRingBuf = hNil;
  }

