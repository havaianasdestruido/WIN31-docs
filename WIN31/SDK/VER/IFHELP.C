#include "verpriv.h"

typedef int INT;

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif

/* Decide which parts of findfile.c to compile; for the library, we
 * compile all of it, including lstrlen and lstrcmpi.
 */
#ifdef LIB
#define LSTRLEN
#define LSTRCMPI
#define FINDFILE
#define lstrcpy(x,y) RepeatMove(x,y,lstrlen(y)+1)

#include "FindFile.c"

#ifdef DEBUG
char szNoInt2F[] = "No Int 2F handler.\r\n";
char szRunningUnder31[] = "Windows 3.1 running.\r\n";
char szRunningUnder30_386[] = "Windows 2.x or 3.0 386 mode running.\r\n";
char szNoWinOldAp[] = "WinOldAp not running.\r\n";
char szRunningUnderDOS5[] = "DOS 5.0 switcher running.\r\n";
char szRunningUnderStdReal[] = "Windows 3.0 std or real mode running.\r\n";
#endif
#endif


/* Determine if a file is in use by Windows
 */
BOOL PASCAL FileInUse(LPSTR lpszFilePath, LPSTR lpszFileName)
{
#ifdef LIB
  /* It is assumed that the file exists before making this call.
   * If the env var "windir" exists, then we assume we are in a
   * Windows VM, and the file is in use (since we have no idea
   * whether it is or not, and we don't want to leave Windows in
   * an unstable state).  Perhaps we should check if this is a
   * new exe before proceeding, but I'm lazy.
   */
  /*
   *       Tests if any other instance of windows 3.0 /3.1 is around.
   * If there is one, we assume the file is in use.
   */

#define INSTALLCHECK	0x160a
#define WIN386CHECK	0x1600
#define WINSTDCHECK	0x4680
#define DOS5CHECK	0x4b02

#ifdef DEBUG
  char *pErr;
#endif

_asm {

;check for int2f handler

	mov	ax,0x352f
	int	0x21
	mov	ax,es
	or	ax,bx
#ifdef DEBUG
	mov	pErr,offset szNoInt2F
#endif
	jz	WindowsNotRunning

;check for win 3.1

	mov	ax,INSTALLCHECK
	int	0x2f			;check if running under win 3.1.
	or	ax,ax
#ifdef DEBUG
	mov	pErr,offset szRunningUnder31
#endif
	jz	WindowsRunning		;didn't respond in 3.0

;check for 3.0 Enhanced mode.

	mov	ax,WIN386CHECK		;check for win386.exe
	int	0x2f
	test	al,7fh
#ifdef DEBUG
	mov	pErr,offset szRunningUnder30_386
#endif
	jnz	WindowsRunning

;check for 3.0 winoldap

	mov	ax,WINSTDCHECK
	int	0x2f
	or	ax,ax			;running under 3.0 derivative ?
#ifdef DEBUG
	mov	pErr,offset szNoWinOldAp
#endif
	jnz	WindowsNotRunning	;no.

;rule out DOS 5.0 task switcher.

	mov	ax,DOS5CHECK		;detect switcher
	xor	bx,bx
	mov	di,bx
	mov	es,bx
	int	2fh
	or	ax,ax
#ifdef DEBUG
	mov	pErr,offset szRunningUnderDOS5
#endif
	jz	WindowsNotRunning	;running under DOS 5.0 task switcher
#ifdef DEBUG
	mov	pErr,offset szRunningUnderStdReal
#endif
  }

WindowsRunning:
#ifdef DEBUG
  printf(pErr);
#endif
  return(1);

WindowsNotRunning:
#ifdef DEBUG
  printf(pErr);
#endif
  return(0);

#else
  char szModuleName[_MAX_PATH];
  HANDLE hModule;

  /* Get the module handle from the filename (kernel indexes by module name
   * and by file name, but file name is the only way to go if there are
   * duplicate file names), and then the module file name, and see if it is
   * what we were looking for
   */
  if((unsigned)(hModule=GetModuleHandle(lpszFileName)) > 1)
    {
      GetModuleFileName(hModule, szModuleName, sizeof(szModuleName));
      if (!lstrcmpi(szModuleName, lpszFilePath))
          return(TRUE);
    }
  return(FALSE);
#endif
}


/* Take a Dir and Filename and make a full path from them
 */
