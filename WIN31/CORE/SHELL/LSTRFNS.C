#include "windows.h"

/*
 * Private Functions: these are near calls
 * ChrCmp       - Case sensitive character comparison for DBCS
 * ChrCmpI      - Case insensitive character comparison for DBCS
 * StrEndN      - Find the end of a string, but no more than n bytes
 * ReverseScan  - Find last occurrence of a byte in a string
 *
 * Public functions: these will be near calls if compiled small
 * model, far calls otherwise.
 * StrChr       - Find first occurrence of character in string
 * StrChrI      - Find first occurrence of character in string, case insensitive
 * StrRChr      - Find last occurrence of character in string
 * StrRChrI     - Find last occurrence of character in string, case insensitive
 * StrNCmp      - Compare n characters
 * StrNCmpI     - Compare n characters, case insensitive
 * StrNCpy      - Copy n characters
 * StrCmpN      - Compare n bytes
 * StrCmpNI     - Compare n bytes, case insensitive
 * StrCpyN      - Copy up to n bytes, don't end in LeadByte for DB char
 * StrStr       - Search for substring
 * StrStrI      - Search for substring case insensitive
 * StrRStr      - Reverse search for substring
 * StrRStrI     - Reverse search for substring case insensitive
 */

/*
 * Define STATIC in the makefile to get these two symbols
 */
#ifndef STATIC
#define STATIC static
#endif


/*
 * Define DBCS if you want the actual functions called
 */
#ifdef DBCS
#define FASTCALL PASCAL
#else
#define FASTCALL _fastcall
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((y), (x)-1)
#define IsDBCSLeadByte(x) ((x), FALSE)
#endif


/*
 * Use all case sensitive functions; define INSENS also to get all case
 * insensitive functions
 */
#ifdef ALL
#define CHR
#define CMP
#define CPY
#define STR
#define NCHARS
#endif


/*
 * This is so we can compare offsets if we know the segments are equal
 */
#define OFFSET(x) (LOWORD((DWORD)(x)))


/*
 * I'm cheating here to make some functions a little faster;
 * we won't have to push a word on the stack every time
 */
STATIC WORD gwMatch;


#if defined(CHR) || defined(STR)
/* 
 * ChrCmp -  Case sensitive character comparison for DBCS
 * Assumes   w1, gwMatch are characters to be compared
 * Return    FALSE if they match, TRUE if no match
 */
STATIC BOOL NEAR FASTCALL ChrCmp(WORD w1)
{
  /* Most of the time this won't match, so test it first for speed.
   */
  if (LOBYTE(w1) == LOBYTE(gwMatch))
    {
      if (IsDBCSLeadByte(LOBYTE(w1)))
        {
          return(w1 != gwMatch);
        }
      return FALSE;
    }
  return TRUE;
}
#endif


#if (defined(CHR) || defined(STR)) && defined(INSENS)
/* 
 * ChrCmpI - Case insensitive character comparison for DBCS
 * Assumes   w1, gwMatch are characters to be compared;
 *           HIBYTE of gwMatch is 0 if not a DBC
 * Return    FALSE if match, TRUE if not
 */
STATIC BOOL NEAR FASTCALL ChrCmpI(WORD w1)
{
  char sz1[3], sz2[3];

  if (IsDBCSLeadByte(sz1[0] = LOBYTE(w1)))
    {
      sz1[1] = HIBYTE(w1);
      sz1[2] = '\0';
    }
  else
      sz1[1] = '\0';

  *(WORD FAR *)sz2 = gwMatch;
  sz2[2] = '\0';
  return(lstrcmpi(sz1, sz2));
}
#endif


#if defined(CMP) || defined(CPY) || defined(STR)
/* 
 * StrEndN - Find the end of a string, but no more than n bytes
 * Assumes   lpStart points to start of null terminated string
 *           nBufSize is the maximum length
 * returns ptr to just after the last byte to be included
 */
