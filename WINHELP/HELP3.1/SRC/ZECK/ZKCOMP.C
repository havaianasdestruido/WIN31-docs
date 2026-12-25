/*****************************************************************************
*                                                                            *
*  ZKCOMP.C                                                                  *
*                                                                            *
*  Copyright (C) Microsoft Corporation 1990.                                 *
*  All Rights reserved.                                                      *
*                                                                            *
******************************************************************************
*                                                                            *
*  Module Intent                                                             *
*                                                                            *
*  This module contains procedures involved in Zeck compression.             *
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

#define  FStartBufFull()   (ibStartBuf == cbStrMax)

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

static UINT cbReadCur = 0;

/*****************************************************************************
*                                                                            *
*                               Prototypes                                   *
*                                                                            *
*****************************************************************************/

void  InitTree();
void  TreeSetup();
void  DeleteNode( UINT );
void  InsertNode( UINT );




/***************************************************************************
 *
 -  Compress        
 -
 *  Purpose:
 *    Compress a given block using Zeck's algorithm. 
 *
 *  Arguments:
 *
 *  Returns:
 *    nothing
 *
 *  Globals Used:
 *
 *  +++
 *
 *  Notes:
 *      This compression algorithm is based on an algorithm written by
 *  Steve Zeck and which we acquired through BillHu.  It has been altered
 *  so that it produces fixed-size compressed blocks.  Original sources
 *  can be found in \\luau\slmro!src\compress\zk1.
 *    
 *    rgbCodeBuf[1..16] saves eight units of code, and
 *  rgbCodeBuf[0] works as eight flags, "1" representing that the unit
 *  is an unencoded letter (1 byte), "0" a position-and-length pair
 *  (2 bytes).  Thus, eight units require at most 16 bytes of code.
 *
 ***************************************************************************/
  
void Compress()
  {
  UINT     cb, ib, cbMatchLast;
  BYTE     b;
  LONG     fForceNow;


    /* Loop until returns by read failure */
  do {

    if (!FStartBufFull())	  // if previous failure then must have been here
      {    /* Just buffer the input until there's enough */
      if (!FReadByte(&b))
        return;
      rgbStartBuf[ibStartBuf++] = b;

      if (FStartBufFull()) 
        {
        TreeSetup();    /* sets cbMatchCur and iMatchCur */
        cbReadCur = 0;
        }
      else
        continue;  /* back to the do loop */
      }

    else			// previous read failure must have occurred here
      {
        /* Update the tree, cbMatchCur and ibMatchCur */
      for ( ; cbReadCur<cbMatchLast, cbReadCur++)   
        {                  
        if (!FReadByte(&b))
          return;
 
        DeleteNode(ibStringCur);      /* Delete old strings and */
        qbRingBuf[ibStringCur] = b;        /* read new bytes */

          /* If the position is near the end of buffer, extend the
          ** buffer to make string comparison easier.
          */
        if (ibStringCur < cbStrMax - 1)
          qbRingBuf[ibStringCur + cbBufMax] = b;
		 
          /* ring buffer, increment the position modulo N. */
        ibStringCur = ibStringCur+1 % cbBufMax;
        ibCharCur = ibCharCur+1 % cbBufMax;
		           /* Register the string in qbRingBuf[r..r+cbStrMax-1] */
        InsertNode(ibCharCur);
        }

      cbReadCur = 0;
		}

      /* Put the appropriate output in rgbCodeBuf */
    cbMatchCur = CbNoCompressAdjust();
    if (cbMatchCur <= cbIndex)
      {  /* Send one byte */
      cbMatchCur = 1;
      if (FNoCompress())
        MarkNoCompress(lcbDiskBlock, qbDestCur-qbDest, fMask);
      rgbCodeBuf[ibCodeBuf++] = qbRingBuf[ibCharCur];
      }
    else
      {   /* Send position and length pair */
      rgbCodeBuf[0] ^= fMask;      // Turn off appropriate flag bit 
      rgbCodeBuf[ibCodeBuf++] = (BYTE)iMatchCur;
      rgbCodeBuf[ibCodeBuf++] = (BYTE)((iMatchCur >> 4 & 0xf0) |
                                         (cbMatchCur - (cbIndex + 1)));
      }


      /* Write out rgbCodeBuf if necessary */
    if ( ((fMask <<= 1) == 0) || FNearEndOfBlock(ibCodeBuf) )
      {
        /* Write at most 8 units of code together */
      for (ib=0; ib<ibCodeBuf; ib++)
        FWriteByte(rgbCodeBuf[ib]);

      rgbCodeBuf[0] = (BYTE) 0xff;   /* assume flags set to no match */
      ibCodeBuf = fMask = 1;
      }
    cbMatchLast = cbMatchCur;


      /* Finish up with block, put leftover bytes back in StartBuf */
    if (FNearEndOfBlock(1))
      {
      while (!FAtEndOfBlock())
        FWriteByte(bFill);
      for (cb=0; cb<cbMatchLast, cb++)
        ibCharCur = ibCharCur+1 % cbBufMax;
      for (ibStartBuf=0; cb<cbStrMax; ibStartBuf++, cb++)
        {
        rgbStartBuf[ibStartBuf] = qbRingBuf[ibCharCur];
        ibCharCur = ibCharCur+1 % cbBufMax;
        }
      }

    }  /* loop until returns by read failure */

  }


