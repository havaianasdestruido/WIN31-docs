/****************************************************************************/
/*									    */
/*  MNACCEL.C -								    */
/*									    */
/*	Keyboard Accelerator Routines					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "menu.h"
#include "winmgr.h"

/***********************************************************************
**                                                                    
** ItemContainingSubMenu(mainMenu, subMenu)
**
** If an item under mainMenu has a drop down menu that is either subMenu
** or a menu that contains subMenu, the index to the mainMenu item is
** returned.  Otherwise (if subMenu is NOT contained within mainMenu),
** -1 is returned.
**
***********************************************************************/
int ItemContainingSubMenu(PMENU mainMenu, PMENU subMenu)
{
   int i;
   PITEM pItem;
   PMENU cmdMenu;

   if ((i = BASEDMENU(mainMenu)->cItems - 1) == -1)
       return(-1);
   pItem    = &BASEDMENU(mainMenu)->rgItems[i];
   cmdMenu  = (PMENU) BASEDITEM(pItem)->cmdMenu;

   /*
   ** Scan through mainMenu's items (bottom up) until an item is found
   ** that either has subMenu or an ancestor of subMenu as it's drop
   ** down menu
   */
   while ((i >= 0) && (cmdMenu != subMenu) && (!TestMF(BASEDITEM(pItem), MF_POPUP) || (ItemContainingSubMenu(cmdMenu, subMenu) == -1)))
   {
      i--;
      cmdMenu = (PMENU) BASEDITEM(--pItem)->cmdMenu;
   }
   return(i);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  UT_FindTopLevelMenuIndex() -					    */
/*									    */
/*--------------------------------------------------------------------------*/

int UT_FindTopLevelMenuIndex(HMENU hMenu, WORD cmd)
{
   PMENU pMenu = (PMENU)hMenu;
   PMENU pMenuItemIsOn;

   /* Get a pointer to the item we are searching for. */
   if (!LookupMenuItem(pMenu, cmd, MF_BYCOMMAND, &pMenuItemIsOn))
      return(-1);

   // We want to search for the item that contains pMenuItemIsOn,
   // unless this is a top-level item without a dropdown, in which
   // case we want to search for cmd.
   //
   if (pMenuItemIsOn != pMenu)
       cmd = (WORD)pMenuItemIsOn;

   return(ItemContainingSubMenu(pMenu, (PMENU) cmd));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  HiliteMenuItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL API IHiliteMenuItem(HWND hwnd, HMENU hMenu, WORD cmd, WORD flags)

{
  if (!CheckHwnd(hwnd))
      return(FALSE);

  if (!hMenu)
      return(FALSE);

  if (!(flags & MF_BYPOSITION))
      cmd = UT_FindTopLevelMenuIndex(hMenu, cmd);

  RecomputeMenuBarIfNeeded(hwnd, hMenu);

  MenuInvert(hwnd, hMenu, cmd, hwnd, (flags & MF_HILITE));

  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TA_AccelerateMenu() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int TA_AccelerateMenu(HWND hwnd, register HMENU hMenu,
                                  WORD cmd, WORD flags)

{
  int		 i;
  PMENU 	 pMenu = (PMENU)hMenu;
  register PITEM pItem;
  BOOL		 fDisabledTop;
  BOOL		 fDisabled;
  WORD		 rgfItem;
  PMENU          pMenuItemIsOn;

  rgfItem = NULL;
  if (hMenu != NULL)
    {
      if ((i = UT_FindTopLevelMenuIndex(hMenu, cmd)) != -1)
	{
	  /* 2 means we found an item */
	  rgfItem = 2;

	  SendMessage(hwnd, WM_INITMENU, (WPARAM)(WORD)hMenu, 0L);
          if (!IsMenu(hMenu)) {
              DebugErr(DBF_ERROR, "Menu destroyed unexpectedly by WM_INITMENU");
              return (0);
          }

	  pItem = &BASEDMENU(pMenu)->rgItems[i];
	  if (TestMF(BASEDITEM(pItem), MF_POPUP))
	    {
	      SendMessage(hwnd, WM_INITMENUPOPUP, 
			  (WPARAM)(WORD)BASEDITEM(pItem)->cmdMenu, (LPARAM)(DWORD)i);
              if (!IsMenu(hMenu)) {
                  DebugErr(DBF_ERROR, "Menu destroyed unexpectedly by WM_INITMENUPOPUP");
                  return (0);
              }

	      fDisabledTop = TestMF(BASEDITEM(pItem), MRGFDISABLED);
	    }
	  else
	      fDisabledTop = FALSE;

	  pItem = LookupMenuItem(pMenu, cmd, MF_BYCOMMAND,
				 &pMenuItemIsOn);
	  fDisabled = TestMF(BASEDITEM(pItem), MRGFDISABLED);

	  /* This 1 bit means it's disabled or it's 'parent' is disabled.  
	   */
	  if (fDisabled || fDisabledTop)
	      rgfItem |= 1;
	}
    }

  return(rgfItem);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  TranslateAccelerator() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int API ITranslateAccelerator(hwnd, hAccel, lpMsg)

register HWND hwnd;
HACCEL	      hAccel;
LPMSG	      lpMsg;

{
  int		 cmd;
  BOOL		 fVirt;
  register HMENU hMenu;
  BOOL		 fFound;
  LPACCEL	 lpAccel;
  WORD		 flags;
  WORD		 message;
  WORD		 rgfItem;
  BOOL		 fDisabled;
  BOOL		 fSystemMenu;


  fFound = FALSE;
  if (CheckHwnd(hwnd))
    {
      message = SystoChar(lpMsg->message, lpMsg->lParam);

      switch (message)
	{
	  case WM_KEYDOWN:
	  case WM_SYSKEYDOWN:
	      fVirt = TRUE;
	      break;

	  case WM_CHAR:
	  case WM_SYSCHAR:
	      fVirt = FALSE;
	      break;

	  default:
	      return(FALSE);
	}

      if ((lpAccel = (LPACCEL)LockResource(hAccel)) == NULL)
	  return(FALSE);

      do
	{
	  flags = lpAccel->fVirt;
	  if (lpAccel->key != (WORD)lpMsg->wParam ||
				   ((fVirt != 0) != ((flags & FVIRTKEY) != 0)))
	      goto Next;

	  if (fVirt)
	    {
	      if ((GetKeyState(VK_SHIFT) < 0) != ((flags & FSHIFT) != 0))
		  goto Next;
	      if ((GetKeyState(VK_CONTROL) < 0) != ((flags & FCONTROL) != 0))
		  goto Next;
	    }

	  if ((GetKeyState(VK_MENU) < 0) != ((flags & FALT) != 0))
	      goto Next;

	  fFound = TRUE;
	  fSystemMenu = (BOOL)rgfItem = 0;

	  cmd = lpAccel->cmd;
	  if (cmd != NULL)
	    {
	      /* The order of these next two if's is important for default
	       * situations.  Also, just check accelerators in the system menu
	       * of child windows passed to TranslateAccelerator.
	       */
	      if (TestWF(hwnd, WFCHILD) ||
                  !(rgfItem = 
		  TA_AccelerateMenu(hwnd, (hMenu = (HMENU) hwnd->hMenu), cmd, flags)))
		{
		  if (!(hMenu = (HMENU) hwnd->hSysMenu) && TestWF(hwnd, WFSYSMENU))
		    {
		      hMenu = hSysMenu;

		      /* Must reset the system menu for this window. */
		      SetSysMenu(hwnd);
		    }

		  if (rgfItem = TA_AccelerateMenu(hwnd, hMenu, cmd, flags))
		      fSystemMenu = TRUE;
		}
	    }

	  fDisabled = TestWF(hwnd, WFDISABLED);


#if 0
	  if (fHilite = ((cmd != NULL) && 
			 !fDisabled && !fSystemMenu && 
			 !(flags & FNOINVERT) && 
			 rgfItem && 
			 hwndCapture == NULL))
	    {
              if (!IsMenu(hMenu))
                  return (0);
	      HiliteMenuItem(hwnd, hMenu, cmd, MF_HILITE);
	      HiliteMenuItem(hwnd, hMenu, cmd, 0);
	    }
#endif
         /*
         ** Send only if:
         **    1. The Item is not disabled, AND
	      **		2. The Window's not being captured AND
	      **		3. The Window's not Iconic, OR
	      **		4. The Window's Iconic but the Item is in the 
	      **		   System Menu.
	      */
     
	      if (  !(rgfItem & 1)                                        && 
		    !(rgfItem && TestWF(hwnd, WFICONIC) && !fSystemMenu))
	      {
		 if (!(rgfItem != 0 && (hwndCapture != NULL || fDisabled)))
		      {
               /* Unlock accel table before doing the sendmessage in case
		         ** the app quits or does something with the table.
		         */
               GlobalUnlock(hAccel);

		         SendMessage(hwnd,
			                  (fSystemMenu ? WM_SYSCOMMAND : WM_COMMAND),
					  (WPARAM)cmd, MAKELPARAM(0, 1));

               /* Get outta here without unlocking the accel table again.
		         */
               goto Exit;
		      }
	      }

Next:
	  lpAccel++;

	} while (!(flags & FLASTKEY) && !fFound);

      GlobalUnlock(hAccel);
    }

Exit:
  return(fFound);
}