STATIC LPSTR NEAR FASTCALL StrEndN(LPSTR lpStart, short nBufSize)
{
  LPSTR lpEnd;

  for (lpEnd = lpStart + nBufSize; *lpStart && OFFSET(lpStart) < OFFSET(lpEnd);
	lpStart = AnsiNext(lpStart))
    continue;   /* just getting to the end of the string */
  if (OFFSET(lpStart) > OFFSET(lpEnd))
    {
      /* We can only get here if the last byte before lpEnd was a lead byte
       */
      lpStart -= 2;
    }
  return(lpStart);
}
#endif


#if defined(STR)
/* 
 * ReverseScan - Find last occurrence of a byte in a string
 * Assumes   lpSource points to first byte to check (end of the string)
 *           wLen is the number of bytes to check
 *           bMatch is the byte to match
 * returns ptr to the last occurrence of ch in str, NULL if not found.
 */
STATIC LPSTR NEAR PASCAL ReverseScan(LPSTR lpSource, WORD wLen, BYTE bMatch)
{
  _asm
    {
	/* Load count */
	mov	cx,wLen
    jcxz ReverseScanFail    ; count is zero, return failure.

	/* Load up es:di, ax */
	les	di,lpSource
	mov	al,bMatch
	/* Set the direction flag based on bBackward
	 * Perform the search; return 0 if we reached the end of the string
	 * otherwise, return es:di+1
	 */
	std
	repne	scasb
	jne	ReverseScanFail     ; check result of last compare.

	inc	di
	mov	dx,es
	mov	ax,di
    jmp ReverseScanExit

ReverseScanFail:
	xor	ax,ax
	xor	dx,dx

	/* clear the direction flag and return
	 */
ReverseScanExit:
	cld
    }
    // returns dx:ax -- compiler warning
    if (0) return 0;	// optimized out, removes warning
}
#endif


#if defined(CHR) || defined(STR)
/* 
 * StrChr - Find first occurrence of character in string
 * Assumes   lpStart points to start of null terminated string
 *           wMatch  is the character to match
 * returns ptr to the first occurrence of ch in str, NULL if not found.
 */
LPSTR FAR PASCAL StrChr(LPSTR lpStart, WORD wMatch)
{
  gwMatch = wMatch;

  for ( ; *lpStart; lpStart = AnsiNext(lpStart))
    {
      if (!ChrCmp(*(LPWORD)lpStart))
          return(lpStart);
    }
  return (NULL);
}
#endif

#if defined(CHR) || defined(STR)
/* 
 * StrRChr - Find last occurrence of character in string
 * Assumes   lpStart points to start of string
 *           lpEnd   points to end of string (NOT included in search)
 *           wMatch  is the character to match
 * returns ptr to the last occurrence of ch in str, NULL if not found.
 */
LPSTR FAR PASCAL StrRChr(LPSTR lpStart, LPSTR lpEnd, WORD wMatch)
{
  LPSTR lpFound = NULL;

  if (!lpEnd)
      lpEnd = lpStart + lstrlen(lpStart);

  gwMatch = wMatch;

  for ( ; OFFSET(lpStart) < OFFSET(lpEnd); lpStart = AnsiNext(lpStart))
    {
      if (!ChrCmp(*(LPWORD)lpStart))
          lpFound = lpStart;
    }
  return (lpFound);
}
#endif

#if (defined(CHR) || defined(STR)) && defined(INSENS)
/* 
 * StrChrI - Find first occurrence of character in string, case insensitive
 * Assumes   lpStart points to start of null terminated string
 *           wMatch  is the character to match
 * returns ptr to the first occurrence of ch in str, NULL if not found.
 */
LPSTR FAR PASCAL StrChrI(LPSTR lpStart, WORD wMatch)
{
  gwMatch = IsDBCSLeadByte(LOBYTE(wMatch)) ? wMatch : LOBYTE(wMatch);

  for ( ; *lpStart; lpStart = AnsiNext(lpStart))
    {
      if (!ChrCmpI(*(LPWORD)lpStart))
          return(lpStart);
    }
  return (NULL);
}
#endif

