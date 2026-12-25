/*
 *  dbf.c
 *
 *  Implements shell association and class registration API's
 */

#include <windows.h>

#define INTERNAL
#include "shell.h"
#undef INTERNAL

#define MAX_HASH_LENGTH 39
#define MAX_KEY_LENGTH 64	/* Must be greater than HASH_LEN */
#define WININITIMEOUT 1000

#if 0
#define DEBUG
#define PARANOID
#define DEBUGBREAK
#endif

#ifdef DEBUG
#define DBGif(c,n)  if (c) DebugError n
#else
#define DBGif(c,n)
#ifdef PARANOID
#undef PARANOID
#endif
#endif

#ifdef NODAMNHACKS
#define UpdateFromWinIni()
#define UpdateWinIni()
#else
void near pascal UpdateFromWinIni(void);
void near pascal UpdateWinIni(void);

WORD iClassesKey = NULL;

char szNil[] = "";
char szEmbedding[] = "embedding";
char szServerKey[] = "\\protocol\\StdFileEditing\\server";
#endif

#define HONLY (GMEM_LOWER|GMEM_MOVEABLE|GMEM_DISCARDABLE|GMEM_SHARE)
#define SHELL_SIG (0xf43e)

WORD iFirstDelete = NULL;
WORD wInitSig = 0;

extern VOID FAR PASCAL DOS3Call(VOID);

void near pascal GetString(WORD istr, LPSTR lpD, WORD cchMax);
VOID NEAR PASCAL DeleteString(WORD istr);
LPSTR NEAR PASCAL VerifyKey(LPSTR lpK);

int NEAR PASCAL MyRename(LPSTR szOld, LPSTR szNew);
int NEAR PASCAL MyDelete(LPSTR szOld);
LONG FAR PASCAL WriteDBFile(void);
WORD NEAR PASCAL WEPC(WORD wDS);

#pragma alloc_text(_WEP, MyRename)
#pragma alloc_text(_WEP, MyDelete)
#pragma alloc_text(_WEP, WriteDBFile)
#pragma alloc_text(_WEP, WEPC)


/* Rename szOld to szNew using the DOS call.  Returns 0 on success,
 * DOS error code on failure
 */
int NEAR PASCAL MyRename(LPSTR szOld, LPSTR szNew)
{
_asm	push	ds
_asm	lds	dx,szOld
_asm	les	di,szNew
_asm	mov	ah,56h
_asm	call	DOS3Call
_asm	jc	RenameError
_asm	xor	ax,ax
RenameError:
_asm	pop	ds
  if(0)return(0);
}


/* Delete szOld using the DOS call.  Returns 0 on success,
 * DOS error code on failure
 */
int NEAR PASCAL MyDelete(LPSTR szOld)
{
_asm	push	ds
_asm	lds	dx,szOld
_asm	mov	ah,41h
_asm	call	DOS3Call
_asm	jc	DeleteError
_asm	xor	ax,ax
DeleteError:
_asm	pop	ds
  if(0)return(0);
}


LONG FAR PASCAL WriteDBFile(void)
{
   HANDLE hDBTemp;
   LPSTR lpDBTemp;
   LONG err = ERROR_OUTOFMEMORY;
   int hFile, hTemp;
   int i = 0;

   header.dwNodeTable = sizeof(header);
   header.dwStringValue = sizeof(header)+header.dwNTSize*sizeof(NODE);

   /* We need to alloc this in case it is called from the WEP
    * (there will be almost no stack space)
    */
   if (!(hDBTemp=GlobalAlloc(GMEM_MOVEABLE|GMEM_DDESHARE, 144)))
       goto Error1;
   if (!(lpDBTemp=GlobalLock(hDBTemp)))
       goto Error2;

   err = ERROR_CANTWRITE;

   GetTempFileName((BYTE)(TF_FORCEDRIVE|szDB[0]), "reg", 0, lpDBTemp);
   if((hFile=_lcreat(lpDBTemp, 0)) == -1)
      goto Error3;

   /* Write out the reg.dat to a temp file
    */
   if(_lwrite(hFile, (LPSTR)&header, sizeof(HEADER)) != sizeof(HEADER))
      goto Error4;

   if((DWORD)_lwrite(hFile,(LPSTR)lpTable, LOWORD(header.dwNTSize)*sizeof(NODE))
         != header.dwNTSize*sizeof(NODE)
         || (DWORD)_lwrite(hFile, (LPSTR)lpStrings, LOWORD(header.dwSVSize))
         != header.dwSVSize)
      goto Error4;

   _lclose(hFile);
   /* Make sure the file exists before declaring an error deleting it
    */
   if ((hTemp=_lopen(szDB, OF_READ)) != -1) {
      _lclose(hTemp);

      if (MyDelete(szDB))
	 goto Error5;
   }
   if (MyRename(lpDBTemp, szDB))
      goto Error5;
   err = ERROR_SUCCESS;
   goto Error3;

Error4:
   _lclose(hFile);
Error5:
   MyDelete(lpDBTemp);
Error3:
   GlobalUnlock(hDBTemp);
Error2:
   GlobalFree(hDBTemp);
Error1:
   return(err);
}


// this is in a fixed segment. Note that whoever calls this must restore DS
WORD NEAR PASCAL WEPC(WORD wDS)
{
  if (GetWinFlags() & WF_PMODE)
    {
      /* Check to see if the ds selector is long enough before doing
       * any reading
       */
_asm	mov	ax,wDS
_asm	lsl	bx,ax
_asm	jnz	ExitWEPC
_asm	cmp	bx,offset wInitSig+2
_asm	jb	ExitWEPC
    }
  else
    {
_asm	mov	ax,wDS
    }
_asm	mov	ds,ax

  if (wInitSig != SHELL_SIG)
      goto ExitWEPC;

  if (fDBDirty)
    {
      lpTable = (LPNODE)GlobalLock(hNodeTable);
      lpStrings = GlobalLock(hStringValues);

      WriteDBFile();

      GlobalUnlock(hNodeTable);
      GlobalUnlock(hStringValues);
    }

ExitWEPC:
  return(1);
}


