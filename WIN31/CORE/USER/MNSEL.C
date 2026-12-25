/****************************************************************************/
/*									    */
/*  MNSEL.C -								    */
/*									    */
/*	Menu Selection Routines 					    */
/*									    */
/****************************************************************************/

#include "user.h"
#include "menu.h"


/*--------------------------------------------------------------------------*/
/*									    */
/*  SendMenuSelect() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void SendMenuSelect(HWND hwndNotify, HMENU hMenu, int idx)
{
  int   cmd;
  int   flags;
  PMENU pMenu;
  PITEM pItem;
  MSG   msg;

  if (idx >= 0)
    {
      pMenu = LockMenu(hMenu);
      
      pItem = &BASEDMENU(pMenu)->rgItems[idx];

      cmd = (int)BASEDITEM(pItem)->cmdMenu;
      flags = BASEDITEM(pItem)->fFlags;

      flags &= (~(MF_SYSMENU | MF_MOUSESELECT));

      if (mnFocus == MOUSEHOLD)
          flags |= MF_MOUSESELECT;

      if (fSysMenu)
          flags |= MF_SYSMENU;

      UnlockMenu(hMenu);
    }
  else
    {
      if ((WORD)hMenu == 0xffff)
          /* Hack so we can send MenuSelect messages with loword(lparam) = -1
           * when the menu pops back up for the CBT people. 
           */
          flags = -1;
      else
          flags = 0;

      cmd   = 0;
      hMenu = 0;
    }

  /* Call msgfilter so help libraries can hook WM_MENUSELECT messages. */
  msg.hwnd    = hwndNotify;
  msg.message = WM_MENUSELECT;
  msg.wParam  = (WPARAM)cmd;
  msg.lParam  = MAKELPARAM(flags, hMenu);
  if (!CallMsgFilter((LPMSG)&msg, MSGF_MENU))
      SendMessage(msg.hwnd, WM_MENUSELECT, msg.wParam, msg.lParam);
}
