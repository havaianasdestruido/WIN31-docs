/* dialogs.c - Packager-specific dialog routines.
 */
 
 /* 
     WARNING!!
     The Mail Group is currently writing code that depends on the
     structures and constants used by the Packager. Please refrain
     from making unecessary changes to the structure of Package Objects,
     and coordinate any changes with the Mail Group. A future release
     of the Packager will incorporate the OLE "object handler" code being
     written by the Mail Group.
  */

#define WIN31
#include <windows.h>
#include <shellapi.h>
#include <commdlg.h>
#include <ole.h>
#include "cmdlink.h"
#include "dialog.h"
#include "dialogs.h"
#include "icon.h"
#include "olerc.h"
#include "packager.h"
#include "pane.h"
#include "picture.h"
#include "register.h"

#define CBCUSTFILTER 40

// Prototype
BOOL NEAR PASCAL GetFileNameFromBrowse(HWND hDlg, WORD wID, PSTR szDefExt);
void NEAR PASCAL GetPathInfo(PSTR szPath, PSTR *pszLastSlash, PSTR *pszExt, WORD *plich);
void NEAR PASCAL StripArgs(PSTR szCmmdLine);

char    szStarDotEXE[] = "\\*.EXE";
char    szProgMan[] = "ProgMan.EXE";
char    szMessage[CBMESSAGEMAX];
char    szPathField[CBPATHMAX];
char    szDirField[CBPATHMAX];

/* Local variables */
FARPROC lpfnChangeCmdText = NULL;      /* Command Line... dialog function */
FARPROC lpfnChangeText = NULL;         /* Change Text... dialog function */
FARPROC lpfnInvalidLink = NULL;        /* Change Link... dialog function */
FARPROC lpfnProperties = NULL;         /* Properties... dialog function */

char    szCommand[CBCMDLINKMAX];
char    szIconPath[CBPATHMAX];
char    szIconText[CBPATHMAX];
int     iDlgIcon;

/* Internal function prototypes */
int  FAR PASCAL fnChangeCmdText(HWND, unsigned, WORD, LONG);
int  FAR PASCAL fnChangeText(HWND, unsigned, WORD, LONG);
int  FAR PASCAL fnInvalidLink(HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL fnProperties(HWND, unsigned, WORD, LONG);

extern void DeletePaneObject (int iPane, LPVOID lpobj, int objType);

//-------------------------------------------------------------------------
void NEAR PASCAL StripArgs
    // Limit a command line to just the path part.  
    // REVIEW This won't cope with quoted spaces.
    (
    PSTR szCmmdLine     // A command line.
    )
    {
    char *pch;

    // Search forward to find the first space in the cmmd line.
    #if DBCS
    for (pch = szCmmdLine; *pch; pch = AnsiNext(pch))
    #else
    for (pch = szCmmdLine; *pch; pch++)
    #endif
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
      p++;
      }
    }


//-------------------------------------------------------------------------
void NEAR PASCAL GetPathInfo
    // Get pointers and an index to specific bits of a path.
    (
    PSTR szPath,    // The path.
    PSTR *pszLastSlash, // The last backslash in the path.
    PSTR *pszExt,       // Extension part of path.
    WORD *pich      // Index of last slash.
    )
    {
    char *pch;      // Temp variable.
    WORD ich = 0;   // Temp.

    *pszExt = NULL;     // If no extension, return NULL.
    *pszLastSlash = szPath; // If no slashes, return path.
    *pich = 0;

    // Search forward to find the last backslash in the path.
    #if DBCS
    for (pch = szPath; *pch; pch = AnsiNext(pch))
    #else
    for (pch = szPath; *pch; pch++)
    #endif
    {
    if (*pch == '\\')
        {
        // Found it, record ptr to it and it's index.
        *pszLastSlash = pch;
        *pich = ich;
        }
    ich++;
    }

    // Search backwards from the end of the path looking for a dot.
    // We should be at the end of the string coz of the last search.
    #if DBCS
    for (;pch != szPath; pch = AnsiPrev(pch))
    #else
    for (;pch != szPath; pch--)
    #endif
    {
    if (*pch == '.')
        {
        *pszExt = pch;
        break;
        }
    }
    }

