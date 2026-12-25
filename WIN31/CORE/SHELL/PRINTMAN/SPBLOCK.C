/***************************************************************************
 * spblock.c - Print Manager block routines.
 *
 * This file contains the routines for reading data one block at a time
 * from the spool file.
 *
 * This is TEMPORARY because the correct way to do this is to flag data
 * blocks in the JCB structure.
 *
 * We identify a special header in the data stream that indicates this is
 * a blocked data file, and we collect data one block at a time.  We do
 * this only if a queue processor is active, which is the only time it makes
 * sense to block data.  When there is no queue processor we just make sure
 * that the blocking information does not get sent to the device.
 *
 * A blocked data file consists of a special header to flag the file, and
 * then each block is preceded by a four byte length count.
 *
 * The routines in this file are called from two places:
 *
 *   Output in spooler.c
 *   bQPOutput in spqp.c
 *
 * Output calls wBLOCKHandleBlocks and vBLOCKIgnoreBlocks to walk the
 * blocking information without doing anything with it.  bQPOutput calls
 * wBLOCKBufferQPWrite to queue up each block and call the queue
 * processor's output routine one block at a time.
 *
 * msd 06oct91 Module created.
 ***************************************************************************/
#ifdef JUMBOBLOCKS
#define WIN31
#include "windows.h"
#include "spool.h"
#include "spooler.h"
#include "spqp.h"
#include "qpdll.h"

static BOOL FAR PASCAL bBLOCKCheckQueueProcessor(SERVER *pServer,
   PBLOCKHEAD pHead);

/***************************************************************************
 * FUNCTION: wBLOCKHandleBlocks
 *
 * PURPOSE:  Pull data blocking information from the print stream.  If
 *           we are not using a queue processor then just ignore the
 *           blocking info.
 *
 * RETURNS:  The function returns the maximum number of bytes that may
 *           be written to the port.
 ***************************************************************************/
WORD FAR PASCAL wBLOCKHandleBlocks(
   SERVER *pServer)
{
   WORD wSize = pServer->bufend - pServer->bufstart;
   char *pBuf;
   char *pTmp;
   PBLOCKHEAD pHead;
   PBLOCKDATA pBlock = &pServer->block;

   switch (pServer->nBlockFlag) {
      case BLOCK_TEST:
         /* Figure out if this is a blocked file by looking for a special
          * header at the beginning of the data stream -- assume that the
          * driver wrote the file such that the print manager won't break
          * the header up when it reads the spool file (e.g., make it the
          * very first thing in the file).
          *
          * Also verify that the queue processor listed in the header
          * matches the one currently active.  If not, shut down the
          * current queue processor and start the new one.
          */
         if (wSize < sizeof(BLOCKHEAD)) {
            pServer->nBlockFlag = BLOCK_INACTIVE;
            break;
         } else {
            pHead = (PBLOCKHEAD)&pServer->buffer[pServer->bufstart];
            if (lstrcmp(pHead->szNotice, QPBLOCKSIGNATURE) == 0) {
               pServer->bufstart += sizeof(BLOCKHEAD);
               wSize -= sizeof(BLOCKHEAD);
               pBlock->wSize = 0;
               pBlock->wLeft = 0;
               pBlock->wQPSent = 0;
               pServer->nBlockFlag = BLOCK_GETCOUNT;
               if (!bBLOCKCheckQueueProcessor(pServer, pHead))
                  return (0);
               /* FALL THROUGH */
            } else {
               pServer->nBlockFlag = BLOCK_INACTIVE;
               break;
            }
         }
      case BLOCK_GETCOUNT:
         /* Read the 2-byte count variable from the spool file, which
          * may be broken up if it falls across the print manager's spool
          * buffer boundaries.
          */
         for (pBuf = &pServer->buffer[pServer->bufstart],
            pTmp = &pBlock->tmp.szTmp[pBlock->wLeft];
            pBlock->wLeft < 2 && wSize > 0;
            *pTmp++ = *pBuf++, ++pBlock->wLeft, --wSize, ++pServer->bufstart)
            ;
         if (pBlock->wLeft == 2) {
            pBlock->wSize = pBlock->wLeft = pBlock->tmp.wTmp;
            pServer->nBlockFlag = BLOCK_ACTIVE;
            /* FALL THROUGH */
         } else
            break;

      case BLOCK_ACTIVE:
         /* Make sure we do not output past the next block size variable.
          */
         if (pBlock->wLeft < wSize)
            wSize = pBlock->wLeft;
         break;

      case BLOCK_INACTIVE:
      default:
         break;
   }
   return (wSize);
}

