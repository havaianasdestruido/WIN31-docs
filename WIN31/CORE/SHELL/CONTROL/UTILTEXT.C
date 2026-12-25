#include "cutout.h"
#define NOUTIL 1
#include "control.h"
#include <ver.h>

#define MAX_RHS    256
#define OBJECT_SIZE 1024

extern VOID FAR PASCAL doscall(VOID);
extern VOID FAR PASCAL DOS3Call(VOID);

extern BOOL bCursorLock;
extern HANDLE hInst;
extern char szDot[];

short wDateTime[7];                 /* values for first 7 date/time items */
short wPrevDateTime[7];                   /* only repaint fields if nec */

//
// This function should be called first as "AddStringToObject(0, pszUnused)"
// to create a new string table object.  Use the first return value as the
// object for the first string after it is added with
// "AddStringToObject(dwFirstReturn, pszFirstString)".
//
DWORD FAR PASCAL AddStringToObject(DWORD dwStringObject, LPSTR lpszSrc,
      WORD wFlags)
{
  HANDLE hStringObject;
  DWORD dwOffset;
  WORD wMinSize;

  if (wFlags&ASO_COMPACT)
    {
      // lpszSrc is ignored, and HIWORD(dwStringObject) should not be 0
      wFlags |= ASO_EXACT;
      dwOffset = LOWORD(dwStringObject);
    }
  else if ((dwOffset=lstrlen(lpszSrc)+1+LOWORD(dwStringObject))
	> 0xffff-OBJECT_SIZE)
      // Overflowed 16-bit offset.
      return(0L);
  // Assert: dwOffset fits in a word.

  wMinSize = wFlags&ASO_EXACT ? LOWORD(dwOffset) :
	LOWORD(OBJECT_SIZE*(dwOffset/OBJECT_SIZE+1));

  if (wFlags&ASO_GLOBAL)
    {
      LPSTR lpszStringObject;

      if (!(hStringObject = HIWORD(dwStringObject)))
	{
	  // Create a new object.
	  if (!(hStringObject=GlobalAlloc(GMEM_MOVEABLE, (DWORD)wMinSize)))
	      return(0L);

	  // Assert: hStringObject is a valid global handle and lpszStringObject
	  //         points to its memory block.
	}
      else if (wFlags&ASO_COMPACT || dwOffset>GlobalSize(hStringObject))
	{
	  // We need to resize the object
	  if (!(hStringObject = GlobalReAlloc(hStringObject, (DWORD)wMinSize,
		GMEM_MOVEABLE)))
	      // Couldn't add enough memory.
	      return(0);
	  if (wFlags&ASO_COMPACT)
	      goto GetOut;
	}

      if (!(lpszStringObject = GlobalLock(hStringObject)))
	{
	  // Bogus handle, man.
	  if (!HIWORD(dwStringObject))
	      GlobalFree(hStringObject);
	  return(0);
	}

      lstrcpy(lpszStringObject + LOWORD(dwStringObject), lpszSrc);
      GlobalUnlock(hStringObject);
    }
  else
    {
      if (!(hStringObject = HIWORD(dwStringObject)))
	{
	  // Create a new object.
	  if (!(hStringObject=LocalAlloc(wFlags&ASO_FIXED ?
		LMEM_FIXED : LMEM_MOVEABLE, wMinSize)))
	      return(0L);

	  // Assert: hStringObject is a valid global handle
	}
      else if (wFlags&ASO_COMPACT || (WORD)dwOffset>LocalSize(hStringObject))
	{
	  // We need to resize the object
	  if (!(hStringObject = LocalReAlloc(hStringObject, wMinSize,
		LMEM_MOVEABLE)))
	      // Couldn't add enough memory.
	      return(0);
	  if (wFlags&ASO_COMPACT)
	      goto GetOut;
	}

      // We don't need to check the return from LocalLock
      lstrcpy(LocalLock(hStringObject) + LOWORD(dwStringObject), lpszSrc);
      LocalUnlock(hStringObject);
    }

GetOut:
  return(MAKELONG((WORD)dwOffset, hStringObject));
}