//-------------------------------------------------------------------------
// Use the common browser dialog to get a filename. This uses the globals
// szPathField and szDirField. szPathField is the intial path to use.
BOOL NEAR PASCAL GetFileNameFromBrowse(HWND hDlg, WORD wID, PSTR szDefExt)
{
  OPENFILENAME ofn;
  char szTitle[80];
  char szFilters[100];
  PSTR pszCF;                  // Points to filter or NULL;
  char szCustFilter[CBCUSTFILTER];
  PSTR sz, sz2;
  WORD ich;
  WORD wFilterIdx;
  WORD cbExt;                  // Length of extension in bytes.
  WORD cbCustFilter;           // Length of custom extension buffer.

  // Load filter for the browser.
  LoadString(hInst, wID, szFilters, sizeof(szFilters));
  // Convert the hashes in the filter into NULLs for the browser.
  FixupNulls(szFilters);
  // Load the title for the browser.
  LoadString(hInst, IDS_BROWSE, szTitle, sizeof(szTitle));

  // Spiff up filespec.
  SpiffUp(szPathField, TRUE);

  // Copy it.
  lstrcpy(szDirField, szPathField);

  // Remove any arguments
  StripArgs(szDirField);

  // Given a path return pointer to the filename part, the extension etc.
  // NB This won't cope with arguments tagged on the end of the path.
  GetPathInfo(szDirField, &sz, &sz2, &ich);

  // Copy the extension part into a temp variable.
  // This is what is given to the browser as the initial filename.
  // Something along the lines of *.foo
  if (sz2 != NULL)
    {
    // There's an extension.
    *szPathField = '*';
    lstrcpy(szPathField+1, sz2);
    // Set up a custom filter.
    // Basic text of the form *.foo[NULL]*.foo[NULL][NULL]
    *szCustFilter = '*';
    lstrcpy(szCustFilter+1, sz2);
    cbExt = lstrlen(szCustFilter);
    lstrcpy(szCustFilter+cbExt+1, szCustFilter);
    // Tag on another null.
    *(szCustFilter+(cbExt*2)+2) = NULL;
    // Use custom filter.
    wFilterIdx = 0;
    pszCF = szCustFilter;
    cbCustFilter = CBCUSTFILTER;
    }
  else
    {
    // No extension, use a default.
    lstrcpy(szPathField, szStarDotEXE+1);
    // Don't use custom filter.
    wFilterIdx = 1;
    pszCF = NULL;
    cbCustFilter = 0;
    }
 
  // Chop off the name part to give just the path.
  // What is left is given to the browser as the directory to use.
  // Don't strip off the last slash for things like "c:\" or "\" .
  #if DBCS
  if (
    // "c:\" stuff
    (ich == 3 && !IsDBCSLeadByte(szDirField) && *(szDirField+1) == ':')
    // or just "\"
    || (ich == 1)
    )
    {
      // Don't strip off backslash.
      sz = AnsiNext(sz);
      *sz = NULL;
    }
  #else
  if ( (ich == 3 && *(szDirField+1) == ':') || (ich == 1))
    {
      // Don't strip off backslash.
      *(sz+1) = NULL;
    }
  #endif
  else
    {
      // Do Strip off back slash.
      *sz = NULL;
    }

  // Set up info for browser.
  ofn.lStructSize = sizeof(ofn);
  ofn.hwndOwner = hDlg;
  ofn.hInstance = NULL;
  ofn.lpstrFilter = szFilters;
  ofn.lpstrCustomFilter = pszCF ? pszCF : (LPSTR)NULL;
  ofn.nFilterIndex = wFilterIdx;
  ofn.nMaxCustFilter = cbCustFilter;
  ofn.lpstrFile = szPathField;
  ofn.nMaxFile = CBPATHMAX;
  ofn.lpstrInitialDir = szDirField;
  ofn.lpstrTitle = szTitle;
  ofn.Flags = OFN_HIDEREADONLY;
  ofn.lpfnHook = NULL;
  ofn.lpstrDefExt = szDefExt;
  ofn.lpstrFileTitle = NULL;
  
  // Get a filename from the dialog, return success or failure.
  return GetOpenFileName(&ofn);
}

