/****************************************************************************/
/*									    */
/*  PMWPROCS.C -							    */
/*									    */
/*	Windows Program Starter Window Procedures			    */
/*									    */
/****************************************************************************/

#include "progman.h"
#include "dde.h"

#ifdef DEBUG
#define DBG(x) DebugF x
#else
#define DBG(x)
#endif


//----------------------------------------------------------------------------
void NEAR PASCAL HandleHotKeyJunk(HWND hwnd)
    // Searches the item list to find a hot key setting.
    {
    HWND hwndT;
    PGROUP pGroup;
    PITEM  pItem;
    HANDLE hInst;

    if (!IsWindow(hwnd))	// avoid rips
        return;

    // Check if we're in the the middle of an exec of an item.
    // NB The item being execed might not be the current one.  Items
    // can be started via file.run or using a hot-key.
    if (fInExec && pExecingItem)
      {
//        DBG(("pm.hhkj: In Exec...\n\r"));
	pGroup = pExecingGroup;
	pItem = pExecingItem;
	SendMessage(hwnd,WM_SETHOTKEY,GroupFlag(pGroup, pItem, ID_HOTKEY),0L);
        return;
      }

#ifdef CALLTRACK    
    DBG(("pm.hhkj: Checking for a hot key.\n\r"));
#endif
    // Search though every single item to see if it has a hLastRun handle 
    // that matches the instance handle of the given window.  If a match
    // is found we look up the hotkey for that item and set the windows
    // hotkey to it.
    hInst = GetWindowWord(hwnd,GWW_HINSTANCE);
    for (hwndT=GetWindow(hwndMDIClient, GW_CHILD); hwndT; hwndT=GetWindow(hwndT, GW_HWNDNEXT))
        {
        if (GetWindow(hwndT, GW_OWNER))
    	  continue;

      	pGroup = (PGROUP)GetWindowWord(hwndT, GWW_PGROUP);
        for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
	    {
	    if (pItem->hLastRun == hInst)
                {
                // Found a match.
#ifdef CALLTRACK
                DBG(("pm.hhkj:  Found a match (%x), setting hotkey.\n\r", pItem->hLastRun));
#endif
		SendMessage(hwnd,WM_SETHOTKEY,
                    GroupFlag(pGroup, pItem, ID_HOTKEY),0L);
                return;
                }    
	    }
        }
#ifdef CALLTRACK
    DBG(("pm.hhkj: No match, hotkey not set.\n\r"));
#endif
    }

//----------------------------------------------------------------------------
void NEAR PASCAL RedoAllIconTitles()
    // Stomps on all the title rects.
    {
    HWND hwndGroup;
    PGROUP pGroup;
    PITEM  pItem;
    HDC hdc;
    int cch;
    HFONT hFontT;
    LPRECT lprcTitle;
    LPSTR lpText;
    LPGROUPDEF lpgd;
    LPITEMDEF lpid;
    POINT pt;

    for (hwndGroup=GetWindow(hwndMDIClient, GW_CHILD); hwndGroup; hwndGroup=GetWindow(hwndGroup, GW_HWNDNEXT))
        {
        if (GetWindow(hwndGroup, GW_OWNER))
	    continue;

        pGroup = (PGROUP)GetWindowWord(hwndGroup, GWW_PGROUP);
        
        lpgd = LockGroup(hwndGroup);
        if (!lpgd)
            {
            DBG(("PM.RAIT: Lock Group failed.\n\r"));
            continue;
            }

        for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
            {
	    lprcTitle = &(pItem->rcTitle);
            lpid = ITEM(lpgd, pItem->iItem);
            lpText = PTR(lpid->pName); 
            pt.x = pItem->rcIcon.left;
            pt.y = pItem->rcIcon.top;

            cch = lstrlen(lpText);

	    hdc = GetDC(pGroup->hwnd);
	    hFontT = SelectObject(hdc,hFontTitle);

	    // compute the icon rect using DrawText
            SetRectEmpty(lprcTitle);
	    lprcTitle->right = cxArrange - (2 * cxOffset);
	    DrawText(hdc, lpText, -1,
	        lprcTitle, bIconTitleWrap ?
	        DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX :
	        DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_SINGLELINE);

	    if (hFontT)
	        SelectObject(hdc,hFontT);
	    ReleaseDC(pGroup->hwnd,hdc);
	    lprcTitle->right += cxOffset*2;
	    lprcTitle->bottom+= dyBorder*2;
            OffsetRect
                (
                lprcTitle, 
                (pt.x+(cxIconSpace/2)-((lprcTitle->right
                    -lprcTitle->left)/2)),
                (pt.y+cyIconSpace-dyBorder)
                );
            }
        UnlockGroup(hwndGroup);

        }
    }

