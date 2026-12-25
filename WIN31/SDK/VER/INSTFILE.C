#include "verpriv.h"
#ifdef LIB
#include <lzdos.h>
#else
#include <lzexpand.h>
#endif

typedef int INT;

BOOL PASCAL FileInUse(LPSTR lpszFilePath, LPSTR lpszFileName);
WORD PASCAL MakeFileName(LPSTR lpDst, LPSTR lpDir, LPSTR lpFile);

#ifdef LIB
INT FAR PASCAL lstrlen(LPSTR lpStr);
INT FAR PASCAL lstrcmpi(LPSTR lpStr1, LPSTR lpStr2);
LPSTR FAR PASCAL GetEnvVar(LPSTR lpVar);
VOID FAR PASCAL RepeatMove(LPSTR lpDest, LPSTR lpSrc, WORD wBytes);

#define lstrcpy(x,y) RepeatMove(x,y,lstrlen(y)+1)
#else
extern VOID FAR PASCAL DOS3Call(VOID);
#endif

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif

typedef struct tagVS_VERSION
  {
    WORD wTotLen;
    WORD wValLen;
    char szSig[16];
    VS_FIXEDFILEINFO vInfo;
  } VS_VERSION;

typedef struct tagLANGANDCP
  {
    WORD wLanguage;
    WORD wCodePage;
  } LANGANDCP;

char szTrans[] = "\\VarFileInfo\\Translation";
char szTempHdr[] = "temp.";

/* Decide which parts of findfile.c to compile; for the library, we
 * compile all of it, including lstrlen and lstrcmpi.  For the DLL,
 * we just compile GetFileAttr.
 */
#define GETFILEATTR

#include "FindFile.c"


NOEXPORT VOID NEAR PASCAL Ver3IToA(LPSTR lpStr, int n)
{
  int nShift;
  char cTemp;

  for (nShift=8; nShift>=0; nShift-=4, ++lpStr)
    {
      if ((cTemp = (char)((n>>nShift)&0x000f)) >= 10)
	  *lpStr = (char)('A' + cTemp - 10);
      else
	  *lpStr = (char)('0' + cTemp     );
    }
  *lpStr = '\0';
}


/* This holds the DOS error code after a file operation
 */
NOEXPORT int nFileErr;


/* Convert a DOS error into an error flag
 */
NOEXPORT DWORD NEAR _fastcall FileErrFlag(int err)
{
  switch(err)
    {
      case 0x05:
	  return(VIF_ACCESSVIOLATION);

      case 0x20:
	  return(VIF_SHARINGVIOLATION);

      default:
	  return(0);
    }
}


/* Create the given file with default flags; global nFileErr will
 * receive any DOS error; returns -1 on error, otherwise the DOS
 * file handle.
 */
NOEXPORT INT NEAR PASCAL VerCreateFile(LPSTR lpszFile)
{
#ifdef LIB
  int fh;

_asm	push	ds
_asm	lds	dx,lpszFile
_asm	mov	ax,3c00h
_asm	xor	cx,cx
_asm	int	0x21
_asm	mov	fh,ax
_asm	jc	CreationError
_asm	xor	ax,ax
CreationError:
_asm	pop	ds
_asm	mov	nFileErr,ax

  return(nFileErr ? -1 : fh);
#else
  int fh;
  OFSTRUCT of;

  fh = OpenFile(lpszFile, &of, OF_CREATE);
  nFileErr = of.nErrCode;
  return(fh);
#endif
}


/* Delete the given file; global nFileErr will receive any DOS error;
 * returns -1 on error, otherwise a positive number.
 */
NOEXPORT INT NEAR PASCAL VerDelFile(LPSTR lpszFile)
{
#ifdef LIB
_asm	push	ds
_asm	lds	dx,lpszFile
_asm	mov	ax,4100h
_asm	xor	cx,cx
_asm	int	0x21
_asm	jc	DeletionError
_asm	xor	ax,ax
DeletionError:
_asm	pop	ds
_asm	mov	nFileErr,ax

  return(nFileErr ? -1 : 1);
#else
  int fh;
  OFSTRUCT of;

  fh = OpenFile(lpszFile, &of, OF_DELETE);
  nFileErr = of.nErrCode;
  return(fh);
#endif
}