short FAR myatoi(pszInt)
LPSTR pszInt;
{
  short retval;
  unsigned char cSave;

  for (retval = 0; ; ++pszInt)
    {
      if ((cSave = *pszInt - '0') > 9)
	  break;
      retval = (retval*10) + cSave;
    }
  return(retval);
}


/* Put up a hard modal dialog box
 */
void FAR PASCAL ErrMemDlg(HWND hParent)
{
   MessageBox(hParent, szErrMem, szCtlPanel, MB_OK|MB_ICONHAND|MB_SYSTEMMODAL);
}

void FAR GetTime()
{
    extern  char dosCL,dosDH,dosAH,dosCH,dosDL;

    dosAH = 0x2C;
    doscall();
    wDateTime[HOUR] = dosCH;
    wDateTime[MINUTE] = dosCL;
    wDateTime[SECOND] = dosDH;

}

void FAR GetDate()
{
    extern  char dosAH,dosDH,dosDL,dosAL;
    extern  int dosCX;

    dosAH = 0x2A;
    doscall();
    wDateTime[MONTH] = dosDH;
    wDateTime[DAY] = dosDL;
    wDateTime[YEAR] = dosCX;
    wDateTime[WEEKDAY] = dosAL;

}

void FAR SetTime()
{
    extern  char doscl,dosdh,dosah,dosal,dosch,dosdl;

    dosah = 0x2D;
    dosch = (char) wDateTime[HOUR];
    doscl = (char) wDateTime[MINUTE];
    dosdh = (char) wDateTime[SECOND];
    doscall();
}

void FAR SetDate()
{
    extern  char dosah,dosdh,dosdl;
    extern  int doscx;

    dosah = 0x2B;
    dosdh = (char) wDateTime[MONTH];
    dosdl = (char) wDateTime[DAY];
    doscx = wDateTime[YEAR];
    doscall();
}

void FAR BorderRect( hDC, lpRect, hBrush)
HDC    hDC;
LPRECT lpRect;
HBRUSH hBrush;
{
   int    cx;
   int    cy;
   HBRUSH hbrSave;
   extern int cxBorder,cyBorder;

   cx = lpRect->right - lpRect->left;     /* rectangle width */
   cy = lpRect->bottom - lpRect->top;     /* rectangle height */

   hbrSave = SelectObject( hDC, hBrush);

   PatBlt( hDC, lpRect->left, lpRect->top, cx, cyBorder, PATCOPY);
   PatBlt( hDC, lpRect->left, lpRect->bottom - cyBorder, cx, cyBorder, PATCOPY);
   PatBlt( hDC, lpRect->left, lpRect->top, cxBorder, cy, PATCOPY);
   PatBlt( hDC, lpRect->right - cxBorder, lpRect->top, cxBorder, cy, PATCOPY);

   SelectObject( hDC, hbrSave);    /* restore previous hbrush */
}


void HourGlass(bOn)
BOOL bOn;                       /* Turn hourglass on or off */
{
  /* only show or hide cursor if bOn changes */
  if ((bCursorLock && !bOn) || (!bCursorLock && bOn))
      ShowCursor(bCursorLock = bOn);
  /* change cursor to hourglass */
  SetCursor(LoadCursor(NULL, bOn ? IDC_WAIT : IDC_ARROW));
}