WORD PASCAL MakeFileName(LPSTR lpDst, LPSTR lpDir, LPSTR lpFile)
{
  WORD wDirLen;
  char cTemp;

  lstrcpy(lpDst, lpDir);
  if ((wDirLen=lstrlen(lpDst)) &&
	(cTemp=*AnsiPrev(lpDst, lpDst+wDirLen))!='\\' && cTemp!=':')
      lpDst[wDirLen++] = '\\';
  lstrcpy(lpDst+wDirLen, lpFile);
  return(wDirLen);
}


/* Given a filename and a list of directories, find the first directory
 * that contains the file, and copy it into the buffer.  Note that in the
 * library version, you can give an environment style path, but not in the
 * DLL version.
 */
NOEXPORT INT NEAR cdecl GetDirOfFile(LPSTR lpszFileName,
      LPSTR lpszPathName, WORD wSize, LPSTR lpszFirstDir, ... )
{
#ifdef LIB
  char szPathName[_MAX_PATH];
  INT nPathLen;

  lstrcpy(szPathName, lpszFileName);
  if ((nPathLen=FindFileOnPaths(szPathName, sizeof(szPathName), &lpszFirstDir)
	- lstrlen(lpszFileName)) < 0)
      return(0);

  for (lpszFirstDir=szPathName; *lpszFirstDir;
	lpszFirstDir=AnsiNext(lpszFirstDir))
      if (*lpszFirstDir == '\\')
	  nPathLen = lpszFirstDir - (LPSTR)szPathName;

  /* This gets rid of the '\' if this is not the root of a drive
   */
  if (nPathLen <= 3)
      ++nPathLen;

  /* Account for the terminating NULL,
   * then NULL terminate the string in the appropriate place so that
   * we can just do an lstrcpy.
   */
  if ((int)wSize > nPathLen)
    {
      szPathName[nPathLen] = '\0';
      lstrcpy(lpszPathName, szPathName);
    }

  return(nPathLen);
#else
  char szFileName[_MAX_PATH];
  OFSTRUCT of;
  INT nFileLen, nPathLen;
  BOOL bDoDefaultOpen = TRUE;
  LPSTR FAR *lplpFirstDir;

  nFileLen = lstrlen(lpszFileName);

  for (lplpFirstDir=&lpszFirstDir; *lplpFirstDir && bDoDefaultOpen;
	++lplpFirstDir)
    {
      lpszFirstDir = *lplpFirstDir;

      if (nFileLen+lstrlen(lpszFirstDir) >= sizeof(szFileName)-1)
	  continue;
      MakeFileName(szFileName, lpszFirstDir, lpszFileName);

TryOpen:
      if (OpenFile(szFileName, &of, OF_EXIST) != -1)
	{
	  for (lpszFirstDir=of.szPathName; *lpszFirstDir;
		lpszFirstDir=AnsiNext(lpszFirstDir))
	      if (*lpszFirstDir == '\\')
		  nPathLen = lpszFirstDir - (LPSTR)of.szPathName;

	  /* This gets rid of the '\' if this is not the root of a drive
	   */
	  if (nPathLen <= 3)
	      ++nPathLen;

	  /* Account for the terminating NULL, and make sure wSize is in bounds
	   * then NULL terminate the string in the appropriate place so that
	   * we can just do an lstrcpy.
	   */
	  --wSize;
	  of.szPathName[(int)wSize<nPathLen ? wSize : nPathLen] = '\0';
	  OemToAnsi(of.szPathName, lpszPathName);

	  return(nPathLen);
	}
    }

  if (bDoDefaultOpen)
    {
      bDoDefaultOpen = FALSE;
      lstrcpy(szFileName, lpszFileName);
      goto TryOpen;
    }

  return(0);
#endif
}


#ifdef LIB
static char szPath[] = "PATH";
static char szWinCom[] = "win.com";
static char szSystem[] = "system";
static char szKernel[] = "kernel.exe";
static char szKrnl286[] = "krnl286.exe";
static char szKrnl386[] = "krnl386.exe";


WORD FAR PASCAL GetWindowsDir(LPSTR lpszAppDir, LPSTR lpszWinDir, int nSize)
{
  static WORD wWinDirSize = 0;
  static char gszWinDir[_MAX_PATH];

  if (!wWinDirSize && !(wWinDirSize = GetDirOfFile(szWinCom,
	gszWinDir, sizeof(gszWinDir), lpszAppDir, GetEnvVar(szPath), 0L)))
      *gszWinDir = '\0';

  if (nSize > (int)wWinDirSize)
      RepeatMove(lpszWinDir, gszWinDir, wWinDirSize+1);
  return(wWinDirSize);
}


