/*

cpsetup.c
contained in Control Panel

This file holds all the code for reading setup.inf

*/

#include "cutout.h"
#include "control.h"
#include "cpsetup.h"

#define DEBUGMESSAGES 0

#define READ_BUFSIZE       1024
#define MAX_SCHEMESIZE     180

#if COMPRESSIONFILES
#define CPLRead LZRead
#define CPLSeek LZSeek
#define CPLClose LZClose
#else
#define CPLRead _lread
#define CPLSeek _llseek
#define CPLClose _lclose
#endif

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif


/* Function Prototypes */

/* OpenSetupInf() takes the string held in szSetupInfPAth as the path
                  to find SETUP.INF and attempts to open it.  The
                  global structure SetupInf is filled.
   return   -1 indicates failure (see OpenFile doc)
*/

short FAR PASCAL OpenSetupInf(void)
{
  OFSTRUCT os;

  return LZOpenFile((LPSTR) szSetupInfPath, (LPOFSTRUCT) &os, OF_READ);
}

/* SkipWhite is real straightforward.  Jump over space, tab, carraige
             returns and newlines.

  return:  Pointer to next non-white char or end of string
*/
LPSTR NEAR PASCAL SkipWhite(LPSTR lpch)
{
  for ( ; ; lpch=AnsiNext(lpch))
    {
      switch (*lpch)
	{
	  case ' ':
	  case '\t':
	  case '\r':
	  case '\n':
	    break;

	  default:
	    return(lpch);
	}
    }
}

/* Terminate a line on an unquoted ';', or an EOL.
 * Return 0 if neither one is found, the length otherwise.
 */
LPSTR NEAR PASCAL TermLine(LPSTR lpPos, LPSTR pEnd)
{
  BOOL bQuoted = FALSE;

  for ( ; ; lpPos=AnsiNext(lpPos))
    {
      if (lpPos >= pEnd)
	  return(lpPos);

      switch (*lpPos)
        {
          case ';':
	    if (bQuoted)
		break;

	    /* This allows a comment at the end of a line. Notice the comment
	     * will actually be skipped when reading the next line.
	     */
          case '\r':
          case '\n':
	    return(lpPos);

          case '\0':
	    return(NULL);

          case '"':
	    bQuoted = !bQuoted;
            break;
        }
    }
}


DWORD FAR PASCAL FindSection(short fh, LPSTR pszSect)
{
   short nRead;
   DWORD dwPos = 0;
   HANDLE hGlobalBuf;
   LPSTR lpGlobalBuf, pch, pTmp = NULL;
   WORD wLen, wSize;
   char buffer[200];

   wLen = lstrlen(pszSect);

   CPLSeek(fh, 0L, SEEK_BEG);           /* Go to beginning of file */

   if (!(hGlobalBuf=GlobalAlloc(GMEM_MOVEABLE, wSize=READ_BUFSIZE+1)) ||
	 !(lpGlobalBuf=GlobalLock(hGlobalBuf)))
   {
      lpGlobalBuf = buffer;
      wSize = sizeof(buffer);
   }

   wSize -= wLen+2+1;
   CPLRead(fh, lpGlobalBuf, wLen+2);

   while (nRead = CPLRead(fh, (LPSTR)(lpGlobalBuf+wLen+2), wSize))
   {
      lpGlobalBuf[nRead+wLen+2] = '\0';

      // Continue as long as I have a complete line.

      pch = lpGlobalBuf;
      while (pTmp = StrChr(pch, '\n'))
      {
	 ++pTmp;
         if (*(pch++)=='[' && !StrCmpN(pch, pszSect, wLen))
	 {
	     dwPos += pTmp - lpGlobalBuf;
	     goto FoundIt;
	 }
	 pch = pTmp;
      }

      // Bail out when we reach the end of the file.
      if (nRead < (int)wSize)
         break;

      dwPos += nRead;

      /* Note that we put a '\0' at offset nRead+wLen+2 and that
       * '\0' is illegal in an inf file, so this will copy the last
       * wLen+2 bytes from the end to the beginning of the buffer
       */
      lstrcpy(lpGlobalBuf, lpGlobalBuf+nRead);
   }
FoundIt:

   if (lpGlobalBuf != (LPSTR)buffer)
      GlobalUnlock(hGlobalBuf);
   if (hGlobalBuf)
      GlobalFree(hGlobalBuf);

   return(pTmp ? dwPos : 0);
}


/* Read a line into pPos; the line will start with non-white, and will
 * not contain a comment
 */
