/****************************************************************************/
/*									    */
/*  MDIMENU.C - 							    */
/*									    */
/*	MDI "Window" Menu Support					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "mdiwin.h"
#include "winmgr.h"
#include "menu.h"

/*--------------------------------------------------------------------------*/
/*									    */
/*  FindHwndChild() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND FAR PASCAL FindHwndChild(HWND hwndMDI, WORD wChildID)

{
  register HWND hwndT;

  for (hwndT = hwndMDI->hwndChild;
       hwndT && (hwndT->hwndOwner || (WORD)hwndT->hMenu != wChildID);
       hwndT = hwndT->hwndNext)
      /*** DO NOTHING ***/
      ;

  return(hwndT);
}


#ifndef KOREA

/*--------------------------------------------------------------------------*/
/*									    */
/*  MakeMenuItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD FAR PASCAL MakeMenuItem(LPSTR lpOut, register HWND hwnd)

{
  WORD rgParm[3];
  WORD cch = 0;
  char string[160];
  LPSTR lpstr;
  int   i=0;


  *lpOut = 0;

  rgParm[0] = (WORD)hwnd->hMenu - (WORD)FIRST(hwnd->hwndParent) + 1;

  if (hwnd->hName)
    {
      lpstr = TextPointer(hwnd->hName);

      /* Search for an & in the title string and duplicate it so that we don't
       * get bogus accelerators.
       */
      while (*lpstr && i < (sizeof(string)-1))
        {
           string[i] = *lpstr;
           i++;
           if (*lpstr == '&')
             {
               string[i]='&';
               i++;
             }
           lpstr++;
        }

      string[i]=0;
      *(LPSTR FAR *)(rgParm+1) = (LPSTR)string;
      cch = wvsprintf(lpOut, (LPSTR)"&%d %s", (LPSTR)rgParm);
    }
  else
      /* Handle the case of MDI children without any window title text. 
       /*/
      cch = wvsprintf(lpOut, (LPSTR)"&%d ", (LPSTR)rgParm);

    
  return (cch);
}

#else //KOREA version

/* Korea displays both English and DBCS mnemonics.
 * \036 is the English prefix, \037 is the DBCS prefix.
 */
WORD FAR PASCAL MakeMenuItem(LPSTR lpOut, register HWND hwnd)
{
  WORD rgParm[5];
  WORD cch = 0;

  *lpOut = 0;

  if (hwnd->hName)
    {
      *(LPSTR FAR *)rgParm = TextPointer(hwnd->hName);

      rgParm[2] = hwnd->hMenu - FIRST(hwnd->hwndParent) + 1;

      rgParm[3] = 0xa3;  // number JUNJA leading byte
      rgParm[4] = 0xb0 + hwnd->hMenu - FIRST(hwnd->hwndParent) + 1; // number JUNJA trail byte

      cch = wvsprintf(lpOut, (LPSTR)"%s(\036%d\037%c%c)", (LPSTR)rgParm);
    }
  else
    {
      /* Handle the case of MDI children without any window title text. 
       /*/
      rgParm[0] = (WORD)hwnd->hMenu - (WORD)FIRST(hwnd->hwndParent) + 1;
      cch = wvsprintf(lpOut, (LPSTR)"&%d ", (LPSTR)rgParm);
    }

  return cch;
}
#endif //KOREA


/*--------------------------------------------------------------------------*/
/*									    */
/*  ModifyMenuItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL ModifyMenuItem(register HWND hwnd)

{
  char	    sz[200];
  int	    flag = MF_STRING | MF_BYCOMMAND;

  if ((WORD)hwnd->hMenu > FIRST(hwnd->hwndParent) + 8)
      return;

  /* Parent is MDI Client. */
  MakeMenuItem((LPSTR)sz, hwnd);

  /* Changing the active child?  Check it. */
  if (hwnd == ACTIVE(hwnd->hwndParent))
      flag |= MF_CHECKED;

  ModifyMenu(hwnd->hwndParent->hwndParent->hMenu,
	     (WORD)hwnd->hMenu,
	     flag,
	     (WORD)hwnd->hMenu,
	     (LPSTR)sz);
}

