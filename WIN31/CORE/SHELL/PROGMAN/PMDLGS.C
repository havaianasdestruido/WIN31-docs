/****************************************************************************/
/*									    */
/*  PMDLGS.C -								    */
/*									    */
/*	Windows Program Starter Dialog Procs				    */
/*									    */
/****************************************************************************/

#include "progman.h"
#include "version.h"
#include "..\lstrfns.h"

#define CBCUSTFILTER 40         // Max size of custom filter.

BOOL fFirstPass;                // For IconDlgProc so we can fill the list
                                // with stuff from progman if the first
                                // file given has no icons.
BOOL fNewIcon;                  // Flags if the icon has been explicitely
                                // set.

char szDotPIF[] = ".pif";
char szCommdlg[] = "commdlg.dll";       // The name of the common dialog.
BOOL (FAR PASCAL *lpfnGOFN)(LPOPENFILENAME);      // Commdlgs GetOpenFileName routine.

#if 0
char szGetOpenFileName[] = "GetOpenFileName"; // The commdlg func we want.
#else
#define szGetOpenFileName MAKEINTRESOURCE(1)
#endif

#ifdef DEBUG
#define DBG(x) DebugF x
#else
#define DBG(x)
#endif

extern WORD FAR PASCAL IsROMModule(LPSTR,BOOL);

//-------------------------------------------------------------------------
// Removes leading and trailing spaces.
VOID FAR PASCAL RemoveLeadingSpaces(PSTR sz)
    {
    char *pChr2;
    LPSTR lpTmp;

    while(*sz == ' ')
        {
        // First Char is a space.
        // Move them all down one.
        for (pChr2 = sz; *pChr2; pChr2++)
            {
            *pChr2 = *(pChr2+1);
            }
        }
    lpTmp = StrChr(sz,' ');
    if (lpTmp)
        *lpTmp = '\0';
    }

//-------------------------------------------------------------------------
BOOL NEAR PASCAL GroupFull
    // Check for full group. Returns FALSE if the group isn't full.
    (
    PGROUP pGroup
    )
    {
    WORD i=0;
    PITEM pItem;
    BOOL ret;

    // Count the items in the group.
    for (pItem = pGroup->pItems;pItem;pItem = pItem->pNext)
        i++;
    
    if (i >= CITEMSMAX)
        {
        MyMessageBox(hwndProgman, IDS_GROUPFILEERR, IDS_TOOMANYITEMS, NULL, 
          MB_OK | MB_ICONEXCLAMATION|MB_SYSTEMMODAL);
        ret = TRUE;
        }
    else
        ret = FALSE;
  
    return ret;
    }

//-------------------------------------------------------------------------
BOOL FAR PASCAL ValidPathDrive
    // Check the drive letter of the given path (if it has one).
    (
    LPSTR lpstr
    )
    {
    int nDrive;
    int nValid;

    // Store first letter of path.
    nDrive = *lpstr;
    lpstr = AnsiNext(lpstr);
    if (*lpstr == ':')
        {
        // It's got a drive letter.
        nValid = GetDriveType(nDrive - (int)'A');
        if ( nValid == 1 || nValid == 0)
            {
            return FALSE;
            }
        else
            {
            return TRUE;
            }
        }
    return TRUE;
    }

//-------------------------------------------------------------------------
void NEAR PASCAL ResetLastRun()
    // Stomp on all the last run data for all the items.
    {
    HWND hwndT;
    PGROUP pGroup;
    PITEM  pItem;

    for (hwndT=GetWindow(hwndMDIClient, GW_CHILD); hwndT; hwndT=GetWindow(hwndT, GW_HWNDNEXT))
        {
        if (GetWindow(hwndT, GW_OWNER))
    	  continue;

      	pGroup = (PGROUP)GetWindowWord(hwndT, GWW_PGROUP);
        for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
	    {
	    pItem->hLastRun = 0;
	    }
        }
    }

//-------------------------------------------------------------------------
void FAR PASCAL StripArgs
    // Limit a command line to just the path part.  
    // REVIEW This won't cope with quoted spaces.
    (
    PSTR szCmmdLine     // A command line.
    )
    {
    char *pch;

    // Search forward to find the first space in the cmmd line.
    for (pch = szCmmdLine; *pch; pch = AnsiNext(pch))
        {
        if (*pch == ' ')
            {
            // Found it, limit string at this point.
            *pch = NULL;
            break;
            }   
        }
    }


//-------------------------------------------------------------------------
void NEAR PASCAL GetPathInfo
    // Get pointers and an index to specific bits of a path.
    // Stops scaning at first space.
    (
                        // Uses:
    PSTR szPath,        // The path.

                        // Returns:
    PSTR *pszFileName,  // The start of the filename in the path.
    PSTR *pszExt,       // Extension part of path (starting with the dot).
    WORD *pich,         // Index (in DBCS characters) of filename part starting at 0.
    BOOL *pfUnc         // Contents set to true if it's a UNC style path.
    )
    {
    char *pch;          // Temp variable.
    WORD ich = 0;       // Temp.

    *pszExt = NULL;	        // If no extension, return NULL.
    *pszFileName = szPath;      // If no seperate filename component, return path.
    *pich = 0;
    *pfUnc = FALSE;             // Default to not UNC style.

    // Check for UNC style paths. 
    if (*szPath == '\\' && *(szPath+1) == '\\')
        *pfUnc = TRUE;

    // Search forward to find the last backslash or colon in the path.
    // While we're at it, look for the last dot.
    for (pch = szPath; *pch; pch = AnsiNext(pch))
        {
        if (*pch == ' ')
            {
            // Found a space - stop here.
            break;
            }
        if (*pch == '\\' || *pch == ':')
            {
            // Found it, record ptr to it and it's index.
            *pszFileName = pch+1;
            *pich = ich+1;
            }
        if (*pch == '.')
            {
            // Found a dot.
            *pszExt = pch;
            }
        ich++;
        }

    // Check that the last dot is part of the last filename.
    if (*pszExt < *pszFileName)
        *pszExt = NULL;

    }

//-------------------------------------------------------------------------
void FAR PASCAL TagExtension
    // Checks a string to see if it has an extension.
    // If it doesn't then .exe will be appended.
    (
    PSTR szPath,
    WORD cbPath
    )
    {
    DWORD dummy;
    PSTR pszExt;

    GetPathInfo(szPath, (PSTR*) &dummy, &pszExt, (WORD*) &dummy, 
        (BOOL*) &dummy);
    if (!pszExt && (WORD) lstrlen(szPath)+3<cbPath)
        {
        // No extension, tag on a ".exe"
        lstrcat(szPath, ".exe");
        }
    }


#define PTITLELEN	30
#define PPATHLEN	63
#define PATHMAX 	64
#define COMMAX		64
#define PIFEDITMAXPIFL	1024L

typedef struct tagPIFFILE
  {
    char Reserved1[2];
    char PTITLE[PTITLELEN];
    WORD MAXMEMWORD;
    WORD MINMEMWORD;
    char PPATHNAME[PPATHLEN];
    char MSFLAGS;
    char Reserved2;
    char INITIALDIR[PATHMAX];
    char INITIALCOM[COMMAX];
    char SCREENTYPE;
    char SCREENPAGES;
    char INTVECLOW;
    char INTVECHIGH;
    char ROWS;
    char COLUMNS;
    char ROWOFFS;
    char COLOFFS;
    WORD SYSTEMMEM;
    char SHAREDPROG[64];
    char SHAREDDATA[64];
    char BEHAVBYTE;
    char SYSTEMFLAGS;
  } PIFFILE ;

void NEAR PASCAL GetTheString(PSTR pDst, PSTR pSrc, WORD wLen)
{
  char cTemp;

  /* Ensure there is NULL termination, and then copy the description
   */
  cTemp = pSrc[wLen];
  pSrc[wLen] = '\0';
  lstrcpy(pDst, pSrc);
  pSrc[wLen] = cTemp;

  /* Strip off trailing spaces
   */
  for (pSrc=NULL; *pDst; pDst=AnsiNext(pDst))
      if (*pDst != ' ')
	  pSrc = pDst;
  if (pSrc)
      *AnsiNext(pSrc) = '\0';
}

void NEAR PASCAL GetStuffFromPIF(PSTR szPath, PSTR szName, PSTR szDir)
{
  char szTemp[sizeof(szPathField)];
  WORD dummy;
  PSTR pszExt;
  PIFFILE pfTemp;
  OFSTRUCT of;
  int fh;

  /* Do nothing if the user has filled in these fields
   */
  if (*szName && *szDir)
      return;

  /* Check for the ".pif" extension
   */
  lstrcpy(szTemp, szPath);
  StripArgs(szTemp);
  GetPathInfo(szTemp, (PSTR*) &dummy, &pszExt, (WORD*) &dummy, 
        (BOOL*) &dummy);
  if (!pszExt || lstrcmpi(pszExt, szDotPIF))
      return;

  /* There is no real way to verify the PIF format, like the COM format,
   * so we are assuming that the extension is our verification
   */
  if ((fh=OpenFile(szTemp, &of, OF_READ)) == -1)
      return;
  if (_lread(fh, &pfTemp, sizeof(pfTemp))==sizeof(pfTemp)
	&& _llseek(fh, 0L, 2)<PIFEDITMAXPIFL)
    {
      if (!*szName)
	{
	  GetTheString(szName, pfTemp.PTITLE, sizeof(pfTemp.PTITLE));
	  DoEnvironmentSubst(szName, sizeof(szNameField));
	  OemToAnsi(szName, szName);
	}

      if (!*szDir)
	{
	  GetTheString(szDir, pfTemp.INITIALDIR, sizeof(pfTemp.INITIALDIR));
	  OemToAnsi(szDir, szDir);
	}
    }
  _lclose(fh);
}


