/* The routines in here will find a file on a path, and an environment
 * variable.  The constants _MAX_PATH and NOEXPORT need to be defined
 * by the including module, plus the constant WINDOWS should
 * be defined if this is to be used in Windows, so that lstrcmpi
 * and lstrlen will not be compiled
 */


#if defined(LSTRLEN)
/* The following is stolen from kernel
 */
INT FAR PASCAL lstrlen(LPSTR lpStr)
{
_asm	les     di,lpStr
_asm	cld
_asm	xor     ax,ax                   ; get zero in ax
_asm	mov     cx,-1                   ; at most 64 k to move
_asm	repnz   scasb                   ; look for end
_asm	mov     ax,cx
_asm	neg     ax
_asm	dec     ax
_asm	dec     ax
  if(0)return(0);
}
#endif


#if defined(LSTRCMPI)
INT FAR PASCAL lstrcmpi(LPSTR lpStr1, LPSTR lpStr2)
{
  int c1, c2;

  do
    {
      if ((c1=toupper(*lpStr1++)) != (c2=toupper(*lpStr2++)))
	{
	  if (c1 < c2)
	      return(-1);
	  else
	      return(1);
	}
    }
  while (c1) ;

  return(0);
}
#endif


#if defined(REPEATMOVE) || defined(GETCURDIR) || defined(FINDFILE)
/* WARNING: This assumes that the buffers are in different segments, or
 * the offset of the dest is less than the offset of the src
 */
VOID FAR PASCAL RepeatMove(LPSTR lpDest, LPSTR lpSrc, WORD wBytes)
{
/* Save DS, and load up ES:DI, DS:SI, and CX with the parameters */
_asm	push    ds
_asm	les     di,lpDest
_asm	lds     si,lpSrc
_asm	mov     cx,wBytes
_asm	cld

/* Do a movsb if CX is odd, and then do movsw for CX/2 */
_asm	shr	CX,1
_asm	jnc	repm1
_asm	movsb
_asm	repm1:
_asm	jcxz	repm2
_asm	rep	movsw
_asm	repm2:

/* Restore DS and return */
_asm	pop     ds
}
#endif


#if defined(GETFILEATTR) || defined(FINDFILE)
/* This attempts to read the attributes of a file; dx is set to 0
 * if the call was successful, -1 otherwise.  ax gets the attributes,
 * or the DOS error.
 */
NOEXPORT DWORD NEAR PASCAL GetFileAttr(LPSTR lpFileName)
{
#ifndef LIB
  char szTemp[_MAX_PATH];

  AnsiToOem(lpFileName, szTemp);
  lpFileName = szTemp;
#endif

_asm	push	ds
_asm	lds	dx,lpFileName
_asm	mov	ax,0x4300
#ifdef LIB
_asm	int	0x21
#else
_asm	call	DOS3Call
#endif

/* This line sets dx to 0 if the carry flag is clear, -1 otherwise
 */
_asm	sbb	dx,dx
_asm	mov	ax,cx
_asm	pop	ds
  if(0)return(0L);
}
#endif


#if defined(GETCURDRIVE) || defined(FINDFILE)
/* This gets the number of the current drive
 */
NOEXPORT char NEAR PASCAL GetCurDrive(void)
{
_asm	mov	ax,0x1900
_asm	int	0x21
  if(0)return(0);
}
#endif


#if defined(GETCURDIR) || defined(FINDFILE)
/* This gets the current dir on the given drive
 */
NOEXPORT INT NEAR PASCAL GetCurDir(char cDrive, LPSTR lpszDir, WORD wSize)
{
  char szPathName[_MAX_PATH];
  LPSTR lpPathName = szPathName;
  WORD wPathLen = 0;

  if (cDrive>='a' && cDrive<='z')
      cDrive -= 'a' - 1;
  else
      cDrive -= 'A' - 1;

_asm	push	ds
_asm	lds	si,lpPathName
_asm	mov	ax,0x4700
_asm	mov	dl,cDrive
_asm	int	0x21
_asm	pop	ds
_asm	jc	GetOut

  wPathLen = lstrlen(szPathName) + 1;
  if (!lpszDir)
      goto GetOut;

  if (wPathLen >= wSize)
      goto GetOut;

  *lpszDir++ = '\\';
  RepeatMove(lpszDir, szPathName, wPathLen);

GetOut:
  return(wPathLen);
}
#endif


#if defined(GETENVBLOCK) || defined(GETENVVAR) || defined(FINDFILE)
/* Get a pointer to the program's environment block.
 */
NOEXPORT LPSTR NEAR PASCAL GetEnvBlock(VOID)
{
_asm	mov	ax,0x6200
_asm	int	0x21
_asm	mov	es,bx
_asm	mov	dx,es:[0x2c]
_asm	xor	ax,ax
  if(0)return(0L);
}
#endif


