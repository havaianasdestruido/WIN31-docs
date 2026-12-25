/****************************************************************************/
/*									    */
/*  INENABLE.C -							    */
/*									    */
/*	Enable/Disable Input and OEM Layer Routines			    */
/*									    */
/****************************************************************************/

#include "user.h"

extern FARPROC NEAR* pNetInfo;

char CODESEG szSound[] = "sound";
char CODESEG szEnable[] = "enable";
char CODESEG szDisable[] = "disable";

/*--------------------------------------------------------------------------*/
/*									    */
/*  EnableInput() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR EnableInput()

{
  register int  *pw;
  int      FAR  *lpw;
  VOID	   (FAR PASCAL *lpfnSoundEnable)(VOID);
  HANDLE   hSoundDriver;

  void CALLBACK keybd_event(void);
  void CALLBACK mouse_event(void);

  /* Enable the System Timers. */
  EnableSystemTimers();

  /* Initialize key state table to 0's (all keys up, none toggled). */
  pw = (int *)(&rgbKeyState[256]);
  while (pw != (int *)rgbKeyState)
      *(--pw) = 0;

  /* Initialize the async state table to 0's. */
  lpw = (int FAR *)&rgbAsyncKeyState[64];
  while (lpw != (int FAR *)rgbAsyncKeyState)
       *(--lpw) = 0;

  /* Enable the Keyboard. */
  EnableKeyboard((FARPROC)keybd_event, (LPSTR)rgbKeyState);

  /* Copy the key state in rgbKeyState to rgbAsyncKeyState */
  CopyKeyState();

  /* Enable the Mouse. */
  if (oemInfo.fMouse)
      EnableMouse((FARPROC)mouse_event);

  if ((hSoundDriver = GetModuleHandle(szSound))
      && ((FARPROC)lpfnSoundEnable = GetProcAddress(hSoundDriver,szEnable)))
    {
      (*lpfnSoundEnable)();
    }

  /* call the network driver's enable function */
  if (pNetInfo && pNetInfo[20])
      (*(VOID (FAR PASCAL*)(VOID))pNetInfo[20])();


  /* Send the enable message to drivers if they are installed */
  InternalBroadcastDriverMessage(NULL, DRV_ENABLE,
                                 0L, 0L, 
                                 IBDM_FIRSTINSTANCEONLY);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DisableInput() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR DisableInput()

{
  MSG msg;
  VOID	  (FAR PASCAL* lpfnSoundDisable)(VOID);
  HANDLE   hSoundDriver;

  /* Send the disable message to drivers if they are installed 
   */
  InternalBroadcastDriverMessage(NULL, DRV_DISABLE,
                                 0L, 0L, 
                                 IBDM_FIRSTINSTANCEONLY|IBDM_REVERSE);


  /* Disable in the reverse order that stuff was enabled. */
  if (pNetInfo && pNetInfo[21])
      (*(VOID (FAR PASCAL*)(VOID))pNetInfo[21])();

  if ((hSoundDriver = GetModuleHandle(szSound))
      && ((FARPROC)lpfnSoundDisable = GetProcAddress(hSoundDriver,szDisable)))
    {
      (*lpfnSoundDisable)();
    }

  if (oemInfo.fMouse)
      DisableMouse();

  DisableKeyboard();

  DisableSystemTimers();

  /* Flush the System queue before we go. */
  while (ReadMessage(hqSysQueue, (LPMSG)&msg, NULL, 0, 0xFFFF, TRUE));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  EnableOEMLayer() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void API EnableOEMLayer()

{
  /* Resurrection and EnableInput must be in this order. */
  Resurrection(pdceFirst->hdc, 0L, 0L, 0L);
  EnableInput();

  /* Invalidate the desktop so all windows are redrawn. */
  RedrawWindow(hwndDesktop, NULL, NULL,
	RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_ERASE | RDW_FRAME);

  ShowCursor(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DisableOEMLayer() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

void API DisableOEMLayer()

{
  ShowCursor(FALSE);
  DisableInput();
  Death(pdceFirst->hdc);
}