BOOL FAR PASCAL RInit(HANDLE hInst)
{
    int cch;
    int hFile;

    hInstance = hInst;

    GetWindowsDirectory(szDB,sizeof(szDB));

    cch = lstrlen(szDB);
    if (*AnsiPrev(szDB, szDB+cch) != '\\')
      {
	szDB[cch++] = '\\';
      }

    if (!LoadString(hInstance, IDS_DBNAME, szDB+cch, 13))
	return FALSE;

    if (!(hNodeTable = GlobalAlloc(HONLY,0L)))
	return FALSE;

    if (!(hStringValues = GlobalAlloc(HONLY,0L)))
	return FALSE;

    hFile = _lopen(szDB,0);
    if (hFile < 0)
      {
	HANDLE hResInfo;
	HANDLE hRes;
	LPSTR lpRes;
	WORD cb;

	hResInfo = FindResource(hInst,(LPSTR)100L,(LPSTR)100L);
	if (!hResInfo)
	    return FALSE;

	hRes = LoadResource(hInst,hResInfo);
	if (!hRes)
	    return FALSE;

	cb = (WORD)SizeofResource(hInst,hResInfo);

	lpRes = LockResource(hRes);
	if (!lpRes)
	    return FALSE;

	hFile = _lcreat(szDB,0);
	if (hFile >= 0) {

  	  if (_lwrite(hFile,lpRes,cb) != cb)
	    {
	      _lclose(hFile);
	      return FALSE;
	    }
	}

	UnlockResource(hRes);
	FreeResource(hRes);
	_lclose(hFile);

#ifdef LATER
	/* Initially create with ".classes" key so that
	 * we will look in the Win.INI "Embedding" section.
	 */
	RegCreateKey(0L, (LPSTR)".classes", &hkey);
	RegCloseKey(hkey);
#endif
      }
    else {
        _lclose(hFile);
    }

    wInitSig = SHELL_SIG;

    return TRUE;
}

#ifdef DEBUG

#if defined(FATALBREAK)
int debugbreak = 2;
#elif defined(DEBUGBREAK)
int debugbreak = 1;
#else
int debugbreak = 0;
#endif

void near cdecl DebugError(LPSTR lpErr, ...)
{
    char szT[256];
    LPSTR lpT;

    lpT = (LPSTR)(&lpErr+1);
    wvsprintf(szT,lpErr,lpT);
    OutputDebugString(szT);

    switch (debugbreak)
      {
    case 2:
	FatalExit(0xCC00);
	break;

    case 1:
	DebugBreak();
	break;
      }
}

#define DbgErr(n)	DebugError n
#else
#define DbgErr(n)	
#endif

/* We should define this after 3.1 ships for deep tree structures
 * This is a robusted issue
 */
#ifdef NORECURSE
#define LEVEL_STEP 32

/* Assumes inode is a valid node in the tree structure
 */
BOOL NEAR PASCAL VerifyTree(WORD inode, LPWORD lpFlags)
{
  HANDLE hLevel, hTemp;
  LPWORD lpLevel;
  WORD iTemp;
  int nLevels;
  int nLevel = 0;
  BOOL bRet = FALSE;

  /* BUG: we are going to return BADDB instead of OUTOFMEM
   */
  if (!(hLevel=GlobalAlloc(GMEM_MOVEABLE, (nLevels=LEVEL_STEP)*sizeof(WORD))))
      goto DoReturn;
  lpLevel = GlobalLock(hLevel);

  while (TRUE)
    {
      /* check the node
       */
      if (inode >= (WORD)header.dwNTSize)
	{
	  DbgErr(("NODE OUT OF RANGE\r\n"));
	  goto UnlockMem;
	}
      if (lpFlags[inode])
	{
	  DBGif (lpFlags[inode]<=header.nHash, ("Tree Node %d collides with string list %d\r\n", inode, lpFlags[inode]));
	  DBGif (lpFlags[inode]> header.nHash, ("Tree node %d in multiple subtrees\r\n"));
	  goto UnlockMem;
	}

      iTemp = lpTable[inode].key.iKey;
      if (!lpFlags[iTemp] || lpFlags[iTemp]>header.nHash ||
	    !lpTable[iTemp].str.cb)
	{
	  DbgErr(("Bad key name\r\n"));
	  goto UnlockMem;
	}
      ++lpTable[iTemp].str.cRef;

      if (iTemp = lpTable[inode].key.iValue)
	{
	  if (!lpFlags[iTemp] || lpFlags[iTemp]>header.nHash)
	    {
	      DbgErr(("Bad key value\r\n"));
	      goto UnlockMem;
	    }
	  if (lpTable[iTemp].str.cb)
	      ++lpTable[iTemp].str.cRef;
	  else
	      lpTable[inode].key.iValue = NULL;
	}

      lpFlags[inode] = inode;

      /* now go to the next node; go to the child first, then the next sibling;
       * if there is no sibling, then go up the parent list until you find
       * a sibling
       */
      if (iTemp=lpTable[inode].key.iChild)
	{
	  if (nLevel >= nLevels)
	    {
	      GlobalUnlock(hLevel);
	      if (!(hTemp=GlobalReAlloc(hLevel,
		    (nLevels+=LEVEL_STEP)*sizeof(WORD), GMEM_MOVEABLE)))
		  goto FreeMem;;
	      lpLevel = (LPWORD)GlobalLock(hLevel=hTemp);
	    }

	  lpLevel[nLevel++] = inode;
	}
      else
	{
	  while (!(iTemp=lpTable[inode].key.iNext))
	    {
	      if (!nLevel)
		{
		  bRet = TRUE;
		  goto UnlockMem;
		}
	      inode = lpLevel[--nLevel];
	    }
	}

      inode = iTemp;
    }

UnlockMem:
  GlobalUnlock(hLevel);
FreeMem:
  GlobalFree(hLevel);
DoReturn:
  return(bRet);
}
#else
BOOL NEAR PASCAL VerifyTree(WORD inode, LPWORD lpFlags)
{
  WORD iString;

  for ( ; inode; inode=lpTable[inode].key.iNext)
    {
      if (inode >= (WORD)header.dwNTSize)
	{
	  DbgErr(("NODE OUT OF RANGE\r\n"));
	  return(FALSE);
	}
      if (lpFlags[inode])
	{
	  DBGif (lpFlags[inode]<=header.nHash, ("Tree Node %d collides with string list %d\r\n", inode, lpFlags[inode]));
	  DBGif (lpFlags[inode]> header.nHash, ("Tree node %d in multiple subtrees\r\n"));
	  return(FALSE);
	}

      iString = lpTable[inode].key.iKey;
      if (!lpFlags[iString] || lpFlags[iString]>header.nHash ||
	    !lpTable[iString].str.cb)
	{
	  DbgErr(("Bad key name\r\n"));
	  return(FALSE);
	}
      ++lpTable[iString].str.cRef;

      if (iString = lpTable[inode].key.iValue)
	{
	  if (!lpFlags[iString] || lpFlags[iString]>header.nHash)
	    {
	      DbgErr(("Bad key value\r\n"));
	      return(FALSE);
	    }
	  if (lpTable[iString].str.cb)
	      ++lpTable[iString].str.cRef;
	  else
	      lpTable[inode].key.iValue = NULL;
	}

      lpFlags[inode] = inode;
      if (!VerifyTree(lpTable[inode].key.iChild, lpFlags))
	  return(FALSE);
    }

  return(TRUE);
}
#endif

