/****************************************************************************/
/*									    */
/*  WMCREATE.C -							    */
/*									    */
/*	Window Creation Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "winmgr.h"



/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateWindowEx() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND API ICreateWindowEx(
	DWORD	      dwExStyle,
	LPCSTR	      lpszClass,
	LPCSTR	      lpszName,
	DWORD	      style,
	int	      x,
	int	      y,
	int	      cx,
	int	      cy,
	HWND hwndParent,   /* This is a part of CREATESTRUCT; So, must not be modified */
	HMENU	      hMenu,
	HINSTANCE     hInstance,
	VOID FAR*     lpCreateParams)
{
  register HWND hwnd;
  WORD		mask;
  BOOL		fChild;
  PCLS		pcls;
  PPCLS		ppcls;
  RECT		rc;
  int		dx;
  int		dy;
  int		xSave, ySave, cxSave, cySave;
  int		sw = SW_SHOW;
  BOOL		fDefPos = FALSE;
  HWND		hwndZOrder;
  CBT_CREATEWND cbtparams;

  /* We need this local  hwndLocalParent here to modify because if we modify
   * the hwndParent, then the CREATESTRUCT passed along with WM_CREATE will
   * have a hwndParent which is different from the one passed to this
   * function; We never had this problem before because we declared hwndParent
   * as a register variable; But now with the "-Oe" compiler option, 
   * we can not be sure that the compiler will allocate a register for this
   * variable; So, here we allocate a local variable for this.
   *  --SANKAR-- 08/23/90
   */
  register HWND		hwndLocalParent;

  /* Make a local copy of the parameter hwndParent */
  hwndLocalParent = hwndParent;

  /* Don't allow child windows without a parent handle. */
  if ((HIWORD(style) & MaskWF(WFTYPEMASK)) == MaskWF(WFCHILD) && !hwndLocalParent)
    {
      UserLogError(DBF_ERROR, ERR_CREATEWND, "CreateWindow(): Invalid parent hwnd");
      return NULL;
    }

  if (!hInstance)
    {
      /* Map null hinstances to something better to keep bozo apps running.
       */
      UserLogError(DBF_ERROR, ERR_CREATEWND, "CreateWindow(): NULL instance handle");

      hInstance = (HANDLE)LOWORD(GlobalHandle(HIWORD((DWORD)(LPSTR)&sw)));
      if (Is310Compat(hInstance))
          return NULL;
    }

  /* Make sure we can get the window class. */
  if ((!(ppcls = GetClassPtr(lpszClass, hInstance, TRUE))) || 
      (!(pcls = *ppcls)))
    {
      UserLogError(DBF_ERROR, ERR_CREATEWND, "CreateWindow failed: Window class not found");
      return NULL;
    }

  /*----------------------------------*/
  /*	Allocate the WND struct	      */
  /*----------------------------------*/

  /* Allocate memory for regular windows. */
  hwnd = (HWND)AllocP(ST_WND, sizeof(WND) + pcls->cbwndExtra);

  if (!hwnd)
    {
      UserLogError(DBF_WARNING, ERR_CREATEWND, "CreateWindow failed: Out of memory");
      return NULL;
    }

  /* NOTE: lpszClassName is invalid after AllocP above */

  /* Stuff in the hq, class pointer, and window style. */
  hwnd->hq = HqCurrent();
  hwnd->pcls = pcls;
  hwnd->style = style;

#ifdef WORDEXSTYLE
  // HACK ALERT: Only the low-order 16 bits of the exStyle are stored
  // (since none are allocated in the hi word).  This can be changed
  // in the future if we need more bits.
  // See also the hacks in Get/SetWindowWord to deal with this...
  //
#if (WS_EX_VALID >> 16)
#error	"Need to change hwnd->dwExStyle declaration!"
#endif

  hwnd->dwExStyle = LOWORD(dwExStyle);
#else
  hwnd->dwExStyle = dwExStyle;
#endif

  // If a 3.1-compatible application is creating the window, set this
  // bit to enable various backward-compatibility hacks.
  //
  // If it's not 3.1 compatible, see if we need to turn on the PixieHack
  // (see wmupdate.c for more info on this)
  //
  if (Is310Compat(hInstance))
      SetWF(hwnd, WFWIN31COMPAT);
  else if (GetAppCompatFlags(LpqFromHq(hwnd->hq)->hTask) & GACF_ALWAYSSENDNCPAINT)
      SetWF(hwnd, WFALWAYSSENDNCPAINT);

  mask = 0;
  ClrWF(hwnd, WFVISIBLE);

  /* Defaultly position non-child windows at the top of their list. */

  hwndZOrder = HWND_TOP;

  // Inform the CBT hook that a window is being created.  Pass it
  // the CreateParams and the window handle that the new one will be inserted
  // after.  The CBT hook handler returns TRUE to prevent the window
  // from being created.  It can also modify the CREATESTRUCT info, which
  // will affect the size, parent, and position of the window.
  //
  cbtparams.lpcs	    = (LPCREATESTRUCT)&lpCreateParams;
  cbtparams.hwndInsertAfter = hwndZOrder;
  if ((BOOL)(DWORD)CallHook(HCBT_CREATEWND, (WPARAM)hwnd,
	  (LPARAM)(LPCBT_CREATEWND)&cbtparams, WH_CBT))
    {
      goto MemError;
    }

  hwndZOrder = cbtparams.hwndInsertAfter;

   if (!TestwndTiled(hwnd))
   {
      /*
      ** CW_USEDEFAULT is only valid for a tiled/overlapped window,
      ** which this isn't -- make sure CW_USEDEFAULT isn't used
      */
      if (x  == CW_USEDEFAULT) x  = y  = 0;
      if (cx == CW_USEDEFAULT) cx = cy = 0;
   }

  /* Make local copies of these parameters. */
  xSave  = x;
  ySave  = y;
  cxSave = cx;
  cySave = cy;

  /*----------------------------------*/
  /*	Position Child Windows	      */
  /*----------------------------------*/

  if (fChild = TestwndChild(hwnd))
    {
      /* Child windows are offset from the parent's origin. */
      xSave += hwndLocalParent->rcClient.left;
      ySave += hwndLocalParent->rcClient.top;

      /* Defaultly position child windows at bottom of their list. */

      hwndZOrder = HWND_BOTTOM;
    }

  /*----------------------------------*/
  /*	Position Tiled Windows	      */
  /*----------------------------------*/

  /* Is this a Tiled/Overlapping window? */
  if (TestwndTiled(hwnd))
    {
      /* Force the WS_CLIPSIBLINGS window style and add a caption and a border. */
      SetWF(hwnd, WFCLIPSIBLINGS);
      mask = MaskWF(WFCAPTION) | MaskWF(WFBORDER);

      /* Set bit that will force size message to be sent at SHOW time. */
      SetWF(hwnd, WFSENDSIZEMOVE);

      /* Here is how the "tiled" window initial positioning works...
       * If the app is a 1.0x app, then we use our standard "stair step"
       * default positioning scheme.  Otherwise, we check the x & cx
       * parameters.  If either of these == CW_USEDEFAULT then use the
       * default position/size, otherwise use the position/size they
       * specified.  If not using default position, use SW_SHOW for the
       * ShowWindow() parameter, otherwise use the y parameter given.
       */

      /* Default to passing the y parameter to ShowWindow(). */
      if ((x == CW_USEDEFAULT) && (ySave != CW_USEDEFAULT))
	      sw = ySave;

      /* Calculate the rect which the next "stacked" window will use. */
      SetTiledRect(hwnd, (LPRECT)&rc);

      /* Did the app ask for default positioning? */
      if ((x == CW_USEDEFAULT))
	{
	  /* Use default positioning. */
	  fDefPos = TRUE;
	  x = xSave = rc.left;
	  y = ySave = rc.top;
	}
      else
	{
	  /* Use the apps specified positioning.  Undo the "stacking"
	   * effect caused by SetTiledRect().
	   */
	  if (iwndStack)
	      iwndStack--;
	}

      /* Did the app ask for default sizing? */
      if (cxSave == CW_USEDEFAULT) 
	{
	  /* Use default sizing. */
	  cxSave = rc.right - x;
	  cySave = rc.bottom - y;
	}
      else if (fDefPos)
	{
	  /* The app wants default positioning but not default sizing.
	   * Make sure that it's still entirely visible.
	   */
	  dx = (xSave + cxSave) - rcScreen.right;
	  dy = (ySave + cySave) - rcScreen.bottom;
	  if (dx > 0)
	    {
	      x -= dx;
	      xSave = x;
	      if (xSave < 0)
		  xSave = x = 0;
	    }

	  if (dy > 0)
	    {
	      y -= dy;
	      ySave = y;
	      if (ySave < 0)
		  ySave = y = 0;
	    }
	}

    }

  /*----------------------------------*/
  /*	Position Popup Windows	      */
  /*----------------------------------*/

  if (TestwndPopup(hwnd))
    {
      if (hwnd != hwndDesktop)
	{
	  /* Force the WS_CLIPSIBLINGS style. */
	  SetWF(hwnd, WFCLIPSIBLINGS);
	}
    }

  /* Shove in those default style bits. */
  *(((WORD *)&hwnd->style) + 1) |= mask;

  hwnd->hName = NULL;

  /*----------------------------------*/
  /*	Menu/SysMenu Stuff	      */
  /*----------------------------------*/

  /* If there is no menu handle given and it's not a child window but
   * there is a class menu, use the class menu.
   */
  if (hMenu == NULL && !fChild && pcls->lpszMenuName != NULL)
    {
      /* The segment part of pcls->lpszMenuName may be invalid if it's
       * not NULL: we need to replace with the current Window's DS.
       */
      hMenu = LoadMenu(pcls->hModule,
		  (HIWORD(pcls->lpszMenuName) != NULL ?
		      (LPSTR)((PSTR)(DWORD)pcls->lpszMenuName) : pcls->lpszMenuName));
    }

  /* Store the menu handle. */
  hwnd->hMenu = hMenu;

  /* Delete the Close menu item if directed. */
  if (TestCF(hwnd, CFNOCLOSE))
    {
      /* Do this by position since the seperator does not have an ID. */
      hMenu = GetSystemMenu(hwnd, FALSE);
      DeleteMenu(hMenu, 5, MF_BYPOSITION);
      DeleteMenu(hMenu, 5, MF_BYPOSITION);      
    }

  /* Store the instance handle and window proc address. */
  hwnd->hInstance = hInstance;
  hwnd->lpfnWndProc = pcls->lpfnWndProc;

  /*----------------------------------*/
  /*	Parent/Owner Stuff	      */
  /*----------------------------------*/

  /* If this isn't a child window, reset the Owner/Parent info. */
  if (!fChild)
    {
      hwnd->hwndLastActive = hwnd;
      if (hwndLocalParent != NULL && hwndLocalParent != hwndDesktop)
        {
	  hwnd->hwndOwner = (HWND)GetTopLevelWindow(hwndLocalParent);

          // If our owner is topmost, then we must be, too.
          //
          if (hwnd->hwndOwner && TestWF(hwnd->hwndOwner, WEFTOPMOST))
              SetWF(hwnd, WEFTOPMOST);
        }
      else
	  hwnd->hwndOwner = NULL;

      hwndLocalParent = hwndDesktop;
    }

  /* Store backpointer to parent. */
  hwnd->hwndParent = hwndLocalParent;

  if (!TestWF(hwnd, WFWIN31COMPAT))
  {
      // BACKWARD COMPATIBILITY HACK
      //
      // In 3.0, CS_PARENTDC overrides WS_CLIPCHILDREN and WS_CLIPSIBLINGS,
      // but only if the parent is not WS_CLIPCHILDREN.
      // This behavior is required by PowerPoint and Charisma, among others.
      //
      if ((pcls->style & CS_PARENTDC) && !TestWF(hwndLocalParent, WFCLIPCHILDREN))
      {
#ifdef DEBUG
          if (TestWF(hwnd, WFCLIPCHILDREN))
              DebugErr(DBF_WARNING,
                      "WS_CLIPCHILDREN overridden by CS_PARENTDC");
          if (TestWF(hwnd, WFCLIPSIBLINGS))
              DebugErr(DBF_WARNING,
                      "WS_CLIPSIBLINGS overridden by CS_PARENTDC");
#endif
          ClrWF(hwnd, (WFCLIPCHILDREN | WFCLIPSIBLINGS));
      }
  }
  /*----------------------------------*/
  /*	Final Window Positioning      */
  /*----------------------------------*/

  //
  // HACK ALERT: AdjustSize() will send a WM_GETMINMAXINFO message to
  // top-level windows! (this is BEFORE we've even sent WM_NCCREATE)
  //
  AdjustSize(hwnd, &cxSave, &cySave);

  // Calculate final window dimensions...
  //
  hwnd->rcWindow.left	= xSave;
  hwnd->rcWindow.right	= xSave + cxSave;
  hwnd->rcWindow.top	= ySave;
  hwnd->rcWindow.bottom = ySave + cySave;

  /* Byte align the client area (if necessary). */
  CheckByteAlign(hwnd, &hwnd->rcWindow);

  /*----------------------------------------------------------------*/
  /*   Increment the Window Reference Count in the Class structure  */
  /*   Because FreeWIndow() decrements the count, incrementing has  */
  /*   to be done now.						    */
  /*   Incase of error, FreeWindow() will decrement it              */
  /*----------------------------------------------------------------*/
  
  pcls->cWndReferenceCount++;

#ifdef DEBUG
  if (pcls->cWndReferenceCount < 0)   /* Check for overflow */
      DebugErr(DBF_ERROR, "Window class reference count overflow");
#endif

  /*----------------------------------*/
  /*	Window Creation		      */
  /*----------------------------------*/

#ifdef DISABLE
  /* First ask the CBT hook if we can Create this Window */
  if ((BOOL)CallHook(HCBT_CREATEWND, (WORD)hwnd, (DWORD)((LPCREATESTRUCT)&lpCreateParams), WH_CBT))
      goto MemError;
#endif

  // If the window is an OWNDC window, or if it is CLASSDC and the
  // class DC hasn't been created yet, create it now.
  //
  if (TestCF2(pcls, CFOWNDC) || (TestCF2(pcls, CFCLASSDC) && pcls->pdce == NULL))
  {
      if (CreateCacheDC(hwnd, DCX_NEEDFONT) == NULL)
      {
	  goto MemError;
      }
  }

  /* Send a NCCREATE message to the window. */
  /* NOTE: lpszName may be invalid after call to WM_NCCREATE */
  if (!SendMessage(hwnd, WM_NCCREATE, 0,
		   (LPARAM)((LPCREATESTRUCT)&lpCreateParams)))
    {
MemError:
      FreeWindow(hwnd);
      DebugErr(DBF_WARNING, "CreateWindow: Out of memory");
      return NULL;
    }

  /* The Window is now officially "created."  Change the relevant global
   *	stuff.
   */

  /* If we're creating the desktop, store away it's handle.
   *  NOTE: The desktop is the first window created.
   */
  if (hwndDesktop == NULL)
      hwndDesktop = hwnd;

  /* Update the Parent/Child linked list. */
  if (hwndLocalParent != NULL)
    {
      if (!fChild)
        {
          // If this is a top level window, deal with any TOPMOST fiddling
          // we might have to do.  The rules are:
          //
          // If not topmost now, make it topmost if ZOrder is TOPMOST,
          // or if it's being inserted ABOVE the last TOPMOST window.
          //
          // If topmost now, clear the topmost bit if HWND_BOTTOM.
          // In both cases, map HWND_TOPMOST to HWND_TOP for LinkWindow().
          //
          if (hwndZOrder == HWND_BOTTOM)
            {
              // no special handling required.
            }
          else if (hwndZOrder == HWND_NOTOPMOST)
            {
              ClrWF(hwnd, WEFTOPMOST);
              hwndZOrder = GetLastTopMostWindow();
            }
          else if (hwndZOrder == HWND_TOPMOST)
            {
              SetWF(hwnd, WEFTOPMOST);
              hwndZOrder = HWND_TOP;
            }
          else if (hwndZOrder == HWND_TOP)
            {
              if (!TestWF(hwnd, WEFTOPMOST))
                  hwndZOrder = GetLastTopMostWindow();
            }
          else
            {
              // If we're positioning above the last topmost window,
              // then this window must be topmost too.  Otherwise, it ISN'T
              // topmost.
              //
              if (TestWF(hwndZOrder, WEFTOPMOST) &&
                      (TestWF(hwnd, WEFTOPMOST) || hwndZOrder != GetLastTopMostWindow()))
                {
                  SetWF(hwnd, WEFTOPMOST);
                }
              else
                {
                  ClrWF(hwnd, WEFTOPMOST);
                }
            }
        }
      LinkWindow(hwnd, hwndZOrder, &hwndLocalParent->hwndChild);
    }


  /*----------------------------------*/
  /*	Message Sending		      */
  /*----------------------------------*/

  /* Send a NCCALCSIZE message to the window and have it return the official
   *   size of its client area.
   *
   * NOTE: "rc" must be a stack variable in case DS moves.
   */
  rc = hwnd->rcWindow;
  SendMessage(hwnd, WM_NCCALCSIZE, (WPARAM)FALSE, (LPARAM)(LPRECT)&rc);
  hwnd->rcClient = rc;

  /* Send a CREATE message to the window. */
  if (SendMessage(hwnd, WM_CREATE, 0, (LPARAM)(LPCREATESTRUCT)&lpCreateParams) == ((LRESULT)-1L))
    {
      DestroyWindow(hwnd);
      return NULL;
    }

  /* If this is a Tiled/Overlapped window, don't send size or move msgs yet. */
  if (!TestWF(hwnd, WFSENDSIZEMOVE))
    {
      SendSizeMessage(hwnd, SIZENORMAL);

      if (hwndLocalParent)
	{
	  rc.left -= hwndLocalParent->rcClient.left;
	  rc.top  -= hwndLocalParent->rcClient.top;
	}
      SendMessage(hwnd, WM_MOVE, 0, MAKELPARAM(rc.left, rc.top));
    }

  /*----------------------------------*/
  /*	Min/Max Stuff		      */
  /*----------------------------------*/

  /* If app specified either min/max style, then we must call our minmax
   * code to get it all set up correctly so that when the show is done,
   * the window is displayed right.  The TRUE param to minmax means keephidden.
   */
  if (TestWF(hwnd, WFMINIMIZED))
    {
      ClrWF(hwnd, WFMINIMIZED);
      MinMaximize(hwnd, SW_SHOWMINNOACTIVE, TRUE);
    }
  else if (TestWF(hwnd, WFMAXIMIZED))
    {
      ClrWF(hwnd, WFMAXIMIZED);
      MinMaximize(hwnd, SW_SHOWMAXIMIZED, TRUE);
    }


  /*----------------------------------*/
  /* Send notification if child       */
  /*----------------------------------*/

  if (fChild && !TestWF(hwnd, WEFNOPARENTNOTIFY)) {
    SendMessage(hwnd->hwndParent, WM_PARENTNOTIFY, (WPARAM)WM_CREATE,
		MAKELPARAM(hwnd, hwnd->hMenu));

    if (!IsWindow(hwnd))
        return (NULL);
  }

  // Show the window, but only if passed-in WS_VISIBLE style bit is set.
  // This may have been changed by WM_CREATE or WM_NCCREATE message handling.
  //
  if (style & WS_VISIBLE)
      ShowWindow(hwnd, sw);

  /*----------------------------------------*/
  /* Tell the world this window was created */
  /*----------------------------------------*/
  if (!fChild && !hwnd->hwndOwner)
    {
      CallHook(HSHELL_WINDOWCREATED, (WPARAM)hwnd, (LPARAM)0, WH_SHELL);
    }

  return(hwnd);
}