/*--------------------------------------------------------------------------*/
/*                                      */
/*  MyDialogBox() -                             */
/*                                      */
/*--------------------------------------------------------------------------*/

WORD FAR PASCAL MyDialogBox(idd, hwndParent, lpfnDlgProc)

WORD    idd;
HWND    hwndParent;
FARPROC lpfnDlgProc;

{
  WORD    wRet;
  FARPROC lpfn;

  lpfn = MakeProcInstance(lpfnDlgProc,hInst);
  wRet = DialogBoxAfterBlock (hInst, MAKEINTRESOURCE(idd), hwndParent, lpfn);
  FreeProcInstance(lpfn);
  return(wRet);
}

/*--------------------------------------------------------------------------*/
/*                                      */
/*  ValidatePath() -                                */
/*                                      */
/*--------------------------------------------------------------------------*/

BOOL NEAR PASCAL ValidatePath(HWND hDlg, PSTR szPath)
{
  OFSTRUCT  OF;
  register int  cDrive;
  char      szTempPath[CBPATHMAX];

  /* Verify the file's existance... */
  if (!*szPath || (OpenFile(szPath,&OF,OF_EXIST) < 0))
    {
      if (MyMessageBox(hDlg, IDS_BADPATHTITLE, IDS_BADPATHMSG, NULL, MB_OKCANCEL | MB_DEFBUTTON2 | MB_ICONEXCLAMATION) == IDCANCEL)
      return(FALSE);
    }

  /* Warn people against using removable or remote paths. */

  /* HACK:  Hard code UNC path format.  Yuck. */
  if (szTempPath[0] == '\\' && szTempPath[1] == '\\')
      goto VPWarnNet;

#ifdef  DBCS
  if (szTempPath[1] != ':' || IsDBCSLeadByte(szTempPath[0]))
      cDrive = GetCurrentDrive();
  else
      cDrive = *szTempPath - 'A';
#else
  if (szTempPath[1] != ':')
      cDrive = GetCurrentDrive();
  else
      cDrive = *szTempPath - 'A';
#endif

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
}


/*--------------------------------------------------------------------------*/
/*                                      */
/*  IconDlgProc() -                             */
/*                                      */
/*--------------------------------------------------------------------------*/

/* NOTE: Returns Icon's path in 'szIconPath' and number in 'iDlgIcon'.
 *
 *   INPUT:
 *   'szIconPath' has the default icon's path.
 *   'iDlgIcon' is set to the default icon's number.
 *
 *   'szMessage' is used as a temporary variable.
 *       'szPathField' is used as a temporary variable.
 *
 *   OUTPUT:
 *   'szIconPath' contains the icon's path.
 *   'iDlgIcon' contains the icon's number.
 */

LONG FAR PASCAL IconDlgProc(hDlg, wMsg, wParam, lParam)

register HWND   hDlg;
register WORD   wMsg;
WORD        wParam;
LONG        lParam;

