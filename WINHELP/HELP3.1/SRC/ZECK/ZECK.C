/*****************************************************************************
*                                                                            *
*  ZECK.C                                                                    *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  This module provides the interface between Help and the Zeck 				  *
*  compression stuff.  All routines exported beyond this directory			  *
*  are here.                                                                 *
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
*  Revision History:  Created 08/28/90 by t-SteveF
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
 -  ZeckInit        
 -
 *  Purpose:
 *    Gets called from inside compession only.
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

void ZeckInit( hfTopic, qbWriteBuf, cbWriteBuf )
HF  hfTopic;
QB  qbWriteBuf;
UINT  cbWriteBuf;
	{
   SetWriteBuf(hfTopic, qbWriteBuf, cbWriteBuf);
   if (!FAllocateGlobals(fTrue))    /* fTrue is Compressing */
      return((LONG)rcOutOfMemory);     
   }


/***************************************************************************
 *
 -  ZeckWriteTopic        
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

void ZeckWriteTopic( qbSrc, cbSrc, fFlags )
QB qbSrc;
UINT cbSrc;  
BYTE fFlags;
  {
  if ( (fFlags & fForceTogether) && FNearBlockEnd(cbSrc) )
                                        	// cbSrc could be off be 1
    {
    /* won't fit so put out fill until it goes to the next block */
    while( !FWriteByte(bFill) );
    }
  else
    {
    /* move fclPrevFCP along to current FCP */
    staPrevFCP = staCur;
    }

  SetNoCompress(fFlags & fForceNoCompress);
  SetReadBuf(qbSrc, cbSrc);
  Compress();
  }



/***************************************************************************
 *
 -  ZeckReadBlock        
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

void ZeckReadBlock( hfTopic, ulDiskBlock, qbDest )
HF hfTopic;
ULONG ulDiskBlock;
QB qbDest;
  {
  rgbBuffer[cbBLOCK_SIZE];
  ULONG ulAddress;

  ulAddress = ulDiskBlock << 11;  /* kludge, does it really work? */
  LSeekHf( hfTopic, ulAddress, wFSSeekSet );
  LcbReadHf( hfTopic, rgbBuffer, cbBLOCK_SIZE );
  SetReadBuf( rgbBuffer, cbBLOCK_SIZE );
  SetWriteBuf( qbDest );
  CbDecompress();
  }

/***************************************************************************
 *
 -  ZeckEnd        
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

void ZeckEnd()
  {
  UINT  cUnit;

    /* Find current unit number */
  cUnit = CUnitFromFMask(fMask);

  if (ibCodeBuf > 0)
      /* Empty rgbCodeBuf */
    {
    for (ib=0; ib<ibCodeBuf; ib++)
      cUnit = CWriteByteStraight(rgbCodeBuf[ibCodeBuf], cUnit);
    }

  if (ibStartBuf > 0)
      /* Empty rgbStartBuf */
    {
    for (ib=0; ib<ibStartBuf; ib++)
      cUnit = CWriteByteStraight(rgbStartBuf[ibStartBuf], cUnit);
    }
  else
      /* Empty what's left in qbRingBuf */
    {
    while (ibCharCur != ibStringCur)
      {
      cUnit = CWriteByteStraight(qbRingBuf[ibCharCur], cUnit);
      ibCharCur = ibCharCur+1 % cbBufMax;
      }
    } 
  FreeGlobals();
  }


/***************************************************************************
 *
 -  ZeckPatch        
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

void ZeckPatch()
  {
  Patch();
  }