//-------------------------------------------------------------------------
VOID FAR PASCAL GetDirectoryFromPath
    // Given a full path, returns the directory of the file specified
    // by the path.  If the path is UNC style or the path is just a 
    // filename then the directory returned will be a NULL.
    (
    PSTR szFilePath,    // Full path to a file.
    PSTR szDir          // Directory returned in here, the buffer is assumed 
                        // to be as big as szFilePath.
    )
    {
    PSTR pFileName;
    PSTR pExt;
    WORD ich;
    BOOL fUnc;

    *szDir = '\0';

    // Get info about file path.
    GetPathInfo(szFilePath, &pFileName, &pExt, &ich, &fUnc);

    // UNC paths don't (conceptually to Progman) have a directory component.    
    if (fUnc)
        return;

    // Does it have a directory component ?
    if (pFileName != szFilePath)
        // Yep.
        {
        // copy path to temp.
        lstrcpy(szDir, szFilePath);
        // check path style.
        if (ich <= 3 && !IsDBCSLeadByte(szDir) && *(szDir+1) == ':')
            // The path is "c:\foo.c" or "c:foo.c" style.
            {
            // Don't remove the last slash/colon, just the filename.
            szDir[pFileName-szFilePath] = '\0';
            }
            
        else if (ich == 1)
            // something like "\foo.c"
            {
            // Don't remove the last slash/colon, just the filename.
            szDir[pFileName-szFilePath] = '\0';
            }
        else
            // The filepath is a full normal path.
            // Could be something like "..\foo.c" or ".\foo.c" though.
            {
            // Stomp on the last slash to get just the path.
            szDir[pFileName-szFilePath-1] = '\0';
            }
        }

    // else just a filename with no path.
    }

//-------------------------------------------------------------------------
PSTR FAR PASCAL GetFilenameFromPath
    // Given a full path returns a ptr to the filename bit. Unless it's a UNC style
    // path in which case 
    (
    PSTR szPath
    )    
    {
    DWORD dummy;
    PSTR pFileName; 
    BOOL fUNC;


    GetPathInfo(szPath, &pFileName, (PSTR*) &dummy, (WORD*) &dummy, 
        &fUNC);
 
    // If it's a UNC then the 'filename' part is the whole thing.
    if (fUNC)
        pFileName = szPath;

    return pFileName;
    }


//-------------------------------------------------------------------------
void FAR PASCAL HandleDosApps
    // Takes a full path to a file and checks if it's a dos app mentioned
    // in the pif.inf file.
    // If it isn't in the pif.inf file then the the routine returns without
    // doing anything.
    // If it is then it looks for a pif file with the same base name
    // in the same directory.
    // If there isn't one then it checks the windows directory.
    // If that fails it calls setup to create a new one giving the full
    // path to the app in question.
    // The procedure doesn't alter the input string. 
    (
    PSTR sz  // Full path sans arguments.
    )
    {
    char szPath[MAXITEMPATHLEN+1];  // Copy of path so we can stomp all over 
                                    // it.
    PSTR pszFileName;               // The file filename part.
    PSTR pszExt;                    // The extension.
    WORD ich;                       // Index to filename.
    char szPifSection[32];          // Section in file to search,
    char szPifIniFile[16];          // Ini file to check.
    char szSystemDir[MAXITEMPATHLEN+1]; // Path to system dir.
    char szReturnString[2];         // Mini buffer to check return from GPPS.  
    OFSTRUCT of;                    // OF struct.
    char szExecSetup[MAXITEMPATHLEN+1]; // String used to WinExec setup to 
                                        // create the pif for this app.
    BOOL dummy;                     // Dummy variable.

    // Get system dir.
    GetSystemDirectory(szSystemDir, sizeof(szSystemDir));

    // Load ini file info.
    LoadString(hAppInstance, IDS_PIFINIFILE, szPifIniFile, sizeof(szPifIniFile));
    LoadString(hAppInstance, IDS_PIFSECTION, szPifSection, sizeof(szPifSection));
    LoadString(hAppInstance, IDS_EXECSETUP, szExecSetup, sizeof(szExecSetup));

    // Set up path to inf file.
    if (lstrlen(szSystemDir) > 3)
        lstrcat(szSystemDir, "\\");
    lstrcat(szSystemDir, szPifIniFile);
         
    // Copy path
    lstrcpy(szPath, sz);

    // Get info about the path.
    GetPathInfo(szPath, &pszFileName, &pszExt, &ich, &dummy);

#ifdef DEBUG
    OutputDebugString("\n\rLooking in apps.inf for ");
    OutputDebugString(pszFileName);
    OutputDebugString("\n\r");
#endif

    // Init the default to null.
    szReturnString[0] = '\0';

    // Check in pif.ini file.
    // GPPS([section], keyname, szDef, szResultString, cbResString, FileName);
    GetPrivateProfileString(szPifSection, pszFileName, szReturnString, 
        szReturnString, sizeof(szReturnString), szSystemDir);
    if (szReturnString[0] == '\0') 
        {
        // It's not there.
#ifdef DEBUG
        OutputDebugString("App not in inf file");
        OutputDebugString("\n\r");
#endif
        return;
        }
    
#ifdef DEBUG
    OutputDebugString("App in inf file");
    OutputDebugString("\n\r");
#endif
    
    // It's in the pif file, there should be a .pif for it somewhere.
    // Change extension to .pif
    if (pszExt)
        {
        // copy .pif\0 over the existing extension.
        lstrcpy(pszExt, szDotPIF);
        }
    else
        {
        // cat .pif\0 onto the end.
        lstrcat(szPath,szDotPIF);
        }

    // Check given directory first.
#ifdef DEBUG

    OutputDebugString("Checking ");
    OutputDebugString(szPath);
    OutputDebugString("\n\r");
#endif

    if (OpenFile(szPath, &of, OF_EXIST) == -1 && of.nErrCode != 0x20)
        {
        // It's not there.

#ifdef DEBUG
        OutputDebugString("Checking ");
        OutputDebugString(pszFileName);
        OutputDebugString("\n\r");
#endif

        // Check path.
        if (! (OpenFile(pszFileName, &of, OF_EXIST) == -1 && of.nErrCode !=0x20) )
            {
            // Found it on path - winoldapp app will find it, 
#ifdef DEBUG
            OutputDebugString("Found it on path. ");
            OutputDebugString(of.szPathName);
            OutputDebugString("\n\r");
#endif
            }
        else
            { 
            // It's not anywhere so get setup to create it.
#ifdef DEBUG
            OutputDebugString("Can't find it anywhere - calling setup.\n\r");
#endif
            lstrcat(szExecSetup, sz);
#ifdef DEBUG
            OutputDebugString(szExecSetup);
            OutputDebugString("\n\r");
#endif
            // Exec setup - REVIEW silently ignore any errors from win exec.
            WinExec(szExecSetup, SW_SHOWNORMAL);
            }
        }
    }

    
//-------------------------------------------------------------------------
void NEAR PASCAL FixupNulls
    // Replace hash characters in a string with NULLS.
    (
    PSTR p
    )
    {
      while (*p)
	  {
	  if (*p == '#')
	      *p = NULL;
	  p = AnsiNext(p);
	  }
    }

