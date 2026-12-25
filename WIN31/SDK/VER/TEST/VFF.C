#include <windows.h>
#include <ver.h>

#define _MAX_PATH 160

PSTR defArg[] =
  {
    "c:\\pre\\bld38\\msapps\\draw\\msdraw.exe"
  } ;
#define MAXARGS (sizeof(defArg)/sizeof(defArg[0]))

int PASCAL WinMain(HANDLE hInstance, HANDLE hPrevInstance, LPSTR lpszCmdLine,
      int nCmdShow)
{
  char szTemp[_MAX_PATH];
  LPSTR lpArg[MAXARGS];
  int i;
  DWORD dwRet, dwHandle;
  WORD wRet;
  HANDLE hTemp;
  PSTR pTemp;

  for (i=0; i<MAXARGS; )
    {
      while (*lpszCmdLine==' ' || *lpszCmdLine=='\t')
	  ++lpszCmdLine;

      if (!*lpszCmdLine)
	  break;
      lpArg[i++] = lpszCmdLine;

      while (*lpszCmdLine!=' ' && *lpszCmdLine!='\t')
	{
	  if (!*lpszCmdLine++)
	      goto FoundArgs;
	}
    }
FoundArgs:

  for ( ; i<MAXARGS; ++i)
      lpArg[i] = defArg[i];

  dwRet = GetFileVersionInfoSize(lpArg[0], &dwHandle);
  wsprintf(szTemp, "0x%08lx", dwRet);
  MessageBox(NULL, szTemp, "GetFileVersionInfoSize", MB_OK);

  if (dwRet)
    {
      hTemp = LocalAlloc(LMEM_MOVEABLE, LOWORD(dwRet));
      pTemp = LocalLock(hTemp);
      wRet =GetFileVersionInfo(lpArg[0], dwHandle, (DWORD)LOWORD(dwRet), pTemp);
      wsprintf(szTemp, "%d", wRet);
      MessageBox(NULL, szTemp, "GetFileVersionInfo", MB_OK);
    }
}