BOOL NEAR PASCAL RealVerifyNodeStructure(void)
{
  HANDLE hT;
  LPWORD lpFlags;
  WORD i, j;
  BOOL bVerified = FALSE;
  LPSTR lpStr, lpEnd, lpNext;
  WORD inode, irgb, cb;

  DbgErr(("Shell.dll RVNS\r\n"));

  /* The rest of this code assumes this
   */
  if ((header.dwNTSize*sizeof(NODE))>0xfff0L ||
	(WORD)header.dwNTSize<=header.nHash)
    {
      DbgErr(("Node table size out of bounds\r\n"));
      return(FALSE);
    }

  /* We need some memory to store information about each node
   * return TRUE on failure, because if there is this little memory,
   * a bad reg.dat is the least of the user's worries
   */
  hT = GlobalAlloc(GHND, 2*header.dwNTSize);
  if (!hT)
    {
      DbgErr(("Not enough memory to verify node structure\r\n"));
      return(TRUE);
    }
  lpFlags = (LPWORD)GlobalLock(hT);

  /* Go through each of the string table chains, verify sanity,
   * and set the usage count to zero; the actual usage count will
   * be set as we go through the node structure, and we will remove
   * unused strings later.
   */
  for (j=1; j<=header.nHash; ++j)
    {
      lpFlags[j] = j;

      for (i=lpTable[j].str.iNext; i!=j; i=lpTable[i].str.iNext)
	{
	  if (i >= (WORD)header.dwNTSize)
	    {
	      DbgErr(("String node outside table\r\n"));
	      goto UnrecoverableError;
	    }
	  if (i <= header.nHash)
	    {
	      DBGif (i, ("string list %d crosses to %d at %d\r\n", j, i, i));
	      DBGif (!i, ("string %d in list %d points around to 0\r\n",i,j));
	      goto UnrecoverableError;
	    }
	  if (lpFlags[i])
	    {
	      DBGif (lpFlags[i]==j, ("string list %d circular at %d\r\n",j,i));
	      DBGif (lpFlags[i]!=j, ("string list %d crosses to %d at %d\r\n", j, lpFlags[i], i));
	      goto UnrecoverableError;
	    }

	  DBGif (!lpTable[i].str.cb  , ("String %d is empty\r\n",i));
	  DBGif (!lpTable[i].str.cRef, ("String %d has a 0 reference count\r\n",i));

	  /* Check that irgb is in bounds, and so is irgb+cb
	   */
	  irgb = lpTable[i].str.irgb;
	  cb   = lpTable[i].str.cb  ;
	  if (irgb<2 || irgb>(WORD)header.dwSVSize ||
		irgb+cb>(WORD)header.dwSVSize || irgb+cb<irgb)
	    {
	      DbgErr(("String %d outside of string segment\r\n",i));
	      goto UnrecoverableError;
	    }
	  if ((*(LPWORD)(lpStrings + lpTable[i].str.irgb - 2)) != (i<<1)+1)
	    {
	      DbgErr(("String does not point back to node: %d\r\n",i));
	      goto UnrecoverableError;
	    }

	  lpTable[i].str.cRef = 0;
	  lpFlags[i] = j;
	}
    }

  /* check node tree
   */
  if (!VerifyTree(lpTable[0].key.iChild, lpFlags))
      goto UnrecoverableError;

  /* Mark unused string nodes to add to the free list
   */
  for (j=1; j<=header.nHash; ++j)
    {
      for (i=lpTable[j].str.iNext; i!=j; i=inode)
	{
	  inode = lpTable[i].str.iNext;

	  if (lpTable[i].str.cRef == 0)
	    {
	      lpTable[i].str.cRef = 1;
	      DeleteString(i);
	      lpFlags[i] = 0;
	    }
	}
    }

  /* Remove unused strings; we stop at 1 less than the size of the string
   * table because we read two bytes to get the inode
   */
  for (lpStr=lpNext=lpStrings, lpEnd=lpStrings+header.dwSVSize;
	lpStr<lpEnd; ++lpStr)
    {
      /* Skip NULLs */
      if (!*lpStr)
	  continue;

      /* Verify this points to a string node that points back to this string
       * if so, then skip ahead
       * We allocated dwSVSize+1 bytes, so we can always get this WORD without
       * GP faulting
       */
      inode = *(LPWORD)lpStr >> 1;
      if (inode<(WORD)header.dwNTSize &&
	    lpFlags[inode] && lpFlags[inode]<=header.nHash &&
	    lpTable[inode].str.irgb==LOWORD((DWORD)lpStr+2))
	{
	  /* Check if we have a string table entrye that starts in the middle
	   * of another string
	   */
	  if (lpStr < lpNext)
	      goto UnrecoverableError;
	  lpNext = lpStr + lpTable[inode].str.cb + 2;
	  continue;
	}

      /* NULL this memory for later recovery */
      if (lpStr >= lpNext)
	  *lpStr = '\0';
    }
  
  /* Make header.dwNTSize only as big as necessary
   */
  for (i=(WORD)header.dwNTSize-1; ; --i)
      if (lpFlags[i])
	  break;
  header.dwNTSize = i+1;

  /* store the unused nodes in the free list in ascending order
   */
  header.iFirstFree = NULL;
  for ( ; i>=1; --i)
    {
      if (!lpFlags[i])
	{
	  lpTable[i].fre.iNext = header.iFirstFree;
	  header.iFirstFree = i;
	}
    }

  bVerified = TRUE;

UnrecoverableError:
  GlobalUnlock(hT);
  GlobalFree(hT);

  return(bVerified);
}


#ifdef PARANOID
#define VerifyNodeStructure()	RealVerifyNodeStructure()
#else
// define the sucker into oblivion
#define VerifyNodeStructure()
#endif

/* This routine copies memory from one far pointer to another
 * WARNING: This assumes that the buffers are in different segments, or
 * the offset of the dest is less than the offset of the src, or there
 * is no overlap
 */
VOID FAR PASCAL RepeatMove(LPSTR lpDest, LPSTR lpSrc, WORD wBytes)
{
_asm {
/* Save DS, and load up ES:DI, DS:SI, and CX with the parameters */
      push    ds
      les     di,lpDest
      lds     si,lpSrc
      mov     cx,wBytes
      cld

/* Do a movsb if CX is odd, and then do movsw for CX/2 */
      shr     cx,1
      jnc     repm1
      movsb
      repm1:
      jcxz    repm2
      rep     movsw
      repm2:

/* Restore DS and return */
      pop     ds
   }
}


/* This does a strncpy
 * If the last char is a lead byte, it doesn't copy that
 */
VOID FAR PASCAL MyStrNCpy(LPSTR lpDst, LPSTR lpSrc, WORD wLen)
{
#ifdef DBCS
  LPSTR lpTmp, lpEnd;

  for (lpTmp=lpSrc, lpEnd=lpSrc+wLen; *lpTmp && AnsiNext(lpTmp)<=lpEnd;
        lpTmp=AnsiNext(lpTmp))
      /* do nothing */ ;
  wLen = lpTmp - lpSrc;
#else
  WORD wTmp;

  if ((wTmp=lstrlen(lpSrc)) < wLen)
      wLen = wTmp;
#endif

  RepeatMove(lpDst, lpSrc, wLen);
  *(lpDst+wLen) = '\0';
}


