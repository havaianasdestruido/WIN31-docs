/****************************************************************************/
/*									    */
/*  PMINIT.C -								    */
/*									    */
/*	Windows Program Starter Initialization Routines 		    */
/*									    */
/****************************************************************************/

#include "progman.h"
#ifdef DBCS_IME
#include "winnls.h"
#endif

#ifdef DEBUG
#define DBG(x) DebugF x
#else
#define DBG(x)
#endif


//---------------------------------------------------------------------------
BOOL NEAR PASCAL StartupCmp(LPSTR szSrc1, LPSTR szSrc2)
    // A fixed buffer case and space insensative compare...
    // Returns true if they compare the same.
    {
    char sz1[MAXGROUPNAMELEN+1];
    char sz2[MAXGROUPNAMELEN+1];
    LPSTR lp1, lp2;

    lstrcpy(sz1, szSrc1);
    AnsiUpper(sz1);
    lstrcpy(sz2, szSrc2);
    AnsiUpper(sz2);
    lp1 = sz1;
    lp2 = sz2;

    for (;;)
        {
        while(*lp1 == ' ')
            lp1++;
        while(*lp2 == ' ')
            lp2++;
        if (*lp1 != *lp2)
            return FALSE;
        if (!*lp1)
            break;
        while (*lp1 == *lp2 && *lp1)
            lp1++, lp2++;
        }
    return TRUE;
    }



//---------------------------------------------------------------------------
void NEAR PASCAL HandleStartupGroup()
    // Handles finding and execing the items in the startup group.
    {
    char szTT[MAXGROUPNAMELEN+1];
    HWND hwndT;

    if (GetKeyState(VK_SHIFT) < 0)   // SHIFT will cancel the startup group
        return;

    if (!LoadString(hAppInstance,IDS_STARTUP,szTT,sizeof(szTT)))
        return;

    if (!GetPrivateProfileString(szSettings,"startup",szTT,szTT,sizeof(szTT),szINIFile))
        return;

    // Search for the startup group.
    hwndT = GetWindow(hwndMDIClient, GW_CHILD);
    while (hwndT)
        {
	/* Skip icon titles. */
        if (!GetWindow(hwndT, GW_OWNER))
            {
            /* Compare the group title with the startup. */
            GetWindowText(hwndT, szMessage, sizeof(szMessage));
            if (StartupCmp(szTT, szMessage))
                {
                StartupGroup(hwndT);
                break;
                }
            }   
            hwndT = GetWindow(hwndT, GW_HWNDNEXT);
	}
    }

