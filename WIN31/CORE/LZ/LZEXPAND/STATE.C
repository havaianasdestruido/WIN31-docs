/*
** state.c - Common DOS / Windows routines for saving and restoring the state
**           of the expansion process.
**
** Author:  DavidDi
*/


// Headers
///////////

#include "..\libs\common.h"
#include "..\libs\buffers.h"
#include "..\libs\lzcommon.h"

#include "lzpriv.h"


/*
** void SetGlobalBuffers(LZFile FAR *pLZFile);
**
** Set up the global buffer pointers to point to the LZFile struct's buffers.
**
** Arguments:  pLZFile - pointer to LZFile struct to use for decoding
**
** Returns:    void
**
** Globals:    All LHS variables in this function are globals.
*/
void SetGlobalBuffers(LZFile FAR *pLZFile)
{
   // Set up LZFile struct's buffers as the global buffers.
   rgbyteInBuf = (BYTE FAR *)& (pLZFile->rgbyteInBuf);
   rgbyteOutBuf = (BYTE FAR *)& (pLZFile->rgbyteExpBuf);
   rgbyteRingBuf = (BYTE FAR *)& (pLZFile->rgbyteRingBuf);

   // Set up global I/O buffer lengths.
   ucbInBufLen = (unsigned)(IN_BUF_LEN - 1);
   ucbOutBufLen = (unsigned)EXP_BUF_LEN;

   return;
}


/*
** void SaveDecodingState(LZFile FAR *pLZFile);
**
** Take a snapshot of the current decoding state.
**
** Arguments:  pLZFile - pointer to LZFile struct to be filled in with
**                       current decoding state information
**
** Returns:    void
**
** Globals:    none
**
** N.b., SetGlobalBuffers() must be called before SaveDecodingState().
*/
void SaveDecodingState(LZFile FAR *pLZFile)
{
   struct tagDecodeState FAR *pDecodeState = & (pLZFile->DecodeState);

   // Save buffers' states.

   pDecodeState->BufState.iInBufPos = pbyteInBuf - rgbyteInBuf;
   pDecodeState->BufState.iInBufEnd = pbyteInBufEnd - rgbyteInBuf;
   pDecodeState->BufState.bLastUsed = bLastUsed;

   pDecodeState->BufState.iExpBufPos = pbyteOutBuf - rgbyteOutBuf;
   pDecodeState->BufState.iExpBufEnd = pbyteOutBufEnd - rgbyteOutBuf;

   pDecodeState->BufState.lExpBufStart = cblOutSize - (long)(pbyteOutBuf - rgbyteOutBuf);

   // Save LZ expansion state.

   pDecodeState->LZState.uFlags = uFlags;
   pDecodeState->LZState.iRingBufPos = iCurRingBufPos;

   return;
}


/*
** void RestoreDecodingState(LZFile FAR *pLZFile);
**
** Restore the current decoding state from a snapshot.
**
** Arguments:  pLZFile - pointer to LZFile struct to be containing decoding
**                       state information to restore
**
** Returns:    void
**
** Globals:    Nearly all LHS variables in this function are globals.
*/
void RestoreDecodingState(LZFile FAR *pLZFile)
{
   struct tagDecodeState FAR *pDecodeState = & (pLZFile->DecodeState);

   // Set up LZFile struct's buffers as the global buffers.
   SetGlobalBuffers(pLZFile);

   // Restore buffers' states.

   pbyteInBuf = rgbyteInBuf + pDecodeState->BufState.iInBufPos;
   pbyteInBufEnd = rgbyteInBuf + pDecodeState->BufState.iInBufEnd;
   bLastUsed = pDecodeState->BufState.bLastUsed;

   pbyteOutBuf = rgbyteOutBuf + pDecodeState->BufState.iExpBufPos;
   pbyteOutBufEnd = rgbyteOutBuf + pDecodeState->BufState.iExpBufEnd;

   // Set global I/O buffer counters.

   cblInSize = pLZFile->cbulCompSize;
   cblOutSize = pLZFile->DecodeState.BufState.lExpBufStart + (long)pDecodeState->BufState.iExpBufPos;

   // Restore LZ expansion state.

   uFlags = pDecodeState->LZState.uFlags;
   iCurRingBufPos = pDecodeState->LZState.iRingBufPos;
   cbMaxMatchLen = FIRST_MAX_MATCH_LEN;

   return;
}

