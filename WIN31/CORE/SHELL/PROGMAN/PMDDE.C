/****************************************************************************/
/*									    */
/*  PMDDE.C -								    */
/*									    */
/*	Windows Program Starter DDE Routines				    */
/*									    */
/****************************************************************************/

#include "progman.h"
#include "dde.h"

#ifdef DEBUG
#define DBG(x) DebugF x
#else
#define DBG(x)
#endif

// application names
char szShell[] = "Shell";

// topics
char szIcons[] = "AppProperties";

// items
char szGroupList[] = "Groups";
char szGetIcon[] = "GetIcon";
char szGetTitle[] = "GetDescription";
char szGetDir[] = "GetWorkingDir";

BOOL fForcePoint = FALSE;		// used for replacement
POINT ptForce;

typedef struct tagICONHEADER
  {
    int reserved1;
    int reserved2;
    int cx;
    int cy;
    int cbWidth;  /* Bytes per row, accounting for word alignment. */
    BYTE Planes;
    BYTE BitsPixel;
  } ICONHEADER, FAR *LPICONHEADER;

// Internal to USER.
extern VOID FAR PASCAL GetInternalIconHeader(LPSTR lpRealIconHeader,
      LPICONHEADER lpFakeIconHeader);

typedef struct _datadde
  {
    unsigned unused:12,
	     fResponse:1,
	     fRelease:1,
	     reserved:1,
	     fAckReq:1;
    WORD cfFormat;
  } DATADDE;

typedef struct _aaronicon
  {
    DATADDE dd;
    WORD cxIcon;
    WORD cyIcon;
    BYTE planes;
    BYTE bpp;
    DWORD iAndPlane;
    DWORD iXorPlane;
  } AARONICON;


LPSTR NEAR PASCAL SkipWhite(LPSTR lpsz);
LPSTR NEAR PASCAL GetCommandName(LPSTR lpCmd, LPSTR lpFormat, WORD FAR *lpW);
LPSTR NEAR PASCAL GetOneParameter(LPSTR lpCmd, WORD FAR *lpW);
HANDLE NEAR PASCAL GetDDECommands(LPSTR lpCmd, LPSTR lpFormat);

/*--------------------------------------------------------------------------*/
/*									    */
/*  DDEFail() - 							    */
/*									    */
/*--------------------------------------------------------------------------*/

