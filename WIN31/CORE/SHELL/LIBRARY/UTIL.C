#define WIN31
#include "windows.h"
#include "shell.h"

int FAR PASCAL OpenSharedFile(LPSTR szName, LPOFSTRUCT pof, WORD wFlags)
{
  OFSTRUCT of;
  int fh;

  if (!pof)
      pof = &of;

  if ((fh=OpenFile(szName, pof, wFlags|OF_SHARE_DENY_NONE)) == -1)
      fh = OpenFile(szName, pof, wFlags);

  return(fh);
}


BOOL far pascal IsStringInList(LPSTR lpS, LPSTR lpList)
{
    while (*lpList)
      {
	if (!lstrcmpi(lpS,lpList))
	    return TRUE;
	lpList += lstrlen(lpList) + 1;
      }
    return FALSE;
}

LPSTR far pascal GRealloc(LPSTR lp, WORD size, LPCATCHBUF lpcatch)
{
    HANDLE h,h1;

    h = (HANDLE)GlobalHandle(HIWORD(lp));
    GlobalUnlock(h);
    h1 = GlobalReAlloc(h,(DWORD)size,GHND);
    if (!h1)
      {
	if (lpcatch)
	  {
	    GlobalFree(h);
	    Throw(lpcatch,SE_ERR_OOM);
	  }
      }
    else
	h = h1;

    return GlobalLock(h);
}

LPSTR far pascal GAlloc(WORD size, LPCATCHBUF lpcatch)
{
    HANDLE h;

    h = GlobalAlloc(GHND | GMEM_SHARE,(DWORD)size);
    if (!h)
      {
	if (lpcatch)
	    Throw(lpcatch,SE_ERR_OOM);
	else
	    return NULL;
      }
    return GlobalLock(h);
}

LPSTR far pascal GFree(LPSTR lp)
{
    HANDLE h;

    if (!lp)
	return NULL;

    h = (HANDLE)GlobalHandle(HIWORD(lp));
    GlobalUnlock(h);
    GlobalFree(h);

    return NULL;
}
