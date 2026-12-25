/****************************************************************************/
/*									    */
/*  WFDLGS2.C - 							    */
/*									    */
/*	More Windows File System Dialog procedures			    */
/*									    */
/****************************************************************************/

#include "winfile.h"
#include "lfn.h"
#include "wfcopy.h"

#include <winnet.h>
#include <version.h>
#include <commdlg.h>
#include <shellapi.h>

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif

char szShellOpenCommand[] = "\\shell\\open\\command";

#define OFFSET(x) ((PSTR)(LOWORD((DWORD)(x))))

void NEAR PASCAL CheckAttribsDlgButton(HWND hDlg, int id, WORD Attribs, WORD wAttribs3State, WORD wAttribsOn);


// Return pointers to various bits of a path.
// ie where the dir name starts, where the filename starts and where the
// params are.
void NEAR PASCAL GetPathInfo(PSTR szTemp, PSTR *ppFile, PSTR *ppPar)
{  
  register PSTR pDir;

  /* strip leading spaces and copy back if necessary
   */
  if (*szTemp == ' ')
    {
      for (pDir=szTemp; *pDir==' '; ++pDir)
	  ;
      lstrcpy(szTemp, pDir);
    }

  /* locate the parameters
   */
  if (!(*ppPar=OFFSET(StrChr(szTemp, ' '))))
      *ppPar = szTemp + lstrlen(szTemp);

  /* locate the start of the filename and the extension.
   */
  if ((*ppFile=OFFSET(StrRChr(szTemp, *ppPar, '\\'))) ||
	(*ppFile=OFFSET(StrRChr(szTemp, *ppPar, ':'))))
      ++*ppFile;
  else
      *ppFile = szTemp;
}

void NEAR PASCAL ValidateExtension(HWND hDlg)
{
	char szTemp[10];
	int count;

	count = GetDlgItemText(hDlg, IDD_EXTENSION, szTemp, sizeof(szTemp));
	EnableWindow(GetDlgItem(hDlg, IDD_SEARCHALL), count);
	EnableWindow(GetDlgItem(hDlg, IDOK), count);
	SendMessage(hDlg, DM_SETDEFID, count ? IDOK : IDCANCEL, 0L);
}

// since LoadString() only reads up to a null we have to mark
// special characters where we want nulls then convert them
// after loading.

void NEAR PASCAL FixupNulls(PSTR p)
{
  while (p=OFFSET(StrChr(p, '#')))
      *p++ = NULL;
}

// Find the key associated with the given value.
BOOL NEAR PASCAL ValidFileTypeValue(PSTR szVal, PSTR szKey, WORD cbMaxKey)
{
   HKEY hk;
   WORD wTmp;
   LONG lTmp;
   BOOL retval = FALSE;
   char szValTmp[128];

   if (RegOpenKey(HKEY_CLASSES_ROOT,szNULL,&hk) != ERROR_SUCCESS)
       return(FALSE);
 
   for (wTmp = 0;
      RegEnumKey(hk, wTmp, szKey, cbMaxKey) == ERROR_SUCCESS;
      wTmp++)
     {
       // Skip things that aren't file type things.
       if (szKey[0] == '.')
          continue;

       lTmp = 128;
       if (RegQueryValue(hk, szKey, szValTmp, &lTmp) != ERROR_SUCCESS)
         {
	   continue;
	 }

       if (!szValTmp[0])
           continue;

       if (!lstrcmp(szValTmp, szVal))
         {
#ifdef VERBDEBUG
OutputDebugString("wf.vftv: Found a match\n\r");
#endif
           //  Found a match.
           retval = TRUE;
           goto ProcExit;
         }

     }
   szKey[0] = NULL;
ProcExit:
   RegCloseKey(hk);
   return retval;
}

// Sets the selection of a listbox to that matching the given string.
void NEAR PASCAL SetLBSelection(HWND hDlg, int nDlgItem, PSTR sz)
{
    int iMatch;

    iMatch = (int) SendDlgItemMessage(hDlg, nDlgItem, LB_SELECTSTRING, -1, 
        (DWORD)(LPSTR) sz);
    if (iMatch == LB_ERR)
      {
#ifdef VERBDEBUG
        OutputDebugString("wf.sdft: Selection missing from list box.\n\r");
#endif
        return;
      }

    return;
}            

// Given an extension (with or without a dot) set the list box or the 
// programname fields properly.
void NEAR PASCAL UpdateSelectionOrName(HWND hDlg)
{
    char szExt[128];
    char szTemp[128];
    LONG cbTemp;
    PSTR p;

    // Get the current extension (after the dot).
    GetDlgItemText(hDlg, IDD_EXTENSION, szTemp, sizeof(szTemp));

    // Make sure it has a dot.
    if (szTemp[0] != '.')
      {
        // Add one.
        szExt[0] = '.';
        lstrcpy(szExt+1, szTemp);
      }
    else
      {
        // It's already got one.
        lstrcpy(szExt, szTemp);
      }

    cbTemp = sizeof(szTemp);
    if (RegQueryValue(HKEY_CLASSES_ROOT,szExt,
        szMessage,&cbTemp) == ERROR_SUCCESS)
    {
      if (*szMessage)
	{
	  // it's associated with a class
#ifdef VERBDEBUG
OutputDebugString("wf.uson: ");
OutputDebugString(szTemp);
OutputDebugString(" associated with class (");
OutputDebugString(szMessage);
OutputDebugString(")\n\r");
#endif
          szTemp[0] = NULL;
          cbTemp = sizeof(szTemp);
	  RegQueryValue(HKEY_CLASSES_ROOT,szMessage,szTemp,&cbTemp);
#ifdef VERBDEBUG
OutputDebugString("wf.uson: Associated with value (");
OutputDebugString(szTemp);
OutputDebugString(")\n\r");
#endif
          // Set the list box selection to the right type.
          SetLBSelection(hDlg, IDD_CLASSLIST, szTemp);
          // Put the type name in the program name field.
          SetDlgItemText(hDlg, IDD_PROGRAMNAME, szTemp);
	}
      else
	{
	  // it's not associated with a class, see if it has a
	  // shell open command and treat it as a command association
	  lstrcat(szExt,szShellOpenCommand);
          cbTemp = sizeof(szTemp);
	  if (RegQueryValue(HKEY_CLASSES_ROOT, szExt, szTemp, &cbTemp) == ERROR_SUCCESS
              && szTemp[0])
            {
#ifdef VERBDEBUG
OutputDebugString("wf.uson: It has a shell open command.\n\r");
#endif
	      goto ProgramAssoc;
            }
          else
            {
              // Put "none" in the field.
#ifdef VERBDEBUG
OutputDebugString("wf.uson: Class set to nothing.\n\r");
#endif
	      LoadString(hAppInstance, IDS_ASSOCNONE, szTemp, sizeof(szTemp));
	      SetDlgItemText(hDlg,IDD_PROGRAMNAME, szTemp);
              SetLBSelection(hDlg, IDD_CLASSLIST, szTemp);
              goto NoAssoc;
            }
	  }
    }
  else if (GetProfileString(szExtensions, szExt+1, szNULL, szTemp, sizeof(szTemp)))
    {
ProgramAssoc:
      /* Remove the "^." bulloney. */
      p = szTemp;
      while ((*p) && (*p != '^') && (*p != '%'))
#ifdef	DBCS
	  p = AnsiNext(p);
#else
	  p++;
#endif
      *p = NULL;

      p--;
      if (*p == ' ')
      	*p = 0;
      SetDlgItemText(hDlg, IDD_PROGRAMNAME, szTemp);
      // Set clear the selection.
      SendDlgItemMessage(hDlg, IDD_CLASSLIST, LB_SETCURSEL, -1, 0L);
    }
  else
    {
      // Nothing.
#ifdef VERBDEBUG
OutputDebugString("wf.uson: No association.\n\r");
#endif
      LoadString(hAppInstance, IDS_ASSOCNONE, szTemp, sizeof(szTemp));
      SetDlgItemText(hDlg,IDD_PROGRAMNAME, szTemp);
      SetLBSelection(hDlg, IDD_CLASSLIST, szTemp);
    }

NoAssoc:
  SendDlgItemMessage(hDlg, IDD_PROGRAMNAME, EM_LIMITTEXT, sizeof(szTemp) - 1, 0L);
}