BOOL NEAR PASCAL RepeatComp(LPSTR lpDest, LPSTR lpSrc, WORD wBytes)
{
_asm {
/* Save DS, and load up ES:DI, DS:SI, and CX with the parameters */
	push	ds
	les	di,lpDest
	lds	si,lpSrc
	mov	cx,wBytes

/* Default return is FALSE */
	xor	ax,ax
	cld

/* Do cmpsw for CX/2 */
	mov	bx,cx
	shr	cx,1

	jcxz	repc1
	rep	cmpsw
	jnz	repc2
repc1:

/* Do the final cmpsb if wBytes is odd */
	test	bx,0x0001
	jz	repc3
	cmpsb
	jnz	repc2

repc3:
	mov	ax,1
repc2:

/* Restore DS and return */
	pop	ds
  }

  if (0) return(0);
}

int near pascal Compare(
    LPSTR lpS,
    int inode,
    int cb,
    BOOL bIsKey)
{
    LPSTR lpT;
    char cSave;
    BOOL bSame;

    /* fast-out for strings of different length
     */
    if (lpTable[inode].str.cb != (WORD)cb)
	return FALSE;

    lpT = (LPSTR)MAKELONG(lpTable[inode].str.irgb, HIWORD(lpStrings));
    /* Perform a case insensitive search for keys, case sensitive otherwise
     */
    if (bIsKey)
      {
	cSave = lpT[cb];
	lpT[cb] = '\0';
	bSame = !lstrcmpi(lpT, lpS);
	lpT[cb] = cSave;
	return(bSame);
      }
    else
	return(RepeatComp(lpS, lpT, cb));
}


/* If bIsKey is not FALSE, then we will Verify the string returned, which
 * will return NULL if there are any non-key values.  Make sure the string
 * is Verified before calling this with bIsKey set to TRUE
 */
DWORD near pascal FindString(LPSTR lpS, BOOL bIsKey)
{
  int hash, inode;
  LPSTR lpT;
  int cch;
  char szTemp[MAX_KEY_LENGTH+1];

  cch = lstrlen(lpS);

#ifdef OLD
  lpT = lpS;
#else
  MyStrNCpy(lpT = szTemp, lpS, MAX_HASH_LENGTH);
  AnsiUpper(szTemp);
#endif

  for (hash = 0; *lpT; lpT++)
      hash += *lpT;

  hash = inode = (hash % header.nHash) + 1;

  while ((inode=lpTable[inode].str.iNext) > (int)header.nHash)
    {
      /* Always return with the first match, since we add new strings
       * to the end of the hash list
       */
      if (Compare(lpS,inode,cch,bIsKey))
	{
#if 0
	  /* Actually, I can find no case where a string with extended
	   * characters compares case-insen with a string without them,
	   * except for the funny AE character in French.  However, since
	   * that is one extended char compared to two "regular" chars,
	   * the compare will fail on the string-length check, so we don't
	   * need to verify the string we are returned
	   */
	  if (!bIsKey ||
		(GetString(inode, szTemp, sizeof(szTemp)), VerifyKey(szTemp)))
#endif
	      return(MAKELONG(inode, 0));
	}
    }

  return(MAKELONG(0, hash));
}

void near pascal GetString(WORD istr, LPSTR lpD, WORD cchMax)
{
    LPSTR lpS;
    WORD wLen = 0;

    if (!cchMax)
	return;

    if (istr)
      {
	WORD cb;
	char cTemp;

	lpS = lpStrings + lpTable[istr].str.irgb;
	wLen = cb = lpTable[istr].str.cb;

	if (wLen > cchMax - 1)
	    wLen = cchMax - 1;

	cTemp = lpS[cb];
	lpS[cb] = '\0';
	MyStrNCpy(lpD, lpS, wLen);
	lpS[cb] = cTemp;
      }
    else
	*lpD = '\0';
}

VOID NEAR PASCAL DeleteString(WORD istr)
{
    WORD istrprev;
    WORD cbfree;
    LPSTR lpT;

    if (!istr)
	return;

    fDBDirty = TRUE;

    if (--lpTable[istr].str.cRef)
	return;

    /* zero out the bytes in the string; when the db is closed these get
     * removed and the string nodes get updated
     */
    if (lpTable[istr].str.cb)
      {
	lpT = lpStrings + lpTable[istr].str.irgb - 2;
	cbfree = lpTable[istr].str.cb + 2;

	while (cbfree--)
	    *lpT++ = 0;

      }

    DBGif(!lpTable[istr].str.cb,
	  ("Encountered empty string when deleting\r\n"));

    // go looking for the previous, the list is circular
    for (istrprev = lpTable[istr].str.iNext;
         istr != lpTable[istrprev].str.iNext;
         istrprev = lpTable[istrprev].str.iNext)
      ;

    lpTable[istrprev].str.iNext = lpTable[istr].str.iNext;
    lpTable[istr].fre.iNext = header.iFirstFree;
    header.iFirstFree = istr;

    VerifyNodeStructure();
}

WORD near pascal GetAFreeNode()
{
    HANDLE hT;
    WORD cb;
    WORD inode;

    if (!header.iFirstFree)
      {
	GlobalUnlock(hNodeTable);
	cb = sizeof(NODE)*(LOWORD(header.dwNTSize) + NT_DELTA);
	hT = GlobalReAlloc(hNodeTable,(DWORD)cb,GMEM_MOVEABLE|GMEM_ZEROINIT);
	if (!hT)
	  {
	    lpTable = (LPNODE)GlobalLock(hNodeTable);
	    return 0;
	  }
	hNodeTable = hT;
	header.iFirstFree = LOWORD(header.dwNTSize);
	header.dwNTSize += NT_DELTA;
	lpTable = (LPNODE)GlobalLock(hNodeTable);
	for (cb = 0; cb < NT_DELTA-1; cb++)
	  {
	    lpTable[cb+header.iFirstFree].fre.iNext
			       = cb + header.iFirstFree + 1;
	  }
	lpTable[cb+header.iFirstFree].fre.iNext = 0;
      }

    fDBDirty = 1;

    inode = header.iFirstFree;
    header.iFirstFree = lpTable[inode].fre.iNext;

    return inode;
}

WORD near pascal EnterKey(WORD iKeyParent, WORD iKeyName)
{
    WORD inode;

    inode = GetAFreeNode();
    if (!inode)
	return 0;

    lpTable[inode].key.iNext = lpTable[iKeyParent].key.iChild;
    lpTable[iKeyParent].key.iChild = inode;
    lpTable[inode].key.iChild = 0;
    lpTable[inode].key.iKey = iKeyName;
    lpTable[inode].key.iValue = 0;

    VerifyNodeStructure();

    return inode;
}

