/****************************************************************************/
/*									    */
/*  INEXIT.C -								    */
/*									    */
/*	ExitWindows and QueryEndSession Routines			    */
/*									    */
/****************************************************************************/

#include "user.h"

/*--------------------------------------------------------------------------*/
/*									    */
/*  QueryQuitEnum() -							   */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL CALLBACK QueryQuitEnum(HWND hwnd, LPARAM lParam)
{
    /* Don't deal with windows in the current task. */
    if (hwnd->hq == HqCurrent())
	return(TRUE);

    if (LOWORD(lParam) == 2)
	return (BOOL)(DWORD)SendMessage(hwnd, WM_QUERYENDSESSION, 0, 0L);

    SendMessage(hwnd, WM_ENDSESSION, (WPARAM)(BOOL)LOWORD(lParam), 0L);
    return TRUE;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  fQueryQuit() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns TRUE if all of HQ's windows say it's OK to quit. */
/* If code == 2, then query, else send WM_ENDSESSION with wParam == code. */

BOOL _fastcall fQueryQuit(int code)

{
    return(EnumWindows(QueryQuitEnum, MAKELPARAM(code, 0)));
}

BOOL API IExitWindowsExec(LPCSTR lpExeName, LPCSTR lpParams)

{
  WORD  sel = 0;
  WORD  off = 0;
  LPSTR lpsz;
  int   lenlpParams;
  int   lenlpExeName;

  _asm{
        mov   ax,4b20h	; Get address of struct
        int   2fh
        or    ax,ax
        jnz   EWFail

        mov   ax,02h	; DPMI service to get a selector for the segment
        mov   bx,dx	; returned by win.com
        int   31h
        jc    EWFail

        mov   sel,ax
        mov   off,cx

EWFail:
      }

   if (lpsz = (LPSTR)MAKELP(sel, off))
     {
       /* Fill the buffer with command name and parameters as DOS would expect
	* for an int21h 4B. 
	*/
       LFillStruct(lpsz, 128*2, 0);
       lenlpExeName = lstrlen(lpExeName);
       if (lenlpExeName >= 128)
           return(FALSE);

       LCopyStruct(lpExeName, lpsz, lenlpExeName);
       if (lpParams)
         {
           /* For a in21h 4B, parameters should consist of a count byte,
	    * parameters, and a 0x0D which is not included in the count.
	    */
           lenlpParams = lstrlen(lpParams);
           if (lenlpParams > 126)
               return(FALSE);

           *((BYTE FAR *)lpsz+128)=(BYTE)lenlpParams;
           LCopyStruct(lpParams,  lpsz+128+1, min(lenlpParams,127));
           *((BYTE FAR *)lpsz+128+1+lenlpParams)=0x0D;
         }
       else
         {
           *((BYTE FAR *)lpsz+128+1+1)=0x0D;
         }

       /* ExitWindows won't return if this succeeds. If it fails, EW returns,
	* we zero out the exec app buffer and return to our caller with false.
	*/
       ExitWindows(EW_EXITANDEXECAPP, 0);
 
       LFillStruct(lpsz, 128*2, 0);
     }

  return(0);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ExitWindows() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API ExitWindows(DWORD errorCode, WORD unusedCode)

{
  VOID API Bunny_351(VOID);
/*  int	       exitCode;*/
  register int fQuit;


  /* If a second thread tries to enter ExitWindows, return FALSE */
  if (fEndSession)
      return(FALSE);

  fEndSession = TRUE;

  fQuit = (fQueryQuit(2) ? 1 : 0);
  fQueryQuit(fQuit);

  if (!fQuit)
    {
      fEndSession = FALSE;
      SetSysModalWindow(NULL);
      return(FALSE);
    }

  /* Tell the drivers the system is exiting */
  InternalBroadcastDriverMessage(0, DRV_EXITSESSION,
                                 0L, 0L, 
                                 IBDM_FIRSTINSTANCEONLY|IBDM_REVERSE);

  DestroyClipBoardData();
  ShowCursor(FALSE);

  /* Tell kernel we're exiting and can't do anything. This way, if we fault
   * during exit, kernel can try to clean up our mess and get to dos...
   */
  Bunny_351();

  DisableInput();

  /* Tell the drivers they are being freed now. */
  while (cInstalledDrivers && idLastDriver != -1)
    {
      InternalFreeDriver((HDRVR)(idLastDriver+1), FALSE);
    }

  Death(pdceFirst->hdc);
#if 0
  if (HIWORD(msg) == 0)
      exitCode = LOWORD(msg);
  else
      exitCode = 1;
#endif

  ExitKernel(LOWORD(errorCode));
}