int FAR PASCAL GetSection(LPSTR lpFile, LPSTR lpSection, LPHANDLE hSection)
{
  int nCount;
  short nSize;
  HANDLE hLocal, hTemp;
  char *pszSect;

  if (!(hLocal = LocalAlloc(LMEM_MOVEABLE, nSize = 4096)))
      return(0);

/* Now that a buffer exists, Enumerate all LHS of the section.  If the buffer
   overflows, reallocate it and try again. */
  do
    {
      pszSect = LocalLock(hLocal);
      if (!lpFile)
	  nCount = GetProfileString(lpSection, NULL, szNull, pszSect, nSize);
      else
	  nCount = GetPrivateProfileString(lpSection, NULL, szNull, pszSect, nSize, lpFile);
      LocalUnlock(hLocal);

      if (nCount <= nSize-10)
	  break;

      if (!(hLocal = LocalReAlloc(hTemp=hLocal, nSize += 2048, LMEM_MOVEABLE)))
	{
	  LocalFree(hTemp);
	  return(0);
	}
    } while (1) ;

  *hSection = hLocal;
  return(nCount);
}


HANDLE NEAR PASCAL StringToLocalHandle(LPSTR lpStr)
{
  HANDLE hStr;
  PSTR pStr;

  if (!(hStr = LocalAlloc(LMEM_MOVEABLE, lstrlen(lpStr)+1)))
      return(NULL);
  if (!(pStr = LocalLock(hStr)))
    {
      LocalFree(hStr);
      return(NULL);
    }
  lstrcpy(pStr, lpStr);
  LocalUnlock(hStr);
  return(hStr);
}

HANDLE FAR PASCAL FindRHSInf(LPSTR lpSection, LPSTR lpRHS)
{
  HANDLE hSection;
  HANDLE hSide = NULL;
  char *pszSect;
  char *pszSide;
  char *pszComma;
  char cSave;
  BOOL bDiff;

  if (!lpRHS || !(*lpRHS) || !(hSection = ReadSetupInf(lpSection)))
      return(0);
  pszSect = LocalLock(hSection);        /* not tested because GetSection did */

  while(*pszSect)                       /* while not eolist */
    {
      pszSide = pszSect;

#ifdef DBCS
      while (*pszSide && *pszSide != ':' )
          pszSide = AnsiNext(pszSide);
      pszSide = AnsiNext(pszSide);
      for (pszComma = pszSide; *pszComma && *pszComma != ',';
            pszComma=AnsiNext(pszComma))
          ;
      pszComma = AnsiPrev(pszSide,pszComma);
      while (*pszComma == ' ')
          pszComma=AnsiPrev(pszSide,pszComma);
      pszComma = AnsiNext(pszComma);
#else
      while (*pszSide && (*pszSide++ != ':'))
          ;
      for (pszComma = pszSide; *pszComma && (*pszComma != ','); pszComma++)
          ;
      while (*--pszComma == ' ')
          ;
      ++pszComma;
#endif

      cSave = *pszComma;
      *pszComma = '\0';
      bDiff = lstrcmpi(pszSide, lpRHS);
      *pszComma = cSave;
      if (!bDiff)
        {
          hSide = StringToLocalHandle(pszSect);
          break;
        }

      pszSect += lstrlen(pszSect) + 1; /* advance to next LHS */
    }

  LocalUnlock(hSection);
  LocalFree(hSection);
  return(hSide);
}


HANDLE FAR PASCAL FindRHSIni(LPSTR lpFile, LPSTR lpSection, LPSTR pRHS)
{
  HANDLE hSection;
  HANDLE hSide = NULL;
  char szRoot[MAX_RHS];
  char *pszSect;

  if (!pRHS || !(*pRHS) || !(GetSection(lpFile, lpSection, &hSection)))
      goto Error1;
  pszSect = LocalLock(hSection);        /* not tested because GetSection did */

  while(*pszSect)                       /* while not eolist */
    {
/* Must get the RHS for every LHS.  If it matches, copy LHS into buffer. */
      GetPrivateProfileString(lpSection, pszSect, szNull, szRoot,
            sizeof(szRoot), lpFile);

      if (!(lstrcmpi(szRoot, pRHS)))
        {
          hSide = StringToLocalHandle(pszSect);
          break;
        }
      pszSect += lstrlen(pszSect) + 1; /* advance to next LHS */
    }
  LocalUnlock(hSection);
  LocalFree(hSection);
Error1:
  return(hSide);
}