void near pascal UnlinkKey(WORD iKeyParent, WORD iKey)
{
    WORD FAR *pchange;

    if (iKeyParent == -1)
	return;

    fDBDirty = TRUE;

    pchange = &(lpTable[iKeyParent].key.iChild);
    while (*pchange != iKey)
      {
	pchange = &(lpTable[*pchange].key.iNext);
      }
    *pchange = lpTable[iKey].key.iNext;
}

void near pascal DeleteKey(WORD iKeyParent, WORD iKey)
{
    WORD kT;

    while (kT = lpTable[iKey].key.iChild)
	DeleteKey(iKey,kT);

    if (lpTable[iKey].key.iKey)
	DeleteString(lpTable[iKey].key.iKey);
    if (lpTable[iKey].key.iValue)
	DeleteString(lpTable[iKey].key.iValue);

    UnlinkKey(iKeyParent, iKey);

    lpTable[iKey].key.iNext = header.iFirstFree;
    header.iFirstFree = iKey;

    VerifyNodeStructure();
}

WORD near pascal EnterString(LPSTR lpS, BOOL bIsKey)
{
    int inode, hash, iTemp;
    DWORD dwT;
    WORD irgb;
    HANDLE hT;
    WORD cb;

    /* if its already here, just up its reference count and return it
     */
    dwT = FindString(lpS, bIsKey);
    inode = LOWORD(dwT);
    if (inode)
      {
	lpTable[inode].str.cRef++;
	return inode;
      }

    inode = hash = HIWORD(dwT);

    cb = lstrlen(lpS);

    irgb = LOWORD(header.dwSVSize);
    dwT = header.dwSVSize + 3 + cb;

    GlobalUnlock(hStringValues);
    if (hT = GlobalReAlloc(hStringValues,dwT+1,GMEM_MOVEABLE))
	hStringValues = hT;
    lpStrings = GlobalLock(hStringValues);
    if (!hT)
      {
	return 0;
      }

    /* always add a new entry to list
     */
    if (!(inode = GetAFreeNode()))
        return 0;

    /* Add to the end of the list rather than the beginning, so common keys
     * like ".classes", "shell", ..., will be found more quickly
     */
    while ((iTemp=lpTable[hash].str.iNext) > (int)header.nHash)
	hash = iTemp;
    lpTable[inode].str.iNext = lpTable[hash].str.iNext;
    lpTable[hash].str.iNext = inode;

    lstrcpy(lpStrings+irgb+2,lpS);

    lpTable[inode].str.cRef = 1;
    lpTable[inode].str.cb = cb;
    lpTable[inode].str.irgb = irgb + 2;

    /* this is always odd, so the low order bit of the first byte is always
     * 1.  This is so we can compact the string segment by running through
     * skipping 0 bytes and using the first nonzero word found as an index
     * so we can fix up the string index.
     */
    *(LPINT)(lpStrings+irgb) = inode*2 + 1;

    header.dwSVSize = dwT;

    VerifyNodeStructure();

    return inode;
}

/* Strip off leading and trailing spaces, and return
 * NULL if there are any invalid characters, otherwise the address
 * of the first non-blank.
 */
LPSTR NEAR PASCAL VerifyKey(LPSTR lpK)
{
  LPSTR lpT;
  char cLast = '\0';

  /* skip some spaces, just to be wierd
   */
  while (*lpK == ' ')
      lpK++;

  /* Special case the string "\"
   */
  if (*(unsigned int FAR *)lpK == (unsigned int)'\\')
      return(lpK);

  /* Note that no extended characters are allowed, so no DBCS
   * characters are allowed in a key
   */
  for (lpT=lpK; ; ++lpT)
    {
      switch (*lpT)
	{
	  case '\0':
	    /* We do not allow a \ as the last char
	     */
	    return(cLast=='\\' ? NULL : lpK);

	  case '\\':
	    /* We do not allow two \'s in a row
	     */
	    if (cLast == '\\')
		return(NULL);
	    break;

	  default:
	    /* If we get a control or extended character, return NULL.
	     */
	    if ((char)(*lpT) <= ' ')
		return(NULL);
	    break;
	}

      cLast = *lpT;
    }
}

WORD near pascal LocateTheRealKey(WORD iKey, LPSTR lpK, int action)
{
    char szK[MAX_KEY_LENGTH];
    LPSTR pT, pEnd;
    int inode;
    WORD iKeyEnter = -1;
    int fCreatingNow = FALSE;

    /* ensure reserved keys map to root
     */
    if (iKey < header.nHash)
	iKey = 0;
    else if ((DWORD)iKey >= header.dwNTSize)
	return -1;

    if (!lpK)
	goto DoReturn;

    if (!(lpK=VerifyKey(lpK)))
	return -1;

    /* if starting at the root, ensure we were passed a null root handle
     */
    if (*lpK == '\\')
	if (iKey)
	    return -1;
	else
	    lpK++;

    /* for each path element...
     */
    while (*lpK)
      {
	/* extract the next path element
	 * DBCS: note that this will need to be changed if we allow
	 * extended chars (and DBCS) in keys
	 */
	pT = szK;
	pEnd = szK + sizeof(szK) - 1;
	while (*lpK && *lpK != '\\')
	  {
	    if (pT >= pEnd)
		return -1;
	    *pT++ = *lpK++;
	  }

	/* skip the \
	 */
	if (*lpK)
	    lpK++;

	/* zero terminate */
	*pT = 0;

	if (!lstrlen(szK))
	  {
	    /* there is a zero length key! error
	     */
	  }

	iKeyEnter = iKey;

	if (fCreatingNow)
	  {
	    /* we couldn't find the parent of this node so garanteed
	     * we can't find this one, so just pop over and create it
	     */
	    goto AddKey;
	  }

	inode = (WORD)FindString(szK, TRUE);

	if (!inode)
	  {
	    /* if not creating nodes, then this is not a legal node
	     */
	    if (action != RO_CREATE)
		return -1;

	    goto AddKey;
	  }

	/* see if any subnodes of this node actually has the string...
	 */
	for (iKey = lpTable[iKey].key.iChild;
	     iKey;
	     iKey = lpTable[iKey].key.iNext)
	  {
	    if (inode == (int)lpTable[iKey].key.iKey)
		break;
	  }

	/* there is no path element with this name!
	 */
	if (!iKey)
	  {
	    if (action != RO_CREATE)
	      {
		return -1;
	      }

AddKey:
	    /* we are creating, and we didn't find it, so add it.
	     */
	    inode = EnterString(szK, TRUE);
	    if (!inode)
		return -1;
	    iKey = EnterKey(iKeyEnter,inode);
	    if (!iKey)
	      {
		DeleteString(inode);
		return -1;
	      }
	    fDBDirty = TRUE;
	    fCreatingNow = TRUE;
	  }
      }

DoReturn:
    if (action == RO_DELETE)
      {
	if (!iKey)
	    return -1;

	/* i'd prefer to do this outside this function but hey, this is
	 * where we have the parent
	 * We unlink the key from its parent, so it cannot be accessed
	 * except by keys that are already open.  The actual memory deletion
	 * is done in RegistrationClose when all keys are closed.
	 */
	if (iKeyEnter == -1)
	  {
	    return -1;
	  }
	else
	  {
	    UnlinkKey(iKeyEnter, iKey);
	    lpTable[iKey].key.iNext = iFirstDelete;
	    iFirstDelete = iKey;

#ifndef NODAMNHACKS
            if (iKeyEnter == iClassesKey)
	      {
		GetString(lpTable[iKey].key.iKey, szK, sizeof(szK));
		WriteProfileString(szEmbedding, szK, NULL);
	      }
#endif
	  }
      }

    /* it actually worked and we found the silly thing
     * so return it to the lucky guy who called us
     */
    return iKey;
}