{
  HICON  hTempIcon;
  int    iTempIcon;
  int    cIcons;

  switch (wMsg)
    {
      case WM_INITDIALOG:
    {
      RECT   rc;
      WORD   cy;

      SetDlgItemText(hDlg, IDD_NAME, (LPSTR)szIconPath);
      SendDlgItemMessage(hDlg, IDD_NAME, EM_LIMITTEXT, CBPATHMAX-1, 0L);

      SendDlgItemMessage(hDlg,IDD_ICON,LB_SETCOLUMNWIDTH,
                GetSystemMetrics(SM_CXICON) + 12,0L);

      wParam = GetDlgItem(hDlg,IDD_ICON);

      /* compute the hieght of the listbox based on icon dimensions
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
          lstrcpy(szPathField,szIconPath);

PutIconsInList:
      wParam = SetCursor(LoadCursor(NULL,IDC_WAIT));
      ShowCursor(TRUE);
      SendDlgItemMessage(hDlg,IDD_ICON,LB_RESETCONTENT,0,0L);

          cIcons = ExtractIcon(hInst, szPathField,-1);

      if (!cIcons)
        {
          ShowCursor(FALSE);
          SetCursor(wParam);
          MyMessageBox(hDlg, IDS_NOICONSTITLE, IDS_NOICONSMSG, NULL, MB_OK | MB_ICONEXCLAMATION);
          break;
        }

      SendDlgItemMessage(hDlg,IDD_ICON,WM_SETREDRAW,FALSE,0L);

      for (iTempIcon = 0; iTempIcon < cIcons; iTempIcon++)
        {
              hTempIcon = ExtractIcon(hInst, szPathField,iTempIcon);
          if (hTempIcon > 32)
          SendDlgItemMessage(hDlg,IDD_ICON,LB_ADDSTRING,0,
                     (LONG)hTempIcon);
        }

      if (SendDlgItemMessage(hDlg,IDD_ICON,LB_SETCURSEL,wParam,0L)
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
      DrawIcon(lpdi->hDC,
           lpdi->rcItem.left+2,
           lpdi->rcItem.top+2,
           LOWORD(lpdi->itemData));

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
                  GetDlgItemText(hDlg,IDD_NAME,szPathField, CBPATHMAX);
          wParam = GetFileNameFromBrowse(hDlg, IDS_CHNGICONPROGS, "ico");
          if (wParam)
            {
                      SetDlgItemText(hDlg, IDD_NAME, szPathField);
              // Set default button to OK.
              PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDOK), TRUE);
              goto PutIconsInList;
            }
          break;

          case IDD_NAME:
          GetDlgItemText(hDlg, IDD_NAME, (LPSTR)szMessage, CBPATHMAX);
          SpiffUp(szMessage, TRUE);

          /* Did any thing change since we hit 'Next' last? */
                  if (lstrcmpi(szMessage, szPathField))
            {
              SendDlgItemMessage(hDlg,IDD_ICON,LB_SETCURSEL,-1,0);
            }
          break;

          case IDD_ICON:
          GetDlgItemText(hDlg, IDD_NAME, (LPSTR)szMessage, CBPATHMAX);
          SpiffUp(szMessage, TRUE);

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
          GetDlgItemText(hDlg, IDD_NAME, szMessage, CBPATHMAX);
          SpiffUp(szMessage, TRUE);

          /* Did any thing change since we hit 'Next' last? */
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
            {
              wParam = 0;
              goto PutIconsInList;
            }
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

DoHelp:
        return FALSE;
    }
  return(TRUE);
}


/*--------------------------------------------------------------------------*/
/*                                      */
/*  MyMessageBox() -                                */
/*                                      */
/*--------------------------------------------------------------------------*/

int FAR PASCAL MyMessageBox(HWND hWnd, WORD idTitle, WORD idMessage, PSTR psz, WORD wStyle)
{
  char      szTitle[CBMESSAGEMAX];
  char      szTempField[CBMESSAGEMAX];

  if (!LoadString(hInst, idTitle, szTitle, sizeof(szTitle)))
      return -1;

  if (!LoadString(hInst, idMessage, szTempField, sizeof(szTempField)))
      return -1;

  if (psz)
      wsprintf(szMessage, szTempField, (LPSTR)psz);
  else
      lstrcpy(szMessage, szTempField);

  return MessageBoxAfterBlock (hWnd, szMessage, szTitle, wStyle | MB_TASKMODAL);
}

/*--------------------------------------------------------------------------*/
/*                                      */
/*  SpiffUp() -                                 */
/*                                      */
/*--------------------------------------------------------------------------*/

/* Converts to upper case.  Optionally removes any parameters from the line.
 */

void FAR PASCAL SpiffUp(szString, bStripParms)

register PSTR       szString;
BOOL            bStripParms;

{
  register PSTR p;
  PSTR      pSave;
  char      ch;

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

/* IconDialog() -
 *
 * Note:  This function is declared in Icon.H, not in Dialogs.H
 */
BOOL FAR IconDialog(LPIC lpic) {
    lstrcpy(szIconPath, (*lpic->szIconPath) ? lpic->szIconPath : szProgMan);
    iDlgIcon = lpic->iDlgIcon;

    if (MyDialogBox(ICONDLG, hwndPane[APPEARANCE], (FARPROC)IconDlgProc)) {
        lstrcpy(lpic->szIconPath, szIconPath);
        lpic->iDlgIcon = iDlgIcon;
        GetCurrentIcon(lpic);
        return TRUE;
    }

    return FALSE;
}

/* InitMyDialogs() - Initializes all private dialogs used.
 */
void FAR InitMyDialogs(HANDLE hInst) {
    lpfnChangeCmdText   = MakeProcInstance(fnChangeCmdText, hInst);
    lpfnChangeText   = MakeProcInstance(fnChangeText, hInst);
    lpfnInvalidLink  = MakeProcInstance(fnInvalidLink, hInst);
    lpfnProperties   = MakeProcInstance(fnProperties, hInst);
}

/* EndMyDialogs() - Frees all private dialogs used.
 */
void FAR EndMyDialogs(void) {
    if (lpfnChangeCmdText)
        FreeProcInstance(lpfnChangeCmdText);
    if (lpfnChangeText)
        FreeProcInstance(lpfnChangeText);
    if (lpfnInvalidLink)
        FreeProcInstance(lpfnInvalidLink);
    if (lpfnProperties)
        FreeProcInstance(lpfnProperties);
}

/* ChangeCmdLine() - Summons the Command Line... dialog.
 *
 * Note:  This routine is exported in cmdlink.h.
 */
BOOL FAR ChangeCmdLine(LPCML lpcml) {
    lstrcpy(szCommand, lpcml->szCommand);

    if (DialogBoxAfterBlock (hInst, MAKEINTRESOURCE(DTCHANGECMDTEXT),
              hwndPane[CONTENT], lpfnChangeCmdText) != IDOK)
        return FALSE;

    lstrcpy(lpcml->szCommand, szCommand);
    CmlFixBounds(lpcml);
    return TRUE;
}

/* ChangeLabel() - Summons the Label... dialog.
 *
 * This function is also exported in icon.h.
 */
void FAR ChangeLabel(LPIC lpic) {
    int iPane = APPEARANCE;
    
    lstrcpy(szIconText, lpic->szIconText);

    if (!DialogBoxAfterBlock (hInst, MAKEINTRESOURCE(DTCHANGETEXT),
                hwndPane[iPane], lpfnChangeText)
           && lstrcmp (lpic->szIconText, szIconText)) {
        // label has changed, set the undo object.
        if (lpobjUndo[iPane])
            DeletePaneObject (iPane, lpobjUndo[iPane], ptyUndo[iPane]);
        ptyUndo[iPane]  = ICON;
        lpobjUndo[iPane] = IconClone (lpic); 
        lstrcpy(lpic->szIconText, szIconText);
    }
}

/**************************** Dialog Functions ****************************/
/* fnChangeCmdText() - Command Line... dialog procedure.
 */
int FAR PASCAL fnChangeCmdText(HWND hDlg, unsigned msg, WORD wParam, LONG lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            SetDlgItemText(hDlg, IDD_COMMAND, szCommand);
            SendDlgItemMessage(hDlg, IDD_COMMAND, EM_LIMITTEXT, CBCMDLINKMAX-1, 0L);
            PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDD_COMMAND), 1L);
            break;

        case WM_COMMAND:
        switch (wParam) {
                case IDD_LABEL:
                    PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDD_COMMAND), 1L);
            break;

                case IDOK:
                    GetDlgItemText(hDlg, IDD_COMMAND, szCommand, CBMESSAGEMAX);

                case IDCANCEL:
                    EndDialog(hDlg, wParam);
            }
    }
    return FALSE;
}