#if (defined(CHR) || defined(STR)) && defined(INSENS)
/* 
 * StrRChrI - Find last occurrence of character in string, case insensitive
 * Assumes   lpStart points to start of string
 *           lpEnd   points to end of string (NOT included in search)
 *           wMatch  is the character to match
 * returns ptr to the last occurrence of ch in str, NULL if not found.
 */
LPSTR FAR PASCAL StrRChrI(LPSTR lpStart, LPSTR lpEnd, WORD wMatch)
{
  LPSTR lpFound = NULL;

  if (!lpEnd)
      lpEnd = lpStart + lstrlen(lpStart);

  gwMatch = IsDBCSLeadByte(LOBYTE(wMatch)) ? wMatch : LOBYTE(wMatch);

  for ( ; OFFSET(lpStart) < OFFSET(lpEnd); lpStart = AnsiNext(lpStart))
    {
      if (!ChrCmpI(*(LPWORD)lpStart))
          lpFound = lpStart;
    }
  return (lpFound);
}
#endif

#if defined(CHR) || defined(STR)
// StrCSpn: return index to first char of lpStr that is present in lpSet.
// Includes the NUL in the comparison; if no lpSet chars are found, returns
// the index to the NUL in lpStr.
// Just like CRT strcspn.
//
short FAR PASCAL StrCSpn(LPSTR lpStr, LPSTR lpSet)
{
	// nature of the beast: O(lpStr*lpSet) work
	LPSTR lp = lpStr;
	if (!lpStr || !lpSet)
		return 0;

	while (*lp)
	{
		if (StrChr(lpSet, *(LPWORD)lp))
			return (int)(lp-lpStr);
		lp = AnsiNext(lp);
	}

	return (int)(lp-lpStr); // ==lstrlen(lpStr)
}
#endif

#if (defined(CHR) || defined(STR)) && defined(INSENS)
// StrCSpnI: case-insensitive version of StrCSpn.
//
short FAR PASCAL StrCSpnI(LPSTR lpStr, LPSTR lpSet)
{
	// nature of the beast: O(lpStr*lpSet) work
	LPSTR lp = lpStr;
	if (!lpStr || !lpSet)
		return 0;

	while (*lp)
	{
		if (StrChrI(lpSet, *(LPWORD)lp))
			return (int)(lp-lpStr);
		lp = AnsiNext(lp);
	}

	return (int)(lp-lpStr); // ==lstrlen(lpStr)
}
#endif

#if defined(CMP)
/*
 * StrCmpN      - Compare n bytes
 *
 * returns   See lstrcmp return values.
 */
short FAR PASCAL StrCmpN(LPSTR lpStr1, LPSTR lpStr2, short nChar)
{
  char cHold1, cHold2;
  short i;
  LPSTR lpEnd1, lpEnd2;

  cHold1 = *(lpEnd1 = StrEndN(lpStr1, nChar));
  cHold2 = *(lpEnd2 = StrEndN(lpStr2, nChar));
  *lpEnd1 = *lpEnd2 = '\0';
  i = lstrcmp(lpStr1, lpStr2);
  *lpEnd1 = cHold1;
  *lpEnd2 = cHold2;
  return(i);
}
#endif

#if defined(CMP) && defined(INSENS)
/*
 * StrCmpNI     - Compare n bytes, case insensitive
 *
 * returns   See lstrcmpi return values.
 */
short FAR PASCAL StrCmpNI(LPSTR lpStr1, LPSTR lpStr2, short nChar)
{
  char cHold1, cHold2;
  short i;
  LPSTR lpEnd1, lpEnd2;

  cHold1 = *(lpEnd1 = StrEndN(lpStr1, nChar));
  cHold2 = *(lpEnd2 = StrEndN(lpStr2, nChar));
  *lpEnd1 = *lpEnd2 = '\0';
  i = lstrcmpi(lpStr1, lpStr2);
  *lpEnd1 = cHold1;
  *lpEnd2 = cHold2;
  return(i);
}
#endif