LONG NEAR PASCAL RegistrationOpen(
    LHANDLE lhKey,
    LPSTR lpKey,
    LPLHANDLE lplhKey,
    LONG dwAction)
{
    static DWORD dwLastUpdate = 0L;

    WORD wKey;
    WORD cb;
    int hFile;
    LONG err = ERROR_SUCCESS;
    HANDLE hT;
    DWORD dwNow;

    if (!cOpens)
      {
	// attempt to lock them down
	lpTable = (LPNODE)GlobalLock(hNodeTable);
	lpStrings = GlobalLock(hStringValues);

	// if either failed, then something was discarded and we'll reread
	// also could have been unloaded
	if (!lpTable || !lpStrings)
	  {
	    // open the file
	    hFile = _lopen(szDB,0);
	    if (hFile < 0)
	      {
		err = ERROR_CANTOPEN;
ROBackOut:
		if (lpTable)
		    GlobalUnlock(hNodeTable);
		if (lpStrings)
		    GlobalUnlock(hStringValues);

		// force reload if we can ever get them again
		GlobalDiscard(hNodeTable);
		GlobalDiscard(hStringValues);
		return err;
	      }

	    if (_lread(hFile,(LPSTR)&header,sizeof(HEADER)) != sizeof(HEADER))
	      {
RORead:
		err = ERROR_CANTREAD;
ROCO:
		_lclose(hFile);
		goto ROBackOut;
	      }

	    if (header.dwMagic != MAGIC_NUMBER
		|| header.dwVersion != VERSION_NUMBER
		|| header.dwHdrSize != sizeof (HEADER))
	      {
ROBadDB:
		err = ERROR_BADDB;
		goto ROCO;
	      }

	    // read the node table
	    if (!lpTable)
	      {
		cb = sizeof(NODE) * LOWORD(header.dwNTSize);

		if (!(hT = GlobalReAlloc(hNodeTable,(DWORD)cb,GMEM_MOVEABLE)))
		  {
		    err = ERROR_OUTOFMEMORY;
		    goto ROCO;
		  }
		hNodeTable = hT;

		lpTable = (LPNODE)GlobalLock(hNodeTable);
		if (_llseek(hFile,header.dwNodeTable,0) == -1L)
		  {
		    goto RORead;
		  }
		if (_lread(hFile,(LPSTR)lpTable,cb) != cb)
		  {
		    goto RORead;
		  }
	      }

	    // read the string values
	    if (!lpStrings)
	      {
		cb = LOWORD(header.dwSVSize);

                /* I don't want a 0 length object at this point */
		if (!(hT = GlobalReAlloc(hStringValues,(DWORD)(cb + 1),
                      GMEM_MOVEABLE)))
		  {
		    err = ERROR_OUTOFMEMORY;
		    goto ROCO;
		  }
		hStringValues = hT;

		lpStrings = GlobalLock(hStringValues);
ReadAgain:
		if (_llseek(hFile,header.dwStringValue,0) == -1L)
		  {
		    goto CheckOffset;
		  }
		if (_lread(hFile,(LPSTR)lpStrings,cb) != cb)
		  {
		    goto CheckOffset;
		  }
	      }

	    if (!RealVerifyNodeStructure())
	      {
CheckOffset:
		if (header.dwStringValue !=
		      (dwNow=header.dwNodeTable+(header.dwNTSize*sizeof(NODE))))
		  {
		    header.dwStringValue = dwNow;
		    goto ReadAgain;
		  }
		goto ROBadDB;
	      }

	    _lclose(hFile);
	  }

        /* unlock the tables but don't make them discardable or anything
         * note that we have to unlock before changing the flags
         */
        GlobalUnlock(hNodeTable);
        GlobalUnlock(hStringValues);

	// change to nondiscardable
	if (hT = GlobalReAlloc(hNodeTable,0L,GMEM_MODIFY|GMEM_MOVEABLE))
	    hNodeTable = hT;
	if (hT = GlobalReAlloc(hStringValues,0L,GMEM_MODIFY|GMEM_MOVEABLE))
	    hStringValues = hT;

	if ((dwNow=GetTickCount())-dwLastUpdate > WININITIMEOUT)
	  {
	    dwLastUpdate = dwNow;

	    cOpens++;
	    UpdateFromWinIni();
	    cOpens--;
	  }
      }

    // lock them down
    lpTable = (LPNODE)GlobalLock(hNodeTable);
    lpStrings = GlobalLock(hStringValues);

    // in debug, verify assertions about the structure
    VerifyNodeStructure();

    // now find the actual key
    /* If we are creating a subkey, we need to create .classes first;
     * otherwise, just open the .classes key
     */
    if (lhKey == HKEY_CLASSES_ROOT)
#ifdef NODAMNHACKS
	lhKey = (DWORD)(WORD)LocateTheRealKey(0, ".classes",
	      (WORD)(LOWORD(dwAction)==(WORD)RO_CREATE ? RO_CREATE : RO_OPEN));
#else
	lhKey = (DWORD)(iClassesKey=LocateTheRealKey(0, ".classes",
	      (WORD)(LOWORD(dwAction)==(WORD)RO_CREATE ? RO_CREATE : RO_OPEN)));
#endif
    else if (!HIWORD(lhKey))
	lhKey = 0L;

    wKey = LocateTheRealKey(LOWORD(lhKey),lpKey,LOWORD(dwAction));
    if (wKey != -1)
      {
	cOpens++;
	*lplhKey = MAKELONG(wKey,1);
	err = ERROR_SUCCESS;
      }
    else
	err = ERROR_BADKEY;

/* Now unlock everybody */
    GlobalUnlock(hNodeTable);
    GlobalUnlock(hStringValues);

    return err;
}


