#include "cpwin386.h"

#define PATHMAX 130

/* Global Data
 *
 * WARNING WARNING DANGER DANGER!!!!!!! DO NOT DEFINE DATA IN HERE!!!!!
 *					       ======
 *	This is compiled -AL. The C compiler has VERY strange ideas
 *	about where DATA goes in a large model program! Define all data
 *	in the DATA segment in SP.ASM!
 */
extern BOOL near bCursorLock;
extern HANDLE near hInst;
extern PSTR near pszWin386;
extern PSTR near pszNoMem;

int FAR cdecl MyMessageBox(HWND hWnd, WORD wText, WORD wType, ...)
{
  char szText[256+PATHMAX], szTemp[256];
  int nRet;

  if (wText==IDS_NOMEM || !LoadString(hInst, wText, szTemp, sizeof(szTemp)))
      goto Error1;
  wvsprintf(szText, szTemp, (LPSTR)(&wType+1));
  if (!(nRet=MessageBox(hWnd, szText, pszWin386, wType)))
      goto Error1;
  return(nRet);

Error1:
  MessageBox(hWnd, pszNoMem, pszWin386, MB_OK | MB_ICONHAND | MB_SYSTEMMODAL);
  return(-1);
}


short FAR myatoi(LPSTR pszInt)
{
  short retval;
  unsigned char cSave;

  for (retval = 0; ; ++pszInt)
    {
      if ((cSave = (unsigned char)(*pszInt - '0')) > 9)
	  break;
      retval = (retval*10) + cSave;
    }
  return(retval);
}


void NEAR TxHourGlass(BOOL bOn)
{
  /* only show or hide cursor if bOn changes */
  if ((bCursorLock && !bOn) || (!bCursorLock && bOn))
      ShowCursor(bCursorLock = bOn);
  /* change cursor to hourglass */
  SetCursor(LoadCursor(NULL, bOn ? IDC_WAIT : IDC_ARROW));
}