#if defined(GETENVVAR) || defined(FINDFILE)
/* Get a pointer to the given environment variable.  This pointer is
 * in the actual environment block, so care should be taken when modifying
 * these strings (like "don't do it")
 */
LPSTR FAR PASCAL GetEnvVar(LPSTR lpVar)
{
  LPSTR lpEnvBlock;
  WORD wVarLen, wNextVarLen;
  int nRet;

  wVarLen = lstrlen(lpVar);

  for (lpEnvBlock=GetEnvBlock(); *lpEnvBlock; lpEnvBlock+=wNextVarLen+1)
    {
      wNextVarLen = lstrlen(lpEnvBlock);

      if (wNextVarLen>wVarLen && lpEnvBlock[wVarLen] == '=')
	{
	  lpEnvBlock[wVarLen] = '\0';
	  nRet = lstrcmpi(lpVar, lpEnvBlock);
	  lpEnvBlock[wVarLen] = '=';
	  if (!nRet)
	      return(lpEnvBlock+wVarLen+1);
	}
    }

  return(0L);
}
#endif


#if defined(FINDFILE)
/* This searches a list of directories for a given file.  The list of
 * directories is NULL terminated, and can contain "sublists" of ';'
 * separated directories (like an environment path)
 */
int FAR PASCAL FindFileOnPaths(LPSTR lpszFileName, INT nSize,
      LPSTR *lpszFirstPath)
{
  char szPathName[_MAX_PATH], cTemp;
  char szCurDir[_MAX_PATH];
  LPSTR lpszPath, lpszBeg;
  WORD wAvail, wPathLen, wFileLen;

  /* The 1's below account for '\0' and '\\'
   */
  wFileLen = lstrlen(lpszFileName) + 1;
  if (nSize > sizeof(szPathName))
      nSize = sizeof(szPathName);
  wAvail = sizeof(szPathName) - wFileLen - 1;

  while (lpszPath = *lpszFirstPath++)
    {
      if (!*lpszPath)
	  continue;

      do
	{
	  for(lpszBeg=lpszPath; (cTemp=*lpszPath) && cTemp!=';';
		lpszPath=AnsiNext(lpszPath))
	      /* find the end of the dir name */ ;

	  if ((wPathLen=lpszPath-lpszBeg) > wAvail)
	      continue;

	  if (wPathLen)
	    {
	      RepeatMove(szPathName, lpszBeg, wPathLen);
	      if ((cTemp=*AnsiPrev(lpszBeg, lpszPath))!='\\' && cTemp!=':')
		  szPathName[wPathLen++] = '\\';
	    }
	  RepeatMove(szPathName+wPathLen, lpszFileName, wFileLen);

	  if (!HIWORD(GetFileAttr(szPathName)))
	    {
	      wPathLen = 0;
	      lpszPath = szPathName;
	      lpszBeg = lpszFileName;

	      /* If a lead byte, then get the drive; if a net drive, then
	       * it is not relative; if no ':', then get the drive
	       */
	      if (IsDBCSLeadByte(szPathName[0]))
		  goto doGetDrive;
	      if (szPathName[0]=='\\' && szPathName[1]=='\\')
		  goto doCopyPath;
	      if (szPathName[1]==':')
		{
		  cTemp = szPathName[0];
		  lpszPath = szPathName + 2;
		}
	      else
		{
doGetDrive:
		  cTemp = GetCurDrive() + (char)'A';
		}

	      /* If a relative path, get the CWD on the drive
	       */
	      if (*lpszPath != '\\')
		{
		  /* The 2 below accounts for a '\0'
		   */
		  if (!(wPathLen=GetCurDir(cTemp, szCurDir, sizeof(szCurDir)-2))
			|| wPathLen>=sizeof(szCurDir-2))
		      return(0);
		  if (*AnsiPrev(szCurDir, szCurDir+wPathLen) != '\\')
		      szCurDir[wPathLen++] = '\\';
		}

doCopyPath:
	      wFileLen = lstrlen(lpszPath) + 1;

	      if (nSize-- > 0)
		  *lpszFileName++ = cTemp;
	      if (nSize-- > 0)
		  *lpszFileName++ = ':';

	      if (wPathLen)
		  RepeatMove(lpszFileName, szCurDir,
			nSize>(int)wPathLen ? wPathLen : nSize);
	      nSize -= wPathLen;
	      RepeatMove(lpszFileName+wPathLen, lpszPath,
		    nSize>(int)wFileLen ? wFileLen : nSize);

	      /* We added 1 to wFileLen above, so we only need to add 1 more
	       * to account for the drive
	       */
	      return(wFileLen + wPathLen + 1);
	    }
	} while(*lpszPath++) ;
    }

  return(0);
}
#endif