//-------------------------------------------------------------------------
BOOL GetFileNameFromBrowse
    // Use the common browse dialog to get a filename.
    // The working directory of the common dialog will be set to the directory 
    // part of the file path if it is more than just a filename.  
    // If the filepath consists of just a filename then the working directory 
    // will be used.
    // The full path to the selected file will be returned in szFilePath.
    (
    HWND hDlg,          // Owner for browse dialog.
    PSTR szFilePath,    // Path to file
    WORD cbFilePath,    // Max length of file path buffer.
    PSTR szWorkingDir,  // Working directory
    WORD wId,           // Id for filters string.
    PSTR szDefExt       // Default extension to use if the user doesn't
                        // specify enter one.
    )
    {
    OPENFILENAME ofn;   // Structure used to init dialog.
    char szFilters[200];// Filters string.
    char szTitle[80];   // Title for dialog.
                        // at 0.
    char szBrowserDir[MAXITEMPATHLEN+1];  // Directory to start browsing from.
    BOOL fBrowseOK;     // Result from browser.

    szBrowserDir[0] = '\0'; // By default use CWD.

    // restore the current dir
    SetCurrentDirectory(szWindowsDirectory);
    // Load filter for the browser.
    LoadString(hAppInstance, wId, szFilters, sizeof(szFilters));
    // Convert the hashes in the filter into NULLs for the browser.
    FixupNulls(szFilters);
    // Load the title for the browser.
    LoadString(hAppInstance, IDS_BROWSE, szTitle, sizeof(szTitle));
    // Set up info for browser.

    GetDirectoryFromPath(szFilePath, szBrowserDir);

    if (*szBrowserDir == '\0' && szWorkingDir)
        {
        lstrcpy(szBrowserDir, szWorkingDir);
        }

    // Stomp on the file path so that the dialog doesn't
    // try to use it to initialise the dialog. The result is put
    // in here.
    szFilePath[0] = '\0';

    // Setup info for comm dialog.
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hDlg;
    ofn.hInstance = NULL;
    ofn.lpstrFilter = szFilters;
    ofn.lpstrCustomFilter = NULL;
    ofn.nFilterIndex = 1;
    ofn.nMaxCustFilter = 0;
    ofn.lpstrFile = szFilePath;
    ofn.nMaxFile =  cbFilePath;
    ofn.lpstrInitialDir = szBrowserDir;
    ofn.lpstrTitle = szTitle;
    ofn.Flags = OFN_SHOWHELP | OFN_HIDEREADONLY | OFN_FILEMUSTEXIST;
    ofn.lpfnHook = NULL;
    ofn.lpstrDefExt = szDefExt;
    ofn.lpstrFileTitle = NULL;
    
    // Get a filename from the dialog...
    // Load the commdlg dll.
    if (hCommdlg < 32)
      {
        hCommdlg = LoadLibrary(szCommdlg);
        if (hCommdlg < 32)
          {
            // Commdlg not available.
            MyMessageBox(hDlg, IDS_APPTITLE, IDS_COMMDLGLOADERR, NULL, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
            hCommdlg = NULL;   
            fBrowseOK = FALSE;
            goto ProcExit;
          }
        else
          {
            lpfnGOFN = (FARPROC) GetProcAddress(hCommdlg, szGetOpenFileName);
            if (!lpfnGOFN)
              {
                MyMessageBox(hDlg, IDS_APPTITLE, IDS_COMMDLGLOADERR, NULL, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
                hCommdlg = NULL;   
                fBrowseOK = FALSE;
                goto ProcExit;
              }
          }
      }
    // Commdlg is loaded...
    // Call it.
    fBrowseOK = (*lpfnGOFN)(&ofn);

    // restore the current dir
    SetCurrentDirectory(szWindowsDirectory);

ProcExit:
    return fBrowseOK;
    }
  
void FAR PASCAL PMHelp(HWND hwnd)
{
    if(!WinHelp(hwnd, szProgmanHelp, HELP_CONTEXT, dwContext))
      {
        MyMessageBox(hwnd, IDS_APPTITLE, IDS_WINHELPERR, NULL, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
      }
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MyDialogBox() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

WORD FAR PASCAL MyDialogBox(idd, hwndParent, lpfnDlgProc)

WORD	idd;
HWND	hwndParent;
FARPROC lpfnDlgProc;

{
  WORD	  wRet;
  FARPROC lpfn;
  DWORD dwSave = dwContext;

  dwContext = IDH_DLGFIRST + idd;

  lpfn = MakeProcInstance(lpfnDlgProc,hAppInstance);
  wRet = DialogBox(hAppInstance, MAKEINTRESOURCE(idd), hwndParent, lpfn);
  FreeProcInstance(lpfn);
  dwContext = dwSave;
  return(wRet);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ChooserDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL ChooserDlgProc(hDlg, wMsg, wParam, lParam)

register HWND	hDlg;
WORD		wMsg;
WORD		wParam;
LONG		lParam;

{
  register WORD wTempSelection;

  switch (wMsg)
    {
      case WM_INITDIALOG:
	  wNewSelection = SelectionType();
	  if (wNewSelection == TYPE_GROUP)
	      wTempSelection = IDD_GROUP;
	  else
	      wTempSelection = IDD_ITEM;

          // Grey out illegal items.
	  if (!GroupCheck(pCurrentGroup))
              {
              // Group is RO - can't create new items.
	      EnableWindow(GetDlgItem(hDlg,IDD_ITEM), FALSE);
              wTempSelection = IDD_GROUP;
              wNewSelection = TYPE_GROUP;
              }

          if (wEditLevel == 1)
              {
              // Not allowed to create new groups.
	      EnableWindow(GetDlgItem(hDlg,IDD_GROUP), FALSE);
              wTempSelection = IDD_ITEM;
              wNewSelection = TYPE_ITEM;
              }

	  CheckRadioButton(hDlg, IDD_GROUP, IDD_ITEM, wTempSelection);
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDD_GROUP:
                  if (IsWindowEnabled(GetDlgItem(hDlg,IDD_GROUP)))
		      wNewSelection = TYPE_GROUP;
		  break;

	      case IDD_ITEM:
                  if (IsWindowEnabled(GetDlgItem(hDlg,IDD_ITEM)))
		      wNewSelection = TYPE_ITEM;
		  break;

	      case IDOK:
		  EndDialog(hDlg, TRUE);
		  break;

	      case IDCANCEL:
		  EndDialog(hDlg, FALSE);
		  break;

	      default:
		  return(FALSE);
	    }
	  break;

      default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		PMHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
    }
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MoveItemDlgProc() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL MoveItemDlgProc(hDlg, wMsg, wParam, lParam)

register HWND	hDlg;
WORD		wMsg;
WORD		wParam;
LONG		lParam;

{
  int		    iSel;
  HWND		    hwndCB;
  register PGROUP   pGroup;

  hwndCB = GetDlgItem(hDlg, IDD_GROUPS);

  switch (wMsg)
    {
      case WM_INITDIALOG:
	{
	  LPITEMDEF  lpid;
	  LPGROUPDEF lpgd;
          int i=0;

	  lpgd = LockGroup(pCurrentGroup->hwnd);

	  if (lpgd == 0L)
	      goto MoveDlgExit;

	  lpid = ITEM(lpgd,pCurrentGroup->pItems->iItem);

	  SetDlgItemText(hDlg, IDD_ITEM, PTR(lpid->pName));
	  SetDlgItemText(hDlg, IDD_GROUP, PTR(lpgd->pName));

	  UnlockGroup(pCurrentGroup->hwnd);

	  pGroup = pFirstGroup;
	  while (pGroup)
	    {
              if (IsReadOnly(pGroup->szPath))
                  pGroup->fRO = TRUE;
              else
                {
                  pGroup->fRO = FALSE;
                  
	          if (pGroup != pCurrentGroup)
		    {
		      GetWindowText(pGroup->hwnd, (LPSTR)szMessage, MAXGROUPNAMELEN+1);
		      iSel = (int)SendMessage(hwndCB, CB_ADDSTRING, 0, (DWORD)(LPSTR)szMessage);
		      SendMessage(hwndCB, CB_SETITEMDATA, iSel, (DWORD)(LPSTR)pGroup);
                      i++;
		    }
                }
	      pGroup = pGroup->pNext;
	    }
	  SendMessage(hwndCB, CB_SETCURSEL, 0, 0L);
          if (i==0)
            {
              // No items in list box - Kill the OK button.
	      EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            }
	  break;
	}

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
                  goto DoHelp;

	      case IDOK:
		{
		  int	    nIndex;
		  PGROUP    pGTemp;

		  /* Get the pointer to the selected group. */
		  nIndex = (int)SendMessage(hwndCB, CB_GETCURSEL, 0, 0L);
		  pGroup = (PGROUP)SendMessage(hwndCB, CB_GETITEMDATA, nIndex, 0L);

                  // Check pointer.
                  if (!pGroup)
                      goto ExitCase;

		  pGTemp = pCurrentGroup;

		  if (DuplicateItem(pGTemp,pGTemp->pItems,pGroup,NULL))
                    {
                      // OK to delete the original.
		      DeleteItem(pGTemp,pGTemp->pItems);

// It's messy to change the focus when using the keyboard.
// SendMessage(hwndMDIClient, WM_MDIACTIVATE, (WORD)(pGroup->hwnd), 0L);

                      CalcGroupScrolls(pGroup->hwnd);
                    }

ExitCase:
		  EndDialog(hDlg, TRUE);
		  break;
		}

	      case IDCANCEL:
MoveDlgExit:
		  EndDialog(hDlg, FALSE);
		  break;

	      default:
		  return(FALSE);
	    }
	  break;

      default:

       	  if (wMsg == wHelpMessage) 
DoHelp:
          {
                DWORD dwSave = dwContext;
                
                dwContext = IDH_MOVEDLG;
		PMHelp(hDlg);
	      	dwContext = dwSave;
		return TRUE;
	  } else
	  	return FALSE;
    }
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  CopyItemDlgProc() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL CopyItemDlgProc(hDlg, wMsg, wParam, lParam)

register HWND	hDlg;
WORD		wMsg;
WORD		wParam;
LONG		lParam;

{
  int		    iSel;
  HWND		    hwndCB;
  register PGROUP   pGroup;
  LPITEMDEF	    lpid;
  LPGROUPDEF	    lpgd;

  hwndCB = GetDlgItem(hDlg, IDD_GROUPS);

  switch (wMsg)
    {
      case WM_INITDIALOG:
        {
          int i=0;

#ifdef JAPAN
	  // put "Move from/Move to" strings to make dialog message right
	  LoadString(hAppInstance, IDS_COPYFROMSTRING, (LPSTR)szTitle, 32);
	  SetDlgItemText(hDlg, 99, szTitle);	// 99 <- "From:"
	  LoadString(hAppInstance, IDS_COPYTOSTRING, (LPSTR)szTitle, 32);
	  SetDlgItemText(hDlg, 100, szTitle);	// 100 <- "To:"
#endif
	  LoadString(hAppInstance, IDS_COPYDLGTITLE, (LPSTR)szTitle, MAXTITLELEN);
	  SetWindowText(hDlg, szTitle);
	  LoadString(hAppInstance, IDS_COPYDLGTITLE1, (LPSTR)szTitle, MAXTITLELEN);
	  SetDlgItemText(hDlg, IDD_MOVETITLE1, szTitle);

	  lpgd = LockGroup(pCurrentGroup->hwnd);

	  if (lpgd == 0L)
	      goto CopyDlgExit;

	  lpid = ITEM(lpgd,pCurrentGroup->pItems->iItem);

	  SetDlgItemText(hDlg, IDD_ITEM, PTR(lpid->pName));
	  SetDlgItemText(hDlg, IDD_GROUP, PTR(lpgd->pName));

	  UnlockGroup(pCurrentGroup->hwnd);

	  pGroup = pFirstGroup;
	  while (pGroup)
	    {
              // Check if the group is read only.
              if (IsReadOnly(pGroup->szPath))
                  pGroup->fRO = TRUE;
              else
                {
                  pGroup->fRO = FALSE;

		  GetWindowText(pGroup->hwnd, (LPSTR)szMessage, MAXGROUPNAMELEN+1);
		  iSel = (int)SendMessage(hwndCB, CB_ADDSTRING, 0, (DWORD)(LPSTR)szMessage);
		  SendMessage(hwndCB, CB_SETITEMDATA, iSel, (DWORD)(LPSTR)pGroup);
                  i++;
		}
	      pGroup = pGroup->pNext;
	    }
	  SendMessage(hwndCB, CB_SETCURSEL, 0, 0L);
          if (i==0)
            {
              // No items in list box - Kill the OK button.
	      EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
            }
	  break;
        }

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
                goto DoHelp;

	      case IDOK:
		{
		  int	    nIndex;

		  /* Get the pointer to the selected group. */
		  nIndex = (int)SendMessage(hwndCB, CB_GETCURSEL, 0, 0L);
		  pGroup = (PGROUP)SendMessage(hwndCB, CB_GETITEMDATA, nIndex, 0L);

                  // Check pointer.
                  if (!pGroup)
                      goto ExitCase;

		  DuplicateItem(pCurrentGroup,pCurrentGroup->pItems,
				pGroup,NULL);
// Don't change focus to destination on a copy, very messy if you have a \
// group maximised and you want to copy a whole bunch of stuff to another
// group using the keyboard.
// SendMessage(hwndMDIClient, WM_MDIACTIVATE, (WORD)(pGroup->hwnd), 0L);

                  // Redo scroll bars for destination.
                  CalcGroupScrolls(pGroup->hwnd);
                  // Redo scroll bars for source.
                  CalcGroupScrolls(pCurrentGroup->hwnd);
                  
ExitCase:
		  EndDialog(hDlg, TRUE);
		  break;
		}

	      case IDCANCEL:
CopyDlgExit:
		  EndDialog(hDlg, FALSE);
		  break;

	      default:
		  return(FALSE);
	    }
	  break;

      default:

       	  if (wMsg == wHelpMessage)
DoHelp:
          {
                DWORD dwSave = dwContext;
                
                dwContext = IDH_COPYDLG;
		PMHelp(hDlg);
	      	dwContext = dwSave;
		return TRUE;
	  } else
		return FALSE;
    }
  return(TRUE);
}


/*
** Enable/Disable the OK Default Push Button and make sure if it's
** enabled that it has the thick border.
*/
void EnableOKButton(HWND hDlg, BOOL bNonEmpty)
{
   EnableWindow(GetDlgItem(hDlg, IDOK), bNonEmpty);
   if (bNonEmpty)
      SendMessage(hDlg, DM_SETDEFID, IDOK, 0L);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  RunDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL RunDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LPARAM lParam)
{
  WORD ret;
  char szFilename[MAXITEMPATHLEN+1];        
  switch (wMsg)
    {
      case WM_INITDIALOG:
	  SendDlgItemMessage(hDlg, IDD_PATH, EM_LIMITTEXT, sizeof(szPathField)-1, 0L);
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

         case IDD_PATH:
		      EnableOKButton(hDlg, (GetDlgItemText(hDlg, IDD_PATH, szPathField, sizeof(szPathField)) > 0));
            break;
                  
	      case IDOK:
		{
                  szFilename[0]='\0';
                  SetCurrentDirectory(szWindowsDirectory);
		  GetDlgItemText(hDlg, IDD_PATH, szPathField, sizeof(szPathField));
                  DoEnvironmentSubst(szPathField, sizeof(szPathField));
                  GetDirectoryFromPath(szPathField, szDirField);
                  if (*szDirField != NULL)
                      {    
                      // Convert path into a .\foo.exe style thing.
                      lstrcpy(szFilename, ".\\");
                      }
                  // Tag the filename and params on to the end of the dot slash.
                  lstrcat(szFilename, GetFilenameFromPath(szPathField));
                  // Stomp on the last-run data to stop this app from
                  // getting the wrong icon. This will stop any app
                  // from getting it's item if launched before this point
                  // but which hasn't got round to asking what it is yet.
                  ResetLastRun();

                  // Stop SaveBits flickering by invalidating the SaveBitsStuff.
                  // You can't just hide the window because it messes up the 
                  // the activation.
                  SetWindowPos(hDlg, 0, 0, 0, 0, 0, SWP_HIDEWINDOW|SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
		  ret = ExecProgram(szFilename,szDirField, IsDlgButtonChecked(hDlg, IDD_LOAD));

		  if (ret)
                      {
		      MyMessageBox(hDlg, IDS_EXECERRTITLE, ret, szPathField, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
                      SetWindowPos(hDlg, 0, 0, 0, 0, 0, SWP_SHOWWINDOW|SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
                      }
		  else
		      EndDialog(hDlg, TRUE);
		  break;

		}
              case IDD_BROWSE:
                {
                  DWORD dwSave = dwContext;
		  char szPathField[MAXITEMPATHLEN+1];
              
		  dwContext = IDH_RUNBROWSEDLG;

		  GetDlgItemText(hDlg,IDD_PATH,szPathField,MAXITEMPATHLEN+1);
		  wParam = GetFileNameFromBrowse(hDlg, szPathField, MAXITEMPATHLEN+1
                    ,NULL, IDS_PROPERTIESPROGS, "exe");

		  dwContext = dwSave;

		    if (wParam)
		      {
		        SetDlgItemText(hDlg, IDD_PATH, szPathField);
	                // Set default button to OK.
        	        PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDOK), TRUE);
		      }
		    break;
		    }


	      case IDCANCEL:
		  EndDialog(hDlg, FALSE);
		  break;

	      default:
		  return(FALSE);
	    }
	  break;

      default:

       	  if (wMsg == wHelpMessage || wMsg == wBrowseMessage) {
DoHelp:
		PMHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
    }
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ExitDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL ExitDlgProc(register HWND hDlg, register WORD wMsg, WORD wParam, LONG lParam)
{
  int	    x, y;
  int	    dx, dy;
  RECT	    rc;

  switch (wMsg)
    {
      case WM_INITDIALOG:
	  /* Center the window on the screen. */
	  GetWindowRect(hDlg, (LPRECT)&rc);
	  dx = rc.right - rc.left;
	  dy = rc.bottom - rc.top;
	  x = (GetSystemMetrics(SM_CXSCREEN) - dx) / 2;
	  y = (GetSystemMetrics(SM_CYSCREEN) - dy) / 2;
	  MoveWindow(hDlg, x, y, dx, dy, TRUE);
	  SetSysModalWindow(hDlg);
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDOK:
		  SetSysModalWindow(NULL);

		  // fall through...

	      case IDCANCEL:
		  EndDialog(hDlg, wParam == IDOK);
		  break;

	      default:
		  return(FALSE);
	    }
	  break;

      default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		PMHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
    }
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ValidatePath() -							    */
/*									    */
/*--------------------------------------------------------------------------*/
BOOL FAR PASCAL ValidatePath(HWND hDlg, 
  PSTR szPath,          // Path to item
  PSTR szExePath,       // Path to associated exe.
  PSTR szDir)           // Path to working directory.
{
  OFSTRUCT	OF;
  register int	cDrive;
  char szTemp[MAXITEMPATHLEN+1];
  BOOL fOK = TRUE;      // If the path or the dir check fail
                        // then don't bother with the assoc check.
  int hFile;

  // Check working directory.
  GetCurrentDirectory(NULL, szTemp);
  // Uppercase the whole thing.
  AnsiUpper(szDir);
  // Oem it.
  AnsiToOem(szDir, szDir);
  // Remove leading spaces.
  RemoveLeadingSpaces(szDir);
  // Allow dir field to be NULL without error.
  if (szDir && *szDir)
    {
      // NB The VPD call is because SCD sometimes returns success even 
      // if the drive is invalid. SCD returns FALSE on success.
      if (!ValidPathDrive(szDir) || SetCurrentDirectory(szDir))
        {
          if (MyMessageBox(hDlg, IDS_BADPATHTITLE, IDS_BADPATHMSG3, NULL, MB_OKCANCEL | MB_DEFBUTTON2 | MB_ICONEXCLAMATION) == IDCANCEL)
	      goto ExitFalse;
          fOK = FALSE;
        }
    }
  // Check if the file exists if there is no associated exe.
  if (fOK && (!szExePath || !*szExePath))
    {
      // Check file exists.
      if ((hFile = OpenFile(szPath,&OF,OF_EXIST)) == -1)
        {
          // File doesn't exist.
          if (MyMessageBox(hDlg, IDS_BADPATHTITLE, IDS_BADPATHMSG, szPath, MB_OKCANCEL | MB_DEFBUTTON2 | MB_ICONEXCLAMATION) == IDCANCEL)
	      goto ExitFalse;
        }
      else
        {
          // Association is bogus.
          if (MyMessageBox(hDlg, IDS_BADPATHTITLE, IDS_BADPATHMSG2, szPath, MB_OKCANCEL | MB_DEFBUTTON2 | MB_ICONEXCLAMATION) == IDCANCEL)
	      goto ExitFalse;
        }
    }

  // Change back to old directory.
  SetCurrentDirectory(szTemp);
  OemToAnsi(szDir, szDir);

  /* Warn people against using removable or remote paths. */

  /* HACK:  Hard code UNC path format.	Yuck. */
  if (szPath[0] == '\\' && szPath[1] == '\\')
      goto VPWarnNet;

  if (szPath[1] != ':' || IsDBCSLeadByte(szPath[0]))
      cDrive = GetCurrentDrive();
  else
      {
      cDrive = (int)(LOWORD((DWORD)AnsiUpper((LPSTR)(DWORD)szPath[0])));
      cDrive = cDrive - (int) 'A';
      }

  if (IsRemovableDrive(cDrive))
    {
      if (MyMessageBox(hDlg, IDS_REMOVEPATHTITLE, IDS_PATHWARNING, NULL, MB_YESNO | MB_ICONEXCLAMATION | MB_DEFBUTTON2) == IDNO)
	  return(FALSE);
      else
	  return(TRUE);
    }

  if (IsRemoteDrive(cDrive))
    {
VPWarnNet:
      if (MyMessageBox(hDlg, IDS_NETPATHTITLE, IDS_PATHWARNING, NULL, MB_YESNO | MB_ICONEXCLAMATION | MB_DEFBUTTON2) == IDNO)
	  return(FALSE);
    }
  return(TRUE);


ExitFalse:
  // Change back to old directory.
  SetCurrentDirectory(szTemp);
  OemToAnsi(szDir, szDir);
  return(FALSE);
}

// Ripped out to save stack space.
BOOL NEAR PASCAL BrowseOK(HWND hWnd)
    {
    DWORD dwSave = dwContext;
    char szPathField[MAXITEMPATHLEN+1];
    BOOL ret;

    dwContext = IDH_ICONBROWSEDLG;
    GetDlgItemText(hWnd,IDD_NAME,szPathField,sizeof(szPathField));
    if (GetFileNameFromBrowse(hWnd, szPathField, sizeof(szPathField),
        NULL, IDS_CHNGICONPROGS, "ico"))
        {
        SetDlgItemText(hWnd, IDD_NAME, szPathField);
        // Set default button to OK.
        PostMessage(hWnd, WM_NEXTDLGCTL, GetDlgItem(hWnd, IDOK), TRUE);
        ret = TRUE;              
	}
    else
        ret = FALSE;
    
    dwContext = dwSave;
    return ret;
    }

// Checks if the file exists, if it doesn't it tries tagging on .exe and
// if that fails it reports an error. The given path is environment expanded.
// If it needs to put up an error box, it changes the cursor back.
// Path s assumed to be MAXITEMPATHLEN long.
// The main reason for moving this out of the DlgProc was because we're
// running out of stack space on the call to the comm dlg.
BOOL NEAR PASCAL IconFileExists(HWND hWnd, HCURSOR hCur, PSTR szPath)
    {
    char   szExtended[MAXITEMPATHLEN+1];  // Path with .exe if needed.
    BOOL   ret = TRUE;    
    OFSTRUCT of;
    HCURSOR hCursor;

    // Check Files existance.
    DoEnvironmentSubst(szPath, MAXITEMPATHLEN+1);
    StripArgs(szPath);
    lstrcpy(szExtended, szPath);

    if (!IsROMModule(szPath,FALSE))
    if (OpenFile(szPath, &of, OF_EXIST) == -1 && of.nErrCode != 0x20)
        {
        // Try adding on .exe
        TagExtension(szExtended, MAXITEMPATHLEN+1);
	if (!IsROMModule(szExtended,FALSE))
            if (OpenFile(szExtended, &of, OF_EXIST) == -1 && of.nErrCode != 0x20)
                {
    	        ShowCursor(FALSE);
    	        hCursor = SetCursor(hCur);
                // File doesn't exist,tidier if we report the error with the
                // unextended path only.
    	        MyMessageBox(hWnd, IDS_NOICONSTITLE, IDS_BADPATHMSG, 
                    szPath, MB_OK | MB_ICONEXCLAMATION);
                ret = FALSE;
    	        ShowCursor(TRUE);
    	        SetCursor(hCursor);
                }
            else  
                lstrcpy(szPath, szExtended);
        else  
            lstrcpy(szPath, szExtended);
        }
    return ret;
    }
       
/*--------------------------------------------------------------------------*/
/*									    */
/*  IconDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* NOTE: Returns Icon's path in 'szIconPath' and number in 'iDlgIcon'.
 *
 *	 INPUT:
 *	 'szIconPath' has the default icon's path.
 *	 'iDlgIcon' is set to the default icon's number.
 *
 *	 'szMessage' is used as a temporary variable.
 *	 'szPathField' is used as a temporary variable.
 *
 *	 OUTPUT:
 *	 'szIconPath' contains the icon's path.
 *	 'iDlgIcon' contains the icon's number.
 */

LONG FAR PASCAL IconDlgProc(hDlg, wMsg, wParam, lParam)

register HWND	hDlg;
register WORD	wMsg;
WORD		wParam;
LONG		lParam;

{
  HICON  hTempIcon;
  HANDLE hIconList;
  HICON  FAR *rgIcons;
  int	 iTempIcon;
  int	 cIcons;
  
  switch (wMsg)
    {
      case WM_INITDIALOG:
	{
	  RECT	 rc;
	  WORD	 cy;
          char   szExpanded[MAXITEMPATHLEN+1];

          // All this first pass stuff is so that the first time something
          // bogus happens (file not found, no icons) we give the user 
          // a list of icons from progman.
//          DBG(("pm.idp: Setting first pass.\n\r"));
          fFirstPass = TRUE;

	  SetDlgItemText(hDlg, IDD_NAME, (LPSTR)szIconPath);
	  SendDlgItemMessage(hDlg, IDD_NAME, EM_LIMITTEXT, MAXITEMPATHLEN, 0L);

	  SendDlgItemMessage(hDlg,IDD_ICON,LB_SETCOLUMNWIDTH,
			    GetSystemMetrics(SM_CXICON) + 12,0L);

	  wParam = GetDlgItem(hDlg,IDD_ICON);

	  /* compute the height of the listbox based on icon dimensions
	   */
	  GetClientRect(wParam,&rc);

	  cy = GetSystemMetrics(SM_CYICON)
		    + GetSystemMetrics(SM_CYHSCROLL)
		    + GetSystemMetrics(SM_CYBORDER)
		    + 4;

	  SetWindowPos(wParam, NULL,0,0,
		       rc.right,cy,SWP_NOMOVE|SWP_NOZORDER);

	  cy = rc.bottom - cy;

	  GetWindowRect(hDlg,&rc);
	  rc.bottom -= rc.top;
	  rc.right -= rc.left;
	  rc.bottom = rc.bottom - cy;

	  SetWindowPos(hDlg,NULL,0,0,rc.right,rc.bottom,SWP_NOMOVE);

	  wParam = iDlgIcon;            

PutIconsInList:
	  GetDlgItemText(hDlg, IDD_NAME, (LPSTR)szPathField, sizeof(szPathField));
        
	  wParam = SetCursor(LoadCursor(NULL,IDC_WAIT));
	  ShowCursor(TRUE);
	  SendDlgItemMessage(hDlg,IDD_ICON,LB_RESETCONTENT,0,0L);

          lstrcpy(szExpanded, szPathField);
          if (!IconFileExists(hDlg, wParam, szExpanded))
            {
              if (fFirstPass)
                {
                  // Icon File doesn't exist, use progman
                  fFirstPass = FALSE;  // Only do this bit once.
                  GetModuleFileName(hAppInstance, (LPSTR)szPathField, sizeof(szPathField)); 
	          SetDlgItemText(hDlg, IDD_NAME, (LPSTR)szPathField);
                  lstrcpy(szExpanded, szPathField);
                }
              else
                {
                  ShowCursor(FALSE);
                  SetCursor(wParam);
                  break;
                }
            }    
              
          cIcons = ExtractIcon(hAppInstance, szExpanded, -1);

	  if (!cIcons)
	    {
              if (fFirstPass)
                {
                  fFirstPass = FALSE;  // Only do this bit once.
//                  DBG(("pm.idp: First pass.\n\r"));
	          ShowCursor(FALSE);
	          SetCursor(wParam);
	          MyMessageBox(hDlg, IDS_NOICONSTITLE, IDS_NOICONSMSG1, NULL, MB_OK | MB_ICONEXCLAMATION);
                  // No icons here - change the path do somewhere where we
                  // know there are icons.
                  // Get the path to progman.
                  GetModuleFileName(hAppInstance, (LPSTR)szPathField, sizeof(szPathField)); 
	          SetDlgItemText(hDlg, IDD_NAME, (LPSTR)szPathField);
                  goto PutIconsInList;
                }

	      ShowCursor(FALSE);
	      SetCursor(wParam);
	      MyMessageBox(hDlg, IDS_NOICONSTITLE, IDS_NOICONSMSG, NULL, MB_OK | MB_ICONEXCLAMATION);
	      break;
	    }

	  SendDlgItemMessage(hDlg,IDD_ICON,WM_SETREDRAW,FALSE,0L);

#ifdef ROM
          // REVIEW This is slow!!!
	  for (iTempIcon = 0; iTempIcon < cIcons; iTempIcon++)
	    {
	      hTempIcon = ExtractIcon(hAppInstance, szExpanded, iTempIcon);
	      if (hTempIcon > 32)
		  SendDlgItemMessage(hDlg,IDD_ICON,LB_ADDSTRING,0,
				     (LONG)hTempIcon);
	    }
#else
          // This is faster...
          // Get shell.dll to return a list of icons. 
          hIconList = InternalExtractIcon(hAppInstance, szExpanded, 0, cIcons);
          if (!hIconList)   
            {
              DBG(("pm.idp: Icon extraction failure.\n\r"));
            }
          rgIcons = (HICON FAR *) GlobalLock(hIconList);
          if (!rgIcons)
            {
              DBG(("pm.idp: Lock failure.\n\r"));
            }
	  for (iTempIcon = 0; iTempIcon < cIcons; iTempIcon++)
	    {
	      hTempIcon = rgIcons[iTempIcon];
// REVIEW Is this bogus ???
//	      if (hTempIcon > 32)
	          SendDlgItemMessage(hDlg,IDD_ICON,LB_ADDSTRING,0,
	              (LONG)hTempIcon);
	    }
          GlobalUnlock(hIconList);
          GlobalFree(hIconList);

#endif
	  if (SendDlgItemMessage(hDlg,IDD_ICON,LB_SETCURSEL,iDlgIcon,0L)
	      == LB_ERR)
	    {
	      // select the first.
	      SendDlgItemMessage(hDlg,IDD_ICON,LB_SETCURSEL,0,0L);
	    }

	  SendDlgItemMessage(hDlg,IDD_ICON,WM_SETREDRAW,TRUE,0L);
	  InvalidateRect(GetDlgItem(hDlg,IDD_ICON),NULL,TRUE);

	  ShowCursor(FALSE);
	  SetCursor(wParam);
	  break;
	}

      case WM_DRAWITEM:
	  #define lpdi ((DRAWITEMSTRUCT FAR *)lParam)

	  InflateRect(&lpdi->rcItem,-4,0);

	  if (lpdi->itemState & ODS_SELECTED)
	      SetBkColor(lpdi->hDC,GetSysColor(COLOR_HIGHLIGHT));
	  else
	      SetBkColor(lpdi->hDC,GetSysColor(COLOR_WINDOW));

	  /* repaint the selection state
	   */
	  ExtTextOut(lpdi->hDC,0,0,ETO_OPAQUE,&lpdi->rcItem,NULL,0,NULL);

	  /* draw the icon
	   */
	  if ((int)lpdi->itemID >= 0)
	      DrawIcon(lpdi->hDC,
		       lpdi->rcItem.left+2,
		       lpdi->rcItem.top+2,
		       LOWORD(lpdi->itemData));
#ifdef DEBUG
	  else
	    {
	      char szBuf[80];

	      wsprintf(szBuf, "ProgMan: itemID = %d\r\n", lpdi->itemID);
	      OutputDebugString(szBuf);
	    }
#endif

	  /* if it has the focus, draw the focus
	   */
	  if (lpdi->itemState & ODS_FOCUS)
	      DrawFocusRect(lpdi->hDC,&lpdi->rcItem);

	  #undef lpdi
	  break;

      case WM_MEASUREITEM:
	  #define lpmi ((MEASUREITEMSTRUCT FAR *)lParam)

	  lpmi->itemWidth = GetSystemMetrics(SM_CXICON) + 12;
	  lpmi->itemHeight = GetSystemMetrics(SM_CYICON) + 4;

	  #undef lpmi
	  break;

      case WM_DELETEITEM:
	  #define lpdi ((DELETEITEMSTRUCT FAR *)lParam)

	  DestroyIcon(LOWORD(lpdi->itemData));

	  #undef lpdi
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDD_BROWSE:
	      	  {
                  if (BrowseOK(hDlg))
                      goto PutIconsInList;
                  else
                      break;
                  }

	      case IDD_NAME:
		  GetDlgItemText(hDlg, IDD_NAME, (LPSTR)szMessage, MAXITEMPATHLEN+1);
		  SpiffUp(szMessage, TRUE);

		  /* Did any thing change since we hit 'Next' last? */
		  if (lstrcmpi(szMessage, szPathField))
		    {
		      SendDlgItemMessage(hDlg,IDD_ICON,LB_SETCURSEL,-1,0);
		    }
		  break;

	      case IDD_ICON:
		  GetDlgItemText(hDlg, IDD_NAME, (LPSTR)szMessage, MAXITEMPATHLEN+1);

		  /* Did any thing change since we hit 'Next' last? */
		  if (lstrcmpi(szMessage, szPathField))
		    {
		      lstrcpy(szPathField, szMessage);
		      wParam = 0;
		      goto PutIconsInList;
		    }

		  if (HIWORD(lParam) != LBN_DBLCLK)
		      break;
		  /*** FALL THRU on double click ***/

	      case IDOK:
		  GetDlgItemText(hDlg, IDD_NAME, szMessage, MAXITEMPATHLEN+1);
                
//                  DBG(("pm.idp: Comparing %s and %s\n\r", (LPSTR)szMessage, (LPSTR) szPathField));

		  /* Did any thing change ? */
		  if (lstrcmpi(szMessage, szPathField))
		    {
		      lstrcpy(szPathField, szMessage);
		      wParam = 0;
		      goto PutIconsInList;
		    }
		  else
		    {
		      iTempIcon = (WORD)SendDlgItemMessage(hDlg,IDD_ICON,
						      LB_GETCURSEL,0,0L);
		      if (iTempIcon < 0)
                         iTempIcon = 0;

// This causes a FU with paths with params, they should just be ignored.
#if 0
			{
			  wParam = 0;
			  goto PutIconsInList;
			}
#endif
		    }

		  iDlgIcon = iTempIcon;
		  lstrcpy(szIconPath, szPathField);

		  EndDialog(hDlg, TRUE);
		  break;

	      case IDCANCEL:
		  EndDialog(hDlg, FALSE);
		  break;

	      default:
		  return(FALSE);
	    }
	  break;

      default:


       	  if (wMsg == wHelpMessage || wMsg == wBrowseMessage) {
DoHelp:
		PMHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
    }
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetCurrentIcon() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void near pascal GetRidOfIcon()
{
    if (hDlgIcon)
	DestroyIcon(hDlgIcon);
    hDlgIcon = NULL;
}

HICON NEAR PASCAL GetCurrentIcon()

{
  char szExpanded[MAXITEMPATHLEN+1];

  if (hDlgIcon)
      DestroyIcon(hDlgIcon);

  lstrcpy(szExpanded, szIconPath);
  DoEnvironmentSubst(szExpanded, sizeof(szExpanded));
  StripArgs(szExpanded);
  TagExtension(szExpanded, sizeof(szExpanded));

  hDlgIcon = ExtractIcon(hAppInstance, szExpanded, iDlgIcon);

  if (hDlgIcon == 0)
      hDlgIcon = CopyIcon(hAppInstance, hItemIcon);
  else if (hDlgIcon == 1)
    {
      iDlgIcon = 1;
      GetModuleFileName(hAppInstance, szExpanded, sizeof(szExpanded));
      hDlgIcon = ExtractIcon(hAppInstance, szExpanded, iDlgIcon);
    }

  return(hDlgIcon);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  IsHotKeyInUse() - Return of TRUE means no-dup or user says OK anyway.   */
/*      fNewItem is TRUE if your about to create a new item, FALSE if your  */
/*      just editing an old one.
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL CheckHotKeyInUse(WORD wHotKey, BOOL fNewItem)
{
    PGROUP pGroup;
    PITEM pItem;
    LPGROUPDEF lpgd;
    LPITEMDEF lpid;
    char szTemp1[64];
    char szTemp2[MAXMESSAGELEN+1];
    int ret;
  
    for (pGroup = pFirstGroup; pGroup; pGroup = pGroup->pNext)
      {
	for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
	  {

            // If we're editing an existing item in then ignore the one
            // we're editing (the first item in the current group).
            if (!fNewItem && pGroup == pCurrentGroup && pItem == pCurrentGroup->pItems)
		continue;

	    if (wHotKey && (wHotKey == GroupFlag(pGroup,pItem,ID_HOTKEY)))
		goto Duplicate;
	  }
      }

    return TRUE;

Duplicate:
    lpgd = LockGroup(pGroup->hwnd);
    if (!HIWORD(lpgd))
      return TRUE;      // Crash out without error.

    lpid = ITEM(lpgd, pItem->iItem);
 
    if (!LoadString(hAppInstance,IDS_ITEMINGROUP,szTemp1,sizeof(szTemp1)))
      return TRUE;     

    wsprintf(szTemp2, szTemp1, PTR(lpid->pName),  PTR(lpgd->pName));
    ret = MyMessageBox(hwndProgman,
        IDS_DUPHOTKEYTTL, IDS_DUPHOTKEYMSG, szTemp2,
        MB_OKCANCEL|MB_DEFBUTTON2|MB_ICONEXCLAMATION);
    UnlockGroup(pGroup->hwnd);
    if (ret == IDOK)
        return TRUE;
    else
        return FALSE;
}

/* Convert to OEM and back again on EN_CHANGE messages.  Note that we will
 * only do the SetWindowText if the conversion does anything, so we should
 * only enter here at most twice for each converted char (unless OEM and
 * ANSI conversion are completely messed up).
 */
void NEAR PASCAL DoOemConversion(HWND hEdit)
{
  char szText[MAXITEMNAMELEN+1];
  char szTemp[MAXITEMNAMELEN+1];
  DWORD dwPos;

#ifdef DEBUG
  OutputDebugString("PROGMAN: Got EN_CHANGE ... ");
#endif

  GetWindowText(hEdit, szText, sizeof(szText)-1);
  AnsiToOem(szText, szTemp);
  OemToAnsi(szTemp, szTemp);

  if (lstrcmp(szText, szTemp))
    {
#ifdef DEBUG
      OutputDebugString("Doing OEM conversion\r\n");
#endif
      dwPos = SendMessage(hEdit, EM_GETSEL, 0, 0L);
      SetWindowText(hEdit, szTemp);
      SendMessage(hEdit, EM_SETSEL, 0, dwPos);
    }
#ifdef DEBUG
  else
      OutputDebugString("No OEM conversion necessary\r\n");
#endif
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  NewItemDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* NOTE:
 *	 'szIconPath' has the icon's path.
 *	 'iDlgIcon' is set to the icon's number.
 *
 *	 'szNameField' is used as a temporary variable.
 *	 'szPathField' is used as a temporary variable.
 */

LONG FAR PASCAL NewItemDlgProc(hDlg, wMsg, wParam, lParam)

register HWND	hDlg;
register WORD	wMsg;
WORD		wParam;
LONG		lParam;

{
  switch (wMsg)
    {
      case WM_INITDIALOG:
          if (GroupFull(pCurrentGroup))
              {
              EndDialog(hDlg, FALSE);
	      break;                              
              }

	  SendDlgItemMessage(hDlg, IDD_NAME, EM_LIMITTEXT, MAXITEMNAMELEN, 0L);
	  SendDlgItemMessage(hDlg, IDD_COMMAND, EM_LIMITTEXT, MAXITEMPATHLEN, 0L);
	  SendDlgItemMessage(hDlg, IDD_DIR, EM_LIMITTEXT, MAXITEMPATHLEN, 0L);
	  szIconPath[0] = NULL;
	  iDlgIcon = 0;
	  EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
	  EnableWindow(GetDlgItem(hDlg, IDD_ICON), FALSE);
	  break;

      case WM_COMMAND:
	{
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDD_NAME:
		if (HIWORD(lParam) == EN_UPDATE)
		    DoOemConversion(LOWORD(lParam));
		break;

	      case IDD_COMMAND:
		{
		  BOOL	bDoit;

		  if (HIWORD(lParam) != EN_UPDATE)
		      break;

		  bDoit = (GetDlgItemText(hDlg, IDD_COMMAND, szPathField, MAXITEMPATHLEN+1) > 0);
        EnableOKButton(hDlg, bDoit);
		  EnableWindow(GetDlgItem(hDlg, IDD_ICON), bDoit);
		  break;
		}

	      case IDD_BROWSE:
		{
		  DWORD dwSave = dwContext;
		  char szPathField[MAXITEMPATHLEN+1];

		  dwContext = IDH_PROPBROWSEDLG;
		  GetDlgItemText(hDlg, IDD_COMMAND, szPathField, MAXITEMPATHLEN+1);
              	  GetDlgItemText(hDlg, IDD_DIR, szDirField, MAXITEMPATHLEN+1);
		  // Get PathField using browser dlg.
		  if (GetFileNameFromBrowse(hDlg, szPathField, MAXITEMPATHLEN+1
                    ,szDirField, IDS_PROPERTIESPROGS, "exe"))
		    {
		      // OK.
		      SetDlgItemText(hDlg, IDD_COMMAND, szPathField);
		      EnableWindow(GetDlgItem(hDlg, IDOK), TRUE);
		      EnableWindow(GetDlgItem(hDlg, IDD_ICON), TRUE);
	              // Set default button to OK.
        	      PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDOK), TRUE);

		    }
		  dwContext = dwSave;
		}
		break;



	      case IDD_ICON:
                {
                  // We can't just use the CL for the icon path and leave
                  // it up to the iconpath routines to sort out the mess
                  // because they can't do a FindExe. If they did paths
                  // to .ico files would all end up with PBrush's ico.
                
              	  char szTempField[MAXITEMPATHLEN+1];

		  GetDlgItemText(hDlg, IDD_COMMAND, szPathField, MAXITEMPATHLEN+1);
		  GetDlgItemText(hDlg, IDD_DIR, szDirField, MAXITEMPATHLEN+1);
		  SpiffUp(szPathField, FALSE);

                  // Expand env variables.
                  DoEnvironmentSubst(szPathField, MAXITEMPATHLEN+1)
                    && DoEnvironmentSubst(szDirField, MAXITEMPATHLEN+1);

                  // Get a full path to the icon.
                  StripArgs(szPathField);
		  FindExecutable(szPathField, szDirField, szTempField);

		  /* Discard the old Icon Path. */
		  lstrcpy(szIconPath, szTempField);
		  iDlgIcon = 0;

                  if (!*szIconPath)
                      {
                      // Icon path is invalid, use the path to the exe.
                      // (NB Not just the ordinary command line)
                      lstrcpy(szIconPath, szTempField);
                      iDlgIcon = 0;
                      StripArgs(szIconPath);
                      }

		  if (MyDialogBox(ICONDLG, hDlg, (FARPROC)IconDlgProc))
                      {
		      GetCurrentIcon();
//                    SetDlgItemText(hDlg,IDD_CURICON,(LPSTR)(DWORD)hDlgIcon);
                      SendDlgItemMessage(hDlg, IDD_CURICON, STM_SETICON, hDlgIcon, 0L);
                      }
		  break;
                }

	      case IDOK:
            	{
              	WORD hk;
              	char szHackField[MAXITEMPATHLEN+1];

              	hk = (WORD) SendDlgItemMessage(hDlg, IDD_HOTKEY, WM_GETHOTKEY,0,0L);

              	if (!CheckHotKeyInUse(hk, TRUE))
                  break;

              	GetDlgItemText(hDlg, IDD_COMMAND, szPathField, MAXITEMPATHLEN+1);
              	GetDlgItemText(hDlg, IDD_DIR, szDirField, MAXITEMPATHLEN+1);

//              SpiffUp(szDirField, TRUE);
//              SpiffUp(szPathField, FALSE);

                // Expand env variables.
                DoEnvironmentSubst(szPathField, MAXITEMPATHLEN+1);
                DoEnvironmentSubst(szDirField, MAXITEMPATHLEN+1);

                // Now remove the arguments from the command line.
                StripArgs(szPathField);

              	FindExecutable(szPathField,szDirField,szHackField);

              	if (!ValidatePath(hDlg, szPathField, szHackField, szDirField))
		        	break;

                // Special case DOS apps.
                HandleDosApps(szHackField);

              	// Get the original command line with arguments.
              	GetDlgItemText(hDlg, IDD_COMMAND, szPathField, MAXITEMPATHLEN+1);
              	// Get original (unexpanded) directory.
                GetDlgItemText(hDlg, IDD_DIR, szDirField, MAXITEMPATHLEN+1);
                // If the user hasn't supplied a description then build one.
              	GetDlgItemText(hDlg, IDD_NAME, szNameField, MAXITEMNAMELEN+1);

		GetStuffFromPIF(szPathField, szNameField, szDirField);

              	if (szNameField[0] == '\0')
                    {
                    BuildDescription(szNameField, szPathField);
                    }
                // If the user hasn't provided an icon path then provide one.
              	if (szIconPath[0] == NULL)
                    {
                    // Use the path to the associated exe.
                    lstrcpy(szIconPath, szHackField);
                    StripArgs(szIconPath);
                    iDlgIcon = 0;
                    }

                // If there's no default directory then add one.
                if (!*szDirField)
                    {
		    GetDirectoryFromPath(szPathField, szDirField);
                    }
                
                

                // Create new item using ANSI strings.          	
                CreateNewItem(pCurrentGroup->hwnd,
                	szNameField, szPathField,
                	szIconPath, szDirField,
                	hk, IsDlgButtonChecked(hDlg, IDD_LOAD),
                	iDlgIcon, NULL, NULL, TRUE);

            	}
		
                if ((bAutoArrange) && (!bAutoArranging))
                    ArrangeItems(pCurrentGroup->hwnd);
                else if (!bAutoArranging)
                    CalcGroupScrolls(pCurrentGroup->hwnd);

		// fall through...

	      case IDCANCEL:
		  EndDialog(hDlg, wParam == IDOK);
		  GetRidOfIcon();
		  break;                              

	      default:
		  return(FALSE);
	    }
	  break;
	}

      default:

       	  if (wMsg == wHelpMessage || wMsg == wBrowseMessage) {
DoHelp:
		PMHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
    }
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  NewGroupDlgProc() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL NewGroupDlgProc(hDlg, wMsg, wParam, lParam)

register HWND	hDlg;
register WORD	wMsg;
WORD		wParam;
LONG		lParam;

{
  BOOL bDoit;
  WORD wStatus;

  switch (wMsg)
    {
      case WM_INITDIALOG:
	  SendDlgItemMessage(hDlg, IDD_NAME, EM_LIMITTEXT, MAXGROUPNAMELEN, 0L);
	  SendDlgItemMessage(hDlg, IDD_PATH, EM_LIMITTEXT, MAXITEMPATHLEN, 0L);
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
              HCURSOR hCursor;
	      
              case IDD_NAME:
              case IDD_PATH:
                  // Allow OK if either of the two fields have anything in them.
                  bDoit = (GetDlgItemText(hDlg, IDD_NAME, szPathField, sizeof(szPathField)) > 0);
                  bDoit |= (GetDlgItemText(hDlg, IDD_PATH, szPathField, sizeof(szPathField)) > 0);
                  EnableOKButton(hDlg, bDoit);
		  break;

	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDOK:
		  GetDlgItemText(hDlg, IDD_NAME, szNameField, MAXITEMNAMELEN+1);
		  GetDlgItemText(hDlg, IDD_PATH, szPathField, MAXITEMPATHLEN+1);
                  hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
                  ShowCursor(TRUE);

		  wStatus = CreateNewGroup(szPathField, szNameField);
                  
                  ShowCursor(FALSE);
                  SetCursor(hCursor);

		  if (wStatus)
                      EndDialog(hDlg, TRUE);

		  break;

	      case IDCANCEL:
		  EndDialog(hDlg, FALSE);
		  break;

	      default:
		  return(FALSE);
	    }
	  break;

      default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		PMHelp(hDlg);

		return TRUE;
	  } else
	  	return FALSE;
    }
  return(TRUE);
}


// Save some stack space.
BOOL NEAR PASCAL EditBrowseOK(HWND hDlg)
    {
    DWORD dwSave = dwContext;
    char szPathField[MAXITEMPATHLEN+1];
    BOOL ret;

    dwContext = IDH_PROPBROWSEDLG;
    GetDlgItemText(hDlg, IDD_COMMAND, szPathField, MAXITEMPATHLEN+1);
    GetDlgItemText(hDlg, IDD_DIR, szDirField, MAXITEMPATHLEN+1);
    // Get PathField using browser dlg.
    if (GetFileNameFromBrowse(hDlg, szPathField, MAXITEMPATHLEN+1
        ,szDirField, IDS_PROPERTIESPROGS, "exe"))
        {
	// OK.
	SetDlgItemText(hDlg, IDD_COMMAND, szPathField);
	EnableWindow(GetDlgItem(hDlg, IDOK), TRUE);
	EnableWindow(GetDlgItem(hDlg, IDD_ICON), TRUE);
	// Set default button to OK.
        PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDOK), TRUE);
        ret = TRUE;
	}         
    else 
        ret = FALSE;
    dwContext = dwSave;
    return ret;
    }

/*--------------------------------------------------------------------------*/
/*									    */
/*  EditItemDlgProc() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

/* NOTE:
 *	 'szIconPath' has the icon's path.
 *	 'iDlgIcon' is set to the icon's number.
 *
 *	 'szNameField' is used as a temporary variable.
 *	 'szPathField' is used as a temporary variable.
 */

LONG FAR PASCAL EditItemDlgProc(hDlg, wMsg, wParam, lParam)

register HWND	hDlg;
WORD		wMsg;
WORD		wParam;
LONG		lParam;

{
  LPITEMDEF lpid;
  char	szTempField[MAXITEMPATHLEN+1];

  switch (wMsg)
    {
      case WM_INITDIALOG:
	  /* Get current item information. */
	  lpid = LockItem(pCurrentGroup,pCurrentGroup->pItems);
	  if (lpid == 0L)
	      goto EditDlgExit;
          fNewIcon = FALSE;

	  SendDlgItemMessage(hDlg, IDD_NAME, EM_LIMITTEXT, MAXITEMNAMELEN, 0L);
	  SetDlgItemText(hDlg, IDD_NAME, PTR(lpid->pName));

	  GetItemCommand(pCurrentGroup,pCurrentGroup->pItems,szPathField,szDirField);

          // Keep a copy of what the old item was refering to.
          // A full expanded OEM path to the executable 
          DoEnvironmentSubst(szPathField, MAXITEMPATHLEN+1);
          DoEnvironmentSubst(szDirField, MAXITEMPATHLEN+1);
          StripArgs(szPathField);
	  FindExecutable(szPathField, szDirField, szNameField);

          // Re-get the fields so that the dlg is initialised with
          // the environment viriables intact.
	  GetItemCommand(pCurrentGroup,pCurrentGroup->pItems,szPathField,szDirField);

	  SendDlgItemMessage(hDlg, IDD_COMMAND, EM_LIMITTEXT, MAXITEMPATHLEN, 0L);
	  SetDlgItemText(hDlg, IDD_COMMAND, szPathField);

	  SendDlgItemMessage(hDlg, IDD_DIR, EM_LIMITTEXT, MAXITEMPATHLEN, 0L);
	  SetDlgItemText(hDlg, IDD_DIR, szDirField);

	  lstrcpy(szIconPath, PTR(lpid->pIconPath));
	  iDlgIcon = lpid->iIcon;

	  if (GroupFlag(pCurrentGroup,pCurrentGroup->pItems,ID_MINIMIZE))
	      CheckDlgButton(hDlg, IDD_LOAD, TRUE);

	  SendDlgItemMessage(hDlg,IDD_HOTKEY,WM_SETHOTKEY,
	      GroupFlag(pCurrentGroup,pCurrentGroup->pItems,ID_HOTKEY),0L);

	  UnlockGroup(pCurrentGroup->hwnd);
	  GetCurrentIcon();	// use szIconPath from above
//	  SetDlgItemText(hDlg,IDD_CURICON,(LPSTR)(DWORD)hDlgIcon);
          SendDlgItemMessage(hDlg, IDD_CURICON, STM_SETICON, hDlgIcon, 0L);

	  if (pCurrentGroup->fRO || wEditLevel >= 4)
	    {
	      // if readonly, we can only view...
	      EnableWindow(GetDlgItem(hDlg,IDOK), FALSE);
	      EnableWindow(GetDlgItem(hDlg,IDD_ICON), FALSE);
	      EnableWindow(GetDlgItem(hDlg,IDD_HOTKEY), FALSE);
	      EnableWindow(GetDlgItem(hDlg,IDD_NAME), FALSE);
	      EnableWindow(GetDlgItem(hDlg,IDD_DIR), FALSE);
	      EnableWindow(GetDlgItem(hDlg,IDD_LOAD), FALSE);
	      EnableWindow(GetDlgItem(hDlg,IDD_COMMAND), FALSE);
	      EnableWindow(GetDlgItem(hDlg,IDD_BROWSE), FALSE);
	    }
	  else if (wEditLevel == 3)
	    {
	      EnableWindow(GetDlgItem(hDlg,IDD_COMMAND), FALSE);
	      EnableWindow(GetDlgItem(hDlg,IDD_BROWSE), FALSE);
	    }
	  break;

      case WM_COMMAND:
	{
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDD_NAME:
		if (HIWORD(lParam) == EN_UPDATE)
		    DoOemConversion(LOWORD(lParam));
		break;

	      case IDD_COMMAND:
		{
		  BOOL	bDoit;

		  if (HIWORD(lParam) != EN_UPDATE)
		      break;

		  bDoit = (GetDlgItemText(hDlg, IDD_COMMAND, szPathField, MAXITEMPATHLEN+1) > 0);
		  EnableOKButton(hDlg, bDoit);
		  EnableWindow(GetDlgItem(hDlg, IDD_ICON), bDoit);
		  break;
		}

	      case IDD_BROWSE:
                EditBrowseOK(hDlg);
                break;

	      case IDD_ICON:
		{
		  LPITEMDEF lpid;

		  if (!GetDlgItemText(hDlg, IDD_COMMAND, szPathField, MAXITEMPATHLEN+1))
		      break;
		  GetDlgItemText(hDlg, IDD_DIR, szDirField, MAXITEMPATHLEN+1);

                  // Expand env variables.
                  DoEnvironmentSubst(szPathField, MAXITEMPATHLEN+1)
                    && DoEnvironmentSubst(szDirField, MAXITEMPATHLEN+1);

                  // Get a full path to the icon.
                  StripArgs(szPathField);
		  FindExecutable(szPathField, szDirField, szTempField);

                  // If the icon path hasn't been explicitly set then 
                  // use a default one.
                  if (!fNewIcon)
                    {
		      /* Has the items path been changed? */
		      if (lstrcmpi(szNameField, szTempField))
		        {
		          // Yup, it's changed, replace the old icon path 
                          // with the path to the new exe. 
                          lstrcpy(szIconPath, szTempField);
		          iDlgIcon = 0;
		        }
                      else
                        {
                          // The path hasn't changed so use the old icon path.
                          lpid = LockItem(pCurrentGroup,pCurrentGroup->pItems);
		          if (lpid == 0L)
		              goto EditDlgExit;
                          lstrcpy(szIconPath, PTR(lpid->pIconPath));
		          UnlockGroup(pCurrentGroup->hwnd);
                        }
                    }

                  // Check we have a default icon.
                  if (!*szIconPath)
                      {
                      // Invalid path, use the executable's path.
                      // (Env Expanded).
                      lstrcpy(szIconPath, szPathField);
                      }
                  
                  // Save the current icon.
                  lstrcpy(szTempField, szIconPath);

                  // Get the new icon.
		  if (MyDialogBox(ICONDLG, hDlg, (FARPROC)IconDlgProc))
                    {
                      // Icon has been explicitly set.
                      // (This is so they can change the icon first and then
                      //  the exe path without stomping on their icon path).
                      fNewIcon = TRUE;
                      // Set default button to OK.
                      PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDOK), TRUE);
		      GetCurrentIcon();
//		      SetDlgItemText(hDlg,IDD_CURICON,(LPSTR)(DWORD)hDlgIcon);
                      SendDlgItemMessage(hDlg, IDD_CURICON, STM_SETICON, hDlgIcon, 0L);
                    }
                  else
                    {
                      // They hit cancel, get the old path back.
//                    lstrcpy(szIconPath, szTempField);
                    }
		  break;
		}

	      case IDOK:
		{
		  RECT	rc;
		  WORD	hk;
                  BOOL  bARTmp; //AutoArrangeFlag

		  hk = (WORD) SendDlgItemMessage(hDlg,IDD_HOTKEY,
					  WM_GETHOTKEY,0,0L);

		  if (!CheckHotKeyInUse(hk, FALSE))
		      break;

		  /* Get the non-parm part of the new command line. */
		  GetDlgItemText(hDlg, IDD_COMMAND, szPathField, MAXITEMPATHLEN+1);
		  GetDlgItemText(hDlg, IDD_DIR, szDirField, MAXITEMPATHLEN+1);
		  SpiffUp(szPathField, FALSE);

                  // Expand env variables.
                  DoEnvironmentSubst(szPathField, MAXITEMPATHLEN+1)
                    && DoEnvironmentSubst(szDirField, MAXITEMPATHLEN+1);

              	  // Remove arguments before validating path.
              	  StripArgs(szPathField);
		  FindExecutable(szPathField, szDirField, szTempField);

		  if (!ValidatePath(hDlg, szPathField, szTempField, szDirField))
		      break;

		  EndDialog(hDlg, TRUE);

                  // If the item refers to a different exe then we need
                  // to update a few things.
		  if (lstrcmpi(szNameField, szTempField))
                    {
                      // Things have changed.
                      if (!fNewIcon)
                        {
                          // The icon hasn't been expicitely set.
                          // So use the new exe path for the icon.
                          lstrcpy(szIconPath, szTempField);
                          StripArgs(szIconPath);
                          iDlgIcon = 0;
                        }
                      // Check if the new thing is a DOS app.
                      HandleDosApps(szTempField);
                    }
                        
		  CopyRect(&rc, &pCurrentGroup->pItems->rcIcon);

              	  // Get the original command line with arguments.
              	  GetDlgItemText(hDlg, IDD_COMMAND, szPathField, MAXITEMPATHLEN+1);
              	  // Get original (unexpanded) directory.
                  GetDlgItemText(hDlg, IDD_DIR, szDirField, MAXITEMPATHLEN+1);
                  // If the user hasn't supplied a description then build one.
              	  GetDlgItemText(hDlg, IDD_NAME, szNameField, MAXITEMNAMELEN+1);
              	  if (szNameField[0] == '\0')
                      {
                      BuildDescription(szNameField, szPathField);
                      SetDlgItemText(hDlg, IDD_NAME, szNameField);
                      }

// Allow empty directory fields.
#if 0
                  // If there's no default directory then add one.
                  if (!*szDirField)
                      GetDirectoryFromPath(szPathField, szDirField);
#endif

                  // Stop ARing for a mo because we're going to do a
                  // delete and the an add and there's no point in doing
                  // the auto arrange stuff twice.
                  bARTmp = bAutoArrange;
                  bAutoArrange = FALSE;  
		  DeleteItem(pCurrentGroup,pCurrentGroup->pItems);
                  bAutoArrange = bARTmp;

		  CreateNewItem(pCurrentGroup->hwnd,
				szNameField, szPathField,
				szIconPath,  szDirField,
				hk, IsDlgButtonChecked(hDlg, IDD_LOAD),
				iDlgIcon, NULL, (LPPOINT)&rc.left, TRUE);

		  GetRidOfIcon();
		  break;
		}

	      case IDCANCEL:
EditDlgExit:
		  EndDialog(hDlg, FALSE);
		  GetRidOfIcon();
		  break;

	      default:
		  return(FALSE);
	    }
	  break;
	}

      default:

       	  if (wMsg == wHelpMessage || wMsg == wBrowseMessage) {
DoHelp:
		PMHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
    }
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  EditGroupDlgProc() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

LONG FAR PASCAL EditGroupDlgProc(hDlg, wMsg, wParam, lParam)

register HWND	hDlg;
WORD		wMsg;
WORD		wParam;
LONG		lParam;

{
  register PGROUP   pGroup;
  LPGROUPDEF	    lpgd;
  OFSTRUCT          of;

  switch (wMsg)
    {
      case WM_INITDIALOG:
	  lpgd = LockGroup(pCurrentGroup->hwnd);

	  if (lpgd == 0L)
	    {
	      EndDialog(hDlg, FALSE);
	      break;
	    }

	  SetDlgItemText(hDlg, IDD_NAME, PTR(lpgd->pName));
	  UnlockGroup(pCurrentGroup->hwnd);

	  SetDlgItemText(hDlg, IDD_PATH, pCurrentGroup->szPath);
	  SendDlgItemMessage(hDlg, IDD_NAME, EM_LIMITTEXT, MAXGROUPNAMELEN, 0L);
	  SendDlgItemMessage(hDlg, IDD_PATH, EM_LIMITTEXT, MAXITEMPATHLEN, 0L);

	  if (pCurrentGroup->fRO || wEditLevel >= 1)
	    {
	      EnableWindow(GetDlgItem(hDlg,IDOK), FALSE);
	      EnableWindow(GetDlgItem(hDlg,IDD_PATH), FALSE);
	      EnableWindow(GetDlgItem(hDlg,IDD_NAME), FALSE);
	    }
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDOK:
		{
		  int	    len;
                  int hFile;
		  
                  pGroup = pCurrentGroup;
		  len = GetDlgItemText(hDlg, IDD_PATH, szPathField, MAXITEMPATHLEN+1);

		  GetDlgItemText(hDlg, IDD_NAME, szNameField, MAXITEMNAMELEN+1);
		  ChangeGroupTitle(pGroup->hwnd,szNameField);

		  if ((BOOL)SendDlgItemMessage(hDlg,IDD_PATH,EM_GETMODIFY,0,0L))
		    {
		      ForceUniqueFilename(szPathField);

                      // REVIEW Additions by IanEl.
                      // DosRename returns 0 even if when the destination name
                      // is garbage so check file is valid first.

		      if ((hFile = OpenFile(szPathField, &of, OF_PARSE)) == -1 
                          || DosRename(pGroup->szPath,szPathField))
                        {
	                  MyMessageBox(hDlg,IDS_CANTRENAMETITLE,
        	            IDS_CANTRENAMEMSG,NULL, MB_OK|MB_ICONEXCLAMATION);
                        }
		      else
                        {
                  	  if (pGroup->szPath)
                  	    LocalFree((HANDLE)pGroup->szPath);
                  	  if (pGroup->szPath = (PSTR)LocalAlloc(LMEM_FIXED | LMEM_ZEROINIT, len + 2))
			      	lstrcpy(pGroup->szPath, szPathField);
                  	  WriteGroupsSection();
                        }
		    }

		  EndDialog(hDlg, TRUE);
		  break;
		}

	      case IDCANCEL:
		  EndDialog(hDlg, FALSE);
		  break;

	      default:
		  return(FALSE);
	    }
	  break;

      default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		PMHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
    }
  return(TRUE);
}