WORD FAR PASCAL ReadSetupInfCB(LPSTR pszSection, WORD (FAR PASCAL *lpfnNextLine)(LPSTR, LPVOID), LPVOID pData)
{
  int fhSetupInf;
  HANDLE hLocal;
  LPSTR pBegin, pNext, pEnd, pTemp;
  short nSize, nReadSize;
  BOOL bInComment = FALSE;
  DWORD dwPos;
  WORD wRet = INSTALL+14; /* This is the "no file" message */
  char cTemp;

  if ((fhSetupInf = OpenSetupInf()) == -1)
      goto Error1;

  if (! (dwPos = FindSection(fhSetupInf, pszSection)))
      goto Error2;

  nSize = 0;
  wRet = PRN + 3;
GetMoreMem:
  if (! (hLocal = LocalAlloc(LMEM_MOVEABLE | LMEM_ZEROINIT,
	nSize+=READ_BUFSIZE)))
      goto Error2;
  pBegin = LocalLock(hLocal);

  /* Account for a terminating NULL
   */
  nReadSize = nSize - 1;
  pNext = pBegin;

SeekAndRead:
  dwPos += pNext - pBegin;

  /* Get to file position; If we get to EOF, return TRUE
   */
  if (pNext != pEnd)
      CPLSeek(fhSetupInf, dwPos, SEEK_BEG);
  if ((nReadSize = CPLRead(fhSetupInf, (LPSTR)(pNext=pBegin), nReadSize)) <= 0)
      goto FoundEOS;
  *(pEnd = pBegin + nReadSize) = '\0';

  while (1)
    {
      /* If we were skipping a comment, continue doing so
       */
      if (bInComment)
	  goto SkipComment;

      while (1)
	{
	  if ((pNext=SkipWhite(pNext)) >= pEnd)
	      goto SeekAndRead;

	  /* We have found a good line if this is not a comment
	   */
	  if (!(bInComment = (*pNext == ';')))
	      break;

SkipComment:
	  for ( ; *pNext!='\n'; pNext=AnsiNext(pNext))
	    {
	      if (pNext >= pEnd)
		{
#ifdef DBCS
		  /* This can only happen if the last byte is a DBCS lead byte
		   */
		  if (pNext > pEnd)
		      pNext -= 2;
#endif
		  goto SeekAndRead;
		}
	    }
	  bInComment = FALSE;
	}

      /* Return TRUE if we have come to the end of the section
       */
      if (*pNext == '[')
	  break;

      /* pTemp==0 means I encountered a '\0' in the middle of the file
       */
      if (!(pTemp=TermLine(pNext, pEnd)))
	  break;

      /* I'm using nSize-1!=nReadSize to indicate EOF
       * so read again if we have not hit EOL and we are not at EOF
       */
      if (pTemp>=pEnd && nReadSize==nSize-1)
	{
	  if (pNext == pBegin)
	    {
	      LocalUnlock(hLocal);
	      LocalFree(hLocal);
	      goto GetMoreMem;
	    }
	  else
	      goto SeekAndRead;
	}

      cTemp = *pTemp;
      *pTemp = '\0';
      if (wRet = (*lpfnNextLine)(pNext, pData))
	  goto Error3;
      *(pNext=pTemp) = cTemp;
    }

FoundEOS:
  wRet = NULL;
Error3:
  LocalUnlock(hLocal);
  LocalFree(hLocal);
Error2:
  CPLClose(fhSetupInf);
Error1:
  return(wRet);
}


/* Read a line into pPos; the line will start with non-white, and will
 * not contain a comment
 */
