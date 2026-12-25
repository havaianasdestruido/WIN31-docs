/****************************************************************************/
/*									    */
/*  WINLOOP.C -								    */
/*									    */
/*	SysMessage Generation Functions					    */
/*									    */
/****************************************************************************/

#include "user.h"

#define EXTENDEDKEYMASK   0x8000

HWND FAR PASCAL HotKeyToWindow(WORD);
#ifdef PRELOADFONT
int FAR PreLoadFont(int);
#endif
/*WORD FAR PASCAL IdleTimer(HWND hwnd, WORD msg, int i, DWORD time);*/


#ifdef DISABLE

//==========================================================================
//
// WORD FAR PASCAL GetSysInputMode(void)
//
WORD modeInput = IMD_NONE;

WORD API GetSysInputMode(void)
{
    // Test this flag first, in case one of the other flags is set
    // temporarily while the message box is up.
    //
    if (fMessageBox)
	return IMD_SYSERRDLG;

    if (fInsideMenuLoop)
	return IMD_MENU;

    if (fInAltTab)
	return IMD_NEXTWINDOW;

    if (fTrack)
	return IMD_MOVESIZETRACK;

    return modeInput;
}

#endif

/*--------------------------------------------------------------------------*/
/*									    */
/*  SetCapture() -                                                          */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API ISetCapture(HWND hwnd)
{
    HWND hwndPrev = hwndCapture;

    Capture(hwnd, CLIENT_CAPTURE);

    return hwndPrev;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ReleaseCapture() -                                                      */
/*									    */
/*--------------------------------------------------------------------------*/

VOID API ReleaseCapture(VOID)
{
    Capture(NULL, NO_CAP_CLIENT);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  Capture() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

/****************************************************************************/
#ifdef COMMENT_LOCAL

ENTRY: HWND hwnd - window that mouse moves are to be directed to.
       int code	 - specifies in what coordinate system the mouse moves
		   are to be sent as.

EXIT: These globals are set:
    Set hwndCapture (the window that has the mouse captured)
    Set hqCapture   (the hq to wake up inside of WakeSomeone)
    Set codeCapture (how to translate the mouse messages)

IMPLEMENTATION:
    If the capture is being released, call SetFMouseMoved to generate
    a mouse move (so the new location will be known to who owns it).
#endif
/****************************************************************************/

void FAR PASCAL Capture(hwnd, code)

register  HWND  hwnd;
int	  code;
{
  if (hwnd == NULL && hwndCapture != NULL)
      SetFMouseMoved();

  hqCapture = NULL;
  hwndCapture = hwnd;
  codeCapture = code;

  if (hwndCapture != NULL)
      hqCapture = hwnd->hq;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SysToChar() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/****************************************************************************/
#ifdef COMMENT_LOCAL

EXIT: If the message was not made with the ALT key down, convert
      the message from a WM_SYSKEY* to a WM_KEY* message.

IMPLEMENTATION:
    The 0x2000 bit in the hi word of lParam is set if the key was
    made with the ALT key down.
#endif
/****************************************************************************/

#define SYS_ALTERNATE 0x2000

int FAR PASCAL SystoChar(message, lParam)

register  WORD  message;
LPARAM lParam;

{
  if (CheckMsgFilter(message, WM_SYSKEYDOWN, WM_SYSDEADCHAR) && !(HIWORD(lParam) & SYS_ALTERNATE))
      return(message - (WM_SYSKEYDOWN - WM_KEYDOWN));

  return(message);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MouseActivate() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

#define MA_PASSTHRU	    0
#define MA_SKIP 	    1
#define MA_REHITTEST	    2

/****************************************************************************/
#ifdef COMMENT_LOCAL

IMPLEMENTATION:
    The message is sent to the specified window.  In DefWindowProc, the
    message is sent to the windows parent.  The receiving window may
	    a) process the message,
	    b) skip the message totally, or
	    c) re-hit test message

    A WM_SETCURSOR message is also sent through the system to set the cursor.
#endif
/****************************************************************************/

int MouseActivate(register HWND hwnd,
			      WORD	message,
			      POINT	pt,
			      int	part)

{
  WORD		x, y;
  HWND		hwndTop;
  register int	result;

  /* No mouse activation if the mouse is captured. */
  if (hwndCapture != NULL)
      return(MA_PASSTHRU);

  result = MA_PASSTHRU;

  /* If we get hit with an INT24 in this function, we need to return
   * MA_SKIP or we will be in mouse down hell.
   */
  fInt24 = FALSE;

  hwndTop = hwnd;

  if ((message == WM_LBUTTONDOWN) || 
      (message == WM_RBUTTONDOWN) || (message == WM_MBUTTONDOWN))
    {
      while (TestwndChild(hwndTop))
	{
	  hwndTop = hwndTop->hwndParent;
	  x = pt.x - hwndTop->rcClient.left;
	  y = pt.y - hwndTop->rcClient.top;
	  SendMessage(hwndTop, WM_PARENTNOTIFY, (WPARAM)message, MAKELPARAM(x, y));
	}
    }

  /* Are we hitting an inactive top-level window WHICH ISN'T THE DESKTOP(!)? 
   */

  /* craigc 7-14-89 hitting either inactive top level or any child window, to
   * be compatible with 2.X.  Apps apparently needs this message.  
   */
  if ((hwndActive != hwnd) && (hwndTop != hwndDesktop))
    {
      switch (message)
	{
	  case WM_LBUTTONDOWN:
	  case WM_RBUTTONDOWN:
	  case WM_MBUTTONDOWN:

	      /* Send the MOUSEACTIVATE message. */
	      result = (int)(DWORD)SendMessage(hwnd,
					WM_MOUSEACTIVATE,
					(WPARAM)hwndTop,
					MAKELPARAM(part, message));

	      switch (result)
		{
		  case 0:
		  case MA_ACTIVATE:
		  case MA_ACTIVATEANDEAT:
		      /* If activation fails, swallow the message. */
		      if (hwndTop != hwndActive && 
                          !ActivateWindow(hwndTop, (codeCapture == NO_CAP_CLIENT ? AW_TRY2 : AW_TRY)))
			  result = MA_SKIP;
		      else if (TestWF(hwndTop, WFDISABLED))
			  result = MA_REHITTEST;
		      else if (result == MA_ACTIVATEANDEAT)
			  result = MA_SKIP;
		      else
			  result = MA_PASSTHRU;
                      break;

                  case MA_NOACTIVATEANDEAT:
                      result = MA_SKIP;
                      break;
		}
	}
    }

  if (fInt24)
      result = MA_SKIP;

  /* Now set the cursor shape. */
  SendMessage(hwnd, WM_SETCURSOR, (WPARAM)hwnd, MAKELPARAM(part, message));

  return(result);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  StoreMessage() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL StoreMessage(lpMsg, hwnd, message, wParam, lParam, time)

LPMSG	lpMsg;
HWND	hwnd; 
WORD	message;
WPARAM	wParam;
LPARAM	lParam;
DWORD	time;

{
  lpMsg->hwnd = hwnd;
  lpMsg->message = message;
  lpMsg->wParam = wParam;
  lpMsg->lParam = lParam;
  lpMsg->time = (time != 0L ? time : GetCurrentTime());
  lpMsg->pt = ptCursor;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ScanSysQueue() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/****************************************************************************/
#ifdef COMMENT_LOCAL

ENTRY: @MSG lpmsg - where to store the processed message.
		This points to MSG struct and not INTERNALMSG struct.
       @SYSMSG lpsysmsg - pointer to the hardware event message.
       HWND hwndFilter - window filter.
       WORD msgMinFilter - filter range.
       WORD msgMaxFilter;

EXIT: Returns 1 of 3 values:
    0: Message doesnt fit filters.
    1: Message needs to be thrown away.
    default: Destination hq.

IMPLEMENTATION:
    This routine looks at the hardware message, determines what
    window it will be in, determines what the input message will
    be, and then checks the destination window against hwndFilter,
    and the input message against msgMinFilter and msgMaxFilter.
#endif
/****************************************************************************/

BOOL ScanSysQueue(lpmsg, hwndFilter, msgMinFilter, msgMaxFilter, fRemove)

LPMSG lpmsg;
HWND  hwndFilter;
WORD  msgMinFilter;
WORD  msgMaxFilter;
BOOL  fRemove;

{
  HQ		hqCurrent;
  HWND		hwnd;
  int		part;
  WORD		message;
  WORD		wParam;
  LONG		lParam;
  POINT		pt;
  POINT		ptCursorT;
  HQ		hqKeyWake;
  HQ		hqMouseWake;
  LPQ		lpqCurrent;
  INTERNALSYSMSG Intsysmsg;
  int		codeMouseDown;
  BOOL		fHwndSysModal;
  BOOL		fOtherApp;
  BOOL		fParamSet = FALSE;
  BOOL		fPrevKeyState;
  BOOL		fExtKey;
  BOOL		fMouseHookCalled=FALSE;   /* Whether mouse hook was called */
  BOOL		fKbdHookCalled=FALSE; /* Whether the Keyboard hook was called */
  MOUSEHOOKSTRUCT  MouseHookParams;
  HARDWAREHOOKSTRUCT HardwareHookParams;

  hqCurrent = HqCurrent();

  /* Lock the system queue if it's currently unlocked. */
  if (hqSysLock == NULL)
      hqSysLock = hqCurrent;

  /* Flag to tell if locker was removing messages. */
  fLockNorem = (fRemove ? FALSE : TRUE);

  /* Return FALSE if system queue is not locked by current app. */
  if (hqSysLock != hqCurrent)
      return(FALSE);

  hqKeyWake = hqMouseWake = NULL;

RestartScan:
  idSysPeek = 0;

ContinueScan:
  while (TRUE)
    {
      idSysPeek = GetNextSysMsg(idSysPeek, (INTERNALSYSMSG FAR *)&Intsysmsg);

      if (idSysPeek == 0)
	  goto NoMessages;
      switch (message = Intsysmsg.ismOldMsg.message)
	{
	  case WM_QUEUESYNC:
	      /* This message is for CBT. */
	      /* The Loword contains the Window that must receive this QUEUESYNC.
	       * If it is NULL, use the hwndActive.
	       */
	      hwnd = (Intsysmsg.ismOldMsg.paramL ? 
	      		(HWND)(Intsysmsg.ismOldMsg.paramL) : hwndActive);
	      wParam = 0;
ssq_GenericMsg:
	      lParam = MAKELONG(Intsysmsg.ismOldMsg.paramL, Intsysmsg.ismOldMsg.paramH);

	      /* Check if this is intended for the current app. Use the mouse
	       * bit for WM_QUEUESYNC.
	       */
	      if (hwnd->hq != hqCurrent)
		{
		  /* If not for us, then remember who it is for. */
		  if (hqMouseWake == NULL)
		      hqMouseWake = hwnd->hq;
		  goto NoMessages;
		}

	      if (!CheckMsgFilter(message, msgMinFilter, msgMaxFilter))
		  goto NoMessages;

	      /* Eat the message. */
	      SkipSysMsg((SYSMSG FAR *)&Intsysmsg.ismOldMsg, fRemove);

	      /* If this is a hardware message, call the hardware hook */
	      if ((message != WM_QUEUESYNC) && (IsHooked(WH_HARDWARE)))
	        {
		  HardwareHookParams.hWnd = hwnd;
		  HardwareHookParams.wMessage = message;
		  HardwareHookParams.wParam = (WPARAM)wParam;
		  HardwareHookParams.lParam = (LPARAM)lParam;

		  if((BOOL)(DWORD)CallHook((fRemove ? HC_ACTION : HC_NOREM), NULL,
				(LPARAM)(LPSTR)&HardwareHookParams, WH_HARDWARE))
		      goto SkipMessage;   //The hook does not allow this; So, skip it.
		}

	      /* Return the message. */
	      goto ReturnMessage;


	  /* Mouse messages or Generic Hardware messages */
	  default:
ReprocessMsg:
              /* Save time this message occurred for screen save. */
              timeLastInputMessage = Intsysmsg.ismOldMsg.time;

	      if((message < WM_MOUSEFIRST) || (message > WM_MOUSELAST))
	        {
		  /* This is a generic hardware message to be directed to
		   * specific Window; Let us find that Window.
		   */
		  if(!(hwnd = (HWND)LOWORD(Intsysmsg.ismExtraInfo)))
		      hwnd = hwndActive;  // if NULL, the send it to hwndActive.
		  else
		    {
		      if(hwnd == (HWND)1)	  // if 1, send it to hwndFocus.
		          hwnd = hwndFocus;
		    }
		  wParam = HIWORD(Intsysmsg.ismExtraInfo);
		  goto  ssq_GenericMsg;
		}

	      /* Take the mouse position out of paramL and paramH */
	      pt.x = ptCursorT.x = Intsysmsg.ismOldMsg.paramL;
	      pt.y = ptCursorT.y = Intsysmsg.ismOldMsg.paramH;

	      part = HTCLIENT;		// Assume we have a capture.
	      hwnd = hwndCapture;
	      if (hwnd == NULL) 	// If not, do the hit-testing...
	      {
		  hwnd = WindowHitTest(hwndDesktop, pt, &part);

		  if (hwnd == NULL)
		      hwnd = hwndDesktop;

		  codeCapture = (part == HTCLIENT ? NO_CAP_CLIENT : NO_CAP_SYS);
	      }

	      if (fOtherApp = (hwnd->hq != hqCurrent))
		{
		  /* If we haven't already found a message that is intended
		   * for another app, remember that we have one.
		   */
		  if (hqMouseWake == NULL)
		      hqMouseWake = hwnd->hq;
		}

	      /* Now see if it matches the window handle filter. */
	      if (!CheckHwndFilter(hwnd, hwndFilter))
		  continue;

	      /* See if we need to map to a double click. */
	      codeMouseDown = 0;
	      switch (message)
		{
		  case WM_LBUTTONDOWN:
		  case WM_RBUTTONDOWN:
		  case WM_MBUTTONDOWN:
		      if (TestCF(hwnd, CFDBLCLKS) || 
                          codeCapture == NO_CAP_SYS || 
                          fMenu)  /* We need double clicks if in menu mode */
			 {
			   codeMouseDown++;
			   if (Intsysmsg.ismOldMsg.time <= timeDblClk && hwndDblClk == hwnd &&
					      PtInRect((LPRECT)&rcDblClk, pt) &&
							   msgDblClk == message)
			     {
			       message += (WM_LBUTTONDBLCLK - WM_LBUTTONDOWN);
			       codeMouseDown++;
			     }
			 }
		       /*** FALL THRU ***/

		  case WM_LBUTTONUP:
		  case WM_RBUTTONUP:
		  case WM_MBUTTONUP:
		      if (fMenuStatus)
			  fMenuStatus++;
		      break;
		}

	      /* Map message number & mouse coordinates based on hit test area
	       * code. 
	       */
	      switch (codeCapture)
		{
		  case NO_CAP_SYS:
		      message += (WM_NCMOUSEMOVE - WM_MOUSEMOVE);
		      wParam = part;
		      break;

		  case CLIENT_CAPTURE:
		  case NO_CAP_CLIENT:
		      pt.x -= hwnd->rcClient.left;
		      pt.y -= hwnd->rcClient.top;
		      break;

		  case WINDOW_CAPTURE:
		      pt.x -= hwnd->rcWindow.left;
		      pt.y -= hwnd->rcWindow.top;
		      break;
		}

	      /* Okay to unlock now, because either a) it's for another app
	       * but we're not going to look at the window handle again, or
	       * b) it's for the current app, which won't be destroying it.
	       */

	      /* Message number has been mapped: see if it fits the filter */
	      if (!CheckMsgFilter(message, msgMinFilter, msgMaxFilter))
		  continue;

	      /* If message is for another app but it fit our filter, then we
	       * should stop looking for messages: this will ensure that we
	       * don't keep looking and find and process a message that
	       * occured later than the one that should be processed by the
	       * other guy.  
	       */
	      if (fOtherApp)
		  goto NoMessages;

	      /* Set up hqCursor. */

              hqCursor = hqCurrent;

	      /* We want this thing: set up ptCursor if required. */
	      if (Intsysmsg.ismOldMsg.message == WM_MOUSEMOVE)
                  ptCursor = ptCursorT;

	      /* Let us call the mouse hook to find out if this click is
	       * permitted by them 
	       */
	      /* We want to inform the mouse hook before we test for
	       * HTNOWHERE and HTERROR; Otherwise, the mouse hook won't
	       * get these messages.
	       * Fix for Bug #7875 -- 12/10/91 -- SANKAR --
	       */
	      if(!fMessageBox)
	        {
		  if (IsHooked(WH_MOUSE))  // Check if mouse hook exists
		    {
	              fMouseHookCalled = TRUE;
		      MouseHookParams.pt = ptCursorT;
		      MouseHookParams.hwnd = hwnd;
		      MouseHookParams.wHitTestCode = part;
		      MouseHookParams.dwExtraInfo = Intsysmsg.ismExtraInfo;
		      if (CallMouseHook((fRemove ? HC_ACTION : HC_NOREM), (WPARAM)message,
			       (LPARAM)(LPMOUSEHOOKSTRUCT)&MouseHookParams))
      		          goto SkipMessage;  /* Not allowed by mouse hook; so,
					        skip it 
					      */
		    }
		}

	      /* If an HTERROR or HTNOWHERE occured, send the window the
	       * WM_SETCURSOR message so he can beep or whatever.  Then, skip
	       * the message and try the next one.  
	       */
	      switch (part)
		{
		  case HTERROR:
		  case HTNOWHERE:
		      /* Lock hwndSysModal before we call CheckHwndFilter */
		      fHwndSysModal = CheckHwndFilter(hwnd, hwndSysModal);

		      if (fHwndSysModal)
			{
			  /* Now set the cursor shape */
			  SendMessage(hwnd, WM_SETCURSOR, (WPARAM)hwnd,
				       MAKELPARAM(part, Intsysmsg.ismOldMsg.message));
			}

		      /* Skip the message */
		      goto SkipMessage;
		}

	      if (fRemove)
		{
		  /* Since the processing of a down click may cause the next
		   * message to be interpreted as a double click, we only want
		   * to do the double click setup if we're actually going to
		   * remove the message.  Otherwise, the next time we read the
		   * same message it would be interpreted as a double click.  
		   */
		  switch (codeMouseDown)
		    {
		      case 1:	  /* down click: set up for later possible
				     double click 
				   */
			  msgDblClk = Intsysmsg.ismOldMsg.message;
			  timeDblClk = Intsysmsg.ismOldMsg.time + 
                                       (DWORD)dtDblClk;
			  hwndDblClk = hwnd;
			  SetRect(&rcDblClk, 
                                  ptCursorT.x - rgwSysMet[SM_CXDOUBLECLK] /2,
				  ptCursorT.y - rgwSysMet[SM_CYDOUBLECLK] /2,
				  ptCursorT.x + rgwSysMet[SM_CXDOUBLECLK] /2,
				  ptCursorT.y + rgwSysMet[SM_CYDOUBLECLK] /2);
			  break;

		      case 2:	  /* double click: finish processing */
			  timeDblClk = 0L;
			  break;

		      default:
			  break;
		    }

		  /* Set mouse cursor and allow app to activate window only
		   * if we're removing the message.
		   */
		  switch (MouseActivate(hwnd, Intsysmsg.ismOldMsg.message, ptCursorT, part))
		    {
SkipMessage:
		      case MA_SKIP:
			  SkipSysMsg((SYSMSG FAR *)&Intsysmsg.ismOldMsg, TRUE);

			  /* Inform the CBT Hook that we skipped a mouse click

			   */
			  if(fMouseHookCalled)
			    {
			      if (IsHooked(WH_CBT))
				  CallHook(HCBT_CLICKSKIPPED, (WPARAM)message,
				       (LPARAM)(LPMOUSEHOOKSTRUCT)&MouseHookParams, WH_CBT);
			      fMouseHookCalled = FALSE;
			    }

			  /* Inform the CBT Hook that we skipped Key */
			  if(fKbdHookCalled)
			    {
			      if (IsHooked(WH_CBT))
				  CallHook(HCBT_KEYSKIPPED, (WPARAM)wParam, (LPARAM)lParam, WH_CBT);
			      fKbdHookCalled = FALSE;
			    }

			  /* If we aren't removing messages, don't reset
			   * idSysPeek otherwise we will go into an infinite
			   * loop if keyboard hook says to ignore the message.
			   * (bobgu 4/7/87) 
			   */
			  if (!fRemove)
			      goto ContinueScan;
			  else
			      goto RestartScan;

		      case MA_REHITTEST:
			  /* Reprocess the message. */
			  goto ReprocessMsg;

		    }
		}

	      /* Eat the message from sys queue (and set keystate table). */
	      SkipSysMsg((SYSMSG FAR *)&Intsysmsg.ismOldMsg, fRemove);

	      if(fRemove && fMouseHookCalled && IsHooked(WH_CBT))
	        {
		  CallHook(HCBT_CLICKSKIPPED, (WPARAM)message,
		      (LPARAM)(LPMOUSEHOOKSTRUCT)&MouseHookParams, WH_CBT);
		}
	      fMouseHookCalled = FALSE;

	      /* Calculate virtual key state bitmask for wParam. */
	      if (message >= WM_MOUSEFIRST)
		{
		  /* This is a USER mouse messages. */
		  /* Calculate the bit mask for the virtual key state. */
		  wParam = 0;
		  if ((char)rgbKeyState[VK_LBUTTON] < 0)
		      wParam |= MK_LBUTTON;
		  if ((char)rgbKeyState[VK_RBUTTON] < 0)
		      wParam |= MK_RBUTTON;
		  if ((char)rgbKeyState[VK_MBUTTON] < 0)
		      wParam |= MK_MBUTTON;
		  if ((char)rgbKeyState[VK_SHIFT] < 0)
		      wParam |= MK_SHIFT;
		  if ((char)rgbKeyState[VK_CONTROL] < 0)
		      wParam |= MK_CONTROL;
		}

	      lParam = MAKELONG(pt.x, pt.y);
	      goto ReturnMessage;

	  case WM_KEYDOWN:
	  case WM_SYSKEYDOWN:
              /* Save the time this message occurred so that we can support
	       * screen saving.
	       */
              timeLastInputMessage = Intsysmsg.ismOldMsg.time;

	      wParam = (char)Intsysmsg.ismOldMsg.paramL & 0xFF;

	      /* If the Alt key is down and another key is hit, switch off
	       * fMenuStatus since this is not a menu key anymore.
	       */
	      if (wParam != VK_MENU)
		  fMenuStatus = FALSE;

	      /* Was CTRL-ESC pressed? */
	      if ((wParam == VK_ESCAPE) && (rgbKeyState[VK_CONTROL] & 0x80))
		{
		  /* When we are doing an EndSession switching to the tasklist
		   * must be prevented; Also, whenever we are in a SysModal
		   * dialogbox, we must prevent this; During EndSession any
		   * window that gets activated will automatically become a
		   * Sysmodal window; So, it is sufficient to check if the
		   * active window is sysmodal window!  Fix for Bug #5218
		   * --SANKAR-- 10-12-89 Also, we need to check for hard sys
		   * modal message boxes. davidds. 
		   */
		  if (!fMessageBox && hwndActive != hwndSysModal)
		      PostMessage(hwndActive, WM_SYSCOMMAND, (WPARAM)SC_TASKLIST, 0L);
		  SkipSysMsg((SYSMSG FAR *)&Intsysmsg.ismOldMsg, TRUE);
		  goto RestartScan;
		}

	      /* Check if it is the PrintScrn key. */
	      if (wParam == VK_SNAPSHOT)
		{
		  /* Remove this message from Sys que */
		  SkipSysMsg((SYSMSG FAR *)&Intsysmsg.ismOldMsg, TRUE);

		  if (!fMessageBox)
                    {
		      /* Don't snap the screen if we are displaying a hard sys
		       * modal box otherwise we bring in a non resident
		       * segment and die... Also, we can't snap the screen if
		       * the screen is locked.  This is so that we don't snap
		       * when the user is in the middle of sizing or dragging
		       * a window.  
		       */
		      /* PRTSCRN	   => Snap the whole screen.
		       * SHIFT-PRTSCRN => Snap the current window.
		       */
		      if ((Intsysmsg.ismOldMsg.paramL & 0xFF00) == 0x0100)
                          /* If alt key is down snap desktop */
			  SnapWindow(hwndDesktop);
		      else
			  SnapWindow(hwndActive);
                    }
		  goto RestartScan;
		}

              /* Check for hot keys being hit if any are defined. Make sure we
	       * aren't at sysmodal time because HotKeyToWindow isn't resident
	       * and no use even checking for hotkeys at sys modal time
	       * because we couldn't switch anyway. 
	       */
              if (!fMessageBox && !hwndSysModal && cHotKeyCount)
                {
                  WORD key = wParam;

    	          if (rgbKeyState[VK_MENU] & 0x80)
                      /* ALT Key down.
		       */
                      key |= 0x0400;

                  if (rgbKeyState[VK_CONTROL] & 0x80)
                      key |= 0x0200;

                  if (rgbKeyState[VK_SHIFT] & 0x80)
                      key |= 0x0100;

                  key = (WORD)HotKeyToWindow(key);

                  if (key)
                    {
	              PostMessage(hwndActive, WM_SYSCOMMAND, 
			          (WPARAM)SC_HOTKEY, MAKELPARAM(key,0));

     		      /* Remove this message from Sys que */
   		      SkipSysMsg((SYSMSG FAR *)&Intsysmsg.ismOldMsg, TRUE);
  		      goto RestartScan;
                    }
                }

	      /*** FALL THRU ***/

	  case WM_SYSKEYUP:
	  case WM_KEYUP:
              /* Save time this message occurred for screen save. */
              timeLastInputMessage = Intsysmsg.ismOldMsg.time;

	      /* Convert F10 to SysKey for new apps. */
	      if ((Intsysmsg.ismOldMsg.paramL & 0xFF) == VK_F10)
		  message |= (WM_SYSKEYDOWN - WM_KEYDOWN);

	      if ((rgbKeyState[VK_CONTROL] & 0x80) && ((Intsysmsg.ismOldMsg.paramL & 0xFF) == VK_ESCAPE))
		  message |= (WM_SYSKEYDOWN - WM_KEYDOWN);

	      /*** FALL THRU ***/

	      /* Those crazy Excel guys want to be able to feed WM_CHAR
	       * messages through the playback hook. Why? Because they want
	       * to be able to convert a string of characters into key messages
	       * and feed them to themselves or other apps.  Unfortunately
	       * there are no machine independent virtual key codes for
	       * some characters (for example '$'), so they need to send those
	       * through as WM_CHARs. (EDF 6/10/87)
	       *
	       * Yes, you too can hack our code!  Simply send $400 to...
	       */
	  case WM_CHAR:
#ifdef KOREA
	  case WM_INTERIM:
#endif
	      /* If no focus, send to active window as SYS messages. */
	      if (hwndFocus == NULL || !(hwnd = hwndFocus))
		{
		  if (hwndActive != NULL && (hwnd = hwndActive))
		    {
		      if (CheckMsgFilter(message, WM_KEYDOWN, WM_DEADCHAR))
			  message += (WM_SYSKEYDOWN - WM_KEYDOWN);
		    }
		  else
		      goto SkipMessage;
		}

	      /* Check if this is intended for the current app. */
	      if (fOtherApp = (hwnd->hq != hqCurrent))
		{
		  /* If not for us, then remember who it is for. */
		  if (hqKeyWake == NULL)
		      hqKeyWake = hwnd->hq;
		}

	      /* Lock hwndSysModal before we call CheckHwndFilter(). */
	      fHwndSysModal = CheckHwndFilter(hwnd, hwndSysModal);

	      /* See if this thing matches our filter. */
	      if (!CheckMsgFilter(message, msgMinFilter, msgMaxFilter) ||
				    !CheckHwndFilter(hwnd, hwndFilter) ||
						       !fHwndSysModal)
		  continue;

	      /* Okay to unlock now, because either a) it's for another app
	       * but we're not going to look at the window handle again, or
	       * b) it's for the current app, which won't be destroying it.
	       */

	      /* If this message is not for us but it matches our filter,
	       * then stop searching to make sure the other guy processes
	       * his message first.
	       */
	      if (fOtherApp)
		  goto NoMessages;

	      /* Get the previous up/down state of the key here since
	       * SkipSysMsg() sets the key state table and destroys the
	       * previous state info.
	       */
	      fPrevKeyState = rgbKeyState[Intsysmsg.ismOldMsg.paramL & 0xff] & 0x80;

	      /* Eat the message from sys queue (and set keystate table). */
	      SkipSysMsg((SYSMSG FAR *)&Intsysmsg.ismOldMsg, fRemove);

	      if (!fParamSet)
		{
		  /* NOTE: The following assumes WM_KEYDOWN is even and WM_KEYUP is odd */
		  /* Check if it is an extended key */
		  fExtKey = (Intsysmsg.ismOldMsg.paramH & EXTENDEDKEYMASK);
		  wParam = (Intsysmsg.ismOldMsg.paramL & 0xFF);
		  lParam = MAKELONG((Intsysmsg.ismOldMsg.paramH & ~EXTENDEDKEYMASK),
		  /* Low word is repeat count */
		  /* High bit is whether this is an up or down transition */
			      (message & 0x01 ? 0x8000 : 0x0000) |
		  /* Next-to-high bit of lParam is previous state of key */
			      (fPrevKeyState ? 0x4000 : 0x0000) |
		  /* Next bit is state of alt key */
			      ((rgbKeyState[VK_MENU] & 0x80) ? 0x2000 : 0x0000) |
		  /* Next bit is menu on flag */
			      (fMenu ? 0x1000 : 0x0000) |
		  /* Next bit is dialog on or not */
			      (fDialog ? 0x0800 : 0x000) |
		  /* 24th bit is for Extended keys */
			      (fExtKey ? 0x0100 : 0x000) |
		  /* Low byte is scan code */
			      HIBYTE(Intsysmsg.ismOldMsg.paramL)
			      );
		}

	      /* If we are removing the message, call the keyboard hook with
	       * HC_ACTION, otherwise call the hook with HC_NOREM to let it
	       * know that the message is not being removed.
	       */
	      if (!fMessageBox)
	        {
		  if(IsHooked(WH_KEYBOARD))
		    {
		      fKbdHookCalled = TRUE;
		      if (CallKbdHook(fRemove ? HC_ACTION : HC_NOREM, (WPARAM)wParam, (LPARAM)lParam))
		          goto SkipMessage;
		    }
		}

              if (fKbdHookCalled && fRemove && IsHooked(WH_CBT))
		  CallHook(HCBT_KEYSKIPPED, (WPARAM)wParam, (LPARAM)lParam, WH_CBT);

	      fKbdHookCalled = FALSE;
	      goto ReturnMessage;
	}

    } /* End of the GetNextSysMsg() loop */

ReturnMessage:
  /* We have a message to return.  Set up the queue for return. */
  lpqCurrent = LpqFromHq(hqCurrent);
  lpqCurrent->ptLast = ptCursor;
  lpqCurrent->timeLast = Intsysmsg.ismOldMsg.time;
  lpqCurrent->dwExtraInfoLast = Intsysmsg.ismExtraInfo;

  /* idSysLock value of 1 indicates that the message came from the Sys queue. 
   */
  lpqCurrent->idLast = idSysLock = 1;

  /* Now see if our input bit is set for this input. If it isn't, set ours
   * and clear the guy who had it previously.
   */
  TransferWakeBit(message);

  /* Clear the input bits if no messages in the system queue. */
  ClearWakeBit(QS_MOUSE | QS_KEY, TRUE);

  StoreMessage(lpmsg, hwnd, message, (WPARAM)wParam, (LPARAM)lParam, Intsysmsg.ismOldMsg.time);
  return(TRUE);

NoMessages:
  /* The message was for another app, or none were found that fit the filter. 
   */

  /* Unlock the system queue */
  idSysLock = 0;
  hqSysLock = NULL;

  /* Wake up someone else if we found a message for him. */
  if ((WORD)hqKeyWake | (WORD)hqMouseWake)
    {
      if (hqKeyWake != NULL)
	{
	  SetWakeBit(hqKeyWake, QS_KEY);
	  ClearWakeBit(QS_KEY, FALSE);
	}

      if (hqMouseWake != NULL)
	{
	  SetWakeBit(hqMouseWake, QS_MOUSE);
	  ClearWakeBit(QS_MOUSE, FALSE);
	}
    }
  else
      ClearWakeBit(QS_MOUSE | QS_KEY, TRUE);
  return(FALSE);
}


BOOL API IsUserIdle()
{
  DWORD delta;

  if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
      return (FALSE);

  if (GetAsyncKeyState(VK_RBUTTON) & 0x8000)
      return (FALSE);

  if (GetAsyncKeyState(VK_MBUTTON) & 0x8000)
      return (FALSE);

#ifdef PRELOADFONT
  {
    static int iFont = 0;  // Tells us which font entry we need to try and load next.

    // See if we can preload a font.
    if (iFont != -1)
        iFont = PreLoadFont(iFont);
  }
#endif

  /* We can do our screen save time checks here. Don't check if a system modal
   * dialog box is visible.
   */
  if (!hwndSysModal && (iScreenSaveTimeOut > 0) && timeLastInputMessage)
    {
      /* Should we screen save? */
      delta = (GetCurrentTime() - timeLastInputMessage);

        /* Gotta keep the casting correct on the multiply below. The C6
	 * compiler actually generates a MUL if you do a word multiplied by
	 * long and preserves ax,dx properly if you cast to a DWORD... 
	 */
        if ((DWORD)((WORD)iScreenSaveTimeOut * 1000L) < delta)
        {
          if (hwndActive &&
              (!((WinFlags & WF_ENHANCED) &&
                 (IsWinoldapTask(GetWindowTask(hwndActive))))))
            {
              /* Don't screen save if a non iconic win old app is active.
	       * Especially for 386p mode with a windowed vm 
	       */
	      PostMessage(hwndActive, WM_SYSCOMMAND, (WPARAM)SC_SCREENSAVE, 0L);
              /* Set this to 0 so that we don't try to screen save again till
	       * we get another input message.  
	       */
              timeLastInputMessage = 0;
            }
        }
    }

  return(TRUE);
}

WORD CALLBACK IdleTimer(HWND hwnd, WORD msg, int id, LONG lParam)
{
  IsUserIdle();
  return(TRUE);
}

#ifdef DEBUG
/*--------------------------------------------------------------------------*/
/*									    */
/*  Quit()								    */
/*									    */
/*--------------------------------------------------------------------------*/

void API Quit()

{
  Death(pdceFirst->hdc);
  ExitKernel(0);
}
#endif
