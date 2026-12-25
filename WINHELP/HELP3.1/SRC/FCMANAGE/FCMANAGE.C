#define RAWHIDE
/*****************************************************************************
*                                                                            *
*  FCMANAGE.C                                                                *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent:  The Full Contextc Manger is the access layer between      *
*                  the file and it associated format and the run-time text   *
*                  structure.  It purpose is to parse out full context       *
*                  points from file and pass handles to blocks of memory     *
*                  containing full-contexts.                                 *
*                                                                            *
******************************************************************************
*                                                                            *
*  Testing Notes                                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Current Owner:  Robert Bunney                                             *
*                                                                            *
******************************************************************************
*                                                                            *
*  Released by Development:     (date)                                       *
*                                                                            *
*****************************************************************************/

#define H_FS
#define H_MEM
#define H_ASSERT
#define H_FCM
#define H_OBJECTS
#define H_FRCONV
#define H_COMPRESS
#include <help.h>
#include "fcpriv.h"

_subsystem(FCMANAGE);


/*****************************************************************************
*                                                                            *
*                               Typedefs                                     *
*                                                                            *
*****************************************************************************/

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

/*******************
 *
 - Name:       VaFromHfc
 -
 * Purpose:    Returns the address of a particular full context.
 *
 * Arguments:  hfc    - Handle to a full context
 *
 * Returns:    -1L if an error is encounterd, vaBEYOND_TOPIC if the current
 *             full context is not withing the topic, or the actual offset.
 *
 * Method:     Gets value from structure stored at base of handle data
 *
 ******************/
VA   FAR PASCAL VaFromHfc(HFC hfc)
  {
  VA vaRet;

  ValidateF(hfc);

  vaRet = ((QFCINFO)QLockGh(hfc))->vaCurr;
  UnlockGh(hfc);
  return vaRet;
  }

/*******************
 *
 - Name:       HfcNextPrevHfc
 -
 * Purpose:    Return the next or previous full context in the help file.
 *
 * Arguments:  hfc    - Handle to some full context in the file
 *             fDir   - direction - next FC if fTrue, previous if fFalse.
 *             vaMarkTop - the first FC in this layout.
 *             vaMarkBottom - the first FC in the next layout.
 *
 * Returns:    FCNULL if at the end/beginning of the topic
 *
 * Notes:      HfcNextHfc() and HfcPrevHfc() are macros calling this function.
 *
 ******************/

_public HFC FAR PASCAL HfcNextPrevHfc(hfc, fNext, qde, qwErr,
 vaMarkTop, vaMarkBottom)
HFC  hfc;
BOOL fNext;
QDE  qde;
QW   qwErr;
VA   vaMarkTop;
VA   vaMarkBottom;
  {
  VA va;
  QFCINFO qfcinfo;
  QB qb;
  MOBJ mobj;
  INT bType;
  HPHR hphr;

  *qwErr = wERRS_NO;

  qfcinfo = (QFCINFO)QLockGh(hfc);

  Assert(qfcinfo->vaCurr.dword != vaNil);
  if (qfcinfo->vaCurr.dword  == vaMarkTop.dword && !fNext)
    {
    *qwErr = wERRS_FCEndOfTopic;
    UnlockGh(hfc);
    return FCNULL;
    }
  va = (fNext) ? qfcinfo->vaNext : qfcinfo->vaPrev;
  if (va.dword == vaMarkBottom.dword && fNext)
    {
    *qwErr = wERRS_FCEndOfTopic;
    UnlockGh(hfc);
    return FCNULL;
    }

  hphr = qfcinfo->hphr;
  UnlockGh(hfc);


  /* (kevynct)
   *  Note!  The caller is responsible for freeing the old FC.
   */
  if ((hfc = HfcCreate(qde, va, hphr, qwErr)) == FCNULL)
    {
    return FCNULL;
    }

  qb = (QB)QobjLockHfc(hfc);
  CbUnpackMOBJ((QMOBJ)&mobj, qb);
#ifdef MAGIC
  AssertF(mobj.bMagic == bMagicMOBJ);
#endif
  bType = mobj.bType;
  UnlockHfc(hfc);

  if (bType == bTypeTopic)
    {
    FreeHfc(hfc);
    *qwErr = wERRS_FCEndOfTopic;
    return FCNULL;
    }

  return hfc;
  }