// Given a class key returns the shell\open\command string in szValue
// and the number of chars copied in cbMaxValue. cbMaxValue should
// be initialised to the max siz eof szValue.
void NEAR PASCAL GetAssociatedExe(PSTR szKey, PSTR szValue, LONG *plcbValue)
{
    char szTemp[128];
    LONG i;

    lstrcpy(szTemp, szKey);
    lstrcat(szTemp, szShellOpenCommand);
#ifdef VERBDEBUG
    OutputDebugString("wf.gae: Key Query ");
    OutputDebugString(szTemp);
    OutputDebugString("\n\r");
#endif


    RegQueryValue(HKEY_CLASSES_ROOT, szTemp, szValue, plcbValue);
    // Strip any params.
    for(i=0; szValue[i] != NULL; i++)
      {
        if (szValue[i] == ' ')
          {
            szValue[i] = NULL;
            break;
          }
}     }


/*--------------------------------------------------------------------------*/
/*									    */
/*  AssociateDlgProc() -						    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL AssociateDlgProc(register HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  char szTemp[128];
  char szTemp2[128];
  HKEY hk;

  switch (wMsg)
    {
      case WM_INITDIALOG:
	{
	  PSTR 	p;
	  register PSTR pSave;
	  int iItem;
          char szTemp3[128];
          char szTemp4[128];
          LONG lcbTemp;

	  SendDlgItemMessage(hDlg,IDD_CLASSLIST,LB_RESETCONTENT,0,0L);

	  if (RegOpenKey(HKEY_CLASSES_ROOT,szNULL,&hk) == ERROR_SUCCESS)
	    {

	      for (wParam = 0;
		   RegEnumKey(hk, wParam, szTemp, sizeof(szTemp)) == ERROR_SUCCESS;
		   wParam++)
		{

		  // Skip things that aren't file type things.
		  if (szTemp[0] == '.')
		      continue;

		  lParam = 128;
		  if (RegQueryValue(hk, szTemp, szTemp2, &lParam) != ERROR_SUCCESS)
		    {
		      continue;
		    }

		  // Skip things that aren't relevant ot the shell.
		  lParam = 128;
		  lstrcpy(szTemp3, szTemp);
		  lstrcat(szTemp3, "\\shell");
		  if (RegQueryValue(hk, szTemp3, szTemp4, &lParam) != ERROR_SUCCESS)
		    {
		      continue;
		    }
		    

		  if (!szTemp2[0])
		      continue;

		  // Add on program info
		  lcbTemp = sizeof(szTemp3);
		  szTemp3[0] = NULL;
		  GetAssociatedExe(szTemp, szTemp3, &lcbTemp);
		  if (szTemp3[0]!=NULL &&
			lstrlen(szTemp2)+lstrlen(szTemp3)+2 < sizeof(szTemp2))
		    {
		      lstrcat(szTemp2, " (");
		      lstrcat(szTemp2, szTemp3);
		      lstrcat(szTemp2, ")");
		    }

		  iItem = (int)SendDlgItemMessage(hDlg,IDD_CLASSLIST,
				     LB_ADDSTRING,0,(LONG)(LPSTR)szTemp2);

		  SendDlgItemMessage(hDlg,IDD_CLASSLIST,LB_SETITEMDATA,iItem,
				    (DWORD)AddAtom(szTemp));
		}

	      RegCloseKey(hk);
	    }

          // Add the (None) entry at the begining.
	  LoadString(hAppInstance, IDS_ASSOCNONE, szTemp, sizeof(szTemp));
	  SendDlgItemMessage(hDlg,IDD_CLASSLIST, LB_INSERTSTRING,0,(LONG)(LPSTR)szTemp);

	  lstrcpy(szTitle,".");

	  /* Make 'p' point to the file's extension. */
	  pSave = GetSelection(TRUE);
	  if (pSave) {
	  	p = GetExtension(pSave);
		if (!IsProgram(pSave)) {
	  		lstrcat(szTitle,p);
		}
	  	LocalFree((HANDLE)pSave);
	  }

	  SendDlgItemMessage(hDlg, IDD_EXTENSION, EM_LIMITTEXT, 4, 0L);
	  SetDlgItemText(hDlg, IDD_EXTENSION, szTitle+1);
	  SendDlgItemMessage(hDlg, IDD_EXTENSION, EM_SETMODIFY, 0, 0L);

	  /* this is empty if there is no class association
	   */
	  szMessage[0]=0;
	  szTemp2[0]=0;

          UpdateSelectionOrName(hDlg);

	  ValidateExtension(hDlg);

	  break;
	}

      case WM_COMMAND:
	  switch (wParam)
	    {
	      HWND hwndT, hwndNext;

	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDD_EXTENSION:
	      	  if (HIWORD(lParam) == EN_CHANGE)
                    {
                      ValidateExtension(hDlg);
                      UpdateSelectionOrName(hDlg);
                    }
		  break;

	      case IDD_SEARCHALL:
	      	  {
		  OPENFILENAME ofn;
		  DWORD dwSave = dwContext;

		  dwContext = IDH_ASSOC_BROWSE;

		  LoadString(hAppInstance, IDS_PROGRAMS, szTemp2, sizeof(szTemp2));
		  FixupNulls(szTemp2);
		  LoadString(hAppInstance, IDS_ASSOCIATE, szTitle, sizeof(szTitle));

		  szTemp[0] = NULL;

		  ofn.lStructSize	= sizeof(ofn);
		  ofn.hwndOwner	   	= hDlg;
		  ofn.hInstance 	= NULL;
		  ofn.lpstrFilter	= szTemp2;
		  ofn.lpstrCustomFilter = NULL;
		  ofn.nFilterIndex	= 1;
		  ofn.lpstrFile		= szTemp;
		  ofn.lpstrFileTitle	= NULL;
		  ofn.nMaxFile	   	= sizeof(szTemp);
		  ofn.lpstrInitialDir   = NULL;
		  ofn.lpstrTitle	= szTitle;
		  ofn.Flags		= OFN_SHOWHELP | OFN_HIDEREADONLY;
		  ofn.lpfnHook	   	= NULL;
	          ofn.lpstrDefExt   	= NULL;
		  if (GetOpenFileName(&ofn)) {
		  	SetDlgItemText(hDlg, IDD_PROGRAMNAME, szTemp);
		  }

		  dwContext = dwSave;
		  }
		  DosResetDTAAddress();	// undo any bad things COMMDLG did
		  break;

              case IDD_CLASSLIST:
                  // Handle a selection change.
                  if (HIWORD(lParam) == LBN_SELCHANGE)
                  { 
                  int iSel;
                  LONG lTemp2;
                  ATOM aClass;

                  // Get selection number.
                  if (SendDlgItemMessage(hDlg,IDD_CLASSLIST,LB_GETCURSEL,0,0L) == 0)
                    {
                      // User selected "none".   
	              LoadString(hAppInstance, IDS_ASSOCNONE, szTemp, sizeof(szTemp));
                      // Copy into PROGRAMNAME field.
                      SetDlgItemText(hDlg, IDD_PROGRAMNAME, (LPSTR) szTemp);
                    }
                  else
                    {
                      // User selected a file type.
                      // Get the atom from the list box.
                      iSel = (WORD) SendDlgItemMessage(hDlg, IDD_CLASSLIST, 
                          LB_GETCURSEL,0,0L);
                      aClass = (ATOM) SendDlgItemMessage(hDlg, IDD_CLASSLIST, 
                          LB_GETITEMDATA, iSel, 0L);
                      // Use the atom to get the file type key.
                      GetAtomName(aClass, szTemp, sizeof(szTemp));
                      // Use the file type key to get the file type value.
                      lTemp2 = sizeof(szTemp2);
		      szTemp2[0] = '\0';
                      RegQueryValue(HKEY_CLASSES_ROOT, szTemp, szTemp2, 
                          &lTemp2);
                      // Splat the file type value into PROGRAMNAME field.
                      SetDlgItemText(hDlg, IDD_PROGRAMNAME, szTemp2);
                    }
                  break;
                  }

	      case IDD_PROGRAMNAME:
		  break;

	      case IDOK:
                {
		  GetDlgItemText(hDlg, IDD_EXTENSION, szTemp, 5);
		  
    		  if (szTemp[0] != '.') {
			lstrcpy(szTitle,".");
			lstrcat(szTitle, szTemp);
		  } else
		  	lstrcpy(szTitle, szTemp);

		  if (IsProgram(szTitle)) {
		      LoadString(hAppInstance, IDS_NOEXEASSOC, szTemp, sizeof(szTemp));
		      wsprintf(szMessage, szTemp, (LPSTR)szTitle);
		      GetWindowText(hDlg, szTitle, sizeof(szTitle));
		      MessageBox(hDlg, szMessage, szTitle, MB_OK | MB_ICONSTOP);
		      SetDlgItemText(hDlg, IDD_EXTENSION, szNULL);
		      break;
		  }

                
                  
                  // Read IDD_PROGRAMNAME bit.
		  GetDlgItemText(hDlg, IDD_PROGRAMNAME, szTemp, sizeof(szTemp));
	          LoadString(hAppInstance, IDS_ASSOCNONE, szTemp2, sizeof(szTemp2));

                  // Is it "(None)" ?
		  if (!lstrcmp(szTemp, szTemp2))
		    {
DeleteAssoc:
                      // Yep, They selected none.
		      RegDeleteKey(HKEY_CLASSES_ROOT,szTitle);
		      WriteProfileString(szExtensions, szTitle+1, NULL);
		    }
		  else if (ValidFileTypeValue(szTemp, szTemp2, sizeof(szTemp2)))
		    {
		      PSTR p1, p2;

                      // The file type key is in szTemp2 (eg wrifile).
                      // The extension key (eg .wri) is in szTitle.
                      // The file type value (eg Write Document) is in 
                      // szTemp.
#ifdef VERBDEBUG
OutputDebugString("wf.adp: Valid file type selected.\n\r");
OutputDebugString("wf.adp: Extension ");
OutputDebugString(szTitle);
OutputDebugString("\n\r");
OutputDebugString("wf.adp: File type key ");
OutputDebugString(szTemp2);
OutputDebugString("\n\r");
OutputDebugString("wf.adp: File type value ");
OutputDebugString(szTemp);
OutputDebugString("\n\r");
#endif

		      /* set the class
		       */
		      RegSetValue(HKEY_CLASSES_ROOT, szTitle, REG_SZ, szTemp2, 0L);

		      /* get the class's SHELL\OPEN\COMMAND
		       */
		      lstrcpy(szTemp, szTemp2);
		      lstrcat(szTemp, szShellOpenCommand);
		      lParam = 128;
		      szTemp2[0] = 0;
		      RegQueryValue(HKEY_CLASSES_ROOT, szTemp, szTemp2, &lParam);

		      /* insert ^.ext in for %1 in win.ini!
		       */
		      for (p1 = szTemp, p2 = szTemp2; *p2; p2 = AnsiNext(p2)) {
			  if (*p2 == '%') {
			      p2++;
			      if (!*p2)
				  break;
			      if (*p2 == '1') {
				  *p1++ = '^';
				  lstrcpy(p1,szTitle);
				  p1 += lstrlen(p1);
			      } else {
				  *p1++ = *p2;
				  if (IsDBCSLeadByte(*p2))
				      *p1++ = p2[1];
			      }
			  } else {
			      *p1++ = *p2;
			      if (IsDBCSLeadByte(*p2))
				  *p1++ = p2[1];
			  }
		      }

		      *p1 = 0; // null terminate

		      /* and use it for the extensions section
		       */
		      WriteProfileString(szExtensions, szTitle+1, szTemp);
		    }
		  else 
		    {
                      // It must be a program name.

		      /* if no command line, treat as none
		       */
		      if (!szTemp[0])
			  goto DeleteAssoc;

		      // make sure it has an extension

		      if (*GetExtension(szTemp) == 0)
		      	  lstrcat(szTemp, ".exe");

		      if (!IsProgram(szTemp)) {
		          LoadString(hAppInstance, IDS_ASSOCNOTEXE, szTemp2, sizeof(szTemp2));
		          wsprintf(szMessage, szTemp2, (LPSTR)szTemp);
		          GetWindowText(hDlg, szTitle, sizeof(szTitle));
		          MessageBox(hDlg, szMessage, szTitle, MB_OK | MB_ICONSTOP);
		          SetDlgItemText(hDlg, IDD_PROGRAMNAME, szNULL);
		          break;
		      }

		      /* unassociate the class from the extension
		       */
		      RegSetValue(HKEY_CLASSES_ROOT, szTitle, REG_SZ, szNULL, 0L);

		      /* update the [extensions] section
		       */
		      lstrcpy(szTemp2, szTemp);
		      lstrcat(szTemp2, " ^.");
		      lstrcat(szTemp2, szTitle+1);
		      WriteProfileString(szExtensions, szTitle+1, szTemp2);

		      /* update the reg database
		       */
		      lstrcat(szTemp," %1");
		      lstrcat(szTitle, szShellOpenCommand);
		      RegSetValue(HKEY_CLASSES_ROOT, szTitle, REG_SZ, szTemp, 0L);
		    }

		  // rebuild the list of document extensions
		  LocalFree((HANDLE)szDocuments);
		  BuildDocumentString();

		  /* Update all of the Directory Windows in order to see
		   * the effect of the new extensions.
		   */
		  hwndT = GetWindow(hwndMDIClient, GW_CHILD);
		  while (hwndT)
		    {
		      hwndNext = GetWindow(hwndT, GW_HWNDNEXT);
		      if (!GetWindow(hwndT, GW_OWNER))
			  SendMessage(hwndT, WM_FILESYSCHANGE, FSC_REFRESH, 0L);
		      hwndT = hwndNext;

		    }
		}
	        /*** FALL THRU ***/

	      case IDCANCEL:
		{
		  int iItem;
		  int cItems;
		  ATOM aClass;

		  cItems = (int)SendDlgItemMessage(hDlg,IDD_CLASSLIST,
				    LB_GETCOUNT,0,0L);

		  /* clean out them atoms except for "(none)".
		   */
		  for (iItem = 1; iItem < cItems; iItem++)
		    {
		      aClass = (ATOM)SendDlgItemMessage(hDlg,IDD_CLASSLIST,
					LB_GETITEMDATA,iItem,0L);
		      if (aClass == LB_ERR)
			  break;

		      DeleteAtom(aClass);
		    }

		  EndDialog(hDlg, TRUE);
		  break;
		}

	      default:
		  return(FALSE);
	    }
	  break;

       default:
       	  if (wMsg == wHelpMessage || wMsg == wBrowseMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
     }
  return(TRUE);
}