/***************************************************************************
 *
 -  InitTree        
 -
 *  Purpose:
 *    Initialize the tree used in the compression
 *
 *  Globals Used:
 *    QND qndNodes,  QND qndRoots,  QB qbRingBuf 
 *
 *  +++
 *
 *  Notes:
 *    For i = 0 to cbBufMax - 1, Right[i] and Left[i] will be the right and
 *  left children of node i.  These nodes need not be initialized.
 *  Also, Par[i] is the parent of node i.  These are initialized to ndNil
 *  For i = 0 to 255, RingBuf[cbBufMax + i + 1] is the root of the tree
 *  for strings that begin with character i.  These are initialized
 *  to ndNil.  Note there are 256 trees.
 *
 ***************************************************************************/

void InitTree()
  {
  UINT   i;

  for (i = 0; i < cbBufMax; i++) 
    {
    qndNodes[i].qbRingBuf = &qbRingBuf[i];
    qndNodes[i].qndPar = &ndNil;
    }

  for (i = 0; i < 256; i++)
    qndRoots[i].qndRight = &ndNil;
  }


/***************************************************************************
 *
 -  TreeSetup        
 -
 *  Purpose:
 *    Inserts the first cbStrMax bytes (in StartBuf) into the tree
 *  thus setting the tree up for compression.
 *
 *  Globals Used:
 *    CHAR rgbStartBuf[]
 *    CHAR rgbCodeBuf[],  UINT ibCodeBuf
 *    QB qbRingBuf,  UINT ibCharCur,  UINT ibStringCur
 *    BYTE fMask
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

void TreeSetup()
  {
  InitTree();

  rgbCodeBuf[0] = (BYTE) 0xff;
  ibCodeBuf = fMask = 1;

    /* Clear the buffer with any character that will appear often. */
  ibStringCur = 0;
  _fmemset(qbRingBuf, ' ', (ibCharCur = cbBufMax - cbStrMax));

    /* Copy rgbStartBuf into the last cbStrMax bytes of the buffer */
  for (cb=0; cb<cbStrMax; cb++)   
    qbRingBuf[ibCharCur + cb] = rgbStartBuf[cb];

    /* Insert the cbStrMax strings,
    ** each of which begins with one or more 'space' characters.  Note
    ** the order in which these strings are inserted.  This way,
    ** degenerate trees will be less likely to occur.
    */
  for (cb = 1; cb <= cbStrMax; cb++)
    InsertNode(ibCharCur - cb);

    /* Finally, insert the whole string just read.  The
    ** global variables cbMatchCur and iMatchCur are set.
    */
  InsertNode(ibCharCur);
  }


/***************************************************************************
 *
 -  DeleteNode        
 -
 *  Purpose:
 *    Delete a specified node from the tree
 *
 *  Arguments:
 *    UINT ind - index of the node to delete
 *
 *  Returns:
 *    nothing
 *
 *  Globals Used:
 *    QND qndNodes
 *
 *  +++
 *
 *  Notes:
 *
 ***************************************************************************/