#if defined(CPY)
/*
 * StrCpyN      - Copy up to N bytes, don't end in LeadByte for DB char
 *
 * Assumes   lpDest points to buffer of nBufSize bytes (including NULL)
 *           lpSource points to string to be copied.
 * returns   Number of bytes copied, NOT including NULL
 *
 * NOTE! StrCpyN copies up to N BYTES, StrNCpy copies up to N CHARS!
 */
short FAR PASCAL StrCpyN(LPSTR lpDest, LPSTR lpSource, short nBufSize)
{
  LPSTR lpEnd;
  char cHold;

  if (nBufSize < 0)
      return(nBufSize);

  lpEnd = StrEndN(lpSource, nBufSize);
  cHold = *lpEnd;
  *lpEnd = '\0';
  lstrcpy(lpDest, lpSource);
  *lpEnd = cHold;
  return(lpEnd - lpSource);
}
#endif

#if defined(NCHARS) && defined(CMP)
/*
 * StrNCmp      - Compare n characters
 *
 * returns   See lstrcmp return values.
 */
short FAR PASCAL StrNCmp(LPSTR lpStr1, LPSTR lpStr2, short nChar)
{
  char cHold1, cHold2;
  short i;
  LPSTR lpsz1 = lpStr1, lpsz2 = lpStr2;

  for (i = 0; i < nChar; i++)
    {
      /* If we hit the end of either string before the given number
       * of bytes, just return the comparison
       */
      if (!*lpsz1 || !*lpsz2)
          return(lstrcmp(lpStr1, lpStr2));
      lpsz1 = AnsiNext(lpsz1);
      lpsz2 = AnsiNext(lpsz2);
    }

  cHold1 = *lpsz1;
  cHold2 = *lpsz2;
  *lpsz1 = *lpsz2 = '\0';
  i = lstrcmp(lpStr1, lpStr2);
  *lpsz1 = cHold1;
  *lpsz2 = cHold2;
  return(i);
}
#endif

#if defined(NCHARS) && defined(CMP) && defined(INSENS)
/*
 * StrNCmpI     - Compare n characters, case insensitive
 *
 * returns   See lstrcmpi return values.
 */
short FAR PASCAL StrNCmpI(LPSTR lpStr1, LPSTR lpStr2, short nChar)
{
  char cHold1, cHold2;
  short i;
  LPSTR lpsz1 = lpStr1, lpsz2 = lpStr2;

  for (i = 0; i < nChar; i++)
    {
      /* If we hit the end of either string before the given number
       * of bytes, just return the comparison
       */
      if (!*lpsz1 || !*lpsz2)
          return(lstrcmpi(lpStr1, lpStr2));
      lpsz1 = AnsiNext(lpsz1);
      lpsz2 = AnsiNext(lpsz2);
    }

  cHold1 = *lpsz1;
  cHold2 = *lpsz2;
  *lpsz1 = *lpsz2 = '\0';
  i = lstrcmpi(lpStr1, lpStr2);
  *lpsz1 = cHold1;
  *lpsz2 = cHold2;
  return(i);
}
#endif

#if defined(NCHARS) && defined(CPY)
/*
 * StrNCpy      - Copy n characters
 *
 * returns   Actual number of characters copied
 *
 * NOTE! StrCpyN copies up to N BYTES, StrNCpy copies up to N CHARS!
 */
short FAR PASCAL StrNCpy(LPSTR lpDest, LPSTR lpSource, short nChar)
{
  char cHold;
  short i;
  LPSTR lpch = lpSource;

  if (nChar < 0)
      return(nChar);

  for (i = 0; i < nChar; i++)
    {
      if (!*lpch)
          break;
      lpch = AnsiNext(lpch);
    }

  cHold = *lpch;
  *lpch = '\0';
  lstrcpy(lpDest, lpSource);
  *lpch = cHold;
  return(i);
}
#endif

#if defined(STR) && defined(CMP)
/*
 * StrStr      - Search for first occurrence of a substring
 *
 * Assumes   lpSource points to source string
 *           lpSrch points to string to search for
 * returns   first occurrence of string if successful; NULL otherwise
 */