//----------------------------------------------------------------------------
HWND NEAR PASCAL GetRealParent(HWND hwnd)
{
	// run up the parent chain until you find a hwnd 
	// that doesn't have WS_CHILD set

	while (GetWindowLong(hwnd, GWL_STYLE) & WS_CHILD)
		hwnd = GetWindowWord(hwnd, GWW_HWNDPARENT);

	return hwnd;
}

//----------------------------------------------------------------------------
BOOL NEAR PASCAL AnyWriteable()
{
    PGROUP pGroup;

    for (pGroup=pFirstGroup; pGroup; pGroup = pGroup->pNext)
	if (!pGroup->fRO)
	    return TRUE;

    return FALSE;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ProgmanWndProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL ProgmanWndProc(register HWND hWnd, WORD wMsg, register HWND wParam, LONG lParam)
{
  VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL);

  switch (wMsg)
    {
      case WM_CREATE:
	{
	  RECT			rc;
	  CLIENTCREATESTRUCT	ccs;

	  hwndProgman = hWnd;

          // Register the otherwindowcreated shell hook. Pass two since we are
          // the real shell.
          RegisterShellHook(hWnd, (bExitWindows ? 2 : TRUE));

	  ccs.hWindowMenu = GetSubMenu(GetMenu(hWnd), IDM_WINDOW);
	  ccs.idFirstChild = IDM_CHILDSTART;

	  GetClientRect(hwndProgman, &rc);

	  // don't show the MDI client until all groups have
	  // been created to avoid ungly painting.

	  hwndMDIClient = CreateWindow("MDIClient", NULL,
				       WS_CLIPCHILDREN | WS_CHILD | WS_VSCROLL | WS_HSCROLL | WS_BORDER,
				       rc.left-1, rc.top-1,
				       rc.right+2, rc.bottom+2,
				       hWnd, 1, hAppInstance,
				       (LPSTR)&ccs);
	  if (!hwndMDIClient)
	      return -1L;
	  break;
	}

      case WM_ENDSESSION:
          if (wParam != 0)
            {
              // Don't close if restricted.
              if (fNoClose)
                  break;

              if (bSaveSettings)
                WriteINIFile();
            }
          break;
              
        
      case WM_CLOSE:
          // Don't close if restricted.
          if (fNoClose)
              break;

#if 1
          if (GetKeyState(VK_SHIFT) < 0)
            {
              WriteINIFile();
              break;
            }
#endif

          if (bSaveSettings)
              WriteINIFile();

          // Check if we've already tried to exit once...
          if (fExiting)
            {
              DBG(("pm.pwp: Bailing out.\n\r"));
	      SetCurrentDirectory(szOriginalDirectory);
              ExitWindows((DWORD)NULL, 0);
            }

          fExiting = TRUE;      // Stop LockGroup from trying to do a RELOAD 
                                // if the a lock fails due to group being 
                                // out of date.                    

	  if (bExitWindows)
	    {
	      wParam = MyDialogBox(EXITDLG, NULL, (FARPROC)ExitDlgProc);
	      SetCurrentDirectory(szOriginalDirectory);
	      if ((wParam == -1) && (GetNumTasks() > 1))
		  /* Not enough memory to close.  Show Hard SysModal MsgBox and don't exit. */
		  MessageBox(hwndProgman, szOOMExitMsg, szOOMExitTitle, MB_ICONHAND | MB_SYSTEMMODAL | MB_OK);
	      else if (wParam)
                {
		  ExitWindows((DWORD)NULL, 0);  // User clicked OK.
                  // Something didn't want to die.
                  // Fall through...
                }
              // User clicked cancel or some app refused the ExitWindows...
              fExiting = FALSE;             
              break;
	    }
          else
            goto CallDFP;

      case WM_DESTROY:
	  if (!WinHelp(hwndProgman, szProgmanHelp, HELP_QUIT, 0L))
            {
              MyMessageBox(hwndProgman, IDS_APPTITLE, IDS_WINHELPERR, NULL, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
            }  

          // Deregister the otherwindowcreated shell hook
          RegisterShellHook(hWnd, FALSE);

          // Deregister from being pen aware.
  	  if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS), szRegisterPenApp))
              (*lpfnRegisterPenApp)(1, FALSE);   // deregister
          
          // Free font.
          DeleteObject(hFontTitle);

          // Free the commdlg junk.
          if (hCommdlg >= 32)
              FreeLibrary(hCommdlg);

	  PostQuitMessage(0);
	  break;

      case WM_DDE_INITIATE:
      case WM_DDE_TERMINATE:
      case WM_DDE_EXECUTE:
      case WM_DDE_ACK:
      case WM_DDE_REQUEST:
      case WM_DDE_DATA:
      case WM_DDE_ADVISE:
      case WM_DDE_UNADVISE:
      case WM_DDE_POKE:
	  DDEMsgProc(hWnd, wMsg, wParam, lParam);
	  break;

      case WM_INITMENU:
	{
	  BOOL	bGroup;
	  WORD	wEnable;
          int i;
          PGROUP pGroup;

	  bGroup = (SelectionType() == TYPE_GROUP);

          // Check if the group is read only.
          if (IsReadOnly(pCurrentGroup->szPath))
             pCurrentGroup->fRO = TRUE;
          else
             pCurrentGroup->fRO = FALSE;

	  /* Disable Delete/Properties if there aren't any groups. */
	  if (!pCurrentGroup)
	      wEnable = MF_BYCOMMAND | MF_DISABLED | MF_GRAYED;
	  else
	      wEnable = MF_BYCOMMAND | MF_ENABLED;
	  EnableMenuItem((HMENU)wParam, IDM_PROPS,  wEnable);

	  if ((pCurrentGroup && pCurrentGroup->fRO)
	      || wEditLevel >= 2
	      || (wEditLevel == 1 && bGroup))
	    {
	      wEnable = MF_BYCOMMAND | MF_GRAYED | MF_DISABLED;
	    }

	  EnableMenuItem((HMENU)wParam, IDM_DELETE, wEnable);

          // Handle ArrangeItems menu...
	  if (pCurrentGroup && pCurrentGroup->fRO && !bGroup)
	      wEnable = MF_BYCOMMAND | MF_GRAYED | MF_DISABLED;
          else 
	      wEnable = MF_BYCOMMAND | MF_ENABLED;
	  EnableMenuItem((HMENU)wParam, IDM_ARRANGEICONS, wEnable);

	  /* Disable Move/Copy if 1.There aren't any groups,
	   *			  2.There aren't any items in the group,
	   *			  3.A group is selected.
	   *			  4.The group is read only.
	   *			  5.Restrictions do not permit it.
           *                      6.There is only one group - just move 
           *                        disabled.
	   */
	  if (!pCurrentGroup ||
	      !pCurrentGroup->pItems ||
	      bGroup ||
	      !AnyWriteable() ||
	      wEditLevel >= 2)
	    {
	      wEnable = MF_BYCOMMAND | MF_DISABLED | MF_GRAYED;
	    }
	  else
	      wEnable = MF_BYCOMMAND | MF_ENABLED;
	  EnableMenuItem((HMENU)wParam, IDM_COPY, wEnable);

	  if (pCurrentGroup && pCurrentGroup->fRO)
	      wEnable = MF_BYCOMMAND | MF_DISABLED | MF_GRAYED;
	  EnableMenuItem((HMENU)wParam, IDM_MOVE, wEnable);

          i = 0;
          for (pGroup=pFirstGroup; pGroup; pGroup = pGroup->pNext)
            {
              if (!pGroup->fRO)
                  i++;
            }
          if (i<2)
            {
	      wEnable = MF_BYCOMMAND | MF_DISABLED | MF_GRAYED;
	      EnableMenuItem((HMENU)wParam, IDM_MOVE, wEnable);
            }
              
	  /* Disable Open if 1.There aren't any groups,
	   *		     2.An empty, non-minimized group is selected.
	   */
	  if ((!pCurrentGroup) ||
	      (!bGroup && (!pCurrentGroup->pItems) && (!IsIconic(pCurrentGroup->hwnd))))
	      wEnable = MF_BYCOMMAND | MF_DISABLED | MF_GRAYED;
	  else
	      wEnable = MF_BYCOMMAND | MF_ENABLED;
	  EnableMenuItem((HMENU)wParam, IDM_OPEN, wEnable);

	  /* grey new if
	   *   can't create items, or
	   *   can't create groups and either the group is read only (can't
	   *	create an item in it) or a group is selected
	   */
	  if (wEditLevel >= 2 ||
	      (wEditLevel >= 1 && (bGroup || pCurrentGroup->fRO)))
	      wEnable = MF_BYCOMMAND | MF_DISABLED | MF_GRAYED;
	  else
	      wEnable = MF_BYCOMMAND | MF_ENABLED;

	  EnableMenuItem((HMENU)wParam, IDM_NEW, wEnable);

	  if (fNoRun)
	    {
	      EnableMenuItem((HMENU)wParam, IDM_RUN,
			    MF_BYCOMMAND | MF_DISABLED | MF_GRAYED);
	    }

	  if (fNoClose)
	    {
	      EnableMenuItem((HMENU)wParam, IDM_EXIT,
			    MF_BYCOMMAND | MF_DISABLED | MF_GRAYED);

	      wParam = GetSystemMenu(hWnd,FALSE);
	      EnableMenuItem((HMENU)wParam, SC_CLOSE,
			    MF_BYCOMMAND | MF_DISABLED | MF_GRAYED);
	    }

	  break;
	}

      case WM_SIZE:
	  if (wParam != SIZEICONIC)
		MoveWindow(hwndMDIClient, -1, -1, LOWORD(lParam) + 2, HIWORD(lParam) + 2, TRUE);
	  break;
      	  
