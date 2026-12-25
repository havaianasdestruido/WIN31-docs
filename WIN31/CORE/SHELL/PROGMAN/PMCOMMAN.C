/****************************************************************************/
/*									    */
/*  PMCOMMAN.C -							    */
/*									    */
/*	Windows Program Starter Command Handler 			    */
/*									    */
/****************************************************************************/

#include "progman.h"

#ifdef DEBUG
#define DBG(x) DebugF x
#else
#define DBG(x)
#endif

/*--------------------------------------------------------------------------*/
/*									    */
/*  WritePrivateProfileWord() - 					    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL WritePrivateProfileWord(LPSTR lpszKey, WORD wParam)
{
  char	szWord[10];

  wsprintf(szWord, "%d", wParam);
  WritePrivateProfileString(szSettings, lpszKey, szWord, szINIFile);
}

/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  IsRemoteDrive() -							    */
/*                                                                          */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL IsRemoteDrive(wDrive)

register int	wDrive;

{
  return(GetDriveType(wDrive) == DRIVE_REMOTE);
}


/*--------------------------------------------------------------------------*/
/*                                                                          */
/*  IsRemovableDrive() -						    */
/*                                                                          */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL IsRemovableDrive(register int wDrive)
{
  return(GetDriveType(wDrive) == DRIVE_REMOVABLE);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  SpiffUp() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Converts to upper case.  Optionally removes any parameters from the line.
 */

void FAR PASCAL SpiffUp(szString, bStripParms)

register PSTR	    szString;
BOOL		    bStripParms;

{
  register PSTR p;
  PSTR		pSave;
  char		ch;

  for (p = szString; *p == ' '; p++)
      ;
  pSave = p;

  for (p = szString; *p && *p != ' '; p++)
      ;

  ch = *p;
  *p = 0;

  AnsiUpper(szString);

  if (!bStripParms)
      *p = ch;

  /* blow off leading spaces
   */
  lstrcpy(szString,pSave);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  BuildDescription() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL BuildDescription(szName, szPath)

LPSTR	    szName;
LPSTR	    szPath;

{
  char	    ch;
  LPSTR     p;
  LPSTR     p2;
  LPSTR     p3	    = NULL;

  p = p2 = szPath;

  /* Scan the string looking for the last filename. */
  while (*p)
    {
      if (*p == '\\')
	  p2 = p+1;
      else if (*p == '.')
	  p3 = p;
      p = AnsiNext(p);
    }

  if (!p3)
      p3 = p;

  ch = *p3;
  *p3 = NULL;

  if (lstrlen(p2) > MAXITEMNAMELEN)
      *(p2+MAXITEMNAMELEN) = NULL;

  lstrcpy(szName, p2);
  *p3 = ch;

  AnsiUpper(szName);
  /* If szName[0] is a DBCS leadbyte, 'AnsiLower(szName+1)' won't work. */
  AnsiLower(AnsiNext(szName));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ExecProgram() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns 0 for success.  Otherwise returns a IDS_ string code. */

WORD FAR PASCAL ExecProgram(LPSTR lpszPath, LPSTR lpDir, BOOL bLoadIt)
{
  WORD	  ret;
  HCURSOR hCursor;
  LPSTR   lpP;

  ret = 0;
  wPendingWindow = NULL;

  hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));

  // Don't mess with the mouse state; unless we're on a mouseless system.
  if (!GetSystemMetrics(SM_MOUSEPRESENT))
      ShowCursor(TRUE);

  /* skip leading spaces
   */
  while (*lpszPath == ' ')
      lpszPath++;

  /* skip past path
   */
  for (lpP = lpszPath; *lpP && *lpP != ' '; lpP = AnsiNext(lpP))
      ;

  /* if stuff on end, separate it
   */
  if (*lpP)
      *lpP++ = 0;

  DBG(("PM.EP: Execing '%s' with params '%s' and dir '%s' \n\r", (LPSTR) lpszPath,
    (LPSTR) lpP, (LPSTR) lpDir));

  /* Try to exec 'szCommandLine'. */
  fInExec = TRUE;
  wPendingInstance = ret = ShellExecute(hwndProgman, NULL,lpszPath, lpP, lpDir, bLoadIt ? SW_SHOWMINNOACTIVE : SW_SHOWNORMAL);
  fInExec = FALSE;

  switch (ret)
    {
      case 0:
      case 8:
	  ret = IDS_NOMEMORYMSG;
	  break;

      case 2:
	  ret = IDS_FILENOTFOUNDMSG;
	  break;

      case 3:
	  ret = IDS_BADPATHMSG;
	  break;

      case 4:
	  ret = IDS_MANYOPENFILESMSG;
	  break;

      case 5:
	  ret = IDS_ACCESSDENIED;
	  break;

      case 10:
	  ret = IDS_NEWWINDOWSMSG;
	  break;

      case 12:
	  ret = IDS_OS2APPMSG;
	  break;

      case 15:
	  /* KERNEL has already put up a messagebox for this one. */
	  ret = 0;
	  break;

      case 16:
	  ret = IDS_MULTIPLEDSMSG;
	  break;

      case 18:
	  ret = IDS_PMODEONLYMSG;
	  break;

      case 19: 
          ret = IDS_COMPRESSEDEXE;
          break;

      case 20: 
          ret = IDS_INVALIDDLL;
          break;

      case SE_ERR_SHARE:
          ret = IDS_SHAREERROR;
	  break;

      case SE_ERR_ASSOCINCOMPLETE:
          ret = IDS_ASSOCINCOMPLETE;
	  break;

      case SE_ERR_DDETIMEOUT:
      case SE_ERR_DDEFAIL:
      case SE_ERR_DDEBUSY:
      	  ret = IDS_DDEFAIL;

      case SE_ERR_NOASSOC:
          ret = IDS_NOASSOCMSG;
	  break;

      default:
	  if (ret < 32)
	      goto EPExit;

	  if (bMinOnRun && !bLoadIt)
	      ShowWindow(hwndProgman, SW_SHOWMINNOACTIVE);

#if 0
	  // for apps that activate themselves even if they are run
	  // minimized... this messes up our focus though so don't do this
	  if (bLoadIt)
	      SetActiveWindow(hwndProgman);
#endif
	  ret = 0;
    }

EPExit:
  if (wPendingWindow && IsWindow(wPendingWindow) &&
      wPendingInstance == GetWindowWord(wPendingWindow,GWW_HINSTANCE))
    {
      DBG(("pm.ep: Setting hotkey.\n\r")); 
      SendMessage(wPendingWindow,WM_SETHOTKEY,wPendingHotKey,0L);
      wPendingWindow = wPendingHotKey = 0;
    }

  if (!GetSystemMetrics(SM_MOUSEPRESENT)) {
      /*
       * We want to turn the mouse off here on mouseless systems, but
       * the mouse will already have been turned off by USER if the
       * app has GP'd so make sure everything's kosher.
       */
      if (ShowCursor(FALSE) != -1)
          ShowCursor(TRUE);
  }

  SetCursor(hCursor);

  return(ret);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SelectionType() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD FAR PASCAL SelectionType(void)

{
  /* If no groups, return GROUP type (so user can create one). */
  if (!pCurrentGroup)
      return(TYPE_GROUP);

  if (IsIconic(pCurrentGroup->hwnd))
      return(TYPE_GROUP);

  return(TYPE_ITEM);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ExecItem() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL ExecItem(PGROUP pGroup, PITEM pItem, BOOL fShift,  
        BOOL fStartup)
{
    WORD      ret;
    char      szCommand[256];
    char      szDir[128];
    char      szTemp[MAXMESSAGELEN+1];

    SetCurrentDirectory(szWindowsDirectory);

    GetItemCommand(pGroup,pItem,szCommand,szDir);

    if (fShift)
        fShift = GetKeyState(VK_SHIFT) < 0;

    ret = fShift || GroupFlag(pGroup,pItem,ID_MINIMIZE);

    wPendingHotKey = GroupFlag(pGroup,pItem,ID_HOTKEY);

    pExecingGroup = pGroup;
    pExecingItem = pItem;
    DoEnvironmentSubst(szCommand, 256);
    DoEnvironmentSubst(szDir, 128);

    // REVIEW Check the working directory first because the user may
    // still want to try to run the app even with an invalid working
    // dir.
    // Check working directory.
    GetCurrentDirectory(NULL, szTemp);
    // Uppercase the whole thing.
    AnsiUpper(szDir);
    // Oem it.
    AnsiToOem(szDir, szDir);
    // Allow dir field to be NULL without error.
    if (szDir && *szDir)
      {
        // NB The VPD call is because SCD sometimes returns success even 
        // if the drive is invalid. SCD returns FALSE on success.
        if (!ValidPathDrive(szDir) || SetCurrentDirectory(szDir))
          {
            if (MyMessageBox(hwndProgman, IDS_BADPATHTITLE, IDS_BADPATHMSG3, NULL, MB_OKCANCEL | MB_DEFBUTTON2 | MB_ICONEXCLAMATION) == IDCANCEL)
	        goto Exit;
          }
      }
    SetCurrentDirectory(szTemp);
    OemToAnsi(szDir, szDir);

    ret = ExecProgram(szCommand, szDir, ret);
    pExecingGroup = NULL;
    pExecingItem = NULL;
    pItem->hLastRun = wPendingInstance;
    
#ifdef DEBUG
    DebugF("App %s has instance %x\n\r", (LPSTR) szCommand, wPendingInstance);
#endif

    // Check for errors.
    if (ret)
      {
        if (fStartup)
          {
             // This exec is for an item in the startup group, the error
             // message will need to be patched up by adding a comment 
             // after the path bit.
             szTemp[0] = '\'';
             lstrcpy(&szTemp[1], szCommand);
             LoadString(hAppInstance, IDS_STARTUPERR, szCommand,
               sizeof(szCommand));
             lstrcat(szTemp, szCommand);
             lstrcpy(szCommand, szTemp);
          }   
        MyMessageBox(hwndProgman, IDS_EXECERRTITLE, ret, szCommand, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
      }
Exit:
  SetCurrentDirectory(szTemp);
  OemToAnsi(szDir, szDir);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ProgmanCommandProc() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL ProgmanCommandProc(HWND hWnd, WORD wParam, LONG lParam)
{
  BOOL	    bMaxed;
  WORD	    wHelpCmd;
  HMENU     hMenu;
  PSTR      psz;


  bMaxed = HIWORD(SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L));

  dwContext = IDH_HELPFIRST + wParam;

  switch (wParam)
    {
      case IDM_OPEN:
	  if (!pCurrentGroup)
	      break;

	  if (SelectionType() == TYPE_ITEM)
	      ExecItem(pCurrentGroup,pCurrentGroup->pItems,TRUE, FALSE);
	  else
	      SendMessage(pCurrentGroup->hwnd, WM_SYSCOMMAND, SC_RESTORE, 0L);
	  break;

      case IDM_NEW:
          if (fNoFileMenu)
              break;

	  if (!pCurrentGroup)
	      goto PCPNewGroup;

// Don't take people straight to the New Group dialog - just grey out the
// New Item bit in the chooser.
//	  if (pCurrentGroup->fRO)
//	      goto PCPNewGroup;

	  if (wEditLevel == 1)
	      goto PCPNewItem;

	  if (wEditLevel > 1)
	      break;

	  if (MyDialogBox(CHOOSERDLG, hwndProgman, (FARPROC)ChooserDlgProc))
	    {
	      switch (wNewSelection)
		{
		  case TYPE_GROUP:
PCPNewGroup:
		      MyDialogBox(GROUPDLG, hwndProgman, (FARPROC)NewGroupDlgProc);
		      break;

		  case TYPE_ITEM:
PCPNewItem:
		      /* We are creating a new program item. */
		      MyDialogBox(ITEMDLG, hwndProgman, (FARPROC)NewItemDlgProc);
		      break;
		}
	    }
	  break;

      case IDM_MOVE:
          if (fNoFileMenu)
              break;

	  MyDialogBox(MOVECOPYDLG, hwndProgman, (FARPROC)MoveItemDlgProc);
	  break;

      case IDM_COPY:
          if (fNoFileMenu)
              break;

	  MyDialogBox(MOVECOPYDLG, hwndProgman, (FARPROC)CopyItemDlgProc);
	  break;

      case IDM_DELETE:
          if (fNoFileMenu)
              break;

	  switch (SelectionType())
	    {
	      case TYPE_ITEM:
		  if (pCurrentGroup->pItems)
		    {
		      wParam = IDS_CONFIRMDELITEMMSG;
		      GetItemText(pCurrentGroup, pCurrentGroup->pItems,
				  szNameField,0);
		      psz = szNameField;
		      break;
		    }
		  /*** FALL THRU ***/

	      case TYPE_GROUP:
		  wParam = IDS_CONFIRMDELGROUPMSG;
		  GetWindowText(pCurrentGroup->hwnd, (LPSTR)szNameField, MAXGROUPNAMELEN);
		  psz = szNameField;
		  break;
	    }

	  if (MyMessageBox(hwndProgman, IDS_CONFIRMDELTITLE, wParam, psz, MB_YESNO | MB_ICONEXCLAMATION) == IDYES)
	    {
	      if (wParam == IDS_CONFIRMDELITEMMSG)
		  DeleteItem(pCurrentGroup,pCurrentGroup->pItems);
	      else
		  DeleteGroup(pCurrentGroup->hwnd);
	    }
	  break;

      case IDM_PROPS:
          if (fNoFileMenu)
              break;

	  switch (SelectionType())
	    {
	      case TYPE_ITEM:
		  if (pCurrentGroup->pItems)
		    {
		      MyDialogBox(ITEMDLG, hwndProgman, (FARPROC)EditItemDlgProc);
		      break;
		    }
		  /*** FALL THRU ***/

	      case TYPE_GROUP:
		{
		  LPGROUPDEF lpgd;

		  lpgd = LockGroup(pCurrentGroup->hwnd);
		  if (lpgd == 0L)
		      break;
		  lstrcpy(szNameField, PTR(lpgd->pName));
		  UnlockGroup(pCurrentGroup->hwnd);
		  MyDialogBox(GROUPDLG, hwndProgman, (FARPROC)EditGroupDlgProc);
		  break;
		}
	    }
	  break;

      case IDM_RUN:
          if (fNoFileMenu)
              break;

	  MyDialogBox(RUNDLG, hwndProgman, (FARPROC)RunDlgProc);
	  break;

      case IDM_EXIT:
          if (fNoFileMenu)
              break;

	  PostMessage(hwndProgman, WM_CLOSE, 0, 0L);
	  break;

      case IDM_AUTOARRANGE:
	  bAutoArrange = !bAutoArrange;

	  /* Check/Uncheck the menu item. */
	  hMenu = GetSubMenu(GetMenu(hwndProgman), IDM_OPTIONS + bMaxed - fNoFileMenu);
	  CheckMenuItem(hMenu, wParam, (bAutoArrange ? MF_CHECKED : MF_UNCHECKED));
	  WritePrivateProfileWord(szAutoArrange, bAutoArrange);
	  if (bAutoArrange)
	    {
	      HWND hwndT;

	      for (hwndT=GetWindow(hwndMDIClient, GW_CHILD); hwndT; hwndT=GetWindow(hwndT, GW_HWNDNEXT))
		{
		  if (GetWindow(hwndT, GW_OWNER))
		      continue;

		  ArrangeItems(hwndT);
		}
	    }
	  break;

      case IDM_MINONRUN:
	  bMinOnRun = !bMinOnRun;

	  /* Check/Uncheck the menu item. */
	  hMenu = GetSubMenu(GetMenu(hwndProgman), IDM_OPTIONS + bMaxed - fNoFileMenu);
	  CheckMenuItem(hMenu, wParam, (bMinOnRun ? MF_CHECKED : MF_UNCHECKED));
	  WritePrivateProfileWord(szMinOnRun, bMinOnRun);
	  break;

      case IDM_SAVESETTINGS:
	  bSaveSettings = !bSaveSettings;

	  /* Check/Uncheck the menu item. */
	  hMenu = GetSubMenu(GetMenu(hwndProgman), IDM_OPTIONS + bMaxed - fNoFileMenu);
	  CheckMenuItem(hMenu, wParam, (bSaveSettings ? MF_CHECKED : MF_UNCHECKED));
	  WritePrivateProfileWord(szSaveSettings, bSaveSettings);
	  break;


#if 0
      case IDM_HOTKEY:
	  MyDialogBox(HOTKEYDLG, hwndProgman, (FARPROC)HotKeyDlgProc);
	  WritePrivateProfileWord(szShortcut, (WORD)SendMessage(hwndProgman,WM_GETHOTKEY,0,0L));
	  break;
#endif

      case IDM_CASCADE:
	  SendMessage(hwndMDIClient, WM_MDICASCADE, 0, 0L);
	  break;

      case IDM_TILE:
	  SendMessage(hwndMDIClient, WM_MDITILE, 0, 0L);
	  break;

      case IDM_ARRANGEICONS:
	  if (SelectionType() == TYPE_GROUP)
	      SendMessage(hwndMDIClient, WM_MDIICONARRANGE, 0, 0L);
	  else
	      ArrangeItems(pCurrentGroup->hwnd);
	  break;

      case IDM_HELPINDEX:
	  wHelpCmd = HELP_INDEX;
          lParam = NULL;
	  goto ACPCallHelp;

      case IDM_HELPSEARCH:
	  wHelpCmd = HELP_PARTIALKEY;
          lParam = (LONG)(LPSTR)szNULL;
	  goto ACPCallHelp;

      case IDM_HELPHELP:
	  wHelpCmd = HELP_HELPONHELP;
          lParam = NULL;
ACPCallHelp:
	  if (!WinHelp(hwndProgman, szProgmanHelp, wHelpCmd, lParam))
              {
	      MyMessageBox(hwndProgman, IDS_APPTITLE, IDS_WINHELPERR, NULL, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
              }
              
	  break;

      case IDM_HELPTUTORIAL:
          if (WinExec("wintutor.exe", SW_SHOW) <= 32)
              {
	      MyMessageBox(hwndProgman, IDS_APPTITLE, IDS_TUTORNOTFOUND, NULL, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
              }
          break;

      case IDM_ABOUT:
      	  {
	  char szTitle[40];

      	  LoadString(hAppInstance, IDS_APPTITLE, szTitle, sizeof(szTitle));
      	  if (ShellAbout(hwndProgman, szTitle, NULL, NULL) == -1)
	      MessageBox(hwndProgman, szOOMExitMsg, szOOMExitTitle, MB_ICONHAND | MB_SYSTEMMODAL | MB_OK);
	  break;
	  }

      default:
	  return(FALSE);
    }

  return(TRUE);
}