/* fnProperties() - Link Properties... dialog
 */
BOOL FAR PASCAL fnProperties(HWND hDlg, unsigned msg, WORD wParam, LONG lParam) {
    HWND    hwndLB = GetDlgItem(hDlg, IDD_LISTBOX);

    switch (msg) {
        case WM_REDRAW:               /* Redrawing listbox contents */
            SendMessage(hwndLB, WM_SETREDRAW, 0, 0L);

        case WM_INITDIALOG: {
            BOOL    fChangeLink = TRUE;
            HANDLE  hData = NULL;
            LONG    otFocus;
            LPSTR   lpstrData = NULL;
            LPSTR   lpstrTemp;
            LPOLEOBJECT lpObject;
            LPVOID  lpobjFocus;
            LPVOID  lpobjFocusUndo;
            OLEOPT_UPDATE   update;
            char    szType[CBMESSAGEMAX];
            char    szFull[CBMESSAGEMAX * 4];
            int     idButton;
            int     iPane;

            iPane = (GetTopWindow(hwndFrame) == hwndPane[CONTENT]);
            lpobjFocus = lpobj[iPane];
            lpobjFocusUndo  = lpobjUndo[iPane];
            lpObject = ((LPPICT)lpobjFocus)->lpObject;

            /* Reset the list box */
            SendMessage(hwndLB, LB_RESETCONTENT, 0, 0L);

            if (msg == WM_INITDIALOG) {

                /* If it wasn't a link it doesn't belong */
                OleQueryType(lpObject, &otFocus);
                if (otFocus != OT_LINK) {
                     hwndError = hwndFrame;
                     EndDialog(hDlg, TRUE);
                     break;
                }
                PicSaveUndo(lpobjFocus);
                hwndError = hDlg;
            }

            /* Redrawing the string, get the update options and
             * the button state for IDD_AUTO/IDD_MANUAL.
             */
            Error(OleGetLinkUpdateOptions(lpObject, &update));
            switch (update) {
                case oleupdate_always:
                    LoadString(hInst, SZAUTO, szType, CBMESSAGEMAX);
                    idButton    = IDD_AUTO;
                    break;
                case oleupdate_oncall:
                    LoadString(hInst, SZMANUAL, szType, CBMESSAGEMAX);
                    idButton    = IDD_MANUAL;
                    break;
                default:
                    LoadString(hInst, SZFROZEN, szType, CBMESSAGEMAX);
                    idButton = -1;

                    /* Disable the change link button */
                    fChangeLink = FALSE;
            }

            /* Retrieve the server name (try it from Undo
             * if the object has been frozen)
             */
            if (Error(OleGetData(lpObject, vcfLink, &hData)) || !hData) {
                OleQueryType(lpObject, &otFocus);
                if (otFocus != OT_STATIC) {
                    ErrorMessage(E_GET_FROM_CLIPBOARD_FAILED);
                    return TRUE;
                }

                if (ptyUndo[iPane] == PICTURE
                 && (Error(OleGetData(((LPPICT)lpobjFocusUndo)->lpObject, vcfLink, &hData))
                  || !hData)) {
                    ErrorMessage(E_GET_FROM_CLIPBOARD_FAILED);
                    return TRUE;
                }
            }

            /* The link format is:  "szClass0szDocument0szItem00" */
            if (hData && (lpstrData = GlobalLock(hData))) {
                /* Retrieve the server's class ID */
                RegGetClassId(szFull, lpstrData);
                lstrcat(szFull, "\t");

                /* Display the Document and Item names */
                while (*lpstrData++);

                /* Strip off the path name and drive letter */
                lpstrTemp = lpstrData;
                while (*lpstrTemp) {
                    if (*lpstrTemp == '\\' || *lpstrTemp == ':')
                        lpstrData = lpstrTemp + 1;
                    lpstrTemp = AnsiNext(lpstrTemp);
                }

                /* Append the file name */
                lstrcat(szFull, lpstrData);
                lstrcat(szFull, "\t");

                /* Append the item name */
                while (*lpstrData++);
                lstrcat(szFull, lpstrData);
                lstrcat(szFull, "\t");

                GlobalUnlock(hData);
            } else
                lstrcpy(szFull, "\t\t\t");

            /* Append the type of link */
            lstrcat(szFull, szType);

            /* Draw the link in the list box */
            SendMessage(hwndLB, LB_INSERTSTRING, -1, (DWORD)(LPSTR)szFull);

            if (msg == WM_REDRAW) {
                SendMessage(hwndLB, WM_SETREDRAW, 1, 0L);
                InvalidateRect(hwndLB, NULL, TRUE);
                Dirty();
            }

            /* Uncheck those buttons that shouldn't be checked */
            if (IsDlgButtonChecked(hDlg, IDD_AUTO) && (idButton != IDD_AUTO))
                CheckDlgButton(hDlg, IDD_AUTO, FALSE);
            if (IsDlgButtonChecked(hDlg, IDD_MANUAL) && (idButton != IDD_MANUAL))
                CheckDlgButton(hDlg, IDD_MANUAL, FALSE);

            /* Check the dialog button, as appropriate */
            if ((idButton == IDD_AUTO) || (idButton == IDD_MANUAL))
                CheckDlgButton(hDlg, idButton, TRUE);

            /* Enable the other buttons appropriately */
            EnableWindow(GetDlgItem(hDlg, IDD_CHANGE), 
                ((otFocus != OT_STATIC) && fChangeLink));
            EnableWindow(GetDlgItem(hDlg, IDD_EDIT), (otFocus != OT_STATIC));
            EnableWindow(GetDlgItem(hDlg, IDD_PLAY), (otFocus != OT_STATIC));
            EnableWindow(GetDlgItem(hDlg, IDD_UPDATE),(otFocus != OT_STATIC));
            EnableWindow(GetDlgItem(hDlg, IDD_CHANGE),(otFocus != OT_STATIC));
            EnableWindow(GetDlgItem(hDlg, IDD_MANUAL),(otFocus != OT_STATIC));
            EnableWindow(GetDlgItem(hDlg, IDD_AUTO), (otFocus != OT_STATIC));
            EnableWindow(GetDlgItem(hDlg, IDD_FREEZE),(otFocus != OT_STATIC));
            return TRUE;
        }

        case WM_COMMAND: {
            switch (wParam) {
                case IDCANCEL:
                    PostMessage(hwndFrame, WM_COMMAND, IDM_UNDO, 0L);

                case IDOK:
                    hwndError = hwndFrame;
                    EndDialog(hDlg, TRUE);
                    return TRUE;

                default:
                    break;
            }

            SendMessage(hwndPane[GetTopWindow(hwndFrame) == hwndPane[CONTENT]],
            WM_COMMAND, wParam, 0L);

            switch (wParam) {
                /* Dismiss the dialog on Edit/Activate */
                case IDD_EDIT:
                case IDD_PLAY:
                    hwndError = hwndFrame;
                    EndDialog(hDlg, TRUE);
                    return TRUE;

                default:
                    break;
            }
            break;
        }
    }
    return FALSE;
}