LPSTR FAR PASCAL StrStr(LPSTR lpFirst, LPSTR lpSrch)
{
  WORD wLen;
  WORD wMatch;

  wLen = lstrlen(lpSrch);
  wMatch = *(LPWORD)lpSrch;

  for ( ; (lpFirst=StrChr(lpFirst, wMatch)) && StrCmpN(lpFirst, lpSrch, wLen);
	lpFirst=AnsiNext(lpFirst))
    continue; /* continue until we hit the end of the string or get a match */ 

  return(lpFirst);
}
#endif

#if defined(STR) && defined(CMP)
/*
 * StrRStr      - Search for last occurrence of a substring
 *
 * Assumes   lpSource points to the null terminated source string
 *           lpLast points to where to search from in the source string
 *           lpLast is not included in the search
 *           lpSrch points to string to search for
 * returns   last occurrence of string if successful; NULL otherwise
 */
LPSTR FAR PASCAL StrRStr(LPSTR lpSource, LPSTR lpLast, LPSTR lpSrch)
{
  WORD wLen;
  BYTE bMatch;

  wLen = lstrlen(lpSrch);
  bMatch = *lpSrch;

  if (!lpLast)
      lpLast = lpSource + lstrlen(lpSource);

  do
    {
      /* Return NULL if we hit the exact beginning of the string
       */
      if (lpLast == lpSource)
	  return(NULL);

      --lpLast;

      /* Break if we hit the beginning of the string
       */
      if (!(lpLast=ReverseScan(lpLast, OFFSET(lpLast)-OFFSET(lpSource)+1,
	    bMatch)))
	  break;

      /* Break if we found the string, and its first byte is not a tail byte
       */
      if (!StrCmpN(lpLast, lpSrch, wLen) &&
	    (lpLast==StrEndN(lpSource, OFFSET(lpLast)-OFFSET(lpSource))))
	  break;
    }
  while (1) ;

  return(lpLast);
}
#endif

#if defined(STR) && defined(CMP) && defined(INSENS)
/*
 * StrStrI   - Search for first occurrence of a substring, case insensitive
 *
 * Assumes   lpFirst points to source string
 *           lpSrch points to string to search for
 * returns   first occurrence of string if successful; NULL otherwise
 */
LPSTR FAR PASCAL StrStrI(LPSTR lpFirst, LPSTR lpSrch)
{
  WORD wLen;
  WORD wMatch;

  wLen = lstrlen(lpSrch);
  wMatch = *(LPWORD)lpSrch;

  for ( ; (lpFirst=StrChrI(lpFirst, wMatch)) && StrCmpNI(lpFirst, lpSrch, wLen);
	lpFirst=AnsiNext(lpFirst))
      continue; /* continue until we hit the end of the string or get a match */

  return(lpFirst);
}
#endif

#if defined(STR) && defined(CMP) && defined(INSENS)
/*
 * StrRStrI      - Search for last occurrence of a substring
 *
 * Assumes   lpSource points to the null terminated source string
 *           lpLast points to where to search from in the source string
 *           lpLast is not included in the search
 *           lpSrch points to string to search for
 * returns   last occurrence of string if successful; NULL otherwise
 */
LPSTR FAR PASCAL StrRStrI(LPSTR lpSource, LPSTR lpLast, LPSTR lpSrch)
{
    LPSTR lpFound = NULL, lpEnd;
    char cHold;

    if (!lpLast)
        lpLast = lpSource + lstrlen(lpSource);

    if (lpSource >= lpLast || *lpSrch == 0)
        return NULL;

    lpEnd = StrEndN(lpLast, lstrlen(lpSrch)-1);
    cHold = *lpEnd;
    *lpEnd = 0;

    while ((lpSource = StrStrI(lpSource, lpSrch)) &&
          OFFSET(lpSource) < OFFSET(lpLast))
    {
        lpFound = lpSource;
        lpSource = AnsiNext(lpSource);
    }
    *lpEnd = cHold;
    return lpFound;
}
#endif