/*
** -------------------------------------------------------------------------
**
** AddSysMenu
**
** Attempts to add the maxed MDI child's system menu and the restore icon
** to the MDI frame's menu bar.  Returns TRUE if both were successfully
** added; returns FALSE and adds NEITHER if either item couldn't be added.
**
** -------------------------------------------------------------------------
*/
BOOL FAR PASCAL AddSysMenu(register HWND hwndFrame, 
                           HWND hwndMDI, HWND hwndChild)
{
    if (!hwndFrame->hMenu || !hwndChild->hSysMenu)
        return(FALSE);

    /* Use special internal menu bitmap values for this so that we don't have to
    ** have multiple copies of the same bitmap all over the place. 
    */
    if (!InsertMenu((HMENU) hwndFrame->hMenu, 0,
                    MF_BYPOSITION | MF_POPUP | MF_BITMAP,
                    (WORD) GetSubMenu((HMENU) hwndChild->hSysMenu, 0),
                    (LPSTR)(DWORD) MENUHBM_CHILDCLOSE))
        return(FALSE);

    if (!AppendMenu((HMENU) hwndFrame->hMenu, MF_BITMAP | MF_HELP,
                    SC_RESTORE, (LPSTR)(DWORD) MENUHBM_RESTORE))
    {
        RemoveMenu((HMENU) hwndFrame->hMenu, 0, MF_BYPOSITION);
        return(FALSE);
    }

    /* Set the menu items to proper state since we just maximized it. Note
    ** setsysmenu doesn't work if we've cleared the sysmenu bit so do it now...
    */
    SetSysMenu(hwndChild);

    /* This is so that if the user brings up the child sysmenu, it's sure
    ** to be that in the frame menu bar...
    */
    ClrWF(hwndChild,WFSYSMENU);

    // Make sure that the child's frame is redrawn to reflect the removed
    // system menu.
    RedrawFrame(hwndChild);

    return(TRUE);
}

/*
** -------------------------------------------------------------------------
**
** RemoveSysMenu
**
** Attempts to remove the maxed MDI child's system menu and the restore icon
** from the MDI frame's menu bar.  Returns TRUE if successful; returns false
** if the menu bar doesn't contain the system menu and restore icon.
**
** -------------------------------------------------------------------------
*/
BOOL FAR PASCAL RemoveSysMenu(register HWND hwndFrame, register HWND hwndMDI, 
                              HWND hwndChild, BOOL fRedraw)
{
    int iLastItem = GetMenuItemCount((HMENU) hwndFrame->hMenu) - 1;

    if (GetMenuItemID((HMENU) hwndFrame->hMenu, iLastItem) != SC_RESTORE)
        return(FALSE);
 
    /* Enable the sysmenu in the child window. */
    SetWF(hwndChild, WFSYSMENU);

    /* Take the child sysmenu popup out of the frame menu. */
    RemoveMenu((HMENU) hwndFrame->hMenu, 0, MF_BYPOSITION);

    /* Delete the restore button from the menu bar. */
    DeleteMenu((HMENU) hwndFrame->hMenu, iLastItem - 1, MF_BYPOSITION);

    // Now make sure that the child's frame is redrawn to reflect the added
    // system menu.
    RedrawFrame(hwndChild);

    return(TRUE);
}

/*
** -------------------------------------------------------------------------
**
** AppendToWindowsMenu
**
** Add the title of the MDI child window 'hwndChild' to the bottom of the
** "Window" menu (or add the "More Windows ..." item) if there's room.
**
**   MDI Child #                    Add
**  -------------          --------------------
**   < MAXITEMS             Child # and Title
**   = MAXITEMS             "More Windows ..."
**   > MAXITEMS             nothing
**
** -------------------------------------------------------------------------
*/
BOOL FAR PASCAL AppendToWindowsMenu(HWND hwndMDI, HWND hwndChild)
{
   char  szMenuItem[165];
   int   item;
   
   item = ((int) hwndChild->hMenu) - FIRST(hwndMDI);

   if (WINDOW(hwndMDI) && (item < MAXITEMS))
   {
      if (!item)
      {
         /* Add separator before first item */
          if (!AppendMenu(WINDOW(hwndMDI), 0, 0, NULL)) 
            return(FALSE);
      }

      if (item == (MAXITEMS - 1))
	      LoadString(hInstanceWin, STR_MOREWINDOWS, szMenuItem, sizeof(szMenuItem));
      else
	      MakeMenuItem((LPSTR)szMenuItem, hwndChild);

      if (!AppendMenu(WINDOW(hwndMDI), MF_STRING, (WORD)hwndChild->hMenu, (LPSTR)szMenuItem))
         return(FALSE);
   }
   return(TRUE);
}