//
// Strips off the path portion and replaces the first part of an 8-dot-3
// filename with an asterisk.
//

void NEAR PASCAL StarFilename(PSTR pszPath)
{
  PSTR p;

  /* Remove any leading path information. */
  StripPath(pszPath);

#ifdef DBCS
  for (p = pszPath; *p && *p != '.'; p = (PSTR)AnsiNext(p));
#else
  for (p = pszPath; *p && *p != '.'; p++);
#endif

  if (*p == '.') {
      lstrcpy(pszPath+1, p);
      pszPath[0] = '*';
  } else
      lstrcpy(pszPath, szStarDotStar);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SearchDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL SearchDlgProc(register HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  PSTR     p;
  MDICREATESTRUCT   MDICS;
  char szStart[MAXFILENAMELEN];

  switch (wMsg)
    {
      case WM_INITDIALOG:
	  SendDlgItemMessage(hDlg, IDD_DIR, EM_LIMITTEXT, sizeof(szSearch)-(1+MAXFILENAMELEN), 0L);
	  SendDlgItemMessage(hDlg, IDD_NAME, EM_LIMITTEXT, sizeof(szStart)-1, 0L);

	  GetSelectedDirectory(0, szSearch);
	  SetDlgItemText(hDlg, IDD_DIR, szSearch);

	  p = GetSelection(TRUE);

	  if (p) {
	  	GetNextFile(p, szStart, sizeof(szStart));
		StarFilename(szStart);
		SetDlgItemText(hDlg, IDD_NAME, szStart);
		LocalFree((HANDLE)p);
	  }

	  CheckDlgButton(hDlg, IDD_SEARCHALL, bSearchSubs);
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDCANCEL:
		  EndDialog(hDlg, FALSE);
		  break;

	      case IDOK:

		  GetDlgItemText(hDlg, IDD_DIR, szSearch, sizeof(szSearch));
		  QualifyPath(szSearch);

		  GetDlgItemText(hDlg, IDD_NAME, szStart, sizeof(szStart));
		  AppendToPath(szSearch, szStart);

		  bSearchSubs = IsDlgButtonChecked(hDlg, IDD_SEARCHALL);

		  EndDialog(hDlg, TRUE);

		  /* Is the search window already up? */
		  if (hwndSearch) {
		      if (SendMessage(hwndSearch, FS_CHANGEDISPLAY, CD_PATH, (DWORD)(LPSTR)szSearch)) {
			  SendMessage(hwndMDIClient, WM_MDIACTIVATE, hwndSearch, 0L);
			  if (IsIconic(hwndSearch))
			      ShowWindow(hwndSearch, SW_SHOWNORMAL);
		      }
		  } else {

		      LoadString(hAppInstance, IDS_SEARCHTITLE, szMessage, 32);
		      lstrcat(szMessage, szSearch);

		      /* Have the MDIClient create the MDI directory window. */
		      MDICS.szClass = szSearchClass;
		      MDICS.hOwner = hAppInstance;
		      MDICS.szTitle = szMessage;
		      MDICS.style = 0;
		      MDICS.x  = CW_USEDEFAULT;
		      MDICS.y  = 0;
		      MDICS.cx = CW_USEDEFAULT;
		      MDICS.cy = 0;

		      // it would be nice to pass szSearch through here
		      // as well...

	              MDICS.lParam = SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L);
		      
		      SendMessage(hwndMDIClient, WM_MDICREATE, NULL, (DWORD)(LPMDICREATESTRUCT)&MDICS);

		      if (hwndSearch && HIWORD(MDICS.lParam))
	                  SendMessage(hwndMDIClient, WM_MDIMAXIMIZE, hwndSearch, 0L);


		  }
		  break;

	      default:
		  return(FALSE);
	    }
	  break;

       default:
       	  if (wMsg == wHelpMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
	  	return FALSE;
     }
  return TRUE;
}


