/****************************************************************************/
/*                                                                          */
/*  MNKEY.C -                                                               */
/*                                                                          */
/*      Menu Keyboard Handling Routines                                     */
/*                                                                          */
/****************************************************************************/

#include "user.h"
#include "menu.h"
#include "dlgmgr.h"

/* MenuSwitch commands */
#define CMDSWITCH   1
#define CMDQUERY    2

/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  FindNextValidMenuItem() -                                               */
/*                                                                          */
/*--------------------------------------------------------------------------*/

int FAR FindNextValidMenuItem(pMenu, i, dir, fHelp)

register PMENU pMenu;
register int   i;       /* item to start search after (-1 for beginning) */
int            dir;     /* direction to search */
BOOL           fHelp;   /* TRUE = Skip help items */
{
   int   iStart;        /* item to start search after -- stop when we reach it again */
   BOOL  cont = TRUE;   /* set to FALSE when we find a valid item */
   PITEM pItem;
   LPSTR lpstr;
   int   cItems = BASEDMENU(pMenu)->cItems;

   if (i < 0)
      iStart = (dir > 0) ? (cItems - 1) : 0;
   else
      iStart = i;

   if (!cItems)
      return(-1);

   /*
   ** Loop through menu items until (1) we find a valid item
   ** or (2) we make it back to the start item (iStart)
   */
   do
   {
      i += dir;

      /* keep 'i' in the range: 0 <= i < cItems */
      if (i >= cItems)  i = 0;
      if (i <  0     )  i = cItems - 1;

      pItem = &BASEDMENU(pMenu)->rgItems[i];

      cont = (BASEDITEM(pItem)->hItem == NULL);

      if (!cont && fHelp)
      {
	      if (!(BASEDITEM(pItem)->fFlags & (MF_BITMAP | MF_OWNERDRAW | MF_SEPARATOR))
               && BASEDITEM(pItem)->cch)
         {
            /*
            ** This may potentially be a help item;
            ** look for the help prefix or flag
            */
            lpstr = (LPSTR)MAKELONG(BASEDITEM(pItem)->hItem, menuStringBase);

            if ((*lpstr == CH_HELPPREFIX) && BASEDITEM(pItem)->fFlags & MF_HELP)
               cont = TRUE;
         }
      }

   }
   while (cont && (i != iStart));

   /*
   ** If the continue flag is set, we must have stopped because we looped
   ** back to the start item and this item was not valid -- return '-1'
   ** in this case; otherwise we found a valid item, so return it
   */
   return((cont) ? -1 : i);

#if 0
BASEDITEM(pItem)->hItem == NULL ||
              (fHelp && 
	       !(BASEDITEM(pItem)->fFlags & (MF_BITMAP | MF_OWNERDRAW |
                                            MF_SEPARATOR)) &&
	       BASEDITEM(pItem)->cch &&
               (*(TextPointer(pMenu->rgItems[i].hItem)) == 
                             CH_HELPPREFIX) &&
		(BASEDITEM(pItem)->fFlags & MF_HELP)));
#endif
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  MKF_FindMenuItemInColumn() -                                            */
/*                                                                          */
/*--------------------------------------------------------------------------*/

/* Finds closest item in the pull-down menu's next "column". */