/*
** -------------------------------------------------------------------------
**
** SwitchWindowsMenus
**
** Switch the "Window" menu in the frame menu bar 'hMenu' from
** 'hOldWindow' to 'hNewWindow'
**
** -------------------------------------------------------------------------
*/
BOOL SwitchWindowsMenus(HMENU hMenu, HMENU hOldWindow, HMENU hNewWindow)
{
   int   i;
   HMENU subMenu;
   char  szMenuName[128];

   if (hOldWindow == hNewWindow)
      return(TRUE);

   // Determine position of old "Window" menu    ***>> HARD LOOP <<*** 
   for (i = 0; (subMenu = GetSubMenu(hMenu, i)) && (subMenu != hOldWindow); i++);
   if (!subMenu)
      return(FALSE);

   // Extract the name of the old menu to use it for the new menu
   GetMenuString(hMenu, i, szMenuName, sizeof(szMenuName), MF_BYPOSITION);

   // Out with the old, in with the new
   if (!RemoveMenu(hMenu, i, MF_BYPOSITION))
      return(FALSE);
   return(InsertMenu(hMenu, i, MF_ENABLED | MF_STRING | MF_BYPOSITION | MF_POPUP, (WORD)hNewWindow, szMenuName));
}

/*
** -------------------------------------------------------------------------
**
** ShiftMenuIDs
**
** Shift the id's of the MDI child windows of the MDI client window 'hWnd'
** down by 1 (id--) starting with the child window 'hwndVictim' -- moving
** 'hwndVictim' to the end of the list
**
** -------------------------------------------------------------------------
*/
void FAR PASCAL ShiftMenuIDs(register HWND hWnd, register HWND hwndVictim)
{
   HWND	hwndChild;

   hwndChild = hwndVictim->hwndParent->hwndChild;

   while (hwndChild)
   {
      if (!hwndChild->hwndOwner && (hwndChild->hMenu > hwndVictim->hMenu))
         --((WORD)(hwndChild->hMenu));

      hwndChild = hwndChild->hwndNext;
   }
   hwndVictim->hMenu = (HMENU)(FIRST(hWnd) + CKIDS(hWnd) - 1);
}

/*
** -------------------------------------------------------------------------
**
** MDISetMenu
**
** Alter the system menu and/or "Window" menu of the MDI client window
** 'hwndMDI' based on 'hNewSys' and 'hNewWindow' (IGNORE CHANGE IF fRefresh
** IS TRUE -- instead just refresh the window menu).  Returns handles to
** the original system and "Window" menus.
**
**   HIWORD(return) = original "Window" menu
**   LOWORD(return) = original system menu
**
** -------------------------------------------------------------------------
*/

