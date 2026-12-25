/*
** init.c - Routines dealing with I/O and expansion buffers for LZCOPY() and
**          DOS command-line programs.
**
** Author:  DavidDi
*/


// Headers
///////////

#ifndef LZA_DLL

#include <dos.h>
#include <fcntl.h>
#include <io.h>
#include <malloc.h>
#include <stdio.h>

#endif

#include "common.h"
#include "buffers.h"
#include "lzcommon.h"


// Globals
///////////

long cblInSize,            // size in bytes of input file
     cblOutSize;           // size in bytes of output file

unsigned ucbInBufLen,      // length of input buffer
         ucbOutBufLen;     // length of output buffer


/*
** BOOL InitGlobalBuffers(void);
**
** Initializes I/O and ring buffers and their associated global pointers in
** preparation for LZCopy().
**
** Arguments:  void
**
** Returns:    BOOL - TRUE if ring buffer and I/O buffers allocated ok.
**                    FALSE if not.
**
** Globals:    Global buffers allocated.
**
** rgbyteRingBuf's value is used as a Boolean flag indicating whether or not
** the buffers have been allocated yet.
*/
BOOL InitGlobalBuffers(void)
{
   // Have the buffers been allocated yet?
   if (rgbyteRingBuf)
      // Yes.  Global buffers have already been allocated.
      return(TRUE);
   else
   {
      // No.  Set up ring buffer.  N.b., extra (cbStrMax - 1) bytes used to
      // facilitate string comparisons near end of ring buffer.
      // (The size allocated for the ring buffer may be at most 4224, since
      //  that's the ring buffer length embedded in the LZFile structs in
      //  lzexpand.h.)
      if ((rgbyteRingBuf = (BYTE FAR *)FALLOC(MAX_RING_BUF_LEN * sizeof(BYTE))) == NULL)
         // Bail out, since without the ring buffer, we can't decode anything.
         return(FALSE);

      for (ucbInBufLen = MAX_IN_BUF_SIZE, ucbOutBufLen = MAX_OUT_BUF_SIZE;
           ucbInBufLen > 0U && ucbOutBufLen > 0U;
           ucbInBufLen -= IN_BUF_STEP, ucbOutBufLen -= OUT_BUF_STEP)
      {
         // Try to set up input buffer.  N.b., extra byte because rgbyteInBuf[0]
         // will be used to hold last byte from previous input buffer.
         if ((rgbyteInBuf = (BYTE FAR *)FALLOC(ucbInBufLen + 1U)) == NULL)
            continue;

         // And try to set up output buffer...
         if ((rgbyteOutBuf = (BYTE FAR *)FALLOC(ucbOutBufLen)) == NULL)
         {
            FFREE(rgbyteInBuf);
            continue;
         }

         // Buffers allocated ok.
         return(TRUE);
      }

      // Insufficient memory for I/O buffers.
      FFREE(rgbyteRingBuf);
      return(FALSE);
   }
}


/*
** void FreeGlobalBuffers(void);
**
** Frees memory allocated for global buffers by InitGlobalBuffers().
**
** Arguments:  void
**
** Returns:    void
**
** Globals:    Global buffers freed, if allocated.  Global buffer base
**             pointers reset to NULL.
*/
void FreeGlobalBuffers(void)
{
   if (rgbyteRingBuf)
   {
      FFREE(rgbyteRingBuf);
      rgbyteRingBuf = NULL;
   }

   if (rgbyteInBuf)
   {
      FFREE(rgbyteInBuf);
      rgbyteInBuf = NULL;
   }

   if (rgbyteOutBuf)
   {
      FFREE(rgbyteOutBuf);
      rgbyteOutBuf = NULL;
   }
}


/*
** int GetIOHandle(char ARG_PTR *pszFileName, BOOL bRead, int ARG_PTR *pdosh);
**
** Opens input and output files.
**
** Arguments:  pszFileName - source file name
**             bRead       - mode for opening file TRUE for read and FALSE
**                           for write
**             pdosh       - pointer to buffer for DOS file handle to be
**                           filled in
**
** Returns:    int - TRUE if file opened successfully.  LZERROR_BADINHANDLE
**                   if input file could not be opened.  LZERROR_BADOUTHANDLE
**                   if output file could not be opened.  Fills in
**                   *pdosh with open DOS file handle, or NO_DOSH if
**                   pszFileName is NULL.
**
** Globals:    cblInSize  - set to length of input file
*/
int GetIOHandle(char ARG_PTR *pszFileName, BOOL bRead, int ARG_PTR *pdosh)
{
   if (pszFileName == NULL)
      *pdosh = NO_DOSH;
   else if (bRead == WRITE_IT)
   {
      // Set up output DOS file handle.
      if ((*pdosh = FCREATE(pszFileName)) == -1)
         return(LZERROR_BADOUTHANDLE);
   }
   else // (bRead == READ_IT)
   {
      if ((*pdosh = FOPEN(pszFileName)) == -1)
         return(LZERROR_BADINHANDLE);

      // Move to the end of the input file to find its length,
      // then return to the beginning.
      if ((cblInSize = FSEEK(*pdosh, 0L, SEEK_END)) < 0L ||
          FSEEK(*pdosh, 0L, SEEK_SET) != 0L)
      {
         FCLOSE(*pdosh);
         return(LZERROR_BADINHANDLE);
      }
   }

   return(TRUE);
}