LONG NEAR PASCAL RegistrationClose(
    LHANDLE lhKey)
{
    LPSTR lpD, lpS;
    int inode;
    WORD cb, cbS;
    LONG err = 0L;
    HANDLE hT;

    if (!cOpens)
      {
	if (GetSystemMetrics(SM_DEBUG))
	  {
	    char szTemp[80];

	    if (LoadString(hInstance, IDS_TOOMANYCLOSES,
		  szTemp, sizeof(szTemp)))
		OutputDebugString(szTemp);
	    FatalExit(0x0032);
	  }
	return (ERROR_INVALID_PARAMETER);
      }

    cOpens--;

    if (!cOpens)
      {
	if (fDBDirty)
	  {
	    lpTable = (LPNODE)GlobalLock(hNodeTable);
	    lpStrings = GlobalLock(hStringValues);

	    while (iFirstDelete)
	      {
		WORD iNext;

		iNext = lpTable[iFirstDelete].key.iNext;
		DeleteKey(-1, iFirstDelete);
		iFirstDelete = iNext;
	      }

	    cOpens++;
	    UpdateWinIni();
	    cOpens--;

	    /* first, run through the string segment looking for zero bytes
	     * to blow away
	     */
	    lpD = lpS = lpStrings;
	    cb = (WORD)header.dwSVSize;

	    for (;;)
	      {
		while (cb && !*lpS)
		  {
		    lpS++;
		    cb--;
		  }

		if (!cb)
		    break;

		inode = (*(LPINT)lpS >> 1);
		*lpD++ = *lpS++;
		*lpD++ = *lpS++;
		cb-=2;

		lpTable[inode].str.irgb = LOWORD((DWORD)lpD);
		cbS = lpTable[inode].str.cb;

		cb -= cbS;

		while (cbS)
		  {
		    cbS--;
		    *lpD++ = *lpS++;
		  }
	      }

	    GlobalUnlock(hStringValues);
	    if (hT = GlobalReAlloc(hStringValues,(LONG)LOWORD((DWORD)lpD+1),
		    GMEM_MOVEABLE))
		hStringValues = hT;
	    lpStrings = GlobalLock(hStringValues);

	    header.dwSVSize = (LONG)LOWORD((DWORD)lpD);

            if(err = WriteDBFile()) {
		GlobalUnlock(hStringValues);
		GlobalUnlock(hNodeTable);
		goto Exit;
	    }

	    // we've written the database...
	    fDBDirty = FALSE;

	    VerifyNodeStructure();

	    GlobalUnlock(hStringValues);
	    GlobalUnlock(hNodeTable);
	  }

	// make it discardable
	/* NOTE:  Will probably be the same iff it succeeds! */
	if (hT = GlobalReAlloc(hNodeTable,0L,GMEM_MODIFY|GMEM_DISCARDABLE))
	    hNodeTable = hT;
	if (hT = GlobalReAlloc(hStringValues,0L,GMEM_MODIFY|GMEM_DISCARDABLE))
	    hStringValues = hT;
      }

Exit:
    return err;
}


LONG NEAR PASCAL RegistrationQuery(
    LHANDLE lhKey,
    LPSTR lpKey,
    LPSTR lpValue,
    LONG dwMax)
{
    LONG err;

    err = RegistrationOpen(lhKey,lpKey,&lhKey,RO_OPEN);
    if (err != ERROR_SUCCESS)
	return err;

    lpTable = (LPNODE)GlobalLock(hNodeTable);
    lpStrings = GlobalLock(hStringValues);

    GetString(lpTable[LOWORD(lhKey)].key.iValue,lpValue,LOWORD(dwMax));

    GlobalUnlock(hNodeTable);
    GlobalUnlock(hStringValues);

    return RegistrationClose(lhKey);
}


LONG NEAR PASCAL RegistrationEnter(
    LHANDLE lhKey,
    LPSTR lpKey,
    LPSTR lpValue)
{
    LONG err, e2;
    int ivalOld;
    int ival;

    err = RegistrationOpen(lhKey,lpKey,&lhKey,RO_CREATE);
    if (err != ERROR_SUCCESS)
	return err;

    lpTable = (LPNODE)GlobalLock(hNodeTable);
    lpStrings = GlobalLock(hStringValues);

    ivalOld = lpTable[LOWORD(lhKey)].key.iValue;

    if (lpValue && *lpValue)
      {
	ival = (int)FindString(lpValue, FALSE);

	// force it to be added if not in database
	if (!ival)
	    ival = 0xFFFF;
      }
    else
	ival = 0;

    if (ival == ivalOld)
      {
	err = ERROR_SUCCESS;
	goto backout;
      }

    if (ival)
      {
	ival = EnterString(lpValue, FALSE);
	if (!ival)
	  {
	    err = ERROR_OUTOFMEMORY;
	    goto backout;
	  }
      }

    lpTable[LOWORD(lhKey)].key.iValue = ival;
    fDBDirty = TRUE;
    if (ivalOld)
	DeleteString(ivalOld);

backout:
    GlobalUnlock(hNodeTable);
    GlobalUnlock(hStringValues);

    e2 = RegistrationClose(lhKey);

    if (err == ERROR_SUCCESS)
	return e2;
    else
	return err;
}

LONG WINAPI RegEnumKey(HKEY lhKey, DWORD dwIndex, LPSTR lpValue, DWORD dwMax)
{
    LONG err, e2;
    WORD i;

    err = RegistrationOpen(lhKey,0L,&lhKey,RO_OPEN);
    if (err != ERROR_SUCCESS)
	return err;

    lpTable = (LPNODE)GlobalLock(hNodeTable);
    lpStrings = GlobalLock(hStringValues);

    for (i = lpTable[LOWORD(lhKey)].key.iChild;
	 i && dwIndex;
	 dwIndex--, i = lpTable[i].key.iNext)
      ;

    if (i)
	GetString(lpTable[i].key.iKey,lpValue,LOWORD(dwMax));
    else
	err = ERROR_BADKEY;

    GlobalUnlock(hNodeTable);
    GlobalUnlock(hStringValues);

    e2 = RegistrationClose(lhKey);

    if (err == ERROR_SUCCESS)
	return e2;
    else
	return err;
}

/****************************************************************************/
/*									    */
/*  REG API CALLS							    */
/*									    */
/****************************************************************************/

LONG WINAPI RegOpenKey(HKEY hkey, LPCSTR lpSubKey, PHKEY phkResult)
{
    return RegistrationOpen(hkey,(LPSTR)lpSubKey,phkResult,RO_OPEN);
}

LONG WINAPI RegCreateKey(HKEY hkey, LPCSTR lpSubKey, PHKEY phkResult)
{
    return RegistrationOpen(hkey,(LPSTR)lpSubKey,phkResult,RO_CREATE);
}

LONG WINAPI RegDeleteKey(HKEY hkey, LPCSTR lpSubKey)
{
    LONG err;
    HKEY hkeyT;

    err = RegistrationOpen(hkey,(LPSTR)lpSubKey,&hkeyT,RO_DELETE);
    if (err != ERROR_SUCCESS)
	return err;

    return RegistrationClose(hkeyT);
}

LONG WINAPI RegCloseKey(HKEY hkey)
{
    return RegistrationClose(hkey);
}