void DeleteNode(ind)
UINT  ind;
  {
  QND  qndDel = &qndNodes[ind];
  QND  qnd;
    
  if (qndDel->qndPar == &ndNil)
    return;                              /* not in tree */

    // if the node is a leaf, the insert ND is easy
  if (qndDel->qndRight == &ndNil)
    qnd = qndDel->qndLeft;
  else if (qndDel->qndLeft == &ndNil)
    qnd = qndDel->qndRight;
  else                      // node to be deleted is an interior node
    {
    qnd = qndDel->qndLeft;

    if (qnd->qndRight != &ndNil)
      {
      do  {
        qnd = qnd->qndRight;
        } while (qnd->qndRight != &ndNil);

      qnd->qndPar->qndRight = qnd->qndLeft;
      qnd->qndLeft->qndPar = qnd->qndPar;

      qnd->qndLeft = qndDel->qndLeft;

      qndDel->qndLeft->qndPar = qnd;
      }
    qnd->qndRight = qndDel->qndRight;
    qndDel->qndRight->qndPar = qnd;
    }
  qnd->qndPar = qndDel->qndPar;

    // set the right/left pointer to parent node to new current
  if (qndDel->qndPar->qndRight == qndDel)
    qndDel->qndPar->qndRight = qnd;
  else
    qndDel->qndPar->qndLeft = qnd;

  qndDel->qndPar = &ndNil;
  }


/***************************************************************************
 *
 -  InsertNode        
 -
 *  Purpose:
 *    Inserts string of length cbStrMax, qbRingBuf[r..r+cbStrMax-1], into one of
 *  the trees (qndRoots[*iString]'th tree) and returns the longest-match
 *  position and length via the global variables iMatchCur and cbMatchCur.
 *  If cbMatchCur = cbStrMax, then removes the old node in favor of the new
 *  one, because the old one will be deleted sooner.
 *
 *  Arguments:
 *    UINT iString -  index in qbRingBuf of the string to insert
 *
 *  Returns:
 *    nothing
 *
 *  Globals Used:
 *    QND qndNodes,  QND qndRoots,  QB qbRingBuf
 *    UINT iMatchCur - index in qbRingBuf of longest match
 *    UINT cbMatchCur - length of longest match
 *              
 *  +++
 *
 *  Notes:
 *    There is a one to one relationship with the i'th position in the
 *  qbRingBuf and the i'th position in the qndNodes.
 *
 ***************************************************************************/

void InsertNode(iString)
UINT  iString;
  {
  QND      qnd;
  QND      qndNew;
  INT      fComp;      /* must be signed */
  UINT     cbMatchND;
  QB       qbKey;
        
  qbKey =  &qbRingBuf[iString];
  qnd =    &qndRoots[*qbKey];  // start with tree index by first in string
  qndNew = &qndNodes[iString];

  qndNew->qndLeft = qndNew->qndRight = &ndNil;
  cbMatchCur = 0;
  goto first;

  do {
      // Follow the tree down to the leaves depending on the result
      // of the last string compare.  When you come the a leaf in the
      // tree, you are done and insert the node.
    if (fComp >= 0)
      {
first:
      if (qnd->qndRight != &ndNil)
        qnd = qnd->qndRight;
      else
        {
        qnd->qndRight = qndNew;
        qndNew->qndPar = qnd;
        return;
        }
      }
    else
      {
      if (qnd->qndLeft != &ndNil)
        qnd = qnd->qndLeft;
      else
        {
        qnd->qndLeft = qndNew;
        qndNew->qndPar = qnd;
        return;
        }
      }

      // compare the string at the current node with the string
      // that we are looking for.
    for (cbMatchND = 1; cbMatchND < cbStrMax; cbMatchND++)
      if ((fComp = qbKey[cbMatchND] - qnd->qbRingBuf[cbMatchND]) != 0)
        break;

      // if the length of the matched string is greater then the
      // current, make the iMatchCur point the qnd
    if (cbMatchND > cbMatchCur)
      {
      iMatchCur = qnd - qndNodes;
      cbMatchCur = cbMatchND;
      }

      // Search for strings while a less then maxium length string
      // is found
    } while (cbMatchCur < cbStrMax);

    // replace an older ND with the new node in the tree,
    // by replacing the current qnd with the new node qndNew
  qndNew->qndLeft = qnd->qndLeft;
  qnd->qndLeft->qndPar = qndNew;
  qndNew->qndRight = qnd->qndRight;
  qnd->qndRight->qndPar = qndNew;

    // insert into left/right side of parent
  qndNew->qndPar = qnd->qndPar;

  if (qnd->qndPar->qndRight == qnd)
    qnd->qndPar->qndRight = qndNew;
  else
    qnd->qndPar->qndLeft = qndNew;

  qnd->qndPar = &ndNil;        /* remove old node */
  }