NOEXPORT VOID NEAR PASCAL VerClose(int fh)
{
#ifdef LIB
_asm	mov	bx,fh
_asm	mov	ax,3e00h
_asm	int	0x21
#else
  _lclose(fh);
#endif
}


/* Rename a file using the DOS call; nFileErr receives the DOS error,
 * and this returns the DOS error, or 0 if no error.
 */
NOEXPORT BOOL NEAR PASCAL VerRename(LPSTR szOld, LPSTR szNew)
{
#ifndef LIB
  char szTempOld[_MAX_PATH];
  char szTempNew[_MAX_PATH];

  AnsiToOem(szOld, szTempOld);
  AnsiToOem(szNew, szTempNew);

  szOld = szTempOld;
  szNew = szTempNew;
#endif

_asm	push	ds
_asm	lds	dx,szOld
_asm	les	di,szNew
_asm	mov	ah,0x56
#ifdef LIB
_asm	int	0x21
#else
_asm	call	DOS3Call
#endif

_asm	jc	RenameError
_asm	xor	ax,ax
RenameError:
_asm	pop	ds
_asm	mov	nFileErr,ax

  return(nFileErr);
}


#ifdef LIB
#define MyAlloc(x) malloc(x)
#define MyFree(x) free(x)
#else
#define MyAlloc(x) ((char *)LocalAlloc(LMEM_FIXED, x))
#define MyFree(x) LocalFree((HANDLE)(x))
#endif

NOEXPORT VOID * NEAR PASCAL MyGetFileVersionInfo(LPSTR lpFileName)
{
  char *pInfo;
  WORD wLen = 2048;

TryAgain:
  if (!(pInfo=MyAlloc(wLen)))
      goto Error1;
  if(!GetFileVersionInfo(lpFileName, 0L, wLen, pInfo))
      goto Error2;
  if (wLen < *(WORD *)pInfo)
    {
      wLen = *(WORD *)pInfo;
      MyFree(pInfo);
      goto TryAgain;
    }
  return(pInfo);

Error2:
  MyFree(pInfo);
Error1:
  return(NULL);
}


#ifndef LIB
#define GetWindowsDir(x,y,z) GetWindowsDirectory(y,z)
#define GetSystemDir(x,y,z) GetSystemDirectory(y,z)
#endif