short NEAR PASCAL ReadLine(short fh, DWORD dwPos, PSTR pPos, short nSize)
{
  DWORD dwSavePos = dwPos;
  PSTR pStart, pEnd, pTemp;
  short nSaveSize;

  /* Account for a terminating NULL
   */
  nSaveSize = --nSize;
  pStart = pPos;

SeekAndRead:
  dwPos += pPos - pStart;
  CPLSeek(fh, dwPos, SEEK_BEG);                 /* Get to file position */

  if ((nSize = CPLRead(fh, (LPSTR)(pPos=pStart), nSize)) <= 0)
      return(RL_SECTION_END);
  *(pEnd = pPos + nSize) = '\0';

  while (1)
    {
      if ((pPos=OFFSET(SkipWhite(pPos))) >= pEnd)
	  goto SeekAndRead;

      /* We have found a good line if this is not a comment
       */
      if (*pPos != ';')
	  break;

      for ( ; *pPos!='\n'; pPos=AnsiNext(pPos))
	{
	  if (pPos >= pEnd)
	    {
	      dwPos += pPos - pStart;
#ifdef DBCS
	      if (pPos > pEnd)
		{
		  dwPos -= 2;
		  CPLSeek(fh, dwPos, SEEK_BEG);
		}
#endif

	      if ((nSize = CPLRead(fh, (LPSTR)(pPos=pStart), nSize)) <= 0)
		  return(RL_SECTION_END);
	      *(pEnd = pPos + nSize) = '\0';
	    }
	}
    }

  if (*pPos == '[')
      return(RL_SECTION_END);

  /* This means I encountered a '\0' in the middle of the file
   */
  if (!(pTemp=OFFSET(TermLine(pPos, pEnd))))
      return(RL_SECTION_END);

  /* I'm using nSize!=nSaveSize to indicate EOF
   */
  if (pTemp>=pEnd && nSize==nSaveSize)
    {
      if (pPos == pStart)
	  return(RL_MORE_MEM);
      else
	  goto SeekAndRead;
    }

  *pTemp = '\0';
  lstrcpy(pStart, pPos);
  return((int)(dwPos-dwSavePos)+pTemp-pStart);
}


HANDLE FAR PASCAL ReadSetupInf(LPSTR pszSection)
{
   HANDLE hLocal, hTemp;
   char *pNext;
   char *pBegin;
   char *pEnd;
   short nSuccess;
   DWORD dwFilePos;
   DWORD dwFileLength;
   short fhSetupInf;

   if ((fhSetupInf = OpenSetupInf()) == -1)
   {
      /* It doesn't exist.  Put error message here. */
#if DEBUGMESSAGES
      MessageBox(NULL, (LPSTR)"SETUP.INF not available.",
                 (LPSTR)szCtlPanel, MB_OK | MB_ICONINFORMATION);
#endif
      return(0);
   }

   if (! (dwFilePos = FindSection(fhSetupInf, pszSection)))
   {
      CPLClose(fhSetupInf);
      return(0);
   }

   dwFileLength = CPLSeek(fhSetupInf, 0L, SEEK_END);

   if (! (hLocal = LocalAlloc(LMEM_MOVEABLE | LMEM_ZEROINIT, READ_BUFSIZE)))
   {
      CPLClose(fhSetupInf);
      return(0);
   }

   pBegin = pNext = LocalLock(hLocal);
   pEnd = pBegin + LocalSize(hLocal) - 1;    // Leave space for NULL.

   while (nSuccess = ReadLine(fhSetupInf, dwFilePos, pNext, pEnd - pNext))
   {
      switch (nSuccess)
      {
         case RL_MORE_MEM:
            (WORD)pNext -= pBegin;
            LocalUnlock(hLocal);
            if (! LocalReAlloc(hLocal, LocalSize(hLocal)+READ_BUFSIZE,
		  LMEM_ZEROINIT))
	    {
	       LocalFree(hLocal);
               return(NULL);
	    }
            pBegin = LocalLock(hLocal);
            pEnd = pBegin + LocalSize(hLocal);
            pNext += (WORD)pBegin;
            break;

         case RL_SECTION_END:
            goto FileEndReached;
            break;

         default:
            if ((dwFilePos += nSuccess) < dwFileLength)
               pNext += lstrlen((LPSTR)pNext) + 1;
            else
               goto FileEndReached;

            break;
      }
   }

FileEndReached:

   *pNext = '\0';          // Double NULL termination.
   CPLClose(fhSetupInf);
   LocalUnlock(hLocal);

   // Resize to take up only as much memory as needed.
   if (hTemp = LocalReAlloc(hLocal, pNext + 1 - pBegin, LMEM_MOVEABLE))
      hLocal = hTemp;

   return(hLocal);
}


/* This reads a section of setup.inf (control.inf) into a listbox
 * and puts the names into a listbox or combobox; just pass in
 * LB(CB)_ADDSTRING(INSERTSTRING).  If the box is sorted, then
 * ADDSTRING will put it in sorted order.  INSERTSTRING will put
 * it in setup.inf order.
 */