LONG WINAPI RegQueryValue(HKEY hkey, LPCSTR lpSubKey, LPSTR lpValue, LONG FAR * lpcb)
{
    LONG err;

    err = RegistrationQuery(hkey,(LPSTR)lpSubKey,lpValue,*lpcb);

    if (err == ERROR_SUCCESS)
      {
	if (lpcb)
	    *lpcb = lstrlen(lpValue) + 1;
      }

    return err;
}

LONG WINAPI RegSetValue(HKEY hkey, LPCSTR lpSubKey, DWORD dwType, LPCSTR lpValue, DWORD cbValue)
{
    if (dwType != REG_SZ)
	return ERROR_INVALID_PARAMETER;

    return RegistrationEnter(hkey,(LPSTR)lpSubKey,(LPSTR)lpValue);
}

#ifdef OS2ENUM

LONG FAR PASCAL RegEnumKey(
    HKEY hkey,
    DWORD dwStartIndex,
    LONG FAR * lpTotalKeys,
    LPSTR FAR * lprgKeyVector,
    DWORD FAR * lpNumKeys,
    LPSTR lpBuffer,
    DWORD dwBufferSize)
{
    WORD cVector;
    LPSTR lpT;
    WORD cb;
    LONG err, e2;
    WORD i;
    WORD total = 0;
    WORD numkeys = 0;

    err = RegistrationOpen(hkey,0L,&hkey,RO_OPEN);
    if (err != ERROR_SUCCESS)
	return err;

    lpTable = (LPNODE)GlobalLock(hNodeTable);
    lpStrings = GlobalLock(hStringValues);

    for (i = lpTable[LOWORD(hkey)].key.iChild;
	 i && dwStartIndex;
	 total++, dwStartIndex--, i = lpTable[i].key.iNext)
      ;

    if (!i)
      {
	err = ERROR_BADKEY;
	goto byebye;
      }

    if (!dwBufferSize)
      {
	err = ERROR_INVALID_PARAMETER;
	goto byebye;
      }

    // allow for 0
    dwBufferSize--;

    while (i)
      {
	WORD istr;

	istr = lpTable[i].key.iKey;

	cb = lpTable[istr].str.cb + 1;
	if (cb > dwBufferSize)
	    break;

	if (lpNumKeys)
	  {
	    if (!*lpNumKeys)
		break;
	    (*lpNumKeys)--;
	  }

	if (lprgKeyVector)
	  {
	    *lprgKeyVector++ = lpBuffer;
	  }

	GetString(lpTable[i].key.iKey,lpBuffer,LOWORD(dwBufferSize));
	dwBufferSize -= cb;
	lpBuffer += cb;
	total++;
	numkeys++;
	i = lpTable[i].key.iNext;
      }
    *lpBuffer = 0;
    if (lpNumKeys)
	*lpNumKeys = numkeys;

    while (i)
      {
	total++;
	i = lpTable[i].key.iNext;
      }

    if (lpTotalKeys)
	*lpTotalKeys = total;

byebye:
    GlobalUnlock(hNodeTable);
    GlobalUnlock(hStringValues);

    e2 = RegistrationClose(hkey);

    if (err == ERROR_SUCCESS)
	return e2;
    else
	return err;
}

#endif

#ifndef NODAMNHACKS

void near pascal UpdateFromWinIni()
{
    char szClasses[256];
    char szLine[128];
    char szKey[128];
    LPSTR lpClass,lpServer,lpClassName;
    LPSTR lpT;
    LONG key = (LONG)NULL;

    GetProfileString(szEmbedding,NULL,szNil,szClasses,256);

    for (lpClass = szClasses; *lpClass; lpClass += lstrlen(lpClass) + 1)
      {
	GetProfileString(szEmbedding,lpClass,szNil,szLine,128);

	if (!(lpClassName=StrChr(szLine, ',')))
	    continue;

	// get the server name and null terminate the class name
	if (!(lpServer=StrChr(++lpClassName, ',')))
	    continue;
	*lpServer++ = '\0';

	// null terminate the server
	if (!(lpT=StrChr(lpServer, ',')))
	    continue;
	*lpT++ = 0;

#ifdef OVERLY_STRICT
	// skip over formats
	// there must be a version number out here!
	if (!(lpT=StrChr(lpT, ',')))
	    continue;
#endif

	// make sure the classname is nonblank
	while (*lpClassName == ' ')
	    lpClassName++;
	if (!*lpClassName)
	    continue;

	// make sure the server name is nonblank
	while (*lpServer == ' ')
	    lpServer++;
	if (!*lpServer)
	    continue;

	// we now have a valid entry
        if(!key && RegistrationOpen(HKEY_CLASSES_ROOT,NULL,&key,RO_CREATE)
                != ERROR_SUCCESS)
            return;
	RegistrationEnter(key,lpClass,lpClassName);
	lstrcpy(szKey,lpClass);
	lstrcat(szKey,szServerKey);
	RegistrationEnter(key,szKey,lpServer);
      }

    if(key)
        RegistrationClose(key);
}

void near pascal UpdateWinIni()
{
    long key;
    long iClass;
    char szClass[40];
    char szClassName[60];
    char szServer[64];
    char szLine[128];
    char szOldLine[128];
    LPSTR lpDesc, lpForms;
    int nCommas;

    if (RegistrationOpen(HKEY_CLASSES_ROOT,NULL,&key,RO_OPEN) != ERROR_SUCCESS)
	return;

    for (iClass = 0;
	RegEnumKey(key,iClass,szClass,40) == ERROR_SUCCESS;
	iClass++)
      {
	if (RegistrationQuery(key,szClass,szClassName,60) != ERROR_SUCCESS)
	    goto NukeClass;

	if (!*szClassName)
	    goto NukeClass;

	lstrcpy(szLine,szClass);
	lstrcat(szLine,szServerKey);

	if (RegistrationQuery(key,szLine,szServer,64) != ERROR_SUCCESS)
	    goto NukeClass;

	if (!*szServer)
	    goto NukeClass;

	if (GetProfileString(szEmbedding, szClass, szNil,
	      szOldLine, sizeof(szOldLine)))
	  {
	    for (lpForms=szOldLine, nCommas=0; ; lpForms=AnsiNext(lpForms))
	      {
		while (*lpForms == ',')
		  {
		    *lpForms++ = '\0';
		    if (++nCommas == 3)
			goto FoundForms;
		  }
		if (!*lpForms)
		    goto DoDefaults;
	      }
FoundForms:
	    lpDesc = szOldLine;
	  }
	else
	  {
DoDefaults:
	    lpDesc = szClassName;
	    lpForms = "picture";
	  }

	// we have a class, a classname, and a server, so its an le class
	wsprintf(szLine, "%s,%s,%s,%s",
		lpDesc, (LPSTR)szClassName, (LPSTR)szServer, lpForms);

	WriteProfileString(szEmbedding, szClass, szLine);
	continue;

NukeClass:
/*
	Don't nuke the class because someone else may use it!

*/
	WriteProfileString(szEmbedding,szClass,NULL);
	;
      }

    RegistrationClose(key);
}

#endif
