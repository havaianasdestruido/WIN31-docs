/*
** lzcopy.c - LZCopy(), et alia.
**
** Author:  DavidDi
**
** This module is multiple times - once with LZA_DLL defined for the Windows
** DLL, and several times without LZDLL defined for the static DOS libraries.
*/


// Headers
///////////

#ifndef LZA_DLL
#include <malloc.h>
#endif

#include "..\libs\common.h"
#include "..\libs\buffers.h"
#include "..\libs\header.h"

#include "lzpriv.h"


// Module Globals
//////////////////

static WORD wBufferLockCount = 0;   // Global buffer lock count used by
                                    // LZStart() / LZDone().

static BYTE FAR *rgbyteRingBufCopy = NULL;   // ring buffer for expansion
static BYTE FAR *rgbyteInBufCopy = NULL;     // input buffer for reads
static BYTE FAR *rgbyteOutBufCopy = NULL;    // output buffer for writes

static unsigned ucbInBufLenCopy = 0,         // length of input buffer
                ucbOutBufLenCopy = 0;        // length of output buffer


// Macros
//////////

// The following buffer preservation macros are required because the other LZ
// API functions (e.g., LZRead()) may change the global buffer pointers to
// point into private LZFile structures.  N.b., the global variables saved
// and restored in these macros are only sufficient if decoding will
// immediately be restarted (bRestartDecoding == TRUE passed to
// lzexp.c!LZDecode()).

// Save the global buffers' base pointers and lengths in module variables.
#define SaveBuffers()      { \
                              rgbyteRingBufCopy = rgbyteRingBuf; \
                              rgbyteInBufCopy   = rgbyteInBuf; \
                              rgbyteOutBufCopy  = rgbyteOutBuf; \
                              ucbInBufLenCopy   = ucbInBufLen; \
                              ucbOutBufLenCopy  = ucbOutBufLen; \
                           }

// Restore the global buffers' base pointers and lengths from module
// variables.
#define RestoreBuffers()   { \
                              rgbyteRingBuf = rgbyteRingBufCopy; \
                              rgbyteInBuf   = rgbyteInBufCopy; \
                              rgbyteOutBuf  = rgbyteOutBufCopy; \
                              ucbInBufLen   = ucbInBufLenCopy; \
                              ucbOutBufLen  = ucbOutBufLenCopy; \
                           }


/*
** LZStart()
**
** If the global buffers are not already initialized, allocates buffers in
** preparation for calls to CopyLZFile().  Increments the global buffer lock
** count.  Sets the global buffers' base pointers and lengths.
**
** Arguments:  void
**
** Returns:    int - TRUE if successful.  LZERROR_GLOBALLOC if unsuccessful.
**
** Globals:    none
*/
int LZAPI LZStart(void)
{
   // Restore the global buffers' empty base pointers and lengths.
   RestoreBuffers();

   // Have the global buffers been allocated yet?
   if (! wBufferLockCount)
   {
      // No.  Try to allocate the buffers.
      if (InitGlobalBuffers() != TRUE)
         return(LZERROR_GLOBALLOC);

      // Save the global buffers' base pointers and lengths.
      SaveBuffers();
   }

   // Global buffers allocated.  Increment the lock count.
   wBufferLockCount++;

   // Did the lock count overflow?
   if (! wBufferLockCount)
      // Overflowed and rolled over to 0.  This is not fatal.  Leave the lock
      // count maxed out.
      wBufferLockCount = (WORD)(-1);

   return(TRUE);
}


/*
** LZDone()
**
** If any of the global buffers have not already been freed, frees them and
** resets the buffers' base array pointers to NULL.  Decrements the global
** buffer lock count.
**
** Arguments:  void
**
** Returns:    void
**
** Globals:    none
*/
void LZAPI LZDone(void)
{
   if (wBufferLockCount)
   {
      wBufferLockCount--;

      // Only free the buffers on the 1 to 0 lock count transition.
      if (! wBufferLockCount)
      {
         // Restore the global buffers' base pointers and lengths.
         RestoreBuffers();

         // Free memory used by ring buffer and I/O buffers.
         FreeGlobalBuffers();

         // Save the global buffers' base pointers and lengths.
         SaveBuffers();
      }
   }
}


/*
** CopyLZFile()
**
** Alias for LZCopy().  This is stupid.  Originally, LZCopy() and
** CopyLZFile() were intended for different purposes, but they were confused
** and misused so much I made them identical.
*/
LONG LZAPI CopyLZFile(HFILE doshSource, HFILE doshDest)
{
   return(LZCopy(doshSource, doshDest));
}


/*
** LZCopy()
**
** Expand a compressed file, or copy an uncompressed file.
**
** Arguments:  doshSource - source DOS file handle
**             doshDest   - destination DOS file handle
**
** Returns:    LONG - Number of bytes written if copy was successful.
**                    One of the LZERROR_ codes if unsuccessful.
**
** Globals:    none
*/
LONG LZAPI LZCopy(HFILE doshSource, HFILE doshDest)
{
   int f;
   LONG lRetVal;

   // Set up global buffers.
   if ((f = LZStart()) != TRUE)
      return(f);

   // If it's a compressed file handle, translate to a DOS handle.
   if (doshSource >= LZ_TABLE_BIAS)
   {
      LZFile FAR *lpLZ;       // pointer to LZFile struct

#ifdef LZA_DLL
      HANDLE hLZFile;         // handle to LZFile struct

      if ((hLZFile = rghLZFileTable[doshSource - LZ_TABLE_BIAS]) == NULL)
      {
         lRetVal = LZERROR_BADINHANDLE;
         goto LZCOPY_EXIT;
      }

      if ((lpLZ = (LZFile FAR *)GlobalLock(hLZFile)) == NULL)
      {
         lRetVal = LZERROR_GLOBLOCK;
         goto LZCOPY_EXIT;
      }

      doshSource = lpLZ->dosh;

      GlobalUnlock(hLZFile);
#else
      if ((lpLZ = rglpLZFileTable[doshSource - LZ_TABLE_BIAS]) == NULL)
      {
         lRetVal = LZERROR_BADINHANDLE;
         goto LZCOPY_EXIT;
      }

      doshSource = lpLZ->dosh;
#endif
   }

   // Expand / copy file.
   if ((f = ExpandOrCopyFile(doshSource, doshDest)) != TRUE)
      // Expansion / copy failed.
      lRetVal = f;
   else
      // Expansion / copy successful - return number of bytes written.
      lRetVal = cblOutSize;

LZCOPY_EXIT:
   // Free global buffers.
   LZDone();
   return(lRetVal);
}