#define RUN_LENGTH	120

/*--------------------------------------------------------------------------*/
/*									    */
/*  RunDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL RunDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  PSTR p,pFile,pPar;
  register WORD ret;
  PSTR pDir2;
  char szTemp[MAXPATHLEN];
  char szTemp2[MAXPATHLEN];
  char sz3[RUN_LENGTH];

  switch (wMsg)
    {
      case WM_INITDIALOG:
	  SetDlgDirectory(hDlg, NULL);
	  SetWindowDirectory();	  // and really set the DOS current directory

	  SendDlgItemMessage(hDlg, IDD_NAME, EM_LIMITTEXT, sizeof(szTemp)-1, 0L);

	  p = GetSelection(TRUE);

	  if (p) {
	      SetDlgItemText(hDlg, IDD_NAME, p);
	      LocalFree((HANDLE)p);
	  }
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDCANCEL:
		  EndDialog(hDlg, FALSE);
		  break;
#if 0
              case IDD_BROWSE:
                {
                  OPENFILENAME ofn;
		  DWORD dwSave = dwContext;

		  dwContext = IDH_RUN_BROWSE;

                  LoadString(hAppInstance, IDS_PROGRAMS, szTemp2, sizeof(szTemp2));
                  FixupNulls(szTemp2);

                  LoadString(hAppInstance, IDS_RUN, szTitle, sizeof(szTitle));

		  GetSelectedDirectory(0, szDir);
		  szTemp[0] = 0;
                  
                  ofn.lStructSize = sizeof(ofn);
                  ofn.hwndOwner = hDlg;
                  ofn.hInstance = NULL;
                  ofn.lpstrFilter = szTemp2;
                  ofn.lpstrCustomFilter = NULL;
                  ofn.nFilterIndex = 1;
                  ofn.nMaxCustFilter = NULL;
                  ofn.lpstrFile = szTemp;
                  ofn.nMaxFile = sizeof(szTemp);
                  ofn.lpstrInitialDir = szDir;
                  ofn.lpstrTitle = szTitle;
                  ofn.lpstrFileTitle = NULL;
                  ofn.nMaxFile = sizeof(szTemp);
                  ofn.Flags = OFN_SHOWHELP|OFN_HIDEREADONLY;
                  ofn.lpfnHook = NULL;
                  ofn.lpstrDefExt = "EXE";

                  if (GetOpenFileName(&ofn))
                    {
                      SetDlgItemText(hDlg, IDD_NAME, szTemp);
                      PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDOK), TRUE);
                    }
		  DosResetDTAAddress();	// undo any bad things COMMDLG did
		  dwContext = dwSave;

                  break;
                }
#endif

	      case IDOK:
		{
		  BOOL bLoadIt;

		  GetDlgItemText(hDlg, IDD_NAME, szTemp, sizeof(szTemp));
		  GetPathInfo(szTemp, &pFile, &pPar);

		  // copy away parameters
		  lstrcpy(sz3,pPar);
		  *pPar = 0;	// strip the params from the program

                  // REVIEW HACK Hard code UNC style paths.
                  if (*szTemp == '\\' && *(szTemp+1) == '\\')
                    {
                      // This is a UNC style filename so NULLify directory.
                      pDir2 = NULL;
                    }
                  else
                    { 
		      GetSelectedDirectory(0, szTemp2);
		      pDir2 = szTemp2;
		    }

		  bLoadIt = IsDlgButtonChecked(hDlg, IDD_LOAD);
                  // ExecProg assumes *all* params are oem.
                  AnsiToOem(sz3, sz3);
		  FixAnsiPathForDos(szTemp);
		  FixAnsiPathForDos(pDir2);
                  // Stop SaveBits flickering by invalidating the SaveBitsStuff.
                  // You can't just hide the window because it messes up the 
                  // the activation.
                  SetWindowPos(hDlg, 0, 0, 0, 0, 0, SWP_HIDEWINDOW|SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
		  ret = ExecProgram(szTemp, sz3, pDir2, bLoadIt);
		  if (ret)
                    {
		      MyMessageBox(hDlg, IDS_EXECERRTITLE, ret, MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
                      SetWindowPos(hDlg, 0, 0, 0, 0, 0, SWP_SHOWWINDOW|SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
                    }
		  else
		      EndDialog(hDlg, TRUE);
		  break;
		}

	      default:
		  return(FALSE);
	    }
	  break;

      default:
       	  if (wMsg == wHelpMessage || wMsg == wBrowseMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
    }
  return TRUE;
}


void NEAR PASCAL CopyToClipboard(PSTR pszFrom)
{
	char szPath[MAXPATHLEN];
	WORD wFormat;
	HANDLE hMem;

	GetNextFile(pszFrom, szPath, sizeof(szPath));

	QualifyPath(szPath);
	FixAnsiPathForDos(szPath);

	wFormat = RegisterClipboardFormat("FileName");

	if (!wFormat)
		return;

	hMem = GlobalAlloc(GPTR|GMEM_DDESHARE, lstrlen(szPath)+1);

	if (!hMem)
		return;

	lstrcpy(GlobalLock(hMem), szPath);
	GlobalUnlock(hMem);

	if (OpenClipboard(hwndFrame)) {
		EmptyClipboard();
		SetClipboardData(wFormat, hMem);
#if 0
		// write, excel and winword will not past the package
		// if we put text in the clipboard.

	        hMem = GlobalAlloc(GPTR | GMEM_DDESHARE, lstrlen(szPath)+1);
		if (hMem) {
		    lstrcpy(GlobalLock(hMem), szPath);
		    GlobalUnlock(hMem);
		    SetClipboardData(CF_OEMTEXT, hMem);
		}
#endif
		CloseClipboard();
	}

}

void NEAR PASCAL EnableCopy(HWND hDlg, BOOL bCopy)
{
	HWND hwnd;

	// turn these on
	hwnd = GetDlgItem(hDlg, IDD_COPYTOCLIP);
	if (hwnd) {
		EnableWindow(hwnd, bCopy);
		ShowWindow(hwnd, bCopy ? SW_SHOWNA : SW_HIDE);
	}

	hwnd = GetDlgItem(hDlg, IDD_COPYTOFILE);
	if (hwnd) {
		EnableWindow(hwnd, bCopy);
		ShowWindow(hwnd, bCopy ? SW_SHOWNA : SW_HIDE);
	}

	// turn these off

	hwnd = GetDlgItem(hDlg, IDD_STATUS);
	if (hwnd) {
		EnableWindow(hwnd, !bCopy);
		ShowWindow(hwnd, !bCopy ? SW_SHOWNA : SW_HIDE);
	}

	hwnd = GetDlgItem(hDlg, IDD_NAME);
	if (hwnd) {
		EnableWindow(hwnd, !bCopy);
		ShowWindow(hwnd, !bCopy ? SW_SHOWNA : SW_HIDE);
	}
}

void NEAR PASCAL MessWithRenameDirPath(PSTR pszPath)
{
    char szPath[MAXPATHLEN];

    // absolute path? don't fuck with it!
    if (!lstrcmp(pszPath + 1, ":\\") ||
        (lstrlen(pszPath) > (sizeof(szPath) - 4)))
        return;

    // prepend "..\" to this non absolute path
    lstrcpy(szPath, "..\\");
    lstrcat(szPath, pszPath);
    lstrcpy(pszPath, szPath);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  SuperDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* This proc handles the Print, Move, Copy, Delete, and Rename functions.
 * The calling routine (AppCommandProc()) sets 'wSuperDlgMode' before
 * calling DialogBox() to indicate which function is being used.
 */

