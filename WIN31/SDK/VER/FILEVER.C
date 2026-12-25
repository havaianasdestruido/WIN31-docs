/***************************************************************************
 *  FILERES.C
 *
 *		File resource extraction routines.
 *
 ***************************************************************************/

#include "verpriv.h"

#define DWORDUP(x) (((x)+3)&~03)

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#endif

typedef struct tagVERBLOCK
  {
    WORD wTotLen;
    WORD wValLen;
    char szKey[1];
  } VERBLOCK ;
typedef int INT;

typedef struct tagVERHEAD
  {
    WORD wTotLen;
    WORD wValLen;
    char szKey[(sizeof("VS_VERSION_INFO")+3)&~03];
    VS_FIXEDFILEINFO vsf;
  } VERHEAD ;

/* ----- Functions ----- */
#ifdef LIB
extern INT FAR PASCAL lstrlen(LPSTR lpStr);
extern INT FAR PASCAL lstrcmpi(LPSTR lpStr1, LPSTR lpStr2);
#endif

/* GetFileVersionInfoSize
 * Gets the size of the version information; notice this is quick
 * and dirty, and the handle is just the offset
 *
 * Returns size of version info in bytes
 * lpstrFilename is the name of the file to get version information from
 * lpdwHandle is where some intermediate information will go (currently used
 * to store the offset of the resource in the file)
 */
DWORD FAR PASCAL GetFileVersionInfoSize(LPSTR lpstrFilename,
      DWORD FAR *lpdwHandle)
{
  DWORD dwTemp;
  VERHEAD sTemp;

  if (!(dwTemp=GetFileResourceSize(lpstrFilename, VS_FILE_INFO,
	VS_VERSION_INFO, lpdwHandle)))
      return(0L);

  if (!GetFileResource(lpstrFilename, VS_FILE_INFO,
	VS_VERSION_INFO, *lpdwHandle, sizeof(sTemp), (LPSTR)&sTemp))
      return(0L);

  if ((DWORD)sTemp.wTotLen > dwTemp)
      return(0L);
  dwTemp = (DWORD)sTemp.wTotLen;

  if (sTemp.vsf.dwSignature != VS_FFI_SIGNATURE)
      return(0L);
  return(dwTemp);
}


/* GetFileVersionInfo
 * Gets the version information; fills in the structure up to
 * the size specified by the dwLen parameter (since Control Panel
 * only cares about the version numbers, it won't even call
 * GetFileVersionInfoSize).  Notice this is quick and dirty
 * version, and dwHandle is just the offset (or NULL).
 *
 * lpstrFilename is the name of the file to get version information from.
 * dwHandle is the handle filled in from the GetFileVersionInfoSize call.
 * dwLen is the length of the buffer to fill.
 * lpData is the buffer to fill.
 */
BOOL FAR PASCAL GetFileVersionInfo(LPSTR lpstrFilename, DWORD dwHandle,
      DWORD dwLen, LPSTR lpData)
{
  return (GetFileResource(lpstrFilename, VS_FILE_INFO,
	VS_VERSION_INFO, dwHandle, dwLen, (LPSTR)lpData));
}


/* VerQueryValue
 * Given a pointer to a branch of a version info tree and the name of a
 * sub-branch (as in "sub\subsub\subsubsub\..."), this fills in a pointer
 * to the specified value and a word for its length.  Returns TRUE on success,
 * FALSE on failure.
 *
 * lpSubBlock is the name of the subblock.  Note that it gets modified and
 * then restored, so it should not be in a CS in protect mode.
 *
 * Note that a subblock name may start with a '\\', but it will be ignored.
 * To get the value of the current block, use lpSubBlock=""
 */
BOOL FAR PASCAL VerQueryValue(VERBLOCK FAR *pBlock, LPSTR lpSubBlock,
      VOID FAR * FAR *lplpBuffer, WORD FAR *lpwLen)
{
  LPSTR lpStart, lpEndBlock, lpEndSubBlock;
  char cTemp, cEndBlock;
  WORD wHeadLen, wTotBlockLen;
  int nCmp;

  /* Ensure that the total length is less than 32K but greater than the
   * size of a block header; we will assume that the size of pBlock is at
   * least the value of this first int.
   * Put a '\0' at the end of the block so that none of the lstrlen's will
   * go past then end of the block.  We will replace it before returning.
   */
  if ((int)pBlock->wTotLen < sizeof(VERBLOCK))
      return(FALSE);
  lpEndBlock = ((LPSTR)pBlock) + pBlock->wTotLen - 1;
  cEndBlock = *lpEndBlock;
  *lpEndBlock = '\0';

  while (*lpSubBlock)
    {
      /* Ignore leading '\\'s
       */
      while (*lpSubBlock == '\\')
	  ++lpSubBlock;

      if (*lpSubBlock)
	{
	  /* Make sure we still have some of the block left to play with
	   */
	  wTotBlockLen = lpEndBlock - ((LPSTR)pBlock) + 1;
	  if ((int)wTotBlockLen<sizeof(VERBLOCK) ||pBlock->wTotLen>wTotBlockLen)
	      goto NotFound;

	  /* Calculate the length of the "header" (the two length WORDs plus
	   * the identifying string) and skip past the value
	   */
	  wHeadLen = sizeof(VERBLOCK)-1 + DWORDUP(lstrlen(pBlock->szKey)+1)
		+ DWORDUP(pBlock->wValLen);
	  if (wHeadLen > pBlock->wTotLen)
	      goto NotFound;
	  lpEndSubBlock = ((LPSTR)pBlock) + pBlock->wTotLen;
	  pBlock = (VERBLOCK FAR *)((LPSTR)pBlock+wHeadLen);

	  /* Look for the first sub-block name and terminate it
	   */
	  for (lpStart=lpSubBlock; *lpSubBlock && *lpSubBlock!='\\';
		lpSubBlock=AnsiNext(lpSubBlock))
	      /* find next '\\' */ ;
	  cTemp = *lpSubBlock;
	  *lpSubBlock = '\0';

	  /* Continue while there are sub-blocks left
	   * pBlock->wTotLen should always be a valid pointer here because
	   * we have validated wHeadLen above, and we validated the previous
	   * value of pBlock->wTotLen before using it
	   */
	  nCmp = 1;
	  while ((int)pBlock->wTotLen>sizeof(VERBLOCK) &&
		(int)(lpEndSubBlock-((LPSTR)pBlock))>=(int)pBlock->wTotLen)
	    {
	      /* Check if the sub-block name is what we are looking for
	       */
	      if (!(nCmp=lstrcmpi(lpStart, pBlock->szKey)))
		  break;

	      /* Skip to the next sub-block
	       */
	      pBlock=(VERBLOCK FAR *)((LPSTR)pBlock+DWORDUP(pBlock->wTotLen));
	    }

	  /* Restore the char NULLed above and return failure if the sub-block
	   * was not found
	   */
	  *lpSubBlock = cTemp;
	  if (nCmp)
	      goto NotFound;
	}
    }

  /* Fill in the appropriate buffers and return success
   */
  if (lpwLen)
      *lpwLen = pBlock->wValLen;
  *lplpBuffer = (LPSTR)pBlock + 4 + DWORDUP(lstrlen(pBlock->szKey) + 1);

  *lpEndBlock = cEndBlock;
  return(TRUE);

NotFound:
  /* Restore the char we NULLed above
   */
  *lpEndBlock = cEndBlock;
  return(FALSE);
}