/*--------------------------------------------------------------------------*/
/*									    */
/*  BoilThatDustSpec() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL BoilThatDustSpec(register PSTR pStart, BOOL bLoadIt)
{
  register PSTR pEnd;
  WORD		ret;
  BOOL		bFinished;
  char          szText[MAXMESSAGELEN+1];
  char          szExtra[MAXMESSAGELEN+1];

  if (*pStart == NULL)
      return;

  // Used to massage any errors.
  LoadString(hAppInstance,IDS_WININIERR,szExtra,sizeof(szExtra));

  bFinished = FALSE;
  while (!bFinished)
    {
      pEnd = pStart;
      while ((*pEnd) && (*pEnd != ' ') && (*pEnd != ','))
	  pEnd = AnsiNext(pEnd);

      if (*pEnd == NULL)
	  bFinished = TRUE;
      else
	  *pEnd = NULL;

      if (GetFreeSpace(GMEM_NOT_BANKED) < 65535L)
	  break;


      GetDirectoryFromPath(pStart, szDirField);

      // Load and Run lines are done relative to windows directory.
      SetCurrentDirectory(szWindowsDirectory);

      ret = ExecProgram(GetFilenameFromPath(pStart), szDirField, bLoadIt);
      if (ret)
        {
          // Insert a phrase mentioning win.ini after the file name.
          szText[0] = '\'';
          lstrcpy(&szText[1], pStart);
          lstrcat(szText, szExtra);
	  MyMessageBox(NULL, IDS_APPTITLE, ret, szText, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
        }
      pStart = pEnd+1;
    }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  DoRunEquals() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL DoRunEquals(PINT pnCmdShow)
{
  char		szBuffer[128];

  /* "Load" apps before "Run"ning any. */
  GetProfileString(szWindows, "Load", szNULL, szBuffer, sizeof(szBuffer));
  if (*szBuffer)
      BoilThatDustSpec(szBuffer, TRUE);

  GetProfileString(szWindows, "Run", szNULL, szBuffer, sizeof(szBuffer));
  if (*szBuffer)
    {
      BoilThatDustSpec(szBuffer, FALSE);
      *pnCmdShow = SW_SHOWMINNOACTIVE;
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  atoi() -								    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL atoi(LPSTR lp)
{
  register int	i = 0;
  BOOL fNeg = FALSE;

  if (*lp == '-')
    {
      fNeg = TRUE;
      lp++;
    }

  while (*lp >= '0' && *lp <= '9')
    {
      i *= 10;
      i += (int)(*lp-'0');
      lp++;
    }

  if (fNeg) 
      return (-1*i);
  else
      return(i);
}



/*--------------------------------------------------------------------------*/
/*									    */
/*  GetSettings() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

PSTR NEAR PASCAL GetSettings()
{
  register PSTR pszT;
  char		szGroups[32];
  char          szTemp[MAXITEMPATHLEN+1];

  #define SETTING_SIZE	160

  /* Get the flags out of the INI file. */
  LoadString(hAppInstance, IDS_GROUPS,	szGroups,  sizeof(szGroups));
  LoadString(hAppInstance, IDS_INIFILE, szINIFile, sizeof(szINIFile));

  // Check that the file is writable.
  lstrcpy(szTemp, szWindowsDirectory);
  if (lstrlen(szTemp) > 3)
	lstrcat(szTemp, "\\");
  lstrcat(szTemp, szINIFile);
  if (IsReadOnly(szTemp))
    {
      // Yep, it is so warn the user.
      MyMessageBox(hwndProgman, IDS_APPTITLE, IDS_INIFILEERROR, NULL, MB_OK | MB_ICONEXCLAMATION|MB_SYSTEMMODAL);
    }  

  bMinOnRun	  = GetPrivateProfileInt(szSettings, szMinOnRun,      bMinOnRun,      szINIFile);
  bAutoArrange	  = GetPrivateProfileInt(szSettings, szAutoArrange,   bAutoArrange,   szINIFile);
  bSaveSettings   = GetPrivateProfileInt(szSettings, szSaveSettings,  bSaveSettings,  szINIFile);

  fNoRun	  = GetPrivateProfileInt(szRestrict, szNoRun, FALSE, szINIFile);
  fNoClose	  = GetPrivateProfileInt(szRestrict, szNoClose, FALSE, szINIFile);
  fNoSave	  = GetPrivateProfileInt(szRestrict, szNoSave, FALSE, szINIFile);
  wEditLevel	  = GetPrivateProfileInt(szRestrict, szEditLevel, 0, szINIFile);

  if (fNoSave)
      bSaveSettings = FALSE;

  pszT = (PSTR)LocalAlloc(LPTR, SETTING_SIZE);
  if (!pszT)
      return(NULL);

  if (!GetPrivateProfileString(szSettings, "Window", szNULL, pszT, SETTING_SIZE, szINIFile))
    {
      LocalFree((HANDLE)pszT);
      return NULL;
    }

  return pszT;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CreateFrameWindow() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

HWND NEAR PASCAL CreateFrameWindow(register PRECT prc, WORD nCmdShow)
{
  register HDC	hdc;
  HBRUSH	hbr;
  HMENU 	hMenu;
  char		szBuffer[32];
  char		szProgmanClass[16];

  /* Create the Desktop Manager window. */
  LoadString(hAppInstance, IDS_APPTITLE, szBuffer, sizeof(szBuffer));
  LoadString(hAppInstance, IDS_PMCLASS, szProgmanClass, sizeof(szProgmanClass));

  hwndProgman = CreateWindow(szProgmanClass,
			     szBuffer,
			     WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
			     prc->left, prc->top,
			     prc->right-prc->left,
			     prc->bottom-prc->top,
			     NULL,	       /* No Parent	   */
			     NULL,	       /* Use Class Menu   */
			     hAppInstance,
			     NULL);

  if (!hwndProgman)
      return NULL;

  hMenu = GetMenu(hwndProgman);

  if (!bExitWindows)
    {
      LoadString(hAppInstance,IDS_EXIT,szBuffer,sizeof(szBuffer));
      ModifyMenu(hMenu,IDM_EXIT,MF_BYCOMMAND|MF_STRING,IDM_EXIT,szBuffer);
    }

  if (GetPrivateProfileInt(szRestrict,szNoFileMenu,0,szINIFile))
    {
      DeleteMenu(hMenu, IDM_FILE, MF_BYPOSITION);
      fNoFileMenu = TRUE;
    }

  if (fNoSave)
    {
      bSaveSettings = FALSE;
//    DeleteMenu(hMenu, IDM_SAVESETTINGS, MF_BYCOMMAND);
      EnableMenuItem(hMenu, IDM_SAVESETTINGS, MF_BYCOMMAND|MF_GRAYED|MF_DISABLED);
    }

  /* Update the menu items here (no maximized kids to deal with). */
  if (bMinOnRun)
      CheckMenuItem(hMenu, IDM_MINONRUN, MF_CHECKED);
  if (bAutoArrange)
      CheckMenuItem(hMenu, IDM_AUTOARRANGE, MF_CHECKED);
  if (bSaveSettings)
      CheckMenuItem(hMenu, IDM_SAVESETTINGS, MF_CHECKED);

  ShowWindow(hwndProgman, nCmdShow);
  UpdateWindow(hwndProgman);

  /* fake-paint the client area with the color of the MDI client so users
   * have something pleasent to stare at while we hit the disk for the
   * group files
   */
  hdc = GetDC(hwndProgman);
  GetClientRect(hwndProgman, prc);
  hbr = CreateSolidBrush(GetSysColor(COLOR_APPWORKSPACE));
  if (hbr) 
    {
      FillRect(hdc, prc, hbr);
      DeleteObject(hbr);
    }
  ReleaseDC(hwndProgman, hdc);

  return hwndProgman;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GetGroupList() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL IsGroup(PSTR p)
{
    if (p[0] != 'G' ||
	p[1] != 'R' ||
	p[2] != 'O' ||
	p[3] != 'U' ||
	p[4] != 'P')
      {
	return FALSE;
      }

    // can't have 0 for first digit
    if (p[5] == '0')
	return FALSE;

    // everything else must be a number
    for (p += CCHGROUP; *p; p++)
      {
	if (*p < '0' || *p > '9')
	    return FALSE;
      }
    return TRUE;
}

void near pascal RemoveString(PSTR pString)
{
    PSTR pT = pString + lstrlen(pString) + 1;

    while (*pT)
      {
	while (*pString++ = *pT++)
	    ;
      }
    *pString = 0;
}

void near pascal StringToEnd(PSTR pString)
{
    char *pT,*pTT;

    for (pT = pString; *pT; )
	while (*pT++)
	    ;
    for (pTT = pString; *pT++ = *pTT++;)
	;
    *pT = 0;

    RemoveString(pString);
}

void near pascal GetGroupList(PSTR szList)
{
    char szOrd[CGROUPSMAX*3+7];
    char szT[20];
    PSTR pT, pTT, pS;
    WORD cGroups;      // The number of Groups= lines.

    GetPrivateProfileString(szGroups,NULL,szNULL,szList,CGROUPSMAX*8,szINIFile);
    GetPrivateProfileString(szSettings,szOrder,szNULL,szOrd,CGROUPSMAX*3+7,szINIFile);

    cGroups = 0;

    // filter out anything that isn't group#
    for (pT = szList; *pT; )
      {
	AnsiUpper(pT);

	if (IsGroup(pT))
	  {
	    pT += lstrlen(pT) + 1;
            cGroups++;
	  }
	else
	  {
	    RemoveString(pT);
	  }
      }


    // sort the groups
    lstrcpy(szT,"Group");
    for (pT = szOrd; *pT; )
      {
	while (*pT == ' ')
	    pT++;

	if (*pT < '0' || *pT > '9')
	    break;

	pTT = szT+CCHGROUP;
	while (*pT >= '0' && *pT <= '9')
	    *pTT++ = *pT++;
	*pTT=0;

	for (pS = szList; *pS; pS+=lstrlen(pS)+1)
	  {
	    if (!lstrcmpi(pS,szT))
	      {
		StringToEnd(pS);
                cGroups--;
		break;
	      }
	  }
      }

    // Move any remaining groups to the end of the list so that they load
    // last and appear on top of everything else - keeps DOS based install
    // programs happy.
    while (cGroups>0)
      {
        StringToEnd(szList);
        cGroups--;
      }

}

/*--------------------------------------------------------------------------*/
/*									    */
/*  LoadAllGroups() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL LoadAllGroups()
{
  PSTR		pT, pszT;
  char		szGroupList[CGROUPSMAX*8];
  WORD		wIndex;
  char		szPath[120];
  BOOL		bRealArrange;

  // Set global to note that we haven't run out of memory yet.
  fLowMemErrYet = FALSE;
  // Flag for extraction problems.
  fErrorOnExtract = FALSE;

  // REVIEW - Why stop AutoArrange on load ? Switch it off for now.
  bRealArrange = bAutoArrange;
//  bAutoArrange = FALSE;

  for (GetGroupList(pT = szGroupList);*pT;pT+=lstrlen(pT)+1)
    {
      if (!GetPrivateProfileString(szGroups, pT, szNULL, szPath, sizeof(szPath), szINIFile))
	  continue;

      wIndex = 0;
      for (pszT = pT+CCHGROUP;*pszT;pszT++)
	{
	  wIndex *= 10;
	  wIndex += *pszT - '0';
	}
      LoadGroupWindow(szPath, wIndex);
    }
    bAutoArrange = bRealArrange;

    // Record the current display driver.
    GetPrivateProfileString(szSystemBoot, szSystemDisplay, szPath, szPath, sizeof(szPath), szSystemIni);
    WritePrivateProfileString(szSettings, szSystemDisplay, szPath, szINIFile);
    
    // Check to see if there was any trouble. 
    if (fErrorOnExtract)
      {
        // On observed problem with icon extraction has been to do 
        // with a low memory.
        MyMessageBox(hwndProgman, IDS_OOMEXITTITLE, IDS_LOWMEMONEXTRACT,
        NULL, MB_OK|MB_ICONHAND|MB_SYSTEMMODAL);
      }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  ReadConfigFile() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void NEAR PASCAL ReadConfigFile(int nCmdShow)
{
  int		j;
  int		rgiPos[5];
  PSTR		pszT, pT;
  HCURSOR	hCursor;

  hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
  ShowCursor(TRUE);

  /* Get the global variable settings out of the INI file. */
  if (pszT = GetSettings())
    {
      /* Get the window coordinates for PROGMAN's main window. */
      pT = pszT;
      for (j=0; j < 5; j++)
	{
	  rgiPos[j] = 0;
	  while (*pT && !((*pT >= '0' && *pT <= '9') || *pT == '-'))
	      pT++;

	  if (!*pT)
	    {
	      LocalFree((HANDLE)pszT);
	      goto DefaultPosition;
	    }
         
          rgiPos[j] = atoi(pT);

	  while (*pT && ((*pT >= '0' && *pT <= '9') || *pT == '-'))
	      pT++;
	}
      LocalFree((HANDLE)pszT);
    }
  else
    {
DefaultPosition:
      /* NOTE: cx = 0 - CW_USEDEFAULT == CW_USEDEFAULT (0x8000) */
      rgiPos[0] = rgiPos[1] = CW_USEDEFAULT;
      rgiPos[2] = rgiPos[3] = 0;
      rgiPos[4] = SW_SHOWNORMAL;
    }

  if (nCmdShow != SW_SHOWNORMAL)
      rgiPos[4] = nCmdShow;

  /* Create and paint the top-level frame window. */
  if (!CreateFrameWindow((PRECT)rgiPos, rgiPos[4]))
      goto RCFErrExit;

#if 0
  SendMessage(hwndProgman,WM_SETHOTKEY,
     GetPrivateProfileInt(szSettings,szShortcut,0,szINIFile),0L);
#endif

  /* The main frame window's been created, shown, and filled.
   * It's time to read the various group files, by enumerating group#
   * lines in PROGMAN.INI
   */
  LoadAllGroups();

RCFErrExit:
  ShowCursor(FALSE);
  SetCursor(hCursor);
  ShowWindow(hwndMDIClient, SW_SHOWNORMAL);
  // UpdateWindow(hwndMDIClient);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  AppInit() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL FAR PASCAL AppInit(HANDLE hInstance, HANDLE hPrevInstance, LPSTR lpszCmdLine, int nCmdShow)
{
  WORD		    ret;
  WNDCLASS	    wndClass;
  char		    szClass[16];
  char		    szBuffer[128];
  LOGFONT lf;
  char              szText[MAXMESSAGELEN+1];
  VOID (FAR PASCAL *lpfnRegisterPenApp)(WORD, BOOL);
#ifdef DBCS_IME
  IMEPRO            IMEPro;
  WORD              nTask;
#endif

  /* Preserve this instance's module handle. */
  hAppInstance = hInstance;

  /* Is this the first instance? */
  if (hPrevInstance != NULL)
    {
      GetInstanceData(hPrevInstance,(PSTR)&hwndProgman,sizeof(HWND));
      // avoid the case where we have not created our window yet
      // "win progman" causes a rip here
      if (hwndProgman)
	      SendMessage(hwndProgman,WM_EXECINSTANCE,0,0L);
      return(FALSE);
    }

  /* Compute general constants. */
  dyBorder = GetSystemMetrics(SM_CYBORDER);
  hItemIcon = LoadIcon(hAppInstance, MAKEINTRESOURCE(ITEMICON));
  if (!hItemIcon)
      return(FALSE);

  /* Load the accelerator table. */
  hAccel = LoadAccelerators(hInstance, MAKEINTRESOURCE(PMACCELS));
  if (!hAccel)
      return(FALSE);

  cxIcon = GetSystemMetrics(SM_CXICON);
  cyIcon = GetSystemMetrics(SM_CYICON);

  cxOffset = 2 * GetSystemMetrics(SM_CXBORDER);
  cyOffset = 2 * GetSystemMetrics(SM_CYBORDER);

  cxIconSpace = cxIcon + 2 * cxOffset;
  cyIconSpace = cyIcon + 2 * cyOffset;

  SystemParametersInfo(SPI_ICONHORIZONTALSPACING, 0, &cxArrange, FALSE);
  SystemParametersInfo(SPI_ICONVERTICALSPACING, 0, &cyArrange, FALSE);
  SystemParametersInfo(SPI_GETICONTITLEWRAP, 0, &bIconTitleWrap, FALSE);
  SystemParametersInfo(SPI_GETICONTITLELOGFONT, sizeof(lf), &lf, FALSE);

  hFontTitle = CreateFontIndirect(&lf);

  if (!hFontTitle)
      return FALSE;

  hIconGlobal = LoadIcon(hInstance,MAKEINTRESOURCE(WORDICON));
  if (!hIconGlobal)
      return FALSE;
  /* Save the size of this icon */
  dwIconGlobalSize = GlobalSize(hIconGlobal);

  /* Remember the original directory. */
  GetCurrentDirectory(NULL, szOriginalDirectory);
  GetWindowsDirectory(szWindowsDirectory, MAXITEMPATHLEN+1);

  // Set up path to system ini.
  lstrcpy(szSystemIni, szWindowsDirectory);
  if (lstrlen(szSystemIni) > 3)
      lstrcat(szSystemIni, "\\");
  lstrcat(szSystemIni, "system.ini");

  // make sure drive letter is upper case
  AnsiUpperBuff(szWindowsDirectory, 1);

  /* Are there any other tasks in the system? */
#ifdef DBCS_IME
  //
  // IME windows are loaded before PROGMAN, but PROGMAN is still the shell
  //
  nTask = GetNumTasks();
  *IMEPro.szName = NULL;
  while( IMPQueryIME( &IMEPro ) )
      /* This code is implimented in PROGMAN, WINFILE.EXE and MSDOS.EXE. */
      if( GetModuleHandle( IMEPro.szName ) )
          nTask--;
  bExitWindows = (nTask == 1);
#else
  bExitWindows = (GetNumTasks() == 1);
#endif

  if (!bExitWindows)
    {
      /* Check if we should be the shell by looking at system.ini shell= line 
       */
      char  replacechar;
      int   lenProgman;
      LPSTR lpsz;

      GetPrivateProfileString(szSystemBoot, "shell", szProgmanExe,
                              szBuffer, sizeof(szBuffer),
                              szSystemIni);

      lenProgman = lstrlen(szProgmanExe);
      lpsz = szBuffer;
      while (lstrlen(lpsz) >= lenProgman)
        {
          replacechar = lpsz[lenProgman];
          lpsz[lenProgman] = 0;
          if (!lstrcmpi(lpsz, szProgmanExe))
            {
              bExitWindows = TRUE;
              break;
            }
          lpsz[lenProgman] = replacechar;
          lpsz++;
        }
    }


  /* Load these strings now.  If we need them later, we won't be able to load
   * them at that time.
   */
  LoadString(hAppInstance, IDS_OOMEXITTITLE, szOOMExitTitle, sizeof(szOOMExitTitle));
  LoadString(hAppInstance, IDS_OOMEXITMSG, szOOMExitMsg, sizeof(szOOMExitMsg));

  LoadString(hAppInstance, IDS_PMCLASS, szClass, sizeof(szClass));
  GetProfileString(szWindows, "Programs", szDefPrograms, szBuffer, sizeof(szBuffer));
  szPrograms = (PSTR)LocalAlloc(LPTR, lstrlen(szBuffer));
  if (!szPrograms)
      szPrograms = NULL;
  else
      lstrcpy(szPrograms, szBuffer);

  SetCurrentDirectory(szWindowsDirectory);

  SetErrorMode(1);

  // Set global exit flag.
  fExiting = FALSE;

  wHelpMessage = RegisterWindowMessage("ShellHelp");
  wBrowseMessage = RegisterWindowMessage("commdlg_help");
  wOtherWindowCreatedMessage = RegisterWindowMessage("OTHERWINDOWCREATED");
  wActivateShellWindowMessage = RegisterWindowMessage("ACTIVATESHELLWINDOW");

  
  lpfpNextHook = SetWindowsHook(WH_MSGFILTER, MakeProcInstance((FARPROC)MessageFilter, hInstance));

  /* Register the Frame window class. */
  wndClass.lpszClassName    = szClass;
  wndClass.style	    = CS_BYTEALIGNCLIENT;
  wndClass.lpfnWndProc	    = ProgmanWndProc;
  wndClass.cbClsExtra	    = 0;
  wndClass.cbWndExtra	    = 0;
  wndClass.hInstance	    = hAppInstance;
  wndClass.hIcon	    = LoadIcon(hAppInstance, MAKEINTRESOURCE(PROGMANICON));
  wndClass.hCursor	    = LoadCursor(NULL, IDC_ARROW);
  wndClass.hbrBackground    = NULL;
  wndClass.lpszMenuName     = MAKEINTRESOURCE(PROGMANMENU);

  if (!RegisterClass(&wndClass))
      return(FALSE);

  /* Register the Program Group window class. */
  LoadString(hAppInstance, IDS_GROUPCLASS, szClass, 16);
  wndClass.lpszClassName    = szClass;
  wndClass.style	    = CS_DBLCLKS;
  wndClass.lpfnWndProc	    = GroupWndProc;
//wndClass.cbClsExtra	    = 0;
  wndClass.cbWndExtra	    = sizeof(PGROUP);		    /* <== PGROUP */
//wndClass.hInstance	    = hAppInstance;
  wndClass.hIcon	    = LoadIcon(hAppInstance, MAKEINTRESOURCE(GROUPICON));
//wndClass.hCursor	    = LoadCursor(NULL, IDC_ARROW);
  wndClass.hbrBackground    = COLOR_WINDOW+1;
  wndClass.lpszMenuName     = NULL;

  if (!RegisterClass(&wndClass))
      return(FALSE);

  if (!RegisterHotKey(hAppInstance))
      return FALSE;

  // Register that we're pen aware.
  if (lpfnRegisterPenApp = GetProcAddress(GetSystemMetrics(SM_PENWINDOWS), szRegisterPenApp))
     (*lpfnRegisterPenApp)(1, TRUE); // be Pen-Enhanced

  /* Read in the Group/Item data structures and create the windows. */

  ReadConfigFile(nCmdShow);

  // NOTE: the nCmdShow stuff from here down is bogus

  // Do load/run lines, then the command line, then the startup group...

  if (bExitWindows)
      DoRunEquals(&nCmdShow);

  // command line

  if (*lpszCmdLine) {
      WORD cbText;

      lstrcpy(szPathField, lpszCmdLine);
      // win foo.bar is done relative to the original directory.
      SetCurrentDirectory(szOriginalDirectory);
      GetDirectoryFromPath(szPathField, szDirField);

      // now kernel converts the DOS cmd line to Ansi for us!
      // OemToAnsi(szPathField, szPathField);
      ret = ExecProgram(GetFilenameFromPath(szPathField), szDirField, FALSE);
      if (ret) {
          szText[0] = '\'';
          lstrcpy(&szText[1],szPathField);
          cbText = lstrlen(szText);
          LoadString(hAppInstance,IDS_CMDLINEERR,&szText[cbText],sizeof(szText)-cbText);
	  MyMessageBox(NULL, IDS_APPTITLE, ret, szText, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
      } else
	  nCmdShow = SW_SHOWMINNOACTIVE;
      SetCurrentDirectory(szWindowsDirectory);
  }

  // See if we have a startup group last.
  if (bExitWindows || GetKeyState(VK_CONTROL) < 0)
      HandleStartupGroup();

  return TRUE;
}