int FAR PASCAL SuperDlgProc(register HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  WORD		len;
  PSTR		pszFrom;
  char		szTo[MAXPATHLEN];
  static BOOL	bTreeHasFocus;

  switch (wMsg)
    {
      case WM_INITDIALOG:
	{
	  PSTR	p;
	  HWND 	hwndActive;

	  SetDlgDirectory(hDlg, NULL);

	  EnableCopy(hDlg, wSuperDlgMode == IDM_COPY);

	  hwndActive = (HWND)SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L);
	  bTreeHasFocus = (hwndActive != hwndSearch) && (GetTreeFocus(hwndActive) == HasTreeWindow(hwndActive));

	  p = GetSelection(FALSE);

	  switch (wSuperDlgMode) {
     
	  case IDM_COPY:
	      LoadString(hAppInstance, IDS_COPY, szTitle, sizeof(szTitle));
	      SetWindowText(hDlg, szTitle);

	      // don't special case the tree

#if 0
	      if (bTreeHasFocus) {		// selection came from the tree
	      	  AddBackslash(p);
		  lstrcat(p, szStarDotStar);
	      }
#endif
	      break;

	  case IDM_RENAME:
	      LoadString(hAppInstance, IDS_RENAME, szTitle, sizeof(szTitle));
	      SetWindowText(hDlg, szTitle);

	      // when renaming the current directory we cd up a level
	      // (not really) and apply the appropriate hacks

	      if (bTreeHasFocus) {
	          lstrcpy(szTo, p);
		  StripFilespec(szTo);
	          SetDlgDirectory(hDlg, szTo);	// make the user think this!

	      	  StripPath(p);			// name part of dir
	      }				    
	      break;
	  }

	  SetDlgItemText(hDlg, IDD_FROM, p);
	  LocalFree((HANDLE)p);

	  if ((wSuperDlgMode == IDM_PRINT) || (wSuperDlgMode == IDM_DELETE))
	      wParam = IDD_FROM;
	  else
	      wParam = IDD_TO;
	  SendDlgItemMessage(hDlg, wParam, EM_LIMITTEXT, sizeof(szTo) - 1, 0L);

	  break;
	}

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDD_COPYTOFILE:
	      case IDD_COPYTOCLIP:
CheckButtons:
	      	  CheckRadioButton(hDlg, IDD_COPYTOCLIP, IDD_COPYTOFILE, wParam);
		  break;

	      case IDD_TO:
	      	  if (HIWORD(lParam) == EN_SETFOCUS) {
		      	  wParam = IDD_COPYTOFILE;
			  goto CheckButtons;
		  }
		  break;

	      case IDCANCEL:
		  /* This is for when this dialog is being used to print. */
		  bUserAbort = TRUE;
SuperDlgExit:
		  EndDialog(hDlg, FALSE);
		  break;

	      case IDOK:
		  len = (WORD)SendDlgItemMessage(hDlg, IDD_FROM, EM_LINELENGTH, -1, 0L) + 1;

	          // make sure the pszFrom buffer is big enough to
		  // add the "..\" stuff in MessWithRenameDirPath()
		  len += 4;

		  pszFrom = (PSTR)LocalAlloc(LPTR, len);
		  if (!pszFrom)
		      goto SuperDlgExit;

		  GetDlgItemText(hDlg, IDD_FROM, pszFrom, len);
		  GetDlgItemText(hDlg, IDD_TO, szTo, sizeof(szTo));

		  if (wSuperDlgMode == IDM_COPY && IsDlgButtonChecked(hDlg, IDD_COPYTOCLIP)) {
	              if (CheckMultiple(pszFrom)) {
		          LoadString(hAppInstance, IDS_NOCOPYTOCLIP, szMessage, sizeof(szMessage));
		          GetWindowText(hDlg, szTitle, sizeof(szTitle));
		          MessageBox(hDlg, szMessage, szTitle, MB_OK | MB_ICONSTOP);
		      } else
		          CopyToClipboard(pszFrom);
		      goto SuperDlgExit;
		  }

		  if (!szTo[0]) {
			switch (wSuperDlgMode) {
			case IDM_RENAME:
			case IDM_MOVE:
			      goto SuperDlgExit;

			case IDM_COPY:
			      szTo[0] = '.';
			      szTo[1] = '\0';
			      break;
			}
		  }

		  EnableCopy(hDlg, FALSE);

		  hdlgProgress = hDlg;
		  if (wSuperDlgMode == IDM_PRINT)
		      WFPrint(pszFrom);
		  else {

		      if (wSuperDlgMode == IDM_RENAME && bTreeHasFocus) {
		         MessWithRenameDirPath(pszFrom);
		         MessWithRenameDirPath(szTo);
		      }
		      /* HACK: Compute the FUNC_ values from WFCOPY.H */
		      WFMoveCopyDriver(pszFrom, szTo, wSuperDlgMode-IDM_MOVE+1);
		  }

		  LocalFree((HANDLE)pszFrom);

		  lFreeSpace = -1L;	// force status info refresh

		  EndDialog(hDlg, TRUE);
		  break;

	      default:
		  return(FALSE);
	    }
	  break;

       default:
       	  if (wMsg == wHelpMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
     }
  return TRUE;
}


