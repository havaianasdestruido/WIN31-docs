/*
** buffers.c - Routines dealing with I/O and expansion buffers for LZCopy()
**             and DOS command-line programs.
**
** Author:  DavidDi
*/


// Headers
///////////

#ifndef LZA_DLL

#include <dos.h>
#include <fcntl.h>

#endif

#include "common.h"
#include "buffers.h"


// Globals
///////////

// The buffer pointers are initialized to NULL to indicate the buffers have
// not yet been allocated.  init.c!InitGlobalBuffers() allocates the buffers
// and sets the buffers' base pointers.  buffers.h!ResetBufferPointers() sets
// the buffers' current position and end position pointers.

BYTE FAR *rgbyteRingBuf = NULL;  // ring buffer for expansion

BYTE FAR *rgbyteInBuf = NULL;    // input buffer for reads
BYTE FAR *pbyteInBufEnd = NULL;  // pointer past end of rgbyteInBuf[]
BYTE FAR *pbyteInBuf = NULL;     // pointer to next byte to read from
                                 // rgbyteInBuf[]

BYTE FAR *rgbyteOutBuf = NULL;   // output buffer for writes
BYTE FAR *pbyteOutBufEnd = NULL; // pointer past end of rgbyteOutBuf[]
BYTE FAR *pbyteOutBuf = NULL;    // pointer to last byte to write from
                                 // rgbyteOutBuf[]

// Flag indicating whether or not rgbyteInBuf[0], which holds the last byte
// from the previous input buffer, should be read as the next input byte.
// (Only used so that at least one unReadUChar() can be done at all input
// buffer positions.)
BOOL bLastUsed;

// Actually, rgbyteInBuf[] has length (ucbInBufLen + 1) since rgbyteInBuf[0]
// is used when bLastUsed is TRUE.

int cbMaxMatchLen;               // longest match length for current algorithm


/*
** int ReadInBuf(BYTE ARG_PTR *pbyte, int doshSource);
**
** Read input file into input buffer.
**
** Arguments:  pbyte      - pointer to storage for first byte read from file
**                          into buffer
**             doshSource - DOS file handle to open input file
**
** Returns:    int - TRUE or END_OF_INPUT if successful.  LZERROR_BADINHANDLE
**                   if not.
**
** Globals:    rgbyteInBuf[0] - holds last byte from previous buffer
**             pbyteInBufEnd  - set to point to first byte beyond end of data
**                              in input buffer
**             bLastUsed      - reset to FALSE if currently TRUE
*/
int ReadInBuf(BYTE ARG_PTR *pbyte, int doshSource)
{
   unsigned ucbRead;       // number of bytes actually read

   rgbyteInBuf[0] = *(pbyteInBufEnd - 1);

   if ((ucbRead = FREAD(doshSource, &rgbyteInBuf[1], ucbInBufLen))
       != ucbInBufLen)
   {
#ifdef LZA_DLL
      if (ucbRead == (unsigned)(-1))
#else
      if (_error != 0U)
#endif
         // We were handed a bad input file handle.
         return((int)LZERROR_BADINHANDLE);
      else if (ucbRead > 0U)
         // Read last ucbRead bytes of input file.  Change input buffer end
         // to account for shorter read.
         pbyteInBufEnd = &rgbyteInBuf[1] + ucbRead;
      else  // (ucbRead == 0U)
         // We couldn't read any bytes from input file (EOF reached).
         return(END_OF_INPUT);
   }

   // Reset read pointer to beginning of input buffer.
   pbyteInBuf = &rgbyteInBuf[1];

   // Was an UnreadByte() done at the beginning of the last buffer?
   if (bLastUsed)
   {
      // Return the last byte from the previous input buffer
      *pbyte = rgbyteInBuf[0];
      bLastUsed = FALSE;
   }
   else
      // Return the first byte from the new input buffer.
      *pbyte = *pbyteInBuf++;

   return(TRUE);
}


/*
** int WriteOutBuf(BYTE byteNext, int doshDest);
**
** Dumps output buffer to output file.  Prompts for new floppy disk if the
** old one if full.  Continues dumping to output file of same name on new
** floppy disk.
**
** Arguments:  byteNext - first byte to be added to empty buffer after buffer
**                        is written
**             doshDest - output DOS file handle
**
** Returns:    int - TRUE if successful.  LZERROR_BADOUTHANDLE or
**                   LZERROR_WRITE if unsuccessful.
**
** Globals:    pbyteOutBuf - reset to point to free byte after byteNext in
**                           rgbyteOutBuf
*/
int WriteOutBuf(BYTE byteNext, int doshDest)
{
   unsigned ucbToWrite,       // number of bytes to write from buffer
            ucbWritten,       // number of bytes actually written
            ucbTotWritten;    // total number of bytes written to output

   // How much of the buffer should be written to the output file?
   ucbTotWritten = ucbToWrite = (unsigned)(pbyteOutBuf - rgbyteOutBuf);
   // Reset pointer to beginning of buffer.
   pbyteOutBuf = rgbyteOutBuf;

   // Write to ouput file.
   if (doshDest != NO_DOSH &&
       (ucbWritten = FWRITE(doshDest, pbyteOutBuf, ucbToWrite)) != ucbToWrite)
   {
#ifdef LZA_DLL
      if (ucbWritten == (unsigned)(-1))
#else
      if (_error != 0U)
#endif
         // Bad DOS file handle.
         return(LZERROR_BADOUTHANDLE);
      else
         // Insufficient space on destination drive.
         return(LZERROR_WRITE);
   }

   // Add the next byte to the buffer.
   *pbyteOutBuf++ = byteNext;

   return(TRUE);
}