LONG FAR PASCAL MDISetMenu(register HWND hwndMDI, BOOL fRefresh,
                              HMENU hNewSys, HMENU hNewWindow)
{
   int	         i;
   register WORD iFirst;
   HWND           hwndChild;
   int            item;
   HMENU          hOldSys     = (HMENU) hwndMDI->hwndParent->hMenu;
   HMENU          hOldWindow  = WINDOW(hwndMDI);

   if (fRefresh)
   {
      hNewSys = hOldSys;
      hNewWindow = hOldWindow;
   }

   // Change the Frame Menu.
   if (hNewSys && (hNewSys != hOldSys))
   {
      if (MAXED(hwndMDI))
	      RemoveSysMenu(hwndMDI->hwndParent, hwndMDI, MAXED(hwndMDI), FALSE);

      hwndMDI->hwndParent->hMenu = (HANDLE) hNewSys;

      if (MAXED(hwndMDI))
	      AddSysMenu(hwndMDI->hwndParent, hwndMDI, MAXED(hwndMDI));
   }
   else
      hNewSys = hOldSys;

   // Now update the "Window" menu.
   if (fRefresh || (hOldWindow != hNewWindow))
   {
      iFirst = FIRST(hwndMDI);

      // Remove the list of child windows from the old window
      if (hOldWindow)
      {
         int cItems = GetMenuItemCount(hOldWindow);

         for (i = cItems - 1; i >= 0; i--)
         {
            if (GetMenuState(hOldWindow, i, MF_BYPOSITION) & MF_SEPARATOR)
               break;
         }
         if ((i >= 0) && (GetMenuItemID(hOldWindow, i + 1) == iFirst))
         {
            int idTrim = i;

            for (i = idTrim; i < cItems; i++)
               DeleteMenu(hOldWindow, idTrim, MF_BYPOSITION);
         }
      }

      if (WINDOW(hwndMDI) = hNewWindow)
      {
         // Add the list of child windows to the new window
         for (i = 0, item = 0; (i < CKIDS(hwndMDI)) && (item < MAXITEMS); i++)
         {
            hwndChild = FindHwndChild(hwndMDI, iFirst + item);
            if ((!TestWF(hwndChild, WFVISIBLE) && (LOWORD(hwndMDI->style) & 0x0001)) || TestWF(hwndChild, WFDISABLED))
               ShiftMenuIDs(hwndMDI, hwndChild);
            else
            {
               AppendToWindowsMenu(hwndMDI, hwndChild);
               item++;
            }
         }

         // Add checkmark by the active child's menu item
         if (ACTIVE(hwndMDI))
            CheckMenuItem(hNewWindow, (WORD)ACTIVE(hwndMDI)->hMenu, MF_BYCOMMAND | MF_CHECKED);
      }

      // Out with the old, in with the new
      SwitchWindowsMenus(hNewSys, hOldWindow, hNewWindow);
   }
   return(MAKELONG((WORD) hOldSys, (WORD) hOldWindow));
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  InitActivateDlg() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL InitActivateDlg(HWND hWnd, register HWND hwndMDI)
{
  register int i;
  HWND		  hwndT;
  char		  szTitle[CCHTITLEMAX];

  /* Insert the list of titles.
   * Note the i-th item in the listbox has ID i+FIRST(hWnd), so that
   * the listbox is in creation order (like the menu).	This is also
   * helpful when we go to select one...
   */
  for (i=0; i < CKIDS(hwndMDI); i++)
    {
      hwndT = FindHwndChild(hwndMDI,i+FIRST(hwndMDI));

      if (hwndT && TestWF(hwndT, WFVISIBLE) && !TestWF(hwndT, WFDISABLED))
	{
	  GetWindowText(hwndT,szTitle, sizeof(szTitle));
	  SendDlgItemMessage(hWnd, 100,
			     LB_ADDSTRING,
			     0,
			     (LPARAM)(LPSTR)szTitle);
	}
    }

  /* Select the window after the last window in the Window menu. */
  SendDlgItemMessage(hWnd, 100, LB_SETTOPINDEX, (WPARAM)(MAXITEMS - 1), 0L);
  SendDlgItemMessage(hWnd, 100, LB_SETCURSEL,   (WPARAM)(MAXITEMS - 1), 0L);

  /* Set the focus to the listbox.
   */
  SetFocus(GetDlgItem(hWnd, 100));

  return(FALSE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MDIActivateDlgProc() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL CALLBACK MDIActivateDlgProc(register HWND hWnd, WORD wMsg,
				  WPARAM wParam, LPARAM lParam)
{
  register int	i;

  switch (wMsg)
    {
      case WM_INITDIALOG:
	  /* NOTE: Code above uses DialogBoxParam, passing hwndMDI in the low
	   * word of the parameter... 
	   */
	  return(InitActivateDlg(hWnd,(HWND)LOWORD(lParam)));
	  break;

      case WM_COMMAND:
	  i = -2;

	  switch ((WORD)wParam)
	    {
	      /* Listbox doubleclicks act like OK... */
	      case 100:
		  if (HIWORD(lParam) != LBN_DBLCLK)
		      break;

		  /*** FALL THRU ***/

	      case IDOK:
		  i = (WORD)(DWORD)SendDlgItemMessage(hWnd, 100, LB_GETCURSEL, 0, 0L);
		  /*** FALL THRU ***/

	      case IDCANCEL:
		  EndDialog(hWnd, i);
		  break;

	      default:
		  return(FALSE);
	    }
	  break;

      default:
	  return(FALSE);
      }
  return(TRUE);
}