void NEAR PASCAL CheckAttribsDlgButton(HWND hDlg, int id, WORD Attribs, WORD wAttribs3State, WORD wAttribsOn)
{
	int i;

	if (wAttribs3State & Attribs)
		i = 2;
	else if (wAttribsOn & Attribs)
		i = 1;
	else
		i = 0;

	CheckDlgButton(hDlg, id, i);
}

int NEAR PASCAL InitPropertiesDialog(HWND hDlg)
{
	HWND hwndLB, hwndActive, hwndTree;
	DWORD dwTemp;
	HANDLE hMem;
	LPDTASTUFF lpDTA;
	WORD wAttribsOn, wAttribs3State, wAttribsLast;
	HWND hwndDir, hwnd;
	char szName[MAXPATHLEN];
	char szPath[MAXPATHLEN];
	char szTemp[MAXPATHLEN + 20];
	char szBuf[80];
	char szNum[30];
	int i, iMac, iCount, dyButton;
	DWORD dwSize;
	RECT rc, rcT;
	BYTE Attrib;
	WORD Time, Date;
	DWORD Length;
	LFNDTA DTA;
	PSTR p;
	HFONT hFont;
	int nType = 0;

	// this is needed for relative findfirst calls below
	SetWindowDirectory();

	hwndActive = (HWND)SendMessage(hwndMDIClient, WM_MDIGETACTIVE, 0, 0L);
	hwndDir = HasDirWindow(hwndActive);
	hwndTree = HasTreeWindow(hwndActive);

	iCount = 0;
	wAttribsOn = 0;		// all bits to check
	wAttribs3State = 0;	// all bits to 3 state
	wAttribsLast = 0xFFFF;	// previous bits
	dwSize = 0L;

	if (hwndTree && hwndTree == GetTreeFocus(hwndActive)) {

	    SendMessage(hwndActive, FS_GETDIRECTORY, sizeof(szPath), (DWORD)(LPSTR)szPath);
	    StripBackslash(szPath);
	    FixAnsiPathForDos(szPath);
	    if (WFFindFirst(&DTA, szPath, ATTR_ALL | ATTR_DIR)) {
	    	LoadString(hAppInstance, IDS_REASONS+DE_PATHNOTFOUND, szMessage, sizeof(szMessage));
	    	MessageBox(hwndFrame, szMessage, szPath, MB_OK | MB_ICONSTOP);
	    	EndDialog(hDlg, FALSE);
	    	return 0;
	    }
	    WFFindClose(&DTA);
	    OemToAnsi(szPath, szPath);
	    wAttribsOn = DTA.Attrib;
	    Time = DTA.Time;
	    Date = DTA.Date;
	    Length = DTA.Length;

	    goto FULL_PATH_KINDA_THING;
	}

	if (hwndDir) {
	    hwndLB = GetDlgItem(hwndDir, IDCW_LISTBOX);
	    hMem = GetWindowWord(hwndDir, GWW_HDTA);
	} else {
	    hMem = GetWindowWord(hwndActive, GWW_HDTASEARCH);
	    hwndLB = GetDlgItem(hwndActive, IDCW_LISTBOX);
	}

	lpDTA = (LPDTASTUFF)GlobalLock(hMem);

	iMac = (WORD)SendMessage(hwndLB, LB_GETCOUNT, 0, 0L);

	for (i = 0; i < iMac; i++) {
	    if ((BOOL)SendMessage(hwndLB, LB_GETSEL, i, 0L)) {

	    	// get info from either dir or search window

	    	if (hwndDir) {
	    	    SendMessage(hwndLB, LB_GETTEXT, i, (LONG)(LPSTR)&dwTemp);
	    	    Attrib = GETDTAPTR(lpDTA, dwTemp)->Attrib;

                    /* Check that this is not the .. entry */

                    if (Attrib & ATTR_DIR && Attrib & ATTR_PARENT)
                        continue;

	    	    Time   = GETDTAPTR(lpDTA, dwTemp)->Time;
	    	    Date   = GETDTAPTR(lpDTA, dwTemp)->Date;
	    	    Length = GETDTAPTR(lpDTA, dwTemp)->Length;
	    	    lstrcpy(szName, GETDTAPTR(lpDTA, dwTemp)->szName);
	    	} else {
	    	    SendMessage(hwndLB, LB_GETTEXT, i, (LONG)(LPSTR)szPath);
	    	    dwTemp = SendMessage(hwndLB, LB_GETITEMDATA, i, 0L);
	    	    Attrib = ((LPDTASEARCH)lpDTA)[dwTemp].Attrib;
	    	    Time   = ((LPDTASEARCH)lpDTA)[dwTemp].Time;
	    	    Date   = ((LPDTASEARCH)lpDTA)[dwTemp].Date;
	    	    Length = ((LPDTASEARCH)lpDTA)[dwTemp].Length;
	    	}

	    	wAttribsOn |= Attrib;

	    	if (wAttribsLast == 0xFFFF)
	    	    // save the previous bits for future compares
	    	    wAttribsLast = Attrib;
	    	else
	    	    // remember all bits that don't compare to last bits
	    	    wAttribs3State |= (Attrib ^ wAttribsLast);

	    	dwSize += Length;

	    	iCount++;
	    }
	}
	GlobalUnlock(hMem);

	GetDlgItemText(hDlg, IDD_TEXT, szTemp, sizeof(szTemp));
	wsprintf(szBuf, szTemp, iCount, (LPSTR)AddCommas(szNum, dwSize));
	SetDlgItemText(hDlg, IDD_TEXT, szBuf);

	if (iCount == 1) {
	    if (hwndDir) {
	    	SendMessage(hwndDir, FS_GETDIRECTORY, sizeof(szPath), (DWORD)(LPSTR)szPath);
	    } else {
FULL_PATH_KINDA_THING:
	    	lstrcpy(szName, szPath);
	    	StripPath(szName);
	    	StripFilespec(szPath);
	    }
	    StripBackslash(szPath);

	    GetWindowText(hDlg, szTitle, sizeof(szTitle));
	    wsprintf(szTemp, szTitle, (LPSTR)szName);
	    SetWindowText(hDlg, szTemp);

	    SetDlgItemText(hDlg, IDD_NAME, szName);
	    SetDlgItemText(hDlg, IDD_DIR, szPath);

	    wsprintf(szTemp, szSBytes, (LPSTR)AddCommas(szNum, Length));
	    SetDlgItemText(hDlg, IDD_SIZE, szTemp);

	    PutDate(Date, szTemp);
	    lstrcat(szTemp, "  ");
	    PutTime(Time, szTemp + lstrlen(szTemp));

	    SetDlgItemText(hDlg, IDD_DATE, szTemp);
	} else
		dwContext = IDH_GROUP_ATTRIBS;

	// add the network specific property buttons

	if (WNetGetCaps(WNNC_DIALOG) & WNNC_DLG_PropertyDialog) {
	    GetWindowRect(GetDlgItem(hDlg,IDOK), &rcT);
	    GetWindowRect(GetDlgItem(hDlg,IDCANCEL), &rc);
	    dyButton = rc.top - rcT.top;

	    GetWindowRect(GetDlgItem(hDlg,IDD_HELP), &rc);
	    ScreenToClient(hDlg,(LPPOINT)&rc.left);
	    ScreenToClient(hDlg,(LPPOINT)&rc.right);

	    p = GetSelection(3);
	    if (p) {

		for (i = 0; i < 6; i++) {
	
		    if (iCount > 1)
		        nType = WNPS_MULT;
		    else if (wAttribsOn & ATTR_DIR)
		        nType = WNPS_DIR;
		    else
		        nType = WNPS_FILE;
	
		    if (WNetGetPropertyText(i, nType, p, szTemp, 30, WNTYPE_FILE) != WN_SUCCESS)
		        break;
	
		    if (!szTemp[0])
		        break;
	
		    OffsetRect(&rc,0,dyButton);
		    hwnd = CreateWindowEx(NULL, "button", szTemp,
		        WS_VISIBLE|WS_CHILD|WS_TABSTOP|BS_PUSHBUTTON,
		        rc.left, rc.top,
		        rc.right - rc.left, rc.bottom-rc.top,
		        hDlg, i + IDD_NETWORKFIRST, hAppInstance, NULL);
	
		    if (hwnd) {
		        hFont = (HFONT)SendDlgItemMessage(hDlg, IDOK, WM_GETFONT, 0, 0L);
		        SendMessage(hwnd, WM_SETFONT, hFont, 0L);
		    }
		}
	
		LocalFree((HANDLE)p);

		ClientToScreen(hDlg,(LPPOINT)&rc.left);
		ClientToScreen(hDlg,(LPPOINT)&rc.right);
		GetWindowRect(hDlg,&rcT);
		rc.bottom += dyButton;
		if (rcT.bottom <= rc.bottom) {
		    SetWindowPos(hDlg,NULL,0,0,rcT.right-rcT.left,
		        rc.bottom - rcT.top, SWP_NOMOVE|SWP_NOZORDER);
		}
	    }
	}

	// change those that don't need to be 3state to regular

	if (ATTR_READONLY & wAttribs3State)
	    SetWindowLong(GetDlgItem(hDlg, IDD_READONLY), GWL_STYLE, WS_VISIBLE | WS_GROUP | WS_TABSTOP | BS_AUTO3STATE | WS_CHILD);

	if (ATTR_HIDDEN & wAttribs3State)
		SetWindowLong(GetDlgItem(hDlg, IDD_HIDDEN), GWL_STYLE, WS_VISIBLE | BS_AUTO3STATE | WS_CHILD);
	if (ATTR_ARCHIVE & wAttribs3State)
		SetWindowLong(GetDlgItem(hDlg, IDD_ARCHIVE), GWL_STYLE, WS_VISIBLE |  BS_AUTO3STATE | WS_CHILD);
	if (ATTR_SYSTEM & wAttribs3State)
		SetWindowLong(GetDlgItem(hDlg, IDD_SYSTEM), GWL_STYLE, WS_VISIBLE | BS_AUTO3STATE | WS_CHILD);

	CheckAttribsDlgButton(hDlg, IDD_READONLY, ATTR_READONLY, wAttribs3State, wAttribsOn);
	CheckAttribsDlgButton(hDlg, IDD_HIDDEN,   ATTR_HIDDEN, wAttribs3State, wAttribsOn);
	CheckAttribsDlgButton(hDlg, IDD_ARCHIVE,  ATTR_ARCHIVE, wAttribs3State, wAttribsOn);
	CheckAttribsDlgButton(hDlg, IDD_SYSTEM,   ATTR_SYSTEM, wAttribs3State, wAttribsOn);

	return nType;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  AttribsDlgProc() -							    */
/*									    */
// assumes the active MDI child has a directory window
/*--------------------------------------------------------------------------*/

int FAR PASCAL AttribsDlgProc(register HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
	PSTR p, pSel;
	BOOL bRet;
	HCURSOR hCursor;
	WORD wAttribsNew, wAttribs, wChangeMask;
	WORD state;
	char szName[MAXPATHLEN];
	static int nType;

	switch (wMsg) {

	case WM_INITDIALOG:
	    nType = InitPropertiesDialog(hDlg);
	    break;

	case WM_COMMAND:
		switch (wParam) {
		case IDD_HELP:
			goto DoHelp;

		case IDD_NETWORKFIRST+0:
		case IDD_NETWORKFIRST+1:
		case IDD_NETWORKFIRST+2:
		case IDD_NETWORKFIRST+3:
		case IDD_NETWORKFIRST+4:
		case IDD_NETWORKFIRST+5:

		    p = GetSelection(3);
		    if (p) {
		    	WNetPropertyDialog(hDlg, wParam-IDD_NETWORKFIRST, nType, p, WNTYPE_FILE);
		    	LocalFree((HANDLE)p);
		    }
		    break;

		case IDCANCEL:
		    EndDialog(hDlg, FALSE);
		    break;

		case IDOK:
		    bRet = TRUE;
		    wChangeMask = ATTR_READWRITE;
		    wAttribsNew = ATTR_READWRITE;

		    if ((state = IsDlgButtonChecked(hDlg, IDD_READONLY)) < 2) {
			    wChangeMask |= ATTR_READONLY;
			    if (state == 1)
				    wAttribsNew |= ATTR_READONLY;
		    }

		    if ((state = IsDlgButtonChecked(hDlg, IDD_HIDDEN)) < 2) {
			    wChangeMask |= ATTR_HIDDEN;
			    if (state == 1)
				    wAttribsNew |= ATTR_HIDDEN;
		    }

		    if ((state = IsDlgButtonChecked(hDlg, IDD_ARCHIVE)) < 2) {
			    wChangeMask |= ATTR_ARCHIVE;
			    if (state == 1)
				    wAttribsNew |= ATTR_ARCHIVE;
		    }

		    if ((state = IsDlgButtonChecked(hDlg, IDD_SYSTEM)) < 2) {
			    wChangeMask |= ATTR_SYSTEM;
			    if (state == 1)
				    wAttribsNew |= ATTR_SYSTEM;
		    }

		    EndDialog(hDlg, bRet);

		    pSel = GetSelection(FALSE);

		    if (!pSel)
		    	break;
		    
		    hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
		    ShowCursor(TRUE);

		    DisableFSC();

		    p = pSel;

		    while (p = GetNextFile(p, szName, sizeof(szName))) {

			QualifyPath(szName);
			FixAnsiPathForDos(szName);

			wAttribs = WFGetAttr(szName);

			if (wAttribs & 0x8000)
			    goto AttributeError;
			else
			    wAttribs &= ~ATTR_DIR;

			wAttribs = (wChangeMask & wAttribsNew) | (~wChangeMask & wAttribs);

			if (WFSetAttr(szName, wAttribs)) {
AttributeError:
			    GetWindowText(hDlg, szTitle, sizeof(szTitle));
			    LoadString(hAppInstance, IDS_ATTRIBERR, szMessage, sizeof(szMessage));
			    MessageBox(hwndFrame, szMessage, szTitle, MB_OK | MB_ICONSTOP);
			    bRet = FALSE;
			    break;
			}

			// clear all the FSC messages from the message queue
			wfYield();
		    }

		    EnableFSC();

		    ShowCursor(FALSE);
		    SetCursor(hCursor);

		    LocalFree((HANDLE)pSel);

		    break;

		default:
			return FALSE;
		}
		break;

	default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
		return FALSE;
	}
	return TRUE;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  MakeDirDlgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

int FAR PASCAL MakeDirDlgProc(HWND hDlg, WORD wMsg, WORD wParam, LONG lParam)
{
  char szPath[MAXPATHLEN];
  int ret;

  switch (wMsg)
    {
      case WM_INITDIALOG:
	  SetDlgDirectory(hDlg, NULL);
	  SendDlgItemMessage(hDlg, IDD_NAME, EM_LIMITTEXT, sizeof(szPath)-1, 0L);
	  break;

      case WM_COMMAND:
	  switch (wParam)
	    {
	      case IDD_HELP:
	      	  goto DoHelp;

	      case IDCANCEL:
		  EndDialog(hDlg, FALSE);
		  break;

	      case IDOK:
	      	  
		  GetDlgItemText(hDlg, IDD_NAME, szPath, sizeof(szPath));

		  EndDialog(hDlg, TRUE);

		  // parse out any quoted strings

		  GetNextFile(szPath, szPath, sizeof(szPath));

		  QualifyPath(szPath);

		  hdlgProgress = hDlg;
		  if (NetCheck(szPath,WNDN_MKDIR) == WN_SUCCESS)
		    {
		      FixAnsiPathForDos(szPath);

		      ret = CreateDirectory(hDlg, szPath);
		      if (ret && ret!=DE_OPCANCELLED)
			{
			  if (WFIsDir(szPath))
			      ret = IDS_MAKEDIREXISTS;
			  else
			      ret += IDS_REASONS;

			  GetWindowText(hDlg, szTitle, sizeof(szTitle));
			  LoadString(hAppInstance, ret, szMessage, sizeof(szMessage));
			  MessageBox(hwndFrame, szMessage, szTitle, MB_OK | MB_ICONSTOP);
			}
		    }
		  break;

	      default:
		  return FALSE;
	    }
	  break;

       default:

       	  if (wMsg == wHelpMessage) {
DoHelp:
		WFHelp(hDlg);

		return TRUE;
	  } else
	  	return FALSE;
     }
  return TRUE;
}
