/*****************************************************************************
*                                                                            *
*  ZKDECO.C                                                                  *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  This module decompresses files that have been compressed using the      *
*  the compression routine in ZKCOMP.C                                       *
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
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*
*  Revision History:  Created 08/22/90 by t-stevef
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

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/


/***************************************************************************
 *
 -  CbDecompress        
 -
 *  Purpose:
 *    Decompresses blocks compressed by Compress()
 *
 *  Arguments:
 *
 *  Returns:
 *    Size of uncompressed block
 *
 *  Globals Used:
 *    QB qbRingBuf
 *
 *  +++
 *
 *  Notes:
 *    This decompression algorithm is based on an algorithm written by
 *  Steve Zeck and which we acquired through BillHu.  It has been altered
 *  so that it produces fixed-size compressed blocks.  Original sources
 *  can be found in \\luau\slmro!src\compress\zk1.
 *
 ***************************************************************************/

UINT CbDecompress()
  {
  UINT    ib, cb, ibStart, ibBufCur;
  BYTE    b;
  WORD    fFlags;
  UINT    cbOut;

  if (!FAllocateGlobals(fFalse))
    return((LONG)rcOutOfMemory);	  /* how should this be handled??? */

  _fmemset(qbRingBuf, ' ', cbBufMax - cbStrMax);
  ibBufCur = cbBufMax - cbStrMax;
  fFlags = 0;
  cbOut = 0;

  while (fTrue)	 /* loop until failure reading */
    {
    if (!FReadByte(&b))
      break;

      /* high order byte counts the # bits used in the low order byte */
    if (((fFlags >>= 1) & 0x100) == 0)
      {
      fFlags = b | 0xff00; /* set bit mask describing the next 8 bytes */
      if (!FReadByte(&b))
        break;
      }

    if (fFlags & 1)
      {
        /* just store the literal character into the buffer */
      PutByte(b);
      cbOut++;
      qbRingBuf[ibBufCur++] = b;
      ibBufCur %= cbBufMax - 1;
      }
    else
      {
        /* extract the buffer offset and count to unpack */
      if (!FReadByte(&cb))
        break;

      ibStart = (cb & 0xf0) << 4 | b;
      cb      = (cb & 0x0f) + cbIndex;

      for (ib = 0; ib <= cb; ib++)
        {
        b = qbRingBuf[(ibStart + ib) % (cbBufMax - 1)];
        PutByte(b);
        cbOut++;
        qbRingBuf[ibBufCur++] = b;
        ibBufCur %= cbBufMax - 1;
        }
      }
    }

  FreeGlobals();
  return(cbOut);
  }