#ifdef OLD      // no longer works w/ VAs, was never used anyway -Tom.
#ifdef RAWHIDE

/***************************************************************************
 *
 -  Name:     VaTextHfc
 -
 *  Purpose   Returns va of the text in passed FC.
 *
 *  Arguments hfc: handle to a full context to get text address from.
 *
 *  Returns   virtual address of text.
 *
 ***************************************************************************/

_public VA FAR PASCAL LdTextHfc(hfc)
HFC hfc;
{
  QB qb;
  VA va;

  qb = (QB) QLockGh(hfc);
  va.bf.blknum = ((QFCINFO)qb)->vaText.bf.blknum;
  va.bf.byteoff = ((QFCINFO)qb)->vaText.bf.byteoff + sizeof(MFCP) - sizeof(FCINFO);
  UnlockGh(hfc);

  return va;
}
#endif
#endif

/*******************
 *
 - Name:     284 QchLockHfc
 -
 * Purpose:    Gets the pointer to the acutal text of a full context
 *
 * Arguments:  hfc    - Handle to a full context
 *
 * Returns:    Pointer to an object, FCNULL indicates
 *             an error.
 *
 * +++
 *
 * Method:     Locks handle and returns pointer + size of full context
 *             information at base of handle data.
 *
 ******************/

_public QB FAR PASCAL QobjLockHfc(hfc)
HFC hfc;
  {
  LPSTR qch;

  ValidateF(hfc);

  if (hfc == FCNULL)                    /* Bad handle                       */
    return FCNULL;

  qch = (LPSTR)QLockGh(hfc);
  qch += sizeof(FCINFO);                /* Index past structure to data     */

  return qch;
  }


/*******************
 *
 - Name:       UnlockHfc
 -
 * Purpose:    Unlocks a full contents handle
 *
 * Arguments:  hfc    - Handle to the help file
 *
 * Returns:    Nothing.
 *
 * Method:     Uses Unlocks from the underlying memory management
 *             system.
 *
 ******************/

_public VOID FAR PASCAL UnlockHfc(hfc)
HFC hfc;
  {
  ValidateF(hfc);
  UnlockGh(hfc);
  }


/*******************
*
- Name:       FreeHfc
-
* Purpose:    Frees a full contents handle
*
* Arguments:  hfc    - Handle to the help file
*
* Returns:    Nothing.
*
* Method:     Uses Free from the underlying memory management
*             system.
*
******************/


_public VOID FAR PASCAL FreeHfc(hfc)
HFC hfc;
  {
  ValidateF(hfc);
  FreeGh(hfc);
  }


/*******************
 *
 - Name:       CbDiskHfc
 -
 * Purpose:    Gets the disk size of an HFC
 *
 * Arguments:  hfc - Handle to a full context
 *
 * Returns:    Size of compressed file.
 *
 ******************/

_public LONG FAR PASCAL CbDiskHfc(hfc)
#ifdef SCROLL_TUNE
#pragma alloc_text(SCROLLER_TEXT, CbDiskHfc)
#endif
HFC hfc;
  {
  LONG cRet;

  AssertF(hfc != hNil);

  cRet = (LONG)((QFCINFO)QLockGh(hfc))->lcbDisk;
  UnlockGh(hfc);
  return cRet;
  }



/*******************
 *
 - Name:       CbUncompressedHfc
 -
 * Purpose:    Gets uncompressed size of an HFC
 *
 * Arguments:  hfc - Handle to a full context
 *
 * Returns:    Size of uncompressed FC.
 *
 ******************/

_public LONG FAR PASCAL CbTextHfc(hfc)
HFC hfc;
  {
  LONG cRet;

  AssertF(hfc != hNil);

  cRet = (LONG)((QFCINFO)QLockGh(hfc))->lcbText;
  UnlockGh(hfc);
  return cRet;
  }

COBJRG PASCAL CobjrgFromHfc(hfc)
HFC  hfc;
  {
  COBJRG cobjrg;

  AssertF(hfc != hNil);
  cobjrg = (COBJRG)((QFCINFO)QLockGh(hfc))->cobjrgP;
  UnlockGh(hfc);
  return cobjrg;
  }