/* fnChangeText() - Label... dialog
 */
int FAR PASCAL fnChangeText(HWND hDlg, unsigned msg, WORD wParam, LONG lParam) {
    switch (msg) {
        case WM_INITDIALOG:
            SetDlgItemText(hDlg, IDD_ICONTEXT, szIconText);
            SendDlgItemMessage(hDlg, IDD_ICONTEXT, EM_LIMITTEXT, 39, 0L);
            PostMessage(hDlg, WM_NEXTDLGCTL, GetDlgItem(hDlg, IDD_ICONTEXT), 1L);
            break;

        case WM_COMMAND:
            switch (wParam) {
                case IDD_LABEL:
                    PostMessage(hDlg, WM_NEXTDLGCTL, 
                        GetDlgItem(hDlg, IDD_ICONTEXT), 1L);
                    break;

                case IDOK:
                    GetDlgItemText(hDlg,IDD_ICONTEXT,szIconText,CBMESSAGEMAX);
                    EndDialog(hDlg, NULL);
                    break;
                    
                case IDCANCEL:
                    EndDialog(hDlg, !NULL);
                    break;
            }
    }
    return FALSE;
}

/* fnInvalidLink() - Invalid Link dialog
 *
 * This is the two button "Link unavailable" dialog box.
 */
int FAR PASCAL fnInvalidLink(HWND hDlg, unsigned msg, WORD wParam, LONG lParam) {
    switch (msg) {
        case WM_COMMAND:
        switch (wParam) {
                case IDOK:
                case IDD_CHANGE:
                    EndDialog(hDlg, wParam);
            }
    }
    return FALSE;
}