WORD FAR PASCAL GetSystemDir(LPSTR lpszAppDir, LPSTR lpszSystemDir, int nSize)
{
  static WORD wSysDirSize = 0;
  static char gszSysDir[_MAX_PATH];

  WORD wRet;
  char szPathName[_MAX_PATH], cTemp;
  LPSTR lpszPath;

  if (!wSysDirSize)
    {
      if ((wRet=lstrlen(lpszAppDir)) >= sizeof(szPathName)-sizeof(szSystem)-1)
	  return(0);
      if (wRet)
	{
	  RepeatMove(szPathName, lpszAppDir, wRet);
	  if ((cTemp=*AnsiPrev(szPathName, szPathName+wRet))!='\\'
		&& cTemp!=':')
	      szPathName[wRet++] = '\\';
	}
      RepeatMove(szPathName+wRet, szSystem, sizeof(szSystem));

      lpszPath = GetEnvVar(szPath);

      if (!(wSysDirSize=GetDirOfFile(szKernel, gszSysDir,
	    sizeof(gszSysDir), lpszAppDir, (LPSTR)szPathName, lpszPath,  0L))
	    && !(wSysDirSize=GetDirOfFile(szKrnl286, gszSysDir,
	    sizeof(gszSysDir), lpszAppDir, (LPSTR)szPathName, lpszPath,  0L))
	    && !(wSysDirSize=GetDirOfFile(szKrnl386, gszSysDir,
	    sizeof(gszSysDir), lpszAppDir, (LPSTR)szPathName, lpszPath,  0L)))
	  *gszSysDir = '\0';
    }

  if (nSize > (int)wSysDirSize)
      RepeatMove(lpszSystemDir, gszSysDir, wSysDirSize+1);
  return(wSysDirSize);
}
#else
#define GetWindowsDir(x,y,z) GetWindowsDirectory(y,z)
#define GetSystemDir(x,y,z) GetSystemDirectory(y,z)
#endif


WORD FAR PASCAL VerFindFile(WORD wFlags, LPSTR lpszFileName,
      LPSTR lpszWinDir, LPSTR lpszAppDir,
      LPSTR lpszCurDir, LPWORD lpwCurDirLen,
      LPSTR lpszDestDir, LPWORD lpwDestDirLen)
{
  static WORD wSharedDirLen = 0;
  static char gszSharedDir[_MAX_PATH];

  char szSysDir[_MAX_PATH], cTemp;
  char szWinDir[_MAX_PATH];
  char szCurDir[_MAX_PATH];
  LPSTR lpszDir, lpszFirstDir, lpszSecondDir, lpszThirdDir;
  WORD wDestLen, wWinLen, wRetVal = 0, wTemp;
  int nRet;

  /* We want to really look in the Windows directory; we don't trust the app
   */
  GetWindowsDir(lpszWinDir ? lpszWinDir : "", szWinDir, sizeof(szWinDir));
  lpszWinDir = szWinDir;

  if (!GetSystemDir(lpszWinDir, szSysDir, sizeof(szSysDir)))
      lstrcpy(szSysDir, lpszWinDir);

  if (wFlags & VFFF_ISSHAREDFILE)
    {
      lpszFirstDir = lpszWinDir;
      lpszSecondDir = szSysDir;
      lpszThirdDir = lpszAppDir;
    }
  else
    {
      lpszFirstDir = lpszAppDir;
      lpszSecondDir = lpszWinDir;
      lpszThirdDir = szSysDir;
    }

  if (!(wTemp=GetDirOfFile(lpszFileName, szCurDir, sizeof(szCurDir),
	lpszFirstDir, lpszSecondDir, lpszThirdDir, 0L)))
      *szCurDir = '\0';
  if (*lpwCurDirLen > wTemp)
      lstrcpy(lpszCurDir, szCurDir);
  else
      wRetVal |= VFF_BUFFTOOSMALL;
  *lpwCurDirLen = wTemp + 1;

  if (lpszDestDir)
    {
      if (wFlags & VFFF_ISSHAREDFILE)
	{
	  if (!wSharedDirLen)
	    {
	      if ((wWinLen=lstrlen(lpszWinDir)) &&
		    *AnsiPrev(lpszWinDir, lpszWinDir+wWinLen)=='\\')
		{
		  if (szSysDir[wWinLen-1] == '\\')
		      goto doCompare;
		}
	      else if (szSysDir[wWinLen] == '\\')
		{
doCompare:
		  cTemp = szSysDir[wWinLen];
		  szSysDir[wWinLen] = '\0';
		  nRet = lstrcmpi(lpszWinDir, szSysDir);
		  szSysDir[wWinLen] = cTemp;
		  if(nRet)
		      goto doCopyWinDir;
		  lstrcpy(gszSharedDir, szSysDir);
		}
	      else
		{
doCopyWinDir:
		  lstrcpy(gszSharedDir, lpszWinDir);
		}
	      wSharedDirLen = lstrlen(gszSharedDir);
	    }

	  wDestLen = wSharedDirLen;
	  lpszDir = gszSharedDir;
	}
      else
	{
	  wDestLen = lstrlen(lpszAppDir);
	  lpszDir = lpszAppDir;
	}

      if (*lpwDestDirLen > wDestLen)
	{
	  lstrcpy(lpszDestDir, lpszDir);

	  if ((wWinLen=lstrlen(lpszDestDir)) &&
		*AnsiPrev(lpszDestDir, lpszDestDir+wWinLen)=='\\')
	      lpszDestDir[wWinLen-1] = '\0';

	  if (lstrcmpi(lpszCurDir, lpszDestDir))
	      wRetVal |= VFF_CURNEDEST;
	}
      else
	  wRetVal |= VFF_BUFFTOOSMALL;
      *lpwDestDirLen = wDestLen + 1;
    }

  if (*szCurDir)
    {
      MakeFileName(szSysDir, szCurDir, lpszFileName);
      if (FileInUse(szSysDir, lpszFileName))
	  wRetVal |= VFF_FILEINUSE;
    }

  return(wRetVal);
}


