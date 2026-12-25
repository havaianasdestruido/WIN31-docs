/***************************************************************************
 *  VER.C
 *
 *		Code specific to the DLL version of VER which contains the Windows
 *		procedures necessary to make it work
 *
 ***************************************************************************/

#include "verpriv.h"

HANDLE hInst;

int FAR PASCAL LibMain(
	HANDLE hInstance,
	WORD wDataSeg,
	WORD wcbHeapSize,
	LPSTR lpstrCmdLine);
int FAR PASCAL WEP(int nParameter);

#pragma alloc_text(_WEP, WEP)
#pragma alloc_text(INIT_TEXT, LibMain)

/*  LibMain
 *		Called by DLL startup code.
 *		Initializes VER.DLL.
 */

int FAR PASCAL LibMain(
	HANDLE hInstance,
	WORD wDataSeg,
	WORD wcbHeapSize,
	LPSTR lpstrCmdLine)
{
  HANDLE hKernel;

  hInst = hInstance;

  /* Make the DLL data segment moveable */
  UnlockData(0);

  /* Make the WEP moveable if in protect mode
   */
  if (GetWinFlags()&WF_PMODE)
    {
      GlobalReAlloc(HIWORD((DWORD)WEP), 0, GMEM_MODIFY|GMEM_MOVEABLE);
      GlobalPageUnlock(HIWORD((DWORD)WEP));
    }

  hKernel = GetModuleHandle("KERNEL");
  lpfnIsROMModule = GetProcAddress(hKernel, MAKEINTRESOURCE(323));

  /* Return success */
  return 1;
}


/*  WEP
 *		Windows Error Procedure
 */

int FAR PASCAL WEP(
	int nParameter)
{
	return 1;
}