#if 0
      // garbage!
      case WM_SIZE:
	  if (bAutoArrange && !bAutoArranging)
	    {
	      //bAutoArranging = TRUE;
	      PostMessage(hWnd,WM_MDIICONARRANGE,0,0L);
	    }
	  goto CallDFP;

      case WM_MDIICONARRANGE:
	  SendMessage(hwndMDIClient,WM_MDIICONARRANGE,0,0L);
	  //bAutoArranging = FALSE;
	  break;
#endif

      case WM_SYSCOMMAND:
	  if (fNoClose && wParam == SC_CLOSE)
	      break;
	  goto CallDFP;

      case WM_WININICHANGE:
	{
	  PGROUP pGroup;
          BOOL bOldIconTitleWrap;

          bOldIconTitleWrap = bIconTitleWrap;

  	  SystemParametersInfo(SPI_ICONHORIZONTALSPACING, 0, &cxArrange, FALSE);
  	  SystemParametersInfo(SPI_ICONVERTICALSPACING, 0, &cyArrange, FALSE);
	  SystemParametersInfo(SPI_GETICONTITLEWRAP, 0, &bIconTitleWrap, FALSE);

          // Handle title wrapping.
          if (bOldIconTitleWrap != bIconTitleWrap)
              RedoAllIconTitles();

	  for (pGroup = pFirstGroup; pGroup; pGroup = pGroup->pNext)
	    {
	      NukeIconBitmap(pGroup);
              if (bAutoArrange)
                {
                  ArrangeItems(pGroup->hwnd);
                }
	    }

	  InvalidateRect(hWnd, NULL, TRUE);

	  break;
	}

      case WM_MENUSELECT:
         if (HIWORD(lParam)) {
                // Save the menu the user selected 
                wMenuID = wParam;
                dwMenuBits = lParam;
		if (wMenuID >= IDM_CHILDSTART)
			wMenuID = IDM_CHILDSTART;
         }
         break;

      case WM_EXECINSTANCE:
	{
	  LPGROUPDEF lpgd;
	  LPITEMDEF lpid;

	  // another instance of program manager has been started.
	  if (pExecingGroup && pExecingItem && fInExec)
	    {
	      // this is a program manager item... use its properties.

	      wParam = GroupFlag(pExecingGroup,pExecingItem,ID_HOTKEY);
	      SendMessage(hWnd,WM_SETHOTKEY,wParam,0L);

	      lpgd = LockGroup(pExecingGroup->hwnd);
	      if (lpgd)
		{
		  lpid = ITEM(lpgd,pExecingItem->iItem);
		  SetWindowText(hWnd,PTR(lpid->pName));
                  if (GroupFlag(pExecingGroup,pExecingItem,ID_MINIMIZE))
	             ShowWindow(hwndProgman, SW_SHOWMINNOACTIVE);
                  
		  UnlockGroup(pExecingGroup->hwnd);
		}

	      wParam = CopyIcon(hAppInstance, GetItemIcon(pExecingGroup->hwnd, pExecingItem));
	      if (wParam)
		{
		  DestroyIcon(GetClassWord(hWnd,GCW_HICON));
		  SetClassWord(hWnd,GCW_HICON,wParam);
		  if (IsIconic(hWnd))
                    {
                        ShowWindow(hWnd, SW_HIDE);
                        ShowWindow(hWnd, SW_SHOW);
                    }
		}
	    }
          else
            {
              // The user isn't trying to run progman from within progman
              // so just show them that there's a progman already running...
	      if (IsIconic(hWnd))
	         ShowWindow(hWnd,SW_SHOWNORMAL);
	      BringWindowToTop(hWnd);
	      BringWindowToTop(GetLastActivePopup(hWnd));
            }

	  break;
	}

      case WM_UNLOADGROUP:
          UnloadGroupWindow((HWND)wParam);
          break;
               
      case WM_RELOADGROUP:
	{
	  char szGroup[120];
	  WORD idGroup;

	  lstrcpy(szGroup,((PGROUP)wParam)->szPath);
	  idGroup = ((PGROUP)wParam)->wIndex;
	  UnloadGroupWindow(((PGROUP)wParam)->hwnd);
	  fLowMemErrYet = FALSE;
          LoadGroupWindow(szGroup,idGroup);
	  MyMessageBox(hwndProgman, IDS_GROUPFILEERR, IDS_GRPHASCHANGED,
		       ((PGROUP)wParam)->szPath, MB_OK | MB_ICONEXCLAMATION);
	  break;
	}

      case WM_COMMAND:
	  if (ProgmanCommandProc(hWnd, wParam, lParam))
	      break;

	  goto CallDFP;

      default:
          if (wMsg == wActivateShellWindowMessage) {
	      if (IsIconic(hwndProgman))
	          ShowWindow(hwndProgman, SW_RESTORE);
	      else
                  BringWindowToTop(hwndProgman);
          } else if (wMsg == wOtherWindowCreatedMessage) {

#ifdef CALLTRACK
              DBG(("pm.pwp: Other window created message.\n\r"));
#endif
              HandleHotKeyJunk(wParam);

          } else if (wMsg == wHelpMessage) {

		if (wParam == MSGF_MENU) {
		
			// Get outta menu mode if help for a menu item 

			if (wMenuID && HIWORD(dwMenuBits)) {
				WORD m = wMenuID;	// save
				DWORD mb = dwMenuBits;

				SendMessage(hWnd, WM_CANCELMODE, 0, 0L);

				wMenuID   = m;		// restore
				dwMenuBits = mb;
			}

			if (!(LOWORD(dwMenuBits) & MF_POPUP)) {

				if (LOWORD(dwMenuBits) & MF_SYSMENU)
					dwContext = IDH_SYSMENU;
				else 
					dwContext = wMenuID + IDH_HELPFIRST;

				PMHelp(hWnd);
			}

		} else if (wParam == MSGF_DIALOGBOX) {

			// context range for message boxes

			if (dwContext >= IDH_MBFIRST && dwContext <= IDH_MBLAST)
				PMHelp(hWnd);

			// let dialog box deal with it

			PostMessage(GetRealParent((HWND)lParam), wHelpMessage, 0, 0L);
		}
	  } else
CallDFP:
		  return DefFrameProc(hWnd, hwndMDIClient, wMsg, wParam, lParam);
    }
  return 0L;
}