/***************************************************************************
 * FUNCTION: vBLOCKIgnoreBlocks
 *
 * PURPOSE:  Ignore the block tracking information in the print stream.
 *
 * RETURNS:  Nothing.
 ***************************************************************************/
void FAR PASCAL vBLOCKIgnoreBlocks(
   SERVER *pServer,
   WORD wBytesSent)
{
   PBLOCKDATA pBlock = &pServer->block;

   /* If we have transmitted all the bytes in this block then
    * change the flag so we read the next block's byte count.
    */
   if ((pServer->nBlockFlag == BLOCK_ACTIVE) &&
      !(pBlock->wLeft -= wBytesSent)) {
      pBlock->wSize = 0;
      pServer->nBlockFlag = BLOCK_GETCOUNT;
   }
}

/***************************************************************************
 * FUNCTION: wBLOCKBufferQPWrite
 *
 * PURPOSE:  Buffer up one whole block of data and then send it to the
 *           queue processor.  This routine should only be called when
 *           a queue processor is active.
 *
 * RETURNS:  The function returns the number of bytes buffered up.
 *           Variable wErr in lpqpWrite is also set.
 ***************************************************************************/
WORD FAR PASCAL wBLOCKBufferQPWrite(
   SERVER *pServer,
   PQPDATA pQP,
   VOID FAR *lpvWrite)
{
   WORD wSize;
   PBLOCKDATA pBlock = &pServer->block;
   LPQPWRITEDATA lpqpWrite = lpvWrite;
   LPSTR lpBuf;

   /* Set default error state.
    */
   lpqpWrite->wErr = PM_PORT_BUSY;

   /* If we're not already reading/writing data, then set up
    * to do so.
    */
   if (pServer->nBlockFlag != BLOCK_ACTIVE) {

      /* First get block information from the spool buffer.  If
       * this does not get us to an 'active' state then just
       * return.
       */
      wSize = wBLOCKHandleBlocks(pServer);

      if (pServer->nBlockFlag == BLOCK_ACTIVE) {

         /* This is a new block.  Make sure our block buffer is big
          * enough to hold it, or else allocate a new one.
          */
         if (pBlock->hBlockBuf && (pBlock->wBlockSize < pBlock->wSize)) {
            GlobalFree(pBlock->hBlockBuf);
            pBlock->hBlockBuf = 0;
            pBlock->wBlockSize = 0;
         }
         if (!pBlock->hBlockBuf) {
            if (!(pBlock->hBlockBuf = GlobalAlloc(GMEM_MOVEABLE,
               pBlock->wSize))) {
               HandleOutOfMemory();
               pServer->type = EOF;
               pQP->bQPAbort = TRUE;
               lpqpWrite->wErr = PM_PORT_GENERROR;
               return (0);
            } else
               pBlock->wBlockSize = pBlock->wSize;
         }
         pBlock->wQPSent = 0;
      } else
         return (0);
   } else
      wSize = wBLOCKHandleBlocks(pServer);

   /* Lock down the block buffer. If there is an error then just
    * let the bytes drop on the floor.
    */
   if (!pBlock->hBlockBuf || !(lpBuf = GlobalLock(pBlock->hBlockBuf))) {
      if (!(pBlock->wLeft -= wSize)) {
         pBlock->wSize = 0;
         pServer->nBlockFlag = BLOCK_GETCOUNT;
      }
      return (wSize);
   }
   /* Transfer data from the spool buffer to our block buffer.
    */
   if (wSize > 0) {
      WORD i;
      LPSTR s;
      char *t;
      for (i = 0, s = &lpBuf[pBlock->wSize - pBlock->wLeft],
         t = &pServer->buffer[pServer->bufstart]; i < wSize;
         ++i, *s++ = *t++)
         ;
      pBlock->wLeft -= wSize;
   }
   /* After we have filled our block buffer, send it to the
    * queue processor.  Set up to get the next block after
    * the queue processor has recieved this entire block.
    */
   if (!pBlock->wLeft) {
      lpqpWrite->wCount = pBlock->wSize - pBlock->wQPSent;
      lpqpWrite->lpData = &lpBuf[pBlock->wQPSent];
      lpqpWrite->wFlags = 0;
      lpqpWrite->wReserved = 0;
      if ((pBlock->wQPSent += fn_iQPAction(pQP->fnQPAction,
         QP_WRITE, pQP->hQPJob, lpqpWrite)) >= pBlock->wSize) {
         pBlock->wSize = 0;
         pServer->nBlockFlag = BLOCK_GETCOUNT;
      }
   }
   /* Unlock our block buffer and return the count of bytes we
    * transferred from the spool buffer.
    */
   GlobalUnlock(pBlock->hBlockBuf);
   return (wSize);
}