int FAR PASCAL ReadSetupInfIntoLBs(HWND hLBName, HWND hLBDBase, WORD wAddMsg, LPSTR pszSection, WORD (FAR PASCAL *lpfnGetName)(LPSTR, LPSTR))
{
   int nEntries = 0;
   int nPlace;
   short fhSetupInf, nSuccess;
   DWORD dwFileLength, dwFilePos;
   HANDLE hLocal, hTemp;
   PSTR pLocal;
   char szName[256];
   WORD wDelMsg, wSize;

   // Determine the delete message (listbox or combobox).
   wDelMsg = (wAddMsg == LB_ADDSTRING || wAddMsg == LB_INSERTSTRING) ?
             LB_DELETESTRING : CB_DELETESTRING;

   // Open the file and search for the given section and determine the length.

   if ((fhSetupInf = OpenSetupInf()) == -1)
      goto Error1;

   if (! (dwFilePos = FindSection(fhSetupInf, pszSection)))
      goto Error2;

   dwFileLength = CPLSeek(fhSetupInf, 0L, SEEK_END);

   // Allocate some memory for reading a line.

   if (! (hLocal = LocalAlloc(LMEM_MOVEABLE, wSize = READ_BUFSIZE)))
      goto Error2;

   pLocal = LocalLock(hLocal);

   // Read a line at a time and add it to the listbox.

   while (1)
   {
      switch (nSuccess = ReadLine(fhSetupInf, dwFilePos, pLocal, wSize))
      {
         case 0:
            goto FileEndReached;

         case RL_MORE_MEM:
            /* We should never get to here with reasonable length lines.
             * If we do get here and are unable to grow the buffer, we must
             * exit.
             */
            LocalUnlock(hLocal);
            if (! (hTemp = LocalReAlloc(hLocal, wSize += READ_BUFSIZE, LMEM_MOVEABLE)))
               goto Error3;
            pLocal = LocalLock(hLocal = hTemp);
            break;

         case RL_SECTION_END:
            goto FileEndReached;
            break;

         default:
            /* Get the name; add the name (possibly in sorted order);
             * add the inf string, and increment nEntries if successful,
             * delete the name otherwise; update the file position.
             */
            (*lpfnGetName)((LPSTR)szName, (LPSTR)pLocal);
            if ((nPlace = (int)SendMessage(hLBName, wAddMsg, -1,
		  (DWORD)(LPSTR)szName))
                >= 0)
            {
               if ((int)SendMessage(hLBDBase, LB_INSERTSTRING, nPlace,
		     (DWORD)(LPSTR)pLocal)
                   >= 0)
                  ++nEntries;
               else
                  SendMessage(hLBName, wDelMsg, nPlace, 0L);
            }
            if ((dwFilePos += nSuccess) >= dwFileLength)
               goto FileEndReached;

            break;
      }
   }

FileEndReached:
   LocalUnlock(hLocal);

Error3:
   LocalFree(hLocal);

Error2:
   CPLClose(fhSetupInf);

Error1:
   return(nEntries);
}


short FAR PASCAL FillFromControlIni(HWND hLBox, LPSTR lpszSection, short nAddMsg)
{
  char szItem[MAX_SCHEMESIZE];
  short nCount;
  short nSize = 0;
  HANDLE hLocal = 0;
  char *pszItem = 0;

  if (!(hLocal = LocalAlloc(LMEM_MOVEABLE, nSize += 4096)))
      return(LB_ERRSPACE - 1);
  if (!(pszItem = LocalLock(hLocal)))
    {
      LocalFree(hLocal);
      return(LB_ERRSPACE - 2);
    }
  do
    {
      nCount = GetPrivateProfileString(lpszSection, NULL, MYNUL, pszItem, nSize, pszCtlIni);
      if (nCount >= nSize)
        {
          LocalUnlock(hLocal);
          if (!(hLocal = LocalReAlloc(hLocal, nSize += 4096, LMEM_MOVEABLE)))
              return(LB_ERRSPACE - 1);
          if (!(pszItem = LocalLock(hLocal)))
            {
              nCount = LB_ERRSPACE - 2;
              goto onlyfree;
            }
          nCount = nSize;
        }
    } while (nCount == nSize);

  while(*pszItem)                         /* while not eolist */
    {
      nSize = lstrlen(pszItem);
      GetPrivateProfileString(lpszSection, pszItem, MYNUL, (szItem + nSize + 1), MAX_SCHEMESIZE, pszCtlIni);

      if (*(szItem+nSize+1))                     /* there's a RHS here */
        {
          lstrcpy(szItem, pszItem);
          szItem[nSize] = '=';
          if ((nCount =
                  (short) SendMessage(hLBox, nAddMsg, 0, (LONG)(LPSTR)szItem))
                                                                    < LB_OKAY)
              goto getout;
        }

      pszItem += nSize + 1;                    /* advance to next LHS */
    }
getout:
  LocalUnlock(hLocal);
onlyfree:
  LocalFree(hLocal);
  return(nCount);
}