DWORD FAR PASCAL VerInstallFile(WORD wFlags,
      LPSTR lpszSrcFileName, LPSTR lpszDstFileName,
      LPSTR lpszSrcDir, LPSTR lpszDstDir,
      LPSTR lpszCurDir, LPSTR lpszTmpFile, LPWORD lpwTmpFileLen)
{
  char szSrcFile[_MAX_PATH];
  char szDstFile[_MAX_PATH];
  char szCurFile[_MAX_PATH];
  DWORD dwRetVal = 0L, dwSrcAttr;
  WORD wDirLen;
  LONG lCopy;
  int i, fIn, fOut;
#ifdef LIB
  DWORD of;
#else
  OFSTRUCT of;
#endif

  /* LZ Open the source for reading
   */
  MakeFileName(szSrcFile, lpszSrcDir, lpszSrcFileName);
  if ((fIn=LZOpenFile(szSrcFile, &of, 0)) < 0)
    {
      dwRetVal |= VIF_CANNOTREADSRC;
      goto doReturn;
    }

  /* If the dest file exists and is read only, return immediately;
   * the calling app must change the attributes before continuing
   * In the library version, we assume the file is in use if it exists
   * and we are in a VM; check all other possible errors and then return,
   * so the calling app can override our determination of "in use"
   * on a second call, along with all other problems
   */
  wDirLen = MakeFileName(szDstFile, lpszDstDir, lpszDstFileName);
  lstrcpy(szSrcFile, szDstFile);
  if (!HIWORD(dwSrcAttr=GetFileAttr(szSrcFile)))
    {
      if (LOWORD(dwSrcAttr)&0x01)
	{
	  dwRetVal |= VIF_WRITEPROT;
	  goto doCloseSrc;
	}

      if (FileInUse(szSrcFile, lpszDstFileName))
	{
#ifdef LIB
	  if (!(wFlags&VIFF_FORCEINSTALL))
#endif
	      dwRetVal |= VIF_FILEINUSE;
#ifndef LIB
	  goto doCloseSrc;
#endif
	}
    }

  /* If this is a force install and there is a temp file name from a
   * previous call to this function, use that as the temp file name
   */
  if ((wFlags&VIFF_FORCEINSTALL) && *lpszTmpFile)
    {
      MakeFileName(szSrcFile, lpszDstDir, lpszTmpFile);
      if (!HIWORD(GetFileAttr(szSrcFile)))
	{
	  goto doCheckDstFile;
	}
    }

  /* Determine a file name that is not in use; try names of the form:
   * temp.nnn where nnn is a three digit hex number.  If we get to
   * 0xfff, we have a serious file system problem.  Create the file.
   */
  lstrcpy(szSrcFile+wDirLen, szTempHdr);
  for (i=0; ; ++i)
    {
      Ver3IToA(szSrcFile+wDirLen+sizeof(szTempHdr)-1, i);
      if (HIWORD(GetFileAttr(szSrcFile)))
	  break;
      if (i > 0xfff)
	{
	  dwRetVal |= VIF_CANNOTCREATE;
	  goto doCloseSrc;
	}
    }
  if ((fOut=VerCreateFile(szSrcFile)) < 0)
    {
      dwRetVal |= VIF_CANNOTCREATE | FileErrFlag(nFileErr);
      goto doCloseSrc;
    }

  /* Copy the file, and fill in appropriate errors
   */
  lCopy = LZCopy(fIn, fOut);
  VerClose(fOut);
  switch (lCopy)
    {
      case LZERROR_BADINHANDLE:
      case LZERROR_READ:
      case LZERROR_BADVALUE:
      case LZERROR_UNKNOWNALG:
	  dwRetVal |= VIF_CANNOTREADSRC;
	  goto doDelTempFile;

      case LZERROR_BADOUTHANDLE:
      case LZERROR_WRITE:
	  dwRetVal |= VIF_OUTOFSPACE;
	  goto doDelTempFile;

      case LZERROR_GLOBALLOC:
      case LZERROR_GLOBLOCK:
	  dwRetVal |= VIF_OUTOFMEMORY;
	  goto doDelTempFile;

      default:
	  break;
    }

  /* If the destination exists, check the versions of the two files,
   * and only copy if the src file is at least as new as the dst, and
   * they are the same type and in the same language and codepage
   */
doCheckDstFile:
  if (!HIWORD(dwSrcAttr))
    {
      VS_VERSION *pSrcVer, *pDstVer;
      LANGANDCP FAR *lpSrcTrans, FAR *lpDstTrans;
      WORD wSrcNum, wDstNum, wSrcTrans, wDstTrans;

      if (!(wFlags & VIFF_FORCEINSTALL) &&
	    (pDstVer=MyGetFileVersionInfo(szDstFile)))
	{
	  if (!(pSrcVer=MyGetFileVersionInfo(szSrcFile)))
	    {
	      dwRetVal |= VIF_MISMATCH | VIF_SRCOLD;
	    }
	  else
	    {
	      if (pDstVer->vInfo.dwFileVersionMS>pSrcVer->vInfo.dwFileVersionMS
	|| (pDstVer->vInfo.dwFileVersionMS==pSrcVer->vInfo.dwFileVersionMS &&
	pDstVer->vInfo.dwFileVersionLS>pSrcVer->vInfo.dwFileVersionLS))
		  dwRetVal |= VIF_MISMATCH | VIF_SRCOLD;

	      if (pDstVer->vInfo.dwFileType!=pSrcVer->vInfo.dwFileType ||
		    pDstVer->vInfo.dwFileSubtype!=pSrcVer->vInfo.dwFileSubtype)
		  dwRetVal |= VIF_MISMATCH | VIF_DIFFTYPE;

#ifdef CHECKOS
	      if (pDstVer->vInfo.dwFileOS != pSrcVer->vInfo.dwFileOS)
		  dwRetVal |= VIF_MISMATCH | VIF_DIFFOS;
#endif

	      if (VerQueryValue(pDstVer, szTrans, &lpDstTrans, &wDstNum) &&
		    VerQueryValue(pSrcVer, szTrans, &lpSrcTrans, &wSrcNum))
		{
		  wDstNum /= sizeof(DWORD);
		  wSrcNum /= sizeof(DWORD);

		  for (wDstTrans=0; wDstTrans<wDstNum; ++wDstTrans)
		    {
		      for (wSrcTrans=0; ; ++wSrcTrans)
			{
			  if (wSrcTrans >= wSrcNum)
			    {
			      dwRetVal |= VIF_MISMATCH | VIF_DIFFLANG;
			      break;
			    }

			  if (lpDstTrans[wDstTrans].wLanguage
				== lpSrcTrans[wSrcTrans].wLanguage)
			    {
			      /* OK if dst is CP0 and src is not UNICODE
			       */
			      if (lpDstTrans[wDstTrans].wCodePage==0 &&
				    lpSrcTrans[wSrcTrans].wCodePage!=1200)
				  break;
			      if (lpDstTrans[wDstTrans].wCodePage
				    == lpSrcTrans[wSrcTrans].wCodePage)
				  break;
			    }
			}
		    }
		}

	      MyFree(pSrcVer);
	    }
	  MyFree(pDstVer);
	}

      /* If there were no errors, delete the currently existing file
       */
      if (!dwRetVal && VerDelFile(szDstFile)<0)
	{
	  dwRetVal |= VIF_CANNOTDELETE | FileErrFlag(nFileErr);
	  goto doDelTempFile;
	}
    }

  /* If there were no errors, rename the temp file (any existing file
   * should have been deleted by now).  Otherwise, if we created a valid
   * temp file, then pass along the temp file name.
   */
  if (dwRetVal)
    {
      WORD wTemp;

      if (*lpwTmpFileLen > (wTemp=lstrlen(szSrcFile+wDirLen)))
	{
	  lstrcpy(lpszTmpFile, szSrcFile+wDirLen);
	  dwRetVal |= VIF_TEMPFILE;
	}
      else
	{
	  dwRetVal |= VIF_BUFFTOOSMALL;
	  VerDelFile(szSrcFile);
	}
      *lpwTmpFileLen = wTemp + 1;
    }
  else
    {
      /* Delete the currently existing file; this gets done before renaming
       * the temp file in case someone has tried to mess us up with a weird
       * directory name that would allow us to delete the newly installed
       * file.
       */
      if (!(wFlags&VIFF_DONTDELETEOLD) &&
	    lpszCurDir && *lpszCurDir && lstrcmpi(lpszCurDir, lpszDstDir))
	{
	  MakeFileName(szCurFile, lpszCurDir, lpszDstFileName);
	  nFileErr = 0L;
	  if (!HIWORD(GetFileAttr(szCurFile)) &&
		(FileInUse(szCurFile, lpszDstFileName) ||
		VerDelFile(szCurFile)<0))
	      dwRetVal |= VIF_CANNOTDELETECUR | FileErrFlag(nFileErr);
	}

      if(VerRename(szSrcFile, szDstFile))
	{
	  dwRetVal |= VIF_CANNOTRENAME | FileErrFlag(nFileErr);
doDelTempFile:
	  VerDelFile(szSrcFile);
	}
    }


doCloseSrc:
  LZClose(fIn);
doReturn:
  return(dwRetVal);
}