int FAR MKF_FindMenuItemInColumn(pMenu, idxB, dir, fRoot)
PMENU pMenu;   /* menu to move selection in */
int   idxB;    /* current selection */
int   dir;     /* direction (1 = RIGHT; -1 = LEFT) to search in */
BOOL  fRoot;   /* TRUE = this is the Menu Bar menu we're dealing with */
{
   int            dxMin;
   int            dyMin;
   int            dxMax;
   register int   dyMax;
   int            xB;
   int            yB;
   int            idxE;
   int            idxR;
   int            cItems;
   register PITEM pItem;

   cItems = BASEDMENU(pMenu)->cItems;
   idxR = -1;
   idxE = (dir < 0) ? (BASEDMENU(pMenu)->cItems - 1) : 
                      FindNextValidMenuItem(pMenu, -1, 1, FALSE);
                     
   dxMin = dyMin = 20000;

   pItem = &BASEDMENU(pMenu)->rgItems[idxB];
   xB = BASEDITEM(pItem)->xItem;
   yB = BASEDITEM(pItem)->yItem;

   while ((cItems--) && 
         (idxB = FindNextValidMenuItem(pMenu, idxB, dir, TRUE)) != idxE)
   {
      pItem = &BASEDMENU(pMenu)->rgItems[idxB];
      dxMax = xB - BASEDITEM(pItem)->xItem;
      dyMax = yB - BASEDITEM(pItem)->yItem;

      if (dxMax < 0) dxMax = (-dxMax);
      if (dyMax < 0) dyMax = (-dyMax);

      /*
      ** See if this item is nearer than the last item found
      ** --------------------------------------------------------
      ** (fRoot || dxMax) -- this condition means that if it's
      ** not the actual menu bar menu that we're dealing with,
      ** then the item below/above (same X value as) the selected
      ** item is not a valid one to move to
      */
      if ((dyMax < dyMin) && (fRoot || dxMax) && (dxMax <= dxMin))
      {
         dxMin = dxMax;
         dyMin = dyMax;
         idxR = idxB;
      }
   }

   return(idxR);
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  MKF_FindMenuChar() -                                                    */
/*                                                                          */
/*--------------------------------------------------------------------------*/

/* Translates Virtual cursor key movements into pseudo-ascii values.  Maps a
 * character to an item number.  
 */

int FAR MKF_FindMenuChar(pMenu, ch, idxC, lpr)

PMENU pMenu;
WORD  ch;        /* Character to match 
		  */
int   idxC;      /* Start matching from this item 
		  */
LPINT lpr;       /* Put match type here */

{
  register int idxB;
  register int idxF;
  int          rT;
  LPSTR        lpstr;
  PITEM        pItem;

  if (!ch)
      return(0);

  /* First time thru go for the very first menu.  
   */
  idxF = -1;
  rT = 0;
  idxB = idxC;

  if (idxB < 0)
      idxB = BASEDMENU(pMenu)->cItems - 1;

  do
    {
      idxC = FindNextValidMenuItem(pMenu, idxC, 1, FALSE);

      /* Break out if no valid menu items were found */
      if (idxC == -1) break;

      pItem = &BASEDMENU(pMenu)->rgItems[idxC];

      if (!TestMF(BASEDITEM(pItem), MF_BITMAP) && 
          !TestMF(BASEDITEM(pItem),MF_OWNERDRAW) && 
          BASEDITEM(pItem)->hItem)
        {
          if (BASEDITEM(pItem)->cch)
            {
  	      lpstr = (LPSTR)MAKELONG(BASEDITEM(pItem)->hItem, menuStringBase);

              if (*lpstr == CH_HELPPREFIX)
                  /* Skip help prefix if it is there so that we can mnemonic
		   * to the first character of a right justified string. 
		   */
                  lpstr++;

              if (((rT = FindMnemChar((LPSTR)lpstr, (char)ch, TRUE, TRUE)) == 
                   0x0080) && (idxF == -1))
                  idxF = idxC;
            }
        }

    } while (rT != 1 && idxB != idxC);

  *lpr = rT;


  if (rT == 1)
      return(idxC);

  return(idxF);
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  MenuKeyFilter() -                                                       */
/*                                                                          */
/*--------------------------------------------------------------------------*/

void FAR MenuKeyFilter(PPOPUPMENU ppopupMenu, WORD ch)
/* effects: Handles keys the user hits to initially enter menu mode. 
 */
{
  BOOL fLocalInsideMenuLoop = fInsideMenuLoop;

  if (ppopupMenu->fMouseButtonDown)
      /* Ignore keyboard if mouse is down. 
       */
      return;

  if (!fInsideMenuLoop)
    {
      /* Need to send the WM_INITMENU message before we pull down the menu.
       */
      if (!StartMenuState(ppopupMenu, KEYBDHOLD))
          return;
      fInsideMenuLoop = TRUE;
    }

  switch (ch)
    {
      case 0:
        /* If we get a WM_KEYDOWN alt key and then a KEYUP alt key, we need to
	 * activate the first item on the menu. ie. user hits and releases alt
	 * key so just select first item.  USER sends us a SC_KEYMENU with
	 * lParam 0 when the user does this.  
	 */
        MenuSelectItemHandler(ppopupMenu, 0);
        break;

      case MENUCHILDSYSMENU:
        if (!TestwndChild(ppopupMenu->hwndNotify))
            /* Change made to fix MDI problem: child window gets a keymenu,
	     * and pops up sysmenu of frame when maximized.  Need to act like
	     * MENUCHAR if hwndMenu is a top-level.  
	     */
            goto MenuCharHandler;
        /* else fall through. 
	 */

      case MENUSYSMENU:
        if (!TestWF(ppopupMenu->hwndNotify, WFSYSMENU))
          {
            MessageBeep(0);
MenuCancel:
            MenuCancelMenus(ppopupMenu, 0, 0, 0L);
            return;

          }
        /* Popup any hierarchies we have. 
	 */
        MenuCloseHierarchyHandler(ppopupMenu);
        if (!ppopupMenu->fIsSystemMenu && ppopupMenu->alternateHMenu)
            SwitchToAlternateMenu(ppopupMenu);

        if (!ppopupMenu->fIsSystemMenu)
            /* If no system menu, get out. 
	     */
            goto MenuCancel;

        PositionSysMenu(ppopupMenu->hwndPopupMenu, ppopupMenu->hMenu);
        MenuSelectItemHandler(ppopupMenu, 0);
        MenuOpenHierarchyHandler(ppopupMenu);
        ppopupMenu->fFirstClick = 0;
        if (ppopupMenu->fHierarchyDropped)
          {
            /* Hierarchy has already been dropped and the mouse button is up
	     * so select the first item in the hierarchy. This is done for
	     * both menu bar hierarchies and popup hierarchies.  
	     */
            SendMessage(ppopupMenu->hwndNextPopup, MN_SELECTITEM, 0, 0L);
          }
        break;


      default:
        /* Handle ALT-Character sequences for items on top level menu bar.
	 * Note that fInsideMenuLoop may be set to false on return from this
	 * function if the app decides to return 1 to the WM_MENUCHAR message.
	 * We detect this and not enter MenuLoop if fInsideMenuLoop is reset
	 * to false.  
	 */
MenuCharHandler:
        MenuCharHandler(ppopupMenu, ch);
        if (ppopupMenu->posSelectedItem == -1)
          {
            /* No selection found.
	     */
            MenuCancelMenus(ppopupMenu, 0, FALSE, 0L);
            return;
          }
        break;
     }

  if (!fLocalInsideMenuLoop && fInsideMenuLoop)
      MenuLoop(ppopupMenu, 0x7FFFFFFFL);
}