void near pascal DDEFail(HWND hWnd, WORD wParam, LONG lParam)
{
    PostMessage(wParam, WM_DDE_ACK, hWnd, MAKELONG(ACK_NEG, HIWORD(lParam)));
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  SkipWhite() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Returns a pointer to the first non-whitespace character in a string. */

LPSTR NEAR PASCAL SkipWhite(LPSTR lpsz)
{
#ifdef DBCS
  /* prevent sign extension in case of DBCS */
  while (*lpsz && (unsigned char)*lpsz <= ' ')
      lpsz++;
#else
  while (*lpsz && *lpsz <= ' ')
      lpsz++;
#endif

  return(lpsz);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetCommandName() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Extracts an alphabetic string and looks it up in a list of possible
 * commands, returning a pointer to the character after the command and
 * sticking the command index somewhere.
 *
 * lpFormat string syntax:
 *     cmd\0cmd\0...\0\0
 */

LPSTR NEAR PASCAL GetCommandName(LPSTR lpCmd, LPSTR lpFormat, WORD FAR *lpW)
{
  register char chT;
  register WORD iCmd = 0;
  LPSTR 	lpT;

  /* Eat any white space. */
  lpT = lpCmd = SkipWhite(lpCmd);

  /* Find the end of the token. */
  while (IsCharAlpha(*lpCmd))
      lpCmd++;

  /* Temporarily NULL terminate it. */
  chT = *lpCmd;
  *lpCmd = NULL;

  /* Look up the token in a list of commands. */
  *lpW = 0xFFFF;
  while (*lpFormat)
    {
      if (!lstrcmpi(lpFormat, lpT))
	{
	  *lpW = iCmd;
	  break;
	}
      iCmd++;
      while (*lpFormat++)
	  ;
    }

  *lpCmd = chT;

  return(lpCmd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetOneParameter() - 						    */
/*									    */
/*--------------------------------------------------------------------------*/

/*  Reads a parameter out of a string removing leading and trailing whitespace.
 *  Terminated by , or ).  ] [ and ( are not allowed.  Exception: quoted
 *  strings are treated as a whole parameter and may contain []() and ,.
 *  Places the offset of the first character of the parameter into some place
 *  and NULL terminates the parameter.
 */

LPSTR NEAR PASCAL GetOneParameter(LPSTR lpCmd, WORD FAR *lpW)
{
  LPSTR     lpT;

  switch (*lpCmd)
    {
      case ',':
	  *lpW = LOWORD(lpCmd);
	  *lpCmd++ = NULL;		/* comma: becomes a NULL string */
	  break;

      case '"': 			/* quoted string... trim off " */
	  ++lpCmd;
	  *lpW = LOWORD(lpCmd);
	  while (*lpCmd && *lpCmd != '"')
	      lpCmd++;
	  if (!*lpCmd)
	      return(NULL);
	  *lpCmd++ = NULL;
	  lpCmd = SkipWhite(lpCmd);

// REVIEW I don't understand this bit so I'm taking it out and replacing it.
#if 0
	  if (*lpCmd != ',')		/* must be a comma after it */
	      return(NULL);

	  lpCmd++;
#else
// REVIEW This is what I think should happen, if there's a comma next then
// skip over it, else just go on as normal.
          if (*lpCmd == ',')
              lpCmd++;
#endif

	  break;

      case ')':
	  return(lpCmd);		/* we ought not to hit this */

      case '(':
      case '[':
      case ']':
	  return(NULL); 		/* these are illegal */

      default:
	  lpT = lpCmd;
	  *lpW = LOWORD(lpT);

	  while (*lpCmd && *lpCmd != ',' && *lpCmd != ')')
	    {
	      /* Check for illegal characters. */
	      if (*lpCmd == ']' || *lpCmd == '[' || *lpCmd == '(' )
		  return(NULL);

	      /* Remove trailing whitespace */
#ifdef DBCS
              /* prevent sign extension */
	      if ((unsigned char)*lpCmd > ' ')
		  lpT = lpCmd;
#else
	      if (*lpCmd > ' ')
		  lpT = lpCmd;
#endif

#ifdef	DBCS
	      lpCmd = AnsiNext(lpCmd);
#else
	      lpCmd++;
#endif
	    }

	  /* Eat any trailing comma. */
	  if (*lpCmd == ',')
	      lpCmd++;

	  /* NULL terminator after last nonblank character -- may write over
	   * terminating ')' but the caller checks for that because this is
	   * a hack.
	   */
#ifdef DBCS
          lpT[IsDBCSLeadByte(*lpT) ? 2:1] = NULL;
#else
	  *++lpT = NULL;
#endif
	  break;
    }

  /* Return next unused character. */
  return(lpCmd);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  GetDDECommands() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/*  Called with: far pointer to a string to parse and a far pointer to a
 *  list of sz's containing the allowed function names.
 *  The function returns a global handle to an array of words containing
 *  one or more command definitions.  A command definition consists of
 *  a command index, a parameter count, and that number of offsets.  Each
 *  offset is an offset to a parameter in lpCmd which is now zero terminated.
 *  The list of command is terminated with -1.
 *  If there was a syntax error the return value is NULL.
 *  Caller must free block.
 */

HANDLE NEAR PASCAL GetDDECommands(LPSTR lpCmd, LPSTR lpFormat)
{
  register WORD     cParm;
  WORD		    cCmd = 0;
  register HANDLE   hDDECmds;
  WORD FAR	    *lpW = NULL;

  /* Will allow up to 128 words, 64 single command (less with parms). */
  hDDECmds = GlobalAlloc(GHND, 256L);
  if (!hDDECmds)
      return(NULL);

  /* Get pointer to array. */
  lpW = (WORD FAR *)GlobalLock(hDDECmds);

  while (*lpCmd)
    {
      /* Skip leading whitespace. */
      lpCmd = SkipWhite(lpCmd);

      /* Are we at a NULL? */
      if (!*lpCmd)
	{
	  /* Did we find any commands yet? */
	  if (cCmd)
	      goto GDEExit;
	  else
	      goto GDEErrExit;
	}

      /* Each command should be inside square brackets. */
      if (*lpCmd != '[')
	  goto GDEErrExit;
      lpCmd++;

      /* Get the command name. */
      lpCmd = GetCommandName(lpCmd, lpFormat, lpW);
      if (*lpW == 0xFFFF)
	  goto GDEErrExit;

      lpW++;

      /* Start with zero parms. */
      cParm = 0;
      lpCmd = SkipWhite(lpCmd);

      /* Check for opening '(' */
      if (*lpCmd == '(')
	{
	  lpCmd++;

	  /* Skip white space and then find some parameters (may be none). */
	  lpCmd = SkipWhite(lpCmd);

	  while (*lpCmd != ')')
	    {
	      if (!*lpCmd)
		  goto GDEErrExit;

	      /* Get the parameter. */
	      if (!(lpCmd = GetOneParameter(lpCmd, lpW + (++cParm))))
		  goto GDEErrExit;

	      /* HACK: Did GOP replace a ')' with a NULL? */
	      if (!*lpCmd)
		  break;

	      /* Find the next one or ')' */
	      lpCmd = SkipWhite(lpCmd);
	    }

	  lpCmd = AnsiNext(lpCmd);

	  /* Skip the terminating stuff. */
	  lpCmd = SkipWhite(lpCmd);
	}

      /* Set the count of parameters and then skip the parameters. */
      *lpW++ = cParm;
      lpW += cParm;

      /* We found one more command. */
      cCmd++;

      /* Commands must be in square brackets. */
      if (*lpCmd != ']')
	  goto GDEErrExit;
      lpCmd++;
    }

GDEExit:
  /* Terminate the command list with -1. */
  *lpW = 0xFFFF;

  GlobalUnlock(hDDECmds);
  return(hDDECmds);

GDEErrExit:
  GlobalUnlock(hDDECmds);
  GlobalFree(hDDECmds);
  return(NULL);
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  ExecuteHandler() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

/* Handles WM_DDE_EXECUTE messages... */

BOOL NEAR PASCAL ExecuteHandler(HANDLE hString)
{
  register HWND     hwndT;
  LPSTR 	    lpT;
  LPSTR 	    lpString;
  register HANDLE   hCmd;
  WORD FAR	    *lpwCmd;
  BOOL		    bRet = FALSE;
  
  /* Lock the command string. */
  lpString = GlobalLock(hString);
  if (!(HIWORD(lpString)))
      return(FALSE);

  DBG(("pm.eh: %s\n\r", lpString));

  bInDDE = TRUE;

  /* Parse the commands. */
  hCmd = GetDDECommands(lpString, (LPSTR)"CreateGroup\0AddItem\0DeleteGroup\0ExitProgman\0ShowGroup\0DeleteItem\0ReplaceItem\0Reload\0");
  if (!hCmd)
      goto DEHErrExit1;

  /* Lock the list of commands and parameter offsets. */
  lpwCmd = (WORD FAR *)GlobalLock(hCmd);

  /* Execute each command. */
  while (*lpwCmd != 0xFFFF)
    {
      switch (*lpwCmd++)
	{
	  case 0:
	    {
	      WORD	fGroupFile  = FALSE;
	      LPSTR	lpGroupFile = NULL;

	      /* [ CreateGroup ( groupname [, groupfile] ) ] */

              DBG(("PM.EH: DDE CreateGroup...\n\r"));

	      /* Make sure that we have 1-2 parameters. */
	      if (*lpwCmd == 2)
		  fGroupFile = TRUE;
	      else if (*lpwCmd != 1)
		  goto DEHErrExit;

	      lpwCmd++;

	      /* Get a pointer to the group name. */
	      lpT = (LPSTR)MAKELONG(*lpwCmd++, HIWORD(lpString));

              // Delimit it.
              if (lstrlen(lpT) > MAXGROUPNAMELEN)
                  *(lpT+MAXGROUPNAMELEN) = '\0';

	      if (fGroupFile)
		  lpGroupFile = (LPSTR)MAKELONG(*lpwCmd++,HIWORD(lpString));
	      else
		  lpGroupFile = NULL;

	      /* Search for the group... if it already exists, activate it. */
	      hwndT = GetWindow(hwndMDIClient, GW_CHILD);
	      while (hwndT)
		{
		  /* Skip icon titles. */
		  if (!GetWindow(hwndT, GW_OWNER))
		    {
		      /* Compare the group title with the request. */
		      GetWindowText(hwndT, szMessage, sizeof(szMessage));
                      DBG(("pm.eh: Create group, cmp %s  and %s \n\r", (LPSTR) szMessage, (LPSTR) lpT));
		      if (!lstrcmpi(lpT, szMessage))
			{
			  BringWindowToTop(hwndT);
			  break;
			}
		    }   
        
		  hwndT = GetWindow(hwndT, GW_HWNDNEXT);
		}

	      /* If we didn't find it, add it. */
	      if (!hwndT) {

	      	  char szGroup[MAXITEMPATHLEN+1];	// File name.
		  char szTemp[MAXGROUPNAMELEN+1];       // Group name.

                  DBG(("pm.eh: Group not found - creating it...\n\r"));

		  if (!lpGroupFile)
		  	szGroup[0] = NULL;
		  else
		      	lstrcpy(szGroup, lpGroupFile);

		  
                  lstrcpy(szTemp, lpT);
		  CreateNewGroup(szGroup, szTemp);
	      }
#ifdef DEBUG
              else {
                  DBG(("pm.eh: Group found.\n\r"));
              }
#endif

	      break;
	    }

	  case 1:
	    {
	      WORD	cParm;
	      WORD	iIcon;
	      POINT	pt;
	      LPPOINT	lppt;
	      BOOL	bActivate;
	      BOOL	fMinimize;
	      WORD	wHotKey;
              char      szExpPath[MAXITEMPATHLEN+1];
              char      szExpDir[MAXITEMPATHLEN+1];

	      /* [ AddItem (command,name,icopath,index,pointx,pointy,
			    defdir,hotkey,fminimize) ] */

              DBG(("PM.EH: DDE AddItem...\n\r"));

	      /* There must be at least a command string. */
	      if ((cParm = *lpwCmd++) < 1)
		  goto DEHErrExit;

	      /* Make sure we have a reasonable number of parameters. */
	      if (cParm == 5 || cParm > 9)
		  goto DEHErrExit;

	      /* If all else fails, there must be a command string! */
	      lpT = (LPSTR)MAKELONG(*lpwCmd++, HIWORD(lpString));
	      if (!*lpT)
		  goto DEHErrExit;

	      lstrcpy(szPathField, lpT);
              lstrcpy(szExpPath, szPathField);
              DoEnvironmentSubst(szExpPath, sizeof(szExpPath));
              StripArgs(szExpPath);
//	      SpiffUp(szPathField, FALSE);

	      /* Look for the name field. */
	      szNameField[0] = NULL;
	      if (cParm > 1)
		{
		  /* Get the next parameter. */
		  *(WORD*)&lpT = *lpwCmd++;
		  if (lstrlen(lpT) > MAXITEMNAMELEN)
		      lpT[MAXITEMNAMELEN] = NULL;
		  lstrcpy(szNameField, lpT);
		}

#if 0
	      /* If none given, generate one from the command. */
	      if (szNameField[0] == NULL)
		{
		  char	*p, *p2, *p3;

		  lstrcpy(szNameField, szExpPath);
		  SpiffUp(szNameField, TRUE);
		  p = p2 = szNameField;
		  while (*p)
		    {
		      if (*p == '\\')
			  p2 = p+1;
		      else if (*p == '.')
			  p3 = p;
#ifdef	DBCS
		      p = (PSTR)LOWORD(AnsiNext(p));
#else
		      p++;
#endif
		    }
		  *p3 = NULL;
		  lstrcpy(szNameField, p2);
		  AnsiLower(szNameField+1);
		}
#endif
              if (szNameField[0] == NULL)
                {
                // NB Use the unexpanded path.
                BuildDescription(szNameField, szPathField);
                }

	      /* Look for the icon's path. */
	      szIconPath[0] = NULL;
	      if (cParm > 2)
		{
		  *(WORD*)&lpT = *lpwCmd++;
		  lstrcpy(szIconPath,lpT);
		}
              else
                  szIconPath[0] = '\0';

	      /* Get the icon index. */
	      if (cParm > 3)
		{
		  *(WORD*)&lpT = *lpwCmd++;
		  iIcon = atoi(lpT);
		}
	      else
		  iIcon = 0;

	      /* Get the point :)  Note x cannot be specified alone. */
	      if (cParm > 4)
		{
		  *(WORD*)&lpT = *lpwCmd++;
		  pt.x = atoi(lpT);
		  *(WORD*)&lpT = *lpwCmd++;
		  pt.y = atoi(lpT);
		  lppt = (LPPOINT)&pt;
		}
	      else
		  lppt = (LPPOINT)NULL;

	      if (fForcePoint)
		{
		  lppt = &ptForce;
		  fForcePoint = FALSE;
		}

	      if (iIcon >= 666)
		{
		  iIcon -= 666;
		  bActivate = FALSE;
		}
	      else
		  bActivate = TRUE;

	      /* look to see if there is a default directory
	       */
	      if (cParm > 6)
		{
		  *(WORD*)&lpT = *lpwCmd++;
                  lstrcpy(szDirField, lpT);
                  lstrcpy(szExpDir, lpT);
                  DoEnvironmentSubst(szExpDir, sizeof(szExpDir));
                  StripArgs(szExpDir);
		}
	      else
                {
                  szDirField[0] = '\0';
                }

              // If the directory is null then use the path bit
              // of the command line.  (Unexpanded). 
              if (!*szDirField)
                  {
                  GetDirectoryFromPath(szPathField, szDirField);
                  lstrcpy(szExpDir, szDirField);
                  }

              // Now we have a path and a directory we handle unspecified
              // icons.
              if (!*szIconPath)
                {
                  FindExecutable(szExpPath, szExpDir, szIconPath);
                }
              

	      /* hotkey
	       */
	      if (cParm > 7)
		{
		  *(WORD*)&lpT = *lpwCmd++;
		  wHotKey = atoi(lpT);
		}
	      else
		  wHotKey = 0;

	      /* fminimize
	       */
	      if (cParm > 8)
		{
		  *(WORD*)&lpT = *lpwCmd++;
		  fMinimize = atoi(lpT);
		}
	      else
		  fMinimize = FALSE;

	      /* Now add the new item!!! */
	      if (!CreateNewItem(pCurrentGroup->hwnd,
		      szNameField, szPathField,
		      szIconPath, szDirField, wHotKey, fMinimize,
		      iIcon, NULL, lppt, bActivate))
		  goto DEHErrExit;

              // Update scrollbars.
              if ((bAutoArrange) && (!bAutoArranging))
                  ArrangeItems(pCurrentGroup->hwnd);
              else if (!bAutoArranging)
                  CalcGroupScrolls(pCurrentGroup->hwnd);

	      break;
	    }

	  case 2:
	      /* [ DeleteGroup (group_name) ] */

              DBG(("PM.EH: DDE DeleteGroup...\n\r")); 

	      /* Make sure that we have 1 parameter. */
	      if (*lpwCmd++ != 1)
		  goto DEHErrExit;

	      /* Get a pointer to the group name. */
	      lpT = (LPSTR)MAKELONG(*lpwCmd++, HIWORD(lpString));

	      /* Search for the group... */
	      hwndT = GetWindow(hwndMDIClient, GW_CHILD);
	      while (hwndT)
		{
		  /* Skip icon titles. */
		  if (!GetWindow(hwndT, GW_OWNER))
		    {
		      /* Compare the group title with the request. */
		      GetWindowText(hwndT, szMessage, sizeof(szMessage));
		      if (!lstrcmpi(lpT, szMessage))
			{
			  DeleteGroup(hwndT);
			  break;
			}
		    }
		  hwndT = GetWindow(hwndT, GW_HWNDNEXT);
		}

	      /* If we didn't find it, report the error. */
	      if (!hwndT)
		  goto DEHErrExit;
	      break;

	  case 3:
	      /* [ ExitProgman (bSaveGroups) ] */

              DBG(("PM.EH: DDE ExitProgman...\n\r")); 

	      /* Cannot use this command if PROGMAN is the Shell app. */
	      if (bExitWindows)
		  goto DEHErrExit;

	      /* Make sure that we have 1 parameter. */
	      if (*lpwCmd++ != 1)
		  goto DEHErrExit;

	      /* Get a pointer to the parm. */
	      lpT = (LPSTR)MAKELONG(*lpwCmd++, HIWORD(lpString));

	      if (*lpT == '1')
		      WriteINIFile();

	      PostMessage(hwndProgman, WM_CLOSE, 0, 0L);
	      break;

	  case 4:
	      /* [ ShowGroup (group_name, wShowParm) ] */

              DBG(("PM.EH: DDE ShowGroup...\n\r")); 

	      /* Make sure that we have 2 parameters. */
	      if (*lpwCmd++ != 2)
		  goto DEHErrExit;

	      /* Get a pointer to the group name. */
	      lpT = (LPSTR)MAKELONG(*lpwCmd++, HIWORD(lpString));

	      /* Search for the group... */
	      hwndT = GetWindow(hwndMDIClient, GW_CHILD);
	      while (hwndT)
		{
		  /* Skip icon titles. */
		  if (!GetWindow(hwndT, GW_OWNER))
		    {
		      /* Compare the group title with the request. */
		      GetWindowText(hwndT, szMessage, sizeof(szMessage));
		      if (!lstrcmpi(lpT, szMessage))
			{
			  /* Get the ShowWindow parameter. */
			  *(WORD*)&lpT = *lpwCmd++;
			  ShowWindow(hwndT, atoi(lpT));
			  break;
			}
		    }
		  hwndT = GetWindow(hwndT, GW_HWNDNEXT);
		}

	      /* If we didn't find it, report the error. */
	      if (!hwndT)
		  goto DEHErrExit;
	      break;

	  case 6:
	    {
              DBG(("PM.EH: DDE Replace Item...\n\r")); 

	      /* [ ReplaceItem (item_name) ] */
	      fForcePoint = TRUE;
	      ptForce.x = -1;	// in case we don't really find this
	      ptForce.y = -1;

	      /* fall thru */
	    }

	  case 5:
	    {
	      PITEM pItem;
	      LPGROUPDEF lpgd;
	      LPITEMDEF lpid;

	      /* [ DeleteItem (item_name) ] */

	      /* exactly one parameter
	       */
              DBG(("PM.EH: DDE DeleteItem...\n\r")); 

	      if (*lpwCmd++ != 1)
		  goto DEHErrExit;

	      lpT = (LPSTR)MAKELONG(*lpwCmd++, HIWORD(lpString));

	      lpgd = LockGroup(pCurrentGroup->hwnd);
	      if (!lpgd)
		  goto DEHErrExit;

	      for (pItem = pCurrentGroup->pItems; pItem; pItem = pItem->pNext)
		{
		  lpid = ITEM(lpgd,pItem->iItem);
		  if (!lstrcmpi(PTR(lpid->pName),lpT))
		    {
		      ptForce.x = pItem->rcIcon.left;
		      ptForce.y = pItem->rcIcon.top;
		      UnlockGroup(pCurrentGroup->hwnd);
		      DeleteItem(pCurrentGroup,pItem);
		      break;
		    }
		}
	      if (!pItem)
		{
		  UnlockGroup(pCurrentGroup->hwnd);
		  goto DEHErrExit;
		}

	      break;
	    }

	  case 7:
	    {
	      /* [ Reload ] */
	      WORD fAll;

              DBG(("PM.EH: DDE ReloadGroup...\n\r")); 

	      if (!*lpwCmd)
		  fAll = TRUE;
	      else if (*lpwCmd == 1)
		  fAll = FALSE;
	      else
		  goto DEHErrExit;

	      lpwCmd++;

	      if (fAll)
		{
		  HWND hwndT;

		  ShowWindow(hwndMDIClient, SW_HIDE);
		  ValidateRect(hwndProgman,NULL);

		  /* unload all the groups!
		   */
		  for (hwndT =	GetWindow(hwndMDIClient, GW_CHILD);
		      hwndT;
		      hwndT = GetWindow(hwndMDIClient, GW_CHILD))
		    {
		      /* Skip icon titles. */
		      while (GetWindow(hwndT, GW_OWNER))
			{
			  hwndT = GetWindow(hwndT,GW_HWNDNEXT);
			  if (!hwndT)
			      break;
			}

		      if (hwndT)
			  UnloadGroupWindow(hwndT);
		    }

		  LoadAllGroups();
		  ShowWindow(hwndMDIClient,SW_SHOW);
		}
	      else
		{
		  char szT[MAXITEMPATHLEN+1];
		  WORD idGroup;
		  PGROUP pGroup;
		  HWND hwndT;

		  /* get the name to reload
		   */
		  lpT = (LPSTR)MAKELONG(*lpwCmd++, HIWORD(lpString));

		  /* search for it
		   */
		  for (hwndT = GetWindow(hwndMDIClient, GW_CHILD);
		      hwndT;
		      hwndT = GetWindow(hwndT, GW_HWNDNEXT))
		    {
		      /* Skip icon titles. */
		      if (GetWindow(hwndT, GW_OWNER))
			  continue;

		      /* Compare the group title with the request. */
		      GetWindowText(hwndT, szT, MAXGROUPNAMELEN+1);
		      if (lstrcmpi(lpT, szT))
			  continue;

		      /* we found the group.  Unload and reload it.
		       */
		      pGroup = (PGROUP)GetWindowWord(hwndT,GWW_PGROUP);
		      lstrcpy(szT,pGroup->szPath);
		      idGroup = pGroup->wIndex;
		      UnloadGroupWindow(hwndT);
		      LoadGroupWindow(szT,idGroup);
		      break;
		    }
		  if (!hwndT)
		      goto DEHErrExit;
		}
	      break;
	    }

	  default:
	      goto DEHErrExit;
	}
    }

  /* 't all woiked! */
  bRet = TRUE;

DEHErrExit:
  GlobalUnlock(hCmd);
  GlobalFree(hCmd);

DEHErrExit1:
  GlobalUnlock(hString);

  bInDDE = FALSE;

#ifdef DEBUG
  if (!bRet)
      DBG(("pm.eh: Command failed.\n\r"));
#endif


  return bRet;
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  InitRespond() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void near pascal InitRespond(
    HANDLE hWnd,
    WORD wParam,
    LONG lParam,
    PSTR szApp,
    PSTR szTopic,
    BOOL fBCReply       // Whether or not to reply to a broadcast message.      
                        // ie a null app string.
    )
{
    ATOM atom1, atom2;

    atom1 = GlobalAddAtom(szApp);
    atom2 = GlobalAddAtom(szTopic);

    if ( (!LOWORD(lParam) && fBCReply) || (LOWORD(lParam) == atom1) )
      {
	if ( !HIWORD(lParam) || (HIWORD(lParam) == atom2) )
          {
            // The DDE_INIT applies to us...
            DBG(("pm.ir: Sending an ACK (%s, %s)...\n\r", (LPSTR) szApp, (LPSTR) szTopic));
            SendMessage((HWND)wParam, WM_DDE_ACK, hWnd, MAKELONG(atom1, atom2));
            // Don't delete the atoms.
            return;
          }
      }
    // The dde_init didn't apply to us.
    GlobalDeleteAtom(atom1);
    GlobalDeleteAtom(atom2);
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  GroupRequest() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void near pascal GroupRequest(HWND hWnd, WORD wParam, LONG lParam)
{
    DWORD     cb;
    LPSTR     lpT;
    register HANDLE   hT;
    register PGROUP   pGroup;
    WORD     cbTitle;

    if (LOWORD(lParam) != CF_TEXT)
      {
	DDEFail(hWnd,wParam,lParam);
	return;
      }

    cb = 2 * sizeof(WORD) + 2;
    hT = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, cb);
    if (!hT)
      {
	DDEFail(hWnd,wParam,lParam);
	return;
      }

    /* Ask the client to release the data and inform him that this
     * is in response to a request message.  Clipboard format is
     * plain text.
     */
    lpT = GlobalLock(hT);
    ((WORD FAR *)lpT)[0] = 3 << 12;
    ((WORD FAR *)lpT)[1] = CF_TEXT;
    ((WORD FAR *)lpT)[2] = 0;
    GlobalUnlock(hT);

    /* Go through the list of groups appending the name of each
     * group as a line in the shared memory item.
     */
    for (pGroup=pFirstGroup; pGroup; pGroup = pGroup->pNext)
      {
        cbTitle = GetWindowTextLength(pGroup->hwnd);
	cb += 2 + cbTitle;
	if (!GlobalReAlloc(hT, cb, GMEM_MOVEABLE))
	  {
	    GlobalFree(hT);
	    DDEFail(hWnd,wParam,lParam);
	    return;
	  }

	lpT = GlobalLock(hT) + 2 * sizeof(WORD);
	lpT += lstrlen(lpT);

	/* we've already allocated it to be large enough...
	 */
	GetWindowText(pGroup->hwnd,lpT,cbTitle+2);
	lstrcat(lpT, "\r\n");
	GlobalUnlock(hT);
      }

    PostMessage(wParam, WM_DDE_DATA, hWnd, MAKELONG(hT, HIWORD(lParam)));
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  FindIconProp() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void near pascal FindIconProp(
    HWND hWnd,
    WORD wParam,
    LONG lParam,
    WORD iProp)
{
    PGROUP pGroup;
    PITEM pItem;
    LPGROUPDEF lpgd;
    LPITEMDEF lpid;
    WORD wMsg = WM_DDE_ACK;
    HANDLE hData;
    AARONICON FAR * lpai;
    DDEDATA FAR * lpdd;
    ICONHEADER ihTemp;
    WORD cb;
    LPSTR lpS;
    LPSTR lpD;
    HWND hwndT;
    char szCommand[256];
    char szDefDir[128];

    // Check if we're in the the middle of an exec of an item.
    if (fInExec && pExecingItem)
      {
        DBG(("pm.fip: In Exec...\n\r"));
	pGroup = pExecingGroup;
	pItem = pExecingItem;
	goto GotIt;
      }

    // use the mdi window list to get the z-order

    for (hwndT=GetWindow(hwndMDIClient, GW_CHILD); hwndT; hwndT=GetWindow(hwndT, GW_HWNDNEXT))
      {
        if (GetWindow(hwndT, GW_OWNER))
    	  continue;

      	pGroup = (PGROUP)GetWindowWord(hwndT, GWW_PGROUP);

	for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
	  {
	    if (pItem->hLastRun == LOWORD(lParam))
	      {
		goto GotIt;
	      }
	  }
      }

Fail:
    /* didn't find it; fail
     */
    PostMessage(wParam,wMsg,hWnd,MAKELONG(0,HIWORD(lParam)));
    DBG(("PM.FIP: DDE info request failed, can't find item or general failure.\n\r"));
    return;

GotIt:
    /* from now on, we say use default instead of not me
     */
    wMsg = WM_DDE_DATA;

    lpgd = LockGroup(pGroup->hwnd);
    if (!lpgd)
	goto Fail;

    lpid = ITEM(lpgd,pItem->iItem);

    switch (iProp)
      {
    case 1:
	cb = sizeof(AARONICON) + lpid->cbANDPlane + lpid->cbXORPlane;
	break;
    case 2:
	cb = sizeof(DDEDATA) + lstrlen(PTR(lpid->pName));
	break;
    case 3:
	GetItemCommand(pGroup,pItem,szCommand,szDefDir);
	AnsiToOem(szDefDir, szDefDir);
	DoEnvironmentSubst(szDefDir, sizeof(szDefDir));
	OemToAnsi(szDefDir, szDefDir);
	AnsiUpper(szDefDir);
	cb = sizeof(DDEDATA) + lstrlen(szDefDir);
	break;
    default:
	goto Fail;
      }

    hData = GlobalAlloc(GMEM_DDESHARE|GMEM_MOVEABLE|GMEM_ZEROINIT,(DWORD)cb);
    if (!hData)
      {
	UnlockGroup(pGroup->hwnd);
	goto Fail;
      }

    lpdd = (DDEDATA FAR *)GlobalLock(hData);
    lpdd->fResponse = TRUE;
    lpdd->fRelease = TRUE;
    lpdd->cfFormat = CF_TEXT;

    switch (iProp)
      {
    case 1:
	if (!lpid->cbHeader)
          {
            // This icon is toast.
            DBG(("PM.FIP: Requested icon is corrupted.\n\r"));
            GlobalUnlock(hData);
            UnlockGroup(pGroup->hwnd);
            goto Fail;
          }
            
        lpai = (AARONICON FAR *)lpdd;
        // Use the real icon dimensions.
        GetInternalIconHeader((LPSTR)PTR(lpid->pHeader), &ihTemp);
        lpai->cxIcon = ihTemp.cx;
        lpai->cyIcon = ihTemp.cy;
	lpai->planes = ihTemp.Planes;
	lpai->bpp = ihTemp.BitsPixel;
	lpai->iAndPlane = sizeof(AARONICON);
	lpai->iXorPlane = sizeof(AARONICON) + lpid->cbANDPlane;

	lpD = (LPSTR)(lpai+1);
	lpS = PTR(lpid->pANDPlane);
	cb = lpid->cbANDPlane;
	while (cb--)
	  {
	    *lpD++ = *lpS++;
	  }
	lpS = PTR(lpid->pXORPlane);
	cb = lpid->cbXORPlane;
	while (cb--)
	  {
	    *lpD++ = *lpS++;
	  }
        DBG(("PM.FIP: DDE returning icon info about %x.\n\r", LOWORD(lParam)));
	break;

    case 2:
	lstrcpy(lpdd->Value,PTR(lpid->pName));
        DBG(("PM.FIP: DDE return name info (%s) about %x.\n\r", (LPSTR) lpdd->Value, LOWORD(lParam)));
	break;

    case 3:
	lstrcpy(lpdd->Value,szDefDir);
        DBG(("PM.FIP: DDE return dir info (%s) about %x.\n\r", (LPSTR) lpdd->Value, LOWORD(lParam)));
	break;
      }

    GlobalUnlock(hData);
    UnlockGroup(pGroup->hwnd);

    PostMessage(wParam,WM_DDE_DATA,hWnd,MAKELONG(hData,HIWORD(lParam)));
}


/*--------------------------------------------------------------------------*/
/*									    */
/*  AddStringToSeg() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL AddStringToSeg(
    HANDLE hT,
    LPINT lpcb,
    LPSTR lpsz,
    WORD wT,
    BOOL fCR)
{
    char szT[10];
    WORD cb;
    LPSTR lp;

    if (!lpsz)
      {
	wsprintf(szT,"%d",wT);
	lpsz = szT;
	wT = 0;
      }

    cb = lstrlen(lpsz) + (wT?2:0) + (fCR?2:1);

    if (!GlobalReAlloc(hT,*lpcb+cb,GMEM_MOVEABLE|GMEM_ZEROINIT))
      {
	GlobalFree(hT);
	return FALSE;
      }

    lp = GlobalLock(hT) + *lpcb - 2;
    if (wT)
	*lp++ = '"';
    lstrcpy(lp,lpsz);
    lp += lstrlen(lp);
    if (wT)
	*lp++ = '"';

    if (fCR)
      {
	*lp++ = '\r';
	*lp++ = '\n';
      }
    else
	*lp++ = ',';
    *lp = 0;
    GlobalUnlock(hT);

    *lpcb += cb;

    return TRUE;
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DumpGroup() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL DumpGroup(HWND hwnd, ATOM aName, HWND hwndConv, WORD cfFormat)
{
    HWND hwndGroup;
    PGROUP pGroup;
    PITEM pItem;
    LPGROUPDEF lpgd;
    LPITEMDEF lpid;
    WORD i;
    WORD cb;
    WORD hT;
    LPSTR lpT;
    int state;
    BOOL fActivated;

    if (cfFormat != CF_TEXT)
	goto Fail;

    for (hwndGroup = GetWindow(hwndMDIClient,GW_CHILD);
	 hwndGroup;
	 hwndGroup = GetWindow(hwndGroup,GW_HWNDNEXT))
      {
	if (GetWindow(hwndGroup,GW_OWNER))
	    continue;

	lpgd = LockGroup(hwndGroup);
	if (!lpgd)
	    goto Fail;

	if (aName == GlobalFindAtom(PTR(lpgd->pName)))
	    goto FoundGroup;
	UnlockGroup(hwndGroup);
      }

Fail:
    DDEFail(hwnd,hwndConv,MAKELONG(cfFormat,aName));
    return;

FoundGroup:
    pGroup = (PGROUP)GetWindowWord(hwndGroup,GWW_PGROUP);

    cb = 2 * sizeof(WORD) + 2;
    hT = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, cb);
    if (!hT)
	goto Fail;

    /* Ask the client to release the data and inform him that this
     * is in response to a request message.  Clipboard format is
     * plain text.
     */
    lpT = GlobalLock(hT);
    ((WORD FAR *)lpT)[0] = 3 << 12;
    ((WORD FAR *)lpT)[1] = CF_TEXT;
    ((WORD FAR *)lpT)[2] = 0;
    GlobalUnlock(hT);

    /* the first line is group properties
     */
    if (!AddStringToSeg(hT,&cb,PTR(lpgd->pName),TRUE,FALSE))
	goto Fail;

    if (!AddStringToSeg(hT,&cb,pGroup->szPath,FALSE, FALSE))
	goto Fail;

    /* put the number of items in
     */
    for (i = 0, pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
	i++;

#if 1
    if (!AddStringToSeg(hT,&cb,NULL,i,FALSE))
	goto Fail;

    // Return the window state as a SW_ value.
    // REVIEW not all SW_ values are supported.
    // It would be nice if there was some way to query a SW_ value
    // but I guess it would too much to ask for windows to be even remotely
    // orthogonal.  I don't know who "designed" the Windows API but it 
    // really is the worst windowing system I have ever used.
    // Luckily orthogonality doesn't affect stock prices :-)
    state = SW_SHOWNORMAL;

    if (pGroup == pCurrentGroup)
        {
        DBG(("pm.dg Group is active.\n\r"));
        fActivated = TRUE;
        }
    else
        {
        DBG(("pm.dg Group is inactive.\n\r"));
        fActivated = FALSE;
        }

    if (IsZoomed(hwndGroup))
        {
        // Maxed.
        DBG(("pm.dg Group is maxed.\n\r"));
        state = SW_SHOWMAXIMIZED;
        }
    else if (IsIconic(hwndGroup))
        {
        // Minned.
        DBG(("pm.dg Group is minned.\n\r"));
        if(fActivated)
            state = SW_SHOWMINIMIZED;
        else
            state = SW_SHOWMINNOACTIVE;
        }
    else
        {
        // It's normal.
        DBG(("pm.dg Group is normal.\n\r"));
        if(fActivated)
            state = SW_SHOWNORMAL;
        else
            state = SW_SHOWNOACTIVATE;
        }

    // Give info on the state.
    if (!AddStringToSeg(hT,&cb,NULL,state, TRUE))
	goto Fail;
#else
    if (!AddStringToSeg(hT,&cb,NULL,i,TRUE))
	goto Fail;
#endif



    /* each additional line is an item
     */
    for (pItem = pGroup->pItems; pItem; pItem = pItem->pNext)
      {
	lpid = ITEM(lpgd,pItem->iItem);

	/* name
	 */
	if (!AddStringToSeg(hT,&cb,PTR(lpid->pName),TRUE,FALSE))
	    goto Fail;

	/* command line and default directory
	 */
	GetItemCommand(pGroup,pItem,szPathField,szDirField);
	if (!AddStringToSeg(hT,&cb,szPathField,TRUE,FALSE))
	    goto Fail;
	if (!AddStringToSeg(hT,&cb,szDirField,FALSE,FALSE))
	    goto Fail;

	/* icon path
	 */
	if (!AddStringToSeg(hT,&cb,PTR(lpid->pIconPath),FALSE,FALSE))
	    goto Fail;

	/* x-y coordinates
	 */
	if (!AddStringToSeg(hT,&cb,NULL,pItem->rcIcon.left,FALSE))
	    goto Fail;

	if (!AddStringToSeg(hT,&cb,NULL,pItem->rcIcon.top,FALSE))
	    goto Fail;

	/* icon, hotkey, fminimize
	 */
	if (!AddStringToSeg(hT,&cb,NULL,lpid->iIcon,FALSE))
	    goto Fail;

	if (!AddStringToSeg(hT,&cb,NULL,GroupFlag(pGroup,pItem,ID_HOTKEY),FALSE))
	    goto Fail;

	if (!AddStringToSeg(hT,&cb,NULL,GroupFlag(pGroup,pItem,ID_MINIMIZE),TRUE))
	    goto Fail;
      }
                                                        
    PostMessage(hwndConv, WM_DDE_DATA, hwnd, MAKELONG(hT,aName));
}

// when publisher setup talks to us our queue gets full of
// otherwindowcreated, otherwindowdestroyed messages.  this
// loop processes those so the WM_DDE_EXECUTE message does not
// bounce off our full message queue.

void NEAR PASCAL EmptyQueue()
{
    MSG msg;

    // REVIEW these constants should be somewhere
    while (PeekMessage(&msg, NULL, 0xc000, 0xffff, PM_REMOVE)) {
    	DispatchMessage(&msg);
    }
}

/*--------------------------------------------------------------------------*/
/*									    */
/*  DDEMsgProc() -							    */
/*									    */
/*--------------------------------------------------------------------------*/

void FAR PASCAL DDEMsgProc(hWnd, wMsg, wParam, lParam)

HWND	hWnd;
WORD	wMsg;
WORD	wParam;
LONG	lParam;
{
  switch (wMsg)
    {
      case WM_DDE_INITIATE:
	{
	  EmptyQueue();

          DBG(("PM.DMP: DDE init...\n\r"));
	  InitRespond(hWnd,wParam,lParam,szShell,szIcons, TRUE);
	  InitRespond(hWnd,wParam,lParam,szProgman,szProgman, FALSE);
	  break;
	}

      case WM_DDE_TERMINATE:
          DBG(("PM.DMP: DDE Terminate...\n\r"));
//	  PostMessage(wParam, WM_DDE_TERMINATE, (WORD)hWnd, lParam);
     // Use send massage to stop some apps from breaking.
	  SendMessage(wParam, WM_DDE_TERMINATE, (WORD)hWnd, lParam);
	  break;

      case WM_DDE_EXECUTE:
          DBG(("PM.DMP: DDE execute...\n\r"));
	  if (ExecuteHandler(HIWORD(lParam)))
	      lParam = MAKELONG(0x8000, HIWORD(lParam));
	  else
	      lParam = MAKELONG(0x0000, HIWORD(lParam));

	  PostMessage(wParam, WM_DDE_ACK, hWnd, lParam);
	  break;

      case WM_DDE_ACK:
	  break;

      case WM_DDE_REQUEST:
	{
          DBG(("PM.DMP: DDE request...\n\r"));

	  if (HIWORD(lParam) == GlobalFindAtom(szProgman)
	      || HIWORD(lParam) == GlobalFindAtom(szGroupList))
	    {
	      GroupRequest(hWnd,wParam,lParam);
	    }
	  else if (HIWORD(lParam) == GlobalFindAtom(szGetIcon))
	    {
	      FindIconProp(hWnd,wParam,lParam,1);
	    }
	  else if (HIWORD(lParam) == GlobalFindAtom(szGetTitle))
	    {
	      FindIconProp(hWnd,wParam,lParam,2);
	    }
	  else if (HIWORD(lParam) == GlobalFindAtom(szGetDir))
	    {
	      FindIconProp(hWnd,wParam,lParam,3);
	    }
	  else
	      DumpGroup(hWnd,HIWORD(lParam),wParam,LOWORD(lParam));
	  break;
	}

      /* All other DDE messages are unsupported. */
      case WM_DDE_DATA:
      case WM_DDE_ADVISE:
      case WM_DDE_UNADVISE:
      case WM_DDE_POKE:
	  DDEFail(hWnd,wParam,lParam);
	  break;
    }
}