/***************************************************************************
 ******************************* LOCAL PROCS *******************************
 ***************************************************************************/

/***************************************************************************
 * FUNCTION: bBLOCKCheckQueueProcessor
 *
 * PURPOSE:  Verify that the queue processor listed in the header of
 *           the blocked data stream matches the current active one.
 *           If not, shut down the current one and launch the new one.
 *
 *           When there is a change, the routine returns failure and
 *           all the calling code should back all the way out to the
 *           Print Manager's main loop in PrintManMain in spooler.c.
 *           We are counting on that because we might switch from calling
 *           Output to bQPOutput or vice versa, or at least calling a
 *           different queue processor then we were before.
 *
 * RETURNS:  The function returns TRUE if the current queue processor
 *           (or lack of one) is correct, FALSE if it has changed.
 ***************************************************************************/
static BOOL FAR PASCAL bBLOCKCheckQueueProcessor(
   SERVER *pServer,
   PBLOCKHEAD pHead)
{
   BOOL bUnchanged = TRUE;
   WORD i;
   PQPDATA pQP = &pServer->qpdata;
   char szQPKey[32];
   char szSection[32];
   char szQPLibName[128];

   /* If there is no queue processor name then shut down any queue
    * processors that currently are active and remove the name of
    * the queue processor from the WIN.INI file.
    */
   if (pHead->szQPPath[0] == '\0') {
      if (pServer->bQPActive) {
         pQP->bQPAbort = TRUE;
         bQPTerminate(pQP);
         pServer->bQPActive = FALSE;
         bUnchanged = FALSE;
         if (wQPGetLibKey(pServer->printername, szQPKey, sizeof(szQPKey)) &&
            LoadString(hInst, IDS_SPOOLER, szSection, sizeof(szSection))) {
            WriteProfileString(szSection, szQPKey, 0L);
         }
      }
      goto backout0;
   }
   /* Read the name of the queue processor from the [spooler]
    * section in the WIN.INI file.
    */
   if (!wQPGetLibKey(pServer->printername, szQPKey, sizeof(szQPKey)) ||
      !LoadString(hInst, IDS_SPOOLER, szSection, sizeof(szSection))) {
      goto backout0;
   }
   i = GetProfileString(szSection, szQPKey, "", szQPLibName,
      sizeof(szQPLibName));

   /* Compare the name of the current queue processor from the one
    * listed in the block header.  If they are different then terminate
    * the current one and launch the new one.
    */
   if (!pServer->bQPActive || !i ||
      (lstrcmpi(pHead->szQPPath, szQPLibName) != 0)) {

      /* Terminate current queue processor if one is active.
       */
      if (pServer->bQPActive) {
         pQP->bQPAbort = TRUE;
         bQPTerminate(pQP);
         pServer->bQPActive = FALSE;
      }
      /* Write the name of the new queue processor to the WIN.INI
       * file -- this is where bQPTestLoad gets the name.
       */
      WriteProfileString(szSection, szQPKey, pHead->szQPPath);

      /* Walk the array of servers finding the index to this one.
       */
      for (i = 0; (i < MAXPORT) && (pServer != servers[i]); ++i)
         ;

      /* Attempt to load the new queue processor.
       */
      if (i < MAXPORT) {
         pServer->bQPActive = bQPTestLoad(pQP, i,
            pServer->printername, pServer->portname);
      }
      bUnchanged = FALSE;
   }
backout0:
   return (bUnchanged);
}

#endif
