/*****************************************************************************
*                                                                            *
*  ZKPATCH.C                                                                 *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  This module contains routines which allow back patching and which do 	  *
*  back patching in a "zecked" topic file                                    *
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

static  BOOL  fNoCompress;
static  QFTA  qftaPatch = qNil;  /* will probably need more than one */

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/


/***************************************************************************
 *
 -  CbNoCompressAdjust        
 -
 *  Purpose:
 *    Adjusts cbMatchCur so that there is no character in iMatchCur that
 *  is a forced non-compress character.
 *    Also checks (you might have to do this Larry) to make sure that
 *  a match doesn't include one of these non-compress bytes
 *
 *  Arguments:
 *    none
 *
 *  Returns:
 *    UINT cbMatchCur - adjusted value of the global
 *
 *  Globals Used:
 *    UINT cbMatchCur
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

UINT CbNoCompressAdjust()
  {
/*

  UINT  cb;
  LONG  fFlags = fNoCompressFlags;

  if (cbMatchCur > cbIndex)
    {
    fFlags <<= cbIndex;
    for (cb=cbIndex+1; cb<=cbMatchCur; fFlags<<=1, cb++)
      if (fFlags & fForceNow) 
        break;
    cbMatchCur = --cb;
    }

*/

  return(cbMatchCur);
  }
    

/***************************************************************************
 *
 -  MarkNoCompress        
 -
 *  Purpose:
 *    When a non-compress byte is finally output if it's location is 
 *  needed for back patching then it's location is put in whatever 
 *  qtfaPatch has been set to point to.
 *
 *  Arguments:
 *    LONG lcbDiskBlock
 *    UINT dbOffsetToFlagByte
 *    BYTE fMaskCur
 *
 *  Returns:
 *    nothing
 *
 *  Globals Used:
 *    QTFA qtfaPatch
 *
 *  +++
 *
 *  Notes:
 *    If two distinct non-compress blocks are encountered within 
 *  cbStrMax (18) bytes of each other then this will fail.
 *
 ***************************************************************************/

void MarkNoCompress(lcbDiskBlock, dbOffsetToFlagByte, fMaskCur)
LONG  lcbDiskBlock;
UINT  dbOffsetToFlagByte;
BYTE  fMaskCur;
  {
/*

  TFA  tfa;

  if (qtfaPatch == qNil)
    return;  /* location not needed for back patching */

  tfa = TFAFromAddrInfo(lcbDiskBlock, dbOffsetToFlagByte, fMaskCur);
   
      /* For now just have one memory location */
  *qtfa = tfa;

*/
  }


/***************************************************************************
 *
 -  SetNoCompress        
 -
 *  Purpose:
 *
 *  Arguments:
 *    none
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

void SetNoCompress( f )
BOOL f;
  {
  fNoCompress = f;
  }


/***************************************************************************
 *
 -  FNoCompress        
 -
 *  Purpose:
 *    Returns fTrue if current byte is a forced non-compress byte.
 *
 *  Arguments:
 *    none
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

BOOL FNoCompress()
  {
  return(fNoCompress);
  }
 

 /*
**
** Some useful(?) utilities for TFA's
** I thought I might as well put them here.  Enjoy. 
**
*/
ULONG UlOffsetFromTFA( tfa )
TFA tfa;
  {
  /* this should use defined values!!! */
  return( (ULONG) (tfa>>3) | 0x07ff );
  }


UINT CUnitFromTFA( tfa )
TFA tfa;
  {
  /* this should use defined values!!! */
  return( (UINT) (tfa | 0x07) );
  }


/* ONLY FOR NOW!!! */
FCL FclFromTFA( tfa )
TFA tfa;
  {
  /* this should use defined values!!! */
  return( (FCL) (tfa>>3) );
  }