WORD FAR PASCAL VerLanguageName(WORD wLang, LPSTR szLang, WORD wSize)
{
#ifdef LIB
  static struct tagLanguages
    {
      WORD wLang;
      char *szLang;
    } stLanguages[] =
    {
      0x0000, "Unknown Language",
      0x0401, "Arabic",
      0x0402, "Bulgarian",
      0x0403, "Catalan",
      0x0404, "Traditional Chinese",
      0x0804, "Simplified Chinese",
      0x0405, "Czech",
      0x0406, "Danish",
      0x0407, "German",
      0x0807, "Swiss German",
      0x0408, "Greek",
      0x0409, "U.S. English",
      0x0809, "U.K. English",
      0x040a, "Castilian Spanish",
      0x080a, "Mexican Spanish",
      0x040b, "Finnish",
      0x040c, "French",
      0x080c, "Belgian French",
      0x0c0c, "Canadian French",
      0x100c, "Swiss French",
      0x040d, "Hebrew",
      0x040e, "Hungarian",
      0x040f, "Icelandic",
      0x0410, "Italian",
      0x0810, "Swiss Italian",
      0x0411, "Japanese",
      0x0412, "Korean",
      0x0413, "Dutch",
      0x0813, "Belgian Dutch",
      0x0414, "Norwegian - Bokmal",
      0x0814, "Norwegian - Nynorsk",
      0x0415, "Polish",
      0x0416, "Brazilian Portuguese",
      0x0816, "Portuguese",
      0x0417, "Rhaeto-Romanic",
      0x0418, "Romanian",
      0x0419, "Russian",
      0x041a, "Croato-Serbian (latin)",
      0x081a, "Serbo-Croatian (cyrillic)",
      0x041b, "Slovak",
      0x041c, "Albanian",
      0x041d, "Swedish",
      0x041e, "Thai",
      0x041f, "Turkish",
      0x0420, "Urdu",
      0x0421, "Bahasa",
    } ;

  int i;
  WORD wTempLen;

  for (i=(sizeof(stLanguages)/sizeof(stLanguages[0]))-1; i>0; --i)
      if (wLang == stLanguages[i].wLang)
	  break;
  wTempLen = lstrlen(stLanguages[i].szLang);
  if (wTempLen < --wSize)
      wSize = wTempLen;
  RepeatMove(szLang, stLanguages[i].szLang, wSize);
  szLang[wSize] = '\0';
  return(wTempLen);
#else

#define IDS_UNKNOWN 0

  char szTemp[258];
  WORD wTempLen;

  if (!(wTempLen=LoadString(hInst, wLang, szTemp, sizeof(szTemp))))
      wTempLen = LoadString(hInst, IDS_UNKNOWN, szTemp, sizeof(szTemp));
  if (wTempLen >= wSize)
      szTemp[wSize-1] = '\0';
  lstrcpy(szLang, szTemp);
  return(wTempLen);
#endif
}

